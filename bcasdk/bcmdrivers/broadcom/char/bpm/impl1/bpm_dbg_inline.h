#ifndef __BPM_DBG_INLINE_H_INCLUDED__
#define __BPM_DBG_INLINE_H_INCLUDED__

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
 * File Name  : bpm_dbg_inline.h
 * Description: This header provides implementation for some debug API's
 *******************************************************************************
 */


//#define CC_BPM_DBG_ASSERT

#if defined(CC_BPM_DBG_ASSERT)
#define BPM_DBG_ASSERT(cond)    BCM_ASSERT(cond)
#else
#define BPM_DBG_ASSERT(cond)    do { /* noop */ } while (0)
#endif

#if defined(CC_DBG_BPMSKB_PRISTINE)
#include <linux/bcm_skbuff.h>  /* For SKB_RECYCLE flag definitions and bcm_recycle_key_t */
#include <linux/skbuff.h>
#include <linux/jiffies.h>
#include <linux/printk.h>
#include <linux/atomic.h>
#include <linux/gbpm.h>  /* For gbpm_recycle_skb */
#endif /* CC_DBG_BPMSKB_PRISTINE */

// is_buf_pristine checks the shared info region of the BPM buffer.
// If it is clean it returns 1 if not it returns 0
static inline int _is_buf_pristine(void *ptr)
{
#if defined(CC_DBG_BPM_PRISTINE)
   unsigned char *skb_shinfo;
   unsigned short bufsize;
   unsigned short i    = 0;
   unsigned int result = 0;
   BCM_ASSERT(ptr != NULL);
   skb_shinfo = (unsigned char *)BPM_BUF_TO_SHINFO(ptr);
   bufsize = sizeof(struct skb_shared_info);
   do {
        result |= skb_shinfo + i;
   }while(++i < (bufsize / sizeof(unsigned short)));
   if ( result != 0)
        return 0;
   return 1;
#endif
   return 1;
}

static inline int _is_skb_pristine(struct sk_buff *skb)
{
#if defined(CC_DBG_BPMSKB_PRISTINE)
   if (((unsigned long)skb->sp | (unsigned long)skb_nfct(skb) | 
         (unsigned long)skb->blog_p | (unsigned long)skb->destructor | (unsigned long)skb->_skb_refdst) != 0)
       return 0;
   if (!bcm_compare_recycle_key(skb, g_gbpm_recycle_skb_key) || !bcm_compare_recycle_key(skb, g_gbpm_recycle_pNBuff_key))
       return 0;
   if ((skb->recycle_flags & (SKB_RECYCLE | SKB_BPM_PRISTINE | SKB_DATA_RECYCLE)) != (SKB_RECYCLE | SKB_BPM_PRISTINE | SKB_DATA_RECYCLE))
       return 0;
	/* For now disable refcount check as we are decrementing it skb free task for head skb in the list */
	/* TODO: Enable this check once we have a way to track the refcount of the skb */
   //if (refcount_read(&skb->users) != 1)
   //    return 0;
#endif
   return 1;
}

#if defined(CC_DBG_BPMSKB_VERBOSE)

/* Helper function to format recycle_flags as readable string */
static inline const char *bpm_debug_format_recycle_flags(uint32_t flags)
{
	static char buf[256];
	char *p = buf;
	int len = 0;
	
	if (flags == 0) {
		return "NONE";
	}
	
	if (flags & SKB_DATA_RECYCLE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sDATA_RECYCLE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RECYCLE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sRECYCLE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RECYCLE_NOFREE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sRECYCLE_NOFREE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RECYCLE_FPM_DATA) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sFPM_DATA", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RNR_FLOOD) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sRNR_FLOOD", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_BPM_PRISTINE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sBPM_PRISTINE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RNR_UDPSPDT_BASIC) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sUDPSPDT_BASIC", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_RNR_UDPSPDT_IPERF3) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sUDPSPDT_IPERF3", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_DATA_HW_RECYCLE_CAPABLE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sHW_RECYCLE_CAPABLE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if (flags & SKB_DATA_HW_RECYCLE_DONE) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sHW_RECYCLE_DONE", 
			       (p > buf) ? "|" : "");
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	
	/* Handle unknown bits */
	if ((flags & ~(SKB_DATA_RECYCLE | SKB_RECYCLE | SKB_RECYCLE_NOFREE |
		       SKB_RECYCLE_FPM_DATA | SKB_RNR_FLOOD | SKB_BPM_PRISTINE |
		       SKB_RNR_UDPSPDT_BASIC | SKB_RNR_UDPSPDT_IPERF3 |
		       SKB_DATA_HW_RECYCLE_CAPABLE | SKB_DATA_HW_RECYCLE_DONE)) != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sUNKNOWN(0x%x)", 
			       (p > buf) ? "|" : "",
			       flags & ~(SKB_DATA_RECYCLE | SKB_RECYCLE | SKB_RECYCLE_NOFREE |
					SKB_RECYCLE_FPM_DATA | SKB_RNR_FLOOD | SKB_BPM_PRISTINE |
					SKB_RNR_UDPSPDT_BASIC | SKB_RNR_UDPSPDT_IPERF3 |
					SKB_DATA_HW_RECYCLE_CAPABLE | SKB_DATA_HW_RECYCLE_DONE));
	}
	
	return buf;
}

/* Helper function to identify which pristine checks failed */
static inline const char *bpm_debug_identify_pristine_failure(struct sk_buff *skb)
{
	static char buf[512];
	char *p = buf;
	int len = 0;
	uint32_t expected_flags = (SKB_RECYCLE | SKB_BPM_PRISTINE | SKB_DATA_RECYCLE);
	
	/* Clear buffer */
	buf[0] = '\0';
	
	/* Check 1: Pointer fields should be NULL */
	if ((unsigned long)skb->sp != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%ssp=%px", 
			       (p > buf) ? "|" : "", skb->sp);
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if ((unsigned long)skb_nfct(skb) != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%snfct=%px", 
			       (p > buf) ? "|" : "", skb_nfct(skb));
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if ((unsigned long)skb->blog_p != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sblog_p=%px", 
			       (p > buf) ? "|" : "", skb->blog_p);
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if ((unsigned long)skb->destructor != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%sdestructor=%pS", 
			       (p > buf) ? "|" : "", skb->destructor);
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	if ((unsigned long)skb->_skb_refdst != 0) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%s_skb_refdst=0x%lx", 
			       (p > buf) ? "|" : "", skb->_skb_refdst);
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	
	/* Check 2: recycle_key check removed for consistency with bcm_skb_free.c's
	 * SKB_FAST_RELEASE_TO_BPM check, which doesn't validate recycle_key.
	 * The recycle_key value is still logged in the main error message for debugging.
	 */
	
	/* Check 3: recycle_flags should match expected */
	if (skb->recycle_flags != expected_flags) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%srecycle_flags=0x%x[%s](expected=0x%x[%s])", 
			       (p > buf) ? "|" : "",
			       skb->recycle_flags, bpm_debug_format_recycle_flags(skb->recycle_flags),
			       expected_flags, bpm_debug_format_recycle_flags(expected_flags));
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	
	/* Check 4: users refcount should be 1 */
	if (refcount_read(&skb->users) != 1) {
		len = snprintf(p, sizeof(buf) - (p - buf), "%susers=%d(expected=1)", 
			       (p > buf) ? "|" : "", refcount_read(&skb->users));
		if (len > 0 && len < (sizeof(buf) - (p - buf))) p += len;
	}
	
	if (buf[0] == '\0') {
		return "UNKNOWN_FAILURE";
	}
	
	return buf;
}

/* Inline debug helper for non-pristine SKB detection */
static inline void bpm_debug_log_non_pristine(struct sk_buff *skb)
{
	/* Enhanced logging - ALWAYS runs (not sampled) */
	
	/* Identify which specific checks failed */
	const char *failure_reason = bpm_debug_identify_pristine_failure(skb);
	
	/* Always log corruption - this is critical */
	printk(KERN_WARNING "[BPM_TRACE] NON_PRISTINE_DETECTED SKB=%px "
	       "FAILED_CHECKS:[%s]\n"
	       "  cloned=%d users=%d nr_frags=%d frag_list=%px\n"
	       "  nfct=%px _skb_refdst=0x%lx blog_p=%px destructor=%pS\n"
	       "  recycle_flags=0x%x[%s] recycle_key=%pS\n",
	       skb, failure_reason,
	       skb->cloned, refcount_read(&skb->users),
	       skb_shinfo(skb)->nr_frags, skb_shinfo(skb)->frag_list,
	       skb_nfct(skb), skb->_skb_refdst, 
	       skb->blog_p, skb->destructor,
	       skb->recycle_flags, bpm_debug_format_recycle_flags(skb->recycle_flags),
	       (skb->recycle_key));
	
	/* Stack trace for first few occurrences only (avoid log flood) */
	{
		static atomic_t dump_count = ATOMIC_INIT(0);
		if (atomic_inc_return(&dump_count) <= 10) {
			dump_stack();
		}
	}
}
#else
/* No-op stubs when debug disabled */
static inline void bpm_debug_log_non_pristine(struct sk_buff *skb) { }
static inline const char *bpm_debug_format_recycle_flags(uint32_t flags) { return "N/A"; }
#endif /* CC_DBG_BPMSKB_VERBOSE */

#endif //__BPM_DBG_INLINE_H_INCLUDED__
