/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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


#include "rdd.h"
#include "rdd_tcam_ic.h"
#include "rdd_data_structures_auto.h"
#include "rdp_drv_proj_cntr.h"
#include "rdd_ic_common.h"
#include "rdd_ag_processing.h"


/*
 * Static (constant) IC field info
 */
typedef struct rdd_tcam_field_info
{
    uint16_t offset;                    /* Byte offset from the source */
    uint16_t size;                      /* Field size */
    uint32_t mask;                      /* Field mask - only for fields <= 4 bytes */
    rdpa_ic_value field_id;             /* Field id */
} rdd_tcam_field_info_t;

/* IC table control block */
typedef struct rdd_tcam_table
{
    rdpa_ic_fields all_fields_mask;                             /* All used fields mask in table (US/DS) */
    uint16_t fields_usecount[RDPA_IC_LAST_KEY+1];               /* Counter for referenced field */
    uint16_t num_rules;
} rdd_tcam_table_t;

/* Field-info table. */
static const rdd_tcam_field_info_t rdd_tcam_fields[] =
{
    [RDPA_IC_DST_MAC] = { .offset = PARSER_IC_LKP_ENTRY_DA_CRC_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_DST_MAC },
    [RDPA_IC_GENERIC_1] = { .offset = PARSER_IC_LKP_ENTRY_DA_CRC_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_GENERIC_1 }, /* Override DST_MAC */
    [RDPA_IC_SRC_MAC] = { .offset = PARSER_IC_LKP_ENTRY_SA_CRC_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_SRC_MAC },
    [RDPA_IC_GENERIC_2] = { .offset = PARSER_IC_LKP_ENTRY_SA_CRC_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_GENERIC_2 }, /* Override SRC_MAC */
    [RDPA_IC_SRC_IP] = { .offset = PARSER_IC_LKP_ENTRY_SRC_IP_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_SRC_IP },
    [RDPA_IC_GENERIC_3] = { .offset = PARSER_IC_LKP_ENTRY_SRC_IP_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_GENERIC_3 }, /* Override SRC_IP */
    [RDPA_IC_DST_IP] = { .offset = PARSER_IC_LKP_ENTRY_DST_IP_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_DST_IP },
    [RDPA_IC_GENERIC_4] = { .offset = PARSER_IC_LKP_ENTRY_DST_IP_OFFSET, .size = 4, .mask = 0xffffffff, .field_id = RDPA_IC_GENERIC_4 }, /* Override DST_IP */
    [RDPA_IC_SRC_PORT] = { .offset = PARSER_IC_LKP_ENTRY_SRC_PORT_OFFSET, .size = 2, .mask = 0xffff, .field_id = RDPA_IC_SRC_PORT },
    [RDPA_IC_DST_PORT] = { .offset = PARSER_IC_LKP_ENTRY_DST_PORT_OFFSET, .size = 2, .mask = 0xffff, .field_id = RDPA_IC_DST_PORT },
    [RDPA_IC_ETHER_TYPE] = { .offset = PARSER_IC_LKP_ENTRY_ETHERNET_TYPE_OFFSET, .size = 2, .mask = 0xffff, .field_id = RDPA_IC_ETHER_TYPE},
    [RDPA_IC_IP_PROTOCOL] = { .offset = PARSER_IC_LKP_ENTRY_PROTOCOL_OFFSET, .size = 1, .mask = 0xff, .field_id = RDPA_IC_IP_PROTOCOL },
    [RDPA_IC_OUTER_TPID] =  { .offset = PARSER_IC_LKP_ENTRY_TPID_VLAN_0_OFFSET, .size = 1, .mask = 0xe0, .field_id = RDPA_IC_OUTER_TPID }, /* TPID VLAN 0 */
    [RDPA_IC_INNER_TPID] =  { .offset = PARSER_IC_LKP_ENTRY_TPID_VLAN_1_OFFSET, .size = 1, .mask = 0x1c, .field_id = RDPA_IC_INNER_TPID }, /* TPID VLAN 1 */
    [RDPA_IC_L3_PROTOCOL] = { .offset = PARSER_IC_LKP_ENTRY_IPV6_OFFSET, .size = 1, .mask = 0x03, .field_id = RDPA_IC_L3_PROTOCOL }, /* IPv6 + IPv4 */
    [RDPA_IC_OUTER_PBIT] = { .offset = PARSER_IC_LKP_ENTRY_OUTER_PBIT_OFFSET, .size = 1, .mask = 0xe0, .field_id = RDPA_IC_OUTER_PBIT },
    [RDPA_IC_INNER_PBIT] = { .offset = PARSER_IC_LKP_ENTRY_INNER_PBIT_OFFSET, .size = 1, .mask = 0xe0, .field_id = RDPA_IC_INNER_PBIT },
    [RDPA_IC_OUTER_CFI] = { .offset = PARSER_IC_LKP_ENTRY_OUTER_CFI_OFFSET, .size = 1, .mask = 0x10, .field_id = RDPA_IC_OUTER_CFI },
    [RDPA_IC_INNER_CFI] = { .offset = PARSER_IC_LKP_ENTRY_INNER_CFI_OFFSET, .size = 1, .mask = 0x10, .field_id = RDPA_IC_INNER_CFI },
#ifdef PARSER_BC_MC_SUPPORT
    [RDPA_IC_BC] = { .offset = PARSER_IC_LKP_ENTRY_BC_OFFSET, .size = 1, .mask = 0x40, .field_id = RDPA_IC_BC },
    [RDPA_IC_MC] = { .offset = PARSER_IC_LKP_ENTRY_MC_OFFSET, .size = 1, .mask = 0x20, .field_id = RDPA_IC_MC },
    [RDPA_IC_MC_L3] = { .offset = PARSER_IC_LKP_ENTRY_MC_L3_OFFSET, .size = 1, .mask = 0x80, .field_id = RDPA_IC_MC_L3 },
#endif
    [RDPA_IC_OUTER_VID] = { .offset = PARSER_IC_LKP_ENTRY_OUTER_VID_OFFSET, .size = 2, .mask = 0x0fff, .field_id = RDPA_IC_OUTER_VID },
    [RDPA_IC_INNER_VID] = { .offset = PARSER_IC_LKP_ENTRY_INNER_VID_OFFSET, .size = 2, .mask = 0x0fff, .field_id = RDPA_IC_INNER_VID },
    [RDPA_IC_TOS] = { .offset = PARSER_IC_LKP_ENTRY_TOS_OFFSET, .size = 1, .mask = 0xff, .field_id = RDPA_IC_TOS },
    [RDPA_IC_DSCP] = { .offset = PARSER_IC_LKP_ENTRY_TOS_OFFSET, .size = 1, .mask = 0xfc, .field_id = RDPA_IC_DSCP },
    [RDPA_IC_INGRESS_PORT] = { .offset = PARSER_IC_LKP_ENTRY_LOOKUP_PORT_OFFSET, .size = 1, .mask = 0xf8, .field_id = RDPA_IC_INGRESS_PORT },
    [RDPA_IC_NUM_OF_VLANS] = { .offset = PARSER_IC_LKP_ENTRY_VLANS_NUM_OFFSET, .size = 1, .mask = 0x07, .field_id = RDPA_IC_NUM_OF_VLANS },
    [RDPA_IC_SSID] = { .offset = PARSER_IC_LKP_ENTRY_GEM_SSID_OFFSET, .size = 1, .mask = 0x1f, .field_id = RDPA_IC_SSID },
    [RDPA_IC_GEM_FLOW] = { .offset = PARSER_IC_LKP_ENTRY_GEM_SSID_OFFSET, .size = 1, .mask = 0xff, .field_id = RDPA_IC_GEM_FLOW },
    [RDPA_IC_NETWORK_LAYER] = { .offset = PARSER_IC_LKP_ENTRY_NETWORK_LAYER_OFFSET, .size = 1, .mask = 0x10, .field_id = RDPA_IC_NETWORK_LAYER },
#if defined(GENERIC_CLASS_EXTRA_LKP)
    [RDPA_IC_GENERIC_CLASS_EXTRA_LKP] = { .offset = PARSER_IC_LKP_ENTRY_GENERIC_CLASS_EXTRA_LKP_OFFSET, .size = 1, .mask = 0x08, .field_id = RDPA_IC_GENERIC_CLASS_EXTRA_LKP},
#endif
    [RDPA_IC_IPV6_FLOW_LABEL] = { },
};

/* IC tables */
static rdd_tcam_table_t rdd_tcam_tables[RDD_TCAM_TABLE_CFG_TABLE_SIZE] = {};

static bdmf_boolean fw_initialized;

/******************************************************************************/
/*                                                                            */
/*                            Internal helpers                                */
/*                                                                            */
/******************************************************************************/

/* Prepare TCAM key and mask areas */
static bdmf_error_t _rdd_tcam_prepare_tcam_areas(rdp_tcam_key_area_t *tcam_key,
    rdp_tcam_key_area_t *tcam_mask)
{
    memset(tcam_key, 0, sizeof(rdp_tcam_key_area_t));
    memset(tcam_mask, 0, sizeof(rdp_tcam_key_area_t));

    return BDMF_ERR_OK;
}

/* Decrement field reference count. Return number of fields that are no longer referenced */
static int _rdd_tcam_unreference_fields(rdd_tcam_table_id table_id, rdpa_ic_fields fields, const rdpa_ic_key_t *rule_key, const uint8_t gen_indexes[])
{
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];
    int num_deleted = 0;
    rdpa_ic_value rdpa_fld;

    /* Go over fields in key mask and un-reference them.
     * If field becomes unused - command table should be rebuilt
     */
    while ((rdpa_fld = __builtin_ffsl(fields)) != 0)    /* __builtin_ffsl supports 64-bit input */
    {
        --rdpa_fld; /* 1-based --> 0-based */

        BUG_ON(!table->fields_usecount[rdpa_fld]);

        /* Reduce usecount. If field becomes unreferenced - update TCAM mask */
        --table->fields_usecount[rdpa_fld];
        if (!table->fields_usecount[rdpa_fld])
        {
            table->all_fields_mask &= ~(1UL << rdpa_fld);
            ++num_deleted;
        }
        fields &= ~(1UL << rdpa_fld);
    }
    return num_deleted;
}
/* Copy key field to tcam record and update mask */
static void _rdd_tcam_copy_field_to_tcam(rdd_tcam_table_id table_id,
    rdpa_ic_value rdpa_fld, const rdpa_ic_key_t *rule_key,
    rdp_tcam_key_area_t *tcam_key, rdp_tcam_key_area_t *tcam_mask)
{
    uint8_t rdd_fld_offset = rdd_tcam_fields[rdpa_fld].offset;
    uint8_t rdd_fld_size = rdd_tcam_fields[rdpa_fld].size;
    uint8_t *key = &tcam_key->b[rdd_fld_offset];
    uint8_t *mask = &tcam_mask->b[rdd_fld_offset];
    uint32_t ip_addr, mac_crc;

    RDD_TRACE("rdpa_ic_value = %d, rdd_fld_offset = %d, rdd_fld_size = %d\n", rdpa_fld, rdd_fld_offset, rdd_fld_size);

    /* Set mask for sizes 1, 2 and 4 */
    switch (rdd_fld_size)
    {
    case 1:
        *key = (*key & ~rdd_tcam_fields[rdpa_fld].mask);
        *mask = (*mask & ~rdd_tcam_fields[rdpa_fld].mask);
        break;
    case 2:
        *(uint16_t *)mask = cpu_to_be16(rdd_tcam_fields[rdpa_fld].mask);
        break;
    case 4:
        *(uint32_t *)mask = cpu_to_be32(rdd_tcam_fields[rdpa_fld].mask);
        break;
    default:
        break;
    }

    /* Set field value */
    switch (rdpa_fld)
    {
    case RDPA_IC_L3_PROTOCOL:
        /* other=0, IPv4=1, IPv6=2 */
        *key |= (rule_key->l3_protocol << PARSER_RESULTS_PARSER_IC_LKP_ENTRY_IPV4_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_IP_PROTOCOL:
        *key |= rule_key->protocol;
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_TOS:
        *key |= rule_key->tos;
        if (rule_key->tos_mask != 0)
            *mask |= rule_key->tos_mask;
        else
            *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_DSCP:
        /* shifted for FW (loads 1 byte) */
        *key |= (rule_key->dscp)<<2;
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_SRC_IP:
        if (rule_key->src_ip.family == bdmf_ip_family_ipv6)
            rdd_crc_ipv6_addr_calc(&rule_key->src_ip, &ip_addr);
        else
            ip_addr = rule_key->src_ip.addr.ipv4;
        
        *(uint32_t *)key = cpu_to_be32(ip_addr);
        if (!bdmf_ip_is_zero(&rule_key->src_ip_mask))
            *(uint32_t *)mask = cpu_to_be32(rule_key->src_ip_mask.addr.ipv4);
        break;

    case RDPA_IC_DST_IP:
        if (rule_key->dst_ip.family == bdmf_ip_family_ipv6)
            rdd_crc_ipv6_addr_calc(&rule_key->dst_ip, &ip_addr);
        else
            ip_addr = rule_key->dst_ip.addr.ipv4;
        
        *(uint32_t *)key = cpu_to_be32(ip_addr);
        if (!bdmf_ip_is_zero(&rule_key->dst_ip_mask))
            *(uint32_t *)mask = cpu_to_be32(rule_key->dst_ip_mask.addr.ipv4);
        break;

    case RDPA_IC_SRC_PORT:
        *(uint16_t *)key = cpu_to_be16(rule_key->src_port);
        if (rule_key->src_port_mask != 0)
            *(uint16_t *)mask = cpu_to_be16(rule_key->src_port_mask);
        break;

    case RDPA_IC_DST_PORT:
        *(uint16_t *)key = cpu_to_be16(rule_key->dst_port);
        if (rule_key->dst_port_mask != 0)
            *(uint16_t *)mask = cpu_to_be16(rule_key->dst_port_mask);
        break;

    case RDPA_IC_INGRESS_PORT:
        /* shifted for FW (loads 1 byte) */
        *key |= ((rule_key->reserved_ingress_rdd_vport) << PARSER_IC_LKP_ENTRY_LOOKUP_PORT_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_GEM_FLOW:
        *key |= (rule_key->gem_flow);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_OUTER_VID:
        *(uint16_t *)key = cpu_to_be16(rule_key->outer_vid);
        break;

    case RDPA_IC_INNER_VID:
        *(uint16_t *)key = cpu_to_be16(rule_key->inner_vid);
        break;

    case RDPA_IC_OUTER_PBIT:
        *key |= ((rule_key->outer_pbits) << PARSER_IC_LKP_ENTRY_OUTER_PBIT_F_OFFSET_MOD8);
        if (rule_key->outer_pbits_mask != 0)
            *mask |= (rule_key->outer_pbits_mask << PARSER_IC_LKP_ENTRY_OUTER_PBIT_F_OFFSET_MOD8);
        else
            *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_INNER_PBIT:
        *key |= (rule_key->inner_pbits << PARSER_IC_LKP_ENTRY_INNER_PBIT_F_OFFSET_MOD8);
        if (rule_key->inner_pbits_mask != 0)
            *mask |= (rule_key->inner_pbits_mask << PARSER_IC_LKP_ENTRY_INNER_PBIT_F_OFFSET_MOD8);
        else
            *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_OUTER_CFI:
        *key |=  (rule_key->outer_cfi << PARSER_IC_LKP_ENTRY_OUTER_CFI_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_INNER_CFI:
        *key |= (rule_key->inner_cfi << PARSER_IC_LKP_ENTRY_INNER_CFI_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

#ifdef PARSER_BC_MC_SUPPORT
    case RDPA_IC_BC:
        *key |=  (rule_key->bc << PARSER_IC_LKP_ENTRY_BC_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_MC:
        *key |=  (rule_key->mc << PARSER_IC_LKP_ENTRY_MC_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_MC_L3:
        *key |=  (rule_key->mc_l3 << PARSER_IC_LKP_ENTRY_MC_L3_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;  
#endif

    case RDPA_IC_NUM_OF_VLANS:
        *key |= (rule_key->number_of_vlans << PARSER_IC_LKP_ENTRY_VLANS_NUM_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_OUTER_TPID:
        *key |= (rule_key->outer_tpid_idx << PARSER_IC_LKP_ENTRY_TPID_VLAN_0_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_INNER_TPID:
        *key |= (rule_key->inner_tpid_idx << PARSER_IC_LKP_ENTRY_TPID_VLAN_1_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_DST_MAC:
        rdd_crc_mac_addr_calc(&rule_key->dst_mac, &mac_crc);
        *(uint32_t *)key = cpu_to_be32(mac_crc);
        break;

    case RDPA_IC_SRC_MAC:
        rdd_crc_mac_addr_calc(&rule_key->src_mac, &mac_crc);
        *(uint32_t *)key = cpu_to_be32(mac_crc);
        break;

    case RDPA_IC_ETHER_TYPE:
        *(uint16_t *)key = cpu_to_be16(rule_key->etype);
        break;

    case RDPA_IC_SSID:
        *key |= (rule_key->ssid);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

    case RDPA_IC_NETWORK_LAYER:
        *key |= (rule_key->network_layer << PARSER_IC_LKP_ENTRY_NETWORK_LAYER_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;

#if defined(GENERIC_CLASS_EXTRA_LKP)
    case RDPA_IC_GENERIC_CLASS_EXTRA_LKP:
        *key |= (rule_key->reserved_generic_class_extra_lkp << PARSER_IC_LKP_ENTRY_GENERIC_CLASS_EXTRA_LKP_F_OFFSET_MOD8);
        *mask |= rdd_tcam_fields[rdpa_fld].mask;
        break;
#endif

    case RDPA_IC_GENERIC_1:
        *(uint32_t *)key = cpu_to_be32(rule_key->generic_key_1);
        if (rule_key->generic_mask != 0)
        {
            *(uint32_t *)mask = cpu_to_be32(rule_key->generic_mask);
        }
        break;

    case RDPA_IC_GENERIC_2:
        *(uint32_t *)key = cpu_to_be32(rule_key->generic_key_2);
        if (rule_key->generic_mask_2 != 0)
        {
            *(uint32_t *)mask = cpu_to_be32(rule_key->generic_mask_2);
        }
        break;

    case RDPA_IC_GENERIC_3:
        *(uint32_t *)key = cpu_to_be32(rule_key->generic_key_3);
        if (rule_key->generic_mask_3 != 0)
        {
            *(uint32_t *)mask = cpu_to_be32(rule_key->generic_mask_3);
        }
        break;

    case RDPA_IC_GENERIC_4:
        *(uint32_t *)key = cpu_to_be32(rule_key->generic_key_4);
        if (rule_key->generic_mask_4 != 0)
        {
            *(uint32_t *)mask = cpu_to_be32(rule_key->generic_mask_4);
        }
        break;

    case RDPA_IC_ANY:
        break;

    case RDPA_IC_IPV6_FLOW_LABEL:
        BDMF_TRACE_ERR("Unsupported field %d\n", rdpa_fld);
        break;

    default:
        BDMF_TRACE_ERR("Unexpected field %d\n", rdpa_fld);
        break;
    }
}

bdmf_error_t verify_fields(rdpa_ic_fields rule_mask, rdpa_ic_fields table_mask, rdpa_ic_fields f1_mask, rdpa_ic_fields f2_mask)
{
    if (((rule_mask & f1_mask) && (rule_mask & f2_mask)) ||
        ((rule_mask & f1_mask) && (table_mask & f2_mask)) ||
        ((table_mask & f1_mask) && (rule_mask & f2_mask)))
        return BDMF_ERR_PARM;
    return BDMF_ERR_OK;
}
/* Verify tcam rule is acceptable */
bdmf_error_t rdd_tcam_rule_verify(rdpa_ic_fields rule_mask, rdpa_ic_fields table_mask, const rdpa_ic_key_t *rule_key)
{
    /* Parameter validation */
    if (!rule_mask || !rule_key)
    {
        return BDMF_ERR_PARM;
    }

    /* Unsupported options in new tcam parser key */
    if (!bdmf_mac_is_zero(&rule_key->src_mac_mask) || !bdmf_mac_is_zero(&rule_key->dst_mac_mask))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure mac address with mask. Please use generic fields instead!\n");
    if (((rule_key->dst_ip.family == bdmf_ip_family_ipv6) && !bdmf_ip_is_zero(&rule_key->dst_ip_mask)) ||
        ((rule_key->src_ip.family == bdmf_ip_family_ipv6) && !bdmf_ip_is_zero(&rule_key->src_ip_mask)))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure ipv6 address with mask. Please use generic fields instead!\n");
    if (rule_key->ipv6_flow_label)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure ipv6_flow_label. Please use generic fields instead!\n");

    /* Overidden fields that can't be configured at the same table (Direction) */
    if (verify_fields(rule_mask, table_mask, RDPA_IC_MASK_GEM_FLOW, RDPA_IC_MASK_SSID))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure gem_flow and ssid fields on the same table!\n");
    if (verify_fields(rule_mask, table_mask, RDPA_IC_MASK_GENERIC_1, RDPA_IC_MASK_DST_MAC))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_1 and dst_mac fields on the same table!\n");
    if (verify_fields(rule_mask, table_mask, RDPA_IC_MASK_GENERIC_2, RDPA_IC_MASK_SRC_MAC))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_2 and src_mac fields on the same table!\n");
    if (verify_fields(rule_mask, table_mask, RDPA_IC_MASK_GENERIC_3, RDPA_IC_MASK_SRC_IP))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_3 and src_ip fields on the same table!\n");
    if (verify_fields(rule_mask, table_mask, RDPA_IC_MASK_GENERIC_4, RDPA_IC_MASK_DST_IP))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_4 and dst_ip fields on the same table!\n");

    return BDMF_ERR_OK;
}


/* Udpate manual enable bit in TCAM table_cfg */
bdmf_error_t rdd_update_tcam_table_cfg(uint32_t table_id, rdpa_ic_fields all_fields_mask)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    RDD_TRACE("all_fields_mask = 0x%lx\n", (long unsigned)all_fields_mask);
    rc = rdd_ag_processing_tcam_table_cfg_table_generic_1_set(table_id, (all_fields_mask & RDPA_IC_MASK_GENERIC_1) >> RDPA_IC_GENERIC_1);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_generic_2_set(table_id, (all_fields_mask & RDPA_IC_MASK_GENERIC_2) >> RDPA_IC_GENERIC_2);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_generic_3_set(table_id, (all_fields_mask & RDPA_IC_MASK_GENERIC_3) >> RDPA_IC_GENERIC_3);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_generic_4_set(table_id, (all_fields_mask & RDPA_IC_MASK_GENERIC_4) >> RDPA_IC_GENERIC_4);

    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_ingress_port_set(table_id, (all_fields_mask & RDPA_IC_MASK_INGRESS_PORT) >> RDPA_IC_INGRESS_PORT);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_gem_set(table_id, (all_fields_mask & RDPA_IC_MASK_GEM_FLOW) >> RDPA_IC_GEM_FLOW);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_network_layer_set(table_id, (all_fields_mask & RDPA_IC_MASK_NETWORK_LAYER) >> RDPA_IC_NETWORK_LAYER);
    rc = rc ? rc : rdd_ag_processing_tcam_table_cfg_table_ssid_set(table_id, (all_fields_mask & RDPA_IC_MASK_SSID) >> RDPA_IC_SSID);

    return rc;
}

/******************************************************************************/
/*                                                                            */
/*                            External interface                              */
/*                                                                            */
/******************************************************************************/

bdmf_error_t rdd_tcam_get_num_rules(rdd_tcam_table_id table_id, uint16_t *num_rules)
{
     if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES)
        return BDMF_ERR_PARM;
     *num_rules = rdd_tcam_tables[table_id].num_rules;
     return BDMF_ERR_OK;
}

bdmf_error_t rdd_tcam_get_all_fields(rdd_tcam_table_id table_id, rdpa_ic_fields *all_fields)
{
     if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES)
        return BDMF_ERR_PARM;
     *all_fields = rdd_tcam_tables[table_id].all_fields_mask;

     return BDMF_ERR_OK;
}

static bdmf_error_t _rdd_tcam_prepare_tcam_data(
    rdd_tcam_table_id table_id,
    bdmf_boolean update_table,
    uint64_t key_mask,
    const rdpa_ic_key_t *rule_key,
    rdp_tcam_key_area_t *tcam_key,
    rdp_tcam_key_area_t *tcam_mask)
{
    bdmf_error_t rc;
    rdpa_ic_value rdpa_fld;
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];
    int offset = 0;

    rc = _rdd_tcam_prepare_tcam_areas(tcam_key, tcam_mask);
    if (rc)
        return rc;

    /* Go over active fields. */
    for (offset = 0; offset < 64; offset += 32)
    {
        uint32_t key_mask32 = (uint32_t) key_mask;
        while ((rdpa_fld = __builtin_ffsl(key_mask32)) != 0)  /* __builtin_ffsl doest not supports 64-bit input on all platforms */
        {
            --rdpa_fld; /* 1-based --> 0-based */
            rdpa_fld += offset;

            /* sanity value */
            if (rdpa_fld > RDPA_IC_LAST_KEY)
            {
                BDMF_TRACE_ERR("rdpa_fld %u is insane.\n", rdpa_fld);
                rc = BDMF_ERR_PARM;
                break;
            }

            /* Copy field data into TCAM record */
            _rdd_tcam_copy_field_to_tcam(table_id, rdpa_fld, rule_key, tcam_key, tcam_mask);

            if (update_table)
            {
                table->all_fields_mask |= (1UL << rdpa_fld);
                ++table->fields_usecount[rdpa_fld];
            }

            key_mask32 &= (key_mask32 - 1);
        }
        key_mask >>= 32;
    }

    return rc;
}

/* Add ingress classification rule */
bdmf_error_t rdd_tcam_rule_add(
    rdd_tcam_table_id table_id,
    rdpa_filter_location_t location,
    rdpa_ic_fields rule_key_mask,
    const uint8_t gen_indexes[],    
    const rdpa_ic_key_t *rule_key,
    rdp_tcam_key_area_t *tcam_key,
    rdp_tcam_key_area_t *tcam_mask)
{
    bdmf_error_t rc;
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];

    RDD_BTRACE("table_id = %d, rule_key_mask = %llx, rule_key = %p, tcam_key = %p, tcam_mask = %p\n",
        table_id, (unsigned long long) rule_key_mask, rule_key, tcam_key, tcam_mask);

    /* Parameter validation */
    if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES    ||
        !rule_key_mask                               ||
        !rule_key                                    ||
        !tcam_key                                    ||
        !tcam_mask)
    {
        return BDMF_ERR_PARM;
    }

    /* Verify fields combination is valid */
    rc = rdd_tcam_rule_verify(rule_key_mask, table->all_fields_mask, rule_key);
    if (rc)
        return rc;

    /* If 1st call - init TCAM driver in 256 bit mode (default) */
    if (!fw_initialized)
    {
        drv_tcam_mode_set(RDP_TCAM_KEY_256);
        fw_initialized = 1;
    }

    rc = _rdd_tcam_prepare_tcam_data(table_id, 1, rule_key_mask, rule_key, tcam_key, tcam_mask);
    if (rc)
        return rc;

    rc = rdd_update_tcam_table_cfg(table_id, table->all_fields_mask);
    if (!rc)
        table->num_rules++;

#if defined(GENERIC_CLASS_EXTRA_LKP)
    if (!rc && location == RDPA_ALL_TRAFFIC_RX)
    {
        RDD_SYSTEM_CONFIGURATION_ENTRY_GENERIC_CLASS_EXTRA_LKP_ENABLE_WRITE_G(1,
            RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    }
#endif

    return rc;
}


/* Get low-level TCAM key and mask for existing rule. */
bdmf_error_t rdd_tcam_rule_key_get(
    rdd_tcam_table_id        table_id,
    rdpa_filter_location_t   location,
    rdpa_ic_fields           rule_key_mask,
    const uint8_t            gen_indexes[],
    const rdpa_ic_key_t     *rule_key,
    rdp_tcam_key_area_t     *tcam_key,
    rdp_tcam_key_area_t     *tcam_mask)
{
    RDD_BTRACE("table_id = %d, rule_key_mask = %lux, rule_key = %px, tcam_key = %px, tcam_mask = %px\n",
        table_id, (long unsigned)rule_key_mask, rule_key, tcam_key, tcam_mask);

    /* Parameter validation */
    if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES    ||
        !rule_key_mask                               ||
        !rule_key                                    ||
        !tcam_key                                    ||
        !tcam_mask)
    {
        return BDMF_ERR_PARM;
    }

    return _rdd_tcam_prepare_tcam_data(table_id, 0, rule_key_mask, rule_key, tcam_key, tcam_mask);
}


/* Delete ingress classification rule */
bdmf_error_t rdd_tcam_rule_delete(
    rdd_tcam_table_id        table_id,
    rdpa_filter_location_t   location,
    rdpa_ic_fields           rule_key_mask,
    const rdpa_ic_key_t      *rule_key,
    const uint8_t            gen_indexes[])
{
    int delete_commands;
    bdmf_error_t rc = BDMF_ERR_OK;
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];

    RDD_BTRACE("table_id = %d, rule_key_mask = %lux\n", table_id, (long unsigned)rule_key_mask);
    /* Parameter validation */
    if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES ||
        !rule_key_mask                            ||
        !gen_indexes)
    {
        return BDMF_ERR_PARM;
    }

    /* Reduce field reference count. Fields that are no longer referenced are removed from TCAM mask */
    delete_commands = _rdd_tcam_unreference_fields(table_id, rule_key_mask, rule_key, gen_indexes);

    /* Rebuild and apply command table if needed */
    if (delete_commands)
    {
        /* Rebuild command table */
        rc = rdd_update_tcam_table_cfg(table_id, rdd_tcam_tables[table_id].all_fields_mask);
        if (!rc)
            table->num_rules--;

#if defined(GENERIC_CLASS_EXTRA_LKP)
        if (!rc && location == RDPA_ALL_TRAFFIC_RX && table->num_rules == 0)
        {
            RDD_SYSTEM_CONFIGURATION_ENTRY_GENERIC_CLASS_EXTRA_LKP_ENABLE_WRITE_G(0,
                RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
        }
#endif
    }

    return rc;
}

/* Set generic key configuration */
bdmf_error_t rdd_tcam_generic_key_set(
    rdd_tcam_table_id                   table_id,
    uint8_t                             gen_index,
    const rdpa_ic_gen_rule_cfg_t       *cfg)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if (cfg->mask != 0)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Parameter \"mask\" unsupported. Use \"generic_mask\" of flow \"key\" parameter instead.\n");

#if defined(GENERIC_CLASS_EXTRA_LKP)
    gen_index += table_id * 4;
#endif

    RDD_TRACE("===>>> gen_index = %d, layer = %d, offset = %d\n", gen_index, cfg->type, cfg->offset);

    rc = rdd_ag_processing_tcam_generic_fields_layer_set(gen_index, cfg->type);
    rc = rc ? rc : rdd_ag_processing_tcam_generic_fields_offset_set(gen_index, cfg->offset);

    return rc;
}


/* Get generic key configuration */
bdmf_error_t rdd_tcam_generic_key_get(
    rdd_tcam_table_id                   table_id,
    uint8_t                             gen_index,
    rdpa_ic_gen_rule_cfg_t             *cfg)
{
    return BDMF_ERR_OK;
}

void rdd_tcam_ic_result_entry_compose(uint16_t index, const rdd_ic_context_t *ctx, uint8_t *entry)
{
    RDD_BTRACE("index = %d, ctx = %px, entry = %px\n", index, ctx, entry);
    RDD_TRACE("ctx values to be used = { priority = %d, tx_flow = %d }\n",
        ctx->priority, ctx->tx_flow);
    rdd_ic_result_entry_compose(index, ctx, entry);
}

