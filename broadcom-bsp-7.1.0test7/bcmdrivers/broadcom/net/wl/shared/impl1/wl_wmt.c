/*
    Copyright (c) 2025 Broadcom
    All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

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

/**
 * =============================================================================
 *
 * WLAN Wifi MAC Telemetry related functions
 *
 * =============================================================================
 */

#include <typedefs.h>
#include <linuxver.h>
#include <osl.h>
#include "bp3_license.h"


#if defined(BCM_WIFI_MAC_TLM)
#include <linux/bcm_log.h>
#include "wl_wmt.h"

void wl_wmt_register_cb(void* cfg_cb, void* ops_cb, bool is_dhd)
{
	bcmFun_t *cfg_func = (bcmFun_t *) cfg_cb;
	bcmFun_t *ops_func = (bcmFun_t *) ops_cb;
	bcmFunId_t cfg_id, ops_id;

	if (is_dhd)
	{
		cfg_id = BCM_FUN_ID_WMT_SCORE_DHD_BIN_CFG;
		ops_id = BCM_FUN_ID_WMT_SCORE_DHD_MONITOR_OPS;
	}
	else
	{
		cfg_id = BCM_FUN_ID_WMT_SCORE_NIC_BIN_CFG;
		ops_id = BCM_FUN_ID_WMT_SCORE_NIC_MONITOR_OPS;
	}

	if (bcm_license_check(BP3_FEATURE_WMT) <= 0)
	{
		cfg_func = NULL;
		ops_func = NULL;
	}

	if (cfg_func)
		bcmFun_reg(cfg_id, cfg_func);
	else
		bcmFun_dereg(cfg_id);

	if (ops_func)
		bcmFun_reg(ops_id, ops_func);
	else
		bcmFun_dereg(ops_id);
}

EXPORT_SYMBOL(wl_wmt_register_cb);

#endif // BCM_WIFI_MAC_TLM
