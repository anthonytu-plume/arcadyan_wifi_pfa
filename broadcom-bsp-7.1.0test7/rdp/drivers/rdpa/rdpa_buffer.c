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
 :>
*/

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdd_common.h"
#include "rdp_drv_xpm.h"
#include "rdp_cpu_ring.h"
#include "rdp_mm.h"
#include "xrdp_autogens.h"

/* prototypes */
extern void rdp_buffer_recycle_non_feed(uint32_t token_id);
void rdpa_buffer_free_mult(uint8_t num_of_bufs, void **buffer_head);

#if defined(CONFIG_CPU_TX_FROM_XPM)
struct bdmf_object *rdpa_buffer_object[RDPA_BUFFER_MAX_NUM_OF_RINGS];

#define SHADOW_REFRESH_RATE 2
#define SHADOW_REFRESH_RATE_DBG 16
#define FPM_VALID_BIT (1 << 31)

typedef struct
{
    bdmf_index index;
    rdpa_buffer_init_cfg_t init_cfg; /**< Initial configuraion */
    void *buf_ring_head;
    bdmf_phys_addr_t buf_ring_head_phys;
    uint16_t *wr_idx;               /**< Inner ring attributes: */
    bdmf_phys_addr_t wr_idx_phys;
    uint16_t *rd_idx;
    uint16_t shadow_wr_idx;
    uint16_t shadow_rd_idx;
    uint32_t dbg; /* temporary: may be suspend in the future */
    uint32_t shadow_refresh_rate; /* is used to tweak the refill, in order not to do that for every allocated packet. */
    bdmf_fastlock ring_lock;
} rdpa_buffer_drv_priv_t;

/* rdpa_buffer_type enum values */
const bdmf_attr_enum_table_t rdpa_buffer_type_enum_table = {
    .type_name = "rdpa_buffer_type",
    .values = {
        {"skb_and_data", rdpa_buffer_skb_and_data},
        {"fkb_and_data", rdpa_buffer_fkb_and_data},
        {"skb", rdpa_buffer_skb},
        {NULL, 0}
    }
};

/* rdpa_buffer_type enum values */
const bdmf_attr_enum_table_t rdpa_buffer_size_enum_table = {
    .type_name = "buf_size",
    .values = {
        {"512", rdpa_buffer_512},
        {"2K", rdpa_buffer_2K},
        {"4K", rdpa_buffer_4K},
        {"8K", rdpa_buffer_8K},
        {"10K", rdpa_buffer_10K},
        {"16K", rdpa_buffer_16K},
        {NULL, 0}
    }
};

static int rdpa_buffer_init(struct bdmf_type *drv);
static void rdpa_buffer_exit(struct bdmf_type *drv);

static void rdpa_buf_init_fw(rdpa_buffer_drv_priv_t *rdpa_buf, int16_t index);
static void rdpa_buf_clear_fw_cfg(int16_t index);

static int rdpa_buffer_dbg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);

static int rdpa_buffer_pre_init(struct bdmf_object *mo)
{
    rdpa_buffer_drv_priv_t *rdpa_buf = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(mo);

    rdpa_buf->index = BDMF_INDEX_UNASSIGNED;
    return 0;
}

int rdpa_buffer_objects_count(void)
{
    int i, count = 0;

    for (i = 0; i < RDPA_BUFFER_MAX_NUM_OF_RINGS; i++)
    {
        if (rdpa_buffer_object[i])
        {
            count++;
        }
    }
    return count;
}

static int rdpa_buffer_post_init(struct bdmf_object *mo)
{
    rdpa_buffer_drv_priv_t *rdpa_buf = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(mo);
    int i, rc = BDMF_ERR_OK;
    bdmf_phys_addr_t phy_addr;
    uint16_t *indx_ptr = NULL;
    int32_t first_idx, last_idx, inc;

    /* locate high priority rings from the beginning and low from the tail */
    if ((rdpa_buf->init_cfg.prio))
    {
        first_idx = 0;
        last_idx = RDPA_BUFFER_MAX_NUM_OF_RINGS;
        inc = 1;
    }
    else
    {
        first_idx = RDPA_BUFFER_MAX_NUM_OF_RINGS - 1;
        last_idx = -1;
        inc = -1;
    }

    rdpa_buf->buf_ring_head = NULL;

    for (i = first_idx; i < RDPA_BUFFER_MAX_NUM_OF_RINGS && i > -1; i += inc)
    {
        if (!rdpa_buffer_object[i])
        {
            rdpa_buf->index = i;
            break;
        }
    }
    if (rdpa_buf->index == last_idx)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many RDPA Buffer objects\n");

    if (rdpa_buf->init_cfg.buf_size == rdpa_buffer_2K &&
        rdpa_buf->init_cfg.buf_type == rdpa_buffer_skb_and_data)
    {
        BDMF_TRACE_ERR("invalid buffsize for SKB_AND_DATA %d\n", rdpa_buf->init_cfg.alloc_ring_size);
        rc = BDMF_ERR_PARM;
        goto error;
    }

    bdmf_fastlock_init(&rdpa_buf->ring_lock);

    rdpa_buf->buf_ring_head = rdp_mm_aligned_alloc((rdpa_buf->init_cfg.alloc_ring_size * sizeof(uint32_t)), &rdpa_buf->buf_ring_head_phys);
    if (!rdpa_buf->buf_ring_head)
    {
        BDMF_TRACE_ERR("Failed to allocate ring %d\n", (int)rdpa_buf->index);
        rc = BDMF_ERR_NOMEM;
        goto error;
    }

    indx_ptr = (uint16_t *)rdp_mm_aligned_alloc((2 * sizeof(uint16_t)), &rdpa_buf->wr_idx_phys);
    if (!indx_ptr)
    {
        BDMF_TRACE_ERR("Failed to allocate indices for ring %d\n", (int)rdpa_buf->index);
        rc = BDMF_ERR_NOMEM;
        goto error;
    }

    rdpa_buf->wr_idx = indx_ptr;
    rdpa_buf->rd_idx = (uint16_t *)&indx_ptr[1];
    *rdpa_buf->wr_idx = htons(0);
    *rdpa_buf->rd_idx = htons(0);
    rdpa_buf->shadow_wr_idx = 0;
    rdpa_buf->shadow_rd_idx = 0;
    rdpa_buf->shadow_refresh_rate = SHADOW_REFRESH_RATE;

    /* Invalidate buffers idx to prevent using invalid buffers number in SW */
    memset(rdpa_buf->buf_ring_head, 0, sizeof(uint32_t) * rdpa_buf->init_cfg.alloc_ring_size);

#if defined(CONFIG_BCM_CACHE_COHERENCY)
    /* Before accessing the pointer in FW must do barrier */
    DMA_WMB();
#endif
    snprintf(mo->name, sizeof(mo->name), "rdpa_buffer/index=%d", (int)rdpa_buf->index);
    rdpa_buf_init_fw(rdpa_buf, (int16_t)rdpa_buf->index);
    rdpa_buffer_object[rdpa_buf->index] = mo;
#if !defined(__KERNEL__)
    sim_wait(10000); /* wait till FW fill the ring in simulator */
#endif
    return 0;

error:

    rdpa_buffer_object[rdpa_buf->index] = NULL;
#ifndef RDP_SIM
    if (rdpa_buf->buf_ring_head)
    {
        rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(rdpa_buf->buf_ring_head),
            rdpa_buf->init_cfg.alloc_ring_size * sizeof(uint32_t));
    }
    if (indx_ptr)
    {
        rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(indx_ptr),
            2 * sizeof(uint16_t));
    }
#endif
    rdpa_buf->buf_ring_head = NULL;

    return rc;
}

static void rdpa_buffer_destroy(struct bdmf_object *mo)
{
    rdpa_buffer_drv_priv_t *rdpa_buf = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t i, token_idx;

    if (rdpa_buf->index < 0 || rdpa_buf->index >= RDPA_BUFFER_MAX_NUM_OF_RINGS)
    {
        BDMF_TRACE_ERR("Invalid buffer index %d\n", (int)rdpa_buf->index);
        return;
    }
    if (mo != rdpa_buffer_object[rdpa_buf->index])
    {
        BDMF_TRACE_ERR("ring not registred %d\n", (int)rdpa_buf->index);
        return;
    }

    rdpa_buf_clear_fw_cfg(rdpa_buf->index); /* stop filling the ring in the FW task */
    bdmf_msleep(1000);

    for (i = 0; i < rdpa_buf->init_cfg.alloc_ring_size; i++)
    {
        token_idx = ((int32_t *)rdpa_buf->buf_ring_head)[i];
        if (token_idx & FPM_VALID_BIT)
        {
            drv_xpm_free_buffer(rdpa_buf->init_cfg.buf_size, token_idx);
        }
    }

#ifndef RDP_SIM
    rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(rdpa_buf->buf_ring_head),
        rdpa_buf->init_cfg.alloc_ring_size * sizeof(uint32_t));

    /* free both wr and rd indices */
    rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(rdpa_buf->wr_idx), 2 * sizeof(uint16_t));
#endif

    rdpa_buffer_object[rdpa_buf->index] = NULL;
    rdpa_buf->buf_ring_head = NULL;
    rdpa_buf->wr_idx = NULL;
    rdpa_buf->rd_idx = NULL;
    rdpa_buf->index = -1;
}

struct bdmf_aggr_type rdpa_buffer_init_cfg_type =
{
    .name = "rdpa_buffer_init_cfg", .struct_name = "rdpa_buffer_init_cfg_t",
    .help = "Initial RDPA Buffer Configuration",
    .size = sizeof(rdpa_buffer_init_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "type", .help = "Rdpa Buffer Type", .size = sizeof(rdpa_buffer_t),
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_buffer_type_enum_table,
            .offset = offsetof(rdpa_buffer_init_cfg_t, buf_type)
        },
        { .name = "prio", .help = "Ring priority (buffers for low or high priority traffic (0 for low, 1 for high)",
            .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_buffer_init_cfg_t, prio)
        },
        { .name = "buf_size", .help = "Size of a single buffer", .size = sizeof(rdpa_buffer_size),
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_buffer_size_enum_table,
            .offset = offsetof(rdpa_buffer_init_cfg_t, buf_size)
        },
        { .name = "alloc_ring_size", .help = "Size of the pre-allocated ring of buffers", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_buffer_init_cfg_t, alloc_ring_size),
            .min_val = 1
        },
        { .name = "reset_tail_offset",
            .help = "Offset from the end of the data to reset with 0. Optional. Most probably will be used for SKB data and the shared info.",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_buffer_init_cfg_t, reset_tail_offset)
        },
        { .name = "reset_tail_size",
            .help = "Size of the buffer to reset starting from reset_tail_offset. If 0, reset_tail_offset is ignored",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_buffer_init_cfg_t, reset_tail_size)
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(rdpa_buffer_init_cfg_type);

/* Object attribute descriptors */
static struct bdmf_attr rdpa_buffer_attrs[] = {
    { .name = "index", .help = "RDPA Buffer Index", .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .type = bdmf_attr_number, .offset = offsetof(rdpa_buffer_drv_priv_t, index),
        .max_val = RDPA_BUFFER_MAX_NUM_OF_RINGS - 1, .min_val = 0
    },
    { .name = "init_cfg", .help = "Initial RDPA Buffer Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_buffer_init_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_MANDATORY,
        .offset = offsetof(rdpa_buffer_drv_priv_t, init_cfg),
    },
    { .name = "buf_ring_head", .help = "Ring head pointer",
        .type = bdmf_attr_pointer,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_AUTO_GEN, .size = sizeof(void *),
        .offset = offsetof(rdpa_buffer_drv_priv_t, buf_ring_head),
    },
    { .name = "dbg", .help = "dbg action when set", /* temporary ? */
        .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_WRITE | BDMF_ATTR_NO_AUTO_GEN, .size = sizeof(uint32_t),
        .offset = offsetof(rdpa_buffer_drv_priv_t, dbg),
        .write = rdpa_buffer_dbg_write
    },
    /* TODO: Add threshoulds configurations and stats */
    BDMF_ATTR_LAST
};

struct bdmf_type buffer_drv = {
    .name = "buffer",
    .parent = "system",
    .description = "RDPA Buffers pool management",
    .drv_init = rdpa_buffer_init,
    .drv_exit = rdpa_buffer_exit,
    .pre_init = rdpa_buffer_pre_init,
    .post_init = rdpa_buffer_post_init,
    .destroy = rdpa_buffer_destroy,
    .extra_size = sizeof(rdpa_buffer_drv_priv_t),
    .aattr = rdpa_buffer_attrs,
    .max_objs = RDPA_BUFFER_MAX_NUM_OF_RINGS,
};
DECLARE_BDMF_TYPE(rdpa_buffer, buffer_drv);

/** Get buffer object by index
 * \param[in] _index_    Object index
 * \param[out] rdpa_buffer_obj    Object handle
 * \return    0=OK or error <0
 */
int rdpa_buffer_get(bdmf_index _index_, bdmf_object_handle *rdpa_buffer_obj)
{
    if ((unsigned long)_index_ >= RDPA_BUFFER_MAX_NUM_OF_RINGS)
        return BDMF_ERR_RANGE;
    if (!rdpa_buffer_object[_index_] || rdpa_buffer_object[_index_]->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(rdpa_buffer_object[_index_]);
    *rdpa_buffer_obj = rdpa_buffer_object[_index_];
    return 0;
}

/* buffer debug function */
#define HUMANTEST_SCENARIO 1
#define UNITEST_SCENARIO 2
#define MULTI_ALOC_TEST_SCENARIO 3

#define BURST_SIZE 10
static int rdpa_buffer_dbg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    rdpa_buffer_drv_priv_t *priv = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t dbg = *(uint32_t *)val;
    bdmf_trace_level_t orig_trace_level = bdmf_trace_level(&buffer_drv);
    void *pbuffer[BURST_SIZE];
    int32_t i, j;
    int32_t rc = BDMF_ERR_OK;

#if defined(RDP_SIM)
    bdmf_usleep(10000);
#endif

    bdmf_trace_level_set(&buffer_drv, bdmf_trace_level_debug);
    priv->shadow_refresh_rate = SHADOW_REFRESH_RATE_DBG;

    if (*priv->wr_idx == *priv->rd_idx)
    {
        BDMF_TRACE_ERR("rdpa buffer empty\n");
        return BDMF_ERR_NOENT;
    }

    if (dbg == UNITEST_SCENARIO)
    {
        uint32_t succeed = 0, failed = 0;
        /* unitest scenario:
        *    1. allocate high priority ring: - will be done in the scapy
        *    2. allocate low priority ring: - will be done in the scapy
        *    3. get and free all ring elements twice from high priority: done here
        *    4. get and free all ring elements twice from high priority: done here
        *    5. delete high priority ring: - will be done in the scapy
        *    6. delete low priority ring: - will be done in the scapy
        *    7. ut check automaticaly if no resrved fpms.
        */

        BDMF_TRACE_DBG("1step: Print ring status:\n");
        BDMF_TRACE_DBG("shadow_rd_idx %d, rd_idx %d, wr_idx %d\n", priv->shadow_rd_idx, ntohs(*priv->rd_idx), ntohs(*priv->wr_idx));
        for (i = 0; i < priv->init_cfg.alloc_ring_size; i++)
        {
            BDMF_TRACE_DBG("%d\t0x%x\n", i, ((uint32_t *)priv->buf_ring_head)[i]);
        }

        for (i = 0; i < 500000; i++)
        {
            int alloc_ok = 0;
            for (j = 0; j < BURST_SIZE; j++)
            {
                pbuffer[alloc_ok] = NULL;
                rc = rdpa_buffer_alloc(mo, (void **)&pbuffer[alloc_ok]);

                if (rc || !pbuffer[alloc_ok])
                {
                    failed++;
                }
                else
                {
                    alloc_ok++;
                    succeed++;
                    memset(pbuffer[alloc_ok - 1], 0, 1000);
                }
            }
            for (j = 0; j < alloc_ok; j++)
                rdpa_buffer_free(pbuffer[j]);
        }
        bdmf_trace("Buffer alloc succeed %d, failed %d\n", succeed, failed);
        BDMF_TRACE_DBG("2step: Print ring status:\n");
        BDMF_TRACE_DBG("shadow_rd_idx %d, rd_idx %d, wr_idx %d\n", priv->shadow_rd_idx, ntohs(*priv->rd_idx), ntohs(*priv->wr_idx));
        for (i = 0; i < priv->init_cfg.alloc_ring_size; i++)
        {
            BDMF_TRACE_DBG("%d\t0x%x\n", i, ((uint32_t *)priv->buf_ring_head)[i]);
        }
    }
    else if (dbg == HUMANTEST_SCENARIO) /* developer test scenario: dbg prints to terminal */
    {
        BDMF_TRACE_DBG("1step: Print ring status:\n");
        BDMF_TRACE_DBG("shadow_rd_idx %d, rd_idx %d, wr_idx %d\n", priv->shadow_rd_idx, ntohs(*priv->rd_idx), ntohs(*priv->wr_idx));
        for (i = 0; i < priv->init_cfg.alloc_ring_size; i++)
        {
            BDMF_TRACE_DBG("%d\t0x%x\n", i, ((uint32_t *)priv->buf_ring_head)[i]);
        }

        BDMF_TRACE_DBG("2step: get buffers\n");
        for (i = 0; i < priv->init_cfg.alloc_ring_size - 1; i++)
        {
            rdpa_buffer_alloc(mo, &pbuffer[0]);
            BDMF_TRACE_DBG("buffer %p\n", pbuffer[0]);
        }
        BDMF_TRACE_DBG("3step: Print ring status:\n");
        BDMF_TRACE_DBG("shadow_rd_idx %d, rd_idx %d, wr_idx %d\n", priv->shadow_rd_idx, ntohs(*priv->rd_idx), ntohs(*priv->wr_idx));
        for (i = 0; i < priv->init_cfg.alloc_ring_size; i++)
        {
            BDMF_TRACE_DBG("%d\t0x%x\n", i, ((uint32_t *)priv->buf_ring_head)[i]);
        }
    }
    else if (dbg == MULTI_ALOC_TEST_SCENARIO) /* developer test scenario: allocate and free multi buffers */
    {
        void *tail;
        rc = rdpa_buffer_alloc_mult(mo, 2, &pbuffer[0], &tail);
        BDMF_TRACE_DBG("buffer[0] %p, buffer[1] %p\n", pbuffer[0], pbuffer[1]);
        BDMF_TRACE_DBG("tail %p\n", tail);
    }
    priv->shadow_refresh_rate = SHADOW_REFRESH_RATE;
    bdmf_trace_level_set(&buffer_drv, orig_trace_level);

    return rc;
}

static inline int __single_buffer_alloc(rdpa_buffer_drv_priv_t *rdpa_buf, void **buffer_ptr)
{
    uint32_t token, rc;

    {
        bdmf_fastlock_lock(&rdpa_buf->ring_lock);
        rdpa_buf->shadow_wr_idx = ntohs(*rdpa_buf->wr_idx);

        if (rdpa_buf->shadow_wr_idx != rdpa_buf->shadow_rd_idx) /* check if not empty */
        {
            rdpa_buf->shadow_rd_idx = (rdpa_buf->shadow_rd_idx + 1) & ~(rdpa_buf->init_cfg.alloc_ring_size);

            token = ((uint32_t *)rdpa_buf->buf_ring_head)[rdpa_buf->shadow_rd_idx];
            if (!(token & FPM_VALID_BIT)) /* paranoya check */
            {
                BDMF_TRACE_ERR("invalid token id, shadow_rd_idx %d\n", rdpa_buf->shadow_rd_idx);
                bdmf_fastlock_unlock(&rdpa_buf->ring_lock);
                rc = BDMF_ERR_INTERNAL;
                goto error;
            }

            /* invalidate the buffer: */
           ((uint32_t *)rdpa_buf->buf_ring_head)[rdpa_buf->shadow_rd_idx] = 0;

            /* check if update the real counter by shadow */
            if ((rdpa_buf->shadow_rd_idx & (rdpa_buf->shadow_refresh_rate - 1)) == 0)
            {
                *rdpa_buf->rd_idx = htons(rdpa_buf->shadow_rd_idx);
                /* Before accessing the pointer in FW must do barrier */
                WMB();
#ifdef RDP_SIM
                /* wake up FW FPM refill task for simulator anyway */
                rdp_runner_cpu_task_wakeup(get_runner_idx(CPU_RINGS_FPM_REFILL_CORE_NUMBER), CPU_FPM_BUFMNG_RELEASE_TASK);
#endif
            }
        }
        else
        {
            /* ring is empty */
            /* BDMF_TRACE_ERR("Trying to alloc from empty ring, shadow_rd_idx %d, shadow_wr_idx %d\n", rdpa_buf->shadow_rd_idx, rdpa_buf->shadow_wr_idx); */
            bdmf_fastlock_unlock(&rdpa_buf->ring_lock);
            rc = BDMF_ERR_NOENT;
            goto error;
        }
        bdmf_fastlock_unlock(&rdpa_buf->ring_lock);
    }


    *buffer_ptr = drv_xpm_buffer_id_to_virt(token);

    return BDMF_ERR_OK;

error:

    *buffer_ptr = NULL;

    return rc;
}

/* Allocate aray of XPM buffers from desired type */
int rdpa_buffer_alloc_mult(bdmf_object_handle rdpa_buffer_ring, uint8_t num_of_bufs, void **buffer_head,
    void **buffer_tail)
{
    int i;
    void **buffer_ptr = buffer_head;

    rdpa_buffer_drv_priv_t *rdpa_buf = NULL;

    if (likely(rdpa_buffer_ring))
    {
        rdpa_buf = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(rdpa_buffer_ring);

        for (i = 0; i < num_of_bufs;  i++)
        {
            if (__single_buffer_alloc(rdpa_buf, buffer_ptr))
            {
                goto error;
            }

            *buffer_tail = *buffer_ptr++;
        }
    }
    else
    {
        uint32_t rc, token;

        for (i = 0; i < num_of_bufs;  i++)
        {
            /* If buffer type is not supplied, the implementation is similar to non-BPM: ignore num_of_buffers. */
            rc = drv_xpm_alloc_buffer(RDPA_BPM_BUFFER_2K, &token, 0);
            if (rc)
            {
                goto error;
            }
            *buffer_ptr = drv_xpm_buffer_id_to_virt(token);
            *buffer_tail = *buffer_ptr++;
         }
    }

    return 0;

error:

    /* BDMF_TRACE_ERR("Buffer alloc failure\n"); */
    if (*buffer_head != NULL)
    {
        rdpa_buffer_free_mult(i, buffer_head);
        *buffer_head = NULL;
    }
    *buffer_tail = NULL;

    return BDMF_ERR_NOMEM;
}

int rdpa_buffer_alloc(bdmf_object_handle rdpa_buffer_ring, void **buffer_ptr)
{
    rdpa_buffer_drv_priv_t *rdpa_buf = NULL;

    if (likely(rdpa_buffer_ring))
    {
        rdpa_buf = (rdpa_buffer_drv_priv_t *)bdmf_obj_data(rdpa_buffer_ring);
        return __single_buffer_alloc(rdpa_buf, buffer_ptr);
    }
    else
    {
       uint32_t rc, token;
        /* If buffer type is not supplied, the implementation is similar to non-BPM: ignore num_of_buffers. */
       rc = drv_xpm_alloc_buffer(RDPA_BPM_BUFFER_2K, &token, 0);
       if (!rc)
       {
           *buffer_ptr = drv_xpm_buffer_id_to_virt(token);
       }

       return rc;
    }
}

/***************************************************************************
 * Additional manually-written functions
 **************************************************************************/
/* Init/exit module. Cater for GPL layer */

#ifdef BDMF_DRIVER_GPL_LAYER
extern int (*f_rdpa_buffer_get)(bdmf_index _index_, bdmf_object_handle *rdpa_buffer_obj);

/* Allocate a buffer and return a virtual address */
extern int (*f_rdpa_buffer_alloc)(bdmf_object_handle rdpa_buffer_ring, void **buffer_ptr);
extern int (*f_rdpa_buffer_alloc_mult)(bdmf_object_handle rdpa_buffer_ring, uint8_t num_of_buffers, void **buffer_head,
    void **buffer_tail);
extern void (*f_rdpa_buffer_free)(void *buffer_ptr);


/* Additional APIs will be defined and implemented according to the usage needs */
#endif

static int rdd_rings_db_reset(void)
{
    /* TODO: Reset all rings database in SRAM. This way, until the objects are created, per-ring type definition will
     * stand for raw buffers */
    return 0;
}

static int rdpa_buffer_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_buffer_drv = rdpa_buffer_drv;
    f_rdpa_buffer_get = rdpa_buffer_get;
    f_rdpa_buffer_alloc = rdpa_buffer_alloc;
    f_rdpa_buffer_free = rdpa_buffer_free;
    f_rdpa_buffer_alloc_mult = rdpa_buffer_alloc_mult;
#endif

    rdd_rings_db_reset();
    return 0;
}

static void rdpa_buffer_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_buffer_drv = NULL;
    f_rdpa_buffer_get = NULL;
    f_rdpa_buffer_alloc = NULL;
    f_rdpa_buffer_alloc_mult = NULL;
#endif
}

/* set ring cfg table in the FW */
static void rdpa_buf_init_fw(rdpa_buffer_drv_priv_t *rdpa_buf, int16_t index)
{
    uint32_t addr_l, addr_h;

    __rdp_prepare_ptr_address_phys((uintptr_t)rdpa_buf->buf_ring_head_phys, &addr_l, &addr_h);
    RDD_FPM_RING_CFG_ENTRY_BASE_ADDR_WRITE_G(addr_l, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, 0);
    RDD_FPM_RING_CFG_ENTRY_BASE_ADDR_WRITE_G(addr_h, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, 1);

    __rdp_prepare_ptr_address_phys((uintptr_t)rdpa_buf->wr_idx_phys, &addr_l, &addr_h);
    RDD_FPM_RING_CFG_ENTRY_IDX_ADDR_WRITE_G(addr_l, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, 0);
    RDD_FPM_RING_CFG_ENTRY_IDX_ADDR_WRITE_G(addr_h, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, 1);

    RDD_FPM_RING_CFG_ENTRY_CLR_TAIL_OFFSET_WRITE_G(rdpa_buf->init_cfg.reset_tail_offset, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_CLR_TAIL_SIZE_WRITE_G(rdpa_buf->init_cfg.reset_tail_size, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_PRIO_WRITE_G(rdpa_buf->init_cfg.prio, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);

    RDD_FPM_RING_CFG_ENTRY_IS_VALID_WRITE_G(1, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_BUFFER_SIZE_WRITE_G(rdpa_buf->init_cfg.buf_size, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);

    RDD_FPM_RING_CFG_ENTRY_BUFFER_NUMS_WRITE_G(rdpa_buf->init_cfg.alloc_ring_size, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
}

/* clear ring cfg table in the FW */
static void rdpa_buf_clear_fw_cfg(int16_t index)
{
    int32_t i;
    RDD_FPM_RING_CFG_ENTRY_IS_VALID_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);

    for (i = 0; i < RDD_FPM_RING_CFG_ENTRY_BASE_ADDR_NUMBER; i++)
    {
        RDD_FPM_RING_CFG_ENTRY_IDX_ADDR_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, i);
        RDD_FPM_RING_CFG_ENTRY_IDX_ADDR_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index, i);
    }

    RDD_FPM_RING_CFG_ENTRY_CLR_TAIL_OFFSET_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_PRIO_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_CLR_TAIL_SIZE_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_BUFFER_SIZE_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
    RDD_FPM_RING_CFG_ENTRY_BUFFER_NUMS_WRITE_G(0, RDD_FPM_RING_CFG_TABLE_ADDRESS_ARR, index);
}
#else

int rdpa_buffer_alloc(bdmf_object_handle rdpa_buffer_ring, void **buffer_ptr)
{
    return rdpa_buffer_alloc_mult(rdpa_buffer_ring, 1, buffer_ptr, buffer_ptr);
}
/* Allocate aray of XPM buffers from desired type */
int rdpa_buffer_alloc_mult(bdmf_object_handle rdpa_buffer_ring, uint8_t num_of_bufs, void **buffer_head,
    void **buffer_tail)
{
    int rc, i;
    uint32_t token;
    void **buffer_ptr = buffer_head;

    for (i = 0; i < num_of_bufs;  i++)
    {
        *buffer_ptr = NULL; /* invalidate buffer ptr before the use */


        /* If buffer type is not supplied, the implementation is similar to non-BPM: ignore num_of_buffers. */
        rc = drv_xpm_alloc_buffer(RDPA_BPM_BUFFER_2K, &token, 0);
        if (rc)
            goto error;

        *buffer_ptr = drv_xpm_buffer_id_to_virt(token);
        BDMF_TRACE_DBG("rdpa_buffer_alloc_mult buffer_ptr %p\n", *buffer_ptr);

        *buffer_tail = *buffer_ptr++;
    }

    return 0;

error:
    BDMF_TRACE_ERR("Buffer alloc failure\n");

    if (*buffer_head != NULL)
    {
        rdpa_buffer_free_mult(i, buffer_head);
        *buffer_head = NULL;
    }
    *buffer_tail = NULL;

    return BDMF_ERR_NOMEM;
}
#endif

/* free fpm to the system */
void rdpa_buffer_free_mult(uint8_t num_of_bufs, void **buffer_head)
{
    int32_t i, token_idx;
    void *buffer_ptr;
    void *list_head, *list_tail;

    list_head = NULL;
    list_tail = NULL;

    for (i = 0; (i < num_of_bufs) && buffer_head; i++)
    {
        buffer_ptr = *buffer_head++;
        if (unlikely(buffer_ptr == NULL))
            break;

        token_idx = drv_xpm_buffer_virt_to_id(buffer_ptr);
        if (unlikely(token_idx == (int32_t)-1))
        {
            /* TODO: Review bdmf_sysb_free usage - it expects pNBuff_t, not raw pointer */
            bdmf_sysb_free(buffer_ptr);
        }
        else
        {
            drv_xpm_free_buffer_list_link(token_idx, &list_head, &list_tail);
        }
    }
    drv_xpm_free_buffer_list_flush(list_head, list_tail);
}

void rdpa_buffer_free(void *buffer_ptr)
{
    int32_t token_idx;

    if (unlikely(buffer_ptr == NULL))
        return;

    token_idx = drv_xpm_buffer_virt_to_id(buffer_ptr);
    if (unlikely(token_idx == (int32_t)-1))
    {
        /* TODO: Review bdmf_sysb_free usage - it expects pNBuff_t, not raw pointer */
        bdmf_sysb_free(buffer_ptr);
    }
    else
    {
        drv_xpm_free_buffer(0, token_idx);
    }
}


