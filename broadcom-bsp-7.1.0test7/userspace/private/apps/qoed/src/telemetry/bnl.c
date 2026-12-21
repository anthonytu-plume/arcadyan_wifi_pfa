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
#include <stdio.h>
#include <string.h>
#include <json-c/json.h>
#include <qoed_local.h>
#include <compiler.h>
#include <tables.h>
#include <telemetry.h>
#include <score.h>
#if BNL_SUPPORT
#include <bcm_bnl_api.h>
#endif

#define BNL_GRANULARITY		0.0001

#define publish_error(client, item, title, fmt, ...) \
	tm_publish_error(&bnl, client, item, title, fmt, ##__VA_ARGS__)

#if BNL_SUPPORT

/* --- types --- */
struct bnl_bin_cfg {
	int			bin_id;
	int			num_bins;
	unsigned int		*bin_limits;
	int			refcount;
	struct list_head	node;
};

/* per-module state */
struct bnl_state {
	struct bnlctl_profile	profile;
	struct list_head	bin_cfgs;
};

struct bnl_conntrack_dir {
	struct histogram	*last;
	struct bnl_bin_cfg	*bin_cfg;
};

/* per-conntrack state */
struct bnl_conntrack {
	struct bnl_conntrack_dir	dir[2];
	unsigned int			stream_id;
};

struct bnl_intf_histogram {
	int			ifindex;
	struct histogram	*histogram;
	struct list_head	node;
};

/* --- variables --- */
static const char * const metric_names[] = {"round trip time"};
static const unsigned int default_bins[] = {1, 2, 4, 8, 16, 32, 64};
static int cached_bnl_status = -1;

/* --- functions --- */
static int qoed_bnl_supported(int force_recheck)
{
	if (!force_recheck && cached_bnl_status >= 0)
		return cached_bnl_status;

	cached_bnl_status = kernel_module_is_loaded("bcm_bnl");

	return cached_bnl_status;
}

static struct json_object
*qoed_bnl_get_support(const struct telemetry_module *mod)
{
	struct bnlctl_stream_start_cfg cfg;
	int max_bins = ARRAY_SIZE(cfg.bnl_cfg.rtt_orig_bin_limits) + 1;
	struct json_object *ob, *groups, *group, *metrics, *metric;

	ob = json_object_new_object();
	json_object_object_add(ob, "name", json_object_new_string(mod->name));
	json_object_object_add(ob, "supported",
			       json_object_new_boolean(qoed_bnl_supported(0)));

	groups = json_object_new_array();
	group = json_object_new_object();
	json_object_object_add(group, "name",
			       json_object_new_string("per-interface"));

	metrics = json_object_new_array();
	metric = json_object_new_object();
	json_object_object_add(metric, "name",
			       json_object_new_string(metric_names[0]));
	json_object_object_add(metric, "max_bins",
			       json_object_new_int(max_bins));
	json_object_object_add(metric, "default_bins",
			       json_object_new_bin_limits(default_bins,
							  ARRAY_SIZE(default_bins)));
	json_object_object_add(metric, "bin_granularity",
			       json_object_new_double(BNL_GRANULARITY));
	json_object_object_add(metric, "configurable",
			       json_object_new_boolean(1));
	json_object_array_add(metrics, metric);

	json_object_object_add(group, "metrics", metrics);
	json_object_array_add(groups, group);
	json_object_object_add(ob, "metric_groups", groups);

	return ob;
}

static struct bnl_bin_cfg *find_bin_cfg(struct bnl_state *bs,
					const unsigned int *bin_limits,
					int num_bins)
{
	struct bnl_bin_cfg *cfg;

	list_for_each_entry(cfg, &bs->bin_cfgs, node) {
		if (cfg->num_bins != num_bins)
			continue;
		if (tm_bin_limits_equal(cfg->bin_limits, bin_limits, num_bins))
			return cfg;
	}
	return NULL;
}

static struct bnl_bin_cfg
*find_or_alloc_bin_cfg(struct bnl_state *bs, const unsigned int *bin_limits,
		       int num_bins, struct bnlctl_profile_cfg *pcfg)
{
	struct bnl_bin_cfg *cfg;
	int used[BNL_MAX_BIN_CFGS] = {};
	int max_bin_lim, bin_id, i, ret;

	cfg = find_bin_cfg(bs, bin_limits, num_bins);
	if (cfg) {
		cfg->refcount++;
		return cfg;
	}

	list_for_each_entry(cfg, &bs->bin_cfgs, node)
		used[cfg->bin_id] = true;

	for (bin_id = 0; bin_id < BNL_MAX_BIN_CFGS; bin_id++) {
		if (!used[bin_id])
			break;
	}
	if (bin_id == BNL_MAX_BIN_CFGS) {
		err("no free BNL bin configuration slots\n");
		goto err;
	}

	cfg = zalloc(sizeof(*cfg));
	if (!cfg)
		goto err;

	cfg->num_bins = num_bins;
	cfg->bin_limits = calloc(num_bins - 1, sizeof(*cfg->bin_limits));
	if (!cfg->bin_limits)
		goto err_free_cfg;
	memcpy(cfg->bin_limits, bin_limits,
	       (num_bins - 1) * sizeof(*cfg->bin_limits));
	cfg->bin_id = bin_id;

	pcfg->bin_id = cfg->bin_id;
	pcfg->config_bin = 1;

	max_bin_lim = ARRAY_SIZE(pcfg->bin_limits);
	for (i = 0; i < (num_bins - 1) && i < max_bin_lim; i++)
		pcfg->bin_limits[i] = bin_limits[i];

	ret = bcm_bnl_profile_config_set(pcfg);
	if (ret) {
		err("bcm_bnl_profile_config_set failed: %d\n", ret);
		goto err_free_bin_limits;
	}

	cfg->refcount = 1;
	INIT_LIST_HEAD(&cfg->node);
	list_add_tail(&cfg->node, &bs->bin_cfgs);

	return cfg;

err_free_bin_limits:
	free(cfg->bin_limits);
err_free_cfg:
	free(cfg);
err:
	return NULL;
}

static void put_bin_cfg(struct bnl_bin_cfg *cfg)
{
	if (--cfg->refcount)
		return;

	list_del(&cfg->node);
	free(cfg->bin_limits);
	free(cfg);
}

static int qoed_bnl_init(const struct telemetry_module *mod,
			 struct ipc_client *client,
			 struct telemetry_module_cfg *cfg)
{
	struct bnl_state *bs = cfg->state;
	struct bnlctl_profile_cfg pcfg = {};
	struct timespec ts;
	int ret;

	if (list_empty(&cfg->groups)) {
		ret = tm_init_group(&cfg->groups, "per-interface",
				    metric_names, ARRAY_SIZE(metric_names),
				    default_bins, ARRAY_SIZE(default_bins));
		if (ret)
			return ret;
	}

	debug("opening BNL\n");

	clock_gettime(CLOCK_MONOTONIC, &ts);
	tscpy(&cfg->start_ts, &ts);

	INIT_LIST_HEAD(&bs->bin_cfgs);

	memset(&bs->profile, 0, sizeof(bs->profile));
	ret = bcm_bnl_init(&bs->profile, &pcfg);
	if (ret) {
		err("bcm_bnl_init() returned failure: %s\n",
		    score_strerror(ret));
		publish_error(client, NULL, "initialization failed", "%s",
			      score_strerror(ret));
		return ret;
	}

	return 0;
}

static void qoed_bnl_deinit(const struct telemetry_module *mod,
			    struct ipc_client *client,
			    struct telemetry_module_cfg *cfg)
{
	struct bnl_state *bs = cfg->state;
	struct bnl_bin_cfg *bin_cfg, *tmp;

	debug("closing BNL\n");

	bcm_bnl_uninit(&bs->profile);

	list_for_each_entry_safe(bin_cfg, tmp, &bs->bin_cfgs, node) {
		list_del(&bin_cfg->node);
		free(bin_cfg->bin_limits);
		free(bin_cfg);
	}

	memset(&cfg->start_ts, 0, sizeof(cfg->start_ts));
}

static int qoed_bnl_track_conntrack(const struct telemetry_module *mod,
				    struct ipc_client *client,
				    struct telemetry_module_cfg *cfg,
				    struct telemetry_item *item,
				    struct telemetry_conntrack *tc)
{
	struct bnl_state *bs = cfg->state;
	struct bnl_conntrack *bnl_tc = telemetry_get_tc_priv(mod, tc);
	struct bnlctl_stream_start_cfg scfg;
	struct bnlctl_profile_cfg pcfg = {};
	struct tm_metric_cfg *metric;
	struct conntrack *ct = tc->ct;
	unsigned int *bins;
	int num_bins, ret;

	if (test_bit(mod->index, &tc->enabled_mask))
		return 0;

	metric = tm_find_metric_in_group(&cfg->groups, "per-interface",
					 metric_names[0]);
	if (metric && !metric->enabled)
		return 0;

	if (metric && metric->bin_limits) {
		num_bins = metric->num_bins;
		bins = metric->bin_limits;
	} else {
		num_bins = ARRAY_SIZE(default_bins);
		bins = (unsigned int *)default_bins;
	}

	pcfg.profile_id = bs->profile.profile_id;

	bnl_tc->dir[0].bin_cfg = find_or_alloc_bin_cfg(bs, bins, num_bins, &pcfg);
	if (!bnl_tc->dir[0].bin_cfg) {
		publish_error(client, item, "bin configuration failed",
			      "failed to configure bins for orig direction");
		ret = -ENOMEM;
		goto err;
	}

	bnl_tc->dir[1].bin_cfg = find_or_alloc_bin_cfg(bs, bins, num_bins, &pcfg);
	if (!bnl_tc->dir[1].bin_cfg) {
		publish_error(client, item, "bin configuration failed",
			      "failed to configure bins for repl direction");
		ret = -ENOMEM;
		goto err_put_orig_bin_cfg;
	}

	memset(&scfg, 0, sizeof(scfg));
	scfg.profile_id				= bs->profile.profile_id;
	qoe_score_fill_tuple(&scfg.tuple, &ct->orig.tuple);
	scfg.bnl_cfg.use_bincfg_ids		= 1;
	scfg.bnl_cfg.rtt_orig_bincfg_id		= bnl_tc->dir[0].bin_cfg->bin_id;
	scfg.bnl_cfg.rtt_reply_bincfg_id	= bnl_tc->dir[1].bin_cfg->bin_id;

	debug("starting monitoring %s\n", format_conntrack_concise(ct));
	ret = bcm_bnl_stream_monitor_start(&bs->profile, &scfg);
	if (ret) {
		err("failed to start monitoring %s\n",
		    format_conntrack_concise(ct));
		publish_error(client, item, "stream monitor failed",
			      "%s\n\n%s",
			      format_conntrack_tuple(&ct->orig.tuple),
			      score_strerror(ret));
		goto err_put_repl_bin_cfg;
	}
	if (!scfg.stream_id) {
		err("no stream id for %s\n", format_conntrack_concise(ct));
		publish_error(client, item, "stream monitor failed",
			      "%s\n\nno stream id returned",
			      format_conntrack_tuple(&ct->orig.tuple));
		ret = -1;
		goto err_put_repl_bin_cfg;
	}
	debug("stream %d, profile %d, orig_bin_id %d, repl_bin_id %d\n",
	      scfg.stream_id, scfg.profile_id,
	      bnl_tc->dir[0].bin_cfg->bin_id, bnl_tc->dir[1].bin_cfg->bin_id);

	bnl_tc->stream_id = scfg.stream_id;
	set_bit(mod->index, &tc->enabled_mask);

	return 0;

err_put_repl_bin_cfg:
	put_bin_cfg(bnl_tc->dir[1].bin_cfg);
	bnl_tc->dir[1].bin_cfg = NULL;
err_put_orig_bin_cfg:
	put_bin_cfg(bnl_tc->dir[0].bin_cfg);
	bnl_tc->dir[0].bin_cfg = NULL;
err:
	return ret;
}

static int qoed_bnl_untrack_conntrack(const struct telemetry_module *mod,
				      struct ipc_client *client,
				      struct telemetry_module_cfg *cfg,
				      struct telemetry_item *item,
				      struct telemetry_conntrack *tc)
{
	struct bnl_state *bs = cfg->state;
	struct bnlctl_stream_stop_cfg scfg;
	struct bnl_conntrack *bnl_tc = telemetry_get_tc_priv(mod, tc);
	int ret, dir;

	if (!test_bit(mod->index, &tc->enabled_mask))
		return 0;
	clear_bit(mod->index, &tc->enabled_mask);

	scfg.stream_id = bnl_tc->stream_id;
	scfg.profile_id = bs->profile.profile_id;

	for (dir = 0; dir < 2; dir++) {
		if (bnl_tc->dir[dir].last) {
			free(bnl_tc->dir[dir].last);
			bnl_tc->dir[dir].last = NULL;
		}
		if (bnl_tc->dir[dir].bin_cfg) {
			put_bin_cfg(bnl_tc->dir[dir].bin_cfg);
			bnl_tc->dir[dir].bin_cfg = NULL;
		}
	}

	debug("bnl stop monitoring %s - stream %d, profile %d\n",
	      format_conntrack_concise(tc->ct), scfg.stream_id, scfg.profile_id);
	ret = bcm_bnl_stream_monitor_stop(&bs->profile, &scfg);

	return ret;
}

static void bnl_fill_stats(struct bnl_stream_rtt_stats *stats,
			   struct histogram *h, struct histogram **last)
{
	int i;

	if (!*last)
		*last = alloc_histogram(h->num_bins);
	if (!*last)
		return;

	for (i = 0; i < h->num_bins; i++) {
		h->bin[i] += stats->bin_data[i] - (*last)->bin[i];
		(*last)->bin[i] = stats->bin_data[i];
	}

	if (!h->count)
		h->min = stats->min;
	else
		h->min = MIN(h->min, stats->min);
	h->max = MAX(h->max, stats->max);
	h->sum += stats->sum;
	h->sum_sq += stats->square_sum;
	h->count += stats->count;
}

static struct bnl_intf_histogram
*find_or_alloc_intf_histogram(struct list_head *head, int ifindex, int num_bins)
{
	struct bnl_intf_histogram *h;

	if (ifindex <= 0)
		return NULL;

	list_for_each_entry(h, head, node) {
		if (h->ifindex == ifindex)
			return h;
	}

	h = zalloc(sizeof(*h));
	if (!h)
		goto err;

	h->ifindex = ifindex;
	h->histogram = alloc_histogram(num_bins);
	if (!h->histogram)
		goto err_free_intf_histogram;

	INIT_LIST_HEAD(&h->node);
	list_add_tail(&h->node, head);

	return h;

err_free_intf_histogram:
	free(h);
err:
	return NULL;
}

static struct json_object
*qoed_bnl_get_stats(const struct telemetry_module *mod,
		    struct ipc_client *client,
		    struct telemetry_module_cfg *cfg,
		    struct telemetry_item *item)
{
	struct bnl_state *state = cfg->state;
	struct bnl_conntrack *bnl_tc;
	struct bnlctl_stream_stats stats;
	struct telemetry_conntrack *tc;
	struct bnl_intf_histogram *ih, *tmp;
	struct json_object *ob, *per_intf_arr, *intf_ob, *metrics_arr;
	LIST_HEAD(histograms);
	int ifindex[2];
	int ret;

	trace("item %s\n", format_telemetry_item(item));

	list_for_each_entry(tc, &item->telemetry_conntracks, node) {
		if (!test_bit(mod->index, &tc->enabled_mask))
			continue;

		bnl_tc = telemetry_get_tc_priv(mod, tc);
		if (!bnl_tc || !bnl_tc->dir[0].bin_cfg || !bnl_tc->dir[1].bin_cfg)
			continue;

		ifindex[0] = tc->ct->repl.ifindex;
		ifindex[1] = tc->ct->orig.ifindex;

		stats.profile_id = state->profile.profile_id;
		stats.stream_id = bnl_tc->stream_id;

		ret = bcm_bnl_stream_stats_get(&state->profile, &stats);
		if (ret) {
			warn("unable to retrieve stats for %s: %s",
			     format_conntrack_concise(tc->ct),
			     score_strerror(ret));
			publish_error(client, item, "stream stats failed",
				      "%s\n\n%s",
				      format_conntrack_tuple(&tc->ct->orig.tuple),
				      score_strerror(ret));
			continue;
		}

		ih = find_or_alloc_intf_histogram(&histograms, ifindex[0],
						  bnl_tc->dir[0].bin_cfg->num_bins);
		if (ih)
			bnl_fill_stats(&stats.rtt_orig, ih->histogram,
				       &bnl_tc->dir[0].last);
		tmp = ih;

		ih = find_or_alloc_intf_histogram(&histograms, ifindex[1],
						  bnl_tc->dir[1].bin_cfg->num_bins);
		if (ih)
			bnl_fill_stats(&stats.rtt_reply, ih->histogram,
				       &bnl_tc->dir[1].last);

		debug("%s orig[ifindex=%d, %s] repl[ifindex=%d, %s]\n",
		      format_conntrack_concise(tc->ct),
		      ifindex[0], tmp ? format_histogram(tmp->histogram) : "null",
		      ifindex[1], ih ? format_histogram(ih->histogram) : "null");
	}

	ob = json_object_new_object();
	per_intf_arr = json_object_new_array();

	list_for_each_entry_safe(ih, tmp, &histograms, node) {
		intf_ob = json_object_new_object();
		json_object_object_add(intf_ob, "interface",
				       json_object_new_int(ih->ifindex));
		json_object_object_add(intf_ob, "direction",
				       json_object_new_string("egress"));

		metrics_arr = json_object_new_array();
		json_object_array_add(metrics_arr,
				      json_object_new_named_metric(metric_names[0],
								   ih->histogram));
		json_object_object_add(intf_ob, "metrics", metrics_arr);
		json_object_array_add(per_intf_arr, intf_ob);

		list_del(&ih->node);
		free(ih->histogram);
		free(ih);
	}

	json_object_object_add(ob, "per-interface", per_intf_arr);

	return ob;
}
#endif /* BNL_SUPPORT */

struct telemetry_module bnl = {
	.name		= "bnl",
#if BNL_SUPPORT
	.state_size	= sizeof(struct bnl_state),
	.tc_priv_size	= sizeof(struct bnl_conntrack),
	.is_supported	= qoed_bnl_supported,
	.get_support	= qoed_bnl_get_support,
	.init		= qoed_bnl_init,
	.deinit		= qoed_bnl_deinit,
	.track_ct	= qoed_bnl_track_conntrack,
	.untrack_ct	= qoed_bnl_untrack_conntrack,
	.get_stats	= qoed_bnl_get_stats,
#endif /* BNL_SUPPORT */
};
