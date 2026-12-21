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
#include <stdio.h>
#include <stdarg.h>
#include <sys/epoll.h>
#include <sys/un.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <json-c/json.h>
#include <compiler.h>
#include <linux/types.h>
#include <linux/netfilter/nf_conntrack_tuple_common.h>
#include <qoed.h>
#include <qoed_local.h>
#include <util.h>
#include <telemetry.h>

#define IPC_SUB_TIMER_SEC	1
#define IPC_TEL_TIMER_SEC	1
#define IPC_QUEUE_LIMIT		128
#define RLEN_SIZE_INC		(4 * 4096)

/* ----- types ----- */
enum ipc_epoll_type {
	ET_SERVER,
	ET_CLIENT,
};

struct ipc_epoll_data {
	int	type;
	int	fd;
	void	*data;
};

struct ipc_stats_data {
	struct timespec		ts;
	struct timespec		internal_ts;
};

struct ipc_request {
	struct json_object	*root;
	const char		*cmd;
	struct json_object	*ref;
	struct json_object	*data;
	struct ipc_client	*client;
	struct list_head	node;
};

struct ipc_cmd_handler {
	const char	*cmd;
	void		(*hdlr)(struct ipc_request *req,
				struct json_object *response);
};

struct item_qos_dir {
	u8	queue;
	u8	eg_prio;
	u8	dscp;
	u8	in_tid;
	u8	eg_tid;
};

struct item_qos {
	struct item_qos_dir	dir[2];
	u8			svc_interval;
	u16			data_rate;
	unsigned long		flags;
};

enum item_qos_flags {
	ORIG_QUEUE_BIT,
	REPL_QUEUE_BIT,
	ORIG_EG_PRIO_BIT,
	REPL_EG_PRIO_BIT,
	ORIG_DSCP_BIT,
	REPL_DSCP_BIT,
	ORIG_IN_TID_BIT,
	REPL_IN_TID_BIT,
	ORIG_EG_TID_BIT,
	REPL_EG_TID_BIT,
	SVC_INTERVAL_BIT,
	DATA_RATE_BIT,
};

/* ----- variables ----- */
u64 stats_epoch;

static pthread_t ipc_tid;
static int epfd = -1;
static struct event_inst *subscriptions_timer;
static struct ipc_epoll_data *server_epoll_data;
static int server_fd = -1;

/* ----- functions ----- */
static void
client_set_telemetry_item_enabled(struct ipc_client *client, int type,
				  void *data, int enable,
				  struct ipc_request_result *res)
{
	struct telemetry_item *item, *tmp;
	bool found = false;

	pthread_mutex_lock(&client->lock);

	list_for_each_entry_safe(item, tmp, &client->telemetry, node) {
		if (item->data != data)
			continue;

		found = true;
		break;
	}

	if (enable) {
		if (found)
			res->msg = "entry already added";
		else
			client_add_telemetry_item(client, type, data);
	} else {
		if (found)
			client_delete_telemetry_item(client, item);
		else
			res->msg = "entry already removed";
	}

	pthread_mutex_unlock(&client->lock);
}

struct json_object *init_event(const char *name, struct timespec *ts)
{
	struct json_object *ob;
	struct timespec cur;

	ob = json_object_new_object();
	if (!ob)
		return NULL;

	if (!ts) {
		clock_gettime(CLOCK_REALTIME, &cur);
		ts = &cur;
	}

	json_object_object_add(ob, "cmd", json_object_new_string(name));
	json_object_object_add(ob, "ts", json_object_new_uint64(ts->tv_sec));

	return ob;
}

static struct json_object *init_response(struct ipc_request *req)
{
	struct json_object *ob;
	struct timespec cur;

	ob = json_object_new_object();
	if (!ob)
		return NULL;

	clock_gettime(CLOCK_REALTIME, &cur);
	json_object_object_add(ob, "ts", json_object_new_uint64(cur.tv_sec));
	json_object_object_add(ob, "ref", json_object_get(req->ref));

	return ob;
}

static void set_response_data(struct json_object *root, int code, char *msg)
{
	struct json_object *ob;

	ob = json_object_new_object();
	if (!ob) {
		err("unable to allocate memory\n");
		return;
	}

	json_object_object_add(ob, "code", json_object_new_int(code));
	if (msg) {
		json_object_object_add(ob, "msg",
				       json_object_new_string(msg));
	}

	json_object_object_add(root, "data", ob);
}

static int parse_traffic_qos(struct json_object *root, struct item_qos *qos,
			     struct ipc_request_result *res)
{
	struct json_object *token;

	if (json_object_object_get_ex(root, "ds_queue", &token)) {
		qos->dir[0].queue = (u8)json_object_get_int(token);
		set_bit(ORIG_QUEUE_BIT, &qos->flags);
	}
	if (json_object_object_get_ex(root, "eg_prio", &token)) {
		qos->dir[0].eg_prio = (u8)json_object_get_int(token);
		set_bit(ORIG_EG_PRIO_BIT, &qos->flags);
	}
	if (json_object_object_get_ex(root, "dscp", &token)) {
		qos->dir[0].dscp = (u8)json_object_get_int(token);
		set_bit(ORIG_DSCP_BIT, &qos->flags);
	}
	if (json_object_object_get_ex(root, "svc_interval", &token)) {
		qos->svc_interval = (u8)json_object_get_int(token);
		set_bit(SVC_INTERVAL_BIT, &qos->flags);
	}
	if (json_object_object_get_ex(root, "data_rate", &token)) {
		qos->data_rate = (u16)json_object_get_int(token);
		set_bit(DATA_RATE_BIT, &qos->flags);
	}

	return 0;
}

static int parse_ct_qos_dir(struct json_object *root, struct item_qos *qos,
			    int dir, struct ipc_request_result *res)
{
	struct json_object *token;

	if (json_object_object_get_ex(root, "queue", &token)) {
		qos->dir[dir].queue = json_object_get_int(token);
		set_bit(ORIG_QUEUE_BIT + dir, &qos->flags);
	}
	if (json_object_object_get_ex(root, "eg_prio", &token)) {
		qos->dir[dir].eg_prio = json_object_get_int(token);
		set_bit(ORIG_EG_PRIO_BIT + dir, &qos->flags);
	}
	if (json_object_object_get_ex(root, "dscp", &token)) {
		qos->dir[dir].dscp = json_object_get_int(token);
		set_bit(ORIG_DSCP_BIT + dir, &qos->flags);
	}
	if (json_object_object_get_ex(root, "in_tid", &token)) {
		qos->dir[dir].in_tid = json_object_get_int(token);
		set_bit(ORIG_IN_TID_BIT + dir, &qos->flags);
	}
	if (json_object_object_get_ex(root, "eg_tid", &token)) {
		qos->dir[dir].eg_tid = json_object_get_int(token);
		set_bit(ORIG_EG_TID_BIT + dir, &qos->flags);
	}

	return 0;
}

static void get_db(struct ipc_request *req, struct json_object *root)
{
	const struct app_classifier *mod;
	struct json_object *data;
	int i;

	data = json_object_new_object();
	for_each_app_classifier(mod, i) {
		if (mod->get_db)
			mod->get_db(data);
	}
	json_object_object_add(root, "data", data);
}

static struct json_object *json_object_new_bytes_packets(struct stats_dir *s)
{
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "b", json_object_new_uint64(s->bytes));
	json_object_object_add(ob, "p", json_object_new_uint64(s->pkts));

	return ob;
}

static struct json_object *json_object_new_stats(struct stats *s)
{
	struct json_object *stats;

	stats = json_object_new_object();

	json_object_object_add(stats, "ds",
			       json_object_new_bytes_packets(&s->ds));
	json_object_object_add(stats, "us",
			       json_object_new_bytes_packets(&s->us));
	json_object_object_add(stats, "orig",
			       json_object_new_bytes_packets(&s->orig));
	json_object_object_add(stats, "repl",
			       json_object_new_bytes_packets(&s->repl));

	return stats;
}

static void fill_ti_stats(struct traffic_inst *ti, struct stats *stats)
{
	struct conntrack *ct;

	memcpy(stats, &ti->stats, sizeof(*stats));

	list_for_each_entry(ct, &ti->conntracks, ti_node)
		add_ct_stats_relative(ct, stats);
}

static struct json_object
*json_object_new_traffic_instance(struct traffic_inst *ti)
{
	struct json_object *ob = json_object_new_object();
	const struct app_classifier *mod;
	const void *data;
	struct json_object *qos;
	struct stats stats;
	int i;

	json_object_object_add(ob, "id", json_object_new_uint64(ti->id));
	json_object_object_add(ob, "device",
			       json_object_new_int(ti->dev->ndi_id));
	json_object_object_add(ob, "interface", ti->dev->intf ?
			       json_object_new_string(ti->dev->intf) : NULL);
	json_object_object_add(ob, "last_active",
			       json_object_new_int64(ti->last_stats_epoch));
	json_object_object_add(ob, "llapi",
			       json_object_new_boolean(test_bit(TI_LLAPI_ENABLED_BIT, &ti->flags)));

	for_each_app_classifier(mod, i) {
		struct json_object *sub;

		data = app_classifier_get_data_const(&ti->classifiers, i);

		if (mod->to_json)
			sub = mod->to_json(data);
		else
			sub = classifier_to_json(mod->fields, mod->num_fields,
						 data);
		json_object_object_add(ob, mod->name, sub);
	}

	/* qos */
	qos = json_object_new_object();
	json_object_object_add(qos, "ds_queue",
			       json_object_new_int(ti->ds_queue));
	json_object_object_add(qos, "eg_prio",
			       json_object_new_int(ti->eg_prio));
	if (ti->rule) {
		if (test_bit(RULE_SVC_INTERVAL_BIT,
			     &ti->rule->__set_mask)) {
			json_object_object_add(qos, "svc_interval",
					       json_object_new_int(ti->rule->svc_interval));
		}
		if (test_bit(RULE_DATA_RATE_BIT, &ti->rule->__set_mask)) {
			json_object_object_add(qos, "data_rate",
					       json_object_new_int(ti->rule->data_rate));
		}
	}
	json_object_object_add(ob, "qos", qos);

	/* stats */
	fill_ti_stats(ti, &stats);
	json_object_object_add(ob, "stats",
			       json_object_new_stats(&stats));

	return ob;
}

static struct json_object *json_object_new_traffic_instances(void)
{
	struct traffic_inst *ti;
	struct json_object *data;
	int bkt;

	data = json_object_new_array();

	pthread_mutex_lock(&traffic_insts.lock);
	table_for_each_entry(traffic_insts, bkt, ti, node) {
		json_object_array_add(data,
				      json_object_new_traffic_instance(ti));
	}
	pthread_mutex_unlock(&traffic_insts.lock);

	return data;
}

static void get_traffic_instances(struct ipc_request *req,
				  struct json_object *root)
{
	json_object_object_add(root, "data",
			       json_object_new_traffic_instances());
}

static void set_traffic_instance(struct ipc_request *req,
				 struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct ipc_request_result res = {};
	struct json_object *data, *token;
	struct traffic_inst *ti = NULL;
	struct item_qos qos = {};

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}
	if (!json_object_object_get_ex(data, "id", &token)) {
		res.ret = -EINVAL;
		res.msg = "no id found in data";
		goto out;
	}
	ti = find_traffic_inst_by_id(json_object_get_int64(token));
	if (!ti) {
		res.ret = -ENOENT;
		res.msg = "could not find traffic inst";
		goto out;
	}

	if (json_object_object_get_ex(data, "llapi", &token)) {
		int val = json_object_get_boolean(token);

		if (!!test_bit(TI_LLAPI_ENABLED_BIT, &ti->flags) != val) {
			set_bit(TI_LLAPI_OVERRIDE_BIT, &ti->flags);
			if (val)
				set_bit(TI_LLAPI_ENABLED_BIT, &ti->flags);
			else
				clear_bit(TI_LLAPI_ENABLED_BIT, &ti->flags);

			llapi_ti_updated(ti);
		}
	}

	if (json_object_object_get_ex(data, "qos", &token)) {
		parse_traffic_qos(token, &qos, &res);
		if (res.ret)
			goto out;

		res.ret = -EPERM;
		res.msg = "setting qos is not yet supported";
		goto out;
	}
	if (json_object_object_get_ex(data, "telemetry_enabled", &token)) {
		int val = json_object_get_boolean(token);

		client_set_telemetry_item_enabled(client, TEL_TYPE_TI, ti, val,
						  &res);
	}

out:
	put(traffic_inst, ti);
	set_response_data(response, res.ret, res.msg);
}

static void fill_dev_stats(struct device *dev, struct stats *stats)
{
	struct conntrack *ct;
	int bkt;

	memcpy(stats, &dev->stats, sizeof(*stats));

	pthread_mutex_lock(&conntracks.lock);
	table_for_each_entry(conntracks, bkt, ct, node) {
		if (ct->dev != dev)
			continue;
		add_ct_stats_absolute(ct, stats);
	}
	pthread_mutex_unlock(&conntracks.lock);
}

static struct json_object *json_object_new_device(struct device *dev)
{
	struct json_object *ob = json_object_new_object();
	const struct dev_classifier *mod;
	const void *d;
	struct stats stats;
	int i;

	json_object_object_add(ob, "id", json_object_new_uint64(dev->ndi_id));
	json_object_object_add(ob, "mac",
			       json_object_new_string(format_mac(dev->mac)));
	json_object_object_add(ob, "intf", dev->intf ?
			       json_object_new_string(dev->intf) : NULL);
	json_object_object_add(ob, "hostname", dev->hostname ?
			       json_object_new_string(dev->hostname) : NULL);
	json_object_object_add(ob, "last_active",
			       json_object_new_int64(dev->last_stats_epoch));

	for_each_dev_classifier(mod, i) {
		d = dev_classifier_get_data_const(&dev->classifiers, i);

		if (mod->to_json)
			json_object_object_add(ob, mod->name, mod->to_json(d));
	}

	/* TODO - add wifi (mlo) */

	fill_dev_stats(dev, &stats);
	json_object_object_add(ob, "stats", json_object_new_stats(&stats));

	return ob;
}

static struct json_object *json_object_new_devices(void)
{
	struct json_object *data;
	struct device *dev;
	int bkt;

	data = json_object_new_array();

	pthread_mutex_lock(&devices.lock);
	table_for_each_entry(devices, bkt, dev, node)
		json_object_array_add(data, json_object_new_device(dev));
	pthread_mutex_unlock(&devices.lock);

	return data;
}

static void get_devices(struct ipc_request *req, struct json_object *response)
{
	json_object_object_add(response, "data", json_object_new_devices());
}

static void set_device(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct ipc_request_result res = {};
	struct json_object *data, *token;
	struct device *dev = NULL;

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}
	if (!json_object_object_get_ex(data, "id", &token)) {
		res.ret = -EINVAL;
		res.msg = "no id found in data";
		goto out;
	}
	dev = find_device_by_id(json_object_get_int(token));
	if (!dev) {
		res.ret = -ENOENT;
		res.msg = "could not find device";
		goto out;
	}

	if (json_object_object_get_ex(data, "wifi", &token)) {
		if (json_object_object_get_ex(token, "mlo_enabled", &token)) {
			/* TODO */
		}
	}
	if (json_object_object_get_ex(data, "telemetry_enabled", &token)) {
		int val = json_object_get_boolean(token);

		client_set_telemetry_item_enabled(client, TEL_TYPE_DEV, dev,
						  val, &res);
	}

out:
	put(device, dev);
	set_response_data(response, res.ret, res.msg);
}

static struct json_object
*json_object_new_ct_dir(struct conntrack *ct, int dir)
{
	struct ct_dir *ctd = dir ? &ct->repl : &ct->orig;
	struct ct_dir *ctd_other = dir ? &ct->orig : &ct->repl;
	struct json_object *ob, *tuple, *l3, *l4, *qos;
	char addr[INET6_ADDRSTRLEN];

	ob = json_object_new_object();
	/* egress interface: other direction's ingress is this direction's egress */
	json_object_object_add(ob, "interface",
			       json_object_new_int(ctd_other->ifindex));

	if (dir == IP_CT_DIR_ORIGINAL) {
		struct ct_tuple *t = &ctd->tuple;

		tuple = json_object_new_object();
		l3 = json_object_new_object();
		json_object_object_add(l3, "version",
				       json_object_new_int(t->family));
		inet_ntop(t->family, &t->src.ip, addr, sizeof(addr));
		json_object_object_add(l3, "src", json_object_new_string(addr));
		inet_ntop(t->family, &t->dst.ip, addr, sizeof(addr));
		json_object_object_add(l3, "dst", json_object_new_string(addr));
		json_object_object_add(tuple, "l3", l3);

		l4 = json_object_new_object();
		json_object_object_add(l4, "proto",
				       json_object_new_int(t->proto));
		json_object_object_add(l4, "src",
				       json_object_new_int(t->src.port));
		json_object_object_add(l4, "dst",
				       json_object_new_int(t->dst.port));
		json_object_object_add(tuple, "l4", l4);
		json_object_object_add(ob, "tuple", tuple);
	}

	qos = json_object_new_object();
	if (ct_orig_is_wan(ct) && ct->ti) {
		json_object_object_add(qos, "queue",
				       json_object_new_int(ct->ti->ds_queue));
	}
	if (ct->ti) {
		json_object_object_add(qos, "eg_prio",
				       json_object_new_int(ct->ti->eg_prio));
	}
	json_object_object_add(qos, "eg_dscp",
			       json_object_new_int(ctd->eg_dscp));
	json_object_object_add(qos, "in_dscp",
			       json_object_new_int(ctd->in_dscp));
	json_object_object_add(qos, "eg_tid",
			       json_object_new_int(ctd->eg_tid));
	json_object_object_add(qos, "in_tid",
			       json_object_new_int(ctd->in_tid));
	json_object_object_add(ob, "qos", qos);

	json_object_object_add(ob, "stats",
			       json_object_new_bytes_packets(&ctd->stats));

	return ob;
}

static struct json_object *json_object_new_connection(struct conntrack *ct)
{
	struct json_object *ob;

	ob = json_object_new_object();

	json_object_object_add(ob, "id", json_object_new_uint64(ct->id));
	json_object_object_add(ob, "orig", json_object_new_ct_dir(ct, 0));
	json_object_object_add(ob, "repl", json_object_new_ct_dir(ct, 1));
	json_object_object_add(ob, "flags", json_object_new_uint64(ct->flags));
	json_object_object_add(ob, "traffic_instance", ct->ti ?
			       json_object_new_uint64(ct->ti->id) : NULL);
	json_object_object_add(ob, "device", ct->dev ?
			       json_object_new_uint64(ct->dev->ndi_id) : NULL);

	return ob;
}

static struct json_object *json_object_new_connections(void)
{
	struct conntrack *ct;
	struct json_object *data;
	int bkt;

	data = json_object_new_array();

	pthread_mutex_lock(&conntracks.lock);
	table_for_each_entry(conntracks, bkt, ct, node)
		json_object_array_add(data, json_object_new_connection(ct));
	pthread_mutex_unlock(&conntracks.lock);

	return data;
}

static void
get_connections(struct ipc_request *req, struct json_object *response)
{
	json_object_object_add(response, "data",
			       json_object_new_connections());
}

static void
set_connection(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct ipc_request_result res = {};
	struct json_object *data, *token, *data_qos;
	struct conntrack *ct = NULL;
	struct item_qos qos = {};

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}
	if (!json_object_object_get_ex(data, "id", &token)) {
		res.ret = -EINVAL;
		res.msg = "no id found in data";
		goto out;
	}
	ct = find_conntrack_by_id(json_object_get_int64(token));
	if (!ct) {
		res.ret = -ENOENT;
		res.msg = "connection not found";
		goto out;
	}

	if (json_object_object_get_ex(data, "qos", &token)) {
		data_qos = token;

		if (json_object_object_get_ex(data_qos, "orig", &token)) {
			res.ret = parse_ct_qos_dir(token, &qos, 0, &res);
			if (res.ret) {
				res.msg = "error parsing qos orig";
				goto out;
			}
		}

		if (json_object_object_get_ex(data_qos, "repl", &token)) {
			res.ret = parse_ct_qos_dir(token, &qos, 1, &res);
			if (res.ret) {
				res.msg = "error parsing qos repl";
				goto out;
			}
		}

		/* TODO: perform some actions here */
	}
	if (json_object_object_get_ex(data, "telemetry_enabled", &token)) {
		int val = json_object_get_boolean(token);

		client_set_telemetry_item_enabled(client, TEL_TYPE_CT, ct, val,
						  &res);
	}

out:
	put(conntrack, ct);
	set_response_data(response, res.ret, res.msg);
}

static void parse_matcher(struct json_object *root, struct matcher *m,
			  struct ipc_request_result *res)
{
	const struct app_classifier *amod;
	const struct dev_classifier *dmod;
	struct json_object *token;
	void *data;
	int i;

	/* parse app classifier fields generically */
	for_each_app_classifier(amod, i) {
		data = app_classifier_get_data(&m->classifiers, i);

		app_classifier_parse_matcher(amod, root, data, &m->__set_mask,
					     amod->bit_base);
	}

	for_each_dev_classifier(dmod, i) {
		data = dev_classifier_get_data(&m->dev, i);

		dev_classifier_parse_matcher(dmod, root, data, &m->__set_mask,
					     dmod->bit_base);
	}

	if (json_object_object_get_ex(root, "mac", &token)) {
		const char *mac_str;
		u8 mac[ETH_ALEN];

		mac_str = json_object_get_string(token);
		if (!mac_str) {
			res->ret = -EINVAL;
			res->msg = "mac must be a valid string";
			return;
		}
		if (ptomac(mac_str, mac)) {
			res->ret = -EINVAL;
			res->msg = "invalid mac format";
			return;
		}

		memcpy(m->mac, mac, sizeof(m->mac));
		set_bit(MATCHER_MAC_BIT, &m->__set_mask);
	}
}

static json_object *json_object_new_matcher(struct matcher *m)
{
	const struct app_classifier *amod;
	const struct dev_classifier *dmod;
	struct json_object *matcher;
	const void *data;
	int i;

	matcher = json_object_new_object();

	/* app classifier fields via generic iteration */
	for_each_app_classifier(amod, i) {
		struct json_object *sub;

		data = app_classifier_get_data_const(&m->classifiers, i);
		sub = app_classifier_matcher_to_json(amod, data,
						     m->__set_mask,
						     amod->bit_base);
		if (sub)
			json_object_object_add(matcher, amod->name, sub);
	}

	for_each_dev_classifier(dmod, i) {
		struct json_object *sub;

		data = dev_classifier_get_data_const(&m->dev, i);
		sub = dev_classifier_matcher_to_json(dmod, data, m->__set_mask,
						     dmod->bit_base);
		if (sub)
			json_object_object_add(matcher, dmod->name, sub);
	}

	if (test_bit(MATCHER_MAC_BIT, &m->__set_mask)) {
		json_object_object_add(matcher, "mac",
				       json_object_new_string(format_mac(m->mac)));
	}

	return matcher;
}

static void
fill_rule_actions(struct qos_rule *rule, struct json_object *response)
{
	struct json_object *actions, *bw;

	actions = json_object_new_object();
	bw = json_object_new_object();
	if (test_bit(RULE_BW_MIN_BIT, &rule->__set_mask)) {
		json_object_object_add(bw, "min",
				       json_object_new_uint64(rule->bw.min));
	}
	if (test_bit(RULE_BW_MAX_BIT, &rule->__set_mask)) {
		json_object_object_add(bw, "max",
				       json_object_new_uint64(rule->bw.max));
	}
	json_object_object_add(actions, "bw", bw);
	json_object_object_add(actions, "eg_prio",
			       json_object_new_int(rule->eg_prio));
	json_object_object_add(actions, "combine",
			       json_object_new_boolean(rule->combine));
	if (test_bit(RULE_SVC_INTERVAL_BIT, &rule->__set_mask)) {
		json_object_object_add(actions, "svc_interval",
				       json_object_new_int(rule->svc_interval));
	}
	if (test_bit(RULE_DATA_RATE_BIT, &rule->__set_mask)) {
		json_object_object_add(actions, "data_rate",
				       json_object_new_int(rule->data_rate));
	}
	if (test_bit(RULE_DSCP_BIT, &rule->__set_mask)) {
		json_object_object_add(actions, "dscp",
				       json_object_new_int(rule->dscp));
	}

	json_object_object_add(response, "actions", actions);
}

static void
parse_rule_matchers(struct json_object *root, struct list_head *matchers,
		    struct ipc_request_result *res)
{
	struct json_object *ob;
	struct qos_rule *rule, *tmp;
	int i;

	for (i = 0; i < json_object_array_length(root); i++) {
		ob = json_object_array_get_idx(root, i);

		rule = zalloc(sizeof(*rule));
		INIT_LIST_HEAD(&rule->node);
		list_add_tail(&rule->node, matchers);

		parse_matcher(ob, &rule->matcher, res);
		if (res->ret)
			goto err;
	}
	return;

err:
	list_for_each_entry_safe(rule, tmp, matchers, node) {
		list_del(&rule->node);
		free(rule);
	}
}

static void parse_rule_actions(struct json_object *root, struct qos_rule *rule,
			       struct ipc_request_result *res)
{
	struct json_object *bw, *token;

	if (json_object_object_get_ex(root, "bw", &bw)) {
		if (json_object_object_get_ex(bw, "min", &token)) {
			rule->bw.min = json_object_get_uint64(token);
			set_bit(RULE_BW_MIN_BIT, &rule->__set_mask);
		}
		if (json_object_object_get_ex(bw, "max", &token)) {
			rule->bw.max = json_object_get_uint64(token);
			set_bit(RULE_BW_MAX_BIT, &rule->__set_mask);
		}
	}
	if (json_object_object_get_ex(root, "eg_prio", &token)) {
		rule->eg_prio = (u8)json_object_get_int(token);
		set_bit(RULE_EG_PRIO_BIT, &rule->__set_mask);
	}
	if (json_object_object_get_ex(root, "combine", &token)) {
		rule->combine = json_object_get_boolean(token);
		set_bit(RULE_COMBINE_BIT, &rule->__set_mask);
	}
	if (json_object_object_get_ex(root, "svc_interval", &token)) {
		rule->svc_interval = (u8)json_object_get_int(token);
		set_bit(RULE_SVC_INTERVAL_BIT, &rule->__set_mask);
	}
	if (json_object_object_get_ex(root, "data_rate", &token)) {
		rule->data_rate = (u16)json_object_get_int(token);
		set_bit(RULE_DATA_RATE_BIT, &rule->__set_mask);
	}
	if (json_object_object_get_ex(root, "dscp", &token)) {
		rule->dscp = json_object_get_int(token);
		set_bit(RULE_DSCP_BIT, &rule->__set_mask);
	}
}

static void get_rules(struct ipc_request *req, struct json_object *response)
{
	struct json_object *data_obj;
	struct json_object *data;
	struct json_object *ob = NULL;
	struct json_object *matchers = NULL;
	struct qos_rule *rule;
	unsigned int last_prio = -1;

	data_obj = json_object_new_object();
	data = json_object_new_array();

	pthread_mutex_lock(&rules.lock);
	list_for_each_entry(rule, &rules_by_priority, prio_node) {
		if (last_prio == rule->__priority && matchers) {
			json_object_array_add(matchers,
					      json_object_new_matcher(&rule->matcher));
			continue;
		}
		last_prio = rule->__priority;

		/* add old object to our list */
		if (ob)
			json_object_array_add(data, ob);

		/* create new matchers list and json rule ob */
		ob = json_object_new_object();
		matchers = json_object_new_array();
		json_object_array_add(matchers,
				      json_object_new_matcher(&rule->matcher));
		json_object_object_add(ob, "matchers", matchers);

		fill_rule_actions(rule, ob);
	}
	if (ob)
		json_object_array_add(data, ob);
	pthread_mutex_unlock(&rules.lock);

	json_object_object_add(data_obj, "rules", data);
	json_object_object_add(response, "data", data_obj);
}

static void set_rules(struct ipc_request *req, struct json_object *response)
{
	struct ipc_request_result res = {};
	struct json_object *data, *ob, *rules_entry, *matchers, *token;
	struct qos_rule *rule, *tmp;
	struct qos_rule actions;
	LIST_HEAD(new_rules);
	LIST_HEAD(matchers_list);
	int priority = 0;
	int i;

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}
	if (!json_object_object_get_ex(data, "rules", &rules_entry))
		goto out_set_rules;

	for (i = 0; i < json_object_array_length(rules_entry); i++) {
		ob = json_object_array_get_idx(rules_entry, i);

		if (!json_object_object_get_ex(ob, "actions", &token)) {
			warn("ignoring rule with no actions\n");
			continue;
		}
		memset(&actions, 0, sizeof(actions));
		parse_rule_actions(token, &actions, &res);
		if (res.ret)
			goto out;

		if (json_object_object_get_ex(ob, "matchers", &matchers)) {
			parse_rule_matchers(matchers, &matchers_list, &res);
			if (res.ret)
				goto out;
		}
		/* if no matchers were found, add an empty entry in order to
		 * make sure we can set actions on a catch-all rule
		 */
		if (list_empty(&matchers_list) && actions.__set_mask) {
			rule = zalloc(sizeof(*rule));
			INIT_LIST_HEAD(&rule->node);
			list_add_tail(&rule->node, &matchers_list);
		}

		list_for_each_entry_safe(rule, tmp, &matchers_list, node) {
			rule->combine = actions.combine;
			rule->bw = actions.bw;
			rule->eg_prio = actions.eg_prio;
			rule->data_rate = actions.data_rate;
			rule->svc_interval = actions.svc_interval;
			rule->dscp = actions.dscp;

			rule->__set_mask |= actions.__set_mask;
			rule->__priority = priority;

			list_del(&rule->node);
			list_add_tail(&rule->node, &new_rules);
		}

		priority++;
	}

out_set_rules:
	pthread_mutex_lock(&rules.lock);
	clear_rules();
	list_for_each_entry_safe(rule, tmp, &new_rules, node) {
		list_del(&rule->node);
		add_rule(rule, rule->__priority);
	}
	sort_rules();
	pthread_mutex_unlock(&rules.lock);

	qos_queue_event(EVT_TI_MATCH_ALL, NULL);

out:
	/* cleanup any leftover rules */
	list_for_each_entry_safe(rule, tmp, &new_rules, node) {
		list_del(&rule->node);
		free(rule);
	}
	set_response_data(response, res.ret, res.msg);
}

static struct json_object *json_object_new_interfaces(void)
{
	struct json_object *data;
	struct interface *intf;

	data = json_object_new_array();

	pthread_mutex_lock(&interfaces.lock);
	list_for_each_entry(intf, &interfaces.head, node) {
		struct json_object *ob = json_object_new_object();
		char ip4[INET6_ADDRSTRLEN], ip6[INET6_ADDRSTRLEN];
		int is_wan = test_bit(INTF_IS_WAN_BIT, &intf->flags);
		int is_up = !!(intf->iff_flags & IFF_UP);

		inet_ntop(AF_INET, &intf->ipv4, ip4, sizeof(ip4));
		inet_ntop(AF_INET6, &intf->ipv6, ip6, sizeof(ip6));

		json_object_object_add(ob, "id",
				       json_object_new_int(intf->ifindex));
		json_object_object_add(ob, "name",
				       json_object_new_string(intf->name));
		json_object_object_add(ob, "mac",
				       json_object_new_string(format_mac(intf->mac)));
		json_object_object_add(ob, "type",
				       json_object_new_string(intf_type_name(intf->type)));
		json_object_object_add(ob, "ip4", json_object_new_string(ip4));
		json_object_object_add(ob, "ip6", json_object_new_string(ip6));
		json_object_object_add(ob, "iff_flags",
				       json_object_new_int(intf->iff_flags));
		json_object_object_add(ob, "is_wan",
				       json_object_new_boolean(is_wan));
		json_object_object_add(ob, "is_up",
				       json_object_new_boolean(is_up));

		if (intf->type == INTF_TYPE_WIFI) {
			json_object_object_add(ob, "wifi",
					       json_object_new_wl_intf_info(intf));
		}

		json_object_array_add(data, ob);
	}
	pthread_mutex_unlock(&interfaces.lock);

	return data;
}

static void
get_interfaces(struct ipc_request *req, struct json_object *response)
{
	json_object_object_add(response, "data", json_object_new_interfaces());
}

static struct json_object *json_object_new_queues(void)
{
	struct json_object *data, *ds, *us;
	int i;

	data = json_object_new_object();
	ds = json_object_new_array();
	us = json_object_new_array();

	pthread_mutex_lock(&qos_lock);
	for (i = 0; i < qoscfg.ds.num_queues; i++) {
		struct json_object *ob = json_object_new_object();
		struct json_object *bw;

		json_object_object_add(ob, "id", json_object_new_int(i));

		bw = json_object_new_object();
		json_object_object_add(bw, "min",
				       json_object_new_uint64(qoscfg.ds.queues[i].bw.min));
		json_object_object_add(bw, "max",
				       json_object_new_uint64(qoscfg.ds.queues[i].bw.max));
		json_object_object_add(ob, "bw", bw);

		json_object_array_add(ds, ob);
	}
	json_object_object_add(data, "ds", ds);

	for (i = 0; i < qoscfg.us.num_queues; i++) {
		struct json_object *ob = json_object_new_object();

		json_object_object_add(ob, "id", json_object_new_int(i));

		json_object_array_add(us, ob);
	}
	json_object_object_add(data, "us", us);
	pthread_mutex_unlock(&qos_lock);

	return data;
}

static void get_queues(struct ipc_request *req, struct json_object *response)
{
	json_object_object_add(response, "data", json_object_new_queues());
}

static void
get_system_cfg(struct ipc_request *req, struct json_object *response)
{
	const struct telemetry_module *tmod;
	const struct app_classifier *amod;
	const struct dev_classifier *dmod;
	struct json_object *data, *support, *ob;
	struct json_object *classifiers, *cl, *types;
	struct json_object *telemetry;
	int i, j;

	data = json_object_new_object();

	pthread_mutex_lock(&qos_lock);
	json_object_object_add(data, "overall_bw",
			       json_object_new_uint64(qoscfg.bw_available));
	json_object_object_add(data, "qos_enabled",
			       json_object_new_boolean(qoedcfg.ds_qos_enabled));
	json_object_object_add(data, "mlo_force_interface",
			       qoedrt.mlo_force_intf ?
			       json_object_new_string(qoedrt.mlo_force_intf) :
			       NULL);
	json_object_object_add(data, "boot_id",
			       json_object_new_int(qoedrt.boot_id));
	json_object_object_add(data, "loglevel",
			       json_object_new_int(qoedcfg.log.main.level));
	pthread_mutex_unlock(&qos_lock);

	support = json_object_new_object();

	/* === classifiers === */
	classifiers = json_object_new_array();

	/* pass 1: app classifiers → applies_to: "traffic_instance" */
	for_each_app_classifier(amod, i) {
#if TEST_CLASSIFIER_SUPPORT
		if (qoedcfg.test_classifier && amod != &test_app_classifier)
			continue;
#endif
		cl = json_object_new_object();
		json_object_object_add(cl, "name",
				       json_object_new_string(amod->name));
		types = json_object_new_array();
		for (j = 0; j < amod->num_fields; j++) {
			if (!amod->fields[j].is_primary)
				continue;

			ob = json_object_new_object();
			json_object_object_add(ob, "field",
					       json_object_new_string(amod->fields[j].key));
			json_object_object_add(ob, "applies_to",
					       json_object_new_string("traffic_instance"));
			json_object_object_add(ob, "description",
					       json_object_new_string(amod->fields[j].description));
			json_object_array_add(types, ob);
		}
		json_object_object_add(cl, "types", types);
		json_object_array_add(classifiers, cl);
	}

	/* pass 2: dev classifiers → applies_to: "device", merged into same-named
	 * entry if one already exists from pass 1, otherwise a new entry
	 */
	for_each_dev_classifier(dmod, i) {
		struct json_object *entry, *name_token;

#if TEST_CLASSIFIER_SUPPORT
		if (qoedcfg.test_classifier)
			continue;
#endif
		cl = NULL;
		for (j = 0; j < json_object_array_length(classifiers); j++) {
			entry = json_object_array_get_idx(classifiers, j);
			if (!json_object_object_get_ex(entry, "name",
						       &name_token))
				continue;
			if (strcmp(json_object_get_string(name_token),
				   dmod->name) == 0) {
				cl = entry;
				break;
			}
		}

		if (cl) {
			json_object_object_get_ex(cl, "types", &types);
		} else {
			cl = json_object_new_object();
			json_object_object_add(cl, "name",
					       json_object_new_string(dmod->name));
			types = json_object_new_array();
			json_object_object_add(cl, "types", types);
			json_object_array_add(classifiers, cl);
		}

		for (j = 0; j < dmod->num_fields; j++) {
			if (!dmod->fields[j].is_primary)
				continue;

			ob = json_object_new_object();
			json_object_object_add(ob, "field",
					       json_object_new_string(dmod->fields[j].key));
			json_object_object_add(ob, "applies_to",
					       json_object_new_string("device"));
			json_object_object_add(ob, "description",
					       json_object_new_string(dmod->fields[j].description));
			json_object_array_add(types, ob);
		}
	}

	json_object_object_add(support, "classifiers", classifiers);

	/* === telemetry === */
	telemetry = json_object_new_array();
	for_each_telemetry_module(tmod, i)
		json_object_array_add(telemetry, tmod->get_support(tmod));
	json_object_object_add(support, "telemetry", telemetry);

	json_object_object_add(data, "support", support);

	json_object_object_add(response, "data", data);
}

static void
set_system_cfg(struct ipc_request *req, struct json_object *response)
{
	struct ipc_request_result res = {};
	struct json_object *data, *token;
	int has_changed = 0;

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}
	if (json_object_object_get_ex(data, "overall_bw", &token)) {
		pthread_mutex_lock(&qos_lock);
		qoscfg.bw_available = json_object_get_uint64(token);
		qoscfg.ds.bw.max = qoscfg.bw_available;
		qoscfg.ds.needs_update = 1;
		has_changed = true;
		pthread_mutex_unlock(&qos_lock);
	}
	if (json_object_object_get_ex(data, "qos_enabled", &token)) {
		int val = json_object_get_boolean(token);

		pthread_mutex_lock(&qos_lock);
		if (qoedcfg.ds_qos_enabled != val) {
			qoedcfg.ds_qos_enabled = val;
			has_changed = true;
		}
		pthread_mutex_unlock(&qos_lock);
	}
	if (json_object_object_get_ex(data, "mlo_force_interface", &token)) {
		const char *val = json_object_get_string(token);
		struct interface *intf;

		if (json_object_get_type(token) == json_type_null) {
			intf = NULL;
		} else {
			intf = find_interface(val);
			if (!intf) {
				res.ret = -ESRCH;
				res.msg = "could not find interface set in mlo_force_interface";
				goto out;
			}
		}

		res.ret = wl_set_mlo(intf);
		if (res.ret) {
			res.msg = "unable to set mlo interface";
			goto out;
		}
	}
	if (json_object_object_get_ex(data, "loglevel", &token))
		qoedcfg.log.main.level = json_object_get_int(token);

	if (has_changed)
		qos_queue_event(EVT_TI_REGROUP, NULL);

out:
	set_response_data(response, res.ret, res.msg);
}

static json_object
*json_object_new_telemetry_module_cfg(const struct telemetry_module *mod,
				      struct ipc_client *client,
				      int force_recheck)
{
	struct telemetry_module_cfg *cfg = telemetry_get_module_cfg(mod, client);
	struct tm_group_cfg *group;
	struct tm_metric_cfg *metric;
	struct json_object *ob, *groups, *metrics_arr, *metric_ob, *bins_ob;
	int is_supported = mod->is_supported(force_recheck);

	ob = json_object_new_object();
	if (!is_supported)
		goto out;

	json_object_object_add(ob, "enabled",
			       json_object_new_boolean(cfg->enabled));
	json_object_object_add(ob, "duration", cfg->duration ?
			       json_object_new_int(cfg->duration) : NULL);
	json_object_object_add(ob, "rate",
			       json_object_new_int(cfg->rate));

	groups = json_object_new_object();
	list_for_each_entry(group, &cfg->groups, node) {
		metrics_arr = json_object_new_array();

		list_for_each_entry(metric, &group->metrics, node) {
			metric_ob = json_object_new_object();

			json_object_object_add(metric_ob, "name",
					       json_object_new_string(metric->name));
			bins_ob = json_object_new_bin_limits(metric->bin_limits,
							     metric->num_bins - 1);
			json_object_object_add(metric_ob, "bins", bins_ob);
			json_object_array_add(metrics_arr, metric_ob);
		}

		json_object_object_add(groups, group->name, metrics_arr);
	}
	json_object_object_add(ob, "metric_groups", groups);

out:
	return ob;
}

static json_object
*json_object_new_subscriptions(struct ipc_client *client, int force_recheck)
{
	struct subscriptions *subs = &client->subscriptions;
	struct json_object *data, *telemetry, *ob;
	const struct telemetry_module *mod;
	int i;

	data = json_object_new_object();

	pthread_mutex_lock(&client->lock);
	json_object_object_add(data, "rate", json_object_new_int(subs->rate));
	json_object_object_add(data, "traffic_instances",
			       json_object_new_boolean(subs->traffic_instances));
	json_object_object_add(data, "devices",
			       json_object_new_boolean(subs->devices));
	json_object_object_add(data, "connections",
			       json_object_new_boolean(subs->connections));
	json_object_object_add(data, "queues",
			       json_object_new_boolean(subs->queues));
	json_object_object_add(data, "interfaces",
			       json_object_new_boolean(subs->interfaces));

	telemetry = json_object_new_object();
	for_each_telemetry_module(mod, i) {
		ob = json_object_new_telemetry_module_cfg(mod, client,
							  force_recheck);
		json_object_object_add(telemetry, mod->name, ob);
	}
	pthread_mutex_unlock(&client->lock);

	json_object_object_add(data, "telemetry", telemetry);

	return data;
}

static void
get_subscriptions(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;

	json_object_object_add(response, "data",
			       json_object_new_subscriptions(client, 1));
}

void publish_subscription_event(struct ipc_client *client)
{
	struct json_object *ob;
	const char *msg;

	ob = init_event("subscription_event", NULL);
	json_object_object_add(ob, "data",
			       json_object_new_subscriptions(client, 0));

	msg = json_object_to_json_string_ext(ob, JSON_C_TO_STRING_PLAIN);
	ipc_tx_msg(client, msg);

	json_object_put(ob);
}

void publish_notification(struct ipc_client *client, int duration,
			  char *title, char *group, struct json_object *ref,
			  char *fmt, ...)
{
	struct json_object *ob, *data;
	const char *msg;
	char *desc;
	va_list args;

	va_start(args, fmt);
	desc = malloc(1024);
	if (!desc)
		goto out_va_end;
	vsnprintf(desc, 1024, fmt, args);

	ob = init_event("notification_event", NULL);
	if (!ob)
		goto out_free_desc;

	data = json_object_new_object();
	if (title)
		json_object_object_add(data, "title",
				       json_object_new_string(title));
	if (group)
		json_object_object_add(data, "group",
				       json_object_new_string(group));
	if (ref)
		json_object_object_add(data, "ref", ref);
	json_object_object_add(data, "description",
			       json_object_new_string(desc));
	if (duration)
		json_object_object_add(data, "duration",
				       json_object_new_int(duration));
	json_object_object_add(ob, "data", data);

	msg = json_object_to_json_string_ext(ob, JSON_C_TO_STRING_PLAIN);
	ipc_tx_msg(client, msg);

	json_object_put(ob);

out_free_desc:
	free(desc);
out_va_end:
	va_end(args);
}

void broadcast_event(struct json_object *ob)
{
	struct ipc_client *client;
	const char *msg;

	msg = json_object_to_json_string_ext(ob, JSON_C_TO_STRING_PLAIN);

	pthread_rwlock_wrlock(&ipc_clients.lock);
	list_for_each_entry(client, &ipc_clients.head, node)
		ipc_tx_msg(client, msg);
	pthread_rwlock_unlock(&ipc_clients.lock);
}

static void
set_subscriptions(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct ipc_request_result res = {};
	struct json_object *data, *token;
	int rate;

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}

	pthread_mutex_lock(&client->lock);

	if (json_object_object_get_ex(data, "rate", &token)) {
		rate = json_object_get_int(token);
		if (rate < 1000)
			rate = 1000;
		if (rate > 30000)
			rate = 30000;
		client->subscriptions.rate = rate;
	}
	if (json_object_object_get_ex(data, "traffic_instances", &token))
		client->subscriptions.traffic_instances =
			json_object_get_boolean(token);
	if (json_object_object_get_ex(data, "devices", &token))
		client->subscriptions.devices = json_object_get_boolean(token);
	if (json_object_object_get_ex(data, "connections", &token))
		client->subscriptions.connections = json_object_get_boolean(token);
	if (json_object_object_get_ex(data, "queues", &token))
		client->subscriptions.queues = json_object_get_boolean(token);
	if (json_object_object_get_ex(data, "interfaces", &token))
		client->subscriptions.interfaces = json_object_get_boolean(token);
	if (json_object_object_get_ex(data, "telemetry", &token))
		telemetry_set_subscriptions(client, token, &res);

	pthread_mutex_unlock(&client->lock);
out:
	set_response_data(response, res.ret, res.msg);
}

static void
get_event_rules(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct json_object *data, *ob;
	struct json_object *cts, *tis, *devs;
	struct event_rule_matcher *m;

	data = json_object_new_object();
	tis = json_object_new_array();
	cts = json_object_new_array();
	devs = json_object_new_array();

	pthread_mutex_lock(&client->lock);
	list_for_each_entry(m, &client->event_rules, node) {
		ob = json_object_new_matcher(&m->matcher);

		if (m->type == EVR_TYPE_TRAFFIC_INST)
			json_object_array_add(tis, ob);
		else if (m->type == EVR_TYPE_DEVICE)
			json_object_array_add(devs, ob);
		else if (m->type == EVR_TYPE_CONNTRACK)
			json_object_array_add(cts, ob);
	}
	pthread_mutex_unlock(&client->lock);

	json_object_object_add(data, "connections", cts);
	json_object_object_add(data, "traffic_instances", tis);
	json_object_object_add(data, "devices", devs);

	json_object_object_add(response, "data", data);
}

static struct event_rule_matcher
*parse_event_rule(struct json_object *ob, int type,
		  struct ipc_request_result *res)
{
	struct event_rule_matcher *m;

	m = zalloc(sizeof(*m));
	INIT_LIST_HEAD(&m->node);
	m->type = type;

	parse_matcher(ob, &m->matcher, res);

	return m;
}

static int parse_event_rules(struct json_object *data, const char *name,
			     int type, struct list_head *list,
			     struct ipc_request_result *res)
{
	struct json_object *arr, *token;
	struct event_rule_matcher *m;
	int i;

	if (!json_object_object_get_ex(data, name, &arr))
		return 0;

	if (!json_object_is_type(arr, json_type_array)) {
		res->ret = -EINVAL;
		res->msg = "field must be an array";
		return -1;
	}

	for (i = 0; i < json_object_array_length(arr); i++) {
		token = json_object_array_get_idx(arr, i);

		m = parse_event_rule(token, type, res);
		if (m)
			list_add_tail(&m->node, list);

		if (res->ret)
			return -1;
	}

	return 0;
}

static void
set_event_rules(struct ipc_request *req, struct json_object *response)
{
	struct ipc_client *client = req->client;
	struct ipc_request_result res = {};
	struct json_object *data;
	struct event_rule_matcher *m, *tmp;
	LIST_HEAD(list);

	if (!json_object_object_get_ex(req->root, "data", &data)) {
		res.ret = -EINVAL;
		res.msg = "no data parameter";
		goto out;
	}

	if (parse_event_rules(data, "connections", EVR_TYPE_CONNTRACK, &list,
			      &res))
		goto err_delete_lists;
	if (parse_event_rules(data, "traffic_instances", EVR_TYPE_TRAFFIC_INST,
			      &list, &res))
		goto err_delete_lists;
	if (parse_event_rules(data, "devices", EVR_TYPE_DEVICE, &list, &res))
		goto err_delete_lists;

	pthread_mutex_lock(&client->lock);
	/* first, delete all old event rules for the client, then populate the
	 * list we've made into the client's list
	 */
	list_for_each_entry_safe(m, tmp, &client->event_rules, node) {
		list_del(&m->node);
		free(m);
	}
	list_for_each_entry_safe(m, tmp, &list, node) {
		list_del(&m->node);
		list_add_tail(&m->node, &client->event_rules);
	}
	pthread_mutex_unlock(&client->lock);
	goto out;

err_delete_lists:
	list_for_each_entry_safe(m, tmp, &list, node) {
		list_del(&m->node);
		free(m);
	}

out:
	set_response_data(response, res.ret, res.msg);
}

static struct json_object
*json_object_new_event_rule_event(int type, int action, void *data,
				  struct event_rule_matcher *m)
{
	struct json_object *ob = json_object_new_object();

	if (type == EVR_TYPE_TRAFFIC_INST) {
		json_object_object_add(ob, "type",
				       json_object_new_string("traffic_instance"));
		json_object_object_add(ob, "data",
				       json_object_new_traffic_instance(data));
	} else if (type == EVR_TYPE_CONNTRACK) {
		json_object_object_add(ob, "type",
				       json_object_new_string("connection"));
		json_object_object_add(ob, "data",
				       json_object_new_connection(data));
	} else if (type == EVR_TYPE_DEVICE) {
		json_object_object_add(ob, "type",
				       json_object_new_string("device"));
		json_object_object_add(ob, "data",
				       json_object_new_device(data));
	}

	if (action == EVR_ACT_NEW) {
		json_object_object_add(ob, "action",
				       json_object_new_string("new"));
	} else if (action == EVR_ACT_DEL) {
		json_object_object_add(ob, "action",
				       json_object_new_string("delete"));
	}

	json_object_object_add(ob, "rule",
			       json_object_new_matcher(&m->matcher));

	return ob;
}

void publish_event_rule_event(struct ipc_client *client, int type, int action,
			      void *data, struct event_rule_matcher *m)
{
	struct json_object *ob;
	const char *msg;

	ob = init_event("event_rule_event", NULL);

	json_object_object_add(ob, "data",
			       json_object_new_event_rule_event(type, action,
								data, m));

	msg = json_object_to_json_string_ext(ob, JSON_C_TO_STRING_PLAIN);
	ipc_tx_msg(client, msg);

	json_object_put(ob);
}

static struct ipc_cmd_handler cmd_handlers[] = {
	{.cmd = "get_db",			.hdlr = get_db},
	{.cmd = "get_traffic_instances",	.hdlr = get_traffic_instances},
	{.cmd = "set_traffic_instance",		.hdlr = set_traffic_instance},
	{.cmd = "get_devices",			.hdlr = get_devices},
	{.cmd = "set_device",			.hdlr = set_device},
	{.cmd = "get_connections",		.hdlr = get_connections},
	{.cmd = "set_connection",		.hdlr = set_connection},
	{.cmd = "get_rules",			.hdlr = get_rules},
	{.cmd = "set_rules",			.hdlr = set_rules},
	{.cmd = "get_interfaces",		.hdlr = get_interfaces},
	{.cmd = "get_queues",			.hdlr = get_queues},
	{.cmd = "get_system_cfg",		.hdlr = get_system_cfg},
	{.cmd = "set_system_cfg",		.hdlr = set_system_cfg},
	{.cmd = "get_subscriptions",		.hdlr = get_subscriptions},
	{.cmd = "set_subscriptions",		.hdlr = set_subscriptions},
	{.cmd = "get_event_rules",		.hdlr = get_event_rules},
	{.cmd = "set_event_rules",		.hdlr = set_event_rules},
};

void ipc_rx_msg(struct ipc_client *client, char *data)
{
	struct ipc_request req = {};
	struct json_object *j, *token, *response;
	int i;

	j = json_tokener_parse(data);
	req.client = client;
	req.root = j;

	if (!json_object_object_get_ex(j, "cmd", &token)) {
		warn("unable to parse cmd from JSON\n");
		goto out;
	}
	req.cmd = json_object_get_string(token);
	if (!req.cmd) {
		warn("JSON did not have a valid cmd string\n");
		goto out;
	}

	if (json_object_object_get_ex(j, "ref", &token)) {
		req.ref = token;
		json_object_get(token);
	} else {
		warn("unable to parse ref from JSON\n");
	}
	json_object_object_get_ex(j, "data", &req.data);

	debug("%s\n", req.cmd);
	for (i = 0; i < ARRAY_SIZE(cmd_handlers); i++) {
		const char *msg;

		if (strcmp(cmd_handlers[i].cmd, req.cmd))
			continue;

		response = init_response(&req);
		cmd_handlers[i].hdlr(&req, response);

		msg = json_object_to_json_string_ext(response,
						     JSON_C_TO_STRING_PLAIN);
		ipc_tx_msg(req.client, msg);

		/* note: msg is freed by the json library */
		json_object_put(response);
		goto out;
	}

	warn("unknown command: %s\n", req.cmd);

out:
	json_object_put(req.ref);
	json_object_put(j);
}

int ipc_tx_msg(struct ipc_client *client, const char *msg)
{
	struct ipc_tx_msg *m;
	int ret;

	pthread_mutex_lock(&client->lock);

	if (client->write_queue_len >= IPC_QUEUE_LIMIT) {
		ret = -ENOBUFS;
		goto err;
	}

	if (client->ws_data) {
		ret = ws_tx_message(client, msg);
		goto out;
	}

	m = ipc_tx_msg_alloc(client);
	if (!m) {
		ret = -ENOMEM;
		goto err;
	}

	ret = ipc_tx_msg_append(m, msg, strlen(msg) + 1);
	if (ret)
		goto err_free_msg;

	ipc_tx_msg_complete(m);

out:
	pthread_mutex_unlock(&client->lock);
	return ret;

err_free_msg:
	ipc_tx_msg_cancel(m);
err:
	pthread_mutex_unlock(&client->lock);
	return ret;
}

struct ipc_tx_msg *ipc_tx_msg_alloc(struct ipc_client *client)
{
	struct ipc_tx_msg *m;

	m		= zalloc(sizeof(*m));
	if (!m)
		return NULL;
	m->client	= client;
	m->cur		= sizeof(struct qoed_cmd);
	m->buflen	= RLEN_SIZE_INC;
	m->buf		= zalloc(m->buflen);
	if (!m->buf) {
		perror("allocating ipc request buffer");
		goto err_free;
	}
	return m;

err_free:
	free(m);
	return NULL;
}

int ipc_tx_msg_append(struct ipc_tx_msg *m, const void *data, size_t len)
{
	char *buf;

	if (m->buflen < (m->cur + len)) {
		void *new;

		m->buflen += ((len / RLEN_SIZE_INC) + 1) * RLEN_SIZE_INC;
		new = realloc(m->buf, m->buflen);
		if (!new) {
			perror("reallocating ipc request buffer");
			return -ENOMEM;
		}
		m->buf = new;
	}

	buf = m->buf;
	memcpy(&buf[m->cur], data, len);
	m->cur += len;
	return 0;
}

void ipc_tx_msg_complete(struct ipc_tx_msg *m)
{
	struct qoed_cmd *cmd = m->buf;

	cmd->len = m->cur - sizeof(*cmd);
	m->len = m->cur;
	m->cur = 0;

	list_add_tail(&m->node, &m->client->write_queue);
	m->client->write_queue_len++;
}

void ipc_tx_msg_cancel(struct ipc_tx_msg *m)
{
	free(m->buf);
	free(m);
}

static int ipc_client_write(struct ipc_client *client)
{
	struct ipc_tx_msg *m;
	char *buf;
	int ret;

	if (list_empty(&client->write_queue))
		return 0;

	m	= list_first_entry(&client->write_queue,
				   struct ipc_tx_msg, node);
	buf	= m->buf;
	ret	= write(client->fd, &buf[m->cur], m->len - m->cur);
	if (ret < 0) {
		if (errno == EWOULDBLOCK || errno == EAGAIN)
			return 0;
		return ret;
	}
	m->cur	+= ret;

	if (m->cur == m->len) {
		list_del(&m->node);
		client->write_queue_len--;
		free(m->buf);
		free(m);
	}
	return 0;
}

static int ipc_client_read(struct ipc_client *client)
{
	struct qoed_cmd *cmd;
	int ret;

	if (!client->buf) {
		client->alloc_len = sizeof(*cmd);
		client->buf = zalloc(client->alloc_len);
	}

	cmd = (void *)client->buf;

	ret = read(client->fd, &client->buf[client->cur],
		   client->alloc_len - client->cur);
	trace("client %d reading: %d\n", client->fd, ret);
	if (!ret)
		return -1;
	if (ret < 0) {
		if (errno == EWOULDBLOCK || errno == EAGAIN)
			return 0;
		perror("read");
		return ret;
	}

	client->cur += ret;
	trace("cur %d\n", client->cur);
	/* keep reading until we have received the whole message */
	if (client->cur < sizeof(*cmd))
		return 0;

	trace("cmd->len %d\n", cmd->len);
	if (cmd->len > WS_MAX_JSON_BUFFER) {
		err("client %d: cmd->len %u exceeds limit %u\n",
		    client->fd, cmd->len, WS_MAX_JSON_BUFFER);
		goto err_free_buf;
	}
	if (client->alloc_len != (cmd->len + sizeof(*cmd))) {
		size_t new_len = cmd->len + sizeof(*cmd);
		char *new_buf = realloc(client->buf, new_len);

		if (!new_buf) {
			err("client %d: realloc failed for %zu bytes\n",
			    client->fd, new_len);
			goto err_free_buf;
		}
		client->buf = new_buf;
		client->alloc_len = new_len;
	}
	if (client->cur < client->alloc_len)
		return 0;

	/* handle the command and free the buffers */
	ipc_rx_msg(client, cmd->data);

	free(client->buf);
	client->buf = NULL;
	client->alloc_len = 0;
	client->cur = 0;

	return 0;

err_free_buf:
	free(client->buf);
	client->buf = NULL;
	client->alloc_len = 0;
	client->cur = 0;

	return -1;
}

static void server_event(struct epoll_event *ev)
{
	struct ipc_client *client;
	struct ipc_epoll_data *data;
	struct epoll_event event;
	struct sockaddr addr;
	socklen_t addrlen = 0;
	int fd, ret;

	data = ev->data.ptr;

	/* accept new connections */
	fd = accept(data->fd, &addr, &addrlen);
	if (fd < 0) {
		if (errno == EWOULDBLOCK || errno == EAGAIN)
			return;
		ret = fd;
		err("unable to accept connection: %d (%s)\n", errno,
		    strerror(errno));
		return;
	}

	ret = fcntl(fd, F_GETFL);
	if (ret < 0) {
		ret = -errno;
		err("error running fcntl F_GETFL: %d (%s)\n", errno,
		    strerror(errno));
		goto err_close;
	}

	/* make the socket non-blocking */
	ret = fcntl(fd, F_SETFL, ret | O_NONBLOCK);
	if (ret < 0) {
		ret = -errno;
		err("error running fcntl F_SETFL: %d (%s)\n", errno,
		    strerror(errno));
		goto err_close;
	}

	client = alloc_ipc_client(fd, &addr, addrlen);
	if (!client) {
		err("unable to allocate ipc client for fd %d\n", fd);
		goto err_close;
	}

	/* add to epoll */
	data = zalloc(sizeof(*data));
	data->type = ET_CLIENT;
	data->fd = fd;
	data->data = client;

	event.events = EPOLLIN | EPOLLOUT;
	event.data.ptr = data;
	ret = epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &event);
	if (ret) {
		err("unable to add JSON client socket to epoll: %d (%s)\n",
		    errno, strerror(errno));
		goto err_delete_client;
	}
	return;

err_delete_client:
	debug("closing client socket %d\n", client->fd);
	delete_ipc_client(client);
err_close:
	close(fd);
}

static void client_event(struct epoll_event *ev)
{
	struct ipc_epoll_data *data = ev->data.ptr;
	struct ipc_client *client = data->data;

	if (ev->events & EPOLLOUT)
		ipc_client_write(client);
	if (ev->events & EPOLLIN)
		ipc_client_read(client);
	if (ev->events & EPOLLHUP) {
		debug("closing client socket %d\n", client->fd);
		epoll_ctl(epfd, EPOLL_CTL_DEL, client->fd, NULL);
		close(client->fd);
		delete_ipc_client(client);
		free(data);
	}
}

static void *ipc_thread(void *d)
{
	struct epoll_event ev;
	struct ipc_client *client, *tmp;
	struct ipc_epoll_data *data;
	int ret;

	while (!qoedrt.quit) {
		ret = epoll_wait(epfd, &ev, 1, POLL_TIMEOUT_MS);
		if (ret == 0)
			continue;
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			warn("epoll wait failure errno %d (%s)\n", errno,
			     strerror(errno));
			break;
		}

		if (ev.events & EPOLLERR)
			trace("error on fd %d:", ev.data.fd);

		data = ev.data.ptr;
		switch (data->type) {
		case ET_SERVER:
			server_event(&ev);
			break;
		case ET_CLIENT:
			client_event(&ev);
			break;
		}
	}

	/* cleanup */
	pthread_rwlock_wrlock(&ipc_clients.lock);
	list_for_each_entry_safe(client, tmp, &ipc_clients.head, node) {
		bool is_ws;

		pthread_mutex_lock(&client->lock);
		is_ws = !!client->ws_data;
		pthread_mutex_unlock(&client->lock);

		/* ignore websocket clients */
		if (is_ws)
			continue;

		close(client->fd);
		list_del_init(&client->node);
		ipc_clients.size--;
		debug("table size %lu\n", ipc_clients.size);
		put(ipc_client, client);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);

	return NULL;
}

static void ipc_subscriptions_stats_publish(struct ipc_stats_data *pub_data)
{
	struct ipc_client *client;
	struct json_object *ob, *data;
	struct json_object *traffic_instances = NULL;
	struct json_object *devices = NULL;
	struct json_object *connections = NULL;
	struct json_object *queues = NULL;
	struct json_object *interfaces = NULL;
	const char *msg;
	int data_count;

	pthread_rwlock_rdlock(&ipc_clients.lock);
	/* construct list of required subscription messages */
	list_for_each_entry(client, &ipc_clients.head, node) {
		pthread_mutex_lock(&client->lock);

		if (!client->subscriptions.needs_publish) {
			trace("skip client as needs_publish is not set\n");
			goto next;
		}
		client->subscriptions.needs_publish = 0;

		ob = init_event("subscription_data", &pub_data->ts);

		data = json_object_new_object();
		data_count = 0;
		if (client->subscriptions.traffic_instances) {
			if (!traffic_instances) {
				traffic_instances =
					json_object_new_traffic_instances();
			}

			json_object_get(traffic_instances);
			json_object_object_add(data, "traffic_instances",
					       traffic_instances);
			data_count++;
		}
		if (client->subscriptions.devices) {
			if (!devices)
				devices = json_object_new_devices();

			json_object_get(devices);
			json_object_object_add(data, "devices", devices);
			data_count++;
		}
		if (client->subscriptions.connections) {
			if (!connections)
				connections = json_object_new_connections();

			json_object_get(connections);
			json_object_object_add(data, "connections",
					       connections);
			data_count++;
		}
		if (client->subscriptions.queues) {
			if (!queues)
				queues = json_object_new_queues();
			/* coverity[atomicity] - CID 123181 - queues is local */
			json_object_get(queues);
			json_object_object_add(data, "queues", queues);
			data_count++;
		}
		if (client->subscriptions.interfaces) {
			if (!interfaces)
				interfaces = json_object_new_interfaces();

			json_object_get(interfaces);
			json_object_object_add(data, "interfaces", interfaces);
			data_count++;
		}
		json_object_object_add(ob, "data", data);

		/* send JSON to client */
		if (data_count) {
			msg = json_object_to_json_string_ext(ob,
							     JSON_C_TO_STRING_PLAIN);
			ipc_tx_msg(client, msg);
		}

		/* cleanup */
		json_object_put(ob);

next:
		pthread_mutex_unlock(&client->lock);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);

	if (traffic_instances)
		json_object_put(traffic_instances);
	if (devices)
		json_object_put(devices);
	if (connections)
		json_object_put(connections);
	if (queues)
		json_object_put(queues);
	if (interfaces)
		json_object_put(interfaces);
}

static int ipc_subscriptions_timer(struct event_inst *timer)
{
	struct ipc_stats_data data;
	struct timespec internal_ts;
	struct timespec ts;
	struct ipc_client *client;
	int needs_stats = 0;
	u64 cur;

	clock_gettime(CLOCK_REALTIME, &ts);
	clock_gettime(CLOCK_MONOTONIC, &internal_ts);
	cur = ts_to_msec(&internal_ts);

	atomic_set(&stats_epoch, ts.tv_sec);

	pthread_rwlock_rdlock(&ipc_clients.lock);
	list_for_each_entry(client, &ipc_clients.head, node) {
		pthread_mutex_lock(&client->lock);

		u64 last = ts_to_msec(&client->subscriptions.last_ts);

		trace("client %d - cur %" U64 ", last %" U64 ", rate %d\n",
		      client->fd, cur, last, client->subscriptions.rate);
		if (last && (cur - last) < client->subscriptions.rate)
			goto next;

		/* set the current timestamp for the request */
		needs_stats = 1;
		client->subscriptions.needs_publish = 1;
		memcpy(&client->subscriptions.last_ts, &internal_ts,
		       sizeof(client->subscriptions.last_ts));

next:
		pthread_mutex_unlock(&client->lock);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);

	if (!needs_stats)
		return 0;

	memcpy(&data.ts, &ts, sizeof(ts));
	memcpy(&data.internal_ts, &internal_ts, sizeof(ts));

	trace("getting conntrack stats...\n");
	conntrack_resync();
	ipc_subscriptions_stats_publish(&data);

	return 0;
}

static int ipc_start_json_server(void)
{
	struct epoll_event ev;
	struct ipc_epoll_data *data;
	struct sockaddr_un addr = {0};
	struct sockaddr *paddr = (struct sockaddr *)&addr;
	int err, s;

	unlink(QOED_SERVER_PATH);

	s = socket(AF_UNIX, SOCK_STREAM, 0);
	if (s < 0) {
		perror("socket");
		return s;
	}

	strcpy(addr.sun_path, QOED_SERVER_PATH);
	addr.sun_family = AF_UNIX;
	err = bind(s, paddr, strlen(addr.sun_path) + sizeof(addr.sun_family));
	if (err == -1) {
		perror("bind");
		goto err_close_s;
	}

	err = fcntl(s, F_GETFL, 0);
	if (err < 0) {
		perror("fcntl F_GETFL");
		goto err_close_s;
	}

	err = fcntl(s, F_SETFL, err | O_NONBLOCK);
	if (err < 0) {
		perror("fcntl F_SETFL");
		goto err_close_s;
	}

	err = listen(s, IPC_LISTEN_LIMIT);
	if (err) {
		perror("listen");
		goto err_close_s;
	}

	/* register with epoll */
	data = zalloc(sizeof(*data));
	data->type = ET_SERVER;
	data->fd = s;

	ev.events = EPOLLIN;
	ev.data.ptr = data;

	err = epoll_ctl(epfd, EPOLL_CTL_ADD, s, &ev);
	if (err) {
		err("unable to add JSON server socket to epoll\n");
		goto err_free_data;
	}

	server_epoll_data = data;
	server_fd = s;

	return 0;

err_free_data:
	free(data);
err_close_s:
	close(s);
	return err;
}

int ipc_init(void)
{
	pthread_attr_t attr;
	int err;

	epfd = epoll_create1(0);
	if (epfd == -1) {
		err("epoll_create errno %d\n", errno);
		err = -1;
		goto err;
	}

	err = ipc_start_json_server();
	if (err)
		goto err_close_epfd;

	subscriptions_timer = event_create_interval(CLOCK_MONOTONIC, 0,
						    IPC_SUB_TIMER_SEC, 0,
						    ipc_subscriptions_timer,
						    NULL);
	if (!subscriptions_timer) {
		err = -1;
		goto err_close_epfd;
	}

	err = pthread_attr_init(&attr);
	if (err) {
		perror("pthread_attr_init");
		goto err_stop_timer;
	}
	err = pthread_create(&ipc_tid, &attr, &ipc_thread, NULL);
	pthread_attr_destroy(&attr);
	if (err) {
		perror("pthread_create");
		goto err_stop_timer;
	}

	return 0;

err_stop_timer:
	event_deregister(subscriptions_timer);
	event_free(subscriptions_timer);
err_close_epfd:
	close(epfd);
	epfd = -1;
err:
	return err;
}

void ipc_exit(void)
{
	debug("waiting for ipc...\n");
	event_deregister(subscriptions_timer);
	event_free(subscriptions_timer);

	pthread_join(ipc_tid, NULL);
	unlink(QOED_SERVER_PATH);

	if (server_epoll_data) {
		free(server_epoll_data);
		server_epoll_data = NULL;
	}
	if (server_fd >= 0) {
		close(server_fd);
		server_fd = -1;
	}

	close(epfd);
	debug("ipc exited\n");
}
