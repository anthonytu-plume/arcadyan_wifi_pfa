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

#include "ngpon_common.h"
#include "pfb_wan10_cfg.h"

#undef VALIDATE_PARMS

bdmf_error_t ag_drv_pfb_wan10_cfg_cfg_ing_set(uint32_t cfg_ing_table, const pfb_wan10_cfg_cfg_ing *cfg_ing)
{
    uint32_t reg_ing=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cfg_ing_table >= 4) ||
       (cfg_ing->fifo_en >= _1BITS_MAX_VAL_) ||
       (cfg_ing->to_val >= _4BITS_MAX_VAL_) ||
       (cfg_ing->my_ch_addr >= _3BITS_MAX_VAL_) ||
       (cfg_ing->egr_ch_addr >= _3BITS_MAX_VAL_) ||
       (cfg_ing->egr_bb_id >= _7BITS_MAX_VAL_) ||
       (cfg_ing->wrr_val >= _4BITS_MAX_VAL_) ||
       (cfg_ing->init_addr_en >= _1BITS_MAX_VAL_) ||
       (cfg_ing->if_width >= _2BITS_MAX_VAL_) ||
       (cfg_ing->eop_en >= _1BITS_MAX_VAL_) ||
       (cfg_ing->iso_input >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, FIFO_EN, reg_ing, cfg_ing->fifo_en);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, TO_VAL, reg_ing, cfg_ing->to_val);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, MY_CH_ADDR, reg_ing, cfg_ing->my_ch_addr);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, EGR_CH_ADDR, reg_ing, cfg_ing->egr_ch_addr);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, EGR_BB_ID, reg_ing, cfg_ing->egr_bb_id);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, WRR_VAL, reg_ing, cfg_ing->wrr_val);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, INIT_ADDR_EN, reg_ing, cfg_ing->init_addr_en);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, IF_WIDTH, reg_ing, cfg_ing->if_width);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, EOP_EN, reg_ing, cfg_ing->eop_en);
    reg_ing = RU_FIELD_SET(0, PFB_WAN10_CFG, ING, ISO_INPUT, reg_ing, cfg_ing->iso_input);

    RU_REG_RAM_WRITE(0, cfg_ing_table, PFB_WAN10_CFG, ING, reg_ing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_cfg_ing_get(uint32_t cfg_ing_table, pfb_wan10_cfg_cfg_ing *cfg_ing)
{
    uint32_t reg_ing;

#ifdef VALIDATE_PARMS
    if(!cfg_ing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cfg_ing_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, cfg_ing_table, PFB_WAN10_CFG, ING, reg_ing);

    cfg_ing->fifo_en = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, FIFO_EN, reg_ing);
    cfg_ing->to_val = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, TO_VAL, reg_ing);
    cfg_ing->my_ch_addr = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, MY_CH_ADDR, reg_ing);
    cfg_ing->egr_ch_addr = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, EGR_CH_ADDR, reg_ing);
    cfg_ing->egr_bb_id = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, EGR_BB_ID, reg_ing);
    cfg_ing->wrr_val = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, WRR_VAL, reg_ing);
    cfg_ing->init_addr_en = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, INIT_ADDR_EN, reg_ing);
    cfg_ing->if_width = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, IF_WIDTH, reg_ing);
    cfg_ing->eop_en = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, EOP_EN, reg_ing);
    cfg_ing->iso_input = RU_FIELD_GET(0, PFB_WAN10_CFG, ING, ISO_INPUT, reg_ing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_egr_set(uint32_t cfg_egr_table, const pfb_wan10_cfg_egr *egr)
{
    uint32_t reg_egr=0;

#ifdef VALIDATE_PARMS
    if(!egr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cfg_egr_table >= 4) ||
       (egr->fifo_en >= _1BITS_MAX_VAL_) ||
       (egr->cr_rep_gran >= _4BITS_MAX_VAL_) ||
       (egr->my_ch_addr >= _3BITS_MAX_VAL_) ||
       (egr->ing_ch_addr >= _3BITS_MAX_VAL_) ||
       (egr->init_cr >= _4BITS_MAX_VAL_) ||
       (egr->ing_bb_id >= _7BITS_MAX_VAL_) ||
       (egr->init_addr_en >= _1BITS_MAX_VAL_) ||
       (egr->if_width >= _2BITS_MAX_VAL_) ||
       (egr->flush_en >= _1BITS_MAX_VAL_) ||
       (egr->iso_input >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, FIFO_EN, reg_egr, egr->fifo_en);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, CR_REP_GRAN, reg_egr, egr->cr_rep_gran);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, MY_CH_ADDR, reg_egr, egr->my_ch_addr);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, ING_CH_ADDR, reg_egr, egr->ing_ch_addr);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, INIT_CR, reg_egr, egr->init_cr);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, ING_BB_ID, reg_egr, egr->ing_bb_id);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, INIT_ADDR_EN, reg_egr, egr->init_addr_en);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, IF_WIDTH, reg_egr, egr->if_width);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, FLUSH_EN, reg_egr, egr->flush_en);
    reg_egr = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR, ISO_INPUT, reg_egr, egr->iso_input);

    RU_REG_RAM_WRITE(0, cfg_egr_table, PFB_WAN10_CFG, EGR, reg_egr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_egr_get(uint32_t cfg_egr_table, pfb_wan10_cfg_egr *egr)
{
    uint32_t reg_egr;

#ifdef VALIDATE_PARMS
    if(!egr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cfg_egr_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, cfg_egr_table, PFB_WAN10_CFG, EGR, reg_egr);

    egr->fifo_en = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, FIFO_EN, reg_egr);
    egr->cr_rep_gran = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, CR_REP_GRAN, reg_egr);
    egr->my_ch_addr = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, MY_CH_ADDR, reg_egr);
    egr->ing_ch_addr = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, ING_CH_ADDR, reg_egr);
    egr->init_cr = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, INIT_CR, reg_egr);
    egr->ing_bb_id = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, ING_BB_ID, reg_egr);
    egr->init_addr_en = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, INIT_ADDR_EN, reg_egr);
    egr->if_width = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, IF_WIDTH, reg_egr);
    egr->flush_en = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, FLUSH_EN, reg_egr);
    egr->iso_input = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR, ISO_INPUT, reg_egr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_gbl_set(const pfb_wan10_cfg_gbl *gbl)
{
    uint32_t reg_gbl=0;

#ifdef VALIDATE_PARMS
    if(!gbl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((gbl->arb_scheme >= _1BITS_MAX_VAL_) ||
       (gbl->route_addr_overwr_en >= _1BITS_MAX_VAL_) ||
       (gbl->src_bb_id >= _7BITS_MAX_VAL_) ||
       (gbl->src_bb_id_ovr_en >= _1BITS_MAX_VAL_) ||
       (gbl->flush_pace_timeout >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, ARB_SCHEME, reg_gbl, gbl->arb_scheme);
    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, ROUTE_ADDR_OVERWR_EN, reg_gbl, gbl->route_addr_overwr_en);
    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, SRC_BB_ID, reg_gbl, gbl->src_bb_id);
    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, SRC_BB_ID_OVR_EN, reg_gbl, gbl->src_bb_id_ovr_en);
    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, FLUSH_PACE_TIMEOUT, reg_gbl, gbl->flush_pace_timeout);
    reg_gbl = RU_FIELD_SET(0, PFB_WAN10_CFG, GBL, ROUTE_ADDR_OVERWR_VAL, reg_gbl, gbl->route_addr_overwr_val);

    RU_REG_WRITE(0, PFB_WAN10_CFG, GBL, reg_gbl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_gbl_get(pfb_wan10_cfg_gbl *gbl)
{
    uint32_t reg_gbl;

#ifdef VALIDATE_PARMS
    if(!gbl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, PFB_WAN10_CFG, GBL, reg_gbl);

    gbl->arb_scheme = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, ARB_SCHEME, reg_gbl);
    gbl->route_addr_overwr_en = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, ROUTE_ADDR_OVERWR_EN, reg_gbl);
    gbl->src_bb_id = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, SRC_BB_ID, reg_gbl);
    gbl->src_bb_id_ovr_en = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, SRC_BB_ID_OVR_EN, reg_gbl);
    gbl->flush_pace_timeout = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, FLUSH_PACE_TIMEOUT, reg_gbl);
    gbl->route_addr_overwr_val = RU_FIELD_GET(0, PFB_WAN10_CFG, GBL, ROUTE_ADDR_OVERWR_VAL, reg_gbl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_ing_pwire_set(uint32_t ing_pwire_table, uint8_t mask, uint8_t to_val, uint8_t ing_spare_cfg, uint16_t pwire_val)
{
    uint32_t reg_ing_pwire=0;

#ifdef VALIDATE_PARMS
    if((ing_pwire_table >= 4) ||
       (mask >= _4BITS_MAX_VAL_) ||
       (to_val >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ing_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_PWIRE, MASK, reg_ing_pwire, mask);
    reg_ing_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_PWIRE, TO_VAL, reg_ing_pwire, to_val);
    reg_ing_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_PWIRE, ING_SPARE_CFG, reg_ing_pwire, ing_spare_cfg);
    reg_ing_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_PWIRE, PWIRE_VAL, reg_ing_pwire, pwire_val);

    RU_REG_RAM_WRITE(0, ing_pwire_table, PFB_WAN10_CFG, ING_PWIRE, reg_ing_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_ing_pwire_get(uint32_t ing_pwire_table, uint8_t *mask, uint8_t *to_val, uint8_t *ing_spare_cfg, uint16_t *pwire_val)
{
    uint32_t reg_ing_pwire;

#ifdef VALIDATE_PARMS
    if(!mask || !to_val || !ing_spare_cfg || !pwire_val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ing_pwire_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ing_pwire_table, PFB_WAN10_CFG, ING_PWIRE, reg_ing_pwire);

    *mask = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_PWIRE, MASK, reg_ing_pwire);
    *to_val = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_PWIRE, TO_VAL, reg_ing_pwire);
    *ing_spare_cfg = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_PWIRE, ING_SPARE_CFG, reg_ing_pwire);
    *pwire_val = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_PWIRE, PWIRE_VAL, reg_ing_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_egr_pwire_set(uint32_t egr_pwire_table, uint8_t mask, uint8_t to_val, uint8_t egr_spare_cfg, uint16_t pwire_val)
{
    uint32_t reg_egr_pwire=0;

#ifdef VALIDATE_PARMS
    if((egr_pwire_table >= 4) ||
       (mask >= _4BITS_MAX_VAL_) ||
       (to_val >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_egr_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR_PWIRE, MASK, reg_egr_pwire, mask);
    reg_egr_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR_PWIRE, TO_VAL, reg_egr_pwire, to_val);
    reg_egr_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR_PWIRE, EGR_SPARE_CFG, reg_egr_pwire, egr_spare_cfg);
    reg_egr_pwire = RU_FIELD_SET(0, PFB_WAN10_CFG, EGR_PWIRE, PWIRE_VAL, reg_egr_pwire, pwire_val);

    RU_REG_RAM_WRITE(0, egr_pwire_table, PFB_WAN10_CFG, EGR_PWIRE, reg_egr_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_egr_pwire_get(uint32_t egr_pwire_table, uint8_t *mask, uint8_t *to_val, uint8_t *egr_spare_cfg, uint16_t *pwire_val)
{
    uint32_t reg_egr_pwire;

#ifdef VALIDATE_PARMS
    if(!mask || !to_val || !egr_spare_cfg || !pwire_val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((egr_pwire_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, egr_pwire_table, PFB_WAN10_CFG, EGR_PWIRE, reg_egr_pwire);

    *mask = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR_PWIRE, MASK, reg_egr_pwire);
    *to_val = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR_PWIRE, TO_VAL, reg_egr_pwire);
    *egr_spare_cfg = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR_PWIRE, EGR_SPARE_CFG, reg_egr_pwire);
    *pwire_val = RU_FIELD_GET(0, PFB_WAN10_CFG, EGR_PWIRE, PWIRE_VAL, reg_egr_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_ing_eop_mask_set(uint32_t ing_eop_mask_table, uint16_t mask, uint16_t eop_msb_mask)
{
    uint32_t reg_ing_eop_mask=0;

#ifdef VALIDATE_PARMS
    if((ing_eop_mask_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ing_eop_mask = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_EOP_MASK, MASK, reg_ing_eop_mask, mask);
    reg_ing_eop_mask = RU_FIELD_SET(0, PFB_WAN10_CFG, ING_EOP_MASK, EOP_MSB_MASK, reg_ing_eop_mask, eop_msb_mask);

    RU_REG_RAM_WRITE(0, ing_eop_mask_table, PFB_WAN10_CFG, ING_EOP_MASK, reg_ing_eop_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_cfg_ing_eop_mask_get(uint32_t ing_eop_mask_table, uint16_t *mask, uint16_t *eop_msb_mask)
{
    uint32_t reg_ing_eop_mask;

#ifdef VALIDATE_PARMS
    if(!mask || !eop_msb_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ing_eop_mask_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ing_eop_mask_table, PFB_WAN10_CFG, ING_EOP_MASK, reg_ing_eop_mask);

    *mask = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_EOP_MASK, MASK, reg_ing_eop_mask);
    *eop_msb_mask = RU_FIELD_GET(0, PFB_WAN10_CFG, ING_EOP_MASK, EOP_MSB_MASK, reg_ing_eop_mask);

    return BDMF_ERR_OK;
}


