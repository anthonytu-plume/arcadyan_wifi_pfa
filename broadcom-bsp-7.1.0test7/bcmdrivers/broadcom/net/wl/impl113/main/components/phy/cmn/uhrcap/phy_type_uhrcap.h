/*
 * UHR phy module internal interface (to PHY specific implementation).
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
 * $Id: phy_ac.c 858281 2025-07-10 14:13:10Z $
 */

#ifndef _phy_type_uhrcap_h_
#define _phy_type_uhrcap_h_

#include <typedefs.h>
#include <phy_uhrcap.h>
#include <phy_uhrcap_api.h>

/*
 * PHY type implementation interface.
 *
 * Each PHY type implements the following functionality and registers the functions
 * via a vtbl/ftbl defined below, along with a context 'ctx' pointer.
 */

typedef void phy_type_uhrcap_ctx_t;

typedef void (*phy_type_uhrcap_get_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx, uhr_phy_cap_t *phycap);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_snd_lebw80_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_dlmu_lebw80_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_snd_bw160_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_dlmu_bw160_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_snd_bw320_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);
typedef bool (*phy_type_uhrcap_get_maxnss_rx_dlmu_bw320_cap_fn_t)(phy_type_uhrcap_ctx_t *ctx);

typedef struct {
	phy_type_uhrcap_ctx_t			*ctx;
	phy_type_uhrcap_get_cap_fn_t		uhrcap_get_cap;
	phy_type_uhrcap_get_maxnss_rx_snd_lebw80_cap_fn_t
		uhrcap_get_maxnss_rx_snd_lebw80_cap;
	phy_type_uhrcap_get_maxnss_rx_dlmu_lebw80_cap_fn_t
		uhrcap_get_maxnss_rx_dlmu_lebw80_cap;
	phy_type_uhrcap_get_maxnss_rx_snd_bw160_cap_fn_t
		uhrcap_get_maxnss_rx_snd_bw160_cap;
	phy_type_uhrcap_get_maxnss_rx_dlmu_bw160_cap_fn_t
		uhrcap_get_maxnss_rx_dlmu_bw160_cap;
	phy_type_uhrcap_get_maxnss_rx_snd_bw320_cap_fn_t
		uhrcap_get_maxnss_rx_snd_bw320_cap;
	phy_type_uhrcap_get_maxnss_rx_dlmu_bw320_cap_fn_t
		uhrcap_get_maxnss_rx_dlmu_bw320_cap;
} phy_type_uhrcap_fns_t;

/*
 * Register/unregister PHY type implementation.
 * Register returns BCME_XXXX.
 */
int phy_uhrcap_register_impl(phy_uhrcap_info_t *ri, phy_type_uhrcap_fns_t *fns);
void phy_uhrcap_unregister_impl(phy_uhrcap_info_t *ri);

#endif /* _phy_type_uhrcap_h_ */
