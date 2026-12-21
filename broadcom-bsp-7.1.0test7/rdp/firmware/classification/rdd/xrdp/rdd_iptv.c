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
#include "rdd_platform.h"
#include "rdd_crc.h"
#include "rdd_iptv.h"
#include "rdp_mm.h"
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
#include "rdd_ip_class.h"
#endif
#if defined(BCM_DSL_XRDP)
#include "rdd_init.h"
#endif

IPTV_DDR_CONTEXT_ENTRY_STRUCT *g_ctx_tbl_ptr = NULL;
rdpa_iptv_lookup_method g_iptv_method = iptv_lookup_method_group_ip;

#define L2_MCAST_METHOD() ((g_iptv_method == iptv_lookup_method_mac) || (g_iptv_method == iptv_lookup_method_mac_vid))
#define VID_IN_MCAST_METHOD() ((g_iptv_method == iptv_lookup_method_group_ip_src_ip_vid) || (g_iptv_method == iptv_lookup_method_mac_vid))
#define SRC_IP_IN_MCAST_METHOD() ((g_iptv_method == iptv_lookup_method_group_ip_src_ip) || (g_iptv_method == iptv_lookup_method_group_ip_src_ip_vid))
extern bdmf_fastlock iptv_lock;

/* IPTV ddr linked list */
uint32_t g_head_idx;
uint32_t g_free_linked_list[RDD_IPTV_DDR_CONTEXT_TABLE_SIZE + 1];
uint16_t g_fpm_base_buffer_size;



static void _rdd_iptv_linked_list_init(void)
{
    uint32_t i;
    g_head_idx = 0;

    for (i = 0; i < (RDD_IPTV_DDR_CONTEXT_TABLE_SIZE); i++)
    {
        g_free_linked_list[i] = i+1;
    }
    g_free_linked_list[i] = IPTV_CTX_ENTRY_IDX_NULL;
}

static void _rdd_iptv_ctx_entry_alloc(uint32_t *entry_idx)
{
    if (g_head_idx < RDD_IPTV_DDR_CONTEXT_TABLE_SIZE && g_free_linked_list[g_head_idx] != IPTV_CTX_ENTRY_IDX_NULL)
    {
        *entry_idx = g_head_idx;
        g_head_idx = g_free_linked_list[g_head_idx];
    }
    else
    {
        *entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
    }
}

static void _rdd_iptv_ctx_entry_free(uint32_t entry_idx)
{
    if (entry_idx >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
        return;

    g_free_linked_list[entry_idx] = g_head_idx;
    g_head_idx = entry_idx;
}

int rdd_iptv_ctx_table_ddr_init(uint16_t fpm_min_pool_size)
{
    uint32_t i, hi, lo;
    bdmf_phys_addr_t phys_addr_p;

    g_ctx_tbl_ptr = (IPTV_DDR_CONTEXT_ENTRY_STRUCT *)rdp_mm_aligned_alloc(IPTV_DDR_CTX_TBL, &phys_addr_p);

    if (!g_ctx_tbl_ptr)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Can't allocate IPTV ddr table");
    GET_ADDR_HIGH_LOW(hi, lo, phys_addr_p);
    bdmf_trace("IPTV ddr base addr: 0x%08x%08x\n", hi, lo);

    RDD_IPTV_DDR_CTX_TABLE_ADDRESS_LOW_WRITE_G(lo, RDD_IPTV_DDR_CTX_TABLE_ADDRESS_ADDRESS_ARR, 0);
    RDD_IPTV_DDR_CTX_TABLE_ADDRESS_HIGH_WRITE_G(hi, RDD_IPTV_DDR_CTX_TABLE_ADDRESS_ADDRESS_ARR, 0);


    GET_ADDR_HIGH_LOW(hi, lo, (uintptr_t)g_ctx_tbl_ptr);
    bdmf_trace("IPTV virtual ddr base addr: %px\n", g_ctx_tbl_ptr);
    _rdd_iptv_linked_list_init();

    for (i = 0; i < RDD_IPTV_DDR_CONTEXT_TABLE_SIZE; i++)
    {
        IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry;
        uint8_t *ddr_ctx = (uint8_t *)&ddr_ctx_entry;
        MEMCPY_FROM_DDR(ddr_ctx, &g_ctx_tbl_ptr[i], sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#endif
        ddr_ctx_entry.valid = 0;
        ddr_ctx_entry.next_entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#endif
        MEMCPY_TO_DDR((uint8_t *)&g_ctx_tbl_ptr[i], ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
    }

    g_fpm_base_buffer_size = fpm_min_pool_size;
    return BDMF_ERR_OK;
}

void rdd_iptv_ctx_table_ddr_destroy(void)
{
    if (!g_ctx_tbl_ptr)
        return;

    /* All entries are already invalid here: iptv_table_reset() deletes every channel via
     * rdd_iptv_result_entry_delete() (which clears .valid) before this runs, and unused
     * slots were zeroed at init. This barrier just orders those DDR writes ahead of
     * detaching the base pointer below, so a Runner task resuming mid-walk on a
     * just-deleted entry (mcast_whitelist_lookup() / iptv.uc's load loop, which re-read
     * the base every iteration) is guaranteed to observe valid=0 rather than a stale read. */
    WMB();

    /* The two 32-bit SRAM writes below are not hardware-atomic; this ordering narrows,
     * but cannot fully close, a task reading exactly between them. */
    RDD_IPTV_DDR_CTX_TABLE_ADDRESS_HIGH_WRITE_G(0, RDD_IPTV_DDR_CTX_TABLE_ADDRESS_ADDRESS_ARR, 0);
    WMB();
    RDD_IPTV_DDR_CTX_TABLE_ADDRESS_LOW_WRITE_G(0, RDD_IPTV_DDR_CTX_TABLE_ADDRESS_ADDRESS_ARR, 0);

    rdp_mm_aligned_free(g_ctx_tbl_ptr, IPTV_DDR_CTX_TBL);
    g_ctx_tbl_ptr = NULL;
}

/* module init */
int rdd_iptv_module_init(const rdd_module_t *module)
{
#if !defined(RDP_UFC)
    RDD_IPTV_CFG_RES_OFFSET_WRITE_G(module->res_offset, module->cfg_ptr, 0);
    RDD_IPTV_CFG_CONTEXT_OFFSET_WRITE_G(module->context_offset, module->cfg_ptr, 0);
    RDD_IPTV_CFG_KEY_OFFSET_WRITE_G(((iptv_params_t *)module->params)->key_offset, module->cfg_ptr, 0);
    RDD_IPTV_CFG_HASH_TBL_IDX_WRITE_G(((iptv_params_t *)module->params)->hash_tbl_idx, module->cfg_ptr, 0);
#endif
    return 0;
}

void rdd_iptv_lkp_method_set(rdpa_iptv_lookup_method method)
{
    g_iptv_method = (uint8_t)method;
#if (defined(MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT) && !defined(RDP_UFC))
    RDD_BTRACE("rdd iptv set lookup method is: %d\n", method);
    RDD_IPTV_CFG_L2_MCAST_WRITE_G(L2_MCAST_METHOD(), RDD_IPTV_CFG_TABLE_ADDRESS_ARR, 0);
#endif
}

void rdd_common_l3_hash_key_entry_compose(rdd_hash_channel_key_t *key, IPTV_HASH_LKP_ENTRY_STRUCT *hash_key_entry)
{
    uint32_t ip_addr;

    if (key->mcast_group.l3.gr_ip.family == bdmf_ip_family_ipv4)
    {
    	hash_key_entry->dst_ip_or_mac_low = key->mcast_group.l3.gr_ip.addr.ipv4;
    }
    else
    {
        rdd_crc_ipv6_addr_calc(&key->mcast_group.l3.gr_ip, &ip_addr);
        hash_key_entry->dst_ip_or_mac_low = ip_addr;
        hash_key_entry->addr_high = key->mcast_group.l3.gr_ip.family;
    }
}

void rdd_iptv_hash_key_entry_compose(rdd_hash_channel_key_t *key, IPTV_HASH_LKP_ENTRY_STRUCT *hash_key_entry)
{
    uint32_t i;

    RDD_BTRACE("Composing key for IPTV lkp from %px to %px\n", key, hash_key_entry);
    if (L2_MCAST_METHOD())
    {
        hash_key_entry->addr_high = ((uint32_t)key->mcast_group.mac.b[0] << 8) | key->mcast_group.mac.b[1];

    	for (i = 0; i < sizeof(uint32_t); i++)
    		hash_key_entry->dst_ip_or_mac_low = (hash_key_entry->dst_ip_or_mac_low << 8) | key->mcast_group.mac.b[2 + i];
    }
    else
    {
        rdd_common_l3_hash_key_entry_compose(key, hash_key_entry);
    }
}

void rdd_iptv_hash_key_entry_decompose(IPTV_HASH_LKP_ENTRY_STRUCT hash_key_entry, rdd_hash_channel_key_t *key)
{
    uint32_t i;

    RDD_BTRACE("Decomposing key for IPTV lkp from %px to %px\n", &hash_key_entry, key);
    if (L2_MCAST_METHOD())
    {
        key->mcast_group.mac.b[0] = hash_key_entry.addr_high >> 8;
        key->mcast_group.mac.b[1] = hash_key_entry.addr_high & 0xFF;
        for (i = 0; i < sizeof(uint32_t); i++)
            key->mcast_group.mac.b[5 - i] = (hash_key_entry.dst_ip_or_mac_low >> (8 * i)) & 0xFF;
    }
    else
    {
        key->mcast_group.l3.gr_ip.family =  hash_key_entry.addr_high;
        key->mcast_group.l3.gr_ip.addr.ipv4 = hash_key_entry.dst_ip_or_mac_low;
    }
}

void rdd_iptv_hash_result_entry_compose(uint32_t ctx_idx, IPTV_HASH_RESULT_ENTRY_STRUCT *hash_result_entry)
{
    RDD_BTRACE("Composed ctx index for resust entry is: %d\n", ctx_idx);
    hash_result_entry->ctx_idx = ctx_idx;
    /* MS Bytes are occupied in aligned result */
}

void rdd_iptv_hash_result_entry_decompose(IPTV_HASH_RESULT_ENTRY_STRUCT hash_result_entry, uint32_t *ctx_idx)
{
    RDD_BTRACE("Decomposed ctx index for result entry is: %d\n", hash_result_entry.ctx_idx);
    *ctx_idx = hash_result_entry.ctx_idx;
}

static int _rdd_iptv_ddr_ctx_idx_check(uint32_t entry_idx)
{
    if (!g_ctx_tbl_ptr || entry_idx >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
        BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid IPTV DDR context index %u\n", entry_idx);
    return BDMF_ERR_OK;
}

int rdd_iptv_ddr_context_entry_get(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry, uint32_t entry_idx)
{
    uint8_t *ddr_ctx = (uint8_t *)ddr_ctx_entry;
    int rc;

    RDD_BTRACE("Copying from entry index %d in DDR table\n", entry_idx);
    rc = _rdd_iptv_ddr_ctx_idx_check(entry_idx);
    if (rc)
    {
        memset(ddr_ctx_entry, 0, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
        return rc;
    }
    bdmf_fastlock_lock(&iptv_lock);
    MEMCPY_FROM_DDR(ddr_ctx, &g_ctx_tbl_ptr[entry_idx], sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#endif
    bdmf_fastlock_unlock(&iptv_lock);

    return BDMF_ERR_OK;
}

static void _rdd_iptv_write_ddr_context(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry, uint32_t entry_idx)
{
    uint8_t *ddr_ctx = (uint8_t *)ddr_ctx_entry;

    RDD_BTRACE("Copying to entry index %d in DDR table\n", entry_idx);
    if (_rdd_iptv_ddr_ctx_idx_check(entry_idx))
        return;
    bdmf_fastlock_lock(&iptv_lock);
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
#endif
    MEMCPY_TO_DDR((uint8_t *)&g_ctx_tbl_ptr[entry_idx], ddr_ctx, sizeof(IPTV_DDR_CONTEXT_ENTRY_STRUCT));
    bdmf_fastlock_unlock(&iptv_lock);
}
    
#if defined(BCM_DSL_XRDP)
static void _rdd_iptv_gpe_result_entry_key_params_compose(rdd_hash_channel_key_t *key,
                                                          IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry)
{
    IPTV_GPE_BASED_RESULT_STRUCT *ddr_ctx_gpe = (IPTV_GPE_BASED_RESULT_STRUCT *)&ddr_ctx_entry->result;

    ddr_ctx_gpe->num_vlan_tags = key->num_vlan_tags;
    ddr_ctx_gpe->any_inner_vid = (key->inner_vid == ANY_VID) ? 1 : 0;
    ddr_ctx_gpe->inner_vid = key->inner_vid;
}
#endif

static void _rdd_iptv_result_entry_key_params_compose(rdd_hash_channel_key_t *key,
    IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry)
{
    bdmf_ip_t *src_ip;
    uint32_t is_ipv6, any_vid, any_src_ip, addr = 0;
#if defined(BCM_DSL_XRDP)
    _rdd_iptv_gpe_result_entry_key_params_compose(key, ddr_ctx_entry);
#endif
    any_vid = key->vid == ANY_VID;
    is_ipv6 = key->mcast_group.l3.gr_ip.family == bdmf_ip_family_ipv6;
    ddr_ctx_entry->any_vid = any_vid;

    RDD_BTRACE("Compose result entry key params in DDR, key: %px , ddr ctx: %px\n", key, ddr_ctx_entry);
    if (!any_vid)
        ddr_ctx_entry->vid = key->vid;
    if (L2_MCAST_METHOD())
    {
        ddr_ctx_entry->any_src_ip = 1;
        return;
    }

    if (is_ipv6)
    {
        ddr_ctx_entry->ip_ver = is_ipv6;
        memcpy(ddr_ctx_entry->dst_ipv6_addr, key->mcast_group.l3.gr_ip.addr.ipv6.data,
                RDD_IPTV_DDR_CONTEXT_ENTRY_DST_IPV6_ADDR_NUMBER);
    }
    if (!SRC_IP_IN_MCAST_METHOD())
    {
        ddr_ctx_entry->any_src_ip = 1;
        return;
    }

    src_ip = &key->mcast_group.l3.src_ip;
    any_src_ip = bdmf_ip_is_zero(src_ip);
    ddr_ctx_entry->any_src_ip = any_src_ip;
    if (any_src_ip)
        return;

    if (is_ipv6)
    {
        memcpy(ddr_ctx_entry->src_ipv6_addr, key->mcast_group.l3.src_ip.addr.ipv6.data,
            RDD_IPTV_DDR_CONTEXT_ENTRY_SRC_IPV6_ADDR_NUMBER);
        rdd_crc_ipv6_addr_calc(&key->mcast_group.l3.src_ip, &addr);
    }
    else
        addr = src_ip->addr.ipv4;
    ddr_ctx_entry->src_ip = addr;
}

#if defined(BCM_DSL_XRDP)
static void _rdd_iptv_gpe_result_entry_key_params_decompose(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry,
    rdd_hash_channel_key_t *key)
{
    IPTV_GPE_BASED_RESULT_STRUCT *ddr_ctx_gpe = (IPTV_GPE_BASED_RESULT_STRUCT *)&ddr_ctx_entry->result;

    key->num_vlan_tags = ddr_ctx_gpe->num_vlan_tags;

    if (ddr_ctx_gpe->any_inner_vid)
        key->inner_vid = ANY_VID;
    else
        key->inner_vid = ddr_ctx_gpe->inner_vid;
}
#endif

static void _rdd_iptv_result_entry_key_params_decompose(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry,
        rdd_hash_channel_key_t *key)
{
    RDD_BTRACE("Decompose result entry key params in DDR, key: %px , ddr ctx: %px\n", key, ddr_ctx_entry);
    RDD_BTRACE("Ddr_ctx_entry: valid = %d, ip_ver = %d, any_vid = %d, "
        "any_src_ip = %d, vid = %d, next_entry_idx = %d, "
        "ssid_vector_0_or_flooding_vport = 0x%x,  ssid_vector_1 = 0x%x, ssid_vector_2 = 0x%x, "
        "egress_ports_vector = 0x%x\n",
        ddr_ctx_entry->valid, ddr_ctx_entry->ip_ver, ddr_ctx_entry->any_vid,
        ddr_ctx_entry->any_src_ip, ddr_ctx_entry->vid, ddr_ctx_entry->next_entry_idx,
        ddr_ctx_entry->ssid_vector_0_or_flooding_vport, ddr_ctx_entry->ssid_vector_1, ddr_ctx_entry->ssid_vector_2,
        ddr_ctx_entry->egress_ports_vector);
#if defined(BCM_DSL_XRDP)
    _rdd_iptv_gpe_result_entry_key_params_decompose(ddr_ctx_entry, key);
#endif
#if defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT)
    key->rdd_vport = ddr_ctx_entry->rdd_vport;
#endif
    if (ddr_ctx_entry->any_vid)
        key->vid = ANY_VID;
    else
        key->vid = ddr_ctx_entry->vid;
    if (L2_MCAST_METHOD())
        return;

    key->mcast_group.l3.gr_ip.family = ddr_ctx_entry->ip_ver;
    key->mcast_group.l3.src_ip.family = ddr_ctx_entry->ip_ver;

    if (ddr_ctx_entry->ip_ver == bdmf_ip_family_ipv6)
        memcpy(key->mcast_group.l3.gr_ip.addr.ipv6.data, ddr_ctx_entry->dst_ipv6_addr,
            RDD_IPTV_DDR_CONTEXT_ENTRY_SRC_IPV6_ADDR_NUMBER);

#if !defined(BCM_DSL_XRDP)
    if (!ddr_ctx_entry->src_ip)
        return;
#endif

    if (ddr_ctx_entry->ip_ver == bdmf_ip_family_ipv4)
        key->mcast_group.l3.src_ip.addr.ipv4 = ddr_ctx_entry->src_ip;
    else
        memcpy(key->mcast_group.l3.src_ip.addr.ipv6.data, ddr_ctx_entry->src_ipv6_addr,
            RDD_IPTV_DDR_CONTEXT_ENTRY_SRC_IPV6_ADDR_NUMBER);
}

#if defined(BCM_DSL_XRDP)

static void _rdd_iptv_gpe_result_decompose(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry,
                                           uint8_t *ic_ctx)
{
    IPTV_GPE_BASED_RESULT_STRUCT *ddr_ctx_gpe =
        (IPTV_GPE_BASED_RESULT_STRUCT *)&ddr_ctx_entry->result;
    IPTV_GPE_BASED_RESULT_STRUCT *gpe_entry = (IPTV_GPE_BASED_RESULT_STRUCT *)ic_ctx;

    gpe_entry->is_routed = ddr_ctx_gpe->is_routed;
    gpe_entry->mtu = ddr_ctx_gpe->mtu;
    gpe_entry->port_buffer_addr_high = ddr_ctx_gpe->port_buffer_addr_high;
    gpe_entry->port_buffer_addr_low = ddr_ctx_gpe->port_buffer_addr_low;
    memcpy(gpe_entry->l3_command_list, ddr_ctx_gpe->l3_command_list,
           RDD_IPTV_GPE_BASED_RESULT_L3_COMMAND_LIST_NUMBER);
}
#endif

static void _rdd_iptv_result_entry_compose(rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx,
    IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry)
{
    RDD_BTRACE("Compose result entry, entry: %px , IC ctx: %px, DDR ctx: %px\n"
            , iptv_entry, ic_ctx, ddr_ctx_entry);
    if (ddr_ctx_entry->valid)
        _rdd_iptv_result_entry_key_params_decompose(ddr_ctx_entry, &iptv_entry->rdd_key);
    _rdd_iptv_result_entry_key_params_compose(&iptv_entry->rdd_key, ddr_ctx_entry);

    ddr_ctx_entry->any_vid = (iptv_entry->rdd_key.vid == ANY_VID) ? 1 : 0; 

    /* If multicast learning mode is enabled, HASH context is used for whitelist lookup only */
    RDD_BTRACE("Composed ddr_ctx_entry: valid = %d, ip_ver = %d, any_vid = %d, any_src_ip = %d, src_ip = 0x%x, "
        "vid = %d, next_entry_idx = %d\n", ddr_ctx_entry->valid, ddr_ctx_entry->ip_ver, ddr_ctx_entry->any_vid,
        ddr_ctx_entry->any_src_ip, ddr_ctx_entry->src_ip, ddr_ctx_entry->vid, ddr_ctx_entry->next_entry_idx);
}

static void _rdd_iptv_result_entry_decompose(IPTV_DDR_CONTEXT_ENTRY_STRUCT *ddr_ctx_entry,
    rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx)
{
    RDD_BTRACE("Decompose result entry, entry: %px , IC ctx: %px, DDR ctx: %px\n", iptv_entry, ic_ctx, ddr_ctx_entry);
    _rdd_iptv_result_entry_key_params_decompose(ddr_ctx_entry, &iptv_entry->rdd_key);

#if !defined(BCM_DSL_XRDP)
#if defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT)
    iptv_entry->rdd_key.rdd_vport = ddr_ctx_entry->rdd_vport;
#endif
    /* channel vid did not shown correctly on exam command for PON */
    if (ddr_ctx_entry->any_vid)
        iptv_entry->rdd_key.vid = ANY_VID;
    else
        iptv_entry->rdd_key.vid = ddr_ctx_entry->vid;

    if (ic_ctx)
    {
        uint8_t i;
        /* XXX: Update WLAN TC */
        for (i = 0; ic_ctx && i < RDD_IPTV_RULE_BASED_RESULT_RULE_NUMBER; i++)
            ic_ctx[i] = ddr_ctx_entry->result[i];
    }
#else
    iptv_entry->replications = ddr_ctx_entry->replications;

    if (ic_ctx)
        _rdd_iptv_gpe_result_decompose(ddr_ctx_entry, ic_ctx);
#endif
}

static int _rdd_iptv_check_entry_precedence(IPTV_DDR_CONTEXT_ENTRY_STRUCT new_ctx, IPTV_DDR_CONTEXT_ENTRY_STRUCT next_ctx)
{
    uint8_t new_any, next_any;

    if (L2_MCAST_METHOD())
    {
        new_any = new_ctx.any_vid;
        next_any = next_ctx.any_vid;
        if (!new_any && next_any)
            return 0;
    }

    /* both entries any-vid is set*/
    if (SRC_IP_IN_MCAST_METHOD())
    {
        new_any = new_ctx.any_src_ip;
        next_any =  next_ctx.any_src_ip;

        if (!new_any && next_any)
            return 0;
    }

    return 1;
}

int rdd_iptv_result_entry_add(rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx, uint32_t *head_idx, uint32_t cntr_id,
    uint32_t *entry_idx)
{
    int rc;
    uint32_t next_entry_idx, prev_entry_idx;
    IPTV_DDR_CONTEXT_ENTRY_STRUCT new_ctx = {}, head_ctx = {}, prev_ctx = {}, cur_ctx = {};

    RDD_BTRACE("Add result entry, entry: %px , IC ctx: %px, head idx: %d, entry idx: %d\n",
         iptv_entry, ic_ctx, head_idx ? *head_idx : -1, *entry_idx);
    if (!g_ctx_tbl_ptr)
        return BDMF_ERR_INTERNAL;

    prev_entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
    rc = BDMF_ERR_OK;
    _rdd_iptv_ctx_entry_alloc(entry_idx);
    if (*entry_idx == IPTV_CTX_ENTRY_IDX_NULL)
    {
        rc = BDMF_ERR_NORES;
        BDMF_TRACE_INFO("going to exit - no elements in list\n");
        goto exit;
    }

    _rdd_iptv_result_entry_compose(iptv_entry, ic_ctx, &new_ctx);
    new_ctx.cntr_id = cntr_id;

    /* first element in the list */
    if (!head_idx || *head_idx == IPTV_CTX_ENTRY_IDX_NULL)
    {
        new_ctx.next_entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
        if (head_idx)
            *head_idx = *entry_idx;
        goto exit;
    }

    next_entry_idx = *head_idx;
    rc = rdd_iptv_ddr_context_entry_get(&head_ctx, *head_idx);
    if (rc)
    {
        _rdd_iptv_ctx_entry_free(*entry_idx);
        *entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
        return rc;
    }
    if (!_rdd_iptv_check_entry_precedence(new_ctx, head_ctx))
        *head_idx = *entry_idx;
    else
    {
        uint32_t iter = 0;

        rc = rdd_iptv_ddr_context_entry_get(&cur_ctx, *head_idx);
        if (rc)
        {
            _rdd_iptv_ctx_entry_free(*entry_idx);
            *entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
            return rc;
        }
        prev_ctx = cur_ctx;
        do
        {
            if (iter++ >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
            {
                _rdd_iptv_ctx_entry_free(*entry_idx);
                *entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
                return BDMF_ERR_INTERNAL;
            }
            prev_entry_idx = next_entry_idx;
            next_entry_idx = cur_ctx.next_entry_idx;
            prev_ctx = cur_ctx;
            if (next_entry_idx == IPTV_CTX_ENTRY_IDX_NULL)
                break;
            rc = rdd_iptv_ddr_context_entry_get(&cur_ctx, next_entry_idx);
            if (rc)
            {
                _rdd_iptv_ctx_entry_free(*entry_idx);
                *entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
                return rc;
            }
        } while (_rdd_iptv_check_entry_precedence(new_ctx, cur_ctx));
    }
    new_ctx.next_entry_idx = next_entry_idx;
    if (prev_entry_idx != IPTV_CTX_ENTRY_IDX_NULL)
    {
        prev_ctx.next_entry_idx = *entry_idx;
        _rdd_iptv_write_ddr_context(&prev_ctx, prev_entry_idx);
    }

exit:
    if (!rc)
    {
        new_ctx.valid = 1;
        _rdd_iptv_write_ddr_context(&new_ctx, *entry_idx);
    }
    return rc;
}

void rdd_iptv_result_entry_modify(rdd_iptv_entry_t *iptv_entry, uint8_t *ic_ctx, uint32_t entry_idx)
{
    uint32_t next_entry_idx, cntr_id;
    IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry = {};
    int rc;

    RDD_BTRACE("Modify result entry, entry: %px , IC ctx: %d, entry idx: %d\n", iptv_entry, *ic_ctx, entry_idx);
    rc = rdd_iptv_ddr_context_entry_get(&ddr_ctx_entry, entry_idx);
    if (rc)
        return;

    if (!ddr_ctx_entry.valid)
        return;

    next_entry_idx = ddr_ctx_entry.next_entry_idx;
    cntr_id = ddr_ctx_entry.cntr_id;
    _rdd_iptv_result_entry_compose(iptv_entry, ic_ctx, &ddr_ctx_entry);

    ddr_ctx_entry.next_entry_idx = next_entry_idx;
    ddr_ctx_entry.cntr_id = cntr_id;
    _rdd_iptv_write_ddr_context(&ddr_ctx_entry, entry_idx);
}

int rdd_iptv_result_entry_get(uint32_t ctx_idx, rdd_iptv_entry_t *rdd_iptv_entry, uint8_t *ic_ctx)
{
    uint8_t valid;
    IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry = {};
    int rc;

    RDD_BTRACE("Get result entry, entry: %px\n", rdd_iptv_entry);
    rc = rdd_iptv_ddr_context_entry_get(&ddr_ctx_entry, ctx_idx);
    if (rc)
        return rc;
    valid = ddr_ctx_entry.valid;
    if (!valid)
        return BDMF_ERR_NOENT;
    _rdd_iptv_result_entry_decompose(&ddr_ctx_entry, rdd_iptv_entry, ic_ctx);
    return BDMF_ERR_OK;
}

int rdd_iptv_result_entry_delete(uint32_t entry_idx, uint32_t *head_idx, uint32_t *cntr_id)
{
    uint32_t next_entry_idx , cur_entry_idx = IPTV_CTX_ENTRY_IDX_NULL;
    IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry = {} , cur_ctx_entry = {};
    int rc;

    RDD_BTRACE("Delete result entry, entry idx: %d\n", entry_idx);
    rc = rdd_iptv_ddr_context_entry_get(&ddr_ctx_entry, entry_idx);
    if (rc)
        return rc;

    if (!ddr_ctx_entry.valid)
        return BDMF_ERR_NOENT;

    if (!head_idx || *head_idx == IPTV_CTX_ENTRY_IDX_NULL)
        return BDMF_ERR_NOENT;

    /* delete the first element in the list*/
    if (*head_idx == entry_idx)
    {
       next_entry_idx = ddr_ctx_entry.next_entry_idx;
       *head_idx = next_entry_idx;
    }
    else
    {
        uint32_t iter = 0;

        cur_entry_idx = *head_idx;
        rc = rdd_iptv_ddr_context_entry_get(&cur_ctx_entry, cur_entry_idx);
        if (rc)
            return rc;
        next_entry_idx = cur_ctx_entry.next_entry_idx;
        while (next_entry_idx != entry_idx)
        {
            if (next_entry_idx == IPTV_CTX_ENTRY_IDX_NULL || iter++ >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
                return BDMF_ERR_NOENT;
            cur_entry_idx = cur_ctx_entry.next_entry_idx;
            rc = rdd_iptv_ddr_context_entry_get(&cur_ctx_entry, cur_entry_idx);
            if (rc)
                return rc;
            next_entry_idx = cur_ctx_entry.next_entry_idx;
        }
        cur_ctx_entry.next_entry_idx = ddr_ctx_entry.next_entry_idx;
       _rdd_iptv_write_ddr_context(&cur_ctx_entry, cur_entry_idx);
    }

    ddr_ctx_entry.valid = 0;

    if (cntr_id)
        *cntr_id = ddr_ctx_entry.cntr_id;
    _rdd_iptv_write_ddr_context(&ddr_ctx_entry, entry_idx);
    _rdd_iptv_ctx_entry_free(entry_idx);

    return BDMF_ERR_OK;
}

#if defined(BCM_DSL_XRDP)
static int _rdd_iptv_gpe_channel_key_compare(IPTV_DDR_CONTEXT_ENTRY_STRUCT *key_0,
                                             IPTV_DDR_CONTEXT_ENTRY_STRUCT *key_1)
{
    IPTV_GPE_BASED_RESULT_STRUCT *gpe_key_0 = (IPTV_GPE_BASED_RESULT_STRUCT *)&key_0->result;
    IPTV_GPE_BASED_RESULT_STRUCT *gpe_key_1 = (IPTV_GPE_BASED_RESULT_STRUCT *)&key_1->result;

    if (gpe_key_0->num_vlan_tags != gpe_key_1->num_vlan_tags)
        return 0;

    if (gpe_key_0->any_inner_vid != gpe_key_1->any_inner_vid)
        return 0;

    if (!gpe_key_0->any_inner_vid && (gpe_key_0->inner_vid != gpe_key_1->inner_vid))
        return 0;

    return 1;
}
#endif

static int _rdd_iptv_channel_key_compare(IPTV_DDR_CONTEXT_ENTRY_STRUCT *key_0, IPTV_DDR_CONTEXT_ENTRY_STRUCT *key_1)
{
    RDD_BTRACE("Compare IPTV channel key, key0: %px, key1: %px\n"
                            , key_0, key_1);
    if (VID_IN_MCAST_METHOD())
    {
        if (key_0->any_vid != key_1->any_vid)
            return 0;
        if (!key_0->any_vid && (key_0->vid != key_1->vid))
            return 0;
    }
    if (!L2_MCAST_METHOD())
    {
        if (key_0->any_src_ip != key_1->any_src_ip)
            return 0;
        if (!key_0->any_src_ip && (key_0->src_ip != key_1->src_ip))
            return 0;
    }

    if (memcmp(key_0->src_ipv6_addr, key_1->src_ipv6_addr, RDD_IPTV_DDR_CONTEXT_ENTRY_SRC_IPV6_ADDR_NUMBER))
    {
        BDMF_TRACE_DBG("ipv6 src ip is not the same");
        return 0;
    }
    if (memcmp(key_0->dst_ipv6_addr, key_1->dst_ipv6_addr, RDD_IPTV_DDR_CONTEXT_ENTRY_DST_IPV6_ADDR_NUMBER))
    {
        BDMF_TRACE_DBG("ipv6 dst ip is not the same");
        return 0;
    }

#if !defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_POR) && !defined(BCM_DSL_XRDP)
    return 1;
#else

    if (key_0->rdd_vport != key_1->rdd_vport)
    {
        BDMF_TRACE_DBG("rx_if is not the same");
        return 0;
    }
#endif
#if !defined(BCM_DSL_XRDP)
    return 1;
#else
    return _rdd_iptv_gpe_channel_key_compare(key_0, key_1);
#endif
}

int rdd_iptv_result_entry_find(rdd_hash_channel_key_t *key, uint32_t head_idx, uint32_t *entry_idx)
{
    uint32_t next_entry_idx, iter = 0;
    IPTV_DDR_CONTEXT_ENTRY_STRUCT key_entry = {};
    IPTV_DDR_CONTEXT_ENTRY_STRUCT cmp_key_entry = {};
    int rc;

    RDD_BTRACE("Find result entry, key: %px , head idx: %d\n"
                                , key, head_idx);
    if (!g_ctx_tbl_ptr)
        return BDMF_ERR_INTERNAL;

    _rdd_iptv_result_entry_key_params_compose(key, &key_entry);

    for (next_entry_idx = head_idx; next_entry_idx != IPTV_CTX_ENTRY_IDX_NULL;)
    {
        if (next_entry_idx >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE ||
            iter++ >= RDD_IPTV_DDR_CONTEXT_TABLE_SIZE)
        {
            return BDMF_ERR_INTERNAL;
        }
        rc = rdd_iptv_ddr_context_entry_get(&cmp_key_entry, next_entry_idx);
        if (rc)
            return rc;
        if (_rdd_iptv_channel_key_compare(&key_entry, &cmp_key_entry))
        {
            *entry_idx = next_entry_idx;
            return BDMF_ERR_OK;
        }
        next_entry_idx = cmp_key_entry.next_entry_idx;
    }
    return BDMF_ERR_NOENT;
}

int rdd_iptv_result_entry_next_idx_get(uint32_t entry_idx, uint32_t *next_idx)
{
    IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry = {};
    int rc;

    RDD_BTRACE("Get Next index for, entry idx: %d\n", entry_idx);
    rc = rdd_iptv_ddr_context_entry_get(&ddr_ctx_entry, entry_idx);
    if (rc)
        return rc;
    if (!ddr_ctx_entry.valid)
        return BDMF_ERR_NOENT;
    *next_idx = ddr_ctx_entry.next_entry_idx;
    return BDMF_ERR_OK;
}

int rdd_iptv_cntr_idx_get(uint32_t entry_idx, uint32_t *cntr_idx)
{
    IPTV_DDR_CONTEXT_ENTRY_STRUCT ddr_ctx_entry = {};
    int rc;

    RDD_BTRACE("counter get for, entry idx: %d\n", entry_idx);
    rc = rdd_iptv_ddr_context_entry_get(&ddr_ctx_entry, entry_idx);
    if (rc)
        return rc;
    if (!ddr_ctx_entry.valid)
        return BDMF_ERR_NOENT;
    *cntr_idx = ddr_ctx_entry.cntr_id;

    return BDMF_ERR_OK;
}

void _rdd_trace_multicast_flow_key(NAT_CACHE_MC_LKP_ENTRY_STRUCT *lkp_entr)
{
    RDD_TRACE("mcast lkup key: src_ip = %u %u %u %u, client_idx = %d,\n "
       "\t dst_ip = %u %u %u %u, vlans_etype_crc = 0x%X, is_ipv6 = %d, valid = %d\n "
       "\t num_of_vlans %d, rx_vport %d, tos %d\n",
#if CHIP_VER >= RDP_GEN_60
        (uint8_t)((lkp_entr->src_ip) >> 24) & 0xff,
#else
        (uint8_t)((lkp_entr->src_ip + (lkp_entr->src_ip_msb << 31)) >> 24) & 0xff,
#endif
        (uint8_t)(lkp_entr->src_ip >> 16) & 0xff,
        (uint8_t)(lkp_entr->src_ip >> 8) & 0xff,
        (uint8_t)(lkp_entr->src_ip) & 0xff,
        lkp_entr->client_idx,
        (uint8_t)(lkp_entr->dst_ip >> 24) & 0xff,
        (uint8_t)(lkp_entr->dst_ip >> 16) & 0xff,
        (uint8_t)(lkp_entr->dst_ip >> 8) & 0xff,
        (uint8_t)(lkp_entr->dst_ip) & 0xff,
        lkp_entr->vlans_etype_crc, lkp_entr->is_ipv6, lkp_entr->valid,
        lkp_entr->num_of_vlans, lkp_entr->rx_vport, lkp_entr->tos);
}

static void _rdd_trace_multicast_master_result(MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT *result_entr)
{
    RDD_TRACE("mcast master result: natc_control = 0x%X, policer_id = %d, policer_enable = %d\n "
        "\t is_ctx_ext = %d, fwd_and_trap = %d, service_queue = %d, is_service_q = %d\n "
        "\t pathstat_idx = %d, wifi_ssid_vector_0 = 0x%X, wifi_ssid_vector_1 = 0x%X, wifi_ssid_vector_2 = 0x%X,\n "
        "\t max_pkt_len %d, is_routed %d,\n "
        "\t client_idx_vector[0-3] = 0x%X, client_idx_vector[4-7] = 0x%X, client_idx_vector[8-11] = 0x%X, "
        "client_idx_vector[12-15] = 0x%X,\n "
        "\t client_idx_vector[16-19] = 0x%X, client_idx_vector[20-23] = 0x%X, client_idx_vector[24-27] = 0x%X, "
        "client_idx_vector[28-31] = 0x%X\n",
        result_entr->natc_control,
        result_entr->policer_id, result_entr->policer_enable, result_entr->is_ctx_ext,
        result_entr->fwd_and_trap, result_entr->service_queue, result_entr->is_service_queue,
        result_entr->pathstat_idx, result_entr->wifi_ssid_vector_0,
        result_entr->wifi_ssid_vector_1, result_entr->wifi_ssid_vector_2,
        result_entr->max_pkt_len, result_entr->is_routed,
        ((uint32_t *)(result_entr->client_idx_vector))[0], ((uint32_t *)(result_entr->client_idx_vector))[1],
        ((uint32_t *)(result_entr->client_idx_vector))[2], ((uint32_t *)(result_entr->client_idx_vector))[3],
        ((uint32_t *)(result_entr->client_idx_vector))[4], ((uint32_t *)(result_entr->client_idx_vector))[5],
        ((uint32_t *)(result_entr->client_idx_vector))[6], ((uint32_t *)(result_entr->client_idx_vector))[7]);
}

uint32_t rdd_prepare_vlans_crc(rdpa_fc_mcast_flow_key_t *key)
{
    uint16_t etype_key_mask;
    uint16_t vlan_key_mask;

    rdd_mcast_keys_mask_get(&etype_key_mask, &vlan_key_mask);

#if !defined(RDP_UFC)
    {
        uint8_t vlan_ethype_container[6] = {};
        uint32_t crc_init_value = rdd_crc_init_value_get(RDD_CRC_TYPE_32);

        if (key->num_vlan_tags > 0)
        {
            vlan_ethype_container[0] = (uint8_t)(key->outer_vlan >> 8) & (vlan_key_mask >> 8);
            vlan_ethype_container[1] = (uint8_t)(key->outer_vlan & (vlan_key_mask & 0xFF));
        }
        if (key->num_vlan_tags > 1)
        {
            vlan_ethype_container[2] = (uint8_t)(key->inner_vlan >> 8) & (vlan_key_mask >> 8);
            vlan_ethype_container[3] = (uint8_t)(key->inner_vlan & (vlan_key_mask & 0xFF));
        }
        vlan_ethype_container[4] = (uint8_t)(key->etype >> 8) & (etype_key_mask >> 8);
        vlan_ethype_container[5] = (uint8_t)(key->etype & (etype_key_mask & 0xFF));

        /* TODO: Update other fields that are supplied by 6GEN parser */
        return rdd_crc_bit_by_bit(vlan_ethype_container, sizeof(vlan_ethype_container), 0, crc_init_value, RDD_CRC_TYPE_32);
    }
#else
    {
        uint32_t vlan_len = 0;
        uint32_t tag_val;
        uint8_t vlan_etype_crc_buf[12] = {};

        if (key->num_vlan_tags)
        {
            tag_val = htonl(key->outer_vlan);
            memcpy(vlan_etype_crc_buf, &tag_val, 4);
            vlan_etype_crc_buf[vlan_len + 2] &= (vlan_key_mask >> 8);
            vlan_etype_crc_buf[vlan_len + 3] &= (vlan_key_mask & 0xFF);
            vlan_len += 4;
        }
        if (key->num_vlan_tags > 1)
        {
            tag_val = htonl(key->inner_vlan);
            memcpy(&vlan_etype_crc_buf[vlan_len] , &tag_val, 4);
            vlan_etype_crc_buf[vlan_len + 2] &= (vlan_key_mask >> 8);
            vlan_etype_crc_buf[vlan_len + 3] &= (vlan_key_mask & 0xFF);
            vlan_len += 4;
        }

        /* Add etype and two zero padding */
        vlan_etype_crc_buf[vlan_len] = (uint8_t)(key->etype >> 8)  & (etype_key_mask >> 8);
        vlan_etype_crc_buf[vlan_len + 1] = (uint8_t)(key->etype & (etype_key_mask & 0xFF));
        vlan_len += 4;
      
        return rdd_crc_buf_calc_crc32(vlan_etype_crc_buf, vlan_len);
    }
#endif
}

int rdd_mcast_master_flow_ctx_compose(rdpa_fc_mcast_flow_t *info, uint8_t *connection_entry, bdmf_number policer_idx)
{
    master_mc_flow_cache_context_t result_entr = {};
    int rc = BDMF_ERR_OK;

    result_entr.ctx.natc_control = 0;

    result_entr.ctx.policer_id = policer_idx;
    result_entr.ctx.service_queue = info->result.service_q_id;

    if ((info->result.policer_obj) &&
        (policer_idx != BDMF_INDEX_UNASSIGNED))
        result_entr.ctx.policer_enable = 1;
    else
        result_entr.ctx.policer_enable = 0;

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    /* XXX: Temporary, until SW part is reworked */
    if (info->result.action_vec & (1 << rdpa_fc_act_service_q))
        result_entr.ctx.is_service_queue = 1;
    else
        result_entr.ctx.is_service_queue = 0;
#endif

    result_entr.ctx.is_ctx_ext = 0;
     
    result_entr.ctx.fwd_and_trap = info->result.fwd_and_trap;

    result_entr.ctx.pathstat_idx  = info->result.pathstat_idx;      
    result_entr.ctx.wifi_ssid_vector_0 = 0;
    result_entr.ctx.wifi_ssid_vector_1 = 0; 
    result_entr.ctx.wifi_ssid_vector_2 = 0;

#if CHIP_VER >= RDP_GEN_100
    /* In master we shouldn't have instruction memory - set q_bytes to zero to indicate it to natc */
    result_entr.ctx.q_bytes_cnt = 0;
#elif CHIP_VER >= RDP_GEN_60
    /* In master we shouldn't have instruction memory. Should be the same as ctx_var (just in 4 bytes resolution) */
    /* ctx_size (in lkp_key) is in 8 byte resolution, q_bytes_cnt in 4 bytes resolution, so *2 */
    result_entr.ctx.q_bytes_cnt = ((sizeof(MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT)+7)>>3) * 2;
#endif

    result_entr.ctx.max_pkt_len = info->result.max_pkt_len;
    memcpy(result_entr.ctx.client_idx_vector, info->result.clients_vector,
           sizeof(result_entr.ctx.client_idx_vector));
    result_entr.ctx.is_routed = info->result.is_routed;


    RDD_BTRACE("mc_master result 0x%X 0x%X 0x%X 0x%X\n", ((uint32_t *)(&result_entr.ctx))[0], ((uint32_t *)(&result_entr.ctx))[1],
        ((uint32_t *)(&result_entr.ctx))[2], ((uint32_t *)(&result_entr.ctx))[3]);
    _rdd_trace_multicast_master_result(&result_entr.ctx);
    /* Why not assign connection_entry ptr to result_entr in the begining to avoid memcpy? */
    memcpy(connection_entry, &result_entr, sizeof(master_mc_flow_cache_context_t));
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(connection_entry, sizeof(master_mc_flow_cache_context_t));
#endif
    return rc;
}

void rdd_mcast_decompose_master(uint8_t *result, rdpa_fc_mcast_flow_t *info, bdmf_number *hw_policer_idx);
#if defined(BCM_DSL_XRDP) || defined(RDP_UFC)
/* TODO : remove the extern and put this in header file */
extern int ucast_read_rdd_ip_flow_result(rdd_fc_context_t *rdd_ip_flow_p, 
    rdpa_ip_flow_result_t *rdpa_result_p);
void rdd_mcast_decompose_client(uint8_t *result, rdpa_mcast_flow_t *info);
#endif

void rdd_mcast_decompose_master(uint8_t *result, rdpa_fc_mcast_flow_t *info, bdmf_number *hw_policer_idx)
{
    master_mc_flow_cache_context_t *result_entr;

    result_entr = (master_mc_flow_cache_context_t *)result;

    RDD_BTRACE("mc_master result 0x%X 0x%X 0x%X 0x%X\n", ((uint32_t *)&(result_entr->ctx))[0], ((uint32_t *)&(result_entr->ctx))[1],
        ((uint32_t *)&(result_entr->ctx))[2], ((uint32_t *)&(result_entr->ctx))[3]);
    _rdd_trace_multicast_master_result(&(result_entr->ctx));

    info->result.service_q_id = result_entr->ctx.service_queue;

    /* update the policer info */
    if (hw_policer_idx)
    {
        if (result_entr->ctx.policer_enable)
            *hw_policer_idx = result_entr->ctx.policer_id;
        else
            *hw_policer_idx = BDMF_INDEX_UNASSIGNED;
    }

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    /* XXX: Temporary, until SW part is reworked */
    if (result_entr->ctx.is_service_queue)
        info->result.action_vec |= (1 << rdpa_fc_act_service_q);
    info->result.trap_reason = rdpa_cpu_rx_reason_group_fwd_and_trap;
    info->result.action = rdpa_forward_action_none;
    info->result.fwd_and_trap = result_entr->ctx.fwd_and_trap;
#else
    /* TODO: Understand service queue stuff and update */
    info->result.fwd_and_trap = result_entr->ctx.fwd_and_trap;
#endif
    info->result.pathstat_idx = result_entr->ctx.pathstat_idx;
    info->result.is_group_master = 1;
    info->result.max_pkt_len = result_entr->ctx.max_pkt_len;
    memcpy(info->result.clients_vector, result_entr->ctx.client_idx_vector, 
           sizeof(info->result.clients_vector));
    info->result.is_routed = result_entr->ctx.is_routed;
}

#if defined(BCM_DSL_XRDP) || defined(RDP_UFC)

void rdd_mcast_decompose_client(uint8_t *result, rdpa_mcast_flow_t *info)
{
    int rc;
    /* Note: defining the function to use rdpa_mcast_flow_t instead of rdpa_fc_mcast_flow_t
       Both these must be same (typedef) */
    rdd_fc_context_t *rdd_ip_flow_p = (rdd_fc_context_t *)(result + sizeof(uint32_t)); 
    rdpa_mcast_flow_result_t *rdpa_result_p = &info->result;

    rc = ucast_read_rdd_ip_flow_result(rdd_ip_flow_p, rdpa_result_p);

    if (rc)
    {
        RDD_TRACE("ucast_read_rdd_ip_flow_result error = %d\n", rc);
    }
    /* TODO: Better this function returns the error to caller */
}
#endif /* BCM_PON_XRDP */

void rdd_mcast_keys_mask_get(uint16_t *out_etype_key_mask, uint16_t *out_vlan_key_mask)
{
    uint16_t etype_key_mask, vlan_key_mask;

    RDD_MULTICAST_KEY_MASK_ENTRY_VLAN_MASK_READ_G(vlan_key_mask, RDD_MULTICAST_KEY_MASK_ADDRESS_ARR, 0);
    RDD_MULTICAST_KEY_MASK_ENTRY_ETYPE_MASK_READ_G(etype_key_mask, RDD_MULTICAST_KEY_MASK_ADDRESS_ARR, 0);

    *out_etype_key_mask = etype_key_mask;
    *out_vlan_key_mask = vlan_key_mask;
}

void rdd_mcast_key_exclude_fields_set(uint32_t mcast_key_exclude_fields)
{
    uint16_t etype_key_mask;
    uint16_t vlan_key_mask;

    etype_key_mask = mcast_flow_etype_key_masked_get(0xFFFF, mcast_key_exclude_fields);
    vlan_key_mask = mcast_flow_vlan_key_masked_get(0xFFFF, mcast_key_exclude_fields);

    RDD_MULTICAST_KEY_MASK_ENTRY_VLAN_MASK_WRITE_G(vlan_key_mask, RDD_MULTICAST_KEY_MASK_ADDRESS_ARR, 0);
    RDD_MULTICAST_KEY_MASK_ENTRY_ETYPE_MASK_WRITE_G(etype_key_mask, RDD_MULTICAST_KEY_MASK_ADDRESS_ARR, 0);
}

