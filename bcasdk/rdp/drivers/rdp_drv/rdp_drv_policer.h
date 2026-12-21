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

#ifndef _RDP_DRV_POLICER_H_
#define _RDP_DRV_POLICER_H_

#include "rdp_drv_cnpl.h"
#include "rdpa_policer.h"


typedef struct {
    uint8_t index;                    /* policer index */
    uint8_t is_dual;                  /* 0 - single bucket ; 1 - dual bucket */
    uint64_t commited_rate;           /* Committed Information Rate (CIR) - bps */
    uint64_t peak_rate;               /* PEAK Information Rate (PIR) - bps */
    uint64_t committed_burst_size;    /* Committed Burst Size (CBS) - bytes */
    uint64_t peak_burst_size;         /* PEAK Burst Size (PBS) - bytes */
    uint8_t overflow;                 /* dual bucket mode */
    uint8_t dei_mode;                 /* 0 - disable ; 1 - enable */
#if CHIP_VER >= RDP_GEN_50
    uint8_t is_fc;                    /* 0 - no; 1 - flow_control policer */
    uint32_t fc_threshold;            /* flow control threshold  */
#endif
} policer_cfg_t;

#if (CHIP_VER == RDP_GEN_62)
typedef struct {
    policer_cfg_t policer_cfg;
    uint64_t exist_committed_burst_size;
    int valid;
} rdpa_flow_control_policers_list_t;
#endif

typedef enum {
    drv_policers_not_initiated = 0,    /* driver not initated */
    drv_policers_hybrid_mode_ready,    /* driver is initiated on policers, turn to flow control mode is enabled */
    drv_policers_hybrid_mode_operated, /* driver is initiated on policer + flowcontorl mode */
    drv_policers_policers_only,        /* driver cannot be in flow control mode (flow contorl policers already occupied) */
} drv_policers_operation_mode_t;


#if CHIP_VER >= RDP_GEN_50
#define NUM_OF_PROFILES 8
typedef struct {
    uint8_t ref_count[NUM_OF_PROFILES];  /* profile ref count */
    uint16_t bkt_size[NUM_OF_PROFILES];  /* profile rvalue (same as register) */
} policer_priv_bkt_size_profile;
#endif

/* Policer factor to be added for every packet */
typedef enum {
    rdp_policer_factor_bytes_neg_8,   /* subtract 8B to policing */
    rdp_policer_factor_bytes_neg_4,   /* subtract 4B to policing */
    rdp_policer_factor_bytes_0,       /* don't add bytes to policing */
    rdp_policer_factor_bytes_4,       /* add 4B to policing */
    rdp_policer_factor_bytes_8,       /* add 8B to policing */
    rdp_policer_factor_num_of,        /* Number of possible types */
} rdp_policer_factor_bytes;

#if CHIP_VER < RDP_GEN_50
#define POLICER_PARAM_BUCKET_SIZE  4  /* 4 bytes */
typedef struct {
    struct
    {
        unsigned int rsv: 1;
        unsigned int overflow: 1;
        unsigned int bkt0_size_shiftr: 2;
        unsigned int bkt0_size_mult: 4;
        unsigned int bkt0_rate: 24;
    } bucket_0;

    struct
    {
        unsigned int rsv: 1;
        unsigned int bkt1_rate_sel: 1;
        unsigned int bkt1_size_shiftr: 2;
        unsigned int bkt1_size_mult: 4;
        unsigned int bkt1_rate: 24;
    } bucket_1;

} cnpl_dual_policer_param_cfg_t;
#elif CHIP_VER < RDP_GEN_100
#define POLICER_PARAM_BUCKET_SIZE  4  /* 4 bytes */
typedef struct {
    struct
    {
       unsigned int overflow: 1;
       unsigned int bkt0_size_prfl: 3;
       unsigned int bkt0_size_mult: 4;
       unsigned int bkt0_rate: 24;
    } bucket_0;

    /* Bucket_1 have two operation methods: 
       1. Addtional bucket for dual bucket.
       2. A bucket_0 threshhold for flow_control policer. 
    */
    union {
        struct {
            unsigned int rsv: 1;
            unsigned int bkt1_size_prfl: 3;
            unsigned int bkt1_size_mult: 4;
            unsigned int bkt1_rate: 24;
        };
        struct {
            unsigned int bkt0_thr;
        };
    } bucket_1;
} cnpl_dual_policer_param_cfg_t;
#endif

#if CHIP_VER >= RDP_GEN_100
void rdp_policer_bucket_profile_init(void);
#endif

/* first group defined as dual bucket */
/* to set single bucket parameters of second bucket should be zero */
#define CNPL_GROUP_DUAL_BUCKET_INDEX  0
#if defined(HW_POLICER_ONLY)
#define CNPL_GROUP_FLOW_CONTROL_INDEX  2
#endif

#define PPS_TO_BPS   (8 * POLICER_MTU_DEFAULT_VAL)

#if defined(HW_POLICER_ONLY)
#define MAX_MBS_VAL (POLICER_MTU_DEFAULT_VAL * 0xFFFF)
#else
#define MAX_MBS_VAL (0xFFFFFFFF)
#endif

bdmf_error_t drv_policer_group_init(void);
bdmf_error_t drv_cnpl_policer_set(policer_cfg_t* policer_cfg, policer_cfg_t* policer_old_cfg);
bdmf_error_t drv_cnpl_policer_clr(policer_cfg_t* policer_cfg);
#if defined(HW_POLICER_ONLY)
bdmf_error_t drv_cnpl_flow_control_policer_set(policer_cfg_t* policer_cfg, uint64_t old_committed_burst_size);
#endif
bdmf_error_t drv_policer_flow_control_group_init(void);
drv_policers_operation_mode_t drv_policer_state_get(void);
bdmf_error_t drv_policer_state_set(drv_policers_operation_mode_t policer_operation_mode);

static inline void drv_cnpl_policer_max_cbs_get(bdmf_rate_t commited_rate, bdmf_boolean is_legacy_hw_policer, uint32_t* max_committed_burst_byte_size)
{
    if (is_legacy_hw_policer)
    {
        do_div(commited_rate, POLICER_TIMER_PERIOD);
        commited_rate *= BUCKET_SIZE_RATE_MULT_MAX;
        do_div(commited_rate, 8);
        *max_committed_burst_byte_size = commited_rate;
    }
    else
    {
        *max_committed_burst_byte_size = MAX_MBS_VAL;
    }
}

static inline void drv_cnpl_policer_min_cbs_get(bdmf_rate_t commited_rate, bdmf_boolean is_legacy_hw_policer, uint32_t* min_committed_burst_byte_size)
{
    if (is_legacy_hw_policer)
    {
        do_div(commited_rate, POLICER_TIMER_PERIOD);
        do_div(commited_rate, 8);
        *min_committed_burst_byte_size = (uint32_t)commited_rate;
    }
    else
    {
        *min_committed_burst_byte_size = POLICER_MTU_DEFAULT_VAL;
    }
}

static inline void drv_cnpl_policer_default_cbs_get(bdmf_rate_t commited_rate, bdmf_boolean is_legacy_hw_policer, uint32_t* default_committed_burst_byte_size)
{
    if (is_legacy_hw_policer)
    {
        do_div(commited_rate, POLICER_TIMER_PERIOD);
        commited_rate *= BUCKET_SIZE_RATE_MULT_MAX;
        do_div(commited_rate, 8);
        *default_committed_burst_byte_size = commited_rate;
    }
    else
    {
        *default_committed_burst_byte_size = (commited_rate / 8 < MAX_MBS_VAL) ? commited_rate / 8 : MAX_MBS_VAL;
    }
}

#if !defined(HW_POLICER_ONLY)
static inline uint32_t drv_policer_rate_to_alloc(bdmf_rate_t  rate)
{
    do_div(rate, CNPL_SECOND_TO_US/TIMER_COMMON_PERIOD_IN_USEC);
    do_div(rate, 8); /* bits to bytes */
    return (uint32_t)rate;
}

static inline uint32_t drv_fw_policer_budget_remainder_get(bdmf_rate_t  rate)
{
    uint32_t alloc;

    rate *= 1000; /* Icrease the resolution before calculating the alloc */
    alloc = drv_policer_rate_to_alloc(rate);
    alloc = (alloc % 1000) * CNTR_REMAINDER_PERIOD;
    alloc /= 1000; /* Decrease the resolution back */

    return alloc;
}
#endif

#endif
