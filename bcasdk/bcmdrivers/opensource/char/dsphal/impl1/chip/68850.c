/****************************************************************************
 *
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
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
 *
 ***************************************************************************/
#ifndef _CFE_
#include <linux/delay.h>
#endif

#include <dsphal_pcm.h>

#define WAN_TOP_BASE		0x80100000
#define GPON_VPB_ADDR_VPE_RESET	0x8014a400

void pcm_cfg_dpll_div(void)
{
#ifdef BRCM_NTR_SUPPORT
   void __iomem *res_wan_top_base = ioremap(WAN_TOP_BASE, 0x40e4);
   void __iomem *res_gpon_vpb_reset = ioremap(GPON_VPB_ADDR_VPE_RESET, 0x350);
   if( !res_wan_top_base )
      DHLOG_INFO("%s: res_wan_top_base invalid.\n",__func__);
   if( !res_gpon_vpb_reset )
      DHLOG_INFO("%s: res_gpon_vpb_reset invalid.\n",__func__);

   /* Set  notClkPrgRst to 1 */
   writel(0x00000002, res_gpon_vpb_reset);		/* 0x8014a400 */
   /* cfgPrgClkSel_1 = 250MHz default */
   /* Program 31250 to cfgPrgClkDivide_1*/
   /* 250Mhz/31250 = 8KHz */
   writel(0x00007a12, res_gpon_vpb_reset+0x348);	/* 0x8014a748 */
   /* cfgPrgClkDenom_1=1: This value serves as the denominator of the factional divide.*/
   writel(0x00000001, res_gpon_vpb_reset+0x34c);	/* 0x8014a74c */

   /* Select the interface to be GPON. Enable the output for laser*/
   writel(0x000000c0, res_wan_top_base + 0x404c);/* 0x8010404c */ 
   /* cfg_ntr_periph_pulse_bypass: 8KHz clock, selected by cfg_ntr_src, goes through pulse generator logic.*/
   /* cfg_ntr_gpio_pulse_bypass:   8KHz clock, selected by cfg_ntr_src, goes through pulse generator logic.*/
   writel(0x00000880, res_wan_top_base + 0x40e0);/* 0x801040e0 */ 
   
#if !defined(BRCM_NTR_REF_CLK_8KHZ)
   DHLOG_ERR("%s: Error:PCM DPLL reference clock has been set to 8K.\n",__func__);
#endif
   iounmap(res_wan_top_base);
   iounmap(res_gpon_vpb_reset);
#endif /* BRCM_NTR_SUPPORT */
}
