/*
   <:copyright-BRCM:2024:DUAL/GPL:standard
   
      Copyright (c) 2024 Broadcom 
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

#include <net/pkt_cls.h>
#include "tc_int.h"
#include <rdpa_api.h>
#include <bcm_tc.h>

static int _runner_reason_to_meter_set(int reason, int meter_id)
{
    int rc;
    bdmf_object_handle rdpa_cpu_obj;
    rdpa_cpu_reason_index_t reason_index = { .reason = reason };
    rdpa_cpu_reason_cfg_t reason_cfg = {};

    rc = rdpa_cpu_get(rdpa_cpu_host, &rdpa_cpu_obj);
    if (rc)
    {
        __logError("Failed to get rdpa_cpu object: %d\n", rc);
        return rc;
    }

    rc = rdpa_cpu_reason_cfg_get(rdpa_cpu_obj, &reason_index, &reason_cfg);
    if (rc)
    {
        __logError("failed to get CPU RX reason cfg, rc %d\n", rc);
        goto cleanup;
    }

    if (meter_id != -1)
        reason_cfg.meter = tc_meter_id_get(meter_id);
    else
        reason_cfg.meter = meter_id;

    rc = rdpa_cpu_reason_cfg_set(rdpa_cpu_obj, &reason_index, &reason_cfg);
    if (rc)
        __logError("failed to set/associate CPU RX reason cfg, rc %d\n", rc);
    else
        __debug("Mapped reason %d to meter %d\n", reason_index, meter_id);

cleanup:
    bdmf_put(rdpa_cpu_obj);
    return rc;
}

int tc_runner_set_static_reason_meter(int reason, int meter_id)
{
    return _runner_reason_to_meter_set(reason, meter_id);
}

static int runner_create_ic_object(rdpa_ic_cfg_t *cfg, bdmf_object_handle *ingress_class_obj)
{
    int rc;
    BDMF_MATTR_ALLOC(ingress_class_attrs, rdpa_ingress_class_drv());

    rc = rdpa_ingress_class_cfg_set(ingress_class_attrs, cfg);
    rc = rc ? : bdmf_new_and_set(rdpa_ingress_class_drv(), NULL, ingress_class_attrs, ingress_class_obj);

    BDMF_MATTR_FREE(ingress_class_attrs);
    return rc;
}

static int runner_find_ic_rule(rdpa_ic_cfg_t *rule_cfg,
    bdmf_object_handle *ingress_class_obj)
{
    int rc;
    bdmf_object_handle obj = NULL;
    rdpa_ic_cfg_t cfg;

    __debug("type %d, mask hi 0x%08X, mask lo 0x%08X, prty %d\n", (int)rule_cfg->type,
        (uint32_t)(rule_cfg->field_mask >> 32), (uint32_t)rule_cfg->field_mask, (int)rule_cfg->prty);

    while ((obj = bdmf_get_next(rdpa_ingress_class_drv(), obj, NULL)))
    {
        rc = rdpa_ingress_class_cfg_get(obj, &cfg);
        if (rc)
            continue;

        if (cfg.type != rule_cfg->type ||
            cfg.field_mask != rule_cfg->field_mask ||
            cfg.gen_rule_cfg1.type != rule_cfg->gen_rule_cfg1.type ||
            cfg.gen_rule_cfg1.offset != rule_cfg->gen_rule_cfg1.offset ||
            cfg.gen_rule_cfg1.mask != rule_cfg->gen_rule_cfg1.mask ||
            cfg.gen_rule_cfg2.type != rule_cfg->gen_rule_cfg2.type ||
            cfg.gen_rule_cfg2.offset != rule_cfg->gen_rule_cfg2.offset ||
            cfg.gen_rule_cfg2.mask != rule_cfg->gen_rule_cfg2.mask ||
            cfg.generic_filter_location != rule_cfg->generic_filter_location ||
#if defined(RDP_UFC)
            cfg.gen_rule_cfg3.type != rule_cfg->gen_rule_cfg3.type ||
            cfg.gen_rule_cfg3.offset != rule_cfg->gen_rule_cfg3.offset ||
            cfg.gen_rule_cfg3.mask != rule_cfg->gen_rule_cfg3.mask ||
            cfg.gen_rule_cfg4.type != rule_cfg->gen_rule_cfg4.type ||
            cfg.gen_rule_cfg4.offset != rule_cfg->gen_rule_cfg4.offset ||
            cfg.gen_rule_cfg4.mask != rule_cfg->gen_rule_cfg4.mask ||
#endif
            (rule_cfg->prty != 0xFF && cfg.prty != rule_cfg->prty))
        {
            continue;
        }

        *ingress_class_obj = obj;
        return 1;
    }

    return 0;
}

int tc_runner_create_ic_object(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, int meter_id)
{
    int rc = BDMF_ERR_OK;
    bdmf_object_handle ingress_class_obj = NULL;
    bdmf_index flow_idx;
    int ic_added = 0;

    __debug("dir %d, type %d, mask hi 0x%08X, mask lo 0x%08X, prty %d, location %d, action %d (reason %d, meter %d)\n",
        (int)dir,(int)cfg->type, (uint32_t)(cfg->field_mask >> 32), (uint32_t)cfg->field_mask, (int)cfg->prty,
        (int)cfg->generic_filter_location, (int)flow->result.action, flow->result.trap_reason, meter_id);

    bdmf_lock();

    if (!runner_find_ic_rule(cfg, &ingress_class_obj))
    {
        rc = runner_create_ic_object(cfg, &ingress_class_obj);
        ic_added = rc ? 0 : 1;
    }

    if (!rc)
    {
        rc = rdpa_ingress_class_flow_find(ingress_class_obj, &flow_idx, flow);
        if (rc)
        {
            __debug("Add ic flow\n");
            rc = rdpa_ingress_class_flow_add(ingress_class_obj, &flow_idx, flow);
            if (rc == BDMF_ERR_ALREADY)
                rc = BDMF_ERR_OK;
        }
    }

    if (ingress_class_obj)
    {
        if (!ic_added)
            bdmf_put(ingress_class_obj);
        else if (rc)
            bdmf_destroy(ingress_class_obj);
    }

    if (!rc && meter_id != 0)
        _runner_reason_to_meter_set(flow->result.trap_reason, meter_id);

    bdmf_unlock();
    return rc;
}

int tc_runner_del_ic_rule(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, int meter_id)
{
    int rc;
    bdmf_object_handle ingress_class_obj;
    bdmf_index flow_idx;
    bdmf_number nflows = BDMF_INDEX_UNASSIGNED;

    __debug("dir %d, type %d, mask hi 0x%08X, mask lo 0x%08X, prty %d, action %d, meter %d\n",
        (int)dir, (int)cfg->type, (uint32_t)(cfg->field_mask >> 32), (uint32_t)cfg->field_mask,
        (int)cfg->prty, (int)flow->result.action, meter_id);

    bdmf_lock();

    if (!runner_find_ic_rule(cfg, &ingress_class_obj))
    {
        bdmf_unlock();
        return BDMF_ERR_NOENT;
    }

    rc = rdpa_ingress_class_flow_find(ingress_class_obj, &flow_idx, flow);
    if (!rc)
    {
        rc = rdpa_ingress_class_flow_delete(ingress_class_obj, flow_idx);
        if (!rc)
            rc = rdpa_ingress_class_nflow_get(ingress_class_obj, &nflows);
    }

    bdmf_put(ingress_class_obj);
    if (nflows == 0) 
        bdmf_destroy(ingress_class_obj);

    if (meter_id != 0)
    {
        _runner_reason_to_meter_set(flow->result.trap_reason, meter_id);
    }
    bdmf_unlock();
    return rc;
}

int tc_runner_get_ic_rule_stats(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow,
    uint64_t *bytes, uint64_t *packets)
{
    int rc;
    rdpa_stat_t flow_stat;
    bdmf_object_handle ingress_class_obj;
    bdmf_index flow_idx;

    __debug("dir %d, type %d, mask hi 0x%08X, mask lo 0x%08X, prty %d, action %d\n", (int)dir, (int)cfg->type,
        (uint32_t)(cfg->field_mask >> 32), (uint32_t)cfg->field_mask, (int)cfg->prty, (int)flow->result.action);

    bdmf_lock();

    if (!runner_find_ic_rule(cfg, &ingress_class_obj))
    {
        bdmf_unlock();
        return BDMF_ERR_NOENT;
    }

    rc = rdpa_ingress_class_flow_find(ingress_class_obj, &flow_idx, flow);
    if (!rc)
    {
        rc = rdpa_ingress_class_flow_stat_get(ingress_class_obj, flow_idx, &flow_stat);
        if (!rc)
        {
            *bytes = flow_stat.bytes;
            *packets = flow_stat.packets;
        }
    }

    bdmf_put(ingress_class_obj);
    bdmf_unlock();
    return rc;
}

static void _tc_runner_set_per_port_meter(bdmf_object_handle meter_port, int filter_idx, int meter_id, int enabled)
{
    rdpa_port_meter_t meter_type = rdpa_port_meter_unknown_da;

    if (filter_idx == RDPA_FILTER_MCAST ||
        filter_idx == RDPA_FILTER_MCAST_L2 ||
        filter_idx == RDPA_FILTER_MCAST_IPV4 ||
        filter_idx == RDPA_FILTER_MCAST_IPV6 ||
        filter_idx == RDPA_FILTER_IP_MCAST_CONTROL)
        meter_type = rdpa_port_meter_mcast;
    else if (filter_idx == RDPA_FILTER_BCAST)
        meter_type = rdpa_port_meter_bcast;

    if (enabled)
    {
        int rdpa_meter_id = tc_meter_id_get(meter_id);
        if (rdpa_meter_id >= 0)
            rdpa_port_cpu_meter_set(meter_port, meter_type, rdpa_meter_id);
    }
    else
    {
        rdpa_port_cpu_meter_set(meter_port, meter_type, BDMF_INDEX_UNASSIGNED);
    }
}

int tc_runner_set_if_rule(bdmf_object_handle port, int filter_idx, rdpa_filter_ctrl_t *filter_ctrl,
    uint32_t filter_opaque, int meter_id)
{
    int rc = 0;
    bdmf_object_handle filter_obj = NULL;
    bdmf_index udef_idx;
    int is_etype_udef = filter_idx >= RDPA_FILTER_ETYPE_UDEF_0 && filter_idx <= RDPA_FILTER_ETYPE_UDEF_3;

    __debug("enable %d, filter %d, action %d, meter %d\n", (int)filter_ctrl->enabled, filter_idx,
        (int)filter_ctrl->action, meter_id);

    if (is_etype_udef)
    {
        rc = rdpa_filter_get(&filter_obj);
        if (rc)
            return rc;

        udef_idx = filter_idx - RDPA_FILTER_ETYPE_UDEF_0;

        if (!filter_ctrl->enabled)
            filter_opaque = RDPA_FILTER_ETYPE_UNSET;
    }

    if (port)
    {
        if (is_etype_udef)
            rc = rdpa_filter_etype_udef_set(filter_obj, udef_idx, filter_opaque);
        rc = rc ? rc : rdpa_port_ingress_filter_set(port, filter_idx, filter_ctrl);
    }
    else
    {
        while (!rc && (port = bdmf_get_next(rdpa_port_drv(), port, NULL)))
        {
            if (is_etype_udef)
                /* Call for each port to raise the refcnt as each port can be considered
                   a "user" of the filter.
                   This yields the same state for all ports being added at once, 
                   or 1 by 1. */
                rc = rdpa_filter_etype_udef_set(filter_obj, udef_idx, filter_opaque);
            rc = rc ? rc : rdpa_port_ingress_filter_set(port, filter_idx, filter_ctrl);
        }
    }

    if (is_etype_udef && filter_obj)
        bdmf_put(filter_obj);
        
    if (meter_id != 0)
    {
        rdpa_cpu_reason reason;

        if (port)
        {
            /* Per port meter */
            if (filter_idx == RDPA_FILTER_MCAST ||
                filter_idx == RDPA_FILTER_MCAST_L2 ||
                filter_idx == RDPA_FILTER_MCAST_IPV4 ||
                filter_idx == RDPA_FILTER_MCAST_IPV6 ||
                filter_idx == RDPA_FILTER_IP_MCAST_CONTROL ||
                filter_idx == RDPA_FILTER_BCAST)
            {
                _tc_runner_set_per_port_meter(port, filter_idx, meter_id, filter_ctrl->enabled);
                return rc;
            }
        }

        reason = rdpa_port_filter_to_reason(port, filter_idx);
        if (reason != -1)
        {
            if (filter_ctrl->enabled)
            {
                _runner_reason_to_meter_set(reason, meter_id);
            }
            else
            {
                _runner_reason_to_meter_set(reason, -1);
            }
        }
        else
        {
            __logError("Failed to map filter id %d to reason\n", filter_idx);
        }
    }
    return rc;
}
