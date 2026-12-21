/*
 *  Extremely High Throughput (802.11be) (EHT) phy module public interface (to MAC driver).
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
 * $Id: phy_ehtcap_api.h 832087 2023-11-01 19:27:57Z $
 */

#ifndef _phy_ehtcap_api_h_
#define _phy_ehtcap_api_h_

#include <typedefs.h>
#include <phy_api.h>
#include <802.11be.h>

/* External declarations */
int phy_ehtcap_fill_phycap_info(phy_info_t *pi, eht_phy_cap_t *phycap);
void phy_ehtcap_get_rateset(phy_info_t *pi, wlc_eht_rateset_t *eht_rateset);

uint8 phy_ehtcap_get_ppet(phy_info_t *pi);
bool phy_ehtcap_get_bw320cap(phy_info_t *pi);
bool phy_ehtcap_get_ru242BWLT20(phy_info_t *pi);
bool phy_ehtcap_get_ndp4xltf3p2gi(phy_info_t *pi);
bool phy_ehtcap_get_partialbw_ulmumimo(phy_info_t *pi);
bool phy_ehtcap_get_subfr(phy_info_t *pi);
bool phy_ehtcap_get_subfe(phy_info_t *pi);
uint8 phy_ehtcap_get_bfess_80(phy_info_t *pi);
uint8 phy_ehtcap_get_bfess_160(phy_info_t *pi);
uint8 phy_ehtcap_get_bfess_320(phy_info_t *pi);
uint8 phy_ehtcap_get_snd_dim_80(phy_info_t *pi);
uint8 phy_ehtcap_get_snd_dim_160(phy_info_t *pi);
uint8 phy_ehtcap_get_snd_dim_320(phy_info_t *pi);
bool phy_ehtcap_get_ng16_sufb(phy_info_t *pi);
bool phy_ehtcap_get_ng16_mufb(phy_info_t *pi);
bool phy_ehtcap_get_codebook_sufb_4_2(phy_info_t *pi);
bool phy_ehtcap_get_codebook_mufb_7_5(phy_info_t *pi);
bool phy_ehtcap_get_trig_subf_fb(phy_info_t *pi);
bool phy_ehtcap_get_trig_mubf_partialbw_fb(phy_info_t *pi);
bool phy_ehtcap_get_trig_cqi_fb(phy_info_t *pi);
bool phy_ehtcap_get_partialbw_dlmumimo(phy_info_t *pi);
bool phy_ehtcap_get_psr_sr(phy_info_t *pi);
bool phy_ehtcap_get_pwrboost_support(phy_info_t *pi);
bool phy_ehtcap_get_muppdu_4xltf0p8gi(phy_info_t *pi);
uint8 phy_ehtcap_get_maxnc(phy_info_t *pi);
bool phy_ehtcap_get_nontrig_cqi_fb(phy_info_t *pi);
bool phy_ehtcap_get_tx_1k4kqam_smallru(phy_info_t *pi);
bool phy_ehtcap_get_rx_1k4kqam_smallru(phy_info_t *pi);
uint8 phy_ehtcap_get_pktpadding(phy_info_t *pi);
uint8 phy_ehtcap_get_num_ehtltf(phy_info_t *pi);
uint8 phy_ehtcap_get_mcs15mru(phy_info_t *pi);
bool phy_ehtcap_get_ehtdup_mcs14(phy_info_t *pi);
bool phy_ehtcap_get_20msta_rxndp_widerbw(phy_info_t *pi);
bool phy_ehtcap_get_nonofdma_ulmumimo_80(phy_info_t *pi);
bool phy_ehtcap_get_nonofdma_ulmumimo_160(phy_info_t *pi);
bool phy_ehtcap_get_nonofdma_ulmumimo_320(phy_info_t *pi);
bool phy_ehtcap_get_mubfr_80(phy_info_t *pi);
bool phy_ehtcap_get_mubfr_160(phy_info_t *pi);
bool phy_ehtcap_get_mubfr_320(phy_info_t *pi);
#endif /* _phy_ehtcap_api_h_ */
