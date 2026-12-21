/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 ***********************************************************************/

/**
 * - /sys/kernel/debug/btpcie/boot_stage
 *   Read-only, return current state of boot_stage register
 *
 * - /sys/kernel/debug/btpcie/coredump
 *   Read-only, returns content of coredump image
 *
 * - /sys/kernel/debug/btpcie/pullcd
 *   Read/Write:
 *	write triggers coredump
 *	read returns content of coredump image (same as /sys/kernel/debug/btpcie/coredump)
 *
 * - /sys/kernel/debug/btpcie/rw
 *   Implements reading/writing from/to peripheral memory/cores.
 *   Format:
 *	<area> <offset> [<value>]
 *   <area> := 'e' | 'r' | 'c' | 'm'
 *	e: read/write enumeration space register
 *	r: read/write common space register
 *	c: read/write chipcommon space register
 *	m: read/write backplane memory
 *   When <value> is not preset, read at the <offset> of <area>. otherwise, write <value> at <offset>
 *
 * - /sys/kernel/debug/btpcie/ipc/snapshot
 *   Read/wite
 *	write: initiate sending snapshot IPC command to the peripheral
 *	read returns content of coredump image (same as /sys/kernel/debug/btpcie/coredump)
 *
 * - /sys/kernel/debug/btpcie/ipc/trap
 *   Read/wite
 *	write: initiate sending trap IPC command to the peripheral
 *	read returns content of coredump image (same as /sys/kernel/debug/btpcie/coredump)
 *
 *-  /sys/kernel/debug/btpcie/ipc/sleep
 *   Write-only: 0 - initiates PCIe resume sequence
 *               1 - initiates PCIe suspend sequence
 *
 * - /sys/kernel/debug/btpcie/ipc/quiesce
 *   Write-only: 0 - initiates quiesce sequence
 *               1 - initiates unquiesce sequence
 *
 */

#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/pci.h>
#include <linux/debugfs.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/delay.h>

#include "btpcie.h"
#include "ipc.h"

static ssize_t dbg_boot_stage_read(struct file *file, char __user *buffer,
				   size_t count, loff_t *ppos)
{
	size_t sz;
	char out[16];
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct bcm_periph_info *pi = (struct bcm_periph_info *)ep->btdev->pi.va;

	sz = snprintf(out, 16, "%d", le32_to_cpu(pi->boot_stage));
	return simple_read_from_buffer(buffer, count, ppos, out, sz);
}


/*
 * User space interface to IPC Snapshot message
 *
 * Write to btpcie/ipc/snapshot expects positive greater than zero number to
 * indicate a size of the buffer snapshot immage. If zero or negative number is
 * written, previously allocated buffer will freed
 *
 * Read from btpcie/ipc/snapshot returns content of the snapshot buffer
 *
 */
static ssize_t ipc_snapshot_read(struct file *file, char __user *buffer,
				 size_t count, loff_t *ppos)
{
	ssize_t ret = 0;
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct device *dev = &ep->pdev->dev;
	unsigned long flags;

	if (ep->snapshot.va == NULL || ep->snapshot.size <= 0)
		return -EPERM;

	spin_lock_irqsave(&ep->coredump_lock, flags);
	dev_dbg(dev, " read %ld of %d\n", count, ep->snapshot.size);
	ret = simple_read_from_buffer(buffer, count, ppos,
				      ep->snapshot.va,
				      ep->snapshot.size);
	spin_unlock_irqrestore(&ep->coredump_lock, flags);
	return ret;
}


static ssize_t ipc_snapshot_write(struct file *file, const char __user *buffer,
			       size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;
	long value;

	if (kstrtoul_from_user(buffer, count, 0, &value))
		return -EFAULT;

	if (ipc_alloc_snapshot(ep, value)) {
		dev_err(dev, " fail alloc %lu bytes for snapshot\n",
			value);
		return -ENOMEM;
	}

	if (ipc_snapshot_msg(btdev, ep->snapshot.dma_addr,
			     ep->snapshot.size) < 0) {
		dev_err(dev, " fail send snapshot msg\n");
		return -EINVAL;
	}

	return count;
}

static const struct file_operations dbg_ipc_snapshot_fops = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.read	= ipc_snapshot_read,
	.write	= ipc_snapshot_write,
	.llseek	= default_llseek,
};

static ssize_t ipc_trap_write(struct file *file, const char __user *buffer,
			      size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct device *dev = &ep->pdev->dev;
	long reason;

	if (kstrtoul_from_user(buffer, count, 0, &reason))
		return -EFAULT;

	dev_info(dev, " %s sending IPC trap with 0x%lx\n", __func__, reason);

	if (ipc_trap_msg(ep->btdev, reason, true) < 0)
		count = -EINVAL;

	return count;
}

static const struct file_operations dbg_ipc_trap_fops = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.write	= ipc_trap_write,
	.read	= ipc_snapshot_read,
	.llseek	= default_llseek,
};


static ssize_t quiesce_write(struct file *file, const char __user *buffer,
			     size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct device *dev = &ep->pdev->dev;
	long value;

	if (kstrtoul_from_user(buffer, count, 0, &value))
		return -EFAULT;

	dev_dbg(dev, " %s write %ld\n", __func__, value);

	if (value == 0)
		ipc_to_quiesce(ep->btdev);
	else if (value == 1)
		ipc_to_unquiesce(ep->btdev);

	return count;
}

static const struct file_operations dbg_ipc_quiesce_fops = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.write	= quiesce_write
};

static ssize_t ipc_sleep_write(struct file *file, const char __user *buffer,
			       size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct device *dev = &ep->pdev->dev;
	int value;
	pm_message_t msg;

	if (kstrtouint_from_user(buffer, count, 0, &value))
		return -EFAULT;

	dev_dbg(dev, " %s write %d\n", __func__, value);


	switch (value) {
	case PCI_D0:		/* 0 */
		btpcie_resume(ep->pdev);
		break;

	case PCI_D3hot:		/* 3 */
	case PCI_D3cold:	/* 4 */
		msg.event = PM_EVENT_SUSPEND;
		btpcie_suspend(ep->pdev, msg);
		break;

	default:
		count = -EINVAL;
		break;
	}

	return count;
}

static const struct file_operations dbg_ipc_sleep_fops = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.write	= ipc_sleep_write,
};

static const struct file_operations dbg_bs_fops = {
	.owner = THIS_MODULE,
	.open  = simple_open,
	.read  = dbg_boot_stage_read,
};

static const struct file_operations dbg_coredump = {
	.owner = THIS_MODULE,
	.open  = simple_open,
	.read	= ipc_snapshot_read,
};


static u32 rw_value = ~0U;
static ssize_t memrw_read(struct file *file, char __user *buffer,
				 size_t count, loff_t *ppos)
{
	ssize_t sz;
	char buf[32];

	sz = snprintf(buf, sizeof(buf), "0x%08x", rw_value);
	return simple_read_from_buffer(buffer, count, ppos, buf, sz);
}


static ssize_t memrw_write(struct file *file, const char __user *buffer,
			   size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	struct device *dev = &ep->pdev->dev;

	bool wr = false;
	unsigned long addr;
	char buf[32];
	char *p, *sep, core;

	memset(buf, 0, 32);
	if (copy_from_user(buf, buffer, min_t(size_t, count, 32)))
		return -EINVAL;

	dev_dbg(dev, " %s {%s}\n", __func__, buf);

	p = buf;
	sep = strchr(p, ' ');
	if (sep)
		*sep = 0;

	core = *p; p = sep + 1;

	if (!(core == 'e' || core == 'r' || core == 'c' || core == 'm')) {
		dev_dbg(dev, " %s invalid core %c\n", __func__, core);
		return -EINVAL;
	}

	addr = simple_strtol(p, &sep, 0);
	if ((sep != NULL) && (*sep == ' ')) {
		char *end;

		rw_value = simple_strtol(++sep, &end, 0);
		wr = true;
	}

	switch (core) {
	case 'e':
		if (!wr)
			rw_value = btpcie_enum_read32(ep, addr);
		else
			btpcie_enum_write32(ep, addr, rw_value);
		break;
	case 'r':
		if (!wr)
			rw_value = btpcie_comreg_read32(ep, addr);
		else
			btpcie_comreg_write32(ep, addr, rw_value);
		break;
	case 'c':
		if (!wr)
			rw_value = btpcie_common_read32(ep, addr);
		else
			btpcie_common_write32(ep, addr, rw_value);
		break;
	case 'm':
		if (!wr)
			rw_value = btpcie_btbp_read32(ep, addr);
		else
			btpcie_btbp_write32(ep, addr, rw_value);
		break;

	default:
		return -EINVAL;
	}

	return count;
}


static const struct file_operations dbg_rw = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.write	= memrw_write,
	.read	= memrw_read,
	.llseek	= default_llseek,
};


static ssize_t dbg_pullcd_write(struct file *file, const char __user *buffer,
				size_t count, loff_t *ppos)
{
	struct btpcie_endpoint *ep =
		(struct btpcie_endpoint *)(file->private_data);
	unsigned long value;

	if (kstrtoul_from_user(buffer, count, 0, &value))
		return -EFAULT;

	if (btpcie_pull_coredump(ep))
		return -EINVAL;

	return count;
}

static const struct file_operations dbg_pullcd = {
	.owner	= THIS_MODULE,
	.open	= simple_open,
	.read	= ipc_snapshot_read,
	.write	= dbg_pullcd_write,
};

/*
 * Create debugfs interface
 *
 */
int create_dbg(struct btpcie_endpoint *ep, const char *name)
{
	struct dentry *entry = NULL;
	struct device *dev = &ep->pdev->dev;

	entry = debugfs_create_dir(name, NULL);
	if (IS_ERR(entry))
		return PTR_ERR(entry);

	ep->dbg.root = entry;

	entry = debugfs_create_file("boot_stage", 0600,
				    ep->dbg.root, ep, &dbg_bs_fops);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create reset intf\n");

	entry = debugfs_create_file("coredump", 0600, ep->dbg.root,
				    ep, &dbg_coredump);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create coredump intf\n");

	entry = debugfs_create_file("pullcd", 0600, ep->dbg.root,
				    ep, &dbg_pullcd);

	if (IS_ERR(entry))
		dev_warn(dev, " failed to pull coredump\n");

	entry = debugfs_create_file("rw", 0600, ep->dbg.root,
				    ep, &dbg_rw);

	if (IS_ERR(entry))
		dev_warn(dev, " failed coredump intf\n");

	return 0;
}

int create_dbg_ipc(struct btdev *btdev)
{
	struct dentry *ipc = NULL;
	struct dentry *entry = NULL;
	struct btpcie_endpoint *ep = btdev->ep;
	struct device *dev = btdev->dev;

	if (ep->dbg.root == NULL)
		return -EINVAL;

	ipc = debugfs_create_dir("ipc", ep->dbg.root);
	if (IS_ERR(ipc)) {
		dev_warn(dev, " failed create ipcsfs %ld\n", PTR_ERR(ipc));
		return PTR_ERR(ipc);
	}

	entry = debugfs_create_file("snapshot", 0600, ipc, ep,
				    &dbg_ipc_snapshot_fops);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create ipc/snapshot intf\n");

	entry = debugfs_create_file("trap", 0600, ipc, ep,
				    &dbg_ipc_trap_fops);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create ipc/trap intf\n");

	entry = debugfs_create_file("sleep", 0600, ipc, ep,
				    &dbg_ipc_sleep_fops);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create ipc/sleep intf\n");

	entry = debugfs_create_file("quiesce", 0600, ipc, ep,
				    &dbg_ipc_quiesce_fops);

	if (IS_ERR(entry))
		dev_warn(dev, " failed create ipc/quiesce intf\n");

	return 0;
}

void rm_dbg(struct btpcie_endpoint *ep)
{
	debugfs_remove_recursive(ep->dbg.root);
}
