/*
 * This file contains the 10700 register preferred values table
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
 * FILE-CSTYLED
 *
 */
#include <phy_radio.h>
#include <phy_ac_rfem.h>
#include <phy_ac_rfem_reg_10700.h>
#include <bcmdefs.h>

const rfem_prefregs_t BCMATTACHDATA(prefregs_10700_rev22)[] = {
        { RF0_10700_ldo_0(22), 0x0020 },
        { RF0_10700_ldo_1(22), 0x0020 },
        { RF0_10700_lpbk_0(22), 0x000b },
        { RF0_10700_padac_14(22), 0x0050 },
        { RF0_10700_padac_15(22), 0x0030 },
        { RF0_10700_padac_16(22), 0x0050 },
        { RF0_10700_padac_17(22), 0x0032 },
        { RF0_10700_padac_18(22), 0x0040 },
        { RF0_10700_padac_26(22), 0x00ff },
        { RF0_10700_padac_27(22), 0x000f },
        { RF0_10700_padac_lut_0(22), 0x0050 },
        { RF0_10700_padac_lut_12(22), 0x0032 },
        { RF0_10700_padac_lut_16(22), 0x000f },
        { RF0_10700_padac_lut_18(22), 0x000f },
        { RF0_10700_padac_lut_20(22), 0x000f },
        { RF0_10700_padac_lut_4(22), 0x0030 },
        { RF0_10700_padac_lut_8(22), 0x0050 },
        { RF0_10700_pdet_10(22), 0x008a },
        { RF0_10700_pdet_11(22), 0x0014 },
        { RF0_10700_pdet_12(22), 0x00b0 },
        { RF0_10700_pdet_14(22), 0x0064 },
        { RF0_10700_pdet_26(22), 0x0028 },
        { RF0_10700_pdet_3(22), 0x0030 },
        { RF0_10700_pdet_4(22), 0x000a },
        { RF0_10700_pdet_5(22), 0x0005 },
        { RF0_10700_pdet_9(22), 0x0020 },
        { RF0_10700_pdet_lut_0(22), 0x0030 },
        { RF0_10700_pdet_lut_1(22), 0x0030 },
        { RF0_10700_pdet_lut_13(22), 0x0088 },
        { RF0_10700_pdet_lut_2(22), 0x000a },
        { RF0_10700_pdet_lut_3(22), 0x000a },
        { RF0_10700_pdet_lut_4(22), 0x000e },
        { RF0_10700_pdet_lut_5(22), 0x000e },
        { RF0_10700_pdet_lut_6(22), 0x002a },
        { RF0_10700_pdet_lut_7(22), 0x002a },
        { RF0_10700_pdet_lut_8(22), 0x0094 },
        { RF0_10700_pdet_lut_9(22), 0x0094 },
        { RF0_10700_spare_3(22), 0x0032 },
        { RF0_10700_spare_5(22), 0x0080 },
        { RF0_10700_spare_lut_0(22), 0x0032 },
        { 0xFFFF, 0}
};
