/*
* <:copyright-BRCM:2023:proprietary:standard
* 
*    Copyright (c) 2023 Broadcom 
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

/*
*******************************************************************************
*
* File Name  : crossbow_dhd_driver.c
*
* Description: Crossbow DHD Driver
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/bcm_log.h>
#include <linux/bcm_skb_defines.h>
#include "bcm_pkt_lengths.h"

#include "crossbow_driver.h"
// FIXME
//#include "crossbow_telemetry.h"
#include "crossbow_rsb.h"
#include "crossbow_natc.h"
// FIXME
//#include "archer_score.h"
#include "crossbow_socket.h"

#include "crossbow_dhd.h"

//#define CC_CROSSBOW_DHD_DEBUG

#define LLCSNAP_HEADER_LENGTH  8

#if defined(CC_CROSSBOW_DHD_DEBUG)
static uint32_t crossbow_dhd_debug_g = 64;

#define crossbow_dhd_debug(fmt, arg...)                 \
    if(crossbow_dhd_debug_g) bcm_print(fmt "\n", ##arg)

static inline void crossbow_dhd_packet_dump(void *packet_p, int packet_length)
{
    if(crossbow_dhd_debug_g)
    {
        crossbow_dhd_debug_g--;

        crossbow_driver_packet_dump(packet_p, packet_length);
    }
}
#else
#define crossbow_dhd_debug(fmt, arg...)
#define crossbow_dhd_packet_dump(_packet_p, _packet_length)
#endif

#define CROSSBOW_DHD_COALESCING_THRESHOLD     64
#define CROSSBOW_DHD_COALESCING_TIMEOUT_USEC  800 // 1Gbps, 1514B Packets

static spinlock_t crossbow_dhd_complete_lock_g;

static spinlock_t crossbow_dhd_cpu_message_lock_g[RDPA_MAX_DHD_OFFL_RADIOS];

void crossbow_dhd_cpu_message_lock(uint32_t radio_idx)
{
    spin_lock_bh(&crossbow_dhd_cpu_message_lock_g[radio_idx]);
}

void crossbow_dhd_cpu_message_unlock(uint32_t radio_idx)
{
    spin_unlock_bh(&crossbow_dhd_cpu_message_lock_g[radio_idx]);
}

static void crossbow_dhd_miss_packet(crossbow_socket_id_t socket_id,
                                     pNBuff_t pNBuff)
{
    __logError("Unexpected call (socket_id %u)", socket_id);
}

static void crossbow_dhd_miss_done(crossbow_socket_id_t socket_id)
{
    __logError("Unexpected call (socket_id %u)", socket_id);
}

static void crossbow_dhd_forward_packet(void *arg_p, crossbow_fwq_packet_t *packet_p)
{
    crossbow_dhd_radio_t *radio_p = arg_p;
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_p->radio_idx;

    __logError("Unexpected call (socket_id %u)", socket_id);
}

static void crossbow_dhd_forward_done(void *arg_p, int pkt_cnt)
{
    crossbow_dhd_radio_t *radio_p = arg_p;
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_p->radio_idx;

    __logError("Unexpected call (socket_id %u)", socket_id);
}

static void crossbow_dhd_cpu_rx_isr(int socket_id)
{
    uint32_t radio_idx = socket_id - CROSSBOW_SOCKET_ID_WLAN_0;
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
    unsigned long flags;

    if(radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS)
    {
        __logError("Invalid radio_idx %u (max %u)",
                   radio_idx, RDPA_MAX_DHD_OFFL_RADIOS);
        return;
    }

    spin_lock_irqsave(&crossbow_dhd_complete_lock_g, flags);

    if(radio_p->rxq_cfg.rx_isr)
    {
        radio_p->rxq_cfg.rx_isr(0, (void *)(long)radio_p->rxq_cfg.isr_priv);
    }

    spin_unlock_irqrestore(&crossbow_dhd_complete_lock_g, flags);
}

int crossbow_dhd_cpu_rx_empty(uint32_t radio_idx)
{
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_idx;
    int packets_available = crossbow_fwq_not_empty(socket_id);

    if(!packets_available)
    {
        crossbow_fwq_intr_clear(socket_id);

        packets_available = crossbow_fwq_not_empty(socket_id);
    }

    if(packets_available)
    {
        return 0;
    }
    else
    {
        crossbow_fwq_intr_enable(socket_id);

        return 1;
    }
}

static int crossbow_dhd_host_queue_init(uint32_t radio_idx)
{
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];

    if(radio_p->rxoffl && radio_p->txoffl)
    {
        int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_idx;
        socket_isr_handler_t stq_isr_handler = NULL;
        socket_isr_handler_t fwq_isr_handler = NULL;
        int ret;

        ret = crossbow_socket_attach(socket_id,
                                     crossbow_dhd_miss_packet,
                                     crossbow_dhd_miss_done,
                                     NULL,
                                     crossbow_dhd_forward_packet,
                                     crossbow_dhd_forward_done,
                                     radio_p, CROSSBOW_FWQ_BUFFER_TYPE_NBUFF, 1);
        if(ret)
        {
            return ret;
        }

        if(radio_p->rxoffl)
        {
            fwq_isr_handler = crossbow_dhd_cpu_rx_isr;

            crossbow_fwq_irq_control_set(socket_id, CROSSBOW_DHD_COALESCING_THRESHOLD,
                                         CROSSBOW_DHD_COALESCING_TIMEOUT_USEC);
        }

        crossbow_socket_isr_bind(socket_id,
                                 stq_isr_handler,
                                 fwq_isr_handler);
    }

    return 0;
}

int crossbow_dhd_pcap_init(uint32_t radio_idx);

int rdd_dhd_hlp_cfg(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg, int enable)
{
    int ret;

    if(!enable)
    {
        __logError("Cannot disable radio_idx: %u", radio_idx);

        return 0;
    }

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
    ret = crossbow_dhd_pcap_init(radio_idx);
    if(ret)
    {
        return ret;
    }
#endif

    ret = crossbow_dhd_radio_config(radio_idx, init_cfg);
    if(ret)
    {
        return ret;
    }

    return crossbow_dhd_host_queue_init(radio_idx);
}

/* Refills FPM tokens from RxPost FlowRing */
int rdp_drv_dhd_rx_post_reinit(uint32_t radio_idx)
{
    uint32_t num_items;
    int rc;

    /* First phase - just empty and refill the ring */
    rc = rdp_drv_dhd_rx_post_uninit(radio_idx, &num_items);

    rc = rc ? rc: rdp_drv_rx_post_init(radio_idx, num_items);

    return 0;
}

int rdp_drv_dhd_helper_flow_ring_flush(uint32_t radio_idx, uint32_t read_idx_flow_ring_id)
{
    rdpa_dhd_msg_data_t params = (rdpa_dhd_msg_data_t)read_idx_flow_ring_id;

    __logDebug("radio_idx=%d, flow_ring_idx=%d, read_idx=%d, idx_valid=%d\n",
               radio_idx, params.flowring_idx, params.read_idx, params.idx_valid);

    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_FLUSH,
                                           radio_idx, read_idx_flow_ring_id);
}

int rdp_drv_dhd_helper_flow_ring_enable_set(uint32_t radio_idx, uint32_t flow_ring_idx, int enable)
{
    __logDebug("radio_idx=%d, flow_ring_idx=%d, enable=%d\n", radio_idx, flow_ring_idx, enable);

    if(enable)
    {
        return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_SET_ENABLED,
                                               radio_idx, flow_ring_idx);
    }

    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_SET_DISABLED,
                                           radio_idx, flow_ring_idx);
}

int rdp_drv_dhd_helper_flow_ring_update_set(uint32_t radio_idx, uint32_t msg_data_u32)
{
    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_UPDATE,
                                           radio_idx, msg_data_u32);
}

/* Creates CPU TX complete ring and propagates ring descriptor to runnner */
int rdp_drv_dhd_helper_dhd_complete_ring_create(uint32_t radio_idx, uint32_t ring_size)
{
    if(radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS)
    {
        __logError("Invalid radio_idx: %u", radio_idx);

        return -1;
    }

    bcm_print("Host Tx Complete Ring Create: radio_idx %d, ring_size %d\n",
              radio_idx, ring_size);

    return 0;
}

/* frees allocated ring and resets descriptor in SRAM */
int rdp_drv_dhd_helper_dhd_complete_ring_destroy(uint32_t radio_idx, uint32_t ring_size)
{
    if(radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS)
    {
        __logError("Invalid radio_idx: %u", radio_idx);

        return -1;
    }

    bcm_print("Host Tx Complete Ring Destroy: radio_idx %d\n", radio_idx);

    return 0;
}

uint32_t rdp_drv_dhd_helper_ssid_tx_dropped_packets_get(uint32_t radio_idx, uint32_t ssid)
{
    // FIXME

    return 0;
}

#if defined(CC_CROSSBOW_DHD_LEGACY)

static inline void crossbow_dhd_transmit(crossbow_socket_id_t socket_id,
                                         pNBuff_t pNBuff,
                                         uint32_t user_value,
                                         crossbow_dhd_radio_t *radio_p)
{
    crossbow_socket_receive_lock(socket_id);

    if(unlikely(__crossbow_socket_receive(socket_id, pNBuff, &user_value)))
    {
        nbuff_free(pNBuff);

        radio_p->tx_stats.discards++;
    }
    else
    {
        radio_p->tx_stats.packets++;
    }

    crossbow_socket_receive_unlock(socket_id);

    crossbow_socket_receive_update(socket_id);
}

#else /* !CC_CROSSBOW_DHD_LEGACY */

/* Copy 14B ethernet header: 32bit aligned source and destination. */
#define edasacopy32(s, d) \
do { \
    ((uint32_t *)(d))[0] = ((const uint32_t *)(s))[0]; \
    ((uint32_t *)(d))[1] = ((const uint32_t *)(s))[1]; \
    ((uint32_t *)(d))[2] = ((const uint32_t *)(s))[2]; \
} while (0)

#define RDD_LAYER2_HEADER_MINIMUM_LENGTH  14
#define LLCSNAP_HEADER_LENGTH             8
#define ETHER_TYPE_WORD                   6
/** LLCSNAP: OUI[2] setting for Bridge Tunnel (Apple ARP and Novell IPX) */
#define ETHER_TYPE_APPLE_ARP              0x80f3 /* Apple Address Resolution Protocol */
#define ETHER_TYPE_NOVELL_IPX             0x8137 /* Novel IPX Protocol */

#define BRIDGE_TUNNEL_OUI2                0xf8 /* OUI[2] value for Bridge Tunnel */

#define IS_BRIDGE_TUNNEL(et)                                            \
    (((et) == ETHER_TYPE_APPLE_ARP) || ((et) == ETHER_TYPE_NOVELL_IPX))

static uint8_t *crossbow_dhd_insert_llcsnap_header(uint8_t *data,
                                                   uint32_t *pkt_length_p)
{
    const union {
        uint32_t u32;
        uint16_t u16[2];
        uint8_t u8[4];
    } ctl_oui3 = { .u8 = {0x00, 0x00, 0x00, 0x03} };
    uint32_t pkt_length = *pkt_length_p;
    uint8_t *source = data;
    uint8_t *dest;
    uint16_t eth_type;

    dest = source - LLCSNAP_HEADER_LENGTH;
    pkt_length += LLCSNAP_HEADER_LENGTH;
    eth_type = ((uint16_t *)(source))[ETHER_TYPE_WORD];

    edasacopy32(source, dest);

    /* default oui */
    ((uint32_t *)(dest))[4] = htonl(ctl_oui3.u32);

    /* ethernet payload length: 2B */
    ((uint16_t *)(dest))[6] = htons(pkt_length - RDD_LAYER2_HEADER_MINIMUM_LENGTH);

    /* dsap = 0xaa ssap = 0xaa: 2B copy */
    ((uint16_t *)(dest))[7] = (uint16_t)0xAAAA;

    /* Set OUI[2] for Bridge Tunnel */
    if (IS_BRIDGE_TUNNEL(eth_type))
    {
        ((uint8_t *)(dest))[19] = BRIDGE_TUNNEL_OUI2;
    }

    *pkt_length_p = pkt_length;

    return dest;
}

static inline void crossbow_dhd_transmit(crossbow_socket_id_t socket_id,
                                         pNBuff_t pNBuff,
                                         uint32_t user_value,
                                         crossbow_dhd_radio_t *radio_p)
{
    crossbow_lib_buffer_index_t buffer_index;

    crossbow_socket_receive_lock(socket_id);

    if(likely(!crossbow_socket_receive_prepare(socket_id, pNBuff, &buffer_index)))
    {
        int radio_idx = socket_id - CROSSBOW_SOCKET_ID_WLAN_0;
        int dtq_id = CROSSBOW_FW_DHD_SOCKET_ID_RADIO_0 + radio_idx;

        if(radio_p->add_llcsnap_header)
        {
            if(IS_SKBUFF_PTR(pNBuff))
            {
                struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);
                uint32_t packet_len = skb->len;

                if(skb_cow_head(skb, LLCSNAP_HEADER_LENGTH))
                {
                    /* Failed to ensure headroom, drop the packet */

                    crossbow_socket_receive_nbuff(socket_id, buffer_index);

                    nbuff_free(pNBuff);

                    radio_p->tx_stats.discards++;

                    goto transmit_unlock;
                }

                skb->data = crossbow_dhd_insert_llcsnap_header(skb->data, &packet_len);

                skb->len = packet_len;
            }
            else
            {
                FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);
                uint32_t packet_len = fkb->len;

                fkb->data = crossbow_dhd_insert_llcsnap_header(fkb->data, &packet_len);

                fkb->len = packet_len;
            }
        }

        if(likely(!crossbow_hdtq_write(socket_id, pNBuff, buffer_index,
                                       user_value, 0, CROSSBOW_SVQ_ID_INVALID,
                                       dtq_id, 1, radio_p->add_llcsnap_header)))
        {
            radio_p->tx_stats.packets++;
        }
        else
        {
            // Free buffer_index
            crossbow_socket_receive_nbuff(socket_id, buffer_index);

            nbuff_free(pNBuff);

            radio_p->tx_stats.discards++;
        }
    }
    else
    {
        nbuff_free(pNBuff);

        radio_p->tx_stats.discards++;
    }

transmit_unlock:
    crossbow_socket_receive_unlock(socket_id);

    crossbow_socket_receive_update(socket_id);
}

#endif /* CC_CROSSBOW_DHD_LEGACY */

int rdp_drv_dhd_cpu_tx(const rdpa_dhd_tx_post_info_t *info, void *buffer, uint32_t pkt_length)
{
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[info->radio_idx];
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + info->radio_idx;
    crossbow_dhd_tx_post_user_value_t user_value;
    pNBuff_t pNBuff = buffer;
    int wifi_priority;
    int data_length;

    if(IS_FKBUFF_PTR(buffer))
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(buffer);

        wifi_priority = fkb->wl.ucast.dhd.wl_prio;

        data_length = fkb->len;
    }
    else
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(buffer);

        wifi_priority = skb_bcmmark_get_q_prio(skb);

        data_length = skb->len;
    }

    if(unlikely(data_length != pkt_length))
    {
        __logError("data_length %u != pkt_length %u\n", data_length, pkt_length);
    }

    user_value.u32 = 0;
    user_value.flow_ring_id = info->flow_ring_id;
    user_value.wifi_priority = wifi_priority;
//    user_value.timestamp_flag = ; // FIXME
    user_value.seqnum = info->seqnum;

    crossbow_dhd_transmit(socket_id, pNBuff, user_value.u32, radio_p);

    return 0;
}

#if defined(CC_CROSSBOW_TELEMETRY)

static void crossbow_dhd_telemetry_push(uint32_t radio_idx,
                                        crossbow_dhd_tx_complete_queue_t *entry_p,
                                        uint8_t *data_buffer_p)
{
    crossbow_dhd_request_id_t request_id = entry_p->request_id;

    if(request_id.timestamp_flag)
    {
        score_hw_archer_qstat_data_dhd_t *qstat_p =
            crossbow_telemetry_get(data_buffer_p);

        qstat_p->radio_idx = radio_idx;
        qstat_p->flow_ring_id = entry_p->flow_ring_id;
        qstat_p->egress_ts = entry_p->timestamp;

#if IS_ENABLED(CONFIG_BCM_SCORE)
#if defined(CC_ARCHER_SCORE_QSTAT)
        archer_score_qstat_dhd_push(qstat_p);
#endif
        {
            bcmFun_t *func_ptr = bcmFun_get(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_WRITE);

            if(likely(func_ptr))
            {
                func_ptr(qstat_p);
            }
        }
#endif
    }
}

static inline void crossbow_dhd_telemetry_notify(void)
{
    bcmFun_t *func_ptr = bcmFun_get(BCM_FUN_ID_ARCHER_SCORE_QSTAT_DHD_NOTIFY);

    if(likely(func_ptr))
    {
        func_ptr(NULL);
    }
}

#endif /* CC_CROSSBOW_TELEMETRY */

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)

static inline int
crossbow_dhd_tx_complete_pcap_packet_enqueue(uint32_t radio_idx,
                                             crossbow_dhd_tx_complete_queue_t *entry_p)
{
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
    bcm_async_queue_t *queue_p = &radio_p->tx_complete_pcap_queue;
    crossbow_dhd_request_id_t request_id = entry_p->request_id;

    if(request_id.pcap_flags)
    {
        if(likely(bcm_async_queue_not_full(queue_p)))
        {
            crossbow_dhd_tx_complete_pcap_entry_t *pcap_entry_p =
                (crossbow_dhd_tx_complete_pcap_entry_t *)
                bcm_async_queue_entry_write(queue_p);

            pcap_entry_p->request_id.u32 = request_id.u32;
            pcap_entry_p->packet_addr_lo = entry_p->packet_addr_lo;
            pcap_entry_p->sequence_number = entry_p->sequence_number;

            bcm_async_queue_entry_enqueue(queue_p);

            queue_p->stats.writes++;

            return 1;
        }
        else
        {
            queue_p->stats.discards++;
        }
    }

    return 0;
}

int rdp_drv_dhd_helper_dhd_pcap_packet_get(rdpa_dhd_pcap_data_t *dhd_pcap_info)
{
    uint32_t radio_idx = dhd_pcap_info->radio_idx;
    int rc = BDMF_ERR_OK;

    if(dhd_pcap_info->pcap_type == PCAP_TX_COPY_PKT)
    {
        crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
        bcm_async_queue_t *queue_p = &radio_p->tx_complete_pcap_queue;

        if(likely(bcm_async_queue_not_empty(queue_p)))
        {
            crossbow_dhd_tx_complete_pcap_entry_t *pcap_entry_p =
                (crossbow_dhd_tx_complete_pcap_entry_t *)
                bcm_async_queue_entry_read(queue_p);
            crossbow_dhd_request_id_t request_id;
            crossbow_dhd_mpm_buffer_t mpm_buffer;
            uint16_t packet_addr_lo;
            int data_offset;

            request_id.u32 = pcap_entry_p->request_id.u32;

            mpm_buffer = crossbow_dhd_request_id_mpm_buffer(request_id);

            packet_addr_lo = pcap_entry_p->packet_addr_lo;
//            bcm_print("packet_addr_lo 0x%x\n", packet_addr_lo);

            if(packet_addr_lo)
            {
                phys_addr_t data_phys_addr = MPM_BYTE_OFFSET_TO_PHYS(mpm_buffer.xaddr);

                data_phys_addr &= ~0xFFFF;

                data_phys_addr |= packet_addr_lo;

                data_offset = data_phys_addr - MPM_BYTE_OFFSET_TO_PHYS(mpm_buffer.xaddr);
            }
            else
            {
                data_offset = (radio_p->add_llcsnap_header) ?
                    (CROSSBOW_RX_DATA_OFFSET - LLCSNAP_HEADER_LENGTH) :
                    CROSSBOW_RX_DATA_OFFSET;
            }

            dhd_pcap_info->pkt_id = mpm_buffer.xaddr;
            dhd_pcap_info->pkt_len = 0;
            dhd_pcap_info->data_buf_len = BCM_PKTBUF_SIZE;
            dhd_pcap_info->pkt_offset = data_offset;
            dhd_pcap_info->buf_type = RDPA_DHD_TX_POST_BPM_BUFFER_VALUE;
            dhd_pcap_info->flags = request_id.pcap_flags;
            dhd_pcap_info->seq_num = pcap_entry_p->sequence_number;
            dhd_pcap_info->txp = MPM_BYTE_OFFSET_TO_VIRT(mpm_buffer.xaddr);

            bcm_async_queue_entry_dequeue(queue_p);

            queue_p->stats.reads++;
        }
        else
        {
            rc = BDMF_ERR_ALREADY;
        }
    }
    else
    {
        if(likely(!crossbow_dhd_rx_complete_pcap_queue_empty(radio_idx)))
        {
            crossbow_dhd_rx_complete_pcap_entry_t entry;

            crossbow_dhd_rx_complete_pcap_queue_read(radio_idx, &entry);

            dhd_pcap_info->pkt_id = entry.mpm_buffer.xaddr;
            dhd_pcap_info->pkt_len = entry.data_length;
            dhd_pcap_info->data_buf_len = BCM_PKTBUF_SIZE;
            dhd_pcap_info->pkt_offset = entry.data_offset;
            dhd_pcap_info->buf_type = RDPA_DHD_TX_POST_BPM_BUFFER_VALUE;
            dhd_pcap_info->flags = entry.flags.u16;
            dhd_pcap_info->seq_num = entry.sequence_number;
            dhd_pcap_info->txp = MPM_BYTE_OFFSET_TO_VIRT(entry.mpm_buffer.xaddr);

            crossbow_dhd_rx_complete_pcap_queue_update(radio_idx);
        }
        else
        {
            rc = BDMF_ERR_ALREADY;
        }
    }

    // Debug
#if 0
    bcm_print("DoX PCAP %s: pkt_offset %u, pkt_len %u, flags 0x%02x, "
              "data_buf_len %u, pkt_id 0x%x, txp %px\n",
              dhd_pcap_info->pcap_type == PCAP_TX_COPY_PKT ? "TX" : "RX",
              dhd_pcap_info->pkt_offset, dhd_pcap_info->pkt_len, dhd_pcap_info->flags,
              dhd_pcap_info->data_buf_len, dhd_pcap_info->pkt_id,
              dhd_pcap_info->txp);

    crossbow_driver_packet_dump
        ((uint8_t *)(dhd_pcap_info->txp) + dhd_pcap_info->pkt_offset, 128);
#endif

    return rc;
}

int crossbow_dhd_pcap_init(uint32_t radio_idx)
{
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
    bcm_async_queue_t *queue_p = &radio_p->tx_complete_pcap_queue;
    int entry_size = ((sizeof(crossbow_dhd_tx_complete_pcap_entry_t) + 3) & ~3);
    int ret;

    ret = bcm_async_queue_init(queue_p,
                               CROSSBOW_DHD_TX_COMPLETE_PCAP_QUEUE_SIZE,
                               entry_size);
    if(ret)
    {
        __logError("Could not bcm_async_queue_init");

        return -1;
    }

    return 0;
}

#endif /* RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT */

int rdp_drv_dhd_helper_dhd_complete_message_get(rdpa_dhd_complete_data_t *dhd_complete_info)
{
    int radio_idx = dhd_complete_info->radio_idx;
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_idx;
    crossbow_dhd_request_id_t request_id = { .u32 = 0 };
    crossbow_dhd_tx_complete_queue_t entry;
    uint32_t drop_ind = 1;
    uint8_t buf_type = 0;
    pNBuff_t pNBuff = NULL;
    int rc = BDMF_ERR_OK;

    while(!crossbow_dhd_tx_complete_queue_empty(radio_idx) && drop_ind)
    {
        crossbow_dhd_tx_complete_queue_read(radio_idx, &entry);

//        bcm_print("\tTx Complete Read: request_id 0x%08x, info 0x%08x\n", entry.request_id.u32, entry.info);
        request_id = entry.request_id;

        buf_type = request_id.buffer_type;

        if(CROSSBOW_DHD_IS_TX_HOST_BUFFER(request_id))
        {
            drop_ind = (entry.drop || request_id.drop ||
                        request_id.src_queue_id != socket_id);

            pNBuff = crossbow_socket_receive_nbuff(request_id.src_queue_id,
                                                   request_id.buffer_id);
#if defined(CC_CROSSBOW_TELEMETRY)
            crossbow_dhd_telemetry_push(radio_idx, &entry,
                                        archer_driver_nbuff_data_buffer(pNBuff));
#endif
            if(drop_ind && pNBuff)
            {
                nbuff_free(pNBuff);
            }
        }
        else
        {
#if defined(CC_CROSSBOW_TELEMETRY) || defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
            crossbow_dhd_mpm_buffer_t mpm_buffer;
            void *mpm_buffer_p;
            FkBuff_t *fkb;

            mpm_buffer = crossbow_dhd_request_id_mpm_buffer(request_id);

            mpm_buffer_p = MPM_BYTE_OFFSET_TO_VIRT(mpm_buffer.xaddr);

            fkb = BCM_PSTART_TO_PFKBUFF(mpm_buffer_p);

#if defined(CC_CROSSBOW_TELEMETRY)
            crossbow_dhd_telemetry_push(radio_idx, &entry,
                                        archer_driver_fkb_data_buffer(fkb));
#endif /* CC_CROSSBOW_TELEMETRY */

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
            if(!crossbow_dhd_tx_complete_pcap_packet_enqueue(radio_idx, &entry))
#endif
            {
                crossbow_socket_buf_free(mpm_buffer_p);
            }

            drop_ind = 1;
#else /* !CC_CROSSBOW_TELEMETRY && !RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT */
            __logError("Tx Complete MPM Buffer: request_id 0x%08x\n", request_id.u32);

            drop_ind = 0;
#endif /* CC_CROSSBOW_TELEMETRY || RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT */

            pNBuff = NULL;
        }
    }

#if defined(CC_CROSSBOW_TELEMETRY)
    crossbow_dhd_telemetry_notify();
#endif

    crossbow_dhd_tx_complete_queue_update(radio_idx);

    if(drop_ind)
    {
        rc = BDMF_ERR_ALREADY;
    }
    else
    {
       /* Set the return parameters. */
        dhd_complete_info->request_id = request_id.u32;
        dhd_complete_info->buf_type = buf_type;
        dhd_complete_info->txp = pNBuff;
#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
        dhd_complete_info->status = request_id.pcap_flags;
#else
        dhd_complete_info->status = 0;
#endif
        dhd_complete_info->flow_ring_id = entry.flow_ring_id;
    }

    return rc;
}

void crossbow_dhd_tx_complete_isr(int cm7_index, uint32_t radio_idx)
{
    crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
    unsigned long flags;

//    bcm_print("tx_complete_isr: cm7_index %u, radio_idx %u", cm7_index, radio_idx);

    spin_lock_irqsave(&crossbow_dhd_complete_lock_g, flags);

    if(radio_p->rxq_cfg.rx_isr)
    {
        radio_p->rxq_cfg.rx_isr(0, (void *)(long)radio_p->rxq_cfg.isr_priv);
    }

    spin_unlock_irqrestore(&crossbow_dhd_complete_lock_g, flags);
}

#if defined(CC_CROSSBOW_DHD_LEGACY)
#define crossbow_dhd_receive crossbow_fwq_read
#else
#define crossbow_dhd_receive crossbow_hdrq_read
#endif

int rdp_drv_dhd_cpu_rx(uint32_t radio_idx, rdpa_cpu_rx_info_t *info)
{
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_idx;
    crossbow_fwq_packet_t packet;

    packet.type = CROSSBOW_FWQ_BUFFER_TYPE_MPM;

    if(likely(!crossbow_dhd_receive(socket_id, &packet)))
    {
        crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];
        crossbow_dhd_rx_complete_user_value_t user_value;
        uint32_t wl_metadata;

        BCM_ASSERT(packet.type == CROSSBOW_FWQ_BUFFER_TYPE_MPM);

        crossbow_fwq_update(socket_id);

        radio_p->rx_stats.packets++;

        info->data = packet.mpm_buffer_p + CROSSBOW_RX_DATA_OFFSET;
        info->data_offset = packet.data_offset - CROSSBOW_RX_DATA_OFFSET;
        info->size = packet.data_length;
        info->csum_verified = packet.csum_verified;

        user_value.u32 = packet.user_value;

        info->dest_ssid = user_value.ssid;

#if defined(CC_ARCHER_DHD_JUMBO_FRAME)
        if(unlikely(mscs.jumbo.is_jumbo_frame))
        {
            wl_metadata = 0;
        }
        else
#endif
        {
            wl_metadata = (user_value.mscs.normal.tid <<
                           RDPA_CPU_RX_INFO_WL_METADATA_TID_SHIFT);
        }

        info->wl_metadata = wl_metadata;

//        bcm_print("RX: FKB %px\n", packet.mpm_buffer_p);

//        crossbow_driver_packet_dump((uint8_t *)(info->data) + info->data_offset, info->size);

        return 0;
    }

    return -1;
}

int crossbow_dhd_rx_offload_is_enabled(uint32_t radio_idx)
{
    if(radio_idx < RDPA_MAX_DHD_OFFL_RADIOS)
    {
        crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];

        return radio_p->rxoffl;
    }

    return 0;
}

int crossbow_dhd_tx_offload_is_enabled(uint32_t radio_idx)
{
    if(radio_idx < RDPA_MAX_DHD_OFFL_RADIOS)
    {
        crossbow_dhd_radio_t *radio_p = &crossbow_dhd_g.radio[radio_idx];

        return radio_p->txoffl;
    }

    return 0;
}

/**********************************************************************************
 * Crossbow DHD Construct                                                              *
 **********************************************************************************/

void crossbow_dhd_helper_construct(void);

int crossbow_dhd_driver_construct(void)
{
    int radio_idx;
    int ret;

    ret = crossbow_dhd_construct();
    if(ret)
    {
        __logError("Could not crossbow_dhd_construct");

        return ret;
    }

    spin_lock_init(&crossbow_dhd_complete_lock_g);

    for(radio_idx=0; radio_idx<RDPA_MAX_DHD_OFFL_RADIOS; ++radio_idx)
    {
        spin_lock_init(&crossbow_dhd_cpu_message_lock_g[radio_idx]);
    }

    crossbow_dhd_helper_construct();

#if defined(CC_CROSSBOW_DHD_DEBUG)
    bcm_print("crossbow_dhd_debug_g (0x%px) = %d\n",
              &crossbow_dhd_debug_g, crossbow_dhd_debug_g);
#endif

    bcm_print("Crossbow DHD Initialized\n");

    return 0;
}

void crossbow_dhd_driver_destruct(void)
{
    /* Cleanup DHD subsystem */
    crossbow_dhd_destruct();

    bcm_print("Crossbow DHD Cleanup Complete\n");
}
