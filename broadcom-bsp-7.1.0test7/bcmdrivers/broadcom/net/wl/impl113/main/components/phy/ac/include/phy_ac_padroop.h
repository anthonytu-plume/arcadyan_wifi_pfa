/*
 * ACPHY PA droop compensation module implementation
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
 * $Id$
 */

#ifndef _phy_ac_padroop_h_
#define _phy_ac_padroop_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_padroop.h>
#include <phy_type_padroop.h>

#define PADROOP_MAX_NUM_TXIDX 5
#define PADROOP_NUM_STAGES 2
#define PADROOP_MAX_NUM_SUBBAND_SROM 9
#define PADROOP_MAX_NUM_SUBBAND_SROM_PERCORE 36

/* Default low and high temperature thresholds for temperature dependent droop coefficients */
#define PADROOP_LOW_TEMPERATURE_THRESHOLD -30
#define PADROOP_HIGH_TEMPERATURE_THRESHOLD 75

/* Values of temperature index for temperature dependent droop coefficients */
enum {
	PADROOP_ROOM_TEMPERATURE = 0,
	PADROOP_HIGH_TEMPERATURE = 1,
	PADROOP_LOW_TEMPERATURE  = 2,
	PADROOP_ALL_TEMPERATURE  = 3
};

/* Values of core index for per-core droop-coefficient-slot */
enum {
	PADROOP_CORE0 = 0,
	PADROOP_CORE1 = 1,
	PADROOP_CORE2 = 2,
	PADROOP_CORE3 = 3,
	PADROOP_RSVD1 = 4,
	PADROOP_RSVD2 = 5,
	PADROOP_RSVD3 = 6,
	PADROOP_ALL_CORES = 7
};

/* forward declaration */
typedef struct phy_ac_padroop_info phy_ac_padroop_info_t;
typedef struct phy_ac_padroop_band phy_ac_padroop_band_t;

phy_ac_padroop_info_t *phy_ac_padroop_register_impl(phy_info_t *pi,
   phy_ac_info_t *aci, phy_padroop_info_t *padroopi);

void phy_ac_padroop_unregister_impl(phy_ac_padroop_info_t *padroopaci);
void phy_ac_padroop_setup(phy_info_t *pi);
void phy_ac_padroop_config_majrev133(phy_info_t *pi);
void phy_ac_padroop_config_majrev134(phy_info_t *pi);
void phy_ac_padroop_config_majrev135(phy_info_t *pi);
void phy_ac_padroop_config_majrev137(phy_info_t *pi);
void phy_ac_padroop_config_majrev139(phy_info_t *pi);
void phy_ac_padroop_config_6719_compactRF(phy_info_t *pi);
void phy_ac_padroop_config_6719_classicRF(phy_info_t *pi);
void phy_ac_padroop_config_6775(phy_info_t *pi);
void phy_ac_padroop_config_6776(phy_info_t *pi);
bool phy_ac_padroop_is_band_match(uint8 band, uint8 subband_idx);
bool phy_ac_padroop_is_subband_match(chanspec_t chanspec, uint8 subband_idx);
void phy_ac_padroop_subband_config(phy_info_t *pi);
void phy_ac_padroop_config_disable(phy_info_t *pi, phy_ac_padroop_band_t *padroop);
bool phy_ac_padroop_iovar_get_en(phy_info_t *pi);
bool phy_ac_padroop_iovar_get_dis_ovrd(phy_info_t *pi);
void phy_ac_padroop_iovar_set_dis_ovrd(phy_info_t *pi, bool is_disable);

void phy_ac_padroop_update_coeff_by_temp(phy_info_t *pi);
extern bool phy_ac_padroop_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
uint8 phy_ac_padroop_get_curr_temp_idx(phy_info_t *pi, phy_ac_padroop_band_t *padroop);
bool phy_ac_padroop_is_wsd_hp_fifem7(phy_info_t *pi);
bool phy_ac_padroop_is_wsd_hp_fifem8_A1A(phy_info_t *pi);

#endif /* _phy_ac_padroop_h_ */
