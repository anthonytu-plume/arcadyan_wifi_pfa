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
 * @file xlifrxoflw_act_mon.c
 * @author
 * @brief xlifrxoflw_act_mon: XLIF RX IF overflow activity monitor.
 * Implements bcm_act_pwm_api.h interface
 * @date 2026-04-15
 */
#include "act_mon_common.h"
#include "pwr_mon.h"

/***************** T Y P E S  D E F I N I T I O N S ***************/
#define XLIFRXOFLW_ACT_MON_THR_STACK_SIZE (512 * 1024)

#define DEFAULT_MONITOR_INTERVAL_USEC 500

#define USAGE_STRING_TEMPLATE \
    ACT_USAGE_LOG_LEVEL_FMT \
    SHOW_INFO_SPACE "-%c: Interval between two consecutive XLIF RX IF overflow polls (monitoring frequency).\n" \
    SHOW_INFO_SPACE "    Default: %" PRIu64 " usec (" __TIME_FORMAT__ ")\n"
#define USAGE_STRING_PARMS_LIST \
    ACT_USAGE_LOG_LEVEL_PARAMS, \
    SHELL_INT_BETWEEN_SAMPLES, \
    (uint64_t)DEFAULT_MONITOR_INTERVAL_USEC, PARSE_USEC((uint64_t)DEFAULT_MONITOR_INTERVAL_USEC)

#define RUNTIME_STRING_TEMPLATE \
    ACT_RUNTIME_LOG_LEVEL_FMT \
    SHOW_INFO_SPACE "Monitor thread stack size:                                  %" PRIu32 " Bytes.\n" \
    SHOW_INFO_SPACE "Time interval between two consecutive XLIF RX IF overflow\n" \
    SHOW_INFO_SPACE "   samples:                                                 %" PRIu64 " usec (" __TIME_FORMAT__ ").\n"

#define RUNTIME_STRING_PARAMS_LIST(data) \
    ACT_RUNTIME_LOG_LEVEL_PARAMS(tu_log_level), \
    (uint32_t)local_data.stack_size, \
    (data).monitor_interval_usec, PARSE_USEC((data).monitor_interval_usec)

typedef struct
{
    uint64_t monitor_interval_usec;
} xlifrxoflwactmon_internal_data_t;

/************* F O R W A R D  D E C L A R A T I O N S *************/
static void                     *monitor            (void *in __attribute__ ((unused))) ;
/***** C A L L B A C K S ******/
static idlepwrd_status_t        start_async_monitor (void *in __attribute__ ((unused))) ;
static idlepwrd_status_t        stop_async_monitor  (void) ;
static bcm_system_act_state_t   get_state           (void) ;
/******* H E L P E R S ********/
static int                      parse_program_args  (int argc, char **argv, xlifrxoflwactmon_internal_data_t *data);
static int                      format_usage        (char *buf, size_t bufsz);
static int                      format_runtime      (char *buf, size_t bufsz);

/************** S T A T I C & G L O B A L  D A T A ****************/
/**
 * @brief local shared object data used during its lifecycle
 */
static ipc_data_t local_data = 
{
    .tid = (pthread_t)-1,
    .pib = 
    {
        .id = -1,
    },
    .state = _BSPS_ACTIVE,
    .stack_size = XLIFRXOFLW_ACT_MON_THR_STACK_SIZE,
    .proprietary = (xlifrxoflwactmon_internal_data_t [])
    {
        {
            .monitor_interval_usec = DEFAULT_MONITOR_INTERVAL_USEC,
        }
    }
};

/**************** I N L I N E  F U N C T I O N S ******************/
static inline xlifrxoflwactmon_internal_data_t *xlifrxoflwactmon_data(void)
{
    return (xlifrxoflwactmon_internal_data_t *)local_data.proprietary;
}

/******************************************************************/
/**************************** A P I *******************************/
/**
 * @brief Main & single library method which returns a structure of API callbacks
 * @param argc 
 * @param argv 
 * @param in_data unused
 * @return activity_func_set_t* 
 */
activity_func_set_t *bcm_activity_init(int argc, char **argv, void **in) 
{
    static activity_func_set_t api = 
    {
        .start = start_async_monitor,
        .stop = stop_async_monitor,
        .get_state = get_state,
    };
    activity_func_set_t *fs = NULL;

    if (0 == parse_program_args(argc, argv, xlifrxoflwactmon_data()))
    {
        fs = &api;
        set_publisher_info_block(&local_data.pib, &(*((ipc_data_t **)in))->pib);
    }

    return fs;
}
/**
 * @brief destructor
 * @param in_data unused
 * @return int 
 */
int bcm_activity_finalize(void **in_data __attribute__ ((unused)))
{
    print_log(DBG, "Terminating monitor session ...");
    return 0;
}
/**
 * @brief Return a malloc'd usage string for this monitor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_usage_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_usage, size);
}
/**
 * @brief Return a malloc'd runtime-configuration string for this monitor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_runtime_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_runtime, size);
}

/********************** C A L L B A C K S *************************/
/**
 * @brief Monitor worker launched asynchronously by start_async_monitor
 * @param in 
 * @return void* 
 */
 static void *monitor(void *in __attribute__ ((unused))) 
 {
     bdmf_object_handle sys_obj = 0;
     rdpa_xlif_rx_if_oflw_stat_t oflw_stat;
     int rc;
 
     rc = rdpa_system_get(&sys_obj);
     if (rc) 
     {
         print_log(ERROR, "Failed to get system object");
         return NULL;
     }

     for ( ; (TRUE == g_data.do_run); usleep((useconds_t)xlifrxoflwactmon_data()->monitor_interval_usec)) 
     {
         oflw_stat.flags = 0;
         if (0 != (rc = rdpa_system_xlif_rx_if_oflw_stat_get(sys_obj, &oflw_stat))) 
         {
             print_log(ERROR, "Failed to get xlif_rx_if_oflw_stat");
         } 
         else 
         {
            local_data.pib.notify((0 != oflw_stat.flags) ? _BSPS_ACTIVE : _BSPS_IDLE, local_data.pib.id, __SHORT__FILE__NAME__);
         }
     }
 
     if (sys_obj) 
     {
         bdmf_put(sys_obj);
     }
 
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
 static idlepwrd_status_t stop_async_monitor(void) 
 {
     return stop_generic_async_worker(&local_data);
 }
 /**
  * @brief Get the state object
  * @return bcm_system_act_state_t 
  */
 static bcm_system_act_state_t get_state(void) 
 {
     return (TRUE == g_data.do_run) ? 
             local_data.pib.get_mon_state(local_data.pib.id) : _BSPS_TERMINATE;
 }
 
/*************************** H E L P E R S ***********************/
/* format_usage generated via the generic macro */
GPC_DEFINE_FORMAT_USAGE(USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST)
/* format_runtime generated via the generic macro */
GPC_DEFINE_FORMAT_RUNTIME(RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST(*xlifrxoflwactmon_data()))
/**
 * @brief Parses and validates command line parameters
 * @param argc 
 * @param argv 
 * @param data 
 * @return int 
 */
static int parse_program_args(int argc, char **argv, xlifrxoflwactmon_internal_data_t *data)
{
    const gpc_parse_opt_desc_t descs[] =
    {
        GPC_LOG_LEVEL_OPT_DESC(SHELL_IDLEPWD_LOG_LEVEL_PARAM, tu_log_level),
        {
            .opt_char   = SHELL_INT_BETWEEN_SAMPLES,
            .min_val    = MIN_PWR_MON_INTERVAL_USEC,
            .max_val    = MAX_PWR_MON_INTERVAL_USEC,
            .type       = _GPC_POT_U64,
            .dst        = &data->monitor_interval_usec,
            .setter     = NULL,
            .setter_ctx = NULL
        },
    };
    return gpc_parse_program_args(argc, argv, descs, sizeof(descs) / sizeof(descs[0]));
}
