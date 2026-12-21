/*
* <:copyright-BRCM:2025:proprietary:standard
* 
*    Copyright (c) 2025 Broadcom 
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

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdd_tunnels_parsing.h"

uint32_t tunnel_ip_flows_num;

/* Tunnel ip object private data */
typedef struct {
    bdmf_index index;           /**< tunnel index */
    uint32_t ref_cnt;           /**< Reference count */
    rdpa_tunnel_ip_cfg_t cfg;   /**< Tunnel IP Configuration */
} tunnel_ip_drv_priv_t;

static struct bdmf_object *tunnel_ip_objects[RDPA_MAX_TUNNELS];

int  _rdpa_tunnel_ip_ref_count_increase(struct bdmf_object *mo)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    tunnel->ref_cnt++;
    return 0;
}

int  _rdpa_tunnel_ip_ref_count_decrease(struct bdmf_object *mo)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    tunnel->ref_cnt--;
    return 0;
}

static int tunnel_ip_pre_init(struct bdmf_object *mo)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    tunnel->index = BDMF_INDEX_UNASSIGNED; /* unassigned */
    return 0;
}

static void _tunnel_rdd_update_cfg(tunnel_ip_drv_priv_t *tunnel)
{
    uint32_t local_ip;

    if (tunnel->cfg.local_ip.family == bdmf_ip_family_ipv4)
        local_ip = tunnel->cfg.local_ip.addr.ipv4;
    else
    {
        rdd_crc_ipv6_addr_calc(&tunnel->cfg.local_ip, &local_ip);
    }
    if (local_ip != 0)
        RDD_BYTES_4_BITS_WRITE_G(local_ip, RDD_TUNNEL_DST_IP_LKP_TABLE_ADDRESS_ARR, tunnel->index);
    RDD_TUNNEL_ENTRY_IP_FAMILY_WRITE_G(tunnel->cfg.local_ip.family, RDD_TUNNEL_TABLE_ADDRESS_ARR, tunnel->index);
#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
    RDD_TUNNEL_ENTRY_L2TP_HEADER_SIZE_WRITE_G(tunnel->cfg.l2tp_header_size, RDD_TUNNEL_TABLE_ADDRESS_ARR, tunnel->index);
#endif
}

static int tunnel_ip_post_init(struct bdmf_object *mo)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    if (tunnel->index < 0)
    {
        int i;

        for (i = 0; i < RDPA_MAX_TUNNELS; i++)
        {
            if (!tunnel_ip_objects[i])
            {
                tunnel->index = i;
                break;
            }
        }
    }
    if ((unsigned)tunnel->index >= RDPA_MAX_TUNNELS)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many tunnels or index %ld is out of range\n", tunnel->index);

    snprintf(mo->name, sizeof(mo->name), "tunnel, index=%ld", tunnel->index);
    if (tunnel_ip_objects[tunnel->index])
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "%s already exists\n", mo->name);

    _tunnel_rdd_update_cfg(tunnel);

    tunnel->ref_cnt = 0;
    tunnel_ip_objects[tunnel->index] = mo;
    return 0;
}

static void tunnel_ip_destroy(struct bdmf_object *mo)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    if ((unsigned)tunnel->index >= RDPA_MAX_TUNNELS || tunnel_ip_objects[tunnel->index] != mo)
    {
        bdmf_trace("Failed to remove tunnel, index %d\n", (int)tunnel->index);
        return;
    }

    if (tunnel->ref_cnt)
    {
        bdmf_trace("Failed to remove tunnel, index %d, reference counter %d\n", (int)tunnel->index, tunnel->ref_cnt);
        return;
    }

    RDD_BYTES_4_BITS_WRITE_G(CAM_LKP_EMPTY_ENTRY, RDD_TUNNEL_DST_IP_LKP_TABLE_ADDRESS_ARR, tunnel->index);
    tunnel_ip_objects[tunnel->index] = NULL;
}

static int tunnel_ip_attr_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);

    tunnel->cfg = *(rdpa_tunnel_ip_cfg_t *)val;

    if (mo->state == bdmf_state_active)
    {
        _tunnel_rdd_update_cfg(tunnel);
    }
    return 0;
}

/* tunnel attribute access */
static int tunnel_ip_attr_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    tunnel_ip_drv_priv_t *tunnel = (tunnel_ip_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tunnel_ip_cfg_t *tunnel_cfg = (rdpa_tunnel_ip_cfg_t *)val;

    *tunnel_cfg = tunnel->cfg;
    return 0;
}


/*  tunnel_cfg aggregate type */
static struct bdmf_aggr_type tunnel_ip_cfg_type =
{
    .name = "tunnel_ip_cfg", .struct_name = "rdpa_tunnel_ip_cfg_t",
    .help = "Tunnel IP Config",
    .size = sizeof(rdpa_tunnel_ip_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "local_ip", .help = "Ip source address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_tunnel_ip_cfg_t, local_ip),
        },
#if defined(CONFIG_RNR_L2TP_HW_ACCEL_4GEN)
        { .name = "l2tp_header_size", .help = "L2TP header size", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_tunnel_ip_cfg_t, l2tp_header_size),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tunnel_ip_cfg_type);

static struct bdmf_attr tunnel_ip_attrs[] = {
    { .name = "index", .help = "Tunnel Index", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .size = sizeof(bdmf_index), .offset = offsetof(tunnel_ip_drv_priv_t, index)
    },
    { .name = "cfg", .help = "Tunnel IP Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tunnel_ip_cfg",
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .offset = offsetof(tunnel_ip_drv_priv_t, cfg),
        .read = tunnel_ip_attr_cfg_read, .write = tunnel_ip_attr_cfg_write,
    },
    { .name = "ref_cnt", .help = "Reference count", .type = bdmf_attr_number,
      .flags = BDMF_ATTR_READ,
      .size = sizeof(uint32_t), .offset = offsetof(tunnel_ip_drv_priv_t, ref_cnt)
    },
    BDMF_ATTR_LAST
};


static int tunnel_ip_drv_init(struct bdmf_type *drv);
static void tunnel_ip_drv_exit(struct bdmf_type *drv);

static struct bdmf_type tunnel_ip_drv = {
    .name = "tunnel_ip",
    .parent = "system",
    .description = "Tunnel Local IP",
    .drv_init = tunnel_ip_drv_init,
    .drv_exit = tunnel_ip_drv_exit,
    .pre_init = tunnel_ip_pre_init,
    .post_init = tunnel_ip_post_init,
    .destroy = tunnel_ip_destroy,
    .extra_size = sizeof(tunnel_ip_drv_priv_t),
    .aattr = tunnel_ip_attrs,
    .max_objs = RDPA_MAX_TUNNELS,
};
DECLARE_BDMF_TYPE(rdpa_tunnel_ip, tunnel_ip_drv);

/* Init/exit module. Cater for GPL layer */
static int tunnel_ip_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tunnel_ip_drv = rdpa_tunnel_ip_drv;
    f_rdpa_tunnel_ip_get = rdpa_tunnel_ip_get;
#endif
    return 0;
}

static void tunnel_ip_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tunnel_ip_drv = NULL;
    f_rdpa_tunnel_ip_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get tunnel object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_tunnel_ip_get(bdmf_number index, bdmf_object_handle *_obj_)
{
    if ((unsigned)index >= RDPA_MAX_TUNNELS)
        return BDMF_ERR_RANGE;

    *_obj_ = tunnel_ip_objects[index];
    if (!(*_obj_)) 
        return BDMF_ERR_NOENT;
    return 0;
}

