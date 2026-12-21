/*
 * Proxd FTM method implementation - Vendor-Specific support. See twiki FineTimingMeasurement.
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
 * $Id: ftm_vs.c 872867 2026-05-20 19:18:07Z $
 */
#include "ftm_pvt.h"
#include "ftm_vs.h"
#include "ftm_mc_burst.h"
#include "ftm_iov.h"
#include <wlc_auth.h>
#include <phy_tof_api.h>
#include <wlioctl.h>

#define FTM_TPK_MAX_LEN		16u
#define FTM_TPK_PREFIX		"BCM FTM TPK"
#define NUM_FTM_TPK_PREFIXES	5

/* MC specific TPK related macros */
#define FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_20MHZ	16u
#define FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_80MHZ	32u
#define FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_20MHZ	16u
#define FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_80MHZ	32u
#define FTM_VS_MC_TPK_RI_LEN_SECURE_2_0		FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_80MHZ
#define FTM_VS_MC_TPK_RR_LEN_SECURE_2_0		FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_80MHZ
#define FTM_VS_MC_TPK_RAND_LEN_20MHZ		32u
#define FTM_VS_MC_TPK_RAND_LEN_80MHZ		64u
#define FTM_VS_MC_TPK_RI_LEN_SECURE_2_0		FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_80MHZ
#define FTM_VS_MC_TPK_RR_LEN_SECURE_2_0		FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_80MHZ

/* TODO: fix for 6G */
#define FTM_VS_MC_TPK_RAND_LEN(chanspec) \
	(CHSPEC_IS20((chanspec)) ? \
	FTM_VS_MC_TPK_RAND_LEN_20MHZ : \
	FTM_VS_MC_TPK_RAND_LEN_80MHZ)

#define FTM_VS_MC_TPK_RI_LEN_SECURE(chanspec) \
	(CHSPEC_IS20((chanspec)) ? \
	FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_20MHZ : \
	FTM_VS_MC_TPK_RI_LEN_SECURE_2_0_80MHZ)

#define FTM_VS_MC_TPK_RR_LEN_SECURE(chanspec) \
	(CHSPEC_IS20((chanspec)) ? \
	FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_20MHZ : \
	FTM_VS_MC_TPK_RR_LEN_SECURE_2_0_80MHZ)

/* ranging 1.0 support */
#define FTM_VS_MC_TPK_RI_LEN			8u
#define FTM_VS_MC_TPK_RR_LEN			8u
#define FTM_VS_MC_TPK_RI_RR_LEN			13u
#define FTM_VS_MC_TPK_BUF_LEN			128u

/* Vendor specific scb info */
typedef struct ftm_vs_vsk {
	uint8	tpk_max;
	uint8	tpk_len;
	uint8	*tpk;	/* variable */
} ftm_vs_vsk_t;

struct ftm_vs_scb_info {
	ftm_vs_vsk_t *vsk;
};

/* VSK related */
#define FTM_SCB_VSK_VALID(_ftm_scb) (\
	(_ftm_scb) != NULL && (_ftm_scb)->vsi != NULL && \
	(_ftm_scb)->vsi->vsk != NULL && \
	(_ftm_scb)->vsi->vsk->tpk_len != 0 && \
	(_ftm_scb)->vsi->vsk->tpk != NULL)

/* TODO: revise: The VSI flags serves a mean
 * to propagate session flags to burst layer and vise versa.
 */
/* all FTM types. Internal flags used in VSI related operations */
enum {
	FTM_VS_SESSION_FLAGS_NONE		= 0x00000000,
	/* MC specific */
	FTM_VS_SESSION_FLAGS_MBURST_FOLLOWUP	= 0x00000001,	/* follow up across bursts- out */
	FTM_VS_SESSION_FLAGS_VHTACK		= 0x00000004,	/* bcm in/out */
	FTM_VS_SESSION_FLAGS_SECURE		= 0x00000010,	/* secure - bcm out */
	FTM_VS_SESSION_FLAGS_QPSK		= 0x00000020,	/* qpsk/seq - bcm out */
	FTM_VS_SESSION_FLAGS_TSPT1NS		= 0x00000040,	/* 0.1ns ts resolution - bcm out */
	/* b12-15 rsvd for core selection */
	FTM_VS_SESSION_FLAGS_CORE_ROTATE	= 0x0000F000,	/* initiator core rotation */
	/* Other types flags below */
};
typedef uint16 ftm_vs_session_flags_t;

/* the following are allowed in MC VSI flags */
#define FTM_VS_MC_SESSION_FLAGS_MASK \
	(FTM_VS_SESSION_FLAGS_MBURST_FOLLOWUP | \
	FTM_VS_SESSION_FLAGS_VHTACK | \
	FTM_VS_SESSION_FLAGS_QPSK | FTM_VS_SESSION_FLAGS_TSPT1NS | \
	FTM_VS_SESSION_FLAGS_CORE_ROTATE)

enum ftm_vs_mc_ranging_type {
	FTM_VS_MC_F_NONE		= FTM_VS_F_NONE,
	FTM_VS_MC_F_VALID		= FTM_VS_F_VALID,
	FTM_VS_MC_F_TSPT1NS		= 0x0002,
	FTM_VS_MC_F_SEC_RANGING_2_0	= FTM_VS_MC_F_TSPT1NS,
	FTM_VS_MC_F_CORE_RSVD		= 0xf000,
	/* bits 12..15 reserved for core selection */
};

/* vs req params  - FTM_VS_TLV_REQ_PARAMS - see 802.11.h */
enum ftm_vs_mc_req_type {
	FTM_VS_MC_REQ_F_NONE		= FTM_VS_MC_F_NONE,
	FTM_VS_MC_REQ_F_VALID		= FTM_VS_MC_F_VALID,
	FTM_VS_MC_REQ_F_VHTACK		= 0x0004,
	FTM_VS_MC_REQ_F_SECURE		= 0x0008,
	FTM_VS_MC_REQ_F_TSPT1NS		= 0x0010,
	FTM_VS_MC_REQ_F_CORE_ROTATE	= FTM_VS_MC_F_CORE_RSVD
};

typedef struct ftm_vs_mc_req_params {
	uint16	flags;
	uint8	totfrmcnt;	/* total frames to send */
	uint8	ftm_retries;	/* number of retries per ftm */
	uint32	chanspec;	/* chanspec_t */
} ftm_vs_mc_req_params_t;

/* vs meas options/flags - FTM_VS_TLV_MEAS_INFO - see 802.11.h */
enum {
	FTM_VS_MC_MEAS_F_NONE		= FTM_VS_MC_F_NONE,
	FTM_VS_MC_MEAS_F_VALID		= FTM_VS_MC_F_VALID,
	FTM_VS_MC_MEAS_F_TSPT1NS	= FTM_VS_MC_F_TSPT1NS,	/* 0.1ns timestamps */
	FTM_VS_MC_MEAS_F_CORE_ROTATE	= FTM_VS_MC_F_CORE_RSVD
};

typedef struct ftm_vs_mc_meas_info {
	uint16			flags;
	wl_proxd_phy_error_t	phy_err;        /* phy error flag for target */
} ftm_vs_mc_meas_info_t;

/* vs multi-frame buffer - FTM_VS_TLV_MF_STATS_BUF see 802.11.h
 * may span ftm vs ies
 */
enum {
	FTM_VS_MC_MF_BUF_F_NONE		= FTM_VS_MC_F_NONE,
	FTM_VS_MC_MF_BUF_F_VALID	= FTM_VS_MC_F_VALID
};

typedef struct ftm_vs_mc_mf_buf {
	uint16	flags;
	uint16	offset;
	uint16	total;
	uint8	data[1];	/* variable */
} ftm_vs_mc_mf_buf_t;

/* vendor specific info */
enum {
	FTM_VS_MC_INFO_NONE	= 0x00,
	FTM_VS_MC_INFO_VHTACK	= 0x01
};
typedef uint32 ftm_vs_mc_info_t;

enum {
	FTM_VS_MC_TARGET_STATS_MF_BUF_RCVD		= (1u << 0u),
	FTM_VS_MC_TARGET_STATS_MF_BUF_BITFLIPS_VALID	= (1u << 1u),
	FTM_VS_MC_TARGET_STATS_MF_BUF_SNR_VALID		= (1u << 2u),
	FTM_VS_MC_TARGET_STATS_MEAS_INFO_RCVD		= (1u << 3u),
	FTM_VS_MC_TARGET_STATS_MF_STATS_BUF_RCVD	= (1u << 4u),
	FTM_VS_MC_TARGET_STATS_ALL			= 0xffffu
};
typedef uint16 ftm_vs_mc_target_stats_status_t;

typedef struct ftm_vs_mc_target_stats {
	wl_proxd_bitflips_t		bit_flips;
	wl_proxd_snr_t			snr;
	wl_proxd_phy_error_t		target_phy_error;
	ftm_vs_mc_target_stats_status_t	status;
} ftm_vs_mc_target_stats_t;
/* for ftm_vs_mc_target_stats_t->bit_flips/snr */
/* TODO: or should these be relocated to wlioctl.h near wl_proxd_bitflips_t and wl_proxd_snt_t? */
#define FTM_DEFAULT_TARGET_BITFLIPS     0xFFFFu
#define FTM_DEFAULT_TARGET_SNR          0xFFFFu

struct ftm_vs_mc_session_info {
	ftm_frame_type_t		cur_tx_ftype;		/* tx frame type being processed */
	uint				cur_tx_vs_ie_len;	/* tx vs_ie_len per frame type */

	/* TODO: revise? note: vs attributes valid only during prep_tx/rx callbacks */
	/* VSI specific flags TODO: replaced with checking sn config directly?? */
	ftm_vs_session_flags_t		flags;
	ftm_vs_mc_req_params_t		*req_params;
	ftm_vs_mc_meas_info_t		*meas_info;
	ftm_vs_mc_mf_buf_t		*mf_stats_buf_hdr;	/* stats buffer in/out */
	uint8				*mf_stats_buf_data;	/* mf stats buf data for in/out */
	uint16				mf_stats_buf_data_len;	/* mfstats buf len in/out */
	uint16				mf_stats_buf_data_max;	/* allocation rx limit */
	/* TODO: allocation on heap depending on initiator/responder ROLE?? */
	ftm_vs_mc_target_stats_t	target_stats;
	bool				rirr_phy_set;
	uint8				core_sel;
};
#define FTM_CMN_VSI(_sn)	((_sn)->ftm_state->cmn_vsi)
#define FTM_MC_VSI(_sn)		(ftm_vs_mc_session_info_t *)((_sn)->ftm_state->cmn_vsi->vsi)

#define FTM_VS_MC_REQ_TLV_LEN \
	sizeof(ftm_vs_mc_req_params_t) + \
	FTM_VENDOR_IE_HDR_LEN + TLV_HDR_LEN

#define FTM_VS_MC_MEAS_TLV_LEN \
	(sizeof(ftm_vs_mc_meas_info_t) + \
	TLV_HDR_LEN + FTM_VENDOR_IE_HDR_LEN)

#define FTM_VS_MC_MEAS_INFO_IE_TLV_LEN \
	(sizeof(ftm_vs_mc_meas_info_t) + (1 * TLV_HDR_LEN))

/* PHY_CH_EST_SMPL_SZ must be >= FTM_VS_MC_MF_BUF_MAX_LEN */
#define	PHY_CH_EST_SMPL_SZ			512u
#define FTM_VS_MC_MF_BUF_MAX_LEN		PHY_CH_EST_SMPL_SZ

/* MC specific core select related macros.
 * Encoded into the ftm_vs_mc_req_params_t (initiator) and ftm_vs_mc_meas_info_t (responder).
 */

#define FTM_VS_MC_F_NUM_CORE_MASK		0x3000u
#define FTM_VS_MC_F_CORE_SEL_MASK		0xC000u
#define FTM_VS_MC_NUM_CORE_SHIFT		12u
#define FTM_VS_MC_INIT_CORE_SEL_SHIFT		14u	/* initiator core */
#define FTM_VS_MC_RESP_CORE_SEL_SHIFT		15u	/* responder core */

#define FTM_VS_MC_INIT_CORE_SEL_SET(flags, core) do { \
	flags = ((flags) & ~FTM_VS_MC_F_CORE_SEL_MASK) \
		| ((core) << FTM_VS_MC_INIT_CORE_SEL_SHIFT); \
} while (0)

#define FTM_VS_MC_RESP_CORE_SEL_SET(flags, core) do { \
	flags = ((flags) & ~FTM_VS_MC_F_CORE_SEL_MASK) \
		| ((core) << FTM_VS_MC_RESP_CORE_SEL_SHIFT); \
} while (0)

#define FTM_VS_MC_INIT_CORE_SEL_GET(flags) \
	(((flags) & (FTM_VS_MC_F_CORE_SEL_MASK)) >> FTM_VS_MC_INIT_CORE_SEL_SHIFT)

#define FTM_VS_MC_RESP_CORE_SEL_GET(flags) \
	(((flags) & (FTM_VS_MC_F_CORE_SEL_MASK)) >> FTM_VS_MC_RESP_CORE_SEL_SHIFT)

#define FTM_VS_MC_CORE_NUM_CORE_SET(flags, num_cores) do { \
	flags = ((flags) & ~FTM_VS_MC_F_NUM_CORE_MASK) \
		| ((num_cores) << FTM_VS_MC_NUM_CORE_SHIFT); \
} while (0)

#define FTM_VS_MC_CORE_NUM_CORE_GET(flags) \
	((flags) & (FTM_VS_MC_F_NUM_CORE_MASK) >> FTM_VS_MC_NUM_CORE_SHIFT)

#define FTM_VS_MC_TX_MEAS_INFO(_vsi) (((_vsi) != NULL) && \
	FTM_VS_PARAMS_VALID((_vsi)->meas_info))

enum vs_type {
	VS_TYPE_REQ_START		= 1,
	VS_TYPE_MEASURE_END		= 2,
	VS_TYPE_MEASURE			= 3
};

/* Core rotate related implementation */
typedef struct ftm_vs_core_sel_info {
	uint8   init_core;	/* initiator core */
	uint8   resp_core;	/* responder core */
} ftm_vs_core_sel_info_t;

const ftm_vs_core_sel_info_t ftm_vs_core_table[] = {
	{0u, 0u},
	{1u, 0u},
	{0u, 1u},
	{1u, 1u},
};

/* MC specific VS callbacks for ftm_session_methods_t */
static int ftm_vs_mc_alloc_vsi_cb(ftm_session_t *sn);
static int ftm_vs_mc_free_vsi_cb(ftm_session_t *sn);
static int ftm_vs_mc_reset_vsi_cb(ftm_session_t *sn);
static uint ftm_vs_mc_tx_prep_cb(ftm_session_t *sn, ftm_frame_type_t type, wl_ftm_status_t status);
static int ftm_vs_mc_tx_fill_cb(ftm_session_t *sn, ftm_frame_type_t type, uint8 *body);
static int ftm_vs_mc_rx_cb(ftm_session_t *sn, ftm_frame_type_t type, const wlc_d11rxhdr_t *wrxh,
	const uint8 *body, uint body_len);

/* private helper functions */
static int ftm_vs_mc_process_tlvs(ftm_session_t *sn, dot11_ftm_vs_ie_t *vsp,
	uint *vsp_size, bcm_tlv_t *tlv, ftm_vs_mc_session_info_t *vsi,
	ftm_frame_type_t type);

static const ftm_vs_core_sel_info_t * ftm_vs_get_core_sel_info(ftm_session_t *sn);

static int ftm_vs_mc_set_session_info(ftm_session_t *sn);

/* retrieves core table entry based on the current burst num */
static const ftm_vs_core_sel_info_t *
ftm_vs_get_core_sel_info(ftm_session_t *sn)
{
	uint16 burst_num;
	ASSERT(FTM_VALID_SESSION(sn));
	burst_num = sn->ftm_state->burst_num;

	return &ftm_vs_core_table[(burst_num) % ARRAYSIZE(ftm_vs_core_table)];
}

/* TODO: do we need a set? */
ftm_vs_core_info_t *
ftm_vs_get_core_info(ftm_session_t *sn)
{
	ASSERT(FTM_VALID_SESSION(sn));
	ASSERT(sn->ftm_state->cmn_vsi->core_info->local_num_cores ==
		sn->ftm->ftm_cmn->num_cores);
	return sn->ftm_state->cmn_vsi->core_info;
}

int
ftm_vs_update_local_core_info(ftm_session_t *sn)
{
	int err = BCME_OK;
	ftm_vs_core_info_t *core_info;
	uint8 local_num_cores;
	uint8 local_core_sel = 0;
	const ftm_vs_core_sel_info_t *sel_core;

	ASSERT(FTM_VALID_SESSION(sn));
	core_info = ftm_vs_get_core_info(sn);
	local_num_cores = core_info->local_num_cores;
	sel_core = ftm_vs_get_core_sel_info(sn);

	if (FTM_SESSION_IS_INITIATOR(sn)) {
		local_core_sel = sel_core->init_core;
	} else if (FTM_SESSION_IS_TARGET(sn)) {
		local_core_sel = sel_core->resp_core;
	} else {
		ASSERT(0);
	}

	ASSERT(local_core_sel < core_info->local_num_cores);

	/* update local core to be the selected core based on the ftm_vs_core_table */
	core_info->local_core = (local_core_sel % local_num_cores);

	return err;
}

#ifdef FTM_NOT_YET
/*
	Allocate a FTM vendor-specific action frame for XTLVs data
	Input:
		num_tlvs: specify num of XTLVs
		tlv_data_len: specify total data len of XTLVs, not including the XTLV hdr size
	Output:
		If succeeds, return a pkt-pointer(and body_len, body pointer),
		(Note, the buffer will not be initialized; caller can use
		ftm_vs_fill_action_frmhdr() to setup the AF header later.)
		If error, return NULL
*/
/* Overhead for single fragment:
 * Vendor IE header + TLV header + MFBUF header
 */
static void*
ftm_vs_alloc_action_frame(wlc_pdsvc_info_t *pdsvc, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *da, const struct ether_addr *sa,
	const struct ether_addr *bssid, int num_tlvs, uint total_tlvs_data_len,
	uint *out_body_len, uint8 **out_body)
{
	void *pkt;
	uint body_len;
	uint8 *body;

	body_len = OFFSETOF(dot11_action_vs_frmhdr_t, data) +
		BCM_XTLV_SIZE_FOR_TLVS(total_tlvs_data_len, num_tlvs, BCM_XTLV_OPTION_ALIGN32);
	body_len = ALIGN_SIZE(body_len, 4);

	ASSERT(body_len >= DOT11_ACTION_VS_HDR_LEN);

	pkt = ftm_alloc_action_frame(pdsvc, bsscfg, da, sa, bssid,
		body_len, &body, DOT11_ACTION_CAT_VS, BRCM_FTM_VS_AF_TYPE);
	if (pkt == NULL) {
		*out_body_len = 0;
		return (void *) NULL; /* err = BCME_NOMEM; */
	}

	*out_body_len = body_len;	/* ret to caller */
	*out_body = body;

	return pkt;
}

/*
 * Fill in the FTM vendor-specific action frame header
 * Input:
 *	vs_type: specify a BRCM Vendor-Specific Action Frame type (e.g. BRCM_FTM_VS_AF_TYPE)
 *	vs_subtype: specify a subtype (e.g. BRCM_FTM_VS_INITIATOR_RPT_SUBTYPE)
*/
static int
ftm_vs_fill_action_frmhdr(uint8 *body, uint body_len, uint8 vs_type, uint8 vs_subtype)
{
	dot11_action_vs_frmhdr_t *vs_afhdr;

	if (body_len < DOT11_ACTION_VS_HDR_LEN)
		return BCME_BUFTOOSHORT;

	/* fill in vendor-specific action frame header */
	vs_afhdr = (dot11_action_vs_frmhdr_t *) body;
	bzero(vs_afhdr, DOT11_ACTION_VS_HDR_LEN);
	vs_afhdr->category = DOT11_ACTION_CAT_VS;
	(void)memcpy_s(vs_afhdr->OUI, sizeof(vs_afhdr->OUI),
		FTM_VS_OUI, (sizeof(FTM_VSI_OUI) - 1)); /* DOT11_OUI_LEN, str is NULL terminated. */
	vs_afhdr->type = vs_type;
	vs_afhdr->subtype = vs_subtype;

	return BCME_OK;
}

/*
 * Fill in FTM Initiator-Report vendor-specific action frame body (XTLV hdr+data)
 * with the caller-provided rtt_result.
 */
static int
ftm_vs_fill_initiator_rpt(wlc_ftm_info_t *ftm, ftm_session_t *sn, wl_proxd_rtt_result_t *rtt_result,
	uint8 *body, uint body_len)
{
	int err = BCME_OK;

	/* re-visit the external interface to iov out
	 * so we don't need to deal with big internal structures.
	 */
	uint16 tlv_ids[] = { WL_PROXD_TLV_ID_RTT_RESULT_V2 };
	uint body_tlv_len = 0;
	pdftm_iov_tlv_digest_t *dig;
	dot11_action_vs_frmhdr_t *vs_afhdr = (dot11_action_vs_frmhdr_t *) body;

	dig = pdftm_iov_dig_init(ftm, sn);

	/* fill in vendor-specific data with rtt_result */
	/* use pdftm iov packer to pack rtt_result in XTLV format */
	dig->tlv_data.out.rtt_result = rtt_result;
	/* TODO: EXCAST to (int *) has to be removed once
	 * len changes re made in pdftm_iov_pack
	 */
	err = pdftm_iov_pack(ftm,
		body_len - OFFSETOF(dot11_action_vs_frmhdr_t, data),
		(wl_ftm_tlv_t *) &vs_afhdr->data[0], tlv_ids, ARRAYSIZE(tlv_ids),
		dig, (int *)&body_tlv_len);
	return err;
}

/* external interface */
/*
	Transmit a FTM Initiator-Report to peer-target
*/
int
ftm_vs_tx_initiator_rpt(wlc_ftm_info_t *ftm, ftm_session_t *sn)
{
	int err = BCME_OK;
	uint	tlv_data_len;
	void *pkt;
	uint body_len = 0;
	uint8 *body;
	wl_proxd_rtt_result_t	rtt_result;

	ASSERT(ftm && sn);

	FTM_LOGPROTO(ftm, "wl%d.%d: ftm_vs_tx_initiator_rpt: handling tx"
		" initiator-rpt to " MACF "\n",
		FTM_UNIT(ftm), WLC_BSSCFG_IDX(sn->bsscfg),
		MAC2STRDBG(&sn->config->cmn_burst->peer_mac));

	/* collect the rtt-result from session manager, no detail */
	bzero(&rtt_result, sizeof(rtt_result));
	err = ftm_get_session_result(ftm, sn, &rtt_result, 0);
	if (err != BCME_OK) {
		goto done;
	}
	/* keep 'initiator' addr in the rtt-result */
	eacopy(&sn->bsscfg->cur_etheraddr, &rtt_result.peer);

	/* figure out the tlv_data_size (not including the XTLV header) */
	/* need to export ftm_iov_xxx later */
	tlv_data_len = OFFSETOF(wl_proxd_rtt_result_t, rtt) +
		(rtt_result.num_rtt + 1) * sizeof(wl_proxd_rtt_sample_t);

	/*
	* allocate an initiator-report packet (vendor-specific action frame) for tx.
	* The body contains a vendor-specific-action-frame-header followed by
	* variable XTLVs, for an initiator-report, it contains only 1 xtlv with
	* WL_PROXD_TLV_ID_RTT_RESULT.
	*/
	pkt = ftm_vs_alloc_action_frame(ftm->pd, sn->bsscfg,
		&sn->config->cmn_burst->peer_mac,
		&sn->config->cmn_burst->cur_ether_addr,
		&sn->config->cmn_burst->bssid,
		1, tlv_data_len, &body_len, &body);
	if (!pkt) {
		err = BCME_NOMEM;
		goto done;
	}

	/* fill in vendor-specific action frame header */
	err = ftm_vs_fill_action_frmhdr(body, body_len,
		BRCM_FTM_VS_AF_TYPE, BRCM_FTM_VS_INITIATOR_RPT_SUBTYPE);
	if (err != BCME_OK) {
		PKTFREE(FTM_OSH(ftm), pkt, FALSE);
		goto done;
	}

	/* fill in vendor-specific data with rtt_result */
	err = ftm_vs_fill_initiator_rpt(ftm, sn, &rtt_result, body, body_len);
	if (err != BCME_OK) {
		PKTFREE(FTM_OSH(ftm), pkt, FALSE);
		goto done;
	}

	/* transmit initiator-report to peer-target, pkt will be free */
	if (!ftm_tx(ftm->wlc, pkt, sn->bsscfg,
		0 /* TBD, sn->config->burst_config->ratespec */, /* NULL, */ err)) {
		err = BCME_TXFAIL;
		goto done;
	}

done:
	BCM_REFERENCE(err);
	/* ftm_proto_update_tx_cnt(ftm, sn, err); */
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_vs_tx_initiator_rpt: status %d for session idx %d "
		"body_len %d initiator-report\n",
		FTM_UNIT(ftm), err, sn->idx,
		body_len);
	return err;
}
#endif /* FTM_NOT_YET */

/*
	check for FTM Vendor-Specific Action Frame (e.g. Initiator Report Frame)
*/
bool
ftm_vs_is_ftm_action(wlc_ftm_info_t *ftm, const dot11_management_header_t *hdr,
	uint8 *body, uint body_len)
{
	ASSERT(FTM_VALID(ftm));
	ASSERT(body);
	ASSERT((ltoh16(hdr->fc) & FC_KIND_MASK) == FC_ACTION);

	/* check if this is a vendor-specific action frame for initiator-report */
	if (body_len >= DOT11_ACTION_VS_HDR_LEN) {
		dot11_action_vs_frmhdr_t	*vs_afhdr = (dot11_action_vs_frmhdr_t *)body;
		if ((body[DOT11_ACTION_CAT_OFF] == DOT11_ACTION_CAT_VS) &&
			(memcmp(&vs_afhdr->OUI[0], FTM_VS_OUI, DOT11_OUI_LEN) == 0) &&
			(vs_afhdr->type == BRCM_FTM_VS_AF_TYPE)) {
			/* found a VS initiator-report action frame */
			return TRUE;
		}
	}

	return FALSE;	/* not a FTM vendor-specific action frame */
}

/*
	(target-side) receive an initiator-report
	body: consist of a vendor-specific action-frame header + variable XTLVs
*/
static int
ftm_vs_handle_rx_initiator_rpt(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
	const dot11_management_header_t *hdr, const uint8 *body, uint body_len,
	const wlc_d11rxhdr_t *wrxh, ratespec_t rspec)
{
	const dot11_action_vs_frmhdr_t *vs_afhdr;
	int err = BCME_OK;
	const bcm_xtlv_t *p_tlvs;
	uint tlvs_len;
	ftm_session_t *sn = NULL;
	ftm_notify_info_t notify_info;

	/* as a target, check if the session is still active */
	sn = ftm_find_session_by_peer(ftm, &hdr->sa, WL_FTM_SESSION_FLAG_TARGET);
	FTM_LOGPROTO(ftm, "wl%d.%d: ftm_vs_handle_rx_initiator_rpt:"
		" handling rx initiator-rpt from " MACF
		", body_len=%d, sn=%p\n",
		FTM_UNIT(ftm), WLC_BSSCFG_IDX(bsscfg),
		MAC2STRDBG(&hdr->sa), body_len, OSL_OBFUSCATE_BUF(sn));

	/* no need to parse xtlvs of an initiator-report, simply propagate to the
	 * host/app if applicable (see event_mask)
	 */
	vs_afhdr = (const dot11_action_vs_frmhdr_t *) body;
	p_tlvs = (const bcm_xtlv_t *) vs_afhdr->data;
	tlvs_len = body_len - DOT11_ACTION_VS_HDR_LEN; /* including XTLV headers */

	FTM_INIT_SESSION_NOTIFY_INFO(&notify_info, NULL, &hdr->sa,
		WL_PROXD_EVENT_VS_INITIATOR_RPT,
		D11RXHDR_ACCESS_VAL(&wrxh->rxhdr, RxChan),
		rspec, (const uint8 *)p_tlvs, tlvs_len);
	(void) ftm_notify(ftm, sn != NULL ? sn->bsscfg : bsscfg,
		FTM_NOTIF_EVENT_TYPE, &notify_info);

	/* ftm_proto_update_rx_cnt(ftm, sn, err); */

	FTM_LOG_STATUS(ftm, err,
		"wl%d: ftm_vs_handle_rx_initiator_rpt: status %d for initiator-rpt"
		" vs-action with body_len %d\n",
		FTM_UNIT(ftm), err, body_len);

	return err;
}

#ifdef TOF_DBG
/*
	receive collect debug packet
	body: consist of a vendor-specific action-frame header + debug info
*/
static int
ftm_vs_handle_rx_collect(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
	const dot11_management_header_t *hdr, const uint8 *body, uint body_len,
	const wlc_d11rxhdr_t *wrxh, ratespec_t rspec)
{
	int err = BCME_OK;

	err = pdburst_rx(NULL, bsscfg, hdr, body, body_len, wrxh, rspec, NULL);

	return err;
}
#endif /* TOF_DBG */

/*
	handle receiving a FTM Vendor Specific Action Frame
*/
int
ftm_vs_rx_frame(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg, const dot11_management_header_t *hdr,
	const uint8 *body, uint body_len, const wlc_d11rxhdr_t *wrxh, ratespec_t rspec)
{
	int err;
	const dot11_action_vs_frmhdr_t *vs_afhdr;

	ASSERT(bsscfg);

	FTM_LOGPROTO(ftm, "wl%d: ftm_vs_rx_frame: handling rx Vendor Specific"
		" Action Frame, body_len=%d\n",
		FTM_UNIT(ftm), body_len);

	if (body_len < DOT11_ACTION_VS_HDR_LEN) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	err = BCME_UNSUPPORTED;
	vs_afhdr = (const dot11_action_vs_frmhdr_t *)body;
	if (vs_afhdr->type == BRCM_FTM_VS_AF_TYPE) {
		switch (vs_afhdr->subtype) {
			case BRCM_FTM_VS_INITIATOR_RPT_SUBTYPE:
				err = ftm_vs_handle_rx_initiator_rpt(ftm, bsscfg, hdr,
					body, body_len, wrxh, rspec);
			break;
#ifdef TOF_DBG
			case BRCM_FTM_VS_COLLECT_SUBTYPE:
				err = ftm_vs_handle_rx_collect(ftm, bsscfg, hdr,
					body, body_len, wrxh, rspec);
			break;
#endif /* TOF_DBG */
			default:
				ASSERT(0);
			break;
		}
	}

done:
	BCM_REFERENCE(err);
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_vs_rx_frame: exit status %d"
		" for vs-action with body length %d\n",
		FTM_UNIT(ftm), err, body_len);
	/* we handled the errors if any, say okay */
	return BCME_OK;
}

/* Updates session flags based on VSI */
static int
ftm_vs_mc_set_session_info(ftm_session_t *sn)
{
	ftm_session_state_t *sst;
	int err = BCME_OK;
	const ftm_vs_mc_session_info_t *vsi = NULL;

	ASSERT(FTM_VALID_SESSION(sn));
	vsi = FTM_MC_VSI(sn);
	ASSERT(vsi);

	sst = sn->ftm_state;
	if (!sst || !FTM_COMMON_CONFIG(sn) || !FTM_MC_CONFIG(sn)) {
		err = BCME_BADARG;
		goto done;
	}

	if (vsi->flags & FTM_VS_SESSION_FLAGS_VHTACK) {
		((ftm_mc_session_config_t *)(sn)->user_config->type_config)->flags |=
			WL_FTM_SESSION_FLAG_VHTACK;
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_VHTACK;
	} else {
		((ftm_mc_session_config_t *)(sn)->user_config->type_config)->flags &=
			~WL_FTM_SESSION_FLAG_VHTACK;
		FTM_MC_CONFIG(sn)->flags &= ~WL_FTM_SESSION_FLAG_VHTACK;
	}
	if (vsi->flags & FTM_VS_SESSION_FLAGS_SECURE) {
		sn->user_config->cmn_config->flags |= WL_FTM_SESSION_FLAG_SECURE;
		FTM_COMMON_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_SECURE;
	} else {
		sn->user_config->cmn_config->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
		FTM_COMMON_CONFIG(sn)->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
	}
	if (vsi->flags & FTM_VS_SESSION_FLAGS_CORE_ROTATE) {
		sn->user_config->cmn_config->flags |= WL_FTM_SESSION_FLAG_CORE_ROTATE;
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_CORE_ROTATE;
	} else {
		sn->user_config->cmn_config->flags &= ~WL_FTM_SESSION_FLAG_CORE_ROTATE;
		FTM_MC_CONFIG(sn)->flags &= ~WL_FTM_SESSION_FLAG_CORE_ROTATE;
	}

	/* no vs attributes returned here */
done:
	return err;
}

/* packing support - packing involves taking parameters from session and
 * burst session info and packing to output/frame. burst session info
 * may be updated in the process, but session remains unchanged
 */
static int
ftm_vs_mc_pack_req_params(ftm_session_t *sn, ftm_vs_mc_session_info_t *vsi, uint8 *buf)
{
	uint16 flags = 0;
	ASSERT(vsi);

	/* store flags */
	flags |= FTM_VS_MC_REQ_F_VALID;

	if (FTM_SESSION_MC_IS_VHTACK(sn)) {
		flags |= FTM_VS_MC_REQ_F_VHTACK;
		vsi->flags |= FTM_VS_SESSION_FLAGS_VHTACK;
	}

	if (FTM_SESSION_CORE_SEL(sn)) {
		vsi->flags |= FTM_VS_SESSION_FLAGS_CORE_ROTATE;
		flags |= FTM_VS_MC_REQ_F_CORE_ROTATE;
	}

	if (vsi->flags & FTM_VS_SESSION_FLAGS_CORE_ROTATE) {
		FTM_VS_CORE_SEL_SET(flags, vsi->core_sel);
		vsi->flags |= FTM_VS_MC_REQ_F_CORE_ROTATE;
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_CORE_ROTATE;
		sn->tgt_core = vsi->core_sel;
		FTM_TRACE(("%s tgt_core %d\n", __FUNCTION__, sn->tgt_core));
	}

	store16_ua(buf, flags);
	buf += sizeof(flags);

	/* store total frame count */
	*buf++ = vsi->req_params->totfrmcnt;
	*buf++ = vsi->req_params->ftm_retries;

	store32_ua(buf, FTM_COMMON_BURST_CONFIG(sn)->chanspec);
	buf += sizeof(uint32);

	return BCME_OK;
}

static int
ftm_vs_mc_pack_meas_info(ftm_session_t *sn, ftm_vs_mc_session_info_t *vsi, uint8 *buf)
{
	uint16 flags = 0;

	ASSERT(vsi);

	bzero(buf, sizeof(ftm_vs_mc_meas_info_t));

	/* store flags */
	flags |= FTM_VS_MC_MEAS_F_VALID;

	flags |= FTM_VS_MC_MEAS_F_TSPT1NS;
	vsi->flags |= FTM_VS_SESSION_FLAGS_TSPT1NS;

	FTM_VS_RESP_CORE_SEL_SET(flags, sn->tgt_core);

	store16_ua(buf, flags);
	buf += sizeof(flags);

	store32_ua(buf, vsi->meas_info->phy_err);
	buf += sizeof(wl_proxd_phy_error_t);

	return BCME_OK;
}

/* unpacking support - unpacking involves taking parameters from buffer/frame
 * and updating the session and corresponding burst info.
 */
static int
ftm_vs_mc_unpack_req_params(ftm_session_t *sn, const uint8* buf, uint len,
	ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;
	uint16 flags;

	ASSERT(vsi);

	vsi->req_params->flags = FTM_VS_MC_F_NONE;

	/* note: length check for each field - so fields may be added at end */
	if (len  < sizeof(flags)) {
		err = BCME_BADLEN;
		goto done;
	}

	flags = ltoh16_ua(buf);
	buf += sizeof(flags);

	if (!(flags & FTM_VS_MC_REQ_F_VALID)) { /* ignore invalid */
		goto done;
	}

	vsi->req_params->flags = flags;

	if (flags & FTM_VS_MC_REQ_F_VHTACK) {
		vsi->flags |= FTM_VS_SESSION_FLAGS_VHTACK;
		((ftm_mc_session_config_t *)sn->user_config->type_config)->flags |=
			WL_FTM_SESSION_FLAG_VHTACK;
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_VHTACK;
	}

	if (flags & FTM_VS_MC_REQ_F_TSPT1NS) {
		vsi->flags |= FTM_VS_SESSION_FLAGS_TSPT1NS;
		sn->ftm_state->flags |= FTM_SESSION_TSPT1NS;
	}

	if (flags & FTM_VS_MC_REQ_F_CORE_ROTATE) {
		vsi->flags |= FTM_VS_SESSION_FLAGS_CORE_ROTATE;
		sn->user_config->cmn_config->flags |= WL_FTM_SESSION_FLAG_CORE_ROTATE;
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_CORE_ROTATE;
		sn->tgt_core = FTM_VS_CORE_SEL_GET(flags);
		FTM_TRACE(("%s tgt_core %d\n", __FUNCTION__, sn->tgt_core));
	}

	if (len > OFFSETOF(ftm_vs_mc_req_params_t, totfrmcnt)) {
		vsi->req_params->totfrmcnt = *buf++;
	}

	if (len > OFFSETOF(ftm_vs_mc_req_params_t, ftm_retries)) {
		/* NOTE: this is MC specific. Should it be ? */
		vsi->req_params->ftm_retries = *buf++;
		/* limit/validate retries */
		ftm_proto_set_max_retries(sn, vsi->req_params->ftm_retries);
	}

	if (len >= (OFFSETOF(ftm_vs_mc_req_params_t, chanspec) + sizeof(uint32))) {
		uint32 chanspec = ltoh32_ua(buf);
		if (!wf_chspec_valid((chanspec_t)chanspec)) {
			err = BCME_BADCHAN;
			goto done;
		}
		vsi->req_params->chanspec = chanspec;
		sn->user_config->cmn_burst->chanspec = (chanspec_t)chanspec;
		sn->config->cmn_burst->chanspec = (chanspec_t)chanspec;
	}

done:
	return err;
}

static int
ftm_vs_mc_unpack_meas_info(ftm_session_t *sn, const uint8* buf, uint len,
	ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;
	uint16 flags;
	uint16 tgt_core_rx;
	ASSERT(vsi);

	vsi->meas_info->flags = FTM_VS_MC_F_NONE;

	/* note: length check for each field - so fields may be added at end */
	if (len  < sizeof(flags)) {
		err = BCME_BADLEN;
		goto done;
	}

	flags = ltoh16_ua(buf);

	if (FTM_SESSION_CORE_SEL(sn)) {
		tgt_core_rx = FTM_VS_RESP_CORE_SEL_GET(flags);
		if (tgt_core_rx != sn->tgt_core) {
			FTM_ERR(("%s: sent tgt_core %d, but core %d was used\n", __FUNCTION__,
				sn->tgt_core, tgt_core_rx));
			sn->tgt_core = tgt_core_rx;
		}
		FTM_TRACE(("%s tgt_core_rx %d\n", __FUNCTION__, tgt_core_rx));
	}

	buf += sizeof(flags);

	if (!(flags & FTM_VS_MC_MEAS_F_VALID)) { /* ignore invalid */
		goto done;
	}

	vsi->meas_info->flags = flags;
	if (flags & FTM_VS_MC_MEAS_F_TSPT1NS) {
		/* If the vendor device does not set the .01ns timestamp
		 * bit in the measurement frame, still force set the flag to
		 * then use the nanosecond timestamps if ranging2.0 flag
		 * is set in the VS sec param received.
		 */
		vsi->flags |= FTM_VS_SESSION_FLAGS_TSPT1NS;
		sn->ftm_state->flags |= FTM_SESSION_TSPT1NS;
	}
	if (len < (sizeof(flags) + sizeof(uint32))) {
		err = BCME_BADLEN;
		goto done;
	}
	vsi->meas_info->phy_err = ltoh32_ua(buf);

done:
	return err;
}

static int
ftm_vs_mc_unpack_mf_stats_buf(ftm_session_t *sn, const uint8* buf, uint len,
	ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;
	uint16 flags;
	uint16 offset;
	uint16 total;
	ASSERT(vsi);

	vsi->mf_stats_buf_hdr->flags = FTM_VS_MC_F_NONE;
	if (len < sizeof(flags)) {
		err = BCME_BADLEN;
		goto done;
	}

	flags = ltoh16_ua(buf);
	buf += sizeof(flags);
	len -= sizeof(flags);
	if (!(flags & FTM_VS_MC_MEAS_F_VALID)) {
		goto done;
	}

	if (len < (OFFSETOF(ftm_vs_mc_mf_buf_t, data) - sizeof(flags))) {
		goto done;
	}

	offset = vsi->mf_stats_buf_hdr->offset = ltoh16_ua(buf);
	buf += sizeof(offset);
	len -= sizeof(offset);

	total = vsi->mf_stats_buf_hdr->total = ltoh16_ua(buf);
	buf += sizeof(total);
	len -= sizeof(total);

	/* len already adjusted above, represents remaining data length */
	if ((offset + len) > vsi->mf_stats_buf_data_max) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	/* note: vs_mf_stats_buf_data_len should match total when rx is done */
	err = memcpy_s(&vsi->mf_stats_buf_data[offset], (vsi->mf_stats_buf_data_max - offset),
		buf, len);
	if (err != BCME_OK) {
		goto done;
	}
	vsi->mf_stats_buf_data_len += len;

done:
	return err;
}

static void
ftm_vs_init_vs_ie(ftm_session_t *sn, uint8 *buf, uint len,
	dot11_ftm_vs_ie_t **out_vsp, bcm_tlv_t **tlvp)
{
	dot11_ftm_vs_ie_t *vsp;

	ASSERT(len <= BCM_TLV_MAX_DATA_SIZE);

	vsp = (dot11_ftm_vs_ie_t *)buf;
	*out_vsp = vsp;

	vsp->id = DOT11_MNG_PROPR_ID;
	vsp->len = (uint8)len;
	(void)memcpy_s(vsp->oui, sizeof(vsp->oui),
		FTM_VS_OUI, (sizeof(FTM_VS_OUI) - 1)); /* DOT11_OUI_LEN, str is NULL terminated. */
	vsp->sub_type = FTM_VS_IE_TYPE;
	vsp->version = FTM_VS_PARAMS_VERSION;

	*tlvp = (bcm_tlv_t *)vsp->tlvs;
}

/* populate tlv id, len and return length to end of tlv */
static int
ftm_vs_params_tlv_init(ftm_session_t *sn, uint8 tlv_id, uint8 tlv_len,
	const uint8 *body, uint body_max, bcm_tlv_t *tlvp, uint *out_len)
{
	uint len;
	int err = BCME_OK;

	len = (uint8 *)tlvp - body;
	len += BCM_TLV_HDR_SIZE + tlv_len;
	if (len > body_max) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	tlvp->id = tlv_id;
	tlvp->len = tlv_len;

done:
	*out_len = len;
	return err;
}

static int
ftm_vs_mc_tx_fill_ftmr(ftm_session_t *sn, uint8 *body, uint body_max,
	bcm_tlv_t *tlvp, uint *len, ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;
	ASSERT(vsi);

	if (FTM_VS_PARAMS_VALID(vsi->req_params)) {
		err = ftm_vs_params_tlv_init(sn, FTM_VS_TLV_REQ_PARAMS,
			sizeof(ftm_vs_mc_req_params_t), body, body_max, tlvp, len);
		if (err != BCME_OK) {
			goto done;
		}
		err = ftm_vs_mc_pack_req_params(sn, vsi, tlvp->data);
		if (err != BCME_OK) {
			goto done;
		}
		tlvp = BCM_TLV_NEXT(tlvp);
	}

done:
	return err;
}

static int
ftm_vs_mc_tx_fill_ftm(ftm_session_t *sn, uint8 *body, uint body_max,
	bcm_tlv_t *tlvp, uint *len, ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;

	ASSERT(vsi);

	/* TODO: use seq_state instead */
	if (ftm_mc_burst_get_tof_txcnt(sn) % TOF_DEFAULT_FTMCNT_SEQ == 0) {
		/* We are preparing for the first FTM frame.
		 * tof_txcnt is incremented after txstatus.
		 */

		if (FTM_VS_PARAMS_VALID(vsi->meas_info)) {
			err = ftm_vs_params_tlv_init(sn, FTM_VS_TLV_MEAS_INFO,
				sizeof(ftm_vs_mc_meas_info_t), body, body_max, tlvp, len);
			if (err != BCME_OK) {
				goto done;
			}
			err = ftm_vs_mc_pack_meas_info(sn, vsi, tlvp->data);
			if (err != BCME_OK) {
				goto done;
			}
			tlvp = BCM_TLV_NEXT(tlvp);
		}

	}

done:
	return err;
}

/* prepare frame - add vendor specific information */
static int
ftm_vs_mc_tx_fill_cb(ftm_session_t *sn, ftm_frame_type_t type, uint8 *body)
{
	dot11_ftm_vs_ie_t *vsp = NULL;
	uint len = 0; /* total body len */
	int err = BCME_OK;
	bcm_tlv_t *tlvp;
	uint body_max = 0;
	uint max_tlv_len = BCM_TLV_HDR_SIZE + BCM_TLV_MAX_DATA_SIZE;
	ftm_vs_mc_session_info_t *vsi = NULL;

	ASSERT(FTM_VALID_SESSION(sn));
	vsi = FTM_MC_VSI(sn);
	if (!vsi) {
		FTM_ERR(("ftm_vs_mc_tx_fill_cb: vsi is NULL, skip.\n"));
		goto done;
	}

	body_max = vsi->cur_tx_vs_ie_len;
	ASSERT(vsi->cur_tx_ftype == type);

	len += OFFSETOF(dot11_ftm_vs_ie_t, tlvs);
	if (body_max == 0) {
		/* no VS IE required for this frame
		 * as per ftm_vs_mc_get_ie_len and ftm_vs_mc_init_vsi_tx
		 */
		return BCME_OK;
	}

	if (len > max_tlv_len || len > body_max) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	ftm_vs_init_vs_ie(sn, body, len, &vsp, &tlvp);

	switch (type) {
	case FTM_FRAME_TYPE_FTM_REQ:
		err = ftm_vs_mc_tx_fill_ftmr(sn, body, body_max, tlvp, &len, vsi);
		if (err != BCME_OK) {
			goto done;
		}
		break;
	case FTM_FRAME_TYPE_FTM:
		if ((err = ftm_vs_mc_tx_fill_ftm(sn, body, body_max, tlvp, &len, vsi)) != BCME_OK) {
			goto done;
		}
		break;
	default:
		break;
	}
	if (vsp) {
		/* adjust len to exclude id and len fields. */
		vsp->len = (uint8)len - OFFSETOF(dot11_ftm_vs_ie_t, oui);
	}
done:
	if (err != BCME_OK) {
		len = 0;
	}
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_vs_mc_tx_fill_cb: "
		"status %d for sn idx %d type %d\n",
		FTM_UNIT(sn->ftm), err, sn->idx, type);
	return err;
}

/* Function to process the tlvs off the measurement frames */
static int
ftm_vs_mc_process_tlvs(ftm_session_t *sn, dot11_ftm_vs_ie_t *vsp,
	uint *vsp_size, bcm_tlv_t *tlv, ftm_vs_mc_session_info_t *vsi,
	ftm_frame_type_t type)
{
	int err = BCME_OK;

	ASSERT(vsi);
	ASSERT(FTM_VALID_SESSION(sn));

	switch (tlv->id) {
	case FTM_VS_TLV_REQ_PARAMS:
		if ((type != FTM_FRAME_TYPE_FTM_REQ) || !vsi->req_params) {
			break;
		}
		err = ftm_vs_mc_unpack_req_params(sn, tlv->data, tlv->len, vsi);
		break;

	case FTM_VS_TLV_MEAS_INFO:
		if (type != FTM_FRAME_TYPE_FTM && type != FTM_FRAME_TYPE_VS_MEAS_END) {
			break;
		}
		err = ftm_vs_mc_unpack_meas_info(sn, tlv->data, tlv->len, vsi);
		if (err) {
			FTM_ERR(("Error unpacking target phy err tlv %d\n", tlv->id));
			break;
		}
		vsi->target_stats.status |= FTM_VS_MC_TARGET_STATS_MEAS_INFO_RCVD;
		vsi->target_stats.target_phy_error = vsi->meas_info->phy_err;
		break;

	case FTM_VS_TLV_TIMING_PARAMS:
		if (type != FTM_FRAME_TYPE_FTM) {
			break;
		}
		break;
	case FTM_VS_TLV_MF_BUF: /* use the same mf_stats_buf */
		if (type != FTM_FRAME_TYPE_VS_MEAS_END) {
			break;
		}
		err = ftm_vs_mc_unpack_mf_stats_buf(sn, tlv->data, tlv->len, vsi);
		if (err) {
			goto done;
		}

		if (vsi->target_stats.status & FTM_VS_MC_TARGET_STATS_MF_BUF_RCVD) {
			vsi->target_stats.status |= FTM_VS_MC_TARGET_STATS_MF_BUF_BITFLIPS_VALID;
			vsi->target_stats.status |= FTM_VS_MC_TARGET_STATS_MF_BUF_SNR_VALID;
		}
		break;

	default: /* ignore unsupported tlvs */
		break;
	}

done:
	return err;
}

/* Called by rx callback. Precondition: params are unpacked */
static int
ftm_vs_mc_rx_process_vs_params(ftm_session_t *sn, ftm_vs_mc_session_info_t *vsi)
{
	int err = BCME_OK;

	/* session is already updated in vs rx. update burst */
	/* TODO:
	 * 1. consolidate WL_FTM_SESSION_FLAG_SECURE with session flag??
	 * 2. FLAG_VHT?
	 * 3. totfrmcnt?
	 */
	if (FTM_SESSION_IS_TARGET(sn)) {
		if (FTM_VS_PARAMS_VALID(vsi->req_params)) {
			/* TODO: revisit: map VS_MC_XYZ_F_ABC to WL_FTM_SESSION_FLAG_ABC */
			ftm_mc_burst_update_session_flags(sn, WL_FTM_SESSION_FLAG_VHTACK,
				(vsi->req_params->flags & FTM_VS_MC_REQ_F_VHTACK)? TRUE : FALSE);
			ftm_mc_burst_update_session_flags(sn, WL_FTM_SESSION_FLAG_CORE_ROTATE,
				(vsi->req_params->flags &
				FTM_VS_MC_REQ_F_CORE_ROTATE)? TRUE : FALSE);
			ftm_mc_burst_set_totfrmcnt(sn, vsi->req_params->totfrmcnt);
		}
	}

	return err;
}

/* receive frame - parse vendor specific information */
/* TODO: some code path does not have ai */
/* body and body_len should be at after respective FTM/FTMR and ftm params tlv. */
/* TODO: combine with new ftm_proto_action_info_t as below */
/*
struct ftm_proto_action_info {
	ftm_frame_type_t		frame_type;
	void				*frame //ftm req, ftm, lmr
	uint				frame_len;
	const dot11_management_header_t	*hdr;
	const uint8			*body;
	uint				body_len;
	const wlc_d11rxhdr_t		*wrxh;
	ratespec_t			rspec;
	union {
		dot11_rmreq_ftm_lci_t	*lci_req;
		dot11_rmrep_ftm_lci_t	*lci_rep;
	};
	union {
		dot11_rmreq_ftm_civic_t	*civic_req;
		dot11_rmrep_ftm_civic_t	*civic_resp;
	};
	ftm_session_t			*sn;
	const ftm_params_t		*params;
};
*/

static int
ftm_vs_mc_rx_cb(ftm_session_t *sn, ftm_frame_type_t type, const wlc_d11rxhdr_t *wrxh,
	const uint8 *body, uint body_len)
{
	int err = BCME_OK;
	bcm_tlv_t *tlv = NULL;
	uint8 vtype = FTM_VS_IE_TYPE;
	dot11_ftm_vs_ie_t *vsp;
	uint vsp_size;
	ftm_vs_mc_session_info_t *vsi = NULL;
	const d11rxhdr_t *rxh;
	wl_proxd_params_tof_tune_t *tunep = NULL;

	ASSERT(FTM_VALID_SESSION(sn));

	if (!body_len) {
		return BCME_OK;
	}
	tunep = ftm_get_tof_tunep(sn->ftm, NULL);

	if (tunep != NULL) {
		/* initialize tgt_core to tunep->core */
		sn->tgt_core = tunep->core;
	}
	vsi = FTM_MC_VSI(sn);
	ASSERT(vsi);

	rxh = &wrxh->rxhdr;

	if (type == FTM_FRAME_TYPE_FTM) {
		if (!(D11RXHDR_ACCESS_VAL(rxh, RxStatus1) & htol16(RXS_TOFINFO))) {
			err = BCME_OK;
			goto done;
		}
	}

	while ((tlv = bcm_find_vendor_ie((const void *)body,
		body_len, FTM_VS_OUI,
		&vtype, sizeof(vtype))) != NULL) {

		if (tlv->len < sizeof(dot11_ftm_vs_ie_t)) {
			err = BCME_BADLEN;
			goto done;
		}

		vsp = (dot11_ftm_vs_ie_t *)tlv;
		vsp_size = vsp->len + BCM_TLV_HDR_SIZE;

		if (vsp->version != FTM_VS_PARAMS_VERSION) {
			err = WL_FTM_E_VERNOSUPPORT;
			goto done;
		}

		if (vsp_size > body_len) {
			err = BCME_BADLEN;
			goto done;
		}

		body += vsp_size;
		body_len -= vsp_size;
		if ((vsp_size >= OFFSETOF(dot11_ftm_vs_ie_t, tlvs))) {
			vsp_size -= OFFSETOF(dot11_ftm_vs_ie_t, tlvs);
		} else {
			err = BCME_BADLEN;
			goto done;
		}

		/* traverse process our tlvs */
		for (tlv = (bcm_tlv_t *)vsp->tlvs; tlv && bcm_valid_tlv(tlv, vsp_size);
			tlv = bcm_next_tlv(tlv, (int *)&vsp_size)) {
			err = ftm_vs_mc_process_tlvs(sn, vsp, &vsp_size, tlv, vsi, type);
			if (err != BCME_OK) {
				goto done;
			}
		}
	}

	err = ftm_vs_mc_rx_process_vs_params(sn, vsi);
	if (err != BCME_OK) {
		goto done;
	}

	if (tunep != NULL) {
		ftm_mc_update_tunep_values(tunep, FTM_COMMON_BURST_CONFIG(sn)->chanspec,
			FTM_SESSION_MC_IS_VHTACK(sn));
	}
done:
	if (err != BCME_OK) {
		/* If there is not our vendor ie, need to clear  proprietary options
		 * for ftmr and ftm1. Not all measurement frames  have the vendor ie.
		 * Remap error so that burst handling can clear the options
		 */
		if ((err == BCME_NOTFOUND) && ((type == FTM_FRAME_TYPE_FTM_REQ) ||
			!(sn->ftm_state->flags & FTM_SESSION_FTM1_RCVD))) {
			err = WL_FTM_E_NOT_BCM;
			/* clear vendor options if peer is not bcm */
			(void)ftm_vs_mc_reset_vsi_cb(sn);
			/* clear session flags accordingly */
			(void)ftm_vs_mc_set_session_info(sn);

			/* TODO: cleaner way to update burstp->flags to clear the vendor flags? */
			/* TODO: can burst status flags be combined to ftm_state->flags? */
			(void)ftm_mc_burst_update_session_flags(sn,
				(WL_FTM_SESSION_FLAG_SECURE |
				WL_FTM_SESSION_FLAG_CORE_ROTATE),
				FALSE); /* clear these flags in burst */
			/* TODO: a way to "sync" burst/vsi/session flags after burst initiation. */
		}
	}
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_vs_mc_rx_cb: status %d tgt_core %d sn idx %d\n",
		FTM_UNIT(sn->ftm), err, sn->tgt_core, sn->idx);
	return err;
}

/* API to get "ftm_vs_mc_req_params_t" from FTM VS IE
*
* @param vs_ie: FTM vendor specific in dot11_ftm_vs_ie_pyld_t format
* @param vs_ie_len: Length of FTM vs IE
* @param req_params_tlv_len: pointer to store length of FTM_VS_TLV_REQ_PARAMS if found
* @return : Pointer to ftm_vs_mc_req_params_t buf if found
*/
static const uint8 *
ftm_vs_get_req_params_tlv(const dot11_ftm_vs_ie_pyld_t *vs_ie, uint8 vs_ie_len,
	uint16 *req_params_tlv_len)
{
	const uint8 *vs_req_params = NULL;
	const ftm_vs_tlv_t *tlvs = (const ftm_vs_tlv_t *)vs_ie->tlvs;
	uint8 tlvs_len;

	/* Validate vs_ie_len before subtraction to prevent underflow */
	if (vs_ie_len < OFFSETOF(dot11_ftm_vs_ie_pyld_t, tlvs)) {
		vs_req_params = NULL;
		goto done;
	}
	tlvs_len = vs_ie_len - OFFSETOF(dot11_ftm_vs_ie_pyld_t, tlvs);

	/* Check version */
	if (vs_ie->version != FTM_VS_PARAMS_VERSION) {
		vs_req_params = NULL;
		goto done;
	}
	vs_req_params = bcm_get_data_from_xtlv_buf((const uint8*)tlvs, tlvs_len,
		FTM_VS_TLV_REQ_PARAMS, req_params_tlv_len,
		BCM_XTLV_OPTION_LENU8 | BCM_XTLV_OPTION_IDU8);

	/* check for valid req_params */
	if (!vs_req_params || (*req_params_tlv_len != sizeof(ftm_vs_mc_req_params_t))) {
		vs_req_params = NULL;
	}
done:
	return vs_req_params;
}

/* API to pack FTM vendor specific TLVs.
* This will be carried over Nan Vendor specific attribute
* in Ranging Req/Resp frames for exchanging the VS capabilities
*
* @param vs_ie_out: output buffer for packing the FTM vendor elements
* @param vs_ie_in: FTM tlvs received from peer in "ftm_vs_tlv_t" format.
* NULL in case of initiator
* @param vs_ie_in_len: Length of FTM tlvs received from peer.
* NOTE: used by nan component
*/
uint16
wlc_ftm_build_vs_req_params(wlc_ftm_info_t *ftm, wl_ftm_session_id_t sid,
	dot11_ftm_vs_ie_pyld_t *vs_ie_out, const dot11_ftm_vs_ie_pyld_t *vs_ie_in,
	uint8 vs_ie_in_len)
{
	const ftm_vs_mc_req_params_t *vs_req_params_rx = NULL;
	uint16 vs_req_params_rx_len;
	ftm_vs_mc_req_params_t *vs_req_params = NULL;
	ftm_vs_tlv_t *tlvs = NULL;
	uint16 total_len = 0;

	if (vs_ie_in) {
		/* get req_params_tlv */
		vs_req_params_rx = (const ftm_vs_mc_req_params_t*)
			ftm_vs_get_req_params_tlv(vs_ie_in, vs_ie_in_len, &vs_req_params_rx_len);
		/* Invalid req_params */
		if (!vs_req_params_rx) {
			total_len = 0;
			goto done;
		}
	}
	/* FTM VS main Header */
	if (vs_ie_out) {
		vs_ie_out->sub_type = BRCM_FTM_IE_TYPE;
		vs_ie_out->version = FTM_VS_PARAMS_VERSION;
	}
	total_len += OFFSETOF(dot11_ftm_vs_ie_pyld_t, tlvs);

	/* FTM VS sub TLV header */
	if (vs_ie_out) {
		tlvs = (ftm_vs_tlv_t *)(vs_ie_out->tlvs);
		tlvs->id = FTM_VS_TLV_REQ_PARAMS;
		tlvs->len = sizeof(*vs_req_params);
	}
	total_len += BCM_TLV_HDR_SIZE;

	/* FTM VS request params */
	if (vs_ie_out) {
		vs_req_params = (ftm_vs_mc_req_params_t *)tlvs->data;
		/* In case of responder, validate the received req_params
		* with it own cap and respond.
		*/
		if (vs_req_params_rx) { /* responder */
			if (vs_req_params_rx->flags & FTM_VS_MC_REQ_F_VHTACK) {
				vs_req_params->flags |= FTM_VS_MC_REQ_F_VHTACK;
			}
		}
		/* In case of initiator send the supported Caps */
		if (!vs_ie_in) { /* initiator */
			vs_req_params->flags |= FTM_VS_MC_REQ_F_VHTACK;
		}
	}
	total_len += sizeof(*vs_req_params);
done:
	return total_len;
}

/* Parse the FTM VS TLVs and config them over the given session.
*
* @param ftm: wlc FTM handle
* @param sid: FTM session ID;
* @param vs_ie: FTM prop IE.
* These params are parsed and set in session config
* @param vs_ie_len: Length of FTM Prop IE
* NOTE: used by nan component
*/
int
wlc_ftm_set_session_vs_req_params(wlc_ftm_info_t * ftm, wl_ftm_session_id_t sid,
	const dot11_ftm_vs_ie_pyld_t *vs_ie, uint16 vs_ie_len)
{
	int err = BCME_OK;
	ftm_session_t *sn;
	uint16 vs_req_params_len;
	const ftm_vs_mc_req_params_t *vs_req_params = NULL;

	sn = ftm_find_session_by_sid(ftm, sid);
	if (!sn) {
		err = WL_FTM_E_INVALID_SESSION;
		goto done;
	}

	vs_req_params = (const ftm_vs_mc_req_params_t *)ftm_vs_get_req_params_tlv(vs_ie,
		vs_ie_len, &vs_req_params_len);
	if (!vs_req_params) {
		err = BCME_BADARG;
		goto done;
	}

	if (vs_req_params->flags & FTM_VS_MC_REQ_F_VHTACK) {
		FTM_MC_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_VHTACK;
	}
	/* handle other params if required */
done:
	FTM_LOG_STATUS(ftm, err, "wl%d: wlc_ftm_set_session_vs_req_params: "
		"set vs params for sid %d status %d\n", FTM_UNIT(ftm), sid, err);
	return err;
}

/* helper function to free MC specific VSI */
static int
ftm_vs_mc_free_vsi(ftm_session_t *sn)
{
	ftm_vs_mc_session_info_t *vsi = FTM_MC_VSI(sn);

	if (!vsi) {
		return BCME_OK;
	}

	MFREE(FTM_OSH(sn->ftm), vsi->req_params, sizeof(*vsi->req_params));
	MFREE(FTM_OSH(sn->ftm), vsi->meas_info, sizeof(*vsi->meas_info));
	MFREE(FTM_OSH(sn->ftm), vsi->mf_stats_buf_hdr,
		sizeof(*vsi->mf_stats_buf_hdr));
	MFREE(FTM_OSH(sn->ftm), vsi->mf_stats_buf_data,
		vsi->mf_stats_buf_data_max);
	MFREE(FTM_OSH(sn->ftm), vsi, sizeof(*vsi));
	sn->ftm_state->cmn_vsi->vsi = NULL;

	return BCME_OK;
}

/* TODO: optimize as per session configuration?
 * Called in ftm_alloc_session (initiator/responder)
 * These are used both RX/TX so allocate all for now.
 */
static int
ftm_vs_mc_alloc_vsi_cb(ftm_session_t *sn)
{
	int err = BCME_OK;
	ftm_vs_mc_session_info_t *vsi = NULL;
	osl_t *osh = NULL;

	ASSERT(FTM_VALID_SESSION(sn));

	if (FTM_MC_VSI(sn) != NULL) {
		/* session is reset but not freed */
		return BCME_OK;
	}

	osh = FTM_OSH(sn->ftm);

	vsi = (ftm_vs_mc_session_info_t *)MALLOCZ(osh, sizeof(*vsi));
	sn->ftm_state->cmn_vsi->vsi = (void *)vsi;
	if (!vsi) {
		err = BCME_NOMEM;
		goto done;
	}

	/* FTM_FRAME_TYPE_FTM_REQ */
	vsi->req_params = (ftm_vs_mc_req_params_t *)MALLOCZ(osh,
		sizeof(*vsi->req_params));
	if (!vsi->req_params) {
		err = BCME_NOMEM;
		goto done;
	}

	/* FTM_FRAME_TYPE_FTM */
	vsi->meas_info = (ftm_vs_mc_meas_info_t *)MALLOCZ(osh, sizeof(*vsi->meas_info));
	if (!vsi->meas_info) {
		err = BCME_NOMEM;
		goto done;
	}

	/* mf_stats for ranging 2.0 or mf_buf for ranging 1.0 */
	/* Initialize the mf stats buf. Allocate 512 bytes */
	vsi->mf_stats_buf_data_len = 0;
	vsi->mf_stats_buf_data_max = FTM_VS_MC_MF_BUF_MAX_LEN;
	/* Allocate memory for mf_stats_buf header */
	vsi->mf_stats_buf_hdr = (ftm_vs_mc_mf_buf_t *)MALLOCZ(osh, sizeof(ftm_vs_mc_mf_buf_t));
	vsi->mf_stats_buf_data = MALLOCZ(osh, vsi->mf_stats_buf_data_max);
	if (!vsi->mf_stats_buf_hdr || !vsi->mf_stats_buf_data) {
		err = BCME_NOMEM;
		goto done;
	}

	vsi->target_stats.snr = FTM_DEFAULT_TARGET_SNR;
	vsi->target_stats.bit_flips = FTM_DEFAULT_TARGET_BITFLIPS;

done:
	if (err != BCME_OK) {
		/* free what was allocated */
		(void)ftm_vs_mc_free_vsi(sn);
	}

	return err;
}

static int
ftm_vs_mc_free_vsi_cb(ftm_session_t *sn)
{
	int err = BCME_OK;

	(void)ftm_vs_mc_free_vsi(sn);

	return err;
}

/* Called by ftm_reset_session_state OR end of each burst */
static int
ftm_vs_mc_reset_vsi_cb(ftm_session_t *sn)
{
	ftm_vs_mc_session_info_t *vsi = NULL;

	vsi = FTM_MC_VSI(sn);

	if (!vsi) {
		return BCME_OK;
	}
	/* TODO: retain the vsi->flags values? It gets reset during init_vsi_tx... */

	vsi->cur_tx_ftype = FTM_FRAME_TYPE_FTM_NONE;
	vsi->cur_tx_vs_ie_len = 0;
	vsi->rirr_phy_set = FALSE;

	/* reset target stats */
	bzero(&vsi->target_stats, sizeof(ftm_vs_mc_target_stats_t));
	vsi->target_stats.snr = FTM_DEFAULT_TARGET_SNR;
	vsi->target_stats.bit_flips = FTM_DEFAULT_TARGET_BITFLIPS;

	if (vsi->req_params) {
		bzero(vsi->req_params, sizeof(*vsi->req_params));
	}
	if (vsi->meas_info) {
		bzero(vsi->meas_info, sizeof(*vsi->meas_info));
	}
	if (vsi->mf_stats_buf_hdr) {
		bzero(vsi->mf_stats_buf_hdr, sizeof(*vsi->mf_stats_buf_hdr));
	}
	if (vsi->mf_stats_buf_data) {
		bzero(vsi->mf_stats_buf_data, vsi->mf_stats_buf_data_max);
	}

	return BCME_OK;
}

static int
ftm_vs_mc_init_vsi_tx(ftm_session_t *sn, ftm_frame_type_t ftype)
{
	int err = BCME_OK;
	ftm_vs_mc_session_info_t *vsi = NULL;
	wl_proxd_params_tof_tune_t *tunep = NULL;

	tunep = ftm_get_tof_tunep(sn->ftm, NULL);
	vsi = FTM_MC_VSI(sn);
	ASSERT(vsi);

	vsi->flags = FTM_VS_SESSION_FLAGS_NONE;

	if (ftype == FTM_FRAME_TYPE_FTM_REQ) {
		bzero(vsi->req_params, sizeof(*vsi->req_params));
		vsi->req_params->flags = FTM_VS_MC_F_VALID;
		/* TODO totofrmcnt in burst move to ftm_state? */
		vsi->req_params->totfrmcnt = ftm_mc_burst_get_totfrmcnt(sn);
		vsi->req_params->ftm_retries = FTM_COMMON_CONFIG(sn)->max_retries;

		/* tell the responder to use the same tx core setting as initiator */
		if (FTM_SESSION_CORE_SEL(sn)) {
			vsi->core_sel = (tunep->core == TOF_AUTO_CORE_SELECTION) ?
				FTM_VS_CORE_SEL_MAX : tunep->core;
			vsi->flags |= FTM_VS_SESSION_FLAGS_CORE_ROTATE;
		}
		/* other req params are generated or taken from session */
	}

	return err;
}

static uint
ftm_vs_mc_get_ie_len(ftm_session_t *sn, ftm_frame_type_t type)
{
	uint len = 0;

	const ftm_vs_mc_session_info_t *vsi = FTM_MC_VSI(sn);
	ASSERT(vsi);

	switch (type) {
	case FTM_FRAME_TYPE_FTM_REQ:
		len += sizeof(ftm_vs_mc_req_params_t) + BCM_TLV_HDR_SIZE;
		break;
	case FTM_FRAME_TYPE_FTM:
	{
		uint8 tof_txcnt = (ftm_mc_burst_get_tof_txcnt(sn) % TOF_DEFAULT_FTMCNT_SEQ);
		if (tof_txcnt == 0) { /* 1st FTM frame */
			if (FTM_VS_MC_TX_MEAS_INFO(vsi)) {
				len += FTM_VS_MC_MEAS_INFO_IE_TLV_LEN + BCM_TLV_HDR_SIZE;
			}
		}
	}
		break;
	default:
		break;
	}

	/* if we have any tlvs, add vendor ie hdr len */
	if (len > 0) {
		len += OFFSETOF(dot11_ftm_vs_ie_t, tlvs);
	}
	return len;
}

/* MC specific VS tx prep callback.
 * Initializes VSI and returns VS IE length.
 */
static uint
ftm_vs_mc_tx_prep_cb(ftm_session_t *sn, ftm_frame_type_t type, wl_ftm_status_t status)
{
	int err = BCME_OK;
	uint vs_ie_len = 0;
	ftm_vs_mc_session_info_t *vsi = NULL;

	ASSERT(FTM_VALID_SESSION(sn));
	vsi = FTM_MC_VSI(sn);

	if (!vsi || status != WL_FTM_E_OK) {
		goto done;
	}

	if ((err = ftm_vs_mc_init_vsi_tx(sn, type)) != BCME_OK) {
		goto done;
	}

	vs_ie_len = ftm_vs_mc_get_ie_len(sn, type);

done:
	if (vsi) {
		vsi->cur_tx_ftype = type;
		vsi->cur_tx_vs_ie_len = vs_ie_len;
	}
	return vs_ie_len;
}

/*
 * Generic (non-type specific) interface and helper functions.
 */
/* Called by wlc_ftm_set_tpk
 * Allocates and sets the VSK data.
 */
static int
ftm_vs_set_vsk(wlc_ftm_info_t *ftm, uint8 tpk_len, const uint8 *tpk, ftm_scb_t *ftm_scb)
{
	int err = BCME_OK;
	bool alloc_vsk = FALSE;

	ASSERT(ftm_scb);
	if (!ftm_scb->vsi) {
		ftm_scb->vsi = MALLOCZ(FTM_OSH(ftm), sizeof(*ftm_scb->vsi));
		if (!ftm_scb->vsi) {
			err = BCME_NOMEM;
			goto done;
		}
		alloc_vsk = TRUE;
	} else {
		if (ftm_scb->vsi->vsk) {
			bzero(ftm_scb->vsi->vsk->tpk, FTM_TPK_MAX_LEN);
			bzero(ftm_scb->vsi->vsk, sizeof(ftm_vs_vsk_t));
		}
		alloc_vsk = FALSE;
	}

	if (alloc_vsk) {
		ftm_scb->vsi->vsk = MALLOCZ(FTM_OSH(ftm),
			sizeof(*ftm_scb->vsi->vsk) + FTM_TPK_MAX_LEN);
		if (!ftm_scb->vsi->vsk) {
			err = BCME_NOMEM;
			goto done;
		}
	}

	ftm_scb->vsi->vsk->tpk_max = FTM_TPK_MAX_LEN;
	ftm_scb->vsi->vsk->tpk = (uint8*)(ftm_scb->vsi->vsk + 1); /* Point to trailing tpk */

	/* memcpy_s checks length */
	if ((err = memcpy_s(ftm_scb->vsi->vsk->tpk, ftm_scb->vsi->vsk->tpk_max,
		tpk, tpk_len)) != BCME_OK) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	/* Update length if memcpy_s is ok */
	ftm_scb->vsi->vsk->tpk_len = tpk_len;

done:
	if (err != BCME_OK) {
		if (ftm_scb->vsi) {
			MFREE(FTM_OSH(ftm), ftm_scb->vsi->vsk,
				sizeof(*ftm_scb->vsi->vsk) + FTM_TPK_MAX_LEN);
			MFREE(FTM_OSH(ftm), ftm_scb->vsi, sizeof(*ftm_scb->vsi));
		}
	}
	return err;
}

/* Called if scb is being deinit.
 * Free vsk and clear its reference in session if session can be found.
 */
int
ftm_vs_deinit_scb(wlc_ftm_info_t *ftm, scb_t *scb)
{
	int err = BCME_OK;
	ftm_scb_t *ftm_scb = NULL;

	if (scb) {
		ftm_scb = FTM_SCB(ftm, scb);
		if (ftm_scb != NULL && ftm_scb->vsi != NULL) {
			/* clear VSK portion of the VS scb cubby */
			MFREE(FTM_OSH(ftm), ftm_scb->vsi->vsk,
				sizeof(*ftm_scb->vsi->vsk) + ftm_scb->vsi->vsk->tpk_max);
			MFREE(FTM_OSH(ftm), ftm_scb->vsi, sizeof(*ftm_scb->vsi));
		}
	}

	return err;
}

/* Handles VS related session config from digest.
 * Returns count of parameters processed.
 * Otherwise negative value (e.g. BCME_ERROR).
 */
int
ftm_vs_iov_session_config_from_dig(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
	const ftm_iov_tlv_config_digest_t *dig)
{
	int cnt = 0, err = BCME_OK;
	scb_t *scb = NULL;
	ftm_scb_t *ftm_scb = NULL;

	if (dig->tpk_ftm) {
		scb = wlc_scbfind_dualband(ftm->wlc, bsscfg, &dig->tpk_ftm->peer);
		if (!scb) {
			err = BCME_NOTFOUND;
			goto done;
		}

		/* lazy allocation */
		ftm_scb = ftm_scb_alloc(ftm, scb, NULL);
		if (!ftm_scb) {
			err = BCME_NOMEM;
			goto done;
		}

		err = ftm_vs_set_vsk(ftm, FTM_TPK_MAX_LEN, dig->tpk_ftm->tpk, ftm_scb);
		if (err != BCME_OK) {
			goto done;
		}
		cnt++;
	}
done:
	return (err != BCME_OK)? err : cnt;
}

/* MC VS related callbacks */
static const ftm_session_vsi_methods_t ftm_mc_vsi_methods = {
	ftm_vs_mc_alloc_vsi_cb,
	ftm_vs_mc_free_vsi_cb,
	ftm_vs_mc_reset_vsi_cb,
	ftm_vs_mc_tx_prep_cb,
	ftm_vs_mc_tx_fill_cb,
	ftm_vs_mc_rx_cb
};

const ftm_session_vsi_methods_t *
BCMRAMFN(ftm_vs_get_methods)(ftm_session_t *sn)
{
	const ftm_session_vsi_methods_t *ret = NULL;

	switch (sn->ftm_type) {
	case WL_FTM_TYPE_MC:
		ret = &ftm_mc_vsi_methods;
		break;
	case WL_FTM_TYPE_NTB:	/* fall thru */
	case WL_FTM_TYPE_TB:
	default:
		break;
	}

	return ret;
}
