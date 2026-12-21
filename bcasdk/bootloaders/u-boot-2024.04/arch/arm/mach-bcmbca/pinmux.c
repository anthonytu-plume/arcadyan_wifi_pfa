/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright 2019 Broadcom Ltd.
 */

#include "pinctrl.h"
#include <pinctrl_rpc_svc.h>

/* this function is intended to be shared in SPL / TPL / UBOOT */
int bcmbca_pinmux_set(volatile struct pinctrl_reg *regp, int pin, int func)
{
	uint32_t data = 0;

	data |= pin;
	data |= (func << PINMUX_DATA_SHIFT);

	debug("pinmux %d func %d\n", pin, func);

	regp->test_port_block_data_msb = 0;
	regp->test_port_block_data_lsb = data;
	regp->test_port_cmd = LOAD_MUX_REG_CMD;

	return 0;
}

int bcmbca_set_input_select(volatile struct pinctrl_reg *regp, unsigned int pin)
{
#define SELECT_VALUE            0x2b

	u32 tp_blk_data_lsb;

	tp_blk_data_lsb = pin;
	tp_blk_data_lsb |= (SELECT_VALUE << PINMUX_DATA_SHIFT);

	regp->test_port_block_data_msb = 0;
	regp->test_port_block_data_lsb = tp_blk_data_lsb;
	regp->test_port_cmd = LOAD_PAD_CTRL_CMD;

	return 0;
}

int bcmbca_pin_pull_config_set(volatile struct pinctrl_reg *regp, unsigned int pin, unsigned int pull_up)
{
#define PULL_DOWN		0x1
#define PULL_UP			0x2
#define PULL_REG_EN		0x4

	u32 tp_blk_data_lsb, pull_cfg;

	if (pull_up)
		pull_cfg = PULL_UP;
	else
		pull_cfg = PULL_DOWN;
	pull_cfg |= PULL_REG_EN;

	tp_blk_data_lsb = pin;
	tp_blk_data_lsb |= (pull_cfg << PINMUX_DATA_SHIFT);

	regp->test_port_block_data_msb = 0;
	regp->test_port_block_data_lsb = tp_blk_data_lsb;
	regp->test_port_cmd = LOAD_PULL_REG_CMD;

	return 0;
}

__weak int bcm_rpc_pinctrl_set_mux_func(u32 pin, u32 func)
{
	return 0;
}

__weak int bcm_rpc_pinctrl_set_sel_cfg(u32 pin, u32 cfg)
{
	return 0;
}

__weak int bcm_rpc_pinctrl_set_pad_cfg(u32 pin, u32 cfg)
{
	return 0;
}

int bcmbca_pinmux_set_smb(int pin, int func)
{
	return bcm_rpc_pinctrl_set_mux_func(pin, func);
}

int bcmbca_set_input_select_smb(unsigned int pin)
{
#define SEL_INPUT_ENABLE 5
	return bcm_rpc_pinctrl_set_sel_cfg(pin, SEL_INPUT_ENABLE);
}

int bcmbca_pin_pull_config_set_smb(unsigned int pin, unsigned int pull_up)
{
#define PULL_DOWN		0x1
#define PULL_UP			0x2
#define PULL_REG_EN		0x4

	u32 pull_cfg = PULL_REG_EN;

	if (pull_up)
		pull_cfg |= PULL_UP;
	else
		pull_cfg |= PULL_DOWN;

	return bcm_rpc_pinctrl_set_pad_cfg(pin, pull_cfg);
}

