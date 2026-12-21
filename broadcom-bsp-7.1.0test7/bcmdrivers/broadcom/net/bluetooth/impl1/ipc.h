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

#ifndef __IPC_HEADER__
#define __IPC_HEADER__

#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/uaccess.h>
#include <linux/radix-tree.h>

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>
#include <net/bluetooth/hci.h>

#include "btpcie.h"

#define HCI_CMD_LENGTH		((0x100 | 7) + 1) /* 8-byte aligned */
#define HCI_EVT_LENGTH		((0x100 | 7) + 1) /* 8-byte aligned */
#define SCO_PACKET_LENGTH	((0x100 | 7) + 1) /* 8-byte aligned */
#define HDR_PACKET_LENGTH	((0xA1A | 7) + 1)
#define SSHDR_PACKET_LENGTH	((0xACC | 7) + 1)
#define A2DP_PACKET_LENGTH	(0x400 - 16)
#define DBG_PACKET_LENGTH	0x800
#define SPINEL_CMD_LENGTH	((0x100 | 7) + 1) /* 8-byte aligned */
#define SPINEL_EVT_LENGTH	((0x100 | 7) + 1) /* 8-byte aligned */
#define SPINEL_MAX_FRAME	0x1000
#define ISOCHAN_PACKET_LENGTH	((768 | 7) + 1)
#define ISODATA_MAX_FRAME	1536

#define SPINEL_FRAME_DELIM	0x7E /* Frame Delimiter (Flag)	*/

#define PREFIX_DMA_LOOPBACK	0x7b /* DMA Loopback packets */

struct btpcie_endpoint;

/**
 *
 */
enum boot_stage {
	BS_ROM			= 0,
	BS_SECONDARY		= 1,
	BS_OS			= 2,
	BS_ABORT_HANDLER	= 3
};

#define FLR_WAIT_BIT	8

/**
 *
 */
enum sleep_state {
	SS_ACTIVE		= 0,
	SS_PERIPH_SLEEP		= 1,
	SS_PERIPH_WAKE		= 2,
	SS_HOST_SLEEP		= 3,

	SS_HOST_SLEEP_WAIT	= 4,
	SS_WAKE_WAIT		= 5,
};

/**
 *
 */
enum cmpl_status {
	CS_INVALID		= 0,
	CS_PARTIAL_TFER		= 1,	/* Partial transfer */
	CS_END_XFER		= 2,
	CS_OVERFLOW		= 3,
	CS_ABORTED		= 4,
	CS_ERROR		= 5
};

/**
 * Broadcom IPC Message Types
 */
enum bcm_msg_type {
	BCM_MT_NONE		= 0,
	BCM_MT_RB_OPEN		= 1,
	BCM_MT_RB_CLOSE		= 2,
	BCM_MT_RB_UPDATE	= 3,
	BCM_MT_SNAPSHOT		= 6,
	BCM_MT_TRAP		= 7,
};

/**
 *
 */
enum image_res {
	IR_DEFAULT		= 0,
	IR_SUCCESS		= 1,
	IR_FAILURE		= 2,
	IR_COREDUMP		= 3
};

/**
 * IPC State machine
 */
enum ipc_status {
	IPCS_UNINIT	= 0,
	IPCS_INIT	= 1,
	IPCS_RUNNING	= 2,
	IPCS_RECOVERY	= 3,
	IPCS_ERROR	= 4,
	IPCS_QUIESCE	= 5,
};

/**
 * IPC State machine
 *
 * This data structure holds current host side IPC sm state
 */
struct fsm {

	enum ipc_status		status;
	wait_queue_head_t	waitq; /* wait SM transition */

	/* peripheral info holds IPC Status mirror value */
	struct periph_info	*pi;
};

/**
 * Broadcom IPC Context Information
 */
struct bcm_ctx_info {
	__u16	version;	/* IPC version, current is 1 */
	__u16	size;		/* Total size in byte of the host context info */
	__u32	config;		/* Host supported features */
	__u64	pi_addr;	/* Host address of peripheral information. */
	__u64	rb_hia_addr;	/* Host address of the rb hia table */
	__u64	rb_tia_addr;	/* Address of the rb tia table */
	__u16	nr_rbs;		/* Total number of rbs the host will use */
	__u64	mtb_addr;	/* Host address of mrb */
	__u16	mtb_nr_entries;	/* Number of slots for mrb */
	__u16	mtb_db_vec;	/* Doorbell vector for mrb */
	__u16	mtb_msi_vec;	/* msi vector for mrb */
	__u16	mtb_ftr_size;	/* Footer size in 4 bytes unit for MRB */
	__u16	pi_msi_vec;	/* Peripheral Info MSI Vector */
	__u16	rfu[10];	/* Reserved and padding */
} __packed;

/**
 * Perepheral Information
 */
struct bcm_periph_info {
	__u32	boot_stage;	/* Boot Stage Mirror */
	__u32	ipc_status;	/* IPC Status Mirror */
	__u32	sleep_notif;	/* Sleep Notification */
	union {
    		struct {
        		__u16 seq_num; /* Quiesce sequence number */
        		__u16 rfu;
    		} __packed;
    		__u32 size;
	};
} __packed;

/**
 * Ring Buffer Open message
 */
struct rb_open_msg {
	u8	type;		/* Type of message */
	u8	rfu;		/* Reserved */
	u8	ftr_size;	/* Size of Optional Footer in the TD */
	u8	id;		/* ring buffer id */
	__u64	ring_addr;	/* Ring Address */
	__u16	nr_entries;	/* Number of buffer entries */
	__u16	db_vec;		/* Doorbell vector */

	__u16	ext_buf	 : 1;	/* Use external buffer */
#define RB_DIR_D2H	0
#define RB_DIR_H2D	1
	__u16	dir	 : 1;	/* Ring Buffer direction */

	struct {
		__u16	vec;		/* MSI vector */
		__u16	mod_delay;	/* MSI moderation delay */
		__u32	mod_bytes;	/* MSI moderation bytes */
	} __packed msi;

	struct {
		__u16	delay;	/* Accumulation Delay */
		__u32	bytes;	/* Accumulation Bytes */
	} __packed accu;

} __packed;

/**
 * Ring Buffer Close message
 */
struct rb_close_msg {
	u8	type;	/* Type of message */
	__u16	rfu;	/* Reserved */
	u8	id;	/* Ring id */
} __packed;

/**
 * Ring Buffer Update message
 */
struct rb_update_msg {
	u8	type;	/* Type of message */
	__u16	rfu;	/* Reserved */
	u8	id;	/* Ring id */
	struct {
		__u16	mod_delay;	/* MSI moderation delay */
		__u32	mod_bytes;	/* MSI moderation bytes */
	} __packed msi;
	struct {
		__u16	delay;	/* Accumulation Delay */
		__u32	bytes;	/* Accumulation Bytes */
	} __packed accu;
} __packed;


/**
 * Signal Message
 */
struct signal_msg {
	u8	type;
	u8	state;
	__u16	signal;

} __packed;

/**
 * Snapshot message
 */
struct snapshot_msg {
	__u32	type	: 8;	/* Type of message */
	__u32	rfu	: 24;
	__u32	size;		/* Size */
	__u64	addr;		/* Address */
} __packed;

/**
 * Trap Message
 */
struct trap_msg {
	__u32	type	: 8;	/* Type of message */
	__u32	rfu	: 24;
} __packed;


struct ipc_fw_trap_info {
	__u32  trap_pc;
	__u32  trap_lr;
	__u16  trap_reason;
	__u16  bcs_assertd_reason;
	__u32  rfu;
};

/**
 *
 */
struct rb_desc {
	__u32	type	: 8;	/* Descriptor type */
	__u32	size	: 24;	/* Size of the buffer queued */
	__u64	addr;		/* Address of a buffer in host memory */
	__u16	tag;		/* Unique tag of the buffer queued */
	__u16	rfu;
} __packed;


#define IPC_ATTACH_SRV_TIMEOUT	(msecs_to_jiffies(1000))
#define IPC_SLEEP_TIMEOUT	(msecs_to_jiffies(1000))
#define IPC_TRAP_TIMEOUT	(msecs_to_jiffies(10000))

struct mmapping {
	void *va;
	dma_addr_t dma_addr;
	size_t size;
};

/**
 *
 */
enum btpcie_ipc_state {
	BTPCIE_IPC_ERROR	= -1,
	BTPCIE_IPC_UNINIT	=  0,
	BTPCIE_IPC_INIT		=  1,
	BTPCIE_IPC_STARTING	=  2,
	BTPCIE_IPC_RUNNING	=  3,
	BTPCIE_IPC_STOPPING	=  4,
	BTPCIE_IPC_STOPPED	=  5,
	BTPCIE_IPC_QUIESCING	=  6,
	BTPCIE_IPC_QUIESCED	=  7,
};

#define DOWNLINK 0
#define UPLINK 1

struct ipc_stat {
	u32 io_cnt;
	u32 bytes_cnt;
};

/**
 * Broadcom IPC Ring Buffer
 *
 */
struct mbr {
	void		*vas;
	dma_addr_t	addrs;
};
struct ring_buffer {
	struct list_head	node;
	struct btdev		*btdev;
	struct rb_open_msg	r;
	struct mmapping		mem;
	struct mmapping		buf;
	struct dma_pool		*pool;
	struct mbr		*mbr;
	unsigned int		max_buff_size;
	u16			shadow;
	struct tasklet_struct	cmpl_tasklet;
	struct tasklet_struct	wm_tasklet;
	spinlock_t		tx_lock;
	spinlock_t		rx_lock;
	struct ipc_stat		stat;
	struct btpcie_doorbell	*doorbell;
	const char		*name;
};

struct ue_device;
struct btdev {

	/* Lower edge device */
	struct btpcie_endpoint	*ep;
	struct device		*dev;

	/* Upper edge devices */
	struct ue_device	*hci;
	struct ue_device	*dbg;
	struct ue_device	*thread;

	/* TODO: Add BlueZ (configurable?) */

	/* btdev state */
	enum btpcie_ipc_state	state;
	spinlock_t		state_lock;

	/* IPC State Machine */
	struct fsm		ipc_fsm;
	struct delayed_work	fsm_2_running;

	/* Sleep state */
	atomic_t		h_sleep_state;
	atomic_t		p_sleep_state;
	wait_queue_head_t	sleep_waitq;


	/*
	 * INTERNALS
	 */
	struct mmapping		mmap;

	/* IPC Context and Peripheral Info */
	struct mmapping		ctx;
	struct mmapping		pi;

	/* MTR doorbell */
	struct btpcie_doorbell	*doorbell;

	/* Head and Tail indexes */
	struct mmapping		rb_tia;
	struct mmapping		rb_hia;

	struct list_head	rb_list;

	/* IPC Message Buffer */
	struct mmapping		mtb;
	spinlock_t		mtb_lock;
	u16			mtb_shadow;
	wait_queue_head_t	wait_msg; /* wait on processing msg */
	struct ipc_stat		mtb_stat;
	atomic_t		msg_status;

	struct tasklet_struct	mtb_tasklet;

	/* ring memory */
	struct mmapping		r_mem;
	struct mmapping		free_r_mem;

	unsigned long		r_op_mask;

	struct planb_timer {
		struct btdev	*btdev;
		struct hrtimer	timer;
		struct delayed_work on_expire_w;
		ktime_t		delay;
	} pb_timer;

	atomic_t planb_cd_on;
};

/**
 *
 */
struct ue_device {
	struct list_head	node;
	struct btdev		*btdev;
	struct miscdevice	mdev;
	struct workqueue_struct *workqueue;
	struct work_struct	tx_work;
	wait_queue_head_t	waitq;
	struct sk_buff		*skb;
	struct sk_buff_head	tx_q; /* h2d */
	struct sk_buff_head	rx_q; /* d2h */
	spinlock_t		lock;
	pid_t			pid; /* calling process */
	unsigned long		flags;
	int (*recv_frame)(struct btdev *, u8, u8 *, size_t);
};

/*
 * Ring Buffers Configuration
 */
static const struct ring_buffer rb_hci_cmd = {
	.name	= "rb-hci-cmd",
	.r = {
		.ftr_size	= ((HCI_CMD_LENGTH) >> 2),
		.id		= RB_ID_HCI_CMD,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC1),
		.ext_buf	= 1,
		.dir		= RB_DIR_H2D,
	},
};

static const struct ring_buffer rb_hci_evt = {
	.name	= "rb-hci-evt",
	.r = {
		.ftr_size	= ((HCI_EVT_LENGTH) >> 2),
		.id		= RB_ID_HCI_EVT,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC2),
		.ext_buf	= 1,
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
};

static const struct ring_buffer rb_sco_tx = {
	.name	= "rb-sco-tx",
	.r = {
		.ftr_size	= ((SCO_PACKET_LENGTH) >> 2),
		.id		= RB_ID_SCOH2D,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC6),
		.ext_buf	= 1,
		.dir		= RB_DIR_H2D,
		.msi = {
			.vec	= ~0,
		},
	},
};

static const struct ring_buffer rb_sco_rx = {
	.name	= "rb-sco-rx",
	.r = {
		.ftr_size	= ((SCO_PACKET_LENGTH) >> 2),
		.id		= RB_ID_SCOD2H,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC6),
		.ext_buf	= 1,
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec	= ~0,
		},
	},
};

static const struct ring_buffer rb_acl_tx = {
	.name	= "rb-acl-tx",
	.r = {
		.ftr_size	= ((A2DP_PACKET_LENGTH >> 2) & 0xff),
		.id		= RB_ID_ACLH2D,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC3),
		.dir		= RB_DIR_H2D,
	},
	.max_buff_size	= SSHDR_PACKET_LENGTH,
};

static const struct ring_buffer rb_acl_rx = {
	.name	= "rb-acl-rx",
	.r = {
		.ftr_size	= ((A2DP_PACKET_LENGTH >> 2) & 0xff),
		.id		= RB_ID_ACLD2H,
		.nr_entries	= cpu_to_le16(16),
		.db_vec		= cpu_to_le16(DB_VEC4),
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= SSHDR_PACKET_LENGTH,
};

static const struct ring_buffer rb_dbg = {
	.name	= "rb-dbg",
	.r = {
		.ftr_size	= 0,
		.id		= RB_ID_DEBUG,
		.nr_entries	= cpu_to_le16(8),
		.db_vec		= cpu_to_le16(DB_VEC5),
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= 0x1000,
};

static const struct ring_buffer rb_thread_tx = {
	.name	= "rb-thread-tx",
	.r = {
		.ftr_size	= ((SPINEL_CMD_LENGTH) >> 2),
		.id		= RB_ID_SPINELH2D,
		.nr_entries	= cpu_to_le16(8),
		.db_vec		= cpu_to_le16(DB_VEC8),
		.dir		= RB_DIR_H2D,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= SPINEL_MAX_FRAME,
};

static const struct ring_buffer rb_thread_rx = {
	.name	= "rb-thread-rx",
	.r = {
		.ftr_size	= ((SPINEL_CMD_LENGTH) >> 2),
		.id		= RB_ID_SPINELD2H,
		.nr_entries	= cpu_to_le16(8),
		.db_vec		= cpu_to_le16(DB_VEC9),
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= SPINEL_MAX_FRAME,
};

static const struct ring_buffer rb_iso_tx = {
	.name	= "rb-iso-tx",
	.r = {
		.ftr_size	= ((ISOCHAN_PACKET_LENGTH) >> 2),
		.id		= RB_ID_ISOH2D,
		.nr_entries	= cpu_to_le16(0x20),
		.db_vec		= cpu_to_le16(DB_VEC10),
		.dir		= RB_DIR_H2D,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= ISODATA_MAX_FRAME,
};

static const struct ring_buffer rb_iso_rx = {
	.name	= "rb-iso-rx",
	.r = {
		.ftr_size	= ((ISOCHAN_PACKET_LENGTH) >> 2),
		.id		= RB_ID_ISOD2H,
		.nr_entries	= cpu_to_le16(0x20),
		.db_vec		= cpu_to_le16(DB_VEC11),
		.dir		= RB_DIR_D2H,
		.msi = {
			.vec		= 0,
			.mod_delay	= 0,
			.mod_bytes	= ~0,
		},
	},
	.max_buff_size	= ISODATA_MAX_FRAME,
};

int register_upper_devices(struct btdev *btdev);
void deregister_upper_devices(struct btdev *btdev);

int bcm_create_ipc(struct btpcie_endpoint *ep);
void bcm_delete_ipc(struct btpcie_endpoint *ep);

void ipc_tx_work(struct work_struct *work);
int ipc_activate(struct btdev *btdev);
int ipc_set_ipc_state(struct btdev *btdev, enum btpcie_ipc_state state);
void ipc_schedule_completion(struct btdev *btdev);

int ipc_alloc_snapshot(struct btpcie_endpoint *ep, size_t size);
void ipc_free_snapshot(struct btpcie_endpoint *ep);

int ipc_to_quiesce(struct btdev *btdev);
int ipc_to_unquiesce(struct btdev *btdev);
int ipc_trap_msg(struct btdev *btdev, long reason, bool can_sleep);
int ipc_snapshot_msg(struct btdev *btdev, dma_addr_t addr, u32 size);

int ipc_suspend(struct btdev *btdev);
int ipc_resume(struct btdev *btdev);

#endif	/* __IPC_HEADER__ */
