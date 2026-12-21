/*
* <:copyright-BRCM:2026:proprietary:gpon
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


#include "ngpon_common.h"
#include "ngpon_rx_plp3.h"

int ag_drv_ngpon_rx_plp3_plp_xgs_dout_0_get(uint32_t *data)
{
    uint32_t reg_plp_xgs_dout_0;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        pr_err("ERROR driver %s:%u|(%d)\n", __FILE__, __LINE__, ERROR_IN_PARAM);
        return ERROR_IN_PARAM;
    }
#endif

    RU_REG_READ(0, NGPON_RX_PLP3, PLP_XGS_DOUT_0, reg_plp_xgs_dout_0);

    *data = RU_FIELD_GET(0, NGPON_RX_PLP3, PLP_XGS_DOUT_0, DATA, reg_plp_xgs_dout_0);

    return 0;
}

int ag_drv_ngpon_rx_plp3_plp_xgs_dout_1_get(uint32_t *data)
{
    uint32_t reg_plp_xgs_dout_1;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        pr_err("ERROR driver %s:%u|(%d)\n", __FILE__, __LINE__, ERROR_IN_PARAM);
        return ERROR_IN_PARAM;
    }
#endif

    RU_REG_READ(0, NGPON_RX_PLP3, PLP_XGS_DOUT_1, reg_plp_xgs_dout_1);

    *data = RU_FIELD_GET(0, NGPON_RX_PLP3, PLP_XGS_DOUT_1, DATA, reg_plp_xgs_dout_1);

    return 0;
}

int ag_drv_ngpon_rx_plp3_plp_xgrx_sfifo_used_words_get(uint8_t *plp_xgrx_fifo_usd_words_val)
{
    uint32_t reg_plp_xgrx_sfifo_used_words;

#ifdef VALIDATE_PARMS
    if (!plp_xgrx_fifo_usd_words_val)
    {
        pr_err("ERROR driver %s:%u|(%d)\n", __FILE__, __LINE__, ERROR_IN_PARAM);
        return ERROR_IN_PARAM;
    }
#endif

    RU_REG_READ(0, NGPON_RX_PLP3, PLP_XGRX_SFIFO_USED_WORDS, reg_plp_xgrx_sfifo_used_words);

    *plp_xgrx_fifo_usd_words_val = RU_FIELD_GET(0, NGPON_RX_PLP3, PLP_XGRX_SFIFO_USED_WORDS,
        PLP_XGRX_FIFO_USD_WORDS_VAL, reg_plp_xgrx_sfifo_used_words);

    return 0;
}
