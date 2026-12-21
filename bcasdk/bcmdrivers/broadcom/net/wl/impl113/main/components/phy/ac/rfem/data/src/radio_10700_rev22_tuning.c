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
 * Generation Command: init chip to TX, then run 10700_generate_fwfiles_tuning 5g
 *
 * FILE-CSTYLED
 *
 */

#include <phy_ac_rfem_reg_10700.h>
#include <typedefs.h>
#include <phy_ac_rfem.h>
#include <bcmdefs.h>
#include <radio_10700_rev22.h>

const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core0)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core0)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core3)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core3)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x0e,0x63},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};

const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core0_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core0_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core1_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core1_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core2_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core2_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core3_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core3_mr1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};

const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core0_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core0_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core1_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core1_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core2_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core2_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core3_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core3_pa1)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core0_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core0_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x5f,0x5f,0x5f,0x5f,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core1_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core1_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x46,0x46,0x46,0x46,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core2_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core2_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x41,0x41,0x41,0x41,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw20_rev22_core3_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};
const uint8 BCMATTACHDATA(chan_tune_10700_bw40_rev22_core3_pa2)[][NUM_COLS_CHAN_TUNING_10700_REV22_PERCORE] = {
	{1,0x69,0x69,0x69,0x69,0x05,0x64},
	{0xFF,0x00,0x00,0x00,0x00,0x00,0x00}
};

const uint16 BCMATTACHDATA(rffe_regs_10700_rev22_percore)[] = {
	RF0_10700_padac_17(22),
	RF0_10700_spare_3(22),
	RF0_10700_padac_lut_12(22),
	RF0_10700_spare_lut_0(22),
	RF0_10700_pdet_5(22),
	RF0_10700_pdet_14(22),
	0xFFFF
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core0)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core0[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core0[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core2)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core2[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core2[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core3)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core3[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core3[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core0_mr1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core0_mr1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core0_mr1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core1_mr1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core1_mr1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core1_mr1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core2_mr1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core2_mr1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core2_mr1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core3_mr1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core3_mr1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core3_mr1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core0_pa1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core0_pa1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core0_pa1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core1_pa1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core1_pa1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core1_pa1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core2_pa1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core2_pa1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core2_pa1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core3_pa1)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core3_pa1[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core3_pa1[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core0_pa2)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core0_pa2[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core0_pa2[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core1_pa2)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core1_pa2[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core1_pa2[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core2_pa2)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core2_pa2[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core2_pa2[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
const uint8 *BCMATTACHDATA(chan_tune_10700_perbw_rev22_core3_pa2)[RFEM_MAX_BW_NUM] = {
 	chan_tune_10700_bw20_rev22_core3_pa2[0], /* 20MHz */
 	chan_tune_10700_bw40_rev22_core3_pa2[0], /* 40MHz */
 	NULL, /* 80MHz */
 	NULL, /* 160MHz */
 	NULL, /* 320MHz */
};
