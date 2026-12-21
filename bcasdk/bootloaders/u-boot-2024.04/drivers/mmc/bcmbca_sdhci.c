// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2018  Cisco Systems, Inc.
 * (C) Copyright 2019  Synamedia
 * (C) Copyright 2019  Broadcom Ltd
 *
 * Author: Farhan Ali <farhan.ali@broadcom.com>
 */

#include <dm/device.h>
#include <dm/read.h>
#include <dm/device_compat.h>
#include <malloc.h>
#include <mmc.h>
#include <sdhci.h>
#include <linux/errno.h>
#include <linux/io.h>
#include <linux/ioport.h>

/* 400KHz is max freq for card ID etc. Use that as min */
#define MIN_FREQ 400000
#define BCMBCA_SDHCI_TUNING_LOOP_COUNT	40
#define BCMBCA_MMC_BOOT_MAIN_CTL	0
#define BCMBCA_MMC_BOOT_STATUS		0x4
#define BCMBCA_MMC_BOOT_MODE_MASK	1

struct sdhci_bcmbca_plat {
	struct mmc_config cfg;
	struct mmc mmc;
};

/*
 * Standard SDHCI hardware-assisted tuning (SDHCI spec 3.7.1).
 * Sets EXEC_TUNING in HOST_CONTROL2, sends up to 40 CMD21 tuning blocks, and
 * lets the host controller's built-in tap selector converge on the optimal
 * sampling phase. The controller clears EXEC_TUNING and sets TUNED_CLK when
 * it finds a valid window.
 *
 * Without this, HS200 at 200 MHz runs on the power-on default tap, which is
 * marginal and could cause  DATA_CRC errors on specific data patterns mid-transfer.
 */
static int sdhci_bcmbca_execute_tuning(struct mmc *mmc, u8 opcode)
{
	struct sdhci_host *host = mmc->priv;
	u32 ctrl;
	u32 blk_size;
	int tuning_loop_counter = BCMBCA_SDHCI_TUNING_LOOP_COUNT;
	struct mmc_cmd cmd;
	int ret = 0;

	ctrl = sdhci_readw(host, SDHCI_HOST_CONTROL2);
	ctrl |= SDHCI_CTRL_EXEC_TUNING;
	sdhci_writew(host, ctrl, SDHCI_HOST_CONTROL2);

	sdhci_writel(host, SDHCI_INT_DATA_AVAIL, SDHCI_INT_ENABLE);
	sdhci_writel(host, SDHCI_INT_DATA_AVAIL, SDHCI_SIGNAL_ENABLE);

	/* HS200 8-bit bus uses a 128-byte tuning block; all others use 64 */
	blk_size = SDHCI_MAKE_BLKSZ(SDHCI_DEFAULT_BOUNDARY_ARG, 64);
	if (opcode == MMC_CMD_SEND_TUNING_BLOCK_HS200 && mmc->bus_width == 8)
		blk_size = SDHCI_MAKE_BLKSZ(SDHCI_DEFAULT_BOUNDARY_ARG, 128);

	sdhci_writew(host, blk_size, SDHCI_BLOCK_SIZE);
	sdhci_writew(host, 1, SDHCI_BLOCK_COUNT);
	sdhci_writew(host, SDHCI_TRNS_READ, SDHCI_TRANSFER_MODE);

	cmd.cmdidx = opcode;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = 0;

	do {
		ret = mmc_send_cmd(mmc, &cmd, NULL);
		ctrl = sdhci_readw(host, SDHCI_HOST_CONTROL2);
		if (ret || tuning_loop_counter-- == 0)
			break;
	} while (ctrl & SDHCI_CTRL_EXEC_TUNING);

	if (ret || tuning_loop_counter < 0 || !(ctrl & SDHCI_CTRL_TUNED_CLK)) {
		if (!ret)
			ret = -EIO;
		ctrl &= ~(SDHCI_CTRL_TUNED_CLK | SDHCI_CTRL_EXEC_TUNING);
		sdhci_writew(host, ctrl, SDHCI_HOST_CONTROL2);
		pr_err("%s: HS200 tuning failed: %d\n", __func__, ret);
	} else {
		pr_debug("%s: HS200 tuning passed\n", __func__);
	}

	/* Restore normal interrupt mask */
	sdhci_writel(host, SDHCI_INT_DATA_MASK | SDHCI_INT_CMD_MASK,
		     SDHCI_INT_ENABLE);
	sdhci_writel(host, 0x0, SDHCI_SIGNAL_ENABLE);

	return ret;
}

static const struct sdhci_ops bcmbca_sdhci_ops = {
	.set_control_reg	= sdhci_set_control_reg,
	.platform_execute_tuning = sdhci_bcmbca_execute_tuning,
};

static int sdhci_bcmbca_bind(struct udevice *dev)
{
	struct sdhci_bcmbca_plat *plat = dev_get_plat(dev);

	return sdhci_bind(dev, &plat->mmc, &plat->cfg);
}

static int sdhci_bcmbca_probe(struct udevice *dev)
{
	struct mmc_uclass_priv *upriv = dev_get_uclass_priv(dev);
	struct sdhci_bcmbca_plat *plat = dev_get_plat(dev);
	struct sdhci_host *host = dev_get_priv(dev);
	struct resource res;
	void * boot_regs;
	int ret;

	host->name = dev->name;
	host->ops = &bcmbca_sdhci_ops;

	upriv->mmc = &plat->mmc;
	host->mmc = &plat->mmc;
	host->mmc->priv = host;
	host->mmc->dev = dev;

	/* Get sdhci controller base address */
	ret = dev_read_resource_byname(dev, "sdhci-base", &res);
	if (ret) {
		dev_err(dev, "can't get regs sdhci-base address(ret = %d)!\n", ret);
		return ret;
	}
							
	host->quirks |= SDHCI_QUIRK_WAIT_SEND_CMD;
	host->ioaddr = devm_ioremap(dev, res.start, resource_size(&res));
	if (IS_ERR(host->ioaddr))
		return PTR_ERR(host->ioaddr);

	/* Get sdhci boot controller base address */
	ret = dev_read_resource_byname(dev, "sdhci-boot", &res);
	if (ret) {
		dev_err(dev, "can't get regs sdhci-boot address(ret = %d)!\n", ret);
		return ret;
	}

	boot_regs = devm_ioremap(dev, res.start, resource_size(&res));
	if (IS_ERR(boot_regs))
		return PTR_ERR(boot_regs);

	/* Get us out of boot mode */
	while(readl(boot_regs + BCMBCA_MMC_BOOT_STATUS) & BCMBCA_MMC_BOOT_MODE_MASK)
	{
		writel(0, boot_regs + BCMBCA_MMC_BOOT_MAIN_CTL);
	}

	ret = mmc_of_parse(dev, &plat->cfg);
	if (ret)
		return ret;

	/* Use default max frequency from caps register */
	ret = sdhci_setup_cfg(&plat->cfg, host,
			      0,
			      MIN_FREQ);
	if (ret)
		return ret;

	return sdhci_probe(dev);
}

static const struct udevice_id sdhci_bcmbca_match[] = {
	{ .compatible = "brcm,bcm63xx-sdhci" },
	{ .compatible = "brcm,sdhci-bcmbca" },
	{ .compatible = "brcm,sdhci-bcm63138" },
	{ }
};

U_BOOT_DRIVER(sdhci_bcmbca) = {
	.name = "sdhci-bcmbca",
	.id = UCLASS_MMC,
	.of_match = sdhci_bcmbca_match,
	.ops = &sdhci_ops,
	.bind = sdhci_bcmbca_bind,
	.probe = sdhci_bcmbca_probe,
	.priv_auto = sizeof(struct sdhci_host),
	.plat_auto = sizeof(struct sdhci_bcmbca_plat),
};
