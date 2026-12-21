/*
<:copyright-BRCM:2018:proprietary:standard

   Copyright (c) 2018 Broadcom 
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

#ifndef __SYSPORT_DRIVER_H_INCLUDED__
#define __SYSPORT_DRIVER_H_INCLUDED__

#include <archer_cpu_queues.h>
#include "archer_gpl.h"
#include "sysport_mlt.h"

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#define CC_SYSPORT_DRIVER_CPU_RX_LIMITER
#endif

#if IS_ENABLED(CONFIG_BCM_DHD_ARCHER)
#define CC_SYSPORT_DRIVER_USER_IRQ
#endif

#if defined(CONFIG_BCM96766) || defined(CONFIG_BCM96764)
#define ARCHER_DMA_INTF_MAX            1
#define ARCHER_DMA_RXQ_MAX             1
#define ARCHER_DMA_RXQ_USER_MAX        0
#define ARCHER_DMA_PORT_MAX            6
#define ARCHER_DMA_PORT_TXQ_MAX        8
#define SYSPORT_DRIVER_SWITCH_MAX      2
#elif defined(CONFIG_BCM96765)
#define ARCHER_DMA_INTF_MAX            1
#define ARCHER_DMA_RXQ_MAX             1
#define ARCHER_DMA_RXQ_USER_MAX        0
#define ARCHER_DMA_PORT_MAX            5
#define ARCHER_DMA_PORT_TXQ_MAX        8
#define SYSPORT_DRIVER_SWITCH_MAX      2
#else
#error "Unknown SoC"
#endif

#if defined(CONFIG_BCM96764)
#define CC_SYSPORT_DRIVER_RSB_RING
#endif

// Interrupt Controller assignments

#if IS_ENABLED(CONFIG_BCM_CROSSBOW)

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)

// RXQ INTC = 0 (only one RXQ available)

/* We need to allocate a whole Dual INTRL2 Controller for recycling, */
/* because when CSB is disabled we will use most of the */
/* associated SYSTEMPORT_INTC_x_MAPPING registers, which are shared */
/* between the 2 interrupts */
#define SYSPORT_DRIVER_RECYCLE_INTC_0  2

// Do not allocate INTR 3 (reserved for RECYCLE, see above)

#define SYSPORT_DRIVER_USER_INTC       4

#endif /* CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

#else /* !CONFIG_BCM_CROSSBOW */

// RXQ INTC: 0 to ARCHER_DMA_RXQ_MAX-1

#define SYSPORT_DRIVER_RECYCLE_INTC_0  ARCHER_DMA_RXQ_MAX

#endif /* CONFIG_BCM_CROSSBOW */

#define SYSPORT_DRIVER_ENET_PADDING_LEN  60 // bytes

#define SYSPORT_DRIVER_RXQ_INDEX_WAN     0
#define SYSPORT_DRIVER_RXQ_INDEX_LAN     0

typedef enum {
    SYSPORT_DRIVER_SWITCH_INTERNAL=0,
    SYSPORT_DRIVER_SWITCH_EXTERNAL,
    SYSPORT_DRIVER_SWITCH_STACKED_BRCM_TAG,
    SYSPORT_DRIVER_SWITCH_STACKED_VLAN_TAG,
    SYSPORT_DRIVER_SWITCH_NONE,
    SYSPORT_DRIVER_SWITCH_ITEMS
} sysport_driver_switch_t;

typedef enum {
    SYSPORT_DRIVER_MLT_CMD_WRITE,
    SYSPORT_DRIVER_MLT_CMD_SEARCH,
    SYSPORT_DRIVER_MLT_CMD_CLEAR,
    SYSPORT_DRIVER_MLT_CMD_MAX
} sysport_driver_mlt_cmd_t;

#if !IS_ENABLED(CONFIG_BCM_CROSSBOW)

typedef struct {
    union {
        struct {
            uint32_t mac_da_47_32 : 16;
            uint32_t rxq_index    : 3;
            uint32_t mac_da_type  : 1; // sysport_mlt_mac_addr_type_t
            uint32_t valid        : 1;
            uint32_t reserved     : 11;
        };
        uint32_t data1;
    };
    union {
        uint32_t mac_da_31_0;
        uint32_t data0;
    };
} sysport_driver_mlt_data_t;

#define sysport_driver_mlt_index_t sysport_mlt_index_t

#else /* CONFIG_BCM_CROSSBOW */

typedef union {
    struct {
        uint32_t macda_high   : 16;
        uint32_t valid        : 1;
        uint32_t match_status : 1;
        uint32_t reserved     : 2;
        uint32_t index        : 8;
        uint32_t cmd          : 3;
        uint32_t start_busy   : 1;
    };
    uint32_t u32;
} sysport_driver_mlt_index_t;

typedef struct {
    union {
        struct {
            uint32_t mac_da_47_32 : 16;
            uint32_t valid        : 1;
            uint32_t reserved     : 15;
        };
        uint32_t data1;
    };
    union {
        uint32_t mac_da_31_0;
        uint32_t data0;
    };
} sysport_driver_mlt_data_t;

#endif /* CONFIG_BCM_CROSSBOW */

#define SYSPORT_DRIVER_MLT_CMD_TIMEOUT     -4
#define SYSPORT_DRIVER_MLT_CMD_ERROR       -3
#define SYSPORT_DRIVER_MLT_CMD_MISS_FULL   -2
#define SYSPORT_DRIVER_MLT_CMD_MISS        -1
#define SYSPORT_DRIVER_MLT_CMD_SUCCESS      0
#define SYSPORT_DRIVER_MLT_CMD_MISS_WRITE   1
#define SYSPORT_DRIVER_MLT_CMD_HIT_WRITE    2
#define SYSPORT_DRIVER_MLT_CMD_HIT          3

#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
void sysport_driver_tcp_pure_ack_enable(int enable);

void sysport_driver_elt_write(int cam_index, uint16_t ethertype);
#endif

void sysport_driver_parser_mode_set(int l3_force);

int sysport_driver_mlt_cmd(sysport_driver_mlt_cmd_t cmd,
                           sysport_driver_mlt_data_t *data_p,
                           sysport_driver_mlt_index_t *index_p);

void sysport_driver_spe_config(int enable, archer_phys_addr_t phys_addr);

#define SYSPORT_DRIVER_SPE_CMD_INVALIDATE    0
#define SYSPORT_DRIVER_SPE_CMD_SET_STATIC    1
#define SYSPORT_DRIVER_SPE_CMD_CLEAR_STATIC  2

int sysport_driver_spe_cmd(int cmd, uint16_t cmdlist_index);

int sysport_driver_queue_map(void *arg_p);

int sysport_driver_switch_queue_to_txq_index(unsigned int logical_port,
                                             unsigned int switch_queue,
                                             int *txq_index_p);

int sysport_driver_switch_queue_to_tdma_index(int logical_port, int switch_queue);

int sysport_driver_txq_index_to_tdma_index(int logical_port, int txq_index, int *tdma_index_p);

int sysport_driver_nbr_of_brcm_tags_get(unsigned int logical_port, unsigned int txq_index,
                                        int *nbr_of_brcm_tags_p);

int sysport_driver_dev_to_logical_port(void *dev, unsigned int *logical_port_p);

int sysport_driver_logical_port_to_phys_port(unsigned int logical_port, int *phys_port_p);

int sysport_driver_logical_port_to_rsb_port(unsigned int logical_port, int *rsb_port_p);

int sysport_driver_logical_port_to_phy(unsigned int logical_port, sysport_rsb_phy_t *phy_p);

int sysport_driver_vlan_ingress_port_overwrite(unsigned int logical_port, int *rsb_port_p);

int sysport_driver_context_eth_wan_phy(unsigned int logical_port, sysport_rsb_phy_t *phy_p);

int sysport_driver_lookup_port_map(void *arg_p);

#define sysport_driver_interrupt_dump(_intf_index, _intc)       \
    __sysport_driver_interrupt_dump(_intf_index, _intc, #_intc)

void __sysport_driver_interrupt_dump(int intf_index, int intc, char *name);

void sysport_driver_port_dump(void);

#if defined(CC_SYSPORT_DRIVER_TM)
void sysport_tm_enable(int enable);

int sysport_tm_enabled(void);

void sysport_tm_stats(void);

int sysport_tm_stats_get(int logical_port, int queue_index,
                         uint32_t *txPackets_p, uint32_t *txBytes_p,
                         uint32_t *droppedPackets_p, uint32_t *droppedBytes_p);

int sysport_tm_queue_set(int logical_port, int queue_index,
                         int min_kbps, int min_mbs, int max_kbps, int max_mbs);

int sysport_tm_queue_get(int logical_port, int queue_index,
                         int *min_kbps_p, int *min_mbs_p, int *max_kbps_p, int *max_mbs_p);

int sysport_tm_port_set(int logical_port, int kbps, int mbs);

int sysport_tm_phy_set(int logical_port, int kbps, int mbs);

int sysport_tm_port_get(int logical_port, int *kbps_p, int *mbs_p);

int sysport_tm_arbiter_set(int logical_port, sysport_tm_arbiter_t sysport_tm_arbiter);

int sysport_tm_arbiter_get(int logical_port, sysport_tm_arbiter_t *sysport_tm_arbiter_p);

int sysport_tm_mode_set(int logical_port, sysport_tm_mode_t mode);

int sysport_tm_mode_get(int logical_port, sysport_tm_mode_t *mode_p);

int sysport_tm_drop_set(int logical_port, int queue_index,
                        archer_drop_config_t *drop_config_p);

int sysport_tm_drop_get(int logical_port, int queue_index,
                        archer_drop_config_t *drop_config_p);
#endif /* CC_SYSPORT_DRIVER_TM */

#if defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766) || defined(CONFIG_BCM96764)
int sysport_hw_tm_port_arbiter_set(unsigned int logical_port, sysport_hw_tm_arbiter_t arbiter);
int sysport_hw_tm_port_arbiter_get(unsigned int logical_port, sysport_hw_tm_arbiter_t *arbiter_p);
int sysport_hw_tm_txq_credit_set(unsigned int logical_port, unsigned int switch_queue, int credit);
int sysport_hw_tm_txq_credit_get(unsigned int logical_port, unsigned int switch_queue, int *credit_p);
int sysport_hw_tm_txq_size_get(unsigned int logical_port, unsigned int switch_queue, int *size_p);
#endif
#if defined(HW_TXQ_SHAPER)
int sysport_hw_tm_queue_set(unsigned int logical_port, unsigned int switch_queue, int min_kbps, int min_mbs, int max_kbps, int max_mbs);
int sysport_hw_tm_queue_get(unsigned int logical_port, unsigned int switch_queue, int *min_kbps_p, int *min_mbs_p, int *max_kbps_p, int *max_mbs_p);
int sysport_hw_tm_port_set(unsigned int logical_port, int kbps, int mbs);
int sysport_hw_tm_port_get(unsigned int logical_port, int *kbps_p, int *mbs_p);
void sysport_hw_tm_enable(int enable);
void sysport_hw_tm_stats(void);
void sysport_hw_tm_queue_size_get(void);
void sysport_hw_tm_queue_size_reset(void);
void sysport_hw_tm_queue_size_save(void);
void sysport_hw_tm_queue_size_set(unsigned int q_index, int log2);
#endif

int sysport_crl_enable(int logical_port, int enable);
int sysport_crl_set(int logical_port, int kbps, int mbs);
int sysport_crl_get(int logical_port, int *kbps_p, int *mbs_p);
void sysport_crl_stats(void);

int sysport_driver_drop_config_set(unsigned int logical_port, unsigned int switch_queue,
                                   archer_drop_config_t *drop_config_p);

int sysport_driver_drop_config_get(unsigned int logical_port, unsigned int switch_queue,
                                   archer_drop_config_t *drop_config_p);

uint32_t sysport_driver_tx_qsize_get(void);

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
void sysport_driver_tm_txq_stats(int intf_index);
#else
void sysport_driver_stats(void);
#endif

int sysport_driver_txq_stats_get(unsigned int logical_port, unsigned int switch_queue,
                                 archer_txq_stats_t *stats_p);

void sysport_driver_reg_dump(void);

int sysport_driver_host_bind(archer_host_hooks_t *hooks_p);

int sysport_driver_host_config(void *arg_p);

void *sysport_driver_buffer_cache_alloc(void);
void sysport_driver_buffer_cache_free(uint8_t *pData);

int __init sysport_driver_construct(void);

int sysport_wol_init(void);
void sysport_wol_intf_dev_mapping (int port_idx, bcmSysport_BlogChnl_t *blog_chnl);
void sysport_wol_mpd_cfg (archer_mpd_cfg_t *mpd_cfg);
void sysport_wol_enter (char *dev_name);

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#if defined(CC_SYSPORT_DRIVER_USER_IRQ)
#define SYSPORT_DRIVER_USER_IRQ_INTF_INDEX  0
typedef irqreturn_t (* sysport_driver_user_irq_handler_t)(int irq, void *param);
void sysport_driver_user_irq_disable(int irq);
void sysport_driver_user_irq_enable(int irq);
void sysport_driver_user_irq_clear(int irq);
void sysport_driver_user_irq_set(int irq);
uint32_t sysport_driver_user_irq_status(void);
int sysport_driver_user_irq_register(sysport_driver_user_irq_handler_t handler, void *param,
                                     uint32_t *irq_set_phys_addr_p);
#endif
#endif

#endif  /* defined(__SYSPORT_DRIVER_H_INCLUDED__) */
