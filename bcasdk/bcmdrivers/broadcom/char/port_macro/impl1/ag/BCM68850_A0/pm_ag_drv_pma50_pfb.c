/*
   Copyright (c) 2026 Broadcom Limited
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

#include "pm_drv_log.h"
#include "pm_ag_drv_common.h"
#include "pm_ag_drv_pma50_pfb.h"

int pm_ag_drv_pma50_pfb_cfg_ing_set(uint8_t instance, uint8_t fifo_idx, const pma50_pfb_cfg_ing *cfg_ing)
{
	uint32_t reg_cfg_ing = 0;

	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, FIFO_EN, reg_cfg_ing, cfg_ing->fifo_en);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, TO_VAL, reg_cfg_ing, cfg_ing->to_val);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, MY_CH_ADDR, reg_cfg_ing, cfg_ing->my_ch_addr);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, EGR_CH_ADDR, reg_cfg_ing, cfg_ing->egr_ch_addr);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, EGR_BB_ID, reg_cfg_ing, cfg_ing->egr_bb_id);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, WRR_VAL, reg_cfg_ing, cfg_ing->wrr_val);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, INIT_ADDR_EN, reg_cfg_ing, cfg_ing->init_addr_en);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, IF_WIDTH, reg_cfg_ing, cfg_ing->if_width);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, EOP_EN, reg_cfg_ing, cfg_ing->eop_en);
	reg_cfg_ing = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING, ISO_INPUT, reg_cfg_ing, cfg_ing->iso_input);

	RU_REG_RAM_WRITE(instance, fifo_idx, PMA50_PFB, CFG_ING, reg_cfg_ing);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_set(instance=%d, cfg_ing->fifo_en=0x%x, cfg_ing->to_val=0x%x, cfg_ing->my_ch_addr=0x%x, cfg_ing->egr_ch_addr=0x%x, cfg_ing->egr_bb_id=0x%x, cfg_ing->wrr_val=0x%x, cfg_ing->init_addr_en=0x%x, cfg_ing->if_width=0x%x, cfg_ing->eop_en=0x%x, cfg_ing->iso_input=0x%x)\n", instance, cfg_ing->fifo_en, cfg_ing->to_val, cfg_ing->my_ch_addr, cfg_ing->egr_ch_addr, cfg_ing->egr_bb_id, cfg_ing->wrr_val, cfg_ing->init_addr_en, cfg_ing->if_width, cfg_ing->eop_en, cfg_ing->iso_input);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_ing_get(uint8_t instance, uint8_t fifo_idx, pma50_pfb_cfg_ing *cfg_ing)
{
	uint32_t reg_cfg_ing;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, CFG_ING, reg_cfg_ing);

	cfg_ing->fifo_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, FIFO_EN, reg_cfg_ing);
	cfg_ing->to_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, TO_VAL, reg_cfg_ing);
	cfg_ing->my_ch_addr = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, MY_CH_ADDR, reg_cfg_ing);
	cfg_ing->egr_ch_addr = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, EGR_CH_ADDR, reg_cfg_ing);
	cfg_ing->egr_bb_id = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, EGR_BB_ID, reg_cfg_ing);
	cfg_ing->wrr_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, WRR_VAL, reg_cfg_ing);
	cfg_ing->init_addr_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, INIT_ADDR_EN, reg_cfg_ing);
	cfg_ing->if_width = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, IF_WIDTH, reg_cfg_ing);
	cfg_ing->eop_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, EOP_EN, reg_cfg_ing);
	cfg_ing->iso_input = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING, ISO_INPUT, reg_cfg_ing);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_get(instance=%d, cfg_ing->fifo_en=0x%x, cfg_ing->to_val=0x%x, cfg_ing->my_ch_addr=0x%x, cfg_ing->egr_ch_addr=0x%x, cfg_ing->egr_bb_id=0x%x, cfg_ing->wrr_val=0x%x, cfg_ing->init_addr_en=0x%x, cfg_ing->if_width=0x%x, cfg_ing->eop_en=0x%x, cfg_ing->iso_input=0x%x)\n", instance, cfg_ing->fifo_en, cfg_ing->to_val, cfg_ing->my_ch_addr, cfg_ing->egr_ch_addr, cfg_ing->egr_bb_id, cfg_ing->wrr_val, cfg_ing->init_addr_en, cfg_ing->if_width, cfg_ing->eop_en, cfg_ing->iso_input);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_egr_set(uint8_t instance, uint8_t fifo_idx, const pma50_pfb_cfg_egr *cfg_egr)
{
	uint32_t reg_cfg_egr = 0;

	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, FIFO_EN, reg_cfg_egr, cfg_egr->fifo_en);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, CR_REP_GRAN, reg_cfg_egr, cfg_egr->cr_rep_gran);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, MY_CH_ADDR, reg_cfg_egr, cfg_egr->my_ch_addr);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, ING_CH_ADDR, reg_cfg_egr, cfg_egr->ing_ch_addr);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, INIT_CR, reg_cfg_egr, cfg_egr->init_cr);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, ING_BB_ID, reg_cfg_egr, cfg_egr->ing_bb_id);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, INIT_ADDR_EN, reg_cfg_egr, cfg_egr->init_addr_en);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, IF_WIDTH, reg_cfg_egr, cfg_egr->if_width);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, FLUSH_EN, reg_cfg_egr, cfg_egr->flush_en);
	reg_cfg_egr = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR, ISO_INPUT, reg_cfg_egr, cfg_egr->iso_input);

	RU_REG_RAM_WRITE(instance, fifo_idx, PMA50_PFB, CFG_EGR, reg_cfg_egr);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_egr_set(instance=%d, cfg_egr->fifo_en=0x%x, cfg_egr->cr_rep_gran=0x%x, cfg_egr->my_ch_addr=0x%x, cfg_egr->ing_ch_addr=0x%x, cfg_egr->init_cr=0x%x, cfg_egr->ing_bb_id=0x%x, cfg_egr->init_addr_en=0x%x, cfg_egr->if_width=0x%x, cfg_egr->flush_en=0x%x, cfg_egr->iso_input=0x%x)\n", instance, cfg_egr->fifo_en, cfg_egr->cr_rep_gran, cfg_egr->my_ch_addr, cfg_egr->ing_ch_addr, cfg_egr->init_cr, cfg_egr->ing_bb_id, cfg_egr->init_addr_en, cfg_egr->if_width, cfg_egr->flush_en, cfg_egr->iso_input);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_egr_get(uint8_t instance, uint8_t fifo_idx, pma50_pfb_cfg_egr *cfg_egr)
{
	uint32_t reg_cfg_egr;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, CFG_EGR, reg_cfg_egr);

	cfg_egr->fifo_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, FIFO_EN, reg_cfg_egr);
	cfg_egr->cr_rep_gran = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, CR_REP_GRAN, reg_cfg_egr);
	cfg_egr->my_ch_addr = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, MY_CH_ADDR, reg_cfg_egr);
	cfg_egr->ing_ch_addr = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, ING_CH_ADDR, reg_cfg_egr);
	cfg_egr->init_cr = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, INIT_CR, reg_cfg_egr);
	cfg_egr->ing_bb_id = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, ING_BB_ID, reg_cfg_egr);
	cfg_egr->init_addr_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, INIT_ADDR_EN, reg_cfg_egr);
	cfg_egr->if_width = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, IF_WIDTH, reg_cfg_egr);
	cfg_egr->flush_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, FLUSH_EN, reg_cfg_egr);
	cfg_egr->iso_input = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR, ISO_INPUT, reg_cfg_egr);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_egr_get(instance=%d, cfg_egr->fifo_en=0x%x, cfg_egr->cr_rep_gran=0x%x, cfg_egr->my_ch_addr=0x%x, cfg_egr->ing_ch_addr=0x%x, cfg_egr->init_cr=0x%x, cfg_egr->ing_bb_id=0x%x, cfg_egr->init_addr_en=0x%x, cfg_egr->if_width=0x%x, cfg_egr->flush_en=0x%x, cfg_egr->iso_input=0x%x)\n", instance, cfg_egr->fifo_en, cfg_egr->cr_rep_gran, cfg_egr->my_ch_addr, cfg_egr->ing_ch_addr, cfg_egr->init_cr, cfg_egr->ing_bb_id, cfg_egr->init_addr_en, cfg_egr->if_width, cfg_egr->flush_en, cfg_egr->iso_input);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_gbl_set(uint8_t instance, const pma50_pfb_cfg_gbl *cfg_gbl)
{
	uint32_t reg_cfg_gbl = 0;

	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, ARB_SCHEME, reg_cfg_gbl, cfg_gbl->arb_scheme);
	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, ROUTE_ADDR_OVERWR_EN, reg_cfg_gbl, cfg_gbl->route_addr_overwr_en);
	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, SRC_BB_ID, reg_cfg_gbl, cfg_gbl->src_bb_id);
	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, SRC_BB_ID_OVR_EN, reg_cfg_gbl, cfg_gbl->src_bb_id_ovr_en);
	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, FLUSH_PACE_TIMEOUT, reg_cfg_gbl, cfg_gbl->flush_pace_timeout);
	reg_cfg_gbl = RU_FIELD_SET(instance, PMA50_PFB, CFG_GBL, ROUTE_ADDR_OVERWR_VAL, reg_cfg_gbl, cfg_gbl->route_addr_overwr_val);

	RU_REG_WRITE(instance, PMA50_PFB, CFG_GBL, reg_cfg_gbl);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_gbl_set(instance=%d, cfg_gbl->arb_scheme=0x%x, cfg_gbl->route_addr_overwr_en=0x%x, cfg_gbl->src_bb_id=0x%x, cfg_gbl->src_bb_id_ovr_en=0x%x, cfg_gbl->flush_pace_timeout=0x%x, cfg_gbl->route_addr_overwr_val=0x%x)\n", instance, cfg_gbl->arb_scheme, cfg_gbl->route_addr_overwr_en, cfg_gbl->src_bb_id, cfg_gbl->src_bb_id_ovr_en, cfg_gbl->flush_pace_timeout, cfg_gbl->route_addr_overwr_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_gbl_get(uint8_t instance, pma50_pfb_cfg_gbl *cfg_gbl)
{
	uint32_t reg_cfg_gbl;

	RU_REG_READ_IN_PLACE(instance, PMA50_PFB, CFG_GBL, reg_cfg_gbl);

	cfg_gbl->arb_scheme = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, ARB_SCHEME, reg_cfg_gbl);
	cfg_gbl->route_addr_overwr_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, ROUTE_ADDR_OVERWR_EN, reg_cfg_gbl);
	cfg_gbl->src_bb_id = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, SRC_BB_ID, reg_cfg_gbl);
	cfg_gbl->src_bb_id_ovr_en = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, SRC_BB_ID_OVR_EN, reg_cfg_gbl);
	cfg_gbl->flush_pace_timeout = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, FLUSH_PACE_TIMEOUT, reg_cfg_gbl);
	cfg_gbl->route_addr_overwr_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_GBL, ROUTE_ADDR_OVERWR_VAL, reg_cfg_gbl);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_gbl_get(instance=%d, cfg_gbl->arb_scheme=0x%x, cfg_gbl->route_addr_overwr_en=0x%x, cfg_gbl->src_bb_id=0x%x, cfg_gbl->src_bb_id_ovr_en=0x%x, cfg_gbl->flush_pace_timeout=0x%x, cfg_gbl->route_addr_overwr_val=0x%x)\n", instance, cfg_gbl->arb_scheme, cfg_gbl->route_addr_overwr_en, cfg_gbl->src_bb_id, cfg_gbl->src_bb_id_ovr_en, cfg_gbl->flush_pace_timeout, cfg_gbl->route_addr_overwr_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_ing_pwire_set(uint8_t instance, uint8_t fifo_idx, uint8_t mask, uint8_t to_val, uint8_t ing_spare_cfg, uint16_t pwire_val)
{
	uint32_t reg_cfg_ing_pwire = 0;

	reg_cfg_ing_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_PWIRE, MASK, reg_cfg_ing_pwire, mask);
	reg_cfg_ing_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_PWIRE, TO_VAL, reg_cfg_ing_pwire, to_val);
	reg_cfg_ing_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_PWIRE, ING_SPARE_CFG, reg_cfg_ing_pwire, ing_spare_cfg);
	reg_cfg_ing_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_PWIRE, PWIRE_VAL, reg_cfg_ing_pwire, pwire_val);

	RU_REG_RAM_WRITE(instance, fifo_idx, PMA50_PFB, CFG_ING_PWIRE, reg_cfg_ing_pwire);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_pwire_set(instance=%d, mask=0x%x, to_val=0x%x, ing_spare_cfg=0x%x, pwire_val=0x%x)\n", instance, mask, to_val, ing_spare_cfg, pwire_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_ing_pwire_get(uint8_t instance, uint8_t fifo_idx, uint8_t *mask, uint8_t *to_val, uint8_t *ing_spare_cfg, uint16_t *pwire_val)
{
	uint32_t reg_cfg_ing_pwire;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, CFG_ING_PWIRE, reg_cfg_ing_pwire);

	*mask = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_PWIRE, MASK, reg_cfg_ing_pwire);
	*to_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_PWIRE, TO_VAL, reg_cfg_ing_pwire);
	*ing_spare_cfg = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_PWIRE, ING_SPARE_CFG, reg_cfg_ing_pwire);
	*pwire_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_PWIRE, PWIRE_VAL, reg_cfg_ing_pwire);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_pwire_get(instance=%d, mask=0x%x, to_val=0x%x, ing_spare_cfg=0x%x, pwire_val=0x%x)\n", instance, *mask, *to_val, *ing_spare_cfg, *pwire_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_egr_pwire_set(uint8_t instance, uint8_t fifo_idx, uint8_t mask, uint8_t to_val, uint8_t egr_spare_cfg, uint16_t pwire_val)
{
	uint32_t reg_cfg_egr_pwire = 0;

	reg_cfg_egr_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR_PWIRE, MASK, reg_cfg_egr_pwire, mask);
	reg_cfg_egr_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR_PWIRE, TO_VAL, reg_cfg_egr_pwire, to_val);
	reg_cfg_egr_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR_PWIRE, EGR_SPARE_CFG, reg_cfg_egr_pwire, egr_spare_cfg);
	reg_cfg_egr_pwire = RU_FIELD_SET(instance, PMA50_PFB, CFG_EGR_PWIRE, PWIRE_VAL, reg_cfg_egr_pwire, pwire_val);

	RU_REG_RAM_WRITE(instance, fifo_idx, PMA50_PFB, CFG_EGR_PWIRE, reg_cfg_egr_pwire);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_egr_pwire_set(instance=%d, mask=0x%x, to_val=0x%x, egr_spare_cfg=0x%x, pwire_val=0x%x)\n", instance, mask, to_val, egr_spare_cfg, pwire_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_egr_pwire_get(uint8_t instance, uint8_t fifo_idx, uint8_t *mask, uint8_t *to_val, uint8_t *egr_spare_cfg, uint16_t *pwire_val)
{
	uint32_t reg_cfg_egr_pwire;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, CFG_EGR_PWIRE, reg_cfg_egr_pwire);

	*mask = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR_PWIRE, MASK, reg_cfg_egr_pwire);
	*to_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR_PWIRE, TO_VAL, reg_cfg_egr_pwire);
	*egr_spare_cfg = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR_PWIRE, EGR_SPARE_CFG, reg_cfg_egr_pwire);
	*pwire_val = RU_FIELD_GET(instance, PMA50_PFB, CFG_EGR_PWIRE, PWIRE_VAL, reg_cfg_egr_pwire);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_egr_pwire_get(instance=%d, mask=0x%x, to_val=0x%x, egr_spare_cfg=0x%x, pwire_val=0x%x)\n", instance, *mask, *to_val, *egr_spare_cfg, *pwire_val);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_ing_eop_mask_set(uint8_t instance, uint8_t fifo_idx, uint16_t mask, uint16_t eop_msb_mask)
{
	uint32_t reg_cfg_ing_eop_mask = 0;

	reg_cfg_ing_eop_mask = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_EOP_MASK, MASK, reg_cfg_ing_eop_mask, mask);
	reg_cfg_ing_eop_mask = RU_FIELD_SET(instance, PMA50_PFB, CFG_ING_EOP_MASK, EOP_MSB_MASK, reg_cfg_ing_eop_mask, eop_msb_mask);

	RU_REG_RAM_WRITE(instance, fifo_idx, PMA50_PFB, CFG_ING_EOP_MASK, reg_cfg_ing_eop_mask);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_eop_mask_set(instance=%d, mask=0x%x, eop_msb_mask=0x%x)\n", instance, mask, eop_msb_mask);

	return 0;
}

int pm_ag_drv_pma50_pfb_cfg_ing_eop_mask_get(uint8_t instance, uint8_t fifo_idx, uint16_t *mask, uint16_t *eop_msb_mask)
{
	uint32_t reg_cfg_ing_eop_mask;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, CFG_ING_EOP_MASK, reg_cfg_ing_eop_mask);

	*mask = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_EOP_MASK, MASK, reg_cfg_ing_eop_mask);
	*eop_msb_mask = RU_FIELD_GET(instance, PMA50_PFB, CFG_ING_EOP_MASK, EOP_MSB_MASK, reg_cfg_ing_eop_mask);

	PM_DEBUG("pm_ag_drv_pma50_pfb_cfg_ing_eop_mask_get(instance=%d, mask=0x%x, eop_msb_mask=0x%x)\n", instance, *mask, *eop_msb_mask);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_fifo_status_get(uint8_t instance, uint8_t *ing_full, uint8_t *ing_empty, uint8_t *egr_full, uint8_t *egr_empty)
{
	uint32_t reg_dbg_fifo_status;

	RU_REG_READ_IN_PLACE(instance, PMA50_PFB, DBG_FIFO_STATUS, reg_dbg_fifo_status);

	*ing_full = RU_FIELD_GET(instance, PMA50_PFB, DBG_FIFO_STATUS, ING_FULL, reg_dbg_fifo_status);
	*ing_empty = RU_FIELD_GET(instance, PMA50_PFB, DBG_FIFO_STATUS, ING_EMPTY, reg_dbg_fifo_status);
	*egr_full = RU_FIELD_GET(instance, PMA50_PFB, DBG_FIFO_STATUS, EGR_FULL, reg_dbg_fifo_status);
	*egr_empty = RU_FIELD_GET(instance, PMA50_PFB, DBG_FIFO_STATUS, EGR_EMPTY, reg_dbg_fifo_status);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_fifo_status_get(instance=%d, ing_full=0x%x, ing_empty=0x%x, egr_full=0x%x, egr_empty=0x%x)\n", instance, *ing_full, *ing_empty, *egr_full, *egr_empty);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_ingress_used_words_get(uint8_t instance, uint8_t fifo_idx, uint32_t *used_words)
{
	uint32_t reg_dbg_ingress_used_words;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, DBG_INGRESS_USED_WORDS, reg_dbg_ingress_used_words);

	*used_words = RU_FIELD_GET(instance, PMA50_PFB, DBG_INGRESS_USED_WORDS, USED_WORDS, reg_dbg_ingress_used_words);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_ingress_used_words_get(instance=%d, used_words=0x%x)\n", instance, *used_words);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_egress_used_words_get(uint8_t instance, uint8_t fifo_idx, uint32_t *used_words)
{
	uint32_t reg_dbg_egress_used_words;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, DBG_EGRESS_USED_WORDS, reg_dbg_egress_used_words);

	*used_words = RU_FIELD_GET(instance, PMA50_PFB, DBG_EGRESS_USED_WORDS, USED_WORDS, reg_dbg_egress_used_words);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_egress_used_words_get(instance=%d, used_words=0x%x)\n", instance, *used_words);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_ingress_bb_msg_trans_get(uint8_t instance, uint8_t fifo_idx, uint32_t *bb_msg_trans)
{
	uint32_t reg_dbg_ingress_bb_msg_trans;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, DBG_INGRESS_BB_MSG_TRANS, reg_dbg_ingress_bb_msg_trans);

	*bb_msg_trans = RU_FIELD_GET(instance, PMA50_PFB, DBG_INGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_dbg_ingress_bb_msg_trans);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_ingress_bb_msg_trans_get(instance=%d, bb_msg_trans=0x%x)\n", instance, *bb_msg_trans);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_egress_bb_msg_trans_get(uint8_t instance, uint8_t fifo_idx, uint32_t *bb_msg_trans)
{
	uint32_t reg_dbg_egress_bb_msg_trans;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, DBG_EGRESS_BB_MSG_TRANS, reg_dbg_egress_bb_msg_trans);

	*bb_msg_trans = RU_FIELD_GET(instance, PMA50_PFB, DBG_EGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_dbg_egress_bb_msg_trans);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_egress_bb_msg_trans_get(instance=%d, bb_msg_trans=0x%x)\n", instance, *bb_msg_trans);

	return 0;
}

int pm_ag_drv_pma50_pfb_dbg_ingress_credit_cnt_get(uint8_t instance, uint8_t fifo_idx, uint32_t *ingress_credit_cnt)
{
	uint32_t reg_dbg_ingress_credit_cnt;

	RU_REG_RAM_READ_IN_PLACE(instance, fifo_idx, PMA50_PFB, DBG_INGRESS_CREDIT_CNT, reg_dbg_ingress_credit_cnt);

	*ingress_credit_cnt = RU_FIELD_GET(instance, PMA50_PFB, DBG_INGRESS_CREDIT_CNT, INGRESS_CREDIT_CNT, reg_dbg_ingress_credit_cnt);

	PM_DEBUG("pm_ag_drv_pma50_pfb_dbg_ingress_credit_cnt_get(instance=%d, ingress_credit_cnt=0x%x)\n", instance, *ingress_credit_cnt);

	return 0;
}

