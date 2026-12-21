/*
* <:copyright-BRCM:2018:proprietary:standard
*
*    Copyright (c) 2018 Broadcom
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

#include <rdpa_api.h>
#include "rdpa_spdtest_common.h"
#include "rdpa_spdtest_common_ex.h"
#include "rdpa_int.h"
#include "rdpa_ag_spdsvc.h"
#include "rdpa_port_int.h"
#include "bcm_pkt_lengths.h"
#if defined(RDP_UFC_TUNNEL)
#include "rdpa_ucast_ex.h"
#endif

#define CMD_STREAM                   "STREAM........."
#define CMD_STREAM_LENGTH            15
#define CMD_NO_OP_LENGTH             16

#if CHIP_VER >= RDP_GEN_60
#if CHIP_VER == RDP_GEN_60
#define OP1 0x04400021
#else
#if defined(CONFIG_GLOBAL_RA_SUPPORT)
/* ret_aux 1ds */
#define RET_AUX_OP (0x20100000)
#define DS1 (0x1 << 22)
#define OP1 (RET_AUX_OP|DS1)
#else
/* rjmp r1 1ds */
#define OP1 0x08400021
#endif
#endif
#define OP2 0xb0880004
#define OP3 0xfc000000
#endif

#if defined(RDP_UFC_TUNNEL)
void udpspdtest_tunnel_offset_set(uint8_t stream_idx, uint8_t tunnel_offset)
{
    RDD_SPDTEST_GEN_CFG_TUNNEL_OFFSET_WRITE_G(tunnel_offset, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);
}
#endif

/*  Engine reference packet header aggregate type */
struct bdmf_aggr_type spdtest_engine_ref_pkt_type = {
    .name = "spdtest_ref_pkt", .struct_name = "rdpa_spdtest_ref_pkt_t",
    .help = "Speed Test Reference Packet (for TX testing)",
    .size = sizeof(rdpa_spdtest_ref_pkt_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "size", .help = "Reference packet size",
            .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_spdtest_ref_pkt_t, size),
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_UNSIGNED
        },
    	{ .name = "data", .help = "Reference packet pointer",
            .type = bdmf_attr_pointer, .size = sizeof(void *),
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
            .offset = offsetof(rdpa_spdtest_ref_pkt_t, data),
    	},
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(spdtest_engine_ref_pkt_type);

/*  udpspdtest_rx_params (=spdsvc_analyzer) aggregate type */
struct bdmf_aggr_type udpspdtest_rx_params_type = {
    .name = "udpspdtest_rx_params", .struct_name = "rdpa_udpspdtest_rx_params_t",
    .size = sizeof(rdpa_udpspdtest_rx_params_t),
    .help = "UDP Speed Test RX Parameters",
    .fields = (struct bdmf_attr[])
    {
        { .name = "local_ip_addr", .help = "Local IP Address",
          .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
          .offset = offsetof(rdpa_udpspdtest_rx_params_t, local_ip_addr),
          .flags = BDMF_ATTR_MANDATORY
        },
        { .name = "local_port_nbr", .help = "Local UDP Port Number",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_udpspdtest_rx_params_t, local_port_nbr),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "remote_ip_addr", .help = "Remote IP Address",
          .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
          .offset = offsetof(rdpa_udpspdtest_rx_params_t, remote_ip_addr),
          .flags = BDMF_ATTR_MANDATORY
        },
        { .name = "remote_port_nbr", .help = "Remote UDP Port Number",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_udpspdtest_rx_params_t, remote_port_nbr),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(udpspdtest_rx_params_type);

/*  udpspdtest_rx_info aggregate type */
struct bdmf_aggr_type udpspdtest_rx_info_type = {
    .name = "udpspdtest_rx_info", .struct_name = "rdpa_udpspdtest_rx_info_t",
    .size = sizeof(rdpa_udpspdtest_rx_info_t),
    .help = "UDP Speed Test RX info",
    .fields = (struct bdmf_attr[])
    {
        { .name = "flow_added", .help = "Flow added or removed",
          .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
          .offset = offsetof(rdpa_udpspdtest_rx_info_t, flow_added),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_pkt_offset", .help = "Tunnel inner packet offset",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_udpspdtest_rx_info_t, tunnel_inner_pkt_offset),
          .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(udpspdtest_rx_info_type);

int flow_object_get(bdmf_object_handle *flow_obj)
{
    int rc;

#if defined(PKTRUNNER_IMPL2)
    rc = rdpa_ucast_get(flow_obj);
#else
    rc = rdpa_ip_class_get(flow_obj);
#endif

    return rc;
}

#if defined(PKTRUNNER_IMPL2)

int ucast_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size);
static int __spdt_analyzer_flow_add_complete(bdmf_object_handle flow_obj, port_drv_priv_t *port, 
    int is_brcm_spdsvc, rdpa_ip_flow_info_t *ip_flow, bdmf_index *flow_index)
{
    /* Note for 63158 ASM platforms, set max_pkt_size=0 to trap SPDSVC control packet 
     * by reusing post-lookup max_pkt_size check/trap logic, and save runner fw code size and cycles */
    uint16_t max_pkt_size = 0;

    ip_flow->result.spdsvc = 1;

    /* don't have to set drop. It confuses with drop for other purpose.  SPDSVC
     * fields will handle it. */
    ip_flow->result.drop = 0;
#if defined(RDP_UFC)
    /*  *******   WAR  ********
     * __rdpa_port_max_pkt_size_get only works for BBH ports for now, hardcode MTU for WLAN interfaces */
    if (PORT_IS_WLAN(port))
    {
        max_pkt_size = BCM_MAX_PKT_LEN_MTU_BASED;
    }
    else
    {
        __rdpa_port_max_pkt_size_get(port_objects[PORT_OBJECT_VPORT_GET(port)], &max_pkt_size);
    }
#endif
    ip_flow->result.max_pkt_len = max_pkt_size;

    if (is_brcm_spdsvc)
    {
        strcpy((char *)ip_flow->result.cmd_list, CMD_STREAM);
#ifdef RDP_UFC
        ip_flow->result.cmd_list_data_length = CMD_STREAM_LENGTH + 1;
        ip_flow->result.cmd_list_length = ip_flow->result.cmd_list_data_length + CMD_NO_OP_LENGTH;

        ip_flow->result.cmd_list[4] = swap4bytes(OP1);
        ip_flow->result.cmd_list[5] = swap4bytes(OP2);
        ip_flow->result.cmd_list[6] = swap4bytes(OP3);
        ip_flow->result.cmd_list[7] = swap4bytes(OP3);
#endif
    }
    else
    {
#if CHIP_VER >= RDP_GEN_60
        int i;

        ip_flow->result.cmd_list_length = CMD_NO_OP_LENGTH;
        for (i = 0; i < ip_flow->result.cmd_list_length; i++)
        {
            if (i == 0)
                ip_flow->result.cmd_list[i] = swap4bytes(OP1);
            else if (i == 1)
                ip_flow->result.cmd_list[i] = swap4bytes(OP2);
            else
                ip_flow->result.cmd_list[i] = swap4bytes(OP3);
        }
#endif
    }
    return ucast_attr_flow_add(flow_obj, NULL, flow_index, ip_flow, sizeof(rdpa_ip_flow_info_t)); 
}

#else

extern int ip_class_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size);
static int __spdt_analyzer_flow_add_complete(bdmf_object_handle flow_obj, port_drv_priv_t *port, int is_brcm_spdsvc, rdpa_ip_flow_info_t *ip_flow, bdmf_index *flow_index)
{
    ip_flow->result.action = rdpa_forward_action_host;
    ip_flow->result.trap_reason = rdpa_cpu_rx_reason_udef_0;
    ip_flow->result.action_vec =  rdpa_fc_action_no_forward | rdpa_fc_action_spdsvc;

    return ip_class_attr_flow_add(flow_obj, NULL, flow_index, ip_flow, sizeof(rdpa_ip_flow_info_t)); 
}

#endif

static int __spdt_analyzer_flow_add(bdmf_object_handle flow_obj, uint8_t stream_idx,
    rdpa_spdsvc_analyzer_t *analyzer_p, bdmf_object_handle port_obj, int is_brcm_spdsvc)
{
    rdpa_ip_flow_info_t ip_flow = {};
    port_drv_priv_t *port;
    bdmf_index flow_index;
    bdmf_object_handle cpu_port_obj = port_objects[RDD_CPU0_VPORT]; 
    int rc;

    /* Create Unicast flows to match the UDP stream socket and drop packets */
    memset(&ip_flow, 0, sizeof(rdpa_ip_flow_info_t));

    BUG_ON(!cpu_port_obj);

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);

    ip_flow.key.src_ip = analyzer_p->remote_ip_addr;
    ip_flow.key.dst_ip = analyzer_p->local_ip_addr;
    ip_flow.key.prot = IPPROTO_UDP;
    ip_flow.key.src_port = analyzer_p->remote_port_nbr;
    ip_flow.key.dst_port = analyzer_p->local_port_nbr;
    ip_flow.key.dir = PORT_IS_WAN(port) ? rdpa_dir_ds : rdpa_dir_us;
    ip_flow.result.spdtest_stream_id = stream_idx;

    ip_flow.key.port_ingress_obj = port_obj;
    ip_flow.result.port_egress_obj = cpu_port_obj;

    rc = __spdt_analyzer_flow_add_complete(flow_obj, port, is_brcm_spdsvc, &ip_flow, &flow_index);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to create UDP Speed Test analyzer flow for rx_if=%s\n", port->name);
        return rc;
    }

    analyzer_p->flow_index[PORT_OBJECT_VPORT_GET(port)] = flow_index;

    BDMF_TRACE_INFO("Created UDP Speed Test analyzer flow: %s src_port=%u dst_port=%u, rx_if=%s, flow idx %d\n",
        PORT_IS_WAN(port) ? "DS" : "US", analyzer_p->remote_port_nbr, analyzer_p->local_port_nbr,
        port->name, (int)flow_index);

    return 0;
}

static int __spdt_analyzer_flow_delete(bdmf_object_handle flow_obj, bdmf_index flow_idx)
{
    int rc;

#if defined(PKTRUNNER_IMPL2)
    rc = rdpa_ucast_flow_delete(flow_obj, flow_idx);
#else
    rc = rdpa_ip_class_flow_delete(flow_obj, flow_idx);
#endif

    return rc;
}

void spdt_analyzer_flows_delete(bdmf_object_handle flow_obj, rdpa_spdsvc_analyzer_t *analyzer_p)
{
    rdd_vport_id_t idx;
    int rc;

    for (idx = RDPA_VPORT_FIRST; flow_obj && idx < PROJ_DEFS_NUMBER_OF_VPORTS; idx++)
    {
        /* Delete all created flows */
        if (analyzer_p->flow_index[idx] != BDMF_INDEX_UNASSIGNED)
        {
            rc = __spdt_analyzer_flow_delete(flow_obj, analyzer_p->flow_index[idx]);
            if (rc)
                BDMF_TRACE_ERR("Cannot delete flow (flow_index %ld) rc=%d", analyzer_p->flow_index[idx], rc);
        }
    }

    memset(analyzer_p, 0, sizeof(rdpa_spdsvc_analyzer_t));

    for (idx = RDPA_VPORT_FIRST; idx < PROJ_DEFS_NUMBER_OF_VPORTS; idx++)
        analyzer_p->flow_index[idx] = BDMF_INDEX_UNASSIGNED;
    rdd_ag_processing_spdtest_num_of_rx_flows_set(0);
}

#if defined(RDP_UFC_TUNNEL)
static int _spdt_analyzer_same_tunnel(rdpa_ip_flow_info_t *flow_info, rdpa_spdsvc_analyzer_t *analyzer_p)
{
    if (flow_info->key.src_ip.family == bdmf_ip_family_ipv4)
    {
        return !memcmp(&flow_info->key.src_ip.addr.ipv4, &analyzer_p->outer_remote_ip_addr.addr.ipv4,
                sizeof(flow_info->key.src_ip.addr.ipv4)) && 
            !memcmp(&flow_info->key.dst_ip.addr.ipv4, &analyzer_p->outer_local_ip_addr.addr.ipv4,
                sizeof(flow_info->key.dst_ip.addr.ipv4));
    }

    return !memcmp(&flow_info->key.src_ip.addr.ipv6, &analyzer_p->outer_remote_ip_addr.addr.ipv6,
        sizeof(flow_info->key.src_ip.addr.ipv6)) && 
        !memcmp(&flow_info->key.dst_ip.addr.ipv6, &analyzer_p->outer_local_ip_addr.addr.ipv6,
            sizeof(flow_info->key.dst_ip.addr.ipv6));
}

int spdt_analyzer_find_tunnel_offset(bdmf_object_handle ucast_obj, bdmf_index stream_idx,
    rdpa_spdsvc_analyzer_t *analyzer_p, uint8_t *packet_offset)
{
    int rc = -1;
    rdpa_ip_flow_info_t flow_info = {};
    bdmf_index rdpa_flow_idx = BDMF_INDEX_UNASSIGNED;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_obj);

    while (rdpa_flow_get_next(ucast->flow_idx_pool_p, &rdpa_flow_idx, RDPA_FLOW_TUPLE_L3) == 0)
    {
        rdpa_ucast_flow_get(ucast_obj, rdpa_flow_idx, &flow_info);

        if (flow_info.result.is_tunnel && _spdt_analyzer_same_tunnel(&flow_info, analyzer_p))
        {
            *packet_offset = flow_info.result.tunnel_inner_pkt_offset;
            rc = 0;
            break;
        }
    }

    return rc;
}
#endif

int spdt_analyzer_flows_add(bdmf_object_handle flow_obj, bdmf_index stream_idx, rdpa_spdsvc_analyzer_t *analyzer_p,
    int is_brcm_spdsvc)
{
    int rc;
    rdd_vport_id_t idx;
    uint8_t num_of_flows;
    port_drv_priv_t *port;
    bdmf_object_handle port_obj = NULL;
    uint8_t skip_bonded_vports[PROJ_DEFS_NUMBER_OF_VPORTS] = {};
#if defined(RDP_UFC_TUNNEL)
    uint8_t tunnel_inner_pkt_offset = 0;

    if (analyzer_p->is_tunnel && stream_idx == 0)
    {
        rc = spdt_analyzer_find_tunnel_offset(flow_obj, stream_idx, analyzer_p, &tunnel_inner_pkt_offset);
        if (rc)
            return rc;
    }
#endif

    /* only add speed test analyzer flow for one port in a bonding group */
    for (idx = RDD_BOND0_VPORT; idx <= RDD_BOND1_VPORT; idx++)
    {
        port_obj = _port_obj_get_by_vport(idx);
        if (port_obj)
        {
            struct bdmf_object *obj;
            bdmf_link_handle link;

            link = bdmf_get_next_us_link(port_obj, NULL);

            /* don't skip the first port in the bonding group */
            if (link)
                link = bdmf_get_next_us_link(port_obj, link);
            while (link)
            {
                obj = bdmf_us_link_to_object(link);
                port = (port_drv_priv_t *)bdmf_obj_data(obj);

                skip_bonded_vports[PORT_OBJECT_VPORT_GET(port)] = 1;
                link = bdmf_get_next_us_link(obj, link);
            }
        }
    }

    for (idx = RDPA_VPORT_FIRST, num_of_flows = 0; flow_obj && idx < PROJ_DEFS_NUMBER_OF_VPORTS; idx++)
    {
        if (skip_bonded_vports[idx])
            continue;

        port_obj = _port_obj_get_by_vport(idx);

        if (!port_obj)
            continue;

        port = (port_drv_priv_t *)bdmf_obj_data(port_obj);

        if (!port)
            continue;

        if (rdpa_port_is_created(idx) && 
            (PORT_IS_PON_OR_DSL(port) || PORT_IS_EMAC(port) || PORT_IS_WLAN(port) || PORT_IS_SF2_EMAC(port)))
        {
            rc = __spdt_analyzer_flow_add(flow_obj, (uint8_t)stream_idx, analyzer_p, port_obj, is_brcm_spdsvc);
            if (rc)
            {
                BDMF_TRACE_ERR("Cannot add flow port:%s> rc=%d\n", port->name, rc);
                spdt_analyzer_flows_delete(flow_obj, analyzer_p);
                return rc;
            }

            num_of_flows++;
        }
    }
#if defined(RDP_UFC_TUNNEL)
    if (num_of_flows && analyzer_p->is_tunnel && stream_idx == 0)
        udpspdtest_tunnel_offset_set(stream_idx, tunnel_inner_pkt_offset);
#endif
    rdd_ag_processing_spdtest_num_of_rx_flows_set(num_of_flows);

    return 0;
}

int spdt_so_mark_to_test_type(uint32_t so_mark)
{
    if (so_mark >= RDPA_UDPSPDTEST_SO_MARK_BASIC && so_mark < RDPA_UDPSPDTEST_SO_MARK_IPERF3)
        return SPDTEST_UDP_BASIC;
    if (so_mark >= RDPA_UDPSPDTEST_SO_MARK_IPERF3 && so_mark < RDPA_UDPSPDTEST_SO_MARK_LAST)
        return SPDTEST_UDP_IPERF3;
    return SPDTEST_NONE;
}


