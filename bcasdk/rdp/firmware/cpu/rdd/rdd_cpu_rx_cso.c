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
#include "rdd_cpu_rx_cso.h"
#include "rdd_ag_cpu_rx.h"
#include "rdd_crc.h"
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
#include "rdd_iptv.h"
#include "rdp_drv_hash.h"
#endif

#if defined(CONFIG_RUNNER_CSO_BY_HASH)
static int __rdd_local_ip_hash_add(rdd_hash_channel_key_t *rdd_key, uint32_t *channel_index);
#endif

typedef struct
{
    bdmf_ipv6_t ipv6_address;
    uint16_t    ref_count;
} ipv6_host_table_t;


static ipv6_host_table_t g_ipv6_host_table[CPU_DEFS_IPV6_HOST_TBL_SIZE];
static uint16_t g_ipv4_host_ref_count_table[CPU_DEFS_IPV4_HOST_TBL_SIZE];

#if defined(CONFIG_RUNNER_CSO)
void rdd_cso_counters_get(rdd_cso_counters_t *counters)
{
    uint32_t i, temp;

    memset(counters, 0, sizeof(*counters));
    for (i = 0; i < NUM_OF_RUNNER_CORES; i++)
    {
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
        if (RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_PROCESSING_CSO_STAT_GOOD_CSUM_PACKETS_READ_CORE(temp, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
            counters->good_csum_packets += temp;
            RDD_PROCESSING_CSO_STAT_NO_CSO_SUPPORT_PACKETS_READ_CORE(temp, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
            counters->no_cso_support_packets += temp;
            RDD_PROCESSING_CSO_STAT_BAD_IPV4_HDR_CSUM_PACKETS_READ_CORE(temp, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
            counters->bad_ipv4_hdr_csum_packets += temp;
        }
#endif
#if (CHIP_VER < RDP_GEN_100)
        if (RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_CSO_CONTEXT_ENTRY_GOOD_CSUM_PACKETS_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->good_csum_packets += temp;
            RDD_CSO_CONTEXT_ENTRY_NO_CSO_SUPPORT_PACKETS_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->no_cso_support_packets += temp;
            RDD_CSO_CONTEXT_ENTRY_BAD_IPV4_HDR_CSUM_PACKETS_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->bad_ipv4_hdr_csum_packets += temp;
            RDD_CSO_CONTEXT_ENTRY_BAD_TCP_UDP_CSUM_PACKETS_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->bad_tcp_udp_csum_packets += temp;
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
            RDD_CSO_CONTEXT_ENTRY_FORWARD_CSO_PACKETS_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->forward_cso_packets += temp;
            RDD_CSO_CONTEXT_ENTRY_FORWARD_CSO_VER_ERROR_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->forward_cso_ver_error += temp;
#endif
#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
            RDD_CSO_CONTEXT_ENTRY_INVALID_OFFLOAD_RESULT_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->invalid_offload_result += temp;
            RDD_CSO_CONTEXT_ENTRY_OFFLOAD_REQ_ID_MISMATCH_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->offload_req_id_mismatch += temp;
            RDD_CSO_CONTEXT_ENTRY_WAKEUP_REENABLE_READ_CORE(temp, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            counters->wakeup_reenable += temp;
#endif
        }
#if defined(RDP_UFC)
        if (RDD_CSO_BAD_IPV4_HDR_CSUM_PACKETS_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_BYTES_4_BITS_READ_CORE(temp, RDD_CSO_BAD_IPV4_HDR_CSUM_PACKETS_ADDRESS_ARR, 0, i);
            counters->bad_ipv4_hdr_csum_packets += temp;
        }
#endif
#else
        if (RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_CSO_COUNTERS_ENTRY_GOOD_CSUM_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->good_csum_packets += temp;
            RDD_CSO_COUNTERS_ENTRY_NO_CSO_SUPPORT_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->no_cso_support_packets += temp;
            RDD_CSO_COUNTERS_ENTRY_BAD_IPV4_HDR_CSUM_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->bad_ipv4_hdr_csum_packets += temp;
            RDD_CSO_COUNTERS_ENTRY_BAD_TCP_UDP_CSUM_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->bad_tcp_udp_csum_packets += temp;
            RDD_CSO_COUNTERS_ENTRY_FORWARD_CSO_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->forward_cso_packets += temp;
            RDD_CSO_COUNTERS_ENTRY_FORWARD_CSO_VER_ERROR_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->forward_cso_ver_error += temp;
            RDD_CSO_COUNTERS_ENTRY_TOTAL_CSO_TASKS_PACKETS_READ_CORE(temp, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            counters->total_cso_tasks_packets += temp;
        }
#endif
    }
}

void rdd_cso_counters_clear(void)
{
    uint32_t i;

    for (i = 0; i < NUM_OF_RUNNER_CORES; i++)
    {
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
        if (RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_PROCESSING_CSO_STAT_GOOD_CSUM_PACKETS_WRITE_CORE(0, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
            RDD_PROCESSING_CSO_STAT_NO_CSO_SUPPORT_PACKETS_WRITE_CORE(0, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
            RDD_PROCESSING_CSO_STAT_BAD_IPV4_HDR_CSUM_PACKETS_WRITE_CORE(0, RDD_PROCESSING_CSO_STAT_TABLE_ADDRESS_ARR, 0, i);
        }
#endif
#if (CHIP_VER < RDP_GEN_100)
        if (RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_CSO_CONTEXT_ENTRY_GOOD_CSUM_PACKETS_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_NO_CSO_SUPPORT_PACKETS_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_BAD_IPV4_HDR_CSUM_PACKETS_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_BAD_TCP_UDP_CSUM_PACKETS_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
            RDD_CSO_CONTEXT_ENTRY_FORWARD_CSO_PACKETS_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_FORWARD_CSO_VER_ERROR_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
#endif
#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
            RDD_CSO_CONTEXT_ENTRY_INVALID_OFFLOAD_RESULT_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_OFFLOAD_REQ_ID_MISMATCH_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_CONTEXT_ENTRY_WAKEUP_REENABLE_WRITE_CORE(0, RDD_CSO_CONTEXT_TABLE_ADDRESS_ARR, 0, i);
#endif
        }
#if defined(RDP_UFC)
        if (RDD_CSO_BAD_IPV4_HDR_CSUM_PACKETS_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
            RDD_BYTES_4_BITS_WRITE_CORE(0, RDD_CSO_BAD_IPV4_HDR_CSUM_PACKETS_ADDRESS_ARR, 0, i);
#endif
#else
        if (RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR[i] != INVALID_TABLE_ADDRESS)
        {
            RDD_CSO_COUNTERS_ENTRY_GOOD_CSUM_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_NO_CSO_SUPPORT_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_BAD_IPV4_HDR_CSUM_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_BAD_TCP_UDP_CSUM_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_FORWARD_CSO_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_FORWARD_CSO_VER_ERROR_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
            RDD_CSO_COUNTERS_ENTRY_TOTAL_CSO_TASKS_PACKETS_WRITE_CORE(0, RDD_CPU_RX_CSO_COUNTERS_TABLE_ADDRESS_ARR, 0, i);
        }
#endif
    }
}
#endif

int rdd_ipv6_host_address_table_get(uint32_t table_index, bdmf_ipv6_t *ipv6_host_addr, uint16_t *ref_count)
{
    if (table_index >= CPU_DEFS_IPV6_HOST_TBL_SIZE)
        return BDMF_ERR_PARM;

    /*Look up address in local table. The full IP address is not stored in an RDP table, only the CRC is.*/
    *ipv6_host_addr = g_ipv6_host_table[table_index].ipv6_address;
    *ref_count = g_ipv6_host_table[table_index].ref_count;

    return BDMF_ERR_OK;
}

#if !defined(CONFIG_RUNNER_CSO_BY_HASH)

int rdd_ipv4_host_address_table_set(uint32_t table_index, bdmf_ipv4 ipv4_host_addr, uint16_t ref_count)
{
    int ret = BDMF_ERR_OK;

    if (table_index >= RDD_IPV4_HOST_ADDRESS_TABLE_SIZE)
          return BDMF_ERR_PARM;
    
    RDD_BYTES_4_BITS_WRITE_G(ipv4_host_addr, RDD_IPV4_HOST_ADDRESS_TABLE_ADDRESS_ARR, table_index);

    g_ipv4_host_ref_count_table[table_index] = ref_count;

    return ret;
}

int rdd_ipv4_host_address_table_get(uint32_t table_index, bdmf_ipv4 *ipv4_host_addr, uint16_t *ref_count)
{
    int ret = BDMF_ERR_OK;
    int32_t value;

    if (table_index >= RDD_IPV4_HOST_ADDRESS_TABLE_SIZE)
        return BDMF_ERR_PARM;

    RDD_BYTES_4_BITS_READ_G(value, RDD_IPV4_HOST_ADDRESS_TABLE_ADDRESS_ARR, table_index);
    *ipv4_host_addr = (bdmf_ipv4)value;

    *ref_count = g_ipv4_host_ref_count_table[table_index];

    return ret;
}

int rdd_ipv6_host_address_table_set(uint32_t table_index, const bdmf_ipv6_t *ipv6_host_addr, uint16_t ref_count)
{
    int ret = BDMF_ERR_OK;
    uint32_t ipv6_crc;
    bdmf_ip_t host_addr = { .family = bdmf_ip_family_ipv6, .addr.ipv6 = *ipv6_host_addr};

    /* Reduce IPV6 address to a 32-bit value using CRC. This reduced value is what RDP FW will be using for lookup.*/
    rdd_crc_ipv6_addr_calc(&host_addr, &ipv6_crc);

    /*Store the CRC in the RDP FW table*/
    if (table_index >= RDD_IPV6_HOST_ADDRESS_CRC_TABLE_SIZE)
        return BDMF_ERR_PARM;

    RDD_BYTES_4_BITS_WRITE_G(ipv6_crc, RDD_IPV6_HOST_ADDRESS_CRC_TABLE_ADDRESS_ARR, table_index);

    /*Store ipv6 address in a local table so we can return in the get accessor*/
    g_ipv6_host_table[table_index].ipv6_address = *ipv6_host_addr;
    g_ipv6_host_table[table_index].ref_count = ref_count;

    return ret;
}
#else
static uint32_t g_ipv4_host_hash_idx_table[CPU_DEFS_IPV4_HOST_TBL_SIZE];
static bdmf_ipv4 g_ipv4_host_addr_table[CPU_DEFS_IPV4_HOST_TBL_SIZE];
static uint32_t g_ipv6_host_hash_idx_table[CPU_DEFS_IPV6_HOST_TBL_SIZE];

static int __rdd_local_ip_hash_add(rdd_hash_channel_key_t *rdd_key, uint32_t *channel_index)
{
    IPTV_HASH_LKP_ENTRY_STRUCT hash_key = {};
    IPTV_HASH_RESULT_ENTRY_STRUCT hash_ctx = {};
    hash_result_t hash_res = {};
#if (CHIP_VER >= RDP_GEN_100)
    uint32_t key_idx = 0;
#else
    uint16_t key_idx = 0;
#endif

    /* We re-use the old APIs which support the legacy mode */
    int rc;

    /* lookup destination ip / mac in hash */
    rdd_common_l3_hash_key_entry_compose(rdd_key, &hash_key);
#if (CHIP_VER >= RDP_GEN_100)
    rc = drv_hash_rule_find(HASH_TABLE_LOCAL_IP, (uint8_t *)&hash_key, &hash_res);
#else
    /* XRDP uses drv_hash_find */
    rc = drv_hash_find(HASH_TABLE_LOCAL_IP, (uint8_t *)&hash_key, &hash_res);
#endif

    if (rc)
        goto exit;

    /* check if first entry in linked list */
    if (hash_res.match == HASH_LKP_MISS)
    {
        /* add hash key + result */
        rdd_iptv_hash_result_entry_compose(0, &hash_ctx);

        /* XRDP: 4th param is int_ctx pointer (NULL for no internal context) */
#if (CHIP_VER < RDP_GEN_100)
        rc = drv_hash_rule_add(HASH_TABLE_LOCAL_IP, (uint8_t *)&hash_key,
            NULL, (uint8_t *)&hash_ctx, &key_idx);
#else
        rc = drv_hash_rule_add(HASH_TABLE_LOCAL_IP, (uint8_t *)&hash_key,
            (uint8_t *)&hash_ctx, sizeof(hash_ctx), &key_idx);
#endif
    }
    else
    {
#if (CHIP_VER < RDP_GEN_100)
        /* Entry already exists, retrieve its index from hash result */
        key_idx = hash_res.match_index;
#else
        key_idx = hash_res.match_idx;
#endif
    }

exit:
    if (!rc)
    {
        *channel_index = key_idx;
    }
    return rc;
}

int rdd_ipv4_host_address_table_set(uint32_t table_index, bdmf_ipv4 ipv4_host_addr, uint16_t ref_count)
{
    int ret = BDMF_ERR_OK;
    rdd_hash_channel_key_t rdd_key;
    uint32_t channel_index;

    if (table_index >= CPU_DEFS_IPV4_HOST_TBL_SIZE)
        return BDMF_ERR_PARM;

    rdd_key.mcast_group.l3.gr_ip.family = bdmf_ip_family_ipv4;
    rdd_key.mcast_group.l3.gr_ip.addr.ipv4 = ipv4_host_addr;

    if (ipv4_host_addr == 0 && ref_count == 0)
    {
        /* need to delete */
#if (CHIP_VER >= RDP_GEN_100)
        ret = drv_hash_rule_direct_delete(HASH_TABLE_LOCAL_IP, g_ipv4_host_hash_idx_table[table_index]);
#else
        /* XRDP uses drv_hash_rule_remove_index */
        ret = drv_hash_rule_remove_index(HASH_TABLE_LOCAL_IP, g_ipv4_host_hash_idx_table[table_index]);
#endif
    }
    else
    {
        ret = __rdd_local_ip_hash_add(&rdd_key, &channel_index);
    }


    if (ret != BDMF_ERR_OK)
        return ret;
    if (ipv4_host_addr != 0 || ref_count != 0)
        g_ipv4_host_hash_idx_table[table_index] = channel_index;
    g_ipv4_host_addr_table[table_index] = ipv4_host_addr;
    g_ipv4_host_ref_count_table[table_index] = ref_count;

    return ret;
}

int rdd_ipv4_host_address_table_get(uint32_t table_index, bdmf_ipv4 *ipv4_host_addr, uint16_t *ref_count)
{
    int ret = BDMF_ERR_OK;
    if (table_index >= CPU_DEFS_IPV4_HOST_TBL_SIZE)
        return BDMF_ERR_PARM;

    /*Look up address in local table, mirroring the IPv6 get accessor*/
    *ipv4_host_addr = g_ipv4_host_addr_table[table_index];
    *ref_count = g_ipv4_host_ref_count_table[table_index];

    return ret;
}

int rdd_ipv6_host_address_table_set(uint32_t table_index, const bdmf_ipv6_t *ipv6_host_addr, uint16_t ref_count)
{
    int ret = BDMF_ERR_OK;
    rdd_hash_channel_key_t rdd_key;
    uint32_t channel_index;
    int8_t zero_addr[16] = {};

    if (table_index >= CPU_DEFS_IPV6_HOST_TBL_SIZE)
        return BDMF_ERR_PARM;

    rdd_key.mcast_group.l3.gr_ip.family = bdmf_ip_family_ipv6;
    memcpy(rdd_key.mcast_group.l3.gr_ip.addr.ipv6.data, ipv6_host_addr,
            RDD_IPTV_DDR_CONTEXT_ENTRY_SRC_IPV6_ADDR_NUMBER);

    if (ref_count == 0 && !memcmp((int8_t *)ipv6_host_addr, zero_addr, sizeof(bdmf_ipv6_t)))
    {
#if (CHIP_VER >= RDP_GEN_100)
        ret = drv_hash_rule_direct_delete(HASH_TABLE_LOCAL_IP, g_ipv6_host_hash_idx_table[table_index]);
#else
        /* XRDP uses drv_hash_rule_remove_index */
        ret = drv_hash_rule_remove_index(HASH_TABLE_LOCAL_IP, g_ipv6_host_hash_idx_table[table_index]);
#endif
    }
    else
        ret = __rdd_local_ip_hash_add(&rdd_key, &channel_index);


    if (ret != BDMF_ERR_OK)
        return ret;
   /*Store ipv6 address in a local table so we can return in the get accessor*/
    g_ipv6_host_table[table_index].ipv6_address = *ipv6_host_addr;
    g_ipv6_host_table[table_index].ref_count = ref_count;
    if (!(ref_count == 0 && !memcmp((int8_t *)ipv6_host_addr, zero_addr, sizeof(bdmf_ipv6_t))))
        g_ipv6_host_hash_idx_table[table_index] = channel_index;

    return ret;
}
#endif
