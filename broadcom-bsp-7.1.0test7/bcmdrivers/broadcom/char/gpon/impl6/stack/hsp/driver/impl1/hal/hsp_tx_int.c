/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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


#include "hsp_common.h"
#include "hsp_tx_int.h"

bdmf_error_t ag_drv_hsp_tx_int_isr0_set(const hsp_tx_int_isr0 *isr0)
{
    uint32_t reg_isr0=0;

#ifdef VALIDATE_PARMS
    if(!isr0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr0->tx_tcont_0_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_1_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_2_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_3_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_4_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_5_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_6_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_7_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_8_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_9_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_10_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_11_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_12_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_13_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_14_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_15_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_16_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_17_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_18_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_19_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_20_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_21_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_22_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_23_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_24_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_25_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_26_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_27_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_28_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_29_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_30_dbr >= _1BITS_MAX_VAL_) ||
       (isr0->tx_tcont_31_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_0_DBR, reg_isr0, isr0->tx_tcont_0_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_1_DBR, reg_isr0, isr0->tx_tcont_1_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_2_DBR, reg_isr0, isr0->tx_tcont_2_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_3_DBR, reg_isr0, isr0->tx_tcont_3_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_4_DBR, reg_isr0, isr0->tx_tcont_4_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_5_DBR, reg_isr0, isr0->tx_tcont_5_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_6_DBR, reg_isr0, isr0->tx_tcont_6_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_7_DBR, reg_isr0, isr0->tx_tcont_7_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_8_DBR, reg_isr0, isr0->tx_tcont_8_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_9_DBR, reg_isr0, isr0->tx_tcont_9_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_10_DBR, reg_isr0, isr0->tx_tcont_10_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_11_DBR, reg_isr0, isr0->tx_tcont_11_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_12_DBR, reg_isr0, isr0->tx_tcont_12_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_13_DBR, reg_isr0, isr0->tx_tcont_13_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_14_DBR, reg_isr0, isr0->tx_tcont_14_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_15_DBR, reg_isr0, isr0->tx_tcont_15_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_16_DBR, reg_isr0, isr0->tx_tcont_16_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_17_DBR, reg_isr0, isr0->tx_tcont_17_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_18_DBR, reg_isr0, isr0->tx_tcont_18_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_19_DBR, reg_isr0, isr0->tx_tcont_19_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_20_DBR, reg_isr0, isr0->tx_tcont_20_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_21_DBR, reg_isr0, isr0->tx_tcont_21_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_22_DBR, reg_isr0, isr0->tx_tcont_22_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_23_DBR, reg_isr0, isr0->tx_tcont_23_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_24_DBR, reg_isr0, isr0->tx_tcont_24_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_25_DBR, reg_isr0, isr0->tx_tcont_25_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_26_DBR, reg_isr0, isr0->tx_tcont_26_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_27_DBR, reg_isr0, isr0->tx_tcont_27_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_28_DBR, reg_isr0, isr0->tx_tcont_28_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_29_DBR, reg_isr0, isr0->tx_tcont_29_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_30_DBR, reg_isr0, isr0->tx_tcont_30_dbr);
    reg_isr0 = RU_FIELD_SET(0, HSP_TX_INT, ISR0, TX_TCONT_31_DBR, reg_isr0, isr0->tx_tcont_31_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ISR0, reg_isr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr0_get(hsp_tx_int_isr0 *isr0)
{
    uint32_t reg_isr0;

#ifdef VALIDATE_PARMS
    if(!isr0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR0, reg_isr0);

    isr0->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_0_DBR, reg_isr0);
    isr0->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_1_DBR, reg_isr0);
    isr0->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_2_DBR, reg_isr0);
    isr0->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_3_DBR, reg_isr0);
    isr0->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_4_DBR, reg_isr0);
    isr0->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_5_DBR, reg_isr0);
    isr0->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_6_DBR, reg_isr0);
    isr0->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_7_DBR, reg_isr0);
    isr0->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_8_DBR, reg_isr0);
    isr0->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_9_DBR, reg_isr0);
    isr0->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_10_DBR, reg_isr0);
    isr0->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_11_DBR, reg_isr0);
    isr0->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_12_DBR, reg_isr0);
    isr0->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_13_DBR, reg_isr0);
    isr0->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_14_DBR, reg_isr0);
    isr0->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_15_DBR, reg_isr0);
    isr0->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_16_DBR, reg_isr0);
    isr0->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_17_DBR, reg_isr0);
    isr0->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_18_DBR, reg_isr0);
    isr0->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_19_DBR, reg_isr0);
    isr0->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_20_DBR, reg_isr0);
    isr0->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_21_DBR, reg_isr0);
    isr0->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_22_DBR, reg_isr0);
    isr0->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_23_DBR, reg_isr0);
    isr0->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_24_DBR, reg_isr0);
    isr0->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_25_DBR, reg_isr0);
    isr0->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_26_DBR, reg_isr0);
    isr0->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_27_DBR, reg_isr0);
    isr0->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_28_DBR, reg_isr0);
    isr0->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_29_DBR, reg_isr0);
    isr0->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_30_DBR, reg_isr0);
    isr0->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR0, TX_TCONT_31_DBR, reg_isr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism0_get(hsp_tx_int_ism0 *ism0)
{
    uint32_t reg_ism0;

#ifdef VALIDATE_PARMS
    if(!ism0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM0, reg_ism0);

    ism0->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_0_DBR, reg_ism0);
    ism0->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_1_DBR, reg_ism0);
    ism0->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_2_DBR, reg_ism0);
    ism0->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_3_DBR, reg_ism0);
    ism0->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_4_DBR, reg_ism0);
    ism0->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_5_DBR, reg_ism0);
    ism0->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_6_DBR, reg_ism0);
    ism0->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_7_DBR, reg_ism0);
    ism0->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_8_DBR, reg_ism0);
    ism0->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_9_DBR, reg_ism0);
    ism0->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_10_DBR, reg_ism0);
    ism0->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_11_DBR, reg_ism0);
    ism0->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_12_DBR, reg_ism0);
    ism0->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_13_DBR, reg_ism0);
    ism0->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_14_DBR, reg_ism0);
    ism0->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_15_DBR, reg_ism0);
    ism0->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_16_DBR, reg_ism0);
    ism0->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_17_DBR, reg_ism0);
    ism0->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_18_DBR, reg_ism0);
    ism0->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_19_DBR, reg_ism0);
    ism0->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_20_DBR, reg_ism0);
    ism0->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_21_DBR, reg_ism0);
    ism0->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_22_DBR, reg_ism0);
    ism0->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_23_DBR, reg_ism0);
    ism0->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_24_DBR, reg_ism0);
    ism0->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_25_DBR, reg_ism0);
    ism0->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_26_DBR, reg_ism0);
    ism0->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_27_DBR, reg_ism0);
    ism0->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_28_DBR, reg_ism0);
    ism0->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_29_DBR, reg_ism0);
    ism0->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_30_DBR, reg_ism0);
    ism0->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM0, TX_TCONT_31_DBR, reg_ism0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier0_set(const hsp_tx_int_ier0 *ier0)
{
    uint32_t reg_ier0=0;

#ifdef VALIDATE_PARMS
    if(!ier0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier0->tx_tcont_0_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_1_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_2_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_3_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_4_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_5_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_6_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_7_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_8_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_9_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_10_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_11_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_12_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_13_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_14_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_15_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_16_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_17_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_18_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_19_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_20_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_21_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_22_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_23_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_24_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_25_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_26_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_27_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_28_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_29_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_30_dbr >= _1BITS_MAX_VAL_) ||
       (ier0->tx_tcont_31_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_0_DBR, reg_ier0, ier0->tx_tcont_0_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_1_DBR, reg_ier0, ier0->tx_tcont_1_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_2_DBR, reg_ier0, ier0->tx_tcont_2_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_3_DBR, reg_ier0, ier0->tx_tcont_3_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_4_DBR, reg_ier0, ier0->tx_tcont_4_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_5_DBR, reg_ier0, ier0->tx_tcont_5_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_6_DBR, reg_ier0, ier0->tx_tcont_6_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_7_DBR, reg_ier0, ier0->tx_tcont_7_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_8_DBR, reg_ier0, ier0->tx_tcont_8_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_9_DBR, reg_ier0, ier0->tx_tcont_9_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_10_DBR, reg_ier0, ier0->tx_tcont_10_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_11_DBR, reg_ier0, ier0->tx_tcont_11_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_12_DBR, reg_ier0, ier0->tx_tcont_12_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_13_DBR, reg_ier0, ier0->tx_tcont_13_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_14_DBR, reg_ier0, ier0->tx_tcont_14_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_15_DBR, reg_ier0, ier0->tx_tcont_15_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_16_DBR, reg_ier0, ier0->tx_tcont_16_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_17_DBR, reg_ier0, ier0->tx_tcont_17_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_18_DBR, reg_ier0, ier0->tx_tcont_18_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_19_DBR, reg_ier0, ier0->tx_tcont_19_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_20_DBR, reg_ier0, ier0->tx_tcont_20_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_21_DBR, reg_ier0, ier0->tx_tcont_21_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_22_DBR, reg_ier0, ier0->tx_tcont_22_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_23_DBR, reg_ier0, ier0->tx_tcont_23_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_24_DBR, reg_ier0, ier0->tx_tcont_24_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_25_DBR, reg_ier0, ier0->tx_tcont_25_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_26_DBR, reg_ier0, ier0->tx_tcont_26_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_27_DBR, reg_ier0, ier0->tx_tcont_27_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_28_DBR, reg_ier0, ier0->tx_tcont_28_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_29_DBR, reg_ier0, ier0->tx_tcont_29_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_30_DBR, reg_ier0, ier0->tx_tcont_30_dbr);
    reg_ier0 = RU_FIELD_SET(0, HSP_TX_INT, IER0, TX_TCONT_31_DBR, reg_ier0, ier0->tx_tcont_31_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, IER0, reg_ier0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier0_get(hsp_tx_int_ier0 *ier0)
{
    uint32_t reg_ier0;

#ifdef VALIDATE_PARMS
    if(!ier0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER0, reg_ier0);

    ier0->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_0_DBR, reg_ier0);
    ier0->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_1_DBR, reg_ier0);
    ier0->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_2_DBR, reg_ier0);
    ier0->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_3_DBR, reg_ier0);
    ier0->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_4_DBR, reg_ier0);
    ier0->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_5_DBR, reg_ier0);
    ier0->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_6_DBR, reg_ier0);
    ier0->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_7_DBR, reg_ier0);
    ier0->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_8_DBR, reg_ier0);
    ier0->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_9_DBR, reg_ier0);
    ier0->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_10_DBR, reg_ier0);
    ier0->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_11_DBR, reg_ier0);
    ier0->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_12_DBR, reg_ier0);
    ier0->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_13_DBR, reg_ier0);
    ier0->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_14_DBR, reg_ier0);
    ier0->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_15_DBR, reg_ier0);
    ier0->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_16_DBR, reg_ier0);
    ier0->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_17_DBR, reg_ier0);
    ier0->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_18_DBR, reg_ier0);
    ier0->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_19_DBR, reg_ier0);
    ier0->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_20_DBR, reg_ier0);
    ier0->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_21_DBR, reg_ier0);
    ier0->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_22_DBR, reg_ier0);
    ier0->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_23_DBR, reg_ier0);
    ier0->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_24_DBR, reg_ier0);
    ier0->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_25_DBR, reg_ier0);
    ier0->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_26_DBR, reg_ier0);
    ier0->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_27_DBR, reg_ier0);
    ier0->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_28_DBR, reg_ier0);
    ier0->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_29_DBR, reg_ier0);
    ier0->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_30_DBR, reg_ier0);
    ier0->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER0, TX_TCONT_31_DBR, reg_ier0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr0_set(const hsp_tx_int_itr0 *itr0)
{
    uint32_t reg_itr0=0;

#ifdef VALIDATE_PARMS
    if(!itr0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr0->tx_tcont_0_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_1_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_2_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_3_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_4_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_5_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_6_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_7_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_8_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_9_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_10_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_11_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_12_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_13_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_14_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_15_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_16_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_17_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_18_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_19_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_20_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_21_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_22_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_23_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_24_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_25_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_26_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_27_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_28_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_29_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_30_dbr >= _1BITS_MAX_VAL_) ||
       (itr0->tx_tcont_31_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_0_DBR, reg_itr0, itr0->tx_tcont_0_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_1_DBR, reg_itr0, itr0->tx_tcont_1_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_2_DBR, reg_itr0, itr0->tx_tcont_2_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_3_DBR, reg_itr0, itr0->tx_tcont_3_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_4_DBR, reg_itr0, itr0->tx_tcont_4_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_5_DBR, reg_itr0, itr0->tx_tcont_5_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_6_DBR, reg_itr0, itr0->tx_tcont_6_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_7_DBR, reg_itr0, itr0->tx_tcont_7_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_8_DBR, reg_itr0, itr0->tx_tcont_8_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_9_DBR, reg_itr0, itr0->tx_tcont_9_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_10_DBR, reg_itr0, itr0->tx_tcont_10_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_11_DBR, reg_itr0, itr0->tx_tcont_11_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_12_DBR, reg_itr0, itr0->tx_tcont_12_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_13_DBR, reg_itr0, itr0->tx_tcont_13_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_14_DBR, reg_itr0, itr0->tx_tcont_14_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_15_DBR, reg_itr0, itr0->tx_tcont_15_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_16_DBR, reg_itr0, itr0->tx_tcont_16_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_17_DBR, reg_itr0, itr0->tx_tcont_17_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_18_DBR, reg_itr0, itr0->tx_tcont_18_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_19_DBR, reg_itr0, itr0->tx_tcont_19_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_20_DBR, reg_itr0, itr0->tx_tcont_20_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_21_DBR, reg_itr0, itr0->tx_tcont_21_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_22_DBR, reg_itr0, itr0->tx_tcont_22_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_23_DBR, reg_itr0, itr0->tx_tcont_23_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_24_DBR, reg_itr0, itr0->tx_tcont_24_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_25_DBR, reg_itr0, itr0->tx_tcont_25_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_26_DBR, reg_itr0, itr0->tx_tcont_26_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_27_DBR, reg_itr0, itr0->tx_tcont_27_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_28_DBR, reg_itr0, itr0->tx_tcont_28_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_29_DBR, reg_itr0, itr0->tx_tcont_29_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_30_DBR, reg_itr0, itr0->tx_tcont_30_dbr);
    reg_itr0 = RU_FIELD_SET(0, HSP_TX_INT, ITR0, TX_TCONT_31_DBR, reg_itr0, itr0->tx_tcont_31_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ITR0, reg_itr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr0_get(hsp_tx_int_itr0 *itr0)
{
    uint32_t reg_itr0;

#ifdef VALIDATE_PARMS
    if(!itr0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR0, reg_itr0);

    itr0->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_0_DBR, reg_itr0);
    itr0->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_1_DBR, reg_itr0);
    itr0->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_2_DBR, reg_itr0);
    itr0->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_3_DBR, reg_itr0);
    itr0->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_4_DBR, reg_itr0);
    itr0->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_5_DBR, reg_itr0);
    itr0->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_6_DBR, reg_itr0);
    itr0->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_7_DBR, reg_itr0);
    itr0->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_8_DBR, reg_itr0);
    itr0->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_9_DBR, reg_itr0);
    itr0->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_10_DBR, reg_itr0);
    itr0->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_11_DBR, reg_itr0);
    itr0->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_12_DBR, reg_itr0);
    itr0->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_13_DBR, reg_itr0);
    itr0->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_14_DBR, reg_itr0);
    itr0->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_15_DBR, reg_itr0);
    itr0->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_16_DBR, reg_itr0);
    itr0->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_17_DBR, reg_itr0);
    itr0->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_18_DBR, reg_itr0);
    itr0->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_19_DBR, reg_itr0);
    itr0->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_20_DBR, reg_itr0);
    itr0->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_21_DBR, reg_itr0);
    itr0->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_22_DBR, reg_itr0);
    itr0->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_23_DBR, reg_itr0);
    itr0->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_24_DBR, reg_itr0);
    itr0->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_25_DBR, reg_itr0);
    itr0->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_26_DBR, reg_itr0);
    itr0->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_27_DBR, reg_itr0);
    itr0->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_28_DBR, reg_itr0);
    itr0->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_29_DBR, reg_itr0);
    itr0->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_30_DBR, reg_itr0);
    itr0->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR0, TX_TCONT_31_DBR, reg_itr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr1_set(const hsp_tx_int_isr1 *isr1)
{
    uint32_t reg_isr1=0;

#ifdef VALIDATE_PARMS
    if(!isr1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr1->tx_plm_0 >= _1BITS_MAX_VAL_) ||
       (isr1->tx_plm_1 >= _1BITS_MAX_VAL_) ||
       (isr1->tx_plm_2 >= _1BITS_MAX_VAL_) ||
       (isr1->crypto_oflw >= _1BITS_MAX_VAL_) ||
       (isr1->mic_crypto_oflw >= _1BITS_MAX_VAL_) ||
       (isr1->fe_data_overun >= _1BITS_MAX_VAL_) ||
       (isr1->pd_underun >= _1BITS_MAX_VAL_) ||
       (isr1->pd_overun >= _1BITS_MAX_VAL_) ||
       (isr1->af_err >= _1BITS_MAX_VAL_) ||
       (isr1->rog_dif >= _1BITS_MAX_VAL_) ||
       (isr1->rog_len >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_32_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_33_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_34_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_35_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_36_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_37_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_38_dbr >= _1BITS_MAX_VAL_) ||
       (isr1->tx_tcont_39_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_PLM_0, reg_isr1, isr1->tx_plm_0);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_PLM_1, reg_isr1, isr1->tx_plm_1);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_PLM_2, reg_isr1, isr1->tx_plm_2);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, CRYPTO_OFLW, reg_isr1, isr1->crypto_oflw);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, MIC_CRYPTO_OFLW, reg_isr1, isr1->mic_crypto_oflw);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, FE_DATA_OVERUN, reg_isr1, isr1->fe_data_overun);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, PD_UNDERUN, reg_isr1, isr1->pd_underun);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, PD_OVERUN, reg_isr1, isr1->pd_overun);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, AF_ERR, reg_isr1, isr1->af_err);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, ROG_DIF, reg_isr1, isr1->rog_dif);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, ROG_LEN, reg_isr1, isr1->rog_len);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_32_DBR, reg_isr1, isr1->tx_tcont_32_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_33_DBR, reg_isr1, isr1->tx_tcont_33_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_34_DBR, reg_isr1, isr1->tx_tcont_34_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_35_DBR, reg_isr1, isr1->tx_tcont_35_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_36_DBR, reg_isr1, isr1->tx_tcont_36_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_37_DBR, reg_isr1, isr1->tx_tcont_37_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_38_DBR, reg_isr1, isr1->tx_tcont_38_dbr);
    reg_isr1 = RU_FIELD_SET(0, HSP_TX_INT, ISR1, TX_TCONT_39_DBR, reg_isr1, isr1->tx_tcont_39_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ISR1, reg_isr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr1_get(hsp_tx_int_isr1 *isr1)
{
    uint32_t reg_isr1;

#ifdef VALIDATE_PARMS
    if(!isr1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR1, reg_isr1);

    isr1->tx_plm_0 = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_PLM_0, reg_isr1);
    isr1->tx_plm_1 = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_PLM_1, reg_isr1);
    isr1->tx_plm_2 = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_PLM_2, reg_isr1);
    isr1->crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ISR1, CRYPTO_OFLW, reg_isr1);
    isr1->mic_crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ISR1, MIC_CRYPTO_OFLW, reg_isr1);
    isr1->fe_data_overun = RU_FIELD_GET(0, HSP_TX_INT, ISR1, FE_DATA_OVERUN, reg_isr1);
    isr1->pd_underun = RU_FIELD_GET(0, HSP_TX_INT, ISR1, PD_UNDERUN, reg_isr1);
    isr1->pd_overun = RU_FIELD_GET(0, HSP_TX_INT, ISR1, PD_OVERUN, reg_isr1);
    isr1->af_err = RU_FIELD_GET(0, HSP_TX_INT, ISR1, AF_ERR, reg_isr1);
    isr1->rog_dif = RU_FIELD_GET(0, HSP_TX_INT, ISR1, ROG_DIF, reg_isr1);
    isr1->rog_len = RU_FIELD_GET(0, HSP_TX_INT, ISR1, ROG_LEN, reg_isr1);
    isr1->tx_tcont_32_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_32_DBR, reg_isr1);
    isr1->tx_tcont_33_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_33_DBR, reg_isr1);
    isr1->tx_tcont_34_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_34_DBR, reg_isr1);
    isr1->tx_tcont_35_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_35_DBR, reg_isr1);
    isr1->tx_tcont_36_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_36_DBR, reg_isr1);
    isr1->tx_tcont_37_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_37_DBR, reg_isr1);
    isr1->tx_tcont_38_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_38_DBR, reg_isr1);
    isr1->tx_tcont_39_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISR1, TX_TCONT_39_DBR, reg_isr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism1_get(hsp_tx_int_ism1 *ism1)
{
    uint32_t reg_ism1;

#ifdef VALIDATE_PARMS
    if(!ism1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM1, reg_ism1);

    ism1->tx_plm_0 = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_PLM_0, reg_ism1);
    ism1->tx_plm_1 = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_PLM_1, reg_ism1);
    ism1->tx_plm_2 = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_PLM_2, reg_ism1);
    ism1->crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ISM1, CRYPTO_OFLW, reg_ism1);
    ism1->mic_crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ISM1, MIC_CRYPTO_OFLW, reg_ism1);
    ism1->fe_data_overun = RU_FIELD_GET(0, HSP_TX_INT, ISM1, FE_DATA_OVERUN, reg_ism1);
    ism1->pd_underun = RU_FIELD_GET(0, HSP_TX_INT, ISM1, PD_UNDERUN, reg_ism1);
    ism1->pd_overun = RU_FIELD_GET(0, HSP_TX_INT, ISM1, PD_OVERUN, reg_ism1);
    ism1->af_err = RU_FIELD_GET(0, HSP_TX_INT, ISM1, AF_ERR, reg_ism1);
    ism1->rog_dif = RU_FIELD_GET(0, HSP_TX_INT, ISM1, ROG_DIF, reg_ism1);
    ism1->rog_len = RU_FIELD_GET(0, HSP_TX_INT, ISM1, ROG_LEN, reg_ism1);
    ism1->tx_tcont_32_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_32_DBR, reg_ism1);
    ism1->tx_tcont_33_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_33_DBR, reg_ism1);
    ism1->tx_tcont_34_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_34_DBR, reg_ism1);
    ism1->tx_tcont_35_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_35_DBR, reg_ism1);
    ism1->tx_tcont_36_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_36_DBR, reg_ism1);
    ism1->tx_tcont_37_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_37_DBR, reg_ism1);
    ism1->tx_tcont_38_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_38_DBR, reg_ism1);
    ism1->tx_tcont_39_dbr = RU_FIELD_GET(0, HSP_TX_INT, ISM1, TX_TCONT_39_DBR, reg_ism1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier1_set(const hsp_tx_int_ier1 *ier1)
{
    uint32_t reg_ier1=0;

#ifdef VALIDATE_PARMS
    if(!ier1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier1->tx_plm_0 >= _1BITS_MAX_VAL_) ||
       (ier1->tx_plm_1 >= _1BITS_MAX_VAL_) ||
       (ier1->tx_plm_2 >= _1BITS_MAX_VAL_) ||
       (ier1->crypto_oflw >= _1BITS_MAX_VAL_) ||
       (ier1->mic_crypto_oflw >= _1BITS_MAX_VAL_) ||
       (ier1->fe_data_overun >= _1BITS_MAX_VAL_) ||
       (ier1->pd_underun >= _1BITS_MAX_VAL_) ||
       (ier1->pd_overun >= _1BITS_MAX_VAL_) ||
       (ier1->af_err >= _1BITS_MAX_VAL_) ||
       (ier1->rog_dif >= _1BITS_MAX_VAL_) ||
       (ier1->rog_len >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_32_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_33_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_34_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_35_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_36_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_37_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_38_dbr >= _1BITS_MAX_VAL_) ||
       (ier1->tx_tcont_39_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_PLM_0, reg_ier1, ier1->tx_plm_0);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_PLM_1, reg_ier1, ier1->tx_plm_1);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_PLM_2, reg_ier1, ier1->tx_plm_2);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, CRYPTO_OFLW, reg_ier1, ier1->crypto_oflw);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, MIC_CRYPTO_OFLW, reg_ier1, ier1->mic_crypto_oflw);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, FE_DATA_OVERUN, reg_ier1, ier1->fe_data_overun);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, PD_UNDERUN, reg_ier1, ier1->pd_underun);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, PD_OVERUN, reg_ier1, ier1->pd_overun);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, AF_ERR, reg_ier1, ier1->af_err);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, ROG_DIF, reg_ier1, ier1->rog_dif);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, ROG_LEN, reg_ier1, ier1->rog_len);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_32_DBR, reg_ier1, ier1->tx_tcont_32_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_33_DBR, reg_ier1, ier1->tx_tcont_33_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_34_DBR, reg_ier1, ier1->tx_tcont_34_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_35_DBR, reg_ier1, ier1->tx_tcont_35_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_36_DBR, reg_ier1, ier1->tx_tcont_36_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_37_DBR, reg_ier1, ier1->tx_tcont_37_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_38_DBR, reg_ier1, ier1->tx_tcont_38_dbr);
    reg_ier1 = RU_FIELD_SET(0, HSP_TX_INT, IER1, TX_TCONT_39_DBR, reg_ier1, ier1->tx_tcont_39_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, IER1, reg_ier1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier1_get(hsp_tx_int_ier1 *ier1)
{
    uint32_t reg_ier1;

#ifdef VALIDATE_PARMS
    if(!ier1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER1, reg_ier1);

    ier1->tx_plm_0 = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_PLM_0, reg_ier1);
    ier1->tx_plm_1 = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_PLM_1, reg_ier1);
    ier1->tx_plm_2 = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_PLM_2, reg_ier1);
    ier1->crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, IER1, CRYPTO_OFLW, reg_ier1);
    ier1->mic_crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, IER1, MIC_CRYPTO_OFLW, reg_ier1);
    ier1->fe_data_overun = RU_FIELD_GET(0, HSP_TX_INT, IER1, FE_DATA_OVERUN, reg_ier1);
    ier1->pd_underun = RU_FIELD_GET(0, HSP_TX_INT, IER1, PD_UNDERUN, reg_ier1);
    ier1->pd_overun = RU_FIELD_GET(0, HSP_TX_INT, IER1, PD_OVERUN, reg_ier1);
    ier1->af_err = RU_FIELD_GET(0, HSP_TX_INT, IER1, AF_ERR, reg_ier1);
    ier1->rog_dif = RU_FIELD_GET(0, HSP_TX_INT, IER1, ROG_DIF, reg_ier1);
    ier1->rog_len = RU_FIELD_GET(0, HSP_TX_INT, IER1, ROG_LEN, reg_ier1);
    ier1->tx_tcont_32_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_32_DBR, reg_ier1);
    ier1->tx_tcont_33_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_33_DBR, reg_ier1);
    ier1->tx_tcont_34_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_34_DBR, reg_ier1);
    ier1->tx_tcont_35_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_35_DBR, reg_ier1);
    ier1->tx_tcont_36_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_36_DBR, reg_ier1);
    ier1->tx_tcont_37_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_37_DBR, reg_ier1);
    ier1->tx_tcont_38_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_38_DBR, reg_ier1);
    ier1->tx_tcont_39_dbr = RU_FIELD_GET(0, HSP_TX_INT, IER1, TX_TCONT_39_DBR, reg_ier1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr1_set(const hsp_tx_int_itr1 *itr1)
{
    uint32_t reg_itr1=0;

#ifdef VALIDATE_PARMS
    if(!itr1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr1->tx_plm_0 >= _1BITS_MAX_VAL_) ||
       (itr1->tx_plm_1 >= _1BITS_MAX_VAL_) ||
       (itr1->tx_plm_2 >= _1BITS_MAX_VAL_) ||
       (itr1->crypto_oflw >= _1BITS_MAX_VAL_) ||
       (itr1->mic_crypto_oflw >= _1BITS_MAX_VAL_) ||
       (itr1->fe_data_overun >= _1BITS_MAX_VAL_) ||
       (itr1->pd_underun >= _1BITS_MAX_VAL_) ||
       (itr1->pd_overun >= _1BITS_MAX_VAL_) ||
       (itr1->af_err >= _1BITS_MAX_VAL_) ||
       (itr1->rog_dif >= _1BITS_MAX_VAL_) ||
       (itr1->rog_len >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_32_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_33_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_34_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_35_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_36_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_37_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_38_dbr >= _1BITS_MAX_VAL_) ||
       (itr1->tx_tcont_39_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_PLM_0, reg_itr1, itr1->tx_plm_0);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_PLM_1, reg_itr1, itr1->tx_plm_1);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_PLM_2, reg_itr1, itr1->tx_plm_2);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, CRYPTO_OFLW, reg_itr1, itr1->crypto_oflw);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, MIC_CRYPTO_OFLW, reg_itr1, itr1->mic_crypto_oflw);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, FE_DATA_OVERUN, reg_itr1, itr1->fe_data_overun);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, PD_UNDERUN, reg_itr1, itr1->pd_underun);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, PD_OVERUN, reg_itr1, itr1->pd_overun);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, AF_ERR, reg_itr1, itr1->af_err);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, ROG_DIF, reg_itr1, itr1->rog_dif);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, ROG_LEN, reg_itr1, itr1->rog_len);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_32_DBR, reg_itr1, itr1->tx_tcont_32_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_33_DBR, reg_itr1, itr1->tx_tcont_33_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_34_DBR, reg_itr1, itr1->tx_tcont_34_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_35_DBR, reg_itr1, itr1->tx_tcont_35_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_36_DBR, reg_itr1, itr1->tx_tcont_36_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_37_DBR, reg_itr1, itr1->tx_tcont_37_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_38_DBR, reg_itr1, itr1->tx_tcont_38_dbr);
    reg_itr1 = RU_FIELD_SET(0, HSP_TX_INT, ITR1, TX_TCONT_39_DBR, reg_itr1, itr1->tx_tcont_39_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ITR1, reg_itr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr1_get(hsp_tx_int_itr1 *itr1)
{
    uint32_t reg_itr1;

#ifdef VALIDATE_PARMS
    if(!itr1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR1, reg_itr1);

    itr1->tx_plm_0 = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_PLM_0, reg_itr1);
    itr1->tx_plm_1 = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_PLM_1, reg_itr1);
    itr1->tx_plm_2 = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_PLM_2, reg_itr1);
    itr1->crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ITR1, CRYPTO_OFLW, reg_itr1);
    itr1->mic_crypto_oflw = RU_FIELD_GET(0, HSP_TX_INT, ITR1, MIC_CRYPTO_OFLW, reg_itr1);
    itr1->fe_data_overun = RU_FIELD_GET(0, HSP_TX_INT, ITR1, FE_DATA_OVERUN, reg_itr1);
    itr1->pd_underun = RU_FIELD_GET(0, HSP_TX_INT, ITR1, PD_UNDERUN, reg_itr1);
    itr1->pd_overun = RU_FIELD_GET(0, HSP_TX_INT, ITR1, PD_OVERUN, reg_itr1);
    itr1->af_err = RU_FIELD_GET(0, HSP_TX_INT, ITR1, AF_ERR, reg_itr1);
    itr1->rog_dif = RU_FIELD_GET(0, HSP_TX_INT, ITR1, ROG_DIF, reg_itr1);
    itr1->rog_len = RU_FIELD_GET(0, HSP_TX_INT, ITR1, ROG_LEN, reg_itr1);
    itr1->tx_tcont_32_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_32_DBR, reg_itr1);
    itr1->tx_tcont_33_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_33_DBR, reg_itr1);
    itr1->tx_tcont_34_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_34_DBR, reg_itr1);
    itr1->tx_tcont_35_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_35_DBR, reg_itr1);
    itr1->tx_tcont_36_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_36_DBR, reg_itr1);
    itr1->tx_tcont_37_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_37_DBR, reg_itr1);
    itr1->tx_tcont_38_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_38_DBR, reg_itr1);
    itr1->tx_tcont_39_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR1, TX_TCONT_39_DBR, reg_itr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr2_set(const hsp_tx_int_isr2 *isr2)
{
    uint32_t reg_isr2=0;

#ifdef VALIDATE_PARMS
    if(!isr2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr2->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr2->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_0_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_0_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_1_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_1_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_2_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_2_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_3_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_3_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_4_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_4_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_5_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_5_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_6_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_6_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_7_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_7_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_8_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_8_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_9_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_9_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_10_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_10_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_11_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_11_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_12_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_12_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_13_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_13_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_14_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_14_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_15_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_15_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_16_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_16_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_17_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_17_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_18_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_18_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_19_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_19_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_20_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_20_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_21_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_21_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_22_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_22_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_23_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_23_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_24_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_24_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_25_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_25_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_26_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_26_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_27_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_27_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_28_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_28_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_29_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_29_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_30_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_30_dbr_cnt_ovflw);
    reg_isr2 = RU_FIELD_SET(0, HSP_TX_INT, ISR2, TCONT_31_DBR_CNT_OVFLW, reg_isr2, isr2->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISR2, reg_isr2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr2_get(hsp_tx_int_isr2 *isr2)
{
    uint32_t reg_isr2;

#ifdef VALIDATE_PARMS
    if(!isr2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR2, reg_isr2);

    isr2->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_0_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_1_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_2_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_3_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_4_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_5_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_6_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_7_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_8_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_9_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_10_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_11_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_12_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_13_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_14_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_15_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_16_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_17_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_18_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_19_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_20_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_21_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_22_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_23_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_24_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_25_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_26_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_27_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_28_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_29_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_30_DBR_CNT_OVFLW, reg_isr2);
    isr2->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR2, TCONT_31_DBR_CNT_OVFLW, reg_isr2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism2_set(const hsp_tx_int_ism2 *ism2)
{
    uint32_t reg_ism2=0;

#ifdef VALIDATE_PARMS
    if(!ism2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ism2->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism2->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_0_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_0_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_1_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_1_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_2_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_2_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_3_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_3_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_4_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_4_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_5_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_5_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_6_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_6_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_7_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_7_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_8_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_8_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_9_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_9_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_10_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_10_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_11_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_11_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_12_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_12_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_13_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_13_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_14_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_14_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_15_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_15_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_16_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_16_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_17_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_17_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_18_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_18_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_19_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_19_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_20_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_20_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_21_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_21_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_22_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_22_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_23_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_23_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_24_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_24_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_25_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_25_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_26_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_26_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_27_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_27_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_28_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_28_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_29_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_29_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_30_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_30_dbr_cnt_ovflw);
    reg_ism2 = RU_FIELD_SET(0, HSP_TX_INT, ISM2, TCONT_31_DBR_CNT_OVFLW, reg_ism2, ism2->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISM2, reg_ism2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism2_get(hsp_tx_int_ism2 *ism2)
{
    uint32_t reg_ism2;

#ifdef VALIDATE_PARMS
    if(!ism2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM2, reg_ism2);

    ism2->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_0_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_1_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_2_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_3_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_4_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_5_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_6_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_7_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_8_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_9_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_10_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_11_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_12_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_13_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_14_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_15_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_16_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_17_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_18_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_19_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_20_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_21_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_22_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_23_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_24_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_25_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_26_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_27_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_28_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_29_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_30_DBR_CNT_OVFLW, reg_ism2);
    ism2->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM2, TCONT_31_DBR_CNT_OVFLW, reg_ism2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier2_set(const hsp_tx_int_ier2 *ier2)
{
    uint32_t reg_ier2=0;

#ifdef VALIDATE_PARMS
    if(!ier2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier2->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier2->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_0_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_0_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_1_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_1_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_2_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_2_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_3_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_3_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_4_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_4_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_5_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_5_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_6_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_6_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_7_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_7_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_8_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_8_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_9_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_9_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_10_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_10_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_11_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_11_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_12_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_12_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_13_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_13_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_14_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_14_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_15_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_15_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_16_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_16_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_17_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_17_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_18_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_18_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_19_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_19_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_20_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_20_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_21_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_21_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_22_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_22_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_23_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_23_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_24_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_24_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_25_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_25_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_26_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_26_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_27_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_27_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_28_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_28_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_29_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_29_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_30_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_30_dbr_cnt_ovflw);
    reg_ier2 = RU_FIELD_SET(0, HSP_TX_INT, IER2, TCONT_31_DBR_CNT_OVFLW, reg_ier2, ier2->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, IER2, reg_ier2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier2_get(hsp_tx_int_ier2 *ier2)
{
    uint32_t reg_ier2;

#ifdef VALIDATE_PARMS
    if(!ier2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER2, reg_ier2);

    ier2->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_0_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_1_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_2_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_3_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_4_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_5_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_6_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_7_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_8_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_9_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_10_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_11_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_12_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_13_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_14_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_15_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_16_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_17_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_18_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_19_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_20_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_21_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_22_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_23_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_24_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_25_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_26_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_27_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_28_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_29_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_30_DBR_CNT_OVFLW, reg_ier2);
    ier2->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER2, TCONT_31_DBR_CNT_OVFLW, reg_ier2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr2_set(const hsp_tx_int_itr2 *itr2)
{
    uint32_t reg_itr2=0;

#ifdef VALIDATE_PARMS
    if(!itr2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr2->tx_tcont_0_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_1_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_2_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_3_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_4_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_5_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_6_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_7_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_8_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_9_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_10_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_11_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_12_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_13_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_14_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_15_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_16_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_17_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_18_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_19_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_20_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_21_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_22_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_23_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_24_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_25_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_26_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_27_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_28_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_29_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_30_dbr >= _1BITS_MAX_VAL_) ||
       (itr2->tx_tcont_31_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_0_DBR, reg_itr2, itr2->tx_tcont_0_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_1_DBR, reg_itr2, itr2->tx_tcont_1_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_2_DBR, reg_itr2, itr2->tx_tcont_2_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_3_DBR, reg_itr2, itr2->tx_tcont_3_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_4_DBR, reg_itr2, itr2->tx_tcont_4_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_5_DBR, reg_itr2, itr2->tx_tcont_5_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_6_DBR, reg_itr2, itr2->tx_tcont_6_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_7_DBR, reg_itr2, itr2->tx_tcont_7_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_8_DBR, reg_itr2, itr2->tx_tcont_8_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_9_DBR, reg_itr2, itr2->tx_tcont_9_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_10_DBR, reg_itr2, itr2->tx_tcont_10_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_11_DBR, reg_itr2, itr2->tx_tcont_11_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_12_DBR, reg_itr2, itr2->tx_tcont_12_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_13_DBR, reg_itr2, itr2->tx_tcont_13_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_14_DBR, reg_itr2, itr2->tx_tcont_14_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_15_DBR, reg_itr2, itr2->tx_tcont_15_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_16_DBR, reg_itr2, itr2->tx_tcont_16_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_17_DBR, reg_itr2, itr2->tx_tcont_17_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_18_DBR, reg_itr2, itr2->tx_tcont_18_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_19_DBR, reg_itr2, itr2->tx_tcont_19_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_20_DBR, reg_itr2, itr2->tx_tcont_20_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_21_DBR, reg_itr2, itr2->tx_tcont_21_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_22_DBR, reg_itr2, itr2->tx_tcont_22_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_23_DBR, reg_itr2, itr2->tx_tcont_23_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_24_DBR, reg_itr2, itr2->tx_tcont_24_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_25_DBR, reg_itr2, itr2->tx_tcont_25_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_26_DBR, reg_itr2, itr2->tx_tcont_26_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_27_DBR, reg_itr2, itr2->tx_tcont_27_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_28_DBR, reg_itr2, itr2->tx_tcont_28_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_29_DBR, reg_itr2, itr2->tx_tcont_29_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_30_DBR, reg_itr2, itr2->tx_tcont_30_dbr);
    reg_itr2 = RU_FIELD_SET(0, HSP_TX_INT, ITR2, TX_TCONT_31_DBR, reg_itr2, itr2->tx_tcont_31_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ITR2, reg_itr2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr2_get(hsp_tx_int_itr2 *itr2)
{
    uint32_t reg_itr2;

#ifdef VALIDATE_PARMS
    if(!itr2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR2, reg_itr2);

    itr2->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_0_DBR, reg_itr2);
    itr2->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_1_DBR, reg_itr2);
    itr2->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_2_DBR, reg_itr2);
    itr2->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_3_DBR, reg_itr2);
    itr2->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_4_DBR, reg_itr2);
    itr2->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_5_DBR, reg_itr2);
    itr2->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_6_DBR, reg_itr2);
    itr2->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_7_DBR, reg_itr2);
    itr2->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_8_DBR, reg_itr2);
    itr2->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_9_DBR, reg_itr2);
    itr2->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_10_DBR, reg_itr2);
    itr2->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_11_DBR, reg_itr2);
    itr2->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_12_DBR, reg_itr2);
    itr2->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_13_DBR, reg_itr2);
    itr2->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_14_DBR, reg_itr2);
    itr2->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_15_DBR, reg_itr2);
    itr2->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_16_DBR, reg_itr2);
    itr2->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_17_DBR, reg_itr2);
    itr2->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_18_DBR, reg_itr2);
    itr2->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_19_DBR, reg_itr2);
    itr2->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_20_DBR, reg_itr2);
    itr2->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_21_DBR, reg_itr2);
    itr2->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_22_DBR, reg_itr2);
    itr2->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_23_DBR, reg_itr2);
    itr2->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_24_DBR, reg_itr2);
    itr2->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_25_DBR, reg_itr2);
    itr2->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_26_DBR, reg_itr2);
    itr2->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_27_DBR, reg_itr2);
    itr2->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_28_DBR, reg_itr2);
    itr2->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_29_DBR, reg_itr2);
    itr2->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_30_DBR, reg_itr2);
    itr2->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR2, TX_TCONT_31_DBR, reg_itr2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr3_set(const hsp_tx_int_isr3 *isr3)
{
    uint32_t reg_isr3=0;

#ifdef VALIDATE_PARMS
    if(!isr3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr3->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr3->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_32_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_32_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_33_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_33_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_34_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_34_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_35_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_35_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_36_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_36_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_37_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_37_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_38_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_38_dbr_cnt_ovflw);
    reg_isr3 = RU_FIELD_SET(0, HSP_TX_INT, ISR3, TCONT_39_DBR_CNT_OVFLW, reg_isr3, isr3->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISR3, reg_isr3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr3_get(hsp_tx_int_isr3 *isr3)
{
    uint32_t reg_isr3;

#ifdef VALIDATE_PARMS
    if(!isr3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR3, reg_isr3);

    isr3->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_32_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_33_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_34_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_35_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_36_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_37_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_38_DBR_CNT_OVFLW, reg_isr3);
    isr3->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR3, TCONT_39_DBR_CNT_OVFLW, reg_isr3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism3_set(const hsp_tx_int_ism3 *ism3)
{
    uint32_t reg_ism3=0;

#ifdef VALIDATE_PARMS
    if(!ism3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ism3->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism3->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_32_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_32_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_33_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_33_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_34_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_34_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_35_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_35_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_36_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_36_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_37_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_37_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_38_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_38_dbr_cnt_ovflw);
    reg_ism3 = RU_FIELD_SET(0, HSP_TX_INT, ISM3, TCONT_39_DBR_CNT_OVFLW, reg_ism3, ism3->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISM3, reg_ism3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism3_get(hsp_tx_int_ism3 *ism3)
{
    uint32_t reg_ism3;

#ifdef VALIDATE_PARMS
    if(!ism3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM3, reg_ism3);

    ism3->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_32_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_33_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_34_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_35_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_36_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_37_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_38_DBR_CNT_OVFLW, reg_ism3);
    ism3->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM3, TCONT_39_DBR_CNT_OVFLW, reg_ism3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier3_set(const hsp_tx_int_ier3 *ier3)
{
    uint32_t reg_ier3=0;

#ifdef VALIDATE_PARMS
    if(!ier3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier3->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier3->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_32_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_32_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_33_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_33_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_34_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_34_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_35_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_35_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_36_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_36_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_37_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_37_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_38_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_38_dbr_cnt_ovflw);
    reg_ier3 = RU_FIELD_SET(0, HSP_TX_INT, IER3, TCONT_39_DBR_CNT_OVFLW, reg_ier3, ier3->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, IER3, reg_ier3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier3_get(hsp_tx_int_ier3 *ier3)
{
    uint32_t reg_ier3;

#ifdef VALIDATE_PARMS
    if(!ier3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER3, reg_ier3);

    ier3->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_32_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_33_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_34_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_35_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_36_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_37_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_38_DBR_CNT_OVFLW, reg_ier3);
    ier3->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER3, TCONT_39_DBR_CNT_OVFLW, reg_ier3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr3_set(const hsp_tx_int_itr3 *itr3)
{
    uint32_t reg_itr3=0;

#ifdef VALIDATE_PARMS
    if(!itr3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr3->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr3->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_32_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_32_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_33_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_33_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_34_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_34_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_35_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_35_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_36_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_36_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_37_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_37_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_38_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_38_dbr_cnt_ovflw);
    reg_itr3 = RU_FIELD_SET(0, HSP_TX_INT, ITR3, TCONT_39_DBR_CNT_OVFLW, reg_itr3, itr3->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ITR3, reg_itr3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr3_get(hsp_tx_int_itr3 *itr3)
{
    uint32_t reg_itr3;

#ifdef VALIDATE_PARMS
    if(!itr3)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR3, reg_itr3);

    itr3->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_32_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_33_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_34_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_35_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_36_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_37_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_38_DBR_CNT_OVFLW, reg_itr3);
    itr3->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR3, TCONT_39_DBR_CNT_OVFLW, reg_itr3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr4_set(const hsp_tx_int_isr4 *isr4)
{
    uint32_t reg_isr4=0;

#ifdef VALIDATE_PARMS
    if(!isr4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr4->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr4->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_0_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_0_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_1_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_1_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_2_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_2_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_3_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_3_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_4_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_4_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_5_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_5_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_6_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_6_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_7_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_7_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_8_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_8_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_9_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_9_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_10_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_10_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_11_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_11_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_12_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_12_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_13_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_13_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_14_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_14_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_15_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_15_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_16_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_16_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_17_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_17_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_18_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_18_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_19_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_19_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_20_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_20_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_21_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_21_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_22_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_22_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_23_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_23_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_24_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_24_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_25_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_25_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_26_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_26_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_27_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_27_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_28_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_28_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_29_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_29_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_30_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_30_dbr_cnt_ovflw);
    reg_isr4 = RU_FIELD_SET(0, HSP_TX_INT, ISR4, TCONT_31_DBR_CNT_OVFLW, reg_isr4, isr4->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISR4, reg_isr4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr4_get(hsp_tx_int_isr4 *isr4)
{
    uint32_t reg_isr4;

#ifdef VALIDATE_PARMS
    if(!isr4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR4, reg_isr4);

    isr4->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_0_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_1_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_2_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_3_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_4_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_5_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_6_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_7_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_8_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_9_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_10_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_11_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_12_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_13_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_14_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_15_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_16_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_17_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_18_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_19_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_20_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_21_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_22_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_23_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_24_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_25_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_26_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_27_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_28_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_29_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_30_DBR_CNT_OVFLW, reg_isr4);
    isr4->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR4, TCONT_31_DBR_CNT_OVFLW, reg_isr4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism4_set(const hsp_tx_int_ism4 *ism4)
{
    uint32_t reg_ism4=0;

#ifdef VALIDATE_PARMS
    if(!ism4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ism4->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism4->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_0_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_0_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_1_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_1_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_2_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_2_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_3_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_3_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_4_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_4_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_5_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_5_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_6_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_6_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_7_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_7_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_8_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_8_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_9_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_9_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_10_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_10_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_11_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_11_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_12_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_12_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_13_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_13_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_14_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_14_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_15_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_15_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_16_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_16_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_17_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_17_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_18_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_18_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_19_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_19_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_20_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_20_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_21_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_21_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_22_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_22_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_23_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_23_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_24_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_24_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_25_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_25_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_26_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_26_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_27_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_27_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_28_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_28_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_29_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_29_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_30_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_30_dbr_cnt_ovflw);
    reg_ism4 = RU_FIELD_SET(0, HSP_TX_INT, ISM4, TCONT_31_DBR_CNT_OVFLW, reg_ism4, ism4->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISM4, reg_ism4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism4_get(hsp_tx_int_ism4 *ism4)
{
    uint32_t reg_ism4;

#ifdef VALIDATE_PARMS
    if(!ism4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM4, reg_ism4);

    ism4->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_0_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_1_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_2_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_3_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_4_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_5_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_6_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_7_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_8_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_9_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_10_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_11_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_12_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_13_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_14_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_15_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_16_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_17_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_18_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_19_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_20_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_21_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_22_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_23_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_24_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_25_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_26_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_27_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_28_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_29_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_30_DBR_CNT_OVFLW, reg_ism4);
    ism4->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM4, TCONT_31_DBR_CNT_OVFLW, reg_ism4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier4_set(const hsp_tx_int_ier4 *ier4)
{
    uint32_t reg_ier4=0;

#ifdef VALIDATE_PARMS
    if(!ier4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier4->tcont_0_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_1_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_2_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_3_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_4_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_5_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_6_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_7_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_8_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_9_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_10_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_11_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_12_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_13_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_14_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_15_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_16_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_17_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_18_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_19_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_20_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_21_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_22_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_23_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_24_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_25_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_26_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_27_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_28_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_29_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_30_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier4->tcont_31_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_0_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_0_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_1_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_1_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_2_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_2_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_3_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_3_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_4_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_4_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_5_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_5_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_6_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_6_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_7_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_7_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_8_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_8_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_9_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_9_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_10_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_10_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_11_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_11_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_12_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_12_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_13_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_13_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_14_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_14_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_15_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_15_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_16_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_16_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_17_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_17_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_18_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_18_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_19_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_19_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_20_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_20_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_21_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_21_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_22_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_22_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_23_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_23_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_24_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_24_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_25_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_25_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_26_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_26_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_27_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_27_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_28_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_28_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_29_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_29_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_30_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_30_dbr_cnt_ovflw);
    reg_ier4 = RU_FIELD_SET(0, HSP_TX_INT, IER4, TCONT_31_DBR_CNT_OVFLW, reg_ier4, ier4->tcont_31_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, IER4, reg_ier4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier4_get(hsp_tx_int_ier4 *ier4)
{
    uint32_t reg_ier4;

#ifdef VALIDATE_PARMS
    if(!ier4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER4, reg_ier4);

    ier4->tcont_0_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_0_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_1_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_1_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_2_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_2_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_3_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_3_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_4_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_4_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_5_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_5_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_6_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_6_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_7_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_7_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_8_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_8_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_9_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_9_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_10_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_10_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_11_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_11_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_12_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_12_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_13_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_13_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_14_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_14_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_15_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_15_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_16_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_16_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_17_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_17_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_18_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_18_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_19_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_19_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_20_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_20_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_21_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_21_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_22_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_22_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_23_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_23_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_24_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_24_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_25_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_25_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_26_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_26_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_27_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_27_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_28_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_28_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_29_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_29_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_30_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_30_DBR_CNT_OVFLW, reg_ier4);
    ier4->tcont_31_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER4, TCONT_31_DBR_CNT_OVFLW, reg_ier4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr4_set(const hsp_tx_int_itr4 *itr4)
{
    uint32_t reg_itr4=0;

#ifdef VALIDATE_PARMS
    if(!itr4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr4->tx_tcont_0_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_1_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_2_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_3_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_4_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_5_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_6_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_7_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_8_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_9_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_10_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_11_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_12_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_13_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_14_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_15_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_16_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_17_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_18_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_19_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_20_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_21_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_22_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_23_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_24_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_25_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_26_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_27_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_28_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_29_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_30_dbr >= _1BITS_MAX_VAL_) ||
       (itr4->tx_tcont_31_dbr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_0_DBR, reg_itr4, itr4->tx_tcont_0_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_1_DBR, reg_itr4, itr4->tx_tcont_1_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_2_DBR, reg_itr4, itr4->tx_tcont_2_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_3_DBR, reg_itr4, itr4->tx_tcont_3_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_4_DBR, reg_itr4, itr4->tx_tcont_4_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_5_DBR, reg_itr4, itr4->tx_tcont_5_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_6_DBR, reg_itr4, itr4->tx_tcont_6_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_7_DBR, reg_itr4, itr4->tx_tcont_7_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_8_DBR, reg_itr4, itr4->tx_tcont_8_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_9_DBR, reg_itr4, itr4->tx_tcont_9_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_10_DBR, reg_itr4, itr4->tx_tcont_10_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_11_DBR, reg_itr4, itr4->tx_tcont_11_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_12_DBR, reg_itr4, itr4->tx_tcont_12_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_13_DBR, reg_itr4, itr4->tx_tcont_13_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_14_DBR, reg_itr4, itr4->tx_tcont_14_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_15_DBR, reg_itr4, itr4->tx_tcont_15_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_16_DBR, reg_itr4, itr4->tx_tcont_16_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_17_DBR, reg_itr4, itr4->tx_tcont_17_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_18_DBR, reg_itr4, itr4->tx_tcont_18_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_19_DBR, reg_itr4, itr4->tx_tcont_19_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_20_DBR, reg_itr4, itr4->tx_tcont_20_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_21_DBR, reg_itr4, itr4->tx_tcont_21_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_22_DBR, reg_itr4, itr4->tx_tcont_22_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_23_DBR, reg_itr4, itr4->tx_tcont_23_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_24_DBR, reg_itr4, itr4->tx_tcont_24_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_25_DBR, reg_itr4, itr4->tx_tcont_25_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_26_DBR, reg_itr4, itr4->tx_tcont_26_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_27_DBR, reg_itr4, itr4->tx_tcont_27_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_28_DBR, reg_itr4, itr4->tx_tcont_28_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_29_DBR, reg_itr4, itr4->tx_tcont_29_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_30_DBR, reg_itr4, itr4->tx_tcont_30_dbr);
    reg_itr4 = RU_FIELD_SET(0, HSP_TX_INT, ITR4, TX_TCONT_31_DBR, reg_itr4, itr4->tx_tcont_31_dbr);

    RU_REG_WRITE(0, HSP_TX_INT, ITR4, reg_itr4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr4_get(hsp_tx_int_itr4 *itr4)
{
    uint32_t reg_itr4;

#ifdef VALIDATE_PARMS
    if(!itr4)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR4, reg_itr4);

    itr4->tx_tcont_0_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_0_DBR, reg_itr4);
    itr4->tx_tcont_1_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_1_DBR, reg_itr4);
    itr4->tx_tcont_2_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_2_DBR, reg_itr4);
    itr4->tx_tcont_3_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_3_DBR, reg_itr4);
    itr4->tx_tcont_4_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_4_DBR, reg_itr4);
    itr4->tx_tcont_5_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_5_DBR, reg_itr4);
    itr4->tx_tcont_6_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_6_DBR, reg_itr4);
    itr4->tx_tcont_7_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_7_DBR, reg_itr4);
    itr4->tx_tcont_8_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_8_DBR, reg_itr4);
    itr4->tx_tcont_9_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_9_DBR, reg_itr4);
    itr4->tx_tcont_10_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_10_DBR, reg_itr4);
    itr4->tx_tcont_11_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_11_DBR, reg_itr4);
    itr4->tx_tcont_12_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_12_DBR, reg_itr4);
    itr4->tx_tcont_13_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_13_DBR, reg_itr4);
    itr4->tx_tcont_14_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_14_DBR, reg_itr4);
    itr4->tx_tcont_15_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_15_DBR, reg_itr4);
    itr4->tx_tcont_16_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_16_DBR, reg_itr4);
    itr4->tx_tcont_17_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_17_DBR, reg_itr4);
    itr4->tx_tcont_18_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_18_DBR, reg_itr4);
    itr4->tx_tcont_19_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_19_DBR, reg_itr4);
    itr4->tx_tcont_20_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_20_DBR, reg_itr4);
    itr4->tx_tcont_21_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_21_DBR, reg_itr4);
    itr4->tx_tcont_22_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_22_DBR, reg_itr4);
    itr4->tx_tcont_23_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_23_DBR, reg_itr4);
    itr4->tx_tcont_24_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_24_DBR, reg_itr4);
    itr4->tx_tcont_25_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_25_DBR, reg_itr4);
    itr4->tx_tcont_26_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_26_DBR, reg_itr4);
    itr4->tx_tcont_27_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_27_DBR, reg_itr4);
    itr4->tx_tcont_28_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_28_DBR, reg_itr4);
    itr4->tx_tcont_29_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_29_DBR, reg_itr4);
    itr4->tx_tcont_30_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_30_DBR, reg_itr4);
    itr4->tx_tcont_31_dbr = RU_FIELD_GET(0, HSP_TX_INT, ITR4, TX_TCONT_31_DBR, reg_itr4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr5_set(const hsp_tx_int_isr5 *isr5)
{
    uint32_t reg_isr5=0;

#ifdef VALIDATE_PARMS
    if(!isr5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr5->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (isr5->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_32_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_32_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_33_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_33_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_34_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_34_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_35_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_35_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_36_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_36_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_37_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_37_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_38_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_38_dbr_cnt_ovflw);
    reg_isr5 = RU_FIELD_SET(0, HSP_TX_INT, ISR5, TCONT_39_DBR_CNT_OVFLW, reg_isr5, isr5->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISR5, reg_isr5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_isr5_get(hsp_tx_int_isr5 *isr5)
{
    uint32_t reg_isr5;

#ifdef VALIDATE_PARMS
    if(!isr5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISR5, reg_isr5);

    isr5->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_32_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_33_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_34_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_35_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_36_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_37_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_38_DBR_CNT_OVFLW, reg_isr5);
    isr5->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISR5, TCONT_39_DBR_CNT_OVFLW, reg_isr5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism5_set(const hsp_tx_int_ism5 *ism5)
{
    uint32_t reg_ism5=0;

#ifdef VALIDATE_PARMS
    if(!ism5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ism5->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ism5->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_32_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_32_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_33_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_33_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_34_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_34_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_35_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_35_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_36_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_36_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_37_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_37_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_38_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_38_dbr_cnt_ovflw);
    reg_ism5 = RU_FIELD_SET(0, HSP_TX_INT, ISM5, TCONT_39_DBR_CNT_OVFLW, reg_ism5, ism5->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ISM5, reg_ism5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ism5_get(hsp_tx_int_ism5 *ism5)
{
    uint32_t reg_ism5;

#ifdef VALIDATE_PARMS
    if(!ism5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ISM5, reg_ism5);

    ism5->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_32_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_33_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_34_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_35_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_36_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_37_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_38_DBR_CNT_OVFLW, reg_ism5);
    ism5->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ISM5, TCONT_39_DBR_CNT_OVFLW, reg_ism5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier5_set(const hsp_tx_int_ier5 *ier5)
{
    uint32_t reg_ier5=0;

#ifdef VALIDATE_PARMS
    if(!ier5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier5->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (ier5->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_32_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_32_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_33_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_33_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_34_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_34_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_35_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_35_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_36_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_36_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_37_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_37_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_38_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_38_dbr_cnt_ovflw);
    reg_ier5 = RU_FIELD_SET(0, HSP_TX_INT, IER5, TCONT_39_DBR_CNT_OVFLW, reg_ier5, ier5->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, IER5, reg_ier5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_ier5_get(hsp_tx_int_ier5 *ier5)
{
    uint32_t reg_ier5;

#ifdef VALIDATE_PARMS
    if(!ier5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, IER5, reg_ier5);

    ier5->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_32_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_33_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_34_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_35_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_36_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_37_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_38_DBR_CNT_OVFLW, reg_ier5);
    ier5->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, IER5, TCONT_39_DBR_CNT_OVFLW, reg_ier5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr5_set(const hsp_tx_int_itr5 *itr5)
{
    uint32_t reg_itr5=0;

#ifdef VALIDATE_PARMS
    if(!itr5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr5->tcont_32_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_33_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_34_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_35_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_36_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_37_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_38_dbr_cnt_ovflw >= _1BITS_MAX_VAL_) ||
       (itr5->tcont_39_dbr_cnt_ovflw >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_32_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_32_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_33_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_33_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_34_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_34_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_35_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_35_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_36_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_36_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_37_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_37_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_38_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_38_dbr_cnt_ovflw);
    reg_itr5 = RU_FIELD_SET(0, HSP_TX_INT, ITR5, TCONT_39_DBR_CNT_OVFLW, reg_itr5, itr5->tcont_39_dbr_cnt_ovflw);

    RU_REG_WRITE(0, HSP_TX_INT, ITR5, reg_itr5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_int_itr5_get(hsp_tx_int_itr5 *itr5)
{
    uint32_t reg_itr5;

#ifdef VALIDATE_PARMS
    if(!itr5)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_INT, ITR5, reg_itr5);

    itr5->tcont_32_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_32_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_33_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_33_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_34_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_34_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_35_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_35_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_36_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_36_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_37_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_37_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_38_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_38_DBR_CNT_OVFLW, reg_itr5);
    itr5->tcont_39_dbr_cnt_ovflw = RU_FIELD_GET(0, HSP_TX_INT, ITR5, TCONT_39_DBR_CNT_OVFLW, reg_itr5);

    return BDMF_ERR_OK;
}

