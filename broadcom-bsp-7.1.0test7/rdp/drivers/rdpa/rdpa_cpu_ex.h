/*
* <:copyright-BRCM:2013-2015:proprietary:standard
*
*    Copyright (c) 2013-2015 Broadcom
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
 :>
*/

#ifndef _RDPA_CPU_EX_H_
#define _RDPA_CPU_EX_H_

#include "rdpa_cpu_basic.h"
#include "rdpa_port_int.h"
#include "rdp_cpu_ring.h"

/* tx_debug_mode - structure underlying tx_debug attribute */
typedef struct
{
    bdmf_boolean enable;    /* Turn debug on */
} cpu_tx_dump_mode_t;

#define RDPA_CPU_MAX_NUM_OF_QUEUES_PER_OBJ RDPA_CPU_MAX_QUEUES

/* host object private data */
typedef struct {
    /* rx data */
    rdpa_cpu_port index;
    int cpu_id;     /* CPU id for SMP */
    uint32_t num_queues;
    /* Actual number of rings is less (RDPA_CPU_MAX_NUM_OF_QUEUES_PER_OBJ), but we store RING_ID_NUM_OF to simplify
     * access to ring and recycle rings */
    rdpa_cpu_rxq_cfg_t rxq_cfg[RING_ID_NUM_OF];
    rdpa_cpu_rx_stat_t rxq_stat[RING_ID_NUM_OF];
    rdpa_cpu_rx_stat_t accumulative_rxq_stat[RING_ID_NUM_OF];
    bdmf_boolean       rxq_allocated_by_rdp[RING_ID_NUM_OF];
#ifdef RDP_SIM
    bdmf_boolean       rxq_intr_allocated_by_rdp[RING_ID_NUM_OF];
#endif
    uint32_t reason_stat[rdpa_cpu_reason__num_of];
    reason_stat_extern_callback_t reason_stat_external_cb; /* Reason statistics external callback - optional */

    rdpa_cpu_tx_stat_t tx_stat;
    cpu_tx_dump_mode_t tx_dump;
    bdmf_object_handle port_obj;
    bdmf_object_handle sched_obj;

    /* TC to RXQ mapping */
    uint8_t tc_to_rxq[RDPA_CPU_TC_NUM];

    /* RDD rxq mapping */
    uint8_t rxq_to_rdd_rxq[RING_ID_NUM_OF];

    uint64_t dump_reasons_vector; /**< Dump rx data per specific CPU reasons \XRDP_LIMITED*/
    bdmf_object_handle dump_port_obj;
} cpu_drv_priv_t;

#define CPU_DUMP_TX_DATA(type, ptr, len, info, vport) \
    do {\
        bdmf_session_print(NULL, \
            "Tx " type " : method:%s port:%s queue_id:%u flow:%d -> %d bytes\n",\
            bdmf_attr_get_enum_text_hlp(&cpu_tx_method_enum_table, info->method),\
            rdpa_port_dev_name_get(vport),\
            (int)info->x.wan.queue_id, (int)info->x.wan.flow, (int)len);\
        bdmf_session_hexdump(NULL, ptr, 0, len);\
    } while (0)


#define CPU_CHECK_DUMP_PBUF(pbuf, info, vport) \
    do { \
        if (unlikely(cpu_object_data->tx_dump.enable)) \
            CPU_DUMP_TX_DATA("pbuf", pbuf->data, pbuf->length, info, vport); \
    } while (0)

#define CPU_CHECK_DUMP_SYSB(sysb, info, vport) \
    do { \
        if (unlikely(cpu_object_data->tx_dump.enable)) \
        { \
            CPU_DUMP_TX_DATA("sysb", bdmf_sysb_data(sysb), \
                bdmf_sysb_length(sysb), info, vport); \
        } \
    } while (0)

#define CPU_CHECK_DUMP_RDD_RC(type, rdd_rc) \
    do {\
        if (cpu_object_data->tx_dump.enable) \
        { \
            bdmf_session_print(NULL, "Tx " type " completed. rdd_rc = %d\n", \
                rdd_rc);\
        } \
    } while (0)

int cpu_post_init_ex(struct bdmf_object *mo);
void cpu_destroy_ex(struct bdmf_object *mo);

int cpu_drv_init_ex(struct bdmf_type *drv);
void cpu_drv_exit_ex(struct bdmf_type *drv);
void _dump_packet(char *name, rdpa_cpu_port cpu_port, bdmf_index queue, rdpa_cpu_rx_info_t *info, uint32_t dst_ssid);

int cpu_attr_tc_to_rxq_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int cpu_attr_tc_to_rxq_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);

/* Interrupts */
int cpu_attr_int_connect_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int cpu_attr_int_enabled_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int cpu_attr_int_enabled_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int cpu_attr_rxq_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);

int _check_queue_range(cpu_drv_priv_t *cpu_data, uint32_t queue_number);

void rdpa_cpu_ring_read_idx_sync(rdpa_cpu_port port, bdmf_index queue);

int cpu_reason_cfg_validate_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int cpu_reason_cfg_rdd_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int cpu_meter_is_configured(int meter);
int cpu_attr_reason_cfg_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int cpu_attr_reason_cfg_write_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int cpu_attr_reason_get_next_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index);

int cpu_attr_reason_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int cpu_attr_reason_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index);
int cpu_attr_reason_cfg_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size);
int _rdpa_cpu_stat_get(rdpa_cpu_port index, rdpa_stat_tx_rx_t *stat);

int rdpa_cpu_loopback_packet_get(rdpa_cpu_loopback_type loopback_type, bdmf_index queue, bdmf_sysb *sysb,
    rdpa_cpu_rx_info_t *info);

int rdpa_cpu_packet_get(rdpa_cpu_port port, bdmf_index queue, rdpa_cpu_rx_info_t *info);

void cpu_rxq_cfg_params_init_ex(rdpa_cpu_rxq_cfg_t *rx_cfg, uint32_t *entry_size, uint32_t *init_write_idx);
void cpu_rxq_cfg_indecies_get(cpu_drv_priv_t *cpu_data, uint8_t *first_rxq_idx, uint8_t *last_rxq_idx);
int cpu_rxq_cfg_max_num_set(cpu_drv_priv_t *cpu_data);
uint8_t cpu_rdd_rxq_idx_get(cpu_drv_priv_t *cpu_data, bdmf_index rxq_idx);
uint8_t cpu_rdd_intr_idx_get(cpu_drv_priv_t *cpu_data, bdmf_index rxq_idx);
uint8_t cpu_ring_intr_idx_get(uint8_t rdd_ring_idx);
void cpu_ring_intr_map_clear(uint8_t rdd_ring_idx);
void cpu_ring_intr_map_set(uint8_t rdd_ring_idx, uint8_t intr_idx);
#ifdef RDP_SIM
void cpu_ring_intr_rx_connect(uint8_t rdd_ring_idx, uint8_t intr_idx,
    rdpa_cpu_port cpu_port, bdmf_index queue_idx);
#endif

int cpu_rxq_cfg_size_validate_ex(cpu_drv_priv_t *cpu_data, rdpa_cpu_rxq_cfg_t *rxq_cfg);
void rdpa_cpu_rx_meter_clean_stat(int32_t counter_id);

#define CPU_MAX_QUEUES_VAL (RDPA_CPU_MAX_QUEUES - 1)

/* Reason to meter configuration. */
typedef rdpa_cpu_reason_cfg_t rdpa_cpu_reason_cfg_t_ex[rdpa_cpu_reason__num_of];

void cpu_drv_init_reason_ex(rdpa_cpu_reason_cfg_t_ex *reason_cfg);
int cpu_meter_print_format_ex(rdpa_cpu_reason_cfg_t *cfg, uint32_t size, char *p);
int cpu_attr_rxq_stat_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
void cpu_rxq_stat_read_add_from_rdd_ex(cpu_drv_priv_t *cpu_data,
    bdmf_index index);

/* ISR callback type used only by management rings (recycle, feed) */
typedef int (*rdpa_cpu_rxq_rx_isr_cb_t)(int irq, void *priv);

int rdpa_cpu_mgmt_ring_init(uint8_t rdd_ring_idx, rdpa_cpu_rxq_cfg_t *rx_cfg, rdpa_cpu_rxq_rx_isr_cb_t rx_isr, bdmf_boolean enable_interrupt);
void rdpa_cpu_mgmt_ring_uninit(uint8_t rdd_ring_idx);

int rdpa_cpu_mgmt_rings_init(void);
void rdpa_cpu_mgmt_rings_uninit(void);

void rdpa_cpu_tx_disable(bdmf_boolean en);
int rdpa_cpu_recycle_isr_wrapper(int irq, void *priv);
void cpu_tx_free_buffer(pbuf_t *pbuf);
int rdpa_cpu_send_pbuf(pbuf_t *pbuf, const rdpa_cpu_tx_info_t *info, ddr_token_info_t *token_info);
int rdpa_cpu_send_dhd_sysb(bdmf_sysb sysb, RING_CPU_TX_DESCRIPTOR_STRUCT *ring_cpu_tx_descriptor);
void _dump_packet_ex(char *name, rdpa_cpu_port port, bdmf_index queue, rdpa_cpu_rx_info_t *info, uint32_t dst_ssid);

#if defined(CPU_METER_BY_POLICER)
int32_t cpu_attr_meter_to_polcer_idx_get(int32_t meter_idx);
int32_t cpu_attr_policer_update(int32_t meter_idx, rdpa_cpu_meter_cfg_t *meter_cfg);
int32_t cpu_attr_policer_create(int32_t meter_idx, rdpa_cpu_meter_cfg_t *meter_cfg);
#endif

#endif

