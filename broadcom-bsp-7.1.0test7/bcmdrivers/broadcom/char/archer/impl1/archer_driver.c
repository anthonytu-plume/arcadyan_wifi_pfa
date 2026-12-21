/*
  <:copyright-BRCM:2017:proprietary:standard

  Copyright (c) 2017 Broadcom 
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
* File Name  : archer_driver.c
*
* Description: Main archer driver implementation
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/bcm_log.h>
#include <linux/kthread.h>
#include <linux/vmalloc.h>
#include <linux/nbuff.h>
#include <linux/blog.h>
#include <linux/bcm_skb_defines.h>
#include <net/ipv6.h>
#include "shared_utils.h"
#include "bcm_ubus4.h"
#if defined(CONFIG_BCM_FHW)
#include "fcachehw.h"
#endif

#include "sysport_rsb.h"
#include "sysport_classifier.h"
#include "sysport_driver.h"

#include "archer.h"
#include "archer_driver.h"
#include "archer_host.h"
#include "archer_thread.h"
#include "archer_socket.h"
#include "archer_wlan.h"
#include "archer_gdx.h"
#if defined(CONFIG_BCM_DHD_CROSSBOW)
#include "crossbow_dhd.h"
#else
#include "archer_dhd.h"
#endif
#include "archer_dpi.h"
#include "bcm_archer_dpi.h"
#include "archer_score.h"

#if IS_ENABLED(CONFIG_BCM_FPI)
#include "archer_fpi.h"
#endif

#include "archer_xtmrt.h"
#include "board.h"

#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
#include "crossbow_driver.h"
#endif

#if IS_ENABLED(CONFIG_BCM_MPM)
#include "mpm.h"
#endif

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#include "crossbow_wlan.h"
#include "crossbow_socket.h"
#include "crossbow_spdsvc.h"
#endif

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD) || defined(CC_CROSSBOW_DoAoX)
#define CC_CROSSBOW_ARCHER_THREAD
#endif

#define COPY_TO_USER(a, b, c) do { if(copy_to_user(a, b, c)){ printk("%s:%d: copy_to_user failed", __FUNCTION__, __LINE__ ); return -EFAULT; } } while(0)
#define COPY_FROM_USER(a, b, c) do { if(copy_from_user(a, b, c)){ printk("%s:%d: copy_from_user failed", __FUNCTION__, __LINE__ ); return -EFAULT; } } while(0)

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/

#define CC_ARCHER_AFFINITY_CHECK

#define ARCHER_DRIVER_SYSPORT_TM_PHY_2_5G_MBS  150000
#define ARCHER_DRIVER_SYSPORT_TM_PHY_1G_MBS    35000
#define ARCHER_DRIVER_DPI_MBS                  2000

#undef ARCHER_DECL
#define ARCHER_DECL(x) #x,

static const char *archer_ioctl_cmd_name[] =
{
    ARCHER_DECL(ARCHER_IOC_STATUS)
    ARCHER_DECL(ARCHER_IOC_DEBUG)
    ARCHER_DECL(ARCHER_IOC_FLOWS)
    ARCHER_DECL(ARCHER_IOC_UCAST_L3)
    ARCHER_DECL(ARCHER_IOC_UCAST_L2)
    ARCHER_DECL(ARCHER_IOC_MCAST)
    ARCHER_DECL(ARCHER_IOC_HOST)
    ARCHER_DECL(ARCHER_IOC_MODE)
    ARCHER_DECL(ARCHER_IOC_STATS)
    ARCHER_DECL(ARCHER_IOC_SYSPORT)
    ARCHER_DECL(ARCHER_IOC_MPDCFG)
    ARCHER_DECL(ARCHER_IOC_WOL)
    ARCHER_DECL(ARCHER_IOC_DPI)
    ARCHER_DECL(ARCHER_IOC_SYSPORT_TM)
    ARCHER_DECL(ARCHER_IOC_SYSPORT_HW_TM)
    ARCHER_DECL(ARCHER_IOC_SYSPORT_CRL)
    ARCHER_DECL(ARCHER_IOC_ENETDROPALG_SET)
    ARCHER_DECL(ARCHER_IOC_ENETDROPALG_GET)
    ARCHER_DECL(ARCHER_IOC_ENETTXQSIZE_GET)
    ARCHER_DECL(ARCHER_IOC_XTMDROPALG_SET)
    ARCHER_DECL(ARCHER_IOC_XTMDROPALG_GET)
    ARCHER_DECL(ARCHER_IOC_XTMTXQSIZE_GET)
    ARCHER_DECL(ARCHER_IOC_ENETTXQSTATS_GET)
    ARCHER_DECL(ARCHER_IOC_XTMTXQSTATS_GET)
    ARCHER_DECL(ARCHER_IOC_WLFLCTLCFG_SET)
    ARCHER_DECL(ARCHER_IOC_WLFLCTLCFG_GET)
    ARCHER_DECL(ARCHER_IOC_PKTFWD_SPC_SET)
    ARCHER_DECL(ARCHER_IOC_PKTFWD_SPC_GET)
    ARCHER_DECL(ARCHER_IOC_SOCKET_BUDGET_GET)
    ARCHER_DECL(ARCHER_IOC_SOCKET_BUDGET_SET)
    ARCHER_DECL(ARCHER_IOC_SOCKET_RXQ_CFG_GET)
    ARCHER_DECL(ARCHER_IOC_SOCKET_RXQ_CFG_SET)
    ARCHER_DECL(ARCHER_IOC_NOTIFY_SETPORTSHAPER)
    ARCHER_DECL(ARCHER_IOC_QMON)
    ARCHER_DECL(ARCHER_IOC_MAX)
};

#if defined(CC_CROSSBOW_ARCHER_THREAD)
typedef int (*archer_thread_fn)(void *arg);

typedef struct {
    int work_avail;
    wait_queue_head_t rx_thread_wqh;
    struct task_struct *rx_thread;
} archer_thread_t;
#endif

typedef struct {
    archer_gpl_intr_t intr[ARCHER_GPL_INTR_MAX];
    int count;
} archer_driver_intr_t;

typedef struct {
    int status;              /* status: Enable=1 or Disable=0     */
    int activates;           /* number of activates (downcalls)   */
    int activate_overflows;  /* number of activate overflows      */
    int activate_failures;   /* number of activate failures       */
    int deactivates;         /* number of deactivates (downcalls) */
    int deactivate_failures; /* number of deactivate failures     */
    int stats_failures;      /* number of statistics failures     */
    int flushes;             /* number of clear (upcalls)         */
    int active;
    archer_driver_intr_t intr;
} archer_driver_t;

static archer_driver_t archer_driver_g;   /* Protocol layer global context */

#if defined(CC_CROSSBOW_ARCHER_THREAD)
static archer_thread_t archer_thread_us_g;
#endif
const int archer_cpu_affinity_g = CONFIG_BCM_ARCHER_CPU_AFFINITY;

const int archer_packet_length_max_g = BCM_MAX_PKT_LEN;

const int archer_packet_headroom_offset_g = BCM_PKT_HEADROOM_OFFSET;

const int archer_packet_headroom_g = BCM_PKT_HEADROOM;

const int archer_skb_tailroom_g = BCM_SKB_TAILROOM;

const int archer_skb_sharedinfo_g = BCM_SKB_SHAREDINFO;

const int archer_enet_max_mtu_g = ENET_MAX_MTU_SIZE;

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
int archer_crossbow_cspu_enable = 1;
#else
int archer_crossbow_cspu_enable = 0;
#endif
#endif

int iudma_driver_host_bind(archer_host_hooks_t *hooks_p);
void crossbow_dhd_stats(int flow_ring_dump);

/*****************************************************************************
 *
 * Flow Management API
 *
 *****************************************************************************/

#if defined(CONFIG_BLOG)

/*
 *------------------------------------------------------------------------------
 * Function   : archer_prepend_data
 * Description: This function sets the data in prepend buffer based on blog.
 * Parameters :
 *  prepend_p: pointer to a prepend object
 * Returns    : 0 : success, non-0 : failure
 *------------------------------------------------------------------------------
 */
static int archer_prepend_data(BCM_HwAccelPrepend_t *prepend_p)
{
    Blog_t *blog_p = (Blog_t*)(prepend_p->blog_p);
    if (!blog_p)
    {
        __logDebug("\nErr: blog_p not set for archer_prepend_data(void *BCM_HwAccelPrepend_p %p) \n", prepend_p);
        return -1;
    }

    if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        bcmFun_t *gdx_prepend_fill_buf_fn = bcmFun_get(BCM_FUN_ID_PREPEND_FILL_BUF);

        if (gdx_prepend_fill_buf_fn != NULL)
        {
            GDX_prepend_fill_args_t args;
            args.blog_p = blog_p;
            {
                args.prepend_data = prepend_p->data;
                args.max_prep_size = BCM_HW_ACCEL_PREPEND_SIZE_MAX;
            }
            prepend_p->size = gdx_prepend_fill_buf_fn(&args);

            if (prepend_p->size == (unsigned int)-1)
            {
                __logDebug("\nblog_prepend_fill_buf error\n");
                return -1;
            }
        }
        else
        {
            __logError("%s prepend fn NULL\n", __func__);
            return -1;
        }
    }

    return 0;
}

/*******************************************************************************
 *
 * User API
 *
 *******************************************************************************/

/*
 *------------------------------------------------------------------------------
 * Function   : archer_activate
 * Description: This function is invoked when an Archer flow needs to be
 *              activated.
 * Parameters :
 *  blog_p: pointer to a blog object (for multicast only)
 *  flow_index_p: pointer to a uint32_t to return the index for new entry
 * Returns    : fhw_tuple: 32bit index to refer to a flow in HW
 *------------------------------------------------------------------------------
 */
int archer_activate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in)
{
    BCM_HwAccelPrepend_t prepend = {.blog_p = blog_p, .size = 0};
    sysport_flow_key_t flow_key;
    int ret;

    BCM_ASSERT(blog_p != BLOG_NULL);
    BCM_ASSERT(flow_index_p != NULL);

#if defined(CONFIG_BCM_FHW)
    *flow_index_p = FHW_TUPLE_INVALID;
#else
    *flow_index_p = BLOG_FLOW_HW_INVALID;
#endif

    __debug("\n::: archer_activate :::\n\n");
    __dump_blog(blog_p);

    archer_prepend_data(&prepend);

    if(prepend.size > CMDLIST_PREPEND_SIZE_MAX)
    {
        __logInfo("Invalid prepend data size, aborting flow creation: size %d", prepend.size);

        ret = SYSPORT_CLASSIFIER_ERROR_INVALID;

        goto abort_activate;
    }

    if(BLOG_L2_FLOW(blog_p))
    {
        ret = archer_ucast_l2_activate(blog_p, &flow_key, &prepend);
        if(ret)
        {
            __logInfo("Could not archer_ucast_l2_activate");

            goto abort_activate;
        }
    }
    else
    {
        if(blog_p->rx.multicast)
        {
            ret = archer_mcast_activate(blog_p, &flow_key);
            if(ret)
            {
                __logInfo("Could not archer_mcast_activate");

                goto abort_activate;
            }
        }
        else
        {
            ret = archer_ucast_activate(blog_p, &flow_key, &prepend);
            if(ret)
            {
                __logInfo("Could not archer_ucast_activate");

                goto abort_activate;
            }
        }
    }

    archer_driver_g.activates++;
    archer_driver_g.active++;

    __debug("::: %s: flow_key <0x%08x>, cumm_activates <%u> :::\n\n",
            sysport_rsb_flow_type_name[flow_key.flow_type],
            flow_key.u32, archer_driver_g.activates);

    *flow_index_p = flow_key.u32;

    return ret;

abort_activate:

    if(SYSPORT_CLASSIFIER_ERROR_OVERFLOW(ret))
    {
        archer_driver_g.activate_overflows++;

        __logInfo("cumm_activate_overflows<%u>", archer_driver_g.activate_overflows);

        /* dedicated error code for hash collision */
        if (ret == SYSPORT_CLASSIFIER_ERROR_FLOW_FULL)
            ret = -EKEYREJECTED;
        else
            ret = -ENOSPC;
    }
    else
    {
        archer_driver_g.activate_failures++;

        __logInfo("cumm_activate_failures<%u>", archer_driver_g.activate_failures);
        ret = -EINVAL;
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_refresh
 * Description: This function is invoked to collect flow statistics
 * Parameters :
 *  fhw_tuple : 32bit index to refer to an Archer flow
 * Returns    : Total hits and octets on this connection.
 *------------------------------------------------------------------------------
 */
int archer_refresh(uint32_t fhw_tuple, uint32_t *packets_p, uint64_t *octets_p)
{
    sysport_classifier_flow_stats_t stats;
    int ret;

    ret = sysport_classifier_flow_stats_get((sysport_flow_key_t)fhw_tuple, &stats);
    if(ret)
    {
        __logNotice("Could not get stats for fhw_tuple <0x%08x>", fhw_tuple);

        archer_driver_g.stats_failures++;
    }
    else
    {
        *packets_p = stats.packets;
        *octets_p = stats.bytes;
    }

    return ret;
}

#if defined(CONFIG_BCM_FHW)

/*
 *------------------------------------------------------------------------------
 * Function   : archer_reset_stats
 * Description: This function is invoked to reset stats for a flow
 * Parameters :
 *  fhw_tuple: 32bit index to refer to an Archer flow
 * Returns    : 0 on success.
 *------------------------------------------------------------------------------
 */
static int archer_reset_stats(uint32_t fhw_tuple)
{
    int ret;

    ret = sysport_classifier_flow_stats_reset((sysport_flow_key_t)fhw_tuple);
    if(ret)
    {
        __logError("Could not reset get stats for fhw_tuple <0x%08x>", fhw_tuple);
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_deactivate
 * Description: This function is invoked when an Archer flow needs to be
 *              deactivated.
 * Parameters :
 *  fhw_tuple: 32bit index to refer to a flow in HW
 *  blog_p: pointer to a blog object (for multicast only)
 * Returns    : Remaining number of active ports (for multicast only)
 *------------------------------------------------------------------------------
 */
static int archer_deactivate(uint32_t fhw_tuple, uint32_t *packets_p,
                             uint64_t *octets_p, struct blog_t *blog_p)
{
    sysport_flow_key_t flow_key;
    int ret;

    __debug("\n::: archer_deactivate :::\n\n");
    __dump_blog(blog_p);

    flow_key.u32 = fhw_tuple;

    /* Fetch last hit count */
    ret = archer_refresh(fhw_tuple, packets_p, octets_p);
    if(ret)
    {
        __logNotice("Could not archer_refresh");
    }

    if(BLOG_L2_FLOW(blog_p))
    {
        ret = archer_ucast_l2_deactivate(flow_key);
        if(ret)
        {
            goto abort_deactivate;
        }
    }
    else
    {
        if(blog_p->rx.multicast)
        {
            ret = archer_mcast_deactivate(flow_key);
            if(ret < 0)
            {
                goto abort_deactivate;
            }
        }
        else
        {
            ret = archer_ucast_deactivate(flow_key);
            if(ret)
            {
                goto abort_deactivate;
            }
        }
    }

    archer_driver_g.deactivates++;
    archer_driver_g.active--;

    __logDebug("::: %s: flow_key <0x%08x>, hits<%u>, bytes<%u>, cumm_deactivates<%u> :::\n",
               sysport_rsb_flow_type_name[flow_key.flow_type],
               flow_key.u32, *packets_p, *octets_p, archer_driver_g.deactivates);

    return ret;

abort_deactivate:
    archer_driver_g.deactivate_failures++;

    return ret;
}

static int archer_update_bitmap(sysport_flow_key_t flow_key, Blog_t *blog_p)
{
    uint32_t client_bitmap_p[SYSPORT_FLOW_MCAST_BITMAP_SIZE_32];
    int ret = blog_copy_mcast_client_bitmap(blog_p->group_bitmap_idx, 
                                            client_bitmap_p, sizeof(client_bitmap_p)/4);

    if(!ret)
    {
        ret = sysport_classifier_flow_bitmap_set(flow_key, client_bitmap_p);
    }

    return ret;
}

static int archer_update(BlogUpdate_t update, uint32_t fhw_tuple, Blog_t *blog_p)
{
    sysport_flow_key_t flow_key;
    int ret = SYSPORT_CLASSIFIER_ERROR_INVALID;

    __debug("\n::: archer_update :::\n\n");
    __debug("update %u, flow_key 0x%x\n", update, fhw_tuple);

    flow_key.u32 = fhw_tuple;

    switch(update)
    {
        case BLOG_UPDATE_DPI_QUEUE:
            ret = sysport_classifier_flow_dpi_queue_set(flow_key, blog_p->dpi_queue);
            break;

        case BLOG_UPDATE_BITMAP:
            ret = archer_update_bitmap(flow_key, blog_p);
            break;

        case BLOG_UPDATE_FWD_AND_TRAP:
            ret = sysport_classifier_flow_fwd_trap_set(flow_key, blog_p->fwd_and_trap);
            break;

        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
            ret = archer_update_bitmap(flow_key, blog_p);
            if(!ret)
            {
                ret = sysport_classifier_flow_fwd_trap_set(flow_key, blog_p->fwd_and_trap);
            }
            break;

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
        // TODO for non-crossbow Archer
        case BLOG_UPDATE_SCOREINFO:
            __debug("BLOG_UPDATE_SCOREINFO: flow_key 0x%08x "
                    "score_key = 0x%04x, dcp_bitmask 0x%02x\n", 
                    flow_key.u32, blog_p->score_info.score_key.key,
                    blog_p->score_info.score_dcp_bitmask);

            ret = sysport_classifier_flow_telemetry_set(flow_key,
                                                        blog_p->score_info.score_key.key,
                                                        blog_p->score_info.score_dcp_bitmask);
            break;
#endif

        default:
            __logError("Invalid BLOG Update: <%d>", update);
    }

    return ret;
}

/******************************************************************
 *
 * Flow Cache Binding
 *
 *****************************************************************/

/*
 *------------------------------------------------------------------------------
 * Function   : archer_clear
 * Description: This function is invoked when all entries pertaining to
 *              a tuple in Archer need to be cleared.
 * Parameters :
 *  tuple: FHW Engine instance and match index
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static int archer_clear(uint32_t fhw_tuple)
{
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_get_prepend
 * Description: This function is invoked to retrieve prepend data
 * Parameters :
 *  blog_p: pointer to a blog object
 *  prepend_p: return pointer to hold prepend data structure
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static int archer_get_prepend(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p)
{
    __debug("\n::: archer_get_prepend :::\n\n");
    __debug("blog_p %p, Prepend_p %p\n", blog_p, prepend_p);

    prepend_p->blog_p = blog_p;
    return archer_prepend_data(prepend_p);
}

#endif /* CONFIG_BCM_FHW */

#endif /* CONFIG_BLOG */

/*
 *------------------------------------------------------------------------------
 * Function   : archer_fc_bind
 * Description: Binds the Archer driver functions to the Flow Cache hooks.
 *------------------------------------------------------------------------------
 */
static void archer_fc_bind(void)
{
#if defined(CONFIG_BCM_FHW)
    if(!archer_driver_g.status)
    {
        FhwHwAccPrio_t prioIx = FHW_PRIO_0;
        FhwBindHwHooks_t hwHooks = {};
        /* Initialize HW Hooks - Start */
        hwHooks.activate_fn = (HOOKP232)archer_activate;
        hwHooks.deactivate_fn = (HOOK4PARM)(void*)archer_deactivate;
        hwHooks.update_fn = (HOOK3PARM)(void*)archer_update;
        hwHooks.refresh_fn = (HOOK3PARM)(void*)archer_refresh;
        hwHooks.add_host_mac_fn = (HOOKP)archer_add_host_mac;
        hwHooks.del_host_mac_fn = (HOOKP)archer_del_host_mac;
        hwHooks.refresh_pathstat_fn = (HOOK3PARM)(void*)sysport_classifier_pathstat_get;
        hwHooks.reset_stats_fn =(HOOK32) archer_reset_stats;
        hwHooks.cap = ( (1<<HW_CAP_IPV4_UCAST) | (1<<HW_CAP_L2_UCAST) |
                        (1<<HW_CAP_IPV4_MCAST) | (1<<HW_CAP_PATH_STATS) );
        hwHooks.cap |= (1<<HW_CAP_IPV6_UCAST) | (1<<HW_CAP_IPV6_TUNNEL) | (1<<HW_CAP_IPV6_MCAST);
        hwHooks.max_ent = SYSPORT_FLOW_MAX;
        hwHooks.max_hw_pathstat = SYSPORT_CLASSIFIER_PATHSTAT_MAX;
        /* Bind to fc HW layer for learning connection configurations dynamically */
        hwHooks.clear_fn = (HOOK32)archer_clear;
        hwHooks.get_prepend_fn = (HOOKP2)archer_get_prepend;
    
        /* Lookup Key Optional Fields */
        hwHooks.key_opt_fields[BLOG_FLOW_TYPE_IPV4_UCAST].pbit = 0;
        hwHooks.key_opt_fields[BLOG_FLOW_TYPE_IPV6_UCAST].pbit = 0;

#if defined(CC_CROSSBOW_SOCKET_CSO)
        hwHooks.cap |= (1<<HW_CAP_FWD_FLOW_CSO);
#endif
        /* Initialize HW Hooks - End */

        /* Block flow-cache from packet processing and try to push the flows */
        blog_lock();

        fhw_bind_hw(prioIx, &hwHooks);

        archer_driver_g.status = 1;

        blog_unlock();

        bcm_print("Enabled Archer binding to Flow Cache\n");
    }
    else
    {
        bcm_print("Already Enabled\n");
    }
#else
    bcm_print("Flow Cache is not built\n");
#endif
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_fc_unbind
 * Description: Clears all active Flow Cache associations with Archer.
 *              Unbind flow cache hooks.
 *------------------------------------------------------------------------------
 */
static void archer_fc_unbind(void)
{
#if defined(CONFIG_BCM_FHW)
    if(archer_driver_g.status)
    {
        FhwBindHwHooks_t hwHooks = {};
        FhwHwAccPrio_t prioIx = FHW_PRIO_0;

        /* Block flow-cache from packet processing and try to push the flows */
        blog_lock(); 

        /* Clear system wide active FlowCache associations, and disable learning. */

        sysport_classifier_flow_delete_all();

        fhw_bind_hw(prioIx, &hwHooks);

        archer_driver_g.status = 0;

        blog_unlock();

        bcm_print("Disabled Archer binding to Flow Cache\n");
    }
    else
    {
        bcm_print("Already Disabled\n");
    }
#else
    bcm_print("Flow Cache is not built\n");
#endif
}

/*
 *------------------------------------------------------------------------------
 *  Helper Functions
 *------------------------------------------------------------------------------
 */
void *archer_mem_kzalloc(int size)
{
    return kzalloc(size, GFP_KERNEL);
}

void *archer_mem_kalloc(int size)
{
    return kmalloc(size, GFP_KERNEL);
}

void archer_mem_kfree(void *p)
{
    kfree(p);
}

void *archer_mem_valloc(int size)
{
    return vmalloc(size);
}

void archer_mem_vfree(void *p)
{
    vfree(p);
}

long archer_driver_get_time_ns(void)
{
    struct timespec64 ts;

    ktime_get_real_ts64(&ts);

    return ts.tv_nsec;
}

void archer_driver_nbuff_params(pNBuff_t pNBuff, uint8_t **data_p,
                                uint32_t *length_p, uint8_t *drop_eligible_p)
{
    uint32_t priority;

    nbuff_get_params(pNBuff, data_p, length_p, &priority);

    *drop_eligible_p = nbuff_bcmmark_get_drop_eligibility(pNBuff);
}

void archer_driver_nbuff_params_ext(pNBuff_t pNBuff, uint8_t **data_p,
                                    uint32_t *length_p, uint8_t *drop_eligible_p,
                                    uint8_t **data_buffer_p)
{
    if(IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        *data_p = skb->data;
        *length_p = skb->len;

        *data_buffer_p = skb->head;
    }
    else
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

        *data_p = fkb->data;
        *length_p = fkb->len;

        *data_buffer_p = archer_driver_fkb_data_buffer(fkb);
    }

    *drop_eligible_p = nbuff_bcmmark_get_drop_eligibility(pNBuff);
}

uint8_t *archer_driver_nbuff_data_buffer(pNBuff_t pNBuff)
{
    if(IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        return skb->head;
    }
    else
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

        return archer_driver_fkb_data_buffer(fkb);
    }
}

void archer_driver_nbuff_adjust(pNBuff_t pNBuff, int new_length, int new_offset)
{
    if(IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);
        int old_offset = (int)(uintptr_t)(skb->data - skb->head);
        int delta_offset = new_offset - old_offset;

//        bcm_print("new_offset %d, old_offset %d, delta_offset %d, new_length %d, old_length %d\n", new_offset, old_offset, delta_offset, new_length, skb->len);

        if(delta_offset)
        {
            if(delta_offset < 0)
            {
                skb_push(skb, abs(delta_offset));
            }
            else // delta_offset > 0
            {
                skb_pull(skb, delta_offset);
            }
        }

        if (skb->len != new_length)
        {
            if(skb->len > new_length)
            {
                __skb_trim(skb, new_length);
            }
            else // skb->len < new_length
            {
                __skb_grow(skb, new_length);
            }
        }
    }
    else
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);
        int old_offset = (int)(uintptr_t)(fkb->data - archer_driver_fkb_data_buffer(fkb));
        int delta_offset = new_offset - old_offset;

//        bcm_print("new_offset %d, old_offset %d, delta_offset %d, new_length %d, old_length %d\n", new_offset, old_offset, delta_offset, new_length, fkb->len);

        fkb->data += delta_offset;

        fkb->len = new_length;
    }
}

void *archer_driver_skb_params(void *buf_p, uint8_t **data_p,
                               uint32_t *length_p, void **fkbInSkb_p)
{
    struct sk_buff *skb_p = (struct sk_buff *)buf_p;

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
#if IS_ENABLED(CONFIG_BCM_SPC_RX)
    if (skb_p->is_spc)
    {
        skb_p = (struct sk_buff *)archer_wlan_spc_detransform(buf_p);
    }
#endif /* CONFIG_BCM_SPC_RX */
#endif /* !CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

    *data_p = skb_p->data;
    *length_p = skb_p->len;
    *fkbInSkb_p = &skb_p->fkbInSkb;

    return skb_p->prev;
}

/*
 * Packet buffer layout depends on CONFIG_BCM_WKB. Keep these conversions,
 * including the inline MPM allocation API, in this source-rebuilt file so
 * prebuilt Archer/Crossbow objects can be shared by WLAN and non-WLAN profiles.
 */
uint8_t *archer_driver_pstart_to_phead(void *pStart)
{
    return BCM_PSTART_TO_PHEAD(pStart);
}

void *archer_driver_pfkbuff_to_pstart(FkBuff_t *fkb)
{
    return BCM_PFKBUFF_TO_PSTART(fkb);
}

uint8_t *archer_driver_pfkbuff_to_pdata(FkBuff_t *fkb)
{
    return BCM_PFKBUFF_TO_PDATA(fkb);
}

#if IS_ENABLED(CONFIG_BCM_MPM)
FkBuff_t *archer_driver_mpm_alloc_fkb(unsigned int ring_index)
{
    return mpm_alloc_fkb(ring_index);
}
#endif

/* Return values match sysport_parser_first_header_t's ordinals (ETHERNET=0, IPV4=1, IPV6=2); avoids depending on sysport_parser_inline.h here. */
int archer_driver_skb_first_header(void *buf_p)
{
    struct sk_buff *skb_p = (struct sk_buff *)buf_p;

    if (skb_p->bcm_ext.gdx_encap == TYPE_IP)
    {
        return (skb_p->protocol == htons(BLOG_ETH_P_IPV6)) ? 2 /* IPV6 */ : 1 /* IPV4 */;
    }

    return 0; /* ETHERNET */
}

#if defined(CONFIG_BCM_ARCHER_MPM)
uint8_t *archer_driver_mpm_data_buffer_get(pNBuff_t pNBuff);

uint8_t *archer_driver_mpm_data_buffer_get(pNBuff_t pNBuff)
{
    // FIXME: Detect when Host Buffers can be free directly to MPM
#if 0
    if(IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        return (uint8_t *)BCM_PHEAD_TO_PSTART(skb->head);
    }
    else
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

        return (uint8_t *)BCM_PFKBUFF_TO_PSTART(fkb);
    }
#else
    return NULL;
#endif
}
#endif

#if defined(CONFIG_BLOG)
static int archer_driver_brcm_tag_info(Blog_t *blog_p, int *switch_port_p, int *switch_queue_p)
{
    *switch_queue_p = blog_bcmmark_get_q_prio(blog_p);

    return sysport_driver_logical_port_to_phys_port(blog_p->tx.info.channel,
                                                    switch_port_p);
}
#endif

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)

static int archer_driver_host_bind(void *arg_p)
{
    crossbow_enet_hooks_t *hooks_p = (crossbow_enet_hooks_t *)arg_p;

#if defined(CC_CROSSBOW_ARCHER_THREAD)
    hooks_p->archer_task_p = archer_thread_us_g.rx_thread;
#endif
    return crossbow_driver_enet_bind(hooks_p);
}

#else /* !CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

static int archer_driver_host_bind(void *arg_p)
{
    archer_host_hooks_t *hooks_p = (archer_host_hooks_t *)arg_p;
    int ret;

    switch(hooks_p->host_type)
    {
        case ARCHER_HOST_TYPE_ENET:
            ret = sysport_driver_host_bind(hooks_p);
            hooks_p->archer_task_p = archer_thread_us_g.rx_thread;
            break;

        default:
            __logError("Invalid host_type %d\n", hooks_p->host_type);
            ret = -1;
    }

    return ret;
}

#endif /* CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

int archer_driver_intr_config(int intf_index, int intc, irq_handler_t isr,
                              void *param, int cpu_id, archer_gpl_irq_type_t type,
                              int type_index)
{
    archer_gpl_intr_t *intr_p;

    if(archer_driver_g.intr.count >= ARCHER_GPL_INTR_MAX)
    {
        __logError("Too many interrupts (max %u)", ARCHER_GPL_INTR_MAX);

        return -1;
    }

    intr_p = &archer_driver_g.intr.intr[archer_driver_g.intr.count++];
    intr_p->intf_index = intf_index;
    intr_p->intc = intc;
    intr_p->isr = isr;
    intr_p->param = param;
    intr_p->cpu_id = cpu_id;
    intr_p->type = type;
    intr_p->type_index = type_index;

    return 0;
}

static int archer_driver_host_config(void *arg_p)
{
    archer_gpl_enet_config_t *config_p = arg_p;
    int intr;
    int ret;

    ret = sysport_driver_host_config(config_p->sysport_p);
#if defined(CC_SYSPORT_DRIVER_TM)
    if(!ret)
    {
        sysport_tm_enable(1);
    }
#endif

    for(intr=0; intr<ARCHER_GPL_INTR_MAX; ++intr)
    {
        config_p->intr[intr] = archer_driver_g.intr.intr[intr];
    }

    return ret;
}

#if defined(CONFIG_BLOG)
static int archer_driver_tcp_ack_mflows_set(int enable)
{
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    crossbow_parser_tcp_pure_ack_set(enable);
#else
    sysport_classifier_tcp_pure_ack_enable(enable);
#endif
    return 0;
}
#endif

#if defined(CC_SYSPORT_DRIVER_TM)
static int archer_driver_enet_phy_speed_set(void *arg_p)
{
    bcmSysport_PhySpeed_t *phy_speed = (bcmSysport_PhySpeed_t *)arg_p;
    int kbps = phy_speed->kbps - (phy_speed->kbps / 1000); // ~99.9%
    int mbs = (phy_speed->kbps > 1000000) ? ARCHER_DRIVER_SYSPORT_TM_PHY_2_5G_MBS :
        ARCHER_DRIVER_SYSPORT_TM_PHY_1G_MBS;
    unsigned int logical_port;
    int ret;

    ret = sysport_driver_dev_to_logical_port(phy_speed->dev, &logical_port);
    if(ret)
    {
        __logError("Could not sysport_driver_dev_to_logical_port");

        return ret;
    }

    if(!sysport_tm_phy_set(logical_port, kbps, mbs))
    {
        bcm_print("%s: sysport_tm port shaper set to %d kbps, %d mbs (phy speed %d kbps)\n",
                  phy_speed->dev->name, kbps, mbs, phy_speed->kbps);
    }

    return 0;
}

void archer_driver_enet_tm_enable(int enable)
{
    bcmFun_t *enet_tm_enable_set = bcmFun_get(BCM_FUN_ID_ENET_TM_EN_SET);

    if(enet_tm_enable_set)
    {
        enet_tm_enable_set(&enable);
    }
}
#endif /* CC_SYSPORT_DRIVER_TM */

int archer_driver_chip_id_get(void)
{
    return UtilGetChipId(); // eg: 0x63178
}

int archer_driver_chip_revision_get(void)
{
    return UtilGetChipRev(); // eg: 0xA0
}

#if !IS_ENABLED(CONFIG_BCM_DHD_ARCHER)
int archer_dhd_tx_packet(uint32_t radio_idx, FkBuff_t *fkb_p)
{
    __logError("DHD is disabled, drop packet");

    return 0;
}
#endif

#if !defined(CONFIG_BCM_DHD_CROSSBOW)
int crossbow_dhd_tx_offload_is_enabled(uint32_t radio_idx);
int crossbow_dhd_rx_offload_is_enabled(uint32_t radio_idx);
void crossbow_dhd_register_read_isr(int cm7_index);
void crossbow_dhd_tx_complete_isr(int cm7_index, uint32_t radio_idx);

void crossbow_dhd_stats(int flow_ring_dump)
{
}

int crossbow_dhd_rx_offload_is_enabled(uint32_t radio_idx)
{
    return 0;
}

int crossbow_dhd_tx_offload_is_enabled(uint32_t radio_idx)
{
    return 0;
}

void crossbow_dhd_register_read_isr(int cm7_index)
{
    __logError("%s is not available\n", __FUNCTION__);
}

void crossbow_dhd_tx_complete_isr(int cm7_index, uint32_t radio_idx)
{
    __logError("%s is not available\n", __FUNCTION__);
}
#endif /* !CONFIG_BCM_DHD_CROSSBOW */

/*******************************************************************
 *
 * Archer Kernel Threads
 *
 *******************************************************************/

#if defined(CC_CROSSBOW_ARCHER_THREAD)

void *archer_thread_get(archer_thread_id_t thread_id)
{
    switch(thread_id)
    {
        case ARCHER_THREAD_ID_US:
            return &archer_thread_us_g;

        default:
            __logError("Invalid thread_id %u");
    }

    return NULL;
}

void archer_thread_wakeup(archer_task_t *task)
{
    archer_thread_t *thread_p = (archer_thread_t *)task->thread_p;

    if(!thread_p->work_avail)
    {
        thread_p->work_avail = 1;

        wake_up_interruptible(&thread_p->rx_thread_wqh);
    }
}

static void archer_thread_create(archer_thread_t *thread_p,
                                 archer_thread_fn thread_fn,
                                 char *thread_name)
{
    init_waitqueue_head(&thread_p->rx_thread_wqh);

    thread_p->rx_thread = kthread_create(thread_fn, thread_p, thread_name);

    wake_up_process(thread_p->rx_thread);
}

#if defined(CC_ARCHER_AFFINITY_CHECK)
static inline void archer_affinity_check(void)
{
    int cpu_id = smp_processor_id();

    if(unlikely(cpu_id != CONFIG_BCM_ARCHER_CPU_AFFINITY))
    {
        printk("\n\n******** Archer Thread migration: cpu_id %d != %d ********\n\n",
               cpu_id, CONFIG_BCM_ARCHER_CPU_AFFINITY);
        BUG();
    }
}
#else
#define archer_affinity_check()
#endif

static int archer_thread_handler(void *arg)
{
    archer_thread_t *thread_p = (archer_thread_t *)arg;

    bcm_print("Archer Thread Running\n");

    while(1)
    {
        wait_event_interruptible(thread_p->rx_thread_wqh,
                                 thread_p->work_avail);

        if(kthread_should_stop())
        {
            __logError("kthread_should_stop detected");

            break;
        }

        archer_affinity_check();

        if(archer_task_loop(&thread_p->work_avail))
        {
            /* We have exhausted our budget, yield the CPU to other threads */
            schedule();
        }
    }

    return 0;
}

#endif /* CC_CROSSBOW_ARCHER_THREAD */

/*******************************************************************************
 *
 * Initialization and IOCTL
 *
 *******************************************************************************/

static void archer_ioctl_flow_dump(archer_ioctl_cmd_t cmd, unsigned long arg)
{
    sysport_classifier_flow_dump_t dump;
    sysport_rsb_flow_type_t flow_type;

    switch(cmd)
    {
        case ARCHER_IOC_FLOWS:
            dump.flow_type = SYSPORT_RSB_FLOW_TYPE_UNKNOWN;
            break;

        case ARCHER_IOC_UCAST_L3:
            dump.flow_type = SYSPORT_RSB_FLOW_TYPE_UCAST_L3;
            break;

        case ARCHER_IOC_UCAST_L2:
            dump.flow_type = SYSPORT_RSB_FLOW_TYPE_UCAST_L2;
            break;

        case ARCHER_IOC_MCAST:
            dump.flow_type = SYSPORT_RSB_FLOW_TYPE_MCAST;
            break;

        default:
            BCM_ASSERT(0);
    }

    dump.max = arg;
    if(!dump.max)
    {
        dump.max = SYSPORT_FLOW_TABLE_SIZE;
    }

    sysport_classifier_flow_table_dump(&dump);

    bcm_print("---------------------------------------------\n");
    for(flow_type=0; flow_type<SYSPORT_RSB_FLOW_TYPE_MAX; ++flow_type)
    {
        bcm_print("\t%9s: %d out of %d Flows\n",
                  (SYSPORT_RSB_FLOW_TYPE_UNKNOWN == flow_type) ?
                  "TOTAL" : sysport_rsb_flow_type_name[flow_type],
                  dump.stats[flow_type].shown, dump.stats[flow_type].found);
    }
    bcm_print("---------------------------------------------\n\n");
}

static int sysport_if_name_to_logical_port(char *if_name, unsigned int *logical_port_p)
{
    struct net_device *dev;
    int ret = -1;

    dev = dev_get_by_name(&init_net, if_name);
    if(dev)
    {
        ret = sysport_driver_dev_to_logical_port(dev, logical_port_p);
        if(ret)
        {
            __logError("Could not sysport_driver_dev_to_logical_port");
        }
    }
    else
    {
        __logError("Could not dev_get_by_name");
    }

    return ret;
}

#if defined(CC_SYSPORT_DRIVER_TM)
static int sysport_tm_command(unsigned long arg)
{
    sysport_tm_arg_t tm_arg;
    int ret = 0;

    COPY_FROM_USER(&tm_arg, (void *)arg, sizeof(sysport_tm_arg_t));

    switch(tm_arg.cmd)
    {
        case SYSPORT_TM_CMD_ENABLE:
            sysport_tm_enable(1);
            break;

        case SYSPORT_TM_CMD_DISABLE:
            sysport_tm_enable(0);
            break;

        case SYSPORT_TM_CMD_STATS:
            sysport_tm_stats();
            break;

        case SYSPORT_TM_CMD_STATS_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Stats Get: %s, logical_port %d, queue_index %d\n",
                        tm_arg.if_name, logical_port, tm_arg.queue_index);

                ret = sysport_tm_stats_get(logical_port, tm_arg.queue_index,
                                           &tm_arg.stats.txPackets, &tm_arg.stats.txBytes,
                                           &tm_arg.stats.droppedPackets, &tm_arg.stats.droppedBytes);

                COPY_TO_USER((void *)arg, &tm_arg, sizeof(sysport_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_STATS_GET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_QUEUE_SET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Queue Set: %s, logical_port %d, queue_index %d\n",
                        tm_arg.if_name, logical_port, tm_arg.queue_index);

                ret = sysport_tm_queue_set(logical_port, tm_arg.queue_index,
                                           tm_arg.min_kbps, tm_arg.min_mbs,
                                           tm_arg.max_kbps, tm_arg.max_mbs);
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_QUEUE_SET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_QUEUE_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Queue Get: %s, logical_port %d, queue_index %d\n",
                        tm_arg.if_name, logical_port, tm_arg.queue_index);

                ret = sysport_tm_queue_get(logical_port, tm_arg.queue_index,
                                           &tm_arg.min_kbps, &tm_arg.min_mbs,
                                           &tm_arg.max_kbps, &tm_arg.max_mbs);

                COPY_TO_USER((void *)arg, &tm_arg, sizeof(sysport_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_QUEUE_GET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_PORT_SET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Set: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_port_set(logical_port, tm_arg.min_kbps, tm_arg.min_mbs);
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_PORT_SET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_PORT_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Get: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_port_get(logical_port, &tm_arg.min_kbps, &tm_arg.min_mbs);

                COPY_TO_USER((void *)arg, &tm_arg, sizeof(sysport_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_PORT_GET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_ARBITER_SET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Arbiter Set: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_arbiter_set(logical_port, tm_arg.arbiter);
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_ARBITER_SET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_ARBITER_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Arbiter Get: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_arbiter_get(logical_port, &tm_arg.arbiter);

                COPY_TO_USER((void *)arg, &tm_arg, sizeof(sysport_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_ARBITER_GET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_MODE_SET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Mode Set: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_mode_set(logical_port, tm_arg.mode);
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_MODE_SET %s", tm_arg.if_name);
            }

            break;
        }

        case SYSPORT_TM_CMD_MODE_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(tm_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Mode Get: %s, logical_port %d\n", tm_arg.if_name, logical_port);

                ret = sysport_tm_mode_get(logical_port, &tm_arg.mode);

                COPY_TO_USER((void *)arg, &tm_arg, sizeof(sysport_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_MODE_GET %s", tm_arg.if_name);
            }

            break;
        }

        default:
            __logError("Invalid cmd %d", tm_arg.cmd);
            return -1;
    }

    return ret;
}
#else
static int sysport_tm_command(unsigned long arg)
{
    __logError("Feature Unavailable");

    return -1;
}
#endif /* CC_SYSPORT_DRIVER_TM */

#if defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766) || defined(CONFIG_BCM96764)
static int sysport_hw_tm_command(unsigned long arg)
{
    sysport_hw_tm_arg_t hw_tm;
    int ret = 0;

    COPY_FROM_USER(&hw_tm, (void *)arg, sizeof(sysport_hw_tm_arg_t));

    switch(hw_tm.cmd)
    {
        case SYSPORT_HW_TM_CMD_PORT_ARBITER_SET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Arbiter Set: %s, logical_port %d, arbiter %d\n",
                        hw_tm.if_name, logical_port, hw_tm.arbiter);

                ret = sysport_hw_tm_port_arbiter_set(logical_port, hw_tm.arbiter);
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_PORT_ARBITER_SET %s",
                           hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_PORT_ARBITER_GET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                ret = sysport_hw_tm_port_arbiter_get(logical_port, &hw_tm.arbiter);

                __debug("Port Arbiter Get: %s, logical_port %d, arbiter %d\n",
                        hw_tm.if_name, logical_port, hw_tm.arbiter);

                COPY_TO_USER((void *)arg, &hw_tm, sizeof(sysport_hw_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_PORT_ARBITER_GET %s",
                           hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_TXQ_CREDIT_SET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("TXQ Credit Set: %s, logical_port %d, queue_index %d, credit %d\n",
                        hw_tm.if_name, logical_port, hw_tm.queue_index, hw_tm.credit);

                ret = sysport_hw_tm_txq_credit_set(logical_port, hw_tm.queue_index,
                                                   hw_tm.credit);
                if (ret) return ret;
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_TXQ_CREDIT_SET %s",
                           hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_TXQ_CREDIT_GET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                ret = sysport_hw_tm_txq_credit_get(logical_port, hw_tm.queue_index,
                                                   &hw_tm.credit);

                __debug("TXQ Credit Get: %s, logical_port %d, queue_index %d, credit %d\n",
                        hw_tm.if_name, logical_port, hw_tm.queue_index, hw_tm.credit);
                if (ret) return ret;

                COPY_TO_USER((void *)arg, &hw_tm, sizeof(sysport_hw_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_TXQ_CREDIT_GET %s",
                           hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_TXQ_SIZE_GET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                ret = sysport_hw_tm_txq_size_get(logical_port, hw_tm.queue_index,
                                                   &hw_tm.size);

                __debug("TXQ Size Get: %s, logical_port %d, queue_index %d, size %d\n",
                        hw_tm.if_name, logical_port, hw_tm.queue_index, hw_tm.size);
                if (ret) return ret;

                COPY_TO_USER((void *)arg, &hw_tm, sizeof(sysport_hw_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_TXQ_SIZE_GET %s",
                           hw_tm.if_name);
            }

            break;
        }

#if defined(HW_TXQ_SHAPER)
        case SYSPORT_HW_TM_CMD_QUEUE_SET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("Queue Set: %s, logical_port %d, queue_index %d\n",
                        hw_tm.if_name, logical_port, hw_tm.queue_index);

                ret = sysport_hw_tm_queue_set(logical_port, hw_tm.queue_index,
                                           hw_tm.min_kbps, hw_tm.min_mbs,
                                           hw_tm.max_kbps, hw_tm.max_mbs);
//                if (ret) return ret;
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_QUEUE_SET %s", hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_QUEUE_GET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("Queue Get: %s, logical_port %d, queue_index %d\n",
                        hw_tm.if_name, logical_port, hw_tm.queue_index);

                ret = sysport_hw_tm_queue_get(logical_port, hw_tm.queue_index,
                                           &hw_tm.min_kbps, &hw_tm.min_mbs,
                                           &hw_tm.max_kbps, &hw_tm.max_mbs);
//                if (ret) return ret;

                COPY_TO_USER((void *)arg, &hw_tm, sizeof(sysport_hw_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_TM_CMD_QUEUE_GET %s", hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_PORT_SET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Set: %s, logical_port %d\n", hw_tm.if_name, logical_port);

                ret = sysport_hw_tm_port_set(logical_port, hw_tm.min_kbps, hw_tm.min_mbs);
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_PORT_SET %s", hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_PORT_GET:
        {
            unsigned int logical_port;

            ret = sysport_if_name_to_logical_port(hw_tm.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Get: %s, logical_port %d\n", hw_tm.if_name, logical_port);

                ret = sysport_hw_tm_port_get(logical_port, &hw_tm.min_kbps, &hw_tm.min_mbs);

                COPY_TO_USER((void *)arg, &hw_tm, sizeof(sysport_hw_tm_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_HW_TM_CMD_PORT_GET %s", hw_tm.if_name);
            }

            break;
        }

        case SYSPORT_HW_TM_CMD_ENABLE:
            sysport_hw_tm_enable(1);
            break;

        case SYSPORT_HW_TM_CMD_DISABLE:
            sysport_hw_tm_enable(0);
            break;

        case SYSPORT_HW_TM_CMD_STATS:
            sysport_hw_tm_stats();
            break;

        case SYSPORT_HW_TM_CMD_QSIZE_GET:
            sysport_hw_tm_queue_size_get();
            break;

        case SYSPORT_HW_TM_CMD_QSIZE_SET:
            sysport_hw_tm_queue_size_set(hw_tm.queue_index, hw_tm.credit);
            break;

        case SYSPORT_HW_TM_CMD_QSIZE_RESET:
            sysport_hw_tm_queue_size_reset();
            break;

        case SYSPORT_HW_TM_CMD_QSIZE_SAVE:
            sysport_hw_tm_queue_size_save();
            break;
#endif // HW_TXQ_SHAPER

        default:
            __logError("Invalid cmd %d", hw_tm.cmd);

            return -1;
    }

    return 0;
}
#else
static int sysport_hw_tm_command(unsigned long arg)
{
    __logError("Feature Unavailable");

    return -1;
}
#endif

#if defined(CC_SYSPORT_DRIVER_CPU_RX_LIMITER)
static int sysport_crl_command(unsigned long arg)
{
    sysport_crl_arg_t crl_arg;
    int ret = 0;

    COPY_FROM_USER(&crl_arg, (void *)arg, sizeof(sysport_crl_arg_t));

    switch(crl_arg.cmd)
    {
        case SYSPORT_CRL_CMD_ENABLE:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(crl_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("CRL Enable: %s, logical_port %d\n", crl_arg.if_name, logical_port);

                sysport_crl_enable(logical_port, 1);
            }
            else
            {
                __logError("Could not SYSPORT_CRL_CMD_ENABLE %s", crl_arg.if_name);
            }

            break;
        }

        case SYSPORT_CRL_CMD_DISABLE:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(crl_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("CRL Disable: %s, logical_port %d\n", crl_arg.if_name, logical_port);

                sysport_crl_enable(logical_port, 0);
            }
            else
            {
                __logError("Could not SYSPORT_CRL_CMD_DISABLE %s", crl_arg.if_name);
            }

            break;
        }

        case SYSPORT_CRL_CMD_STATS:
            sysport_crl_stats();
            break;

        case SYSPORT_CRL_CMD_SET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(crl_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Set: %s, logical_port %d\n", crl_arg.if_name, logical_port);

                ret = sysport_crl_set(logical_port, crl_arg.kbps, crl_arg.mbs);
            }
            else
            {
                __logError("Could not SYSPORT_CRL_CMD_SET %s", crl_arg.if_name);
            }

            break;
        }

        case SYSPORT_CRL_CMD_GET:
        {
            int logical_port;

            ret = sysport_if_name_to_logical_port(crl_arg.if_name, &logical_port);
            if(!ret)
            {
                __debug("Port Get: %s, logical_port %d\n", crl_arg.if_name, logical_port);

                ret = sysport_crl_get(logical_port, &crl_arg.kbps, &crl_arg.mbs);

                COPY_TO_USER((void *)arg, &crl_arg, sizeof(sysport_crl_arg_t));
            }
            else
            {
                __logError("Could not SYSPORT_CRL_CMD_GET %s", crl_arg.if_name);
            }

            break;
        }

        default:
            __logError("Invalid cmd %d", crl_arg.cmd);
            return -1;
    }

    return ret;
}
#else
static int sysport_crl_command(unsigned long arg)
{
    __logError("Feature Unavailable");

    return -1;
}
#endif /* CC_SYSPORT_DRIVER_CPU_RX_LIMITER */

static int archer_dpi_command(unsigned long arg)
{
    archer_dpi_arg_t dpi_arg;
    int min_mbs;
    int max_mbs;
    int ret = 0;

    COPY_FROM_USER(&dpi_arg, (void *)arg, sizeof(archer_dpi_arg_t));

    switch(dpi_arg.cmd)
    {
        case ARCHER_DPI_CMD_MODE_SET:
            ret = archer_dpi_mode_set(dpi_arg.mode);

            break;

        case ARCHER_DPI_CMD_MODE_GET:
            archer_dpi_mode_get(&dpi_arg.mode);

            COPY_TO_USER((void *)arg, &dpi_arg, sizeof(archer_dpi_arg_t));

            break;

        case ARCHER_DPI_CMD_STATS:
            archer_dpi_stats();

            break;

        case ARCHER_SQ_CMD_QUEUE_MAP_DUMP:
            archer_dpi_sq_queue_map_dump();

            break;

        case ARCHER_SQ_CMD_QUEUE_MAP:
            ret = archer_dpi_sq_queue_map(dpi_arg.queue_index, dpi_arg.group_index,
                                          dpi_arg.group_queue_index);
            break;

        case ARCHER_SQ_CMD_QUEUE_SET:
            ret = archer_dpi_sq_queue_set(dpi_arg.queue_index,
                                          dpi_arg.min_kbps, ARCHER_DRIVER_DPI_MBS,
                                          dpi_arg.max_kbps, ARCHER_DRIVER_DPI_MBS);
            break;

        case ARCHER_SQ_CMD_QUEUE_GET:
            ret = archer_dpi_sq_queue_get(dpi_arg.queue_index,
                                          &dpi_arg.min_kbps, &min_mbs,
                                          &dpi_arg.max_kbps, &max_mbs);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &dpi_arg, sizeof(archer_dpi_arg_t));
            }

            break;

        case ARCHER_SQ_CMD_QUEUE_STATS_GET:
            ret = archer_dpi_sq_queue_stats_get(dpi_arg.queue_index,
                                                &dpi_arg.tx_pkts, &dpi_arg.tx_bytes,
                                                &dpi_arg.dropped_pkts, &dpi_arg.dropped_bytes);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &dpi_arg, sizeof(archer_dpi_arg_t));
            }
            break;

        case ARCHER_SQ_CMD_GROUP_ENABLE:
            ret = archer_dpi_sq_group_enable(dpi_arg.group_index);

            break;

        case ARCHER_SQ_CMD_GROUP_SET:
            ret = archer_dpi_sq_group_set(dpi_arg.group_index, dpi_arg.min_kbps,
                                          ARCHER_DRIVER_DPI_MBS);
            break;

        case ARCHER_SQ_CMD_GROUP_GET:
            ret = archer_dpi_sq_group_get(dpi_arg.group_index,
                                          &dpi_arg.min_kbps, &min_mbs);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &dpi_arg, sizeof(archer_dpi_arg_t));
            }

            break;

        case ARCHER_SQ_CMD_ARBITER_SET:
            ret = archer_dpi_sq_arbiter_set(dpi_arg.group_index, dpi_arg.arbiter);

            break;

        case ARCHER_SQ_CMD_ARBITER_GET:
            ret = archer_dpi_sq_arbiter_get(dpi_arg.group_index, &dpi_arg.arbiter);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &dpi_arg, sizeof(archer_dpi_arg_t));
            }

            break;

        default:
            __logError("Invalid cmd %d", dpi_arg.cmd);

            ret = -1;
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_ioctl
 * Description  : Main entry point to handle user applications IOCTL requests.
 * Returns      : 0 - success or error
 *------------------------------------------------------------------------------
 */
static long archer_ioctl(struct file *filep, unsigned int command, unsigned long arg)
{
    archer_ioctl_cmd_t cmd = (archer_ioctl_cmd_t)command;
    int ret = 0;

    if(command < ARCHER_IOC_STATUS || command >= ARCHER_IOC_MAX)
    {
        __logError("Invalid Command [%u]", command);
        return -1;
    }

    __logDebug("cmd %s (%d), arg<0x%08lX>",
               archer_ioctl_cmd_name[cmd - ARCHER_IOC_STATUS], cmd, arg);

    switch(cmd)
    {
        case ARCHER_IOC_STATUS:
            bcm_print("ARCHER Status:\n"
                      "\tAcceleration %s, Active <%u>, Max <%u>, IPv6 %s\n"
                      "\tActivates           : %u\n"
                      "\tActivate Overflows  : %u\n"
                      "\tActivate Failures   : %u\n"
                      "\tDeactivates         : %u\n"
                      "\tDeactivate Failures : %u\n"
                      "\tStatistics Failures : %u\n"
                      "\tFlushes             : %u\n\n",
                      (archer_driver_g.status == 1) ?  "Enabled" : "Disabled",
                      archer_driver_g.active, SYSPORT_FLOW_MAX,
                      "Enabled",
                      archer_driver_g.activates, archer_driver_g.activate_overflows,
                      archer_driver_g.activate_failures, archer_driver_g.deactivates,
                      archer_driver_g.deactivate_failures, archer_driver_g.stats_failures,
                      archer_driver_g.flushes);

#if defined(CONFIG_BLOG)
            cmdlist_print_stats(NULL);
#endif
            bcm_print("\n");
            break;

        case ARCHER_IOC_DEBUG:
            bcmLog_setLogLevel(BCM_LOG_ID_ARCHER, arg);
            bcmLog_setLogLevel(BCM_LOG_ID_CMDLIST, arg);
            break;

        case ARCHER_IOC_FLOWS:
        case ARCHER_IOC_UCAST_L3:
        case ARCHER_IOC_UCAST_L2:
        case ARCHER_IOC_MCAST:
            archer_ioctl_flow_dump(cmd, arg);
            break;

        case ARCHER_IOC_HOST:
            archer_host_info_dump();
            break;

        case ARCHER_IOC_MODE:
            archer_host_mode_set(arg);
            break;

        case ARCHER_IOC_SOCKET_BUDGET_GET:
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_socket_budget(-1, -1, 0);
#endif
            break;

        case ARCHER_IOC_SOCKET_BUDGET_SET:
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
        {
            archer_socket_budget_ioctl_t budget_ioctl;

            COPY_FROM_USER(&budget_ioctl, (void *)arg, sizeof(archer_socket_budget_ioctl_t));

            ret = crossbow_socket_budget(budget_ioctl.socket,
                                         budget_ioctl.budget,
                                         budget_ioctl.fwq);
        }
#endif
            break;

        case ARCHER_IOC_SOCKET_RXQ_CFG_GET:
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_socket_rxq_config(-1, -1, 0);
#endif
            break;

        case ARCHER_IOC_SOCKET_RXQ_CFG_SET:
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
        {
            archer_socket_rxq_cfg_ioctl_t rxq_cfg_ioctl;

            COPY_FROM_USER(&rxq_cfg_ioctl, (void *)arg, sizeof(archer_socket_rxq_cfg_ioctl_t));

            ret = crossbow_socket_rxq_config(rxq_cfg_ioctl.socket,
                                             rxq_cfg_ioctl.max_pkts,
                                             rxq_cfg_ioctl.budget);
        }
#endif
            break;

        case ARCHER_IOC_STATS:
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            crossbow_driver_stats();
#else
            sysport_driver_stats();

            archer_wlan_stats();

            archer_gdx_stats();
#endif
#if defined(CONFIG_BCM_DHD_CROSSBOW)
            crossbow_dhd_stats(1);
#else
            archer_dhd_stats();
#endif
            break;

        case ARCHER_IOC_SYSPORT:
            switch(arg)
            {
                case ARCHER_SYSPORT_CMD_REG_DUMP:
                    sysport_driver_reg_dump();
                    break;

                case ARCHER_SYSPORT_CMD_PORT_DUMP:
                    sysport_driver_port_dump();
                    break;

                default:
                    __logError("Invalid SYSPORT command: %d", arg);
            }
            break;

        case ARCHER_IOC_DPI:
            ret = archer_dpi_command(arg);
            break;

        case ARCHER_IOC_SYSPORT_TM:
            ret = sysport_tm_command(arg);
            break;

        case ARCHER_IOC_SYSPORT_HW_TM:
            ret = sysport_hw_tm_command(arg);
            break;

        case ARCHER_IOC_SYSPORT_CRL:
            ret = sysport_crl_command(arg);
            break;

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD) && defined(CC_CROSSBOW_QMON)
        case ARCHER_IOC_QMON:
        {
            archer_qmon_cfg_t qmon_cfg;
            
            COPY_FROM_USER(&qmon_cfg, (void *)arg, sizeof(archer_qmon_cfg_t));
            switch (qmon_cfg.cmd) {
            case ARCHER_QMON_CMD_DISABLE:
                ret = crossbow_qmon_disable(); break;
            case ARCHER_QMON_CMD_STAT:
                ret = crossbow_qmon_stats(); break;
            case ARCHER_QMON_CMD_FWQ:
                ret = crossbow_qmon_fwq(qmon_cfg.qmap); break;
            default:
                __logError("Invalid Command [%u]", command);
                ret = -1;
            }
        }
        break;
#endif

        case ARCHER_IOC_ENETDROPALG_SET:
        {
            archer_drop_ioctl_t drop_ioctl;
            unsigned int logical_port;

            COPY_FROM_USER(&drop_ioctl, (void *)arg, sizeof(archer_drop_ioctl_t));

            ret = sysport_if_name_to_logical_port(drop_ioctl.if_name, &logical_port);
            if(!ret)
            {
                __debug("Drop Profile Set: %s, logical_port %d, queue_id %d\n",
                          drop_ioctl.if_name, logical_port, drop_ioctl.queue_id);

                ret = sysport_driver_drop_config_set(logical_port, drop_ioctl.queue_id,
                                                     &drop_ioctl.config);
            }
            else
            {
                __logError("Could not sysport_if_name_to_logical_port %s", drop_ioctl.if_name);
            }
        }
        break;

        case ARCHER_IOC_ENETDROPALG_GET:
        {
            archer_drop_ioctl_t drop_ioctl;
            struct net_device *dev;

            COPY_FROM_USER(&drop_ioctl, (void *)arg, sizeof(archer_drop_ioctl_t));

            dev = dev_get_by_name(&init_net, drop_ioctl.if_name);
            if(dev)
            {
                unsigned int logical_port;

                ret = sysport_driver_dev_to_logical_port(dev, &logical_port);
                if(!ret)
                {
                    __debug("Drop Profile Get: %s, logical_port %d, queue_id %d\n",
                              dev->name, logical_port, drop_ioctl.queue_id);

                    ret = sysport_driver_drop_config_get(logical_port, drop_ioctl.queue_id,
                                                         &drop_ioctl.config);
                    if(!ret)
                    {
                        COPY_TO_USER((void *)arg, &drop_ioctl, sizeof(archer_drop_ioctl_t));
                    }
                }
            }
            else
            {
                __logError("Could not dev_get_by_name %s", drop_ioctl.if_name);

                ret = -1;
            }
        }
        break;

        case ARCHER_IOC_ENETTXQSIZE_GET:
        {
            uint32_t qSize = sysport_driver_tx_qsize_get();

            COPY_TO_USER((void *)arg, &qSize, sizeof(uint32_t));

            ret = 0;
        }
        break;

#if (defined(CONFIG_BCM_XTMRT) || defined(CONFIG_BCM_XTMRT_MODULE))
        case ARCHER_IOC_XTMDROPALG_SET:
        {
            archer_drop_ioctl_t drop_ioctl;

            COPY_FROM_USER(&drop_ioctl, (void *)arg, sizeof(archer_drop_ioctl_t));

            ret = iudma_tx_dropAlg_set(drop_ioctl.queue_id, &drop_ioctl.config);
        }
        break;

        case ARCHER_IOC_XTMDROPALG_GET:
        {
            archer_drop_ioctl_t drop_ioctl;

            COPY_FROM_USER(&drop_ioctl, (void *)arg, sizeof(archer_drop_ioctl_t));

            ret = iudma_tx_dropAlg_get(drop_ioctl.queue_id, &drop_ioctl.config);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &drop_ioctl, sizeof(archer_drop_ioctl_t));
            }
        }
        break;

        case ARCHER_IOC_XTMTXQSIZE_GET:
        {
            uint32_t qSize = iudma_tx_qsize_get();

            COPY_TO_USER((void *)arg, &qSize, sizeof(uint32_t));

            ret = 0;
        }
        break;
#endif

#if defined(CC_AWL_FLCTL)
        case ARCHER_IOC_WLFLCTLCFG_SET:
        {
            archer_wlflctl_config_t cfg;

            COPY_FROM_USER (&cfg, (void *)arg, sizeof(archer_wlflctl_config_t));

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_wlan_flctl_config_set(&cfg);
#else
            ret = archer_wlan_flctl_config_set(&cfg);
#endif
        }
        break;

        case ARCHER_IOC_WLFLCTLCFG_GET:
        {
            archer_wlflctl_config_t cfg;

            COPY_FROM_USER (&cfg, (void *)arg, sizeof(archer_wlflctl_config_t));

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_wlan_flctl_config_get(&cfg);
#else
            ret = archer_wlan_flctl_config_get(&cfg);
#endif
            COPY_TO_USER((void *)arg, &cfg, sizeof(archer_wlflctl_config_t));
        }
        break;
#endif /* CC_AWL_FLCTL */

#if defined(BCM_PKTFWD_SPC)
        case ARCHER_IOC_PKTFWD_SPC_SET:
        {
            archer_pktfwd_spc_cmd_t pktfwd_spc_cmd;

            COPY_FROM_USER (&pktfwd_spc_cmd, (void *)arg, sizeof(archer_pktfwd_spc_cmd_t));

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_pktfwd_spc_capability_op(&pktfwd_spc_cmd, true);
#else
            ret = archer_pktfwd_spc_capability_op(&pktfwd_spc_cmd, true);
#endif /* ! CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */
        }
        break;

        case ARCHER_IOC_PKTFWD_SPC_GET:
        {
            archer_pktfwd_spc_cmd_t pktfwd_spc_cmd;

            COPY_FROM_USER (&pktfwd_spc_cmd, (void *)arg, sizeof(archer_pktfwd_spc_cmd_t));

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
            ret = crossbow_pktfwd_spc_capability_op(&pktfwd_spc_cmd, false);
#else
            ret = archer_pktfwd_spc_capability_op(&pktfwd_spc_cmd, false);
#endif /* ! CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

            COPY_TO_USER((void *)arg, &pktfwd_spc_cmd, sizeof(archer_pktfwd_spc_cmd_t));
        }
        break;
#endif /* BCM_PKTFWD_SPC */

        case ARCHER_IOC_ENETTXQSTATS_GET:
        {
            archer_txq_stats_ioctl_t stats_ioctl;
            struct net_device *dev;

            COPY_FROM_USER(&stats_ioctl, (void *)arg, sizeof(archer_txq_stats_ioctl_t));

            dev = dev_get_by_name(&init_net, stats_ioctl.if_name);
            if(dev)
            {
                unsigned int logical_port;

                ret = sysport_driver_dev_to_logical_port(dev, &logical_port);
                if(!ret)
                {
                    ret = sysport_driver_txq_stats_get(logical_port, stats_ioctl.queue_id,
                                                       &stats_ioctl.stats);
                    if(!ret)
                    {
                        COPY_TO_USER((void *)arg, &stats_ioctl, sizeof(archer_txq_stats_ioctl_t));
                    }
                }
            }
            else
            {
                __logError("Could not dev_get_by_name %s", stats_ioctl.if_name);

                ret = -1;
            }
        }
        break;

#if (defined(CONFIG_BCM_XTMRT) || defined(CONFIG_BCM_XTMRT_MODULE))
        case ARCHER_IOC_XTMTXQSTATS_GET:
        {
            archer_txq_stats_ioctl_t stats_ioctl;

            COPY_FROM_USER(&stats_ioctl, (void *)arg, sizeof(archer_txq_stats_ioctl_t));

            ret = iudma_txq_stats_get(stats_ioctl.queue_id, &stats_ioctl.stats);
            if(!ret)
            {
                COPY_TO_USER((void *)arg, &stats_ioctl, sizeof(archer_txq_stats_ioctl_t));
            }
        }
        break;
#endif

        case ARCHER_IOC_NOTIFY_SETPORTSHAPER:
        {
            archer_notify_setportshaper_t karg;
            struct net_device *dev;

            COPY_FROM_USER(&karg, (void *)arg, sizeof(karg));

            dev = dev_get_by_name(&init_net, karg.if_name);
            if (!dev)
            {
                __logError("Could not dev_get_by_name %s", karg.if_name);
                ret = -EINVAL;
                break;
            }

            if (!is_netdev_wan(dev))
                break;

            __debug("archer dpi - port rate set to %lu\n", karg.kbps);
            archer_dpi_notify_wan_rate(karg.kbps);
        }
        break;

        default:
            __logError("Invalid Command [%u]", command);
            ret = -1;
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: archer_open
 * Description  : Called when an user application opens this device.
 * Returns      : 0 - success
 *------------------------------------------------------------------------------
 */
static int archer_open(struct inode *inode, struct file *filp)
{
    __logDebug("Archer Open");

    return 0;
}

/* Global file ops */
static struct file_operations archer_fops =
{
    .unlocked_ioctl = archer_ioctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = archer_ioctl,
#endif
    .open = archer_open,
};

/*
*******************************************************************************
* Function   : archer_construct
* Description: Constructs the Archer Driver
*******************************************************************************
*/
static int __init archer_construct(void)
{
    struct archer_gpl_dpi_hooks dpi_hooks = {
        .mode_set = archer_dpi_mode_set,
        .ds_port_config = archer_dpi_ds_port_config,
        .ds_queue_config = archer_dpi_ds_queue_config,
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
        .sq_is_enabled = archer_dpi_sq_is_enabled,
#endif
    };
#if defined(CONFIG_BLOG)
    cmdlist_hooks_t cmdlist_hooks;
#endif
    int ret;

    bcm_print(CLRcb "Broadcom Archer Proprietary Driver" CLRnl);

    bcmLog_setLogLevel(BCM_LOG_ID_ARCHER, BCM_LOG_LEVEL_ERROR);

    memset(&archer_driver_g, 0, sizeof(archer_driver_t));

#if defined(CC_CROSSBOW_ARCHER_THREAD)
    archer_task_construct();

    archer_thread_create(&archer_thread_us_g, archer_thread_handler, "bcm_archer_us");
#endif

#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)

#if defined(CONFIG_BCM_CROSSBOW_SPU_DEFAULT_DISABLED)
    {
        char key_value[PSP_BUFLEN_16] = {};
        int value;

        /* CONFIG_BCM_CROSSBOW_SPU_DEFAULT_DISABLED: Crossbow SPU is disabled by default */
        /* to enable, set flash variable CrossbowSpu to value 1 */
        archer_crossbow_cspu_enable = 0;

        if(kerSysScratchPadGet(CROSSBOW_CSPU_ENABLE, (char *)key_value,
                               (int)sizeof(key_value)) > 0)
        {
            if(kstrtoint(key_value, 10, &value) == 0)
            {
                archer_crossbow_cspu_enable = value;
            }
            else
            {
                bcm_print("CROSSBOW: error converting the cspu_enable stored string %s to unit\n",
                          key_value);
            }
        }
        bcm_print("CROSSBOW: Setting cspu_enable to %d\n",  archer_crossbow_cspu_enable);
    }
#endif

    archer_dpi_construct();
#else
    archer_socket_construct();

    archer_dpi_construct();

    ret = archer_wlan_construct();
    if(ret)
    {
        __logError("Could not archer_wlan_construct");

        return ret;
    }

    ret = archer_gdx_construct();
    if(ret)
    {
        __logError("Could not archer_gdx_construct");

        return ret;
    }
#endif /* !CONFIG_BCM_CROSSBOW_FULL_OFFLOAD */

    ret = sysport_driver_construct();
    if(ret)
    {
        return ret;
    }

#if defined(CONFIG_BCM_DHD_CROSSBOW)
    ret = crossbow_dhd_driver_construct();
    if(ret)
    {
        __logError("Could not crossbow_dhd_driver_construct");

        return ret;
    }
#else
    ret = archer_dhd_construct();
    if(ret)
    {
        __logError("Could not archer_dhd_construct");

        return ret;
    }
#endif

    ret = archer_host_construct();
    if(ret)
    {
        return ret;
    }

    ret = sysport_classifier_construct();
    if(ret)
    {
        return ret;
    }

#if defined(CONFIG_BLOG)
    cmdlist_hooks.ipv6_addresses_table_add = NULL;
    cmdlist_hooks.ipv4_addresses_table_add = archer_ucast_ipv4_addresses_table_add;
    cmdlist_hooks.brcm_tag_info = archer_driver_brcm_tag_info;
    cmdlist_bind(&cmdlist_hooks);
#endif

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD) && \
    IS_ENABLED(CONFIG_BCM_INGQOS)
    archer_iq_register();
#endif

    archer_fc_bind();

#if IS_ENABLED(CONFIG_BCM_FPI)
    ret = archer_fpi_construct();
    if(ret)
    {
        return ret;
    }
    /* disable tcp_pure_ack in FPI builds */
    archer_driver_tcp_ack_mflows_set(0);
#elif defined(CONFIG_BLOG)
    blog_tcp_ack_mflows_set_fn = archer_driver_tcp_ack_mflows_set;
    archer_driver_tcp_ack_mflows_set(blog_support_get_tcp_ack_mflows());
#endif

#if IS_ENABLED(CONFIG_BCM_SCORE)
    ret = archer_score_construct();
    if(ret)
    {
        return ret;
    }
#endif

    ret = archer_gpl_dpi_hooks_register(&dpi_hooks);
    if(ret)
    {
        return ret;
    }

    ret = register_chrdev(ARCHER_DRV_MAJOR, ARCHER_DRV_NAME, &archer_fops);
    if(ret)
    {
        __logError("Unable to get major number <%d>", ARCHER_DRV_MAJOR);

        return ret;
    }

    bcm_print(CLRcb ARCHER_MODNAME " Char Driver " ARCHER_VER_STR " Registered <%d>" CLRnl, ARCHER_DRV_MAJOR);

    bcmFun_reg(BCM_FUN_ID_ARCHER_HOST_BIND, archer_driver_host_bind);
    bcmFun_reg(BCM_FUN_ID_ENET_SYSPORT_CONFIG, archer_driver_host_config);
    bcmFun_reg(BCM_FUN_ID_ENET_SYSPORT_QUEUE_MAP, sysport_driver_queue_map);
    bcmFun_reg(BCM_FUN_ID_ENET_BOND_RX_PORT_MAP, sysport_driver_lookup_port_map);
#if defined(CC_SYSPORT_DRIVER_TM)
    bcmFun_reg(BCM_FUN_ID_ENET_PHY_SPEED_SET, archer_driver_enet_phy_speed_set);
#endif
    return 0;
}

/*
*******************************************************************************
* Function   : archer_destruct
* Description: Destructs the Archer Driver
*******************************************************************************
*/
static void __exit archer_destruct(void)
{
#if defined(CONFIG_BLOG)
    blog_tcp_ack_mflows_set_fn = NULL;
#endif

    archer_gpl_dpi_hooks_unregister();

#if IS_ENABLED(CONFIG_BCM_FPI)
    archer_fpi_destruct();
#endif

    archer_fc_unbind();

#if IS_ENABLED(CONFIG_BCM_INGQOS)
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
    crossbow_iq_deregister();
#else
    archer_iq_deregister();
#endif
#endif

#if defined(CONFIG_BLOG)
    cmdlist_unbind();
#endif
    sysport_classifier_destruct();

    archer_host_destruct();
}

module_init(archer_construct);
module_exit(archer_destruct);

EXPORT_SYMBOL(archer_dpi_mode_set);
EXPORT_SYMBOL(archer_dpi_ds_queue_config);
EXPORT_SYMBOL(archer_dpi_ds_port_config);

MODULE_DESCRIPTION(ARCHER_MODNAME);
MODULE_VERSION(ARCHER_VERSION);
MODULE_LICENSE("Proprietary");
