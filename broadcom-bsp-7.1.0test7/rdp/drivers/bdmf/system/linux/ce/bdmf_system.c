/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 * 
 *    Copyright (c) 2019 Broadcom 
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 */


#include <linux/version.h>
#include <linux/workqueue.h>
#include "bdmf_system.h"
#include "bdmf_system_common.h"
#include "bcm_intr.h"
#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)
#include "access_macros.h"
#include "linux/highmem.h"
#include "bcm_mm.h"
#include <rdpa_cpu_basic.h>
#endif
#include <linux/gbpm.h>
#include "bpm.h"

void rdp_recycle_buf_dummy(void *pStart);
void bdmf_sysb_fkb_recycle(FkBuff_t *fkb);
void __bdmf_sysb_buf_recycle(void *pStart);

void (*sysb_recycle_function_cb)(void *pStart) = rdp_recycle_buf_dummy;
EXPORT_SYMBOL(sysb_recycle_function_cb);


/* sanity compilation flags checks */

#if defined(CONFIG_CPU_RX_FROM_XPM) && !defined(CONFIG_BCM_BPM_SW_BACKUP) && !defined(CONFIG_BRCM_QEMU)
#error "CONFIG_CPU_RX_FROM_XPM must be defined together with CONFIG_BCM_BPM_SW_BACKUP"
#endif

void rdp_recycle_buf_dummy(void *pStart)
{
    return;
}

#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)
extern int bdmf_sg_csum(struct sk_buff *skb, runner_sg_desc_t *sg_desc_p);
extern int bdmf_sg_gso(struct sk_buff *skb, rnr_cpu_tx_func xmit_fn, pbuf_t *pbuf, const rdpa_cpu_tx_info_t *info);
#endif

/*
 * System buffer abstraction
 */

/** Recycle the FKB and associated data buffer
 * \param[in]   fkb    FKB buffer
 * \param[in]   context -unused,for future use
 */
void bdmf_sysb_fkb_recycle(FkBuff_t *fkb)
{
    __bdmf_sysb_buf_recycle(BCM_PFKBUFF_TO_PSTART(fkb));
}

/** Recycle the system buffer and associated data buffer
 * \param[in]   sysb   System buffer
 * \param[in]   context - unused,for future use
 * \param[in]   flags   - indicates what to recyle
 */
void bdmf_sysb_recycle(bdmf_sysb sysb, unsigned long context, uint32_t flags)
{
    void *pStart;

    bcm_recycle_get_buf_info((void *)sysb, flags, &pStart);

    if (likely(IS_SKBUFF_PTR(sysb) && !(flags & BCM_RECYCLE_RAW_BUF)))
    {
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
        GBPM_TRACK_SKB(PNBUFF_2_SKBUFF(sysb), GBPM_DRV_BDMF, GBPM_VAL_RECYCLE, 0);
#endif

        if (!(flags & SKB_DATA_RECYCLE))
        {
            /* Warn because only DATA recycle is supported if we are here */
            WARN_ON(1);
            return;
        }

        /* Transmit driver is not required to perform cache invalidations. */

        /* DMA-able start region need not be cacheline aligned.
         * A data buffer may only be recycled by the last referring sk_buff.
         */
        bcm_recycle_cache_invalidate_skb(PNBUFF_2_SKBUFF(sysb), pStart);
    }

    /* Hardware expects a raw pStart handle, bypass FKB conversions entirely */
    __bdmf_sysb_buf_recycle(pStart);
}

void bdmf_sysb_recycle_skb(bdmf_sysb sysb, unsigned long context, uint32_t flags)
{
    if (flags & SKB_DATA_RECYCLE) {
        bdmf_sysb_recycle(sysb, context, flags); /* BPM | FEED | kmem */
        return;
    }
#if IS_ENABLED(CONFIG_BCM_BPM)
    if (flags & SKB_RECYCLE) {
        gbpm_recycle_skb(sysb, context, flags); /* BPM */
    }
#endif
}

#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)

/* bdmf_kmap_skb_frag bdmf_kunmap_skb_frag  functions are copied
 * from linux. Here we are not using local_bh_disable/local_bh_enable
 * when HIGHMEM is enabled. This is because currently these functions
 * are called with irq's disabled (f_rdd_lock_irq), kernel will generate
 * a warning if local_bh_enable is called when irq's are disabled
 */

/*TODO: optimize bdmf_kmap_skb_frag bdmf_kunmap_skb_frag */

/** map a page to virtual address
 * \param[in]   skb_frag_t
 * return : virtual address
 */
void *bdmf_kmap_skb_frag(const skb_frag_t *frag)
{
#ifdef CONFIG_HIGHMEM
    BUG_ON(in_hardirq());

    //local_bh_disable();
#endif
    return kmap_atomic(skb_frag_page(frag));
}

/** Free virtual address mapping
 * \param[in]   vaddr virtual address
 */
void bdmf_kunmap_skb_frag(void *vaddr)
{
    kunmap_atomic(vaddr);
#ifdef CONFIG_HIGHMEM
    //local_bh_enable();
#endif
}
#endif /* BCM_PKTRUNNER_GSO || RUNNER_FRAG_GATHER */


/*
 * CONFIG_RUNNER_CPU_TX_FRAG_GATHER enables Runner support for SKB frag data
 * Enabled for Runner Gen6: 63146, 6813, etc 
 */
#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)

#if defined(CC_CONFIG_BCM_SG_FRAG_GATHER_DEBUG)
static int bdmf_sg_desc_dump_enabled = 0;

#define __debug(fmt, arg...)                    \
        if(bdmf_sg_desc_dump_enabled)           \
            printk(fmt, ##arg)
#else
#define __debug(fmt, arg...)
#endif

static DEFINE_BDMF_FASTLOCK(bdmf_runner_sg_desc_pool_lock);

#define BDMF_RUNNER_SG_POOL_LOCK()    bdmf_fastlock_lock(&bdmf_runner_sg_desc_pool_lock)
#define BDMF_RUNNER_SG_POOL_UNLOCK()  bdmf_fastlock_unlock(&bdmf_runner_sg_desc_pool_lock)

runner_sg_desc_t *runner_sg_desc_pool=NULL;
uint8_t *runner_sg_hdr_pool=NULL;

/** Recycle a SG Descriptor
 * \param[in]   sg_desc_p   pointer to SG Descriptor
 */
void bdmf_runner_sg_desc_free(runner_sg_desc_t *sg_desc_p)
{
    if(sg_desc_p)
    {
	sg_desc_p->len = 0;
	sg_desc_p->word1 = 0;
	sg_desc_p->word0 = 0;
        cache_flush_len(sg_desc_p, 8);
    }
}

/** Allocate a SG Descriptor
 * \returns pointer to allocated SG Descriptor
 */
runner_sg_desc_t *bdmf_runner_sg_desc_alloc(void)
{
    static int alloc_index = 0;
    int i=0;
    runner_sg_desc_t *sg_desc_p;

    BDMF_RUNNER_SG_POOL_LOCK();

    while(i < RUNNER_MAX_SG_DESC)
    {
        if(alloc_index == RUNNER_MAX_SG_DESC)
            alloc_index = 0;

        sg_desc_p = &runner_sg_desc_pool[alloc_index];
        cache_invalidate_len(sg_desc_p, 8);
        
        if(!sg_desc_p->is_allocated)
        {
            /* link sg_desc with header buffer */
            /* header buffer grows upwards with packet L4/L3/L2 hdr push operation */
            sg_desc_p->gso_template_hdr = (uint8_t *)(runner_sg_hdr_pool + (alloc_index + 1) * RUNNER_SG_HDR_SIZE);

            sg_desc_p->is_allocated = 1;
            alloc_index++;
            BDMF_RUNNER_SG_POOL_UNLOCK();
            return sg_desc_p;
        }
        alloc_index++;
        i++;
    }
    BDMF_RUNNER_SG_POOL_UNLOCK();
    return NULL;
}


/** Check SG Descriptor pool
 * \returns Num_of_free SG descriptors
 */
int bdmf_runner_check_sg_desc_pool(void)
{
    int cnt=0, i;
    runner_sg_desc_t *sg_desc_p;

    for(i = 0; i < RUNNER_MAX_SG_DESC; i++)
    {
        sg_desc_p = &runner_sg_desc_pool[i];
        cache_invalidate_len(sg_desc_p, 32);
        
        if(!sg_desc_p->is_allocated)
            cnt += 1;
    }

    return cnt;
}
EXPORT_SYMBOL(bdmf_runner_check_sg_desc_pool);

/** Create a pool of SG Descriptors
 * \param[in]   num_desc  number of descriptors to be created
 * \returns 0=Success -1=failure
 */
int bdmf_sg_desc_pool_create( uint32_t num_desc)
{
    uint32_t mem_size = num_desc * sizeof(runner_sg_desc_t);
    uint32_t hdr_mem_size = num_desc * RUNNER_SG_HDR_SIZE;

    runner_sg_desc_pool = CACHED_MALLOC(mem_size);
    if(!runner_sg_desc_pool)
    {
        printk(KERN_ERR "###### ERROR:Failed to allocate runner_sg_desc_pool\n");
        return -1;
    }
    memset(runner_sg_desc_pool, 0, mem_size);
    cache_flush_len(runner_sg_desc_pool,  mem_size);

    runner_sg_hdr_pool = CACHED_MALLOC(hdr_mem_size);
    if(!runner_sg_hdr_pool)
    {
        printk(KERN_ERR "###### ERROR:Failed to allocate runner_sg_header_pool\n");
        return -1;
    }
    memset(runner_sg_hdr_pool, 0, hdr_mem_size);
    cache_flush_len(runner_sg_hdr_pool,  hdr_mem_size);

    printk("\n\n\n\n++++Runner sg_desc_pool and sg_header_pool created successfully !!!!!!!!!!!!!!!!\n");
    printk("SG descriptor Num_of_entries %u, sz_of_entry %u, mem_size %u, addr 0x%px\n", 
            num_desc, (uint32_t)sizeof(runner_sg_desc_t), mem_size, runner_sg_desc_pool);
    printk("SG header pool Num_of_entries %u, sz_of_entry %u, mem_size %u, addr 0x%px\n", 
            num_desc, RUNNER_SG_HDR_SIZE, hdr_mem_size, runner_sg_hdr_pool);
#if defined(CC_CONFIG_BCM_SG_FRAG_GATHER_DEBUG)
    printk("&bdmf_sg_desc_dump_enabled=%px bdmf_sg_desc_dump_enabled=%d\n\n\n\n\n",
            &bdmf_sg_desc_dump_enabled, bdmf_sg_desc_dump_enabled);
#endif

    return 0;
}
EXPORT_SYMBOL(bdmf_sg_desc_pool_create);

/** Free a pool of SG Descriptors
 */
void bdmf_sg_desc_pool_destroy(void)
{
    CACHED_FREE(runner_sg_desc_pool);
}
EXPORT_SYMBOL(bdmf_sg_desc_pool_destroy);

/** Checks if a packet needs SG processing and convert skb to SG Descriptor
 * \param[in]   sg_descriptor pointer
 * \param[in]   xmit_fn, pbuf, cpu_tx_info, passed from rdpa_cpu driver
 * \returns rc
 */
inline int bdmf_sg_send_desc(runner_sg_desc_t *sg_desc_p, rnr_cpu_tx_func xmit_fn, pbuf_t *pbuf, const void *info)
{
    int rc;

    pbuf->data = sg_desc_p;
    /* use special/impossible pkt_length as SG_DESC marker */
    pbuf->length = CPU_TX_SG_PACKET_TYPE_LEN;

    rc = xmit_fn(pbuf, (const rdpa_cpu_tx_info_t *)info);
    if (rc)
    {
        __debug("%s: xmit_fn rc %d\n", __func__, rc);
        /* free SG_DESC as xmit fails */
        bdmf_runner_sg_desc_free(sg_desc_p);
    }
    return rc;
}

/** Checks if a packet needs SG processing and convert skb to SG Descriptor
 * \param[in]   sysb  system buffer
 * \param[out]  is_sg_pkt_p indicates to caller if sysb is a SG packet
 * \returns for Non-SG: sysb->data SG: SG Desciptor or NULL
 */
#if 0
static void __dump_packet(uint8_t *packet_p, uint32_t length)
{
    if(1)
    {
        int i;

        printk("addr 0x%p, length %u\n", packet_p, length);

        printk(KERN_CONT "%04X : ", 0);

        for(i = 0; i < length; ++i)
        {
            if((i != 0) && ((i % 16) == 0))
            {
                printk(KERN_CONT "\n%04X : ", i);
            }
            printk(KERN_CONT "%02X ", *(packet_p + i));
        }

        printk("\n");
    }
}
#endif
void *bdmf_sysb_data_to_sgdesc(const bdmf_sysb sysb, uint32_t *is_sg_pkt_p, rnr_cpu_tx_func xmit_fn, pbuf_t *pbuf, const void *info, uint8_t recycle_bit)
{
    struct sk_buff *skb = PNBUFF_2_SKBUFF(sysb);
    uint32_t linear_len, total_frag_len;
    uint16_t nr_frags, i, data_frag_offset;
    runner_sg_desc_t *sg_desc_p;
    skb_frag_t *frag;
    uint8_t *vaddr;
    static uint32_t cnt_fail_alloc_sg = 0;
    int rc;
    unsigned int bv_len=0, bv_offset=0;
    
    if (skb_is_gso(skb) ||
        ( ((skb->ip_summed == CHECKSUM_PARTIAL)) && skb_is_nonlinear(skb) ))
    {
        /* GSO */
        rc = bdmf_sg_gso(skb, xmit_fn, pbuf, info);
        if (!rc)
        {
            *is_sg_pkt_p = 1;
        }
        else if (!skb_is_gso(skb)) /* send anyway with SW checksum */
        {
            *is_sg_pkt_p = 0;
            skb_checksum_help(skb);

            return skb->data;
        }   

        /* GSO segment completed in function call and no more process needed */
        return NULL;
    }

    /* single packet csum offload, csum_partial, including tcp and udp, has no frag data */
    else if ((skb->ip_summed == CHECKSUM_PARTIAL) && (!skb_is_nonlinear(skb)))
    {
        sg_desc_p = bdmf_runner_sg_desc_alloc();
        if (!sg_desc_p)
        {
            printk("%s: ERROR: failed to allocate sg_desc_p cnt %d\n",__FUNCTION__, cnt_fail_alloc_sg++);
            return NULL;
        }

        if (bdmf_sg_csum(skb, sg_desc_p) != 0)
        {
            goto done_exit;
        }
#if !defined(CONFIG_BCM_CACHE_COHERENCY)
        WMB();
#endif
        cache_flush_len(sg_desc_p, sizeof(runner_sg_desc_t));
        
        /* xmit packet */
        pbuf->is_sg_desc = 1;
        pbuf->do_not_recycle = recycle_bit;
        rc = bdmf_sg_send_desc(sg_desc_p, xmit_fn, pbuf, info);
        if (!rc)
            *is_sg_pkt_p = 1;

        return NULL;
    }

    /* Forwarding packet, Scatter-Gather frag data only, checksum is completed */
    else if ((skb->ip_summed != CHECKSUM_PARTIAL) && (skb_is_nonlinear(skb)))
    {
        __debug("%s: SG pkt, skb->nr_frag %d\n", __FUNCTION__, skb_shinfo(skb)->nr_frags);
        __debug("skb->ip_summed = %d\n", skb->ip_summed);

        /* Determine if there is a linear data in skb->data by comparing
         * packet total length and packet data length.
         * If so, we need to increase the number of fragment by 1, and the first
         * sg fragment should contain the data from skb->data.
         * Note: 5G/LTE doesn't have linear data */
        linear_len = skb->len - skb->data_len;
        if (linear_len)
        {
            /* count skb linear data */
            data_frag_offset = 1;
            nr_frags = skb_shinfo(skb)->nr_frags + 1;
        }
        else
        {
            data_frag_offset = 0;
            nr_frags = skb_shinfo(skb)->nr_frags;
        }

        if (nr_frags > RUNNER_MAX_SG_FRAGS)
        {
            printk("%s: ERROR: skb->nr_frags %d exceed max_sg_array %d\n",__FUNCTION__, nr_frags, RUNNER_MAX_SG_FRAGS);
            return NULL;
        }

        sg_desc_p = bdmf_runner_sg_desc_alloc();
        if (!sg_desc_p)
        {
            printk("%s: ERROR: failed to allocate sg_desc_p cnt %d\n",__FUNCTION__, cnt_fail_alloc_sg++);
            return NULL;
        }

        /* linear data in first fragment */
        if (linear_len)
        {
            sg_desc_p->frag_data[0] = __swap4bytes64(VIRT_TO_PHYS(skb->data));
            sg_desc_p->frag_len[0]  = swap2bytes(linear_len);
#if !defined(CONFIG_BCM_CACHE_COHERENCY)
            WMB();
            cache_flush_len(skb->data, linear_len);
#endif
        }
        
        total_frag_len = 0;

        /* frag data next */
        for (i = 0; i < skb_shinfo(skb)->nr_frags; i++ )
        {
            frag = &skb_shinfo(skb)->frags[i];
            vaddr = bdmf_kmap_skb_frag(frag);
#if  (LINUX_VERSION_CODE >= KERNEL_VERSION(6,16,0))
            bv_len = frag->len;
            bv_offset = frag->offset;
#else
            bv_len = frag->bv_len;
            bv_offset = frag->bv_offset;
#endif
#if !defined(CONFIG_BCM_CACHE_COHERENCY)
            WMB();
#endif
            cache_flush_len((vaddr + bv_offset), bv_len);
            sg_desc_p->frag_data[i + data_frag_offset]= __swap4bytes64(VIRT_TO_PHYS(vaddr + bv_offset));
            sg_desc_p->frag_len[i + data_frag_offset] = swap2bytes((uint16_t)(bv_len));
            total_frag_len += bv_len;
            bdmf_kunmap_skb_frag(vaddr);
        }
                    
        sg_desc_p->total_len = swap2bytes(skb->len);
        sg_desc_p->nr_frags = nr_frags;
#if !defined(CONFIG_BCM_CACHE_COHERENCY)
        WMB();
#endif
        cache_flush_len(sg_desc_p, sizeof(runner_sg_desc_t));

        __debug("sg_desc: total_len %d, sg_frag %d, is_allocated %d\n", 
                swap2bytes(sg_desc_p->total_len), sg_desc_p->nr_frags, sg_desc_p->is_allocated);
        
        /* xmit packet */
        pbuf->is_sg_desc = 1;
        pbuf->do_not_recycle = recycle_bit;
        rc = bdmf_sg_send_desc(sg_desc_p, xmit_fn, pbuf, info);
        if (!rc)
            *is_sg_pkt_p = 1;

        return NULL;
    }

done_exit:

    /* rest of SKB type, or non-TCP/UDP packet type */
    *is_sg_pkt_p = 0;
    return skb->data;
}
EXPORT_SYMBOL(bdmf_sysb_data_to_sgdesc);
#endif

/** Add data to sysb
 *
 * The function will is similar to skb_put()
 *
 * \param[in]   sysb        System buffer
 * \param[in]   bytes       Bytes to add
 * \returns added block pointer
 */
static inline void *bdmf_sysb_put(const bdmf_sysb sysb, uint32_t bytes)
{
    return nbuff_put((struct sk_buff *)sysb, bytes);
}

int bdmf_int_connect(int irq, int cpu, int flags,
    int (*isr)(int irq, void *priv), const char *name, void *priv)
{
    char irq_name[32];
    int rc;
    /* Supposingly should work for all BCM platforms.
     * If it is not the case - mode ifdefs can be added later.
     * We might also switch to
     * BcmHalMapInterruptEx in order to handle affinity.
     */

    if (name != NULL && name[0] != '\0')
    {
        bdmf_strscpy(irq_name, "bdmf_", 6);
        strncat(irq_name, name, sizeof(irq_name)-6);
        irq_name[sizeof(irq_name)-1] = '\0';
    }
    else
    {
        bdmf_strscpy(irq_name, "bdmf_irq", 9);
    }

    rc = BcmHalMapInterrupt((FN_HANDLER)isr, irq_name, (void *)priv, irq);
    return rc ? BDMF_ERR_INTERNAL : 0;
}

/* Structure for deferred IRQ cleanup */
struct bdmf_irq_cleanup_work {
    struct work_struct work;
    unsigned int irq;
    void *priv;
};

/* Deferred IRQ cleanup work handler */
static void bdmf_irq_cleanup_work_handler(struct work_struct *work)
{
    struct bdmf_irq_cleanup_work *cleanup_work = container_of(work, struct bdmf_irq_cleanup_work, work);

    /* Now in safe process context - can call free_irq */
    BcmHalMapInterruptFree(cleanup_work->priv, cleanup_work->irq);
    kfree(cleanup_work);
}

/** Disconnect system interrupt
 * \param[in]   irq     IRQ number
 * \param[in]   priv    Private cookie passed in bdmf_int_connect()
 * \returns 0=OK, <0- error
 */
void bdmf_int_disconnect(int irq, void *priv)
{
    /* Check if we're in interrupt context or holding spinlocks */
    if (in_interrupt() || in_atomic()) {
        struct bdmf_irq_cleanup_work *cleanup_work;

        /* Disable the IRQ immediately to prevent further interrupts */
        disable_irq_nosync(irq);

        /* Allocate work structure */
        cleanup_work = kmalloc(sizeof(*cleanup_work), GFP_ATOMIC);
        if (!cleanup_work) {
            printk(KERN_ERR "bdmf_int_disconnect: Failed to allocate work for IRQ %d\n", irq);
            /* Try to enable IRQ back since we couldn't schedule cleanup */
            enable_irq(irq);
            return;
        }

        /* Initialize and queue the work to system workqueue */
        INIT_WORK(&cleanup_work->work, bdmf_irq_cleanup_work_handler);
        cleanup_work->irq = irq;
        cleanup_work->priv = priv;
        schedule_work(&cleanup_work->work);
    } else {
        /* Safe to call directly */
        BcmHalMapInterruptFree(priv, irq);
    }
}

EXPORT_SYMBOL(bdmf_sysb_fkb_recycle);
bcm_recycle_key_t g_bdmf_sysb_recycle_key = BCM_NULL_RECYCLE_KEY;
EXPORT_SYMBOL(g_bdmf_sysb_recycle_key);

bcm_recycle_key_t g_bdmf_sysb_recycle_skb_key = BCM_NULL_RECYCLE_KEY;
EXPORT_SYMBOL(g_bdmf_sysb_recycle_skb_key);

extern int bdmf_sysb_recycle_init(void);

int bdmf_sysb_recycle_init(void)
{
    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, bdmf_sysb_recycle, &g_bdmf_sysb_recycle_key);
    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, bdmf_sysb_recycle_skb, &g_bdmf_sysb_recycle_skb_key);
    return 0;
}

EXPORT_SYMBOL(bdmf_sysb_recycle);
EXPORT_SYMBOL(bdmf_sysb_recycle_skb);
EXPORT_SYMBOL(bdmf_int_connect);
EXPORT_SYMBOL(bdmf_int_disconnect);
