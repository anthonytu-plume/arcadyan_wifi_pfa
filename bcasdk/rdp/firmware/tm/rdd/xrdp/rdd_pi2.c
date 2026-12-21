/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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
#ifdef XRDP_PI2

#include "rdd.h"
#include "rdd_pi2.h"
#include "rdd_ag_ds_tm.h"
#ifdef PI2_ON_SERVICE_QUEUES
#include "rdd_ag_service_queues.h"
#endif
#include "rdd_ag_us_tm.h"
#include "rdd_ag_processing.h"
#include "xrdp_autogens.h"
#include "rdp_drv_qm.h"
#ifdef XRDP_DUALQ_L4S
#include "rdd_laqm.h"
#endif
#include "rdd_scheduling.h"

#ifndef PD_TS_INSERTION_BY_HW
bdmf_error_t rdpa_update_timestamp_insertion(uint16_t queue_index);
#endif

#ifdef TM_C_CODE
extern rdd_tm_entity_info schedulers_info[TM_NUM_OF_IDENTITY];

#define RDD_SERVICE_QUEUES_AQM_QUEUE_TABLE_ADDRESS_ARR         RDD_SQ_TM_AQM_QUEUE_TABLE_ADDRESS_ARR
#define RDD_SERVICE_QUEUES_AQM_QUEUE_TABLE_PTR                 RDD_SQ_TM_AQM_QUEUE_TABLE_PTR
#define RDD_SERVICE_QUEUES_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR RDD_SQ_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR

#define RDD_SERVICE_QUEUES_AQM_QUEUE_TIMER_TABLE_PTR           RDD_SQ_TM_AQM_QUEUE_TIMER_TABLE_PTR
#endif

#if (CHIP_VER < RDP_GEN_100) && defined(BCM_PON_XRDP)
extern void pi2_pon_stash_flush(uint16_t queue_index, uint16_t stash_index);
#endif

/* PI2 parameter configuration */
typedef struct rdd_pi2_cfg_s
{
    rdd_pi2_rtt_max_t rtt_max;
    rdd_pi2_target_delay_t target_delay;
} rdd_pi2_cfg_t;

/* ALPHA, BETA multipliers */
typedef struct rdd_pi2_alpha_beta_s
{
    uint16_t alpha;
    uint16_t beta;
} rdd_pi2_alpha_beta_t;

static rdd_pi2_cfg_t rdd_pi2_cfg_per_group[] = {
    [RDD_PI2_GROUP_PON] = { RDD_PI2_RTT_MAX_DEFAULT, RDD_PI2_TARGET_DELAY_DEFAULT},
    [RDD_PI2_GROUP_ETH] = { RDD_PI2_RTT_MAX_DEFAULT, RDD_PI2_TARGET_DELAY_DEFAULT},
    [RDD_PI2_GROUP_SQ] = { RDD_PI2_RTT_MAX_DEFAULT, RDD_PI2_TARGET_DELAY_DEFAULT}
};

static const rdd_pi2_alpha_beta_t rdd_pi2_coeff_per_rtt_max[] = {
    /* The following numbers must match PI2_TIMER_PERIOD_US. They are currently set for Tupdate of 3.2msec */
    /* Both HW and SW insert timestamps in 1ms resolution */
    [RDD_PI2_RTT_MAX_30MS] = {  24, 671 },
    [RDD_PI2_RTT_MAX_50MS] = {  9, 403 },
    [RDD_PI2_RTT_MAX_100MS] = {  2, 201 }
};

/* convert from target delay enum to target delay msec */
static const uint8_t rdd_pi2_target_delay_msec[] = {
    [RDD_PI2_TARGET_DELAY_5MS]  = 5,
    [RDD_PI2_TARGET_DELAY_10MS] = 10,
    [RDD_PI2_TARGET_DELAY_15MS] = 15,
    [RDD_PI2_TARGET_DELAY_20MS] = 20    /* 20msec ~= 20 * 1.024 msec */
};

static int is_initialized;
static int ds_q_group_idx;
#ifdef PI2_ON_SERVICE_QUEUES
static int sq_q_group_idx;
#endif

#ifndef RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR
#define RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR RDD_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR
#endif
#ifndef RDD_US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR
#define RDD_US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR RDD_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR
#endif

int pi2_shares_ds_and_sq(void)
{
#if defined(PI2_ON_SERVICE_QUEUES)
    return (get_runner_idx(ds_tm_runner_image) == get_runner_idx(service_queues_runner_image));
#else
    return 0;
#endif
}

int pi2_shares_us_and_sq(void)
{
#if defined(PI2_ON_SERVICE_QUEUES)
    return (get_runner_idx(us_tm_runner_image) == get_runner_idx(service_queues_runner_image));
#else
    return 0;
#endif
}

int pi2_shares_ds_and_us(void)
{
    return (get_runner_idx(ds_tm_runner_image) == get_runner_idx(us_tm_runner_image));
}

static int _pi2_queue_to_group_core(uint16_t queue_index, rdd_pi2_group_t *p_group, uint8_t *p_rnr)
{
    *p_rnr = drv_qm_get_runner_idx(queue_index);
    if (drv_qm_tx_queue_is_ds_queue(queue_index))
    {
        *p_group = RDD_PI2_GROUP_ETH;
    }
#if defined(EPON) || defined(CONFIG_GPON_UFC) || defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    else if (drv_qm_tx_queue_is_us_queue(queue_index))
    {
        *p_group = RDD_PI2_GROUP_PON;
    }
#endif
#ifdef PI2_ON_SERVICE_QUEUES
    else if (drv_qm_tx_queue_is_service_queue(queue_index))
    {
        *p_group = RDD_PI2_GROUP_SQ;
    }
#endif
    else
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }
    return BDMF_ERR_OK;
}

#ifndef TM_C_CODE
/* In some platforms the PI2_PROBABILITY_CALC_DESCRIPTOR is shared between pi2_groups.
 * These are the valid options:
 *    1. three instances: DS, US, SQ
 *    2. two instances: DS+SQ, US
 *    3. single instance: DS+SQ+US
 */
void *pi2_probability_calc_address_from_group(rdd_pi2_group_t group)
{
    uint32_t *probability_calc_desc_array;
    uint8_t pi2_core;

    /* coverity[dead_error_begin:SUPPRESS] */
    /* coverity[dead_error_condition:SUPPRESS] */
    if (group == RDD_PI2_GROUP_PON)
    {
#ifdef RDD_US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_SIZE
        probability_calc_desc_array = RDD_US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR;
#else
        probability_calc_desc_array = RDD_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR;
#endif
        pi2_core = get_runner_idx(us_tm_runner_image);
    }
    else if ((group == RDD_PI2_GROUP_ETH) || ((pi2_shares_ds_and_sq()) && (group == RDD_PI2_GROUP_SQ)))
    {
        /* Note that in case of multiple LAN BBH_TX (e.g., BCM96888), the same DS configuration
           applies to all DS cores. */
#ifdef RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_SIZE
        probability_calc_desc_array = RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR;
#else
        probability_calc_desc_array = RDD_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR;
#endif
        pi2_core = get_runner_idx(ds_tm_runner_image);
    }
#ifdef RDD_SERVICE_QUEUES_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR
    else if (group == RDD_PI2_GROUP_SQ)
    {
        probability_calc_desc_array = RDD_SERVICE_QUEUES_PI2_PROBABILITY_CALC_DESCRIPTOR_ADDRESS_ARR;
        pi2_core = get_runner_idx(service_queues_runner_image);
    }
#endif
    else
    {
        return NULL;
    }

    return (void *)DEVICE_ADDRESS(rdp_runner_core_addr[pi2_core] + probability_calc_desc_array[pi2_core]);
}
#endif

static int pi2_probability_calc_address_from_queue(uint16_t queue_index, void **p_calc)
{
#ifdef TM_C_CODE
    int tm_identity;

    tm_identity = get_tm_identity_from_qm_queue(queue_index);
    if (tm_identity == TM_ERROR)
        return BDMF_ERR_PARM;

    if (!p_calc)
        return BDMF_ERR_PARM;
    *p_calc = get_schedulers_info_probability_calc_desc_table_p(tm_identity);
#else
    rdd_pi2_group_t group;
    uint8_t rnr;
    int rc;

    rc = _pi2_queue_to_group_core(queue_index, &group, &rnr);
    if (rc)
        return rc;

    *p_calc = pi2_probability_calc_address_from_group(group);
#endif
        
    return BDMF_ERR_OK;
}

static int _pi2_aqm_qd_address(uint16_t queue_index, void **p_qd, void **p_qtd, uint8_t *p_rel_queue_idx)
{
    rdd_pi2_group_t group;
    uint8_t rnr;
    int rc;

    rc = _pi2_queue_to_group_core(queue_index, &group, &rnr);
    if (rc)
        return rc;
    switch (group)
    {
        case RDD_PI2_GROUP_PON:
            *p_rel_queue_idx = queue_index - drv_qm_get_us_start();
            if (p_qd)
                *p_qd = &((RDD_US_TM_AQM_QUEUE_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            if (p_qtd)
                *p_qtd = &((RDD_US_TM_AQM_QUEUE_TIMER_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            break;
        case RDD_PI2_GROUP_ETH:
            *p_rel_queue_idx = queue_index - drv_qm_get_ds_start(queue_index);
            if (p_qd)
                *p_qd = &((RDD_DS_TM_AQM_QUEUE_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            if (p_qtd)
                *p_qtd = &((RDD_DS_TM_AQM_QUEUE_TIMER_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            break;
#ifdef PI2_ON_SERVICE_QUEUES
        case RDD_PI2_GROUP_SQ:
            *p_rel_queue_idx = queue_index - drv_qm_get_sq_start();
            if (p_qd)
                *p_qd = &((RDD_SERVICE_QUEUES_AQM_QUEUE_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            if (p_qtd)
                *p_qtd = &((RDD_SERVICE_QUEUES_AQM_QUEUE_TIMER_TABLE_PTR(rnr))->entry[*p_rel_queue_idx]);
            break;
#endif
        default:
            /* Can't happen */
            return BDMF_ERR_NOT_SUPPORTED;
            break;
    }

    return BDMF_ERR_OK;
}

#ifdef XRDP_DUALQ_L4S
void rdd_pi2_reset_cq_histogram(void *pi2_stats)
{
    uint32_t i;

    for (i = 0; i < AQM_CQ_HISTOGRAM_SIZE; i++)
    {
        RDD_PI2_STATS_HISTOGRAM_WRITE(0, pi2_stats, i);
    }
}
#endif

static int _pi2_calc_descriptor_cfg(rdd_pi2_group_t group, void *probability_calc_desc_ptr)
{
    const rdd_pi2_alpha_beta_t *coeff = &rdd_pi2_coeff_per_rtt_max[rdd_pi2_cfg_per_group[group].rtt_max];
    uint8_t target_delay_msec = rdd_pi2_target_delay_msec[rdd_pi2_cfg_per_group[group].target_delay];
    int ticks_per_run = 0;

    RDD_BTRACE("setting up group %d address=%p\n", group, probability_calc_desc_ptr);

    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_ALPHA_COEFF_WRITE(coeff->alpha, probability_calc_desc_ptr);
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_BETA_COEFF_WRITE(coeff->beta, probability_calc_desc_ptr);
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_TARGET_DELAY_WRITE(target_delay_msec, probability_calc_desc_ptr);
#ifndef TM_C_CODE
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_TIMER_VALUE_WRITE(PI2_TIMER_PERIOD_US, probability_calc_desc_ptr);
#endif

    /* Configure the PI2 task period, if it is called from the budget allocater or reporting task.
     * NOTE0: The two modes are mutually exclusive, or both disabled.
     * NOTE1: In case of Budget Allocator and shared cores we might configure the same table again with the same values.
     *        There's no harm in that as long as DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC==US_RATE_LIMITER_TIMER_PERIOD_IN_USEC.
     *        DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC is assumed for SQ too.
     *        Budget allocator has four iterations per run so we divide by 4.
     * NOTE2: Reporting task uses shared DS/US/SQ.
     */
#if defined(PI2_IN_DS_TM_BUDGET_ALLOCATOR_TASK)
    if (group == RDD_PI2_GROUP_ETH)
    {
        ticks_per_run = PI2_TIMER_PERIOD_US / (DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC / 4);
    }
#endif
#if defined(PI2_IN_US_TM_BUDGET_ALLOCATOR_TASK)
    if (group == RDD_PI2_GROUP_PON)
    {
        ticks_per_run = PI2_TIMER_PERIOD_US / (US_RATE_LIMITER_TIMER_PERIOD_IN_USEC / 4);
    }
#endif
#if defined(PI2_IN_SQ_TM_BUDGET_ALLOCATOR_TASK)
    if (group == RDD_PI2_GROUP_SQ)
    {
        ticks_per_run = PI2_TIMER_PERIOD_US / (DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC / 4);
    }
#endif
    if (ticks_per_run)
    {
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_TICKS_PER_RUN_WRITE(ticks_per_run, probability_calc_desc_ptr);
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_TICKS_LEFT_WRITE(1, probability_calc_desc_ptr);
    }

    /* There are extra fields that need to be filled up when PI2_CALC is shared between 2 or more of US, DS, SQ */
    if (group == RDD_PI2_GROUP_ETH)
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_START_ITER_WRITE(0x0, probability_calc_desc_ptr);
    else
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_START_ITER_WRITE(0xff, probability_calc_desc_ptr);
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_SR_START_ITER_WRITE(0xff, probability_calc_desc_ptr);

    /* The following block is relevant only in cases where PI2 probability calculator is
       shared between US and/or DS and/or service queues */
    if (pi2_shares_ds_and_us() || pi2_shares_ds_and_sq() || pi2_shares_us_and_sq())
    {
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_US_AQM_Q_TABLE_WRITE(
            RDD_US_TM_AQM_QUEUE_TABLE_ADDRESS_ARR[get_runner_idx(us_tm_runner_image)],
            probability_calc_desc_ptr);
#ifdef RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_US_AQM_Q_TIMER_TABLE_WRITE
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_US_AQM_Q_TIMER_TABLE_WRITE(
            RDD_US_TM_AQM_QUEUE_TIMER_TABLE_ADDRESS_ARR[get_runner_idx(us_tm_runner_image)],
            probability_calc_desc_ptr);
#endif
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_AQM_Q_TABLE_WRITE(
            RDD_DS_TM_AQM_QUEUE_TABLE_ADDRESS_ARR[get_runner_idx(ds_tm_runner_image)],
            probability_calc_desc_ptr);
#ifdef RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_AQM_Q_TIMER_TABLE_WRITE
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_AQM_Q_TIMER_TABLE_WRITE(
            RDD_DS_TM_AQM_QUEUE_TIMER_TABLE_ADDRESS_ARR[get_runner_idx(ds_tm_runner_image)],
            probability_calc_desc_ptr);
#endif
        if (pi2_shares_ds_and_us() || pi2_shares_ds_and_sq())
        {
            ds_q_group_idx = (drv_qm_get_us_end() - drv_qm_get_us_start() + 1 + 15) / 16; /* 16 queues per iter */
            RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_START_ITER_WRITE(ds_q_group_idx, probability_calc_desc_ptr);
        }

#ifdef PI2_ON_SERVICE_QUEUES
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_SR_AQM_Q_TABLE_WRITE(
            RDD_SERVICE_QUEUES_AQM_QUEUE_TABLE_ADDRESS_ARR[get_runner_idx(service_queues_runner_image)],
            probability_calc_desc_ptr);
#ifdef RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_DS_AQM_Q_TIMER_TABLE_WRITE
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_SR_AQM_Q_TIMER_TABLE_WRITE(
            RDD_SERVICE_QUEUES_AQM_QUEUE_TIMER_TABLE_ADDRESS_ARR[get_runner_idx(service_queues_runner_image)],
            probability_calc_desc_ptr);
#endif
        if (pi2_shares_ds_and_sq())
            sq_q_group_idx = ds_q_group_idx + (drv_qm_get_ds_end(0) - drv_qm_get_ds_start(0) + 1 + 15) / 16; /* 16 queues per iter */
        else if (pi2_shares_us_and_sq())
            sq_q_group_idx = (drv_qm_get_us_end() - drv_qm_get_us_start() + 1 + 15) / 16; /* 16 queues per iter */
        RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_SR_START_ITER_WRITE(sq_q_group_idx, probability_calc_desc_ptr);
#endif
    }

    return BDMF_ERR_OK;
}

#if defined(PI2_IN_DEDICATED_TASK)
/* Start PI2 timer task on all cores running the image */
static bdmf_error_t _pi2_start_calc_task(rdp_runner_image_e image, int thread)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    int num_cores = 0;
    int i;

    for (i = 0; i < NUM_OF_RUNNER_CORES && !rc; ++i)
    {
        if (rdp_core_to_image_map[i] == image)
        {
            ++num_cores;
            rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(i, thread);
            RDD_BTRACE("PI2: started task %d on core %d for image %d. rc=%d\n", thread, i, image, rc);
        }
    }
    return num_cores ? rc : BDMF_ERR_NOENT;
}
#endif

#ifdef XRDP_DUALQ_L4S
static void _pi2_stats_reset(PI2_STATS_STRUCT *pi2_stats)
{
    RDD_PI2_STATS_PACKETS_TOTAL_WRITE(0, pi2_stats);
    RDD_PI2_STATS_PACKETS_DROPPED_WRITE(0, pi2_stats);
    RDD_PI2_STATS_MAX_LATENCY_WRITE(0, pi2_stats);
    RDD_PI2_STATS_CUMULATIVE_LATENCY_WRITE(0, pi2_stats);
    rdd_pi2_reset_cq_histogram(pi2_stats);
}

static void rdd_pi2_stats_init(void)
{
    PI2_STATS_STRUCT *pi2_stats;
    tm_identifier_e tm_identity;

    for (tm_identity = TM_START; tm_identity <= TM_MAX; tm_identity++)
    {
        pi2_stats = (PI2_STATS_STRUCT *)schedulers_info[tm_identity].pi2_stats_table_p;
        if (pi2_stats)
        {
            _pi2_stats_reset(pi2_stats);
        }
    }
}
#endif

/* This function configures the PI2 group table */
static bdmf_error_t config_pi2_desc(void)
{
    void *probability_calc_desc_ptr;
    int rc;

    /* Init PI2 in DS core */
    probability_calc_desc_ptr = RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR(get_runner_idx(ds_tm_runner_image));
    rc = _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc_ptr);

#ifdef DS_TM_1_UPDATE_FIFO_THREAD_NUMBER
    probability_calc_desc_ptr = RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR(get_runner_idx(ds_tm_1_runner_image));
    rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc_ptr);
#endif
#ifdef DS_TM_2_UPDATE_FIFO_THREAD_NUMBER
    probability_calc_desc_ptr = RDD_DS_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR(get_runner_idx(ds_tm_2_runner_image));
    rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc_ptr);
#endif

    /* Init PI2 in US CORE (if it isn't th same as the DS core and there is a US TM core) */
    if (!pi2_shares_ds_and_us() && (get_runner_idx(us_tm_runner_image) != NUM_OF_RUNNER_CORES))
    {
        probability_calc_desc_ptr = RDD_US_TM_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR(get_runner_idx(us_tm_runner_image));
        rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_PON, probability_calc_desc_ptr);
    }

#if defined(PI2_ON_SERVICE_QUEUES) && defined(RDD_SERVICE_QUEUES_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR)
    /* Init PI2 in SQ CORE (if it isn't the same as the DS/US cores) */
    if (!pi2_shares_ds_and_sq() && !pi2_shares_us_and_sq())
    {
        probability_calc_desc_ptr = RDD_SERVICE_QUEUES_PI2_PROBABILITY_CALC_DESCRIPTOR_PTR(get_runner_idx(service_queues_runner_image));
        rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_SQ, probability_calc_desc_ptr);
    }
#endif

#ifdef XRDP_DUALQ_L4S
    rdd_pi2_stats_init();
    rdd_lq_stats_init();
#endif

    return rc;
}

/* This function starts the periodic tasks that update the PI2 probability. */
static bdmf_error_t start_pi2_task(int use_reporting_timer)
{
    int rc = 0;

#ifdef PI2_IN_DEDICATED_TASK
    /* For platforms that run PI2 in a dedicated task */
    rc = _pi2_start_calc_task(ds_tm_runner_image, DS_TM_PI2_THREAD_NUMBER);
    if (rc)
        return rc;

    rc = _pi2_start_calc_task(us_tm_runner_image, US_TM_PI2_THREAD_NUMBER);
    if (rc)
        return rc;
#elif defined(PI2_IN_GENERIC_TIMER)
    /* TODO: In Gen6 TM C, currently the timer is enabled from the FW's TX
     *       task, so the compiler/linker won't remove the code. Once this
     *       is resolved enable it here.
     */
#else
    /* In platforms that call PI2 from generic timer or budget allocator - these tasks are always started anyway */
#endif

    return rc;
}

/* Internal pi2_init function.
   It can be called either explicitly from data_path_init-->rdd_pi2_use_reporting-->_pi2_init,
   or implicitly from rdd_pi2_queue_enable.
   In the explicit case it is called prior to the host reporting initialization.
   In this case pi2 piggibacks on the gost reporting time task and doesn't need its own timer.
   The two former cases are in assembly code, and there is a third one in C, as a part of the generic timer.
*/
bdmf_error_t _pi2_init(int use_reporting_timer)
{
    int rc;
    if (is_initialized)
        return 0;

    rc = config_pi2_desc();
    if (rc)
    {
        RDD_BTRACE("Failed to configure PI2 descriptor (%d)\n", rc);
        return rc;
    }

    /* Make sure the timer configured before the cpu weakeup */
    WMB();

    rc = start_pi2_task(use_reporting_timer);
    if (rc)
    {
        RDD_BTRACE("Failed to start PI2 task (%d)\n", rc);
    }

    return rc;
}

#ifndef PD_TS_INSERTION_BY_HW
/* Set queue enable bit in the PROCESSING-side bitmask */
static bdmf_error_t _pi2_queue_enable_bit_set(uint16_t queue_index)
{
    uint16_t aqm_queues;
    bdmf_error_t rc;

    rc = rdpa_update_timestamp_insertion(queue_index);
    if (rc != BDMF_ERR_OK)
        return rc;

    /* increase aqm enabled queue count */
    rc = rdd_ag_processing_aqm_num_queues_get(&aqm_queues);
    ++aqm_queues;
    rc = rc ? rc : rdd_ag_processing_aqm_num_queues_set(aqm_queues);

    return rc;
}

/* Clear queue enable bit in the PROCESSING-side bitmask */
static bdmf_error_t _pi2_queue_enable_bit_clear(uint16_t queue_index)
{
    uint16_t aqm_queues;
    int rc;

    rc = rdpa_update_timestamp_insertion(queue_index);
    if (rc != BDMF_ERR_OK)
        return rc;

    rdd_ag_processing_aqm_num_queues_get(&aqm_queues);
    --aqm_queues;
    rdd_ag_processing_aqm_num_queues_set(aqm_queues);

    return BDMF_ERR_OK;
}
#endif /* #ifndef PD_TS_INSERTION_BY_HW */

#if defined(BCM_PON_XRDP) || defined(BCM6813)
#define PI2_PON_STASH_ENTRY_UNUSED  0xffffffff

/* PON queues are sensitive to dropping packets that were already reported.
 * Instead of reporting all of the bytes we report some and stash some, to be reported later (unless dropped).
 * Due to SRAM size limit there is a limited number of stashes.
 */
uint32_t pon_stash[PI2_PON_STASH_NUM_ENTRIES];
uint32_t pon_stash_initialized = 0;

static void pi2_pon_stash_init(void)
{
    int i;

    for (i = 0; i < PI2_PON_STASH_NUM_ENTRIES; i++)
        pon_stash[i] = PI2_PON_STASH_ENTRY_UNUSED;
}

static int pi2_pon_stash_alloc(uint16_t queue_index)
{
    int i, stash_index = PI2_PON_STASH_ENTRY_UNUSED;

    if (pon_stash_initialized == 0)
    {
        pi2_pon_stash_init();
        pon_stash_initialized = 1;
    }

    for (i = 0; i < PI2_PON_STASH_NUM_ENTRIES; i++)
    {
        if (pon_stash[i] == queue_index)
        {
#ifdef TM_C_CODE
            return rdd_ag_us_tm_scheduling_queue_table_stash_index_set(queue_index, i);
#else
            return rdd_ag_us_tm_scheduling_queue_extension_table_stash_index_set(queue_index, i);
#endif
        }
        else if (pon_stash[i] == PI2_PON_STASH_ENTRY_UNUSED)
        {
            stash_index = i;
        }
    }

    if (stash_index == PI2_PON_STASH_ENTRY_UNUSED)
        return -1;

    pon_stash[stash_index] = queue_index;

#ifdef TM_C_CODE
    return rdd_ag_us_tm_scheduling_queue_table_stash_index_set(queue_index, stash_index);
#else
    return rdd_ag_us_tm_scheduling_queue_extension_table_stash_index_set(queue_index, stash_index);
#endif
}

static void pi2_pon_stash_free(uint16_t queue_index)
{
    int i;

    if (pon_stash_initialized == 0)
        return;

    for (i = 0; i < PI2_PON_STASH_NUM_ENTRIES; i++)
    {
        if (pon_stash[i] == queue_index)
        {
#if (CHIP_VER < RDP_GEN_100) && defined(BCM_PON_XRDP)
            pi2_pon_stash_flush(queue_index, i);
#endif
            pon_stash[i] = PI2_PON_STASH_ENTRY_UNUSED;
            return;
        }
    }
}
#endif

/* Enable codel on queue */
bdmf_error_t rdd_pi2_enable(uint16_t queue_index, bdmf_boolean dual_queue, bdmf_boolean stash_required)
{
#ifndef TM_C_CODE
    uint32_t queue_enable_bits;
#endif
    uint8_t rel_queue_index = 0;
    void *probability_calc_desc = NULL;
#ifdef PD_TS_INSERTION_BY_HW
    qm_q_context q_context = {};
#endif
    rdd_pi2_group_t group;
    uint8_t rnr;
    void *qd_address, *qtd_address;
    bdmf_error_t rc;

    if (!is_initialized)
    {
        rc = _pi2_init(0);
        if (rc)
            return rc;
    }

    RDD_BTRACE("qm_queue_index = %d\n", queue_index);

    rc = _pi2_queue_to_group_core(queue_index, &group, &rnr);
    rc = rc ? rc : pi2_probability_calc_address_from_queue(queue_index, &probability_calc_desc);
    if (rc != BDMF_ERR_OK)
        return rc;
    if (probability_calc_desc == NULL)
        return BDMF_ERR_INTERNAL;

#ifndef PD_TS_INSERTION_BY_HW
    /* If timestamp is inserted by the f/w, AQM queue is indicated by a bit in SRAM table.
       Set this bit here. */
    rc = _pi2_queue_enable_bit_set(queue_index);
#else
    /* Timestamp is inserted by the h/w. Set timestamp resolution profile */
    rc = ag_drv_qm_q_context_get(queue_index, &q_context);
    q_context.timestamp_res_profile = QM_TIMESTAMP_RES_PI2_PROFILE;
    rc = rc ? rc : ag_drv_qm_q_context_set(queue_index, &q_context);
#endif

    rc = rc ? rc : _pi2_aqm_qd_address(queue_index, &qd_address, &qtd_address, &rel_queue_index);
    if (rc != BDMF_ERR_OK)
        return rc;

    RDD_PI2_QUEUE_DESCRIPTOR_PROBABILITY_WRITE(0, qd_address);
    RDD_PI2_QUEUE_DESCRIPTOR_PACKET_SELECT_PROBABILITY_WRITE(0, qd_address);
#ifdef XRDP_DUALQ_L4S
    RDD_PI2_QUEUE_TIMER_DESCRIPTOR_DUAL_QUEUE_WRITE(dual_queue, qtd_address);
#endif

    /* Enable on the scheduler side */
    switch (group)
    {
        case RDD_PI2_GROUP_PON:
            rc = rdd_ag_us_tm_scheduling_queue_table_pi2_enable_set(rel_queue_index, 1);
            rc = rc ? rc : rdd_ag_us_tm_scheduling_queue_table_aqm_enable_set(rel_queue_index, 1);
#if defined(BCM_PON_XRDP) || defined(BCM6813)
            if (stash_required)
            {
                /* Stashing away bytes for cancelling out PI2 drops is relevant only for PON (excluding GPON) */
                rc = rc ? rc : pi2_pon_stash_alloc(queue_index);
            }
#endif
            break;
        case RDD_PI2_GROUP_ETH:
            RDD_SCHEDULING_QUEUE_DESCRIPTOR_PI2_ENABLE_WRITE(
                1, (uint8_t *)RDD_DS_TM_SCHEDULING_QUEUE_TABLE_PTR(drv_qm_get_runner_idx(queue_index)) + ((rel_queue_index) * sizeof(SCHEDULING_QUEUE_DESCRIPTOR_STRUCT)));
            /* NOTE: Currently always enabling AQM stats if AQM is enabled */
            RDD_SCHEDULING_QUEUE_DESCRIPTOR_AQM_ENABLE_WRITE(
                1, (uint8_t *)RDD_DS_TM_SCHEDULING_QUEUE_TABLE_PTR(drv_qm_get_runner_idx(queue_index)) + ((rel_queue_index) * sizeof(SCHEDULING_QUEUE_DESCRIPTOR_STRUCT)));
            rel_queue_index += ds_q_group_idx * 16;
            break;
#ifdef PI2_ON_SERVICE_QUEUES
        case RDD_PI2_GROUP_SQ:
            rc = rdd_ag_service_queues_scheduling_queue_table_pi2_enable_set(rel_queue_index, 1);
            rc = rc ? rc : rdd_ag_service_queues_scheduling_queue_table_aqm_enable_set(rel_queue_index, 1);
            rel_queue_index += sq_q_group_idx * 16;
            break;
#endif
        default:
            /* Can't happen */
            break;
    }

    if (rc != BDMF_ERR_OK)
    {
        rdd_pi2_disable(queue_index, dual_queue);
        return rc;
    }

#ifdef TM_C_CODE
    /* set/clear the queue in the enabled queues vector. This is an relative queue_index bitmap for TX cores */
    _set_queue_enable_per_tx_core(queue_index, 1);
#else
    /* Enable periodic PI2 probability calculation for the queue */
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_PI2_QUEUE_MASK_READ(queue_enable_bits,
        probability_calc_desc, rel_queue_index/16);
    queue_enable_bits |= 1 << (rel_queue_index & 0xf);
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_PI2_QUEUE_MASK_WRITE(queue_enable_bits,
        probability_calc_desc, rel_queue_index/16);
#endif

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_pi2_disable(uint16_t queue_index, bdmf_boolean dual_queue)
{
#ifndef TM_C_CODE
    uint32_t queue_enable_bits;
#endif
    uint8_t rel_queue_index = 0;
    void *probability_calc_desc = NULL;
    rdd_pi2_group_t group;
    uint8_t rnr;
    int rc;

    RDD_BTRACE("qm_queue_index = %d\n", queue_index);

    rc = _pi2_queue_to_group_core(queue_index, &group, &rnr);
    rc = rc ? rc : pi2_probability_calc_address_from_queue(queue_index, &probability_calc_desc);
    rc = rc ? rc : _pi2_aqm_qd_address(queue_index, NULL, NULL, &rel_queue_index);
    if (rc != BDMF_ERR_OK)
        return rc;

#ifndef PD_TS_INSERTION_BY_HW
    /* If timestamp is inserted by the f/w, AQM queue is indicated by a bit in SRAM table.
       Clear this bit here. */
    rc = _pi2_queue_enable_bit_clear(queue_index);
    if (rc != BDMF_ERR_OK)
        return rc;
#endif

    /* Enable on the scheduler side */
    switch (group)
    {
        case RDD_PI2_GROUP_PON:
            rdd_ag_us_tm_scheduling_queue_table_aqm_enable_set(rel_queue_index, 0);
            rdd_ag_us_tm_scheduling_queue_table_pi2_enable_set(rel_queue_index, 0);
#if defined(BCM_PON_XRDP) || defined(BCM6813)
            pi2_pon_stash_free(queue_index);
#endif
            break;
        case RDD_PI2_GROUP_ETH:
            rel_queue_index = queue_index - drv_qm_get_ds_start(queue_index);
            RDD_SCHEDULING_QUEUE_DESCRIPTOR_AQM_ENABLE_WRITE(
                0, (uint8_t *)RDD_DS_TM_SCHEDULING_QUEUE_TABLE_PTR(drv_qm_get_runner_idx(queue_index)) + ((rel_queue_index) * sizeof(SCHEDULING_QUEUE_DESCRIPTOR_STRUCT)));
            RDD_SCHEDULING_QUEUE_DESCRIPTOR_PI2_ENABLE_WRITE(
                0, (uint8_t *)RDD_DS_TM_SCHEDULING_QUEUE_TABLE_PTR(drv_qm_get_runner_idx(queue_index)) + ((rel_queue_index) * sizeof(SCHEDULING_QUEUE_DESCRIPTOR_STRUCT)));
            rel_queue_index += ds_q_group_idx * 16;
            break;
#ifdef PI2_ON_SERVICE_QUEUES
        case RDD_PI2_GROUP_SQ:
            rdd_ag_service_queues_scheduling_queue_table_aqm_enable_set(rel_queue_index, 0);
            rdd_ag_service_queues_scheduling_queue_table_pi2_enable_set(rel_queue_index, 0);
            rel_queue_index += sq_q_group_idx * 16;
            break;
#endif
        default:
            /* Can't happen */
            break;
    }

#ifdef TM_C_CODE
    /* set/clear the queue in the enabled queues vector. This is an relative queue_index bitmap for TX cores */
    _set_queue_enable_per_tx_core(queue_index, 0);
#else
    /* Disable periodic PI2 probability calculation for the queue */
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_PI2_QUEUE_MASK_READ(queue_enable_bits,
        probability_calc_desc, rel_queue_index/16);
    queue_enable_bits &= ~(1 << (rel_queue_index & 0xf));
    RDD_PI2_PROBABILITY_CALC_DESCRIPTOR_PI2_QUEUE_MASK_WRITE(queue_enable_bits,
        probability_calc_desc, rel_queue_index/16);
#endif

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_pi2_queue_qd_get(uint16_t queue_index, rdd_pi2_queue_descriptor_t *qd)
{
    uint8_t rel_queue_index;
    void *qd_address, *qtd_address;
    int rc;

    rc = _pi2_aqm_qd_address(queue_index, &qd_address, &qtd_address, &rel_queue_index);
    if (rc)
    {
        memset(qd, 0, sizeof(*qd));
        return rc;
    }

    RDD_PI2_QUEUE_DESCRIPTOR_PROBABILITY_READ(qd->probability, qd_address);
    RDD_PI2_QUEUE_DESCRIPTOR_PACKET_SELECT_PROBABILITY_READ(qd->packet_select_probability, qd_address);
    RDD_PI2_QUEUE_TIMER_DESCRIPTOR_PREV_Q_DELAY_READ(qd->prev_q_delay, qtd_address);
#ifdef RDD_PI2_QUEUE_TIMER_DESCRIPTOR_Q_DELAY_READ
    RDD_PI2_QUEUE_TIMER_DESCRIPTOR_Q_DELAY_READ(qd->q_delay, qtd_address);
#endif

#ifdef XRDP_DUALQ_L4S
    RDD_PI2_QUEUE_TIMER_DESCRIPTOR_DUAL_QUEUE_READ(qd->dual_queue, qtd_address);

    if (qd->dual_queue)
    {
        uint16_t lq_queue_index = queue_index + 1; /* LQ immediately follows CQ */
        void *lq_qd_address, *lq_qtd_address;
        uint8_t lq_rel_queue_index;

        /* LQ descriptor coincides with CQ descriptor so we use the CQ function */
        rc = _pi2_aqm_qd_address(lq_queue_index, &lq_qd_address, &lq_qtd_address, &lq_rel_queue_index);
        if (rc)
        {
            memset(qd, 0, sizeof(*qd));
            return rc;
        }

        RDD_LAQM_QUEUE_DESCRIPTOR_PROBABILITY_READ(qd->laqm_probability, lq_qd_address);
        RDD_LAQM_QUEUE_DESCRIPTOR_PACKET_SELECT_PROBABILITY_READ(qd->laqm_packet_select_probability, lq_qd_address);
    }
    else
    {
        qd->laqm_probability = 0;
        qd->laqm_packet_select_probability = 0;
    }
#endif

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_pi2_cfg(rdd_pi2_group_t group, rdd_pi2_rtt_max_t rtt_max, rdd_pi2_target_delay_t target_delay)
{
    rdd_pi2_cfg_t cfg_org = rdd_pi2_cfg_per_group[group];
    void *probability_calc_desc = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;

#ifdef PI2_ON_SERVICE_QUEUES
    if (group != RDD_PI2_GROUP_PON && group != RDD_PI2_GROUP_ETH && group != RDD_PI2_GROUP_SQ)
#else
    if (group != RDD_PI2_GROUP_PON && group != RDD_PI2_GROUP_ETH)
#endif
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }

    rdd_pi2_cfg_per_group[group].rtt_max = rtt_max;
    rdd_pi2_cfg_per_group[group].target_delay = target_delay;

    if (group == RDD_PI2_GROUP_ETH)
    {
#ifdef MULTIPLE_BBH_TX_LAN
#ifdef DS_TM_0_UPDATE_FIFO_THREAD_NUMBER
        rc = pi2_probability_calc_address_from_queue(QM_QUEUE_DS_TX_0_START, &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc);
#endif
#ifdef DS_TM_1_UPDATE_FIFO_THREAD_NUMBER
        rc = pi2_probability_calc_address_from_queue(QM_QUEUE_DS_TX_1_START, &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc);
#endif
#ifdef DS_TM_2_UPDATE_FIFO_THREAD_NUMBER
        rc = pi2_probability_calc_address_from_queue(QM_QUEUE_DS_TX_2_START, &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(RDD_PI2_GROUP_ETH, probability_calc_desc);
#endif
#else
        rc = pi2_probability_calc_address_from_queue(drv_qm_get_ds_start(0), &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(group, probability_calc_desc);
#endif
    }
    else if (group == RDD_PI2_GROUP_PON)
    {
        rc = pi2_probability_calc_address_from_queue(drv_qm_get_us_start(), &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(group, probability_calc_desc);
    }
#ifdef PI2_ON_SERVICE_QUEUES
    else if (group == RDD_PI2_GROUP_SQ)
    {
        rc = pi2_probability_calc_address_from_queue(drv_qm_get_sq_start(), &probability_calc_desc);
        rc = rc ? rc : _pi2_calc_descriptor_cfg(group, probability_calc_desc);
    }
#endif

    if (rc)
    {
        rdd_pi2_cfg_per_group[group] = cfg_org;
        return rc;
    }

    return BDMF_ERR_OK;
}

bdmf_error_t rdd_pi2_cfg_get(rdd_pi2_group_t group, rdd_pi2_rtt_max_t *p_rtt_max, rdd_pi2_target_delay_t *p_target_delay)
{
    *p_rtt_max = rdd_pi2_cfg_per_group[group].rtt_max;
    *p_target_delay = rdd_pi2_cfg_per_group[group].target_delay;
    return BDMF_ERR_OK;
}

#ifdef XRDP_DUALQ_L4S
void get_pi2_stats_ptr(rdd_pi2_group_t group, void *pi2_stats_ptr[])
{
    tm_identifier_e tm_identity;
    int i;

    memset(pi2_stats_ptr, 0x00, sizeof(pi2_stats_ptr[0]) * TM_MAX_GROUP);

    if (group == RDD_PI2_GROUP_PON)
    {
        pi2_stats_ptr[0] = get_pi2_stats_table_p(TM_PON_DSL_AE);
    }
    else if (group == RDD_PI2_GROUP_ETH)
    {
        for (i = 0, tm_identity = TM_ETH_START; tm_identity <= TM_ETH_END; i++, tm_identity++)
        {
            pi2_stats_ptr[i] = get_pi2_stats_table_p(tm_identity);
        }
    }
    else if (group == RDD_PI2_GROUP_SQ)
    {
        pi2_stats_ptr[0] = get_pi2_stats_table_p(TM_ETH_SQ);
    }
}

void get_lq_stats_ptr(rdd_pi2_group_t group, void *lq_stats_ptr[])
{
    tm_identifier_e tm_identity;
    int i;

    memset(lq_stats_ptr, 0x00, sizeof(lq_stats_ptr[0]) * TM_MAX_GROUP);

    if (group == RDD_PI2_GROUP_PON)
    {
        lq_stats_ptr[0] = get_lq_stats_table_p(TM_PON_DSL_AE);
    }
    else if (group == RDD_PI2_GROUP_ETH)
    {
        for (i = 0, tm_identity = TM_ETH_START; tm_identity <= TM_ETH_END; i++, tm_identity++)
        {
            lq_stats_ptr[i] = get_lq_stats_table_p(tm_identity);
        }
    }
    else if (group == RDD_PI2_GROUP_SQ)
    {
        lq_stats_ptr[0] = get_lq_stats_table_p(TM_ETH_SQ);
    }
}
#endif

#endif
