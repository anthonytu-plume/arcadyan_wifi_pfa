#if defined(CONFIG_BCM_KF_EMMC)
/**************************************************************
 * sdhci-bcmbca.c Support for SDHCI on Broadcom DSL/PON CPE SoC's
 *
 * Author: Farhan Ali <fali@broadcom.com>
 * Based on sdhci-brcmstb.c
 *
 * Copyright (c) 2014 Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2014:DUAL/GPL:standard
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
 ************************************************************/
#include <linux/err.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/mmc/host.h>
#include <linux/module.h>
#include <linux/mmc/mmc.h>
#include <linux/delay.h>
#if defined(CONFIG_BCM_KF_MMC_DIRECT)
#include <linux/iopoll.h>
#endif
#include <flash_api.h>
#include <pmc/pmc_sdhci.h>
#if defined(CONFIG_BCM_BCA_EXTINTR)
#include <bcm_bca_extintr.h>
#else
#include <linux/mmc/slot-gpio.h>
#endif
#include <board_dt.h>

#include "sdhci.h"
#include "sdhci-pltfm.h"
#include "sdhci-cqhci.h"
#include "cqhci.h"
#include "bcm_strap_drv.h"

/* Default controller version */
#define SDHCI_BCMBCA_CTRL_VERSION_4_51			0x451
#define SDHCI_BCMBCA_CTRL_VERSION_5_10			0x510
#define SDHCI_BCMBCA_DFLT_CTRL_VERSION			SDHCI_BCMBCA_CTRL_VERSION_4_51

/* TOPCFG registers */
#define SDHCI_BCMBCA_TOPCFG_CAP_REG0_OFFSET		0x10
#define SDHCI_BCMBCA_TOPCFG_CAP_REG_OVERRIDE_OFFSET	0x0c
#define SDHCI_BCMBCA_TOPCFG_CAP_REG_OVERRIDE_VAL	0x01
#define SDHCI_4_51_BCMBCA_TOPCFG_SD_PIN_SEL_OFFSET	0x54
#define SDHCI_5_10_BCMBCA_TOPCFG_SD_PIN_SEL_OFFSET	0x44
#define SDHCI_BCMBCA_TOPCFG_SD_PIN_SEL_VAL		0x01
#define SDHCI_4_51_BCMBCA_TOPCFG_SD_CLOCK_DELAY_OFFSET	0x28
#define SDHCI_4_51_BCMBCA_TOPCFG_SD_CLOCK_DELAY_VAL	0x600000ff
#define SDHCI_4_51_BCMBCA_TOPCFG_OP_DLY_OFFSET		0x34
#define SDHCI_4_51_BCMBCA_TOPCFG_OP_DLY_VAL		0x80000000

/* cktap registers */
#define SDHCI_BCMBCA_TX_PAD_CLK_CKTAP_CTRL_OFFSET	0x00
#define SDHCI_BCMBCA_TX_CKTAP_CTRL_OFFSET		0x04
#define SDHCI_4_51_BCMBCA_TX_CKTAP_CTRL_VAL		0x00000089
#define SDHCI_BCMBCA_TX_CKTAP_X_CTRL_OFFSET		0x08
#define SDHCI_4_51_BCMBCA_TX_CKTAP_X_CTRL_VAL		0x00808080
#define SDHCI_5_10_BCMBCA_TX_CKTAP_X_CTRL_VAL		0x00808080
#define SDHCI_BCMBCA_RX_CKTAP_1_CTRL_OFFSET		0x14
#define SDHCI_BCMBCA_RX_CKTAP_2_CTRL_OFFSET		0x18
#define SDHCI_BCMBCA_RX_CKTAP_X_CTRL_OFFSET		0x1C

/* eMMC boot registers */
#define SDHCI_BCMBCA_BOOT_MAIN_CTL_OFFSET		0x00
#define SDHCI_BCMBCA_BOOT_EMMC_BOOT_ENABLE_VAL		0x01
#define SDHCI_BCMBCA_BOOT_STATUS_OFFSET		0x04
#define SDHCI_BCMBCA_BOOT_EMMC_BOOT_MODE_MASK		0x01

/* AHBSS registers */
#define SDHCI_BCMBCA_AHBSS_CTRL_CFG_OFFSET			0x00
#define SDHCI_BCMBCA_AHBSS_CTRL_FORCE_EMMC_BOOTSTRAP_VAL	0x01

/* CQ registers */
#define SDHCI_BCMBCA_CQE_BASE_ADDR			0x200

/* Private flags */
#define SDHCI_BCMBCA_PRIV_FLAGS_HAS_CQE		BIT(0)

/* Driver controls */
#define SDHCI_BCMBCA_FORCE_LOW_PERFORMANCE	0
#define SDHCI_BCMBCA_FAKE_TRIGGER_NATIVE_CD	0
#if defined(CONFIG_BCM96858)
#define SDHCI_BCMBCA_FORCE_PIO_MODE		1
#else
#define SDHCI_BCMBCA_FORCE_PIO_MODE		0
#endif

#define SDHCI_BCMBCA_COMMAND_TIMEOUT_MS		(100)
#define SDHCI_BCMBCA_BUSY_TIMEOUT_MS		(100)

int card_irq = -1;

unsigned int emmc_ctrl_version = SDHCI_BCMBCA_DFLT_CTRL_VERSION;

static void sdhci_bcmbca_reset(struct sdhci_host *host, u8 mask)
{
	u16 clk = 0;

	if (!(mask & SDHCI_RESET_ALL)) {
		/* Workaround for clk gated CMD/DAT resets in 5.1 controller. Internal
		 * Clk enable must be set for reset logic to clear reset bits
		 */
		clk = sdhci_readw(host, SDHCI_CLOCK_CONTROL);
		if (!(clk & SDHCI_CLOCK_INT_EN))
			sdhci_writew(host, clk|SDHCI_CLOCK_INT_EN, SDHCI_CLOCK_CONTROL);
	}

	/* Initiate reset */
	sdhci_reset(host, mask);

	if (!(mask & SDHCI_RESET_ALL)) {
		/* Restore clock settings if overridden and not doing a total core reset */
		if (!(clk & SDHCI_CLOCK_INT_EN))
			sdhci_writew(host, clk, SDHCI_CLOCK_CONTROL);
	}
}

#if defined(CONFIG_MMC_CQHCI)
static void sdhci_bcmbca_dumpregs(struct mmc_host *mmc)
{
	sdhci_dumpregs(mmc_priv(mmc));
}

static void sdhci_bcmbca_cqe_enable(struct mmc_host *mmc)
{
	struct sdhci_host *host = mmc_priv(mmc);

	/* Explicit data line reset needed for CQE init to succeed */
	sdhci_bcmbca_reset(host, SDHCI_RESET_DATA);
	sdhci_cqe_enable(mmc);
}

static const struct cqhci_host_ops sdhci_bcmbca_cqhci_ops = {
	.enable   = sdhci_bcmbca_cqe_enable,
	.disable  = sdhci_cqe_disable,
	.dumpregs = sdhci_bcmbca_dumpregs,
};

static u32 sdhci_bcmbca_cqhci_irq(struct sdhci_host *host, u32 intmask)
{
	int cmd_error = 0;
	int data_error = 0;

	if (!sdhci_cqe_irq(host, intmask, &cmd_error, &data_error))
		return intmask;

	cqhci_irq(host->mmc, intmask, cmd_error, data_error);

	return 0;
}

static int sdhci_bcmbca_cqhci_add_host(struct sdhci_host *host, u32 priv_flags)
{
	struct cqhci_host *cq_host;
	bool dma64;
	int ret;

	host->mmc->caps2 |= MMC_CAP2_CQE | MMC_CAP2_CQE_DCMD;
	ret = sdhci_setup_host(host);
	if (ret) {
		dev_err(mmc_dev(host->mmc), "CQE: sdhci_setup_host failed (%d)\n", ret);
		return ret;
	}
	cq_host = devm_kzalloc(mmc_dev(host->mmc),
			       sizeof(*cq_host), GFP_KERNEL);
	if (!cq_host) {
		ret = -ENOMEM;
		goto cleanup;
	}
	cq_host->mmio = host->ioaddr + SDHCI_BCMBCA_CQE_BASE_ADDR;
	cq_host->ops = &sdhci_bcmbca_cqhci_ops;
	dma64 = host->flags & SDHCI_USE_64_BIT_DMA;
	if (dma64)
		cq_host->caps |= CQHCI_TASK_DESC_SZ_128;

	ret = cqhci_init(cq_host, host->mmc, dma64);
	if (ret) {
		dev_err(mmc_dev(host->mmc), "CQE: cqhci_init failed (%d)\n", ret);
		goto cleanup;
	}

	ret = __sdhci_add_host(host);
	if (ret) {
		dev_err(mmc_dev(host->mmc), "CQE: __sdhci_add_host failed (%d)\n", ret);
		goto cleanup;
	}
	return 0;

cleanup:
	sdhci_cleanup_host(host);
	return ret;
}
#endif

static const struct sdhci_ops sdhci_bcmbca_ops = {
	.set_clock = sdhci_set_clock,
	.set_bus_width = sdhci_set_bus_width,
	.reset = sdhci_bcmbca_reset,
	.set_uhs_signaling = sdhci_set_uhs_signaling,
#if defined(CONFIG_MMC_CQHCI) && !SDHCI_BCMBCA_FORCE_PIO_MODE
	.irq = sdhci_bcmbca_cqhci_irq,
#endif
};

static int sdhci_bcmbca_add_host(struct sdhci_host *host, u32 priv_flags)
{
#if defined(CONFIG_MMC_CQHCI)
	if (priv_flags & SDHCI_BCMBCA_PRIV_FLAGS_HAS_CQE)
		return sdhci_bcmbca_cqhci_add_host(host, priv_flags);
#endif
	return sdhci_add_host(host);
}

#if defined(CONFIG_BCM_KF_MMC_DIRECT)
#define SDHCI_PANIC_MIN_POLL_COUNT	300

static bool sdhci_bcmbca_check_completion(struct mmc_host *host,
					  struct mmc_request *mrq,
					  uint poll_count)
{
	struct sdhci_host *sdhci_host = mmc_priv(host);
	u32 int_status;
	u32 present_state;

	int_status = readl(sdhci_host->ioaddr + SDHCI_INT_STATUS);

	if (mrq->cmd && !mrq->cmd->error && (int_status & SDHCI_INT_RESPONSE))
		writel(SDHCI_INT_RESPONSE, sdhci_host->ioaddr + SDHCI_INT_STATUS);

	if (mrq->data && !mrq->data->error && (int_status & SDHCI_INT_DATA_END))
		writel(SDHCI_INT_DATA_END, sdhci_host->ioaddr + SDHCI_INT_STATUS);

	if (int_status & SDHCI_INT_ERROR) {
		pr_emerg("MMC pstore: SDHCI error interrupt: 0x%08x\n", int_status);
		writel(int_status & SDHCI_INT_ALL_MASK, sdhci_host->ioaddr + SDHCI_INT_STATUS);
	}


	if (poll_count >= SDHCI_PANIC_MIN_POLL_COUNT) {
		present_state = readl(sdhci_host->ioaddr + SDHCI_PRESENT_STATE);
		if (!(present_state & SDHCI_DATA_INHIBIT))
			return true;
	}

	return false;
}

static int sdhci_bcmbca_poll_card_ready(struct mmc_host *host, int timeout_ms)
{
	struct sdhci_host *sdhci_host = mmc_priv(host);
	u32 state;

	return readl_poll_timeout_atomic(sdhci_host->ioaddr + SDHCI_PRESENT_STATE,
					 state, state & SDHCI_DATA_0_LVL_MASK,
					 USEC_PER_MSEC,
					 timeout_ms * USEC_PER_MSEC);
}

#if defined(CONFIG_MMC_CQHCI) && !defined(SDHCI_BCMBCA_FORCE_PIO_MODE)
static int sdhci_bcmbca_panic_send_cmd(struct sdhci_host *host, struct mmc_command *cmd)
{
	struct mmc_request mrq = { .cmd = cmd };
	u32 int_status;
	int ret = 0;

	if (WARN_ON(cmd->data || mmc_cmd_type(cmd) == MMC_CMD_ADTC ||
		    (cmd->flags & MMC_RSP_136)))
		return -EINVAL;

	cmd->mrq = &mrq;

	ret = sdhci_request_atomic(host->mmc, &mrq);
	if (ret < 0) {
		cmd->error = ret;
		return ret;
	}

	ret = readl_poll_timeout_atomic(host->ioaddr + SDHCI_INT_STATUS, int_status,
					int_status & (SDHCI_INT_RESPONSE | SDHCI_INT_ERROR),
					10, SDHCI_BCMBCA_COMMAND_TIMEOUT_MS * USEC_PER_MSEC);

	writel(int_status, host->ioaddr + SDHCI_INT_STATUS);
	host->cmd = NULL;
	host->data_cmd = NULL;

	if (ret < 0) {
		dev_err(mmc_dev(host->mmc), "%s: cmd=%d: timeout waiting for irq\n",
			__func__, cmd->opcode);
		sdhci_bcmbca_reset(host, SDHCI_RESET_CMD);
		cmd->error = ret;
		goto fail;
	}

	if (int_status & SDHCI_INT_ERROR) {
		if (int_status & SDHCI_INT_TIMEOUT)
			cmd->error = -ETIMEDOUT;
		else if (int_status & (SDHCI_INT_CRC | SDHCI_INT_END_BIT | SDHCI_INT_INDEX))
			cmd->error = -EILSEQ;
		else
			cmd->error = -EIO;
		dev_err(mmc_dev(host->mmc), "%s: cmd=%d: int=0x%08x, err=%d\n",
			__func__, cmd->opcode, int_status, cmd->error);
		goto fail;
	}

	cmd->error = 0;
	if (cmd->flags & MMC_RSP_PRESENT)
		cmd->resp[0] = sdhci_readl(host, SDHCI_RESPONSE);

	if (cmd->flags & MMC_RSP_BUSY) {
		uint timeout = cmd->busy_timeout ? cmd->busy_timeout : SDHCI_BCMBCA_BUSY_TIMEOUT_MS;

		ret = sdhci_bcmbca_poll_card_ready(host->mmc, timeout);
		if (ret < 0) {
			dev_err(mmc_dev(host->mmc), "%s: cmd=%d: card busy timeout\n",
				__func__, cmd->opcode);
			cmd->error = ret;
			goto fail;
		}
	}
	return 0;
fail:
	sdhci_bcmbca_reset(host, SDHCI_RESET_CMD);
	return cmd->error;
}

static void sdhci_bcmbca_cqe_shutdown(struct sdhci_host *sdhci_host)
{
	struct mmc_host *host = sdhci_host->mmc;
	struct cqhci_host *cq_host = host->cqe_private;

	/* tear down CQHCI if active */
	if (cq_host && cq_host->activated) {
		u32 reg;

		cqhci_writel(cq_host, CQHCI_HALT | CQHCI_CLEAR_ALL_TASKS, CQHCI_CTL);

		reg = cqhci_readl(cq_host, CQHCI_CFG);
		reg &= ~CQHCI_ENABLE;
		cqhci_writel(cq_host, reg, CQHCI_CFG);

		sdhci_cqe_disable(host, true);
		cq_host->activated = false;
		host->cqe_on = false;

		/* Acknowledge any pending CQHCI interrupts */
		cqhci_writel(cq_host, cqhci_readl(cq_host, CQHCI_IS), CQHCI_IS);
	}

	/* disable CMDQ on card if enabled */
	if (host->card && mmc_card_mmc(host->card) && host->card->ext_csd.cmdq_en) {
		struct mmc_command cmd = {
			.opcode = MMC_SWITCH,
			.arg = (MMC_SWITCH_MODE_WRITE_BYTE << 24) |
			      (EXT_CSD_CMDQ_MODE_EN << 16) |
			      (0 << 8) |
			      EXT_CSD_CMD_SET_NORMAL,
			.flags = MMC_RSP_R1B | MMC_CMD_AC,
		};
		if (!sdhci_bcmbca_panic_send_cmd(sdhci_host, &cmd))
			host->card->ext_csd.cmdq_en = false;
		else
			dev_err(mmc_dev(host), "Failed to disable CMDQ on card in panic\n");
	}
}
#else
static inline void sdhci_bcmbca_cqe_shutdown(struct sdhci_host *sdhci_host) {}
#endif /* CONFIG_MMC_CQHCI && !SDHCI_BCMBCA_FORCE_PIO_MODE */

static void sdhci_bcmbca_clear_state(struct mmc_host *host)
{
	struct sdhci_host *sdhci_host = mmc_priv(host);
	unsigned long flags;

	sdhci_bcmbca_cqe_shutdown(sdhci_host);

	spin_lock_irqsave(&sdhci_host->lock, flags);
	sdhci_host->data = NULL;
	sdhci_host->cmd = NULL;
	sdhci_host->data_cmd = NULL;
	sdhci_host->mrqs_done[0] = NULL;
	sdhci_host->mrqs_done[1] = NULL;
	spin_unlock_irqrestore(&sdhci_host->lock, flags);
}

static const struct mmc_panic_ops sdhci_bcmbca_panic_ops = {
	.check_completion = sdhci_bcmbca_check_completion,
	.clear_state = sdhci_bcmbca_clear_state,
	.poll_card_ready = sdhci_bcmbca_poll_card_ready,
};
#endif /* CONFIG_BCM_KF_MMC_DIRECT */

static struct sdhci_pltfm_data sdhci_bcmbca_pdata = {
	/* Quirks and ops defined here will be passed to sdhci_host structure */
	.ops = &sdhci_bcmbca_ops,
	.quirks = 0
#if SDHCI_BCMBCA_FORCE_PIO_MODE
	| SDHCI_QUIRK_BROKEN_ADMA
	| SDHCI_QUIRK_BROKEN_DMA
#endif
#if SDHCI_BCMBCA_FORCE_LOW_PERFORMANCE
	| SDHCI_QUIRK_FORCE_1_BIT_DATA
	| SDHCI_QUIRK_BROKEN_ADMA
	| SDHCI_QUIRK_NO_MULTIBLOCK
#endif
	,
	.quirks2 = 0
	| SDHCI_QUIRK2_STOP_WITH_TC
#if SDHCI_BCMBCA_FORCE_LOW_PERFORMANCE
	| SDHCI_QUIRK2_NO_1_8_V
	| SDHCI_QUIRK2_BROKEN_DDR50
#endif
	,
};

static const struct of_device_id sdhci_bcmbca_of_match[] = {
	{ .compatible = "brcm,sdhci-bcm63138"}, /* JEDEC 4.51 support */
	{ .compatible = "brcm,sdhci-bcm6813"},  /* JEDEC 4.51 and HS200 support */
	{ .compatible = "brcm,sdhci-bcm6766"},  /* JEDEC 5.1 support */
	{}
};
MODULE_DEVICE_TABLE(of, sdhci_bcmbca_of_match);

#if SDHCI_BCMBCA_FAKE_TRIGGER_NATIVE_CD
static int sdhci_bcmbca_trigger_native_card_detection_int(void)
{
	/* Placeholder to fake-trigger native card detection interrupt - if required */
	return 0;
}
#endif

static irqreturn_t sdhci_bcmbca_card_detection_isr(int irq, void *dev_id)
{
	/* Schedule a card detection after a debounce timeout */
	struct mmc_host *host = dev_id;

#if SDHCI_BCMBCA_FAKE_TRIGGER_NATIVE_CD
	sdhci_bcmbca_trigger_native_card_detection_int();
#else
	host->trigger_card_event = true;
	mmc_detect_change(host, msecs_to_jiffies(200));
#endif
#if defined(CONFIG_BCM_BCA_EXTINTR)
	bcm_bca_extintr_clear(irq);
#endif
	return IRQ_HANDLED;
}

static int sdhci_bcmbca_switch_baseclk_src(int set_pll)
{
	int clk_sel = 0;
	void __iomem *periph_ctrl;
	uint32_t sdio_emmc_clk_sel_mask;
	int ret = -ENXIO;

	if (!bcm_misc_io_get_prop32("sdio-emmc-clk-sel-mask",
				    &sdio_emmc_clk_sel_mask)) {
		periph_ctrl = bcm_misc_io_get_reg("misc-periph-int-ctrl");
		if (periph_ctrl) {
			if (set_pll)
				writel(readl(periph_ctrl) | sdio_emmc_clk_sel_mask, periph_ctrl);
			else
				writel(readl(periph_ctrl) & ~sdio_emmc_clk_sel_mask, periph_ctrl);

			bcm_unmap_ioreg(periph_ctrl);
			ret = 0;
		}
	}

	return clk_sel;
}

static int sdhci_bcmbca_set_cktap_dly(void __iomem *top_cfg_base, void __iomem *cktap_ctrl_base)
{
	int ret = 0;

	switch (emmc_ctrl_version) {
	case SDHCI_BCMBCA_CTRL_VERSION_4_51:
		writel(SDHCI_4_51_BCMBCA_TOPCFG_SD_CLOCK_DELAY_VAL, top_cfg_base
			+ SDHCI_4_51_BCMBCA_TOPCFG_SD_CLOCK_DELAY_OFFSET);

		writel(SDHCI_4_51_BCMBCA_TX_CKTAP_X_CTRL_VAL, cktap_ctrl_base
			+ SDHCI_BCMBCA_TX_CKTAP_X_CTRL_OFFSET);

		writel(SDHCI_4_51_BCMBCA_TX_CKTAP_CTRL_VAL, cktap_ctrl_base
			+ SDHCI_BCMBCA_TX_CKTAP_CTRL_OFFSET);

		writel(SDHCI_4_51_BCMBCA_TOPCFG_OP_DLY_VAL, top_cfg_base
			+ SDHCI_4_51_BCMBCA_TOPCFG_OP_DLY_OFFSET);
		break;

	case SDHCI_BCMBCA_CTRL_VERSION_5_10:
		writel(SDHCI_5_10_BCMBCA_TX_CKTAP_X_CTRL_VAL, cktap_ctrl_base
			+ SDHCI_BCMBCA_TX_CKTAP_X_CTRL_OFFSET);
		break;

	default:
		ret = -ENXIO;
		break;
	}
	return ret;
}

static int sdhci_bcmbca_set_baseclk(struct platform_device *pdev, unsigned int req_sdhci_baseclk)
{
	int ret = -1;
	unsigned int tmp, i, pll_baseclk_mhz, num_freqs;
	uint64_t req_sdhci_baseclk_mhz;
	struct device *dev = &pdev->dev;
	struct device_node *node = dev->of_node;

	if (of_property_read_u32(node, "brcm,sdhci-pll-baseclk-mhz", &pll_baseclk_mhz)) {
		dev_err(&pdev->dev, "Cannot retrieve pll baseclk frequency!\n");
		return ret;
	}

	/* Determine size of valid o/p freq array */
	if (!of_get_property(node, "brcm,sdhci-pll-valid-op-mhz", &tmp)) {
		dev_err(&pdev->dev, "Cannot retrieve pll o/p frequencies!\n");
		return ret;
	}

	num_freqs = tmp / (sizeof(uint32_t));
	req_sdhci_baseclk_mhz = req_sdhci_baseclk;
	do_div(req_sdhci_baseclk_mhz, 1000000);

	for (i = 0; i < num_freqs; i++) {
		if (of_property_read_u32_index(node, "brcm,sdhci-pll-valid-op-mhz", i, &tmp)) {
			dev_err(&pdev->dev, "Cannot retrieve pll o/p freq[%d]!\n", i);
			return ret;
		}

		if (tmp == req_sdhci_baseclk_mhz) {
			/* Matched supported frequency */
			ret = pmc_sdhci_set_base_clk(pll_baseclk_mhz,
				(unsigned int)req_sdhci_baseclk_mhz);
			break;
		}
	}
	return ret;
}

static int sdhci_bcmbca_setup_baseclk(struct platform_device *pdev, void __iomem *top_cfg_base)
{
	struct sdhci_host *host = platform_get_drvdata(pdev);
	struct sdhci_pltfm_host *pltfm_host = sdhci_priv(host);
	unsigned int sdhci_base_clk_freq;
	void __iomem *cktap_ctrl_base;

	pltfm_host = sdhci_priv(host);

	/* read capabilities registers */
	sdhci_read_caps(host);
	host->read_caps = false;

	/* determing max base clock frequency */
	sdhci_base_clk_freq = (host->caps & SDHCI_CLOCK_V3_BASE_MASK)
			>> SDHCI_CLOCK_BASE_SHIFT;
	sdhci_base_clk_freq *= 1000000;

	dev_info(&pdev->dev, "Req. sdhci base 'clock-frequency' %uMhz, Current sdhci_base_clk_freq %uMhz\n",
		pltfm_host->clock, sdhci_base_clk_freq);

	/* If requested clock is greater than max clock, update base_clock */
	if (pltfm_host->clock != (sdhci_base_clk_freq)) {
		/* Enable new sdhci base clock pll */
		if (sdhci_bcmbca_set_baseclk(pdev, pltfm_host->clock)) {
			dev_err(&pdev->dev, "Cannot set platform clock frequency, using defaults!\n");
			return -EINVAL;
		}

		/* Set cktap and delay settings if needed */
		cktap_ctrl_base = bcm_misc_io_get_reg("misc-emmc-cktap-ctrl");
		if (cktap_ctrl_base) {
			if (sdhci_bcmbca_set_cktap_dly(top_cfg_base, cktap_ctrl_base)) {
				dev_err(&pdev->dev, "Cannot set cktap and dly, using defaults!\n");
				return -EINVAL;
			}
		}
		bcm_unmap_ioreg(cktap_ctrl_base);

		/* Switch baseclock source to pll */
		if (sdhci_bcmbca_switch_baseclk_src(1)) {
			dev_err(&pdev->dev, "Cannot switch baseclock source, using defaults!\n");
			return -EINVAL;
		}

		/* Option 1: override baseclock in override register */
		/* Write new base clock frequency */
		host->caps &= ~(SDHCI_CLOCK_V3_BASE_MASK);
		host->caps |= (pltfm_host->clock / 1000000)
			<< SDHCI_CLOCK_BASE_SHIFT;
		writel(host->caps, top_cfg_base
			+ SDHCI_BCMBCA_TOPCFG_CAP_REG0_OFFSET);

		/* enable capability override */
		writel(SDHCI_BCMBCA_TOPCFG_CAP_REG_OVERRIDE_VAL, top_cfg_base
			+ SDHCI_BCMBCA_TOPCFG_CAP_REG_OVERRIDE_OFFSET);

		/* Indicate presets are not valid anymore */
		host->quirks2 |= SDHCI_QUIRK2_PRESET_VALUE_BROKEN;
	}

	/* clear caps read flag */
	return 0;
}

#if defined(CONFIG_BCM_BCA_EXTINTR)
static int sdhci_bcmbca_init_card_detection_irq(struct device *dev,
						struct device_node *np,
						struct mmc_host *host)
{
	if (of_find_property(np, "card_detect", NULL))

		card_irq = bcm_bca_extintr_request(dev, np, "card_detect",
					sdhci_bcmbca_card_detection_isr,
					(void *)host, "SD card detection", NULL);
	return 0;
}
#endif

#if defined(CONFIG_BCM_KF_MMC_OOPS)
static void bcmbca_sdhci_request(struct mmc_host *mmc, struct mmc_request *mrq)
{
	struct sdhci_host *host = mmc_priv(mmc);

	/* Send the request */
	sdhci_request(mmc, mrq);

	/* The oops_mmc panic write sends a set block count (SBC) cmd followed by a write cmd
	 * with the SBC command having special args to disable eMMC write cacheing. We depend on
	 * AUTOCMD23 feature for the hw to send the SBC first and then automatically follow with
	 * write cmd without waiting for an IRQ to indicate SBC completion.
	 *
	 * Without AUTOCMD23, the SBC will be sent and the system will wait for IRQ for it to be
	 * done, and because we are in panic with IRQs being disabled, it will never send the
	 * actual WRITE. Since the SBC command and the write command are part of the same request
	 * (mrq), we can work around our issue by sending the mrq twice, the first time only the
	 * SBC part gets sent, the second time the WRITE command will be sent.
	 */

	/* Detect a panic write */
	if (oops_in_progress && mrq->cap_cmd_during_tfr) {
		if (mrq->sbc && mrq->data && mrq->cmd->opcode == MMC_WRITE_MULTIPLE_BLOCK) {
			/* Special handling for NO AUTOCMD23 support */
			if (!(host->flags & SDHCI_AUTO_CMD23)) {
				/* Clear pending commands & commands in progress */
				host->cmd = NULL;
				host->data_cmd = NULL;
				host->deferred_cmd = NULL;

				/* Remove SBC */
				mrq->sbc = NULL;

				/* Send the request after short delay */
				mdelay(1);
				sdhci_request_atomic(mmc, mrq);
			}

			/* Clear pending commands & commands in progress. This is needed for all
			 * panic writes which require multiple write commands
			 */
			host->cmd = NULL;
			host->data = NULL;
			host->data_cmd = NULL;
			host->deferred_cmd = NULL;
		}
	}
}
#endif

static int sdhci_bcmbca_probe(struct platform_device *pdev)
{
	int res = 0;
	struct sdhci_host *host;
	struct sdhci_pltfm_host *pltfm_host;
	struct device *dev = &pdev->dev;
#if defined(CONFIG_BCM_BCA_EXTINTR)
	struct device_node *np = dev->of_node;
#endif
	void __iomem *reg_base;
	void __iomem *reg_top_cfg_base;
	struct resource *res1;
	u32 reg_val = 0;
	u32 priv_flags = 0;

	/* Force straps to enable emmc signals - must prevent
	 * platform device register if not using emmc
	 */
	res1 = platform_get_resource_byname(pdev, IORESOURCE_MEM, "sdhci-topcfg");
	if (!res1) {
		dev_err(dev, "Platform resource sdhci-topcfg is missing\n");
		return -EINVAL;
	}
	reg_top_cfg_base = devm_ioremap_resource(dev, res1);
	if (IS_ERR(reg_top_cfg_base)) {
		dev_err(&pdev->dev, "Ioremap failed for sdhci-topcfg\n");
		return -EINVAL;
	}

#if !defined(CONFIG_BRCM_SMC_BASED)
	/* Set interface to eMMC */
	res1 = platform_get_resource_byname(pdev, IORESOURCE_MEM, "sdhci-ahbss-ctrl");
	if (!res1) {
		dev_err(dev, "Platform resource sdhci-ahbss-ctrl is missing\n");
		return -EINVAL;
	}
	reg_base = devm_ioremap_resource(dev, res1);
	if (IS_ERR(reg_base)) {
		dev_err(dev, "Ioremap failed for sdhci-ahbss-ctrl\n");
		return -EINVAL;
	}

	reg_val = readl(reg_base + SDHCI_BCMBCA_AHBSS_CTRL_CFG_OFFSET);
	reg_val |= SDHCI_BCMBCA_AHBSS_CTRL_FORCE_EMMC_BOOTSTRAP_VAL;
	writel(reg_val, reg_base + SDHCI_BCMBCA_AHBSS_CTRL_CFG_OFFSET);
	devm_iounmap(dev, reg_base);
#endif
	/* Check if we are in normal mode, if not then force us in normal mode */
	res1 = platform_get_resource_byname(pdev, IORESOURCE_MEM, "sdhci-boot");
	if (!res1) {
		dev_err(dev, "Platform resource sdhci-boot is missing\n");
		return -EINVAL;
	}
	reg_base = devm_ioremap_resource(dev, res1);
	if (IS_ERR(reg_base)) {
		dev_err(&pdev->dev, "Ioremap failed for sdhci-boot\n");
		return -EINVAL;
	}
	reg_val = readl(reg_base + SDHCI_BCMBCA_BOOT_STATUS_OFFSET);
	while (reg_val & SDHCI_BCMBCA_BOOT_EMMC_BOOT_MODE_MASK) {
		/* Get us out of boot mode */
		reg_val = readl(reg_base + SDHCI_BCMBCA_BOOT_MAIN_CTL_OFFSET);
		reg_val &= ~SDHCI_BCMBCA_BOOT_EMMC_BOOT_ENABLE_VAL;
		writel(reg_val, reg_base + SDHCI_BCMBCA_BOOT_MAIN_CTL_OFFSET);

		/* Read status */
		reg_val = readl(reg_base + SDHCI_BCMBCA_BOOT_STATUS_OFFSET);
	}
	devm_iounmap(dev, reg_base);

	/* Force eMMC pins */
	if (emmc_ctrl_version == SDHCI_BCMBCA_CTRL_VERSION_4_51) {
		writel(SDHCI_BCMBCA_TOPCFG_SD_PIN_SEL_VAL, reg_top_cfg_base
			+ SDHCI_4_51_BCMBCA_TOPCFG_SD_PIN_SEL_OFFSET);
	} else {
		writel(SDHCI_BCMBCA_TOPCFG_SD_PIN_SEL_VAL, reg_top_cfg_base
			+ SDHCI_5_10_BCMBCA_TOPCFG_SD_PIN_SEL_OFFSET);
	}

	/* Initialize platform driver */
	host = sdhci_pltfm_init(pdev, &sdhci_bcmbca_pdata, 0);
	if (IS_ERR(host))
		return PTR_ERR(host);

	/* Check for CQE support */
#if defined(CONFIG_MMC_CQHCI)
#if !SDHCI_BCMBCA_FORCE_PIO_MODE
	if (device_property_read_bool(dev, "supports-cqe"))
		priv_flags |= SDHCI_BCMBCA_PRIV_FLAGS_HAS_CQE;
#endif
#endif

#if defined(CONFIG_BCM_KF_MMC_DIRECT)
	/*
	 * when ioaddr is set hook operations for MMC access in panic context.
	 */
	if (host->ioaddr)
		host->mmc->panic_ops = &sdhci_bcmbca_panic_ops;
#endif

	/* Get pltfm host */
	pltfm_host = sdhci_priv(host);

	/* Clear f_max and platform base clock */
	host->mmc->f_max = 0;
	pltfm_host->clock = 0;

	/* Parse mmc params from dtb */
	res = mmc_of_parse(host->mmc);
	if (res) {
		dev_err(dev, "probe: mmc_of_parse failed (%d)\n", res);
		goto err_pltfm_free;
	}

	/* Initialize card detection ext irq */
#if defined(CONFIG_BCM_BCA_EXTINTR)
	sdhci_bcmbca_init_card_detection_irq(dev, np, host->mmc);
#else
	res = mmc_gpiod_request_cd(host->mmc, "card_detect", 0, false, 0);
	if (res == 0) {
		mmc_gpiod_request_cd_irq(host->mmc);
	}
#endif
	/* Parse platform params from dtb */
	sdhci_get_of_property(pdev);

	/* Modify base clock frequency if required */
	if (pltfm_host->clock) {
		if (sdhci_bcmbca_setup_baseclk(pdev, reg_top_cfg_base))
			dev_warn(dev, "Proceeding with default clock configuration!\n");
	}

	/* Unmap top_cfg */
	devm_iounmap(dev, reg_top_cfg_base);

	/* Add host */
	res = sdhci_bcmbca_add_host(host, priv_flags);

err_pltfm_free:
#if defined(CONFIG_BCM_KF_MMC_OOPS)
	/* To support multiple writes during mmc oops and to handle AUTOCMD23 unavailability
	 * we will add some case specific sdhci request handling
	 */
	host->mmc_host_ops.request = bcmbca_sdhci_request;
#endif

	return res;
}

static void sdhci_bcmbca_remove(struct platform_device *pdev)
{

	if (card_irq > 0) {
#if defined(CONFIG_BCM_BCA_EXTINTR)
		bcm_bca_extintr_free(&pdev->dev, card_irq, 0);
#endif
	}
	sdhci_pltfm_remove(pdev);
	return;
}

static struct platform_driver sdhci_bcmbca_driver = {
	.driver		= {
		.name	= "sdhci-bcmbca",
		.owner	= THIS_MODULE,
		.of_match_table = sdhci_bcmbca_of_match,
	},
	.probe		= sdhci_bcmbca_probe,
	.remove		= sdhci_bcmbca_remove,
};

module_platform_driver(sdhci_bcmbca_driver);

MODULE_DESCRIPTION("SDHCI driver for Broadcom BCA CPE devices");
MODULE_AUTHOR("Farhan Ali <fali@broadcom.com>");
MODULE_LICENSE("GPL v2");
#endif /* CONFIG_BCM_KF_EMMC */
