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


#include <bdmf_dev.h>
#include <rdd.h>
#include <rdpa_api.h>
#include "rdp_drv_hash.h"
#include "rdpa_mcast_common.h"
#include "rdpa_mcast_whitelist.h"
#include "rdpa_mcast_whitelist_ex.h"
#include "rdpa_iptv_ex.h"
#include "rdpa_port_int.h"

int rdpa_mcast_whitelist_pre_init_ex(void)
{
    return BDMF_ERR_OK;
}

int rdpa_mcast_whitelist_post_init_ex(struct bdmf_object *mo)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);

    /* Make sure index pool is initialized */
    if (!mcast_whitelist->flow_idx_pool_p)
    {
        int err = 0;
        /* initialize the flow_idx_pool */
        mcast_whitelist->flow_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
        if (!mcast_whitelist->flow_idx_pool_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for rdpa_flow_idx_pool\n");

            return BDMF_ERR_NOMEM;
        }

        err = rdpa_flow_idx_pool_init(mcast_whitelist->flow_idx_pool_p, RDPA_MCAST_MAX_WHITELIST, "mcast_whitelist");
        if (err)
        {
            bdmf_free(mcast_whitelist->flow_idx_pool_p);
            mcast_whitelist->flow_idx_pool_p = NULL;
            return err;
        }
    }

    return BDMF_ERR_OK;
}

void rdpa_mcast_whitelist_destroy_ex(struct bdmf_object *mo)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t idx;

    if (!mcast_whitelist->flow_idx_pool_p)
        return;

    for (idx = 0; idx < RDPA_MCAST_MAX_WHITELIST; idx++)
    {
        uint32_t rdd_idx;

        if (rdpa_flow_idx_pool_get_id(mcast_whitelist->flow_idx_pool_p, idx, &rdd_idx) == 0)
        {
            BDMF_TRACE_INFO("rdpa_mcast_whitelist_destroy_ex: cleaning idx=%u rdd_idx=%u\n",
                            idx, rdd_idx);
            rdpa_mcast_common_whitelist_channel_del(rdd_idx);
#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
            if (idx < ARRAY_LENGTH(mcast_whitelist->ip_addr_array) &&
                mcast_whitelist->ip_addr_array[idx])
            {
                bdmf_free(mcast_whitelist->ip_addr_array[idx]);
                mcast_whitelist->ip_addr_array[idx] = NULL;
            }
#endif
        }
    }

    rdpa_flow_idx_pool_exit(mcast_whitelist->flow_idx_pool_p);
    bdmf_free(mcast_whitelist->flow_idx_pool_p);
    mcast_whitelist->flow_idx_pool_p = NULL;
}


/* "whitelist" attribute "read" callback */
int mcast_attr_whitelist_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                 bdmf_index index, void *val, uint32_t size)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_mcast_whitelist_t *rdpa_mc_wlist = (rdpa_mcast_whitelist_t *)val;
    uint32_t rdd_idx;
    bdmf_error_t rc = BDMF_ERR_OK;

    if (rdpa_flow_idx_pool_get_id(mcast_whitelist->flow_idx_pool_p, (uint32_t)index, &rdd_idx))
        return BDMF_ERR_NOENT;

    rc = rdpa_mcast_common_whitelist_channel_get(rdd_idx, rdpa_mc_wlist); 
    
    if (rdpa_mc_wlist->mcast_group.l3.gr_ip.family == bdmf_ip_family_ipv6)
    {
#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
        if (index < ARRAY_LENGTH(mcast_whitelist->ip_addr_array))
        {
            rdpa_mc_wlist->mcast_group.l3 = *(mcast_whitelist->ip_addr_array[index]);
        }
        else
        {
            rc = BDMF_ERR_PARM;
        }
#else
    /* zero result since rdd stores only crc of ipv6 addresses */
    rdpa_mc_wlist->mcast_group.l3.gr_ip.addr.ipv4 = 0;
    rdpa_mc_wlist->mcast_group.l3.src_ip.addr.ipv4 = 0;
#endif
    }


    return rc;
}

/* "whitelist" attribute "add" callback */
int mcast_attr_whitelist_add_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                bdmf_index *index, const void *val, uint32_t size)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_mcast_whitelist_t *rdpa_mc_wlist = (rdpa_mcast_whitelist_t *)val;
    uint32_t rdpa_flow_idx;
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_index rdd_idx;
    bool pool_idx_allocated = 0;

    rc = rdpa_mcast_common_whitelist_channel_add(rdpa_mc_wlist, &rdd_idx);

    if (rc)
        return rc;

    if (rdpa_flow_idx_pool_get_index(mcast_whitelist->flow_idx_pool_p, &rdpa_flow_idx))
    {
        rc = BDMF_ERR_NORES;
        goto exit;
    }

    pool_idx_allocated = 1;

    if (rdpa_flow_idx_pool_set_id(mcast_whitelist->flow_idx_pool_p, rdpa_flow_idx, rdd_idx) != 0)
    {
        rdpa_flow_idx_pool_return_index(mcast_whitelist->flow_idx_pool_p, rdpa_flow_idx);
        pool_idx_allocated = 0;
        rc = BDMF_ERR_NORES;
        goto exit;
    }


#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (rdpa_flow_idx < ARRAY_LENGTH(mcast_whitelist->ip_addr_array))
    {
        rdpa_iptv_l3_t *l3_ptr = (rdpa_iptv_l3_t *)bdmf_alloc(sizeof(rdpa_iptv_l3_t));
        if (!l3_ptr)
        {
            BDMF_TRACE_ERR("Memory allocation failure for rdpa_iptv_l3_t\n");

            rc = BDMF_ERR_NOMEM;
            goto exit;
        }
        *l3_ptr = rdpa_mc_wlist->mcast_group.l3;
        mcast_whitelist->ip_addr_array[rdpa_flow_idx] = l3_ptr;
    }
    else
    {
        rc = BDMF_ERR_PARM;
        goto exit;
    }
#endif

    *index = (bdmf_index)rdpa_flow_idx;

exit:
    if (rc)
    {
        rdpa_mcast_common_whitelist_channel_del(rdd_idx);
        if (pool_idx_allocated)
        {
            rdpa_flow_idx_pool_return_index(mcast_whitelist->flow_idx_pool_p, rdpa_flow_idx);
        }
    }

    return rc;
}

/* "whitelist" attribute "del" callback */
int mcast_attr_whitelist_delete_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                   bdmf_index index)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdd_idx = RDD_FLOW_ID_INVALID;
    bdmf_error_t rc = BDMF_ERR_OK;
    int pool_rc;

    pool_rc = rdpa_flow_idx_pool_get_id(mcast_whitelist->flow_idx_pool_p, (uint32_t)index, &rdd_idx);
    if (pool_rc)
    {
        BDMF_TRACE_ERR("mcast_attr_whitelist_delete_ex: index=%u pool_rc=%d rdd_idx=%u (INVALID=0x%x)\n",
            (uint32_t)index, pool_rc, rdd_idx, RDD_FLOW_ID_INVALID);

        return BDMF_ERR_NOENT;
     }


    rc = rdpa_mcast_common_whitelist_channel_del(rdd_idx);

    if (rc)
        return rc;

    rdpa_flow_idx_pool_return_index(mcast_whitelist->flow_idx_pool_p, (uint32_t)index);

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (index < ARRAY_LENGTH(mcast_whitelist->ip_addr_array))
    {
        bdmf_free(mcast_whitelist->ip_addr_array[index]);
        mcast_whitelist->ip_addr_array[index] = 0;
    }
    else
    {
        rc = BDMF_ERR_PARM;
    }
#endif

    return rc;
}

/* "whitelist" attribute "find" callback */
int mcast_attr_whitelist_find_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                 bdmf_index *index, void *val, uint32_t size)
{
    mcast_whitelist_drv_priv_t *mcast_whitelist = (mcast_whitelist_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_mcast_whitelist_t *rdpa_mc_wlist = (rdpa_mcast_whitelist_t *)val;
    bdmf_index _rdd_idx;
    uint32_t rdd_idx, rdpa_flow_idx = 0;
    bdmf_error_t rc = BDMF_ERR_OK;

    rc = rdpa_mcast_common_whitelist_channel_index_find(rdpa_mc_wlist, &_rdd_idx);
    rdd_idx = _rdd_idx;

    if (!rc && rdpa_flow_idx_pool_reverse_get_index(mcast_whitelist->flow_idx_pool_p, &rdpa_flow_idx, rdd_idx))
        return BDMF_ERR_NOENT;

    *index = (bdmf_index)rdpa_flow_idx;

    return rc;
}

/* "whitelist enable_port" attribute "read" callback */
int mcast_attr_whitelist_enable_port_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    bdmf_boolean *enable_ptr = (bdmf_boolean *)val;

    port_drv_priv_t *port;

    if (!port_objects[index])
        return BDMF_ERR_NOENT;

    port = (port_drv_priv_t *)bdmf_obj_data(port_objects[index]);
    *enable_ptr = !port->cfg.skip_mcast_whitelist_lkp;
    return 0;
}

/* "whitelist enable_port" attribute "write" callback */
int mcast_attr_whitelist_enable_port_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "whitelist stat" attribute "read" callback */
int mcast_attr_whitelist_stats_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                       bdmf_index index, void *val, uint32_t size)
{
    /* For multi-stream mode, whitelist statistics per channel are not supported. We should use master flow statistics
     * instead */
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "whitelist global_stat" attribute read callback */
static rdpa_mcast_whitelist_stat_t accumulative_mcast_whitelist_stat = {};

/*****************************************************************************************
* mcast_attr_whitelist_global_stat_read_ex read mcast_whitelist debug statistics
*     the final statistic is calculated according following formulas:
*     mcast_whitelist_stat.dropped_pkt = IPTV_HASH_LKP_MISS_DROP + IPTV_INVALID_CTX_ENTRY_DROP +
*                                   IPTV_SRC_IP_VID_LKP_MISS_DROP
*     mcast_whitelist_stat.rx_pkt = IPTV_TOTAL_DROP_PKT + RX_IPTV_VALID_PKT
*     mcast_whitelist_stat.rx_bytes = IPTV_TOTAL_DROP_BYTES + RX_IPTV_VALID_BYTES
*****************************************************************************************/
int mcast_attr_whitelist_global_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
                                             bdmf_index index, void *val, uint32_t size)
{
    rdpa_mcast_whitelist_stat_t *stat = (rdpa_mcast_whitelist_stat_t *)val;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t rx_valid_pkt, drop_pkt;
    uint64_t rx_valid_bytes, drop_bytes;
 
    memset(stat, 0, sizeof(rdpa_mcast_whitelist_stat_t));

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_IPTV_VALID_PKT, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_RX_IPTV_VALID_PKT, rc %d\n", rc);
    }
    rx_valid_pkt = (uint32_t)cntr_arr[0];
    rdpa_common_update_cntr_results_uint32(&(stat->rx_pkt), &(accumulative_mcast_whitelist_stat.rx_pkt), rx_valid_pkt);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_IPTV_VALID_BYTES, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "can't read RX_IPTV_VALID_BYTES counter, error = %d\n", rc);
    }
    rx_valid_bytes = cntr_arr[0];
    rdpa_common_update_cntr_results_uint64(&(stat->rx_byte), &(accumulative_mcast_whitelist_stat.rx_byte), rx_valid_bytes);

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_IPTV_TOTAL_DROP_PKT, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_IPTV_TOTAL_DROP_PKT, rc %d\n", rc);
    }
    drop_pkt = (uint32_t)cntr_arr[0];
    rdpa_common_update_cntr_results_uint32(&(stat->dropped_pkt), &(accumulative_mcast_whitelist_stat.dropped_pkt), drop_pkt);

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_IPTV_TOTAL_DROP_BYTES, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_IPTV_TOTAL_DROP_BYTES, rc %d\n", rc);
    }
    drop_bytes = cntr_arr[0];
    rdpa_common_update_cntr_results_uint64(&(stat->dropped_byte), &(accumulative_mcast_whitelist_stat.dropped_byte), drop_bytes);

    return BDMF_ERR_OK;
}

