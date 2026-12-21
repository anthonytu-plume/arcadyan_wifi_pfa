/*
* <:copyright-BRCM:2025:proprietary:standard
* 
*    Copyright (c) 2025 Broadcom 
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
* File Name  : crossbow_queue.h
*
* Description: Crossbow HW Queues API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_QUEUE_H__
#define __CROSSBOW_QUEUE_H__

/**********************************************************************************
 *
 * RXQ and TXQ (Ethernet)
 *
 **********************************************************************************/

int crossbow_rxq_read(int rxq_index, crossbow_gpl_rxq_entry_t *entry_p);

int crossbow_rxq_not_empty(int rxq_index);

void crossbow_rxq_intr_disable(int rxq_index);

void crossbow_rxq_intr_enable(int rxq_index);

void crossbow_rxq_intr_clear(int rxq_index);

int crossbow_txq_write(crossbow_gpl_txq_entry_t *entry_p);

#if defined(CC_CROSSBOW_TDMA_GSO)

/*
 * Fragments in one SG submission, i.e. the length of the SOP..EOP descriptor
 * chain crossbow_txq_write_sg() writes for a single packet or GSO segment.
 *
 * Sizes phys_p[]/data_length[] and bounds the payload mapping loop. A GSO
 * segment spends one fragment on its header image, leaving
 * CROSSBOW_TXQ_SG_MAX_FRAGS - 1 for payload; anything needing more is
 * linearized or split across segments.
 *
 * Not a hardware bound: crossbow_txq_write_sg() writes one PD per fragment and
 * the chain length is limited only by free ring PDs and buffer table capacity.
 * Three payload fragments is what covers the geometries seen in practice - a
 * GRO-merged skb contributes a linear area plus page fragments per sub-skb -
 * while keeping crossbow_txq_sg_frag_t small enough to hold a batch of them on
 * the stack. Raising it costs one buffer table entry and one RCQ completion per
 * added fragment when tdma_sg_rcq_suppress is off.
 */
#define CROSSBOW_TXQ_SG_MAX_FRAGS  4

typedef struct {
    /*
     * Physical addresses, resolved by the caller rather than converted here.
     * A payload page fragment may live in highmem on a 32-bit kernel, where it
     * has no permanent kernel virtual address at all, so the only sound source
     * is page_to_phys(skb_frag_page(f)) + skb_frag_off(f). The header pool and
     * any skb linear area are kmalloc-backed and therefore always mapped, so
     * crossbow_virt_to_phys() is correct for those.
     */
    crossbow_phys_addr_t phys_p[CROSSBOW_TXQ_SG_MAX_FRAGS];
    void    *tdma_ctx;
    uint16_t data_length[CROSSBOW_TXQ_SG_MAX_FRAGS];
    uint8_t  num_frags;
    uint8_t  ip_offset;
    uint8_t  l3_type;
    uint8_t  l4_header_offset;
    uint8_t  l4_type;
    uint8_t  is_tdma_hdr;
    /* TM subpriority, passed to crossbow_hw_logical_port_2_tdma_index(). With
     * egress_port and egress_queue it selects the egress TM queue. TM queues are
     * scheduled independently, so all packets of a flow must resolve to the same
     * one: use CROSSBOW_SUBPRIORITY_QUEUE_DEFAULT, matching crossbow_txq_write(). */
    uint8_t  subpriority;
} crossbow_txq_sg_frag_t;

int crossbow_txq_write_sg(crossbow_gpl_txq_entry_t *entry_p, pNBuff_t master_pNBuff, crossbow_txq_sg_frag_t *seg);

void crossbow_txq_sg_stats_dump(struct seq_file *s);
void crossbow_txq_sg_stats_reset(void);

/* Runtime controls, surfaced through /proc/crossbow/tdma_gso. */
int  crossbow_txq_sg_rcq_suppress_get(void);
void crossbow_txq_sg_rcq_suppress_set(int enable);
int  crossbow_txq_sg_dump_descriptors_get(void);
void crossbow_txq_sg_dump_descriptors_set(int count);
#endif

int crossbow_rcq_read(crossbow_gpl_rcq_entry_t *entry_p);

int crossbow_rcq_not_empty(void);

void crossbow_rcq_intr_disable(void);

void crossbow_rcq_intr_enable(void);

void crossbow_rcq_intr_clear(void);

void crossbow_rcq_buf_free(void *pStart);

void crossbow_queue_enet_stats_get(crossbow_gpl_enet_stats_t *stats_p);

/**********************************************************************************
 *
 * STQ
 *
 **********************************************************************************/

typedef enum {
    CROSSBOW_STQ_ACTION_FREE = 0,  // Buffer was tranmitted to the Switch, free it
    CROSSBOW_STQ_ACTION_RELEASE,   // Buffer was forwarded to another socket
    CROSSBOW_STQ_ACTION_RECEIVE,   // Flow Miss, receive packet in Linux
    CROSSBOW_STQ_ACTION_DROP,      // No space in target queue, free it
    CROSSBOW_STQ_ACTION_HOST_DROP, // No space in target queue, free it
    CROSSBOW_STQ_ACTION_NO_MORE,   // STQ is empty
    CROSSBOW_STQ_ACTION_MAX
} crossbow_stq_action_t; // Keep in sync with crossbow_pd_status_action_t

crossbow_stq_action_t crossbow_stq_read(int socket_id, int *buffer_id_p,
                                        int *csum_verified_p);
void crossbow_stq_update(int socket_id);

int crossbow_stq_not_empty(int socket_id);

void crossbow_stq_intr_enable(int socket_id);

void crossbow_stq_intr_clear(int socket_id);

int crossbow_stq_level(int socket_id);

uint32_t crossbow_stq_stalls(int socket_id);

/**********************************************************************************
 *
 * ACQ and HDTQ
 *
 **********************************************************************************/

uint16_t crossbow_acq_free_pds(int socket_id);

#define crossbow_acq_not_full(_socket_id)       \
    crossbow_acq_free_pds(_socket_id)

int crossbow_acq_level(int socket_id);

void crossbow_acq_write(int socket_id, pNBuff_t pNBuff, int buffer_id,
                        uint32_t *user_value_p);

int crossbow_hdtq_write(int socket_id, pNBuff_t pNBuff, uint32_t buffer_id,
                        uint32_t user_value, uint32_t user_value_1,
                        int svq_id, int dtq_id,
                        int ethernet_header, int llc_snap_header);

void crossbow_acq_update(int socket_id);

/**********************************************************************************
 *
 * FWQ and HDRQ
 *
 **********************************************************************************/

// Keep in sync with crossbow_pd_buffer_type_t
typedef enum {
    CROSSBOW_FWQ_BUFFER_TYPE_NBUFF = 0,
    CROSSBOW_FWQ_BUFFER_TYPE_MPM,
    CROSSBOW_FWQ_BUFFER_TYPE_MAX
} crossbow_fwq_packet_type_t;

typedef struct {
    union {
        pNBuff_t pNBuff;
        uint8_t *mpm_buffer_p;
    };
    union {
        // Keep in sync with crossbow_pd_drq_t
        struct {
            uint32_t buffer_pool_id : 3;
            uint32_t csum_verified  : 1;
            uint32_t ingress_port   : 3;  // HDRQ only
            // In:  Requested type
            // Out: Returned type (MPM or NBUFF)
            uint32_t type           : 1;  // crossbow_fwq_packet_type_t
            uint32_t data_offset    : 10;
            uint32_t data_length    : 14;
        };
        uint32_t info;
    };
    union {
        struct {
            uint32_t user_value;
            uint32_t user_value_1;
        };
        uint64_t user_values;
    };
} crossbow_fwq_packet_t;

void crossbow_fwq_intr_enable(int socket_id);

void crossbow_fwq_intr_clear(int socket_id);

int crossbow_fwq_read(int socket_id, crossbow_fwq_packet_t *packet_p);

int crossbow_hdrq_read(int socket_id, crossbow_fwq_packet_t *packet_p);

void crossbow_fwq_update(int socket_id);

int crossbow_fwq_not_empty(int socket_id);

int crossbow_fwq_level(int socket_id);

uint32_t crossbow_fwq_discards(int socket_id);

int crossbow_fwq_shinfo_reset_config(int socket_id, int enable,
                                     void *skb_shinfo, int size, int offset);

void crossbow_fwq_shinfo_reset_apply(void);

int crossbow_queue_construct(void);

/**********************************************************************************
 *
 * FHQ and QHQ
 *
 **********************************************************************************/

typedef union {
    struct {
        uint16_t flow_id;
        uint16_t ts_arrival;
        uint16_t ts_enqueue;
        uint16_t ts_departure;
    };
    uint32_t u32[2];
    uint64_t u64;
} crossbow_tdma_telemetry_ts_t; // In sync with crossbow_pd_tsq_ts_t

//#define CC_CROSSBOW_QHQ_TEST
void crossbow_qhq_test_init(void);

void crossbow_qhq_intr_enable(void);

void crossbow_qhq_intr_clear(void);

void crossbow_qhq_update(void);

int crossbow_qhq_level(void);

int crossbow_qhq_read(crossbow_tdma_telemetry_ts_t *ts_p);

int crossbow_qhq_not_empty(void);

void crossbow_qhq_stats_dump(struct seq_file *s);

//#define CC_CROSSBOW_FHQ_TEST
void crossbow_fhq_test_init(void);

void crossbow_fhq_intr_enable(void);

void crossbow_fhq_intr_clear(void);

void crossbow_fhq_update(void);

int crossbow_fhq_level(void);

/* Records TDMA discarded because the ring was full; cumulative since reset. */
uint32_t crossbow_fhq_drops(void);

/* Installs the FHQ ISR handler; -EBUSY while a different one is installed. */
int crossbow_fhq_isr_handler_set(void (*handler)(void));

int crossbow_fhq_read(crossbow_tdma_telemetry_ts_t *ts_p);

int crossbow_fhq_not_empty(void);

void crossbow_fhq_stats_dump(struct seq_file *s);

#endif /* __CROSSBOW_QUEUE_H__ */
