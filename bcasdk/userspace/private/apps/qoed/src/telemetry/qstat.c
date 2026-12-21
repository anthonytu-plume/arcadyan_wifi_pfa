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
#include <tables.h>
#include <telemetry.h>
#include <score.h>

#define QSTAT_GRANULARITY	0.001

#define publish_error(client, item, title, fmt, ...) \
	tm_publish_error(&qstat, client, item, title, fmt, ##__VA_ARGS__)

#if QSTAT_SUPPORT

/* --- types --- */
enum qstat_metric {
	QSTAT_LATENCY,
	QSTAT_INTER_ARRIVAL,
	QSTAT_INTER_DEPARTURE,
	QSTAT_METRIC_MAX,
};

struct qstat_metric_cfg {
	struct score_qstat_cfg_report	report;
	int				num_bins;
	unsigned int			*bin_limits;
	bool				enabled;
};

struct qstat_intf_histogram {
	int			ifindex;
	struct histogram	*histogram[QSTAT_METRIC_MAX];
	struct list_head	node;
};

/* The score API has:
 * - latency_cfg_id[dir]: for latency metric
 * - jitter_cfg_id[dir]: shared between inter-arrival and inter-departure
 *
 * If IAT and IDT have the same bin config, we can use a single profile.
 * If they differ, we need separate profiles for each jitter metric.
 * Latency always shares a profile (uses different cfg_id field).
 */
struct qstat_state {
	score_profile_handle_t		profile;
	score_profile_handle_t		profile_idt;
	bool				separate_jitter_profiles;
	struct qstat_metric_cfg		metric[QSTAT_METRIC_MAX];
};

/* per-conntrack state */
struct qstat_conntrack {
	u16			stream_id;
};

/* --- variables --- */
static const unsigned int default_bins[] = {
	1, 2, 3, 5, 10, 15, 30, 45, 60, 75, 100, 200, 300, 400, 500
};

static const char * const qstat_metric_names[] = {
	[QSTAT_LATENCY]		= "latency",
	[QSTAT_INTER_ARRIVAL]	= "inter-arrival-time",
	[QSTAT_INTER_DEPARTURE]	= "inter-departure-time",
};

/* --- functions --- */
static struct json_object
*qoe_qstat_get_support(const struct telemetry_module *mod)
{
	struct json_object *ob, *groups, *group, *metrics, *metric;
	struct qstat_metric_cfg *mc = NULL;
	int max_bins = ARRAY_SIZE(mc->report.bin_cfg.limits) + 1;
	int i;

	ob = json_object_new_object();
	json_object_object_add(ob, "name", json_object_new_string(mod->name));
	json_object_object_add(ob, "supported",
			       json_object_new_boolean(qoe_score_is_supported(0)));

	groups = json_object_new_array();
	group = json_object_new_object();
	json_object_object_add(group, "name",
			       json_object_new_string("per-interface"));

	metrics = json_object_new_array();
	for (i = 0; i < QSTAT_METRIC_MAX; i++) {
		metric = json_object_new_object();
		json_object_object_add(metric, "name",
				       json_object_new_string(qstat_metric_names[i]));
		json_object_object_add(metric, "max_bins",
				       json_object_new_int(max_bins));
		json_object_object_add(metric, "default_bins",
				       json_object_new_bin_limits(default_bins,
								  ARRAY_SIZE(default_bins)));
		json_object_object_add(metric, "bin_granularity",
				       json_object_new_double(QSTAT_GRANULARITY));
		json_object_object_add(metric, "configurable",
				       json_object_new_boolean(1));
		json_object_object_add(metric, "inclusive_bin_boundaries",
				       json_object_new_boolean(1));
		json_object_array_add(metrics, metric);
	}

	json_object_object_add(group, "metrics", metrics);
	json_object_array_add(groups, group);
	json_object_object_add(ob, "metric_groups", groups);

	return ob;
}

static bool qstat_bins_equal(struct qstat_metric_cfg *a, struct qstat_metric_cfg *b)
{
	if (a->num_bins != b->num_bins)
		return false;
	return tm_bin_limits_equal(a->bin_limits, b->bin_limits, a->num_bins);
}

static int qoe_qstat_init(const struct telemetry_module *mod,
			  struct ipc_client *client,
			  struct telemetry_module_cfg *cfg)
{
	struct qstat_state *qs = cfg->state;
	struct qstat_metric_cfg *mc;
	struct tm_metric_cfg *tm_metric;
	struct score_qstat_info info;
	const unsigned int *bins;
	int max_bin_lim, bin_count;
	int ret, i, m;
	bool any_enabled = false;

	/* populate defaults if no groups configured */
	if (list_empty(&cfg->groups)) {
		ret = tm_init_group(&cfg->groups, "per-interface",
				    qstat_metric_names, QSTAT_METRIC_MAX,
				    default_bins, ARRAY_SIZE(default_bins));
		if (ret)
			return ret;
	}

	ret = qoe_score_init();
	if (ret) {
		publish_error(client, NULL, "initialization failed", "%s",
			      score_strerror(ret));
		return ret;
	}

	max_bin_lim = ARRAY_SIZE(qs->metric[0].report.bin_cfg.limits);

	for (m = 0; m < QSTAT_METRIC_MAX; m++) {
		mc = &qs->metric[m];

		tm_metric = tm_find_metric_in_group(&cfg->groups, "per-interface",
						    qstat_metric_names[m]);

		mc->enabled = !tm_metric || tm_metric->enabled;
		if (!mc->enabled)
			continue;

		any_enabled = true;

		if (tm_metric && tm_metric->bin_limits) {
			bin_count = tm_metric->num_bins;
			bins = tm_metric->bin_limits;
		} else {
			bin_count = ARRAY_SIZE(default_bins) + 1;
			bins = default_bins;
		}

		mc->num_bins = bin_count;
		mc->bin_limits = calloc(bin_count - 1, sizeof(*mc->bin_limits));
		if (!mc->bin_limits) {
			ret = -ENOMEM;
			goto err_cleanup;
		}
		memcpy(mc->bin_limits, bins,
		       (bin_count - 1) * sizeof(*mc->bin_limits));

		for (i = 0; i < (bin_count - 1) && i < max_bin_lim; i++)
			mc->report.bin_cfg.limits[i] = mc->bin_limits[i];

		info("qstat bin config for %s: %d bins, limits [",
		     qstat_metric_names[m], bin_count);
		for (i = 0; i < (bin_count - 1); i++)
			info_cont("%u%s", mc->bin_limits[i],
				  i < (bin_count - 2) ? ", " : "");
		info_cont("]\n");

		ret = score_qstat_config_report(&mc->report);
		if (ret) {
			err("error configuring report for %s: %d\n",
			    qstat_metric_names[m], ret);
			publish_error(client, NULL, "report configuration error",
				      "%s: %s", qstat_metric_names[m],
				      score_strerror(ret));
			goto err_cleanup;
		}
		info("qstat report configured for %s: cfg_id=%u\n",
		     qstat_metric_names[m], mc->report.qstat_cfg_id);
	}

	if (!any_enabled)
		return 0;

	qs->separate_jitter_profiles =
		qs->metric[QSTAT_INTER_ARRIVAL].enabled &&
		qs->metric[QSTAT_INTER_DEPARTURE].enabled &&
		!qstat_bins_equal(&qs->metric[QSTAT_INTER_ARRIVAL],
				  &qs->metric[QSTAT_INTER_DEPARTURE]);

	/* Create main profile with enabled metrics */
	memset(&info, 0, sizeof(info));
	info.cfg.info.dcp_type = DCP_TYPE_QSTAT;
	info.cfg.info.tuple_type = SCORE_FIVE_TUPLE;
	info.cfg.info.ring_type = 0;
	info.cfg.queue_info.num_entries = 32;

	if (qs->metric[QSTAT_LATENCY].enabled)
		info.cfg.collect.latency_cfg_id[0] =
			qs->metric[QSTAT_LATENCY].report.qstat_cfg_id;

	if (qs->metric[QSTAT_INTER_ARRIVAL].enabled) {
		info.cfg.collect.jitter_cfg_id[0] =
			qs->metric[QSTAT_INTER_ARRIVAL].report.qstat_cfg_id;
	} else if (qs->metric[QSTAT_INTER_DEPARTURE].enabled &&
		   !qs->separate_jitter_profiles) {
		/* Only IDT enabled, use it in main profile */
		info.cfg.collect.jitter_cfg_id[0] =
			qs->metric[QSTAT_INTER_DEPARTURE].report.qstat_cfg_id;
	}

	ret = score_qstat_profile_add(qoe_score_get_session(), &info,
				      &qs->profile);
	if (ret) {
		err("error adding main qstat profile: %d\n", ret);
		publish_error(client, NULL, "main profile add failed",
			      "%s", score_strerror(ret));
		goto err_cleanup;
	}

	if (qs->separate_jitter_profiles) {
		memset(&info, 0, sizeof(info));
		info.cfg.info.dcp_type = DCP_TYPE_QSTAT;
		info.cfg.info.tuple_type = SCORE_FIVE_TUPLE;
		info.cfg.info.ring_type = 0;
		info.cfg.queue_info.num_entries = 32;

		info.cfg.collect.jitter_cfg_id[0] =
			qs->metric[QSTAT_INTER_DEPARTURE].report.qstat_cfg_id;

		ret = score_qstat_profile_add(qoe_score_get_session(), &info,
					      &qs->profile_idt);
		if (ret) {
			err("error adding IDT qstat profile: %d\n", ret);
			publish_error(client, NULL, "profile add failed",
				      "IDT profile: %s", score_strerror(ret));
			goto err_cleanup;
		}
	}

	return 0;

err_cleanup:
	if (qs->profile_idt) {
		score_profile_delete(qs->profile_idt);
		qs->profile_idt = NULL;
	}
	if (qs->profile) {
		score_profile_delete(qs->profile);
		qs->profile = NULL;
	}
	for (i = 0; i < QSTAT_METRIC_MAX; i++) {
		if (qs->metric[i].report.qstat_cfg_id)
			score_qstat_delete_report(qs->metric[i].report.qstat_cfg_id);
		free(qs->metric[i].bin_limits);
		qs->metric[i].bin_limits = NULL;
	}
	qoe_score_deinit();
	return ret;
}

static void qoe_qstat_deinit(const struct telemetry_module *mod,
			     struct ipc_client *client,
			     struct telemetry_module_cfg *cfg)
{
	struct qstat_state *qs = cfg->state;
	int ret, m;

	if (!qs)
		return;

	notice("qstat remove for ipc client %d\n", client->fd);

	if (qs->profile_idt) {
		ret = score_profile_delete(qs->profile_idt);
		if (ret)
			err("score_profile_delete for IDT failed: %d\n", ret);
		qs->profile_idt = NULL;
	}

	if (qs->profile) {
		ret = score_profile_delete(qs->profile);
		if (ret)
			err("score_profile_delete failed: %d\n", ret);
		qs->profile = NULL;
	}

	for (m = 0; m < QSTAT_METRIC_MAX; m++) {
		if (qs->metric[m].report.qstat_cfg_id) {
			ret = score_qstat_delete_report(qs->metric[m].report.qstat_cfg_id);
			if (ret)
				err("score_qstat_delete_report for %s failed: %d\n",
				    qstat_metric_names[m], ret);
		}

		free(qs->metric[m].bin_limits);
		qs->metric[m].bin_limits = NULL;
	}

	qoe_score_deinit();
}

static int qoe_qstat_track_conntrack(const struct telemetry_module *mod,
				     struct ipc_client *client,
				     struct telemetry_module_cfg *cfg,
				     struct telemetry_item *item,
				     struct telemetry_conntrack *tc)
{
	struct qstat_state *qs = cfg->state;
	struct qstat_conntrack *qstat_tc = telemetry_get_tc_priv(mod, tc);
	struct score_mon_start_data scfg = {};
	struct conntrack *ct = tc->ct;
	int ret;

	if (test_bit(mod->index, &tc->enabled_mask))
		return 0;
	if (!qs->profile)
		return 0;

	qoe_score_fill_tuple(&scfg.stream_tuple, &ct->orig.tuple);

	info("start monitoring %s\n", format_conntrack_concise(ct));

	ret = score_monitor_start(&scfg, qs->profile);
	if (ret) {
		err("failed to start monitoring %s on main profile\n",
		    format_conntrack_concise(ct));
		publish_error(client, item, "stream monitor failed",
			      "%s\n\nmain profile: %s",
			      format_conntrack_tuple(&ct->orig.tuple),
			      score_strerror(ret));
		return ret;
	}

	if (qs->separate_jitter_profiles) {
		ret = score_monitor_start(&scfg, qs->profile_idt);
		if (ret) {
			err("failed to start monitoring %s on IDT profile\n",
			    format_conntrack_concise(ct));
			publish_error(client, item, "stream monitor failed",
				      "%s\n\nIDT profile: %s",
				      format_conntrack_tuple(&ct->orig.tuple),
				      score_strerror(ret));
			return ret;
		}
	}

	if (scfg.score_stream_id >= SCORE_NUM_OF_STREAM_IDS) {
		err("qstat returned invalid stream id\n");
		publish_error(client, item, "stream monitor failed",
			      "%s\n\nno stream id returned",
			      format_conntrack_tuple(&ct->orig.tuple));
		return -EINVAL;
	}

	qstat_tc->stream_id = scfg.score_stream_id;
	set_bit(mod->index, &tc->enabled_mask);

	return 0;
}

static int qoe_qstat_untrack_conntrack(const struct telemetry_module *mod,
				       struct ipc_client *client,
				       struct telemetry_module_cfg *cfg,
				       struct telemetry_item *item,
				       struct telemetry_conntrack *tc)
{
	struct qstat_state *qs = cfg->state;
	struct qstat_conntrack *qstat_tc = telemetry_get_tc_priv(mod, tc);
	struct score_mon_stop_data scfg = {};
	int ret;

	if (!test_bit(mod->index, &tc->enabled_mask))
		return 0;
	clear_bit(mod->index, &tc->enabled_mask);

	scfg.score_stream_id = qstat_tc->stream_id;

	info("qstat stop monitoring %s\n", format_conntrack_concise(tc->ct));
	ret = score_monitor_stop(&scfg, qs->profile);
	if (ret)
		err("score_monitor_stop on main profile failed: %d\n", ret);
	if (qs->separate_jitter_profiles) {
		ret = score_monitor_stop(&scfg, qs->profile_idt);
		if (ret)
			err("score_monitor_stop on IDT profile failed: %d\n", ret);
	}

	return 0;
}

static struct qstat_intf_histogram
*find_or_alloc_intf_histogram(struct list_head *head, int ifindex,
			      struct qstat_state *qs)
{
	struct qstat_intf_histogram *h;
	int m;

	if (ifindex <= 0)
		return NULL;

	list_for_each_entry(h, head, node) {
		if (h->ifindex == ifindex)
			return h;
	}

	h = zalloc(sizeof(*h));
	if (!h)
		return NULL;

	h->ifindex = ifindex;
	for (m = 0; m < QSTAT_METRIC_MAX; m++) {
		if (!qs->metric[m].enabled)
			continue;
		h->histogram[m] = alloc_histogram(qs->metric[m].num_bins);
		if (!h->histogram[m])
			goto err_free;
	}

	INIT_LIST_HEAD(&h->node);
	list_add_tail(&h->node, head);

	return h;

err_free:
	for (m = 0; m < QSTAT_METRIC_MAX; m++)
		free(h->histogram[m]);
	free(h);
	return NULL;
}

static void qstat_report_if_invalid(const struct telemetry_module *mod,
				    struct ipc_client *client,
				    struct telemetry_item *item,
				    struct telemetry_conntrack *tc,
				    int dir)
{
	struct interface *intf;
	struct ipc_extra *extra;
	int ifindex;

	/* check if interface has already been notified */
	ifindex = dir ? tc->ct->repl.ifindex : tc->ct->orig.ifindex;
	list_for_each_entry(extra, &client->extras, node) {
		if (extra->type != IPC_EXTRA_INTF_IGNORE)
			continue;
		if (extra->data == (void *)(uintptr_t)ifindex)
			return;
	}

	/* suppress future errors about this interface */
	extra = zalloc(sizeof(*extra));
	if (!extra)
		return;
	extra->type = IPC_EXTRA_INTF_IGNORE;
	extra->data = (void *)(uintptr_t)ifindex;
	INIT_LIST_HEAD(&extra->node);
	list_add_tail(&extra->node, &client->extras);

	intf = find_interface_by_ifindex(ifindex);
	if (intf) {
		debug("no results for %s\n", intf->name);
		publish_error(client, item, "no results for interface",
			      "%s may not support %s\n",
			      intf->name, mod->name);
	} else {
		debug("no results for dir %d\n", dir);
		publish_error(client, item, "no results for interface",
			      "%s\n\nunable to get results from interface\n",
			      format_conntrack_tuple_dir(&tc->ct->orig.tuple,
							 dir));
	}
	put(interface, intf);
}

static void
qstat_fill_metric_stats(struct score_qstat_result *stats, int dir,
			int metric, struct histogram *h)
{
	qstat_streamkey_result_t *res = &stats->dir_results[dir];
	struct qstat_telemetry_data *telemetry_data;
	int type, i;
	u32 *bins;

	type = stats->dir_type[dir];
	if (type == IF_INVALID)
		return;

	if (type != IF_WLAN_DHD && type != IF_WLAN_NIC && type != IF_WIRED)
		return;

	switch (metric) {
	case QSTAT_LATENCY:
		if (type == IF_WLAN_DHD || type == IF_WLAN_NIC) {
			bins = res->wlan_stats.pkt_latency_hist.val;
			telemetry_data = &res->wlan_stats.pkt_latency;
		} else {
			bins = res->wired_stats.latency_hist.val;
			telemetry_data = &res->wired_stats.latency;
		}
		break;
	case QSTAT_INTER_DEPARTURE:
		bins = res->pkt_egress_jitter_hist.val;
		telemetry_data = &res->pkt_egress_jitter;
		break;
	case QSTAT_INTER_ARRIVAL:
		bins = res->pkt_ingress_jitter_hist.val;
		telemetry_data = &res->pkt_ingress_jitter;
		break;
	default:
		return;
	}

	info_cont("metric %d [", metric);
	info_cont("min %d max %d sum %lld sum_sq %lld count %d bins %d (",
		  telemetry_data->min_value,
		  telemetry_data->max_value,
		  telemetry_data->acc_value,
		  telemetry_data->acc_sq_value,
		  telemetry_data->reports_num,
		  h->num_bins);
	for (i = 0; i < h->num_bins; i++) {
		h->bin[i] += bins[i];
		info_cont("%d ", bins[i]);
	}
	info_cont(")] ");

	if (!h->count)
		h->min = telemetry_data->min_value;
	else
		h->min = MIN(h->min, telemetry_data->min_value);
	h->max = MAX(h->max, telemetry_data->max_value);
	h->sum += telemetry_data->acc_value;
	h->sum_sq += telemetry_data->acc_sq_value;
	h->count += telemetry_data->reports_num;
}

static struct json_object
*qoe_qstat_get_stats(const struct telemetry_module *mod,
		     struct ipc_client *client,
		     struct telemetry_module_cfg *cfg,
		     struct telemetry_item *item)
{
	struct qstat_state *qs = cfg->state;
	struct qstat_conntrack *qstat_tc;
	struct score_qstat_result stats = {};
	struct telemetry_conntrack *tc;
	struct qstat_intf_histogram *ih, *tmp, *ihs[2];
	struct json_object *ob, *per_intf_arr, *intf_ob, *metrics_arr;
	LIST_HEAD(histograms);
	int ret, m, dir;

	trace("item %s", format_telemetry_item(item));

	if (!qs->profile)
		goto out_empty;

	list_for_each_entry(tc, &item->telemetry_conntracks, node) {
		if (!test_bit(mod->index, &tc->enabled_mask))
			continue;

		qstat_tc = telemetry_get_tc_priv(mod, tc);
		if (!qstat_tc)
			continue;

		stats.score_stream_id = qstat_tc->stream_id;
		stats.reset_on_read = 1;

		ret = score_qstat_get_result(&stats, qs->profile);
		if (ret) {
			warn("%s: unable to retrieve stats for %s: %d\n",
			     mod->name, format_conntrack_concise(tc->ct), ret);
			continue;
		}

		info("%s ", format_conntrack_concise(tc->ct));

		/* ifindex is ingress interface, so swap to represent egress */
		ihs[0] = find_or_alloc_intf_histogram(&histograms,
						      tc->ct->repl.ifindex,
						      qs);
		ihs[1] = find_or_alloc_intf_histogram(&histograms,
						      tc->ct->orig.ifindex,
						      qs);

		/* accumulate enabled metrics for each direction */
		for (dir = 0; dir < 2; dir++) {
			ih = ihs[dir];
			if (!ih)
				continue;

			if (stats.dir_type[dir] == IF_INVALID) {
				qstat_report_if_invalid(mod, client, item,
							tc, dir);
				continue;
			}

			if (qs->metric[QSTAT_LATENCY].enabled)
				qstat_fill_metric_stats(&stats, dir,
							QSTAT_LATENCY,
							ih->histogram[QSTAT_LATENCY]);

			if (qs->metric[QSTAT_INTER_ARRIVAL].enabled)
				qstat_fill_metric_stats(&stats, dir, QSTAT_INTER_ARRIVAL,
							ih->histogram[QSTAT_INTER_ARRIVAL]);

			/* IDT comes from main profile if not using separate profiles */
			if (qs->metric[QSTAT_INTER_DEPARTURE].enabled &&
			    !qs->separate_jitter_profiles)
				qstat_fill_metric_stats(&stats, dir,
							QSTAT_INTER_DEPARTURE,
							ih->histogram[QSTAT_INTER_DEPARTURE]);
		}

		/* Get IDT from separate profile if needed */
		if (qs->separate_jitter_profiles &&
		    qs->metric[QSTAT_INTER_DEPARTURE].enabled) {
			stats.score_stream_id = qstat_tc->stream_id;
			stats.reset_on_read = 1;

			ret = score_qstat_get_result(&stats, qs->profile_idt);
			if (ret) {
				warn("%s: unable to retrieve IDT stats for %s: %d\n",
				     mod->name,
				     format_conntrack_concise(tc->ct), ret);
				continue;
			}
			for (dir = 0; dir < 2; dir++) {
				ih = ihs[dir];
				if (!ih)
					continue;

				if (stats.dir_type[dir] == IF_INVALID) {
					qstat_report_if_invalid(mod, client,
								item, tc, dir);
					continue;
				}

				qstat_fill_metric_stats(&stats, dir,
							QSTAT_INTER_DEPARTURE,
							ih->histogram[QSTAT_INTER_DEPARTURE]);
			}
		}

		info_cont("\n");
	}

out_empty:
	ob = json_object_new_object();
	per_intf_arr = json_object_new_array();

	list_for_each_entry_safe(ih, tmp, &histograms, node) {
		intf_ob = json_object_new_object();
		json_object_object_add(intf_ob, "interface",
				       json_object_new_int(ih->ifindex));
		json_object_object_add(intf_ob, "direction",
				       json_object_new_string("egress"));

		metrics_arr = json_object_new_array();
		for (m = 0; m < QSTAT_METRIC_MAX; m++) {
			if (!qs->metric[m].enabled)
				continue;
			json_object_array_add(metrics_arr,
					      json_object_new_named_metric(qstat_metric_names[m],
									   ih->histogram[m]));
			info("%s ifindex=%d %s[%s]\n", format_telemetry_item(item),
			     ih->ifindex, qstat_metric_names[m],
			     format_histogram(ih->histogram[m]));
		}
		json_object_object_add(intf_ob, "metrics", metrics_arr);
		json_object_array_add(per_intf_arr, intf_ob);

		list_del(&ih->node);
		for (m = 0; m < QSTAT_METRIC_MAX; m++)
			free(ih->histogram[m]);
		free(ih);
	}

	json_object_object_add(ob, "per-interface", per_intf_arr);

	return ob;
}
#endif /* QSTAT_SUPPORT */

struct telemetry_module qstat = {
	.name		= "qstat",
#if QSTAT_SUPPORT
	.state_size	= sizeof(struct qstat_state),
	.tc_priv_size	= sizeof(struct qstat_conntrack),
	.is_supported	= qoe_score_is_supported,
	.get_support	= qoe_qstat_get_support,
	.init		= qoe_qstat_init,
	.deinit		= qoe_qstat_deinit,
	.track_ct	= qoe_qstat_track_conntrack,
	.untrack_ct	= qoe_qstat_untrack_conntrack,
	.get_stats	= qoe_qstat_get_stats,
#endif /* QSTAT_SUPPORT */
};
