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
#include "drv_xxv_onu_xxv_epn_ag.h"
#include "drv_xxv_onu_wan_pcs0_ag.h"
#include "drv_xxv_onu_wan_mprs0_ag.h"
#include "drv_xxv_onu_wan_xxvif_ag.h"
#include "drv_xxv_onu_xxv_onu_top_ag.h"
#include "drv_clk_out_gpon_vpb_ag.h"
#include "drv_clk_out_gpon_nco_ag.h"
#include "drv_clk_out_gpon_clk_prg_swch_ag.h"
#include "drv_ldpc_ldpc_ag.h"
#include "drv_sgbe_onu_sgbe_onu_ag.h"
#include "drv_wan50_pfb_wan50_cfg_ag.h"
#include "drv_wan50_pfb_wan50_dbg_ag.h"
#include "drv_wan50_pfb_wan50_if_tx_mac_config_ag.h"
#include "drv_wan50_pfb_wan50_if_tx_mac_debug_ag.h"
#include "drv_wan50_pfb_if_rx_wan50_if_rx_config_ag.h"
#include "drv_wan50_pfb_if_rx_wan50_if_rx_debug_ag.h"
#include "drv_wan50_pfb_if_tx_wan50_if_tx_config_ag.h"
#include "drv_wan50_pfb_if_tx_wan50_if_tx_debug_ag.h"
#ifdef USE_BDMF_SHELL
void register_xxv_onu_drv_shell_commands(void)
{
    bdmfmon_handle_t driver_dir, epon_dir;

    driver_dir = bdmfmon_dir_find(NULL, "driver");

    if (!driver_dir)
    {
        driver_dir = bdmfmon_dir_add(NULL, "driver", "Device Drivers", NULL);

        if (!driver_dir)
            return;
    }

    epon_dir = bdmfmon_dir_add(driver_dir, "xxv_onu", "25G EPON Device Driver", NULL);

    if (!epon_dir)
        return;
    
    ag_drv_xxv_epn_cli_init(epon_dir);
    ag_drv_wan_pcs0_cli_init(epon_dir);
    ag_drv_wan_mprs0_cli_init(epon_dir);
    ag_drv_wan_xxvif_cli_init(epon_dir);
    ag_drv_xxv_onu_top_cli_init(epon_dir);  
    ag_drv_gpon_vpb_cli_init(epon_dir);
    ag_drv_gpon_nco_cli_init(epon_dir);
    ag_drv_gpon_clk_prg_swch_cli_init( epon_dir);
    ag_drv_ldpc_cli_init( epon_dir);
    ag_drv_sgbe_onu_cli_init( epon_dir);
    ag_drv_wan50_cfg_cli_init( epon_dir);
    ag_drv_wan50_dbg_cli_init( epon_dir);
    ag_drv_wan50_if_tx_mac_config_cli_init( epon_dir);
    ag_drv_wan50_if_tx_mac_debug_cli_init( epon_dir);
    ag_drv_wan50_if_rx_config_cli_init( epon_dir);
    ag_drv_wan50_if_rx_debug_cli_init( epon_dir);
    ag_drv_wan50_if_tx_config_cli_init( epon_dir);
    ag_drv_wan50_if_tx_debug_cli_init( epon_dir);
}
#endif


