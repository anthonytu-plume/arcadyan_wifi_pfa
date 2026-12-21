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

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/atomic.h>
#include <linux/pci.h>
#include <linux/pci_ids.h>
#include <linux/aer.h>
#include <linux/msi.h>
#include <linux/firmware.h>
#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/sched.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#include "btpcie.h"
#include "ipc.h"
#include "version.h"


#define BROADCOM_BLUETOOTH_DEVICE(device_id, data) { \
	PCI_VENDOR_ID_BROADCOM, device_id, PCI_ANY_ID, PCI_ANY_ID, \
	0, 0, data }

#define BCM4390_F1		24390	/* 0x5f46 */
#define BCM4399_F1		24399	/* 0x5f4f */
#define OLY_BCM4399_F1		24451	/* 0x5f83  ??? */
#define IFX_BCM4390_F1		0x443b

#define EAP_43102		0x5f89

static struct pci_device_id btpcie_id[] = {
	BROADCOM_BLUETOOTH_DEVICE(BCM4390_F1, 0),
	BROADCOM_BLUETOOTH_DEVICE(BCM4399_F1, 0),
	BROADCOM_BLUETOOTH_DEVICE(OLY_BCM4399_F1, 0),
	BROADCOM_BLUETOOTH_DEVICE(IFX_BCM4390_F1, 0),

	BROADCOM_BLUETOOTH_DEVICE(EAP_43102, 0),

	{ 0, }
};
MODULE_DEVICE_TABLE(pci, btpcie_id);


/* Enable pull coredump */
// #define ENABLE_PULL_COREDUMP_ON_ERROR	1

#define BTBP_BASE_ADDRESS	0x19000000
#define WLBP_BASE_ADDRESS	0x18000000
#define PCIE_CHIP_ID		0x18000000

/* backplane address space accessed by second 4KB of BAR0 */
/* #define PCIE2_BAR0_PRIMARY_WIN	0x80 */
#define PCIE2_BAR0_CORE2_WIN	0x74
#define PCIE2_DEVICE_CTRL	0xB4
#define PCIE2_CFG_SUBSYSTEM_CONTROL	0x88
#define INTR_MASK		0xC14
/* #define MSI_MASK		0xC28 */
#define INTR_STATUS		0xC10
#define PCIE2_PWR_MGMT_STATUS	0x4C
#define PCIE2_FUNC_CTRL		0xC00

#define MMIO_RAM_BASE_4390	0x00400000
#define MMIO_IPC_BASE_OFFSET	0x44c

#define MMIO_BASE_ADDRESS_4390	(MMIO_RAM_BASE_4390 + MMIO_IPC_BASE_OFFSET)
#define MMIO_VERSION		0x00
#define MMIO_CAPABILITY		0x04
#define MMIO_BOOT_STAGE		0x08
#define MMIO_IPC_STATUS		0x10
#define MMIO_SLEEP_NOTIFY	0x14
#define MMIO_CHIP_INFO_LOW	0x18
#define MMIO_CHIP_INFO_HIGH	0x1C
#define MMIO_IMAGE_ADDRESS	0x2c
#define MMIO_IMAGE_SIZE		0x34
#define MMIO_IMAGE_RESPONSE	0x3C
#define	MMIO_CTX_INFO		0x40
#define	MMIO_MEM_WIN_BASE	0x48
#define	MMIO_MEM_WIN_LIMIT	0x50
#define MMIO_OC_FIX		0x9C
#define MMIO_AUX_FLAGS		0xA0
#define MMIO_CAP_FLAGS		0xA4
#define MMIO_MSI_ADDR_LO	0xAC
#define MMIO_MSI_ADDR_HI	0xB0
#define MMIO_MSI_CFG_DATA	0xB4
#define MMIO_USER_TRAP_REASON	0xB8
#define MMIO_COREDUMP_ADDR	0x100
#define BOOT_CHK_FLAGS_BASE	0x400

/* Capability bits and aux flag bits */
#define CONFIRM_BRCM_HOST	0
#define CAP_REQ_DB_MAPPING	1
#define SPINEL_SUPPORT		2
#define CAP_CONFIG_MSI		3
#define BRCM_IPC_SUPPORT	4

#define IMAGE_DOORBELL		0x140
#define IPC_CONTROL_DOORBELL	0x144
#define SLEEP_CONTROL_DOORBELL	0x150
#define SCO_DOORBELL		0x154
#define DOORBELL_LINK_REG_ENUM	0x174

#define IPC_BOOT_TIMEOUT	(msecs_to_jiffies(5000))


static int do_flr;
static int mode;
static int dbg_buf = 3;
static unsigned long q_on_rm = 0x3; /* 0x1 - quiesce, 0x2 - FLR */
static int flr_delay = 55;
static int padding;
unsigned int pkt_trc = ((0x1 << 1) | (0x1 << 2));
static int sboot;
static int spinel = 1;
static char *fw_patch_ovrd = "";

module_param_named(do_flr,		do_flr,		int,   0644);
module_param_named(mode,		mode,		int,   0644);
module_param_named(dbg_buf,		dbg_buf,	int,   0644);
module_param_named(q_on_rm,		q_on_rm,	ulong, 0644);
module_param_named(flr_delay,		flr_delay,	int,   0644);
module_param_named(padding,		padding,	int,   0644);
module_param_named(pkt_trc,		pkt_trc,	uint,  0644);
module_param_named(sboot,		sboot,		int,   0644);
module_param_named(spinel,		spinel,		int,   0644);
module_param_named(fw_patch_ovrd,	fw_patch_ovrd,	charp, 0644);

MODULE_PARM_DESC(do_flr,	"\t\tPerform FLR before initializeing IPC. 0 = no, 1 = yes");
MODULE_PARM_DESC(mode,		"\t\tModule mode: 0 - develepment/test, 1 - BlueZ");
MODULE_PARM_DESC(dbg_buf,	"\tDebug ring buffer size, in Kbytes");
MODULE_PARM_DESC(q_on_rm,	"\tSend quiesce (bit0, 0x1)/do FLR(bit1, 0x2) before remove. Default 0x3 - both");
MODULE_PARM_DESC(flr_delay,	"\tWait for N millisec for FLR to compete. Default 55msec");
MODULE_PARM_DESC(padding,	"\tPad debug buffers, 0 - disabled, 1 - enabled. Disabled by default.");
MODULE_PARM_DESC(pkt_trc,	"\tPacket tracer mask. bits: hci cmd/evt- 1/2, acl tx/rx- 5/6, sco tx/rx- 3/4, spinel tx/rx- 8/9. 0 Default 0x6 (hci cmd and evt)");
MODULE_PARM_DESC(sboot,		"\tAttempt secure boot, 0 = no, 1 = yes. Default is 0");
MODULE_PARM_DESC(spinel,	"\tSupport spinel protocol. Default is 1");
MODULE_PARM_DESC(fw_patch_ovrd,	"\tFilename override for firmware patch file. You can change the kernel's default path using Sysfs.");


/* Helpers */
__maybe_unused static inline void get_real_tm(struct tm *tm)
{
	time64_to_tm(ktime_get_real_seconds(), 0, tm);
}

__maybe_unused static inline u64 get_current_ns(void)
{
	struct timespec64 ts;

	ktime_get_real_ts64(&ts);
	return ts.tv_nsec;
}

static void dbg_report_bars(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	struct bar_desc *bd;

	bd = &ep->tcm;
	dev_dbg(dev, " %s(bar0) %016llx %ld -> %016llx\n", __func__,
		bd->phy, bd->size, (u64)bd->va);

	bd = &ep->regs;
	dev_dbg(dev, " %s(bar1) %016llx %ld -> %016llx\n", __func__,
		bd->phy, bd->size, (u64)bd->va);
}

void pr_hexd(const struct device *dev, const char *pfx, int pfx_type,
	     int rowsize, int groupsize, const void *buf, size_t len)
{
#ifdef DEBUG
	char p[64];

	snprintf(p, sizeof(p), "%s %s: %s",
		 dev_driver_string(dev),
		 dev_name(dev), pfx);
	print_hex_dump(KERN_DEBUG, p, pfx_type, rowsize, groupsize,
		       buf, len, false);
#endif
}

#define PME_STAT_BIT	15
static void chk_pwrstatus(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	u32 status;
	u32 fctl;

	pci_read_config_dword(ep->pdev, PCIE2_PWR_MGMT_STATUS, &status);
	fctl  = btpcie_enum_read32(ep, PCIE2_FUNC_CTRL);
	dev_dbg(dev, " pwr mgmt status %08x fctl %08x\n", status, fctl);
	if (!!(status & (0x1 << PME_STAT_BIT)))
		pci_write_config_dword(ep->pdev, PCIE2_PWR_MGMT_STATUS, status);
}

__maybe_unused
static void chk_fw_capabilities(struct btpcie_endpoint *ep)
{
	u32 v;

	v = btpcie_btbp_read32(ep, ep->mmio_regs.cap_flags);
	dev_dbg(&ep->pdev->dev, " %s cap_flags : %08X", __func__, v);
	v = btpcie_btbp_read32(ep, ep->mmio_regs.capability);
	dev_dbg(&ep->pdev->dev, " %s capability: %08X", __func__, v);
}

static inline
void dev_dbg_content(struct device *dev, void *raw, size_t len, const char *pfx)
{
	pr_hexd(dev, pfx, DUMP_PREFIX_OFFSET, 16, 1, raw, len);
}

/**
 * FW patch download
 */
static const char *make_fw_header_name(struct btpcie_endpoint *ep)
{
	static char fw_header[32];
	u32 value = ep->chip_id;

	if ((0x3 & ep->sboot_flags) == BTPCIE_SECURE_BOOT_DEV)
		snprintf(fw_header, 32, "brcm/BCM%4d_header.dev.bin", value);
	else if ((0x3 & ep->sboot_flags) == BTPCIE_SECURE_BOOT_PROD)
		snprintf(fw_header, 32, "brcm/BCM%4d_header.prod.bin", value);

	return fw_header;
}

static const char *make_fw_image_name(struct btpcie_endpoint *ep)
{
	static char fw_new[32];
	u32 value = ep->chip_id;

	if ((0x3 & ep->sboot_flags) == 0)
#ifdef BCM_BTPCIE_FOR_EAP
	{
		/* Override 43102 to 43802E for EAP */
		if (value == 0xA85E /*43102*/)
			snprintf(fw_new, 32, "brcm/BCM%4dE_image.bin", 0xAB1A /* 43802 */);
		else
			snprintf(fw_new, 32, "brcm/BCM%4d_image.bin", value);
	}
#else
		snprintf(fw_new, 32, "brcm/BCM%4d_image.bin", value);
#endif
	else
		snprintf(fw_new, 32, "brcm/BCM%4d_blob.bin", value);
	return fw_new;
}

static bool is_secure_boot(const struct btpcie_endpoint *ep)
{
	bool ret = false;
	u32 sboot_flags;

	if (!ep)
		return ret;

	sboot_flags = ep->sboot_flags
		& (BTPCIE_SECURE_BOOT_DEV|BTPCIE_SECURE_BOOT_PROD);

	if (sboot_flags == 0)
		goto out;

	ret = (ep->chip_id == 0x4390);

out:
	return ret;
}

static int request_image(struct btpcie_endpoint *ep, struct __snapshot *img)
{
	struct device *dev = &ep->pdev->dev;
	const struct firmware *fw = NULL, *header = NULL;
	int rc = 0;
	const char *name, *hname;
	const bool do_sboot = is_secure_boot(ep);

	dev_dbg(dev, "+%s\n", __func__);

	if (do_sboot) {
		hname = make_fw_header_name(ep);
		rc = request_firmware(&header, hname, dev);
		if (rc < 0) {
			dev_err(dev, " %s: cannot find %s\n", __func__, hname);
			return rc;
		}
		dev_dbg(dev, " BS_ROM header %s found, sz %ld\n",
			hname, header->size);
	}

	/* Check if a FW patch filename override was provided.
	 * Note, the default kernel path, ie /lib/firmware,
	 * will be used unless updated via Sysfs, eg:
	 * "echo "/data/43802E" > /sys/module/firmware_class/parameters/path"
	 */
	if ((!do_sboot) && (strlen(fw_patch_ovrd) > 0)) {
		dev_dbg(dev, "fw_patch_ovrd: %s\n", fw_patch_ovrd);
		name = fw_patch_ovrd;
	} else {
		name = make_fw_image_name(ep);
	}

	rc = request_firmware(&fw, name, dev);
	if (rc < 0) {
		if (header)
			release_firmware(header);

		dev_err(dev, " %s: cannot find %s\n", __func__, name);
		return rc;
	}
	dev_dbg(dev, " BS_ROM %s found, sz %ld\n", name, fw->size);

	if (fw->size <= 0) {
		if (header)
			release_firmware(header);

		release_firmware(fw);
		return rc;
	}

	img->size = (header ? header->size : 0) + fw->size;
	img->allocsize = next_aligned(img->size, PAGE_SHIFT);
	img->va = dma_alloc_coherent(dev, img->size, &img->dma_addr,
				     GFP_KERNEL);
	if (!img->va) {
		if (header)
			release_firmware(header);

		release_firmware(fw);
		return -ENOMEM;
	}

	if (header) {
		memcpy(img->va, header->data, header->size);
		memcpy(img->va + header->size, fw->data, fw->size);
	} else
		memcpy(img->va, fw->data, fw->size);

	dev_dbg(dev, " -%s alloc 0x%016llx sz %u\n",
		__func__, img->dma_addr, img->allocsize);

	if (header)
		release_firmware(header);

	release_firmware(fw);
	return rc;
}

static void release_image(struct btpcie_endpoint *ep, struct __snapshot *img)
{
	struct device *dev = &ep->pdev->dev;

	if (img && img->va)
		dma_free_coherent(dev, img->size, img->va, img->dma_addr);
}

/*
 * Core dump functionality
 */

#define     PCIE_INFO_RECORD_SIZE           16

struct coredump_header {
	u32        attr_mask; /* bit 0 -- CPU REG,  bit 1 -- PATCH RAM, bit 2 -- SRAM */
	u32        blob_sz;
	u32        blob_phy_addr;
	u32        offset;
	u32        crc;
	u8         reserved[4];

};

struct cm3_arm_regs {
	u32	sp;
	u32	pc;
	u32	lr;
	u32	r[7];     /* R0-R6 */
	u32	msp;
	u32	psp;
};

static int read_arm_regs(struct cm3_arm_regs *regs, const u8 *image)
{
	const u8 *rows = image + PCIE_INFO_RECORD_SIZE;
	const u8 nr = image[0];
	u32 *reg_array = NULL;
	const struct coredump_header *recs = (struct coredump_header *)rows;
	const struct coredump_header *regrec = NULL;
	int r;

	memset(regs, 0, sizeof(*regs));

	for (r = 0; (r < nr) && (regrec == NULL); r++)
		if (recs[r].attr_mask & 0x01)
			regrec = &(recs[r]);

	if (regrec) {
		reg_array = (u32 *) ((u8 *) image + regrec->offset);
		memcpy((void *)regs, (void *)reg_array, sizeof(*regs));
	}

	return 0;
}

#ifdef CONFIG_WRITE_COREDUMP_TO_FS
int write_coredump(struct device *dev, const void *buffer, size_t sz)
{
	int ret = 0;
	char fn[48];
	struct tm tm;
	struct file *fp;
	loff_t pos = 0;

	get_real_tm(&tm);
	snprintf(fn, sizeof(fn),
		 "/var/tmp/snapshot-%04ld%02d%02d-%02d%02d%02d.bin",
		 tm.tm_year + 1900,
		 tm.tm_mon + 1,
		 tm.tm_mday,
		 tm.tm_hour,
		 tm.tm_min,
		 tm.tm_sec);

	fp = filp_open(fn, O_CREAT|O_WRONLY|O_SYNC, 0644);

	if (IS_ERR(fp)) {
		dev_warn(dev, " %s: failed open file %ld\n",
			 __func__, PTR_ERR(fp));
		goto out;
	}

	ret = kernel_write(fp, buffer, sz, &pos);
	if (ret < 0) {
		dev_warn(dev, " %s: failed write file %d\n",
			 __func__, ret);
		goto out;
	}

	ret = vfs_fsync(fp, 0);
	if (ret < 0) {
		dev_warn(dev, " %s: failed sync file %d\n",
			 __func__, ret);
		goto out;
	}

	dev_info(dev, " %s coredump saved as %s\n", __func__, fn);
	ret = 0;

out:
	if (!IS_ERR(fp))
		filp_close(fp, NULL);

	return ret;
}
#else
int write_coredump(struct device *dev, const void *buffer, size_t sz)
{
	return 0;
}
#endif

static void ipc_coredump(struct work_struct *work)
{
	struct btpcie_endpoint *ep = container_of(work, struct btpcie_endpoint,
						  coredump_handler.work);
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;
	struct bcm_periph_info *pi = NULL;
	struct bcm_ctx_info *ctx = NULL;
	unsigned long flags;
	u32 size, reason = 0UL, lr = 0UL;
	int stage;
	struct cm3_arm_regs regs;

	cancel_planb_timer(btdev);

	spin_lock_irqsave(&ep->coredump_lock, flags);

#ifdef ENABLE_PULL_COREDUMP_ON_ERROR
	if (ep->pull_coredump == true) {

		const bool do_pull = (btdev == NULL) ||
			(atomic_read(&btdev->p_sleep_state) != SS_ACTIVE);

		/* pull coredump and also save */
		if (do_pull) {
			spin_unlock_irqrestore(&ep->coredump_lock, flags);
			if (!btpcie_pull_coredump(ep))
				write_coredump(dev, ep->snapshot.va, ep->snapshot.size);
			spin_lock_irqsave(&ep->coredump_lock, flags);
		}

		if (ep->btdev != NULL) {
			/* Set btdev state to STOPPED */
			ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPING);
			ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPED);
		}

		goto error_recovery;
	}
#endif

	stage = atomic_read(&ep->coredump_stage);
	if (stage == 0) {
		size = btpcie_btbp_read32(ep, ep->mmio_regs.image_size);
		if (ipc_alloc_snapshot(ep, size)) {
			dev_err(dev, " fail alloc %u bytes\n", size);
			return;
		}

		btpcie_btbp_write32(btdev->ep, ep->mmio_regs.usr_trap_reason,
					ep->reason);
		ipc_write_image(ep, ep->snapshot.dma_addr, ep->snapshot.size,
				0xdead0003);
		atomic_inc(&ep->coredump_stage);
		set_bit(FLR_WAIT_BIT, &ep->boot.flags);
		ep->reason = KTR_DEFAULT;

		/* Ensure coredump state updates are visible before device accesses.
		 *
		 * The device will be triggered to generate a coredump. We must ensure
		 * all state updates (stage, flags, reason) are visible before the
		 * device starts writing coredump data, otherwise we might have
		 * inconsistent state during coredump processing.
		 *
		 * Use smp_wmb() because we're ordering CPU writes that will be
		 * checked by other CPUs and potentially by interrupt handlers.
		 */
		smp_wmb();

	} else if (stage == 1) {

		const struct ipc_fw_trap_info *fwti = NULL;

	atomic_set(&ep->coredump_stage, 0);

	if (test_and_clear_bit(FLR_WAIT_BIT, &ep->boot.flags)) {
		/* Ensure atomic bit clear is visible before waking waiters.
		 *
		 * Threads waiting on FLR_WAIT_BIT will check the bit state
		 * after waking. The smp_mb__after_atomic() ensures the
		 * test_and_clear_bit() operation completes and is visible
		 * to all CPUs before we wake waiters.
		 *
		 * Use smp_mb__after_atomic() because we need a full barrier
		 * after the atomic bit operation.
		 */
		smp_mb__after_atomic();
		wake_up_bit(&ep->boot.flags, FLR_WAIT_BIT);
	}

		pi = btdev->pi.va;

		if (ep->snapshot.va != NULL && ep->snapshot.size > 8) {
			ep->snapshot.size = le32_to_cpu(pi->size);
			reason = (u32)(*(u32 *)(ep->snapshot.va + 8));
			lr = (u32)(*(u32 *)(ep->snapshot.va + 0xC));
		}

		spin_unlock_irqrestore(&ep->coredump_lock, flags);
		write_coredump(dev, ep->snapshot.va, ep->snapshot.size);
		spin_lock_irqsave(&ep->coredump_lock, flags);

		dev_info(dev, " coredump complete sz: %d reason: %d/%d LR: 0x%x\n",
			 ep->snapshot.size, ((reason & 0xFFFF0000)>>16),
			 (reason & 0xFFFF), lr);

		fwti = (struct ipc_fw_trap_info *)(btdev->mmap.va);
		if (fwti != NULL) {
			 dev_info(dev, " fw trap info: pc %x lr %x reason %u bcs_assertd_reason %u\n",
			 le32_to_cpu(fwti->trap_pc), le32_to_cpu(fwti->trap_lr),
			 le16_to_cpu(fwti->trap_reason), le16_to_cpu(fwti->bcs_assertd_reason));
		}

		if (!read_arm_regs(&regs, ep->snapshot.va)) {
			dev_info(dev, " %s: sp %08x pc %08x lr %08x\n",
				 __func__, regs.sp, regs.pc, regs.lr);
			dev_info(dev, " %s: r0 %08x r1 %08x r2 %08x r3 %08x\n",
				 __func__, regs.r[0], regs.r[1], regs.r[2],
				 regs.r[3]);
			dev_info(dev, " %s: r4 %08x r5 %08x r6 %08x\n",
				 __func__, regs.r[4], regs.r[5], regs.r[6]);
			dev_info(dev, " %s: psp %08x msp %08x\n",
				 __func__, regs.psp, regs.msp);
		}

		if (btdev != NULL) {
			ctx = btdev->ctx.va;

			dev_dbg_content(dev, ctx, sizeof(*ctx), " ctx ");
			dev_dbg_content(dev, pi, sizeof(*pi), " pi  ");

			/* Set btdev state to STOPPED and then ERROR */
			ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPING);
			ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPED);
			ipc_set_ipc_state(btdev, BTPCIE_IPC_ERROR);

			/* Signal trap message received */
			atomic_set(&btdev->msg_status, BCM_MT_TRAP);

			/* Ensure msg_status write is visible before waking waiters.
		 	 *
		 	 * Threads waiting on wait_msg will check msg_status after waking
		 	 * to determine what type of message was received. We must ensure
		 	 * the status update is visible before the wake-up, otherwise
		 	 * waiters might see stale status and misinterpret the message type.
		 	 *
		 	 * Use smp_wmb() for CPU-to-CPU synchronization.
		 	 */
			smp_wmb();
			wake_up(&btdev->wait_msg);
		}
	}

#ifdef ENABLE_PULL_COREDUMP_ON_ERROR
error_recovery:
#endif
	spin_unlock_irqrestore(&ep->coredump_lock, flags);
}


static void btpcie_delay(int delay)
{
	unsigned long v;

	v = delay;
	if (v < 20) {
		v *= 1000;
		usleep_range(v, v + 1000);
	} else
		msleep(v);
}

static void init_mmio(struct btpcie_endpoint *ep, u32 base)
{
	ep->mmio_regs.version = base + MMIO_VERSION;
	ep->mmio_regs.capability = base + MMIO_CAPABILITY;
	ep->mmio_regs.boot_stage = base + MMIO_BOOT_STAGE;
	ep->mmio_regs.ipc_status = base + MMIO_IPC_STATUS;
	ep->mmio_regs.sleep_notify = base + MMIO_SLEEP_NOTIFY;
	ep->mmio_regs.chip_info_low = base + MMIO_CHIP_INFO_LOW;
	ep->mmio_regs.chip_info_high = base + MMIO_CHIP_INFO_HIGH;
	ep->mmio_regs.image_address = base + MMIO_IMAGE_ADDRESS;
	ep->mmio_regs.image_size = base + MMIO_IMAGE_SIZE;
	ep->mmio_regs.image_response = base + MMIO_IMAGE_RESPONSE;
	ep->mmio_regs.ctx_info = base + MMIO_CTX_INFO;
	ep->mmio_regs.mem_win_base = base + MMIO_MEM_WIN_BASE;
	ep->mmio_regs.mem_win_limit = base + MMIO_MEM_WIN_LIMIT;
	ep->mmio_regs.oc_fix = base + MMIO_OC_FIX;
	ep->mmio_regs.aux_flags = base + MMIO_AUX_FLAGS;
	ep->mmio_regs.cap_flags = base + MMIO_CAP_FLAGS;
	ep->mmio_regs.coredump_addr = base + MMIO_COREDUMP_ADDR;
	ep->mmio_regs.msi_addr_lo = base + MMIO_MSI_ADDR_LO;
	ep->mmio_regs.msi_addr_hi = base + MMIO_MSI_ADDR_HI;
	ep->mmio_regs.msi_cfg_data = base + MMIO_MSI_CFG_DATA;
	ep->mmio_regs.usr_trap_reason = base + MMIO_USER_TRAP_REASON;
}

static __maybe_unused void boot_chk_flags(struct btpcie_endpoint *ep)
{
	int i;
	u32 flags[5];
	u32 base = MMIO_RAM_BASE_4390 + BOOT_CHK_FLAGS_BASE;

	struct {
		u32 addr;
		u32 *dest;
	} rreg[] = {
		{ .addr = ep->mmio_regs.boot_stage,	.dest = &flags[0] },
		{ .addr = ep->mmio_regs.image_response, .dest = &flags[1] },
		{ .addr = base,				.dest = &flags[2] },
		{ .addr = base + 4,			.dest = &flags[3] },
		{ .addr = base + 8,			.dest = &flags[4] },
	};

	for (i = 0; i < ARRAY_SIZE(rreg); ++i)
		*(rreg[i].dest) = btpcie_btbp_read32(ep, rreg[i].addr);

	dev_dbg(&ep->pdev->dev,
		" %s boot stg %08X img resp %08X chk %08X %08X %08X\n",
		__func__, flags[0], flags[1], flags[2], flags[3], flags[4]);
}

int ring_image_db(struct btpcie_endpoint *ep, u32 value)
{
	int ret = 0;
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;

	dev_dbg(dev, " %s reg %x, btdev at %d\n",
		__func__, ep->image_db.reg, btdev?btdev->state : -1);

	if (!btdev || btdev->state == BTPCIE_IPC_RUNNING ||
		btdev->state == BTPCIE_IPC_STOPPING) {
		ret = ep->image_db.ring(&ep->image_db, value);
		dev_dbg(dev, "!ipc image db <- %X\n", value);
	}
	return ret;
}


int ring_ipc_ctrl(struct btpcie_endpoint *ep, u32 value)
{
	int ret = 0;
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;

	if (!btdev || btdev->state == BTPCIE_IPC_RUNNING ||
		btdev->state == BTPCIE_IPC_STARTING ||
		btdev->state == BTPCIE_IPC_STOPPING) {
		ret = ep->ipc_ctl_db.ring(&ep->ipc_ctl_db, value);
		dev_dbg(dev, "!ipc control db <- %X\n", value);
	}
	return ret;
}


int ring_sleep_ctrl(struct btpcie_endpoint *ep, u32 value)
{
	int ret = 0;
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;

	if (!btdev || btdev->state == BTPCIE_IPC_RUNNING
		 || btdev->state == BTPCIE_IPC_STOPPING) {
		ret = ep->sleep_ctl_db.ring(&ep->sleep_ctl_db, value);
		dev_dbg(dev, "!sleep control db <- %X\n", value);
	}
	return ret;
}

/**
 * Check FW Signing flags
 */
static int btpcie_secure_boot(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	const u32 fw_sign_offset = 0x44; /* offset to FW signing flags */
	const u32 base = 0x18011000;
	const u32 bt_otp_offset = 0x4fc;
	void __iomem *addr;
	u32 value = 0UL;
	int rc = 0;

	dev_dbg(dev, "+%s %X %d\n", __func__, ep->chip_id, ep->rev_id);

	if (!ep->mflags.sboot)
		goto out;

	dev_dbg(dev, " %s base 0x%08x otp 0x%03x sign 0x%03x",
		__func__, base, bt_otp_offset, fw_sign_offset);

	/* FIXME: Use higher level API instead */
	addr = ep->tcm.va + (0xffffff & (base + bt_otp_offset + fw_sign_offset));
	pci_write_config_dword(ep->pdev, PCIE2_BAR1_WIN, WLBP_BASE_ADDRESS);
	value = ioread32(addr);
	dev_dbg(dev, " %s: 0x%016llx 0x%x\n", __func__, (u64)addr, value);
	pci_write_config_dword(ep->pdev, PCIE2_BAR1_WIN, ep->base);

	/* if OTP isn't programmed ... */
	if (!rc && !value)
		value = ep->mflags.sboot;

	/* As per Oly request: use DEV-signed fw even if key select is 0x0 */
	if (!value)
		value = 0x1;

out:
	ep->sboot_flags = (rc ? 0UL : ((0x3 << 17) & value));
	ep->sboot_flags >>= 17;

	dev_dbg(dev, "-%s: %d flags %02X\n", __func__, rc, ep->sboot_flags);
	return rc;
}


static void btpcie_chip_id(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	u32 value;

	value = btpcie_common_read32(ep, PCIE_CHIP_ID);
	ep->chip_id	= 0xFFFF & value;
	ep->rev_id	= 0xF & (value >> 16);
	ep->pkg_opt	= 0xF & (value >> 20);
	ep->chip_type	= 0xFF & (value >> 24);

	dev_dbg(dev, " %08X: chip id %04X rev_id %X pkg %X type %2X\n",
		value,
		ep->chip_id,
		ep->rev_id,
		ep->pkg_opt,
		ep->chip_type);
}

static int ring_fixed_db(struct btpcie_doorbell *db, u32 index)
{
	struct btpcie_endpoint *ep = db->ep;

	btpcie_enum_write32(ep, db->reg, index);
	dev_dbg(&ep->pdev->dev, "!db@ 0x%03X v %08X\n", db->reg, index);

	return 0;
}

static int ring_enum_doorbell(struct btpcie_doorbell *db, u32 index)
{
	struct btpcie_endpoint *ep = db->ep;
	struct device *dev = &ep->pdev->dev;
	u32 value, vector;

	vector = (db->vec << 8);
	value = (index << 16) | vector | 0x20;
	btpcie_enum_write32(ep, db->reg, value);
	dev_dbg(dev, "!db@ 0x%03X/%02X v %08X\n", db->reg, db->vec, value);

	return 0;
}

static int boot_handler(int irq, struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;

	ep->boot.stage = read_boot_stage(ep);
	dev_dbg(dev, "@%s %lu\n", __func__, ep->boot.stage);

	if (ep->boot.stage < 0)
		return -EIO;

	if (test_and_clear_bit(ep->boot.stage, &ep->boot.flags)) {
		/* Ensure atomic bit clear is visible before waking waiters.
		 *
		 * Threads waiting on specific boot stage bits will check the
		 * bit state after waking. The smp_mb__after_atomic() ensures
		 * the test_and_clear_bit() completes and is visible to all
		 * CPUs before we wake waiters.
		 *
		 * Use smp_mb__after_atomic() for full barrier after atomic op.
		 */
		smp_mb__after_atomic();
		wake_up_bit(&ep->boot.flags, ep->boot.stage);
	}

	return 0;
}

/**
 * IPC FSM Handling
 */
static int fsm_to_init(struct btdev *btdev);
static int fsm_to_running(struct btdev *btdev);
static int fsm_to_error(struct btdev *btdev);
static int fsm_to_quiesce(struct btdev *btdev);
static int fsm_to_unquiesce(struct btdev *btdev);
static int fsm_complete_io(struct btdev *btdev);

typedef int (*fsm_tran_cb)(struct btdev *);

static const fsm_tran_cb fsm_tran[6][6] = {
/*           UNI       INI            RUN        REC       ERR            QUI       */
/* UNI */ {  NULL, fsm_to_init,       NULL,                NULL,         NULL       },
/* INI */ {  NULL,    NULL,     fsm_to_running,  NULL,     NULL,         NULL       },
/* RUN */ {  NULL,    NULL,     fsm_complete_io, NULL, fsm_to_error, fsm_to_quiesce },
/* ERR */ {  NULL,    NULL,           NULL,      NULL,     NULL,         NULL       },
/* ERR */ {  NULL,    NULL,           NULL,      NULL,     NULL,         NULL       },
/* QUI */ {  NULL,    NULL,     fsm_to_unquiesce,NULL,     NULL,         NULL       },
};

static int fsm_to_init(struct btdev *btdev)
{
	btdev->ipc_fsm.status = IPCS_INIT;
	return 0;
}

static int fsm_to_running(struct btdev *btdev)
{
	btdev->ipc_fsm.status = IPCS_RUNNING;

	/* Ensure FSM status write is visible before queuing work.
	 *
	 * The work handler (ipc_fsm_2_running) will check the FSM status
	 * and other threads may also check it to determine system state.
	 * We must ensure the status update is visible to all CPUs before
	 * the work is queued, otherwise the work handler or other threads
	 * might see stale FSM status.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization.
	 */
	smp_wmb();
	queue_delayed_work(btdev->ep->sm_wq, &btdev->fsm_2_running, 0);
	return 0;
}

static int fsm_to_error(struct btdev *btdev)
{
	btdev->ipc_fsm.status = IPCS_ERROR;

	/* Ensure FSM status write is visible before waking waiters.
	 *
	 * Threads waiting on ipc_fsm.waitq will check the FSM status
	 * after waking. We must ensure the status update is visible
	 * before the wake-up, otherwise waiters might see stale status
	 * and make incorrect decisions.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization.
	 */
	smp_wmb();
	wake_up_interruptible(&btdev->ipc_fsm.waitq);
	return 0;
}

static int fsm_to_quiesce(struct btdev *btdev)
{
	btdev->ipc_fsm.status = IPCS_QUIESCE;

	/* Ensure FSM status write is visible before waking waiters.
	 *
	 * Threads waiting on ipc_fsm.waitq will check the FSM status
	 * after waking. We must ensure the status update is visible
	 * before the wake-up, otherwise waiters might see stale status.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization.
	 */
	smp_wmb();
	wake_up_interruptible(&btdev->ipc_fsm.waitq);
	return 0;
}

static int fsm_to_unquiesce(struct btdev *btdev)
{
	btdev->ipc_fsm.status = IPCS_RUNNING;

	/* Ensure FSM status write is visible before waking waiters.
	 *
	 * Threads waiting on ipc_fsm.waitq will check the FSM status
	 * after waking. We must ensure the status update is visible
	 * before the wake-up, otherwise waiters might see stale status.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization.
	 */
	smp_wmb();
	wake_up_interruptible(&btdev->ipc_fsm.waitq);
	return 0;
}

static int fsm_complete_io(struct btdev *btdev)
{
	ipc_schedule_completion(btdev);
	return 0;
}

/*
 * Interrupt handler for IPC State machine
 */
static int ipc_fsm_handler(int irq, struct btpcie_endpoint *ep)
{
	u32 ipc_status;
	u32 sleep_notif;
	struct btdev *btdev = ep->btdev;
	struct device *dev;
	struct bcm_periph_info *pi = (struct bcm_periph_info *)btdev->pi.va;
	fsm_tran_cb fsm_tran_callback = NULL;

	BUG_ON(btdev == NULL);
	dev = btdev->dev;

	if (le32_to_cpu(pi->boot_stage) == BS_ABORT_HANDLER) {
		int coredump_stage = atomic_read(&ep->coredump_stage);

		ep->img_resp = btpcie_btbp_read32(ep, ep->mmio_regs.image_response);

		/* if image response is set to IR_COREDUMP OR push coredump
		 * process is already started then perform push coredump else
		 * pull coredump
		 */
		if (ep->img_resp == IR_COREDUMP || 0 != coredump_stage)
			ep->pull_coredump = false;
		else
			ep->pull_coredump = true;

		atomic_set(&btdev->p_sleep_state, 0);

		/* Ensure sleep state write is visible before queuing coredump work.
	 	*
	 	* The coredump handler will check the sleep state and other system
	 	* state to determine how to proceed. We must ensure the sleep state
	 	* update is visible before the work is queued, otherwise the handler
	 	* might see stale state.
	 	*
	 	* Use smp_wmb() for CPU-to-CPU synchronization.
	 	*/
		smp_wmb();
		queue_delayed_work(ep->sm_wq, &ep->coredump_handler, 0);

		return 0;
	}

	if (btdev->ipc_fsm.status == IPCS_RUNNING) {
		/*
		 * The order of Sleeo Notification update and MSI was changed
		 * to mitigate race condition. This is to support it on the
		 * host side.
		 */
		enum sleep_state h_state = atomic_read(&btdev->h_sleep_state);

		if (h_state == SS_HOST_SLEEP_WAIT)
			udelay(30);

		ipc_status = le32_to_cpu(pi->ipc_status);
		sleep_notif = le32_to_cpu(pi->sleep_notif);
	} else {
		ipc_status = btpcie_btbp_read32(ep, ep->mmio_regs.ipc_status);
		sleep_notif = btpcie_btbp_read32(ep, ep->mmio_regs.sleep_notify);
	}

	if (chk_sleep_wake(btdev, sleep_notif) != SS_ACTIVE)
		return 0;

	dev_dbg(dev, " %s %d -> %d\n", __func__, btdev->ipc_fsm.status, ipc_status);

	fsm_tran_callback = fsm_tran[btdev->ipc_fsm.status][ipc_status];

	if (fsm_tran_callback)
		fsm_tran_callback(btdev);

	wake_up_interruptible(&btdev->ipc_fsm.waitq);
	return 0;
}

enum sleep_state chk_sleep_wake(struct btdev *btdev, const u32 to)
{
	enum sleep_state p_state = atomic_read(&btdev->p_sleep_state);
	enum sleep_state h_state = atomic_read(&btdev->h_sleep_state);
	struct device *dev = btdev->dev;

	/* dev_info(dev, "+%s h:%d p:%d : %d\n", __func__, h_state, p_state, to);*/

	switch (p_state) {
	case SS_ACTIVE:
		if (to == SS_PERIPH_SLEEP) {
			atomic_set(&btdev->p_sleep_state, to);
			ring_sleep_ctrl(btdev->ep, to);
			dev_dbg(dev, " %s p:%d -> %d\n", __func__, p_state, to);
		}
		break;

	case SS_HOST_SLEEP:
	case SS_PERIPH_SLEEP:
	case SS_WAKE_WAIT:
		if (to == SS_ACTIVE) {
			atomic_set(&btdev->p_sleep_state, to);
			ring_sleep_ctrl(btdev->ep, to);
			dev_dbg(dev, " %s p:%d -> %d\n", __func__, p_state, to);
		}
		break;

	default:
		break;
	}

	switch (h_state) {
	case SS_HOST_SLEEP_WAIT:
		if (to == SS_HOST_SLEEP) {
			atomic_set(&btdev->h_sleep_state, to);
			atomic_set(&btdev->p_sleep_state, to);
			dev_dbg(dev, " %s h:%d -> %d\n", __func__, h_state, to);
		}
		break;

	case SS_WAKE_WAIT:
		if (to == SS_ACTIVE) {
			atomic_set(&btdev->h_sleep_state, to);
			dev_dbg(dev, " %s h:%d -> %d\n", __func__, h_state, to);
		}
		break;

	default:
		break;
	}

	/* Ensure all sleep state updates are visible before waking waiters.
	 *
	 * Threads waiting on sleep_waitq will check sleep state variables
	 * (p_sleep_state, etc.) after waking to determine the current sleep
	 * state. We must ensure all state updates are visible before the
	 * wake-up, otherwise waiters might see inconsistent state.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization.
	 */
	smp_wmb();
	wake_up_interruptible(&btdev->sleep_waitq);

/*
 *	dev_info(dev, "-%s h:%d p:%d\n", __func__,
 *	atomic_read(&btdev->h_sleep_state),
 *	atomic_read(&btdev->p_sleep_state));
 */
	return h_state;
}


static irqreturn_t ipc_single_msi(int irq, void *ctx)
{
	struct btpcie_endpoint *ep = ctx;

	dev_dbg(&ep->pdev->dev, "!%s %d\n", __func__, irq);

	if (likely(ep->msi0_handler))
		ep->msi0_handler(irq, ep);

	return IRQ_HANDLED;
}

#define UNCORR_ERROR_STATUS	0x104
#define UNSUPP_REQUEST_BIT	20

static void reset_ur_error(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	unsigned long value;

	pci_read_config_dword(ep->pdev, UNCORR_ERROR_STATUS, (u32 *)&value);
	dev_dbg(dev, " %s %08lX\n", __func__, value);
	set_bit(UNSUPP_REQUEST_BIT, &value);
	pci_write_config_dword(ep->pdev, UNCORR_ERROR_STATUS, value);
}


#define INT_MASK_REG	0xC14
#define DB4_H2D0_BIT	16

/*
 * F0 FLR implementation + various WARs
 *
 */
#define FORCE_FAIL			3
#define PCIE_FLR_CAPAB_BIT		28
#define PCIE_FL_RESET_BIT		15
#define PCIE_SSRESET_DISABLE_BIT	14
#define PCIE_SSRESET_STATUS_BIT		13
#define PCIE_DISABLE_RESET_ON_SSRESET	15
#define PCIE_DISABLE_RESET_ON_BPRESET   16
#define PCIE_DISABLE_M2M_RESET_ON_SSRESET	19

static void enable_bus_mem(struct btpcie_endpoint *ep)
{
	unsigned long v;
	const u32 COMMAND_REG = 0x4;

	pci_read_config_dword(ep->pdev, COMMAND_REG, (u32 *)&v);
	set_bit(1, &v); /* enable mem space */
	set_bit(2, &v); /* enable bus master */
	pci_write_config_dword(ep->pdev, COMMAND_REG, v);
}

int btpcie_flr(struct btpcie_endpoint *ep, long flags)
{
	int retry = 10;
	struct device *dev = &ep->pdev->dev;
	struct btdev *btdev = ep->btdev;
	unsigned long value;

	const u32 DEV_CAP = 0xB0;

	/* check FLR capability */
	pci_read_config_dword(ep->pdev, DEV_CAP, (u32 *)&value);
	if (!test_bit(PCIE_FLR_CAPAB_BIT, &value)) {
		dev_err(dev, " device is not FLR capable\n");
		return -EINVAL;
	}
	dev_dbg(dev, " %s device is FLR capable\n", __func__);

	pci_read_config_dword(ep->pdev, PCIE2_DEVICE_CTRL, (u32 *)&value);

	/* stop virtual btdev */
	if (btdev != NULL) {
		ipc_set_ipc_state(ep->btdev, BTPCIE_IPC_STOPPING);
		ipc_set_ipc_state(ep->btdev, BTPCIE_IPC_STOPPED);
	}

	/* Perform FLR: Set bit 15 at PCIE2_DEVICE_CTRL */
	dev_dbg(dev, " %s @%08x = %08lx\n", __func__, PCIE2_DEVICE_CTRL, value);
	set_bit(PCIE_FL_RESET_BIT, &value);
	pci_write_config_dword(ep->pdev, PCIE2_DEVICE_CTRL, value);
	dev_dbg(dev, " %s @%08x < %08lx\n", __func__, PCIE2_DEVICE_CTRL, value);

	btpcie_delay(flr_delay);

	/* Enable bus master and mem space */
	enable_bus_mem(ep);

	if (flags == FORCE_FAIL) {
		pci_read_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL,
			(u32 *)&value);
		dev_dbg(dev, " %s @%08x = %08lx\n", __func__,
			PCIE2_CFG_SUBSYSTEM_CONTROL, value);

		dev_dbg(dev, " set PCIE_SSRESET_DISABLE_BIT\n");
		set_bit(PCIE_SSRESET_DISABLE_BIT, &value);
		pci_write_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL, value);

		pci_read_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL,
			(u32 *)&value);
		dev_dbg(dev, " %s @%08x = %08lx\n", __func__,
			PCIE2_CFG_SUBSYSTEM_CONTROL, value);
	}

	/* Clear bit 15 at PCIE2_DEVICE_CTRL */
	clear_bit(PCIE_FL_RESET_BIT, &value);
	pci_write_config_dword(ep->pdev, PCIE2_DEVICE_CTRL, value);
	dev_dbg(dev, " %s @%08x < %08lx\n", __func__, PCIE2_DEVICE_CTRL, value);

	/* Wait for SSResetStatus (bit 13) at SubSystemControl reg  */
	do {
		pci_read_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL,
			(u32 *)&value);
		if (!test_bit(PCIE_SSRESET_STATUS_BIT, &value))
			break;
		btpcie_delay(10);
	} while (retry--);

	if (test_bit(PCIE_SSRESET_STATUS_BIT, &value)) {
		dev_err(dev, " SSResetStatus isn't cleared\n");
		return -EINVAL;
	}
	dev_dbg(dev, " %s @%08x = %08lx\n", __func__,
		PCIE2_CFG_SUBSYSTEM_CONTROL, value);

	chk_pwrstatus(ep);

	btpcie_delay(30);

	return 0;
}

#define	BLOB_CPU	(0x1<<0)
#define	BLOB_SRAM	(0x1<<1)
#define	BLOB_RAM	(0x1<<2)
#define	BLOB_PCIE_REGS	(0x1<<3)
#define	BLOB_BT_REGS	(0x1<<4)
#define COREDUMP_HEADER (0x100)

struct title_rec {
	u32	attr;
	u32	size;
	u32	addr;
	u32	offset;
	u32	bt_addr;
	u32	reserved;
};

static int
update_image_block(struct btpcie_endpoint *ep, u32 off, struct title_rec *title)
{
	u32 i;
	void *dst = ep->snapshot.va + off;

	u32 src = title->addr;

	for (i = 0; i < title->size; ++i)
		btpcie_btbp_read8(ep, src++, dst++);

	return 0;
}


enum hrtimer_restart planb_timer_expired(struct hrtimer *timer)
{
	struct planb_timer *pbt = container_of(timer, struct planb_timer, timer);
	struct btdev *btdev = pbt->btdev;
	struct btpcie_endpoint *ep = btdev->ep;

	queue_delayed_work(ep->sm_wq, &pbt->on_expire_w, 0);
	return HRTIMER_NORESTART;
}

void planb_dpc(struct work_struct *work)
{
	struct planb_timer *pbt = container_of(work, struct planb_timer,
					       on_expire_w.work);
	struct btdev *btdev = pbt->btdev;

	btpcie_pull_coredump(btdev->ep);
}

int start_planb_timer(struct btdev *btdev, unsigned int delay)
{
	struct planb_timer *pbt = &btdev->pb_timer;

	/* check if planb is already invoked... */
	if (atomic_read(&btdev->planb_cd_on) != 0)
		return 0;

	pbt->delay = ktime_set(0, (u64)(delay * 1000));
	pbt->btdev = btdev;
	hrtimer_start(&pbt->timer, pbt->delay, HRTIMER_MODE_REL);
	return 0;
}


int cancel_planb_timer(struct btdev *btdev)
{
	if (!btdev || !hrtimer_active(&btdev->pb_timer.timer))
		return 0;

	return hrtimer_cancel(&btdev->pb_timer.timer);
}

/*
 * dumps following register before attempting pulling a coredump
 * 0x1800002c - chip status
 * 0x1801260c - ResourceState
 * 0x180001e0 - ClockCtlStatus
 * 0x180001e8 - PowerControl
 * 0x18002c10 - IntStatus
 * 0x18002c14 - IntMask
 * 0x18002174 - doorbell link
 */

#define CHIP_STATUS		0x02c
#define CLOCK_CTL_STATUS	0xA08	/* 0x1e0 */
#define POWER_CONTROL		0xA0C	/* 0x1e8 */
#define INTR_STATUS_DAR		0xA10	/* 0xC10 */

#define RESOURCE_STATE		0x1801260c

#define AHB_IN_RESET		(0x1 <<  9)
#define CM4_IN_RESET		(0x1 << 10)
#define MAIN_POWER		(0x1 << 11)


struct __reg_reader {
	u32 (*read)(struct btpcie_endpoint *ep, int off);
	u32 offset;
	u32 value;
	char *desc;
} reg_reader[] = {
	{ btpcie_common_read32, CHIP_STATUS, 0UL, "ChipStatus" },
	{ btpcie_comreg_read32, CLOCK_CTL_STATUS, 0UL, "ClockCtlStatus" },
	{ btpcie_comreg_read32, POWER_CONTROL, 0UL, "PowerControl" },
	/* { btpcie_btbp_read32, RESOURCE_STATE, 0UL, "PMU Resource State" }, */
	{ btpcie_comreg_read32, INTR_STATUS_DAR, 0UL, "IntStatus" },
	{ btpcie_enum_read32, INTR_MASK, 0UL, "IntMask" },
	{ btpcie_enum_read32, DOORBELL_LINK_REG_ENUM, 0UL, "Doorbell Link" },
};

static int read_aux_registers(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	u32 chip_status;
	int i, rc;

	for (i = 0; i < ARRAY_SIZE(reg_reader); ++i) {
		struct __reg_reader *r = &reg_reader[i];

		r->value = r->read(ep, r->offset);
		dev_info(dev, "%s %20s : 0x%08x\n", __func__, r->desc, r->value);
	}

	chip_status = reg_reader[0].value;
	rc = ((!(chip_status & AHB_IN_RESET)) ||
	      (!(chip_status & CM4_IN_RESET)) ||
	      (!(chip_status & MAIN_POWER)))
	   ? -EIO : 0;

	return rc;

}

static DEFINE_MUTEX(pullcd_lock);
int btpcie_pull_coredump(struct btpcie_endpoint *ep)
{
	struct device *dev;
	u32 addr;
	u32 rc = 0, i, nr, size, reason, lr;

	void *blob;
	u32 blob_off;

	dev = &ep->pdev->dev;

	mutex_lock(&pullcd_lock);
	rc = read_aux_registers(ep);
	if (rc) {
		dev_warn(dev, " %s cannot pull coredump\n", __func__);
		goto unlock;
	}

	addr = btpcie_btbp_read32(ep, ep->mmio_regs.coredump_addr);
	dev_dbg(dev, " %s addr %x\n", __func__, addr);

	nr = btpcie_btbp_read32(ep, addr + 0x00);
	nr &= 0xFF;
	size = btpcie_btbp_read32(ep, addr + 0x04);
	reason = btpcie_btbp_read32(ep, addr + 0x08);
	lr = btpcie_btbp_read32(ep, addr + 0x0C);

	dev_dbg(dev, " %s nr %x sz %x reason %x lr %x\n", __func__,
		nr, size, reason, lr);

	/* total length less header */
	size += COREDUMP_HEADER;
	rc = ipc_alloc_snapshot(ep, size);

	if (rc)
		goto unlock;

	if (ep->btdev)
		atomic_set(&ep->btdev->planb_cd_on, 1);

	blob = ep->snapshot.va;

	*(u8 *) (blob)       = (u8)nr;
	*(u32 *)(blob + 0x04) = size;
	*(u32 *)(blob + 0x08) = reason;
	*(u32 *)(blob + 0x0C) = lr;

	blob += 4 * sizeof(u32);
	blob_off = 0x100; /* first block offset */

	for (i = 0, addr += 4 * sizeof(u32); i < nr; ++i) {
		struct title_rec title;

		title.attr = btpcie_btbp_read32(ep, addr + 0x00);
		/* Skip dumping PCIe register */
		if (title.attr == 0x8)
			continue;
		title.size = btpcie_btbp_read32(ep, addr + 0x04);
		title.addr = btpcie_btbp_read32(ep, addr + 0x08);
		title.bt_addr = btpcie_btbp_read32(ep, addr + 0x0C);
		title.reserved = btpcie_btbp_read32(ep, addr + 0x10);

		title.offset = blob_off;

		memcpy(blob, &title, sizeof(title));
		blob += sizeof(title);

		dev_dbg(dev, " %s attr %x sz %x addr %x\n",
			__func__,
			title.attr,
			title.size,
			title.addr);

		rc = update_image_block(ep, blob_off, &title);
		if (rc)
			goto unlock;

		addr += sizeof(title);
		blob_off += title.size;
	}

unlock:
	mutex_unlock(&pullcd_lock);

	if (ep->btdev)
		atomic_set(&ep->btdev->planb_cd_on, 0);

	return rc;
}

static void btpcie_disable_msi(struct btpcie_endpoint *ep)
{
	struct pci_dev *pdev;

	if (!ep)
		return;

	pdev = ep->pdev;
	free_irq(pdev->irq, ep);
	pci_disable_msi(pdev);
}

static int btpcie_enable_msi(struct btpcie_endpoint *ep)
{
	int rc;
	struct device *dev;
	struct pci_dev *pdev;

	if (!ep)
		return -ENODEV;

	pdev = ep->pdev;
	dev = &pdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	pci_set_master(pdev);

	rc = pci_enable_msi(pdev);
	if (unlikely(rc)) {
		dev_err(dev, " %s failed to allocate msi entry", __func__);
		return rc;
	}

	rc = request_irq(pdev->irq, ipc_single_msi, 0, DRV_MODULE_NAME, ep);
	if (unlikely(rc)) {
		dev_err(dev, " %s disable msi", __func__);
		pci_disable_msi(pdev);
	}

	dev_dbg(dev, "-%s %d %d\n", __func__, rc, pdev->irq);
	return rc;
}

void ipc_write_image(struct btpcie_endpoint *ep, u64 handle, ssize_t size,
		     int db_val)
{
	struct device *dev = &ep->pdev->dev;

	btpcie_btbp_write32(ep, ep->mmio_regs.image_address + 4, handle >> 32);
	btpcie_btbp_write32(ep, ep->mmio_regs.image_address, handle & 0xffffffff);
	btpcie_btbp_write32(ep, ep->mmio_regs.image_size, size);
	dev_dbg(dev, " image addr %016llx size %08lx\n", handle, size);
	ring_image_db(ep, db_val);
}

static void init_static_doorbells(struct btpcie_endpoint *ep)
{
	memset(&ep->image_db, 0, sizeof(ep->image_db));
	ep->image_db.reg	= IMAGE_DOORBELL;
	ep->image_db.ep		= ep;
	ep->image_db.ring	= ring_fixed_db;

	memset(&ep->ipc_ctl_db, 0, sizeof(ep->ipc_ctl_db));
	ep->ipc_ctl_db.reg	= IPC_CONTROL_DOORBELL;
	ep->ipc_ctl_db.ep	= ep;
	ep->ipc_ctl_db.ring	= ring_fixed_db;

	memset(&ep->sleep_ctl_db, 0, sizeof(ep->sleep_ctl_db));
	ep->sleep_ctl_db.reg	= SLEEP_CONTROL_DOORBELL;
	ep->sleep_ctl_db.ep	= ep;
	ep->sleep_ctl_db.ring	= ring_fixed_db;

}

static void init_enum_doorbells(struct btpcie_endpoint *ep)
{
	int i;
	struct device *dev = &ep->pdev->dev;

	dev_dbg(dev, " %s using linked db\n", __func__);

	memset(&ep->db, 0, sizeof(struct btpcie_doorbell) * RB_ID_MAX);
	for (i = 0; i < RB_ID_MAX; ++i) {
		ep->db[i].vec	= i;
		ep->db[i].reg	= DOORBELL_LINK_REG_ENUM;
		ep->db[i].ep	= ep;
		ep->db[i].ring	= ring_enum_doorbell;
	}

	ep->db[DB_VEC6].reg	= SCO_DOORBELL;
	ep->db[DB_VEC6].ep	= ep;
	ep->db[DB_VEC6].ring	= ring_fixed_db;

	/* Confirm BRCM host */
	set_bit(CONFIRM_BRCM_HOST, &ep->cap);
	/* confirm using linked doorbells */
	set_bit(CAP_REQ_DB_MAPPING, &ep->cap);
	btpcie_btbp_write32(ep, ep->mmio_regs.cap_flags, ep->cap);
	dev_dbg(dev, " %s confirmed %lx\n", __func__, ep->fw_custom_flags);
}

static int ipc_boot(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	long expect = BS_ROM;
	struct __snapshot img = {0};
	int rc = 0;

	dev_dbg(dev, "+%s\n", __func__);

	ep->msi0_handler = boot_handler;

	/* btpcie_enum_write32(ep, 0x154, 0); */
	/* dev_dbg(dev, "!db@ 0x154\n"); */

	/* btpcie_delay(25); */
	ep->boot.stage = read_boot_stage(ep);

check_expected:

	if (expect != ep->boot.stage) {
		dev_err(dev, " %s expects %lx read %lx", __func__, expect,
			ep->boot.stage);
		rc = -ENODEV;
		goto done;
	}

	switch (ep->boot.stage) {
	case BS_ROM:
		rc = request_image(ep, &img);
		if (rc)
			break;

		/* set expectation and ring the image doorbell */
		expect = BS_OS;
		set_bit(expect, &ep->boot.flags);
		ipc_write_image(ep, img.dma_addr, img.size, BS_SECONDARY);

		/* wait for fw download to complete */
		rc = wait_on_bit_timeout(&ep->boot.flags, expect,
					 TASK_INTERRUPTIBLE,
					 IPC_BOOT_TIMEOUT);
		if (rc) {
			dev_err(dev, " %s fw download time out", __func__);
			goto done;
		}

		/* all is good, check boot stage update */
		goto check_expected;

	case BS_OS:
		rc = 0;
		break;

	case BS_ABORT_HANDLER:
	/* case BS_ERROR: */
		rc = -EINVAL;
		break;
	}

	if (rc)
		goto done;

	rc = ep->boot.stage;

done:
	release_image(ep, &img);
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static int acquire_bars(struct btpcie_endpoint *ep)
{
	int rc;
	struct pci_dev *pdev = ep->pdev;
	struct device *dev = &pdev->dev;

	/* Sanity check */
	if (!(pci_resource_flags(pdev, 0) & IORESOURCE_MEM) ||
	    !(pci_resource_flags(pdev, 2) & IORESOURCE_MEM)) {
		dev_err(&pdev->dev, " incorrect BAR configs\n");
		rc =  -ENODEV;
		goto err_out;
	}

	rc = pci_request_regions(pdev, DRV_MODULE_NAME);
	if (rc) {
		dev_err(&pdev->dev, " failed to obtain PCI resources\n");
		goto err_out;
	}

	ep->regs.phy = pci_resource_start(pdev, 0);
	ep->regs.size = pci_resource_len(pdev, 0);
	ep->regs.flags = pci_resource_flags(pdev, 0);
	ep->regs.va = pcim_iomap(pdev, 0, 0);
	if (unlikely(ep->regs.va == NULL)) {
		dev_err(dev, "cannot map bar0\n");
		goto err_out;
	}

	ep->tcm.phy = pci_resource_start(pdev, 2);
	ep->tcm.size = pci_resource_len(pdev, 2);
	ep->tcm.flags = pci_resource_flags(pdev, 2);
	ep->tcm.va = pcim_iomap(pdev, 2, 0);
	if (unlikely(ep->tcm.va == NULL)) {
		dev_err(dev, " %s cannot map bar1\n", __func__);
		goto err_out;
	}

	dbg_report_bars(ep);

	pci_write_config_dword(ep->pdev, PCIE2_BAR1_WIN, BTBP_BASE_ADDRESS);
	btpcie_chip_id(ep);
	btpcie_secure_boot(ep);

err_out:
	return rc;
}

static void release_bars(struct btpcie_endpoint *ep)
{
	struct pci_dev *pdev = ep->pdev;
	const bool exists = (ep->regs.va) || (ep->tcm.va);

	/* dev_dbg(&pdev->dev, "@%s\n", __func__); */

	if (ep->regs.va) {
		pcim_iounmap(pdev, ep->regs.va);
		ep->regs.va = NULL;
	}

	if (ep->tcm.va) {
		pcim_iounmap(pdev, ep->tcm.va);
		ep->tcm.va = NULL;
	}

	if (exists)
		pci_release_regions(pdev);
}


static int btpcie_init_pci_dev(struct btpcie_endpoint *ep)
{
	int rc = 0;
	unsigned long value;
	struct device *dev = &ep->pdev->dev;

	dev_dbg(dev, "+%s", __func__);

	rc = pci_enable_device(ep->pdev);
	if (rc) {
		dev_err(dev, " %s: enable device failed %d\n", __func__, rc);
		goto err_out;
	}

	rc = acquire_bars(ep);
	if (rc)
		goto err_out_release;

	rc = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
	if (rc)
		rc = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (rc) {
		dev_err(dev, " %s cannot set dma mask %d\n", __func__, rc);
		rc = -ENODEV;
		goto err_out_release;
	}

	init_mmio(ep, MMIO_BASE_ADDRESS_4390);

	pci_read_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL,
		       (u32 *)&value);
	/* prevent enum space reset by other function FLR */
	set_bit(PCIE_DISABLE_RESET_ON_BPRESET, &value);
	/*set_bit(PCIE_DISABLE_RESET_ON_SSRESET, &value);*/
	pci_write_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL, value);

	if (do_flr != 0)
		rc = btpcie_flr(ep, 0);

	if (rc)
		goto err_out;

	pci_set_master(ep->pdev);

	rc = btpcie_enable_msi(ep);
	if (rc)
		goto err_out_unmap;

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return 0;

err_out_unmap:
	release_bars(ep);
#if LINUX_VERSION_CODE <= KERNEL_VERSION(5, 11, 12)
	pci_disable_pcie_error_reporting(ep->pdev);
#else
/* TODO: */
#endif

err_out_release:
	pci_disable_device(ep->pdev);
	pci_release_regions(ep->pdev);

err_out:
	dev_dbg(&ep->pdev->dev, "-%s %d\n", __func__, rc);
	return rc;
}


static void btpcie_release_pci_dev(struct btpcie_endpoint *ep)
{
	dev_dbg(&ep->pdev->dev, "+%s\n", __func__);

	rm_dbg(ep);

	btpcie_disable_msi(ep);
	release_bars(ep);
	pci_disable_device(ep->pdev);

	dev_dbg(&ep->pdev->dev, "-%s\n", __func__);
}

/*
 * Execute btpcie init: fw download, boot protocol and ipc init ...
 * The sequence can also call for FLR before attempting to download
 * firmware patch
 *
 * param `suppress` supresses sending FLR before downloading FW
 */
static int btpcie_init_ipc(struct btpcie_endpoint *ep)
{
	int rc = 0;
	struct device *dev = &ep->pdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	ep->msi0_handler = boot_handler;

	rc = ipc_boot(ep);
	if (rc < 0) {
		btpcie_pull_coredump(ep);
		write_coredump(dev, ep->snapshot.va, ep->snapshot.size);
		goto out;
	}

	/* bail out if boot failed */
	if (rc != BS_OS)
		goto out;

	ep->capability = btpcie_btbp_read32(ep, ep->mmio_regs.capability);
	dev_dbg(dev, " %s capability 0x%08lx\n", __func__, ep->capability);

	WARN_ON(!test_bit(CONFIG_BRCM_IPC_SUPPORT, &ep->capability));

	init_enum_doorbells(ep);

	/* confirm brcm ipc */
	set_bit(BRCM_IPC_SUPPORT, &ep->cap);
	btpcie_btbp_write32(ep, ep->mmio_regs.cap_flags, ep->cap);

	/* create ipc if booting succeded */
	rc = bcm_create_ipc(ep);
	if (rc)
		goto out;

	/* Reset image response code */
	ep->img_resp = 0;

	/* Start processing ipc event */
	ep->msi0_handler = ipc_fsm_handler;

	/* Ensure handler pointer write is visible before activating IPC.
	 *
	 * Once we call ipc_activate(), interrupts may start arriving.
	 * We must ensure the handler pointer is visible to all CPUs
	 * (especially the one handling interrupts) before we activate
	 * IPC, otherwise an interrupt might arrive with a NULL or
	 * stale handler pointer.
	 *
	 * Use smp_wmb() for CPU-to-CPU synchronization of the function
	 * pointer write.
	 */
	smp_wmb();

	/* Transition to Running state */
	ipc_activate(ep->btdev);

out:
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static int btpcie_probe(struct pci_dev *pdev, const struct pci_device_id *ent)
{
	int err = 0;
	struct btpcie_endpoint *ep;
	struct device *dev = &pdev->dev;

	dev_info(dev, "+%s for %s\n", __func__, dev_name(dev));

	ep = devm_kzalloc(dev, sizeof(*ep), GFP_KERNEL);
	if (ep == NULL)
		return -ENOMEM;

	ep->reason = KTR_DEFAULT;
	ep->btdev = NULL;
	ep->pdev = pdev;

	ep->mflags.mode = mode;
	ep->mflags.sboot = sboot;
	ep->mflags.spinel = spinel;
	ep->mflags.dbg_buf_sz = dbg_buf;
	ep->mflags.padding = padding;
	ep->mflags.q_on_rm = q_on_rm;
	ep->base = BTBP_BASE_ADDRESS;
	ep->mflags.pkt_trc = &pkt_trc;

	INIT_DELAYED_WORK(&ep->coredump_handler, ipc_coredump);
	spin_lock_init(&ep->coredump_lock);

	/* Host is trying to discover different functions and tries to read cfg
	 * registers in function 0-7. Because function 2-7 are not there, the UR
	 * bit gets set. Host should clear this bit
	 */
	reset_ur_error(ep);

	dev_set_drvdata(dev, ep);

	err = btpcie_init_pci_dev(ep);
	if (err)
		goto err_out_free;

	init_static_doorbells(ep);

	/* create driver's debugfs */
	err = create_dbg(ep, THIS_MODULE->name);
	if (err) {
		dev_dbg(dev, " %s: cannot create debugfs %d\n", __func__, err);
		err = 0;
	}

	/* save config space for error recovery */
	err = pci_save_state(pdev);
	if (err) {
		dev_err(dev, " %s : failed to save config space %d\n",
			__func__, err);
		goto err_out_release;
	}

	err = btpcie_init_ipc(ep);
	if (err)
		goto err_out_release;

	dev_dbg(dev, "-%s\n", __func__);
	return 0;

err_out_release:
	btpcie_release_pci_dev(ep);

err_out_free:
	return err;
}

static void btpcie_remove(struct pci_dev *pdev)
{
	struct btpcie_endpoint *ep = dev_get_drvdata(&pdev->dev);
	struct btdev *btdev;

	dev_dbg(&pdev->dev, "+%s\n", __func__);

	if (!ep) {
		dev_err(&pdev->dev, " %s invalid endpoint\n", __func__);
		return;
	}

	btdev = ep->btdev;

	cancel_planb_timer(btdev);

	if (btdev) {
		cancel_delayed_work_sync(&ep->coredump_handler);
		bcm_delete_ipc(ep);
	}

	btpcie_release_pci_dev(ep);

	dev_dbg(&pdev->dev, "-%s\n", __func__);
}

int btpcie_suspend(struct pci_dev *pdev, pm_message_t state)
{
	int rc = 0;
	struct btpcie_endpoint *ep = pci_get_drvdata(pdev);
	struct device *dev = &ep->pdev->dev;

	pci_read_config_dword(ep->pdev, PCIE2_DEVICE_CTRL, (u32 *)&ep->dev_ctrl);

	dev_dbg(dev, "+%s\n", __func__);
	rc = ipc_suspend(ep->btdev);
	if (rc)
		goto out;

	pci_save_state(pdev);
	pci_disable_device(pdev);
	pci_set_power_state(pdev, pci_choose_state(pdev, state));

out:
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

int btpcie_resume(struct pci_dev *pdev)
{
	int ret = 0;
	struct btpcie_endpoint *ep = pci_get_drvdata(pdev);
	struct device *dev = &ep->pdev->dev;
	unsigned long value;

	dev_dbg(dev, "+%s\n", __func__);

	ret = pci_enable_device(pdev);
	if (ret) {
		dev_err(dev, " pci_enable_device error %d\n", ret);
		goto out;
	}
	pci_set_master(pdev);

	pci_set_power_state(pdev, PCI_D0);
	pci_restore_state(pdev);

	chk_pwrstatus(ep);

	/* Set backplain window */
	pci_write_config_dword(ep->pdev, PCIE2_BAR1_WIN, BTBP_BASE_ADDRESS);
	pci_write_config_dword(ep->pdev, PCIE2_DEVICE_CTRL, ep->dev_ctrl);

	pci_read_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL, (u32 *)&value);
	/* prevent enum space reset by other function FLR */
	set_bit(PCIE_DISABLE_RESET_ON_BPRESET, &value);
	pci_write_config_dword(ep->pdev, PCIE2_CFG_SUBSYSTEM_CONTROL, value);

	ret = ipc_resume(ep->btdev);
	if (ret)
		goto out;

out:
	dev_dbg(dev, "-%s %d\n", __func__, ret);
	return ret;
}

static struct pci_driver btpcie_driver = {
	.name		= DRV_MODULE_NAME,
	.id_table	= btpcie_id,
	.probe		= btpcie_probe,
	.remove		= btpcie_remove,
	.suspend	= btpcie_suspend,
	.resume		= btpcie_resume,
};

static int __init btpcie_init(void)
{
	int err = 0;

	pr_info("+%s build %s\n", __func__, VERSION_STRING);

	err = pci_register_driver(&btpcie_driver);

	pr_info("-%s: err %d\n", __func__, err);
	return err;
}

static void __exit btpcie_exit(void)
{
	pci_unregister_driver(&btpcie_driver);
	pr_info("~%s\n", __func__);
}

module_init(btpcie_init);
module_exit(btpcie_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Broadcom Bluetooth PCIe transport driver ver " VERSION_STRING);
MODULE_VERSION(VERSION_STRING);
