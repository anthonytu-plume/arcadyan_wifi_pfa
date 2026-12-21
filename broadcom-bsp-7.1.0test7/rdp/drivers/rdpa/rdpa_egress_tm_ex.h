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
/*
 * rdpa_egress_tm_ex.h
 *
 * rdpa_egress_tm interface toward RDD implementations.
 */

#ifndef RDPA_EGRESS_TM_EX_H_
#define RDPA_EGRESS_TM_EX_H_

/***************************************************************************
 * Type and prototypes common to XRDP and CRDP egress_tm implmentations.
 **************************************************************************/

/* Unlimited rate */
#if defined(BCM6846) || defined(BCM63146)
#define RDD_RATE_UNLIMITED      0x7FFF0000
#else
#define RDD_RATE_UNLIMITED      0x260000000
#endif

#define RDPA_MAX_QUEUE_COUNTERS         130

/* weight quantum */
#define RDD_WEIGHT_QUANTUM      256

/* rate quantum */
#define RDD_RATE_QUANTUM        250

#define BITS_IN_BYTE            8

#define RDPA_NUM_QUEUES_IN_BASIC_SCHED      8           /* Max number of queues controlled by basic scheduler */
#define RDPA_NUM_QUEUES_IN_SECONDARY_SCHED  4           /* Max number of queues controlled by a generic secondary scheduler */
#define RDPA_NUM_QUEUES_IN_L4S_DUALQ        2           /* Max number of queues controlled by L4S secondary scheduler */

/* Max number of sub-channels in WAN channel group (LLID) */
#define RDPA_MAX_WAN_SUBCHANNELS        9

/* egress tm object private data */
typedef struct
{
    bdmf_index index; /* egress tm index */
    rdpa_traffic_dir dir;       /* US / DS modified according to port_mapping array */
#ifdef TM_C_CODE
    tm_identifier_e tm_identity; /* specifie TM core to configure*/
#endif
    rdpa_port_type wan_type; /* If US, the type of WAN interface */
    rdpa_tm_level_type level; /* Scheduler level */
    rdpa_subsidiary_type subsidiary_type; /* Subsidiary Egress TM type */
    rdpa_tm_sched_mode mode; /* Scheduler mode */
    rdpa_tm_enable_cfg_t enable_cfg; /* enable/disable + flush*/
    bdmf_boolean aqm_stats; /* Collect AQM statistics */
    bdmf_boolean overall_rl; /* overall RL */
    rdpa_tm_service_queue_t service_q; /* service queue */
    void *service_queue_ddr_addr; /* service queue address */
    uint8_t num_queues; /* Number of queues */
    rdpa_tm_num_sp_elem num_sp_elements; /* Number of SP scheduling elements for SP_WRR mode */

    /* Subsidiary egress tms - Index in this vector determines the input index at which the subsidiary egress_tm is connected to the master egress_tm */
    struct bdmf_object *sub_tms[RDPA_TM_MAX_SCHED_ELEMENTS];
    /* Subsidiary queues     - Index in this vector determines the input index at which the queue                is connected to the master egress_tm */
    rdpa_tm_queue_cfg_t queue_cfg[RDPA_MAX_EGRESS_QUEUES];
    pd_offload_ddr_queue_t ddr_queue[RDPA_MAX_EGRESS_QUEUES];
    /* 1 if queue id is assigned */
    bdmf_boolean queue_id_assigned[RDPA_MAX_EGRESS_QUEUES];
    /* # of times queue is configured in RDD
     * (0..num_of_channels_bound_to_hierarchy) */
    int queue_configured[RDPA_MAX_EGRESS_QUEUES];
    uint32_t weight; /* Weight for WRR scheduling */
    rdpa_tm_orl_prty orl_prty; /* Priority for overall rate limiter */
    rdpa_tm_rl_rate_mode rl_rate_mode; /* support BE rate in subsidiaries */
    bdmf_object_handle rl_cfg; /**< Rate limit Object for egress_tm */

    struct bdmf_object *this; /* This TM reference */

    /* Back reference to upper level egress tm object */
    struct bdmf_object *upper_level_tm;
} tm_drv_priv_t;

/* 
 * Utilities
 */

/* Overall driver init - XRDP/CRDP specific part */
#if (CHIP_VER >= RDP_GEN_100)
int egress_tm_post_init_ex(struct bdmf_object *mo);
#endif
int egress_tm_drv_init_ex(void);

bdmf_boolean egress_tm_is_service_q(tm_drv_priv_t *tm);
bdmf_boolean egress_tm_is_lan_service_q(struct bdmf_object *mo);

/* initialize tm_identity */
bdmf_error_t _egress_tm_tm_index_to_dir_map(struct bdmf_object *mo);
/* Set-up overall rate limiter - single channel */
int egress_tm_orl_set_on_channel(struct bdmf_object *mo, tm_channel_t *channel, struct bdmf_object *orl_mo, rdpa_tm_orl_prty orl_prty);
/* Configure number of SP elements  - on a single channel */
int egress_tm_num_sp_elements_config(struct bdmf_object *mo, rdpa_tm_num_sp_elem num_sp_elements);
#if (CHIP_VER >= RDP_GEN_100)
/* Configure egress_tm */
int egress_tm_object_cfg_hw_write(struct bdmf_object *mo);
int egress_tm_object_cfg_hw_clear(struct bdmf_object *mo, bdmf_boolean delete_queue);
int egress_tm_queue_cfg_hw_clear(struct bdmf_object *mo, int index);
#endif
/* Configure / remove egress queue - for all channels
 * It includes adding/removing queue from hash and updating RDD */
int egress_tm_queue_cfg(struct bdmf_object *mo, int index, rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean enable);
int rdpa_egress_tm_queue_copy_to_ddr_save_and_disable(bdmf_object_handle sched, int queue, uint32_t *saved);
int rdpa_egress_tm_queue_copy_to_ddr_restore(bdmf_object_handle sched, int queue, uint32_t saved);
#if (CHIP_VER >= RDP_GEN_100)
/* TX-mirror-to-CPU save/restore table */
typedef struct rdpa_egress_tm_agg_ddr_saved
{
    bdmf_boolean valid;
    bdmf_boolean aggregation_disable;
    uint8_t copy_dec_profile;
} rdpa_egress_tm_agg_ddr_saved_t;

/* Map (scheduler, queue index) to the absolute/global QM queue index - CRDP implementation in
 * crdp/rdpa_egress_tm_ex.c. Returns an error for queue slots that are not configured/mapped; */
int egress_tm_get_qm_q(struct bdmf_object *mo, bdmf_index index, uint32_t *qm_q_idx);
#endif
/* Configure rate controller - for all channels */
int egress_tm_rl_config(struct bdmf_object *mo, rdpa_tm_rl_cfg_t *rl_cfg, int weight, bdmf_boolean enable);
/* Allocate RDD resources, except for queues - for all channels */
int egress_tm_rdd_resources_alloc(struct bdmf_object *mo, bdmf_index index);

int egress_tm_attr_aqm_stats_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);

int egress_tm_attr_rl_object_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int egress_tm_rl_obj_val_to_s_ex(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size);
/* Release RDD resources - on specific channel */
void egress_tm_rdd_resources_free(struct bdmf_object *mo);
bdmf_object_handle egress_tm_get_root_object(bdmf_object_handle mo);

/* "queue_stat" attribute "read" callback */
int egress_tm_attr_queues_stat_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);

/* "queue_stat" attribute "write" callback */
int egress_tm_attr_queue_stat_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);

/* delete single queue from a channel */
int egress_tm_attr_queue_cfg_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index);

bdmf_error_t rdpa_rdd_tx_queue_stat_read(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry, rdpa_stat_1way_t *stat);
bdmf_error_t rdpa_rdd_tx_queue_stat_clear(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry);
int egress_tm_queue_occupancy_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
bdmf_error_t egress_tm_is_empty_on_channel_ex(bdmf_object_handle tm_obj, bdmf_boolean *is_empty);

#ifdef TM_C_CODE
tm_channel_t *egress_tm_channel_get(tm_identifier_e tm_identity, int channel);
#endif
tm_channel_t *egress_tm_channel_get_first(struct bdmf_object *mo);

void rdpa_update_wrr(struct bdmf_object *mo);

int egress_tm_enable_set(struct bdmf_object *mo, bdmf_boolean enable, bdmf_boolean flush);

/* Functions in use by other drivers internally */

#if (CHIP_VER >= RDP_GEN_100)
int _rdpa_egress_tm_object_cfg(bdmf_object_handle tm_obj);
#endif

/* Bind/unbind channel.
 * bind: owner!=NULL, unbind : owner==NULL
 */
int _rdpa_egress_tm_channel_set(bdmf_object_handle tm_obj, bdmf_object_handle owner, rdpa_port_type wan_type, int16_t channel_id);

int _rdpa_egress_tm_channel_enable_set(bdmf_object_handle tm_obj, int channel_id, bdmf_boolean enable);

/* Common egress_tm function prototypes (implementation in rdpa_egress_tm.c) */

/* US / DS / SQ channel contexts */
extern tm_channel_t pon_channels[RDPA_MAX_US_CHANNELS];
extern tm_channel_t eth_channels[RDPA_MAX_DS_CHANNELS];
#ifdef TM_C_CODE
/* real require size is 1, but it use same hash as DS this is WA for it*/
extern tm_channel_t sq_channels[RDPA_MAX_DS_CHANNELS];
#endif
#if (CHIP_VER >= RDP_GEN_100)
extern tm_channel_t gsu_cpu_rx_channels[RDPA_MAX_DS_CHANNELS];
#endif

tm_channel_t *egress_tm_channel_get_next(struct bdmf_object *mo, tm_channel_t *ch);
bdmf_object_handle egress_tm_get_top_object(bdmf_object_handle mo);
tm_channel_t *get_channel(tm_drv_priv_t *tm, int *num_channels);
int egress_tm_allows_queues(tm_drv_priv_t *tm);
bdmf_boolean egress_tm_is_wrr_elem(tm_drv_priv_t *tm, bdmf_index index);

int egress_tm_rl_object_update(struct bdmf_object *mo, bdmf_object_handle new_rl_obj, bdmf_object_handle old_rl_obj,
    bdmf_index index);
int egress_tm_attr_rl_object_on_change(struct bdmf_object *mo);


/* egress_tm wred */
typedef struct {
    uint32_t drop_threshold;              /* Drop threshold (queue size) */
    rdpa_tm_priority_class_t low_class;   /* low threshold */
    rdpa_tm_priority_class_t high_class;  /* high threshold */
    uint32_t attached_q_num;              /* queues holding this wred profile*/
} rdpa_tm_wred_profile;

/* common crdp-xrdp */
#define WRED_THRESHOLD_RESOLUTION           64          /* WRED thresholds are in units of 64 bytes */
#define QM_WRED_PROFILE__NUM_OF             14          /* Number of QM WRED profiles available for allocation.
                                                           Profile 15 is reserved for drop.
                                                           Profile 14 is reserved for CPU_RX. */


/* [Allocate and] configure queue reservation profile */
bdmf_error_t rdpa_rdd_tm_queue_mbr_profile_cfg(struct bdmf_object *mo, rdpa_traffic_dir dir,
    const rdpa_tm_queue_cfg_t *old_queue_cfg, rdpa_tm_queue_cfg_t *new_queue_cfg,
    bdmf_boolean is_new, rdd_queue_profile_id_t *profile, int cur_profile_idx, int qm_q);

/* Unreference queue reservation profile */
bdmf_error_t rdpa_rdd_tm_queue_mbr_profile_free_by_index(struct bdmf_object *mo, rdpa_traffic_dir dir, uint8_t profile_index, int qm_q_index);

/* [Allocate or reuse] a WRED profile matching raw_cfg (drop_alg/drop_threshold), for callers
 * outside the normal per-queue egress_tm flow (e.g. tcpspdtest speed-test queues) */
bdmf_error_t rdpa_egress_tm_custom_wred_alloc(rdpa_tm_queue_cfg_t *raw_cfg, uint8_t *profile_idx);

/* Unreference queue WRED profile by index */
void rdpa_rdd_tm_queue_profile_free_by_index(bdmf_index profile_index);

/***************************************************************************
 * Type and prototypes exclusively used by the XRDP egress_tm implmentation.
 **************************************************************************/

#if (CHIP_VER < RDP_GEN_100)

/* Scheduling configuration */
typedef struct rdd_sched_cfg_t
{
    rdpa_tm_level_type level;
    rdpa_tm_sched_mode mode;
    bdmf_object_handle rl_cfg;
    rdpa_tm_rl_rate_mode rl_rate_mode;
    uint8_t num_queues;
    rdpa_tm_num_sp_elem num_sp_elements;
    uint32_t weight;
} rdd_sched_cfg_t;

/* Queue configuration */
typedef struct
{
    uint32_t packet_threshold;
    rdd_queue_profile_id_t profile;
    rdd_queue_profile_id_t mbr_profile;
    bdmf_object_handle rl_cfg;
    uint32_t weight;
    bdmf_boolean exclusive;
    bdmf_boolean best_effort;
    bdmf_boolean codel;
    rdpa_tm_drop_alg drop_alg;
} rdd_queue_cfg_t;


/*
 * Channel configuration
 */
bdmf_error_t rdpa_rdd_top_sched_create(struct bdmf_object *mo, tm_channel_t *channel, const rdd_sched_cfg_t *cfg);
void rdpa_rdd_top_sched_destroy(struct bdmf_object *mo, tm_channel_t *channel);

/*
 * Per q-level scheduler [ & rate controller ]
 */
bdmf_error_t rdpa_rdd_qtm_ctl_create(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl, const rdd_sched_cfg_t *cfg);
void rdpa_rdd_qtm_ctl_destroy(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl);
bdmf_error_t rdpa_rdd_qtm_ctl_modify(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl,
    rdpa_tm_rl_cfg_t *cfg, int weight, int num_sp_queues, int change_rl);

/*
 * Queue management
 */
bdmf_error_t rdpa_rdd_tx_queue_create(struct bdmf_object *mo, rdpa_port_type wan_type, tm_queue_hash_entry_t *qentry,
    const rdd_queue_cfg_t *queue_cfg, pd_offload_ddr_queue_t *ddr_cfg, bdmf_boolean enable);

bdmf_error_t rdpa_rdd_tx_queue_modify(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry,
    const rdd_queue_cfg_t *queue_cfg, pd_offload_ddr_queue_t *ddr_cfg, bdmf_boolean enable);

bdmf_error_t rdpa_rdd_tx_queue_destroy(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry,
    pd_offload_ddr_queue_t *ddr_cfg, int i);

int egress_tm_queue_cfg_on_channel(struct bdmf_object *mo,
    tm_channel_t *channel, int index, rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean enable);

int rdpa_rdd_tx_queue_disable(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry,
    pd_offload_ddr_queue_t *ddr_cfg);

bdmf_error_t rdpa_rdd_tx_queue_flush(int rdp_queue_index, bdmf_boolean is_wait, bdmf_boolean dont_delete_wred_profile);


bdmf_error_t rdpa_rdd_tx_queue_channel_attr_update(const channel_attr *attr, int queue_index);


/* Declarations of functions moved from rdpa_egress_ex.c to rdpa_egress_tm_ex.c */

#ifdef DCL_SUPPORT
void tm_dcl_update_occur(tm_identifier_e tm_id);
#endif

/*************************************************************************
 * Functions in use by other drivers internally
 ************************************************************************/
/* Bind/unbind channel group
 * bind: owner!=NULL, unbind : owner==NULL
 */
int _rdpa_egress_tm_channel_group_set(bdmf_object_handle tm_obj, bdmf_object_handle owner, rdpa_port_type wan_type, int group_id, int num_channels, const int16_t *channels);
/* Get queue_id by port / rate controller and queue index (priority) */

int _rdpa_egress_tm_queue_id_by_channel_rc_queue(int channel_id, int rc_id, int queue, uint32_t *queue_id);
int _rdpa_egress_tm_queue_id_by_lan_port_queue(rdd_vport_id_t port, int queue, uint32_t *queue_id);
int _rdpa_egress_tm_channel_queue_enable_set(bdmf_object_handle tm_obj, int channel_id, uint32_t queue_index, bdmf_boolean enable);

/* Get RDPA queue_id by wan_flow, wan_port and QM queue */
/* Support Multi-WAN */
  int _rdpa_egress_tm_queue_id_by_wan_flow_port_qm_queue(int *wan_flow, rdd_vport_id_t port, rdpa_port_type wan_type, int qm_queue, uint32_t *queue_id);
/* Get RDPA queue_id by wan_flow and QM queue */
int _rdpa_egress_tm_queue_id_by_wan_flow_qm_queue(int *wan_flow, int qm_queue, uint32_t *queue_id);
/* Get RDPA queue_id by lan_port and QM queue */
int _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(rdpa_port_type port_type, uint32_t port_index, int qm_queue, uint32_t *queue_id);


bdmf_error_t drv_tx_counters_read(uint16_t queue_index, uint32_t *p_pkt_cntr, uint64_t *p_byte_cntr);
bdmf_error_t rdpa_update_timestamp_insertion(uint16_t queue_index);
bdmf_error_t egress_tm_is_queue_empty_on_channel_ex(bdmf_object_handle tm_obj, bdmf_index queue_index, bdmf_boolean *is_empty);
bdmf_error_t rdpa_rdd_tm_set_q_mbr_profile(struct bdmf_object *mo, uint8_t profile_index, int qm_q_index, rdpa_traffic_dir dir);
void print_wred(bdmf_session_handle session);
void rdpa_bbh_queue_descriptor_llid_params_set(bdmf_object_handle tm_obj, bdmf_boolean _802_1ae_overhead, bdmf_boolean sci_overhead, bdmf_boolean fec_overhead);

/* End of declarations of functions moved from rdpa_egress_ex.c to rdpa_egress_tm_ex.c */


/*
 * WRED support
 */

static inline int rdpa_rdd_wred_param_modified(const rdpa_tm_queue_cfg_t *old_queue_cfg,
    const rdpa_tm_queue_cfg_t *new_queue_cfg)
{
    if (old_queue_cfg->drop_threshold == new_queue_cfg->drop_threshold &&
        old_queue_cfg->low_class.min_threshold == new_queue_cfg->low_class.min_threshold &&
        old_queue_cfg->low_class.max_threshold == new_queue_cfg->low_class.max_threshold &&
        old_queue_cfg->low_class.max_drop_probability == new_queue_cfg->low_class.max_drop_probability &&
        old_queue_cfg->high_class.min_threshold == new_queue_cfg->high_class.min_threshold &&
        old_queue_cfg->high_class.max_threshold == new_queue_cfg->high_class.max_threshold &&
        old_queue_cfg->high_class.max_drop_probability == new_queue_cfg->high_class.max_drop_probability)
    {
        return 0;
    }
    return 1;
}

/* [Allocate and] configure queue WRED profile */

bdmf_error_t _rdpa_rdd_map_wrr_offset(struct bdmf_object *mo, rdpa_rdd_sched_type_t sched_type,
    rdpa_tm_sched_mode mode, rdpa_tm_num_sp_elem num_sp_elements, uint8_t *p_dwrr_offset);

#ifndef TM_C_CODE
tm_channel_t *egress_tm_channel_get(rdpa_traffic_dir dir, int channel);

bdmf_error_t _rdpa_rdd_sched_create(struct bdmf_object *mo, tm_channel_t *channel,
    rdpa_rdd_sched_type_t sched_type, const rdd_sched_cfg_t *cfg, int index_in_upper,
    int16_t *p_sched_id, int16_t *p_sched_mode, uint8_t *tm_id);
bdmf_error_t _rdpa_rdd_rl_free(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    int16_t rdpa_rl_id, uint8_t tm_id, rdpa_tm_rl_rate_mode type);
bdmf_error_t _rdpa_rdd_rl_configure(struct bdmf_object *mo, rdpa_traffic_dir dir, int16_t rdpa_rc_id, uint8_t tm_id,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg);
void _rdpa_rdd_rl_destroy(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    rdpa_tm_rl_rate_mode type, int16_t *p_rdpa_rc_id, uint8_t tm_id);
void _rdpa_rdd_sched_free(rdpa_traffic_dir dir, int16_t rdpa_sched_id, int16_t channel_id, uint8_t tm_id);
bdmf_error_t _rdpa_rdd_rl_alloc(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    rdpa_tm_rl_rate_mode rate_mode, uint16_t qm_queue_index, int16_t *p_rdpa_rc_id, uint8_t tm_id);

bdmf_error_t _rdpa_rdd_rl_reconfigure(struct bdmf_object *mo, rdpa_traffic_dir dir,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode,
    rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id, uint8_t tm_id);
bdmf_error_t _rdpa_rdd_rl_create(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id, uint8_t tm_id);

#else

bdmf_error_t _rdpa_rdd_sched_create(struct bdmf_object *mo, tm_channel_t *channel,
    rdpa_rdd_sched_type_t sched_type, const rdd_sched_cfg_t *cfg, int index_in_upper,
    int16_t *p_sched_id, int16_t *p_sched_mode);

bdmf_error_t _rdpa_rdd_rl_free(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level, int16_t rdpa_rl_id, rdpa_tm_rl_rate_mode type);
bdmf_error_t _rdpa_rdd_rl_configure(struct bdmf_object *mo, tm_identifier_e tm_identity, int16_t rdpa_rc_id,
    bdmf_boolean is_sched_level, int16_t qm_queue_index_sched_id, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int new_conf);
void _rdpa_rdd_rl_destroy(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level, rdpa_tm_rl_rate_mode type, int16_t *p_rdpa_rc_id);
void _rdpa_rdd_sched_free(tm_identifier_e tm_identity, int16_t rdpa_sched_id);
bdmf_error_t _rdpa_rdd_rl_alloc(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level,
    rdpa_tm_rl_rate_mode rate_mode, uint16_t qm_queue_index, int16_t *p_rdpa_rc_id);

bdmf_error_t _rdpa_rdd_rl_reconfigure(struct bdmf_object *mo, tm_identifier_e tm_identity,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode,
    rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id);

bdmf_error_t _rdpa_rdd_rl_create(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level,
int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id);
bdmf_error_t rdpa_scheduler_aqm_stats_write(tm_qtm_ctl_t *qtm_ctl, tm_identifier_e tm_identity, int enable);

void tm_dcl_init_debug_tm_flag(void);
void tm_dcl_set_overhead_rl_support(tm_identifier_e tm_id);
void tm_dcl_update(tm_identifier_e tm_id, u_int32_t define_index, bdmf_boolean enable);
void tm_dcl_update_occur(tm_identifier_e tm_id);
#endif

void egress_tm_dir_set(struct bdmf_object *mo, rdpa_traffic_dir dir);

bdmf_error_t _rdpa_rdd_set_sched_weights(struct bdmf_object *mo, tm_channel_t *channel);

bdmf_boolean is_wrr_elem(struct bdmf_object *mo, rdpa_tm_rl_rate_mode rate_mode,
    sched_id_t sched_id, int16_t sched_mode, int elem_index);

bdmf_error_t _rdpa_rdd_tx_queue_bind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry, uint16_t total_weight);

uint16_t _rdpa_rdd_tx_queue_calc_total_weight(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl);

bdmf_error_t _rdpa_rdd_tx_queue_reconfigure_all_wrr(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl, uint16_t total_weight);

bdmf_error_t _rdpa_rdd_tx_queue_unbind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry);

quantum_number_t _rdpa_rdd_calc_quantum_number(uint16_t total_weight, uint16_t sched_weight);

uint8_t _rdpa_channel_to_hw_bbh_qid(struct bdmf_object *mo, uint8_t channel_id);

void _rdpa_rdd_sched_destroy(tm_channel_t *channel, int16_t *p_rdpa_sched_id);

int is_be_queue(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry);

bdmf_error_t _rdpa_rdd_tx_queue_aqm_disable(struct bdmf_object *mo, uint16_t queue_index);

bdmf_boolean _rdpa_rdd_tx_queue_is_aqm(uint16_t queue_index);

bdmf_error_t _rdpa_rdd_tx_queue_aqm_enable(struct bdmf_object *mo, tm_channel_t *channel, uint16_t queue_index);

bdmf_error_t _rdpa_get_qtm_ctl_upper_index(struct bdmf_object *mo, uint16_t *p_index);

#if defined(BCM63146) || defined(BCM6813)
uint8_t _rdpa_bbh_queue_to_hw_bbh_qid(struct bdmf_object *mo, uint8_t channel_id);
#endif


/* !@# temporary until the relevant constant is available */
#define RDD_COMPLEX_SCHEDULER__NUM_OF       RDD_COMPLEX_SCHEDULER_TABLE_MAX_SIZE
#define RDD_BASIC_SCHEDULER__NUM_OF         RDD_BASIC_SCHEDULER_TABLE_MAX_SIZE
#ifdef TM_C_CODE
#define RDD_SECONDARY_SCHEDULER__NUM_OF     RDD_SECONDARY_SCHEDULER_TABLE_MAX_SIZE
#endif
#define RDD_BASIC_SCHED_ID_OFFSET           RDD_COMPLEX_SCHEDULER__NUM_OF
#define RDPA_SCHED_ID__MAX                  (RDD_COMPLEX_SCHEDULER__NUM_OF + RDD_BASIC_SCHEDULER__NUM_OF - 1)
#define RDPA_SCHED_ID_UNASSIGNED            (-1)
#define RDPA_RL_ID_UNASSIGNED               (-1)
#define RDPA_RL_FREE_MASK                   0xffffffffffffffff
#define RDPA_FLUSH_TIMEOUT                  10000 /* 10 ms */
#define RDPA_CLOSE_AGGREGATION_TIME_OUT     100

/* weight quantum */
#define RDD_WEIGHT_QUANTUM                  256

#if defined(BCM6888) || defined(BCM68375) || defined(BCM4918)
#define QM_QUEUES__NUM_OF                   396         /* Number of QM queues managed by egress_tm */
#else
#define QM_QUEUES__NUM_OF                   256         /* Number of QM queues managed by egress_tm */
#endif

bdmf_error_t rdpa_rdd_tm_queue_profile_cfg(struct bdmf_object *mo, rdpa_traffic_dir dir,
    const rdpa_tm_queue_cfg_t *old_queue_cfg, rdpa_tm_queue_cfg_t *new_queue_cfg,
    bdmf_boolean delete_profile, rdd_queue_profile_id_t *profile);

/* Unreference queue WRED profile */
bdmf_error_t rdpa_rdd_tm_queue_profile_free(struct bdmf_object *mo, rdpa_traffic_dir dir,
    const rdpa_tm_queue_cfg_t *queue_cfg);



/*
 * The following functions are not supported on 6858 [yet].
 * Mapped 1x1 with existing RDD implementation for now
 */

int egress_tm_allocate_counter(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl, rdpa_tm_queue_cfg_t *new_queue_cfg, int index);
bdmf_boolean egress_tm_is_wan_service_q(struct bdmf_object *mo);
bdmf_error_t rdpa_egress_tm_queue_info_get(bdmf_object_handle egress_tm, bdmf_index queue, queue_info_t *queue_id_info);
void rdpa_rdd_rl_configure_burst(struct bdmf_object *mo, rdpa_tm_rl_cfg_t *cfg);

uint64_t mask_according_to_object_size_set(uint8_t object_size);
int brcm_ffsll(uint64_t n);
int16_t ffsll2(uint64_t vector);
int egress_tm_attr_rl_object_on_change(struct bdmf_object *mo);




bdmf_error_t rdpa_rdd_tx_queue_info_get(int rdd_queue_index, struct bdmf_object **p_owner, uint32_t *queue_id);
bdmf_index _rdpa_rdd_get_queue_idx(tm_channel_t *channel, tm_qtm_ctl_t *qtm_ctl, bdmf_boolean dual_queue);


#ifdef XRDP_DUALQ_L4S
bdmf_boolean egress_tm_is_coupled_q(int rdd_queue_index);
#endif

int16_t egress_tm_top_channel_get(struct bdmf_object *mo);

/* Extra definitions needed for successful build */
#define INVALID_COUNTER_ID                                       0

#else

bdmf_boolean egress_tm_is_coupled_q(bcmolt_vport_id_e vport_id, uint16_t local_qm_q_idx);
bdmf_error_t egress_tm_is_queue_empty_on_channel_ex(bdmf_object_handle tm_obj, bdmf_index queue_index, bdmf_boolean *is_empty);

#endif /* (CHIP_VER < RDP_GEN_100)*/

#endif /* RDPA_EGRESS_TM_EX_H_ */
