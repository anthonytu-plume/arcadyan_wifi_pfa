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

#ifndef _RDPA_COMMON_H_
#define _RDPA_COMMON_H_

#include "rdpa_types.h"
#include "bdmf_dev.h"
#include "bdmf_errno.h"
#include "rdpa_port.h"
#include "rdpa_flow_idx_pool.h"
#include "packing.h"

#define DRV_NO_DATA_1B      (0xFFU)
#define DRV_NO_DATA         (0xFFFFU)

#define SPRINTF_CHECK_RET(ret, buf, avail_size, args...)            \
    do                                                              \
    {                                                               \
        int _str_len = snprintf(buf, avail_size, ##args);           \
        if (_str_len < 0 || (uint32_t)(_str_len) >= (avail_size))   \
            return ret;                                             \
        buf += _str_len;                                            \
        avail_size -= _str_len;                                     \
        if (!avail_size)                                            \
            return ret;                                             \
    } while (0)

#define IRQ_NAME_QUEUE    "queue"

int rdpa_wl_metadata_val_to_s(uint32_t wl_meta, char *sbuf, uint32_t size, int is_mcast);
bdmf_error_t rdpa_obj_get(struct bdmf_object **rdpa_objs, int max_rdpa_objs_num, int index, struct bdmf_object **mo);
int rdpa_dir_index_get_next(rdpa_dir_index_t *dir_index, bdmf_index max_index);
void replace_ownership(bdmf_object_handle current_mo, bdmf_object_handle new_mo, bdmf_object_handle owner);
int rdpa_flow_get_next(rdpa_flow_idx_pool_t *pool_p, bdmf_index *index, rdpa_flow_t type);
int rdpa_flow_get_ids(rdpa_flow_idx_pool_t *pool_p, uint32_t rdpa_flow_idx, 
                      uint32_t *rdpa_flow_id, uint32_t *rdd_flow_id, rdpa_flow_t type);
int rdpa_clients_vector_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size);
void rdpa_common_update_cntr_results_uint32_offset(void *stat_buf, void *accumulative_stat_buf, uint32_t stat_offset_in_bytes, uint32_t buf_size, uint32_t cntr_result);
void rdpa_common_update_cntr_results_uint32(uint32_t *stat_buf, uint32_t *accumulative_stat_buf, uint32_t cntr_result);
void rdpa_common_reset_cntr_results_uint32(void *accumulative_stat_buf, uint32_t stat_offset_in_bytes);
void rdpa_common_update_cntr_results_uint64(uint64_t *stat_buf, uint64_t *accumulative_stat_buf, uint64_t cntr_result);

typedef enum
{
    rdpa_stat_pckts_id,
    rdpa_stat_bytes_id
} rdpa_stat_elements_ids_t;

static inline uint32_t _get_rdpa_stat_offset(rdpa_stat_elements_ids_t id)
{
    uint32_t offset_in_bytes[rdpa_stat_bytes_id + 1] =
    {
        offsetof(rdpa_stat_t, packets),
        offsetof(rdpa_stat_t, bytes)
    };

    return offset_in_bytes[id];
}

typedef struct queue_id_info
{
    int rc_id;                                        /* rdd rate controller index */
    int queue;                                        /* physical queue in  RDD  */
    int channel;                                      /* physical channel in RDD   */
} queue_info_t;

typedef enum
{
    rdpa_reserved_option_0,            /* bit 0 is reserved */
    rdpa_ecn_ipv6_remarking_option,    /* bit 1 set ECN IPV6 option */
    rdpa_reserved1,
    rdpa_cpu_mirroring_option,         /* bit 3 enable cpu mirroring option */
    rdpa_vid0_for_untagged_option,     /* bit 4 enable using VID-0 configuration for both untagged and priority tagged traffic */
    rdpa_reserved2,
    rdpa_fc_force_l2_hdr_copy,         /* bit 6 force l2 header copy when creating flow-cache flows */
} rdpa_system_options_types;

#ifdef BDMF_DRIVER
/*
 * Enum tables for framework CLI access
 */

/* Ariel: those tables should be removed */
extern const bdmf_attr_enum_table_t rdpa_wlan_ssid_enum_table;

extern const bdmf_attr_enum_table_t rdpa_emac_enum_table;
extern const bdmf_attr_enum_table_t rdpa_port_type_enum_table;
extern const bdmf_attr_enum_table_t rdpa_wan_type_enum_table;
extern const bdmf_attr_enum_table_t rdpa_forward_action_enum_table;
extern const bdmf_attr_enum_table_t rdpa_filter_action_enum_table;
extern const bdmf_attr_enum_table_t rdpa_traffic_dir_enum_table;
extern const bdmf_attr_enum_table_t rdpa_port_frame_allow_enum_table;
extern const bdmf_attr_enum_table_t rdpa_qos_method_enum_table;
extern const bdmf_attr_enum_table_t rdpa_ip_version_enum_table;
extern const bdmf_attr_enum_table_t rdpa_forward_mode_enum_table;
extern const bdmf_attr_enum_table_t rdpa_classify_mode_enum_table;
extern const bdmf_attr_enum_table_t rdpa_disc_prty_enum_table;
extern const bdmf_attr_enum_table_t rdpa_iq_priority_enum_table;
extern const bdmf_attr_enum_table_t rdpa_flow_dest_enum_table;
extern const bdmf_attr_enum_table_t rdpa_cpu_reason_enum_table;
extern const bdmf_attr_enum_table_t rdpa_epon_mode_enum_table;
extern const bdmf_attr_enum_table_t rdpa_ic_act_vect_enum_table;
extern const bdmf_attr_enum_table_t rdpa_ic_dei_command_enum_table;
extern const bdmf_attr_enum_table_t rdpa_bpm_buffer_size_enum_table;
extern const bdmf_attr_enum_table_t rdpa_ic_trap_reason_enum_table;
extern const bdmf_attr_enum_table_t rdpa_filter_enum_table;
extern const bdmf_attr_enum_table_t rdpa_speed_type_enum_table;
extern const bdmf_attr_enum_table_t rdpa_protocol_filters_table;
extern const bdmf_attr_enum_table_t rdpa_tc_enum_table;
extern const bdmf_attr_enum_table_t port_speed_enum_table;
extern const bdmf_attr_enum_table_t rdpa_l2_flow_key_exclude_enum_table;
extern const bdmf_attr_enum_table_t rdpa_stat_type_enum_table;
extern const bdmf_attr_enum_table_t rdpa_iptv_mcast_prefix_filter_enum_table;
extern const bdmf_attr_enum_table_t rdpa_iptv_lookup_method_enum_table;
extern const bdmf_attr_enum_table_t rdpa_dos_attack_reason_enum_table;
extern const bdmf_attr_enum_table_t rdpa_port_meters_table;
extern const bdmf_attr_enum_table_t rdpa_fpi_mode_table;
extern const bdmf_attr_enum_table_t rdpa_tm_map_port_enum_table;
extern const bdmf_attr_enum_table_t rdpa_natc_table_name_enum_table;
extern const bdmf_attr_enum_table_t rdpa_natc_memory_shared_enum_table;
#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
extern int rdpa_irq_get_byname(const char *name);
extern int rdpa_irq_get_byname_index(const char *name, int index);
#endif
#endif /* #ifdef BDMF_DRIVER */

#endif
