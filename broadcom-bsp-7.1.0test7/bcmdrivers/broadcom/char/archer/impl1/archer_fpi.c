/*
  <:copyright-BRCM:2024:proprietary:standard

  Copyright (c) 2024 Broadcom 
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
* File Name  : archer_fpi.c
*
* Description: Archer Flow Provisioning Interface (FPI)
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>

#include "sysport_rsb.h"
#include "sysport_classifier.h"
#include "sysport_driver.h"
#include "archer.h"
#include "archer_driver.h"
#include "archer_host.h"
#include "crossbow_fpi.h"
#include "archer_fpi.h"

#include "fpi.h"
#include "fpi_hw.h"
#include <net/xfrm.h>
#include "bcmspumsg.h"

/**********************************************************************************
 *
 * Helper Functions
 *
 **********************************************************************************/

int archer_fpi_build(void)
{
#if IS_ENABLED(CONFIG_BCM_FPI)
    return 1;
#else
    return 0;
#endif
}

#if IS_ENABLED(CONFIG_BCM_FPI)

/**********************************************************************************
 *
 * FPI Driver Interface
 *
 **********************************************************************************/

/*
 * Setting system FPI mode
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_set_mode(fpi_mode_t fpi_mode)
{
    archer_mode_t archer_mode;

    switch(fpi_mode)
    {
        case fpi_mode_l2:
            archer_mode = ARCHER_MODE_L2_L3;
            break;

        case fpi_mode_l3l4:
            archer_mode = ARCHER_MODE_L3;
            break;

        default:
            __logError("Invalid FPI Mode %u\n", fpi_mode);
            return -EINVAL;
    }

    return archer_host_mode_set(archer_mode);
}

/*
 * Getting system FPI mode
 * return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_get_mode(fpi_mode_t *fpi_mode_p)
{
    archer_mode_t archer_mode;

    archer_host_mode_get(&archer_mode);

    switch(archer_mode)
    {
        case ARCHER_MODE_L2_L3:
            *fpi_mode_p = fpi_mode_l2;
            break;

        case ARCHER_MODE_L3:
            *fpi_mode_p = fpi_mode_l3l4;
            break;

        default:
            __logError("Invalid Archer Mode %u\n", archer_mode);
            return -EINVAL;
    }

    return 0;
}

/*
 * Setting default priority 
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_set_default_priority(uint8_t prio)
{
    crossbow_fpi_default_priority_set(prio);

    return 0;
}

/*
 * Getting default priority
 * return:
 * 	0 if succeeds. otherwise, fails */
int archer_fpi_get_default_priority(uint8_t *default_priority_p)
{
    *default_priority_p = crossbow_fpi_default_priority_get();

    return 0;
}

/*
 * Getting FPI system statistics
 * return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_get_system_stat(fpi_global_stat_t *stat_p)
{
    crossbow_fpi_system_stat(stat_p);
    return 0;
}

/*
 * Adding flow.
 * Input:
 * 	blog_p: pointer to blog
 * Output:
 * 	handle_p: memory to store returned handle
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
static int archer_fpi_add_flow(Blog_t *blog_p, uint32_t *handle_p)
{
    return archer_activate(blog_p, handle_p, 0);
}

/*
 * Deleting flow.
 * Input:
 * 	handle: handle for the flow
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
static int archer_fpi_delete_flow(int handle)
{
    sysport_flow_key_t flow_key = { .u32 = handle };
    int ret;

    switch(flow_key.flow_type)
    {
        case SYSPORT_RSB_FLOW_TYPE_UCAST_L3:
            ret = archer_ucast_deactivate(flow_key);
            break;

        case SYSPORT_RSB_FLOW_TYPE_UCAST_L2:
            ret = archer_ucast_l2_deactivate(flow_key);
            break;

        default:
            __logError("Invalid Handle 0x%08x (Flow Type %u)\n",
                       flow_key.u32, flow_key.flow_type);
            ret = -1;
    }

    return ret ? -EINVAL : 0;
}

/*
 * Getting the statistics for flow
 * Input:
 * 	handle: handle for the flow
 * Output:
 * 	pkt_cnt_p: memory to store 32-bit packet counter
 * 	byte_cnt_p: memory to store 64-bit byte counter
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
static int archer_fpi_get_flow_stat(int handle, uint32_t *pkt_cnt_p,
                                    uint64_t *byte_cnt_p)
{
    int ret;

    ret = archer_refresh(handle, pkt_cnt_p, byte_cnt_p);

    return ret ? -EINVAL : 0;
}

/*
 * Adding the AP MAC address
 * Input:
 * 	mac_addr_p: pointer to 6-byte array for MAC address
 * Output:
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
static int archer_fpi_add_ap_mac(uint8_t *mac_addr_p)
{
    ARCHER_HOST_ERROR_t ret;

    ret = archer_host_fpi_mac_addr_add((BlogEthAddr_t *)mac_addr_p);

    return (ret != ARCHER_HOST_OK) ? -ENOSPC : 0;
}

/*
 * Deleting the AP MAC address
 * Input:
 * 	mac_addr_p: pointer to 6-byte array for MAC address
 * Output:
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
static int archer_fpi_delete_ap_mac(uint8_t *mac_addr_p)
{
    ARCHER_HOST_ERROR_t ret;

    ret = archer_host_fpi_mac_addr_delete((BlogEthAddr_t *)mac_addr_p);

    return (ret != ARCHER_HOST_OK) ? -EINVAL : 0;
}

/*
 * Setting GRE FPI mode
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_set_gre_mode(fpi_gre_mode_t mode)
{
    uint32_t enable;

    switch(mode)
    {
        case fpi_gre_mode_standard:
            enable = 0;
            break;

        case fpi_gre_mode_proprietary:
            enable = 1;
            break;

        default:
            __logError("Invalid GRE Mode: %u", mode);

            return -1;
    }

    crossbow_fpi_enet_over_gre_config(enable);

    return 0;
}

/*
 * Setting L2 lookup based on EtherType
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_set_l2lkp_on_etype(bool enable, uint16_t etype)
{
    crossbow_fpi_enet_tunnel_config(enable, etype);

    return 0;
}

/*
 * Setting enable HW lookup for FPI
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_set_lkp_enable(bool enable)
{
    bcm_print("Set Lookup Enable is not Supported\n");

    return 0;
}

/*
 * Adding IPsec tunnel
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_add_ipsec_tunnel(struct xfrm_state *x, uint32_t tun_id, uint8_t is_us, uint8_t ipv6_client)
{
    int rc = -1;
    bcmFun_t *spu_add_tunnel = bcmFun_get(BCM_FUN_ID_SPU_FPI_TUNNEL_CREATE);

    if(spu_add_tunnel)
    {
        struct spu_fpi_tunnel_args a = {};
        a.add.tun_id = tun_id;
        a.add.x = x;
        a.add.is_us = is_us;
        a.add.ipv6_client = ipv6_client;
        rc = spu_add_tunnel(&a);
    }
    return rc;
}

/*
 * Delete IPsec tunnel
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_del_ipsec_tunnel(uint32_t tun_id, uint8_t is_us, uint32_t esp_spi)
{
    int rc = -1;
    bcmFun_t *spu_del_tunnel = bcmFun_get(BCM_FUN_ID_SPU_FPI_TUNNEL_DELETE);

    if(spu_del_tunnel)
    {
        struct spu_fpi_tunnel_args a = {};
        a.del.tun_id = tun_id;
        a.del.is_us = is_us;
        a.del.esp_spi = esp_spi;
        rc = spu_del_tunnel(&a);
    }
    return rc;
}

/*
 * Remap IPsec tunnel
 * Return:
 * 	0 if succeeds. otherwise, fails */
static int archer_fpi_remap_ipsec_tunnel(uint32_t tun_id1, uint32_t esp_spi1,
                                  uint32_t tun_id2, uint32_t esp_spi2)
{
    int rc = -1;
    bcmFun_t *spu_remap_tunnel = bcmFun_get(BCM_FUN_ID_SPU_FPI_TUNNEL_REMAP);

    if(spu_remap_tunnel)
    {
        struct spu_fpi_tunnel_args a = {};
        a.remap.tun_id1 = tun_id1;
        a.remap.esp_spi1 = esp_spi1;
        a.remap.tun_id2 = tun_id2;
        a.remap.esp_spi2 = esp_spi2;
        rc = spu_remap_tunnel(&a);
    }
    return rc;
}

static int archer_fpi_ip_frag_enable(bool enable)
{
    crossbow_fpi_frag_reasm_enable_set(1, enable);
    return 0;
}

static int archer_fpi_ip_reasm_enable(bool enable)
{
    crossbow_fpi_frag_reasm_enable_set(0, enable);
    return 0;
}

static const fpi_hw_info_t fpi_hw_info = {
    .set_mode = archer_fpi_set_mode,
    .get_mode = archer_fpi_get_mode,
    .set_default_priority = archer_fpi_set_default_priority,
    .get_default_priority = archer_fpi_get_default_priority,
    .get_system_stat = archer_fpi_get_system_stat,
    .add_flow = archer_fpi_add_flow,
    .delete_flow = archer_fpi_delete_flow,
    .delete_flow_by_blog = NULL,
    .get_flow_stat = archer_fpi_get_flow_stat,
    .add_ap_mac = archer_fpi_add_ap_mac,
    .delete_ap_mac = archer_fpi_delete_ap_mac,
    .set_gre_mode = archer_fpi_set_gre_mode,
    .set_l2lkp_on_etype = archer_fpi_set_l2lkp_on_etype,
    .set_lkp_enable = archer_fpi_set_lkp_enable,
    .add_ipsec_tunnel = archer_fpi_add_ipsec_tunnel,
    .del_ipsec_tunnel = archer_fpi_del_ipsec_tunnel,
    .remap_ipsec_tunnel = archer_fpi_remap_ipsec_tunnel,
    .set_ip_frag_enable = archer_fpi_ip_frag_enable,
    .set_ip_reasm_enable = archer_fpi_ip_reasm_enable
};

#define ARCHER_FPI_MAX_QUEUE_THREADS    2 /* 1 thread per CM7 core */
typedef struct {
    int cm7_index;
    volatile unsigned long work_avail;
    wait_queue_head_t thread_wqh;
    struct task_struct *thread;

} archer_fpi_async_queue_thread_t;

static archer_fpi_async_queue_thread_t archer_fpi_queue_threads[ARCHER_FPI_MAX_QUEUE_THREADS];

static int archer_fpi_async_queue_thread(void *arg)
{
    archer_fpi_async_queue_thread_t *thread_p = (archer_fpi_async_queue_thread_t *)arg;
    int cm7_index = thread_p->cm7_index;

    while(1)
    {
        wait_event_interruptible(thread_p->thread_wqh, thread_p->work_avail | kthread_should_stop());

        clear_bit(0, &thread_p->work_avail);
        crossbow_fpi_async_queue_handle(cm7_index);
    }
    return 0;
}

void archer_fpi_reassembly_isr(int cm7_index)
{
    archer_fpi_async_queue_thread_t *thread_p = &archer_fpi_queue_threads[cm7_index];

    set_bit(0, &thread_p->work_avail);
    wake_up_interruptible(&thread_p->thread_wqh);
}

void archer_fpi_async_queue_thread_init(int cm7_index)
{
    char thread_name[16];
    archer_fpi_async_queue_thread_t *thread_p;

    if(cm7_index >= ARCHER_FPI_MAX_QUEUE_THREADS)
    {
        __logError("cm7 %d index exceeds thread data structure\n", cm7_index);
        return;
    }
    thread_p = &archer_fpi_queue_threads[cm7_index];
    thread_p->cm7_index = cm7_index;
    snprintf(thread_name, 16, "xbow_%d_aqueues", cm7_index);

    init_waitqueue_head(&thread_p->thread_wqh);
    thread_p->thread = kthread_create(archer_fpi_async_queue_thread,
                                      thread_p, thread_name);
    wake_up_process(thread_p->thread);
}

int archer_fpi_ip_frag_ip_hdr_offset_adjust(Blog_t *blog_p)
{
    return crossbow_fpi_ip_frag_ip_hdr_offset_adjust(blog_p);
}

/**********************************************************************************
 *
 * Initialization
 *
 **********************************************************************************/

int __init archer_fpi_construct(void)
{
    int ret;

    ret = crossbow_fpi_init();
    if(ret)
    {
        __logError("Could not crossbow_fpi_init\n");
    }

    if(ret == 0)
    {
        ret = fpi_register_hw(&fpi_hw_info);
        if(ret)
        {
            __logError("Could not fpi_register_hw\n");
        }
    }
    if(ret == 0)
    {
        bcm_print("Archer FPI Registered\n");
    }

    return ret;
}

void __exit archer_fpi_destruct(void)
{
    fpi_unregister_hw((fpi_hw_info_t *)&fpi_hw_info);
}

#endif /* CONFIG_BCM_FPI */
