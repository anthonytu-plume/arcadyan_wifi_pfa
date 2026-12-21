/*
 * This file contains the 10700 channel tuning tables
 *
 * This file is AUTO-GENERATED. DON'T EDIT !!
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
 * Generation Command: init chip to TX, then run 10700_generate_fwfiles_header 5g
 *
 * FILE-CSTYLED
 *
 */
#define NUM_COLS_CHAN_TUNING_10700_REV3 (15u)
#define NUM_COLS_CHAN_TUNING_LUT_10700_REV3 (6u)

extern const rfem_prefregs_t prefregs_10700_rev3[]; /* from radio_10700_rev3_regs.c */
extern const rfem_preflut_t BCMATTACHDATA(preflut_10700_rev3)[];

extern const uint16 rffe_regs_10700_rev3[];
extern const uint8 *chan_tune_10700_perbw_rev3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa5[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_br4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr1_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr1_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr1_br4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr2_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr2_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr2_br4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr3_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr3_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa6_mr3_br4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr1_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr1_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr2_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr2_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr3_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_10700_perbw_rev3_pa7_mr3_br2[RFEM_MAX_BW_NUM];

extern const uint16 lut_addr_10700_rev3[];
extern const uint8 *chan_tune_lut_10700_perbw_rev3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa3[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa4[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa5[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa6[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa6_br2[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa7[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa7_br1[RFEM_MAX_BW_NUM];
extern const uint8 *chan_tune_lut_10700_perbw_rev3_pa7_br2[RFEM_MAX_BW_NUM];
