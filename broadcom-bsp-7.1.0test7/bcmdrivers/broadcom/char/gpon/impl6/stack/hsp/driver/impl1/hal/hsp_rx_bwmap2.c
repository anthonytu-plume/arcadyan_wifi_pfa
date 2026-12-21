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
#include "hsp_rx_bwmap2.h"

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_set(uint32_t trfc_allocid_table, uint16_t value)
{
    uint32_t reg_trfc_allocid=0;

#ifdef VALIDATE_PARMS
    if((trfc_allocid_table >= 120) ||
       (value >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trfc_allocid = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_ALLOCID, VALUE, reg_trfc_allocid, value);

    RU_REG_RAM_WRITE(0, trfc_allocid_table, HSP_RX_BWMAP2, TRFC_ALLOCID, reg_trfc_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_get(uint32_t trfc_allocid_table, uint16_t *value)
{
    uint32_t reg_trfc_allocid;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((trfc_allocid_table >= 120))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, trfc_allocid_table, HSP_RX_BWMAP2, TRFC_ALLOCID, reg_trfc_allocid);

    *value = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_ALLOCID, VALUE, reg_trfc_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_set(uint32_t en)
{
    uint32_t reg_trfc_allocid_en3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_trfc_allocid_en3 = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN3, EN, reg_trfc_allocid_en3, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN3, reg_trfc_allocid_en3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_get(uint32_t *en)
{
    uint32_t reg_trfc_allocid_en3;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN3, reg_trfc_allocid_en3);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN3, EN, reg_trfc_allocid_en3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_set(uint32_t en)
{
    uint32_t reg_trfc_allocid_en4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_trfc_allocid_en4 = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN4, EN, reg_trfc_allocid_en4, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN4, reg_trfc_allocid_en4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_get(uint32_t *en)
{
    uint32_t reg_trfc_allocid_en4;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN4, reg_trfc_allocid_en4);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN4, EN, reg_trfc_allocid_en4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_set(uint32_t en)
{
    uint32_t reg_trfc_allocid_en5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_trfc_allocid_en5 = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN5, EN, reg_trfc_allocid_en5, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN5, reg_trfc_allocid_en5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_get(uint32_t *en)
{
    uint32_t reg_trfc_allocid_en5;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN5, reg_trfc_allocid_en5);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN5, EN, reg_trfc_allocid_en5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_set(uint32_t en)
{
    uint32_t reg_trfc_allocid_en6=0;

#ifdef VALIDATE_PARMS
    if((en >= _24BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trfc_allocid_en6 = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN6, EN, reg_trfc_allocid_en6, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN6, reg_trfc_allocid_en6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_get(uint32_t *en)
{
    uint32_t reg_trfc_allocid_en6;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN6, reg_trfc_allocid_en6);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_ALLOCID_EN6, EN, reg_trfc_allocid_en6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_assoc_set(uint32_t allocid_int_assoc_table, const hsp_rx_bwmap2_allocid_int_assoc *allocid_int_assoc)
{
    uint32_t reg_allocid_int_assoc=0;

#ifdef VALIDATE_PARMS
    if(!allocid_int_assoc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((allocid_int_assoc_table >= 10) ||
       (allocid_int_assoc->a0_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a1_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a2_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a3_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a4_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a5_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a6_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a7_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a8_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a9_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a10_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a11_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a12_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a13_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a14_int >= _2BITS_MAX_VAL_) ||
       (allocid_int_assoc->a15_int >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A0_INT, reg_allocid_int_assoc, allocid_int_assoc->a0_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A1_INT, reg_allocid_int_assoc, allocid_int_assoc->a1_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A2_INT, reg_allocid_int_assoc, allocid_int_assoc->a2_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A3_INT, reg_allocid_int_assoc, allocid_int_assoc->a3_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A4_INT, reg_allocid_int_assoc, allocid_int_assoc->a4_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A5_INT, reg_allocid_int_assoc, allocid_int_assoc->a5_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A6_INT, reg_allocid_int_assoc, allocid_int_assoc->a6_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A7_INT, reg_allocid_int_assoc, allocid_int_assoc->a7_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A8_INT, reg_allocid_int_assoc, allocid_int_assoc->a8_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A9_INT, reg_allocid_int_assoc, allocid_int_assoc->a9_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A10_INT, reg_allocid_int_assoc, allocid_int_assoc->a10_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A11_INT, reg_allocid_int_assoc, allocid_int_assoc->a11_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A12_INT, reg_allocid_int_assoc, allocid_int_assoc->a12_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A13_INT, reg_allocid_int_assoc, allocid_int_assoc->a13_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A14_INT, reg_allocid_int_assoc, allocid_int_assoc->a14_int);
    reg_allocid_int_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A15_INT, reg_allocid_int_assoc, allocid_int_assoc->a15_int);

    RU_REG_RAM_WRITE(0, allocid_int_assoc_table, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, reg_allocid_int_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_assoc_get(uint32_t allocid_int_assoc_table, hsp_rx_bwmap2_allocid_int_assoc *allocid_int_assoc)
{
    uint32_t reg_allocid_int_assoc;

#ifdef VALIDATE_PARMS
    if(!allocid_int_assoc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((allocid_int_assoc_table >= 10))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, allocid_int_assoc_table, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, reg_allocid_int_assoc);

    allocid_int_assoc->a0_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A0_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a1_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A1_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a2_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A2_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a3_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A3_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a4_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A4_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a5_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A5_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a6_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A6_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a7_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A7_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a8_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A8_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a9_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A9_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a10_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A10_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a11_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A11_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a12_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A12_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a13_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A13_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a14_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A14_INT, reg_allocid_int_assoc);
    allocid_int_assoc->a15_int = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_ASSOC, A15_INT, reg_allocid_int_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en1_set(uint32_t en)
{
    uint32_t reg_allocid_int_en1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_allocid_int_en1 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN1, EN, reg_allocid_int_en1, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN1, reg_allocid_int_en1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en1_get(uint32_t *en)
{
    uint32_t reg_allocid_int_en1;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN1, reg_allocid_int_en1);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN1, EN, reg_allocid_int_en1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en2_set(uint8_t en)
{
    uint32_t reg_allocid_int_en2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_allocid_int_en2 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN2, EN, reg_allocid_int_en2, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN2, reg_allocid_int_en2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en2_get(uint8_t *en)
{
    uint32_t reg_allocid_int_en2;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN2, reg_allocid_int_en2);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN2, EN, reg_allocid_int_en2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en3_set(uint32_t en)
{
    uint32_t reg_allocid_int_en3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_allocid_int_en3 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN3, EN, reg_allocid_int_en3, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN3, reg_allocid_int_en3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en3_get(uint32_t *en)
{
    uint32_t reg_allocid_int_en3;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN3, reg_allocid_int_en3);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN3, EN, reg_allocid_int_en3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en4_set(uint32_t en)
{
    uint32_t reg_allocid_int_en4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_allocid_int_en4 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN4, EN, reg_allocid_int_en4, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN4, reg_allocid_int_en4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en4_get(uint32_t *en)
{
    uint32_t reg_allocid_int_en4;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN4, reg_allocid_int_en4);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN4, EN, reg_allocid_int_en4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en5_set(uint32_t en)
{
    uint32_t reg_allocid_int_en5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_allocid_int_en5 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN5, EN, reg_allocid_int_en5, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN5, reg_allocid_int_en5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en5_get(uint32_t *en)
{
    uint32_t reg_allocid_int_en5;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN5, reg_allocid_int_en5);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN5, EN, reg_allocid_int_en5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en6_set(uint32_t en)
{
    uint32_t reg_allocid_int_en6=0;

#ifdef VALIDATE_PARMS
    if((en >= _24BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_allocid_int_en6 = RU_FIELD_SET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN6, EN, reg_allocid_int_en6, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP2, ALLOCID_INT_EN6, reg_allocid_int_en6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en6_get(uint32_t *en)
{
    uint32_t reg_allocid_int_en6;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP2, ALLOCID_INT_EN6, reg_allocid_int_en6);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP2, ALLOCID_INT_EN6, EN, reg_allocid_int_en6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_set(uint32_t trfc_tcnt_assoc_table, uint8_t a0_tnum, uint8_t a1_tnum, uint8_t a2_tnum, uint8_t a3_tnum)
{
    uint32_t reg_trfc_tcnt_assoc=0;

#ifdef VALIDATE_PARMS
    if((trfc_tcnt_assoc_table >= 30) ||
       (a0_tnum >= _6BITS_MAX_VAL_) ||
       (a1_tnum >= _6BITS_MAX_VAL_) ||
       (a2_tnum >= _6BITS_MAX_VAL_) ||
       (a3_tnum >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A0_TNUM, reg_trfc_tcnt_assoc, a0_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A1_TNUM, reg_trfc_tcnt_assoc, a1_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A2_TNUM, reg_trfc_tcnt_assoc, a2_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A3_TNUM, reg_trfc_tcnt_assoc, a3_tnum);

    RU_REG_RAM_WRITE(0, trfc_tcnt_assoc_table, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, reg_trfc_tcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_get(uint32_t trfc_tcnt_assoc_table, uint8_t *a0_tnum, uint8_t *a1_tnum, uint8_t *a2_tnum, uint8_t *a3_tnum)
{
    uint32_t reg_trfc_tcnt_assoc;

#ifdef VALIDATE_PARMS
    if(!a0_tnum || !a1_tnum || !a2_tnum || !a3_tnum)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((trfc_tcnt_assoc_table >= 30))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, trfc_tcnt_assoc_table, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, reg_trfc_tcnt_assoc);

    *a0_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A0_TNUM, reg_trfc_tcnt_assoc);
    *a1_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A1_TNUM, reg_trfc_tcnt_assoc);
    *a2_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A2_TNUM, reg_trfc_tcnt_assoc);
    *a3_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP2, TRFC_TCNT_ASSOC, A3_TNUM, reg_trfc_tcnt_assoc);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_trfc_allocid,
    bdmf_address_trfc_allocid_en3,
    bdmf_address_trfc_allocid_en4,
    bdmf_address_trfc_allocid_en5,
    bdmf_address_trfc_allocid_en6,
    bdmf_address_allocid_int_assoc,
    bdmf_address_allocid_int_en1,
    bdmf_address_allocid_int_en2,
    bdmf_address_allocid_int_en3,
    bdmf_address_allocid_int_en4,
    bdmf_address_allocid_int_en5,
    bdmf_address_allocid_int_en6,
    bdmf_address_trfc_tcnt_assoc,
}
bdmf_address;

static int bcm_hsp_rx_bwmap2_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_bwmap2_trfc_allocid:
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_trfc_allocid_en3:
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_trfc_allocid_en4:
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_trfc_allocid_en5:
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_trfc_allocid_en6:
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_assoc:
    {
        hsp_rx_bwmap2_allocid_int_assoc allocid_int_assoc = { .a0_int=parm[2].value.unumber, .a1_int=parm[3].value.unumber, .a2_int=parm[4].value.unumber, .a3_int=parm[5].value.unumber, .a4_int=parm[6].value.unumber, .a5_int=parm[7].value.unumber, .a6_int=parm[8].value.unumber, .a7_int=parm[9].value.unumber, .a8_int=parm[10].value.unumber, .a9_int=parm[11].value.unumber, .a10_int=parm[12].value.unumber, .a11_int=parm[13].value.unumber, .a12_int=parm[14].value.unumber, .a13_int=parm[15].value.unumber, .a14_int=parm[16].value.unumber, .a15_int=parm[17].value.unumber};
        err = ag_drv_hsp_rx_bwmap2_allocid_int_assoc_set(parm[1].value.unumber, &allocid_int_assoc);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en1:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en1_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_en2:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en2_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_en3:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en3_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_en4:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en4_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_en5:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en5_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_allocid_int_en6:
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en6_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap2_trfc_tcnt_assoc:
        err = ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_bwmap2_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_bwmap2_trfc_allocid:
    {
        uint16_t value;
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_bwmap2_trfc_allocid_en3:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_trfc_allocid_en4:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_trfc_allocid_en5:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_trfc_allocid_en6:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_assoc:
    {
        hsp_rx_bwmap2_allocid_int_assoc allocid_int_assoc;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_assoc_get(parm[1].value.unumber, &allocid_int_assoc);
        bdmf_session_print(session, "a0_int = %u (0x%x)\n", allocid_int_assoc.a0_int, allocid_int_assoc.a0_int);
        bdmf_session_print(session, "a1_int = %u (0x%x)\n", allocid_int_assoc.a1_int, allocid_int_assoc.a1_int);
        bdmf_session_print(session, "a2_int = %u (0x%x)\n", allocid_int_assoc.a2_int, allocid_int_assoc.a2_int);
        bdmf_session_print(session, "a3_int = %u (0x%x)\n", allocid_int_assoc.a3_int, allocid_int_assoc.a3_int);
        bdmf_session_print(session, "a4_int = %u (0x%x)\n", allocid_int_assoc.a4_int, allocid_int_assoc.a4_int);
        bdmf_session_print(session, "a5_int = %u (0x%x)\n", allocid_int_assoc.a5_int, allocid_int_assoc.a5_int);
        bdmf_session_print(session, "a6_int = %u (0x%x)\n", allocid_int_assoc.a6_int, allocid_int_assoc.a6_int);
        bdmf_session_print(session, "a7_int = %u (0x%x)\n", allocid_int_assoc.a7_int, allocid_int_assoc.a7_int);
        bdmf_session_print(session, "a8_int = %u (0x%x)\n", allocid_int_assoc.a8_int, allocid_int_assoc.a8_int);
        bdmf_session_print(session, "a9_int = %u (0x%x)\n", allocid_int_assoc.a9_int, allocid_int_assoc.a9_int);
        bdmf_session_print(session, "a10_int = %u (0x%x)\n", allocid_int_assoc.a10_int, allocid_int_assoc.a10_int);
        bdmf_session_print(session, "a11_int = %u (0x%x)\n", allocid_int_assoc.a11_int, allocid_int_assoc.a11_int);
        bdmf_session_print(session, "a12_int = %u (0x%x)\n", allocid_int_assoc.a12_int, allocid_int_assoc.a12_int);
        bdmf_session_print(session, "a13_int = %u (0x%x)\n", allocid_int_assoc.a13_int, allocid_int_assoc.a13_int);
        bdmf_session_print(session, "a14_int = %u (0x%x)\n", allocid_int_assoc.a14_int, allocid_int_assoc.a14_int);
        bdmf_session_print(session, "a15_int = %u (0x%x)\n", allocid_int_assoc.a15_int, allocid_int_assoc.a15_int);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en1:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en1_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en2:
    {
        uint8_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en2_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en3:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en3_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en4:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en4_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en5:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en5_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_allocid_int_en6:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap2_allocid_int_en6_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap2_trfc_tcnt_assoc:
    {
        uint8_t a0_tnum;
        uint8_t a1_tnum;
        uint8_t a2_tnum;
        uint8_t a3_tnum;
        err = ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_get(parm[1].value.unumber, &a0_tnum, &a1_tnum, &a2_tnum, &a3_tnum);
        bdmf_session_print(session, "a0_tnum = %u (0x%x)\n", a0_tnum, a0_tnum);
        bdmf_session_print(session, "a1_tnum = %u (0x%x)\n", a1_tnum, a1_tnum);
        bdmf_session_print(session, "a2_tnum = %u (0x%x)\n", a2_tnum, a2_tnum);
        bdmf_session_print(session, "a3_tnum = %u (0x%x)\n", a3_tnum, a3_tnum);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_bwmap2_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t trfc_allocid_table=gtmv(m, 3);
        uint16_t value=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_set( %u %u)\n", trfc_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_set(trfc_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_get( trfc_allocid_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_get( %u %u)\n", trfc_allocid_table, value);
        if(err || value!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 24);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_get( %u)\n", en);
        if(err || en!=gtmv(m, 24))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t allocid_int_assoc_table=gtmv(m, 1);
        hsp_rx_bwmap2_allocid_int_assoc allocid_int_assoc = {.a0_int=gtmv(m, 2), .a1_int=gtmv(m, 2), .a2_int=gtmv(m, 2), .a3_int=gtmv(m, 2), .a4_int=gtmv(m, 2), .a5_int=gtmv(m, 2), .a6_int=gtmv(m, 2), .a7_int=gtmv(m, 2), .a8_int=gtmv(m, 2), .a9_int=gtmv(m, 2), .a10_int=gtmv(m, 2), .a11_int=gtmv(m, 2), .a12_int=gtmv(m, 2), .a13_int=gtmv(m, 2), .a14_int=gtmv(m, 2), .a15_int=gtmv(m, 2)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_assoc_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", allocid_int_assoc_table, allocid_int_assoc.a0_int, allocid_int_assoc.a1_int, allocid_int_assoc.a2_int, allocid_int_assoc.a3_int, allocid_int_assoc.a4_int, allocid_int_assoc.a5_int, allocid_int_assoc.a6_int, allocid_int_assoc.a7_int, allocid_int_assoc.a8_int, allocid_int_assoc.a9_int, allocid_int_assoc.a10_int, allocid_int_assoc.a11_int, allocid_int_assoc.a12_int, allocid_int_assoc.a13_int, allocid_int_assoc.a14_int, allocid_int_assoc.a15_int);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_assoc_set(allocid_int_assoc_table, &allocid_int_assoc);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_assoc_get( allocid_int_assoc_table, &allocid_int_assoc);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_assoc_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", allocid_int_assoc_table, allocid_int_assoc.a0_int, allocid_int_assoc.a1_int, allocid_int_assoc.a2_int, allocid_int_assoc.a3_int, allocid_int_assoc.a4_int, allocid_int_assoc.a5_int, allocid_int_assoc.a6_int, allocid_int_assoc.a7_int, allocid_int_assoc.a8_int, allocid_int_assoc.a9_int, allocid_int_assoc.a10_int, allocid_int_assoc.a11_int, allocid_int_assoc.a12_int, allocid_int_assoc.a13_int, allocid_int_assoc.a14_int, allocid_int_assoc.a15_int);
        if(err || allocid_int_assoc.a0_int!=gtmv(m, 2) || allocid_int_assoc.a1_int!=gtmv(m, 2) || allocid_int_assoc.a2_int!=gtmv(m, 2) || allocid_int_assoc.a3_int!=gtmv(m, 2) || allocid_int_assoc.a4_int!=gtmv(m, 2) || allocid_int_assoc.a5_int!=gtmv(m, 2) || allocid_int_assoc.a6_int!=gtmv(m, 2) || allocid_int_assoc.a7_int!=gtmv(m, 2) || allocid_int_assoc.a8_int!=gtmv(m, 2) || allocid_int_assoc.a9_int!=gtmv(m, 2) || allocid_int_assoc.a10_int!=gtmv(m, 2) || allocid_int_assoc.a11_int!=gtmv(m, 2) || allocid_int_assoc.a12_int!=gtmv(m, 2) || allocid_int_assoc.a13_int!=gtmv(m, 2) || allocid_int_assoc.a14_int!=gtmv(m, 2) || allocid_int_assoc.a15_int!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en1_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en1_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en1_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en1_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t en=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en2_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en2_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en2_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en2_get( %u)\n", en);
        if(err || en!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en3_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en3_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en3_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en3_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en4_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en4_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en4_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en4_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en5_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en5_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en5_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en5_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 24);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en6_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en6_set(en);
        if(!err) ag_drv_hsp_rx_bwmap2_allocid_int_en6_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_allocid_int_en6_get( %u)\n", en);
        if(err || en!=gtmv(m, 24))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t trfc_tcnt_assoc_table=gtmv(m, 1);
        uint8_t a0_tnum=gtmv(m, 6);
        uint8_t a1_tnum=gtmv(m, 6);
        uint8_t a2_tnum=gtmv(m, 6);
        uint8_t a3_tnum=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_set( %u %u %u %u %u)\n", trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_set(trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_get( trfc_tcnt_assoc_table, &a0_tnum, &a1_tnum, &a2_tnum, &a3_tnum);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_get( %u %u %u %u %u)\n", trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(err || a0_tnum!=gtmv(m, 6) || a1_tnum!=gtmv(m, 6) || a2_tnum!=gtmv(m, 6) || a3_tnum!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_hsp_rx_bwmap2_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t i;
    uint32_t j;
    uint32_t index1_start=0;
    uint32_t index1_stop;
    uint32_t index2_start=0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t * bdmf_parm;
    const ru_reg_rec * reg;
    const ru_block_rec * blk;
    const char * enum_string = bdmfmon_enum_parm_stringval(session, 0, parm[0].value.unumber);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_trfc_allocid : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_ALLOCID); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_trfc_allocid_en3 : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_ALLOCID_EN3); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_trfc_allocid_en4 : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_ALLOCID_EN4); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_trfc_allocid_en5 : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_ALLOCID_EN5); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_trfc_allocid_en6 : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_ALLOCID_EN6); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_assoc : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_ASSOC); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en1 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN1); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en2 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN2); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en3 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN3); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en4 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN4); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en5 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN5); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_allocid_int_en6 : reg = &RU_REG(HSP_RX_BWMAP2, ALLOCID_INT_EN6); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    case bdmf_address_trfc_tcnt_assoc : reg = &RU_REG(HSP_RX_BWMAP2, TRFC_TCNT_ASSOC); blk = &RU_BLK(HSP_RX_BWMAP2); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index1")))
    {
        index1_start = bdmf_parm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count;
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index2")))
    {
        index2_start = bdmf_parm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count + 1;
    if(index1_stop > blk->addr_count)
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count);
        return BDMF_ERR_RANGE;
    }
    if(index2_stop > (reg->ram_count + 1))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count + 1);
        return BDMF_ERR_RANGE;
    }
    if(reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, 	 "(%5u) 0x%lX\n", j, (blk->addr[i] + reg->addr + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%lX\n", i, blk->addr[i]+reg->addr);
    return 0;
}

bdmfmon_handle_t ag_drv_hsp_rx_bwmap2_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_bwmap2"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_bwmap2", "hsp_rx_bwmap2", NULL);

    {
        static bdmfmon_cmd_parm_t set_trfc_allocid[]={
            BDMFMON_MAKE_PARM("trfc_allocid_table", "trfc_allocid_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en3[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en4[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en5[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en6[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_assoc[]={
            BDMFMON_MAKE_PARM("allocid_int_assoc_table", "allocid_int_assoc_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a0_int", "a0_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a1_int", "a1_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a2_int", "a2_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a3_int", "a3_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a4_int", "a4_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a5_int", "a5_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a6_int", "a6_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a7_int", "a7_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a8_int", "a8_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a9_int", "a9_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a10_int", "a10_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a11_int", "a11_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a12_int", "a12_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a13_int", "a13_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a14_int", "a14_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a15_int", "a15_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en1[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en2[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en3[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en4[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en5[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_en6[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_tcnt_assoc[]={
            BDMFMON_MAKE_PARM("trfc_tcnt_assoc_table", "trfc_tcnt_assoc_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a0_tnum", "a0_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a1_tnum", "a1_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a2_tnum", "a2_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("a3_tnum", "a3_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="trfc_allocid", .val=cli_hsp_rx_bwmap2_trfc_allocid, .parms=set_trfc_allocid },
            { .name="trfc_allocid_en3", .val=cli_hsp_rx_bwmap2_trfc_allocid_en3, .parms=set_trfc_allocid_en3 },
            { .name="trfc_allocid_en4", .val=cli_hsp_rx_bwmap2_trfc_allocid_en4, .parms=set_trfc_allocid_en4 },
            { .name="trfc_allocid_en5", .val=cli_hsp_rx_bwmap2_trfc_allocid_en5, .parms=set_trfc_allocid_en5 },
            { .name="trfc_allocid_en6", .val=cli_hsp_rx_bwmap2_trfc_allocid_en6, .parms=set_trfc_allocid_en6 },
            { .name="allocid_int_assoc", .val=cli_hsp_rx_bwmap2_allocid_int_assoc, .parms=set_allocid_int_assoc },
            { .name="allocid_int_en1", .val=cli_hsp_rx_bwmap2_allocid_int_en1, .parms=set_allocid_int_en1 },
            { .name="allocid_int_en2", .val=cli_hsp_rx_bwmap2_allocid_int_en2, .parms=set_allocid_int_en2 },
            { .name="allocid_int_en3", .val=cli_hsp_rx_bwmap2_allocid_int_en3, .parms=set_allocid_int_en3 },
            { .name="allocid_int_en4", .val=cli_hsp_rx_bwmap2_allocid_int_en4, .parms=set_allocid_int_en4 },
            { .name="allocid_int_en5", .val=cli_hsp_rx_bwmap2_allocid_int_en5, .parms=set_allocid_int_en5 },
            { .name="allocid_int_en6", .val=cli_hsp_rx_bwmap2_allocid_int_en6, .parms=set_allocid_int_en6 },
            { .name="trfc_tcnt_assoc", .val=cli_hsp_rx_bwmap2_trfc_tcnt_assoc, .parms=set_trfc_tcnt_assoc },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_bwmap2_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid[]={
            BDMFMON_MAKE_PARM("trfc_allocid_table", "trfc_allocid_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_allocid_int_assoc[]={
            BDMFMON_MAKE_PARM("allocid_int_assoc_table", "allocid_int_assoc_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_tcnt_assoc[]={
            BDMFMON_MAKE_PARM("trfc_tcnt_assoc_table", "trfc_tcnt_assoc_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="trfc_allocid", .val=cli_hsp_rx_bwmap2_trfc_allocid, .parms=set_trfc_allocid },
            { .name="trfc_allocid_en3", .val=cli_hsp_rx_bwmap2_trfc_allocid_en3, .parms=set_default },
            { .name="trfc_allocid_en4", .val=cli_hsp_rx_bwmap2_trfc_allocid_en4, .parms=set_default },
            { .name="trfc_allocid_en5", .val=cli_hsp_rx_bwmap2_trfc_allocid_en5, .parms=set_default },
            { .name="trfc_allocid_en6", .val=cli_hsp_rx_bwmap2_trfc_allocid_en6, .parms=set_default },
            { .name="allocid_int_assoc", .val=cli_hsp_rx_bwmap2_allocid_int_assoc, .parms=set_allocid_int_assoc },
            { .name="allocid_int_en1", .val=cli_hsp_rx_bwmap2_allocid_int_en1, .parms=set_default },
            { .name="allocid_int_en2", .val=cli_hsp_rx_bwmap2_allocid_int_en2, .parms=set_default },
            { .name="allocid_int_en3", .val=cli_hsp_rx_bwmap2_allocid_int_en3, .parms=set_default },
            { .name="allocid_int_en4", .val=cli_hsp_rx_bwmap2_allocid_int_en4, .parms=set_default },
            { .name="allocid_int_en5", .val=cli_hsp_rx_bwmap2_allocid_int_en5, .parms=set_default },
            { .name="allocid_int_en6", .val=cli_hsp_rx_bwmap2_allocid_int_en6, .parms=set_default },
            { .name="trfc_tcnt_assoc", .val=cli_hsp_rx_bwmap2_trfc_tcnt_assoc, .parms=set_trfc_tcnt_assoc },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_bwmap2_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_bwmap2_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="TRFC_ALLOCID" , .val=bdmf_address_trfc_allocid },
            { .name="TRFC_ALLOCID_EN3" , .val=bdmf_address_trfc_allocid_en3 },
            { .name="TRFC_ALLOCID_EN4" , .val=bdmf_address_trfc_allocid_en4 },
            { .name="TRFC_ALLOCID_EN5" , .val=bdmf_address_trfc_allocid_en5 },
            { .name="TRFC_ALLOCID_EN6" , .val=bdmf_address_trfc_allocid_en6 },
            { .name="ALLOCID_INT_ASSOC" , .val=bdmf_address_allocid_int_assoc },
            { .name="ALLOCID_INT_EN1" , .val=bdmf_address_allocid_int_en1 },
            { .name="ALLOCID_INT_EN2" , .val=bdmf_address_allocid_int_en2 },
            { .name="ALLOCID_INT_EN3" , .val=bdmf_address_allocid_int_en3 },
            { .name="ALLOCID_INT_EN4" , .val=bdmf_address_allocid_int_en4 },
            { .name="ALLOCID_INT_EN5" , .val=bdmf_address_allocid_int_en5 },
            { .name="ALLOCID_INT_EN6" , .val=bdmf_address_allocid_int_en6 },
            { .name="TRFC_TCNT_ASSOC" , .val=bdmf_address_trfc_tcnt_assoc },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_bwmap2_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

