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
#include <errno.h>
#include <sys/timerfd.h>
#include <json-c/json.h>
#include <list.h>
#include <qoed_local.h>
#include <tables.h>
#include <telemetry.h>

#define TEL_TIMER_SEC_MIN		1
#define TEL_TIMER_SEC_MAX		3
#define TEL_OVERRUN_THRESHOLD		90  /* Percent of interval before considering overrun */
#define TEL_CONSECUTIVE_TRIGGER		3   /* Overruns before increasing interval */
#define TEL_CONSECUTIVE_RECOVER		10  /* Normal runs before decreasing interval */
#define HISTOGRAM_MAX_BINS		16
#define HISTOGRAM_FORMAT_BUF_SIZE	320
#define TM_MAX_GROUPS			64
#define TM_MAX_METRICS_PER_GROUP	256

/* --- function declarations --- */
static int telemetry_set_enabled(struct ipc_client *client,
				 struct telemetry_module_cfg *cfg, u8 enable,
				 const struct telemetry_module *mod);

/* --- variables --- */
static struct event_inst *telemetry_timer;
static u32 current_timer_interval = TEL_TIMER_SEC_MIN;
static int consecutive_overruns;
static int consecutive_normal;

/* --- functions --- */
static struct tm_metric_cfg *tm_metric_alloc(const char *name)
{
	struct tm_metric_cfg *metric;

	metric = zalloc(sizeof(*metric));
	if (!metric)
		goto err;

	metric->name = strdup(name);
	if (!metric->name)
		goto err_free_metric;

	metric->enabled = true;
	INIT_LIST_HEAD(&metric->node);
	return metric;

err_free_metric:
	free(metric);
err:
	return NULL;
}

static void tm_metric_free(struct tm_metric_cfg *metric)
{
	if (!metric)
		return;

	list_del(&metric->node);
	free(metric->name);
	free(metric->bin_limits);
	free(metric);
}

struct tm_metric_cfg *tm_find_metric(struct list_head *metrics, const char *name)
{
	struct tm_metric_cfg *metric;

	list_for_each_entry(metric, metrics, node) {
		if (!strcmp(metric->name, name))
			return metric;
	}

	return NULL;
}

struct tm_metric_cfg *tm_find_metric_in_group(struct list_head *groups,
					      const char *group_name,
					      const char *metric_name)
{
	struct tm_group_cfg *group;

	group = tm_find_group(groups, group_name);
	if (!group)
		return NULL;

	return tm_find_metric(&group->metrics, metric_name);
}

static void tm_parse_metric(struct json_object *root,
			    struct tm_group_cfg *group,
			    struct ipc_request_result *res)
{
	struct json_object *token;
	struct tm_metric_cfg *metric, *tmp;
	const char *name;
	int i, num_bins, count;

	if (!json_object_object_get_ex(root, "name", &token)) {
		res->ret = -EINVAL;
		res->msg = "metric missing name field";
		return;
	}

	name = json_object_get_string(token);
	if (!name) {
		res->ret = -EINVAL;
		res->msg = "metric name is not a string";
		return;
	}

	metric = tm_find_metric(&group->metrics, name);
	if (!metric) {
		count = list_count_entries(tmp, &group->metrics, node);
		if (count >= TM_MAX_METRICS_PER_GROUP) {
			res->ret = -EINVAL;
			res->msg = "too many metrics in group";
			return;
		}

		metric = tm_metric_alloc(name);
		if (!metric) {
			res->ret = -ENOMEM;
			res->msg = "failed to allocate metric";
			return;
		}
		list_add_tail(&metric->node, &group->metrics);
	}

	if (json_object_object_get_ex(root, "enabled", &token))
		metric->enabled = json_object_get_boolean(token);

	if (!json_object_object_get_ex(root, "bins", &token))
		return;

	if (!json_object_is_type(token, json_type_array)) {
		res->ret = -EINVAL;
		res->msg = "metric bins must be an array";
		return;
	}

	num_bins = json_object_array_length(token);
	if (!num_bins)
		return;
	num_bins++;

	free(metric->bin_limits);
	metric->bin_limits = calloc(num_bins - 1, sizeof(*metric->bin_limits));
	if (!metric->bin_limits) {
		res->ret = -ENOMEM;
		res->msg = "failed to allocate bin limits";
		return;
	}

	metric->num_bins = num_bins;
	for (i = 0; i < num_bins - 1; i++) {
		struct json_object *ob = json_object_array_get_idx(token, i);
		int val = json_object_get_int(ob);

		if (val <= 0) {
			res->ret = -EINVAL;
			res->msg = "bin values must be positive";

			free(metric->bin_limits);
			metric->bin_limits = NULL;
			metric->num_bins = 0;
			return;
		}

		metric->bin_limits[i] = val;
	}
}

static struct tm_group_cfg *tm_group_alloc(const char *name)
{
	struct tm_group_cfg *group;

	group = zalloc(sizeof(*group));
	if (!group)
		goto err;

	group->name = strdup(name);
	if (!group->name)
		goto err_free_group;

	INIT_LIST_HEAD(&group->metrics);
	INIT_LIST_HEAD(&group->node);
	return group;

err_free_group:
	free(group);
err:
	return NULL;
}

static void tm_group_free(struct tm_group_cfg *group)
{
	struct tm_metric_cfg *metric, *tmp;

	if (!group)
		return;

	list_for_each_entry_safe(metric, tmp, &group->metrics, node)
		tm_metric_free(metric);

	list_del(&group->node);
	free(group->name);
	free(group);
}

struct tm_group_cfg *tm_find_group(struct list_head *groups, const char *name)
{
	struct tm_group_cfg *group;

	list_for_each_entry(group, groups, node) {
		if (!strcmp(group->name, name))
			return group;
	}

	return NULL;
}

static void tm_parse_group(const char *name, struct json_object *root,
			   struct telemetry_module_cfg *cfg,
			   struct ipc_request_result *res)
{
	struct tm_group_cfg *group, *tmp;
	struct json_object *token;
	int i, len, count;

	if (!json_object_is_type(root, json_type_array)) {
		res->ret = -EINVAL;
		res->msg = "metric_group value must be an array";
		return;
	}

	group = tm_find_group(&cfg->groups, name);
	if (!group) {
		count = list_count_entries(tmp, &cfg->groups, node);
		if (count >= TM_MAX_GROUPS) {
			res->ret = -EINVAL;
			res->msg = "too many metric groups";
			return;
		}

		group = tm_group_alloc(name);
		if (!group) {
			res->ret = -ENOMEM;
			res->msg = "failed to allocate metric group";
			return;
		}
		list_add_tail(&group->node, &cfg->groups);
	}

	len = json_object_array_length(root);
	for (i = 0; i < len; i++) {
		token = json_object_array_get_idx(root, i);
		tm_parse_metric(token, group, res);
		if (res->ret)
			return;
	}
}

void tm_cfg_init(struct telemetry_module_cfg *cfg)
{
	memset(cfg, 0, sizeof(*cfg));
	INIT_LIST_HEAD(&cfg->groups);
}

void tm_cfg_free(struct telemetry_module_cfg *cfg)
{
	struct tm_group_cfg *group, *tmp;

	if (!cfg)
		return;

	list_for_each_entry_safe(group, tmp, &cfg->groups, node)
		tm_group_free(group);

	INIT_LIST_HEAD(&cfg->groups);
}

int tm_init_group(struct list_head *groups, const char *group_name,
		  const char * const *metric_names, int num_metrics,
		  const unsigned int *default_bins, int num_bins)
{
	struct tm_group_cfg *group;
	struct tm_metric_cfg *metric;
	bool new_group = false;
	int i;

	group = tm_find_group(groups, group_name);
	if (!group) {
		group = tm_group_alloc(group_name);
		if (!group)
			return -ENOMEM;
		new_group = true;
	}

	for (i = 0; i < num_metrics; i++) {
		metric = tm_metric_alloc(metric_names[i]);
		if (!metric)
			goto err_free_group;

		if (default_bins && num_bins > 0) {
			metric->num_bins = num_bins;
			metric->bin_limits = calloc(num_bins - 1,
						    sizeof(*metric->bin_limits));
			if (!metric->bin_limits) {
				tm_metric_free(metric);
				goto err_free_group;
			}
			memcpy(metric->bin_limits, default_bins,
			       (num_bins - 1) * sizeof(*metric->bin_limits));
		}
		list_add_tail(&metric->node, &group->metrics);
	}

	if (new_group)
		list_add_tail(&group->node, groups);
	return 0;

err_free_group:
	if (new_group)
		tm_group_free(group);
	return -ENOMEM;
}

char *format_telemetry_item(struct telemetry_item *item)
{
	struct traffic_inst *ti;
	struct device *dev;
	struct conntrack *ct;

	if (item->type == TEL_TYPE_TI) {
		ti = item->data;
		return format_traffic_inst(ti);
	} else if (item->type == TEL_TYPE_DEV) {
		dev = item->data;
		return format_device(dev);
	} else if (item->type == TEL_TYPE_CT) {
		ct = item->data;
		return format_conntrack(ct);
	} else {
		return NULL;
	}
}

char *tm_group_name(const struct telemetry_module *mod,
		    struct telemetry_item *item)
{
	static char __thread buf[1024];

	snprintf(buf, sizeof(buf), "%s%s",
		 item ? format_telemetry_item(item) : "", mod->name);

	return buf;
}

static int telemetry_add_tc(const struct telemetry_module *mod,
			    struct ipc_client *client,
			    struct telemetry_module_cfg *cfg,
			    struct telemetry_item *item,
			    struct telemetry_conntrack *tc)
{
	int ret;

	if (mod->tc_priv_size && !telemetry_get_tc_priv(mod, tc)) {
		telemetry_get_tc_priv(mod, tc) = zalloc(mod->tc_priv_size);
		if (!telemetry_get_tc_priv(mod, tc))
			return -ENOMEM;
	}

	ret = mod->track_ct(mod, client, cfg, item, tc);
	if (ret)
		goto err_free_tc_priv;
	return 0;

err_free_tc_priv:
	free(telemetry_get_tc_priv(mod, tc));
	telemetry_get_tc_priv(mod, tc) = NULL;
	return ret;
}

static void telemetry_remove_tc(const struct telemetry_module *mod,
				struct ipc_client *client,
				struct telemetry_module_cfg *cfg,
				struct telemetry_item *item,
				struct telemetry_conntrack *tc)
{
	mod->untrack_ct(mod, client, cfg, item, tc);

	if (telemetry_get_tc_priv(mod, tc)) {
		free(telemetry_get_tc_priv(mod, tc));
		telemetry_get_tc_priv(mod, tc) = NULL;
	}
}

static int telemetry_item_contains_conntrack(struct telemetry_item *item,
					     struct conntrack *ct)
{
	struct telemetry_conntrack *tc;

	list_for_each_entry(tc, &item->telemetry_conntracks, node) {
		if (tc->ct == ct)
			return 1;
	}

	return 0;
}

static void telemetry_item_add_conntrack(struct ipc_client *client,
					 struct telemetry_item *item,
					 struct conntrack *ct)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	struct telemetry_conntrack *tc;
	int i;

	if (telemetry_item_contains_conntrack(item, ct))
		return;

	tc = zalloc(sizeof(*tc));
	if (!tc)
		return;
	tc->ct = ct;
	get(conntrack, ct);

	INIT_LIST_HEAD(&tc->node);
	list_add_tail(&tc->node, &item->telemetry_conntracks);
	item->conntrack_count++;

	for_each_telemetry_module(mod, i) {
		cfg = telemetry_get_module_cfg(mod, client);
		if (!cfg->enabled)
			continue;

		telemetry_add_tc(mod, client, cfg, item, tc);
	}
}

static void telemetry_item_del_conntrack(struct ipc_client *client,
					 struct telemetry_item *item,
					 struct telemetry_conntrack *tc)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	int i;

	for_each_telemetry_module(mod, i) {
		if (!test_bit(mod->index, &tc->enabled_mask))
			continue;

		cfg = telemetry_get_module_cfg(mod, client);
		telemetry_remove_tc(mod, client, cfg, item, tc);
	}

	item->conntrack_count--;
	list_del(&tc->node);
	put(conntrack, tc->ct);
	free(tc);
}

static void telemetry_item_clean_expired(struct ipc_client *client,
					 struct telemetry_item *item)
{
	struct telemetry_conntrack *tc, *tmp;
	int exists;

	if (!item)
		return;

	list_for_each_entry_safe(tc, tmp, &item->telemetry_conntracks, node) {
		if (!tc || !tc->ct)
			continue;

		pthread_mutex_lock(&conntracks.lock);
		exists = hash_hashed(&tc->ct->node);
		pthread_mutex_unlock(&conntracks.lock);
		if (exists)
			continue;

		debug("clean expired ct %s\n",
		      format_conntrack_concise(tc->ct));
		telemetry_item_del_conntrack(client, item, tc);
	}
}

void client_add_telemetry_item(struct ipc_client *client, int type, void *data)
{
	struct conntrack *ct;
	struct telemetry_item *item;
	int bkt;

	pthread_mutex_lock(&client->lock);

	item = zalloc(sizeof(*item));
	if (!item) {
		pthread_mutex_unlock(&client->lock);
		return;
	}
	item->type = type;
	item->data = data;
	INIT_LIST_HEAD(&item->telemetry_conntracks);

	if (type == TEL_TYPE_TI) {
		get(traffic_inst, data);
		pthread_mutex_lock(&conntracks.lock);
		table_for_each_entry(conntracks, bkt, ct, node) {
			if (ct->ti != data)
				continue;

			telemetry_item_add_conntrack(client, item, ct);
		}
		pthread_mutex_unlock(&conntracks.lock);
	} else if (type == TEL_TYPE_DEV) {
		get(device, data);
		pthread_mutex_lock(&conntracks.lock);
		table_for_each_entry(conntracks, bkt, ct, node) {
			if (ct->dev != data)
				continue;

			telemetry_item_add_conntrack(client, item, ct);
		}
		pthread_mutex_unlock(&conntracks.lock);
	} else if (type == TEL_TYPE_CT) {
		get(conntrack, data);
		telemetry_item_add_conntrack(client, item, data);
	}

	INIT_LIST_HEAD(&item->node);
	list_add_tail(&item->node, &client->telemetry);

	pthread_mutex_unlock(&client->lock);
}

void client_delete_telemetry_item(struct ipc_client *client,
				  struct telemetry_item *item)
{
	struct telemetry_conntrack *tc, *tmp;

	pthread_mutex_lock(&client->lock);
	list_for_each_entry_safe(tc, tmp, &item->telemetry_conntracks, node)
		telemetry_item_del_conntrack(client, item, tc);

	list_del_init(&item->node);
	pthread_mutex_unlock(&client->lock);

	if (item->type == TEL_TYPE_TI)
		put(traffic_inst, item->data);
	else if (item->type == TEL_TYPE_DEV)
		put(device, item->data);
	else if (item->type == TEL_TYPE_CT)
		put(conntrack, item->data);
	free(item);
}

void client_delete_telemetry(struct ipc_client *client)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	struct telemetry_item *item, *tmp;
	int i;

	for_each_telemetry_module(mod, i) {
		cfg = telemetry_get_module_cfg(mod, client);
		if (!cfg->enabled)
			continue;

		telemetry_set_enabled(client, cfg, 0, mod);
	}

	list_for_each_entry_safe(item, tmp, &client->telemetry, node)
		client_delete_telemetry_item(client, item);

	for_each_telemetry_module(mod, i) {
		cfg = telemetry_get_module_cfg(mod, client);
		tm_cfg_free(cfg);
	}
}

void telemetry_add_conntrack(struct conntrack *ct)
{
	struct ipc_client *client;
	struct telemetry_item *t;

	pthread_rwlock_rdlock(&ipc_clients.lock);
	list_for_each_entry(client, &ipc_clients.head, node) {
		pthread_mutex_lock(&client->lock);
		list_for_each_entry(t, &client->telemetry, node) {
			if (t->type == TEL_TYPE_TI && t->data == ct->ti) {
				telemetry_item_add_conntrack(client, t, ct);
			} else if (t->type == TEL_TYPE_DEV &&
				   t->data == ct->dev) {
				telemetry_item_add_conntrack(client, t, ct);
			}
		}
		pthread_mutex_unlock(&client->lock);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);
}

static int telemetry_mod_enable(struct ipc_client *client,
				const struct telemetry_module *mod,
				struct telemetry_module_cfg *cfg)
{
	if (!cfg->state) {
		if (!mod->state_size)
			return -EINVAL;
		cfg->state = zalloc(mod->state_size);
		if (!cfg->state)
			return -ENOMEM;
	}

	memset(&cfg->last_ts, 0, sizeof(cfg->last_ts));
	clock_gettime(CLOCK_MONOTONIC, &cfg->start_ts);

	return mod->init(mod, client, cfg);
}

static void telemetry_mod_disable(struct ipc_client *client,
				  const struct telemetry_module *mod,
				  struct telemetry_module_cfg *cfg)
{
	mod->deinit(mod, client, cfg);

	if (cfg->state) {
		free(cfg->state);
		cfg->state = NULL;
	}
}

static int telemetry_set_enabled(struct ipc_client *client,
				 struct telemetry_module_cfg *cfg, u8 enable,
				 const struct telemetry_module *mod)
{
	struct telemetry_item *item;
	struct telemetry_conntrack *tc;
	int ret = 0;

	pthread_mutex_lock(&client->lock);

	if (enable) {
		ret = telemetry_mod_enable(client, mod, cfg);
		if (ret)
			goto out_unlock;
	}

	list_for_each_entry(item, &client->telemetry, node) {
		list_for_each_entry(tc, &item->telemetry_conntracks, node) {
			if (enable)
				ret = telemetry_add_tc(mod, client, cfg,
						       item, tc);
			else
				telemetry_remove_tc(mod, client, cfg,
						    item, tc);
		}
	}

	if (!enable)
		telemetry_mod_disable(client, mod, cfg);

	// this is potentially overwriting a previous error and will need to be handled
	ret = 0;

out_unlock:
	pthread_mutex_unlock(&client->lock);

	return ret;
}

int telemetry_set_subscriptions(struct ipc_client *client,
				struct json_object *telemetry_json,
				struct ipc_request_result *res)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	struct json_object *mod_json;
	struct json_object *groups_json;
	struct json_object *token;
	u8 was_enabled;
	bool groups_changed;
	int i, ret;

	json_object_object_foreach(telemetry_json, mod_name, mod_val) {
		mod = NULL;
		for_each_telemetry_module(mod, i) {
			if (!strcmp(mod->name, mod_name))
				break;
		}
		if (!mod || i >= ARRAY_SIZE(telemetry_modules)) {
			res->ret = -EINVAL;
			res->msg = "unknown telemetry module";
			return -EINVAL;
		}

		cfg = telemetry_get_module_cfg(mod, client);
		mod_json = mod_val;

		/* capture current state before modifying */
		was_enabled = cfg->enabled;
		groups_changed = false;

		if (json_object_object_get_ex(mod_json, "enabled", &token))
			cfg->enabled = json_object_get_boolean(token);

		if (json_object_object_get_ex(mod_json, "duration", &token))
			cfg->duration = json_object_get_int(token);

		if (json_object_object_get_ex(mod_json, "rate", &token))
			cfg->rate = json_object_get_int(token);

		if (json_object_object_get_ex(mod_json, "metric_groups",
					      &groups_json)) {
			if (!json_object_is_type(groups_json,
						 json_type_object)) {
				res->ret = -EINVAL;
				res->msg = "metric_groups must be an object";
				cfg->enabled = was_enabled;
				return res->ret;
			}

			json_object_object_foreach(groups_json, group_name,
						   group_json) {
				tm_parse_group(group_name, group_json,
					       cfg, res);
				if (res->ret) {
					cfg->enabled = was_enabled;
					return res->ret;
				}
			}
			groups_changed = true;
		}

		if (cfg->enabled != was_enabled) {
			ret = telemetry_set_enabled(client, cfg,
						    cfg->enabled, mod);
			if (ret) {
				res->ret = ret;
				res->msg = cfg->enabled ?
					"failed to enable telemetry module" :
					"failed to disable telemetry module";

				cfg->enabled = was_enabled;
				return ret;
			}
		} else if (was_enabled && cfg->enabled && groups_changed) {
			/*
			 * Module stayed enabled but metric_groups changed.
			 * Reinitialize the module so updated bin configs
			 * (and any other group-level settings) are applied.
			 */
			info("reinitializing %s: metric_groups changed\n",
			     mod->name);
			telemetry_set_enabled(client, cfg, false, mod);
			ret = telemetry_set_enabled(client, cfg, true, mod);
			if (ret) {
				res->ret = ret;
				res->msg = "failed to reinitialize telemetry module after config change";
				cfg->enabled = false;
				return ret;
			}
		}
	}

	return 0;
}

struct json_object *json_object_new_telemetry_ref(struct telemetry_item *item)
{
	struct json_object *entry;

	if (!item)
		return NULL;

	entry = json_object_new_object();

	if (item->type == TEL_TYPE_TI) {
		struct traffic_inst *ti = item->data;

		json_object_object_add(entry, "type",
				       json_object_new_string("ti"));
		json_object_object_add(entry, "id",
				       json_object_new_uint64(ti->id));
	} else if (item->type == TEL_TYPE_DEV) {
		struct device *dev = item->data;

		json_object_object_add(entry, "type",
				       json_object_new_string("dev"));
		json_object_object_add(entry, "id",
				       json_object_new_uint64(dev->ndi_id));
	} else if (item->type == TEL_TYPE_CT) {
		struct conntrack *ct = item->data;

		json_object_object_add(entry, "type",
				       json_object_new_string("ct"));
		json_object_object_add(entry, "id",
				       json_object_new_uint64(ct->id));
	}

	return entry;
}

static struct json_object
*json_object_new_telemetry_item(struct ipc_client *client,
				struct telemetry_item *item,
				unsigned long should_run)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	struct json_object *entry;
	int i;

	entry = json_object_new_telemetry_ref(item);

	for_each_telemetry_module(mod, i) {
		if (!test_bit(mod->index, &should_run))
			continue;

		cfg = telemetry_get_module_cfg(mod, client);
		json_object_object_add(entry, mod->name,
				       mod->get_stats(mod, client, cfg, item));
	}

	json_object_object_add(entry, "connections",
			       json_object_new_int(item->conntrack_count));

	return entry;
}

struct histogram *alloc_histogram(int num_bins)
{
	struct histogram *h;

	if (num_bins < 1 || num_bins > HISTOGRAM_MAX_BINS)
		return NULL;

	h = zalloc(sizeof(struct histogram) +
		   num_bins * sizeof(unsigned int));
	if (!h)
		return NULL;

	h->num_bins = num_bins;

	return h;
}

char *format_histogram(struct histogram *h)
{
	static char __thread buf[2][HISTOGRAM_FORMAT_BUF_SIZE];
	static int __thread swap_idx;
	char *t, *start;
	int i;

	swap_idx = (swap_idx + 1) % ARRAY_SIZE(buf);
	t = buf[swap_idx];

	start = t;
#define field(str, ...)	__field(&t, start, ", ", str, ##__VA_ARGS__)
	field("min %u", h->min);
	field("max %u", h->max);
	field("sum %" U64, h->sum);
	field("sum_sq %" U64, h->sum_sq);
	field("count %u", h->count);
	field("bins(");
	start = t;
	for (i = 0; i < h->num_bins; i++)
		field("%u", h->bin[i]);
	t += sprintf(t, ")");

	return buf[swap_idx];
}

struct json_object *json_object_new_bin_limits(const unsigned int *limits,
					       int num_limits)
{
	struct json_object *arr;
	int i;

	arr = json_object_new_array();
	if (!arr)
		return NULL;

	for (i = 0; i < num_limits; i++)
		json_object_array_add(arr, json_object_new_int(limits[i]));

	return arr;
}

struct json_object *json_object_new_histogram(struct histogram *hist)
{
	struct json_object *ob, *arr;
	int i;

	ob = json_object_new_object();
	arr = json_object_new_array();
	for (i = 0; i < hist->num_bins; i++)
		json_object_array_add(arr, json_object_new_int(hist->bin[i]));
	json_object_object_add(ob, "bins", arr);
	json_object_object_add(ob, "min", json_object_new_int(hist->min));
	json_object_object_add(ob, "max", json_object_new_int(hist->max));
	json_object_object_add(ob, "sum", json_object_new_uint64(hist->sum));
	json_object_object_add(ob, "sum_sq",
			       json_object_new_uint64(hist->sum_sq));
	json_object_object_add(ob, "count", json_object_new_int(hist->count));

	return ob;
}

struct json_object *json_object_new_named_metric(const char *name,
						 struct histogram *h)
{
	struct json_object *ob;

	ob = json_object_new_histogram(h);
	json_object_object_add(ob, "name", json_object_new_string(name));

	return ob;
}

int tm_should_run_generic(const struct telemetry_module *mod,
			  struct telemetry_module_cfg *cfg, u64 cur)
{
	u64 last;

	if (!mod->is_supported(0))
		return false;

	if (!cfg->enabled)
		return false;

	/* coverity[missing_lock] - client lock already held */
	last = ts_to_msec(&cfg->last_ts);
	if (last && (cur - last) < cfg->rate)
		return false;

	return true;
}

static int capture_timed_out(struct timespec *start, struct timespec *cur,
			     int duration)
{
	if (!duration)
		return 0;
	return is_after_sec(start, cur, duration);
}

static void adjust_timer_interval(bool overran)
{
	struct itimerspec ts = {};
	struct ipc_client *client;
	u32 new_interval = current_timer_interval;
	bool need_adjust = false;

	if (overran) {
		consecutive_overruns++;
		consecutive_normal = 0;

		/* after consecutive overruns, increase interval by 1 second
		 * (up to max)
		 */
		if (consecutive_overruns >= TEL_CONSECUTIVE_TRIGGER &&
		    current_timer_interval < TEL_TIMER_SEC_MAX) {
			new_interval = current_timer_interval + 1;
			need_adjust = true;
			consecutive_overruns = 0;
		}
	} else {
		consecutive_normal++;
		consecutive_overruns = 0;

		/* after consecutive normal runs, decrease interval by 1 second
		 * (down to min)
		 */
		if (consecutive_normal >= TEL_CONSECUTIVE_RECOVER &&
		    current_timer_interval > TEL_TIMER_SEC_MIN) {
			new_interval = current_timer_interval - 1;
			need_adjust = true;
			consecutive_normal = 0;
		}
	}

	if (!need_adjust)
		return;

	ts.it_interval.tv_sec = new_interval;
	ts.it_interval.tv_nsec = 0;
	ts.it_value.tv_sec = new_interval;
	ts.it_value.tv_nsec = 0;

	if (timerfd_settime(telemetry_timer->fd, 0, &ts, NULL) < 0) {
		err("failed to adjust telemetry timer: %s\n",
		    strerror(errno));
		return;
	}

	info("telemetry: timer interval adjusted %u -> %u seconds\n",
	     current_timer_interval, new_interval);

	/* notify clients only when rate increases (system overload) */
	if (new_interval > current_timer_interval) {
		pthread_rwlock_rdlock(&ipc_clients.lock);
		list_for_each_entry(client, &ipc_clients.head, node) {
			publish_notification(client, 5,
					     "Telemetry Rate Adjusted",
					     "qoed",
					     NULL,
					     "Timer interval increased to %u second(s) due to system load",
					     new_interval);
		}
		pthread_rwlock_unlock(&ipc_clients.lock);
	}

	current_timer_interval = new_interval;
}

static int telemetry_timer_cb(struct event_inst *timer)
{
	const struct telemetry_module *mod;
	struct telemetry_module_cfg *cfg;
	struct ipc_client *client;
	struct telemetry_item *item, *tmp;
	struct json_object *ob, *data, *telemetry_arr;
	struct timespec start_ts, end_ts, internal_ts, real_timespec;
	const char *msg;
	u64 internal_msec, elapsed_msec, threshold_msec;
	bool overran;
	int i;

	/* Record start time */
	clock_gettime(CLOCK_MONOTONIC, &start_ts);
	clock_gettime(CLOCK_MONOTONIC, &internal_ts);
	clock_gettime(CLOCK_REALTIME, &real_timespec);
	internal_msec = ts_to_msec(&internal_ts);

	/* Process all clients */
	pthread_rwlock_rdlock(&ipc_clients.lock);
	list_for_each_entry(client, &ipc_clients.head, node) {
		int should_publish = 0;
		unsigned long should_run = 0;
		int should_publish_subscriptions = 0;

		pthread_mutex_lock(&client->lock);

		for_each_telemetry_module(mod, i) {
			cfg = telemetry_get_module_cfg(mod, client);
			if (mod->should_run(mod, cfg, internal_msec))
				set_bit(mod->index, &should_run);
		}

		ob = init_event("subscription_data", &real_timespec);

		data = json_object_new_object();
		telemetry_arr = json_object_new_array();
		list_for_each_entry_safe(item, tmp, &client->telemetry, node) {
			struct json_object *entry;

			should_publish = 1;
			entry = json_object_new_telemetry_item(client, item,
							       should_run);
			json_object_array_add(telemetry_arr, entry);

			/* clean expired conntracks after retrieving final stats */
			telemetry_item_clean_expired(client, item);
		};
		json_object_object_add(data, "telemetry", telemetry_arr);
		json_object_object_add(ob, "data", data);

		/* send JSON to client */
		if (should_publish) {
			msg = json_object_to_json_string_ext(ob,
							     JSON_C_TO_STRING_PLAIN);
			ipc_tx_msg(client, msg);
		}

		/* cleanup */
		json_object_put(ob);

		for_each_telemetry_module(mod, i) {
			if (!test_bit(mod->index, &should_run))
				continue;

			cfg = telemetry_get_module_cfg(mod, client);
			tscpy(&cfg->last_ts, &internal_ts);
			if (capture_timed_out(&cfg->start_ts, &internal_ts,
					      cfg->duration)) {
				telemetry_set_enabled(client, cfg, false, mod);
				cfg->enabled = false;
				should_publish_subscriptions = 1;
			}
		}

		if (should_publish_subscriptions)
			publish_subscription_event(client);

		pthread_mutex_unlock(&client->lock);
	}
	pthread_rwlock_unlock(&ipc_clients.lock);

	/* check if we overran the threshold */
	clock_gettime(CLOCK_MONOTONIC, &end_ts);
	elapsed_msec = ts_to_msec(&end_ts) - ts_to_msec(&start_ts);
	threshold_msec = ((u64)current_timer_interval * 1000 *
			  TEL_OVERRUN_THRESHOLD) / 100;
	overran = (elapsed_msec > threshold_msec);

	if (overran && current_timer_interval == TEL_TIMER_SEC_MAX) {
		err("processing took %llu ms (threshold: %llu ms) at max interval (%u sec)\n",
		    elapsed_msec, threshold_msec, current_timer_interval);
		err("system overloaded.\n");
	}

	adjust_timer_interval(overran);

	return 0;
}

/* no-op function pointers to be filled when modules are unsupported */
static int mod_noop_is_supported(int force_recheck)
{
	return 0;
}

static struct json_object
*mod_noop_get_support(const struct telemetry_module *mod)
{
	struct json_object *ob = json_object_new_object();

	json_object_object_add(ob, "name",
			       json_object_new_string(mod->name));
	json_object_object_add(ob, "supported",
			       json_object_new_boolean(0));
	return ob;
}

static int mod_noop_init(const struct telemetry_module *mod,
			 struct ipc_client *client,
			 struct telemetry_module_cfg *cfg)
{
	return 0;
}

static void mod_noop_deinit(const struct telemetry_module *mod,
			    struct ipc_client *client,
			    struct telemetry_module_cfg *cfg)
{
}

static int mod_noop_track_ct(const struct telemetry_module *mod,
			     struct ipc_client *client,
			     struct telemetry_module_cfg *cfg,
			     struct telemetry_item *item,
			     struct telemetry_conntrack *tc)
{
	return 0;
}

static int mod_noop_untrack_ct(const struct telemetry_module *mod,
			       struct ipc_client *client,
			       struct telemetry_module_cfg *cfg,
			       struct telemetry_item *item,
			       struct telemetry_conntrack *tc)
{
	return 0;
}

static struct json_object
*mod_noop_get_stats(const struct telemetry_module *mod,
		    struct ipc_client *client,
		    struct telemetry_module_cfg *cfg,
		    struct telemetry_item *item)
{
	return NULL;
}

int telemetry_init(void)
{
	struct telemetry_module *mod;
	int i;

	for_each_telemetry_module(mod, i) {
		mod->index = i;
		if (!mod->is_supported)
			mod->is_supported = mod_noop_is_supported;
		if (!mod->get_support)
			mod->get_support = mod_noop_get_support;
		if (!mod->init)
			mod->init = mod_noop_init;
		if (!mod->deinit)
			mod->deinit = mod_noop_deinit;
		if (!mod->track_ct)
			mod->track_ct = mod_noop_track_ct;
		if (!mod->untrack_ct)
			mod->untrack_ct = mod_noop_untrack_ct;
		if (!mod->get_stats)
			mod->get_stats = mod_noop_get_stats;
		if (!mod->should_run)
			mod->should_run = tm_should_run_generic;
	}

	telemetry_timer = event_create_interval(CLOCK_MONOTONIC, 0,
						TEL_TIMER_SEC_MIN, 0,
						telemetry_timer_cb, NULL);
	if (!telemetry_timer)
		return -1;

	return 0;
}

void telemetry_exit(void)
{
	event_deregister(telemetry_timer);
	event_free(telemetry_timer);
}
