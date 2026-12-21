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

#ifndef _DRV_XXV_ONU_XXV_ONU_TOP_AG_H_
#define _DRV_XXV_ONU_XXV_ONU_TOP_AG_H_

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
    bdmf_boolean cfg_tod_rst_n;
    bdmf_boolean cfg_olt_pmcrx0_rst_n;
    bdmf_boolean cfg_olt_pmctx0_rst_n;
    bdmf_boolean cfg_xxv_mprs0_rst_n;
    bdmf_boolean cfg_xxv_pcs0_rst_n;
    bdmf_boolean cfg_xxvif_rst_n;
    bdmf_boolean cfg_xxv_epn_rst_n;
    bdmf_boolean cfg_xxv_1g_path_rst_n;
    bdmf_boolean cfg_xxv_top_rst_n;
} xxv_onu_top_xxv_onu_top_pbi_reset;

typedef struct
{
    bdmf_boolean xxv_top_regs_err_int;
    bdmf_boolean xxv_top_sw_int;
    bdmf_boolean xxvif_pbi_int;
    bdmf_boolean xxv_epn_pbi_int;
    bdmf_boolean xxv_pcs0_pbi_int;
    bdmf_boolean xxv_mprs0_pbi_int;
} xxv_onu_top_xxv_onu_top_pbi_int;

typedef struct
{
    bdmf_boolean xxv_top_regs_err_int_mask;
    bdmf_boolean xxv_top_sw_int_mask;
    bdmf_boolean xxvif_pbi_int_mask;
    bdmf_boolean xxv_epn_pbi_int_mask;
    bdmf_boolean xxv_pcs0_pbi_int_mask;
    bdmf_boolean xxv_mprs0_pbi_int_mask;
} xxv_onu_top_xxv_onu_top_pbi_int_mask;

typedef struct
{
    bdmf_boolean cfg_xxv_onu_use_txclk;
    bdmf_boolean cfgenoltrxfrag0;
    uint8_t cfg_use_pcs_laser_en;
    bdmf_boolean cfgencrc8alt0;
    bdmf_boolean cfgenup25g0;
    bdmf_boolean cfg_pcs_tx_rx_loopback0;
    bdmf_boolean cfgpcsrxaemode0;
    bdmf_boolean cfgolttx0;
    bdmf_boolean cfgonutxoltrxloopback0;
    bdmf_boolean cfgolttxonurxloopback0;
    bdmf_boolean cfg_xxv_onu_enable0;
} xxv_onu_top_xxv_onu_top_mode_ch0;

typedef struct
{
    bdmf_boolean cfg_tod_load_ns;
    bdmf_boolean cfg_tod_5g;
    bdmf_boolean cfg_tod_read;
    uint8_t cfg_tod_read_sel;
    bdmf_boolean cfg_tod_pps_clear;
    bdmf_boolean cfg_tod_load;
    uint32_t cfg_tod_seconds;
} xxv_onu_top_epon_top_tod_config;

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set(const xxv_onu_top_xxv_onu_top_pbi_reset *xxv_onu_top_pbi_reset);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get(xxv_onu_top_xxv_onu_top_pbi_reset *xxv_onu_top_pbi_reset);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set(const xxv_onu_top_xxv_onu_top_pbi_int *xxv_onu_top_pbi_int);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_get(xxv_onu_top_xxv_onu_top_pbi_int *xxv_onu_top_pbi_int);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_set(const xxv_onu_top_xxv_onu_top_pbi_int_mask *xxv_onu_top_pbi_int_mask);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_get(xxv_onu_top_xxv_onu_top_pbi_int_mask *xxv_onu_top_pbi_int_mask);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_set(bdmf_boolean cfg_xxv_top_sw_int);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_get(bdmf_boolean *cfg_xxv_top_sw_int);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set(const xxv_onu_top_xxv_onu_top_mode_ch0 *xxv_onu_top_mode_ch0);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get(xxv_onu_top_xxv_onu_top_mode_ch0 *xxv_onu_top_mode_ch0);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_set(bdmf_boolean cfg_ts48_pre_sync_fifo_disable0, uint8_t cfg_ts48_pre_sync_fifo_load_rate0, uint16_t cfg_ts48_offset0);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_get(bdmf_boolean *cfg_ts48_pre_sync_fifo_disable0, uint8_t *cfg_ts48_pre_sync_fifo_load_rate0, uint16_t *cfg_ts48_offset0);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_spare_set(uint32_t cfg_xxv_top_spare_regs);
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_spare_get(uint32_t *cfg_xxv_top_spare_regs);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_config_set(const xxv_onu_top_epon_top_tod_config *epon_top_tod_config);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_config_get(xxv_onu_top_epon_top_tod_config *epon_top_tod_config);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_ns_set(uint32_t cfg_tod_ns);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_ns_get(uint32_t *cfg_tod_ns);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_mpcp_set(uint32_t cfg_tod_mpcp);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_mpcp_get(uint32_t *cfg_tod_mpcp);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_msb_get(uint16_t *ts48_epon_read_msb);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_lsb_get(uint32_t *ts48_epon_read_lsb);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tsec_get(uint32_t *tsec_epon_read);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_tns_epon_get(uint32_t *tns_epon_read);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_match_value_set(uint32_t cfg_ts48_mpcp_match_value);
bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_match_value_get(uint32_t *cfg_ts48_mpcp_match_value);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_xxv_onu_top_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

