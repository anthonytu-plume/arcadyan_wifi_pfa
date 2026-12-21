/* Data stall detection health check module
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wlc_hc_sounding.h 879349 2026-09-21 08:19:32Z $
 */

/* This has to hold module specifc call back
 */

#ifndef _HC_SOUNDING_H
#define _HC_SOUNDING_H

#include <typedefs.h>

#if defined(WL_HC_SOUNDING)

/* Threshold to trigger fatal error if stall detected for 10 seconds in a row */
#ifndef WLC_SOUNDING_THRESHOLD
#define WLC_SOUNDING_THRESHOLD    10
#endif

/* Threshold to trigger fatal error if total stall count exceeds: Disabled by default */
#ifndef WLC_SOUNDING_THRESHOLD_TOTAL
#define WLC_SOUNDING_THRESHOLD_TOTAL    0
#endif

/* Lower byte(b[0:7]) for global configurations/settings for the module:.
*  Will be saved into the relevant state variables of the module.
*  For these fields, IOVAR should be issued with values less than 0xFF(255).
*/
#define WLC_SOUNDING_FLAGS_CFG_MASK           0x00FF
#define WLC_SOUNDING_FLAGS_CFG_SHIFT          0

#define WLC_SOUNDING_FLAGS_CFG_ENABLE_MASK    0x01
#define WLC_SOUNDING_FLAGS_CFG_DISABLE        0x00
#define WLC_SOUNDING_FLAGS_CFG_ENABLE         0x01

#define WLC_SOUNDING_FLAGS_CFG_TRAP_MASK      0x02
#define WLC_SOUNDING_FLAGS_CFG_TRAP_EVENT     0x00
#define WLC_SOUNDING_FLAGS_CFG_TRAP_ASSERT    0x02

#define WLC_SOUNDING_FLAGS_CFG_DEFAULTS \
		(WLC_SOUNDING_FLAGS_CFG_ENABLE | WLC_SOUNDING_FLAGS_CFG_TRAP_EVENT)

/* Upper byte(b[8:15]) for debugging / verification testing purpose only */
#define WLC_SOUNDING_FLAGS_DBG_MASK           0xFF00
#define WLC_SOUNDING_FLAGS_DBG_SHIFT          8

#define WLC_SOUNDING_FLAGS_DBG_TRACE_MASK     (0x01 << WLC_SOUNDING_FLAGS_DBG_SHIFT)
#define WLC_SOUNDING_FLAGS_DBG_TRACE_DIS      (0x00 << WLC_SOUNDING_FLAGS_DBG_SHIFT)
#define WLC_SOUNDING_FLAGS_DBG_TRACE_EN       (0x01 << WLC_SOUNDING_FLAGS_DBG_SHIFT)

#define WLC_SOUNDING_FLAGS_DBG_FORCE_MASK     (0x80 << WLC_SOUNDING_FLAGS_DBG_SHIFT)
#define WLC_SOUNDING_FLAGS_DBG_TRAP_NOFORCE   (0x00 << WLC_SOUNDING_FLAGS_DBG_SHIFT)
#define WLC_SOUNDING_FLAGS_DBG_TRAP_FORCE     (0x80 << WLC_SOUNDING_FLAGS_DBG_SHIFT)

/* Could be false alarm at some cornor-case timing:
*  In case d11 cnts snapshot is taken between NDPA and the following steered/TxBF frame(s).
*/
#ifndef WLC_SOUNDING_MIN_STALL_CNT
#define WLC_SOUNDING_MIN_STALL_CNT    1
#endif

#ifndef WLC_HC_SOUNDING_DEBUG_EXT
#define WLC_HC_SOUNDING_DEBUG_EXT   0
#endif

#define WLC_SOUNDING_IOV_STALL_THRESHOLD        1
#define WLC_SOUNDING_IOV_STALL_THRESHOLD_TOTAL  2
#define WLC_SOUNDING_IOV_STALL_FLAGS            3

/** Holds d11 counters
 * Read directly from SHM.
*/
typedef struct wlc_sounding_d11_counters
{
	uint16 txndpa;     /* M_TXNDPA_CNT */
	uint16 txndp;      /* M_TXNDP_CNT */
	uint16 txbfm;      /* M_TXBFM_CNT */
	uint16 txbfpoll;   /* M_TXBFPOLL_CNT */
	uint16 rxsfucast;  /* M_RXSFUCAST_CNT */
	uint16 exprxsf;    /* M_NDPAUSR_CNT */
} wlc_sounding_d11_counters_t;

typedef struct wlc_sounding_hc_counters
{
	uint16 agg_icf;			/* M_AICF_CNT #icf sent for DL */
	uint16 data_stall_tx;	/* fn(M_MLO_ARESPRMT_CNT, M_MLO_EXTOVLP_AGRCNT) */
	uint16 data_stall_fail;	/* M_MLO_AICFRRSP_CNT */
	uint16 trg_icf;			/* M_TICF_CNT #icf sent for trigger */
	uint16 trg_stall_tx;	/* fn(M_MLO_TRESPRMT_CNT, M_MLO_EXTOVLP_TRGCNT) */
	uint16 trg_stall_fail;	/* M_MLO_TICFRRSP_CNT */
	uint16 snd_icf;			/* M_SICF_CNT #icf sent for sounding */
	uint16 snd_stall_tx;	/* fn(M_MLO_SRESPRMT_CNT, M_MLO_EXTOVLP_SNDCNT) */
	uint16 snd_stall_fail;	/* M_MLO_SICFRRSP_CNT */
} wlc_sounding_hc_counters_t;

typedef struct wlc_sounding_counters
{
	/* Sounding stall counters - consecutive & total */
	uint16 snd_stall_consecutive;
	uint16 snd_stall_total;

	/* flag to indicate wl dump_clear txbf issued */
	bool dump_cleared;

	/* D11 cnts read from SHM */
	wlc_sounding_d11_counters_t d11_cnts;
	/* Health check cnts read from SHM */
	wlc_sounding_hc_counters_t hc_cnts;

	/* implicit TxBF used in total (from TxBF module) */
	uint16 imp_used_tot;
	/* implicit TxBF low in total (from TxBF module) */
	uint16 imp_low_tot;
	/* MURTS consecutive stall */
	uint16 murts_stall_consecutive;
} wlc_sounding_counters_t;

typedef struct wlc_sounding_info {
	wlc_info_t * wlc;

	/* sounding stall count threshold to trigger failure */
	uint32 stall_threshold_consecutive;
	uint32 stall_threshold_total;

	/* flags for debugging and/or verification test purpose only.
	*  Bit-masks for b[0:7] for configurations/settings;
	*  - The internal state variable(s) will get updated accordingly.
	*   b[00]: 1 = Enabled (default); Disable, otherwise.
	*   b[01]: 1 = Trigger crash dump through ASSERT(0) (default); HC framework, otherwise.
	*  Bit-masks for b[8:15] for temporary changes; referenced directly
	*   b[08]: 1 = Print out trace messages. No traces, otherwise.
	*   b[15]: 1 = Trigger crash dump forcibly.
	*/
	uint32 flags;

	/* Sounding health check client module is enabled by default.
	*  Can be disabled (WLC_SOUNDING_FLAGS_CFG_DISABLE).
	*/
	uint8 enabled;

	/* How to generate crash dump:
	*  Use ASSERT(0) statement (default) or
	*  Use health check framework HEALTH_CHECK_STATUS_TRAP
	*/
	uint8 trap_dump;

	/* Indicating HEALTH_CHECK_STATUS_TRAP has already returned to health check framework.
	*  Used to surpress any following events while dump process is still in progress.
	*  Effective only when using HC framework: (i.e., ASSERT(0) is NOT used).
	*/
	bool trap_triggered;

	/* Sounding counters given validation period */
	wlc_sounding_counters_t *counters;

	uint32  event_mask;
} wlc_sounding_info_t;

/* Attach the sounding as module. */
extern wlc_sounding_info_t *wlc_sounding_attach(wlc_info_t *wlc);

/* Detach the sounding module. */
extern void wlc_sounding_detach(wlc_sounding_info_t *sounding);

/* Reset sounding statemachine */
extern int wlc_hc_sounding_reset_cntrs(wlc_info_t *wlc);

/* Set the dump_cleared flag to avoid unwanted false alarm
 * inform sounding health check module that'wl dump_clear txbf' has been issued.
 */
extern void wlc_hc_sounding_set_dumpclear(wlc_info_t *wlc);

/* Sounding health check IOVar handler. */
extern int wlc_hc_sounding_set(void *ctx, const uint8 *buf, uint16 type, uint16 len);
extern int wlc_hc_sounding_get(wlc_info_t *wlc, wlc_if_t *wlcif,
	bcm_xtlv_t *params, void *out, uint o_len);

extern int32
wlc_sounding_params(wlc_sounding_info_t *sounding_info, bool set, int param, int value);

#endif /* WL_HC_SOUNDING */

#endif /* _HC_SOUNDING_H */
