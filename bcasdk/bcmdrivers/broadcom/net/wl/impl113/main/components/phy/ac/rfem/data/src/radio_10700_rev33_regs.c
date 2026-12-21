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

const rfem_prefregs_t BCMATTACHDATA(prefregs_10700_rev33)[] = {
	{ RF0_10700_bg_0(33), 0x0012 },
	{ RF0_10700_loopback_0(33), 0x0003 },
        { RF0_10700_tx5g_11(33), 0x0030 },
        { RF0_10700_tx5g_16(33), 0x0056 },
        { RF0_10700_tx5g_2(33), 0x0038 },
        { RF0_10700_tx5g_32(33), 0x00ea },
        { RF0_10700_tx5g_6(33), 0x0050 },
        { RF0_10700_tx5g_8(33), 0x0016 },
        { RF0_10700_tx5g_9(33), 0x0016 },
        { RF0_10700_tx5g_lut_10(33), 0x0016 },
        { RF0_10700_tx5g_lut_11(33), 0x0016 },
        { RF0_10700_tx5g_lut_12(33), 0x0016 },
        { RF0_10700_tx5g_lut_13(33), 0x0016 },
        { RF0_10700_tx5g_lut_14(33), 0x0016 },
        { RF0_10700_tx5g_lut_15(33), 0x0030 },
        { RF0_10700_tx5g_lut_16(33), 0x0030 },
        { RF0_10700_tx5g_lut_17(33), 0x0030 },
        { RF0_10700_tx5g_lut_30(33), 0x0083 },
        { RF0_10700_tx5g_lut_31(33), 0x0083 },
        { RF0_10700_tx5g_lut_6(33), 0x0050 },
        { RF0_10700_tx5g_lut_7(33), 0x0050 },
        { RF0_10700_tx5g_lut_8(33), 0x0050 },
        { RF0_10700_tx5g_lut_9(33), 0x0016 },
        { 0xFFFF, 0}
};
