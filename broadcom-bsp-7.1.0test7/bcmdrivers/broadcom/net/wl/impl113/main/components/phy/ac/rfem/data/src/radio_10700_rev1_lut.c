/*
 * This file contains the 10700 preferred LUT tables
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
 * LUT description:
 * RF0_lut_access1 = LUT address LSB (max 0xFF)
 * RF0_lut_access6 = LUT address MSB (max 0x01)
 * RF0_lut_access2 = APT selection
 * RF0_lut_access3 = value
 *
 * Generation Command: gmake local_bu_files
 *
 * FILE-CSTYLED
 *
 */

#include <phy_ac_rfem.h>
#include <bcmdefs.h>

/* LUTs */
#define RF0_107000_lut2rdig_rx5g_idac_lna_1                           0x0000
#define RF0_107000_lut2rdig_rx5g_idac_lna_2                           0x0001
#define RF0_107000_lut2rdig_rx5g_idac_vcasc_1                         0x0002
#define RF0_107000_lut2rdig_rx5g_idac_vcasc_2                         0x0003
#define RF0_107000_lut2rdig_rx5g_att_r1                               0x0004
#define RF0_107000_lut2rdig_rx5g_att_r2                               0x0005
#define RF0_107000_lut2rdig_rx5g_att_r3                               0x0006
#define RF0_107000_lut2rdig_rx5g_att_bypass_en                        0x0007
#define RF0_107000_lut2rdig_rx5g_feedback_code                        0x0008
#define RF0_107000_lut2rdig_padac_dac_ctrl_predrv                     0x0009
#define RF0_107000_lut2rdig_padac_tempco_ptat_ctrl_predrv             0x000a
#define RF0_107000_lut2rdig_padac_tempco_ctat_ctrl_predrv             0x000b
#define RF0_107000_lut2rdig_padac_tempco_ctat_en_64u_predrv           0x000c
#define RF0_107000_lut2rdig_padac_dac_ctrl_drv                        0x000d
#define RF0_107000_lut2rdig_padac_tempco_ptat_ctrl_drv                0x000e
#define RF0_107000_lut2rdig_padac_tempco_ctat_ctrl_drv                0x000f
#define RF0_107000_lut2rdig_padac_tempco_ctat_en_64u_drv              0x0010
#define RF0_107000_lut2rdig_padac_dac_ctrl_pa_carrier                 0x0011
#define RF0_107000_lut2rdig_padac_tempco_ptat_ctrl_pa_carrier         0x0012
#define RF0_107000_lut2rdig_padac_tempco_ctat_ctrl_pa_carrier         0x0013
#define RF0_107000_lut2rdig_padac_tempco_ctat_en_64u_pa_carrier       0x0014
#define RF0_107000_lut2rdig_padac_dac_ctrl_pa_peaking                 0x0015
#define RF0_107000_lut2rdig_padac_tempco_ptat_ctrl_pa_peaking         0x0016
#define RF0_107000_lut2rdig_padac_tempco_ctat_ctrl_pa_peaking         0x0017
#define RF0_107000_lut2rdig_padac_tempco_ctat_en_64u_pa_peaking       0x0018
#define RF0_107000_lut2rdig_padac_dac_pa_max2mA_en                    0x0019

/* rfem_preflut_t = { <LUT number>, <APT selection>, <value> } */
const rfem_preflut_t BCMATTACHDATA(preflut_10700_rev1)[] = {
	{RF0_107000_lut2rdig_rx5g_idac_lna_1, 0x01, 0x06},
	{RF0_107000_lut2rdig_rx5g_idac_lna_2, 0x01, 0x09},
	{RF0_107000_lut2rdig_rx5g_att_r2, 0x01, 0x01},
	{RF0_107000_lut2rdig_rx5g_att_r3, 0x01, 0x01},
	{RF0_107000_lut2rdig_rx5g_feedback_code, 0x00, 0x00},
	{0xFFFF, 0, 0x0}
};
