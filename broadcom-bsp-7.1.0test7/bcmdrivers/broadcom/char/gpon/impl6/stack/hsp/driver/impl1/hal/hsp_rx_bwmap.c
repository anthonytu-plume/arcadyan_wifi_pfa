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
#include "hsp_rx_bwmap.h"

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_set(uint32_t trfc_allocid_table, uint16_t value)
{
    uint32_t reg_trfc_allocid=0;

#ifdef VALIDATE_PARMS
    if((trfc_allocid_table >= 40) ||
       (value >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trfc_allocid = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_ALLOCID, VALUE, reg_trfc_allocid, value);

    RU_REG_RAM_WRITE(0, trfc_allocid_table, HSP_RX_BWMAP, TRFC_ALLOCID, reg_trfc_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_get(uint32_t trfc_allocid_table, uint16_t *value)
{
    uint32_t reg_trfc_allocid;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((trfc_allocid_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, trfc_allocid_table, HSP_RX_BWMAP, TRFC_ALLOCID, reg_trfc_allocid);

    *value = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_ALLOCID, VALUE, reg_trfc_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_allocid_set(uint32_t rngng_allocid_table, uint16_t value)
{
    uint32_t reg_rngng_allocid=0;

#ifdef VALIDATE_PARMS
    if((rngng_allocid_table >= 4) ||
       (value >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rngng_allocid = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_ALLOCID, VALUE, reg_rngng_allocid, value);

    RU_REG_RAM_WRITE(0, rngng_allocid_table, HSP_RX_BWMAP, RNGNG_ALLOCID, reg_rngng_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_allocid_get(uint32_t rngng_allocid_table, uint16_t *value)
{
    uint32_t reg_rngng_allocid;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((rngng_allocid_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, rngng_allocid_table, HSP_RX_BWMAP, RNGNG_ALLOCID, reg_rngng_allocid);

    *value = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_ALLOCID, VALUE, reg_rngng_allocid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set(uint32_t en)
{
    uint32_t reg_trfc_allocid_en1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_trfc_allocid_en1 = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN1, EN, reg_trfc_allocid_en1, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN1, reg_trfc_allocid_en1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_en1_get(uint32_t *en)
{
    uint32_t reg_trfc_allocid_en1;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN1, reg_trfc_allocid_en1);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN1, EN, reg_trfc_allocid_en1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set(uint8_t en)
{
    uint32_t reg_trfc_allocid_en2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_trfc_allocid_en2 = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN2, EN, reg_trfc_allocid_en2, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN2, reg_trfc_allocid_en2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_allocid_en2_get(uint8_t *en)
{
    uint32_t reg_trfc_allocid_en2;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN2, reg_trfc_allocid_en2);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_ALLOCID_EN2, EN, reg_trfc_allocid_en2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_allocid_en_set(uint8_t en)
{
    uint32_t reg_rngng_allocid_en=0;

#ifdef VALIDATE_PARMS
    if((en >= _4BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rngng_allocid_en = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_ALLOCID_EN, EN, reg_rngng_allocid_en, en);

    RU_REG_WRITE(0, HSP_RX_BWMAP, RNGNG_ALLOCID_EN, reg_rngng_allocid_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_allocid_en_get(uint8_t *en)
{
    uint32_t reg_rngng_allocid_en;

#ifdef VALIDATE_PARMS
    if(!en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP, RNGNG_ALLOCID_EN, reg_rngng_allocid_en);

    *en = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_ALLOCID_EN, EN, reg_rngng_allocid_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_set(uint32_t trfc_tcnt_assoc_table, uint8_t a0_tnum, uint8_t a1_tnum, uint8_t a2_tnum, uint8_t a3_tnum)
{
    uint32_t reg_trfc_tcnt_assoc=0;

#ifdef VALIDATE_PARMS
    if((trfc_tcnt_assoc_table >= 10) ||
       (a0_tnum >= _6BITS_MAX_VAL_) ||
       (a1_tnum >= _6BITS_MAX_VAL_) ||
       (a2_tnum >= _6BITS_MAX_VAL_) ||
       (a3_tnum >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A0_TNUM, reg_trfc_tcnt_assoc, a0_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A1_TNUM, reg_trfc_tcnt_assoc, a1_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A2_TNUM, reg_trfc_tcnt_assoc, a2_tnum);
    reg_trfc_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A3_TNUM, reg_trfc_tcnt_assoc, a3_tnum);

    RU_REG_RAM_WRITE(0, trfc_tcnt_assoc_table, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, reg_trfc_tcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_get(uint32_t trfc_tcnt_assoc_table, uint8_t *a0_tnum, uint8_t *a1_tnum, uint8_t *a2_tnum, uint8_t *a3_tnum)
{
    uint32_t reg_trfc_tcnt_assoc;

#ifdef VALIDATE_PARMS
    if(!a0_tnum || !a1_tnum || !a2_tnum || !a3_tnum)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((trfc_tcnt_assoc_table >= 10))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, trfc_tcnt_assoc_table, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, reg_trfc_tcnt_assoc);

    *a0_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A0_TNUM, reg_trfc_tcnt_assoc);
    *a1_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A1_TNUM, reg_trfc_tcnt_assoc);
    *a2_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A2_TNUM, reg_trfc_tcnt_assoc);
    *a3_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, TRFC_TCNT_ASSOC, A3_TNUM, reg_trfc_tcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_set(uint8_t rng_a0_tnum, uint8_t rng_a1_tnum, uint8_t rng_a2_tnum, uint8_t rng_a3_tnum)
{
    uint32_t reg_rngng_tcnt_assoc=0;

#ifdef VALIDATE_PARMS
    if((rng_a0_tnum >= _6BITS_MAX_VAL_) ||
       (rng_a1_tnum >= _6BITS_MAX_VAL_) ||
       (rng_a2_tnum >= _6BITS_MAX_VAL_) ||
       (rng_a3_tnum >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rngng_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A0_TNUM, reg_rngng_tcnt_assoc, rng_a0_tnum);
    reg_rngng_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A1_TNUM, reg_rngng_tcnt_assoc, rng_a1_tnum);
    reg_rngng_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A2_TNUM, reg_rngng_tcnt_assoc, rng_a2_tnum);
    reg_rngng_tcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A3_TNUM, reg_rngng_tcnt_assoc, rng_a3_tnum);

    RU_REG_WRITE(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, reg_rngng_tcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_get(uint8_t *rng_a0_tnum, uint8_t *rng_a1_tnum, uint8_t *rng_a2_tnum, uint8_t *rng_a3_tnum)
{
    uint32_t reg_rngng_tcnt_assoc;

#ifdef VALIDATE_PARMS
    if(!rng_a0_tnum || !rng_a1_tnum || !rng_a2_tnum || !rng_a3_tnum)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, reg_rngng_tcnt_assoc);

    *rng_a0_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A0_TNUM, reg_rngng_tcnt_assoc);
    *rng_a1_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A1_TNUM, reg_rngng_tcnt_assoc);
    *rng_a2_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A2_TNUM, reg_rngng_tcnt_assoc);
    *rng_a3_tnum = RU_FIELD_GET(0, HSP_RX_BWMAP, RNGNG_TCNT_ASSOC, RNG_A3_TNUM, reg_rngng_tcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_bwcnt_assoc_set(uint8_t cnt9_assoc, uint8_t cnt10_assoc, uint8_t cnt11_assoc, uint8_t cnt12_assoc)
{
    uint32_t reg_bwcnt_assoc=0;

#ifdef VALIDATE_PARMS
    if((cnt9_assoc >= _6BITS_MAX_VAL_) ||
       (cnt10_assoc >= _6BITS_MAX_VAL_) ||
       (cnt11_assoc >= _6BITS_MAX_VAL_) ||
       (cnt12_assoc >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bwcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT9_ASSOC, reg_bwcnt_assoc, cnt9_assoc);
    reg_bwcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT10_ASSOC, reg_bwcnt_assoc, cnt10_assoc);
    reg_bwcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT11_ASSOC, reg_bwcnt_assoc, cnt11_assoc);
    reg_bwcnt_assoc = RU_FIELD_SET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT12_ASSOC, reg_bwcnt_assoc, cnt12_assoc);

    RU_REG_WRITE(0, HSP_RX_BWMAP, BWCNT_ASSOC, reg_bwcnt_assoc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_bwmap_bwcnt_assoc_get(uint8_t *cnt9_assoc, uint8_t *cnt10_assoc, uint8_t *cnt11_assoc, uint8_t *cnt12_assoc)
{
    uint32_t reg_bwcnt_assoc;

#ifdef VALIDATE_PARMS
    if(!cnt9_assoc || !cnt10_assoc || !cnt11_assoc || !cnt12_assoc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_BWMAP, BWCNT_ASSOC, reg_bwcnt_assoc);

    *cnt9_assoc = RU_FIELD_GET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT9_ASSOC, reg_bwcnt_assoc);
    *cnt10_assoc = RU_FIELD_GET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT10_ASSOC, reg_bwcnt_assoc);
    *cnt11_assoc = RU_FIELD_GET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT11_ASSOC, reg_bwcnt_assoc);
    *cnt12_assoc = RU_FIELD_GET(0, HSP_RX_BWMAP, BWCNT_ASSOC, CNT12_ASSOC, reg_bwcnt_assoc);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_trfc_allocid,
    bdmf_address_rngng_allocid,
    bdmf_address_trfc_allocid_en1,
    bdmf_address_trfc_allocid_en2,
    bdmf_address_rngng_allocid_en,
    bdmf_address_trfc_tcnt_assoc,
    bdmf_address_rngng_tcnt_assoc,
    bdmf_address_bwcnt_assoc,
}
bdmf_address;

static int bcm_hsp_rx_bwmap_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_bwmap_trfc_allocid:
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_bwmap_rngng_allocid:
        err = ag_drv_hsp_rx_bwmap_rngng_allocid_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_bwmap_trfc_allocid_en1:
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap_trfc_allocid_en2:
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap_rngng_allocid_en:
        err = ag_drv_hsp_rx_bwmap_rngng_allocid_en_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_bwmap_trfc_tcnt_assoc:
        err = ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_hsp_rx_bwmap_rngng_tcnt_assoc:
        err = ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_hsp_rx_bwmap_bwcnt_assoc:
        err = ag_drv_hsp_rx_bwmap_bwcnt_assoc_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_bwmap_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_bwmap_trfc_allocid:
    {
        uint16_t value;
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_bwmap_rngng_allocid:
    {
        uint16_t value;
        err = ag_drv_hsp_rx_bwmap_rngng_allocid_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_bwmap_trfc_allocid_en1:
    {
        uint32_t en;
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_en1_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap_trfc_allocid_en2:
    {
        uint8_t en;
        err = ag_drv_hsp_rx_bwmap_trfc_allocid_en2_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap_rngng_allocid_en:
    {
        uint8_t en;
        err = ag_drv_hsp_rx_bwmap_rngng_allocid_en_get(&en);
        bdmf_session_print(session, "en = %u (0x%x)\n", en, en);
        break;
    }
    case cli_hsp_rx_bwmap_trfc_tcnt_assoc:
    {
        uint8_t a0_tnum;
        uint8_t a1_tnum;
        uint8_t a2_tnum;
        uint8_t a3_tnum;
        err = ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_get(parm[1].value.unumber, &a0_tnum, &a1_tnum, &a2_tnum, &a3_tnum);
        bdmf_session_print(session, "a0_tnum = %u (0x%x)\n", a0_tnum, a0_tnum);
        bdmf_session_print(session, "a1_tnum = %u (0x%x)\n", a1_tnum, a1_tnum);
        bdmf_session_print(session, "a2_tnum = %u (0x%x)\n", a2_tnum, a2_tnum);
        bdmf_session_print(session, "a3_tnum = %u (0x%x)\n", a3_tnum, a3_tnum);
        break;
    }
    case cli_hsp_rx_bwmap_rngng_tcnt_assoc:
    {
        uint8_t rng_a0_tnum;
        uint8_t rng_a1_tnum;
        uint8_t rng_a2_tnum;
        uint8_t rng_a3_tnum;
        err = ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_get(&rng_a0_tnum, &rng_a1_tnum, &rng_a2_tnum, &rng_a3_tnum);
        bdmf_session_print(session, "rng_a0_tnum = %u (0x%x)\n", rng_a0_tnum, rng_a0_tnum);
        bdmf_session_print(session, "rng_a1_tnum = %u (0x%x)\n", rng_a1_tnum, rng_a1_tnum);
        bdmf_session_print(session, "rng_a2_tnum = %u (0x%x)\n", rng_a2_tnum, rng_a2_tnum);
        bdmf_session_print(session, "rng_a3_tnum = %u (0x%x)\n", rng_a3_tnum, rng_a3_tnum);
        break;
    }
    case cli_hsp_rx_bwmap_bwcnt_assoc:
    {
        uint8_t cnt9_assoc;
        uint8_t cnt10_assoc;
        uint8_t cnt11_assoc;
        uint8_t cnt12_assoc;
        err = ag_drv_hsp_rx_bwmap_bwcnt_assoc_get(&cnt9_assoc, &cnt10_assoc, &cnt11_assoc, &cnt12_assoc);
        bdmf_session_print(session, "cnt9_assoc = %u (0x%x)\n", cnt9_assoc, cnt9_assoc);
        bdmf_session_print(session, "cnt10_assoc = %u (0x%x)\n", cnt10_assoc, cnt10_assoc);
        bdmf_session_print(session, "cnt11_assoc = %u (0x%x)\n", cnt11_assoc, cnt11_assoc);
        bdmf_session_print(session, "cnt12_assoc = %u (0x%x)\n", cnt12_assoc, cnt12_assoc);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_bwmap_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t trfc_allocid_table=gtmv(m, 3);
        uint16_t value=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_set( %u %u)\n", trfc_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_set(trfc_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_get( trfc_allocid_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_get( %u %u)\n", trfc_allocid_table, value);
        if(err || value!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t rngng_allocid_table=gtmv(m, 2);
        uint16_t value=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_allocid_set( %u %u)\n", rngng_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_allocid_set(rngng_allocid_table, value);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_allocid_get( rngng_allocid_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_allocid_get( %u %u)\n", rngng_allocid_table, value);
        if(err || value!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t en=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set(en);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_en1_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_en1_get( %u)\n", en);
        if(err || en!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t en=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set(en);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_allocid_en2_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_allocid_en2_get( %u)\n", en);
        if(err || en!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t en=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_allocid_en_set( %u)\n", en);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_allocid_en_set(en);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_allocid_en_get( &en);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_allocid_en_get( %u)\n", en);
        if(err || en!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t trfc_tcnt_assoc_table=gtmv(m, 1);
        uint8_t a0_tnum=gtmv(m, 6);
        uint8_t a1_tnum=gtmv(m, 6);
        uint8_t a2_tnum=gtmv(m, 6);
        uint8_t a3_tnum=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_set( %u %u %u %u %u)\n", trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_set(trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_get( trfc_tcnt_assoc_table, &a0_tnum, &a1_tnum, &a2_tnum, &a3_tnum);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_get( %u %u %u %u %u)\n", trfc_tcnt_assoc_table, a0_tnum, a1_tnum, a2_tnum, a3_tnum);
        if(err || a0_tnum!=gtmv(m, 6) || a1_tnum!=gtmv(m, 6) || a2_tnum!=gtmv(m, 6) || a3_tnum!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t rng_a0_tnum=gtmv(m, 6);
        uint8_t rng_a1_tnum=gtmv(m, 6);
        uint8_t rng_a2_tnum=gtmv(m, 6);
        uint8_t rng_a3_tnum=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_set( %u %u %u %u)\n", rng_a0_tnum, rng_a1_tnum, rng_a2_tnum, rng_a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_set(rng_a0_tnum, rng_a1_tnum, rng_a2_tnum, rng_a3_tnum);
        if(!err) ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_get( &rng_a0_tnum, &rng_a1_tnum, &rng_a2_tnum, &rng_a3_tnum);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_rngng_tcnt_assoc_get( %u %u %u %u)\n", rng_a0_tnum, rng_a1_tnum, rng_a2_tnum, rng_a3_tnum);
        if(err || rng_a0_tnum!=gtmv(m, 6) || rng_a1_tnum!=gtmv(m, 6) || rng_a2_tnum!=gtmv(m, 6) || rng_a3_tnum!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cnt9_assoc=gtmv(m, 6);
        uint8_t cnt10_assoc=gtmv(m, 6);
        uint8_t cnt11_assoc=gtmv(m, 6);
        uint8_t cnt12_assoc=gtmv(m, 6);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_bwcnt_assoc_set( %u %u %u %u)\n", cnt9_assoc, cnt10_assoc, cnt11_assoc, cnt12_assoc);
        if(!err) ag_drv_hsp_rx_bwmap_bwcnt_assoc_set(cnt9_assoc, cnt10_assoc, cnt11_assoc, cnt12_assoc);
        if(!err) ag_drv_hsp_rx_bwmap_bwcnt_assoc_get( &cnt9_assoc, &cnt10_assoc, &cnt11_assoc, &cnt12_assoc);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_bwmap_bwcnt_assoc_get( %u %u %u %u)\n", cnt9_assoc, cnt10_assoc, cnt11_assoc, cnt12_assoc);
        if(err || cnt9_assoc!=gtmv(m, 6) || cnt10_assoc!=gtmv(m, 6) || cnt11_assoc!=gtmv(m, 6) || cnt12_assoc!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_hsp_rx_bwmap_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_trfc_allocid : reg = &RU_REG(HSP_RX_BWMAP, TRFC_ALLOCID); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_rngng_allocid : reg = &RU_REG(HSP_RX_BWMAP, RNGNG_ALLOCID); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_trfc_allocid_en1 : reg = &RU_REG(HSP_RX_BWMAP, TRFC_ALLOCID_EN1); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_trfc_allocid_en2 : reg = &RU_REG(HSP_RX_BWMAP, TRFC_ALLOCID_EN2); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_rngng_allocid_en : reg = &RU_REG(HSP_RX_BWMAP, RNGNG_ALLOCID_EN); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_trfc_tcnt_assoc : reg = &RU_REG(HSP_RX_BWMAP, TRFC_TCNT_ASSOC); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_rngng_tcnt_assoc : reg = &RU_REG(HSP_RX_BWMAP, RNGNG_TCNT_ASSOC); blk = &RU_BLK(HSP_RX_BWMAP); break;
    case bdmf_address_bwcnt_assoc : reg = &RU_REG(HSP_RX_BWMAP, BWCNT_ASSOC); blk = &RU_BLK(HSP_RX_BWMAP); break;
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

bdmfmon_handle_t ag_drv_hsp_rx_bwmap_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_bwmap"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_bwmap", "hsp_rx_bwmap", NULL);

    {
        static bdmfmon_cmd_parm_t set_trfc_allocid[]={
            BDMFMON_MAKE_PARM("trfc_allocid_table", "trfc_allocid_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_rngng_allocid[]={
            BDMFMON_MAKE_PARM("rngng_allocid_table", "rngng_allocid_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en1[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_allocid_en2[]={
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_rngng_allocid_en[]={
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
        static bdmfmon_cmd_parm_t set_rngng_tcnt_assoc[]={
            BDMFMON_MAKE_PARM("rng_a0_tnum", "rng_a0_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rng_a1_tnum", "rng_a1_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rng_a2_tnum", "rng_a2_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("rng_a3_tnum", "rng_a3_tnum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bwcnt_assoc[]={
            BDMFMON_MAKE_PARM("cnt9_assoc", "cnt9_assoc", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt10_assoc", "cnt10_assoc", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt11_assoc", "cnt11_assoc", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt12_assoc", "cnt12_assoc", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="trfc_allocid", .val=cli_hsp_rx_bwmap_trfc_allocid, .parms=set_trfc_allocid },
            { .name="rngng_allocid", .val=cli_hsp_rx_bwmap_rngng_allocid, .parms=set_rngng_allocid },
            { .name="trfc_allocid_en1", .val=cli_hsp_rx_bwmap_trfc_allocid_en1, .parms=set_trfc_allocid_en1 },
            { .name="trfc_allocid_en2", .val=cli_hsp_rx_bwmap_trfc_allocid_en2, .parms=set_trfc_allocid_en2 },
            { .name="rngng_allocid_en", .val=cli_hsp_rx_bwmap_rngng_allocid_en, .parms=set_rngng_allocid_en },
            { .name="trfc_tcnt_assoc", .val=cli_hsp_rx_bwmap_trfc_tcnt_assoc, .parms=set_trfc_tcnt_assoc },
            { .name="rngng_tcnt_assoc", .val=cli_hsp_rx_bwmap_rngng_tcnt_assoc, .parms=set_rngng_tcnt_assoc },
            { .name="bwcnt_assoc", .val=cli_hsp_rx_bwmap_bwcnt_assoc, .parms=set_bwcnt_assoc },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_bwmap_cli_set,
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
        static bdmfmon_cmd_parm_t set_rngng_allocid[]={
            BDMFMON_MAKE_PARM("rngng_allocid_table", "rngng_allocid_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_trfc_tcnt_assoc[]={
            BDMFMON_MAKE_PARM("trfc_tcnt_assoc_table", "trfc_tcnt_assoc_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="trfc_allocid", .val=cli_hsp_rx_bwmap_trfc_allocid, .parms=set_trfc_allocid },
            { .name="rngng_allocid", .val=cli_hsp_rx_bwmap_rngng_allocid, .parms=set_rngng_allocid },
            { .name="trfc_allocid_en1", .val=cli_hsp_rx_bwmap_trfc_allocid_en1, .parms=set_default },
            { .name="trfc_allocid_en2", .val=cli_hsp_rx_bwmap_trfc_allocid_en2, .parms=set_default },
            { .name="rngng_allocid_en", .val=cli_hsp_rx_bwmap_rngng_allocid_en, .parms=set_default },
            { .name="trfc_tcnt_assoc", .val=cli_hsp_rx_bwmap_trfc_tcnt_assoc, .parms=set_trfc_tcnt_assoc },
            { .name="rngng_tcnt_assoc", .val=cli_hsp_rx_bwmap_rngng_tcnt_assoc, .parms=set_default },
            { .name="bwcnt_assoc", .val=cli_hsp_rx_bwmap_bwcnt_assoc, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_bwmap_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_bwmap_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="TRFC_ALLOCID" , .val=bdmf_address_trfc_allocid },
            { .name="RNGNG_ALLOCID" , .val=bdmf_address_rngng_allocid },
            { .name="TRFC_ALLOCID_EN1" , .val=bdmf_address_trfc_allocid_en1 },
            { .name="TRFC_ALLOCID_EN2" , .val=bdmf_address_trfc_allocid_en2 },
            { .name="RNGNG_ALLOCID_EN" , .val=bdmf_address_rngng_allocid_en },
            { .name="TRFC_TCNT_ASSOC" , .val=bdmf_address_trfc_tcnt_assoc },
            { .name="RNGNG_TCNT_ASSOC" , .val=bdmf_address_rngng_tcnt_assoc },
            { .name="BWCNT_ASSOC" , .val=bdmf_address_bwcnt_assoc },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_bwmap_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

