/*
 * WL PCIe Gen3 Support Driver
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: pcieg3_ep.h 865393 2025-12-13 00:39:59Z $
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
#define PCIE_EXT2_CAP_ADDR		0x0530
#define PCIE_TL_TL_RST_CTRL             0x868
#define PCIE_PDL_CTRL_1                 0x1004
#define PCIE_SERDES_PMI_ADDR            0x1130
#define PCIE_SERDES_PMI_WDATA           0x1134
#define PCIE_SERDES_PMI_RDATA           0x1138
#define PCIE_PL_REG_PHY_CTL_13		0x1844
#define PCIE_SERDES_PMI_WCMD_BIT        0x80000000
#define PCIE_SERDES_PMI_RCMD_BIT        0x40000000
#define PCIE_SERDES_PMI_ADDR_BCAST      0x1FF

#define	PCIE_RC_SEC_EXT_LINK_CONTROL3	0x304
#define	LINK_CONTROL3_PERFORM_EQ	0x1

#define	PCIE_RC_DL_MDIO_ADDR		0x1100
#define PCIE_RC_DL_MDIO_WR_DATA		0x1104
#define PCIE_RC_DL_MDIO_RD_DATA		0x1108

#define PCIE_RC_DL_MDIO_REGADDR_MASK	0xffff
#define PCIE_RC_DL_MDIO_CMD_READ	0x00100000
#define PCIE_RC_DL_MDIO_CMD_WRITE	0x00000000
#define PCIE_RC_DL_MDIO_DATA_DONE_MASK	0x80000000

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

typedef struct pcieg3_ep_t {
	si_t *sih;
	osl_t *osh;
	uint devid;
} pcieg3_ep_t;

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

#endif /* _PCIEG3_EP_H */
