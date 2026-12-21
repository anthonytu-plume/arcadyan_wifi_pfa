/*
 * ACPHY TOF module interface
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
 * $Id: phy_ac_tof.h 866796 2026-01-23 21:15:34Z $
 */
#ifndef _phy_ac_tof_h_
#define _phy_ac_tof_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_tof.h>

#ifndef INT32_MAX
#define INT32_MAX	0x7fffffff
#endif /* INT32_MAX */

#ifndef INT32_MIN
#define INT32_MIN	((int32)0x80000000)
#endif /* INT32_MIN */

#ifndef INT8_MIN
#define INT8_MIN	((int8)0x80)
#endif /* INT8_MIN */

#ifndef UINT32_MAX
#define UINT32_MAX	0xffffffff
#endif /* UINT32_MAX */

#ifndef UINT32_MIN
#define UINT32_MIN	0x0
#endif /* UINT32_MIN */

#define K_TOF_RFSEQ_TSSI_EVENT   0x35
#define K_TOF_RFSEQ_TSSI_SLEEP_EVENT   0x36
#define K_TOF_RFSEQ_NOP_EVENT   0x0
#define K_TOF_UNPACK_SGN_MASK (1<<31)

#define CFO_2_HZ			2298
#define TWO_PI_DEGREES			360
#define ONE_MEGA_HZ			1000000

/* forward declaration */
typedef struct phy_ac_tof_info phy_ac_tof_info_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_tof_info_t *phy_ac_tof_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_tof_info_t *ri);
void phy_ac_tof_unregister_impl(phy_ac_tof_info_t *info);

/* Inter-module data api */
/* used by txiqlocal and rxiqcal */
bool phy_ac_tof_is_active(phy_ac_tof_info_t *tofi);
/* used by chanmgr */
bool phy_ac_tof_forced_smth(phy_ac_tof_info_t *tofi);

#ifdef WL_PROXD_PHYTS
bool phy_ac_tof_phyts_is_loopback_setup(phy_info_t *pi);
#endif /* WL_PROXD_PHYTS */
#endif /* _phy_ac_tof_h_ */
