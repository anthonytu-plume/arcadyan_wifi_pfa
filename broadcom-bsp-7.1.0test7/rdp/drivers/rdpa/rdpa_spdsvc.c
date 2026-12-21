/*
* <:copyright-BRCM:2014-2015:proprietary:standard
*
*    Copyright (c) 2014-2015 Broadcom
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
 * rdpa_spdsvc.c
 *
 *  Created on: May 7, 2014
 *      Author: mdemaria
 */


#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include <rdd.h>
#include "rdpa_spdsvc.h"
#include "rdpa_spdsvc_ex.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_spdtest_common_ex.h"

bdmf_type_handle rdpa_spdsvc_drv(void);

/* spdsvc object private data */
typedef struct {
    rdpa_spdsvc_generator_t generator;
    int generator_created;
    rdpa_spdsvc_analyzer_t analyzer;
} spdsvc_drv_priv_t;

static struct bdmf_object *spdsvc_object;

/** find spdsvc object */
static int spdsvc_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!spdsvc_object)
    {
        return BDMF_ERR_NOENT;
    }

    *pmo = spdsvc_object;

    return 0;
}

/*
 * spdsvc attribute access
 */

static bdmf_object_handle flow_object_class;

static int flow_stat_get(bdmf_object_handle flow_obj, bdmf_index flow_idx, rdpa_stat_t *flow_stat,
    uint32_t *rx_time_usec)
{
    int ret;

    *rx_time_usec = 0;

#if defined(PKTRUNNER_IMPL2)
    ret = rdpa_ucast_flow_stat_get(flow_obj, flow_idx, flow_stat);
#else
    ret = rdpa_ip_class_flow_stat_get(flow_obj, flow_idx, flow_stat);
#endif
    
    if (!ret && flow_stat->packets)
        rdpa_rdd_spdsvc_analyzer_get_rx_time(rx_time_usec);

    return ret;
}

/* "analyzer" attribute "delete" callback */
static int spdsvc_attr_analyzer_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_analyzer_t *analyzer_p = &spdsvc_data_p->analyzer;

    spdt_analyzer_flows_delete(flow_object_class, analyzer_p);

    if (flow_object_class)
    {
        bdmf_put(flow_object_class);
    }

    rdpa_rdd_spdsvc_analyzer_delete();
    flow_object_class = NULL;

    return 0;
}

/* "analyzer" attribute "add" callback */
static int spdsvc_attr_analyzer_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
                                    const void *val, uint32_t size)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_analyzer_t *analyzer_p = (rdpa_spdsvc_analyzer_t *)val;
    int ret;

    /* Enable Analyzer */
    ret = flow_object_get(&flow_object_class);
    if (ret)
        return ret;

    rdpa_rdd_spdsvc_analyzer_config();

    /* Add flows */
    ret = spdt_analyzer_flows_add(flow_object_class, 0, analyzer_p, 1);
    
    if (!ret)
        *index = 0;

    memcpy(&spdsvc_data_p->analyzer, analyzer_p, sizeof(rdpa_spdsvc_analyzer_t));

    return ret;
}

/* "analyzer" attribute "read" callback */
static int spdsvc_attr_analyzer_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_analyzer_t *analyzer_p = (rdpa_spdsvc_analyzer_t *)val;

    if (flow_object_class == NULL)
    {
        return BDMF_ERR_NOENT;
    }

    memcpy(analyzer_p, &spdsvc_data_p->analyzer, sizeof(rdpa_spdsvc_analyzer_t));

    return 0;
}

/* "generator" attribute "add" callback */
static int spdsvc_attr_generator_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
                                     const void *val, uint32_t size)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_generator_t *generator_p = (rdpa_spdsvc_generator_t *)val;
    int ret;

    spdsvc_data_p->generator = *generator_p;

    ret = rdpa_rdd_spdsvc_gen_config(generator_p);
    if (ret)
    {
        BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Could not create spdsvc generator. Error %s\n", bdmf_strerror(ret));

        return ret;
    }

    *index = 0;
    spdsvc_data_p->generator_created = 1;

    BDMF_TRACE_INFO_DRV(rdpa_spdsvc_drv(), "kbps %u, mbs %u, copies %u, total_length %u\n",
           generator_p->kbps, generator_p->mbs,
           generator_p->copies, generator_p->total_length);

    return 0;
}

/* "generator" attribute "delete" callback */
static int spdsvc_attr_generator_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    uint8_t running;
    uint32_t tx_packets;
    uint32_t tx_discards;
    int rc;

    if (!spdsvc_data_p->generator_created)
        return BDMF_ERR_NOENT;

    rc = rdpa_rdd_spdsvc_gen_get_result(&running,
                                        &tx_packets,
                                        &tx_discards);
    if (rc < 0)
    {
        BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Could not obtain results, %s\n", bdmf_strerror(rc));

        return rc;
    }

    if (running)
    {
        BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Generator is still running: terminate\n");

        rc = rdpa_rdd_spdsvc_gen_terminate();
        if (rc < 0)
        {
            BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Could not terminate Generator: %s\n", bdmf_strerror(rc));

            return rc;
        }
    }

    spdsvc_data_p->generator_created = 0;

    /* BRCM Speed service supports single stream only */
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, 0);
    memset(&spdsvc_data_p->generator, 0, sizeof(rdpa_spdsvc_generator_t));

    return 0;
}

/* "generator" attribute "read" callback */
static int spdsvc_attr_generator_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                     bdmf_index index, void *val, uint32_t size)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_generator_t *generator_p = (rdpa_spdsvc_generator_t *)val;

    if (!spdsvc_data_p->generator_created)
        return BDMF_ERR_NOENT;

    *generator_p = spdsvc_data_p->generator;

    return 0;
}

/* "result" attribute "read" callback */
static int spdsvc_attr_result_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                   bdmf_index index, void *val, uint32_t size)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(spdsvc_object);
    rdpa_spdsvc_analyzer_t *analyzer_p = &spdsvc_data_p->analyzer;
    rdpa_spdsvc_result_t *result_p = (rdpa_spdsvc_result_t *)val;
    rdpa_stat_t flow_stat;
    uint32_t rx_time_usec;
    int rc;

    memset(result_p, 0, sizeof(rdpa_spdsvc_result_t));
    if (flow_object_class)
    {
        rdd_vport_id_t idx;

        for (idx = RDPA_VPORT_FIRST; idx < PROJ_DEFS_NUMBER_OF_VPORTS; idx++)
        {
            if (analyzer_p->flow_index[idx] == BDMF_INDEX_UNASSIGNED)
                continue;
            /* Analyzer statistics */
            rc = flow_stat_get(flow_object_class, analyzer_p->flow_index[idx], &flow_stat, &rx_time_usec);
            if (rc < 0)
            {
                BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Could not get stats: flow_index %ld, rc %s\n",
                    analyzer_p->flow_index[idx], bdmf_strerror(rc));
                continue;
            }

            result_p->rx_packets += flow_stat.packets;
            result_p->rx_bytes += flow_stat.bytes;
            result_p->rx_time_usec += rx_time_usec;
        }
    }
    else
    {
        /* Generator statistics */
        rc = rdpa_rdd_spdsvc_gen_get_result(&result_p->running,
                                            &result_p->tx_packets,
                                            &result_p->tx_discards);
        if (rc < 0)
        {
            BDMF_TRACE_ERR_DRV(rdpa_spdsvc_drv(), "Could not generation results, %s\n", bdmf_strerror(rc));

            return rc;
        }
    }
    return 0;
}

/*  spdsvc_generator aggregate type */
struct bdmf_aggr_type spdsvc_generator_type = {
    .name = "spdsvc_generator", .struct_name = "rdpa_spdsvc_generator_t",
    .help = "Speed Service Generator",
    .size = sizeof(rdpa_spdsvc_generator_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "kbps", .help = "Transmit Rate (Kbps)",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_spdsvc_generator_t, kbps),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "mbs", .help = "Maximum Burst Size (bytes)",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_spdsvc_generator_t, mbs),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "copies", .help = "Stream Packet copies",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_spdsvc_generator_t, copies),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "total_length", .help = "Total Stream Packet length",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_spdsvc_generator_t, total_length),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "test_time_ms", .help = "Test Time (ms)",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_spdsvc_generator_t, test_time_ms),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(spdsvc_generator_type);

/*  spdsvc_result aggregate type */
struct bdmf_aggr_type spdsvc_result_type = {
    .name = "spdsvc_result", .struct_name = "rdpa_spdsvc_result_t",
    .help = "Speed Service test Result",
    .size = sizeof(rdpa_spdsvc_result_t),
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .fields = (struct bdmf_attr[])
    {
        { .name = "running", .help = "Running Flag", .size = sizeof(uint8_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, running)
        },
        { .name = "rx_packets", .help = "Packets received by the Analyzer", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, rx_packets)
        },
        { .name = "rx_bytes", .help = "Bytes received by the Analyzer", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, rx_bytes)
        },
        { .name = "rx_time_usec", .help = "Receive Time in microseconds", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, rx_time_usec)
        },
        { .name = "tx_packets", .help = "Packets transmitted by the Generator", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, tx_packets)
        },
        { .name = "tx_discards", .help = "Packets discarded by the Generator", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_spdsvc_result_t, tx_discards)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(spdsvc_result_type);

/* Object attribute descriptors */
static struct bdmf_attr spdsvc_attrs[] = {
    { .name = "generator", .help = "Traffic Generator", .array_size = 1,
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "spdsvc_generator",
      .flags = BDMF_ATTR_CONFIG | BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
      .add = spdsvc_attr_generator_add, .read = spdsvc_attr_generator_read,
      .del = spdsvc_attr_generator_delete
    },
    { .name = "analyzer", .help = "Traffic Analyzer", .array_size = 1,
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "udpspdtest_rx_params",
      .flags = BDMF_ATTR_CONFIG | BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
      .add = spdsvc_attr_analyzer_add, .read = spdsvc_attr_analyzer_read,
      .del = spdsvc_attr_analyzer_delete
    },
    { .name = "result", .help = "Test Results",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "spdsvc_result",
      .flags = BDMF_ATTR_READ | BDMF_ATTR_NOLOCK | BDMF_ATTR_STAT,
      .read = spdsvc_attr_result_read,
    },
    BDMF_ATTR_LAST
};


static int spdsvc_post_init(struct bdmf_object *mo);
static void spdsvc_destroy(struct bdmf_object *mo);
static int spdsvc_drv_init(struct bdmf_type *drv);
static void spdsvc_drv_exit(struct bdmf_type *drv);
int rdpa_spdsvc_get(bdmf_object_handle *_obj_);

struct bdmf_type spdsvc_drv = {
    .name = "spdsvc",
    .parent = "system",
    .description = "Runner Speed Service Manager",
    .drv_init = spdsvc_drv_init,
    .drv_exit = spdsvc_drv_exit,
    .post_init = spdsvc_post_init,
    .destroy = spdsvc_destroy,
    .get = spdsvc_get,
    .extra_size = sizeof(spdsvc_drv_priv_t),
    .aattr = spdsvc_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_spdsvc, spdsvc_drv);

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int spdsvc_post_init(struct bdmf_object *mo)
{
    spdsvc_drv_priv_t *spdsvc_data_p = (spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t idx;

    /* save pointer to the spdsvc object */
    spdsvc_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "spdsvc");

    /* disable console trace */
    bdmf_trace_level_set(&spdsvc_drv, bdmf_trace_level_error);

    /* initialize driver private structures */
    flow_object_class = NULL;
    memset(spdsvc_data_p, 0, sizeof(spdsvc_drv_priv_t));
    for (idx = RDPA_VPORT_FIRST; idx < PROJ_DEFS_NUMBER_OF_VPORTS; idx++)
        spdsvc_data_p->analyzer.flow_index[idx] = BDMF_INDEX_UNASSIGNED;

    return 0;
}

static void spdsvc_destroy(struct bdmf_object *mo)
{
    spdsvc_object = NULL;
}

/* Init/exit module. Cater for GPL layer */
static int spdsvc_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_spdsvc_drv = rdpa_spdsvc_drv;
    f_rdpa_spdsvc_get = rdpa_spdsvc_get;
#endif
    return 0;
}

static void spdsvc_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_spdsvc_drv = NULL;
    f_rdpa_spdsvc_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get spdsvc object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_spdsvc_get(bdmf_object_handle *_obj_)
{
    if (!spdsvc_object || spdsvc_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(spdsvc_object);
    *_obj_ = spdsvc_object;
    return 0;
}
