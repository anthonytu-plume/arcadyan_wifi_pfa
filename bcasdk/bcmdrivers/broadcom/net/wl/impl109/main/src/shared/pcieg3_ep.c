/*
 * Pcie Gen3 Support Driver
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
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: pcieg3_ep.c 859686 2025-08-12 23:45:48Z $
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmdevs.h>
#include <siutils.h>
#include <pcie_core.h>
#include <pcieg3_ep.h>
#include "merlin7_pcieg3_ucode_image.h"

#define	PCI_ERROR(args) printf args
#define	PCI_INFO(args)

#define BP_READ(reg, nbytes, mask)	\
	si_corereg(pdev->sih, pdev->sih->buscoreidx, (reg), 0, 0)

#define BP_WRITE(reg, nbytes, data)	\
	si_corereg(pdev->sih, pdev->sih->buscoreidx, (reg), ~0, (data))

#define	PCIEG3_MSLEEP_INTERVAL	1
#define PCIEG3_TIMEOUT_DUR	2000
#define PCIEG3_RETRAIN_ATTEMPT  20

/* PRAM Access API */
static void pcie_pmi_write(pcieg3_ep_t *pdev,
	uint32 blk, uint32 reg, uint32 lane, uint32 data);
static uint32 pcie_pmi_read(pcieg3_ep_t *pdev,
	uint32 blk, uint32 reg, uint32 lane);
static int pcieg3_ep_enable_perst_ucode_reset(pcieg3_ep_t *pdev);
static int pcieg3_ep_enable_serdes_mdio_reset(pcieg3_ep_t *pdev);
static int pcieg3_ep_clear_pram(pcieg3_ep_t *pdev);
static int pcieg3_ep_load_firmware(pcieg3_ep_t *pdev);
static int pcieg3_ep_check_fw_version(pcieg3_ep_t *pdev);
static int pcieg3_ep_set_gen3_link_cap(pcieg3_ep_t *pdev);

int bp_set_regval(si_t *sih, uint32 regoffset, uint32 regval);
uint32 bp_get_regval(si_t *sih, uint32 regoffset);

pcieg3_ep_t *
pcieg3_ep_attach(uint devid, osl_t *osh, si_t *sih)
{
	pcieg3_ep_t *dev = NULL;

	if ((dev = (pcieg3_ep_t *) MALLOCZ(osh, sizeof(pcieg3_ep_t))) == NULL) {
		PCI_ERROR(("%s: malloc failed! malloced %d bytes\n",
			__FUNCTION__, MALLOCED(osh)));
		return (NULL);
	}
	dev->sih = sih;
	dev->devid = devid;
	dev->osh = osh;
	return dev;
}

void
pcieg3_ep_detach(pcieg3_ep_t *pdev)
{
	if (pdev) {
		MFREE(pdev->osh, pdev, sizeof(pcieg3_ep_t));
	}
	return;
}

/*
 * EP Gen2 to Gen3 transition procedure
 *  - enable ucode API subsystem
 *  - download ucode(ep_pcieg3)
 *  - disable ucode API subsystem
 *  - Start ucode execution, verify ucode version
 *  - Set EP capability to Gen3
 */

int
pcieg3_ep_enable_gen3_support(pcieg3_ep_t *pdev)
{
	/* check if backplane access routines work */
	uint32 rdata;

	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_LINK_CAP);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);

	/* check if bp read/write functions work */
	if (!(rdata & 0xf)) {
		PCI_ERROR(("%s: pcie bp read/write access failed\n", __FUNCTION__));
		return  BCME_ERROR;
	}

	if (pcieg3_ep_enable_perst_ucode_reset(pdev) < 0)
		return  BCME_ERROR;
	if (pcieg3_ep_enable_serdes_mdio_reset(pdev) < 0)
		return  BCME_ERROR;
	if (pcieg3_ep_clear_pram(pdev) < 0)
		return  BCME_ERROR;
	if (pcieg3_ep_load_firmware(pdev) < 0)
		return  BCME_ERROR;
	if (pcieg3_ep_check_fw_version(pdev) < 0)
		return  BCME_ERROR;
	if (pcieg3_ep_set_gen3_link_cap(pdev) < 0)
		return  BCME_ERROR;

	return BCME_OK;
}

static int
pcieg3_ep_enable_perst_ucode_reset(pcieg3_ep_t *pdev)
{
	uint32 rdata;

	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_TL_TL_RST_CTRL);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_TL_TL_RST_CTRL);
	// clear bit1 to allow perst to reset the ucode subsystem
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, rdata & 0xFFFFFFFD);

	return BCME_OK;
}

static int
pcieg3_ep_enable_serdes_mdio_reset(pcieg3_ep_t *pdev)
{
	// allow serdes mdio reset
	BP_WRITE(PCIE_SHADOW_MDIO_0, 4, 0x001F00A1);
	BP_WRITE(PCIE_SHADOW_MDIO_1, 4, 0x20001000);

	return BCME_OK;
}

static int
pcieg3_ep_set_gen3_link_cap(pcieg3_ep_t *pdev)
{
	uint32 rdata;

	/* set gen3 fifo async fix */
	rdata = pcie_pmi_read(pdev, 0x1100, 0x0, PCIE_SERDES_PMI_ADDR_BCAST);
	pcie_pmi_write(pdev, 0x1100, 0x0, PCIE_SERDES_PMI_ADDR_BCAST, rdata | 1 << 12);

	// advertise secondary PCIe extended capability
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_EXT2_CAP_ADDR);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_EXT2_CAP_ADDR);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, rdata | 0x2);

	// reprogram link capability to gen3
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_LINK_CAP);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_LINK_CAP);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, rdata | 0x3);

	// Clear forced RC Tx Preset, allow runtime overrides
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_PL_REG_PHY_CTL_13);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_PL_REG_PHY_CTL_13);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, rdata & ~(1<<28));

	return BCME_OK;
}

static int
pcieg3_ep_clear_pram(pcieg3_ep_t *pdev)
{
	uint32 status = 0;
	int loopcnt = PCIEG3_TIMEOUT_DUR;

	/* assert master_clk_en */
	pcie_pmi_write(pdev, 0xD200, 0x00, PCIE_SERDES_PMI_ADDR_BCAST, 0x0001);
	/* deassert pram_rstb and master_rstb */
	pcie_pmi_write(pdev, 0xD200, 0x01, PCIE_SERDES_PMI_ADDR_BCAST, 0x0009);

	/* initialize pram with 0 */
	pcie_pmi_write(pdev, 0xD200, 0x02, PCIE_SERDES_PMI_ADDR_BCAST, 0x0100);
	/* poll address 0xd2003 until bit0 = 1 */
	do {
		status = pcie_pmi_read(pdev, 0xD200, 0x03, PCIE_SERDES_PMI_ADDR_BCAST);
		if ((status & 0x1))
			break;
		mdelay(1);
	} while (loopcnt--);

	if (!(status&0x1)) {
		PCI_ERROR(("%s: Tiemout - failed to clear device memory\n", __FUNCTION__));
		return BCME_ERROR;
	}
	return BCME_OK;
}

struct pcieg3_ep_ucode
{
	unsigned char *img;
	int len;
	unsigned short crc;
	unsigned short version;
};
static struct pcieg3_ep_ucode ucode_img[] =
{
	{
		merlin16_pcieg3_6726_ucode_image,
		MERLIN16_PCIEG3_6726_UCODE_IMAGE_SIZE,
		MERLIN16_PCIEG3_6726_UCODE_IMAGE_CRC,
		MERLIN16_PCIEG3_6726_UCODE_IMAGE_VERSION
	}
};

static int
pcieg3_ep_load_firmware(pcieg3_ep_t *pdev)
{
	int img_index;
	int nbytes = 0;

	PCI_INFO(("%s: Download Gen3 FW to PCIE end point\n", __FUNCTION__));

#if (MERLIN16_PCIEG3_6726_UCODE_IMAGE_SIZE % 4)
#error "pcieg3 ucode image required to be word multiple"
#endif /* MERLIN7_PCIEG3_UCODE_IMAGE_SIZE */
	if (BCM6726_CHIP(si_chipid(pdev->sih))) {
		img_index = 0;
	}
	else {
		PCI_ERROR(("%s: Error: unsupported device %x\n",
			__FUNCTION__, si_chipid(pdev->sih)));
		return BCME_ERROR;
	}
	/*
	 * enable programming interface
	 * assert pram_if_en
	 * 13:autoinc_rdaddr, 12:autoinc_wraddr, [5:4] rd size, [1:0] wr size, 2=32 bit
	 */
	pcie_pmi_write(pdev, 0xD200, 0x0C, PCIE_SERDES_PMI_ADDR_BCAST, 0x0001);
	pcie_pmi_write(pdev, 0xD200, 0x02, PCIE_SERDES_PMI_ADDR_BCAST, 0x3022);
	// bit 16 direct interface enable
	BP_WRITE(PCIE_ENUM_SERDES_STATUS_CONTROL, 4, 1 << 16);

	/* load firmware */
	for (nbytes = 0; nbytes < ucode_img[img_index].len; nbytes = nbytes + 4) {
		uint32 word = (ucode_img[img_index].img[nbytes+3] <<24)  |
				(ucode_img[img_index].img[nbytes+2]<<16) |
				(ucode_img[img_index].img[nbytes+1]<<8)  |
				ucode_img[img_index].img[nbytes];
		BP_WRITE(PCIE_ENUM_SERDES_FW_DATA, 4, word);
	}

	/* disable programming interface, deasset pram_if_en */
	pcie_pmi_write(pdev, 0xD200, 0x0C, PCIE_SERDES_PMI_ADDR_BCAST, 0x0000);
	/*
	 * execute firmware
	 * assert pram_rstb and master_rstb
	 * assert core_clk_en and master_clk_en
	 * assert pram_rstb and core_rstb
	 * deassert core_rstb and master_rstb
	 */
	pcie_pmi_write(pdev, 0xD200, 0x01, PCIE_SERDES_PMI_ADDR_BCAST, 0x0000);
	pcie_pmi_write(pdev, 0xD200, 0x00, PCIE_SERDES_PMI_ADDR_BCAST, 0x0003);
	pcie_pmi_write(pdev, 0xD200, 0x01, PCIE_SERDES_PMI_ADDR_BCAST, 0x0001);
	pcie_pmi_write(pdev, 0xD200, 0x01, PCIE_SERDES_PMI_ADDR_BCAST, 0x0003);

	return nbytes;
}

/* note: if you upgrade fw image, please update version */
static int
pcieg3_ep_check_fw_version(pcieg3_ep_t *pdev)
{
	uint32 rdata = 0;
	int img_index = 0;
	int loopcnt = 5;

	if (BCM6726_CHIP(si_chipid(pdev->sih))) {
		img_index = 0;
	}

	// wait for firmware to run and update version info
	do {
		rdata = pcie_pmi_read(pdev, 0xD230, 0x00, PCIE_SERDES_PMI_ADDR_BCAST);
		if (rdata == ucode_img[img_index].version)
			break;
		mdelay(1);
	} while (loopcnt--);

	if (rdata != ucode_img[img_index].version) {
		PCI_ERROR(("%s: Error: expected:0x%x actual:0x%x\n",
			__FUNCTION__, 0xD005, rdata));
		return BCME_ERROR;
	}
	return BCME_OK;
}

static void
pcie_pmi_write(pcieg3_ep_t *pdev, uint32 blk, uint32 reg, uint32 lane, uint32 data)
{
	uint32 rdata;
	int loopcnt = PCIEG3_TIMEOUT_DUR;
	// write pmi address
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_SERDES_PMI_ADDR);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, PCIE_DEV_ID << 27 | lane << 16 | blk | reg);
	// write pmi write command and data
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_SERDES_PMI_WDATA);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, PCIE_SERDES_PMI_WCMD_BIT | data);
	// check write completion
	do {
		rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
		if (!(rdata & PCIE_SERDES_PMI_WCMD_BIT))
			break;
		mdelay(1);
	} while (loopcnt--);

}

static uint32
pcie_pmi_read(pcieg3_ep_t *pdev, uint32 blk, uint32 reg, uint32 lane)
{
	uint32 rdata;
	int loopcnt = PCIEG3_TIMEOUT_DUR;
	// write pmi address
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_SERDES_PMI_ADDR);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, PCIE_DEV_ID << 27 | lane << 16 | blk | reg);
	// write pmi read command
	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_SERDES_PMI_WDATA);
	BP_WRITE(PCIE_ENUM_CONFIGINDDATA, 4, PCIE_SERDES_PMI_RCMD_BIT);
	// read pmi read done
	do {
		rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0xFFFFFFFF);
		if (!(rdata & PCIE_SERDES_PMI_RCMD_BIT))
			break;
		mdelay(1);
	} while (loopcnt--);

	BP_WRITE(PCIE_ENUM_CONFIGINDADDR, 4, PCIE_SERDES_PMI_RDATA);
	rdata = BP_READ(PCIE_ENUM_CONFIGINDDATA, 4, 0x7FFFFFFF);
	return (rdata&0XFFFF);
}

static int
get_link_speed(struct pci_dev *pdev)
{
	u16 lnksta;
	pcie_capability_read_word(pdev, PCI_EXP_LNKSTA, &lnksta);

	return (lnksta & PCI_EXP_LNKSTA_CLS);
}

static uint
get_link_capability(struct pci_dev *pdev)
{
	u16 lnksta;
	pcie_capability_read_word(pdev, PCI_EXP_LNKCAP, &lnksta);

	return (lnksta & PCI_EXP_LNKCAP_SLS);
}

static inline struct pci_dev *
pcieg3_ep_get_root_port(struct pci_dev *dev)
{
	while (!(pci_pcie_type(dev) == PCI_EXP_TYPE_ROOT_PORT)) {
		dev = dev->bus->self;
	}
	return dev;
}

static bool
pcieg3_ep_retrain_link(struct pci_dev *pdev)
{
	struct pci_dev *root = pcieg3_ep_get_root_port(pdev);
	int loopcnt = PCIEG3_TIMEOUT_DUR;
	u16 reg16;

	pcie_capability_read_word(root, PCI_EXP_LNKCTL, &reg16);
	reg16 |= PCI_EXP_LNKCTL_RL;
	pcie_capability_write_word(root, PCI_EXP_LNKCTL, reg16);

	do {
		pcie_capability_read_word(root, PCI_EXP_LNKSTA, &reg16);
		if (!(reg16 & PCI_EXP_LNKSTA_LT))
			break;
		mdelay(1);
	} while (loopcnt--);

	return !(reg16 & PCI_EXP_LNKSTA_LT);
}

/*
 * Retrain pcie link if capability and current link speed don't match
 */
int
pcieg3_ep_link_retrain(struct pci_dev *pdev)
{
	struct pci_dev *root = pcieg3_ep_get_root_port(pdev);
	uint lnkcap;
	uint lnkspeed;

	lnkcap = get_link_capability(root);
	lnkspeed = get_link_speed(root);

	/* Get RC/Bridge speed/negotiated speed */
	PCI_ERROR(("PCIe: dev %s: Link Speed: [GEN%d]\n", pci_name(pdev), lnkspeed));

	if (lnkspeed > PCI_EXP_LNKSTA_CLS_5_0GB) {
		/* link already at gen3 speed */
		return lnkspeed;
	}
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 17, 0))
	if (pcie_get_speed_cap(pdev) > PCIE_SPEED_5_0GT) {
		goto do_link_train;
	}
#endif /* LINUX_VERSION_CODE >= 4.17.0 */
	if (lnkcap <= PCI_EXP_LNKCAP_SLS_5_0GB) {
		/* host can't support gen3 */
		return lnkspeed;
	}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 17, 0))
do_link_train:
#endif /* LINUX_VERSION_CODE >= 4.17.0 */
	/* Initiate PCIe link retrain */
	if (!pcieg3_ep_retrain_link(pdev)) {
		PCI_ERROR(("PCIe: dev %s: Link training failed, recovery TBD\n", pci_name(pdev)));
	}

	/* confirm lnkspeed */
	lnkspeed = get_link_speed(pdev);

	PCI_ERROR(("PCIe: dev %s: Link Speed after training: [GEN%d]\n", pci_name(pdev), lnkspeed));

	return lnkspeed;
}

#if defined(PCI_EXP_LNKCTL2_TLS_8_0GT) && defined(BCMDONGLEHOST)
/* exclude support from legacy linux kernels, nic drivers */
static int
get_link_width(struct pci_dev *pdev)
{
	u16 lnksta;
	pcie_capability_read_word(pdev, PCI_EXP_LNKSTA, &lnksta);

	return (lnksta & PCI_EXP_LNKSTA_NLW) >> PCI_EXP_LNKSTA_NLW_SHIFT;
}

static int
pcieg3_ep_rc_mdio_wr_cmd(struct pci_dev *pdev, struct pci_bus *root_bus, uint32 reg, uint32 val)
{
	int loopcnt = PCIEG3_TIMEOUT_DUR;
	uint32 rdback = 0;
	uint32 cmd_word;

	cmd_word = (reg & PCIE_RC_DL_MDIO_REGADDR_MASK) | PCIE_RC_DL_MDIO_CMD_WRITE;

	/* write and rdback to flush write */
	pci_generic_config_write32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, cmd_word);
	pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, &rdback);

	pci_generic_config_write32(root_bus, 0, PCIE_RC_DL_MDIO_WR_DATA, 4,
			val | PCIE_RC_DL_MDIO_DATA_DONE_MASK);
	/* check status */
	do {
		pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_WR_DATA, 4, &rdback);
		if (!(rdback & PCIE_RC_DL_MDIO_DATA_DONE_MASK))
			break;
		mdelay(1);
	} while (loopcnt--);

	return BCME_OK;
}

static int
pcieg3_ep_rc_mdio_rd_cmd(struct pci_dev *pdev, struct pci_bus *root_bus,
	uint32 reg, uint32 *val)
{
	int loopcnt = PCIEG3_TIMEOUT_DUR;
	uint32 rdback = 0;
	uint32 cmd_word;

	cmd_word = (reg & PCIE_RC_DL_MDIO_REGADDR_MASK) | PCIE_RC_DL_MDIO_CMD_READ;
	/* write and rdback to flush write */
	pci_generic_config_write32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, cmd_word);
	pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, &rdback);

	do {
		pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_RD_DATA, 4, &rdback);
		if ((rdback & PCIE_RC_DL_MDIO_DATA_DONE_MASK))
			break;
		mdelay(1);
	} while (loopcnt--);

	*val = rdback;

	return BCME_OK;
}
#endif /* PCI_EXP_LNKCTL2_TLS_8_0GT && BCMDONGLEHOST */

bool
pcieg3_ep_check_link_quality(struct pci_dev *pdev)
{
	bool need_retrain = FALSE;
#if defined(PCI_EXP_LNKCTL2_TLS_8_0GT) && defined(BCMDONGLEHOST)
	/* exclude support from legacy linux kernels, nic drivers */
	struct pci_bus  * root_bus = pdev->bus;
	uint32 status1 = 0;
	uint32 status2 = 0;
	uint32 val = 0;
	int lane;
	int lnkwidth = get_link_width(pdev);

	/* Get the handle to the Root Bus of the PCIe device */
	while (NULL != root_bus->parent) {
	    root_bus = root_bus->parent;
	}

	/* check if MDIO regs are accesible as they are beyond 4k */
	pci_generic_config_write32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, 0x1234);
	pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, &val);

	if (val != 0x1234) {
		PCI_ERROR(("PCIe: dev %s: RC link status registers not available to driver\n",
			pci_name(pdev)));
		return FALSE;
	}
	/* clear contents */
	pci_generic_config_write32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, 0);
	pci_generic_config_read32(root_bus, 0, PCIE_RC_DL_MDIO_ADDR, 4, &val);

	for (lane = 0; lane < lnkwidth; lane++) {
		/* read link status registers */
		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1F, PCIE_RC_MMDSEL_AER);
		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1E, PCIE_RC_MMDSEL_AER_LANE_SEL|lane);
		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1F, PCIE_RC_RXPMD);

		pcieg3_ep_rc_mdio_rd_cmd(pdev, root_bus, PCIE_RC_RXPMD_STS1_REG, &val);
		status1 = (val & PCIE_RC_RXPMD_STS1_MASK) >> PCIE_RC_RXPMD_STS1_SHIFT;

		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1F, PCIE_RC_MMDSEL_AER);
		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1E, PCIE_RC_MMDSEL_AER_LANE_SEL|lane);
		pcieg3_ep_rc_mdio_wr_cmd(pdev, root_bus, 0x1F, PCIE_RC_RXPMD);

		pcieg3_ep_rc_mdio_rd_cmd(pdev, root_bus, PCIE_RC_RXPMD_STS2_REG, &val);
		status2 = (val & PCIE_RC_RXPMD_STS2_MASK) >> PCIE_RC_RXPMD_STS2_SHIFT;

		PCI_ERROR((
			"PCIe: dev %s: lane(%d) sts1(0x%x) limit(0x%x), sts2(0x%x) limit(0x%x)\n",
			pci_name(pdev), lane, status1, PCIE_RC_RXPMD_STS1_THRSHOLD,
			status2, PCIE_RC_RXPMD_STS2_THRSHOLD));

		if (status1 >= PCIE_RC_RXPMD_STS1_THRSHOLD ||
			status2 >= PCIE_RC_RXPMD_STS2_THRSHOLD) {
			need_retrain = TRUE;
		}
	}
#endif /* PCI_EXP_LNKCTL2_TLS_8_0GT && BCMDONGLEHOST */
	return !need_retrain;
}

/*
 * argument force = 0, default retrain only if gen3 link is sub-optimal
 *                = 1, force retraining, irrespective of link state
 *                = 2, leave link in gen2 after retraining
 */
bool
pcieg3_ep_tune_link_for_optimal_operation(struct pci_dev *pdev, int force)
{
	bool need_retrain = FALSE;
#if defined(PCI_EXP_LNKCTL2_TLS_8_0GT) && defined(BCMDONGLEHOST)
	/* exclude support from legacy linux kernels, nic drivers */
	struct pci_dev *root = pcieg3_ep_get_root_port(pdev);
	int loopcnt = PCIEG3_RETRAIN_ATTEMPT;
	int attempt = 1;

	do {
		need_retrain = !pcieg3_ep_check_link_quality(pdev);
		if (need_retrain || force) {
			/* force to gen2 */
			uint16 lnkctl2;

			PCI_ERROR(("PCIe: dev %s: Link retraining attempt (%d):\n",
				pci_name(pdev), attempt++));
			pcie_capability_read_word(root, PCI_EXP_LNKCTL2, &lnkctl2);
			lnkctl2 = (lnkctl2 & 0xFFF0) | PCI_EXP_LNKCTL2_TLS_5_0GT;
			pcie_capability_write_word(root, PCI_EXP_LNKCTL2, lnkctl2);
			mdelay(20);
			pcieg3_ep_retrain_link(pdev);
			/* leave it in gen2 */
			if (force == 2) {
				PCI_ERROR(("PCIe: dev %s: Link retrained and force to Gen2:\n",
					pci_name(pdev)));
				need_retrain = FALSE;
				break;
			}
			/* !force, and last attempt failed, leave link in gen2 */
			if (!force && (loopcnt == 1)) {
				PCI_ERROR(("PCIe: dev %s: Link retrain failed, forcing to Gen2:\n",
					pci_name(pdev)));
				break;
			}

			/* force equalization */
			pci_bus_write_config_dword(root->bus, 0, PCIE_RC_SEC_EXT_LINK_CONTROL3,
				LINK_CONTROL3_PERFORM_EQ);
			/* restore back to gen3 */
			lnkctl2 = (lnkctl2 & 0xFFF0) | PCI_EXP_LNKCTL2_TLS_8_0GT;
			pcie_capability_write_word(root, PCI_EXP_LNKCTL2, lnkctl2);
			mdelay(20);
			pcieg3_ep_retrain_link(pdev);
		}
	} while (need_retrain && loopcnt--);

	if (need_retrain) {
		PCI_ERROR(("PCIe: dev %s: Link sub-optimal after multiple(%d) training attempt:\n",
			pci_name(pdev), PCIEG3_RETRAIN_ATTEMPT));
	}
#endif /* PCI_EXP_LNKCTL2_TLS_8_0GT && BCMDONGLEHOST */
	return !need_retrain;
}
