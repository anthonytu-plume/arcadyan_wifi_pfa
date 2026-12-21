/*
<:copyright-BRCM:2009:proprietary:standard

   Copyright (c) 2009 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*/

/*
 *******************************************************************************
 * File Name  : bpm_common.c
 *
 *******************************************************************************
 */
/* -----------------------------------------------------------------------------
 *                      Global Buffer Pool Manager (BPM)
 *                           Common layer
 * -----------------------------------------------------------------------------
 * When the system boots up all the buffers are owned by BPM.
 *
 * Interface Initialization:
 * ------------------------
 * When an interface is initialized, the interface assigns buffers to
 * descriptors in it's private RX ring by requesting buffer allocation
 * from BPM (APIs: gbpm_alloc_mult_buf() or gbpm_alloc_buf()),
 * and also informs BPM how many buffers were assigned to RX ring
 * (gbpm_resv_rx_buf()).
 *
 * Similarly, when an interface is uninitialized, the interface frees
 * buffers from descriptors in it's private RX ring by requesting buffer
 * free to BPM (APIs: gbpm_free_mult_buf() or gbpm_free_buf()),
 * and also informs BPM how many buffers were freed from RX ring
 * (gbpm_unresv_rx_buf()).
 *
 * Knowing the size of RX ring allows BPM to keep track of the reserved
 * buffers (assigned to rings) and hence find out how many dynamic buffers
 * are available, which can be shared between the interfaces in the system.
 *
 * Buffer Allocation:
 * ------------------
 * When a packet is received, the buffer is not immediately replenished
 * into RX ring, rather a count is incremented, to keep track of how many
 * buffer allocation requests are pending. This is done to delay as much
 * as possible going to BPM because of overheads (locking, cycles, etc.),
 * and it likely that the RX ring will be soon replenished with a recycled
 * buffer.
 *
 * When an interface's RX ring buffers usage (RX DMA queue depth) exceeds
 * the configured threshold (because the earlier used buffers are not yet
 * recycled to RX ring), the interface requests BPM for allocation of
 * more buffers. The buffer request is fullfilled from the available
 * dynamic buffers in BPM. After one or two such buffer allocation requests
 * equilibirium is established where the newly used buffers are replenished
 * with the recycled buffers.
 *
 * Buffer Free/Recycle:
 * --------------------
 *  After a packet is transmitted or dropped, the recycle function of
 *  RX interface is invoked. Recycle function first checks whether there
 *  is a space in the RX ring. If yes, the buffer is recycled to ring.
 *  If not, buffer is freed to BPM.
 *
 *
 * FkBuff_t:
 * Even though a Buffer has a FkBuff_t at the start of a buffer, this FkBuff_t
 * structure is not initialized as in fkb_preinit(). The recycle_key needs to
 * be appropriately setup. An FkBuff_t structure does not have a recycle_flags
 * and the recycle_context field was re-purposed. Need to undo this and use the
 * recycle context to save the &bpm_g.
 *
 *
 * TX Queue Threhsolds:
 * --------------------
 * TX Queue Thresholds are configured for the slower interfaces like XTM,
 * so that a lot of buffers are not held up in the TX queues of
 * these interfaces.
 *
 * There are two TX Q thresholds per queue of an interface: low and high.
 * Only one of the low or high threshold is used to compare against the
 * current queue depth. If the TX Q depth is lower than the compared
 * threshold, the packet is enqueued, else the packet is dropped.
 *
 * The low or high threshold to be used is decided based on the current
 * level of dynamic buffers available in the system
 * (API gbpm_get_dyn_buf_lvl() ). If the current dynamic buffer
 * level is less than the configured threshold, then the low threshold
 * is used else the high threshold is used.
 *
 *
 * Pre-allocated sk_buff Pool
 * --------------------------
 * BPM also supports a preallocated pool of sk_buffs. BPM managed sk_buffs,
 * avoid the need for a kmem skb_head_cache alloc, and reduced memsets of the
 * struct sk_buff and the skb_shared_info. Unlike skb_header_init(), where a
 * skb_shared_info may be relocated, soon after the tail, given a specified
 * tailroom, in a BPM sk_buff, the tailroom will always be beyond the DMA-able
 * region, on a cacheline aligned boundary. BPM sk_buffs may only be attached to
 * BPM buffers (or buffers that follow the bcm_pkt_lengths.h formats).
 *
 *
 * Note: API prototypes are given in gbpm.h file.
 */
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/module.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/fs.h>
#include <linux/bcm_log_mod.h>
#include <linux/bcm_log.h>
#include <linux/export.h>
#include <board.h>
#include <linux/gbpm.h>
#include <bpmctl_common.h>
#include <bcm_pkt_lengths.h>
#include <bcmPktDma_defines.h>
#include <bpm.h>
#include "bcm_prefetch.h"
#include <linux/kthread.h>
#include <linux/kmemleak.h>
#if defined(CONFIG_BCM_KF_BUZZZ) && defined(CONFIG_BUZZZ_KEVT)
#include <linux/buzzz_kevt.h>
#endif
#include "bpm_common.h"
#include "bpm_inline.h"

struct task_struct *monitor_task = NULL;
wait_queue_head_t monitor_task_wqh;
volatile uint32_t monitor_task_wakeup;
struct timer_list soak_timer;
void bpm_free_spc_frags(struct sk_buff *spc);

/* check if the buffer attached to the SKB is hw allocated buffer */
static inline bool _is_skb_with_hw_buf(void *skbp)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;
#if defined(CC_BPM_HW_POOL_ENABLED)
	return ((skb->recycle_flags & SKB_DATA_HW_RECYCLE_CAPABLE) == SKB_DATA_HW_RECYCLE_CAPABLE);
#else
	/* for now we depend on the recycle_key of the SKB to determine whether
	 * the buffer is hw allocated or not */
	return bcm_compare_recycle_key(skb, g_gbpm_recycle_skb_hw_buf_key);
#endif
}

/* Going through the buffer list and check if they are in the HW pool range.
 * If they are not, move the buffer to another array and adjust the original
 * array and "num" accordingly.
 */
static inline void _adjust_bufarr(uint32_t *org_num, void **buf_p,
		uint32_t *sw_num, void **sw_bufp_arr)
{
	int i, idx_replace = -1, count = *org_num;

	for (i = 0; i < count; i++) {
		if (!_is_buf_hw_recycle_capable((void *)buf_p[i])) {
			sw_bufp_arr[*sw_num] = buf_p[i];
			buf_p[i] = 0;
			(*sw_num)++;
			(*org_num)--;
			if (idx_replace == -1)
				idx_replace = i;
		} else if (idx_replace != -1) {
			buf_p[idx_replace] = buf_p[i];
			buf_p[i] = 0;
			idx_replace++;
		}
	}
}

/* Going through the buffer list and check if they are in the HW pool range.
 * If they are not, move the buffer to the top and sw buffer to the end and
 * adjust the array and "num" accordingly.
 */
static inline void _adjust_bufarr_inplace(uint32_t *org_num, void **buf_p,
		uint32_t *sw_num, void **sw_bufp_arr)
{
	int hw_idx,sw_idx,count = *org_num;
	void *temp;
	/* Here hw_idx starts from index 0 and sw_idx starts from the other end.
	 * Both these idx traverse towards each and when it finds a different type
	 * of buffer it stops and makes a swap. Once these idx crossover loop
	 * terminates and the buffers are segregated hw buffers/sw buffers. At this
	 * point hw_idx is equal to the number of hw buffers and count - hw_idx
	 * gives the number of sw buffers. */
	for(hw_idx=0,sw_idx=(count-1);(hw_idx <= sw_idx);)
	{
		if (_is_buf_hw_recycle_capable((void *)buf_p[hw_idx]))
		{
			(hw_idx < count)?hw_idx++:hw_idx;
		}
		else
		{
			do
			{
				if (!_is_buf_hw_recycle_capable((void *)buf_p[sw_idx]))
					sw_idx--;
				else
				{
					/*swap*/
					temp = buf_p[hw_idx];
					buf_p[hw_idx++] = buf_p[sw_idx];
					buf_p[sw_idx--] = temp;
					break;
				}
			}while(hw_idx <= sw_idx);
		}
	}
	{
		*org_num = hw_idx;
		*sw_num = count - (hw_idx);
		*sw_bufp_arr = &buf_p[(count - *sw_num)];
	}
}

static void _adjust_skblist(struct sk_buff **head, struct sk_buff **tail,
		uint32_t *skbcnt, struct sk_buff **sw_head_p,
		struct sk_buff **sw_tail_p, uint32_t *sw_skb_num,
		uint32_t *sw_skb_hdr_rst_cnt, uint32_t *hw_skb_hdr_rst_cnt)
{
	struct sk_buff *sw_skb_head = NULL, *sw_skb_tail = NULL;
	struct sk_buff *hw_skb_head = NULL, *hw_skb_tail = NULL;
	struct sk_buff *skb_ptr = *head;
	struct sk_buff *next_skb_ptr;
	uint32_t count = *skbcnt;
	int i = 0;
	*skbcnt = 0;

	/* We check the input skblist (skb header list) and try to split
	 * them into skb from HW Pool vs from SW Pool
	 */
	while ((skb_ptr != NULL) && (i < count)) {
		next_skb_ptr = (struct sk_buff *)CLEAR_SKB_IN_BPM_SKBPOOL(skb_ptr->next);
		if (!_is_buf_hw_recycle_capable((void *)skb_ptr)) {
			*sw_skb_hdr_rst_cnt += _bpm_prep_free_skb(skb_ptr);
			/* move the skb to SW skblist */
			if (sw_skb_head == NULL) {
				sw_skb_head = sw_skb_tail = skb_ptr;
			} else {
				sw_skb_tail->next = (struct sk_buff *)MARK_SKB_IN_BPM_SKBPOOL(skb_ptr);
				sw_skb_tail = skb_ptr;
			}
			(*sw_skb_num)++;
		} else {
			/* move the skb to HW skblist */
			*hw_skb_hdr_rst_cnt += _bpm_prep_free_skb(skb_ptr);
			if (hw_skb_head == NULL) {
				hw_skb_head = hw_skb_tail = skb_ptr;
			} else {
				hw_skb_tail->next = (struct sk_buff *)MARK_SKB_IN_BPM_SKBPOOL(skb_ptr);
				hw_skb_tail = skb_ptr;
			}
			(*skbcnt)++;
		}
		skb_ptr = next_skb_ptr;
		i++;
	}

	*head = hw_skb_head;
	*tail = hw_skb_tail;
	*sw_head_p = sw_skb_head;
	*sw_tail_p = sw_skb_tail;

}

static inline void *_bpm_buf_check_and_invalidate(struct sk_buff *skb)
{
	void *buf_p = (void*)BCM_PHEAD_TO_PDATA(skb->head);
	struct skb_shared_info *skb_shinfo = skb_shinfo(skb);
#if !defined(CONFIG_BCM_GLB_COHERENCY)
	uint8_t *dirty_p = (uint8_t*)skb_shinfo->dirty_p;
#endif /* !CONFIG_BCM_GLB_COHERENCY */

	/* Audit a BPM skb attached to a BPM buf layout */
	BPM_DBG_ASSERT(BPM_BUF_TO_PSHINFO(buf_p) == skb_shinfo);

	/* User chose to clear SKB_BPM_PRISTINE, so full reset */
	if (unlikely((skb->recycle_flags & SKB_BPM_PRISTINE) == 0)) {
		skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */
#if !defined(CONFIG_BCM_GLB_COHERENCY)
		cache_invalidate_len(buf_p, BCM_MAX_PKT_LEN);
#endif /* !CONFIG_BCM_GLB_COHERENCY */
	}

#if !defined(CONFIG_BCM_GLB_COHERENCY)
	else if (dirty_p > (uint8_t *)buf_p) {
		int len = (uint8_t *)(dirty_p) - (uint8_t *)buf_p;
		len = len > BCM_MAX_PKT_LEN ? BCM_MAX_PKT_LEN : len;
		cache_invalidate_len(buf_p, len);
	}
#endif /* !CONFIG_BCM_GLB_COHERENCY */

	/* else do nothing */

	skb_shinfo->dirty_p = NULL;
	return buf_p;
}

/*
 *------------------------------------------------------------------------------
 * Function   : bpm_alloc_buf
 * Description: allocates a BPM buffer
 *------------------------------------------------------------------------------
 */
static void *bpm_alloc_buf(void)
{
	void *buf_p = NULL;

#if defined(CC_BPM_HW_POOL_ENABLED)
	buf_p = bpm_hw_alloc_buf();
	if (buf_p == NULL)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		buf_p = bpm_sw_alloc_buf();
#endif
	}
	return buf_p;
}


/*
 * Function   : bpm_free_buf
 * Description: frees a buffer to HW/SW buffer pool
 */
static void bpm_free_buf(void *buf_p)
{
	if (_is_buf_hw_recycle_capable(buf_p))
	{
#if defined(CC_BPM_HW_POOL_ENABLED)
		bpm_hw_free_buf(buf_p);
#else
		bpm_sw_free_hw_buf(BCM_PDATA_TO_PSTART(buf_p));
#endif
	}
	else
		bpm_sw_free_buf(buf_p);
}


/*
 * Function   : bpm_alloc_mult_buf
 * Description: allocates number of buffer from SW/HW buffer pool with
 *              reservation priority
 */
static int bpm_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio)
{
	int ret = BPM_ERROR;
	/*TODO: To support mix of HW/SW buffers */
#if defined(CC_BPM_HW_POOL_ENABLED)
	ret = bpm_hw_alloc_mult_buf(num, buf_p, prio);
	if (ret == BPM_ERROR)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		ret = bpm_sw_alloc_mult_buf(num, buf_p, prio);
#endif
	}
	return ret;
}

/*
 * Function   : bpm_free_mult_buf
 * Description: frees a buffers to HW/SW buffer pool.
 */
static void bpm_free_mult_buf(uint32_t num, void **buf_p)
{
	/* the following mechanism to check and adjust buf_p array is only
	 * used when HW is enabled.
	 */
	void *sw_bufp_arr = NULL;
	uint32_t sw_num = 0;

	_adjust_bufarr_inplace(&num, buf_p, &sw_num, &sw_bufp_arr);
	if (num != 0)
		bpm_hw_free_mult_buf(num, buf_p);

	if (sw_num != 0)
		bpm_sw_free_mult_buf(sw_num, sw_bufp_arr);

}

/*
 * Function   : bpm_total_skb
 * Description: return max number of skbs in both HW/SW pool
 */
static uint32_t bpm_total_skb(void)
{
	uint32_t total_skbs = 0;

	/* Get max SKBs from HW pool */
	total_skbs = bpm_hw_total_skb();
	/* Get max SKBs from SW pool */
	total_skbs += bpm_sw_total_skb();

	return total_skbs;
}

/*
 * Function   : bpm_avail_skb
 * Description: return avail number of skbs in both HW/SW pool
 */
static uint32_t bpm_avail_skb(void)
{
	uint32_t avail_skbs = 0;

	/* Get avail SKBs from HW pool */
	avail_skbs = bpm_hw_avail_skb();
	/* Get avail SKBs from SW pool */
	avail_skbs += bpm_sw_avail_skb();

	return avail_skbs;
}

/*
 * function   : bpm_get_dyn_buf_lvl
 * description: finds the current dynamic buffer level is high or low.
 */
static int bpm_get_dyn_buf_lvl(void)
{
	/* TODO total threshold control? */
	return 1;
}

/*
 * function   : bpm_get_total_bufs
 * description: Return the total number of buffers managed by both HW/SW BPM
 */
static uint32_t bpm_get_total_bufs(void)
{
	uint32_t total_bufs = 0;

	/* Get total bufs from HW pool */
	total_bufs = bpm_hw_get_total_bufs();

	/* Get total bufs from SW pool */
	total_bufs += bpm_sw_get_total_bufs();

	return total_bufs;
}

/*
 * function   : bpm_get_avail_bufs
 * description: Return the current number of free buffers in the BPM pool
 */
static uint32_t bpm_get_avail_bufs(void)
{
	uint32_t avail_bufs = 0;

	/* Get avail bufs from HW pool */
	avail_bufs = bpm_hw_get_avail_bufs();

	/* Get avail bufs from SW pool */
	avail_bufs += bpm_sw_get_avail_bufs();

	return avail_bufs;
}

/*
 * function   : bpm_get_max_dyn_bufs
 * description: Return the current number of free buffers in the BPM pool
 */
static uint32_t bpm_get_max_dyn_bufs(void)
{
	uint32_t max_dyn_bufs = 0;
	/* Get avail bufs from HW pool */
	max_dyn_bufs = bpm_hw_get_max_dyn_bufs();

	/* Get avail bufs from SW pool */
	max_dyn_bufs += bpm_sw_get_max_dyn_bufs();

	return max_dyn_bufs;
}

/*
 * Function   : bpm_attach_skb
 * Description: Attach a BPM allocated sk_buf to a BPM data buffer.
 */
static void bpm_attach_skb(void *skbp, void *buf, uint32_t datalen)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;
	/* skb control buffer cb[] and wl_cb[] are not zeroed */
	_bpm_attach_skb(skbp, buf, datalen, false, SKB_CB_NOOP);
	_update_skb_recycle_flags(skb);
	_update_skb_data_recycle_flags(skb,buf);
}

/*
 * Function   : bpm_attach_skb_hw_buf
 * Description: Attach a BPM allocated sk_buf to a HW allocated data buffer.
 */
static void bpm_attach_skb_hw_buf(void *skbp, void *buf, uint32_t datalen, uint32_t dataoffset, bool good_sharedinfo)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;
	_bpm_attach_skb_hw_buf(skbp, buf, datalen, dataoffset, good_sharedinfo);
	_update_skb_recycle_flags(skb);
	_update_skb_data_recycle_flags(skb,buf);
	/* If HW pool is not supported through BPM, then we need to explicitly
	 * update the recycle_flags with SKB_DATA_HW_RECYCLE_CAPABLE */
#if !defined(CC_BPM_HW_POOL_ENABLED)
	skb->recycle_flags |= SKB_DATA_HW_RECYCLE_CAPABLE;
#endif
	bcm_set_recycle_key(skb, g_gbpm_recycle_skb_hw_buf_key);
#if defined(CC_BPM_SW_POOL_ENABLED)
	if (!_is_buf_hw_recycle_capable(skb))
		bpm_sw_add_skb_hwbuf_attach_cnt(1);
#endif
}

/*
 * Function   : bpm_attach_skb_no_shinfo_reset
 * Description: Attach a BPM allocated sk_buf to a BPM data buffer without
 * memsetting shared info to 0.
 */
static void bpm_attach_skb_no_shinfo_reset(void *skbp, void *buf, uint32_t datalen)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;
	/* skb control buffer cb[] and wl_cb[] are not zeroed */
	_bpm_attach_skb(skbp, buf, datalen, true, SKB_CB_NOOP);
	_update_skb_recycle_flags(skb);
	_update_skb_data_recycle_flags(skb,buf);
}

#if 0
static uint32_t bpm_get_buf_state_of_head(void *skbp)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;
	if (_is_buf_hw_recycle_capable(skb->head))
		bpm_hw_get_buf_state(BCM_PHEAD_TO_PDATA(skb->head));
	else
		bpm_sw_get_buf_state(BCM_PHEAD_TO_PDATA(skb->head));
}
#endif

/*
 * Function   : bpm_alloc_skb
 * Description: Allocate a sk_buff from free HW pool or from SW pool
 */
static void *bpm_alloc_skb(void)
{
	void *skb_p;
#if defined(CC_BPM_HW_POOL_ENABLED)
	skb_p = bpm_hw_alloc_skb();
	if (skb_p == NULL)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		skb_p = bpm_sw_alloc_skb();
#endif
	}

	return skb_p;
}

/*
 * Function   : bpm_alloc_buf_skb_attach
 * Description: allocates a buffer, an SKB from global buffer pool
 *              and attaches the SKB to the buffer and return the SKB
 */
static void *bpm_alloc_buf_skb_attach(uint32_t datalen)
{
	void *skb_p;
#if defined(CC_BPM_HW_POOL_ENABLED)
	skb_p = bpm_hw_alloc_buf_skb_attach(datalen);
	if (skb_p == NULL)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		skb_p = bpm_sw_alloc_buf_skb_attach(datalen);
#endif
	}

	return skb_p;
}

/*
 * Function   : bpm_alloc_mult_buf_skb_attach
 * Description: allocates multiple buffers and sk_buffs from free pool,
 *              attaches buffers to SKBs and return SKB list linked through next
 */
static void *bpm_alloc_mult_buf_skb_attach(uint32_t request_num,
		uint32_t datalen, uint32_t prio)
{
	void *skb_p;
#if defined(CC_BPM_HW_POOL_ENABLED)
	skb_p = bpm_hw_alloc_mult_buf_skb_attach(request_num, datalen, prio);
	if (skb_p == NULL)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		skb_p = bpm_sw_alloc_mult_buf_skb_attach(request_num, datalen, prio);
#endif
	}

	return skb_p;
}

/*
 * Function   : bpm_alloc_mult_skb
 * Description: Allocate mulitple sk_buff from free pool
 */
static void *bpm_alloc_mult_skb(uint32_t request_num)
{
	void *skb_p;
#if defined(CC_BPM_HW_POOL_ENABLED)
	skb_p = bpm_hw_alloc_mult_skb(request_num);
	if (skb_p == NULL)
#endif
	{
#if defined(CC_BPM_SW_POOL_ENABLED)
		skb_p = bpm_sw_alloc_mult_skb(request_num);
#endif
	}

	return skb_p;
}

/*
 * Function   : bpm_free_skb
 * Description: Free a sk_buff into free pool
 */
static void bpm_free_skb(void *skbp)
{
	if (_is_buf_hw_recycle_capable(skbp))
		bpm_hw_free_skb(skbp);
	else
		bpm_sw_free_skb(skbp);
}

/*
 * Function   : bpm_free_skblist
 * Description: Free a list of skb into corresponding HW/SW free pool and
 * buffers
 */
static void bpm_free_skblist(void *head, void *tail, uint32_t skbcnt,
		uint32_t bufcnt, void **bufp_arr)
{
	struct sk_buff *sw_skb_head = NULL, *sw_skb_tail = NULL;
	void *sw_bufp_arr = NULL;
	uint32_t sw_num = 0, sw_data_num = 0;
	uint32_t hw_skb_hdr_rst_cnt = 0,sw_skb_hdr_rst_cnt = 0;
	_adjust_bufarr_inplace(&bufcnt, bufp_arr, &sw_data_num, &sw_bufp_arr);
	_adjust_skblist((struct sk_buff **)&head, (struct sk_buff **)&tail, &skbcnt, 
			(struct sk_buff **)&sw_skb_head, (struct sk_buff **)&sw_skb_tail, &sw_num,
			&sw_skb_hdr_rst_cnt, &hw_skb_hdr_rst_cnt);

	BPM_LOG_INFO("skbcnt:%u bufcnt:%u sw_num:%u sw_data_num:%u",skbcnt,bufcnt,
			sw_num,sw_data_num);
	/* Here both HW/SW SKBs are PRISTINE */
	if (skbcnt != 0)
		bpm_hw_free_mult_skb(head, tail, skbcnt, hw_skb_hdr_rst_cnt);
	if (bufcnt != 0)
		bpm_hw_free_mult_buf(bufcnt, bufp_arr);
	if (sw_num != 0)
		bpm_sw_free_mult_skb(sw_skb_head, sw_skb_tail, sw_num, sw_skb_hdr_rst_cnt);
	if (sw_data_num != 0)
		bpm_sw_free_mult_buf(sw_data_num, sw_bufp_arr);
}

#define BPM_BUF_BULK_FREE_MAX 64
static void bpm_free_mult_skb_and_buf(void *skbp, uint32_t list_len)
{
	struct sk_buff *sw_skb_head, *sw_skb_tail;
	struct sk_buff *hw_skb_head, *hw_skb_tail;
	uint32_t hw_skb_num,hw_buf_num,num;
	uint32_t sw_buf_num, sw_skb_num;
	uint32_t hw_skb_hdr_rst_cnt,sw_skb_hdr_rst_cnt;
	void *bufp_arr[BPM_BUF_BULK_FREE_MAX];
	void *sw_bufp_arr[BPM_BUF_BULK_FREE_MAX];
	struct sk_buff *freelist = (struct sk_buff *)skbp;
	struct sk_buff *skb = NULL;

	if (unlikely((freelist == NULL) || (list_len == 0)))
	{
		BPM_LOG_ERROR("freelist is NULL");
		return;
	}
process_skb_list:
	BPM_LOG_INFO("From %pS list_len:%u\n",
			__builtin_return_address(0),
			list_len);
	num = 0;
	hw_skb_num = hw_buf_num = 0;
	sw_skb_num = sw_buf_num = 0;
	hw_skb_head = hw_skb_tail = NULL;
	sw_skb_head = sw_skb_tail = NULL;
	hw_skb_hdr_rst_cnt = sw_skb_hdr_rst_cnt = 0;
	while (freelist && (num < BPM_BUF_BULK_FREE_MAX))
	{
		skb       = freelist;
		freelist  = freelist->next;
		skb->next = NULL;
		/* Assert if the skb is not a BPM skb */
		BCM_ASSERT((skb->recycle_flags & SKB_RECYCLE));
		/* decouple the buffer from SKB */
		/* It is possible Data buffer could have been recycled/freed already. In 
		 * XRDP platforms we will recycle data buffers seperately to refill
		 * FEED RING */
		if (skb->head != NULL)
		{
			/*
			 * spc frags are in shinfo, so free them before shinfo
			 * pristine check and reset.
			 */
			if (skb->is_spc) {
				bpm_free_spc_frags(skb);
			}

			if (_is_buf_hw_recycle_capable(skb->head))
			{
				bufp_arr[hw_buf_num++] = _bpm_invalidate_dirtyp(skb);
			}
			else
			{
				sw_bufp_arr[sw_buf_num++] = _bpm_invalidate_dirtyp(skb);
			}
		}

		if (_is_buf_hw_recycle_capable(skb))
		{
			/* skb to hwpool */
			hw_skb_hdr_rst_cnt += _bpm_prep_free_skb(skb);
			if (hw_skb_head == NULL)
			{
				hw_skb_head = hw_skb_tail = skb;
			}
			else
			{
				skb->next = (struct sk_buff *)MARK_SKB_IN_BPM_SKBPOOL(hw_skb_head);
				hw_skb_head = skb;
			}
			hw_skb_num++;
		}
		else
		{
			/* skb to hwpool */
			sw_skb_hdr_rst_cnt += _bpm_prep_free_skb(skb);
			if (sw_skb_head == NULL)
			{
				sw_skb_head = sw_skb_tail = skb;
			}
			else
			{
				skb->next = (struct sk_buff *)MARK_SKB_IN_BPM_SKBPOOL(sw_skb_head);
				sw_skb_head = skb;
			}
			sw_skb_num++;
		}
		num++;
	}
	BPM_LOG_INFO("hw_skb_num:%u, hw_buf_num:%u , sw_buf_num:%u, sw_skb_num:%u \n",hw_skb_num,
			hw_buf_num, sw_buf_num, sw_skb_num);
	if (hw_buf_num != 0)
		bpm_hw_free_mult_buf(hw_buf_num, bufp_arr);

	if (hw_skb_num != 0)
		bpm_hw_free_mult_skb(hw_skb_head, hw_skb_tail, hw_skb_num, hw_skb_hdr_rst_cnt);

	if (sw_buf_num != 0)
		bpm_sw_free_mult_buf(sw_buf_num, sw_bufp_arr);

	if (sw_skb_num != 0)
		bpm_sw_free_mult_skb(sw_skb_head, sw_skb_tail, sw_skb_num, sw_skb_hdr_rst_cnt);

	list_len -= num;

	if (freelist != NULL)
		goto process_skb_list;

	if (list_len != 0)
		BPM_LOG_ERROR("Error: Wrong list_len");
}

/*
 * Function   : bpm_invalidate_dirtyp
 * Description: Invalidate dirtyp of a given skb and return
 *		the bufp associated with it
 */
static void *bpm_invalidate_dirtyp(void *p)
{
	return _bpm_invalidate_dirtyp(p);
}

/* Function: bpm_free_buf_from_spc_skb
 * Description: Frees the given buffer associated with the SPC skb
 * skb : Its just for context and we won't update anything here in this SKB
 * bufp: Actual buffer that needs to be freed (if we create an SKB with this
 * bufp, it should be the skb->head ptr)*/
static void bpm_free_buf_from_spc_skb(const void *ptr, void *pHead)
{
	struct sk_buff *skbp = (struct sk_buff *)ptr;
	BCM_ASSERT(skbp->is_spc);
	if (_is_buf_hw_recycle_capable(pHead))
	{
#if defined(CC_BPM_HW_POOL_ENABLED)
		bpm_hw_free_buf(BCM_PHEAD_TO_PDATA(pHead));
#else
		bpm_sw_free_hw_buf(BCM_PHEAD_TO_PSTART(pHead));
#endif
	}
	else
		bpm_sw_free_buf(BCM_PHEAD_TO_PDATA(pHead));
}

/*
 * Function: _bpm_sw_free_spc_frags
 * Description: SPC SKBs are special WLAN SKBs that have N data
 * frags in shared info. These frags need to be freed to the
 * data pool when an SPC SKB is being recycled. This function
 * does that.
 */
void bpm_free_spc_frags(struct sk_buff *spc)
{
#if defined(CONFIG_HAVE_SKBUFF_WL_SPC_V2)
	uint8_t frag;

	for (frag = 0; frag < skb_shinfo(spc)->nr_frags; frag++) {
		uint8_t *d = (uint8_t *) skb_shinfo(spc)->frags[frag].data;
		uint16_t off = skb_frag_off(&skb_shinfo(spc)->frags[frag]);
		bpm_free_buf_from_spc_skb(spc, d - off);
	}

	skb_shinfo(spc)->nr_frags = 0;
	spc->is_spc = false;
	spc->is_spc_candidate = false;
	spc->spc_tot_len = 0;
#endif
}
/*
 * Function: bpm_recycle_skb
 * Description: bcm_recycle_key_t hook registered with a skb allocated from the
 * BPM sk_buff pool. A BPM sk_buff, may ONLY be attached to a BPM data buffer.
 *
 * Recycle a data buf or sk_buff from the BPM preallocated buf or sk_buff pool
 *
 * Kernel may invoke the recycle function with recycle_flags either indicating
 * - that the attached BPM buffer needs to be returned into BPM "buf" pool.
 * - that the sk_buff itself needs to be returned to BPM "sk_buff" pool.
 *
 * An fkb_init() data buffer will be returned via:
 *      fkb_p->recycle_key = bdmf_sysb_recycle
 *
 * An fkb may be nbuf_xlate() to a BPM skb (i.e. bpm_sw_recycle_skb), while
 *    inheriting the original FkBuff_t:recycle_flags.
 *
 * The notion of recycle_context in FkBuff_t and sk_buff is INVALID:
 * - recycle_context is 32bit.
 * - FkBuff_t repurposed (union) dhd_pkttag_info_p. "repurpose = blatant hack"
 *
 */
static void bpm_recycle_skb(void *skbv, unsigned long context,
		uint32_t recycle_action)
{
	struct sk_buff *skb = (struct sk_buff *)skbv;

	/* SKB_DATA_RECYCLE action: recycle bpm buf */
	if (recycle_action & SKB_DATA_RECYCLE) {
		void *buf_p = (void*)BCM_PHEAD_TO_PDATA(skb->head);

		/*
		 * spc frags are in shinfo, so free them before shinfo
		 * pristine check and reset.
		 */
		if (skb->is_spc) {
			bpm_free_spc_frags(skb);
		}

		_bpm_buf_check_and_invalidate(skb);

		bpm_free_buf(buf_p); /* buf_p = skb->head + BCM_PKT_HEADROOM */
		return;
	}

	/* SKB_RECYCLE action: recycle sk_buff to BPM sk_buff pool */
	if (recycle_action & SKB_RECYCLE) {

		bpm_free_skb(skb); /* Now free into BPM skb pool */
		return;
	}
	BPM_DBG_ASSERT(0);
}

/*
 * Function: bpm_recycle_skb_and_recycle_fkb
 * Description: bcm_recycle_key_t hook registered with a skb allocated from the
 * BPM sk_buff pool. The buffer associated with this SKB will be recycled as
 * FKB through FKB recycle_key.
 *
*/
static void bpm_recycle_skb_recycle_fkbdata(void *skbv, unsigned long context,
		uint32_t recycle_action)
{
	struct sk_buff *skb = (struct sk_buff *)skbv;
	FkBuff_t *fkb;

	/* SKB_DATA_RECYCLE action: recycle bpm buf */
	if (recycle_action & SKB_DATA_RECYCLE) {
		fkb = (FkBuff_t *)BCM_PHEAD_TO_PFKBUFF(skb->head);

		bcm_recycle_cache_invalidate_skb(skb, BCM_PHEAD_TO_PSTART(skb->head));

		/* recycle the buffer using fkb recycle_key, also we don't send any
		 * recycle_flag here as it is FKB recycle.
		 * We don't call fkb_free here as fkb->users may not be valid here */
		bcm_packet_recycle(FKBUFF_2_PNBUFF(fkb), fkb->recycle_key, fkb->recycle_context, 0);
		return;
	}

	/* SKB_RECYCLE action: recycle sk_buff to BPM sk_buff pool */
	if (recycle_action & SKB_RECYCLE) {

		bpm_free_skb(skb); /* Now free into BPM skb pool */
		return;
	}
	BPM_DBG_ASSERT(0);
}

static void bpm_recycle_skb_hw_buf(void *skbv, unsigned long context,
		uint32_t recycle_action)
{
	bpm_recycle_skb(skbv, context, recycle_action);
}

static bool bpm_is_skb_with_hw_buf(void *skbp)
{
	return _is_skb_with_hw_buf(skbp);
}

/*
 * Function : Recycle BPM based NBuff type buffer
 */
static void bpm_recycle_pNBuff(void *pNBuff, unsigned long context,
		uint32_t recycle_action)
{
	_bpm_recycle_pNBuff(pNBuff, context, recycle_action);
}

/*
 * function   : bpm_is_buf_hw_recycle_capable
 * description: check if buffer belongs to HW pool
 */
static bool bpm_is_buf_hw_recycle_capable(void *buf_p)
{
	return _is_buf_hw_recycle_capable(buf_p);
}

/*
 * function   : bpm_recycle_hw_buf
 * description: recycle buffer back to HW pool
 */
static void bpm_recycle_hw_buf(void *buf_p, uint32_t recycle_context)
{
#if defined(CC_BPM_HW_POOL_ENABLED)
    void *fkb_p = BCM_PSTART_TO_PFKBUFF(buf_p);
	bpm_hw_free_fkb(fkb_p);
#else
	bpm_sw_free_hw_buf(buf_p);
#endif
}

/*
 * function   : bpm_recycle_hw_skb
 * description: recycle skb back to HW pool
 */
static void bpm_recycle_hw_skb(void *skb_p, uint32_t recycle_context)
{
    BCM_ASSERT(!(((struct sk_buff *)skb_p)->is_spc));
#if defined(CC_BPM_HW_POOL_ENABLED)
	bpm_hw_recycle_skb(skb_p, recycle_context);
#else
	BPM_LOG_ERROR("Shouldn't be here. Potential buffer leak");
#endif
}

static int bpm_register_hw_pool_api(void *ops_p, void *new_def_ring_id)
{
	return bpm_hw_register_hw_pool_api(ops_p, new_def_ring_id);
}

static void bpm_add_skb_hwbuf_attach_cnt(uint32_t num)
{
#if defined(CC_BPM_HW_POOL_ENABLED)
	bpm_hw_add_skb_hwbuf_attach_cnt(num);
#else
	bpm_sw_add_skb_hwbuf_attach_cnt(num);
#endif
}

void bpm_read_status(bpm_status_t *usr_status)
{
	bpm_hw_read_status(usr_status);
	bpm_sw_read_status(usr_status);
}

void bpm_reset_status(void)
{
	bpm_hw_reset_status();
	bpm_sw_reset_status();
}

void bpm_get_stats_cor(bpmctl_cor_t *pcor_stat)
{
	pcor_stat->sw_pool_stat_cor = bpm_sw_get_stats_cor();
	pcor_stat->hw_pool_stat_cor = bpm_hw_get_stats_cor();
}

void bpm_update_stats_cor(bpmctl_cor_t *pcor_stat)
{
	bpm_sw_update_stats_cor((pcor_stat->sw_pool_stat_cor));
	bpm_hw_update_stats_cor((pcor_stat->hw_pool_stat_cor));
}

void bpm_release_expn_pool_buffers(void)
{
	bpm_hw_release_expn_pool_buffers();
	bpm_sw_release_expn_pool_buffers();
}

void bpm_dump_thresh(void)
{
	/*TODO: Deprecated usage, Can be removed */
	bpm_sw_dump_thresh();
}

void bpm_dump_buffers(void)
{
	/*TODO: Need to revisit once we have buffer tracking available */
	bpm_sw_dump_buffers();
}

void bpm_dump_skbuffs(void)
{
	/*TODO: Need to revisit for HW SKBs */
	bpm_sw_dump_skbuffs();
}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static void bpm_soak_timer_handler(unsigned long arg)
#else
static void bpm_soak_timer_handler(struct timer_list *timer)
#endif
{
	monitor_task_wakeup |= BPM_SOAK_TIMER_EXPIRED;
	wake_up_interruptible(&monitor_task_wqh);
}

void wakeup_bpm_monitor_thread(uint32_t event_mask)
{
	monitor_task_wakeup |= event_mask;
	wake_up_interruptible(&monitor_task_wqh);
}

static int bpm_monitor_thread(void *data)
{
	uint32_t wakeup_event;
	uint32_t sw_soak_timer_wakeup_event, hw_soak_timer_wakeup_event;

	while (1) {
		wait_event_interruptible(monitor_task_wqh, monitor_task_wakeup);
		wakeup_event = monitor_task_wakeup;
		if (wakeup_event & BPM_SOAK_TIMER_EXPIRED)
		{
			sw_soak_timer_wakeup_event = BPM_SOAK_TIMER_EXPIRED;
			hw_soak_timer_wakeup_event = BPM_SOAK_TIMER_EXPIRED;
		}
		else
		{
			sw_soak_timer_wakeup_event = 0;
			hw_soak_timer_wakeup_event = 0;
		}
		monitor_task_wakeup = 0;
		BPM_LOG_INFO( "wakeup_event:%08x", wakeup_event);
		do {
			if (wakeup_event & (BPM_BUF_EXPAND_EVENT)) {
				BPM_LOG_INFO("BUF Expand Event");
				check_and_expand_sw_buf_pool(&wakeup_event);
			}

			if (wakeup_event & (BPM_SKB_EXPAND_EVENT)) {
				BPM_LOG_INFO("SKB Expand Event");
				/* Here BPM SKB pool is expanded in bpm_monitor_thread context
				 * hence GFP_KERNEL */
				check_and_expand_sw_skb_pool(&wakeup_event);
			}

			if (wakeup_event & (BPM_HWBUF_EXPAND_EVENT)) {
				BPM_LOG_INFO("HW BUF Expand Event");
				check_and_expand_hw_buf_pool(&wakeup_event);
			}

			if (wakeup_event & (BPM_HWSKB_EXPAND_EVENT)) {
				BPM_LOG_INFO("HW SKB Expand Event");
				check_and_expand_hw_skb_pool(&wakeup_event);
			}

			if (wakeup_event & (BPM_SOAK_TIMER_EXPIRED)) {
				BPM_LOG_INFO("Soak Timer Expired");
				/* Shrink SW pool(buffer and SKB) */
				if (sw_soak_timer_wakeup_event)
					check_and_shrink_sw_pool(&sw_soak_timer_wakeup_event);
				/* Shrink HW pool(buffer and SKB) */
				if (hw_soak_timer_wakeup_event)
					check_and_shrink_hw_pool(&hw_soak_timer_wakeup_event);
				if (!(sw_soak_timer_wakeup_event | hw_soak_timer_wakeup_event))
					wakeup_event &= ~(BPM_SOAK_TIMER_EXPIRED);
			}
			if (wakeup_event)
				yield();
			BPM_LOG_DEBUG( "wakeup_event:%08x",wakeup_event);
		} while(wakeup_event);

		if (bpm_sw_check_if_soak_timer_required() ||
				bpm_hw_check_if_soak_timer_required())
			BPM_LOG_INFO("Soak Timer scheduled");
	}
	return 0;
}

int check_bpm_configs(void *ptr)
{
    bpm_pool_cfg_t *dyn_cfg = (bpm_pool_cfg_t *)ptr;
    int ret = BPM_SUCCESS;

    if (!(dyn_cfg->bpm_max_buf_count != dyn_cfg->bpm_initial_buf_count))
    {
        dyn_cfg->mode = MODE_STATIC;
        return BPM_SUCCESS;
    }
    else
        dyn_cfg->mode = MODE_DYNAMIC;

   if ((dyn_cfg->bpm_max_buf_count == 0) ||
       (dyn_cfg->bpm_max_buf_count < dyn_cfg->bpm_initial_buf_count)) {
        BPM_LOG_ERROR( "Incorrect bpm_max_buf_count:%u",
                      dyn_cfg->bpm_max_buf_count);
        ret = BPM_ERROR;
        goto config_check_exit;
   }

   if (dyn_cfg->bpm_initial_buf_count == 0) {
        BPM_LOG_ERROR( "Incorrect bpm_initial_buf_count:%u",
                      dyn_cfg->bpm_initial_buf_count);
        ret = BPM_ERROR;
        goto config_check_exit;
    }

    if ((dyn_cfg->bpm_buf_avail_lower_th == 0)) {
        BPM_LOG_ERROR( "Incorrect bpm_buf_avail_lower_th:%u",
                      dyn_cfg->bpm_buf_avail_lower_th);
        ret = BPM_ERROR;
        goto config_check_exit;
    }

    if ((dyn_cfg->bpm_buf_expand_step_size == 0) ||
        (dyn_cfg->bpm_buf_expand_step_size < dyn_cfg->bpm_buf_shrink_step_size)) {
        BPM_LOG_ERROR( "Incorrect bpm_buf_expand_step_size:%u",
                      dyn_cfg->bpm_buf_expand_step_size);
        ret = BPM_ERROR;
        goto config_check_exit;
    }

   if (dyn_cfg->bpm_buf_shrink_step_size == 0) {
        BPM_LOG_ERROR( "Incorrect bpm_buf_shrink_step_size:%u",
                      dyn_cfg->bpm_buf_shrink_step_size);
        ret = BPM_ERROR;
        goto config_check_exit;
    }

   if (dyn_cfg->bpm_buf_expn_pool_fast_shrink_th == 0) {
        BPM_LOG_ERROR( "Incorrect bpm_buf_expn_pool_fast_shrink_th:%u",
                      dyn_cfg->bpm_buf_expn_pool_fast_shrink_th);
        ret = BPM_ERROR;
        goto config_check_exit;
    }

   if (dyn_cfg->bpm_skb_pool_enable)
   {
       if ((dyn_cfg->bpm_max_skb_count == 0) ||
               (dyn_cfg->bpm_max_skb_count < dyn_cfg->bpm_initial_skb_count)) {
           BPM_LOG_ERROR( "Incorrect bpm_max_skb_count:%u",
                   dyn_cfg->bpm_max_skb_count);
           ret = BPM_ERROR;
           goto config_check_exit;
       }

       if (dyn_cfg->bpm_initial_skb_count == 0) {
           BPM_LOG_ERROR( "Incorrect bpm_initial_skb_count:%u",
                   dyn_cfg->bpm_initial_skb_count);
           ret = BPM_ERROR;
           goto config_check_exit;
       }

       if ((dyn_cfg->bpm_skb_avail_lower_th == 0)) {
           BPM_LOG_ERROR( "Incorrect bpm_skb_avail_lower_th:%u",
                   dyn_cfg->bpm_skb_avail_lower_th);
           ret = BPM_ERROR;
           goto config_check_exit;
       }

       if ((dyn_cfg->bpm_skb_expand_step_size == 0) ||
               (dyn_cfg->bpm_skb_expand_step_size < dyn_cfg->bpm_skb_shrink_step_size)) {
           BPM_LOG_ERROR( "Incorrect bpm_skb_expand_step_size:%u",
                   dyn_cfg->bpm_skb_expand_step_size);
           ret = BPM_ERROR;
           goto config_check_exit;
       }

       if (dyn_cfg->bpm_skb_shrink_step_size == 0) {
           BPM_LOG_ERROR( "Incorrect bpm_skb_shrink_step_size:%u",
                   dyn_cfg->bpm_skb_shrink_step_size);
           ret = BPM_ERROR;
           goto config_check_exit;
       }
   }

    if (dyn_cfg->bpm_soak_timer_duration == 0) {
        BPM_LOG_ERROR( "Incorrect bpm_soak_timer_duration:%u",
                      dyn_cfg->bpm_soak_timer_duration);
        ret = BPM_ERROR;
    }

config_check_exit:
    return ret;
}

#if defined(CONFIG_BCM_BPM_DYNAMIC)
/* NOTE: Below function must not change value_p NVRAM content is not present
 * or invalid */
int bpm_get_nvram_value(char *key_name, unsigned int *value_p)
{
    char key_value[PSP_BUFLEN_16] = {};
    unsigned int value;

    if (kerSysScratchPadGet(key_name, (char*)key_value,
                            (int)sizeof(key_value)) > 0) {
        if (kstrtouint(key_value, 10, &value) == 0)
            *value_p = value;
        else {
            BPM_LOG_ERROR("Error converting the stored string for %s to uint\n",
                          key_name);
            return BPM_ERROR;
        }
    }

    return BPM_SUCCESS;
}
#endif

int __init bpm_pool_manager_init(void)
{
	uint32_t gbpm_debug = 1;

	bcmLog_setLogLevel(BCM_LOG_ID_BPM, BCM_LOG_LEVEL_NOTICE);
	/* Initialize Soak Timer */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
	init_timer(&soak_timer);
	soak_timer.function = bpm_soak_timer_handler;
	soak_timer.data = NULL;
#else
	timer_setup(&soak_timer, bpm_soak_timer_handler, 0);
#endif

	if (bpm_sw_pool_init(&soak_timer))
	{
		BPM_LOG_ERROR("Failed to initialize SW pool");
		return BPM_ERROR;
	}

	/* Initialize the BPM monitor thread */
	init_waitqueue_head(&monitor_task_wqh);
	monitor_task = kthread_create(bpm_monitor_thread, NULL, "bpm_monitor");
	wake_up_process(monitor_task);

#undef GBPM_DECL
#define GBPM_DECL(HOOKNAME)   bpm_ ## HOOKNAME,
	gbpm_bind(GBPM_BIND() gbpm_debug);

	/* hw pool init should be done only after gbpm_bind to fecilitate hw buffer
	 * manager API registration */
	if (bpm_hw_pool_init(&soak_timer))
	{
		BPM_LOG_ERROR("Failed to initialize HW pool");
		return BPM_ERROR;
	}

	return 0;
}

