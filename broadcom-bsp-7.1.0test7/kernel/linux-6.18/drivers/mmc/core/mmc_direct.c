#if defined(CONFIG_BCM_KF_MMC_DIRECT)
// SPDX-License-Identifier: GPL-2.0
/*
 * MMC direct card access functions
 *
 * Author: Arend van Spriel <arend.vanspriel@broadcom.com>
 *
 * Copyright 2025 (c) Broadcom Corporation
 */
#define pr_fmt(_fmt)	"[%s] %s: " _fmt, KBUILD_MODNAME, __func__

#include <linux/types.h>
#include <linux/delay.h>
#include <linux/blkdev.h>
#include <linux/mmc/mmc.h>
#include <linux/mmc/card.h>
#include <linux/mmc/host.h>
#include <linux/scatterlist.h>
#include <linux/iopoll.h>

#include "core.h"
#include "host.h"
#include "mmc_ops.h"

#define MMC_DIRECT_DATA_TIMEOUT_NS	2000000000U
#define MMC_DIRECT_PANIC_POLL_ITERATIONS	2000	/* ~2 seconds max */
#define MMC_DIRECT_PANIC_POLL_DELAY_US		500	/* 500us per iteration */
#define MMC_DIRECT_PANIC_MIN_POLL_COUNT		300	/* 300ms minimum wait */
#define MMC_DIRECT_PANIC_FALLBACK_CHECK_INTERVAL	50
#define MMC_DIRECT_PANIC_FALLBACK_START_COUNT	100
#define MMC_DIRECT_HARDWARE_TIMEOUT_MS		100	/* 100ms hardware timeout */
#define MMC_DIRECT_PANIC_DELAY_MS		50	/* 50ms general panic delay */

enum mmc_direct_op {
	MMC_DIRECT_READ = 0,
	MMC_DIRECT_WRITE,
	MMC_DIRECT_PANIC_WRITE,
};

struct mmc_direct_device {
	struct mmc_direct_proxy prx;
	struct mmc_card *card;
	struct mutex lock;
	ulong start_offset;
};

/**
 * mmc_panic_force_claim_host() - Force claim MMC host during panic
 *
 * @host: MMC host to claim
 *
 * Atomically claims the MMC host without waiting. In panic context,
 * background processes may be stuck, so we force claim immediately.
 */
static void mmc_panic_force_claim_host(struct mmc_host *host)
{
	unsigned long flags;

	if (!host)
		return;

	spin_lock_irqsave(&host->lock, flags);
	host->claimed = 1;
	host->claimer = &host->default_ctx;
	host->claimer->task = current;
	host->claim_cnt = 1;

	/* Clear any ongoing request */
	if (host->ongoing_mrq)
		host->ongoing_mrq = NULL;
	spin_unlock_irqrestore(&host->lock, flags);
}

/**
 * mmc_panic_check_completion() - Check if request completed in panic context
 *
 * @card: MMC card used
 * @mrq: MMC request to check
 * @poll_count: Current poll iteration count
 *
 * Returns: true if write appears to be completed, false otherwise
 */
static bool mmc_panic_check_completion(struct mmc_card *card,
				       struct mmc_request *mrq,
				       unsigned int poll_count)
{
	struct mmc_command *cmd = mrq->cmd;
	struct mmc_data *data = mrq->data;
	struct mmc_host *host = card->host;

	/*
	 * During panic, background completion tasks can't be scheduled.
	 * The actual write completes quickly, but software completion
	 * callbacks need scheduling which is disabled during panic.
	 *
	 * Strategy: Give the write enough time to complete, then assume success
	 * if no errors are reported.
	 */

	if (cmd->error || data->error || (mrq->stop && mrq->stop->error))
		return false;

	if (poll_count >= MMC_DIRECT_PANIC_MIN_POLL_COUNT) {
		if (host->ops && host->ops->card_busy) {
			bool hw_busy = host->ops->card_busy(host);

			if (!hw_busy)
				return true;
		} else {
			return true;
		}
	}

	return false;
}

/**
 * mmc_panic_poll_completion() - Poll for MMC request completion during panic
 *
 * @card: MMC card used
 * @mrq: MMC request to poll for
 *
 * During panic, interrupts are disabled so normal completion mechanisms
 * do not work. This function manually polls host controller to detect
 * completion (if supported).
 *
 * Returns: true if completed successfully, false if timed out
 */
static bool mmc_panic_poll_completion(struct mmc_card *card,
				      struct mmc_request *mrq)
{
	bool request_completed = false;
	unsigned int poll_count = 0;
	struct mmc_host *host = card->host;

	for (poll_count = 0; poll_count < MMC_DIRECT_PANIC_POLL_ITERATIONS &&
	     !request_completed; poll_count++) {
		cpu_relax();
		udelay(MMC_DIRECT_PANIC_POLL_DELAY_US);

		if (host->panic_ops && host->panic_ops->check_completion &&
		    host->panic_ops->check_completion(host, mrq, poll_count)) {
			request_completed = true;
			break;
		}

		if (mmc_is_req_done(host, mrq)) {
			request_completed = true;
			break;
		}

		/* Additional fallback check after sufficient time */
		if (poll_count > MMC_DIRECT_PANIC_FALLBACK_START_COUNT &&
		    poll_count % MMC_DIRECT_PANIC_FALLBACK_CHECK_INTERVAL == 0) {
			if (mmc_panic_check_completion(card, mrq, poll_count)) {
				request_completed = true;
				break;
			}
		}
	}

	return request_completed;
}

/**
 * mmc_panic_switch_partition() - Panic-safe partition switch using direct CMD6
 *
 * @card: MMC card used
 * @target_part: physical partition number (0 = main user area)
 *
 * Sends CMD6 (SWITCH) directly without using mmc_switch() which calls
 * sleep functions. Uses busy-wait polling instead of scheduler-based delays.
 *
 * Returns: 0 on success, negative error on failure
 */
static int mmc_panic_switch_partition(struct mmc_card *card, u8 target_part)
{
	struct mmc_command cmd = {};
	struct mmc_host *host = card->host;
	u8 part_config;
	u8 new_part_config;
	int ret;

	if (!mmc_card_mmc(card))
		return 0;

	part_config = card->ext_csd.part_config;
	new_part_config = (part_config & ~EXT_CSD_PART_CONFIG_ACC_MASK) | target_part;

	cmd.opcode = MMC_SWITCH;
	cmd.arg = (MMC_SWITCH_MODE_WRITE_BYTE << 24) |
		  (EXT_CSD_PART_CONFIG << 16) |
		  (new_part_config << 8) |
		  EXT_CSD_CMD_SET_NORMAL;
	cmd.flags = MMC_RSP_R1B | MMC_CMD_AC;

	pr_debug("Switching partition from %u to %u (config 0x%02x -> 0x%02x)\n",
		 (part_config & EXT_CSD_PART_CONFIG_ACC_MASK), target_part,
		 part_config, new_part_config);

	ret = mmc_wait_for_cmd(host, &cmd, MMC_CMD_RETRIES);
	if (ret) {
		pr_emerg("CMD6 partition switch failed: %d\n", ret);
		return ret;
	}

	if (cmd.error) {
		pr_emerg("CMD6 returned error: %d\n", cmd.error);
		return cmd.error;
	}

	/*
	 * Wait for partition switch to complete
	 * CMD6 with R1B response should keep DAT0 low while busy
	 */
	if (host->panic_ops && host->panic_ops->poll_card_ready) {
		ret = host->panic_ops->poll_card_ready(host,
						       MMC_DIRECT_HARDWARE_TIMEOUT_MS);
		if (ret) {
			pr_emerg("WARNING - Partition switch timeout after %dms\n",
				 MMC_DIRECT_HARDWARE_TIMEOUT_MS);
			/* Continue anyway - it might have completed */
		}
	} else {
		mdelay(MMC_DIRECT_PANIC_DELAY_MS);
	}

	card->ext_csd.part_config = new_part_config;

	return 0;
}

/**
 * mmc_direct_switch_to_main_partition() - assure use of main physical partition
 *
 * @card: MMC card used
 *
 * Returns: 0 on success, negative error on failure
 */
static int mmc_direct_switch_to_main_partition(struct mmc_card *card)
{
	u8 part_config;
	u8 current_part;
	u8 new_part_config;
	int ret;

	if (!mmc_card_mmc(card))
		return 0;

	part_config = card->ext_csd.part_config;
	current_part = (part_config & EXT_CSD_PART_CONFIG_ACC_MASK);
	if (current_part == 0)
		return 0;

	new_part_config = (part_config & ~EXT_CSD_PART_CONFIG_ACC_MASK);
	ret = mmc_switch(card, EXT_CSD_CMD_SET_NORMAL,
			 EXT_CSD_PART_CONFIG, new_part_config,
			 card->ext_csd.part_time);
	if (ret) {
		pr_err("Failed to switch to main partition: %d\n", ret);
		return ret;
	}

	pr_debug("Switched from partition %u to main partition\n", current_part);
	return 0;
}

/**
 * mmc_direct_rw_helper() - helper function doing the leg work
 *
 * @ddev: MMC direct access device context
 * @buf: buffer to write to or read from
 * @blksz: block size
 * @start: start block for requested operation
 * @blocks: number of blocks for requested operation
 * @op: requested operation (see @enum mmc_direct_op)
 *
 * Prepares and issues the MMC request and assures it is completed upon
 * return.
 *
 * Returns 0 on success, negative error value on failure
 */
static int mmc_direct_rw_helper(struct mmc_direct_device *ddev, char *buf,
				unsigned long blksz,  unsigned long start,
				int blocks, enum mmc_direct_op op)
{
	struct mmc_request mrq = {};
	struct mmc_command cmd = {};
	struct mmc_command sbc = {};
	struct mmc_data data = {};
	struct scatterlist sg;
	struct mmc_card *card = ddev->card;
	struct mmc_host *host;
	u32 opcode;
	u32 status;
	int ret;
	int start_ret;
	bool request_completed;
	bool use_sbc = false;
	bool write = (op != MMC_DIRECT_READ);
	bool panic = (op == MMC_DIRECT_PANIC_WRITE);

	host = card->host;

	if (write) {
		opcode = (blocks > 1) ? MMC_WRITE_MULTIPLE_BLOCK :
					MMC_WRITE_BLOCK;
		data.flags = MMC_DATA_WRITE;
	} else {
		opcode = (blocks > 1) ? MMC_READ_MULTIPLE_BLOCK :
					MMC_READ_SINGLE_BLOCK;
		data.flags = MMC_DATA_READ;
	}

	cmd.opcode = opcode;
	cmd.arg = start;
	if (!mmc_card_is_blockaddr(card))
		cmd.arg *= blksz;

	pr_debug("MMC %s request: opcode=%u, arg=%u, blocks=%u, sect_offset=%lu\n",
		 write ? "write" : "read", opcode, cmd.arg, blocks, start);

	cmd.flags = MMC_RSP_R1 | MMC_CMD_ADTC;

	/*
	 * Use CMD23 (SET_BLOCK_COUNT) instead of AUTO CMD12 for multi-block transfers.
	 * For write operations, set bit 24 (Forced Programming) to bypass eMMC cache
	 * and write directly to flash, which provides better reliability and performance
	 * during panic. This eliminates the need for explicit cache flush commands.
	 *
	 * Note: CMD23 is mandatory for eMMC 4.41+ (and optional for earlier versions),
	 * but we check MMC_CAP_CMD23 to be safe.
	 */
	if (blocks > 1 && mmc_card_mmc(card) && (host->caps & MMC_CAP_CMD23)) {
		sbc.opcode = MMC_SET_BLOCK_COUNT;
		sbc.arg = blocks;

		/* Set Forced Programming bit (bit 24) for writes to bypass cache */
		if (write)
			sbc.arg |= BIT(24);

		sbc.flags = MMC_RSP_R1 | MMC_CMD_AC;
		mrq.sbc = &sbc;
		use_sbc = true;

		pr_debug("Using CMD23: blocks=%u, forced_prog=%d\n",
			 blocks, write ? 1 : 0);
	}

	data.blksz = blksz;
	data.blocks = blocks;
	sg_init_one(&sg, buf, blocks * blksz);
	data.sg = &sg;
	data.sg_len = 1;
	mrq.cmd = &cmd;
	mrq.data = &data;

	mmc_set_data_timeout(&data, card);
	data.timeout_ns = MMC_DIRECT_DATA_TIMEOUT_NS;

	if (!panic) {
		mutex_lock(&ddev->lock);
		mmc_claim_host(host);

		/* Disable command queue engine for direct operations */
		if (card->ext_csd.cmdq_en) {
			ret = mmc_cmdq_disable(card);
			if (ret) {
				pr_err("Failed to disable CQE: %d\n", ret);
				mmc_release_host(host);
				mutex_unlock(&ddev->lock);
				return ret;
			}
			/* Mark that we need to re-enable CQE on cleanup */
			card->reenable_cmdq = true;
		}

		/*
		 * Ensure we're in the main partition (not boot/RPMB) for eMMC
		 */
		ret = mmc_direct_switch_to_main_partition(card);
		if (ret) {
			if (card->reenable_cmdq &&
			    !card->ext_csd.cmdq_en)
				mmc_cmdq_enable(card);
			mmc_release_host(host);
			mutex_unlock(&ddev->lock);
			return ret;
		}

		ret = mmc_send_status(card, &status);
		if (ret) {
			pr_info("Card status check failed: %d\n", ret);
		} else if (R1_CURRENT_STATE(status) != R1_STATE_TRAN) {
			pr_info("Card not in transfer state (status=0x%08x, state=%d)\n",
				status, R1_CURRENT_STATE(status));
		}

		/*
		 * NORMAL MODE: Use standard MMC request handling
		 */
		mmc_wait_for_req(host, &mrq);

		/* Re-enable command queue engine if it was enabled before */
		if (card->reenable_cmdq && !card->ext_csd.cmdq_en)
			mmc_cmdq_enable(card);

		mmc_release_host(host);
		mutex_unlock(&ddev->lock);
	} else {
		/*
		 * PANIC MODE: Force claim host for exclusive access during panic
		 * Background processes may be stuck/dead, so we force claim instead of waiting
		 */
		mmc_panic_force_claim_host(host);

		/*
		 * PANIC MODE: Ensure we're in the correct eMMC partition
		 * Use panic-safe partition switch that doesn't call sleep functions
		 * Must be done after claiming host but before clearing SDHCI state
		 */
		if (mmc_card_mmc(card)) {
			u8 part_config = card->ext_csd.part_config;
			u8 current_part = (part_config & EXT_CSD_PART_CONFIG_ACC_MASK);

			if (current_part != 0) {
				ret = mmc_panic_switch_partition(card, 0);
				if (ret)
					pr_emerg("Failed to switch partition: %d\n",
						 ret);
			}
		}

		if (host->panic_ops && host->panic_ops->clear_state)
			host->panic_ops->clear_state(host);

		/*
		 * PANIC MODE: Manual request handling to avoid scheduling
		 * Cannot use mmc_send_status() during panic as it may schedule
		 */
		reinit_completion(&mrq.completion);
		mrq.done = NULL;

		start_ret = mmc_start_request(host, &mrq);
		if (start_ret) {
			pr_emerg("Write failed to start: %d\n", start_ret);
			cmd.error = start_ret;
			goto panic_cleanup;
		}

		/*
		 * PANIC MODE: Manual completion polling
		 * During panic, interrupts are disabled so we need to manually drive completion
		 */
		request_completed = mmc_panic_poll_completion(card, &mrq);

		if (cmd.error || data.error || (mrq.stop && mrq.stop->error)) {
			pr_emerg("Write failed: cmd=%d, data=%d, stop=%d\n",
				 cmd.error, data.error, mrq.stop ? mrq.stop->error : 0);
		}
	}

panic_cleanup:
	ret = cmd.error;
	if (!ret)
		ret = data.error;
	if (!ret && mrq.stop)
		ret = mrq.stop->error;

	return ret;
}

/**
 * mmc_panic_write() - write operation in panic context
 *
 * @proxy: proxy used
 * @buf: buffer containing data to write
 * @blksz: block size
 * @start: block position to start writing
 * @num_blocks: number of blocks to write
 */
int mmc_panic_write(struct mmc_direct_proxy *proxy, const char *buf,
		    unsigned long blksz, unsigned long start, int num_blocks)
{
	void *tmp = (void *)buf;
	struct mmc_direct_device *ddev;
	struct mmc_host *host;
	atomic_t oops_thread_lock_abort;
	static int host_claimed;
	int ret;

	ddev = container_of(proxy, struct mmc_direct_device, prx);
	host = ddev->card->host;

	/* If host has been claimed by anyone, we want to skip the lock aqcuiring
	 * code when claiming the host. This avoids a deadlock if the host was claimed
	 * by a process which crashed and we end up calling schedule to wait for it
	 */
	if (!host_claimed) {
		atomic_set(&oops_thread_lock_abort, host->claimed);
		__mmc_claim_host(host, NULL, &oops_thread_lock_abort);
		host_claimed = 1;
	}

	ret = mmc_direct_rw_helper(ddev, tmp, blksz, ddev->start_offset + start,
				   num_blocks, MMC_DIRECT_PANIC_WRITE);

	/* running in panic context so no need to release the host */
	return ret;
}
EXPORT_SYMBOL(mmc_panic_write);

/**
 * mmc_direct_read() - read operation in thread context
 *
 * @proxy: proxy used
 * @buf: buffer to hold data read
 * @blksz: block size
 * @start: block position to start reading
 * @num_blocks: number of blocks to read
 */
int mmc_direct_read(struct mmc_direct_proxy *proxy, char *buf,
		    unsigned long blksz, unsigned long start, int num_blocks)
{
	struct mmc_direct_device *ddev;
	struct mmc_host *host;
	int ret, skip_release;

	ddev = container_of(proxy, struct mmc_direct_device, prx);
	host = ddev->card->host;

	skip_release = __mmc_claim_host(host, NULL, NULL);

	ret = mmc_direct_rw_helper(ddev, buf, blksz, ddev->start_offset + start,
				   num_blocks, MMC_DIRECT_READ);
	if (!skip_release)
		mmc_release_host(host);
	return ret;
}
EXPORT_SYMBOL(mmc_direct_read);

/**
 * mmc_direct_write() - write operation in thread context
 *
 * @proxy: proxy used
 * @buf: buffer containing data to write
 * @blksz: block size
 * @start: block position to start writing
 * @num_blocks: number of blocks to write
 */
int mmc_direct_write(struct mmc_direct_proxy *proxy, const char *buf,
		     unsigned long blksz, unsigned long start, int num_blocks)
{
	void *tmp = (void *)buf;
	struct mmc_direct_device *ddev;
	struct mmc_host *host;
	int ret, skip_release;

	ddev = container_of(proxy, struct mmc_direct_device, prx);
	host = ddev->card->host;

	skip_release = __mmc_claim_host(host, NULL, NULL);

	ret = mmc_direct_rw_helper(ddev, tmp, blksz, ddev->start_offset + start,
				   num_blocks, MMC_DIRECT_WRITE);
	if (!skip_release)
		mmc_release_host(host);
	return ret;
}
EXPORT_SYMBOL(mmc_direct_write);

/**
 * mmc_direct_get_card() - obtain card for given device path
 *
 * @devpath: device path to use, eg. "/dev/mmcblk0p1"
 *
 * Caller should use IS_ERR() on the return pointer.
 *
 * Returns pointer to card on success, on failure ERR_PTR(error)
 */
static struct mmc_card *mmc_direct_get_card(const char *devpath)
{
	struct mmc_card *card = mmc_blk_dev_to_card(devpath);

	if (!card) {
		pr_err("no card found for %s\n", devpath);
		return ERR_PTR(-ENODEV);
	}
	/* Check for host support of SBC cmd (CMD23) */
	if (!mmc_host_can_cmd23(card->host)) {
		pr_err("%s: Host doesn't support CMD23!\n", __func__);
		return ERR_PTR(-EOPNOTSUPP);
	}
	/* Check for sd card support of SBC cmd (CMD23) */
	if (mmc_card_sd(card) && !(card->scr.cmds & SD_SCR_CMD23_SUPPORT)) {
		pr_err("%s: SD card doesn't support CMD23!\n", __func__);
		return ERR_PTR(-EOPNOTSUPP);
	}
	return card;
}

/**
 * mmc_direct_proxy_setup() - setup a proxy instance for direct access
 *
 * @block_dev_path: device path to look for, eg. mmcblk0
 * @sect_offset: offset within block device partition to operate on
 * @sect_count: number of blocks from offset to operate on
 *
 * Looks for card instance for given @block_dev_path and verifies it
 * supports CMD23. Also obtains the block device to determine the partition
 * to use for direct access. Caller can specify an area within the partition
 * to be used through @sect_offset and @sect_count. The return pointer
 * value should be checked with IS_ERR().
 *
 * Returns pointer to proxy on success, on failure ERR_PTR(error)
 */
struct mmc_direct_proxy *mmc_direct_proxy_setup(const char *block_dev_path,
						ulong sect_offset,
						ulong sect_count)
{
	struct mmc_direct_device *ddev;
	struct block_device *bdev;
	struct mmc_card *card;
	struct file *f;
	char *devpath = NULL;
	char *str_partno;
	uint partno = ~0, major;
	dev_t dev;
	int err = -ENOMEM;

	pr_debug("dev %s offset %lu count %lu\n", block_dev_path,
		 sect_offset, sect_count);

	ddev = kzalloc(sizeof(*ddev), GFP_KERNEL);
	if (!ddev)
		goto fail;

	devpath = kstrdup(block_dev_path, GFP_KERNEL);
	if (!devpath)
		goto fail;

	str_partno = strrchr(devpath, 'p');
	if (str_partno && *(str_partno + 1) != '\0') {
		err = kstrtouint(str_partno + 1, 10, &partno);
		if (err < 0)
			goto fail;

		/* partition device look does not work so lookup parent */
		*str_partno = '\0';
	}

	card = mmc_direct_get_card(devpath);
	if (IS_ERR(card)) {
		err = PTR_ERR(card);
		goto fail;
	}

	err = lookup_bdev(devpath, &dev);
	if (err < 0)
		goto fail;

	if (partno != ~0) {
		major = MAJOR(dev);
		dev = MKDEV(major, partno);
	}

	f = bdev_file_open_by_dev(dev, BLK_OPEN_READ | BLK_OPEN_WRITE,
				  NULL, NULL);
	if (IS_ERR(f)) {
		err = PTR_ERR(f);
		goto fail;
	}

	bdev = file_bdev(f);
	fput(f);

	mutex_init(&ddev->lock);
	ddev->prx.bdev = bdev;
	ddev->prx.blksz = bdev_physical_block_size(bdev);
	ddev->prx.maxblk = bdev_nr_sectors(bdev);
	ddev->card = card;
	ddev->start_offset = get_start_sect(bdev);

	err = -EINVAL;
	if (sect_offset > 0 && sect_count > 0) {
		if (sect_offset + sect_count > ddev->prx.maxblk) {
			pr_err("offset and count space not available");
			goto fail;
		}
		ddev->start_offset += sect_offset;
		ddev->prx.maxblk = sect_count;
	} else if (sect_offset + sect_count) {
		pr_err("offset(%lu) and count(%lu) should be set or both zero\n",
		       sect_offset, sect_count);
		goto fail;
	}
	pr_debug("using %pg: blksz=%lu maxblk=%lu start=%lu\n", bdev,
		 ddev->prx.blksz, ddev->prx.maxblk, ddev->start_offset);
	kfree(devpath);
	return &ddev->prx;

fail:
	kfree(devpath);
	kfree(ddev);
	return ERR_PTR(err);
}
EXPORT_SYMBOL(mmc_direct_proxy_setup);

/**
 * mmc_direct_proxy_release() - frees proxy instance
 *
 * @proxy: proxy to release
 *
 * Drops reference count to referenced block device and frees the
 * memory for this @proxy.
 */
void mmc_direct_proxy_release(struct mmc_direct_proxy *proxy)
{
	struct mmc_direct_device *ddev;

	ddev = container_of(proxy, struct mmc_direct_device, prx);
	kfree(ddev);
}
EXPORT_SYMBOL(mmc_direct_proxy_release);

#endif /* CONFIG_BCM_KF_MMC_DIRECT */

