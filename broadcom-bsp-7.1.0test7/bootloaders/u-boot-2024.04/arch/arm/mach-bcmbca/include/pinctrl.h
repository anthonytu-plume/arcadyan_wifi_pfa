// SPDX-License-Identifier: GPL-2.0+
/*
 *
 *  Copyright 2024 Broadcom Ltd.
 */

#include <linux/types.h>
#include <log.h>


#define PINMUX_ADDR_SHIFT       0
#define PINMUX_ADDR_MASK        (0xfff<<PINMUX_ADDR_SHIFT)
#define PINMUX_DATA_SHIFT       12
#define PINMUX_DATA_MASK        (0x3f<<PINMUX_DATA_SHIFT)

#define LOAD_MUX_REG_CMD        0x21
#define LOAD_PAD_CTRL_CMD       0x22
#define LOAD_SELECT_CMD         0x23
#define LOAD_PULL_REG_CMD	    0x24

/*===================================================*/

typedef struct pinctrl_reg {
	u32 test_port_block_data_msb;
	u32 test_port_block_data_lsb;
	u32 test_port_cmd;
	u32 diag_read_back;
	u32 diag_read_back_hi;
}pinctrl_reg;

/* pinmux function */
int bcmbca_pinmux_set(volatile struct pinctrl_reg *regp, int pin, int func);
int bcmbca_set_input_select(volatile struct pinctrl_reg *regp, unsigned int pin);
int bcmbca_pin_pull_config_set(volatile struct pinctrl_reg *regp, unsigned int pin, unsigned int pull_up);

/* pinmux smb function */
int bcmbca_pinmux_set_smb(int pin, int func);
int bcmbca_set_input_select_smb(unsigned int pin);
int bcmbca_pin_pull_config_set_smb(unsigned int pin, unsigned int pull_up);
