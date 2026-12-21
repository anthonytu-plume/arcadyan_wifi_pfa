/*
* <:copyright-BRCM:2013-2015:proprietary:standard
*
*    Copyright (c) 2013-2015 Broadcom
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

#ifndef _RDPA_EGRESS_TM_INLINE_H_
#define _RDPA_EGRESS_TM_INLINE_H_

#include "rdpa_int.h"
#include "rdpa_port_int.h"
#include "rdpa_egress_tm.h"
#include "rdpa_tcont_ex.h"
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
#include "rdpa_xtm_ex.h"
#include "rdpa_ag_xtm.h"
#include "rdpa_ag_xtmchannel.h"
#include "rdpa_ag_xtmflow.h"
#endif
#if IS_ENABLED(CONFIG_BCM_DPI_QOS) || IS_ENABLED(CONFIG_BCM_KQOE)
#define SUPPORT_US_SQ 1
#include <linux/kqoe.h>
#include "us_sq.h"
#endif
#if (CHIP_VER >= RDP_GEN_100)
#include "drv_tm_global.h"
#else
#define TM_PCK_MODE_OVH_MAX_VAL                          63
#define TM_PCK_MODE_OVH_MIN_VAL                          -64
#endif

#define TM_QUEUE_HASH_SIZE (2 * RDPA_MAX_US_RATE_CONTROLLERS * 8)

#define BURST_SIZE_MULTIPLIER  100

/* Max number of DS rate controllers */
#define RDPA_MAX_DS_RATE_CONTROLLERS    RDD_RATE_LIMITER_DISABLED

#define RDPA_MAX_SERVICE_QUEUES         32

#if (CHIP_VER < RDP_GEN_100)
/* Currently in DS there is no channel as such. Rate controller represents channel */

#define RDPA_MAX_DS_CHANNELS            (RDPA_MAX_DS_RATE_CONTROLLERS + 1)
#define RDPA_DS_SERVICE_Q_CHANNEL       (RDPA_MAX_DS_CHANNELS - 1)
#else
#define RDPA_MAX_DS_CHANNELS            (MAX((RDPA_MAX_DS_RATE_CONTROLLERS + 1), (RDPA_DS_CHANNEL_LAST + 1)))
#define RDPA_DS_SERVICE_Q_CHANNEL       RDPA_DS_CHANNEL_SERVICE_Q
#endif

/* TODO - ideally use channel 0 and size 0, but we share the hash*/

#define drop_alg_is_red(cfg) \
    (cfg->drop_alg == rdpa_tm_drop_alg_red || cfg->drop_alg == rdpa_tm_drop_alg_wred)

#if (CHIP_VER < RDP_GEN_100)
typedef struct tm_queue_hash_entry
{
    /* entry key */
    uint32_t dir_channel;                                 /* Direction+channel */
    uint32_t queue_id;                                    /* arbitrary queue_id (RDPA-level identifier) */
    int queue_index;                                      /* queue index in egress_tm */
    int rdp_queue_index;                                  /* QM/RDD queue index */
    int16_t rc_id;                                        /* rdd rate controller index */
    int16_t sched_weight;                                 /* queue weight for WRR scheduling */

    SLIST_ENTRY(tm_queue_hash_entry) list;                /* list of entries sharing the same hash index */
} tm_queue_hash_entry_t;
#else
typedef int tm_queue_hash_entry_t;
#endif

/* Channel context - 1 per channel */
typedef struct tm_channel
{
    int16_t channel_id;                                   /* Channel index in RDD (wan channel + tcont or lan emac) */
    rdpa_port_type port_type;
    int16_t rc_id;                                        /* rdd rate controller index */
#ifndef TM_C_CODE    
    uint8_t tm_id;                                        /* ds tm index */
    rdpa_traffic_dir dir;                                 /* Traffic direction - convenience copy */
#else
    tm_identifier_e tm_identity;                          /* specifie TM core to configure*/
#endif
    channel_attr attr;                                    /* channel attributes */
    int16_t sched_id;                                     /* Scheduler id */
    int16_t sched_mode;                                   /* RDD-level scheduling mode */
    rdpa_tm_rl_rate_mode rl_rate_mode;                    /* rate mode */
    uint32_t rc_mask;                                     /* bit mask of all RCs used by egress_tm hierarchy */
    bdmf_boolean res_allocated;                           /* RDD resource assigned */
    bdmf_boolean enable;                                  /* 1=channel enabled */
    struct bdmf_object *owner;                            /* Channel owner */
    struct bdmf_object *egress_tm;                        /* Egress_tm object bound to the channel */
    struct bdmf_object *orl_tm;                           /* ORL reference */
#if (CHIP_VER < RDP_GEN_100)
    STAILQ_HEAD(tm_qtm_ctl_head, tm_qtm_ctl) qtm_ctls;    /* Q-level TM context list head */
#endif
  bdmf_index coupled_queue_index;                       /* L4S: indicate LQ queue_index if during CQ/lQ queue pair creation */
} tm_channel_t;

/* DDR queue descriptor for PD offload */
typedef struct {
    uint32_t size;  /* queue max size */
    void *addr;     /* pointer to allocated memory */
} pd_offload_ddr_queue_t;

#if (CHIP_VER < RDP_GEN_100)
/* Q-level scheduling context - 1 per channel per queue-level egress_tm object (1 per RC) */
typedef struct tm_qtm_ctl
{
    int16_t rc_id;                                              /* rdd rate controller index */
#ifndef TM_C_CODE  
    uint8_t tm_id;                                              /* tm index */
#endif
    rdpa_tm_rl_rate_mode rl_rate_mode;                          /* rate mode */
    int16_t sched_index_in_upper;                               /* "Slot" index in upper-level scheduler.*/
    int16_t sched_id;                                           /* Scheduler id */
    int16_t sched_mode;                                         /* RDD-level scheduling mode */
    uint32_t sched_weight;                                      /* Weight in WRR upper-level scheduler. */
    bdmf_boolean queue_configured[RDPA_MAX_EGRESS_QUEUES];      /* true for queues that are configured in RDD */
    bdmf_boolean res_allocated;                                 /* RDD resource assigned */
    tm_queue_hash_entry_t hash_entry[RDPA_MAX_EGRESS_QUEUES];   /* per-queue queue hash entry */
    tm_channel_t *channel;                                      /* channel reference */
    rdpa_tm_queue_cfg_t queue_cfg[RDPA_MAX_EGRESS_QUEUES];      /* per-queue queue config reference */
    struct bdmf_object *egress_tm;                              /* Egress_tm object reference */
    STAILQ_ENTRY(tm_qtm_ctl) list;                              /* rate_ctl list pointer - maintained per channel */
    pd_offload_ddr_queue_t wan_tx_ddr_queue[RDPA_MAX_EGRESS_QUEUES];        /* DDR queue descriptor */
} tm_qtm_ctl_t;

struct tm_queue_hash_head {
    struct tm_queue_hash_entry *slh_first;	/* first element */
};

extern bdmf_fastlock tm_hash_lock_irq;
extern struct tm_queue_hash_head tm_queue_hash[TM_QUEUE_HASH_SIZE];

#endif /*(CHIP_VER < RDP_GEN_100)*/

#ifndef __KERNEL__
static inline uint32_t rol32(uint32_t n, int bits)
{
    return (n << bits) | (n >> (32 - bits));
}
#endif

/* Make dir_channel given channel and dir */
static inline uint32_t egress_tm_dir_channel(rdpa_traffic_dir dir, int16_t channel)
{
    return ((uint32_t)dir << 16) | (uint32_t)channel;
}

#if (CHIP_VER < RDP_GEN_100) /* not applicable to GSU-based TM devices */

#define egress_tm_get_queue_dir(dir_channel) ((rdpa_traffic_dir)(dir_channel >> 16))
#define egress_tm_get_queue_channel(dir_channel) ((int16_t)(dir_channel & 0xffff))


/* hash function */
static inline int egress_tm_hash_func(uint32_t dir_channel, uint32_t queue_id)
{
    uint32_t hash = 0xdeadbeef;
    dir_channel += hash;
    hash -= rol32(queue_id, 14);
    queue_id ^= dir_channel;
    queue_id -= rol32(dir_channel, 25);
    hash ^= queue_id;
    hash -= rol32(queue_id, 16);
    return hash % TM_QUEUE_HASH_SIZE;
}

/* check if queue id in the limits, in order to prevent memory leak/access crash*/
static inline bdmf_error_t is_queue_id_shortcut_valid(uint32_t queue_id)
{
    return queue_id >= RDPA_TM_MAX_SCHED_ELEMENTS * RDPA_MAX_EGRESS_QUEUES ? 0 : 1;
}

extern tm_queue_hash_entry_t *ds_hash_index_get(uint32_t channel, uint32_t queue_id);
extern tm_queue_hash_entry_t *us_hash_index_get(uint32_t channel, uint32_t queue_id);


/* Find hash entry. Returns hash entry address or NULL if not found */
static inline tm_queue_hash_entry_t *egress_tm_hash_get(uint32_t dir_channel, uint32_t queue_id)
{
    /**********************************************************************************/
    /* uint32_t dir_channel                                                           */
    /*     dir     = (dir_channel >> 16) & 0xFFFF; = rdpa_dir_ds(0) or rdpa_dir_us(1) */
    /*     channel = (dir_channel >>  0) & 0xFFFF;                                    */
    /**********************************************************************************/
    struct tm_queue_hash_entry *entry;
    unsigned long flags;
    int index;

    if (likely(is_queue_id_shortcut_valid(queue_id)))
    {
        uint32_t channel = egress_tm_get_queue_channel(dir_channel);

        if ((egress_tm_get_queue_dir(dir_channel) == rdpa_dir_us) && (channel < RDPA_MAX_US_CHANNELS))
            return us_hash_index_get(channel, queue_id);
        else if ((egress_tm_get_queue_dir(dir_channel) == rdpa_dir_ds) && (channel < RDPA_MAX_DS_CHANNELS))
            return ds_hash_index_get(channel, queue_id);
    }

    index = egress_tm_hash_func(dir_channel, queue_id);
    bdmf_fastlock_lock_irq(&tm_hash_lock_irq, flags);

    SLIST_FOREACH(entry, &tm_queue_hash[index], list)
    {
        if (entry->dir_channel == dir_channel && entry->queue_id == queue_id)
            break;
    }

    bdmf_fastlock_unlock_irq(&tm_hash_lock_irq, flags);

    return entry;
}

/* return egress_tm structure containing hash entry */
static inline tm_qtm_ctl_t *egress_tm_hash_entry_container(tm_queue_hash_entry_t *entry)
{
    return (tm_qtm_ctl_t *)((long)entry - offsetof(tm_qtm_ctl_t, hash_entry[entry->queue_index]));
}

/* Get hash entry by dir, channel */
static inline tm_queue_hash_entry_t *egress_tm_hash_get_by_dir_channel_queue(rdpa_traffic_dir dir, int channel, uint32_t queue_id)
{
    uint32_t dir_channel = egress_tm_dir_channel(dir, channel);
    tm_queue_hash_entry_t *entry = egress_tm_hash_get(dir_channel, queue_id);
    return entry;
}

/* get RDD parameters given direction, channel and queue_id.
 * Returns 0 if OK, BDMF_ERR_NOENT if failure
 * can modify channel. Initial and "real" channel can be different for EPON
 */
static inline int _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_traffic_dir dir, int *channel, uint32_t queue_id,
    int *rc_id, int *queue)
{
    tm_queue_hash_entry_t *entry;
    tm_qtm_ctl_t *rate_ctl;
#if defined(SUPPORT_US_SQ)
    rdpa_tm_queue_cfg_t *queue_cfg;
#endif

#if defined(SUPPORT_US_SQ)
retry:
#endif
    entry = egress_tm_hash_get_by_dir_channel_queue(dir, *channel, queue_id);
    if (!entry)
        return BDMF_ERR_NOENT;

    rate_ctl = egress_tm_hash_entry_container(entry);
#if defined(SUPPORT_US_SQ)
    queue_cfg = &rate_ctl->queue_cfg[entry->queue_index];
#endif

#if defined(SUPPORT_US_SQ)
    if (queue_cfg->best_effort &&
        queue_id != (EG_PRIO_NORMAL + XRDP_US_SQ_OFFSET))
    {
        queue_id = EG_PRIO_NORMAL + XRDP_US_SQ_OFFSET;
        goto retry;
    }
#endif
    *rc_id = rate_ctl->sched_id;

    *queue = entry->rdp_queue_index;
    *channel = rate_ctl->channel->channel_id;

    return 0;
}

static inline int egress_tm_queue_id_info_get(rdpa_traffic_dir dir, int channel, uint32_t queue_id, queue_info_t *queue_id_info)
{
    int rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, &channel, queue_id, &queue_id_info->rc_id, &queue_id_info->queue);

    if (!rc)
    {
        queue_id_info->channel = channel;
    }

    return rc;
}

static inline int _rdpa_egress_tm_wan_flow_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, int wan_flow, uint32_t queue_id,
    int *channel, int *rc_id, int *queue)
{
    uint8_t tm_dir = port_mapping_tm_index_get(port_type, port_index);
    rdpa_traffic_dir dir = (rdpa_traffic_dir)tm_dir;
    int rc;

    switch (port_type)
    {
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        /* Find xtmchannel by xtmflow. */
        rc = rdpa_xtm_flow_id_to_channel_id(wan_flow, channel);
        break;
#endif
#if defined(CONFIG_BCM_TCONT)
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_hsp:
        /* Find tcont by GEM/wan_flow. channel is tcont->channel */
        rc = rdpa_gem_flow_id_to_tcont_channel_id(wan_flow, channel);
        break;
#endif
#if defined(EPON)
    case rdpa_port_epon:
    case rdpa_port_xepon:
        /* Find channel by wan_flow and queue id. */
        rc = rdpa_llid_queue_id_to_channel_id(wan_flow, queue_id, channel);
        break;
#endif
    case rdpa_port_emac:
        if (port_index >= RDP_NUM_OF_LAN_PORTS || !PORT_MAPPING_ENTRY_IS_VALID(port_index))
        {
            rc = BDMF_ERR_INTERNAL;
            BDMF_TRACE_ERR("[%s] Invalid port_index %d\n", __FUNCTION__, port_index);
        }
        else
        {
            *channel = port_index;
            rc = 0;
        }
        break;
    default:
        rc = 0;
        *channel = wan_flow;
        break;
    }

    /* coverity[dead_error_line:SUPPRESS] */
    if (rc)
        return rc;

    return _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, channel, queue_id, rc_id, queue);
}

static inline int _rdpa_egress_tm_lan_port_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, uint32_t queue_id, int *rc_id, int *queue)
{
    int channel = port_mapping_channel_get(port_type, port_index);
    uint8_t tm_dir = port_mapping_tm_index_get(port_type, port_index);
    rdpa_traffic_dir dir = (rdpa_traffic_dir)tm_dir;

    return _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, &channel, queue_id, rc_id, queue);
}

#else /* GSU based implementation below - to be completed */

#define RDPA_MAX_CHANNELS       (RDPA_MAX_US_CHANNELS + RDPA_MAX_DS_CHANNELS)
#define RDPA_QUEUE_ID_RANGE     1280
#define GSU_QUEUE_PAGE_BITS     6
#define GSU_QUEUE_PAGE_SIZE     (1 << GSU_QUEUE_PAGE_BITS)
#define GSU_QUEUE_NUM_PAGES     (RDPA_QUEUE_ID_RANGE >> GSU_QUEUE_PAGE_BITS)
extern uint32_t *gsu_db_queue_id[RDPA_MAX_CHANNELS][GSU_QUEUE_NUM_PAGES];  /* Store the associated GSU queue index dependent on the <global_channel_id> and the RDPA <queue_id> */
                                                                           /* <global_channel_id> = <channel_id>                           if US channel                        */
                                                                           /*                     = <channel_id> + RDPA_MAX_US_CHANNELS    if DS channel                        */
                                                                           /* Two-level page table: pages of GSU_QUEUE_PAGE_SIZE entries allocated on first use.                */

static inline uint32_t _gsu_db_queue_id_get(int ch, uint32_t qid)
{
    uint32_t *page = gsu_db_queue_id[ch][qid >> GSU_QUEUE_PAGE_BITS];
    return page ? page[qid & (GSU_QUEUE_PAGE_SIZE - 1)] : DRV_NO_DATA;
}

static int _rdpa_egress_tm_dir_channel_get_tmgroup(rdpa_traffic_dir dir, int channel_id, int *tmgroup_id, int *global_channel_id)
{
    int max_channels = RDPA_MAX_US_CHANNELS;
    int rc           = BDMF_ERR_OK;

    *tmgroup_id        = DRV_NO_DATA;
    *global_channel_id = channel_id;

    /* Determine global_channel_id */
    if (dir == rdpa_dir_ds)
    {
        max_channels        = RDPA_MAX_DS_CHANNELS;
        *global_channel_id += RDPA_MAX_US_CHANNELS;
    }

    if ((channel_id < 0) || (channel_id >= max_channels))
    {
        *global_channel_id = DRV_NO_DATA;
        BDMF_TRACE_ERR("ERROR: Out of range channel_id = %d [0:%d] - dir = %d\n", channel_id , max_channels - 1, dir);
        return BDMF_ERR_RANGE;
    }

    /* Determine tmgroup_id */
    if (dir == rdpa_dir_ds)
    {
        int index = channel_id;                                     /* If rdpa_emac, channel_id gets the same value than port index */
        if (channel_id == RDPA_DS_CHANNEL_SERVICE_Q)
            *tmgroup_id = TMGROUP_SERVICE_Q;
        else if ((RDPA_DS_CHANNEL_CPU_RX_FIRST <= channel_id) && (channel_id <= RDPA_DS_CHANNEL_CPU_RX_LAST))
            *tmgroup_id = TMGROUP_CPU0;
        else if ((RDPA_DS_CHANNEL_LAN_FIRST <= channel_id) && (channel_id <= RDPA_DS_CHANNEL_LAN_LAST) && (RDPA_PORT_ALL_EMACS & (1 << index)))
            *tmgroup_id = port_mapping_vport_get(rdpa_port_emac, index);
    }
#ifdef CONFIG_BCM_TCONT
    else
    {
        /* JB FIXME in case of Active Ethernet */
        int tcont_id = rdpa_tcont_channel_id_to_tcont_id(channel_id);

        if (tcont_id != DRV_NO_DATA)
            *tmgroup_id = port_mapping_vport_get(rdpa_port_gpon, 0);
    }
#endif

    if (*tmgroup_id == DRV_NO_DATA)
    {
        BDMF_TRACE_ERR("ERROR: No mapping to any tmgroup_id - [dir:channel_id] = [ %d %d ]\n", dir, channel_id);
        rc = BDMF_ERR_INTERNAL;
    }

    return rc;
}
            
/* get RDD parameters given direction, channel_id and queue_id.
 * Returns 0 if OK, BDMF_ERR_NOENT if failure
 * can modify channel_id. Initial and "real" channel_id can be different for EPON
 */
static inline int _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_traffic_dir dir, int *channel_id, uint32_t queue_id, int *rc_id, int *queue)
{
    /*****************************************************************/
    /* Inputs: rdpa_traffic_dir dir                                  */
    /*         int             *channel_id  - Value won't be changed */ 
    /*         uint32_t         queue_id                             */
    /*****************************************************************/
    int       tmgroup_id;
    int       global_channel_id = 0;    /* coverity: force a default init as coverity is not able to detect
                                         * that the variable is always initialised in a static function call below */
    int       qm_id       = QM_DS;      /* There is only one QM - The one used is QM_DS as it is the first one starting from the base address */
    uint32_t  qm_queue_address;
    uint32_t  db_queue_id = DRV_NO_DATA;
    int       rc          = BDMF_ERR_OK;

    /* Default return values */
    *queue  = -1;
    *rc_id  = -1;
    if (queue_id >= RDPA_QUEUE_ID_RANGE)
    {
        BDMF_TRACE_ERR("ERROR: Out of range queue_id   = %d [0:%d] - dir = %d\n", queue_id, RDPA_QUEUE_ID_RANGE - 1, dir);
        rc = BDMF_ERR_RANGE;
    }

    rc = rc ? rc : _rdpa_egress_tm_dir_channel_get_tmgroup(dir, *channel_id, &tmgroup_id, &global_channel_id);
    
    if (!rc)
        db_queue_id = _gsu_db_queue_id_get(global_channel_id, queue_id);

    if (rc || (db_queue_id == DRV_NO_DATA))
    {
        if (db_queue_id == DRV_NO_DATA)
        {
            BDMF_TRACE_ERR("ERROR: [dir:channel_id:queue_id] = [ %d %d %d] <> queue[gbl_channel_id:queue_id] = [ %d %d ] - Queue not found - ALARM\n",
                dir, *channel_id, queue_id, global_channel_id, queue_id);
            rc = BDMF_ERR_PARM;
        }

        return rc;
    }

    /* Get the address for the queue characterized by [tmgroup_id:db_queue_id] */
    rc = tm_global_get_qm_queue_address(tmgroup_id, qm_id, db_queue_id, TM_ADDRESS_GLOBAL, &qm_queue_address);
    if (rc)
    {
        BDMF_TRACE_ERR("ERROR: Queue not found - [tmgroup_id:db_queue_id] = [ %2d %5d ] - ALARM\n", tmgroup_id, db_queue_id);
        return BDMF_ERR_PARM;
    }

    *queue = (int)qm_queue_address;
#ifdef DRV_TM_TREE_DBG
    bdmf_session_print(NULL, "_rdpa_egress_tm_dir_channel_queue_to_rdd: [dir:channel_id:queue_id] = [ %1d %3d %4d ] ==> queue = 0x%8x (qm_queue_address = 0x%8x)\n",
        dir, *channel_id, queue_id, *queue, qm_queue_address);
#endif

    return 0;
}

static inline int egress_tm_queue_id_info_get(rdpa_traffic_dir dir, int channel, uint32_t queue_id, queue_info_t *queue_id_info)
{
    int rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, &channel, queue_id, &queue_id_info->rc_id, &queue_id_info->queue);

    if (!rc)
    {
        queue_id_info->channel = channel;
    }

    return rc;
}

static inline int _rdpa_egress_tm_wan_flow_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, int wan_flow, uint32_t queue_id,
    int *channel, int *rc_id, int *queue)
{
    uint8_t tm_dir = port_mapping_tm_index_get(port_type, port_index);
    rdpa_traffic_dir dir = (rdpa_traffic_dir)tm_dir;
    int rc;

    switch (port_type)
    {
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        /* Find xtmchannel by xtmflow. */
        rc = rdpa_xtm_flow_id_to_channel_id(wan_flow, channel);
        break;
#endif
#if defined(CONFIG_BCM_TCONT)
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_hsp:
        /* Find tcont by GEM/wan_flow. channel is tcont->channel */
        rc = rdpa_gem_flow_id_to_tcont_channel_id(wan_flow, channel);
        break;
#endif
#if defined(EPON)
    case rdpa_port_epon:
    case rdpa_port_xepon:
        /* Find channel by wan_flow and queue id. */
        rc = rdpa_llid_queue_id_to_channel_id(wan_flow, queue_id, channel);
        break;
#endif
    case rdpa_port_emac:
        if (port_index >= RDP_NUM_OF_LAN_PORTS || !PORT_MAPPING_ENTRY_IS_VALID(port_index))
        {
            rc = BDMF_ERR_INTERNAL;
            BDMF_TRACE_ERR("[%s] Invalid port_index %d\n", __FUNCTION__, port_index);
        }
        else
        {
            *channel = port_index;
            rc = 0;
        }
        break;
    default:
        rc = 0;
        *channel = wan_flow;
        break;
    }

    BDMF_TRACE_DBG("_rdpa_egress_tm_wan_flow_queue_to_rdd port type=%d index=%d wan_flow=%d rc=%d\n", port_type, port_index, wan_flow, rc);

    if (rc)
    {
        bdmf_session_print(NULL, "_rdpa_egress_tm_wan_flow_queue_to_rdd: [port_type:port_index:wan_flow:queue_id] = [ %2d %2d %3d %4d ] ==> rc = %2d\n",
            port_type, port_index, wan_flow, queue_id, rc);
        bdmf_session_print(NULL, "_rdpa_egress_tm_wan_flow_queue_to_rdd: [dir:channel:queue_id] = [ %1d %3d %4d ]                       ==> rc = %2d\n",
            dir, *channel, queue_id, rc);
        /* GEM or T-CONT may be transiently unmapped during reconfiguration — drop the
         * packet gracefully rather than crashing the system. */
        return rc;
    }

    rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, channel, queue_id, rc_id, queue);

    /* bdmf_session_print(NULL, "_rdpa_egress_tm_wan_flow_queue_to_rdd: [port_type:port_index:wan_flow:queue_id] = [ %2d %2d %3d %4d ] ==> queue = %3d - rc = %2d\n",
        port_type, port_index, wan_flow, queue_id, *queue, rc); */

    if (rc)
    {
        bdmf_session_print(NULL, "_rdpa_egress_tm_wan_flow_queue_to_rdd: [dir:channel:queue_id] = [ %1d %3d %4d ] ==> queue = %3d - rc = %2d - ALARM\n",
            dir, *channel, queue_id, *queue, rc);
    }
#if 0
    else
    {
        bdmf_session_print(NULL, "_rdpa_egress_tm_wan_flow_queue_to_rdd: [dir:channel:queue_id] = [ %1d %3d %4d ] ==> queue = %3d - rc = %2d\n",
            dir, *channel, queue_id, *queue, rc);
        if (*queue != 120)
            assert(0);
    }
#endif

    return rc;
}

static inline int _rdpa_egress_tm_lan_port_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, uint32_t queue_id, int *rc_id, int *queue)
{
    int channel = port_mapping_channel_get(port_type, port_index);
    uint8_t tm_dir = port_mapping_tm_index_get(port_type, port_index);
    rdpa_traffic_dir dir = (rdpa_traffic_dir)tm_dir;

    return _rdpa_egress_tm_dir_channel_queue_to_rdd(dir, &channel, queue_id, rc_id, queue);
}
#endif

int egress_tm_attr_rl_rate_mode_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int egress_tm_queue_rate_limit_objects_change(struct bdmf_object *mo, int index);
#if (CHIP_VER >= RDP_GEN_100)
int egress_tm_detach_rate_limit(struct bdmf_object *mo, bdmf_object_handle rl_obj, int client_index);
#endif

#endif /* _RDPA_EGRESS_TM_INLINE_H_ */
