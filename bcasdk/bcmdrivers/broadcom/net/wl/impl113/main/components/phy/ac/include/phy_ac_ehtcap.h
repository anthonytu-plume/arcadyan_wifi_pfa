/*
 * ACPHY EHT module interface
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
 * $Id: phy_ac_ehtcap.h 832087 2023-11-01 19:27:57Z $
 */

#ifndef _phy_ac_ehtcap_h_
#define _phy_ac_ehtcap_h_

#include <phy_api.h>
#include <phy_ac.h>

/* EHT Generic capabilies */
#define PHY_CAP_EHT_BW			0x00000003u	/* Supported BW */

/* EHT Single user capabilies */
#define PHY_CAP_EHT_SU_256Q_LDPC	0x00000020u	/* SU 256QAM LDPC */
#define PHY_CAP_EHT_SU_1024Q_LDPC	0x00000040u	/* SU 1024QAM LDPC */
#define PHY_CAP_EHT_SU_4096Q_LDPC	0x00000080u	/* SU 4096QAM LDPC */

/* for the first 32bit EHT PHY CAP */
#define PHY_CAP_EHT_BW320CAP_OFFSET			1 /* BW320 CAP */
#define PHY_CAP_EHT_RU242BWLT20_OFFSET			2 /* RU242 support for BW>20 CAP */
#define PHY_CAP_EHT_NDP4XLTF3P2_OFFSET			3 /* NDP 4xLTF 3.2us GI CAP */
#define PHY_CAP_EHT_PARTIALBW_ULMUMIMO_OFFSET		4 /* partial bw ulmumimo CAP */
#define PHY_CAP_EHT_SU_BFR_OFFSET			5 /* su bfr CAP */
#define PHY_CAP_EHT_SU_BFE_OFFSET			6 /* su bfe CAP */
#define PHY_CAP_EHT_BFESS_80_OFFSET			7 /* bfe ss for BW<=80 CAP */
#define PHY_CAP_EHT_BFESS_160_OFFSET			10 /* bfe ss for BW160 CAP */
#define PHY_CAP_EHT_BFESS_320_OFFSET			13 /* bfe ss for BW320 CAP */
#define PHY_CAP_EHT_SND_DIM_80_OFFSET			16 /* bfe snd dimension for BW<=80 CAP */
#define PHY_CAP_EHT_SND_DIM_160_OFFSET			19 /* bfe snd dimension for BW160 CAP */
#define PHY_CAP_EHT_SND_DIM_320_OFFSET			22 /* bfe snd dimension for BW320 CAP */
#define PHY_CAP_EHT_NG16_SUFB_OFFSET			25 /* ng=16 SU feedback CAP */
#define PHY_CAP_EHT_NG16_MUFB_OFFSET			26 /* ng=16 MU feedback CAP */
#define PHY_CAP_EHT_CB_SUFB_4_2_OFFSET			27 /* codebook size SU 4.2 CAP */
#define PHY_CAP_EHT_CB_MUFB_7_5_OFFSET			28 /* codebook size MU 7.5 CAP */
#define PHY_CAP_EHT_TRIG_SUBF_FB_OFFSET			29 /* trigger SUBF feedback CAP */
#define PHY_CAP_EHT_TRIG_MUBF_PARTIALBW_FB_OFFSET	30 /* trigger MUBF partial bw fb CAP */
#define PHY_CAP_EHT_TRIG_CQI_FB_OFFSET			31 /* trigger CQI feedback CAP */

#define PHY_CAP_EHT_BW320CAP_MASK		0x00000002u /* BW320 CAP */
#define PHY_CAP_EHT_RU242BWLT20_MASK		0x00000004u /* RU242 support for BW>20 CAP */
#define PHY_CAP_EHT_NDP4XLTF3P2_MASK		0x00000008u /* NDP 4xLTF 3.2us GI CAP */
#define PHY_CAP_EHT_PARTIALBW_ULMUMIMO_MASK	0x00000010u /* partial bw ulmumimo CAP */
#define PHY_CAP_EHT_SU_BFR_MASK			0x00000020u /* su bfr CAP */
#define PHY_CAP_EHT_SU_BFE_MASK			0x00000040u /* su bfe CAP */
#define PHY_CAP_EHT_BFESS_80_MASK		0x00000380u /* bfe ss for BW<=80 CAP */
#define PHY_CAP_EHT_BFESS_160_MASK		0x00001C00u /* bfe ss for BW160 CAP */
#define PHY_CAP_EHT_BFESS_320_MASK		0x0000E000u /* bfe ss for BW320 CAP */
#define PHY_CAP_EHT_SND_DIM_80_MASK		0x00070000u /* bfe snd dimension for BW<=80 CAP */
#define PHY_CAP_EHT_SND_DIM_160_MASK		0x00380000u /* bfe snd dimension for BW160 CAP */
#define PHY_CAP_EHT_SND_DIM_320_MASK		0x01C00000u /* bfe snd dimension for BW320 CAP */
#define PHY_CAP_EHT_NG16_SUFB_MASK		0x02000000u /* ng=16 SU feedback CAP */
#define PHY_CAP_EHT_NG16_MUFB_MASK		0x04000000u /* ng=16 MU feedback CAP */
#define PHY_CAP_EHT_CB_SUFB_4_2_MASK		0x08000000u /* codebook size SU 4.2 CAP */
#define PHY_CAP_EHT_CB_MUFB_7_5_MASK		0x10000000u /* codebook size MU 7.5 CAP */
#define PHY_CAP_EHT_TRIG_SUBF_FB_MASK		0x20000000u /* trigger SUBF feedback CAP */
#define PHY_CAP_EHT_TRIG_MUBF_PARTIALBW_FB_MASK	0x40000000u /* trigger MUBF partial bw fb CAP */
#define PHY_CAP_EHT_TRIG_CQI_FB_MASK		0x80000000u /* trigger CQI feedback CAP */

/* for the second 32bit EHT PHY CAP */
#define PHY_CAP_EHT1_PARTIALBW_DLMUMIMO_OFFSET	0 /* partial bw DLMUMIMO CAP */
#define PHY_CAP_EHT1_PSR_SR_OFFSET		1 /* PSR SR support CAP */
#define PHY_CAP_EHT1_PWRBOOST_OFFSET		2 /* power boost support CAP */
#define PHY_CAP_EHT1_MUPPDU_4XLTF0P8_OFFSET	3 /* MUPPDU 4xLTF 0.8us GI CAP */
#define PHY_CAP_EHT1_MAXNC_OFFSET		4 /* max nc CAP */
#define PHY_CAP_EHT1_NONTRIG_CQI_FB_OFFSET	8 /* non triggered CQI FB CAP */
#define PHY_CAP_EHT1_TX1K4KQAM_SMALLRU_OFFSET	9 /* Tx 1k4kqam for small ru CAP */
#define PHY_CAP_EHT1_RX1K4KQAM_SMALLRU_OFFSET	10 /* Rx 1k4kqam for small ru CAP */
//available					11
#define PHY_CAP_EHT1_PKTPADDING_OFFSET		12 /* packet padding CAP */
#define PHY_CAP_EHT1_NUM_EHTLTF_OFFSET		14 /* number of eht ltf CAP */
#define PHY_CAP_EHT1_MCS15_MRU_OFFSET		19 /* mcs15 mru CAP */
#define PHY_CAP_EHT1_EHTDUP_MCS14_OFFSET	23 /* EHTDUP mcs14 CAP */
#define PHY_CAP_EHT1_20MSTA_RXNDP_WBW_OFFSET	24 /* 20M STA rxndp wider bw CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_80_OFFSET	25 /* non-ofdma ULMUMIMO BW<=80 CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_160_OFFSET	26 /* non-ofdma ULMUMIMO BW160 CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_320_OFFSET	27 /* non-ofdma ULMUMIMO BW320 CAP */
#define PHY_CAP_EHT1_MU_BFR_80_OFFSET		28 /* MU BFR BW<=80 CAP */
#define PHY_CAP_EHT1_MU_BFR_160_OFFSET		29 /* MU BFR BW160 CAP */
#define PHY_CAP_EHT1_MU_BFR_320_OFFSET		30 /* MU BFR BW320 CAP */
#define PHY_CAP_EHT1_SU_MU_BFE_OFFSET		31 /* akin to PHY_CAP_HE_SU_MU_BFE_OFFSET */

#define PHY_CAP_EHT1_PARTIALBW_DLMUMIMO_MASK	0x00000001u /* partial bw DLMUMIMO CAP */
#define PHY_CAP_EHT1_PSR_SR_MASK		0x00000002u /* PSR SR support CAP */
#define PHY_CAP_EHT1_PWRBOOST_MASK		0x00000004u /* power boost support CAP */
#define PHY_CAP_EHT1_MUPPDU_4XLTF0P8_MASK	0x00000008u /* MUPPDU 4xLTF 0.8us GI CAP */
#define PHY_CAP_EHT1_MAXNC_MASK			0x000000F0u /* max nc CAP */
#define PHY_CAP_EHT1_NONTRIG_CQI_FB_MASK	0x00000100u /* non triggered CQI FB CAP */
#define PHY_CAP_EHT1_TX1K4KQAM_SMALLRU_MASK	0x00000200u /* Tx 1k4kqam for small ru CAP */
#define PHY_CAP_EHT1_RX1K4KQAM_SMALLRU_MASK	0x00000400u /* Rx 1k4kqam for small ru CAP */
//available					0x00000800u
#define PHY_CAP_EHT1_PKTPADDING_MASK		0x00003000u /* packet padding CAP */
#define PHY_CAP_EHT1_NUM_EHTLTF_MASK		0x0007C000u /* number of eht ltf CAP */
#define PHY_CAP_EHT1_MCS15_MRU_MASK		0x00780000u /* mcs15 mru CAP */
#define PHY_CAP_EHT1_EHTDUP_MCS14_MASK		0x00800000u /* EHTDUP mcs14 CAP */
#define PHY_CAP_EHT1_20MSTA_RXNDP_WBW_MASK	0x01000000u /* 20M STA rxndp wider bw CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_80_MASK	0x02000000u /* non-ofdma ULMUMIMO BW<=80 CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_160_MASK	0x04000000u /* non-ofdma ULMUMIMO BW160 CAP */
#define PHY_CAP_EHT1_NONOFDMA_ULMU_320_MASK	0x08000000u /* non-ofdma ULMUMIMO BW320 CAP */
#define PHY_CAP_EHT1_MU_BFR_80_MASK		0x10000000u /* MU BFR BW<=80 CAP */
#define PHY_CAP_EHT1_MU_BFR_160_MASK		0x20000000u /* MU BFR BW160 CAP */
#define PHY_CAP_EHT1_MU_BFR_320_MASK		0x40000000u /* MU BFR BW320 CAP */
#define PHY_CAP_EHT1_SU_MU_BFE_MASK		0x80000000u

/* temporary defines to not break compilation for the src/wl/sys layer */
#define PHY_CAP_EHT_SUBFR_OFFSET		PHY_CAP_EHT_SU_BFR_OFFSET

/* forward declaration */

typedef struct phy_ac_ehtcap_info phy_ac_ehtcap_info_t;

#ifdef WL11BE
/* register/unregister ACPHY specific implementations to/from common */
phy_ac_ehtcap_info_t *phy_ac_ehtcap_register_impl(phy_info_t *pi,
	phy_ac_info_t *ac_info, phy_ehtcap_info_t *ri);
void phy_ac_ehtcap_unregister_impl(phy_ac_ehtcap_info_t *info);

/* External Declarations */
bool phy_ac_ehtcap_hw_cap(phy_info_t *pi);
extern uint32 wlc_phy_ac_ehtcaps_x(phy_info_t *pi, uint idx);
#define wlc_phy_ac_ehtcaps(pi) wlc_phy_ac_ehtcaps_x((pi), 0)
#define wlc_phy_ac_ehtcaps1(pi) wlc_phy_ac_ehtcaps_x((pi), 1)
#endif /* WL11BE */

#endif /* _phy_ac_ehtcap_h_ */
