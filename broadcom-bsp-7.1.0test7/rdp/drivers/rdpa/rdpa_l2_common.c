/*
* <:copyright-BRCM:2013-2017:proprietary:standard
* 
*    Copyright (c) 2013-2017 Broadcom 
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

#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include "rdpa_port_int.h"

/*  l2_flow_key aggregate type */
struct bdmf_aggr_type l2_flow_key_type = {
    .name = "l2_flow_key", .struct_name = "rdpa_l2_flow_key_t",
    .size = sizeof(rdpa_l2_flow_key_t),
    .help = "L2 Flow Key",
    .fields = (struct bdmf_attr[]) 
    {
        {.name = "src_mac", .help = "Source MAC address", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_l2_flow_key_t, src_mac)
        },
        {.name = "dst_mac", .help = "Destinantion MAC address", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_l2_flow_key_t, dst_mac)
        },
        {.name = "vtag0", .help = "VLAN Tag 0",
            .type = bdmf_attr_number, .size = sizeof(uint32_t), .offset = offsetof(rdpa_l2_flow_key_t, vtag0),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        {.name = "vtag1", .help = "VLAN Tag 1",
            .type = bdmf_attr_number, .size = sizeof(uint32_t), .offset = offsetof(rdpa_l2_flow_key_t, vtag1),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        {.name = "vtag_num", .help = "Number of VLAN Tags", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, vtag_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "eth_type", .help = "Ether Type", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, eth_type),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        {.name = "tos", .help = "ToS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, tos),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        {.name = "dir", .help = "Traffic direction",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_traffic_dir_enum_table,
            .size = sizeof(rdpa_traffic_dir), .offset = offsetof(rdpa_l2_flow_key_t, dir)
        },
        { .name = "port_ingress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
          .type = bdmf_attr_object, .flags = BDMF_ATTR_NO_REF_USE, .offset = offsetof(rdpa_l2_flow_key_t, port_ingress_obj),
        },
        { .name = "wan_flow", .help = "WAN Flow, used if ingress interface is WAN", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, wan_flow),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "client_idx", .help = "L2 flooding client index (0 master or ignore)", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, client_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tcp_pure_ack", .help = "TCP pure ACK flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, tcp_pure_ack),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_llc_snap", .help = "is LLC/SNAP flow flag", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, is_llc_snap),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
        {.name = "ctx_ext", .help = "Context Extended to another flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_key_t, is_ctx_ext),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(l2_flow_key_type);

const bdmf_attr_enum_table_t rdpa_l2_flow_key_exclude_enum_table =
{
    .type_name = "l2_flow_key_exclude", .help = "Key field to be excluded from L2 flow key",
    .values = {
        {"ecn", rdpa_l2_flow_key_exclude_ecn},
        {"dscp", rdpa_l2_flow_key_exclude_dscp},
        {"dei", rdpa_l2_flow_key_exclude_dei},
        {NULL, 0}
    }
};

/* TODO move this protoype to appropriate header file. moving to rdpa_l2_common.h is causing
 *  dependecy on bdmf_dev.h for bmdf_attr
 *  fix for missing prototype
 */
int l2_flow_key_is_field_visible(rdpa_l2_flow_key_t *key, struct bdmf_attr *field,
    rdpa_l2_flow_key_exclude_fields_t key_exclude_fields);

int l2_flow_key_is_field_visible(rdpa_l2_flow_key_t *key, struct bdmf_attr *field,
    rdpa_l2_flow_key_exclude_fields_t key_exclude_fields)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(key->port_ingress_obj);
    /* Don't display TOS is both ECN and DSCP are exclude */
    if (!strcmp(field->name, "tos") &&
        (key_exclude_fields & rdpa_l2_flow_key_exclude_ecn_field) &&
        (key_exclude_fields & rdpa_l2_flow_key_exclude_dscp_field))
    {
        return 0;
    }

    if (!strcmp(field->name, "vtag0") && !key->vtag_num)
        return 0;

    if (!strcmp(field->name, "vtag1") && key->vtag_num < 2) 
        return 0;

    if (!strcmp(field->name, "lookup_port") && bdmf_global_trace_level < bdmf_trace_level_debug)
        return 0;

    if (!strcmp(field->name, "ssid") && (port->type != rdpa_port_wlan))
        return 0;

    if (!strcmp(field->name, "wan_flow") && PORT_IS_WAN(port))
        return 0;

    return 1;
}

