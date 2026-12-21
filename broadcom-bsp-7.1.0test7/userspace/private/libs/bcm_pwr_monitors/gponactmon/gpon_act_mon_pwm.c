/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard
 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 Except as expressly set forth in the Authorized License,
 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.
 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.
 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/
/**
 * @file gpon_act_mon_pwm.c
 * @brief Gpon WAN Tx activity monitor — GPON_PWM implementation.
 *        Compiled as an independent object when GPON_PWM is defined.
 * @date 2026-05-10
 */
#include "act_mon_common.h"
#include "pon_pwm_ws_mon.h"
#include "nl_pon_burst_policy.h"

#include "tmctl_bdmf_rdpa.h"

/***************** T Y P E S  D E F I N I T I O N S ***************/
#define GPON_ACT_MON_PWM_THR_STACK_SIZE (1024 * 1024)

#define USAGE_STRING_TEMPLATE            ACT_USAGE_LOG_LEVEL_FMT \
                                         SHOW_INFO_SPACE "-%c: Time to monitor traffic in active state before making a decision to swith to power saving mode.\n" \
                                         SHOW_INFO_SPACE "    Default: %" PRIu64 " usec (" __TIME_FORMAT__ ")\n"
#define USAGE_STRING_PARMS_LIST          ACT_USAGE_LOG_LEVEL_PARAMS, \
                                         SHELL_TIME_TO_MONITOR_TRAFFIC, \
                                         (uint64_t)DEFAULT_TTM_TRAFFIC_USEC, PARSE_USEC((uint64_t)DEFAULT_TTM_TRAFFIC_USEC)
#define GET_SLEEP_CAPS_DESC(id) \
    GET_ENM_2_STR_DESC(PON_PWM_LOCAL_SIZE, id, \
                        "WAKE", "DOZE SLEEP", "CYCLIC SLEEP", "WATCHFUL SLEEP", "NONE")

#define RUNTIME_STRING_TEMPLATE          ACT_RUNTIME_LOG_LEVEL_FMT \
                                         SHOW_INFO_SPACE "Monitor thread stack size:                                  %" PRIu32 " Bytes.\n" \
                                         SHOW_INFO_SPACE "Time to monitor traffic in active state before making\n" \
                                         SHOW_INFO_SPACE "   a decision to switch to power saving mode:               %" PRIu64 " usec (" __TIME_FORMAT__ ").\n" \
                                         SHOW_INFO_SPACE "Time interval between two consecutive WAN upstream samples: %" PRIu64 " usec (" __TIME_FORMAT__ ").\n" \
                                         SHOW_INFO_SPACE "Maximum number of WAN upstream samples to monitor\n" \
                                         SHOW_INFO_SPACE "   before making a decision to switch to idle power mode:   %" PRIu64 " samples.\n" \
                                         SHOW_INFO_SPACE "Maximum WAN upstream rate in power saving mode\n" \
                                         SHOW_INFO_SPACE "   without risk of loosing packets:                         %" PRIu64 " Bps.\n" \
                                         SHOW_INFO_SPACE "Maximum WAN upstream allowed burst:                         %" PRIu64 " Bps.\n" \
                                         SHOW_INFO_SPACE "GPON Local Sleep Indicator:                                 %" PRIu32 " (%s).\n"
#define RUNTIME_STRING_PARAMS_LIST(data, ttmt) \
                                         ACT_RUNTIME_LOG_LEVEL_PARAMS(tu_log_level), \
                                         (uint32_t)local_data.stack_size, \
                                         (uint64_t)(ttmt), PARSE_USEC(ttmt), \
                                         (data).sampling_interval_usec, PARSE_USEC((data).sampling_interval_usec), \
                                         (data).max_number_of_samples, \
                                         (data).wan_tx_rate_threshold, \
                                         (data).wan_tx_burst_threshold, \
                                         (uint32_t)(data).pwm_local_sleep_indicator, GET_SLEEP_CAPS_DESC((data).pwm_local_sleep_indicator)

/**/
typedef struct 
{
    uint64_t                         max_number_of_samples;
    uint64_t                         sampling_interval_usec;
    uint64_t                         wan_tx_rate_threshold;
    uint64_t                         wan_tx_burst_threshold;
    BCM_Ploam_Pwm_Local_Indicators   pwm_local_sleep_indicator;
} gpon_pwr_internal_data_t;
/**/
typedef struct 
{
    idlepwrd_status_t                *mon_status;
    const uint64_t                   sample_idx; 
    const uint64_t                   n_samples;
    bcm_system_act_state_t           *state;
    BCM_Ploam_Pwm_Local_Indicators   pwm_local_sleep_indicator;
} mon_state_data_t;
/**/
typedef int (*bcm_system_act_state_handle_fp)(gpon_pwr_internal_data_t *, idlepwrd_status_t *);

/************* F O R W A R D  D E C L A R A T I O N S *************/
static void                          *monitor                        (void *in);
/***** C A L L B A C K S ******/
static idlepwrd_status_t             start_async_monitor             (void *in);
static idlepwrd_status_t             stop_async_monitor              ();
static bcm_system_act_state_t        get_state                       ();
/* S T A T E  H A N D L E R S */
static int                           idle_system_state_handler       (gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status);
static int                           active_system_state_handler     (gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status);
static int                           neutral_system_state_handler    (gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status);
static int                           terminate_system_state_handler  (gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status);
static int                           error_system_state_handler      (gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status);
/******* H E L P E R S ********/
static void                          monitor_egress_tm_loop          (gpon_pwr_internal_data_t *data, uint64_t n_samples, 
                                                                      uint64_t sampling_interval_usec, idlepwrd_status_t *mon_status);
static void                          monitor_mac_tx_fifos            (idlepwrd_status_t *mon_status);
static int                           parse_program_args              (int argc, char **argv, BCM_Ploam_StackModeEnum stack_mode, 
                                                                      gpon_pwr_internal_data_t *data);
static int                           format_usage                    (char *buf, size_t bufsz);
static int                           format_runtime                  (char *buf, size_t bufsz);
static int                           nl_gb_send_request              (nl_gburst_request_type_t request);
static int                           nl_gb_receive                   (uint64_t *occupancy, uint64_t *ksampling_interval_usec);
static int                           nl_gb_listen                    ();
static int                           nl_gb_terminate                 ();

/************** S T A T I C & G L O B A L  D A T A ****************/
/**
 * @brief 
 */
static ipc_data_t local_data = 
{
    .tid = (pthread_t)-1,
    .pib = 
    {
        .id = -1,
    },
    .state = _BSPS_ACTIVE,
    .stack_size = GPON_ACT_MON_PWM_THR_STACK_SIZE,
    .proprietary = (gpon_pwr_internal_data_t [])
    {
        /* Default Settings  */
        {
            .max_number_of_samples  = DEFAULT_MAX_NUMBER_OF_SAMPLES,
            .sampling_interval_usec = DEFAULT_SAMPLING_INTERVAL_USEC,
        }
    }
};

/**************** I N L I N E  F U N C T I O N S ******************/
/**
 * @brief 
 * @return BOOL 
 */
static inline BOOL is_gpon_ranged(void) 
{
    BCM_Ploam_StateInfo sinf = {0};
    return ((0 == gponCtl_getControlStates(&sinf)) &&
            ((BCM_PLOAM_OSTATE_OPERATION_O5 == sinf.operState) || (BCM_PLOAM_OSTATE_POPUP_O6 == sinf.operState)));
}
/**
 * @brief Get the gpon mon state object
 * @return bcm_system_act_state_t 
 */
static inline bcm_system_act_state_t get_gpon_mon_state() 
{
    return  (TRUE == g_data.do_run) ? 
                ((TRUE == is_gpon_ranged()) ? (local_data.pib.get_mon_state(local_data.pib.id)) : _BSPS_NEUTRAL) : _BSPS_TERMINATE ;
}
/**
 * @brief 
 * @param sleep_indicator 
 * @return BOOL 
 */
static inline BOOL is_gpon_pwm_sleep_mode_supported(BCM_Ploam_Pwm_Local_Indicators sleep_indicator)
{
   BCM_Ploam_PowerManagementParams info;
   return (!gponCtl_getPowerManagementParams(&info)) && (info.mode_conf & sleep_indicator);
}
/**
 * @brief 
 * @param pwm_local_sleep_indicator 
 * @return BOOL 
 */
static inline BOOL is_gpon_pwm_sleep_not_ready(const BCM_Ploam_Pwm_Local_Indicators pwm_local_sleep_indicator)
{
    BCM_Ploam_Pwm_States pwm_state;
    return (((!gponCtl_getPonPwmState(&pwm_state)) && (!IS_SA_ON(pwm_state))) || 
            (FALSE == is_gpon_pwm_sleep_mode_supported(pwm_local_sleep_indicator)));
}
/**/
static inline BOOL is_gpon_sa_on(void)
{
    BCM_Ploam_Pwm_States pwm_state;
    return (((!gponCtl_getPonPwmState(&pwm_state)) && (IS_SA_ON(pwm_state))));
}
/**
 * @brief 
 * @param stack_mode 
 * @return int 
 */
static inline int prelim_pon_cond(BCM_Ploam_StackModeEnum *stack_mode) 
{
    int rc = -1;
    BCM_Ploam_StackMode mode = {0};
    
    if(0 == poll_gpon_stack_mode(&mode, 2 * MSEC_PER_SEC)) 
    {
        switch((BCM_Ploam_StackModeEnum)mode.stackMode) 
        {
            case BCM_PLOAM_MODE_XGPON:
            case BCM_PLOAM_MODE_NGPON2_10G:
            case BCM_PLOAM_MODE_NGPON2_2_5G:
            case BCM_PLOAM_MODE_XGS: 
            case BCM_PLOAM_MODE_GPON:
            case BCM_PLOAM_MODE_HSP_12_5G:
            case BCM_PLOAM_MODE_HSP_25G:
            case BCM_PLOAM_MODE_HSP_50G:
                rc = 0;
                break;
            default:
                break;
        }
        if (stack_mode)
            *stack_mode = mode.stackMode;
    }

    return rc;
}
/**
 * @brief Checks if idle monitoring is possible from ITU-T G.9807 perspective
 * @return BOOL 
 */
static inline BOOL is_gpon_idle_state_allowed() 
{
    BCM_Ploam_Pwm_States pwm_state;

    return ((!gponCtl_getPonPwmState(&pwm_state) && (IS_PWM_SAVING_MODE(pwm_state))));
}
/**
 * @brief Checks if active / idle state monitoring is possible from application perspective
 * @param msd 
 * @return BOOL 
 */
static inline BOOL  is_mon_act_idle_state(mon_state_data_t *msd) 
{
    bcm_system_act_state_t new_state = local_data.pib.get_mon_state(local_data.pib.id);
    BOOL is_mon_act_state = (_BSPS_ACTIVE == new_state);
    BOOL ret = FALSE;

    /**
     * State is changed while monitoring 
     * (switched by the application due to other monitor/s vote/s)
     */
    if (*msd->state ^ new_state) 
    { 
        print_log(DBG, "old state %s (%d), new state %s (%d)", GET_SYSTEM_ACT_STATE_DESC(*msd->state), *msd->state, 
                                                               GET_SYSTEM_ACT_STATE_DESC(new_state), new_state);
        *msd->state = new_state;
    } 
    else if(_IPDSS_OK == *msd->mon_status)
    {
        /*Check if we're ok to keep monitoring */
        if ((((FALSE == is_mon_act_state) && (TRUE == is_gpon_pwm_sleep_not_ready(msd->pwm_local_sleep_indicator))) || 
            (msd->sample_idx < msd->n_samples)) && /* In case the state is idle n_samples do not matter*/
            (TRUE == is_gpon_ranged())) 
        {
            ret = TRUE;
        }
        else if (is_mon_act_state)
        {
            if (is_gpon_sa_on())
            { 
                print_log(DBG, "vote for idle");
                ret = (0 != local_data.pib.notify(_BSPS_IDLE, local_data.pib.id, __SHORT__FILE__NAME__));
            }
            else if (is_gpon_ranged())
            {
                *msd->mon_status = _IPDSS_RETRY_MONITORING;
            }
        }
        else 
        {
            *msd->mon_status = _IPDSS_RETRY_MONITORING;
            print_log(DBG, "vote for active, retry monitor");
            ret = (0 != local_data.pib.notify(_BSPS_ACTIVE, local_data.pib.id, __SHORT__FILE__NAME__));
        }
    }

    return ret;
}
/**
 * @brief 
 * @param mon_status 
 * @param state 
 * @param sample_idx 
 * @param n_samples 
 * @param pwm_local_sleep_indicator 
 * @return BOOL 
 */
static inline BOOL is_keep_monitoring_egress_tm(idlepwrd_status_t *mon_status,
                                      bcm_system_act_state_t *state, 
                                      uint64_t sample_idx, 
                                      uint64_t n_samples, 
                                      BCM_Ploam_Pwm_Local_Indicators pwm_local_sleep_indicator)
{
    return (TRUE == g_data.do_run) && 
           (TRUE == is_mon_act_idle_state(&(mon_state_data_t)
                                           {
                                               .mon_status = mon_status, 
                                               .state = state, 
                                               .sample_idx = sample_idx, 
                                               .n_samples = n_samples, 
                                               .pwm_local_sleep_indicator = pwm_local_sleep_indicator
                                           }));
}
/**
 * @brief Checks if idle state monitoring is possible from application and ko perspective
 * @param rc netlink listener return code: 
 *        < 0  - ko notifier reports Tx activity requiring to exit idle mode, 
 *        >= 0 - periodic listener timeout (ok to stay in idle mode) 
 * @param rc 
 * @param state 
 * @param mon_status 
 * @return BOOL 
 */
static inline BOOL is_mon_gpon_idle_state(const int rc, bcm_system_act_state_t *state, idlepwrd_status_t *mon_status) 
{
    bcm_system_act_state_t new_state = local_data.pib.get_mon_state(local_data.pib.id);
    BOOL ret = FALSE;

    /**
     * State is changed while monitoring 
     * (switched by the application due to other monitor/s vote/s)
     */
    if (*state ^ new_state) 
    {
        print_log(DBG, "old state %s (%d), new state %s (%d)", GET_SYSTEM_ACT_STATE_DESC(*state), *state, 
                                                               GET_SYSTEM_ACT_STATE_DESC(new_state), new_state);
        *state = new_state;
    } 
    else if ((0 >= rc) && 
            (TRUE == g_data.do_run) && 
            (TRUE == is_gpon_idle_state_allowed())) 
    {
        ret = TRUE;
    }
    else 
    {
        if (FALSE == is_gpon_idle_state_allowed())
        {
            *mon_status = _IPDSS_RETRY_MONITORING;
            print_log(TRACE, "retry monitoring");
        }
        print_log(DBG, "Publisher %u, vote for active mode", local_data.pib.id);
        ret = (0 != local_data.pib.notify(_BSPS_ACTIVE, local_data.pib.id, __SHORT__FILE__NAME__));
    }
    return ret;
}
/**
 * @brief Set the default wsleep params object
 * @todo retreive this data from XYponstack K-module
 * @param data 
 * @param stack_mode 
 */
static inline void get_default_sleep_params(gpon_pwr_internal_data_t *data, const BCM_Ploam_StackModeEnum stack_mode) 
{
    switch (stack_mode) 
    {
    case BCM_PLOAM_MODE_GPON:
        data->pwm_local_sleep_indicator = PON_PWM_LOCAL_DOSE_INDICATOR;
        data->wan_tx_rate_threshold     = DFT_GPON_TX_WS_RATE_THRESHOLD_BPS;
        data->wan_tx_burst_threshold    = DFT_GPON_TX_WS_RATE_THRESHOLD_BPS;
        break;
    default:
        data->pwm_local_sleep_indicator = PON_PWM_LOCAL_SLEEP_INDICATOR;
        data->wan_tx_rate_threshold     = DFT_XGS_TX_WS_RATE_THRESHOLD_BPS;
        data->wan_tx_burst_threshold    = DFT_XGS_TX_WS_RATE_THRESHOLD_BPS;
        break;
    }
}
/******************************************************************/
/**************************** A P I *******************************/
/**
 * @brief GPON_PWM implementation init — called by gpon_act_mon.c when
 *        GPON_PWM is defined and is_runtime_gpon() returns TRUE.
 * @param argc 
 * @param argv 
 * @param in
 * @return activity_func_set_t* on success, NULL on error.
 */
activity_func_set_t *gpon_act_mon_pwm_init(int argc, char **argv, void **in) 
{
    activity_func_set_t *fs = NULL;
    BCM_Ploam_StackModeEnum stack_mode;

    print_log(TRACE, "Start");
    if (prelim_pon_cond(&stack_mode)) 
    {
        print_log(ERROR, "Preliminary GPON conditions for %s are not satisfied. Terminating ...", program_name);
    } 
    else if (0 == parse_program_args(argc, argv, stack_mode, (gpon_pwr_internal_data_t *)local_data.proprietary)) 
    {
        static activity_func_set_t api = 
        {   
            .start = start_async_monitor,
            .stop = stop_async_monitor,
            .get_state = get_state,
        };
        fs = &api;
        set_publisher_info_block(&local_data.pib, &(*((ipc_data_t **)in))->pib);
    }

    print_log(TRACE, "End");
    return fs;
}
/**
 * @brief 
 * @param __attribute__ 
 * @return int 
 */
int gpon_act_mon_pwm_finalize(void **in_data __attribute__ ((unused)))
{
    nl_gb_terminate();
    return 0;
}
/**
 * @brief Return a malloc'd usage string for this monitor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *gpon_act_mon_pwm_usage_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_usage, size);
}
/**
 * @brief Return a malloc'd runtime-configuration string for this monitor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *gpon_act_mon_pwm_runtime_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_runtime, size);
}
/********************** C A L L B A C K S *************************/
/**
 * @brief Gpon Tx WAN monitor worker launched asynchronously by start_async_monitor
 * @param in 
 * @return void* 
 */
static void *monitor(void *in) 
{
    idlepwrd_status_t mon_status = _IPDSS_OK;
    int rc;
    gpon_pwr_internal_data_t *mon_data = (gpon_pwr_internal_data_t *)local_data.proprietary;
    bcm_system_act_state_handle_fp bcm_system_act_state_handlers[_BSPS_SIZE + 1] = 
    {
        [_BSPS_IDLE]      = idle_system_state_handler,
        [_BSPS_ACTIVE]    = active_system_state_handler,
        [_BSPS_NEUTRAL]   = neutral_system_state_handler,
        [_BSPS_TERMINATE] = terminate_system_state_handler,
        [_BSPS_ERROR]     = error_system_state_handler,
        [_BSPS_SIZE]      = error_system_state_handler,
    };

    print_log(DBG, "Start");
    /* 
     * Releasing netlink gpon burst ssession in case previous 
     * idlepwrd instance was terminated ungracefully 
     * */
    nl_gb_send_request(_NRT_UNSUBSCRIBE);
    /* Monitor carrusel main loop */
    for (rc = 0; 
            (0 == rc) && (TRUE == g_data.do_run); 
                rc = bcm_system_act_state_handlers[get_gpon_mon_state()](mon_data, &mon_status)) 
        ;

    print_log(DBG, "Exiting Gpon Tx WAN monitor thread...");
    nl_gb_terminate();
    return NULL;
}
/**
 * @brief Launches asynchronous monitor method
 * @note Not thread safe
 * @param in 
 * @return idlepwrd_status_t 
 */
static idlepwrd_status_t start_async_monitor(void *in __attribute__ ((unused))) 
{
    return start_generic_async_worker(&local_data, monitor);
}
/**
 * @brief euthanize all monitor (async) activities
 * @note Not thread safe
 * @return idlepwrd_status_t 
 */
static idlepwrd_status_t stop_async_monitor() 
{
    return stop_generic_async_worker(&local_data);
}
/**
 * @brief Get the state object
 * @return bcm_system_act_state_t 
 */
static bcm_system_act_state_t get_state() 
{
    return get_gpon_mon_state();
}
/***************** S T A T E  H A N D L E R S *********************/
/**
 * @brief Selects what monitoring method should be applied in Idle state
 * @param data 
 * @param mon_status 
 * @return int 
 */
static int idle_system_state_handler(gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status)
{
    uint64_t txq_occupancy = 0;
    uint64_t n_samples = data->max_number_of_samples;
    BCM_Ploam_Pwm_States pwm_state;

    print_log(TRACE, "Monitoring status: %s (%d)", GET_PWR_STATE_STATUS_DESC(*mon_status), *mon_status);
    *mon_status = _IPDSS_OK;
    /**
     * Select monitoring method according to the gpon pwm state
     * @todo Consider adding support to pair of monitors - one to monitor idle active state and another for active state
     * aditional orchestration shall be required
     */
    if (((!gponCtl_getPonPwmState(&pwm_state)) && (!IS_PWM_SAVING_MODE(pwm_state))) ||
        (FALSE == is_gpon_pwm_sleep_mode_supported(data->pwm_local_sleep_indicator)))
    {
        /* Set default K-Sampling-Interval value*/
        gpon_pwr_internal_data_t mon_info =
        {
            .sampling_interval_usec = DFT_TX_WS_RATE_IDLE_STATE_MON_INT_USEC,
            .wan_tx_rate_threshold = data->wan_tx_rate_threshold,
        };

        /* Read up-to-date K-Sampling-Interval*/
        if (0 == nl_gb_send_request(_NRT_GET_PARAMS))
        {
            nl_gb_receive(&txq_occupancy, &mon_info.sampling_interval_usec);
        }
        monitor_egress_tm_loop(data, n_samples, mon_info.sampling_interval_usec, mon_status);
    }
    else
    {
        monitor_mac_tx_fifos(mon_status);
    }

    return 0;
}
/**
 * @brief Selects what monitoring policy should be applied in Active state
 * @param data 
 * @param mon_status 
 * @return int 
 */
static int active_system_state_handler(gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status)
{
    uint64_t n_samples = data->max_number_of_samples;

    print_log(TRACE, "Monitoring status: %s (%d)", GET_PWR_STATE_STATUS_DESC(*mon_status), *mon_status);
    if (_IPDSS_RETRY_MONITORING == *mon_status)
    {
        /* Retry-due-to-failure (e.g.: not in Active-Free state) -> Run 10% of initial samples */
        if (0 != (uint64_t)(ceil((double)(data->max_number_of_samples) / 10.0)))
        {
            n_samples = (uint64_t)(ceil((double)(data->max_number_of_samples) / 10.0));
        }
        print_log(WARNING, "Monitoring again %" PRIu64 " sample%s", n_samples, 1 < n_samples ? "s" : "");
    }
    *mon_status = _IPDSS_OK;
    monitor_egress_tm_loop(data, n_samples, data->sampling_interval_usec, mon_status);

    return 0;
}
/**
 * @brief Neutral state (gpon not ranged) sleep 
 * @param data 
 * @param mon_status 
 * @return int 
 */
static int neutral_system_state_handler(gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status)
{
    print_log(TRACE, "Monitoring status: %s (%d)", GET_PWR_STATE_STATUS_DESC(*mon_status), *mon_status);
    *mon_status = _IPDSS_OK;
    usleep(DEFAULT_POLL_4_OPP_STATE_SLEEP_USEC);

    return 0;
}
/**
 * @brief Monitor termination event handler 
 * @param data 
 * @param mon_status 
 * @return int 
 */
static int terminate_system_state_handler(gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status)
{
    print_log(TRACE, "Monitoring status: %s (%d)", GET_PWR_STATE_STATUS_DESC(*mon_status), *mon_status);
    return -1;
}
/**
 * @brief Monitor error event handler
 * @param data 
 * @param mon_status 
 * @return int 
 */
static int error_system_state_handler(gpon_pwr_internal_data_t *data, idlepwrd_status_t *mon_status)
{
    print_log(TRACE, "Monitoring status: %s (%d)", GET_PWR_STATE_STATUS_DESC(*mon_status), *mon_status);
    return -1;
}
/*************************** H E L P E R S ***********************/
/**
 * @brief Safely reads RDPA port statistics for GPON_ROOT.
 *        Acquires the port object handle, queries statistics, and immediately
 *        releases the reference with thread cancellation disabled.
 *        This ensures that no BDMF reference is held across long sampling intervals
 *        or leaked if the monitoring thread is cancelled.
 * @param[out] stat Pointer to rdpa_port_stat_t structure
 * @return 0 on success, -1 on failure
 */
static int get_gpon_port_stat(rdpa_port_stat_t *stat)
{
    bdmf_object_handle port_obj = 0;
    int rc = -1;
    int oldstate;

    /* Disable cancellation during get/stat/put to guarantee atomic cleanup */
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &oldstate);

    if (0 == rdpa_port_get(GPON_ROOT, &port_obj) && 0 != port_obj)
    {
        if (0 != rdpa_port_stat_get(port_obj, stat))
        {
            print_log(ERROR, "Failed to get RDPA port " GPON_ROOT " statistics");
        }
        else
        {
            rc = 0;
        }
        bdmf_put(port_obj);
    }
    else
    {
        print_log(ERROR, "Failed to open " GPON_ROOT " port");
    }

    pthread_setcancelstate(oldstate, NULL);

    return rc;
}

/**
 * @brief   Monitor GPON Tx traffic for n_samples (if monitor state is active count samples, if idle -> monitor forever) and check IF:
 *               Bitrate avarage is under the IDLE_MODE_THRESHOLD
 *               &&
 *               No burst peak is observed
 *          THEN:
 *               IF  n_samples had passed THEN:
 *                   return goto _IPDS_SWITCH (*out <-LSI)
 *          ELSE:
 *              Restart GPON Tx traffic monitoring i.e: Nullify the counters (avarage bitrate & time-to-monitor)
 * @param data 
 * @param n_samples 
 * @param sampling_interval_usec 
 * @param mon_status 
 */
static void monitor_egress_tm_loop(gpon_pwr_internal_data_t *data, uint64_t n_samples, 
                                   uint64_t sampling_interval_usec, idlepwrd_status_t *mon_status) 
{
    struct timespec st, et;
    rdpa_port_stat_t  stat_start = {0}, stat_end = {0};
    uint64_t sample, sample_idx;
    typeof(((rdpa_port_stat_t*)0)->tx_valid_bytes) su_max = ~0;
    double tx_avg = 0.0, samples_per_sec = (double)USEC_PER_SEC / (double)sampling_interval_usec;
    int rc = 0;

    bcm_system_act_state_t state = local_data.pib.get_mon_state(local_data.pib.id);

    print_log(DBG, "Start calculating Tx WAN traffic average...");
    print_log(TRACE, "number_of_samples %" PRIu64, n_samples);

    clock_gettime(CLOCK_MONOTONIC, &st); 
    if (0 != (rc = get_gpon_port_stat(&stat_start)))
    {
        return;
    }

    for (sample_idx = 0; 
            (0 == rc) && (TRUE == is_keep_monitoring_egress_tm(mon_status, &state, sample_idx, n_samples, data->pwm_local_sleep_indicator)); 
                sample_idx++) 
    {
        clock_gettime(CLOCK_MONOTONIC, &et); 
        /* Processing time compensation */
        usleep(subPosRes(sampling_interval_usec, SUB_TSPEC_USEC(et, st)));
        clock_gettime(CLOCK_MONOTONIC, &st); 
        if (0 != (rc = get_gpon_port_stat(&stat_end)))
        {
            print_log(ERROR, "Failed to get RDPA port " GPON_ROOT " statistics");
        }
        else
        {
            sample = (uint64_t)rolloverDiff(stat_end.tx_valid_bytes, stat_start.tx_valid_bytes, su_max);
            tx_avg = AVG_DBL(tx_avg, sample_idx, sample);
    
            /* Average rate and burst validation */
            if (((uint64_t)(tx_avg * samples_per_sec) >= data->wan_tx_rate_threshold) ||
                ((uint64_t)((double)sample * samples_per_sec) >= data->wan_tx_burst_threshold))
            {
                print_log(WARNING, "Average Rate: %" PRIu64 " Bps, Instant Rate %" PRIu64 " Bps.\n"
                                "cur  %" PRIu64 ",\n"
                                "prev %" PRIu64 ",\n"
                                "samp %" PRIu64 ".\n"
                                "%s",
                                (uint64_t)(tx_avg * samples_per_sec), (uint64_t)((double)sample * samples_per_sec),
                                stat_end.tx_valid_bytes,
                                stat_start.tx_valid_bytes,
                                sample,
                                (_BSPS_ACTIVE == local_data.pib.get_mon_state(local_data.pib.id)) ? "Restart monitoring :-(" : "Waking Up :-)");
    
                if ((_BSPS_ACTIVE == local_data.pib.get_mon_state(local_data.pib.id)) ||
                    (0 != local_data.pib.notify(_BSPS_ACTIVE, local_data.pib.id, __SHORT__FILE__NAME__)))
                {
                    print_log(TRACE, "restart monitoring");
                    *mon_status = _IPDSS_RESTART_MONITORING;
                }
            }
            stat_start.tx_valid_bytes = stat_end.tx_valid_bytes;
        } /* End of if (0 == get_gpon_port_stat(port_obj, &stat_end)) */
    }

    if ((_IPDSS_OK == *mon_status) && (_BSPS_ACTIVE == local_data.pib.get_mon_state(local_data.pib.id))) 
    {
        print_log(DBG, "Average Tx rate %" PRIu64 " Bps", (uint64_t)(tx_avg * samples_per_sec));
    }
}
/**
 * @brief 
 * @todo restore K-Space activity
 * @param mon_status 
 */
static void  monitor_mac_tx_fifos(idlepwrd_status_t *mon_status) 
{
    bcm_system_act_state_t state = local_data.pib.get_mon_state(local_data.pib.id);

    print_log(DBG, "Entering idle mode ....");
    if (0 > nl_gb_send_request(_NRT_SUBSCRIBE)) 
    {
        print_log(ERROR, "Failed to subscribe the process to " GENL_BURST_FAMILY_NAME " notifier");
    } 
    else 
    {
        print_log(DBG, "Start listening to " GENL_BURST_FAMILY_NAME " event ...");
        for (; (TRUE == is_mon_gpon_idle_state(nl_gb_listen(), &state, mon_status)); )
            ;
        nl_gb_send_request(_NRT_UNSUBSCRIBE);
    }
    print_log(DBG, "Exiting idle mode ...");
}
/**
 * @brief Set the maximum number of samples based on the given value and sampling interval.
 * @param val  The value to set the maximum number of samples to.
 * @param ctx  The context to set the maximum number of samples to.
 */
static void set_ttm_traffic(unsigned long long val, void *ctx)
{
    gpon_pwr_internal_data_t *d = (gpon_pwr_internal_data_t *)ctx;
    uint64_t nos;

    if (0 != (nos = (uint64_t)(floor((double)val / (double)d->sampling_interval_usec))))
        d->max_number_of_samples = nos;
}

/* format_usage is generated via the generic macro */
GPC_DEFINE_FORMAT_USAGE(USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST)

/**
 * @brief Format the module runtime-configuration string (snprintf convention).
 * @param buf    Buffer to write into, or NULL for measurement only.
 * @param bufsz  Usable size of buf (ignored when buf is NULL).
 * @return Number of characters that would be written (excl. NUL), or -1 on error.
 */
static int format_runtime(char *buf, size_t bufsz)
{
    gpon_pwr_internal_data_t *data = (gpon_pwr_internal_data_t *)local_data.proprietary;
    unsigned long long ttm_traffic = data->sampling_interval_usec * data->max_number_of_samples;

    return GPC_FORMAT_INFO(buf, bufsz, RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST(*data, ttm_traffic));
}
/**
 * @brief Parses and validates command-line arguments for the GPON activity monitor.
 * @param argc        Argument count.
 * @param argv        Argument vector.
 * @param stack_mode  GPON stack mode used to derive default timing parameters.
 * @param data        Module internal data whose fields are set on success.
 * @return 0 on success, -1 on error.
 */
static int parse_program_args(int argc, char **argv, BCM_Ploam_StackModeEnum stack_mode, gpon_pwr_internal_data_t *data)
{
    const gpc_parse_opt_desc_t descs[] =
    {
        GPC_LOG_LEVEL_OPT_DESC(SHELL_IDLEPWD_LOG_LEVEL_PARAM, tu_log_level),
        {
            .opt_char   = SHELL_TIME_TO_MONITOR_TRAFFIC,
            .min_val    = 0,
            .max_val    = ULLONG_MAX,
            .type       = _GPC_POT_U64,
            .dst        = NULL,
            .setter     = set_ttm_traffic,
            .setter_ctx = data
        },
    };

    get_default_sleep_params(data, stack_mode);
    return gpc_parse_program_args(argc, argv, descs, sizeof(descs) / sizeof(descs[0]));
}
/**
 * @brief Burst Family Netlink session setter wrapper 
 * @param request 
 * @return int 
 */
static int nl_gb_send_request(nl_gburst_request_type_t request) 
{
    return  set_nl_session(&local_data.nl_sock, 
                        (_NRT_SUBSCRIBE == request) ? getpid() : NETLINK_UNSUBSCRIBE_BURST_PID, 
                        GENL_BURST_FAMILY_NAME, 
                        GENL_BURST_MCGRP0_NAME, 
                        GENL_BURST_C_MSG,
                        (const nl_attribute_set_t [2]) 
                        {
                            [0] =
                            {
                                .type  = (_NRT_GET_PARAMS == request) ? NLA_U8                   : __NLA_TYPE_MAX, /* will stop on the 1st element*/
                                .msg   = (_NRT_GET_PARAMS == request) ? GENL_BURST_ATTR_GET_PRMS : GENL_BURST_ATTR_UNSPEC,
                                .value = (_NRT_GET_PARAMS == request) ? (void *)&(BOOL){TRUE}    : NULL
                            },
                            [1] =
                            {
                                .type  = __NLA_TYPE_MAX 
                            } /* End sentinel */
                        });
}
/**
 * @brief Burst Family Netlink response reader wrapper 
 * @param occupancy WAN TX FIFOs occupancy
 * @param ksampling_interval_usec current k-space sampling interval
 * @return int 
 */
static int nl_gb_receive(uint64_t *occupancy, uint64_t *ksampling_interval_usec) 
{
    return read_nl_response(local_data.nl_sock, 
                            &(nl_params_set_t) 
                            {
                                .tb       = (struct nlattr *[GENL_BURST_ATTR_MAX + 1]) {0},
                                .hdr_len  = NLA_HDRLEN,
                                .policy   = genl_burst_policy,
                                .max_type = GENL_BURST_ATTR_MAX,
                                .attr_set = (nl_attribute_set_t [3]) 
                                {
                                    [0] =
                                    {
                                        .type  = NLA_U64, 
                                        .msg   = GENL_BURST_ATTR_STATS, 
                                        .value =  (void *)occupancy,
                                    },
                                    [1] =
                                    {
                                        .type  = NLA_U64, 
                                        .msg   = GENL_BURST_ATTR_SAMP, 
                                        .value =  (void *)ksampling_interval_usec,
                                    },
                                    [2] = 
                                    {
                                        .type  = __NLA_TYPE_MAX 
                                    } /* End sentinel */
                                },
                            });
}
 /**
  * @brief Burst Family Netlink session listener wrapper 
  * @return int 
  */
static int nl_gb_listen() 
{ 
    return wait_4_nl_notification(local_data.nl_sock, (void **){NULL});
}
 /**
  * @brief 
  * @return int 
  */
static int nl_gb_terminate() 
{
    if(NULL != local_data.nl_sock) 
    {
         nl_gb_send_request(_NRT_UNSUBSCRIBE);
         clean_nl(&local_data.nl_sock);
    }
    return 0;
}
