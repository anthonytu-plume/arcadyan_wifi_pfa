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
* :>
*/

/*
 * rdpa_llid.c
 *
 * EPON LLID driver
 */

#ifdef EPON
#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdpa_llid_ex.h"

#define RDPA_EPON_CTC_DYN_DATA_CH_INDEX 1
#define RDPA_EPON_CTC_LAST_Q_NUM        7

/* LLID objects */
bdmf_object_handle llid_objects[RDPA_EPON_MAX_LLID];

rdpa_epon_mode g_epon_mode = rdpa_epon_ctc;

/* llid's total channel number */
int llid_total_chan_num = 1;

extern void egress_tm_dir_set(struct bdmf_object *mo, rdpa_traffic_dir dir);

#if defined(BCM_PON_XRDP) || defined(BCM6813)
void rdpa_bbh_queue_descriptor_llid_params_set(bdmf_object_handle tm_obj,
                                               bdmf_boolean _802_1ae_overhead,
                                               bdmf_boolean sci_overhead,
                                               bdmf_boolean fec_overhead);
#endif

#if defined(BCM_PON_XRDP) && (CHIP_VER < RDP_GEN_100) /*no needed for CRDP due to different TM implementation by GSU */
/* get number of data channels for each llid */
static int16_t llid_get_data_channel_num(void)
{
    int16_t number = 0;
    rdpa_epon_mode mode = _rdpa_epon_mode_get();

    switch (mode)
    {
    case rdpa_epon_dpoe:
        /* fall through */
    case rdpa_epon_bcm:
        number = 0;

        break;
    case rdpa_epon_cuc_dyn:
        /* fall through */
    case rdpa_epon_ctc_dyn:
        number = 1;
        break;
    case rdpa_epon_ctc:
        /* fall through */
    case rdpa_epon_cuc:
        /* fall through */
    default:
        number = 7;
        break;
    }

    return number;
}
#endif

static int llid_get_data_channel_by_qid(int qid)
{
    int channel = 0;
        
    if ((g_epon_mode == rdpa_epon_ctc) ||
        (g_epon_mode == rdpa_epon_cuc))
    {
        /*
             data queue 0 <-> llid index  1
             data queue 1 <-> llid index  2
             data queue 2 <-> llid index  3
             data queue 3 <-> llid index  4
             data queue 4 <-> llid index  5
             data queue 5 <-> llid index  6
             data queue 6 <-> llid index  7
             data queue 7 <-> llid index  7
            */
        if (qid < RDPA_EPON_CTC_LAST_Q_NUM)
        {
            channel = qid + 1;
        }
        else if (qid == RDPA_EPON_CTC_LAST_Q_NUM)
        {
            channel = RDPA_EPON_CTC_LAST_Q_NUM;
        }
    }
    else if ((g_epon_mode == rdpa_epon_ctc_dyn) ||
             (g_epon_mode == rdpa_epon_cuc_dyn))
    {
        /*
             data queue 0 <-> llid index  1
             data queue 1 <-> llid index  1
             data queue 2 <-> llid index  1
             data queue 3 <-> llid index  1
             data queue 4 <-> llid index  1
             data queue 5 <-> llid index  1
             data queue 6 <-> llid index  1
             data queue 7 <-> llid index  1
   
              all data queues use same  channel 1
              */
        channel = RDPA_EPON_CTC_DYN_DATA_CH_INDEX;
    }

    return channel;
}


/* Set llid channel */
static int llid_set_channel(llid_drv_priv_t *llid)
{
    return llid_set_channel_ex(llid);
}


/* Set egress_tm(ctrl or data) for llid */
static int llid_egress_tm_set(bdmf_object_handle tm_obj,
                                    bdmf_object_handle owner,
                                    int16_t channel)
{
    int rc = 0;

    rdpa_port_type wan_type = rdpa_port_get_by_type(rdpa_port_xepon) ? rdpa_port_xepon : rdpa_port_epon;
    egress_tm_dir_set(tm_obj, rdpa_dir_us);

    rc = _rdpa_egress_tm_channel_set(tm_obj, owner, wan_type, LLID_CHANNEL_SW2HW(channel));

    return rc;
}

static bdmf_error_t llid_channel_attr_set(llid_drv_priv_t *llid, bdmf_object_handle tm, bdmf_boolean set_bbh)
{
    int rc = 0;
#if (CHIP_VER < RDP_GEN_100)
    channel_attr attr = {};

    attr.fec_overhead = llid->fec_overhead;
    attr.sci_overhead = llid->sci_overhead;
    attr.q_802_1ae = llid->q_802_1ae;

    rc = _rdpa_egress_tm_set_channel_attr(tm, &attr, LLID_CHANNEL_SW2HW(llid->channel));

#if defined(BCM_PON_XRDP) || defined(BCM6813)
    /* Update the FW's BBH Queue Descriptor with the current values for Ghost Reporting Drops*/
    if (set_bbh)
        rdpa_bbh_queue_descriptor_llid_params_set(tm, attr.q_802_1ae, attr.sci_overhead, attr.fec_overhead);
#endif
#else
    if (set_bbh)
    {
        rc = rdd_llid_queue_descriptor_set(LLID_CHANNEL_SW2HW(llid->channel), llid->q_802_1ae, llid->sci_overhead, llid->fec_overhead);
    }
#endif
    return rc;
}


/* enable control channel */
static int llid_control_enable_set(llid_drv_priv_t *llid, bdmf_boolean enable)
{
    int rc = 0;
#if (CHIP_VER < RDP_GEN_100)
    rc =  _rdpa_egress_tm_channel_queue_enable_set(llid->egress_tm,
                                                   LLID_CHANNEL_SW2HW(llid->channel),
                                                   RDPA_EPON_CTRL_CH_INDEX,
                                                   enable);
#else
    if (llid->egress_tm)
    {
        rc = _rdpa_egress_tm_enable_set(llid->egress_tm, enable || llid->data_enable, 0);
    }
#endif
    return rc;
}

/* enable data channels */
static int llid_data_enable_set(llid_drv_priv_t *llid, bdmf_boolean enable)
{
    int rc = 0;

    if (!llid->egress_tm)
    {
        return BDMF_ERR_OK;
    }

#if (CHIP_VER < RDP_GEN_100)
    if (g_epon_mode == rdpa_epon_dpoe)
    {
        uint8_t queue_index = 0;
        uint8_t queue_num   = 0;

        /*dpoe data and control queue use same channel.
                 here only set data queue  of the channel */
        rc = rdpa_egress_tm_num_queues_get(llid->egress_tm, &queue_num);

        for (queue_index = 1; queue_index < queue_num; queue_index++)
        {
            rc |= _rdpa_egress_tm_channel_queue_enable_set(llid->egress_tm,
                                                           LLID_CHANNEL_SW2HW(llid->channel),
                                                           queue_index,
                                                           enable);
        }
    }
    else 
    {
        /*ctc data queue use separate channel*/
        rc = _rdpa_egress_tm_channel_enable_set(llid->egress_tm,
                                                LLID_CHANNEL_SW2HW(llid->channel),
                                                enable);
    }
#else
    rc = _rdpa_egress_tm_enable_set(llid->egress_tm, enable || llid->control_enable, 0);
#endif
    
    if (enable)
    {
        rc = llid_channel_attr_set(llid, llid->egress_tm, 0);
    }

    llid->data_enable = enable;
    
    return (rc == BDMF_ERR_NOENT) ? BDMF_ERR_OK : rc;
}


/* Set L1 channel */
int llid_set_l1_channel(llid_drv_priv_t *llid)
{
    llid->channel = llid->index;
    return 0;
}

static void llid_destroy(struct bdmf_object *mo)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);

    /* Only cleanup if llid setup passed the point of config in gpon stack */
    if ((unsigned)llid->index >= RDPA_EPON_MAX_LLID ||
        llid_objects[llid->index] != mo)
        return;
   
    /* Scheduler cleanup */
    if (llid->egress_tm)
        llid_egress_tm_set(llid->egress_tm, NULL, llid->channel);

    /* Release channels */
    llid_destroy_ex(llid);

    /* dpoe set it on every  link, but ctc only need to set 1*/
    if ((g_epon_mode == rdpa_epon_dpoe) ||
        (llid->index == 0))
    {
        _cfg_ds_gem_flow_hw(0, llid->index, (uint16_t)RDPA_VALUE_UNASSIGNED,
                        rdpa_flow_dest_none, rdpa_discard_prty_low,
                        RDPA_UNMATCHED_DS_IC_RESULT_ID);
    }
    
    llid_objects[llid->index] = NULL;
}

/* Called when a child object owned by this llid (currently only egress_tm,
 * see replace_ownership()/bdmf_object_parent_set() in llid_attr_egress_tm_write)
 * is destroyed, so llid->egress_tm doesn't dangle: children are destroyed
 * before llid_destroy() runs, and llid_destroy() itself dereferences
 * llid->egress_tm if it's still set. */
static void llid_child_destroy(struct bdmf_object *mo, struct bdmf_object *child)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);

    if (llid->egress_tm == child)
        llid->egress_tm = NULL;
}

/*
 * Attribute access functions
 */

/* "egress_tm" attribute "write" callback */
static int llid_attr_egress_tm_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_object_handle egress_tm = *(bdmf_object_handle *)val;
    int rc = 0;

    if (mo->state != bdmf_state_init &&
        egress_tm != llid->egress_tm)
    {
        if (llid->egress_tm)
        {
            /* Unbind old egress_tm */
            llid_egress_tm_set(llid->egress_tm, NULL, llid->channel);
        }

        /* Point the LLID at the new scheduler before the enables are re-applied
         * below: llid_control_enable_set()/llid_data_enable_set() act on
         * llid->egress_tm. */
        llid->egress_tm = egress_tm;

        if (egress_tm)
        {
            /* Bind new egress_tm */
            rc = llid_egress_tm_set(egress_tm, mo, llid->channel);
            if (llid->control_enable || llid->data_enable)
            {
                rc = rc ? rc : _rdpa_egress_tm_enable_set(egress_tm, 1, 0);
                rc = rc ? rc : llid_channel_attr_set(llid, egress_tm, 0);

                /* _rdpa_egress_tm_enable_set() is the object-level enable only. The
                 * per-queue/per-channel enables live in the scheduler's channel
                 * context, so a replacement scheduler comes up with its queues
                 * disabled and the link's upstream stops. On DPoE that includes the
                 * MPCP control queue on RDPA_EPON_CTRL_CH_INDEX, after which the OLT
                 * deregisters the ONU. Re-apply whatever the LLID is already enabled
                 * for, so that rebinding an egress_tm is transparent to the link. */
                if (llid->control_enable && llid->type != rdpa_llid_data_only)
                    rc = rc ? rc : llid_control_enable_set(llid, 1);

                if (llid->data_enable && llid->type != rdpa_llid_control_only)
                    rc = rc ? rc : llid_data_enable_set(llid, 1);

                if (rc < 0)
                {
                    /* Own no scheduler rather than a half-bound one. The old object is
                     * already unbound and the caller is free to destroy the one it just
                     * built, so llid->egress_tm must not keep pointing at either:
                     * rdpa_llid_egress_tm_get() hands it straight back to the next
                     * provisioning round, which would then work on freed memory. */
                    llid->egress_tm = NULL;
                    return rc;
                }
            }
        }
    }

    if (egress_tm && egress_tm->owner && egress_tm->owner->drv == rdpa_port_drv())
    {
        /* Do not replace ownership if the egress_tm is already owned by a port object.
         * This happens for data LLIDs where the port's egress_tm is pushed down to the LLID.
         */
    }
    else
    {
        replace_ownership(NULL, egress_tm, mo);
    }
    
    return 0;
}

/* "control_enable" attribute "write" callback */
static int llid_attr_control_enable_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean enable = *(bdmf_boolean *)val;
    int rc = 0;

    if (mo->state == bdmf_state_active &&
        llid->egress_tm &&
        llid->control_enable != enable)
    {
        if (llid->type != rdpa_llid_data_only)
        {
            rc = llid_control_enable_set(llid, enable);
            if (rc < 0)
            {
                return rc;
            }
            
            if (enable)
            {
                rc = _rdpa_egress_tm_enable_set(llid->egress_tm, 1, 0);
                rc = rc ? rc : llid_channel_attr_set(llid,  llid->egress_tm, 0);
                if (rc < 0)
                    return rc;
            }

            llid->control_enable = enable;
        }
    }

    return 0;
}

/* "data_enable" attribute "write" callback */
static int llid_attr_data_enable_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean enable = *(bdmf_boolean *)val;
    int rc = 0;

    if (mo->state == bdmf_state_active && 
        llid->egress_tm &&
        llid->data_enable != enable)
    {
        if (llid->type != rdpa_llid_control_only)
        {
            rc = llid_data_enable_set(llid, enable);
            if (rc < 0)
            return rc;
        }
    }

    return 0;
}

/* "channel" attribute "write" callback */
static int llid_attr_data_channel_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    int16_t channel = *(int16_t *)val;
    llid->channel = channel;
    /* develop your code here if required */
    return 0;
}

/* "link_index" attribute "write" callback */
static int llid_attr_link_index_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    int8_t link_index = *(int8_t *)val;
    llid->link_index = link_index;
    /* develop your code here if required */
    return 0;
}

/* "type" attribute "write" callback */
static int llid_attr_type_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_llid_type type = *(rdpa_llid_type *)val;
    llid->type = type;

    return 0;
}

/* "ds_def_flow" attribute "read" callback */
static int llid_attr_ds_def_flow_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return BDMF_ERR_NOENT;
}


/* "ds_def_flow" attribute "write" callback. */
static int llid_attr_ds_def_flow_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static int llid_attr_set(struct bdmf_object *mo)
{
    llid_drv_priv_t *priv = (llid_drv_priv_t *)bdmf_obj_data(mo);
    int err = BDMF_ERR_OK;

    if (priv->egress_tm && mo->state == bdmf_state_active)
    {
        err = llid_channel_attr_set(priv, priv->egress_tm, 1);
        if (err)
            return err;
    }

    return err;
}

static int llid_attr_fec_overhead_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *priv = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *fec_overhead = (bdmf_boolean *)val;

    priv->fec_overhead = *fec_overhead;
    return llid_attr_set(mo);
}

static int llid_attr_sci_overhead_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *priv = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *sci = (bdmf_boolean *)val;

    priv->sci_overhead = *sci;
    return llid_attr_set(mo);
}

static int llid_attr_802_1ae_overhead_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    llid_drv_priv_t *priv = (llid_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *q_802_1ae = (bdmf_boolean *)val;

    priv->q_802_1ae = *q_802_1ae;
    return llid_attr_set(mo);
}

/* "is_empty" attribute "read" callback */
static int llid_attr_attr_is_empty_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rc = 0;

    if (!(llid->egress_tm))
        return 1;

    rc = egress_tm_is_empty_on_channel(llid->egress_tm, ((bdmf_boolean *)val));
 
    BDMF_TRACE_DBG("llid is_empty = %d\n", *((bdmf_boolean *)val));
    return rc;
}


/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int llid_pre_init(struct bdmf_object *mo)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
        
    if (!rdpa_is_epon_or_xepon_mode())
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "llid object is only "
            "supported with EPON uplink\n");
    }
    g_epon_mode = _rdpa_epon_mode_get();

    llid->index = BDMF_INDEX_UNASSIGNED;
    llid->control_enable = 0;
    llid->data_enable = 0;
    llid->fec_overhead = 0;
    llid->sci_overhead = 0;
    llid->q_802_1ae = 0;
    llid->pbit_to_q = NULL;
    llid->ds_def_flow = RDPA_UNMATCHED_DS_IC_RESULT_ID;
    llid->channel = BDMF_INDEX_UNASSIGNED;
    llid->link_index = 0;
    llid->type = rdpa_llid_data_only;

    return 0;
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
static int llid_post_init(struct bdmf_object *mo)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    int i, rc = 0; 
    /* Assign LLID if not assigned */

    /* find empty index */
    if (llid->index < 0)
    {
        for (i = 0; i < RDPA_EPON_MAX_LLID; i++)
        {
            if (!llid_objects[i])
            {
                llid->index = i;
                break;
            }
        }
    }
    
    if ((unsigned)llid->index >= RDPA_EPON_MAX_LLID)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many LLIDs or index %ld is out of "
            "range\n", llid->index);
    }
    
    if (llid_objects[llid->index])
    {
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "LLID %ld already exists\n",
            llid->index);
    }
    
    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "llid/index=%ld", llid->index);

    /* Do cleanup in destroy past this point */
    llid_objects[llid->index] = mo;
 
    /* Assign channels */
    rc = llid_set_channel(llid);
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "llid_set_channel() fail\n");

    if (llid->egress_tm)
    {
        if (!llid->data_enable)
        {    
           llid_data_enable_set(llid, 0);
        }
    }

#if defined(BCM_PON_XRDP) && (CHIP_VER < RDP_GEN_100) /* no needed for CRDP due to different TM implementation by GSU */
    if (!llid_get_data_channel_num())
        RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE_G(llid->index, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, llid->index);
    else
    {
        for (i = 0; i <= llid_get_data_channel_num(); i++)
        {
            RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE_G(i, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, i);
        }
    }
#endif
    /* dpoe set it on every  link, but ctc only need to set 1*/
    if ((g_epon_mode == rdpa_epon_dpoe) ||
        (llid->index == 0))
    {
        rc = _cfg_ds_gem_flow_hw(1, llid->index,
                             (uint16_t)RDPA_VALUE_UNASSIGNED,
                             rdpa_flow_dest_eth,
                             rdpa_discard_prty_low,
                             llid->ds_def_flow);
    }
    
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Can't create default DS flows\n");

    return BDMF_ERR_OK;
}

/*  rdd_pm_counter_type aggregate type */
struct bdmf_aggr_type llid_stat_type = {
    .name = "llid_stat", .struct_name = "rdpa_gem_stat_t",
    .help = "LLID Statistics",
    .size = sizeof(rdpa_gem_stat_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "rx_packets", .help = "Rx Packets", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, rx_packets),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        { .name = "rx_bytes", .help = "Rx Bytes", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, rx_bytes),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        { .name = "tx_packets", .help = "Tx Packets", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, tx_packets),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        { .name = "tx_bytes", .help = "Tx Bytes", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, tx_bytes),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        { .name = "rx_packets_discard", .help = "Rx Packet discard", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, rx_packets_discard),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        { .name = "tx_packets_discard", .help = "Tx Packets discard", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_gem_stat_t, tx_packets_discard),
          .flags = BDMF_ATTR_UNSIGNED, .ts.format = "%u"
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(llid_stat_type);


/* llid types */
bdmf_attr_enum_table_t llid_type_enum_table = {
    .type_name = "rdpa_llid_type", .help = "llid type",
    .values = {
        {"control_only", rdpa_llid_control_only},
        {"data_only", rdpa_llid_data_only},
        {"mix", rdpa_llid_mix},
        {NULL, 0}
    }
};

/* Object attribute descriptors */
static struct bdmf_attr llid_attrs[] =
{
    { .name = "index", .help = "LLID index", .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG |
            BDMF_ATTR_KEY,
        .type = bdmf_attr_number, .offset = offsetof(llid_drv_priv_t, index)
    },
    { .name = "control_enable", .help = "Enable LLID control channel",
        .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean,
        .offset = offsetof(llid_drv_priv_t, control_enable),
        .write = llid_attr_control_enable_write
    },
    { .name = "data_enable", .help = "Enable LLID data channels",
        .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean,
        .offset = offsetof(llid_drv_priv_t, data_enable),
        .write = llid_attr_data_enable_write
    },
    { .name = "channel", .help = "number of channels",
        .size = sizeof(int16_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_number,
        .offset = offsetof(llid_drv_priv_t, channel),
        .write = llid_attr_data_channel_write
    },
    { .name = "egress_tm", .help = "US data scheduler object",
        .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_object, .ts.ref_type_name = "egress_tm",
        .offset = offsetof(llid_drv_priv_t, egress_tm),
        .write = llid_attr_egress_tm_write
    },
    { .name = "ds_def_flow", .help = "downstream default flow configuration",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG |
            BDMF_ATTR_NO_NULLCHECK,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "classification_result",
        .write = llid_attr_ds_def_flow_write, .read = llid_attr_ds_def_flow_read
    },
    { .name = "pm_counters", .help = "PM counters",
        .array_size = RDPA_EPON_LLID_QUEUES + 1,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "llid_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_AUTO_GEN,
        .read = llid_attr_counters_read
    },
    { .name = "fec_overhead", .help = "FEC overhead for ghost reporting",
        .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .offset = offsetof(llid_drv_priv_t,
            fec_overhead),
        .write = llid_attr_fec_overhead_write
    },
    { .name = "sci_overhead", .help = "sci overhead for ghost reporting",
        .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .offset = offsetof(llid_drv_priv_t,
            sci_overhead),
        .write = llid_attr_sci_overhead_write
    },
    { .name = "q_802_1ae", .help = "802.1AE overhead for ghost reporting",
        .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .offset = offsetof(llid_drv_priv_t,
            q_802_1ae),
        .write = llid_attr_802_1ae_overhead_write
    },
    { .name = "is_empty", .help = "check if LLID is empty ",
        .flags = BDMF_ATTR_READ,
        .type = bdmf_attr_boolean,
        .read = llid_attr_attr_is_empty_read
    },
    {
        .name = "pbit_to_queue", .help = "Handle to linked pbit to queue object",
        .type = bdmf_attr_object, .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG ,
        .offset = offsetof(llid_drv_priv_t, pbit_to_q),
    },
    { .name = "link_index", .help = "link index",
        .size = sizeof(int8_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_number,
        .offset = offsetof(llid_drv_priv_t, link_index),
        .write = llid_attr_link_index_write
    },
    { .name = "type", .help = "llid type",
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
            .type = bdmf_attr_enum, .ts.enum_table = &llid_type_enum_table,
            .size = sizeof(rdpa_llid_type),
            .offset = offsetof(llid_drv_priv_t, type),
            .write = llid_attr_type_write
    },
    BDMF_ATTR_LAST
};

static int llid_drv_init(struct bdmf_type *drv);
static void llid_drv_exit(struct bdmf_type *drv);

struct bdmf_type llid_drv = {
    .name = "llid",
    .parent = "system",
    .description = "LLID channel bundle",
    .drv_init = llid_drv_init,
    .drv_exit = llid_drv_exit,
    .pre_init = llid_pre_init,
    .post_init = llid_post_init,
    .destroy = llid_destroy,
    .child_destroy = llid_child_destroy,
    .extra_size = sizeof(llid_drv_priv_t),
    .aattr = llid_attrs,
    .max_objs = RDPA_EPON_MAX_LLID,
};
DECLARE_BDMF_TYPE(rdpa_llid, llid_drv);

/*
 * RDPA- interface
 */

/* Init/exit module. Cater for GPL layer */
extern epon_l2_l1_map * (*f_rdpa_llid_l2_l1_map_get)(uint8_t l1_queue);

static int llid_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_llid_drv = rdpa_llid_drv;
    f_rdpa_llid_get = rdpa_llid_get;
#endif
    return 0;
}

static void llid_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_llid_drv = NULL;
    f_rdpa_llid_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/
int rdpa_llid_get(bdmf_number _index_, bdmf_object_handle *llid_obj)
{
    if ((unsigned)_index_ >= RDPA_EPON_MAX_LLID)
        return BDMF_ERR_PARM;
    if (!llid_objects[_index_] || llid_objects[_index_]->state == bdmf_state_deleted)
        return BDMF_ERR_NODEV;
    bdmf_get(llid_objects[_index_]);
    *llid_obj = llid_objects[_index_];
    return 0;
}

/* The function returns the Channel ID associated with given link and queue id.
   The function can be called in interrupt context.
   Returns 0 if OK or error < 0  */
int rdpa_llid_queue_id_to_channel_id(int llid_id, int queue_id, int *channel_id)
{
    struct bdmf_object *llid_obj;
    llid_drv_priv_t *llid_priv;
    bdmf_number channel_index  = 0;

    if ((unsigned)llid_id >= RDPA_EPON_MAX_LLID)
        return BDMF_ERR_PARM;

    llid_obj = llid_objects[llid_id];
    if (!llid_obj)
    {   /* Could be AE mode */
        *channel_id = (int)LLID_CHANNEL_SW2HW(channel_index);
        return 0;
    }

    if (g_epon_mode == rdpa_epon_dpoe)
    {
        llid_priv = (llid_drv_priv_t *)bdmf_obj_data(llid_obj);
        channel_index = llid_priv->channel;
    }
    else
    {  
       if (queue_id == RDPA_EPON_CONTROL_QUEUE_ID)
       {
           channel_index = RDPA_EPON_CTRL_CH_INDEX;
       }
       else
       {
           channel_index = llid_get_data_channel_by_qid(queue_id);
       }
    }                                                          

    *channel_id = (int)LLID_CHANNEL_SW2HW(channel_index);

    return 0;                                                    
}

/*setter and getter for pbit to queue table accociated with the llid */
void llid_pbit_to_queue_set(struct bdmf_object *llid, struct bdmf_object *table)
{
    llid_drv_priv_t *llid_prv  = (llid_drv_priv_t *)bdmf_obj_data(llid);
    llid_prv->pbit_to_q = table;
}

struct bdmf_object *llid_pbit_to_queue_get(struct bdmf_object *llid)
{
    llid_drv_priv_t *llid_prv = (llid_drv_priv_t *)bdmf_obj_data(llid);
    return llid_prv->pbit_to_q;
}

int rdpa_llid_id_get_egress_tm(int llid_id, bdmf_object_handle *egress_tm_obj)
{
    struct bdmf_object *llid_obj;
    llid_drv_priv_t *llid_priv;

    if ((unsigned)llid_id >= RDPA_EPON_MAX_LLID)
        return BDMF_ERR_PARM;

    llid_obj = llid_objects[llid_id];
    if (!llid_obj)
    {
        egress_tm_obj = NULL;
        return BDMF_ERR_NOENT;
    }

    llid_priv = (llid_drv_priv_t *)bdmf_obj_data(llid_obj);
    *egress_tm_obj = llid_priv->egress_tm;

    return BDMF_ERR_OK;
}
#endif /* EPON */

