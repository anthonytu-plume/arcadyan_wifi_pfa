/*
  <:copyright-BRCM:2024:proprietary:standard

  Copyright (c) 2024 Broadcom 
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
* File Name  : crossbow_fpi.h
*
* Description: This file contains the Crossbow FPI API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_FPI_H__
#define __CROSSBOW_FPI_H__

#define CROSSBOW_REASM_DMA_QUEUE_RING_SIZE (1 << 10)

#define CROSSBOW_REASM_DMA_QUEUE_CACHE_SIZE 4

#define CROSSBOW_MAX_REASM_CONTEXT 128
#define CROSSBOW_REASM_CONTEXT_ID_MASK  (CROSSBOW_MAX_REASM_CONTEXT-1)

/* IP reassembly fast context stored in DTCM */
#define FPI_REASM_CONTEXT_CLR 0
#define FPI_REASM_FLOW_HIT 1
#define FPI_REASM_FLOW_MISS 2
#define FPI_REASM_CONTEXT_DROP 3

typedef union {
    struct {
        uint16_t last_frag_rcv : 1;
        uint16_t flow_status : 2;
        uint16_t payloadlen_track : 13;
    };
    uint16_t u16;
} crossbow_reasm_fast_context_t;

#define CROSSBOW_REASM_CONTEXT_SIZE    80  // crossbow_reasm_context_t

#if defined(__KERNEL__)

#include "crossbow_driver.h"
#include "fpi_defs.h"

int crossbow_fpi_init(void);

void crossbow_fpi_apply(void);

void crossbow_fpi_default_priority_set(uint32_t default_priority);

uint32_t crossbow_fpi_default_priority_get(void);

void crossbow_fpi_enet_tunnel_config(int enable, uint16_t ethertype);

void crossbow_fpi_enet_over_gre_config(uint32_t enable);

void crossbow_fpi_system_stat(fpi_global_stat_t *stat_p);

void crossbow_fpi_reassembly_rxq_isr(int cm7_index);
void crossbow_dump_fpi(int cm7_index);

int crossbow_fpi_rxq_not_empty(int q_id);
int crossbow_fpi_rxq_read(int q_id, crossbow_gpl_rxq_entry_t *entry_p);
void crossbow_fpi_async_queue_handle(int cm7_index);
crossbow_stq_action_t crossbow_fpi_stq_read(int socket_id, int *buffer_id_p, int *csum_verified_p);
int crossbow_fpi_stq_not_empty(int socket_id);
void crossbow_fpi_frag_reasm_enable_set(int frag_enable, int value);

int crossbow_fpi_fwq_read(int socket_id, crossbow_fwq_packet_t *packet_p);
int crossbow_fpi_fwq_not_empty(int socket_id);
int crossbow_fpi_ip_frag_ip_hdr_offset_adjust(Blog_t *blog_p);
#endif /* __KERNEL__ */

#endif /* __CROSSBOW_FPI_H__ */
