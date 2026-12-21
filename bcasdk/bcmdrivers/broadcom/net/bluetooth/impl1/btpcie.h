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

#ifndef __BTPCIE_HEADER__
#define __BTPCIE_HEADER__

#include <linux/interrupt.h>
#include <generated/uapi/linux/version.h>
#include <linux/ktime.h>
#include <linux/timekeeping.h>
#include <linux/sched.h>
#include <linux/pci.h>

/* Capability register; offset  0x04 */
#define CONFIG_BRCM_HOST_DRIVER     0
#define CONFIG_USING_NEW_DB_LAYOUT  1
#define CONFIG_NO_ALP_CLOCK_WAR     2
#define CONFIG_PCIE_PROTECTION      3
#define CONFIG_THREAD_TRANSPORT     4
#define CONFIG_ISO_TRANSPORT        5
#define CONFIG_REGON_TOGGLE_SUPPORT 6
#define CONFIG_BRCM_IPC_SUPPORT     31


#ifndef fallthrough
#define fallthrough
#endif

#define PCIE2_BAR1_WIN		0x84

/* MSI Managment */
#define MAX_NUMBER_INTR		16

#define DRV_MODULE_NAME		"btpci"
#define DEV_NAME_SZ		16

#define DB_VEC0        0
#define DB_VEC1        1
#define DB_VEC2        2
#define DB_VEC3        3
#define DB_VEC4        4
#define DB_VEC5        5
#define DB_VEC6        6
#define DB_VEC7        7
#define DB_VEC8        8
#define DB_VEC9        9
#define DB_VEC10       10
#define DB_VEC11       11
#define DB_VEC12       12

enum bcm_rb_id {
	RB_ID_MSG       = 0,
	RB_ID_HCI_CMD   = 1,
	RB_ID_HCI_EVT   = 2,
	RB_ID_SCOH2D    = 3,
	RB_ID_SCOD2H    = 4,
	RB_ID_ACLH2D    = 5,
	RB_ID_ACLD2H    = 6,
	RB_ID_DEBUG     = 7,
	RB_ID_SPINELH2D = 8,
	RB_ID_SPINELD2H = 9,
	RB_ID_ISOH2D	=10,
	RB_ID_ISOD2H	=11,
	RB_ID_MAX	=12,
};

static inline size_t next_aligned(size_t n, int b)
{
	return (n != (n & (~0 << b))) ? ((n | (~(~0 << b))) + 1) : n;
}

struct btpcie_doorbell;
typedef int (*ring_db_fn)(struct btpcie_doorbell *db, u32 index);
struct btpcie_doorbell {
	struct btpcie_endpoint	*ep;
	u32			vec;
	u32			reg;
	u32			value;
	bool			pending;
	ring_db_fn		ring;
};

struct bar_desc {
	void __iomem	*va;
	dma_addr_t	phy;
	size_t		size;
	unsigned long	flags;
	u32		base;
};

/**
 * Host driver trap reason codes
 */
enum trap_reason {
	KTR_DEFAULT			= 0x80,
	KTR_INVALID_COMPLETION		= 0x81,
	KTR_INVALID_TRING		= 0x82,
	KTR_OUTOFORDER_COMPLETION	= 0x83,
	KTR_WAKEUP_TIMEOUT		= 0x84,
	KTR_FAILTOSUBMITTD		= 0x85,
	KTR_HCISTALL			= 0x86,
	KTR_INVALIDDBGPKT		= 0x87,
	KTR_FSM_TRANSITION_FAILED	= 0x88,
};

struct btpcie_endpoint {

	/* backpointer to btdev */
	struct btdev *btdev;

	/* backpointer to pci_dev */
	struct pci_dev *pdev;

	u32 chip_id: 16;
	u32 rev_id: 4;
	u32 pkg_opt: 4;
	u32 chip_type: 8;

#define BTPCIE_NO_SECURE_BOOT       0x00000000
#define BTPCIE_SECURE_BOOT_DEV      0x00000001
#define BTPCIE_SECURE_BOOT_PROD     0x00000003
	u32 sboot_flags;

	unsigned long cap;

	u32 mmio_base_addr;
	struct {
		u32	version;
		u32	capability;
		u32	boot_stage;
		u32	ipc_status;
		u32	sleep_notify;
		u32	chip_info_low;
		u32	chip_info_high;
		u32	image_address;
		u32	image_size;
		u32	image_response;
		u32	ctx_info;
		u32	mem_win_base;
		u32	mem_win_limit;
		u32	oc_fix;
		u32	aux_flags;
		u32	cap_flags;
		u32	coredump_addr;
		u32	msi_addr_lo;
		u32	msi_addr_hi;
		u32	msi_cfg_data;
	    	u32	usr_trap_reason;
	} mmio_regs;
	unsigned long capability;

	/* Current TCM base address */
	u32 base;

	/* PCIe related */
	struct bar_desc regs;	/* bar0 */
	struct bar_desc tcm;	/* bar1 */

	struct workqueue_struct *sm_wq;

	/* Doorbell */
	struct btpcie_doorbell	db[RB_ID_MAX];

	struct btpcie_doorbell	image_db;
	struct btpcie_doorbell	coredump_db;
	struct btpcie_doorbell	ipc_ctl_db;
	struct btpcie_doorbell	sleep_ctl_db;

	/* Interrupt handling */
	int (*msi0_handler)(int irq, struct btpcie_endpoint *ep);

	u32 img_resp;

	/* boot protocol support */
	struct {
		long stage;	/* host caches */
		unsigned long flags;
	} boot;

	/* debugfs interface */
	struct {
		struct dentry *root;
	} dbg;


	/* Vendor Specific regs: save/restore */
	u32 dev_ctrl;

	/* Host memory base */
	u64 hmem_start;
	u64 hmem_end;

	struct {
		/* secure boot parameter */
		int sboot;

		/* support spinel protocol */
		int spinel;

		/* debug ring buffer size and padding */
		int dbg_buf_sz;
		int padding;

		/* do quiesce/flr on remove */
		unsigned long q_on_rm;

		/* module mode */
		#define MODE_DEV_TEST	0
		#define MODE_BLUEZ	1
		int mode;

		unsigned int *pkt_trc;
	} mflags;

	unsigned long fw_custom_flags;

	struct __snapshot {
		u32		size;
		int		allocsize;
		dma_addr_t	dma_addr;
		void		*va;
	} snapshot;

	struct delayed_work	coredump_handler;
	bool			pull_coredump;
	atomic_t		coredump_stage;
	spinlock_t		coredump_lock;
	long			reason;
};

void pr_hexd(const struct device *dev,
		const char *pfx,
		int pfx_type,
		int rowsize,
		int groupsize,
		const void *buffer,
		size_t len);

/*
 * Debug Interface
 */
int create_dbg(struct btpcie_endpoint *ep, const char *name);
int create_dbg_ipc(struct btdev *btdev);
void rm_dbg(struct btpcie_endpoint *ep);

/*
 * PCIe utilities
 */
int btpcie_flr(struct btpcie_endpoint *ep, long flags);

/*
 * Power management
 */
int btpcie_suspend(struct pci_dev *pdev, pm_message_t state);
int btpcie_resume(struct pci_dev *pdev);

/*
 * Coredump (plans A and B) utilities
 */
int write_coredump(struct device *dev, const void *buffer, size_t sz);
int btpcie_pull_coredump(struct btpcie_endpoint *ep);
int start_planb_timer(struct btdev *btdev, unsigned int delay);
int cancel_planb_timer(struct btdev *btdev);
enum hrtimer_restart planb_timer_expired(struct hrtimer *timer);
void planb_dpc(struct work_struct *work);

void ipc_write_image(struct btpcie_endpoint *ep, u64 handle, ssize_t size,
		     int db_val);
int ring_image_db(struct btpcie_endpoint *ep, u32 value);
int ring_ipc_ctrl(struct btpcie_endpoint *ep, u32 value);
int ring_sleep_ctrl(struct btpcie_endpoint *ep, u32 value);
enum sleep_state chk_sleep_wake(struct btdev *btdev, const u32 to);

static inline
void __iomem *address(struct btpcie_endpoint *ep, int core, int offset)
{
	return ep->regs.va + core + (offset & 0xfff);
}

/*
 * Common registers and DAR space
 */
#define COMMON_REG_OFFSET	0x2000
__maybe_unused
static u32 btpcie_comreg_read32(struct btpcie_endpoint *ep, int offset)
{
	return ioread32(address(ep, COMMON_REG_OFFSET, offset));
}

__maybe_unused static
void btpcie_comreg_write32(struct btpcie_endpoint *ep, int offset, u32 value)
{
	iowrite32(value, address(ep, COMMON_REG_OFFSET, offset));
}

__maybe_unused
static u8 btpcie_comreg_read8(struct btpcie_endpoint *ep, int offset)
{
	return ioread8(address(ep, COMMON_REG_OFFSET, offset));
}

__maybe_unused static
void btpcie_comreg_write8(struct btpcie_endpoint *ep, int offset, u8 value)
{
	iowrite8(value, address(ep, COMMON_REG_OFFSET, offset));
}

/**
 * 0x3000-0x3FFF
 *	Chipcommon core enumeration space. Hardcoded to 0x18000xxx
 */
#define CHIPCOMMON_CORE_OFFSET	0x3000
__maybe_unused
static u32 btpcie_common_read32(struct btpcie_endpoint *ep, int offset)
{
	return ioread32(address(ep, CHIPCOMMON_CORE_OFFSET, offset));
}

__maybe_unused static
void btpcie_common_write32(struct btpcie_endpoint *ep, int offset, u32 value)
{
	iowrite32(value, address(ep, CHIPCOMMON_CORE_OFFSET, offset));
}

__maybe_unused
static u8 btpcie_common_read8(struct btpcie_endpoint *ep, int offset)
{
	return ioread8(address(ep, CHIPCOMMON_CORE_OFFSET, offset));
}

__maybe_unused static
void btpcie_common_write8(struct btpcie_endpoint *ep, int offset, u8 value)
{
	iowrite8(value, address(ep, CHIPCOMMON_CORE_OFFSET, offset));
}

/**
 * 0x6000-0x6FFF
 *	PCIE EP Core Enumeration Space. Controlled by sprom PCIE
 *	header (word offset = 0x4[15])
 *	Mapped to 2nd 4K Region in PCIE Enum Space
 *	Specified by Generic "BP_ADDR_BAR & PCIEOFFSETINBP1"
 */
#define ENUM_CORE_OFFSET	0x6000
__maybe_unused
static u32 btpcie_enum_read32(struct btpcie_endpoint *ep, int offset)
{
	return ioread32(address(ep, ENUM_CORE_OFFSET, offset));
}

__maybe_unused static
void btpcie_enum_write32(struct btpcie_endpoint *ep, int offset, u32 value)
{
	iowrite32(value, address(ep, ENUM_CORE_OFFSET, offset));
}

__maybe_unused
static u8 btpcie_enum_read8(struct btpcie_endpoint *ep, int offset)
{
	return ioread8(address(ep, ENUM_CORE_OFFSET, offset));
}

__maybe_unused static
void btpcie_enum_write8(struct btpcie_endpoint *ep, int offset, u8 value)
{
	iowrite8(value, address(ep, ENUM_CORE_OFFSET, offset));
}

__maybe_unused
static void __iomem *adjust_base(struct btpcie_endpoint *ep, int address)
{
	const u32 b = (address & (~(ep->tcm.size - 1)));
	const u32 off = (address & (ep->tcm.size - 1));

	if (b != ep->tcm.base) {
		ep->tcm.base = b;
		pci_write_config_dword(ep->pdev, PCIE2_BAR1_WIN, ep->base);
	}
	return ep->tcm.va + off;
}

__maybe_unused
static int btpcie_btbp_read8(struct btpcie_endpoint *ep, u32 address, u8 *value)
{
	void __iomem *addr = adjust_base(ep, address);

	*value = ioread8(addr);
	return 0;
}

__maybe_unused
static int btpcie_btbp_write8(struct btpcie_endpoint *ep, u32 address, u8 value)
{
	void __iomem *addr = adjust_base(ep, address);

	iowrite8(value, addr);
	return 0;
}

__maybe_unused
static u32 btpcie_btbp_read32(struct btpcie_endpoint *ep, u32 address)
{
	void __iomem *addr = adjust_base(ep, address);

	return ioread32(addr);
}

__maybe_unused static
void btpcie_btbp_write32(struct btpcie_endpoint *ep, u32 address, u32 value)
{
	void __iomem *addr = adjust_base(ep, address);

	iowrite32(value, addr);
}

static
inline u32 read_ipc_status(struct btpcie_endpoint *ep)
{
	return btpcie_btbp_read32(ep, ep->mmio_regs.ipc_status);
}

static
inline u32 read_boot_stage(struct btpcie_endpoint *ep)
{
	return btpcie_btbp_read32(ep, ep->mmio_regs.boot_stage);
}

#endif /* __BTPCIE_HEADER__ */

