#ifndef __BPM_INLINE_H_INCLUDED__
#define __BPM_INLINE_H_INCLUDED__

#include <linux/gbpm.h>

/*
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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
 * File Name  : bpm_inline.h
 * Description: This header provides implementation for some APIs that should be
 *		common and standard for different BPM implementation.
 *******************************************************************************
 */

static void *_bpm_invalidate_dirtyp(void *p) __attribute__((unused));
static void _bpm_recycle_pNBuff(void *pNBuff, unsigned long context,
			       uint32_t recycle_action) __attribute__((unused));
static inline void _update_skb_recycle_flags(struct sk_buff *skb) __attribute__((unused));
static inline void _update_skb_data_recycle_flags(struct sk_buff *skb, void *buf) __attribute__((unused));
static inline bool _is_buf_hw_recycle_capable(void *bufp) __attribute__((unused));
static inline bool _bpm_prep_free_skb(struct sk_buff *skb) __attribute__((unused));


#define IS_BPM_SKB_PRISTINE(skb)  (skb->recycle_flags & SKB_BPM_PRISTINE)
/*
 * An skb's scratchpad, namely control buffer and wlan control buffer may
 * be optionally cleared (by default or explicitly within a bypass datapath).
 */
#define SKB_CB_NOOP	(0)
#define SKB_CB_ZERO	(~SKB_CB_NOOP)

static inline void _skb_zero(struct sk_buff *skb, const uint32_t cb_op)
{
	skb->prev = NULL;
	skb->next = NULL;
	skb->priority = 0;
	skb->mark = 0;
	skb->bcmmark = 0;

	/* optionally, zero out skb::cb[] and skb:wl_cb[] */
	if (cb_op != SKB_CB_NOOP)
		skb_cb_zero(skb);
}

extern void skb_headerreset(struct sk_buff *skb);

static inline bool _is_buf_hw_recycle_capable(void *bufp)
{
#if defined(CC_BPM_HW_POOL_ENABLED)
	return is_hw_buffer(bufp);
#else
	return bpm_sw_is_buf_hw_recycle_capable(bufp);
#endif
}

static inline void _update_skb_recycle_flags(struct sk_buff *skb)
{
#if defined(CC_BPM_HW_POOL_ENABLED)
	if (_is_buf_hw_recycle_capable(skb))
		skb->recycle_flags |= (SKB_BPM_PRISTINE | SKB_RECYCLE | SKB_HW_RECYCLE_CAPABLE);
	else
#endif
	{
		skb->recycle_flags |= (SKB_BPM_PRISTINE | SKB_RECYCLE);
	}
}

static inline void _update_skb_data_recycle_flags(struct sk_buff *skb, void *buf)
{
#if defined(CC_BPM_HW_POOL_ENABLED)
	if (_is_buf_hw_recycle_capable(buf))
		skb->recycle_flags |= (SKB_DATA_RECYCLE | SKB_DATA_HW_RECYCLE_CAPABLE);
	else
#endif
	{
		skb->recycle_flags |= (SKB_DATA_RECYCLE);
	}
}

/* All sk_buff(s) maintained in BPM are in a pristined state */
static inline uint32_t _bpm_pristine_skb(struct sk_buff *skb, uint32_t need_reset)
{
	if (unlikely(need_reset)) {
		skb_headerreset(skb); /* memset 0 and atomic set users = 1 */
	}

	/* clear unconditionally regardless of is_spc */
	skb->spc_tlm_u32 = 0;
	bcm_set_recycle_key(skb, g_gbpm_recycle_skb_key);
	/* BPM SKB must only be attached to a BPM BUF or a BUF that obeys the
	 * bcm_pkt_lengths.h layout (e.g. feed ring buffer in xrdp).
	 */
	skb->recycle_flags = (SKB_RECYCLE | SKB_BPM_PRISTINE |
			      SKB_DATA_RECYCLE);
	return need_reset;
}

static inline bool _bpm_prep_free_skb(struct sk_buff *skb)
{
    struct sk_buff *next;
    bool hdr_rst;
    BCM_ASSERT(!IS_SKB_IN_BPM_SKBPOOL(skb->next));
    next = skb->next;
    /* if skb is not pristine so do a header reset or else just update the
     * recycle flags and hook */
    hdr_rst  = _bpm_pristine_skb(skb, !IS_BPM_SKB_PRISTINE(skb));
    skb->next = (struct sk_buff *)MARK_SKB_IN_BPM_SKBPOOL(next);
    return hdr_rst;
}

#define BPM_ALLOC_MULTI_SKB_LIMIT       128

/*
 * Function   : _bpm_attach_skb
 * Description: Attach a BPM allocated sk_buf to a BPM data buffer.
 *
 * CAUTION: The pointer buf is what was allocated using bpm_alloc_buf().
 * This is the starting address where a DMA engine will transfer data, and
 * will serve as the "skb->data".
 *
 * Reference skb_headerinit() in skbuff.c ...
 */
static inline void _bpm_attach_skb(void *skbp, void *buf, uint32_t datalen,
    bool good_shared_info, const uint32_t cb_op)
{
	/* lock free helper routine */
	struct sk_buff *skb = (struct sk_buff *)skbp;
	struct skb_shared_info *skb_shinfo;

	/* skb_shared_info is ALWAYS aligned to end of the BPM buffer */
	skb_shinfo = BPM_BUF_TO_PSHINFO(buf);

	bcm_prefetch(skb_shinfo);

	/* Ensure skb is not already contaminated from alloc to attach */
	BPM_DBG_ASSERT((skb->recycle_flags & SKB_BPM_PRISTINE) == SKB_BPM_PRISTINE);

	/* All BPM allocated sk_buffs were in pristine state.  */

	skb->truesize = datalen + sizeof(struct sk_buff);

	skb->head = BCM_PDATA_TO_PHEAD(buf);
	skb->data = buf;

	_skb_zero(skb, cb_op); /* prev, next, priority, mark, bcmmark zeroed */

	/* NET_SKBUFF_DATA_USES_OFFSET see skb_set_tail_pointer(skb, datalen) */
	skb->tail = BPM_BUF_TO_TAIL(buf, datalen);
	skb->end = BPM_BUF_TO_END(buf); /* do not relocate skb_shared_info */
	skb->len = datalen;

	if (!good_shared_info) {
		/* We don't know the buffer given here is pristine or not and so
		 * clearing the shared info region */
		skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */
	} else {
		atomic_set(&(skb_shinfo->dataref), 1);
	}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
	refcount_set(&skb->users, 1);
#else
	atomic_set(&skb->users, 1);
#endif

} /* bpm_attach_skb() */

/*
 * Function   : _bpm_attach_skb_hw_buf
 * Description: Attach a BPM allocated sk_buf to a HW data buffer.
 *
 * CAUTION: The pointer raw_buf is buffer allocated from HW accelerator (pStart).
 * This is the starting address of the raw data buffer.
 *
 * Reference skb_headerinit() in skbuff.c ...
 */
static inline void _bpm_attach_skb_hw_buf(void *skbp, void *raw_buf, uint32_t datalen,
        uint32_t data_offset, bool good_shared_info)
{
   /* lock free helper routine */
   struct sk_buff *skb = (struct sk_buff *)skbp;
   struct skb_shared_info *skb_shinfo;
   uint32_t endoffset;
   uint32_t headroom;

   /* Ensure skb is not already contaminated from alloc to attach */
   BPM_DBG_ASSERT((skb->recycle_flags & SKB_BPM_PRISTINE) == SKB_BPM_PRISTINE);

   /* All BPM allocated sk_buffs were in pristine state.  */

   skb->truesize = datalen + sizeof(struct sk_buff);

   skb->head = BCM_PSTART_TO_PHEAD(raw_buf);
   skb->data = raw_buf + data_offset;

   headroom = (skb->data - skb->head);
   /* skb control buffer cb[] and wl_cb[] are not zeroed */
   _skb_zero(skb, SKB_CB_NOOP); /* prev, next, priority, mark, bcmmark zeroed */

#if defined(CC_VARIABLE_LENGTH_PKTBUF)
   endoffset = SKB_DATA_ALIGN(headroom + datalen + BCM_SKB_TAILROOM);
#else
   endoffset = (BCM_PKT_HEADROOM + BCM_PDATA_TO_PEND_OFFSET);
#endif

   /* NET_SKBUFF_DATA_USES_OFFSET see skb_set_tail_pointer(skb, datalen) */
   skb_set_tail_pointer(skb, datalen);
   skb->len = datalen;
#ifdef NET_SKBUFF_DATA_USES_OFFSET
   skb->end = endoffset;
#else
   skb->end = skb->head + endoffset;
#endif
   skb_shinfo = skb_shinfo(skb);

   if (!good_shared_info)
   {
      /*We don't know the buffer given here is pristine or not and so 
       * clearing the shared info region*/
      skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */
   }
   else
   {
#if !IS_ENABLED(CONFIG_BCM_CROSSBOW)
      atomic_set(&(skb_shinfo->dataref),1);
#endif
   }
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
   refcount_set(&skb->users, 1);
#else
   atomic_set(&skb->users, 1);
#endif

} /* bpm_attach_skb_hw_buf() */

/*
 * Function   : bpm_invalidate_dirtyp
 * Description: Invalidate dirtyp of a given skb and return
 *		the bufp associated with it
 */
static void *_bpm_invalidate_dirtyp(void *p)
{
#if !defined(CONFIG_BCM_BPM_BULK_FREE)
	BPM_DBG_ASSERT(0);
	return NULL;
#else
	struct sk_buff *skb;
	void *buf_p = NULL;
	struct skb_shared_info *skb_shinfo;
#if !defined(CONFIG_BCM_GLB_COHERENCY)
	uint8_t *dirty_p = NULL;
#endif

	skb = (struct sk_buff *)p;
	BPM_DBG_ASSERT(skb != NULL);
	skb_shinfo = skb_shinfo(skb);
	BPM_DBG_ASSERT(skb->head != NULL);
	buf_p = (void*)BCM_PHEAD_TO_PDATA(skb->head);

	/* Audit a BPM skb attached to a BPM buf layout */
	BPM_DBG_ASSERT(BPM_BUF_TO_PSHINFO(buf_p) == skb_shinfo);

#if !defined(CONFIG_BCM_GLB_COHERENCY)
	dirty_p = (uint8_t*)skb_shinfo->dirty_p;
	if (dirty_p > (uint8_t *)buf_p) {
		int len = (uint8_t *)(dirty_p) - (uint8_t *)buf_p;
		len = len > BCM_MAX_PKT_LEN ? BCM_MAX_PKT_LEN : len;
		cache_invalidate_len(buf_p, len);
	}
#endif
	skb_shinfo->dirty_p = NULL;

	return (void *)buf_p;
#endif /* CONFIG_BCM_BPM_BULK_FREE */
}

/*
 * Function : Recycle BPM based NBuff type buffer
 * CAUTION  : Only DATA recycle is supported
 *	      No BPM LOCKS taken
 *  TODO    : Do cache invalidations on fkb_init() data buffer
 */
static void _bpm_recycle_pNBuff(void *pNBuff, unsigned long context,
			       uint32_t recycle_action)
{
	void *pStart;

	bcm_recycle_get_buf_info(pNBuff, recycle_action, &pStart);

	if (likely(IS_SKBUFF_PTR(pNBuff) && !(recycle_action & BCM_RECYCLE_RAW_BUF))) {
		BCM_ASSERT(recycle_action == SKB_DATA_RECYCLE);

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
		GBPM_TRACK_SKB(PNBUFF_2_SKBUFF(pNBuff), GBPM_DRV_KERN, GBPM_VAL_RECYCLE, 0);
#endif

		gbpm_recycle_skb(pNBuff, context, recycle_action);
	} else {
		/* Transmit driver is expected to perform cache invalidations */
		/* BPM expects static data buffer ptr (not dynamically shifted payload) */
		gbpm_free_buf(BCM_PSTART_TO_PDATA(pStart));
	}
} /* bpm_recycle_pNBuff() */

#endif /*  __BPM_INLINE_H_INCLUDED__ */

