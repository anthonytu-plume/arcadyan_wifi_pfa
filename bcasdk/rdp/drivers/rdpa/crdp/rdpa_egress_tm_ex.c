/*
* <:copyright-BRCM:2024-2025:proprietary:standard
*
*    Copyright (c) 2024-2025 Broadcom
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

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_types.h"
#include "rdd.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_egress_tm_ex.h"
#include "rdpa_tcont_ex.h"
#include "rdpa_llid_ex.h"
#include "rdd_scheduling.h"
#include "rdp_platform.h"
#include "rdp_drv_qm.h"
#include "drv_tm_global.h"
#include "drv_tm_util.h"
#include "drv_tm2pp.h"
#include "rdd_ghost_reporting.h"

#define DRV_EGRESS_TM_MAX   128

extern struct bdmf_object *us_overall_rl_obj;

#define RDPA_MAX_GSU_CPU_RX_CHANNELS    16
uint8_t  gsu_cpu_rx_channel_id[RDPA_MAX_GSU_CPU_RX_CHANNELS];           /* gsu_cpu_rx_channel_id[root_id] = channel_id */
uint32_t *gsu_db_queue_id[RDPA_MAX_CHANNELS][GSU_QUEUE_NUM_PAGES];      /* Store the associated GSU queue index dependent on the <global_channel_id> and the RDPA <queue_id> */
                                                                        /* <global_channel_id> = <channel_id>                           if US channel                        */
                                                                        /*                     = <channel_id> + RDPA_MAX_US_CHANNELS    if DS channel                        */
                                                                        /* Two-level page table: pages of GSU_QUEUE_PAGE_SIZE entries allocated on first use.                */

static int _gsu_db_queue_id_set(int ch, uint32_t qid, uint32_t val)
{
    int       page_idx   = qid >> GSU_QUEUE_PAGE_BITS;
    int       page_entry = qid &  (GSU_QUEUE_PAGE_SIZE - 1);
    uint32_t *page       = gsu_db_queue_id[ch][page_idx];
    int       k;

    if (!page)
    {
        if (val == DRV_NO_DATA)
            return BDMF_ERR_OK;
        page = bdmf_alloc(GSU_QUEUE_PAGE_SIZE * sizeof(uint32_t));
        if (!page)
            return BDMF_ERR_NOMEM;
        for (k = 0; k < GSU_QUEUE_PAGE_SIZE; k++)
            page[k] = DRV_NO_DATA;
        gsu_db_queue_id[ch][page_idx] = page;
    }
    page[page_entry] = val;

    if (val == DRV_NO_DATA)
    {
        for (k = 0; k < GSU_QUEUE_PAGE_SIZE; k++)
        {
            if (page[k] != DRV_NO_DATA)
                return BDMF_ERR_OK;
        }
        bdmf_free(page);
        gsu_db_queue_id[ch][page_idx] = NULL;
    }

    return BDMF_ERR_OK;
}

static rdpa_stat_1way_t accumulative_queue_stat[QM_QUEUE_LAST];

void egress_tm_dir_set(struct bdmf_object *mo, rdpa_traffic_dir dir);
static __attribute__((unused))  int sched_id_in_use(sched_id_t sched_id);
static __attribute__((unused))  uint8_t get_scheduler_index(sched_id_t sched_id);
static __attribute__((unused))  rdpa_rdd_sched_type_t get_scheduler_type(sched_id_t sched_id);
static __attribute__((unused))  uint16_t get_num_sched_ids(void);

static bdmf_error_t _gsu_cpu_rx_set_root_id(uint16_t channel_id, uint16_t root_id, int set);
static uint16_t     _gsu_cpu_rx_get_root_id(uint16_t channel_id, uint16_t *free_id, bdmf_boolean do_assign);
static bdmf_boolean _egress_tm_object_is_new(bdmf_index index, uint8_t node_id_ext, uint16_t start_idx, uint16_t *idx);
static bdmf_error_t _egress_tm_dir_channel_get_global_channel_id(rdpa_traffic_dir dir, int channel_id, uint16_t *global_channel_id);
static bdmf_error_t _egress_tm_queue_is_new(struct bdmf_object *mo, uint32_t queue_id, bdmf_boolean *is_new_queue, uint32_t *db_queue_id);
static bdmf_error_t _egress_tm_get_parent_info(tm_drv_priv_t *tm, struct bdmf_object **parent_mo, uint32_t *parent_db_node_id, int *input_idx, bcmos_bool *is_dual_rate);
static bdmf_error_t _egress_tm_init_sched_params(tm_sched_params *sched_params, struct bdmf_object *parent_mo, uint32_t parent_db_node_id, int input_idx, uint32_t weight);
static bdmf_error_t _egress_tm_init_sched_cfg(tm_sched_config *sched_cfg, tm_drv_priv_t *tm, uint8_t node_id_ext, uint16_t tmroot_id, bcmos_bool is_hidden);
static bdmf_error_t _egress_tm_drv_create_entry(uint32_t tmgroup_id, uint16_t channel_id, uint16_t tmroot_id, tm_drv_priv_t *tm, struct bdmf_object *mo);
static bdmf_error_t _egress_tm_drv_remove_entry(uint32_t tmgroup_id, uint16_t idx, tm_drv_priv_t *tm);
static void         _egress_tm_set_queue_enable(tm_drv_priv_t *tm, uint16_t channel_id, int index, uint32_t qm_queue_index, bdmf_boolean enable);
static bdmf_error_t _egress_tm_queue_enable_disable(struct bdmf_object *mo, tm_channel_t *channel, int index, rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean enable);
static bdmf_error_t _rdpa_rate_limit_to_tm_shaping(bdmf_object_handle _obj_, tm_shaping *shaping, bcmos_bool is_dual_rate);

#define SINGLE_RL_PRIORITY_GROUP_IDX    1
static void         _egress_tm_set_group_config(int num_inputs, int num_sp_inputs, rdpa_tm_sched_mode mode, rdpa_tm_rl_rate_mode rl_rate_mode, tm_input_group_cfg *group_cfg);
static tm_priority  _egress_tm_get_input_priority(tm_input_group_cfg *group_cfg, int input_idx, int priority_group_idx);
static bdmf_error_t _egress_tm_get_queue_set_state(bdmf_index index, uint8_t node_id_ext, int queue_index, bcmos_bool is_qset, tm_queue_set_state *queue_set_state);


/* wred profile management functions copied over from XRDP */
bdmf_error_t rdpa_rdd_add_remove_tm_queue_profile_cfg(rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean delete_profile, rdd_queue_profile_id_t *profile);
bdmf_error_t rdpa_rdd_tm_queue_profile_free(const rdpa_tm_queue_cfg_t *queue_cfg);
bdmf_index rdpa_get_active_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg);


/* reservation profile management functions copied over from XRDP */
extern qm_mbr_profile mbr_profile[QM_MBR_PROFILE__NUM_OF];
bdmf_error_t rdpa_get_active_mbr_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg, int *current_profile_index);


static tm_queue_aqm_type _rdpa_get_rdp_aqm_type(rdpa_tm_drop_alg drop_alg, bdmf_boolean is_l4s_pair);

typedef struct rdpa_drv_egress_tm
{
    bdmf_index          index;
    uint8_t             node_id_ext;
    uint32_t            tmgroup_id;
    uint16_t            channel_id;
    uint16_t            tmroot_id;
    uint16_t            global_channel_id;
    rdpa_tm_sched_mode  mode;
    uint8_t             num_queues;
    rdpa_tm_num_sp_elem num_sp_elements;
    uint32_t            weight;
    tm_sched_node_type  type;
    tm_input_group_cfg  group_cfg;
} rdpa_drv_egress_tm;

typedef struct rdpa_drv_egress_tm_list
{
    uint16_t           nb;                                  /* Number of instantiated drv_egress_tm's in the list - they can be spread anywhere in table */
    rdpa_drv_egress_tm drv_egress_tm[DRV_EGRESS_TM_MAX];
} rdpa_drv_egress_tm_list;

rdpa_drv_egress_tm_list drv_egress_tm_list;

static void _egress_tm_drv_save_to_list(rdpa_drv_egress_tm *drv_egress_tm, int idx)
{
    rdpa_drv_egress_tm *dst_drv_egress_tm;

    if ((idx < 0) || (idx >= DRV_EGRESS_TM_MAX))
        assert(0);

    dst_drv_egress_tm = &drv_egress_tm_list.drv_egress_tm[idx];

    if ((dst_drv_egress_tm->index == DRV_NO_DATA) && (drv_egress_tm->index != DRV_NO_DATA))
        drv_egress_tm_list.nb++;
    else if ((dst_drv_egress_tm->index != DRV_NO_DATA) && (drv_egress_tm->index == DRV_NO_DATA))
        drv_egress_tm_list.nb--;

    *dst_drv_egress_tm = *drv_egress_tm;
}

static bdmf_boolean _egress_tm_object_is_new(bdmf_index index, uint8_t node_id_ext, uint16_t start_idx, uint16_t *idx)
{
    /***********************************************************************************/
    /* Look for the egress_tm(index,node_id_ext) in the drv_egress_tm_list list.       */
    /* If the egress_tm exists in the list, it returns:                                */
    /*     - idx : Index of the egress_tm in the list                                  */
    /*     - is_new = false as return value                                            */
    /* otherwise:                                                                      */
    /*     - idx : First free index in the list (DRV_NO_DATA if no available position) */
    /*     - is_new = true  as return value                                            */
    /* The search in the list starts from index <start_idx>                            */
    /***********************************************************************************/
    rdpa_drv_egress_tm *drv_egress_tm    = drv_egress_tm_list.drv_egress_tm;
    int                 nb_drv_egress_tm = drv_egress_tm_list.nb;
    int                 nb_entry         = 0;
    int                 stop_idx         = DRV_EGRESS_TM_MAX;
    uint16_t            obj_idx          = DRV_NO_DATA;
    uint16_t            free_idx         = DRV_NO_DATA;
    int                 found            = 0;
    bdmf_boolean        is_new           = BCMOS_TRUE;
    int                 i                = start_idx;

    while ((found != 0x3) && (i < stop_idx))
    {
        if (drv_egress_tm[i].index == DRV_NO_DATA)
        {
            if ((found&0x1) == 0)
                free_idx = i;
            found |= 0x1;
        }
        else
        {
            if ((drv_egress_tm[i].index == index) && (drv_egress_tm[i].node_id_ext == node_id_ext))
            {
                obj_idx = i;
                is_new  = BCMOS_FALSE;
                found |= 0x2;
            }
            nb_entry++;
            if (nb_entry == nb_drv_egress_tm)
                found |= 0x2;           /* <index> is perhaps not found but all available egress_tm have been scanned. ==> No need to continue searching for that object */
        }
        i++;
    }

    *idx = is_new ? free_idx : obj_idx;

    /* bdmf_session_print(NULL, " _egress_tm_object_is_new          : drv_egress_tm[%5d].[node_id_ext:index] = [ 0x%2x %4d ] - idx[obj:free] = [ %3d %3d ] idx = %3d\n",
           obj_idx, node_id_ext, (int)index, obj_idx, free_idx, *idx); */
    return is_new;
}

static bdmf_error_t _egress_tm_get_parent_info(tm_drv_priv_t *tm, struct bdmf_object **parent_mo, uint32_t *parent_db_node_id, int *input_idx, bcmos_bool *is_dual_rate)
{
    struct bdmf_object *mo  = tm->this;
    struct bdmf_object *pmo = tm->upper_level_tm;
    bdmf_error_t        rc  = BDMF_ERR_OK;

    *parent_mo         = pmo;
    *parent_db_node_id = DRV_NO_DATA;
    *input_idx         = -1;
    *is_dual_rate      = BCMOS_FALSE;

    if (pmo)
    {
        tm_drv_priv_t       *ptm          = (tm_drv_priv_t *)bdmf_obj_data(pmo);
        bdmf_index           index        = ptm->index;
        uint8_t              node_id_ext  = 0;                /* A subsidiary scheduler is/can never connection to a hidden scheduler */
        int                  i            = 0;

        rc = BDMF_ERR_PARM;
        while ((i < RDPA_TM_MAX_SCHED_ELEMENTS) && (rc == BDMF_ERR_PARM))
        {
            if ((ptm->sub_tms[i] == mo) && (!ptm->queue_id_assigned[i]))
            {
                *parent_db_node_id = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);
                *input_idx         = i;
                *is_dual_rate      = (ptm->rl_rate_mode == rdpa_tm_rl_dual_rate);
                rc                 = BDMF_ERR_OK;
            }
            i++;
        }
    }

    return rc;
}

static bdmf_error_t _egress_tm_init_sched_params(tm_sched_params *sched_params, struct bdmf_object *parent_mo, uint32_t parent_db_node_id, int input_idx, uint32_t weight)
{
    /* const char   no_name[4] = "---"; */
    bdmf_error_t rc = BDMF_ERR_OK;

    sched_params[0] = (tm_sched_params) { RDP_TM_SCHED_PRIORITY_NO_CONNECT, TM_SCHED_PARAMS_WEIGHT_DEFAULT};
    sched_params[1] = (tm_sched_params) { RDP_TM_SCHED_PRIORITY_NO_CONNECT, TM_SCHED_PARAMS_WEIGHT_DEFAULT};

    if (parent_mo)
    {
        tm_drv_priv_t       *ptm          = (tm_drv_priv_t *)bdmf_obj_data(parent_mo);
        bdmf_index           index        = ptm->index;
        bcmos_bool           is_dual_rate = (ptm->rl_rate_mode == rdpa_tm_rl_dual_rate);
        uint8_t              node_id_ext  = TM_SCHED_GET_NODE_ID_EXT(parent_db_node_id);
        rdpa_drv_egress_tm  *parent_egress_tm;
        uint16_t             parent_idx;
        int                  priority_group_idx;

        if (_egress_tm_object_is_new(index, node_id_ext, 0, &parent_idx))
        {
            bdmf_session_print(NULL, "_egress_tm_init_sched_param: egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d --- ] - Scheduler not found in HW - ALARM\n",
                node_id_ext, (int)index);
            rc = BDMF_ERR_PARM;
        }
        else
        {
            parent_egress_tm   = &drv_egress_tm_list.drv_egress_tm[parent_idx];
            priority_group_idx = (parent_egress_tm->type == TM_SCHED_NODE_TYPE_REDUCED_NODE) ? 0 : SINGLE_RL_PRIORITY_GROUP_IDX;

            if (is_dual_rate)
            {
                sched_params[0].priority = _egress_tm_get_input_priority(&parent_egress_tm->group_cfg, input_idx, 0);
                sched_params[1].priority = _egress_tm_get_input_priority(&parent_egress_tm->group_cfg, input_idx, 1);
                sched_params[1].weight   = (tm_weight)weight;
            }
            else
                sched_params[0].priority = _egress_tm_get_input_priority(&parent_egress_tm->group_cfg, input_idx, priority_group_idx);

            sched_params[0].weight = (tm_weight)weight;
        }
    }
    else
    {
        sched_params[0].priority = TM_SCHED_PARAMS_PRIORITY_DEFAULT;
        sched_params[1].priority = TM_SCHED_PARAMS_PRIORITY_DEFAULT;
    }

    /* bdmf_session_print(NULL, "_egress_tm_init_sched_param: bdmf_object %22s (&mo  = 0x%8x) - [pdnId:inpIdx:prio|wg[0:1]] = [ 0x%7x : %3d : %3d %3d : %3d %3d ]\n",
        (parent_mo ? parent_mo->name : no_name), (uint32_t)((uint64_t)parent_mo&0xFFFFFFFF), parent_db_node_id, input_idx,
        sched_params[0].priority, sched_params[0].weight, sched_params[1].priority, sched_params[1].weight); */
    return rc;
}

static bdmf_error_t _egress_tm_init_sched_cfg(tm_sched_config *sched_cfg, tm_drv_priv_t *tm, uint8_t node_id_ext, uint16_t tmroot_id, bcmos_bool is_hidden)
{
    bdmf_index          index        = tm->index;
    struct bdmf_object *pmo          = NULL;
    int                 input_idx    = -1;
    bcmos_bool          is_dual_rate = BCMOS_FALSE;
    
    sched_cfg->db_node_id        = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);
    sched_cfg->root_id           = tmroot_id;
    sched_cfg->pck_overhead      = TM_PCK_MODE_OVH_DEFAULT_OVH;
    if (tm->subsidiary_type == rdpa_subsidiary_l4s)
    {
        sched_cfg->type          = TM_SCHED_NODE_TYPE_REDUCED_NODE;
        sched_cfg->group_cfg     = TM_INPUT_GROUP_CFG_REDUCED_2_INPUTS;
    }
    else
    {
        sched_cfg->type          = TM_SCHED_NODE_TYPE_GENERIC_NODE;
        _egress_tm_set_group_config(tm->num_queues, tm->num_sp_elements, tm->mode, tm->rl_rate_mode, &sched_cfg->group_cfg);
    }

    if (_egress_tm_get_parent_info(tm, &pmo, &sched_cfg->parent_db_node_id, &input_idx, &is_dual_rate))
        return BDMF_ERR_PARM;
    if (_egress_tm_init_sched_params(sched_cfg->sched_params, pmo, sched_cfg->parent_db_node_id, input_idx, tm->weight))
        return BDMF_ERR_PARM;
    if (_rdpa_rate_limit_to_tm_shaping(tm->rl_cfg, sched_cfg->shaping, is_dual_rate))   /* Handle Rate Limit configuration */
        return BDMF_ERR_PARM;

    return BDMF_ERR_OK;
}

static int _parse_eth_idx_from_name(const char *name)
{
    const char *p = name;
    int idx = -1;
    if (!p)
        return -1;
    while (*p)
        p++;
    while (p > name && p[-1] >= '0' && p[-1] <= '9')
        p--;
    if (*p >= '0' && *p <= '9')
    {
        idx = 0;
        while (*p >= '0' && *p <= '9')
            idx = idx * 10 + (*p++ - '0');
    }
    return idx;
}

static bdmf_error_t _egress_tm_drv_create_entry(uint32_t tmgroup_id, uint16_t channel_id, uint16_t tmroot_id, tm_drv_priv_t *tm, struct bdmf_object *mo)
{
    rdpa_drv_egress_tm  drv_egress_tm;
    bdmf_index          index              = tm->index;
    rdpa_traffic_dir    dir                = tm->dir;
    rdpa_tm_sched_mode  mode               = tm->mode;
    uint8_t             num_queues         = tm->num_queues;
    int                 num_inputs_max     = (tm->rl_rate_mode == rdpa_tm_rl_single_rate) ? 32 : 16;
    uint8_t             node_id_ext        = 0;          /* if (node_id_ext!= 0) ==> hidden scheduler */
    uint16_t            global_channel_id  = DRV_NO_DATA;
    uint16_t            idx;
    bdmf_error_t        rc                 = BDMF_ERR_OK;

    tm_sched_config     sched_cfg;
    uint8_t             state              = TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT;
    bcmos_bool          shift_priority     = BCMOS_FALSE;
    bcmos_bool          is_new;

    /* Sanity check */
    if (((mode != rdpa_tm_sched_sp) && (mode != rdpa_tm_sched_wrr) && (mode != rdpa_tm_sched_sp_wrr)) || (num_queues > num_inputs_max))
    {
        bdmf_session_print(NULL,
            "_egress_tm_drv_create_entry: egress_tm[   ].[index:tmgroup_id] = [ %3d %3d ] - [mode:#q:#sp:w] = [ %d %d %d %d ] - ALARM\n",
            (int)index, tmgroup_id, tm->mode, tm->num_queues, tm->num_sp_elements, tm->weight);
        return BDMF_ERR_PARM;
    }
    
    if ((TMGROUP_LAN_FIRST <= (tmgroup_id_e)tmgroup_id) && ((tmgroup_id_e)tmgroup_id <= TMGROUP_LAN_LAST))
    {
        struct bdmf_object *top = egress_tm_get_top_object(mo);
        if (top && top->owner && top->owner->drv == rdpa_port_drv())
        {
            int eth_idx = _parse_eth_idx_from_name(top->owner->name);
            if (eth_idx >= 0)
            {
                int max_qm_queues = egress_port_profile_get_max_queues_eth_idx(eth_idx);
                if (max_qm_queues > 0 && num_queues > max_qm_queues)
                {
                    bdmf_session_print(NULL,
                        "_egress_tm_drv_create_entry: egress_tm[%d] port=%s (eth_idx=%d) capping num_queues %d -> %d (LanMaxQueues limit)\n",
                        (int)index, top->owner->name, eth_idx, num_queues, max_qm_queues);
                    num_queues = (uint8_t)max_qm_queues;
                    tm->num_queues = num_queues;
                }
            }
        }
    }

    is_new = _egress_tm_object_is_new(index, node_id_ext, 0, &idx);

    if (idx == DRV_NO_DATA)
    {
        bdmf_session_print(NULL, "_egress_tm_drv_create_entry: egress_tm[   ].[index:tmgroup_id] = [ %3d %3d ] - No place anymore (nb = %d) - ALARM\n",
            (int)index, tmgroup_id, drv_egress_tm_list.nb);
        return BDMF_ERR_NO_MORE;
    }

    rc = _egress_tm_init_sched_cfg(&sched_cfg, tm, node_id_ext, tmroot_id, BCMOS_FALSE);
    rc = rc ? rc : _egress_tm_dir_channel_get_global_channel_id(dir, channel_id, &global_channel_id);

    drv_egress_tm.index             = index;
    drv_egress_tm.node_id_ext       = node_id_ext;
    drv_egress_tm.tmgroup_id        = tmgroup_id;
    drv_egress_tm.channel_id        = channel_id;
    drv_egress_tm.tmroot_id         = tmroot_id;
    drv_egress_tm.global_channel_id = global_channel_id;
    drv_egress_tm.mode              = tm->mode;
    drv_egress_tm.num_queues        = tm->num_queues;
    drv_egress_tm.num_sp_elements   = tm->num_sp_elements;
    drv_egress_tm.weight            = tm->weight;
    drv_egress_tm.type              = sched_cfg.type;
    drv_egress_tm.group_cfg         = sched_cfg.group_cfg;

#if 0
    bdmf_session_print(NULL,
"_egress_tm_drv_create_entry: egress_tm[%3d].[ext:index:tmgroup:ch:root] = [ 0x%2x %3d %3d %3d %3d ] - [mode:rlm:#sp:#q:w] = [ %2d %2d %2d %2d %4d ] - group[%2d %2d %2d %2d]\n",
idx, drv_egress_tm.node_id_ext, (int)drv_egress_tm.index, drv_egress_tm.tmgroup_id, drv_egress_tm.channel_id, drv_egress_tm.tmroot_id,
drv_egress_tm.mode, tm->rl_rate_mode, drv_egress_tm.num_sp_elements, drv_egress_tm.num_queues,
drv_egress_tm.weight, drv_egress_tm.group_cfg.dwrr0_offset, drv_egress_tm.group_cfg.sp1_offset, drv_egress_tm.group_cfg.dwrr1_offset, drv_egress_tm.group_cfg.dwrr1_end);
#endif

#if 0
    bdmf_session_print(NULL,
        "_egress_tm_drv_create_entry: egress_tm[%3d].index = %3d - sched_cfg[typ:dnId:pdnId:root] = [ 0x%2x 0x%7x 0x%7x %2d ] - group[%2d %2d %2d %2d]\n",
        idx, (int)index,
        sched_cfg.type, sched_cfg.db_node_id, sched_cfg.parent_db_node_id, sched_cfg.root_id,
        sched_cfg.group_cfg.dwrr0_offset, sched_cfg.group_cfg.sp1_offset, sched_cfg.group_cfg.dwrr1_offset, sched_cfg.group_cfg.dwrr1_end);
    bdmf_session_print(NULL,
        "_egress_tm_drv_create_entry: egress_tm[%3d].index = %3d - [0] - params[prio|wg] = [ %4d %3d ] - shaping[ena:rate:burst_sz] = [ %1d %9d %6d ]\n",
        idx, (int)index,
        sched_cfg.sched_params[0].priority, sched_cfg.sched_params[0].weight,
        sched_cfg.shaping[0].enable, sched_cfg.shaping[0].rate, sched_cfg.shaping[0].burst_size);
    bdmf_session_print(NULL,
        "_egress_tm_drv_create_entry: egress_tm[%3d].index = %3d - [1] - params[prio|wg] = [ %4d %3d ] - shaping[ena:rate:burst_sz] = [ %1d %9d %6d ]\n",
        idx, (int)index,
        sched_cfg.sched_params[1].priority, sched_cfg.sched_params[1].weight,
        sched_cfg.shaping[1].enable, sched_cfg.shaping[1].rate, sched_cfg.shaping[1].burst_size);
#endif

    rc = rc ? rc : tm_global_sched_create_entry(tmgroup_id, &sched_cfg, state, shift_priority, is_new);

    if (rc == BDMF_ERR_OK)
        _egress_tm_drv_save_to_list(&drv_egress_tm, idx);

#ifdef DRV_TM_TREE_DBG
    bdmf_session_print(NULL, "_egress_tm_drv_create_entry: egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - [mode:rlm:#sp:#q:w] = [ %2d %2d %2d %2d %4d ] - rc = %2d\n",
        idx, node_id_ext, (int)index, tmgroup_id, drv_egress_tm.mode, tm->rl_rate_mode, drv_egress_tm.num_sp_elements, drv_egress_tm.num_queues, drv_egress_tm.weight, rc);
#endif
    return rc;
}

static void _egress_tm_set_group_config(int num_inputs, int num_sp_inputs, rdpa_tm_sched_mode mode, rdpa_tm_rl_rate_mode rl_rate_mode, tm_input_group_cfg *group_cfg)
{
    *group_cfg = TM_INPUT_GROUP_CFG_DEFAULT;

    if (mode == rdpa_tm_sched_sp)
        num_sp_inputs = num_inputs;
    else if (mode == rdpa_tm_sched_wrr)
        num_sp_inputs = 0;

    if (rl_rate_mode == rdpa_tm_rl_single_rate)
    {
#if (SINGLE_RL_PRIORITY_GROUP_IDX == 0)
        group_cfg->dwrr0_offset = num_sp_inputs;
        group_cfg->sp1_offset   = num_inputs;
        group_cfg->dwrr1_offset = num_inputs;
        group_cfg->dwrr1_end    = num_inputs;
#else
        group_cfg->dwrr0_offset = 0;
        group_cfg->sp1_offset   = 0;
        group_cfg->dwrr1_offset = num_sp_inputs;
        group_cfg->dwrr1_end    = num_inputs;
#endif
    }
    else if (rl_rate_mode == rdpa_tm_rl_dual_rate)
    {
        group_cfg->dwrr0_offset = num_sp_inputs;
        group_cfg->sp1_offset   = num_inputs;
        group_cfg->dwrr1_offset = num_inputs + num_sp_inputs;
        group_cfg->dwrr1_end    = (num_inputs << 1);
    }

    /* bdmf_session_print(NULL,
        "_egress_tm_set_group_config: egress_tm[mode:rlMode:#sp:#q:w] = [ %2d %2d %2d %2d -- ] --> group[%2d %2d %2d %2d]\n",
        mode, rl_rate_mode, num_sp_inputs, num_inputs,
        group_cfg->dwrr0_offset, group_cfg->sp1_offset, group_cfg->dwrr1_offset, group_cfg->dwrr1_end); */
}

static tm_priority _egress_tm_get_input_priority(tm_input_group_cfg *group_cfg, int input_idx, int priority_group_idx)
{
    tm_priority priority            = RDP_TM_SCHED_PRIORITY_NO_CONNECT;
    int         priority_sp_base[2] = { RDP_TM_SCHED_PRIORITY_SP0_BASE, RDP_TM_SCHED_PRIORITY_SP1_BASE};
    int         priority_dwrr[2]    = { RDP_TM_SCHED_PRIORITY_DWRR0   , RDP_TM_SCHED_PRIORITY_DWRR1   };
    int         dwrr_offset;
    int         nb_inputs;


    if (priority_group_idx == 0)
    {
        dwrr_offset = group_cfg->dwrr0_offset;
        nb_inputs   = group_cfg->sp1_offset;
    }
    else
    {
        dwrr_offset = group_cfg->dwrr1_offset - group_cfg->sp1_offset;
        nb_inputs   = group_cfg->dwrr1_end    - group_cfg->sp1_offset;
    }

    if (input_idx < dwrr_offset)
        priority = priority_sp_base[priority_group_idx] + input_idx; 
    else if (input_idx < nb_inputs)
        priority = priority_dwrr[priority_group_idx];

    /* bdmf_session_print(NULL,
        "_egress_tm_get_input_priority: group[%2d %2d %2d %2d] - input_idx = %2d --> priority[%1d] = %2d - priority_group_idx = %d\n",
        group_cfg->dwrr0_offset, group_cfg->sp1_offset, group_cfg->dwrr1_offset, group_cfg->dwrr1_end,
        input_idx, priority_group_idx, priority, priority_group_idx); */
    return priority;
}

static bdmf_error_t _egress_tm_drv_remove_entry(uint32_t tmgroup_id, uint16_t idx, tm_drv_priv_t *tm)
{
    rdpa_drv_egress_tm  drv_egress_tm = {};
    bdmf_index          index      = tm->index;
    uint32_t            db_node_id = TM_SCHED_GET_DB_NODE_ID(0, index, 0);
    bdmf_error_t        rc = BDMF_ERR_OK;

    bcmos_bool is_implicit_cmd = BCMOS_FALSE;
    bcmos_bool is_removed;

    rc = tm_global_sched_remove_entry(tmgroup_id, db_node_id, is_implicit_cmd, &is_removed);
    if (rc)
    {
        bdmf_session_print(NULL, "_egress_tm_drv_remove_entry: egress_tm[%3d].[index:tmgroup_id] = [ %3d %3d ] - Issue while removing the scheduler - ALARM\n",
            idx, (int)index, tmgroup_id);
        return BDMF_ERR_PARM;
    }

    if (is_removed)
    {
        drv_egress_tm.index             = DRV_NO_DATA;
        drv_egress_tm.tmgroup_id        = DRV_NO_DATA;
        drv_egress_tm.channel_id        = DRV_NO_DATA;
        drv_egress_tm.tmroot_id         = DRV_NO_DATA;
        drv_egress_tm.global_channel_id = DRV_NO_DATA;
        _egress_tm_drv_save_to_list(&drv_egress_tm, idx);
    }

#ifdef DRV_TM_TREE_DBG
    bdmf_session_print(NULL, "_egress_tm_drv_remove_entry: egress_tm[%3d].[index:tmgroup_id] = [ %3d %3d ] - [mode:#q:#sp:w] = [ %d %d %d %d ]\n",
        idx, (int)index, tmgroup_id, tm->mode, tm->num_queues, tm->num_sp_elements, tm->weight);
#endif
    return rc;
}

static bdmf_error_t _rdpa_rate_limit_to_tm_shaping(bdmf_object_handle _obj_, tm_shaping *shaping, bcmos_bool is_dual_rate)
{
    /*******************************************************************************/
    /* Convert BDMF Rate Limit configuration to TM driver configuration parameters */
    /*******************************************************************************/
    rdpa_tm_rl_cfg_t cfg;
    int i;

    /* Default shaping configuration */
    memset(shaping, 0, 2 * sizeof(tm_shaping));
    shaping[1].enable     = BCMOS_TRUE;
    shaping[1].burst_size = TM_SHAPING_BURST_SIZE_DEFAULT;

    if (!_obj_)
        return BDMF_ERR_OK;

    rdpa_rate_limit_get_data(_obj_, &cfg);

    if ((!is_dual_rate) && ((int)cfg.be_rate != 0))
    {
        /* bdmf_session_print(NULL,
            "_rdpa_rate_limit_to_tm_shaping: rl_rate[af:be] = [ %12llu %12llu ] => [ %12llu %12llu ] as is_dual_rate(parent) = %1d\n",
            (long long unsigned int)cfg.af_rate, (long long unsigned int)cfg.be_rate,
            (long long unsigned int)cfg.af_rate, (long long unsigned int)0,
            (int)is_dual_rate); */
        cfg.be_rate = 0;
    }

    /* Convert RL settings */
    for (i = 0; i < 2; i++)
    {
        shaping[i].enable            = BCMOS_TRUE;
        shaping[i].burst_size        = (uint32_t)cfg.burst_size;
        shaping[i].rate              = (uint32_t)((((i == 0) ? cfg.af_rate : cfg.be_rate) + 500) / 1000);
    }

    return BDMF_ERR_OK;
}

static uint32_t egress_tm_get_tmgroup(struct bdmf_object *mo, uint16_t *channel_id, uint16_t *tmroot_id, bdmf_boolean do_assign)
{
    struct bdmf_object *pmo        = egress_tm_get_top_object(mo);
    tm_drv_priv_t      *tm         = (tm_drv_priv_t *)bdmf_obj_data(pmo);
    uint32_t            tmgroup_id = DRV_NO_DATA;
    uint32_t            vport;

    /* bdmf_session_print(NULL, " egress_tm_get_tmgroup     : bdmf_object %22s (&mo  = 0x%8x) - &pmo  = 0x%8x - &[owner:drv] = [ 0x%8x 0x%8x ]\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (uint32_t)((uint64_t)pmo&0xFFFFFFFF),
        (uint32_t)((uint64_t)pmo->owner & 0xFFFFFFFF), (uint32_t)((uint64_t)(pmo->owner ? pmo->owner->drv : 0) & 0xFFFFFFFF)); */

    /* Default tmroot_id value */
    *tmroot_id = 0;

    if (pmo->owner->drv == rdpa_port_drv())
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(pmo->owner);

        vport       = PORT_OBJECT_VPORT_GET(port);
        *channel_id = port_mapping_channel_get(port->type, port->index);

        if ((vport >= RDD_CPU_VPORT_FIRST) && (vport <= RDD_CPU_VPORT_LAST))
        {
            uint16_t free_id;

            tmgroup_id = TMGROUP_CPU0;
            *tmroot_id = _gsu_cpu_rx_get_root_id(*channel_id, &free_id, do_assign);
        }
        else
            tmgroup_id = vport;
        
        /* bdmf_session_print(NULL,
            " egress_tm_get_tmgroup     : bdmf_object %22s (&mo  = 0x%8x) - &pmo  = 0x%8x - tmgroup_id = %d vport[vp:cpu] = [ %2d [%2d %2d]] - rdpa_port_drv\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (uint32_t)((uint64_t)pmo&0xFFFFFFFF), tmgroup_id, vport, RDD_CPU_VPORT_FIRST, RDD_CPU_VPORT_LAST); */
    }
#ifdef CONFIG_BCM_TCONT
    else if (pmo->owner->drv == rdpa_tcont_drv())
    {
        int tcont_id = rdpa_tcont_get_index(pmo->owner);

        tmgroup_id  = port_mapping_vport_get(rdpa_port_gpon, 0);
        *channel_id = rdpa_tcont_tcont_id_to_channel_id(tcont_id);
        *tmroot_id  = *channel_id;

        /* bdmf_session_print(NULL, " egress_tm_get_tmgroup     : bdmf_object %22s (&mo  = 0x%8x) - &pmo  = 0x%8x - tmgroup_id = %d - rdpa_tcont_drv\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (uint32_t)((uint64_t)pmo&0xFFFFFFFF), tmgroup_id); */
    }
#endif
#if defined(EPON)
    else if (pmo->owner->drv == rdpa_llid_drv())
    {
        bdmf_number channel = 0;

        /* LLID is EPON's combined analog of tcont+gem: its egress_tm owns the LLID's US
         * scheduling, same as a tcont owns a GPON channel's. Missing this case left tmgroup_id
         * at DRV_NO_DATA, so _egress_tm_drv_create_entry() below was never called for an LLID's
         * egress_tm and its queues never got registered into gsu_db_queue_id[]. */
        rdpa_llid_channel_get(pmo->owner, &channel);
        tmgroup_id  = port_mapping_vport_get(rdpa_port_epon, 0);
        *channel_id = LLID_CHANNEL_SW2HW((uint16_t)channel);
        *tmroot_id  = *channel_id;
    }
#endif
    else if (egress_tm_is_service_q(tm))
    {
        tmgroup_id  = TMGROUP_SERVICE_Q;
        *channel_id = port_mapping_channel_get(rdpa_vport_sq, 0);

        /* bdmf_session_print(NULL, " egress_tm_get_tmgroup     : bdmf_object %22s (&mo  = 0x%8x) - &pmo  = 0x%8x - tmgroup_id = %d - service_q\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (uint32_t)((uint64_t)pmo&0xFFFFFFFF), tmgroup_id); */
    }

    /* bdmf_session_print(NULL, " egress_tm_get_tmgroup     : bdmf_object %22s (&mo  = 0x%8x) - &pmo  = 0x%8x - id[tmgroup:channel:tmroot] = [ %5d %5d %5d ]\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (uint32_t)((uint64_t)pmo&0xFFFFFFFF), tmgroup_id, *channel_id, *tmroot_id); */
    return tmgroup_id;
}

int egress_tm_object_cfg_hw_write(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm         = (tm_drv_priv_t *)bdmf_obj_data(mo);
    uint16_t       channel_id;
    uint16_t       tmroot_id;
    uint32_t       tmgroup_id = egress_tm_get_tmgroup(mo, &channel_id, &tmroot_id, BCMOS_TRUE);
    int            rc         = BDMF_ERR_OK;
    int            i;

    /* Try to set egress_tm on parent object */
    /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_wr: bdmf_object %22s (&mo  = 0x%8x) - tmgroup_id = %d - tm->enable_cfg.enable = %2d - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), tmgroup_id, tm->enable_cfg.enable); */

    /* Create root scheduler */
    if (tmgroup_id != DRV_NO_DATA)
    {
        rc = _egress_tm_drv_create_entry(tmgroup_id, channel_id, tmroot_id, tm, mo);

        if (!rc)
        {
            if (tmgroup_id == TMGROUP_CPU0)
                rc = _gsu_cpu_rx_set_root_id(channel_id, tmroot_id, 1);

            for (i = 0; i < RDPA_MAX_EGRESS_QUEUES; i++)
            {
                /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_wr: bdmf_object %22s (&mo  = 0x%8x) - inp[%2d].[isQ:qId:subTm] = [ %3d %3d 0x%8x ]\n",
                    mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), i, tm->queue_id_assigned[i], tm->queue_cfg[i].queue_id, (uint32_t)((uint64_t)tm->sub_tms[i] & 0xFFFFFFFF)); */
                if (tm->queue_cfg[i].queue_id != BDMF_INDEX_UNASSIGNED)
                    egress_tm_queue_cfg(mo, i, &tm->queue_cfg[i], BCMOS_TRUE);
            }
        }
    }
    else
    {
        bdmf_session_print(NULL, " egress_tm_object_cfg_hw_wr: bdmf_object %22s (&mo  = 0x%8x) - egress_tm not mapped to HW GSU\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF));
    }

    /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_wr: bdmf_object %22s (&mo  = 0x%8x) - tmgroup_id = %d - tm->enable_cfg.enable = %2d - rc = %d - End\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), tmgroup_id, tm->enable_cfg.enable, rc); */

    return rc;
}

int egress_tm_post_init_ex(struct bdmf_object *mo)
{
    memset(&accumulative_queue_stat[0], 0, sizeof(accumulative_queue_stat));
    return egress_tm_object_cfg_hw_write(mo);
}

int egress_tm_object_cfg_hw_clear(struct bdmf_object *mo, bdmf_boolean delete_queue)
{
    tm_drv_priv_t *tm          = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index     index       = tm->index;
    uint16_t       channel_id;
    uint8_t        node_id_ext = 0;
    uint32_t       tmgroup_id;
    uint16_t       tmroot_id;
    uint16_t       idx;
    int            rc          = BDMF_ERR_OK;
    int            i;

    /* Look for the scheduler to remove */
    if (_egress_tm_object_is_new(index, node_id_ext, 0, &idx))
    {
        bdmf_session_print(NULL, " egress_tm_object_cfg_hw_cl: egress_tm[%3d].[index:tmgroup_id] = [ %3d --- ] - Scheduler not instantiated in HW\n",
            idx, (int)index);
        return BDMF_ERR_OK;
    }

    /* Remove egress_tm object from GSU tree */
    tmgroup_id = drv_egress_tm_list.drv_egress_tm[idx].tmgroup_id;
    channel_id = drv_egress_tm_list.drv_egress_tm[idx].channel_id;
    tmroot_id  = drv_egress_tm_list.drv_egress_tm[idx].tmroot_id;

    /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_cl: bdmf_object %22s (&mo  = 0x%8x) - tm[group:channel:root]_id = [ %5d %5d %5d ] index = %d - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), tmgroup_id, channel_id, tmroot_id, (int)index); */

    /* Remove root scheduler */
    if (tmgroup_id != DRV_NO_DATA)
    {
        for (i = 0; i < RDPA_MAX_EGRESS_QUEUES; i++)
        {
            /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_cl: bdmf_object %22s (&mo  = 0x%8x) - inp[%2d].[isQ:qId:subTm] = [ %3d %3d 0x%8x ]\n",
                mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), i, tm->queue_id_assigned[i], tm->queue_cfg[i].queue_id, (uint32_t)((uint64_t)tm->sub_tms[i] & 0xFFFFFFFF)); */

            if (tm->queue_id_assigned[i])
            {
                rc = rc ? rc : egress_tm_queue_cfg_hw_clear(mo, i);
                if (rc)
                    break;

                if (delete_queue)
                {
                    /* Delete the egress_tm queue */
                    BDMF_TRACE_DBG_OBJ(mo, "%s: delete queue:: channel: %d, queue_id: %ld\n", mo->name, channel_id, (bdmf_index)i);

                    if (tm->queue_cfg[i].rl_cfg)
                    {
                        rc = egress_tm_rl_object_update(mo, NULL, tm->queue_cfg[i].rl_cfg, i);
                        if (rc)
                            break;
                    }
                    memset(&tm->queue_cfg[i], 0x00, sizeof(tm->queue_cfg[i]));
                    tm->queue_cfg[i].queue_id = BDMF_INDEX_UNASSIGNED;
                    tm->queue_id_assigned[i]  = 0;

#ifdef DRV_TM_TREE_DBG
                    bdmf_session_print(NULL,
                        " egress_tm_object_cfg_hw_cl: bdmf_object %22s (&mo  = 0x%8x) - cfg[%2d].queue_id = %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d - Queue deleted\n",
                        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), i, tm->queue_cfg[i].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[i]);
#endif
                }
            }
        }

        rc = rc ? rc : _egress_tm_drv_remove_entry(tmgroup_id, idx, tm);
        if (!rc && (tmgroup_id == TMGROUP_CPU0))
            rc = _gsu_cpu_rx_set_root_id(DRV_NO_DATA_1B, tmroot_id, 0);
    }
    else
    {
        bdmf_session_print(NULL, " egress_tm_object_cfg_hw_cl: bdmf_object %22s (&mo  = 0x%8x) - egress_tm not mapped to HW GSU - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF));

        rc = BDMF_ERR_NOT_SUPPORTED;
    }

    /* bdmf_session_print(NULL, " egress_tm_object_cfg_hw_cl: bdmf_object %22s (&mo  = 0x%8x) - tmgroup_id = %d - rc = %d - End\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), tmgroup_id, rc); */

    return rc;
}

/* Declaration of local static functions */
static int egress_tm_enable_set_on_channel(struct bdmf_object *mo, tm_channel_t *channel, bdmf_boolean enable, bdmf_boolean flush);

/*************************************************************************
 * Static functions
 ************************************************************************/

/* Configure rate controller - on a single channel */
static int egress_tm_rl_config_on_channel(struct bdmf_object *mo, tm_channel_t *channel, rdpa_tm_rl_cfg_t *rl_cfg,
    int __attribute__((unused)) weight, bdmf_boolean enable)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_error_t rc = BDMF_ERR_OK;
    int is_wrr;
    bdmf_index sched_index_in_upper = 0; /* FIXME to be properly found */
    
    is_wrr = tm->upper_level_tm &&
        egress_tm_is_wrr_elem((tm_drv_priv_t *)bdmf_obj_data(tm->upper_level_tm), sched_index_in_upper);

    if (!is_wrr)
        weight = 0;

    /* to be handled...
    rc = rdpa_rdd_qtm_ctl_modify(mo, qtm_ctl, rl_cfg, weight, -1, 1);
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "rdd RL configuration failed. Set trace_level=debug for details\n");
    */
    return rc;
}

/* Enable/disable egress_tm channel */
static int egress_tm_enable_set_on_channel(struct bdmf_object *mo, tm_channel_t *channel, bdmf_boolean enable, bdmf_boolean flush)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int i  = 0;
    int rc = BDMF_ERR_OK;
    rdpa_tm_rl_cfg_t cfg_rl = {};
    rdpa_tm_rl_cfg_t *cfg_rl_p = NULL;

    BDMF_TRACE_DBG_OBJ(mo, "enable=%d channel=%d prev_enable=%d\n", enable, channel->channel_id, channel->enable);

    /* Avoid double enable/disable on top level */
    if (!tm->upper_level_tm && enable == channel->enable)
        return 0;

    /* Configure rate controller */
    cfg_rl_p = egress_tm_rate_limit_get_by_pointer(tm->rl_cfg, &cfg_rl);
    rc = egress_tm_rl_config_on_channel(mo, channel, cfg_rl_p, tm->weight, enable);
    if (rc)
        goto err_rl;

    /* Support for disabling/enabling a queue is needed for _rdpa_pon_stop_and_flush_tcont in US. 
     * The OMCI channel is being disabled outside of _rdpa_pon_stop_and_flush_tcont as well, while reenable is done
     * when the object has changed. */
    if (egress_tm_allows_queues(tm))
    {
        for (i = 0; i < tm->num_queues && !rc; i++)
        {
            if (!tm->queue_cfg[i].drop_threshold)
                continue;

            /* Note: CRDP doesn't support explicit flush like XRDP, 
             * so we don't handle the flush parameter here */
            rc = _egress_tm_queue_enable_disable(mo, channel, i, &tm->queue_cfg[i], enable);
            if (rc)
                goto err_queues;
        }
    }

    /* Enable/disable subsidiary TMs if any */
    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS && !rc; i++)
    {
        if (tm->sub_tms[i])
            rc = egress_tm_enable_set_on_channel(tm->sub_tms[i], channel, enable, flush);
        if (rc)
            goto err_subsidiaries;
    }

    if (!tm->upper_level_tm)
    {
        /* if on the WAN, we need to reset the credits towards the WAN_PFB_IF */
        if (enable && tm->dir == rdpa_dir_us)
            drv_bbh_tx_reset_tcont_credits(channel->channel_id); 
        channel->enable = enable;
    }
    return 0;

err_queues:
    BDMF_TRACE_ERR("_egress_tm_queue_enable_disable failure\n");

    /* Failure. Roll-back */
err_subsidiaries:
    for (--i; i >= 0; i--)
    {
        if (tm->sub_tms[i])
            egress_tm_enable_set_on_channel(tm->sub_tms[i], channel, !enable, 0);
    }

err_rl:
    /* Deconfigure rate controller */
    if (tm->level == rdpa_tm_level_queue || tm->overall_rl)
        egress_tm_rl_config_on_channel(mo, channel, cfg_rl_p, tm->weight, !enable);

    return rc;
}

/*************************************************************************
 * Functions in use by main rdpa_egress_tm.c driver
 ************************************************************************/

inline bdmf_boolean egress_tm_is_service_q(tm_drv_priv_t *tm)
{
    return tm->service_q.enable;
}

inline bdmf_boolean egress_tm_is_lan_service_q(struct bdmf_object *mo)
{
  tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
  return (egress_tm_is_service_q(tm) && (tm->dir == rdpa_dir_ds) && (strcmp(mo->owner->name, "system") == 0));
}

/* Overall driver init - CRDP specific part */
int egress_tm_drv_init_ex()
{
    rdpa_drv_egress_tm *drv_egress_tm = drv_egress_tm_list.drv_egress_tm;
    tm_identifier_e     tm_identity   = TM_ETH_START;
    int i, j;

    bdmf_session_print(NULL, "egress_tm_drv_init_ex: Initialize CRDP specific structures\n");

    for (i = 0; i < RDPA_MAX_US_CHANNELS; i++)
    {
        pon_channels[i].channel_id = i;
        pon_channels[i].coupled_queue_index = BDMF_INDEX_UNASSIGNED;
        pon_channels[i].tm_identity = TM_PON_DSL_AE;
    }
    for (i = 0; i < RDPA_MAX_DS_CHANNELS; i++)
    {
        eth_channels[i].channel_id = i;
        eth_channels[i].coupled_queue_index = BDMF_INDEX_UNASSIGNED;
        eth_channels[i].tm_identity = tm_identity;
        if (tm_identity < TM_ETH_END)
            tm_identity++;
    }
    for (i = 0; i < RDPA_MAX_DS_CHANNELS; i++)
    {
        sq_channels[i].channel_id = i;
        sq_channels[i].coupled_queue_index = BDMF_INDEX_UNASSIGNED;
        sq_channels[i].tm_identity = TM_ETH_SQ;
    }
    for (i = 0; i < RDPA_MAX_DS_CHANNELS; i++)
    {
        gsu_cpu_rx_channels[i].channel_id = i;
        gsu_cpu_rx_channels[i].coupled_queue_index = BDMF_INDEX_UNASSIGNED;
        gsu_cpu_rx_channels[i].tm_identity = TM_CPU_RX;
    }

    memset((uint8_t *)(&drv_egress_tm_list), 0, sizeof(rdpa_drv_egress_tm_list));
    for (i = 0; i < DRV_EGRESS_TM_MAX; i++, drv_egress_tm++)
    {
        drv_egress_tm->index             = DRV_NO_DATA;
        drv_egress_tm->tmgroup_id        = DRV_NO_DATA;
        drv_egress_tm->channel_id        = DRV_NO_DATA;
        drv_egress_tm->tmroot_id         = DRV_NO_DATA;
        drv_egress_tm->global_channel_id = DRV_NO_DATA;
    }

    /* Reset gsu_db_queue_id mapping table — free allocated pages and NULL the pointers */
    for (i = 0; i < RDPA_MAX_CHANNELS; i++)
    {
        for (j = 0; j < GSU_QUEUE_NUM_PAGES; j++)
        {
            if (gsu_db_queue_id[i][j])
            {
                bdmf_free(gsu_db_queue_id[i][j]);
                gsu_db_queue_id[i][j] = NULL;
            }
        }
    }

    /* Reset gsu_cpu_rx_channel_id mapping vector */
    for (i = 0; i < RDPA_MAX_GSU_CPU_RX_CHANNELS; i++)
        gsu_cpu_rx_channel_id[i] = DRV_NO_DATA_1B;

    memset(&mbr_profile[0], 0, sizeof(mbr_profile));

    return 0;
}

static bdmf_error_t _gsu_cpu_rx_set_root_id(uint16_t channel_id, uint16_t root_id, int set)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if (root_id >= RDPA_MAX_GSU_CPU_RX_CHANNELS)
        rc = BDMF_ERR_INTERNAL;
    else if ((gsu_cpu_rx_channel_id[root_id] != DRV_NO_DATA_1B) && (gsu_cpu_rx_channel_id[root_id] != channel_id))
        rc = BDMF_ERR_INTERNAL;
    else
        gsu_cpu_rx_channel_id[root_id] = set ? channel_id : DRV_NO_DATA_1B;

    /* bdmf_session_print(NULL, "-gsu_cpu_rx_set_root_id    : channel_id = %2d <== root[id:    ] = [ %2d    ] - set = %2d - rc = %d\n",
           (rc ? channel_id : gsu_cpu_rx_channel_id[root_id]), root_id, set, rc); */
    return rc;
}

static uint16_t _gsu_cpu_rx_get_root_id(uint16_t channel_id, uint16_t *free_id, bdmf_boolean do_assign)
{
    uint16_t root_id  = DRV_NO_DATA_1B;
    int      stop_idx = RDPA_MAX_GSU_CPU_RX_CHANNELS;
    int      found    = 0;
    int      i        = 0;

    *free_id = DRV_NO_DATA_1B;

    while ((found != 0x3) && (i < stop_idx))
    {
        if (gsu_cpu_rx_channel_id[i] == DRV_NO_DATA_1B)
        {
            if ((found & 0x1) == 0)
                *free_id = i;
            found |= 0x1;
        }
        else
        {
            if (!(found & 0x2) && (gsu_cpu_rx_channel_id[i] == channel_id))
            {
                root_id = i;
                found  |= 0x2;
            }
        }
        i++;
    }

    if (do_assign && (root_id == DRV_NO_DATA_1B))
        root_id = *free_id;

    /* bdmf_session_print(NULL, "_gsu_cpu_rx_get_root_id    : channel_id = %2d ==> root[id:free] = [ %2d %2d ]\n", channel_id, root_id, *free_id); */
    return root_id;
}

/* Allocate RDD resources, except for queues - for all channels */
int egress_tm_rdd_resources_alloc(struct bdmf_object *mo, bdmf_index index)
{
  return 0;
}

/* Set-up overall rate limiter - single channel */
int egress_tm_orl_set_on_channel(struct bdmf_object *mo, tm_channel_t *channel, struct bdmf_object *orl_mo,
    rdpa_tm_orl_prty orl_prty)
{
    BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "Overall rate limiter is not supported");
}

int egress_tm_attr_rl_object_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    int rc;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_object_handle *rl_obj = (bdmf_object_handle *)val;

    /* Initialize tm_identity in case it configures at creation of egress_tm*/
    _egress_tm_tm_index_to_dir_map(mo);

    rc = egress_tm_rl_object_update(mo, *rl_obj, tm->rl_cfg, -1);
    if (rc < 0)
        return rc;

    tm->rl_cfg = *rl_obj;

    return egress_tm_attr_rl_object_on_change(mo);
}

int egress_tm_rl_obj_val_to_s_ex(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
    int rc;
    rdpa_tm_rl_cfg_t cfg;
    
    bdmf_object_handle *rl_obj = (bdmf_object_handle *)val;
    if (*rl_obj)
    {
        rdpa_rate_limit_get_data(*rl_obj, &cfg);
       
        rc = snprintf(sbuf, size, "%s{af=%llu,be=%llu}",
            bdmf_object_name(*rl_obj), 
            (long long int)cfg.af_rate,
            (long long int)cfg.be_rate);
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }
    else
    {
     rc = snprintf(sbuf, size, "not configured");
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;        
    }
    return 0;  
}


/* The function returns pointer of the 1st channel bound to egress_tm object.
 * returns NULL is non is bound
 */
tm_channel_t *egress_tm_channel_get_first(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    struct bdmf_object *top;
    tm_channel_t *channels;
    int num_channels;
    int i = 0;
    
    /* Go over all channels find the one bound to the top egress_tm */
    top = egress_tm_get_top_object(mo);
    channels = get_channel(tm, &num_channels);
    for (i = 0; i < num_channels; i++)
    {
        tm_channel_t *ch = &channels[i];
        if (ch->egress_tm == top)
            return ch;
    }
    return NULL;
}


/* Store enable status in all objects in hierarchy */
static void egress_tm_enable_store(tm_drv_priv_t *tm, bdmf_boolean enable)
{
    int i;

    tm->enable_cfg.enable = enable;

    /* Store in subsidiaries */
    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
    {
        if (tm->sub_tms[i])
            egress_tm_enable_store((tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]), enable);
    }
}

/* Enable/disable egress_tm */
int egress_tm_enable_set(struct bdmf_object *mo, bdmf_boolean enable, bdmf_boolean flush)
{
    int num_channels;
    struct bdmf_object *top = egress_tm_get_top_object(mo);
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_channel_t *channels = get_channel(tm, &num_channels);
    int i = 0;
    int rc = 0;


    /* Go over all channels and configure queue for all channels bound to the top */
    for (i = 0; i < num_channels; i++)
    {
        tm_channel_t *ch = &channels[i];
        if (ch->egress_tm == top)
            rc = egress_tm_enable_set_on_channel(mo, ch, enable, flush);
        if (rc)
            goto err_ch;
    }

    egress_tm_enable_store(tm, enable);
    return 0;

err_ch:
    /* Failure. Roll-back */
    for (--i; i >= 0; i--)
    {
        tm_channel_t *ch = &channels[i];
        if (ch->egress_tm == top)
            egress_tm_enable_set_on_channel(mo, ch, !enable, 0);
    }

    return rc;
}

/* Release RDD resources - on all channels */
void egress_tm_rdd_resources_free(struct bdmf_object *mo)
{
}

/* Configure rate controller - for all channels */
int egress_tm_num_sp_elements_config(struct bdmf_object *mo, rdpa_tm_num_sp_elem num_sp_elements)
{
  tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);

  if (tm->num_sp_elements != num_sp_elements)
  {
      bdmf_session_print(NULL, "bdmf_object %22s - num_sp_elements = %d -> %d - Reconfiguration not supported\n",
          mo->name, (int)tm->num_sp_elements, (int)num_sp_elements);
      return BDMF_ERR_NOT_SUPPORTED;
  }

  return 0;
}

static bdmf_error_t _egress_tm_dir_channel_get_global_channel_id(rdpa_traffic_dir dir, int channel_id, uint16_t *global_channel_id)
{
    int max_channels = RDPA_MAX_US_CHANNELS;

    if ((channel_id < 0) || (channel_id >= max_channels))
    {
        *global_channel_id = DRV_NO_DATA;
        BDMF_TRACE_ERR("ERROR: Out of range channel_id = %d [0:%d] - dir = %d\n", channel_id , max_channels - 1, dir);
        return BDMF_ERR_RANGE;
    }

    *global_channel_id = channel_id;
    if (dir == rdpa_dir_ds)
        *global_channel_id += RDPA_MAX_US_CHANNELS;

    return BDMF_ERR_OK;
}

static bdmf_error_t _egress_tm_queue_is_new(struct bdmf_object *mo, uint32_t queue_id, bdmf_boolean *is_new_queue, uint32_t *db_queue_id)
{
    tm_drv_priv_t    *tm           = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index        index        = tm->index;
    uint8_t           node_id_ext  = 0;         /* Queue parent node_id extension (!= 0 in case of hidden parent scheduler creation)                  */
    uint16_t          idx;
    uint32_t          gsu_db_q_id  = DRV_NO_DATA;

    uint16_t          global_channel_id;
    bdmf_error_t      rc           = BDMF_ERR_OK;

    *is_new_queue = BCMOS_TRUE;

    if (queue_id >= RDPA_QUEUE_ID_RANGE)
    {
        bdmf_session_print(NULL, " egress_tm_queue_is_new    : bdmf_object %22s (&mo  = 0x%8x) - queue_id = %3d >= %3d = RDPA_QUEUE_ID_RANGE - ALARM queue_id exceeds range\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_id, RDPA_QUEUE_ID_RANGE);
        rc = BDMF_ERR_PARM;
    }

    /* Look for the scheduler */
    if (_egress_tm_object_is_new(index, node_id_ext, 0, &idx))
    {
        bdmf_session_print(NULL, " egress_tm_queue_is_new    : egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d --- ] - Scheduler does not exist - ALARM\n",
            node_id_ext, (int)index);
        return BDMF_ERR_PARM;
    }

    global_channel_id = drv_egress_tm_list.drv_egress_tm[idx].global_channel_id;

    if (!rc)
    {
        gsu_db_q_id = _gsu_db_queue_id_get(global_channel_id, queue_id);
        if (gsu_db_q_id != DRV_NO_DATA)
        {
            if ((gsu_db_q_id ^ *db_queue_id) & TM_QUEUE_GET_DB_QUEUE_ID_COMMON_MASK)
            {
                bdmf_session_print(NULL, " egress_tm_queue_is_new    : bdmf_object %22s (&mo  = 0x%8x) - queue_id = %3d - db_queue_id[gsu<>com] = [ 0x%8x <> 0x%8x ] - ALARM\n",
                    mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_id, gsu_db_q_id, *db_queue_id);
                rc = BDMF_ERR_PARM;
            }
            *is_new_queue = BCMOS_FALSE;
            *db_queue_id  = gsu_db_q_id;
        }
    }

    if (rc)
        bdmf_session_print(NULL, " egress_tm_queue_is_new    : bdmf_object %22s (&mo  = 0x%8x) - queue_id = %3d - [is_new:db_queue_id] = [ %1d 0x%8x ] - rc = %d\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_id, *is_new_queue, *db_queue_id, rc);
    return rc;
}

static bdmf_error_t _egress_tm_get_queue_set_state(bdmf_index index, uint8_t node_id_ext, int queue_index, bcmos_bool is_qset, tm_queue_set_state *queue_set_state)
{
    uint32_t          db_node_id   = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);
    int               qm_id        = QM_DS;     /* There is only one QM - The one used is QM_DS as it is the first one starting from the base address */
    uint32_t          tmgroup_id;
    uint16_t          idx;
    uint32_t          qm_q_idx;
    uint32_t          gsu_db_q_id  = DRV_NO_DATA;
    

    uint16_t          global_channel_id;
    int               queue_idx;
    int               nb_q_per_q;               /* Number of instantiated queues per queue configuration; always 1 except for service_queue (5) */
    int               page_idx, page_entry;
    bdmf_error_t      rc           = BDMF_ERR_OK;

    /* bdmf_session_print(NULL, "_egress_tm_get_queue_set_state: egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d --- ] - is_qset = %1d - Begin\n",
        node_id_ext, (int)index, is_qset); */

    /* Initialize queue_set_state structure */
    queue_set_state->length          =  0;
    queue_set_state->local_qm_q_idx  = NO_DATA;
    queue_set_state->l4s_queue_id    = -1;
    queue_set_state->connected_count =  0;
    tm_util_bitmap_init(queue_set_state->id_connect, NB_QUEUE_ID, 0);

    /* Look for the scheduler */
    if (_egress_tm_object_is_new(index, node_id_ext, 0, &idx))
    {
        bdmf_session_print(NULL, "_egress_tm_get_queue_set_state: egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d --- ] - Scheduler does not exist - ALARM\n",
            node_id_ext, (int)index);
        return BDMF_ERR_PARM;
    }

    tmgroup_id        = drv_egress_tm_list.drv_egress_tm[idx].tmgroup_id;
    global_channel_id = drv_egress_tm_list.drv_egress_tm[idx].global_channel_id;
    nb_q_per_q        = (tmgroup_id == TMGROUP_SERVICE_Q) ? SERVICE_Q_QSET_SIZE : 1;

    if (!rc)
    {
        for (page_idx = 0; page_idx < GSU_QUEUE_NUM_PAGES; page_idx++)
        {
            uint32_t *page = gsu_db_queue_id[global_channel_id][page_idx];
            if (!page)
                continue;
            for (page_entry = 0; page_entry < GSU_QUEUE_PAGE_SIZE; page_entry++)
            {
                gsu_db_q_id = page[page_entry];

                if (gsu_db_q_id != DRV_NO_DATA)
                {
                    /* int queue_id = (page_idx << GSU_QUEUE_PAGE_BITS) | page_entry;
                    bdmf_session_print(NULL,
                    "_egress_tm_get_queue_set_state: egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] qId = %3d - gsu_db_qId = 0x%8x [getPar.:.]dbnId = [ 0x%8x 0x%8x]\n",
                    idx, node_id_ext, (int)index, tmgroup_id, queue_id, gsu_db_q_id, TM_QUEUE_GET_PARENT_DB_NODE_ID(gsu_db_q_id), db_node_id); */

                    if (TM_QUEUE_GET_PARENT_DB_NODE_ID(gsu_db_q_id) == db_node_id)
                    {
                        queue_idx = TM_QUEUE_GET_QUEUE_ID(gsu_db_q_id);
                        /* bdmf_session_print(NULL,
                            "_egress_tm_get_queue_set_state: egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] dbqid[.:getIndex:index] = [ 0x%8x %3d %3d ]\n",
                            idx, node_id_ext, (int)index, tmgroup_id, gsu_db_q_id, queue_idx, queue_index); */

                        if (is_qset || (queue_idx == queue_index))
                        {
                            if (tm_global_get_qm_queue_address(tmgroup_id, qm_id, gsu_db_q_id, TM_ADDRESS_LOCAL, &qm_q_idx))
                                return BDMF_ERR_PARM;

                            if (qm_q_idx < queue_set_state->local_qm_q_idx)
                                queue_set_state->local_qm_q_idx = qm_q_idx;

                            queue_set_state->length += nb_q_per_q;
                            tm_util_bitmap_set_bit(queue_set_state->id_connect, NB_QUEUE_ID, queue_idx, (queue_idx + nb_q_per_q - 1));
                        }
                    }
                }
            }
        }
        if (queue_set_state->length)
            tm_global_get_queue_connected_count(tmgroup_id, qm_id, queue_set_state->local_qm_q_idx, queue_set_state->length, &queue_set_state->connected_count);
    }

    /* bdmf_session_print(NULL,
        "_egress_tm_get_queue_set_state: egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - Qset[lg:id_con:loc_q_idx:l4s_q_id:#c] = [%1d:0x%2x:0x%4x:%2d:%2d] - End\n",
        idx, node_id_ext, (int)index, tmgroup_id,
        queue_set_state->length, queue_set_state->id_connect[0], queue_set_state->local_qm_q_idx, queue_set_state->l4s_queue_id, queue_set_state->connected_count); */

    return rc;
}

static void _egress_tm_set_queue_enable(tm_drv_priv_t *tm, uint16_t channel_id, int index, uint32_t qm_queue_index, bdmf_boolean enable)
{
    bdmf_boolean   is_configured = (tm->queue_configured[index] > 0);

    /* If nothing to do, return immediately */
    if (is_configured == enable)
        return;

    rdd_set_queue_enable(qm_queue_index, enable);

    if (tm->tm_identity == TM_PON_DSL_AE)
        rdd_ghost_reporting_mapping_queue_to_wan_channel(qm_queue_index, channel_id, enable);

    tm->queue_configured[index]  = enable ? 1 : 0;
}

int egress_tm_queue_cfg(struct bdmf_object *mo, int queue_index, rdpa_tm_queue_cfg_t *queue_cfg, bdmf_boolean enable)
{
    /***********************************************************************/
    /* <*mo>            : Scheduler                                        */
    /* <queue_index>    : Scheduler input index where to connect the queue */
    /* <*queue_cfg>     : Queue configuration                              */
    /* <enable>         : enable state                                     */
    /***********************************************************************/
    tm_drv_priv_t       *tm           = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index           index        = tm->index;
    rdpa_tm_rl_rate_mode rl_rate_mode = tm->rl_rate_mode;
    uint8_t              num_queues   = tm->num_queues;
    rdpa_drv_egress_tm   drv_egress_tm;
    rdpa_drv_egress_tm  *parent_egress_tm;
    uint16_t             channel_id;
    uint16_t             global_channel_id;
    uint32_t             tmgroup_id;

    uint8_t              state        = TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT;
    int                  qm_id        = QM_DS;          /* There is only one QM - The one used is QM_DS as it is the first one starting from the base address */
    uint8_t              node_id_ext  = 0;              /* Queue parent node_id extension (!= 0 in case of hidden parent scheduler creation)                  */
    uint32_t             db_node_id   = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);
    uint32_t             queue_id     = queue_cfg->queue_id;
    uint32_t             weight       = queue_cfg->weight;
    uint32_t             db_queue_id;
    uint8_t              queue_type   = QUEUE_ONE_TO_ONE;
    int                  input_index  = queue_index;
    tm_queue_set_state   queue_set_state;
    int                  l4s          = 0;
    bdmf_boolean         is_l4s_pair  = (tm->subsidiary_type == rdpa_subsidiary_l4s);
    bdmf_boolean         is_new_queue = BCMOS_TRUE;
    bdmf_boolean         is_qset      = BCMOS_FALSE;
    int                  rc           = BDMF_ERR_OK;

    tm_sched_params      sched_params[2]  = {};
    tm_shaping           shaping[2];
    bcmos_bool           is_rl_enable;
    bcmos_bool           is_dual_rate     = (rl_rate_mode == rdpa_tm_rl_dual_rate);
    bcmos_bool           is_new_sched;
    tm_sched_node_type   parent_type;
    bcmos_bool           is_input_connection;
    bcmos_bool           attach_flow;
    uint32_t             qm_q_idx;
    uint16_t             parent_idx;
    rdd_queue_profile_id_t wred_profile_index;
    uint32_t             mbr_queue_profile = 0; /* MBR profile 0 is disable (minimum buffer reservation) */
    tm_queue_config      drv_queue_cfg;
    int                  qset_size        = 1;
    int                  nb_queues_to_cfg = 1;
    int                  nb_queues_to_ena = 1;
    int                  queue_idx;
    int                  i;

#if 0
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d (%3d) - tm->enable_cfg.enable|q_assigned = %2d|%1d       - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, tm->queue_cfg[queue_index].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
#endif

    if (queue_id >= RDPA_QUEUE_ID_RANGE)
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d >= %3d = RDPA_QUEUE_ID_RANGE - queue_id exceeds range - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, RDPA_QUEUE_ID_RANGE);
        return BDMF_ERR_PARM;
    }

    /* Look for the parent scheduler */
    if (_egress_tm_object_is_new(index, node_id_ext, 0, &parent_idx))
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg       : egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d     ] - egress_tm not mapped to HW GSU\n",
            node_id_ext, (int)index);
        return BDMF_ERR_OK;
    }

    parent_egress_tm  = &drv_egress_tm_list.drv_egress_tm[parent_idx];
    tmgroup_id        = parent_egress_tm->tmgroup_id;
    channel_id        = parent_egress_tm->channel_id;
    global_channel_id = parent_egress_tm->global_channel_id;

    if (tmgroup_id == DRV_NO_DATA)
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - egress_tm not mapped to HW GSU\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id);
        return BDMF_ERR_OK;
    }

    /* Sanity check */
    if (queue_index >= num_queues)
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - queue_id = %3d idx = %3d >= %3d = num_queues - ALARM\n",
            parent_idx, node_id_ext, (int)index, tmgroup_id, queue_id, queue_index, num_queues);
        return BDMF_ERR_PARM;
    }

    db_queue_id = TM_QUEUE_GET_DB_QUEUE_ID_COMMON(index, queue_index, l4s);

    rc = _egress_tm_queue_is_new(mo, queue_id, &is_new_queue, &db_queue_id);
    if (rc)
        return rc;

#ifdef DRV_TM_TREE_DBG
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - queue[dqId:is_new] = [ 0x%7x %1d ]\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, db_queue_id, is_new_queue);
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg       : egress_tm[%3d].[ext:index:tmgroup:chan] = [ 0x%2x %3d %3d %2d ] - cfg[%2d].queue_id = %3d - [mode:rlm:#sp:#q] = [ %2d %2d %2d %2d ]\n",
        parent_idx, node_id_ext, (int)index, tmgroup_id, channel_id, queue_index, queue_id, tm->mode, tm->rl_rate_mode, tm->num_sp_elements, tm->num_queues);
#endif

    if ((tmgroup_id == TMGROUP_SERVICE_Q) || is_l4s_pair)
    {
        is_qset   = BCMOS_TRUE;
        qset_size = (tmgroup_id == TMGROUP_SERVICE_Q) ? SERVICE_Q_QSET_SIZE : L4S_QSET_SIZE;
    }

    if (_egress_tm_init_sched_params(sched_params, tm->this, db_node_id, input_index, weight))
        return BDMF_ERR_PARM;
    if (_rdpa_rate_limit_to_tm_shaping(queue_cfg->rl_cfg, shaping, is_dual_rate))       /* Handle Rate Limit configuration */
        return BDMF_ERR_PARM;

    if ((sched_params[0].priority == RDP_TM_SCHED_PRIORITY_NO_CONNECT) && (sched_params[1].priority == RDP_TM_SCHED_PRIORITY_NO_CONNECT))
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : egress_tm[%3d].[index:tmgroup_id] = [ %3d %3d ] - queue_idx = %2d group_cfg[%2d %2d %2d %2d] prio = [ %2d %2d ] - No connect ALARM\n",
            parent_idx, (int)index, tmgroup_id, queue_index,
            parent_egress_tm->group_cfg.dwrr0_offset, parent_egress_tm->group_cfg.sp1_offset, parent_egress_tm->group_cfg.dwrr1_offset, parent_egress_tm->group_cfg.dwrr1_end,
            sched_params[0].priority, sched_params[1].priority);
        return BDMF_ERR_PARM;
    }

    /* RL enable status */
    is_rl_enable = ((sched_params[0].priority != RDP_TM_SCHED_PRIORITY_NO_CONNECT) && shaping[0].enable) ||
                   ((sched_params[1].priority != RDP_TM_SCHED_PRIORITY_NO_CONNECT) && shaping[1].enable);

    /* Investigate parent node */
    if (tm_global_queue_get_parent_type(tmgroup_id, db_node_id, &parent_type, &is_input_connection))
        return BDMF_ERR_PARM;

    if ((parent_type == TM_SCHED_NODE_TYPE_REDUCED_NODE) && is_rl_enable)
    {
        bdmf_session_print(NULL,
        " egress_tm_queue_cfg       : egress_tm[%3d].[index:tmgroup_id] = [ %3d %3d ] - queue_idx = %2d prio = [ %2d %2d ] RLen = [ %1d %1d ] - ALARM - RLen <> Reduced node\n",
        parent_idx, (int)index, tmgroup_id, queue_index, sched_params[0].priority, sched_params[1].priority, shaping[0].enable, shaping[1].enable);
        return BCM_ERR_PARM;
    }

    if (tmgroup_id == TMGROUP_SERVICE_Q)
    {
        queue_type = QUEUE_SERVICE_Q;
        nb_queues_to_cfg = qset_size;
    }
    else if (is_dual_rate)
        queue_type = QUEUE_DUAL_RATE;

    /* Instantiate a scheduler if multiple queues are created */
    if (queue_type != OBJECT_ONE_TO_ONE)
    {
        tm_sched_node_type node_type = ((queue_type == QUEUE_L4S_BOTH_QM) || (queue_type == QUEUE_SERVICE_Q)) ? TM_SCHED_NODE_TYPE_REGULAR_NODE : TM_SCHED_NODE_TYPE_REDUCED_NODE;

        if (parent_type == TM_SCHED_NODE_TYPE_REDUCED_NODE)
        {
            if (is_dual_rate || is_input_connection || (node_type == TM_SCHED_NODE_TYPE_REGULAR_NODE))
            {
                bdmf_session_print(NULL,
                " egress_tm_queue_cfg       : egress_tm[%3d].[index:tmgroup_id] = [ %3d %3d ] - queue_idx = %2d type = %1d pNode[dbl_rate:is_inp:type]= [ %1d %1d %1d ' - ALARM\n",
                parent_idx, (int)index, tmgroup_id, queue_index, queue_type, is_dual_rate, is_input_connection, node_type);
                return BCM_ERR_PARM;
            }
        }
        else
        {
            /* Define a hidden scheduler */
            tm_sched_config     sched_cfg;
            bcmos_bool          shift_priority     = BCMOS_FALSE;
            uint16_t            idx;
            int                 priority_group_idx;

            node_id_ext  = (1 << DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET) |
                           ((queue_index & DB_SCHEDULER_NODE_ID_EXT_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_ID_OFFSET);
            input_index  = 0;
            is_new_sched = _egress_tm_object_is_new(index, node_id_ext, 0, &idx);

            if (is_new_sched != is_new_queue)
            {
                bdmf_session_print(NULL,
        " egress_tm_queue_cfg       : egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - is_new[queue:sch] = [ %1d %1d ] idx = %2d- Scheduler existence error - ALARM\n",
        idx, node_id_ext, (int)index, tmgroup_id, is_new_queue, is_new_sched, idx);
                return BDMF_ERR_PARM;
            }
            if (is_new_sched && (idx == DRV_NO_DATA))
            {
                bdmf_session_print(NULL, " egress_tm_queue_cfg       : egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - No place anymore (nb = %d) - ALARM\n",
                    node_id_ext, (int)index, tmgroup_id, drv_egress_tm_list.nb);
                return BDMF_ERR_NO_MORE;
            }

            drv_egress_tm.index             = index;
            drv_egress_tm.node_id_ext       = node_id_ext;
            drv_egress_tm.tmgroup_id        = tmgroup_id;
            drv_egress_tm.channel_id        = channel_id;
            drv_egress_tm.tmroot_id         = DRV_NO_DATA;
            drv_egress_tm.global_channel_id = global_channel_id;
            drv_egress_tm.mode              = rdpa_tm_sched_wrr;
            drv_egress_tm.num_queues        = qset_size;
            drv_egress_tm.num_sp_elements   = 0;
            drv_egress_tm.weight            = weight;
            drv_egress_tm.type              = node_type;
            if (node_type == TM_SCHED_NODE_TYPE_REDUCED_NODE)
            {
                drv_egress_tm.group_cfg     = TM_INPUT_GROUP_CFG_REDUCED_1_INPUT;
                priority_group_idx          = 0;
            }
            else
            {
                _egress_tm_set_group_config(drv_egress_tm.num_queues, drv_egress_tm.num_sp_elements, drv_egress_tm.mode, rdpa_tm_rl_single_rate, &drv_egress_tm.group_cfg);
                priority_group_idx          = SINGLE_RL_PRIORITY_GROUP_IDX;
            }

            sched_cfg.type              = node_type;
            sched_cfg.db_node_id        = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);
            sched_cfg.parent_db_node_id = db_node_id;
            sched_cfg.root_id           = DRV_NO_DATA;
            sched_cfg.pck_overhead      = TM_PCK_MODE_OVH_DEFAULT_OVH;
            sched_cfg.group_cfg         = drv_egress_tm.group_cfg;
            sched_cfg.sched_params[0]   = sched_params[0];
            sched_cfg.sched_params[1]   = sched_params[1];
            sched_cfg.shaping[0]        = shaping[0];
            sched_cfg.shaping[1]        = shaping[1];

            rc = tm_global_sched_create_entry(tmgroup_id, &sched_cfg, state, shift_priority, is_new_sched);

            if (rc == BDMF_ERR_OK)
                _egress_tm_drv_save_to_list(&drv_egress_tm, idx);

#ifdef DRV_TM_TREE_DBG
            bdmf_session_print(NULL,
" egress_tm_queue_cfg       : egress_tm[%3d].[ext:index:tmgroup:chan] = [ 0x%2x %3d %3d %2d ] - cfg[%2d].queue_id = %3d - [mode:rlm:#sp:#q] = [ %2d %2d %2d %2d ] - Hidden node\n",
                idx, node_id_ext, (int)index, tmgroup_id, channel_id, input_index, queue_id, drv_egress_tm.mode, rdpa_tm_rl_single_rate, drv_egress_tm.num_sp_elements,
                drv_egress_tm.num_queues);
#endif

            /* Adapt queue connection parameters to the just create scheduler */
            db_node_id      = sched_cfg.db_node_id;
            input_index     = 0;
            sched_params[0] = (tm_sched_params) { RDP_TM_SCHED_PRIORITY_NO_CONNECT, TM_SCHED_PARAMS_WEIGHT_DEFAULT};
            sched_params[1] = (tm_sched_params) { RDP_TM_SCHED_PRIORITY_NO_CONNECT, TM_SCHED_PARAMS_WEIGHT_DEFAULT};
            sched_params[0].priority = _egress_tm_get_input_priority(&drv_egress_tm.group_cfg, input_index, priority_group_idx);
            shaping[0]        = (tm_shaping) {};
            shaping[1]        = (tm_shaping) {};
            shaping[1].enable = BCMOS_TRUE;     /* HW only supports single rate limit queues */
        }
    }

    /* Initialize queue_set_state structure */
    _egress_tm_get_queue_set_state(index, node_id_ext, input_index, is_qset, &queue_set_state);

    /* Update the wred_profile in the queue_cfg through rdpa_rdd_add_remove_tm_queue_profile_cfg.
     * Update the wred_aqm_cfg via rdp_tm2pp_get_qm_queue_base_attach_flow (-> tm_queue_get_wred_aqm_cfg).
     * Update the QM in drv_qm_set_wred_profile */
    if (!is_new_queue)
    {
        rc = rc ? rc : rdpa_rdd_add_remove_tm_queue_profile_cfg(&tm->queue_cfg[queue_index], BCMOS_TRUE, NULL);
    }
    rc = rc ? rc : rdpa_rdd_add_remove_tm_queue_profile_cfg(queue_cfg, BCMOS_FALSE, &wred_profile_index);

    /* manage res_profile in queue_cfg */
    if (!is_new_queue && tm->queue_cfg[queue_index].reserved_packet_buffers)
    {
        int  current_profile_index;
        rc =  rc ? rc : rdpa_get_active_mbr_profile_index(&tm->queue_cfg[queue_index], &current_profile_index);
        rc =  rc ? rc : rdpa_rdd_tm_queue_mbr_profile_free_by_index(mo, 0, current_profile_index, 0);
    }
    if (queue_cfg->reserved_packet_buffers)
        rc = rc ? rc : rdpa_rdd_tm_queue_mbr_profile_cfg(mo, 0, /* dir = 0 */
                                                         &tm->queue_cfg[queue_index], queue_cfg,
                                                         is_new_queue, &mbr_queue_profile, 0, 0); 
    
    if (wred_profile_index == BDMF_INDEX_UNASSIGNED)
        rc = rc ? rc : BDMF_ERR_PARM; 
    /* Assign complete db_queue_id */
    db_queue_id = TM_QUEUE_GET_DB_QUEUE_ID(db_node_id, input_index, l4s);
    
    for (i = 0; i < nb_queues_to_cfg; i++)
    {
        /* Initialize drv_queue_cfg structure */
        drv_queue_cfg.queue_id           = input_index + i;
        drv_queue_cfg.parent_db_node_id  = db_node_id;
        drv_queue_cfg.sched_params       = sched_params;
        drv_queue_cfg.shaping            = shaping;
        drv_queue_cfg.wred_profile_index = wred_profile_index;
        drv_queue_cfg.res_profile_index  = mbr_queue_profile;
        drv_queue_cfg.rdp_aqm_type       = _rdpa_get_rdp_aqm_type(queue_cfg->drop_alg, is_l4s_pair);

#if 0
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - [pdbnId:queue_id:drop_alg->aqm_type] = [ 0x%7x %2d | %2d -> %2d ]\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id,
            drv_queue_cfg.parent_db_node_id, drv_queue_cfg.queue_id, queue_cfg->drop_alg, drv_queue_cfg.rdp_aqm_type);
#endif

        rc = rc ? rc : tm_global_queue_create_entry(tmgroup_id, &drv_queue_cfg, state, qm_id, &queue_set_state, is_new_queue);
    }

    attach_flow = (is_new_queue && (queue_set_state.length == qset_size)) ? BCMOS_TRUE : BCMOS_FALSE;

    /* bdmf_session_print(NULL,
" egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - input_idx = %1d Qset[len|sz:qm_q_idx] = [ %1d|%1d 0x%8x ] - Attach_flow = %1d\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, input_index,
        qset_size, queue_set_state.length, queue_set_state.local_qm_q_idx, attach_flow); */

    rc = rc ? rc : rdp_tm2pp_get_qm_queue_base_attach_flow(tmgroup_id, input_index, &queue_set_state, qm_id, FULL_QUEUE_SET, attach_flow, BCMOS_TRUE, &qm_q_idx);

    if (!rc)
    {
        if (attach_flow)
        {
            queue_idx        = is_l4s_pair ? 0         : queue_index;
            nb_queues_to_ena = is_l4s_pair ? qset_size : 1;
            
            struct bdmf_object *top_mo = egress_tm_get_top_object(mo);
            tm_drv_priv_t *top_tm = top_mo ? (tm_drv_priv_t *)bdmf_obj_data(top_mo) : tm;

            for (i = 0; i < nb_queues_to_ena; i++)
            {
                /* bdmf_session_print(NULL, " egress_tm_queue_cfg       : egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - [qm_q_idx:qIndex:ena] = [ 0x%8x %2d %2d ]\n",
                    parent_idx, 0, (int)index, tmgroup_id, (qm_q_idx + i), (queue_idx + i), BCMOS_TRUE); */
                _egress_tm_set_queue_enable(tm, channel_id, (queue_idx + i), (qm_q_idx + i), BCMOS_TRUE);
                if (top_tm->aqm_stats)
                {
                    bcmos_errno stats_rc = tm_global_set_queue_aqm_stats_enable(tmgroup_id, (qm_q_idx + i), BCMOS_TRUE);
                    if (stats_rc)
                    {
                        BDMF_TRACE_ERR("egress_tm_queue_cfg: failed to set stats_enable for queue %d: %d\n", qm_q_idx + i, stats_rc);
                    }
                }
            }
        }

        if (is_new_queue)
        {
            rc = _gsu_db_queue_id_set(global_channel_id, queue_id, db_queue_id);
            if (rc)
                return rc;

            memset(&accumulative_queue_stat[qm_q_idx], 0, sizeof(rdpa_stat_1way_t));

#ifdef DRV_TM_TREE_DBG
            bdmf_session_print(NULL,
" egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - gsu_db_qId[tmg][gch:ch:id][gbl_ch:id][%2d][%1d %2d %3d][%2d %3d] = 0x%8x\n",
                mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, tmgroup_id, global_channel_id, channel_id, queue_id,
                global_channel_id, queue_id, db_queue_id);
#endif
        }
        else
        {
            /* For existing queues, we need to explicitly update the hardware queue context with new WRED profile */
            for (i = 0; i < qset_size; i++)
            {
                /* Update hardware QM context directly with new WRED profile */
                rc = rc ? rc : drv_qm_set_wred_profile(qm_q_idx + i, wred_profile_index);
            }
        }
#if 0
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d | %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
#endif
    }
    else
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d | %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
    }
 
    return rc;
}

/* CRDP queue enable/disable for a single queue on a channel. */
static bdmf_error_t _egress_tm_queue_enable_disable(struct bdmf_object *mo, tm_channel_t *channel, int index, rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean enable)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    int queue_enable = enable;
    uint32_t qm_q_idx = NO_DATA;
    
    /* Get the vport_id for GSU driver function */
    uint16_t channel_id;
    uint16_t tmroot_id;
    uint32_t vport_id = egress_tm_get_tmgroup(mo, &channel_id, &tmroot_id, BCMOS_TRUE);
    
    /* Set force_excessive_delay to disable queue using GSU driver function */
    /* Application only for HW mapped queues */
    if (vport_id != DRV_NO_DATA)
    {
        egress_tm_get_qm_q(mo, index, &qm_q_idx);

        if (qm_q_idx == NO_DATA)
            return BDMF_ERR_OK;

        rc = tm_global_disable_queue(vport_id, qm_q_idx, !queue_enable);
    }
    
    return rc;
}

int egress_tm_rl_config(struct bdmf_object *mo, rdpa_tm_rl_cfg_t *rl_cfg, int weight, bdmf_boolean enable)
{
  return egress_tm_object_cfg_hw_write(mo);
}

bdmf_error_t rdpa_rdd_tx_queue_stat_read(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry, rdpa_stat_1way_t *stat)
{
  return BDMF_ERR_OK;
}

bdmf_error_t rdpa_rdd_tx_queue_stat_clear(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry)
{
  return BDMF_ERR_OK;
}

int egress_tm_queue_occupancy_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    rdpa_stat_t *queue_occupancy = (rdpa_stat_t *)val;
    uint32_t pkt_cnt = 0, byte_cnt = 0;
    uint32_t aggr_packet = 0;
    uint32_t qm_q_idx = 0;
    int num_phys_queues, i;
    tm_drv_priv_t *ptm = (tm_drv_priv_t *)bdmf_obj_data(egress_tm_get_top_object(mo));
    int rc;

    queue_occupancy->packets = 0;
    queue_occupancy->bytes = 0;

    rc = egress_tm_get_qm_q(mo, index, &qm_q_idx);
    if (rc)
        return rc;

    /* For a service queue the single logical queue maps to SERVICE_Q_QSET_SIZE
     * consecutive physical QM queues.  egress_tm_get_qm_q() returns the global
     * address of the first physical queue (index 0 in the set), so iterate over
     * all of them and accumulate. */
    num_phys_queues = egress_tm_is_service_q(ptm) ? SERVICE_Q_QSET_SIZE : 1;

    for (i = 0; i < num_phys_queues; i++, qm_q_idx++)
    {
        if (is_qm_queue_aggregation_context_valid((uint16_t)qm_q_idx))
        {
            BDMF_TRACE_DBG_OBJ(mo, "NON ZERO AGG CONTEXT - for qm queue %d\n", qm_q_idx);
            aggr_packet = 1;
        }
 
        rc = drv_qm_get_queue_occupancy_ex((uint16_t)qm_q_idx, &pkt_cnt, &byte_cnt);
        if (rc)
            return rc;
        
        BDMF_TRACE_DBG_OBJ(mo, "queue occupancy for qm queue %d: packets=%d, bytes=%d\n",
                           qm_q_idx, pkt_cnt + aggr_packet, byte_cnt);

        BDMF_TRACE_DBG("fetch from bdmf index %ld -> hw_queue_ix %d, ctrs %d\n", index, qm_q_idx, pkt_cnt);

        queue_occupancy->packets += pkt_cnt + aggr_packet;
        queue_occupancy->bytes += byte_cnt;
    }
    return 0;
}

bdmf_error_t egress_tm_is_queue_empty_on_channel_ex(bdmf_object_handle tm_obj, bdmf_index queue_index, bdmf_boolean *is_empty)
{
    rdpa_stat_t q_stat = {};
    bdmf_error_t rc;

    *is_empty = 1;

    rc = egress_tm_queue_occupancy_read_ex(tm_obj, NULL, queue_index, &q_stat, 0);
    if (rc)
        return rc;

    if (q_stat.packets || q_stat.bytes)
        *is_empty = 0;

    return 0;
}

bdmf_error_t egress_tm_is_empty_on_channel_ex(bdmf_object_handle tm_obj, bdmf_boolean *is_empty)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(tm_obj);
    bdmf_index i;

    *is_empty = 1;
    if (tm->level == rdpa_tm_level_queue)
    {
        for (i = 0; i < tm->num_queues && !rc; i++)
        {
            if (!tm->queue_configured[i])
                continue;

            rc = egress_tm_is_queue_empty_on_channel_ex(tm_obj, i, is_empty);
            if (rc)
                return rc;

            if (*is_empty == 0)
                return 0;
        }
    }
    else
    {
        for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS && !rc; i++)
        {
            if (tm->sub_tms[i])
                rc = egress_tm_is_empty_on_channel_ex(tm->sub_tms[i], is_empty);

            if (rc)
                return rc;

            if (*is_empty == 0)
                return 0;
        }
    }
    return rc;
}

void rdpa_update_wrr(struct bdmf_object *mo)
{
}

/* root object differs from top object in case of channel group (LLID),
 * whereas each root object's subsidiary is considered top object in its hierarchy
 */
bdmf_object_handle egress_tm_get_root_object(bdmf_object_handle mo)
{
    while (mo->owner && mo->owner->drv == rdpa_egress_tm_drv())
        mo = mo->owner;
    return mo;
}

int egress_tm_get_qm_q(struct bdmf_object *mo, bdmf_index index, uint32_t *qm_q_idx)
{
    struct bdmf_object *pmo          = egress_tm_get_top_object(mo);
    tm_drv_priv_t      *ptm          = (tm_drv_priv_t *)bdmf_obj_data(pmo);
    tm_drv_priv_t      *tm           = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean        is_dual_rate = (tm->rl_rate_mode == rdpa_tm_rl_dual_rate);
    uint32_t            node_id_ext  = (is_dual_rate || egress_tm_is_service_q(ptm)) ?
                                       ((1 << DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET) |
                                        (((int)index & DB_SCHEDULER_NODE_ID_EXT_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_ID_OFFSET)) : 0;
    uint32_t            db_node_id   = TM_SCHED_GET_DB_NODE_ID(node_id_ext, tm->index, 0);
    uint32_t            queue_id;
    uint32_t            tmgroup_id;
    uint16_t            idx;
    uint32_t            db_queue_id;
    int                 l4s          = 0;
    int                 rc           = BDMF_ERR_OK;

    if (index >= RDPA_MAX_EGRESS_QUEUES)
    {
        BDMF_TRACE_ERR("Queue index (%ld) out of range\n", index);
        return BDMF_ERR_RANGE;
    }

    queue_id = tm->queue_cfg[index].queue_id;

    /* bdmf_session_print(NULL,
       " egress_tm_at_queue_cfg_del: bdmf_object %22s (&mo  = 0x%8x) - cfg[%2d].queue_id = %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d       - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[index]); */

    if (queue_id == BDMF_INDEX_UNASSIGNED)
    {
        return BDMF_ERR_NOENT;
    }

    /* Look for the parent scheduler */
    if (_egress_tm_object_is_new(tm->index, node_id_ext, 0, &idx))
    {
        bdmf_session_print(NULL, " egress_tm_get_qm_q: egress_tm[%3d].[index:tmgroup_id] = [ %3d --- ] - No parent scheduler instantiated in HW\n",
            idx, (int)(tm->index));
        return BDMF_ERR_INTERNAL;
    }

    /* Get HW GSU identification parameters */
    tmgroup_id = drv_egress_tm_list.drv_egress_tm[idx].tmgroup_id;

    if (tmgroup_id == DRV_NO_DATA)
    {
        bdmf_session_print(NULL, " egress_tm_get_qm_q: bdmf_object %22s (&mo  = 0x%8x) - cfg[%2d].queue_id = %3d - egress_tm not mapped to HW GSU\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, queue_id);
        return BDMF_ERR_INTERNAL;
    }

    db_queue_id = TM_QUEUE_GET_DB_QUEUE_ID(db_node_id, (node_id_ext ? 0 : (int)index), l4s);

    if (tm_global_get_qm_queue_address(tmgroup_id, QM_DS, db_queue_id, TM_ADDRESS_GLOBAL, qm_q_idx))
        return BDMF_ERR_PARM;

    return rc;
}

#define EGRESS_TM_C2D_TOKEN_VALID        (1u << 31)
#define EGRESS_TM_C2D_TOKEN_DDR_DISABLE  (1u << 0)

int rdpa_egress_tm_queue_copy_to_ddr_save_and_disable(bdmf_object_handle sched, int queue, uint32_t *saved)
{
    uint32_t qm_q_idx = 0;
    qm_q_context ctx = {};
    int rc;

    if (saved)
        *saved = 0;

    /* Map (scheduler, queue index) to the global QM queue index. Returns an error for
     * queue slots that are not configured/mapped - the caller iterates all slots and skips. */
    rc = egress_tm_get_qm_q(sched, (bdmf_index)queue, &qm_q_idx);
    if (rc)
        return rc;

    rc = ag_drv_qm_q_context_get((uint16_t)qm_q_idx, &ctx);
    if (rc)
        return rc;

    if (saved)
        *saved = EGRESS_TM_C2D_TOKEN_VALID | (ctx.ddr_copy_disable ? EGRESS_TM_C2D_TOKEN_DDR_DISABLE : 0);

    if (ctx.ddr_copy_disable)
        return 0; /* already disabled - leave as-is */

    ctx.ddr_copy_disable = 1;
    return ag_drv_qm_q_context_set((uint16_t)qm_q_idx, &ctx);
}

int rdpa_egress_tm_queue_copy_to_ddr_restore(bdmf_object_handle sched, int queue, uint32_t saved)
{
    uint32_t qm_q_idx = 0;
    qm_q_context ctx = {};
    int rc;

    if (!(saved & EGRESS_TM_C2D_TOKEN_VALID))
        return 0; /* nothing was saved for this queue */

    rc = egress_tm_get_qm_q(sched, (bdmf_index)queue, &qm_q_idx);
    if (rc)
        return rc;

    rc = ag_drv_qm_q_context_get((uint16_t)qm_q_idx, &ctx);
    if (rc)
        return rc;

    ctx.ddr_copy_disable = (saved & EGRESS_TM_C2D_TOKEN_DDR_DISABLE) ? 1 : 0;
    return ag_drv_qm_q_context_set((uint16_t)qm_q_idx, &ctx);
}

/*************************************************************************
 * Object callbacks
 ************************************************************************/

/* "queue_stat" attribute "read" callback */
int egress_tm_attr_queues_stat_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    uint32_t qm_q_idx = 0;
    bdmf_error_t rc;
    uint64_t temp_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ];
    rdpa_stat_1way_t *stat = (rdpa_stat_1way_t *)val;
    tm_drv_priv_t *ptm = (tm_drv_priv_t *)bdmf_obj_data(egress_tm_get_top_object(mo));
    int num_phys_queues, i;
    memset(stat, 0, sizeof(*stat));
    rc = egress_tm_get_qm_q(mo, index, &qm_q_idx);
    if (rc != 0)
        return rc;
   
    num_phys_queues = egress_tm_is_service_q(ptm) ? SERVICE_Q_QSET_SIZE : 1;

    for (i = 0; i < num_phys_queues; i++)
    {
        rc = drv_cnpl_counter_read(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_DROP_COUNTER, temp_cntr_arr, 0, qm_q_idx + i, 1);
        rdpa_common_update_cntr_results_uint32(&(stat->discarded.packets), &(accumulative_queue_stat[qm_q_idx].discarded.packets), (uint32_t)temp_cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->discarded.bytes), &(accumulative_queue_stat[qm_q_idx].discarded.bytes), (uint64_t)temp_cntr_arr[1]);

        rc = drv_cnpl_counter_read(CNPL_DS_CMN, CNPL_DS_CMN_HW_BLOCK_ID_EGRESS_COUNTER, temp_cntr_arr, 0, qm_q_idx + i, 1);
        rdpa_common_update_cntr_results_uint32(&(stat->passed.packets), &(accumulative_queue_stat[qm_q_idx].passed.packets), (uint32_t)temp_cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->passed.bytes), &(accumulative_queue_stat[qm_q_idx].passed.bytes), (uint64_t)temp_cntr_arr[1]);
    }
    return 0;
}

/* "queue_stat" attribute "write" callback */
int egress_tm_attr_queue_stat_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    bdmf_session_print(NULL, " egress_tm_attr_queue_stat_write     : bdmf_object %22s (&mo  = 0x%8x) - size = %4d - TB completed\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), size);
    return 0;
}

/* delete single queue from a channel */
int egress_tm_attr_queue_cfg_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    tm_drv_priv_t   *tm           = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_channel_t    *channel      = egress_tm_channel_get_first(mo);
    uint16_t         channel_id   = channel ? channel->channel_id : DRV_NO_DATA;
    uint32_t         queue_id;
    int              rc           = BDMF_ERR_OK;

    if (index >= RDPA_MAX_EGRESS_QUEUES)
    {
        BDMF_TRACE_ERR("Queue index (%ld) out of range\n", index);
        return BDMF_ERR_RANGE;
    }

    queue_id = tm->queue_cfg[index].queue_id;

    /* bdmf_session_print(NULL,
       " egress_tm_at_queue_cfg_del: bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d       - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[index]); */

    if (queue_id == BDMF_INDEX_UNASSIGNED)
    {
        bdmf_session_print(NULL, " egress_tm_at_queue_cfg_del: bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - Queue does not exist - NOP\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, queue_id);
    }
    else
        rc = egress_tm_queue_cfg_hw_clear(mo, index);

    if (!rc && tm->queue_cfg[index].rl_cfg)
        rc = egress_tm_rl_object_update(mo, NULL, tm->queue_cfg[index].rl_cfg, index);

    if (!rc)
    {
        /* Delete the egress_tm queue */
        BDMF_TRACE_DBG_OBJ(mo, "%s: delete queue:: channel: %d, queue_id: %ld\n", mo->name, channel_id, index);
        /* egress_tm_delete_single_queue(mo, qtm_ctl, channel, tm, (int)index); */      /* JB TBC: Need to do minimal set of actions */

        memset(&tm->queue_cfg[index], 0x00, sizeof(tm->queue_cfg[index]));
        tm->queue_cfg[index].queue_id = BDMF_INDEX_UNASSIGNED;
        tm->queue_id_assigned[index]  = 0;

#ifdef DRV_TM_TREE_DBG
        bdmf_session_print(NULL,
            " egress_tm_at_queue_cfg_del: bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d - End\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, tm->queue_cfg[index].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[index]);
#endif
    }
    else
    {
        bdmf_session_print(NULL,
            " egress_tm_at_queue_cfg_del: bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - tm->enable_cfg.enable|q_assigned = %2d|%1d - rc = %d - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), (int)index, tm->queue_cfg[index].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[index], rc);
    }

    return rc;
}

int egress_tm_queue_cfg_hw_clear(struct bdmf_object *mo, int queue_index)
{
    tm_drv_priv_t       *tm            = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index           index         = tm->index;
    uint8_t              node_id_ext   = 0;             /* Queue parent node_id extension (!= 0 in case of hidden parent scheduler creation)                  */
    uint8_t              num_queues    = tm->num_queues;
    rdpa_drv_egress_tm   drv_egress_tm = {};
    uint16_t             global_channel_id;
    uint16_t             channel_id;
    uint32_t             tmgroup_id;

    uint8_t              state         = 0;
    int                  qm_id         = QM_DS;         /* There is only one QM - The one used is QM_DS as it is the first one starting from the base address */
    uint32_t             db_node_id;
    uint32_t             queue_id      = tm->queue_cfg[queue_index].queue_id;
    uint32_t             db_queue_id;
    int                  input_index   = queue_index;
    tm_queue_set_state   queue_set_state;
    int                  l4s           = 0;
    bdmf_boolean         is_l4s_pair  = (tm->subsidiary_type == rdpa_subsidiary_l4s);
    bdmf_boolean         is_new_queue  = BCMOS_TRUE;
    bdmf_boolean         is_qset       = BCMOS_FALSE;
    int                  rc            = BDMF_ERR_OK;

    bcmos_bool           is_hidden_sched = BCMOS_FALSE;
    bcmos_bool           detach_flow;
    uint32_t             qm_q_idx;
    uint16_t             parent_idx;
    uint16_t             idx;

    int                  qset_size        = 1;
    int                  nb_queues_to_rem = 1;
    int                  nb_queues_to_ena = 1;
    int                  queue_idx;
    int                  i;

#if 0
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x) - cfg[%2d].queue_id = %3d       - tm->enable_cfg.enable|q_assigned = %2d|%1d       - Begin\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
#endif

    /* Sanity check */
    if (queue_index >= num_queues)
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = --- - idx = %3d >= %3d = num_queues - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_index, num_queues);
        return BDMF_ERR_PARM;
    }

    if (queue_id == BDMF_INDEX_UNASSIGNED)
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - Queue does not exist\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id);
        return BDMF_ERR_OK;
    }

    db_queue_id = TM_QUEUE_GET_DB_QUEUE_ID_COMMON(index, queue_index, l4s);

    rc = _egress_tm_queue_is_new(mo, queue_id, &is_new_queue, &db_queue_id);
    if (rc)
        return rc;

    if (is_new_queue)
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - queue not mapped to HW GSU\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id);
        return BDMF_ERR_OK;
    }

    /* Look for the parent scheduler */
    if (_egress_tm_object_is_new(index, node_id_ext, 0, &parent_idx))
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg_hw_cl : egress_tm[   ].[ext:index:tmgroup_id] = [ 0x%2x %3d --- ] - Scheduler does not exist - ALARM\n",
            node_id_ext, (int)index);
        return BDMF_ERR_PARM;
    }

    /* Get HW GSU identification parameters */
    tmgroup_id        = drv_egress_tm_list.drv_egress_tm[parent_idx].tmgroup_id;
    channel_id        = drv_egress_tm_list.drv_egress_tm[parent_idx].channel_id;
    global_channel_id = drv_egress_tm_list.drv_egress_tm[parent_idx].global_channel_id;

    if (tmgroup_id == DRV_NO_DATA)
    {
        bdmf_session_print(NULL, " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - egress_tm not mapped to HW GSU - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id);
        assert(0);
    }

#ifdef DRV_TM_TREE_DBG
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - queue[dqId:is_new] = [ 0x%7x %1d ]\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, db_queue_id, is_new_queue);
    bdmf_session_print(NULL,
        " egress_tm_queue_cfg_hw_cl : egress_tm[%3d].[ext:index:tmgroup:chan] = [ 0x%2x %3d %3d %2d ] - cfg[%2d].queue_id = %3d - [mode:rlm:#sp:#q] = [ %2d %2d %2d %2d ]\n",
        parent_idx, node_id_ext, (int)index, tmgroup_id, channel_id, queue_index, queue_id, tm->mode, tm->rl_rate_mode, tm->num_sp_elements, tm->num_queues);
#endif

    /* Delete queue from HW GSU */

    if ((tmgroup_id == TMGROUP_SERVICE_Q) || is_l4s_pair)
    {
        is_qset   = BCMOS_TRUE;
        if (tmgroup_id == TMGROUP_SERVICE_Q)
        {
            qset_size        = SERVICE_Q_QSET_SIZE;
            nb_queues_to_rem = SERVICE_Q_QSET_SIZE;
        }
        else
            qset_size = L4S_QSET_SIZE;
    }

    /* Identify if a hidden scheduler was inserted */
    node_id_ext = TM_QUEUE_GET_PARENT_NODE_ID_EXT(db_queue_id);
    if (node_id_ext)
        input_index = 0;

    /* Initialize queue_set_state structure */
    _egress_tm_get_queue_set_state(index, node_id_ext, input_index, is_qset, &queue_set_state);

    /* Look for potential hidden scheduler scheduler */
    if (node_id_ext)
    {
        if (_egress_tm_object_is_new(index, node_id_ext, 0, &idx))
        {
            bdmf_session_print(NULL, " egress_tm_queue_cfg_hw_cl : egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - Hidden scheduler not found - ALARM\n",
                idx, node_id_ext, (int)index, tmgroup_id);
            return BDMF_ERR_INTERNAL;
        }
        is_hidden_sched = BCMOS_TRUE;
    }
    db_node_id = TM_SCHED_GET_DB_NODE_ID(node_id_ext, index, 0);

    detach_flow = (queue_set_state.length == qset_size) ? BCMOS_TRUE : BCMOS_FALSE;

    /* bdmf_session_print(NULL,
" egress_tm_queue_cfg       : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - input_idx = %1d Qset[len|sz:qm_q_idx] = [ %1d|%1d 0x%8x ] - Detach_flow = %1d\n",
        mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, input_index,
        qset_size, queue_set_state.length, queue_set_state.local_qm_q_idx, detach_flow); */

    if (detach_flow)
    {
        /* bookkeeping of the wred profile table */
        rc = rc ? rc : rdpa_rdd_add_remove_tm_queue_profile_cfg(&tm->queue_cfg[queue_index], BCMOS_TRUE, NULL); 

        if (tm->queue_cfg[queue_index].reserved_packet_buffers)
        {
            int  current_profile_index;
            /* account for the fact that one less queue uses this reservation profile - allowing reuse if none left */
            rc =  rc ? rc : rdpa_get_active_mbr_profile_index(&tm->queue_cfg[queue_index], &current_profile_index);
            rc =  rc ? rc : rdpa_rdd_tm_queue_mbr_profile_free_by_index(mo, 0, current_profile_index, 0);
        }

        rc = rdp_tm2pp_detach_flow_from_queue(tmgroup_id, input_index, &queue_set_state, qm_id, FULL_QUEUE_SET, BCMOS_TRUE, &qm_q_idx);

        if (!rc)
        {
            queue_idx        = is_l4s_pair ? 0         : queue_index;
            nb_queues_to_ena = is_l4s_pair ? qset_size : 1;

            for (i = 0; i < nb_queues_to_ena; i++)
            {
                 /* bdmf_session_print(NULL, "_egress_tm_drv_remove_queue: egress_tm[%3d].[ext:index:tmgroup_id] = [ 0x%2x %3d %3d ] - [qm_q_idx:qIndex:ena] = [ 0x%8x %2d %2d ]\n",
                    parent_idx, 0, (int)index, tmgroup_id, (qm_q_idx + i), (queue_idx + i), BCMOS_FALSE); */
                _egress_tm_set_queue_enable(tm, channel_id, (queue_idx + i), (qm_q_idx + i), BCMOS_FALSE);
            }
        }
    }

    for (i = (nb_queues_to_rem - 1); i >= 0; i--)
        rc = rc ? rc : tm_global_queue_remove_entry(tmgroup_id, db_node_id, (input_index + i), &state, qm_id, &queue_set_state);

    /* Remove hidden scheduler */
    if (!rc)
    {
        if (is_hidden_sched)
        {
            bcmos_bool is_implicit_cmd = BCMOS_FALSE;
            bcmos_bool is_removed      = BCMOS_FALSE;

#ifdef DRV_TM_TREE_DBG
            {
            rdpa_drv_egress_tm  *hidden_egress_tm = &drv_egress_tm_list.drv_egress_tm[idx];
            bdmf_session_print(NULL,
" egress_tm_queue_cfg_hw_cl : egress_tm[%3d].[ext:index:tmgroup:chan] = [ 0x%2x %3d %3d %2d ] - cfg[%2d].queue_id = %3d - [mode:rlm:#sp:#q] = [ %2d %2d %2d %2d ] - Hid node rem\n",
            idx, node_id_ext, (int)index, tmgroup_id, channel_id, input_index, queue_id, hidden_egress_tm->mode, rdpa_tm_rl_single_rate, hidden_egress_tm->num_sp_elements,
            hidden_egress_tm->num_queues);
            }
#endif

            rc = tm_global_sched_remove_entry(tmgroup_id, db_node_id, is_implicit_cmd, &is_removed);

            if (is_removed)
            {
                drv_egress_tm.index             = DRV_NO_DATA;
                drv_egress_tm.tmgroup_id        = DRV_NO_DATA;
                drv_egress_tm.channel_id        = DRV_NO_DATA;
                drv_egress_tm.tmroot_id         = DRV_NO_DATA;
                drv_egress_tm.global_channel_id = DRV_NO_DATA;
                _egress_tm_drv_save_to_list(&drv_egress_tm, idx);
            }
        }
    }

    if (!rc)
    {
        _gsu_db_queue_id_set(global_channel_id, queue_id, DRV_NO_DATA);

#ifdef DRV_TM_TREE_DBG
        bdmf_session_print(NULL,
" egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d - gsu_db_qId[tmg][gch:ch:id][gbl_ch:id][%2d][%2d %2d %3d][%2d %3d] = 0x%8x\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, queue_id, tmgroup_id, global_channel_id, channel_id, queue_id, global_channel_id, queue_id, db_queue_id);
#endif

#if 0
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d       - tm->enable_cfg.enable|q_assigned = %2d|%1d - End\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
#endif
    }
    else
    {
        bdmf_session_print(NULL,
            " egress_tm_queue_cfg_hw_cl : bdmf_object %22s (&mo  = 0x%8x)        - cfg[%2d].queue_id = %3d       - tm->enable_cfg.enable|q_assigned = %2d|%1d - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF), queue_index, tm->queue_cfg[queue_index].queue_id, tm->enable_cfg.enable, tm->queue_id_assigned[queue_index]);
    }

    return rc;
}

int egress_tm_attr_aqm_stats_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
   uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean enable = *(bdmf_boolean *)val;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint16_t channel_id;
    uint16_t tmroot_id;
    uint32_t vport_id;
    int i;
    
    /* The attribute is applicable to primary egress tms only */
    if (tm->level == rdpa_tm_level_secondary)
    {
        BDMF_TRACE_ERR("aqm_stats in a secondary egress tm is controlled from its primary egress tm\n");
        return BDMF_ERR_OK;
    }

    tm->aqm_stats = enable;

    /* Go over subsidiaries */
    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
    {
        tm_drv_priv_t *sub_tm;

        if (!tm->sub_tms[i])
            continue;

        sub_tm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);
        sub_tm->aqm_stats = enable;
    }

    /* Get the vport_id for GSU driver function */
    vport_id = egress_tm_get_tmgroup(mo, &channel_id, &tmroot_id, BCMOS_TRUE);

    if (vport_id != DRV_NO_DATA)
    {
        /* Enable/disable stats on queues of the primary TM */
        for (i = 0; i < tm->num_queues; i++)
        {
            uint32_t qm_q_idx = NO_DATA;
            bdmf_error_t queue_rc;
            
            egress_tm_get_qm_q(mo, i, &qm_q_idx);

            if (qm_q_idx != NO_DATA)
            {
                queue_rc = tm_global_set_queue_aqm_stats_enable(vport_id, qm_q_idx, enable);
                if (queue_rc != BDMF_ERR_OK)
                {
                    BDMF_TRACE_ERR("Failed to set aqm_stats on queue %d (QM index %d) of egress_tm %s: error %d\n", 
                                   i, qm_q_idx, mo->name, queue_rc);
                    rc = queue_rc;
                }
            }
        }

        /* Enable/disable stats on queues of the subsidiary TMs */
        for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
        {
            tm_drv_priv_t *sub_tm;
            int j;

            if (!tm->sub_tms[i])
                continue;

            sub_tm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);

            for (j = 0; j < sub_tm->num_queues; j++)
            {
                uint32_t qm_q_idx = NO_DATA;
                bdmf_error_t queue_rc;
                
                egress_tm_get_qm_q(tm->sub_tms[i], j, &qm_q_idx);

                if (qm_q_idx != NO_DATA)
                {
                    queue_rc = tm_global_set_queue_aqm_stats_enable(vport_id, qm_q_idx, enable);
                    if (queue_rc != BDMF_ERR_OK)
                    {
                        BDMF_TRACE_ERR("Failed to set aqm_stats on queue %d (QM index %d) of subsidiary egress_tm %s: error %d\n", 
                                       j, qm_q_idx, tm->sub_tms[i]->name, queue_rc);
                        rc = queue_rc;
                    }
                }
            }
        }
    }

    return rc;
}

/*************************************************************************
 * Functions in use by other drivers internally
 ************************************************************************/
int _rdpa_egress_tm_object_cfg(bdmf_object_handle tm_obj)
{
    int rc = 0;

    if (!tm_obj)
        return BDMF_ERR_PARM;

    rc = egress_tm_object_cfg_hw_write(tm_obj);
    
    return rc;
}

/* Prototype for this one found in rdpa_int.h */
int _rdpa_egress_tm_enable_set(bdmf_object_handle tm_obj, bdmf_boolean enable, bdmf_boolean flush)
{
    tm_drv_priv_t *tm;
    int rc = 0;

    if (!tm_obj)
        return BDMF_ERR_PARM;

    tm = (tm_drv_priv_t *)bdmf_obj_data(tm_obj);

    /* This operation is only allowed for top-level TM */
    if (tm->upper_level_tm)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, tm_obj, "Can't enable/disable subsidiary scheduler\n");

    if (tm_obj->state != bdmf_state_init)
        rc = egress_tm_enable_set(tm_obj, enable, flush);
    else
        tm->enable_cfg.enable = enable;
    return rc;
}

/* Bind/unbind channel.
 * bind: owner!=NULL, unbind : owner==NULL
 */
int _rdpa_egress_tm_channel_set(bdmf_object_handle tm_obj, bdmf_object_handle owner, rdpa_port_type wan_type, int16_t channel_id)
{
    tm_drv_priv_t *tm;
    tm_channel_t *channel;
    bdmf_error_t rc = 0;
    bdmf_boolean enable;
    bdmf_object_handle old_tm_obj;

    if (!tm_obj)
        return BDMF_ERR_PARM;
    tm = (tm_drv_priv_t *)bdmf_obj_data(tm_obj);

    /* This operation is only allowed for top-level TM */
    if (tm->upper_level_tm)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, tm_obj, "Can't set channel on subsidiary scheduler\n");

    if (tm->level == rdpa_tm_level_secondary)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, tm_obj, "Secondary level egress_tm must be a subsidiary egress_tm\n");

    enable = tm->enable_cfg.enable;

    /* Find channel context. If it is already bound to another egress_tm - it is an error */
    channel = egress_tm_channel_get(tm->tm_identity, channel_id);

    if (!channel)
    {
        if (!owner)
        {
            /* During unbind, the channel_id may not match tm_identity (e.g. GbE WAN port
             * whose emac index differs from the PON channel array offset). Fall back to
             * scanning for the channel actually bound to this egress_tm. */
            channel = egress_tm_channel_get_first(tm_obj);
            if (!channel)
                return 0; /* Not bound to any channel — nothing to do */
        }
        else
        {
            bdmf_session_print(NULL, "_rdpa_egress_tm_channel_set: bdmf_object %22s (&mo  = 0x%8x) - channel == NULL - channel_id %d is invalid - ALARM\n",
                tm_obj->name, (uint32_t)((uint64_t)tm_obj&0xFFFFFFFF), channel_id);
            assert(0);
        }
    }

    old_tm_obj = channel->egress_tm;
    /* Unbind the old egress_tm object from channel if necessary */
    if (old_tm_obj && old_tm_obj != tm_obj)
    {
        /* Unbind old egress_tm if bind new.
         * Report error if un-binding wrong egress_tm from the channel
         */
        if (!owner)
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, tm_obj, "channel_id %d is bound to %s\n",
                channel_id, channel->egress_tm->name);
        }

        _rdpa_egress_tm_channel_set(old_tm_obj, NULL, wan_type, channel_id);
    }

    /* Unbind channel ? */
    if (!owner)
    {
        /* Do nothing if not bound */
        if (!channel->egress_tm)
        {
            bdmf_session_print(NULL, "_rdpa_egress_tm_channel_set: bdmf_object %22s (&mo  = 0x%8x) - channel->egress_tm == NULL - Do nothing as not bound\n",
                tm_obj->name, (uint32_t)((uint64_t)tm_obj&0xFFFFFFFF));
            return 0;
        }
        if (enable)
            egress_tm_enable_set_on_channel(tm_obj, channel, 0, 0);
        /* To be completed: egress_tm_rdd_resources_free_on_channel(tm_obj, channel); */
        channel->egress_tm = NULL;
        channel->owner = NULL;
        tm->wan_type = rdpa_port_type_none;
    }
    else
    {
        /* Assign new channel */
        tm->wan_type = wan_type;
        channel->egress_tm = tm_obj;
        channel->owner = owner;
        channel->port_type = wan_type;
       
        if (channel->channel_id != channel_id)
        {
            bdmf_session_print(NULL,
                "_rdpa_egress_tm_channel_set: bdmf_object %22s (&mo  = 0x%8x) - &owner = 0x%8x    channel_id = %2d <> %2d = channel->channel_id - ALARM\n",
                tm_obj->name, (uint32_t)((uint64_t)tm_obj&0xFFFFFFFF), (uint32_t)((uint64_t)owner&0xFFFFFFFF),
                channel_id, channel->channel_id);
            assert(0);
        }

        /* To be completed: rc = egress_tm_rdd_resources_alloc_on_channel(tm_obj, channel, -1);*/
        if (enable)
            rc = rc ? rc : egress_tm_enable_set_on_channel(tm_obj, channel, enable, 0);

        /* Try to roll-back */
        if (rc)
        {
            if (enable)
                egress_tm_enable_set_on_channel(tm_obj, channel, 0, 0);
            /* To be completed: egress_tm_rdd_resources_free_on_channel(tm_obj, channel);*/
            channel->egress_tm = NULL;
            channel->owner = NULL;
            if (old_tm_obj)
            {
                int rc1;
                rc1 = _rdpa_egress_tm_channel_set(old_tm_obj, owner, wan_type, channel_id);
                rc1 = rc1 ? rc1 : egress_tm_enable_set_on_channel(old_tm_obj, channel, enable, 0);
                if (rc1)
                {
                    BDMF_TRACE_RET_OBJ(rc1, tm_obj, "Roll-back binding of %s to %s failed\n",
                        owner->name, old_tm_obj->name);
                }
            }
        }
    }

    /* Unset enable if there are no channels on egress_tm */
    if (!egress_tm_channel_get_first(tm_obj))
        egress_tm_enable_store(tm, 0);

    return rc;
}

/* Reverse-map a global QM queue address to an RDPA queue_id for a given channel.
 * Iterates gsu_db_queue_id[global_channel_id] to find the queue_id whose
 * db_queue_id maps (via tm_global_get_qm_queue_address) to qm_queue. */
static int _rdpa_egress_tm_queue_id_by_channel_qm_queue(int tmgroup_id, int global_channel_id, int qm_queue, uint32_t *queue_id)
{
    int page_idx, page_entry;

    for (page_idx = 0; page_idx < GSU_QUEUE_NUM_PAGES; page_idx++)
    {
        uint32_t *page = gsu_db_queue_id[global_channel_id][page_idx];
        if (!page)
            continue;
        for (page_entry = 0; page_entry < GSU_QUEUE_PAGE_SIZE; page_entry++)
        {
            uint32_t db_queue_id = page[page_entry];
            uint32_t qm_q_addr   = 0;

            if (db_queue_id == DRV_NO_DATA)
                continue;
            if (tm_global_get_qm_queue_address(tmgroup_id, QM_DS, db_queue_id, TM_ADDRESS_GLOBAL, &qm_q_addr))
                continue;
            if (qm_q_addr == (uint32_t)qm_queue)
            {
                *queue_id = (page_idx << GSU_QUEUE_PAGE_BITS) | page_entry;
                return 0;
            }
        }
    }
    return BDMF_ERR_NOENT;
}

/* Get RDPA queue_id by lan_port and QM queue */
int _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(rdpa_port_type port_type, uint32_t port_index, int qm_queue, uint32_t *queue_id)
{
    int channel          = port_mapping_channel_get(port_type, port_index);
    int tmgroup_id       = DRV_NO_DATA;
    int global_channel_id;
    int rc;

    rc = _rdpa_egress_tm_dir_channel_get_tmgroup(rdpa_dir_ds, channel, &tmgroup_id, &global_channel_id);
    if (rc)
        return rc;

    return _rdpa_egress_tm_queue_id_by_channel_qm_queue(tmgroup_id, global_channel_id, qm_queue, queue_id);
}

/* Get RDPA queue_id by wan_flow, wan_port and QM queue */
int _rdpa_egress_tm_queue_id_by_wan_flow_port_qm_queue(int *wan_flow, rdd_vport_id_t port, rdpa_port_type wan_type, int qm_queue, uint32_t *queue_id)
{
    int channel_id       = *wan_flow;
    int tmgroup_id       = DRV_NO_DATA;
    int global_channel_id;
    int rc;

#ifdef CONFIG_BCM_TCONT
    if ((wan_type == rdpa_port_gpon) || (wan_type == rdpa_port_xgpon) || (wan_type == rdpa_port_hsp))
    {
        rc = rdpa_gem_flow_id_to_tcont_channel_id(*wan_flow, &channel_id);
        if (rc)
            return rc;
    }
#endif

    rc = _rdpa_egress_tm_dir_channel_get_tmgroup(rdpa_dir_us, channel_id, &tmgroup_id, &global_channel_id);
    if (rc)
        return rc;

    return _rdpa_egress_tm_queue_id_by_channel_qm_queue(tmgroup_id, global_channel_id, qm_queue, queue_id);
}

int _rdpa_egress_tm_orl_prty_set(bdmf_object_handle tm_obj, rdpa_tm_orl_prty orl_prty)
{
    tm_drv_priv_t *tm;
    int rc = 0;

    bdmf_session_print(NULL, "_rdpa_egress_tm_orl_prty_set: &tm_obj = 0x%8x - orl_prty = %d\n", (uint32_t)((uint64_t)tm_obj & 0xFFFFFFFF), orl_prty);

    if (!tm_obj)
        return BDMF_ERR_PARM;
    tm = (tm_drv_priv_t *)bdmf_obj_data(tm_obj);

    /* This operation is only allowed for top-level TM */
    if (tm->upper_level_tm)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, tm_obj, "Can't set orl_prty on subsidiary scheduler\n");

    if (us_overall_rl_obj)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, tm_obj, "Overall RL is not supported.\n");
        rc = BDMF_ERR_PARM;
    }

#if 0
    /*************************************************************************************************/
    /* Overall RL is not supported.                                                                  */
    /* Sanity check to implement in order to garantee <us_overall_rl_obj> = NULL                     */
    /*     - Set orl_prty but...                                                                     */
    /*     - NOP (policing is made on <egress_tm->overall_rl> which defines if <orl_prty> has effect */
    /*************************************************************************************************/
    if (tm_obj->state != bdmf_state_init && us_overall_rl_obj)
        rc = egress_tm_orl_set(tm_obj, orl_prty);
#endif

    if (!rc)
        tm->orl_prty = orl_prty;

    return rc;
}

void egress_tm_dir_set(struct bdmf_object *mo, rdpa_traffic_dir dir)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_drv_priv_t *tm_sub;
    int i;

    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
    {
        if (tm->sub_tms[i])
        {
            tm_sub = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);
            tm_sub->dir = dir;
            if (dir == rdpa_dir_ds)
                BDMF_TRACE_ERR("egress_tm_dir_set works with us support only\n");
            tm_sub->tm_identity = TM_PON_DSL_AE;
        }
    }

    if (dir == rdpa_dir_ds)
        BDMF_TRACE_ERR("egress_tm_dir_set works with us support only\n");
    tm->tm_identity = TM_PON_DSL_AE;

    tm->dir = dir;
}

/*************************************************************************
 * Functions pulled from rdpa_egress_tm_scheduler.c
 ************************************************************************/

static __attribute__((unused))  int sched_id_in_use(sched_id_t sched_id)
{
  return 0;
}

static __attribute__((unused))  uint8_t get_scheduler_index(sched_id_t sched_id)
{
    /* assumes valid sched_id */
  return 0;
}

static __attribute__((unused))  rdpa_rdd_sched_type_t get_scheduler_type(sched_id_t sched_id)
{
    return RDD_SCHED_TYPE_PRIMARY;
}

static __attribute__((unused))  uint16_t get_num_sched_ids(void)
{
  return 128;
}

/* wred profile management copied from xrdp */

static rdpa_tm_wred_profile wred_profile[QM_WRED_PROFILE__NUM_OF];

bdmf_index rdpa_get_available_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg);
bdmf_boolean _rdpa_rdd_tx_queue_drop_alg_is_aqm(rdpa_tm_drop_alg drop_alg);
static bdmf_error_t _rdpa_wred_profile_cfg(uint8_t profile_id, rdd_queue_profile_t *queue_profile);
static void _rdpa_rdd_wred_calc_slope(uint32_t min_threshold, uint32_t max_threshold,
                                      uint32_t max_drop_probability, uint8_t *mantissa, uint8_t *exponent);

void rdpa_rdd_tm_queue_profile_free_by_index(bdmf_index profile_index);

/* [Allocate and] configure queue WRED profile */
bdmf_error_t rdpa_rdd_add_remove_tm_queue_profile_cfg(rdpa_tm_queue_cfg_t *new_queue_cfg, bdmf_boolean delete_profile, rdd_queue_profile_id_t *profile)
{
    rdd_queue_profile_t rdd_profile = {};
    bdmf_index new_profile_index;

    /* For RED, derive high_class and drop_threshold from low_class, matching XRDP behavior.
     * Must run before the drop_threshold=0 check: callers following the XRDP convention
     * pass drop_threshold=0 and rely on it being set here from low_class.max_threshold.
     * Also applies on the delete path so rdpa_get_active_profile_index finds the right profile. */
    if (new_queue_cfg->drop_alg == rdpa_tm_drop_alg_red)
    {
        new_queue_cfg->high_class.min_threshold        = new_queue_cfg->low_class.min_threshold;
        new_queue_cfg->high_class.max_threshold        = new_queue_cfg->low_class.max_threshold;
        new_queue_cfg->high_class.max_drop_probability = new_queue_cfg->low_class.max_drop_probability;
        new_queue_cfg->drop_threshold                  = new_queue_cfg->low_class.max_threshold;
    }

    /* Handle drop_threshold=0 case like XRDP - return DROP_ALL profile to block traffic */
    if (new_queue_cfg->drop_threshold == 0)
    {
        if (!delete_profile)
            *profile = QM_WRED_PROFILE_DROP_ALL;
        return BDMF_ERR_OK;
    }

    /* If queue configure - remove the old configuration */
    if (delete_profile)
    {
        return rdpa_rdd_tm_queue_profile_free(new_queue_cfg);
    }

    /*bdmf_session_print(NULL, "New Tail Drop Profile: nr bytes = %d (tail drop setting %d)\n", new_queue_cfg->drop_threshold, new_queue_cfg->drop_alg == rdpa_tm_drop_alg_dt); */

    /* For XRDP we need WRED profiles even for tail-drop queues */
    if (new_queue_cfg->drop_alg == rdpa_tm_drop_alg_dt  ||
        _rdpa_rdd_tx_queue_drop_alg_is_aqm(new_queue_cfg->drop_alg))
    {
        /* All thresholds are the same in case of tail-drop */
        new_queue_cfg->low_class.min_threshold = new_queue_cfg->drop_threshold;
        new_queue_cfg->low_class.max_threshold = new_queue_cfg->drop_threshold;
        new_queue_cfg->high_class.min_threshold = new_queue_cfg->drop_threshold;
        new_queue_cfg->high_class.max_threshold = new_queue_cfg->drop_threshold;
    }

    /* Find exist profile or allocate new one*/
    new_profile_index = rdpa_get_active_profile_index(new_queue_cfg);
    if (new_profile_index != BDMF_INDEX_UNASSIGNED)
    {
        /* Profile exist, just update the profile */
        wred_profile[new_profile_index].attached_q_num++;
        *profile = new_profile_index;
        /*bdmf_session_print(NULL, "profile %ld already exists - nr of queues with this profile = %d\n", new_profile_index, wred_profile[new_profile_index].attached_q_num); */

        /*
        BDMF_TRACE_DBG_OBJ(mo,
                        "Set queue to existing profile dir %s index %d."
                        "low threshold min %d low threshold max %d low max drop prob %d "
                        "high threshold min %d high threshold max %d high max drop prob %d "
                        "drop threshold %d attached queues %d\n", dir ? "us" : "ds", (int)new_profile_index,
                        wred_profile[new_profile_index].low_class.min_threshold,
                        wred_profile[new_profile_index].low_class.max_threshold,
                        wred_profile[new_profile_index].low_class.max_drop_probability,
                        wred_profile[new_profile_index].high_class.min_threshold,
                        wred_profile[new_profile_index].high_class.max_threshold,
                        wred_profile[new_profile_index].high_class.max_drop_probability,
                        wred_profile[new_profile_index].drop_threshold,
                        wred_profile[new_profile_index].attached_q_num);
        */
        return 0;
    }
    else
    {
        /* Need to use new profile */
        /* Look for available profile index */
        new_profile_index = rdpa_get_available_profile_index(new_queue_cfg);

        if (new_profile_index == BDMF_INDEX_UNASSIGNED)
        {
            bdmf_session_print(NULL, "No available profiles left\n");
            return BDMF_ERR_NO_MORE;
        }
    }

    if (new_queue_cfg->drop_alg == rdpa_tm_drop_alg_flow_ctrl)
    {
        rdd_profile.us_flow_control_mode = 1; /*, queues with this profile will work as flow control and NOT WRED */
        rdd_profile.high_priority_class.min_threshold = new_queue_cfg->high_class.min_threshold;
        rdd_profile.high_priority_class.max_threshold = new_queue_cfg->drop_threshold;
        rdd_profile.high_priority_class.max_drop_probability = RDPA_WRED_MAX_DROP_PROBABILITY;
        rdd_profile.low_priority_class.min_threshold = new_queue_cfg->low_class.min_threshold;
        rdd_profile.low_priority_class.max_threshold = new_queue_cfg->drop_threshold;
        rdd_profile.low_priority_class.max_drop_probability = RDPA_WRED_MAX_DROP_PROBABILITY;
    }
    else
    {
        rdd_profile.us_flow_control_mode = 0;
        rdd_profile.low_priority_class.min_threshold = new_queue_cfg->low_class.min_threshold;
        rdd_profile.low_priority_class.max_threshold = new_queue_cfg->low_class.max_threshold;
        rdd_profile.low_priority_class.max_drop_probability = new_queue_cfg->low_class.max_drop_probability ?
            new_queue_cfg->low_class.max_drop_probability : RDPA_WRED_MAX_DROP_PROBABILITY;

        rdd_profile.high_priority_class.min_threshold = new_queue_cfg->high_class.min_threshold;
        rdd_profile.high_priority_class.max_threshold = new_queue_cfg->high_class.max_threshold;

        rdd_profile.high_priority_class.max_drop_probability = new_queue_cfg->high_class.max_drop_probability ?
            new_queue_cfg->high_class.max_drop_probability : RDPA_WRED_MAX_DROP_PROBABILITY;
    }

    /* Configure in QM */
    _rdpa_wred_profile_cfg(new_profile_index, &rdd_profile);

    wred_profile[new_profile_index].drop_threshold = new_queue_cfg->drop_threshold;
    wred_profile[new_profile_index].high_class.min_threshold = new_queue_cfg->high_class.min_threshold;
    wred_profile[new_profile_index].high_class.max_threshold = new_queue_cfg->high_class.max_threshold;
    wred_profile[new_profile_index].high_class.max_drop_probability = new_queue_cfg->high_class.max_drop_probability;
    wred_profile[new_profile_index].low_class.min_threshold = new_queue_cfg->low_class.min_threshold;
    wred_profile[new_profile_index].low_class.max_threshold = new_queue_cfg->low_class.max_threshold;
    wred_profile[new_profile_index].low_class.max_drop_probability = new_queue_cfg->low_class.max_drop_probability;
    wred_profile[new_profile_index].attached_q_num++;

    *profile = new_profile_index;

    /*
    BDMF_TRACE_DBG_OBJ(mo, "Set queue to new profile dir %s index %d."
        "low threshold min %d low threshold max %d low max drop prob %d "
        "high threshold min %d high threshold max %d high max drop prob %d "
        "drop threshold %d attached queues %d\n", dir ? "us" : "ds", (int)new_profile_index,
        wred_profile[new_profile_index].low_class.min_threshold,
        wred_profile[new_profile_index].low_class.max_threshold,
        wred_profile[new_profile_index].low_class.max_drop_probability,
        wred_profile[new_profile_index].high_class.min_threshold,
        wred_profile[new_profile_index].high_class.max_threshold,
        wred_profile[new_profile_index].high_class.max_drop_probability,
        wred_profile[new_profile_index].drop_threshold,
        wred_profile[new_profile_index].attached_q_num);
    */
    return 0;
}

bdmf_boolean _rdpa_rdd_tx_queue_drop_alg_is_aqm(rdpa_tm_drop_alg drop_alg)
{
    if (drop_alg == rdpa_tm_drop_alg_codel ||
        drop_alg == rdpa_tm_drop_alg_pi2   ||
        drop_alg == rdpa_tm_drop_alg_dualq_laqm)
    {
        /* AQM */
        return 1;
    }
    return 0;
}

static tm_queue_aqm_type _rdpa_get_rdp_aqm_type(rdpa_tm_drop_alg drop_alg, bdmf_boolean is_l4s_pair)
{
    tm_queue_aqm_type rdp_aqm_type;

    if (drop_alg == rdpa_tm_drop_alg_pi2)
        rdp_aqm_type = is_l4s_pair ? TM_QUEUE_AQM_TYPE_PI2_CLASSIC : TM_QUEUE_AQM_TYPE_PI2;
    else if (drop_alg == rdpa_tm_drop_alg_dualq_laqm)
        rdp_aqm_type = TM_QUEUE_AQM_TYPE_L4S;
    else
        rdp_aqm_type = TM_QUEUE_AQM_TYPE_NONE;

    /* bdmf_session_print(NULL, "_rdpa_get_rdp_aqm_type: drop_alg = %2d --> rdp_aqm_type = %2d\n", drop_alg, rdp_aqm_type); */
    return rdp_aqm_type;
}

void rdpa_rdd_tm_queue_profile_free_by_index(bdmf_index profile_index)
{
    if (wred_profile[profile_index].attached_q_num <= 1)
    {
        /*bdmf_session_print(NULL, "queue-delete - profile index %ld is now free\n", profile_index);*/
        wred_profile[profile_index].attached_q_num = 0;
        wred_profile[profile_index].drop_threshold = 0;
        wred_profile[profile_index].low_class.min_threshold = 0;
        wred_profile[profile_index].low_class.max_threshold = 0;
        wred_profile[profile_index].low_class.max_drop_probability = RDPA_WRED_MAX_DROP_PROBABILITY;
        wred_profile[profile_index].high_class.min_threshold = 0;
        wred_profile[profile_index].high_class.max_threshold = 0;
        wred_profile[profile_index].high_class.max_drop_probability = RDPA_WRED_MAX_DROP_PROBABILITY;
    }
    else
    {
        wred_profile[profile_index].attached_q_num--;
        /*bdmf_session_print(NULL, "queue-delete - remove queue attached to profile index %ld: attached_q_num=%d\n", profile_index, wred_profile[profile_index].attached_q_num);*/
    }
}

/* Search for live profile according to queue cfg values */
bdmf_index rdpa_get_active_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg)
{
    bdmf_index i;

    for (i = 0; i < QM_WRED_PROFILE__NUM_OF; i++)
    {
        if ((wred_profile[i].attached_q_num &&
            wred_profile[i].low_class.min_threshold == queue_cfg->low_class.min_threshold &&
            wred_profile[i].low_class.max_threshold == queue_cfg->low_class.max_threshold &&
            wred_profile[i].low_class.max_drop_probability == queue_cfg->low_class.max_drop_probability &&
            wred_profile[i].high_class.min_threshold == queue_cfg->high_class.min_threshold &&
            wred_profile[i].high_class.max_threshold == queue_cfg->high_class.max_threshold &&
            wred_profile[i].high_class.max_drop_probability == queue_cfg->high_class.max_drop_probability) ||
            ((queue_cfg->drop_alg == rdpa_tm_drop_alg_dt || _rdpa_rdd_tx_queue_drop_alg_is_aqm(queue_cfg->drop_alg)) &&
             wred_profile[i].attached_q_num &&
             wred_profile[i].low_class.max_drop_probability == queue_cfg->low_class.max_drop_probability &&
             wred_profile[i].high_class.max_drop_probability == queue_cfg->high_class.max_drop_probability &&
             wred_profile[i].high_class.min_threshold == queue_cfg->drop_threshold &&
             wred_profile[i].high_class.max_threshold == queue_cfg->drop_threshold &&
             wred_profile[i].low_class.min_threshold == queue_cfg->drop_threshold &&
             wred_profile[i].low_class.max_threshold == queue_cfg->drop_threshold))
        {
            return i;
        }
    }
    return BDMF_INDEX_UNASSIGNED;
}

/* Search for available profile to use */
bdmf_index rdpa_get_available_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg)
{
    bdmf_index i;

    for (i = 0; i < QM_WRED_PROFILE__NUM_OF; i++)
    {
        if (!wred_profile[i].attached_q_num)
            return i;
    }
    return BDMF_INDEX_UNASSIGNED;
}

bdmf_error_t rdpa_egress_tm_custom_wred_alloc(rdpa_tm_queue_cfg_t *raw_cfg, uint8_t *profile_idx)
{
    rdd_queue_profile_id_t profile;
    bdmf_error_t rc;

    rc = rdpa_rdd_add_remove_tm_queue_profile_cfg(raw_cfg, BCMOS_FALSE, &profile);
    if (rc)
        return rc;

    *profile_idx = (uint8_t)profile;
    return BDMF_ERR_OK;
}

bdmf_error_t rdpa_get_active_mbr_profile_index(const rdpa_tm_queue_cfg_t *queue_cfg, int *mbr_profile_index)
{
    bdmf_index i;

    for (i = 1; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
         /* look for existing profile */
        if (mbr_profile[i].token_threshold == queue_cfg->reserved_packet_buffers)
        {
            *mbr_profile_index = i;
            return 0;
        }
    }

    return BDMF_ERR_INTERNAL;
}

bdmf_error_t rdpa_rdd_tm_queue_profile_free(const rdpa_tm_queue_cfg_t *queue_cfg)
{
    bdmf_index profile_index;

    profile_index = rdpa_get_active_profile_index(queue_cfg);
    if (profile_index == BDMF_INDEX_UNASSIGNED)
    {
      /*BDMF_TRACE_DBG_OBJ(mo, "Can't find profile\n"); */
      return BDMF_ERR_INTERNAL;
    }

    /* remove the profile */
    rdpa_rdd_tm_queue_profile_free_by_index(profile_index);

    /* BDMF_TRACE_DBG_OBJ(mo, "removed queue from profile dir %s index %d. " */
    /*     "remaining attached queues %d\n", dir ? "us" : "ds", (int)profile_index, */
    /*     wred_profile[profile_index].attached_q_num); */

    return 0;
}


static bdmf_error_t _rdpa_wred_profile_cfg(uint8_t profile_id, rdd_queue_profile_t *queue_profile)
{
    qm_wred_profile_cfg my_qm_wred_profile_cfg = {
        .flw_ctrl_en0 = queue_profile->us_flow_control_mode,
        .flw_ctrl_en1 = queue_profile->us_flow_control_mode,
        .min_thr0 = queue_profile->low_priority_class.min_threshold / WRED_THRESHOLD_RESOLUTION,
        .min_thr1 = queue_profile->high_priority_class.min_threshold / WRED_THRESHOLD_RESOLUTION,
        .max_thr0 = queue_profile->low_priority_class.max_threshold / WRED_THRESHOLD_RESOLUTION,
        .max_thr1 = queue_profile->high_priority_class.max_threshold / WRED_THRESHOLD_RESOLUTION,
    };
    bdmf_error_t err;

    /* Configure QM WRED profile */
    _rdpa_rdd_wred_calc_slope(queue_profile->low_priority_class.min_threshold, queue_profile->low_priority_class.max_threshold,
        queue_profile->low_priority_class.max_drop_probability, &my_qm_wred_profile_cfg.slope_mantissa0, &my_qm_wred_profile_cfg.slope_exp0);
    _rdpa_rdd_wred_calc_slope(queue_profile->high_priority_class.min_threshold, queue_profile->high_priority_class.max_threshold,
        queue_profile->high_priority_class.max_drop_probability, &my_qm_wred_profile_cfg.slope_mantissa1, &my_qm_wred_profile_cfg.slope_exp1);

    err = ag_drv_qm_wred_profile_cfg_set(profile_id, &my_qm_wred_profile_cfg);

    return err;
}


/* Full scale of QM drop_probability[7:0], i.e. 100% drop probability */
#define QM_WRED_DROP_PROBABILITY_SCALE 256U
/* Largest shift of QM_WRED_DROP_PROBABILITY_SCALE that still fits in 32 bits */
#define QM_WRED_SLOPE_MAX_SHIFT 23

/* Convert thresholds to slope and mantissa
 *
 * drop_probability[7:0] =
 *   (mantissa[7:0] * (queue_occupancy[29:0] - min_threshold[23:0]*64)) >> exponent[4:0]
 *
 *   max_drop_probability is in percent (1..RDPA_WRED_MAX_DROP_PROBABILITY), while the HW
 *   drop_probability full scale is QM_WRED_DROP_PROBABILITY_SCALE. Let
 *   delta = (max_threshold - min_threshold) * RDPA_WRED_MAX_DROP_PROBABILITY / max_drop_probability
 *
 *   Calculation -
 *   (1) exponent set to max integer smaller than log2(delta)
 *   (2) mantissa = QM_WRED_DROP_PROBABILITY_SCALE * 2^exponent / delta
 *   so drop_probability reaches max_drop_probability percent of full scale at max_threshold.
 */
static void _rdpa_rdd_wred_calc_slope(uint32_t min_threshold, uint32_t max_threshold,
    uint32_t max_drop_probability, uint8_t *mantissa, uint8_t *exponent)
{
    uint32_t i, shift, m, delta;

    if (max_drop_probability == 0)
        max_drop_probability = RDPA_WRED_MAX_DROP_PROBABILITY;

    delta = (max_threshold - min_threshold) * RDPA_WRED_MAX_DROP_PROBABILITY / max_drop_probability;

    if (delta < 2)
    {
        *mantissa = *exponent = 0;
        return;
    }

    for (i = 0; (1 << (i + 1)) < delta; i++)
        ;

    /* Keep QM_WRED_DROP_PROBABILITY_SCALE << i in 32 bits, delta >= 2^23 here so precision loss is negligible */
    shift = (i > QM_WRED_SLOPE_MAX_SHIFT) ? (i - QM_WRED_SLOPE_MAX_SHIFT) : 0;
    m = (QM_WRED_DROP_PROBABILITY_SCALE << (i - shift)) / (delta >> shift);

    *exponent = i;
    *mantissa = (m > 0xff) ? 0xff : m;
}

bdmf_boolean egress_tm_is_coupled_q(bcmolt_vport_id_e vport_id, uint16_t local_qm_q_idx)
{
    rdd_aqm_type aqm_type = tm_global_get_queue_aqm_type(vport_id, local_qm_q_idx);
    return (aqm_type == AQM_TYPE_PI2_CLASSIC ? 1 : 0);
}
