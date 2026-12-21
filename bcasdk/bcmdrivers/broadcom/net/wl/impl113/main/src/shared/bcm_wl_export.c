/*
 * This file defines APIs to integrate SDK's module with WLAN kernel modules (wl.ko and dhd.ko)
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id:$
 *
 */
#if defined(BCM_ROUTER) && defined(BCM_WIFI_MAC_TLM)
#include <typedefs.h>
#include <osl.h>
#include <wlioctl.h>

#ifdef BCMDONGLEHOST
#include <dhd_dbg.h>
#include <dhd_linux.h>
#else
#include <wl_dbg.h>
#endif

#include <bcm_score_defs.h>
#include <bcm_wl_export.h>
#include <bcmstdlib_s.h>
#include <linux/string.h>

#ifdef BCMDONGLEHOST
#define MOD_ERROR(arg, ...) DHD_ERROR(("%s[%d]: " arg "\n", __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define MOD_INFO(arg, ...)  DHD_INFO(("%s[%d]: " arg "\n", __FUNCTION__, __LINE__, ##__VA_ARGS__))
#else
#define MOD_ERROR(arg, ...) WL_ERROR(("%s[%d]: " arg "\n", __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define MOD_INFO(arg, ...)  WL_INFORM(("%s[%d]: " arg "\n", __FUNCTION__, __LINE__, ##__VA_ARGS__))
#endif

int wl_wmt_cfg(void *context)
{
	int ret = BCME_ERROR;
	wmt_param_bin_cfg_t *bin_cfg = (wmt_param_bin_cfg_t *)context;
	struct net_device *dev = bin_cfg->tx_dev;
	const char cmd_cfg[] = "telemetry_cfg";
	size_t cmd_len = sizeof(cmd_cfg);
	size_t iovar_len = sizeof(cmd_cfg) + sizeof(wl_telemetry_hist_cfg_t);
	void *buf = NULL;
	wl_ioctl_t ioc;
	wl_telemetry_hist_cfg_t *cfg_req;

	MOD_INFO("%s: telemetry config op: %d", dev->name, bin_cfg->op);
	buf = kzalloc(iovar_len, KMALLOC_FLAG);
	if (!buf) {
		MOD_ERROR("%s: mem alloc failed", dev->name);
		return BCME_NOMEM;
	}

	(void)memcpy_s(buf, cmd_len, cmd_cfg, cmd_len);
	cfg_req = (wl_telemetry_hist_cfg_t *)(buf + cmd_len);
	cfg_req->group = WL_TELEMETRY_CFG_ALL;
	cfg_req->type = WL_TELEMETRY_TYPE_MAX;
	ioc.buf = buf;
	ioc.len = cmd_len + sizeof(wl_telemetry_hist_cfg_t);

	if (bin_cfg->op == WMT_BIN_CFG_GET) {
		ioc.cmd = WLC_GET_VAR;
		ioc.set = FALSE;
	} else if (bin_cfg->op == WMT_BIN_CFG_SET) {
		/* validity check */
		wl_telemetry_hist_bin_cfg_t *hist_cfg =
			(wl_telemetry_hist_bin_cfg_t *)&bin_cfg->cfg[0];
		uint8 stats_type;
		for (stats_type = 0; stats_type < WL_TELEMETRY_TYPE_MAX; stats_type++) {
			if (hist_cfg[stats_type].bin_count > WL_BNL_MAX_BINS) {
				MOD_ERROR("%s: bin_count(%d) is more than WL_BNL_MAX_BINS",
					dev->name, hist_cfg[stats_type].bin_count);
				ret = BCME_ERROR;
				goto fail;
			}
		}
		ioc.cmd = WLC_SET_VAR;
		ioc.set = TRUE;
		(void)memcpy_s(cfg_req->hist_cfg,
			sizeof(wl_telemetry_hist_bin_cfg_t) * WL_TELEMETRY_TYPE_MAX,
			hist_cfg, sizeof(wl_telemetry_hist_bin_cfg_t) * WL_TELEMETRY_TYPE_MAX);
	} else {
		MOD_ERROR("%s: bin_cfg->op: %d is undefined", dev->name, bin_cfg->op);
		ret = BCME_ERROR;
		goto fail;
	}
	ret  = wl_wmt_iovar(dev, &ioc);

	if (ret != BCME_OK) {
		MOD_ERROR("%s: Telemetry get stats ioctl() failed. ret: %d", dev->name, ret);
		goto fail;
	}

	if (bin_cfg->op == WMT_BIN_CFG_GET) {
		(void)memcpy_s(bin_cfg->cfg,
			sizeof(wl_telemetry_hist_bin_cfg_t) * WL_TELEMETRY_TYPE_MAX,
			cfg_req->hist_cfg,
			sizeof(wl_telemetry_hist_bin_cfg_t) * WL_TELEMETRY_TYPE_MAX);
	}

fail:
	if (buf)
		kfree(buf);

	return ret;
}

int wl_wmt_op(void *context)
{
	int ret = BCME_OK;
	void *buf;
	wl_ioctl_t ioc;
	const char cmd_stats[] = "telemetry_stats";
	int cmd_len;
	wmt_param_mon_ops_t *mon_op = (wmt_param_mon_ops_t *)context;
	struct net_device *dev = mon_op->tx_dev;
	size_t iovar_len = sizeof(cmd_stats) + sizeof(wl_telemetry_resp_t);
	wl_telemetry_req_t *req;

	MOD_INFO("%s: telemetry stats mon op: %d", dev->name, mon_op->op);
	buf = kzalloc(iovar_len, KMALLOC_FLAG);
	if (!buf) {
		MOD_ERROR("%s: mem alloc failed", dev->name);
		return BCME_NOMEM;
	}

	cmd_len = sizeof(cmd_stats);
	(void)memcpy_s(buf, cmd_len, cmd_stats, cmd_len);
	req = (wl_telemetry_req_t *)(buf + cmd_len);
	req->version = WL_TELEMETRY_VERSION;
	if (mon_op->op == WMT_MON_DISABLE) {
		req->op = FALSE;	/* Delete station's telemetry cubbies */
	} else if ((mon_op->op == WMT_MON_ENABLE) || (mon_op->op == WMT_MON_GET_STATS)) {
		req->op = TRUE;		/* start or continue stats collection */
	} else {
		MOD_ERROR("%s: mon_op.op: %d undefined failed", dev->name, mon_op->op);
		ret = BCME_ERROR;
		goto fail;
	}
	req->tid = mon_op->tid;
	req->clear = TRUE;
	eacopy(&mon_op->mac, &req->ea);

	ioc.cmd = WLC_GET_VAR;
	ioc.buf = buf;
	ioc.len = iovar_len;
	ioc.set = FALSE;

	ret  = wl_wmt_iovar(dev, &ioc);
	if (ret != BCME_OK) {
		MOD_ERROR("%s: Telemetry get stats dhd_wl_ioctl() failed. ret: %d", dev->name, ret);
		goto fail;
	}

	if (mon_op->op == WMT_MON_GET_STATS) {
		/* TBD: share same data structure between wlioctl.h and bcm_score_defs.h
		 * wmt_mactid_stats_t and wl_telemetry_resp_t are same structures.
		 * memcpy(&mon_op->mactid_stats, buf, sizeof(wl_telemetry_resp_t));
		 */

		wl_telemetry_resp_t *resp = (wl_telemetry_resp_t *)buf;
		wmt_mactid_stats_t	*wmt_stats = &mon_op->mactid_stats;
		wmt_mactid_global_stats_t	*wmt_glob;
		wl_telemetry_glob_t			*wl_telemetry_glob;
		wmt_mactid_link_stats_t		*wmt_link;
		wl_telemetry_link_t			*wl_telemetry_link;
		wmt_stat_hist_t			*wmt_stat_hist;
		wl_bnl_ts_state_t		*wl_telemetry_state;
		int i, l;

		wmt_stats->version = resp->version;
		wmt_stats->link_cnt = resp->link_count;
		wmt_glob = &wmt_stats->global_stats;
		wl_telemetry_glob = &resp->global_stats;
		wmt_glob->timestamp = wl_telemetry_glob->timestamp;
		wmt_stat_hist = wmt_glob->wmt_stat_hist;
		wl_telemetry_state = wl_telemetry_glob->stats;

		for (i = WL_TELEMETRY_GLOB_RX_REORDER; i < WL_TELEMETRY_GLOB_TYPE_MAX; i++)
		{
			int j = i - WL_TELEMETRY_GLOB_RX_REORDER;
			wmt_stat_hist[j].stat.reports_num = wl_telemetry_state[i].total_cnt;
			wmt_stat_hist[j].stat.max_value = wl_telemetry_state[i].rtt_max;
			wmt_stat_hist[j].stat.min_value = wl_telemetry_state[i].rtt_min;
			wmt_stat_hist[j].stat.acc_value = wl_telemetry_state[i].rtt_sum;
			wmt_stat_hist[j].stat.acc_sq_value = wl_telemetry_state[i].rtt_square_sum;
			(void)memcpy_s(wmt_stat_hist[j].hist.val, WL_BNL_MAX_BINS * sizeof(uint32),
				wl_telemetry_state[i].bin.data, WL_BNL_MAX_BINS * sizeof(uint32));
		}

		/* copy link stats */
		wmt_link = wmt_stats->link_stats;
		wl_telemetry_link = resp->link_stats;
		for (l = 0; l < resp->link_count; l++) {
			wmt_link[l].timestamp = wl_telemetry_link[l].timestamp;
			wmt_link[l].chanspec = wl_telemetry_link[l].chanspec;
			wmt_link[l].link_id = wl_telemetry_link[l].link_id;

			wmt_stat_hist = wmt_link[l].wmt_stat_hist;
			wl_telemetry_state = wl_telemetry_link[l].stats;
			for (i = 0; i < WL_TELEMETRY_LINK_TYPE_MAX; i++)
			{
				wmt_stat_hist[i].stat.reports_num = wl_telemetry_state[i].total_cnt;
				wmt_stat_hist[i].stat.max_value = wl_telemetry_state[i].rtt_max;
				wmt_stat_hist[i].stat.min_value = wl_telemetry_state[i].rtt_min;
				wmt_stat_hist[i].stat.acc_value = wl_telemetry_state[i].rtt_sum;
				wmt_stat_hist[i].stat.acc_sq_value =
					wl_telemetry_state[i].rtt_square_sum;
				(void)memcpy_s(wmt_stat_hist[i].hist.val,
					WL_BNL_MAX_BINS * sizeof(uint32),
					wl_telemetry_state[i].bin.data,
					WL_BNL_MAX_BINS * sizeof(uint32));
			}
		}
	}

fail:
	if (buf)
		kfree(buf);
	return ret;
}

int wl_wmt_is_dhd_device(struct net_device *dev)
{
#ifdef BCMDONGLEHOST
	if (dev) {
		return dhd_is_dhd_netdev(dev);
	}
#endif /* BCMDONGLEHOST */
	return 0;
}
#ifdef BCMDONGLEHOST
EXPORT_SYMBOL_GPL(wl_wmt_is_dhd_device);
#endif /* BCMDONGLEHOST */

#endif /* defined(BCM_ROUTER) && defined(BCM_WIFI_MAC_TLM) */
