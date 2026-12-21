/*
* <:copyright-BRCM:2013-2022:proprietary:standard
* 
*    Copyright (c) 2013-2022 Broadcom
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


#include "rdpa_ucast_ex.h"
#include "rdpa_int.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_port_int.h"


#if defined(CONFIG_RUNNER_FPI)
uint8_t fpi_mode_to_natc_tbl_id(rdpa_fpi_mode_t fpi_mode)
{
    switch (fpi_mode) {
    case FPI_MODE_L2:
        return FPI_NATC_TBL_IDX_L2;
    case FPI_MODE_L3L4:
        return FPI_NATC_TBL_IDX_L3L4;
    default:
        BDMF_TRACE_ERR("Invalid FPI mode <%d>\n", fpi_mode);
        return FPI_NATC_TBL_IDX_LAST + 1;
    }
    return 0;
}

rdpa_fpi_mode_t natc_tbl_id_to_fpi_mode(uint8_t natc_tbl_id)
{
    switch (natc_tbl_id) {
    case FPI_NATC_TBL_IDX_L2:
        return (rdpa_fpi_mode_t)FPI_MODE_L2;
    case FPI_NATC_TBL_IDX_L3L4:
        return (rdpa_fpi_mode_t)FPI_MODE_L3L4;
    default:
        BDMF_TRACE_ERR("Invalid FPI NATC Table ID <%d>\n", natc_tbl_id);
        return (rdpa_fpi_mode_t)FPI_MODE_INVALID;
    }
    return 0;
}
#endif

#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
/* On GEN60+, command_list_length_32 in the context is not populated by the host (see the
 * "use natc_control field to pass context size" comment below) - the real command list size
 * only exists encoded as ctx_size in the NATC variable-length-context hash key. This is the
 * exact inverse of the ctx_size calc in rdd_connection_entry_add()/rdd_l2_connection_entry_add():
 * cntx_size_64 = (cmd_list_len_32_words + RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset)/4 + 1) / 2 - 1
 * Note: the NATC context is only 8B (2 word) granular, so if the original word count was odd,
 * up to 4 bytes of padding is indistinguishable from real command list bytes here. */
int rdd_var_ctx_size_to_cmd_list_len(rdd_ctx_size ctx_size, bdmf_boolean is_ctx_ext)
{
    int cmdlist_offset = is_ctx_ext ?
        offsetof(FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT, command_list_data) :
        offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);

    return ((int)ctx_size + 1) * 8 - RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset);
}
#endif

/**** L3 Unicast connection and context functions ****/

int rdd_connection_entry_add(rdd_ip_flow_t *add_connection, rdpa_traffic_dir direction)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    natc_result_entry_t natc_context_entry = {};
    rdd_fc_context_t *rdd_context_entry_p = &add_connection->context_entry;
    rdd_l3_flow_key_t *lookup_key_p = &add_connection->lookup_entry;
    uint32_t *entry_index_p = &add_connection->entry_index;
    uint8_t *natc_context_result_p = (uint8_t *)&natc_context_entry.rdd_ip_flow;
    uint8_t tbl_idx;
    
#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* variable_legth_context_size = zero based
     * command_list_size as a multiple of 4 +
     * non_command_list_size as a multiple of 4
     * then divide by 2, to get 8B multiple for NATC
     */
    uint8_t hash_keyword[NATC_MAX_ENTRY_LEN] = {};
    rdd_ctx_size cntx_size_64;
    int cmdlist_offset;
#endif
    uint8_t nat_id = rdd_natc_get_natc_id(lookup_key_p->lookup_port);

#if defined(CONFIG_RUNNER_FPI)
    tbl_idx = fpi_mode_to_natc_tbl_id(lookup_key_p->fpi_mode);
#else
#if defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
    tbl_idx = NATC_TBL_IDX_L3;
#else
    tbl_idx = _rdpa_port_get_natc_tbl_id(lookup_key_p->lookup_port);
#endif
#endif

#if defined(CONFIG_RUNNER_FPI)
    if (tbl_idx > FPI_NATC_TBL_IDX_LAST)
        return BDMF_ERR_RANGE;
#endif

#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* non_command_list_size (fix_context) should be 4B multiple */
    BUG_ON((offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list)) & 0x3);
#if CHIP_VER >= RDP_GEN_60        
    /* use "natc_control" field to pass context size */
    if (lookup_key_p->is_ctx_ext)
        cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT, command_list_data);
    else
        cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);

    cntx_size_64 = rdd_context_entry_p->fc_ucast_flow_context_dynamic_data_entry.natc_control +
                   RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset) / 4;
    /* zero natc counters */    
    rdd_context_entry_p->fc_ucast_flow_context_dynamic_data_entry.natc_control = 0;                       
#else
    cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
    cntx_size_64 = rdd_context_entry_p->fc_ucast_flow_context_entry.command_list_length_32 +
                   RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset) / 4;
#endif
        
    BDMF_TRACE_INFO("\n Rdd ctx in 32bit = %d\n", cntx_size_64);
    /* Variable ctx size is in 8B multiple and zero_based */
    cntx_size_64 = (cntx_size_64 + 1) / 2 - 1;
    BDMF_TRACE_INFO("\n Rdd ctx in 64bit and zero_based = %d\n", cntx_size_64);
#ifdef PATH_STAT_WA
    cntx_size_64 = CTX_SIZE_128;
#endif
    BUG_ON(cntx_size_64 >= CTX_SIZE_NOT_USED);    
#if CHIP_VER >= RDP_GEN_60
    /* Second NATC result size can't be more than 80B */
    if (lookup_key_p->is_ctx_ext && cntx_size_64 > CTX_SIZE_80)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Second NATC var_size_ctx must be 80B or less\n");
#endif

    rc = rdd_ip_class_key_entry_var_size_ctx_compose(lookup_key_p, keyword, hash_keyword, cntx_size_64);
#else
    rc = rdd_ip_class_key_entry_compose(lookup_key_p, keyword);
#endif
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Generating ip flow key entry failed, error %d\n", rc);

    memcpy(natc_context_result_p, rdd_context_entry_p, sizeof(rdd_fc_context_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
#if CHIP_VER >= RDP_GEN_60
    if (lookup_key_p->is_ctx_ext)
        SWAPBYTES(natc_context_result_p, FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_COMMAND_LIST_DATA_OFFSET);
    else
#endif
        SWAPBYTES(natc_context_result_p, FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET);
#endif

#if defined(USE_NATC_VAR_CONTEXT_LEN)
    rc = drv_natc_key_result_entry_var_size_ctx_add(nat_id, tbl_idx, hash_keyword, keyword, (uint8_t *)&natc_context_entry,
        entry_index_p);
#else
    rc = drv_natc_key_result_entry_add(nat_id, tbl_idx, keyword, (uint8_t *)&natc_context_entry, entry_index_p);
#endif
    if (rc == BDMF_ERR_NO_MORE)
    {
        /* Hash table is full or there is a hash collision.
         * Downplay this specific error by only printing it with
         * BDMF_TRACE_INFO level.  BDMF_TRACE_RET will print it with 
         * BDMF_TRACE_ERR level.  RDPA_UCAST/RDPA_l2_UCAST will set
         * entry_index to INVALID with this error */
        BDMF_TRACE_INFO("Adding connection to nat cache failed due to no more available entry, rc = %d\n", rc);
        return rc;
    }
    else if (rc)
        BDMF_TRACE_RET(rc, "Adding connection to nat cache failed %d\n", rc);

    *entry_index_p = build_rdd_flow_id_for_natc(*entry_index_p, tbl_idx, nat_id);

    return 0;
}

int rdd_connection_entry_delete(bdmf_index flow_entry_index)
{
    int rc = BDMF_ERR_OK;
    natc_flow_id_t natc_flow_id = {.word = flow_entry_index};

    rc = drv_natc_entry_delete(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, 1);
    if (rc)
        BDMF_TRACE_RET(rc, "IP flow deletion failed, error=%d\n", rc);

    return 0;
}

int rdd_connection_entry_get(rdpa_traffic_dir unused, uint32_t entry_index,
    rdd_l3_flow_key_t *nat_cache_lkp_entry, bdmf_index *flow_entry_index, rdd_ctx_size *ctx_size)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint8_t sub_tbl_id;
    bdmf_boolean valid = 0;
    natc_flow_id_t natc_flow_id = {.word = entry_index};

    rc = drv_natc_key_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &valid, keyword);

    if (!valid)
        rc = BDMF_ERR_NOENT;

    if (rc)
        return rc;

    rdd_ip_class_key_entry_decompose(nat_cache_lkp_entry, &sub_tbl_id, keyword, ctx_size);

#if CHIP_VER < RDP_GEN_60    
    if (sub_tbl_id != NATC_SUB_TBL_IDX_L3)
        return BDMF_ERR_NOENT;
#endif

    *flow_entry_index = entry_index;
    return 0;
}

int rdd_connection_entry_search(rdd_ip_flow_t *get_connection, rdpa_traffic_dir direction,
    bdmf_index *entry_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint32_t hash_idx;
    uint32_t natc_flow_idx;
    uint8_t tbl_idx;
    uint8_t nat_id = rdd_natc_get_natc_id(get_connection->lookup_entry.lookup_port);
#if defined(CONFIG_RUNNER_FPI)
    tbl_idx = fpi_mode_to_natc_tbl_id(get_connection->lookup_entry.fpi_mode);
#else
#if defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
    tbl_idx = NATC_TBL_IDX_L3;
#else
    tbl_idx = _rdpa_port_get_natc_tbl_id(get_connection->lookup_entry.lookup_port);
#endif
#endif

#if defined(CONFIG_RUNNER_FPI)
    if (tbl_idx > FPI_NATC_TBL_IDX_LAST)
        return BDMF_ERR_NOENT;
#endif

    rc = rdd_ip_class_key_entry_compose(&get_connection->lookup_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Generating ip flow key entry failed, error %d\n", rc);

    rc = drv_natc_key_idx_get(nat_id, tbl_idx, keyword, &hash_idx, &natc_flow_idx);

    *entry_index = build_rdd_flow_id_for_natc(natc_flow_idx, tbl_idx, nat_id);

    return rc;
}

int rdd_context_entry_get(bdmf_index flow_entry_index, rdd_fc_context_t *context)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    natc_result_entry_t context_entry = {};
    uint8_t *ip_flow = (uint8_t *)&context_entry.rdd_ip_flow;
    natc_flow_id_t natc_flow_id = {.word = flow_entry_index};

    rc = drv_natc_result_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, (uint8_t *)&context_entry);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Retrieving context entry failed, error %d tbl_idx = %d natc_flow_idx = %d bdmf_idx %ld\n", 
                       rc, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, flow_entry_index);
    }

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ip_flow, FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET);
#endif

    if (!context_entry.rdd_ip_flow.fc_ucast_flow_context_entry.valid)
        rc = BDMF_ERR_NOENT;

    memcpy(context, ip_flow, sizeof(rdd_fc_context_t));

    return rc;
}

/* Wrapper function to be called from rdpa_mcast, mandating size for check */
int rdd_ucast_context_entry_get(bdmf_index flow_entry_index, void *context, uint32_t cntx_size)
{
    if (cntx_size != sizeof(rdd_fc_context_t))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Incorrect size %u != %u index = %ld\n", 
                       cntx_size, (uint32_t)sizeof(rdd_fc_context_t), flow_entry_index);
    }
    return rdd_context_entry_get(flow_entry_index, context);
}

int rdd_context_entry_modify(rdd_fc_context_t *context, bdmf_index flow_entry_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    natc_result_entry_t context_entry = {};
    uint8_t *ip_flow = (uint8_t *)&context_entry.rdd_ip_flow;
    natc_flow_id_t natc_flow_id = {.word = flow_entry_index};

    memcpy(ip_flow, context, sizeof(rdd_fc_context_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ip_flow, FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET);
#endif

    rc = drv_natc_result_entry_modify(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, (uint8_t *)&context_entry);

    if (rc)
        BDMF_TRACE_RET(rc, "Adding context entry failed, error %d\n", rc);

    return rc;
}

int rdd_context_entry_flwstat_get(bdmf_index flow_entry_index, rdd_fc_context_t *context_entry)
{
    return rdd_context_entry_get(flow_entry_index, context_entry);
}

int rdd_flow_counters_get(bdmf_index flow_entry_index, uint32_t *stat_packets, uint64_t *stat_bytes)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint64_t packets = 0;
    uint64_t bytes = 0;
    natc_flow_id_t natc_flow_id = {.word = flow_entry_index};
    rc = drv_natc_entry_counters_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &packets, &bytes);
    if (rc == BDMF_ERR_OK)
    {
        *stat_packets = (uint32_t)packets;
        *stat_bytes = bytes;
    }

    return rc;
}

/**** L2 Unicast connection and context functions ****/

int rdd_l2_connection_entry_add(rdd_l2_flow_t *add_connection, rdpa_traffic_dir direction /* not needed for XRDP */)  /* TODO: clean up */
{
    bdmf_error_t rc;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    rdpa_l2_flow_key_exclude_fields_t l2_flow_key_exclude = RDPA_L2_KEY_EXCLUDE_FIELDS;
    natc_result_entry_t context_entry = {};
    uint8_t *ip_flow = (uint8_t *)&context_entry.rdd_ip_flow;
    uint8_t tbl_idx;
#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* variable_legth_context_size = zero based
     * command_list_size as a multiple of 4 +
     * non_command_list_size as a multiple of 4
     * then divide by 2, to get 8B multiple for NATC
     */
    uint8_t hash_keyword[NATC_MAX_ENTRY_LEN] = {};
    rdd_ctx_size cntx_size_64;
    int cmdlist_offset;
#endif
    uint8_t nat_id = rdd_natc_get_natc_id(add_connection->lookup_entry.lookup_port);
#if defined(CONFIG_RUNNER_FPI)
     tbl_idx = fpi_mode_to_natc_tbl_id(add_connection->lookup_entry.fpi_mode);
#else
#if defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
    tbl_idx = NATC_TBL_IDX_L2;
#else
    tbl_idx = _rdpa_port_get_natc_tbl_id(add_connection->lookup_entry.lookup_port);
#endif
#endif

#if defined(CONFIG_RUNNER_FPI)
    if (tbl_idx > FPI_NATC_TBL_IDX_LAST)
        return BDMF_ERR_RANGE;
#endif

#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* non_command_list_size (fix_context) should be 4B multiple */
    BUG_ON((offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list)) & 0x3);

#if CHIP_VER >= RDP_GEN_60
    if (add_connection->lookup_entry.is_ctx_ext)
        cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT, command_list_data);
    else
        cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);

    cntx_size_64 = add_connection->context_entry.fc_ucast_flow_context_dynamic_data_entry.natc_control +
                   RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset) / 4;
    /* zero natc counters */    
    add_connection->context_entry.fc_ucast_flow_context_dynamic_data_entry.natc_control = 0;
#else
    cmdlist_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
    cntx_size_64 = add_connection->context_entry.fc_ucast_flow_context_entry.command_list_length_32 +
                   RDD_DDR_CONTEXT_SIZE_ADJUST(cmdlist_offset) / 4;
#endif

    BDMF_TRACE_INFO("\n Rdd ctx in 32bit = %d\n", cntx_size_64);
    /* Variable ctx size is in 8B multiple and zero_based */
    cntx_size_64 = (cntx_size_64 + 1) / 2 - 1;
#ifdef PATH_STAT_WA
    cntx_size_64 = CTX_SIZE_128;
#endif
    BDMF_TRACE_INFO("\n Rdd ctx in 64bit and zero_based = %d\n", cntx_size_64);

    BUG_ON(cntx_size_64 >= CTX_SIZE_NOT_USED); 
#if CHIP_VER >= RDP_GEN_60
    /* Second NATC result size can't be more than 80B */
    if (add_connection->lookup_entry.is_ctx_ext && cntx_size_64 > CTX_SIZE_80)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Second NATC var_size_ctx must be 80B or less\n");
#endif
        
    rc = rdd_l2_flow_key_var_size_ctx_compose(l2_flow_key_exclude, &add_connection->lookup_entry,
        keyword, hash_keyword, cntx_size_64);
#else
    rc = rdd_l2_flow_key_compose(l2_flow_key_exclude, &add_connection->lookup_entry, keyword);
#endif
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Generating L2 flow key entry failed, error %d\n", rc);

    memcpy(ip_flow, &add_connection->context_entry, sizeof(rdd_fc_context_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
#if CHIP_VER >= RDP_GEN_60
    if (add_connection->lookup_entry.is_ctx_ext)
        SWAPBYTES(ip_flow, FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_COMMAND_LIST_DATA_OFFSET);
    else
#endif
        SWAPBYTES(ip_flow, FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET);
#endif

#if defined(USE_NATC_VAR_CONTEXT_LEN)
    rc = drv_natc_key_result_entry_var_size_ctx_add(nat_id, tbl_idx, hash_keyword, keyword, (uint8_t *)&context_entry, &add_connection->entry_index);
#else
    rc = drv_natc_key_result_entry_add(nat_id, tbl_idx, keyword, (uint8_t *)&context_entry, &add_connection->entry_index);
#endif
    if (rc == BDMF_ERR_NO_MORE)
    {
        /* Hash table is full or there is a hash collision.
         * Downplay this specific error by only printing it with
         * BDMF_TRACE_INFO level.  BDMF_TRACE_RET will print it with 
         * BDMF_TRACE_ERR level.  RDPA_UCAST/RDPA_l2_UCAST will set
         * entry_index to INVALID with this error */
        BDMF_TRACE_INFO("Adding connection to nat cache failed due to no more available entry, rc = %d\n", rc);
        return rc;
    }
    else if (rc)
        BDMF_TRACE_RET(rc, "Adding connection to nat cache failed %d\n", rc);

    add_connection->entry_index = build_rdd_flow_id_for_natc(add_connection->entry_index, tbl_idx, nat_id);

    return 0;
}

int rdd_l2_connection_entry_delete(bdmf_index flow_entry_index)
{
    return rdd_connection_entry_delete(flow_entry_index);
}

int rdd_l2_connection_entry_get(uint32_t entry_index,
    rdd_l2_flow_key_t *nat_cache_lkp_entry, bdmf_index *flow_entry_index, rdd_ctx_size *ctx_size)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint8_t sub_tbl_id;
    bdmf_boolean valid = 0;
    natc_flow_id_t natc_flow_id = {.word = entry_index};

    rc = drv_natc_key_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &valid, keyword);

    if (!valid)
        rc = BDMF_ERR_NOENT;

    if (rc)
        return rc;

    rdd_l2_flow_key_decompose(nat_cache_lkp_entry, &sub_tbl_id, keyword, ctx_size);

#if CHIP_VER < RDP_GEN_60    
    if (sub_tbl_id != NATC_SUB_TBL_IDX_L2)
        return BDMF_ERR_NOENT;
#endif

    /* Flow direction is stored in context - no reason to derive from NATC table ID */

    *flow_entry_index = entry_index;

    return 0;
}

int rdd_l2_connection_entry_search(rdd_l2_flow_t *get_connection, rdpa_traffic_dir direction,
    bdmf_index *entry_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint32_t hash_idx;
    rdpa_l2_flow_key_exclude_fields_t l2_flow_key_exclude = RDPA_L2_KEY_EXCLUDE_FIELDS;
    uint8_t tbl_idx;
    uint32_t natc_flow_idx;
    uint8_t nat_id = rdd_natc_get_natc_id(get_connection->lookup_entry.lookup_port);

#if defined(CONFIG_RUNNER_FPI)
    tbl_idx = fpi_mode_to_natc_tbl_id(get_connection->lookup_entry.fpi_mode);
#else
#if defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
    tbl_idx = NATC_TBL_IDX_L2;
#else
    tbl_idx = _rdpa_port_get_natc_tbl_id(get_connection->lookup_entry.lookup_port);
#endif
#endif
    

#if defined(CONFIG_RUNNER_FPI)
    if (tbl_idx > FPI_NATC_TBL_IDX_LAST)
        return BDMF_ERR_NOENT;
#endif

    rc = rdd_l2_flow_key_compose(l2_flow_key_exclude, &get_connection->lookup_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Generating ip flow key entry failed, error %d\n", rc);

    rc = drv_natc_key_idx_get(nat_id, tbl_idx, keyword, &hash_idx, &natc_flow_idx);

    *entry_index = build_rdd_flow_id_for_natc(natc_flow_idx, tbl_idx, nat_id);

    return rc;
}

int rdd_l2_context_entry_get(bdmf_index flow_entry_index, rdd_fc_context_t *context)
{
    return rdd_context_entry_get(flow_entry_index, context);
}

int rdd_l2_context_entry_flwstat_get(bdmf_index flow_entry_index, rdd_fc_context_t *context_entry)
{
    return rdd_context_entry_get(flow_entry_index, context_entry);
}

int rdd_l2_context_entry_modify(rdd_fc_context_t *context_entry, bdmf_index entry_index)
{
    return rdd_context_entry_modify(context_entry, entry_index);
}

int rdd_l2_flow_counters_get(bdmf_index flow_entry_index, uint32_t *packets, uint64_t *bytes)
{
    return rdd_flow_counters_get(flow_entry_index, packets, bytes);
}

void _ucast_prepare_service_queue_params(const rdpa_ip_flow_info_t * const info,
                                    rdd_fc_context_t *rdd_context_entry)
{
    const rdpa_ip_flow_result_t *result = &info->result;
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_context_entry->fc_ucast_flow_context_entry;
    port_drv_priv_t *port;
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_context_entry->fc_ucast_flow_context_eth_xtm_entry;
    int channel = 0, priority = 0;
    int rc_id, rc;
#if (CHIP_VER >= RDP_GEN_100)
    int sq_qm_queue_id = 0;

    if (result->is_service_queue)
    {
        channel = RDPA_DS_SERVICE_Q_CHANNEL;
        rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, result->service_q_id, &rc_id, &sq_qm_queue_id);
        if (rc)
        {
            BDMF_TRACE_DBG("Cannot find qm queue associated with service_q_id %d. Bypassing service queue preparation.\n", (int)result->service_q_id);
            return;
        }

        /* For CRDP DHD and WFD the first level queue is calculated in the PP based on the qset index stored in rdd_ucast_all->service_queue_id.
         * The latter is only 5 bits so we can't use it to store the full queue_id. The second level queue in SERVICE_Q_TO_EGRESS_Q in the TM Runner. */
        rdd_ucast_all->service_queue_id = (sq_qm_queue_id - drv_qm_get_sq_start()) / SERVICE_Q_QSET_SIZE;
    }
#else
    rdd_ucast_all->service_queue_id = result->service_q_id;
#endif
    rdd_ucast_all->is_service_queue = result->is_service_queue;

    /* In case of the flooding master replication */
    if (result->is_flood && info->key.client_idx == 0)
        return;

    BUG_ON(!result->port_egress_obj);

    port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

#if (CHIP_VER >= RDP_GEN_100)
    /* Handle WLAN service queue configuration before the PORT_IS_CPU_BOUND return. */
    if (PORT_IS_WLAN(port) && rdd_ucast_all->is_service_queue == 1)
    {
        uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start();
        if (result->rnr.is_wfd)
        {
            local_first_level_q += SERVICE_Q_QSET_CPU_PORT_OFFSET;
            rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
        }
        else
        {
            local_first_level_q += SERVICE_Q_QSET_DHD_PORT_OFFSET;
            uint32_t radio_idx;

            for (radio_idx = 0; radio_idx < 4; radio_idx++)
            {
                rc = rc ? rc : rdd_set_service_q_to_egress_q(local_first_level_q+radio_idx, QM_QUEUE_DHD_TX_POST_0+radio_idx);
            }
        }
        if (rc)
        {
            BDMF_TRACE_ERR("ucast: WLAN service queue configuration failed (local_first_level_q %u is already paired) status:%s\n", local_first_level_q, bdmf_strerror(rc));
            return;
        }
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (rdpa_port_is_port_gdx(result->port_egress_obj) && rdd_ucast_all->is_service_queue == 1)
    {
        /* GDX TX packets are handed to the CPU like WFD-NIC service queue packets, so they
         * share the CPU_PORT_OFFSET slot in the qset (both land on QM_QUEUE_CPU_RX_NORMAL). */
        uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_CPU_PORT_OFFSET;

        rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
        if (rc)
        {
            BDMF_TRACE_ERR("ucast: GDX service queue configuration failed (local_first_level_q %u is already paired) status:%s\n", local_first_level_q, bdmf_strerror(rc));
            return;
        }
    }
#endif
#endif

    /* Don't proceed any further to set the queue if it is not physical port */
    if (PORT_IS_CPU_BOUND(port))
        return;

    if (PORT_IS_PON_OR_DSL(port))
    {
        rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index,
                 result->wan_flow, result->queue_id, &channel, &rc_id, &priority);
    }
    else
    {
        rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, result->queue_id, &rc_id, &priority);
    }
    if (rc)
    {
        BDMF_TRACE_DBG("ucast: egress queue %u is not configured. rc: %d\n", result->queue_id, rc);
        return;
    }
    rdd_ucast_all->is_wred_high_prio = !result->drop_eligibility;

#if (CHIP_VER >= RDP_GEN_100)
    /* Handle LAN service queue configuration after the PORT_IS_CPU_BOUND return, 
     * as rdd_ucast_eth_xtm->queue is in overlay and shouldn't be touched if not in LAN. */
    if (rdd_ucast_all->is_service_queue == 1)
    {
        /* For CRDP: the first level queue is stored in rdd_ucast_eth_xtm->queue,
         *           the second level queue is stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table.
         * For XRDP: the first level queue is stored in rdd_ucast_all->service_queue_id,
         *           the second level queue will be stored in rdd_ucast_eth_xtm->queue. */

        int local_first_level_q = sq_qm_queue_id + PORT_OBJECT_VPORT_GET(port) - tm_global_get_qm_base_address(TMGROUP_SERVICE_Q, QM_DS /*Single QM*/);
        rc = rdd_set_service_q_to_egress_q(local_first_level_q, priority);
        if (rc)
        {
            BDMF_TRACE_ERR("ucast: LAN service queue reconfiguration failed because new queue is already paired status:%s\n", bdmf_strerror(rc));
            return;
        }

        rdd_ucast_eth_xtm->queue = sq_qm_queue_id + PORT_OBJECT_VPORT_GET(port);
    }
    else
#endif
        rdd_ucast_eth_xtm->queue = priority;
}


/* "ipv6_table" attribute read callback */
int ucast_attr_ds_wan_udp_filter_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                             bdmf_index index, void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "ipv6_table" attribute add callback */
int ucast_attr_ds_wan_udp_filter_add(struct bdmf_object *mo, struct bdmf_attr *ad,
                                            bdmf_index *index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "ipv6_table" attribute delete callback */
int ucast_attr_ds_wan_udp_filter_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/*
 * ucast attribute access
 */

/* "fc_global_cfg" attribute "read" callback */
int ucast_fc_global_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_fc_global_cfg_t *global_cfg = (rdpa_fc_global_cfg_t *)val;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(mo);

    /* read the current flow cache global configuration settings from the RDD */
    memset(global_cfg, 0, sizeof(*global_cfg));

    global_cfg->fc_accel_mode = (uint32_t)rdd_natc_l2_fc_get();
    global_cfg->fc_pbit_key_mode = rdd_natc_pbit_key_mode_get();
    global_cfg->fc_tcp_ack_mflows = (bdmf_boolean) rdd_tcp_ack_priority_flow_get();
    global_cfg->fc_tos_mflows = ucast->tos_mflows;

    return 0;
}

/* "fc_global_cfg" attribute write callback */
int ucast_fc_global_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    rdpa_fc_global_cfg_t *global_cfg = (rdpa_fc_global_cfg_t *)val;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(mo);

    rdd_natc_l2_fc_enable(global_cfg->fc_accel_mode);
    rdd_tcp_ack_priority_flow_set(global_cfg->fc_tcp_ack_mflows);
    ucast->tos_mflows = global_cfg->fc_tos_mflows;

    if (mo->state != bdmf_state_active)
        rdd_natc_pbit_key_mode_set(global_cfg->fc_pbit_key_mode);

    return 0;
}

void ucast_drv_init_ex(void)
{
}

