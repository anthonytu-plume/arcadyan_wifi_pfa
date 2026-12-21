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
#include "hsp_tx_ploam.h"

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_0_buf_plm_set(uint32_t tx_plm_0_buf_plm_table, uint32_t value)
{
    uint32_t reg_plm_0_buf_plm=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_0_buf_plm_table >= 10))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_0_buf_plm = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_0_BUF_PLM, VALUE, reg_plm_0_buf_plm, value);

    RU_REG_RAM_WRITE(0, tx_plm_0_buf_plm_table, HSP_TX_PLOAM, PLM_0_BUF_PLM, reg_plm_0_buf_plm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_0_buf_plm_get(uint32_t tx_plm_0_buf_plm_table, uint32_t *value)
{
    uint32_t reg_plm_0_buf_plm;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_0_buf_plm_table >= 10))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_0_buf_plm_table, HSP_TX_PLOAM, PLM_0_BUF_PLM, reg_plm_0_buf_plm);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_0_BUF_PLM, VALUE, reg_plm_0_buf_plm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_0_set(uint32_t tx_plm_1_2_buf_plm_0_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_0=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_0_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_0 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_0, VALUE, reg_plm_1_2_buf_plm_0, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_0_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_0, reg_plm_1_2_buf_plm_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_0_get(uint32_t tx_plm_1_2_buf_plm_0_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_0_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_0_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_0, reg_plm_1_2_buf_plm_0);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_0, VALUE, reg_plm_1_2_buf_plm_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_1_set(uint32_t tx_plm_1_2_buf_plm_1_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_1=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_1_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_1 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_1, VALUE, reg_plm_1_2_buf_plm_1, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_1_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_1, reg_plm_1_2_buf_plm_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_1_get(uint32_t tx_plm_1_2_buf_plm_1_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_1_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_1_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_1, reg_plm_1_2_buf_plm_1);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_1, VALUE, reg_plm_1_2_buf_plm_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_2_set(uint32_t tx_plm_1_2_buf_plm_2_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_2=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_2_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_2 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_2, VALUE, reg_plm_1_2_buf_plm_2, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_2_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_2, reg_plm_1_2_buf_plm_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_2_get(uint32_t tx_plm_1_2_buf_plm_2_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_2_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_2_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_2, reg_plm_1_2_buf_plm_2);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_2, VALUE, reg_plm_1_2_buf_plm_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_3_set(uint32_t tx_plm_1_2_buf_plm_3_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_3=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_3_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_3 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_3, VALUE, reg_plm_1_2_buf_plm_3, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_3_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_3, reg_plm_1_2_buf_plm_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_3_get(uint32_t tx_plm_1_2_buf_plm_3_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_3_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_3_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_3, reg_plm_1_2_buf_plm_3);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_3, VALUE, reg_plm_1_2_buf_plm_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_4_set(uint32_t tx_plm_1_2_buf_plm_4_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_4=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_4_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_4 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_4, VALUE, reg_plm_1_2_buf_plm_4, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_4_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_4, reg_plm_1_2_buf_plm_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_4_get(uint32_t tx_plm_1_2_buf_plm_4_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_4;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_4_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_4_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_4, reg_plm_1_2_buf_plm_4);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_4, VALUE, reg_plm_1_2_buf_plm_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_5_set(uint32_t tx_plm_1_2_buf_plm_5_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_5=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_5_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_5 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_5, VALUE, reg_plm_1_2_buf_plm_5, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_5_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_5, reg_plm_1_2_buf_plm_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_5_get(uint32_t tx_plm_1_2_buf_plm_5_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_5;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_5_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_5_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_5, reg_plm_1_2_buf_plm_5);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_5, VALUE, reg_plm_1_2_buf_plm_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_6_set(uint32_t tx_plm_1_2_buf_plm_6_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_6=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_6_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_6 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_6, VALUE, reg_plm_1_2_buf_plm_6, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_6_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_6, reg_plm_1_2_buf_plm_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_6_get(uint32_t tx_plm_1_2_buf_plm_6_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_6;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_6_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_6_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_6, reg_plm_1_2_buf_plm_6);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_6, VALUE, reg_plm_1_2_buf_plm_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_7_set(uint32_t tx_plm_1_2_buf_plm_7_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_7=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_7_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_7 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_7, VALUE, reg_plm_1_2_buf_plm_7, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_7_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_7, reg_plm_1_2_buf_plm_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_7_get(uint32_t tx_plm_1_2_buf_plm_7_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_7;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_7_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_7_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_7, reg_plm_1_2_buf_plm_7);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_7, VALUE, reg_plm_1_2_buf_plm_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_8_set(uint32_t tx_plm_1_2_buf_plm_8_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_8=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_8_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_8 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_8, VALUE, reg_plm_1_2_buf_plm_8, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_8_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_8, reg_plm_1_2_buf_plm_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_8_get(uint32_t tx_plm_1_2_buf_plm_8_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_8;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_8_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_8_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_8, reg_plm_1_2_buf_plm_8);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_8, VALUE, reg_plm_1_2_buf_plm_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_9_set(uint32_t tx_plm_1_2_buf_plm_9_table, uint32_t value)
{
    uint32_t reg_plm_1_2_buf_plm_9=0;

#ifdef VALIDATE_PARMS
    if((tx_plm_1_2_buf_plm_9_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_1_2_buf_plm_9 = RU_FIELD_SET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_9, VALUE, reg_plm_1_2_buf_plm_9, value);

    RU_REG_RAM_WRITE(0, tx_plm_1_2_buf_plm_9_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_9, reg_plm_1_2_buf_plm_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_9_get(uint32_t tx_plm_1_2_buf_plm_9_table, uint32_t *value)
{
    uint32_t reg_plm_1_2_buf_plm_9;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_plm_1_2_buf_plm_9_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_plm_1_2_buf_plm_9_table, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_9, reg_plm_1_2_buf_plm_9);

    *value = RU_FIELD_GET(0, HSP_TX_PLOAM, PLM_1_2_BUF_PLM_9, VALUE, reg_plm_1_2_buf_plm_9);

    return BDMF_ERR_OK;
}

