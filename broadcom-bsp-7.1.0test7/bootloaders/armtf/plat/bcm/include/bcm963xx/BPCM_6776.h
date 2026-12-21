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
#ifndef BPCM_6776_H
#define BPCM_6776_H

#define BPCM_ZONE_HAS_STATUS

// types of PMB devices
enum {
	kPMB_NODEV = 0,
	kPMB_BPCM = 1,
	kPMB_CLKGEN = 2,
	kPMB_PVTMON = 3,
	kPMB_TMON = 4,
	kPMB_ARS = 5,
	kPMB_BMC = 6,
	kPMB_SECCFG = 7,
	kPMB_REG = 0xf,
};

union BPCM_ID_REG_U {
	struct {
		uint32_t pmbAddr:12;            // [11:00]
		uint32_t map_rev:4;             // [15:12] always non-zero for AVS3 devices
		uint32_t island:4;              // [19:16]
		uint32_t devType:4;             // [23:20] see enum above
		uint32_t hw_rev:8;              // [31:24]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_ID_REG union BPCM_ID_REG_U

union CLKRST_MODULE_ID_REG_U {
	struct {
		uint32_t pmbAddr:8;             // [07:00]
		uint32_t hw_rev:8;              // [15:08]
		uint32_t strap:16;              // [31:16]
	} Bits;
	uint32_t Reg32;
};

#define CLKRST_MODULE_ID_REG union CLKRST_MODULE_ID_REG_U

union BPCM_CAPABILITES_REG_U {
	struct {
		uint32_t num_zones:7;            // [06:00]
		uint32_t reserved1:1;            // [07:07]
		uint32_t num_sr_bits:8;          // [15:08]
		uint32_t sw_strap:10;            // [25:16]
		uint32_t spare_bits:5;           // [30:26]
		uint32_t sync_pm_clks:1;         // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_CAPABILITES_REG union BPCM_CAPABILITES_REG_U

union CLKRST_CAPABILITES_REG_U {
	struct {
		uint32_t reserved:16;           // [15:00]
		uint32_t devType:4;             // [19:16]
		uint32_t reserved1:12;          // [31:20]
	} Bits;
	uint32_t Reg32;
};

#define CLKRST_CAPABILITES_REG union CLKRST_CAPABILITES_REG_U

union BPCM_LINK_ADDR_REG_U {
	struct {
		uint32_t link_addr:20;          // [19:00]
		uint32_t link_bus:3;            // [22:20]
		uint32_t link_valid:1;          // [23:23]
		uint32_t reserved1:8;           // [31:24]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_LINK_ADDR_REG union BPCM_LINK_ADDR_REG_U

union BPCM_CFGCTL_PARAMS_U {
	struct {
		uint32_t num_zones:6;             // [05:00]
		uint32_t reserved0:2;             // [07:06]
		uint32_t dpg_en:1;                // [08:08]
		uint32_t reserved1:7;             // [15:09]
		uint32_t num_soft_reset:6;        // [21:16]
		uint32_t mem_dly_depth:4;         // [25:22]
		uint32_t func_resync:1;           // [26:26]
		uint32_t reserved2:5;             // [31:27]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_CFGCTL_PARAMS union BPCM_CFGCTL_PARAMS_U

union BPCM_SR_CONTROL_U {
	struct {
		uint32_t sr:8;                  // [09:00]
		uint32_t gp:24;                 // [31:10]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_SR_CONTROL union BPCM_SR_CONTROL_U

union BPCM_ACC_CNTL_U {
	struct {
		uint32_t soft_reset_wr_disable:16; // [15:00]
		uint32_t zone_wr_disable:16;       // [31:16]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_ACC_CNTL union BPCM_ACC_CNTL_U

union CLKRST_OBSERVE_CNTL_U {
	struct {
		uint32_t egphy_xport:4;              // [03:00]
		uint32_t ubus:4;                     // [07:04]
		uint32_t orion:4;                    // [11:08]
		uint32_t usb:4;                      // [15:12]
		uint32_t memc:4;                     // [19:16]
		uint32_t pcie:4;                     // [23:20]
		uint32_t periph:4;                   // [27:24]
		uint32_t crypto:4;                   // [31:28]
	} Bits;
	uint32_t Reg32;
};

#define CLKRST_OBSERVE_CNTL union CLKRST_OBSERVE_CNTL_U

union CLKRST_OBSERVE_DIV_EN_U {
	struct {
		uint32_t egphy0:1;                    // [00:00]
		uint32_t egphy1:1;                    // [01:01]
		uint32_t egphy2:1;                    // [02:02]
		uint32_t egphy3:1;                    // [03:03]
		uint32_t xport0:1;                    // [04:04]
		uint32_t ubus:1;                      // [05:05]
		uint32_t orion:1;                     // [06:06]
		uint32_t usb:1;                       // [07:07]
		uint32_t memc:1;                      // [08:08]
		uint32_t pcie:1;                      // [09:09]
		uint32_t periph1:1;                   // [10:10]
		uint32_t periph2:1;                   // [11:11]
		uint32_t clkrst:1;                    // [12:12]
		uint32_t crypto:1;                    // [13:13]
		uint32_t reserved:18;                 // [31:14]
	} Bits;
	uint32_t Reg32;
};

#define CLKRST_OBSERVE_DIV_EN union CLKRST_OBSERVE_DIV_EN_U

union ARM_CONTROL_REG_U {
	struct {
		uint32_t cpu_reset_n:8;         // [07:00]
		uint32_t c0l2_reset:1;          // [08:08]
		uint32_t c1l2_reset:1;          // [09:09]
		uint32_t reserved0:6;           // [15:10]
		uint32_t cpu_bpcm_init_on:8;    // [23:16]
		uint32_t c0l2_bpcm_init_on:1;   // [24:24]
		uint32_t c1l2_bpcm_init_on:1;   // [25:25]
		uint32_t ubus_sr:1;             // [26:26]
		uint32_t cci_sr:1;              // [27:27]
		uint32_t webcores_sr:1;         // [28:28]
		uint32_t hw_done:1;             // [29:29]
		uint32_t sw_done:1;             // [30:30]
		uint32_t start:1;               // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define ARM_CONTROL_REG union ARM_CONTROL_REG_U

union BIU_CLK_CONTROL0_REG_U {
	struct {
		uint32_t trace_div_ratio:4;     // [03:00]
		uint32_t reserved1:3;           // [06:04]
		uint32_t trace_enclk:1;         // [07:07]
		uint32_t atb_div_ratio:4;       // [11:08]
		uint32_t reserved2:3;           // [14:12]
		uint32_t atb_enclk:1;           // [15:15]
		uint32_t apb_div_ratio:4;       // [19:16]
		uint32_t reserved3:3;           // [22:20]
		uint32_t apb_enclk:1;           // [23:23]
		uint32_t axi_div_ratio:4;       // [27:24]
		uint32_t reserved4:3;           // [30:28]
		uint32_t axi_enclk:1;           // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define BIU_CLK_CONTROL0_REG union BIU_CLK_CONTROL0_REG_U

union BIU_EVENT_REG_U {
	struct {
		uint32_t evento:1;              // [00:00]
		uint32_t eventi:1;              // [01:01]
		uint32_t reserved:30;           // [31:02]
	} Bits;
	uint32_t Reg32;
};

#define BIU_EVENT_REG union BIU_EVENT_REG_U

union ARM_PWR_CTRL_REG_U {
	struct {
		uint32_t C0_iso_out:1;          // [00:00]
		uint32_t C1_iso_out:1;          // [01:01]
		uint32_t C0_iso_in:1;           // [02:02]
		uint32_t C1_iso_in:1;           // [03:03]
		uint32_t reserved:28;           // [31:04]
	} Bits;
	uint32_t Reg32;
};

#define ARM_PWR_CTRL_REG union ARM_PWR_CTRL_REG_U

union BIU_CX_CLK_CTRL_REG_U {
	struct {
		uint32_t ctrl:5;                // [04:00]
		uint32_t reserved:26;           // [30:05]
		uint32_t rstn:1;                // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define BIU_CX_CLK_CTRL_REG union BIU_CX_CLK_CTRL_REG_U

union PLL_CTRL_REG_U {
	struct {
		uint32_t reset:1;                // [00:00]
		uint32_t post_reset:1;           // [01:01]
		uint32_t pwron:1;                // [02:02]
		uint32_t master_reset:1;         // [03:03]
		uint32_t pwron_ldo:1;            // [04:04]
		uint32_t iso_in:1;               // [05:05]
		uint32_t iso_out:1;              // [06:06]
		uint32_t pwron_bg:1;             // [07:07]
		uint32_t ldo_ctrl:6;             // [13:08]
		uint32_t init_with_byp:1;        // [14:14]
		uint32_t hold_ch_all:1;          // [15:15]
		uint32_t reserved0:4;            // [19:16]
		uint32_t pll_byp_req:1;          // [20:20]
		uint32_t lock_bypass:1;          // [21:21]
		uint32_t reserved1:10;           // [31:22]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL_REG union PLL_CTRL_REG_U

union SYSPLL_CTRL_REG_U {
	struct {
		uint32_t reset:1;                // [00:00]
		uint32_t post_reset:1;           // [01:01]
		uint32_t pll_power_on:1;         // [02:02]
		uint32_t ldo_power_on:1;         // [03:03]
		uint32_t reserved0:3;            // [06:04]
		uint32_t master_reset:1;         // [07:07]
		uint32_t reserved1:24;           // [31:08]
	} Bits;
	uint32_t Reg32;
};

#define SYSPLL_CTRL_REG union SYSPLL_CTRL_REG_U

union PLL_NDIV_REG_U {
	struct {
		uint32_t ndiv_int:10;           // [09:00]
		uint32_t ndiv_frac:20;          // [29:10]
		uint32_t ndiv_frac_mod_sel:1;   // [30:30]
		uint32_t ndiv_override:1;       // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_NDIV_REG union PLL_NDIV_REG_U

union PLL_PDIV_REG_U {
	struct {
		uint32_t pdiv:4;                 // [03:00]
		uint32_t reserved0:4;            // [07:04]
		uint32_t ref_frequency:10;       // [17:08]
		uint32_t ref_freq_override:1;    // [18:18]
		uint32_t pdiv_nudge:12;          // [30:19]
		uint32_t ndiv_pdiv_override:1;   // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_PDIV_REG union PLL_PDIV_REG_U

union PLL_CHCFG_REG_U {
	struct {
		uint32_t mdiv0:10;              // [09:00]
		uint32_t enable_ch0:1;          // [10:10]
		uint32_t hold_ch0:1;            // [11:11]
		uint32_t mdel0:1;               // [12:12]
		uint32_t reserved0:2;           // [14:13]
		uint32_t mdiv_override0:1;      // [15:15]
		uint32_t mdiv1:10;              // [25:16]
		uint32_t enable_ch1:1;          // [26:26]
		uint32_t hold_ch1:1;            // [27:27]
		uint32_t mdel1:1;               // [28:28]
		uint32_t reserved1:2;           // [30:29]
		uint32_t mdiv_override1:1;      // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CHCFG_REG union PLL_CHCFG_REG_U

union PLL_LOOP0_REG_U {
	struct {
		uint32_t ka:3;                   // [02:00]
		uint32_t reserved0:1;            // [03:03]
		uint32_t ki:4;                   // [07:04]
		uint32_t kp:5;                   // [12:08]
		uint32_t reserved1:3;            // [15:13]
		uint32_t ssc_step:16;            // [31:16]
	} Bits;
	uint32_t Reg32;
};

#define PLL_LOOP0_REG union PLL_LOOP0_REG_U

union PLL_LOOP1_REG_U {
	struct {
		uint32_t ssc_limit:22;          // [21:00]
		uint32_t reserved0:8;           // [29:22]
		uint32_t ssc_downspread:1;      // [30:30]
		uint32_t ssc_mode:1;            // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_LOOP1_REG union PLL_LOOP1_REG_U

union PLL_STAT_REG_U {
	struct {
		uint32_t out:12;                // [11:00]
		uint32_t reserved0:4;           // [15:12]
		uint32_t channel_held:8;        // [23:16]
		uint32_t reserved1:4;           // [27:24]
		uint32_t wdog:1;                // [28:28]
		uint32_t post_held:1;           // [29:29]
		uint32_t lock_lost:1;           // [30:30]
		uint32_t lock_sync:1;           // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_STAT_REG union PLL_STAT_REG_U

union SYSPLL_STAT_REG_U {
	struct {
		uint32_t out:12;                // [11:00]
		uint32_t wdog:1;                // [12:12]
		uint32_t clkout_held_all:1;     // [13:13]
		uint32_t channel_held:8;        // [21:14]
		uint32_t reserved:8;            // [29:22]
		uint32_t lock_lost:1;           // [30:30]
		uint32_t lock_sync:1;           // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define SYSPLL_STAT_REG union SYSPLL_STAT_REG_U

union PLL_STAT2_REG_U {
	struct {
		uint32_t post_meas_count:20;    // [19:00]
		uint32_t post_meas_ovfl:1;       // [20:20]
		uint32_t post_meas_done:1;       // [21:21]
		uint32_t configerr:1;           // [22:22]
		uint32_t reserved:9;            // [31:23]
	} Bits;
	uint32_t Reg32;
};

#define PLL_STAT2_REG union PLL_STAT2_REG_U

union PLL_NDIV_NUDGE_REG_U {
	struct {
		uint32_t ndiv_nudge:12;         // [11:00]
		uint32_t reserved:20;           // [31:12]
	} Bits;
	uint32_t Reg32;
};

#define PLL_NDIV_NUDGE_REG union PLL_NDIV_NUDGE_REG_U

union PLL_DECNDIV_NUDGE_REG_U {
	struct {
		uint32_t dec_ndiv_nudge:12;     // [11:00]
		uint32_t reserved:20;           // [31:12]
	} Bits;
	uint32_t Reg32;
};

#define PLL_DECNDIV_NUDGE_REG union PLL_DECNDIV_NUDGE_REG_U

// ORION_PLL specific decoder register structure
union PLL_DECNDIV_REG_U {
	struct {
		uint32_t ndiv_int:10;           // [09:00]
		uint32_t reserved:2;            // [11:10]
		uint32_t ndiv_frac:20;          // [31:12]
	} Bits;
	uint32_t Reg32;
};

#define PLL_DECNDIV_REG union PLL_DECNDIV_REG_U

#define PLL_DECPDIV_MDIV_UPPER_MASK		0x00000003
#define PLL_DECPDIV_MDIV_UPPER_BITS		2
#define PLL_DECPDIV_MDIV_UPPER_SHIFT	16
union PLL_DECPDIV_REG_U {
	struct {
		uint32_t pdiv:4;                // [03:00]
		uint32_t reserved:12;           // [15:04]
		uint32_t mdiv0_upper:2;         // [17:16]
		uint32_t mdiv1_upper:2;         // [19:18]
		uint32_t mdiv2_upper:2;         // [21:20]
		uint32_t mdiv3_upper:2;         // [23:22]
		uint32_t mdiv4_upper:2;         // [25:24]
		uint32_t mdiv5_upper:2;         // [27:26]
		uint32_t mdiv6_upper:2;         // [29:28]
		uint32_t mdiv7_upper:2;         // [31:30]
	} Bits;
	uint32_t Reg32;
};

#define PLL_DECPDIV_REG union PLL_DECPDIV_REG_U

#define PLL_DECCH_MDIV_MASK		0x000000ff
#define PLL_DECCH_MDIV_BITS		8
#define PLL_DECCH_MDIV_SHIFT	0
union PLL_DECCH_REG_U {
	struct {
		uint32_t mdiv0:8;               // [07:00]
		uint32_t mdiv1:8;               // [15:08]
		uint32_t mdiv2:8;               // [23:16]
		uint32_t mdiv3:8;               // [31:24]
	} Bits;
	uint32_t Reg32;
};

#define PLL_DECCH_REG union PLL_DECCH_REG_U

#define SYSPLL_DECPDIV_MDIV_MASK		0x000003ff
#define SYSPLL_DECPDIV_MDIV_BITS		10
#define SYSPLL_DECPDIV_MDIV_SHIFT		4
union SYSPLL_DECPDIV_REG_U {
	struct {
		uint32_t pdiv:4;                // [03:00]
		uint32_t mdiv0:10;              // [13:04]
		uint32_t mdiv1:10;              // [23:14]
		uint32_t reserved:8;            // [31:24]
	} Bits;
	uint32_t Reg32;
};

#define SYSPLL_DECPDIV_REG union SYSPLL_DECPDIV_REG_U

#define SYSPLL_DECCH_MDIV_MASK		0x000003ff
#define SYSPLL_DECCH_MDIV_BITS		10
#define SYSPLL_DECCH_MDIV_SHIFT		0
union SYSPLL_DECCH_REG_U {
	struct {
		uint32_t mdiv0:10;              // [09:00]
		uint32_t mdiv1:10;              // [19:10]
		uint32_t reserved:12;           // [31:20]
	} Bits;
	uint32_t Reg32;
};

#define SYSPLL_DECCH_REG union SYSPLL_DECCH_REG_U

union PLL_CTRL0_REG_U {
	struct {
		uint32_t pwrup_pll:1;            // [00:00]
		uint32_t pwrup_ldo:1;            // [01:01]
		uint32_t por_disable:1;          // [02:02]
		uint32_t ldo_ref_ana:2;          // [04:03]
		uint32_t ldo_ref_postdiv:2;      // [06:05]
		uint32_t ldo_ref_dig:2;          // [08:07]
		uint32_t bleed_cur:3;            // [11:09]
		uint32_t clkout_ana_en:1;        // [12:12]
		uint32_t refclk_sel_dig:1;       // [13:13]
		uint32_t filt_off:1;             // [14:14]
		uint32_t kp:5;                   // [19:15]
		uint32_t ki:4;                   // [23:20]
		uint32_t ka:3;                   // [26:24]
		uint32_t post_rst_sel:2;         // [28:27]
		uint32_t config_override:1;      // [29:29]
		uint32_t config_mode:2;          // [31:30]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL0_REG union PLL_CTRL0_REG_U

union PLL_CTRL1_REG_U {
	struct {
		uint32_t ref_freq:10;           // [09:00]
		uint32_t pwm_rate:3;            // [12:10]
		uint32_t freq_low:1;            // [13:13]
		uint32_t init_with_bypass:1;    // [14:14]
		uint32_t ssc_down_spread:1;     // [15:15]
		uint32_t spare:16;              // [31:16]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL1_REG union PLL_CTRL1_REG_U

union PLL_CTRL2_REG_U {
	struct {
		uint32_t hold_clkout_all:1;     // [00:00]
		uint32_t tdc_delay_rate:3;      // [03:01]
		uint32_t tdc_period_sel:2;      // [05:04]
		uint32_t ndiv_relock:1;         // [06:06]
		uint32_t post_meas_go:1;        // [07:07]
		uint32_t post_meas_len:3;       // [10:08]
		uint32_t stat_mode:2;           // [12:11]
		uint32_t stat_select:3;         // [15:13]
		uint32_t stat_update:1;         // [16:16]
		uint32_t stat_resetb:1;         // [17:17]
		uint32_t dco_bypass_en:1;       // [18:18]
		uint32_t dco_bypass:12;         // [30:19]
		uint32_t wdog_disable:1;        // [31:31]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL2_REG union PLL_CTRL2_REG_U

union PLL_CTRL3_REG_U {
	struct {
		uint32_t ssc_step:16;           // [15:00]
		uint32_t ssc_mode:1;            // [16:16]
		uint32_t ssc_limit_14_0:15;     // [31:17]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL3_REG union PLL_CTRL3_REG_U

union PLL_CTRL4_REG_U {
	struct {
		uint32_t ssc_limit_21_15:7;     // [06:00]
		uint32_t post_mux_en:1;         // [07:07]
		uint32_t post_mux_sel:3;        // [10:08]
		uint32_t filt_dcobias_on:1;     // [11:11]
		uint32_t dco_offset_dis:1;      // [12:12]
		uint32_t reserved:19;           // [31:13]
	} Bits;
	uint32_t Reg32;
};

#define PLL_CTRL4_REG union PLL_CTRL4_REG_U

union BPCM_CLKRST_VREG_CONTROL_U {
	struct {
		uint32_t ubus_soft_rst:1;        // [00:00]
		uint32_t alt_ubus_pb_clk_sel:1;  // [01:01]
		uint32_t observe_clk_sw_init:1;  // [02:02]
		uint32_t reserved0:6;            // [08:03]
		uint32_t enable:1;               // [09:09]
		uint32_t counter:8;              // [17:10]
		uint32_t wol_rst_scheme_sel:1;   // [18:18]
		uint32_t reserved1:1;            // [19:19]
		uint32_t alt_aux_clk_sel:1;      // [20:20]
		uint32_t wlan0_rf_dis:1;         // [21:21]
		uint32_t wlan1_rf_dis:1;         // [22:22]
		uint32_t reserved2:9;            // [31:23]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_CLKRST_VREG_CONTROL union BPCM_CLKRST_VREG_CONTROL_U

union BPCM_PWR_ZONE_N_CONTROL_U {
	struct {
		uint32_t manual_clk_en:1;       // [00:00]
		uint32_t manual_reset_ctl:1;    // [01:01]
		uint32_t clk_en_phase:1;        // [02:02]
		uint32_t reserved0:1;           // [03:03]
		uint32_t manual_mem_pwr:1;      // [04:04]
		uint32_t manual_amem_pwr:1;     // [05:05]
		uint32_t manual_iso_ctl:1;      // [06:06]
		uint32_t manual_ctl:1;          // [07:07]
		uint32_t dpg_ctl_en:1;          // [08:08]
		uint32_t pwr_dn_req:1;          // [09:09]
		uint32_t pwr_up_req:1;          // [10:10]
		uint32_t mem_pwr_ctl_en:1;      // [11:11]
		uint32_t blk_reset_assert:1;    // [12:12]
		uint32_t mem_stby:1;            // [13:13]
		uint32_t reserved1:3;           // [16:14]
		uint32_t mem_pda:1;             // [17:17]
		uint32_t reserved2:14;          // [31:18]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_PWR_ZONE_N_CONTROL union BPCM_PWR_ZONE_N_CONTROL_U

union BPCM_PWR_ZONE_N_CONFIG1_U {
	struct {
		uint32_t reserved0:8;           // [07:00]
		uint32_t iso_on_delay:4;        // [11:08]
		uint32_t iso_off_delay:4;       // [15:12]
		uint32_t clock_on_delay:4;      // [19:16]
		uint32_t clock_off_delay:4;     // [23:20]
		uint32_t reset_on_delay:4;      // [27:24]
		uint32_t reset_off_delay:4;     // [31:28]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_PWR_ZONE_N_CONFIG1 union BPCM_PWR_ZONE_N_CONFIG1_U

union BPCM_PWR_ZONE_N_CONFIG2_U {
	struct {
		uint32_t delay_prescale_sel:3;  // [02:00]
		uint32_t slew_prescale_sel:3;   // [05:03]
		uint32_t reserved:18;           // [23:06]
		uint32_t mem_on_delay:4;        // [27:24]
		uint32_t mem_off_delay:4;       // [31:28]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_PWR_ZONE_N_CONFIG2 union BPCM_PWR_ZONE_N_CONFIG2_U

union BPCM_PWR_ZONE_N_STATUS_U {
	struct {
		uint32_t pwr_cntl_state:5;      // [04:00]
		uint32_t reserved0:6;           // [10:05]
		uint32_t mem_apon_state:1;      // [11:11]
		uint32_t mem_apok_state:1;      // [12:12]
		uint32_t mem_pon_state:1;       // [13:13]
		uint32_t pwr_off_state:1;       // [14:14]
		uint32_t pwr_on_state:1;        // [15:15]
		uint32_t reserved1:2;           // [17:16]
		uint32_t mem_pwr_state:1;       // [18:18]
		uint32_t iso_state:1;           // [19:19]
		uint32_t reset_state:1;         // [20:20]
		uint32_t reserved2:11;          // [31:21]
	} Bits;
	uint32_t Reg32;
};

#define BPCM_PWR_ZONE_N_STATUS union BPCM_PWR_ZONE_N_STATUS_U

struct BPCM_ZONE_S {
	BPCM_PWR_ZONE_N_CONTROL control;    // offset = 0x00, actual offset 0
	BPCM_PWR_ZONE_N_CONFIG1 config1;    // offset = 0x04, actual offset 1
	BPCM_PWR_ZONE_N_CONFIG2 config2;    // offset = 0x08, actual offset 2
	BPCM_PWR_ZONE_N_STATUS status;      // offset = 0x0c, actual offset 3
};

#define BPCM_ZONE struct BPCM_ZONE_S

#define BPCMZoneOffset(reg)	            offsetof(BPCM_ZONE, reg)
#define BPCMZoneRegOffset(reg)          (BPCMZoneOffset(reg) >> 2)

#define BPCMZoneCtrlOffset(zone)        BPCMOffset(zones[zone].control)
#define BPCMZoneCtrlRegOffset(zone)     (BPCMZoneCtrlOffset(zone) >> 2)

#define BPCMZoneStsOffset(zone)	        BPCMOffset(zones[zone].status)
#define BPCMZoneStsRegOffset(zone)	    (BPCMZoneStsOffset(zone) >> 2)

// There is a 20-bit address used to access any given BPCM register.  The upper 8-bits
// is the device address and the lower 12-bits is used to represent the BPCM register
// set for that device.  32-bit registers are allocated on 4-byte boundaries
// (i.e. 0, 1, 2, 3...) rather than on byte boundaries (0x00, 0x04, 0x08, 0x0c...)
// Thus, to get the actual address of any given register within the device's address
// space, I'll use the "C" offsetof macro and divide the result by 4
// e.g.:
// int regOffset = offsetof(BPCM_REGS,BPCM_AVS_PWD_CONTROL);    // yields the byte offset of the target register
// int regAddress = regOffset/4;                                // yields the 32-bit word offset of the target register
// The ReadBPCMReg and WriteBPCMReg functions will always take a device address
// (address of the BPCM device) and register offset (like regOffset above).  The offset
// will be divided by 4 and used as the lower 12-bits of the actual target address, while the
// device address will serve as the upper 8-bits of the actual address.
struct BPCM_REGS_S {
	// PMB-slave:
	BPCM_ID_REG id_reg;                     // offset = 0x00
	BPCM_CAPABILITES_REG capabilities;      // offset = 0x04
	BPCM_LINK_ADDR_REG link_address;        // offset = 0x08
	uint32_t reserved0;                     // offset = 0x0c
	BPCM_CFGCTL_PARAMS cfgctl_params;       // offset = 0x10
	BPCM_SR_CONTROL sr_control;             // offset = 0x14
	BPCM_ACC_CNTL acc_cntl;                 // offset = 0x18
	uint32_t reserved1[29];                 // offset = 0x1c
	BPCM_ZONE zones[];                      // offset = 0x90
};

#define BPCM_REGS struct BPCM_REGS_S
#define BPCMOffset(reg)		offsetof(BPCM_REGS,reg)
#define BPCMRegOffset(reg)	(BPCMOffset(reg) >> 2)

struct ARM_BPCM_REGS_S {
	BPCM_ID_REG id_reg;                     // offset = 0x00
	BPCM_CAPABILITES_REG capabilities;      // offset = 0x04
	BPCM_LINK_ADDR_REG link_address;        // offset = 0x08
	uint32_t reserved0;                     // offset = 0x0c
	BPCM_CFGCTL_PARAMS cfgctl_params;       // offset = 0x10
	BPCM_SR_CONTROL sr_control;             // offset = 0x14
	BPCM_ACC_CNTL acc_cntl;                 // offset = 0x18
	uint32_t reserved1;                     // offset = 0x1c
	ARM_CONTROL_REG arm_control;            // offset = 0x20
	BIU_CLK_CONTROL0_REG biu_clk_control;   // offset = 0x24
	uint32_t reserved2;                     // offset = 0x28
	BIU_EVENT_REG biu_event;                // offset = 0x2c
	ARM_PWR_CTRL_REG arm_pwr_ctrl;          // offset = 0x30
	uint32_t reserved4[3];                  // offset = 0x34
	BIU_CX_CLK_CTRL_REG c0_clk_control;     // offset = 0x40
	uint32_t c0_clk_ramp;                   // offset = 0x44
	uint32_t c0_clk_pattern;                // offset = 0x48
	uint32_t reserved5;                     // offset = 0x4c
	BIU_CX_CLK_CTRL_REG c1_clk_control;     // offset = 0x50
	uint32_t c1_clk_ramp;                   // offset = 0x54
	uint32_t c1_clk_pattern;                // offset = 0x58
	uint32_t reserved6[11];                 // offset = 0x5c
	BPCM_ZONE zones;                        // offset = 0x90
};

#define ARM_BPCM_REGS struct ARM_BPCM_REGS_S
#define ARMBPCMOffset(reg)  offsetof(ARM_BPCM_REGS,reg)
#define ARMBPCMRegOffset(reg)   (ARMBPCMOffset(reg) >> 2)

struct PLL_BPCM_REGS_S {
	/* BIU PLL BCPM definition */
	BPCM_ID_REG id_reg;                     // offset = 0x00
	BPCM_CAPABILITES_REG capabilities;      // offset = 0x04
	BPCM_LINK_ADDR_REG link_address;        // offset = 0x08
	uint32_t reserved0;                          // offset = 0x0c
	PLL_CTRL_REG resets;                    // offset = 0x10
	uint32_t reserved1[2];                       // offset = 0x14
	PLL_NDIV_REG ndiv;                      // offset = 0x1c
	PLL_PDIV_REG pdiv;                      // offset = 0x20
	PLL_LOOP0_REG loop0;                    // offset = 0x24
	PLL_LOOP1_REG loop1;                    // offset = 0x28
	PLL_CHCFG_REG ch01_cfg;                 // offset = 0x2c
	PLL_CHCFG_REG ch23_cfg;                 // offset = 0x30
	PLL_CHCFG_REG ch45_cfg;                 // offset = 0x34
	PLL_CHCFG_REG ch67_cfg;                 // offset = 0x38
	PLL_STAT_REG stat;                      // offset = 0x3c
	uint32_t strap;                              // offset = 0x40
	PLL_DECNDIV_REG decndiv;                // offset = 0x44 - PLL Decoder NDIV value
	PLL_DECPDIV_REG decpdiv;                // offset = 0x48 - PLL Decoder PDIV, MDIV0 to MDIV7 Upper 2 bits
	PLL_DECCH_REG decch47;                  // offset = 0x4c - PLL Decoder DIV4 to MDIV7 Lower 8 bits
	PLL_DECCH_REG decch03;                  // offset = 0x50 - PLL Decoder DIV0 to MDIV3 Lower 8 bits
};

#define PLL_BPCM_REGS struct PLL_BPCM_REGS_S
#define PLLBPCMOffset(reg)	offsetof(PLL_BPCM_REGS,reg)
#define PLLBPCMRegOffset(reg)	(PLLBPCMOffset(reg) >> 2)

// SYS_PLL and SYS_PLL2 share the same reg structure
struct SYSPLL_BPCM_REGS_S {
	/* SYS PLL BCPM definition */
	BPCM_ID_REG id_reg;                     // offset = 0x00
	BPCM_CAPABILITES_REG capabilities;      // offset = 0x04
	BPCM_LINK_ADDR_REG link_address;        // offset = 0x08
	uint32_t reserved0;                     // offset = 0x0c
	SYSPLL_CTRL_REG resets;                 // offset = 0x10
	PLL_CTRL0_REG ctrl0;                    // offset = 0x14
	PLL_CTRL1_REG ctrl1;                    // offset = 0x18
	PLL_CTRL2_REG ctrl2;                    // offset = 0x1c
	PLL_CTRL3_REG ctrl3;                    // offset = 0x20
	PLL_CTRL4_REG ctrl4;                    // offset = 0x24
	PLL_NDIV_REG ndiv;                      // offset = 0x28
	PLL_PDIV_REG pdiv;                      // offset = 0x2c
	PLL_NDIV_NUDGE_REG ndiv_nudge;          // offset = 0x30
	PLL_CHCFG_REG ch01_cfg;                 // offset = 0x34
	PLL_CHCFG_REG ch23_cfg;                 // offset = 0x38
	PLL_CHCFG_REG ch45_cfg;                 // offset = 0x3c
	PLL_CHCFG_REG ch67_cfg;                 // offset = 0x40
	SYSPLL_STAT_REG stat;                   // offset = 0x44
	PLL_STAT2_REG stat_2;                   // offset = 0x48
	uint32_t strap;                         // offset = 0x4c
	PLL_DECNDIV_REG decndiv;                // offset = 0x50 - PLL Decoder NDIV value
	PLL_DECNDIV_NUDGE_REG decndiv_nudge;    // offset = 0x54
	SYSPLL_DECPDIV_REG decpdiv;             // offset = 0x58 - PLL Decoder PDIV, MDIV1, MDIV0 values
	SYSPLL_DECCH_REG decch23;               // offset = 0x5c - PLL Decoder MDIV3, MDIV2 values
	SYSPLL_DECCH_REG decch45;               // offset = 0x60 - PLL Decoder MDIV5, MDIV4 values
	SYSPLL_DECCH_REG decch67;               // offset = 0x64 - PLL Decoder MDIV7, MDIV6 values
};

#define SYSPLL_BPCM_REGS struct SYSPLL_BPCM_REGS_S
#define SYSPLLBPCMOffset(reg)	offsetof(SYSPLL_BPCM_REGS,reg)
#define SYSPLLBPCMRegOffset(reg)  (SYSPLLBPCMOffset(reg) >> 2)

struct BPCM_CLKRST_REGS_S {
	CLKRST_MODULE_ID_REG id_reg;            // offset = 0x00
	CLKRST_CAPABILITES_REG capabilities;    // offset = 0x04
	uint32_t reserved0[7];                  // offset = 0x08
	uint32_t control;                       // offset = 0x24
	CLKRST_OBSERVE_CNTL observe_cntrol;     // offset = 0x28
	CLKRST_OBSERVE_DIV_EN observe_div_en;   // offset = 0x2c
	CLKRST_OBSERVE_DIV_EN observe_en;       // offset = 0x30
	BPCM_CLKRST_VREG_CONTROL vreg_control;  // offset = 0x34
	uint32_t xtal_control0;                 // offset = 0x38
	uint32_t xtal_control1;                 // offset = 0x3c
	uint32_t reserved1[17];                 // offset = 0x40
	uint32_t clkrst_stat;                   // offset = 0x84
};

#define BPCM_CLKRST_REGS struct BPCM_CLKRST_REGS_S
#define CLKRSTBPCMOffset(reg)  offsetof(BPCM_CLKRST_REGS, reg)
#define CLKRSTBPCMRegOffset(reg)   (CLKRSTBPCMOffset(reg) >> 2)

struct BPCM_SPARE_REG_S {
	uint32_t Reg32;
};

#define BPCM_SPARE_REG struct BPCM_SPARE_REG_S

union TMON_CTL_CFG_REG_U {
	struct {
		uint32_t temp_threshold_hi:10;  // [09:00]
		uint32_t temp_threshold_lo:10;  // [19:10]
		uint32_t irq_enable_hi:1;       // [20]
		uint32_t irq_enable_lo:1;       // [21]
		uint32_t therm_ctl:6;           // [27:22]
		uint32_t reserved:4;            // [31:28]
	} Bits;
	uint32_t Reg32;
};

#define TMON_CTL_CFG_REG union TMON_CTL_CFG_REG_U

union TMON_THRESHOLD_CFG_REG_U {
	struct {
		uint32_t temp_threshold_hi:10;  // [09:00]
		uint32_t temp_threshold_lo:10;  // [19:10]
		uint32_t misc_irq_enable:1;     // [20]
		uint32_t reserved:11;           // [31:21]
	} Bits;
	uint32_t Reg32;
};

#define TMON_THRESHOLD_CFG_REG union TMON_THRESHOLD_CFG_REG_U

union TMON_STATUS_REG_U {
	struct {
		uint32_t temp:10;               // [09:00]
		uint32_t reserved:21;           // [30:10]
		uint32_t valid:1;               // [31]
	} Bits;
	uint32_t Reg32;
};

#define TMON_STATUS_REG union TMON_STATUS_REG_U

struct TMON_BPCM_REGS_S {
	BPCM_ID_REG id_reg;                     // offset = 0x00
	BPCM_CAPABILITES_REG capabilities;      // offset = 0x04
	BPCM_LINK_ADDR_REG link_address;        // offset = 0x08
	BPCM_SPARE_REG spare;                   // offset = 0x0c
	TMON_CTL_CFG_REG control;               // offset = 0x10
	TMON_THRESHOLD_CFG_REG threshold;       // offset = 0x14
	TMON_STATUS_REG status;                 // offset = 0x18
};

#define TMON_BPCM_REGS struct TMON_BPCM_REGS_S

#define TMONTEMP(status)         (45000000 - (54956 * status.Bits.temp))/100
#define TMONBPCMOffset(reg)      offsetof(TMON_BPCM_REGS, reg)
#define TMONBPCMRegOffset(reg)   (TMONBPCMOffset(reg) >> 2)

typedef struct  {
	// ETH_PMB (CNP_TOP)
	BPCM_ID_REG id_reg;     // offset 0x00, PMB reg index 0
	BPCM_CAPABILITES_REG capabilities;  // offset 0x04, PMB reg index 1
	BPCM_LINK_ADDR_REG link_address; // offset = 0x08
	uint32_t reserved0;      // offset 0x0c, PMB reg index 2/3
	// ETH_CFG
	BPCM_CFGCTL_PARAMS cfgctl_params;   // offset = 0x10
	BPCM_SR_CONTROL sr_control;         // offset = 0x14
	BPCM_ACC_CNTL acc_cntl;             // offset = 0x18
	uint32_t reserved1[2];   // offset = 0x1c	// ETH_CORE
	uint32_t eth_soft_otp;       // offset 0x24
	uint32_t reserved2[2];   // offset 0x28
	uint32_t serdes0_cntrl;      // offset 0x30
	uint32_t serdes0_status;     // offset 0x34
	uint32_t serdes_apd_st;      // offset 0x38
	uint32_t serdes1_cntrl;      // offset 0x3c
	uint32_t serdes1_status;     // offset 0x40
	uint32_t xphy0_status;       // offset 0x44
	uint32_t reserved3[3];   // offset 0x48
	uint32_t xport0_cntrl;       // offset 0x54
	uint32_t reserved4[3];   // offset 0x58
	uint32_t xphy0_cntrl;        // offset 0x64
	uint32_t reserved5;      // offset 0x68
	uint32_t serdes0_pwr_cntrl;  // offset 0x6c
	uint32_t serdes1_pwr_cntrl;  // offset 0x70
	uint32_t reserved6;      // offset 0x74
	uint32_t xphy0_soft_otp_pkg_id;// offset 0x78
	uint32_t xphy0_soft_opt_dev_id;// offset 0x7c
} BPCM_ETH_REGS;

#define BPCMETHOffset(reg)	offsetof(BPCM_ETH_REGS, reg)
#define BPCMETHRegOffset(reg)	(BPCMETHOffset(reg) >> 2)

// *************************** macros ******************************
#ifndef offsetof
#define offsetof(TYPE, MEMBER) ((unsigned long) &((TYPE *)0)->MEMBER)
#endif

#endif
