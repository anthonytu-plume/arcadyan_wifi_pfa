/**
 * +--------------------------------------------------------------------------+
 *
 * wlc_sbf.h
 *
 * Dongle Interface of Channel State Information (CSI) Producer subsystem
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
 * $Id: wlc_sbf.h 879349 2026-09-21 08:19:32Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#ifndef _wlc_sbf_h_
#define _wlc_sbf_h_

#include <bcm_sbftbl.h>

#define SBFTBL_ENABLED(wlc)     ((wlc)->sbf_info != NULL)
#define SBF_VALID(wlc)          wlc_sbf_valid(wlc)

#define SBFTBL_VER1_ENTRY_MAX   MAXSCB
#define	SBFTBL_VER1_HME_BYTES	\
	(SBFTBL_HEADER_LEN + (SBFTBL_VER1_ENTRY_MAX * SBFTBL_STAEABFW_ENTRY_LEN))

#define SBFTBL_VER2_ENTRY_MAX_DFLT   1024
/**
 *  ideally, this needs to be retrived from sqs, but the constants calculated
 *  below are used by HME. As HME allocates at least a page and we are well
 *  below that threshold, it is OK to use a constant of max (1024)
 */
#define SBFTBL_VER2_ENTRY_MAX        SBFTBL_VER2_ENTRY_MAX_DFLT
#define	SBFTBL_VER2_HME_BYTES	\
	(SBFTBL_HEADER_LEN + (SBFTBL_VER2_ENTRY_MAX * SBFTBL_FLOWBFW_ENTRY_LEN))

/* SBFTBL_HME_BYTES is used hme_bhm_alloc to allocate HME for SBF */
#define SBFTBL_HME_BYTES        MAX(SBFTBL_VER1_HME_BYTES, SBFTBL_VER2_HME_BYTES)
#define SBFTBL_ENTRY_MAX        MAX(SBFTBL_VER1_ENTRY_MAX, SBFTBL_VER2_ENTRY_MAX)

/** Attach the SBFTBL WLC module */
extern wlc_sbf_info_t* BCMATTACHFN(wlc_sbf_attach)(wlc_info_t *wlc);

/** Detach the SBFTBL WLC module */
extern void BCMATTACHFN(wlc_sbf_detach)(wlc_sbf_info_t *ci);

/** Initialize the sbftbl xfer subsystem and attach a m2m callback */
extern int wlc_sbf_init(wlc_info_t *wlc);

/* ------- Hooks for external modules ------- */
/* -- get informed of flowring additon/deletion  ------ */
extern int wlc_sbf_init_flowring(wlc_info_t *wlc, uint16 ringid,
	uint8 tid, struct scb *scb);

extern int wlc_sbf_deinit_flowring(wlc_info_t *wlc, uint16 ringid,
	uint8 tid, struct scb *scb);

/** Check if SBFTBL is enabled, including NVRAM config */
extern bool wlc_sbf_valid(wlc_info_t *wlc);

#endif /* _wlc_sbf_h */
