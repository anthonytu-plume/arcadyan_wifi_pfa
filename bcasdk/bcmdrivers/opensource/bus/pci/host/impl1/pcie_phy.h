/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

   <:label-BRCM:2025:DUAL/GPL:standard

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
#ifndef __PCIE_PHY_H
#define __PCIE_PHY_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * +-----------------------------------------------------
 *  Defines
 * +-----------------------------------------------------
 */
/*
 * +-----------------------------------------------------
 * SERDES: Registers (viper and blackshark)
 * +-----------------------------------------------------
 */
#define SERDES_PCIE_BLK0_REGS               0x1000
#define SERDES_PCIE_BLK_SIZE                0x0100
#define SERDES_PCIE_BLK1_REGS               0x1100
#define SERDES_PCIE_BLK2_REGS               0x1200
#define SERDES_PCIE_BLK3_REGS               0x1300
#define SERDES_PCIE_BLK4_REGS               0x1400
#define SERDES_PCIE_BLK5_REGS               0x1500
#define SERDES_PCIE_BLK6_REGS               0x1600 /* 16ff viper */
#define SERDES_PLL_AFE0_REGS                0x2000
#define SERDES_PLL_AFE_SIZE                  (0x0100)
#define SERDES_PLL_AFE1_REGS                0x2100
#define SERDES_PLL_AFE2_REGS                0x2200
#define SERDES_PLL_AFE3_REGS                0x2300
#define SERDES_PLL_STABLE_TMR_CTRL_REGS     0x2400
#define SERDES_PLL_PLL_CTRL_REGS            0x2500
#define SERDES_PLL_SSC_CTRL_REGS            0x2600
#define SERDES_TX_AFE_BLOCK_REGS            0x4000
#define SERDES_TX_CTR1_LN0_REG               (SERDES_TX_AFE_BLOCK_REGS)
#define SERDES_TX_CTR1_LN_SIZE               (0x0010)
#define SERDES_TX_DFE_BLOCK_REGS            0x5000
#define SERDES_TX_DFE0_LN0_REG               (SERDES_TX_DFE_BLOCK_REGS)
#define SERDES_TX_DFE0_LN_SIZE               (0x0010)
#define SERDES_RX_AFE0_REGS                 0x6000
#define SERDES_RX_DFE0_REGS                 0x7000
#define SERDES_RX_DFE1_REGS                 0x7100
#define SERDES_RX_DFE2_REGS                 0x7200
#define SERDES_RX_DFE3_REGS                 0x7300
#define SERDES_LN_REG                        (0x0010)
#define SERDES_TXPMD_B_REGS                 0xD210
#define SERDES_RX_AFE0_BC_REGS              0xF600
#define SERDES_RX_DFE0_BC_REGS              0xF700
#define SERDES_RX_DFE0_BC_CTRL2_FILTBYPASS   (0x0800)
#define SERDES_RX_DFE1_BC_REGS              0xF710
#define SERDES_RX_DFE2_BC_REGS              0xF720
#define SERDES_RX_DFE3_BC_REGS              0xF730

/*
 * +-----------------------------------------------------
 * SERDES: Registers (Merlin8)
 * +-----------------------------------------------------
 */
#define M8PHY_BLK0_REGS                     SERDES_PCIE_BLK0_REGS
#define M8PHY_DSC_A_REGS                    0xD000
#define M8PHY_DIG_COM_REGS                  0xD0F0
#define M8PHY_TX_FED_REGS                   0xD110
#define M8PHY_MICRO_A_COM_REGS              0xD200
#define M8PHY_MICRO_INFO_COM_REGS           0xD230
#define M8PHY_AMSCOM8_A_REGS                0xD400
#define M8PHY_AMSCOM8_B_REGS                0xD410
#define M8PHY_AMSCOM8_C_REGS                0xD420
#define M8PHY_AMS8_TX_REGS                  0xD450

#define SERDES_PCIE_BLK0_EXT                M8PHY_BLK0_REGS
#define BLK0_PCIE_EXT                        (SERDES_PCIE_BLK0_EXT >> 4)
#define REG_BLK0_EXT_CTRL1                   (0x0)
#define SERDES_DSC_A_REGS                   M8PHY_DSC_A_REGS
#define BLK_DSC_A                            (SERDES_DSC_A_REGS >> 4)
#define REG_DSC_UC_CTRL                      (0xD)
#define REG_DSC_SCRATCH                      (0xE)
#define SERDES_DIG_COM_REGS                 M8PHY_DIG_COM_REGS
#define BLK_DIG_COM                          (SERDES_DIG_COM_REGS >> 4)
#define REG_REVID0                           (0x0)
#define REG_MASKDATA                         (0x3)
#define REG_REVID1                           (0xA)
#define REG_REVID2                           (0xE)
#define SERDES_MICRO_A_COM_REGS             M8PHY_MICRO_A_COM_REGS
#define BLK_MICRO_A_COM                      (SERDES_MICRO_A_COM_REGS >> 4)
#define REG_CLOCK_CONTROL0                   (0x0)
#define REG_RESET_CONTROL0                   (0x1)
#define REG_AHB_CONTROL0                     (0x2)
#define REG_AHB_STATUS0                      (0x3)
#define REG_PRAMIF_CONTROL0                  (0xC)
#define REG_PRAMIF_AHB_WRADDR_LSW            (0xD)
#define REG_PRAMIF_AHB_WRADDR_MSW            (0xE)
#define SERDES_MICRO_INFO_COM_REGS          M8PHY_MICRO_INFO_COM_REGS
#define BLK_MICRO_INFO_COM                   (SERDES_MICRO_INFO_COM_REGS >> 4)
#define REG_COM_CTRL0                        (0x0)
#define SERDES_AMSCOM8_A_REGS               M8PHY_AMSCOM8_A_REGS
#define BLK_AMSCOM8_A                        (SERDES_AMSCOM8_A_REGS >> 4)
#define REG_AMSCOM8_A_PLL_CTRL_0             (0x0)
#define REG_AMSCOM8_A_PLL_CTRL_1             (0x1)
#define REG_AMSCOM8_A_PLL_CTRL_2             (0x2)
#define REG_AMSCOM8_A_PLL_CTRL_3             (0x3)
#define REG_AMSCOM8_A_PLL_CTRL_4             (0x4)
#define REG_AMSCOM8_A_PLL_CTRL_5             (0x5)
#define REG_AMSCOM8_A_PLL_CTRL_6             (0x6)
#define REG_AMSCOM8_A_PLL_CTRL_7             (0x7)
#define REG_AMSCOM8_A_PLL_CTRL_8             (0x8)
#define REG_AMSCOM8_A_PLL_CTRL_9             (0x9)
#define REG_AMSCOM8_A_PLL_CTRL_10            (0xa)
#define REG_AMSCOM8_A_PLL_CTRL_11            (0xb)
#define REG_AMSCOM8_A_PLL_CTRL_12            (0xc)
#define REG_AMSCOM8_A_PLL_CTRL_13            (0xd)
#define REG_AMSCOM8_A_PLL_CTRL_14            (0xe)
#define SERDES_AMSCOM8_B_REGS               M8PHY_AMSCOM8_B_REGS
#define BLK_AMSCOM8_B                        (SERDES_AMSCOM8_B_REGS >> 4)
#define REG_AMSCOM8_B_PLL_CTRL_0             (0x0)
#define REG_AMSCOM8_B_PLL_CTRL_1             (0x1)
#define REG_AMSCOM8_B_PLL_CTRL_2             (0x2)
#define REG_AMSCOM8_B_PLL_CTRL_3             (0x3)
#define REG_AMSCOM8_B_PLL_CTRL_4             (0x4)
#define REG_AMSCOM8_B_PLL_CTRL_5             (0x5)
#define REG_AMSCOM8_B_PLL_CTRL_6             (0x6)
#define REG_AMSCOM8_B_PLL_CTRL_7             (0x7)
#define REG_AMSCOM8_B_PLL_CTRL_8             (0x8)
#define REG_AMSCOM8_B_PLL_CTRL_9             (0x9)
#define REG_AMSCOM8_B_PLL_CTRL_10            (0xa)
#define REG_AMSCOM8_B_PLL_CTRL_11            (0xb)
#define REG_AMSCOM8_B_PLL_CTRL_12            (0xc)
#define REG_AMSCOM8_B_PLL_CTRL_13            (0xd)
#define SERDES_AMSCOM8_C_REGS               M8PHY_AMSCOM8_C_REGS
#define BLK_AMSCOM8_C                        (SERDES_AMSCOM8_C_REGS >> 4)
#define REG_AMSCOM8_C_PLL_CTRL_0             (0x0)
#define REG_AMSCOM8_C_PLL_CTRL_1             (0x1)
#define REG_AMSCOM8_C_PLL_CTRL_2             (0x2)
#define REG_AMSCOM8_C_PLL_CTRL_3             (0x3)
#define REG_AMSCOM8_C_PLL_CTRL_4             (0x4)
#define REG_AMSCOM8_C_PLL_CTRL_5             (0x5)
#define REG_AMSCOM8_C_PLL_CTRL_6             (0x6)
#define REG_AMSCOM8_C_PLL_CTRL_7             (0x7)
#define REG_AMSCOM8_C_PLL_CTRL_8             (0x8)
#define REG_AMSCOM8_C_PLL_CTRL_9             (0x9)
#define REG_AMSCOM8_C_PLL_CTRL_10            (0xa)
#define REG_AMSCOM8_C_PLL_CTRL_11            (0xb)
#define REG_AMSCOM8_C_PLL_STS0               (0xc)
#define REG_AMSCOM8_C_PLL_STS1               (0xd)
#define PLL_STS1_LOCK_LOST_SHIFT             15
#define PLL_STS1_LOCK_SHIFT                  14
#define PLL_STS1_LOCK_LOST                   BIT(PLL_STS1_LOCK_LOST_SHIFT)
#define PLL_STS1_LOCK                        BIT(PLL_STS1_LOCK_SHIFT)
#define REG_AMSCOM8_C_PLL_STS2               (0xe)
#define SERDES_AMS8_TX_REGS                 M8PHY_AMS8_TX_REGS
#define BLK_AMS8_TX                          (SERDES_AMS8_TX_REGS >> 4)
#define REG_TX_CTRL_2                        (0x2)
#define TX_CTRL_2_DCC_EN_SHIFT               4
#define TX_CTRL_2_DCC_EN                     BIT(TX_CTRL_2_DCC_EN_SHIFT)
#define SERDES_TX_FED_REGS                  M8PHY_TX_FED_REGS
#define BLK_TX_FED                           (SERDES_TX_FED_REGS >> 4)
#define REG_TX_FED_TXFIR_TAP_CONTROL0        (0x0)
#define REG_TX_FED_MISC_CONTROL0             (0x1)
#define REG_TX_FED_MISC_STATUS0              (0x2)
#define REG_TX_FED_MICRO_CONTROL0            (0x3)
#define REG_TX_FED_POST2_AFE_CONTROL0        (0xb)
#define REG_TX_FED_POST1_AFE_CONTROL0        (0xc)
#define REG_TX_FED_POST1PRE_AFE_CONTROL0     (0xd)
#define REG_TX_FED_DC_LEVEL_AFE_CONTROL0     (0xe)

/* Serdes Process defines */
#define PCIE_PHY_28HPM                      0
#define PCIE_PHY_16FFC                      1
#define PCIE_PHY_8NM                        2
#define PCIE_PHY_7NM                        3
#define PCIE_PHY_PROCESS_MAX                4

/* Serdes type defines */
#define PCIE_PHY_VIPER                      0
#define PCIE_PHY_BLACKSHARK                 1
#define PCIE_PHY_MERLIN8                    2
#define PCIE_PHY_MERLIN8_EXT                3
#define PCIE_PHY_MERLIN7                    4
#define PCIE_PHY_MERLIN7_EXT                5
#define PCIE_PHY_SERDES_MAX                 6
#define PCIE_PHY_INV                        0xF

/* Serdes clock frequency defines */
#define PCIE_PHY_REFCLK_50MHZ               0
#define PCIE_PHY_XTAL_50MHZ                 0
#define PCIE_PHY_REFCLK_80MHZ               1
#define PCIE_PHY_XTAL_80MHZ                 1
#define PCIE_PHY_FREQ_MAX                   2

/* Serdes fields access macros */
#define PCIE_PHY_SERDES(phc)                (phc)->phy_dev.serdes
#define PCIE_PHY_PROCESS(phc)               (phc)->phy_dev.process
#define PCIE_PHY_FREQUENCY(phc)             (phc)->phy_dev.frequency

#define SERDES_NAME_LEN_MAX                 32

/*
 * +-----------------------------------------------------
 *  Macros
 * +-----------------------------------------------------
 */
#define VIPER_SERDES(phc)                   \
	(PCIE_PHY_SERDES((phc)) == PCIE_PHY_VIPER)
#define BLACKSHARK_SERDES(phc)              \
	(PCIE_PHY_SERDES((phc)) == PCIE_PHY_BLACKSHARK)
#define MERLIN8_SERDES(phc)                   \
	((PCIE_PHY_SERDES((phc)) == PCIE_PHY_MERLIN8) || \
	(PCIE_PHY_SERDES((phc)) == PCIE_PHY_MERLIN8_EXT))
#define MERLIN7_SERDES(phc)                   \
	((PCIE_PHY_SERDES((phc)) == PCIE_PHY_MERLIN7) || \
	(PCIE_PHY_SERDES((phc)) == PCIE_PHY_MERLIN7_EXT))
#define MERLIN_SERDES(phc)                   \
	(MERLIN8_SERDES((phc)) || MERLIN7_SERDES((phc)))
/*
 * +-----------------------------------------------------
 *  Structures
 * +-----------------------------------------------------
 */
struct pcie_phy;
struct pcie_hc_core;

/**
 * struct      pcie_phy operations
 *
 * @init: operation to be performed for initializing phy
 * @exit: operation to be performed while exiting
 * @power_on: powering on the phy
 * @power_off: powering off the phy
 */
struct pcie_phy_ops {
	int                   (*init)(struct pcie_phy *phy);
	int                   (*exit)(struct pcie_phy *phy);
	int                   (*power_on)(struct pcie_phy *phy);
	int                   (*power_off)(struct pcie_phy *phy);
};

/**
 * struct      pcie_phy - represents bcm963xx pcie phy device
 *
 * @serdes:      Serdes type
 * @process:     Analog Serdes process (PHY_PROCESS_XXX)
 * @frequency:   Clock frequency (PHY_FREQ_XXX)
 * @ops:         Pointer to pcie phy operations
 * @ext_phy:     generic phy handle for external phy
 * @revid1:      revid_multiplicity from REVID1 register
 * @revid2:      Core REVID from REVID2 register
 * @serdes_name: Per-core serdes name string (for microcode version)
 */
struct pcie_phy {
	int                   serdes;
	int                   process;
	int                   frequency;
	const struct pcie_phy_ops   *ops;
	struct phy            *ext_phy;
	u16                   revid1;
	u16                   revid2;
	char                  serdes_name[SERDES_NAME_LEN_MAX];
};
/*
 * +-----------------------------------------------------
 *  inline function definitions
 * +-----------------------------------------------------
 */

/*
 * +-----------------------------------------------------
 *  Function declarations
 * +-----------------------------------------------------
 */

/* DT */
int pcie_phy_of_get_serdes(struct pcie_hc_core *phc, struct device_node *np);

/* Register Access */
int pcie_phy_pmi_read(struct pcie_hc_core *phc, u16 reg, u16 block,
	u16 lane, u16 lane_offset, u16 cast, u16 *data);
int pcie_phy_pmi_write(struct pcie_hc_core *phc, u16 reg, u16 block, u16 lane,
	u16 lane_offset, u16 cast, u16 data);

/* PHY */
char *pcie_phy_name(struct pcie_hc_core *phc);
int pcie_phy_start(struct pcie_hc_core *phc);
int pcie_phy_stop(struct pcie_hc_core *phc);
int pcie_phy_probe(struct pcie_hc_core *phc);
int pcie_phy_remove(struct pcie_hc_core *phc);

/*
 * +-----------------------------------------------------
 *  Variable declarations
 * +-----------------------------------------------------
 */

#ifdef __cplusplus
}
#endif

#endif /* __PCIE_PHY_H */
