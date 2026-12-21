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


#include <bdmf_data_types.h>
#include <bdmf_errno.h>
#include "rdp_drv_policer.h"
#include "rdp_drv_proj_cntr.h"

#if CHIP_VER >= RDP_GEN_100
static __attribute__((unused))  void rdp_policer_bucket_profile_release(uint8_t hw_policer_id);
static __attribute__((unused))  int16_t rdp_policer_bucket_profile_alloc_and_set(uint8_t hw_policer_id, CNPL_PLC_PROFILE_STRUCT *p_struct);
static __attribute__((unused))  int16_t rdp_policer_bucket_profile_configure(uint8_t hw_policer_id, int delete, CNPL_PLC_PROFILE_STRUCT *p_struct);
static __attribute__((unused))  bdmf_error_t rdp_policer_bucket_profile_set(uint8_t hw_policer_id, int delete, CNPL_PLC_PROFILE_STRUCT *p_struct);
#endif /* CHIP_VER >= RDP_GEN_100 */
#if (CHIP_VER == RDP_GEN_62)
extern rdpa_flow_control_policers_list_t global_flow_control_policers[CNPL_POLICER_FLOW_CONTROL_NUM];
#endif

static drv_policers_operation_mode_t s_policer_state = drv_policers_not_initiated;

#if (CHIP_VER < RDP_GEN_100) 
#define drv_cnpl_policers_configurations_pl_size_prof_get(conf_idx, prf0, prf1) ag_drv_cnpl_policers_configurations_pl_size_prof_get((conf_idx), (prf0), (prf1))
#define drv_cnpl_policer_cfg_get(conf_idx, policer_cfg) ag_drv_cnpl_policer_cfg_get((conf_idx), (policer_cfg))
#define drv_cnpl_policer_cfg_set(conf_idx, policer_cfg) ag_drv_cnpl_policer_cfg_set((conf_idx), (policer_cfg)) 
#define drv_cnpl_policers_configurations_per_up_set(en, mtu) ag_drv_cnpl_policers_configurations_per_up_set((en), (mtu))
#define drv_cnpl_policers_configurations_pl_size_prof_set(conf_idx, prf0, prf1) ag_drv_cnpl_policers_configurations_pl_size_prof_set((conf_idx), (prf0), (prf1))
#define drv_cnpl_policers_configurations_pl_calc_type_set(conf_idx, vec) ag_drv_cnpl_policers_configurations_pl_calc_type_set((conf_idx), (vec))
#define drv_cnpl_policers_configurations_pl_calc_type_get(conf_idx, vec) ag_drv_cnpl_policers_configurations_pl_calc_type_get((conf_idx), (vec))

#else
#define drv_cnpl_policers_configurations_pl_size_prof_get(conf_idx, prf0, prf1) ag_drv_cnpl_policers_configurations_pl_size_prof_get(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (prf0), (prf1))
#define drv_cnpl_policer_cfg_get(conf_idx, policer_cfg) ag_drv_cnpl_policer_cfg_get(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (policer_cfg))
#define drv_cnpl_policer_cfg_set(conf_idx, policer_cfg) ag_drv_cnpl_policer_cfg_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (policer_cfg)) 
#if CHIP_VER >= RDP_GEN_101
/* PER_MLT: update period = 1024 * per_mlt cycles; 16 (HW default) == legacy 16K-cycle period */
#define CNPL_POLICER_PERIOD_MLT_DEFAULT 16
#define drv_cnpl_policers_configurations_per_up_set(en, mtu) ag_drv_cnpl_policers_configurations_per_up_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (en), (mtu), CNPL_POLICER_PERIOD_MLT_DEFAULT)
#else
#define drv_cnpl_policers_configurations_per_up_set(en, mtu) ag_drv_cnpl_policers_configurations_per_up_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (en), (mtu))
#endif
#define drv_cnpl_policers_configurations_pl_size_prof_set(conf_idx, prf0, prf1) ag_drv_cnpl_policers_configurations_pl_size_prof_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (prf0), (prf1))
#define drv_cnpl_policers_configurations_pl_calc_type_set(conf_idx, vec) ag_drv_cnpl_policers_configurations_pl_calc_type_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (vec))
#define drv_cnpl_policers_configurations_pl_calc_type_get(conf_idx, vec) ag_drv_cnpl_policers_configurations_pl_calc_type_get(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx), (vec))
#endif

#if CHIP_VER < RDP_GEN_50

static void _drv_policer_shift_size_get(unsigned long burst_size, uint32_t rate_to_alloc_unit, uint32_t  *size_mult, uint32_t *shift_size)
{
    int i;
    for (*shift_size = 3, i = 3; i >= 0; i--, (*shift_size)--)
    {
        *size_mult = (burst_size * 8) << *shift_size;

        *size_mult /= rate_to_alloc_unit;

        /* check if size_mult is valid using the specific shift_size */
        if ((*size_mult > 1) && (*size_mult <= 15))
            return;
    }
}
#else

policer_priv_bkt_size_profile g_policer_priv;
static int _drv_policer_set_profile(unsigned long burst_size)
{
    int profile_index;
    int free_prof_index = -1;
    uint16_t bkt_size;
    uint16_t prf0, prf1;

    bkt_size = burst_size / POLICER_MTU_DEFAULT_VAL;

    /* first check for match existing profile */
    for (profile_index = 0 ; profile_index < NUM_OF_PROFILES; profile_index++)
    {
        if (g_policer_priv.ref_count[profile_index] > 0)
        {
            if (g_policer_priv.bkt_size[profile_index] == bkt_size)
            {
                /* found match profile, update ref count and return index */
                g_policer_priv.ref_count[profile_index]++;
                BDMF_TRACE_DBG("_drv_policer_set_profile: profile_index %d, ref_cnt %d, bkt_size %d\n", profile_index, 
                                                               g_policer_priv.ref_count[profile_index], bkt_size);

                return profile_index;
            }
        }
        else
        {
            free_prof_index = profile_index;
            break;
        }
    }
    /* didnt found match profile, if there is empty profile create it, otherwise return error */
    if (free_prof_index != -1)
    {
        g_policer_priv.ref_count[free_prof_index] = 1;
        g_policer_priv.bkt_size[free_prof_index] = bkt_size;
        drv_cnpl_policers_configurations_pl_size_prof_get(free_prof_index / 2, &prf0, &prf1);
        if ((free_prof_index & 1) == 0)
        {
            prf0 = bkt_size;
        }
        else
        {
            prf1 = bkt_size;
        }
        drv_cnpl_policers_configurations_pl_size_prof_set(free_prof_index / 2, prf0, prf1);

        BDMF_TRACE_DBG("_drv_policer_set_profile: profile_index %d (free), bkt_size %d\n", free_prof_index, bkt_size);
        return free_prof_index;
    }
    else
    {
        BDMF_TRACE_ERR("Policers - there are not enough bucket types, only 8 types are supported\n");
        return -1;
    }
}

static void _drv_policer_clear_profile(unsigned long burst_size)
{
    int profile_index;
    uint16_t bkt_size;
    bkt_size = burst_size / POLICER_MTU_DEFAULT_VAL;

    /* check for match existing profile */
    for (profile_index = 0 ; profile_index < NUM_OF_PROFILES; profile_index++)
    {
        if ((g_policer_priv.ref_count[profile_index] > 0) && (g_policer_priv.bkt_size[profile_index] == bkt_size))
        {
            /* found match profile, update ref count and return quit */
            g_policer_priv.ref_count[profile_index]--;

            BDMF_TRACE_DBG("_drv_policer_clear_profile: profile_index %d, ref_cnt %d, bkt_size %d\n", profile_index, 
                                                            g_policer_priv.ref_count[profile_index], bkt_size);
            return;
        }
    }

    if (burst_size)
    {
        BDMF_TRACE_ERR("Policers - try to clean not exist profile (bkt_size=%d)\n", bkt_size);
    }
}

#endif


bdmf_error_t drv_policer_group_init(void)
{
    int rc = BDMF_ERR_OK;
#if CHIP_VER >= RDP_GEN_50
    int i;
#endif
    cnpl_policer_cfg policer_cfg;

    RDD_BTRACE("Policer base_address = 0x%x; Param base_address = 0x%x; CNPL end address = 0x%x\n", (CNPL_POLICER_BASE_ADDR <<3), 
               (CNPL_POLICER_PARAM_BASE_ADDR <<3), (CNPL_MEMORY_END_ADDR <<3));

    /* group 0 - dual bucket*/
    policer_cfg.bk_ba = CNPL_POLICER_BASE_ADDR;
    policer_cfg.pa_ba = CNPL_POLICER_PARAM_BASE_ADDR;
    policer_cfg.pl_double = 1;
    policer_cfg.pl_st = 0;
#if defined(HW_POLICER_ONLY)
    policer_cfg.pl_end = CNPL_POLICER_FLOW_CONTROL_OFFSET - 1;
#else
    policer_cfg.pl_end = CNPL_POLICER_NUM - 1;
#endif
#if CHIP_VER >= RDP_GEN_50
    policer_cfg.fc = 0;
    policer_cfg.n = drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US);
#endif

    rc = drv_cnpl_policer_cfg_set(CNPL_GROUP_DUAL_BUCKET_INDEX, &policer_cfg);

    /* group 1 -  not used, but need to be defined with false policer number */
    policer_cfg.bk_ba = 0;
    policer_cfg.pa_ba = 0;
    policer_cfg.pl_double = 0;
    policer_cfg.pl_st = CNPL_POLICER_NUM;
    policer_cfg.pl_end = CNPL_POLICER_NUM;
#if CHIP_VER >= RDP_GEN_50
    policer_cfg.fc = 0;
    policer_cfg.n = drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US);
#endif

    rc = rc ? rc : drv_cnpl_policer_cfg_set(1, &policer_cfg);
#if CHIP_VER < RDP_GEN_50
    rc = rc ? rc : drv_cnpl_policers_configurations_per_up_set(drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US), 1);
#else
    rc = rc ? rc : drv_cnpl_policers_configurations_per_up_set(1, POLICER_MTU_DEFAULT_VAL);

    /* init profiles ref count */
    if (drv_policer_state_get() == drv_policers_not_initiated)
    {
        for (i=0 ; i< NUM_OF_PROFILES; i++)
        {
            g_policer_priv.ref_count[i] = 0;
        }

#if CHIP_VER >= RDP_GEN_100
        /* init policer cfg profiles*/
        rdp_policer_bucket_profile_init();
#endif
    }

#endif
    return rc;
}

bdmf_error_t drv_policer_flow_control_group_init(void)
{
    int rc = BDMF_ERR_OK;
#if defined(HW_POLICER_ONLY)
    int i;
#endif
    cnpl_policer_cfg policer_cfg;

#if CHIP_VER >= RDP_GEN_100
    /* Clear the policer memories only if no policer was configured yet. */
    if (drv_policer_state_get() == drv_policers_not_initiated)
    {
        for (i = 0; i < CNPL_PLC_PROF_SEL_NUM; i++)
            rc = rc ? rc : ag_drv_cnpl_plc_prof_sel_mem_plc_prof_sel_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, i, 0);

        for (i = 0; i < CNPL_PLC_PROFILES_NUM; i++)
            rc = rc ? rc : ag_drv_cnpl_plc_profiles_mem_plc_profiles_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, i, 0);
    }
#endif

    RDD_BTRACE("Policer base_address = 0x%x; Param base_address = 0x%x; CNPL end address = 0x%x\n", (CNPL_POLICER_BASE_ADDR <<3), 
               (CNPL_POLICER_PARAM_BASE_ADDR <<3), (CNPL_MEMORY_END_ADDR <<3));

    /* group 0 - dual bucket*/
    policer_cfg.bk_ba = CNPL_POLICER_BASE_ADDR;
    policer_cfg.pa_ba = CNPL_POLICER_PARAM_BASE_ADDR;
    policer_cfg.pl_double = 1;
    policer_cfg.pl_st = 0;
    policer_cfg.pl_end = CNPL_POLICER_FLOW_CONTROL_OFFSET - 1;
#if defined(HW_POLICER_ONLY)
    policer_cfg.fc = 0;
    policer_cfg.n = drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US);
#endif
    rc = drv_cnpl_policer_cfg_set(CNPL_GROUP_DUAL_BUCKET_INDEX, &policer_cfg);

    /* group 1 -  not used, but need to be defined with false policer number */
    policer_cfg.bk_ba = 0;
    policer_cfg.pa_ba = 0;
    policer_cfg.pl_double = 0;
    policer_cfg.pl_st = CNPL_POLICER_NUM;
    policer_cfg.pl_end = CNPL_POLICER_NUM;
#if defined(HW_POLICER_ONLY)
    policer_cfg.fc = 0;
    policer_cfg.n = drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US);
#endif
    rc = rc ? rc : drv_cnpl_policer_cfg_set(1, &policer_cfg);

#if defined(HW_POLICER_ONLY)
    /* group 2 -  flow control */
    policer_cfg.bk_ba = CNPL_POLICER_FLOW_CONTROL_BASE_ADDR;
    policer_cfg.pa_ba = CNPL_POLICER_FLOW_CONTROL_PARAM_BASE_ADDR;
    policer_cfg.pl_double = 1;
    policer_cfg.pl_st = CNPL_POLICER_FLOW_CONTROL_OFFSET;
    policer_cfg.pl_end = CNPL_POLICER_FLOW_CONTROL_OFFSET + CNPL_POLICER_FLOW_CONTROL_NUM;
    policer_cfg.fc = 1;
    policer_cfg.n = drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US);

    rc = rc ? rc : drv_cnpl_policer_cfg_set(CNPL_GROUP_FLOW_CONTROL_INDEX, &policer_cfg);
#endif


#if !defined(HW_POLICER_ONLY)
    rc = rc ? rc : drv_cnpl_policers_configurations_per_up_set(drv_cnpl_periodic_update_us_to_n_get(CNPL_PERIODIC_UPDATE_US), 1);
#else
    rc = rc ? rc : drv_cnpl_policers_configurations_per_up_set(1, POLICER_MTU_DEFAULT_VAL);

    /* init profiles ref count */
    if (drv_policer_state_get() == drv_policers_not_initiated)
    {
        for (i=0 ; i< NUM_OF_PROFILES; i++)
        {
            g_policer_priv.ref_count[i] = 0;
        }
    }
#endif

    return rc;
}

static inline uint32_t _drv_policer_rate_to_alloc_unit(bdmf_rate_t rate_bps, uint32_t period_us)
{
    bdmf_rate_t divided = rate_bps + (CNPL_SECOND_TO_US / period_us) / 2;
    uint32_t divider = CNPL_SECOND_TO_US / period_us;

    do_div(divided, divider);

    return (uint32_t)divided;
}

#if CHIP_VER >= RDP_GEN_100

#define POLICER_BUCKET_PROFILE_EMPTY -1

#define POLICER_BUCKET_PROFILE_TABLE_SIZE (CNPL_POLICER_FLOW_CONTROL_OFFSET + CNPL_POLICER_FLOW_CONTROL_NUM)
int16_t policer_to_bucket_profile[POLICER_BUCKET_PROFILE_TABLE_SIZE];
rdpa_policer_bucket_profile_data_t rdpa_policer_bucket_profile_data[RDPA_NUM_PROFILES_POLICER_CFG];

void rdp_policer_bucket_profile_init(void)
{
    int i;
    for (i = 0; i < POLICER_BUCKET_PROFILE_TABLE_SIZE; i++)
    {
        policer_to_bucket_profile[i] = POLICER_BUCKET_PROFILE_EMPTY;
    }

    for (i = 0; i < RDPA_NUM_PROFILES_POLICER_CFG; i++)
    {
        rdpa_policer_bucket_profile_data[i].ref_cnt = 0;
    }
}

static __attribute__((unused)) void rdp_policer_bucket_profile_release(uint8_t hw_policer_id)
{
    int16_t profile_id = POLICER_BUCKET_PROFILE_EMPTY;
    if (policer_to_bucket_profile[hw_policer_id] != POLICER_BUCKET_PROFILE_EMPTY)
    {
        /* found exist policer id*/
        profile_id = policer_to_bucket_profile[hw_policer_id];
        /* delete exist profile, remove ref counter and pointer lookup table to profile */

        policer_to_bucket_profile[hw_policer_id] = POLICER_BUCKET_PROFILE_EMPTY;
        rdpa_policer_bucket_profile_data[profile_id].ref_cnt--;

        BDMF_TRACE_DBG("rdp_policer_bucket_profile_configure: policer_cfg profile:%d ref_cnt=%d\n", profile_id, rdpa_policer_bucket_profile_data[profile_id].ref_cnt);
    }
}

/* alloc bucket profile, return the profile index or POLICER_BUCKET_PROFILE_EMPTY*/
static __attribute__((unused)) int16_t rdp_policer_bucket_profile_alloc_and_set(uint8_t hw_policer_id, CNPL_PLC_PROFILE_STRUCT *p_struct)
{
    int16_t profile_id = POLICER_BUCKET_PROFILE_EMPTY;
    int i;

    /* check for new profile*/
    for (i = 0; i < RDPA_NUM_PROFILES_POLICER_CFG; i++)
    {
        if ((rdpa_policer_bucket_profile_data[i].ref_cnt == 0) && (profile_id == POLICER_BUCKET_PROFILE_EMPTY))
        {
            profile_id = i;
        }
        else if ((rdpa_policer_bucket_profile_data[i].word_32[0] == p_struct->word_32[0]) &&
            (rdpa_policer_bucket_profile_data[i].word_32[1] == p_struct->word_32[1]) && 
            (rdpa_policer_bucket_profile_data[i].word_32[2] == p_struct->word_32[2]))
            {
                /* found existing profile that match the required parameters*/
                profile_id = i;
                break;
            }
    }

    if (profile_id != POLICER_BUCKET_PROFILE_EMPTY)
    {
        policer_to_bucket_profile[hw_policer_id] = profile_id;
        rdpa_policer_bucket_profile_data[profile_id].ref_cnt++;
        rdpa_policer_bucket_profile_data[profile_id].word_32[0] = p_struct->word_32[0];
        rdpa_policer_bucket_profile_data[profile_id].word_32[1] = p_struct->word_32[1];
        rdpa_policer_bucket_profile_data[profile_id].word_32[2] = p_struct->word_32[2];
        BDMF_TRACE_DBG("rdp_policer_bucket_profile_configure: policer_cfg profile:%d ref_cnt=%d\n", profile_id, rdpa_policer_bucket_profile_data[profile_id].ref_cnt);
    }
    return profile_id;
}

/* release old (used) profile and allocate new profile that is match the required parameters*/
static __attribute__((unused)) int16_t rdp_policer_bucket_profile_configure(uint8_t hw_policer_id, int delete, CNPL_PLC_PROFILE_STRUCT *p_struct)
{
    /* 1. first release exist profile (if it doesnt exist do nothing)*/
    rdp_policer_bucket_profile_release(hw_policer_id);
    
    /* 2. in case of profile delete, exist, dont do anything else*/
    if (delete)
        return POLICER_BUCKET_PROFILE_EMPTY;

    /* 3. here we need new profile (or exist) allocate bucket profile*/
    return rdp_policer_bucket_profile_alloc_and_set(hw_policer_id, p_struct);
}

/* find bucket profile and write to hw the configuration */
static __attribute__((unused)) bdmf_error_t rdp_policer_bucket_profile_set(uint8_t hw_policer_id, int delete, CNPL_PLC_PROFILE_STRUCT *p_struct)
{
    uint8_t i; 
    bdmf_error_t rc = BDMF_ERR_OK; 
    int16_t profile_id = rdp_policer_bucket_profile_configure(hw_policer_id, delete, p_struct);
    uint32_t conf_idx;

    if (delete) 
    {
        /* on delete, all is done inside rdp_policer_bucket_profile_configure, and quit*/
        return 0;
    }

    if (profile_id == POLICER_BUCKET_PROFILE_EMPTY)
        return BDMF_ERR_NORES;

    conf_idx = profile_id * 4;/* 4 words per profile */

    /* write the configuration */
    for (i = 0; i < 3; i++)  /* Data size is 76 bits. Word 3 is not relevant*/
    {
        rc = ag_drv_cnpl_plc_profiles_mem_plc_profiles_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, (conf_idx+i), (p_struct->word_32[i]));
        if (rc != BDMF_ERR_OK)
           return rc;
    }

    /* set policer X to point to profile. - note there is HW bug and FC and normal policers start in 0, so we avoid allocate first 8 policers */

    {
        uint32_t word_idx, lane, word_val = 0;

        if (hw_policer_id >= CNPL_POLICER_FLOW_CONTROL_OFFSET)
        {
            uint32_t rel = hw_policer_id - CNPL_POLICER_FLOW_CONTROL_OFFSET;  /* 0..7 */
            word_idx = (rel >> 2);   /* FC prof_sel base = byte 0x300 */
            lane     = rel & 0x3;
        }
        else
        {
            word_idx = hw_policer_id >> 2;          /* 4 policers per 32-bit word */
            lane     = hw_policer_id & 0x3;
        }

        rc = ag_drv_cnpl_plc_prof_sel_mem_plc_prof_sel_data_get(CNPL_ACC_HW_BLOCK_ID_POLICER, word_idx, &word_val);
        word_val &= ~(0xFFu << (lane * 8));
        word_val |= ((uint32_t)(profile_id & 0xFF)) << (lane * 8);
        rc = rc ? rc : ag_drv_cnpl_plc_prof_sel_mem_plc_prof_sel_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, word_idx, word_val);
    }
    return rc;
}
#endif /* CHIP_VER >= RDP_GEN_100 */

bdmf_error_t drv_cnpl_policer_set(policer_cfg_t* policer_cfg, policer_cfg_t* policer_old_cfg)
{
#if CHIP_VER < RDP_GEN_50
    uint32_t size_mult, shift_size;
#else
    int prof_idx;
#endif
    int rc = BDMF_ERR_OK;
    cnpl_policer_cfg policer_group_cfg;
    uint32_t commited_rate_to_alloc_unit, peak_rate_to_alloc_unit;
#if CHIP_VER < RDP_GEN_100
    uint32_t policer_type_vector;
    uint32_t policer_param_offset;
    cnpl_dual_policer_param_cfg_t cnpl_policer_param = {};
#else
    CNPL_PLC_PROFILE_STRUCT cnpl_policer_param = {};
#endif

    rc = drv_cnpl_policer_cfg_get(CNPL_GROUP_DUAL_BUCKET_INDEX, &policer_group_cfg);

    if (rc)
        return BDMF_ERR_INVALID_OP;
 
    /* set policer algorithm (calc_type): read the current value, set/clear this
       policer's bit (1 when peak_rate && !overflow), write it back. */
#if CHIP_VER < RDP_GEN_100
    drv_cnpl_policers_configurations_pl_calc_type_get(policer_cfg->index/32, &policer_type_vector);
    if (policer_cfg->peak_rate && !policer_cfg->overflow)
        policer_type_vector = policer_type_vector | (1 << (policer_cfg->index%32));
    else
        policer_type_vector = policer_type_vector & ~(1 << (policer_cfg->index%32));
    drv_cnpl_policers_configurations_pl_calc_type_set(policer_cfg->index/32, policer_type_vector);
#else
    /* CRDP: the bucket line (main mem) is NOT written by the profile path, so
       initialize it here - otherwise it keeps reset/stale garbage (0xffffffff)
       and the policer never limits. Zero bkt0 & bkt1 and set calc_type in bit 74.
       16B per entry -> CR words {reg0,reg1,reg2} at (bk_ba+index)*4;
       reg2 = {21'b0, line[74:64]}, so calc_type (line[74]) = reg2 bit 10. */
    {
        uint32_t bkt_word  = (policer_group_cfg.bk_ba + policer_cfg->index) * 4;
        uint32_t calc_type = (policer_cfg->peak_rate && !policer_cfg->overflow) ? 1 : 0;

        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 0, 0);                 /* bkt1[31:0]               */
        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 1, 0);                 /* bkt1[36:32] | bkt0[26:0] */
        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 2, calc_type << 10);   /* bkt0[36:27] | calc_type  */
    }
#endif

    commited_rate_to_alloc_unit = _drv_policer_rate_to_alloc_unit(policer_cfg->commited_rate, CNPL_PERIODIC_UPDATE_US);
#if CHIP_VER >= RDP_GEN_50
    commited_rate_to_alloc_unit = commited_rate_to_alloc_unit / 8;
#endif
#if CHIP_VER < RDP_GEN_100
    cnpl_policer_param.bucket_0.bkt0_rate =  commited_rate_to_alloc_unit;
    cnpl_policer_param.bucket_0.overflow =  policer_cfg->overflow;
#else
    cnpl_policer_param.bkt0_rate_high  = (commited_rate_to_alloc_unit >> CNPL_PLC_PROFILE_BKT0_RATE_LOW_F_WIDTH) & ((1 << CNPL_PLC_PROFILE_BKT0_RATE_HIGH_F_WIDTH) - 1); /* Upper 12 bits of bkt0 rate */
    cnpl_policer_param.bkt0_rate_low  =   commited_rate_to_alloc_unit & ((1 << CNPL_PLC_PROFILE_BKT0_RATE_LOW_F_WIDTH) - 1);                                             /* Lower 16 bits of bkt0 rate */
    cnpl_policer_param.overflow =  policer_cfg->overflow;
#endif

#if CHIP_VER < RDP_GEN_50
    _drv_policer_shift_size_get(policer_cfg->committed_burst_size, commited_rate_to_alloc_unit, &size_mult, &shift_size);

    cnpl_policer_param.bucket_0.bkt0_size_mult = (size_mult & 0xF);
    cnpl_policer_param.bucket_0.bkt0_size_shiftr=  shift_size;

#else

#if CHIP_VER < RDP_GEN_100
    cnpl_policer_param.bucket_0.bkt0_size_mult = 1;
#else
    cnpl_policer_param.bkt0_size_mult = 1;
#endif

    if (policer_old_cfg->committed_burst_size)
        _drv_policer_clear_profile(policer_old_cfg->committed_burst_size);

    prof_idx = _drv_policer_set_profile(policer_cfg->committed_burst_size);
    if (prof_idx == -1)
    {
        return BDMF_ERR_NORES;
    }

#if CHIP_VER < RDP_GEN_100
    cnpl_policer_param.bucket_0.bkt0_size_prfl = prof_idx;
#else
    cnpl_policer_param.bkt0_size_prfl = prof_idx;
#endif

#endif

    /* if no rates -> single bucket */
    if (policer_cfg->peak_burst_size)
    {
        if (policer_cfg->peak_rate) /* dual bucket two rates */
        {
            peak_rate_to_alloc_unit = _drv_policer_rate_to_alloc_unit(policer_cfg->peak_rate, CNPL_PERIODIC_UPDATE_US);
#if CHIP_VER >= RDP_GEN_50
            peak_rate_to_alloc_unit = peak_rate_to_alloc_unit / 8;
#endif


#if CHIP_VER < RDP_GEN_100
            cnpl_policer_param.bucket_1.bkt1_rate =  peak_rate_to_alloc_unit;
#else
            cnpl_policer_param.bkt1_rate_high  = (peak_rate_to_alloc_unit >> CNPL_PLC_PROFILE_BKT1_RATE_LOW_F_WIDTH) & ((1 << CNPL_PLC_PROFILE_BKT1_RATE_HIGH_F_WIDTH) - 1);  /* Upper 6 bits of bkt1 rate */
            cnpl_policer_param.bkt1_rate_low   =  peak_rate_to_alloc_unit & ((1 << CNPL_PLC_PROFILE_BKT1_RATE_LOW_F_WIDTH) - 1);                                              /* Lower 22 bits of bkt1 rate */
#endif

#if CHIP_VER < RDP_GEN_50
            _drv_policer_shift_size_get(policer_cfg->peak_burst_size, peak_rate_to_alloc_unit, &size_mult, &shift_size);
            cnpl_policer_param.bucket_1.bkt1_size_mult=  (size_mult & 0xF);
            /* for second bucket rate configuration use peak_rate */
            cnpl_policer_param.bucket_1.bkt1_rate_sel = 1;
#else
#if CHIP_VER < RDP_GEN_100
            cnpl_policer_param.bucket_1.bkt1_size_mult = 1;
#else
            cnpl_policer_param.bkt1_size_mult = 1;
#endif

            if (policer_old_cfg->peak_burst_size)
                _drv_policer_clear_profile(policer_old_cfg->peak_burst_size);

            prof_idx = _drv_policer_set_profile(policer_cfg->peak_burst_size);
            if (prof_idx == -1)
            {
                return BDMF_ERR_NORES;
            }
#if CHIP_VER < RDP_GEN_100
            cnpl_policer_param.bucket_1.bkt1_size_prfl = prof_idx;
#else
            cnpl_policer_param.bkt1_size_prfl = prof_idx;
#endif
#endif
        }
        else /* dual bucket single rate */
        {
#if CHIP_VER < RDP_GEN_50
            /* configured as best effort for second bucket - single rate overflow*/
            _drv_policer_shift_size_get(policer_cfg->peak_burst_size, commited_rate_to_alloc_unit, &size_mult, &shift_size);
            cnpl_policer_param.bucket_1.bkt1_size_mult = (size_mult & 0xF);
            /* for second bucket rate configuration use commited_rate  bit1 = 0*/
            cnpl_policer_param.bucket_1.bkt1_rate_sel = 0;
#else
#if CHIP_VER < RDP_GEN_100
            cnpl_policer_param.bucket_1.bkt1_size_mult = 1;
#else
            cnpl_policer_param.bkt1_size_mult = 1;
#endif

            if (policer_old_cfg->peak_burst_size)
                _drv_policer_clear_profile(policer_old_cfg->peak_burst_size);

            prof_idx = _drv_policer_set_profile(policer_cfg->peak_burst_size);
            if (prof_idx == -1)
            {
                return BDMF_ERR_NORES;
            }
#if CHIP_VER < RDP_GEN_100
            cnpl_policer_param.bucket_1.bkt1_size_prfl = prof_idx;
#else
            cnpl_policer_param.bkt1_size_prfl = prof_idx;
#endif
#endif
        }
#if CHIP_VER < RDP_GEN_50
        cnpl_policer_param.bucket_1.bkt1_size_shiftr =  shift_size;
#endif
    }

#if CHIP_VER < RDP_GEN_100
    policer_param_offset = (policer_group_cfg.pa_ba  <<3)+ (policer_cfg->index * (policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE);
    MWRITE_BLK_8((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(CNPL, 0) + policer_param_offset), &cnpl_policer_param, ((policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE));
#else
    rc = rdp_policer_bucket_profile_set(policer_cfg->index, 0, &cnpl_policer_param);
#endif

    return rc;
}
#if defined(HW_POLICER_ONLY)
bdmf_error_t drv_cnpl_flow_control_policer_set(policer_cfg_t* policer_cfg, uint64_t old_committed_burst_size)
{
    int prof_idx;
    int rc = BDMF_ERR_OK;
    cnpl_policer_cfg policer_group_cfg ={};
    uint32_t commited_rate_to_alloc_unit;

#if CHIP_VER < RDP_GEN_100
    uint32_t policer_param_offset;
    cnpl_dual_policer_param_cfg_t cnpl_policer_param = {};
#else
    CNPL_PLC_PROFILE_STRUCT cnpl_policer_param = {};
    if (policer_cfg->index < CNPL_POLICER_FLOW_CONTROL_OFFSET)
        return BDMF_ERR_PARM;
#endif

    rc = drv_cnpl_policer_cfg_get(CNPL_GROUP_FLOW_CONTROL_INDEX, &policer_group_cfg);
    if (rc)
        return BDMF_ERR_INVALID_OP;

    commited_rate_to_alloc_unit = _drv_policer_rate_to_alloc_unit(policer_cfg->commited_rate, CNPL_PERIODIC_UPDATE_US);
    commited_rate_to_alloc_unit = commited_rate_to_alloc_unit / 8;

#if CHIP_VER < RDP_GEN_100 
    cnpl_policer_param.bucket_0.bkt0_rate =  commited_rate_to_alloc_unit;
    cnpl_policer_param.bucket_0.overflow =  policer_cfg->overflow;
    cnpl_policer_param.bucket_0.bkt0_size_mult = 1;
#else
    cnpl_policer_param.bkt0_rate_high  = (commited_rate_to_alloc_unit >> CNPL_PLC_PROFILE_BKT0_RATE_LOW_F_WIDTH) & ((1 << CNPL_PLC_PROFILE_BKT0_RATE_HIGH_F_WIDTH) - 1); /* Upper 12 bits of bkt0 rate */
    cnpl_policer_param.bkt0_rate_low  =   commited_rate_to_alloc_unit & ((1 << CNPL_PLC_PROFILE_BKT0_RATE_LOW_F_WIDTH) - 1);                                             /* Lower 16 bits of bkt0 rate */
    cnpl_policer_param.overflow =  policer_cfg->overflow;
    cnpl_policer_param.bkt0_size_mult = 1;
#endif

    if (old_committed_burst_size)
        _drv_policer_clear_profile(old_committed_burst_size);
    
    prof_idx = _drv_policer_set_profile(policer_cfg->committed_burst_size);
    if (prof_idx == -1)
    {
        return BDMF_ERR_NORES;
    }

#if CHIP_VER < RDP_GEN_100 
    cnpl_policer_param.bucket_0.bkt0_size_prfl = prof_idx;
    cnpl_policer_param.bucket_1.bkt0_thr = policer_cfg->fc_threshold;
#else
    cnpl_policer_param.bkt0_size_prfl = prof_idx;
    /* we have only 32 bit but it supports 36 bits*/
    ag_drv_cnpl_policers_fc_thr_fc_thr_m_set(CNPL_ACC_HW_BLOCK_ID_POLICER, CNPL_POLICER_FLOW_GET_FLOW_CONTROL_INDEX(policer_cfg->index), 0);
    ag_drv_cnpl_policers_fc_thr_fc_thr_l_set(CNPL_ACC_HW_BLOCK_ID_POLICER, CNPL_POLICER_FLOW_GET_FLOW_CONTROL_INDEX(policer_cfg->index), policer_cfg->fc_threshold);
#endif

#if CHIP_VER < RDP_GEN_100
    policer_param_offset = (policer_group_cfg.pa_ba  <<3)+ (policer_cfg->index * (policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE);
    MWRITE_BLK_8((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(CNPL, 0) + policer_param_offset), &cnpl_policer_param, ((policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE));
#else
    rc = rdp_policer_bucket_profile_set(policer_cfg->index, 0, &cnpl_policer_param);

    /* CRDP: initialize the FC policer bucket line (bkt0=0, bkt1=0) - the profile
       write doesn't touch the bucket memory. FC bucket line = (fc bk_ba +
       relative offset)*4, matching how the police engine addresses it. */
    {
        uint32_t rel      = CNPL_POLICER_FLOW_GET_FLOW_CONTROL_INDEX(policer_cfg->index);
        uint32_t bkt_word = (policer_group_cfg.bk_ba + rel) * 4;

        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 0, 0);
        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 1, 0);
        rc = rc ? rc : ag_drv_cnpl_main_memory_main_data_set(CNPL_ACC_HW_BLOCK_ID_POLICER, bkt_word + 2, 0);
    }
#endif

#if (CHIP_VER == RDP_GEN_62)
    global_flow_control_policers[policer_cfg->index].exist_committed_burst_size = policer_cfg->committed_burst_size;
    global_flow_control_policers[policer_cfg->index].valid = 1;
    memcpy((void *)&global_flow_control_policers[policer_cfg->index].policer_cfg, (void *)policer_cfg, sizeof(policer_cfg_t));
#endif

    return rc;
}
#endif

bdmf_error_t drv_cnpl_policer_clr(policer_cfg_t* policer_cfg)
{
    int rc = BDMF_ERR_OK;
    cnpl_policer_cfg policer_group_cfg = {};
    uint32_t policer_group;

#if CHIP_VER < RDP_GEN_100
    uint32_t policer_param_offset;
    cnpl_dual_policer_param_cfg_t cnpl_policer_param = {};
#else
    CNPL_PLC_PROFILE_STRUCT cnpl_policer_param = {};
#endif

#if defined(HW_POLICER_ONLY)
    policer_group = (policer_cfg->is_fc ? CNPL_GROUP_FLOW_CONTROL_INDEX : CNPL_GROUP_DUAL_BUCKET_INDEX);
#else
    policer_group = CNPL_GROUP_DUAL_BUCKET_INDEX;
#endif

    rc = drv_cnpl_policer_cfg_get(policer_group, &policer_group_cfg);
    if (rc)
        return BDMF_ERR_INVALID_OP;

#if CHIP_VER >= RDP_GEN_50
    if (policer_cfg->is_dual)
        _drv_policer_clear_profile(policer_cfg->peak_burst_size);

    _drv_policer_clear_profile(policer_cfg->committed_burst_size);
#endif

#if CHIP_VER < RDP_GEN_100 
    policer_param_offset = (policer_group_cfg.pa_ba <<3 )+ (policer_cfg->index * (policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE);
    MWRITE_BLK_8((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(CNPL, 0) + policer_param_offset), &cnpl_policer_param, ((policer_group_cfg.pl_double + 1) * POLICER_PARAM_BUCKET_SIZE));
#else
    rc = rdp_policer_bucket_profile_set(policer_cfg->index, 1, &cnpl_policer_param);
#endif

#if (CHIP_VER == RDP_GEN_62)
    if (policer_cfg->is_fc)
    {
        global_flow_control_policers[policer_cfg->index].valid = 0;
    }
#endif
    
    return rc;
}

drv_policers_operation_mode_t drv_policer_state_get(void)
{
   return s_policer_state;
}

bdmf_error_t drv_policer_state_set(drv_policers_operation_mode_t policer_operation_mode)
{
     s_policer_state = policer_operation_mode; 
     return BDMF_ERR_OK;
}
