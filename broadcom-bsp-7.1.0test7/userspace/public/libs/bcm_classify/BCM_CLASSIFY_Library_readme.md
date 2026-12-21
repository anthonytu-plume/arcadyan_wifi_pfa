# BCM_CLASSIFY Library - Functional Description

A task-oriented walkthrough of the library: what it is, the API, how to use
it as a publisher or a subscriber, how to build against it, and how to debug
it.

## 1. Architecture Overview

The **bcm_classify** library (`libbcm_classify.so`) is a userspace multicast IPC bus
for traffic-categorization messaging, built on the kernel `bcm-classify`
generic netlink family (`kernel/bcmkernel/net/core/bcm_classify.c`).

### System Architecture

```
┌─────────────────────┐        ┌─────────────────────┐
│  Classifier A       │        │  Classifier B       │
│  (a publisher using │        │  (a publisher using │
│   this library)     │        │   its own libnl     │
│                     │        │   code)             │
└─────────┬───────────┘        └─────────┬───────────┘
          │ libbcm_classify.so               │
          │ bcm_classify_send_*()                │
          ▼                              ▼
   ┌───────────────────────────────────────────────────┐
   │  kernel genl family "bcm-classify"                │
   │  groups: traffic, device, db  (net/core/          │
   │  bcm_classify.c — a dumb pipe, no kernel logic)   │
   └─────────┬───────────────────────┬─────────────────┘
             │                       │
             ▼                       ▼
   ┌───────────────────┐   ┌────────────────────────┐
   │  Subscriber 1     │   │  Diagnostic tools      │
   │  (e.g. qoed;      │   │  (e.g. bcm_classify_authtest,  │
   │   watches the     │   │   any subscriber that  │
   │   classifiers it  │   │   prints what it       │
   │   understands)    │   │   receives)            │
   └───────────────────┘   └────────────────────────┘
```

Any number of publishers can publish to a group, and any number of
subscribers can join it; every message is tagged with a `classifier` name
string so a subscriber can filter to just the one it cares about.
`bcm_classify.c`'s kernel-side `doit` handlers are unconditional no-ops —
the kernel's job here is only to hand out a family id and per-group ids via
`genl_ctrl_resolve()`/`genl_ctrl_resolve_grp()` and to fan a published
message out to every socket that joined the group
(`netlink_broadcast()`); it does not interpret or relay anything itself.

### Component Roles

| Component          | Role                                         |                          Location |
|--------------------|----------------------------------------------|-----------------------------------|
| **libbcm_classify.so** | Multicast IPC bus for traffic categorization | `userspace/public/libs/bcm_classify/` |

Users as of today:

| User                    | Role                                                                      | Location |
|-------------------------|---------------------------------------------------------------------------|----------|
| **Classifier daemons**  | Publish per-flow, per-device and db classifications                       | their own packages |
| **qoed**                | QoS decision maker (Quality of Experience daemon); subscribes to the classifiers it understands | `userspace/private/apps/qoed/` |
| **bcm_classify_authtest**       | Standalone security/regression tester for the sender-authentication model | `userspace/private/apps/bcm_classify_authtest/` |

### Dependencies

`libbcm_classify.so` itself calls only into libnl's core and generic-netlink
APIs:

```
libbcm_classify.so
├── libnl-3      (core netlink: sockets, messages, attributes)
└── libnl-genl-3 (generic netlink: family/group resolution)
```

A consumer links these plus `-lbcm_classify` itself, e.g.:

```makefile
LIBS += -lnl-3 -lnl-nf-3 -lnl-genl-3 -lbcm_classify
```

(`-lnl-nf-3`, netfilter extensions, is pulled in by that particular consumer
for unrelated reasons — it is not something bcm_classify's own code needs.)

Build order is enforced via `userspace/public/libs/bcm_classify/autodetect`:

```
dependson: public/libs/libnl
```

---

## 2. Core Concept

### Purpose

bcm_classify lets a classifier (ML-based, DPI-based, or otherwise) publish
per-flow, per-device, and label/metadata ("db") classifications, and lets
any number of independent consumers subscribe to them — most commonly qoed,
for QoE-driven traffic management, but the bus itself has no notion of a
single fixed consumer.

### Communication Pattern

Three kinds of message, each published to its own multicast group:

1. **Traffic classification** (`CL_CMD_CLASS_NEW` on the `traffic` group) —
   which category a specific 5-tuple flow belongs to.
2. **Device classification** (`CL_CMD_CLASS_NEW` on the `device` group) —
   a classification keyed by device id/MAC/IP rather than by flow.
3. **db entries** (`CL_CMD_DB_NEW` / `CL_CMD_DB_GET` on the `db` group) —
   `(classifier, type, id) -> name` mappings, e.g. human-readable category
   labels. Pushed once when a publisher starts; a subscriber that joins or
   reconnects later can ask for a resend (§5.2, §5.3) rather than
   have no way to learn them.

### Use Case Flow (publisher → qoed example)

```
1. A classifier daemon classifies a flow → category id + confidence
2. bcm_classify_send_traffic_class() publishes it, tagged classifier="my_classifier",
   on the "traffic" group
3. Every subscriber that joined "traffic" and watches for "my_classifier"
   receives it
4. qoed matches the tuple to its own connection tracking and applies
   a QoS policy based on the category
```

---

## 3. Wire Message Shapes

The commands and nested attribute layout are defined in the shared
kernel/userspace uapi header `kernel/bcmkernel/include/uapi/linux/bcm_classify.h`
(`enum cl_cmd`, `enum cl_attr`, and the per-message nested enums). The C
structs a caller actually fills in are in `bcm_classify_api.h`:

### 3.1 Traffic classification

```c
struct bcm_classify_tuple {
    bcm_classify_ip  src_ip, dst_ip;   /* union of struct in_addr / in6_addr */
    uint16_t src_port, dst_port; /* host byte order; the library converts
                                    to/from network order on the wire */
    uint8_t  family;            /* AF_INET or AF_INET6 */
    uint8_t  proto;             /* IPPROTO_TCP or IPPROTO_UDP */
};

struct bcm_classify_cdata {
    const char *name;           /* classifier name, e.g. "my_classifier" */
    const void *payload;        /* classifier-owned opaque blob */
    size_t      payload_len;
};
```

The payload format is owned by the classifier, not by this library: the
publisher and its subscribers agree on it (and on the classifier name and db
types) between themselves, e.g. a small shared struct such as
`struct my_payload { uint32_t category; uint32_t confidence; }` in §5.

### 3.2 Device classification

```c
struct bcm_classify_dev {
    uint64_t *device_id;               /* optional, NULL if absent */
    uint8_t  *mac;                     /* optional, NULL if absent (6 bytes) */
    struct bcm_classify_dev_addr *addrs;
    size_t    num_addrs;
};
```

plus a `struct bcm_classify_cdata` payload, same as traffic classification.

### 3.3 db entry

```c
struct bcm_db_entry {
    const char *classifier;
    uint16_t    type;    /* classifier-owned sub-type, e.g. "category"
                             vs "device type" */
    uint32_t    id;
    const char *name;
};
```

A `CL_CMD_DB_GET` **request** (§5.3) reuses this same
shape with `name` left unset — existing db-entry handlers already ignore a
request for free, since they all bail out on a missing `name`.

### 3.4 Received message envelope

A receiver's callback gets one of these, tagged by `type`:

```c
struct bcm_classify_msg {
    enum cl_cmd cmd;                 /* CL_CMD_CLASS_NEW / DB_NEW / DB_GET */
    enum bcm_classify_msg_type type;    /* BCM_CLASSIFY_MSG_TRAFFIC/DEV/DB */
    union {
        struct { struct bcm_classify_tuple tuple; struct bcm_classify_cdata cdata; } traffic;
        struct { struct bcm_classify_dev   dev;   struct bcm_classify_cdata cdata; } device;
        struct bcm_db_entry db;
    } data;
};
```

---

## 4. Public API Reference

All declared in `bcm_classify_api.h`.

### 4.1 Multicast groups

```c
enum bcm_classify_grp {
    BCM_CLASSIFY_GRP_TRAFFIC,
    BCM_CLASSIFY_GRP_DEVICE,
    BCM_CLASSIFY_GRP_DB,
    BCM_CLASSIFY_GRP_MAX
};

/* bit for `grp` in the bitmask bcm_classify_receiver_init() takes */
#define BCM_CLASSIFY_GRP_BIT(grp) (1u << (grp))
```

### 4.2 Sender API

```c
bcm_classify_handle bcm_classify_sender_init(void);
int  bcm_classify_send_traffic_class(bcm_classify_handle, struct bcm_classify_tuple *, struct bcm_classify_cdata *);
int  bcm_classify_send_dev_class(bcm_classify_handle, struct bcm_classify_dev *, struct bcm_classify_cdata *);
int  bcm_classify_send_db_entry(bcm_classify_handle, struct bcm_db_entry *);
void bcm_classify_sender_disconnect(bcm_classify_handle);
```

All three send functions return `0` on success and a negative error code on
failure (an `-NLE_*`/errno-mapped value from libnl — see `nl_geterror()`).
Publishing to a group requires `CAP_NET_ADMIN` (see §8).

### 4.3 Receiver API

```c
typedef void (*bcm_classify_receiver_cb_t)(struct bcm_classify_msg *msg, void *arg);

bcm_classify_handle bcm_classify_receiver_init(unsigned int groups, bcm_classify_receiver_cb_t cb, void *cb_arg);
void bcm_classify_process_msg(bcm_classify_handle handle);       /* blocks until stopped */
void bcm_classify_receiver_stop(bcm_classify_handle handle);
void bcm_classify_receiver_disconnect(bcm_classify_handle handle);

/* Ask whichever publisher owns `classifier` to resend its db entries of the
 * given `type`. db entries are pushed only once, when a publisher starts, so
 * a subscriber that starts later would otherwise never learn them. Call it
 * right after bcm_classify_receiver_init() (with BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB) in
 * `groups`) and BEFORE starting bcm_classify_process_msg() on another thread:
 * it sends on the receiver's own socket. Needs CAP_NET_ADMIN. */
int  bcm_classify_request_db_resync(bcm_classify_handle handle, const char *classifier, uint16_t type);
```

`groups` is built from `BCM_CLASSIFY_GRP_BIT()`, e.g.
`BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC) | BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB)`. There is no
`bcm_classify_string_array_free()` or similar helper in the current API — the
strings inside a received `bcm_classify_msg` (`cdata.name`, `db.name`, ...)
point into libnl's own message buffer and are only valid for the duration
of the callback; copy anything you need to keep (`strdup()`) before
returning.

---

## 5. Usage Examples

**Note:** simplified for illustration. `my_classifier`, `my_payload` and
`MY_DB_TYPE_CATEGORY` stand in for whatever a real classifier defines.

### 5.1 Sender

```c
#include <bcm_classify_api.h>

#define MY_DB_TYPE_CATEGORY 1

struct my_payload { uint32_t category; uint32_t confidence; };

int send_classification(bcm_classify_handle h, uint32_t src_ip, uint16_t src_port,
                         uint32_t dst_ip, uint16_t dst_port,
                         uint8_t category, uint32_t confidence /* 0-1000 */)
{
    struct my_payload payload = { .category = category, .confidence = confidence };
    struct bcm_classify_cdata cdata = {
        .name = "my_classifier", .payload = &payload, .payload_len = sizeof(payload),
    };
    struct bcm_classify_tuple tuple = {
        .family = AF_INET, .proto = IPPROTO_TCP,
        .src_ip.v4.s_addr = src_ip, .dst_ip.v4.s_addr = dst_ip,
        .src_port = src_port, .dst_port = dst_port,
    };

    return bcm_classify_send_traffic_class(h, &tuple, &cdata);
}

void send_category_labels(bcm_classify_handle h, const char **labels, int n)
{
    for (int i = 0; i < n; i++) {
        struct bcm_db_entry entry = {
            .classifier = "my_classifier", .type = MY_DB_TYPE_CATEGORY,
            .id = i, .name = labels[i],
        };
        bcm_classify_send_db_entry(h, &entry);
    }
}
```

Init/teardown:

```c
bcm_classify_handle h = bcm_classify_sender_init();
if (!h) { /* netlink itself unavailable */ }

send_category_labels(h, my_labels, my_num_labels);   /* once, on startup */
/* ... send_classification() per flow as they get categorized ... */

bcm_classify_sender_disconnect(h);
```

### 5.2 Receiver

```c
#include <bcm_classify_api.h>
#include <pthread.h>

static bcm_classify_handle hdl;
static pthread_t tid;

static void my_msg_cb(struct bcm_classify_msg *msg, void *arg)
{
    if (msg->type == BCM_CLASSIFY_MSG_TRAFFIC) {
        struct bcm_classify_cdata *cdata = &msg->data.traffic.cdata;
        if (!cdata->name || strcmp(cdata->name, "my_classifier") != 0)
            return; /* another classifier's message on the same group */
        if (!cdata->payload || cdata->payload_len < sizeof(struct my_payload))
            return;
        const struct my_payload *p = cdata->payload;
        /* match msg->data.traffic.tuple to your own flow tracking,
           apply p->category / p->confidence */
    } else if (msg->type == BCM_CLASSIFY_MSG_DB) {
        struct bcm_db_entry *e = &msg->data.db;
        if (!e->classifier || strcmp(e->classifier, "my_classifier") != 0)
            return;
        if (e->type != MY_DB_TYPE_CATEGORY || !e->name)
            return; /* !e->name also filters out a resync *request* */
        /* store a copy: strdup(e->name) keyed by e->id */
    }
}

int my_receiver_init(void)
{
    hdl = bcm_classify_receiver_init(BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC) | BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB),
                              my_msg_cb, NULL);
    if (!hdl)
        return -1;

    /* Ask for a resync now, in case our publisher already pushed its
       labels before we started. Must happen before the thread below. */
    bcm_classify_request_db_resync(hdl, "my_classifier", MY_DB_TYPE_CATEGORY);

    return pthread_create(&tid, NULL, (void *(*)(void *))bcm_classify_process_msg, hdl);
}

void my_receiver_exit(void)
{
    bcm_classify_receiver_stop(hdl);   /* ask the loop to return */
    pthread_join(tid, NULL);       /* wait for it to actually stop */
    bcm_classify_receiver_disconnect(hdl); /* only now safe to free */
}
```

`bcm_classify_process_msg()` never gives up on its own: a socket failure is
retried (with the groups rejoined) about once a second, so this works
whether or not the publisher — or even `bcm_classify.ko` — is up yet when
`my_receiver_init()` runs.

### 5.3 Publisher: answering a resync request

For `bcm_classify_request_db_resync()` (§5.2) to do anything, the *publisher* needs
its own receiver on the `db` group, watching for `CL_CMD_DB_GET`. **Use a
sender handle of its own, separate from whatever the publisher already uses
to send classifications** — nothing in `bcm_classify_sender.c` synchronizes
concurrent use of one sender handle across two threads, and this responder
runs on its own receiver thread, not the publisher's main one. Sharing one handle
between the publisher's main thread and this responder is a data race.

```c
static bcm_classify_handle classify_sender;      /* used by send_classification() */
static bcm_classify_handle resync_sender;        /* used only by resync_cb() below */
static bcm_classify_handle resync_receiver;
static pthread_t resync_tid;

static void resync_cb(struct bcm_classify_msg *msg, void *arg)
{
    if (msg->type != BCM_CLASSIFY_MSG_DB || msg->cmd != CL_CMD_DB_GET)
        return; /* a plain db entry, or some other classifier's request */
    if (!msg->data.db.classifier || strcmp(msg->data.db.classifier, "my_classifier") != 0)
        return;
    if (msg->data.db.type != MY_DB_TYPE_CATEGORY)
        return;

    send_category_labels(resync_sender, my_labels, my_num_labels);
}

int my_publisher_init(void)
{
    classify_sender = bcm_classify_sender_init();
    if (!classify_sender)
        return -1;

    resync_sender = bcm_classify_sender_init();
    resync_receiver = bcm_classify_receiver_init(BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB), resync_cb, NULL);
    if (!resync_sender || !resync_receiver) {
        if (resync_receiver) bcm_classify_receiver_disconnect(resync_receiver);
        if (resync_sender)   bcm_classify_sender_disconnect(resync_sender);
        bcm_classify_sender_disconnect(classify_sender);
        return -1;
    }

    return pthread_create(&resync_tid, NULL,
                           (void *(*)(void *))bcm_classify_process_msg, resync_receiver);
}

void my_publisher_exit(void)
{
    bcm_classify_receiver_stop(resync_receiver);
    pthread_join(resync_tid, NULL);
    bcm_classify_receiver_disconnect(resync_receiver);
    bcm_classify_sender_disconnect(resync_sender);
    bcm_classify_sender_disconnect(classify_sender);
}
```

---

## 6. Build Configuration

### 6.1 Library Build

`userspace/public/libs/bcm_classify/Makefile` builds only if `BUILD_BCM_CLASSIFY` is set
for the profile (`targets/config.in` sets it when `BUILD_QOE=y`):

```makefile
LIB  = libbcm_classify.so
OBJS = bcm_classify_sender.o bcm_classify_receiver.o bcm_classify_common.o
HEADERS := bcm_classify_api.h

ifneq ($(strip $(BUILD_BCM_CLASSIFY)),)
conditional_build: generic_public_lib_install $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS))
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

$(LIB): $(OBJS)
	$(CC) -shared $(BCM_LD_FLAGS) -Wl,--whole-archive,-soname,$(notdir $@) -o $@ $(OBJS) -Wl,--no-whole-archive
```

### 6.2 Client Application Integration

```makefile
LIBS += -lnl-3 -lnl-genl-3 -lbcm_classify
```

```c
#include <bcm_classify_api.h>
```

### 6.3 Dependency Chain

`userspace/public/libs/bcm_classify/autodetect`:

```
dependson: public/libs/libnl
```

---

## 7. Debugging and Troubleshooting

### 7.1 Common Issues

**No messages received:**
- Confirm `bcm_classify.ko` is loaded — without it, family/group resolution
  fails and the receiver just keeps retrying (see `BCM_CLASSIFY_DEBUG` below).
- Confirm the publisher actually has `CAP_NET_ADMIN` (typically: runs as
  root); an unprivileged publish fails at the kernel with `-EPERM`.
- Confirm `groups` includes the right `BCM_CLASSIFY_GRP_BIT()` for what you expect
  (e.g. a receiver that only joined `BCM_CLASSIFY_GRP_DB` will never see traffic
  classifications).
- Confirm your callback is filtering on the right `classifier` name — the
  bus has no per-classifier routing, every subscriber to a group sees every
  publisher's messages on it.

**db entries never populate ("Unknown" labels):** the publisher only pushes
them once, on connect. A subscriber that started later needs to call
`bcm_classify_request_db_resync()` (§5.2 above) — and the publisher needs to be
listening for and answering that request.

### 7.2 Enabling trace output

Tracing is compiled out by default. To use it, build the library with
`-DBCM_CLASSIFY_DEBUG` (or uncomment `/* #define BCM_CLASSIFY_DEBUG */` in `bcm_classify_internal.h`)
**and** set `BCM_CLASSIFY_DEBUG` in the environment of the process you are debugging
(the library reads it once, at first use — see `bcm_classify_debug_enabled()` in
`bcm_classify_common.c`). `bcm_classify_dbg()` (used throughout `bcm_classify_sender.c`/
`bcm_classify_receiver.c`/`bcm_classify_common.c`) then prints family/group resolution,
group-join attempts and failures, every send's outcome, and — most usefully
for tracking down a missing message — every accept/drop decision the
receiver's message handler makes, with the reason, to stderr.

A small standalone subscriber that prints every message of one classifier,
independent of qoed, is useful to confirm the bus itself is working before
suspecting a specific subscriber's own logic.

---

## 8. Security

**Sender authentication (SWBCACPE-74754).** A receiver only hands a message to
its callback if it comes from the kernel (`nl_pid == 0`) or was delivered
through a multicast group the receiver joined:

```c
if (!src || (src->nl_pid != 0 && !(src->nl_groups & ctx->grp_bits)))
    return NL_SKIP;   /* not the kernel, not via a joined group */
```

Sending to a multicast group requires `CAP_NET_ADMIN`, enforced by the kernel
(`netlink_sendmsg()`), so an unprivileged local process can no longer inject
a classification by unicasting to a receiver's socket, while root-owned
publishers (classifier daemons) are unaffected. The receiver also
checks the message's family id, accepts only `CL_CMD_CLASS_NEW`,
`CL_CMD_DB_NEW` and `CL_CMD_DB_GET`, enforces exact attribute lengths so a
truncated attribute is rejected, and drops (rather than half-delivers) a
message that fails to parse. `userspace/private/apps/bcm_classify_authtest/` is the
regression tool for this: `bcm_classify_authtest self-test` spoofs a unicast message
at its own receiver, expects it to be rejected, then publishes legitimately
over multicast and expects delivery.

**No confidentiality.** This is a broadcast bus: joining a group needs no
privilege, so any local process can observe every classification and db entry
published on a group it joins, from every classifier — not only the one it
filters for. Classifier names route messages; they are not access control.
A privileged (`CAP_NET_ADMIN`) publisher can also still flood the bus.

**Threading.** One sender handle must not be used from two threads at once
(nothing in `bcm_classify_sender.c` serializes it). A publisher's resync responder
therefore uses its own sender handle (§5.3).

---

## 9. Summary

### Key Features

- **Multi-publisher, multi-subscriber** — any number of classifiers can
  share the bus; messages are namespaced by classifier name, not by a fixed
  pid pair.
- **Resilient** — a receiver survives a publisher (or the kernel module)
  starting late, restarting, or crashing, with no action from the caller.
- **Authenticated sender identity** — see §8: only a kernel
  message or one delivered via a joined multicast group (which requires
  `CAP_NET_ADMIN` to send to) is ever handed to a callback.
- **IPv4/IPv6** — a single tuple struct handles both address families.
- **db resync** — a late-joining subscriber can ask a publisher to resend
  its label/metadata entries rather than have no way to learn them.

### License

**Dual GPLv2/Broadcom Proprietary** — allows use in both open source and
proprietary contexts.
