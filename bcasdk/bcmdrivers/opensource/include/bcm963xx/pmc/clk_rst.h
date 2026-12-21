/*
<:copyright-BRCM:2013:DUAL/GPL:standard 

   Copyright (c) 2013 Broadcom 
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

#ifndef CLK_RST_H
#define CLK_RST_H

/* pll dividers */
struct PLL_DIVIDERS {
	unsigned int pdiv;
	unsigned int ndiv_int;
	unsigned int ndiv_frac;
	unsigned int ka;
	unsigned int ki;
	unsigned int kp;
};

#if defined(CONFIG_BRCM_SMC_BOOT)
typedef enum
{
    BLOCK_XRDP,
    /* TBD 
    BLOCK_UBUS,
    BLOCK_PCIE 
    */
    BLOCK_MAX
}sys_block_e;

typedef enum 
{
    CLK_DEAFULT_MODE,
    CLK_PWR_SAVE_MODE
}clk_mode_e;
#endif

#ifdef __KERNEL__
#include <linux/types.h>
/*
 * Table-driven reduced/full performance mode: one row per (PLL, channel).
 * vco_freq: 0 = use this row regardless of VCO; non-zero = use only when
 * PLL VCO equals vco_freq (for VCO-dependent PLLs e.g. ARM/ORION).
 */
struct reduced_perf_pll_entry {
	u32 pll_addr;
	u32 ch;
	u32 mdiv_reduced;
	u32 mdiv_full;
	u32 vco_freq; /* 0 = fixed; else match this VCO (MHz) */
	u32 enable_mask;
};
#include <linux/notifier.h>
int xrdp_div_change_notifier_register(struct notifier_block *nb);
int xrdp_div_change_notifier_unregister(struct notifier_block *nb);
#endif //#ifdef __KERNEL__

int xrdp_div_get(int *enable);
int xrdp_div_set(int enable);
int pll_vco_freq_set(unsigned int pll_addr, struct PLL_DIVIDERS *divs);
int pll_ch_freq_set(unsigned int pll_addr, unsigned int ch, unsigned int mdiv);
int pll_ch_freq_set_offs(unsigned int pll_addr, unsigned int ch, unsigned int mdiv, unsigned int offset);
int pll_ch_freq_get(unsigned int pll_addr, unsigned int ch, unsigned int *freq);
int ddr_freq_set(unsigned long freq);
int viper_freq_set(unsigned long freq);
int rdp_freq_set(unsigned long freq);
unsigned long get_rdp_freq(unsigned int *rdp_freq);
int biu_ch_freq_get(unsigned int ch, unsigned int *freq);
int pll_ch_enable_set(unsigned int pll_addr, unsigned int ch, unsigned int enable);
int pll_ch_bstorm_set(unsigned int enable);

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM94918) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
unsigned long get_ubus_freq(unsigned int *ubus_freq);
#endif

#if defined(CONFIG_BCM96837) || defined(CONFIG_BCM968880) || defined(CONFIG_BCM94918)
unsigned long get_xrdp_freq(unsigned int *xrdp_freq);
#endif

#if !defined(CONFIG_BRCM_IKOS) && (defined(CONFIG_BCM96858) || defined(CONFIG_BCM96846) || \
	defined(CONFIG_BCM96856) || defined(CONFIG_BCM963158) || \
	defined(CONFIG_BCM96813) || defined(CONFIG_BCM963146))
int bcm_enable_xtal_clk(void);
int bcm_disable_xtal_clk(void);
#else
static inline int bcm_enable_xtal_clk(void)
{
	return 0;
}
static inline int bcm_disable_xtal_clk(void)
{
	return 0;
}
#endif

int pll_vco_freq_get(unsigned int pll_addr, unsigned int *fvco);
int pll_ch_freq_vco_set(unsigned int pll_addr, unsigned int ch,
			unsigned int mdiv, unsigned int use_vco);


void bcm_set_vreg_sync(void);

#if defined(CONFIG_BCM96858)

typedef enum {
	BCM_CPU_CLK_HIGH,
	BCM_CPU_CLK_LOW
} BCM_CPU_CLK;

int bcm_change_cpu_clk(BCM_CPU_CLK clock);
unsigned int get_cluster_clk_pattern(void);
void set_cluster_clk_pattern(unsigned int pattern);
void reset_cluster_clock(void);
#endif

#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM96888)
#define XRDPPLL_RUNNER_CHANNEL   0
#endif
#if defined(CONFIG_BCM96856) || defined(CONFIG_BCM96846)
#define XRDPPLL_RUNNER_CHANNEL   1
#endif
#if defined(CONFIG_BCM963158)
/* TBD. Verify value. */
#define XRDPPLL_RUNNER_CHANNEL   1
#endif
#if defined(CONFIG_BCM963146) || defined(CONFIG_BCM96813)
#define XRDPPLL_RUNNER_CHANNEL   0
#endif

#endif /* #ifndef CLK_RST_H */
