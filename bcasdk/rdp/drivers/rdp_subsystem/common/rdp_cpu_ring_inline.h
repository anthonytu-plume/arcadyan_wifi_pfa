/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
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
*/


#ifndef _RDP_CPU_RING_INLINE_H_
#define _RDP_CPU_RING_INLINE_H_

#include "rdp_cpu_ring.h"
extern ring_descriptor_t host_ring[D_NUM_OF_RING_DESCRIPTORS];


#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
extern void rdpa_feed_ring_refill_kick(void);
extern int refill_every;
#endif

#ifdef CONFIG_CPU_RX_FROM_XPM
#include "rdp_drv_xpm.h"
void rdp_buffer_recycle_non_feed(uint32_t token_id);
#else
#include "rdp_cpu_feed_ring.h"
extern bdmf_fastlock feed_ring_lock;
#endif

#include "rdd_data_structures_auto.h"
typedef CPU_RECYCLE_DESCRIPTOR_STRUCT CPU_RECYCLE_DESCRIPTOR;

#define RING_SHADOW_RD_IDX_SIZE    32

static inline void __set_info_features_flags(rdpa_cpu_rx_info_t *info, CPU_RX_DESCRIPTOR_STRUCT *rx_desc)
{
#if defined(CONFIG_RUNNER_CSO)
    info->rx_csum_verified = rx_desc->is_chksum_verified;
#endif
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* RX */
    info->gdx_pd_data = rx_desc->gdx_pd_data;
#endif
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    info->spu_session_id = rx_desc->spu_session_id;
    info->spu_mark = rx_desc->spu_mark;
#endif
}

static inline int rdp_cpu_get_read_idx(uint32_t ring_id, rdpa_ring_type_t ring_type, uint16_t *read_idx)
{
    int rc = BDMF_ERR_OK;

    if ((ring_type == rdpa_ring_data) || (ring_type == rdpa_ring_cpu_tx))
    {
        rc = rdd_cpu_get_read_idx(ring_id, ring_type, read_idx);
    }
    else /* rdpa_ring_recycle or  rdpa_ring_feed */
    {
        *read_idx = swap2bytes(*host_ring[ring_id].read_idx);
    }

    return rc;
}

static inline uint32_t __is_type_feed_ring(rdpa_ring_type_t ring_type)
{
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    return (ring_type == rdpa_ring_feed);
#else
    return 0;
#endif
}

static inline int rdp_cpu_get_write_idx(uint32_t ring_id, rdpa_ring_type_t ring_type, uint16_t *write_idx)
{
    int rc = BDMF_ERR_OK;

    if (ring_type == rdpa_ring_recycle)
    {
        *write_idx = swap2bytes(*host_ring[ring_id].write_idx);
    }
    else  /* ring_type = rdpa_ring_data or rdpa_ring_feed or rdpa_ring_cpu_tx*/
        rc = rdd_cpu_get_write_idx(ring_id, ring_type, write_idx);

    return rc;
}

static inline int rdp_cpu_inc_read_idx(uint32_t ring_id, rdpa_ring_type_t ring_type, uint16_t delta)
{
    uint16_t new_read_idx;

    if (!delta)
        return BDMF_ERR_OK;
    /* TODO: what happened with multi cpu access if barier or cache invalidate is needed? */

    if ((ring_type == rdpa_ring_recycle) || __is_type_feed_ring(ring_type))
    {
        ring_descriptor_t *ring_descr = &host_ring[ring_id];
        new_read_idx = (swap2bytes(*ring_descr->read_idx) + delta) % ring_descr->num_of_entries;
        new_read_idx = swap2bytes(new_read_idx);
        DMA_WMB();
        *ring_descr->read_idx = new_read_idx;
    }
    else if (ring_type == rdpa_ring_cpu_tx)
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }
    else
    {
        /* ring_type = rdpa_ring_data */
        return rdd_cpu_inc_read_idx(ring_id, ring_type, delta);
    }
    return BDMF_ERR_OK;
}

static inline void rdp_cpu_ring_desc_read_idx_sync(ring_descriptor_t *ring_descr)
{
    uint16_t new_read_idx;

    if ((ring_descr->type == rdpa_ring_recycle) || __is_type_feed_ring(ring_descr->type))
    {
        new_read_idx = swap2bytes(*ring_descr->read_idx) + ring_descr->accum_inc;
        if (unlikely(new_read_idx >= ring_descr->num_of_entries))
            new_read_idx -= ring_descr->num_of_entries;
        new_read_idx = swap2bytes(new_read_idx);
        DMA_WMB();
        *ring_descr->read_idx = new_read_idx;
    }
    else if (ring_descr->type == rdpa_ring_cpu_tx)
    {
        return;
    }
    else
    {
        /* ring_type = rdpa_ring_data */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(ring_descr->shadow_read_idx,
            RDD_CPU_RING_DESCRIPTORS_TABLE_ADDRESS_ARR, ring_descr->ring_id);
    }

    ring_descr->accum_inc = 0;
}

static inline int _ReadPacketFromRing(ring_descriptor_t *ring_descr, rdpa_cpu_rx_info_t *info)
{
    volatile CPU_RX_DESCRIPTOR_STRUCT *cpu_rx_descr;
    CPU_RX_DESCRIPTOR_STRUCT rx_desc;
    uint32_t ring_id = ring_descr->ring_id;
    uint16_t read_idx = ring_descr->shadow_read_idx;
#ifdef CONFIG_BCM_QEMU_SIM
    uint16_t orig_read_idx = read_idx;
#endif
    uintptr_t phys_ptr;

    if (ring_descr->shadow_write_idx == read_idx)
    {
        rdp_cpu_get_write_idx(ring_id, ring_descr->type, &ring_descr->shadow_write_idx);
        if (ring_descr->shadow_write_idx == read_idx)
        {
            /* update read */
            rdp_cpu_ring_desc_read_idx_sync(ring_descr);
            return BDMF_ERR_NO_MORE;
        }
        /* The producer writes the descriptor to DDR before publishing the write index, so the
         * descriptor read below must be ordered after the write index read above. read_idx comes
         * from shadow_read_idx and carries no address dependency on the index just fetched, so the
         * ordering has to be explicit - otherwise the entry may be loaded before the index that
         * authorizes it and we consume what the previous lap of the ring left in that slot, whose
         * buffer has already been handed back. One barrier per refresh covers every entry that
         * refresh exposed; same pairing as rdp_cpu_ring_recycle_free_host_buf(), and the read side
         * of the DMA_WMB() used when publishing the read index. */
        DMA_RMB();
    }

    cpu_rx_descr = &((CPU_RX_DESCRIPTOR_STRUCT *)ring_descr->base)[read_idx];
    swap_4_words((uint32_t *)(cpu_rx_descr->word_32), rx_desc.word_32);

    /* All data copied from ring increment read idx */
    ring_descr->shadow_read_idx = (++read_idx) & (ring_descr->num_of_entries - 1);

    if (++ring_descr->accum_inc >= RING_SHADOW_RD_IDX_SIZE)
    {
        rdp_cpu_ring_desc_read_idx_sync(ring_descr);
    }

    info->data_offset = rx_desc.data_offset;
    info->iq_prio = rx_desc.priority;
    info->size = rx_desc.plen;

#ifdef CONFIG_CPU_RX_FROM_XPM
    if (!rx_desc.abs) /* Packet arrived from FPM */
    {
        info->data_offset = info->data_offset - BCM_PKT_PYLD_OFFSET;
        info->data = drv_xpm_buffer_id_to_virt(rx_desc.fpm_idx);

#ifdef CONFIG_BCM_QEMU_SIM
        /* Safety net: drv_xpm_buffer_id_to_virt() only masks the token with
         * FPM_INDEX_MASK (sized for the architectural maximum token space)
         * and never checks it against xpm_common_cfg.num_of_token, the
         * number of tokens actually backed by memory. An out-of-range token
         * converts to an address beyond xpm_common_cfg.virt_end -- ordinary
         * kernel RAM outside the FPM pool -- which the caller then writes a
         * packet/FkBuff header into, silently corrupting whatever lives
         * there. Root cause was the FPM pool being sized for half the
         * token space the driver believed it had (see
         * 968880QEMU_SA.dts and 96837QEMU_SA.dts, dt_reserved_bufmem); fixed
         * by sizing the pool for the full token count. The token reduction
         * that would otherwise clamp the FPM to the backed range is compiled
         * out under CONFIG_BRCM_QEMU, so the pool must cover
         * fpm_buf_size * TOTAL_FPM_TOKENS. This check should no longer
         * trigger -- if it does, that sizing invariant has broken again. The
         * read index was already advanced above, so returning here just drops
         * this one descriptor. */
        if (unlikely(!drv_xpm_is_valid(info->data)))
        {
            printk_ratelimited(KERN_ERR "rdp_cpu_ring: FPM token out of range -- dropping packet: "
                   "ring_id=%u read_idx=%u fpm_idx=%u (num_of_token=%u) fpm_pool=%u "
                   "virt=%px pool=[%px..%px] size=%u\n",
                   ring_id, (unsigned)orig_read_idx, (unsigned)rx_desc.fpm_idx,
                   xpm_common_cfg.num_of_token, (unsigned)rx_desc.fpm_pool,
                   info->data, xpm_common_cfg.virt_base, xpm_common_cfg.virt_end,
                   info->size);
            return BDMF_ERR_NO_MORE;
        }
#endif

#if !defined(RDP_SIM) && defined(CONFIG_BCM_FPM_COHERENCY_EXCLUDE)
        bdmf_fpm_dcache_inv((unsigned long)info->data,
            xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[rx_desc.fpm_pool]);
#else
        bdmf_dcache_inv((unsigned long)((uint8_t *)info->data),
            xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[rx_desc.fpm_pool]);
#endif
        info->data = BCM_PSTART_TO_PDATA(info->data);
    }
    else
#endif
    {
        SET_ADDR_HIGH_LOW(rx_desc.host_buffer_data_ptr_hi, rx_desc.host_buffer_data_ptr_low,
            phys_ptr);

        info->data = RDD_PHYS_TO_VIRT(phys_ptr);

        bdmf_dcache_inv((unsigned long)((uint8_t *)info->data), info->size + info->data_offset);
    }


#if !defined(RDP_SIM)
    /* Prefetch for read packet header for flowcache parsing*/
    prefetch(info->data);

    /* Prefetch for write the fkb header*/
    prefetchw(BCM_PDATA_TO_PFKBUFF(info->data));
#endif

    /* The place of data_ofset is the same in all structures in this union we could use any.*/

    info->color = rx_desc.color;
    info->vport = rx_desc.vport;

    if (rx_desc.vport >= RDD_CPU_VPORT_FIRST && rx_desc.vport <= RDD_CPU_VPORT_LAST)
        info->dest_ssid = rx_desc.ssid;
    else

#if defined(RDP_UFC)
    if (!rx_desc.is_emac)
#else
    if (!rx_desc.is_src_lan)
#endif
    {
        info->reason_data = rx_desc.wan_flow_id;
    }
    info->reason = (rdpa_cpu_reason)rx_desc.reason;
    if (unlikely(info->reason == rdpa_cpu_rx_reason_omci))
    {
        info->omci_encrypted_key_index = rx_desc.omci_enc_key_index;
    }

    info->is_ucast = rx_desc.is_ucast;
    info->is_exception = rx_desc.is_exception;
    info->mcast_tx_prio = rx_desc.mcast_tx_prio;
    info->wlan_pkt_tlm = rx_desc.wlan_pkt_tlm;

    __set_info_features_flags(info, &rx_desc);

    info->wl_metadata = rx_desc.word_32[CPU_RX_DESCRIPTOR_CPU_RX_METADATA_UNION_WORD_OFFSET]; /* wl_metada use whole word 3 */

#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
    {
        /*
         * We worry about the number of packets getting into the host from the feed ring.
         * Therefore the fact that the packets are being read into a different RX rings
         * doesn't bother us.
         *
         * total_packets_read counts the number of packets received across all data rings.
         */
        static int total_packets_read;

        total_packets_read++;
        if (refill_every && (total_packets_read & (refill_every - 1)) == 0)
            rdpa_feed_ring_refill_kick();
    }
#endif
    return 0;
}

static inline int rdp_cpu_ring_buffers_free(ring_descriptor_t *ring_descr)
{
    uint32_t ring_id = ring_descr->ring_id;
    ring_descr->shadow_read_idx = 0;
    ring_descr->shadow_write_idx = 0;

    RMB();
    if (ring_descr->type == rdpa_ring_data)
    {
        uint16_t read_idx = 0;
        uint16_t write_idx = 0;
        volatile CPU_RX_DESCRIPTOR_STRUCT *cpu_rx_descr_itter;
        CPU_RX_DESCRIPTOR_STRUCT rx_desc;

        rdp_cpu_get_write_idx(ring_id, ring_descr->type, &write_idx);
        rdp_cpu_get_read_idx(ring_id, ring_descr->type, &read_idx);
        while (read_idx != write_idx)
        {
            cpu_rx_descr_itter = &((volatile CPU_RX_DESCRIPTOR_STRUCT *)ring_descr->base)[read_idx];
            rx_desc.dword_64[0] = swap4bytes64(cpu_rx_descr_itter->dword_64[0]);

            cpu_rx_descr_itter->word_32[0] = 0;
            cpu_rx_descr_itter->word_32[1] = 0;
            cpu_rx_descr_itter->word_32[2] = 0;
            cpu_rx_descr_itter->word_32[3] = 0;

            if (rx_desc.abs)
            {
                uintptr_t phys_addr;

                SET_ADDR_HIGH_LOW(rx_desc.host_buffer_data_ptr_hi, rx_desc.host_buffer_data_ptr_low,
                    phys_addr);

                if (phys_addr)
                    ring_descr->databuf_free((void *)RDD_PHYS_TO_VIRT(phys_addr), 0, ring_descr);
            }

            rdp_cpu_inc_read_idx(ring_id, ring_descr->type, 1);

            rdp_cpu_get_read_idx(ring_id, ring_descr->type, &read_idx);
        }
    }
    else if (ring_descr->type == rdpa_ring_recycle)
    {
        volatile CPU_RECYCLE_DESCRIPTOR *cpu_recycl_descr_itter;
        uint32_t i;

        for (cpu_recycl_descr_itter = (volatile CPU_RECYCLE_DESCRIPTOR *)ring_descr->base, i = 0;
            i < ring_descr->num_of_entries; cpu_recycl_descr_itter++, i++)
        {
            cpu_recycl_descr_itter->word_32[0] = 0;
            cpu_recycl_descr_itter->word_32[1] = 0;
        }
    }
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    else if (ring_descr->type == rdpa_ring_feed)
    {
        volatile CPU_FEED_DESCRIPTOR_STRUCT *cpu_feed_descr_itter;
        CPU_FEED_DESCRIPTOR_STRUCT feed_desc;
        uint32_t i;

        for (cpu_feed_descr_itter = (volatile CPU_FEED_DESCRIPTOR_STRUCT *)ring_descr->base, i = 0;
            i < ring_descr->num_of_entries; cpu_feed_descr_itter++, i++)
        {
            feed_desc.word_32[0] = swap4bytes(cpu_feed_descr_itter->word_32[0]);
            feed_desc.word_32[1] = swap4bytes(cpu_feed_descr_itter->word_32[1]);

            cpu_feed_descr_itter->word_32[0] = 0;
            cpu_feed_descr_itter->word_32[1] = 0;

            if (feed_desc.type)
            {
                uintptr_t phys_addr;

                SET_ADDR_HIGH_LOW(feed_desc.ptr_hi, feed_desc.ptr_low,
                    phys_addr);

                if (phys_addr)
                    ring_descr->databuf_free((void *)RDD_PHYS_TO_VIRT(phys_addr), 0, ring_descr);
            }
        }
    }
#endif
    else /* ring_descr->type == rdpa_ring_cpu_tx */
    {
        /* This function can be invoked if upper level management deletes a ring (e.g. resize/reconfigure), */
        /* or perfors a flush of the ring. In both cases, the upper layer should first:                     */
        /*  1. stop transmit packets                                                                        */
        /*  2. call to API rdpa_cpu_tx_disable to stop CPU_TX                                               */
        /* Upon assumption above, if all the packets that were already pushed to the ring and are candidates */
        /* for transmit, were not processed by the Runner, we return BDMF_ERR_MORE to indicate the upper layer that */
        /* the call should be invoked again. This would be a rare situation, as we expect the Runner to process the ring fast. */

        if (ring_descr->read_idx != ring_descr->write_idx)
        {
            return BDMF_ERR_MORE;
        }

        memset(ring_descr->base, 0, ring_descr->num_of_entries * ring_descr->size_of_entry);
    }
    WMB();

    return 0;
}

static inline int rdp_cpu_ring_buffers_init(ring_descriptor_t *ring_descr, uint32_t ring_id)
{
    ring_descr->shadow_read_idx = 0;
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    if (ring_descr->type == rdpa_ring_feed)
    {
        uint32_t i;
        volatile CPU_FEED_DESCRIPTOR_STRUCT *cpu_feed_descr_itter;
        void *data_ptr;
        CPU_FEED_DESCRIPTOR_STRUCT feed_descr;

        bdmf_fastlock_init(&feed_ring_lock);

        for (cpu_feed_descr_itter = (volatile CPU_FEED_DESCRIPTOR_STRUCT *)ring_descr->base, i = 0;
            i < ring_descr->num_of_entries - 1; cpu_feed_descr_itter++, i++)
        {
            feed_descr.word_32[0] = feed_descr.word_32[1] = 0;

            /*allocate actual packet in DDR*/
            data_ptr = ring_descr->databuf_alloc(ring_descr);

            if (data_ptr)
            {
                __rdp_prepare_feed_desc(data_ptr, &feed_descr, (CPU_FEED_DESCRIPTOR_STRUCT *)cpu_feed_descr_itter);
            }
            else
            {

                bdmf_trace("failed to allocate packet map entry=%d\n", i);

                rdp_cpu_ring_delete_ring(ring_id);
                return -1;
            }
        }

        ring_descr->shadow_write_idx = ring_descr->num_of_entries - 1;
    }
    else /* for (ring_descr->type == rdpa_ring_cpu_tx, rdpa_ring_recycle, rdpa_ring_data) */
#endif
    {
        memset(ring_descr->base, 0, ring_descr->num_of_entries * ring_descr->size_of_entry);
        ring_descr->shadow_write_idx = 0;
        WMB();
    }

    return 0;
}

#endif /* _RDP_CPU_RING_INLINE_H_ */
