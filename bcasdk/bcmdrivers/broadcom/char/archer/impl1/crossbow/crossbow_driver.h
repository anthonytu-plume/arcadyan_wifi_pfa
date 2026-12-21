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
* File Name  : crossbow_driver.h
*
* Description: This file contains the Crossbow Driver API
*
*******************************************************************************
*/

#ifndef __CROSSBOW_DRIVER_H__
#define __CROSSBOW_DRIVER_H__

#include "crossbow_gpl.h"
#include "crossbow_parser.h"

#define CC_CROSSBOW_RSB_RING

//#define CC_CROSSBOW_CSB

#define CC_CROSSBOW_SOCKET_SHINFO_RESET

#define CROSSBOW_SKB_RECYCLE_FLAGS_FAST     \
    (SKB_RECYCLE | SKB_DATA_RECYCLE | SKB_BPM_PRISTINE) 

#define CROSSBOW_TXQ_SIZE_LOG2   10 // PDs

#define CROSSBOW_RCQ_SIZE_LOG2   CROSSBOW_TXQ_SIZE_LOG2

#define CROSSBOW_SVQ_SIZE_LOG2   10 // PDs

#define CROSSBOW_ACQ_SIZE_LOG2   10 // PDs

#if defined(CONFIG_BCM96766)
// In 6766A0 Crossbow will only utilize half of the following Queues,
// so we need to allocate twice as much as the required queue utilization
#define CROSSBOW_RXQ_SIZE_LOG2   (10 + 1) // PDs
#define CROSSBOW_FWQ_SIZE_LOG2   (11 + 1) // PDs
#define CROSSBOW_STQ_SIZE_LOG2   (CROSSBOW_ACQ_SIZE_LOG2 + 1) // PDs
#else
#define CROSSBOW_RXQ_SIZE_LOG2   10 // PDs
#define CROSSBOW_FWQ_SIZE_LOG2   13
#define CROSSBOW_STQ_SIZE_LOG2   CROSSBOW_ACQ_SIZE_LOG2
#endif

#define CROSSBOW_RXQ_SIZE        (1 << CROSSBOW_RXQ_SIZE_LOG2)
#define CROSSBOW_TXQ_SIZE        (1 << CROSSBOW_TXQ_SIZE_LOG2)
#define CROSSBOW_RCQ_SIZE        (1 << CROSSBOW_RCQ_SIZE_LOG2)
#define CROSSBOW_SVQ_SIZE        (1 << CROSSBOW_SVQ_SIZE_LOG2)
#define CROSSBOW_ACQ_SIZE        (1 << CROSSBOW_ACQ_SIZE_LOG2)
#define CROSSBOW_STQ_SIZE        (1 << CROSSBOW_STQ_SIZE_LOG2)
#define CROSSBOW_FWQ_SIZE        (1 << CROSSBOW_FWQ_SIZE_LOG2)

#define CROSSBOW_RX_HEADROOM_OFFSET                     \
    ( archer_packet_headroom_offset_g )

#define CROSSBOW_RX_DATA_OFFSET                         \
    ( CROSSBOW_RX_HEADROOM_OFFSET + archer_packet_headroom_g )

#define CROSSBOW_RX_TAILROOM_SIZE                       \
    ( archer_skb_tailroom_g )

#define member_sizeof(TYPE, MEMBER) (sizeof(((TYPE *)0)->MEMBER))

/**********************************************************************************
 *
 * Crossbow Queue API
 *
 **********************************************************************************/

// STQ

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

// ACQ

uint16_t crossbow_acq_free_pds(int socket_id);

#define crossbow_acq_not_full(_socket_id)       \
    crossbow_acq_free_pds(_socket_id)

int crossbow_acq_level(int socket_id);

void crossbow_acq_write(int socket_id, pNBuff_t pNBuff, int buffer_id,
                        uint32_t *user_value_p);

void crossbow_acq_update(int socket_id);

// FWQ

// Keep in sync with crossbow_pd_buffer_type_t
typedef enum {
    CROSSBOW_FWQ_BUFFER_TYPE_NBUFF = 0,
    CROSSBOW_FWQ_BUFFER_TYPE_MPM,
    CROSSBOW_FWQ_BUFFER_TYPE_MAX
} crossbow_fwq_packet_type_t;

typedef struct {
    union {
        struct {
            // Keep in sync with crossbow_pd_fwq_t
            struct {
                // In:  Requested type when FWQ PD is CROSSBOW_PD_BUFFER_TYPE_MPM
                // Out: Returned type (MPM or NBUFF)
                uint32_t type          : 1; // crossbow_fwq_packet_type_t
                uint32_t reserved      : 6;
                uint32_t csum_verified : 1;
                uint32_t data_offset   : 10;
                uint32_t data_length   : 14;
            };
            uint32_t user_value;
        };
        uint64_t u64_0;
    };
    union {
        pNBuff_t pNBuff;
        uint8_t *mpm_buffer_p;
    };
} crossbow_fwq_packet_t;

void crossbow_fwq_intr_enable(int socket_id);

void crossbow_fwq_intr_clear(int socket_id);

int crossbow_fwq_read(int socket_id, crossbow_fwq_packet_t *packet_p);

void crossbow_fwq_pd_2_pkt(void *pd_p, crossbow_fwq_packet_t *packet_p);

void crossbow_fwq_update(int socket_id);

int crossbow_fwq_not_empty(int socket_id);

int crossbow_fwq_level(int socket_id);

uint32_t crossbow_fwq_discards(int socket_id);

int crossbow_fwq_shinfo_reset_config(int socket_id, int enable,
                                     void *skb_shinfo, int size, int offset);

void crossbow_fwq_shinfo_reset_apply(void);

typedef void (* socket_isr_handler_t)(int socket_id);

void crossbow_socket_isr_bind(int socket_id,
                              socket_isr_handler_t stq_isr_handler,
                              socket_isr_handler_t fwq_isr_handler);

int crossbow_fwq_irq_control_set(int socket_id, int threshold, int timeout_usec);

int crossbow_stq_irq_control_set(int socket_id, int threshold, int timeout_usec);

int crossbow_driver_vlan_ingress_port(uint32_t enable, uint32_t parent_logical_port);

/**********************************************************************************
 *
 * Crossbow Driver API
 *
 **********************************************************************************/

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)

#if IS_ENABLED(CONFIG_BCM_DHD_ARCHER)
#define CC_SYSPORT_DRIVER_USER_IRQ
#endif

#define CC_CROSSBOW_SOCKET_CSO

#define CROSSBOW_DRIVER_INTR_USER_SHIFT  28
#define CROSSBOW_DRIVER_INTR_USER_MASK   (0xF << CROSSBOW_DRIVER_INTR_USER_SHIFT)

#define sysport_driver_user_irq_disable crossbow_user_irq_disable
void crossbow_user_irq_disable(int irq);

#define sysport_driver_user_irq_enable crossbow_user_irq_enable
void crossbow_user_irq_enable(int irq);

#define sysport_driver_user_irq_clear crossbow_user_irq_clear
void crossbow_user_irq_clear(int irq);

#define sysport_driver_user_irq_set crossbow_user_irq_set
void crossbow_user_irq_set(int irq);

#define sysport_driver_user_irq_status crossbow_user_irq_status
uint32_t crossbow_user_irq_status(void);

#define sysport_driver_user_irq_register crossbow_user_irq_register
int crossbow_user_irq_register(irq_handler_t isr, void *param,
                               uint32_t *irq_set_phys_addr_p);

uint32_t crossbow_timestamp_get(void);

#endif /* CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

void crossbow_driver_sib_enable(void);

void crossbow_driver_register_dump(void);

uint32_t crossbow_driver_tm_txq_discards(int tm_txq_index);

int crossbow_driver_tm_txq_level_refresh(void);

uint32_t crossbow_driver_tm_txq_level(int tm_txq_index);

void crossbow_driver_task_dump(void);

void crossbow_svqp_stats_get(int svq_index, uint32_t *packets_p,
                             uint64_t *bytes_p, uint32_t *discards_p);

void crossbow_svqp_stats_dump(int svq_index);

void crossbow_driver_stats(void);

int crossbow_qmon_disable(void);
int crossbow_qmon_stats(void);
int crossbow_qmon_fwq(int qmap);

volatile uint32_t * crossbow_driver_reg_ptr(uint32_t phy_base, uint32_t index);

void crossbow_driver_packet_dump(uint8_t *packet_p, int packet_length);

int crossbow_driver_datapath_init(void);

int crossbow_driver_enet_bind(crossbow_enet_hooks_t *hooks_p);

int crossbow_driver_construct(void);

int crossbow_iq_register(void);
void __exit crossbow_iq_deregister(void);

#endif /* __CROSSBOW_DRIVER_H__ */
