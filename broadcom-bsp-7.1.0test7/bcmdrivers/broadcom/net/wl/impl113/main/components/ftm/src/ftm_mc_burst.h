/*
 * Proxd internal interface - burst manager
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
 * $Id: ftm_mc_burst.h 879318 2026-09-18 20:17:53Z $
 */

#ifndef _ftm_mc_burst_h_
#define _ftm_mc_burst_h_

#include <typedefs.h>
#include <wlc_types.h>

#include "ftm_svc.h"
#include "ftm_vs.h"

#define FTM_MC_BURST_UNIT(_burstp) WLCWLUNIT((_burstp)->wlc)
#define FTM_MC_NSS 1
#define FTM_MC_MCS 0

#define FTM_MC_DEFAULT_TX_RATE			12u		/* 6 Mbps */

/* CSI processing separation timing per bandwidth */
#ifndef FTM_MC_SEP_CSI_20MHZ
#define FTM_MC_SEP_CSI_20MHZ	2500u
#endif /* FTM_MC_SEP_CSI_20MHZ */
#ifndef FTM_MC_SEP_CSI_40MHZ
#define FTM_MC_SEP_CSI_40MHZ	2750u
#endif /* FTM_MC_SEP_CSI_40MHZ */
#ifndef FTM_MC_SEP_CSI_80MHZ
#define FTM_MC_SEP_CSI_80MHZ	3400u
#endif /* FTM_MC_SEP_CSI_80MHZ */
#ifndef FTM_MC_SEP_CSI_160MHZ
#define FTM_MC_SEP_CSI_160MHZ	4800u
#endif /* FTM_MC_SEP_CSI_160MHZ */

typedef struct ftm_mc_burst ftm_mc_burst_t;

struct ftm_mc_burst_config {
	chanspec_t		chanspec;
	uint16			rsvd;			/* chanspec expansion */
	uint32			tx_power;
	ratespec_t		ratespec;		/* override */
	wl_ftm_intvl_t	duration;		/* activity */
	wl_ftm_intvl_t	ftm_sep;		/* separation (incl retry) */
	wl_ftm_intvl_t	timeout;		/* for peer response */
	uint16			num_ftm;
	uint8			ftm_retries;
	uint8			ftm_req_retries;	/* request retries */
	struct ether_addr	cur_ether_addr;		/* source address for Tx */
	struct ether_addr	bssid;
};

enum {
	FTM_MC_BURST_SESSION_STATE_LAST_BURST	=	0x00000001,
	FTM_MC_BURST_SESSION_STATE_MAX		=	0xffffffff
};
typedef uint16 ftm_mc_burst_session_state_flags_t;

/* Used for passing parameters from proto or local configration
 * for burst initialization.
 */
struct ftm_mc_burst_params {
	wl_proxd_method_t         method;
	wl_ftm_session_flags_t    flags;
	wlc_bsscfg_t              *bsscfg;
	const ftm_burst_t         *configp; /* TODO: revisit for cleanup */
	/* incoming req info, if any (on target), req points to unprocessed body */
	const uint8               *req;
	uint16                    req_len;
	const wlc_d11rxhdr_t      *req_wrxh;
	ratespec_t                rspec;
	uint64                    start_tsf;
	uint8                     dialog;
	ftm_mc_burst_session_state_flags_t	sn_state_flags;
};
typedef struct ftm_mc_burst_params ftm_mc_burst_params_t;

/* callback support */
ftm_frame_type_t ftm_mc_burst_get_ftype(uint8 tof_type);
/* all callbacks return BCME_ status codes unless otherwise specified */

uint8 ftm_mc_burst_get_tof_txcnt(ftm_session_t *sn);

/* create a burst */
ftm_mc_burst_t* ftm_mc_burst_create(wlc_info_t *wlc, void *ctx);

/* initialize the burst, with specified parameters - params not guaranteed to be valid
 * when burst starts, but config is  (for efficiency). re-initialize burst parameters
 * during switch.
 */
int ftm_mc_burst_init(ftm_mc_burst_t *burst, const ftm_mc_burst_params_t *params);

/* suspend a burst e.g. caller may request delay */
int ftm_mc_burst_suspend(ftm_mc_burst_t *burst);

/* receive a measurement frame - body and body_len indicate remaining length after
 * method has processed the frame. timestamps from peer are provided in tsinfo. tod/toa
 * may overflow 48-bits (e.g. ftm not-continuous bit in error)
 */
int ftm_mc_burst_rx(ftm_mc_burst_t *burst, wlc_bsscfg_t *bsscfg,
	const dot11_management_header_t *hdr,
	const uint8 *body, int body_len,
	const wlc_d11rxhdr_t *wrxh, ratespec_t rspec,
	const ftm_tsinfo_t *tsinfo);

/* Clear tx delay free flag for a burst */
void ftm_mc_burst_txdone_clear(ftm_mc_burst_t **burst);

/* destroy a burst */
void ftm_mc_burst_destroy(ftm_mc_burst_t **burst);

/* cancel an existing burst */
int ftm_mc_burst_cancel(ftm_mc_burst_t* burstp, wl_ftm_status_t reason);

/* request burst resources */
int ftm_mc_burst_activate(ftm_mc_burst_t* burstp, bool avbts_flag);
/* release burst resources */
void ftm_mc_burst_deactivate(ftm_mc_burst_t* burstp);

/* dump a burst */
void ftm_mc_burst_dump(const ftm_burst_pvt_t *burst, struct bcmstrbuf *b);

/* note on collect, debugging
 * ftm_mc_burst may implement debugging/collect support by adding appropriate vendor
 * attributes to tx and processing vendor attributes from rx
 */

void ftm_mc_burst_process_tx_rx_status(wlc_info_t *wlc, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc, d11rxhdr_t *rxh, struct ether_addr *peer);

enum {
	TOF_SEQ_NONE            = 0
};
typedef uint8 ftm_mc_burst_seq_state_t;

int ftm_mc_burst_notif_cb(ftm_burst_notify_info_t *bni);

/* below are some MC burst helper accessor functions */
/* TODO: try to eliminate the need for these by considlidate with ftm_state */
uint8 ftm_mc_burst_get_totfrmcnt(ftm_session_t *sn);
void ftm_mc_burst_set_totfrmcnt(ftm_session_t *sn, uint8 totfrmcnt);
/* helper function called by VSI up update burstp flags. Returns resulting flags. */
wl_ftm_session_flags_t ftm_mc_burst_update_session_flags(ftm_session_t *sn,
	wl_ftm_session_flags_t mask, bool set);
int ftm_mc_burst_get_core(ftm_session_t *sn);
bool ftm_mc_burst_active(ftm_session_t *sn);

enum ftm_burst_notify_type {
	FTM_BURST_NOTIFY_TYPE_PREP_TX		= 1,	/* prior to queueing FTM frame */
	FTM_BURST_NOTIFY_TYPE_POST_TX		= 2,	/* after queue FTM frame before txstatus */
	FTM_BURST_NOTIFY_TYPE_TXSTATUS		= 3,	/* for txcomplete pcb */
	FTM_BURST_NOTIFY_TYPE_RX_FTMR		= 4,	/* Received FTMR */
	FTM_BURST_NOTIFY_TYPE_RX_FTM		= 5,	/* Received FTM */
	FTM_BURST_NOTIFY_TYPE_CSI_TS		= 6,	/* Received TS From CSI Data */
	FTM_BURST_NOTIFY_TYPE_TXSTATUS_RETRYMAX = 7,	/* too many retry */
	FTM_BURST_NOTIFY_TYPE_PRE_BURST_START	= 8,	/* RSTA pre FTMR recevied notif */
	FTM_BURST_NOTIFY_TYPE_LAST
};
typedef uint8 ftm_burst_notify_type_t;

/* Notify mc/mc_burst layer of the proto layer operations related to a burst */
typedef struct ftm_burst_notify_info {
	ftm_burst_notify_type_t		type;		/* notification type */
	uint8				PAD[3];
	ftm_session_t			*sn;
	ftm_report_info_t		*fri;
	wl_ftm_status_t			proto_status;	/* input: proto->burst_sm */
	wl_ftm_status_t			burst_status;	/* output: burst_sm->proto */
} ftm_burst_notify_info_t;

#define FTM_BURST_NOTIFY_INFO_INIT(_bni, _sn, _fri, _type, _status) do { \
	(_bni)->sn = (_sn); \
	(_bni)->fri = (_fri); \
	(_bni)->type = (_type); \
	(_bni)->proto_status = (_status); \
	(_bni)->burst_status = WL_PROXD_E_OK; \
} while (0)
#endif /* _ftm_mc_burst_h_ */
