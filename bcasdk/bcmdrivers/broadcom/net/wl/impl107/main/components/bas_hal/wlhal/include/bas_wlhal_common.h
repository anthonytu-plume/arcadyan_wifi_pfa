/*
 * bas_wlhal_ioctl module internal interface.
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
 */

#ifndef _bas_wlhal_common_h_
#define _bas_wlhal_common_h_

#include <typedefs.h>
#include <wlioctl_defs.h>
#include <wlioctl.h>
#include <osl.h>

typedef struct {
	uint value;
	const char *string;
} bas_wlhal_dbg_msg_t;

typedef union bas_wlhal_rateset_args_u {
	wl_rateset_args_v1_t rsv1;
	wl_rateset_args_v2_t rsv2;
	wl_rateset_args_v3_t rsv3; /* EHT extensions */
} bas_wlhal_rateset_args_u_t;

extern const bas_wlhal_dbg_msg_t bas_wlhal_wnm_msgs[];
extern const bas_wlhal_dbg_msg_t bas_wlhal_rrm_msgs[];

void bas_wlhal_get_mlo_tid_map_dir(void *hal_response, int offset_response, uint8 tid_map_dir_bmp, uint8 *tid_map);
char* bas_wlhal_ether_etoa(const struct ether_addr *n);
void bas_wlhal_get_mcsset(void *hal_response, int offset_response, uint16 *mcsset, enum wl_tech_e tech);
void bas_wlhal_get_htmcsset(void *hal_response, int offset_response, char *mcsset);
void bas_wlhal_get_vhtmcsset(void *hal_response, int offset_response, uint16 *mcsset);
void bas_wlhal_get_hemcsnss(void *hal_response, int offset_response, uint16 *mcsset);
void bas_wlhal_get_rateset(void *hal_response, int offset_reponse, uint8 *rates, uint count);
void bas_wlhal_get_eht_rateset(void *hal_response, int offset_response, uint16(*p)[WL_RXTX_SZ][WL_EHT_BW_SZ][EHT_MCS_MAP_NSS_MAX]);
void bas_wlhal_get_nrate(void *hal_response, int nrate_response, uint32 rspec, int ioctl_version);
void bas_wlhal_get_rrm(void *hal_response, int offset_response, uint8 *rrm_cap);
void bas_wlhal_get_wnm(void *hal_response, int offset_response, uint32 wnmmask);
uint32 bas_wlhal_sta_info_get_median_rate(uint32 *rate_arr, int arrsz);
void bas_wlhal_get_bands(void *hal_response, int offset_response, uint8 *bands);

#endif  /* _bas_wlhal_common_h_ */
