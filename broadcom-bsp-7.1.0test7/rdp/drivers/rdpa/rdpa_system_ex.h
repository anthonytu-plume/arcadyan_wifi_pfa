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
* :>
*/

#ifndef _RDPA_SYSTEM_EX_H_
#define _RDPA_SYSTEM_EX_H_

#include "rdpa_int.h"
#include "ru_types.h"
#include "rdp_common.h"
#include "rdd_natc.h"

/* Number of CPU interrupt IDs managed by the IRQ allocator (must equal CPU_INTERRUPT_NUM_OF) */
#define RDPA_CPU_IRQ_NUM_OF  32

/* system object private data */
typedef struct
{
    rdpa_sw_version_t sw_version;
    rdpa_system_init_cfg_t init_cfg;
    rdpa_system_cfg_t cfg;
    rdpa_qm_cfg_t qm_cfg;
    rdpa_natc_tbl_cfg_t natc_tbl_cfg[RDD_NATC_NUM_TABLES];
    rdpa_counter_cfg_t counter_cfg;
    rdpa_packet_buffer_cfg_t packet_buffer_cfg;
    uint16_t dp_bitmask[2];
    rdpa_tpid_detect_cfg_t tpids_detect[rdpa_tpid_detect__num_of];
    rdpa_cpu_tc  high_prio_tc_thresh;
    rdpa_parser_cfg_t  parser_cfg;
    uint16_t dos_attack_cfg;
    uint32_t irq_alloc_bmap;                      /* bit i set = slot i is allocated */
    rdpa_rnr_irq_t rnr_irq[RDPA_CPU_IRQ_NUM_OF]; /* isr pointer per allocated slot */
} system_drv_priv_t;

void rdpa_system_is_hw_cso_and_sq_inc(void);

int system_attr_tod_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_dp_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index);
int system_attr_dp_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_dp_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_ingress_drop_read(void *val, uint32_t size);
int system_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_debug_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_debug_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_pre_init_ex(struct bdmf_object *mo);
int system_post_init_ex(struct bdmf_object *mo);
int system_attr_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_clock_gate_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_clock_gate_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);

int system_power_mode_refresh(void);
int system_attr_power_mode_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);

int system_attr_fll_count_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_flldes_buffavail_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_fll_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, 
    void *val, uint32_t size);
int system_attr_xlif_rx_if_oflw_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, 
    void *val, uint32_t size);
int system_data_path_init(void);
int system_data_path_init_set_port_profile(bdmf_index index, bdmf_boolean port_enable, port_speed_e port_speed);

bdmf_error_t rdpa_buffer_cong_mgmt_enable(struct bdmf_object *mo, bdmf_boolean enable);
bdmf_error_t rpda_fw_flush_enable(struct bdmf_object *mo, bdmf_boolean enable);
int system_post_init_wan(rdpa_port_type port_type, rdpa_emac wan_emac, rdpa_speed_type speed);
int system_post_init_port_cfg_switch(m_port_cfg_t port_cfg);
int system_data_path_init_fiber(rdpa_port_type wan_type, rdpa_speed_type speed);


#if defined(BCM_DSL_XRDP)
int system_data_path_init_dsl(void);
#endif
int system_data_path_init_gbe(rdpa_emac wan_emac);
int system_data_path_port_cfg_switch(m_port_cfg_t port_cfg);

int _tpid_detect_cfg(struct bdmf_object * const mo, rdpa_tpid_detect_t tpid_detect,
    const rdpa_tpid_detect_cfg_t * const tpid_detect_cfg);
int system_post_init_enumerate_emacs(struct bdmf_object *mo);



int system_attr_cpu_reason_to_tc_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_cpu_reason_to_tc_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
/* "counter_cfg" attribute "write" callback */
int system_counter_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_port_tm_core_map_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_fpm_isr_delay_timer_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_fpm_isr_delay_timer_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_natc_counter_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_natc_counter_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_ih_cong_threshold_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_ih_cong_threshold_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_ing_cong_ctrl_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int system_attr_ing_cong_ctrl_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_parser_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int system_attr_dos_attack_cfg_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);
int rdpa_system_tpid_idx_get(uint16_t tpid_val);
uint16_t rdpa_system_tpid_get_by_idx(int tpid_idx);
int _packet_buffer_cfg(const rdpa_packet_buffer_cfg_t *pb_cfg);
void rdpa_system_set_global_token_allocation(const rdpa_packet_buffer_cfg_t *pb_cfg);
void rdpa_system_set_global_token_allocation_ug_on(uint8_t enable);
int system_attr_fpm_resources_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);

void system_destroy_ex(struct bdmf_object *mo);

uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);
void remap_ru_block_single_instance(ru_block_rec *ru_block, uintptr_t virt_base,  uint32_t phys_base);
void remap_ru_blocks(void);
int rdp_get_init_params(rdpa_system_init_cfg_t *system_init_cfg);
rdpa_natc_tbl_cfg_t *_rdpa_system_natc_tbl_cfg_get(void);
const rdpa_system_init_cfg_t *_rdpa_system_init_cfg_get(void);
const rdpa_qm_cfg_t *_rdpa_system_qm_cfg_get(void);
const rdpa_sw_version_t *_rdpa_system_sw_version_get(void);
rdpa_packet_buffer_cfg_t *_rdpa_system_packet_buffer_cfg_get(void);
const rdpa_system_cfg_t *_rdpa_system_cfg_get(void);

#define NUM_TABLE_ENTRIES_256  256
#define NUM_TABLE_ENTRIES_512  512
#define NUM_TABLE_ENTRIES_1024 1024

void system_drv_init_ex(void);
void rdpa_bbh_tx_print_accum_stats(bdmf_session_handle session, int idx);

#define RDPA_INVALID_MAC_INDEX 0xFF
int system_host_mac_address_table_delete_ex(bdmf_index index);
int system_host_mac_address_table_read_ex(bdmf_index index, bdmf_mac_t *entry, uint32_t size);
int system_host_mac_address_table_find_ex(bdmf_index *index, const bdmf_mac_t *entry, uint32_t size);
int system_host_mac_address_table_add_ex(bdmf_index *index, const bdmf_mac_t *entry, uint32_t size);
int system_host_mac_address_table_get_next_ex(bdmf_index *index);
int system_host_mac_address_table_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index);

#define RDPA_SYSTEM_HOST_MAC_ADDRESS_TABLE_SIZE       (DRV_PARSER_DA_FILTER_NUM)

#endif

