// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2026 Broadcom Ltd.
 */

/****************************************************************************
 * Pinctrl RPC Driver
 *
 * Author: Samyon Furman <samyon.furman@broadcom.com>
 ****************************************************************************
 */
#include <linux/types.h>
#include <api_public.h>
#include <string.h>
#include <stdio.h>
#include "itc_rpc.h"
#include <pinctrl_rpc_svc.h>

#define RPC_SERVICE_VER_PINCTRL_CMD  0
#define RPC_SERVICE_VER_PINCTRL_REQUEST_TIMEOUT     (1) /* sec */

enum {
	PINCTRL_GET_MUX_FUNC = 0,
	PINCTRL_SET_MUX_FUNC,
	PINCTRL_GET_SEL_CFG,
	PINCTRL_SET_SEL_CFG,
	PINCTRL_GET_DRIVE_STRENGTH,
	PINCTRL_SET_DRIVE_STRENGTH,
	PINCTRL_GET_PAD_CFG,
	PINCTRL_SET_PAD_CFG,
	PINCTRL_MAX_FUNC
};

static int pinctrl_svc_msg_get_retcode(rpc_msg *msg)
{
	if (msg->data[0] == 0xffffffff)
		return 255;
	else
		return 0;
}

static inline int pmc_svc_request(rpc_msg *msg)
{
	int ret = 0;

	ret = rpc_send_request_timeout(RPC_TUNNEL_ARM_SMC_NS, msg, RPC_SERVICE_VER_PINCTRL_REQUEST_TIMEOUT);
	if (ret) {
		printf("%s:%d : ERROR: rpc_send_request failure (%d)\n", __func__, __LINE__, ret);
		return -1;
	}

	ret = pinctrl_svc_msg_get_retcode(msg);
	if (ret)
		printf("%s:%d : ERROR:rpc_send_request failure (%d)\n", __func__, __LINE__, ret);

	return ret;
}

int bcm_rpc_pinctrl_get_mux_func(u32 pin, u32 *func)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_MUX_FUNC,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	*func = msg.data[1];

	return ret;
}

int bcm_rpc_pinctrl_set_mux_func(u32 pin, u32 func)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_MUX_FUNC,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, func, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	return ret;
}

int bcm_rpc_pinctrl_get_sel_cfg(u32 pin, u32 *cfg)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_SEL_CFG,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	*cfg = msg.data[1];

	return ret;
}

int bcm_rpc_pinctrl_set_sel_cfg(u32 pin, u32 cfg)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_SEL_CFG,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, cfg, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	return ret;
}

int bcm_rpc_pinctrl_get_drv_strength(u32 pin, u32 *drv)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_DRIVE_STRENGTH,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	*drv = msg.data[1];

	return ret;
}

int bcm_rpc_pinctrl_set_drv_strength(u32 pin, u32 drv)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_DRIVE_STRENGTH,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, drv, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	return ret;
}

int bcm_rpc_pinctrl_get_pad_cfg(u32 pin, u32 *cfg)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_PAD_CFG,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	*cfg = msg.data[1];

	return ret;
}

int bcm_rpc_pinctrl_set_pad_cfg(u32 pin, u32 cfg)
{
	int ret = 0;
	rpc_msg msg = {};

	rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_PAD_CFG,
		     RPC_SERVICE_VER_PINCTRL_CMD, pin, cfg, 0);

	ret = pmc_svc_request(&msg);
	if (ret) {
		printf("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
		return -1;
	}

	return ret;
}

