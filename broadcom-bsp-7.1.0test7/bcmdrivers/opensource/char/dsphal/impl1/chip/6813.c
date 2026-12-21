/****************************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:voice
 * 
 *    Copyright (c) 2015 Broadcom 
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
 *
 ***************************************************************************/
#include <linux/delay.h>
#include <dsphal_pcm.h>

#ifdef BRCM_NTR_SUPPORT
#include <apm_regs.h>
#endif

#define TOPCTRL_ADSLCLOCKSAMPLE		0xFF85A028


void pcm_cfg_dpll_div(void)
{
#ifdef BRCM_NTR_SUPPORT
	unsigned int __iomem *topctrl_adsl_clocksample = ioremap(TOPCTRL_ADSLCLOCKSAMPLE, 0x4);
   *topctrl_adsl_clocksample |= 0x40000000; 
   
   /* Local clk is generated via DPLL NCO @ 65.536Mhz
    * Ref clk @ 256KHz 
    * Phase comparator compares both clocks @ 8Khz
    * 8Khz = 65.536Mhz / (8191+1) = 8Khz / (31+1)
    * local_div = 8191, ref_div = 31 */
   DPLL->dpll_div = (31 << DPLL_REF_DIV_SHIFT) | 8191;
   DHLOG_INFO("%s: DPLL programmed for refclk @ 256KHz\n", __func__);
   iounmap(topctrl_adsl_clocksample);
#endif /* BRCM_NTR_SUPPORT */
}
