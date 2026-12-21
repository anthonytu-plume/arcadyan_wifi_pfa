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
#include "rdp_drv_parser.h"

static bdmf_error_t rdd_tcam_rule_verify(rdpa_ic_fields rule_mask, const rdpa_ic_key_t *rule_key);
static bdmf_error_t verify_fields(rdpa_ic_fields rule_mask, rdpa_ic_fields table_mask, rdpa_ic_fields f1_mask, rdpa_ic_fields f2_mask);

/* Master key nibbles reserved for manual fields */
#define RDD_IC_RESERVED_NIBBLES     0

static bdmf_boolean rdd_ic_initialized;

/*
 * Static (constant) IC field info
 */
typedef struct rdd_tcam_field_info
{
    uint16_t nibble_offset;             /* Nibble offset from the source */
    uint16_t nibble_size;               /* Field size in nibbles */
    uint32_t mask;                      /* Field mask */
    uint8_t bit_size;                   /* For bit fields */
    uint8_t bit_shift;                  /* For bit fields */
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
static rdd_tcam_field_info_t rdd_tcam_fields[] =
{
    [RDPA_IC_DST_MAC] = { },
    [RDPA_IC_GENERIC_1] = { }, /* Override DST_MAC */
    [RDPA_IC_SRC_MAC] = { },
    [RDPA_IC_GENERIC_2] = { }, /* Override SRC_MAC */
    [RDPA_IC_DST_IP] = { },
    [RDPA_IC_GENERIC_3] = { }, /* Override DST_IP */
    [RDPA_IC_SRC_IP] = { },
    [RDPA_IC_GENERIC_4] = { }, /* Override SRC_IP */
    [RDPA_IC_SRC_PORT] = { },
    [RDPA_IC_DST_PORT] = { },
    [RDPA_IC_ETHER_TYPE] = { },
    [RDPA_IC_IP_PROTOCOL] = { },
    [RDPA_IC_OUTER_TPID] =  { .bit_size = 3 }, /* TPID VLAN 0 */
    [RDPA_IC_INNER_TPID] =  { .bit_size = 3 }, /* TPID VLAN 1 */
    [RDPA_IC_L3_PROTOCOL] = { .bit_size = 2 }, /* IPv6 + IPv4 */
    [RDPA_IC_OUTER_PBIT] = { .bit_shift = 1, .bit_size = 3 },
    [RDPA_IC_INNER_PBIT] = { .bit_shift = 1, .bit_size = 3 },
    [RDPA_IC_OUTER_CFI] = { .bit_size = 1 },
    [RDPA_IC_INNER_CFI] = { .bit_size = 1 },
    [RDPA_IC_NUM_OF_VLANS] = { .bit_size = 3 },
    [RDPA_IC_BC] = { .bit_size = 1, .bit_shift = 2 },
    [RDPA_IC_MC] = { .bit_size = 1, .bit_shift = 1 },
    [RDPA_IC_MC_L3] = { .bit_size = 1, .bit_shift = 3 },
    [RDPA_IC_OUTER_VID] = { .bit_size = 12 },
    [RDPA_IC_INNER_VID] = { .bit_size = 12 },
    [RDPA_IC_TOS] = { },
    [RDPA_IC_DSCP] = { .bit_size = 6, .bit_shift = 2},
    [RDPA_IC_INGRESS_PORT] = { },
    [RDPA_IC_GEM_FLOW] = { .bit_size = 8 },
    [RDPA_IC_SSID] = { .bit_size = 5},
};

/* IC tables */
static rdd_tcam_table_t rdd_tcam_tables[RDD_TCAM_MAX_TABLES] = {};
static rdpa_ic_fields all_tables_all_fields_mask;
static rdpa_ic_fields all_parser_key_fields_mask;

static bdmf_error_t rdd_update_parser_key_structure(void);

/******************************************************************************/
/*                                                                            */
/*                            Internal helpers                                */
/*                                                                            */
/******************************************************************************/

/* Prepare TCAM key and mask areas */
static bdmf_error_t _rdd_tcam_prepare_tcam_areas(rdp_tcam_key *tcam_key,
    rdp_tcam_key *tcam_mask)
{
    memset(tcam_key, 0, sizeof(rdp_tcam_key));
    memset(tcam_mask, 0, sizeof(rdp_tcam_key));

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

/* Copy raw field value into tcam key and mask areas 
 * 
 * This function maps a field value/mask (in nibbles) to the appropriate byte positions
 * in the TCAM key/mask arrays. A nibble is 4 bits (half a byte).
 * 
 * The algorithm processes nibbles from most significant to least significant (right to left),
 * placing each nibble in its designated position within the byte array.
 */
static void _rdd_tcam_copy_field_to_tcam_key_area(const rdd_tcam_field_info_t *field_info, 
    uint32_t value, uint32_t mask, rdp_tcam_key *tcam_key, rdp_tcam_key *tcam_mask)
{
    int nibble_idx;
    
    /* Process nibbles from last to first to handle values shorter than a byte */
    for (nibble_idx = field_info->nibble_size - 1; nibble_idx >= 0; nibble_idx--)
    {
        /* Calculate which nibble position in the TCAM key this corresponds to */
        uint16_t tcam_nibble_pos = field_info->nibble_offset + field_info->nibble_size - 1 - nibble_idx;
        
        /* Convert nibble position to byte index (2 nibbles per byte) */
        uint16_t byte_idx = tcam_nibble_pos / 2;
        
        /* Determine if this nibble occupies upper (bits 4-7) or lower (bits 0-3) half of byte
         * The formula accounts for the field's total size to ensure proper alignment */
        uint8_t bit_shift = ((field_info->nibble_offset + nibble_idx + field_info->nibble_size) % 2) * 4;
        
        /* Extract the current nibble (4 bits) from value and mask */
        uint8_t value_nibble = (value >> (nibble_idx * 4)) & 0xF;
        uint8_t mask_nibble = (mask >> (nibble_idx * 4)) & 0xF;
        
#if 0
        bdmf_trace("%s:%d ID %d, nibble_idx %d, byte_idx %d, val_nibble 0x%01x, mask_nibble 0x%01x, "
                   "bit_shift %d, nibble_offset %d, nibble_size %d\n", 
                   __FUNCTION__, __LINE__, (int)field_info->field_id, nibble_idx, byte_idx, 
                   value_nibble, mask_nibble, bit_shift, field_info->nibble_offset, field_info->nibble_size);
#endif

        /* Position nibbles in the correct bit location within the byte */
        value_nibble <<= bit_shift;
        mask_nibble <<= bit_shift;
        
        /* OR the nibbles into the destination bytes (assumes bytes are pre-zeroed) */
        tcam_key->b[byte_idx] |= value_nibble;
        tcam_mask->b[byte_idx] |= mask_nibble;
    }
}

/* Copy key field to tcam record and update mask */
static bdmf_error_t _rdd_tcam_copy_field_to_tcam(rdd_tcam_table_id table_id,
    rdpa_ic_value rdpa_fld, const rdpa_ic_key_t *rule_key,
    rdp_tcam_key *tcam_key, rdp_tcam_key *tcam_mask)
{
    const rdd_tcam_field_info_t *field_info = &rdd_tcam_fields[rdpa_fld];
    uint32_t mask = field_info->mask;
    uint32_t value;
    bdmf_error_t rc = BDMF_ERR_OK;

    RDD_TRACE("rdpa_ic_value = %d, nibble_offset = %d, nibble_size = %d\n", 
        rdpa_fld, field_info->nibble_offset, field_info->nibble_size);

    /* Set field value */
    switch (rdpa_fld)
    {
    case RDPA_IC_L3_PROTOCOL:
        /* other=0, IPv4=1, IPv6=2 */
        value = rule_key->l3_protocol;
        break;

    case RDPA_IC_IP_PROTOCOL:
        value = rule_key->protocol;
        break;

    case RDPA_IC_TOS:
        value = rule_key->tos;
        if (rule_key->tos_mask != 0)
            mask &= rule_key->tos_mask;
        break;

    case RDPA_IC_DSCP:
        /* shifted for FW (loads 1 byte) */
        value = rule_key->dscp;
        break;

    case RDPA_IC_SRC_IP:
        if (rule_key->src_ip.family == bdmf_ip_family_ipv6)
            rdd_crc_ipv6_addr_calc(&rule_key->src_ip, &value);
        else
            value = rule_key->src_ip.addr.ipv4;
        if (!bdmf_ip_is_zero(&rule_key->src_ip_mask))
            mask = rule_key->src_ip_mask.addr.ipv4;
        break;

    case RDPA_IC_DST_IP:
        if (rule_key->dst_ip.family == bdmf_ip_family_ipv6)
            rdd_crc_ipv6_addr_calc(&rule_key->dst_ip, &value);
        else
            value = rule_key->dst_ip.addr.ipv4;
        if (!bdmf_ip_is_zero(&rule_key->dst_ip_mask))
            mask = rule_key->dst_ip_mask.addr.ipv4;
        break;

    case RDPA_IC_SRC_PORT:
        value = rule_key->src_port;
        if (rule_key->src_port_mask != 0)
            mask = rule_key->src_port_mask;
        break;

    case RDPA_IC_DST_PORT:
        value = rule_key->dst_port;
        if (rule_key->dst_port_mask != 0)
            mask = rule_key->dst_port_mask;
        break;

    case RDPA_IC_INGRESS_PORT:
        /* shifted for FW (loads 1 byte) */
        value = rule_key->reserved_ingress_rdd_vport;
        break;

    case RDPA_IC_GEM_FLOW:
        value = rule_key->gem_flow;
        break;

    case RDPA_IC_OUTER_VID:
        value = rule_key->outer_vid;
        break;

    case RDPA_IC_INNER_VID:
        value = rule_key->inner_vid;
        break;

    case RDPA_IC_OUTER_PBIT:
        value = rule_key->outer_pbits;
        if (rule_key->outer_pbits_mask != 0)
            mask = rule_key->outer_pbits_mask;
        break;

    case RDPA_IC_INNER_PBIT:
        value = rule_key->inner_pbits;
        if (rule_key->inner_pbits_mask != 0)
            mask = rule_key->inner_pbits_mask;
        break;

    case RDPA_IC_OUTER_CFI:
        value = rule_key->outer_cfi;
        break;

    case RDPA_IC_INNER_CFI:
        value = rule_key->inner_cfi;
        break;

    case RDPA_IC_BC:
        value = rule_key->bc;
        break;

    case RDPA_IC_MC:
        value = rule_key->mc;
        break;

    case RDPA_IC_MC_L3:
        value = rule_key->mc_l3;
        break;  

    case RDPA_IC_NUM_OF_VLANS:
        value = rule_key->number_of_vlans;
        break;

    case RDPA_IC_OUTER_TPID:
        value = rule_key->outer_tpid_idx;
        break;

    case RDPA_IC_INNER_TPID:
        value = rule_key->inner_tpid_idx;
        break;

    case RDPA_IC_DST_MAC:
        rdd_crc_mac_addr_calc(&rule_key->dst_mac, &value);
        break;

    case RDPA_IC_SRC_MAC:
        rdd_crc_mac_addr_calc(&rule_key->src_mac, &value);
        break;

    case RDPA_IC_ETHER_TYPE:
        value = rule_key->etype;
        break;

    case RDPA_IC_SSID:
        value = rule_key->ssid;
        break;

    case RDPA_IC_GENERIC_1:
        value = rule_key->generic_key_1;
        if (rule_key->generic_mask != 0)
            mask = rule_key->generic_mask;
        break;

    case RDPA_IC_GENERIC_2:
        value = rule_key->generic_key_2;
        if (rule_key->generic_mask_2 != 0)
            mask = rule_key->generic_mask_2;
        break;

    case RDPA_IC_GENERIC_3:
        value = rule_key->generic_key_3;
        if (rule_key->generic_mask_3 != 0)
            mask = rule_key->generic_mask_3;
        break;

    case RDPA_IC_GENERIC_4:
        value = rule_key->generic_key_4;
        if (rule_key->generic_mask_4 != 0)
            mask = rule_key->generic_mask_4;
        break;

    case RDPA_IC_ANY:
    case RDPA_IC_GENERIC_CLASS_EXTRA_LKP:
        /* Do nothing */
        return 0;

    default:
        rc = BDMF_ERR_NOT_SUPPORTED;
        BDMF_TRACE_ERR("Unexpected field %d\n", rdpa_fld);
        break;
    }
    if (rc)
        return rc;
    if (!field_info->nibble_size)
    {
        BDMF_TRACE_ERR("Field size and offset for field %d are not set. ignored\n", rdpa_fld);
        return BDMF_ERR_INTERNAL;
    }

    value <<= field_info->bit_shift;
    mask <<= field_info->bit_shift;

    _rdd_tcam_copy_field_to_tcam_key_area(field_info, value, mask, tcam_key, tcam_mask);

    return rc;
}

bdmf_error_t verify_fields(rdpa_ic_fields rule_mask, rdpa_ic_fields table_mask, rdpa_ic_fields f1_mask, rdpa_ic_fields f2_mask)
{
    if (((rule_mask & f1_mask) && (rule_mask & f2_mask)) ||
        ((rule_mask & f1_mask) && (table_mask & f2_mask)) ||
        ((table_mask & f1_mask) && (rule_mask & f2_mask)))
        return BDMF_ERR_PARM;
    return BDMF_ERR_OK;
}

bdmf_error_t rdd_tcam_get_all_fields(rdd_tcam_table_id table_id, rdpa_ic_fields *all_fields)
{
     if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES)
        return BDMF_ERR_PARM;
     *all_fields = rdd_tcam_tables[table_id].all_fields_mask;

     return BDMF_ERR_OK;
}

/* Verify tcam rule is acceptable */
static bdmf_error_t rdd_tcam_rule_verify(rdpa_ic_fields rule_mask, const rdpa_ic_key_t *rule_key)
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
    if (verify_fields(rule_mask, all_tables_all_fields_mask, RDPA_IC_MASK_GEM_FLOW, RDPA_IC_MASK_SSID))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure gem_flow and ssid fields on the same table!\n");
    if (verify_fields(rule_mask, all_tables_all_fields_mask, RDPA_IC_MASK_GENERIC_1, RDPA_IC_MASK_DST_MAC))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_1 and dst_mac fields on the same table!\n");
    if (verify_fields(rule_mask, all_tables_all_fields_mask, RDPA_IC_MASK_GENERIC_2, RDPA_IC_MASK_SRC_MAC))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_2 and src_mac fields on the same table!\n");
    if (verify_fields(rule_mask, all_tables_all_fields_mask, RDPA_IC_MASK_GENERIC_3, RDPA_IC_MASK_SRC_IP))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_3 and src_ip fields on the same table!\n");
    if (verify_fields(rule_mask, all_tables_all_fields_mask, RDPA_IC_MASK_GENERIC_4, RDPA_IC_MASK_DST_IP))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't configure generic_4 and dst_ip fields on the same table!\n");

    return BDMF_ERR_OK;
}

/* Initialize TCAM table */
static bdmf_error_t _rdd_tcam_table_init(rdd_tcam_table_id table_id)
{
    bdmf_error_t rc;
    rdp_tcam_table_cfg tcam_table_cfg = 
    {
        .key_size = RDP_TCAM_KEY_SIZE_256,
        .ctx_size = RDP_TCAM_CONTEXT_SIZE_64,
        .ctx_offset = table_id * 8,
        /* table_key == master_key */
        .num_key_fields = 8,
        .key_fields = /* array of { start_nibble, num_nibbles } */
        {
            { 0,  8},
            { 8,  8},
            { 16, 8},
            { 24, 8},
            { 32, 8},
            { 40, 8},
            { 48, 8},
            { 56, 8},
        }
    };

    rc = drv_tcam_table_cfg_set((rdp_tcam_table_id)table_id, &tcam_table_cfg);

    return rc;
}

/******************************************************************************/
/*                                                                            */
/*                            External interface                              */
/*                                                                            */
/******************************************************************************/
bdmf_error_t rdd_ic_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    int i;

    if (rdd_ic_initialized)
        return BDMF_ERR_OK;

    for (i = 0; i < RDD_TCAM_MAX_TABLES && rc == BDMF_ERR_OK; i++)
        rc = _rdd_tcam_table_init((rdd_tcam_table_id)i);
    if (rc)
        BDMF_TRACE_RET(rc, "TCAM init failed with error '%s'\n", bdmf_strerror(rc));

    /* Initialize parser key builder */
    rc = rdp_drv_parser_profile_cfg_set(RDP_PARSER_PROFILE_0, RDP_PARSER_KEY_SIZE_256, RDD_IC_RESERVED_NIBBLES);
    if (rc)
        BDMF_TRACE_RET(rc, "rdp_drv_parser_profile_cfg_set failed with error '%s'\n", bdmf_strerror(rc));

    /* Aux field points to the ingress EH */
    rc = rdp_drv_parser_aux_field_cfg_set(RDP_PARSER_PROFILE_0, ING_EH_BYTE_OFFSET);
    if (rc)
        BDMF_TRACE_RET(rc, "rdp_drv_parser_aux_field_cfg_set failed with error '%s'\n", bdmf_strerror(rc));

    rc = rdd_update_parser_key_structure();
    if (rc)
        return rc;

    rdd_ic_initialized = 1;

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_tcam_get_num_rules(rdd_tcam_table_id table_id, uint16_t *num_rules)
{
     if ((unsigned)table_id >= RDD_TCAM_MAX_TABLES)
        return BDMF_ERR_PARM;
     *num_rules = rdd_tcam_tables[table_id].num_rules;
     return BDMF_ERR_OK;
}

static bdmf_error_t _rdd_tcam_update_field_usecount(
    rdd_tcam_table_id table_id,
    uint64_t key_mask,
    const rdpa_ic_key_t *rule_key,
    int increment)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_ic_value rdpa_fld;
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];
    int offset = 0;

    /* Go over active fields. */
    for (offset = 0; offset < 64; offset += 32)
    {
        uint32_t key_mask32 = (uint32_t) key_mask;
        while ((rdpa_fld = __builtin_ffsl(key_mask32)) != 0)  /* __builtin_ffsl doest not supports 64-bit input on all platforms */
        {
            --rdpa_fld; /* 1-based --> 0-based */
            rdpa_fld += offset;
            table->fields_usecount[rdpa_fld] += increment;
            if (table->fields_usecount[rdpa_fld])
                table->all_fields_mask |= (1UL << rdpa_fld);
            else
                table->all_fields_mask &= ~(1UL << rdpa_fld);
            key_mask32 &= (key_mask32 - 1);
        }
        key_mask >>= 32;
    }
    return rc;
}

static bdmf_error_t _rdd_tcam_prepare_tcam_data(
    rdd_tcam_table_id table_id,
    uint64_t key_mask,
    const rdpa_ic_key_t *rule_key,
    rdp_tcam_key *tcam_key,
    rdp_tcam_key *tcam_mask)
{
    bdmf_error_t rc;
    rdpa_ic_value rdpa_fld;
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
            rc = _rdd_tcam_copy_field_to_tcam(table_id, rdpa_fld, rule_key, tcam_key, tcam_mask);
            if (rc)
                break;

            key_mask32 &= (key_mask32 - 1);
        }
        key_mask >>= 32;
    }

    return rc;
}

/* Calculate all_fields mask across all tables */
static rdpa_ic_fields rdp_get_all_fields_mask(void)
{
    rdpa_ic_fields all_fields_mask = (rdpa_ic_fields)0;
    int i;

    for (i = 0; i < RDD_TCAM_MAX_TABLES; i++)
    {
        rdd_tcam_table_t *table = &rdd_tcam_tables[i];
        all_fields_mask |= table->all_fields_mask;
    }
    return all_fields_mask;
}

/* Set up parser key builder. Most of the key fields are in fixed locations.
   The exeption are a generic [1-4] fields that are mutually exclusive with
   DST_MAC, SRC_MAC, DST_IP, SRC_IP respectively.
*/
static bdmf_error_t rdd_update_parser_key_structure(void)
{
    rdpa_ic_fields all_fields_mask;
    bcmolt_rdp_gen_class_key_descr key_descr = {};
    bdmf_error_t rc;
    int i;

    all_fields_mask = RDPA_IC_MASK_ETHER_TYPE | RDPA_IC_MASK_IP_PROTOCOL | RDPA_IC_MASK_TOS |
        RDPA_IC_MASK_SRC_PORT   | RDPA_IC_MASK_DST_PORT    | /*RDPA_IC_MASK_L3_PROTOCOL |*/
        RDPA_IC_MASK_OUTER_TPID | RDPA_IC_MASK_OUTER_PBIT  | RDPA_IC_MASK_OUTER_VID |
        RDPA_IC_MASK_INNER_TPID | RDPA_IC_MASK_INNER_PBIT  | RDPA_IC_MASK_INNER_VID |
        RDPA_IC_MASK_BC |   /* MC_L3, BC, MC fields */
        RDPA_IC_MASK_NUM_OF_VLANS | RDPA_IC_MASK_INGRESS_PORT | RDPA_IC_MASK_GEM_FLOW;

    if ((all_tables_all_fields_mask & RDPA_IC_MASK_GENERIC_1) != 0)
        all_fields_mask |= RDPA_IC_MASK_GENERIC_1;
    else
        all_fields_mask |= RDPA_IC_MASK_DST_MAC;

    if ((all_tables_all_fields_mask & RDPA_IC_MASK_GENERIC_2) != 0)
        all_fields_mask |= RDPA_IC_MASK_GENERIC_2;
    else
        all_fields_mask |= RDPA_IC_MASK_SRC_MAC;

    if ((all_tables_all_fields_mask & RDPA_IC_MASK_GENERIC_3) != 0)
        all_fields_mask |= RDPA_IC_MASK_GENERIC_3;
    else
        all_fields_mask |= RDPA_IC_MASK_DST_IP;

    if ((all_tables_all_fields_mask & RDPA_IC_MASK_GENERIC_4) != 0)
        all_fields_mask |= RDPA_IC_MASK_GENERIC_4;
    else
        all_fields_mask |= RDPA_IC_MASK_SRC_IP;

    /* Update master key structure in the parser if changed.
       Stop here if no change */
    if (all_fields_mask == all_parser_key_fields_mask)
        return BDMF_ERR_OK;

    rc = rdp_drv_parser_profile_key_cfg_set(RDP_PARSER_PROFILE_0, all_fields_mask, NULL, &key_descr);
    if (rc)
        BDMF_TRACE_RET(rc, "rdp_drv_parser_profile_key_cfg_set failed with error '%s'\n", bdmf_strerror(rc));

    all_parser_key_fields_mask = all_fields_mask;

    /* Populate key field offsets */
    for (i = 0; i < key_descr.num_fields; i++)
    {
        bcmolt_rdp_gen_class_field_descr *key_field = &key_descr.fields[i];
        rdd_tcam_field_info_t *field = &rdd_tcam_fields[key_field->field_id];
        /* Sanity check */
        if (field->nibble_size && 
            ((field->nibble_offset != key_field->start_nibble) ||
            field->nibble_size != key_field->num_nibbles))
        {
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, 
                "Internal error. field's %d offset changed after parser reconfiguration %u:%u --> %u:%u\n",
                key_field->field_id, field->nibble_offset, field->nibble_size,
                key_field->start_nibble, key_field->num_nibbles);
        }
        field->nibble_offset = key_field->start_nibble;
        field->nibble_size = key_field->num_nibbles;
    }
    /* Some field are combined */
    rdd_tcam_fields[RDPA_IC_OUTER_CFI].nibble_offset = rdd_tcam_fields[RDPA_IC_OUTER_PBIT].nibble_offset;
    rdd_tcam_fields[RDPA_IC_OUTER_CFI].nibble_size = rdd_tcam_fields[RDPA_IC_OUTER_PBIT].nibble_size;
    rdd_tcam_fields[RDPA_IC_INNER_CFI].nibble_offset = rdd_tcam_fields[RDPA_IC_INNER_PBIT].nibble_offset;
    rdd_tcam_fields[RDPA_IC_INNER_CFI].nibble_size = rdd_tcam_fields[RDPA_IC_INNER_PBIT].nibble_size;
    rdd_tcam_fields[RDPA_IC_MC].nibble_offset = rdd_tcam_fields[RDPA_IC_BC].nibble_offset;
    rdd_tcam_fields[RDPA_IC_MC].nibble_size = rdd_tcam_fields[RDPA_IC_BC].nibble_size;
    rdd_tcam_fields[RDPA_IC_MC_L3].nibble_offset = rdd_tcam_fields[RDPA_IC_BC].nibble_offset;
    rdd_tcam_fields[RDPA_IC_MC_L3].nibble_size = rdd_tcam_fields[RDPA_IC_BC].nibble_size;

    /* Populate derived fields in rdd_tcam_fields table */
    for (i = 0; i < sizeof(rdd_tcam_fields) / sizeof(rdd_tcam_fields[0]); i++)
    {
        rdd_tcam_field_info_t *field_info = &rdd_tcam_fields[i];
        field_info->field_id = (rdpa_ic_value)i;
        if (field_info->bit_size)
            field_info->mask = ((1L << field_info->bit_size) - 1);
        else
            field_info->mask = (1L << (field_info->nibble_size * 4)) - 1;
    }

    return BDMF_ERR_OK;
}

/* Add ingress classification rule */
bdmf_error_t rdd_tcam_rule_add(
    rdd_tcam_table_id table_id,
    rdpa_filter_location_t location,
    rdpa_ic_fields rule_key_mask,
    const uint8_t gen_indexes[],    
    const rdpa_ic_key_t *rule_key,
    rdp_tcam_key *tcam_key,
    rdp_tcam_key *tcam_mask)
{
    bdmf_error_t rc;
    rdd_tcam_table_t *table = &rdd_tcam_tables[table_id];
    rdpa_ic_fields all_fields_mask;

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
    rc = rdd_tcam_rule_verify(rule_key_mask, rule_key);
    if (rc)
        return rc;

    rc = _rdd_tcam_update_field_usecount(table_id, rule_key_mask, rule_key, 1);
    if (rc)
        return rc;

    /* Update parser configuration if necessary */
    all_fields_mask = rdp_get_all_fields_mask();
    if (all_fields_mask != all_tables_all_fields_mask)
    {
        all_tables_all_fields_mask = all_fields_mask;
        rc = rdd_update_parser_key_structure();
        if (rc)
            goto err_exit;
    }

    rc = _rdd_tcam_prepare_tcam_data(table_id, rule_key_mask, rule_key, tcam_key, tcam_mask);
    if (rc)
        goto err_exit;

    table->num_rules++;
#if defined(GENERIC_CLASS_EXTRA_LKP)
    if (!rc && location == RDPA_ALL_TRAFFIC_RX)
    {
        RDD_SYSTEM_CONFIGURATION_ENTRY_GENERIC_CLASS_EXTRA_LKP_ENABLE_WRITE_G(1,
            RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    }
#endif
    return BDMF_ERR_OK;

err_exit:
    /* Roll back usecounts and exit */
    _rdd_tcam_update_field_usecount(table_id, rule_key_mask, rule_key, -1);
    all_tables_all_fields_mask = rdp_get_all_fields_mask();
    return rc;
}


/* Get low-level TCAM key and mask for existing rule. */
bdmf_error_t rdd_tcam_rule_key_get(
    rdd_tcam_table_id        table_id,
    rdpa_filter_location_t   location,
    rdpa_ic_fields           rule_key_mask,
    const uint8_t            gen_indexes[],
    const rdpa_ic_key_t     *rule_key,
    rdp_tcam_key     *tcam_key,
    rdp_tcam_key     *tcam_mask)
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

    return _rdd_tcam_prepare_tcam_data(table_id, rule_key_mask, rule_key, tcam_key, tcam_mask);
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
        rdpa_ic_fields all_fields_mask;

        /* Rebuild command table */
        table->num_rules--;

        all_fields_mask = rdp_get_all_fields_mask();
        if (all_fields_mask != all_tables_all_fields_mask)
        {
            all_tables_all_fields_mask = all_fields_mask;
            rc = rdd_update_parser_key_structure();
        }
        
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
    bcmolt_rdp_generic_field gen_field_cfg = {};

    if (cfg->mask != 0)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Parameter \"mask\" unsupported. Use \"generic_mask\" of flow \"key\" parameter instead.\n");

    if (((gen_index == 0) && (all_parser_key_fields_mask & RDPA_IC_MASK_GENERIC_1) != 0) ||
        ((gen_index == 1) && (all_parser_key_fields_mask & RDPA_IC_MASK_GENERIC_2) != 0) ||
        ((gen_index == 2) && (all_parser_key_fields_mask & RDPA_IC_MASK_GENERIC_3) != 0) ||
        ((gen_index == 3) && (all_parser_key_fields_mask & RDPA_IC_MASK_GENERIC_4) != 0))
    {
        bcmolt_layer_type layer;
        rc = rdp_drv_parser_generic_field_cfg_get(RDP_PARSER_PROFILE_0, (rdp_parser_generic_field_e)gen_index, &gen_field_cfg);
        if (rc)
            BDMF_TRACE_RET(rc, "rdp_drv_parser_generic_field_cfg_get(%u) failed with error '%s'\n", gen_index, bdmf_strerror(rc));

        layer = (cfg->type == RDPA_OFFSET_L2) ? BCMOLT_LAYER_TYPE_LAYER_2 :
            (cfg->type == RDPA_OFFSET_L3) ? BCMOLT_LAYER_TYPE_LAYER_3 : BCMOLT_LAYER_TYPE_LAYER_4;
        if ((layer != gen_field_cfg.layer || cfg->offset != gen_field_cfg.offset) && 32 == gen_field_cfg.bit_size)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Can't modify the generic field %u configuration. The field is in use\n", gen_index + 1);
    }

    gen_field_cfg.bit_size = 32;
    gen_field_cfg.layer = (cfg->type == RDPA_OFFSET_L2) ? BCMOLT_LAYER_TYPE_LAYER_2 :
        (cfg->type == RDPA_OFFSET_L3) ? BCMOLT_LAYER_TYPE_LAYER_3 : BCMOLT_LAYER_TYPE_LAYER_4;
    gen_field_cfg.offset = cfg->offset;
    rc = rdp_drv_parser_generic_field_cfg_set(RDP_PARSER_PROFILE_0, (rdp_parser_generic_field_e)gen_index, &gen_field_cfg);
    if (rc)
        BDMF_TRACE_RET(rc, "rdp_drv_parser_generic_field_cfg_set(%u) failed with error '%s'\n", gen_index, bdmf_strerror(rc));

    RDD_TRACE("===>>> gen_index = %d, layer = %d, offset = %d\n", gen_index, cfg->type, cfg->offset);

    return BDMF_ERR_OK;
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

