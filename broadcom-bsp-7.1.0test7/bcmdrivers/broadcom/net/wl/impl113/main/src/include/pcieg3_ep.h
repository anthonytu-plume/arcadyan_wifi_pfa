/*
 * WL PCIe Gen3 Support Driver
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: pcieg3_ep.h 879038 2026-09-15 16:50:36Z $
 */

#ifndef _PCIEG3_EP_H
#define _PCIEG3_EP_H

#define PCIE_DEV_ID                     0x1

// backplane address offset in PCIE block
#define PCIE_ENUM_CONFIGINDADDR         0x120
#define PCIE_ENUM_CONFIGINDDATA         0x124
#define PCIE_ENUM_SERDES_STATUS_CONTROL 0x6F0
#define PCIE_ENUM_SERDES_FW_DATA        0x6F4
#define PCIE_SHADOW_MDIO_0		0x830
#define PCIE_SHADOW_MDIO_1		0x834

// indirect mac address
#define PCIE_LINK_STATUS_CTRL           0x00BC
#define PCIE_LINK_CAP                   0x04DC
#define PCIE_LINK_CTRL                  0x04EC
#define PCIE_EXT2_CAP_ADDR		0x0530
#define PCIE_TL_TL_CONTROL_1            0x804
#define PCIE_TL_SW_LTR_VAL		0x840
#define PCIE_TL_TL_RST_CTRL             0x868
#define PCIE_TL_TL_SMLOGIC_ST           0x998
#define PCIE_PDL_CTRL_1                 0x1004
#define PCIE_SERDES_PMI_ADDR            0x1130
#define PCIE_SERDES_PMI_WDATA           0x1134
#define PCIE_SERDES_PMI_RDATA           0x1138
#define PCIE_PL_REG_PHY_CTL_13		0x1844
#define PCIE_SERDES_PMI_WCMD_BIT        0x80000000
#define PCIE_SERDES_PMI_RCMD_BIT        0x40000000
#define PCIE_SERDES_PMI_ADDR_BCAST      0x1FF

#define PCIE_RC_MISC_REVISION			0x406C
#define PCIE_RC_MISC_REVISION_MAJOR_MASK	0xFF
#define PCIE_RC_MISC_REVISION_MAJOR_SHIFT	0x8
#define PCIE_RC_MISC_REVISION_MINOR_MASK	0xFF
#define PCIE_RC_MISC_REVISION_MINOR_SHIFT	0

#define PCIE_RC_SEC_EXT_EQ_CTRL		0x638
#define	PCIE_RC_SEC_EXT_LINK_CONTROL3	0x304
#define	LINK_CONTROL3_PERFORM_EQ	0x1
#define PCIE_RC_PL_PHY_LTSSM_HIST_3	0x1CF8

#define	PCIE_RC_DL_MDIO_ADDR		0x1100
#define PCIE_RC_DL_MDIO_WR_DATA		0x1104
#define PCIE_RC_DL_MDIO_RD_DATA		0x1108

#define PCIE_RC_DL_MDIO_REGADDR_MASK	0xffff
#define PCIE_RC_DL_MDIO_CMD_READ	0x00100000
#define PCIE_RC_DL_MDIO_CMD_WRITE	0x00000000
#define PCIE_RC_DL_MDIO_DATA_DONE_MASK	0x80000000

// PCIE_BLK3_EXT Serdes Reg
#define PCIE_RC_BLK3_EXT			0x1300
#define PCIE_RC_BLK3_EXT_REG_0			0x0
#define PCIE_RC_BLK3_EXT_REG_0_CLK_EN		0xB
#define PCIE_RC_BLK3_EXT_REG_0_CLK_MASK		0xF
#define PCIE_RC_BLK3_EXT_REG_0_CLK_SHIFT	0x0

#define PCIE_RC_MMDSEL_AER		0xFFD0
#define PCIE_RC_MMDSEL_AER_LANE_SEL	0x0800
#define PCIE_RC_RXPMD			0xD250
#define PCIE_RC_RXPMD_STS1_REG		0x4
#define PCIE_RC_RXPMD_STS1_MASK		0xF
#define PCIE_RC_RXPMD_STS1_SHIFT	0x0
#define PCIE_RC_RXPMD_STS1_THRSHOLD	0x8

#define PCIE_RC_RXPMD_STS2_REG		0x6
#define PCIE_RC_RXPMD_STS2_MASK		0x3F00
#define PCIE_RC_RXPMD_STS2_SHIFT	0x8
#define PCIE_RC_RXPMD_STS2_THRSHOLD	0xC

#define PCIE_EP_AMSCOM8_A_PLL		0xD400
#define PCIE_EP_AMSCOM8_B_PLL		0xD410
#define PCIE_EP_AMSCOM8_C_PLL		0xD420
#define PCIE_EP_AMSCOM8_D_PLL		0xD430
#define AMSCOM8_CTRL_REG(reg)		(reg)

typedef struct pcieg3_ep_t {
	si_t *sih;
	osl_t *osh;
	uint devid;
} pcieg3_ep_t;

typedef struct reg_overwrites_tbl_t {
	uint32_t blk;
	uint32_t reg_offset;
	uint32_t data;
} reg_overwrites_tbl_t;

/*
 * usage :
 * During driver load attach pcigen3 handler
 *	pcig3dev = pcieg3_ep_attach(uint devid, osl_t *osh, si_t *sih)
 *	pcieg3_ep_enable_gen3_support(pcieg3_ep_t *pg3dev);
 *	pcieg3_ep_link_retrain(struct pci_dev *pdev);
 */

extern pcieg3_ep_t * pcieg3_ep_attach(uint devid, osl_t *osh, si_t *sih);
extern void pcieg3_ep_detach(pcieg3_ep_t *pdev);
extern int pcieg3_ep_enable_gen3_support(pcieg3_ep_t *pg3dev);
extern int pcieg3_ep_link_retrain(struct pci_dev *pdev);
extern bool pcieg3_ep_check_link_quality(struct pci_dev *pdev);
extern bool pcieg3_ep_tune_link_for_optimal_operation(struct pci_dev *pdev, int force_retrain);
extern int pcieg3_ep_apply_aspm_settings(pcieg3_ep_t *pdev);
extern uint32 pcieg3_ep_check_rc_ltssm(pcieg3_ep_t *pdev);

#endif /* _PCIEG3_EP_H */
