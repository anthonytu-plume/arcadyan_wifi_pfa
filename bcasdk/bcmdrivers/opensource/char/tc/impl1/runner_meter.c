/*
   <:copyright-BRCM:2025:DUAL/GPL:standard

      Copyright (c) 2025 Broadcom 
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

#include <linux/etherdevice.h>
#include <net/pkt_cls.h>
#include <net/tc_act/tc_gact.h>
#include <net/tc_act/tc_police.h>
#include <linux/rhashtable.h>
#include <rdpa_api.h>
#include "tc_int.h"
#include "bcm_tc.h"

#define TC_MAX_METERS 16

/* External reference to shared policer map from runner_policer.c */
extern struct rhashtable tc_policer_map;
extern const struct rhashtable_params tc_policer_map_params;

int tc_meter_modify(int index, uint64_t pkts_rate, uint64_t pkts_burst)
{
    bdmf_object_handle rdpa_cpu_obj = NULL;
    rdpa_cpu_meter_cfg_t meter_cfg = {};
    tc_policer_entry_t *entry;
    int rdpa_meter_id;
    int rc;

    /* Look up entry in hash table */
    entry = rhashtable_lookup_fast(&tc_policer_map, &index, tc_policer_map_params);
    if (!entry)
    {
        __logError("Meter index %d not found\n", index);
        return -ENOENT;
    }

    if (!entry->is_meter)
    {
        __logError("index %d is a Policer. Remove first to define as a meter\n", index);
        return -EINVAL;
    }

    rdpa_meter_id = entry->rdpa_meter_id;

    rc = rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
    if (rc)
    {
        __logError("Failed to get rdpa_cpu object: %d\n", rc);
        return rc;
    }

    meter_cfg.handle = index;
    meter_cfg.sir = pkts_rate;
    meter_cfg.burst_size = pkts_burst;

    rc = rdpa_cpu_meter_cfg_set(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
    bdmf_put(rdpa_cpu_obj);

    if (rc)
    {
        __logError("Failed to update RDPA meter %d: %d\n", rdpa_meter_id, rc);
        return rc;
    }

    __logInfo("Modified meter index %d, RDPA meter ID %d\n", index, rdpa_meter_id);
    return 0;
}

int tc_meter_add(int index, uint64_t pkts_rate, uint64_t pkts_burst)
{
    bdmf_object_handle rdpa_cpu_obj = NULL;
    rdpa_cpu_meter_cfg_t meter_cfg = {};
    tc_policer_entry_t *entry;
    bdmf_index rdpa_meter_id;
    int rc;

    /* Check if index already exists */
    entry = rhashtable_lookup_fast(&tc_policer_map, &index, tc_policer_map_params);
    if (entry)
    {
        if (!entry->is_meter)
        {
            __logError("index %d is a Policer. Remove first to define as a meter\n", index);
            return -EINVAL;
        }
        __logError("Meter index %d already exists\n", index);
        return -EEXIST;
    }

    rc = rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
    if (rc)
    {
        __logError("Failed to get rdpa_cpu object: %d\n", rc);
        return rc;
    }

    /* Find a free meter using RDPA API */
    for (rdpa_meter_id = 0; rdpa_meter_id < TC_MAX_METERS; rdpa_meter_id++)
    {
#if defined(TC_EPON_DPOE_OAM_CONFIG)
        if (rdpa_meter_id == 1)
            continue;
#endif
        rc = rdpa_cpu_meter_cfg_get(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
        if (rc == BDMF_ERR_NOENT)
            break;
    }

    if (rdpa_meter_id == TC_MAX_METERS)
    {
        bdmf_put(rdpa_cpu_obj);
        __logError("No free RDPA meters available\n");
        return -ENOSPC;
    }

    meter_cfg.handle = index;
    meter_cfg.sir = pkts_rate;
    meter_cfg.burst_size = pkts_burst;

    rc = rdpa_cpu_meter_cfg_set(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
    bdmf_put(rdpa_cpu_obj);

    if (rc)
    {
        __logError("Failed to set RDPA meter: %d\n", rc);
        return rc;
    }

    /* Allocate and store the mapping entry */
    entry = kmalloc(sizeof(*entry), GFP_KERNEL);
    if (!entry)
    {
        __logError("Failed to allocate meter entry\n");
        rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
        meter_cfg.handle = 0;
        meter_cfg.sir = 0;
        meter_cfg.burst_size = 0;
        rdpa_cpu_meter_cfg_set(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
        bdmf_put(rdpa_cpu_obj);
        return -ENOMEM;
    }

    entry->index = index;
    entry->rdpa_meter_id = rdpa_meter_id;  /* For meters, this stores rdpa_meter_id */
    entry->is_meter = 1;

    rc = rhashtable_insert_fast(&tc_policer_map, &entry->ht_node, tc_policer_map_params);
    if (rc)
    {
        __logError("Failed to insert meter into map: %d\n", rc);
        kfree(entry);
        rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
        meter_cfg.handle = 0;
        meter_cfg.sir = 0;
        meter_cfg.burst_size = 0;
        rdpa_cpu_meter_cfg_set(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
        bdmf_put(rdpa_cpu_obj);
        return rc;
    }

    __logInfo("Added meter index %d, RDPA meter ID %d\n", index, (int)rdpa_meter_id);
    return 0;
}

int tc_meter_delete(int index)
{
    bdmf_object_handle rdpa_cpu_obj = NULL;
    rdpa_cpu_meter_cfg_t meter_cfg = {};
    tc_policer_entry_t *entry;
    int rdpa_meter_id;
    int rc;

    /* Look up entry in hash table */
    entry = rhashtable_lookup_fast(&tc_policer_map, &index, tc_policer_map_params);
    if (!entry)
    {
        __logError("Meter index %d not found\n", index);
        return -ENOENT;
    }

    if (!entry->is_meter)
    {
        __logError("Index %d is a Policer, not a Meter\n", index);
        return -EINVAL;
    }

    rdpa_meter_id = entry->rdpa_meter_id;

    /* Remove from hash table */
    rc = rhashtable_remove_fast(&tc_policer_map, &entry->ht_node, tc_policer_map_params);
    if (rc)
    {
        __logError("Failed to remove meter from map: %d\n", rc);
        return rc;
    }

    kfree(entry);

    rc = rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
    if (rc)
    {
        __logError("Failed to get rdpa_cpu object: %d\n", rc);
        return rc;
    }

    /* Clear the meter configuration (sir=0, burst_size=0) */
    rc = rdpa_cpu_meter_cfg_set(rdpa_cpu_obj, rdpa_meter_id, &meter_cfg);
    bdmf_put(rdpa_cpu_obj);

    if (rc)
        __logError("Failed to delete RDPA meter %d: %d\n", rdpa_meter_id, rc);
    else
        __logInfo("Deleted meter index %d, RDPA meter ID %d\n", index, rdpa_meter_id);

    return rc;
}

int tc_meter_id_get(int index)
{
    tc_policer_entry_t *entry;

    entry = rhashtable_lookup_fast(&tc_policer_map, &index, tc_policer_map_params);
    if (!entry || !entry->is_meter)
        return -ENOENT;

    return entry->rdpa_meter_id;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
int tc_meter_stats(struct flow_offload_action *fl_act)
{
    bdmf_number stat = 0;
    bdmf_object_handle rdpa_cpu_obj = NULL;
    int rdpa_id;
    int rc;

    rdpa_id = tc_meter_id_get(fl_act->index);
    if (rdpa_id < 0)
        return rdpa_id;

    rc = rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
    if (rc)
        return rc;

    rc = rdpa_cpu_meter_stat_get(rdpa_cpu_obj, rdpa_id, &stat);
    bdmf_put(rdpa_cpu_obj);
    if (rc)
        return rc;

    flow_stats_update(&fl_act->stats,
        0, /* bytes */
        0, /* packets */
        stat, /* drops */
        jiffies,
        FLOW_ACTION_HW_STATS_IMMEDIATE);

    return 0;
}
#endif /* LINUX >= 6.18 */

EXPORT_SYMBOL(tc_meter_modify);
EXPORT_SYMBOL(tc_meter_add);
EXPORT_SYMBOL(tc_meter_delete);
EXPORT_SYMBOL(tc_meter_id_get);
