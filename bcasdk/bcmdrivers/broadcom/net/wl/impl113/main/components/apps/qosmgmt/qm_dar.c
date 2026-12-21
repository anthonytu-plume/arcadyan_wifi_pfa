/*
* QoS Management - Dynamic Analytics Reporting
*
* Copyright 2026 Broadcom
*
* This program is the proprietary software of Broadcom and/or
* its licensors, and may only be used, duplicated, modified or distributed
* pursuant to the terms and conditions of a separate, written license
* agreement executed between you and Broadcom (an "Authorized License").
* Except as set forth in an Authorized License, Broadcom grants no license
* (express or implied), right to use, or waiver of any kind with respect to
* the Software, and Broadcom expressly reserves all rights in and to the
* Software and all intellectual property rights therein.  IF YOU HAVE NO
* AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
* WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
* THE SOFTWARE.
*
* Except as expressly set forth in the Authorized License,
*
* 1. This program, including its structure, sequence and organization,
* constitutes the valuable trade secrets of Broadcom, and you shall use
* all reasonable efforts to protect the confidentiality thereof, and to
* use this information only in connection with your use of Broadcom
* integrated circuit products.
*
* 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
* "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
* REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
* OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
* DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
* NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
* ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
* CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
* OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
*
* 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
* BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
* SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
* IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
* IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
* ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
* OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
* NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
*
*
* <<Broadcom-WL-IPTag/Proprietary>>
*
* $Id: qm_dar.c $
*/

#include <bcmparams.h>
#include <bcmiov.h>
#include <802.11.h>
#include <802.11wfa.h>
#include <wlioctl.h>
#include <bcmutils.h>
#include <bcmtlv.h>
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_dar.h"
#include "qm_cli.h"

/* MAC Short Retry Limit default (SRL=7); used to estimate per-TID retry count. */
#define QOSMGMT_DAR_MPDU_MAX_RETRIES	7u

/* Lower bound latency (ms) per histogram bin for DAR latency report (8 bins) */
const uint8 dar_latency_histogram_lower_bound_ms[WL_BNL_MAX_BINS] = {
	0u, 5u, 10u, 20u, 30u, 50u, 100u, 200u
};

/* Cached tx_umac_delay histogram + MPDU count per TID for DAR latency report.
* DAR report = TID (per 802.11: Bit k = TID k) 0x0F = TID0-3, 0xF0 = TID4-7. */
typedef struct {
	uint8	num_bins;
	uint16	effective_report_bitmap;
	uint8	lower_bound_ms[NUMPRIO][WL_BNL_MAX_BINS];
	uint32	msdu_count[NUMPRIO][WL_BNL_MAX_BINS];
} qosmgmt_dar_telemetry_latency_t;

/* Radio statistics snapshot for one DAR measurement window.
 * MPDU/RTS counters are indexed by TID (0..NUMPRIO-1).
 * OCU/TP values are indexed by link (0..MAX_MLO_LINKS-1), scaled 0-255 (255=100%) for OCU.
 * fcs_fail is indexed by link (0..MAX_MLO_LINKS-1); count of frames with bad FCS. */
typedef struct {
	uint32 mpdu_success[MAX_MLO_LINKS][NUMPRIO];
	uint32 mpdu_fail[MAX_MLO_LINKS][NUMPRIO];
	uint32 rts_success[MAX_MLO_LINKS][NUMPRIO];
	uint32 rts_fail[MAX_MLO_LINKS][NUMPRIO];
	uint8  ocu_val[MAX_MLO_LINKS];  /* per-link OCU fraction (0-255 linear) */
	uint8  tp_val[MAX_MLO_LINKS];   /* per-link transmit power in dBm (0-60) */
	uint32 fcs_fail[MAX_MLO_LINKS]; /* per-link FCS failure frame count */
} qosmgmt_dar_radio_counters_t;

/* qosmgmt sub-commands iterated by qosmgmt_dar_fetch_radio_counters */
static const uint16 dar_radio_cmds[] = {
	WL_QOSMGMT_CMD_MPDU_STATS,
	WL_QOSMGMT_CMD_RTS_STATS
};
static const char *const dar_radio_cmd_name[] = { "mpdu_stats", "rts_stats" };

#define QOSMGMT_DAR_THRESHOLD_ENAB(bitmap)	(bitmap & \
	DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_THRESHOLD)
#define QOSMGMT_DAR_STATISTICS_ENAB(bitmap)	(bitmap & \
	DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_STATISTICS)

/* Radio Counters attribute presence-bitmap helpers */
#define QOSMGMT_DAR_RADIO_THRESHOLD_ENAB(bitmap) \
	((bitmap) & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD)
#define QOSMGMT_DAR_RADIO_OCU_ENAB(bitmap) \
	((bitmap) & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION)

#define DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_ALL \
	(DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION | \
	DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT | \
	DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT)

static void qosmgmt_dar_report_timer_cb(bcm_usched_handle *hdl, void *arg);
static uint8 qosmgmt_dar_get_hamming_weight(uint32 bitmap);
static int qosmgmt_dar_fetch_ocu(const char *ifname, uint8 *ocu_fraction);
static int qosmgmt_dar_fetch_ocu_counters(qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, qosmgmt_dar_radio_counters_t *out);
static int qosmgmt_dar_fetch_tp_counters(qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, qosmgmt_dar_radio_counters_t *out);
static int qosmgmt_dar_fetch_fcs_counters(qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, qosmgmt_dar_radio_counters_t *out);
static int qosmgmt_dar_build_ocu_subfield(uint8 *dp, qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, uint8 n_ocu_links,
	const qosmgmt_dar_radio_counters_t *radio_cnts);
static int qosmgmt_dar_fetch_radio_counters(char *ifname, const struct ether_addr *ea,
	qosmgmt_dar_radio_counters_t *out, uint16 presence_bitmap, uint8 link_idx);
static void qosmgmt_dar_build_mpdu_device_entries(mpdu_count_statistics_info_subfield_t *mpdu_info,
	const qosmgmt_dar_radio_counters_t *out, uint8 tid, uint8 num_links);
static void qosmgmt_dar_build_rts_device_entries(rts_statistics_info_subfield_t *rts_info,
	const qosmgmt_dar_radio_counters_t *out, uint8 tid, uint8 num_links);
static void qosmgmt_dar_build_mpdu_per_link_entries(
	mpdu_count_statistics_info_subfield_t *mpdu_info,
	const qosmgmt_dar_radio_counters_t *radio_cnts, const qm_dar_entry_t *dar_e);
static void qosmgmt_dar_build_rts_per_link_entries(rts_statistics_info_subfield_t *rts_info,
	const qosmgmt_dar_radio_counters_t *radio_cnts, const qm_dar_entry_t *dar_e);

static int
qosmgmt_dar_cancel_timer(qosmgmt_t *qosmgmt, qm_dar_entry_t *dar_e)
{
	bcm_usched_timerscbfn *cb = qosmgmt_dar_report_timer_cb;
	qm_sta_entry_t *sta_e = dar_e->sta_e;
	BCM_USCHED_STATUS status;

	status = bcm_usched_remove_timer(qosmgmt->usched_hdl, cb, (void *)dar_e);
	QOSMGMT_INFO("STA["MACF"] cancel timer, %s\n",
		ETHER_TO_MACF(sta_e->ea), bcm_usched_strerror(status));

	if ((status != BCM_USCHEDE_OK) && (status != BCM_USCHEDE_NO_TIMERS)) {
		/* maybe timer cb is waiting for the mutex, let it finish */
		QOSMGMT_ERROR("timer cancel failed\n");
		return BCME_ERROR;
	}

	dar_e->report_timer = OFF;

	return BCME_OK;
}

static int
qosmgmt_dar_schedule_timer(qosmgmt_t *qosmgmt, qm_dar_entry_t *dar_e)
{
	bcm_usched_timerscbfn *cb = qosmgmt_dar_report_timer_cb;
	qm_sta_entry_t *sta_e = dar_e->sta_e;
	uint16 dur_ms = dar_e->measurement_duration;
	BCM_USCHED_STATUS status;

	/* Measurement_duration is mandatory for both triggered and periodic DAR report */
	if (dur_ms == 0u) {
		QOSMGMT_ERROR("STA: "MACF" measurement_duration is 0; mandatory field\n",
			ETHER_TO_MACF(sta_e->ea));
		return BCME_BADARG;
	}

	status = bcm_usched_add_timer(qosmgmt->usched_hdl, dur_ms * 1000, TRUE, cb, dar_e);
	QOSMGMT_INFO("STA["MACF"] add timer dur_ms %u, %s\n",
			ETHER_TO_MACF(sta_e->ea), dur_ms, bcm_usched_strerror(status));

	if (status != BCM_USCHEDE_OK) {
		QOSMGMT_ERROR("failed to add timer, dur_ms %u\n", dur_ms);
		return BCME_ERROR;
	}

	dar_e->report_timer = ON;

	return BCME_OK;
}

static qm_dar_entry_t *
qosmgmt_dar_get_rx_entry_by_id(qm_sta_entry_t *sta_e, uint8 request_id, bool detach)
{
	qm_dar_entry_t *dar_e = NULL;
	qm_dar_entry_t *prev_dar_e = NULL;

	/* Search list for DAR id match */
	dar_e = sta_e->dar_rx_list;
	prev_dar_e = sta_e->dar_rx_list;
	while (dar_e) {
		if (dar_e->request_id == request_id) {
			if (detach == TRUE) {
				/* remove entry from list */
				if (dar_e == sta_e->dar_rx_list) {
					sta_e->dar_rx_list = dar_e->next;
				} else {
					prev_dar_e->next = dar_e->next;
				}
				dar_e->next = NULL;
			}

			break;
		}

		prev_dar_e = dar_e;
		dar_e = dar_e->next;
	}

	return dar_e;
}

static qm_dar_entry_t *
qosmgmt_dar_get_tx_entry_by_id(qm_sta_entry_t *sta_e, uint8 request_id, bool detach)
{
	qm_dar_entry_t *dar_e = NULL;
	qm_dar_entry_t *prev_dar_e = NULL;

	/* Search list for DAR id match */
	dar_e = sta_e->dar_tx_list;
	prev_dar_e = sta_e->dar_tx_list;
	while (dar_e) {
		if (dar_e->request_id == request_id) {
			if (detach == TRUE) {
				/* remove entry from list */
				if (dar_e == sta_e->dar_tx_list) {
					sta_e->dar_tx_list = dar_e->next;
				} else {
					prev_dar_e->next = dar_e->next;
				}
				dar_e->next = NULL;
			}

			break;
		}

		prev_dar_e = dar_e;
		dar_e = dar_e->next;
	}

	return dar_e;
}

static qm_dar_entry_t *
qosmgmt_dar_get_entry_by_id(qm_sta_entry_t *sta_e, uint8 request_id,
	qm_dar_dir_t dir, bool detach)
{
	qm_dar_entry_t *dar_e = NULL;

	if (dir == DAR_RX) {
		dar_e = qosmgmt_dar_get_rx_entry_by_id(sta_e, request_id, detach);
	} else {
		dar_e = qosmgmt_dar_get_tx_entry_by_id(sta_e, request_id, detach);
	}

	return dar_e;
}

static qm_dar_entry_t *
qosmgmt_dar_rx_entry_del(qm_sta_entry_t *sta_e, qm_dar_entry_t *pdar_e)
{
	qm_dar_entry_t *dar_e = NULL;
	qm_dar_entry_t *prev = NULL;
	qm_dar_entry_t *next = NULL;
	bool deleted = FALSE;

	dar_e = sta_e->dar_rx_list;
	prev = sta_e->dar_rx_list;
	while (dar_e) {
		ASSERT(dar_e->dir == DAR_RX);

		if (pdar_e == dar_e) {
			/* remove entry from list */
			if (dar_e == sta_e->dar_rx_list) {
				sta_e->dar_rx_list = dar_e->next;
			} else {
				prev->next = dar_e->next;
			}
			next = dar_e->next;

			ASSERT(dar_e->report_timer == OFF);
			MFREE(dar_e);

			deleted = TRUE;
			break;
		}
		prev = dar_e;
		dar_e = dar_e->next;
	}

	ASSERT(deleted == TRUE);
	ASSERT(sta_e->dar_rx_count > 0);
	sta_e->dar_rx_count--;

	return next;
}

static qm_dar_entry_t *
qosmgmt_dar_tx_entry_del(qm_sta_entry_t *sta_e, qm_dar_entry_t *pdar_e)
{
	qm_dar_entry_t *dar_e = NULL;
	qm_dar_entry_t *prev = NULL;
	qm_dar_entry_t *next = NULL;
	bool deleted = FALSE;

	dar_e = sta_e->dar_tx_list;
	prev = sta_e->dar_tx_list;
	while (dar_e) {
		ASSERT(dar_e->dir == DAR_TX);

		if (pdar_e == dar_e) {
			/* remove entry from list */
			if (dar_e == sta_e->dar_tx_list) {
				sta_e->dar_tx_list = dar_e->next;
			} else {
				prev->next = dar_e->next;
			}
			next = dar_e->next;

			ASSERT(dar_e->report_timer == OFF);
			MFREE(dar_e);

			deleted = TRUE;
			break;
		}
		prev = dar_e;
		dar_e = dar_e->next;
	}

	ASSERT(deleted == TRUE);
	ASSERT(sta_e->dar_tx_count > 0);
	sta_e->dar_tx_count--;

	return next;
}

static qm_dar_entry_t *
qosmgmt_dar_entry_del(qm_sta_entry_t *sta_e, qm_dar_entry_t *pdar_e)
{
	qm_dar_entry_t *dar_e = NULL;

	ASSERT(pdar_e != NULL);

	if (pdar_e->dir == DAR_RX) {
		dar_e = qosmgmt_dar_rx_entry_del(sta_e, pdar_e);
	} else {
		dar_e = qosmgmt_dar_tx_entry_del(sta_e, pdar_e);
	}

	return dar_e;
}

void
qosmgmt_dar_del_all(qm_sta_entry_t *sta_e)
{
	qm_dar_entry_t *dar_e = NULL;
	qm_dar_entry_t *next;

	dar_e = sta_e->dar_rx_list;
	while (dar_e) {
		next = dar_e->next;

		qosmgmt_dar_cancel_timer(dar_e->qosmgmt, dar_e);
		ASSERT(dar_e->report_timer == OFF);

		/* free the entry */
		MFREE(dar_e);

		dar_e = next;
	}
	sta_e->dar_rx_list = NULL;

	dar_e = sta_e->dar_tx_list;
	while (dar_e) {
		next = dar_e->next;

		qosmgmt_dar_cancel_timer(dar_e->qosmgmt, dar_e);
		ASSERT(dar_e->report_timer == OFF);

		/* free the entry */
		MFREE(dar_e);

		dar_e = next;
	}
	sta_e->dar_tx_list = NULL;
}

int
qosmgmt_dar_assoc_update(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da)
{
	struct ether_addr *ea = (struct ether_addr *)da;
	qm_sta_entry_t *sta_e;
	qosmgmt_iface_info_t *iface_info;

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface info \"%s\"\n", ifname);
		return BCME_BADARG;
	}

	QOSMGMT_INFO("updating dar cap for "MACF"\n", ETHER_TO_MACF(*ea));

	sta_e = qosmgmt_get_sta_entry(da, ifname, TRUE);
	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory.\n");
		return BCME_NOMEM;
	}

	if (!DAR_ENAB(sta_e->sta_cap)) {
		qm_sta_list.dar_sta_count++;
	}
	sta_e->sta_cap |= WL_QOSMGMT_DAR;

	/* Free station entry if sta_cap is zero */
	qosmgmt_free_sta_entry(sta_e->ea.octet);

	return BCME_OK;
}

/* Enable telemetry collection for STA+TIDs (call on DAR ADD with latency attribute) */
static void
qosmgmt_dar_telemetry_enable_for_sta(char *ifname, const struct ether_addr *ea,
	uint16 report_granularity_bitmap)
{
	char iov_in_buf[WLC_IOCTL_MEDLEN];
	char resp_buf[WLC_IOCTL_MAXLEN];
	bcm_iov_buf_t *iov_buf;
	uint8 *pxtlv;
	uint16 buflen, buflen_start, iovlen;
	uint8 tid_mask = (uint8)(report_granularity_bitmap & 0xFF);
	uint8 op = WL_LATENCY_OP_ADD;
	int ret;

	if (tid_mask == 0) {
		return;
	}

	bzero(iov_in_buf, sizeof(iov_in_buf));
	iov_buf = (bcm_iov_buf_t *)iov_in_buf;
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = WL_QOSMGMT_CMD_LATENCY_STATS;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = (uint16)(sizeof(iov_in_buf) - sizeof(*iov_buf));

	/* MACADDR XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
		ETHER_ADDR_LEN, (const uint8 *)ea->octet, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats ADD: pack MACADDR failed ret=%d\n", ret);
		return;
	}

	/* TID MASK XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_TID_MASK,
		sizeof(tid_mask), &tid_mask, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats ADD: pack TID_MASK failed ret=%d\n", ret);
		return;
	}

	/* OP XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_OP,
		sizeof(op), &op, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats ADD: pack OP failed ret=%d\n", ret);
		return;
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = (uint16)(sizeof(*iov_buf) + iov_buf->len);

	ret = wl_iovar_getbuf(ifname, "qosmgmt", iov_buf, iovlen,
		resp_buf, sizeof(resp_buf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats ADD failed ifname=%s mask=0x%x ret=%d\n",
			ifname, tid_mask, ret);
	}
}

/*
* Parse MPDU thresholds from radio statistics attributes based on link/TID granularities.
*/
static int
qosmgmt_dar_parse_mpdu_thresholds(qm_dar_entry_t *dar_e,
	const uint8 **dp_ptr, const uint8 *data_end)
{
	uint8 n_tids = qosmgmt_dar_get_hamming_weight(dar_e->report_granularity_bitmap);
	uint8 n_links = (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
		qosmgmt_dar_get_hamming_weight(dar_e->link_granularity_bitmap);
	uint8 n_entries = n_tids * n_links;
	uint8 t = 0u, tid, link;
	const uint8 *dp = *dp_ptr;

	if ((dp + n_entries) > data_end) {
		QOSMGMT_ERROR("MPDU threshold data truncated: need %u, have %d\n",
			n_entries, (int)(data_end - dp));
		return BCME_BADLEN;
	}

	bzero(dar_e->mpdu_threshold, sizeof(dar_e->mpdu_threshold));

	if (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) {
		/* Device level */
		for (tid = 0u; tid < NUMPRIO; tid++) {
			if (dar_e->report_granularity_bitmap & (1u << tid)) {
				dar_e->mpdu_threshold[0][tid] = dp[t++];
			}
		}
	} else {
		/* Link level */
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->link_granularity_bitmap & (1u << link))) {
				continue;
			}
			for (tid = 0u; tid < NUMPRIO; tid++) {
				if (dar_e->report_granularity_bitmap & (1u << tid)) {
					dar_e->mpdu_threshold[link][tid] = dp[t++];
				}
			}
		}
	}

	/* Advance dp by the FULL number of entries the STA sent */
	*dp_ptr += n_entries;
	return BCME_OK;
}

/*
* Parse RTS thresholds from radio statistics attributes based on link/TID granularities.
*/
static int
qosmgmt_dar_parse_rts_thresholds(qm_dar_entry_t *dar_e,
	const uint8 **dp_ptr, const uint8 *data_end)
{
	uint8 n_tids = qosmgmt_dar_get_hamming_weight(dar_e->report_granularity_bitmap);
	uint8 n_links = (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
		qosmgmt_dar_get_hamming_weight(dar_e->link_granularity_bitmap);
	uint8 n_entries = n_tids * n_links;
	uint8 t = 0u, tid, link;
	const uint8 *dp = *dp_ptr;

	if ((dp + n_entries) > data_end) {
		QOSMGMT_ERROR("RTS threshold data truncated: need %u, have %d\n",
			n_entries, (int)(data_end - dp));
		return BCME_BADLEN;
	}

	bzero(dar_e->rts_threshold, sizeof(dar_e->rts_threshold));

	if (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) {
		/* Device level */
		for (tid = 0u; tid < NUMPRIO; tid++) {
			if (dar_e->report_granularity_bitmap & (1u << tid)) {
				dar_e->rts_threshold[0][tid] = dp[t++];
			}
		}
	} else {
		/* Link level */
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->link_granularity_bitmap & (1u << link))) {
				continue;
			}
			for (tid = 0u; tid < NUMPRIO; tid++) {
				if (dar_e->report_granularity_bitmap & (1u << tid)) {
					dar_e->rts_threshold[link][tid] = dp[t++];
				}
			}
		}
	}

	/* Advance dp by the FULL number of entries the STA sent */
	*dp_ptr += n_entries;
	return BCME_OK;
}

/*
* Parse per-TID latency thresholds from DAR Latency Statistics attribute.
* Threshold count (size) varies per DAR request from 1 to 8. Map by position:
* value[0] -> TID 0, value[1] -> TID 1, ... value[size-1] -> TID (size-1).
*/
static void
qosmgmt_dar_parse_per_tid_thresholds(const dar_latency_statistics_attr_t *dar_latency_attr,
	qm_dar_entry_t *dar_e, int data_len)
{
	uint8 tid_idx;
	const uint8 *dp;

	bzero(dar_e->latency_threshold_ms, sizeof(dar_e->latency_threshold_ms));

	if (!QOSMGMT_DAR_THRESHOLD_ENAB(dar_e->parameter_presence_bitmap)) {
		return;
	}

	dp = dar_latency_attr->data;

	/* Save threshold for each TID based on the report_granularity_bitmap */
	for (tid_idx = 0; tid_idx < NUMPRIO; tid_idx++) {
		if (!(dar_e->report_granularity_bitmap & (1u << tid_idx))) {
			continue;
		}

		if (data_len < (int)DAR_REPORT_TYPE_HIST_TH_UNIT_SIZE) {
			QOSMGMT_ERROR("DAR latency attr truncated tid=%u data_len=%d\n",
				tid_idx, data_len);
			return;
		}
		dar_e->latency_threshold_ms[tid_idx] = dtoh32(*(const uint32 *)dp);
		dp += DAR_REPORT_TYPE_HIST_TH_UNIT_SIZE;
		data_len -= (int)DAR_REPORT_TYPE_HIST_TH_UNIT_SIZE;
	}
}

static void
qosmgmt_dar_rx_request_fixup(qm_dar_entry_t *dar_e)
{

	if (dar_e->report_type != DAR_REPORT_TYPE_HISTOGRAM) {
		QOSMGMT_ERROR("resetting report_type %d -> %d\n",
				dar_e->report_type, DAR_REPORT_TYPE_HISTOGRAM);
		dar_e->report_type = DAR_REPORT_TYPE_HISTOGRAM;
	}
	if (dar_e->report_granularity != DAR_REPORT_GRANULARITY_TID) {
		QOSMGMT_ERROR("resetting report_granularity %d -> %d\n",
				dar_e->report_granularity, DAR_REPORT_GRANULARITY_TID);
		dar_e->report_granularity = DAR_REPORT_GRANULARITY_TID;
	}
	if (!wfa_mode && dar_e->link_granularity != DAR_LINK_GRANULARITY_DEVICE_OR_MLD) {
		QOSMGMT_ERROR("resetting link_granularity %d -> %d\n",
				dar_e->link_granularity,
				DAR_LINK_GRANULARITY_DEVICE_OR_MLD);
		dar_e->link_granularity = DAR_LINK_GRANULARITY_DEVICE_OR_MLD;
		dar_e->link_granularity_bitmap = 0u;
	}
}

static int
qosmgmt_dar_update_entry(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	dar_req_attr_t *dar_req_attr, int attrs_len, uint8 dialog_token, qm_dar_dir_t dir)
{
	dar_latency_statistics_attr_t *dar_latency_attr = NULL;
	qm_dar_entry_t *dar_e;
	bool is_new_entry = FALSE;
	time_t time_now = time(NULL);
	uint8 request_id = dar_req_attr->request_id;
	uint8 request_type = dar_req_attr->request_type;
	uint16 duration = dar_req_attr->measurement_duration;
	uint16 number = dar_req_attr->number_of_measurements;
	uint8 attr_id = 0;

	ASSERT((request_type == DAR_REQ_TYPE_ADD) || (request_type == DAR_REQ_TYPE_REMOVE));

	if (request_type == DAR_REQ_TYPE_ADD) {
		size_t min_attr_size;

		if (duration == 0) {
			QOSMGMT_ERROR("STA["MACF"] measurement_duration is 0; mandatory field\n",
				ETHER_TO_MACF(sta_e->ea));
			return BCME_BADARG;
		}

		/* Peek at attr_id to determine the minimum required buffer size */
		if (attrs_len < (int)(sizeof(*dar_req_attr))) {
			QOSMGMT_ERROR("DAR_REQ_TYPE_ADD attrs_len %d too short\n", attrs_len);
			return BCME_ERROR;
		}
		attr_id = *(const uint8 *)(dar_req_attr + 1);
		min_attr_size = (attr_id == DAR_RADIO_COUNTERS_STATISTICS_ATTR) ?
			DAR_RADIO_COUNTERS_ATTR_SIZE : DAR_LATENCY_STATISTICS_ATTR_SIZE;
		if (attrs_len < (int)(sizeof(*dar_req_attr) + min_attr_size)) {
			QOSMGMT_ERROR("DAR_REQ_TYPE_ADD attrs_len %d too short for attr %d,"
				" expect >= %zu\n", attrs_len, attr_id,
				sizeof(*dar_req_attr) + min_attr_size);
			return BCME_ERROR;
		}
	}

	dar_e = qosmgmt_dar_get_entry_by_id(sta_e, request_id, dir, FALSE);
	if (dar_e == NULL) {
		if (request_type == DAR_REQ_TYPE_REMOVE) {
			QOSMGMT_TRACE("Delete not supported on Null entry\n");
			return BCME_OK;
		}

		/* Add this DAR entry to station data base */
		dar_e = MALLOCZ(sizeof(*dar_e));
		if (dar_e == NULL) {
			QOSMGMT_ERROR("Out of memory.\n");
			return BCME_NOMEM;
		}
		is_new_entry = TRUE;

		dar_e->qosmgmt = qosmgmt;
		dar_e->sta_e = sta_e;
		dar_e->dir = dir;

		/* add dar entry to list */
		if (dir == DAR_RX) {
			dar_e->next = sta_e->dar_rx_list;
			sta_e->dar_rx_list = dar_e;
		} else {
			dar_e->next = sta_e->dar_tx_list;
			sta_e->dar_tx_list = dar_e;
		}
	}

	if (request_type == DAR_REQ_TYPE_ADD) {
		/* update dar entry */
		dar_e->request_id = request_id;
		dar_e->timestamp = time_now;
		dar_e->measurement_duration = duration;
		dar_e->number_of_measurements = number;

		if (attr_id == DAR_LATENCY_STATISTICS_ATTR) {
			dar_latency_attr = (dar_latency_statistics_attr_t *)(dar_req_attr + 1);

			dar_e->attr_id = DAR_LATENCY_STATISTICS_ATTR;
			dar_e->parameter_presence_bitmap =
				dar_latency_attr->parameter_presence_bitmap;
			dar_e->report_type = dar_latency_attr->report_type;
			dar_e->report_granularity = dar_latency_attr->report_granularity;
			dar_e->report_granularity_bitmap =
				dar_latency_attr->report_granularity_bitmap;
			dar_e->link_granularity = dar_latency_attr->link_granularity;
			dar_e->link_granularity_bitmap = dar_latency_attr->link_granularity_bitmap;

			/* Triggered based - Update threshold limit per TID */
			qosmgmt_dar_parse_per_tid_thresholds(dar_latency_attr, dar_e,
				attrs_len - (int)(sizeof(*dar_req_attr) +
				sizeof(*dar_latency_attr)));

			if (dir == DAR_RX) {
				qosmgmt_dar_rx_request_fixup(dar_e);
			}
		} else if (attr_id == DAR_RADIO_COUNTERS_STATISTICS_ATTR) {
			const dar_radio_counters_attr_t *radio_attr =
				(const dar_radio_counters_attr_t *)(dar_req_attr + 1);
			const uint8 *dp = radio_attr->data;
			uint16 ppb = dtoh16(radio_attr->parameter_presence_bitmap);
			uint8 *data_end = (uint8 *)dar_req_attr + attrs_len;

			dar_e->attr_id = DAR_RADIO_COUNTERS_STATISTICS_ATTR;
			dar_e->radio_parameter_presence_bitmap = ppb;

			/*
			 * Walk data[] sub-fields to extract granularity/threshold values from the
			 * STA's request. Unlike the latency attr, dar_radio_counters_attr_t
			 * has no top-level granularity; each sub-field carries its own.
			 * In a request frame bit 7 (List Field) is 0, so no list data is
			 * present and each sub-field is only its fixed-size header.
			 */

			/* Bit0: TX Power - parse link_granularity and link_granularity_bitmap */
			if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
				const report_transmit_power_t *tp;

				if ((dp + REPORT_TRANSMIT_POWER_SIZE) > data_end) {
					QOSMGMT_ERROR("TP sub-field truncated: need %zu,"
						" have %d\n", REPORT_TRANSMIT_POWER_SIZE,
						(int)(data_end - dp));
					return BCME_BADLEN;
				}
				tp = (const report_transmit_power_t *)dp;
				dar_e->tp_link_granularity = tp->link_granularity;
				dar_e->tp_link_granularity_bitmap = tp->link_granularity_bitmap;
				dp += REPORT_TRANSMIT_POWER_SIZE;
			}

			/* Bit1: Observed Channel Utilization Fraction */
			if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
				const observed_channel_utilization_fraction_t *ocu;
				uint8 n_ocu_links;
				uint8 link;
				uint8 th_idx = 0u;

				if ((dp + OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE) > data_end) {
					QOSMGMT_ERROR("OCU sub-field truncated: need %zu,"
						" have %d\n",
						OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE,
						(int)(data_end - dp));
					return BCME_BADLEN;
				}
				ocu = (const observed_channel_utilization_fraction_t *)dp;
				dar_e->ocu_link_granularity = ocu->link_granularity;
				dar_e->ocu_link_granularity_bitmap = ocu->link_granularity_bitmap;
				dp += OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE;

				n_ocu_links = (ocu->link_granularity == 0u) ? 1u :
					(uint8)qosmgmt_dar_get_hamming_weight(
						ocu->link_granularity_bitmap);

				/* Extract per-link threshold when Bit6 is set */
				if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) {
					if ((dp + n_ocu_links) > data_end) {
						QOSMGMT_ERROR("OCU threshold data truncated:"
							" need %u, have %d\n", n_ocu_links,
							(int)(data_end - dp));
						return BCME_BADLEN;
					}
					bzero(dar_e->ocu_threshold, sizeof(dar_e->ocu_threshold));
					if (ocu->link_granularity == 0u) {
						/* Device level: single threshold in [0] */
						dar_e->ocu_threshold[0] = dp[0];
					} else {
						/* Link level: one threshold per set bit */
						for (link = 0u; link < MAX_MLO_LINKS; link++) {
							if (!(ocu->link_granularity_bitmap &
								(1u << link))) {
								continue;
							}
							if (th_idx < n_ocu_links) {
								dar_e->ocu_threshold[link] =
									dp[th_idx++];
							}
						}
					}
					dp += n_ocu_links;
				}
			}

			/* Bit2: MPDU Count Statistics */
			if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
				const mpdu_count_statistics_t *mpdu;
				if ((dp + MPDU_COUNT_STATISTICS_SIZE) > data_end) {
					QOSMGMT_ERROR("MPDU sub-field truncated:"
						" need %zu, have %d\n",
						MPDU_COUNT_STATISTICS_SIZE, (int)(data_end - dp));
					return BCME_BADLEN;
				}

				mpdu = (const mpdu_count_statistics_t *)dp;
				dar_e->report_granularity = mpdu->report_granularity;
				dar_e->report_granularity_bitmap =
					dtoh16(mpdu->report_granularity_bitmap);
				dar_e->link_granularity = mpdu->link_granularity;
				dar_e->link_granularity_bitmap = mpdu->link_granularity_bitmap;
				dp += MPDU_COUNT_STATISTICS_SIZE;

				/* Extract per-TID MPDU thresholds when Bit6 (Threshold) is set */
				if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) {
					int ret = qosmgmt_dar_parse_mpdu_thresholds(
						dar_e, &dp, data_end);
					if (ret != BCME_OK) {
						return ret;
					}
				}
			}

			/* Bit3: RTS Statistics */
			if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
				const rts_statistics_t *rts;
				if ((dp + RTS_STATISTICS_SIZE) > data_end) {
					QOSMGMT_ERROR("RTS sub-field truncated: need %zu, have"
						" %d\n", RTS_STATISTICS_SIZE, (int)(data_end - dp));
					return BCME_BADLEN;
				}

				rts = (const rts_statistics_t *)dp;
				dar_e->report_granularity = rts->report_granularity;
				dar_e->report_granularity_bitmap =
					dtoh16(rts->report_granularity_bitmap);
				dar_e->link_granularity = rts->link_granularity;
				dar_e->link_granularity_bitmap = rts->link_granularity_bitmap;
				dp += RTS_STATISTICS_SIZE;

				/* Extract per-TID RTS thresholds when Bit6 (Threshold) is set */
				if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) {
					int ret = qosmgmt_dar_parse_rts_thresholds(
						dar_e, &dp, data_end);
					if (ret != BCME_OK) {
						return ret;
					}
				}
			}

			/* Bit4: FCS Failure - parse link_granularity and link_granularity_bitmap */
			if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
				const fcs_failure_statistics_t *fcs;

				if ((dp + FCS_FAILURE_STATISTICS_SIZE) > data_end) {
					QOSMGMT_ERROR("FCS sub-field truncated: need %zu,"
						" have %d\n", FCS_FAILURE_STATISTICS_SIZE,
						(int)(data_end - dp));
					return BCME_BADLEN;
				}
				fcs = (const fcs_failure_statistics_t *)dp;
				dar_e->fcs_link_granularity = fcs->link_granularity;
				dar_e->fcs_link_granularity_bitmap = fcs->link_granularity_bitmap;
				dp += FCS_FAILURE_STATISTICS_SIZE;
			}
		} else {
			QOSMGMT_ERROR("unsupported attr_id:%d\n", attr_id);
		}

		/* Previously cleared, now add it back */
		if (!DAR_ENAB(sta_e->sta_cap)) {
			qm_sta_list.dar_sta_count++;
		}
		if (is_new_entry) {
			if (dir == DAR_RX) {
				if (sta_e->dar_rx_count == 0) {
					qm_sta_list.dar_rx_sta_count++;
				}
				sta_e->dar_rx_count++;
			} else {
				if (sta_e->dar_tx_count == 0) {
					qm_sta_list.dar_tx_sta_count++;
				}
				sta_e->dar_tx_count++;
			}
		}
		sta_e->sta_cap |= WL_QOSMGMT_DAR;

		/* measurement_duration is mandatory */
		if (qosmgmt_dar_schedule_timer(qosmgmt, dar_e) != BCME_OK) {
			QOSMGMT_ERROR("DAR schedule timer failed... \n");

			/* If timer scheduling fails, cleanup the entry */
			qosmgmt_dar_entry_del(sta_e, dar_e);

			if (dir == DAR_RX && sta_e->dar_rx_count == 0) {
				ASSERT(qm_sta_list.dar_rx_sta_count > 0);
				qm_sta_list.dar_rx_sta_count--;
			} else if (dir == DAR_TX && sta_e->dar_tx_count == 0) {
				ASSERT(qm_sta_list.dar_tx_sta_count > 0);
				qm_sta_list.dar_tx_sta_count--;
			}
			if ((sta_e->dar_rx_list == NULL) && (sta_e->dar_tx_list == NULL)) {
				sta_e->sta_cap &= ~WL_QOSMGMT_DAR;
				ASSERT(qm_sta_list.dar_sta_count > 0);
				qm_sta_list.dar_sta_count--;

				/* Free station entry if sta_cap is zero */
				qosmgmt_free_sta_entry(sta_e->ea.octet);
			}
			return BCME_ERROR;
		}

		if (dir == DAR_RX) {
			/* enable telemetry collection for this STA */
			if (dar_e->attr_id == DAR_LATENCY_STATISTICS_ATTR) {
				qosmgmt_dar_telemetry_enable_for_sta(sta_e->ifname, &sta_e->ea,
						dar_e->report_granularity_bitmap);
			}
		} else {
			dar_e->dialog_token = dialog_token;
			dar_e->state = QOSMGMT_DAR_ADD_IN_PROGRESS;
		}
	} else if (request_type == DAR_REQ_TYPE_REMOVE) {
		qm_dar_dir_t dir = dar_e->dir;
		qosmgmt_dar_cancel_timer(qosmgmt, dar_e);

		/* free dar entry */
		qosmgmt_dar_entry_del(sta_e, dar_e);

		if (dir == DAR_RX && sta_e->dar_rx_count == 0) {
			ASSERT(qm_sta_list.dar_rx_sta_count > 0);
			qm_sta_list.dar_rx_sta_count--;
		} else if (dir == DAR_TX && sta_e->dar_tx_count == 0) {
			ASSERT(qm_sta_list.dar_tx_sta_count > 0);
			qm_sta_list.dar_tx_sta_count--;
		}

		if ((sta_e->dar_rx_list == NULL) && (sta_e->dar_tx_list == NULL)) {
			sta_e->sta_cap &= ~WL_QOSMGMT_DAR;
			ASSERT(qm_sta_list.dar_sta_count > 0);
			qm_sta_list.dar_sta_count--;

			/* Free station entry if sta_cap is zero */
			qosmgmt_free_sta_entry(sta_e->ea.octet);
		}
	}

	return BCME_OK;
}

static int
qosmgmt_update_dar_response_actframe(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	actframe_entry_t *af_entry, void *data, int datalen, dar_req_attr_t **req_attr,
	int *pattrs_len, qm_dar_dir_t *dir)
{
	dar_af_resp_t *dar_resp = NULL;
	qos_mgmt_ie_t *qos_mgmt_ie = NULL;
	dar_req_attr_t *dar_req_attr = NULL;
	dar_resp_attr_t *dar_resp_attr = NULL;
	char *ioctl_buf = NULL;
	int used_len;
	uint avail_len;
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	uint16 af_len = 0;
	uint16 ie_len = 0;
	int ret = BCME_OK;
	qm_dar_entry_t *dar_e = NULL;
	uint8 status_code = DOT11_SC_SUCCESS;

	ASSERT(af_entry->actframe_buflen >= WLC_IOCTL_SMLEN);
	ioctl_buf = (char *)af_entry->actframe_buf;
	avail_len = af_entry->actframe_buflen;
	bzero(ioctl_buf, af_entry->actframe_buflen);

	if (datalen < (int)(QOS_MGMT_IE_HDR_SIZE)) {
		ret = BCME_BADLEN;
		goto done;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)data;
	datalen -= QOS_MGMT_IE_HDR_SIZE;
	*pattrs_len = datalen;

	if (datalen < (int)(DAR_REQUEST_ATTR_SIZE)) {
		ret = BCME_BADLEN;
		goto done;
	}
	dar_req_attr = (dar_req_attr_t *)(qos_mgmt_ie + 1);

	/* sanity */
	if (qos_mgmt_ie->len < QOS_MGMT_IE_HDR_SIZE - TLV_HDR_LEN + sizeof(*dar_req_attr)) {
		ret = BCME_BADLEN;
		goto done;
	}

	if (avail_len < ((uint)strlen("actframe") + 1)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	strlcpy(ioctl_buf, "actframe", WLC_IOCTL_SMLEN);
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*af_params)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	avail_len -= OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	avail_len -= OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	if (avail_len < sizeof(*dar_resp)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	dar_resp = (dar_af_resp_t *)&action_frame->data[0];
	avail_len -= sizeof(*dar_resp);
	dar_resp->category = DOT11_ACTION_CAT_VSP;
	(void)memcpy_s(dar_resp->oui, sizeof(dar_resp->oui), WFA_OUI, WFA_OUI_LEN);
	dar_resp->oui_type = QOS_MGMT_AF_OUI_TYPE; /* OUI type: 1A */
	dar_resp->oui_subtype = DAR_AF_RESP_OUI_SUBTYPE; /* OUI subtype */
	af_len = DAR_RESP_AF_RESP_HDR_SIZE;

	if (avail_len < sizeof(*qos_mgmt_ie)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)(dar_resp + 1);
	avail_len -= sizeof(*qos_mgmt_ie);
	qos_mgmt_ie->id = DOT11_MNG_VS_ID;
	(void)memcpy_s(qos_mgmt_ie->oui, sizeof(qos_mgmt_ie->oui), WFA_OUI, WFA_OUI_LEN);
	qos_mgmt_ie->oui_type = QOS_MGMT_VSIE_OUI_TYPE;
	ie_len += 4u;
	af_len += QOS_MGMT_IE_HDR_SIZE;

	if (avail_len < sizeof(*dar_resp_attr)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	dar_resp_attr = (dar_resp_attr_t *)(qos_mgmt_ie + 1);
	avail_len -= sizeof(*dar_resp_attr);
	ie_len += DAR_RESP_ATTR_SIZE;
	af_len += DAR_RESP_ATTR_SIZE;
	dar_resp_attr->id = DAR_RESP_ATTR;
	dar_resp_attr->len = 2u;
	dar_resp_attr->request_id = dar_req_attr->request_id;

	dar_e = qosmgmt_dar_get_entry_by_id(sta_e, dar_req_attr->request_id, DAR_RX, FALSE);

	if (dar_req_attr->request_type == DAR_REQ_TYPE_ADD) {
		if (dar_e != NULL) {
			QOSMGMT_ERROR("STA["MACF"] request id %d is already active\n",
				ETHER_TO_MACF(sta_e->ea), dar_req_attr->request_id);
			ret = BCME_BADARG;
			status_code = DAR_RESP_ATTR_SC_REQ_DECLINED;
		} else if (dar_req_attr->measurement_duration == 0) {
			QOSMGMT_ERROR("STA["MACF"] measurement_duration is 0; mandatory field\n",
				ETHER_TO_MACF(sta_e->ea));
			ret = BCME_BADARG;
			status_code = DAR_RESP_ATTR_SC_REQ_DECLINED;
		} else if (sta_e->dar_rx_count == 0 &&
				qm_sta_list.dar_rx_sta_count >= QM_DAR_MAX_STA_ENTRIES) {
			QOSMGMT_ERROR("Max DAR RX STA entries (%u) reached.\n",
				QM_DAR_MAX_STA_ENTRIES);
			ret = BCME_NORESOURCE;
			status_code = DAR_RESP_ATTR_SC_REQ_DECLINED;
		} else if (sta_e->dar_rx_count >= QM_DAR_MAX_ENTRIES_PER_STA) {
			ret = BCME_NORESOURCE;
			status_code = DAR_RESP_ATTR_SC_REQ_DECLINED;
		} else if (datalen >= (int)(sizeof(*dar_req_attr) + DAR_RADIO_COUNTERS_ATTR_SIZE)) {
			/*
			 * Validate radio counters threshold combination.
			 * The Threshold bit (B6) is only meaningful for OCU (B1), MPDU (B2), and
			 * RTS (B3) - those are the only sub-fields that carry threshold values per
			 * the 802.11 spec. FCS (B4) and TPU (B0) have no threshold sub-field.
			 * Reject any ADD that sets B6 without any of B1/B2/B3.
			 */
			uint8 inner_attr_id = *((const uint8 *)(dar_req_attr + 1));

			if (inner_attr_id == DAR_RADIO_COUNTERS_STATISTICS_ATTR) {
				const dar_radio_counters_attr_t *radio_attr =
					(const dar_radio_counters_attr_t *)(dar_req_attr + 1);
				uint16 ppb = dtoh16(radio_attr->parameter_presence_bitmap);
				if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) &&
					!(ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_ALL)) {
					ret = BCME_UNSUPPORTED;
					status_code =
						DAR_RESP_ATTR_SC_REQUESTED_REPORT_NOT_SUPPORTED;
				}
			}
		}
	} else if (dar_req_attr->request_type == DAR_REQ_TYPE_REMOVE) {
		if (!dar_e) {
			dar_e = qosmgmt_dar_get_entry_by_id(sta_e, dar_req_attr->request_id,
				DAR_TX, FALSE);
			if (!dar_e) {
				/* Request ID not found, we will send an declined status */
				ret = BCME_NOTFOUND;
			} else {
				*dir = DAR_TX;
			}
		} else {
			*dir = DAR_RX;
		}

		if (ret == BCME_NOTFOUND) {
			/* Unknown Request ID for REMOVE */
			status_code = DAR_RESP_ATTR_SC_REQ_DECLINED;
			ret = BCME_OK;
		} else {
			/* WFA QoS Management spec -
			 * when AP receives DAR Request with Request Type subfield as 1 (REMOVE)
			 * DAR Response should go with Status Code SUCCESS (0)
			 */
			status_code = DOT11_SC_SUCCESS;
		}
	} else {
		/* DAR request type neither ADD nor REMOVE received, send status unknown */
		status_code = DOT11_SC_TCLAS_PROCESSING_TERMINATED;
	}

	dar_resp_attr->status_code = status_code;
	qos_mgmt_ie->len = ie_len;
	action_frame->len = htod16(af_len);

done:
	/* return the dar_req_attr to the caller */
	*req_attr = dar_req_attr;

	return ret;
}

/*
 * Allocate per-STA MPDU and RTS counter structs in the driver.
 * Called once immediately after a DAR accept (success) response is sent to the STA.
 *
 * When the first mpdu_stats / rts_stats iovar that carries a MAC-address filter
 * allocates wlc_mpdu_counters_t / wlc_rts_counters_t for that SCB inside the
 * driver.  Subsequent calls accumulate real traffic data.
 */
static void
qosmgmt_dar_init_fw_counters(qm_sta_entry_t *sta_e)
{
	qosmgmt_dar_radio_counters_t radio_ctrs;
	uint16 presence_bitmap =
		DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT |
		DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT;
	int ret;
	uint8 idx;

	bzero(&radio_ctrs, sizeof(radio_ctrs));
	for (idx = 0; idx < sta_e->num_links; idx++) {
		/* Allocate the memory for MPDU & RTS stats structure */
		ret = qosmgmt_dar_fetch_radio_counters(sta_e->link_ifname[idx],
			&sta_e->link_addr[idx], &radio_ctrs, presence_bitmap, idx);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("FW counter init failed for STA["MACF"] ret=%d\n",
					ETHER_TO_MACF(sta_e->ea), ret);
		} else {
			QOSMGMT_INFO("FW MPDU/RTS counters allocated for STA["MACF"]\n",
					ETHER_TO_MACF(sta_e->ea));
		}
	}
}

static int
qosmgmt_dar_send_response(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	void *data, int datalen, dar_req_attr_t **dar_req_attr, int *pattrs_len, qm_dar_dir_t *dir)
{
	actframe_entry_t *af_entry;
	bool dar_rejected = FALSE;
	int ret = BCME_OK;
	int send_ret = BCME_OK;

	/* allocate af entry for DAR resp actframe */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, sta_e->ea.octet, QOSMGMT_DAR);
	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		ret = BCME_NOMEM;
		goto done;
	}

	/* update DAR resp actframe buffer */
	ret = qosmgmt_update_dar_response_actframe(qosmgmt, sta_e, af_entry,
		data, datalen, dar_req_attr, pattrs_len, dir);
	if (ret == BCME_UNSUPPORTED) {
		/* Request rejected as unsupported (FCS/TPU + Threshold without OCU/MPDU/RTS) */
		QOSMGMT_INFO("STA["MACF"] DAR request %d rejected as unsupported\n",
			ETHER_TO_MACF(sta_e->ea), (*dar_req_attr)->request_id);
		dar_rejected = TRUE;
	} else if (ret == BCME_NOTFOUND) {
		/* Unknown Request ID for REMOVE */
		QOSMGMT_INFO("STA["MACF"] DAR request %d rejected as unknown request ID\n",
			ETHER_TO_MACF(sta_e->ea), (*dar_req_attr)->request_id);
		dar_rejected = TRUE;
	} else if (ret == BCME_BADARG) {
		/* Invalid parameters (e.g. measurement_duration = 0, duplicate request) */
		QOSMGMT_INFO("STA["MACF"] DAR request %d rejected due to invalid parameters\n",
			ETHER_TO_MACF(sta_e->ea), (*dar_req_attr)->request_id);
		dar_rejected = TRUE;
	} else if (ret == BCME_NORESOURCE) {
		/* Max DAR entries per STA reached */
		QOSMGMT_INFO("STA["MACF"] DAR request %d rejected as max entries reached\n",
			ETHER_TO_MACF(sta_e->ea), (*dar_req_attr)->request_id);
		dar_rejected = TRUE;
	} else if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to update DAR resp actframe, ret:%d\n", ret);
		qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
			(char *)&af_entry->stamac, af_entry->type);
		goto done;
	}

#ifdef NOT_USED
	/* dump all sta in the list of type DAR */
	qosmgmt_dump_actframe_list(qosmgmt, sta_e->ifname, QOSMGMT_DAR);
#endif /* NOT_USED */

	/* transmit DAR resp actframe */
	send_ret = qosmgmt_send_actionframe_entry(qosmgmt, af_entry);
	if (send_ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to send DAR resp actframe, ret:%d\n", send_ret);
		qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
			(char *)&af_entry->stamac, af_entry->type);
		ret = send_ret;
		goto done;
	}

	QOSMGMT_INFO("DAR resp actframe sent successfully (req id:%d)\n",
		(*dar_req_attr)->request_id);
	if (!dar_rejected && *dar_req_attr &&
		(*dar_req_attr)->request_type == DAR_REQ_TYPE_ADD) {
		/* DAR accepted - The first time allocates the required structure memory
		 * inside the driver; subsequent calls then accumulate live data.
		 */
		qosmgmt_dar_init_fw_counters(sta_e);
	}

	return ret;

done:
	QOSMGMT_ERROR("Failed to send DAR resp actframe, ret:%d\n", ret);
	return ret;
}

/* API to get the Hamming weight of a bitmap */
static uint8
qosmgmt_dar_get_hamming_weight(uint32 bitmap)
{
	uint8 count = 0u;

	while (bitmap) {
		bitmap = bitmap & (bitmap - 1u);
		count++;
	}
	return count;
}

static void
qosmgmt_dar_get_granularity_weight(qm_dar_entry_t *dar_e, uint8 *report, uint8 *link)
{
	uint8 report_weight = 1u;
	uint8 link_weight = 1u;

	if (dar_e->report_granularity != DAR_REPORT_GRANULARITY_AGG_AC) {
		report_weight = qosmgmt_dar_get_hamming_weight(dar_e->report_granularity_bitmap);
	}

	if (dar_e->link_granularity == DAR_LINK_GRANULARITY_LINK_LEVEL) {
		link_weight = qosmgmt_dar_get_hamming_weight(dar_e->link_granularity_bitmap);
	}

	if (report) {
		*report = report_weight;
	}
	if (link) {
		*link = link_weight;
	}
}

/* Fetch tx_umac_delay only from latency_stats and map to DAR latency format */
static int
qosmgmt_dar_fetch_telemetry_latency(char *ifname, qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, qosmgmt_dar_telemetry_latency_t *out)
{
	char iov_in_buf[WLC_IOCTL_MEDLEN];
	char resp_buf[WLC_IOCTL_MAXLEN];
	bcm_iov_buf_t *iov_buf;
	uint8 *pxtlv;
	uint16 buflen, buflen_start, iovlen;
	uint8 tid_mask;
	uint8 op = WL_LATENCY_OP_ADD;
	int ret;
	const bcm_iov_buf_t *resp;
	const uint8 *p, *end;

	uint8 lower_bound_latency_ms[WL_QOSMGMT_LATENCY_HIST_MAX_BINS];
	uint8 tid;
	uint8 report_weight;
	uint8 link_weight;
	uint8 num_bins = 0;
	uint8 i;
	uint32 max_delay_ms;
	bool triggered_mode;
	uint16 crossed_bitmap = 0u;
	bool tid_any_thresh = FALSE;

	if (!ifname || !sta_e || !dar_e || !out) {
		return BCME_BADARG;
	}

	bzero(out, sizeof(*out));
	bzero(lower_bound_latency_ms, sizeof(lower_bound_latency_ms));

	qosmgmt_dar_get_granularity_weight(dar_e, &report_weight, &link_weight);
	if (report_weight == 0) {
		return BCME_BADARG;
	}

	/* Check triggered DAR is enabled! */
	triggered_mode = QOSMGMT_DAR_THRESHOLD_ENAB(dar_e->parameter_presence_bitmap);
	if (triggered_mode) {
		for (tid = 0; tid < NUMPRIO; tid++) {
			if ((dar_e->report_granularity_bitmap & (1u << tid)) != 0u &&
				dar_e->latency_threshold_ms[tid] != 0u) {
				tid_any_thresh = TRUE;
				break;
			}
		}
		if (tid_any_thresh == 0u) {
			triggered_mode = FALSE;
		}
	}

	tid_mask = (uint8)(dar_e->report_granularity_bitmap & 0xFF);

	bzero(iov_in_buf, sizeof(iov_in_buf));
	iov_buf = (bcm_iov_buf_t *)iov_in_buf;
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = WL_QOSMGMT_CMD_LATENCY_STATS;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = (uint16)(sizeof(iov_in_buf) - sizeof(*iov_buf));

	/* MACADDR XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
		ETHER_ADDR_LEN, (const uint8 *)sta_e->ea.octet, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats GET: pack MACADDR failed ret=%d\n", ret);
		return ret;
	}

	/* TID MASK XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_TID_MASK,
		sizeof(tid_mask), &tid_mask, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats GET: pack TID_MASK failed ret=%d\n", ret);
		return ret;
	}

	/* OP XTLV */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_LATENCY_OP,
		sizeof(op), &op, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats GET: pack OP failed ret=%d\n", ret);
		return ret;
	}

	iov_buf->len = buflen_start - buflen;
	iovlen = (uint16)(sizeof(*iov_buf) + iov_buf->len);

	ret = wl_iovar_getbuf(ifname, "qosmgmt", iov_buf, iovlen,
		resp_buf, sizeof(resp_buf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("latency_stats GET failed ifname=%s mask=0x%x ret=%d\n",
			ifname, tid_mask, ret);
		return ret;
	}

	resp = (const bcm_iov_buf_t *)resp_buf;
	if (resp->id != WL_QOSMGMT_CMD_LATENCY_STATS) {
		QOSMGMT_ERROR("latency_stats GET resp id mismatch (got %u expected %u)\n",
			resp->id, WL_QOSMGMT_CMD_LATENCY_STATS);
		return BCME_ERROR;
	}

	p   = (const uint8 *)resp->data;
	end = p + resp->len;

	while (p + BCM_XTLV_HDR_SIZE <= end) {
		const bcm_xtlv_t *xtlv   = (const bcm_xtlv_t *)p;
		uint16 xtlv_type = ltoh16_ua(&xtlv->id);
		uint16 xtlv_len  = ltoh16_ua(&xtlv->len);
		int stride = bcm_xtlv_size_for_data(xtlv_len, BCM_XTLV_OPTION_ALIGN32);

		if (stride <= 0 || p + BCM_XTLV_HDR_SIZE + xtlv_len > end) {
			break; /* malformed or truncated entry */
		}

		if (xtlv_type == WL_QOSMGMT_XTLV_LATENCY_STATS &&
			xtlv_len >= sizeof(wl_latency_sta_stats_t)) {
			const wl_latency_sta_stats_t *stats =
				(const wl_latency_sta_stats_t *)xtlv->data;
			uint32 thres_ms;

			num_bins = stats->hist_cfg.num_bins;
			if (num_bins < WL_QOSMGMT_LATENCY_HIST_MIN_BINS) {
				return BCME_BADARG;
			}
			if (num_bins > WL_QOSMGMT_LATENCY_HIST_MAX_BINS) {
				num_bins = WL_QOSMGMT_LATENCY_HIST_MAX_BINS;
			}
			out->num_bins = num_bins;

			lower_bound_latency_ms[0] = 0u;
			for (i = 1u; i < num_bins; i++) {
				thres_ms = dtoh32(stats->hist_cfg.bounds[i - 1u]);
				lower_bound_latency_ms[i] = (uint8)(thres_ms > 255u ?
					255u : thres_ms);
			}

			for (tid = 0; tid < NUMPRIO; tid++) {
				if (!(stats->tid_mask & (1 << tid))) {
					continue;
				}

				/* Periodic scenario - update the stats */
				if (!triggered_mode) {
					for (i = 0; i < num_bins; i++) {
						out->lower_bound_ms[tid][i] = lower_bound_latency_ms[i];
						out->msdu_count[tid][i] = dtoh32(stats->tid[tid].hist[i]);
					}
					continue;
				}

				/* Triggered scenario - check and update the stats */
				if (dar_e->latency_threshold_ms[tid] == 0u) {
					continue;
				}

				max_delay_ms = dtoh32(stats->tid[tid].max);
				if (max_delay_ms >= dar_e->latency_threshold_ms[tid]) {
					crossed_bitmap |= (uint16)(1u << tid);
					for (i = 0; i < num_bins; i++) {
						out->lower_bound_ms[tid][i] = lower_bound_latency_ms[i];
						out->msdu_count[tid][i] = dtoh32(stats->tid[tid].hist[i]);
					}
					QOSMGMT_INFO("DAR triggered: TID%u max_delay_ms=%u "
						"thresh=%u include in report\n", tid,
						max_delay_ms, dar_e->latency_threshold_ms[tid]);
				}
			}
		}

		p += stride;
	}

	/* Triggered reports carry only TIDs that crossed threshold,
	 * Periodic report - full report_granularity_bitmap.
	 */
	if (triggered_mode) {
		if (crossed_bitmap == 0u) {
			QOSMGMT_INFO("DAR triggered: no TID crossed threshold, skip report\n");
			return BCME_NOTFOUND;
		}
		out->effective_report_bitmap = crossed_bitmap;
	} else {
		out->effective_report_bitmap = dar_e->report_granularity_bitmap;
	}

	return BCME_OK;
}

static int
qosmgmt_dar_fill_actframe_hdr(actframe_entry_t *af_entry, uint8 *pbody, uint plen,
	wl_action_frame_t **p_action_frame)
{
	wl_action_frame_t *action_frame;
	wl_af_params_t *af_params;
	char *ioctl_buf;
	uint used_len;

	ioctl_buf = (char *)af_entry->actframe_buf;

	strlcpy(ioctl_buf, "actframe", WLC_IOCTL_SMLEN);
	used_len = strlen(ioctl_buf) + 1;

	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	used_len += OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	used_len += OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	*p_action_frame = action_frame;

	return used_len;
}

static int
qosmgmt_dar_fill_dar_frame_hdr(uint8 *pbody, uint plen, uint8 subtype)
{
	dar_af_report_t *dar_report = (dar_af_report_t *)pbody;

	dar_report->category = DOT11_ACTION_CAT_VSP;
	(void)memcpy_s(dar_report->oui, sizeof(dar_report->oui), WFA_OUI, WFA_OUI_LEN);
	dar_report->oui_type = QOS_MGMT_AF_OUI_TYPE; /* OUI type: 1A */
	dar_report->oui_subtype = subtype;

	return DAR_REPORT_AF_HDR_SIZE;
}

static int
qosmgmt_dar_fill_qos_mgmt_hdr(uint8 *pbody, uint plen, qos_mgmt_ie_t **p_qos_mgmt_ie)
{
	qos_mgmt_ie_t *qos_mgmt_ie = (qos_mgmt_ie_t *)pbody;

	qos_mgmt_ie->id = DOT11_MNG_VS_ID;
	(void)memcpy_s(qos_mgmt_ie->oui, sizeof(qos_mgmt_ie->oui), WFA_OUI, WFA_OUI_LEN);
	qos_mgmt_ie->oui_type = QOS_MGMT_VSIE_OUI_TYPE;

	/* qos_mgmt_ie->len is updated later */
	*p_qos_mgmt_ie = qos_mgmt_ie;

	return BCME_OK;
}

static int
qosmgmt_dar_get_tsf_low32(char *ifname, uint32 *tsf_low32)
{
	uint32 *tsf_words;
	char buf[WLC_IOCTL_SMLEN];
	int ret;

	if (!ifname) {
		return BCME_BADARG;
	}

	ret = wl_iovar_getbuf(ifname, "tsf", NULL, 0, buf, sizeof(buf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("tsf iovar GET failed ifname=%s ret=%d\n", ifname, ret);
		return ret;
	}

	tsf_words = (uint32 *)buf;
	/* "wl -i <ifname> tsf" prints hi32 then low32; use low32 for report timestamp */
	*tsf_low32 = dtoh32(tsf_words[0]);

	return BCME_OK;
}

static int
qosmgmt_dar_build_report_attribute(uint8 *pbody, uint plen, qm_dar_entry_t *dar_e, char *ifname)
{
	dar_report_attr_t *dar_report_attr = (dar_report_attr_t *)pbody;
	uint32 tsf_low32 = 0u;
	int ret;

	dar_report_attr->id = DAR_REPORT_ATTR;
	dar_report_attr->len = DAR_REPORT_ATTR_SIZE - TLV_HDR_LEN;
	dar_report_attr->request_id = dar_e->request_id;

	/* Get the TSF from FW */
	ret = qosmgmt_dar_get_tsf_low32(ifname, &tsf_low32);
	if (ret != BCME_OK) {
		/* Keep report flowing even if TSF is temporarily unavailable. */
		tsf_low32 = 0u;
	}
	dar_report_attr->report_timestamp = tsf_low32;

	dar_report_attr->report_timestamp_linkid = 0u;
	dar_report_attr->report_measurement_duration = dar_e->measurement_duration;

	return DAR_REPORT_ATTR_SIZE;
}

static int
qosmgmt_dar_build_latency_stat_attribute(uint8 *pbody, uint plen,
	qm_dar_entry_t *dar_e, bool is_report,
	const qosmgmt_dar_telemetry_latency_t *telemetry)
{
	dar_latency_statistics_attr_t *dar_latency_attr = NULL;

	ASSERT(telemetry != NULL);
	uint8 presence_bitmap;
	uint8 report_type;
	uint8 report_granularity;
	uint16 report_granularity_bitmap;
	uint8 link_granularity;
	uint8 link_granularity_bitmap;

	uint8 num_entries = telemetry->num_bins;
	uint8 report_weight = 0u;
	uint8 link_weight = 0u;
	uint8 entry_size = 0u;
	dar_latency_statistics_entry_rt0_t *entry_type_0 = NULL;
	dar_latency_statistics_entry_rt1_t *entry_type_1 = NULL;
	uint16 statistics_list_len = 0u;
	uint8 i, j, k;

	uint8 buf[WL_BNL_MAX_BINS] = {0u};

	dar_latency_attr = (dar_latency_statistics_attr_t *)pbody;

	presence_bitmap = dar_e->parameter_presence_bitmap;
	report_type = dar_e->report_type;
	report_granularity = dar_e->report_granularity;
	report_granularity_bitmap = telemetry->effective_report_bitmap;
	link_granularity = dar_e->link_granularity;
	link_granularity_bitmap = dar_e->link_granularity_bitmap;

	QOSMGMT_TRACE("presence_bitmap=0x%x report_type=%d, "
		"report=%d report_bitmap=0x%02x link=%d "
		"link_bitmap=0x%01x\n", presence_bitmap, report_type,
		report_granularity, report_granularity_bitmap,
		link_granularity, link_granularity_bitmap);

	if (is_report == TRUE) {
		presence_bitmap |= DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_STATISTICS;
		presence_bitmap &= ~DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_THRESHOLD;
	} else {
		presence_bitmap &= ~DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_STATISTICS;
	}

	/* Fill DAR Latency attribute */
	dar_latency_attr->id = DAR_LATENCY_STATISTICS_ATTR;
	dar_latency_attr->parameter_presence_bitmap = presence_bitmap;
	dar_latency_attr->report_type = report_type;
	dar_latency_attr->report_granularity = report_granularity;
	dar_latency_attr->report_granularity_bitmap = report_granularity_bitmap;
	dar_latency_attr->link_granularity = link_granularity;
	dar_latency_attr->link_granularity_bitmap = link_granularity_bitmap;

	ASSERT(report_type == DAR_REPORT_TYPE_HISTOGRAM);
	qosmgmt_dar_get_granularity_weight(dar_e, &report_weight, &link_weight);

	if (report_type == DAR_REPORT_TYPE_HISTOGRAM) {
		entry_type_0 = (dar_latency_statistics_entry_rt0_t *)buf;
		entry_size = sizeof(*entry_type_0);
	} else if (report_type == DAR_REPORT_TYPE_PERCENTILE) {
		entry_type_1 = (dar_latency_statistics_entry_rt1_t*)buf;
		entry_size = sizeof(*entry_type_1);
	} else {
		ASSERT(FALSE);
	}

	statistics_list_len = (link_weight * report_weight * num_entries * entry_size) + 1u;
	dar_latency_attr->len += (DAR_LATENCY_STATISTICS_ATTR_SIZE - TLV_HDR_LEN);
	dar_latency_attr->len += statistics_list_len;

	pbody += DAR_LATENCY_STATISTICS_ATTR_SIZE;

	/* Number of entries fields */
	*pbody++ = num_entries;

	/* Forloop details:
	 * First - start with num_entries bins to dump in latency stats report
	 * Second - start with num of links, currently we are supporting MLD level
	 * Third - starts with TID[0-7] and update the dar report based on
	 * report_granularity_bitmap enabled bits.
	 */

	for (i = 0; i < num_entries; i++) {
		for (j = 0; j < link_weight; j++) {
			for (k = 0; k < NUMPRIO; k++) {
				if (!(report_granularity_bitmap & (1u << k))) {
					continue;
				}
				if (report_type == DAR_REPORT_TYPE_HISTOGRAM) {
					entry_type_0->lower_bound_latency =
						telemetry->lower_bound_ms[k][i];
					entry_type_0->msdu_count =
						htod32(telemetry->msdu_count[k][i]);
					memcpy_s(pbody, entry_size,
							entry_type_0, entry_size);
				} else {
					/* Percentile format - Currently won't support */
					entry_type_1->percentile = 10; /* percentile */
					entry_type_1->latency = 2; /* ms */
					memcpy_s(pbody, entry_size,
							entry_type_1, entry_size);
				}
				pbody += entry_size;
			}
		}
	}

	return DAR_LATENCY_STATISTICS_ATTR_SIZE + statistics_list_len;
}

/*
 * Fetch the "Last adjusted est. power" for a single interface via the
 * "txpwr_adj_est" iovar (same value shown by "wl curpower").
 * Returns the maximum adjusted estimated TX power across all RF cores,
 * converted from quarter-dBm to dBm, clamped to the DAR range 0-60 dBm.
 */
static int
qosmgmt_dar_fetch_tp_one(const char *ifname, uint8 *tp_dBm)
{
	char buf[WLC_IOCTL_MEDLEN];
	txpwr_adj_est_t *adj_est;
	int8 max_qdbm;
	uint8 i;
	int ret, dBm;

	bzero(buf, sizeof(buf));
	ret = wl_iovar_getbuf((char *)ifname, "txpwr_adj_est", NULL, 0,
		buf, sizeof(buf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("txpwr_adj_est GET failed ifname=%s ret=%d\n", ifname, ret);
		return ret;
	}

	adj_est = (txpwr_adj_est_t *)buf;

	if (adj_est->version != TXPWR_ADJ_EST_VERSION) {
		QOSMGMT_ERROR("txpwr_adj_est version mismatch: got %d expected %d ifname=%s\n",
			adj_est->version, TXPWR_ADJ_EST_VERSION, ifname);
		return BCME_VERSION;
	}

	/* max "Last adjusted est. power" across all RF cores (in quarter dBm unit) */
	max_qdbm = adj_est->estpwr[0];

	for (i = 1u; i < adj_est->rf_cores && i < WL_STA_ANT_MAX; i++) {
		if (adj_est->estpwr[i] > max_qdbm) {
			max_qdbm = adj_est->estpwr[i];
		}
	}

	/* Convert qdBm to dBm; clamp to DAR range 0-60 */

	dBm = (int)max_qdbm / 4;
	dBm = (dBm < 0) ? 0: dBm;
	dBm = (dBm > 60) ? 60: dBm;
	*tp_dBm = (uint8)dBm;

	return BCME_OK;
}

/*
 * Fetch TX Power values for all requested links and store them in out->tp_val[].
 * Device-level (tp_link_granularity == 0): reads from the primary ifname,
 * stores in out->tp_val[0].
 * Link-level: reads from each set bit in tp_link_granularity_bitmap and
 * stores in out->tp_val[link].
 */
static int
qosmgmt_dar_fetch_tp_counters(qm_sta_entry_t *sta_e, qm_dar_entry_t *dar_e,
	qosmgmt_dar_radio_counters_t *out)
{
	uint8 link;
	int ret;

	if (dar_e->tp_link_granularity == 0u || sta_e->num_links == 0u) {
		if (sta_e->ifname[0] == '\0') {
			QOSMGMT_ERROR("TP fetch: no primary ifname for "MACF"\n",
				ETHER_TO_MACF(sta_e->ea));
			return BCME_BADARG;
		}
		ret = qosmgmt_dar_fetch_tp_one(sta_e->ifname, &out->tp_val[0]);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("TP fetch failed ifname=%s for "MACF" ret=%d\n",
				sta_e->ifname, ETHER_TO_MACF(sta_e->ea), ret);
			return ret;
		}
	} else {
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->tp_link_granularity_bitmap & (1u << link))) {
				continue;
			}
			if (link >= sta_e->num_links ||
				sta_e->link_ifname[link][0] == '\0') {
				QOSMGMT_ERROR("TP fetch: link%u no valid ifname for "MACF"\n",
					link, ETHER_TO_MACF(sta_e->ea));
				continue;
			}
			ret = qosmgmt_dar_fetch_tp_one(sta_e->link_ifname[link],
				&out->tp_val[link]);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("TP fetch failed link%u ifname=%s"
					" for "MACF" ret=%d\n", link,
					sta_e->link_ifname[link],
					ETHER_TO_MACF(sta_e->ea), ret);
			}
		}
	}

	return BCME_OK;
}

/*
 * Fetch the FCS failure count for a single interface via the "counters" iovar.
 * rxbadfcs lives in the MACSTAT XTLVs (hardware MAC counter), not in wl_cnt_wlc_t.
 */
static int
qosmgmt_dar_fetch_fcs_one(const char *ifname, uint32 *fcs_count)
{
	char cntbuf[WLC_IOCTL_MEDLEN];
	wl_cnt_info_t *cntinfo;
	const wl_cnt_ge40mcst_v1_t *ge40_cnt;
	int ret;

	bzero(cntbuf, sizeof(cntbuf));
	ret = wl_iovar_getbuf((char *)ifname, "counters", NULL, 0, cntbuf, sizeof(cntbuf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("counters GET failed ifname=%s ret=%d\n", ifname, ret);
		return ret;
	}

	cntinfo = (wl_cnt_info_t *)cntbuf;
	cntinfo->version = dtoh16(cntinfo->version);
	cntinfo->datalen = dtoh16(cntinfo->datalen);

	/* corerev >= 40 MACSTAT (most modern Broadcom AP platforms) */
	ge40_cnt = (const wl_cnt_ge40mcst_v1_t *)bcm_get_data_from_xtlv_buf(cntinfo->data,
		cntinfo->datalen, WL_CNT_XTLV_GE40_UCODE_V1, NULL, BCM_XTLV_OPTION_ALIGN32);
	if (ge40_cnt != NULL) {
		*fcs_count = dtoh32(ge40_cnt->rxbadfcs);
		return BCME_OK;
	}

	QOSMGMT_ERROR("counters: MACSTAT xtlv not found ifname=%s\n", ifname);
	return BCME_ERROR;
}

/*
 * Fetch FCS failure counts for all requested links and store them in out->fcs_fail[].
 * Device-level (fcs_link_granularity == 0): reads from the primary ifname,
 * stores in out->fcs_fail[0].
 * Link-level: reads from each set bit in fcs_link_granularity_bitmap and
 * stores in out->fcs_fail[link].
 */
static int
qosmgmt_dar_fetch_fcs_counters(qm_sta_entry_t *sta_e, qm_dar_entry_t *dar_e,
	qosmgmt_dar_radio_counters_t *out)
{
	uint8 link;
	int ret;

	if (dar_e->fcs_link_granularity == 0u || sta_e->num_links == 0u) {
		if (sta_e->ifname[0] == '\0') {
			QOSMGMT_ERROR("FCS fetch: no primary ifname for "MACF"\n",
				ETHER_TO_MACF(sta_e->ea));
			return BCME_BADARG;
		}
		ret = qosmgmt_dar_fetch_fcs_one(sta_e->ifname, &out->fcs_fail[0]);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("FCS fetch failed ifname=%s for "MACF" ret=%d\n",
				sta_e->ifname, ETHER_TO_MACF(sta_e->ea), ret);
			return ret;
		}
	} else {
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->fcs_link_granularity_bitmap & (1u << link))) {
				continue;
			}
			if (link >= sta_e->num_links ||
				sta_e->link_ifname[link][0] == '\0') {
				QOSMGMT_ERROR("FCS fetch: link%u no valid ifname"
					" for "MACF"\n", link,
					ETHER_TO_MACF(sta_e->ea));
				continue;
			}
			ret = qosmgmt_dar_fetch_fcs_one(sta_e->link_ifname[link],
				&out->fcs_fail[link]);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("FCS fetch failed link%u ifname=%s"
					" for "MACF" ret=%d\n", link,
					sta_e->link_ifname[link],
					ETHER_TO_MACF(sta_e->ea), ret);
			}
		}
	}

	return BCME_OK;
}

/*
 * Fetch live MPDU and/or RTS driver counters for a single STA.
 * Only iovars whose corresponding presence bit (bit 2 = MPDU, bit 3 = RTS)
 * is set in @presence_bitmap are issued; the rest are skipped.
 */
static int
qosmgmt_dar_fetch_radio_counters(char *ifname, const struct ether_addr *ea,
	qosmgmt_dar_radio_counters_t *out, uint16 presence_bitmap, uint8 link_idx)
{
	char iov_in_buf[WLC_IOCTL_SMLEN];
	char resp_buf[WLC_IOCTL_SMLEN];
	bcm_iov_buf_t *iov_buf;
	const bcm_iov_buf_t *resp;
	uint8 *pxtlv;
	uint16 buflen, buflen_start, iovlen;
	uint8 noreset = 0;
	int c, ret = BCME_OK;

	QOSMGMT_TRACE("DAR radio fetch: ifname=%s ea="MACF"\n",
		ifname, ETHER_TO_MACF(*ea));

	for (c = 0; c < (int)ARRAYSIZE(dar_radio_cmds); c++) {
		const uint8 *p, *end;

		/* Skip iovars not requested by the DAR presence bitmap */
		if (dar_radio_cmds[c] == WL_QOSMGMT_CMD_MPDU_STATS &&
		    !(presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT)) {
			continue;
		}
		if (dar_radio_cmds[c] == WL_QOSMGMT_CMD_RTS_STATS &&
		    !(presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT)) {
			continue;
		}

		/* Build the bcm_iov_buf_t input */
		bzero(iov_in_buf, sizeof(iov_in_buf));
		iov_buf = (bcm_iov_buf_t *)iov_in_buf;
		iov_buf->version = WL_QOSMGMT_IOV_VERSION;
		iov_buf->id = dar_radio_cmds[c];

		pxtlv = (uint8 *)&iov_buf->data[0];
		buflen = buflen_start =
			(uint16)(sizeof(iov_in_buf) - sizeof(*iov_buf));

		/* NORESET XTLV - always first */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_NORESET,
			sizeof(noreset), &noreset, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("DAR radio: pack NORESET failed ret=%d\n", ret);
			goto done;
		}

		/* MACADDR XTLV - filter to this STA */
		ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_MACADDR,
			ETHER_ADDR_LEN, (const uint8 *)ea, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("DAR radio: pack MACADDR failed ret=%d\n", ret);
			goto done;
		}

		iov_buf->len = buflen_start - buflen;
		iovlen = (uint16)(sizeof(*iov_buf) + iov_buf->len);

		ret = wl_iovar_getbuf(ifname, "qosmgmt", iov_buf, iovlen,
			resp_buf, sizeof(resp_buf));
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("DAR radio: qosmgmt %s GET failed "
				"ifname=%s ea="MACF" ret=%d\n",
				dar_radio_cmd_name[c], ifname, ETHER_TO_MACF(*ea), ret);
			goto done;
		}

		resp = (const bcm_iov_buf_t *)resp_buf;

		/* Validate response command ID matches what we requested. */
		if (resp->id != dar_radio_cmds[c]) {
			QOSMGMT_ERROR("DAR radio: qosmgmt %s resp id mismatch "
				"(got %u expected %u)\n",
				dar_radio_cmd_name[c], resp->id, dar_radio_cmds[c]);
			ret = BCME_ERROR;
			goto done;
		}

		p   = (const uint8 *)resp->data;
		end = p + resp->len;

		while (p + BCM_XTLV_HDR_SIZE <= end) {
			const bcm_xtlv_t *xtlv   = (const bcm_xtlv_t *)p;
			uint16 xtlv_type = ltoh16_ua(&xtlv->id);
			uint16 xtlv_len  = ltoh16_ua(&xtlv->len);
			int stride = bcm_xtlv_size_for_data(xtlv_len, BCM_XTLV_OPTION_ALIGN32);

			if (stride <= 0 || p + BCM_XTLV_HDR_SIZE + xtlv_len > end) {
				break; /* malformed or truncated entry */
			}

			if (xtlv_type == WL_QOSMGMT_XTLV_MPDU_STATS &&
				xtlv_len >= sizeof(wl_qosmgmt_mpdu_stats_t)) {
				const wl_qosmgmt_mpdu_stats_t *s =
					(const wl_qosmgmt_mpdu_stats_t *)xtlv->data;
				uint8 tid = s->tid;

				if (tid < NUMPRIO) {
					out->mpdu_success[link_idx][tid] = dtoh32(s->mpdu_success);
					out->mpdu_fail[link_idx][tid]    = dtoh32(s->mpdu_fail);
				}
			} else if (xtlv_type == WL_QOSMGMT_XTLV_RTS_STATS &&
					xtlv_len >= sizeof(wl_qosmgmt_rts_stats_t)) {
				const wl_qosmgmt_rts_stats_t *s =
					(const wl_qosmgmt_rts_stats_t *)xtlv->data;

				uint8 tid = s->tid;
				if (tid < NUMPRIO) {
					out->rts_success[link_idx][tid] = dtoh32(s->rts_success);
					out->rts_fail[link_idx][tid]    = dtoh32(s->rts_fail);
				}
			}

			p += stride;
		}
	}

done:
	return ret;
}

/*
 * Build the Observed Channel Utilization Fraction sub-field into @dp.
 *
 *   - Device-level or non-MLO STA: single value from sta_e->ifname.
 *   - MLO link-level: one value per set bit in ocu_link_granularity_bitmap,
 *     fetched from the corresponding sta_e->link_ifname[].
 *
 * Returns the total number of bytes written (header + list).
 */

/*
 * Fetch OCU values for all requested links and store them in out->ocu_val[].
 * Device-level (ocu_link_granularity == 0): reads from the primary ifname
 * and stores in out->ocu_val[0].
 * Link-level: reads from each set bit in ocu_link_granularity_bitmap and
 * stores in out->ocu_val[link].
 */
static int
qosmgmt_dar_fetch_ocu_counters(qm_sta_entry_t *sta_e, qm_dar_entry_t *dar_e,
	qosmgmt_dar_radio_counters_t *out)
{
	uint8 link;
	int ret;

	bzero(out->ocu_val, sizeof(out->ocu_val));

	if (dar_e->ocu_link_granularity == 0u || sta_e->num_links == 0u) {
		if (sta_e->ifname[0] == '\0') {
			QOSMGMT_ERROR("OCU fetch: no primary ifname for "MACF"\n",
				ETHER_TO_MACF(sta_e->ea));
			return BCME_BADARG;
		}
		ret = qosmgmt_dar_fetch_ocu(sta_e->ifname, &out->ocu_val[0]);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("OCU fetch failed ifname=%s for "MACF
				" ret=%d\n", sta_e->ifname,
				ETHER_TO_MACF(sta_e->ea), ret);
			return ret;
		}
	} else {
		/* MLO link-level: one OCU per set bit in the bitmap */
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->ocu_link_granularity_bitmap & (1u << link))) {
				continue;
			}
			if (link >= sta_e->num_links ||
				sta_e->link_ifname[link][0] == '\0') {
				QOSMGMT_ERROR("OCU fetch: link%u no valid ifname"
					" for "MACF"\n", link,
					ETHER_TO_MACF(sta_e->ea));
				continue;
			}
			ret = qosmgmt_dar_fetch_ocu(sta_e->link_ifname[link],
				&out->ocu_val[link]);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("OCU fetch failed link%u ifname=%s"
					" for "MACF" ret=%d\n", link,
					sta_e->link_ifname[link],
					ETHER_TO_MACF(sta_e->ea), ret);
			}
		}
	}

	return BCME_OK;
}

static int
qosmgmt_dar_build_ocu_subfield(uint8 *dp, qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, uint8 n_ocu_links,
	const qosmgmt_dar_radio_counters_t *radio_cnts)
{
	observed_channel_utilization_fraction_t *ocu_hdr;
	uint8 *ocu_list;
	uint8 link;

	if (!dp || !sta_e || !dar_e || n_ocu_links == 0u || !radio_cnts) {
		QOSMGMT_ERROR("OCU subfield: invalid args\n");
		return 0;
	}

	ocu_hdr = (observed_channel_utilization_fraction_t *)dp;
	ocu_hdr->link_granularity = dar_e->ocu_link_granularity;
	ocu_hdr->link_granularity_bitmap = dar_e->ocu_link_granularity_bitmap;
	ocu_list = dp + OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE;

	/* Use the pre-fetched OCU snapshot from radio_cnts */
	if (dar_e->ocu_link_granularity == 0u || sta_e->num_links == 0u) {
		*ocu_list = radio_cnts->ocu_val[0];
	} else {
		for (link = 0u; link < MAX_MLO_LINKS; link++) {
			if (!(dar_e->ocu_link_granularity_bitmap & (1u << link))) {
				continue;
			}
			*ocu_list++ = radio_cnts->ocu_val[link];
		}
	}

	return (int)(OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE + n_ocu_links);
}

/*
 * Build DAR Radio Counters attribute for a DAR Report frame.
 * Builds whichever sub-fields are indicated by the stored presence bitmap:
 *   Bit1 - Observed Channel Utilization Fraction
 *   Bit2 - MPDU Count Statistics
 *   Bit3 - RTS Statistics
 * Threshold evaluation has already been done by the caller before reaching here.
 */
static int
qosmgmt_dar_build_radio_counters_attribute(uint8 *pbody, uint plen, qm_dar_entry_t *dar_e,
	const qosmgmt_dar_radio_counters_t *radio_cnts)
{
	dar_radio_counters_attr_t *radio_attr = (dar_radio_counters_attr_t *)pbody;
	uint16 presence_bitmap;
	uint8 *dp;
	uint16 data_len = 0;
	uint8 n_gran, n_links, n_entries;
	uint8 n_ocu_links;
	uint required = 0;
	qm_sta_entry_t *sta_e = dar_e->sta_e;

	presence_bitmap = dar_e->radio_parameter_presence_bitmap;
	if (!presence_bitmap) {
		return BCME_OK;
	}

	radio_attr->id = DAR_RADIO_COUNTERS_STATISTICS_ATTR;
	/*
	 * In a DAR Report frame the presence bitmap follows report semantics:
	 *   Bit6 (Threshold)  - request-only; must NOT be set in a report.
	 *   Bit7 (List Field) - report-only; indicates list data follows.
	 * Clear Bit6 and set Bit7 before writing to the wire frame.
	 */
	presence_bitmap &= (uint16)~DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD;
	presence_bitmap |= DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_LIST_FIELD;
	radio_attr->parameter_presence_bitmap = htod16(presence_bitmap);

	dp = radio_attr->data;

	/*
	 * Number of list entries = n_gran x n_links, derived from the stored
	 * request granularity.
	 */
	n_gran =  (uint8)bcm_bitcount((uint8 *)&dar_e->report_granularity_bitmap,
			sizeof(dar_e->report_granularity_bitmap));
	n_links = (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ?
		1u : (uint8)bcm_bitcount((uint8 *)&dar_e->link_granularity_bitmap,
			sizeof(dar_e->link_granularity_bitmap));
	n_entries = n_gran * n_links;

	/*
	 * Legacy/single-link STAs - Treat them as device-level.
	 * Multi-link STA's use the link_granularity_bitmap field.
	 */
	n_ocu_links = (dar_e->ocu_link_granularity == 0u || sta_e->num_links == 0u) ? 1u :
		(uint8)qosmgmt_dar_get_hamming_weight(dar_e->ocu_link_granularity_bitmap);

	uint8 n_tp_links = (dar_e->tp_link_granularity == 0u || sta_e->num_links == 0u)
				? 1u : (uint8)qosmgmt_dar_get_hamming_weight(
				dar_e->tp_link_granularity_bitmap);
	uint8 n_fcs_links = (dar_e->fcs_link_granularity == 0u || sta_e->num_links == 0u)
				? 1u : (uint8)qosmgmt_dar_get_hamming_weight(
				dar_e->fcs_link_granularity_bitmap);

	required = DAR_RADIO_COUNTERS_ATTR_SIZE;
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
		required += REPORT_TRANSMIT_POWER_SIZE + n_tp_links;
	}
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
		required += OBSERVED_CHANNEL_UTILIZATION_FRACTION_SIZE + n_ocu_links;
	}
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
		required += MPDU_COUNT_STATISTICS_SIZE +
			n_entries * (uint)sizeof(mpdu_count_statistics_info_subfield_t) +
			n_gran * (uint)sizeof(mpdu_dropped_count_stats_t);
	}
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
		required += RTS_STATISTICS_SIZE +
			n_entries * (uint)sizeof(rts_statistics_info_subfield_t);
	}
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
		required += FCS_FAILURE_STATISTICS_SIZE +
			n_fcs_links * FCS_FAILURE_COUNT_SUBFIELD_SIZE;
	}
	if (required > plen) {
		QOSMGMT_ERROR("radio_counters attr size %u exceeds buffer %u"
				" (n_gran=%u n_links=%u n_ocu=%u n_tp=%u n_fcs=%u)\n",
				required, plen, n_gran, n_links, n_ocu_links,
				n_tp_links, n_fcs_links);
		return BCME_ERROR;
	}

	/* Transmit Power sub-field (presence bit 0) - first in wire order */
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
		report_transmit_power_t *tp_hdr = (report_transmit_power_t *)dp;
		uint8 *tp_list;
		uint8 n_tp_links = (dar_e->tp_link_granularity == 0u || sta_e->num_links == 0u)
			? 1u : (uint8)qosmgmt_dar_get_hamming_weight(
				dar_e->tp_link_granularity_bitmap);
		uint8 link;

		tp_hdr->link_granularity = dar_e->tp_link_granularity;
		tp_hdr->link_granularity_bitmap = dar_e->tp_link_granularity_bitmap;
		tp_list = dp + REPORT_TRANSMIT_POWER_SIZE;

		if (dar_e->tp_link_granularity == 0u || sta_e->num_links == 0u) {
			*tp_list = radio_cnts->tp_val[0];
		} else {
			uint8 idx = 0u;
			for (link = 0u; link < MAX_MLO_LINKS; link++) {
				if (!(dar_e->tp_link_granularity_bitmap & (1u << link))) {
					continue;
				}
				if (idx < n_tp_links) {
					tp_list[idx++] = radio_cnts->tp_val[link];
				}
			}
		}

		dp += REPORT_TRANSMIT_POWER_SIZE + n_tp_links;
		data_len += REPORT_TRANSMIT_POWER_SIZE + n_tp_links;
	}

	/* Observed Channel Utilization Fraction sub-field (presence bit 1) */
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
		int ocu_len = qosmgmt_dar_build_ocu_subfield(dp, sta_e, dar_e, n_ocu_links,
			radio_cnts);

		dp += ocu_len;
		data_len += ocu_len;
	}

	/* MPDU Count Statistics sub-field (presence bit 2) */
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
		mpdu_count_statistics_t *mpdu = (mpdu_count_statistics_t *)dp;
		mpdu_count_statistics_info_subfield_t *mpdu_info;
		mpdu_dropped_count_stats_t *mpdu_dropped_info;
		uint16 list_len = n_entries * (uint16)sizeof(*mpdu_info) +
					n_gran * (uint)sizeof(*mpdu_dropped_info);
		uint8 tid;

		mpdu->report_granularity = dar_e->report_granularity;
		mpdu->report_granularity_bitmap = htod16(dar_e->report_granularity_bitmap);
		mpdu->link_granularity = dar_e->link_granularity;
		mpdu->link_granularity_bitmap = dar_e->link_granularity_bitmap;

		mpdu_dropped_info = (mpdu_dropped_count_stats_t *)mpdu->data;

		if (dar_e->report_granularity == DAR_REPORT_GRANULARITY_TID) {
			uint8 drop_idx = 0;
			for (tid = 0; tid < NUMPRIO; tid++) {
				if (!(dar_e->report_granularity_bitmap & (1u << tid))) {
					continue;
				}
				mpdu_dropped_info[drop_idx].mpdu_dropped_count =
					htod32(radio_cnts->mpdu_fail[0][tid]);
				drop_idx++;
			}
			mpdu_info = (mpdu_count_statistics_info_subfield_t *)
				(mpdu->data + n_gran * sizeof(*mpdu_dropped_info));
			if (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) {
				/* Device level: one entry per requested TID, cumulated
				 * across all links.
				 */
				uint8 mpdu_idx = 0;
				for (tid = 0u; tid < NUMPRIO; tid++) {
					if (!(dar_e->report_granularity_bitmap & (1u << tid))) {
						continue;
					}
					qosmgmt_dar_build_mpdu_device_entries(&mpdu_info[mpdu_idx],
						radio_cnts, tid, sta_e->num_links);
					mpdu_idx++;
				}
			} else {
				/* Per-link: mpdu_info[] packed densely, n_gran
				 * entries per selected link.
				 */
				qosmgmt_dar_build_mpdu_per_link_entries(mpdu_info,
					radio_cnts, dar_e);
			}
		}

		dp += MPDU_COUNT_STATISTICS_SIZE + list_len;
		data_len += MPDU_COUNT_STATISTICS_SIZE + list_len;
	}

	/* RTS Statistics sub-field (presence bit 3) */
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
		rts_statistics_t *rts = (rts_statistics_t *)dp;
		rts_statistics_info_subfield_t *rts_info;
		uint16 list_len = n_entries * (uint16)sizeof(*rts_info);
		uint8 tid;

		rts->report_granularity = dar_e->report_granularity;
		rts->report_granularity_bitmap = htod16(dar_e->report_granularity_bitmap);
		rts->link_granularity = dar_e->link_granularity;
		rts->link_granularity_bitmap = dar_e->link_granularity_bitmap;

		rts_info = (rts_statistics_info_subfield_t *)rts->data;
		if (dar_e->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) {
			/* Device level: one entry per requested TID, cumulated
			 * across all links.
			 */
			uint8 rts_idx = 0;
			for (tid = 0u; tid < NUMPRIO; tid++) {
				if (!(dar_e->report_granularity_bitmap & (1u << tid))) {
					continue;
				}
				qosmgmt_dar_build_rts_device_entries(&rts_info[rts_idx], radio_cnts,
					tid, sta_e->num_links);
				rts_idx++;
			}
		} else {
			/* Per-link: rts_info[] packed densely, n_gran
			 * entries per selected link.
			 */
			qosmgmt_dar_build_rts_per_link_entries(rts_info, radio_cnts, dar_e);
		}

		dp += RTS_STATISTICS_SIZE + list_len;
		data_len += RTS_STATISTICS_SIZE + list_len;
	}

	/* FCS Failure Statistics sub-field (presence bit 4) */
	if (presence_bitmap & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
		fcs_failure_statistics_t *fcs = (fcs_failure_statistics_t *)dp;
		fcs_failure_count_subfield_t *fcs_info;
		uint8 n_fcs_links = (dar_e->fcs_link_granularity == 0u || sta_e->num_links == 0u)
			? 1u : (uint8)qosmgmt_dar_get_hamming_weight(
				dar_e->fcs_link_granularity_bitmap);
		uint16 list_len = n_fcs_links * FCS_FAILURE_COUNT_SUBFIELD_SIZE;
		uint8 link;
		uint8 entry_idx = 0u;

		fcs->link_granularity = dar_e->fcs_link_granularity;
		fcs->link_granularity_bitmap = dar_e->fcs_link_granularity_bitmap;

		fcs_info = (fcs_failure_count_subfield_t *)fcs->fcs_failure_list;

		if (dar_e->fcs_link_granularity == 0u || sta_e->num_links == 0u) {
			fcs_info[0].fcs_failure_count = htod32(radio_cnts->fcs_fail[0]);
		} else {
			for (link = 0u; link < MAX_MLO_LINKS; link++) {
				if (!(dar_e->fcs_link_granularity_bitmap & (1u << link))) {
					continue;
				}
				if (entry_idx >= n_fcs_links) {
					break;
				}
				fcs_info[entry_idx].fcs_failure_count =
					htod32(radio_cnts->fcs_fail[link]);
				entry_idx++;
			}
		}

		dp += FCS_FAILURE_STATISTICS_SIZE + list_len;
		data_len += FCS_FAILURE_STATISTICS_SIZE + list_len;
	}

	/* len = bytes after the TLV (id+len) header fields */
	radio_attr->len = (uint8)((DAR_RADIO_COUNTERS_ATTR_SIZE - TLV_HDR_LEN) + data_len);

	return (int)(DAR_RADIO_COUNTERS_ATTR_SIZE + data_len);
}

static int
qosmgmt_dar_build_control_plane_evts_attribute(uint8 *pbody, uint plen)
{
	return 0;
}

static int
qosmgmt_dar_build_report_data_attributes(uint8 *pbody, uint plen,
	qm_dar_entry_t *dar_e, uint8 attr_id, bool is_report,
	const qosmgmt_dar_telemetry_latency_t *telemetry,
	const qosmgmt_dar_radio_counters_t *radio_cnts)
{
	int used_len = 0;

	switch (attr_id) {
		case DAR_LATENCY_STATISTICS_ATTR:
			used_len = qosmgmt_dar_build_latency_stat_attribute(pbody, plen,
				dar_e, is_report, telemetry);
			break;
		case DAR_RADIO_COUNTERS_STATISTICS_ATTR:
			used_len = qosmgmt_dar_build_radio_counters_attribute(pbody, plen,
				dar_e, radio_cnts);
			break;
		case DAR_CONTROL_PLANE_EVENTS_ATTR:
			used_len = qosmgmt_dar_build_control_plane_evts_attribute(pbody, plen);
			break;
		default:
			used_len = 0;
			ASSERT(FALSE);
			break;
	}

	return used_len;
}

/*
 * Rebuilds the attribute into a fragmented format.
 * If buf is NULL, only calculates the length of the buffer required for rewriting.
 *
 * @param[in]  attr_id   Attribute ID.
 * @param[in]  data      Pointer to the original attribute data.
 * @param[in]  data_len  Length of the original attribute.
 * @param[in]  buf       Pointer to the buffer where the fragmented data will be written.
 * @param[in]  buf_len   Pointer to the length of the buffer to be filled or calculated.
 *
 * @return: BCME_OK or error
 */
static int
qosmgmt_dar_fragmentize_attr(uint8 attr_id, const void *data, uint data_len,
	uint8 *buf, uint16 *buf_len)
{
	bool is_write = (buf != NULL);
	uint8 *ie_data = NULL;
	uint ie_len = 0;
	uint8 num_frags = 0, last_frag_size = 0;
	int err = BCME_OK;

	if (data_len > BCM_TLV_MAX_DATA_SIZE) {
		last_frag_size = (data_len) % BCM_TLV_MAX_DATA_SIZE;
		if (last_frag_size == 0) {
			last_frag_size = BCM_TLV_MAX_DATA_SIZE;
		}
		num_frags = CEIL(data_len, BCM_TLV_MAX_DATA_SIZE);
	} else {
		last_frag_size = data_len;
		num_frags = 1u;
	}
	ie_len = data_len + num_frags * BCM_TLV_HDR_SIZE;

	if (is_write) {
		uint16 len_to_copy = (num_frags > 1u) ? (uint16)(BCM_TLV_MAX_DATA_SIZE) :
			data_len;
		uint16 copied_len = 0;
		if (ie_len > *buf_len) {
			err = BCME_BUFTOOSHORT;
			goto done;
		}
		ie_data = bcm_write_tlv(attr_id, data, len_to_copy, buf);
		while (num_frags > 1u) {
			copied_len += len_to_copy;
			len_to_copy = (num_frags > 2u) ? BCM_TLV_MAX_DATA_SIZE : last_frag_size;
			ie_data = bcm_write_tlv(DAR_FRAGMENT_ATTR,
				(const uint8 *)data + copied_len,
				len_to_copy, ie_data);
			num_frags --;
		}
	}
done:
	*buf_len = ie_len;
	return err;
}

static int
qosmgmt_dar_build_report(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e, actframe_entry_t *af_entry,
	const qosmgmt_dar_telemetry_latency_t *telemetry,
	const qosmgmt_dar_radio_counters_t *radio_cnts)
{
	wl_action_frame_t *action_frame;
	qos_mgmt_ie_t *qos_mgmt_ie = NULL;
	uint8 *pbody = NULL;
	uint plen;
	int used_len = 0;
	uint16 af_len = 0;
	uint8 attr_buf[QOSMGMT_BUFSIZE_1K] = {0};
	uint8 qos_mgmt_ie_buf[QOSMGMT_BUFSIZE_1K] = {0};
	uint8 *ie_buf = NULL;
	uint ie_len;
	uint16 frag_attr_len = 0;
	int ret;

	ASSERT(af_entry->actframe_buflen >= WLC_IOCTL_SMLEN);
	pbody = (uint8 *)af_entry->actframe_buf;
	plen = af_entry->actframe_buflen;

	used_len = qosmgmt_dar_fill_actframe_hdr(af_entry, pbody, plen, &action_frame);
	pbody += used_len;
	plen -= used_len;

	/* Fill DAR report action frame */
	/* Header */
	used_len = qosmgmt_dar_fill_dar_frame_hdr(pbody, plen, DAR_AF_REPORT_OUI_SUBTYPE);
	pbody += used_len;
	af_len = used_len;
	plen -= used_len;

	/* Build the statistics attribute for the active attr type */
	used_len = qosmgmt_dar_build_report_data_attributes(attr_buf, sizeof(attr_buf),
		dar_e, dar_e->attr_id, TRUE, telemetry, radio_cnts);
	if (used_len < TLV_HDR_LEN) {
		/* Attribute builder failed (e.g. driver stats fetch error); abort report */
		QOSMGMT_ERROR("Invalid attribute length: %d\n", used_len);
		return BCME_BADLEN;
	}

	ie_buf = qos_mgmt_ie_buf;
	ie_len = sizeof(qos_mgmt_ie_buf);

	if (ie_len < QOS_MGMT_IE_HDR_SIZE) {
		QOSMGMT_ERROR("No space in buffer for QoS Mgmt IE HDR\n");
		return BCME_BUFTOOSHORT;
	}
	/* Fill QOS_MGMT_IE HDR */
	qosmgmt_dar_fill_qos_mgmt_hdr(ie_buf, ie_len, &qos_mgmt_ie);
	ie_buf += QOS_MGMT_IE_HDR_SIZE;
	ie_len -= QOS_MGMT_IE_HDR_SIZE;

	if (ie_len < DAR_REPORT_ATTR_SIZE) {
		QOSMGMT_ERROR("No space in buffer for DAR Report attribute\n");
		return BCME_BUFTOOSHORT;
	}
	/* Fill DAR Report attribute */
	qosmgmt_dar_build_report_attribute(ie_buf, ie_len, dar_e, sta_e->ifname);
	ie_buf += DAR_REPORT_ATTR_SIZE;
	ie_len -= DAR_REPORT_ATTR_SIZE;

	/* Fragment the attribute directly into qos_mgmt_ie_buf to save a buffer */
	frag_attr_len = ie_len;
	ret = qosmgmt_dar_fragmentize_attr(dar_e->attr_id, attr_buf + TLV_HDR_LEN,
		used_len - TLV_HDR_LEN, ie_buf, &frag_attr_len);
	if (ret != BCME_OK) {
		return ret;
	}

	ie_buf += frag_attr_len;
	ie_len -= frag_attr_len;

	/* QoS mgmt ie fragmenation */
	ret = bcm_tlv_dot11_frag(DOT11_MNG_VS_ID, qos_mgmt_ie_buf + TLV_HDR_LEN,
		(sizeof(qos_mgmt_ie_buf) - ie_len) - TLV_HDR_LEN, pbody, &plen);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("fragmentize qos_mgmt ie err=%d\n", ret);
		return ret;
	}
	af_len += plen;

	action_frame->len = htod16(af_len);

	return BCME_OK;
}

/*
 * Fetch the Observed Channel Utilization (OCU) fraction for @ifname via the
 * "chanim_stats" iovar.  The value is normalized 0-255 (255 = 100% busy).
 * OCU is computed as the sum of channel busy-state statistics:
 */
static int
qosmgmt_dar_fetch_ocu(const char *ifname, uint8 *ocu_fraction)
{
	wl_chanim_stats_t req;
	char resp_buf[WLC_IOCTL_MEDLEN];
	wl_chanim_stats_t *result;
	chanim_stats_t *stats;
	uint16 busy;
	int ret;
	uint16 ocu_busy;

	if (!ifname || !ocu_fraction) {
		return BCME_BADARG;
	}

	bzero(&req, sizeof(req));
	req.buflen = sizeof(resp_buf);
	req.count = 1u;
	req.version = WL_CHANIM_STATS_VERSION;

	bzero(resp_buf, sizeof(resp_buf));
	ret = wl_iovar_getbuf((char *)ifname, "chanim_stats", &req, sizeof(req),
		resp_buf, sizeof(resp_buf));
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("chanim_stats GET failed ifname=%s ret=%d\n", ifname, ret);
		return ret;
	}

	result = (wl_chanim_stats_t *)resp_buf;
	if (result->version != WL_CHANIM_STATS_VERSION) {
		QOSMGMT_ERROR("chanim_stats version mismatch: got %u expected %u ifname=%s\n",
			result->version, WL_CHANIM_STATS_VERSION, ifname);
		return BCME_VERSION;
	}
	if (result->count == 0u) {
		QOSMGMT_ERROR("chanim_stats: no entries returned for ifname=%s\n", ifname);
		return BCME_ERROR;
	}

	stats = result->stats;
	busy = (uint16)stats->ccastats[CCASTATS_TXDUR] +
	       (uint16)stats->ccastats[CCASTATS_INBSS] +
	       (uint16)stats->ccastats[CCASTATS_OBSS] +
	       (uint16)stats->ccastats[CCASTATS_NOCTG] +
	       (uint16)stats->ccastats[CCASTATS_NOPKT];

	/*
	 * ccastats values are percentages (0-100) that partition channel time.
	 * Their sum is the total channel-busy fraction (0-100%).  The 802.11
	 * OCU Fraction field uses a 0-255 linear scale where 255 = 100%.
	 * Convert: ocu_fraction = ceil(busy_pct * 255 / 100)
	 *   e.g. 30% -> ceil(76.5) = 77,  100% -> 255
	 */
	ocu_busy = (busy > 100u) ? 100u : busy;
	*ocu_fraction = (uint8)CEIL(ocu_busy * 255u, 100u);

	return BCME_OK;
}

/*
 * Check if the OCU threshold criterion is met using pre-fetched OCU values.
 *
 * For device-level granularity (ocu_link_granularity == 0):
 *   Triggered when radio_cnts->ocu_val[0] >= ocu_threshold[0].
 * For link-level granularity (ocu_link_granularity == 1):
 *   Triggered when OCU >= threshold on ANY requested link.
 *
 * Returns BCME_OK  if threshold is met (proceed with report).
 * Returns BCME_NOTFOUND if threshold is not met (skip report this interval).
 */
static int
qosmgmt_dar_check_radio_ocu_threshold(qm_sta_entry_t *sta_e, qm_dar_entry_t *dar_e,
	const qosmgmt_dar_radio_counters_t *radio_cnts)
{
	uint8 link;

	if (dar_e->ocu_link_granularity == 0u || sta_e->num_links == 0u) {
		if (dar_e->ocu_threshold[0] == 0u) {
			return BCME_OK;
		}
		if (radio_cnts->ocu_val[0] >= dar_e->ocu_threshold[0]) {
			QOSMGMT_INFO("DAR radio triggered: ifname=%s OCU %u >= threshold"
				" %u for "MACF"\n", sta_e->ifname,
				radio_cnts->ocu_val[0], dar_e->ocu_threshold[0],
				ETHER_TO_MACF(sta_e->ea));
			return BCME_OK;
		}
		return BCME_NOTFOUND;
	}

	/* MLO link-level: trigger if ANY requested link crosses its threshold */
	for (link = 0u; link < MAX_MLO_LINKS; link++) {
		if (!(dar_e->ocu_link_granularity_bitmap & (1u << link))) {
			continue;
		}
		if (dar_e->ocu_threshold[link] == 0u || link >= sta_e->num_links) {
			continue;
		}
		if (radio_cnts->ocu_val[link] >= dar_e->ocu_threshold[link]) {
			QOSMGMT_INFO("DAR radio triggered: link%u ifname=%s"
				" OCU %u >= threshold %u for "MACF"\n",
				link, sta_e->link_ifname[link],
				radio_cnts->ocu_val[link], dar_e->ocu_threshold[link],
				ETHER_TO_MACF(sta_e->ea));
			return BCME_OK;
		}
	}

	return BCME_NOTFOUND;
}

/*
 * Evaluate the MPDU/RTS threshold criterion against already-fetched counters.
 *
 * For each TID requested by the DAR initiator (bit set in report_granularity_bitmap):
 *   - If MPDU bit (B2) is set and mpdu_threshold[tid] > 0:
 *       Triggered when (100 * mpdu_fail) / (mpdu_success + mpdu_fail) >= mpdu_threshold
 *   - If RTS bit (B3) is set and rts_threshold[tid] > 0:
 *       Triggered when (100 * rts_fail) / (rts_success + rts_fail) >= rts_threshold
 *
 * Returns BCME_OK if any TID crosses its threshold (proceed with report).
 * Returns BCME_NOTFOUND if no threshold is met (skip report this interval).
 */
static int
qosmgmt_dar_eval_radio_mpdu_rts_threshold(qm_sta_entry_t *sta_e,
	const qm_dar_entry_t *dar_e, const qosmgmt_dar_radio_counters_t *counters)
{
	uint16 ppb = dar_e->radio_parameter_presence_bitmap;
	uint8 tid;

	for (tid = 0u; tid < NUMPRIO; tid++) {
		/* In WFA Mode - send a DAR report without checking threshold params */
		if (wfa_mode) {
			if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) &&
				(dar_e->report_granularity_bitmap & (1u << tid))) {
				return BCME_OK;
			}

			if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) &&
				(dar_e->report_granularity_bitmap & (1u << tid))) {
				return BCME_OK;
			}
		}

		/* MPDU retry rate check */
		if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) &&
			(dar_e->report_granularity_bitmap & (1u << tid))) {
			uint32 mpdu_success = counters->mpdu_success[0][tid];
			uint32 mpdu_retry   = counters->mpdu_fail[0][tid];
			uint32 mpdu_total   = mpdu_success + mpdu_retry;

			if (mpdu_total > 0u) {
				/* retry_rate_pct: integer percentage of MPDUs that were retried
				 * = (100 * mpdu_retry) / (mpdu_success + mpdu_retry) */
				uint32 retry_rate_pct =
					(uint32)((100ULL * mpdu_retry) / mpdu_total);

				if (dar_e->mpdu_threshold[0][tid] > 0u &&
					retry_rate_pct >= dar_e->mpdu_threshold[0][tid]) {
					QOSMGMT_INFO("DAR MPDU triggered: STA["MACF"]"
						" TID%u retry%%=%u >= thresh=%u\n",
						ETHER_TO_MACF(sta_e->ea), tid, retry_rate_pct,
						dar_e->mpdu_threshold[0][tid]);
					return BCME_OK;
				}
			}
		}

		/* RTS failure rate check */
		if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) &&
			(dar_e->report_granularity_bitmap & (1u << tid))) {
			uint32 rts_success = counters->rts_success[0][tid];
			uint32 rts_fail    = counters->rts_fail[0][tid];
			uint32 rts_total   = rts_success + rts_fail;

			if (rts_total > 0u) {
				/* fail_rate_pct: integer percentage of RTS frames that failed
				 * = (100 * rts_fail) / (rts_success + rts_fail) */
				uint32 fail_rate_pct =
					(uint32)((100ULL * rts_fail) / rts_total);

				if (dar_e->rts_threshold[0][tid] > 0u &&
					fail_rate_pct >= dar_e->rts_threshold[0][tid]) {
					QOSMGMT_INFO("DAR RTS triggered: STA["MACF"]"
						" TID%u fail%%=%u >= thresh=%u\n",
						ETHER_TO_MACF(sta_e->ea), tid, fail_rate_pct,
						dar_e->rts_threshold[0][tid]);
					return BCME_OK;
				}
			}
		}
	}

	QOSMGMT_INFO("DAR MPDU/RTS threshold: STA["MACF"] no TID crossed threshold,"
		" skipping report\n", ETHER_TO_MACF(sta_e->ea));
	return BCME_NOTFOUND;
}

static void
qosmgmt_dar_build_mpdu_device_entries(mpdu_count_statistics_info_subfield_t *mpdu_info,
	const qosmgmt_dar_radio_counters_t *out, uint8 tid, uint8 num_links)
{
	uint8 idx, n_links = (num_links == 0u) ? 1u : num_links;
	uint32 success = 0, fail = 0;

	for (idx = 0; idx < n_links; idx++) {
		success += out->mpdu_success[idx][tid];
		fail    += out->mpdu_fail[idx][tid];
	}

	mpdu_info->successful_mpdu_count = htod32(success);
	mpdu_info->mpdu_retry_count = htod32(fail * QOSMGMT_DAR_MPDU_MAX_RETRIES);
}

static void
qosmgmt_dar_build_rts_device_entries(rts_statistics_info_subfield_t *rts_info,
	const qosmgmt_dar_radio_counters_t *out, uint8 tid, uint8 num_links)
{
	uint8 idx, n_links = (num_links == 0u) ? 1u : num_links;
	uint32 success = 0, fail = 0;

	for (idx = 0; idx < n_links; idx++) {
		success += out->rts_success[idx][tid];
		fail    += out->rts_fail[idx][tid];
	}

	rts_info->successful_rts_count = htod32(success);
	rts_info->rts_failure_count = htod32(fail);
}

/*
 * Per-link MPDU report entries: mpdu_info[] is packed densely, n_gran
 * entries per link selected in dar_e->link_granularity_bitmap.
 */
static void
qosmgmt_dar_build_mpdu_per_link_entries(mpdu_count_statistics_info_subfield_t *mpdu_info,
	const qosmgmt_dar_radio_counters_t *radio_cnts, const qm_dar_entry_t *dar_e)
{
	uint8 tid, link, idx = 0;

	for (link = 0; link < MAX_MLO_LINKS; link++) {
		if (!(dar_e->link_granularity_bitmap & (1u << link))) {
			continue;
		}
		for (tid = 0; tid < NUMPRIO; tid++) {
			if (!(dar_e->report_granularity_bitmap & (1u << tid))) {
				continue;
			}

			mpdu_info[idx].successful_mpdu_count =
				htod32(radio_cnts->mpdu_success[link][tid]);
			mpdu_info[idx].mpdu_retry_count =
				htod32(radio_cnts->mpdu_fail[link][tid] *
				QOSMGMT_DAR_MPDU_MAX_RETRIES);
			idx++;
		}
	}
}

/*
 * Per-link RTS report entries: rts_info[] is packed densely, n_gran
 * entries per link selected in dar_e->link_granularity_bitmap.
 */
static void
qosmgmt_dar_build_rts_per_link_entries(rts_statistics_info_subfield_t *rts_info,
	const qosmgmt_dar_radio_counters_t *radio_cnts, const qm_dar_entry_t *dar_e)
{
	uint8 tid, link, idx = 0;

	for (link = 0; link < MAX_MLO_LINKS; link++) {
		if (!(dar_e->link_granularity_bitmap & (1u << link))) {
			continue;
		}
		for (tid = 0; tid < NUMPRIO; tid++) {
			if (!(dar_e->report_granularity_bitmap & (1u << tid))) {
				continue;
			}

			rts_info[idx].successful_rts_count =
				htod32(radio_cnts->rts_success[link][tid]);
			rts_info[idx].rts_failure_count =
				htod32(radio_cnts->rts_fail[link][tid]);
			idx++;
		}
	}
}

static int
qosmgmt_dar_send_report(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, qm_dar_entry_t *dar_e)
{
	actframe_entry_t *af_entry;
	qosmgmt_dar_telemetry_latency_t telemetry_data;
	const qosmgmt_dar_telemetry_latency_t *telemetry = NULL;
	qosmgmt_dar_radio_counters_t radio_stats;
	const qosmgmt_dar_radio_counters_t *radio_cnts = NULL;
	int ret;
	uint8 idx;

	bzero(&radio_stats, sizeof(radio_stats));

	/* fetch tx_umac_delay from latency_stats for latency report (only stat used) */
	if (dar_e->attr_id == DAR_LATENCY_STATISTICS_ATTR) {
		ret = qosmgmt_dar_fetch_telemetry_latency(sta_e->ifname, sta_e, dar_e,
			&telemetry_data);
		if (ret == BCME_NOTFOUND) {
			/* Triggered mode: no TID crossed threshold this interval */
			return BCME_NOTFOUND;
		}
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("telemetry fetch for DAR report failed ret=%d\n", ret);
			return ret;
		}
		telemetry = &telemetry_data;
	}

	/*
	 * Radio stats: fetch all requested counters (MPDU, RTS, OCU) once per
	 * measurement window for both periodic and triggered modes.  A single
	 * snapshot (radio_cnts) is passed through to the threshold evaluator and
	 * the report builder, avoiding redundant driver round-trips.
	 *
	 * In triggered mode (Bit6 set), additionally evaluate each enabled metric
  * against its threshold and skip the report if none is crossed.
	 */
	if (dar_e->attr_id == DAR_RADIO_COUNTERS_STATISTICS_ATTR) {

		/* Fetch Transmit Power per link */
		if (dar_e->radio_parameter_presence_bitmap &
			DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
			ret = qosmgmt_dar_fetch_tp_counters(sta_e, dar_e, &radio_stats);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("DAR TP: counter fetch failed ret=%d,"
					" skipping this interval\n", ret);
				return BCME_NOTFOUND;
			}
		}

		/* Fetch MPDU/RTS counters (resets hardware counters for next window) */
		if (dar_e->radio_parameter_presence_bitmap &
				(DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT |
				 DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT)) {
			uint16 pbm = dar_e->radio_parameter_presence_bitmap;

			if (sta_e->num_links == 0u) {
				/* Legacy/non-MLO STA - single device-level fetch */
				ret = qosmgmt_dar_fetch_radio_counters(sta_e->ifname,
					&sta_e->ea, &radio_stats, pbm, 0);
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("DAR MPDU/RTS: counter fetch failed"
						" ret=%d, skipping this interval\n", ret);
					return BCME_NOTFOUND;
				}
			} else {
				for (idx = 0; idx < sta_e->num_links; idx++) {
					ret = qosmgmt_dar_fetch_radio_counters(
						sta_e->link_ifname[idx],
						&sta_e->link_addr[idx],
						&radio_stats, pbm, idx);
					if (ret != BCME_OK) {
						QOSMGMT_ERROR("DAR MPDU/RTS: counter"
							" fetch failed ret=%d,"
							" skipping this interval\n",
							ret);
						return BCME_NOTFOUND;
					}
				}
			}
		}

		/* Fetch OCU values for all requested links */
		if (QOSMGMT_DAR_RADIO_OCU_ENAB(dar_e->radio_parameter_presence_bitmap)) {
			ret = qosmgmt_dar_fetch_ocu_counters(sta_e, dar_e, &radio_stats);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("DAR OCU: counters fetch failed ret=%d,"
					" skipping this interval\n", ret);
				return BCME_NOTFOUND;
			}
		}

		/* Fetch FCS failure counts for all requested links */
		if (dar_e->radio_parameter_presence_bitmap &
			DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
			ret = qosmgmt_dar_fetch_fcs_counters(sta_e, dar_e, &radio_stats);
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("DAR FCS: counters fetch failed ret=%d,"
					" skipping this interval\n", ret);
				return BCME_NOTFOUND;
			}
		}

		radio_cnts = &radio_stats;

		/* Triggered mode: check thresholds; skip report if none crossed */
		if (QOSMGMT_DAR_RADIO_THRESHOLD_ENAB(dar_e->radio_parameter_presence_bitmap)) {

			/* OCU threshold check (Bit1 + Bit6) */
			if (QOSMGMT_DAR_RADIO_OCU_ENAB(dar_e->radio_parameter_presence_bitmap)) {
				ret = qosmgmt_dar_check_radio_ocu_threshold(sta_e, dar_e,
					radio_cnts);
				if (ret == BCME_OK) {
					/* OCU threshold met - proceed with report */
					goto send_report;
				}
				if (ret != BCME_NOTFOUND) {
					QOSMGMT_ERROR("OCU threshold check failed ret=%d\n", ret);
					return ret;
				}
			}

			/* MPDU/RTS threshold evaluation (Bit2 and/or Bit3 + Bit6) */
			if (dar_e->radio_parameter_presence_bitmap &
				(DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT |
				 DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT)) {
				ret = qosmgmt_dar_eval_radio_mpdu_rts_threshold(sta_e, dar_e,
					radio_cnts);
				if (ret == BCME_OK) {
					/* Threshold met - proceed with report */
					goto send_report;
				}
				if (ret != BCME_NOTFOUND) {
					QOSMGMT_ERROR("MPDU/RTS threshold eval failed ret=%d\n",
						ret);
					return ret;
				}
			}

			/* No threshold was met this interval; skip the report */
			return BCME_NOTFOUND;
		}
	}

send_report:

	/* Criteria met - allocate actframe entry and build/send the report */
	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, sta_e->ea.octet, QOSMGMT_DAR);
	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		return BCME_NOMEM;
	}

	/* Build the DAR report payload */
	ret = qosmgmt_dar_build_report(qosmgmt, sta_e, dar_e, af_entry, telemetry, radio_cnts);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to update DAR report actframe, ret:%d\n", ret);
		qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
			(char *)&af_entry->stamac, af_entry->type);
		return ret;
	}

#ifdef NOT_USED
	/* dump all sta in the list of type DAR */
	qosmgmt_dump_actframe_list(qosmgmt, sta_e->ifname, QOSMGMT_DAR);
#endif /* NOT_USED */

	/* transmit DAR report actframe */
	ret = qosmgmt_send_actionframe_entry(qosmgmt, af_entry);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to send DAR report actframe, ret:%d\n", ret);
		qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
			(char *)&af_entry->stamac, af_entry->type);
		return ret;
	}

	return BCME_OK;
}

static void
qosmgmt_dar_report_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	qm_dar_entry_t *dar_e = (qm_dar_entry_t *)arg;
	qm_sta_entry_t *sta_e = dar_e->sta_e;
	qosmgmt_t *qosmgmt = dar_e->qosmgmt;
	int ret;

	BCM_REFERENCE(hdl);

	dar_e->number_of_measurements_done++;

	if (dar_e->dir == DAR_TX) {
		/* delay the cleanup by a cycle for tx */
		if (dar_e->number_of_measurements_done > dar_e->number_of_measurements) {
			goto done;
		}

		return;
	}

	QOSMGMT_INFO("STA["MACF"] dar report: duration:%u, measurements:%u(%u)\n",
		ETHER_TO_MACF(sta_e->ea), dar_e->measurement_duration,
		dar_e->number_of_measurements_done, dar_e->number_of_measurements);

	/* Send DAR report */
	ret = qosmgmt_dar_send_report(qosmgmt, sta_e, dar_e);
	if (ret != BCME_OK) {
		if (ret != BCME_NOTFOUND) {
			QOSMGMT_ERROR("Failed to send DAR report ret=%d\n", ret);
		}
		goto done;
	}

done:
	if ((dar_e->number_of_measurements != 0) &&
		dar_e->number_of_measurements_done >= dar_e->number_of_measurements) {
		qm_dar_dir_t dir = dar_e->dir;

		qosmgmt_dar_cancel_timer(qosmgmt, dar_e);

		/* delete dar entry */
		qosmgmt_dar_entry_del(sta_e, dar_e);

		if (dir == DAR_RX && sta_e->dar_rx_count == 0) {
			ASSERT(qm_sta_list.dar_rx_sta_count > 0);
			qm_sta_list.dar_rx_sta_count--;
		} else if (dir == DAR_TX && sta_e->dar_tx_count == 0) {
			ASSERT(qm_sta_list.dar_tx_sta_count > 0);
			qm_sta_list.dar_tx_sta_count--;
		}

		if ((sta_e->dar_rx_list == NULL) &&
				(sta_e->dar_tx_list == NULL)) {
			sta_e->sta_cap &= ~WL_QOSMGMT_DAR;
			ASSERT(qm_sta_list.dar_sta_count > 0);
			qm_sta_list.dar_sta_count--;

			/* Free station entry if sta_cap is zero */
			qosmgmt_free_sta_entry(sta_e->ea.octet);
		}
	}
}

static void
qosmgmt_dar_update_response(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	uint8 dialog_token, uint8 request_id, uint8 status)
{
	qm_dar_entry_t *dar_e = NULL;

	dar_e = qosmgmt_dar_get_entry_by_id(sta_e, request_id, DAR_TX, FALSE);
	if (dar_e == NULL) {
		QOSMGMT_ERROR("dar entry not found for request: %d, status: %d\n",
			request_id, status);
		return;
	}

	if (dar_e->dialog_token != dialog_token) {
		QOSMGMT_ERROR("dialog token mismatch (expected:%d, received:%d)\n",
			dar_e->dialog_token, dialog_token);
		return;
	}

	QOSMGMT_INFO("dar request [%d] state: %d -> %d\n",
		request_id, dar_e->state, status);

	dar_e->timestamp = time(NULL);

	if (status == DOT11_SC_SUCCESS) {
		dar_e->state = QOSMGMT_DAR_ACCEPTED;
	} else {
		dar_e->state = QOSMGMT_DAR_REQUEST_DECLINED;
	}
}

int
qosmgmt_dar_process_request(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	qm_sta_entry_t *sta_e;
	dar_af_req_t *dar_req;
	dar_req_attr_t *dar_req_attr = NULL;
	int attrs_len;
	int ret = BCME_OK;
	qm_dar_dir_t dir = DAR_RX;

	sta_e = qosmgmt_get_sta_entry(da, ifname, TRUE);
	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory.\n");
		goto done;
	}

	if (datalen < (sizeof(*dar_req) + QOS_MGMT_IE_HDR_SIZE)) {
		QOSMGMT_ERROR("invalid dar request frame, len:%d\n", datalen);
		ret = BCME_BADLEN;
		goto done;
	}

	dar_req = (dar_af_req_t *)data;
	ASSERT(dar_req->oui_subtype == DAR_AF_REQ_OUI_SUBTYPE);

	data += DAR_REQUEST_AF_REQ_HDR_SIZE;
	datalen -= DAR_REQUEST_AF_REQ_HDR_SIZE;

	if (dar_req->dialog_token == 0) {
		QOSMGMT_ERROR("invalid dialog token\n");
		ret = BCME_BADARG;
		goto done;
	}

	ret = qosmgmt_dar_send_response(qosmgmt, sta_e, data, datalen,
		&dar_req_attr, &attrs_len, &dir);
	if (ret != BCME_OK) {
		goto done;
	}

	/* update dar database */
	ret = qosmgmt_dar_update_entry(qosmgmt, sta_e, dar_req_attr, attrs_len,  0, dir);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to update DAR entry, ret:%d\n", ret);
		goto done;
	}

done:
	return ret;
}

int
qosmgmt_dar_process_response(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	qm_sta_entry_t *sta_e;
	int ret = BCME_OK;
	dar_af_resp_t *dar_resp;
	qos_mgmt_ie_t *qos_mgmt_ie;
	dar_resp_attr_t *dar_resp_attr = NULL;
	uint err_at = 0;

	if (datalen < sizeof(*dar_resp)) {
		QOSMGMT_ERROR("invalid dar response frame\n");
		ret = BCME_BADLEN;
		goto done;
	}
	dar_resp = (dar_af_resp_t *)data;
	datalen -= sizeof(*dar_resp);

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (!sta_e || !DAR_ENAB(sta_e->sta_cap)) {
		QOSMGMT_ERROR("sta ["MACF"]: don't support dar\n", ETHERP_TO_MACF(da));
		ret = BCME_UNSUPPORTED;
		goto done;
	}

	QOSMGMT_TRACE("received dar response frame from STA["MACF"]\n", ETHERP_TO_MACF(da));

	if (datalen < sizeof(*qos_mgmt_ie)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)(dar_resp + 1);
	datalen -= sizeof(*qos_mgmt_ie);

	if (datalen < sizeof(*dar_resp_attr)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto done;
	}
	dar_resp_attr = (dar_resp_attr_t *)(qos_mgmt_ie + 1);

	/* sanity */
	if (qos_mgmt_ie->len < QOS_MGMT_IE_HDR_SIZE - TLV_HDR_LEN + sizeof(*dar_resp_attr)) {
		ret = BCME_BADLEN;
		err_at = 1u;
		goto done;
	}

	qosmgmt_dar_update_response(qosmgmt, sta_e, dar_resp->dialog_token,
		dar_resp_attr->request_id, dar_resp_attr->status_code);

	return BCME_OK;

done:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Error ret:%d, err_at:%d\n", ret, err_at);
	}

	return ret;
}

static int
qosmgmt_dar_sendto(int sd, void *data, size_t datalen)
{
	struct sockaddr_in to;
	int ret = BCME_OK;

	bzero(&to, sizeof(to));

	/* send to qosmgmtd */
	to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	to.sin_family = AF_INET;
	to.sin_port = htons(EAPD_WKSP_QOSMGMT_DAR_REPORT_PORT);

	ret = sendto(sd, data, datalen, 0,
		(struct sockaddr *)&to, sizeof(struct sockaddr_in));

	return (ret < 0) ? BCME_ERROR : BCME_OK;
}

static int
_qosmgmt_dar_report_latency_entries_dump(qm_dar_entry_t *dar_e, struct bcmstrbuf *strbuf,
	void *data, int datalen, uint8 tid, uint8 num_entries,
	dar_latency_statistics_attr_t *dar_latency_attr)
{
	dar_latency_statistics_entry_rt0_t *entry_type_0 = NULL;
	dar_latency_statistics_entry_rt1_t *entry_type_1 = NULL;
	uint8 report_weight;
	uint8 link_weight;
	uint8 i, j, k;
	uint8 prev_lower_bound_latency = 0u;
	uint8 prev_percentile = 0u;
	uint8 entry_size = 0u;
	int ret = BCME_OK;
	uint8 err_at = 0u;
	uint8 report_type = dar_latency_attr->report_type;
	uint8 report_granularity = dar_latency_attr->report_granularity;

	if (report_type == DAR_REPORT_TYPE_HISTOGRAM) {
		entry_type_0 = (dar_latency_statistics_entry_rt0_t *)data;
		entry_size = sizeof(*entry_type_0);
	} else if (report_type == DAR_REPORT_TYPE_PERCENTILE) {
		entry_type_1 = (dar_latency_statistics_entry_rt1_t*)data;
		entry_size = sizeof(*entry_type_1);
	} else {
		ret = BCME_BADLEN;
		err_at = 1u;
		goto done;
	}

	qosmgmt_dar_get_granularity_weight(dar_e, &report_weight, &link_weight);

	qm_bprintf(strbuf, " -> %s%d (%d): ",
		(report_granularity == DAR_REPORT_GRANULARITY_TID) ? "TID" :
		(report_granularity == DAR_REPORT_GRANULARITY_AC) ? "AC" :
		(report_granularity == DAR_REPORT_GRANULARITY_AGG_AC) ? "AGG_AC" : "Unknown",
		tid, num_entries);

	for (i = 0; i < num_entries; i++) {
		for (j = 0; j < link_weight; j++) {
			for (k = 0; k < NUMPRIO; k++) {
				if (tid != k) {
					continue;
				}

				if (report_type == DAR_REPORT_TYPE_HISTOGRAM) {
					qm_bprintf(strbuf, "%d-%d: %d, ", prev_lower_bound_latency,
						entry_type_0->lower_bound_latency,
						entry_type_0->msdu_count);
					prev_lower_bound_latency =
						entry_type_0->lower_bound_latency;
				} else {
					qm_bprintf(strbuf, "%d-%d: %d, ", prev_percentile,
						entry_type_1->percentile, entry_type_1->latency);
					prev_percentile = entry_type_1->percentile;
				}
				data += entry_size;
			}
		}
	}
	qm_bprintf(strbuf, "\n");

done:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("_qosmgmt_dar_report_latency_entries_dump err:%d at:%d\n",
			ret, err_at);
	}
	return ret;
}

static int
_qosmgmt_dar_report_radio_dump(qm_dar_entry_t *dar_e, struct bcmstrbuf *strbuf,
	void *data, int datalen, dar_radio_counters_attr_t *dar_radio_attr)
{
	uint16 ppb = dtoh16(dar_radio_attr->parameter_presence_bitmap);
	uint8 *dp = (uint8 *)data;
	int ret = BCME_OK;
	uint8 err_at = 0u;

	qm_bprintf(strbuf, " -> Radio Counters Report Received, Bitmap:0x%04X\n", ppb);

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
		report_transmit_power_t *tp = (report_transmit_power_t *)dp;
		uint8 n_tp_links;
		uint8 *tp_list;
		int i;

		if (datalen < sizeof(*tp)) {
			ret = BCME_BADLEN;
			err_at = 1u;
			goto done;
		}
		qm_bprintf(strbuf, "    Transmit Power: Link Granularity:%d, Bitmap:0x%02X\n",
			tp->link_granularity, tp->link_granularity_bitmap);

		n_tp_links = (tp->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
			qosmgmt_dar_get_hamming_weight(tp->link_granularity_bitmap);

		if (datalen < sizeof(*tp) + n_tp_links) {
			ret = BCME_BADLEN;
			err_at = 2u;
			goto done;
		}

		tp_list = (uint8 *)(tp + 1);
		for (i = 0; i < n_tp_links; i++) {
			qm_bprintf(strbuf, "      Transmit Power (Link #%d): %d dBm\n",
				i + 1, tp_list[i]);
		}

		dp += sizeof(*tp) + n_tp_links;
		datalen -= sizeof(*tp) + n_tp_links;
	}

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
		observed_channel_utilization_fraction_t *ocu;
		uint8 n_ocu_links;
		uint8 *ocu_list;
		int i;

		ocu = (observed_channel_utilization_fraction_t *)dp;
		if (datalen < sizeof(*ocu)) {
			ret = BCME_BADLEN;
			err_at = 3u;
			goto done;
		}
		qm_bprintf(strbuf, "    Observed Channel Utilization: Link Granularity:%d, "
			"Bitmap:0x%02X\n", ocu->link_granularity, ocu->link_granularity_bitmap);

		n_ocu_links = (ocu->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
			qosmgmt_dar_get_hamming_weight(ocu->link_granularity_bitmap);

		if (datalen < sizeof(*ocu) + n_ocu_links) {
			ret = BCME_BADLEN;
			err_at = 4u;
			goto done;
		}

		ocu_list = (uint8 *)(ocu + 1);
		for (i = 0; i < n_ocu_links; i++) {
			qm_bprintf(strbuf, "      OCU Fraction (Link #%d): %d/255\n",
				i + 1, ocu_list[i]);
		}

		dp += sizeof(*ocu) + n_ocu_links;
		datalen -= sizeof(*ocu) + n_ocu_links;
	}

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
		mpdu_count_statistics_t *mpdu = (mpdu_count_statistics_t *)dp;
		uint8 report_weight, link_weight, n_entries;
		uint16 list_len;

		if (datalen < sizeof(*mpdu)) {
			ret = BCME_BADLEN;
			err_at = 5u;
			goto done;
		}
		qm_bprintf(strbuf, "    MPDU Count: Report Granularity:%d, Report Bitmap:0x%04X,"
			" Link Granularity:%d, Link Bitmap:0x%02X\n",
			mpdu->report_granularity, dtoh16(mpdu->report_granularity_bitmap),
			mpdu->link_granularity, mpdu->link_granularity_bitmap);

		report_weight = (mpdu->report_granularity != DAR_REPORT_GRANULARITY_AGG_AC) ?
			qosmgmt_dar_get_hamming_weight(dtoh16(mpdu->report_granularity_bitmap)) : 1;
		link_weight = (mpdu->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
			qosmgmt_dar_get_hamming_weight(mpdu->link_granularity_bitmap);
		n_entries = report_weight * link_weight;
		list_len = n_entries * (uint16)sizeof(mpdu_count_statistics_info_subfield_t) +
				report_weight * (uint)sizeof(mpdu_dropped_count_stats_t);

		if (datalen < sizeof(*mpdu) + list_len) {
			ret = BCME_BADLEN;
			err_at = 6u;
			goto done;
		}

		dp += sizeof(*mpdu) + list_len;
		datalen -= sizeof(*mpdu) + list_len;
	}

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
		rts_statistics_t *rts = (rts_statistics_t *)dp;
		uint8 report_weight, link_weight, n_entries;
		uint16 list_len;

		if (datalen < sizeof(*rts)) {
			ret = BCME_BADLEN;
			err_at = 7u;
			goto done;
		}
		qm_bprintf(strbuf, "    RTS Stat: Report Granularity:%d, Report Bitmap:0x%04X,"
			" Link Granularity:%d, Link Bitmap:0x%02X\n",
			rts->report_granularity, dtoh16(rts->report_granularity_bitmap),
			rts->link_granularity, rts->link_granularity_bitmap);

		report_weight = (rts->report_granularity != DAR_REPORT_GRANULARITY_AGG_AC) ?
			qosmgmt_dar_get_hamming_weight(dtoh16(rts->report_granularity_bitmap)) : 1;
		link_weight = (rts->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
			qosmgmt_dar_get_hamming_weight(rts->link_granularity_bitmap);
		n_entries = report_weight * link_weight;
		list_len = n_entries * (uint16)sizeof(rts_statistics_info_subfield_t);

		if (datalen < sizeof(*rts) + list_len) {
			ret = BCME_BADLEN;
			err_at = 8u;
			goto done;
		}

		dp += sizeof(*rts) + list_len;
		datalen -= sizeof(*rts) + list_len;
	}

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
		fcs_failure_statistics_t *fcs = (fcs_failure_statistics_t *)dp;
		uint8 n_fcs_links;
		uint16 list_len;

		if (datalen < sizeof(*fcs)) {
			ret = BCME_BADLEN;
			err_at = 9u;
			goto done;
		}
		qm_bprintf(strbuf, "    FCS Failure: Link Granularity:%d, Bitmap:0x%02X\n",
			fcs->link_granularity, fcs->link_granularity_bitmap);

		n_fcs_links = (fcs->link_granularity == DAR_LINK_GRANULARITY_DEVICE_OR_MLD) ? 1u :
			qosmgmt_dar_get_hamming_weight(fcs->link_granularity_bitmap);
		list_len = n_fcs_links * FCS_FAILURE_COUNT_SUBFIELD_SIZE;

		if (datalen < sizeof(*fcs) + list_len) {
			ret = BCME_BADLEN;
			err_at = 10u;
			goto done;
		}

		dp += sizeof(*fcs) + list_len;
		datalen -= sizeof(*fcs) + list_len;
	}

done:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("_qosmgmt_dar_report_radio_dump err:%d at:%d\n", ret, err_at);
	}
	return ret;
}

static int
_qosmgmt_dar_report_latency_dump(qm_dar_entry_t *dar_e, struct bcmstrbuf *strbuf,
	void *data, int datalen, dar_latency_statistics_attr_t *dar_latency_attr)
{
	int ret = BCME_OK;
	uint8 err_at = 0u;

	if ((dar_latency_attr->report_granularity != dar_e->report_granularity) ||
		(dar_latency_attr->link_granularity != dar_e->link_granularity) ||
		(dar_latency_attr->link_granularity_bitmap != dar_e->link_granularity_bitmap) ||
		(dar_latency_attr->report_granularity_bitmap != dar_e->report_granularity_bitmap)) {

		QOSMGMT_ERROR("report_granularity:%d:%d, link_granularity:%d:%d, "
			"link_granularity_bitmap:%d:%d, report_granularity_bitmap:%d:%d\n",
			dar_e->report_granularity, dar_latency_attr->report_granularity,
			dar_e->link_granularity, dar_latency_attr->link_granularity,
			dar_e->link_granularity_bitmap, dar_latency_attr->link_granularity_bitmap,
			dar_e->report_granularity_bitmap,
			dar_latency_attr->report_granularity_bitmap);

		/* update dar_e */
		dar_e->report_granularity = dar_latency_attr->report_granularity;
		dar_e->link_granularity = dar_latency_attr->link_granularity;
		dar_e->link_granularity_bitmap = dar_latency_attr->link_granularity_bitmap;
		dar_e->report_granularity_bitmap = dar_latency_attr->report_granularity_bitmap;
	}

	qm_bprintf(strbuf, " -> Report type:%s, Granularity:%s, Bitmap:0x%02X\n",
		(dar_latency_attr->report_type == DAR_REPORT_TYPE_HISTOGRAM) ? "Histogram" :
		(dar_latency_attr->report_type == DAR_REPORT_TYPE_PERCENTILE) ? "Percentile" :
		(dar_latency_attr->report_type == DAR_REPORT_TYPE_NO_PREFERENCE) ? "No Pref" :
		"Unknown",
		(dar_latency_attr->report_granularity == DAR_REPORT_GRANULARITY_TID) ? "TID" :
		(dar_latency_attr->report_granularity == DAR_REPORT_GRANULARITY_AC) ? "AC" :
		(dar_latency_attr->report_granularity == DAR_REPORT_GRANULARITY_AGG_AC) ? "AGG" :
		"Unknown",
		dar_latency_attr->report_granularity_bitmap);

	if (QOSMGMT_DAR_STATISTICS_ENAB(dar_latency_attr->parameter_presence_bitmap)) {
		uint8 *pbody = (uint8 *)data;
		uint8 report_type = dar_latency_attr->report_type;
		uint16 report_granularity_bitmap = dar_latency_attr->report_granularity_bitmap;
		uint8 num_entries;
		uint8 entry_size = 0u;
		uint8 tid;

		if (datalen < sizeof(num_entries)) {
			ret = BCME_BADLEN;
			err_at = 1u;
			goto done;
		}
		num_entries = *pbody;
		datalen -= sizeof(num_entries);
		pbody += sizeof(num_entries);

		if (report_type == DAR_REPORT_TYPE_HISTOGRAM) {
			entry_size = sizeof(dar_latency_statistics_entry_rt0_t);
		} else if (report_type == DAR_REPORT_TYPE_PERCENTILE) {
			entry_size = sizeof(dar_latency_statistics_entry_rt1_t);
		} else {
			ret = BCME_BADLEN;
			err_at = 2u;
			goto done;
		}

		/* sanity */
		if (datalen < num_entries * entry_size) {
			ret = BCME_BADLEN;
			err_at = 3u;
			goto done;
		}

		for(tid = 0; tid < NUMPRIO; tid++) {
			if (!(report_granularity_bitmap & (1u << tid))) {
				continue;
			}

			ret = _qosmgmt_dar_report_latency_entries_dump(dar_e, strbuf, pbody,
				datalen, tid, num_entries, dar_latency_attr);
			if (ret != BCME_OK) {
				err_at = 4u;
				goto done;
			}
		}
	}

done:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("_qosmgmt_dar_report_latency_dump err:%d at:%d\n", ret, err_at);
	}
	return ret;
}

static int
_qosmgmt_dar_report_dump(qm_dar_entry_t *dar_e, struct bcmstrbuf *strbuf, void *data, int datalen)
{
	dar_report_attr_t *dar_report_attr = NULL;
	dar_latency_statistics_attr_t *dar_latency_attr = NULL;
	int ret = BCME_OK;
	uint8 err_at = 0u;

	uint8 attr_id;

	if (datalen < DAR_REPORT_ATTR_SIZE) {
		ret = BCME_BADLEN;
		err_at = 1u;
		goto done;
	}
	dar_report_attr = (dar_report_attr_t *)data;
	datalen -= DAR_REPORT_ATTR_SIZE;

	if (datalen < 1) {
		ret = BCME_BADLEN;
		err_at = 2u;
		goto done;
	}

	attr_id = *(uint8 *)(dar_report_attr + 1);

	if (attr_id == DAR_LATENCY_STATISTICS_ATTR) {
		if (datalen < DAR_LATENCY_STATISTICS_ATTR_SIZE) {
			ret = BCME_BADLEN;
			err_at = 3u;
			goto done;
		}
		dar_latency_attr = (dar_latency_statistics_attr_t *)(dar_report_attr + 1);
		datalen -= DAR_LATENCY_STATISTICS_ATTR_SIZE;

		qm_bprintf(strbuf, "DAR id:%d timestamp:0x%08x, duration:%d\n",
			dar_report_attr->request_id, dar_report_attr->report_timestamp,
			dar_report_attr->report_measurement_duration);

		ret = _qosmgmt_dar_report_latency_dump(dar_e, strbuf,
			(void *)(dar_latency_attr + 1), datalen, dar_latency_attr);
		if (ret != BCME_OK) {
			err_at = 4u;
			goto done;
		}
	} else if (attr_id == DAR_RADIO_COUNTERS_STATISTICS_ATTR) {
		dar_radio_counters_attr_t *dar_radio_attr;

		if (datalen < DAR_RADIO_COUNTERS_ATTR_SIZE) {
			ret = BCME_BADLEN;
			err_at = 5u;
			goto done;
		}
		dar_radio_attr = (dar_radio_counters_attr_t *)(dar_report_attr + 1);
		datalen -= DAR_RADIO_COUNTERS_ATTR_SIZE;

		qm_bprintf(strbuf, "DAR id:%d timestamp:0x%08x, duration:%d\n",
			dar_report_attr->request_id, dar_report_attr->report_timestamp,
			dar_report_attr->report_measurement_duration);

		ret = _qosmgmt_dar_report_radio_dump(dar_e, strbuf,
			(void *)(dar_radio_attr + 1), datalen, dar_radio_attr);
		if (ret != BCME_OK) {
			err_at = 6u;
			goto done;
		}
	} else {
		qm_bprintf(strbuf, "DAR id:%d timestamp:0x%08x, duration:%d\n",
			dar_report_attr->request_id, dar_report_attr->report_timestamp,
			dar_report_attr->report_measurement_duration);
		qm_bprintf(strbuf, " -> Unknown Report Attribute ID: %d\n", attr_id);
	}

	qm_bprintf(strbuf, "\n");

done:
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Error ret:%d, err_at:%d\n", ret, err_at);
		QOSMGMT_ERROR("datalen:%d, REPORT_ATTR:%d, LATENCY_STATISTICS_ATTR:%d\n",
			datalen, (uint)DAR_REPORT_ATTR_SIZE,
			(uint)DAR_LATENCY_STATISTICS_ATTR_SIZE);
		qm_bprintf(strbuf, "-> err_at %d\n", err_at);
	}

	return ret;
}

static int
qosmgmt_dar_report_dump(qosmgmt_t *qosmgmt, qm_dar_entry_t *dar_e, void *data, int datalen)
{
	struct bcmstrbuf strbuf;
	int ret = BCME_OK;

	qm_binit(&strbuf, NULL, 0);

	strbuf.buf = MALLOCZ(QOSMGMT_BUFSIZE_4K);
	if (strbuf.buf == NULL) {
		QOSMGMT_ERROR("Malloc failed, size:%d\n", QOSMGMT_BUFSIZE_4K);
		return BCME_NOMEM;
	}

	qm_binit(&strbuf, strbuf.buf, QOSMGMT_BUFSIZE_4K);

	ret = _qosmgmt_dar_report_dump(dar_e, &strbuf, data, datalen);
	if (ret != BCME_OK) {
		goto done;
	}

	ret = qosmgmt_dar_sendto(qosmgmt->dar_fd, strbuf.origbuf,
			strbuf.origsize - strbuf.size);
	if (ret != BCME_OK) {
		goto done;
	}

done:
	MFREE(strbuf.origbuf);

	return ret;
}

int
qosmgmt_dar_process_report(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da, void *data, int datalen)
{
	qm_sta_entry_t *sta_e;
	qm_dar_entry_t *dar_e = NULL;
	int ret = BCME_OK;
	dar_af_report_t *dar_report;
	qos_mgmt_ie_t *qos_mgmt_ie;
	dar_report_attr_t *dar_report_attr = NULL;
	int err_at = 0;

	if (datalen < sizeof(*dar_report)) {
		ret = BCME_BADLEN;
		err_at = 1;
		goto done;
	}
	dar_report = (dar_af_report_t *)data;
	datalen -= sizeof(*dar_report);

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (!sta_e || !DAR_ENAB(sta_e->sta_cap)) {
		ret = BCME_UNSUPPORTED;
		err_at = 2;
		goto done;
	}

	QOSMGMT_TRACE("received dar report frame from STA["MACF"]\n", ETHERP_TO_MACF(da));

	if (datalen < QOS_MGMT_IE_HDR_SIZE) {
		ret = BCME_BADLEN;
		err_at = 3;
		goto done;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)(dar_report + 1);
	datalen -= QOS_MGMT_IE_HDR_SIZE;

	/* sanity */
	if (qos_mgmt_ie->len < QOS_MGMT_IE_HDR_SIZE - TLV_HDR_LEN + sizeof(*dar_report_attr)) {
		ret = BCME_BADLEN;
		err_at = 4;
		goto done;
	}

	/* DAR Report atrribute */
	if (datalen < DAR_REPORT_ATTR_SIZE) {
		ret = BCME_BADLEN;
		err_at = 5;
		goto done;
	}
	dar_report_attr = (dar_report_attr_t *)(qos_mgmt_ie + 1);

	dar_e = qosmgmt_dar_get_entry_by_id(sta_e, dar_report_attr->request_id, DAR_TX, FALSE);
	if (dar_e == NULL) {
		ret = BCME_NOTFOUND;
		err_at = 6;
		goto done;
	}

	dar_e->reports_received++;

	if (qosmgmt->dar_request_id == dar_report_attr->request_id) {
		ret = qosmgmt_dar_report_dump(qosmgmt, dar_e, dar_report_attr, datalen);
		if (ret != BCME_OK) {
			err_at = 7;
			goto done;
		}

		if (dar_e->reports_received >= dar_e->number_of_measurements) {
			ret = qosmgmt_dar_sendto(qosmgmt->dar_fd,
				MAGIC_STRING, strlen(MAGIC_STRING));
			if (ret != BCME_OK) {
				err_at = 8;
				goto done;
			}
		}
	}

	return BCME_OK;

done:
	if (ret != BCME_OK) {
		(void)qosmgmt_dar_sendto(qosmgmt->dar_fd, MAGIC_STRING, strlen(MAGIC_STRING));

		QOSMGMT_ERROR("Error ret:%d, err_at:%d\n", ret, err_at);
	}

	return ret;
}

static int
_qosmgmt_dar_build_latency_stat_req_attr(qm_dar_params_t *dar_params,
	dar_req_attr_t *dar_req_attr, uint16 *avail_len, int *pattrs_len,
	uint16 *ie_len, uint16 *af_len)
{
	dar_latency_statistics_attr_t *dar_latency_attr;
	int ret = BCME_OK;

	if (*avail_len < sizeof(*dar_latency_attr)) {
		QOSMGMT_ERROR("No space in buffer\n");
		return BCME_BUFTOOSHORT;
	}
	dar_latency_attr = (dar_latency_statistics_attr_t *)(dar_req_attr + 1);
	*pattrs_len += sizeof(*dar_latency_attr);
	*avail_len -= sizeof(*dar_latency_attr);
	*ie_len += DAR_LATENCY_STATISTICS_ATTR_SIZE;
	*af_len += DAR_LATENCY_STATISTICS_ATTR_SIZE;
	dar_latency_attr->id = DAR_LATENCY_STATISTICS_ATTR;
	dar_latency_attr->len = DAR_LATENCY_STATISTICS_ATTR_SIZE - TLV_HDR_LEN;
	dar_latency_attr->parameter_presence_bitmap = (uint8)dar_params->parameter_presence_bitmap;
	dar_latency_attr->report_type = dar_params->report_type;
	dar_latency_attr->report_granularity = dar_params->report_granularity;
	dar_latency_attr->report_granularity_bitmap = dar_params->report_granularity_bitmap;
	dar_latency_attr->link_granularity = dar_params->link_granularity;
	dar_latency_attr->link_granularity_bitmap = dar_params->link_granularity_bitmap;

	if ((dar_params->parameter_presence_bitmap &
			DAR_LATENCY_STATISTICS_PARAMETER_PRESENCE_BITS_THRESHOLD) &&
			dar_params->num_thresholds > 0) {
		int i;
		/* Currently only Histogram is supported */
		uint8 t_size = DAR_REPORT_TYPE_HIST_TH_UNIT_SIZE;

		for (i = 0; i < dar_params->num_thresholds; i++) {
			uint32 val = htod32(dar_params->thresholds[i]);
			ret = memcpy_s(&dar_latency_attr->data[i * t_size], *avail_len,
				&val, sizeof(val));
			if (ret != BCME_OK) {
				QOSMGMT_ERROR("No space in buffer for thresholds\n");
				return BCME_BUFTOOSHORT;
			}
			*avail_len -= sizeof(val);
		}

		dar_latency_attr->len += dar_params->num_thresholds * t_size;
		*pattrs_len += dar_params->num_thresholds * t_size;
		*ie_len += dar_params->num_thresholds * t_size;
		*af_len += dar_params->num_thresholds * t_size;
	}

	return ret;
}

static int
_qosmgmt_dar_build_radio_stat_req_attr(qm_dar_params_t *dar_params,
	dar_req_attr_t *dar_req_attr, uint16 *avail_len, int *pattrs_len,
	uint16 *ie_len, uint16 *af_len)
{
	dar_radio_counters_attr_t *dar_radio_attr;
	uint8 *dp;
	uint16 ppb = dar_params->parameter_presence_bitmap;
	int ret = BCME_OK;
	uint8 report_weight, link_weight;
	uint32 thresh_idx = 0;

	if (*avail_len < sizeof(*dar_radio_attr)) {
		QOSMGMT_ERROR("No space in buffer\n");
		return BCME_BUFTOOSHORT;
	}
	dar_radio_attr = (dar_radio_counters_attr_t *)(dar_req_attr + 1);
	*pattrs_len += sizeof(*dar_radio_attr);
	*avail_len -= sizeof(*dar_radio_attr);
	*ie_len += DAR_RADIO_COUNTERS_ATTR_SIZE;
	*af_len += DAR_RADIO_COUNTERS_ATTR_SIZE;
	dar_radio_attr->id = DAR_RADIO_COUNTERS_STATISTICS_ATTR;
	dar_radio_attr->len = DAR_RADIO_COUNTERS_ATTR_SIZE - TLV_HDR_LEN;
	dar_radio_attr->parameter_presence_bitmap = htod16(ppb);

	dp = dar_radio_attr->data;

	report_weight = (dar_params->report_granularity != DAR_REPORT_GRANULARITY_AGG_AC) ?
		qosmgmt_dar_get_hamming_weight(dar_params->report_granularity_bitmap) : 1;
	link_weight = (dar_params->link_granularity == DAR_LINK_GRANULARITY_LINK_LEVEL) ?
		qosmgmt_dar_get_hamming_weight(dar_params->link_granularity_bitmap) : 1;

	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_TRANSMIT_POWER) {
		report_transmit_power_t *tp = (report_transmit_power_t *)dp;
		if (*avail_len < sizeof(*tp)) {
			return BCME_BUFTOOSHORT;
		}
		tp->link_granularity = dar_params->link_granularity;
		tp->link_granularity_bitmap = dar_params->link_granularity_bitmap;
		dp += sizeof(*tp);
		dar_radio_attr->len += sizeof(*tp);
		*pattrs_len += sizeof(*tp);
		*avail_len -= sizeof(*tp);
		*ie_len += sizeof(*tp);
		*af_len += sizeof(*tp);
	}
	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_OCU_FRACTION) {
		observed_channel_utilization_fraction_t *ocu;

		ocu = (observed_channel_utilization_fraction_t *)dp;
		if (*avail_len < sizeof(*ocu)) {
			return BCME_BUFTOOSHORT;
		}
		ocu->link_granularity = dar_params->link_granularity;
		ocu->link_granularity_bitmap = dar_params->link_granularity_bitmap;
		dp += sizeof(*ocu);
		dar_radio_attr->len += sizeof(*ocu);
		*pattrs_len += sizeof(*ocu);
		*avail_len -= sizeof(*ocu);
		*ie_len += sizeof(*ocu);
		*af_len += sizeof(*ocu);

		if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) &&
				dar_params->num_thresholds > 0) {
			int i;
			for (i = 0; i < link_weight; i++, thresh_idx++) {
				uint8 val = 0;
				if (thresh_idx < dar_params->num_thresholds) {
					val = (uint8)dar_params->thresholds[thresh_idx];
				}
				ret = memcpy_s(dp, *avail_len, &val, sizeof(val));
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("No space in buffer for thresholds\n");
					return BCME_BUFTOOSHORT;
				}
				dp += sizeof(val);
				*avail_len -= sizeof(val);
			}
			dar_radio_attr->len += link_weight;
			*pattrs_len += link_weight;
			*ie_len += link_weight;
			*af_len += link_weight;
		}
	}
	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_MPDU_STAT) {
		mpdu_count_statistics_t *mpdu = (mpdu_count_statistics_t *)dp;
		if (*avail_len < sizeof(*mpdu)) {
			return BCME_BUFTOOSHORT;
		}
		mpdu->report_granularity = dar_params->report_granularity;
		mpdu->report_granularity_bitmap = htod16(dar_params->report_granularity_bitmap);
		mpdu->link_granularity = dar_params->link_granularity;
		mpdu->link_granularity_bitmap = dar_params->link_granularity_bitmap;
		dp += sizeof(*mpdu);
		dar_radio_attr->len += sizeof(*mpdu);
		*pattrs_len += sizeof(*mpdu);
		*avail_len -= sizeof(*mpdu);
		*ie_len += sizeof(*mpdu);
		*af_len += sizeof(*mpdu);

		if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) &&
				dar_params->num_thresholds > 0) {
			int i;
			int count = report_weight * link_weight;
			for (i = 0; i < count; i++, thresh_idx++) {
				uint8 val = 0;
				if (thresh_idx < dar_params->num_thresholds) {
					val = (uint8)dar_params->thresholds[thresh_idx];
				}
				ret = memcpy_s(dp, *avail_len, &val, sizeof(val));
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("No space in buffer for thresholds\n");
					return BCME_BUFTOOSHORT;
				}
				dp += sizeof(val);
				*avail_len -= sizeof(val);
			}
			dar_radio_attr->len += count;
			*pattrs_len += count;
			*ie_len += count;
			*af_len += count;
		}
	}
	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_RTS_STAT) {
		rts_statistics_t *rts = (rts_statistics_t *)dp;
		if (*avail_len < sizeof(*rts)) {
			return BCME_BUFTOOSHORT;
		}
		rts->report_granularity = dar_params->report_granularity;
		rts->report_granularity_bitmap = htod16(dar_params->report_granularity_bitmap);
		rts->link_granularity = dar_params->link_granularity;
		rts->link_granularity_bitmap = dar_params->link_granularity_bitmap;
		dp += sizeof(*rts);
		dar_radio_attr->len += sizeof(*rts);
		*pattrs_len += sizeof(*rts);
		*avail_len -= sizeof(*rts);
		*ie_len += sizeof(*rts);
		*af_len += sizeof(*rts);

		if ((ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_THRESHOLD) &&
				dar_params->num_thresholds > 0) {
			int i;
			int count = report_weight * link_weight;
			for (i = 0; i < count; i++, thresh_idx++) {
				uint8 val = 0;
				if (thresh_idx < dar_params->num_thresholds) {
					val = (uint8)dar_params->thresholds[thresh_idx];
				}
				ret = memcpy_s(dp, *avail_len, &val, sizeof(val));
				if (ret != BCME_OK) {
					QOSMGMT_ERROR("No space in buffer for thresholds\n");
					return BCME_BUFTOOSHORT;
				}
				dp += sizeof(val);
				*avail_len -= sizeof(val);
			}
			dar_radio_attr->len += count;
			*pattrs_len += count;
			*ie_len += count;
			*af_len += count;
		}
	}
	if (ppb & DAR_RADIO_COUNTERS_PARAMETER_PRESENCE_BITS_FCS_FAILURE) {
		fcs_failure_statistics_t *fcs = (fcs_failure_statistics_t *)dp;
		if (*avail_len < sizeof(*fcs)) {
			return BCME_BUFTOOSHORT;
		}
		fcs->link_granularity = dar_params->link_granularity;
		fcs->link_granularity_bitmap = dar_params->link_granularity_bitmap;
		dp += sizeof(*fcs);
		dar_radio_attr->len += sizeof(*fcs);
		*pattrs_len += sizeof(*fcs);
		*avail_len -= sizeof(*fcs);
		*ie_len += sizeof(*fcs);
		*af_len += sizeof(*fcs);
	}

	return ret;
}

static int
qosmgmt_dar_build_request_actframe(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	actframe_entry_t *af_entry, qm_dar_params_t *dar_params,
	uint8 dialog_token, dar_req_attr_t **req_attr, int *pattrs_len)
{
	char *ioctl_buf = NULL;
	wl_action_frame_t *action_frame;
	wl_af_params_t *af_params;
	qos_mgmt_ie_t *qos_mgmt_ie;
	dar_af_req_t *dar_req;
	dar_req_attr_t *dar_req_attr;
	uint16 af_len = 0;
	uint16 ie_len = 0;
	uint16 avail_len = 0;
	uint16 used_len = 0;
	int ret = BCME_OK;

	QOSMGMT_TRACE("DAR params: subcmd=%s\n", dar_params->subcmd);
	QOSMGMT_TRACE(" request_id=%u, request_type=%u\n",
		dar_params->request_id, dar_params->request_type);
	QOSMGMT_TRACE(" measurement_duration=%u, number_of_measurements=%u\n",
		dar_params->measurement_duration, dar_params->number_of_measurements);
	QOSMGMT_TRACE(" parameter_presence_bitmap=%u, report_type=%u\n",
		dar_params->parameter_presence_bitmap, dar_params->report_type);
	QOSMGMT_TRACE(" report_granularity=%u, report_granularity_bitmap=0x%x\n",
		dar_params->report_granularity, dar_params->report_granularity_bitmap);
	QOSMGMT_TRACE(" link_granularity=%u link_granularity_bitmap=0x%x\n",
		dar_params->link_granularity, dar_params->link_granularity_bitmap);

	ASSERT(af_entry->actframe_buflen >= WLC_IOCTL_SMLEN);
	ioctl_buf = (char *)af_entry->actframe_buf;
	avail_len = af_entry->actframe_buflen;
	bzero(ioctl_buf, af_entry->actframe_buflen);

	if (avail_len < ((uint)strlen("actframe") + 1)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	strlcpy(ioctl_buf, "actframe", WLC_IOCTL_SMLEN);
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*af_params)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	avail_len -= OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	avail_len -= OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	if (avail_len < sizeof(*dar_req)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	dar_req = (dar_af_req_t *)&action_frame->data[0];
	avail_len -= sizeof(*dar_req);
	dar_req->category = DOT11_ACTION_CAT_VSP;
	(void)memcpy_s(dar_req->oui, sizeof(dar_req->oui), WFA_OUI, WFA_OUI_LEN);
	dar_req->oui_type = QOS_MGMT_AF_OUI_TYPE; /* OUI type: 1A */
	dar_req->oui_subtype = DAR_AF_REQ_OUI_SUBTYPE; /* OUI subtype */
	dar_req->dialog_token = dialog_token;
	af_len = DAR_REQUEST_AF_REQ_HDR_SIZE;

	if (avail_len < sizeof(*qos_mgmt_ie)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)(dar_req + 1);
	avail_len -= sizeof(*qos_mgmt_ie);
	qos_mgmt_ie->id = DOT11_MNG_VS_ID;
	(void)memcpy_s(qos_mgmt_ie->oui, sizeof(qos_mgmt_ie->oui), WFA_OUI, WFA_OUI_LEN);
	qos_mgmt_ie->oui_type = QOS_MGMT_VSIE_OUI_TYPE;
	ie_len += 4u;
	af_len += QOS_MGMT_IE_HDR_SIZE;

	if (avail_len < sizeof(*dar_req_attr)) {
		QOSMGMT_ERROR("No space in buffer\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	dar_req_attr = (dar_req_attr_t *)(qos_mgmt_ie + 1);
	*pattrs_len = sizeof(*dar_req_attr);
	avail_len -= sizeof(*dar_req_attr);
	ie_len += DAR_REQUEST_ATTR_SIZE;
	af_len += DAR_REQUEST_ATTR_SIZE;
	dar_req_attr->id = DAR_REQ_ATTR;
	dar_req_attr->len = DAR_REQUEST_ATTR_SIZE - TLV_HDR_LEN;
	dar_req_attr->request_id = dar_params->request_id;
	dar_req_attr->request_type = dar_params->request_type;
	dar_req_attr->measurement_duration = dar_params->measurement_duration;
	dar_req_attr->number_of_measurements = dar_params->number_of_measurements;

	if (!strncmp(dar_params->subcmd, "latency_stat", sizeof("latency_stat"))) {
		ret = _qosmgmt_dar_build_latency_stat_req_attr(dar_params, dar_req_attr,
			&avail_len, pattrs_len, &ie_len, &af_len);
		if (ret != BCME_OK) {
			goto fail;
		}
	} else if (!strncmp(dar_params->subcmd, "radio_stat", sizeof("radio_stat"))) {
		ret = _qosmgmt_dar_build_radio_stat_req_attr(dar_params, dar_req_attr,
			&avail_len, pattrs_len, &ie_len, &af_len);
		if (ret != BCME_OK) {
			goto fail;
		}
	}

	qos_mgmt_ie->len = ie_len;
	action_frame->len = htod16(af_len);

	/* return the dar_req_attr to the caller */
	*req_attr = dar_req_attr;

	return BCME_OK;

fail:
	return ret;
}

static int
qosmgmt_dar_send_request(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_dar_params_t *dar_params, uint8 dialog_token)
{
	actframe_entry_t *af_entry;
	int ret = BCME_OK;
	dar_req_attr_t *dar_req_attr = NULL;
	int attrs_len;

	/* Reject ADD if a session with this request_id is already active.
	 * Multiple DAR requests with same req id are not permitted for a STA.
	 */
	if (dar_params->request_type == DAR_REQ_TYPE_ADD) {
		qm_dar_entry_t *existing;

		if (dar_params->measurement_duration == 0) {
			QOSMGMT_ERROR("STA["MACF"] measurement_duration is 0; mandatory field\n",
				ETHER_TO_MACF(sta_e->ea));
			return BCME_BADARG;
		}

		existing = qosmgmt_dar_get_entry_by_id(sta_e,
				dar_params->request_id, DAR_TX, FALSE);
		if (existing != NULL) {
			QOSMGMT_ERROR("STA["MACF"] DAR TX session (request_id:%u) already "
				"exists (state:%u). REMOVE it before issuing a new ADD.\n",
				ETHER_TO_MACF(sta_e->ea), dar_params->request_id,
				existing->state);
			return BCME_BADARG;
		}

		/* MAX DAR STA entries reached - return */
		if (sta_e->dar_tx_count == 0 && qm_sta_list.dar_tx_sta_count >=
				QM_DAR_MAX_STA_ENTRIES) {
			QOSMGMT_ERROR("Max DAR TX STA entries (%u) reached.\n",
				QM_DAR_MAX_STA_ENTRIES);
			return BCME_NORESOURCE;
		}

		/* In a single STA MAX TX/RX active entries reached - return */
		if (sta_e->dar_tx_count >= QM_DAR_MAX_ENTRIES_PER_STA) {
			QOSMGMT_ERROR("STA["MACF"] Max DAR TX sessions (%u) reached.\n",
				ETHER_TO_MACF(sta_e->ea), QM_DAR_MAX_ENTRIES_PER_STA);
			return BCME_NORESOURCE;
		}
	}

	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, sta_e->ea.octet, QOSMGMT_DAR);

	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		return BCME_NOMEM;
	}

	ASSERT(dialog_token != 0);

	/* update DAR request actframe buffer */
	ret = qosmgmt_dar_build_request_actframe(qosmgmt, sta_e, af_entry,
		dar_params, dialog_token, &dar_req_attr, &attrs_len);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to update DAR request actframe, ret:%d\n", ret);
		goto fail;
	}

	/* transmit DAR request actframe */
	ret = qosmgmt_send_actionframe_entry(qosmgmt, af_entry);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to send DAR request actframe, ret:%d\n", ret);
		goto fail;
	}

	/* update dar database */
	ret = qosmgmt_dar_update_entry(qosmgmt, sta_e, dar_req_attr, attrs_len,
			dialog_token, DAR_TX);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to update DAR entry, ret:%d\n", ret);
		goto fail;
	}

	return BCME_OK;

fail:
	return ret;
}

static int
qosmgmt_dar_send_terminate_response(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_dar_params_t *dar_params)
{
	actframe_entry_t *af_entry;
	dar_af_resp_t *dar_resp = NULL;
	qos_mgmt_ie_t *qos_mgmt_ie = NULL;
	dar_resp_attr_t *dar_resp_attr = NULL;
	char *ioctl_buf = NULL;
	int used_len;
	int avail_len;
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	uint16 af_len = 0;
	uint16 ie_len = 0;
	int ret = BCME_OK;
	qm_dar_entry_t *dar_e;

	/* Verify the session exists before terminating */
	dar_e = qosmgmt_dar_get_entry_by_id(sta_e, dar_params->request_id, DAR_RX, FALSE);
	if (!dar_e) {
		QOSMGMT_ERROR("STA["MACF"] DAR RX session (request_id:%u) not found to terminate\n",
			ETHER_TO_MACF(sta_e->ea), dar_params->request_id);
		return BCME_NOTFOUND;
	}

	af_entry = qosmgmt_add_actframe_entry(qosmgmt, sta_e->ifname, sta_e->ea.octet, QOSMGMT_DAR);
	if (af_entry == NULL) {
		QOSMGMT_ERROR("can't allocate entry\n");
		return BCME_NOMEM;
	}

	ASSERT(af_entry->actframe_buflen >= WLC_IOCTL_SMLEN);
	ioctl_buf = (char *)af_entry->actframe_buf;
	avail_len = af_entry->actframe_buflen;
	bzero(ioctl_buf, af_entry->actframe_buflen);

	if (avail_len < ((uint)strlen("actframe") + 1)) {
		QOSMGMT_ERROR("No space in buffer, actframe\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	strlcpy(ioctl_buf, "actframe", WLC_IOCTL_SMLEN);
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*af_params)) {
		QOSMGMT_ERROR("No space in buffer, af_params\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	af_params = (wl_af_params_t *)(ioctl_buf + used_len);
	avail_len -= OFFSETOF(wl_af_params_t, action_frame);

	action_frame = &af_params->action_frame;
	avail_len -= OFFSETOF(wl_action_frame_t, data);

	af_params->channel = 0;
	af_params->dwell_time = htod32(-1);
	eacopy(af_entry->stamac.octet, action_frame->da.octet);
	action_frame->packetId = af_entry->packetId;

	if (avail_len < sizeof(*dar_resp)) {
		QOSMGMT_ERROR("No space in buffer, dar_resp\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	dar_resp = (dar_af_resp_t *)&action_frame->data[0];
	avail_len -= sizeof(*dar_resp);
	dar_resp->category = DOT11_ACTION_CAT_VSP;
	(void)memcpy_s(dar_resp->oui, sizeof(dar_resp->oui), WFA_OUI, WFA_OUI_LEN);
	dar_resp->oui_type = QOS_MGMT_AF_OUI_TYPE; /* OUI type: 1A */
	dar_resp->oui_subtype = DAR_AF_RESP_OUI_SUBTYPE; /* OUI subtype */
	dar_resp->dialog_token = 0; /* Unsolicited response has dialog_token = 0 */
	af_len = DAR_RESP_AF_RESP_HDR_SIZE;

	if (avail_len < sizeof(*qos_mgmt_ie)) {
		QOSMGMT_ERROR("No space in buffer, qos_mgmt_ie\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	qos_mgmt_ie = (qos_mgmt_ie_t *)(dar_resp + 1);
	avail_len -= sizeof(*qos_mgmt_ie);
	qos_mgmt_ie->id = DOT11_MNG_VS_ID;
	(void)memcpy_s(qos_mgmt_ie->oui, sizeof(qos_mgmt_ie->oui), WFA_OUI, WFA_OUI_LEN);
	qos_mgmt_ie->oui_type = QOS_MGMT_VSIE_OUI_TYPE;
	ie_len += 4u;
	af_len += QOS_MGMT_IE_HDR_SIZE;

	if (avail_len < sizeof(*dar_resp_attr)) {
		QOSMGMT_ERROR("No space in buffer, dar_resp_attr\n");
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	dar_resp_attr = (dar_resp_attr_t *)(qos_mgmt_ie + 1);
	avail_len -= sizeof(*dar_resp_attr);
	ie_len += DAR_RESP_ATTR_SIZE;
	af_len += DAR_RESP_ATTR_SIZE;
	dar_resp_attr->id = DAR_RESP_ATTR;
	dar_resp_attr->len = 2u;
	dar_resp_attr->request_id = dar_params->request_id;
	dar_resp_attr->status_code = DAR_RESP_ATTR_TERMINATE; /* 255 */

	qos_mgmt_ie->len = ie_len;
	action_frame->len = htod16(af_len);

	/* transmit DAR resp actframe */
	ret = qosmgmt_send_actionframe_entry(qosmgmt, af_entry);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("Failed to send DAR terminate resp actframe, ret:%d\n", ret);
		qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
			(char *)&af_entry->stamac, af_entry->type);
		return ret;
	}

	/* Find the RX entry and delete it since we terminated the exchange */
	qosmgmt_dar_cancel_timer(qosmgmt, dar_e);
	qosmgmt_dar_entry_del(sta_e, dar_e);

	if (sta_e->dar_rx_count == 0) {
		ASSERT(qm_sta_list.dar_rx_sta_count > 0);
		qm_sta_list.dar_rx_sta_count--;
	}

	if ((sta_e->dar_rx_list == NULL) &&
		(sta_e->dar_tx_list == NULL)) {
		sta_e->sta_cap &= ~WL_QOSMGMT_DAR;
		ASSERT(qm_sta_list.dar_sta_count > 0);
		qm_sta_list.dar_sta_count--;

		/* Free station entry if sta_cap is zero */
		qosmgmt_free_sta_entry(sta_e->ea.octet);
	}

	return BCME_OK;

fail:
	qosmgmt_delete_actframe_entry(qosmgmt, af_entry->ifname,
		(char *)&af_entry->stamac, af_entry->type);
	return ret;
}

static int
qosmgmt_dar_send_request_terminate(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	qm_dar_entry_t *dar_e)
{
	qm_dar_params_t dar_params;
	uint8 dialog_token;

	bzero(&dar_params, sizeof(dar_params));
	dar_params.request_id = dar_e->request_id;
	dar_params.request_type = DAR_REQ_TYPE_REMOVE;

	/* dialog token cannot be zero */
	qosmgmt->dar_dialog_token %= 255u;
	dialog_token = ++qosmgmt->dar_dialog_token;

	return qosmgmt_dar_send_request(qosmgmt, sta_e, &dar_params, dialog_token);
}

int
qosmgmt_dar_reload_terminate_sta(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e)
{
	qm_dar_entry_t *dar_e, *next;
	qm_dar_params_t dar_params;
	bool had_rx = (sta_e->dar_rx_list != NULL);

	/* TX: AP is the initiator - Request/Remove; success auto-clears the
	 * cap and frees sta_e once both lists are empty.
	 */
	dar_e = sta_e->dar_tx_list;
	while (dar_e != NULL) {
		next = dar_e->next;
		qosmgmt_dar_send_request_terminate(qosmgmt, sta_e, dar_e);
		dar_e = next;
	}

	if (!had_rx) {
		/* no RX entries - sta_e already freed once all TX entries were removed */
		return BCME_OK;
	}

	/* RX: send_terminate_response() self-cleans dar_e/cap/sta_e on success. */
	dar_e = sta_e->dar_rx_list;
	while (dar_e != NULL) {
		next = dar_e->next;
		bzero(&dar_params, sizeof(dar_params));
		dar_params.request_id = dar_e->request_id;
		qosmgmt_dar_send_terminate_response(qosmgmt, sta_e, &dar_params);
		dar_e = next;
	}

	return BCME_OK;
}

int
qosmgmt_dar_user_cmd_cli(qosmgmt_t *qosmgmt, void *pkt, int pktlen)
{
	char ifname[IFNAMSIZ];
	int ret = BCME_OK;
	bcm_xtlv_t *xtlv;
	qm_sta_entry_t *sta_e;
	qm_dar_params_t *dar_params;
	char *subcmd = NULL;

	if (pkt == NULL) {
		ret = BCME_BADARG;
		goto fail;
	}

	if (pktlen < sizeof(*xtlv)) {
		QOSMGMT_ERROR("invalid dar command frame, len:(%d < %d)\n",
			pktlen, (uint)sizeof(*xtlv));
		ret = BCME_BADLEN;
		goto fail;
	}
	xtlv = (bcm_xtlv_t *)pkt;
	pktlen -= sizeof(*xtlv);

	if (pktlen < sizeof(*dar_params)) {
		QOSMGMT_ERROR("invalid dar command frame, len:(%d < %d)\n",
			pktlen, (uint)sizeof(*dar_params));
		ret = BCME_BADLEN;
		goto fail;
	}
	dar_params = (qm_dar_params_t *)(xtlv + 1);
	pktlen -= sizeof(*dar_params);

	if (dar_params->num_thresholds > QM_DAR_MAX_THRESHOLDS) {
		QOSMGMT_ERROR("invalid dar command frame, num_thresholds:(%d > %d)\n",
			dar_params->num_thresholds, QM_DAR_MAX_THRESHOLDS);
		ret = BCME_BADARG;
		goto fail;
	}

	ret = qosmgmt_get_connected_ap_ifname(qosmgmt, &dar_params->ea, ifname);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("STA["MACF"] not locally associated\n",
			ETHER_TO_MACF(dar_params->ea));
		goto fail;
	}

	QOSMGMT_TRACE("STA["MACF"] associated at ifname:%s\n",
		ETHER_TO_MACF(dar_params->ea), ifname);

	sta_e = qosmgmt_get_sta_entry(dar_params->ea.octet, ifname, TRUE);
	if (!sta_e) {
		QOSMGMT_ERROR("Sta: "MACF" don't support DAR\n",
			ETHER_TO_MACF(dar_params->ea));
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	subcmd = dar_params->subcmd;

	if (!strncmp(subcmd, "latency_stat", sizeof("latency_stat")) ||
		!strncmp(subcmd, "radio_stat", sizeof("radio_stat"))) {
		if (dar_params->role == DAR_ROLE_RESPONDER) {
			if (dar_params->request_type == DAR_REQ_TYPE_REMOVE) {
				/* APUT is responder and wants to terminate measurement exchange */
				/* Send unsolicited DAR Response with Status Code=255(Terminate) */
				ret = qosmgmt_dar_send_terminate_response(qosmgmt, sta_e,
					dar_params);
			} else {
				QOSMGMT_ERROR("Invalid request_type %d for responder role\n",
					dar_params->request_type);
				ret = BCME_BADARG;
				goto fail;
			}
		} else {
			/* dialog token cannot be zero */
			qosmgmt->dar_dialog_token %= 255u;

			ret = qosmgmt_dar_send_request(qosmgmt, sta_e, dar_params,
				++qosmgmt->dar_dialog_token);
		}
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("Failed to send DAR request/response, ret:%d\n", ret);
			goto fail;
		}
	} else if (!strncmp(subcmd, "latency_report", sizeof("latency_report")) ||
		!strncmp(subcmd, "radio_report", sizeof("radio_report"))) {
		qosmgmt->dar_request_id = dar_params->request_id;
	}

	return BCME_OK;

fail:
	return ret;
}
