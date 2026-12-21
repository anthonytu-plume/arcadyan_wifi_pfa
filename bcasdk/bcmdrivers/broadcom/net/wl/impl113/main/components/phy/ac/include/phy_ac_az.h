/*
 * Portions from GENAI: <Claude-Sonnet-4>
 * 802.11AZ module interface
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
 * $Id$
 */

#ifndef _phy_ac_az_h_
#define _phy_ac_az_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_az.h>
#include <phy_type_az.h>

/* RFSEQ Bundles which need clearing of arst */
#define PHY_AC_AZ_RFSEQ_AFEDIV_NUM_BUNDLES         2u
#define PHY_AC_AZ_RFSEQ_RFFE_AFEDIV_NUM_BUNDLES    4u
#define PHY_AC_AZ_MAX_AFEDIV_NUM_BUNDLES     \
	(MAX(PHY_AC_AZ_RFSEQ_AFEDIV_NUM_BUNDLES, \
	PHY_AC_AZ_RFSEQ_RFFE_AFEDIV_NUM_BUNDLES))

#define PHY_AC_AZ_RFSEQ_FARROW_NUM_BUNDLES         1u
#define PHY_AC_AZ_RFSEQ_RFFE_FARROW_NUM_BUNDLES    1u
#define PHY_AC_AZ_MAX_FARROW_NUM_BUNDLES     \
	(MAX(PHY_AC_AZ_RFSEQ_FARROW_NUM_BUNDLES, \
	PHY_AC_AZ_RFSEQ_RFFE_FARROW_NUM_BUNDLES))

#define PHY_AZ_NVRAM_CAL_PERBW_ENTRIES    5u  // number of entries in nvram
#define PHY_AZ_NVRAM_CAL_AUX_ENTRIES      14u // number of entries in nvram, adj for AUX slice
#define PHY_AZ_NVRAM_CAL_FREQ_ADJ_ENTRIES 5u  // number of entries in nvram, if RX use freq domain
#define PHY_AZ_NVRAM_CAL_SB_2040_ENTRIES  2u  // number of entries in nvram, subband 20in40
#define PHY_AZ_NVRAM_CAL_SB_4080_ENTRIES  2u  // number of entries in nvram, subband 40in80
#define PHY_AZ_NVRAM_CAL_SB_2080_ENTRIES  4u  // number of entries in nvram, subband 20in80
#define PHY_AZ_NVRAM_CAL_SB_80160_ENTRIES 2u  // number of entries in nvram, subband 80in160
#define PHY_AZ_NVRAM_CAL_SB_40160_ENTRIES 4u  // number of entries in nvram, subband 40in160
#define PHY_AZ_NVRAM_CAL_SB_20160_ENTRIES 8u  // number of entries in nvram, subband 20in160

#define PHY_AZ_CSI_HDR_VERSION_MASK                         (0xFu)
#define PHY_AZ_CSI_HDR_CSI_TYPE_MASK                        (0x7u)
#define PHY_AZ_CSI_HDR_FRAME_TYPE_MASK                      (0xFu)
#define PHY_AZ_CSI_HDR_CH_BW_IDX_MASK                       (0x7u)
#define PHY_AZ_CSI_HDR_COREMASK_MASK                        (0xFu)
#define PHY_AZ_CSI_HDR_NREP_MASK                            (0x7u)
#define PHY_AZ_CSI_HDR_DS_REP_MASK                          (0x7u)
#define PHY_AZ_CSI_HDR_SEQ_NUM_MASK                         (0xFFu)
#define PHY_AZ_CSI_HDR_HW_TS_MASK                           (0xFFFFFFFFu)
#define PHY_AZ_CSI_HDR_CFO_MASK                             (0xFFFFFu)
#define PHY_AZ_CSI_HDR_STA_ID_MASK                          (0xFFFu)
#define PHY_AZ_CSI_HDR_DATA_LEN_MASK                        (0xFFFFFu)
#define PHY_AZ_CSI_HDR_TDCS_MODE_MASK                       (0x3u)
#define PHY_AZ_CSI_HDR_BYP_REP_LTF_MASK                     (0x1u)
#define PHY_AZ_CSI_HDR_LAST_FREQ_DIS_MASK                   (0x1u)
#define PHY_AZ_CSI_HDR_SIGNATURE_MASK                       (0xFFu)
#define PHY_AZ_CSI_HDR_NOISEVAR_MASK                        (0x3FFFFFFFu)
#define PHY_AZ_CSI_HDR_GAIN_CHANGE_LSB_LB_MASK              (0x3u)
#define PHY_AZ_CSI_HDR_GAIN_CHANGE_LSB_UB_MASK              (0x3u)
#define PHY_AZ_CSI_HDR_NSTS_MASK                            (0xFu)
#define PHY_AZ_CSI_HDR_AES_BYTE0_MASK                       (0x7u)
#define PHY_AZ_CSI_HDR_AES_BYTE1_MASK                       (0x7u)
#define PHY_AZ_CSI_HDR_AES_BYTE2_MASK                       (0x7u)
#define PHY_AZ_CSI_HDR_DS_LAST_MASK                         (0x7u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_0_MASK                     (0xFFu)
#define PHY_AZ_CSI_HDR_WGT_CORE_0_MASK                      (0xFFu)
#define PHY_AZ_CSI_HDR_GAIN_CORE_1_MASK                     (0xFFu)
#define PHY_AZ_CSI_HDR_WGT_CORE_1_MASK                      (0xFFu)
#define PHY_AZ_CSI_HDR_GAIN_CORE_2_MASK                     (0xFFu)
#define PHY_AZ_CSI_HDR_WGT_CORE_2_MASK                      (0xFFu)
#define PHY_AZ_CSI_HDR_GAIN_CORE_3_MASK                     (0xFFu)
#define PHY_AZ_CSI_HDR_WGT_CORE_3_MASK                      (0xFFu)
#define PHY_AZ_CSI_HDR_TDCS_PREW_MASK                       (0xFFFFu)
#define PHY_AZ_CSI_HDR_TDCS_POSTW_MASK                      (0xFFFFu)
#define PHY_AZ_CSI_HDR_TIA_0_MASK                           (0xFu)
#define PHY_AZ_CSI_HDR_TIA_1_MASK                           (0xFu)
#define PHY_AZ_CSI_HDR_TIA_2_MASK                           (0xFu)
#define PHY_AZ_CSI_HDR_TIA_3_MASK                           (0xFu)
#define PHY_AZ_CSI_HDR_LPF_0_MASK                           (0x7u)
#define PHY_AZ_CSI_HDR_LPF_1_MASK                           (0x7u)
#define PHY_AZ_CSI_HDR_LPF_2_MASK                           (0x7u)
#define PHY_AZ_CSI_HDR_LPF_3_MASK                           (0x7u)
#define PHY_AZ_CSI_HDR_LESI_CRS_MASK                        (0x1u)
#define PHY_AZ_CSI_HDR_LESI_FSTR_MASK                       (0x1u)
#define PHY_AZ_CSI_HDR_VERSION_SHIFT                        (00u)
#define PHY_AZ_CSI_HDR_CSI_TYPE_SHIFT                       (04u)
#define PHY_AZ_CSI_HDR_FRAME_TYPE_SHIFT                     (07u)
#define PHY_AZ_CSI_HDR_CH_BW_IDX_SHIFT                      (11u)
#define PHY_AZ_CSI_HDR_COREMASK_SHIFT                       (14u)
#define PHY_AZ_CSI_HDR_NREP_SHIFT                           (18u)
#define PHY_AZ_CSI_HDR_DS_REP_SHIFT                         (21u)
#define PHY_AZ_CSI_HDR_SEQ_NUM_SHIFT                        (24u)
#define PHY_AZ_CSI_HDR_HW_TS_SHIFT                          (00u)
#define PHY_AZ_CSI_HDR_CFO_SHIFT                            (00u)
#define PHY_AZ_CSI_HDR_STA_ID_SHIFT                         (20u)
#define PHY_AZ_CSI_HDR_DATA_LEN_SHIFT                       (00u)
#define PHY_AZ_CSI_HDR_TDCS_MODE_SHIFT                      (20u)
#define PHY_AZ_CSI_HDR_BYP_REP_LTF_SHIFT                    (22u)
#define PHY_AZ_CSI_HDR_LAST_FREQ_DIS_SHIFT                  (23u)
#define PHY_AZ_CSI_HDR_SIGNATURE_SHIFT                      (24u)
#define PHY_AZ_CSI_HDR_NOISEVAR_SHIFT                       (00u)
#define PHY_AZ_CSI_HDR_GAIN_CHANGE_LSB_LB_SHIFT             (30u)
#define PHY_AZ_CSI_HDR_GAIN_CHANGE_LSB_UB_SHIFT             (00u)
#define PHY_AZ_CSI_HDR_NSTS_SHIFT                           (02u)
#define PHY_AZ_CSI_HDR_AES_BYTE0_SHIFT                      (06u)
#define PHY_AZ_CSI_HDR_AES_BYTE1_SHIFT                      (9u)
#define PHY_AZ_CSI_HDR_AES_BYTE2_SHIFT                      (12u)
#define PHY_AZ_CSI_HDR_DS_LAST_SHIFT                        (15u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_0_SHIFT                    (00u)
#define PHY_AZ_CSI_HDR_WGT_CORE_0_SHIFT                     (8u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_1_SHIFT                    (16u)
#define PHY_AZ_CSI_HDR_WGT_CORE_1_SHIFT                     (24u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_2_SHIFT                    (00u)
#define PHY_AZ_CSI_HDR_WGT_CORE_2_SHIFT                     (8u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_3_SHIFT                    (16u)
#define PHY_AZ_CSI_HDR_WGT_CORE_3_SHIFT                     (24u)
#define PHY_AZ_CSI_HDR_TDCS_PREW_SHIFT                      (00u)
#define PHY_AZ_CSI_HDR_TDCS_POSTW_SHIFT                     (16u)
#define PHY_AZ_CSI_HDR_TIA_0_SHIFT                          (00u)
#define PHY_AZ_CSI_HDR_TIA_1_SHIFT                          (04u)
#define PHY_AZ_CSI_HDR_TIA_2_SHIFT                          (8u)
#define PHY_AZ_CSI_HDR_TIA_3_SHIFT                          (12u)
#define PHY_AZ_CSI_HDR_LPF_0_SHIFT                          (16u)
#define PHY_AZ_CSI_HDR_LPF_1_SHIFT                          (19u)
#define PHY_AZ_CSI_HDR_LPF_2_SHIFT                          (22u)
#define PHY_AZ_CSI_HDR_LPF_3_SHIFT                          (25u)
#define PHY_AZ_CSI_HDR_LESI_CRS_SHIFT                       (28u)
#define PHY_AZ_CSI_HDR_LESI_FSTR_SHIFT                      (29u)

#define PHY_AZ_CSI_HDR_CSI_XFER_TYPE_MASK                   (0xFu)
#define PHY_AZ_CSI_HDR_CSI_XFER_TYPE_SHIFT                  (14u)

#define PHY_AZ_CSI_HDR_GAIN_CORE2CORE_SHIFT                 (04u)
#define PHY_AZ_CSI_HDR_WGT_CORE2CORE_SHIFT                  (04u)
#define PHY_AZ_CSI_HDR_GAIN2WGT_SHIFT_OFFSET                (8u)
#define PHY_AZ_CSI_HDR_TIA2LPF_SHIFT_OFFSET                 (16u)
#define PHY_AZ_CSI_HDR_GAIN_CORE_MASK                       (0xFFu)
#define PHY_AZ_CSI_HDR_WGT_CORE_MASK                        (0xFFu)
#define PHY_AZ_CSI_HDR_TIA_MASK                             (0xFu)
#define PHY_AZ_CSI_HDR_LPF_MASK                             (0x7u)
#define PHY_AZ_CSI_HDR_TIA_SIZE                             (0x4u)
#define PHY_AZ_CSI_HDR_LPF_SIZE                             (0x3u)
#define PHY_AZ_CSI_HDR_NSS_SEL_MASK                         (0xFu)
#define PHY_AZ_CSI_HDR_CSI_2SS_4LTF_SEL_MASK                (0x7u)
#define PHY_AZ_CSI_HDR_CSI_2SS_4LTF_EN_SHIFT                (0x3u)
#define PHY_AZ_CSI_HDR_CSI_2SS_4LTF_EN_MASK                 (0x1u)
#define PHY_AZ_CSI_HDR_GAIN_CHANGE_LSB_LB_SIZE              (2u)

#define PHY_AZ_NUM_ENTRIES_5GL_BW160			    (1u)
#define PHY_AZ_NUM_ENTRIES_5GM_BW160			    (1u)
#define PHY_AZ_NUM_ENTRIES_5GH_BW160			    (1u)
#define PHY_AZ_NUM_ENTRIES_5GL_BW80			    (2u)
#define PHY_AZ_NUM_ENTRIES_5GM_BW80			    (3u)
#define PHY_AZ_NUM_ENTRIES_5GH_BW80			    (2u)
#define PHY_AZ_NUM_ENTRIES_5GL_BW40			    (4u)
#define PHY_AZ_NUM_ENTRIES_5GM_BW40			    (6u)
#define PHY_AZ_NUM_ENTRIES_5GH_BW40			    (4u)
#define PHY_AZ_NUM_ENTRIES_5GL_BW20			    (8u)
#define PHY_AZ_NUM_ENTRIES_5GM_BW20			    (12u)
#define PHY_AZ_NUM_ENTRIES_5GH_BW20			    (8u)

#define PHY_AZ_START_CH_5GL_BW160			    (50u)
#define PHY_AZ_START_CH_5GM_BW160			    (114u)
#define PHY_AZ_START_CH_5GH_BW160			    (163u)
#define PHY_AZ_START_CH_5GL_BW80			    (42u)
#define PHY_AZ_START_CH_5GM_BW80			    (106u)
#define PHY_AZ_START_CH_5GH_BW80			    (155u)
#define PHY_AZ_START_CH_5GL_BW40			    (38u)
#define PHY_AZ_START_CH_5GM_BW40			    (102u)
#define PHY_AZ_START_CH_5GH_BW40			    (151u)
#define PHY_AZ_START_CH_5GL_BW20			    (36u)
#define PHY_AZ_START_CH_5GM_BW20			    (100u)
#define PHY_AZ_START_CH_5GH_BW20			    (149u)

#define PHY_AZ_NUM_ENTRIES_6G_BW160			    (7u)
#define PHY_AZ_NUM_ENTRIES_6G_BW80			    (14u)
#define PHY_AZ_NUM_ENTRIES_6G_BW40			    (29u)
#define PHY_AZ_NUM_ENTRIES_6G_BW20			    (59u)

#define PHY_AZ_START_CH_6G_BW160			    (15u)
#define PHY_AZ_START_CH_6G_BW80				    (7u)
#define PHY_AZ_START_CH_6G_BW40				    (3u)
#define PHY_AZ_START_CH_6G_BW20				    (1u)

#define PHY_AZ_START_CH_2G_BW40				    (3u)
#define PHY_AZ_START_CH_2G_BW20				    (1u)

#define PHY_AZ_CH_IDX_SHIFT_BW160			    (5u)
#define PHY_AZ_CH_IDX_SHIFT_BW80			    (4u)
#define PHY_AZ_CH_IDX_SHIFT_BW40			    (3u)
#define PHY_AZ_CH_IDX_SHIFT_BW20			    (2u)

#define PHY_AZ_NUM_ENTRIES_2G_BW40			    (9u)
#define PHY_AZ_AUTO_KVAL				    (0xFFFFu)
/* forward declaration */
typedef struct phy_ac_az_info phy_ac_az_info_t;

typedef struct phy_ac_az_data {
	const uint8 *afediv_idx; /* Ptr to RFSEQ Bundles for clearing of afediv arst */
	const uint8 *farrow_idx; /* Ptr to RFSEQ Bundles for clearing of rx_farrow_reset */
	uint8       num_afediv_bundles;	/* Num of RFSEQ Bundles for clearing of afediv arst */
	uint8       num_farrow_bundles;	/* Num of RFSEQ Bundles for clearing of rx_farrow_reset */
	uint16      forceFront0; /* Saved value for Phyreg forceFront0 */
	uint16      forceFront1; /* Saved value for Phyreg forceFront1 */
	uint8       setup1_cleanup0; /* az_setup() and az_cleanup() calling history */
	uint8	    ts_offset_idx;
	int16       *ts_offset_0p1ns; // cal value
	int16       *ts_offset_2g_adj; // adjustment for 2G
	int16       *ts_offset_freq_adj;  // adj for H
	int16       *subband_ts_adj_20in40; //subband adj, 20L, 20U
	int16       *subband_ts_adj_40in80; //subband adj, 40L, 40U
	int16       *subband_ts_adj_20in80; //20LL, 20LU, ...20UU
	int16       *subband_ts_adj_80in160; //80L, 80U
	int16       *subband_ts_adj_40in160; //40LL, 40LU, ...40UU
	int16       *subband_ts_adj_20in160; //20LLL, ...20UUU
	int16       *bw_dep_rx_offs;
	uint16      tssiSensLmt0;
	uint16      tssiSensLmt1;
	uint16      tssiSensLmt2;
	uint16      tssiSensLmt3;
	uint16		RxFeCtrl1;
	uint16		ht_agc_analog_gain;
	uint16		saved_rfseq_rx2tx_tia[PHY_CORE_MAX];
	uint16		saved_rfseq_bundle_aux[PHY_CORE_MAX];
	uint16		saved_rfseq_bundle_aux_tone[PHY_CORE_MAX];
	uint16		saved_rfseq_lpf_sw_bq1_adc[PHY_CORE_MAX];
	int32		kval_ovrd;
	int32		az_lesi_saved;		/* Saved LESI override state for 11az */
	uint8		mimo_select_enable;
	uint8		save_freeze_tx_pwrctrl;
	bool		is_11mc;		/* Context flag for 11mc */
	uint8		hwobss_en;		/* Saved HWOBSS mitigation enable state */
	uint8		rx_fdiqcomp_enable;	/* Saved RX FDIQ compensation state */
	uint8		tx_fdiqcomp_enable;	/* Saved TX FDIQ compensation state */
	uint8		tx_sts;			/* Nsts */
	/* NOTE: no strict rule to group 1-byte fields here -- prefer locality with
	 * related fields; only park unrelated ones here to close padding.
	 */
} phy_ac_az_data_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_az_info_t *phy_ac_az_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_az_info_t *ai);
void phy_ac_az_unregister_impl(phy_ac_az_info_t *info);

/* inter-module data API */
phy_ac_az_data_t *phy_ac_az_get_data(phy_ac_az_info_t *azi);

/* intra-module data API */

#endif /* _phy_ac_az_h_ */
