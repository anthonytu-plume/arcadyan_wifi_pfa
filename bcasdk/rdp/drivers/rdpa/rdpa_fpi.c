/*
* <:copyright-BRCM:2023:proprietary:standard
* 
*    Copyright (c) 2023 Broadcom 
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
 * rdpa_fpi.c
 *
 *  Created on: Dec 28, 2023
 */

#include "rdd.h"
#include "rdd_common.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_common.h"
#include "rdp_drv_rnr.h"


/***************************************************************************
 * fpi_object type
 **************************************************************************/

/* fpi object private data */
typedef struct {
    uint8_t mode;
} fpi_drv_priv_t;

static struct bdmf_object *fpi_object;

/* for accumulation of counters read */
static rdpa_fpi_stat_t accumulative_fpi_stat;

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int fpi_pre_init(struct bdmf_object *mo)
{
    fpi_drv_priv_t *priv = (fpi_drv_priv_t *)bdmf_obj_data(mo);

    memset(priv, 0x0, sizeof(fpi_drv_priv_t));

    return 0;
}

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int fpi_post_init(struct bdmf_object *mo)
{
    snprintf(mo->name, sizeof(mo->name), "FPI");

    return 0;
}

static void fpi_destroy(struct bdmf_object *mo)
{
    if (fpi_object != mo)
        return;

    fpi_object = NULL;
}


/*
 * enum tables
 */

/*
 * Attribute access functions
 */

static int fpi_attr_mode_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                       bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_mode_get((uint8_t *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_mode_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                        bdmf_index index, const void *val, uint32_t size)
{
    uint8_t mode = *((uint8_t *)val);

    rdd_ag_processing_fpi_cfg_table_mode_set(mode);
    return BDMF_ERR_OK;
}

static int fpi_attr_default_priority_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                   bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_default_priority_get((uint8_t *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_default_priority_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                    bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_default_priority_set(*(uint8_t *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_special_gre_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                              bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_special_gre_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_special_gre_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                               bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_special_gre_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_l2lkp_on_ethertype_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_force_l2lkp_on_ethertype_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_l2lkp_on_ethertype_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_force_l2lkp_on_ethertype_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ethertype_for_l2lkp_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, void *val, uint32_t size)
{
    uint16_t ethtype0, ethtype1;
    rnr_quad_parser_core_configuration_user_ethtype_config etype_cfg;
    bdmf_error_t rc;

    rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_config_get(
            0, &etype_cfg);
    if (rc)
        return rc;

    rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_0_1_get(
            0, &ethtype0, &ethtype1);
    if (rc)
        return rc;

    if (etype_cfg.ethtype_user_en & 0x1)
    {
        *(uint16_t *)val = ethtype0;
    }
    else
    {
        *(uint16_t *)val = 0;
    }
    return rc;
}

static int fpi_attr_ethertype_for_l2lkp_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                       bdmf_index index, const void *val, uint32_t size)
{
    uint8_t quad_idx;
    uint16_t ethtype0, ethtype1;
    rnr_quad_parser_core_configuration_user_ethtype_config etype_cfg;
    bdmf_error_t rc;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {
        rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_0_1_get(
                quad_idx, &ethtype0, &ethtype1);
        if (rc)
            return rc;
        ethtype0 = *(uint16_t *)val;
        rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_0_1_set(
                quad_idx, ethtype0, ethtype1);
        if (rc)
            return rc;

        rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_config_get(
                quad_idx, &etype_cfg);
        if (rc)
            return rc;

        if (ethtype0 == 0x0)
        {
            etype_cfg.ethtype_user_en &= ~0x1;
        }
        else
        {
            etype_cfg.ethtype_user_en |= 0x1;
        }

        rc = ag_drv_rnr_quad_parser_core_configuration_user_ethtype_config_set(
                quad_idx, &etype_cfg);
        if (rc)
            return rc;
    }
    return rc;
}

static int fpi_attr_ipv6_exthdr_force_trap_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                         bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ipv6_exthdr_force_trap_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ipv6_exthdr_force_trap_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                       bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ipv6_exthdr_force_trap_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_lkp_enable_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_lkp_enable_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_lkp_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_lkp_enable_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ip_frag_enable_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ip_frag_enable_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ip_frag_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ip_frag_enable_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ip_reasm_enable_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ip_reasm_enable_get((bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_ip_reasm_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, const void *val, uint32_t size)
{
    rdd_ag_processing_fpi_cfg_table_ip_reasm_enable_set(*(bdmf_boolean *)val);
    return BDMF_ERR_OK;
}

static int fpi_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    static uint32_t counter_ids[] = {
        GENERAL_COUNTER_IP_FRAG_PACKETS_RECEIVED,
        GENERAL_COUNTER_IP_FRAG_FRAGMENTS_TRANSMITTED,
        COUNTER_IP_FRAG_DROP_NO_BUFFERS,
        GENERAL_COUNTER_IP_REASM_FRAGMENTS_RECEIVED,
        GENERAL_COUNTER_IP_REASM_PACKETS_REASSEMBLED,
        COUNTER_IP_REASM_TRAP_TOO_MANY_FRAGMENTS,
        COUNTER_IP_REASM_TRAP_PACKET_LENGTH_TOO_BIG,
        COUNTER_IP_REASM_TRAP_PSRAM_DDR_MISMATCH,
        COUNTER_IP_REASM_TRAP_NO_BUFFERS,
        COUNTER_IP_REASM_TRAP_NO_AVAILABLE_CTX,
        COUNTER_IP_REASM_TRAP_FLOW_MISS,
        COUNTER_IP_REASM_TRAP_TIMEOUT,
        COUNTER_INVALID};
    static uint32_t counter_offsets[] = {
        offsetof(rdpa_fpi_stat_t, ip_frag_packets_received),
        offsetof(rdpa_fpi_stat_t, ip_frag_fragments_transmitted),
        offsetof(rdpa_fpi_stat_t, ip_frag_no_buffers_drop),
        offsetof(rdpa_fpi_stat_t, ip_reasm_fragments_received),
        offsetof(rdpa_fpi_stat_t, ip_reasm_packets_reassembled),
        offsetof(rdpa_fpi_stat_t, ip_reasm_too_many_fragments_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_packet_length_too_big_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_psram_ddr_mismatch_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_no_buffers_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_no_available_ctx_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_flow_miss_trap),
        offsetof(rdpa_fpi_stat_t, ip_reasm_timeout_trap)};
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint16_t cntr_val_16bit;
    uint32_t cntr_result;
    rdpa_fpi_stat_t *stat;
    int i, rc;

    stat = (rdpa_fpi_stat_t *)val;
    for (i = 0; counter_ids[i] != COUNTER_INVALID; i++)
    {
        switch (counter_ids[i])
        {
        case GENERAL_COUNTER_IP_FRAG_FRAGMENTS_TRANSMITTED:
        case GENERAL_COUNTER_IP_FRAG_PACKETS_RECEIVED:
        case GENERAL_COUNTER_IP_REASM_FRAGMENTS_RECEIVED:
        case GENERAL_COUNTER_IP_REASM_PACKETS_REASSEMBLED:
            rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, counter_ids[i], cntr_arr);
            if (rc)
                return rc;

            cntr_result = (uint32_t)cntr_arr[0];
            break;

        default:
            rc = drv_cntr_various_counter_get(counter_ids[i], &cntr_val_16bit);
            if (rc)
                return rc;

            cntr_result = (uint32_t)cntr_val_16bit;
            break;
        }
        rdpa_common_update_cntr_results_uint32_offset(stat, &accumulative_fpi_stat, counter_offsets[i], sizeof(rdpa_fpi_stat_t), cntr_result);
    }

    return BDMF_ERR_OK;
}

static int fpi_attr_stat_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    memset(&accumulative_fpi_stat , 0, sizeof(rdpa_fpi_stat_t));

    return BDMF_ERR_OK;
}

/*
 * Object attribute descriptors
 */
struct bdmf_aggr_type fpi_stat_type =
{
    .name = "fpi_stat", .struct_name = "rdpa_fpi_stat_t",
    .help = "FPI Fragmentation and Reassembly Statistics",
    .size = sizeof(rdpa_fpi_stat_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "ip_frag_packets_received", .help = "number of packets received to be fragmented", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_frag_packets_received)
        },
        { .name = "ip_frag_fragments_transmitted", .help = "number of fragments transmitted", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_frag_fragments_transmitted)
        },
        { .name = "ip_frag_no_buffers_drop", .help = "fragmentation buffer preallocation error", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_frag_no_buffers_drop)
        },
        { .name = "ip_reasm_fragments_received", .help = "number of fragments received to be reassembled", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_fragments_received)
        },
        { .name = "ip_reasm_packets_reassembled", .help = "number of packets reassembled", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_packets_reassembled)
        },
        { .name = "ip_reasm_no_buffers_trap", .help = "reassembly buffer preallocation error", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_no_buffers_trap)
        },
        { .name = "ip_reasm_too_many_fragments_trap", .help = "reassembly more than three fragments received", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_too_many_fragments_trap)
        },
        { .name = "ip_reasm_packet_length_too_big_trap", .help = "reassembly current packet length greater than expected length", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_packet_length_too_big_trap)
        },
        { .name = "ip_reasm_psram_ddr_mismatch_trap", .help = "reassembly PSRAM and DDR fragments received", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_psram_ddr_mismatch_trap)
        },
        { .name = "ip_reasm_no_available_ctx_trap", .help = "reassembly no available reassembly context", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_no_available_ctx_trap)
        },
        { .name = "ip_reasm_flow_miss_trap", .help = "reassembly first fragment flow miss", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_flow_miss_trap)
        },
        { .name = "ip_reasm_timeout_trap", .help = "reassembly timeout before all fragments received", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_fpi_stat_t, ip_reasm_timeout_trap)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(fpi_stat_type);

static struct bdmf_attr fpi_attrs[] = {
    {.name = "mode", .help = "Flow Provisioning Interface Mode",
        .type = bdmf_attr_enum, .size = sizeof(uint8_t),
        .ts.enum_table = &rdpa_fpi_mode_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_mode_read,
        .write = fpi_attr_mode_write,
    },
    {.name = "default_priority", .help = "Flow Provisioning Interface Default Priority",
        .type = bdmf_attr_number, .size = sizeof(uint8_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_default_priority_read,
        .write = fpi_attr_default_priority_write,
    },
    {.name = "special_gre", .help = "Flow Provisioning Interface to support a special GRE",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_special_gre_read,
        .write = fpi_attr_special_gre_write,
    },
    {.name = "l2lkp_on_ethertype", .help = "Flow Provisioning Interface to force L2 Lookup when configured EtherType is seen",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_l2lkp_on_ethertype_read,
        .write = fpi_attr_l2lkp_on_ethertype_write,
    },
    {.name = "ethertype_for_l2lkp", .help = "Flow Provisioning Interface. EtherType to force L2 Lookup",
        .size = sizeof(uint16_t),
        .type = bdmf_attr_number,
        .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_ethertype_for_l2lkp_read,
        .write = fpi_attr_ethertype_for_l2lkp_write,
    },
    {.name = "ipv6_exthdr_force_trap", .help = "Enable force trap when see IPv6 packet with extension header other than ESP or Fragment",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_ipv6_exthdr_force_trap_read,
        .write = fpi_attr_ipv6_exthdr_force_trap_write,
    },
    {.name = "lkp_enable", .help = "Hardware Flow Lookup Enable",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_lkp_enable_read,
        .write = fpi_attr_lkp_enable_write,
    },
    {.name = "ip_frag_enable", .help = "Enable accelerated IP fragmentation",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_ip_frag_enable_read,
        .write = fpi_attr_ip_frag_enable_write,
    },
    {.name = "ip_reasm_enable", .help = "Enable accelerated IP reassembly",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = fpi_attr_ip_reasm_enable_read,
        .write = fpi_attr_ip_reasm_enable_write,
    },
    { .name = "stat", .help = "fragmentation and reassembly statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "fpi_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT  | BDMF_ATTR_WRITE,
        .read = fpi_attr_stat_read, .write = fpi_attr_stat_write
    },
    BDMF_ATTR_LAST
};

static int fpi_drv_init(struct bdmf_type *drv);
static void fpi_drv_exit(struct bdmf_type *drv);

struct bdmf_type fpi_drv = {
    .name = "fpi",
    .parent = "system",
    .description = "IPsec Interface",
    .drv_init = fpi_drv_init,
    .drv_exit = fpi_drv_exit,
    .pre_init = fpi_pre_init,
    .post_init = fpi_post_init,
    .destroy = fpi_destroy,
    .extra_size = sizeof(fpi_drv_priv_t),
    .aattr = fpi_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_fpi, fpi_drv);

extern int (*f_rdpa_fpi_ipid_cntr_alloc)(uint8_t *ipid_cntr_p);
extern void (*f_rdpa_fpi_ipid_cntr_free)(uint8_t ipid_cntr);

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get fpi object by key
 * \param[out] fpi_obj     Object handle
 * \return  0=OK or error <0
 */
int rdpa_fpi_get(bdmf_object_handle *fpi_obj)
{
    if (!fpi_object || fpi_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(fpi_object);
    *fpi_obj = fpi_object;
    return 0;
}


/***************************************************************************
 * Additional manually-written functions
 **************************************************************************/

int rdpa_fpi_ipid_cntr_alloc(uint8_t *ipid_cntr_p)
{
    int rc;
    uint32_t cntr_id;

    rc = rdpa_cntr_id_alloc(CNTR_GROUP_IP_ID, &cntr_id);
    *ipid_cntr_p = (uint8_t)cntr_id;

    /* when rdpa_cntr_id_alloc gets the last cntr_id, we
     * will use it as default, so we change the return
     * with error BDMF_ERR_NOENT, so the caller knows
     * this is the last/default counter. */
    if ((rc == BDMF_ERR_OK) &&
        (cntr_id == (PROJ_DEFS_NUMBER_OF_IP_ID_COUNTERS - 1)))
        rc = BDMF_ERR_NOENT;

    return rc;
}


void rdpa_fpi_ipid_cntr_free(uint8_t ipid_cntr)
{
    /* do not allow freeing ipid_cntr#(PROJ_DEFS_NUMBER_OF_IP_ID_COUNTERS - 1).
     * It is the default counter */
    if (ipid_cntr == (PROJ_DEFS_NUMBER_OF_IP_ID_COUNTERS - 1))
        return;

    rdpa_cntr_id_dealloc(CNTR_GROUP_IP_ID, NONE_CNTR_SUB_GROUP_ID, ipid_cntr);
}

/* Init/exit module. Cater for GPL layer */
static int fpi_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_fpi_drv = rdpa_fpi_drv;
    f_rdpa_fpi_get = rdpa_fpi_get;
    f_rdpa_fpi_ipid_cntr_alloc = rdpa_fpi_ipid_cntr_alloc;
    f_rdpa_fpi_ipid_cntr_free = rdpa_fpi_ipid_cntr_free;
#endif

    return 0;
}

static void fpi_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_fpi_drv = NULL;
    f_rdpa_fpi_get = NULL;
    f_rdpa_fpi_ipid_cntr_alloc = NULL;
    f_rdpa_fpi_ipid_cntr_free = NULL;
#endif
}

