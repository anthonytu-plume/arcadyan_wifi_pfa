/*
* <:copyright-BRCM:2018:proprietary:gpon
* 
*    Copyright (c) 2018 Broadcom 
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
#ifndef __PON_PWM_API_H
#define __PON_PWM_API_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "pon_sm_common.h"

typedef enum
{
    PON_PWM_ERR_OK,
    PON_PWM_ERR_SERVICE_DISABLED,
    PON_PWM_ERR_CFG_INVALID_STATE,
    PON_PWM_ERR_PARAM_NOT_SET,
    PON_PWM_ERR_PARAM_INVALID_VAL,
    PON_PWM_ERR_CB_INVALID_VAL,
    PON_PWM_ERR_PLOAM_TX,
    PON_PWM_ERR_LINK_CTRL,
    PON_PWM_ERR_PON_STACK,
    PON_PWM_ERR_INVALID_EVENT,
    PON_PWM_ERR_SHELL,
    PON_PWM_ERR_INTERNAL,
    PON_PWM_ERR_PON_PWR_SAVE_MODE
}
PON_PWM_ERR;

typedef enum
{
    PON_PWM_INFO_MSG_SA_ON,
    PON_PWM_INFO_MSG_SA_OFF,

    PON_PWM_INFO_MSG_FWI,
    PON_PWM_INFO_MSG_LWI,

    PON_PWM_INFO_MSG_ACTIVE,
    PON_PWM_INFO_MSG_INACTIVE,

    PON_PWM_INFO_MSG_MODE_AWAKE,
    PON_PWM_INFO_MSG_MODE_DOZE,
    PON_PWM_INFO_MSG_MODE_SLEEP
}
PON_PWM_INFO_MSGS;

typedef enum 
{
    PON_PWM_SM_MODE_FULL,
    PON_PWM_SM_MODE_WSLEEP,
} 
PON_PWM_SM_MODE;

typedef struct
{
    int (*pwm_lcdg_lof_oper)(bool enable);
    int (*pwm_send_sr_ploam)(uint8_t sr_type);
    int (*pwm_rx_traffic_oper)(bool enable);
}
PON_PWM_CBS;

typedef struct 
{
    uint8_t mode_cap;
    uint8_t mode_conf;
    uint16_t itransinit;
    uint16_t itxinit;
    uint32_t ilowpower;
    uint32_t irxoff;
    uint32_t iaware;
    uint16_t ihold;
    uint32_t ilowpower_doze;
    uint32_t ilowpower_wsleep;
}
PON_PWM_PARAMS;

typedef void (*ws_mon_set_start_data_fp)(const BCM_Ploam_Pwm_States mon_state, const uint64_t ts_us);
typedef struct 
{
    spinlock_t lock;
    uint64_t t0_lowpower;
    uint64_t t0_total;
    uint64_t doze_time;
    uint64_t cs_time;
    uint64_t ws_time;
    ws_mon_set_start_data_fp ws_mon_set_start_data_cb;
}PON_PWM_STATS;


/* APIs */
PON_PWM_ERR api_pwm_init(const PON_PWM_CBS* const xi_cbs);
PON_PWM_ERR api_pwm_free (void);
PON_PWM_ERR api_pwm_print_status(void);
PON_PWM_ERR api_pwm_read_state(char * state_str, unsigned str_len, bool *is_ppsm);
PON_PWM_ERR api_pwm_read_stack(char *stack_mode, unsigned size);
PON_PWM_ERR api_pwm_params_set(PON_PWM_PARAMS *params);
PON_PWM_ERR api_pwm_params_get(PON_PWM_PARAMS *params);
PON_PWM_ERR api_pwm_stats_init(void);
PON_PWM_ERR api_pwm_stats_get(BCM_Ploam_PowerManagementStats *stats);
PON_PWM_ERR api_pwm_state_get(BCM_Ploam_Pwm_States *bpp_state);
PON_PWM_ERR api_pwm_pon_state_change(LINK_OPERATION_STATES_DTE old_state, LINK_OPERATION_STATES_DTE new_state);
PON_PWM_ERR api_pwm_set_sm_wsleep_mode(void);
void        api_pwm_set_sm_stack_mode(PON_MAC_MODE stack_mode);
PON_PWM_ERR api_pwm_handle_sa_on (void);
PON_PWM_ERR api_pwm_handle_sfp_rx_enable(bool enable);
PON_PWM_ERR api_pwm_handle_sfp_tx_enable(bool enable);
PON_PWM_ERR api_pwm_handle_sa_off (void);
PON_PWM_ERR api_pwm_handle_fwi(bool fwi);
PON_PWM_ERR api_pwm_handle_lwi(void);
PON_PWM_ERR api_pwm_handle_lsi(void);
PON_PWM_ERR api_pwm_handle_ldi(void);
PON_PWM_ERR api_pwm_handle_lpi(void);
void        api_pwm_set_tx_mon_data(bdmf_timer_t *timer_id, uint32_t *sampling_interval_usec, ws_mon_set_start_data_fp ws_mon_set_start_data_cb);
bdmf_error_t api_pwm_ws_mon_start(void);
bdmf_error_t api_pwm_ws_mon_abort(void);

/* Shell */
void pon_pwm_initialize_shell(bdmfmon_handle_t driver_dir);
void pon_pwm_exit_shell(void);
uint64_t get_wan_time_stamp_us(void);

#ifdef __cplusplus
}
#endif


#endif/* __PON_PWM_API_H */
