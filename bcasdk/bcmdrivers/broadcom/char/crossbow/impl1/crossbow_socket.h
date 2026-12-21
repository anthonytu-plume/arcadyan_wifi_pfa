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
* File Name  : crossbow_socket.h
*
* Description: This file contains the Crossbow Socket API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_SOCKET_H__
#define __CROSSBOW_SOCKET_H__

struct seq_file;

#include <linux/bcm_skbuff.h>
#include "crossbow_gpl.h"
#include "crossbow_queue.h"
#include "crossbow_lib.h"

#define CC_CROSSBOW_SOCKET_BPM_FREE

#if defined(CONFIG_BRCM_IKOS)
#define CROSSBOW_SOCKET_CPU_ID  0
#else
#define CROSSBOW_SOCKET_CPU_ID  3
#endif

#define CROSSBOW_SOCKET_MAX     CROSSBOW_ACQ_MAX

#define CROSSBOW_SOCKET_WLAN_MAX  3

// Sockets 12..14 are used for DoX Firmware and should not be defined here
typedef enum {
    CROSSBOW_SOCKET_ID_WLAN_0 = 0,
    CROSSBOW_SOCKET_ID_WLAN_1,
    CROSSBOW_SOCKET_ID_WLAN_2,  // CROSSBOW_SOCKET_WLAN_MAX
    CROSSBOW_SOCKET_ID_GDX,
    CROSSBOW_SOCKET_ID_CRYPTO,
    CROSSBOW_SOCKET_ID_TELEMETRY,
    CROSSBOW_SOCKET_ID_MAX
} crossbow_socket_id_t;

/* Packets will be linked using link pointer (skb::prev or wkb::link)
 * similar to PKTFWD pktlist_t
 */
typedef struct crossbow_socket_pktlist {
    pNBuff_t    head;
    pNBuff_t    tail;
    int         len;
} crossbow_socket_pktlist_t;

extern bcm_recycle_key_t crossbow_socket_recycle_key;
extern void *crossbow_socket_recycle_key_ptr;

extern const char *crossbow_socket_id_name[CROSSBOW_SOCKET_MAX];

typedef void (* socket_miss_packet_handler_t)(crossbow_socket_id_t socket_id,
                                              pNBuff_t pNBuff);

typedef void (* socket_miss_done_handler_t)(crossbow_socket_id_t socket_id);

typedef void (* socket_forward_prep_handler_t)
(void *forward_arg_p);

typedef void (* socket_forward_packet_handler_t)
(void *forward_arg_p, crossbow_fwq_packet_t *packet_p);

typedef void (* socket_forward_done_handler_t)
(void *forward_arg_p, int packet_count);

static inline void crossbow_socket_cso(pNBuff_t pNBuff, int csum_verified)
{
    if(IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        skb->ip_summed = csum_verified;
    }
    else
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

        fkb->rx_csum_verified = csum_verified;
    }
}

static inline
void crossbow_socket_packet_to_nbuff(crossbow_fwq_packet_t *packet_p,
                                     pNBuff_t *pNBuff_p, uint32_t *user_value_p)
{
    crossbow_socket_cso(packet_p->pNBuff, packet_p->csum_verified);

    *pNBuff_p = packet_p->pNBuff;
    *user_value_p = packet_p->user_value;
}

void crossbow_socket_stats_dump_all(struct seq_file *s);

int crossbow_socket_budget(int socket, int budget, uint8_t fwq);

void crossbow_socket_budget_dump(struct seq_file *s);

int crossbow_socket_rxq_config(int socket, int max_pkts, int budget);

int crossbow_socket_construct(void);
void crossbow_socket_destruct(void);

// User API

pNBuff_t crossbow_socket_receive_nbuff(crossbow_socket_id_t socket_id,
                                       crossbow_lib_buffer_index_t buffer_index);

void crossbow_socket_receive_lock(crossbow_socket_id_t socket_id);

void crossbow_socket_receive_unlock(crossbow_socket_id_t socket_id);

int crossbow_socket_receive_enqueue(crossbow_socket_id_t socket_id,
                                    crossbow_socket_pktlist_t *pktlist_p);

int __crossbow_socket_receive(crossbow_socket_id_t socket_id, pNBuff_t pNBuff,
                              uint32_t *user_value_p);

static inline int crossbow_socket_receive(crossbow_socket_id_t socket_id, pNBuff_t pNBuff)
{
    return __crossbow_socket_receive(socket_id, pNBuff, NULL);
}

static inline void crossbow_socket_receive_update(crossbow_socket_id_t socket_id)
{
    crossbow_acq_update(socket_id);
}

int crossbow_socket_receive_prepare(crossbow_socket_id_t socket_id, pNBuff_t pNBuff,
                                    crossbow_lib_buffer_index_t *buffer_index_p);

#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)
int crossbow_socket_bpm_free_config(crossbow_socket_id_t socket_id, int enable);
#endif

#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)
int crossbow_socket_shinfo_reset_config(crossbow_socket_id_t socket_id, int enable);
#endif

int crossbow_socket_attach(crossbow_socket_id_t socket_id,
                           socket_miss_packet_handler_t miss_packet_handler,
                           socket_miss_done_handler_t miss_done_handler,
                           socket_forward_prep_handler_t forward_prep_handler,
                           socket_forward_packet_handler_t forward_packet_handler,
                           socket_forward_done_handler_t forward_done_handler,
                           void *forward_arg_p, crossbow_fwq_packet_type_t forward_type,
                           int is_dhd);

int crossbow_socket_detach(crossbow_socket_id_t socket_id);

void crossbow_socket_recycle_handler(pNBuff_t pNBuff,
                                     unsigned long context,
                                     uint32_t flags);

void crossbow_socket_buf_free(void *pStart);
void crossbow_socket_fkb_free(FkBuff_t *fkb);


void crossbow_socket_stq_schedule(int socket_id);
void crossbow_socket_fwq_schedule(int socket_id);

#endif /* __CROSSBOW_SOCKET_H__ */
