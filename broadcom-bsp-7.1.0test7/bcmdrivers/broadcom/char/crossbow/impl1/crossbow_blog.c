/*
  <:copyright-BRCM:2025:proprietary:standard

  Copyright (c) 2025 Broadcom 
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
* File Name  : crossbow_blog.c
*
* Description: Crossbow BLOG Layer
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
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <net/ipv6.h>
#include "shared_utils.h"
#include "bcm_ubus4.h"
#if defined(CONFIG_BCM_FHW)
#include "fcachehw.h"
#endif

#include "crossbow_rsb.h"
#include "crossbow_natc.h"
#include "crossbow_parser.h"
#include "crossbow_classifier.h"
#include "crossbow_driver.h"
#include "crossbow_host.h"
#include "crossbow_blog.h"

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
} crossbow_blog_t;

static crossbow_blog_t crossbow_blog_g;

/*****************************************************************************
 *
 * Flow Management API
 *
 *****************************************************************************/

/*
 *------------------------------------------------------------------------------
 * Function   : crossbow_prepend_data
 * Description: This function sets the data in prepend buffer based on blog.
 * Parameters :
 *  prepend_p: pointer to a prepend object
 * Returns    : 0 : success, non-0 : failure
 *------------------------------------------------------------------------------
 */
static int crossbow_prepend_data(BCM_HwAccelPrepend_t *prepend_p)
{
    Blog_t *blog_p = (Blog_t*)(prepend_p->blog_p);
    if (!blog_p)
    {
        __logDebug("\nErr: blog_p not set for crossbow_prepend_data(void *BCM_HwAccelPrepend_p %p) \n", prepend_p);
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
 * Function   : crossbow_activate
 * Description: This function is invoked when an Crossbow flow needs to be
 *              activated.
 * Parameters :
 *  blog_p: pointer to a blog object (for multicast only)
 *  flow_index_p: pointer to a uint32_t to return the index for new entry
 * Returns    : fhw_tuple: 32bit index to refer to a flow in HW
 *------------------------------------------------------------------------------
 */
int crossbow_activate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in)
{
    BCM_HwAccelPrepend_t prepend = {.blog_p = blog_p, .size = 0};
    crossbow_flow_key_t flow_key;
    int ret;

    BCM_ASSERT(blog_p != BLOG_NULL);
    BCM_ASSERT(flow_index_p != NULL);

#if defined(CONFIG_BCM_FHW)
    *flow_index_p = FHW_TUPLE_INVALID;
#else
    *flow_index_p = BLOG_FLOW_HW_INVALID;
#endif

    __debug("\n::: crossbow_activate :::\n\n");
    __dump_blog(blog_p);

    crossbow_prepend_data(&prepend);

    if(prepend.size > CMDLIST_PREPEND_SIZE_MAX)
    {
        __logInfo("Invalid prepend data size, aborting flow creation: size %d", prepend.size);

        ret = CROSSBOW_CLASSIFIER_ERROR_INVALID;

        goto abort_activate;
    }

    if(BLOG_L2_FLOW(blog_p))
    {
        ret = crossbow_ucast_l2_activate(blog_p, &flow_key, &prepend);
        if(ret)
        {
            __logInfo("Could not crossbow_ucast_l2_activate");

            goto abort_activate;
        }
    }
    else
    {
        if(blog_p->rx.multicast)
        {
            ret = crossbow_mcast_activate(blog_p, &flow_key);
            if(ret)
            {
                __logInfo("Could not crossbow_mcast_activate");

                goto abort_activate;
            }
        }
        else
        {
            ret = crossbow_ucast_activate(blog_p, &flow_key, &prepend);
            if(ret)
            {
                __logInfo("Could not crossbow_ucast_activate");

                goto abort_activate;
            }
        }
    }

    crossbow_blog_g.activates++;
    crossbow_blog_g.active++;

    __debug("::: %s: flow_key <0x%08x>, cumm_activates <%u> :::\n\n",
            crossbow_rsb_flow_type_name(flow_key.flow_type),
            flow_key.u32, crossbow_blog_g.activates);

    *flow_index_p = flow_key.u32;

    return ret;

abort_activate:

    if(CROSSBOW_CLASSIFIER_ERROR_OVERFLOW(ret))
    {
        crossbow_blog_g.activate_overflows++;

        __logInfo("cumm_activate_overflows<%u>", crossbow_blog_g.activate_overflows);

        /* dedicated error code for hash collision */
        if (ret == CROSSBOW_CLASSIFIER_ERROR_FLOW_FULL)
            ret = -EKEYREJECTED;
        else
            ret = -ENOSPC;
    }
    else
    {
        crossbow_blog_g.activate_failures++;

        __logInfo("cumm_activate_failures<%u>", crossbow_blog_g.activate_failures);
        ret = -EINVAL;
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function   : crossbow_refresh
 * Description: This function is invoked to collect flow statistics
 * Parameters :
 *  fhw_tuple : 32bit index to refer to an Crossbow flow
 * Returns    : Total hits and octets on this connection.
 *------------------------------------------------------------------------------
 */
int crossbow_refresh(uint32_t fhw_tuple, uint32_t *packets_p, uint64_t *octets_p)
{
    crossbow_natc_stats_t stats;
    int ret;

    ret = crossbow_classifier_flow_stats_get((crossbow_flow_key_t)fhw_tuple, &stats);
    if(ret)
    {
        __logNotice("Could not get stats for fhw_tuple <0x%08x>", fhw_tuple);

        crossbow_blog_g.stats_failures++;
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
 * Function   : crossbow_reset_stats
 * Description: This function is invoked to reset stats for a flow
 * Parameters :
 *  fhw_tuple: 32bit index to refer to an Crossbow flow
 * Returns    : 0 on success.
 *------------------------------------------------------------------------------
 */
static int crossbow_reset_stats(uint32_t fhw_tuple)
{
    int ret;

    ret = crossbow_classifier_flow_stats_reset((crossbow_flow_key_t)fhw_tuple);
    if(ret)
    {
        __logError("Could not reset get stats for fhw_tuple <0x%08x>", fhw_tuple);
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function   : crossbow_deactivate
 * Description: This function is invoked when an Crossbow flow needs to be
 *              deactivated.
 * Parameters :
 *  fhw_tuple: 32bit index to refer to a flow in HW
 *  blog_p: pointer to a blog object (for multicast only)
 * Returns    : Remaining number of active ports (for multicast only)
 *------------------------------------------------------------------------------
 */
static int crossbow_deactivate(uint32_t fhw_tuple, uint32_t *packets_p,
                               uint64_t *octets_p, struct blog_t *blog_p)
{
    crossbow_flow_key_t flow_key;
    int ret;

    __debug("\n::: crossbow_deactivate :::\n\n");
    __dump_blog(blog_p);

    flow_key.u32 = fhw_tuple;

    /* Fetch last hit count */
    ret = crossbow_refresh(fhw_tuple, packets_p, octets_p);
    if(ret)
    {
        __logNotice("Could not crossbow_refresh");
    }

    if(BLOG_L2_FLOW(blog_p))
    {
        ret = crossbow_ucast_l2_deactivate(flow_key);
        if(ret)
        {
            goto abort_deactivate;
        }
    }
    else
    {
        if(blog_p->rx.multicast)
        {
            ret = crossbow_mcast_deactivate(flow_key);
            if(ret < 0)
            {
                goto abort_deactivate;
            }
        }
        else
        {
            ret = crossbow_ucast_deactivate(flow_key);
            if(ret)
            {
                goto abort_deactivate;
            }
        }
    }

    crossbow_blog_g.deactivates++;
    crossbow_blog_g.active--;

    __logDebug("::: %s: flow_key <0x%08x>, hits<%u>, bytes<%u>, cumm_deactivates<%u> :::\n",
               crossbow_rsb_flow_type_name(flow_key.flow_type),
               flow_key.u32, *packets_p, *octets_p, crossbow_blog_g.deactivates);

    return ret;

abort_deactivate:
    crossbow_blog_g.deactivate_failures++;

    return ret;
}

static int crossbow_update_bitmap(crossbow_flow_key_t flow_key, Blog_t *blog_p)
{
    uint32_t client_bitmap_p[CROSSBOW_FLOW_MCAST_BITMAP_SIZE_32];
    int ret = blog_copy_mcast_client_bitmap(blog_p->group_bitmap_idx, 
                                            client_bitmap_p, sizeof(client_bitmap_p)/4);

    if(!ret)
    {
        ret = crossbow_classifier_flow_bitmap_set(flow_key, client_bitmap_p);
    }

    return ret;
}

static int crossbow_update(BlogUpdate_t update, uint32_t fhw_tuple, Blog_t *blog_p)
{
    crossbow_flow_key_t flow_key;
    int ret = CROSSBOW_CLASSIFIER_ERROR_INVALID;

    __debug("\n::: crossbow_update :::\n\n");
    __debug("update %u, flow_key 0x%x\n", update, fhw_tuple);

    flow_key.u32 = fhw_tuple;

    switch(update)
    {
        case BLOG_UPDATE_DPI_QUEUE:
            ret = crossbow_classifier_flow_dpi_queue_set(flow_key,
                    blog_p->dpi_queue == BLOG_INVALID_UINT8 ?
                      CROSSBOW_DPI_BYPASS_QUEUE : blog_p->dpi_queue);
            break;

        case BLOG_UPDATE_BITMAP:
            ret = crossbow_update_bitmap(flow_key, blog_p);
            break;

        case BLOG_UPDATE_FWD_AND_TRAP:
            ret = crossbow_classifier_flow_fwd_trap_set(flow_key, blog_p->fwd_and_trap);
            break;

        case BLOG_UPDATE_BITMAP_FWD_AND_TRAP:
            ret = crossbow_update_bitmap(flow_key, blog_p);
            if(!ret)
            {
                ret = crossbow_classifier_flow_fwd_trap_set(flow_key, blog_p->fwd_and_trap);
            }
            break;

            // TODO for non-crossbow Crossbow
        case BLOG_UPDATE_SCOREINFO:
            __debug("BLOG_UPDATE_SCOREINFO: flow_key 0x%08x "
                    "score_key = 0x%04x, dcp_bitmask 0x%02x\n", 
                    flow_key.u32, blog_p->score_info.score_key.key,
                    blog_p->score_info.score_dcp_bitmask);

            ret = crossbow_classifier_flow_telemetry_set(flow_key,
                                                         blog_p->score_info.score_key.key,
                                                         blog_p->score_info.score_dcp_bitmask);
            break;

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
 * Function   : crossbow_clear
 * Description: This function is invoked when all entries pertaining to
 *              a tuple in Crossbow need to be cleared.
 * Parameters :
 *  tuple: FHW Engine instance and match index
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static int crossbow_clear(uint32_t fhw_tuple)
{
    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function   : crossbow_get_prepend
 * Description: This function is invoked to retrieve prepend data
 * Parameters :
 *  blog_p: pointer to a blog object
 *  prepend_p: return pointer to hold prepend data structure
 * Returns    : success
 *------------------------------------------------------------------------------
 */
static int crossbow_get_prepend(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p)
{
    __debug("\n::: crossbow_get_prepend :::\n\n");
    __debug("blog_p %p, Prepend_p %p\n", blog_p, prepend_p);

    prepend_p->blog_p = blog_p;
    return crossbow_prepend_data(prepend_p);
}

#endif /* CONFIG_BCM_FHW */

/*
 *------------------------------------------------------------------------------
 * Function   : crossbow_fc_bind
 * Description: Binds the Crossbow driver functions to the Flow Cache hooks.
 *------------------------------------------------------------------------------
 */
static void crossbow_fc_bind(void)
{
#if defined(CONFIG_BCM_FHW)
    if(!crossbow_blog_g.status)
    {
        FhwHwAccPrio_t prioIx = FHW_PRIO_0;
        FhwBindHwHooks_t hwHooks = {};
        /* Initialize HW Hooks - Start */
        hwHooks.activate_fn = (HOOKP232)crossbow_activate;
        hwHooks.deactivate_fn = (HOOK4PARM)(void*)crossbow_deactivate;
        hwHooks.update_fn = (HOOK3PARM)(void*)crossbow_update;
        hwHooks.refresh_fn = (HOOK3PARM)(void*)crossbow_refresh;
        hwHooks.add_host_mac_fn = (HOOKP)crossbow_add_host_mac;
        hwHooks.del_host_mac_fn = (HOOKP)crossbow_del_host_mac;
        hwHooks.refresh_pathstat_fn = (HOOK3PARM)(void*)crossbow_classifier_pathstat_get;
        hwHooks.reset_stats_fn =(HOOK32) crossbow_reset_stats;
        hwHooks.cap = ( (1<<HW_CAP_IPV4_UCAST) | (1<<HW_CAP_L2_UCAST) |
                        (1<<HW_CAP_IPV4_MCAST) | (1<<HW_CAP_PATH_STATS) );
        hwHooks.cap |= (1<<HW_CAP_IPV6_UCAST) | (1<<HW_CAP_IPV6_TUNNEL) | (1<<HW_CAP_IPV6_MCAST);
        hwHooks.max_ent = CROSSBOW_FLOW_MAX;
        hwHooks.max_hw_pathstat = CROSSBOW_PATHSTAT_TABLE_SIZE;
        /* Bind to fc HW layer for learning connection configurations dynamically */
        hwHooks.clear_fn = (HOOK32)crossbow_clear;
        hwHooks.get_prepend_fn = (HOOKP2)crossbow_get_prepend;
    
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

        crossbow_blog_g.status = 1;

        blog_unlock();

        bcm_print("Enabled Crossbow binding to Flow Cache\n");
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
 * Function   : crossbow_fc_unbind
 * Description: Clears all active Flow Cache associations with Crossbow.
 *              Unbind flow cache hooks.
 *------------------------------------------------------------------------------
 */
static void crossbow_fc_unbind(void)
{
#if defined(CONFIG_BCM_FHW)
    if(crossbow_blog_g.status)
    {
        FhwBindHwHooks_t hwHooks = {};
        FhwHwAccPrio_t prioIx = FHW_PRIO_0;

        /* Block flow-cache from packet processing and try to push the flows */
        blog_lock(); 

        /* Clear system wide active FlowCache associations, and disable learning. */

        crossbow_classifier_flow_delete_all();

        fhw_bind_hw(prioIx, &hwHooks);

        crossbow_blog_g.status = 0;

        blog_unlock();

        bcm_print("Disabled Crossbow binding to Flow Cache\n");
    }
    else
    {
        bcm_print("Already Disabled\n");
    }
#else
    bcm_print("Flow Cache is not built\n");
#endif
}

void crossbow_blog_status(struct seq_file *s)
{
    xbow_print(s, "CROSSBOW Status:\n"
              "\tAcceleration %s, Active <%u>, Max <%u>, IPv6 %s\n"
              "\tActivates           : %u\n"
              "\tActivate Overflows  : %u\n"
              "\tActivate Failures   : %u\n"
              "\tDeactivates         : %u\n"
              "\tDeactivate Failures : %u\n"
              "\tStatistics Failures : %u\n"
              "\tFlushes             : %u\n\n",
              (crossbow_blog_g.status == 1) ?  "Enabled" : "Disabled",
              crossbow_blog_g.active, CROSSBOW_FLOW_MAX,
              "Enabled",
              crossbow_blog_g.activates, crossbow_blog_g.activate_overflows,
              crossbow_blog_g.activate_failures, crossbow_blog_g.deactivates,
              crossbow_blog_g.deactivate_failures, crossbow_blog_g.stats_failures,
              crossbow_blog_g.flushes);

    cmdlist_print_stats(s);

    xbow_print(s, "\n");
}

/*******************************************************************************
 * Proc Interface
 *******************************************************************************/

static struct proc_dir_entry *status_proc_entry = NULL;

/*
 * Show function for status proc file
 */
static int status_proc_show(struct seq_file *s, void *v)
{
    crossbow_blog_status(s);
    return 0;
}

/*
 * Open function for status proc file
 */
static int status_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, status_proc_show, NULL);
}

/*
 * File operations for status proc file
 */
static const struct proc_ops status_proc_fops = {
    .proc_open    = status_proc_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize status proc interface
 */
static int status_proc_init(void)
{
    if (!crossbow_proc_dir) {
        __logError("Crossbow proc directory not available\n");
        return -ENOENT;
    }

    status_proc_entry = proc_create("blog", 0444, crossbow_proc_dir,
                                    &status_proc_fops);
    if (!status_proc_entry) {
        __logError("Failed to create /proc/crossbow/blog\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/blog\n");
    return 0;
}

/*
 * Cleanup status proc interface
 */
static void status_proc_exit(void)
{
    if (status_proc_entry) {
        remove_proc_entry("blog", crossbow_proc_dir);
        status_proc_entry = NULL;
    }
}

static int crossbow_blog_brcm_tag_info(Blog_t *blog_p, int *switch_port_p,
                                       int *switch_queue_p)
{
    __logError("Function not supported");

    return -1;
}

int crossbow_blog_construct(void)
{
    cmdlist_hooks_t cmdlist_hooks;

    memset(&crossbow_blog_g, 0, sizeof(crossbow_blog_t));

    cmdlist_hooks.ipv6_addresses_table_add = NULL;
    cmdlist_hooks.ipv4_addresses_table_add = crossbow_ucast_ipv4_addresses_table_add;
    cmdlist_hooks.brcm_tag_info = crossbow_blog_brcm_tag_info;

    cmdlist_bind(&cmdlist_hooks);

    crossbow_fc_bind();

    blog_tcp_ack_mflows_set_fn = crossbow_parser_tcp_pure_ack_set;
    crossbow_parser_tcp_pure_ack_set(blog_support_get_tcp_ack_mflows());

    /* Initialize proc interface */
    status_proc_init();

    return 0;
}

void crossbow_blog_destruct(void)
{
    /* Cleanup proc interface */
    status_proc_exit();

    blog_tcp_ack_mflows_set_fn = NULL;

    crossbow_fc_unbind();

    cmdlist_unbind();
}
