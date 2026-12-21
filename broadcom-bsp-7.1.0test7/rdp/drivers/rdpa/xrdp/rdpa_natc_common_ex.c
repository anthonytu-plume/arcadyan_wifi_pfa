/*
 * <:copyright-BRCM:2017:proprietary:standard
 * 
 *    Copyright (c) 2017 Broadcom 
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

#include "bdmf_dev.h"
#include "rdd_natc.h"
#include "rdd.h"
#include "rdpa_api.h"
#include "rdpa_l2_common.h"
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
#include "rdpa_l2_class_ex.h"
#endif
#include "rdpa_system_ex.h"
#include "rdpa_port_int.h"
#include "rdp_drv_natc.h"
#include "rdd_ag_natc.h"
#include "rdpa_iptv_ex.h"
#include "rdpa_natc_common_ex.h"

extern natc_tbl_config_t g_natc_tbl_cfg[RDD_NATC_NUM_TABLES][NUM_OF_NATC_ENGINES];

#define RDP_DSCP_IN_TOS_MASK 0xFC
#define RDP_ECN_IN_TOS_MASK 0x3

#define RDP_VLAN_TPID_MASK 0xFFFF0000
#define RDP_VLAN_VID_DEI_PBIT_MASK 0xFFFF
#define RDP_VLAN_DEI_MASK (1 << 12)
#define RDP_VLAN_PBIT_MASK 0xE000

#define RDP_ETH_TYPE_MIN  0x05DC

#if CHIP_VER < RDP_GEN_60
#define RDD_TRACE_L2_FLOW_KEY(title, sub_tbl_idx, src_mac, dst_mac, mac_crc, vtag_num, vtag0, vtag1, etype, tos, \
    vport, wan_flow, client_idx) \
    RDD_TRACE("%s (%d) = { src_mac = %02x:%02x:%02x:%02x:%02x:%02x, dst_mac = %02x:%02x:%02x:%02x:%02x:%02x, "\
        "MAC CRC = 0x%x "\
        "vtag_num = %d, vtag0 = 0x%x, vtag1 = 0x%x, etype = 0x%x, tos = 0x%x, vport = %d, " \
        "wan_flow = %d, client_idx = %d\n", \
        title, sub_tbl_idx, \
        src_mac.b[0], src_mac.b[1], src_mac.b[2], src_mac.b[3], src_mac.b[4], src_mac.b[5], \
        dst_mac.b[0], dst_mac.b[1], dst_mac.b[2], dst_mac.b[3], dst_mac.b[4], dst_mac.b[5], \
        mac_crc, vtag_num, vtag0, vtag1, etype, tos, vport, wan_flow, client_idx)
#else
#define RDD_TRACE_L2_FLOW_KEY(title, src_mac, dst_mac, src_mac_crc, dst_mac_crc, vlan_etype_crc, vtag_num, vtag0, vtag1, etype, tos, \
    vport, ctx_ext, client_idx) \
    RDD_TRACE("%s = { src_mac = %02x:%02x:%02x:%02x:%02x:%02x, dst_mac = %02x:%02x:%02x:%02x:%02x:%02x, "\
        "SRC_MAC CRC = 0x%x, DST_MAC CRC = 0x%x, VLAN_ETYPE_CRC = 0x%x, "\
        "vtag_num = %d, vtag0 = 0x%x, vtag1 = 0x%x, etype = 0x%x, tos = 0x%x, vport = %d, ctx_ext = %d, "\
        "client_idx = %d\n", \
        title, \
        src_mac.b[0], src_mac.b[1], src_mac.b[2], src_mac.b[3], src_mac.b[4], src_mac.b[5], \
        dst_mac.b[0], dst_mac.b[1], dst_mac.b[2], dst_mac.b[3], dst_mac.b[4], dst_mac.b[5], \
        src_mac_crc, dst_mac_crc, vlan_etype_crc, vtag_num, vtag0, vtag1, etype, tos, vport, ctx_ext, client_idx)
#endif

#if !defined(RDP_UFC)
static uint8_t l2_flow_tos_key_masked_get(uint8_t tos_key, rdpa_l2_flow_key_exclude_fields_t key_exclude_fields)
{
    if (key_exclude_fields & rdpa_l2_flow_key_exclude_ecn_field)
        tos_key &= ~RDP_ECN_IN_TOS_MASK;

    if (key_exclude_fields & rdpa_l2_flow_key_exclude_dscp_field)
        tos_key &= ~RDP_DSCP_IN_TOS_MASK;

    return tos_key;
}

static uint16_t l2_flow_vlan_key_masked_get(uint16_t vlan_key, rdpa_l2_flow_key_exclude_fields_t key_exclude_fields)
{
    if (key_exclude_fields & rdpa_l2_flow_key_exclude_dei_field)
        vlan_key &= ~RDP_VLAN_DEI_MASK;

    return vlan_key;
}
#endif

int rdd_l2_flow_key_var_size_ctx_compose(rdpa_l2_flow_key_exclude_fields_t key_exclude_fields, rdd_l2_flow_key_t *l2_flow_key,
    uint8_t *connection_entry, uint8_t *connection_entry_no_size, rdd_ctx_size ctx_size)
{
#if CHIP_VER < RDP_GEN_60
    NAT_CACHE_L2_LKP_ENTRY_STRUCT lkp_entry = {};
    uint8_t macs_crc_buf[16] = {};
    uint16_t vlan_key_mask;

    RDD_BTRACE("l2_flow_key %px, connection_entry = %px\n", l2_flow_key, connection_entry);

    lkp_entry.sub_table_id = NATC_SUB_TBL_IDX_L2;
    lkp_entry.etype = l2_flow_key->eth_type;
#if defined(BCM_PON_XRDP) || defined(RDP_UFC)    
    lkp_entry.is_llc_snap = l2_flow_key->is_llc_snap;
#endif
    lkp_entry.lookup_port = l2_flow_key->lookup_port;
    lkp_entry.tcp_pure_ack = l2_flow_key->tcp_pure_ack;
    lkp_entry.wan_flow = l2_flow_key->wan_flow;
    lkp_entry.tos = l2_flow_tos_key_masked_get(l2_flow_key->tos, key_exclude_fields);
    lkp_entry.num_of_vlans = l2_flow_key->vtag_num;
    vlan_key_mask = l2_flow_vlan_key_masked_get(RDP_VLAN_VID_DEI_PBIT_MASK, key_exclude_fields);

    if (lkp_entry.num_of_vlans)
    {
        lkp_entry.vlan_0_union = l2_flow_key->vtag0 & vlan_key_mask;
        lkp_entry.tpid_vlan_0 = rdpa_system_tpid_idx_get((l2_flow_key->vtag0 & RDP_VLAN_TPID_MASK) >> 16);
    }
    if (lkp_entry.num_of_vlans > 1)
    {
        lkp_entry.vlan_1_union = l2_flow_key->vtag1 & vlan_key_mask;
        lkp_entry.tpid_vlan_1 = rdpa_system_tpid_idx_get((l2_flow_key->vtag1 & RDP_VLAN_TPID_MASK) >> 16);
    }

    RDD_BTRACE("VLAN0 = 0x%x, TPID0 = 0x%x\n", lkp_entry.vlan_0_union, lkp_entry.tpid_vlan_0);
    RDD_BTRACE("VLAN1 = 0x%x, TPID1 = 0x%x\n", lkp_entry.vlan_1_union, lkp_entry.tpid_vlan_1);

    /* Round each mac to 8 bytes (leave 2 bytes space before start of MAC) */
    memcpy(macs_crc_buf + 2, &l2_flow_key->src_mac, 6);
    RDD_BTRACE_BUF("CRC BUF After Src MAC", (uint8_t *)macs_crc_buf, 16);
    
    memcpy(macs_crc_buf + 10, &l2_flow_key->dst_mac, 6);
    RDD_BTRACE_BUF("CRC BUF After Dst MAC", (uint8_t *)macs_crc_buf, 16);

    lkp_entry.src_mac_dst_mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 16);

#if defined(BCM63158)
    /* Add tunnel inner flow tuple crc */
    if (l2_flow_key->is_inner_flow)
    {
        uint8_t tunnel_crc_buf[12] = {};
        uint32_t *key_val, tunnel_crc;

        key_val = (uint32_t *)tunnel_crc_buf;

        *key_val = l2_flow_key->tunnel_flowid;
        key_val++;
        *key_val = l2_flow_key->tunnel_key & l2_flow_key->tunnel_key_mask;
        /* Use dst_mac last 4 bytes as tunnel crc last dword */
        memcpy(tunnel_crc_buf + 8, macs_crc_buf + 12, 4);
        SWAPBYTES(tunnel_crc_buf + 8, 4);
        RDD_BTRACE_BUF("tunnel crc buf", (uint8_t *)tunnel_crc_buf, 12);

        key_val = (uint32_t *)tunnel_crc_buf;
        RDD_TRACE("key[0]= %08x\n", *key_val++);
        RDD_TRACE("key[1]= %08x\n", *key_val++);
        RDD_TRACE("key[2]= %08x\n", *key_val++);
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(tunnel_crc_buf, 12);
#endif
        tunnel_crc = rdd_crc_buf_calc_crc32(tunnel_crc_buf, 12); 
        RDD_TRACE("tunnel_crc= %08x\n", tunnel_crc);

        /* Calculate crc in two passes to match with runner fw */
        /* First pass in tunnel_parsing.uc; second pass in nat_cache.uc */
        memcpy(macs_crc_buf + 12, &tunnel_crc, 4);
        SWAPBYTES(macs_crc_buf + 12, 4);
        RDD_BTRACE_BUF("CRC BUF of src_dst", (uint8_t *)macs_crc_buf, 16);

        lkp_entry.src_mac_dst_mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 16);
        RDD_BTRACE("Tunnel src_dst_mac_crc = 0x%08x\n", lkp_entry.src_mac_dst_mac_crc);
    }
#endif

    lkp_entry.valid = 1;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    lkp_entry.client_idx = l2_flow_key->client_idx;
#endif

    RDD_TRACE_L2_FLOW_KEY("l2_flow_key", lkp_entry.sub_table_id, l2_flow_key->src_mac, l2_flow_key->dst_mac,
        lkp_entry.src_mac_dst_mac_crc, l2_flow_key->vtag_num,
        l2_flow_key->vtag0, l2_flow_key->vtag1, l2_flow_key->eth_type, l2_flow_key->tos,
        lkp_entry.lookup_port, l2_flow_key->wan_flow, l2_flow_key->client_idx);

    if (ctx_size != CTX_SIZE_NOT_USED && connection_entry_no_size)
    {
        /* Move src_mac_dst_mac_crc[3:0] to another location and add variable length context size at that bit position. */
        NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_STRUCT *lkp_entry_vsc = (NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_STRUCT *)&lkp_entry;

        lkp_entry.src_mac_dst_mac_crc_3_0 = lkp_entry_vsc->var_size_ctx;
        lkp_entry_vsc->var_size_ctx = 0;
        memcpy(connection_entry_no_size, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
        lkp_entry_vsc->var_size_ctx = ctx_size;
        memcpy(connection_entry, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(connection_entry_no_size, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
        SWAPBYTES(connection_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
    }
    else
    {
        memcpy(connection_entry, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(connection_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
        RDD_BTRACE_BUF("L2 Flow Key buffer (connection_entry", connection_entry,
            (int)sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
    }

#else
    NAT_CACHE_L2_LKP_ENTRY_STRUCT lkp_entry = {};
    uint8_t src_macs_crc_buf[8] = {};
    uint8_t dst_macs_crc_buf[8] = {};
    uint8_t vlan_etype_crc_buf[12] = {};
    uint8_t tunnel_crc_buf[12] = {};
    uint32_t *key_val, vlan_len = 0;
#ifndef CONFIG_RUNNER_FPI
    uint32_t tag_val;
#endif

    RDD_BTRACE("l2_flow_key %px, connection_entry = %px, TOS=0x%x\n", l2_flow_key, connection_entry, l2_flow_key->tos);

    lkp_entry.lookup_port = l2_flow_key->lookup_port;

    lkp_entry.tcp_pure_ack = l2_flow_key->tcp_pure_ack;
    lkp_entry.tos = l2_flow_key->tos;
    lkp_entry.vlans_num = l2_flow_key->vtag_num;
    lkp_entry.ctx_ext = l2_flow_key->is_ctx_ext;
    lkp_entry.vlan_etype_crc = 0xffffffff; /* Default CRC for non-IP non-VLAN based packets */

#ifndef CONFIG_RUNNER_FPI
    if (lkp_entry.vlans_num)
    {
        tag_val = htonl(l2_flow_key->vtag0);
        memcpy(vlan_etype_crc_buf, &tag_val, 4);
        vlan_len += 4;
    }
    if (lkp_entry.vlans_num > 1)
    {
        tag_val = htonl(l2_flow_key->vtag1);
        memcpy(&vlan_etype_crc_buf[vlan_len] , &tag_val, 4);
        vlan_len += 4;
    }
#endif

    if (l2_flow_key->eth_type >= RDP_ETH_TYPE_MIN) 
    {
        /* Add etype and two zero padding */
        vlan_etype_crc_buf[vlan_len] = l2_flow_key->eth_type >> 8;
        vlan_etype_crc_buf[vlan_len+1] = l2_flow_key->eth_type & 0xff;
        vlan_len += 4;   
    }
    lkp_entry.vlan_etype_crc = rdd_crc_buf_calc_crc32(vlan_etype_crc_buf, vlan_len);
    RDD_BTRACE_BUF("vlan_etype_crc buf", (uint8_t *)vlan_etype_crc_buf, vlan_len);
    RDD_BTRACE("vlan_etype_crc 0x%x", lkp_entry.vlan_etype_crc);

#if defined(BCM_PON_XRDP) || defined(RDP_UFC)    
    lkp_entry.llc_snap = l2_flow_key->is_llc_snap;
#endif
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    lkp_entry.client_idx = l2_flow_key->client_idx;
#endif
#if defined(CONFIG_GPON_UFC)
    if (!l2_flow_key->reserved_is_flood_mcast && l2_flow_key->is_wan_flow)
    {
        lkp_entry.is_unicast_wan_flow = 1;
        lkp_entry.wan_flow = l2_flow_key->wan_flow;
    }
#endif

    /* Round each mac to 8 bytes (Padding 2 zero bytes after MAC) */
    memcpy(src_macs_crc_buf , &l2_flow_key->src_mac, 6);
    RDD_BTRACE_BUF("Src MAC Buf", (uint8_t *)src_macs_crc_buf, 8);
    lkp_entry.sa_crc = rdd_crc_buf_calc_crc32(src_macs_crc_buf, 8);

    memcpy(dst_macs_crc_buf , &l2_flow_key->dst_mac, 6);
    RDD_BTRACE_BUF("Dst MAC Buf", (uint8_t *)dst_macs_crc_buf, 8);
    lkp_entry.da_crc = rdd_crc_buf_calc_crc32(dst_macs_crc_buf, 8);

    lkp_entry.valid = 1;

    /* Add tunnel inner flow tuple crc */
    if (l2_flow_key->is_inner_flow)
    {
        key_val = (uint32_t *)tunnel_crc_buf;

        *key_val = l2_flow_key->tunnel_flowid;
        key_val++;
        *key_val = l2_flow_key->tunnel_key & l2_flow_key->tunnel_key_mask;
        key_val++;
        *key_val = lkp_entry.vlan_etype_crc;

        key_val = (uint32_t *)tunnel_crc_buf;
        RDD_TRACE("key[0]= %08x\n", *key_val++);
        RDD_TRACE("key[1]= %08x\n", *key_val++);
        RDD_TRACE("key[2]= %08x\n", *key_val++);
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(tunnel_crc_buf, 12);
#endif
        lkp_entry.vlan_etype_crc = rdd_crc_buf_calc_crc32(tunnel_crc_buf, 12); 
#if (CHIP_VER == RDP_GEN_60)
        lkp_entry.vlan_etype_crc ^= 0xffffffff;
#endif
        RDD_TRACE("crc= %08x\n", lkp_entry.vlan_etype_crc);
    }

    RDD_TRACE_L2_FLOW_KEY("l2_flow_key", l2_flow_key->src_mac, l2_flow_key->dst_mac,
        lkp_entry.sa_crc, lkp_entry.da_crc, lkp_entry.vlan_etype_crc, l2_flow_key->vtag_num,
        l2_flow_key->vtag0, l2_flow_key->vtag1, l2_flow_key->eth_type, l2_flow_key->tos,
        lkp_entry.lookup_port, lkp_entry.ctx_ext, l2_flow_key->client_idx);

    if (ctx_size != CTX_SIZE_NOT_USED && connection_entry_no_size)
    {
        /* add variable length context size */
        NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_STRUCT *lkp_entry_vsc = (NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_STRUCT *)&lkp_entry;

        lkp_entry_vsc->var_size_ctx = 0;
        memcpy(connection_entry_no_size, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
        lkp_entry_vsc->var_size_ctx = ctx_size;
        memcpy(connection_entry, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));

        key_val = (uint32_t *)&lkp_entry;
        RDD_TRACE("key[0]= %08x\n", *key_val++);
        RDD_TRACE("key[1]= %08x\n", *key_val++);
        RDD_TRACE("key[2]= %08x\n", *key_val++);
        RDD_TRACE("key[3]= %08x\n", *key_val); 
        
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(connection_entry_no_size, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
        SWAPBYTES(connection_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
    }
    else
    {
        memcpy(connection_entry, &lkp_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(connection_entry, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
        RDD_BTRACE_BUF("L2 Flow Key buffer (connection_entry", connection_entry,
            (int)sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
    }
#endif
    return 0;
}

int rdd_l2_flow_key_compose(rdpa_l2_flow_key_exclude_fields_t key_exclude_fields, rdd_l2_flow_key_t *l2_flow_key,
    uint8_t *connection_entry)
{
    return rdd_l2_flow_key_var_size_ctx_compose(key_exclude_fields, l2_flow_key, connection_entry, NULL, CTX_SIZE_NOT_USED);
}

void rdd_l2_flow_key_decompose(rdd_l2_flow_key_t *l2_flow_key, uint8_t *sub_tbl_id, uint8_t *key_buf, rdd_ctx_size *ctx_size)
{
#if CHIP_VER < RDP_GEN_60
    NAT_CACHE_L2_LKP_ENTRY_STRUCT lkp_entry = {};

    RDD_BTRACE("l2_flow_key %px, key_buf = %px\n", l2_flow_key, key_buf);

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(key_buf, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
    memcpy(&lkp_entry, key_buf, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));

    if (sub_tbl_id)
        *sub_tbl_id = lkp_entry.sub_table_id;

    if (!l2_flow_key)
        return;

    l2_flow_key->tos = lkp_entry.tos;
    l2_flow_key->eth_type = lkp_entry.etype;
#if defined(RDP_UFC) || defined(BCM_PON_XRDP)
    l2_flow_key->is_llc_snap = lkp_entry.is_llc_snap;
#endif
    l2_flow_key->lookup_port = lkp_entry.lookup_port;
    l2_flow_key->tcp_pure_ack = lkp_entry.tcp_pure_ack;
    l2_flow_key->wan_flow = lkp_entry.wan_flow;

    l2_flow_key->vtag_num = lkp_entry.num_of_vlans;
    if (l2_flow_key->vtag_num)
        l2_flow_key->vtag0 = lkp_entry.vlan_0_union | (rdpa_system_tpid_get_by_idx(lkp_entry.tpid_vlan_0) << 16);
    if (l2_flow_key->vtag_num > 1)
        l2_flow_key->vtag1 = lkp_entry.vlan_1_union | (rdpa_system_tpid_get_by_idx(lkp_entry.tpid_vlan_1) << 16);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    l2_flow_key->client_idx = lkp_entry.client_idx;
#endif


    RDD_TRACE_L2_FLOW_KEY("l2_flow_key", lkp_entry.sub_table_id,
        l2_flow_key->src_mac, l2_flow_key->dst_mac, lkp_entry.src_mac_dst_mac_crc,
        l2_flow_key->vtag_num,
        l2_flow_key->vtag0, l2_flow_key->vtag1, l2_flow_key->eth_type, l2_flow_key->tos, 
        l2_flow_key->lookup_port,
        l2_flow_key->wan_flow, l2_flow_key->client_idx);

#else
    NAT_CACHE_L2_LKP_ENTRY_STRUCT lkp_entry = {};

    RDD_BTRACE("l2_flow_key %px, key_buf = %px\n", l2_flow_key, key_buf);

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(key_buf, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));
#endif
    memcpy(&lkp_entry, key_buf, sizeof(NAT_CACHE_L2_LKP_ENTRY_STRUCT));

    if (ctx_size)
        *ctx_size = lkp_entry.var_len_ctx;

    if (!l2_flow_key)
        return;

#if defined(RDP_UFC) || defined(BCM_PON_XRDP)
    l2_flow_key->is_llc_snap = lkp_entry.llc_snap;
#endif
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    l2_flow_key->client_idx = lkp_entry.client_idx;
#endif
#if defined(CONFIG_GPON_UFC) 
    if (lkp_entry.is_unicast_wan_flow)
    {
        l2_flow_key->wan_flow = lkp_entry.wan_flow;
        l2_flow_key->client_idx = 0;
    }
    else
    {
        l2_flow_key->reserved_is_flood_mcast = 1;
        l2_flow_key->wan_flow = 0;
    }
#endif
    l2_flow_key->tos = lkp_entry.tos;
    l2_flow_key->lookup_port = lkp_entry.lookup_port;
    l2_flow_key->tcp_pure_ack = lkp_entry.tcp_pure_ack;
    l2_flow_key->vtag_num = lkp_entry.vlans_num;
    l2_flow_key->is_ctx_ext = lkp_entry.ctx_ext;



    RDD_TRACE_L2_FLOW_KEY("l2_flow_key", l2_flow_key->src_mac, l2_flow_key->dst_mac,
        lkp_entry.sa_crc, lkp_entry.da_crc, lkp_entry.vlan_etype_crc, l2_flow_key->vtag_num,
        l2_flow_key->vtag0, l2_flow_key->vtag1, l2_flow_key->eth_type, l2_flow_key->tos,
        lkp_entry.lookup_port, lkp_entry.ctx_ext, l2_flow_key->client_idx);
#endif        
}

int rdd_l2_flow_read_key(uint8_t natc_id, uint32_t natc_flow_idx, uint8_t tbl_idx, rdd_l2_flow_key_t *key)
{
    uint8_t *key_buf = NULL, sub_tbl_id = NATC_SUB_TBL_IDX_FIRST;
    bdmf_boolean valid = 0;
    int rc = 0;

    RDD_BTRACE("natc_flow_idx %d, tbl_idx = %d, key = %px\n", natc_flow_idx, tbl_idx, key);

    key_buf = bdmf_alloc(g_natc_tbl_cfg[tbl_idx][natc_id].key_len);
    if (!key_buf)
        return BDMF_ERR_NOMEM;

    rc = drv_natc_key_entry_get(natc_id, tbl_idx, natc_flow_idx, &valid, key_buf);
    if (rc)
        goto exit;

    rdd_l2_flow_key_decompose(key, &sub_tbl_id, key_buf, NULL);
    if (sub_tbl_id != NATC_SUB_TBL_IDX_L2)
    {
        rc = BDMF_ERR_NOENT;
        goto exit;
    }

#if !defined(CONFIG_PER_PORT_NATC_TBL)
    /* DSL platfoms keep the direction in flow context - so not needed */
    key->dir = rdd_natc_tbl_idx_to_dir(tbl_idx);
#endif

exit:
    bdmf_free(key_buf);
    return rc;
}


void rdd_l2_key_exclude_fields_set(rdpa_l2_flow_key_exclude_fields_t key_exclude_fields)
{
#if !defined(RDP_UFC)
    uint8_t tos_key_mask = 0xFF;
    uint16_t vlan_key_mask = 0xFFFF;

    tos_key_mask = l2_flow_tos_key_masked_get(0xFF, key_exclude_fields);
    vlan_key_mask = l2_flow_vlan_key_masked_get(0xFFFF, key_exclude_fields);

    rdd_ag_natc_natc_l2_tos_mask_set(tos_key_mask);
    rdd_ag_natc_natc_l2_vlan_key_mask_set(vlan_key_mask);
#endif
}



