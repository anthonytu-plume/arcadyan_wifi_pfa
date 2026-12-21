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
#include <dsphal_pcm.h>

/****************************************************************************
* Function implementation
****************************************************************************/
void pcm_cfg_dpll_div(void)
{
#ifdef BRCM_NTR_SUPPORT
    *(unsigned int*)(WAN_BASE + 0x34) |= (3 << 10);
    *(unsigned int*)(WAN_BASE + 0x34) &= ~0x00000300;
    *(unsigned int*)(NTR_BASE) |= 0x03;
#if 0 
/* This is to test and measure the NTR output clk via GPIO14. */
    bcm_set_pinmux( 14, PINMUX_1 ); /* GPIO14- A_NTR_OUT */
    *(unsigned int*)(NTR_BASE + 0x340) =   0xF4240 ;
    *(unsigned int*)(NTR_BASE + 0x344) = 0xa0;
#endif

    *(unsigned int*)(NTR_BASE + 0x348) = 0xF4240;
    *(unsigned int*)(NTR_BASE + 0x34c) = 0xa0;

   /* Local clk is generated via DPLL NCO @ 65.536Mhz
    * Ref clk from EPON Serdes is @ 40kHz
    * Phase comparator compares both clocks @ 8Khz
    * 8Khz = 65.536Mhz / (8191+1) = 40khz / (4+1)
    * local_div = 8191, ref_div = 0 */
    DPLL->dpll_div = (4 << DPLL_REF_DIV_SHIFT) | 8191;

    DHLOG_INFO("%s: DPLL programmed for NCO refclk @ 40khz\n",
            __func__);

#endif /* BRCM_NTR_SUPPORT */
}

