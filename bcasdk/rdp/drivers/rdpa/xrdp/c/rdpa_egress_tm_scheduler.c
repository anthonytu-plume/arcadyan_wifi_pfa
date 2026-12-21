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
/*
 * rdpa_egress_tm_ex.c
 *
 * rdpa_egress_tm interface toward XRDP-specific RDD implementations.
 */
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_types.h"
#include "rdd.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_egress_tm_ex.h"
#include "rdd_common.h"
#include "rdd_scheduling.h"

#ifdef XRDP_CODEL
#include "rdd_codel.h"
#endif
#ifdef XRDP_PI2
#include "rdd_pi2.h"
#endif
#ifdef XRDP_DUALQ_L4S
#include "rdd_laqm.h"
#endif

#include "rdp_drv_qm.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "data_path_init.h"

typedef struct {
   uint16_t start_index;
   uint16_t num_of_queues;
} pool_status;

#define NUM_SCHEDULER_TYPES         (RDD_SCHED_TYPE_NUM)
/* Round up because we use FFS on 64 bit chunks. Note: do not confuse with legacy RDPA_SCHED_ID__MAX */
#define NUM_SCHED_IDS               ROUND_UP((TM_NUM_OF_IDENTITY * NUM_SCHEDULER_TYPES * MAX_NUM_SCHEDULERS_PER_TYPE), 64)


static uint64_t rdd_schedulers_free_mask[TM_NUM_OF_IDENTITY][NUM_SCHEDULER_TYPES];
static uint8_t pool_of_queues_eth[MAX_TM_CORES_PER_DIRECTION][(RDD_ETH_TM_SCHEDULER_POOL_SIZE/8) + 1];
static uint8_t pool_of_queues_pon[1][(RDD_PON_TM_SCHEDULER_POOL_SIZE/8) + 1];
static uint8_t pool_of_queues_sq[1][(RDD_SQ_TM_SCHEDULER_POOL_SIZE/8) + 1];


static pool_status pool_status_eth[MAX_TM_CORES_PER_DIRECTION][NUM_SCHEDULER_TYPES][MAX_NUM_SCHEDULERS_PER_TYPE];
static pool_status pool_status_pon[1][NUM_SCHEDULER_TYPES][MAX_NUM_SCHEDULERS_PER_TYPE];
static pool_status pool_status_sq[1][NUM_SCHEDULER_TYPES][MAX_NUM_SCHEDULERS_PER_TYPE];
extern rdd_tm_entity_info schedulers_info[TM_NUM_OF_IDENTITY];

uint64_t rdd_rl_free_mask[TM_NUM_OF_IDENTITY][2];
uint32_t rdd_primary_scheduler_descriptor_get_secondary_scheduler_vector(tm_identifier_e tm_identity, uint8_t scheduler_index);

extern tm_qtm_ctl_t *egress_tm_qtm_ctl_get(struct bdmf_object *mo, tm_channel_t *channel);
extern void rdd_common_scheduler_descriptor_set_dwrr_offsets(tm_identifier_e tm_identity, uint8_t scheduler_index, rdpa_rdd_sched_type_t scheduler_type,
                                                             rdpa_tm_rl_rate_mode rl_rate_mode, uint8_t dwrr_offset);
extern void rdd_primary_scheduler_descriptor_set_secondary_scheduler_vector(tm_identifier_e tm_identity, uint8_t scheduler_index, uint32_t secondary_scheduler_vector);
extern void queue_pool_write(tm_identifier_e tm_identity, uint8_t scheduler_index, rdpa_rdd_sched_type_t scheduler_type, uint8_t entry, uint8_t val);
extern void rdd_secondary_scheduler_descriptor_set_quatnum_number(tm_identifier_e tm_identity, uint8_t scheduler_index, uint8_t quatnum_number);

struct sched_id_data {
    rdpa_rdd_sched_type_t type;
    uint8_t index;
    tm_identifier_e tm_identity;
};

typedef struct sched_id_data sched_id_data_t;

struct sched_id_db {
    sched_id_data_t data[NUM_SCHED_IDS];                        /* sched_id to scheduler type and index */
    uint64_t pool[NUM_SCHED_IDS / 64];                          /* 1 - free, 0 - in use */
    sched_id_t sched_id[TM_NUM_OF_IDENTITY][NUM_SCHEDULER_TYPES][MAX_NUM_SCHEDULERS_PER_TYPE];   /* tm_identity + type + index to sched_id */
};

typedef struct sched_id_db sched_id_db_t;

sched_id_db_t sched_id_db;

void sched_id_init(void);
uint16_t get_num_sched_ids(void);
bdmf_error_t sched_id_get(sched_id_t *p_sched_id);
int sched_id_in_use(sched_id_t sched_id);
rdpa_rdd_sched_type_t get_scheduler_type(sched_id_t sched_id);
uint8_t get_scheduler_index(sched_id_t sched_id);
sched_id_t get_sched_id(uint8_t scheduler_index, rdpa_rdd_sched_type_t scheduler_type, tm_identifier_e tm_identity);
uint8_t get_pool_at(uint8_t *pool, int index);
void set_pool_at(uint8_t *pool, int index, uint8_t val);
bdmf_error_t _rdpa_rdd_sched_alloc(tm_identifier_e tm_identity, rdpa_rdd_sched_type_t scheduler_type, sched_id_t *p_rdpa_sched_id, 
    int16_t channel_id, uint32_t required_num_of_q, uint32_t *first_q_index);


void sched_id_init(void)
{
    memset(sched_id_db.pool, 0xff, sizeof(sched_id_db.pool));
    memset(sched_id_db.sched_id, 0xff, sizeof(sched_id_db.sched_id));
}

uint16_t get_num_sched_ids(void)
{
    return NUM_SCHED_IDS;
}

/* Retrieve a unique sched_id by finding the first set bit in the array of bitmaps.
 * sched_id is global in the sense that it doesn't care what is the scheduler type or identity.
 * Zero means no free sched_id.
 */
bdmf_error_t sched_id_get(sched_id_t *p_sched_id)
{
    int i, result, relative_index;

    for (i = 0; i < (NUM_SCHED_IDS / 64); i++)
    {
        result = brcm_ffsll(sched_id_db.pool[i]);
        /* result == 0 means not set bit found */
        if (result) {
            relative_index = result - 1;
            sched_id_db.pool[i] &= ~(1ULL << relative_index);
            *p_sched_id = (i * 64) + relative_index;
            return BDMF_ERR_OK;
        }
    }
    return BDMF_ERR_NORES;
}

/* release the unique sched_id, so it can be reused */
static void sched_id_put(sched_id_t sched_id)
{
    int i, relative_index;

    i = sched_id / 64;
    relative_index = sched_id % 64;
    sched_id_db.pool[i] |= 1ULL << relative_index;
}

int sched_id_in_use(sched_id_t sched_id)
{
    uint64_t bitmap;

    /* invalid sched_id returns "in use" */
    if (sched_id >= NUM_SCHED_IDS)
        return 1;

    /* flip the bits so '1' indicates in use */
    bitmap = ~sched_id_db.pool[sched_id/64];

    /* zero all other bits */
    bitmap &= 1ULL << (sched_id % 64);

    return !!bitmap;
}

static bdmf_error_t sched_id_alloc_add(rdpa_rdd_sched_type_t type, uint16_t index, sched_id_t *p_sched_id, tm_identifier_e tm_identity)
{
    if ((type != RDD_SCHED_TYPE_PRIMARY) && (type != RDD_SCHED_TYPE_SECONDARY))
        return BDMF_ERR_PARM;

    /* get a unique sched_id */
    if (sched_id_get(p_sched_id))
        return BDMF_ERR_NORES;

    sched_id_db.data[*p_sched_id].type = type;
    sched_id_db.data[*p_sched_id].index = index;
    sched_id_db.data[*p_sched_id].tm_identity = tm_identity;
    sched_id_db.sched_id[tm_identity][type][index] = *p_sched_id;

    return BDMF_ERR_OK;
}

static bdmf_error_t sched_id_del(sched_id_t sched_id)
{
    rdpa_rdd_sched_type_t type;
    uint16_t index;
    uint8_t tm_identity;

    if (!sched_id_in_use(sched_id))
        return BDMF_ERR_PARM;

    sched_id_put(sched_id);

    type = sched_id_db.data[sched_id].type;
    index = sched_id_db.data[sched_id].index;
    tm_identity = sched_id_db.data[sched_id].tm_identity;
    sched_id_db.sched_id[tm_identity][type][index] = RDPA_SCHED_ID_UNASSIGNED;

    return BDMF_ERR_OK;
}

rdpa_rdd_sched_type_t get_scheduler_type(sched_id_t sched_id)
{
    /* primary egress_tm sometimes has sched_id unassigned. This is valid cuz it is derived from the channel */
    if (sched_id == RDPA_SCHED_ID_UNASSIGNED)
        return RDD_SCHED_TYPE_PRIMARY;

    return sched_id_db.data[sched_id].type;
}

uint8_t get_scheduler_index(sched_id_t sched_id)
{
    /* assumes valid sched_id */
    return sched_id_db.data[sched_id].index;
}

sched_id_t get_sched_id(uint8_t scheduler_index, rdpa_rdd_sched_type_t scheduler_type, tm_identifier_e tm_identity)
{
    return sched_id_db.sched_id[tm_identity][scheduler_type][scheduler_index];
}

static void _rdpa_rdd_check_init(void)
{
    static int first_time = 1;
    int i, j;

    /* Called for the 1st time, initialize use_masks in accordance with
     * total number of available schedulers
     */

    if (!first_time)
        return;

    sched_id_init();

    for (i = 0; i < TM_NUM_OF_IDENTITY; i++)
    {
        rdd_schedulers_free_mask[i][RDD_SCHED_TYPE_PRIMARY] = mask_according_to_object_size_set(RDD_BASIC_SCHEDULER__NUM_OF);
        rdd_schedulers_free_mask[i][RDD_SCHED_TYPE_SECONDARY] = mask_according_to_object_size_set(RDD_SECONDARY_SCHEDULER__NUM_OF);
        rdd_rl_free_mask[i][0] = RDPA_RL_FREE_MASK;
        rdd_rl_free_mask[i][1] = RDPA_RL_FREE_MASK;
    }

    for (i = 0; i < MAX_TM_CORES_PER_DIRECTION; i++)
    {
        for (j = 0; j < (RDD_ETH_TM_SCHEDULER_POOL_SIZE/8) + 1; j++)
        {
            pool_of_queues_eth[i][j] = 0;
        }
    }

    for (j = 0; j < (RDD_PON_TM_SCHEDULER_POOL_SIZE/8) + 1; j++)
    {
        pool_of_queues_pon[0][j] = 0;
    }

    first_time = 0;
}

/* Destroy scheduler.
 */
void _rdpa_rdd_sched_destroy(tm_channel_t *channel, int16_t *p_rdpa_sched_id)
{
    if (*p_rdpa_sched_id != RDPA_SCHED_ID_UNASSIGNED)
    {
        _rdpa_rdd_sched_free(channel->tm_identity, *p_rdpa_sched_id);
        *p_rdpa_sched_id = RDPA_SCHED_ID_UNASSIGNED;
    }
}

/* Destroy rate controller.
 * For now just release the index. In the future we might
 * have to do more cleanups on RDD level
 */
void _rdpa_rdd_rl_destroy(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level, rdpa_tm_rl_rate_mode type, int16_t *p_rdpa_rc_id)
{
    if (*p_rdpa_rc_id == RDPA_RL_ID_UNASSIGNED)
        return;

    _rdpa_rdd_rl_free(mo, tm_identity, is_sched_level, *p_rdpa_rc_id, type);
    *p_rdpa_rc_id = RDPA_RL_ID_UNASSIGNED;
}

/* Create and configure basic / complex rate limiter */
bdmf_error_t _rdpa_rdd_rl_create(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level,
    int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id)
{
    bdmf_error_t err;
    /* Allocate RC index */
    err = _rdpa_rdd_rl_alloc(mo, tm_identity, is_sched_level, rl_rate_mode, qm_queue_index, p_rdpa_rc_id);
    if (err)
        return err;

    /* Configure rate controller */
    err = _rdpa_rdd_rl_configure(mo, tm_identity, *p_rdpa_rc_id, is_sched_level, qm_queue_index, rl_rate_mode, cfg, 1);
    if (err)
        _rdpa_rdd_rl_destroy(mo, tm_identity, is_sched_level, rl_rate_mode, p_rdpa_rc_id);

    return err;
}

/* Create / destroy / configure basic / complex rate limiter */
bdmf_error_t _rdpa_rdd_rl_reconfigure(struct bdmf_object *mo,  tm_identifier_e tm_identity,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode,
    rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id)
{
    bdmf_error_t err = BDMF_ERR_OK;

    if  ((!cfg) || (cfg->af_rate >= RDD_RATE_UNLIMITED))
        _rdpa_rdd_rl_destroy(mo, tm_identity, is_sched_level, rl_rate_mode, p_rdpa_rc_id);
    else 
    {
        rdpa_rdd_rl_configure_burst(mo, cfg);

        if (*p_rdpa_rc_id == RDPA_RL_ID_UNASSIGNED)
            err = _rdpa_rdd_rl_create(mo, tm_identity, is_sched_level, qm_queue_index, rl_rate_mode, cfg, p_rdpa_rc_id);
        else
            err = _rdpa_rdd_rl_configure(mo, tm_identity, *p_rdpa_rc_id, is_sched_level, qm_queue_index, rl_rate_mode, cfg, 0);
    }
    return err;
}

/* Destroy top-level scheduler */
void rdpa_rdd_top_sched_destroy(struct bdmf_object *mo, tm_channel_t *channel)
{
    _rdpa_rdd_sched_destroy(channel, &channel->sched_id);
    _rdpa_rdd_rl_destroy(mo, channel->tm_identity, 1, rdpa_tm_rl_single_rate, &channel->rc_id);
}

/* Create top-level scheduler */
bdmf_error_t rdpa_rdd_top_sched_create(struct bdmf_object *mo, tm_channel_t *channel, const rdd_sched_cfg_t *cfg)
{
    bdmf_error_t err = BDMF_ERR_OK;
    sched_id_t sched_id = RDPA_SCHED_ID_UNASSIGNED;
    rdpa_rdd_sched_type_t sched_type;

    if (cfg->level == rdpa_tm_level_secondary)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Secondary level scheduler must be a subsidiary scheduler\n");

    _rdpa_rdd_check_init();

    channel->sched_id = RDPA_SCHED_ID_UNASSIGNED;
    channel->rc_id = RDPA_RL_ID_UNASSIGNED;

    sched_type = RDD_SCHED_TYPE_PRIMARY;
    
    channel->rl_rate_mode = cfg->rl_rate_mode;

    err = _rdpa_rdd_sched_create(mo, channel, sched_type,
        cfg, RDPA_SCHED_ID_UNASSIGNED, &sched_id, &channel->sched_mode);
    if (err)
        return err;

    channel->sched_id = sched_id;
   
    return err;
}

uint8_t get_pool_at(uint8_t *pool, int index)
{
    return (pool[(index/8)] & (1 << (index % 8))) != 0; 
}

void set_pool_at(uint8_t *pool, int index, uint8_t val)
{
    pool[(index/8)] = pool[(index/8)] & (~(1 << (index % 8)));
    pool[(index/8)] = pool[(index/8)] | ((val << (index % 8)));
}

/* Allocate scheduler index */
bdmf_error_t _rdpa_rdd_sched_alloc(tm_identifier_e tm_identity, rdpa_rdd_sched_type_t scheduler_type, sched_id_t *p_rdpa_sched_id, 
    int16_t channel_id, uint32_t required_num_of_q, uint32_t *first_q_index)
{
    uint64_t *p_mask;
    int index;
    int start_q_index;
    int run_q_index;
    uint8_t *pool;
    uint32_t pool_size;
    uint8_t found_queues = 0;
    uint32_t empty_queues = 0;
    bdmf_error_t err;

    /* check for available queues in pool */
    BDMF_TRACE_INFO("tm_id=%d try to allocate %d queues\n", (int)tm_identity, required_num_of_q);
    if (channel_is_eth(tm_identity))
    {
        pool = &pool_of_queues_eth[tm_identity - TM_ETH_START][0];
        pool_size = RDD_ETH_TM_SCHEDULER_POOL_SIZE;
    }
    else if (channel_is_pon(tm_identity))
    {
        pool = &pool_of_queues_pon[0][0];
        pool_size = RDD_PON_TM_SCHEDULER_POOL_SIZE;
    }
    else if (channel_is_eth_sq(tm_identity))
    {
        pool = &pool_of_queues_sq[0][0];
        pool_size = RDD_SQ_TM_SCHEDULER_POOL_SIZE;
    }
    else
    {
        return BDMF_ERR_PARM;
    }

    for (start_q_index = 0; start_q_index < pool_size; start_q_index++)
    {
        if (get_pool_at(pool, start_q_index) == 0)
        { /* found potencial start location */
            found_queues = 1;
            empty_queues++;
            for (run_q_index = start_q_index; run_q_index < start_q_index + required_num_of_q; run_q_index++)
            {
                if ((run_q_index >= pool_size) || get_pool_at(pool, run_q_index) != 0)
                {
                    found_queues = 0;
                    break;
                }
            }
            if (found_queues == 1)
            {
                *first_q_index = start_q_index;
                break;
            }
        }
    }

    if (found_queues == 0)
    {
        BDMF_TRACE_ERR("no resource - cant allocate queues, number of empty queues are %d, start_q=%d pool_size=%d required_queues=%d alloc order is:\n", 
            empty_queues, start_q_index, pool_size, required_num_of_q);
        
        for (start_q_index = 0; start_q_index < pool_size; start_q_index++)
        {
            if (start_q_index % 32 == 0)
                BDMF_TRACE_ERR("\n");  
            BDMF_TRACE_ERR("%d ", get_pool_at(pool, start_q_index));
        }
        BDMF_TRACE_ERR("\n");
        BDMF_TRACE_RET(BDMF_ERR_NORES, "no resource - cant allocate queues\n");
    }

    /* check for available scheduler index */
    p_mask = &rdd_schedulers_free_mask[tm_identity][scheduler_type];
    index = brcm_ffsll(*p_mask);

    /* brcm_ffsll returns 1-based bit index. 0=not found */
    if (!index)
        BDMF_TRACE_RET(BDMF_ERR_NORES, "no resource - cant allocate scheduler\n");

    index = index - 1;

    /* check and reserve scheduler id */
    err = sched_id_alloc_add(scheduler_type, index, p_rdpa_sched_id, tm_identity);
    if (err)
         BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "failed to allocate scheduler id\n");

    /* reserve scheduler index */
    *p_mask &= ~(1ULL << (index));

    /* reserve queues in pool */
    for (run_q_index = *first_q_index; run_q_index < *first_q_index + required_num_of_q; run_q_index++)
    {
        set_pool_at(pool, run_q_index, 1);
    }

    if (channel_is_eth(tm_identity))
    {
        pool_status_eth[tm_identity - TM_ETH_START][scheduler_type][index].start_index = *first_q_index;
        pool_status_eth[tm_identity - TM_ETH_START][scheduler_type][index].num_of_queues = required_num_of_q;
    }
    else if (channel_is_pon(tm_identity))
    {
        pool_status_pon[0][scheduler_type][index].start_index = *first_q_index;
        pool_status_pon[0][scheduler_type][index].num_of_queues = required_num_of_q;    
    }
    else if (channel_is_eth_sq(tm_identity))
    {
        pool_status_sq[0][scheduler_type][index].start_index = *first_q_index;
        pool_status_sq[0][scheduler_type][index].num_of_queues = required_num_of_q;    
    }

    return BDMF_ERR_OK;
}

/* Free scheduler index */
void _rdpa_rdd_sched_free(tm_identifier_e tm_identity, sched_id_t sched_id)
{
    rdpa_rdd_sched_type_t scheduler_type;
    uint8_t scheduler_index;
    uint32_t i;
    uint8_t *pool = NULL;
    uint32_t first_q = 0;
    uint32_t num_of_queues = 0;
    uint8_t *scheduler_address = NULL;

    scheduler_index = get_scheduler_index(sched_id);
    if (scheduler_index >= MAX_NUM_SCHEDULERS_PER_TYPE)
    {
        BDMF_TRACE_ERR("Invalid scheduled index %d (range %d)\n", (int)scheduler_index,
            MAX_NUM_SCHEDULERS_PER_TYPE - 1);
        BUG();
    }


    scheduler_type = get_scheduler_type(sched_id);
    if (scheduler_type >= NUM_SCHEDULER_TYPES)
    {
        BDMF_TRACE_ERR("Invalid scheduled type %d (range %d)\n", (int)scheduler_type, NUM_SCHEDULER_TYPES - 1);
        BUG();
    }

    /* It is a good practice to clean up when deleting scheduler */
    scheduler_address = get_scheduler_address(tm_identity, scheduler_index, scheduler_type);
    rdd_scheduler_reset(scheduler_address, scheduler_type);

    sched_id_del(sched_id);

    

    if (channel_is_eth(tm_identity))
    {
        pool = &pool_of_queues_eth[tm_identity - TM_ETH_START][0];
        first_q = pool_status_eth[tm_identity - TM_ETH_START][scheduler_type][scheduler_index].start_index;
        num_of_queues = pool_status_eth[tm_identity - TM_ETH_START][scheduler_type][scheduler_index].num_of_queues;
    }
    else if (channel_is_pon(tm_identity))
    {
        pool = &pool_of_queues_pon[0][0];
        first_q = pool_status_pon[0][scheduler_type][scheduler_index].start_index;
        num_of_queues = pool_status_pon[0][scheduler_type][scheduler_index].num_of_queues;
    }
    else if (channel_is_eth_sq(tm_identity))
    {
        pool = &pool_of_queues_sq[0][0];
        first_q = pool_status_sq[0][scheduler_type][scheduler_index].start_index;
        num_of_queues = pool_status_sq[0][scheduler_type][scheduler_index].num_of_queues;
    }
    else
    {
        BDMF_TRACE_ERR("Cannot find pool for queues, tm_identity = %d, sched_id = %d\n",
            (int)tm_identity, (int)sched_id);
        BUG();
    }

    rdd_schedulers_free_mask[tm_identity][scheduler_type] |= (1ULL << scheduler_index);
    BDMF_TRACE_INFO("tm_id=%d free %d queues\n", (int)tm_identity, num_of_queues);
    for (i = first_q; i < first_q + num_of_queues; i++)
    {
        set_pool_at(pool, i, 0);
    }
}

/* Map egress_tm parameters to dwrr_offset */
bdmf_error_t _rdpa_rdd_map_wrr_offset(struct bdmf_object *mo, rdpa_rdd_sched_type_t scheduler_type,
    rdpa_tm_sched_mode mode, rdpa_tm_num_sp_elem num_sp_elements, uint8_t *p_dwrr_offset)
{
    bdmf_error_t err = BDMF_ERR_OK;

    if (mode == rdpa_tm_sched_wrr)
        *p_dwrr_offset = scheduler_full_dwrr;
    else if (mode == rdpa_tm_sched_sp_wrr)
    {
        switch (num_sp_elements)
        {
        case rdpa_tm_num_sp_elem_0:
            *p_dwrr_offset = scheduler_full_dwrr;
            break;
        case rdpa_tm_num_sp_elem_2:
            *p_dwrr_offset = scheduler_2sp;
            break;
        case rdpa_tm_num_sp_elem_4:
            *p_dwrr_offset = scheduler_4sp;
            break;
        case rdpa_tm_num_sp_elem_8:
            *p_dwrr_offset = scheduler_8sp;
            break;
        case rdpa_tm_num_sp_elem_16:
            *p_dwrr_offset = scheduler_16sp;
            break;
        case rdpa_tm_num_sp_elem_32:
            *p_dwrr_offset = scheduler_full_sp;
            break;

        default:
            BDMF_TRACE_ERR_OBJ(mo, "Unexpected num_sp_elements = %d for basic scheduler\n", num_sp_elements);
            err = BDMF_ERR_PARM;
        }
    }
    else
        *p_dwrr_offset = scheduler_full_sp;

    return err;
}

void rdpa_rdd_qtm_ctl_destroy(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl)
{
    tm_channel_t *channel = qtm_ctl->channel;

    BUG_ON(!qtm_ctl);
    if (!channel)
    {
        BDMF_TRACE_ERR_OBJ(mo, "qm_ctl->channel isn't set\n");
        return;
    }

    /* update primary scheduler */
    if (get_scheduler_type(qtm_ctl->sched_id) == RDD_SCHED_TYPE_SECONDARY)
    {
        uint32_t secondary_scheduler_vector;

        /* update the secondary_scheduler_vector in the primary scheduler */
        secondary_scheduler_vector = rdd_primary_scheduler_descriptor_get_secondary_scheduler_vector(channel->tm_identity,  get_scheduler_index(channel->sched_id));
        secondary_scheduler_vector &= ~(1 << qtm_ctl->sched_index_in_upper);
        rdd_primary_scheduler_descriptor_set_secondary_scheduler_vector(channel->tm_identity, get_scheduler_index(channel->sched_id), secondary_scheduler_vector);
    }

    _rdpa_rdd_sched_destroy(channel, &qtm_ctl->sched_id);

    /* release rate controller, if any */
    _rdpa_rdd_rl_destroy(mo, channel->tm_identity, 1, qtm_ctl->rl_rate_mode, &qtm_ctl->rc_id);
}

/* Configure scheduler */
bdmf_error_t _rdpa_rdd_sched_create(struct bdmf_object *mo, tm_channel_t *channel,
    rdpa_rdd_sched_type_t scheduler_type, const rdd_sched_cfg_t *cfg, int index_in_upper,
    sched_id_t *p_sched_id, int16_t *p_sched_mode)
{
    bdmf_error_t err = BDMF_ERR_OK;
    uint8_t bbh_queue = 0, port_type = channel->port_type;
    uint8_t dwrr_offset;
    uint8_t hw_bbh_qid = 0;
    uint32_t first_q_index;
    int16_t channel_id;

#if CHIP_VER >= RDP_GEN_62
/* for dynamic WAN, make sure table is at in init state*/
    if ((channel->port_type == rdpa_port_emac) && EMAC_ID_IS_AE(channel->channel_id))
    {
        int i;
        US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *us_entry;
        us_entry = RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(port_mapping_tx_runner_core_get(channel->port_type, channel->channel_id));
        for (i = 0; i < RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_NUMBER; i++)
        {
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(0, &us_entry->entry, i);
        }
    }
#endif

#if defined(TM_CORE_LOAD_BALANCING)
    if (channel->port_type == rdpa_port_emac)
    {
        /* scheduler_cfg.bbh_queue_index, below, needs to be unique across BBH_TX_LAN and BBH_TX_LAN_1 */
        bbh_queue = channel->channel_id;
    }
#else
    if (channel_is_eth(channel->tm_identity))
    {
#ifndef MULTIPLE_TM_ON_RNR_CORE
        channel->tm_identity = TM_ETH_START + port_mapping_tm_ds_index_get(channel->port_type, channel->channel_id);
#endif
        /* change here to new enum*/
        bbh_queue = port_mapping_get_bbh_queue_by_channel_id(channel->port_type, channel->channel_id);
    }
#endif
    else if (channel_is_pon(channel->tm_identity))
    {
        bbh_queue = channel->channel_id;
        hw_bbh_qid = _rdpa_channel_to_hw_bbh_qid(mo, bbh_queue);
    }

    channel_id = channel->channel_id;

    err = _rdpa_rdd_sched_alloc(channel->tm_identity, scheduler_type, p_sched_id, channel_id, cfg->num_queues, &first_q_index);
    BDMF_TRACE_DBG_OBJ(mo, "_rdpa_rdd_sched_alloc(%d, %d, %d) --> %s\n",
        channel->tm_identity, scheduler_type, *p_sched_id, bdmf_strerror(err));
    if (err)
    {
        BDMF_TRACE_ERR_OBJ(mo, "Failed to allocate scheduler in tm_identity %d\n", channel->tm_identity);
        return err;
    }

    err = _rdpa_rdd_map_wrr_offset(mo, scheduler_type, cfg->mode, cfg->num_sp_elements, &dwrr_offset);
    /* TODO:RRR bug? no undoing _rdpa_rdd_sched_alloc() */
    if (err)
        return err;

    {
        scheduler_cfg_t scheduler_cfg = {0};
        tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);

        scheduler_cfg.first_q_index = first_q_index;
        scheduler_cfg.dwrr_offset = dwrr_offset;
        scheduler_cfg.is_sq = egress_tm_is_lan_service_q(mo);
        scheduler_cfg.rl_rate_mode = tm->rl_rate_mode;

        if (scheduler_type == RDD_SCHED_TYPE_PRIMARY)
        {
            if (schedulers_info[channel->tm_identity].bbh_bound) /* if we have bbh, i.e not service queue */
            {
#if defined(MULTIPLE_BBH_TX_LAN)
                scheduler_cfg.bbh_queue_index = rdd_bbh_queue_to_bbh_queue_desc_mapping_get(channel->port_type, 
                    channel->channel_id, bbh_queue);
#else
                scheduler_cfg.bbh_queue_index = bbh_queue;
#endif
            }
        }
        else /* RDD_SCHED_TYPE_SECONDARY */
        {
            if (!sched_id_in_use(channel->sched_id)) {
               BDMF_TRACE_ERR_OBJ(mo, "Invalid channel sched id %d\n", channel->sched_id);
               err = BDMF_ERR_PARM;
            }

            scheduler_cfg.primary_scheduler_index = get_scheduler_index(channel->sched_id);
            scheduler_cfg.primary_scheduler_slot_index = index_in_upper;
        }

        err = err ? err : rdd_scheduler_init(channel->tm_identity, channel->channel_id, get_scheduler_index(*p_sched_id), scheduler_type, &scheduler_cfg, port_type);

        BDMF_TRACE_DBG_OBJ(mo, "rdd_scheduler_cfg(%d, %d, %d, %d, %d, %u) --> %s\n",
            channel->tm_identity, get_scheduler_index(*p_sched_id), scheduler_type, dwrr_offset, bbh_queue, hw_bbh_qid, bdmf_strerror(err));
    }

    *p_sched_mode = dwrr_offset;

    /* If we successfully created a secondary scheduler then link it to the primary scheduler, and update the queue pool */
    if ((!err) && (scheduler_type == RDD_SCHED_TYPE_SECONDARY))
    {
        uint8_t primary_scheduler_index, secondary_scheduler_index;
        tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
        uint32_t secondary_scheduler_vector;

        /* If primary is using WRR and secondary was succesffully created, then update WRR weights */
        if (tm->upper_level_tm)
        {
            rdpa_update_wrr(tm->upper_level_tm);
        }
        
        /* The primary scheduler is associated with the channel */
        primary_scheduler_index = get_scheduler_index(channel->sched_id);

        /* This way the primary scheduler will know the slot belongs to a secondary scheduler */
        secondary_scheduler_vector = rdd_primary_scheduler_descriptor_get_secondary_scheduler_vector(channel->tm_identity,  primary_scheduler_index);
        secondary_scheduler_vector |= 1 << index_in_upper;
        rdd_primary_scheduler_descriptor_set_secondary_scheduler_vector(channel->tm_identity, primary_scheduler_index, secondary_scheduler_vector);

        /* This way the primary scheduler knows the seconday scheduler index */
        secondary_scheduler_index = get_scheduler_index(*p_sched_id);
        queue_pool_write(channel->tm_identity, primary_scheduler_index, RDD_SCHED_TYPE_PRIMARY, index_in_upper, secondary_scheduler_index);
    }

    if (err)
    {
        BDMF_TRACE_ERR_OBJ(mo, "Failed to configure scheduler type %d in tm_identity %d\n", scheduler_type, channel->tm_identity);
        _rdpa_rdd_sched_destroy(channel, p_sched_id);
    }

    return err;
}

bdmf_error_t _rdpa_rdd_rl_configure(struct bdmf_object *mo, tm_identifier_e tm_identity, int16_t rdpa_rc_id,
    bdmf_boolean is_sched_level, int16_t qm_queue_index_sched_id, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int new_conf)
{
    uint8_t block_t;
    uint32_t index = 0;
    bdmf_error_t err = BDMF_ERR_OK;

    /* Determine rate controller type */
   
    if (!is_sched_level)
    {
        block_t = rdd_basic_rl_queue;
    }
    else
    {
        block_t = rdd_basic_rl_basic_scheduler;
    }

    /* block index contains either qm_queue_index or sched_id */
    index = qm_queue_index_sched_id;

    /* sir rl */
    {
        rdd_basic_rl_cfg_t rl_cfg =
        {
            .rate = cfg->af_rate / BITS_IN_BYTE,
            .limit = cfg->burst_size,
            .type = block_t,
            .block_index = index
        };
        err = _rdd_rate_limiter_cfg(cfg, rl_rate_mode, rdpa_tm_rl_single_rate, tm_identity, rdpa_rc_id, &rl_cfg, new_conf, RL_SIR);
        BDMF_TRACE_DBG_OBJ(mo, "(%d, %d, {%u, %u, %u}) --> %s\n",
            tm_identity, rdpa_rc_id, rl_cfg.rate, rl_cfg.type, rl_cfg.block_index, bdmf_strerror(err));
    }
    if ((err == 0) && (rl_rate_mode == rdpa_tm_rl_dual_rate) &&
        ((!is_sched_level) || (is_sched_level && get_scheduler_type(qm_queue_index_sched_id) == RDD_SCHED_TYPE_SECONDARY)))
    {
        /* and pir RL if exist*/
         rdd_basic_rl_cfg_t rl_cfg =
        {
            .rate = cfg->be_rate / BITS_IN_BYTE,
            .limit = cfg->burst_size,
            .type = block_t,
            .block_index = index
        };
        err = _rdd_rate_limiter_cfg(cfg, rl_rate_mode, rdpa_tm_rl_dual_rate, tm_identity, rdpa_rc_id + 1, &rl_cfg, new_conf, RL_PIR);
        BDMF_TRACE_DBG_OBJ(mo, "(%d, %d, {%u, %u, %u}) --> %s\n",
            tm_identity, rdpa_rc_id, rl_cfg.rate, rl_cfg.type, rl_cfg.block_index, bdmf_strerror(err));
    }
    if (err)
        BDMF_TRACE_RET(err, "couldnt configure rate limit");
    return err;
}

bdmf_boolean is_wrr_elem(struct bdmf_object *mo, rdpa_tm_rl_rate_mode rate_mode,
    sched_id_t sched_id, int16_t sched_mode, int elem_index)
{
    if (!sched_id_in_use(sched_id))
        return 0;

    if  ((sched_mode == scheduler_full_dwrr)                           ||
         (sched_mode == scheduler_2sp && elem_index >= 2)              ||
         (sched_mode == scheduler_4sp && elem_index >= 4)              ||
         (sched_mode == scheduler_8sp && elem_index >= 8)              ||
         (sched_mode == scheduler_16sp && elem_index >= 16))             
    {
        return 1;
    }

    return 0;
}

/* Reconfigure all queues. It is needed when adding new WRR queue or changing weight
 * of the existing WRR queue
 */
bdmf_error_t _rdpa_rdd_tx_queue_reconfigure_all_wrr(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl, uint16_t total_weight)
{
    tm_drv_priv_t *tm = bdmf_obj_data(mo);
    int i;
    bdmf_error_t err = BDMF_ERR_OK;
    quantum_number_t quantum_number;

    /* Update weight in queues */
    for (i = 0; i < RDPA_MAX_EGRESS_QUEUES && !err; i++)
    {
        tm_queue_hash_entry_t *qentry = &qtm_ctl->hash_entry[i];

        if (qentry->rdp_queue_index >= 0 && qentry->sched_weight > 0)
        {
            quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, qentry->sched_weight);
            err = rdd_scheduler_queue_wrr_set(qtm_ctl->channel->tm_identity, qentry->rdp_queue_index, quantum_number);
        }
    }

    /* Update weight in secondary egress_tms */
    if (tm->level == rdpa_tm_level_queue)
    {
        for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
        {
            tm_qtm_ctl_t *sub_qtm_ctl;
            bdmf_boolean is_wrr;
            int16_t sched_mode;

            if (!tm->sub_tms[i])
                continue;

            
            sub_qtm_ctl = egress_tm_qtm_ctl_get(tm->sub_tms[i], qtm_ctl->channel);
            if (!sub_qtm_ctl)
                continue;

            /* The index of the subsidiary tm is the de facto index for SP/WRR */
            sched_mode = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_mode : qtm_ctl->channel->sched_mode;
            is_wrr = is_wrr_elem(mo, qtm_ctl->channel->rl_rate_mode, sub_qtm_ctl->sched_id, sched_mode, i);
            if (is_wrr)
            {
                tm_drv_priv_t *sub_tm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);
                uint8_t scheduler_index;

                quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, sub_tm->weight);
                scheduler_index = get_scheduler_index(sub_qtm_ctl->sched_id);
                rdd_secondary_scheduler_descriptor_set_quatnum_number(sub_tm->tm_identity, scheduler_index, quantum_number);
            }
        }
    }
    return err;
}

bdmf_error_t rdpa_rdd_qtm_ctl_modify(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl,
    rdpa_tm_rl_cfg_t *cfg, int weight, int num_sp_elements, int change_rl)
{
    bdmf_error_t err = BDMF_ERR_OK;
    tm_channel_t *channel = qtm_ctl->channel;
    uint16_t total_weight = 0;

    BUG_ON(!qtm_ctl);
    if (!channel)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "qm_ctl->channel isn't set\n");

#ifndef TM_C_CODE /* No complex scheduler in TM C code */
    /* Update weight if under complex */
    if (weight >= 0)
    {
        if (qtm_ctl->egress_tm != channel->egress_tm  &&
            qtm_ctl->sched_weight != weight)
        {
            qtm_ctl->sched_weight = weight;
            err = _rdpa_rdd_set_sched_weights(mo, qtm_ctl->channel);
            if (err)
                return err;
        }
    }
#endif

    /* Update RL.
     * It might be on qtm_ctl or channel level, depending on where scheduler is allocated
     */
    if (change_rl)
    {
        if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
        {
            err = _rdpa_rdd_rl_reconfigure(mo, channel->tm_identity, 1, channel->sched_id,
                                           rdpa_tm_rl_single_rate, cfg, &channel->rc_id);
        }
        else
        {
            err = _rdpa_rdd_rl_reconfigure(mo, channel->tm_identity, 1, qtm_ctl->sched_id,
                                           qtm_ctl->rl_rate_mode, cfg, &qtm_ctl->rc_id);
        }
    }

    /* Update number of SP elements */
    if (num_sp_elements >= 0)
    {
        rdpa_rdd_sched_type_t sched_type;
        sched_id_t sched_id;
        int16_t *p_sched_mode;
        uint8_t dwrr_offset;

        if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
        {
            sched_id = channel->sched_id;
            p_sched_mode = &channel->sched_mode;
        }
        else
        {
            sched_id = qtm_ctl->sched_id;
            p_sched_mode = &qtm_ctl->sched_mode;
        }

        sched_type = get_scheduler_type(sched_id);

        err = _rdpa_rdd_map_wrr_offset(mo, sched_type, rdpa_tm_sched_sp_wrr, num_sp_elements, &dwrr_offset);
        if (err)
            return err;

        if (dwrr_offset != *p_sched_mode)
        {
            uint8_t scheduler_index;

            scheduler_index = get_scheduler_index(sched_id);

            rdd_common_scheduler_descriptor_set_dwrr_offsets(channel->tm_identity, scheduler_index, sched_type, qtm_ctl->rl_rate_mode, dwrr_offset);

            BDMF_TRACE_DBG_OBJ(mo, "rdd_scheduler_dwrr_offset_cfg(%d, %d, %d, %d) --> %s\n",
                channel->tm_identity, scheduler_index, sched_type, dwrr_offset, bdmf_strerror(err));

            *p_sched_mode = dwrr_offset;
            total_weight = _rdpa_rdd_tx_queue_calc_total_weight(mo, qtm_ctl);
            err = _rdpa_rdd_tx_queue_reconfigure_all_wrr(mo, qtm_ctl, total_weight);
        }
    }

    return err;
}

/*
 * Queue management
 */

uint16_t _rdpa_rdd_tx_queue_calc_total_weight(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_channel_t *channel = qtm_ctl->channel;
    sched_id_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    int16_t sched_mode = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_mode : channel->sched_mode;
    bdmf_boolean is_wrr;
    uint16_t total_weight = 0;
    int i;

    if (sched_mode == scheduler_full_sp) 
    {
        return BDMF_ERR_OK;
    }

    /* Accumulate weight in queues */
    for (i = 0; i < RDPA_MAX_EGRESS_QUEUES; i++)
    {
        tm_queue_hash_entry_t *qentry = &qtm_ctl->hash_entry[i];
        is_wrr = is_wrr_elem(mo, channel->rl_rate_mode, sched_id, sched_mode, qentry->queue_index);
        if (is_be_queue(mo, qentry))
        {
            tm_qtm_ctl_t *sub_qtm_ctl = egress_tm_qtm_ctl_get(tm->sub_tms[qentry->queue_index], qtm_ctl->channel);
            if (sub_qtm_ctl)
                total_weight += sub_qtm_ctl->sched_weight;
        }
        else if (qentry->rdp_queue_index >= 0 && is_wrr)
        {
            total_weight += qentry->sched_weight;
        }
    }

    /* Accumulate weight in subsidiary egress_tms. Note: for secondary scheduler loop for nothing, it has no subsidiaries */
    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
    {
        if (!tm->sub_tms[i])
            continue;

        /* The index of the subsidiary tm is the de facto index for SP/WRR */
        is_wrr = is_wrr_elem(mo, channel->rl_rate_mode, sched_id, sched_mode, i);
        if (is_wrr)
        {
            tm_drv_priv_t *sub_tm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);

            total_weight += sub_tm->weight;
        }
    }

    return total_weight;
}

bdmf_error_t _rdpa_rdd_tx_queue_bind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry, uint16_t total_weight)
{
    tm_qtm_ctl_t *qtm_ctl = egress_tm_hash_entry_container(qentry);
    tm_channel_t *channel = qtm_ctl->channel;
    sched_id_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_rdd_sched_type_t scheduler_type;
    uint8_t scheduler_index;
    quantum_number_t quantum_number;
    bdmf_error_t err = BDMF_ERR_NOT_SUPPORTED;
    scheduler_queue_t sched_queue_cfg;

    quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, qentry->sched_weight);
    sched_queue_cfg.qm_queue_index = qentry->rdp_queue_index;

    /* TODO: rewrite ignoring rdpa_tm_sched_disabled?!
     * upper_level==1 in:
     *   performance_fc_tm_worst_case__CORE_12_TASK_5_PKT_UTS_FILE_ds
     *   performance_fc_tm_worst_case__CORE_13_TASK_7_PKT_UTS_FILE_us
     *   ingress_qos__WAN_TYPE_epon
     */
    sched_queue_cfg.queue_scheduler_index = (tm->upper_level_tm && (tm->mode == rdpa_tm_sched_disabled)) ? qtm_ctl->sched_index_in_upper : qentry->queue_index;
    sched_queue_cfg.quantum_number = quantum_number;


    scheduler_index = get_scheduler_index(sched_id);
    scheduler_type = get_scheduler_type(sched_id);
    err = rdd_scheduler_queue_cfg(channel->tm_identity, channel->channel_id, scheduler_index, scheduler_type, &sched_queue_cfg);
    BDMF_TRACE_DBG_OBJ(mo, "(%d, %d, %d,{%d, %d, %d}) -> %s\n",
        channel->tm_identity, scheduler_index, scheduler_type, sched_queue_cfg.qm_queue_index,
        sched_queue_cfg.queue_scheduler_index, sched_queue_cfg.quantum_number, bdmf_strerror(err));
   
    return err;
}

bdmf_error_t _rdpa_rdd_tx_queue_unbind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry)
{
    tm_qtm_ctl_t *qtm_ctl = egress_tm_hash_entry_container(qentry);
    tm_channel_t *channel = qtm_ctl->channel;
    sched_id_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    bdmf_error_t err = BDMF_ERR_NOT_SUPPORTED;
    rdpa_rdd_sched_type_t scheduler_type;
    uint8_t scheduler_index;

    /* clear queue counter */
    rdpa_rdd_tx_queue_stat_clear(mo, qentry);

    /* disable AQM if enabled */
    _rdpa_rdd_tx_queue_aqm_disable(mo, qentry->rdp_queue_index);

    scheduler_type = get_scheduler_type(sched_id);

    scheduler_index = get_scheduler_index(sched_id);
    err = rdd_scheduler_queue_remove(channel->tm_identity, channel->channel_id, scheduler_index, scheduler_type, qentry->queue_index, channel->port_type);
    BDMF_TRACE_DBG_OBJ(mo, "(%d, %d, %d, %d) -> %s\n",
        channel->tm_identity, scheduler_index, scheduler_type, qentry->queue_index, bdmf_strerror(err));

    return err;
}

/* Free rl index */
bdmf_error_t _rdpa_rdd_rl_free(struct bdmf_object *mo, tm_identifier_e tm_identity, bdmf_boolean is_sched_level, int16_t rdpa_rl_id, rdpa_tm_rl_rate_mode type)
{
    uint64_t *p_mask;
    int rl_high;
    uint8_t rl_mask_bit_offset;

    if (rdpa_rl_id < 64)
    {
        rl_high = 0;
        rl_mask_bit_offset = rdpa_rl_id;
    }
    else
    {
        rl_high = 1;
        rl_mask_bit_offset = rdpa_rl_id - 64;
    }

    p_mask = &rdd_rl_free_mask[tm_identity][rl_high];

    if ((type == rdpa_tm_rl_single_rate) && (rl_mask_bit_offset <= 63))
    {
        *p_mask |= (1ULL << rl_mask_bit_offset);
        rdd_rate_limiter_remove(tm_identity, rdpa_rl_id);
    }
    else if ((type == rdpa_tm_rl_dual_rate) && (rl_mask_bit_offset <= 62))
    {
        /* Dual rate requires two consecutive indices. On creation it is enforced that the first is even */
        *p_mask |= (1ULL << rl_mask_bit_offset);
        *p_mask |= (1ULL << (rl_mask_bit_offset + 1));

        /* Remove PIR rate limiter before SIR rate limiter in order to prevent the queue from getting
         * disabled from sending packets when rate limiting is disabled */
        rdd_rate_limiter_remove(tm_identity, rdpa_rl_id + 1);
        rdd_rate_limiter_remove(tm_identity, rdpa_rl_id);
    } else
    {
        return BDMF_ERR_PARM;    
    }

    return BDMF_ERR_OK;
}

bdmf_error_t rdpa_scheduler_aqm_stats_write(tm_qtm_ctl_t *qtm_ctl, tm_identifier_e tm_identity, int enable)
{
    rdpa_rdd_sched_type_t scheduler_type;
    uint8_t scheduler_index;
    sched_id_t sched_id = RDPA_SCHED_ID_UNASSIGNED;

    if (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED)
        sched_id = qtm_ctl->sched_id;
    else if (qtm_ctl->channel)
        sched_id = qtm_ctl->channel->sched_id;

    if (sched_id == RDPA_SCHED_ID_UNASSIGNED)
        return BDMF_ERR_INTERNAL;

    scheduler_index = get_scheduler_index(sched_id);
    scheduler_type = get_scheduler_type(sched_id);

    rdd_scheduler_aqm_stats_write(tm_identity, scheduler_index, scheduler_type, enable);

    return BDMF_ERR_OK;
}
