/***********************************************************************
 *
 * Copyright (c) 2025  Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2025:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#include <fcntl.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>
#include <netlink/msg.h>
#include <netlink/netlink.h>
#include <netlink/socket.h>
#include <netlink/attr.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/mngt.h>
#include <netlink/genl/ctrl.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/file.h>
#include <bcm_classify_api.h>
#include "bcm_classify_internal.h"

#define POLL_TIMEOUT_MS 100
#define JOIN_RETRY_TICKS 10 /* retry group join every ~1s until it succeeds */
#define RCV_BUF_SIZE (512 * 1024)

struct bcm_classify_ctx
{
    struct nl_sock *sock;
    struct nl_cb *nl_cb;
    int ep_fd;
    bcm_classify_receiver_cb_t cb;
    void *cb_arg;
    int stopping;
    int family_id;
    unsigned int join_mask;   /* (1 << BCM_CLASSIFY_GRP_*) requested by the caller */
    unsigned int joined_mask; /* (1 << BCM_CLASSIFY_GRP_*) successfully joined */
    uint32_t grp_bits;        /* nl_groups bits of the joined groups */
    int retry_ticks;
};

/* NLA Policies matching Broadcom Netlink API */
static struct nla_policy traffic_policy[CL_TRAFFIC_MAX + 1] = {
    [CL_TRAFFIC_TUPLE] = { .type = NLA_NESTED },
    [CL_TRAFFIC_CLASSIFIER_DATA] = { .type = NLA_NESTED },
};

static struct nla_policy tuple_policy[CL_TUPLE_MAX + 1] = {
    [CL_TUPLE_IP] = { .type = NLA_NESTED },
    [CL_TUPLE_PROTO] = { .type = NLA_NESTED },
};

static struct nla_policy tuple_ip_policy[CL_TUPLE_IP_MAX + 1] = {
    [CL_TUPLE_IP_V4_SRC] = { .type = NLA_BINARY, .minlen = 4, .maxlen = 4 },
    [CL_TUPLE_IP_V4_DST] = { .type = NLA_BINARY, .minlen = 4, .maxlen = 4 },
    [CL_TUPLE_IP_V6_SRC] = { .type = NLA_BINARY, .minlen = 16, .maxlen = 16 },
    [CL_TUPLE_IP_V6_DST] = { .type = NLA_BINARY, .minlen = 16, .maxlen = 16 },
};

static struct nla_policy tuple_proto_policy[CL_TUPLE_PROTO_MAX + 1] = {
    [CL_TUPLE_PROTO_NUM]      = { .type = NLA_U8 },
    [CL_TUPLE_PROTO_SRC_PORT] = { .type = NLA_U16 },
    [CL_TUPLE_PROTO_DST_PORT] = { .type = NLA_U16 },
};

static struct nla_policy dev_policy[CL_DEV_MAX + 1] = {
    [CL_DEV_DEVICE_ID] = { .type = NLA_U64 },
    [CL_DEV_MAC] = { .type = NLA_BINARY, .minlen = 6, .maxlen = 6 },
    [CL_DEV_ADDRS] = { .type = NLA_NESTED },
    [CL_DEV_CLASSIFIER_DATA] = { .type = NLA_NESTED },
};

static struct nla_policy cdata_policy[CL_CDATA_MAX + 1] = {
    [CL_CDATA_NAME] = { .type = NLA_STRING },
    [CL_CDATA_PAYLOAD] = { .type = NLA_UNSPEC },
};

static struct nla_policy db_policy[CL_DB_MAX + 1] = {
    [CL_DB_CLASSIFIER] = { .type = NLA_STRING },
    [CL_DB_TYPE] = { .type = NLA_U16 },
    [CL_DB_ID] = { .type = NLA_U32 },
    [CL_DB_NAME] = { .type = NLA_STRING },
};

static struct nla_policy attr_policy[CL_ATTR_MAX + 1] = {
    [CL_ATTR_TRAFFIC_CLASS] = { .type = NLA_NESTED },
    [CL_ATTR_DEV_CLASS] = { .type = NLA_NESTED },
    [CL_ATTR_DB_ENTRY] = { .type = NLA_NESTED },
};

static void *get_attr_payload(const struct nlattr *attr)
{
    return (void *)((char *)attr + sizeof(struct nlattr));
}

static int parse_cdata(struct nlattr *attr, struct bcm_classify_cdata *cdata)
{
    struct nlattr *tb[CL_CDATA_MAX + 1];
    int err;

    err = nla_parse_nested(tb, CL_CDATA_MAX, attr, cdata_policy);
    if (err < 0) return err;

    if (tb[CL_CDATA_NAME])
        cdata->name = nla_get_string(tb[CL_CDATA_NAME]);
    
    if (tb[CL_CDATA_PAYLOAD]) {
        cdata->payload_len = nla_len(tb[CL_CDATA_PAYLOAD]);
        cdata->payload = get_attr_payload(tb[CL_CDATA_PAYLOAD]);
    }
    
    return 0;
}

static int parse_tuple(struct nlattr *attr, struct bcm_classify_tuple *tuple)
{
    struct nlattr *tb[CL_TUPLE_MAX + 1];
    struct nlattr *tb_ip[CL_TUPLE_IP_MAX + 1];
    struct nlattr *tb_proto[CL_TUPLE_PROTO_MAX + 1];
    int err;

    err = nla_parse_nested(tb, CL_TUPLE_MAX, attr, tuple_policy);
    if (err < 0) return err;

    if (tb[CL_TUPLE_IP]) {
        err = nla_parse_nested(tb_ip, CL_TUPLE_IP_MAX, tb[CL_TUPLE_IP], tuple_ip_policy);
        if (err < 0) return err;

        if (tb_ip[CL_TUPLE_IP_V4_SRC] && tb_ip[CL_TUPLE_IP_V4_DST]) {
            tuple->family = AF_INET;
            memcpy(&tuple->src_ip.v4, get_attr_payload(tb_ip[CL_TUPLE_IP_V4_SRC]), 4);
            memcpy(&tuple->dst_ip.v4, get_attr_payload(tb_ip[CL_TUPLE_IP_V4_DST]), 4);
        } else if (tb_ip[CL_TUPLE_IP_V6_SRC] && tb_ip[CL_TUPLE_IP_V6_DST]) {
            tuple->family = AF_INET6;
            memcpy(&tuple->src_ip.v6, get_attr_payload(tb_ip[CL_TUPLE_IP_V6_SRC]), 16);
            memcpy(&tuple->dst_ip.v6, get_attr_payload(tb_ip[CL_TUPLE_IP_V6_DST]), 16);
        }
    }

    /* A tuple without a complete src/dst address pair is unusable */
    if (tuple->family != AF_INET && tuple->family != AF_INET6)
        return -EINVAL;

    if (tb[CL_TUPLE_PROTO]) {
        err = nla_parse_nested(tb_proto, CL_TUPLE_PROTO_MAX, tb[CL_TUPLE_PROTO], tuple_proto_policy);
        if (err < 0) return err;

        if (tb_proto[CL_TUPLE_PROTO_NUM])
            tuple->proto = nla_get_u8(tb_proto[CL_TUPLE_PROTO_NUM]);
        if (tb_proto[CL_TUPLE_PROTO_SRC_PORT])
            tuple->src_port = ntohs(nla_get_u16(tb_proto[CL_TUPLE_PROTO_SRC_PORT]));
        if (tb_proto[CL_TUPLE_PROTO_DST_PORT])
            tuple->dst_port = ntohs(nla_get_u16(tb_proto[CL_TUPLE_PROTO_DST_PORT]));
    }

    return 0;
}

static int _bcm_classify_handle_msg(struct nl_msg *msg, void *arg)
{
    struct bcm_classify_ctx *ctx = (struct bcm_classify_ctx *)arg;
    struct nlmsghdr *nlh = nlmsg_hdr(msg);
    struct sockaddr_nl *src = nlmsg_get_src(msg);
    struct genlmsghdr *ghdr;
    struct nlattr *tb[CL_ATTR_MAX + 1];
    struct bcm_classify_msg bmsg;
    uint64_t device_id;
    int err;

    bcm_classify_dbg("rx msg nlmsg_type=%d src_pid=%u src_groups=0x%x (family_id=%d grp_bits=0x%x)\n",
              nlh->nlmsg_type, src ? src->nl_pid : (uint32_t)-1, src ? src->nl_groups : 0,
              ctx->family_id, ctx->grp_bits);

    /*
     * SWBCACPE-74754: any local process may unicast to our netlink port, but
     * sending to a genl multicast group requires CAP_NET_ADMIN. Only accept
     * messages from the kernel or delivered through a joined bcm-classify
     * group. Publishers multicast from a userspace port, so
     * requiring nl_pid == 0 alone would drop legitimate messages.
     */
    if (!src || (src->nl_pid != 0 && !(src->nl_groups & ctx->grp_bits))) {
        bcm_classify_dbg("dropped: untrusted sender (not kernel, not a joined group;"
                  " src=%s pid=%u groups=0x%x joined_bits=0x%x)\n",
                  src ? "present" : "missing", src ? src->nl_pid : (uint32_t)-1,
                  src ? src->nl_groups : 0, ctx->grp_bits);
        return NL_SKIP;
    }

    if (nlh->nlmsg_type != ctx->family_id || !genlmsg_valid_hdr(nlh, 0)) {
        bcm_classify_dbg("dropped: nlmsg_type=%d != family_id=%d, or bad genl header\n",
                  nlh->nlmsg_type, ctx->family_id);
        return NL_SKIP;
    }

    /*
     * CL_CMD_DB_GET is a resync request (see bcm_classify_request_db_resync()),
     * passed through like a DB_NEW so a publisher's callback can act on
     * it; a plain listener's msg->data.db.type/name stay unset for a
     * request (nothing to resend), so existing db-entry handlers that
     * check those already ignore it for free. CL_CMD_CLASS_GET is unused.
     */
    ghdr = genlmsg_hdr(nlh);
    if (ghdr->cmd != CL_CMD_CLASS_NEW && ghdr->cmd != CL_CMD_DB_NEW && ghdr->cmd != CL_CMD_DB_GET) {
        bcm_classify_dbg("dropped: cmd=%d is not CLASS_NEW/DB_NEW/DB_GET\n", ghdr->cmd);
        return NL_SKIP;
    }

    err = nla_parse(tb, CL_ATTR_MAX, genlmsg_attrdata(ghdr, 0), genlmsg_attrlen(ghdr, 0), attr_policy);
    if (err < 0) {
        bcm_classify_dbg("dropped: nla_parse failed: %s\n", nl_geterror(err));
        return NL_SKIP;
    }

    memset(&bmsg, 0, sizeof(bmsg));
    bmsg.cmd = ghdr->cmd;

    /* Malformed messages are dropped rather than delivered half-parsed */
    if (tb[CL_ATTR_TRAFFIC_CLASS]) {
        struct nlattr *tb_traffic[CL_TRAFFIC_MAX + 1];
        bmsg.type = BCM_CLASSIFY_MSG_TRAFFIC;
        if (nla_parse_nested(tb_traffic, CL_TRAFFIC_MAX, tb[CL_ATTR_TRAFFIC_CLASS], traffic_policy) < 0 ||
            !tb_traffic[CL_TRAFFIC_TUPLE] ||
            parse_tuple(tb_traffic[CL_TRAFFIC_TUPLE], &bmsg.data.traffic.tuple) < 0) {
            bcm_classify_dbg("dropped: malformed CL_ATTR_TRAFFIC_CLASS / tuple\n");
            return NL_SKIP;
        }
        if (tb_traffic[CL_TRAFFIC_CLASSIFIER_DATA] &&
            parse_cdata(tb_traffic[CL_TRAFFIC_CLASSIFIER_DATA], &bmsg.data.traffic.cdata) < 0) {
            bcm_classify_dbg("dropped: malformed traffic classifier data\n");
            return NL_SKIP;
        }
    }
    else if (tb[CL_ATTR_DEV_CLASS]) {
        struct nlattr *tb_dev[CL_DEV_MAX + 1];
        bmsg.type = BCM_CLASSIFY_MSG_DEV;
        if (nla_parse_nested(tb_dev, CL_DEV_MAX, tb[CL_ATTR_DEV_CLASS], dev_policy) < 0) {
            bcm_classify_dbg("dropped: malformed CL_ATTR_DEV_CLASS\n");
            return NL_SKIP;
        }
        if (tb_dev[CL_DEV_CLASSIFIER_DATA] &&
            parse_cdata(tb_dev[CL_DEV_CLASSIFIER_DATA], &bmsg.data.device.cdata) < 0) {
            bcm_classify_dbg("dropped: malformed device classifier data\n");
            return NL_SKIP;
        }

        if (tb_dev[CL_DEV_DEVICE_ID]) {
            /* function scope: the callback below dereferences it */
            device_id = nla_get_u64(tb_dev[CL_DEV_DEVICE_ID]);
            bmsg.data.device.dev.device_id = &device_id;
        }
        if (tb_dev[CL_DEV_MAC]) {
            bmsg.data.device.dev.mac = get_attr_payload(tb_dev[CL_DEV_MAC]);
        }
        /* Ignoring IP addrs array for brevity in generic lib unless explicitly requested,
           but structure is there for future implementations */
    }
    else if (tb[CL_ATTR_DB_ENTRY]) {
        struct nlattr *tb_db[CL_DB_MAX + 1];
        bmsg.type = BCM_CLASSIFY_MSG_DB;
        if (nla_parse_nested(tb_db, CL_DB_MAX, tb[CL_ATTR_DB_ENTRY], db_policy) < 0) {
            bcm_classify_dbg("dropped: malformed CL_ATTR_DB_ENTRY\n");
            return NL_SKIP;
        }
        if (tb_db[CL_DB_CLASSIFIER])
            bmsg.data.db.classifier = nla_get_string(tb_db[CL_DB_CLASSIFIER]);
        if (tb_db[CL_DB_TYPE])
            bmsg.data.db.type = nla_get_u16(tb_db[CL_DB_TYPE]);
        if (tb_db[CL_DB_ID])
            bmsg.data.db.id = nla_get_u32(tb_db[CL_DB_ID]);
        if (tb_db[CL_DB_NAME])
            bmsg.data.db.name = nla_get_string(tb_db[CL_DB_NAME]);
    }
    else {
        bcm_classify_dbg("dropped: no known top-level attribute (CLASS_TRAFFIC/DEV_CLASS/DB_ENTRY)\n");
        return NL_SKIP;
    }

    bcm_classify_dbg("accepted: type=%d cmd=%d, dispatching to callback (cb=%p)\n",
              bmsg.type, bmsg.cmd, ctx->cb);

    if (ctx->cb)
        ctx->cb(&bmsg, ctx->cb_arg);

    return NL_OK;
}

/*
 * Join the requested groups that are not joined yet. Called at init and
 * periodically from the receive loop, so a receiver started before the
 * bcm-classify family is registered still attaches once it appears.
 */
static void _bcm_classify_receiver_join(struct bcm_classify_ctx *ctx)
{
    int grp_ids[BCM_CLASSIFY_GRP_MAX];
    int family_id;
    int i, ret;

    if (bcm_classify_resolve_ids(&family_id, grp_ids) < 0) {
        bcm_classify_dbg("id resolve failed, requested_mask=0x%x joined_mask=0x%x\n",
                  ctx->join_mask, ctx->joined_mask);
        return;
    }
    ctx->family_id = family_id;

    for (i = 0; i < BCM_CLASSIFY_GRP_MAX; i++) {
        if (!(ctx->join_mask & BCM_CLASSIFY_GRP_BIT(i)) || (ctx->joined_mask & BCM_CLASSIFY_GRP_BIT(i)))
            continue;
        /* publishers can't address groups above 32, see bcm_classify_grp_mask() */
        if (!bcm_classify_grp_mask(grp_ids[i])) {
            bcm_classify_dbg("group '%s' not resolved, will retry\n", bcm_classify_grp_name(i));
            continue;
        }
        ret = nl_socket_add_membership(ctx->sock, grp_ids[i]);
        if (ret < 0) {
            bcm_classify_dbg("join group '%s' (id=%d) failed: %s%s\n",
                      bcm_classify_grp_name(i), grp_ids[i], nl_geterror(ret),
                      ret == -NLE_NOACCESS || ret == -NLE_PERM ?
                      " (permission denied)" : "");
            continue;
        }
        bcm_classify_dbg("joined group '%s' (id=%d)\n", bcm_classify_grp_name(i), grp_ids[i]);
        ctx->grp_bits |= bcm_classify_grp_mask(grp_ids[i]);
        ctx->joined_mask |= BCM_CLASSIFY_GRP_BIT(i);
    }

    if (ctx->joined_mask != ctx->join_mask)
        bcm_classify_dbg("partial join: requested_mask=0x%x joined_mask=0x%x\n",
                  ctx->join_mask, ctx->joined_mask);
}

static void _bcm_classify_receiver_close(struct bcm_classify_ctx *ctx)
{
    if (ctx->sock) {
        nl_socket_free(ctx->sock);
        ctx->sock = NULL;
    }
    if (ctx->ep_fd != -1) {
        close(ctx->ep_fd);
        ctx->ep_fd = -1;
    }
    ctx->joined_mask = 0;
    ctx->grp_bits = 0;
}

static int _bcm_classify_receiver_open(struct bcm_classify_ctx *ctx)
{
    struct epoll_event ev = { .events = EPOLLIN };
    int ret = 0;

    ctx->ep_fd = epoll_create1(0);
    if (ctx->ep_fd == -1)
        goto failed;

    ctx->sock = nl_socket_alloc();
    if (!ctx->sock)
        goto failed;

    nl_socket_set_msg_buf_size(ctx->sock, 8 * 1024);
    /*
     * nl_socket_disable_seq_check() only patches sk->s_cb, but nl_recvmsgs()
     * is called below with our own ctx->nl_cb, which never sees that change
     * and so keeps nl.c's strict "nlmsg_seq == s_seq_expect" check enabled.
     * Multicast publications aren't replies to any request of ours and their
     * seq numbers never match, so every one of them was rejected with
     * -NLE_SEQ_MISMATCH before ever reaching _bcm_classify_handle_msg(). That check
     * is only applied when auto-ack is enabled (see nl.c), so disabling
     * auto-ack (this is a listen-only socket, it never awaits a reply)
     * skips it regardless of which cb object is in use.
     */
    nl_socket_disable_seq_check(ctx->sock);
    nl_socket_disable_auto_ack(ctx->sock);

    ret = genl_connect(ctx->sock);
    if (ret)
        goto failed;

    nl_socket_set_nonblocking(ctx->sock);
    nl_socket_set_buffer_size(ctx->sock, RCV_BUF_SIZE, 0);

    ev.data.ptr = ctx->sock;
    if (epoll_ctl(ctx->ep_fd, EPOLL_CTL_ADD, nl_socket_get_fd(ctx->sock), &ev) < 0)
        goto failed;

    bcm_classify_dbg("socket opened, fd=%d ep_fd=%d\n", nl_socket_get_fd(ctx->sock), ctx->ep_fd);

    /* Not fatal if bcm-classify isn't registered yet, the receive loop retries */
    _bcm_classify_receiver_join(ctx);
    return 0;

failed:
    /* genl_connect() returns a libnl NLE_* code, everything else sets errno */
    bcm_classify_dbg("failed: nl err %s, std err %s\n", nl_geterror(ret), strerror(errno));
    _bcm_classify_receiver_close(ctx);
    return -1;
}

void bcm_classify_process_msg(bcm_classify_handle handle)
{
    struct bcm_classify_ctx *ctx = (struct bcm_classify_ctx *)handle;
    struct epoll_event ev;
    int ret;

    while (!__atomic_load_n(&ctx->stopping, __ATOMIC_ACQUIRE))
    {
        if (!ctx->sock) {
            usleep(POLL_TIMEOUT_MS * 1000);
            if (++ctx->retry_ticks >= JOIN_RETRY_TICKS) {
                ctx->retry_ticks = 0;
                _bcm_classify_receiver_open(ctx);
            }
            continue;
        }

        memset(&ev, 0, sizeof(ev));
        ret = epoll_wait(ctx->ep_fd, &ev, 1, POLL_TIMEOUT_MS);
        if (ret < 0) {
            if (errno != EINTR) {
                bcm_classify_dbg("epoll_wait failed: %s, reopening socket\n", strerror(errno));
                _bcm_classify_receiver_close(ctx);
            }
            continue;
        }

        if (ret == 0) {
            if (ctx->joined_mask != ctx->join_mask && ++ctx->retry_ticks >= JOIN_RETRY_TICKS) {
                ctx->retry_ticks = 0;
                _bcm_classify_receiver_join(ctx);
            }
            continue;
        }

        /*
         * Overruns (ENOBUFS, reported as NLE_NOMEM) and oversized datagrams
         * only lose messages; anything else means the socket is unusable.
         */
        ret = nl_recvmsgs(ctx->sock, ctx->nl_cb);
        if (ret < 0 && ret != -NLE_AGAIN) {
            if (ret == -NLE_NOMEM || ret == -NLE_MSG_TRUNC)
                bcm_classify_dbg("recv overrun (%s), some messages were dropped by the kernel\n",
                          nl_geterror(ret));
            else if (ret != -NLE_INTR) {
                bcm_classify_dbg("nl_recvmsgs failed: %s, reopening socket\n", nl_geterror(ret));
                _bcm_classify_receiver_close(ctx);
            }
        }
    }
}

bcm_classify_handle bcm_classify_receiver_init(unsigned int groups, bcm_classify_receiver_cb_t cb, void *cb_arg)
{
    struct bcm_classify_ctx *ctx;

    ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
        return NULL;

    ctx->cb = cb;
    ctx->cb_arg = cb_arg;
    ctx->ep_fd = -1;
    ctx->family_id = -1;
    ctx->join_mask = groups;

    bcm_classify_dbg("receiver init, requested groups: traffic=%d device=%d db=%d\n",
              !!(groups & BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC)),
              !!(groups & BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DEVICE)),
              !!(groups & BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB)));

    ctx->nl_cb = nl_cb_alloc(NL_CB_DEFAULT);
    if (!ctx->nl_cb) {
        free(ctx);
        return NULL;
    }
    nl_cb_set(ctx->nl_cb, NL_CB_VALID, NL_CB_CUSTOM, _bcm_classify_handle_msg, ctx);

    /* A socket failure here is retried by bcm_classify_process_msg() */
    _bcm_classify_receiver_open(ctx);

    return (bcm_classify_handle)ctx;
}

void bcm_classify_receiver_stop(bcm_classify_handle handle)
{
    struct bcm_classify_ctx *ctx = (struct bcm_classify_ctx *)handle;
    if (ctx)
        __atomic_store_n(&ctx->stopping, 1, __ATOMIC_RELEASE);
}

int bcm_classify_request_db_resync(bcm_classify_handle handle, const char *classifier, uint16_t type)
{
    struct bcm_classify_ctx *ctx = (struct bcm_classify_ctx *)handle;
    struct nl_msg *msg;
    struct nlattr *nest;
    struct sockaddr_nl dst;
    int grp_ids[BCM_CLASSIFY_GRP_MAX];
    int family_id;
    int ret;

    if (!ctx || !ctx->sock || !classifier)
        return -EINVAL;

    /* re-resolve rather than trust ctx->family_id/grp_bits: the db group
     * may not have joined yet if bcm-classify registered late */
    if (bcm_classify_resolve_ids(&family_id, grp_ids) < 0)
        return -ENODEV;
    if (!bcm_classify_grp_mask(grp_ids[BCM_CLASSIFY_GRP_DB])) {
        bcm_classify_dbg("db group not resolved yet, cannot request resync\n");
        return -ENODEV;
    }

    msg = nlmsg_alloc();
    if (!msg)
        return -ENOMEM;

    if (!genlmsg_put(msg, NL_AUTO_PORT, NL_AUTO_SEQ, family_id, 0,
                      NLM_F_REQUEST, CL_CMD_DB_GET, BCM_CLASSIFY_GENL_VERSION))
        goto out_error;

    nest = nla_nest_start(msg, CL_ATTR_DB_ENTRY);
    if (!nest)
        goto out_error;

    NLA_PUT_STRING(msg, CL_DB_CLASSIFIER, classifier);
    NLA_PUT_U16(msg, CL_DB_TYPE, type);
    nla_nest_end(msg, nest);

    memset(&dst, 0, sizeof(dst));
    dst.nl_family = AF_NETLINK;
    dst.nl_groups = bcm_classify_grp_mask(grp_ids[BCM_CLASSIFY_GRP_DB]);
    nlmsg_set_dst(msg, &dst);

    ret = nl_send_auto(ctx->sock, msg);
    nlmsg_free(msg);
    if (ret < 0) {
        bcm_classify_dbg("db resync request for classifier='%s' type=%u failed: %s\n",
                  classifier, type, nl_geterror(ret));
        return ret;
    }
    bcm_classify_dbg("db resync request for classifier='%s' type=%u sent\n", classifier, type);
    return 0;

nla_put_failure:
out_error:
    nlmsg_free(msg);
    return -1;
}

void bcm_classify_receiver_disconnect(bcm_classify_handle handle)
{
    struct bcm_classify_ctx *ctx = (struct bcm_classify_ctx *)handle;
    if (ctx) {
        _bcm_classify_receiver_close(ctx);
        if (ctx->nl_cb) nl_cb_put(ctx->nl_cb);
        free(ctx);
    }
}
