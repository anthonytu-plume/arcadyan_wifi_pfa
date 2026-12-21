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


#include "rdd_defs.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_proj_cntr.h"
#if defined(BCM_PON_XRDP)
#include "rdp_drv_natc_counters.h"
#endif
#include "rdp_drv_arch.h"
#include "xrdp_autogens.h"


extern dpi_params_t *p_dpi_cfg;
extern cntr_group_cfg_t cntr_group_cfg[CNTR_GROUP_GROUPS_NUMBER];
static bdmf_boolean is_cntr_not_accumulative = 0; /*cntr control flag: 0 - accumulate counters*/
                                                  /*                   1 - not accumulate*/
bdmf_error_t drv_cntr_group_init(void)
{
    uint8_t index, cntr_group_index;
    int rc = BDMF_ERR_OK;
    cnpl_group_cfg_t *cnpl_group_cfg_ptr;
    cnpl_counter_cfg cntr_cfg = {};
    uint32_t last_cntr = 0;

    RDD_BTRACE("\n");

#if defined(BCM_PON_XRDP) || defined(RDP_UFC)
    rc = rdp_drv_proj_cntr_init();
    if (rc)
        BDMF_TRACE_RET(rc, "error couldn't allocate counters");
#else
    RDD_BTRACE("drv_cntr_group_init, last_counter address offset = %d\n", CNPL_END_ADDR );
#endif

    for (cntr_group_index = 0; cntr_group_index < CNTR_GROUP_GROUPS_NUMBER; cntr_group_index++)
    {
        for (index = 0; (index < MAX_CNPL_GROUPS_PER_CNTR_GROUP) && !rc; index++)
        {
            cnpl_group_cfg_ptr = &(cntr_group_cfg[cntr_group_index].cnpl_group_cfg[index]);
            if (!cnpl_group_cfg_ptr->valid)
                continue;
            cntr_cfg.ba = cnpl_group_cfg_ptr->base_addr;
            cntr_cfg.clr = cnpl_group_cfg_ptr->clr_on_read;
            cntr_cfg.cn0_byts = cnpl_group_cfg_ptr->cntr_size;
            cntr_cfg.cn_double = cnpl_group_cfg_ptr->cntr_type;
            cntr_cfg.wrap = cnpl_group_cfg_ptr->wrap_around;
            if (cntr_group_cfg[cntr_group_index].hw_type == cntr_cnpl)
                rc = drv_cnpl_counter_cfg_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, cnpl_group_cfg_ptr->group_id, &cntr_cfg);
        }
        /* last counter of each CNTR group is saved for default counter */
        if (!cntr_group_cfg[cntr_group_index].cntr_number)
            continue;
        last_cntr = cntr_group_cfg[cntr_group_index].cntr_number - 1;
        cntr_group_cfg[cntr_group_index].cntr_occuiped_arr[last_cntr] = 1;
    }

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    /* Buf manager counters init */
    rc = rc ? rc : drv_bufmng_init();
#endif

    return rc;
}

bdmf_error_t drv_cntr_counter_alloc(uint8_t cntr_group, uint32_t *cntr_id)
{
    uint32_t cntr_index;
    int rc = BDMF_ERR_OK;

    RDD_BTRACE("cntr_group = %d, cntr_id = %px\n", cntr_group, cntr_id);

    for (cntr_index = 0; cntr_index < cntr_group_cfg[cntr_group].cntr_number; cntr_index++)
    {
        if (cntr_group_cfg[cntr_group].cntr_occuiped_arr[cntr_index])
            continue;

        cntr_group_cfg[cntr_group].cntr_occuiped_arr[cntr_index] = 1;
#if defined(BCM_PON_XRDP)
        if (cntr_group_cfg[cntr_group].hw_type == cntr_natc)
        {
            uint32_t entry_index;

            rc = drv_natc_counters_add_new_counter(cntr_group, &entry_index, cntr_index);
        }
        else
#endif
        {
            /* clear counter for each of the CNPL groups*/
            rc = drv_cntr_counter_clr(cntr_group, cntr_index);
        }

        *cntr_id = (uint32_t)cntr_index;
        return rc;
    }
    *cntr_id = cntr_group_cfg[cntr_group].cntr_number - 1;
    return BDMF_ERR_NOENT;
}

bdmf_error_t drv_cntr_counter_dealloc(uint8_t cntr_group, uint32_t cntr_id)
{
    RDD_BTRACE("cntr_group = %d, cntr_id = %d\n", cntr_group, cntr_id);

    if (cntr_id > cntr_group_cfg[cntr_group].cntr_number)
        return BDMF_ERR_PARM;

    cntr_group_cfg[cntr_group].cntr_occuiped_arr[cntr_id] = 0;
#if defined(BCM_PON_XRDP)
    if (cntr_group_cfg[cntr_group].hw_type == cntr_natc)
    {
        return drv_natc_counters_remove_counter(cntr_group, cntr_id);
    }
    else
#endif
    {
        /* clear counter for each of the CNPL groups*/
        return drv_cntr_counter_clr(cntr_group, cntr_id);
    }
}

bdmf_error_t drv_cntr_counter_clr(uint8_t cntr_group, uint32_t cntr_id)
{
    int rc = BDMF_ERR_OK;
    uint8_t index;
    cnpl_group_cfg_t *cnpl_group_cfg_ptr;
    if (cntr_group_cfg[cntr_group].hw_type == cntr_natc)
        return BDMF_ERR_NOT_SUPPORTED;

    RDD_BTRACE("cntr_group = %d, cntr_id = %d\n", cntr_group, cntr_id);

    if (cntr_id > cntr_group_cfg[cntr_group].cntr_number)
        return BDMF_ERR_PARM;

    /* clear counter for each of the CNPL groups*/
    for (index = 0; (index < MAX_CNPL_GROUPS_PER_CNTR_GROUP) && !rc; index++)
    {
        cnpl_group_cfg_ptr = &(cntr_group_cfg[cntr_group].cnpl_group_cfg[index]);
        if (!cnpl_group_cfg_ptr->valid)
            continue;

        rc = drv_cnpl_counter_clr(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, cnpl_group_cfg_ptr->group_id, cntr_id);
    }
    return rc;
}

bdmf_error_t drv_cntr_counter_read(uint8_t cntr_group, uint32_t cntr_id, uint64_t *cntr_arr)
{
    int rc = BDMF_ERR_OK;
    uint8_t index, i = 0;
    uint64_t temp_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ];
    cnpl_group_cfg_t *cnpl_group_cfg_ptr;

#if !defined(DEBUG_PRINTS)
    RDD_BTRACE("cntr_group = %d, cntr_id = %d, cntr_arr = %px\n", cntr_group, cntr_id, cntr_arr);
#endif

    if (cntr_id > cntr_group_cfg[cntr_group].cntr_number)
        return BDMF_ERR_PARM;
#if  defined(BCM_PON_XRDP)
    if (cntr_group_cfg[cntr_group].hw_type == cntr_natc)
    {
        uint64_t bytes = 0;
        uint64_t packet = 0;

        rc = drv_natc_counters_get_counter_values(cntr_group, cntr_id, &packet, &bytes);
        if (!rc)
        {
            cntr_arr[0] = packet;
            cntr_arr[1] = bytes;
        }
        return rc;
    }
#endif

    /* clear counter for each of the CNPL groups*/
    for (index = 0; (index < MAX_CNPL_GROUPS_PER_CNTR_GROUP) && !rc; index++)
    {
        cnpl_group_cfg_ptr = &(cntr_group_cfg[cntr_group].cnpl_group_cfg[index]);
        if (!cnpl_group_cfg_ptr->valid)
            continue;

        rc = drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, temp_cntr_arr, cnpl_group_cfg_ptr->group_id, cntr_id, 1);

        if (cnpl_group_cfg_ptr->cntr_size <= 1)
        {
            cntr_arr[i++] = temp_cntr_arr[0];
            cntr_arr[i++] = temp_cntr_arr[1];
        }
        if ((cnpl_group_cfg_ptr->cntr_size == 2) || (cnpl_group_cfg_ptr->cntr_size == 3))
        {
            cntr_arr[i++] = temp_cntr_arr[0];
            if ((cnpl_group_cfg_ptr->cntr_type) || (cnpl_group_cfg_ptr->cntr_size == 3))
                cntr_arr[i++] = temp_cntr_arr[1];
        }
    }
    return rc;
}

bdmf_error_t drv_cntr_various_counter_get(uint32_t cntr_id, uint16_t *cntr)
{
    int rc;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

    /*RDD_BTRACE("cntr_id = %d\n", cntr_id);*/

    rc = drv_cntr_counter_read(CNTR_GROUP_VARIOUS, cntr_id, cntr_arr);

    if (rc)
        return rc;

    *cntr = (uint16_t)cntr_arr[0];

    return 0;
}

bdmf_boolean drv_cntr_get_cntr_non_accumulative(void)
{
    return is_cntr_not_accumulative;
}

void drv_cntr_set_cntr_non_accumulative(bdmf_boolean cntr_not_accumulative_value)
{
    is_cntr_not_accumulative = cntr_not_accumulative_value;
}


#if defined(BUFMNG_HW_RUNNER_SUPPORT) 

bdmf_error_t drv_bufmng_init(void)
{
    int rc = BDMF_ERR_OK;
    int idx;
#if !((CHIP_VER < RDP_GEN_62) || defined(BCM6888_B0))
    bufmng_counters_cfg_stat_hi_wmrk_cfg counters_cfg_stat_hi_wmrk_cfg = {};
#endif

    for (idx = 0; idx < CNPL_MAX_BUFMNG_INDEX; idx++)
    {
        rc = ag_drv_cnpl_buf_mng_counters_cfg_stat_cntr_init_set(idx, 0);
        /* high priority threshold unused */
        ag_drv_cnpl_cnpl_stat_hipri_thr_set(idx, SUPPORTED_NUM_OF_FPM_TOKENS-1);
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(idx, 0);
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_rsrv_thr_set(idx, 0);
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(idx, BUFMNG_NULL_BUFF);
    }

    if (BUF_MNG_DEBUG_CNTR < CNPL_MAX_BUFMNG_INDEX)
    {
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_DEBUG_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_DEBUG_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    }

/* Building Buffer management tree
   WLAN_X -> WLAN -> TOTAL_BUDGET
   WLAN_HIGH_X -> WLAN -> TOTAL_BUDGET
   WLAN_RX_X -> WLAN -> TOTAL_BUDGET
*/
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_0_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_HIGH_0_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_RX_0_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_1_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_HIGH_1_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_RX_1_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_2_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_HIGH_2_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_RX_2_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_3_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_HIGH_3_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_RX_3_CNTR, BUF_MNG_WLAN_TOTAL_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WLAN_TOTAL_CNTR, BUF_MNG_TOTAL_BUDGET_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_CPU_RX_CNTR, BUF_MNG_TOTAL_BUDGET_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_CPU_RX_HIGH_CNTR, BUF_MNG_TOTAL_BUDGET_CNTR);

    /*initial values */
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_TOTAL_BUDGET_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_0_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_HIGH_0_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_RX_0_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_1_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_HIGH_1_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_RX_1_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_2_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_HIGH_2_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_RX_2_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_3_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_HIGH_3_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_RX_3_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WLAN_TOTAL_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_CPU_RX_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_CPU_RX_HIGH_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    /* For root node rsrv == max_thr */
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_TOTAL_BUDGET_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WLAN_TOTAL_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WLAN_RX_0_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WLAN_RX_1_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WLAN_RX_2_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WLAN_RX_3_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

#if defined(BUFMNG_HW_QM_SUPPORT)
/* Building Buffer management tree
   US_TOTAL_CNTR -> TOTAL_BUDGET
   BE_GROUP1_CNTR -> WIRED_GROUP_CNTR -> TOTAL_BUDGET
   BE_GROUP2_CNTR -> WIRED_GROUP_CNTR -> TOTAL_BUDGET
*/
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_BE1_GROUP_CNTR, BUF_MNG_WIRED_GROUP_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_BE2_GROUP_CNTR, BUF_MNG_WIRED_GROUP_CNTR);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_order_set(BUF_MNG_WIRED_GROUP_CNTR, BUF_MNG_TOTAL_BUDGET_CNTR);

    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_BE1_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_BE2_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_WIRED_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_BE1_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_BE2_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : sim_ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_WIRED_GROUP_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);

    /* All pass counter */
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_set(BUF_MNG_ALL_PASS_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
    rc = rc ? rc : ag_drv_cnpl_cnpl_stat_rsrv_thr_set(BUF_MNG_ALL_PASS_CNTR, SUPPORTED_NUM_OF_FPM_TOKENS-1);
#endif

#if (CHIP_VER < RDP_GEN_62)
    rc = rc ? rc : ag_drv_cnpl_buf_mng_counters_cfg_stat_hi_wmrk_cfg_set(BUF_MNG_WLAN_0_CNTR, BUF_MNG_WLAN_1_CNTR, BUF_MNG_WLAN_2_CNTR);
#elif defined(BCM6888_B0)
    rc = rc ? rc : ag_drv_cnpl_buf_mng_counters_cfg_stat_hi_wmrk_cfg_set(BUF_MNG_WLAN_TOTAL_CNTR, BUF_MNG_WIRED_GROUP_CNTR, BUF_MNG_CPU_RX_CNTR);
#else
    counters_cfg_stat_hi_wmrk_cfg.ctr0 = BUF_MNG_WLAN_TOTAL_CNTR;
    counters_cfg_stat_hi_wmrk_cfg.ctr1 = BUF_MNG_WIRED_GROUP_CNTR;
    counters_cfg_stat_hi_wmrk_cfg.ctr2 = BUF_MNG_CPU_RX_CNTR;
    rc = rc ? rc : ag_drv_bufmng_counters_cfg_stat_hi_wmrk_cfg_set(&counters_cfg_stat_hi_wmrk_cfg);
#endif


#if (CHIP_VER > RDP_GEN_61) && defined(POOLNUM_ENHANCEMENT)
    {
        uint8_t pool_token_num[4];

        pool_token_num[0] = p_dpi_cfg->fpm_pool_size_tokens_set & 0xff;
        pool_token_num[1] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 8) & 0xff;
        pool_token_num[2] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 16) & 0xff;
        pool_token_num[3] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 24) & 0xff;

        ag_drv_bufmng_counters_cfg_stat_pools_size_set(pool_token_num[0], pool_token_num[1], pool_token_num[2], pool_token_num[3]);
    }
#endif


    if (rc)
        BDMF_TRACE_RET(rc, "error couldn't set buf_mng counters");
    return rc;
}


static uint8_t bufmng_cnt_cfg_change_ok(uint32_t cnt_id, uint32_t new_val, uint8_t thr_type)
{
    uint32_t cnt_val, old_thr_val;
    int rc = 0;

    /* Not bulletproof, but should work */
    rc = ag_drv_cnpl_cnpl_stat_ctrs_val_get(cnt_id, &cnt_val);

    if (thr_type == 0)
    {
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_rsrv_thr_get(cnt_id, &old_thr_val);
    }
    else
    {
        rc = rc ? rc : ag_drv_cnpl_cnpl_stat_max_thr_get(cnt_id, &old_thr_val);
    }

    if (rc)
        return 0;

    if ((cnt_val == 0) || (new_val == old_thr_val) || ((cnt_val < old_thr_val) && (cnt_val < new_val)))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

bdmf_error_t bufmng_rsrv_thr_update(uint16_t ctr_idx, uint32_t thr)
{
    int rc = BDMF_ERR_OK;

    if (!bufmng_cnt_cfg_change_ok(ctr_idx, thr, 0))
    {
        BDMF_TRACE_INFO("Unable to update rsv_thr: %d for bufmng ctr: %d\n", thr, ctr_idx);
    }
    else
    {
        rc = ag_drv_cnpl_cnpl_stat_rsrv_thr_set(ctr_idx, thr);
    }

    return rc;
}

bdmf_error_t bufmng_max_thr_update(uint16_t ctr_idx, uint32_t thr)
{
    int rc = BDMF_ERR_OK;

    if (!bufmng_cnt_cfg_change_ok(ctr_idx, thr, 1))
    {
        BDMF_TRACE_INFO("Unable to update max_thr: %d for bufmng ctr: %d\n", thr, ctr_idx);
    }
    else
    {
        rc = ag_drv_cnpl_cnpl_stat_max_thr_set(ctr_idx, thr);
    }

    return rc;
}


#endif
