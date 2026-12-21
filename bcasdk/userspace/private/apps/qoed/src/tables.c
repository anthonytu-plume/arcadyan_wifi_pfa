/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <stdarg.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <qoed_local.h>
#include <list.h>
#include <hashtable.h>
#include <util.h>
#include <inttypes.h>
#include <telemetry.h>

/* --- variables --- */
DEFINE_TABLE(devices,		3);
DEFINE_TABLE(conntracks,	8);
DEFINE_TABLE(traffic_insts,	6);
DEFINE_LIST(rules);
DEFINE_LIST(interfaces);
DEFINE_LIST_RWLOCK(ipc_clients);
LIST_HEAD(rules_by_priority);
LIST_HEAD(active_tis);
struct qos_rule *catchall;
struct qos_rule default_catchall = {
	.combine	= 1,
	.bw		= { .min = 1000000 },
	.eg_prio	= EG_PRIO_NORMAL,
	.refcount	= { .counter = 1 },
};

static struct specificity_group specificities[__MATCHER_MAX_BIT + 1] = {
	[MATCHER_MAC_BIT] = {100, 1},
	/* app and dev classifier bits are filled dynamically at tables_init */
};

static u64 ct_next_id;
static u64 ti_next_id;

/* --- functions --- */
static char
*__format_device(struct device *entry, char *sep, int use_names, int concise)
{
	static char __thread buf[1024];
	const struct dev_classifier *mod;
	char *t = buf;
	char *start;
	char ip_str[64];
	char ip6_str[64];
	const char *addr;
	const char *addr6;
	const void *d;
	int i;

	if (!entry) {
		t += sprintf(t, "(null)");
		return buf;
	}

	if (!concise) {
		addr	= inet_ntop(AF_INET, &entry->ip4, ip_str,
				    sizeof(ip_str));
		addr6	= inet_ntop(AF_INET6, &entry->ip6, ip6_str,
				    sizeof(ip6_str));
	}

	t += sprintf(t, "[");
	start = t;
#define field(str, ...)	__field(&t, start, sep, str, ##__VA_ARGS__)
	if (entry->ndi_id == NDI_ID_INVALID)
		field("ndi_id=(null)");
	else
		field("ndi_id=%u",	entry->ndi_id);
	field("mac=%s",			format_mac(entry->mac));
	if (concise)
		goto out;
	field("ip=%s",		addr);
	field("ip6=%s",		addr6);
	field("name=%s",	entry->name);
	field("hostname=%s",	entry->hostname);
	for_each_dev_classifier(mod, i) {
		d = dev_classifier_get_data_const(&entry->classifiers, i);

		if (mod->format)
			field("%s=[%s]", mod->name, mod->format(d, concise));
	}
	field("online=%d",		entry->online);
	if (entry->actual_dev_id == DEV_ID_INVALID)
		field("actual_dev=(null)");
	else
		field("actual_dev=%" U64,	entry->actual_dev_id);
	field("ndi_flags=0x%" x64,		entry->ndi_flags);
#undef field

out:
	t += sprintf(t, "]");
	return buf;
}

char *format_device(struct device *entry)
{
	return __format_device(entry, ", ", 1, 0);
}

char *format_device_concise(struct device *entry)
{
	return __format_device(entry, ", ", 1, 1);
}

static int hash_device(u8 *mac)
{
	return *((u32 *)&mac[0]) ^ *((u16 *)&mac[4]);
}

static struct device *__find_device_by_mac(u8 *mac, int allow_zero)
{
	struct device *entry;
	u32 key = hash_device(mac);

	if (!allow_zero && is_zero_ether_addr(mac))
		return NULL;

	table_for_each_possible(devices, entry, node, key) {
		if (ether_addr_equal(entry->mac, mac))
			return entry;
	}

	return NULL;
}

static struct device *_find_device_by_mac(u8 *mac, int allow_zero)
{
	struct device *entry;

	pthread_mutex_lock(&devices.lock);
	entry = __find_device_by_mac(mac, allow_zero);
	get(device, entry);
	pthread_mutex_unlock(&devices.lock);

	return entry;
}

struct device *find_device_by_mac(u8 *mac)
{
	return _find_device_by_mac(mac, 0);
}

struct device *find_device_by_mac_allow_zero(u8 *mac)
{
	return _find_device_by_mac(mac, 1);
}

static struct device *__find_device_by_id(u32 id)
{
	struct device *entry;
	int bkt;

	if (id == NDI_ID_INVALID)
		return NULL;

	table_for_each_entry(devices, bkt, entry, node) {
		if (entry->ndi_id == id)
			return entry;
	}

	return NULL;
}

struct device *find_device_by_id(u32 id)
{
	struct device *entry;

	pthread_mutex_lock(&devices.lock);
	entry = __find_device_by_id(id);
	get(device, entry);
	pthread_mutex_unlock(&devices.lock);

	return entry;
}

struct device *alloc_device(void)
{
	struct device *entry;

	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->actual_dev_id	= DEV_ID_INVALID;
	entry->ndi_id		= NDI_ID_INVALID;
	entry->online		= (u8)(-1);
	entry->last_stats_epoch	= atomic_read(&stats_epoch);

	INIT_LIST_HEAD(&entry->llapi.conntracks);
	INIT_LIST_HEAD(&entry->llapi.settings);

out:
	return entry;
}

int add_device(struct device *entry)
{
	u32 key = hash_device(entry->mac);

	notice("%s\n", format_device(entry));

	INIT_HLIST_NODE(&entry->node);
	get(device, entry);

	pthread_mutex_lock(&devices.lock);
	table_add(&entry->node, key, devices);
	devices.size++;
	debug("table size %lu\n", devices.size);
	pthread_mutex_unlock(&devices.lock);

	return 0;
}

void rehash_device(struct device *entry)
{
	u32 key;

	key = hash_device(entry->mac);

	pthread_mutex_lock(&devices.lock);
	hash_del(&entry->node);
	table_add(&entry->node, key, devices);
	pthread_mutex_unlock(&devices.lock);
}

void delete_device(struct device *entry)
{
	notice("%s\n", format_device(entry));

	pthread_mutex_lock(&devices.lock);
	hash_del(&entry->node);
	devices.size--;
	debug("table size %lu\n", devices.size);
	pthread_mutex_unlock(&devices.lock);

	if (entry->name)
		free(entry->name);
	entry->name = NULL;

	put(device, entry);
}

static void free_device(struct device *entry)
{
	const struct dev_classifier *mod;
	void *d;
	int i;

	free(entry->hostname);
	free(entry->name);
	free(entry->intf);

	for_each_dev_classifier(mod, i) {
		if (!mod->on_device_free)
			continue;

		d = dev_classifier_get_data(&entry->classifiers, i);
		mod->on_device_free(d);
	}

	free(entry);
}

DEFINE_OB_REFCOUNT(device, struct device, free_device);

static char *__format_traffic_inst(struct traffic_inst *entry, char *sep,
				   int use_names, int concise)
{
	static char __thread buf[1024];
	const struct app_classifier *mod;
	const void *d;
	char *t = buf;
	char *start;
	int i;

	t += sprintf(t, "[");
	start = t;

	if (!entry) {
		t += sprintf(t, "null");
		goto out;
	}

#define field(str, ...)	__field(&t, start, sep, str, ##__VA_ARGS__)
	field("ti=%" U64, entry->id);
	for_each_app_classifier(mod, i) {
		d = app_classifier_get_data_const(&entry->classifiers, i);

		if (mod->format)
			field("%s=%s", mod->name, mod->format(d, concise));
	}
	if (concise) {
		if (entry->dev)
			field("dev=%u", entry->dev->ndi_id);
		else
			field("dev=(null)");
	} else {
		field("dev=%s", __format_device(entry->dev, " ", use_names, 1));
		field("rule=%s", format_rule(entry->rule));
	}
#undef field

out:
	t += sprintf(t, "]");

	return buf;
}

char *format_traffic_inst(struct traffic_inst *entry)
{
	return __format_traffic_inst(entry, ", ", 1, 0);
}

char *format_traffic_inst_concise(struct traffic_inst *entry)
{
	return __format_traffic_inst(entry, ", ", 1, 1);
}

static unsigned int hash_ti_key(const struct classifier_app *key,
			       struct device *dev)
{
	const struct app_classifier *mod;
	const void *data;
	unsigned int h = (u32)((unsigned long)dev);
	int i;

	for_each_app_classifier(mod, i) {
		data = app_classifier_get_data_const(key, i);

		if (mod->hash)
			h ^= mod->hash(data);
		else
			h ^= classifier_hash(mod->fields, mod->num_fields,
					     data);
	}
	return h;
}

struct traffic_inst *find_traffic_inst_by_id(u64 id)
{
	struct traffic_inst *entry;
	int bkt;

	pthread_mutex_lock(&traffic_insts.lock);
	table_for_each_entry(traffic_insts, bkt, entry, node) {
		if (entry->id == id)
			goto out;
	}
	entry = NULL;

out:
	get(traffic_inst, entry);
	pthread_mutex_unlock(&traffic_insts.lock);
	return entry;
}

static int ti_key_match(const struct classifier_app *key,
			const struct classifier_app *ti_data)
{
	const struct app_classifier *mod;
	const void *a, *b;
	int i;

	for_each_app_classifier(mod, i) {
		a = app_classifier_get_data_const(key, i);
		b = app_classifier_get_data_const(ti_data, i);

		if (mod->cmp) {
			if (mod->cmp(a, b))
				return 0;
		} else {
			if (classifier_cmp(mod->fields, mod->num_fields, a, b))
				return 0;
		}
	}
	return 1;
}

static struct traffic_inst
*__find_traffic_inst(const struct classifier_app *key, struct device *dev)
{
	struct traffic_inst *entry;
	unsigned int h = hash_ti_key(key, dev);

	table_for_each_possible(traffic_insts, entry, node, h) {
		if (ti_key_match(key, &entry->classifiers) &&
		    entry->dev == dev)
			return entry;
	}

	return NULL;
}

struct traffic_inst *find_or_alloc_traffic_inst(const struct classifier_app *key,
						struct device *dev)
{
	struct traffic_inst *entry;
	int is_new = 0;

	if (!dev)
		return NULL;

	pthread_mutex_lock(&traffic_insts.lock);
	entry = __find_traffic_inst(key, dev);
	if (entry)
		goto out;

	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;
	is_new = 1;

	entry->id		= ti_next_id++;
	entry->classifiers	= *key;
	entry->dev		= dev;
	entry->last_stats_epoch	= atomic_read(&stats_epoch);
	get(device, dev);
	INIT_HLIST_NODE(&entry->node);
	INIT_LIST_HEAD(&entry->active_node);
	INIT_LIST_HEAD(&entry->conntracks);

	get(traffic_inst, entry);
	entry->rule = match_rule(entry);
	table_add(&entry->node, hash_ti_key(key, dev), traffic_insts);
	traffic_insts.size++;
	info("%s\n", format_traffic_inst(entry));
	debug("list size %lu\n", traffic_insts.size);

out:
	get(traffic_inst, entry);
	pthread_mutex_unlock(&traffic_insts.lock);

	if (is_new)
		check_event_rules(entry, EVR_TYPE_TRAFFIC_INST, EVR_ACT_NEW);

	return entry;
}

int traffic_inst_add_conntrack(struct traffic_inst *ti, struct conntrack *ct)
{
	int resort_needed = 0;

	get(conntrack, ct);
	get(traffic_inst, ti);

	pthread_mutex_lock(&traffic_insts.lock);
	pthread_mutex_lock(&conntracks.lock);
	ct->ti = ti;
	if (ti) {
		/* if this conntrack is the first entry in the traffic inst,
		 * add it to the active traffic insts and trigger a re-sort
		 */
		if (list_empty(&ti->conntracks)) {
			list_add_tail(&ti->active_node, &active_tis);
			resort_needed = 1;
		}
		get(conntrack, ct);

		debug("adding ct=%" U64 " to ti=%" U64 "\n", ct->id, ti->id);
		list_add_tail(&ct->ti_node, &ti->conntracks);
		set_bit(TI_NEEDS_UPDATE_BIT, &ti->flags);
		if (ct_on_wan(ct) && !ct_ignore_ds_qos(ct))
			atomic_inc(&ti->wan_ct_count);

		if (resort_needed)
			notice("%s is now active\n", format_traffic_inst(ti));
	}
	pthread_mutex_unlock(&conntracks.lock);

	llapi_add_conntrack(ct);
	pthread_mutex_unlock(&traffic_insts.lock);

	telemetry_add_conntrack(ct);

	if (resort_needed)
		qos_queue_event(EVT_TI_RESORT, NULL);
	else
		qos_queue_event(EVT_CT_PROGRAM, ct);

	put(traffic_inst, ti);
	put(conntrack, ct);

	return 0;
}

int traffic_inst_remove_conntrack(struct conntrack *ct)
{
	struct traffic_inst *ti;
	int resort_needed = 0;

	get(conntrack, ct);

	/* Don't remove the conntrack from telemetry here. Let the last update
	 * go to clients first, and only then remove the conntrack.
	 */
	llapi_delete_conntrack(ct);

	pthread_mutex_lock(&traffic_insts.lock);
	pthread_mutex_lock(&conntracks.lock);
	ti = ct->ti;
	ct->ti = NULL;

	if (!list_empty(&ct->ti_node)) {
		if (ti) {
			debug("removing ct=%" U64 " from=ti %" U64 "\n",
			      ct->id, ti->id);
		} else {
			error("removing ct=%" U64 " from=ti (null)\n", ct->id);
		}
		list_del_init(&ct->ti_node);
		if (ti && ct_on_wan(ct) && !ct_ignore_ds_qos(ct))
			atomic_dec(&ti->wan_ct_count);
		put(conntrack, ct);
	}
	pthread_mutex_unlock(&conntracks.lock);

	/* update old ti with stats */
	if (ti) {
		add_ct_stats_relative(ct, &ti->stats);
		restart_ct_stats(ct);
	}

	/* if this is the last conntrack on the active list, remove the traffic
	 * inst from the list of active entries and trigger a re-sort
	 */
	if (ti && list_empty(&ti->conntracks)) {
		notice("%s is now inactive\n", format_traffic_inst(ti));
		list_del_init(&ti->active_node);
		resort_needed = 1;
	}
	pthread_mutex_unlock(&traffic_insts.lock);

	put(conntrack, ct);

	if (resort_needed)
		qos_queue_event(EVT_TI_RESORT, NULL);

	return 0;
}

static void __delete_traffic_inst(struct traffic_inst *entry)
{
	hash_del(&entry->node);
	traffic_insts.size--;
	debug("list size %lu\n", traffic_insts.size);
	put(traffic_inst, entry);
}

void delete_traffic_inst(struct traffic_inst *entry)
{
	get(traffic_inst, entry);

	info("%s\n", format_traffic_inst(entry));

	pthread_mutex_lock(&traffic_insts.lock);
	__delete_traffic_inst(entry);
	pthread_mutex_unlock(&traffic_insts.lock);

	check_event_rules(entry, EVR_TYPE_TRAFFIC_INST, EVR_ACT_DEL);

	put(traffic_inst, entry);
}

static void free_traffic_inst(struct traffic_inst *entry)
{
	put(device, entry->dev);
	free(entry);
}

DEFINE_OB_REFCOUNT(traffic_inst, struct traffic_inst, free_traffic_inst);

static char *__format_conntrack_tuple(struct ct_tuple *entry)
{
	static char __thread buf[256];
	char src[INET6_ADDRSTRLEN], dst[INET6_ADDRSTRLEN];
	char *t = buf;

	src[0] = 0;
	dst[0] = 0;

	inet_ntop(entry->family, &entry->src.ip, src, sizeof(src));
	inet_ntop(entry->family, &entry->dst.ip, dst, sizeof(dst));

	t += sprintf(t, "%s [%d] -> %s [%d]", src, entry->src.port, dst,
		     entry->dst.port);
	t += sprintf(t, " proto %d", entry->proto);

	return buf;
}

char *format_conntrack_tuple(struct ct_tuple *entry)
{
	return __format_conntrack_tuple(entry);
}

char *format_conntrack_tuple_dir(struct ct_tuple *entry, int dir)
{
	static char __thread buf[256];
	struct ct_tuple_dir *tuple_dir;
	char addr[INET6_ADDRSTRLEN];

	addr[0] = 0;
	tuple_dir = dir ? &entry->dst : &entry->src;
	inet_ntop(entry->family, &tuple_dir->ip, addr, sizeof(addr));

	sprintf(buf, "%s [%d] proto %d", addr, tuple_dir->port, entry->proto);

	return buf;
}

static char *__format_conntrack(struct conntrack *entry, char *sep,
				int use_names, int concise)
{
	static char __thread buf[1024];
	char *t = buf;
	char *start;

	t += sprintf(t, "[");
	start = t;
#define field(str, ...)	__field(&t, start, sep, str, ##__VA_ARGS__)
	field("ct=%" U64, entry->id);
	if (concise) {
		if (entry->ti)
			field("ti=%" U64, entry->ti->id);
		else
			field("ti=(null)");
	} else {
		field("%s", __format_conntrack_tuple(&entry->orig.tuple));
		field("%s",
		      __format_traffic_inst(entry->ti, " ", use_names, 1));
		field("flags=0x%lX", entry->flags);
	}
#undef field
	t += sprintf(t, "]");

	return buf;
}

char *format_conntrack(struct conntrack *entry)
{
	return __format_conntrack(entry, ", ", 1, 0);
}

char *format_conntrack_concise(struct conntrack *entry)
{
	return __format_conntrack(entry, ", ", 1, 1);
}

static unsigned int hash_ct_tuple(struct ct_tuple *tuple)
{
	unsigned int key = 0;

	key ^= (tuple->family << 8) | tuple->proto;
	key ^= (tuple->src.port << 16) | (tuple->dst.port);
	if (tuple->family == AF_INET6)
		key ^= tuple->src.ip.v6.s6_addr32[3];
	else
		key ^= tuple->src.ip.v4.s_addr;

	return key;
}

static void
__add_ct_stats(struct conntrack *ct, struct stats *dest, int relative)
{
	struct stats_dir *orig, *repl;

	if (ct_orig_is_wan(ct)) {
		orig = &dest->ds;
		repl = &dest->us;
	} else if (ct_repl_is_wan(ct)) {
		orig = &dest->us;
		repl = &dest->ds;
	} else {
		orig = &dest->orig;
		repl = &dest->repl;
	}

	orig->pkts	+= ct->orig.stats.pkts;
	orig->bytes	+= ct->orig.stats.bytes;
	repl->pkts	+= ct->repl.stats.pkts;
	repl->bytes	+= ct->repl.stats.bytes;

	if (relative) {
		orig->pkts	-= ct->orig.stats_start.pkts;
		orig->bytes	-= ct->orig.stats_start.bytes;
		repl->pkts	-= ct->repl.stats_start.pkts;
		repl->bytes	-= ct->repl.stats_start.bytes;
	}
}

void add_ct_stats_relative(struct conntrack *ct, struct stats *dest)
{
	__add_ct_stats(ct, dest, 1);
}

void add_ct_stats_absolute(struct conntrack *ct, struct stats *dest)
{
	__add_ct_stats(ct, dest, 0);
}

void restart_ct_stats(struct conntrack *ct)
{
	memcpy(&ct->orig.stats_start, &ct->orig.stats,
	       sizeof(ct->orig.stats_start));
	memcpy(&ct->repl.stats_start, &ct->repl.stats,
	       sizeof(ct->repl.stats_start));
}

static struct conntrack *__find_conntrack(struct ct_tuple *tuple)
{
	struct conntrack *entry;
	unsigned int key = hash_ct_tuple(tuple);

	table_for_each_possible(conntracks, entry, node, key) {
		if (memcmp(&entry->orig.tuple, tuple, sizeof(*tuple)) == 0)
			goto out;
	}
	entry = NULL;

out:
	return entry;
}

struct conntrack *find_conntrack(struct ct_tuple *tuple)
{
	struct conntrack *entry;

	pthread_mutex_lock(&conntracks.lock);
	entry = __find_conntrack(tuple);
	get(conntrack, entry);
	pthread_mutex_unlock(&conntracks.lock);

	return entry;
}

struct conntrack *find_conntrack_by_id(u64 id)
{
	struct conntrack *entry;
	int bkt;

	pthread_mutex_lock(&conntracks.lock);
	table_for_each_entry(conntracks, bkt, entry, node) {
		if (entry->id == id)
			goto out;
	}
	entry = NULL;

out:
	get(conntrack, entry);
	pthread_mutex_unlock(&conntracks.lock);
	return entry;
}

struct conntrack *find_or_alloc_conntrack(struct ct_tuple *orig,
					  struct ct_tuple *repl)
{
	struct conntrack *entry;

	pthread_mutex_lock(&conntracks.lock);
	entry = __find_conntrack(orig);
	if (entry)
		goto out;

	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	memcpy(&entry->orig.tuple, orig, sizeof(*orig));
	if (repl)
		memcpy(&entry->repl.tuple, repl, sizeof(*repl));
	INIT_HLIST_NODE(&entry->node);
	INIT_LIST_HEAD(&entry->ti_node);
	INIT_LIST_HEAD(&entry->telemetry_node);
	INIT_LIST_HEAD(&entry->ll_node);
	pthread_mutex_init(&entry->lock, NULL);

	get(conntrack, entry);
	/* note: no explicit overlap checking is added here. We assume
	 * conntracks are not both simultaneously long-lasting and recycled
	 * quickly enough to exhaust the entire u64 id space, so an overlap is
	 * very unlikely. In the worst case, this just means the UI will have a
	 * bug display overlapping conntracks.
	 */
	entry->id = ct_next_id++;
	table_add(&entry->node, hash_ct_tuple(orig), conntracks);
	conntracks.size++;
	info("%s\n", format_conntrack(entry));
	debug("table size %lu\n", conntracks.size);

out:
	get(conntrack, entry);
	pthread_mutex_unlock(&conntracks.lock);
	return entry;
}

int conntrack_change_traffic_inst(struct conntrack *ct,
				  struct ti_change *change)
{
	struct traffic_inst *ti;
	struct classifier_app old = {};
	struct classifier_app next = {};
	const struct app_classifier __maybe_unused *mod;
	int i, ret = 0;

	pthread_mutex_lock(&ct->lock);
	if (hlist_unhashed(&ct->node))
		goto out;

	if (ct->ti)
		old = ct->ti->classifiers;

	next = old;

	for_each_app_classifier(mod, i) {
		if (!test_bit(i, &change->__set_mask))
			continue;
		memcpy(app_classifier_get_data(&next, i),
		       app_classifier_get_data_const(&change->classifiers, i),
		       app_classifier_sizes[i]);
	}

	/* if nothing's changed, no need to continue */
	ti = ct->ti;
	if (!memcmp(&old, &next, sizeof(old)) && ti && ti->dev == ct->dev)
		goto out;

	ti = find_or_alloc_traffic_inst(&next, ct->dev);

	/* if the traffic inst allocation failed for some reason and we're not
	 * actually doing anything, just return
	 */
	if (ti == ct->ti) {
		put(traffic_inst, ti);
		goto out;
	}

	info("ct %s changing from %s", format_conntrack_concise(ct),
	     format_traffic_inst_concise(ct->ti));
	info_cont(" to %s\n", format_traffic_inst_concise(ti));

	get(conntrack, ct);
	traffic_inst_remove_conntrack(ct);
	traffic_inst_add_conntrack(ti, ct);
	put(conntrack, ct);

	put(traffic_inst, ti);
	ret = 1;

out:
	pthread_mutex_unlock(&ct->lock);
	return ret;
}

void delete_conntrack(struct conntrack *entry)
{
	struct traffic_inst *ti;
	struct device *dev;

	pthread_mutex_lock(&entry->lock);
	if (hlist_unhashed(&entry->node)) {
		pthread_mutex_unlock(&entry->lock);
		return;
	}

	ti = entry->ti;
	get(traffic_inst, ti);
	dev = entry->dev;
	get(device, dev);

	info("%s\n", format_conntrack_concise(entry));

	/* coverity[lock_order:FALSE] conntrack and ipc client mutexes are distinct */
	check_event_rules(entry, EVR_TYPE_CONNTRACK, EVR_ACT_DEL);
	traffic_inst_remove_conntrack(entry);

	pthread_mutex_lock(&conntracks.lock);
	hash_del(&entry->node);
	conntracks.size--;
	debug("table size %lu\n", conntracks.size);
	pthread_mutex_unlock(&conntracks.lock);

	pthread_mutex_lock(&devices.lock);
	if (dev)
		add_ct_stats_absolute(entry, &dev->stats);
	pthread_mutex_unlock(&devices.lock);

	if (ti && list_empty(&ti->conntracks))
		qos_queue_event(EVT_TI_RESORT, NULL);

	put(device, dev);
	put(traffic_inst, ti);
	pthread_mutex_unlock(&entry->lock);
	put(conntrack, entry);
}

static void free_conntrack(struct conntrack *entry)
{
	put(traffic_inst, entry->ti);
	put(device, entry->dev);
	pthread_mutex_destroy(&entry->lock);

	free(entry);
}

DEFINE_OB_REFCOUNT(conntrack, struct conntrack, free_conntrack);

static long __matcher_match_dev(struct matcher *m, struct device *dev)
{
	const struct dev_classifier *mod;
	const void *a, *b;
	long matches = 0;
	int bit_base, ret, i, j;

	if (!dev)
		return 0;

	if (test_bit(MATCHER_MAC_BIT, &m->__set_mask)) {
		if (!ether_addr_equal(dev->mac, m->mac))
			return -1;
		set_bit(MATCHER_MAC_BIT, &matches);
	}

	for_each_dev_classifier(mod, i) {
		a = dev_classifier_get_data_const(&m->dev, i);
		b = dev_classifier_get_data_const(&dev->classifiers, i);
		bit_base = mod->bit_base;

		if (!mod->num_fields)
			continue;

		ret = classifier_match(mod->fields, mod->num_fields,
				       a, m->__set_mask, bit_base, b);
		if (ret == -1)
			return -1;
		if (!ret)
			continue;
		for (j = 0; j < mod->num_fields; j++) {
			if (test_bit(bit_base + j, &m->__set_mask))
				set_bit(bit_base + j, &matches);
		}
	}

	return matches;
}

static long __matcher_match_ti(struct matcher *m, struct traffic_inst *ti)
{
	const struct app_classifier *mod;
	const void *a, *b;
	long matches = 0;
	int ret, bit_base, i, j;

	if (!ti)
		return 0;

	for_each_app_classifier(mod, i) {
		a = app_classifier_get_data_const(&m->classifiers, i);
		b = app_classifier_get_data_const(&ti->classifiers, i);
		bit_base = mod->bit_base;

		if (mod->match) {
			ret = mod->match(a, m->__set_mask, bit_base, b);
		} else {
			ret = classifier_match(mod->fields, mod->num_fields,
					       a, m->__set_mask, bit_base, b);
		}

		if (ret == -1)
			return -1;
		if (!ret)
			continue;
		for (j = 0; j < mod->num_fields; j++) {
			if (test_bit(bit_base + j, &m->__set_mask))
				set_bit(bit_base + j, &matches);
		}
	}

	ret = __matcher_match_dev(m, ti->dev);
	if (ret == -1)
		return ret;
	matches |= ret;

	return matches;
}

static long __matcher_match_ct(struct matcher *m, struct conntrack *ct)
{
	return __matcher_match_ti(m, ct->ti);
}

static long matcher_match_dev(struct matcher *m, void *data)
{
	long match = __matcher_match_dev(m, data);

	trace("match %lx for %s\n", match, format_device_concise(data));
	return match;
}

static long matcher_match_ti(struct matcher *m, void *data)
{
	long match = __matcher_match_ti(m, data);

	trace("match %lx for %s\n", match, format_traffic_inst_concise(data));
	return match;
}

static long matcher_match_ct(struct matcher *m, void *data)
{
	long match = __matcher_match_ct(m, data);

	trace("match %lx for %s\n", match, format_conntrack_concise(data));
	return match;
}

static long (*matcher_fns[])(struct matcher *m, void *data) = {
	[EVR_TYPE_TRAFFIC_INST]	= matcher_match_ti,
	[EVR_TYPE_CONNTRACK]	= matcher_match_ct,
	[EVR_TYPE_DEVICE]	= matcher_match_dev,
};

void check_event_rules(void *data, int type, int action)
{
	struct ipc_client *client;
	struct event_rule_matcher *m;
	long match;

	pthread_rwlock_rdlock(&ipc_clients.lock);
	list_for_each_entry(client, &ipc_clients.head, node) {
		pthread_mutex_lock(&client->lock);
		list_for_each_entry(m, &client->event_rules, node) {
			if (m->type != type)
				continue;

			match = matcher_fns[type](&m->matcher, data);
			if (!match || match == -1)
				continue;

			publish_event_rule_event(client, type, action, data,
						 m);
		}
		pthread_mutex_unlock(&client->lock);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);
}

static void print_field_value(struct field_printer *fp,
			      const struct classifier_field *field,
			      const void *p)
{
	switch (field->type) {
	case FIELD_U8:
		field_sprintf(fp, "%s=%u", field->key, *(const u8 *)p);
		break;
	case FIELD_U16:
		field_sprintf(fp, "%s=%u", field->key, *(const u16 *)p);
		break;
	case FIELD_U32:
		field_sprintf(fp, "%s=%u", field->key, *(const u32 *)p);
		break;
	case FIELD_U64:
		field_sprintf(fp, "%s=%" U64, field->key, *(const u64 *)p);
		break;
	default:
		field_sprintf(fp, "%s=unknown_field", field->key);
		break;
	}
}

static void print_matcher_group(struct field_printer *outer,
				const char *prefix,
				const struct classifier_field *fields,
				int num_fields,
				unsigned long set_mask, int bit_base,
				const void *data)
{
	char inner_buf[128];
	struct field_printer inner = {
		.cur = inner_buf, .sep_start = inner_buf,
		.separator = ", ", .buf = inner_buf,
	};
	int j;

	for (j = 0; j < num_fields; j++) {
		if (!test_bit(bit_base + j, &set_mask))
			continue;
		print_field_value(&inner, &fields[j],
				  (const char *)data + fields[j].data_offset);
	}
	if (inner.cur == inner_buf)
		return;
	field_sprintf(outer, "%s [%s]", prefix, inner_buf);
}

char *format_rule(struct qos_rule *r)
{
	static __thread char __fmt[512];
	struct field_printer fp = {
		.cur = __fmt, .sep_start = __fmt, .separator = ", ",
		.fields_start = __fmt, .fields_end = __fmt, .buf = __fmt,
	};
	const struct app_classifier *amod;
	const struct dev_classifier *dmod;
	struct matcher *m;
	const void *data;
	char prefix[64];
	int i;

	if (!r) {
		field_sprintf(&fp, "[nil]");
		return __fmt;
	}

	m = &r->matcher;
	field_sprintf(&fp, "[");
	field_restart_separator(&fp);

	for_each_app_classifier(amod, i) {
		data = app_classifier_get_data_const(&m->classifiers, i);
		print_matcher_group(&fp, amod->name, amod->fields,
				    amod->num_fields, m->__set_mask,
				    amod->bit_base, data);
	}
	for_each_dev_classifier(dmod, i) {
		data = dev_classifier_get_data_const(&m->dev, i);
		snprintf(prefix, sizeof(prefix), "dev_%s", dmod->name);
		print_matcher_group(&fp, prefix, dmod->fields, dmod->num_fields,
				    m->__set_mask, dmod->bit_base, data);
	}
	if (test_bit(MATCHER_MAC_BIT, &m->__set_mask))
		field_sprintf(&fp, "mac=%s", format_mac(m->mac));
	if (r == catchall)
		field_sprintf(&fp, "catchall");

	field_restart_separator(&fp);
	field_sprintf(&fp, " -- ");
	field_restart_separator(&fp);

	if (test_bit(RULE_COMBINE_BIT, &r->__set_mask) && !r->combine)
		field_sprintf(&fp, "combined");
	if (test_bit(RULE_BW_MIN_BIT, &r->__set_mask) ||
	    test_bit(RULE_BW_MAX_BIT, &r->__set_mask)) {
		char bw_buf[64];
		struct field_printer bw = {
			.cur = bw_buf, .sep_start = bw_buf,
			.separator = ", ", .buf = bw_buf,
		};

		if (test_bit(RULE_BW_MIN_BIT, &r->__set_mask))
			field_sprintf(&bw, "%" U64, r->bw.min);
		if (test_bit(RULE_BW_MAX_BIT, &r->__set_mask))
			field_sprintf(&bw, "%" U64, r->bw.max);
		field_sprintf(&fp, "bw [%s]", bw_buf);
	}
	if (test_bit(RULE_EG_PRIO_BIT, &r->__set_mask))
		field_sprintf(&fp, "egress priority %d", r->eg_prio);
	if (test_bit(RULE_DATA_RATE_BIT, &r->__set_mask))
		field_sprintf(&fp, "data rate %u", r->data_rate);
	if (test_bit(RULE_SVC_INTERVAL_BIT, &r->__set_mask))
		field_sprintf(&fp, "service interval %u", r->svc_interval);
	if (test_bit(RULE_DSCP_BIT, &r->__set_mask))
		field_sprintf(&fp, "dscp 0x%x", r->dscp);
	field_sprintf(&fp, "priority %d", r->__priority);
	field_sprintf(&fp, "specificity %d", r->__specificity);

	field_restart_separator(&fp);
	field_sprintf(&fp, "]");

	return __fmt;
}

static int rule_specificity(struct qos_rule *rule)
{
	int groups[3] = {0};
	int i;

	for (i = 0; i < ARRAY_SIZE(specificities); i++) {
		int gid = specificities[i].group;

		if (!test_bit(i, &rule->matcher.__set_mask))
			continue;
		groups[gid] += specificities[i].value;
		groups[gid]  = MIN(100, groups[gid]);
	}

	return groups[0] + MAX(groups[1], groups[2]);
}

void add_rule(struct qos_rule *entry, unsigned int priority)
{
	entry->__priority = priority;
	entry->__specificity = rule_specificity(entry);

	notice("%s\n", format_rule(entry));

	if (!test_bit(RULE_COMBINE_BIT, &entry->__set_mask)) {
		debug("no combine field set - default to combining\n");
		entry->combine = 1;
	}
	if (!test_bit(RULE_EG_PRIO_BIT, &entry->__set_mask)) {
		debug("no egress priority set - default to normal\n");
		entry->eg_prio = EG_PRIO_NORMAL;
	}

	INIT_LIST_HEAD(&entry->node);
	INIT_LIST_HEAD(&entry->prio_node);
	get(rule, entry);

	pthread_mutex_lock(&rules.lock);
	list_add_tail(&entry->node, &rules.head);
	list_add_tail(&entry->prio_node, &rules_by_priority);
	rules.size++;
	debug("table size %lu\n", rules.size);
	pthread_mutex_unlock(&rules.lock);
}

static int rule_cmp_priority(struct list_head *_a, struct list_head *_b)
{
	struct qos_rule *a = list_entry(_a, struct qos_rule, prio_node);
	struct qos_rule *b = list_entry(_b, struct qos_rule, prio_node);

	return a->__priority - b->__priority;
}

static int rule_cmp_specificity(struct list_head *_a, struct list_head *_b)
{
	struct qos_rule *a = list_entry(_a, struct qos_rule, node);
	struct qos_rule *b = list_entry(_b, struct qos_rule, node);

	return b->__specificity - a->__specificity;
}

void sort_rules(void)
{
	struct qos_rule *r;

	pthread_mutex_lock(&rules.lock);

	/* find a catchall rule */
	catchall = NULL;
	list_for_each_entry(r, &rules.head, node) {
		if (r->matcher.__set_mask)
			continue;

		if (catchall) {
			err("multiple catch-all rules found. Using %s\n",
			    format_rule(catchall));
			continue;
		}

		catchall = r;
	}

	/* add catchall if not yet defined */
	if (!catchall) {
		if (!list_empty(&rules.head))
			warn("catch-all rule not defined!\n");
		catchall = &default_catchall;
	}

	if (!test_bit(RULE_BW_MIN_BIT, &catchall->__set_mask) ||
	    test_bit(QOSCFG_BW_DEFAULT_BIT, &qoscfg.__set_mask))
		catchall->bw.min = qoscfg.bw_default;

	/* sort rules by priority to display */
	list_sort(&rules_by_priority, rule_cmp_priority);

	/* sort rules by specificity for actual matching */
	list_sort(&rules.head, rule_cmp_specificity);

	notice_cont("--- Sorted rules ---\n");
	list_for_each_entry(r, &rules_by_priority, prio_node)
		notice_cont("    %s\n", format_rule(r));

	pthread_mutex_unlock(&rules.lock);
}

struct qos_rule *match_rule(struct traffic_inst *ti)
{
	struct qos_rule *r;

	list_for_each_entry(r, &rules.head, node) {
		if (matcher_match_ti(&r->matcher, ti) <= 0)
			continue;

		get(rule, r);
		return r;
	}

	/* if no rule is found, return catch all */
	/* coverity[missing_lock] - catchall is immutable after init */
	get(rule, catchall);
	return catchall;
}

void delete_rule(struct qos_rule *entry)
{
	notice("%s\n", format_rule(entry));

	pthread_mutex_lock(&rules.lock);
	list_del_init(&entry->node);
	list_del_init(&entry->prio_node);
	rules.size--;
	debug("table size %lu\n", rules.size);
	pthread_mutex_unlock(&rules.lock);

	put(rule, entry);
}

void clear_rules(void)
{
	struct qos_rule *r, *t;

	pthread_mutex_lock(&rules.lock);
	list_for_each_entry_safe(r, t, &rules.head, node)
		delete_rule(r);
	pthread_mutex_unlock(&rules.lock);
}

DEFINE_OB_REFCOUNT(rule, struct qos_rule, NULL);

static char
*__format_interface(struct interface *entry, char *sep, int concise)
{
	static char __thread buf[256];
	char *t = buf;
	char *start;
	char ip_str[INET_ADDRSTRLEN];
	char ip6_str[INET6_ADDRSTRLEN];
	const char *addr;
	const char *addr6;

	if (!entry) {
		t += sprintf(t, "(null)");
		return buf;
	}

	if (!concise) {
		addr	= inet_ntop(AF_INET, &entry->ipv4, ip_str,
				    sizeof(ip_str));
		addr6	= inet_ntop(AF_INET6, &entry->ipv6, ip6_str,
				    sizeof(ip6_str));
	}

	t += sprintf(t, "[");
	start = t;
#define field(str, ...)	__field(&t, start, sep, str, ##__VA_ARGS__)
	field("ifindex=%d",	entry->ifindex);
	field("name=%s",	entry->name);
	field("mac=%s",		format_mac(entry->mac));
	field("type=%d",	entry->type);
	field("iff_flags=%x",	entry->iff_flags);
	field("flags=%x",	entry->flags);
	if (concise)
		goto out;
	field("ip=%s",		addr);
	field("ip6=%s",		addr6);
#undef field

out:
	t += sprintf(t, "]");
	return buf;
}

char *format_interface(struct interface *entry)
{
	return __format_interface(entry, ", ", 0);
}

char *format_interface_concise(struct interface *entry)
{
	return __format_interface(entry, ", ", 1);
}

static struct interface *__find_interface(const char *name)
{
	struct interface *entry;

	list_for_each_entry(entry, &interfaces.head, node) {
		if (strcmp_nulls(name, entry->name) == 0)
			return entry;
	}

	return NULL;
}

struct interface *find_interface(const char *name)
{
	struct interface *entry;

	pthread_mutex_lock(&interfaces.lock);
	entry = __find_interface(name);
	get(interface, entry);
	pthread_mutex_unlock(&interfaces.lock);

	return entry;
}

struct interface *find_interface_by_ifindex(int ifindex)
{
	struct interface *entry;

	pthread_mutex_lock(&interfaces.lock);
	list_for_each_entry(entry, &interfaces.head, node) {
		if (entry->ifindex == ifindex)
			goto done;
	}
	entry = NULL;
done:
	get(interface, entry);
	pthread_mutex_unlock(&interfaces.lock);

	return entry;
}

struct interface *find_or_alloc_interface(const char *name)
{
	struct interface *entry;

	pthread_mutex_lock(&interfaces.lock);
	entry = __find_interface(name);
	if (entry)
		goto out;

	entry = zalloc(sizeof(*entry));
	if (!entry)
		goto out;

	entry->name = strdup(name);
	INIT_LIST_HEAD(&entry->node);

	get(interface, entry);
	list_add(&entry->node, &interfaces.head);
	interfaces.size++;
	info("%s\n", format_interface(entry));
	debug("list size %lu\n", interfaces.size);

out:
	get(interface, entry);
	pthread_mutex_unlock(&interfaces.lock);
	return entry;
}

void delete_interface(struct interface *entry)
{
	get(interface, entry);

	info("%s\n", format_interface(entry));

	pthread_mutex_lock(&interfaces.lock);
	list_del_init(&entry->node);
	interfaces.size--;
	debug("list size %lu\n", interfaces.size);
	put(interface, entry);
	pthread_mutex_unlock(&interfaces.lock);

	put(interface, entry);
}

static void free_interface(struct interface *entry)
{
	if (entry->name)
		free(entry->name);
	free(entry);
}

DEFINE_OB_REFCOUNT(interface, struct interface, free_interface);

struct ipc_client *alloc_ipc_client(int fd, struct sockaddr *addr,
				    socklen_t addrlen)
{
	struct ipc_client *entry;
	pthread_mutexattr_t attr = {};
	int i;

	entry = zalloc(sizeof(*entry));
	entry->fd = fd;
	if (addr)
		memcpy(&entry->addr, addr, sizeof(entry->addr));
	entry->addrlen = addrlen;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&entry->lock, &attr);
	pthread_mutexattr_destroy(&attr);
	INIT_LIST_HEAD(&entry->telemetry);
	INIT_LIST_HEAD(&entry->event_rules);
	INIT_LIST_HEAD(&entry->write_queue);
	INIT_LIST_HEAD(&entry->extras);
	INIT_LIST_HEAD(&entry->node);
	get(ipc_client, entry);

	for (i = 0; i < ARRAY_SIZE(telemetry_modules); i++)
		tm_cfg_init(&entry->subscriptions.telemetry.mod[i]);

	pthread_rwlock_wrlock(&ipc_clients.lock);
	list_add_tail(&entry->node, &ipc_clients.head);
	ipc_clients.size++;
	debug("table size %lu\n", ipc_clients.size);
	pthread_rwlock_unlock(&ipc_clients.lock);

	debug("added client socket %d\n", entry->fd);

	return entry;
}

void delete_ipc_client(struct ipc_client *entry)
{
	pthread_rwlock_wrlock(&ipc_clients.lock);
	list_del_init(&entry->node);
	ipc_clients.size--;
	debug("table size %lu\n", ipc_clients.size);
	pthread_rwlock_unlock(&ipc_clients.lock);

	put(ipc_client, entry);
}

static void free_ipc_client(struct ipc_client *entry)
{
	struct ipc_tx_msg *m, *mtmp;
	struct event_rule_matcher *e, *etmp;
	struct ipc_extra *extra, *extratmp;

	pthread_mutex_lock(&entry->lock);

	/* clear lists */
	list_for_each_entry_safe(e, etmp, &entry->event_rules, node) {
		list_del(&e->node);
		free(e);
	}

	client_delete_telemetry(entry);

	list_for_each_entry_safe(m, mtmp, &entry->write_queue, node)
		ipc_tx_msg_cancel(m);
	list_for_each_entry_safe(extra, extratmp, &entry->extras, node) {
		list_del(&extra->node);
		free(extra);
	}

	pthread_mutex_unlock(&entry->lock);
	pthread_mutex_destroy(&entry->lock);

	if (entry->buf)
		free(entry->buf);
	free(entry);
}

DEFINE_OB_REFCOUNT(ipc_client, struct ipc_client, free_ipc_client);

int tables_init(void)
{
	hash_init(devices_table);
	hash_init(conntracks_table);
	hash_init(traffic_insts_table);
	INIT_LIST_HEAD(&rules.head);
	INIT_LIST_HEAD(&interfaces.head);
	INIT_LIST_HEAD(&ipc_clients.head);

	app_classifier_build_specificity(specificities);
	dev_classifier_build_specificity(specificities);

	return 0;
}

void tables_exit(void)
{
	FREE_TABLE(devices, struct device);
	FREE_TABLE(conntracks, struct conntrack);
	FREE_TABLE(traffic_insts, struct traffic_inst);
	FREE_LIST(rules, struct qos_rule);
	FREE_LIST(interfaces, struct interface);
}
