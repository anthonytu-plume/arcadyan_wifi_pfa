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

#ifndef _DRV_WAN50_PFB_WAN50_CFG_AG_H_
#define _DRV_WAN50_PFB_WAN50_CFG_AG_H_

#include "access_macros.h"
#if !defined(_CFE_)
#include "bdmf_interface.h"
#else
#include "bdmf_data_types.h"
#include "bdmf_errno.h"
#endif
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
typedef struct
{
    bdmf_boolean fifo_en;
    uint8_t to_val;
    uint8_t my_ch_addr;
    uint8_t egr_ch_addr;
    uint8_t egr_bb_id;
    uint8_t wrr_val;
    bdmf_boolean init_addr_en;
    uint8_t if_width;
    bdmf_boolean eop_en;
    bdmf_boolean iso_input;
} wan50_cfg_pfb_cfg_ing;

typedef struct
{
    bdmf_boolean fifo_en;
    uint8_t cr_rep_gran;
    uint8_t my_ch_addr;
    uint8_t ing_ch_addr;
    uint8_t init_cr;
    uint8_t ing_bb_id;
    bdmf_boolean init_addr_en;
    uint8_t if_width;
    bdmf_boolean flush_en;
    bdmf_boolean iso_input;
} wan50_cfg_pfb_cfg_egr;

typedef struct
{
    bdmf_boolean arb_scheme;
    bdmf_boolean route_addr_overwr_en;
    uint8_t src_bb_id;
    bdmf_boolean src_bb_id_ovr_en;
    uint8_t flush_pace_timeout;
    uint16_t route_addr_overwr_val;
} wan50_cfg_pfb_cfg_gbl;

bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_set(uint8_t i, const wan50_cfg_pfb_cfg_ing *pfb_cfg_ing);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_get(uint8_t i, wan50_cfg_pfb_cfg_ing *pfb_cfg_ing);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_set(uint8_t i, const wan50_cfg_pfb_cfg_egr *pfb_cfg_egr);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_get(uint8_t i, wan50_cfg_pfb_cfg_egr *pfb_cfg_egr);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_gbl_set(const wan50_cfg_pfb_cfg_gbl *pfb_cfg_gbl);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_gbl_get(wan50_cfg_pfb_cfg_gbl *pfb_cfg_gbl);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_pwire_set(uint8_t i, uint8_t mask, uint8_t to_val, uint8_t ing_spare_cfg, uint16_t pwire_val);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_pwire_get(uint8_t i, uint8_t *mask, uint8_t *to_val, uint8_t *ing_spare_cfg, uint16_t *pwire_val);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_pwire_set(uint8_t i, uint8_t mask, uint8_t to_val, uint8_t egr_spare_cfg, uint16_t pwire_val);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_egr_pwire_get(uint8_t i, uint8_t *mask, uint8_t *to_val, uint8_t *egr_spare_cfg, uint16_t *pwire_val);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_set(uint8_t i, uint16_t mask, uint16_t eop_msb_mask);
bdmf_error_t ag_drv_wan50_cfg_pfb_cfg_ing_eop_mask_get(uint8_t i, uint16_t *mask, uint16_t *eop_msb_mask);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_wan50_cfg_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

