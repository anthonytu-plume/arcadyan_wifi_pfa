/*
<:copyright-BRCM:2026:DUAL/GPL:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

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
/****************************************************************************
 * Pinctrl RPC Driver
 *
 * Author: Samyon Furman <samyon.furman@broadcom.com>
*****************************************************************************/
#ifndef _PINCTRL_RPC_SVC_H_
#define _PINCTRL_RPC_SVC_H_
#include <linux/types.h>
#include <linux/platform_device.h>
#include <itc_rpc.h>

int bcm_rpc_pinctrl_get_mux_func(uint32_t pin, uint32_t *func);
int bcm_rpc_pinctrl_set_mux_func(uint32_t pin, uint32_t func);
int bcm_rpc_pinctrl_get_sel_cfg(uint32_t pin, uint32_t *cfg);
int bcm_rpc_pinctrl_set_sel_cfg(uint32_t pin, uint32_t cfg);
int bcm_rpc_pinctrl_get_drv_strength(uint32_t pin, uint32_t *drv);
int bcm_rpc_pinctrl_set_drv_strength(uint32_t pin, uint32_t cfg);
int bcm_rpc_pinctrl_get_pad_cfg(uint32_t pin, uint32_t *cfg);
int bcm_rpc_pinctrl_set_pad_cfg(uint32_t pin, uint32_t cfg);

#endif

