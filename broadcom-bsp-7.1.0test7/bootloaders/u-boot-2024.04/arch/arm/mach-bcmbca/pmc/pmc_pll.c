// SPDX-License-Identifier: GPL-2.0+
/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 */

#include "pmc_drv.h"
#include "clk_rst.h"
#include "asm/arch/BPCM.h"
#include "asm/arch/pmc_pll.h"

int pll_vco_freq_get(unsigned int pll_addr, unsigned int *fvco);
int pll_vco_freq_get(unsigned int pll_addr, unsigned int *fvco)
{
	int ret = 0;
	u32 ndiv, pdiv;

	ret = pmc_pll_get_ndiv_pdiv(pll_addr, &ndiv, &pdiv);

	if (!ret)
		*fvco = (PLL_REFCLK * ndiv) / pdiv;

	return ret;
}

int pll_ch_freq_get(unsigned int pll_addr, unsigned int ch, unsigned int *freq)
{
	int ret;
	unsigned int fvco, mdiv;

	ret = pll_vco_freq_get(pll_addr, &fvco);
	if (ret != 0)
		return -1;

	ret = pmc_pll_get_chn_mdiv(pll_addr, ch, &mdiv);
	if (ret != 0)
		return -1;

	*freq = fvco / mdiv;

	return 0;
}

int biu_ch_freq_get(unsigned int ch, unsigned int *freq)
{
	return pll_ch_freq_get(PMB_ADDR_BIU_PLL, ch, freq);
}

#if defined(PMB_ADDR_RDPPLL)
unsigned long get_rdp_freq(unsigned int *rdp_freq)
{
	return pll_ch_freq_get(PMB_ADDR_RDPPLL, XRDPPLL_RUNNER_CHANNEL, rdp_freq);
}
#endif

int pll_ch_freq_set(unsigned int pll_addr, unsigned int ch, unsigned int mdiv)
{
	return pmc_pll_set_chn_mdiv(pll_addr, ch, mdiv);
}

int pll_ch_freq_set_offs(unsigned int pll_addr, unsigned int ch, unsigned int mdiv, unsigned int offset)
{
	/* offset is not needed as it can be calculated with pll_addr and ch */
	return pll_ch_freq_set(pll_addr, ch, mdiv);
}

int pll_ch_mdiv_get(unsigned int pll_addr, unsigned int ch, unsigned int *pmdiv);
int pll_ch_mdiv_get(unsigned int pll_addr, unsigned int ch, unsigned int *pmdiv)
{
	return pmc_pll_get_chn_mdiv(pll_addr, ch, pmdiv);
}

int pll_ch_mdiv_set(unsigned int pll_addr, unsigned int ch, unsigned int mdiv);
int pll_ch_mdiv_set(unsigned int pll_addr, unsigned int ch, unsigned int mdiv)
{
	return pmc_pll_set_chn_mdiv(pll_addr, ch, mdiv);
}

#if defined(CONFIG_BCM6775)
int pll_enable_bt_xtal_out(void)
{
	CLKRST_XTAL_OFFCHIP_BUS xtal_offchip_bus;
	int ret;

	ret = ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST,
			       CLKRSTBPCMRegOffset(xtal_offchip_bus), &xtal_offchip_bus.Reg32);
	if (ret)
		return ret;

	xtal_offchip_bus.Bits.xtal_bbclkbuf1_p_pu = 1;
	return WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST,
				 CLKRSTBPCMRegOffset(xtal_offchip_bus), xtal_offchip_bus.Reg32);
}

int pll_set_xtal_vout_ctrl(int val)
{
	XTAL_LDO xtal_ldo;
	int ret;

	ret = ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST,
			       CLKRSTBPCMRegOffset(xtal_ldo), &xtal_ldo.Reg32);
	if (ret)
		return ret;

	xtal_ldo.Bits.xtal_ldo_vout_ctrl = val;

	return WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST,
				 CLKRSTBPCMRegOffset(xtal_ldo), xtal_ldo.Reg32);
}

int pll_set_xtal_xcore_pmos_nmos(int pmos, int nmos)
{
	XTAL_XCORE xtal_xcore;
	int ret;

	ret = ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST,
			       CLKRSTBPCMRegOffset(xtal_xcore), &xtal_xcore.Reg32);
	if (ret)
		return ret;

	xtal_xcore.Bits.xtal_xcore_pmos = pmos;
	xtal_xcore.Bits.xtal_xcore_nmos = nmos;

	return WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST,
				 CLKRSTBPCMRegOffset(xtal_xcore), xtal_xcore.Reg32);
}

#endif
