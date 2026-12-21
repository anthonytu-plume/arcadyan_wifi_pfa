/*
* <:copyright-BRCM:2017:proprietary:gpon
* 
*    Copyright (c) 2017 Broadcom 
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


#ifndef _PON_PWM_COMMON_H_
#define _PON_PWM_COMMON_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "pon_pwm_api.h"
#include <bdmf_system.h>
#include <linux/bcm_log.h>
#include "pon_pwm_sm.h"

#define __logDebug(fmt, arg...)         BCM_LOG_DEBUG(BCM_LOG_ID_PON_PWM, "[%llu]" fmt, get_wan_time_stamp_us(), ##arg)
#define __logInfo(fmt, arg...)          BCM_LOG_INFO(BCM_LOG_ID_PON_PWM, "[%llu]" fmt, get_wan_time_stamp_us(), ##arg)
#define __logNotice(fmt, arg...)        BCM_LOG_NOTICE(BCM_LOG_ID_PON_PWM, "[%llu]" fmt, get_wan_time_stamp_us(), ##arg)
#define __logError(fmt, arg...)         BCM_LOG_ERROR(BCM_LOG_ID_PON_PWM, "[%llu]" fmt, get_wan_time_stamp_us(), ##arg)
#define __logLevelSet(level)            bcmLog_setLogLevel(BCM_LOG_ID_PON_PWM, level)
#define __logLevelGet()                 bcmLog_getLogLevel(BCM_LOG_ID_PON_PWM)
        
/* transceiver defaults */

#define PON_PWM_TRANSINIT_DEFAULT   2000    
#define PON_PWM_TXINIT_DEFAULT      2000

#define PON_PWM_IS_DOZE_ENABLED         (pwm_data.params.mode_conf & PON_PWM_LOW_POWER_MODE_BIT_DOZE)
#define PON_PWM_IS_SLEEP_ENABLED        (pwm_data.params.mode_conf & PON_PWM_LOW_POWER_MODE_BIT_SLEEP)
#define PON_PWM_IS_WSLEEP_ENABLED       (pwm_data.params.mode_conf & PON_PWM_LOW_POWER_MODE_BIT_WSLEEP)

typedef uint8_t PON_PWM_LOW_POWER_MODE;
    
/* Timers */    
    
#define PON_PWM_TMR_THOLD               (pwm_data.params.ihold)
#define PON_PWM_TMR_TTRANSINIT          (pwm_data.params.itransinit)
#define PON_PWM_TMR_TTXINIT             (pwm_data.params.itxinit)
#define PON_PWM_TMR_TAWARE              (pwm_data.params.iaware)
#define PON_PWM_TMR_TRXOFF              (pwm_data.params.irxoff - pwm_data.params.itransinit)
#define PON_PWM_TMR_TLOWPOWER_WSLEEP    (pwm_data.params.ilowpower_wsleep - pwm_data.params.itransinit)
#define PON_PWM_TMR_TLOWPOWER_DOZE      (pwm_data.params.ilowpower_doze - pwm_data.params.itxinit)
#define PON_PWM_TMR_TLOWPOWER_SLEEP     (pwm_data.params.ilowpower - pwm_data.params.itransinit)

#define PON_PWM_NONE                    0x0
#define PON_PWM_SA_COND                 0x1
#define PON_PWM_FWI_COND                0x2
#define PON_PWM_THOLD_COND              0x4
#define PON_PWM_LWI_COND                0x8
#define PON_PWM_PON_ACTIVE_COND         0x10

#define PON_PWM_SET_SA()                (pwm_data.active_free_conditions |= PON_PWM_SA_COND) 
#define PON_PWM_UNSET_SA()              (pwm_data.active_free_conditions &= ~(PON_PWM_SA_COND))
        
#define PON_PWM_SET_FWI()               (pwm_data.active_free_conditions |= PON_PWM_FWI_COND)
#define PON_PWM_UNSET_FWI()             (pwm_data.active_free_conditions &= ~(PON_PWM_FWI_COND)) 
#define PON_PWM_IS_FWI()                (pwm_data.active_free_conditions & PON_PWM_FWI_COND)

#define PON_PWM_SET_THOLD()             (pwm_data.active_free_conditions |= PON_PWM_THOLD_COND) 
#define PON_PWM_UNSET_THOLD()           (pwm_data.active_free_conditions &= ~(PON_PWM_THOLD_COND)) 
#define PON_PWM_IS_THOLD()              (pwm_data.active_free_conditions & PON_PWM_THOLD_COND)

#define PON_PWM_SET_PON_ACTIVE()        (pwm_data.active_free_conditions |= PON_PWM_PON_ACTIVE_COND) 
#define PON_PWM_UNSET_PON_ACTIVE()      (pwm_data.active_free_conditions &= ~(PON_PWM_PON_ACTIVE_COND)) 
#define PON_PWM_IS_PON_ACTIVE()         (pwm_data.active_free_conditions & PON_PWM_PON_ACTIVE_COND)

#define PON_PWM_IS_ACTIVE_FREE_ALLOW()  (pwm_data.active_free_conditions == (PON_PWM_SA_COND | PON_PWM_THOLD_COND | PON_PWM_PON_ACTIVE_COND))

#define UNSET_INDICATIONS()             PON_PWM_UNSET_THOLD(); \
                                        PON_PWM_UNSET_SA(); \
                                        PON_PWM_UNSET_FWI();

typedef struct 
{
    uint32_t            thold_length;
    uint32_t            ttransinit_length;
    uint32_t            ttxinit_length;
    uint32_t            taware_length;
    uint32_t            trxoff_length;
    uint32_t            tlowpower_wsleep_length;
    uint32_t            tlowpower_doze_length;
    uint32_t            tlowpower_sleep_length;
    uint32_t            *ws_mon_sampling_length;

    bdmf_timer_t        thold_tmr;
    bdmf_timer_t        ttrans_ttx_init_tmr;
    bdmf_timer_t        taware_tmr;
    bdmf_timer_t        trxoff_tmr;
    bdmf_timer_t        tlowpower_tmr;

    /* Pointer to Watchful Sleep Monitoring Timer Id */
    bdmf_timer_t        *tx_ws_mon_timer_id;
    /* Pon PWM state machine session-one-time launch flag */
    bdmf_boolean        ws_mon_launch_enabled;
}
PON_PWM_TMRS;

typedef struct 
{
    bdmf_boolean                 pending;
    bdmf_boolean                 enable;
}
PON_PWM_TRX_CTRL;

typedef struct 
{
    PON_PWM_TRX_CTRL             rx_ctrl;
    PON_PWM_TRX_CTRL             tx_ctrl;
    spinlock_t                   lock;
    /* Kernel thread to defer I2C operations from softirq (timer) context to process context.
    * This prevents deadlock when GPON power management (softirq) and OMCI (process)
    * both try to access I2C simultaneously. I2C operations can sleep and must not be
    * called from softirq context.
    */
    struct task_struct           *thread;
    wait_queue_head_t            waitq;
}
PON_PWM_TRX_OPERS;

typedef struct 
{
    PON_PWM_SM_MODE             sm_mode;
    PON_PWM_PARAMS              params;
    PON_PWM_STATS               stats;
    PON_PWM_CBS                 cbs;
    PON_PWM_TMRS                tmrs;
    PON_PWM_LOW_POWER_MODE      low_power_mode;
    PON_PWM_STATE               state;
    uint8_t                     active_free_conditions;
    PON_PWM_EVENTS              low_power_exit_event;
    PON_MAC_MODE                stack_mode;
    bdmf_boolean                is_launched;
    PON_PWM_TRX_OPERS           trx_opers;
    spinlock_t                  lock;
}
PON_PWM_DATA;

typedef enum
{
    _MET_START = 0,
    _MET_STOP_SYNC,
    _MET_STOP_ASYNC,
    _MET_SIZE /* End Sentinel */
} ws_mon_en_types;

typedef void (* PON_PWM_SM_EVENT_CB)(void);
typedef void (* PON_PWM_SM_STATE_CB)(void);


static void f_pwm_calc_tmrs(void);
static void f_pwm_handle_thold(bdmf_timer_t *timer, unsigned long priv);
static void f_pwm_handle_taware(bdmf_timer_t *timer, unsigned long priv);
static void f_pwm_handle_tlowpower(bdmf_timer_t *timer, unsigned long priv);
static void f_pwm_handle_ttrans_ttx_init(bdmf_timer_t *timer, unsigned long priv);
static void f_pwm_handle_trxoff(bdmf_timer_t *timer, unsigned long priv);
static void f_pwm_tlowpower_exit(void);
static void f_pwm_rx_oper(bool enable);
static void f_pwm_tx_oper(bool enable);
static void tx_mac_ctrl_act_launcher(int enable);
static bdmf_error_t ws_mon_set(const ws_mon_en_types met);
static bdmf_boolean ws_mon_abort(void);
static void ws_mon_init(void);

PON_PWM_ERR p_operation_pwr_mng_sm(PON_PWM_EVENTS xi_event);

//Standby State Events
static void p_sm_standby_state_pon_active_event(void);

//Active Held State Events
static void p_sm_active_held_state_fwi_event(void);
static void p_sm_active_held_state_sa_off_event(void);
static void p_sm_active_held_state_sa_on_event(void);
static void p_sm_active_held_state_lwi_event(void);
static void p_sm_active_held_state_pon_active_event(void);        
static void p_sm_active_held_state_thold_event(void);

//ActiveFree State Events
static void p_sm_active_free_state_fwi_event(void);
static void p_sm_active_free_state_sa_off_event(void);
static void p_sm_active_free_state_sa_on_event(void);
static void p_sm_active_free_state_lwi_event(void);
static void p_sm_active_free_state_pon_active_event(void);
static void p_sm_active_free_state_lsi_event(void);
static void p_sm_active_free_state_ldi_event(void);
static void p_sm_active_free_state_lpi_event(void);

//Aware State Events
static void p_sm_aware_state_fwi_event(void);
static void p_sm_aware_state_sa_off_event(void);
static void p_sm_aware_state_sa_on_event(void);
static void p_sm_aware_state_lwi_event(void);
static void p_sm_aware_state_pon_active_event(void);
static void p_sm_aware_state_lsi_event(void);
static void p_sm_aware_state_ldi_event(void);
static void p_sm_aware_state_lpi_event(void);
static void p_sm_aware_state_taware_event(void);

//Lowpower State Events
static void p_sm_low_power_state_fwi_event(void);
static void p_sm_low_power_state_sa_off_event(void);
static void p_sm_low_power_state_sa_on_event(void);
static void p_sm_low_power_state_lwi_event(void);
static void p_sm_low_power_state_pon_active_event(void);
static void p_sm_low_power_state_ldi_event(void);
static void p_sm_low_power_state_lpi_event(void);
static void p_sm_low_power_state_tlowpower_event(void);
static void p_sm_low_power_state_lsi_event(void);

//Deffered Low-Power State Event
static void p_sm_deferred_low_power_state_ttrans_ttx_init_event(void);

//Invalid transition Event
static void p_sm_invalid_transition_event(void);

/*States callbacks */
static void p_sm_state_standby(void);
static void p_sm_state_active_held(void);
static void p_sm_state_active_free(void);
static void p_sm_state_aware(void);
static void p_sm_state_low_power(void);

#ifdef __cplusplus
}
#endif

void tx_sfp_ctrl_wrapper(int enable);
void tx_mac_ctrl_wrapper(int enable);
uint32_t lp_state_sojourn_fix(uint32_t orig_lp_sojourn_time);

#endif /* BL_GPON_PWM_H_INCLUDED */

