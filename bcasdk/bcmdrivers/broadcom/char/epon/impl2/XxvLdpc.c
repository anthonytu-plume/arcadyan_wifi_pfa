/*
 *  Copyright 2026, Broadcom Corporation
 *
 * <:copyright-BRCM:2026:proprietary:epon
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */

/*
 * This file includes XXV LDPC ONU module functions.
 */

#include <linux/types.h>
#include <linux/kernel.h>
#include "XxvLdpc.h"
#include "bcm_epon_common.h"
#include "drv_ldpc_ldpc_ag.h"

#define DefCwbArbMode1                0x00
#define DefCwbArbMode0                0x02
#define DefDecMaxIterFail0            0x0f
#define DefWanOnuMode0                1

////////////////////////////////////////////////////////////////////////////////
/// \brief  Initialize XXV LDPC ONU module
///
/// \return None
////////////////////////////////////////////////////////////////////////////////
void XxvLdpcInit()
{
    bdmf_error_t drv_error = BDMF_ERR_OK;

    ldpc_ldpc_dec_ctrl_0 decCtrl0 = {0};
    ldpc_ldpc_soft_reset ldpcSoftReset = {0};

    drv_error += ag_drv_ldpc_ldpc_arb_config_set(DefCwbArbMode1, DefCwbArbMode0);

    decCtrl0.cfg_xxv_ldpc_dec_max_iter_fail_0 = DefDecMaxIterFail0;
    decCtrl0.cfg_wan_onu_mode_0 = DefWanOnuMode0;
    drv_error += ag_drv_ldpc_ldpc_dec_ctrl_0_set(&decCtrl0);

    ldpcSoftReset.ldpc_decoder_rst_n = TRUE;
    ldpcSoftReset.ldpc_encoder_rst_n = TRUE;
    ldpcSoftReset.ldpc_cwb_rst_n = TRUE;
    ldpcSoftReset.wanx_ldpc_dec_rst_n = TRUE;
    ldpcSoftReset.wanx_ldpc_enc_rst_n = TRUE;
    drv_error += ag_drv_ldpc_ldpc_soft_reset_set(&ldpcSoftReset);
}
// End of XxvLdpcInit
