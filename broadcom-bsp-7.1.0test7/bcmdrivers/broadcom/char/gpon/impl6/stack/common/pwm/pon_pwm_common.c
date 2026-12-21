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
 
/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
/* general */
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/string.h>
#include <linux/spinlock.h>
#include <linux/kthread.h>
#include <linux/wait.h>
#include <linux/interrupt.h>
#include <bcm_ext_timer.h>
#include <bdmf_dev.h>
/* driver */
#include "pon_sm_common.h"
#include "pon_pwm_common.h"
#if defined(USE_LOGGER)
#include "gpon_logger.h"
#endif
#include <board.h>
#include <wan_drv.h>

#include "pon_pwm_ws_mon.h"

#define TRX_OFF BDMF_FALSE
#define TRX_ON  BDMF_TRUE

static PON_PWM_DATA pwm_data;


typedef enum
{
    PWM_OP_RX,
    PWM_OP_TX
} pwm_i2c_op_type_t;


uint8_t* states_str[] = {"Standby", "Active-Held", "Active-Free", "Aware", "Low-Power"};
uint8_t* events_str[] = {"None", "FWI", "SA_OFF", "SA_ON", "LWI", "PON_ACTIVE", "LSI", "LDI", "LPI", "TLOWPOWER", "TAWARE", "THOLD", "TTRANS_TTX_INIT"};
uint8_t* lowpower_str[] = {"None", "Doze", "Sleep", "Invalid", "WSleep"};

/************* F O R W A R D  D E C L A R A T I O N S *************/
static int f_pwm_i2c_thread_func(__attribute__ ((unused)) void *data);
static void f_pwm_trx_oper(pwm_i2c_op_type_t op_type, bool enable);
static void f_pwm_tx_ctrl_execute(bool enable);
static void tx_sfp_ctrl_launcher(int enable);
static void tx_mac_ctrl_act_launcher(int enable);

/**************** I N L I N E  F U N C T I O N S ******************/
/**
 * @brief Get the tlowpower length in respect to low_power mode
 * @return uint32_t
 */
static inline uint32_t get_tlowpower_length(void)
{
    uint32_t tlowpoer_length = 0;

    switch (pwm_data.low_power_mode)
    {
        case PON_PWM_LOW_POWER_MODE_BIT_DOZE:
            tlowpoer_length = pwm_data.tmrs.tlowpower_doze_length;
            break;
        case PON_PWM_LOW_POWER_MODE_BIT_SLEEP:
            tlowpoer_length = pwm_data.tmrs.tlowpower_sleep_length;
            break;
        case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
            tlowpoer_length = pwm_data.tmrs.tlowpower_wsleep_length;
            break;
        default:
            break;
    }

    return tlowpoer_length;
}
/**
 * @brief Get the ttxinit length in respect to low_power mode
 * @return uint32_t 
 */
static inline uint32_t get_ttxinit_length(void)
{
    uint32_t ttxinit_length = 0;

    switch (pwm_data.low_power_mode)
    {
        case PON_PWM_LOW_POWER_MODE_BIT_DOZE:
            ttxinit_length = pwm_data.tmrs.ttxinit_length;
            break;
        case PON_PWM_LOW_POWER_MODE_BIT_SLEEP:
            ttxinit_length = pwm_data.tmrs.ttransinit_length;
            break;
        case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
            ttxinit_length = pwm_data.tmrs.ttransinit_length;
            break;
        default:
            break;
    }

    return ttxinit_length;
}
/**************************************/
/* API Functions                      */
/**************************************/
/**
 * @brief 
 * @param params 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_params_set(PON_PWM_PARAMS *params)
{
    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_ACTIVE_HELD != pwm_data.state)
    {
        __logError("PWM configuration allowed on active_held state only");
        spin_unlock_bh(&pwm_data.lock);
        return -PON_PWM_ERR_CFG_INVALID_STATE;
    }

    /* OLT mode configuration should be a partial (or full) set of ONU supported mode capabilities */
    if (params->mode_conf != (params->mode_conf & params->mode_cap))
    {
        __logError("Configuration OLT power management capabilities (0x%02X) are not" \
                   " supported by ONU power management capabilities (0x%02X)",
                    params->mode_conf, params->mode_cap);
        spin_unlock_bh(&pwm_data.lock);
        return -PON_PWM_ERR_PARAM_INVALID_VAL;
    }

    memcpy(&pwm_data.params, params, sizeof(PON_PWM_PARAMS));
    spin_unlock_bh(&pwm_data.lock);

    f_pwm_calc_tmrs();

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param params 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_params_get(PON_PWM_PARAMS *params)
{
    memcpy(params, &pwm_data.params, sizeof(PON_PWM_PARAMS));

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_stats_init(void)
{
    spin_lock_bh(&pwm_data.stats.lock);
    pwm_data.stats.doze_time = 0;
    pwm_data.stats.cs_time = 0;
    pwm_data.stats.ws_time = 0;
    pwm_data.stats.t0_total = get_wan_time_stamp_us();
    pwm_data.stats.t0_lowpower = (0 != pwm_data.stats.t0_lowpower) ? get_wan_time_stamp_us() : 0;
    spin_unlock_bh(&pwm_data.stats.lock);
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param stats 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_stats_get(BCM_Ploam_PowerManagementStats *stats)
{
    spin_lock_bh(&pwm_data.stats.lock);

    stats->total_time = ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_total);
    stats->doze_time = pwm_data.stats.doze_time;
    /* XGS & later PWM protocols define LSI mode as LPI mode is  defined in ITU-T G.984.3, Annex E, 
    hence the respective sleep time for non GPON specs is Watchful and not Cyclic sleep, 
    therefore we just switch between counters in GET command */
    if(GPON_MODE == pwm_data.stack_mode) 
    {
        stats->cs_time = pwm_data.stats.cs_time;
        stats->ws_time = pwm_data.stats.ws_time;
    }
    else
    {
        stats->cs_time = pwm_data.stats.ws_time;
        stats->ws_time = pwm_data.stats.cs_time;
    }
    /**
     * To preserve t0_lowpower on one hand and to provide real time stats on the other hand update user stats 
     * struct field only global stats will be updated at the end of a sleep sojourn
    */
    if (pwm_data.stats.t0_lowpower)
    {
        switch(pwm_data.low_power_mode)
        {
            case PON_PWM_LOW_POWER_MODE_BIT_DOZE  :
                 stats->doze_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
                break;
            case PON_PWM_LOW_POWER_MODE_BIT_SLEEP :
                if (GPON_MODE == pwm_data.stack_mode)
                {
                    stats->cs_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
                }
                else
                {
                    stats->ws_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
                }
                break;
            case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
                if (GPON_MODE == pwm_data.stack_mode)
                {
                    stats->ws_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
                }
                else
                {
                    stats->cs_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
                }
                break;
            default:
                break;
        }
    }

    spin_unlock_bh(&pwm_data.stats.lock);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param pwm_state 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_state_get(BCM_Ploam_Pwm_States *pwm_state)
{
    spin_lock_bh(&pwm_data.lock);
   *pwm_state = pwm_data.state;
    spin_unlock_bh(&pwm_data.lock);
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param xi_cbs 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_init(const PON_PWM_CBS* const xi_cbs)
{
    memset((void*)&pwm_data, 0, sizeof(PON_PWM_DATA));
    spin_lock_init(&pwm_data.lock);

    pwm_data.state = PON_PWM_STATE_STANDBY; 
    pwm_data.low_power_exit_event = PON_PWM_EVENT_NONE;
    pwm_data.active_free_conditions = PON_PWM_NONE;
    pwm_data.params.mode_cap = PON_PWM_LOW_POWER_MODE_CAP;
    pwm_data.params.itransinit = PON_PWM_TRANSINIT_DEFAULT;
    pwm_data.params.itxinit = PON_PWM_TXINIT_DEFAULT;
    pwm_data.sm_mode = PON_PWM_SM_MODE_FULL;
    pwm_data.stack_mode = GPON_MODE;

    bdmf_timer_init(&pwm_data.tmrs.thold_tmr, f_pwm_handle_thold, 0);
    bdmf_timer_init(&pwm_data.tmrs.ttrans_ttx_init_tmr, f_pwm_handle_ttrans_ttx_init, 0);
    bdmf_timer_init(&pwm_data.tmrs.tlowpower_tmr, f_pwm_handle_tlowpower, 0);
    bdmf_timer_init(&pwm_data.tmrs.taware_tmr, f_pwm_handle_taware, 0);
    bdmf_timer_init(&pwm_data.tmrs.trxoff_tmr, f_pwm_handle_trxoff, 0);

    if ((NULL == xi_cbs->pwm_lcdg_lof_oper) || (NULL == xi_cbs->pwm_send_sr_ploam) || (NULL == xi_cbs->pwm_rx_traffic_oper))
    {
        __logError("INIT Failure: Mandatory callbacks were not regeistered");
        return -PON_PWM_ERR_CB_INVALID_VAL;
    }

    memcpy((void*) &(pwm_data.cbs), (void*) xi_cbs, sizeof(PON_PWM_CBS));
    __logNotice("api_pwm_init Done");

    spin_lock_init(&pwm_data.stats.lock);
    pwm_data.stats.t0_total = get_wan_time_stamp_us();

    /* Initialize kernel thread for deferring I2C operations from softirq context */
    spin_lock_init(&pwm_data.trx_opers.lock);
    pwm_data.trx_opers.rx_ctrl.pending = BDMF_FALSE;
    pwm_data.trx_opers.tx_ctrl.pending = BDMF_FALSE;
    init_waitqueue_head(&pwm_data.trx_opers.waitq);
    pwm_data.trx_opers.thread = kthread_create(f_pwm_i2c_thread_func, NULL, "pwm_i2c");
    if (IS_ERR(pwm_data.trx_opers.thread))
    {
        __logError("Failed to create pwm_i2c thread");
        return -PON_PWM_ERR_INTERNAL;
    }
    wake_up_process(pwm_data.trx_opers.thread);

   return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_free()
{
    /* Stop and cleanup I2C thread */
    if (pwm_data.trx_opers.thread)
    {
        kthread_stop(pwm_data.trx_opers.thread);
        pwm_data.trx_opers.thread = NULL;
    }
    
    bdmf_timer_stop(&pwm_data.tmrs.thold_tmr);
    bdmf_timer_stop(&pwm_data.tmrs.ttrans_ttx_init_tmr);
    bdmf_timer_stop(&pwm_data.tmrs.tlowpower_tmr);
    bdmf_timer_stop(&pwm_data.tmrs.taware_tmr);
    bdmf_timer_stop(&pwm_data.tmrs.trxoff_tmr);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_print_status()
{
    __logNotice("");
    __logNotice("PON PWM Status:");
    __logNotice("---------------------------------");
    __logNotice("SM mode:               %s", pwm_data.sm_mode ? "WSLEEP" : "FULL");
    __logNotice("State:                 %s", states_str[pwm_data.state]);
    __logNotice("Lowpower mode:         %s", lowpower_str[pwm_data.low_power_mode]);
    __logNotice("Lowpower exit event:   %s", events_str[pwm_data.low_power_exit_event]);
    __logNotice("ActiveFree conditions: 0x%x  (Bitmap: 1-SA, 2-FWI, 3-THOLD, 4-LWI, 5-PON_ACTIVE)", pwm_data.active_free_conditions);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param state_str 
 * @param str_len 
 * @param is_ppsm 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_read_state(char * state_str, unsigned str_len, bool *is_ppsm)
{
    *is_ppsm = ((PON_PWM_STATE_AWARE == pwm_data.state) || (PON_PWM_STATE_LOW_POWER == pwm_data.state)) ? true : false;
    strscpy(state_str, states_str[pwm_data.state], str_len);
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param stack_mode 
 * @param size
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_read_stack(char *stack_mode, unsigned size)
{
    int i;
    for (i = 0; i < ARRAY_SIZE(pon_types); i++)
    {
        if (pwm_data.stack_mode == pon_types[i].mode)
        {
            strscpy(stack_mode, pon_types[i].name, size);
            break;
        }
    }
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param old_state 
 * @param new_state 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_pon_state_change(LINK_OPERATION_STATES_DTE old_state, LINK_OPERATION_STATES_DTE new_state)
{
    __logInfo("PON state changed from O%d to O%d", old_state+1, new_state+1);

    spin_lock_bh(&pwm_data.lock);
    if (OPERATION_STATE_O5 == new_state)
    {
        if (OPERATION_STATE_O6 != old_state) /* Figure 10-1 (ITU-T G.984.3)  The state diagram of the ONU & XGS PON ONU State diagram (ITU-T G.9807.1) */
        {
            UNSET_INDICATIONS();
            PON_PWM_SET_PON_ACTIVE();
        }
    }
    else if (OPERATION_STATE_O6 != new_state) /* Figure 10-1 (ITU-T G.984.3)  The state diagram of the ONU & XGS PON ONU State diagram (ITU-T G.9807.1) */
    {
        PON_PWM_UNSET_PON_ACTIVE();
        UNSET_INDICATIONS();
    }

    p_operation_pwr_mng_sm(PON_PWM_EVENT_PON_ACTIVE);
    spin_unlock_bh(&pwm_data.lock);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_set_sm_wsleep_mode()
{
    __logNotice("sm_wsleep_mode");

    pwm_data.sm_mode = PON_PWM_SM_MODE_WSLEEP;

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param stack_mode 
 */
void api_pwm_set_sm_stack_mode(PON_MAC_MODE stack_mode)
{
    pwm_data.stack_mode = stack_mode;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_sa_on()
{
    __logInfo("SA On indication");

    spin_lock_bh(&pwm_data.lock);
    p_operation_pwr_mng_sm(PON_PWM_EVENT_SA_ON);
    spin_unlock_bh(&pwm_data.lock);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param enable 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_sfp_rx_enable(bool enable)
{
    f_pwm_rx_oper(enable);
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param enable 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_sfp_tx_enable(bool enable)
{
    f_pwm_tx_oper(enable);
    if (enable)
    {
        udelay(get_ttxinit_length());
        tx_mac_ctrl_wrapper(TRX_ON);
    }
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_sa_off()
{
    __logInfo("SA Off indication");
 
    spin_lock_bh(&pwm_data.lock);   
    p_operation_pwr_mng_sm(PON_PWM_EVENT_SA_OFF);
    spin_unlock_bh(&pwm_data.lock);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @param fwi 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_fwi(bool fwi)
{
    __logInfo("FWI %s indication", fwi ? "On" : "Off");

    spin_lock_bh(&pwm_data.lock);    
    if (fwi)
        PON_PWM_SET_FWI();
    else
        PON_PWM_UNSET_FWI();

    p_operation_pwr_mng_sm(PON_PWM_EVENT_FWI);
    spin_unlock_bh(&pwm_data.lock);
    
    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_lwi(void)
{
    __logInfo("LWI indication");

    spin_lock_bh(&pwm_data.lock);
    p_operation_pwr_mng_sm(PON_PWM_EVENT_LWI);
    spin_unlock_bh(&pwm_data.lock);

    return PON_PWM_ERR_OK;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_lsi(void)
{
    PON_PWM_EVENTS event;
    PON_PWM_ERR rc = PON_PWM_ERR_OK;

    if (PON_PWM_SM_MODE_FULL == pwm_data.sm_mode)
    {
        __logInfo("LSI indication");

        if (!(PON_PWM_IS_SLEEP_ENABLED))
        {
            __logError("Sleep mode is not supported");
           return -PON_PWM_ERR_PARAM_INVALID_VAL;
        }
        

        event = PON_PWM_EVENT_LSI;
    }
    else
    {
        __logInfo("LSI(LPI) indication");
        
        if (!(PON_PWM_IS_WSLEEP_ENABLED))
        {
            __logError("WSleep mode is not supported");
           return -PON_PWM_ERR_PARAM_INVALID_VAL;
        }

        event = PON_PWM_EVENT_LPI;
    }

    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_STANDBY == pwm_data.state || 
        PON_PWM_STATE_ACTIVE_HELD == pwm_data.state)
    {
        rc  = -PON_PWM_ERR_CFG_INVALID_STATE;
    }
    else 
    {
        p_operation_pwr_mng_sm(event);
    }
    spin_unlock_bh(&pwm_data.lock);

    return rc;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_ldi(void)
{
    PON_PWM_ERR rc = PON_PWM_ERR_OK;
    __logInfo("LDI indication");

    if (!(PON_PWM_IS_DOZE_ENABLED))
    {
        __logError("Doze mode is not supported");
       return -PON_PWM_ERR_PARAM_INVALID_VAL;
    }

    if (PON_PWM_SM_MODE_WSLEEP == pwm_data.sm_mode)
    {
        __logError("Invalid event ldi in sm mode wsleep");
       return -PON_PWM_ERR_INVALID_EVENT;
    }

    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_STANDBY == pwm_data.state || 
        PON_PWM_STATE_ACTIVE_HELD == pwm_data.state)
    {
        rc  = -PON_PWM_ERR_CFG_INVALID_STATE;
    }
    else
    {
        p_operation_pwr_mng_sm(PON_PWM_EVENT_LDI);
    }
    spin_unlock_bh(&pwm_data.lock);

    return rc;
}
/**
 * @brief 
 * @return PON_PWM_ERR 
 */
PON_PWM_ERR api_pwm_handle_lpi(void)
{
    PON_PWM_ERR rc = PON_PWM_ERR_OK;
    __logInfo("LPI indication");


    if (!(PON_PWM_IS_WSLEEP_ENABLED))
    {
        __logError("WSleep mode is not supported");
       return -PON_PWM_ERR_PARAM_INVALID_VAL;
    }

    if (PON_PWM_SM_MODE_WSLEEP == pwm_data.sm_mode)
    {
        __logError("Invalid event lpi in sm mode wsleep");
       return -PON_PWM_ERR_INVALID_EVENT;
    }

    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_STANDBY == pwm_data.state || 
        PON_PWM_STATE_ACTIVE_HELD == pwm_data.state)
    {
        rc  = -PON_PWM_ERR_CFG_INVALID_STATE;
    }
    else
    { 
        p_operation_pwr_mng_sm(PON_PWM_EVENT_LPI);
    }
    spin_unlock_bh(&pwm_data.lock);

    return rc;
}
/**
 * @brief Sets sleep monitor timer in thread safe manner
 * @param timer_id 
 * @param sampling_interval_usec 
 * @param ws_mon_set_start_data_cb 
 */
void api_pwm_set_tx_mon_data(bdmf_timer_t *timer_id, uint32_t *sampling_interval_usec, ws_mon_set_start_data_fp ws_mon_set_start_data_cb)
{
    spin_lock_bh(&pwm_data.lock);
    pwm_data.tmrs.tx_ws_mon_timer_id = timer_id;
    pwm_data.tmrs.ws_mon_sampling_length = sampling_interval_usec;
    pwm_data.stats.ws_mon_set_start_data_cb = ws_mon_set_start_data_cb;
    spin_unlock_bh(&pwm_data.lock);
}
/**
 * @brief De/activates sleep monitor in thread safe manner
 * @param start 
 * @param sleep_us 
 * @return bdmf_error_t 
 */
bdmf_error_t api_pwm_ws_mon_start(void)
{
    bdmf_error_t rc;
    spin_lock_bh(&pwm_data.lock);
    rc = ws_mon_set(_MET_START);
    spin_unlock_bh(&pwm_data.lock);
    return rc;
}
/**
 * @brief Runs ws_mon_abort from external context in thread safe manner
 * @return bdmf_error_t 
 */
bdmf_error_t api_pwm_ws_mon_abort(void)
{
    bdmf_error_t rc;
    spin_lock_bh(&pwm_data.lock);
    rc = ws_mon_abort();
    spin_unlock_bh(&pwm_data.lock);
    return rc;
}
/**
 * @brief Get current time stamp in microsend resolution
 * @return uint64_t 
 */
uint64_t get_wan_time_stamp_us(void)
{

    uint16_t ts48_msb;
    uint32_t ts48_lsb; 
    uint64_t timestamp;

    wan_top_tod_ts48_get(&ts48_msb, &ts48_lsb);

    timestamp  = ts48_msb;
    timestamp = timestamp<<32 | ts48_lsb;
    do_div(timestamp, 1000);

    return timestamp;
}
/**************************************/
/* Timer Functions                    */
/**************************************/
/**
 * @brief Timer handler for THOLD (hold time) expiration
 * @param timer Timer that expired
 * @param priv Private data (unused)
 */
static void f_pwm_handle_thold(bdmf_timer_t *timer, unsigned long priv)
{
    __logDebug("THOLD Timer expired");

    spin_lock_bh(&pwm_data.lock);
    PON_PWM_SET_THOLD();
    p_operation_pwr_mng_sm(PON_PWM_EVENT_THOLD);
    spin_unlock_bh(&pwm_data.lock);
}
/**
 * @brief Timer handler for TAWARE (aware time) expiration
 * @param timer Timer that expired
 * @param priv Private data (unused)
 */
static void f_pwm_handle_taware(bdmf_timer_t *timer, unsigned long priv)
{
    __logDebug("TAWARE Timer expired");

    spin_lock_bh(&pwm_data.lock);
    p_operation_pwr_mng_sm(PON_PWM_EVENT_TAWARE);
    spin_unlock_bh(&pwm_data.lock);
}
/**
 * @brief Timer handler for TLOWPOWER (low power time) expiration
 * @param timer Timer that expired
 * @param priv Private data (unused)
 */
static void f_pwm_handle_tlowpower(bdmf_timer_t *timer, unsigned long priv)
{
    __logDebug("TLOWPOWER Timer expired");

    spin_lock_bh(&pwm_data.lock);
    p_operation_pwr_mng_sm(PON_PWM_EVENT_TLOWPOWER);
    spin_unlock_bh(&pwm_data.lock);
}
/**
 * @brief Timer handler for TTRANS_TTX_INIT (transition/tx init time) expiration
 * @param timer Timer that expired
 * @param priv Private data (unused)
 */
static void f_pwm_handle_ttrans_ttx_init(bdmf_timer_t *timer, unsigned long priv)
{
    __logDebug("TTRANS_TTX_INIT Timer expired");

    spin_lock_bh(&pwm_data.lock);
    p_operation_pwr_mng_sm(PON_PWM_EVENT_TTRANS_TTX_INIT);
    spin_unlock_bh(&pwm_data.lock);
}
/**
 * @brief Timer handler for TRXOFF (transceiver off time) expiration
 * @param timer Timer that expired
 * @param priv Private data (unused)
 */
static void f_pwm_handle_trxoff(bdmf_timer_t *timer, unsigned long priv)
{
    __logDebug("TRXOFF Timer expired");

    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_LOW_POWER == pwm_data.state)
    {
        spin_lock_bh(&pwm_data.stats.lock);
        pwm_data.stats.ws_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
        pwm_data.stats.t0_lowpower = 0;
        spin_unlock_bh(&pwm_data.stats.lock);

        f_pwm_rx_oper(TRX_ON);
    }
    spin_unlock_bh(&pwm_data.lock);

    /* wait until serdes warms up */
    udelay(get_ttxinit_length());

    /* FWI or SA_OFF might arrive by interrupt */
    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_LOW_POWER == pwm_data.state)
    {
        pwm_data.cbs.pwm_rx_traffic_oper(TRX_ON);
        pwm_data.cbs.pwm_lcdg_lof_oper(TRX_ON);
    }
    spin_unlock_bh(&pwm_data.lock);
    
    /* sleep for 2 frames */
    udelay(250);

    spin_lock_bh(&pwm_data.lock);
    if (PON_PWM_STATE_LOW_POWER == pwm_data.state)
    {
        spin_lock_bh(&pwm_data.stats.lock);
        pwm_data.stats.t0_lowpower = get_wan_time_stamp_us();
        spin_unlock_bh(&pwm_data.stats.lock);

        pwm_data.cbs.pwm_rx_traffic_oper(TRX_OFF);
        pwm_data.cbs.pwm_lcdg_lof_oper(TRX_OFF);
        f_pwm_rx_oper(TRX_OFF);
        bdmf_timer_start(&pwm_data.tmrs.trxoff_tmr, bdmf_us_to_ticks(pwm_data.tmrs.trxoff_length));
    }
    spin_unlock_bh(&pwm_data.lock);

}
/**
 * @brief Calculate and set all timer lengths based on PWM parameters
 * Converts timer values from 125us units to microseconds and stores them
 */
static void f_pwm_calc_tmrs (void)
{
    pwm_data.tmrs.thold_length            = PON_PWM_TMR_THOLD * 125;
    pwm_data.tmrs.ttransinit_length       = PON_PWM_TMR_TTRANSINIT * 125;
    pwm_data.tmrs.ttxinit_length          = PON_PWM_TMR_TTXINIT * 125;
    pwm_data.tmrs.taware_length           = PON_PWM_TMR_TAWARE * 125;     
    pwm_data.tmrs.trxoff_length           = PON_PWM_TMR_TRXOFF * 125;
    pwm_data.tmrs.tlowpower_wsleep_length = lp_state_sojourn_fix(PON_PWM_TMR_TLOWPOWER_WSLEEP * 125);
    pwm_data.tmrs.tlowpower_doze_length   = PON_PWM_TMR_TLOWPOWER_DOZE * 125;
    pwm_data.tmrs.tlowpower_sleep_length  = PON_PWM_TMR_TLOWPOWER_SLEEP * 125;

    __logInfo("thold(us) = %u, ttransinit(us) = %u, ttxinit(us) = %u, taware(us) = %u, trxoff(us) = %u, tlowpower_wsleep(us) = %u, tlowpower_doze(us) = %u, tlowpower_sleep(us) = %u", 
               pwm_data.tmrs.thold_length, pwm_data.tmrs.ttransinit_length, pwm_data.tmrs.ttxinit_length, pwm_data.tmrs.taware_length,
               pwm_data.tmrs.trxoff_length, pwm_data.tmrs.tlowpower_wsleep_length, pwm_data.tmrs.tlowpower_doze_length, pwm_data.tmrs.tlowpower_sleep_length);
}


/**************************************/
/* SM implementation                  */
/**************************************/

PON_PWM_SM_EVENT_CB pon_pwm_sm_transition[PON_PWM_STATE_NUM][PON_PWM_EVENTS_NUM] = 
{
    //Standby
    {
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_standby_state_pon_active_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
    },

    //ActiveHeld
    {
        p_sm_invalid_transition_event,
        p_sm_active_held_state_fwi_event,
        p_sm_active_held_state_sa_off_event,
        p_sm_active_held_state_sa_on_event,
        p_sm_active_held_state_lwi_event,
        p_sm_active_held_state_pon_active_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_active_held_state_thold_event,
        p_sm_deferred_low_power_state_ttrans_ttx_init_event,
    },

    //ActiveFree State events    
    {
        p_sm_invalid_transition_event,
        p_sm_active_free_state_fwi_event,
        p_sm_active_free_state_sa_off_event,
        p_sm_active_free_state_sa_on_event,
        p_sm_active_free_state_lwi_event,
        p_sm_active_free_state_pon_active_event,
        p_sm_active_free_state_lsi_event,
        p_sm_active_free_state_ldi_event,
        p_sm_active_free_state_lpi_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_deferred_low_power_state_ttrans_ttx_init_event,
    },

    //Aware State events
    {
        p_sm_invalid_transition_event,
        p_sm_aware_state_fwi_event,
        p_sm_aware_state_sa_off_event,
        p_sm_aware_state_sa_on_event,
        p_sm_aware_state_lwi_event,
        p_sm_aware_state_pon_active_event,
        p_sm_aware_state_lsi_event,
        p_sm_aware_state_ldi_event,
        p_sm_aware_state_lpi_event,
        p_sm_invalid_transition_event,
        p_sm_aware_state_taware_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
    },

    //Low power
    {
        p_sm_invalid_transition_event,
        p_sm_low_power_state_fwi_event,
        p_sm_low_power_state_sa_off_event,
        p_sm_low_power_state_sa_on_event,
        p_sm_low_power_state_lwi_event,
        p_sm_low_power_state_pon_active_event,
        p_sm_low_power_state_lsi_event,
        p_sm_low_power_state_ldi_event,
        p_sm_low_power_state_lpi_event,
        p_sm_low_power_state_tlowpower_event,
        p_sm_invalid_transition_event,
        p_sm_invalid_transition_event,
        p_sm_deferred_low_power_state_ttrans_ttx_init_event,
    },
};

PON_PWM_SM_STATE_CB pon_pwm_sm_state_callback[PON_PWM_STATE_NUM] = 
{
    p_sm_state_standby,
    p_sm_state_active_held,
    p_sm_state_active_free,
    p_sm_state_aware,
    p_sm_state_low_power,
};

/**
 * @brief Main power management state machine handler
 * @param xi_event Event to process
 * @return PON_PWM_ERR_OK on success
 */
PON_PWM_ERR p_operation_pwr_mng_sm(PON_PWM_EVENTS xi_event)
{
    PON_PWM_STATE old_state = pwm_data.state;

    __logDebug("State %s: Event %s", states_str[pwm_data.state], events_str[xi_event]);
    
    pon_pwm_sm_transition[pwm_data.state][xi_event]();

    if (old_state != pwm_data.state)
    {
        pon_pwm_sm_state_callback[pwm_data.state]();
        __logDebug("New State %s", states_str[pwm_data.state]);
    }

    return PON_PWM_ERR_OK;
}


/**************************************/
/* standby state callbacks        */
/**************************************/
/**
 * @brief State machine callback for entering standby state
 */
static void p_sm_state_standby()
{
    return;
}
/**
 * @brief Event handler for PON_ACTIVE event in standby state
 * Transitions to ACTIVE_HELD state if PON is active
 */
static void p_sm_standby_state_pon_active_event()
{
    if (PON_PWM_IS_PON_ACTIVE())
        pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
}


/**************************************/
/* active-held state callbacks        */
/**************************************/
/**
 * @brief State machine callback for entering active-held state
 * Starts THOLD timer and initializes watchful sleep monitor
 */
static void p_sm_state_active_held()
{

    /* Each time entering AH must wait thold */
    PON_PWM_UNSET_THOLD();
    __logDebug("Starting thold_tmr");
    /* This is a sink pon pwm state machine state - the place where all possible monitor paths converge */
    ws_mon_init();
    bdmf_timer_start(&pwm_data.tmrs.thold_tmr, bdmf_us_to_ticks(pwm_data.tmrs.thold_length));
}
/**
 * @brief Event handler for FWI event in active-held state
 */
static void p_sm_active_held_state_fwi_event()
{
    return;
}
/**
 * @brief Event handler for SA_OFF event in active-held state
 * Clears the SA (Sleep Acknowledge) indication
 */
static void p_sm_active_held_state_sa_off_event()
{
    PON_PWM_UNSET_SA();
    return;
}
/**
 * @brief Event handler for SA_ON event in active-held state
 * Sets the SA indication and transitions to ACTIVE_FREE if conditions allow
 */
static void p_sm_active_held_state_sa_on_event()
{
    PON_PWM_SET_SA();
    if (PON_PWM_IS_ACTIVE_FREE_ALLOW())
        pwm_data.state = PON_PWM_STATE_ACTIVE_FREE;
}
/**
 * @brief Event handler for LWI event in active-held state
 */
static void p_sm_active_held_state_lwi_event()
{
    return;
}
/**
 * @brief Event handler for PON_ACTIVE event in active-held state
 * Transitions to ACTIVE_FREE if conditions allow, or to STANDBY if PON is not active
 */
static void p_sm_active_held_state_pon_active_event()
{
    if (PON_PWM_IS_ACTIVE_FREE_ALLOW())
        pwm_data.state = PON_PWM_STATE_ACTIVE_FREE;
    else if (!PON_PWM_IS_PON_ACTIVE())
    {
        pwm_data.state = PON_PWM_STATE_STANDBY;
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.thold_tmr);
    }
}
/**
 * @brief Event handler for THOLD event in active-held state
 * Transitions to ACTIVE_FREE if conditions allow
 */
static void p_sm_active_held_state_thold_event()
{
    if (PON_PWM_IS_ACTIVE_FREE_ALLOW())
        pwm_data.state = PON_PWM_STATE_ACTIVE_FREE;
}
/**************************************/
/* active-free state callbacks        */
/**************************************/
/**
 * @brief State machine callback for entering active-free state
 */
static void p_sm_state_active_free()
{
    return;
}
/**
 * @brief Event handler for FWI event in active-free state
 * Transitions to ACTIVE_HELD if FWI is set
 */
static void p_sm_active_free_state_fwi_event()
{
    if (PON_PWM_IS_FWI())
        pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
}
/**
 * @brief Event handler for SA_OFF event in active-free state
 * Clears SA indication and transitions to ACTIVE_HELD
 */
static void p_sm_active_free_state_sa_off_event()
{
    PON_PWM_UNSET_SA();
    pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
}
/**
 * @brief Event handler for SA_ON event in active-free state
 */
static void p_sm_active_free_state_sa_on_event()
{
    return;
}
/**
 * @brief Event handler for LWI event in active-free state
 */
static void p_sm_active_free_state_lwi_event()
{
    return;
}
/**
 * @brief Event handler for PON_ACTIVE event in active-free state
 * Transitions to STANDBY if PON is not active
 */
static void p_sm_active_free_state_pon_active_event()
{
    if (!PON_PWM_IS_PON_ACTIVE())
        pwm_data.state = PON_PWM_STATE_STANDBY;
}
/**
 * @brief Event handler for LSI event in active-free state
 * Sends sleep request PLOAM and transitions to AWARE state with SLEEP mode
 */
static void p_sm_active_free_state_lsi_event()
{
    pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_SLEEP);

    pwm_data.state = PON_PWM_STATE_AWARE;
    pwm_data.low_power_mode = PON_PWM_LOW_POWER_MODE_BIT_SLEEP;
}
/**
 * @brief Event handler for LDI event in active-free state
 * Sends doze request PLOAM and transitions to AWARE state with DOZE mode
 */
static void p_sm_active_free_state_ldi_event()
{
    pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_DOZE);

    pwm_data.state = PON_PWM_STATE_AWARE;
    pwm_data.low_power_mode = PON_PWM_LOW_POWER_MODE_BIT_DOZE;
}
/**
 * @brief Event handler for LPI event in active-free state
 * Sends watchful sleep request PLOAM and transitions to AWARE state with WSLEEP mode
 */
static void p_sm_active_free_state_lpi_event()
{
    pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_WSLEEP);
    
    pwm_data.state = PON_PWM_STATE_AWARE;
    pwm_data.low_power_mode = PON_PWM_LOW_POWER_MODE_BIT_WSLEEP;
}
/**************************************/
/* Aware state callbacks              */
/**************************************/
/**
 * @brief State machine callback for entering aware state
 * Sets low power exit event and starts TAWARE timer
 */
static void p_sm_state_aware()
{
    pwm_data.low_power_exit_event = PON_PWM_EVENT_TLOWPOWER;
    bdmf_timer_start(&pwm_data.tmrs.taware_tmr, bdmf_us_to_ticks(pwm_data.tmrs.taware_length));
}
/**
 * @brief Event handler for FWI event in aware state
 * Transitions to ACTIVE_HELD if FWI is set, stops timers and sends awake PLOAM
 */
static void p_sm_aware_state_fwi_event()
{
    if (PON_PWM_IS_FWI())
    {
        pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
        pwm_data.low_power_exit_event = PON_PWM_EVENT_FWI;

        bdmf_timer_stop_no_sync(&pwm_data.tmrs.taware_tmr);
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.ttrans_ttx_init_tmr);
        pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_AWAKE);
    }
}
/**
 * @brief Event handler for SA_OFF event in aware state
 * Clears SA indication, transitions to ACTIVE_HELD, stops timers and sends awake PLOAM
 */
static void p_sm_aware_state_sa_off_event()
{
    PON_PWM_UNSET_SA();
    pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
    pwm_data.low_power_exit_event = PON_PWM_EVENT_SA_OFF;
    __logDebug("Stopping taware_tmr & ttrans_ttx_init_tmr");
    bdmf_timer_stop_no_sync(&pwm_data.tmrs.taware_tmr);
    bdmf_timer_stop_no_sync(&pwm_data.tmrs.ttrans_ttx_init_tmr);
    pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_AWAKE);
}
/**
 * @brief Event handler for SA_ON event in aware state
 */
static void p_sm_aware_state_sa_on_event()
{
    return;
}
/**
 * @brief Event handler for LWI event in aware state
 * Transitions to ACTIVE_HELD, stops timers and sends awake PLOAM
 */
static void p_sm_aware_state_lwi_event()
{
    pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
    pwm_data.low_power_exit_event = PON_PWM_EVENT_LWI;

    __logDebug("Stopping taware_tmr & ttrans_ttx_init_tmr");
    bdmf_timer_stop_no_sync(&pwm_data.tmrs.taware_tmr);
    bdmf_timer_stop_no_sync(&pwm_data.tmrs.ttrans_ttx_init_tmr);
    pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_AWAKE);
}
/**
 * @brief Event handler for PON_ACTIVE event in aware state
 * Transitions to STANDBY if PON is not active, stops timers
 */
static void p_sm_aware_state_pon_active_event()
{
    if (!PON_PWM_IS_PON_ACTIVE())
    {
        pwm_data.state = PON_PWM_STATE_STANDBY;
        pwm_data.low_power_exit_event = PON_PWM_EVENT_PON_ACTIVE;

        __logDebug("Stopping taware_tmr & ttrans_ttx_init_tmr");
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.taware_tmr);
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.ttrans_ttx_init_tmr);
    }
}
/**
 * @brief Event handler for LSI event in aware state
 */
static void p_sm_aware_state_lsi_event()
{
    return;
}
/**
 * @brief Event handler for LDI event in aware state
 */
static void p_sm_aware_state_ldi_event()
{
    return;
}
/**
 * @brief Event handler for LPI event in aware state
 */
static void p_sm_aware_state_lpi_event()
{
    return;
}
/**
 * @brief Event handler for TAWARE event in aware state
 * Sets low power exit event and transitions to LOW_POWER state
 */
static void p_sm_aware_state_taware_event()
{
    pwm_data.low_power_exit_event = PON_PWM_EVENT_TAWARE;
    pwm_data.state = PON_PWM_STATE_LOW_POWER;    
}
/********************************/
/* Low_power state callbacks    */
/********************************/
/**
 * @brief State machine callback for entering low power state
 * Initializes statistics timestamp and starts appropriate low power mode timer
 */
static void p_sm_state_low_power()
{
    PON_PWM_ERR rc;

    if (PON_PWM_LOW_POWER_MODE_BIT_DOZE ==  pwm_data.low_power_mode ||
        PON_PWM_LOW_POWER_MODE_BIT_SLEEP == pwm_data.low_power_mode ||
        PON_PWM_LOW_POWER_MODE_BIT_WSLEEP == pwm_data.low_power_mode)
    {
        spin_lock_bh(&pwm_data.stats.lock);
        pwm_data.stats.t0_lowpower = get_wan_time_stamp_us();
        spin_unlock_bh(&pwm_data.stats.lock);
    }
    switch (pwm_data.low_power_mode)
    {
        case PON_PWM_LOW_POWER_MODE_BIT_DOZE:
        {
            bdmf_timer_start(&pwm_data.tmrs.tlowpower_tmr, bdmf_us_to_ticks(pwm_data.tmrs.tlowpower_doze_length));
            f_pwm_tx_oper(TRX_OFF);

            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_SLEEP:
        {
            bdmf_timer_start(&pwm_data.tmrs.tlowpower_tmr, bdmf_us_to_ticks(pwm_data.tmrs.tlowpower_sleep_length));
            rc = pwm_data.cbs.pwm_lcdg_lof_oper(TRX_OFF);
            f_pwm_rx_oper(TRX_OFF);
            f_pwm_tx_oper(TRX_OFF);

            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
        {
            if (GPON_MODE == pwm_data.stack_mode)
            {
                bdmf_timer_start(&pwm_data.tmrs.trxoff_tmr, bdmf_us_to_ticks(pwm_data.tmrs.trxoff_length));
                rc = pwm_data.cbs.pwm_lcdg_lof_oper(TRX_OFF);
                rc = pwm_data.cbs.pwm_rx_traffic_oper(TRX_OFF);
                f_pwm_rx_oper(TRX_OFF);
            }
            bdmf_timer_start(&pwm_data.tmrs.tlowpower_tmr, bdmf_us_to_ticks(pwm_data.tmrs.tlowpower_wsleep_length));
            f_pwm_tx_oper(TRX_OFF);

            break;
        }
        default:
            break;
    }
    
}
/**
 * @brief Event handler for LWI event in low power state
 * Sets exit event, transitions to ACTIVE_HELD and exits low power mode
 */
static void p_sm_low_power_state_lwi_event()
{
    pwm_data.low_power_exit_event = PON_PWM_EVENT_LWI;
    pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
    f_pwm_tlowpower_exit();
}
/**
 * @brief Event handler for PON_ACTIVE event in low power state
 * Sets exit event and exits low power mode if PON is not active
 */
static void p_sm_low_power_state_pon_active_event()
{
    if (!PON_PWM_IS_PON_ACTIVE())
    {
        pwm_data.low_power_exit_event = PON_PWM_EVENT_PON_ACTIVE;
        f_pwm_tlowpower_exit();
    }
}
/**
 * @brief Event handler for TLOWPOWER event in low power state
 * Sets exit event and exits low power mode
 */
static void p_sm_low_power_state_tlowpower_event()
{
    pwm_data.low_power_exit_event = PON_PWM_EVENT_TLOWPOWER;
    f_pwm_tlowpower_exit();
}
/**
 * @brief Event handler for FWI event in low power state
 * Clears FWI, sets exit event, transitions to ACTIVE_HELD and exits low power mode if FWI is set
 */
static void p_sm_low_power_state_fwi_event()
{
    if (PON_PWM_IS_FWI())
    {
        PON_PWM_UNSET_FWI();
        pwm_data.low_power_exit_event = PON_PWM_EVENT_FWI;
        pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
        f_pwm_tlowpower_exit();
    }
}
/**
 * @brief Event handler for SA_OFF event in low power state
 * Clears SA indication, sets exit event, transitions to ACTIVE_HELD and exits low power mode
 */
static void p_sm_low_power_state_sa_off_event()
{
    PON_PWM_UNSET_SA();
    pwm_data.low_power_exit_event = PON_PWM_EVENT_SA_OFF;
    pwm_data.state = PON_PWM_STATE_ACTIVE_HELD;
    f_pwm_tlowpower_exit();
}
/**
 * @brief Event handler for SA_ON event in low power state
 */
static void p_sm_low_power_state_sa_on_event()
{
    return;
}
/**
 * @brief Event handler for LDI event in low power state
 */
static void p_sm_low_power_state_ldi_event()
{
    return;
}
/**
 * @brief Event handler for LPI event in low power state
 */
static void p_sm_low_power_state_lpi_event()
{
    return;
}
/**
 * @brief Event handler for LSI event in low power state
 */
static void p_sm_low_power_state_lsi_event()
{
    return;
}
/**
 * @brief Event handler for TTRANS_TTX_INIT event in deferred low power state
 * Unseals egress_tm FIFO, restores RX/TX operations based on low power mode,
 * and transitions state based on exit event
 */
static void p_sm_deferred_low_power_state_ttrans_ttx_init_event()
{
    /* Unseal egress_tm fifo to release us packets deferred during Tx shutdown */
    tx_mac_ctrl_act_launcher(TRX_ON);

    switch (pwm_data.low_power_mode)
    {
        case PON_PWM_LOW_POWER_MODE_BIT_SLEEP:
        {
            pwm_data.cbs.pwm_lcdg_lof_oper(TRX_ON);
            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
        {
            if (GPON_MODE == pwm_data.stack_mode)
            {
                pwm_data.cbs.pwm_rx_traffic_oper(TRX_ON);
                pwm_data.cbs.pwm_lcdg_lof_oper(TRX_ON);
            }
            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_DOZE:
        {
            break;
        }
        default:
            break;
    }

    switch (pwm_data.low_power_exit_event)
    {
        case PON_PWM_EVENT_TLOWPOWER:
        {
            pwm_data.state = PON_PWM_STATE_AWARE;
            break;
        }
        case PON_PWM_EVENT_FWI:
        case PON_PWM_EVENT_LWI:
        case PON_PWM_EVENT_SA_OFF:
        {
            pwm_data.cbs.pwm_send_sr_ploam(PON_PWM_SR_AWAKE);
            break;
        }
        case PON_PWM_EVENT_PON_ACTIVE:
        {
            pwm_data.state = PON_PWM_STATE_STANDBY;
            break;
        }
        default:
            break;
    }
}
/**
 * @brief Handler for invalid state transition events
 * Logs the current state when an invalid event occurs
 */
static void p_sm_invalid_transition_event()
{
    __logInfo("State %s\n", states_str[pwm_data.state]);
}


/**************************************/
/* AUX Functions                      */
/**************************************/
/**
 * @brief Exit from low power mode
 * Stops timers, updates statistics, restores TRX operations and starts transition timer
 */
static void f_pwm_tlowpower_exit()
{
    if (PON_PWM_EVENT_TLOWPOWER != pwm_data.low_power_exit_event)
    {
        __logDebug("Stopping tlowpower & ttrans timers");
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.tlowpower_tmr);
        bdmf_timer_stop_no_sync(&pwm_data.tmrs.ttrans_ttx_init_tmr);
    }

    switch (pwm_data.low_power_mode)
    {
        case PON_PWM_LOW_POWER_MODE_BIT_DOZE:
        {
            spin_lock_bh(&pwm_data.stats.lock);
            pwm_data.stats.doze_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
            pwm_data.stats.t0_lowpower = 0;
            spin_unlock_bh(&pwm_data.stats.lock);

            f_pwm_tx_oper(TRX_ON);
            bdmf_timer_start(&pwm_data.tmrs.ttrans_ttx_init_tmr, bdmf_us_to_ticks(pwm_data.tmrs.ttxinit_length));
            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_SLEEP:
        {
            spin_lock_bh(&pwm_data.stats.lock);
            pwm_data.stats.cs_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
            pwm_data.stats.t0_lowpower = 0;
            spin_unlock_bh(&pwm_data.stats.lock);
            
            f_pwm_rx_oper(TRX_ON);
            f_pwm_tx_oper(TRX_ON);
            bdmf_timer_start(&pwm_data.tmrs.ttrans_ttx_init_tmr, bdmf_us_to_ticks(pwm_data.tmrs.ttransinit_length));
            pon_wan_top_reset_gearbox_tx();
            break;
        }
        case PON_PWM_LOW_POWER_MODE_BIT_WSLEEP:
        {
            spin_lock_bh(&pwm_data.stats.lock);
            pwm_data.stats.ws_time += ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), pwm_data.stats.t0_lowpower);
            pwm_data.stats.t0_lowpower = 0;
            spin_unlock_bh(&pwm_data.stats.lock);
            if (GPON_MODE == pwm_data.stack_mode)
            {
                bdmf_timer_stop_no_sync(&pwm_data.tmrs.trxoff_tmr);
                f_pwm_rx_oper(TRX_ON);
            }
            f_pwm_tx_oper(TRX_ON);
            bdmf_timer_start(&pwm_data.tmrs.ttrans_ttx_init_tmr, bdmf_us_to_ticks(pwm_data.tmrs.ttransinit_length));

            pon_wan_top_reset_gearbox_tx();
            break;
        }
        default:
            break;
    }
}
/**
 * @brief Kernel thread function to perform I2C operations in process context.
 * This prevents deadlock when I2C operations are called from softirq context
 * (timer callbacks) while OMCI also needs I2C access.
 */
static int f_pwm_i2c_thread_func(__attribute__ ((unused)) void *data)
{
    unsigned long flags;
    PON_PWM_TRX_CTRL rx_ctrl, tx_ctrl;
    DEFINE_WAIT(wait);

    while (!kthread_should_stop())
    {
        rx_ctrl.pending = rx_ctrl.enable = tx_ctrl.pending = tx_ctrl.enable = BDMF_FALSE;
        
        /* Wait for work to be queued - check condition while holding lock to avoid race */
        prepare_to_wait(&pwm_data.trx_opers.waitq, &wait, TASK_INTERRUPTIBLE);
        
        spin_lock_irqsave(&pwm_data.trx_opers.lock, flags);
        /* Check condition while holding lock to avoid race condition */
        if (kthread_should_stop() ||
            pwm_data.trx_opers.rx_ctrl.pending ||
            pwm_data.trx_opers.tx_ctrl.pending)
        {
            /* Condition met, exit wait */
            spin_unlock_irqrestore(&pwm_data.trx_opers.lock, flags);
            /* coverity[double_unlock] - CID 126427 */
            finish_wait(&pwm_data.trx_opers.waitq, &wait);
        }
        else
        {
            /* Condition not met, go to sleep */
            spin_unlock_irqrestore(&pwm_data.trx_opers.lock, flags);
            schedule();
            finish_wait(&pwm_data.trx_opers.waitq, &wait);
            continue;
        }

        if (kthread_should_stop())
            break;

        spin_lock_irqsave(&pwm_data.trx_opers.lock, flags);
        /* Extract pending operations */
        if (pwm_data.trx_opers.rx_ctrl.pending)
        {
            rx_ctrl.pending = pwm_data.trx_opers.rx_ctrl.pending;
            rx_ctrl.enable = pwm_data.trx_opers.rx_ctrl.enable;
            pwm_data.trx_opers.rx_ctrl.pending = BDMF_FALSE;
        }
        if (pwm_data.trx_opers.tx_ctrl.pending)
        {
            tx_ctrl.pending = pwm_data.trx_opers.tx_ctrl.pending;
            tx_ctrl.enable = pwm_data.trx_opers.tx_ctrl.enable;
            pwm_data.trx_opers.tx_ctrl.pending = BDMF_FALSE;
        }
        spin_unlock_irqrestore(&pwm_data.trx_opers.lock, flags);

        /* Perform I2C operations in process context (can sleep) */
        if (rx_ctrl.pending)
        {
            trx_optics_rx_control(rx_ctrl.enable ? TRX_ON : TRX_OFF);
        }
        if (tx_ctrl.pending)
        {
            f_pwm_tx_ctrl_execute(tx_ctrl.enable);
        }
    }

    return 0;
}
/**
 * @brief Execute TX control operations (SFP and MAC control)
 * @param enable Enable/disable TX (true = TRX_ON, false = TRX_OFF)
 */
static void f_pwm_tx_ctrl_execute(bool enable)
{
    typedef void (*tx_ctrl_fp_t)(int);
    tx_ctrl_fp_t tx_ctrl[] = 
    {
        ((!enable) ? tx_mac_ctrl_act_launcher : tx_sfp_ctrl_launcher),
        ((!enable) ? tx_sfp_ctrl_launcher : NULL) /* FIFOs unseal is done after itxinit usec */
    };
    int i;

    for (i = 0; i < sizeof(tx_ctrl) / sizeof(tx_ctrl_fp_t); i++)
    {
        if (NULL != tx_ctrl[i]) 
        {
            tx_ctrl[i](enable ? TRX_ON : TRX_OFF);
        }
    }
}
/**
 * @brief Generic TRX operation - defers I2C access to kernel thread if called from interrupt context
 * @param op_type Operation type (RX or TX)
 * @param enable Enable/disable operation
 */
static void f_pwm_trx_oper(pwm_i2c_op_type_t op_type, bool enable)
{
    /**
     * If called from interrupt/softirq context, defer to kernel thread 
     * in_interrupt() returns true for both hardirq and softirq contexts 
     */
    if (likely(in_interrupt()))
    {
        unsigned long flags;

        spin_lock_irqsave(&pwm_data.trx_opers.lock, flags);
        if (PWM_OP_RX == op_type)
        {
            pwm_data.trx_opers.rx_ctrl.pending = BDMF_TRUE;
            pwm_data.trx_opers.rx_ctrl.enable = enable ? BDMF_TRUE : BDMF_FALSE;
        }
        else
        {
            pwm_data.trx_opers.tx_ctrl.pending = BDMF_TRUE;
            pwm_data.trx_opers.tx_ctrl.enable = enable ? BDMF_TRUE : BDMF_FALSE;
        }
        spin_unlock_irqrestore(&pwm_data.trx_opers.lock, flags);

        if (pwm_data.trx_opers.thread)
        {
            wake_up(&pwm_data.trx_opers.waitq);
        }
    }
    else
    {
        /* Process context - can call I2C directly */
        if (PWM_OP_RX == op_type)
        {
            trx_optics_rx_control(enable);
        }
        else
        {
            f_pwm_tx_ctrl_execute(enable);
        }
    }
}
/**
 * @brief RX operation - defers I2C access to kernel thread if called from interrupt context
 * @param enable Enable/disable RX
 */
static void f_pwm_rx_oper(bool enable)
{
    f_pwm_trx_oper(PWM_OP_RX, enable);
}
/**
 * @brief SFP and MAC Tx control - defers I2C access to kernel thread if called from interrupt context
 * @param enable 0 disable, enable otherwise
 * @note on disable: seals egress_tm fifo by means of disabling MAC Tx to prevent dropping of us burst packets
 * @note on enable: keeps egress_tm fifo sealed until the serdes is wormed up after ttransinit_length / ttxinit_length microseconds
 */
static void f_pwm_tx_oper(bool enable)
{
    f_pwm_trx_oper(PWM_OP_TX, enable);
}
/**
 * @brief Launcher for SFP TX control operations
 * @param enable Enable/disable SFP TX (non-zero = enable, 0 = disable)
 * @note Also handles watchful sleep monitor restart if enabled
 */
static void tx_sfp_ctrl_launcher(int enable)
{
    tx_sfp_ctrl_wrapper(enable);
 
    /* Monitor necessary transition point - done only once per session */
    if (unlikely((BDMF_TRUE == pwm_data.tmrs.ws_mon_launch_enabled) && 
                 (NULL != pwm_data.tmrs.tx_ws_mon_timer_id)))
    {
        /* Lock the pon Pwm sm launch flag to prevent it from launching more than once per session */
        pwm_data.tmrs.ws_mon_launch_enabled = BDMF_FALSE;
        /* Restart the monitor */
        ws_mon_set(_MET_STOP_ASYNC);
        ws_mon_set(_MET_START);
    }
}
/**
 * @brief Launcher for MAC TX control operations
 * @param enable Enable/disable MAC TX (non-zero = enable, 0 = disable)
 * @note Un/seals the MAC FIFOs to prevent dropping of upstream burst packets
 */
static void tx_mac_ctrl_act_launcher(int enable)
{
    /* Un/seal the MAC FIFOs */
    tx_mac_ctrl_wrapper(enable);
}
/**
 * @brief De/activates sleep monitor in non thread safe manner
 * @note Assumes the call stack of this method is already under lock 
 * @note Monitor timer is de/activated only if previously enabled by api_pwm_set_tx_mon_data 
 * @param start 
 * @param sleep_us 
 * @return bdmf_error_t 
 */
static bdmf_error_t ws_mon_set(const ws_mon_en_types met)
{
    bdmf_error_t bdmf_error = BDMF_ERR_OK;

    if (pwm_data.tmrs.tx_ws_mon_timer_id) 
    {
        switch (met)
        {
            case _MET_START:
            {
                uint32_t mon_sleep_time_us = (pwm_data.tmrs.ws_mon_sampling_length) ? *pwm_data.tmrs.ws_mon_sampling_length : 0;

                pwm_data.stats.ws_mon_set_start_data_cb(pwm_data.state, get_wan_time_stamp_us());
                bdmf_error = bdmf_timer_start (pwm_data.tmrs.tx_ws_mon_timer_id, bdmf_us_to_ticks(mon_sleep_time_us));
                if (BDMF_ERR_OK != bdmf_error)
                {
                    BDMF_TRACE_ERR("Unable to start WSleep Monitor timer\n ");
                }
                break;
            }
            case _MET_STOP_ASYNC:
                bdmf_timer_stop_no_sync(pwm_data.tmrs.tx_ws_mon_timer_id);
                break;
            case _MET_STOP_SYNC:
                bdmf_timer_stop(pwm_data.tmrs.tx_ws_mon_timer_id);
                break;
            default:
                BDMF_TRACE_ERR("Operation (%u) is not supported\n", (uint16_t)met);
                bdmf_error = BDMF_ERR_NOT_SUPPORTED;
                break;
        }
    }

    return bdmf_error;
}
/**
 * @brief Aborts watchful sleep monitor
 * Stops monitor timer, resets launch flag and clears monitor data
 * @return bdmf_boolean Result of stop operation
 */
static bdmf_boolean ws_mon_abort(void)
{
    bdmf_boolean rc = ws_mon_set(_MET_STOP_ASYNC);
    pwm_data.tmrs.ws_mon_launch_enabled = BDMF_TRUE;
    pwm_data.tmrs.tx_ws_mon_timer_id = NULL;
    pwm_data.tmrs.ws_mon_sampling_length = NULL;
    pwm_data.stats.ws_mon_set_start_data_cb = NULL;
    return rc;
}
/**
 * @brief Initializes watchful sleep monitor
 * Aborts any existing monitor and resets low power timestamp
 */
static void ws_mon_init(void)
{
    ws_mon_abort();
    spin_lock_bh(&pwm_data.stats.lock);
    pwm_data.stats.t0_lowpower = 0;
    spin_unlock_bh(&pwm_data.stats.lock);
}