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

#ifndef _DRV_XXV_ONU_WAN_MPRS0_AG_H_
#define _DRV_XXV_ONU_WAN_MPRS0_AG_H_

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
    bdmf_boolean cfgencrc8bitflip;
    bdmf_boolean cfg_en_mprs_lpbk_onu;
    bdmf_boolean cfg_en_fec_onu;
    bdmf_boolean cfg_en_p2p;
    bdmf_boolean cfg_en_mprs_lpbk_0;
    bdmf_boolean cfg_en_fec_0;
    bdmf_boolean xxv_not_ready;
    bdmf_boolean xxv_mprs_ram_rst_n;
    bdmf_boolean xxv_mprs_rx_rst_n_onu;
    bdmf_boolean xxv_mprs_tx_rst_n_onu;
    bdmf_boolean xxv_mprs_rx_rst_n_0;
    bdmf_boolean xxv_mprs_tx_rst_n_0;
} wan_mprs0_xxv_mprs_control;

typedef struct
{
    bdmf_boolean mprs_olt_rx_non_disc_anomaly_int;
    bdmf_boolean mprs_olt_rx_disc_anomaly_int;
    bdmf_boolean mprs_olt_tx_fifo_overrun_int;
    bdmf_boolean mprs_onu_tx_fifo_overrun_int;
    bdmf_boolean mprs_olt_tx_parity_misalign_int;
    bdmf_boolean mprs_onu_tx_parity_misalign_int;
    bdmf_boolean mprs_olt_tx_parity_insert_int;
    bdmf_boolean mprs_onu_tx_parity_insert_int;
    bdmf_boolean mprs_olt_rx_fifo_error_int;
    bdmf_boolean mprs_onu_rx_fifo_error_int;
    bdmf_boolean mprs_tx_onu_error_ev_int;
    bdmf_boolean mprs_tx_0_error_ev_int;
} wan_mprs0_xxv_ecc_interrupt_status;

typedef struct
{
    bdmf_boolean mprs_olt_rx_non_disc_anomaly_int_mask;
    bdmf_boolean mprs_olt_rx_disc_anomaly_int_mask;
    bdmf_boolean mprs_olt_tx_fifo_overrun_int_mask;
    bdmf_boolean mprs_onu_tx_fifo_overrun_int_mask;
    bdmf_boolean mprs_olt_tx_parity_misalign_mask;
    bdmf_boolean mprs_onu_tx_parity_misalign_mask;
    bdmf_boolean mprs_olt_tx_parity_insert_mask;
    bdmf_boolean mprs_onu_tx_parity_insert_mask;
    bdmf_boolean mprs_olt_rx_fifo_error_mask;
    bdmf_boolean mprs_onu_rx_fifo_error_mask;
    bdmf_boolean mprs_tx_onu_error_ev_mask;
    bdmf_boolean mprs_tx_0_error_ev_mask;
} wan_mprs0_xxv_ecc_interrupt_mask;

typedef struct
{
    bdmf_boolean cfg_dis_esh_sync_onu;
    bdmf_boolean cfg_dis_esh_sync_0;
    bdmf_boolean cfg_dis_ech_sync_onu;
    bdmf_boolean cfg_dis_ech_sync_0;
    bdmf_boolean cfg_mprs_rx_bypass_onu;
    bdmf_boolean cfg_mprs_rx_bypass_0;
    bdmf_boolean cfg_mprs_rx_frc_resync_onu;
    uint8_t cfg_epam_wr_adj_0;
    uint8_t cfg_mpcp_rx_adj_0;
} wan_mprs0_xxv_mprs_rx_fifo_ctl;

typedef struct
{
    uint8_t cfgraidiscardcnt_olt;
    uint8_t cfghalfthresh4rovrdet_olt;
    uint8_t cfgrovrprtctthresh_olt;
    uint8_t cfgdiscsyncptroffset_onu;
    uint8_t cfgdiscsyncptroffset_olt;
    bdmf_boolean cfgenraidiscard_olt;
    bdmf_boolean cfgenrovrprtct_olt;
    bdmf_boolean cfgendiscplid_olt;
    bdmf_boolean cfgendiscwindow_olt;
} wan_mprs0_xxv_mprs_rx_fifo_ctl_2;

typedef struct
{
    uint8_t cfgraififocenter_onu;
    uint8_t cfgieififocenter_onu;
    uint8_t cfghalfthresh4rovrdet_onu;
    uint8_t cfgrovrprtctthresh_onu;
    bdmf_boolean cfgenpcsraidiscard_onu;
    bdmf_boolean cfgenpcsieidiscard_onu;
    bdmf_boolean cfgenrovrprtct_onu;
} wan_mprs0_xxv_mprs_rx_fifo_ctl_3;

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_control_set(const wan_mprs0_xxv_mprs_control *xxv_mprs_control);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_control_get(wan_mprs0_xxv_mprs_control *xxv_mprs_control);
bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_status_set(const wan_mprs0_xxv_ecc_interrupt_status *xxv_ecc_interrupt_status);
bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_status_get(wan_mprs0_xxv_ecc_interrupt_status *xxv_ecc_interrupt_status);
bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_set(const wan_mprs0_xxv_ecc_interrupt_mask *xxv_ecc_interrupt_mask);
bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_get(wan_mprs0_xxv_ecc_interrupt_mask *xxv_ecc_interrupt_mask);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_command_set(bdmf_boolean dataportbusy, uint8_t portselect, uint8_t portopcode, uint16_t portaddress);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_command_get(bdmf_boolean *dataportbusy, uint8_t *portselect, uint8_t *portopcode, uint16_t *portaddress);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_0_set(uint32_t portdata0);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_0_get(uint32_t *portdata0);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_1_set(uint32_t portdata1);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_1_get(uint32_t *portdata1);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_2_set(uint32_t portdata2);
bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_2_get(uint32_t *portdata2);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set(uint8_t cfg_tx_rd_offset_onu, uint8_t cfg_tx_rd_offset_0);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_get(uint8_t *cfg_tx_rd_offset_onu, uint8_t *cfg_tx_rd_offset_0);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl *xxv_mprs_rx_fifo_ctl);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_get(wan_mprs0_xxv_mprs_rx_fifo_ctl *xxv_mprs_rx_fifo_ctl);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_spare_set(uint32_t cfg_xxv_mprs_spare_regs);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_spare_get(uint32_t *cfg_xxv_mprs_spare_regs);
bdmf_error_t ag_drv_wan_mprs0_xxv_disc_plid_set(uint16_t cfgdiscplid_1, uint16_t cfgdiscplid_0);
bdmf_error_t ag_drv_wan_mprs0_xxv_disc_plid_get(uint16_t *cfgdiscplid_1, uint16_t *cfgdiscplid_0);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_global_mpcp_eq_get(uint32_t *glb_mpcp_eq);
bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_tx_esh_cnt_get(uint16_t *esh_olt_tx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_tx_ech_cnt_get(uint16_t *ech_olt_tx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_rx_esh_cnt_get(uint16_t *esh_olt_rx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_rx_ech_cnt_get(uint16_t *ech_olt_rx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_tx_esh_cnt_get(uint16_t *esh_onu_tx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_tx_ech_cnt_get(uint16_t *ech_onu_tx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_rx_esh_cnt_get(uint16_t *esh_onu_rx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_rx_ech_cnt_get(uint16_t *ech_onu_rx_cnt_stat);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl_2 *xxv_mprs_rx_fifo_ctl_2);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_get(wan_mprs0_xxv_mprs_rx_fifo_ctl_2 *xxv_mprs_rx_fifo_ctl_2);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl_3 *xxv_mprs_rx_fifo_ctl_3);
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_get(wan_mprs0_xxv_mprs_rx_fifo_ctl_3 *xxv_mprs_rx_fifo_ctl_3);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_wan_mprs0_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

