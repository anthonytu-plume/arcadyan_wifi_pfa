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


#ifndef _RDD_DHD_HELPER_BASIC_H
#define _RDD_DHD_HELPER_BASIC_H



#include "rdd_dhd_helper_common.h"
#include "rdpa_dhd_helper_basic.h"


#define RDD_CPU_TX_SKB_LIMIT_DEFAULT                        8192
#define TX_COMPLETE_RING_SIZE_64_RESOLUTION                 6

/* Default BQ entries */
#define BACKUP_INDEX_FIFO_SIZE                              21760
#define BACKUP_QUEUE_ENTRIES                                ((BACKUP_INDEX_FIFO_SIZE + 1)*(RDPA_MAX_CONCUR_OFFL_RADIOS))
#define BACKUP_QUEUE_SIZE_BYTES                             (BACKUP_QUEUE_ENTRIES*sizeof(DHD_BACKUP_ENTRY_STRUCT))

/* Extended BQ entries */
#define BACKUP_INDEX_FIFO_SIZE_EXT                          65280
#define BACKUP_QUEUE_ENTRIES_EXT                            ((BACKUP_INDEX_FIFO_SIZE_EXT + 1)*(RDPA_MAX_CONCUR_OFFL_RADIOS))
#define BACKUP_QUEUE_SIZE_BYTES_EXT                         (BACKUP_QUEUE_ENTRIES_EXT*sizeof(DHD_BACKUP_ENTRY_STRUCT))

#define RX_POST_RESERVED_BUFFERS_DEAFULT                    1024
#define RX_POST_RESERVED_BUFFERS_MAP                        4096

#define RDD_DHD_BACKUP_QUEUE_MEM_SIZE                       (BACKUP_QUEUE_SIZE_BYTES + (BACKUP_QUEUE_ENTRIES*sizeof(uint16_t)) + 0x4000)
#define RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT                   (BACKUP_QUEUE_SIZE_BYTES_EXT + (BACKUP_QUEUE_ENTRIES_EXT*sizeof(uint16_t)) + 0x4000)

void rdd_rx_post_descr_init(uint32_t radio_idx, uint8_t *descr_ptr, uint32_t fpm_buffer_number);
int rdd_dhd_helper_fpm_thresholds_set(uint32_t low_th, uint32_t high_th, uint32_t excl_th);
int rdd_dhd_helper_fpm_thresholds_get(uint32_t *low_th, uint32_t *high_th, uint32_t *excl_th);
int rdd_dhd_helper_tx_total_fpm_used_get(int32_t radio_to_exclude, uint32_t exlcuded_radio_budget, uint32_t *used);

uint32_t rdd_dhd_helper_get_db_idx(uint32_t radio_idx);

extern int flow_ring_format[RDPA_MAX_DHD_OFFL_RADIOS];
extern int tx_cmpl_ext[RDPA_MAX_DHD_OFFL_RADIOS];
extern void *natc_mem_end_addr;
extern int32_t natc_mem_available_size;

void rdd_wlan_mcast_dft_init(bdmf_phys_addr_t dft_phys_addr);

#endif /* _RDD_DHD_HELPER_BASIC_H */

