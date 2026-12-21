/*
 * Smart Antenna System (SAS)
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
 * $Id: wlc_sas.c 879556 2026-09-24 19:01:15Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <wl_dbg.h>
#include <d11.h>
#include <wlc_types.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_key.h>
#include <wlc_bsscfg.h>
#include <wlc_cfg.h>
#include <wlc.h>
#include <wlc_tx.h>
#include <wlc_addrmatch.h>
#include <wlc_alloc.h>
#include <wlc_scb.h>
#include <wlc_sas.h>
#include <wlc_rate_sel.h>
#include <wlc_scb_ratesel.h>
#include <wlc_txc.h>
#include <wlc_stf.h>
#include <wlc_ratelinkmem.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_dump.h>
#include <wlc_event_utils.h>
#include <wlc_txs.h>
#include <wlc_event.h>
#include <bcmwifi_rspec.h>
#include <bcmstdlib_s.h>
#include <wlc_apps.h>

#define WLSAS_CAP(wlc) (D11REV_GE(wlc->pub->corerev, 141))

/* Extra control over SAS trace messages. To enable debug tracing,
 * enable the sas flag in emsglevel and set one or more of the following bits
 * in the sas_trace_mask iovar. */
enum e_sas_trace
{
	SAS_TRC_ERROR = 0x1,
	SAS_TRC_INFO  = 0x2,
	SAS_TRC_DEBUG = 0x4,
	SAS_TRC_UCODE = 0x8,
};

/* SAS module trace macros */
static uint32 wl_sas_dbg = SAS_TRC_ERROR;

#define WL_SAS_ERROR(args) do {if (wl_sas_dbg & SAS_TRC_ERROR) {WL_SAS(args);}} while (0)
#define WL_SAS_INFO(args)  do {if (wl_sas_dbg & SAS_TRC_INFO) {WL_SAS(args);}} while (0)
#define WL_SAS_DEBUG(args) do {if (wl_sas_dbg & SAS_TRC_DEBUG) {WL_SAS(args);}} while (0)
#define WL_SAS_UCODE(args) do {if (wl_sas_dbg & SAS_TRC_UCODE) {WL_SAS(args);}} while (0)

/* Minimum length for antenna index buffer. 6 bytes for STA
 * MAC address, 4 bytes for a rate, 2 bytes for AI for that rate.
 * Buffer must be longer to set or get multiple {rate, AI} pairs
 * at once. */
#define SAS_AI_MIN_LEN  12

/* Minimum length of SAS training request.
 * version (2) + reserved (2)  +
 * Ethernet addr of client (6) +
 * AI (2) +
 * pkts per rate (2) +
 * pkt payload len (2) +
 * 1 ratespec (4)     */
#define SAS_TR_REQUEST_MIN_LEN 20

/* Minimum length for buffer to retrieve SAS training results.
 * version (2) + reserved (2)  +
 * AI (2), ready (2), plus >= 16 bytes per report. 1 report min. */
#define SAS_TR_RESULTS_MIN_LEN 24

/* The code that builds the tx descriptor can present to SAS over 1000 unique
 * ratespecs. The effectiveness of a particular AI is probably not affected
 * by some of the options in a ratespec. So SAS only matches on certain fields in
 * the rspec, significantly reducing the number of rates a SAS application
 * must configure. This mask defines those fields. */
#define SAS_RSPEC_MASK (WL_RSPEC_ENCODING_MASK | WL_RSPEC_RATE_MASK)

/* Default size of RSSI change that triggers RSSI change event. dB. */
#define SAS_RSSI_DELTA_DEFAULT  9

/* Number of consecutive out of bounds samples that triggers an RSSI change event. */
#define SAS_OOB_DELTA_CNT_DEF   5

/* Maximum number of nodes in client-specific AVL tree of RSSI history, indexed by AI. */
#define SAS_AI_TREE_MAX 256

#define SAS_TR_PKT_LEN (sizeof(struct dot11_header)+1)

/* SAS training packet access class */
#define SAS_TR_PKT_AC  AC_BE

/* SAS training packet priority */
#define SAS_TR_PKT_PRIO  PRIO_8021D_BE

/* FIFO used to transmit SAS training packets */
#define SAS_TR_PKT_FIFO  TX_AC_BE_BK_FIFO

/* Select entry 4 as the training entry */
#define SAS_TR_RATE_INDEX	0x4

#define SAS_WINDOW_SZ 8

/* GPIO pins */
#define SAS_GPIO_UNSET		0x0
#define SAS_GPIO_MAX		0xf

enum e_sas_ratemem_type
{
	SAS_RM_DEFAULT_AI = 1,
	SAS_RM_SPECIFIC_AI = 2,
	SAS_RM_TRAINING_AI = 3,
	SAS_RM_3 = 4,
};

enum {
	IOV_SAS_DEFAULT_AI,        /* get/set per-radio default smart antenna index */
	IOV_SAS_RATESPEC_MASK,     /* get/set the ratespec mask */
	IOV_SAS_TRACE_MASK,        /* Enable specific SAS debug traces */
	IOV_SAS_SPECIFIC_AI,       /* get/set client-specific AIs */
	IOV_SAS_ENABLE,            /* Enable or disable SAS */
	IOV_SAS_TRAIN,             /* Send a sequence of SAS training packets */
	IOV_SAS_REPORTS,           /* Retrieve training results */
	IOV_SAS_GPIO_DATA,         /* get/set GPIO for SAS data */
	IOV_SAS_GPIO_CLK,          /* get/set GPIO for SAS clock */
	IOV_SAS_GPIO_SELECT,       /* get/set GPIO for SAS select */
};

static const bcm_iovar_t sas_iovars[] = {
	{"sas_default_ai", IOV_SAS_DEFAULT_AI,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT16, 0
	},
	{"sas_ratespec_mask", IOV_SAS_RATESPEC_MASK,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT32, 0
	},
	{"sas_dbg", IOV_SAS_TRACE_MASK,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT32, 0
	},
	{"sas_antenna_index", IOV_SAS_SPECIFIC_AI,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_BUFFER, SAS_AI_MIN_LEN
	},
	{"sas_enable", IOV_SAS_ENABLE,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_BOOL, 0
	},
	{"sas_training", IOV_SAS_TRAIN,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_BUFFER, SAS_TR_REQUEST_MIN_LEN
	},
	{"sas_training_results", IOV_SAS_REPORTS,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_BUFFER, SAS_TR_RESULTS_MIN_LEN
	},
	{"sas_gpio_data", IOV_SAS_GPIO_DATA,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT32, 0
	},
	{"sas_gpio_clk", IOV_SAS_GPIO_CLK,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT32, 0
	},
	{"sas_gpio_select", IOV_SAS_GPIO_SELECT,
		(IOVF_BSSCFG_AP_ONLY), 0, IOVT_UINT32, 0
	},
	{NULL, 0, 0, 0, 0, 0}
};

typedef struct sas_rate {

	/* Used as link in rates list in sas_scb_t. */
	struct sas_rate *next;

	/* A rate, encoded as a ratespec. */
	ratespec_t rspec;

	/* Antenna index for this rate */
	uint16 ai;

	/* Number of times the AI for this rate was written to
	 * a tx descriptor. Not necessary number of packets sent on this
	 * AI, since AIs are assigned to fallback rates that may not be used. */
	uint16 hit_cnt;

} sas_rate_t;

/* Training report for a specific rate. Used to create a list of
 * results in the rate_rpts list below. */
typedef struct sas_rate_result {

	/* Used as link in rate_rpts. */
	struct sas_rate_result *next;

	/* Rate at which training packets were sent */
	ratespec_t rspec;

	/* Transmit attempts. The number of training packets SAS attempted
	 * to send at this rate. */
	uint16 tx_attempts;

	/* Transmit status reports. The number of transmit status reports
	 * captured. (calls to wlc_dotxstatus()) that SAS intercepted for a
	 * training packet in this group.) */
	uint16 tx_status_cnt;

	/* Number of transmit retries reported for training packets sent at this rate.
	 * A retry does not include the original transmit attempt for a packet. */
	uint16 tx_retries;

	/* Number of training packets at this rate that were not acknowledged. */
	uint16 tx_noack;

	/* The sum of RSSI values for each antenna in all of the transmit status
	 * reports for this rspec. The average RSSI for a given antenna is
	 * rssi_sum / ( tx_status_cnt - tx_noack ) . */
	int16 rssi_sum[WL_RSSI_ANT_MAX];

} sas_rate_result_t;

struct sas_info {
	/* Pointer to higher private structures needed for API calls back into
	 * the wl driver */
	wlc_info_t *wlc;

	/* This stores the handle for Station Control Block Cubbies that the sas
	 * component registers.  The cubbies are used to manage station control block
	 * information. */
	uint16 scb_handle;

	/* The per-radio default antenna index. A value of SAS_AI_UNCONFIG
	 * indicates that no value has been configured. */
	uint16 default_ai;

	/* Whether or not the smart antenna feature is operational. SAS must be enabled
	 * in nvram, and must be supported in the ucode. */
	bool sas_enable;

	/* Ratespec mask. Determines which fields of ratespec are significant when
	 * comparing a transmit ratespec to a SAS ratespec. */
	uint32 rspec_mask;

	/* Bit mask that defines which debug traces are enabled */
	uint32 trace_mask;

	/* Size of RSSI change that triggers a WLC_E_RSSI_CHANGE event. dB. */
	uint32 rssi_delta;

	/* Number of consecutive intervals of RSSI out of bounds required to trigger
	 * an RSSI change event. */
	uint32 rssi_delta_cnt;

	/* Debug stats */
	/* Number of training packets sent */
	uint32 tr_pkts_sent;

	/* Number of training packets that failed to get queued for tx. */
	uint32 tr_pkt_send_fail;

	/* Number of tx status callbacks */
	uint32 tx_status;

	/* Number of tx status callbacks for training packets */
	uint32 tr_tx_status;

	/* Errors updating status report for training packets */
	uint32 tr_tx_status_err;

	/* Number of RSSI checks */
	uint32 rssi_checks;

	/* GPIO for SAS data */
	uint32 gpio_data;

	/* GPIO for SAS clock */
	uint32 gpio_clk;

	/* GPIO for SAS select */
	uint32 gpio_select;
};

#define SAS_SCB_CUBBY(sas, scb) ((sas_scb_t *)SCB_CUBBY((scb), (sas)->scb_handle))

/* Per client data for the SAS module. */
typedef struct sas_scb {

	/* Per-client specific antenna index. If no AI is configured for a specific rate,
	 * we fall back to the per-radio default AI. */
	uint16 client_specific_ai;

	/* Subtype of the control frame as an exception.
	 * The exceptional frames still use the default antenna index. */
	uint16 default_ai_subtype;

	/* Number of times the client specific AI has been used to transmit a packet. */
	uint32 client_specific_ai_hit;

	int8 org_rssi[WL_RSSI_ANT_MAX];

	/* The most recent RSSI values reported. */
	int8 cur_rssi[WL_RSSI_ANT_MAX][SAS_WINDOW_SZ];

	/* Index into cur_rssi where next rssi values will be written. */
	uint16 rssi_index;

	/* The last training AI */
	uint16 client_training_ai;

	/* Number of consecutive intervals considered out of bounds */
	uint32 oob_samples;

	/* TRUE if a WLC_E_SAS_RSSI event was generated for this AI more recently
	 * than training has been done on this AI. In other words, we no longer
	 * consider the training RSSI values in tr_rssi[] to be current. So this
	 * AI is no longer checked for RSSI changes (until training is run again). */
	bool notify_sent;

	/* RSSI values have been inited. */
	bool org_active;

	/* RSSI values have been recorded for this AI during the current interval. */
	bool cur_active;

	/* Number of times an RSSI change event generated for this client. */
	uint32 rssi_events;

	/* Average RSSI reported for each antenna in an AI during the most recent training
	 * session with this AI. If multiple rates are trained with the same AI, only the
	 * RSSI from the last session is retained. 0 if this antenna index has not been trained. */
	int8 tr_rssi[WL_RSSI_ANT_MAX];

	/* List of stats for each rate tested with current training AI. */
	sas_rate_result_t *rate_rpts;

	/* Number of tx_status calls for this AI. */
	uint32 tx_status_cnt;

	/* Only one training at a time */
	bool is_training;

} sas_scb_t;

static watchdog_result_t wlc_sas_watchdog(void *si);
static int wlc_sas_up(void *sas_info);
#ifdef BCMDBG
static int wlc_sas_dump(void *context, struct bcmstrbuf *b);
#endif
static int wlc_sas_scb_cubby_init(void *context, struct scb *scb);
static void wlc_sas_scb_cubby_deinit(void *context, struct scb *scb);
static void wlc_sas_scb_cubby_dump(void *context, struct scb *scb, struct bcmstrbuf *b);
static int wlc_sas_rate_result_init(wlc_info_t *wlc, sas_scb_t *client_info,
	uint16 ai, ratespec_t rspec, uint16 num_pkts);
static int wlc_sas_rate_result_update(wlc_info_t *wlc, sas_scb_t *client_info,
	uint16 ai, sas_rate_result_t *tr_rpt);
static void wlc_sas_rate_results_clear(wlc_info_t *wlc, sas_scb_t *client_info);
static int wlc_sas_rate_rpts_write(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	sas_scb_t *client_info,	uint32 buflen, char *buf);
static bool wlc_sas_client_supports_rspec(struct scb *scb, ratespec_t rspec);
static void *wlc_sas_get_pkt(wlc_info_t *wlc, struct scb *scb, ratespec_t rspec,
	uint16 payload_len, uint ac, uint *fifo);
static int wlc_sas_pkt_queue(wlc_info_t *wlc, struct scb *scb, void *pkt, uint fifo);
static int wlc_sas_training(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, sas_info_t *sas,
	struct scb *scb, uint16 ai,	uint16 num_pkts, uint16 pkt_len, ratespec_t wlrspec);
static int wlc_sas_iov_train(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, sas_info_t *sas,
	char *params, uint p_len);
static int wlc_sas_doiovar(void *hdl, uint32 actionid,	void *params, uint p_len,
	void *arg, uint len, uint val_size, struct wlc_if *wlcif);
static void wlc_sas_rssi_clear(sas_scb_t *sas_scb);
static void wlc_sas_rssi_init(sas_scb_t *sas_scb);
static int wlc_sas_rssi_notify(wlc_info_t *wlc, sas_info_t *sas, struct scb *scb,
	sas_scb_t *sas_scb, uint8 antenna, int8 orig_rssi, int8 cur_rssi);
static void wlc_sas_rssi_check_all(wlc_info_t *wlc);
static bool wlc_sas_rssi_check(wlc_info_t *wlc, sas_info_t *sas, struct scb *scb,
	sas_scb_t *sas_scb);
static void wlc_sas_update_ratemem(wlc_info_t *wlc, struct scb *scb, uint32 type);
static int BCMFASTPATH wlc_sas_train_tx_status(wlc_info_t *wlc, struct scb *scb, ratespec_t rspec,
	uint16 ai, uint16 num_retx, bool rx_ack, int8 *rssi);

static int
wlc_sas_wlrspec2ratespec(ratespec_t wlrspec, ratespec_t *pratespec)
{
	uint32 rspec_bw = RSPEC_BW(wlrspec);
	bool isldpc = RSPEC_ISLDPC(wlrspec);
	ratespec_t rspec;

	*pratespec = 0;

	/* check for an uspecified rate */
	if (wlrspec == 0) {
		/* pratespec has already been cleared, return OK */
		return BCME_OK;
	}

	/* set the encoding to legacy, HT, or VHT as specified, and set the rate/mcs field */
	if (RSPEC_ISLEGACY(wlrspec)) {
		uint8 rate = (uint8)RSPEC_IS_LEGACY2RATE(wlrspec);
		rspec = LEGACY_RSPEC(rate);

		/* It is not a real legacy rate if the specified bw is not 20MHz (e.g. OFDM DUP40)
		 * clear the bandwidth bits so it can be correctly applied later.
		 */
		if (rspec_bw && (rspec_bw != WL_RSPEC_BW_20MHZ)) {
			rspec &= ~WL_RSPEC_BW_MASK;
		}
	} else if (RSPEC_ISHT(wlrspec)) {
		uint8 mcs = RSPEC_HT_MCS(wlrspec);
		rspec = HT_RSPEC(mcs);
	} else if (RSPEC_ISUHR(wlrspec)) {
		uint mcs = RSPEC_UHR_MCS(wlrspec);
		uint nss = RSPEC_UHR_NSS(wlrspec);
		uint8 gi = RSPEC_EHT_LTF_GI(wlrspec);

		rspec = UHR_RSPEC(mcs, nss);

		if (RSPEC_IS2xLDPC(wlrspec)) {
			if (isldpc) {
				/* both cannot be set */
				return BCME_BADARG;
			}
			rspec |= WL_RSPEC_2xLDPC;
		}
		if (RSPEC_ISUEQM(wlrspec)) {
			uint pattern = RSPEC_UEQM_PAT(wlrspec);
			if ((nss <= 1) || (pattern >= nss)) {
				return BCME_BADARG;
			}
			/* UEQM requires LDPC */
			isldpc = TRUE;
			rspec |= ((pattern << WL_RSPEC_UEQM_PAT_SHIFT) | WL_RSPEC_UEQM);
		}
		if (RSPEC_ISELR(wlrspec)) {
			if ((nss > 1) || (mcs > 1)) {
				return BCME_BADARG;
			}
			rspec |= WL_RSPEC_ELR;
			rspec_bw = WL_RSPEC_BW_20MHZ; /* force 20MHz */
			gi = WL_RSPEC_EHT_2x_LTF_GI_1_6us; /* force 1.6us GI */
		}
		/* In UHR BCC is used only for NSS<4, RU BW<=20MHz, MCS<=9. MCS 15 is not supported.
		 */
		if (IS_MCS_10_13(mcs) || nss >= 4 || rspec_bw > WL_RSPEC_BW_20MHZ) {
			isldpc = TRUE;
		}

		/* in UHR WL_RSPEC_EHT_4x_LTF_GI_0_8us is not allowed */
		if (gi == WL_RSPEC_EHT_4x_LTF_GI_0_8us) {
			gi = WL_RSPEC_EHT_4x_LTF_GI_3_2us; /* use next value */
		}

		rspec |= EHT_GI_TO_RSPEC(gi);
	} else if (RSPEC_GE_VHT(wlrspec)) {
		uint mcs = RSPEC_VHT_HE_EHT_MCS(wlrspec);
		uint nss = RSPEC_VHT_HE_EHT_NSS(wlrspec);

		if (RSPEC_ISVHT(wlrspec)) {
			if (IS_PROPRIETARY_VHT_MCS_10_11(mcs)) {
				isldpc = TRUE;
			}

			rspec = VHT_RSPEC(mcs, nss);
		} else if (RSPEC_ISHE(wlrspec)) {
			uint8 gi = RSPEC_HE_LTF_GI(wlrspec);

			if (IS_MCS_10_11(mcs)) {
				isldpc = TRUE;
			}

			/* WL_RSPEC_HE_1x_LTF_GI_0_8us not supported */
			if (gi == WL_RSPEC_HE_1x_LTF_GI_0_8us) {
				gi = WL_RSPEC_HE_2x_LTF_GI_0_8us; /* use next value */
			}

			rspec = HE_RSPEC(mcs, nss);
			rspec |= HE_GI_TO_RSPEC(gi);
#ifdef WL11BE
		} else if (RSPEC_ISEHT(wlrspec)) {
			uint8 gi = RSPEC_EHT_LTF_GI(wlrspec);
			/* In EHT BCC is used only for NSS<4, RU BW<=20MHz, MCS <= 9
			 * (MCS15 is not supported).
			 */
			if (IS_MCS_10_13(mcs) || nss >= 4 || rspec_bw > WL_RSPEC_BW_20MHZ) {
				isldpc = TRUE;
			}

			/* WL_RSPEC_EHT_4x_LTF_GI_0_8us not supported */
			if (gi == WL_RSPEC_EHT_4x_LTF_GI_0_8us) {
				gi = WL_RSPEC_EHT_4x_LTF_GI_3_2us; /* use next value */
			}

			rspec = EHT_RSPEC(mcs, nss);
			rspec |= EHT_GI_TO_RSPEC(gi);
#endif /* WL11BE */
		} else {
			return BCME_BADARG;
		}
	} else {
		return BCME_BADARG;
	}

	/* Tx chain expansion */
	rspec |= (RSPEC_TXEXP(wlrspec) << WL_RSPEC_TXEXP_SHIFT);

	/* STBC, LDPC and Short GI */
	if (RSPEC_ISSTBC(wlrspec)) {
		/* STBC is not supported by EHT/UHR by std. and not supported by HE per design */
		if (RSPEC_ISEHT(wlrspec) || RSPEC_ISHE(wlrspec) || RSPEC_ISUHR(wlrspec)) {
			return BCME_BADARG;
		}
		rspec |= WL_RSPEC_STBC;
	}

	if (isldpc && !RSPEC_IS2xLDPC(rspec)) {
		rspec |= WL_RSPEC_LDPC;
	}

	if (RSPEC_ISSGI(wlrspec)) {
		 rspec |= WL_RSPEC_SGI;
	}

	/* Bandwidth */

	if (rspec_bw == WL_RSPEC_BW_20MHZ) {
		rspec |= WL_RSPEC_BW_20MHZ;
	} else if (rspec_bw == WL_RSPEC_BW_40MHZ) {
		rspec |= WL_RSPEC_BW_40MHZ;
	} else if (rspec_bw == WL_RSPEC_BW_80MHZ) {
		rspec |= WL_RSPEC_BW_80MHZ;
	} else if (rspec_bw == WL_RSPEC_BW_160MHZ) {
		rspec |= WL_RSPEC_BW_160MHZ;
#ifdef WL11BE
	} else if (rspec_bw == WL_RSPEC_BW_320MHZ) {
		rspec |= WL_RSPEC_BW_320MHZ;
#endif /* WL11BE */
	}

	*pratespec = rspec;

	return BCME_OK;
} /* wlc_sas_wlrspec2ratespec */

/** Create the wl_ratespec from the internal ratespec_t */
static int
wlc_sas_ratespec2wlrspec(ratespec_t ratespec, ratespec_t *pwlrspec)
{
	ratespec_t wlrspec;

	*pwlrspec = 0;

	/* set the encoding to legacy/HT/VHT/HE/EHT as specified, and set the rate/mcs field */
	if (RSPEC_ISLEGACY(ratespec)) {
		wlrspec = (WL_RSPEC_ENCODE_RATE | RSPEC_IS_LEGACY2RATE(ratespec));
	} else if (RSPEC_ISHT(ratespec)) {
		wlrspec = (WL_RSPEC_ENCODE_HT | RSPEC_HT_MCS(ratespec));
	} else if (RSPEC_ISUHR(ratespec)) {
		uint mcs = RSPEC_UHR_MCS(ratespec);
		uint nss = RSPEC_UHR_NSS(ratespec);
		wlrspec = UHR_RSPEC(mcs, nss);
		wlrspec |= RSPEC_IS2xLDPC(ratespec) ? WL_RSPEC_2xLDPC : 0;
		wlrspec |= RSPEC_ISELR(ratespec) ? WL_RSPEC_ELR : 0;
		if (RSPEC_ISUEQM(ratespec)) {
			wlrspec |= WL_RSPEC_UEQM;
			wlrspec |= ((RSPEC_UEQM_PAT(ratespec) << WL_RSPEC_UEQM_PAT_SHIFT) &
				WL_RSPEC_UEQM_PAT_MASK);
		}
	} else if (RSPEC_GE_VHT(ratespec)) {
		uint mcs = RSPEC_VHT_HE_EHT_MCS(ratespec);
		uint nss = RSPEC_VHT_HE_EHT_NSS(ratespec);

		wlrspec = (((nss << WL_RSPEC_GE_VHT_NSS_SHIFT) & WL_RSPEC_GE_VHT_NSS_MASK) |
		           (RSPEC_VHT_HE_EHT_MCS(mcs)));

		if (RSPEC_ISVHT(ratespec)) {
			wlrspec |= WL_RSPEC_ENCODE_VHT;
		} else if (RSPEC_ISHE(ratespec)) {
			wlrspec |= WL_RSPEC_ENCODE_HE;
#ifdef WL11BE
		} else if (RSPEC_ISEHT(ratespec)) {
			wlrspec |= WL_RSPEC_ENCODE_EHT;
#endif /* WL11BE */
		} else {
			return BCME_BADARG;
		}
	} else {
		return BCME_BADARG;
	}

	/* Tx chain expansion, STBC, LDPC and Short GI */
	wlrspec |= RSPEC_TXEXP(ratespec) << WL_RSPEC_TXEXP_SHIFT;
	wlrspec |= RSPEC_ISSTBC(ratespec) ? WL_RSPEC_STBC : 0;
	wlrspec |= RSPEC_ISLDPC(ratespec) ? WL_RSPEC_LDPC : 0;
	wlrspec |= RSPEC_ISSGI(ratespec) ? WL_RSPEC_SGI : 0;
#ifdef WL11BE
	if (RSPEC_ISHE(ratespec)) {
		ASSERT(!RSPEC_ISSTBC(ratespec)); /* HE does not support STBC as per design */
		wlrspec |= (RSPEC_HE_LTF_GI(ratespec) << WL_RSPEC_HE_GI_SHIFT);
	} else if (RSPEC_ISEHT(ratespec) || RSPEC_ISUHR(ratespec)) {
		ASSERT(!RSPEC_ISSTBC(ratespec)); /* EHT/UHR do not support STBC as per std */
		wlrspec |= (RSPEC_EHT_LTF_GI(ratespec) << WL_RSPEC_EHT_GI_SHIFT);
	}
#else
	wlrspec |= (RSPEC_HE_LTF_GI(ratespec) << WL_RSPEC_HE_GI_SHIFT);
#endif /* WL11BE */

#ifdef WL_BEAMFORMING
	/*
	 * Only propagate TXBF when Nss < chains (txexp > 0). For
	 * txexp == 0 (Nss == chains), TXBF may be spuriously set by the rate
	 * override path.
	 */
	if (RSPEC_ISTXBF(ratespec) && RSPEC_TXEXP(ratespec) > 0) {
		wlrspec |= WL_RSPEC_TXBF;
	}
#endif
	/* Bandwidth */
	if (RSPEC_IS20MHZ(ratespec)) {
		wlrspec |= WL_RSPEC_BW_20MHZ;
	} else if (RSPEC_IS40MHZ(ratespec)) {
		wlrspec |= WL_RSPEC_BW_40MHZ;
	} else if (RSPEC_IS80MHZ(ratespec)) {
		wlrspec |= WL_RSPEC_BW_80MHZ;
	} else if (RSPEC_IS160MHZ(ratespec)) {
		wlrspec |= WL_RSPEC_BW_160MHZ;
#ifdef WL11BE
	} else if (RSPEC_IS320MHZ(ratespec)) {
		wlrspec |= WL_RSPEC_BW_320MHZ;
#endif /* WL11BE */
	}
	if (RSPEC_ISUHR(ratespec)) {
		/* both cannot be TRUE */
		ASSERT((RSPEC_ISLDPC(ratespec) && RSPEC_IS2xLDPC(ratespec)) != TRUE);
	}

	if (ratespec & WL_RSPEC_OVERRIDE_RATE)
		wlrspec |= WL_RSPEC_OVERRIDE_RATE;
	if (ratespec & WL_RSPEC_OVERRIDE_MODE)
		wlrspec |= WL_RSPEC_OVERRIDE_MODE;

	*pwlrspec = wlrspec;

	return BCME_OK;
} /* wlc_sas_ratespec2wlrspec */

/* SAS module attach.
 * Creates and initializes SAS structure on wlc.
 * Registers "up" callback.
 * Registers dump function.
 * Reserves space for scb cubby.
 * */
void *
BCMATTACHFN(wlc_sas_attach)(wlc_info_t *wlc)
{
	sas_info_t *sas_info;

	if (!wlc)
		return NULL;

	if ((sas_info = MALLOCZ(wlc->osh, sizeof(sas_info_t))) == NULL) {
		WL_SAS_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return NULL;
	}
	bzero(sas_info, sizeof(sas_info_t));
	sas_info->wlc = wlc;

	/* SAS is disabled by default. Must be enabled by app. */
	sas_info->sas_enable = FALSE;

	sas_info->default_ai = SAS_AI_UNCONFIG;
	sas_info->rspec_mask = SAS_RSPEC_MASK;
	sas_info->rssi_delta = SAS_RSSI_DELTA_DEFAULT;
	sas_info->rssi_delta_cnt = SAS_OOB_DELTA_CNT_DEF;
	sas_info->trace_mask = wl_sas_dbg;

	/* GPIOs default to unset (0xffffffff).  App will need to set appropriate
		values for each chip */
	sas_info->gpio_clk = SAS_GPIO_UNSET;
	sas_info->gpio_data = SAS_GPIO_UNSET;
	sas_info->gpio_select = SAS_GPIO_UNSET;

	if (wlc_module_register(wlc->pub, sas_iovars, "sas_module", sas_info,
		wlc_sas_doiovar, NULL, wlc_sas_up, NULL) != BCME_OK)
	{
		WL_SAS_ERROR(("wl%d: %s: wlc_module_register() for SAS module failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	wlc_watchdog_add(wlc, wlc_sas_watchdog, sas_info);

#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "sas", wlc_sas_dump, NULL, sas_info);
#endif

	if (wlc_scb_cubby_reserve(wlc, sizeof(sas_scb_t), 0, &sas_info->scb_handle, NULL,
		wlc_sas_scb_cubby_init, wlc_sas_scb_cubby_deinit, wlc_sas_scb_cubby_dump,
		sas_info) < 0) {
		WL_SAS_ERROR(("wl%d: %s: wlc_bsscfg_cubby_reserve failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	return sas_info;

fail:
	MODULE_DETACH(sas_info, wlc_sas_detach);
	return NULL;
} /* wlc_sas_attach */

/* Detach SAS module. */
void
BCMATTACHFN(wlc_sas_detach)(void *_m_ctx)
{
	wlc_info_t *wlc;
	sas_info_t *sas_info = (sas_info_t*)_m_ctx;

	if (!sas_info)
		return;

	wlc = sas_info->wlc;

	wlc_module_unregister(wlc->pub, "sas_module", sas_info);

	MFREE(wlc->osh, sas_info, sizeof(sas_info_t));
} /* wlc_sas_detach */

/* Callback function registered to be invoked from watchdog callback
 * (once per second). */
static watchdog_result_t
wlc_sas_watchdog(void *si)
{
	sas_info_t *sas_info = (sas_info_t*) si;
	wlc_info_t *wlc = sas_info->wlc;

	if (sas_info->sas_enable)
		wlc_sas_rssi_check_all(wlc);

	return WATCHDOG_RESULT_OK;
} /* wlc_sas_watchdog */

/* Callback function registered to be invoked when radio comes up.
 * If no default antenna index is configured, write an error. */
static int
wlc_sas_up(void *si)
{
	sas_info_t *sas_info = (sas_info_t*) si;
	wlc_info_t *wlc = sas_info->wlc;
	uint32 gpio_mask;

	if (!sas_info->sas_enable)
		return BCME_OK;

	/* Ebable SAS bit in shm */
	wlc_mhf(wlc, MHF6, MHF6_SAS_EN, MHF6_SAS_EN, WLC_BAND_ALL);

	if (sas_info->default_ai == SAS_AI_UNCONFIG) {
		WL_PRINT(("wl%d: %s: The default smart antenna index must be configured.\n",
			sas_info->wlc->pub->unit, __FUNCTION__));
		/* Caller ignores return code. So radio comes up anyway. Better go ahead
		 * and write to shmem rather than return error here. */
	} else {
		/* When the radio goes down, shared memory is zero'd. So rewrite the default AI. */
		wlc_sas_update_ratemem(wlc, NULL, SAS_RM_DEFAULT_AI);
	}

	/* IF GPIOs are not set for SAS, turn off the capability */
	if ((sas_info->gpio_data == SAS_GPIO_UNSET) ||
		(sas_info->gpio_clk == SAS_GPIO_UNSET) ||
		(sas_info->gpio_select == SAS_GPIO_UNSET)) {
		WL_SAS_ERROR(("wl%d: %s: The gpio_clk %d, gpio_data %d and gpio_select %d "
			"must be configured to enable SAS\n", sas_info->wlc->pub->unit,
			__FUNCTION__, sas_info->gpio_clk, sas_info->gpio_data,
			sas_info->gpio_select));
	} else {
		gpio_mask = ((1 << sas_info->gpio_data) | (1 << sas_info->gpio_clk) |
			(1 << sas_info->gpio_select));
		/* Pull low to prevent spikes */
		AND_REG(wlc->hw->osh, D11_PSM_GPIOOUT(wlc->hw), (uint16)~gpio_mask);
		/* Pass control to PSM */
		OR_REG(wlc->hw->osh, D11_PSM_GPIOEN(wlc->hw), (uint16)gpio_mask);
		/* Apply to gpiocontrol register */
		si_gpiocontrol(wlc->pub->sih, gpio_mask, gpio_mask, GPIO_DRV_PRIORITY);

		// TODO: write shm
		WL_SAS(("wl%d: %s: gpio_clk %d, gpio_data %d are being used for SAS\n",
			sas_info->wlc->pub->unit, __FUNCTION__, sas_info->gpio_clk,
			sas_info->gpio_data));
	}

	return BCME_OK;
} /* wlc_sas_up */

#ifdef BCMDBG
static int
wlc_sas_dump(void *context, struct bcmstrbuf *b)
{
	sas_info_t  *sas_info = (sas_info_t*)context;
	struct scb *scb;
	struct scb_iter scbiter;
	uint counts = 0;
	char eabuf[ETHER_ADDR_STR_LEN];

	if (!sas_info || !b)
		return BCME_BADARG;

	if (!sas_info->wlc->pub->up)
		return BCME_NOTUP;

	bcm_bprintf(b, "smart antenna system:\n");
	bcm_bprintf(b, "SAS is %s\n", sas_info->sas_enable ? "enabled" : "disabled");
	bcm_bprintf(b, "default antenna index:  %#x\n", sas_info->default_ai);
	bcm_bprintf(b, "Ratespec mask:  %#x\n", sas_info->rspec_mask);
	bcm_bprintf(b, "RSSI delta:  %u dB\n", sas_info->rssi_delta);
	bcm_bprintf(b, "RSSI delta count:  %u\n", sas_info->rssi_delta_cnt);
	bcm_bprintf(b, "\n");
	bcm_bprintf(b, "Number of training pkts sent:  %u\n", sas_info->tr_pkts_sent);
	bcm_bprintf(b, "Number of training pkt send failures:  %u\n", sas_info->tr_pkt_send_fail);
	bcm_bprintf(b, "Number of tx status calls:  %u\n", sas_info->tx_status);
	bcm_bprintf(b, "Number of tx status calls for training pkts:  %u\n",
		sas_info->tr_tx_status);
	bcm_bprintf(b, "Number of tx status report update errors:  %u\n",
		sas_info->tr_tx_status_err);
	bcm_bprintf(b, "Number of RSSI checks:  %u\n", sas_info->rssi_checks);
	bcm_bprintf(b, "\n");
	bcm_bprintf(b, "SAS debug mask:  %#x\n", sas_info->trace_mask);
	bcm_bprintf(b, "SAS data GPIO:   %#x\n", sas_info->gpio_data);
	bcm_bprintf(b, "SAS clk GPIO:    %#x\n", sas_info->gpio_clk);
	bcm_bprintf(b, "SAS select GPIO: %#x\n", sas_info->gpio_select);
	bcm_bprintf(b, "\n");

	if (!sas_info->sas_enable)
		return BCME_OK;

	/* Dump several SCBs */
	FOREACHSCB(sas_info->wlc->scbstate, &scbiter, scb) {
		if (SCB_ASSOCIATED(scb)) {
			bcm_bprintf(b, "\n%s:", bcm_ether_ntoa(&scb->ea, eabuf));
			wlc_sas_scb_cubby_dump(context, scb, b);
			counts++;
			if (counts >= 4)
				break;
		}
	}

	return BCME_OK;
} /* wlc_sas_dump */
#endif /* BCMDBG */

static int
wlc_sas_scb_cubby_init(void *context, struct scb *scb)
{
	sas_info_t *sas_info;
	sas_scb_t  *sas_scb;
	int err = BCME_OK;

	if (!context || !scb)
		return BCME_BADARG;

	sas_info = (sas_info_t*)context;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);
	sas_scb->client_specific_ai = SAS_AI_UNCONFIG;
	sas_scb->client_specific_ai_hit = 0;
	sas_scb->default_ai_subtype = 0;
	sas_scb->client_training_ai = SAS_AI_UNCONFIG;
	sas_scb->rate_rpts = NULL;
	sas_scb->rssi_events = 0;

	return err;
} /* wlc_sas_scb_cubby_init */

static void
wlc_sas_scb_cubby_deinit(void *context, struct scb *scb)
{
	sas_info_t *sas_info;
	sas_scb_t  *sas_scb;

	if (!context || !scb)
		return;

	sas_info = (sas_info_t*)context;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);

	/* Free memory for any rates configured on the client */
	// sas_rates_clear(sas_info->wlc, sas_scb);
	wlc_sas_rate_results_clear(sas_info->wlc, sas_scb);

	bzero(sas_scb, sizeof(sas_scb_t));
} /* wlc_sas_scb_cubby_deinit */

static void
wlc_sas_scb_cubby_dump(void *context, struct scb *scb, struct bcmstrbuf *b)
{
	sas_info_t *sas_info;
	sas_scb_t *sas_scb;
	int i, j;

	if (!context || !scb || !b)
		return;

	if (ETHER_ISNULLADDR(&scb->ea))
		return;

	sas_info = (sas_info_t*)context;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);

	bcm_bprintf(b, "\nSmart Antenna configuration and state:\n");

	bcm_bprintf(b, "  Client default antenna index:  ");

	if (sas_scb->client_specific_ai == SAS_AI_UNCONFIG)
		bcm_bprintf(b, "unconfigured\n");
	else
		bcm_bprintf(b, "%u (%#x)\n",
			sas_scb->client_specific_ai, sas_scb->client_specific_ai);

	bcm_bprintf(b, "  Number of tx pkts using client specific AI: %u\n",
		sas_scb->client_specific_ai_hit);

	bcm_bprintf(b, "  The last training antenna index:  ");

	if (sas_scb->client_training_ai == SAS_AI_UNCONFIG)
		bcm_bprintf(b, "unconfigured\n");
	else
		bcm_bprintf(b, "%u (%#x)\n",
			sas_scb->client_training_ai, sas_scb->client_training_ai);

	bcm_bprintf(b, "  The subtype using default antenna index: %u\n",
		sas_scb->default_ai_subtype);

	bcm_bprintf(b, "  rssi_events: %u notify_sent: %u org_active: %d cur_active: %d\n",
		sas_scb->rssi_events, sas_scb->notify_sent, sas_scb->org_active,
		sas_scb->cur_active);

	for (i = 0; i < WL_RSSI_ANT_MAX; i++) {
		bcm_bprintf(b, "  ANT%d: [org: %d  cur: ", i, sas_scb->org_rssi[i]);
		for (j = 0; j < SAS_WINDOW_SZ; j ++) {
			bcm_bprintf(b, "%d ", sas_scb->cur_rssi[i][j]);
		}
		bcm_bprintf(b, "]\n");
	}

	bcm_bprintf(b, "\n");
} /* wlc_sas_scb_cubby_dump */

/* Initialize a training rate report. Called when we begin sending a sequence
 * of training packets at a specific rate. Creates and adds the report to the
 * list of reports for this AI. Set the number of training packets we expect to
 * attempt at this rate. Then wait for results to arrive.
 *
 * client_info - client to which training packets will be sent
 * ai - antenna index used to send training packets
 * rspec - one of the ratespecs used to sent training packets to this client
 * num_pkts - number of training packets to send at this rate
 *
 * Returns BCME_OK if report added
 *         BCME_NOMEM if memory allocation fails
 *         BCME_ERROR if antenna index doesn't match AI in progress */
static int
wlc_sas_rate_result_init(wlc_info_t *wlc, sas_scb_t *client_info,
	uint16 ai, ratespec_t rspec, uint16 num_pkts)
{
	sas_rate_result_t *next_rpt;
	sas_rate_result_t *prev_rpt = NULL;
	sas_rate_result_t *new_rpt;

	/* Find where new report entry should be inserted. */
	next_rpt = client_info->rate_rpts;
	while (next_rpt && (rspec > next_rpt->rspec)) {
		prev_rpt = next_rpt;
		next_rpt = next_rpt->next;
	}
	if (next_rpt && (rspec == next_rpt->rspec)) {
		/* Might happen if app requests same rate more than once
		 * in same training request. */
		next_rpt->tx_attempts += num_pkts;
		return BCME_OK;
	}

	/* Create new rate entry */
	new_rpt = MALLOCZ(wlc->osh, sizeof(sas_rate_result_t));
	if (new_rpt == NULL) {
		WL_SAS_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return BCME_NOMEM;
	}
	bzero(new_rpt, sizeof(sas_rate_result_t));
	new_rpt->rspec = rspec;
	new_rpt->tx_attempts = num_pkts;

	/* Insert new entry into list */
	new_rpt->next = next_rpt;
	if (prev_rpt) {
		prev_rpt->next = new_rpt;
	}
	else {
		/* List was empty. */
		client_info->rate_rpts = new_rpt;
	}
	return BCME_OK;
} /* wlc_sas_rate_result_init */

/* Update a training report for a given client.
 * Assumes a training report has already been initialized.
 * Returns BCME_OK if report updated
 *         BCME_ERROR if training reports were not initialized
 *         BCME_NOTFOUND if there is not a training report at this rate */
static int
wlc_sas_rate_result_update(wlc_info_t *wlc, sas_scb_t *client_info,
	uint16 ai, sas_rate_result_t *tr_rpt)
{
	sas_rate_result_t *next_rpt;
	uint32 i;
#ifdef BCMDBG
	uint16 num_acks = 0;
#endif

	if (client_info->rate_rpts == NULL) {
		WL_SAS_ERROR(("wl%d: %s: SAS training report not initialized.\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_ERROR;
	}
	if (client_info->client_training_ai != ai) {
		WL_SAS_ERROR(("wl%d: %s: Attempted to record SAS training report for AI %#x, "
			"but current training results are for AI %u\n",
			wlc->pub->unit, __FUNCTION__, ai, client_info->client_training_ai));
		return BCME_ERROR;
	}

	/* Find where new report entry should be inserted. */
	next_rpt = client_info->rate_rpts;
	while (next_rpt && (tr_rpt->rspec > next_rpt->rspec)) {
		next_rpt = next_rpt->next;
	}
	if (next_rpt && (tr_rpt->rspec == next_rpt->rspec)) {
		/* Update report for this rate */
		next_rpt->tx_status_cnt++;
		next_rpt->tx_retries += tr_rpt->tx_retries;
		next_rpt->tx_noack += tr_rpt->tx_noack;

		if (!tr_rpt->tx_noack) {
			for (i = 0; i < WL_RSSI_ANT_MAX; i++) {
				if (tr_rpt->rssi_sum[i] != WLC_RSSI_INVALID) {
					next_rpt->rssi_sum[i] += tr_rpt->rssi_sum[i];
				}
			}
		}

#ifdef BCMDBG
		/* If training has completed, compute the average RSSI for each antenna
		 * and squirrel this away as the baseline RSSI for this antenna index. */
		if (next_rpt->tx_status_cnt == next_rpt->tx_attempts) {
			int16 rssi_avg[WL_RSSI_ANT_MAX];
			char rssi_str[32] = "\0";
			uint len = 0;
			num_acks = next_rpt->tx_status_cnt - next_rpt->tx_noack;
			for (i = 0; i < WL_RSSI_ANT_MAX; i++) {
				if (num_acks)
					rssi_avg[i] = (int8) (next_rpt->rssi_sum[i] / num_acks);
				else
					rssi_avg[i] = 0;

				len += sprintf(rssi_str + len, "%2d ", rssi_avg[i]);
			}
			WL_SAS_DEBUG(("wl%d: %s: Training completed with average RSSI[%s] "
				"rspec %#x.\n",	wlc->pub->unit, __FUNCTION__, rssi_str,
				tr_rpt->rspec));
		}
#endif /* BCMDBG */

		client_info->is_training = FALSE;
		return BCME_OK;
	}

	WL_SAS_ERROR(("wl%d: %s: Failed to find SAS training report for ai %#x rspec %#x.\n",
		wlc->pub->unit, __FUNCTION__, ai, tr_rpt->rspec));
	return BCME_NOTFOUND;
} /* wlc_sas_rate_result_update */

/* Clear all training reports for a specific AI for a given client.
 * Returns BCME_OK if entry found and removed.
 *         BCME_NOTFOUND if the list does not have an entry with the given ratespec. */
static void
wlc_sas_rate_results_clear(wlc_info_t *wlc, sas_scb_t *client_info)
{
	sas_rate_result_t *rpt;
	sas_rate_result_t *next_rpt;

	rpt = client_info->rate_rpts;
	while (rpt) {
		next_rpt = rpt->next;
		MFREE(wlc->osh, rpt, sizeof(sas_rate_result_t));
		rpt = next_rpt;
	}
	client_info->rate_rpts = NULL;
	return;
} /* wlc_sas_rate_results_clear */

/* Write the most recent set of training reports to a buffer.
 * buflen is the size of the output buffer.
 * buf is where output data is written. buf must be 4-byte aligned.
 * The format of the output is as follows:
 *
 * 0                   1                   2                   3
 * 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     Version                   |     Reserved                  |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     Antenna Index             |     Ready                     |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |                            Ratespec                           |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     Tx attempts               |     Tx reports                |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     Retransmits               |     Tx failures               |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |    RSSI0      |    RSSI 1     |   RSSI2       |   RSSI3       |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

 * Returns BCME_OK if successful.
 *         BCME_BADARG if an input is bad.
 *         BCME_NOTFOUND if there is no associated client with the given ethernet address.
 *         BCME_BUFTOOSHORT if output buffer is not long enough to hold all reports.
 *                          We write as many reports as will fit in this case.
 *         BCME_NOTREADY if there are no training reports available. */
static int
wlc_sas_rate_rpts_write(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, sas_scb_t *client_info,
	uint32 buflen, char *buf)
{
	sas_rate_result_t *next_rpt;
	int err;
	int rv = BCME_OK;
	uint32 wlrspec;         /* rate spec in WL format */
	int i;
	int16 rssi_avg;
	sas_train_report_t *report;
	sas_rate_report_t *rate_report;
	uint16 num_acks;       /* Number of ACKs received */

	if (!wlc || !client_info || !buf) {
		WL_SAS_ERROR(("Invalid argument to sas_rate_rpts_write.\n"));
		return BCME_BADARG;
	}

	if (client_info->rate_rpts == NULL) {
		return BCME_NOTREADY;
	}

	/* Verify 4-byte alignment of buffer */
	if (!ISALIGNED(buf, 4)) {
		WL_SAS_ERROR(("wl%d: %s: SAS training report buffer is not 4-byte aligned.\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_BADARG;
	}

	report = (sas_train_report_t*)buf;
	report->version = SAS_TRAIN_REPORT_VER;
	report->reserved = 0;

	/* Write antenna index */
	report->ai = client_info->client_training_ai;

	/* Copy out the rate-specific training reports. */
	next_rpt = client_info->rate_rpts;
	rate_report = &report->rate_report;

	err = wlc_sas_ratespec2wlrspec(next_rpt->rspec, (ratespec_t *)&wlrspec);
	if (err == BCME_OK) {
		rate_report->rspec = wlrspec;
		rate_report->tx_attempts = next_rpt->tx_attempts;
		rate_report->tx_status_cnt = next_rpt->tx_status_cnt;
		rate_report->tx_retries = next_rpt->tx_retries;
		rate_report->tx_noack = next_rpt->tx_noack;
		num_acks = next_rpt->tx_status_cnt - next_rpt->tx_noack;
		if (num_acks > 0) {
			for (i = 0; i < WL_RSSI_ANT_MAX; i++) {
				rssi_avg = next_rpt->rssi_sum[i] / num_acks;
				if ((rssi_avg < -127) || (rssi_avg > 127))
					rate_report->rssi[i] = WLC_RSSI_INVALID;
				else
					rate_report->rssi[i] = (int8) rssi_avg;
			}
		}
		else {
			bzero(rate_report->rssi, WL_RSSI_ANT_MAX);
		}
	}

	report->ready = 1;
	return rv;
} /* wlc_sas_rate_rpts_write */

/* Report whether a given client supports a given rate. */
static bool
wlc_sas_client_supports_rspec(struct scb *scb, ratespec_t rspec)
{
	int i;
	wlc_rateset_t *rateset;
	if (!scb || !SCB_GENERIC_SEC_CUBBY(scb))
		return FALSE;
	rateset = &SCB_GENERIC_SEC_CUBBY(scb)->rateset;
	if (RSPEC_ISLEGACY(rspec)) {
		for (i = 0; i < rateset->count; i++) {
			if ((rateset->rates[i] & RATE_MASK) == RSPEC_IS_LEGACY2RATE(rspec)) {
				return TRUE;
			}
		}
	}
	else if (RSPEC_ISHT(rspec)) {
		if (SCB_HT_CAP(scb)) {
			uint mcs = RSPEC_HT_MCS(rspec);
			if (!VALID_MCS(mcs))
				return FALSE;
			return isset(rateset->mcs, mcs);
		}
	}
	else if (RSPEC_ISVHT(rspec)) {
		if (SCB_VHT_CAP(scb)) {
			uint mcs = RSPEC_VHT_HE_EHT_MCS(rspec);
			uint nss = RSPEC_VHT_HE_EHT_NSS(rspec);
			uint mcs_code = VHT_MCS_MAP_GET_MCS_PER_SS(nss, rateset->vht_mcsmap);
			uint32 mcs_map = VHT_MCS_CODE_TO_MCS_MAP(mcs_code);
			if ((nss == 0) || (mcs > 9))
				return FALSE;
			return isset(&mcs_map, mcs);
		}
	}
	else if (RSPEC_ISHE(rspec)) {
		if (SCB_HE_CAP(scb)) {
			uint mcs = RSPEC_VHT_HE_EHT_MCS(rspec);
			uint nss = RSPEC_VHT_HE_EHT_NSS(rspec);
			uint mcs_code = HE_MCS_MAP_GET_MCS(nss, rateset->he.bw80_tx_mcs_nss);
			uint32 mcs_map = HE_MAX_MCS_TO_MCS_MAP(mcs_code);
			if ((nss == 0) || (mcs > 11))
				return FALSE;
			return isset(&mcs_map, mcs);
		}
	}
	return FALSE;
} /* wlc_sas_client_supports_rspec */

/* Allocate a SAS training packet. Build the 802.11 header. Training
 * packets are NULL data packets. They may be QoS or not, depending on
 * the client's capabilities. Append the transmit descriptor.
 * Returns pointer to the packet created. */
static void *
wlc_sas_get_pkt(wlc_info_t *wlc, struct scb *scb, ratespec_t rspec,
	uint16 payload_len, uint ac, uint *fifo)
{
	void *p = NULL;
	osl_t *osh = wlc->osh;
	struct dot11_header *hdr = NULL;
	uint16 d11hdr_size = DOT11_A3_HDR_LEN;
	uint16 alloc_len;
	uint16 fc_type;
	uint16 seq;
	wlc_bsscfg_t *bsscfg = scb->bsscfg;
	bool qos_scb = SCB_QOS(scb);
	d11txh_rev128_t *d11txh;
	d11txhdr_t *txh;
	uint16 mch = 0;

	if (qos_scb) {
		if (payload_len)
			fc_type = FC_QOS_DATA;
		else
			fc_type = FC_QOS_NULL;
		d11hdr_size += DOT11_QOS_LEN;
	}
	else {
		if (payload_len)
			fc_type = FC_DATA;
		else
			fc_type = FC_NULL_DATA;
	}

	/* TXOFF includes dot11_header, incl optional fields */
	alloc_len = TXOFF + d11hdr_size + payload_len;
	if ((p = PKTGET(osh, alloc_len, TRUE)) == NULL) {
		WL_SAS_ERROR(("wl%d: %s: pktget error for len %d\n",
			wlc->pub->unit, __FUNCTION__, alloc_len));
		return NULL;
	}

	/* reserve TXOFF bytes of headroom */
	PKTPULL(osh, p, TXOFF);
	PKTSETLEN(osh, p, d11hdr_size + payload_len);

	hdr = (struct dot11_header*)PKTDATA(osh, p);
	bzero((char*)hdr, d11hdr_size);
	if (payload_len)
		(void)memset_s((char*)hdr + d11hdr_size, payload_len, 0xff, payload_len);
	hdr->fc = htol16(fc_type | FC_FROMDS);
	hdr->durid = 0;
	eacopy(&(scb->ea), &(hdr->a1));
	eacopy(&(bsscfg->BSSID), &(hdr->a2));
	eacopy(&(bsscfg->cur_etheraddr), &(hdr->a3));
	seq = SCB_SEQNUM(wlc, scb, SAS_TR_PKT_PRIO) & (SEQNUM_MAX - 1);
	SCB_SEQNUM(wlc, scb, SAS_TR_PKT_PRIO)++;
	WLPKTTAGSETSEQ(p, seq);

	if (qos_scb) {
		uint16 *pqos;

		/* Initialize the QoS Control field that comes after all addresses. */
		pqos = (uint16 *)((uint8 *)PKTDATA(wlc->osh, p) + DOT11_A3_HDR_LEN);
		ASSERT(ISALIGNED(pqos, sizeof(*pqos)));
		*pqos = htol16((SAS_TR_PKT_PRIO << QOS_PRIO_SHIFT) & QOS_PRIO_MASK);
	}

	/* Set packet tag info on skb */
	*fifo = wlc_scb_fifo_index_get(wlc, scb, SAS_TR_PKT_PRIO);
	PKTSETPRIO(p, SAS_TR_PKT_PRIO);
	WLPKTTAGSCBSET(wlc, p, scb);
	if (scb->bsscfg)
		WLPKTTAGBSSCFGSET(p, WLC_BSSCFG_IDX(scb->bsscfg));

	/* don't aggregate */
	WLPKTTAG(p)->flags3 |= WLF3_FORCE_REGMPDU;
	WLPKTTAG(p)->flags3 |= WLF3_SAS_TRAINING;

	/* Add txd headers */
	(void)wlc_d11hdrs(wlc, p, scb, 0, 0, 1, *fifo, 0, NULL, NULL, 0);

	/* Write transmit descriptor */
	wlc_pkt_get_txh_hdr(wlc, p, &txh);
	d11txh = &txh->rev128;

	/* Set training flags */
	d11txh->RateMemIdxRateIdx |= htol16(1 << D11_REV128_RATE_SASTRAIN_SHIFT);
	if (rspec) {
		/* Inform LMAC using fixed rate */
		mch |= D11AC_TXC_FIX_RATE;
		d11txh->MacControl_1 |= htol16(mch);

		/* Fixed rate index is entry 4 */
		d11txh->RateMemIdxRateIdx |=
			htol16(SAS_TR_RATE_INDEX << D11_REV128_RATE_SPECRATEIDX_SHIFT);
	}

	WL_SAS_ERROR(("Get a training packet with type: %#x length: %d "
		"RateMemIdx %#x SeqNum %#x(%d) flags: %#x flags3: %#x "
		"MacCtl_0: %#x MacCtl_1: %#x MacCtl_2: %#x\n",
		fc_type, d11hdr_size + payload_len, ltoh16(d11txh->RateMemIdxRateIdx),
		ltoh16(d11txh->SeqCtl),	ltoh16(d11txh->SeqCtl) >> 4,
		WLPKTTAG(p)->flags, WLPKTTAG(p)->flags3,
		ltoh16(d11txh->MacControl_0), ltoh16(d11txh->MacControl_1),
		ltoh16(d11txh->MacControl_2)));

	return p;
} /* wlc_sas_get_pkt */

/* Queue a training packet for transmit. The packet lifetime is set, and then
 * the txmod callbacks are invoked. If the client we are training is in
 * power save, the apps txmod will put the training packet in the scb's
 * ps queue. Otherwise, the packet goes on the normal queue for immediate
 * transmission. wlc_send_q() is called to see if packet is ready to go.
 *
 * Returns BCME_OK.
 */
static int
wlc_sas_pkt_queue(wlc_info_t *wlc, struct scb *scb, void *pkt, uint fifo)
{
	uint32 lifetime;
	int rv = BCME_OK;

	/* Set packet lifefime */
	lifetime = wlc->lifetime[WME_PRIO2AC(PKTPRIO(pkt))];
	if (lifetime > 0) {
		wlc_lifetime_set(wlc, pkt, lifetime);
	}

	/* Determine if packet should go to APPS or Common Q */
	if (BSSCFG_AP(scb->bsscfg) && (scb->apps_tx || SCB_TWTPS(scb))) {
		if (wlc_apps_psq(wlc, pkt, FALSE)) {
			WL_SAS_INFO(("wl%d: %s: enqueue to psq with lifetime: %d\n",
				wlc->pub->unit, __FUNCTION__, lifetime));
			return rv;
		} else {
			rv = BCME_BUSY;
			return rv;
		}
	}

	if (cpktq_enq(wlc, pkt)) {
		wlc_send_q(wlc);
		WL_SAS_INFO(("wl%d: %s: enqueue to cq with lifetime: %d\n",
			wlc->pub->unit, __FUNCTION__, lifetime));
	} else {
		rv = BCME_BUSY;
	}

	return rv;
} /* wlc_sas_pkt_queue */

/* Send training packets from which we can gather metrics to determine how
 * effective a particular set of antennas is at reaching a particular client.
 * wlc - radio info
 * sas - SAS global state
 * scb - client that is the target of the training packets
 * ai - antenna index to use when sending training packets
 * num_pkts - number of training packets to send at each rate
 * pkt_len - length of training packet payload, in bytes
 * num_rates - Number of rates in ratespecs array.
 * rspecs - Array of up to SAS_TRAINING_RSPEC_MAX ratespecs in wl format.
 *          A group of packets is sent to the client at each rate.
 * Returns BCME_OK if SAS attempted to send training packets.
 *         BCME_BADARG if input is invalid.
 *         BCME_RANGE if an input is out of range
 *         BCME_NOMEM if memory allocation failed
 *         */
static int
wlc_sas_training(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, sas_info_t *sas,
	struct scb *scb, uint16 ai, uint16 num_pkts, uint16 pkt_len, ratespec_t wlrspec)
{
	uint32 j;
	int err = 0;
	int rv = BCME_OK;  /* Returns OK even if one or more rates fail */
	ratespec_t rspec = 0;
	sas_scb_t *sas_scb;
	void *pkt = NULL;
	uint fifo = 0;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	if (!wlc || !sas || !scb) {
		if (sas) {
			WL_SAS_ERROR(("Invalid argument to sas_training.\n"));
		}
		return BCME_BADARG;
	}

	if (ai == SAS_AI_UNCONFIG) {
		WL_SAS_ERROR(("wl%d: SAS antenna index %u out of range.\n",
			wlc->pub->unit, ai));
		return BCME_RANGE;
	}

	if (num_pkts > SAS_TRAINING_PKTS_MAX) {
		WL_SAS_ERROR(("wl%d: Number of SAS training packets %u out of range."
			" No more than %u packets can be sent per rate.\n",
			wlc->pub->unit, num_pkts, SAS_TRAINING_PKTS_MAX));
		return BCME_RANGE;
	}

	if (pkt_len > SAS_TRAINING_PKTLEN_MAX) {
		WL_SAS_ERROR(("wl%d: SAS training packet payload size %u out of range."
			" Maximum payload length is %u.\n",
			wlc->pub->unit, pkt_len, SAS_TRAINING_PKTLEN_MAX));
		return BCME_RANGE;
	}

	sas_scb = SAS_SCB_CUBBY(sas, scb);

	if (sas_scb->is_training) {
		WL_SAS_ERROR(("wl%d: The training is busy.\n", wlc->pub->unit));
		return BCME_RANGE;
	}

	/* Clear previous training results for this client */
	wlc_sas_rate_results_clear(wlc, sas_scb);

	err = wlc_sas_wlrspec2ratespec(wlrspec, &rspec);
	if (err != BCME_OK) {
		WL_SAS_ERROR(("wl%d: Invalid rate spec %#x. Error %d.\n",
			wlc->pub->unit, wlrspec, err));
		/* go ahead and send at any rates that are valid */
		return BCME_RANGE;
	}

	if (rspec && !wlc_valid_rate(wlc, rspec,
		(scb->bandunit == BAND_2G_INDEX) ? WLC_BAND_2G : WLC_BAND_5G,
		FALSE)) {
		/* AP is not configured to support the requested rate. Create a rate
		 * report with tx attempts set to 0. */
		WL_SAS_ERROR(("wl%d: Radio does not support ratespec %#x.\n",
			wlc->pub->unit, rspec));
		return BCME_RANGE;
	}

	if (rspec && !wlc_sas_client_supports_rspec(scb, rspec)) {
		WL_SAS_ERROR(("wl%d: Client does not support ratespec %#x.\n",
			wlc->pub->unit, rspec));
		// return BCME_RANGE;
	}

	rspec = rspec & sas->rspec_mask;
	err = wlc_sas_rate_result_init(wlc, sas_scb, ai, rspec, num_pkts);
	if (err == BCME_OK) {
		sas_scb->is_training = TRUE;
		sas_scb->client_training_ai = ai;
		wlc_sas_update_ratemem(wlc, scb, SAS_RM_TRAINING_AI);

		WL_SAS_INFO(("wl%d: Sending %u SAS training packets with AI %u ratespec %#x "
			"to %s.\n", wlc->pub->unit, num_pkts, ai, rspec,
			bcm_ether_ntoa(&scb->ea, eabuf)));

		/* Send training packets */
		for (j = 0; j < num_pkts; j++) {
			/* Allocate packet, create 802.11 header, write transmit descriptor. */
			pkt = wlc_sas_get_pkt(wlc, scb, rspec, pkt_len, SAS_TR_PKT_AC, &fifo);
			if (pkt == NULL) {
				WL_SAS_ERROR(("wl%d: Failed to allocate SAS training packet.\n",
					wlc->pub->unit));
				rv = BCME_NOMEM;
				break;
			}

			/* Queue training packet for tx */
			if (wlc_sas_pkt_queue(wlc, scb, pkt, fifo) == BCME_OK) {
				sas->tr_pkts_sent++;
				sas_scb->client_specific_ai_hit++;
			} else {
				sas->tr_pkt_send_fail++;
				WLCNTINCR(wlc->pub->_cnt->txnobuf);
				PKTFREE(wlc->osh, pkt, TRUE);
				WL_SAS_ERROR(("wl%d: %s: txq full, frame discarded.\n",
					wlc->pub->unit, __FUNCTION__));
			}
		}
	}
	else {
		rv = err;
	}

	return rv;
} /* wlc_sas_training */

/* Parse IOV_SAS_TRAIN iovar.
 * Format of params buffer:
 *  0                   1                   2                   3
 *  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *  |    Version                    |        Reserved               |
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *  |                      Client Ethernet Address                  |
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *  |     Client Ethernet Address   |     Antenna Index             |
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *  |  number of packets per rate   |  packet payload length        |
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *  |                        ratespec                               |
 *  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 *
 *  Returns BCME_OK if request parses cleanly and training runs successfully.
 *          BCME_NOTFOUND if ethernet address does not correspond to a current client.
 *          BCME_BADARG if the number of rates is out of range.
 *          BCME_VERSION if the version field is not the current version.
	*/
static int
wlc_sas_iov_train(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, sas_info_t *sas, char *params, uint p_len)
{
	struct scb *scb;
	struct ether_addr *ea;
	int err = BCME_OK;
	uint16 ai;
	ratespec_t wlrspec;
	uint16 num_pkts;
	uint16 pkt_len;
	sas_train_req_t *req;

	if (!params) {
		WL_SAS_ERROR(("wl%d: %s: SAS training request buffer is NULL.\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_BADARG;
	}

	/* Verify 4-byte alignment of buffer */
	if (!ISALIGNED(params, 4)) {
		WL_SAS_ERROR(("wl%d: %s: SAS training request buffer %p is not 4-byte aligned.\n",
			wlc->pub->unit, __FUNCTION__, (void*) params));
		return BCME_BADARG;
	}

	req = (sas_train_req_t*)params;

	/* Detect application that hasn't been built with this version of the training request. */
	if (req->version != SAS_TRAIN_REQUEST_VER) {
		WL_SAS_ERROR(("Invalid version %u of training request. Expected version %u.\n",
			req->version, SAS_TRAIN_REQUEST_VER));
		return BCME_VERSION;
	}
	ea = &req->client_addr;
	ai = req->ai;
	num_pkts = req->num_pkts;
	pkt_len = req->payload_len;
	wlrspec = req->rspec;

	scb = wlc_scbfind(wlc, bsscfg, ea);
	if (scb)
		err = wlc_sas_training(wlc, bsscfg, sas, scb, ai, num_pkts, pkt_len, wlrspec);
	else {
		err = BCME_NOTFOUND;
		WL_SAS_ERROR(("wl%d: %s: SAS training request scb is not found.\n",
			wlc->pub->unit, __FUNCTION__));
	}

	return err;
} /* wlc_sas_iov_train */

/* Handle SAS iovars */
static int
wlc_sas_doiovar(void *hdl, uint32 actionid,	void *params, uint p_len,
	void *arg, uint len, uint val_size, struct wlc_if *wlcif)

{
	sas_info_t *sas = (sas_info_t *)hdl;
	wlc_info_t *wlc = sas->wlc;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	sas_scb_t *sas_scb;
	struct ether_addr *ea;
	int err = BCME_OK;
	int32 int_val = 0;
	int32 *ret_int_ptr;
	sas_ai_config_t *ai_cfg;
	sas_ai_config_t *ai_cfg_resp;
	bool config_flag = FALSE;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	BCM_REFERENCE(val_size);

	if (D11REV_LT(wlc->pub->corerev, 141)) {
		WL_SAS_ERROR(("wl%d: %s: SAS not supported on this radio.\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	if (bsscfg == NULL) {
		WL_SAS_ERROR(("wl%d: %s: NULL bsscfg for wlcif %p actionid %u\n",
			wlc->pub->unit, __FUNCTION__, wlcif, actionid));
		return BCME_NOTFOUND;
	}

	/* extract integer from first 4 bytes of params. */
	if (p_len >= (int)sizeof(int_val))
		(void)memcpy_s(&int_val, sizeof(int_val), params, sizeof(int_val));

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	switch (actionid) {
	case IOV_GVAL(IOV_SAS_DEFAULT_AI): {
		*ret_int_ptr = (int32)sas->default_ai;
		break;
	}
	case IOV_SVAL(IOV_SAS_DEFAULT_AI): {
		if (int_val <= 0xFFFF) {
			if (sas->default_ai != (uint16)int_val) {
				sas->default_ai = (uint16) int_val;
				if (wlc->pub->up)
					wlc_sas_update_ratemem(wlc, NULL, SAS_RM_DEFAULT_AI);
			}
		}
		else
			err = BCME_BADARG;
		break;
	}

	case IOV_GVAL(IOV_SAS_RATESPEC_MASK): {
		*ret_int_ptr = (int32)(sas->rspec_mask);
		break;
	}
	case IOV_SVAL(IOV_SAS_RATESPEC_MASK): {
		if (int_val == 0) {
			/* Revert to default */
			sas->rspec_mask = SAS_RSPEC_MASK;
		}
		else
			/* convert from WL format */
			// err = wlc_sas_rspec_mask_in(int_val, &sas->rspec_mask);
			sas->rspec_mask = int_val;
		break;
	}

	case IOV_GVAL(IOV_SAS_TRACE_MASK): {
		*ret_int_ptr = (int32) sas->trace_mask;
		break;
	}
	case IOV_SVAL(IOV_SAS_TRACE_MASK): {
		sas->trace_mask = (uint32) int_val;
		wl_sas_dbg = sas->trace_mask;
		break;
	}

	case IOV_GVAL(IOV_SAS_ENABLE): {
		*ret_int_ptr = (int32) sas->sas_enable;
		break;
	}
	case IOV_SVAL(IOV_SAS_ENABLE): {
		if (int_val) {
			/* Can only enable if ucode supports. */
			if (!WLSAS_CAP(wlc)) {
				/* not supported in the ucode */
				WL_SAS_ERROR(("wl%d: %s: The version of microcode running "
					"on this radio does not support smart antenna.\n",
					wlc->pub->unit, __FUNCTION__));
				err = BCME_UNSUPPORTED;
			}
			else if (!sas->sas_enable) {
				sas->sas_enable = TRUE;
				if (wlc->pub->up) {
					/* Ebable SAS bit in shm */
					wlc_mhf(wlc, MHF6, MHF6_SAS_EN, MHF6_SAS_EN, WLC_BAND_ALL);
					wlc_sas_update_ratemem(wlc, NULL, SAS_RM_DEFAULT_AI);
					wlc_sas_update_ratemem(wlc, NULL, SAS_RM_SPECIFIC_AI);
				}
			}
		}
		else if (sas->sas_enable) {
			/* User is disabling SAS */
			sas->sas_enable = FALSE;
			if (wlc->pub->up) {
				/* Clear SAS bit in shm */
				wlc_mhf(wlc, MHF6, MHF6_SAS_EN, 0, WLC_BAND_ALL);
			}
		}
		break;
	}

	case IOV_GVAL(IOV_SAS_SPECIFIC_AI): {
		ai_cfg = (sas_ai_config_t*)params;
		ai_cfg_resp = (sas_ai_config_t*)arg;
		ea = &ai_cfg->client_addr;
		scb = wlc_scbfind(wlc, bsscfg, ea);
		if (scb) {
			sas_scb = SAS_SCB_CUBBY(sas, scb);
			ai_cfg_resp->version = SAS_AI_CONFIG_VER;
			ai_cfg_resp->reserved = 0;
			eacopy(&ai_cfg->client_addr, &ai_cfg_resp->client_addr);
			ai_cfg_resp->specific_ai = sas_scb->client_specific_ai;
			ai_cfg_resp->default_ai_subtype = sas_scb->default_ai_subtype;
			WL_SAS_DEBUG(("Get(IOV_SAS_SPECIFIC_AI): scb[%s] AI[%#x] subtype[%#x].\n",
				bcm_ether_ntoa(ea, eabuf), ai_cfg_resp->specific_ai,
				ai_cfg_resp->default_ai_subtype));
		}
		else {
			WL_SAS_ERROR(("Get(IOV_SAS_SPECIFIC_AI): Failed to find scb for %s.\n",
				bcm_ether_ntoa(ea, eabuf)));
			err = BCME_NOTFOUND;
		}
		break;
	}

	case IOV_SVAL(IOV_SAS_SPECIFIC_AI): {
		ai_cfg = (sas_ai_config_t*) params;
		ea = &ai_cfg->client_addr;
		scb = wlc_scbfind(wlc, bsscfg, ea);
		if (scb) {
			sas_scb = SAS_SCB_CUBBY(sas, scb);
			if ((sas_scb->client_specific_ai != ai_cfg->specific_ai) &&
				(ai_cfg->specific_ai != 0xFFFF)) {
				sas_scb->client_specific_ai = ai_cfg->specific_ai;
				config_flag = TRUE;
				WL_SAS_DEBUG(("Set(IOV_SAS_SPECIFIC_AI): scb[%s] AI[%#x]\n",
					bcm_ether_ntoa(ea, eabuf),
					sas_scb->client_specific_ai));
			}
			if ((sas_scb->default_ai_subtype != ai_cfg->default_ai_subtype)	&&
				(ai_cfg->default_ai_subtype != 0xFFFF)) {
				sas_scb->default_ai_subtype = ai_cfg->default_ai_subtype;
				config_flag = TRUE;
				WL_SAS_DEBUG(("Set(IOV_SAS_SPECIFIC_AI): scb[%s] subtype[%#x]\n",
					bcm_ether_ntoa(ea, eabuf),
					sas_scb->default_ai_subtype));
			}
			if (config_flag) {
				wlc_sas_rssi_clear(sas_scb);
				wlc_sas_update_ratemem(wlc, scb, SAS_RM_SPECIFIC_AI);
			}
			sas_scb->notify_sent = FALSE;
		}
		else {
			WL_SAS_ERROR(("Failed to find scb for %s.\n",
				bcm_ether_ntoa(ea, eabuf)));
			err = BCME_NOTFOUND;
		}
		break;
	}

	case IOV_SVAL(IOV_SAS_TRAIN): {
		if (sas->sas_enable) {
			err = wlc_sas_iov_train(wlc, bsscfg, sas, (char*)params, p_len);
		}
		else {
			WL_SAS_ERROR(("SAS not enabled.\n"));
			err = BCME_NOTFOUND;
		}
		break;
	}
	case IOV_GVAL(IOV_SAS_REPORTS): {
		ea = (struct ether_addr*) params;
		scb = wlc_scbfind(wlc, bsscfg, ea);
		if (scb)
			err = wlc_sas_rate_rpts_write(wlc, bsscfg, SAS_SCB_CUBBY(sas, scb),
				len, (char*) arg);
		else
			err = BCME_NOTFOUND;
		break;
	}

	case IOV_SVAL(IOV_SAS_GPIO_CLK): {
		if (wlc->pub->up) {
			err = BCME_NOTDOWN;
			break;
		}

		if (int_val > SAS_GPIO_MAX || int_val < 0) {
			err = BCME_BADARG;
		} else {
			sas->gpio_clk = (uint32)int_val;
		}
		break;
	}
	case IOV_GVAL(IOV_SAS_GPIO_CLK): {
		*ret_int_ptr = (int32)sas->gpio_clk;
		break;
	}

	case IOV_SVAL(IOV_SAS_GPIO_DATA): {
		if (wlc->pub->up) {
			err = BCME_NOTDOWN;
			break;
		}

		if (int_val > SAS_GPIO_MAX || int_val < 0) {
			err = BCME_BADARG;
		} else {
			sas->gpio_data = (uint32)int_val;
		}
		break;
	}
	case IOV_GVAL(IOV_SAS_GPIO_DATA): {
		*ret_int_ptr = (int32)sas->gpio_data;
		break;
	}

	case IOV_SVAL(IOV_SAS_GPIO_SELECT): {
		if (wlc->pub->up) {
			err = BCME_NOTDOWN;
			break;
		}

		if (int_val > SAS_GPIO_MAX || int_val < 0) {
			err = BCME_BADARG;
		} else {
			sas->gpio_select = (uint32)int_val;
		}
		break;
	}
	case IOV_GVAL(IOV_SAS_GPIO_SELECT): {
		*ret_int_ptr = (int32)sas->gpio_select;
		break;
	}

	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
} /* wlc_sas_doiovar */

static void
wlc_sas_rssi_clear(sas_scb_t *sas_scb)
{
	/* Now clear RSSI values for this AI. */
	sas_scb->org_active = FALSE;
	sas_scb->cur_active = FALSE;
	sas_scb->rssi_index = 0;
	bzero(sas_scb->org_rssi, WL_RSSI_ANT_MAX);
	bzero(sas_scb->cur_rssi, WL_RSSI_ANT_MAX * SAS_WINDOW_SZ);
	sas_scb->notify_sent = FALSE;
	sas_scb->oob_samples = 0;

	return;
} /* wlc_sas_rssi_clear */

static void
wlc_sas_rssi_init(sas_scb_t *sas_scb)
{
	uint8 a, i;
	int32 rssi_sum;
	int32 sample_cnt;
	bool init_flag = FALSE;
	uint8 rssi_avg[WL_RSSI_ANT_MAX];

	if (sas_scb->org_active) {
		return;
	}

	if (!sas_scb->cur_active) {
		return;
	}

	/* Compute the average RSSI for each antenna. */
	for (a = 0; a < WL_RSSI_ANT_MAX; a++) {
		rssi_sum = 0;
		sample_cnt = 0;
		for (i = 0; i < SAS_WINDOW_SZ; i++) {
			if (sas_scb->cur_rssi[a][i] != WLC_RSSI_INVALID) {
				rssi_sum += (int32) sas_scb->cur_rssi[a][i];
				sample_cnt++;
			}
		}
		if (sample_cnt > 0) {
			rssi_avg[a] = (int8) (rssi_sum / sample_cnt);
		}
		if (sample_cnt == SAS_WINDOW_SZ) {
			init_flag = TRUE;
		}
	}
	if (init_flag) {
		sas_scb->org_active = TRUE;
		sas_scb->notify_sent = FALSE;
		(void)memcpy_s(sas_scb->org_rssi, WL_RSSI_ANT_MAX, rssi_avg, WL_RSSI_ANT_MAX);
	}

	return;
} /* wlc_sas_rssi_init */

/* Generate WLC_E_RSSI_CHANGE event. */
static int
wlc_sas_rssi_notify(wlc_info_t *wlc, sas_info_t *sas, struct scb *scb, sas_scb_t *sas_scb,
	uint8 antenna, int8 orig_rssi, int8 cur_rssi)
{
	sas_rssi_change_t *rssi_change;
	wlc_event_t *e;
	ratespec_t rspec;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	e = wlc_event_alloc(wlc->eventq, WLC_E_SAS_RSSI);
	if (e != NULL)
	{
		e->event.event_type = WLC_E_SAS_RSSI;
		eacopy(&scb->ea, &e->event.addr);
		e->addr = &(e->event.addr);
		e->event.datalen = sizeof(sas_rssi_change_t);
		e->data = MALLOC(wlc->osh, e->event.datalen);
		if (e->data == NULL) {
			WL_SAS_ERROR(("wl%d: %s MALLOC failed\n", WLCWLUNIT(wlc), __FUNCTION__));
			wlc_event_free(wlc->eventq, e);
			return BCME_NOMEM;
		}
		rssi_change = (sas_rssi_change_t*) e->data;
		rssi_change->antenna_index = hton16(sas_scb->client_specific_ai);
		rssi_change->orig_rssi = orig_rssi;
		rssi_change->cur_rssi = cur_rssi;
		rssi_change->antenna = antenna;
		rspec = wlc_scb_ratesel_get_primary(wlc, scb);
		// rspec = wlc_rspec_encoding_fix(scb, rspec);
		(void) wlc_sas_ratespec2wlrspec(rspec, (ratespec_t *)&rssi_change->cur_rate);
		sas_scb->rssi_events++;
		WL_SAS_DEBUG(("Generating RSSI change event for client %s AI %u, antenna %u "
			"after %u out-of-bounds intervals. Orig RSSI %d. Current RSSI %d.\n",
			bcm_ether_ntoa(&scb->ea, eabuf), sas_scb->client_specific_ai, antenna,
			sas->rssi_delta_cnt, orig_rssi, cur_rssi));
		wlc_event_if(wlc, scb->bsscfg, e, &scb->ea);
		wlc_process_event(wlc, e);
		return BCME_OK;
	}
	return BCME_NOMEM;
} /* wlc_sas_rssi_notify */

/* Check if the average of the RSSI from any antenna in an antenna index
 * has changed by a user-configurable amount for the previous 1-second
 * interval. If the RSSI is out-of-bounds, and has been for a configured
 * number of consecutive intervals, generate an RSSI change event.
 * Returns TRUE if a significant change has occurred. */
static bool
wlc_sas_rssi_check(wlc_info_t *wlc, sas_info_t *sas, struct scb *scb,
	sas_scb_t *sas_scb)
{
	uint8 a, i;
	int32 rssi_sum;
	int32 sample_cnt;
	int8 rssi_avg = 0;
	bool oob = FALSE;
	bool ack_recv = FALSE;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	if (!sas_scb->cur_active || sas_scb->notify_sent) {
		/* Did not receive an ACK on this AI during the current interval. Or,
		 * we already detected an RSSI change and generated event. Training has
		 * not been re-run since event. So no need to test again. */
		return FALSE;
	}

	/* If there are no training RSSI values for this AI, don't bother */
	for (a = 0; a < WL_RSSI_ANT_MAX; a++) {
		if (sas_scb->org_rssi[a] != WLC_RSSI_INVALID)
			break;
	}
	if (a == WL_RSSI_ANT_MAX)
		/* No training RSSI to compare */
		return FALSE;

	/* Compute the average RSSI for each antenna during this interval. */
	for (a = 0; a < WL_RSSI_ANT_MAX; a++) {
		rssi_sum = 0;
		sample_cnt = 0;
		for (i = 0; i < SAS_WINDOW_SZ; i++) {
			if (sas_scb->cur_rssi[a][i] != WLC_RSSI_INVALID) {
				rssi_sum += (int32) sas_scb->cur_rssi[a][i];
				sample_cnt++;
				ack_recv = TRUE;
			}
		}
		if (sample_cnt > 0) {
			/* Compare to training RSSI */
			rssi_avg = (int8) (rssi_sum / sample_cnt);
			if (ABS(rssi_avg - sas_scb->org_rssi[a]) > (int8) sas->rssi_delta) {
				oob = TRUE;
				WL_SAS_DEBUG(("%s rssi_avg[%d] org_rssi[%d] delta[%d]\n",
					bcm_ether_ntoa(&scb->ea, eabuf), rssi_avg,
					sas_scb->org_rssi[a], sas->rssi_delta));
				break;
			}
		}
	}
	if (oob) {
		sas_scb->oob_samples++;
		/* Now clear RSSI values for this AI. */
		sas_scb->cur_active = FALSE;
		sas_scb->rssi_index = 0;
		bzero(sas_scb->cur_rssi, WL_RSSI_ANT_MAX * SAS_WINDOW_SZ);
	}
	else if (ack_recv) {
		/* Received ACK on one or more antennas during this interval, and
		 * RSSI is in bounds on all. */
		sas_scb->oob_samples = 0;
	}

	/* Check if the number of consecutive out of bounds intervals exceeds the
	 * configured interval count. If so, generate RSSI change event. */
	if (sas_scb->oob_samples >= sas->rssi_delta_cnt) {
		if (wlc_sas_rssi_notify(wlc, sas, scb, sas_scb, a,
			sas_scb->org_rssi[a], rssi_avg) == BCME_OK) {
			sas_scb->notify_sent = TRUE;
			sas_scb->oob_samples = 0;
		}
		return TRUE;
	}
	return FALSE;
} /* wlc_sas_rssi_check */

/* Check current RSSI for every antenna index for every client. If AI is
 * out of bounds, generate event. */
static void
wlc_sas_rssi_check_all(wlc_info_t *wlc)
{
	struct scb *scb;
	struct scb_iter scbiter;
	sas_info_t *sas = (sas_info_t*) wlc->sas;
	sas_scb_t *sas_scb;

	sas->rssi_checks++;

	/* iterate over all associated clients */
	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		if (SCB_ASSOCIATED(scb)) {
			sas_scb = SAS_SCB_CUBBY(sas, scb);

			/* Init org_rssi if not yet */
			wlc_sas_rssi_init(sas_scb);

			wlc_sas_rssi_check(wlc, (sas_info_t*) wlc->sas, scb, sas_scb);

			sas_scb->is_training = FALSE;
		}
	}
} /* wlc_sas_rssi_check_all */

/* Update rete mem to notify lmac */
static void
wlc_sas_update_ratemem(wlc_info_t *wlc, struct scb *scb, uint32 type)
{
	switch (type) {
		case SAS_RM_DEFAULT_AI:
			/* update ratemem to write the default AI. */
			wlc_ratelinkmem_update_rate_entry(wlc, WLC_RLM_SPECIAL_RATE_SCB(wlc),
				NULL, 0);
			WL_SAS_INFO(("Update ratemem for default AI.\n"));
			break;
		case SAS_RM_SPECIFIC_AI:
			/* clear cache to update the new ratemem entry to write the training AI. */
			wlc_scb_ratesel_clr_cache(wlc->wrsi, NULL, scb, TRUE);
			WL_SAS_INFO(("Clear cache to update ratemem for training AI.\n"));
			break;
		case SAS_RM_TRAINING_AI:
			/* clear cache to update the new ratemem entry to write the specific AI. */
			wlc_scb_ratesel_clr_cache(wlc->wrsi, NULL, scb, TRUE);
			WL_SAS_INFO(("Clear cache to update ratemem for specific AI.\n"));
			break;
		default:
			break;
	}

} /* wlc_sas_update_ratemem */

/* Add a set of RSSI values for a given client and antenna index to the client's RSSI history. */
int BCMFASTPATH
wlc_sas_rssi_add(wlc_info_t *wlc, struct scb *scb, int8 *rssi)
{
	sas_info_t *sas;
	sas_scb_t *sas_scb;
	int i;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	if (!wlc)
		return BCME_BADARG;

	sas = (sas_info_t*) wlc->sas;
	if (!sas)
		return BCME_OK;

	if (!sas->sas_enable)
		return BCME_OK;

	sas_scb = SAS_SCB_CUBBY(sas, scb);
	if (!sas_scb)
		/* probably transient */
		return BCME_OK;

	WL_SAS_DEBUG(("wlc_sas_rssi_add %s AI:%#x RSSI[%d: %d %d %d %d]\n",
		bcm_ether_ntoa(&scb->ea, eabuf), sas_scb->client_specific_ai,
		sas_scb->rssi_index, rssi[0], rssi[1], rssi[2], rssi[3]));

	for (i = 0; i < WL_RSSI_ANT_MAX; i++) {
		sas_scb->cur_rssi[i][sas_scb->rssi_index] = rssi[i];
	}

	sas_scb->rssi_index = MODINC_POW2(sas_scb->rssi_index, SAS_WINDOW_SZ);
	sas_scb->cur_active = TRUE;
	sas_scb->tx_status_cnt++;

	return BCME_OK;
} /* wlc_sas_rssi_add */

/* Accumulate training packet transmit status for an individual training packet.
 *
 * scb - The client training packet was sent to
 * rspec - The rate at which the training packet was sent
 * ai - The antenna index used to send the training packet
 * num_retx - Number of times this training packet was retransmitted
 * rx_ack - TRUE if packet was acknowledged
 * rssi - array of RSSI values for ack packet. One value per antenna. Size of
 *        array is always WL_RSSI_ANT_MAX.
 *
 * Returns BCME_OK if the tx status is properly recorded
 *         BCME_ERROR if the SAS scb cubby is NULL
 *         other errors passed through called function.
 */
static int BCMFASTPATH
wlc_sas_train_tx_status(wlc_info_t *wlc, struct scb *scb, ratespec_t rspec,
	uint16 ai, uint16 num_retx, bool rx_ack, int8 *rssi)
{
	sas_scb_t *client_info;
	sas_rate_result_t tr_rpt;
	int i;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	if (!wlc || !wlc->sas || !scb)
		return BCME_BADARG;

	client_info = SAS_SCB_CUBBY((sas_info_t*)wlc->sas, scb);
	bzero(&tr_rpt, sizeof(sas_rate_result_t));
	tr_rpt.rspec = rspec;
	tr_rpt.tx_status_cnt = 1;
	tr_rpt.tx_retries = num_retx;
	tr_rpt.tx_noack = rx_ack ? 0 : 1;
	if (rx_ack) {
		/* RSSI if for the ACK. If we didn't get an ACK, don't record an RSSI. */
		WL_SAS_DEBUG(("wlc_sas_train_tx_status %s AI:%#x RSSI[%d %d %d %d]\n",
			bcm_ether_ntoa(&scb->ea, eabuf), ai,
			rssi[0], rssi[1], rssi[2], rssi[3]));
		for (i = 0; i < WL_RSSI_ANT_MAX; i++)
			tr_rpt.rssi_sum[i] = rssi[i];
	}

	return wlc_sas_rate_result_update(wlc, client_info, ai, &tr_rpt);
} /* wlc_sas_train_tx_status */

/* Call out from wlc_dotxstatus(). Check if tx status is for a SAS training
 * packet, and if so, record transmit attempt results. For non-training packets,
 * if the frame was ACK'd, record the RSSI of the ACK for the AI used to send
 * the frame.
 *
 * scb - destination of transmitted packet
 * p - packet that was transmitted
 * txs - transmit status
 * txh_info - generic transmit header info. Used to recover the ratespec used
 *            to transmit.
 *
 * Returns BCME_OK. */
int BCMFASTPATH
wlc_sas_dotxstatus(wlc_info_t *wlc, struct scb *scb, void *p, wlc_txs_rtc_t *rtc)
{
	sas_info_t *sas;
	sas_scb_t *sas_scb;
	ratespec_t rspec = 0;
	uint16 ai;
	uint16 num_retx = 0;
	bool rx_ack;
	bool tr_pkt_flag;
	d11txhdr_t *txh = NULL;
	d11txh_rev128_t *d11txh;
	bool training_flag;
	int8 rxpwr[WL_RSSI_ANT_MAX];
	int err;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
#endif

	/* It is common to get a NULL scb. Return silently. */
	if (!scb)
		/* This is normal, but not a tx status of interest to the SAS module */
		return BCME_OK;

	if (!wlc || !p || !rtc) {
		WL_SAS_ERROR(("Invalid argument to sas_dotxstatus.\n"));
		return BCME_OK;
	}

	sas = (sas_info_t*) wlc->sas;
	if (!sas) {
		WL_SAS_ERROR(("wl%d: %s: sas pointer not initialized.\n",
			wlc->pub->unit, __FUNCTION__));
		return BCME_OK;
	}

	if (!sas->sas_enable)
		return BCME_OK;

	sas_scb = SAS_SCB_CUBBY(sas, scb);
	if (!sas_scb)
		return BCME_OK;

	sas->tx_status++;

	if (rtc->was_acked) {
		// s8 wasn't being used at all, so the uCode now uses that area
		rxpwr[0] = (int8)((rtc->d11txsts->sw.s3 >> 16) & 0xFF);
		rxpwr[1] = (int8)((rtc->d11txsts->sw.s3 >> 24) & 0xFF);
		rxpwr[2] = (int8)((rtc->d11txsts->sw.s5 >> 16) & 0xFF);
		rxpwr[3] = (int8)((rtc->d11txsts->sw.s5 >> 24) & 0xFF);
	}

	wlc_pkt_get_txh_hdr(wlc, p, &txh);
	d11txh = &txh->rev128;

	training_flag = (ltoh16(d11txh->RateMemIdxRateIdx)
		& D11_REV128_RATE_SASTRAIN_MASK)? TRUE: FALSE;

	/* Borrowing an unused field in the transmit descriptor to indicate a training pkt. */
	if (training_flag) {

		/* This status report is for a SAS training packet */
		sas->tr_tx_status++;

		/* Get the antenna index used to transmit the pkt. */
		ai = sas_scb->client_training_ai;

		/* Tease out the ratespec used to transmit the training pkt */
		if (sas_scb->rate_rpts)
			rspec = sas_scb->rate_rpts->rspec;

		/* Get the number of times this training packet was retransmitted */
		/* num_retx = rtc->d11txsts->sw.s3 & 0xff; */
		num_retx = (uint16)((rtc->d11txsts->sw.s5) & 0xFFFF);
		if (num_retx > 0)
			num_retx--;             /* don't count original tx */

		/* Get whether this training packet was ack'd */
		rx_ack = rtc->was_acked ? TRUE: FALSE;

		if (rx_ack) {
			tr_pkt_flag = ((rtc->d11txsts->sw.s11 >> 27) & 0x1) ? TRUE: FALSE;
			if (!tr_pkt_flag) {
				WL_SAS_ERROR(("wl%d: Not a training frame %s rspec %#x ai %u.\n",
					wlc->pub->unit, bcm_ether_ntoa(&scb->ea, eabuf),
					rspec, ai));
			}
		}

		/* if rx_ack is 0 and num_retx is 0,
		 * it probably means packets did not get transmitted.
		 * Could be interesting to record that. */
		WL_SAS_INFO(("wl%d: Tx status for SAS training pkt to %s at rate: %#x on AI %u: "
			"retx: %u acked: %s.\n",
			wlc->pub->unit, bcm_ether_ntoa(&scb->ea, eabuf),
			rspec, ai, num_retx, rx_ack ? "y" : "n"));

		err = wlc_sas_train_tx_status(wlc, scb, rspec, ai, num_retx, rx_ack, rxpwr);
		if (err != BCME_OK) {
			sas->tr_tx_status_err++;
			WL_SAS_ERROR(("wl%d: Failed to update report for %s rspec %#x ai %u.\n",
				wlc->pub->unit, bcm_ether_ntoa(&scb->ea, eabuf), rspec, ai));
		}
	}
	return BCME_OK;
} /* wlc_sas_dotxstatus */

/* Get SAS enabled or not */
bool
wlc_sas_is_enabled(wlc_info_t *wlc)
{
	sas_info_t *sas = (sas_info_t*) wlc->sas;
	return sas->sas_enable;
} /* wlc_sas_is_enabled */

/* Get the default antenna index */
uint16
wlc_sas_default_ai(wlc_info_t *wlc)
{
	sas_info_t *sas = (sas_info_t*) wlc->sas;
	return sas->default_ai;
} /* wlc_sas_default_ai */

/* Get the per-client antenna index */
uint16
wlc_sas_specific_ai(wlc_info_t *wlc, struct scb *scb)
{
	sas_info_t *sas_info;
	sas_scb_t  *sas_scb;
	uint16 ai = SAS_AI_UNCONFIG;

	if (!scb) {
		return ai;
	}

	sas_info = (sas_info_t*) wlc->sas;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);
	ai = sas_scb->client_specific_ai;

	return ai;
} /* wlc_sas_specific_ai */

/* Get the current training antenna index */
uint16
wlc_sas_training_ai(wlc_info_t *wlc, struct scb *scb)
{
	sas_info_t *sas_info;
	sas_scb_t  *sas_scb;
	uint16 ai = SAS_AI_UNCONFIG;

	if (!scb) {
		return ai;
	}

	sas_info = (sas_info_t*) wlc->sas;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);
	ai = sas_scb->client_training_ai;

	return ai;
} /* wlc_sas_training_ai */

/* Get the current training rate spec */
ratespec_t
wlc_sas_training_rspec(wlc_info_t *wlc, struct scb *scb)
{
	sas_info_t *sas_info;
	sas_scb_t  *sas_scb;
	ratespec_t rspec = 0;

	if (!scb) {
		return rspec;
	}

	sas_info = (sas_info_t*) wlc->sas;
	sas_scb = SAS_SCB_CUBBY(sas_info, scb);
	if (sas_scb->rate_rpts)
		rspec = sas_scb->rate_rpts[0].rspec;

	return rspec;
} /* wlc_sas_training_rspec */
