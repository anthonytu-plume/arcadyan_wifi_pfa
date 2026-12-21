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

#ifndef _DRV_WAN50_PFB_WAN50_DBG_AG_H_
#define _DRV_WAN50_PFB_WAN50_DBG_AG_H_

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
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_fifo_status_get(uint8_t *ing_full, uint8_t *ing_empty, uint8_t *egr_full, uint8_t *egr_empty);
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_used_words_get(uint8_t i, uint32_t *used_words);
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_egress_used_words_get(uint8_t i, uint32_t *used_words);
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_bb_msg_trans_get(uint8_t i, uint32_t *bb_msg_trans);
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_egress_bb_msg_trans_get(uint8_t i, uint32_t *bb_msg_trans);
bdmf_error_t ag_drv_wan50_dbg_pfb_dbg_ingress_credit_cnt_get(uint8_t i, uint32_t *ingress_credit_cnt);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_wan50_dbg_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

