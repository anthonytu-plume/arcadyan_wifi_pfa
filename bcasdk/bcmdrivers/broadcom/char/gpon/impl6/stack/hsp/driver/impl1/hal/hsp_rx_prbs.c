/*
* <:copyright-BRCM:2025:proprietary:gpon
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
* :>
*/

#include "hsp_common.h"
#include "hsp_rx_prbs.h"

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_set(const hsp_rx_prbs_cfg *cfg)
{
    uint32_t reg_cfg=0;

#ifdef VALIDATE_PARMS
    if(!cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cfg->en >= _1BITS_MAX_VAL_) ||
       (cfg->bit_swap_en >= _1BITS_MAX_VAL_) ||
       (cfg->bit_inv_en >= _1BITS_MAX_VAL_) ||
       (cfg->stuck_at_failed >= _1BITS_MAX_VAL_) ||
       (cfg->lock_interval_en >= _1BITS_MAX_VAL_) ||
       (cfg->poly >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, EN, reg_cfg, cfg->en);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, BIT_SWAP_EN, reg_cfg, cfg->bit_swap_en);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, BIT_INV_EN, reg_cfg, cfg->bit_inv_en);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, STUCK_AT_FAILED, reg_cfg, cfg->stuck_at_failed);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, LOCK_INTERVAL_EN, reg_cfg, cfg->lock_interval_en);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_PRBS, CFG, POLY, reg_cfg, cfg->poly);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG, reg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_get(hsp_rx_prbs_cfg *cfg)
{
    uint32_t reg_cfg;

#ifdef VALIDATE_PARMS
    if(!cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG, reg_cfg);

    cfg->en = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, EN, reg_cfg);
    cfg->bit_swap_en = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, BIT_SWAP_EN, reg_cfg);
    cfg->bit_inv_en = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, BIT_INV_EN, reg_cfg);
    cfg->stuck_at_failed = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, STUCK_AT_FAILED, reg_cfg);
    cfg->lock_interval_en = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, LOCK_INTERVAL_EN, reg_cfg);
    cfg->poly = RU_FIELD_GET(0, HSP_RX_PRBS, CFG, POLY, reg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_search_set(const hsp_rx_prbs_cfg_search *search)
{
    uint32_t reg_cfg_search=0;

#ifdef VALIDATE_PARMS
    if(!search)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((search->num_words_to_chk >= _10BITS_MAX_VAL_) ||
       (search->num_tries >= _10BITS_MAX_VAL_) ||
       (search->max_errors >= _12BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg_search = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_SEARCH, NUM_WORDS_TO_CHK, reg_cfg_search, search->num_words_to_chk);
    reg_cfg_search = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_SEARCH, NUM_TRIES, reg_cfg_search, search->num_tries);
    reg_cfg_search = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_SEARCH, MAX_ERRORS, reg_cfg_search, search->max_errors);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG_SEARCH, reg_cfg_search);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_search_get(hsp_rx_prbs_cfg_search *search)
{
    uint32_t reg_cfg_search;

#ifdef VALIDATE_PARMS
    if(!search)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG_SEARCH, reg_cfg_search);

    search->num_words_to_chk = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_SEARCH, NUM_WORDS_TO_CHK, reg_cfg_search);
    search->num_tries = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_SEARCH, NUM_TRIES, reg_cfg_search);
    search->max_errors = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_SEARCH, MAX_ERRORS, reg_cfg_search);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_0_set(uint32_t interval)
{
    uint32_t reg_cfg_lock_interval_0=0;

    reg_cfg_lock_interval_0 = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_0, INTERVAL, reg_cfg_lock_interval_0, interval);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_0, reg_cfg_lock_interval_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_0_get(uint32_t *interval)
{
    uint32_t reg_cfg_lock_interval_0;

#ifdef VALIDATE_PARMS
    if(!interval)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_0, reg_cfg_lock_interval_0);

    *interval = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_0, INTERVAL, reg_cfg_lock_interval_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_1_set(uint8_t interval)
{
    uint32_t reg_cfg_lock_interval_1=0;

    reg_cfg_lock_interval_1 = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_1, INTERVAL, reg_cfg_lock_interval_1, interval);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_1, reg_cfg_lock_interval_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_1_get(uint8_t *interval)
{
    uint32_t reg_cfg_lock_interval_1;

#ifdef VALIDATE_PARMS
    if(!interval)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_1, reg_cfg_lock_interval_1);

    *interval = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_LOCK_INTERVAL_1, INTERVAL, reg_cfg_lock_interval_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_0_set(uint32_t max_errors)
{
    uint32_t reg_cfg_lock_exit_max_errors_0=0;

    reg_cfg_lock_exit_max_errors_0 = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_0, MAX_ERRORS, reg_cfg_lock_exit_max_errors_0, max_errors);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_0, reg_cfg_lock_exit_max_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_0_get(uint32_t *max_errors)
{
    uint32_t reg_cfg_lock_exit_max_errors_0;

#ifdef VALIDATE_PARMS
    if(!max_errors)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_0, reg_cfg_lock_exit_max_errors_0);

    *max_errors = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_0, MAX_ERRORS, reg_cfg_lock_exit_max_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_1_set(uint16_t max_errors)
{
    uint32_t reg_cfg_lock_exit_max_errors_1=0;

#ifdef VALIDATE_PARMS
    if((max_errors >= _12BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg_lock_exit_max_errors_1 = RU_FIELD_SET(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_1, MAX_ERRORS, reg_cfg_lock_exit_max_errors_1, max_errors);

    RU_REG_WRITE(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_1, reg_cfg_lock_exit_max_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_1_get(uint16_t *max_errors)
{
    uint32_t reg_cfg_lock_exit_max_errors_1;

#ifdef VALIDATE_PARMS
    if(!max_errors)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_1, reg_cfg_lock_exit_max_errors_1);

    *max_errors = RU_FIELD_GET(0, HSP_RX_PRBS, CFG_LOCK_EXIT_MAX_ERRORS_1, MAX_ERRORS, reg_cfg_lock_exit_max_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_error_acc_get(uint32_t *acc)
{
    uint32_t reg_error_acc;

#ifdef VALIDATE_PARMS
    if(!acc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, ERROR_ACC, reg_error_acc);

    *acc = RU_FIELD_GET(0, HSP_RX_PRBS, ERROR_ACC, ACC, reg_error_acc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_error_acc_lock_exit_get(uint32_t *acc)
{
    uint32_t reg_error_acc_lock_exit;

#ifdef VALIDATE_PARMS
    if(!acc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, ERROR_ACC_LOCK_EXIT, reg_error_acc_lock_exit);

    *acc = RU_FIELD_GET(0, HSP_RX_PRBS, ERROR_ACC_LOCK_EXIT, ACC, reg_error_acc_lock_exit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_num_words_lock_exit_get(uint32_t *val)
{
    uint32_t reg_num_words_lock_exit;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, NUM_WORDS_LOCK_EXIT, reg_num_words_lock_exit);

    *val = RU_FIELD_GET(0, HSP_RX_PRBS, NUM_WORDS_LOCK_EXIT, VAL, reg_num_words_lock_exit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_status_get(hsp_rx_prbs_status *status)
{
    uint32_t reg_status;

#ifdef VALIDATE_PARMS
    if(!status)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, STATUS, reg_status);

    status->state = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, STATE, reg_status);
    status->load_seed_failed = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, LOAD_SEED_FAILED, reg_status);
    status->failed_to_achieve_lock = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, FAILED_TO_ACHIEVE_LOCK, reg_status);
    status->enters_lock_state = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, ENTERS_LOCK_STATE, reg_status);
    status->exit_lock_state = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, EXIT_LOCK_STATE, reg_status);
    status->at_least_one_error_comp_seq = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, AT_LEAST_ONE_ERROR_COMP_SEQ, reg_status);
    status->at_least_one_error_locked = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, AT_LEAST_ONE_ERROR_LOCKED, reg_status);
    status->error_acc_sat_comp_seq = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, ERROR_ACC_SAT_COMP_SEQ, reg_status);
    status->error_acc_sat_locked = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, ERROR_ACC_SAT_LOCKED, reg_status);
    status->error_acc_sat_failed = RU_FIELD_GET(0, HSP_RX_PRBS, STATUS, ERROR_ACC_SAT_FAILED, reg_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cmd_set(const hsp_rx_prbs_cmd *cmd)
{
    uint32_t reg_cmd=0;

#ifdef VALIDATE_PARMS
    if(!cmd)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cmd->clr >= _1BITS_MAX_VAL_) ||
       (cmd->man_ber_cap >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cmd = RU_FIELD_SET(0, HSP_RX_PRBS, CMD, CLR, reg_cmd, cmd->clr);
    reg_cmd = RU_FIELD_SET(0, HSP_RX_PRBS, CMD, MAN_BER_CAP, reg_cmd, cmd->man_ber_cap);

    RU_REG_WRITE(0, HSP_RX_PRBS, CMD, reg_cmd);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_prbs_cmd_get(hsp_rx_prbs_cmd *cmd)
{
    uint32_t reg_cmd;

#ifdef VALIDATE_PARMS
    if(!cmd)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PRBS, CMD, reg_cmd);

    cmd->clr = RU_FIELD_GET(0, HSP_RX_PRBS, CMD, CLR, reg_cmd);
    cmd->man_ber_cap = RU_FIELD_GET(0, HSP_RX_PRBS, CMD, MAN_BER_CAP, reg_cmd);

    return BDMF_ERR_OK;
}
