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
#include "hsp_tx_profile_25g.h"

bdmf_error_t ag_drv_hsp_tx_profile_25g_profile_ctrl_set(uint32_t profile_ctrl_table, const hsp_tx_profile_25g_profile_ctrl *profile_ctrl)
{
    uint32_t reg_profile_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!profile_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((profile_ctrl_table >= 4) ||
       (profile_ctrl->delimiter_len >= _4BITS_MAX_VAL_) ||
       (profile_ctrl->preamble_len >= _4BITS_MAX_VAL_) ||
       (profile_ctrl->n_psbu >= _3BITS_MAX_VAL_) ||
       (profile_ctrl->fec_ind >= _1BITS_MAX_VAL_) ||
       (profile_ctrl->preamble_total_len >= _11BITS_MAX_VAL_) ||
       (profile_ctrl->prof_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, DELIMITER_LEN, reg_profile_ctrl, profile_ctrl->delimiter_len);
    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PREAMBLE_LEN, reg_profile_ctrl, profile_ctrl->preamble_len);
    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, N_PSBU, reg_profile_ctrl, profile_ctrl->n_psbu);
    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, FEC_IND, reg_profile_ctrl, profile_ctrl->fec_ind);
    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PREAMBLE_TOTAL_LEN, reg_profile_ctrl, profile_ctrl->preamble_total_len);
    reg_profile_ctrl = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PROF_EN, reg_profile_ctrl, profile_ctrl->prof_en);

    RU_REG_RAM_WRITE(0, profile_ctrl_table, HSP_TX_PROFILE_25G, PROFILE_CTRL, reg_profile_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_profile_ctrl_get(uint32_t profile_ctrl_table, hsp_tx_profile_25g_profile_ctrl *profile_ctrl)
{
    uint32_t reg_profile_ctrl;

#ifdef VALIDATE_PARMS
    if(!profile_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((profile_ctrl_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, profile_ctrl_table, HSP_TX_PROFILE_25G, PROFILE_CTRL, reg_profile_ctrl);

    profile_ctrl->delimiter_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, DELIMITER_LEN, reg_profile_ctrl);
    profile_ctrl->preamble_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PREAMBLE_LEN, reg_profile_ctrl);
    profile_ctrl->n_psbu = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, N_PSBU, reg_profile_ctrl);
    profile_ctrl->fec_ind = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, FEC_IND, reg_profile_ctrl);
    profile_ctrl->preamble_total_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PREAMBLE_TOTAL_LEN, reg_profile_ctrl);
    profile_ctrl->prof_en = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PROFILE_CTRL, PROF_EN, reg_profile_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_0_set(uint32_t preamble_0_table, uint32_t value)
{
    uint32_t reg_preamble_0=0;

#ifdef VALIDATE_PARMS
    if((preamble_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_0, VALUE, reg_preamble_0, value);

    RU_REG_RAM_WRITE(0, preamble_0_table, HSP_TX_PROFILE_25G, PREAMBLE_0, reg_preamble_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_0_get(uint32_t preamble_0_table, uint32_t *value)
{
    uint32_t reg_preamble_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_0_table, HSP_TX_PROFILE_25G, PREAMBLE_0, reg_preamble_0);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_0, VALUE, reg_preamble_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_1_set(uint32_t preamble_1_table, uint32_t value)
{
    uint32_t reg_preamble_1=0;

#ifdef VALIDATE_PARMS
    if((preamble_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_1, VALUE, reg_preamble_1, value);

    RU_REG_RAM_WRITE(0, preamble_1_table, HSP_TX_PROFILE_25G, PREAMBLE_1, reg_preamble_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_1_get(uint32_t preamble_1_table, uint32_t *value)
{
    uint32_t reg_preamble_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_1_table, HSP_TX_PROFILE_25G, PREAMBLE_1, reg_preamble_1);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_1, VALUE, reg_preamble_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_2_set(uint32_t preamble_2_table, uint32_t value)
{
    uint32_t reg_preamble_2=0;

#ifdef VALIDATE_PARMS
    if((preamble_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_2, VALUE, reg_preamble_2, value);

    RU_REG_RAM_WRITE(0, preamble_2_table, HSP_TX_PROFILE_25G, PREAMBLE_2, reg_preamble_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_2_get(uint32_t preamble_2_table, uint32_t *value)
{
    uint32_t reg_preamble_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_2_table, HSP_TX_PROFILE_25G, PREAMBLE_2, reg_preamble_2);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_2, VALUE, reg_preamble_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_3_set(uint32_t preamble_3_table, uint32_t value)
{
    uint32_t reg_preamble_3=0;

#ifdef VALIDATE_PARMS
    if((preamble_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_3, VALUE, reg_preamble_3, value);

    RU_REG_RAM_WRITE(0, preamble_3_table, HSP_TX_PROFILE_25G, PREAMBLE_3, reg_preamble_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_3_get(uint32_t preamble_3_table, uint32_t *value)
{
    uint32_t reg_preamble_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_3_table, HSP_TX_PROFILE_25G, PREAMBLE_3, reg_preamble_3);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_3, VALUE, reg_preamble_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_4_set(uint32_t preamble_4_table, uint32_t value)
{
    uint32_t reg_preamble_4=0;

#ifdef VALIDATE_PARMS
    if((preamble_4_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_4 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_4, VALUE, reg_preamble_4, value);

    RU_REG_RAM_WRITE(0, preamble_4_table, HSP_TX_PROFILE_25G, PREAMBLE_4, reg_preamble_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_4_get(uint32_t preamble_4_table, uint32_t *value)
{
    uint32_t reg_preamble_4;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_4_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_4_table, HSP_TX_PROFILE_25G, PREAMBLE_4, reg_preamble_4);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_4, VALUE, reg_preamble_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_5_set(uint32_t preamble_5_table, uint32_t value)
{
    uint32_t reg_preamble_5=0;

#ifdef VALIDATE_PARMS
    if((preamble_5_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_5 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_5, VALUE, reg_preamble_5, value);

    RU_REG_RAM_WRITE(0, preamble_5_table, HSP_TX_PROFILE_25G, PREAMBLE_5, reg_preamble_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_5_get(uint32_t preamble_5_table, uint32_t *value)
{
    uint32_t reg_preamble_5;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_5_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_5_table, HSP_TX_PROFILE_25G, PREAMBLE_5, reg_preamble_5);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_5, VALUE, reg_preamble_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_6_set(uint32_t preamble_6_table, uint32_t value)
{
    uint32_t reg_preamble_6=0;

#ifdef VALIDATE_PARMS
    if((preamble_6_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_6 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_6, VALUE, reg_preamble_6, value);

    RU_REG_RAM_WRITE(0, preamble_6_table, HSP_TX_PROFILE_25G, PREAMBLE_6, reg_preamble_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_6_get(uint32_t preamble_6_table, uint32_t *value)
{
    uint32_t reg_preamble_6;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_6_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_6_table, HSP_TX_PROFILE_25G, PREAMBLE_6, reg_preamble_6);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_6, VALUE, reg_preamble_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_7_set(uint32_t preamble_7_table, uint32_t value)
{
    uint32_t reg_preamble_7=0;

#ifdef VALIDATE_PARMS
    if((preamble_7_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_preamble_7 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PREAMBLE_7, VALUE, reg_preamble_7, value);

    RU_REG_RAM_WRITE(0, preamble_7_table, HSP_TX_PROFILE_25G, PREAMBLE_7, reg_preamble_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_7_get(uint32_t preamble_7_table, uint32_t *value)
{
    uint32_t reg_preamble_7;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((preamble_7_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, preamble_7_table, HSP_TX_PROFILE_25G, PREAMBLE_7, reg_preamble_7);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PREAMBLE_7, VALUE, reg_preamble_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_0_set(uint32_t delimiter_0_table, uint32_t value)
{
    uint32_t reg_delimiter_0=0;

#ifdef VALIDATE_PARMS
    if((delimiter_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_0, VALUE, reg_delimiter_0, value);

    RU_REG_RAM_WRITE(0, delimiter_0_table, HSP_TX_PROFILE_25G, DELIMITER_0, reg_delimiter_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_0_get(uint32_t delimiter_0_table, uint32_t *value)
{
    uint32_t reg_delimiter_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_0_table, HSP_TX_PROFILE_25G, DELIMITER_0, reg_delimiter_0);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_0, VALUE, reg_delimiter_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_1_set(uint32_t delimiter_1_table, uint32_t value)
{
    uint32_t reg_delimiter_1=0;

#ifdef VALIDATE_PARMS
    if((delimiter_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_1, VALUE, reg_delimiter_1, value);

    RU_REG_RAM_WRITE(0, delimiter_1_table, HSP_TX_PROFILE_25G, DELIMITER_1, reg_delimiter_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_1_get(uint32_t delimiter_1_table, uint32_t *value)
{
    uint32_t reg_delimiter_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_1_table, HSP_TX_PROFILE_25G, DELIMITER_1, reg_delimiter_1);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_1, VALUE, reg_delimiter_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_2_set(uint32_t delimiter_2_table, uint32_t value)
{
    uint32_t reg_delimiter_2=0;

#ifdef VALIDATE_PARMS
    if((delimiter_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_2, VALUE, reg_delimiter_2, value);

    RU_REG_RAM_WRITE(0, delimiter_2_table, HSP_TX_PROFILE_25G, DELIMITER_2, reg_delimiter_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_2_get(uint32_t delimiter_2_table, uint32_t *value)
{
    uint32_t reg_delimiter_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_2_table, HSP_TX_PROFILE_25G, DELIMITER_2, reg_delimiter_2);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_2, VALUE, reg_delimiter_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_3_set(uint32_t delimiter_3_table, uint32_t value)
{
    uint32_t reg_delimiter_3=0;

#ifdef VALIDATE_PARMS
    if((delimiter_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_3, VALUE, reg_delimiter_3, value);

    RU_REG_RAM_WRITE(0, delimiter_3_table, HSP_TX_PROFILE_25G, DELIMITER_3, reg_delimiter_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_3_get(uint32_t delimiter_3_table, uint32_t *value)
{
    uint32_t reg_delimiter_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_3_table, HSP_TX_PROFILE_25G, DELIMITER_3, reg_delimiter_3);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_3, VALUE, reg_delimiter_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_4_set(uint32_t delimiter_4_table, uint32_t value)
{
    uint32_t reg_delimiter_4=0;

#ifdef VALIDATE_PARMS
    if((delimiter_4_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_4 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_4, VALUE, reg_delimiter_4, value);

    RU_REG_RAM_WRITE(0, delimiter_4_table, HSP_TX_PROFILE_25G, DELIMITER_4, reg_delimiter_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_4_get(uint32_t delimiter_4_table, uint32_t *value)
{
    uint32_t reg_delimiter_4;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_4_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_4_table, HSP_TX_PROFILE_25G, DELIMITER_4, reg_delimiter_4);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_4, VALUE, reg_delimiter_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_5_set(uint32_t delimiter_5_table, uint32_t value)
{
    uint32_t reg_delimiter_5=0;

#ifdef VALIDATE_PARMS
    if((delimiter_5_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_5 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_5, VALUE, reg_delimiter_5, value);

    RU_REG_RAM_WRITE(0, delimiter_5_table, HSP_TX_PROFILE_25G, DELIMITER_5, reg_delimiter_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_5_get(uint32_t delimiter_5_table, uint32_t *value)
{
    uint32_t reg_delimiter_5;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_5_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_5_table, HSP_TX_PROFILE_25G, DELIMITER_5, reg_delimiter_5);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_5, VALUE, reg_delimiter_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_6_set(uint32_t delimiter_6_table, uint32_t value)
{
    uint32_t reg_delimiter_6=0;

#ifdef VALIDATE_PARMS
    if((delimiter_6_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_6 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_6, VALUE, reg_delimiter_6, value);

    RU_REG_RAM_WRITE(0, delimiter_6_table, HSP_TX_PROFILE_25G, DELIMITER_6, reg_delimiter_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_6_get(uint32_t delimiter_6_table, uint32_t *value)
{
    uint32_t reg_delimiter_6;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_6_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_6_table, HSP_TX_PROFILE_25G, DELIMITER_6, reg_delimiter_6);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_6, VALUE, reg_delimiter_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_7_set(uint32_t delimiter_7_table, uint32_t value)
{
    uint32_t reg_delimiter_7=0;

#ifdef VALIDATE_PARMS
    if((delimiter_7_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_7 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_7, VALUE, reg_delimiter_7, value);

    RU_REG_RAM_WRITE(0, delimiter_7_table, HSP_TX_PROFILE_25G, DELIMITER_7, reg_delimiter_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_7_get(uint32_t delimiter_7_table, uint32_t *value)
{
    uint32_t reg_delimiter_7;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_7_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_7_table, HSP_TX_PROFILE_25G, DELIMITER_7, reg_delimiter_7);

    *value = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_7, VALUE, reg_delimiter_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_0_set(uint32_t prmbl_ctrl_0_table, const hsp_tx_profile_25g_prmbl_ctrl_0 *prmbl_ctrl_0)
{
    uint32_t reg_prmbl_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_0_table >= 4) ||
       (prmbl_ctrl_0->prmbl_type >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_0->prmbl_align >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_0->prmbl_pat_len >= _5BITS_MAX_VAL_) ||
       (prmbl_ctrl_0->prmbl_pad_len >= _4BITS_MAX_VAL_) ||
       (prmbl_ctrl_0->prmbl_prbs_type >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_TYPE, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_type);
    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_ALIGN, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_align);
    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PAT_LEN, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_pat_len);
    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PAD_LEN, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_pad_len);
    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_prbs_type);
    reg_prmbl_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_DW_CNT, reg_prmbl_ctrl_0, prmbl_ctrl_0->prmbl_dw_cnt);

    RU_REG_RAM_WRITE(0, prmbl_ctrl_0_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, reg_prmbl_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_0_get(uint32_t prmbl_ctrl_0_table, hsp_tx_profile_25g_prmbl_ctrl_0 *prmbl_ctrl_0)
{
    uint32_t reg_prmbl_ctrl_0;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_ctrl_0_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, reg_prmbl_ctrl_0);

    prmbl_ctrl_0->prmbl_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_TYPE, reg_prmbl_ctrl_0);
    prmbl_ctrl_0->prmbl_align = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_ALIGN, reg_prmbl_ctrl_0);
    prmbl_ctrl_0->prmbl_pat_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PAT_LEN, reg_prmbl_ctrl_0);
    prmbl_ctrl_0->prmbl_pad_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PAD_LEN, reg_prmbl_ctrl_0);
    prmbl_ctrl_0->prmbl_prbs_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_0);
    prmbl_ctrl_0->prmbl_dw_cnt = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_0, PRMBL_DW_CNT, reg_prmbl_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_1_set(uint32_t prmbl_ctrl_1_table, const hsp_tx_profile_25g_prmbl_ctrl_1 *prmbl_ctrl_1)
{
    uint32_t reg_prmbl_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_1_table >= 4) ||
       (prmbl_ctrl_1->prmbl_type >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_1->prmbl_align >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_1->prmbl_pat_len >= _5BITS_MAX_VAL_) ||
       (prmbl_ctrl_1->prmbl_pad_len >= _4BITS_MAX_VAL_) ||
       (prmbl_ctrl_1->prmbl_prbs_type >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_TYPE, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_type);
    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_ALIGN, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_align);
    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PAT_LEN, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_pat_len);
    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PAD_LEN, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_pad_len);
    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_prbs_type);
    reg_prmbl_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_DW_CNT, reg_prmbl_ctrl_1, prmbl_ctrl_1->prmbl_dw_cnt);

    RU_REG_RAM_WRITE(0, prmbl_ctrl_1_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, reg_prmbl_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_1_get(uint32_t prmbl_ctrl_1_table, hsp_tx_profile_25g_prmbl_ctrl_1 *prmbl_ctrl_1)
{
    uint32_t reg_prmbl_ctrl_1;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_ctrl_1_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, reg_prmbl_ctrl_1);

    prmbl_ctrl_1->prmbl_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_TYPE, reg_prmbl_ctrl_1);
    prmbl_ctrl_1->prmbl_align = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_ALIGN, reg_prmbl_ctrl_1);
    prmbl_ctrl_1->prmbl_pat_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PAT_LEN, reg_prmbl_ctrl_1);
    prmbl_ctrl_1->prmbl_pad_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PAD_LEN, reg_prmbl_ctrl_1);
    prmbl_ctrl_1->prmbl_prbs_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_1);
    prmbl_ctrl_1->prmbl_dw_cnt = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_1, PRMBL_DW_CNT, reg_prmbl_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_2_set(uint32_t prmbl_ctrl_2_table, const hsp_tx_profile_25g_prmbl_ctrl_2 *prmbl_ctrl_2)
{
    uint32_t reg_prmbl_ctrl_2=0;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_2_table >= 4) ||
       (prmbl_ctrl_2->prmbl_type >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_2->prmbl_align >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_2->prmbl_pat_len >= _5BITS_MAX_VAL_) ||
       (prmbl_ctrl_2->prmbl_pad_len >= _4BITS_MAX_VAL_) ||
       (prmbl_ctrl_2->prmbl_prbs_type >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_TYPE, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_type);
    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_ALIGN, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_align);
    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PAT_LEN, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_pat_len);
    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PAD_LEN, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_pad_len);
    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_prbs_type);
    reg_prmbl_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_DW_CNT, reg_prmbl_ctrl_2, prmbl_ctrl_2->prmbl_dw_cnt);

    RU_REG_RAM_WRITE(0, prmbl_ctrl_2_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, reg_prmbl_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_2_get(uint32_t prmbl_ctrl_2_table, hsp_tx_profile_25g_prmbl_ctrl_2 *prmbl_ctrl_2)
{
    uint32_t reg_prmbl_ctrl_2;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_ctrl_2_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, reg_prmbl_ctrl_2);

    prmbl_ctrl_2->prmbl_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_TYPE, reg_prmbl_ctrl_2);
    prmbl_ctrl_2->prmbl_align = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_ALIGN, reg_prmbl_ctrl_2);
    prmbl_ctrl_2->prmbl_pat_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PAT_LEN, reg_prmbl_ctrl_2);
    prmbl_ctrl_2->prmbl_pad_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PAD_LEN, reg_prmbl_ctrl_2);
    prmbl_ctrl_2->prmbl_prbs_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_2);
    prmbl_ctrl_2->prmbl_dw_cnt = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_2, PRMBL_DW_CNT, reg_prmbl_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_3_set(uint32_t prmbl_ctrl_3_table, const hsp_tx_profile_25g_prmbl_ctrl_3 *prmbl_ctrl_3)
{
    uint32_t reg_prmbl_ctrl_3=0;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_3_table >= 4) ||
       (prmbl_ctrl_3->prmbl_type >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_3->prmbl_align >= _1BITS_MAX_VAL_) ||
       (prmbl_ctrl_3->prmbl_pat_len >= _5BITS_MAX_VAL_) ||
       (prmbl_ctrl_3->prmbl_pad_len >= _4BITS_MAX_VAL_) ||
       (prmbl_ctrl_3->prmbl_prbs_type >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_TYPE, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_type);
    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_ALIGN, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_align);
    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PAT_LEN, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_pat_len);
    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PAD_LEN, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_pad_len);
    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_prbs_type);
    reg_prmbl_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_DW_CNT, reg_prmbl_ctrl_3, prmbl_ctrl_3->prmbl_dw_cnt);

    RU_REG_RAM_WRITE(0, prmbl_ctrl_3_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, reg_prmbl_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_3_get(uint32_t prmbl_ctrl_3_table, hsp_tx_profile_25g_prmbl_ctrl_3 *prmbl_ctrl_3)
{
    uint32_t reg_prmbl_ctrl_3;

#ifdef VALIDATE_PARMS
    if(!prmbl_ctrl_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_ctrl_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_ctrl_3_table, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, reg_prmbl_ctrl_3);

    prmbl_ctrl_3->prmbl_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_TYPE, reg_prmbl_ctrl_3);
    prmbl_ctrl_3->prmbl_align = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_ALIGN, reg_prmbl_ctrl_3);
    prmbl_ctrl_3->prmbl_pat_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PAT_LEN, reg_prmbl_ctrl_3);
    prmbl_ctrl_3->prmbl_pad_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PAD_LEN, reg_prmbl_ctrl_3);
    prmbl_ctrl_3->prmbl_prbs_type = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_PRBS_TYPE, reg_prmbl_ctrl_3);
    prmbl_ctrl_3->prmbl_dw_cnt = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_CTRL_3, PRMBL_DW_CNT, reg_prmbl_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_0_set(uint32_t delimiter_ctrl_0_table, uint8_t delimiter_len)
{
    uint32_t reg_delimiter_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if((delimiter_ctrl_0_table >= 4) ||
       (delimiter_len >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_ctrl_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_0, DELIMITER_LEN, reg_delimiter_ctrl_0, delimiter_len);

    RU_REG_RAM_WRITE(0, delimiter_ctrl_0_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_0, reg_delimiter_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_0_get(uint32_t delimiter_ctrl_0_table, uint8_t *delimiter_len)
{
    uint32_t reg_delimiter_ctrl_0;

#ifdef VALIDATE_PARMS
    if(!delimiter_len)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_ctrl_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_ctrl_0_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_0, reg_delimiter_ctrl_0);

    *delimiter_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_0, DELIMITER_LEN, reg_delimiter_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_1_set(uint32_t delimiter_ctrl_1_table, uint8_t delimiter_len)
{
    uint32_t reg_delimiter_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if((delimiter_ctrl_1_table >= 4) ||
       (delimiter_len >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_ctrl_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_1, DELIMITER_LEN, reg_delimiter_ctrl_1, delimiter_len);

    RU_REG_RAM_WRITE(0, delimiter_ctrl_1_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_1, reg_delimiter_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_1_get(uint32_t delimiter_ctrl_1_table, uint8_t *delimiter_len)
{
    uint32_t reg_delimiter_ctrl_1;

#ifdef VALIDATE_PARMS
    if(!delimiter_len)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_ctrl_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_ctrl_1_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_1, reg_delimiter_ctrl_1);

    *delimiter_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_1, DELIMITER_LEN, reg_delimiter_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_2_set(uint32_t delimiter_ctrl_2_table, uint8_t delimiter_len)
{
    uint32_t reg_delimiter_ctrl_2=0;

#ifdef VALIDATE_PARMS
    if((delimiter_ctrl_2_table >= 4) ||
       (delimiter_len >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_ctrl_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_2, DELIMITER_LEN, reg_delimiter_ctrl_2, delimiter_len);

    RU_REG_RAM_WRITE(0, delimiter_ctrl_2_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_2, reg_delimiter_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_2_get(uint32_t delimiter_ctrl_2_table, uint8_t *delimiter_len)
{
    uint32_t reg_delimiter_ctrl_2;

#ifdef VALIDATE_PARMS
    if(!delimiter_len)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_ctrl_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_ctrl_2_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_2, reg_delimiter_ctrl_2);

    *delimiter_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_2, DELIMITER_LEN, reg_delimiter_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_3_set(uint32_t delimiter_ctrl_3_table, uint8_t delimiter_len)
{
    uint32_t reg_delimiter_ctrl_3=0;

#ifdef VALIDATE_PARMS
    if((delimiter_ctrl_3_table >= 4) ||
       (delimiter_len >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_delimiter_ctrl_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_3, DELIMITER_LEN, reg_delimiter_ctrl_3, delimiter_len);

    RU_REG_RAM_WRITE(0, delimiter_ctrl_3_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_3, reg_delimiter_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_3_get(uint32_t delimiter_ctrl_3_table, uint8_t *delimiter_len)
{
    uint32_t reg_delimiter_ctrl_3;

#ifdef VALIDATE_PARMS
    if(!delimiter_len)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((delimiter_ctrl_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, delimiter_ctrl_3_table, HSP_TX_PROFILE_25G, DELIMITER_CTRL_3, reg_delimiter_ctrl_3);

    *delimiter_len = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, DELIMITER_CTRL_3, DELIMITER_LEN, reg_delimiter_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_0_set(uint32_t prmbl_prbs_seed_0_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_0=0;

#ifdef VALIDATE_PARMS
    if((prmbl_prbs_seed_0_table >= 4) ||
       (prmbl_prbs_seed >= _15BITS_MAX_VAL_) ||
       (prmbl_prbs_gld_seed >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_prbs_seed_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_0, prmbl_prbs_seed);
    reg_prmbl_prbs_seed_0 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_0, prmbl_prbs_gld_seed);

    RU_REG_RAM_WRITE(0, prmbl_prbs_seed_0_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, reg_prmbl_prbs_seed_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_0_get(uint32_t prmbl_prbs_seed_0_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_0;

#ifdef VALIDATE_PARMS
    if(!prmbl_prbs_seed || !prmbl_prbs_gld_seed)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_prbs_seed_0_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_prbs_seed_0_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, reg_prmbl_prbs_seed_0);

    *prmbl_prbs_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_0);
    *prmbl_prbs_gld_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_0, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_1_set(uint32_t prmbl_prbs_seed_1_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_1=0;

#ifdef VALIDATE_PARMS
    if((prmbl_prbs_seed_1_table >= 4) ||
       (prmbl_prbs_seed >= _15BITS_MAX_VAL_) ||
       (prmbl_prbs_gld_seed >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_prbs_seed_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_1, prmbl_prbs_seed);
    reg_prmbl_prbs_seed_1 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_1, prmbl_prbs_gld_seed);

    RU_REG_RAM_WRITE(0, prmbl_prbs_seed_1_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, reg_prmbl_prbs_seed_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_1_get(uint32_t prmbl_prbs_seed_1_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_1;

#ifdef VALIDATE_PARMS
    if(!prmbl_prbs_seed || !prmbl_prbs_gld_seed)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_prbs_seed_1_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_prbs_seed_1_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, reg_prmbl_prbs_seed_1);

    *prmbl_prbs_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_1);
    *prmbl_prbs_gld_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_1, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_2_set(uint32_t prmbl_prbs_seed_2_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_2=0;

#ifdef VALIDATE_PARMS
    if((prmbl_prbs_seed_2_table >= 4) ||
       (prmbl_prbs_seed >= _15BITS_MAX_VAL_) ||
       (prmbl_prbs_gld_seed >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_prbs_seed_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_2, prmbl_prbs_seed);
    reg_prmbl_prbs_seed_2 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_2, prmbl_prbs_gld_seed);

    RU_REG_RAM_WRITE(0, prmbl_prbs_seed_2_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, reg_prmbl_prbs_seed_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_2_get(uint32_t prmbl_prbs_seed_2_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_2;

#ifdef VALIDATE_PARMS
    if(!prmbl_prbs_seed || !prmbl_prbs_gld_seed)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_prbs_seed_2_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_prbs_seed_2_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, reg_prmbl_prbs_seed_2);

    *prmbl_prbs_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_2);
    *prmbl_prbs_gld_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_2, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_3_set(uint32_t prmbl_prbs_seed_3_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_3=0;

#ifdef VALIDATE_PARMS
    if((prmbl_prbs_seed_3_table >= 4) ||
       (prmbl_prbs_seed >= _15BITS_MAX_VAL_) ||
       (prmbl_prbs_gld_seed >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prmbl_prbs_seed_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_3, prmbl_prbs_seed);
    reg_prmbl_prbs_seed_3 = RU_FIELD_SET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_3, prmbl_prbs_gld_seed);

    RU_REG_RAM_WRITE(0, prmbl_prbs_seed_3_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, reg_prmbl_prbs_seed_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_3_get(uint32_t prmbl_prbs_seed_3_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed)
{
    uint32_t reg_prmbl_prbs_seed_3;

#ifdef VALIDATE_PARMS
    if(!prmbl_prbs_seed || !prmbl_prbs_gld_seed)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prmbl_prbs_seed_3_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prmbl_prbs_seed_3_table, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, reg_prmbl_prbs_seed_3);

    *prmbl_prbs_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, PRMBL_PRBS_SEED, reg_prmbl_prbs_seed_3);
    *prmbl_prbs_gld_seed = RU_FIELD_GET(0, HSP_TX_PROFILE_25G, PRMBL_PRBS_SEED_3, PRMBL_PRBS_GLD_SEED, reg_prmbl_prbs_seed_3);

    return BDMF_ERR_OK;
}

