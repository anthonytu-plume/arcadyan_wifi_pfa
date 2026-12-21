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
* File Name  : ptkrunner_host.c
*
* Description: Management of Host MAC Addresses
*
*******************************************************************************
*/
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#if defined(CONFIG_IPV6)
#include <net/ipv6.h>
#endif
#include "fcachehw.h"
#include <rdpa_api.h>
#include "pktrunner_proto.h"
#include "pktrunner_common.h"
#include "pktrunner_host_common.h"
#include "pktrunner_arch.h"

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/


extern bdmf_object_handle system_obj;
extern bdmf_object_handle ip_class;


/*******************************************************************************
 *
 * Local Functions
 *
 *******************************************************************************/

static int runner_ip_class_tcp_ack_prio_set(uint32_t enable)
{
    int rc;
    rdpa_system_init_cfg_t init_cfg = {};

    rc = rdpa_system_init_cfg_get(system_obj, &init_cfg);
    if (!rc)
        rc = rdpa_ip_class_tcp_ack_prio_set(ip_class, enable);

    return rc;
}

static int runner_ip_class_tos_mflows_set(uint32_t enable)
{
    return rdpa_ip_class_tos_mflows_set(ip_class, enable);
}

static int fhwPktRunnerAddHostMac(char *mac_p)
{
    __logDebug("%s:%d mac_p 0x%02x:%02x:%02x:%02x:%02x:%02x",
        __FUNCTION__, __LINE__,
        (int)(mac_p[0]), (int)(mac_p[1]), (int)(mac_p[2]),
        (int)(mac_p[3]), (int)(mac_p[4]), (int)(mac_p[5]));

    return pktrunner_system_add_host_mac(mac_p);
}

static int fhwPktRunnerDelHostMac(char *mac_p)
{
    __logDebug("%s:%d mac_p 0x%02x:%02x:%02x:%02x:%02x:%02x",
        __FUNCTION__, __LINE__,
        (int)(mac_p[0]), (int)(mac_p[1]), (int)(mac_p[2]),
        (int)(mac_p[3]), (int)(mac_p[4]), (int)(mac_p[5]));

    return pktrunner_system_delete_host_mac(mac_p);
}

int __init runnerHost_construct(void)
{
#if defined(CONFIG_BCM_CSO)
    pktrunner_host_common_construct();
#endif

    blog_tcp_ack_mflows_set_fn = (blog_tcp_ack_mflows_set_t)runner_ip_class_tcp_ack_prio_set;
    blog_tos_mflows_set_fn = (blog_tos_mflows_set_t)runner_ip_class_tos_mflows_set;
    runner_ip_class_tcp_ack_prio_set(blog_support_get_tcp_ack_mflows());
    runner_ip_class_tos_mflows_set(blog_support_get_tos_mflows());

    return 0;
}

void __exit runnerHost_destruct(void)
{
    blog_tcp_ack_mflows_set_fn = (blog_tcp_ack_mflows_set_t)NULL;
    blog_tos_mflows_set_fn = (blog_tos_mflows_set_t)NULL;

#if defined(CONFIG_BCM_CSO)
    pktrunner_host_common_destruct();
#endif
}

extern int fhwPktRunnerActivate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in);
extern int fhwPktRunnerDeactivate(uint32_t pktrunner_key, uint32_t *pktsCnt_p,
                           uint64_t *octetsCnt_p, struct blog_t *blog_p);
extern int runner_refresh_flow(uint32_t pktrunner_key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p);
extern int runnerRefreshPathStat(uint8_t pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p);
extern int runnerResetStats(uint32_t pktrunner_key);
extern uint32_t runner_update_flow(BlogUpdate_t update, uint32_t pktRunner_key, Blog_t *blog_p);
extern int max_num_of_mcast_flows;

/* This function is invoked when all entries pertaining to a entIx in runner need to be cleared */
static int runner_clear(uint32_t pktrunner_key)
{
    return 0;
}

static int fhwPktRunnerDeactivate_wrapper(uint32_t parm1, unsigned long parm2, 
        unsigned long parm3, unsigned long parm4)
{
    return fhwPktRunnerDeactivate(parm1, (uint32_t *)parm2, (uint64_t*)parm3, (struct blog_t *)parm4);
}

static int runner_update_flow_wrapper( uint32_t parm1, unsigned long parm2, 
        unsigned long parm3)
{
    return runner_update_flow((BlogUpdate_t)parm1, (uint32_t)parm2, (Blog_t *)parm3);
}

static int runner_refresh_flow_wrapper( uint32_t parm1, unsigned long parm2, 
        unsigned long parm3)
{
    return runner_refresh_flow(parm1, (uint32_t *)parm2, (uint64_t *)parm3);
}

static int runnerRefreshPathStat_wrapper( uint32_t parm1, unsigned long parm2, 
        unsigned long parm3)
{
    return runnerRefreshPathStat((uint8_t)parm1, (uint32_t*)parm2, (uint64_t *)parm3);
}

void pktrunner_bind(int enable)
{
    FhwBindHwHooks_t no_hw_hooks = {};
    FhwBindHwHooks_t hw_hooks_flow = {};

    /* Initialize FLOW --- START */
    hw_hooks_flow.activate_fn = (HOOKP232)fhwPktRunnerActivate;
    hw_hooks_flow.deactivate_fn = (HOOK4PARM)fhwPktRunnerDeactivate_wrapper;
    hw_hooks_flow.update_fn = (HOOK3PARM)runner_update_flow_wrapper;
    hw_hooks_flow.refresh_fn = (HOOK3PARM)runner_refresh_flow_wrapper;
    hw_hooks_flow.refresh_pathstat_fn = (HOOK3PARM)runnerRefreshPathStat_wrapper;
    hw_hooks_flow.add_host_mac_fn = (HOOKP)fhwPktRunnerAddHostMac;
    hw_hooks_flow.del_host_mac_fn = (HOOKP)fhwPktRunnerDelHostMac;
    hw_hooks_flow.reset_stats_fn =(HOOK32)runnerResetStats;

    /* Lookup Key Optional Fields */
    hw_hooks_flow.key_opt_fields[BLOG_FLOW_TYPE_IPV4_UCAST].pbit = get_pbit_key_mode_enabled();
    hw_hooks_flow.key_opt_fields[BLOG_FLOW_TYPE_IPV6_UCAST].pbit = get_pbit_key_mode_enabled();

    hw_hooks_flow.cap = (1<<HW_CAP_IPV4_UCAST) | (1<<HW_CAP_IPV6_UCAST) | (1<<HW_CAP_IPV6_TUNNEL) |
        (1<<HW_CAP_L2_UCAST);
    hw_hooks_flow.cap |= (1<<HW_CAP_IPV4_MCAST) | (1<<HW_CAP_IPV6_MCAST);

    hw_hooks_flow.clear_fn = (HOOK32)runner_clear;
    hw_hooks_flow.max_ent = PKTRUNNER_MAX_FLOWS + max_num_of_mcast_flows;
    /* Number of HW_pathstat needs to match with HWACC counter group assignment */
    hw_hooks_flow.max_hw_pathstat = RDPA_IP_CLASS_MAX_PATHS;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    hw_hooks_flow.cap |= (1<<HW_CAP_UNKNOWN_UCAST_L2);
    hw_hooks_flow.cap |= (1<<HW_CAP_UNKNOWN_UCAST_L3);
#endif

    /* Block flow-cache from packet processing and try to push the flows */
    blog_lock();

    fhw_bind_hw(FHW_PRIO_0, enable ? &hw_hooks_flow : &no_hw_hooks);
    PKTRUNNER_STATE(PKTRUNNER_ACCEL_FLOW).status = enable;


    blog_unlock();

    __logNotice("%s runner binding to Flow Cache", enable ? "Enabled" :
        "Disabled");
}