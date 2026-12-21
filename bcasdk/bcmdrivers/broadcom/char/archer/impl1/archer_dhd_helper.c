/*
* <:copyright-BRCM:2021:proprietary:standard
* 
*    Copyright (c) 2021 Broadcom 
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

/*
*******************************************************************************
*
* File Name  : archer_dhd_helper.c
*
* Description: Archer DHD API
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/nbuff.h>

#include "sysport_rsb.h"
#include "sysport_classifier.h"

#include "archer.h"
#include "archer_driver.h"
#include "archer_thread.h"
#if defined(CONFIG_BCM_DHD_CROSSBOW)
#include "crossbow_driver.h"
#include "crossbow_socket.h"
#include "crossbow_dhd.h"
#define archer_dhd_radio_t crossbow_dhd_radio_t
#define archer_dhd_g crossbow_dhd_g
#define ARCHER_DHD_RADIO_MAX RDPA_MAX_DHD_OFFL_RADIOS
#else
#include "archer_dhd.h"
#endif

static int bdmf_new_and_set_hook(void *void_p)
{
    bdmf_new_and_set_arg_t *arg_p = void_p;
    archer_dhd_helper_attr_t *attr_p = (archer_dhd_helper_attr_t *)arg_p->mo_;
    uint32_t radio_idx = attr_p->radio_idx;

    if(radio_idx >= ARCHER_DHD_RADIO_MAX)
    {
        __logError("Invalid radio_idx: %u", radio_idx);

        return -1;
    }

    *arg_p->radio_handle = (bdmf_object_handle)&archer_dhd_g.radio[radio_idx];

    bcm_print("bdmf_new_and_set: radio_idx %u, radio_handle 0x%px\n", radio_idx, *arg_p->radio_handle);

    return 0;
}

static void dhd_init_cfg_dump(rdpa_dhd_init_cfg_t *init_cfg)
{
    bcm_print("Initial configuration\n");
    bcm_print("=================================\n");
    bcm_print("\trx_post_flow_ring_base_addr : %px\n", init_cfg->rx_post_flow_ring_base_addr);
    bcm_print("\ttx_post_flow_ring_base_addr : %px\n", init_cfg->tx_post_flow_ring_base_addr);
    bcm_print("\trx_complete_flow_ring_base_addr : %px\n", init_cfg->rx_complete_flow_ring_base_addr);
    bcm_print("\ttx_complete_flow_ring_base_addr : %px\n", init_cfg->tx_complete_flow_ring_base_addr);
    bcm_print("\n");
    bcm_print("\tr2d_wr_arr_base_addr : %px, phys_addr : %px\n", init_cfg->r2d_wr_arr_base_addr, (void *)(uintptr_t)init_cfg->r2d_wr_arr_base_phys_addr);
    bcm_print("\td2r_rd_arr_base_addr : %px, phys_addr : %px\n", init_cfg->d2r_rd_arr_base_addr, (void *)(uintptr_t)init_cfg->d2r_rd_arr_base_phys_addr);
    bcm_print("\tr2d_rd_arr_base_addr : %px, phys_addr : %px\n", init_cfg->r2d_rd_arr_base_addr, (void *)(uintptr_t)init_cfg->r2d_rd_arr_base_phys_addr);
    bcm_print("\td2r_wr_arr_base_addr : %px, phys_addr : %px\n", init_cfg->d2r_wr_arr_base_addr, (void *)(uintptr_t)init_cfg->d2r_wr_arr_base_phys_addr);
    bcm_print("\ttx_post_mgmt_arr_base_addr : %px, phys_addr : %px\n", init_cfg->tx_post_mgmt_arr_base_addr, (void *)(uintptr_t)init_cfg->tx_post_mgmt_arr_base_phys_addr);
    bcm_print("\n");

    bcm_print("\tDoorbell Post Wakeup register : phy_addr: 0x%x, virt_addr: %px\n", init_cfg->dongle_wakeup_register, init_cfg->dongle_wakeup_register_virt);
    bcm_print("\tDoorbell Complete Wakeup register : phy_addr: 0x%x, virt_addr: %px\n", init_cfg->dongle_wakeup_register_2, init_cfg->dongle_wakeup_register_2_virt);
    bcm_print("\tDoorbell ISR : %px\n", init_cfg->doorbell_isr);
    bcm_print("\tDoorbell CTX : %px\n", init_cfg->doorbell_ctx);

    bcm_print("\tadd_llcsnap_header : %d\n", init_cfg->add_llcsnap_header);
    bcm_print("\tflow_ring_format : %d\n", init_cfg->flow_ring_format);
    bcm_print("\tidma_active : %d\n", init_cfg->dongle_wakeup_hwa);
    bcm_print("\thbqd mode : %d\n", init_cfg->hbqd_mode);
    bcm_print("\trx_post ring size : %d\n", init_cfg->rx_post_ring_size);
    bcm_print("\trx_complete ring size : %d\n", init_cfg->rx_cmpl_ring_size);
    bcm_print("\ttx_complete ring size : %d\n", init_cfg->tx_cmpl_ring_size);
}

static int rdpa_dhd_helper_init_cfg_set_hook(void *void_p)
{
    rdpa_dhd_helper_init_cfg_set_arg_t *arg_p = void_p;
    archer_dhd_helper_attr_t *attr_p = (archer_dhd_helper_attr_t *)arg_p->mo_;
    uint32_t radio_idx = attr_p->radio_idx;
    int rc;

    if(radio_idx >= ARCHER_DHD_RADIO_MAX)
    {
        __logError("Invalid radio_idx: %u", radio_idx);

        return -1;
    }

    dhd_init_cfg_dump(arg_p->init_cfg);

    rc = rdd_dhd_hlp_cfg(radio_idx, arg_p->init_cfg, 1);
    if(rc)
    {
        __logError("Failed to initialize Radio %u, rc %d\n", radio_idx, rc);
    }

    return rc;
}

static int rdpa_dhd_helper_flush_set_hook(void *void_p)
{
    rdpa_dhd_helper_flush_set_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;

    return rdp_drv_dhd_helper_flow_ring_flush(radio_ptr->radio_idx, arg_p->flush);
}

static int rdpa_dhd_helper_flow_ring_enable_set_hook(void *void_p)
{
    rdpa_dhd_helper_flow_ring_enable_set_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;

    if(arg_p->flow_ring_idx < 2)
    {
        __logError("flow_ring_idx (%u) < 2", arg_p->flow_ring_idx);

        return BDMF_ERR_PARM;
    }

    return rdp_drv_dhd_helper_flow_ring_enable_set(radio_ptr->radio_idx,
                                                   arg_p->flow_ring_idx,
                                                   arg_p->enable);
}

#if defined(CONFIG_BCM_DHD_CROSSBOW)

static int rdpa_dhd_helper_flow_ring_update_set_hook(void *void_p)
{
    rdpa_dhd_helper_flow_ring_update_set_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;

    return rdp_drv_dhd_helper_flow_ring_update_set(radio_ptr->radio_idx,
                                                   arg_p->data.u32);
}

#else /* !CONFIG_BCM_DHD_CROSSBOW */

static int rdpa_dhd_helper_flow_ring_update_set_hook(void *void_p)
{
    return 0;
}

#endif /* CONFIG_BCM_DHD_CROSSBOW */

static int rdpa_dhd_helper_rx_post_init_hook(void *void_p)
{
    bdmf_object_handle mo_ = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)mo_;

    return rdp_drv_rx_post_init(radio_ptr->radio_idx, -1) ? BDMF_ERR_NOMEM : 0;
}

static int rdpa_dhd_helper_rx_post_uninit_hook(void *void_p)
{
    bdmf_object_handle mo_ = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)mo_;
    uint32_t num_items;

    return rdp_drv_dhd_rx_post_uninit(radio_ptr->radio_idx, &num_items) ? BDMF_ERR_NOMEM : 0;
}

static int rdpa_dhd_helper_rx_post_reinit_hook(void *void_p)
{
    bdmf_object_handle mo_ = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)mo_;

    return rdp_drv_dhd_rx_post_reinit(radio_ptr->radio_idx) ? BDMF_ERR_NOMEM : 0;
}

#if defined(RDPA_DHD_HELPER_FEATURE_LBRAGGR_SUPPORT)
static int rdpa_dhd_helper_aggregation_size_set_hook(bdmf_object_handle mo_, int access_category, int aggregation_size)
{
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)mo_;

    return rdd_dhd_helper_aggregation_size_set(radio_ptr, access_category, aggregation_size);
}

static int rdpa_dhd_helper_aggregation_timer_set_hook(bdmf_object_handle mo_, int aggregation_timer)
{
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)mo_;
    int access_category;
    int ret = 0;

    for(access_category=0; access_category<RDPA_MAX_AC; ++access_category)
    {
        ret |= rdd_dhd_helper_aggregation_timeout_set(radio_ptr, access_category, aggregation_timer);
    }

    return ret;
}
#endif /* RDPA_DHD_HELPER_FEATURE_LBRAGGR_SUPPORT */

static int rdpa_cpu_get_hook(void *void_p)
{
    rdpa_cpu_get_arg_t *arg_p = void_p;

    if(arg_p->radio_idx >= ARCHER_DHD_RADIO_MAX)
    {
        __logError("Invalid radio_idx: %u", arg_p->radio_idx);

        return BDMF_ERR_NOENT;
    }

    *arg_p->radio_handle = (bdmf_object_handle)&archer_dhd_g.radio[arg_p->radio_idx];

    return 0;
}

static int rdpa_cpu_num_queues_get_hook(void *void_p)
{
    rdpa_cpu_num_queues_get_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;

    *arg_p->num_queues = radio_ptr->radio_idx + 1;

    return 0;
}

static int rdpa_cpu_rxq_cfg_set_hook(void *void_p)
{
    rdpa_cpu_rxq_cfg_set_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;
#if defined(CONFIG_BCM_DHD_CROSSBOW)
    int socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_ptr->radio_idx;

    radio_ptr->rxq_cfg = *arg_p->rxq_cfg;

    crossbow_fwq_intr_enable(socket_id);
#else
    radio_ptr->cpu_cfg = *arg_p->rxq_cfg;
#endif

    return 0;
}

static int rdpa_cpu_index_get_hook(void *void_p)
{
    rdpa_cpu_index_get_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;

    *arg_p->index_ptr = radio_ptr->radio_idx;

    return 0;
}

#if defined(CONFIG_BCM_DHD_CROSSBOW)

static int rdpa_cpu_rxq_empty_hook(void *void_p)
{
    rdpa_cpu_int_arg_t *arg_p = void_p;

    return crossbow_dhd_cpu_rx_empty(arg_p->radio_idx);
}

static int rdpa_cpu_int_enable_hook(void *void_p)
{
    return 0;
}

static int rdpa_cpu_int_disable_hook(void *void_p)
{
    return 0;
}

static int rdpa_cpu_int_clear_hook(void *void_p)
{
    return 0;
}

#else /* !CONFIG_BCM_DHD_CROSSBOW */

static int rdpa_cpu_int_enable_hook(void *void_p)
{
    rdpa_cpu_int_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = &archer_dhd_g.radio[arg_p->radio_idx];
    rdpa_cpu_rxq_cfg_t *cpu_ptr = &radio_ptr->cpu_cfg;

    cpu_ptr->irq_enable = 1;

    if(cpu_ptr->irq_status)
    {
        archer_dhd_cpu_queue_notify(arg_p->radio_idx);
    }

    return 0;
}

static int rdpa_cpu_int_disable_hook(void *void_p)
{
    rdpa_cpu_int_arg_t *arg_p = void_p;
    rdpa_cpu_rxq_cfg_t *cpu_ptr = &archer_dhd_g.radio[arg_p->radio_idx].cpu_cfg;

    cpu_ptr->irq_enable = 0;

    return 0;
}

static int rdpa_cpu_int_clear_hook(void *void_p)
{
    rdpa_cpu_int_arg_t *arg_p = void_p;
    rdpa_cpu_rxq_cfg_t *cpu_ptr = &archer_dhd_g.radio[arg_p->radio_idx].cpu_cfg;

    cpu_ptr->irq_status = 0;

    return 0;
}

#endif /* CONFIG_BCM_DHD_CROSSBOW */

static int rdpa_dhd_helper_wakeup_information_get_hook(void *void_p)
{
    rdpa_dhd_wakeup_info_t *wakeup_info = void_p;

    rdp_drv_dhd_helper_wakeup_information_get(wakeup_info);

    return 0;
}

static int rdpa_dhd_helper_dhd_complete_ring_create_hook(void *void_p)
{
    rdpa_dhd_helper_dhd_complete_ring_create_arg_t *arg_p = void_p;

    return rdp_drv_dhd_helper_dhd_complete_ring_create(arg_p->radio_idx, arg_p->ring_size);
}

static int rdpa_dhd_helper_dhd_complete_ring_destroy_hook(void *void_p)
{
    rdpa_dhd_helper_dhd_complete_ring_destroy_arg_t *arg_p = void_p;

    return rdp_drv_dhd_helper_dhd_complete_ring_destroy(arg_p->radio_idx, arg_p->ring_size);
}

static int rdpa_dhd_helper_send_packet_to_dongle_hook(void *void_p)
{
    rdpa_dhd_helper_send_packet_to_dongle_arg_t *arg_p = void_p;

    return rdp_drv_dhd_cpu_tx(arg_p->info, arg_p->buffer, arg_p->length);
}

static int rdpa_cpu_packet_get_hook(void *void_p)
{
    rdpa_cpu_packet_get_arg_t *arg_p = void_p;

    return rdp_drv_dhd_cpu_rx(arg_p->radio_idx, arg_p->info);
}

static int rdpa_dhd_helper_dhd_complete_message_get_hook(void *void_p)
{
    rdpa_dhd_complete_data_t *dhd_complete_info = void_p;

    return rdp_drv_dhd_helper_dhd_complete_message_get(dhd_complete_info);
}

static int rdpa_dhd_helper_dhd_pcap_packet_get_hook(void *void_p)
{
#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
    rdpa_dhd_pcap_data_t *dhd_pcap_info = void_p;

    return rdp_drv_dhd_helper_dhd_pcap_packet_get(dhd_pcap_info);
#else
    __logError("Unavailable");

    return BDMF_ERR_ALREADY;
#endif
}

static int rdpa_dhd_helper_pcap_cfg_set_hook(void *void_p)
{
    rdpa_dhd_helper_pcap_cfg_set_arg_t *arg_p = void_p;
    archer_dhd_radio_t *radio_ptr = (archer_dhd_radio_t *)arg_p->mo_;
    uint32_t radio_idx = radio_ptr->radio_idx;

    if(radio_idx >= ARCHER_DHD_RADIO_MAX)
    {
        __logError("Invalid radio_idx: %u", radio_idx);

        return -1;
    }

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
    return rdp_drv_dhd_helper_dhd_pcap_cfg_set(radio_idx, arg_p->pcap_cfg);
#else
    __logError("Unavailable");

    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int rdpa_dhd_helper_complete_wakeup_hook(void *void_p)
{
    rdpa_dhd_helper_complete_wakeup_arg_t *arg_p = void_p;

    rdp_drv_dhd_complete_wakeup(arg_p->radio_idx, arg_p->is_tx_complete);

    return 0;
}

#if defined(CONFIG_BCM_DHD_CROSSBOW)
static int bdmf_sysb_recycle_hook(void *void_p)
{
    bdmf_sysb_recycle_arg_t *arg_p = void_p;

    crossbow_socket_recycle_handler(arg_p->pNBuff, arg_p->context, arg_p->flags);

    return 0;
}

static int bdmf_sysb_databuf_free_hook(void *void_p)
{
    uint8_t *pData = void_p;
    void *pStart = BCM_PDATA_TO_PSTART(pData);

    crossbow_socket_buf_free(pStart);

    return 0;
}
#else /* !CONFIG_BCM_DHD_CROSSBOW */
static int bdmf_sysb_recycle_hook(void *void_p)
{
    bdmf_sysb_recycle_arg_t *arg_p = void_p;

    archer_dhd_recycle(arg_p->pNBuff, arg_p->context, arg_p->flags);

    return 0;
}
#endif /* CONFIG_BCM_DHD_CROSSBOW */

void archer_dhd_helper_construct(void)
{
    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, bdmf_sysb_recycle, &g_bdmf_sysb_recycle_key);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_BDMF_NEW_AND_SET, bdmf_new_and_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_INIT_CFG_SET, rdpa_dhd_helper_init_cfg_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_FLUSH_SET, rdpa_dhd_helper_flush_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_FLOW_RING_ENABLE_SET, rdpa_dhd_helper_flow_ring_enable_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_FLOW_RING_UPDATE_SET, rdpa_dhd_helper_flow_ring_update_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_RX_POST_INIT, rdpa_dhd_helper_rx_post_init_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_RX_POST_UNINIT, rdpa_dhd_helper_rx_post_uninit_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_RX_POST_REINIT, rdpa_dhd_helper_rx_post_reinit_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_GET, rdpa_cpu_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_NUM_QUEUES_GET, rdpa_cpu_num_queues_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_RXQ_CFG_SET, rdpa_cpu_rxq_cfg_set_hook);
#if defined(CONFIG_BCM_DHD_CROSSBOW)
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_RXQ_EMPTY, rdpa_cpu_rxq_empty_hook);
#endif
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_INDEX_GET, rdpa_cpu_index_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_INT_ENABLE, rdpa_cpu_int_enable_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_INT_DISABLE, rdpa_cpu_int_disable_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_INT_CLEAR, rdpa_cpu_int_clear_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_WAKEUP_INFORMATION_GET, rdpa_dhd_helper_wakeup_information_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_COMPLETE_RING_CREATE, rdpa_dhd_helper_dhd_complete_ring_create_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_COMPLETE_RING_DESTROY, rdpa_dhd_helper_dhd_complete_ring_destroy_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_SEND_PACKET_TO_DONGLE, rdpa_dhd_helper_send_packet_to_dongle_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_CPU_PACKET_GET, rdpa_cpu_packet_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_COMPLETE_MESSAGE_GET, rdpa_dhd_helper_dhd_complete_message_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_PCAP_PACKET_GET, rdpa_dhd_helper_dhd_pcap_packet_get_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_PCAP_CFG_SET, rdpa_dhd_helper_pcap_cfg_set_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_COMPLETE_WAKEUP, rdpa_dhd_helper_complete_wakeup_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_BDMF_SYSB_RECYCLE, bdmf_sysb_recycle_hook);
#if defined(CONFIG_BCM_DHD_CROSSBOW)
    bcmFun_reg(BCM_FUN_ID_ARCHER_DHD_BDMF_SYSB_DATABUF_FREE, bdmf_sysb_databuf_free_hook);
#endif
}
