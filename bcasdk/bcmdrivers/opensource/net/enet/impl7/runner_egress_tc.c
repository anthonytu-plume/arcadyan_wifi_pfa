/*
   <:copyright-BRCM:2015:DUAL/GPL:standard

      Copyright (c) 2015 Broadcom 
      All Rights Reserved

   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:

      As a special exception, the copyright holders of this software give
      you permission to link this software with independent modules, and
      to copy and distribute the resulting executable under terms of your
      choice, provided that you also meet, for each linked independent
      module, the terms and conditions of the license of that module.
      An independent module is a module which is not derived from this
      software.  The special exception does not apply to any modifications
      of the software.

   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.

   :>
 */

/*
 *  Created on: Apr/2024
 *      Author: stefan.chulski@broadcom.com
 */ 

/* Portions of this code may have been modified by generative ai. */

#include "port.h"
#include "runner.h"
#include "runner_common.h"
#include <rdpa_api.h>
#include "enet_dbg.h"
#include "runner_egress_tc.h"
#include <bp3_license.h>
#include <linux/math64.h>
#include <linux/version.h>
#include <bcm_tc.h>

#if defined(ENET_EPON)
#include <rdpa_epon.h>
#include "rdpa_ag_epon.h"
#endif

#define EGRESS_TM_100GBIT 100000000000

static int port_runner_validate_egress_tm(egress_tm_node *node, egress_tm_node **ets_node, egress_tm_node **rl_node,
                                          const char *port_name);
static int runner_tc_modify_egress_tm(enetx_port_t *self, bdmf_object_handle port_obj, bdmf_object_handle sched,
                                      const char *port_name, egress_tm_node *node);
static int tc_rdpa_egress_tm_subsidiary(bdmf_object_handle tm_obj, egress_tm_node *child, const char *port_name, bool has_queues);

#define EGRESS_TM_PON_NAME(type) (type) == PORT_TYPE_RUNNER_GPON ? "TCONT" : "LLID"


#if defined(ENET_EPON)
rdpa_epon_mode runner_tc_get_epon_mode(void)
{
    rdpa_epon_mode epon_mode = rdpa_epon_none;
    bdmf_object_handle system_obj = NULL;

    if (!rdpa_epon_get(&system_obj))
    {
        rdpa_epon_mode_get(system_obj, &epon_mode);
        bdmf_put(system_obj);
    }

    return epon_mode;
}
#endif

#if !defined(RDPA_XRDP_US_DS_AGNOSTIC)
static bool runner_tc_is_static_ctc_mode(port_type_t devType, bdmf_boolean is_lan)
{
#if defined(ENET_EPON)
    rdpa_epon_mode epon_mode = runner_tc_get_epon_mode();

    if (((devType == PORT_TYPE_RUNNER_EPON) ||
       (devType == PORT_TYPE_RUNNER_PORT && !is_lan)) &&
       ((epon_mode == rdpa_epon_ctc) || (epon_mode == rdpa_epon_cuc)))
    {
        return 1;
    }
#endif

    return 0;
}
#endif /* !RDPA_XRDP_US_DS_AGNOSTIC */

static struct egress_tm_sched_dict sched_dict[] = {
   {rdpa_tm_sched_sp},
   {rdpa_tm_sched_wrr},
   {rdpa_tm_sched_sp_wrr}
};

static struct qid_list_entry *port_runner_find_in_list(struct list_head *qid_list, int key)
{
    struct qid_list_entry *entry;

    list_for_each_entry(entry, qid_list, list) {
        if (entry->key == key)
            return entry;
    }
    return NULL;
}

static int port_runner_insert_into_list(struct list_head *qid_list, int key, bool print_error)
{
    struct qid_list_entry *new_entry;

    if (port_runner_find_in_list(qid_list, key)) {
        if (print_error)
            egress_tm_err("Key %d already in list", key);
        return -EINVAL;
    }

    new_entry = kmalloc(sizeof(*new_entry), GFP_KERNEL);
    if (!new_entry)
        return -ENOMEM;

    new_entry->key = key;
    list_add(&new_entry->list, qid_list);

    return 0;
}

static void port_runner_cleanup_list(struct list_head *qid_list)
{
    struct qid_list_entry *entry, *tmp;

    list_for_each_entry_safe(entry, tmp, qid_list, list) {
        list_del(&entry->list);
        kfree(entry);
    }
}

static egress_tm_node *port_runner_htb2ets(egress_tm_node *node, const char *port_name)
{
    if (!node || node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single HTB class supported", port_name);
        return NULL;
    }

    node = list_first_entry(&node->childs, egress_tm_node, my_list);
    if (!node || node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single HTB class child supported", port_name);
        return NULL;
    }

    node = list_first_entry(&node->childs, egress_tm_node, my_list);
    if (!node)
        return NULL;

    if (node->type != EGRESS_TM_ETS_PARENT)
    {
        return NULL;
    }

    return node;
}

static unsigned int port_runner_nex_power_of_two(unsigned int n)
{
    unsigned int power = 1;

    if (n == 1)
        return 2;

    if ((n & (n - 1)) == 0) {
        return n;
    }

    while (power < n)
    {
        power <<= 1;
    }

    return power;
}

static int port_runner_validate_wred(egress_tm_node *queue, egress_tm_node *node)
{
    if (node->red.high_class.max > queue->queue.size)
    {
        egress_tm_err("high_class.max(%d) > size(%d)", node->red.high_class.max, queue->queue.size);
        return -EINVAL;
    }

    if (node->red.high_class.min > queue->queue.size)
    {
        egress_tm_err("high_class.min(%d) > size(%d)", node->red.high_class.min, queue->queue.size);
        return -EINVAL;
    }

    if (node->red.low_class.max > queue->queue.size)
    {
        egress_tm_err("low_class.max(%d) > size(%d)", node->red.low_class.max, queue->queue.size);
        return -EINVAL;
    }

    if (node->red.low_class.min > queue->queue.size)
    {
        egress_tm_err("low_class.min(%d) > size(%d)", node->red.low_class.min, queue->queue.size);
        return -EINVAL;
    }

    if (node->red.low_class.max > node->red.high_class.max)
    {
        egress_tm_err("low_class.max(%d) > high_class.max(%d)", node->red.low_class.max, node->red.high_class.max);
        return -EINVAL;
    }

    return 0; 
}

static int port_runner_validate_ets(egress_tm_node *parent_ets, struct list_head *qid_list, const char *port_name, bool subsidiariy_tm, bool subsidiariy_queue)
{
    struct list_head piomap_list;
    bool apply_priomap = true;
    egress_tm_node *child;
    bool subsidiaries = false;
#ifndef TM_C_CODE
    bool has_best_effort = false;
    bool has_queues = false;
#endif

    if (subsidiariy_queue)
        apply_priomap = false;

    if (!parent_ets)
    {
        egress_tm_err("Port=%s NULL ETS node", port_name);
        return -EINVAL;
    }

    if (parent_ets->ets.level > 2)
    {
        egress_tm_err("Port=%s: Only two level queues supported", port_name);
        return -EINVAL;
    }
    else if (parent_ets->ets.level == 1)
    {
        if (subsidiariy_tm && bcm_license_check(BP3_FEATURE_SERVICE_QUEUE) <= 0) {
            egress_tm_err("Port=%s: there is no valid license for secondary level queues", port_name);
            return -EINVAL; 
        }

        if (parent_ets->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
        {
            egress_tm_err("Port=%s: SP_WRR mode not supported on secondary Egress TM", port_name);
            return -EINVAL;           
        }

        if (parent_ets->ets.num_queues > 4)
        {
            egress_tm_err("Port=%s: up to 4 queues supported on secondary Egress TM", port_name);
            return -EINVAL;           
        }
    }

    if (parent_ets->ets.tm_sched_mode == EGRESS_TM_WRR)
    {
        list_for_each_entry_reverse(child, &parent_ets->childs, my_list)
        {
            if (child->queue.weights < RDPA_MIN_WEIGHT || child->queue.weights > RDPA_MAX_WEIGHT)
            {
                egress_tm_err("Port=%s qid=%d illegal weight=%d", port_name, child->queue.qid, child->queue.weights);
                return -EINVAL;
            }
        }
    }
    else if (parent_ets->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
    {
        if (!parent_ets->ets.num_sp_queues)
        {
            egress_tm_err("Port=%s Illegal number of sp queues, should be at least one SP queue in SP_WRR mode", port_name);
            return -EINVAL;
        }

        list_for_each_entry_reverse(child, &parent_ets->childs, my_list)
        {
            if (child->queue.weights > RDPA_MAX_WEIGHT)
            {
                egress_tm_err("Port=%s qid=%d illegal weight=%d", port_name, child->queue.qid, child->queue.weights);
                return -EINVAL;
            }
            if (apply_priomap && child->queue.weights && (child->queue.priomap < parent_ets->ets.num_sp_queues))
            {
                apply_priomap = false;
                if (child->queue.priomap == child->queue.priority)
                {
                    egress_tm_info("Port=%s qid=%d: WRR priority is less than SP priority use default mapping", port_name, child->queue.qid);
                }
            }  
        }
    }
    else if (parent_ets->ets.tm_sched_mode != EGRESS_TM_SP)
    {
        egress_tm_err("Port=%s Illegal scheduler mode", port_name);
        return -EINVAL;
    }

    INIT_LIST_HEAD(&piomap_list);
    /* Check if secondary Egress TM exist and valid */
    list_for_each_entry_reverse(child, &parent_ets->childs, my_list)
    {
        egress_tm_node *node, *rl_node, *ets_node;

        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL)
            subsidiaries = true;
#ifndef TM_C_CODE
        else
            has_queues = true;

        if (child->queue.best_effort)
            has_best_effort = true;
#endif

        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
            apply_priomap = false;

        if (child->queue.priomap >= RDPA_MAX_EGRESS_QUEUES)
        {
            apply_priomap = false;
            egress_tm_info("Port=%s: priomap=%d larger than supported use default mapping", port_name, child->queue.priomap);           
        }

        if (apply_priomap && port_runner_insert_into_list(&piomap_list, child->queue.priomap, false)) {
            apply_priomap = false;
            egress_tm_info("Port=%s: duplicate priomap=%d use default mapping", port_name, child->queue.priomap);
        }

        if (!child->num_of_childs)
        {
            if (port_runner_insert_into_list(qid_list, child->queue.qid, true)) {
                egress_tm_err("Port=%s: duplicate qid=%d", port_name, child->queue.qid);
                return -EINVAL;
            }
            continue;
        }

        node = list_first_entry(&child->childs, egress_tm_node, my_list);
        /* Drop algo is last level, skip */
        if (EGRESS_IS_DROP_ALGO(node->type))
        {
            if (node->type == EGRESS_TM_GRED && port_runner_validate_wred(child, node))
            {
                egress_tm_err("Port=%s: qid=%d WRED validation failed", port_name, child->queue.qid);
                return -EINVAL;
            }

            if (port_runner_insert_into_list(qid_list, child->queue.qid, true)) {
                egress_tm_err("Port=%s: duplicate qid=%d", port_name, child->queue.qid);
                return -EINVAL;
            }
            continue;
        }
        else if (node->type == EGRESS_TM_ETS_PARENT)
        {
            ets_node = node;
        }
        else if (node->type == EGRESS_TM_HTB_PARENT)
        {
            if (subsidiariy_queue)
            {
                egress_tm_err("Port=%s qid=%d: HTB cannot be configured under subsidiariy queue ETS", port_name, child->queue.qid);
                return -EINVAL;
            }

            rl_node = list_first_entry(&node->childs, egress_tm_node, my_list);
            ets_node = port_runner_htb2ets(node, port_name);
            if (!ets_node)
            {
                if (port_runner_insert_into_list(qid_list, child->queue.qid, true)) {
                    egress_tm_err("Port=%s: duplicate qid=%d", port_name, child->queue.qid);
                    return -EINVAL;
                }
                continue; /* no secondary ETS, continue */
            }
        }
        else
        {
            egress_tm_err("Port %s: Wrong(%d) root node type", port_name, node->type);
            return -EINVAL;
        }

        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            if ((ets_node->ets.tm_sched_mode == EGRESS_TM_SP_WRR) && (parent_ets->ets.num_sp_queues != (ets_node->ets.num_sp_queues + child->queue.qid))) {
                egress_tm_err("Port %s qid=%d: ETS subsidiary SP_WRR queue configured in wrong SP/WRR order", port_name, child->queue.qid);
                return -EINVAL;                
            }

            if ((ets_node->ets.tm_sched_mode == EGRESS_TM_SP) && (parent_ets->ets.num_sp_queues < (ets_node->ets.num_queues + child->queue.qid))) {
                egress_tm_err("Port %s qid=%d: ETS subsidiary SP queue configured after WRR queue", port_name, child->queue.qid);
                return -EINVAL;                
            }

            if ((ets_node->ets.tm_sched_mode == EGRESS_TM_WRR) && (parent_ets->ets.num_sp_queues > child->queue.qid)) {
                egress_tm_err("Port %s qid=%d: ETS subsidiary WRR queue configured befor SP queue", port_name, child->queue.qid);
                return -EINVAL;                
            }
        }

        if (port_runner_validate_ets(ets_node, qid_list, port_name, subsidiaries, child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE))
            return -EINVAL;
    }

    if (apply_priomap)
    {
        /* Apply priomap config */
        list_for_each_entry_reverse(child, &parent_ets->childs, my_list)
        {
            child->queue.priority = child->queue.priomap;
        }
    }

#ifndef TM_C_CODE
    if (subsidiaries && has_queues && !has_best_effort)
    {
        egress_tm_err("Port=%s: GEN4 doesn't support both subsidiary TM's and queues in primary TM if has_best_effort is not set", port_name);
        return -EINVAL;        
    }
    /* Set 16 queues to configure complex TM if has_best_effort(DPI) is set */
    if (has_best_effort)
        parent_ets->ets.num_queues = 16;      
#endif

    if (parent_ets->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
    {
        unsigned int wrr_index_offset, new_num_sp_queues;

        if (parent_ets->ets.num_sp_queues == rdpa_tm_num_sp_elem_2 || parent_ets->ets.num_sp_queues == rdpa_tm_num_sp_elem_4 || parent_ets->ets.num_sp_queues == rdpa_tm_num_sp_elem_8 ||
            parent_ets->ets.num_sp_queues == rdpa_tm_num_sp_elem_16)
        {
            return 0;
        }

        new_num_sp_queues = port_runner_nex_power_of_two(parent_ets->ets.num_sp_queues);
        if (new_num_sp_queues > rdpa_tm_num_sp_elem_16)
        {
            egress_tm_err("Port=%s: doesn't support %d SP queues in SP_WRR mode", port_name, parent_ets->ets.num_sp_queues);
            return -EINVAL;
        }

        wrr_index_offset = new_num_sp_queues - parent_ets->ets.num_sp_queues;
        parent_ets->ets.num_sp_queues = new_num_sp_queues;

        list_for_each_entry_reverse(child, &parent_ets->childs, my_list)
        {
            if (child->queue.weights)
                child->queue.priority += wrr_index_offset;
        }
        parent_ets->ets.num_queues += wrr_index_offset;
    }

    return 0;
}

static void port_runner_ets2childs(egress_tm_node *node, egress_tm_node **rl_node, egress_tm_node **drop_node, const char *port_name)
{
    *rl_node = NULL;
    *drop_node = NULL;

    if (!node || node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single ets child supported", port_name);
        return;
    }

    if (!node->num_of_childs)
        return;

    node = list_first_entry(&node->childs, egress_tm_node, my_list);
    if (node->type != EGRESS_TM_HTB_PARENT)
    {
        if (EGRESS_IS_DROP_ALGO(node->type)) {
            *drop_node = node;
            return;
        }
        else if (node->type != EGRESS_TM_HTB_PARENT)
        {
#ifdef TM_C_CODE
            egress_tm_err("Port %s: only HTB/RED supported as ETS childs", port_name);
#endif
            return;
        }
    }

    if (node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single HTB class supported", port_name);
        return;
    }

    node = list_first_entry(&node->childs, egress_tm_node, my_list);
    *rl_node = node;

    if (!node->num_of_childs)
        return;

    if (node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single HTB class child supported", port_name);
        return;
    }

    node = list_first_entry(&node->childs, egress_tm_node, my_list);
    if (EGRESS_IS_DROP_ALGO(node->type))
        *drop_node = node;
}

static int port_runner_validate_egress_tm(egress_tm_node *node, egress_tm_node **ets_node, egress_tm_node **rl_node,
                                          const char *port_name)
{
    struct list_head qid_list;
    int rc;
 
    if (!node)
    {
        egress_tm_err("Port %s: Egress TM node not set", port_name);
        return -EINVAL;
    }

    INIT_LIST_HEAD(&qid_list);
    if (node->type == EGRESS_TM_ETS_PARENT)
    {
        *ets_node = node;
        rc = port_runner_validate_ets(node, &qid_list, port_name, false, false);
    }
    else if (node->type == EGRESS_TM_HTB_PARENT)
    {
        *ets_node = port_runner_htb2ets(node, port_name);
        *rl_node = list_first_entry(&node->childs, egress_tm_node, my_list);
        rc = port_runner_validate_ets(*ets_node, &qid_list, port_name, false, false);
    }
    else
    {
        egress_tm_err("Port %s: Wrong(%d) root node type", port_name, node->type);
        return -EINVAL;
    }

    port_runner_cleanup_list(&qid_list);
    return rc;
}

static int port_runner_validate_modify_egress_tm(bdmf_object_handle sched, egress_tm_node *ets_node, egress_tm_node *rl_node,
                                          const char *port_name)
{
    rdpa_tm_sched_mode tm_mode;
    rdpa_tm_num_sp_elem num_sp_queues;
    uint8_t num_queues;

    if (rl_node)
    {
        rdpa_tm_rl_rate_mode rl_mode;

        if (rl_node->state == EGRESS_NODE_NEW)
        {
            egress_tm_err("TM new RL configuration not supported for modify");
            egress_tm_err("For LAN port execute init first, for TCONT recreate TCONT node");
            return -EINVAL;
        }

        if (rdpa_egress_tm_rl_rate_mode_get(sched, &rl_mode)) {
            egress_tm_err("Failed to get TM rl rate mode");
            return -EINVAL;
        }
    }
    else
    {
        bdmf_object_handle rate_limit_obj = NULL;

        /* check if we already have rate limit object */
        rdpa_egress_tm_rate_limit_get(sched, &rate_limit_obj);
        if (rate_limit_obj)
        {
            egress_tm_err("TM mode has RL, it was removed from config, consider re-init TM");
            return -EINVAL;            
        }
    }

    if (rdpa_egress_tm_mode_get(sched, &tm_mode)) {
        egress_tm_err("Failed to get TM mode");
        return -EINVAL;
    }

    /* FIXME after Firmware API changed */
    if (sched_dict[ets_node->ets.tm_sched_mode].mode != tm_mode)
    {
        egress_tm_err("Change TM mode in modify not supported, consider re-init TM");
        return -EINVAL;       
    }

    if (rdpa_egress_tm_num_queues_get(sched, &num_queues))  {
        egress_tm_err("Failed to get TM num_queues");
        return -EINVAL;
    }

    if (ets_node->ets.num_queues != num_queues)
    {
        egress_tm_err("Num of queues change not supported conf(%d)/req(%d), consider re-init TM", num_queues, ets_node->ets.num_queues);
        return -EINVAL;       
    }

    if (ets_node->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
    {
        if (rdpa_egress_tm_num_sp_elements_get(sched, &num_sp_queues)) {
            egress_tm_err("Failed to get TM num_sp_elements");
            return -EINVAL;
        }

        if (ets_node->ets.num_sp_queues != num_sp_queues)
        {
            egress_tm_err("Num of SP queues change not supported, consider re-init TM");
            return -EINVAL;
        }
    }

    return 0;
}

static int port_runner_rl_config(bdmf_object_handle sched, egress_tm_node *rl_node, bdmf_object_handle rate_limit_obj)
{
    rdpa_rl_cfg_t rl_cfg = {0};

    rl_cfg.burst_size = rl_node->htb.burst_size;

    if (BYTES_TO_BITS(rl_node->htb.ceil) >= EGRESS_TM_100GBIT)
    {
        rl_cfg.af_rate = BYTES_TO_BITS(rl_node->htb.rate);
    }
    else
    {
        rl_cfg.af_rate = max(BYTES_TO_BITS(rl_node->htb.ceil), BYTES_TO_BITS(rl_node->htb.rate));
    }

    /* If Rate Limit is above 100Gbit skip rate limit configuration */
    if (rl_cfg.af_rate >= EGRESS_TM_100GBIT)
    {
        if (rate_limit_obj)
            bdmf_destroy(rate_limit_obj);
        rate_limit_obj = NULL;
        rl_node->htb.index = -1;
        goto out;
    }

    if (rate_limit_obj == NULL)
    {
        /* need to create new rate limit object */
        bdmf_mattr_handle mattr = NULL;
        int ret;

        mattr = bdmf_mattr_alloc(rdpa_rate_limit_drv());
        if (!mattr)
        {
            egress_tm_err("bdmf_mattr_alloc failed");
            return -ENOMEM;
        }
  
        ret = bdmf_new_and_set(rdpa_rate_limit_drv(), NULL, mattr, &rate_limit_obj);
        rdpa_rate_limit_index_get(rate_limit_obj, &rl_node->htb.index);
        bdmf_mattr_free(mattr);
        if (ret)
        {
            if (rate_limit_obj)
                bdmf_destroy(rate_limit_obj);
            egress_tm_err("bdmf_new_and_set failed to create rate limit obj, ret[%d]", ret);
            return -EINVAL;
        }
    }

    /* here we have for sure rate limit object */
    rdpa_rate_limit_cfg_set(rate_limit_obj, &rl_cfg);
out:
    return rdpa_egress_tm_rate_limit_set(sched, rate_limit_obj);
}

static int port_runner_egress_tm_rl_set(bdmf_object_handle tm_get_attr, bdmf_object_handle tm_set_attr,
                                        egress_tm_node *rl_node, egress_tm_node *ets_node)
{
    bdmf_object_handle rate_limit_obj = NULL;

    /* check if we already have rate limit object */
    if (tm_get_attr)
        if (rdpa_egress_tm_rate_limit_get(tm_get_attr, &rate_limit_obj))
            rate_limit_obj = NULL;
    if (!rl_node)
    {
        rdpa_egress_tm_rl_rate_mode_set(tm_set_attr, rdpa_tm_rl_single_rate);
        ets_node->ets.rl_type = EGRESS_TM_RL_SINGLE_RATE;
        if (rate_limit_obj)
            bdmf_destroy(rate_limit_obj);
        return 0;
    }

    if ((rl_node->htb.ceil - rl_node->htb.rate))
    {
        rdpa_egress_tm_rl_rate_mode_set(tm_set_attr, rdpa_tm_rl_dual_rate);
        ets_node->ets.rl_type = EGRESS_TM_RL_DUAL_RATE;
    }
    else
    {
        rdpa_egress_tm_rl_rate_mode_set(tm_set_attr, rdpa_tm_rl_single_rate);
        ets_node->ets.rl_type = EGRESS_TM_RL_SINGLE_RATE;
    }
    return port_runner_rl_config(tm_set_attr, rl_node, rate_limit_obj);
}

static int port_runner_egress_tm_rl_modify(bdmf_object_handle sched, egress_tm_node *rl_node)
{
    bdmf_object_handle rate_limit_obj = NULL;

    if (!rl_node)
        return 0;

    /* if RL in changed state, set already exist */
    if (rl_node->state == EGRESS_NODE_CHANGED && !rdpa_egress_tm_rate_limit_get(sched, &rate_limit_obj)) {
        return port_runner_rl_config(sched, rl_node, rate_limit_obj);
    }

    return 0;
}

static bool tc_rdpa_egress_queue_changed(rdpa_tm_queue_cfg_t *queue_cfg, egress_tm_node *node, bool subsidiary_queue, const char *port_name)
{
    egress_tm_node *rl_node, *drop_node;

    /* New queue/changed queue parameters */
    if (node->state != EGRESS_NODE_CONF)
        return true;

    port_runner_ets2childs(node, &rl_node, &drop_node, port_name);
    if (drop_node)
    {
        /* New queue Drop algo/changed queue Drop algo parameters */
        if (!(drop_node->state == EGRESS_NODE_CONF))
            return true;
    }
    else if (queue_cfg->drop_alg != rdpa_tm_drop_alg_dt)
    {
        /* queue Drop algo removed */
        return true;
    }

    /* Compare the values, not only the node states.
     *
     * A queue whose size, weight or buffer reservation changed while its state stayed
     * EGRESS_NODE_CONF was reported unchanged here, so
     * tc_rdpa_egress_tm_single_queues_modify() returned before programming RDPA and
     * the new value never left the driver's node. Only the create path writes a size
     * unconditionally, so a queue kept whatever it was created with: tmctl_setQueueSize()
     * was a no-op for any established queue of any device type, and a DPoE queue
     * ignored every bound userspace put on it.
     *
     * drop_threshold is only ours to compare when the queue is tail-drop. With a RED
     * or WRED node attached, port_runner_set_queue_cfg() derives the threshold from
     * that node's max rather than from queue.size, so comparing against queue.size
     * would report "changed" on every round; the drop node's own state is already
     * checked above. */
    if (!drop_node && queue_cfg->drop_threshold != node->queue.size)
        return true;

    if (queue_cfg->weight != node->queue.weights ||
        queue_cfg->reserved_packet_buffers != node->queue.reserved_packet_buffers)
        return true;

    if (subsidiary_queue)
        return false;

    if (rl_node)
    {
        /* New queue RL/changed queue RL parameters */
        if (!(rl_node->state == EGRESS_NODE_CONF))
            return true;
    }
    else if (queue_cfg->rl_cfg)
    {
        /* queue RL removed */
        return true;
    }

    return false;
}

static int tc_rdpa_egress_tm_set_rl_in_queues_cfg(rdpa_tm_queue_cfg_t *queue_cfg, egress_tm_node *rl_node, egress_tm_node *ets_node)
{
    bdmf_mattr_handle mattr = NULL;
    rdpa_rl_cfg_t rl_cfg = {0};
    int rc;

    /* Config queue Rate Limiter */
    if (rl_node)
    {
        if (queue_cfg->rl_cfg)
            bdmf_destroy(queue_cfg->rl_cfg);

        mattr = bdmf_mattr_alloc(rdpa_rate_limit_drv());
        if (!mattr)
            return -ENOMEM;

        rc = bdmf_new_and_set(rdpa_rate_limit_drv(), NULL, mattr,
                        &queue_cfg->rl_cfg);
        bdmf_mattr_free(mattr);
        if (rc)
            return -ENOMEM;

        rdpa_rate_limit_index_get(queue_cfg->rl_cfg, &rl_node->htb.index);
        rl_cfg.burst_size = rl_node->htb.burst_size;
        if (rl_node->htb.rate == 0) {
            if (ets_node->ets.rl_type == EGRESS_TM_RL_SINGLE_RATE)
                rl_cfg.af_rate = BYTES_TO_BITS(rl_node->htb.ceil);
            else
                rl_cfg.be_rate = BYTES_TO_BITS(rl_node->htb.ceil);
        } else {
            rl_cfg.af_rate = BYTES_TO_BITS(rl_node->htb.rate);
            rl_cfg.be_rate = BYTES_TO_BITS(rl_node->htb.ceil) - rl_cfg.af_rate;
        }
    
        rdpa_rate_limit_cfg_set(queue_cfg->rl_cfg, &rl_cfg);
    }

    return 0;
}

static int port_runner_set_queue_cfg(egress_tm_node *child, rdpa_tm_queue_cfg_t *queue_cfg, bool skip_rl, const char *port_name)
{
    egress_tm_node *rl_node, *drop_node, *ets_node;
    int rc;

    ets_node = child->parent;
    queue_cfg->weight = child->queue.weights;
    queue_cfg->drop_threshold = child->queue.size;
    queue_cfg->reserved_packet_buffers = child->queue.reserved_packet_buffers;
    queue_cfg->queue_id = child->queue.qid;
#ifndef TM_C_CODE
    queue_cfg->best_effort = child->queue.best_effort;
#endif

    port_runner_ets2childs(child, &rl_node, &drop_node, port_name);

#ifndef TM_C_CODE
    if (child->queue.best_effort)
        skip_rl = true;
#endif

    /* Config queue Rate Limiter */
    if (!(skip_rl) && (rc = tc_rdpa_egress_tm_set_rl_in_queues_cfg(queue_cfg, rl_node, ets_node)))
        return rc;

    /* Config queue Drop algorithm */
    if (!drop_node)
        goto drop_alg;
    
    if (drop_node->type == EGRESS_TM_RED)
    {
        queue_cfg->drop_alg = rdpa_tm_drop_alg_red;
        queue_cfg->low_class.min_threshold  = drop_node->red.low_class.min;
        queue_cfg->low_class.max_threshold  = drop_node->red.low_class.max;
        queue_cfg->high_class.min_threshold = drop_node->red.low_class.min;
        queue_cfg->high_class.max_threshold = drop_node->red.low_class.max;
        queue_cfg->drop_threshold = drop_node->red.low_class.max;
    }
    else if (drop_node->type == EGRESS_TM_GRED)
    {
        queue_cfg->drop_alg = rdpa_tm_drop_alg_wred;
        queue_cfg->low_class.min_threshold  = drop_node->red.low_class.min;
        queue_cfg->low_class.max_threshold  = drop_node->red.low_class.max;
        queue_cfg->low_class.max_drop_probability  = drop_node->red.low_class.drop_prob;
        queue_cfg->high_class.min_threshold = drop_node->red.high_class.min;
        queue_cfg->high_class.max_threshold = drop_node->red.high_class.max;
        queue_cfg->high_class.max_drop_probability  = drop_node->red.high_class.drop_prob;
    }
    else if (drop_node->type == EGRESS_TM_PIE || drop_node->type == EGRESS_TM_DUALQ_LAQM)
    {
        if (drop_node->type == EGRESS_TM_PIE)
            queue_cfg->drop_alg = rdpa_tm_drop_alg_pi2;
        else
            queue_cfg->drop_alg = rdpa_tm_drop_alg_dualq_laqm;
        queue_cfg->low_class.min_threshold  = 0;
        queue_cfg->low_class.max_threshold  = 0;
        queue_cfg->high_class.min_threshold = 0;
        queue_cfg->high_class.max_threshold = 0;
    }
    else
    {
        egress_tm_warn("Invalid drop algorithm, fallback to DT");
        goto drop_alg;
    }

    return 0;

drop_alg:
        queue_cfg->drop_alg = rdpa_tm_drop_alg_dt;
        queue_cfg->low_class.min_threshold  = 0;
        queue_cfg->low_class.max_threshold  = 0;
        queue_cfg->high_class.min_threshold = 0;
        queue_cfg->high_class.max_threshold = 0;
    return 0;
}

static void port_runner_egress_queue2_sub_rl_and_ets(egress_tm_node *queue, egress_tm_node **ets_node, egress_tm_node **rl_node, const char *port_name)
{
    egress_tm_node *child;

    /* if subsidiary queue exist, find ETS and RL nodes */
    child = list_first_entry(&queue->childs, egress_tm_node, my_list);
    if (child->type == EGRESS_TM_ETS_PARENT)
    {
        *ets_node = child;
    }
    else if (child->type == EGRESS_TM_HTB_PARENT)
    {
        *ets_node = port_runner_htb2ets(child, port_name);
        *rl_node = list_first_entry(&child->childs, egress_tm_node, my_list);
    }
}

static int tc_rdpa_egress_tm_queue_level_subsidiary(bdmf_object_handle tm_obj, egress_tm_node *node, const char *port_name)
{
    egress_tm_node *ets_node = NULL, *rl_node = NULL, *child;
    rdpa_tm_queue_cfg_t queue_cfg;
    bool firts_queue = true;
    bdmf_error_t rc;

    port_runner_egress_queue2_sub_rl_and_ets(node, &ets_node, &rl_node, port_name);
    list_for_each_entry_reverse(child, &ets_node->childs, my_list)
    {
        memset(&queue_cfg, 0, sizeof(rdpa_tm_queue_cfg_t));
        if ((rc = port_runner_set_queue_cfg(child, &queue_cfg, false, port_name)))
        {
            egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d",child->queue.priority, rc);
            return -EINVAL;
        }
        if (rl_node)
        {
            if (firts_queue)
            {
                tc_rdpa_egress_tm_set_rl_in_queues_cfg(&queue_cfg, rl_node, ets_node);
                firts_queue = false;
            }
            else
            {
                bdmf_object_handle rate_limit = NULL;

                rdpa_rate_limit_get(rl_node->htb.index, &rate_limit);
                queue_cfg.rl_cfg = rate_limit;
            }
        }

        if ((rc = rdpa_egress_tm_queue_cfg_set(tm_obj, child->queue.priority, &queue_cfg)))
        {
            egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", node->queue.priority, rc);
            return -EINVAL;
        }
    }
    return 0;
}

static int tc_rdpa_egress_tm_single_queues_modify(bdmf_object_handle tm_obj, egress_tm_node *node, bool subsidiary_queue, const char *port_name)
{  
    rdpa_tm_queue_cfg_t queue_cfg;
    int rc;

    if (!rdpa_egress_tm_queue_cfg_get(tm_obj, node->queue.priority, &queue_cfg))
    {
        if (!tc_rdpa_egress_queue_changed(&queue_cfg, node, subsidiary_queue, port_name))
            return 0;
    }
    else
    {
        memset(&queue_cfg, 0, sizeof(rdpa_tm_queue_cfg_t));
    }

    if ((rc = port_runner_set_queue_cfg(node, &queue_cfg, subsidiary_queue, port_name)))
    {
        egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", node->queue.qid, rc);
        return rc;
    }

    if ((rc = rdpa_egress_tm_queue_cfg_set(tm_obj, node->queue.priority, &queue_cfg)))
    {
        egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", node->queue.qid, rc);
    }

    return 0;
}

static int tc_rdpa_egress_tm_queues_modify(enetx_port_t *self, bdmf_object_handle tm_obj, egress_tm_node *node, const char *port_name)
{
    egress_tm_node *child;
    bdmf_error_t rc = 0;
    uint32_t queue_mappping = 0;
    uint8_t qid;
    bool has_queues = false;

    list_for_each_entry_reverse(child, &node->childs, my_list)
    {
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_NONE || child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            has_queues = true;
            break;
        }
#ifndef TM_C_CODE
        /* On non-TM_C platforms, best_effort queues are regular queues, not subsidiary TM */
        if (child->queue.best_effort && child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL)
        {
            has_queues = true;
            break;
        }
#endif
    }

    list_for_each_entry_reverse(child, &node->childs, my_list)
    {
        queue_mappping |= BIT(child->queue.priority);

        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL)
        {
            egress_tm_node *ets_node = NULL, *rl_node = NULL;
            bdmf_object_handle egress_tm = NULL;

            port_runner_egress_queue2_sub_rl_and_ets(child, &ets_node, &rl_node, port_name);
            /* GEN4 doesn't support subsidiary TM and queues in primary TM, so no need in delete */
#ifdef TM_C_CODE
            rdpa_egress_tm_queue_cfg_delete(tm_obj, child->queue.priority);
#endif
            if (ets_node && (ets_node->state != EGRESS_NODE_NEW) && !rdpa_egress_tm_subsidiary_get(tm_obj, child->queue.priority, &egress_tm))
            {
                bdmf_number conf_weight;

                rdpa_egress_tm_weight_get(egress_tm, &conf_weight);
                if (child->queue.weights != conf_weight)
                    rdpa_egress_tm_weight_set(egress_tm, child->queue.weights);

                runner_tc_modify_egress_tm(self, self->priv, egress_tm, port_name, list_first_entry(&child->childs, egress_tm_node, my_list));
            }
            else
            {
                egress_tm_err("Port %s subsidiary %d cannot be added in modify, run init first",
                              port_name, child->queue.priority);
                return -EINVAL;
            }
            continue;
        }
        else if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            egress_tm_node *ets_node = NULL, *rl_node = NULL;
            egress_tm_node *grandchild;

            if (child->state == EGRESS_NODE_NEW)
                tc_rdpa_egress_tm_queue_level_subsidiary(tm_obj, child, port_name);
            port_runner_egress_queue2_sub_rl_and_ets(child, &ets_node, &rl_node, port_name);
            list_for_each_entry_reverse(grandchild, &ets_node->childs, my_list)
            {
                queue_mappping |= BIT(grandchild->queue.priority);
                tc_rdpa_egress_tm_single_queues_modify(tm_obj, grandchild, true, port_name);
            }
            continue;
        }

        if (tc_rdpa_egress_tm_single_queues_modify(tm_obj, child, false, port_name))
            return -EINVAL;
    }

    for (qid = 0; qid < RDPA_MAX_EGRESS_QUEUES; qid++)
    {
        rdpa_tm_queue_cfg_t queue_cfg;

        if (queue_mappping & BIT(qid))
            continue;

        if (!rdpa_egress_tm_queue_cfg_get(tm_obj, qid, &queue_cfg) && (rc = rdpa_egress_tm_queue_cfg_delete(tm_obj, qid)))
        {
            egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", qid, rc);
        }
    }

    return rc;
}

static int tc_rdpa_egress_tm_queues_cfg_subsidiary(bdmf_object_handle tm_obj, void *queue_cfg_start, uint8_t num_queues)
{
    rdpa_tm_queue_cfg_t *queue_cfg;
    bdmf_error_t rc = 0;
    int qid;

    for (qid = 0; qid < num_queues; qid++)
    {
        queue_cfg = queue_cfg_start + sizeof(rdpa_tm_queue_cfg_t) * qid;
        if ((rc = rdpa_egress_tm_queue_cfg_set(tm_obj, qid, queue_cfg)))
        {
            egress_tm_err("Failed to configure RDPA egress tm queue %d queue_id %d. rc=%d", qid, queue_cfg->queue_id, rc);
            break;
        }
    }

    return rc;
}

static int tc_rdpa_egress_conf_tm_subsidiary(bdmf_object_handle owner, int weight, void *queue_cfg_start, bdmf_index idx,
                                             egress_tm_node *ets_node, egress_tm_node *rl_node, bool has_queues)
{
    rdpa_tm_service_queue_t service_queue;
    bdmf_object_handle egress_tm = NULL;
    bdmf_mattr_handle mattr;
    bdmf_error_t rc = 0;

    if (!rdpa_egress_tm_subsidiary_get(owner, idx, &egress_tm)) {
        if (ets_node->state != EGRESS_NODE_NEW)
        {
            return tc_rdpa_egress_tm_queues_cfg_subsidiary(egress_tm, queue_cfg_start, ets_node->ets.num_queues);
        }
        else
        {
            bdmf_destroy(egress_tm);
            egress_tm = NULL;           
        }
    }

    mattr = bdmf_mattr_alloc(rdpa_egress_tm_drv());
    if (!mattr)
    {
        egress_tm_err("bdmf_mattr_alloc failed");
        goto err;
    }

    /* create queues */
    /* set level */
    if ((rc = rdpa_egress_tm_level_set(mattr, RDPA_TM_SECONDARY_LEVEL)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_level_set rc=%d", rc);
        goto err_free_mattr;       
    }

    if (ets_node->ets.type == EGRESS_TM_TYPE_DUALQ_PI2)
    {
        if ((rc = rdpa_egress_tm_subsidiary_type_set(mattr, rdpa_subsidiary_l4s)))
        {
            egress_tm_err("Fail set rdpa_subsidiary_type rc=%d", rc);
            goto err_free_mattr;       
        }
    }

    if ((rc = rdpa_egress_tm_mode_set(mattr, sched_dict[ets_node->ets.tm_sched_mode].mode)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_mode_set rc=%d", rc);
        goto err_free_mattr;       
    }

    service_queue.enable = has_queues ? RDPA_TM_SECONDARY_SERVICE_QUEUE_ENABLE : 0;
    if ((rc = rdpa_egress_tm_service_queue_set(mattr, &service_queue)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_service_queue_set rc=%d", rc);
        goto err_free_mattr;       
    }

    if ((rc = rdpa_egress_tm_overall_rl_set(mattr, FALSE)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_overall_rl_set rc=%d", rc);
        goto err_free_mattr;       
    }

    if ((rc = rdpa_egress_tm_num_queues_set(mattr, ets_node->ets.num_queues)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_num_queues_set rc=%d", rc);
        goto err_free_mattr;       
    }

    if ((rc = rdpa_egress_tm_weight_set(mattr, weight)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_weight_set rc=%d", rc);
        goto err_free_mattr;       
    }        

#ifdef RDPA_TM_SECONDARY_SP_ELEMENTS
    if (ets_node->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
    {
        if ((rc = rdpa_egress_tm_num_sp_elements_set(mattr, ets_node->ets.num_sp_queues)))
        {
            egress_tm_err("Fail set rdpa_egress_tm_num_sp_elements_set rc=%d", rc);
            goto err_free_mattr;       
        }
    }
#endif
    if ((rc = rdpa_egress_tm_rl_rate_mode_set(mattr, rdpa_tm_rl_single_rate)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_rl_rate_mode_set rc=%d", rc);
        goto err_free_mattr;       
    }
    ets_node->ets.rl_type = EGRESS_TM_RL_SINGLE_RATE;


    if ((rc = bdmf_new_and_set(rdpa_egress_tm_drv(), owner, mattr, &egress_tm)))
    {
        egress_tm_err("Fail set bdmf_new_and_set rc=%d", rc);
        goto err_free_mattr;       
    }
    rdpa_egress_tm_index_get(egress_tm, &ets_node->ets.index);

    if ((rc = rdpa_egress_tm_subsidiary_set(owner, idx, egress_tm)))
    {
        egress_tm_err("Fail set rdpa_egress_tm_subsidiary_set rc=%d", rc);
        goto err_free_sched;       
    }
    if ((rc = tc_rdpa_egress_tm_queues_cfg_subsidiary(egress_tm, queue_cfg_start, ets_node->ets.num_queues)))
    {
        egress_tm_err("Fail set tc_rdpa_egress_tm_queues_cfg_subsidiary rc=%d", rc);
        goto err_detach_sub;       
    }

    if (rl_node)
    {
        if ((rc = port_runner_rl_config(egress_tm, rl_node, NULL)))
        {
            egress_tm_err("Failed to set Egress TM RL. rc=%d", rc);    
            goto err_detach_sub;       
        }
    }

    bdmf_mattr_free(mattr);
    return 0;

err_detach_sub:
    rdpa_egress_tm_subsidiary_set(owner, idx, NULL);
err_free_sched:
    bdmf_destroy(egress_tm);
err_free_mattr:
    bdmf_mattr_free(mattr);
err:
    return -EINVAL;
}

static int runner_prepare_egress_tm_queues_cfg(void *queue_cfg_start, egress_tm_node *node, const char *port_name)
{
    bdmf_error_t rc = 0;
    rdpa_tm_queue_cfg_t *queue_cfg;
    egress_tm_node *child;
    int num = 0;

    list_for_each_entry_reverse(child, &node->childs, my_list)
    {
#ifndef TM_C_CODE
        /* On non-TM_C platforms, if best_effort is set, treat as regular queue, not subsidiary */
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL && !child->queue.best_effort)
            continue;
#else
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL)
            continue;
#endif

        queue_cfg = queue_cfg_start + sizeof(rdpa_tm_queue_cfg_t) * num;
        queue_cfg->rl_cfg = 0;

        if ((rc = port_runner_set_queue_cfg(child, queue_cfg, false, port_name)))
        {
            egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", child->queue.priority, rc);
            return rc;
        }
        num++;
    }

    return 0;
}

static int tc_rdpa_egress_tm_prio_queues_cfg_single(bdmf_object_handle tm_obj, egress_tm_node *node, const char *port_name)
{
    rdpa_tm_queue_cfg_t queue_cfg;
    bdmf_error_t rc;

    memset(&queue_cfg, 0, sizeof(rdpa_tm_queue_cfg_t));
    if ((rc = port_runner_set_queue_cfg(node, &queue_cfg, false, port_name)))
    {
        egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d",node->queue.priority, rc);
        return -EINVAL;
    }

    if ((rc = rdpa_egress_tm_queue_cfg_set(tm_obj, node->queue.priority, &queue_cfg)))
    {
        egress_tm_err("Failed to configure RDPA egress tm queue %d. rc=%d", node->queue.priority, rc);
        return -EINVAL;
    }
    return 0;
}

static int tc_rdpa_egress_tm_prio_queues_cfg(bdmf_object_handle tm_obj, egress_tm_node *ets_node, const char *port_name)
{
    egress_tm_node *child;
    int rc = 0;

    list_for_each_entry_reverse(child, &ets_node->childs, my_list)
    {
#ifndef TM_C_CODE
        /* On non-TM_C platforms, if best_effort is set, treat as regular queue, not subsidiary */
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL && !child->queue.best_effort)
            continue;
#else
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL)
            continue;
#endif

        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            if ((rc = tc_rdpa_egress_tm_queue_level_subsidiary(tm_obj, child, port_name)))
                return rc;
            continue;
        }

        if ((rc = tc_rdpa_egress_tm_prio_queues_cfg_single(tm_obj, child, port_name)))
            return rc;
    }

    return 0;
}

static int tc_rdpa_egress_tm_subsidiary(bdmf_object_handle tm_obj, egress_tm_node *child, const char *port_name, bool has_queues)
{
    egress_tm_node *ets_node = NULL, *rl_node = NULL;
    bdmf_error_t rc = 0;
    void *queue_cfg = NULL;

    port_runner_egress_queue2_sub_rl_and_ets(child, &ets_node, &rl_node, port_name);
    if (!ets_node)
    {
        egress_tm_err("Port %s subsidiary %d ETS node not found", port_name, child->queue.qid);
        rc = -EINVAL;  
        goto exit;            
    }

    queue_cfg = kzalloc(ets_node->ets.num_queues * sizeof(rdpa_tm_queue_cfg_t), GFP_KERNEL);
    if (!queue_cfg)
    {
        egress_tm_err("No memory %d", ets_node->ets.num_queues);
        rc = -ENOMEM;
        goto exit;
    }

    if ((rc = runner_prepare_egress_tm_queues_cfg(queue_cfg, ets_node, port_name)))
    {
        egress_tm_err("Failed to prepare RDPA egress tm for port %s subsidiary %d. rc=%d", port_name, child->queue.qid, rc);
        goto exit;       
    }

    if ((rc = tc_rdpa_egress_conf_tm_subsidiary(tm_obj, child->queue.weights, queue_cfg, child->queue.priority, ets_node, rl_node, has_queues)))
    {
        egress_tm_err("Failed to configure RDPA egress tm for port %s subsidiary %d. rc=%d", port_name, child->queue.qid, rc);          
    }

exit:
    if (queue_cfg)
        kfree(queue_cfg);
    return rc;
}

static int tc_rdpa_egress_conf_tm_subsidiaries(bdmf_object_handle tm_obj, egress_tm_node *node, const char *port_name, bool has_queues)
{
    egress_tm_node *child;

    list_for_each_entry_reverse(child, &node->childs, my_list)
    {
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_NONE || child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
            continue;

        if (tc_rdpa_egress_tm_subsidiary(tm_obj, child, port_name, has_queues)) {
            egress_tm_err("Port %s failed configure subsidiary %d", port_name, child->queue.qid);
            return -EINVAL;
        }
    }

    return 0;
}

static void runner_tc_remove_rate_limiter(egress_tm_node *node, int ref_counter)
{
    bdmf_object_handle rate_limit_obj = NULL;
    int rc;

    if ((node->state == EGRESS_NODE_NEW) || (node->htb.index == -1))
        return;

    rc = rdpa_rate_limit_get(node->htb.index, &rate_limit_obj);
    if (rc)
    {
        egress_tm_err("Failed to remove rate limiter %lld. rc=%d", node->htb.index, rc);
        return;
    }
    if (rate_limit_obj)
    {
        while (ref_counter--)
            bdmf_put(rate_limit_obj);
        bdmf_destroy(rate_limit_obj);
        node->htb.index = -1;
    }
}

static void runner_tc_clean_up_ratelimiters(egress_tm_node *ets_node, egress_tm_node *rl_node)
{
    egress_tm_node *queue;

    if (rl_node)
        runner_tc_remove_rate_limiter(rl_node, 1);

    list_for_each_entry_reverse(queue, &ets_node->childs, my_list)
    {
        egress_tm_node *node;

        if (!queue->num_of_childs)
            continue;

        node = list_first_entry(&queue->childs, egress_tm_node, my_list);
        /* Drop algo is last level, skip */
        if (EGRESS_IS_DROP_ALGO(node->type)) {
            continue;
        }
        else if (node->type == EGRESS_TM_ETS_PARENT)
        {
            runner_tc_clean_up_ratelimiters(node, NULL);
        }
        else if (node->type == EGRESS_TM_HTB_PARENT)
        {
            rl_node = list_first_entry(&node->childs, egress_tm_node, my_list);
            node = port_runner_htb2ets(node, NULL);
            if (!node)
            {
                runner_tc_remove_rate_limiter(rl_node, 1);
                continue; /* no secondary ETS, continue */
            }
            if (queue->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
                runner_tc_remove_rate_limiter(rl_node, node->ets.num_queues);
            else
                runner_tc_clean_up_ratelimiters(node, rl_node);
        }
    }

}

static int runner_tc_config_egress_tm(enetx_port_t *self, bdmf_object_handle port_obj, bdmf_object_handle sched, const char *port_name, egress_tm_node *node)
{
#if defined(ENET_EPON)
    rdpa_epon_mode epon_mode = runner_tc_get_epon_mode();
#endif
    bdmf_mattr_handle tm_attr = NULL;
    bdmf_object_handle tm_obj = NULL;
    egress_tm_node *ets_node = NULL, *rl_node = NULL, *child = NULL;
    bdmf_object_handle owner = port_obj;
    bool has_queues = false;
    int rc = 0;

    if ((rc = port_runner_validate_egress_tm(node, &ets_node, &rl_node, port_name)))
        return rc;

    runner_tc_clean_up_ratelimiters(ets_node, rl_node);

    tm_attr = bdmf_mattr_alloc(rdpa_egress_tm_drv());
    if (!tm_attr)
        return -ENOMEM;

    list_for_each_entry_reverse(child, &ets_node->childs, my_list)
    {
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_NONE || child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            has_queues = true;
            break;
        }
    }

#ifdef TM_C_CODE
    rdpa_egress_tm_level_set(tm_attr, rdpa_tm_level_queue);
    rdpa_egress_tm_num_queues_set(tm_attr, ets_node->ets.num_queues);
#else
    list_for_each_entry_reverse(child, &ets_node->childs, my_list)
    {
        if (child->queue.best_effort)
        {
            has_queues = true;
            break;
        }
    }

    if (has_queues)
    {
        rdpa_egress_tm_level_set(tm_attr, rdpa_tm_level_queue);
        rdpa_egress_tm_num_queues_set(tm_attr, ets_node->ets.num_queues);
    }
    else
    {
        rdpa_egress_tm_level_set(tm_attr, rdpa_tm_level_egress_tm);
    }
#endif
    rdpa_egress_tm_mode_set(tm_attr, sched_dict[ets_node->ets.tm_sched_mode].mode);
    if ((rc = port_runner_egress_tm_rl_set(sched, tm_attr, rl_node, ets_node)))
    {
        egress_tm_err("Failed to set Egress TM RL for port %s. rc=%d", port_name, rc);    
        goto exit;       
    }
    if (ets_node->ets.tm_sched_mode == EGRESS_TM_SP_WRR)
        rdpa_egress_tm_num_sp_elements_set(tm_attr, ets_node->ets.num_sp_queues);

    if (self->port_type == PORT_TYPE_RUNNER_SW)
    {
        rdpa_tm_service_queue_t service_queue = {.enable = 1};

        rc = rdpa_egress_tm_service_queue_set(tm_attr, &service_queue);
        if (rc)
        {
            egress_tm_err("rdpa_egress_tm_service_queue_set failed, ret[%d]", rc);
            goto exit;
        }

        rc = rdpa_egress_tm_index_set(tm_attr, RDPA_EGRESS_TM_SVCQ_INDEX);
        if (rc)
        {
            egress_tm_err("rdpa_egress_tm_index_set (service_queue) failed, ret[%d]", rc);
            goto exit;
        }
    }

    if (sched)
    {
        if (self->port_type != PORT_TYPE_RUNNER_EPON)
        {
            if (self->port_type == PORT_TYPE_RUNNER_SW)
                bdmf_put(sched);
            bdmf_destroy(sched);
        }
        else
        {
            rdpa_egress_tm_rate_limit_set(sched, NULL);
        }
    }

#if defined(ENET_EPON)
    if ((self->port_type == PORT_TYPE_RUNNER_EPON  && !self->port_info.is_epon_ae) && (epon_mode == rdpa_epon_ctc_dyn || epon_mode == rdpa_epon_cuc_dyn))
            owner = NULL;
#endif
    if (bdmf_new_and_set(rdpa_egress_tm_drv(), owner, tm_attr, &tm_obj))
    {
        rc = -EINVAL;
        goto exit;
    }
    rdpa_egress_tm_index_get(tm_obj, &ets_node->ets.index);

    if ((rc = tc_rdpa_egress_tm_prio_queues_cfg(tm_obj, ets_node, port_name)))
    {
        egress_tm_err("Failed to set RDPA egress tm queues for port %s. rc=%d", port_name, rc);
        rc = -EINVAL;
        goto exit;
    }

    if ((rc = tc_rdpa_egress_conf_tm_subsidiaries(tm_obj, ets_node, port_name, has_queues)))
    {
        egress_tm_err("Failed to set RDPA egress tm queues for port %s. rc=%d", port_name, rc);
    }

#if defined(ENET_EPON)
    if (self->port_type == PORT_TYPE_RUNNER_EPON && !self->port_info.is_epon_ae)
    {
        /* Destroy the LLID's previous scheduler only once the new one is attached, and
         * propagate a failed attach so the caller does not treat the tree as
         * configured. On failure drop only the scheduler we just built: the attach can
         * fail before RDPA unbinds anything, and there the old one is still live and
         * carrying the link - destroying it would stop the upstream and get the ONU
         * deregistered. If it failed later, llid_attr_egress_tm_write() has already
         * left the LLID with no scheduler and the next provisioning round builds a
         * fresh one, at the cost of leaking the old object. */
        int attach_rc = rdpa_llid_egress_tm_set(port_obj, tm_obj);

        if (attach_rc)
        {
            egress_tm_err("Failed to attach egress tm to LLID for port %s. rc=%d",
                          port_name, attach_rc);
            bdmf_destroy(tm_obj);
            ets_node->ets.index = -1;
            rc = attach_rc;
            goto exit;
        }

        if (sched)
        {
            rdpa_port_tm_cfg_t port_tm_cfg = {};

            /* A data LLID may carry the EPON port's root scheduler, pushed down
             * by set_egress_tm_to_rdd(). The port owns it: destroying it would
             * clear the port tm_cfg and, through it, unbind the scheduler just
             * attached from every data LLID. Only destroy an LLID-private one. */
            rdpa_port_tm_cfg_get(self->priv, &port_tm_cfg);
            if (sched != port_tm_cfg.sched)
                bdmf_destroy(sched);
        }
    }
#endif

exit:
    bdmf_mattr_free(tm_attr);
    return rc;
}

static int runner_tc_modify_egress_tm(enetx_port_t *self, bdmf_object_handle port_obj, bdmf_object_handle sched, const char *port_name, egress_tm_node *node)
{
    egress_tm_node *ets_node = NULL, *rl_node = NULL;
    int rc = 0;

    if ((rc = port_runner_validate_egress_tm(node, &ets_node, &rl_node, port_name)))
        return rc;

    if (node->state == EGRESS_NODE_NEW)
    {
        egress_tm_err("Port %s TM cannot be modify, first run init", port_name);
        return -EINVAL;
    }

    if ((rc = port_runner_validate_modify_egress_tm(sched, ets_node, rl_node, port_name)))
        return rc;

    if ((rc = port_runner_egress_tm_rl_modify(sched, rl_node)))
    {
        egress_tm_err("Failed to set Egress TM RL for port %s. rc=%d", port_name, rc);    
        goto exit;       
    }

    if ((rc = tc_rdpa_egress_tm_queues_modify(self, sched, ets_node, port_name)))
    {
        egress_tm_err("Failed to prepare RDPA egress tm for port %s. rc=%d", port_name, rc);    
        goto exit;       
    }

exit:
    return rc;
}

int port_runner_tc_config_egress_tm(enetx_port_t *self, bool init)
{
    bdmf_object_handle port_obj = self->priv;
    rdpa_port_tm_cfg_t port_tm_cfg = {};
    int rc = 0;

    rdpa_port_tm_cfg_get(port_obj, &port_tm_cfg);
    if (init)
        rc = runner_tc_config_egress_tm(self, port_obj, port_tm_cfg.sched, enet_port_name(self), self->root_node);
    else
        rc = runner_tc_modify_egress_tm(self, port_obj, port_tm_cfg.sched, enet_port_name(self), self->root_node);

    if (rc)
        egress_tm_err("Failed to configure egress tm for port %s. rc=%d", enet_port_name(self), rc);    

    return rc;
}

static egress_tm_node *port_runner_get_up_level_ets(egress_tm_node *entry)
{
    egress_tm_node *par_entry = entry->parent; /* parent CLASS */

    /* Check if root node */
    if (!par_entry)
        return NULL;

    /* Check if parent is ETS(queue) and return parent */
    if (par_entry->type == EGRESS_TM_ETS_CHILD)
        return par_entry;

    /* Check if grandparent is ETS(queue) and return parent */
    par_entry = par_entry->parent; /* parent Qdisc */
    par_entry = par_entry->parent; /* parent ETS CLASS? */
    if (par_entry && par_entry->type == EGRESS_TM_ETS_CHILD)
        return par_entry;    

    /* not supported topology */
    return NULL;
}

static void port_runner_egress_tm_update_queues_stat(bdmf_object_handle egress_tm, egress_tm_node *ets, const char *port_name)
{
    bdmf_object_handle egress_tm_subsidiary = NULL;
    egress_tm_node *child;
    rdpa_stat_1way_t stat;
    int rc = 0;

    u64_stats_set(&ets->ets.sent.packets, 0);
    u64_stats_set(&ets->ets.sent.bytes, 0);
    u64_stats_set(&ets->ets.dropped.packets, 0);
    u64_stats_set(&ets->ets.dropped.bytes, 0);

    /* Check if subsidiry Egress TM needed */
    if (ets->ets.level)
    {
        egress_tm_node *queue_parent = port_runner_get_up_level_ets(ets);

        if (!queue_parent)
        {
            egress_tm_warn("Port %s: to find parent of subsidiary ETS node(%llx)", port_name, ets->handle);
            return;
        }

        if (queue_parent->queue.subsidiaries != EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            if (rdpa_egress_tm_subsidiary_get(egress_tm, queue_parent->queue.priority, &egress_tm_subsidiary)) {
                egress_tm_warn("Port %s: failed update queue %d statistic, subsidiary TM not found", port_name, queue_parent->queue.qid);
                return;
            }
            egress_tm = egress_tm_subsidiary;
        }
    }

    list_for_each_entry_reverse(child, &ets->childs, my_list)
    {
        /* queue not initialized yet */
        if (child->state != EGRESS_NODE_CONF)
            continue;

        /* queue not initialized yet */
        if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_2LEVEL || child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            egress_tm_node *grandchild, *ets_subsidiary = NULL;

            /* if subsidiary queue exist, find ETS and RL nodes */
            grandchild = list_first_entry(&child->childs, egress_tm_node, my_list);
            if (grandchild->type == EGRESS_TM_ETS_PARENT)
                ets_subsidiary = grandchild;
            else if (grandchild->type == EGRESS_TM_HTB_PARENT)
                ets_subsidiary = port_runner_htb2ets(grandchild, port_name);

            if (!ets_subsidiary)
            {
                egress_tm_warn("Port %s: to find parent of subsidiary ETS node(%llx)", port_name, ets->handle);
                continue;
            }

            port_runner_egress_tm_update_queues_stat(egress_tm, ets_subsidiary, port_name);

            u64_stats_set(&child->queue.sent.packets, u64_stats_read((const u64_stats_t*)&ets_subsidiary->ets.sent.packets));
            u64_stats_set(&child->queue.sent.bytes, u64_stats_read((const u64_stats_t*)&ets_subsidiary->ets.sent.bytes));
            u64_stats_set(&child->queue.dropped.packets, u64_stats_read((const u64_stats_t*)&ets_subsidiary->ets.dropped.packets));
            u64_stats_set(&child->queue.dropped.bytes, u64_stats_read((const u64_stats_t*)&ets_subsidiary->ets.dropped.bytes));
        }
        else
        {
            if ((rc = rdpa_egress_tm_queue_stat_get(egress_tm, child->queue.priority, &stat))) {
                egress_tm_warn("Port %s: failed update queue %d statistic, rc=%d", port_name, child->queue.qid, rc);
                continue;
            }

            u64_stats_set(&child->queue.sent.packets, u64_stats_read((const u64_stats_t*)&stat.passed.packets));
            u64_stats_set(&child->queue.sent.bytes, u64_stats_read((const u64_stats_t*)&stat.passed.bytes));
            u64_stats_set(&child->queue.dropped.packets, u64_stats_read((const u64_stats_t*)&stat.discarded.packets));
            u64_stats_set(&child->queue.dropped.bytes, u64_stats_read((const u64_stats_t*)&stat.discarded.bytes));

        }

        u64_stats_add(&ets->ets.sent.packets, u64_stats_read((const u64_stats_t*)&child->queue.sent.packets));
        u64_stats_add(&ets->ets.sent.bytes, u64_stats_read((const u64_stats_t*)&child->queue.sent.bytes));
        u64_stats_add(&ets->ets.dropped.packets, u64_stats_read((const u64_stats_t*)&child->queue.dropped.packets));
        u64_stats_add(&ets->ets.dropped.bytes, u64_stats_read((const u64_stats_t*)&child->queue.dropped.bytes));
    }
}

void port_runner_update_queues_stat(enetx_port_t *self, egress_tm_node *ets)
{
    bdmf_object_handle port_obj = self->priv;
    rdpa_port_tm_cfg_t port_tm_cfg = {};

    /* ETS not initialized yet */
    if (ets->state == EGRESS_NODE_NEW)
        return;

    rdpa_port_tm_cfg_get(port_obj, &port_tm_cfg);
    if (!port_tm_cfg.sched)
    {
        egress_tm_err("There is something wrong, the port %s does not have a configured Egress TM", enet_port_name(self));
        return;
    }

    port_runner_egress_tm_update_queues_stat(port_tm_cfg.sched, ets, enet_port_name(self));
}

void port_runner_svsq_update_queues_stat(enetx_port_t *self, egress_tm_node *ets)
{
    bdmf_object_handle egress_tm = NULL;
    /* ETS not initialized yet */
    if (ets->state == EGRESS_NODE_NEW)
        return;
    if (rdpa_egress_tm_get(RDPA_EGRESS_TM_SVCQ_INDEX, &egress_tm) || egress_tm == NULL) {
        egress_tm_err("There is something wrong, the port %s does not have a configured Egress TM", enet_port_name(self));
        return;
    }
    port_runner_egress_tm_update_queues_stat(egress_tm, ets, enet_port_name(self));
    bdmf_put(egress_tm);
}

int port_runner_tc_config_svsq_egress_tm(enetx_port_t *self, bool init)
{
    bdmf_object_handle egress_tm;
    int rc = 0;

    if (rdpa_egress_tm_get(RDPA_EGRESS_TM_SVCQ_INDEX, &egress_tm)) {
        egress_tm = NULL;
    }

    if (bcm_license_check(BP3_FEATURE_SERVICE_QUEUE) <= 0)
    {
      egress_tm_err("No valid license for the service queue");
      return -EINVAL;
    }

    if (init)
    {
       rc = runner_tc_config_egress_tm(self, NULL, egress_tm, enet_port_name(self), self->root_node);
    }
    else
    {
        if (egress_tm == NULL)
        {
            egress_tm_err("Cannot modify, service queue Egress TM not created");
            return -EINVAL;
        }
        rc = runner_tc_modify_egress_tm(self, NULL, egress_tm, enet_port_name(self), self->root_node);
        bdmf_put(egress_tm);
    }

    return rc;
}

static void runner_tc_remove_egress_tm_node_rollback_qid(egress_tm_node *queue, int num_queues, int num_sp_elements)
{
    egress_tm_node *child;

    list_for_each_entry(child, &queue->parent->childs, my_list)
    {
        if (child->queue.qid > queue->queue.qid)
        {
            child->queue.qid -= (num_queues - 1);
            child->queue.priority = child->queue.qid;
            if (child->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
            {
                egress_tm_node *ets_node = NULL, *rl_node = NULL, *ets_queue;

                port_runner_egress_queue2_sub_rl_and_ets(child, &ets_node, &rl_node, NULL);
                list_for_each_entry(ets_queue, &ets_node->childs, my_list)
                {
                    ets_queue->queue.qid -= (num_queues - 1);
                    ets_queue->queue.priority = ets_queue->queue.qid;
                }         
            }
            child->state = EGRESS_NODE_CHANGED;
        }
    }
    queue->parent->ets.num_queues -= (num_queues - 1);
    queue->parent->ets.num_sp_queues -= (num_sp_elements - (queue->queue.weights ? 0 : 1));
}

static void runner_tc_remove_egress_tm_node(enetx_port_t *self, egress_tm_node *node, int index)
{
    bdmf_object_handle egress_tm = NULL;

    if (node->ets.level)
    {
        egress_tm_node *queue_parent = port_runner_get_up_level_ets(node);

        if (!queue_parent)
        {
            egress_tm_warn("Port %s: fail to find parent of subsidiary ETS node(%llx)\n", enet_port_name(self), node->handle);
            return;
        }

        /* No need in Egress TM delete for queue level subsidiary */
        if (queue_parent->queue.subsidiaries == EGRESS_TM_SUBSIDIARY_QUEUE)
        {
            runner_tc_remove_egress_tm_node_rollback_qid(queue_parent, node->ets.num_queues, node->ets.num_sp_queues);
            queue_parent->queue.subsidiaries = EGRESS_TM_SUBSIDIARY_NONE;

            if (node->parent->type == EGRESS_TM_HTB_CHILD)
                runner_tc_remove_rate_limiter(node->parent, node->ets.num_queues);
            return;
        }
    }

    if ((node->state == EGRESS_NODE_NEW) || (index == -1)) {
        return;
    }

    if (rdpa_egress_tm_get(index, &egress_tm) || !egress_tm) {
        return;
    }

    bdmf_put(egress_tm);
    bdmf_destroy(egress_tm);
}

void runner_tc_get_caps(enetx_port_t *self, void *priv)
{
    egress_tm_parms *caps = priv;
    bdmf_boolean is_wan;

    rdpa_port_is_wan_get(self->priv, &is_wan);

    caps->queueShaper = TRUE;
    caps->dualRate = TRUE;
    caps->portShaper = FALSE;
    caps->schedCaps = EGRESS_TM_SP_CAPABLE;
    caps->dpiQueueExt = FALSE;
    if (self->port_type == PORT_TYPE_RUNNER_SW)
    {
        caps->portShaper = TRUE;
        caps->maxQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
        caps->maxSpQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
        caps->schedCaps |= EGRESS_TM_WRR_CAPABLE | EGRESS_TM_SP_WRR_CAPABLE;
#if defined(BCM_PON_XRDP) || defined(BCM_DSL_XRDP)
        caps->schedCaps |= EGRESS_TM_1LEVEL_CAPABLE;
#endif
        return;
    }

#if defined(RDPA_XRDP_US_DS_AGNOSTIC)
    /* Report the same TM capabilities for LAN and WAN interfaces. */
    caps->portShaper = self->port_type == PORT_TYPE_RUNNER_PORT ? TRUE : FALSE;
    caps->maxQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
    caps->maxSpQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
    caps->schedCaps |= EGRESS_TM_WRR_CAPABLE | EGRESS_TM_SP_WRR_CAPABLE;
    caps->schedCaps |= EGRESS_TM_1LEVEL_CAPABLE;
    caps->dualRate = TRUE;
    if (is_wan)
        caps->dpiQueueExt = TRUE;
#else
    if (!is_wan)
    {
        caps->maxQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
        caps->maxSpQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
#if defined(BCM_PON_XRDP)
        caps->schedCaps |= EGRESS_TM_WRR_CAPABLE | EGRESS_TM_SP_WRR_CAPABLE | EGRESS_TM_1LEVEL_CAPABLE;
#else
        caps->queueShaper = FALSE;
#endif /* BCM_PON_XRDP */
        caps->portShaper = TRUE;
    }
    else
    {
        if (self->port_type == PORT_TYPE_RUNNER_EPON || self->port_type == PORT_TYPE_RUNNER_PORT)
            caps->portShaper = TRUE;

        if (runner_tc_is_static_ctc_mode(self->port_type, !is_wan))
        {
            caps->maxQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM_CTC;
            caps->maxSpQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM_CTC;
            caps->queueShaper = FALSE;
            caps->dualRate = FALSE;
        }
        else
        {
            caps->maxQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
            caps->maxSpQueues = TC_ETS_MAX_Q_SERVICE_QUEUE_TM;
            caps->schedCaps |=  EGRESS_TM_WRR_CAPABLE | EGRESS_TM_SP_WRR_CAPABLE;
#if defined(BCM_PON_XRDP)
            caps->schedCaps |= EGRESS_TM_1LEVEL_CAPABLE;
#endif  /* BCM_PON_XRDP */
            caps->dpiQueueExt = TRUE;
        }
    }
#endif /* RDPA_XRDP_US_DS_AGNOSTIC */
}

#if defined(ENET_GPON) || defined(ENET_EPON)
static egress_tm_node *port_runner_ets2pon(egress_tm_node *ets)
{
    if (ets->parent->type == EGRESS_TM_TCONT)
        return ets->parent;

    /* check if ETS under RL */
    if (ets->parent->type == EGRESS_TM_HTB_CHILD)
    {
        /* ETS->HTB child->HTB parent->TCONT/LLID node */
        if (ets->parent->parent->parent->type == EGRESS_TM_TCONT)
            return ets->parent->parent->parent;
        else if (ets->parent->parent->parent->type == EGRESS_TM_ETS_CHILD)
        {
            /* ETS secondary->HTB child->HTB parent->ETS primary child->ETS primary parent */
            return port_runner_ets2pon(ets->parent->parent->parent->parent);
        }
    }

    /* ETS secondary->ETS primary child->ETS primary parent */
    if (ets->parent->type == EGRESS_TM_ETS_CHILD)
        return port_runner_ets2pon(ets->parent->parent);

    return NULL;
}

/* CAR has an ETS or HTB root, including when dumping a subsidiary ETS. */
static bool port_runner_gpon_is_car_mode(egress_tm_node *ets)
{
    while (ets->parent)
        ets = ets->parent;

    return ets->type == EGRESS_TM_ETS_PARENT || ets->type == EGRESS_TM_HTB_PARENT;
}

static int port_runner_pon_child_validate_egress_tm(egress_tm_node *node, const char *port_name)
{
    if (!node || node->num_of_childs > 1)
    {
        egress_tm_err("Port %s: single TCONT/LLID child supported", port_name);
        return -EINVAL;
    }

    if (!node->num_of_childs)
    {
        egress_tm_warn("Port %s: TCONT/LLID(%d) doesn't has childs", port_name, node->ponc.id);
        return -EBUSY;
    }
    return 0;
}

static int port_runner_pon_validate_egress_tm(enetx_port_t *self, const char *port_name)
{
    if (!self->root_node)
    {
        egress_tm_err("Port %s: Egress TM PON root node not set", port_name);
        return -EINVAL;
    }

    if (self->root_node->type == EGRESS_TM_PON)
    {
        if (self->port_type == PORT_TYPE_RUNNER_GPON || self->port_type == PORT_TYPE_RUNNER_EPON)
        {
            egress_tm_node *child;

            list_for_each_entry_reverse(child, &self->root_node->childs, my_list)
            {
                if (child->type != EGRESS_TM_TCONT)
                {
                    egress_tm_err("Port %s: PON child not TCONT", port_name);
                    return -EINVAL;                    
                }
            }        
        }
        else
        {
            egress_tm_err("Port %s: Not GPON/EPON Runner", port_name);
            return -EINVAL; 
        }
        return 0;
    }
    
    if (self->port_type == PORT_TYPE_RUNNER_EPON)
    {
        egress_tm_err("Port %s: root node is not EGRESS_TM_PON", port_name);
        return -EINVAL;         
    }

    return 0;
}

static int runner_pon_get_rdpa_scheduler(enetx_port_t *self, int id, bdmf_object_handle *pon_child, bdmf_object_handle *scheduler)
{
    int rc = 0;

    *scheduler = NULL;

    if (self->port_type == PORT_TYPE_RUNNER_GPON)
        rc = rdpa_tcont_get(id, pon_child);
    else
        rc = rdpa_llid_get(id, pon_child);

    if (rc)
    {
        egress_tm_err("Port %s %s(%d) wasn't created. rc=%d", enet_port_name(self), EGRESS_TM_PON_NAME(self->port_type), id, rc);
        return -EINVAL;
    }

    if (self->port_type == PORT_TYPE_RUNNER_GPON)
    {
        rdpa_tcont_egress_tm_get(*pon_child, scheduler);
    }
    else
    {
        rdpa_llid_egress_tm_get(*pon_child, scheduler);
    }

    return 0;
}

void port_runner_pon_update_queues_stat(enetx_port_t *self, egress_tm_node *ets)
{
    bdmf_object_handle port_obj = self->priv;
    bdmf_object_handle pon_child = 0;
    egress_tm_node *pon_node;
    bdmf_object_handle scheduler = NULL;
    char port_name[IFNAMSIZ];
    int rc = 0;

    /* ETS not initialized yet */
    if (ets->state == EGRESS_NODE_NEW)
        return;

    if (port_runner_gpon_is_car_mode(ets)) {
        port_runner_update_queues_stat(self, ets);
        return;
    }

    if ((rc = rdpa_port_name_get(port_obj, port_name, IFNAMSIZ)))
    {
        egress_tm_err("Failed to get RDPA port name. rc=%d", rc);
        return;
    }

    pon_node = port_runner_ets2pon(ets);
    if (!pon_node)
    {
        egress_tm_err("Port %s failed to find ETS %s parrent", port_name, EGRESS_TM_PON_NAME(self->port_type));
        return;
    }

    /* Configure tcont/llid */
    if ((rc = runner_pon_get_rdpa_scheduler(self, pon_node->ponc.id, &pon_child, &scheduler)))
    {
        egress_tm_err("There is something wrong, the port %s(%d) failed get Egress TM", port_name, pon_node->ponc.id);
        return;
    }

    if (!scheduler)
    {
        egress_tm_err("There is something wrong, the port %s(%d) does not have a configured Egress TM", port_name, pon_node->ponc.id);
        if (pon_child)
            bdmf_put(pon_child);
        return;
    }

    port_runner_egress_tm_update_queues_stat(scheduler, ets, port_name);
    if (pon_child)
        bdmf_put(pon_child);
}

#if defined(ENET_EPON)
static void runner_pon_tc_fix_queue_id(rdpa_epon_mode epon_mode, egress_tm_node *node, int ponc_id, const char *port_name)
{
    egress_tm_node *child;

    if (node->type == EGRESS_TM_HTB_PARENT)
        node = port_runner_htb2ets(node, port_name);

    if (epon_mode == rdpa_epon_dpoe)
    {
        node->ets.num_queues = 16;
        node->ets.num_sp_queues = 16;
        node->ets.tm_sched_mode = EGRESS_TM_SP;

        /* Fix DPOE queue ID. queue_cfg[0] is queue_id=121 and queue_cfg[n] is queue_id=n-1 */
        list_for_each_entry_reverse(child, &node->childs, my_list)
        {
            if (child->queue.priority == 0)
            {
                child->queue.qid = RDPA_EPON_CONTROL_QUEUE_ID;
            }
            else
            {
                child->queue.qid = child->queue.priority - 1;
            }
        }
    }
    else
    {
        list_for_each_entry_reverse(child, &node->childs, my_list)
        {
            if (ponc_id == 0)
            {
                child->queue.qid = RDPA_EPON_CONTROL_QUEUE_ID;
            }
            else if (ponc_id == 7)
            {
                if (child->queue.priority == 0)
                    child->queue.qid = ponc_id;
                else
                    child->queue.qid = ponc_id - 1;
            }
            else
            {
                child->queue.qid = ponc_id  - 1;

            }
        }
    }
}

static int port_runner_pon_validate_static_ctc_egress_tm(egress_tm_node *node, bool init, const char *port_name)
{
    egress_tm_node *child;

    if (!node || node->num_of_childs > 8)
    {
        egress_tm_err("Port %s: up to 8 LLID supported(1 control + 7 data)", port_name);
        return -EINVAL;
    }

    /* Get ETS node */
    list_for_each_entry_reverse(child, &node->childs, my_list)
    {
        egress_tm_node *grandchild, *greatgrandchild;

        if (child->state == EGRESS_NODE_CHANGED)
            goto change_err;


        grandchild = list_first_entry(&child->childs, egress_tm_node, my_list);
        if (grandchild->type != EGRESS_TM_ETS_PARENT)
        {
            egress_tm_err("Port %s: LLID child should be ETS", port_name);
            return -EINVAL;
        }

        if (grandchild->state == EGRESS_NODE_CHANGED)
            goto change_err;

        if (child->ponc.id == 7)
        {
            if (grandchild->num_of_childs != 2)
            {
                egress_tm_err("Port %s: ETS for LLID ID 7 should have 2 queues, configured=%d", port_name, grandchild->num_of_childs);
                return -EINVAL;
            }
        }
        else
        {
            if (grandchild->num_of_childs != 1)
            {
                egress_tm_err("Port %s: ETS for LLID ID %d should have 1 queue, configured=%d", port_name, child->ponc.id, grandchild->num_of_childs);
                return -EINVAL;
            }
        }

        list_for_each_entry_reverse(greatgrandchild, &grandchild->childs, my_list)
        {
            if (greatgrandchild->num_of_childs)
            {
                egress_tm_err("Port %s: ETS child should have no childs", port_name);
                goto change_err;
            }
        }
    }

    return 0;

change_err:
    egress_tm_err("Port %s: CTC/CUC static doesn't support change", port_name);
    return -EINVAL;
}

#endif

int runner_pon_tc_config_egress_tm(enetx_port_t *self, bool init)
{
#if defined(ENET_EPON)
    rdpa_epon_mode epon_mode = runner_tc_get_epon_mode();
#endif
    bdmf_object_handle port_obj = self->priv;
    egress_tm_node *child;
    char port_name[IFNAMSIZ], pon_child_id[IFNAMSIZ];
    int rc = 0;

    if ((rc = rdpa_port_name_get(port_obj, port_name, IFNAMSIZ)))
    {
        egress_tm_err("Failed to get RDPA port name. rc=%d", rc);
        return -EINVAL;
    }

    if ((rc = port_runner_pon_validate_egress_tm(self, port_name)))
        return rc;

    if (self->root_node->type != EGRESS_TM_PON)
        return port_runner_tc_config_egress_tm(self, init);

#if defined(ENET_EPON)
    if (epon_mode == rdpa_epon_ctc || epon_mode == rdpa_epon_cuc)
    {
        if (port_runner_pon_validate_static_ctc_egress_tm(self->root_node, init, port_name)) {
            egress_tm_err("Port %s CTC/CUC static configuration validation failed", port_name);
            return -EINVAL;
        }
    }
#endif
    if (!init && self->root_node->state == EGRESS_NODE_NEW)
    {
        egress_tm_err("Port %s TM cannot be modify, first run init", port_name);
        return -EINVAL;
    }

    list_for_each_entry_reverse(child, &self->root_node->childs, my_list)
    {
        bdmf_object_handle pon_child = 0;
        char pon_child_name[IFNAMSIZ*2 + 1];
        bdmf_object_handle scheduler = NULL;
        egress_tm_node *node;

        rc = port_runner_pon_child_validate_egress_tm(child, port_name);
        if (rc == -EBUSY)
        {
            continue;
        }
        else if (rc)
        {
            egress_tm_err("Port %s %s validation failed. rc=%d", port_name,
                          EGRESS_TM_PON_NAME(self->port_type), rc);
            return rc;
        }

        /* Configure tcont/llid */
        scheduler = NULL;
        if ((rc = runner_pon_get_rdpa_scheduler(self, child->ponc.id, &pon_child, &scheduler)))
            return rc;

        if ((rc = rdpa_port_name_get(pon_child, pon_child_id, IFNAMSIZ)))
        {
            egress_tm_err("Failed to find PON(%d). rc=%d", child->ponc.id, rc);
            if (pon_child)
                bdmf_put(pon_child);
            return -EINVAL;
        }
        sprintf(pon_child_name, "%s_%s", port_name, pon_child_id);
        
        node = list_first_entry(&child->childs, egress_tm_node, my_list);

#if defined(ENET_EPON)
        if (epon_mode == rdpa_epon_dpoe || epon_mode == rdpa_epon_ctc || epon_mode == rdpa_epon_cuc)
            runner_pon_tc_fix_queue_id(epon_mode, node, child->ponc.id, port_name);
#endif

        if (init || !scheduler)
        {
            rc = runner_tc_config_egress_tm(self, pon_child, scheduler, pon_child_name, node);
        }
        else
        {
            rc = runner_tc_modify_egress_tm(self, pon_child, scheduler, pon_child_name, node);
        }
        if (pon_child)
            bdmf_put(pon_child);
        if (rc)
        {
            egress_tm_err("Failed to configure egress tm for port %s. rc=%d", pon_child_name, rc);
            return rc;
        }
    }
    return 0;
}
#endif

void runner_tc_remove_egress_tm(enetx_port_t *port, egress_tm_node *node)
{
    if (node->type == EGRESS_TM_HTB_CHILD)
    {
        runner_tc_remove_rate_limiter(node, 1);
    }
    else if (node->type == EGRESS_TM_ETS_PARENT)
    {
        runner_tc_remove_egress_tm_node(port, node, node->ets.index);
    }
}
