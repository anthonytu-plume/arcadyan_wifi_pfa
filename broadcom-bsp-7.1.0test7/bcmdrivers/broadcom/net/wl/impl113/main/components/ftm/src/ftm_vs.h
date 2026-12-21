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
 * <<Broadcom-WL-IPTag/Proprietary::>>
 *
 * $Id: ftm_vs.h 866784 2026-01-23 18:36:24Z $
 */

#ifndef _ftm_vs_h
#define _ftm_vs_h
#include "ftm.h"

/* FTM vendor OUI and type - Can be customized here */
/*
 * Customer-specific OUIs could be required in some cases.
 * If not, default to a Broadcom proprietary OUI.
 */
#ifndef FTM_VS_OUI
#define FTM_VS_OUI                      BRCM_PROP_OUI
#endif /* FTM_VS_OUI */
#ifndef FTM_VS_IE_TYPE
#define FTM_VS_IE_TYPE                  BRCM_FTM_IE_TYPE
#endif /* FTM_VS_IE_TYPE */
#define FTM_VS_PARAMS_VERSION           BCM_FTM_VS_PARAMS_VERSION

#define FTM_VS_IE_ID				0xDD
#define FTM_VENDOR_IE_HDR_LEN			7u

/* Vendor scpecific non-type specific core select related */
/* Core rotation info in ftm_state */
typedef struct ftm_vs_core_info {
	uint8	local_num_cores;	/* max. num of cores supported by local device */
	uint8	local_core;		/* last used local core */
	uint8	remote_num_cores;	/* max. num of cores supported by remote device */
	uint8	remote_core;		/* last used core by remote device */
} ftm_vs_core_info_t;

int ftm_vs_update_local_core_info(ftm_session_t *sn);
ftm_vs_core_info_t * ftm_vs_get_core_info(ftm_session_t *sn);

/* Opaque type for type-specific VSI */
typedef struct ftm_vs_pvt_vsi ftm_vs_pvt_vsi_t;

/* Generic/non-type specific VSI context under the session's ftm_state */
struct ftm_vs_session_info {
	ftm_vs_core_info_t	*core_info;     /* core-rotation support */
	ftm_vs_pvt_vsi_t	*vsi;		/* type specific VS context */
};

/* Opaque VSI type for MC burst context */
typedef struct ftm_vs_mc_session_info ftm_vs_mc_session_info_t;
/* Opaque VSI type for MC specific security scb cubby info */
typedef struct ftm_vs_mc_scb_cubby_t ftm_vs_mc_scb_cubby_t;

enum ftm_vs_common_vsi_flags {
	FTM_VS_F_NONE		= 0x0000,
	FTM_VS_F_VALID		= 0x0001
};

#define FTM_VS_PARAMS_VALID(_params) \
	((_params) != NULL && (((_params)->flags & FTM_VS_F_VALID) != 0))

/* transmit a FTM Initiator-Report to peer-target */
int ftm_vs_tx_initiator_rpt(wlc_ftm_info_t *ftm, ftm_session_t *sn);

/* check for FTM Vendor-Specific Action Frame (e.g. Initiator Report) */
bool ftm_vs_is_ftm_action(wlc_ftm_info_t *ftm, const dot11_management_header_t *hdr,
        uint8 *body, uint body_len);

/* handle receiving a FTM Vendor Specific Action Frame */
int ftm_vs_rx_frame(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
        const dot11_management_header_t *hdr, const uint8 *body, uint body_len,
        const wlc_d11rxhdr_t *wrxh, ratespec_t rspec);

/* VS methods type-specific callback prototypes */
/* Allocates type-specific VS internal state/context (VSI). */
typedef int (*ftm_vs_alloc_vsi_t)(ftm_session_t *sn);
/* Frees type-specific VS internal state/context (VSI). */
typedef int (*ftm_vs_free_vsi_t)(ftm_session_t *sn);
/* Resets type-specific VS internal state/context (VSI). */
typedef int (*ftm_vs_reset_vsi_t)(ftm_session_t *sn);
/* Initializes VSI and returns VS ie length */
typedef uint (*ftm_vs_tx_prep_t)(ftm_session_t *sn, ftm_frame_type_t type, wl_ftm_status_t status);
/* Fills the FTMR/FTM frames with VS IEs */
typedef int (*ftm_vs_tx_fill_t)(ftm_session_t *sn, ftm_frame_type_t type, uint8 *body);
/* VS Rx Processing */
typedef int (*ftm_vs_rx_t)(ftm_session_t *sn, ftm_frame_type_t type, const wlc_d11rxhdr_t *wrxh,
	const uint8 *body, uint body_len);

/* VS related callbacks */
struct ftm_session_vsi_methods {
	ftm_vs_alloc_vsi_t	alloc;
	ftm_vs_free_vsi_t	free;
	ftm_vs_reset_vsi_t	reset;
	ftm_vs_tx_prep_t	tx_prep;
	ftm_vs_tx_fill_t	tx_fill;
	ftm_vs_rx_t		rx;
};

const ftm_session_vsi_methods_t *ftm_vs_get_methods(ftm_session_t *sn);

/* Deinit VS related (including VSK) in ftm scb cubby */
int ftm_vs_deinit_scb(wlc_ftm_info_t *ftm, scb_t *scb);
int ftm_vs_iov_session_config_from_dig(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
	const ftm_iov_tlv_config_digest_t *dig);
#endif /* _ftm_vs_h */
