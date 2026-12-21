/*
 * ACPHY UHR module interface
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

#ifndef _phy_ac_uhrcap_h_
#define _phy_ac_uhrcap_h_

#include <phy_api.h>
#include <phy_ac.h>

/* for the first 32bit UHR PHY CAP */
#define PHY_CAP_UHR_MAXNSS_RX_SND_LEBW80_OFFSET			0
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_LEBW80_OFFSET		1
#define PHY_CAP_UHR_MAXNSS_RX_SND_BW160_OFFSET			2
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_BW160_OFFSET			3
#define PHY_CAP_UHR_MAXNSS_RX_SND_BW320_OFFSET			4
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_BW320_OFFSET			5

#define PHY_CAP_UHR_MAXNSS_RX_SND_LEBW80_MASK		0x00000001u
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_LEBW80_MASK		0x00000002u
#define PHY_CAP_UHR_MAXNSS_RX_SND_BW160_MASK		0x00000004u
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_BW160_MASK		0x00000008u
#define PHY_CAP_UHR_MAXNSS_RX_SND_BW320_MASK		0x00000010u
#define PHY_CAP_UHR_MAXNSS_RX_DLMU_BW320_MASK		0x00000020u

/* forward declaration */

typedef struct phy_ac_uhrcap_info phy_ac_uhrcap_info_t;

#ifdef WL11BN

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_uhrcap_info_t *phy_ac_uhrcap_register_impl(phy_info_t *pi,
	phy_ac_info_t *ac_info, phy_uhrcap_info_t *ri);
void phy_ac_uhrcap_unregister_impl(phy_ac_uhrcap_info_t *info);

/* External Declarations */
bool phy_ac_uhrcap_hw_cap(phy_info_t *pi);

#endif /* WL11BN */

#endif /* _phy_ac_uhrcap_h_ */
