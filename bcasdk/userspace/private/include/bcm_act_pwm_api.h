/*
* <:copyright-BRCM:2024:proprietary:standard
*
*    Copyright (c) 2024 Broadcom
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
/**
 * @file bcm_act_pwm_api.h
 * @author
 * @brief Power activities (monitors and executors) generic interface.
 * All monitors and executors shall implement activity_func_set_t interface 
 * and bcm_activity_init method returning it
 * @date 2024-10-30
 */
#ifndef __BCM_ACT_PWM_API_H__
#define __BCM_ACT_PWM_API_H__

/******************* T Y P E S  D E F I N I T I O N ***************/
#define BCM_PMA_SO_TEMPLATE         "lib%s.so"

/**** M O N I T O R S ****/
#define MON_RUNNER_ACT              "runneractmon"
#define MON_GPON_ACT                "gponactmon"
#define MON_XLIFRXOFLW_ACT          "xlifrxoflwactmon"

/*** E X E C U T O R S ***/
#define EXEC_GPON_ACT               "gponactexec"
#define EXEC_XRDP_ACT               "xrdpactexec"

#define BCM_PMA_DFT_SO_BASE_NAME    MON_GPON_ACT

/* G E N E R I C  A P I  */
#define BCM_ACT_INIT_MAIN_METHOD    "bcm_activity_init"
#define BCM_ACT_FIN_MAIN_METHOD     "bcm_activity_finalize"
#define BCM_ACT_INFO_USAGE_METHOD   "bcm_activity_usage_info_get"
#define BCM_ACT_INFO_RUNTIME_METHOD "bcm_activity_runtime_info_get"

/** ext_mod_event @a eid argument when no resident executor applies. */
#define BCM_ACT_PWR_EXEC_ID_NONE       ((uint8_t)0xFF)

#define __ON__                      TRUE
#define __OFF__                     FALSE

/******* I N F O  S T R I N G  H E L P E R  M A C R O S **********/
/**
 * @brief Two-line usage block for the -l log-level option.
 *        Expands to two SHOW_INFO_SPACE lines: the option + its default.
 *        Requires four matching args: opt-char, levels-desc, default-value, default-name.
 */
#define ACT_USAGE_LOG_LEVEL_FMT \
    SHOW_INFO_SPACE "-%c: Log level: {%s}.\n" \
    SHOW_INFO_SPACE "    Default: %" PRIu32 " (%s).\n"
/**
 * @brief Four arguments that satisfy ACT_USAGE_LOG_LEVEL_FMT.
 *        Pass as the opening group of USAGE_STRING_PARMS_LIST;
 *        append a trailing comma when further module-specific args follow.
 */
#define ACT_USAGE_LOG_LEVEL_PARAMS \
    SHELL_IDLEPWD_LOG_LEVEL_PARAM, get_log_levels_desc(), \
    GPC_DEFAULT_LOG_LEVEL, GET_LLEVEL_DESC(GPC_DEFAULT_LOG_LEVEL)
/**
 * @brief Single SHOW_INFO_SPACE runtime line reporting the active log level.
 *        Requires two matching args supplied by ACT_RUNTIME_LOG_LEVEL_PARAMS.
 */
#define ACT_RUNTIME_LOG_LEVEL_FMT \
    SHOW_INFO_SPACE "Log Level:                                                  %" PRIu32 " (%s).\n"
/**
 * @brief Two arguments that satisfy ACT_RUNTIME_LOG_LEVEL_FMT.
 * @param ll  Log-level expression (typically tu_log_level).
 *            Append a trailing comma when further module-specific args follow.
 */
#define ACT_RUNTIME_LOG_LEVEL_PARAMS(ll) \
    (uint32_t)(ll), GET_LLEVEL_DESC(ll)

/**
 * @brief List State Machine states
 * @note not in use => TBR
 */
typedef enum
{
    _IPDS_OPSTATE_POLL = 0x00,
    _IPDS_ACTIVE,
    _IPDS_LSI,
    _IPDS_LWI,
    _IPDS_IDLE,
    _IPDS_GO_GRACEFULLY,
    /* TODO: Add new states here */
    _IPDS_TERMINATE,
    _IPDS_SIZE /*End Sentinel*/
} idle_pwr_states_t;
/**/
typedef enum
{
    _AT_MONITOR = 0,
    _AT_EXECUTOR,
    _AT_SIZE /* End Sentinel */
} activity_type_t;
#define GET_ACT_TYPE_DESC(idx) \
    GET_ENM_2_STR_DESC(_AT_SIZE, idx, "MONITOR", "EXECUTOR", "N/A")
/**/
typedef idlepwrd_status_t (*start_fp)(void *);
/**/
typedef idlepwrd_status_t (*stop_fp)(void);
/**/
typedef int (*activate_fp)(void);
/**/
typedef int (*deactivate_fp)(void);
/**/
typedef bcm_system_act_state_t (*get_state_fp)(void);
/** Optional: idlepwrd invokes when a monitor's mutual power state is updated (may be NULL). */
typedef void (*ext_mod_event_fp)(const uint8_t mon_id, const uint8_t eid,
                                 const bcm_system_act_state_t exec_state);
/**
 * @brief Power management activity API
 */
typedef struct
{
    union
    {
        start_fp start;
        activate_fp activate;
    };
    union
    {
        stop_fp stop;
        deactivate_fp deactivate;
    };
    get_state_fp get_state;
    ext_mod_event_fp ext_mod_event;
} activity_func_set_t;
/**
 * @brief Power management activity (PMA) structure definition
 * @note PMA may be either monitor or executor
 */
typedef struct
{
    char *base_name;
    activity_type_t type;
    void *so_handler;
    activity_func_set_t *api;
    union
    {
        /* Monitor vote 4 idle flag*/
        BOOL voted;
        /* Executor votes counter (once it reaches rel_count => all monitors voted to activate this exec) */
        uint8_t votes;
    };
    /* List of related to a particular monitor / executor executors / monitors */
    union
    {
        uint8_t *rel_exec_idx;
        uint8_t *rel_mon_idx;
    };
    uint8_t rel_count;
    bcm_system_act_state_t state;
} activity_t;
/**/
typedef activity_func_set_t *(*init_activity_fp)(int, char **, void **);
/**/
typedef int (*finalize_activity_fp)(void **);
/**/
typedef char *(*get_act_prms_info_fp)(uint32_t *);
/**
 * @brief Generic activity implementation dispatch table.
 *        Used by dispatcher modules (e.g. gpon_act_mon.c, gpon_executor.c) to
 *        select between pwm and no-pwm implementations at init time.
 *        All entry points are expressed using the canonical function-pointer
 *        typedefs defined above, so both monitor and executor dispatchers
 *        share a single struct definition.
 */
typedef struct
{
    init_activity_fp     init;
    finalize_activity_fp finalize;
    get_act_prms_info_fp usage_info_get;
    get_act_prms_info_fp runtime_info_get;
} activity_impl_ops_t;
/**/
typedef struct
{
    activity_t *activity;
    uint32_t count;
} activity_container_t;
/**
 * @brief Minimal set of global application data
 *
 */
typedef struct
{
    int pid_file;
    BOOL signal_caught;
    BOOL do_run;
    pthread_mutex_t mon_exec_mutex;
    activity_container_t monitors;
    activity_container_t executors;
} idle_pwr_global_data_t;

/**************************** A P I ******************************/
extern idle_pwr_global_data_t g_data;

/**
 * @brief Main & single library method aka constructor which:
 * i.   Sets default values
 * ii.  Parses cli parameters
 * iii. Allocates (if required) and initializes internal application data structures
 * iv.  Returns a structure of API callbacks handling each state in application SM life cycle 
 * @note mandatory method
 * @param argc 
 * @param argv 
 * @param in_data 
 * @return activity_func_set_t*  Activity interface on success, NULL otherwise
 */
activity_func_set_t *bcm_activity_init(int argc, char **argv, void **in_data);
/**
 * @brief Releases particular module's resources aka destructor
 * @note not mandatory method
 * @param in_data 
 * @return int 
 */
int bcm_activity_finalize(void **in_data);
/**
 * @brief Get plugin usage info 
 * @param size 
 * @return char* 
 */
char *bcm_activity_usage_info_get(uint32_t *size);
/**
 * @brief Get plugin runtime info 
 * @param size 
 * @return char* 
 */
char *bcm_activity_runtime_info_get(uint32_t *size);
#endif /*__BCM_ACT_PWM_API_H__*/