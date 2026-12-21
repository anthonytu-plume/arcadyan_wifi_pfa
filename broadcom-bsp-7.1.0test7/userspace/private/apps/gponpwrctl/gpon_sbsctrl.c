/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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
 * @file gpon_sbsctrl.c
 * @author 
 * @brief GPON (ITU-T G.984, Annex E) & XGS (ITU-T G.9807, Annex C.16) Power Control Utility.
 * @date 2023-03-06
 */
/************** V E R S I O N  D E S C R I P T I O N  *************
 * Version  Description
 *
 * 0.0.1      Initial release
 * 0.0.2      Integrated NETLINK FAMILY socket
 * 0.0.3      Performance optimizations
 * 0.1.0      ITU-T G.984.3, Annex E support
 * 0.1.1      Optimize pthread stack sizes to reduce memory footprint
******************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <pthread.h>
#include <poll.h>
#include <limits.h>
#include <sys/file.h>
#include <inttypes.h>

#include <netlink/genl/ctrl.h>

#include "rdpa_user.h"
#include "gponctl_api.h"
#include "gpsm_api.h"
#include "tmctl_bdmf_rdpa.h"
#include "enet_defs.h"
#include "bcm_ploam_api.h"

/************** M A C R O S  &  D E F I N I T I O N S *************/
#define GPC_VERSION                         "0.1.1"
#define RELEASE_STRING                      "Released: " __DATE__ ", " __TIME__ ", Version: " GPC_VERSION



#define DEFAULT_TX_0_PKT_CHECKS_NUM         30000L
#define DEFAULT_SLEEP_BTW_PKT_CHECKS_USEC   100L
#define DEFAULT_PWM_EVENT_POLL_TIMEOUT_MSEC 100L

#define IS_VALID_STRTOL(val, str, endptr) \
    !((ERANGE == errno && (LONG_MAX == (val) || LONG_MIN == (val))) || ((endptr) == (str)))

#define SHELL_LOG_LEVEL_PARAM               "l"
#define SHELL_VERSION_PARAM                 "v"
#define SHELL_HELP_PARAM                    "h"
#define SHELL_RETRIES_NUM_PARAM             "c"
#define SHELL_RETRY_DURATION_PARAM          "t"
#define SHELL_LSI_PARAM                     "s"

#define SHELL_PARAMS \
    SHELL_LOG_LEVEL_PARAM ":" \
    SHELL_RETRIES_NUM_PARAM ":" \
    SHELL_RETRY_DURATION_PARAM ":" \
    SHELL_LSI_PARAM ":" \
    SHELL_VERSION_PARAM "" \
    SHELL_HELP_PARAM

#define SLOW_PATH_TX_PKT_LISTENER_THR_STACK_SIZE (256 * 1024)
#define GTX_PWR_MODE_CHANGER_THR_STACK_SIZE      (256 * 1024)
#define PWR_ZERO_TX_PKT_COUNTER_THR_STACK_SIZE   (512 * 1024)

/****************** T Y P E S  D E F I N I T I O N ****************/
typedef enum {

    _GPMS_IGNORE                            = 0,
    _GPMS_NOT_O5                            = 1, /*Any state different from O5.*/
    _GPMS_O5                                = ((_GPMS_NOT_O5) << 1)           ,
    _GPMS_SA_ON                             = ((_GPMS_O5 << 1) | _GPMS_O5)    ,
    _GPSM_LSI_ON                            = ((_GPMS_O5 << 2) | _GPMS_SA_ON) ,
    _GPSM_SP_PKT_ON                         = ((_GPMS_O5 << 3) | _GPSM_LSI_ON),
    _GPSM_LWI_ON                            = ((_GPMS_O5 << 4) | _GPMS_SA_ON) ,
    _GPMS_SA_OFF                            = ((_GPMS_O5 << 5) | _GPMS_O5)    ,
    _GPSM_SP_PKT_WAIT                       = ((_GPMS_O5 << 6) | _GPMS_SA_ON) ,
    _GPSM_ZERO_PKT_WAIT                     = ((_GPMS_O5 << 7) | _GPMS_SA_ON) ,
    _GPSM_END /* End sentinel */
} gponpwrctl_states_t;

typedef enum {

    _GPLT_SLOW_PATH_PKT_LISTENER            = 0,
    _GPLT_TX_PWR_MODE_CHANGER                  ,
    _GPLT_ZERO_TX_PKT_COUNTER                  ,
    _GPLT_SIZE /* End sentinel */
} gponpwrctl_listener_types_t;

/** Max number of gponpwrctl_states_t values a single listener waits on (TX power changer has the most). */
#define GPLT_WAKE_STATES_MAX                5U

typedef void * (*thread_worker_t)(void *);

typedef struct {

    thread_worker_t                 worker;
    pthread_t                       id;
    int                             rc;
    pthread_cond_t                  cond;
    unsigned                        wake_state_count;
    gponpwrctl_states_t             wake_states[GPLT_WAKE_STATES_MAX];
    size_t                          stack_size;
} thread_container_t;

/************** F O R W A R D  D E C L A R A T I O N S ************/
static void       print_usage                       (const char *name);
static void       print_version                     (const char *name);

static int        prelim_pon_cond                   (BCM_Ploam_StackModeEnum *stack_mode);
#ifdef ALL_GPON_LSIS_SUPPORTED
static BOOL       validate_lsi                      (const long val, const BCM_Ploam_StackModeEnum *stack_mode);
#endif /* ALL_GPON_LSIS_SUPPORTED */
static int        parse_program_args                (int argc, char **argv, const BCM_Ploam_StackModeEnum *stack_mode);

static void       sig_term_handler                  (int signal);

static int        init_ipc                          ();
static void       clean_ipc                         ();

static void       *slow_path_tx_pkt_listener        (void *data);
static void       *gtx_pwr_mode_changer             (void *data);
static void       *pwr_zero_tx_pkt_counter          (void *data);
static void       wait_for_event                    (thread_container_t *ctx);

/*********************** S T A T I C  D A T A *********************/
static uint64_t                         zero_pkt_2_check          = DEFAULT_TX_0_PKT_CHECKS_NUM;
static uint64_t                         sleep_btw_pkt_check_usec  = DEFAULT_SLEEP_BTW_PKT_CHECKS_USEC;

static BOOL                             proc_do_run               = TRUE;
static gponpwrctl_states_t              current_state             = _GPMS_NOT_O5;

static BCM_Ploam_PowerManagementParams  pwm_info                  = {0};
static BCM_Ploam_Pwm_Local_Indicators   pwm_local_sleep_indicator;

static struct nl_sock                   *nl_sock                  = NULL;

static int                              pid_file                  = -1;

static pthread_mutex_t                  opr_mutex;  
static thread_container_t               listeners[_GPLT_SIZE]     = {
    [_GPLT_SLOW_PATH_PKT_LISTENER] = {
        .worker = slow_path_tx_pkt_listener,
        .id = (pthread_t)-1,
        .rc = -1,
        .wake_state_count = 1U,
        .wake_states = { _GPSM_SP_PKT_WAIT },
        .stack_size = SLOW_PATH_TX_PKT_LISTENER_THR_STACK_SIZE,
    },
    [_GPLT_TX_PWR_MODE_CHANGER] = {
        .worker = gtx_pwr_mode_changer,
        .id = (pthread_t)-1,
        .rc = -1,
        .wake_state_count = 5U,
        .wake_states = {
            _GPMS_SA_OFF,
            _GPMS_O5,
            _GPMS_NOT_O5,
            _GPSM_LSI_ON,
            _GPSM_SP_PKT_ON,
        },
        .stack_size = GTX_PWR_MODE_CHANGER_THR_STACK_SIZE,
    },
    [_GPLT_ZERO_TX_PKT_COUNTER] = {
        .worker = pwr_zero_tx_pkt_counter,
        .id = (pthread_t)-1,
        .rc = -1,
        .wake_state_count = 1U,
        .wake_states = { _GPSM_ZERO_PKT_WAIT },
        .stack_size = PWR_ZERO_TX_PKT_COUNTER_THR_STACK_SIZE,
    },
};
char                                    program_name[256]         = {0};
/******************* I N L I N E  F U N C T I O N S ***************/
/**
 * @brief convert timespec (seconds & nseconds) pair to miroseconds
 * @param tv_sec 
 * @param tv_nsec 
 * @return long 
 */
static inline long convert_2_usec(long tv_sec, long tv_nsec) {

    return (tv_sec * USEC_PER_SEC) + (tv_nsec / NSEC_PER_USEC);
}
/**
 * @brief calculate time difference in microseconds from a star & end timspec pair
 * @param start 
 * @param end 
 * @return long 
 */
static inline long diff_tm_usec(struct timespec *start, struct timespec *end) {

    return convert_2_usec(end->tv_sec - start->tv_sec, end->tv_nsec - start->tv_nsec);
}
/**
 * @brief matches string represntation of gponpwrctl_states_t
 * @note since gponpwrctl_states_t enties are not monotonic have to use either b or linear search
 * @param state 
 * @return string state representation
 */
static inline char *get_gponpwrctl_state(const gponpwrctl_states_t state) {

    typedef struct {
        gponpwrctl_states_t state;
        const char *state_display;
    } state_pair;

    static const state_pair states_names[] = {
        {.state = _GPMS_IGNORE,        .state_display = "IGNORE"},
        {.state = _GPMS_NOT_O5,        .state_display = "NON OPERATIONAL STATE"},
        {.state = _GPMS_O5,            .state_display = "OPERATIONAL STATE(O5)"},
        {.state = _GPMS_SA_ON,         .state_display = "SA(ON) HANDLING"},
        {.state = _GPSM_LSI_ON,        .state_display = "LSI HANDLING"},
        {.state = _GPSM_SP_PKT_ON,     .state_display = "SLOW PATH PACKET DETECTED HANDLING"},
        {.state = _GPSM_LWI_ON,        .state_display = "LWI HANDLING"},
        {.state = _GPMS_SA_OFF,        .state_display = "SA(OFF) HANDLING"}, 
        {.state = _GPSM_SP_PKT_WAIT,   .state_display = "SLOW PATH PACKET WAIT"},
        {.state = _GPSM_ZERO_PKT_WAIT, .state_display = "ZERO PACKET WAIT"}
    };
    char *state_name = NULL;
    unsigned idx = 0;

    for (;NULL == state_name && idx < (sizeof(states_names) / sizeof(states_names[0])); idx++) {

        if (states_names[idx].state == state) {

            state_name = (char *)states_names[idx].state_display;
        }
    }

    return state_name;
}
/** 
 * @brief reads bcm_ploam events along with gpon sm states and translates those to gponpwrctl_states_t
 * @return
 */
static inline gponpwrctl_states_t get_gpon_event()
{
    BCM_Ploam_EventStatusInfo esi;
    gponpwrctl_states_t state = _GPMS_NOT_O5;

    if (0 == gponCtl_getEventStatus(&esi)) {

        if (BCM_PLOAM_EVENT_SA_ON == (esi.eventBitmap & BCM_PLOAM_EVENT_SA_ON)) {

            print_log(DBG, ">>>>> SA (ON) <<<<<");
            state = _GPMS_SA_ON;
        } else if (BCM_PLOAM_EVENT_SA_OFF == (esi.eventBitmap & BCM_PLOAM_EVENT_SA_OFF)) {

            print_log(DBG, "<<<<< SA (OFF) >>>>>");
            state = _GPMS_SA_OFF;
        } else if (BCM_PLOAM_EVENT_GEM_STATE_CHANGE == (esi.eventBitmap & BCM_PLOAM_EVENT_GEM_STATE_CHANGE)) {

            BCM_Ploam_StateInfo stif;

            if ((0 == gponCtl_getControlStates(&stif)) && 
                (BCM_PLOAM_OSTATE_OPERATION_O5 == stif.operState)) {
                
                print_log(DBG, "~~~~~ O5 ~~~~~");
                state = _GPMS_O5;
           }
        } else {

            print_log(TRACE, "Ignored event %04X", esi.eventBitmap);
            state = _GPMS_IGNORE;
        }
    } else {

        print_log(ERROR, "Failed to get event status");
    }

    return state;
}
/**
 * @brief Checks if the current state is one of the wake states for the listener
 * @param st 
 * @param ctx 
 * @return 
 */
static BOOL listener_state_ready(gponpwrctl_states_t st, const thread_container_t *ctx)
{
    unsigned j;

    for (j = 0; j < ctx->wake_state_count; j++) {

        if (st == ctx->wake_states[j]) {

            return TRUE;
        }
    }

    return FALSE;
}
/**
 * @brief Block on @a ctx->cond until @a current_state matches this listener's interest or shutdown.
 * @param ctx listener thread container (same pointer as worker arg)
 */
static void wait_for_event(thread_container_t *ctx)
{
    pthread_mutex_lock(&opr_mutex);
    print_log(DBG, "Before cond wait...");
    while ((TRUE == proc_do_run) && !listener_state_ready(current_state, ctx)) {

        pthread_cond_wait(&ctx->cond, &opr_mutex);
    }
    print_log(DBG, "Waking up...");
    pthread_mutex_unlock(&opr_mutex);
}
/** 
 * @brief notifies the resource synchronized on cond that gpon state has changed
 * @param state 
 * @param cond
 * @note  if state and current_state are equal cond will not be notified
 */
static inline void notify_event_on_change(const gponpwrctl_states_t state, pthread_cond_t *cond)
{
    pthread_mutex_lock(&opr_mutex);

    if (state != current_state ) {

        print_log(DBG, "Changing state from '%s' (0x%04X) to '%s' (0x%04X)", 
                        get_gponpwrctl_state(current_state), current_state,
                        get_gponpwrctl_state(state), state);
        current_state = state;
        print_log(DBG, "Sending cond signal");
        pthread_cond_signal(cond);
    } else {

        print_log(DBG, "Current state '%s' (0x%04X) is not changed, event is ignored", 
                        get_gponpwrctl_state(current_state), current_state);
    }

    pthread_mutex_unlock(&opr_mutex);
}
/**
 * @brief checks if gpon is in 'SA(ON) state' - state where PWM operations may be performed
 * @return 
 */
static inline BOOL may_operate_tx_sm()
{
    BOOL rc;

    pthread_mutex_lock(&opr_mutex);
    rc = (TRUE == proc_do_run) && (_GPMS_SA_ON == (current_state & _GPMS_SA_ON));
    pthread_mutex_unlock(&opr_mutex);

    return rc;
}
/**
 * @brief tests particular bits in current_state bitmap - basically needed to get if we're in SA(ON)
 * @param state 
 * @return
 */
static inline gponpwrctl_states_t test_state_bits(const gponpwrctl_states_t state)
{
    gponpwrctl_states_t res;

    pthread_mutex_lock(&opr_mutex);
    res = (current_state & state);
    pthread_mutex_unlock(&opr_mutex);

    return res;
}
/**
 * @brief check if number of checks for 'zero' tx packets is exceeded
 * @param port_obj 
 * @param prev_stat 
 * @param pkt_check_cnt 
 * @return BOOL 
 */
static inline BOOL is_report_no_tx_pkts(bdmf_object_handle *port_obj, 
                                        rdpa_port_stat_t   *prev_stat, 
                                        uint64_t           *pkt_check_cnt)
{
    BOOL rc = FALSE;
    rdpa_port_stat_t  pstat = {0};
    BCM_Ploam_Pwm_States pwm_state = PON_PWM_STATE_ACTIVE_HELD;

    if ((0 == rdpa_port_stat_get(*port_obj, &pstat)) &&
        (0 == (pstat.tx_valid_bytes - prev_stat->tx_valid_bytes))) {

        /* Do not leave this loop until the number of retries is exhausted,
        BUT also not before THOLD timeout is expired */
        (*pkt_check_cnt)++;
        rc = (zero_pkt_2_check <= *pkt_check_cnt) && 
             (0 == gponCtl_getPonPwmState(&pwm_state)) && 
             (PON_PWM_STATE_ACTIVE_FREE == pwm_state);
    } else {

        *pkt_check_cnt = 0;
    }

    prev_stat->tx_valid_bytes = pstat.tx_valid_bytes;

    return rc;
}
/**
 * @brief converts string to long and validates the value
 * @param[o] val 
 * @param[i] line 
 * @return 
 */
static inline BOOL read_strtol(long *val, const char *line) 
{
    BOOL rc  = FALSE;

    if ((NULL != val) && (NULL != line)) {
        char *pend;

        *val  = strtol(line, &pend, 0);
        rc = IS_VALID_STRTOL(*val, line, pend);
    }

    return rc;
}

/**
 * @brief checks whether activation of power saving mode basic condition is staisfied
 * @return BOOL 
 */
static inline BOOL is_pwr_save_mode_basic_cond()
{
    BCM_Ploam_Pwm_States pwm_state = PON_PWM_STATE_ACTIVE_HELD;

    return  ((_GPSM_ZERO_PKT_WAIT       != test_state_bits(_GPSM_ZERO_PKT_WAIT)) &&
             (_GPSM_LSI_ON              != test_state_bits(_GPSM_LSI_ON))        &&
             (0                         == gponCtl_getPonPwmState(&pwm_state))   &&
             (PON_PWM_STATE_ACTIVE_FREE == pwm_state));
}

/******************************* M A I N **************************/
/**
 * @brief main thread, polls for gpon sm (global) events and manages sub mng threads
 * @param[i] argc 
 * @param[i] argv 
 * @return 
 */
int main (int argc, char **argv) 
{
    int rc = EXIT_FAILURE; /* Assuming failure */
    struct pollfd pfd;
    int poll_tmo_msec = DEFAULT_PWM_EVENT_POLL_TIMEOUT_MSEC;
    BCM_Ploam_StackModeEnum stack_mode;

    strncpy(program_name, get_postfix(argv[0], '/'),
                          sizeof(program_name) - 1);

    if (-1== (pid_file = lock_process(program_name))) {

        print_log(ERROR, "Another instance of %s application is already running.", program_name);
        return rc;
    }

    if(prelim_pon_cond(&stack_mode)) {

        print_log(ERROR, "Preliminary condition for %s is not satisfied. Terminating ...", program_name);
        return rc;
    }

    pwm_local_sleep_indicator = (BCM_PLOAM_MODE_GPON == stack_mode) ? PON_PWM_LOCAL_DOSE_INDICATOR : PON_PWM_LOCAL_SLEEP_INDICATOR;

    /* Parse cli params */
    if (-1 == parse_program_args(argc, argv, &stack_mode)) {

        print_usage(program_name);
        return rc;
    }

    /* Termination handlers registration */
    register_signal_handlers((signal_hnd_t []) {
                            {.sig_type = SIGTERM, .signal_handler = sig_term_handler},
                            {.sig_type = SIGINT,  .signal_handler = sig_term_handler},
                            {.sig_type = SIGSEGV, .signal_handler = sig_term_handler},
                            {.sig_type = SIGFPE,  .signal_handler = sig_term_handler},
                            {.sig_type = SIGILL,  .signal_handler = sig_term_handler}
                        }, 5);

    if (0 != gponCtl_getPowerManagementParams(&pwm_info)) {

        /* This is not considered an error because PWM Parameters may be set during sojourn in O5 state*/
        print_log(WARNING, "Failed to retrive PWM params");
    } else if (0 == pwm_info.ihold) {

        print_log(WARNING, "ONU PWM parameters are not syncronized with OLT PWM parameters");
    }

    if (-1 == init_ipc()) {

        return rc;
    }

    /* GPON Events mechanism initialization */
    if (-1 == (pfd.fd = open(BCM_PLOAM_DEVICE_NAME_PATH, O_RDONLY | O_CLOEXEC | O_NONBLOCK))) {

        print_log(ERROR, "Failed to open %s device, reason: %s. Terminating ...", 
            BCM_PLOAM_DEVICE_NAME_PATH, strerror(errno));
        return rc;
    }
    pfd.events = POLLIN | POLLRDNORM;

    /* GPON Events Listening Loop */
    for ( ;TRUE == proc_do_run; ) {

        if ((0 < poll(&pfd, 1, poll_tmo_msec)) && 
            (pfd.revents == pfd.events)) {

            switch (get_gpon_event()) {
            case _GPMS_SA_ON:
                /* Each time ONU enters 'SA (ON) state' there was a possibility of being reconfigured, 
                hence, this is the place to recheck & update the power management parameters */
                if ((_GPMS_SA_ON != test_state_bits(_GPMS_SA_ON)) &&
                    (0 != gponCtl_getPowerManagementParams(&pwm_info))) {

                    print_log(ERROR, "Failed to read PWM params");
                }
                notify_event_on_change(_GPSM_ZERO_PKT_WAIT, &listeners[_GPLT_ZERO_TX_PKT_COUNTER].cond);
                break;
            case _GPMS_SA_OFF:
                notify_event_on_change(_GPMS_SA_OFF, &listeners[_GPLT_TX_PWR_MODE_CHANGER].cond);
                break;
            case _GPMS_O5:
                notify_event_on_change(_GPMS_O5, &listeners[_GPLT_TX_PWR_MODE_CHANGER].cond);
                break;
            case _GPMS_NOT_O5:
                notify_event_on_change(_GPMS_NOT_O5, &listeners[_GPLT_TX_PWR_MODE_CHANGER].cond);
                break;
            default: /* Ignored events sink */
                break;
            }
        } else if (TRUE == is_pwr_save_mode_basic_cond()) {

            print_log(DBG, "'Active Free' PWM state is detected, activating without polling.");
            notify_event_on_change(_GPSM_ZERO_PKT_WAIT, &listeners[_GPLT_ZERO_TX_PKT_COUNTER].cond);
        }
    }

    if (-1 != pfd.fd) {

        close(pfd.fd);
    }
    clean_ipc();
    rc = EXIT_SUCCESS;

    return rc;
}

/**************************** H E L P E R S ***********************/
/**
 * @brief prints usage for this app
 * @param[i] name 
 */
static void print_usage(const char *name)
{
    printf("usage: %s [-" SHELL_PARAMS "]\n", name);
    printf("\n"
           "   -" SHELL_LOG_LEVEL_PARAM       ":        log level: {0 - ERROR, 1 - WARNING, 2 - INFO , 3 - DEBUG, 4 - TRACE}. Default: %u.\n"
           "   -" SHELL_RETRIES_NUM_PARAM     ":        number of empty tx packets checks to perform until a decision \n"
           "              to set the gpon/xgs power saving mode on is taken. Default: %" PRIu64 ".\n"
           "   -" SHELL_RETRY_DURATION_PARAM  ":        timeout between tx packets checks in usecs. Default: %" PRIu64 " usec.\n"
#ifdef ALL_GPON_LSIS_SUPPORTED
           "   -" SHELL_LSI_PARAM             ":        local sleep indicator type: {1 - LDI, 2 - LSI, 4 - LPI} to apply. Defaults: GPON: %u, XGS: %u\n"
#endif /* ALL_GPON_LSIS_SUPPORTED */
           "   -" SHELL_VERSION_PARAM         ":        print %s utility version.\n"
           "   -" SHELL_HELP_PARAM            ":        print this help.\n\n"
           "\n", 
           tu_log_level, 
           zero_pkt_2_check, 
           sleep_btw_pkt_check_usec,
#ifdef ALL_GPON_LSIS_SUPPORTED
           PON_PWM_LOCAL_DOSE_INDICATOR, PON_PWM_LOCAL_SLEEP_INDICATOR,//pwm_local_sleep_indicator, 
#endif /* ALL_GPON_LSIS_SUPPORTED */
           name);
}

/**
 * @brief prints version and release date of this app
 * @param name 
 */
static void print_version(const char *name)
{

    printf("%s: %s\n", name, RELEASE_STRING);
}
/**
 * @brief 
 * @param stack_mode 
 * @return int 
 */
static inline int prelim_pon_cond(BCM_Ploam_StackModeEnum *stack_mode) {

    int rc = -1;
    BCM_Ploam_StackMode mode = {0};

    if(0 == gponCtl_getStackMode(&mode)) {

        switch((BCM_Ploam_StackModeEnum)mode.stackMode) {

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
#ifdef ALL_GPON_LSIS_SUPPORTED
/**
 * @brief Validates whether val belongs to legal (G.984) Local Sleep Indicators set,
 *        In case it does checks against additional specs (e.g. G.9807) if required
 * @param[i] val 
 * @param[i] stack_mode 
 * @return BOOL TRUE - passed validation, FALSE - otherwise
 */
static BOOL validate_lsi(const long val, const BCM_Ploam_StackModeEnum *stack_mode)
{
    static const BCM_Ploam_Pwm_Local_Indicators valid_lsi_list[] = {

        PON_PWM_LOCAL_DOSE_INDICATOR,
        PON_PWM_LOCAL_SLEEP_INDICATOR,
        PON_PWM_LOCAL_LOW_POWER_INDICATOR
    };

    BOOL rc = FALSE;
    int i;
    for(i = 0; (FALSE == rc) && (i < sizeof(valid_lsi_list) / sizeof(BCM_Ploam_Pwm_Local_Indicators)); i++) {

        rc = ((BCM_Ploam_Pwm_Local_Indicators)val == valid_lsi_list[i]);
    }

    if ((TRUE == rc) && (stack_mode)) {

        switch(*stack_mode) {
            case BCM_PLOAM_MODE_XGPON:
            case BCM_PLOAM_MODE_NGPON2_10G:
            case BCM_PLOAM_MODE_NGPON2_2_5G:
            case BCM_PLOAM_MODE_XGS:
                /* G.9807, Annex C.16, Table C.16-3 – XGS-PON ONU state machine inputs, Local events row - only LSI (0x02) is kosher*/
                rc = ((BCM_Ploam_Pwm_Local_Indicators)val == PON_PWM_LOCAL_SLEEP_INDICATOR);
            break;
            case BCM_PLOAM_MODE_GPON:
                /* G.984, Annex E, Table E.3 – ONU state machine inputs, Local events row - all 3 sleep indicators (LDI, LSI, LPI) are kosher */
            break;
            default:/* shleikes */
                rc = FALSE;
            break;
        }
    }

    return rc;
}
#endif /* ALL_GPON_LSIS_SUPPORTED */
/**
 * @brief parses shell command line args
 * @param argc
 * @param argv 
 */
static int parse_program_args(int argc, char **argv, const BCM_Ploam_StackModeEnum *stack_mode) 
{

    int c = 0, rc = 0;
    long tmp;

    while ((-1 != rc) && 
           (-1 != (c = getopt(argc, argv, SHELL_PARAMS)))) {

        switch (c) {
        case 'l':
            if ((TRUE == read_strtol(&tmp, optarg)) && 
                (_GPC_LL_ERROR <= tmp) && 
                (_GPC_LL_ALL > tmp)) {

                tu_log_level = (gpc_log_level_t)tmp;
            }
            break;
        case 'c':
            if ((TRUE == read_strtol(&tmp, optarg)) && (0 < tmp)) {

                zero_pkt_2_check = (uint64_t)tmp;
            }
            break;
        case 't':
            if ((TRUE == read_strtol(&tmp, optarg)) && (0 < tmp)) {

                sleep_btw_pkt_check_usec = (uint64_t)tmp;
            }
            break;
#ifdef ALL_GPON_LSIS_SUPPORTED
        case 's':
            if ((TRUE == read_strtol(&tmp, optarg)) && 
                (TRUE == validate_lsi(tmp, stack_mode))) {

                pwm_local_sleep_indicator = (BCM_Ploam_Pwm_Local_Indicators)tmp;
            }
            break;
#endif /* ALL_GPON_LSIS_SUPPORTED */
        case 'v' :
            print_version(program_name);
            exit(EXIT_SUCCESS);
            break;
        case 'h' :
            print_usage(program_name);
            exit(EXIT_SUCCESS);
        case '?':
            print_log(ERROR, "Option -%c requires an argument.", optopt);
            rc = -1;
            break;
        default:
            print_log(ERROR, "Invalid argument %c.", c);
            rc = -1;
            break;
        }
    }
    print_log(INFO, "\n%s Application Params:\n\tLog Level: %u" \
                    "\n\tMinimum empty packets to count before turning Tx off: %" PRIu64 \
                    "\n\tInterval between empty packets check in usec: %" PRIu64 \
                    "\n\tLocal sleep indicator type: %u", 
                        program_name,
                        tu_log_level, zero_pkt_2_check, sleep_btw_pkt_check_usec, pwm_local_sleep_indicator);

    return rc;
}
/**
 * @brief handles termination signals 
 * @param signal 
 */
static void sig_term_handler(int signal)
{
    int rc = EXIT_SUCCESS;

    print_log (INFO, "Got signal %d, terminating ...", signal);

    switch(signal)
    {
        case SIGTERM:
        case SIGINT:
        /* Go gracefully */
        break;
        case SIGSEGV:
        case SIGFPE:
        case SIGILL:
        /* Go ungracefully */
            proc_do_run = FALSE;
            rc = EXIT_FAILURE;
        break;
        default:
        break;
    }
    if (EXIT_SUCCESS != rc) {

        BCM_Ploam_Pwm_States pwm_state;
        char buff[NLMSG_SPACE(0)] = {0};

        print_log(WARNING, "Terminating through the handler with code %d.", rc);
        /* Minimum mandatory cleaning */
        if ((0 == gponCtl_getPonPwmState(&pwm_state)) &&
            IS_PWM_SAVING_MODE(pwm_state)) {
        
            gponCtl_setGponPwmLocalIndicator(&(BCM_Ploam_Pwm_Local_Indicators){PON_PWM_LOCAL_WAKE_INDICATOR});
        }
        set_nl_session(&nl_sock, NETLINK_UNSUBSCTIBE_GPC_PID,
                       GENL_GPC_FAMILY_NAME, GENL_GPC_MCGRP0_NAME, GENL_GPC_C_MSG, 
                       (const nl_attribute_set_t[]){
                                [0] = {.type = NLA_STRING, .msg = GENL_GPC_ATTR_MSG, .value =  (void *)buff},
                                [1] = {.type = __NLA_TYPE_MAX}  /* End sentinel */
                       });
        exit(rc);
    } else {

        clean_ipc();
    }
}
/**
 * @brief initializes socket/s, mutex/es, cond variables and launches threads
 * @return
 */
static int init_ipc()
{
    int rc = 0;
    unsigned i;

    pthread_mutex_init(&opr_mutex, NULL);
    for (i = 0; (0 == rc) && (i < sizeof(listeners) / sizeof(listeners[0])); i++)
    {
        pthread_attr_t attr;
        int err = 0;

        if (0 <= (err = set_pthread_stack_size_attr(listeners[i].stack_size, &attr)))
        {
            if (0 != (listeners[i].rc = pthread_create(&listeners[i].id, (0 == err) ? &attr : NULL, listeners[i].worker, &listeners[i])))
            {
                print_log(ERROR, "Failed to launch listener thread no. %d, reason: %s.", i, strerror(listeners[i].rc));
                rc = listeners[i].rc;
            }
            else
            {
                pthread_cond_init(&listeners[i].cond, NULL);
            }
        }
        else
        {
            rc = err;
        }

        if (0 == err)
        {
            pthread_attr_destroy(&attr);
        }
    }

    return rc;
}
/**
 * @brief closes socket/s, destroys mutex/es & cond variables, joins threads
 */
static void clean_ipc()
{
    unsigned i;
    
    proc_do_run = FALSE;
    pthread_mutex_unlock(&opr_mutex);
    for (i = 0; i < sizeof(listeners) / sizeof(listeners[0]);i++) {

        if (0 == listeners[i].rc) {
            /* Release the thread worker in case it's syncronized on cond */
            pthread_cond_signal(&listeners[i].cond);
            listeners[i].rc = pthread_join(listeners[i].id, NULL);
            pthread_cond_destroy(&listeners[i].cond);
        }
    }

    pthread_mutex_destroy(&opr_mutex);
    clean_nl(&nl_sock);
    unlock_process(&pid_file, program_name);
}

/************************** L I S T E N E R S *********************/
/**
 * @brief thread worker, waits until triggered by gtx_pwr_mode_changer and 
 * notifies when first tx packet is discovered
 * @param data 
 * @return
 */
static void *slow_path_tx_pkt_listener(void *data)
{

    int rc = -1;

    print_log(DBG, "Start");
    for (; TRUE == proc_do_run;) {

        wait_for_event((thread_container_t *)data);
        rc = -1;
        
        if (TRUE == may_operate_tx_sm()) {

            struct timespec start_ts;
            char buff[NLMSG_SPACE(0)] = {0};

            clock_gettime(CLOCK_MONOTONIC, &start_ts);
            /* subscribe to gpon_drv tx packets*/
            if (0 > set_nl_session(&nl_sock, getpid(), 
                                  GENL_GPC_FAMILY_NAME, GENL_GPC_MCGRP0_NAME, GENL_GPC_C_MSG, 
                                  (const nl_attribute_set_t[]){
                                        [0] = {.type = NLA_STRING, .msg = GENL_GPC_ATTR_MSG, .value =  (void *)buff},
                                        [1] = {.type = __NLA_TYPE_MAX}  /* End sentinel */
                                  })) {

                print_log(ERROR, "Failed to subscribe the process to gpon Tx packet slow path notifier");
            } else {

                print_log(DBG, "Start listening to Tx packets ...");
                for (; (0 >= rc) && (TRUE == may_operate_tx_sm()); rc = wait_4_nl_notification(nl_sock, (void **)&buff))
                    ;
            }
            if ((0 <= rc) && (_GPMS_SA_ON == (test_state_bits(_GPMS_SA_ON)))) {

                struct timespec fin_ts;

                clock_gettime(CLOCK_MONOTONIC, &fin_ts);
                print_log(DBG, "Tx slow path packet is detected after " __TIME_FORMAT__ \
                               " usec. Sending event to turn the gpon Tx interface on ...",
                               PARSE_USEC(diff_tm_usec(&start_ts, &fin_ts)));
                notify_event_on_change(_GPSM_SP_PKT_ON, &listeners[_GPLT_TX_PWR_MODE_CHANGER].cond);
            } 
            /* unsubscribe  */
            set_nl_session(&nl_sock, NETLINK_UNSUBSCTIBE_GPC_PID, GENL_GPC_FAMILY_NAME, 
                           GENL_GPC_MCGRP0_NAME, GENL_GPC_C_MSG, 
                           (const nl_attribute_set_t[]) {
                                [0] = {.type = NLA_STRING, .msg = GENL_GPC_ATTR_MSG, .value =  (void *)buff},
                                [1] = {.type = __NLA_TYPE_MAX}  /* End sentinel */
                            });
        }
    }

    print_log(DBG, "Exit");

    return NULL;
}
/**
 * @brief thread worker, waits until triggered by other workers 
 * (listeners) to turn gpon tx on/off
 * @param data 
 * @return 
 */
static void *gtx_pwr_mode_changer(void *data)
{

    BCM_Ploam_Pwm_States pwm_state;
    
    print_log(DBG, "Start");
    for ( ;TRUE == proc_do_run; ) {

        BOOL pwr_mode_on = FALSE;

        pwm_state = PON_PWM_STATE_ACTIVE_HELD;

        wait_for_event((thread_container_t *)data);

        if((0 == gponCtl_getPonPwmState(&pwm_state)) &&
            !IS_PWM_SAVING_MODE(pwm_state)) {

            pwr_mode_on = (_GPMS_SA_ON == test_state_bits(_GPMS_SA_ON));
        } 

        print_log(DBG, "Power saving mode %s, SA(%s)", 
                        IS_PWM_SAVING_MODE(pwm_state) ? "on" : "off",
                        pwr_mode_on ? "on" : "off");
 
        /* Enter power saving mode and listen to slow path Tx packets to exit */
        if((TRUE == may_operate_tx_sm()) && 
           (TRUE == pwr_mode_on)) {

            print_log(DBG, "Turning gpon power saving mode ON");
            gponCtl_setGponPwmLocalIndicator(&pwm_local_sleep_indicator);
            notify_event_on_change(_GPSM_SP_PKT_WAIT, &listeners[_GPLT_SLOW_PATH_PKT_LISTENER].cond);
        } else if (IS_PWM_SAVING_MODE(pwm_state)) {

            print_log(DBG, "Turning gpon power saving mode OFF");
            gponCtl_setGponPwmLocalIndicator(&(BCM_Ploam_Pwm_Local_Indicators){PON_PWM_LOCAL_WAKE_INDICATOR});
            if (_GPMS_SA_ON == test_state_bits(_GPMS_SA_ON)) {

                notify_event_on_change(_GPSM_ZERO_PKT_WAIT, &listeners[_GPLT_ZERO_TX_PKT_COUNTER].cond);
            }
        }
    }

    if ((0 == gponCtl_getPonPwmState(&pwm_state)) &&
        IS_PWM_SAVING_MODE(pwm_state))
    {
        print_log(DBG, "Setting Tx ON before the exit");
        gponCtl_setGponPwmLocalIndicator(&(BCM_Ploam_Pwm_Local_Indicators){PON_PWM_LOCAL_WAKE_INDICATOR});
    }
    print_log(DBG, "Exit");

    return NULL;
}
/**
 * @brief thread worker, waits until triggered by main worker to poll 
 * for tx packets for predefined period of time
 * @param data 
 * @return 
 */
static void *pwr_zero_tx_pkt_counter(void *data)
{
    bdmf_object_handle port_obj = {0};

    print_log(DBG, "Start");
    if (rdpa_port_get(GPON_ROOT, &port_obj)) {

        print_log(ERROR, "Failed to open %s port", GPON_ROOT);
        return NULL;
    }

    for ( ;TRUE == proc_do_run; ) {

        rdpa_port_stat_t pstat_prev = {0};
        struct timespec start_ts;
        BOOL do_report = FALSE;
        uint64_t pkt_check_cnt = 0;

        wait_for_event((thread_container_t *)data);

        /* Polling loop parameters initialization */
        clock_gettime(CLOCK_MONOTONIC, &start_ts);
        rdpa_port_stat_get(port_obj, &pstat_prev);

        for (pkt_check_cnt = 0; (FALSE == do_report) && (TRUE == may_operate_tx_sm()); )
            if (FALSE == (do_report = is_report_no_tx_pkts(&port_obj, &pstat_prev, &pkt_check_cnt)))
                usleep(sleep_btw_pkt_check_usec);

        /* Notify the Tx Pwr Executor Listener to turn the gpon tx off */
        if ((TRUE == do_report) &&
            (TRUE == may_operate_tx_sm())) {
            
            /* Check if ONU is configured to support such mode */
            if (pwm_info.mode_conf & PON_PWM_LOW_POWER_MODE_BIT_WSLEEP) {

                struct timespec fin_ts;

                clock_gettime(CLOCK_MONOTONIC, &fin_ts);
                print_log(DBG, "Time elapsed: " __TIME_FORMAT__ " usec after %" PRIu64 " consecutive 'zero' packets checks.",
                                PARSE_USEC(diff_tm_usec(&start_ts, &fin_ts)), pkt_check_cnt);
                notify_event_on_change(_GPSM_LSI_ON, &listeners[_GPLT_TX_PWR_MODE_CHANGER].cond);
            } else {

                print_log(ERROR, "Sleep Mode (0x%02X) is not supported. Current config 0x%02X. " \
                                 "Get back to Active Held state and run #gponctl setPWMParams first.", 
                                 PON_PWM_LOW_POWER_MODE_BIT_WSLEEP,
                                 pwm_info.mode_conf);
            }
        }
    }
    if (0 != port_obj)
    {
        bdmf_put(port_obj);
    }
    print_log(DBG, "Exit");

    return NULL;
}
