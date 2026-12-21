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
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/pci.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/hrtimer.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include <linux/random.h>
#include <linux/circ_buf.h>
#include <linux/list.h>

#include "btpcie.h"
#include "ipc.h"

/* Tracing enablers */
/* #define ENABLE_INDEX_ARRAY_TRACE */
/* #define ENABLE_RB_INDEX_TRACE */
#define ENABLE_TD_TRACE

#define MMIO_TRAP_MSG		0xdead0005

#define PLANB_TIMEOUT		750000

#define BUFFER_VALID		0x1
#define FOOTER_VALID		0x2

#define NEXT_PWR2(x)					\
	do {						\
		unsigned int v = (unsigned int)x;	\
		v--;					\
		v |= v >> 1;				\
		v |= v >> 2;				\
		v |= v >> 4;				\
		v |= v >> 8;				\
		v |= v >> 16;				\
		v++;					\
		x = v;					\
	} while (0)

static int recv_hci_io(struct btdev *btdev, u8 *data, int size);
static int recv_acl_io(struct btdev *btdev, u8 *data, int size);
static int recv_sco_io(struct btdev *btdev, u8 *data, int size);
static int recv_dbg_io(struct btdev *btdev, u8 *data, int size);
static int recv_spinel_io(struct btdev *btdev, u8 *data, int size);
#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
static int recv_isodata_io(struct btdev *btdev, u8 *data, int size);
#endif

static int bcm_ipc_complete_msg(struct btdev *btdev);
static int bcm_ipc_complete_io(struct btdev *btdev, struct ring_buffer *rb);
static int bcm_ipc_submit_msg(struct btdev *btdev, const u8 *msg,
			      ssize_t len, bool rdb);
static int bcm_ipc_submit_io(struct btdev *btdev, u8 id,
			     const u8 *pkt, ssize_t len, const bool allow);

static int bcm_attach_rbs(struct btdev *btdev);
static void bcm_ipc_detach_rbs(struct btdev *btdev);

static const struct ring_buffer *rbs[] = {
	&rb_hci_cmd,
	&rb_hci_evt,
	&rb_sco_tx,
	&rb_sco_rx,
	&rb_acl_tx,
	&rb_acl_rx,
	&rb_thread_tx,
	&rb_thread_rx,
	&rb_iso_tx,
	&rb_iso_rx,
	&rb_dbg,
};

/**
 * Broadcom IPC -specific Message Ring Buffer, Context and Peripheral
 * Information and Index Tables layout
 */
#define MAX_MTB_FOOTER	0x80
#define MAX_MTB_SIZE	0x10
struct __rb_layout {
	struct mtb {
		struct rb_desc td;
		u8 ftr[MAX_MTB_FOOTER];
	} mtb[MAX_MTB_SIZE];

	struct bcm_ctx_info ctx;
	struct bcm_periph_info pi;

	u16 rb_tia[RB_ID_MAX] __aligned(8);
	u16 rb_hia[RB_ID_MAX] __aligned(8);

} __aligned(8);

#ifdef USE_MEMORY_WINDOW_CHECK
static int ipc_update_mem_win(struct btpcie_endpoint *ep)
{
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;
	const u64 base = ep->hmem_start;
	const u32 limit = (u32)(ep->hmem_end - ep->hmem_start);

	if (!btdev) {
		dev_err(dev, " btdev/context is undefined\n");
		return -EINVAL;
	}

	/* This function should never be called from atomic context */
	if (ipc_wakeup_periph_block(btdev))
		return -EBUSY;

	btpcie_btbp_write32(ep, ep->mmio_regs.mem_win_base + 4,
		      (u32)((base >> 32) & 0xffffffff));
	btpcie_btbp_write32(ep, ep->mmio_regs.mem_win_base,
		      (u32)(base & 0xffffffff));
	btpcie_btbp_write32(ep, ep->mmio_regs.mem_win_limit, limit);

	dev_dbg(dev, ">%s: base 0x%016llx, limit 0x%08x\n",
		__func__, base, limit);

	return 0;
}
#else
static int ipc_update_mem_win(struct btpcie_endpoint *ep)
{
	return 0;
}
#endif

static void update_mem_win(struct btpcie_endpoint *ep, u64 start, u32 sz)
{
	struct device *dev = &ep->pdev->dev;
	u64 end = start + sz;
	bool upd = true;

	dev_dbg(dev, "+%s addr 0x%016llx sz %x\n", __func__, start, sz);

	if (0ULL == ep->hmem_start && 0ULL == ep->hmem_end) {
		ep->hmem_start = start;
		ep->hmem_end = end;
	} else if (start < ep->hmem_start && end < ep->hmem_end) {
		ep->hmem_start = start;
	} else if (start >= ep->hmem_start && end < ep->hmem_end) {
		upd = false;
	} else if (start < ep->hmem_start && end >= ep->hmem_end) {
		ep->hmem_start = start;
		ep->hmem_end = end;
	} else if (start >= ep->hmem_start && end >= ep->hmem_end) {
		ep->hmem_end = end;
	} else {
		upd = false;
	}

	dev_dbg(dev, "-%s base 0x%016llx limit %x %d\n",
		__func__, ep->hmem_start, (u32)(ep->hmem_end - ep->hmem_start),
		upd);

	if (upd)
		ipc_update_mem_win(ep);
}

static int ipc_state_2running(struct btdev *btdev)
{
	btdev->state = BTPCIE_IPC_RUNNING;

	/* Ensure state write is visible to all CPUs before scheduling work.
	 *
	 * Other threads check btdev->state to determine if they can submit
	 * I/O or process completions. We must ensure the state transition
	 * is visible before we schedule completion processing, otherwise
	 * the completion handler might see the old state and reject work.
	 *
	 * Use smp_wmb() because this is CPU-to-CPU synchronization, not
	 * DMA-related.
	 */
	smp_wmb();

	/* process any pending completions */
	ipc_schedule_completion(btdev);
	return 0;
}

static int ipc_state_2stopping(struct btdev *btdev)
{
	btdev->state = BTPCIE_IPC_STOPPING;
	return 0;
}

int ipc_set_ipc_state(struct btdev *btdev, enum btpcie_ipc_state state)
{
	int err = -EPERM;
	unsigned long flags;
	struct device *dev = btdev->dev;

	dev_dbg(dev, "+%s state %d to %d\n", __func__, btdev->state, state);

	if (btdev->state == state) {
		err = 0;
		goto out;
	}

	spin_lock_irqsave(&btdev->state_lock, flags);

	switch (state) {
	case BTPCIE_IPC_ERROR:
	case BTPCIE_IPC_UNINIT:
		btdev->state = state;
		err = 0;
		break;

	case BTPCIE_IPC_INIT:
		if (btdev->state == BTPCIE_IPC_UNINIT) {
			btdev->state = state;
			err = 0;
		}
		break;

	case BTPCIE_IPC_STARTING:
		if (btdev->state == BTPCIE_IPC_INIT ||
		    btdev->state == BTPCIE_IPC_STOPPED) {
			btdev->state = state;
			err = 0;
		}
		break;

	case BTPCIE_IPC_RUNNING:
		if (btdev->state == BTPCIE_IPC_STARTING ||
		    btdev->state == BTPCIE_IPC_INIT)
			err = ipc_state_2running(btdev);
		break;

	case BTPCIE_IPC_STOPPING:
		if (btdev->state == BTPCIE_IPC_RUNNING)
			err = ipc_state_2stopping(btdev);
		break;

	case BTPCIE_IPC_STOPPED:
		if (btdev->state == BTPCIE_IPC_STOPPING) {
			btdev->state = state;
			err = 0;
		}
		break;

	default:
		break;
	}
	spin_unlock_irqrestore(&btdev->state_lock, flags);

out:
	dev_dbg(dev, "-%s state %d\n", __func__, btdev->state);
	return err;
}

static
int ring_doorbell(struct btpcie_doorbell *db, u32 index, u32 bytes, bool pending)
{
	BUG_ON(db == NULL);

	if (pending) {
		db->value = index;
		db->pending = true;
		return 0;
	}

	return ((db->ring) ? db->ring(db, index) : -EINVAL);
}

static inline u16 *rb_head(struct btdev *btdev, u16 idx)
{
	return &(((u16 *)(btdev->rb_hia.va))[idx]);
}

static inline u16 rb_tail(struct btdev *btdev, u16 idx)
{
	return READ_ONCE(((u16 *)(btdev->rb_tia.va))[idx]);
}

static void *rb_buf_va(const struct ring_buffer *rb, const struct rb_desc *td)
{
	const size_t sz = sizeof(*td) + (rb->r.ftr_size << 2);
	const u16 idx = (u16)(((u64)((void *)td - rb->mem.va)) / sz);

	return rb->mbr ? rb->mbr[idx].vas : NULL;
}

static u8 *get_rb_data(const struct ring_buffer *rb, const struct rb_desc *td,
		       size_t *sz)
{
	void *buf = NULL;

	if (!td || !sz)
		return NULL;

	*sz = 0ULL;

	if (td->type == FOOTER_VALID) {
		buf = ((void *)td) + sizeof(*td);
		*sz = td->size;
	} else if (td->type == BUFFER_VALID) {
		buf = rb_buf_va(rb, td);
		*sz = td->size;
	}

	return buf;
}

inline static int is_thread_supported(struct btpcie_endpoint *ep)
{
	return test_bit(CONFIG_THREAD_TRANSPORT, &ep->capability);
}

inline static int is_isodata_supported(struct btpcie_endpoint *ep)
{
	return test_bit(CONFIG_ISO_TRANSPORT, &ep->capability);
}

static int is_rb_supported(struct btdev *btdev, const struct ring_buffer *rb)
{
	struct btpcie_endpoint *ep = btdev->ep;

	switch (rb->r.id) {
	case RB_ID_SPINELD2H:
	case RB_ID_SPINELH2D:
		return is_thread_supported(ep);

#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
	case RB_ID_ISOD2H:
	case RB_ID_ISOH2D:
		return is_isodata_supported(ep);
#endif
	}
	return 1;
}

static struct ring_buffer *find_rb(const struct btdev *btdev, u16 id)
{
	struct ring_buffer *rb;

	list_for_each_entry(rb, &btdev->rb_list, node)
		if (rb->r.id == id)
			return rb;
	return NULL;
}


static
__maybe_unused void dev_dbg_pkt(struct btpcie_endpoint *ep,
				u16 id,
				const u8 *data,
				size_t size,
				const char *pfx)
{
#ifdef DEBUG
	struct device *dev = &ep->pdev->dev;

	if (!!((0x1 << id) & *(ep->mflags.pkt_trc)) && data && size > 0)
		pr_hexd(dev, pfx, DUMP_PREFIX_OFFSET, 16, 1, data, size);
#endif
}

static
void __maybe_unused dev_dbg_ia(const struct btdev *btdev)
{
#ifdef ENABLE_INDEX_ARRAY_TRACE
#ifdef DEBUG
	struct device *dev = &btdev->dev;

	size_t sz = sizeof(u16)*MAX_T_RING_COUNT;

	pr_hexd(dev, " tr-hia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->tr_hia.va, sz);
	pr_hexd(dev, " tr-tia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->tr_tia.va, sz);

	sz = sizeof(u16)*MAX_C_RING_COUNT;
	pr_hexd(dev, " cr-hia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->cr_hia.va, szd);
	pr_hexd(dev, " cr-tia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->cr_tia.va, szd);
#endif
#endif
}

static
void __maybe_unused dev_dbg_rb_idx(struct btdev *btdev)
{
#ifdef ENABLE_RB_INDEX_TRACE
#ifdef DEBUG
	struct device *dev = btdev->dev;

	if (btdev == NULL)
		return;

	pr_hexd(dev, " rb-tia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->rb_tia.va,
		sizeof(u16)*RB_ID_MAX);
	pr_hexd(dev, " rb-hia ", DUMP_PREFIX_OFFSET, 32, 1, btdev->rb_hia.va,
		sizeof(u16)*RB_ID_MAX);
#endif
#endif
}

static
void __maybe_unused dev_dbg_td(struct device *dev, const struct rb_desc *td,
			       const void *buf, size_t sz, const char *pfx,
			       bool allow)
{
#ifdef ENABLE_TD_TRACE
#ifdef DEBUG
	if (td == NULL)
		return;

	pr_hexd(dev, " td # ", DUMP_PREFIX_OFFSET, 16, 1, td, sizeof(*td));

	if (!allow)
		return;

	if (buf == NULL || sz == 0 || pfx == NULL)
		return;

	pr_hexd(dev, pfx, DUMP_PREFIX_OFFSET, 16, 1, buf,
		min_t(size_t, sz, 0x80));
#endif
#endif
}

static void *rb_td_va(struct ring_buffer *rb, const u16 idx)
{
	const unsigned int td_sz = sizeof(struct rb_desc);
	const unsigned int ftr = (rb->r.ftr_size << 2);

	return rb->mem.va + idx * (td_sz + ftr);
}

static int ipc_update_ci_mmio(struct btpcie_endpoint *ep)
{
	struct btdev *btdev = ep->btdev;
	struct device *dev = &ep->pdev->dev;

	if (!btdev || !btdev->ctx.dma_addr) {
		dev_err(dev, " btdev/context is undefined\n");
		return -EINVAL;
	}

	btpcie_btbp_write32(ep, ep->mmio_regs.ctx_info + 4,
		 (u32)((((u64)btdev->ctx.dma_addr) >> 32) & 0xffffffff));
	btpcie_btbp_write32(ep, ep->mmio_regs.ctx_info, (u32)(btdev->ctx.dma_addr & 0xffffffff));

	dev_dbg(dev, " ci 0x%08x%08x\n",
		(u32)((((u64)btdev->ctx.dma_addr) >> 32) & 0xffffffff),
		(u32)(btdev->ctx.dma_addr & 0xffffffff));
	return 0;
}

/*
 * DPC: Peripheral confirmed transition to Running state.
 */
static void ipc_fsm_2_running(struct work_struct *work)
{
	struct btdev *btdev = container_of(work, struct btdev,
					      fsm_2_running.work);
	struct device *dev = btdev->dev;

	dev_dbg(dev, "+%s status %d\n", __func__, (u32)btdev->ipc_fsm.status);

	/* FIXME: set error code for later check */
	bcm_attach_rbs(btdev);

	dev_dbg(dev, "-%s\n", __func__);
}

static bool is_downlink(const struct ring_buffer *rb)
{
	return rb ? rb->r.dir == RB_DIR_D2H : 0;
}

static void rb_chk_submit_downlink_buffers(struct ring_buffer *rb)
{
	struct btdev *btdev = rb->btdev;
	struct device *dev = btdev->dev;
	const u16 id = rb->r.id;
	const u32 sz_max = rb->max_buff_size;
	const u16 nr_outs = rb->r.nr_entries >> 1;
	const u16 wm = nr_outs >> 1;
	unsigned long flags;
	u16 ti, hi, count;
	int i, rc = 0;

	dev_dbg(dev, "+%s rb %d wm %d\n", __func__, id, wm);

	if (!is_downlink(rb))
		goto done;

	spin_lock_irqsave(&rb->tx_lock, flags);
	ti = rb_tail(btdev, id);
	hi = *rb_head(btdev, id);
	count = CIRC_CNT(hi, ti, rb->r.nr_entries);
	spin_unlock_irqrestore(&rb->tx_lock, flags);

	dev_dbg(dev, " %s(1) t%03d:h%03d %d\n", __func__, ti, hi, count);

	if (count >= wm)
		goto done;

	count = nr_outs - count;

	dev_dbg(dev, " %s(2) t%03d:h%03d %d\n", __func__, ti, hi, count);

	for (i = 0; rc >= 0 && i < count; ++i) {
		const bool ding = ((i+1) == count);

		rc = bcm_ipc_submit_io(btdev, id, NULL, sz_max, ding);
	}

done:
	dev_dbg(dev, "-%s\n", __func__);
}

/* TODO: schedule dpc ?? */
static void rb_watermark_dpc(unsigned long ctx)
{
	struct ring_buffer *rb = (struct ring_buffer *)ctx;

	if (!rb)
		return;

	rb_chk_submit_downlink_buffers(rb);
}

static void rb_completion_dpc(unsigned long ctx)
{
	struct ring_buffer *rb = (struct ring_buffer *)ctx;

	if (!rb)
		return;

	bcm_ipc_complete_io(rb->btdev, rb);
}

void ipc_schedule_completion(struct btdev *btdev)
{
	/* struct device *dev = btdev->dev; */
	struct ring_buffer *rb;

	tasklet_schedule(&btdev->mtb_tasklet);

	if (btdev->state != BTPCIE_IPC_RUNNING)
		return;

	dev_dbg_rb_idx(btdev);

	list_for_each_entry(rb, &btdev->rb_list, node) {
		if (likely(rb != NULL)) {
			const u16 ti = ((u16 *)(btdev->rb_tia.va))[rb->r.id];

			if (ti != rb->shadow) {
				dev_dbg(btdev->dev, " %s rb %d idx %d shdw %d\n",
					__func__, rb->r.id, ti, rb->shadow);
				tasklet_schedule(&rb->cmpl_tasklet);
			}
		}
	}
}

static int bcm_configure_ctx(struct btdev *btdev, struct __rb_layout *mem,
			     dma_addr_t dma_addr)
{
	struct device *dev;
	struct btpcie_endpoint *ep;
	struct bcm_ctx_info *context;
	void *p = (void *)mem;

	if (!btdev) {
		pr_err(" %s invalid device\n", __func__);
		return -ENODEV;
	}

	dev = btdev->dev;
	ep = btdev->ep;

	btdev->mtb.va		= p + offsetof(struct __rb_layout, mtb);
	btdev->mtb.dma_addr	= dma_addr + offsetof(struct __rb_layout, mtb);
	btdev->mtb.size		= sizeof(mem->mtb);
	dev_dbg(dev, " mtb    %016llx %px\n", btdev->mtb.dma_addr, btdev->mtb.va);

	btdev->ctx.va		= p + offsetof(struct __rb_layout, ctx);
	btdev->ctx.dma_addr	= dma_addr + offsetof(struct __rb_layout, ctx);
	btdev->ctx.size		= sizeof(mem->ctx);
	dev_dbg(dev, " ctx    %016llx %px\n", btdev->ctx.dma_addr, btdev->ctx.va);

	btdev->pi.va		= p + offsetof(struct __rb_layout, pi);
	btdev->pi.dma_addr	= dma_addr + offsetof(struct __rb_layout, pi);
	btdev->pi.size		= sizeof(mem->pi);
	dev_dbg(dev, " pi     %016llx %px\n", btdev->pi.dma_addr, btdev->pi.va);

	btdev->rb_tia.va	= p + offsetof(struct __rb_layout, rb_tia);
	btdev->rb_tia.dma_addr	= dma_addr + offsetof(struct __rb_layout, rb_tia);
	btdev->rb_tia.size	= sizeof(mem->rb_tia);
	dev_dbg(dev, " rb_tia %016llx %px\n", btdev->rb_tia.dma_addr, btdev->rb_tia.va);

	btdev->rb_hia.va	= p + offsetof(struct __rb_layout, rb_hia);
	btdev->rb_hia.dma_addr	= dma_addr + offsetof(struct __rb_layout, rb_hia);
	btdev->rb_hia.size	= sizeof(mem->rb_hia);
	dev_dbg(dev, " rb_hia %016llx %px\n", btdev->rb_hia.dma_addr, btdev->rb_hia.va);


	context	= (struct bcm_ctx_info *)(btdev->ctx.va);
	context->version = cpu_to_le16(1);
	context->size = cpu_to_le16(sizeof(*context));
	context->config = cpu_to_le32(ep->cap);
	context->pi_addr = cpu_to_le64(btdev->pi.dma_addr);
	context->rb_hia_addr = cpu_to_le64(btdev->rb_hia.dma_addr);
	context->rb_tia_addr = cpu_to_le64(btdev->rb_tia.dma_addr);
	context->nr_rbs = cpu_to_le16(ARRAY_SIZE(rbs) + 1);
	context->mtb_addr = cpu_to_le64(btdev->mtb.dma_addr);
	context->mtb_nr_entries = cpu_to_le16(ARRAY_SIZE(mem->mtb));
	context->mtb_db_vec = cpu_to_le16(DB_VEC0);
	context->mtb_msi_vec = 0;
	context->mtb_ftr_size = cpu_to_le16((MAX_MTB_FOOTER >> 2));

	btdev->doorbell = &ep->db[le16_to_cpu(context->mtb_db_vec)];

	spin_lock_init(&btdev->mtb_lock);

	dev_dbg(dev, " %s ctx sz %d rb nr %u\n", __func__,
		le16_to_cpu(context->size),
		le16_to_cpu(context->nr_rbs));
	pr_hexd(dev, " ctx ", DUMP_PREFIX_OFFSET, 16, 1, context,
		le16_to_cpu(context->size));

	return 0;
}

static struct ring_buffer *clone_rb(struct btdev *btdev,
				    const struct ring_buffer *rb)
{
	struct device *dev = btdev->dev;
	struct ring_buffer *clone;

	clone = devm_kzalloc(dev, sizeof(*clone), GFP_KERNEL);
	if (!clone)
		return NULL;

	memcpy(clone, rb, sizeof(*clone));
	return clone;
}

static int bcm_ipc_register_ring_buffer(struct btdev *btdev,
					const struct ring_buffer *rb)
{
	int rc = 0;
	struct device *dev = btdev->dev;
	struct ring_buffer *clone;
	struct dma_pool *pool;

	if (!is_rb_supported(btdev, rb)) {
		rc = -ENOTSUPP;
		goto done;
	}

	dev_dbg(dev, "@%s %p %s\n", __func__, rb, rb->name);

	clone = clone_rb(btdev, rb);
	if (!clone)
		return -ENOMEM;

	/* validate buffer size for debug ring */
	if (clone->r.id == RB_ID_DEBUG)
		clone->max_buff_size = btdev->ep->mflags.dbg_buf_sz * 1024;

	/* create dma_pool */
	if (clone->max_buff_size > 0) {
		clone->mbr = kcalloc(le16_to_cpu(clone->r.nr_entries), sizeof(struct mbr),
					GFP_KERNEL);
		if (!clone->mbr) {
			devm_kfree(dev, clone);
			rc = -ENOMEM;
			goto done;
		}
		pool = dma_pool_create(rb->name,
				       dev,
				       clone->max_buff_size,
				       sizeof(u64),
				       0);
		if (!pool) {
			dev_err(dev, " %s failed to create rb %d dma pool\n",
				__func__, clone->r.id);
			kfree(clone->mbr);
			devm_kfree(dev, clone);
			rc = -ENOMEM;
			goto done;
		}
		clone->pool = pool;
	}

	clone->btdev = btdev;
	clone->shadow = 0U;

	tasklet_init(&clone->cmpl_tasklet, rb_completion_dpc,
		     (unsigned long)clone);
	tasklet_init(&clone->wm_tasklet, rb_watermark_dpc,
		     (unsigned long)clone);
	spin_lock_init(&clone->tx_lock);
	spin_lock_init(&clone->rx_lock);
	list_add_tail(&clone->node, &btdev->rb_list);

done:
	return rc;
}

static int bcm_ipc_register_ring_buffers(struct btdev *btdev)
{
	int i, rc = 0;

	for (i = 0; i < ARRAY_SIZE(rbs); ++i) {
		rc = bcm_ipc_register_ring_buffer(btdev, rbs[i]);
		if (rc && rc != -ENOTSUPP)
			break;
	}

	return rc;
}

static void bcm_ipc_unregister_ring_buffer(struct btdev *btdev,
					   struct ring_buffer *rb)
{
	tasklet_kill(&rb->cmpl_tasklet);
	tasklet_kill(&rb->wm_tasklet);
	dma_pool_destroy(rb->pool);
	kfree(rb->mbr);
}

static void rb_release_buffer(struct ring_buffer *rb, int idx)
{
	void *va;
	dma_addr_t dma;

	if (!rb->mbr)
		return;

	va = rb->mbr[idx].vas;
	dma = rb->mbr[idx].addrs;

	if (va && dma) {
		dma_pool_free(rb->pool, va, dma);
		memset(&rb->mbr[idx], 0, sizeof(struct mbr));
	}
}

static void bcm_ipc_flush_io(struct btdev *btdev, struct ring_buffer *rb)
{
	unsigned long flags;
	u16 ti, hi;

	spin_lock_irqsave(&rb->tx_lock, flags);

	ti = rb_tail(btdev, rb->r.id);
	hi = *rb_head(btdev, rb->r.id);

	while (ti != hi) {
		rb_release_buffer(rb, ti);
		ti = ((ti + 1) & (rb->r.nr_entries - 1));
	}

	spin_unlock_irqrestore(&rb->tx_lock, flags);
}

static void bcm_ipc_unregister_ring_buffers(struct btdev *btdev)
{
	struct ring_buffer *rb;

	while (!list_empty(&btdev->rb_list)) {
		rb = list_first_entry(&btdev->rb_list, struct ring_buffer, node);
		if (!rb)
			continue;
		bcm_ipc_flush_io(btdev, rb);
		bcm_ipc_unregister_ring_buffer(btdev, rb);
		list_del(&rb->node);
	}
}

/**
 * Broadcom IPC: allocate IPC memory
 *
 * Calculates size and allocate memory for Contex and Peripharal
 * Information data structured, registered ring buffers, updates
 * memory window and then configure context
 */
static int bcm_ipc_allocate_mem(struct btdev *btdev)
{
	int rc = 0;
	u16 nr, ftr;
	size_t sz = 0, rb_size;
	struct ring_buffer *rb;
	struct device *dev = btdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	/* Calculate ring buffers size */
	list_for_each_entry(rb, &btdev->rb_list, node) {

		nr = rb->r.nr_entries;
		if (!nr)
			continue;

		ftr = rb->r.ftr_size;
		sz += nr * (sizeof(struct rb_desc) + ftr + rb->max_buff_size);

	}
	rb_size = sz;

	if (!sz) {
		dev_err(dev, " %s invalid ring buffers config", __func__);
		return -EINVAL;
	}

	/* Calculate context size */
	sz += sizeof(struct __rb_layout);

	btdev->r_mem.size = (sz | (~(~0 << PAGE_SHIFT))) + 1;

	dev_dbg(dev, " %s mem req %ld alloc %ld rb %ld\n", __func__, sz,
		btdev->r_mem.size, rb_size);

	btdev->r_mem.va = dma_alloc_coherent(dev, btdev->r_mem.size,
					   &btdev->r_mem.dma_addr, GFP_KERNEL);
	if (!btdev->r_mem.va) {
		rc = -ENOMEM;
		dev_err(dev, " %s failed to allocated coherent mem %ld\n",
			__func__, btdev->r_mem.size);
		goto err_out;
	}
	memset(btdev->r_mem.va, 0, btdev->r_mem.size);

	update_mem_win(btdev->ep, btdev->r_mem.dma_addr, btdev->r_mem.size);
	btdev->free_r_mem.va = btdev->r_mem.va;
	btdev->free_r_mem.dma_addr = btdev->r_mem.dma_addr;

	rc = bcm_configure_ctx(btdev,
			       btdev->r_mem.va + rb_size,
			       btdev->r_mem.dma_addr + rb_size);
	if (rc)
		goto err_free;

	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return 0;

err_free:
	dma_free_coherent(dev,
			  btdev->r_mem.size,
			  btdev->r_mem.va,
			  btdev->r_mem.dma_addr);
err_out:
	dev_err(dev, "-%s %d\n", __func__, rc);
	return rc;
}

/**
 * Broadcom IPC: Message Ring Buffer worker
 */
static void bcm_mtb_dpc(unsigned long ctx)
{
	struct btdev *btdev = (struct btdev *)ctx;

	bcm_ipc_complete_msg(btdev);
}

/**
 * Broadcom IPC: create ipc device
 */

int bcm_create_ipc(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	struct btdev *btdev;
	int rc = 0;

	dev_dbg(dev, "+%s\n", __func__);

	btdev = devm_kzalloc(dev, sizeof(*btdev), GFP_KERNEL);
	if (!btdev) {
		rc = -ENOMEM;
		goto err_no_mem;
	}

	ep->btdev = btdev;
	btdev->ep = ep;
	btdev->dev = dev;

	INIT_LIST_HEAD(&btdev->rb_list);

	spin_lock_init(&btdev->state_lock);
	ipc_set_ipc_state(btdev, BTPCIE_IPC_UNINIT);

	rc = bcm_ipc_register_ring_buffers(btdev);
	if (rc && rc != -ENOTSUPP)
		goto err_rb_reg;

	rc = bcm_ipc_allocate_mem(btdev);
	if (rc)
		goto err_rb_reg;

	init_waitqueue_head(&btdev->ipc_fsm.waitq);
	btdev->ipc_fsm.status = IPCS_UNINIT;

	ipc_set_ipc_state(btdev, BTPCIE_IPC_INIT);

	tasklet_init(&btdev->mtb_tasklet, bcm_mtb_dpc, (unsigned long)btdev);
	init_waitqueue_head(&btdev->wait_msg);
	init_waitqueue_head(&btdev->sleep_waitq);
	ep->sm_wq = create_workqueue("sm-wq");
	if (ep->sm_wq == NULL) {
		dev_err(dev, " cannot create sm-wq\n");
		rc = -ENOMEM;
		goto err_starting;
	}
	ipc_set_ipc_state(btdev, BTPCIE_IPC_STARTING);

	INIT_DELAYED_WORK(&btdev->fsm_2_running, ipc_fsm_2_running);

	INIT_DELAYED_WORK(&btdev->pb_timer.on_expire_w, planb_dpc);
#if LINUX_VERSION_CODE <= KERNEL_VERSION(5, 11, 12)
	hrtimer_init(&btdev->pb_timer.timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	btdev->pb_timer.timer.function = planb_timer_expired;
#else
	hrtimer_setup(&btdev->pb_timer.timer,
	       	      planb_timer_expired,
	       	      CLOCK_MONOTONIC,
	       	      HRTIMER_MODE_REL);
#endif
	btdev->pb_timer.btdev = ep->btdev;
	atomic_set(&btdev->planb_cd_on, 0);

	atomic_set(&ep->coredump_stage, 0);
	atomic_set(&btdev->p_sleep_state, SS_ACTIVE);
	atomic_set(&btdev->h_sleep_state, SS_ACTIVE);

	rc = register_upper_devices(btdev);
	if (rc)
		goto err_starting;

	create_dbg_ipc(btdev);

	/* sm skips BTPCIE_IPC_STARTING state intentionally */
	ipc_set_ipc_state(btdev, BTPCIE_IPC_RUNNING);
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return 0;

err_starting:
	dma_free_coherent(dev,
			  btdev->r_mem.size,
			  btdev->r_mem.va,
			  btdev->r_mem.dma_addr);
	if (ep->sm_wq)
		destroy_workqueue(ep->sm_wq);
err_rb_reg:
	bcm_ipc_unregister_ring_buffers(btdev);
err_no_mem:
	ipc_set_ipc_state(btdev, BTPCIE_IPC_UNINIT);
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

#define FLR_WAIT_TIMEOUT	(msecs_to_jiffies(500))

/**
 * Broadcom IPC: Remove IPC device, release resources...
 */
void bcm_delete_ipc(struct btpcie_endpoint *ep)
{
	struct btdev *btdev = ep->btdev;
	struct bcm_periph_info *pi;
	struct device *dev;
/* FIXME: implement quiescing proper */
	#if 0
	bool do_quiesce;
#endif
	int rc;

	if (!btdev)
		return;

	dev = btdev->dev;
	pi = btdev->pi.va;

	dev_dbg(dev, "+%s\n", __func__);

/* FIXME: implement quiescing proper */
	#if 0
		do_quiesce = (le32_to_cpu(pi->boot_stage) == BS_OS) &&
		     (le32_to_cpu(pi->ipc_status) == IPCS_RUNNING) &&
		test_bit(0, &ep->q_on_rm);

	if (do_quiesce)
		ipc_quiesce_msg(btdev, false);
#endif

	ep->msi0_handler = NULL;

	ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPING);
	if (test_bit(1, &ep->mflags.q_on_rm)) {
		wait_on_bit_timeout(&ep->boot.flags, FLR_WAIT_BIT,
				    TASK_INTERRUPTIBLE,
				    FLR_WAIT_TIMEOUT);
		rc = btpcie_flr(ep, 0);
	}
	ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPED);

	deregister_upper_devices(btdev);

	cancel_delayed_work_sync(&btdev->fsm_2_running);
	cancel_delayed_work_sync(&btdev->pb_timer.on_expire_w);
	flush_workqueue(ep->sm_wq);

	hrtimer_cancel(&btdev->pb_timer.timer);

	tasklet_kill(&btdev->mtb_tasklet);
	destroy_workqueue(ep->sm_wq);

	bcm_ipc_unregister_ring_buffers(btdev);

	bcm_ipc_detach_rbs(btdev);

	ipc_free_snapshot(ep);
	dma_free_coherent(dev,
			  btdev->r_mem.size,
			  btdev->r_mem.va,
			  btdev->r_mem.dma_addr);
	devm_kfree(btdev->dev, btdev);
	ep->btdev = NULL;

	dev_dbg(dev, "-%s\n", __func__);
}

static int bcm_ipc_complete_msg(struct btdev *btdev)
{
	u16 ti;
	struct device *dev;
	struct rb_desc *td;
	const struct bcm_ctx_info *ctx = (const struct bcm_ctx_info *)(btdev->ctx.va);
	union {
		struct rb_open_msg rb_open;
		struct rb_open_msg rb_close;
	} *msg;

	if (!btdev) {
		dev_err(dev, " %s invalid btdev\n", __func__);
		return -ENODEV;
	}
	dev = btdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	ti = rb_tail(btdev, 0);

	/* Ensure tail index read completes before reading message
	 * descriptor or data from the message ring.
	 *
	 * The peripheral writes message data, updates descriptor, then
	 * updates tail index. We must ensure proper ordering of our reads.
	 */
	dma_rmb();

	while (btdev->mtb_shadow != ti) {

		td = (struct rb_desc *)&(((struct mtb *)(btdev->mtb.va))[btdev->mtb_shadow]);
		msg = (void *)td + sizeof(*td);
		switch (msg->rb_open.type) {
		case BCM_MT_RB_OPEN:
			clear_bit(msg->rb_open.id, &btdev->r_op_mask);
			break;
		case BCM_MT_RB_CLOSE:
			clear_bit(msg->rb_close.id, &btdev->r_op_mask);
			break;
		case BCM_MT_SNAPSHOT:
			break;
		}

		btdev->mtb_shadow = ((btdev->mtb_shadow + 1)
			   & (le16_to_cpu(ctx->mtb_nr_entries) - 1));

		atomic_set(&btdev->msg_status, msg->rb_open.type);
		wake_up(&btdev->wait_msg);
	}

	dev_dbg(dev, "-%s\n", __func__);
	return 0;
}

static int bcm_ipc_complete_io(struct btdev *btdev, struct ring_buffer *rb)
{
	unsigned long rx_flags, tx_flags;
	struct device *dev;
	struct rb_desc *td;
	size_t sz;
	u8 *data;
	u16 ti;

	if (unlikely(!btdev)) {
		pr_err(" %s invalid btdev\n", __func__);
		return -ENODEV;
	}
	dev = btdev->dev;

	dev_dbg(dev, "+%s\n", __func__);

	if (unlikely(rb->r.nr_entries <= 0)) {
		dev_err(dev, " %s invalid rb %d config\n", __func__, rb->r.id);
		return -EIO;
	}

	spin_lock_irqsave(&rb->rx_lock, rx_flags);

	ti = rb_tail(btdev, rb->r.id);

	/* Ensure the tail index read completes and is visible before
	 * reading descriptor or packet data from the ring.
	 *
	 * The peripheral updates descriptors, writes data, then updates the
	 * tail index. We must ensure we don't read descriptor/data before
	 * the tail index read completes, otherwise we might see stale data.
	 *
	 * Use dma_rmb() because the ring and data are DMA-coherent memory
	 * that the peripheral writes via PCIe.
	 */
	dma_rmb();

	while (rb->shadow != ti) {
		bool wm_chk = true;

		td = rb_td_va(rb, rb->shadow);
		if (unlikely(!td)) {
			dev_err(dev, "-%s invalid td %d\n", __func__,
				rb->shadow);
			spin_unlock_irqrestore(&rb->rx_lock, rx_flags);
			return -EIO;
		}

		dev_dbg_td(dev, td, NULL, 0, " td  < ", true);

		data = get_rb_data(rb, td, &sz);
		switch (rb->r.id) {
		case RB_ID_HCI_CMD:
		case RB_ID_ACLH2D:
		case RB_ID_SCOH2D:
		case RB_ID_SPINELH2D:
		case RB_ID_ISOH2D:
			wm_chk = false;
			break;
		case RB_ID_HCI_EVT:
			recv_hci_io(btdev, data, sz);
			break;
		case RB_ID_ACLD2H:
			recv_acl_io(btdev, data, sz);
			break;
		case RB_ID_SCOD2H:
			recv_sco_io(btdev, data, sz);
			break;
		case RB_ID_DEBUG:
			recv_dbg_io(btdev, data, sz);
			break;
		case RB_ID_SPINELD2H:
			recv_spinel_io(btdev, data, sz);
			break;
	#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
		case RB_ID_ISOD2H:
			recv_isodata_io(btdev, data, sz);
			break;
	#endif
		}

		spin_lock_irqsave(&rb->tx_lock, tx_flags);
		rb_release_buffer(rb, rb->shadow);
		rb->shadow = ((rb->shadow + 1) & (rb->r.nr_entries - 1));
		spin_unlock_irqrestore(&rb->tx_lock, tx_flags);

		if (wm_chk) {
			rb->stat.io_cnt++;
			rb->stat.bytes_cnt += sz;
			tasklet_schedule(&rb->wm_tasklet);
		}
	}

	spin_unlock_irqrestore(&rb->rx_lock, rx_flags);
	dev_dbg(dev, "-%s\n", __func__);
	return 0;
}

static
int chk_late_sleep_ntfy(struct btdev *btdev,
			const enum sleep_state p_state,
			const enum sleep_state h_state)
{
	const struct bcm_periph_info *pi = (struct bcm_periph_info *)btdev->pi.va;
	u32 sleep_ntfy = le32_to_cpu(pi->sleep_notif);

	chk_sleep_wake(btdev, sleep_ntfy);
	return p_state != atomic_read(&btdev->p_sleep_state) ||
	       h_state != atomic_read(&btdev->h_sleep_state);
}

/*
 * Async wakeup.
 *
 * It check if peripheral is in sleep state, send a wakeup signal
 * and returns -EAGAIN immediately. If peripheral is in active state,
 * it return 0.
 *
 * This function can be called from atomic/interrupt contex.
 */
static int ipc_wakeup_periph(struct btdev *btdev)
{
	int rc = -EAGAIN;
	struct device *dev = btdev->dev;
	enum sleep_state p_state;
	enum sleep_state h_state;

retry:
	p_state = atomic_read(&btdev->p_sleep_state);
	h_state = atomic_read(&btdev->h_sleep_state);

	dev_dbg(dev, "+%s p:%d h:%d\n", __func__, p_state, h_state);

	/* check if in (D3) suspend state */
	if (h_state == SS_HOST_SLEEP) {
		rc = btpcie_resume(btdev->ep->pdev);
		goto out;
	}

	if (p_state == SS_PERIPH_SLEEP) {
		atomic_set(&btdev->p_sleep_state, SS_WAKE_WAIT);
		ring_sleep_ctrl(btdev->ep, SS_PERIPH_WAKE);
	} else if (p_state == SS_HOST_SLEEP) {
		ring_sleep_ctrl(btdev->ep, SS_ACTIVE);
	} else if (p_state == SS_WAKE_WAIT) {
		if (chk_late_sleep_ntfy(btdev, p_state, h_state))
			goto retry;
		/* otherwise, keep waiting ... */
	} else {
		rc = 0;
		goto out;
	}

out:
	dev_dbg(dev, "-%s p:%d\n", __func__, atomic_read(&btdev->p_sleep_state));
	return rc;
}

/*
 * Blocking wakeup.
 *
 * it checks if peripheral is in sleep mode, send a wakeup signal and wait till
 * peripheral responds. If peripheral is in active state, it returns 0
 * immediatly.
 *
 * This function can only be called in process context.
 */
static int ipc_wakeup_periph_block(struct btdev *btdev)
{
	int rc = 0;
	long t;
	struct device *dev = btdev->dev;
	enum sleep_state p_state = atomic_read(&btdev->p_sleep_state);
	enum sleep_state h_state = atomic_read(&btdev->h_sleep_state);
	const long timeout = IPC_SLEEP_TIMEOUT;

	dev_dbg(dev, "+%s p:%d h:%d\n", __func__, p_state, h_state);

	/* check if in (D3) suspend state */
	if (h_state == SS_HOST_SLEEP) {
		rc = btpcie_resume(btdev->ep->pdev);
		goto out;
	}

	if (p_state == SS_PERIPH_SLEEP)
		ring_sleep_ctrl(btdev->ep, SS_PERIPH_WAKE);
	else if (p_state == SS_HOST_SLEEP)
		ring_sleep_ctrl(btdev->ep, SS_ACTIVE);
	else
		goto out;

	t = wait_event_interruptible_timeout(btdev->sleep_waitq,
			(atomic_read(&btdev->p_sleep_state) == SS_ACTIVE),
			timeout);

	if (t <= 0) {
		dev_err(dev, " %s timed out\n", __func__);
		atomic_set(&btdev->p_sleep_state, p_state);
		return -EBUSY;
	}

out:
	dev_dbg(dev, "-%s p:%d\n", __func__, atomic_read(&btdev->p_sleep_state));
	return rc;
}

/*
 * Submit a message to MTR
 *
 *
 */
static int
submit_msg_helper(struct btdev *btdev, const u8 *msg, ssize_t len, bool ding)
{
	int rc;

	rc = ipc_wakeup_periph_block(btdev);
	if (rc)
		return rc;

	rc = bcm_ipc_submit_msg(btdev, msg, len, ding);
	return rc;
}

static int bcm_ipc_submit_msg(struct btdev *btdev, const u8 *msg,
			      ssize_t len, bool rdb)
{
	void *va;
	u16 ti, *hi;
	struct device *dev;
	struct rb_desc *td;
	unsigned long flags;
	struct bcm_ctx_info *ctx;

	if (!btdev) {
		pr_err(" %s invalid IO\n", __func__);
		return -EIO;
	}

	dev = btdev->dev;
	ctx = btdev->ctx.va;

	if (le16_to_cpu(ctx->mtb_nr_entries) <= 0) {
		dev_err(dev, " %s invalid mtb config\n", __func__);
		return -EIO;
	}

	if (!le16_to_cpu(ctx->mtb_ftr_size)) {
		dev_err(dev, " %s invalid mtb footer\n", __func__);
		return -EIO;
	}

	spin_lock_irqsave(&btdev->mtb_lock, flags);

	ti = rb_tail(btdev, 0);
	hi = rb_head(btdev, 0);

	if (CIRC_SPACE(*hi, btdev->mtb_shadow, le16_to_cpu(ctx->mtb_nr_entries)) <= 0) {
		spin_unlock_irqrestore(&btdev->mtb_lock, flags);
		dev_err(dev, " %s mtb full\n", __func__);
		return -ENOMEM;
	}

	atomic_set(&btdev->msg_status, 0);

	td = (struct rb_desc *)&(((struct mtb *)(btdev->mtb.va))[*hi]);
	memset((void *)td, 0, sizeof(struct mtb));
	td->type = FOOTER_VALID;
	va = (void *)td + sizeof(*td);

	td->size = len;
	memcpy(va, msg, td->size);

	dev_dbg(dev, " %-16s mtb       s%03x:t%03x:h%03x tag %04x size %05u io %04u:%04u %px\n",
		__func__,
		btdev->mtb_shadow,
		ti,
		*hi,
		td->tag,
		td->size,
		btdev->mtb_stat.io_cnt,
		btdev->mtb_stat.bytes_cnt,
		td);

	dev_dbg_td(dev, td, va, td->size, " msg > ", true);
	dev_dbg(dev, " %s td %px va %px\n", __func__, td, va);

	/* Ensure descriptor fields and data are written to memory
	 * before updating the head index that makes the descriptor visible
	 * to the peripheral.
	 *
	 * Use dma_wmb() instead of smp_wmb() because the ring buffer memory
	 * is allocated via dma_alloc_coherent() and may be accessed by
	 * the device via DMA.
	 */
	dma_wmb();

	*hi = ((*hi + 1) & (le16_to_cpu(ctx->mtb_nr_entries) - 1));

	spin_unlock_irqrestore(&btdev->mtb_lock, flags);

	if (rdb && (btdev->state == BTPCIE_IPC_RUNNING  ||
		    btdev->state == BTPCIE_IPC_STARTING ||
		    btdev->state == BTPCIE_IPC_STOPPING ||
		    btdev->state == BTPCIE_IPC_STOPPED)) {
		/* Ensure head index write is visible to the peripheral
		 * before ringing the doorbell. The doorbell write notifies the
		 * peripheral that new work is available; it must not see the
		 * doorbell write before the head index update.
		 */
		dma_wmb();
		ring_doorbell(btdev->doorbell, *hi, td->size, false);
		dev_dbg_rb_idx(btdev);
	}
	return (int)(*hi);
}

static void *rb_addr_va(const struct ring_buffer *rb, const u16 idx)
{
	const unsigned int td_sz = sizeof(struct rb_desc);
	const unsigned int ftr = (rb->r.ftr_size << 2);

	return rb->mem.va + idx * (td_sz + ftr);
}

/* TODO: move ringing the doorbell outside of submit functions */
static int bcm_ipc_submit_io(struct btdev *btdev, u8 id,
			     const u8 *pkt, ssize_t len, const bool allow)
{
	void *va;
	struct device *dev;
	struct rb_desc *td;
	unsigned long flags;
	struct ring_buffer *rb;
	u16 ti, *hi, ftr;
	int rc = 0;

	if (!btdev) {
		pr_err(" %s invalid IO\n", __func__);
		return -EIO;
	}

	dev = btdev->dev;

	rb = find_rb(btdev, id);
	if (!rb || 0 == le16_to_cpu(rb->r.nr_entries)) {
		dev_err(dev, " %s invalid rb %d config\n", __func__, id);
		return -EIO;
	}

	spin_lock_irqsave(&rb->tx_lock, flags);

	ti = rb_tail(btdev, id);
	hi = rb_head(btdev, id);

	if (CIRC_SPACE(*hi, rb->shadow, le16_to_cpu(rb->r.nr_entries)) <= 0) {
		spin_unlock_irqrestore(&rb->tx_lock, flags);
		dev_err(dev, " %s ring %d full\n", __func__, id);
		return -ENOMEM;
	}

	td = rb_addr_va(rb, *hi);
	ftr = (rb->r.ftr_size << 2);
	if (len <= ftr) {
		td->type = FOOTER_VALID;
		td->size = len;
		va = (void *)td + sizeof(*td);
		memset(va, 0, (rb->r.ftr_size << 2));
	} else if (ftr < len && len <= rb->max_buff_size) {
		if (!rb->mbr) {
			spin_unlock_irqrestore(&rb->tx_lock, flags);
			dev_err(dev, " %s invalid io over ring %d\n", __func__,
				id);
			return -EIO;
		}
		rb->mbr[*hi].vas = dma_pool_zalloc(rb->pool, GFP_ATOMIC, &td->addr);
		if (!rb->mbr[*hi].vas) {
			spin_unlock_irqrestore(&rb->tx_lock, flags);
			return -ENOMEM;
		}
		rb->mbr[*hi].addrs = td->addr;	/* cache for later use */
		td->type = BUFFER_VALID;
		td->size = len;
		va = rb->mbr[*hi].vas;
		memset(va, 0, td->size);

		/* update_mem_win(btdev->ep, td->addr, td->size); */
	} else {
		spin_unlock_irqrestore(&rb->tx_lock, flags);
		dev_err(dev, " %s rb %d packet size %ld too large\n", __func__,
			id, len);
		return -EIO;
	}

	if (pkt && td->size > 0) {
		memcpy(va, pkt, td->size);
		rb->stat.io_cnt++;
		rb->stat.bytes_cnt += td->size;
	}

	dev_dbg(dev, " %-16s rb %d s%03x:t%03x:h%03x tag %04x size %05u io %04u:%04u %c %px\n",
		__func__,
		rb->r.id,
		rb->shadow,
		ti,
		*hi,
		td != NULL ? td->tag  : 0U,
		td != NULL ? td->size : 0U,
		rb->stat.io_cnt,
		rb->stat.bytes_cnt,
		(allow ? '!':'?'),
		td);

	dev_dbg_td(dev, td, va, td->size, " td  > ", true);

	/* Ensure all descriptor fields and packet data are written
	 * to DMA-coherent memory before updating the head index.
	 *
	 * For FOOTER_VALID: Ensures data copied into footer is visible
	 * For BUFFER_VALID: Ensures td->addr and buffer contents are visible
	 *
	 * This prevents the peripheral from seeing an updated head index
	 * but reading stale/incomplete descriptor or data.
	 */
	dma_wmb();

	*hi = ((*hi + 1) & (rb->r.nr_entries - 1));

	spin_unlock_irqrestore(&rb->tx_lock, flags);

	if (allow) {
		const bool ding = !!(btdev->state == BTPCIE_IPC_RUNNING);

		/* Ensure head index write is visible before doorbell.
		 * The doorbell notifies the peripheral of available work.
		 */
		dma_wmb();
		rc = ring_doorbell(rb->doorbell, *hi, len, !ding);
		dev_dbg_rb_idx(btdev);
	}

	return rc;
}

/*
 * Sumbit IO
 *
 * If submission failed, return value is negative.
 * For succesful submission, returns ring's new head index
 *
 */

static
int async_submit_io_helper(struct btdev *btdev, u16 id, const u8 *data,
			   ssize_t len, bool allow)
{
	int rc;

	if (btdev->state == BTPCIE_IPC_ERROR)
		return -EIO;

	rc = ipc_wakeup_periph(btdev);
	if (rc)
		return rc;

	rc = bcm_ipc_submit_io(btdev, id, data, len, allow);

	return rc;
}

__maybe_unused
static int async_submit_acl_io(struct btdev *btdev, u16 id, const u8 *data,
			       ssize_t len, bool allow)
{
	dev_dbg_pkt(btdev->ep, id, data, len, " acl tx  ");
	return async_submit_io_helper(btdev, id, data, len, allow);
}

__maybe_unused
static int async_submit_sco_io(struct btdev *btdev, u16 id, const u8 *data,
			       ssize_t len, bool allow)
{
	dev_dbg_pkt(btdev->ep, id, data, len, " sco tx  ");
	return async_submit_io_helper(btdev, id, data, len, allow);
}

__maybe_unused
static int async_submit_spinel_io(struct btdev *btdev, u16 id, const u8 *data,
				  ssize_t len, bool allow)
{
	dev_dbg_pkt(btdev->ep, id, data, len, " spinel tx  ");
	return async_submit_io_helper(btdev, id, data, len, allow);
}

static int
submit_io_helper(struct btdev *btdev, u16 id, struct sk_buff *skb, bool allow)
{
	int rc;

	if (btdev->state == BTPCIE_IPC_ERROR || !skb)
		return -EIO;

	rc = ipc_wakeup_periph_block(btdev);
	if (rc)
		return rc;

	rc = bcm_ipc_submit_io(btdev, id, skb->data, skb->len, allow);

	return rc;
}

__maybe_unused
static int ipc_close_ring_buffer(struct btdev *btdev, u16 id)
{
	int ret, t;
	struct device *dev = btdev->dev;
	const long timeout = IPC_ATTACH_SRV_TIMEOUT;
	struct rb_close_msg msg;
	struct ring_buffer *rb;

	dev_dbg(dev, "+%s\n", __func__);

	rb = find_rb(btdev, id);
	if (!rb) {
		dev_err(dev, "-%s invalid ring buffer %d\n", __func__, id);
		return -EINVAL;
	}

	msg.type = BCM_MT_RB_CLOSE;
	msg.id = id;

	pr_hexd(dev, " close rb ", DUMP_PREFIX_OFFSET, 32, 1, &msg,
		sizeof(msg));

	/* set semaphore-like bit for competion */
	set_bit(msg.id, &btdev->r_op_mask);

	ret = submit_msg_helper(btdev, (const u8 *)&msg, sizeof(msg), true);
	if (ret >= 0) {
		t = wait_event_timeout(btdev->wait_msg,
			(atomic_read(&btdev->msg_status) == rb->r.type),
			timeout);

		if (t <= 0) {
			dev_err(dev, " %s timeout: id %d time %d\n",
				__func__, msg.id, t);
			ret = -EINVAL;
			goto out;
		}
	}

out:
	dev_dbg(dev, "-%s %d\n", __func__, ret);
	return ret;
}

static int assign_rb_addresses(struct btdev *btdev, struct ring_buffer *rb)
{
	const size_t td_sz = sizeof(struct rb_desc);
	struct device *dev = btdev->dev;
	unsigned int ftr, nr;
	size_t offset;

	if (!rb) {
		dev_err(dev, " %s invalid ring buffer\n", __func__);
		return -EINVAL;
	}

	nr = rb->r.nr_entries;
	NEXT_PWR2(nr);
	ftr = (rb->r.ftr_size << 2);

	offset = nr * (td_sz + ftr);
	/* TODO: check if mem still available */

	rb->r.ring_addr = cpu_to_le64(btdev->free_r_mem.dma_addr);
	rb->mem.dma_addr = le64_to_cpu(rb->r.ring_addr);
	rb->mem.va = btdev->free_r_mem.va;

	btdev->free_r_mem.dma_addr += offset;
	btdev->free_r_mem.va += offset;

	return 0;
}

static int ipc_open_ring_buffer(struct btdev *btdev,
				struct ring_buffer *rb,
				int async)
{
	int rc, t;
	struct device *dev = btdev->dev;
	const ssize_t sz = sizeof(rb->r);
	const long timeout = IPC_ATTACH_SRV_TIMEOUT;

	dev_dbg(dev, "+%s\n", __func__);

	rb->r.type = BCM_MT_RB_OPEN;
	rc =  assign_rb_addresses(btdev, rb);
	if (rc)
		goto out;

	pr_hexd(dev, " open rb ", DUMP_PREFIX_OFFSET, 16, 1, &(rb->r),
		sizeof(rb->r));

	rb->doorbell = &btdev->ep->db[le16_to_cpu(rb->r.db_vec)];

	/* set semaphore-like bit for competion */
	set_bit(rb->r.id, &btdev->r_op_mask);

	rc = submit_msg_helper(btdev, (const u8 *)&(rb->r), sz, false);
	if (rc >= 0 && async) {
		t = wait_event_timeout(btdev->wait_msg,
			(atomic_read(&btdev->msg_status) == rb->r.type),
			timeout);

		if (t <= 0) {
			dev_err(dev, " %s timeout: id %d time %d\n",
				__func__, rb->r.id, t);
			rc = -EINVAL;
			goto out;
		}
	}

out:
	dev_dbg(dev, "-%s %d\n", __func__, rc);
	return rc;
}

static __maybe_unused
int __aux_msg(struct btdev *btdev, const void *data, size_t len, bool async)
{
	int err, t;
	const u8 type = (u8)(*(u8 *)data);
	struct device *dev = btdev->dev;
	const long timeout = IPC_TRAP_TIMEOUT;

	dev_dbg(dev, " %s: msg %d async %d\n", __func__, type, async);

	err = submit_msg_helper(btdev, data, len, true);

	if (err >= 0) {
		err = 0;

		if (async)
			return 0;

		t = wait_event_timeout(btdev->wait_msg,
				      (atomic_read(&btdev->msg_status) == type),
				      timeout);

		if (t <= 0) {
			dev_err(dev, " %s timeout: msg %d time %d\n",
				__func__, type, t);
			err = -EINVAL;
		}
	}
	return err;
}

static inline
__maybe_unused
int send_mmio_trap(struct btdev *btdev, long reason)
{
	btdev->ep->reason = reason;
	return ring_image_db(btdev->ep, MMIO_TRAP_MSG);
}

int ipc_trap_msg(struct btdev *btdev, long reason, bool can_sleep)
{
	int rc = 0;

	cancel_delayed_work_sync(&btdev->fsm_2_running);

#ifdef USE_IPC_TRAP
	rc = send_ipc_trap(btdev, reason, can_sleep);
#else
	rc = send_mmio_trap(btdev, reason);
#endif

	ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPED);
	start_planb_timer(btdev, PLANB_TIMEOUT);
	return rc;
}

int ipc_snapshot_msg(struct btdev *btdev, dma_addr_t addr, u32 size)
{
	struct snapshot_msg msg;

	memset(&msg, 0, sizeof(msg));
	msg.type = BCM_MT_SNAPSHOT;
	msg.addr = addr;
	msg.size = size;
	return __aux_msg(btdev, &msg, sizeof(msg), false);
}

static
int recv_hci_io(struct btdev *btdev, u8 *data, int size)
{
	if (unlikely(btdev->hci == NULL || btdev->hci->recv_frame == NULL))
		return 0;

	dev_dbg_pkt(btdev->ep, RB_ID_HCI_EVT, data, size, " hci evt ");
	return btdev->hci->recv_frame(btdev, HCI_EVENT_PKT, data, size);
}
static
int recv_acl_io(struct btdev *btdev, u8 *data, int size)
{
	if (unlikely(btdev->hci == NULL || btdev->hci->recv_frame == NULL))
		return 0;

	dev_dbg_pkt(btdev->ep, RB_ID_ACLD2H, data, size, " acl rx  ");
	return btdev->hci->recv_frame(btdev, HCI_ACLDATA_PKT, data, size);
}

static
int recv_sco_io(struct btdev *btdev, u8 *data, int size)
{
	if (unlikely(btdev->hci == NULL || btdev->hci->recv_frame == NULL))
		return 0;

	dev_dbg_pkt(btdev->ep, RB_ID_SCOD2H, data, size, " sco rx  ");
	return btdev->hci->recv_frame(btdev, HCI_SCODATA_PKT, data, size);
}

#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
static
int recv_isodata_io(struct btdev *btdev, u8 *data, int size)
{
	if (unlikely(btdev->hci == NULL || btdev->hci->recv_frame == NULL))
		return 0;

	dev_dbg_pkt(btdev->ep, RB_ID_ISOD2H, data, size, " iso rx  ");
	return btdev->hci->recv_frame(btdev, HCI_ISODATA_PKT, data, size);
}
#endif

static
int recv_spinel_io(struct btdev *btdev, u8 *data, int size)
{
	if (unlikely(btdev->thread == NULL || btdev->thread->recv_frame == NULL))
		return 0;

	dev_dbg_pkt(btdev->ep, RB_ID_SPINELD2H, data, size, " spinel rx  ");
	return btdev->thread->recv_frame(btdev, 0, data, size);
}

void ipc_tx_work(struct work_struct *work)
{
	struct ue_device *udev = container_of(work, struct ue_device, tx_work);
	struct sk_buff *skb = NULL;
	const char *pfx = NULL;
	struct btdev *btdev;
	u8 id = 0U;

	if (unlikely(udev == NULL))
		return;

	btdev = udev->btdev;

	for (; (skb = skb_dequeue(&udev->tx_q)); ) {
		if (!skb)
			break;

		switch (hci_skb_pkt_type(skb)) {
		case HCI_COMMAND_PKT:
			id = RB_ID_HCI_CMD;
			pfx = " hci cmd   ";
			break;
		case PREFIX_DMA_LOOPBACK:
			id = RB_ID_ACLH2D;
			pfx = " dma tx    ";
			break;
		case HCI_ACLDATA_PKT:
			id = RB_ID_ACLH2D;
			pfx = " acl tx    ";
			break;
	#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 9)
		case HCI_ISODATA_PKT:
			id = RB_ID_ISOH2D;
			pfx = " iso tx    ";
			break;
	#endif
		case HCI_SCODATA_PKT:
			id = RB_ID_SCOH2D;
			pfx = " sco tx    ";
			break;
	#ifdef BTPCIE_SUPPORT_VENDOR_PKT
		case HCI_VENDOR_PKT:
			break;
	#endif
		case SPINEL_FRAME_DELIM:
			id = RB_ID_SPINELH2D;
			pfx = " spinel tx ";
			break;
		}

		if (id && pfx) {
			dev_dbg_pkt(btdev->ep, id, skb->data, skb->len, pfx);
			submit_io_helper(btdev, id, skb, true);
		}
		kfree_skb(skb);
	}
}

#define PADDING	0xAA

#ifdef DEBUG
#define LOG_TYPE_BT_REALTIME_LOG	2
#define LOG_TYPE_TRACE			7

struct ipc_log_header {
	u8 type;
	u8 rfu;
	u16 len;
	u32 timestamp;
};

struct realtime_log {
	struct ipc_log_header hdr;
	u32 seq_num;
	u8 buf[1];
};

static u32 expected_seq;
static void chk_dropped(struct device *dev, const unsigned char *buf, int size)
{
	struct realtime_log *p;

	if ((size <= sizeof(struct ipc_log_header) + sizeof(struct realtime_log))
	    || LOG_TYPE_BT_REALTIME_LOG != buf[0])
		return;

	p = (struct realtime_log *)buf;
	if (p->seq_num != expected_seq++)
		dev_warn(dev, " %s: seqn: %d, expd: %d: debug data may be dropped\n",
			 __func__, p->seq_num, expected_seq-1);
}
#else
static void chk_dropped(struct device *dev, const unsigned char *buf, int size)
{}
#endif

static
int recv_dbg_io(struct btdev *btdev, unsigned char *data, int size)
{
	const int bsz = (btdev->ep->mflags.dbg_buf_sz * 1024);
	const u8 pi = (size > 0) ? data[0] : 0x2;
	struct device *dev = btdev->dev;

	if (btdev->dbg == NULL)
		return 0;

	if (btdev->ep->mflags.padding) {
		memset(data+size, PADDING, bsz - size);
		size = bsz;
	}

	/* trap if packet indicator isn't what we expect */
	if (pi != 0x2 && pi != 0x7) {
		dev_err(dev, " %s: invalid pkt indicator %02X\n", __func__, pi);
		pr_hexd(dev, " dbg rx  ", DUMP_PREFIX_OFFSET, 16, 1, data, 16);
		ipc_trap_msg(btdev, KTR_INVALIDDBGPKT, true);
	}

	chk_dropped(dev, data, size);

	/* pass the data up to upper layer*/
	return btdev->dbg->recv_frame
		? btdev->dbg->recv_frame(btdev, 0, data, size)
		: 0;
}

static int open_rbs(struct btdev *btdev)
{
	struct ring_buffer *rb;
	int rc = 0;
	u16 *hi;

	btdev->r_op_mask = 0UL;
	list_for_each_entry(rb, &btdev->rb_list, node) {
		rc = ipc_open_ring_buffer(btdev, rb, false);
		if (rc < 0)
			return rc;
	}
	hi = rb_head(btdev, 0);

	if (btdev->state == BTPCIE_IPC_RUNNING  ||
	    btdev->state == BTPCIE_IPC_STARTING ||
	    btdev->state == BTPCIE_IPC_STOPPING ||
	    btdev->state == BTPCIE_IPC_STOPPED) {
		ring_doorbell(btdev->doorbell, *hi, 0, false);
		dev_dbg_rb_idx(btdev);
	}
	return rc;
}

static int configure_rbs(struct btdev *btdev)
{
	struct ring_buffer *rb;

	if (!btdev)
		return -ENODEV;

	list_for_each_entry(rb, &btdev->rb_list, node)
		rb_chk_submit_downlink_buffers(rb);

	return 0;
}

static int bcm_attach_rbs(struct btdev *btdev)
{
	int t;
	struct device *dev;
	const long timeout = IPC_ATTACH_SRV_TIMEOUT;

	if (!btdev)
		return -ENODEV;

	dev = btdev->dev;

	/* Open BRCM IPC ring buffers */
	if (open_rbs(btdev) < 0)
		return -EIO;

	/* each complition clears ring's bit */
	t = wait_event_timeout(btdev->wait_msg,
			       (btdev->r_op_mask == 0),
			       timeout);

	if (t <= 0) {
		dev_err(dev, " %s m %lX timeout %d\n",
			__func__,
			btdev->r_op_mask,
			t);
		return -EIO;
	}

	if (configure_rbs(btdev))
		return -EIO;

	wake_up_interruptible(&btdev->ipc_fsm.waitq);
	return 0;
}

static void bcm_ipc_detach_rbs(struct btdev *btdev)
{
	struct ring_buffer *rb;

	list_for_each_entry(rb, &btdev->rb_list, node) {
		if (!rb)
			continue;
		/* TODO: reset ring buffer */
	}
}

int ipc_alloc_snapshot(struct btpcie_endpoint *ep, size_t size)
{
	struct device *dev = &ep->pdev->dev;
	struct __snapshot *sn = &ep->snapshot;

	if (sn->va != NULL && sn->size >= size) {
		memset(sn->va, 0, sn->size);
		return 0;
	}

	/* try freeing previously allocated memory */
	ipc_free_snapshot(ep);

	if (!size)
		return 0;

	sn->size = size;
	sn->allocsize = next_aligned(sn->size, PAGE_SHIFT);
	sn->va = dma_alloc_coherent(dev, sn->allocsize, &sn->dma_addr,
				    GFP_KERNEL);
	if (!sn->va)
		return -ENOMEM;

	update_mem_win(ep, sn->dma_addr, sn->size);

	dev_dbg(dev, " %s %px %016llx %d\n", __func__, sn->va, sn->dma_addr,
		sn->size);

	return 0;
}

void ipc_free_snapshot(struct btpcie_endpoint *ep)
{
	struct device *dev = &ep->pdev->dev;
	struct __snapshot *sn = &ep->snapshot;

	if (sn->va) {
		dma_free_coherent(dev, sn->allocsize, sn->va, sn->dma_addr);
		sn->allocsize = 0;
		sn->dma_addr = 0;
		sn->size = 0;
		sn->va = NULL;
	}
}

int ipc_suspend(struct btdev *btdev)
{
	unsigned long t;
	enum sleep_state h_state = atomic_read(&btdev->h_sleep_state);
	struct device *dev = btdev->dev;

	dev_dbg(dev, "+%s %d\n", __func__, (int)h_state);

	if (ipc_wakeup_periph_block(btdev))
		return -EBUSY;

	atomic_set(&btdev->h_sleep_state, SS_HOST_SLEEP_WAIT);
	ring_sleep_ctrl(btdev->ep, SS_HOST_SLEEP);

	t = wait_event_interruptible_timeout(
			btdev->sleep_waitq,
			(atomic_read(&btdev->h_sleep_state) == SS_HOST_SLEEP),
			IPC_SLEEP_TIMEOUT);

	if (t <= 0) {
		dev_err(dev, " %s timed out\n", __func__);
		atomic_set(&btdev->h_sleep_state, SS_ACTIVE);
		return -EBUSY;
	}

	dev_dbg(dev, "-%s h:%d p:%d\n", __func__,
		atomic_read(&btdev->h_sleep_state),
		atomic_read(&btdev->p_sleep_state));
	return 0;
}

int ipc_resume(struct btdev *btdev)
{
	enum sleep_state h_state = atomic_read(&btdev->h_sleep_state);
	struct device *dev = btdev->dev;

	dev_dbg(dev, "+%s %d\n", __func__, (int)h_state);

	atomic_set(&btdev->h_sleep_state, SS_ACTIVE);

	if (ipc_wakeup_periph_block(btdev))
		return -EAGAIN;

	dev_dbg(dev, "-%s h:%d p:%d\n", __func__,
		atomic_read(&btdev->h_sleep_state),
		atomic_read(&btdev->p_sleep_state));
	return 0;
}

static int ipc_to_init(struct btdev *btdev)
{
	int t;
	struct btpcie_endpoint *ep = btdev->ep;
	const long timeout = IPC_ATTACH_SRV_TIMEOUT * 4;

	if (read_ipc_status(ep) != IPCS_UNINIT)
		return -EINVAL;

	ring_ipc_ctrl(ep, IPCS_INIT);

	dev_dbg(btdev->dev, " %s sm status %d\n", __func__,
		btdev->ipc_fsm.status);

	t = wait_event_interruptible_timeout(btdev->ipc_fsm.waitq,
					     (btdev->ipc_fsm.status == IPCS_INIT),
					     timeout);

	if (t <= 0) {
		dev_err(btdev->dev, " %s: timed out", __func__);
		return -EINVAL;
	}

	return 0;
}

static int ipc_to_running(struct btdev *btdev)
{
	int t;
	struct btpcie_endpoint *ep = btdev->ep;
	const long timeout = IPC_ATTACH_SRV_TIMEOUT * 4;
	u32 status;

	/* check current IPC state */
	status = read_ipc_status(ep);
	if (!(status == IPCS_INIT || status == IPCS_QUIESCE))
		return -EINVAL;

	ipc_update_mem_win(ep);
	ipc_update_ci_mmio(ep);
	ring_ipc_ctrl(ep, IPCS_RUNNING);

	t = wait_event_interruptible_timeout(btdev->ipc_fsm.waitq,
					(btdev->ipc_fsm.status == IPCS_RUNNING),
					timeout);

	if (t <= 0) {
		dev_err(btdev->dev, " %s: timed out", __func__);
		ipc_trap_msg(btdev, KTR_FSM_TRANSITION_FAILED, true);
		return -EINVAL;
	}
	ipc_set_ipc_state(btdev, BTPCIE_IPC_RUNNING);

	return 0;
}

int ipc_to_quiesce(struct btdev *btdev)
{
	struct btpcie_endpoint *ep = btdev->ep;
	const long timeout = IPC_TRAP_TIMEOUT;
	int t;

	/* check current IPC state */
	if (read_ipc_status(ep) != IPCS_RUNNING)
		return -EINVAL;

	ipc_set_ipc_state(btdev, BTPCIE_IPC_QUIESCING);
	ring_ipc_ctrl(ep, IPCS_QUIESCE);

	t = wait_event_interruptible_timeout(btdev->ipc_fsm.waitq,
					(btdev->ipc_fsm.status == IPCS_QUIESCE),
					timeout);

	if (t <= 0) {
		dev_err(btdev->dev, " %s: timed out", __func__);
		return -EINVAL;
	}
	ipc_set_ipc_state(btdev, BTPCIE_IPC_QUIESCED);

	return 0;
}

int ipc_to_unquiesce(struct btdev *btdev)
{
	struct btpcie_endpoint *ep = btdev->ep;
	const long timeout = IPC_TRAP_TIMEOUT;
	int t;

	/* check current IPC state */
	if (read_ipc_status(ep) != IPCS_QUIESCE)
		return -EINVAL;

	ipc_set_ipc_state(btdev, BTPCIE_IPC_STOPPING);
	ring_ipc_ctrl(ep, IPCS_RUNNING);

	t = wait_event_interruptible_timeout(btdev->ipc_fsm.waitq,
					(btdev->ipc_fsm.status == IPCS_RUNNING),
					timeout);

	if (t <= 0) {
		dev_err(btdev->dev, " %s: timed out", __func__);
		return -EINVAL;
	}
	ipc_set_ipc_state(btdev, BTPCIE_IPC_RUNNING);

	return 0;
}

int ipc_activate(struct btdev *btdev)
{
	int err;
	struct bcm_periph_info *pi = (struct bcm_periph_info *)btdev->pi.va;
	struct btpcie_endpoint *ep;
	struct device *dev = btdev->dev;
	u32 value = ~0U;

	dev_dbg(dev, "+%s\n", __func__);

	if (ipc_wakeup_periph_block(btdev)) {
		err = -EBUSY;
		goto out;
	}

	ep = btdev->ep;

	switch (le32_to_cpu(pi->boot_stage)) {
	case BS_ROM:
	case BS_SECONDARY:
		value = read_ipc_status(ep);
		break;

	case BS_OS:
		value = le32_to_cpu(pi->ipc_status);
		break;

	case BS_ABORT_HANDLER:
		err = btpcie_pull_coredump(btdev->ep);
		if (err == 0)
			write_coredump(dev,
				       btdev->ep->snapshot.va,
				       btdev->ep->snapshot.size);
		err = -EIO;
		goto out;
	}

	dev_dbg(dev, " %s ipc status %u\n", __func__, value);

	switch (value) {
	case IPCS_UNINIT:
		value = read_boot_stage(ep);

		if (value != BS_OS) {
			err = btpcie_pull_coredump(btdev->ep);
			if (err == 0)
				write_coredump(dev,
					       btdev->ep->snapshot.va,
					       btdev->ep->snapshot.size);
			dev_err(dev, " %s invalid boot stage %u\n",
				__func__, value);
			return -ENODEV;
		}

		err = ipc_to_init(btdev);
		dev_dbg(dev, " to init %d\n", err);
		if (err)
			return err;
		fallthrough;
	case IPCS_INIT:
		err = ipc_to_running(btdev);
		dev_dbg(dev, " to running %d\n", err);
		if (err)
			return err;
		fallthrough;
	case IPCS_RUNNING:
		err = 0;
		dev_dbg(dev, " ... running %d\n", err);
		break;

	default:
		err = -EINVAL;
		break;
	}

out:
	dev_dbg(dev, "-%s %d\n", __func__, err);
	return err;
}
