// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2015 Broadcom
 */

/*
 * pmc_xport.c
 *
 * Created on  May 2022
 * Author: Yuval Raviv
 */

#include <linux/errno.h>
#include "pmc_drv.h"
#include "asm/arch/BPCM.h"

int pmc_xport_power_on(int xport_id)
{
#if IS_BCMCHIP(6813) || IS_BCMCHIP(6888) || \
	IS_BCMCHIP(68880) || IS_BCMCHIP(6837) || IS_BCMCHIP(4918) || IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
	u32 data;
	int port_offset;

	switch (xport_id) {
	case 0:
		port_offset = BPCMETHRegOffset(xport0_cntrl);
		break;
#if !(IS_BCMCHIP(6776) || IS_BCMCHIP(6775))
	case 1:
		port_offset = BPCMETHRegOffset(xport1_cntrl);
		break;
#if IS_BCMCHIP(6888) || IS_BCMCHIP(68880) || IS_BCMCHIP(6837)
	case 2:
		port_offset = BPCMETHRegOffset(xport2_cntrl);
		break;
#endif
#endif
	default:
		return -ENODEV;
	}

	/* tsclk_clk_en(b6)=1 data_path_cclk_clk_en(b5)=1 cclk_clk_en(b4)=1
	 * tsc_clk_gated_clk_en(b3)=1 tsc_clk_en(b2)=1 sys_clk_en(b1)=1
	 * sw_init(b0)=0
	 * for 4918, it shows cclk_clk_en(b4) is no longer available,
	 * and should be configured with 0.
	 */
#if IS_BCMCHIP(4918)
	data = 0x6e;
#elif IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
	data = 0xf4;  /* tsclk_clk_en(b7)=1, tsc_clk_en(b6)=1, data_path_cclk_clk_en(b5)=1,	   */
				  /* cnp_cm7_clk_en(b4)=1, cnp_clk_en(b2)=1, mpm_init(b1)=0, sw_init(b0)=0 */
#else
	data = 0x7e;
#endif
	WriteBPCMRegister(PMB_ADDR_ETH, port_offset, data);
#endif
	return 0;
}
