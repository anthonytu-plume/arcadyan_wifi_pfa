/*
	<:copyright-BRCM:2024:DUAL/GPL:standard

	Copyright (c) 2024 Broadcom
	All Rights Reserved

	Unless you and Broadcom execute a separate written software license
	agreement governing use of this software, this software is licensed
	to you under the terms of the GNU General Public License version 2
	(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
	with the following added to such license:

	As a special exception, the copyright holders of this software give
	you permission to link this software with independent modules, and
	to copy and distribute the resulting executable under terms of your
	choice, provided that you also meet, for each linked independent
	module, the terms and conditions of the license of that module.
	An independent module is a module which is not derived from this
	software.  The special exception does not apply to any modifications
	of the software.

	Not withstanding the above, under no circumstances may you combine
	this software in any way with any other Broadcom software provided
	under a license other than the GPL, without Broadcom's express prior
	written consent.

	:>
 */

 /* Portion of this code may have been modified by generative ai */

#include <linux/slab.h>
#if defined(BCM_WKB_LITE)
#include <bcm_wkblite.h>
#else /* !BCM_WKB_LITE */
#include <linux/gbpm.h>
#endif /* !BCM_WKB_LITE */
#include <linux/nbuff.h>
#include <linux/wkbuff.h>

/* System wide WKB Runtime State */
typedef struct wkb_sys {

    struct kmem_cache   * wkb_lcl_pool;   /* LCL pool cache */
} wkb_sys_t;

static wkb_sys_t wkb_sys_g;

/* Module param to control debug levels at run-time */
int __wkb_dbg = CC_WKB_DEBUG;

#if !defined(BCM_WKB_LITE)
module_param(__wkb_dbg, int, 0664);
#endif /* !BCM_WKB_LITE */

bcm_recycle_key_t wkb_recycle_key = BCM_NULL_RECYCLE_KEY;
static void wkb_recycle_pNBuff(pNBuff_t pNBuff, unsigned long context, unsigned flags);
/**
 * -----------------------------------------------------------------------------
 * Section: WKB Local (LCL)
 *
 * Maintain a pool of buffers for non-critical and large frames
 * - WLAN management frames, event frames
 * - pNBuff translation (SKB|FKB <=> WKB)
 * -----------------------------------------------------------------------------
 */

/**
 * Function     : wkb_lcl_pool_init
 * Description  : Initializes the LCL pool
 */
static int
wkb_lcl_pool_init(void)
{
#if !defined(BCM_WKB_LITE)
    /**
     * Uses kmem_cache_create_usercopy() so that the headroom + payload region
     * is allowed for copy-to-userspace.
     * LCL data buffers can be handed to the stack as SKB and later read by
     * userspace.
     */
    wkb_sys_g.wkb_lcl_pool = kmem_cache_create_usercopy("wkb_lcl_pool",
            WKB_DB_LCL_BYTES,
            0,
            SLAB_HWCACHE_ALIGN | SLAB_PANIC,
            WKB_DB_HDRM_OFFSET,
            WKB_DB_HDRM_BYTES + WKB_DB_LCL_PYLD_BYTES,
            NULL);

    if (wkb_sys_g.wkb_lcl_pool == NULL) {
        WKB_ERROR("%s: INIT failed\n", __func__);
        return -ENOMEM;
    }
#endif /* BCM_WKB_LITE */

    return 0;
}   /* wlb_lcl_pool_init() */

/**
 * Function     : wkb_lcl_pool_deinit
 * Description  : Deinitializes the LCL pool
 */
static void
wkb_lcl_pool_deinit(void)
{
    if (wkb_sys_g.wkb_lcl_pool == NULL) {
        return;
    }

#if !defined(BCM_WKB_LITE)
    kmem_cache_destroy(wkb_sys_g.wkb_lcl_pool);
    wkb_sys_g.wkb_lcl_pool = NULL;
#else
    WKB_BUG(0);
#endif /* BCM_WKB_LITE */
}   /* wkb_lcl_pool_deinit() */

/**
 * Function     : wkb_lcl_buf_alloc
 * Description  : Allocates a buffer from the LCL pool

 * Returns pData (pBuf) pointer to the buffer
 */
static void *
wkb_lcl_buf_alloc(uint16_t len)
{
    void *pStart;

#if !defined(BCM_WKB_LITE)
    pStart = kmem_cache_alloc(wkb_sys_g.wkb_lcl_pool, GFP_ATOMIC);
#else
    pStart = kmalloc(WKB_DB_LCL_BYTES, GFP_ATOMIC);
#endif

    if (pStart == NULL) {
        WKB_ERROR("%s: Buffer allocation failed\n", __func__);
        return NULL;
    }

    return pStart;
}   /* wkb_lcl_buf_alloc() */

/**
 * Function     : wkb_lcl_buf_free
 * Description  : Frees a buffer from the LCL pool
 */
static void
wkb_lcl_buf_free(void * pStart)
{
#if !defined(BCM_WKB_LITE)
    kmem_cache_free(wkb_sys_g.wkb_lcl_pool, pStart);
#else
    kfree(pStart);
#endif
}

/**
 * -----------------------------------------------------------------------------
 * Section: WKB Global Runtime state
 * -----------------------------------------------------------------------------
 */

/**
 * Function     : wkb_sys_init
 * Description  : WKB global system initialization
 */
int __init
wkb_sys_init(void)
{
    int err;

    memset(&wkb_sys_g, 0, sizeof(wkb_sys_t));

    err = wkb_lcl_pool_init();

    if (err) {
        WKB_ERROR("%s: INIT failed\n", __func__);
        return err;
    }

#if !defined(BCM_WKB_LITE)
    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF,
        NULL, NULL, wkb_recycle_pNBuff, &wkb_recycle_key);
#endif

    WKB_TRACE("%s: INIT successful\n", __func__);
    return 0;
}   /* wkb_sys_init() */

/**
 * Function     : wkb_sys_exit
 * Description  : WKB global system exit
 */
void __exit
wkb_sys_exit(void)
{
    wkb_lcl_pool_deinit();

    WKB_TRACE("%s: EXIT successful\n", __func__);
}   /* wkb_sys_exit() */

#if !defined(BCM_WKB_LITE)
module_init(wkb_sys_init);
module_exit(wkb_sys_exit);
#endif /* !BCM_WKB_LITE */

/**
 * -----------------------------------------------------------------------------
 * Section: WKB Control Abstract Data Type
 * -----------------------------------------------------------------------------
 */

/**
 * Function     : wkb_head
 * Description  : Fetch the head pointer of packet
 */
void *
wkb_head(wkbuff_t * wkb)
{
    /* If WKB is carrying SKB databuffer and WKB ctrl (data/len) is
     * pointing to SKB databuffer (802.3+Payload) then return skbuff_t::head
     */
    if (wkb_has_lnx_db(wkb) &&
            (wkb_frag_data(wkb, WKB_LNX_FRAG_IDX) == NULL)) {
        struct sk_buff * skb = (struct sk_buff *)wkb_lnx_pnbuff(wkb);

        return (void *)skb->head;
    }

    return (void *)BCM_PWKBUFF_TO_PHEAD(wkb);
} /* wkb_head() */

EXPORT_SYMBOL(wkb_head);

/**
 * Function     : wkb_init
 * Description  : Prepares a WKB packet context
 *
 * pStart - Start of Buffer (pStart)
 */
wkbuff_t *
wkb_init(void * pStart, uint8_t * data, uint16_t len, uint8_t prio,
        wkb_db_pool_t db_pool, wkb_se_t wkb_se, bool need_reset)
{
    wkbuff_t * wkb;

    wkb = BCM_PSTART_TO_PWKBUFF(pStart);

    if (data != NULL) {
        bool buf_invalid = false;

        if (((db_pool == WKB_DB_HPM) || (db_pool == WKB_DB_SPM)) &&
            (len > (WKB_DB_HDRM_BYTES + WKB_DB_PYLD_BYTES))) {
            buf_invalid = true;
        }

        if ((db_pool == WKB_DB_LCL) &&
            (len > (WKB_DB_HDRM_BYTES + WKB_DB_LCL_PYLD_BYTES))) {
            buf_invalid = true;
        }

        if (buf_invalid) {
            WKB_ERROR("FAILED. Invalid Databuffer\n");
            WKB_ERROR("pStart " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d db_pool %d\n",
                WKB_ADDR_VAL(pStart), WKB_ADDR_VAL(data), len, db_pool);
            WKB_ASSERT(0);
            return NULL;
        }
    }

    if (need_reset) {
        memset(wkb, 0, WKB_CTXT_BYTES);
    }

    /* Initialize WKB control SW section */
    wkb_set_data(wkb, data);
    wkb_set_len(wkb, len);
    wkb_set_prio(wkb, prio);

    WKB_SET_SE(wkb, wkb_se);

    /* Point WKB frag "0" to self */
    wkb_frag_fill_item(wkb, pStart, NULL, 0, db_pool, false);

    WKB_PTRACE("SUCCESS wkb " WKB_ADDR_FMT " pStart " WKB_ADDR_FMT
        " data " WKB_ADDR_FMT " len %d prio %d db_pool %d\n",
        WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(pStart), WKB_ADDR_VAL(data),
        len, prio, db_pool);

    return wkb;

} /* wkb_init() */

EXPORT_SYMBOL(wkb_init);


/**
 * Function     : wkb_alloc
 * Description  : Allocates a buffer from LCL pool and prepares WKB
 */
wkbuff_t *
wkb_alloc(uint16_t len, wkb_se_t wkb_se)
{
    wkbuff_t    * wkb;
    void        * pStart;
    void        * data;

    if (len > (WKB_DB_HDRM_BYTES + WKB_DB_LCL_PYLD_BYTES)) {
        WKB_ERROR("FAILED. Invalid length %d\n", len);
        WKB_ASSERT(len <= (WKB_DB_HDRM_BYTES + WKB_DB_LCL_PYLD_BYTES));
        return NULL;
    }

    pStart = wkb_lcl_buf_alloc(len);
    if (pStart == NULL) {
        WKB_TRACE("LCL buf alloc failed, len %d\n", len);
        return NULL;
    }

    if (len > WKB_DB_LCL_PYLD_BYTES) {
        /* If requested bytes are more than payload (2K) size (WLAN mgmt frames)
         * then use headroom region also.
         * No headroom will be reserved in this case.
         */
        data = BCM_PSTART_TO_PHEAD(pStart);
    } else{
        data = BCM_PSTART_TO_PDATA(pStart);
    }

    wkb = wkb_init(pStart, data, len, 0, WKB_DB_LCL, wkb_se, true);
    /* LCL buffers are recycled using db_pool (WKB_DB_LCL) */
    // wkb_set_frag_recycle_key(wkb, 0, wkb_recycle_key);

    return wkb;
} /* wkb_alloc() */

EXPORT_SYMBOL(wkb_alloc);

/* Helper function to free/recycle LNX pNBUFF (SKB) buffer attached to WKB */
static void
wkb_lnx_db_free(wkbuff_t * wkb)
{
    struct sk_buff *skb;
    pNBuff_t pNBuff;
    void    * data;
    uint16_t  len;

    pNBuff = wkb_lnx_pnbuff(wkb);
    /* Supports only SKB */
    WKB_BUG(pNBuff);
    WKB_ASSERT(IS_SKBUFF_PTR(pNBuff));

    /* Restore SKB data, len and tail */
    skb = PNBUFF_2_SKBUFF(pNBuff);

    if (wkb_frag_data(wkb, WKB_LNX_FRAG_IDX) == NULL) {
        data    = wkb_data(wkb);
        len     = wkb_len(wkb);
    } else {
        data    = wkb_frag_data(wkb, WKB_LNX_FRAG_IDX);
        len     = wkb_frag_len(wkb, WKB_LNX_FRAG_IDX);
    }

    WKB_ASSERT(data != NULL);
    skb->data = data;
    __pskb_trim(skb, len);

    /* Release PNBuff from WKB */
    wkb_release_lnx_db(wkb);

    /* Free up pNBuff linked to WKB */
    nbuff_free(pNBuff);

} /* wkb_lnx_db_free() */

/* Helper function to free/recycle data buffer */
static void
wkb_db_free(wkbuff_t * wkb, void * db_addr, uint16_t frag_idx, wkb_db_pool_t db_pool)
{

    WKB_PTRACE("wkb " WKB_ADDR_FMT " db_addr " WKB_ADDR_FMT " db_pool %d\n",
        WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(db_addr), db_pool);

    /* LNX DB is handled by wkb_lnx_db_free() */
    WKB_ASSERT(WKB_GET_PKT_REF(wkb) != WKB_PKT_REF_LNX);

#if defined(BCM_WKB_LITE)

    WKB_ASSERT(WKB_GET_PKT_REF(wkb) != WKB_PKT_REF_BRK);
#else /* ! BCM_WKB_LITE */

    if (WKB_GET_PKT_REF(wkb) == WKB_PKT_REF_BRK) {
        bcm_recycle_key_t recycle_key;

#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
        recycle_key = wkb->frag_recycle_key[frag_idx];
        WKB_ASSERT(bcm_get_recycle_key_val(recycle_key));

#else /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
        recycle_key = wkb->recycle_key;
        /* Only HPM or SPM data buffers should have recycle hook set */
        WKB_ASSERT((wkb_frag_db_pool(wkb, 0) == WKB_DB_HPM) ||
                (wkb_frag_db_pool(wkb, 0) == WKB_DB_SPM));

#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

        /* Use raw buffer recycling to avoid fkb_init overhead */
        bcm_packet_recycle(db_addr, recycle_key, 0, BCM_RECYCLE_RAW_BUF);

        return;
    }
#endif /* ! BCM_WKB_LITE */

    /* Recycle data buffer using default APIs based on db_pool */
    switch (db_pool) {

        case WKB_DB_HPM:
            /* By default, HPM supports only MPM data buffers */
            gbpm_recycle_hw_buf(db_addr, 0);
            break;

        case WKB_DB_LCL:
            wkb_lcl_buf_free(db_addr);
            break;

        case WKB_DB_SPM:
            /* By default, SPM supports only BPM data buffers */
            gbpm_free_buf(BCM_PSTART_TO_PDATA(db_addr));
            break;

        default:
            WKB_ERROR("Invalid WKB pool %d\n", (int) READ_ONCE(db_pool));
            WKB_BUG(0);
            break;
    }

} /* wkb_db_free */

#if IS_ENABLED(CONFIG_BCM_SCORE)
static void
wkb_push_qstat_records(wkbuff_t *wkb)
{
    uint16_t frag_idx;

    if (bcm_score_qstat_wlan_nic_func && wkb_has_telemetry(wkb)) {
        /* Send record */
        if (wkb_frag_has_telemetry(wkb, 0)) {
            if (wkb_frag_data(wkb, 0) != NULL) {
                bcm_score_qstat_wlan_nic_func(wkb_frag_head(wkb, 0));
            } else {
                bcm_score_qstat_wlan_nic_func(wkb_head(wkb));
            }
            wkb_frag_clr_telemetry(wkb, 0);
        }

        for (frag_idx = 1; frag_idx < wkb->frag_num; frag_idx++) {
            if (wkb_frag_has_telemetry(wkb, frag_idx)) {
                bcm_score_qstat_wlan_nic_func(wkb_frag_head(wkb, frag_idx));
                wkb_frag_clr_telemetry(wkb, frag_idx);
            }
        }
        wkb_clr_telemetry(wkb);
    }
}
#endif /* CONFIG_BCM_SCORE */

/**
 * Function     : wkb_free
 * Description  : Free an WKB and all its fragments.
 *                Based on the wkb_db_pool_t, data buffers are recycled to the
 *                respective pools (HPM/LNX/LCL/SPM)
 */
void
wkb_free(wkbuff_t * wkb)
{
    wkbuff_t    * next;
    void        * db_addr;
    uint16_t    frag_idx;
    wkb_db_pool_t db_pool;

    WKB_PTRACE("wkb " WKB_ADDR_FMT "\n", WKB_ADDR_VAL(wkb));

    WKB_ASSERT(wkb_link(wkb) == NULL);

    while (wkb != NULL) {
        next = PNBUFF_2_WKBUFF(wkb_next(wkb));
        wkb_set_next(wkb, NULL);

        WKB_ASSERT(wkb->frag_num <= WKB_FRAGCNT_MAX);

#if IS_ENABLED(CONFIG_BCM_SCORE)
        wkb_push_qstat_records(wkb);
#endif /* CONFIG_BCM_SCORE */

        /* Free up pNBuff linked to WKB first */
        if (wkb_has_lnx_db(wkb)) {
            frag_idx = WKB_LNX_FRAG_IDX;

            /* WKB should have only two fragments (WKB and linked-pNBuff) */
            WKB_BUG(wkb->frag_num == (frag_idx + 1));

            /* Only WKB from LCL pool can have a pNBuff linked to it */
            WKB_ASSERT(wkb_frag_db_pool(wkb, 0) == WKB_DB_LCL);
            /* pNBuff databuffer should not be from LCL pool */
            WKB_ASSERT(wkb_frag_db_pool(wkb, frag_idx) != WKB_DB_LCL);

            wkb_lnx_db_free(wkb);

        } else {
            /* Free up frag buffers first */
            for (frag_idx = wkb->frag_num - 1; frag_idx > 0; frag_idx--) {
                db_addr = wkb_frag_db_addr(wkb, frag_idx);
                db_pool = wkb_frag_db_pool(wkb, frag_idx);

                if (db_addr != NULL) {
                    wkb_db_free(wkb, db_addr, frag_idx, db_pool);
                }
            }
        }

        /* Reset WKB */
        wkb->frag_num = 0;
        wkb->frag_flags = 0;

        /* Free up frag "0" buffer in which WKB context is embedded */
        frag_idx = 0;
        db_addr = wkb_db_addr(wkb);
        db_pool = wkb_frag_db_pool(wkb, frag_idx);

        wkb_db_free(wkb, db_addr, frag_idx, db_pool);

        wkb = next;
    }

} /* wkb_free */

EXPORT_SYMBOL(wkb_free);


/**
 * Function     : wkb_db_addr
 * Description  : Returns Data buffer start address in which given WKB is embedded
*/
void *
wkb_db_addr(wkbuff_t * wkb)
{
    uintptr_t   db_addr;

    db_addr = (uintptr_t)BCM_PWKBUFF_TO_PSTART(wkb);

    return (void *)db_addr;
} /* wkb_db_addr() */

EXPORT_SYMBOL(wkb_db_addr);

/**
 * Function     : wkb_ldr_fragnum
 * Description  : Returns the total frag count of PDU (LDR)
 * Summation of all WKB fragnums linked using next
 */
uint16_t
wkb_ldr_fragnum(wkbuff_t * wkb)
{
    uint16_t fragnum = 0;

    while (wkb) {
        fragnum += wkb->frag_num;

        wkb = PNBUFF_2_WKBUFF(wkb_next(wkb));
    }

    return fragnum;
} /* wkb_ldr_fragnum() */

EXPORT_SYMBOL(wkb_ldr_fragnum);

/**
 * Function     : wkb_ldr_totlen
 * Description  : Returns the total length of PDU (LDR)
 * Summation of all WKB SDUs length linked using next
 */
uint16_t
wkb_ldr_totlen(wkbuff_t * wkb)
{
    uint16_t totlen = 0;

    while (wkb) {
        totlen += wkb_len(wkb);
        totlen += wkb->frag_totlen;

        wkb = PNBUFF_2_WKBUFF(wkb_next(wkb));
    }

    return totlen;
} /* wkb_ldr_totlen() */

EXPORT_SYMBOL(wkb_ldr_totlen);


/**
 * Function     : wkb_realloc_headroom
 * Description  : Move the data buffers of pNBUFF (skb) linked WKBs
 *
 * SKB data buffer prepared by Linux Network Stack will not have enough
 * headroom for WLAN headers so the data will be fragmented
 * - WKB data will point to its own buffer (used for 802.11 Hdr)
 * - LNX frag will point to the SKB data buffer (payload)
 */
bool
wkb_realloc_headroom(wkbuff_t * wkb, int headroom)
{
    uint8_t     * data;
    uint16_t    frag_idx;

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d headroom %d\n",
            WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)),
            wkb_len(wkb), headroom);

    frag_idx = WKB_LNX_FRAG_IDX;

    if (!wkb_has_lnx_db(wkb) ||
        (wkb_frag_data(wkb, frag_idx) != NULL)) {

        /* Nothing to do if
         * - pNBuff (skb) is not linked to WKB.
         * - SKB data buffer is already moved
         *
         * WKB data buffer should have enough headroom
         */
        WKB_ASSERT(wkb_headroom(wkb) >= headroom);
        return false;
    }

    /* Supports only SKB */
    WKB_ASSERT(IS_SKBUFF_PTR(wkb_lnx_pnbuff(wkb)));

    /* Move SKB buffer (payload) to LNX frag_idx */

    wkb_set_frag_len(wkb, frag_idx, wkb_len(wkb));
    wkb_set_frag_data(wkb, frag_idx, wkb_data(wkb));

    /* Prepare WKB buffer to carry the headers (802.11) */
    data = BCM_PWKBUFF_TO_PDATA(wkb);
    wkb_set_data(wkb, data);
    wkb_set_len(wkb, headroom);
    wkb_pull(wkb, headroom);

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d\n"
            "LNX frag: idx %d data " WKB_ADDR_FMT " len %d\n",
            WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb),
            frag_idx, WKB_ADDR_VAL(wkb_frag_data(wkb, frag_idx)),
            wkb_frag_len(wkb, frag_idx));

    return true;
} /* wkb_realloc_headroom() */

EXPORT_SYMBOL(wkb_realloc_headroom);


/**
 * Function     : wkb_copy
 * Description  : Create a copy of both wkbuff and its data buffer
 */
wkbuff_t *
wkb_copy(wkbuff_t * wkb)
{
    wkbuff_t    * wkb_dup;
    wkb_se_t    wkb_se;
    uint16_t    len;

    /* Allocate enough space for the data and headroom */
    len     = wkb_len(wkb) + wkb_headroom(wkb);
    len     = GREATER(len, WKB_DB_LCL_PYLD_BYTES);
    wkb_se  = WKB_GET_SE(wkb);

    /* SPC, fragmented and chained packets are not supported */
    WKB_ASSERT(wkb->frag_num == 1);
    WKB_ASSERT(wkb_frag_data(wkb, 0) == NULL);;
    WKB_ASSERT(wkb_next(wkb) == NULL);
    WKB_ASSERT(wkb_link(wkb) == NULL);

    wkb_dup = wkb_alloc(len, wkb_se);
    if (wkb_dup == NULL) {
        WKB_ERROR(" WKB alloc failed; len %d\n", len);
        return NULL;
    }

    /* Reserve Headroom */
    wkb_pull(wkb_dup, wkb_headroom(wkb));
    wkb_set_len(wkb_dup, wkb_len(wkb));

    /* Copy the data bytes */
    memcpy(wkb_data(wkb_dup), wkb_data(wkb), wkb_len(wkb));

    /* Copy the WKB flags */
    wkb_set_prio(wkb_dup, wkb_prio(wkb));

    /* Inherit the Source Entity of parent WKB */
    wkb_dup->flags = wkb->flags & WKB_FLAGS_SE_MASK;

    /* Will NOT touch Ctrlhw and Extnsw */

    return wkb_dup;
} /* wkb_copy() */

EXPORT_SYMBOL(wkb_copy);

/**
 * -----------------------------------------------------------------------------
 * Section: WKB Fragmem Abstract Data Type
 * -----------------------------------------------------------------------------
 */

/**
 * Function     : wkb_align_prev_frag
 * Description  : Align the previous last fragment data to 4Bytes
 */
static void
wkb_align_prev_frag(wkbuff_t * wkb)
{
    uint16_t     frag_idx;

    if (wkb->frag_num == 0) {
        /* Nothing to do */
    } else if ((wkb->frag_num == 1) && (wkb_data(wkb) != NULL)) {
        /* Align WKB databuffer */
        if (!IS_ALIGNED(wkb_len(wkb), WKB_FRAG_LEN_ALIGN)) {
            wkb_set_len(wkb, ALIGN(wkb_len(wkb), WKB_FRAG_LEN_ALIGN));
        }
    } else {
        /* Align WKB non-first fragment */
        uint16_t frag_len;

        frag_idx = wkb->frag_num - 1;
        frag_len = wkb_frag_len(wkb, frag_idx);

        if (!IS_ALIGNED(frag_len, WKB_FRAG_LEN_ALIGN)) {
            wkb_set_frag_len(wkb, frag_idx,
                ALIGN(frag_len, WKB_FRAG_LEN_ALIGN));
        }
    }
} /* wkb_align_prev_frag() */

/**
 * Function     : wkb_frag_fill_item
 * Description  : Fills the fragment at index wkb::fragnum in a WKB
 *
 * The function will also align the previous last fragment data to 4Bytes
 */
int
wkb_frag_fill_item(wkbuff_t * wkb, void * pStart, uint8_t * data,
    uint16_t len, wkb_db_pool_t db_pool, bool align)
{
    wkbuff_t * wkb_ldr = wkb;
    uint16_t     frag_idx;

    WKB_ASSERT(db_pool < WKB_DB_MAX);
    /* WKB should not already have a Linux buffer (SKB|FKB) attached to it */
    WKB_ASSERT(!wkb_has_lnx_db(wkb));

    if (wkb_ldr->frag_num >= WKB_FRAGCNT_MAX) {

        wkb = PNBUFF_2_WKBUFF(wkb_next(wkb_ldr));

        if (wkb == NULL) {
            /* Prepare a FTE (Fragment Table Extension) WKB */
            wkb = wkb_init(pStart, data, len, wkb_prio(wkb_ldr), db_pool,
                WKB_GET_SE(wkb_ldr), true);
            WKB_ASSERT(wkb != NULL);

#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
            /* Caller will configure a unique recycle_key per fragment */

#else /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
            /* Carry the recycle_key from LDR to FTE */
            if (WKB_GET_PKT_REF(wkb_ldr) == WKB_PKT_REF_BRK) {
                wkb_set_frag_recycle_key(wkb, 0, wkb_ldr->recycle_key);
            }
#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

            if (align) {
                wkb_align_prev_frag(wkb_ldr);
            }

            /* Chain new FTE using wkb->next */
            wkb_set_next(wkb_ldr, WKBUFF_2_PNBUFF(wkb));

            return WKB_SUCCESS;
        } else {
            /* Max 16 MSDUs are supported */
            WKB_ASSERT(wkb_next(wkb) == NULL);

            if (wkb->frag_num == WKB_FRAGCNT_MAX) {
                WKB_ERROR("WKB Max fragments limit reached. frag_num %d\n",
                     wkb_ldr_fragnum(wkb_ldr));
                WKB_ASSERT(wkb->frag_num < WKB_FRAGCNT_MAX);
                return WKB_FAILURE;
            }

            /* Continue to fill the frag in FTE */
        }
    }

    /* Align the previous MSDU fragment to 4Bytes */
    if (align) {
        wkb_align_prev_frag(wkb);
    }

    frag_idx = wkb->frag_num;
    wkb->frag_num++;
    WKB_ASSERT(wkb->frag_num <= WKB_FRAGCNT_MAX);

    return wkb_frag_idx_fill_item(wkb, pStart, data, frag_idx, len, db_pool);

} /* wkb_frag_fill_item() */

EXPORT_SYMBOL(wkb_frag_fill_item);


 /**
 * Function     : wkb_frag_idx_fill_item
 * Description  : Fills the fragment at a given frag index
 */
int
wkb_frag_idx_fill_item(wkbuff_t * wkb, void * pStart, uint8_t * data,
    uint16_t frag_idx, uint16_t len, wkb_db_pool_t db_pool)
{
    wkb_db_key_t    frag_key;

    /* Prepare frag_key and fill fragmem section */
    frag_key.key16      = 0;
    frag_key.db_pool    = db_pool;
    /* Get lower 2:13bits of frag databuffer address */
    frag_key.db_sob_lo14 = WKB_DB_ADDR_TO_KEY_SOB_LO14(pStart);

    wkb->frag_key[frag_idx].key16   = frag_key.key16;
    wkb_set_frag_data(wkb, frag_idx, data);
    wkb_set_frag_len(wkb, frag_idx, len);

    if (db_pool != WKB_DB_HPM) {
        wkb->frag_flags |= (1 << frag_idx);
    }

    WKB_PTRACE("wkb " WKB_ADDR_FMT " frag: idx %d key16: 0x%x len %d \n"
        "\tbuf " WKB_ADDR_FMT " data " WKB_ADDR_FMT " frag_num %d totlen %d\n",
        WKB_ADDR_VAL(wkb), frag_idx, frag_key.key16, len,
        WKB_ADDR_VAL(pStart), WKB_ADDR_VAL(data), wkb->frag_num,
        wkb_totlen(wkb));

    return WKB_SUCCESS;

} /* wkb_frag_idx_fill_item() */

EXPORT_SYMBOL(wkb_frag_idx_fill_item);


/**
 * Function     : wkb_frag_db_addr
 * Description  : Given a WKB frag index, returns frag data buffer address
*/
void *
wkb_frag_db_addr(wkbuff_t * wkb, uint16_t frag_idx)
{
    wkb_db_key_t * db_key;
    void        * buf_addr;
    void        * frag_data;

    WKB_ASSERT(frag_idx < wkb->frag_num);

    frag_data   = wkb_frag_data(wkb, frag_idx);
    db_key      = &wkb->frag_key[frag_idx];

    if (frag_data == NULL) {
        WKB_PTRACE("Special Frag; frag_idx %d db_pool %d data " WKB_ADDR_FMT "\n",
            frag_idx, wkb_frag_db_pool(wkb, frag_idx), WKB_ADDR_VAL(frag_data));
        return NULL;
    }

    /* Compute buffer address using data pointer and lower 2:13 bits
     * of buffer address saved in wkb_db_key_t::db_sob_lo14
     */
    buf_addr = WKB_GET_DB_ADDR_BY_KEY(frag_data, db_key->db_sob_lo14);

    return buf_addr;
} /* wkb_frag_db_addr() */

EXPORT_SYMBOL(wkb_frag_db_addr);


/**
 * Function     : wkb_frags_release
 * Description  : Iterate through wkb frags and prepare sdu (wkb::next based) list
 * The API will not touch frag "0"
 */
int
wkb_frags_release(wkbuff_t * wkb)
{
    wkbuff_t    * wkb_fte;
    wkbuff_t    * frag;
    wkbuff_t    * prev;
    void        * pStart;
    uint8_t     * data;
    wlFlowInf_t wl;
    wkb_db_pool_t db_pool;
    wkb_se_t    wkb_se;
    uint16_t    len;
    uint8_t     frag_num;
    uint8_t     frag_idx;
    uint8_t     prio;
    uint8_t     frag_totcnt = 0;

    prio        = wkb_prio(wkb);
    wkb_se      = WKB_GET_SE(wkb);
    wl          = wkb->wl;

release_continue:

    wkb_fte     = PNBUFF_2_WKBUFF(wkb_next(wkb));
    wkb_set_next(wkb, NULL);
    frag_num    = wkb->frag_num;
    prev        = wkb;
    frag_totcnt += frag_num;

    WKB_ASSERT(frag_num <= WKB_FRAGCNT_MAX);

    for (frag_idx = 1; frag_idx < frag_num; frag_idx++) {
        pStart  = wkb_frag_db_addr(wkb, frag_idx);
        data    = wkb_frag_data(wkb, frag_idx);
        len     = wkb_frag_len(wkb, frag_idx);
        db_pool = wkb_frag_db_pool(wkb, frag_idx);

        /* Prepare a new WKB for the fragment */
        frag = wkb_init(pStart, data, len, prio, db_pool, wkb_se, true);
        WKB_ASSERT(frag != NULL);

        /* Restore pktid and recycle_key */

        if (WKB_GET_PKT_REF(wkb) == WKB_PKT_REF_BRK) {
#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
            wkb_set_frag_recycle_key(frag, 0, wkb->frag_recycle_key[frag_idx]);
#else /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
            wkb_set_frag_recycle_key(frag, 0, wkb->recycle_key);
#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
        } else {
            wkb_set_frag_db_id(frag, 0, wkb_frag_db_id(wkb, frag_idx));
        }

        WKB_PTRACE("idx %d: frag " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d\n",
                frag_idx, WKB_ADDR_VAL(frag), WKB_ADDR_VAL(wkb_data(frag)),
                wkb_len(frag));

        /* Release the fragment from FTE WKB */
        wkb->frag_key[frag_idx].key16 = 0;
        wkb_set_frag_data(wkb, frag_idx, NULL);
        wkb_set_frag_len(wkb, frag_idx, 0);
        wkb_set_frag_db_id(wkb, frag_idx, 0);

        wkb->frag_flags &= ~(1 << frag_idx);

       /* Chain the fragment using wkb::next */
        wkb_set_next(frag, NULL);
        wkb_set_next(prev, WKBUFF_2_PNBUFF(frag));
        frag->wl = wl;

        prev = frag;
    }

    WKB_PTRACE("wkb " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d "
        "frag_num %d totlen %d\n", WKB_ADDR_VAL(wkb),
        WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb),
        wkb->frag_num, wkb->frag_totlen);

    /* Reset Head packet fragment control */
    wkb->frag_num = 1;
    WKB_ASSERT(wkb->frag_totlen == wkb_frag_len(wkb, 0));

    /* Release frags from FTE */
    if (wkb_fte) {
        wkb     = wkb_fte;
        wkb_fte = NULL;
        wkb_set_next(prev, WKBUFF_2_PNBUFF(wkb));
        goto release_continue;
    }

    return frag_totcnt;
} /* wkb_frags_release() */

EXPORT_SYMBOL(wkb_frags_release);

/**
 * Function     : wkb_release_lnx_db
 * Description  : Release the pNBuff linked to WKB and
 * reset all references to the pNBUFF data buffer
 */
void *
wkb_release_lnx_db(wkbuff_t * wkb)
{
    pNBuff_t    pNBuff;
    uint16_t    frag_idx;

    frag_idx    = WKB_LNX_FRAG_IDX;
    pNBuff      = wkb_lnx_pnbuff(wkb);

    WKB_ASSERT(wkb_has_lnx_db(wkb));
    WKB_ASSERT(pNBuff != NULL);

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d "
            "pNBuff " WKB_ADDR_FMT "\n"
            "LNX frag: idx %d data " WKB_ADDR_FMT " len %d\n",
            WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb),
            WKB_ADDR_VAL(pNBuff), frag_idx,
            WKB_ADDR_VAL(wkb_frag_data(wkb, frag_idx)),
            wkb_frag_len(wkb, frag_idx));

    /* Reset the references to LNX buffer */
    wkb->frag_key[frag_idx].key16 = 0;
    wkb_set_lnx_pnbuff(wkb, NULL);

    if (wkb_frag_data(wkb, frag_idx) != NULL) {
        wkb_set_frag_len(wkb, frag_idx, 0);
        wkb_set_frag_data(wkb, frag_idx, NULL);
    } else {
        /* We hit this case before adjusting SKB data buffer
         * i.e before invoking wkb_realloc_headroom()
         */
        WKB_ASSERT(wkb_frag_len(wkb, frag_idx) == 0);
        wkb_set_data(wkb, NULL);
        wkb_set_len(wkb, 0);
    }

    /* Update Fragment control word */
    wkb->frag_num--;
    wkb->frag_flags &= ~(1 << frag_idx);

    return pNBuff;

} /* wkb_release_lnx_db() */

EXPORT_SYMBOL(wkb_release_lnx_db);

/**
 * Function   : wkb_recycle_pNBuff
 * Description: Recycle hook for WKB databuffers
 * 
 * Currently supports only LCL databuffers
 * Invoked for WKB => SKB|FKB translated LCL data buffers
 */
static void
wkb_recycle_pNBuff(pNBuff_t pNBuff, unsigned long context, unsigned flags)
{
#if !defined(BCM_WKB_LITE)
    void * pStart;

    bcm_recycle_get_buf_info(pNBuff, flags, &pStart);

    if (likely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF))) {
        WKB_ASSERT(flags & SKB_DATA_RECYCLE);
    }

    wkb_lcl_buf_free(pStart);
#else
    WKB_BUG(0);
#endif /* BCM_WKB_LITE */
} /* wkb_recycle_pNBuff() */

/**
 * Function     : wkb_frag_recycle_key
 * Description  : Given a WKB frag index, returns recycle hook and context
 *                based on the fragment's db_pool
 *
 *                If recycle hook is set
 *                - Returns hook set by user
 *                - else return default recycle hook (BPM/LCL) based on db_pool
 */
bcm_recycle_key_t
wkb_frag_recycle_key(wkbuff_t * wkb, uint16_t frag_idx)
{
#if defined(BCM_WKB_LITE)
    return BCM_NULL_RECYCLE_KEY;
#else
    bcm_recycle_key_t recycle_key = BCM_NULL_RECYCLE_KEY;
    wkb_db_pool_t db_pool;

    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);

    if (WKB_GET_PKT_REF(wkb) == WKB_PKT_REF_BRK) {

#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
        recycle_key = wkb->frag_recycle_key[frag_idx];
#else /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */
        recycle_key = wkb->recycle_key;
#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

        return recycle_key;
    }

    db_pool = wkb_frag_db_pool(wkb, frag_idx);

    switch (db_pool) {
        case WKB_DB_HPM:
        case WKB_DB_SPM:
            /* Currently supports only MPM/BPM data buffers
             * Both MPM and BPM data buffers use same recycle hook
             */
            recycle_key = g_gbpm_recycle_pNBuff_key;
            break;

        case WKB_DB_LCL:
            recycle_key = wkb_recycle_key;
            break;

        default:
            /* Must not be called for LNX DB (pNBuff)*/
            WKB_ERROR("Invalid WKB pool %d\n", (int) READ_ONCE(db_pool));
            WKB_BUG(0);
            break;
    }

    return recycle_key;
#endif /* !BCM_WKB_LITE */

} /* wkb_frag_recycle_key() */

EXPORT_SYMBOL(wkb_frag_recycle_key);

/**
 * Function     : wkb_set_frag_recycle_key
 * Description  : Set the recycle hook for a WKB frag index
 *
 * recycle context is not supported for WKB
 */
void
wkb_set_frag_recycle_key(wkbuff_t * wkb, uint16_t frag_idx,
    bcm_recycle_key_t recycle_key)
{
#if !defined(BCM_WKB_LITE)
    WKB_ASSERT(frag_idx < WKB_FRAGCNT_MAX);
    WKB_ASSERT(bcm_get_recycle_key_val(recycle_key));

#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)

    wkb->frag_recycle_key[frag_idx] = recycle_key;

#else /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

    /* WKB can carry only one recyle hook */
    WKB_ASSERT((frag_idx == 0) || bcm_compare_recycle_key(wkb, recycle_key));

    /* Only HPM/SPM pool can have a recycle hook */
    WKB_ASSERT((wkb_frag_db_pool(wkb, 0) == WKB_DB_HPM) ||
        (wkb_frag_db_pool(wkb, 0) == WKB_DB_SPM));

    wkb->recycle_key = recycle_key;
#endif /* ! CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

    WKB_SET_PKT_REF(wkb, WKB_PKT_REF_BRK);
#endif /* !BCM_WKB_LITE */
} /* wkb_set_frag_recycle_key() */

EXPORT_SYMBOL(wkb_set_frag_recycle_key);

/*
 * -----------------------------------------------------------------------------
 * Section : WKB PVMAP (Physical Virtual Memory MAP)
 * -----------------------------------------------------------------------------
 */

/* Following code was modified by generative ai. */

/* Function pointer types for address translation */
typedef void (*wkb_pvmap_xlate_fn_t)(pv64_t * src, pv64_t * dst);

/**
 * Helper function : wkb_pvmap_xlate_data_addr
 * Description     : Translate wkb data address if not from MPM pool
 *
 * Before calling xlate_fn, mask is used to clear bits in src.pa64.hi:
 * After xlate_fn, val is ORed into dst.pa64.hi to set bits.
 */
static inline void
wkb_pvmap_xlate_data_addr(wkbuff_t * wkb, wkb_pvmap_xlate_fn_t xlate_fn,
    uint32_t mask, uint32_t val, uint8_t db_is_pa)
{
    pv64_t  src_addr, dst_addr;

    if (!wkb_data(wkb) || (wkb_frag_db_pool(wkb, 0) == WKB_DB_HPM)) {
        return;
    }

    src_addr.vptr = (void *)wkb_data(wkb);
    src_addr.pa64.hi &= ~mask;
    xlate_fn(&src_addr, &dst_addr);
    dst_addr.pa64.hi |= val;
    wkb_set_data(wkb, (uint8_t *)dst_addr.vptr);
    wkb->frag_key[0].db_is_pa = db_is_pa;
}

/**
 * Helper function : wkb_pvmap_xlate_frag_data
 * Description     : Translate fragment data addresses if not from MPM pool
 *
 * Before calling xlate_fn, mask is used to clear bits in src.pa64.hi:
 * After xlate_fn, val is ORed into dst.pa64.hi to set bits.
 */
static inline void
wkb_pvmap_xlate_frag_data(wkbuff_t * wkb, wkb_pvmap_xlate_fn_t xlate_fn,
    uint32_t mask, uint32_t val, uint8_t db_is_pa)
{
    pv64_t      src_addr, dst_addr;
    uint16_t    frag_idx;

    for (frag_idx = 0; frag_idx < wkb->frag_num; frag_idx++) {

        if (!wkb_frag_data(wkb, frag_idx) ||
                (wkb_frag_db_pool(wkb, frag_idx) == WKB_DB_HPM)) {
            continue;
        }

        src_addr.vptr = (void *)wkb_frag_data(wkb, frag_idx);
        src_addr.pa64.hi &= ~mask;
        xlate_fn(&src_addr, &dst_addr);
        dst_addr.pa64.hi |= val;
        wkb_set_frag_data(wkb, frag_idx, (uint8_t *)dst_addr.vptr);
        wkb->frag_key[frag_idx].db_is_pa = db_is_pa;
    }
}

/**
 * Helper function : wkb_pvmap_xlate_next_ptr
 * Description     : Translate next pointer and return translated address
 */
static inline wkbuff_t *
wkb_pvmap_xlate_next_ptr(wkbuff_t * wkb, wkb_pvmap_xlate_fn_t xlate_fn,
    uint32_t mask, uint32_t val)
{
    wkbuff_t    * next_wkb = PNBUFF_2_WKBUFF(wkb_next(wkb));
    pv64_t      src_addr, dst_addr;

    WKB_ASSERT(next_wkb != NULL);

    src_addr.vptr = next_wkb;
    src_addr.pa64.hi &= ~mask;
    xlate_fn(&src_addr, &dst_addr);
    dst_addr.pa64.hi |= val;
    next_wkb = (wkbuff_t *)dst_addr.vptr;
    wkb_set_next(wkb, WKBUFF_2_PNBUFF(next_wkb));

    /* Return translated address */
    return next_wkb;
}

/**
 * Helper function : wkb_pvmap_xlate_link_ptr
 * Description     : Translate link pointer and return translated for iteration
 */
static inline wkbuff_t *
wkb_pvmap_xlate_link_ptr(wkbuff_t * wkb, wkb_pvmap_xlate_fn_t xlate_fn,
    uint32_t mask, uint32_t val)
{
    wkbuff_t    * link_wkb = PNBUFF_2_WKBUFF(wkb_link(wkb));
    pv64_t      src_addr, dst_addr;

    WKB_ASSERT(link_wkb != NULL);

    src_addr.vptr = link_wkb;
    src_addr.pa64.hi &= ~mask;
    xlate_fn(&src_addr, &dst_addr);
    dst_addr.pa64.hi |= val;
    link_wkb = (wkbuff_t *)dst_addr.vptr;
    wkb_set_link(wkb, WKBUFF_2_PNBUFF(link_wkb));

    /* Return translated address */
    return link_wkb;
}


/**
 * Function     : wkb_pktlist_pvmap_to_dev
 * Description  : Translate virtual addresses in WKB packet list for HW device access
 *
 * This function translates all virtual addresses (pv64_t) in a wkbuff_t packet
 * list that do NOT come from MPM.
 *
 * Addresses from MPM are passed to hardware device as-is for deferred translation,
 * while addresses outside the MPM are explicitly converted to physical addresses
 * using virt_to_phys() and then pcie_dma_h32 is ORed into the hi32 of the PA
 *
 * The function iterates through:
 *  - LDR (Leader) chain: wkb->link pointers for multiple MPDUs
 *  - FTE (Fragment Table Extension) chain: wkb->next pointers for large AMSDUs
 *  - Fragment data: wkb->frag_data[] array for MSDU fragments
 *  - WKB data: wkb->data pointer for packet headers
 */
void
wkb_pktlist_pvmap_to_dev(pvmap_t * pvmap_p, wkbuff_t * wkb, uint32_t pcie_dma_h32)
{
    wkbuff_t * ldr, * ldr_link;
    wkbuff_t * fte, * fte_next;
    pv64_t addr64 = {{0}};

    WKB_ASSERT(wkb != NULL);
    ldr = wkb;

    /* Iterate through LDR (Leader) chain */
    do {

        fte = ldr;

        /* Translate addresses in FTE chain */
        do {

            if (fte->frag_flags) {
                wkb_pvmap_xlate_data_addr(fte, __pv64_va2pa, 0, pcie_dma_h32, 1);
                wkb_pvmap_xlate_frag_data(fte, __pv64_va2pa, 0, pcie_dma_h32, 1);
            }

            fte_next = PNBUFF_2_WKBUFF(wkb_next(fte));
            if (fte_next == NULL) {
                break;
            }

            /* Translate next pointer but use original address (virtual) for iteration */
            addr64.vptr = (void *)fte_next;
            if (!__pvmap_in_v64_win(pvmap_p, &addr64)) {
                wkb_pvmap_xlate_next_ptr(fte, __pv64_va2pa, 0, pcie_dma_h32);
            }

            fte = fte_next;

        } while(1);

        ldr_link = PNBUFF_2_WKBUFF(wkb_link(ldr));
        if (ldr_link == NULL) {
            break;
        }

        /* Translate link pointer but use original address (virtual) for iteration */
        addr64.vptr = (void *)ldr_link;
        if (!__pvmap_in_v64_win(pvmap_p, &addr64)) {
            wkb_pvmap_xlate_link_ptr(ldr, __pv64_va2pa, 0, pcie_dma_h32);
        }

        ldr = ldr_link;

    } while(1);

} /* wkb_pktlist_pvmap_to_dev() */

EXPORT_SYMBOL(wkb_pktlist_pvmap_to_dev);


/**
 * Function     : wkb_pktlist_pvmap_to_cpu
 * Description  : Translate physical addresses in WKB packet list for CPU access
 *
 * This function translates all physical addresses (pv64_t) in a wkbuff_t packet
 * list that do NOT come from MPM.
 *
 * Addresses from MPM are passed to software as-is (hardware has already
 * performed translation), while addresses outside the MPM have their
 * pcie_dma_h32 bit stripped and are then explicitly converted to virtual
 * addresses using phys_to_virt().
 *
 * The function iterates through:
 *  - LDR (Leader) chain: wkb->link pointers for multiple MPDUs
 *  - FTE (Fragment Table Extension) chain: wkb->next pointers for large AMSDUs
 *  - Fragment data: wkb->frag_data[] array for MSDU fragments
 *  - WKB data: wkb->data pointer for packet headers
 *
 * This is the inverse operation of wkb_pktlist_pvmap_to_dev() and is used
 * when hardware returns packets to software for CPU processing.
 */
void
wkb_pktlist_pvmap_to_cpu(pvmap_t * pvmap_p, wkbuff_t * wkb, uint32_t pcie_dma_h32)
{
    wkbuff_t * ldr, * ldr_link;
    wkbuff_t * fte, * fte_next;
    pv64_t addr64 = {{0}};

    WKB_ASSERT(wkb != NULL);
    ldr = wkb;

    /* Iterate through LDR (Leader) chain */
    do {

        fte = ldr;

        /* Translate addresses in FTE chain */
        do {

            /* Translate fragment data addresses if frag_flags is set */
            if (fte->frag_flags) {
                wkb_pvmap_xlate_data_addr(fte, __pv64_pa2va, pcie_dma_h32, 0, 0);
                wkb_pvmap_xlate_frag_data(fte, __pv64_pa2va, pcie_dma_h32, 0, 0);
            }

            fte_next = PNBUFF_2_WKBUFF(wkb_next(fte));
            if (fte_next == NULL) {
                break;
            }

            /* Translate next pointer and use translated address (virtual) for iteration */
            addr64.vptr = (void *)fte_next;
            if (!__pvmap_in_v64_win(pvmap_p, &addr64)) {
                fte_next = wkb_pvmap_xlate_next_ptr(fte, __pv64_pa2va, pcie_dma_h32, 0);
            }

            fte = fte_next;

        } while(1);

        ldr_link = PNBUFF_2_WKBUFF(wkb_link(ldr));
        if (ldr_link == NULL) {
            break;
        }

        /* Translate link pointer and use translated address (virtual) for iteration */
        addr64.vptr = (void *)ldr_link;
        if (!__pvmap_in_v64_win(pvmap_p, &addr64)) {
            ldr_link = wkb_pvmap_xlate_link_ptr(ldr, __pv64_pa2va, pcie_dma_h32, 0);
        }

        ldr = ldr_link;

    } while(1);

} /* wkb_pktlist_pvmap_to_cpu() */

EXPORT_SYMBOL(wkb_pktlist_pvmap_to_cpu);

/* End of generative ai modified code */

#if (CC_WKB_DEBUG >= 1)
/**
 * -----------------------------------------------------------------------------
 * Section : WKB Debug Helpers
 * -----------------------------------------------------------------------------
 */

/* Pretty hex print a contiguous buffer */
void
wkb_prhex(const char *msg, const unsigned char *buf, uint16_t nbytes)
{
    char line[128], *p;
    int len = sizeof(line);
    int nchar;
    int i;

    if (msg && (msg[0] != '\0'))
        printk(KERN_ERR "%s:\n", msg);

    p = line;
    for (i = 0; i < nbytes; i++) {
        if (i % 16 == 0) {
            nchar = snprintf(p, len, "  %04x: ", i);    /* line prefix */
            p += nchar;
            len -= nchar;
        }
        if (len > 0) {
            nchar = snprintf(p, len, "%02x ", buf[i]);
            p += nchar;
            len -= nchar;
        }

        if (i % 16 == 15) {
            printk(KERN_ERR "%s\n", line);               /* flush line */
            p = line;
            len = sizeof(line);
        }
    }

    /* flush last partial line */
    if (p != line)
        printk(KERN_ERR "%s\n", line);
} /* wkb_prhex() */

EXPORT_SYMBOL(wkb_prhex);

/* Dumps WKB attributes and data content of every fragment
 * dump_level
 * 0    :   WKB atributes (CTRLSW and FRAGMEM TABLE)
 * 1    :   WKB Metadata  (CTRLHW and EXTNSW)
 * 2    :   Packet Headers (First 64 bytes of WKB and frag data buffers
 * 3    :   Packet Payload (Full payload of WKB and frag data buffers)
 */
void
wkb_dump(wkbuff_t * wkb, const char *func, int line, int dump_level)
{
    uint8_t frag_idx;

    printk(KERN_ERR "============== %s: line %d: WKB " WKB_ADDR_FMT " ==============\n",
        func, line, WKB_ADDR_VAL(wkb));

    /* CTRLSW SUBSECTION - 32 Bytes */
    printk(KERN_ERR "--- CTRLSW %d bytes: ---\n", WKB_CTRLHW_BYTES);
    printk(KERN_ERR "\tnext          : " WKB_ADDR_FMT "\n",WKB_ADDR_VAL(wkb_next(wkb)));
    printk(KERN_ERR "\tlink          : " WKB_ADDR_FMT "\n",WKB_ADDR_VAL(wkb_link(wkb)));
    printk(KERN_ERR "\tdata          : " WKB_ADDR_FMT "\n",WKB_ADDR_VAL(wkb_data(wkb)));
    printk(KERN_ERR "\tsubunit       : %u\n",wkb->subunit);
    printk(KERN_ERR "\tprio          : %u\n", wkb_prio(wkb));
    printk(KERN_ERR "\tflags         : 0x%x\n", wkb->flags);
    printk(KERN_ERR "\tlen           : %u\n", wkb_len(wkb));
    printk(KERN_ERR "\tfrag_flags    : 0x%x\n", wkb->frag_flags);
    printk(KERN_ERR "\tfrag_num      : %u\n", wkb->frag_num);
    printk(KERN_ERR "\tfrag_totlen   : %u\n", wkb->frag_totlen);

    // Packet content
    if (dump_level && (wkb_data(wkb) != NULL)) {
        if (dump_level >= 3) {
            wkb_prhex("Data", wkb_data(wkb), wkb_len(wkb));
        } else if (dump_level == 2) {
            wkb_prhex("Data", wkb_data(wkb), 128);
        }
    }

    /* CTRLSW SUBSECTION - 16 Bytes */
    if (dump_level >= 1) {
        printk(KERN_ERR "\n--- CTRLHW %d bytes: ----\n", WKB_CTRLHW_BYTES);
        printk(KERN_ERR "\thw_misc[0]    : 0x%04x\n", wkb->hw_misc[0]);
        printk(KERN_ERR "\thw_misc[1]    : 0x%04x\n", wkb->hw_misc[1]);
        printk(KERN_ERR "\thw_misc[2]    : 0x%04x\n", wkb->hw_misc[2]);
        printk(KERN_ERR "\thw_misc[3]    : 0x%04x\n", wkb->hw_misc[3]);
    }

    printk(KERN_ERR "\n--- FRAGMEM %d bytes and FRAGIDS %d bytes: ---\n",
        WKB_FRAGMEM_BYTES, WKB_FRAGIDS_BYTES);

    for (frag_idx = 0; frag_idx < wkb->frag_num; frag_idx++) {

        printk(KERN_ERR "\tfrag[%d] : key16: " WKB_DB_KEY_FMT " len %u db_id 0x%x\n",
            frag_idx, WKB_DB_KEY_VAL(wkb->frag_key[frag_idx]),
            wkb_frag_len(wkb, frag_idx), wkb_frag_db_id(wkb, frag_idx));
        printk(KERN_ERR "\t\t  data " WKB_ADDR_FMT " db_addr " WKB_ADDR_FMT "\n",
            WKB_ADDR_VAL(wkb_frag_data(wkb, frag_idx)),
            WKB_ADDR_VAL(wkb_frag_db_addr(wkb, frag_idx)));

        // Fragment data content
        if (dump_level && (wkb_frag_data(wkb, frag_idx) != NULL)) {
            if (dump_level >= 3) {
                wkb_prhex("\t\t  frag_data", wkb_frag_data(wkb, frag_idx),
                    wkb_frag_len(wkb, frag_idx));
            } else if (dump_level == 2) {
                wkb_prhex("\tfrag_data", wkb_frag_data(wkb, frag_idx), 64);
            }
        }
    }

    printk(KERN_ERR "\n--- EXTNSW %d bytes: ---\n", WKB_EXTNSW_BYTES);
    if (dump_level >= 1) {
        wkb_prhex("extnwl", wkb->extnwl_u8, WKB_EXTNWL_BYTES);
        wkb_prhex("extnxx", wkb->extnxx_u8, WKB_EXTNXX_BYTES);
    }

    printk(KERN_ERR "\n--- EXTNLX %d bytes: ---\n", WKB_EXTNLX_BYTES);
    if (dump_level >= 1) {
        printk(KERN_ERR "\tpkt_ref       : " WKB_ADDR_FMT "\n",
            WKB_ADDR_VAL(wkb->pkt_ref.vptr));
        printk(KERN_ERR "\tpkt_mgr       : 0x%x\n", wkb->pkt_mgr);
#if !defined(BCM_WKB_LITE)
        printk(KERN_ERR "\twlFlowInf     : 0x%x\n", wkb->wl.u32);
#endif /* !BCM_WKB_LITE */
    }

} /* wkb_dump() */

EXPORT_SYMBOL(wkb_dump);
#endif /* CC_WKB_DEBUG */
