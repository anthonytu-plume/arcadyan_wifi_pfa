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
#include <compiler.h>
#include <classifier.h>
#include <bcm_classify_api.h>
#include <tcaml_ipc_defs.h> /* installed by the tcaml package */
#include <qoed_local.h>
#include <tables.h>
#include <log.h>
#include <json-c/json.h>
#include <rules.h>

#define TCAML_DB_MAX_ENTRIES 1024 /* bounds the id-indexed db array */

/* --- variables --- */
static int db_len;
static char **db;
static bcm_classify_handle hdl;
static pthread_t tid;

/* --- functions --- */
static void handle_new_classification_msg(struct bcm_classify_tuple *bcm_tuple, struct bcm_classify_cdata *cdata)
{
	struct ct_tuple tuple = {};
	struct conntrack *ct;
	struct ti_change change = {};
	size_t addr_size;
	const struct tcaml_cdata_payload *payload;

	if (!cdata || !cdata->name || strcmp(cdata->name, TCAML_CLASSIFIER_NAME) != 0) {
		trace("tcaml: ignoring traffic msg, cdata name '%s' != tcaml\n",
		      cdata && cdata->name ? cdata->name : "(null)");
		return;
	}

	if (!cdata->payload || cdata->payload_len < sizeof(*payload)) {
		trace("tcaml: ignoring traffic msg, payload=%p len=%zu (need >= %zu)\n",
		      cdata->payload, cdata->payload_len, sizeof(*payload));
		return;
	}

	payload = cdata->payload;

	trace("tcaml: rx traffic msg family=%u proto=%u category=%u confidence=%u\n",
	      bcm_tuple->family, bcm_tuple->proto, payload->category, payload->confidence);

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

	if (payload->category == TCAML_INVALID_ID) {
		trace("tcaml returned no classification for tuple %s\n",
		      format_conntrack_tuple(&tuple));
		return;
	}

	ct = find_conntrack(&tuple);
	if (!ct) {
		debug("tcaml classification for %s did not match any conntrack\n",
		      format_conntrack_tuple(&tuple));
		return;
	}

	if (!ct->ti || ct->ti->classifiers.tcaml.cat_id != payload->category) {
		info("ct %s changing to TCAML category %d (confidence %u)\n",
		     format_conntrack_concise(ct), payload->category,
		     payload->confidence);

		change.classifiers.tcaml.cat_id = payload->category;
		set_bit(APP_CLASSIFIER_TCAML, &change.__set_mask);
		conntrack_change_traffic_inst(ct, &change);
	}

	if (ct->ti)
		ct->ti->classifiers.tcaml.confidence = payload->confidence;

	put(conntrack, ct);
}

static void free_tcaml_db(void)
{
	int i;

	if (!db)
		return;

	for (i = 0; i < db_len; i++)
		free(db[i]);
	free(db);

	db_len = 0;
	db = NULL;
}

static void handle_db_entry_msg(struct bcm_db_entry *entry)
{
	if (!entry->classifier || strcmp(entry->classifier, TCAML_CLASSIFIER_NAME) != 0) {
		trace("tcaml: ignoring db msg, classifier '%s' != tcaml\n",
		      entry->classifier ? entry->classifier : "(null)");
		return;
	}

	if (entry->type != TCAML_DB_TYPE_CATEGORY) {
		trace("tcaml: ignoring db msg, type=%u != TCAML_DB_TYPE_CATEGORY\n",
		      entry->type);
		return;
	}

	if (!entry->name) {
		trace("tcaml: ignoring db msg id=%u, no name\n", entry->id);
		return;
	}

	if (entry->id >= TCAML_DB_MAX_ENTRIES) {
		warn("tcaml db id %u out of range\n", entry->id);
		return;
	}

	debug("tcaml: rx db entry id=%u name='%s'\n", entry->id, entry->name);

	/* Expand the array if needed */
	if (entry->id >= (u32)db_len) {
		char **new_db = realloc(db, (entry->id + 1) * sizeof(char *));
		if (!new_db) {
			err("unable to alloc memory for tcaml db!\n");
			return;
		}
		/* zero out the new entries */
		memset(new_db + db_len, 0, (entry->id + 1 - db_len) * sizeof(char *));
		db = new_db;
		db_len = entry->id + 1;
	}

	if (db[entry->id])
		free(db[entry->id]);

	db[entry->id] = strdup(entry->name);
}

static void tcaml_msg_cb(struct bcm_classify_msg *msg, void *arg)
{
	trace("tcaml: rx msg cmd=%d type=%d\n", msg->cmd, msg->type);

	if (msg->type == BCM_CLASSIFY_MSG_TRAFFIC)
		handle_new_classification_msg(&msg->data.traffic.tuple, &msg->data.traffic.cdata);
	else if (msg->type == BCM_CLASSIFY_MSG_DB)
		handle_db_entry_msg(&msg->data.db);
	else
		trace("tcaml: rx msg with unhandled type=%d\n", msg->type);
}

static void *tcaml_thread(void *_)
{
	debug("tcaml thread started\n");

	/*
	 * Independent of tcamld: keeps receiving while tcamld is absent, stops
	 * or restarts, and only returns once tcaml_exit() stops the receiver.
	 */
	bcm_classify_process_msg(hdl);

	debug("tcaml thread done\n");

	return NULL;
}

static int tcaml_db_len(void)
{
	return db_len;
}

static const char *tcaml_str(u32 id)
{
	if (id < (u32)db_len && db && db[id])
		return db[id];

	return "Unknown";
}

static int tcaml_init(void)
{
	pthread_attr_t attr;
	int ret;

	hdl = bcm_classify_receiver_init(BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC) | BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB),
				  tcaml_msg_cb, NULL);
	if (!hdl) {
		err("error initializing libbcm_classify\n");
		return -EINVAL;
	}
	debug("tcaml: ipc receiver initialized, hdl=%p\n", hdl);

	/*
	 * tcamld only pushes its category labels once, right after it
	 * connects; if we start (or restart) after that, we would otherwise
	 * never learn them. Ask tcamld to resend, if it's already up. Must
	 * happen before the receive thread starts, see bcm_classify_request_db_resync().
	 */
	if (bcm_classify_request_db_resync(hdl, TCAML_CLASSIFIER_NAME, TCAML_DB_TYPE_CATEGORY))
		debug("tcaml: db resync request not sent (tcamld not up yet?)\n");

	ret = pthread_attr_init(&attr);
	if (ret) {
		perror("tcaml pthread_attr_init");
		goto err_close_classify;
	}
	ret = pthread_create(&tid, &attr, &tcaml_thread, NULL);
	pthread_attr_destroy(&attr);
	if (ret) {
		perror("tcaml pthread_create");
		goto err_close_classify;
	}

	return 0;

err_close_classify:
	bcm_classify_receiver_disconnect(hdl);
	return ret;
}

static void tcaml_exit(void)
{
	debug("waiting for tcaml...\n");
	/* stop and join before freeing, the thread still uses hdl */
	bcm_classify_receiver_stop(hdl);
	pthread_join(tid, NULL);
	bcm_classify_receiver_disconnect(hdl);

	free_tcaml_db();

	debug("tcaml exited\n");
}

static unsigned int tcaml_hash(const void *data)
{
	const struct tcaml_data *d = data;

	return d->cat_id;
}

static int tcaml_cmp(const void *a, const void *b)
{
	const struct tcaml_data *ta = a, *tb = b;

	return ta->cat_id != tb->cat_id;
}

static struct json_object *tcaml_to_json(const void *data)
{
	const struct tcaml_data *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "category",
			       json_object_new_int(d->cat_id));
	json_object_object_add(ob, "confidence",
			       json_object_new_int(d->confidence));
	return ob;
}

static void tcaml_get_db_fn(struct json_object *parent)
{
	struct json_object *ob, *arr;
	struct json_object *data;
	int i;

	ob = json_object_new_object();
	arr = json_object_new_array();

	for (i = 0; i < tcaml_db_len(); i++) {
		if (!db[i]) continue;
		data = json_object_new_object();
		json_object_object_add(data, "id", json_object_new_int(i));
		json_object_object_add(data, "name",
				       json_object_new_string(tcaml_str(i)));
		json_object_array_add(arr, data);
	}

	json_object_object_add(ob, "category", arr);
	json_object_object_add(parent, "tcaml", ob);
}

static const char *tcaml_app_format(const void *data, int concise)
{
	static char __thread buf[16];
	const struct tcaml_data *d = data;

	if (concise) {
		snprintf(buf, sizeof(buf), "0x%x", d->cat_id);
		return buf;
	}

	return tcaml_str(d->cat_id);
}

static const struct classifier_field tcaml_fields[] = {
	{
		.key			= "category",
		.description		= "TCAML Category",
		.type			= FIELD_U32,
		.data_offset		= offsetof(struct tcaml_data, cat_id),
		.is_primary		= 1,
		.specificity		= 80,
		.specificity_group	= 0,
	},
};

const struct app_classifier tcaml_app_classifier = {
	.name		= "tcaml",
	.display	= "TCAML",
	.fields		= tcaml_fields,
	.num_fields	= ARRAY_SIZE(tcaml_fields),
	.bit_base	= MATCHER_BIT_TCAML_CAT_ID,
	.hash		= tcaml_hash,
	.cmp		= tcaml_cmp,
	.format		= tcaml_app_format,
	.to_json	= tcaml_to_json,
	.get_db		= tcaml_get_db_fn,
	.init		= tcaml_init,
	.exit		= tcaml_exit,
};

struct rule_parser_entry tcaml_app_yaml_entry = {
	.name	= "tcaml_app_entry",
	.key	= "tcaml",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("category", rules_parse_u32,
				  MATCHER_BIT_TCAML_CAT_ID,
				  matcher.classifiers.tcaml.cat_id),
		NULL,
	},
};
