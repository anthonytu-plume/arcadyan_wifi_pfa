/*
    Copyright (c) 2019 Broadcom
    All Rights Reserved

    <:label-BRCM:2019:DUAL/GPL:standard
    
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
#ifndef __PCIE_HCD_H
#define __PCIE_HCD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <bcmtypes.h>
#include <pcie_phy.h>

/*
 * +-----------------------------------------------------
 *  Defines
 * +-----------------------------------------------------
 */
#define PCIE_HCD_ROOT_BUSNUM                0x00

#define HC_CFG_SKP_PWRUP                    (1 << 0)
#define HC_CFG_SKP_PWRDN                    (1 << 1)
#define HC_CFG_SKP_DT                       (1 << 2)

/* Maximum number of PCIe ports supported by HCD */
#define MAX_NUM_PHY_PCIE_CORES              4
#define MAX_NUM_VIRT_PCIE_CORES             3
#define MAX_NUM_PCIE_CORES                  \
	(MAX_NUM_PHY_PCIE_CORES + MAX_NUM_VIRT_PCIE_CORES)
#define MAX_NUM_CORE_DEVS                   2
#define MAX_MSI_MAP_SIZE                    32
#define MAX_NUM_OUTGOING_WINDOWS            4
#define OWIN0                               0
#define OWIN1                               1
#define OWIN2                               2
#define OWIN3                               3
#define OWIN_REMAP_NEEDED                   (1 << 0)
#define PHC                                 0
#define VHC                                 1
#define MAX_HC_TYPE                         2

/* PCIe PHY Rescal values */
#define RESCAL_VAL_MAX                      15
#define RESCAL_VAL_INV                      0xFF

/* PCIe Gen (speed) values */
#define PCIE_LINK_SPEED_GEN1                1
#define PCIE_LINK_SPEED_GEN2                2
#define PCIE_LINK_SPEED_GEN3                3

/* PCIe link width values */
#define PCIE_LINK_WIDTH_1LANE               1
#define PCIE_LINK_WIDTH_2LANE               2
#define PCIE_LINK_WIDTH_4LANE               4
#define PCIE_LINK_WIDTH_8LANE               8
#define PCIE_LINK_WIDTH_MAX                 2

#define PCIE_LINKUPRETREIES_MAX             15

/* PCIe HCD APON (always power on) values */
#define HCD_APON_DEFAULT                    0
#define HCD_APON_ON                         1
#define HCD_APON_OFF                        2
#define HCD_APON_OFF_WITH_DOMAIN            3
#define HCD_APON_LAST                       (HCD_APON_OFF_WITH_DOMAIN)
#define HCD_APON_MASK                       3
#define HCD_APON_SHIFT                      2 /* 2 bits */

/* PCIe HCD PHYLANE (Lane number) values */
#define HCD_PHYLANE_AUTO                    0x0
#define HCD_PHYLANE_0                       0x1
#define HCD_PHYLANE_1                       0x2
#define HCD_PHYLANE_BC                      0xF
#define HCD_PHYLANE_MAX                     2

/* PCIe HCD device type values */
#define HCD_DEV_NONE                        0x0
#define HCD_DEV_RC                         (1 << 0)
#define HCD_DEV_EP                         (1 << 1)
#define HCD_DEV_BOTH                       (HCD_DEV_RC | HCD_DEV_EP)
#define HCD_DEV_RC_PHY                     (1 << 2) /* Only internal */
#define HCD_DEV_ALL                        (HCD_DEV_RC_PHY | HCD_DEV_BOTH)

#define PCIE_HCD_DEV_NAME                   "bcm-pcie"
#define PCIE_HCD_DRV_NAME                   PCIE_HCD_DEV_NAME
#define VPCIE_HCD_DEV_NAME                  "bcm-vpcie"
#define VPCIE_HCD_DRV_NAME                  VPCIE_HCD_DEV_NAME

/* MSI message trap address */
#define MSI_MATCH_ADDR_MAGIC                0xFFFFFCFC
#define MSI_MATCH_DATA_MAGIC                0x0000BCA0

/*
 * Fast Path Configuration definitions
 */
/* Enable (first nibble of pcie_fastpath) */
#define FASTPATH_OFF                        (0 << 0)
#define FASTPATH_EN_IN                      (1 << 0)
#define FASTPATH_EN_OUT                     (1 << 1)
#define FASTPATH_EN_MASK                    0x3
#define FASTPATH_NONEXCLUSIVE               (1 << 2)
#define FASTPATH_MASTER                     (1 << 3)
#define FASTPATH_NOSCAN_MASTER              (1 << 4)

/* Mutex master (third nibble of pcie_fastpath) */

/* Mutex core selection (upper word of pcie_fastpath) */
#define FASTPATH_CORE_SEL_MASK              0xFFFF0000
#define FASTPATH_CORE_SEL_SHIFT             (16)

/* Fast path incoming address map */
#define FASTPATH_PCIE_IN_BASE               0xFFFFFF00
#define FASTPATH_PCIE_IN_SIZE               0x00000100
#define FASTPATH_PCIE_IN_BCAST              0x0000
#define FASTPATH_PCIE_IN_MUTEX              0x0004
#define FASTPATH_PCIE_OUT_BCAST             0x00FC
/* End-Point BAR used for Incoming Broadcast messages */
#define FASTPATH_EP_IN_BCAST_BAR            2

/*
 * Fastpath: Mutex Request identifiers used (maximum 4) for UBUS
 */
#define FASTPATH_ID0                        0
#define FASTPATH_ID1                        1
#define FASTPATH_ID2                        2
#define FASTPATH_ID3                        3
#define FASTPATH_ID_MAX                     4

#define FASTPATH_ID(core)                   pcie_hcd_get_fastpath_id((core))
#define FASTPATH_CORE(core)                 \
	(FASTPATH_ID((core)) < FASTPATH_ID_MAX)

/* Completion Timeout config setting bit positions */
#define PCIE_DEVCTL2_COMP_TMOUT_MASK     \
	(PCI_EXP_DEVCTL2_COMP_TIMEOUT | PCI_EXP_DEVCTL2_COMP_TMOUT_DIS)
#define CMPL_TMOUT_DISABLE                  0xF
#define CMPL_TO_RC_VAL_SHIFT                0
#define CMPL_TO_EP_VAL_SHIFT                4

/* ASPM Support Override Bitmap Bits */
#define ASPM_SUPPORT_OVERRIDE_ASPM_BIT      (1 << 0)
#define ASPM_SUPPORT_OVERRIDE_CLK_PM_BIT    (1 << 1)
#define ASPM_SUPPORT_OVERRIDE_LTR_BIT       (1 << 2)
#define ASPM_SUPPORT_OVERRIDE_SCC_BIT       (1 << 3)

/* G3PLL Configuration */
#define G3PLL_CFG_OFF                       0
#define G3PLL_CFG_ON                        1
#define G3PLL_CFG_AUTO                      2

/* ID for external (PCIE) and internal (WIFI) cores */
#define PCIE0                               0
#define PCIE1                               1
#define PCIE2                               2
#define PCIE3                               3
#define WIFI0                               4
#define WIFI1                               5
#define WIFI2                               6
#define WIFI3                               7
#define CORE_MAX                            8

/*
 * +-----------------------------------------------------
 *  Macros
 * +-----------------------------------------------------
 */
/* resources */
#define OWIN_RES_CONFIGURED(phc, win)       ((phc)->res.owin[(win)].start != 0)

/* Nibble management */
#define HCD_GET_NIBBLE(data, n)             \
	(((0xFu << ((n) * 4)) & (data)) >> ((n) * 4))

#define HCD_SET_NIBBLE(data, n, val)        \
	do {                                    \
	    (data) &= (~(0xFu << ((n) * 4)));    \
	    (data) |= (((val) & 0xFu) <<  ((n) * 4));  \
	} while (false)

/* Core configure */
#define HCD_HC_CORE_CFG                     HCD_GET_NIBBLE
#define HCD_HC_SET_CORE_CFG                 HCD_SET_NIBBLE

#define HCD_HC_CORE_ARRAY_CFG(cfg, core, idx)       \
	cfg[((core)*nr_##cfg) + (idx)]

#define HCD_HC_SET_CORE_ARRAY_CFG(cfg, core, idx, val)   \
	cfg[((core)*nr_##cfg) + (idx)] = val

/* Enable HCD_DEBUG if debug logs are needed */
#define HCD_DEBUG

#ifdef HCD_DEBUG

#define HCD_LOG_LVL_ERROR                   0x0001
#define HCD_LOG_LVL_WARN                    0x0002
#define HCD_LOG_LVL_INFO                    0x0004
#define HCD_LOG_LVL_FN                      0x0008
#define HCD_LOG_LVL_REG                     0x0010
#define HCD_LOG_LVL_MDIO                    0x0020
#define HCD_LOG_LVL_ERRINT                  0x0040
#define HCD_LOG_LVL_ALERT                   0x0080
#define HCD_LOG_LVL_ALL                     \
	    (HCD_LOG_LVL_FN | HCD_LOG_LVL_ERROR | HCD_LOG_LVL_WARN | \
	     HCD_LOG_LVL_INFO | HCD_LOG_LVL_REG | HCD_LOG_LVL_MDIO | \
	     HCD_LOG_LVL_ERRINT | HCD_LOG_LVL_ALERT)

#define HCD_KERN_ERR
#define HCD_KERN_INFO
#define HCD_KERN_WARNING

#define HCD_FN_ENT()                        \
	if (pcie_log_level & HCD_LOG_LVL_FN) printk(">>%s\n", __FUNCTION__)

#define HCD_FN_EXT()                        \
	if (pcie_log_level & HCD_LOG_LVL_FN) printk("<<%s\n", __FUNCTION__)

#define HCD_FN_RET()                        \
	do { HCD_FN_EXT(); return;} while (0)

#define HCD_FN_RET_VAL(r)                   \
	do { HCD_FN_EXT(); return (r); } while (0)

#define HCD_LOG(fmt, args...)               \
	if (pcie_log_level & HCD_LOG_LVL_ALERT)  \
	    printk("  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_ERROR(fmt, args...)             \
	if (pcie_log_level & HCD_LOG_LVL_ERROR)  \
	    printk(HCD_KERN_ERR "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

/* Rate-limited variant for errors that can fire in tight loops (eg. MDIO/PMI
 * timeouts during a register dump) so they don't flood the console
 */
#define HCD_ERROR_RL(fmt, args...)          \
	if (pcie_log_level & HCD_LOG_LVL_ERROR)  \
	    printk_ratelimited(HCD_KERN_ERR "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_INFO(fmt, args...)              \
	if (pcie_log_level & HCD_LOG_LVL_INFO)   \
	    printk(HCD_KERN_INFO "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_WARN(fmt, args...)              \
	if (pcie_log_level & HCD_LOG_LVL_WARN)   \
	    printk(HCD_KERN_WARNING "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_LOG_MDIO(fmt, args...)          \
	if (pcie_log_level & HCD_LOG_LVL_MDIO)   \
	    printk(HCD_KERN_WARNING "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_LOG_REG(fmt, args...)          \
	if (pcie_log_level & HCD_LOG_LVL_REG)   \
	    printk(HCD_KERN_WARNING "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define HCD_LOG_ERRINT(fmt, args...)          \
	if (pcie_log_level & HCD_LOG_LVL_ERRINT)  \
	    printk_ratelimited(HCD_KERN_ERR "  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#else
#define HCD_KERN_ERR                        KERN_ERR
#define HCD_KERN_INFO                       KERN_INFO
#define HCD_KERN_WARNING                    KERN_WARNING

#define HCD_FN_ENT()                        do {} while (0)
#define HCD_FN_EXT()                        do {} while (0)
#define HCD_FN_RET()                        return
#define HCD_FN_RET_VAL(r)                   return (r)
#define HCD_ERROR(fmt, args...)             do {} while (0)
#define HCD_ERROR_RL(fmt, args...)          do {} while (0)
#define HCD_INFO(fmt, args...)              do {} while (0)
#define HCD_WARN(fmt, args...)              do {} while (0)
#define HCD_LOG_MDIO(fmt, args...)          do {} while (0)
#define HCD_LOG_REG(fmt, args...)           do {} while (0)
#define HCD_LOG_ERRINT(fmt, args...)        do {} while (0)
#define HCD_LOG(fmt, args...)               \
	printk("  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)
#endif /* HCD_DEBUG */
#define HCD_PRINT(fmt, args...)             \
	printk("  %s: " fmt, PCIE_HCD_DRV_NAME, ##args)

#define SEQ_PRINTF(m, fmt, args...)         \
	do { if (m) seq_printf(m, fmt, ##args); else HCD_LOG(fmt, ##args); } while (0)

#define HCD_ADDR_SIZE_LOG_FMT               "Addr: 0x%02x_%08x Size: %lld %s"
#define HCD_ADDR_SIZE_LOG(addr, sz)         \
	(u32)((addr) >> 32), (u32)(addr),       \
	((sz) < SZ_1K) ? (sz) :                 \
	((sz) < SZ_1M ? (sz)/SZ_1K : ((sz) < SZ_1G ? (sz)/SZ_1M : (sz)/SZ_1G)), \
	((sz) < SZ_1K) ? "B" : ((sz) < SZ_1M ? "KB" : ((sz) < SZ_1G ? "MB" : "GB"))

#define NUM_PCORES                          (hc_plt_cfg[PHC].num_cores)
#define NUM_VCORES                          (hc_plt_cfg[VHC].num_cores)
#define NUM_CORES                           (NUM_PCORES + NUM_VCORES)
#define PLTID2HC(id)                        (((id) < NUM_PCORES) ? PHC : VHC)
#define PLTID2CORE(id)                      \
	(((id) >= NUM_PCORES) ? ((id) - NUM_PCORES) : (id))
#define PHC_CORE(id)                        (PLTID2HC((id)) == PHC)
#define VHC_CORE(id)                        (PLTID2HC((id)) == VHC)
#define INV_CORE                            0xF

/*
 * +-----------------------------------------------------
 *  Structures
 * +-----------------------------------------------------
 */

/* Forward declarations */
struct pcie_hcd;
struct pcie_hc_core;
struct pcie_phy;

/* Function Pointers */
typedef int (*fp_set_power_t)(struct pcie_hc_core *, unsigned, bool, int);

/*
 * BCM PCIe Host Controller device resources
 * @base: PCIe core registers Physical address
 * @owin: PCIe core Outgoing Window physical address
 * @bus_range: PCIe core bus number range
 * @domain: PCI domain
 * @irq: interrupt ID
 * @link_width: number of lanes
 */
struct pcie_hc_core_res
{
	struct resource base;
	struct resource ecam;
	struct resource owin[MAX_NUM_OUTGOING_WINDOWS];
	struct resource bus_range;
	u32    domain;
	u32    irq;
	u32    link_width;
};

/**
 * BCM PCIe Host Controller configuration
 *
 * @NVRAM/MODULE PARAM/DT Section
 *
 * @ssc:               flag to specify PCIe SSC to be enabled or not
 * @speed:             flag to specify PCIe to force run at 2.5Gbps
 * @apon:              Keep the PCIe core powered on always
 * @phypwrmode:        power mode normal or low power mode
 * @errlog:            Bus Error logging
 * @msi:               MSI interrupts
 * @acc:               Ack and credit coalescing
 * @pllid:             core id of phy clock
 * @plladj:            Adjust PLL clock frequency by -4700ppm
 * @linkupretries:     Number of retries on link train failure
 * @phyrxfilter:       RX signal detection filter
 * @barmask:           BAR number usage mask
 * @epuperstb:         EP Power On (regulator) after PERSTB=1
 * @serdes:            PCIe serdes flags
 * @prioqueue:         PCIe Priority Queue
 * @fastpath:          Fast Path configuration
 * @phy_ucode_disable: Skip PHY mircocode download
 * @ecam_disable:      Flag to enable/disable ECAM
 * @ptm_disable:       Flag to enable/disable PTM
 * @g3_eq_presets:     GEN3 link equalization presets
 * @ubus_timeout:      UBUS Timeout value in terms of PCIe core clock
 * @phy_rescal:        PHY resistor calibration override
 *                     (0-RESCAL_VAL_MAX, RESCAL_VAL_INV=auto)
 * @cmpl_timeout:      Completion Timeout configuration for RC and EP
 * @aspm_support:      ASPM (Active State Power Management) support control
 *                     0=Disable ASPM (clear bits[11:10] in Link Capability),
 *                       Clock PM (clear bit[9] in Link Capability),
 *                       and LTR (clear bit[1] in Root Capability)
 *                     1=Enable ASPM, Clock PM, and LTR (keep default bits)
 * @aspm_support_override: Bitmap to independently control ASPM sub-settings
 *                     when aspm_support=1. bit#0=ASPM_SUPPORT,
 *                     bit#1=CLK_PWER_MGMT, bit#2=LTR_SUPPORT, bit#3=SCC.
 *                     0=disable capability, 1=enable capability
 * @g3pll_cfg:         Flag to indicate g3pll configuration by Linux
 *                     0=disable configuration, 1=enable configuration
 *
 * @CORE Section
 *
 * @core_rev_offset:   core revision register offset
 * @core_rev_mask:     core revision register mask
 *
 * @MSI Section (optional)
 *
 * @msi_map_size:      Number of MSI interrupts supported
 * @msi_intr_bitshift: Interrupt bit position start
 */
struct pcie_hc_core_cfg
{
	bool ssc;
	u8   speed;
	u8   apon;
	u8   phypwrmode;
	u8   errlog;
	u8   msi;
	u8   acc;
	u8   pllid;
	u8   plladj;
	u8   linkupretries;
	u8   phyrxfilter;
	u16  barmask;
	u8   epuperstb;
	u8   serdes;
	u8   prioqueue;
	u8   fastpath;
	u8   phy_ucode_disable;
	u8   ecam_disable;
	u8   ptm_disable;
	u32  g3_eq_presets[HCD_PHYLANE_MAX];
	u32  ubus_timeout;
	u8   phy_rescal;
	u32  cmpl_timeout;
	u8   aspm_support;
	u32  aspm_support_override;
	u8   g3pll_cfg;

	u32  core_rev_offset;
	u32  core_rev_mask;

	int  msi_map_size;
	u32  msi_intr_bitshift;
	u8   is_dual_lane;
};

/**
 * BCM PCIe Host Controller core information
 *
 * @id:    Core port number
 * @gen:   Core speed (gen)
 * @lanes: Core link width
 * @devs:  number of devices under core
 * @rev:   Core revision
 * @base:  mapped core register base
 * @misc:  mapped PERIPH_MISC_PCIECtrl register base
 * @ctmr:  mapped CTMR_CTRL registers base
 */
struct pcie_hc_core_info
{
	u8   id;
	u8   gen;
	u8   lanes;
	u8   devs;
	u32  rev;
	void __iomem *base;
	union {
	    void __iomem *misc;
	    void __iomem *ctmr;
	};
};

/**
 * BCM PCIe Host Controller core control block
 *
 * @pdev:    pointer to platform device
 * @pdrv:    pointer to HCD control block
 * @plt_cfg: pointer to HC platform configuration
 * @cfg:     core HCD configuration
 * @res:     core PCI resources
 * @info:    core information
 * @phc_cb:  pointer to host controller private control block
 * @phy_dev: pcie phy device handle
 */
struct pcie_hc_core
{
#ifdef CONFIG_ARM
	/* Unused, temporary to satisfy ARM arch code
	 * This element should be first in this structure. do not move
	 */
	struct pci_sys_data sys;
#endif
	struct platform_device   *pdev;
	struct pcie_hcd          *pdrv;
	struct pcie_hc_plt_cfg   *plt_cfg;
	struct pcie_hc_core_cfg  cfg;
	struct pcie_hc_core_res  res;
	struct pcie_hc_core_info info;
	void                     *phc_cb;
	struct pcie_phy          phy_dev;
};

/**
 * host controller platform configuration
 *
 * @num_cores:        number of physical and virtual cores
 * @flags:            configuration flags
 * @plt_dev:          pointer to platform device
 * @plt_drv:          pointer to platform driver
 * @pci_fops:         PCI file operations
 *
 * @init_core:        function pointer to initialize HC core control block
 * @free_core:        function pointer to free HC core control block
 * @setup_rev:        function pointer to setup HC core rev based info
 * @read_reg:         function pointer to read core registers
 * @write_reg:        function pointer to write core registers
 * @config_core:      function pointer to configure PCIe core
 * @unconfig_core:    function pointer to de-configure PCIe core
 * @reset_core:       function pointer to reset PCIe core
 * @is_linkup:        function pointer to check if linkup
 * @map_core_irq:     function pointer to map PCIe interrupt
 * @setup_msi:        function pointer to configure PCIe msi interrupts
 * @teardown_msi:     function pointer to de-configure msi interrupts
 * @get_msi:          function pointer to get msi interrupt status
 * @setup_errint:     function pointer to configure PCIe error interrupt
 * @teardown_errint:  function pointer to de-configure PCIe error interrupt
 * @get_errint:       function pointer to get error interrupt status
 * @reg_dump:         function pointer to dump all registers
 * @set_power:        function pointer to set power up/down EP/RC cores
 * @config_core_post: function pointer to config core after enumeration
 *
 */
struct pcie_hc_plt_cfg
{
	int                    num_cores;
	unsigned int           flags;
	struct platform_device *plt_dev;
	struct platform_driver *plt_drv;
	struct pci_ops         *pci_fops;

	int  (*init_core)(struct pcie_hc_core *);
	void (*free_core)(struct pcie_hc_core *);
	int  (*setup_rev)(struct pcie_hc_core *);
	uint32  (*read_reg)(struct pcie_hc_core *, unsigned);
	void (*write_reg)(u32, struct pcie_hc_core *, unsigned);
	int  (*config_core)(struct pcie_hc_core *);
	int  (*unconfig_core)(struct pcie_hc_core *);
	int  (*reset_core)(struct pcie_hc_core *);
	int (*is_linkup)(struct pcie_hc_core *);
	int  (*map_core_irq)(const struct pci_dev *, u8, u8);
	int  (*setup_msi)(struct pcie_hc_core *);
	void (*teardown_msi)(struct pcie_hc_core *);
	uint32  (*get_msi)(struct pcie_hc_core *);
	int  (*setup_errint)(struct pcie_hc_core *);
	void (*teardown_errint)(struct pcie_hc_core *);
	uint32  (*get_errint)(struct pcie_hc_core *);
	void (*reg_dump)(struct pcie_hc_core *, int dev, int offset, u32 size,
	    struct seq_file *m);
	fp_set_power_t          set_power;
	int  (*config_core_post)(struct pcie_hc_core *);
};

/*
 * +-----------------------------------------------------
 *  inline function definitions
 * +-----------------------------------------------------
 */
static inline resource_size_t hcd_resource_len(struct resource *res) {
	if (res->start == 0 && res->end == 0)
	    return 0;

	return resource_size(res);
}

static inline u32 pcie_hcd_read_reg(struct pcie_hc_core *phc, u32 reg) {
	return phc->plt_cfg->read_reg(phc, reg);
}

static inline void pcie_hcd_write_reg(u32 data, struct pcie_hc_core *phc,
	u32 reg) {
	return phc->plt_cfg->write_reg(data, phc, reg);
}

/*
 * +-----------------------------------------------------
 *  Function declarations
 * +-----------------------------------------------------
 */
/* To HCD */
extern int pcie_phc_plt_init(struct pcie_hc_plt_cfg *hc_cfg);
extern int pcie_vhc_plt_init(struct pcie_hc_plt_cfg *hc_cfg);

/* From HCD */
struct pci_bus *pcie_hcd_get_rootbus(struct pcie_hcd *pdrv);
int pcie_hcd_sync_stmr(struct pcie_hcd *pdrv, void __iomem *stmr);
struct pcie_hc_core *pcie_hcd_get_hccore_from_bus(struct pci_bus *bus);

/* get fast path id for a core */
int pcie_hcd_get_fastpath_id(int core);

/* Update fastpath addresses */
int pcie_hcd_update_fastpath_in_addr(struct pcie_hcd *pdrv, u64 pcie_addr,
	u32 ubus_offset);
/* Get fastpath Mutex address */
u64 pcie_hcd_get_fastpath_mutexaddr(struct pcie_hcd *pdrv);
/* Get fastpath Mutex Configuration */
u32 pcie_hcd_get_fastpath_mutexconfig(struct pcie_hcd *pdrv);
/* Get RC fastpath incoming address */
u64 pcie_hcd_get_fastpath_in_addr(struct pcie_hcd *pdrv);
/* Get RC fastpath outgoing address */
u64 pcie_hcd_get_fastpath_out_addr(struct pcie_hcd *pdrv, int core);
/* Set RC fastpath outgoing address */
u64 pcie_hcd_update_fastpath_out_addr(struct pcie_hcd *pdrv,
	struct device_node *np);
/* Handle system DyingGasp */
void pcie_hcd_dgasp_handler(struct pcie_hcd *pdrv);
/* Handle register dump */
void pcie_hcd_reg_dump(struct pcie_hcd *pdrv, u32 mask, u32 offset, u32 size);
/* Dump then reset error counter registers (NULL pdrv for all cores) */
void pcie_hcd_errcntrs_reset(struct pcie_hcd *pdrv);
/* Enable Regulators */
int pcie_hcd_set_regulator_by_instance(struct pcie_hcd *pdrv, u8 instance,
	bool enable);
/*
 * +-----------------------------------------------------
 *  Variable declarations
 * +-----------------------------------------------------
 */
extern u32 pcie_log_level;
extern struct pcie_hc_plt_cfg hc_plt_cfg[];

extern u32 pcie_ssc_cfg;
extern u32 pcie_pllclkid;

#ifdef __cplusplus
}
#endif

#endif /* __PCIE_HCD_H */
