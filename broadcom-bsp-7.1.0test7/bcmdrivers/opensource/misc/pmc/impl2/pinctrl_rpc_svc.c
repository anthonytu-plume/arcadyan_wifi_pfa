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
 * Pinmux RPC Service Driver
 *
 * Author: Samyon Furman <samyon.furman@broadcom.com>
*****************************************************************************/
#include <linux/module.h>
#include <linux/types.h>
#include <linux/dma-mapping.h>
#include <linux/platform_device.h>
#include <itc_rpc.h>
#include <pinctrl_rpc_svc.h>
#include <pmc_rpc.h>

#define RPC_SERVICE_VER_PINCTRL_CMD  0 

enum
{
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

static uint8_t pinctrl_svc_msg_get_retcode(rpc_msg *msg)
{
    if (msg->data[0] == 0xffffffff)
        return 255;
    else
        return 0;
}

int bcm_rpc_pinctrl_get_mux_func(uint32_t pin, uint32_t *func)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_MUX_FUNC,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    *func = msg.data[1];

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_get_mux_func);

int bcm_rpc_pinctrl_set_mux_func(uint32_t pin, uint32_t func)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_MUX_FUNC,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, func, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_set_mux_func);

int bcm_rpc_pinctrl_get_sel_cfg(uint32_t pin, uint32_t *cfg)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_SEL_CFG,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    *cfg = msg.data[1];

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_get_sel_cfg);

int bcm_rpc_pinctrl_set_sel_cfg(uint32_t pin, uint32_t cfg)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_SEL_CFG,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, cfg, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_set_sel_cfg);

int bcm_rpc_pinctrl_get_drv_strength(uint32_t pin, uint32_t *drv)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_DRIVE_STRENGTH,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    *drv = msg.data[1];

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_get_drv_strength);

int bcm_rpc_pinctrl_set_drv_strength(uint32_t pin, uint32_t drv)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_DRIVE_STRENGTH,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, drv, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_set_drv_strength);

int bcm_rpc_pinctrl_get_pad_cfg(uint32_t pin, uint32_t *cfg)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_GET_PAD_CFG,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, 0, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    *cfg = msg.data[1];

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_get_pad_cfg);

int bcm_rpc_pinctrl_set_pad_cfg(uint32_t pin, uint32_t cfg)
{
    int ret = 0;
    rpc_msg msg={};

    rpc_msg_init(&msg, RPC_SERVICE_PINCTRL, PINCTRL_SET_PAD_CFG,
                RPC_SERVICE_VER_PINCTRL_CMD, pin, cfg, 0);

    ret = pmc_svc_request(&msg, pinctrl_svc_msg_get_retcode);
    if (ret)
    {
        printk("%s:%d : ERROR: pmc_svc_request %u\n", __func__, __LINE__, ret);
        return -1;
    }

    return ret;
}
EXPORT_SYMBOL(bcm_rpc_pinctrl_set_pad_cfg);


