/****************************************************************************
 *
 * Copyright (c) 2020 Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2020:DUAL/GPL:standard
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

#include <dsphal_pcm.h>

#ifdef BRCM_NTR_SUPPORT
#include <apm_regs.h>
#endif

void pcm_cfg_dpll_div(void)
{
#ifdef BRCM_NTR_SUPPORT
   TOP->DslClockSample &= ~(0x6 << 28); // GPIO pin37 with pinmux-1 for NTR_IN
   /* Local clk is generated via DPLL NCO@131.072MHz
    * Ref clk from NTR_IN is @ 8Khz
    * Phase comparator compares both clocks @ 8Khz
    * 8Khz = 131.072MHz / (16383+1) = 8KHz / (0+1)
    * local_div = 16383, ref_div = 0 */
   DPLL->dpll_div = ( 0 << DPLL_REF_DIV_SHIFT) | 16383;
   DHLOG_INFO("%s: DPLL programmed for NCO refclk @ 8KHz\n", __func__);
#endif /* BRCM_NTR_SUPPORT */
}
