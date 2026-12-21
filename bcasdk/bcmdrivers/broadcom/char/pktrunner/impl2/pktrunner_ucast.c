/*
<:copyright-BRCM:2013:proprietary:standard

   Copyright (c) 2013 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:> 
*/

/*
*******************************************************************************
*
* File Name  : ptkrunner_ucast.c
*
* Description: This implementation translates Unicast Blogs into Runner Flows
*              for xDSL platforms.
*
*******************************************************************************
*/
#include "pktrunner_arch.h"
#include <rdpa_api.h>
//#include <rdpa_flow_id_pool.h>

#include "cmdlist_api.h"
#include "pktrunner_proto.h"
#include "pktrunner_ucast.h"
#include "pktrunner_mcast.h"
#include "rdpa_mw_blog_parse.h"


#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
#include "bcmspumsg.h"
#endif

bdmf_object_handle ucast_class = NULL;

static int ip_addresses_table_index_g;
int runnerUcast_ipv6_addresses_table_add(Blog_t *blog_p, uint32_t *table_sram_address_p)
{
    rdpa_ip_addresses_table_t ipAddr_table;
    bdmf_index index;
    int ret;

    ipAddr_table.src_addr.family = bdmf_ip_family_ipv6;
    ipAddr_table.dst_addr.family = bdmf_ip_family_ipv6;

    memcpy(ipAddr_table.src_addr.addr.ipv6.data,
           blog_p->tupleV6.saddr.p8,
           sizeof(bdmf_ipv6_t));

    memcpy(ipAddr_table.dst_addr.addr.ipv6.data,
           &blog_p->tupleV6.saddr.p8[sizeof(bdmf_ipv6_t)],
           sizeof(bdmf_ipv6_t));

    ret = rdpa_ucast_ip_addresses_table_add(ucast_class, &index, &ipAddr_table);
    if(ret < 0)
    {
        __logInfo("Could not rdpa_ucast_ip_addresses_table_add");

        return __pktRunnerConvertRdpaErr(ret);
    }

    ip_addresses_table_index_g = index;

    *table_sram_address_p = ipAddr_table.sram_address;

    return 0;
}

int runnerUcast_ipv4_addresses_table_add(Blog_t *blog_p, uint32_t *table_sram_address_p)
{
    rdpa_ip_addresses_table_t ipAddr_table;
    bdmf_index index;
    int ret;

    /* Add the IPv4 tunnel addresses to Runner's IP Adrresses Table,
       so FW can verify the tunnel's IPv4 SA */

    ipAddr_table.src_addr.family = bdmf_ip_family_ipv4;
    ipAddr_table.dst_addr.family = bdmf_ip_family_ipv4;

    ipAddr_table.src_addr.addr.ipv4 = blog_p->rx.tuple.saddr;
    ipAddr_table.dst_addr.addr.ipv4 = blog_p->rx.tuple.daddr;

    ret = rdpa_ucast_ip_addresses_table_add(ucast_class, &index, &ipAddr_table);
    if(ret < 0)
    {
        __logInfo("Could not rdpa_ucast_ip_addresses_table_add");

        return __pktRunnerConvertRdpaErr(ret);
    }

    ip_addresses_table_index_g = index;

    *table_sram_address_p = ipAddr_table.sram_address;

    return 0;
}

int pktrunner_ucast_cmdlist_create(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p,
                                   void **cmdlist_buffer_pp, rdpa_ip_flow_result_t *result_p)
{
#if defined(BCM63158)
    cmdlist_cmd_target_t target = CMDLIST_CMD_TARGET_SRAM;
#else
    cmdlist_cmd_target_t target = CMDLIST_CMD_TARGET_DDR;
#endif
    int cmd_list_data_length;
    int tx_adjust;
    int err;

    ip_addresses_table_index_g = RDPA_UCAST_IP_ADDRESSES_TABLE_INDEX_INVALID;
    result_p->ip_addresses_table_index = RDPA_UCAST_IP_ADDRESSES_TABLE_INDEX_INVALID;

    cmdlist_init(result_p->cmd_list, RDPA_CMD_LIST_UCAST_LIST_SIZE,
                 RDPA_CMD_LIST_UCAST_LIST_OFFSET);

    blog_p->force_l2_hdr_copy = is_force_l2_hdr_cpy_set();
    err = cmdlist_ucast_create(blog_p, target, prepend_p,
                               cmdlist_buffer_pp, PKTRUNNER_BRCM_TAG_MODE, &tx_adjust);
    if(err)
    {
        __logInfo("Could not cmdlist_create");

        return err;
    }

    result_p->cmd_list_length = cmdlist_get_length(&cmd_list_data_length);
    result_p->cmd_list_data_length = cmd_list_data_length;
    result_p->tx_adjust = tx_adjust;
    result_p->pathstat_idx = blog_p->hw_pathstat_idx;

    __debug("cmd_list_length = %u, data_length = %u\n",
            result_p->cmd_list_length, cmd_list_data_length);
    __dumpCmdList(result_p->cmd_list);

    {
        /* Current mcast implementation in firmware uses the last 32Byte of context SRAM space
         * to store the client vector, so we cannot allow >96 bytes of cmdlist. */
#if defined(CONFIG_BCM_CMDLIST_XPE)
        int len_to_cmp = result_p->cmd_list_data_length;
#else
        int len_to_cmp = result_p->cmd_list_length;
#endif
        if (blog_p->rx.multicast && len_to_cmp > 96)
        {
            __logError("Multicast cmdlist len=%d >96 not allowed",len_to_cmp);
            return -EINVAL;
        }
    }

    /* ip_addresses_table_index gets set as part of command list creation.*/
    if(T4in6UP(blog_p) || T6in4DN(blog_p))
    {
        result_p->ip_addresses_table_index = ip_addresses_table_index_g;
    }
    return err;
}

int runnerUcast_activate(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p,
                         void **cmdlist_buffer_pp, uint32_t *flow_index_p)
{
    rdpa_ip_flow_info_t ip_flow = {};
    int err;
    bdmf_index index_flow = FHW_TUPLE_INVALID;

    memset(&ip_flow, 0, sizeof(rdpa_ip_flow_info_t));

#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
#if !defined(CONFIG_RUNNER_FPI)
    /* flow association to offload session is only applicable to fcache model */
    /* skip association for FPI images */
    if (blog_p->spu.is_hw_resp)
    {
        ip_flow.key.spu_resp = 1;
        ip_flow.key.tunnel_flowid = (blog_p->spu.session_id & 0xFF) | (blog_p->spu.spu_mark_key << 8);
    }
#endif

    if (blog_p->tx.info.phyHdrType == BLOG_SPU_DS || blog_p->tx.info.phyHdrType == BLOG_SPU_US)
    {
        err = -1;

        if (blog_p->is_tunnel && RX_ESPv4oUDP(blog_p))
        {
            /* this is the outer tunnel flow, skip creating the SPU decryption flow for now */
            err = 0;
            ip_flow.result.esp_o_udp = 1;
            ip_flow.result.cmd_list_data_length = TUNNEL_OUTER_FLOW_CMDDATA_SIZE;
            ip_flow.result.cmd_list_length = TUNNEL_OUTER_FLOW_CMDLIST_SIZE;
            ip_flow.result.is_tunnel = 1;
        }
        else
        {
            if((blog_p->tx.info.phyHdrType == BLOG_SPU_DS && blog_p->spu.offload_ds == 0) ||
               (blog_p->tx.info.phyHdrType == BLOG_SPU_US && blog_p->spu.offload_us == 0))
            {
                __logInfo("this is not an SPU offload flow");
                goto abort_activate;
            }
        }
        if(blog_p->spu.offload_us || blog_p->spu.offload_ds)
        {
            /* would we need an additional flow for UDP port lookup before the tunnel terminating SPI flow */
            ip_flow.result.esp_o_udp = RX_ESPoUDP(blog_p);

            err = pktrunner_ucast_cmdlist_create(blog_p, prepend_p, cmdlist_buffer_pp, &ip_flow.result);
            __logInfo("ucast_cmdlist called err %d session_id %d\n", err, blog_p->spu.session_id);

            ip_flow.result.spu = 1;
            ip_flow.result.crypto_session_id = blog_p->spu.session_id;
        }
    }
    else
#endif /* CONFIG_BCM_SPU_HW_OFFLOAD */
    {
        if (!blog_p->is_tunnel)
        {
            err = pktrunner_ucast_cmdlist_create(blog_p, prepend_p, cmdlist_buffer_pp, &ip_flow.result);

            if (err != 0)
            {
                __logInfo("Could not ucast_cmdlist_create");
                goto abort_activate;
            }
        }
        else /* (blog_p->is_tunnel) */
        {
            __logInfo("Adding tunnel outer flow, use cmdlist to carry tunnel_info\n");
            ip_flow.result.cmd_list_data_length = TUNNEL_OUTER_FLOW_CMDDATA_SIZE;
            ip_flow.result.cmd_list_length = TUNNEL_OUTER_FLOW_CMDLIST_SIZE;
            ip_flow.result.is_tunnel = 1;
        }
    }

    err = __ucastSetFwdAndFilters(blog_p, &ip_flow);
    if (err != 0)
    {
        __logInfo("Could not setFwdAndFilters");

        goto abort_activate;
    }

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* l2 flooding set */
    if (BLOG_RX_UNKNOWN_UCAST(blog_p))
    {
        ip_flow.result.is_flood = 1;
        if (blog_p->client_id == BLOG_GROUP_MASTER_CLIENT_ID) /* master flow */
        {
            blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx,
                     ip_flow.result.clients_vector,
                     sizeof(ip_flow.result.clients_vector) / 4);

            ip_flow.key.client_idx = 0;
            ip_flow.result.max_pkt_len = blog_p->rx_max_pktlen + 4;
            ip_flow.result.is_group_master = 1;
        }
        else
        {
            ip_flow.key.client_idx = blog_p->client_id;
            ip_flow.result.is_group_master = 0;
            /* For unknown ucast, the policer is attached to the master flow.
             * Do not attach policer to client flow. */
            ip_flow.result.policer_obj = NULL;
        }
    }
#endif

    if (blog_p->tx.info.phyHdrType == BLOG_SPDTST && blog_p->is_inner_flow && blog_p->spdtst_bits.is_tcp)
        ip_flow.result.tunnel_inner_pkt_offset = blog_p->tunnel.inner.inner_pkt_offset;

     __logInfo("calling rdpa_ucast_flow_add\n");
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    if (blog_p->tx.info.phyHdrType == BLOG_SPDTST && !blog_p->spdtst_bits.is_tcp)
    {
        bdmf_object_handle udpspdt_obj;
        rdpa_udpspdtest_rx_info_t _rx_info = { 0 };
        int stream_idx = blog_p->spdtst_bits.stream_idx;;

        err = rdpa_udpspdtest_get(&udpspdt_obj);
        if (err)
        {
            __logError("Failed to create udpspdtest flow\n");
            err = __pktRunnerConvertRdpaErr(err);
            goto abort_activate;
        }

        if (blog_p->is_inner_flow)
            _rx_info.tunnel_inner_pkt_offset = blog_p->tunnel.inner.inner_pkt_offset;

        _rx_info.flow_added = 1;
        err = rdpa_udpspdtest_rx_info_set(udpspdt_obj, stream_idx, &_rx_info);
        if (err == 0)
        {
            err = rdpa_ucast_flow_add(ucast_class, &index_flow, &ip_flow);
            if (err != 0)
            {
                _rx_info.flow_added = 0;
                rdpa_udpspdtest_rx_info_set(udpspdt_obj, stream_idx, &_rx_info);
            }
        }
    }
    else
#endif
    {
        err = rdpa_ucast_flow_add(ucast_class, &index_flow, &ip_flow);
    }

    if (err != 0)
    {
        if (err != BDMF_ERR_NO_MORE)
            __logError("Cannot rdpa_ucast_flow_add\n");

        err = __pktRunnerConvertRdpaErr(err);
        goto abort_activate;
    }

    __logInfo("[rdpa_ucast_flow_add] index_flow: %ld", index_flow);

    *flow_index_p = (uint32_t)index_flow;

    return err;

abort_activate:

    if (*cmdlist_buffer_pp)
    {
        cmdlist_buffer_free(*cmdlist_buffer_pp);
    }

    if (ip_flow.result.ip_addresses_table_index != RDPA_UCAST_IP_ADDRESSES_TABLE_INDEX_INVALID)
    {
        int ret;

        ret = rdpa_ucast_ip_addresses_table_delete(ucast_class, ip_flow.result.ip_addresses_table_index);
        if (ret < 0)
        {
            __logError("Cannot rdpa_ucast_ip_addresses_table_delete (index %d)",
                       ip_flow.result.ip_addresses_table_index);
            ret = __pktRunnerConvertRdpaErr(ret);
        }
    }

    return err;
}
static int ucastDeleteFlow(uint32_t rdpa_flow_key, int speculative, void *cmdlist_buffer_p)
{
    rdpa_ip_flow_info_t ip_flow;
    int rc;

    rc = rdpa_ucast_flow_get(ucast_class, rdpa_flow_key, &ip_flow);
    if(rc < 0)
    {
        if(!speculative)
        {
            __logError("Cannot rdpa_ucast_flow_get (rdpa_flow_key %u)", rdpa_flow_key);
        }

        return __pktRunnerConvertRdpaErr(rc);
    }

#if defined(CONFIG_RNR_IP_ADDR_TABLE)
    if(ip_flow.result.ip_addresses_table_index != RDPA_UCAST_IP_ADDRESSES_TABLE_INDEX_INVALID)
    {
        rc = rdpa_ucast_ip_addresses_table_delete(ucast_class, ip_flow.result.ip_addresses_table_index);
        if(rc < 0)
        {
            __logError("Cannot rdpa_ucast_ip_addresses_table_delete (index %d)",
                       ip_flow.result.ip_addresses_table_index);

            return __pktRunnerConvertRdpaErr(rc);
        }
    }
#endif

    rc = rdpa_ucast_flow_delete(ucast_class, rdpa_flow_key);
    if(rc < 0)
    {
        __logError("Cannot rdpa_ucast_flow_delete (rdpa_flow_key %u)", rdpa_flow_key);

        return __pktRunnerConvertRdpaErr(rc);
    }

    if(cmdlist_buffer_p)
    {
        cmdlist_buffer_free(cmdlist_buffer_p);

        cmdlist_buffer_p = NULL;
    }

    return 0;
}

int runnerUcast_deactivate(uint32_t rdpa_flow_key, void *cmdlist_buffer_p)
{
    return ucastDeleteFlow(rdpa_flow_key, 0, cmdlist_buffer_p);
}

int runnerUcast_update(BlogUpdate_t update, uint32_t rdpa_flow_key, Blog_t *blog_p)
{
    rdpa_ip_flow_info_t ip_flow = {};
    int rc;

    rc = rdpa_ucast_flow_get(ucast_class, rdpa_flow_key, &ip_flow);
    if (rc)
        return __pktRunnerConvertRdpaErr(rc);

    switch(update)
    {
        case BLOG_UPDATE_DPI_QUEUE:
            __set_dpiqos_flow_results(&ip_flow.result.service_q_id, &ip_flow.result.is_service_queue, &ip_flow.result.queue_id, blog_p);
            break;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
        case BLOG_UPDATE_BITMAP:
        case BLOG_UPDATE_FWD_AND_TRAP:
            if (ip_flow.key.client_idx != 0 || !ip_flow.result.is_flood)
            {
                __logError("flooding ucast flow update failed, it is not a master flow, BLOG update: <%d>", update);
                return -1;
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_BITMAP)
            {
                rc = blog_copy_group_client_bitmap(blog_p->group_type, blog_p->group_bitmap_idx, ip_flow.result.clients_vector,
                    sizeof(ip_flow.result.clients_vector)/4);
                if (rc)
                {
                    __logError("Failed to update ucast flow client_vector,Blog update: <%d>, err: <%d>", update, rc);
                    return -1;
                }
            }

            if (update == BLOG_UPDATE_BITMAP_FWD_AND_TRAP || update == BLOG_UPDATE_FWD_AND_TRAP)
            {
                ip_flow.result.fwd_and_trap = blog_p->fwd_and_trap;
            }

            break;
#endif
        case BLOG_UPDATE_LAG_HASH_PORT:
            {
                if ((ip_flow.result.port_egress_obj = blog_parse_egress_port_get(blog_p)) == NULL)
                {
                    __logError("Egress port object NULL");
                    return -1;
                }
                break;
            }

        case BLOG_UPDATE_SCOREINFO:
            {
                /*TODO update score info with incarn & dir in hw flow */
                __logDebug(" score hw flow update score_key[%d:%d] dcp_mask=%x\n",
                        blog_p->score_info.score_key.incarn, blog_p->score_info.score_key.idx,
                        blog_p->score_info.score_dcp_bitmask);
                ip_flow.result.score_stream_incarn = blog_p->score_info.score_key.incarn;
                ip_flow.result.score_stream_to_wan = blog_p->score_info.score_key.to_wan;
                ip_flow.result.score_stream_dir = blog_p->score_info.score_key.dir;
                ip_flow.result.score_stream_id = blog_p->score_info.score_key.idx;
                ip_flow.result.score_dcp_bitmask = blog_p->score_info.score_dcp_bitmask;
                break;
            }

        default:
            __logError("Invalid BLOG Update: <%d>", update);
            return -1;
    }

    rc = rdpa_ucast_flow_set(ucast_class, rdpa_flow_key, &ip_flow);
    return __pktRunnerConvertRdpaErr(rc);
}

/*
 *------------------------------------------------------------------------------
 * Function   : runnerUcast_refresh
 * Description: This function is invoked to collect flow statistics
 * Parameters :
 *  flowIdx : 30bit index to refer to a Runner flow
 * Returns    : Total hits on this connection.
 *------------------------------------------------------------------------------
 */
int runnerUcast_refresh(uint32_t rdpa_flow_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p)
{
    rdpa_stat_t flow_stat;
    int rc;

    rc = rdpa_ucast_flow_stat_get(ucast_class, rdpa_flow_key, &flow_stat);
    if (rc < 0)
    {
        //__logError("Could not get flowIdx<%d> stats, rc %d", flowIdx, rc);
        return __pktRunnerConvertRdpaErr(rc);
    }

    *pktsCnt_p = flow_stat.packets; /* cummulative packets */
    *octetsCnt_p = flow_stat.bytes;

  //  __logDebug( "rdpa_flow_key<%03u> "
    //            "cumm_pkt_hits<%u> cumm_octet_hits<%u>\n",
      //          rdpa_flow_key, *pktsCnt_p, *octetsCnt_p );

    return 0;
}

/*
*******************************************************************************
* Function   : runnerUcast_construct
* Description: Constructs the Runner Protocol layer
*******************************************************************************
*/
int __init runnerUcast_construct(void *idx_p, void *disp_p)
{
    int ret = 0;
    BDMF_MATTR_ALLOC(ucast_attrs, rdpa_ucast_drv());

    ret = rdpa_ucast_get(&ucast_class);
    if (ret)
    {
#ifdef PBIT_KEY_MODE
        bdmf_boolean pbit_key_mode;
        rdpa_fc_global_cfg_t fc_global_cfg = {};
#endif
        ret = rdpa_ucast_flow_idx_pool_ptr_set(ucast_attrs, idx_p);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object cannot set rdpa_flow_idx_pool.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
        ret = rdpa_ucast_flow_disp_pool_ptr_set(ucast_attrs, disp_p);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object cannot set flow_disp_pool_ptr.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }

#ifdef PBIT_KEY_MODE
        pbit_key_mode = get_scratch_pad_pbit_key_mode();
        set_pbit_key_mode_enabled(pbit_key_mode);
        fc_global_cfg.fc_pbit_key_mode = pbit_key_mode;
        ret = rdpa_ucast_fc_global_cfg_set(ucast_attrs, &fc_global_cfg);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object cannot set fc_global_cfg.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
#endif

        ret = bdmf_new_and_set(rdpa_ucast_drv(), NULL, ucast_attrs, &ucast_class);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object does not exist and can't be created.\n");
            ret = __pktRunnerConvertRdpaErr(ret);
            goto exit;
        }
    }
    else
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object already exists\n");
        ret = -EEXIST;
        goto exit;
    }

    runnerHost_construct();

exit:
    BDMF_MATTR_FREE(ucast_attrs);

    bcm_print("Initialized Runner Unicast Layer\n");
    return ret;
}

/*
*******************************************************************************
* Function   : runnerUcast_destruct
* Description: Destructs the Runner Protocol layer
* WARNING: __exit_refok suppresses warnings from CONFIG_DEBUG_SECTION_MISMATCH
*          This should only be called from __init or __exit functions.
*******************************************************************************
*/
void __ref runnerUcast_destruct(void)
{
    runnerHost_destruct();

    if(ucast_class)
    {
        /* Ucast flow deletion will take place when ucast objects gets destroyed */
        bdmf_destroy(ucast_class);
        ucast_class = NULL;
    }
    else
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa ucast_class object is NULL\n");
    }
}

