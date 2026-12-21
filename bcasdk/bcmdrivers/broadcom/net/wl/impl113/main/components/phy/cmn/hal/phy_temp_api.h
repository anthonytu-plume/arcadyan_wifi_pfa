/*
 * Debug module public interface (to MAC driver).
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
 * $Id: phy_temp_api.h 877294 2026-08-12 05:30:25Z $
 */

#ifndef _phy_temp_api_h_
#define _phy_temp_api_h_

#include <typedefs.h>
#include <bcmutils.h>
#include <phy_api.h>

#define PHY_TEMP_MIN	(-50)
#define PHY_TEMP_MAX	(150)

#define PHY_VALID_TEMP(t)	((t) > PHY_TEMP_MIN && (t) <= PHY_TEMP_MAX)

int16 phy_temp_sense_get(phy_info_t *pi);
int16 phy_temp_sense_read(phy_info_t *pi);
bool phy_temp_is_heatedup(phy_info_t *pi);

/* External temperature source (e.g. AVS) registration: the source registers
 * a reader callback once; PHY calls it on demand to pull a live reading
 * alongside its own tempsense value in the throttle decision.
 */
typedef int16 (*phy_temp_ext_temp_fn_t)(void *ctx);

void phy_temp_register_ext_temp_src(phy_info_t *pi, phy_temp_ext_temp_fn_t fn, void *ctx);
bool phy_temp_get_ext_temp(phy_info_t *pi, int16 *temp);

#if defined(BCMDBG) || defined(WLTEST) || defined(TEMPSENSE_OVERRIDE)
int16 phy_temp_get_override(phy_info_t *pi);
#endif /* BCMDBG || WLTEST */

#endif /* _phy_temp_api_h_ */
