/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright 2026 Broadcom Ltd.
 */

/****************************************************************************
 * Pinctrl RPC Driver
 *
 * Author: Samyon Furman <samyon.furman@broadcom.com>
 ****************************************************************************
 */
#ifndef _PINCTRL_RPC_SVC_H_
#define _PINCTRL_RPC_SVC_H_
#include <itc_rpc.h>

int bcm_rpc_pinctrl_get_mux_func(u32 pin, u32 *func);
int bcm_rpc_pinctrl_set_mux_func(u32 pin, u32 func);
int bcm_rpc_pinctrl_get_sel_cfg(u32 pin, u32 *cfg);
int bcm_rpc_pinctrl_set_sel_cfg(u32 pin, u32 cfg);
int bcm_rpc_pinctrl_get_drv_strength(u32 pin, u32 *drv);
int bcm_rpc_pinctrl_set_drv_strength(u32 pin, u32 cfg);
int bcm_rpc_pinctrl_get_pad_cfg(u32 pin, u32 *cfg);
int bcm_rpc_pinctrl_set_pad_cfg(u32 pin, u32 cfg);

#endif

