/*
* <:copyright-BRCM:2013-2018:proprietary:standard
* 
*    Copyright (c) 2013-2018 Broadcom 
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
 :>
*/

/*
 * rdpa_mcast_whitlist.c
 *
 *  Created on: September 28, 2018
 *      Author: wen.hsu
 */

#include <bdmf_dev.h>
#include <rdd.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include "rdpa_port_int.h"
#include "rdpa_mcast_whitelist.h"
#include "rdpa_mcast_whitelist_ex.h"
#include "rdpa_mcast_basic.h"
#include "rdpa_mcast_common.h"
#include "rdpa_common.h"
#include "rdd_iptv.h"

/***************************************************************************
 * mcast_whitelist object type
 **************************************************************************/

static struct bdmf_object *mcast_whitelist_object;
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
static rdpa_mcast_filter_method mcast_prefix_filter;
static rdpa_iptv_lookup_method mcast_whitelist_lookup_method;
#endif

/*
 * mcast_whitelist object callback funtions
 */

static int mcast_whitelist_pre_init(struct bdmf_object *mo)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    mcast_prefix_filter = rdpa_mcast_filter_method_ip;
    mcast_whitelist_lookup_method = iptv_lookup_method_group_ip_src_ip;
#endif
    return rdpa_mcast_whitelist_pre_init_ex();
}

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int mcast_whitelist_post_init(struct bdmf_object *mo)
{
    /* save pointer to the mcast_whitelist object */
    mcast_whitelist_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "mcast_whitelist");

#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    rdd_multicast_filter_cfg(mcast_prefix_filter);
    rdd_iptv_lkp_method_set(mcast_whitelist_lookup_method);
#endif
    return rdpa_mcast_whitelist_post_init_ex(mo);
}

static void mcast_whitelist_destroy(struct bdmf_object *mo)
{
    rdpa_mcast_whitelist_destroy_ex(mo);

#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    mcast_prefix_filter = rdpa_mcast_filter_method_none; 
#endif
    mcast_whitelist_object = NULL;
}

/** find mcast object */
static int mcast_whitelist_get(struct bdmf_type *drv, struct bdmf_object *owner,
                               const char *discr, struct bdmf_object **pmo)
{
    if (mcast_whitelist_object == NULL)
    {
        return BDMF_ERR_NOENT;
    }

    *pmo = mcast_whitelist_object;

    return 0;
}

static int mcast_attr_whitelist_lookup_method_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    rdpa_iptv_lookup_method *lookup_method = (rdpa_iptv_lookup_method *)val;

    *lookup_method = mcast_whitelist_lookup_method;
    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int mcast_attr_whitelist_lookup_method_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    rdpa_iptv_lookup_method new_lookup_method = *(rdpa_iptv_lookup_method *)val;

    if (mcast_whitelist_lookup_method == new_lookup_method)
        return 0; /* Nothing changed */

    rdd_iptv_lkp_method_set(new_lookup_method);
    mcast_whitelist_lookup_method = new_lookup_method;
#endif
    return 0;
}


static int mcast_attr_whitelist_prefix_filter_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    rdpa_mcast_filter_method *prefix_filter = (rdpa_mcast_filter_method *)val;

    *prefix_filter = mcast_prefix_filter;
    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int mcast_attr_whitelist_prefix_filter_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
#ifdef MCAST_WHITELIST_FLTR_LKUP_METHOD_SUPPORT
    rdpa_mcast_filter_method new_mcast_prefix_filter = *(rdpa_mcast_filter_method *)val;

    /* If nothing changed */
    if (mcast_prefix_filter == new_mcast_prefix_filter)
        return 0;

    if (new_mcast_prefix_filter == rdpa_mcast_filter_method_none)
        BDMF_TRACE_DBG("disabling mcast iptv filter, iptv traffic will be identified by GEM/LLID");
    else if (new_mcast_prefix_filter != rdpa_mcast_filter_method_ip)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Only none or IP prefixes are supported for HGU devices\n");

    rdd_multicast_filter_cfg(new_mcast_prefix_filter);

    /* Update object data */
    mcast_prefix_filter = new_mcast_prefix_filter;
#endif
    return 0;
}

/*  mcast_whitelist_info aggregate type */
struct bdmf_aggr_type mcast_whitelist_type = {
    .name = "mcast_whitelist", .struct_name = "rdpa_mcast_whitelist_t",
    .help = "Multicast Whitelist",
    .size = sizeof(rdpa_mcast_whitelist_t),
    .fields = (struct bdmf_attr[]) {
#if defined(BCM_PON_XRDP)
        { .name = "gr_mac", .help = "Group MAC address", .type = bdmf_attr_ether_addr, .size = sizeof(bdmf_mac_t),
            .offset = offsetof(rdpa_iptv_channel_key_t, mcast_group.mac)
        },
#endif
        { .name = "gr_ip", .help = "Group IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_mcast_whitelist_t, mcast_group.l3.gr_ip)
        },
        { .name = "src_ip", .help = "Source IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_mcast_whitelist_t, mcast_group.l3.src_ip)
        },
        { .name = "outer_vlan_id", .help = "Outer VLAN VID (0xFFF == *)", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_mcast_whitelist_t, vid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(mcast_whitelist_type);

/*  mcast_whitelist_stat aggregate type */
struct bdmf_aggr_type mcast_whitelist_stat_type =
{
    .name = "mcast_whitelist_stat", .struct_name = "rdpa_mcast_whitelist_stat_t",
    .help = "Mulicast Whitelist Overall Statistics",
    .size = sizeof(rdpa_mcast_whitelist_stat_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "received_pkt", .help = "Received packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_mcast_whitelist_stat_t, rx_pkt),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "received_byte", .help = "Received bytes", .size = sizeof(uint64_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_mcast_whitelist_stat_t, rx_byte),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "dropped_pkt", .help = "dropped packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_mcast_whitelist_stat_t, dropped_pkt),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "dropped_byte", .help = "dropped byte", .size = sizeof(uint64_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_mcast_whitelist_stat_t, dropped_byte),
            .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(mcast_whitelist_stat_type);

static int mcast_whitelist_port_enabled_index_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
    uint32_t size)
{
    bdmf_index rdd_vport;
    port_drv_priv_t *port;

    if (!bdmf_attr_type_is_numeric(ad->index_type))
        return BDMF_ERR_PARM;

    rdd_vport = *(bdmf_index *)val;

    if ((unsigned long)rdd_vport >= PROJ_DEFS_NUMBER_OF_VPORTS || !port_objects[rdd_vport])
        return BDMF_ERR_NOENT;

    port = (port_drv_priv_t *)bdmf_obj_data(port_objects[rdd_vport]);

    snprintf(sbuf, size, "%s", port->name);
    return 0;
}

static int mcast_whitelist_port_enabled_s_to_index(struct bdmf_object *mo, struct bdmf_attr *ad, const char *val, void *ibuf, uint32_t size)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port;

    if (rdpa_port_get(val, &port_obj))
    {
        return BDMF_ERR_NOENT;
    }

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
    bdmf_put(port_obj);

    *(bdmf_number *)ibuf = (bdmf_number)PORT_OBJECT_VPORT_GET(port);

    return 0;
}

/* Object attribute descriptors */
static struct bdmf_attr mcast_whitelist_attrs[] = {
    { .name = "entry", .help = "Multicast whitelist entry",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "mcast_whitelist", .array_size = RDPA_MCAST_MAX_WHITELIST,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = mcast_attr_whitelist_read_ex, .find = mcast_attr_whitelist_find_ex,
        .add = mcast_attr_whitelist_add_ex, .del = mcast_attr_whitelist_delete_ex,
        .is_field_visible = is_mcast_key_field_visible,
    },
    { .name = "port_enable", .help = "Multicast whitelist port enable",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .array_size = PROJ_DEFS_NUMBER_OF_VPORTS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_RANGE_CHECK,
        .read = mcast_attr_whitelist_enable_port_read_ex,
        .index_to_s = mcast_whitelist_port_enabled_index_to_s,
        .s_to_index = mcast_whitelist_port_enabled_s_to_index,
    },
    { .name = "stat", .help = "Multicast whitelist statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_MCAST_MAX_WHITELIST,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT,
        .read = mcast_attr_whitelist_stats_read_ex
    },
    { .name = "global_stat", .help = "Multicast whitelist global statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "mcast_whitelist_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT,
        .size = sizeof(rdpa_mcast_whitelist_stat_t),
        .read = mcast_attr_whitelist_global_stat_read_ex
    },
    { .name = "lookup_method", .help = "IPTV Lookup Method",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_lookup_method_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .size = sizeof(rdpa_iptv_lookup_method),
        .read = mcast_attr_whitelist_lookup_method_read,
        .write = mcast_attr_whitelist_lookup_method_write
    },
    { .name = "mcast_prefix_filter", .help = " Multicast Prefix Filtering Method",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_mcast_prefix_filter_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_mcast_filter_method),
        .read = mcast_attr_whitelist_prefix_filter_read,
        .write = mcast_attr_whitelist_prefix_filter_write
    },
    BDMF_ATTR_LAST
};


static int mcast_whitelist_drv_init(struct bdmf_type *drv);
static void mcast_whitelist_drv_exit(struct bdmf_type *drv);

struct bdmf_type mcast_whitelist_drv = {
    .name = "mcast_whitelist",
    .parent = "system",
    .description = "Multicast Whitelist Manager",
    .drv_init = mcast_whitelist_drv_init,
    .drv_exit = mcast_whitelist_drv_exit,
    .pre_init = mcast_whitelist_pre_init,
    .post_init = mcast_whitelist_post_init,
    .destroy = mcast_whitelist_destroy,
    .get = mcast_whitelist_get,
    .extra_size = sizeof(mcast_whitelist_drv_priv_t),
    .aattr = mcast_whitelist_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_mcast_whitelist, mcast_whitelist_drv);

/* Init module. Cater for GPL layer */
static int mcast_whitelist_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_mcast_whitelist_drv = rdpa_mcast_whitelist_drv;
    f_rdpa_mcast_whitelist_get = rdpa_mcast_whitelist_get;
#endif

    return 0;
}

/* Exit module. Cater for GPL layer */
static void mcast_whitelist_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_mcast_whitelist_drv = NULL;
    f_rdpa_mcast_whitelist_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get mcast whitelist object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_mcast_whitelist_get(bdmf_object_handle *_obj_)
{
    if (!mcast_whitelist_object || mcast_whitelist_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;

    bdmf_get(mcast_whitelist_object);

    *_obj_ = mcast_whitelist_object;

    return 0;
}


