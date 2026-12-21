/*
  <:copyright-BRCM:2019:proprietary:standard

  Copyright (c) 2019 Broadcom 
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

#ifndef __ARCHER_DPI_H_INCLUDED__
#define __ARCHER_DPI_H_INCLUDED__

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)

typedef void (*archer_dma_buffer_free_t)(void*);

#define ARCHER_DPI_ACTION_DROP      0
#define ARCHER_DPI_ACTION_DONE      1
#define ARCHER_DPI_ACTION_CONTINUE  2

extern archer_dpi_mode_t archer_dpi_mode_g;

int archer_dpi_enqueue_enet_bin(uint8_t *packet_p, int packet_len,
                                int type, void *buffer,
                                archer_dma_buffer_free_t buffer_free_fp,
                                uintptr_t packet_addr, int data_offset,
                                sysport_classifier_flow_t *flow_p);

static inline int archer_dpi_enqueue_enet(uint8_t *packet_p, int packet_len,
                                          int type, void *buffer,
                                          archer_dma_buffer_free_t buffer_free_fp,
                                          uintptr_t packet_addr, int data_offset,
                                          sysport_classifier_flow_t *flow_p)
{
    if(unlikely(archer_dpi_mode_g != ARCHER_DPI_MODE_DISABLE))
    {
        return archer_dpi_enqueue_enet_bin(packet_p, packet_len, type, buffer,
                                           buffer_free_fp,
                                           packet_addr, data_offset, flow_p);
    }

    return ARCHER_DPI_ACTION_CONTINUE;
}

int archer_dpi_enqueue_wlan_bin(FkBuff_t *fkb_p,
                                void *buffer,
                                archer_dma_buffer_free_t buffer_free_fp,
                                sysport_classifier_flow_t *flow_p);

static inline int archer_dpi_enqueue_wlan(FkBuff_t *fkb_p,
                                          void *buffer,
                                          archer_dma_buffer_free_t buffer_free_fp,
                                          sysport_classifier_flow_t *flow_p)
{
    if(unlikely(archer_dpi_mode_g != ARCHER_DPI_MODE_DISABLE))
    {
        return archer_dpi_enqueue_wlan_bin(fkb_p, buffer, buffer_free_fp, flow_p);
    }

    return ARCHER_DPI_ACTION_CONTINUE;
}

#endif /* !CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

void archer_dpi_mode_get(archer_dpi_mode_t *mode_p);

void archer_dpi_stats(void);

void archer_dpi_notify_wan_rate(unsigned long kbps);

void archer_dpi_sq_queue_map_dump(void);

int archer_dpi_sq_queue_map(unsigned int queue_index, unsigned int group_index, unsigned int group_queue_index);

int archer_dpi_sq_queue_set(unsigned int queue_index, int min_kbps, int min_mbs,
                            int max_kbps, int max_mbs);

int archer_dpi_sq_queue_get(unsigned int queue_index, int *min_kbps_p, int *min_mbs_p,
                            int *max_kbps_p, int *max_mbs_p);

int archer_dpi_sq_queue_stats_get(unsigned int queue_index, 
                                  uint32_t *txPackets_p, uint32_t *txBytes_p,
                                  uint32_t *droppedPackets_p, uint32_t *droppedBytes_p);

int archer_dpi_sq_group_enable(unsigned int group_index);

int archer_dpi_sq_group_set(unsigned int group_index, int kbps, int mbs);

int archer_dpi_sq_group_get(unsigned int group_index, int *kbps_p, int *mbs_p);

int archer_dpi_sq_arbiter_set(unsigned int group_index, archer_sq_arbiter_t archer_sq_arbiter);

int archer_dpi_sq_arbiter_get(unsigned int group_index, archer_sq_arbiter_t *archer_sq_arbiter_p);

int archer_dpi_construct(void);

#endif  /* defined(__ARCHER_DPI_H_INCLUDED__) */
