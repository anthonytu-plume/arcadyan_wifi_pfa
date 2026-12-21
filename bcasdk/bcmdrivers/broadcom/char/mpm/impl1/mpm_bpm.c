/*
  <:copyright-BRCM:2021:proprietary:standard

  Copyright (c) 2021 Broadcom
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
*
* File Name  : mpm_bpm.c
*
* Description: MPM based Buffer Pool Manager
*
*******************************************************************************
*/

#include <linux/nbuff.h>
#include <linux/gbpm.h>
#include "mpm.h"
#include "mpm_local.h"
#include "bpm.h"

#define CC_BPM_MPM_ERROR_CHECK

// FIXME
#define BPM_MPM_TOTAL_SKB_FAKE		(1 << 14)
#define BPM_MPM_AVAIL_SKB_FAKE		(BPM_MPM_TOTAL_SKB_FAKE - 512)

#define BPM_MPM_ALLOC_RING_SIZE_LOG2	7 // 128
#define BPM_MPM_ALLOC_RING_SIZE		(1 << BPM_MPM_ALLOC_RING_SIZE_LOG2)
#define BPM_MPM_FREE_RING_SIZE_LOG2	8 // 256
#define BPM_MPM_FREE_RING_SIZE		(1 << BPM_MPM_FREE_RING_SIZE_LOG2)

/* the following 2 sizes of ring could be different for different platforms */
#define MPM_BPM_RING_TOTAL     (MPM_ALLOC_RING_MAX + MPM_FREE_RING_MAX)
#define MPM2BPM_ALLOC_RING_IDX(_ring_idx) (_ring_idx)
#define MPM2BPM_FREE_RING_IDX(_ring_idx)  (_ring_idx + MPM_ALLOC_RING_MAX)
#define BPM2MPM_ALLOC_RING_IDX(_ring_idx) (_ring_idx)
#define BPM2MPM_FREE_RING_IDX(_ring_idx)  (_ring_idx - MPM_ALLOC_RING_MAX)


struct mpm_bpm_ring_info {
	int is_def_ring;
	spinlock_t lock;
	int cnt;
};

struct mpm_bpm_info {
	struct mpm_bpm_ring_info ring_info[MPM_BPM_RING_TOTAL];
	int skb_hdr_ebuf_nbr;
	int data_ebuf_nbr;
};

static struct mpm_bpm_info mpm_bpm_info_g;

#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
#define BPM_MPM_LOCK(_ring_id)	(&mpm_bpm_info_g.ring_info[_ring_id].lock)
#define BPM_MPM_FLAGS_DEF()		unsigned long _flags
#define BPM_MPM_LOCK_IRQ(_ring_id) \
	if (mpm_bpm_info_g.ring_info[_ring_id].is_def_ring) \
		spin_lock_irqsave(BPM_MPM_LOCK(_ring_id), _flags)
#define BPM_MPM_UNLOCK_IRQ(_ring_id) \
	if (mpm_bpm_info_g.ring_info[_ring_id].is_def_ring) \
		spin_unlock_irqrestore(BPM_MPM_LOCK(_ring_id), _flags)
#else
#define BPM_MPM_FLAGS_DEF()		/* */
#define BPM_MPM_LOCK_IRQ(_ring_id) \
	if (mpm_bpm_info_g.ring_info[_ring_id].is_def_ring) \
		local_irq_disable()
#define BPM_MPM_UNLOCK_IRQ(_ring_id) \
	if (mpm_bpm_info_g.ring_info[_ring_id].is_def_ring) \
		local_irq_enable()
#endif

#if 0
static bool _mpm_bpm_threshold_inc_and_check(uint32_t inc_cnt)
{
	/* TODO implement me */
	return true;
}
#endif

static bool mpm_bpm_is_hw_buffer(void *buf_p)
{
	uint32_t mpm_idx = mpm_virt_to_idx(buf_p);

	if (mpm_idx == MPM_BUFFER_IDX_INVALID)
		return false;
	else
		return true;
}

static void mpm_bpm_get_ebuf_info(int *token_size, int *total_token)
{
	int pool_size[4];
	mpm_ebuf_info_get(token_size, total_token, pool_size);

	/* Report the size programmed in HW, same basis as mpm_get_free_ebuf_cnt() */
	if (total_token != NULL)
		*total_token = mpm_get_total_ebuf_cnt();
}

static uint32_t mpm_bpm_get_ebufs_per_buf(void)
{
	int pool_size[4];
	uint32_t pool_id = mpm_get_bcm_pkt_size_buf_pool_id();

	mpm_ebuf_info_get(NULL, NULL, pool_size);

	if (pool_id >= ARRAY_SIZE(pool_size) || pool_size[pool_id] <= 0)
		return 0;

	return pool_size[pool_id];
}

static uint32_t mpm_bpm_get_avail_cnt(void)
{
	uint32_t total_avail;
	total_avail = mpm_get_free_ebuf_cnt();
	return total_avail;
}

static uint32_t mpm_bpm_get_buf_idx(void *buf_p)
{
	return mpm_virt_to_idx(buf_p);
}

static void *mpm_bpm_alloc_fkb(unsigned long ring_index)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	void *pFkb;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	pFkb = mpm_alloc_fkb(mpm_ring_idx);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(pFkb != NULL))
		mpm_bpm_info_g.ring_info[ring_index].cnt++;
#if defined(CC_BPM_MPM_ERROR_CHECK)
	else /* if (unlikely(pData == NULL)) */
		__logError("Could not mpm_alloc_fkb");
#endif

	return pFkb;
}

static int mpm_bpm_alloc_mult_fkb(unsigned long ring_index, uint32_t num, void **fkb_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(num > BPM_MPM_ALLOC_RING_SIZE)) {
		__logError("Too many buffers: %u, max %u", num, BPM_MPM_ALLOC_RING_SIZE);

		return -ENOMEM;
	}
#endif

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_alloc_fkb_array(mpm_ring_idx, num, (FkBuff_t **)fkb_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(ret == 0))
		mpm_bpm_info_g.ring_info[ring_index].cnt += num;
#if defined(CC_BPM_MPM_ERROR_CHECK)
	else /* if (unlikely(ret)) */
		__logError("Could not mpm_alloc_pdata_array");
#endif

	return ret;
}

static void mpm_bpm_free_mult_fkb(unsigned long ring_index, uint32_t num, void **fkb_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	BCM_ASSERT(num <= BPM_MPM_FREE_RING_SIZE);
#endif

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_fkb_array(mpm_ring_idx, num, (FkBuff_t **)fkb_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_pdata_array (Buffer leak)");
#endif
}

static void mpm_bpm_free_fkb(unsigned long ring_index, void *fkb_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_fkb(mpm_ring_idx, fkb_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_pData");
#endif
}

static void *mpm_bpm_alloc_buf(unsigned long ring_index)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	void *pData;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	pData = mpm_alloc_pdata(mpm_ring_idx);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(pData != NULL))
		mpm_bpm_info_g.ring_info[ring_index].cnt++;
#if defined(CC_BPM_MPM_ERROR_CHECK)
	else /* if (unlikely(pData == NULL)) */
		__logError("Could not mpm_alloc_pData");
#endif

	return pData;
}

static int mpm_bpm_alloc_mult_buf(unsigned long ring_index, uint32_t num, void **buf_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(num > BPM_MPM_ALLOC_RING_SIZE)) {
		__logError("Too many buffers: %u, max %u", num, BPM_MPM_ALLOC_RING_SIZE);

		return -ENOMEM;
	}
#endif

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_alloc_pdata_array(mpm_ring_idx, num, (uint8_t **)buf_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(ret == 0))
		mpm_bpm_info_g.ring_info[ring_index].cnt += num;
#if defined(CC_BPM_MPM_ERROR_CHECK)
	else /* if (unlikely(ret)) */
		__logError("Could not mpm_alloc_pdata_array");
#endif

	return ret;
}

static void mpm_bpm_free_mult_buf(unsigned long ring_index, uint32_t num, void **buf_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	BCM_ASSERT(num <= BPM_MPM_FREE_RING_SIZE);
#endif

	BPM_MPM_LOCK_IRQ(ring_index);
	
	ret = mpm_free_pdata_array(mpm_ring_idx, num, (uint8_t **)buf_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_pdata_array (Buffer leak)");
#endif
}

static void mpm_bpm_free_buf(unsigned long ring_index, void *buf_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_pdata(mpm_ring_idx, buf_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_pData");
#endif
}

static inline void mpm_bpm_free_skb_hdr(unsigned long ring_index, void *skbp)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_skb_header(mpm_ring_idx, skbp);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_skb_header");
#endif
}

static void mpm_bpm_free_mult_skb(unsigned long ring_index, uint32_t num, void **skb_p)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	BCM_ASSERT(num <= BPM_MPM_FREE_RING_SIZE);
#endif

	BPM_MPM_LOCK_IRQ(ring_index);
	
	ret = mpm_free_skb_header_array(mpm_ring_idx, num, (struct sk_buff **)skb_p);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_pdata_array (Buffer leak)");
#endif
}


static inline void mpm_bpm_free_skb_hdr_list(unsigned long ring_index, void *skbp)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_skb_header_list(mpm_ring_idx, skbp);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_skb_header");
#endif
}

#if 0
// FIXME!! check on this!!
void mpm_bpm_attach_skb(void *skbp, void *buf, uint32_t datalen)
{
	struct sk_buff *skb = (struct sk_buff *)skbp;

	// FIXME: Change to mpm_skb_header_init() when MPM_BUF_MODE_PDATA_SHINFO is supported
	mpm_skb_header_and_shinfo_init(skb, buf, datalen, mpm_bpm_recycle_skb, 0, NULL);

	// SKB may come from a linked-list
	skb->next = NULL;
	skb->prev = NULL;
}
#endif

static void *mpm_bpm_alloc_skb_hdr(unsigned long ring_index)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	struct sk_buff *skb;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	skb = mpm_alloc_skb_header(mpm_ring_idx);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(!skb))
		__logError("Could not mpm_alloc_skb_header");
#endif

	return skb;
}

static void *mpm_bpm_alloc_skb_data(unsigned long ring_index, uint32_t datalen)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	struct sk_buff *skb;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	skb = mpm_alloc_skb_and_data(mpm_ring_idx);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(skb))
		mpm_skb_and_data_init(skb, datalen, g_gbpm_recycle_skb_key, 0, NULL);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	else
		__logError("Could not mpm_alloc_skb_and_data");
#endif

	return (void *)skb;
}

static void *mpm_bpm_alloc_skb_hdr_list(unsigned long ring_index, uint32_t request_num)
{
	unsigned long mpm_ring_idx = BPM2MPM_ALLOC_RING_IDX(ring_index);
	struct sk_buff *head_skb;
	struct sk_buff *tail_skb;
	BPM_MPM_FLAGS_DEF();

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(request_num > BPM_MPM_ALLOC_RING_SIZE))
	{
		__logError("Too many buffers: %u, max %u", request_num,
			   BPM_MPM_ALLOC_RING_SIZE);

		return NULL;
	}
#endif

	BPM_MPM_LOCK_IRQ(ring_index);

	head_skb = mpm_alloc_skb_header_list(mpm_ring_idx, request_num, &tail_skb);

	BPM_MPM_UNLOCK_IRQ(ring_index);

	if (likely(head_skb)) {
		head_skb->prev = NULL;
		tail_skb->next = NULL;
	}
#if defined(CC_BPM_MPM_ERROR_CHECK)
	else
		__logError("Could not mpm_alloc_skb_header_list");
#endif

	return (void *)head_skb;
}

static void mpm_bpm_free_skb_data_list(unsigned long ring_index, void *head,
				void *tail, uint32_t num)
{
	unsigned long mpm_ring_idx = BPM2MPM_FREE_RING_IDX(ring_index);
	int ret;
	BPM_MPM_FLAGS_DEF();

	BPM_MPM_LOCK_IRQ(ring_index);

	ret = mpm_free_skb_header_list(mpm_ring_idx, head);

	BPM_MPM_UNLOCK_IRQ(ring_index);

#if defined(CC_BPM_MPM_ERROR_CHECK)
	if (unlikely(ret))
		__logError("Could not mpm_free_skb_header_list");
#endif
}

static struct bpm_hw_pool_ops mpm_bpm_ops = {
	.is_hw_buffer       = mpm_bpm_is_hw_buffer,
	.get_avail_cnt      = mpm_bpm_get_avail_cnt,
	.get_ebuf_info      = mpm_bpm_get_ebuf_info,
	.get_ebufs_per_buf  = mpm_bpm_get_ebufs_per_buf,
	.get_buf_idx        = mpm_bpm_get_buf_idx,
	.alloc_fkb          = mpm_bpm_alloc_fkb,
	.alloc_mult_fkb     = mpm_bpm_alloc_mult_fkb,
	.free_fkb           = mpm_bpm_free_fkb,
	.free_mult_fkb      = mpm_bpm_free_mult_fkb,
	.alloc_buf          = mpm_bpm_alloc_buf,
	.alloc_mult_buf     = mpm_bpm_alloc_mult_buf,
	.free_buf           = mpm_bpm_free_buf,
	.free_mult_buf      = mpm_bpm_free_mult_buf,
	.alloc_skb_hdr      = mpm_bpm_alloc_skb_hdr,
	.alloc_skb_hdr_list = mpm_bpm_alloc_skb_hdr_list,
	.alloc_skb_data     = mpm_bpm_alloc_skb_data,
	.free_skb_hdr       = mpm_bpm_free_skb_hdr,
	.free_mult_skb_hdr  = mpm_bpm_free_mult_skb,
	.free_skb_hdr_list  = mpm_bpm_free_skb_hdr_list,
	.free_skb_data_list = mpm_bpm_free_skb_data_list,
};

/* setting def_ring and initializing lock */
static void mpm_bpm_set_ring_default(mpm_ring_index_t ring_index)
{
	mpm_bpm_info_g.ring_info[ring_index].is_def_ring = 1;
	spin_lock_init(&mpm_bpm_info_g.ring_info[ring_index].lock);
}

int mpm_bpm_hw_pool_init(void)
{
	mpm_ring_index_t ring_index;
	unsigned long bpm_ring_idx;
	struct bpm_hw_pool_def_ring_id def_ring_id;
	int ret = 0;

	memset(&mpm_bpm_info_g, 0, sizeof(struct mpm_bpm_info));
	memset(&def_ring_id, 0xff, sizeof(struct bpm_hw_pool_def_ring_id));

	/* alloc_buf, alloc_mult_buf, and alloc_mult_buf_hiprio */
	ret = mpm_alloc_ring_alloc(MPM_BUF_MODE_PDATA_SHINFO,
				   BPM_MPM_ALLOC_RING_SIZE_LOG2, &ring_index);
	if (ret)
		goto pool_init_fail;

	bpm_ring_idx = MPM2BPM_ALLOC_RING_IDX(ring_index);
	mpm_bpm_set_ring_default(bpm_ring_idx);
	def_ring_id.alloc = def_ring_id.alloc_mult = bpm_ring_idx;

	/* TODO! see if there is a need to allocate a hiprio specific ring */
	def_ring_id.alloc_mult_hiprio = bpm_ring_idx;

	/* free, free_mult, skb_hdr_free, skb_hdr_free_list, and skb_data_list_free
	 * share the same free_ring
	 */
	ret = mpm_free_ring_alloc(BPM_MPM_FREE_RING_SIZE_LOG2, &ring_index);
	if (ret)
		goto pool_init_fail;

	bpm_ring_idx = MPM2BPM_FREE_RING_IDX(ring_index);
	mpm_bpm_set_ring_default(bpm_ring_idx);
	def_ring_id.free = def_ring_id.free_mult = bpm_ring_idx;
	def_ring_id.skb_hdr_free = def_ring_id.skb_hdr_list_free = bpm_ring_idx;
	def_ring_id.skb_data_list_free = bpm_ring_idx;

	/* register function and indices */
	ret = gbpm_register_hw_pool_api((void *)&mpm_bpm_ops,
					(void *)&def_ring_id);
	if (ret) {
		pr_err("BPM MPM HW Pool failed to register, ret = %d\n", ret);
		goto pool_init_fail;
	}

	bcm_print("MPM over BPM Initialized\n");

	return 0;

pool_init_fail:

	/* TODO, supposedly, it is better to exit by freeing the resource back
	 * to MPM, but MPM currently does not provide API to free/release
	 * alloc_ring/free_ring
	 */

	return ret;
}

void mpm_bpm_hw_pool_exit(void)
{
	/* TODO free the resource */
}
