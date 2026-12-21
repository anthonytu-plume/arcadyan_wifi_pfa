/*
* <:copyright-BRCM:2020:proprietary:standard
*
*    Copyright (c) 2020 Broadcom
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
#include "rdpa_common.h"
#include "rdpa_api.h"
#include "rdpa_mcast_basic.h"

/* Prototype for missing-prototype warning */
int is_mcast_key_field_visible_by_method(rdpa_iptv_lookup_method lookup_method, struct bdmf_attr *field);
int is_mcast_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, struct bdmf_aggr_type *aggr, struct bdmf_attr *field);
int is_mcast_channel_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, struct bdmf_aggr_type *aggr, struct bdmf_attr *field);
int mcast_flow_key_vlan_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size);

extern rdpa_iptv_lookup_method g_iptv_method;
#define mcast_lookup_method g_iptv_method


int is_mcast_key_field_visible_by_method(rdpa_iptv_lookup_method lookup_method, struct bdmf_attr *field)
{
#if defined(BCM_PON_XRDP)
    if (!strcmp(field->name, "gr_mac"))
        return (lookup_method == iptv_lookup_method_mac || lookup_method == iptv_lookup_method_mac_vid) ? 1 : 0;
    if (!strcmp(field->name, "gr_ip") || !strcmp(field->name, "group_ip"))
        return (lookup_method == iptv_lookup_method_mac || lookup_method == iptv_lookup_method_mac_vid) ? 0 : 1;
    if (!strcmp(field->name, "src_ip"))
        return (lookup_method == iptv_lookup_method_group_ip_src_ip_vid || lookup_method == iptv_lookup_method_group_ip_src_ip) ? 1 : 0;
    if (!strcmp(field->name, "outer_vlan_id") || !strcmp(field->name, "vid"))
        return (lookup_method == iptv_lookup_method_group_ip_src_ip_vid || lookup_method == iptv_lookup_method_mac_vid) ? 1 : 0;
    return 1;
#else
    /* mcast object key = group_ip/ and group_ip+src_ip/ */
    /* mcast_whitelist object key = group_ip+src_ip+vid/ and NA/ */
    if (!strcmp(field->name, "gr_ip") || !strcmp(field->name, "group_ip"))
        return 1;
    if (!strcmp(field->name, "src_ip"))
        return 1;
    if (!strcmp(field->name, "outer_vlan_id"))
        return 1;
    return 0;
#endif
}

int is_mcast_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    return is_mcast_key_field_visible_by_method(mcast_lookup_method, field);
}

int is_mcast_channel_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    if (!strcmp(field->name, "vid"))
        return 0;
    return is_mcast_key_field_visible_by_method(mcast_lookup_method, field);
}

/* IPTV channel key*/
struct bdmf_aggr_type iptv_channel_key_type =
{
    .name = "channel_key", .struct_name = "rdpa_iptv_channel_key_t", .help = "IPTV channel key",
    .size = sizeof(rdpa_iptv_channel_key_t),
    .fields = (struct bdmf_attr[])
    {
#if defined(BCM_PON_XRDP)
        { .name = "gr_mac", .help = "Group MAC address", .type = bdmf_attr_ether_addr, .size = sizeof(bdmf_mac_t),
            .offset = offsetof(rdpa_iptv_channel_key_t, mcast_group.mac)
        },
#endif
        { .name = "group_ip", .help = "Group IPv4/IPv6 address", .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
            .offset = offsetof(rdpa_iptv_channel_key_t, mcast_group.l3.gr_ip)
        },
        { .name = "src_ip", .help = "Source IPv4/IPv6 address", .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
            .offset = offsetof(rdpa_iptv_channel_key_t, mcast_group.l3.src_ip)
        },
        { .name = "vid", .help = "VID", .type = bdmf_attr_number, .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_iptv_channel_key_t, vid)
        },
        { .name = "port_ingress_obj", .help = "Port object handle - RX interface for Multi Wan only", .size = sizeof(bdmf_object_handle), 
            .ts.ref_type_name = "port", .flags = BDMF_ATTR_NO_REF_USE,
            .type = bdmf_attr_object, .offset = offsetof(rdpa_iptv_channel_key_t, port_ingress_obj),
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(iptv_channel_key_type);

int mcast_flow_key_vlan_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
    uint32_t size)
{
    uint32_t vlan = *(uint32_t *)val;

    snprintf(sbuf, size, "0x%x", vlan & 0xFFFF);

    return 0;
}

/*  ip_flow_key aggregate type */
struct bdmf_aggr_type fc_mcast_flow_key_type = {
    .name = "fc_mcast_flow_key", .struct_name = "rdpa_fc_mcast_flow_key_t",
    .help = "Multicast Flow Key", .size = sizeof(rdpa_fc_mcast_flow_key_t),
    .fields = (struct bdmf_attr[])
    {
        /* To be translated to hash key internally; fields in HASH filtered by iptv lookup method */
        { .name = "channel_key", .help = "Channel Key (L2 / L3 + optional VID)", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "channel_key", .offset = offsetof(rdpa_fc_mcast_flow_key_t, key),
            .is_field_visible = is_mcast_channel_key_field_visible, .size = sizeof(rdpa_iptv_channel_key_t),
        },
        { .name = "entry_idx", .help = "Client entry index (0 for master entry)", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, entry_idx),
            .min_val = 0, .max_val = 254,
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "num_vlan_tags", .help = "Number of VLAN Tags", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, num_vlan_tags),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "outer_vlan_id", .help = "Outer VLAN (VID + PBIT, 0 if untagged)", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, outer_vlan),
            .flags = BDMF_ATTR_UNSIGNED, .val_to_s = mcast_flow_key_vlan_val_to_s,
        },
        { .name = "inner_vlan_id", .help = "Inner VLAN ID (VID + PBIT, 0 if untagged)", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, inner_vlan),
            .flags = BDMF_ATTR_UNSIGNED , .val_to_s = mcast_flow_key_vlan_val_to_s,
        },
        { .name = "etype", .help = "Ethertype", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, etype),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT,
        },
        { .name = "tos", .help = "Desired TOS fields (DSCP/TOS), defined by global L3 mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fc_mcast_flow_key_t, tos),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT,
        },
        { .name = "port_ingress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle), 
            .ts.ref_type_name = "port", .flags = BDMF_ATTR_NO_REF_USE,
            .type = bdmf_attr_object, .offset = offsetof(rdpa_fc_mcast_flow_key_t, port_ingress_obj),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(fc_mcast_flow_key_type);


