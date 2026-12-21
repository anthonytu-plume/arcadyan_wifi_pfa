/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#include "drivers_xxv_onu_ag.h"
#include "drv_wan50_pfb_wan50_cfg_ag.h"
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_set(uint8_t i, const wan50_cfg_pfb_cfg_ing *pfb_cfg_ing)
{
    uint32_t reg_pfb_cfg_ing=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_ing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4) ||
       (pfb_cfg_ing->fifo_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_ing->to_val >= _4BITS_MAX_VAL_) ||
       (pfb_cfg_ing->my_ch_addr >= _3BITS_MAX_VAL_) ||
       (pfb_cfg_ing->egr_ch_addr >= _3BITS_MAX_VAL_) ||
       (pfb_cfg_ing->egr_bb_id >= _7BITS_MAX_VAL_) ||
       (pfb_cfg_ing->wrr_val >= _4BITS_MAX_VAL_) ||
       (pfb_cfg_ing->init_addr_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_ing->if_width >= _2BITS_MAX_VAL_) ||
       (pfb_cfg_ing->eop_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_ing->iso_input >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, FIFO_EN, reg_pfb_cfg_ing, pfb_cfg_ing->fifo_en);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, TO_VAL, reg_pfb_cfg_ing, pfb_cfg_ing->to_val);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, MY_CH_ADDR, reg_pfb_cfg_ing, pfb_cfg_ing->my_ch_addr);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, EGR_CH_ADDR, reg_pfb_cfg_ing, pfb_cfg_ing->egr_ch_addr);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, EGR_BB_ID, reg_pfb_cfg_ing, pfb_cfg_ing->egr_bb_id);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, WRR_VAL, reg_pfb_cfg_ing, pfb_cfg_ing->wrr_val);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, INIT_ADDR_EN, reg_pfb_cfg_ing, pfb_cfg_ing->init_addr_en);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, IF_WIDTH, reg_pfb_cfg_ing, pfb_cfg_ing->if_width);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, EOP_EN, reg_pfb_cfg_ing, pfb_cfg_ing->eop_en);
    reg_pfb_cfg_ing = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING, ISO_INPUT, reg_pfb_cfg_ing, pfb_cfg_ing->iso_input);

    RU_REG_RAM_WRITE(0, i, WAN50_CFG, PFB_CFG_ING, reg_pfb_cfg_ing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_get(uint8_t i, wan50_cfg_pfb_cfg_ing *pfb_cfg_ing)
{
    uint32_t reg_pfb_cfg_ing=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_ing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_CFG, PFB_CFG_ING, reg_pfb_cfg_ing);

    pfb_cfg_ing->fifo_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, FIFO_EN, reg_pfb_cfg_ing);
    pfb_cfg_ing->to_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, TO_VAL, reg_pfb_cfg_ing);
    pfb_cfg_ing->my_ch_addr = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, MY_CH_ADDR, reg_pfb_cfg_ing);
    pfb_cfg_ing->egr_ch_addr = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, EGR_CH_ADDR, reg_pfb_cfg_ing);
    pfb_cfg_ing->egr_bb_id = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, EGR_BB_ID, reg_pfb_cfg_ing);
    pfb_cfg_ing->wrr_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, WRR_VAL, reg_pfb_cfg_ing);
    pfb_cfg_ing->init_addr_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, INIT_ADDR_EN, reg_pfb_cfg_ing);
    pfb_cfg_ing->if_width = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, IF_WIDTH, reg_pfb_cfg_ing);
    pfb_cfg_ing->eop_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, EOP_EN, reg_pfb_cfg_ing);
    pfb_cfg_ing->iso_input = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING, ISO_INPUT, reg_pfb_cfg_ing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_set(uint8_t i, const wan50_cfg_pfb_cfg_egr *pfb_cfg_egr)
{
    uint32_t reg_pfb_cfg_egr=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_egr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4) ||
       (pfb_cfg_egr->fifo_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_egr->cr_rep_gran >= _4BITS_MAX_VAL_) ||
       (pfb_cfg_egr->my_ch_addr >= _3BITS_MAX_VAL_) ||
       (pfb_cfg_egr->ing_ch_addr >= _3BITS_MAX_VAL_) ||
       (pfb_cfg_egr->init_cr >= _4BITS_MAX_VAL_) ||
       (pfb_cfg_egr->ing_bb_id >= _7BITS_MAX_VAL_) ||
       (pfb_cfg_egr->init_addr_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_egr->if_width >= _2BITS_MAX_VAL_) ||
       (pfb_cfg_egr->flush_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_egr->iso_input >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, FIFO_EN, reg_pfb_cfg_egr, pfb_cfg_egr->fifo_en);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, CR_REP_GRAN, reg_pfb_cfg_egr, pfb_cfg_egr->cr_rep_gran);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, MY_CH_ADDR, reg_pfb_cfg_egr, pfb_cfg_egr->my_ch_addr);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, ING_CH_ADDR, reg_pfb_cfg_egr, pfb_cfg_egr->ing_ch_addr);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, INIT_CR, reg_pfb_cfg_egr, pfb_cfg_egr->init_cr);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, ING_BB_ID, reg_pfb_cfg_egr, pfb_cfg_egr->ing_bb_id);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, INIT_ADDR_EN, reg_pfb_cfg_egr, pfb_cfg_egr->init_addr_en);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, IF_WIDTH, reg_pfb_cfg_egr, pfb_cfg_egr->if_width);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, FLUSH_EN, reg_pfb_cfg_egr, pfb_cfg_egr->flush_en);
    reg_pfb_cfg_egr = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR, ISO_INPUT, reg_pfb_cfg_egr, pfb_cfg_egr->iso_input);

    RU_REG_RAM_WRITE(0, i, WAN50_CFG, PFB_CFG_EGR, reg_pfb_cfg_egr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_get(uint8_t i, wan50_cfg_pfb_cfg_egr *pfb_cfg_egr)
{
    uint32_t reg_pfb_cfg_egr=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_egr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_CFG, PFB_CFG_EGR, reg_pfb_cfg_egr);

    pfb_cfg_egr->fifo_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, FIFO_EN, reg_pfb_cfg_egr);
    pfb_cfg_egr->cr_rep_gran = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, CR_REP_GRAN, reg_pfb_cfg_egr);
    pfb_cfg_egr->my_ch_addr = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, MY_CH_ADDR, reg_pfb_cfg_egr);
    pfb_cfg_egr->ing_ch_addr = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, ING_CH_ADDR, reg_pfb_cfg_egr);
    pfb_cfg_egr->init_cr = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, INIT_CR, reg_pfb_cfg_egr);
    pfb_cfg_egr->ing_bb_id = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, ING_BB_ID, reg_pfb_cfg_egr);
    pfb_cfg_egr->init_addr_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, INIT_ADDR_EN, reg_pfb_cfg_egr);
    pfb_cfg_egr->if_width = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, IF_WIDTH, reg_pfb_cfg_egr);
    pfb_cfg_egr->flush_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, FLUSH_EN, reg_pfb_cfg_egr);
    pfb_cfg_egr->iso_input = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR, ISO_INPUT, reg_pfb_cfg_egr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_gbl_set(const wan50_cfg_pfb_cfg_gbl *pfb_cfg_gbl)
{
    uint32_t reg_pfb_cfg_gbl=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_gbl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pfb_cfg_gbl->arb_scheme >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_gbl->route_addr_overwr_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_gbl->src_bb_id >= _7BITS_MAX_VAL_) ||
       (pfb_cfg_gbl->src_bb_id_ovr_en >= _1BITS_MAX_VAL_) ||
       (pfb_cfg_gbl->flush_pace_timeout >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, ARB_SCHEME, reg_pfb_cfg_gbl, pfb_cfg_gbl->arb_scheme);
    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, ROUTE_ADDR_OVERWR_EN, reg_pfb_cfg_gbl, pfb_cfg_gbl->route_addr_overwr_en);
    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, SRC_BB_ID, reg_pfb_cfg_gbl, pfb_cfg_gbl->src_bb_id);
    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, SRC_BB_ID_OVR_EN, reg_pfb_cfg_gbl, pfb_cfg_gbl->src_bb_id_ovr_en);
    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, FLUSH_PACE_TIMEOUT, reg_pfb_cfg_gbl, pfb_cfg_gbl->flush_pace_timeout);
    reg_pfb_cfg_gbl = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_GBL, ROUTE_ADDR_OVERWR_VAL, reg_pfb_cfg_gbl, pfb_cfg_gbl->route_addr_overwr_val);

    RU_REG_WRITE(0, WAN50_CFG, PFB_CFG_GBL, reg_pfb_cfg_gbl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_gbl_get(wan50_cfg_pfb_cfg_gbl *pfb_cfg_gbl)
{
    uint32_t reg_pfb_cfg_gbl=0;

#ifdef VALIDATE_PARMS
    if(!pfb_cfg_gbl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN50_CFG, PFB_CFG_GBL, reg_pfb_cfg_gbl);

    pfb_cfg_gbl->arb_scheme = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, ARB_SCHEME, reg_pfb_cfg_gbl);
    pfb_cfg_gbl->route_addr_overwr_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, ROUTE_ADDR_OVERWR_EN, reg_pfb_cfg_gbl);
    pfb_cfg_gbl->src_bb_id = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, SRC_BB_ID, reg_pfb_cfg_gbl);
    pfb_cfg_gbl->src_bb_id_ovr_en = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, SRC_BB_ID_OVR_EN, reg_pfb_cfg_gbl);
    pfb_cfg_gbl->flush_pace_timeout = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, FLUSH_PACE_TIMEOUT, reg_pfb_cfg_gbl);
    pfb_cfg_gbl->route_addr_overwr_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_GBL, ROUTE_ADDR_OVERWR_VAL, reg_pfb_cfg_gbl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_pwire_set(uint8_t i, uint8_t mask, uint8_t to_val, uint8_t ing_spare_cfg, uint16_t pwire_val)
{
    uint32_t reg_pfb_cfg_ing_pwire=0;

#ifdef VALIDATE_PARMS
    if((i >= 4) ||
       (mask >= _4BITS_MAX_VAL_) ||
       (to_val >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_ing_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, MASK, reg_pfb_cfg_ing_pwire, mask);
    reg_pfb_cfg_ing_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, TO_VAL, reg_pfb_cfg_ing_pwire, to_val);
    reg_pfb_cfg_ing_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, ING_SPARE_CFG, reg_pfb_cfg_ing_pwire, ing_spare_cfg);
    reg_pfb_cfg_ing_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, PWIRE_VAL, reg_pfb_cfg_ing_pwire, pwire_val);

    RU_REG_RAM_WRITE(0, i, WAN50_CFG, PFB_CFG_ING_PWIRE, reg_pfb_cfg_ing_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_pwire_get(uint8_t i, uint8_t *mask, uint8_t *to_val, uint8_t *ing_spare_cfg, uint16_t *pwire_val)
{
    uint32_t reg_pfb_cfg_ing_pwire=0;

#ifdef VALIDATE_PARMS
    if(!mask || !to_val || !ing_spare_cfg || !pwire_val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_CFG, PFB_CFG_ING_PWIRE, reg_pfb_cfg_ing_pwire);

    *mask = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, MASK, reg_pfb_cfg_ing_pwire);
    *to_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, TO_VAL, reg_pfb_cfg_ing_pwire);
    *ing_spare_cfg = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, ING_SPARE_CFG, reg_pfb_cfg_ing_pwire);
    *pwire_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_PWIRE, PWIRE_VAL, reg_pfb_cfg_ing_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_pwire_set(uint8_t i, uint8_t mask, uint8_t to_val, uint8_t egr_spare_cfg, uint16_t pwire_val)
{
    uint32_t reg_pfb_cfg_egr_pwire=0;

#ifdef VALIDATE_PARMS
    if((i >= 4) ||
       (mask >= _4BITS_MAX_VAL_) ||
       (to_val >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_egr_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, MASK, reg_pfb_cfg_egr_pwire, mask);
    reg_pfb_cfg_egr_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, TO_VAL, reg_pfb_cfg_egr_pwire, to_val);
    reg_pfb_cfg_egr_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, EGR_SPARE_CFG, reg_pfb_cfg_egr_pwire, egr_spare_cfg);
    reg_pfb_cfg_egr_pwire = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, PWIRE_VAL, reg_pfb_cfg_egr_pwire, pwire_val);

    RU_REG_RAM_WRITE(0, i, WAN50_CFG, PFB_CFG_EGR_PWIRE, reg_pfb_cfg_egr_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_pwire_get(uint8_t i, uint8_t *mask, uint8_t *to_val, uint8_t *egr_spare_cfg, uint16_t *pwire_val)
{
    uint32_t reg_pfb_cfg_egr_pwire=0;

#ifdef VALIDATE_PARMS
    if(!mask || !to_val || !egr_spare_cfg || !pwire_val)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_CFG, PFB_CFG_EGR_PWIRE, reg_pfb_cfg_egr_pwire);

    *mask = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, MASK, reg_pfb_cfg_egr_pwire);
    *to_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, TO_VAL, reg_pfb_cfg_egr_pwire);
    *egr_spare_cfg = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, EGR_SPARE_CFG, reg_pfb_cfg_egr_pwire);
    *pwire_val = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_EGR_PWIRE, PWIRE_VAL, reg_pfb_cfg_egr_pwire);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_set(uint8_t i, uint16_t mask, uint16_t eop_msb_mask)
{
    uint32_t reg_pfb_cfg_ing_eop_mask=0;

#ifdef VALIDATE_PARMS
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pfb_cfg_ing_eop_mask = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_EOP_MASK, MASK, reg_pfb_cfg_ing_eop_mask, mask);
    reg_pfb_cfg_ing_eop_mask = RU_FIELD_SET(0, WAN50_CFG, PFB_CFG_ING_EOP_MASK, EOP_MSB_MASK, reg_pfb_cfg_ing_eop_mask, eop_msb_mask);

    RU_REG_RAM_WRITE(0, i, WAN50_CFG, PFB_CFG_ING_EOP_MASK, reg_pfb_cfg_ing_eop_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_get(uint8_t i, uint16_t *mask, uint16_t *eop_msb_mask)
{
    uint32_t reg_pfb_cfg_ing_eop_mask=0;

#ifdef VALIDATE_PARMS
    if(!mask || !eop_msb_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((i >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, i, WAN50_CFG, PFB_CFG_ING_EOP_MASK, reg_pfb_cfg_ing_eop_mask);

    *mask = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_EOP_MASK, MASK, reg_pfb_cfg_ing_eop_mask);
    *eop_msb_mask = RU_FIELD_GET(0, WAN50_CFG, PFB_CFG_ING_EOP_MASK, EOP_MSB_MASK, reg_pfb_cfg_ing_eop_mask);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_pfb_cfg_ing,
    BDMF_pfb_cfg_egr,
    BDMF_pfb_cfg_gbl,
    BDMF_pfb_cfg_ing_pwire,
    BDMF_pfb_cfg_egr_pwire,
    BDMF_pfb_cfg_ing_eop_mask,
};

typedef enum
{
    bdmf_address_pfb_cfg_ing,
    bdmf_address_pfb_cfg_egr,
    bdmf_address_pfb_cfg_gbl,
    bdmf_address_pfb_cfg_ing_pwire,
    bdmf_address_pfb_cfg_egr_pwire,
    bdmf_address_pfb_cfg_ing_eop_mask,
}
bdmf_address;

static int bcm_wan50_cfg_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_pfb_cfg_ing:
    {
        wan50_cfg_pfb_cfg_ing pfb_cfg_ing = { .fifo_en=parm[2].value.unumber, .to_val=parm[3].value.unumber, .my_ch_addr=parm[4].value.unumber, .egr_ch_addr=parm[5].value.unumber, .egr_bb_id=parm[6].value.unumber, .wrr_val=parm[7].value.unumber, .init_addr_en=parm[8].value.unumber, .if_width=parm[9].value.unumber, .eop_en=parm[10].value.unumber, .iso_input=parm[11].value.unumber};
        err = ag_drv_wan50_cfg_pfb_cfg_ing_set(parm[1].value.unumber, &pfb_cfg_ing);
        break;
    }
    case BDMF_pfb_cfg_egr:
    {
        wan50_cfg_pfb_cfg_egr pfb_cfg_egr = { .fifo_en=parm[2].value.unumber, .cr_rep_gran=parm[3].value.unumber, .my_ch_addr=parm[4].value.unumber, .ing_ch_addr=parm[5].value.unumber, .init_cr=parm[6].value.unumber, .ing_bb_id=parm[7].value.unumber, .init_addr_en=parm[8].value.unumber, .if_width=parm[9].value.unumber, .flush_en=parm[10].value.unumber, .iso_input=parm[11].value.unumber};
        err = ag_drv_wan50_cfg_pfb_cfg_egr_set(parm[1].value.unumber, &pfb_cfg_egr);
        break;
    }
    case BDMF_pfb_cfg_gbl:
    {
        wan50_cfg_pfb_cfg_gbl pfb_cfg_gbl = { .arb_scheme=parm[1].value.unumber, .route_addr_overwr_en=parm[2].value.unumber, .src_bb_id=parm[3].value.unumber, .src_bb_id_ovr_en=parm[4].value.unumber, .flush_pace_timeout=parm[5].value.unumber, .route_addr_overwr_val=parm[6].value.unumber};
        err = ag_drv_wan50_cfg_pfb_cfg_gbl_set(&pfb_cfg_gbl);
        break;
    }
    case BDMF_pfb_cfg_ing_pwire:
        err = ag_drv_wan50_cfg_pfb_cfg_ing_pwire_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case BDMF_pfb_cfg_egr_pwire:
        err = ag_drv_wan50_cfg_pfb_cfg_egr_pwire_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case BDMF_pfb_cfg_ing_eop_mask:
        err = ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_cfg_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_pfb_cfg_ing:
    {
        wan50_cfg_pfb_cfg_ing pfb_cfg_ing;
        err = ag_drv_wan50_cfg_pfb_cfg_ing_get(parm[1].value.unumber, &pfb_cfg_ing);
        bdmf_session_print(session, "fifo_en = %u = 0x%x\n", pfb_cfg_ing.fifo_en, pfb_cfg_ing.fifo_en);
        bdmf_session_print(session, "to_val = %u = 0x%x\n", pfb_cfg_ing.to_val, pfb_cfg_ing.to_val);
        bdmf_session_print(session, "my_ch_addr = %u = 0x%x\n", pfb_cfg_ing.my_ch_addr, pfb_cfg_ing.my_ch_addr);
        bdmf_session_print(session, "egr_ch_addr = %u = 0x%x\n", pfb_cfg_ing.egr_ch_addr, pfb_cfg_ing.egr_ch_addr);
        bdmf_session_print(session, "egr_bb_id = %u = 0x%x\n", pfb_cfg_ing.egr_bb_id, pfb_cfg_ing.egr_bb_id);
        bdmf_session_print(session, "wrr_val = %u = 0x%x\n", pfb_cfg_ing.wrr_val, pfb_cfg_ing.wrr_val);
        bdmf_session_print(session, "init_addr_en = %u = 0x%x\n", pfb_cfg_ing.init_addr_en, pfb_cfg_ing.init_addr_en);
        bdmf_session_print(session, "if_width = %u = 0x%x\n", pfb_cfg_ing.if_width, pfb_cfg_ing.if_width);
        bdmf_session_print(session, "eop_en = %u = 0x%x\n", pfb_cfg_ing.eop_en, pfb_cfg_ing.eop_en);
        bdmf_session_print(session, "iso_input = %u = 0x%x\n", pfb_cfg_ing.iso_input, pfb_cfg_ing.iso_input);
        break;
    }
    case BDMF_pfb_cfg_egr:
    {
        wan50_cfg_pfb_cfg_egr pfb_cfg_egr;
        err = ag_drv_wan50_cfg_pfb_cfg_egr_get(parm[1].value.unumber, &pfb_cfg_egr);
        bdmf_session_print(session, "fifo_en = %u = 0x%x\n", pfb_cfg_egr.fifo_en, pfb_cfg_egr.fifo_en);
        bdmf_session_print(session, "cr_rep_gran = %u = 0x%x\n", pfb_cfg_egr.cr_rep_gran, pfb_cfg_egr.cr_rep_gran);
        bdmf_session_print(session, "my_ch_addr = %u = 0x%x\n", pfb_cfg_egr.my_ch_addr, pfb_cfg_egr.my_ch_addr);
        bdmf_session_print(session, "ing_ch_addr = %u = 0x%x\n", pfb_cfg_egr.ing_ch_addr, pfb_cfg_egr.ing_ch_addr);
        bdmf_session_print(session, "init_cr = %u = 0x%x\n", pfb_cfg_egr.init_cr, pfb_cfg_egr.init_cr);
        bdmf_session_print(session, "ing_bb_id = %u = 0x%x\n", pfb_cfg_egr.ing_bb_id, pfb_cfg_egr.ing_bb_id);
        bdmf_session_print(session, "init_addr_en = %u = 0x%x\n", pfb_cfg_egr.init_addr_en, pfb_cfg_egr.init_addr_en);
        bdmf_session_print(session, "if_width = %u = 0x%x\n", pfb_cfg_egr.if_width, pfb_cfg_egr.if_width);
        bdmf_session_print(session, "flush_en = %u = 0x%x\n", pfb_cfg_egr.flush_en, pfb_cfg_egr.flush_en);
        bdmf_session_print(session, "iso_input = %u = 0x%x\n", pfb_cfg_egr.iso_input, pfb_cfg_egr.iso_input);
        break;
    }
    case BDMF_pfb_cfg_gbl:
    {
        wan50_cfg_pfb_cfg_gbl pfb_cfg_gbl;
        err = ag_drv_wan50_cfg_pfb_cfg_gbl_get(&pfb_cfg_gbl);
        bdmf_session_print(session, "arb_scheme = %u = 0x%x\n", pfb_cfg_gbl.arb_scheme, pfb_cfg_gbl.arb_scheme);
        bdmf_session_print(session, "route_addr_overwr_en = %u = 0x%x\n", pfb_cfg_gbl.route_addr_overwr_en, pfb_cfg_gbl.route_addr_overwr_en);
        bdmf_session_print(session, "src_bb_id = %u = 0x%x\n", pfb_cfg_gbl.src_bb_id, pfb_cfg_gbl.src_bb_id);
        bdmf_session_print(session, "src_bb_id_ovr_en = %u = 0x%x\n", pfb_cfg_gbl.src_bb_id_ovr_en, pfb_cfg_gbl.src_bb_id_ovr_en);
        bdmf_session_print(session, "flush_pace_timeout = %u = 0x%x\n", pfb_cfg_gbl.flush_pace_timeout, pfb_cfg_gbl.flush_pace_timeout);
        bdmf_session_print(session, "route_addr_overwr_val = %u = 0x%x\n", pfb_cfg_gbl.route_addr_overwr_val, pfb_cfg_gbl.route_addr_overwr_val);
        break;
    }
    case BDMF_pfb_cfg_ing_pwire:
    {
        uint8_t mask;
        uint8_t to_val;
        uint8_t ing_spare_cfg;
        uint16_t pwire_val;
        err = ag_drv_wan50_cfg_pfb_cfg_ing_pwire_get(parm[1].value.unumber, &mask, &to_val, &ing_spare_cfg, &pwire_val);
        bdmf_session_print(session, "mask = %u = 0x%x\n", mask, mask);
        bdmf_session_print(session, "to_val = %u = 0x%x\n", to_val, to_val);
        bdmf_session_print(session, "ing_spare_cfg = %u = 0x%x\n", ing_spare_cfg, ing_spare_cfg);
        bdmf_session_print(session, "pwire_val = %u = 0x%x\n", pwire_val, pwire_val);
        break;
    }
    case BDMF_pfb_cfg_egr_pwire:
    {
        uint8_t mask;
        uint8_t to_val;
        uint8_t egr_spare_cfg;
        uint16_t pwire_val;
        err = ag_drv_wan50_cfg_pfb_cfg_egr_pwire_get(parm[1].value.unumber, &mask, &to_val, &egr_spare_cfg, &pwire_val);
        bdmf_session_print(session, "mask = %u = 0x%x\n", mask, mask);
        bdmf_session_print(session, "to_val = %u = 0x%x\n", to_val, to_val);
        bdmf_session_print(session, "egr_spare_cfg = %u = 0x%x\n", egr_spare_cfg, egr_spare_cfg);
        bdmf_session_print(session, "pwire_val = %u = 0x%x\n", pwire_val, pwire_val);
        break;
    }
    case BDMF_pfb_cfg_ing_eop_mask:
    {
        uint16_t mask;
        uint16_t eop_msb_mask;
        err = ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_get(parm[1].value.unumber, &mask, &eop_msb_mask);
        bdmf_session_print(session, "mask = %u = 0x%x\n", mask, mask);
        bdmf_session_print(session, "eop_msb_mask = %u = 0x%x\n", eop_msb_mask, eop_msb_mask);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan50_cfg_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint8_t i=gtmv(m, 2);
        wan50_cfg_pfb_cfg_ing pfb_cfg_ing = {.fifo_en=gtmv(m, 1), .to_val=gtmv(m, 4), .my_ch_addr=gtmv(m, 3), .egr_ch_addr=gtmv(m, 3), .egr_bb_id=gtmv(m, 7), .wrr_val=gtmv(m, 4), .init_addr_en=gtmv(m, 1), .if_width=gtmv(m, 2), .eop_en=gtmv(m, 1), .iso_input=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_set( %u %u %u %u %u %u %u %u %u %u %u)\n", i, pfb_cfg_ing.fifo_en, pfb_cfg_ing.to_val, pfb_cfg_ing.my_ch_addr, pfb_cfg_ing.egr_ch_addr, pfb_cfg_ing.egr_bb_id, pfb_cfg_ing.wrr_val, pfb_cfg_ing.init_addr_en, pfb_cfg_ing.if_width, pfb_cfg_ing.eop_en, pfb_cfg_ing.iso_input);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_set(i, &pfb_cfg_ing);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_get( i, &pfb_cfg_ing);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_get( %u %u %u %u %u %u %u %u %u %u %u)\n", i, pfb_cfg_ing.fifo_en, pfb_cfg_ing.to_val, pfb_cfg_ing.my_ch_addr, pfb_cfg_ing.egr_ch_addr, pfb_cfg_ing.egr_bb_id, pfb_cfg_ing.wrr_val, pfb_cfg_ing.init_addr_en, pfb_cfg_ing.if_width, pfb_cfg_ing.eop_en, pfb_cfg_ing.iso_input);
        if(err || pfb_cfg_ing.fifo_en!=gtmv(m, 1) || pfb_cfg_ing.to_val!=gtmv(m, 4) || pfb_cfg_ing.my_ch_addr!=gtmv(m, 3) || pfb_cfg_ing.egr_ch_addr!=gtmv(m, 3) || pfb_cfg_ing.egr_bb_id!=gtmv(m, 7) || pfb_cfg_ing.wrr_val!=gtmv(m, 4) || pfb_cfg_ing.init_addr_en!=gtmv(m, 1) || pfb_cfg_ing.if_width!=gtmv(m, 2) || pfb_cfg_ing.eop_en!=gtmv(m, 1) || pfb_cfg_ing.iso_input!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t i=gtmv(m, 2);
        wan50_cfg_pfb_cfg_egr pfb_cfg_egr = {.fifo_en=gtmv(m, 1), .cr_rep_gran=gtmv(m, 4), .my_ch_addr=gtmv(m, 3), .ing_ch_addr=gtmv(m, 3), .init_cr=gtmv(m, 4), .ing_bb_id=gtmv(m, 7), .init_addr_en=gtmv(m, 1), .if_width=gtmv(m, 2), .flush_en=gtmv(m, 1), .iso_input=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_egr_set( %u %u %u %u %u %u %u %u %u %u %u)\n", i, pfb_cfg_egr.fifo_en, pfb_cfg_egr.cr_rep_gran, pfb_cfg_egr.my_ch_addr, pfb_cfg_egr.ing_ch_addr, pfb_cfg_egr.init_cr, pfb_cfg_egr.ing_bb_id, pfb_cfg_egr.init_addr_en, pfb_cfg_egr.if_width, pfb_cfg_egr.flush_en, pfb_cfg_egr.iso_input);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_egr_set(i, &pfb_cfg_egr);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_egr_get( i, &pfb_cfg_egr);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_egr_get( %u %u %u %u %u %u %u %u %u %u %u)\n", i, pfb_cfg_egr.fifo_en, pfb_cfg_egr.cr_rep_gran, pfb_cfg_egr.my_ch_addr, pfb_cfg_egr.ing_ch_addr, pfb_cfg_egr.init_cr, pfb_cfg_egr.ing_bb_id, pfb_cfg_egr.init_addr_en, pfb_cfg_egr.if_width, pfb_cfg_egr.flush_en, pfb_cfg_egr.iso_input);
        if(err || pfb_cfg_egr.fifo_en!=gtmv(m, 1) || pfb_cfg_egr.cr_rep_gran!=gtmv(m, 4) || pfb_cfg_egr.my_ch_addr!=gtmv(m, 3) || pfb_cfg_egr.ing_ch_addr!=gtmv(m, 3) || pfb_cfg_egr.init_cr!=gtmv(m, 4) || pfb_cfg_egr.ing_bb_id!=gtmv(m, 7) || pfb_cfg_egr.init_addr_en!=gtmv(m, 1) || pfb_cfg_egr.if_width!=gtmv(m, 2) || pfb_cfg_egr.flush_en!=gtmv(m, 1) || pfb_cfg_egr.iso_input!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan50_cfg_pfb_cfg_gbl pfb_cfg_gbl = {.arb_scheme=gtmv(m, 1), .route_addr_overwr_en=gtmv(m, 1), .src_bb_id=gtmv(m, 7), .src_bb_id_ovr_en=gtmv(m, 1), .flush_pace_timeout=gtmv(m, 4), .route_addr_overwr_val=gtmv(m, 16)};
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_gbl_set( %u %u %u %u %u %u)\n", pfb_cfg_gbl.arb_scheme, pfb_cfg_gbl.route_addr_overwr_en, pfb_cfg_gbl.src_bb_id, pfb_cfg_gbl.src_bb_id_ovr_en, pfb_cfg_gbl.flush_pace_timeout, pfb_cfg_gbl.route_addr_overwr_val);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_gbl_set(&pfb_cfg_gbl);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_gbl_get( &pfb_cfg_gbl);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_gbl_get( %u %u %u %u %u %u)\n", pfb_cfg_gbl.arb_scheme, pfb_cfg_gbl.route_addr_overwr_en, pfb_cfg_gbl.src_bb_id, pfb_cfg_gbl.src_bb_id_ovr_en, pfb_cfg_gbl.flush_pace_timeout, pfb_cfg_gbl.route_addr_overwr_val);
        if(err || pfb_cfg_gbl.arb_scheme!=gtmv(m, 1) || pfb_cfg_gbl.route_addr_overwr_en!=gtmv(m, 1) || pfb_cfg_gbl.src_bb_id!=gtmv(m, 7) || pfb_cfg_gbl.src_bb_id_ovr_en!=gtmv(m, 1) || pfb_cfg_gbl.flush_pace_timeout!=gtmv(m, 4) || pfb_cfg_gbl.route_addr_overwr_val!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t i=gtmv(m, 2);
        uint8_t mask=gtmv(m, 4);
        uint8_t to_val=gtmv(m, 4);
        uint8_t ing_spare_cfg=gtmv(m, 8);
        uint16_t pwire_val=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_pwire_set( %u %u %u %u %u)\n", i, mask, to_val, ing_spare_cfg, pwire_val);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_pwire_set(i, mask, to_val, ing_spare_cfg, pwire_val);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_pwire_get( i, &mask, &to_val, &ing_spare_cfg, &pwire_val);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_pwire_get( %u %u %u %u %u)\n", i, mask, to_val, ing_spare_cfg, pwire_val);
        if(err || mask!=gtmv(m, 4) || to_val!=gtmv(m, 4) || ing_spare_cfg!=gtmv(m, 8) || pwire_val!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t i=gtmv(m, 2);
        uint8_t mask=gtmv(m, 4);
        uint8_t to_val=gtmv(m, 4);
        uint8_t egr_spare_cfg=gtmv(m, 8);
        uint16_t pwire_val=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_egr_pwire_set( %u %u %u %u %u)\n", i, mask, to_val, egr_spare_cfg, pwire_val);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_egr_pwire_set(i, mask, to_val, egr_spare_cfg, pwire_val);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_egr_pwire_get( i, &mask, &to_val, &egr_spare_cfg, &pwire_val);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_egr_pwire_get( %u %u %u %u %u)\n", i, mask, to_val, egr_spare_cfg, pwire_val);
        if(err || mask!=gtmv(m, 4) || to_val!=gtmv(m, 4) || egr_spare_cfg!=gtmv(m, 8) || pwire_val!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t i=gtmv(m, 2);
        uint16_t mask=gtmv(m, 16);
        uint16_t eop_msb_mask=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_set( %u %u %u)\n", i, mask, eop_msb_mask);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_set(i, mask, eop_msb_mask);
        if(!err) ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_get( i, &mask, &eop_msb_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_get( %u %u %u)\n", i, mask, eop_msb_mask);
        if(err || mask!=gtmv(m, 16) || eop_msb_mask!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan50_cfg_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_pfb_cfg_ing : reg = &RU_REG(WAN50_CFG, PFB_CFG_ING); blk = &RU_BLK(WAN50_CFG); break;
    case bdmf_address_pfb_cfg_egr : reg = &RU_REG(WAN50_CFG, PFB_CFG_EGR); blk = &RU_BLK(WAN50_CFG); break;
    case bdmf_address_pfb_cfg_gbl : reg = &RU_REG(WAN50_CFG, PFB_CFG_GBL); blk = &RU_BLK(WAN50_CFG); break;
    case bdmf_address_pfb_cfg_ing_pwire : reg = &RU_REG(WAN50_CFG, PFB_CFG_ING_PWIRE); blk = &RU_BLK(WAN50_CFG); break;
    case bdmf_address_pfb_cfg_egr_pwire : reg = &RU_REG(WAN50_CFG, PFB_CFG_EGR_PWIRE); blk = &RU_BLK(WAN50_CFG); break;
    case bdmf_address_pfb_cfg_ing_eop_mask : reg = &RU_REG(WAN50_CFG, PFB_CFG_ING_EOP_MASK); blk = &RU_BLK(WAN50_CFG); break;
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
                bdmf_session_print(session, 	 "(%5u) 0x%08X\n", j, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr)));
    return 0;
}

bdmfmon_handle_t ag_drv_wan50_cfg_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan50_cfg"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan50_cfg", "wan50_cfg", NULL);

    {
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fifo_en", "fifo_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("to_val", "to_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("my_ch_addr", "my_ch_addr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("egr_ch_addr", "egr_ch_addr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("egr_bb_id", "egr_bb_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("wrr_val", "wrr_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("init_addr_en", "init_addr_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("if_width", "if_width", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("eop_en", "eop_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("iso_input", "iso_input", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_egr[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fifo_en", "fifo_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cr_rep_gran", "cr_rep_gran", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("my_ch_addr", "my_ch_addr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ing_ch_addr", "ing_ch_addr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("init_cr", "init_cr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ing_bb_id", "ing_bb_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("init_addr_en", "init_addr_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("if_width", "if_width", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("flush_en", "flush_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("iso_input", "iso_input", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_gbl[]={
            BDMFMON_MAKE_PARM("arb_scheme", "arb_scheme", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("route_addr_overwr_en", "route_addr_overwr_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("src_bb_id", "src_bb_id", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("src_bb_id_ovr_en", "src_bb_id_ovr_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("flush_pace_timeout", "flush_pace_timeout", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("route_addr_overwr_val", "route_addr_overwr_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing_pwire[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mask", "mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("to_val", "to_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ing_spare_cfg", "ing_spare_cfg", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pwire_val", "pwire_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_egr_pwire[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mask", "mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("to_val", "to_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("egr_spare_cfg", "egr_spare_cfg", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pwire_val", "pwire_val", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing_eop_mask[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mask", "mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("eop_msb_mask", "eop_msb_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="pfb_cfg_ing", .val=BDMF_pfb_cfg_ing, .parms=set_pfb_cfg_ing },
            { .name="pfb_cfg_egr", .val=BDMF_pfb_cfg_egr, .parms=set_pfb_cfg_egr },
            { .name="pfb_cfg_gbl", .val=BDMF_pfb_cfg_gbl, .parms=set_pfb_cfg_gbl },
            { .name="pfb_cfg_ing_pwire", .val=BDMF_pfb_cfg_ing_pwire, .parms=set_pfb_cfg_ing_pwire },
            { .name="pfb_cfg_egr_pwire", .val=BDMF_pfb_cfg_egr_pwire, .parms=set_pfb_cfg_egr_pwire },
            { .name="pfb_cfg_ing_eop_mask", .val=BDMF_pfb_cfg_ing_eop_mask, .parms=set_pfb_cfg_ing_eop_mask },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan50_cfg_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_egr[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing_pwire[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_egr_pwire[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_pfb_cfg_ing_eop_mask[]={
            BDMFMON_MAKE_PARM("i", "i", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="pfb_cfg_ing", .val=BDMF_pfb_cfg_ing, .parms=set_pfb_cfg_ing },
            { .name="pfb_cfg_egr", .val=BDMF_pfb_cfg_egr, .parms=set_pfb_cfg_egr },
            { .name="pfb_cfg_gbl", .val=BDMF_pfb_cfg_gbl, .parms=set_default },
            { .name="pfb_cfg_ing_pwire", .val=BDMF_pfb_cfg_ing_pwire, .parms=set_pfb_cfg_ing_pwire },
            { .name="pfb_cfg_egr_pwire", .val=BDMF_pfb_cfg_egr_pwire, .parms=set_pfb_cfg_egr_pwire },
            { .name="pfb_cfg_ing_eop_mask", .val=BDMF_pfb_cfg_ing_eop_mask, .parms=set_pfb_cfg_ing_eop_mask },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan50_cfg_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan50_cfg_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="PFB_CFG_ING" , .val=bdmf_address_pfb_cfg_ing },
            { .name="PFB_CFG_EGR" , .val=bdmf_address_pfb_cfg_egr },
            { .name="PFB_CFG_GBL" , .val=bdmf_address_pfb_cfg_gbl },
            { .name="PFB_CFG_ING_PWIRE" , .val=bdmf_address_pfb_cfg_ing_pwire },
            { .name="PFB_CFG_EGR_PWIRE" , .val=bdmf_address_pfb_cfg_egr_pwire },
            { .name="PFB_CFG_ING_EOP_MASK" , .val=bdmf_address_pfb_cfg_ing_eop_mask },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan50_cfg_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

