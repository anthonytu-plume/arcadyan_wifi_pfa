/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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
#include <errno.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <string.h>

#include <netlink/netlink.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>

#include <compiler.h>
#include <classifier.h>
#include <bcm_classify_api.h>
#include <qoed_local.h>
#include <tables.h>
#include <log.h>
#include <json-c/json.h>
#include <rules.h>

/* --- variables --- */
static pthread_t tid;
static bcm_classify_handle hdl;

struct netduma_db_entry {
	u32 id;
	char *name;
};

struct netduma_db {
	struct netduma_db_entry *entries;
	int count;
};

static struct netduma_db app_db;
static struct netduma_db cat_db;
static struct netduma_db type_db;

/* --- nla policies --- */
static struct nla_policy ndma_app_policy[NDMA_APP_MAX + 1] = {
	[NDMA_APP_ID]		= { .type = NLA_U32 },
};

static struct nla_policy ndma_dev_policy[NDMA_DEV_MAX + 1] = {
	[NDMA_DEV_CATEGORY]	= { .type = NLA_U16 },
	[NDMA_DEV_TYPE]		= { .type = NLA_U32 },
	[NDMA_DEV_MODEL_NAME]	= { .type = NLA_STRING },
	[NDMA_DEV_OS]		= { .type = NLA_STRING },
	[NDMA_DEV_RESOLUTION]	= { .type = NLA_STRING },
	[NDMA_DEV_VERSION]	= { .type = NLA_STRING },
};

/* --- functions --- */
static const char *db_type_str(u16 type)
{
	switch (type) {
	case NDMA_DB_TYPE_APP:		return "APP";
	case NDMA_DB_TYPE_DEV_CAT:	return "DEV_CAT";
	case NDMA_DB_TYPE_DEV_TYPE:	return "DEV_TYPE";
	default:			return "?";
	}
}

static void netduma_free_db(struct netduma_db *db)
{
	int i;

	for (i = 0; i < db->count; i++)
		free(db->entries[i].name);
	free(db->entries);
	db->entries = NULL;
	db->count = 0;
}

static void store_db_entry(struct netduma_db *db, u32 id, const char *name)
{
	struct netduma_db_entry *new_entries;
	int i;

	for (i = 0; i < db->count; i++) {
		if (db->entries[i].id != id)
			continue;

		free(db->entries[i].name);
		db->entries[i].name = strdup(name);
		return;
	}

	new_entries = realloc(db->entries, (db->count + 1) * sizeof(*db->entries));
	if (!new_entries) {
		err("Failed to realloc netduma db\n");
		return;
	}
	db->entries = new_entries;
	db->entries[db->count].id = id;
	db->entries[db->count].name = strdup(name);
	db->count++;
}

static void netduma_handle_db_entry(struct bcm_db_entry *entry)
{
	if (!entry->classifier || strcmp(entry->classifier, "netduma") != 0)
		return;

	if (!entry->name)
		return;

	trace("db update type=%u (%s) id=%u name=%s\n", entry->type,
	      db_type_str(entry->type), entry->id, entry->name);

	if (entry->type == NDMA_DB_TYPE_APP)
		store_db_entry(&app_db, entry->id, entry->name);
	else if (entry->type == NDMA_DB_TYPE_DEV_CAT)
		store_db_entry(&cat_db, entry->id, entry->name);
	else if (entry->type == NDMA_DB_TYPE_DEV_TYPE)
		store_db_entry(&type_db, entry->id, entry->name);
	else
		warn("unknown db_type %u\n", entry->type);
}

static void netduma_handle_traffic_class(struct bcm_classify_tuple *bcm_tuple, struct bcm_classify_cdata *cdata)
{
	struct nlattr *tb_app[NDMA_APP_MAX + 1];
	struct ct_tuple tuple = {};
	struct conntrack *ct;
	struct ti_change change = {};
	u32 app_id;
	size_t addr_size;

	if (!cdata || !cdata->name || strcmp(cdata->name, "netduma") != 0)
		return;

	if (!cdata->payload || cdata->payload_len == 0)
		return;

	/* nla_parse() only reads the payload; libnl just lacks the const */
	if (nla_parse(tb_app, NDMA_APP_MAX, (struct nlattr *)cdata->payload, cdata->payload_len, ndma_app_policy)) {
		warn("failed to parse netduma app payload\n");
		return;
	}

	if (!tb_app[NDMA_APP_ID]) {
		warn("netduma app id not found\n");
		return;
	}
	app_id = nla_get_u32(tb_app[NDMA_APP_ID]);

	if (bcm_tuple->family == AF_INET6)
		addr_size = sizeof(bcm_tuple->src_ip.v6);
	else
		addr_size = sizeof(bcm_tuple->src_ip.v4);

	tuple.family = bcm_tuple->family;
	tuple.proto = bcm_tuple->proto;
	memcpy(&tuple.src.ip, &bcm_tuple->src_ip, addr_size);
	memcpy(&tuple.dst.ip, &bcm_tuple->dst_ip, addr_size);
	tuple.src.port = bcm_tuple->src_port;
	tuple.dst.port = bcm_tuple->dst_port;

	ct = find_conntrack(&tuple);
	if (!ct) {
		trace("netduma traffic classification for %s did not match any conntrack\n",
		      format_conntrack_tuple(&tuple));
		return;
	}

	if (!ct->ti || ct->ti->classifiers.netduma.app_id != app_id) {
		info("ct %s changing to Netduma app %d\n",
		     format_conntrack_concise(ct), app_id);

		change.classifiers.netduma.app_id = app_id;
		set_bit(APP_CLASSIFIER_NETDUMA, &change.__set_mask);
		conntrack_change_traffic_inst(ct, &change);
	}

	put(conntrack, ct);
}

static void netduma_handle_dev_class(struct bcm_classify_dev *bcm_dev, struct bcm_classify_cdata *cdata)
{
	struct nlattr *tb_dev[NDMA_DEV_MAX + 1];
	struct device *dev = NULL;
	int new = 0;

	/* Filter on the classifier first, so other classifiers' device
	 * messages don't trigger the warnings below. */
	if (!cdata->name || strcmp(cdata->name, "netduma") != 0) {
		debug("skipping classifier data for '%s'\n",
		      cdata->name ? cdata->name : "(null)");
		return;
	}

	/* the library guarantees a 6-byte MAC (CL_DEV_MAC policy) */
	if (!bcm_dev->mac) {
		warn("dev has no mac\n");
		return;
	}

	if (!cdata->payload || cdata->payload_len == 0) {
		warn("classifier data not found\n");
		return;
	}

	if (nla_parse(tb_dev, NDMA_DEV_MAX, (struct nlattr *)cdata->payload, cdata->payload_len, ndma_dev_policy)) {
		warn("failed to parse netduma dev payload\n");
		return;
	}

	dev = find_device_by_mac(bcm_dev->mac);
	if (!dev) {
		dev = alloc_device();
		if (!dev)
			return;
		memcpy(dev->mac, bcm_dev->mac, sizeof(dev->mac));
		new = 1;
	} else {
		pthread_mutex_lock(&devices.lock);
	}

	if (bcm_dev->device_id)
		dev->classifiers.netduma.device_id = *bcm_dev->device_id;

	if (tb_dev[NDMA_DEV_CATEGORY])
		dev->classifiers.netduma.category =
			nla_get_u16(tb_dev[NDMA_DEV_CATEGORY]);
	if (tb_dev[NDMA_DEV_TYPE])
		dev->classifiers.netduma.type =
			nla_get_u32(tb_dev[NDMA_DEV_TYPE]);

	if (tb_dev[NDMA_DEV_MODEL_NAME]) {
		free(dev->classifiers.netduma.model_name);
		dev->classifiers.netduma.model_name =
			strdup(nla_get_string(tb_dev[NDMA_DEV_MODEL_NAME]));
	}
	if (tb_dev[NDMA_DEV_OS]) {
		free(dev->classifiers.netduma.os);
		dev->classifiers.netduma.os =
			strdup(nla_get_string(tb_dev[NDMA_DEV_OS]));
	}
	if (tb_dev[NDMA_DEV_RESOLUTION]) {
		free(dev->classifiers.netduma.resolution);
		dev->classifiers.netduma.resolution =
			strdup(nla_get_string(tb_dev[NDMA_DEV_RESOLUTION]));
	}
	if (tb_dev[NDMA_DEV_VERSION]) {
		free(dev->classifiers.netduma.version);
		dev->classifiers.netduma.version =
			strdup(nla_get_string(tb_dev[NDMA_DEV_VERSION]));
	}

	if (new) {
		add_device(dev);
	} else {
		pthread_mutex_unlock(&devices.lock);
		put(device, dev);
	}
}

static void netduma_msg_cb(struct bcm_classify_msg *msg, void *arg)
{
	if (msg->type == BCM_CLASSIFY_MSG_TRAFFIC)
		netduma_handle_traffic_class(&msg->data.traffic.tuple, &msg->data.traffic.cdata);
	else if (msg->type == BCM_CLASSIFY_MSG_DEV)
		netduma_handle_dev_class(&msg->data.device.dev, &msg->data.device.cdata);
	else if (msg->type == BCM_CLASSIFY_MSG_DB)
		netduma_handle_db_entry(&msg->data.db);
}

static void *netduma_thread(void *_)
{
	debug("netduma thread started\n");

	/*
	 * Independent of the Netduma classifier: keeps receiving while it is
	 * absent, stops or restarts, and only returns once netduma_exit() stops
	 * the receiver.
	 */
	bcm_classify_process_msg(hdl);

	debug("netduma thread done\n");

	return NULL;
}

static int netduma_init(void)
{
	pthread_attr_t attr;
	int ret;

	hdl = bcm_classify_receiver_init(BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC) | BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DEVICE) |
				  BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB), netduma_msg_cb, NULL);
	if (!hdl) {
		err("error initializing libbcm_classify for netduma\n");
		return -EINVAL;
	}

	/*
	 * The Netduma classifier engine only pushes each db type once, right
	 * after it connects; if we start (or restart) after that, we would
	 * otherwise never learn its app/category/type names. Ask it to
	 * resend, if it's already up. Must happen before the receive thread
	 * starts, see bcm_classify_request_db_resync().
	 */
	if (bcm_classify_request_db_resync(hdl, "netduma", NDMA_DB_TYPE_APP) ||
	    bcm_classify_request_db_resync(hdl, "netduma", NDMA_DB_TYPE_DEV_CAT) ||
	    bcm_classify_request_db_resync(hdl, "netduma", NDMA_DB_TYPE_DEV_TYPE))
		debug("netduma: db resync request not sent (classifier not up yet?)\n");

	ret = pthread_attr_init(&attr);
	if (ret) {
		perror("netduma pthread_attr_init");
		goto err_close_classify;
	}
	ret = pthread_create(&tid, &attr, &netduma_thread, NULL);
	pthread_attr_destroy(&attr);
	if (ret) {
		perror("netduma pthread_create");
		goto err_close_classify;
	}

	return 0;

err_close_classify:
	bcm_classify_receiver_disconnect(hdl);
	return ret;
}

static void netduma_exit(void)
{
	debug("waiting for netduma...\n");
	/* stop and join before freeing, the thread still uses hdl */
	bcm_classify_receiver_stop(hdl);
	pthread_join(tid, NULL);
	bcm_classify_receiver_disconnect(hdl);

	netduma_free_db(&app_db);
	netduma_free_db(&cat_db);
	netduma_free_db(&type_db);

	debug("netduma exited\n");
}

static unsigned int netduma_hash(const void *data)
{
	const struct netduma_app *d = data;

	return d->app_id;
}

static int netduma_cmp(const void *a, const void *b)
{
	const struct netduma_app *da = a, *db = b;

	return da->app_id != db->app_id;
}

static struct json_object *netduma_app_to_json(const void *data)
{
	const struct netduma_app *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "app_id", json_object_new_int(d->app_id));
	return ob;
}

static void netduma_get_db_fn(struct json_object *parent)
{
	struct json_object *ob, *arr;
	struct json_object *data;
	int i;

	ob = json_object_new_object();
	arr = json_object_new_array();

	for (i = 0; i < app_db.count; i++) {
		data = json_object_new_object();
		json_object_object_add(data, "id",
				       json_object_new_int(app_db.entries[i].id));
		json_object_object_add(data, "name",
				       json_object_new_string(app_db.entries[i].name));
		json_object_array_add(arr, data);
	}

	json_object_object_add(ob, "app_id", arr);

	arr = json_object_new_array();
	for (i = 0; i < cat_db.count; i++) {
		data = json_object_new_object();
		json_object_object_add(data, "id",
				       json_object_new_int(cat_db.entries[i].id));
		json_object_object_add(data, "name",
				       json_object_new_string(cat_db.entries[i].name));
		json_object_array_add(arr, data);
	}

	json_object_object_add(ob, "category", arr);

	arr = json_object_new_array();
	for (i = 0; i < type_db.count; i++) {
		data = json_object_new_object();
		json_object_object_add(data, "id",
				       json_object_new_int(type_db.entries[i].id));
		json_object_object_add(data, "name",
				       json_object_new_string(type_db.entries[i].name));
		json_object_array_add(arr, data);
	}

	json_object_object_add(ob, "type", arr);

	json_object_object_add(parent, "netduma", ob);
}

static const char *netduma_db_str(struct netduma_db *db, u32 id)
{
	int i;

	for (i = 0; i < db->count; i++) {
		if (db->entries[i].id == id)
			return db->entries[i].name;
	}

	return "Unknown";
}

const char *netduma_app_str(u32 id) { return netduma_db_str(&app_db, id); }
const char *netduma_cat_str(u16 id) { return netduma_db_str(&cat_db, id); }
const char *netduma_type_str(u32 id) { return netduma_db_str(&type_db, id); }

static const char *netduma_app_format(const void *data, int concise __maybe_unused)
{
	const struct netduma_app *d = data;

	return netduma_app_str(d->app_id);
}

static const struct classifier_field netduma_app_fields[] = {
	{
		.key			= "app_id",
		.description		= "Netduma Application",
		.type			= FIELD_U32,
		.data_offset		= offsetof(struct netduma_app, app_id),
		.is_primary		= 1,
		.specificity		= 80,
		.specificity_group	= 0,
	},
};

const struct app_classifier netduma_app_classifier = {
	.name		= "netduma",
	.display	= "Netduma",
	.fields		= netduma_app_fields,
	.num_fields	= ARRAY_SIZE(netduma_app_fields),
	.bit_base	= MATCHER_BIT_NETDUMA_APP_ID,
	.hash		= netduma_hash,
	.cmp		= netduma_cmp,
	.to_json	= netduma_app_to_json,
	.format		= netduma_app_format,
	.get_db		= netduma_get_db_fn,
	.init		= netduma_init,
	.exit		= netduma_exit,
};

/* --- Netduma device classifier --- */
static struct json_object *netduma_dev_to_json(const void *data)
{
	const struct netduma_dev *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "category", json_object_new_int(d->category));
	json_object_object_add(ob, "type", json_object_new_int(d->type));
	if (d->model_name)
		json_object_object_add(ob, "model_name",
				       json_object_new_string(d->model_name));
	if (d->os)
		json_object_object_add(ob, "os", json_object_new_string(d->os));
	if (d->resolution)
		json_object_object_add(ob, "resolution",
				       json_object_new_string(d->resolution));
	if (d->version)
		json_object_object_add(ob, "version",
				       json_object_new_string(d->version));

	return ob;
}

static const char *netduma_dev_format(const void *data, int concise __maybe_unused)
{
	static char __thread buf[256];
	const struct netduma_dev *d = data;

	snprintf(buf, sizeof(buf), "cat=%s type=%s model=%s",
		 netduma_cat_str(d->category),
		 netduma_type_str(d->type),
		 d->model_name ? d->model_name : "(null)");
	return buf;
}

static void netduma_dev_free(void *data)
{
	struct netduma_dev *d = data;

	free(d->model_name);
	d->model_name = NULL;
	free(d->os);
	d->os = NULL;
	free(d->resolution);
	d->resolution = NULL;
	free(d->version);
	d->version = NULL;
}

static const struct classifier_field netduma_dev_fields[] = {
	{
		.key			= "dev_cat",
		.description		= "Netduma Device Category",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct netduma_dev, category),
		.specificity		= 20,
		.specificity_group	= 2,
	},
	{
		.key			= "dev_type",
		.description		= "Netduma Device Type",
		.type			= FIELD_U32,
		.data_offset		= offsetof(struct netduma_dev, type),
		.is_primary		= 1,
		.specificity		= 20,
		.specificity_group	= 2,
	},
};

const struct dev_classifier netduma_dev_classifier = {
	.name			= "netduma",
	.fields			= netduma_dev_fields,
	.num_fields		= ARRAY_SIZE(netduma_dev_fields),
	.specificity_group	= 2,
	.bit_base		= MATCHER_BIT_NETDUMA_CATEGORY,
	.to_json		= netduma_dev_to_json,
	.format			= netduma_dev_format,
	.on_device_free		= netduma_dev_free,
};

struct rule_parser_entry netduma_app_yaml_entry = {
	.name	= "netduma_app_entry",
	.key	= "netduma",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("app_id", rules_parse_u32,
				  MATCHER_BIT_NETDUMA_APP_ID,
				  matcher.classifiers.netduma.app_id),
		NULL
	},
};

struct rule_parser_entry netduma_dev_yaml_entry = {
	.name	= "netduma_dev_entry",
	.key	= "netduma",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("category", rules_parse_u16,
				  MATCHER_BIT_NETDUMA_CATEGORY,
				  matcher.dev.netduma.category),
		RULE_SCALAR_ENTRY("type", rules_parse_u32,
				  MATCHER_BIT_NETDUMA_TYPE,
				  matcher.dev.netduma.type),
		NULL
	},
};
