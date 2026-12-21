/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
 * @file idlepwrd.c
 * @author 
 * @brief Activity Monitor and Power Control Daemon.
 * @date 2024-04-02
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>
#include <inttypes.h>
#include <linux/netlink.h>
#include <dlfcn.h> /* 4 dlopen & friends */

#include <bcmtypes.h>
#include <sys/types.h>
#include <errno.h>
#include <signal.h>

#include <pthread.h>

#include <ctype.h>

#ifdef GPON_PWM
#include <gponctl_api.h>
#endif /* GPON_PWM */

#include "gpsm_api.h"
#include "bcm_act_pwm_api.h"
#include "genutil_bcmstdlib_s.h"

#include "idlepwrd.h"

/***************** T Y P E S  D E F I N I T I O N S ***************/
#define CAST_VOID_2_FP(fp)              *(void **) (&(fp))

#define MODULE_DELIMITER                "--"
#define PARAM_KEY_PREFIX                '-'
#define USAGE_STRING_TEMPLATE           "Usage: %s [OPTIONS] " MODULE_DELIMITER " [MODULE#] [MODULE# OPTIONS]...\n" \
                                        "Options:\n" \
                                        ACT_USAGE_LOG_LEVEL_FMT \
                                        SHOW_INFO_SPACE "-%c: print %s utility version.\n" \
                                        SHOW_INFO_SPACE "-%c: print this help.\n" \
                                        SHOW_INFO_SPACE "-%c: daemonize the process.\n" \
                                        "Modules:\n"

#define USAGE_STRING_PARMS_LIST         program_name, \
                                        ACT_USAGE_LOG_LEVEL_PARAMS, \
                                        SHELL_IDLEPWD_VERSION_PARAM, program_name, \
                                        SHELL_IDLEPWD_HELP_PARAM, \
                                        SHELL_IDLEPWD_DAEMONIZE_PARAM
#define ACT_NAME_FMT                    SHOW_INFO_SPACE "[%s]:\n" \
                                        SHOW_INFO_SPACE "Type:                                                       %s\n"
#define ACT_NAME_USAGE_FMT              ACT_NAME_FMT \
                                        SHOW_INFO_SPACE "usage: " MODULE_DELIMITER " %s [OPTIONS]...\n" \
                                        SHOW_INFO_SPACE "options:\n"

#define USAGE_NO_PARAMS_MSG             SHOW_INFO_SPACE "N/A\n"

#define RUNTIME_STRING_TEMPLATE         "%s Run-time Parameters:\n" \
                                        ACT_RUNTIME_LOG_LEVEL_FMT

#define RUNTIME_STRING_PARAMS_LIST      program_name, ACT_RUNTIME_LOG_LEVEL_PARAMS(tu_log_level)
/**/
typedef enum 
{
    _SPT_USAGE = 0,
    _SPT_RUNTIME,
    _SPT_SIZE /* end-of-enum */
} show_params_types_t;
/**
 * @brief
 */
typedef void (*usage_activity_show_fp_t)(activity_t *, const show_params_types_t);

/************* F O R W A R D  D E C L A R A T I O N S *************/
/***** C A L L B A C K S ******/
static bcm_system_act_state_t get_mon_exec_state             (uint8_t mid);
static int                    handle_mon_notify              (bcm_system_act_state_t to, uint8_t src_mid, const char *caller);
/***** H E L P E R S **********/
void                          sig_term_handler               (int signal);

static int                    alloc_set_relatives            (const activity_type_t type, activity_t *dst_act, const activity_t *src_act);
static int                    alloc_set_activity             (const activity_type_t type, activity_t *dst_act, const activity_t *src_act);
static void                   cleanup_activities_container   (const activity_type_t type);
static void                   cleanup_activities_containers  (void);

static void                  *load_so                        (const char *lib_name);
static int                    load_pma                       (int argc, char **argv, ipc_data_t *in, activity_t *activity);
static int                    start_pma                      (activity_t *activity);
static char                 **get_pma_argv_chunk             (int *mod_argc, char *base_name, int argc, char **argv);
static int                    load_activities_container      (const activity_type_t type, BOOL *usage_request_flag, int argc, char **argv);
static int                    start_activities_container     (const activity_type_t type, BOOL *usage_request_flag);
static int                    launch_activities_container    (const activity_type_t type, BOOL *usage_request_flag, int argc, char **argv);
static int                    launch_activities_containers   (BOOL *usage_request_flag, int argc, char **argv);
static char                  *get_pma_params_info            (void *handler, uint32_t *size, const show_params_types_t show_type);
static void                   show_activity_params           (activity_t *activity, const show_params_types_t show_type);
static void                   unload_pma                     (activity_t *activity, usage_activity_show_fp_t show_activity_params_cb);
static void                   unload_activities_container    (activity_type_t type, usage_activity_show_fp_t show_activity_params_cb);
static void                   unload_activities_containers   (BOOL usage_request_flag);

static int                    handle_mon_vote                (uint8_t mid, bcm_system_act_state_t to);

static void                   print_version                  (const char *name);
static void                   print_version_cb               (unsigned long long val, void *ctx);
static int                    parse_program_args             (int argc, char **argv, BOOL *usage_request_flag, BOOL *daemonize_flag);

/******************* I N L I N E  F U N C T I O N S ***************/
/**
 * @brief Update monitor power state, unlock vote flag and invoke ext_mod_event target monitor callback if applicable
 * @param src_mid initiating state change monitor index
 * @param tgt_mid target monitor index
 * @param eid related executor index, or BCM_ACT_PWR_EXEC_ID_NONE when not executor-driven
 * @param to new mutual power state
 */
static inline void mon_pwr_state_set(const uint8_t src_mid, const uint8_t tgt_mid, const uint8_t eid, const bcm_system_act_state_t to)
{
    g_data.monitors.activity[tgt_mid].state = to;
    g_data.monitors.activity[tgt_mid].voted = FALSE;

    /* Invoke ext_mod_event target monitor callback if applicable */
    if (NULL != g_data.monitors.activity[tgt_mid].api->ext_mod_event)
    {
        g_data.monitors.activity[tgt_mid].api->ext_mod_event(src_mid, eid, to);
    }
}
/**
 * @brief De/activate executor, clear flags, reset counters and update the mutual power state on success
 * @param exec_act executor object 
 * @param eid executor container index (same as from handle_mon_vote rel_exec_idx lookup)
 * @param src_mid publishing (relative) monitor - the one who voted to de/activate exec_act
 * @param to power state to set
 * @return int 0 success, error otherwise
 */
static inline int mon_exec_pwr_state_set(activity_t *exec_act, uint8_t eid, uint8_t src_mid, bcm_system_act_state_t to)
{
    int rc = (_BSPS_ACTIVE == to) ? exec_act->api->deactivate() : exec_act->api->activate();
    
    if (rc)
    {
        print_log(ERROR, "Failed to %sactivate %s", (_BSPS_ACTIVE == to) ? "de" : "",
                            exec_act->base_name);
        /* Unlock publishing monitor vote flag */
        g_data.monitors.activity[src_mid].voted = FALSE;
        /* Recall last vote */
        SAFE_DEC(exec_act->votes);
    }
    else /* Clear flags, reset counters and update the mutual power state */
    {
        uint8_t i;

        /* For each monitor related to this executor do: */
        for (i = 0; i < exec_act->rel_count; i++)
        {
            mon_pwr_state_set(src_mid, exec_act->rel_mon_idx[i], eid, to);
        }
        /* Reset executor votes counter*/
        exec_act->votes = 0;
        /* Update executor power state*/
        exec_act->state = to;
    }
    return rc;
}

/************************** M A I N *******************************/
/**
 * @brief 
 * @param argc 
 * @param argv 
 * @return int 
 */
int main (int argc, char **argv)
{
    int rc = EXIT_SUCCESS;
    BOOL usage_request_flag = FALSE, daemonize_flag = FALSE;

    GEN_SHORT_APP_NAME(argv[0], program_name);
    /* Parse common application params, the rest is parsed optionally inside each activity */
    if (-1 == parse_program_args(argc, argv, &usage_request_flag, &daemonize_flag))
    {
        print_log(ERROR, "Failed to parse general application parameters.");
        rc = EXIT_FAILURE;
    }
    /* Daemonize the process if requested (skip if usage request) */
    else if ((TRUE == daemonize_flag) && 
             (FALSE == usage_request_flag) && 
             (-1 == daemonize()))
    {
        print_log(ERROR, "Failed to daemonize %s application.", program_name);
        rc = EXIT_FAILURE;
    }
    /* Lock the process (after daemonization if daemonized, grandchild holds the lock) */
    else if (-1 == (g_data.pid_file = lock_process(program_name)))
    {
        print_log(ERROR, "Another instance of %s application is already running.", program_name);
        rc = EXIT_FAILURE;
    }
    /* Termination handlers registration */
    else if (0 != register_signal_handlers((signal_hnd_t [5])
                                            {
                                                [0] = {.sig_type = SIGTERM, .signal_handler = sig_term_handler},
                                                [1] = {.sig_type = SIGINT,  .signal_handler = sig_term_handler},
                                                [2] = {.sig_type = SIGSEGV, .signal_handler = sig_term_handler},
                                                [3] = {.sig_type = SIGFPE,  .signal_handler = sig_term_handler},
                                                [4] = {.sig_type = SIGILL,  .signal_handler = sig_term_handler}
                                            }, 5))
    {
        print_log(ERROR, "Failed to register signal handlers");
        rc = EXIT_FAILURE;
    }
    /* Generate PMA trees in respect to target platform */
    else if (-1 == create_activities_containers())
    {
        print_log(ERROR, "Failed to create platform-specific activities tree");
        rc = EXIT_FAILURE;
    }
    /* Launch PMAs */
    else if (-1 == launch_activities_containers(&usage_request_flag, argc, argv) || 
            (TRUE == usage_request_flag)) /* Show usage & exit */
    {
        rc = EXIT_FAILURE;
    }
    else /* Success */
    {
       pause();
    }

    /* Termination path handling */
    unload_activities_containers(usage_request_flag || (rc == EXIT_FAILURE));
    unlock_process(&g_data.pid_file, program_name);
    cleanup_activities_containers();
    undaemonize();
    print_log(DBG, "End");

    return rc;
}

/************************* C A L L B A C K S **********************/
/**
 * @brief Thread safe returning monitor power state
 * @param mid monitor id
 * @return bcm_system_act_state_t 
 */
static bcm_system_act_state_t get_mon_exec_state(uint8_t mid) 
{
    bcm_system_act_state_t state = _BSPS_ERROR;

    pthread_mutex_lock(&g_data.mon_exec_mutex);
    if (mid < g_data.monitors.count)
    {
        state = g_data.monitors.activity[mid].state;
    }
    pthread_mutex_unlock(&g_data.mon_exec_mutex);

    return state;
}
/**
 * @brief  Each monitor (publisher) runs this code once it desides the system should switch power mode
 * @param to 
 * @param mid 
 * @param caller 
 * @return int 
 */
static int handle_mon_notify(bcm_system_act_state_t to, uint8_t src_mid, const char *caller)
{
    int rc = -1;
    /* Consider switching states only if 'to' is different from the current state */
    if (!(to ^ get_mon_exec_state(src_mid)))
    {
        return rc;
    }
    pthread_mutex_lock(&g_data.mon_exec_mutex);
    print_log(TRACE, "%s votes for %s",caller, GET_SYSTEM_ACT_STATE_DESC(to));

    if (src_mid >= g_data.monitors.count)
    {
        print_log(ERROR, "Voting monitor id (%u) exceeds boundaries of the monitor container (%" PRIu32 ")",
                         src_mid, g_data.monitors.count);
    }
    else
    {
        switch (to)
        {
        case _BSPS_IDLE:
            /* Each monitor can vote only once */
            if (FALSE == g_data.monitors.activity[src_mid].voted)
            {
                /* Prevent monitor from voting more than once */
                g_data.monitors.activity[src_mid].voted = TRUE;
                rc = handle_mon_vote(src_mid, to);
            }
            break;
        case _BSPS_ACTIVE:
            rc = handle_mon_vote(src_mid, to);
            break;
        default:
            break;
        }
    }
    pthread_mutex_unlock(&g_data.mon_exec_mutex);

    return rc;
}

/**************************** H E L P E R S ***********************/
/**
 * @brief Executes Last-gasp things
 * @param signal 
 */
void sig_term_handler(int signal)
{
    /* Turn global run flag down */
    g_data.do_run = FALSE;

    if (FALSE == g_data.signal_caught)
    {
        g_data.signal_caught = TRUE;
    }
    else
    {
        print_log(WARNING, "Second termination signal (%d) received, ignoring ...", signal);
        exit(EXIT_FAILURE);
    }

    print_log(INFO, "Got signal %d, terminating ...", signal);
    /* Minimum mandatory cleaning */
    unload_activities_containers(FALSE);
    unlock_process(&g_data.pid_file, program_name);
    
    /* Close /dev/kmsg if daemonized */
    undaemonize();

    switch(signal)
    {
        case SIGTERM:
        case SIGINT:
            /* Go gracefully */
            cleanup_activities_containers();
        break;
        case SIGSEGV:
        case SIGFPE:
        case SIGILL:
        {
            /* Go ungracefully */
            print_log(WARNING, "Terminating through the handler with code %d.", EXIT_FAILURE);
            exit(EXIT_FAILURE);
        }
        break;
        default:
        break;
    }
}
/**
 * @brief Allocates and initializes related activities (relatives = dependencies) list
 * @param type activity type {_AT_MONITOR,_AT_EXECUTOR}
 * @param dst_act 
 * @param src_act 
 * @return int 
 */
static int alloc_set_relatives(const activity_type_t type, activity_t *dst_act, const activity_t *src_act)
{
    int rc = 0;
    uint8_t *dst_rel = calloc(src_act->rel_count, sizeof(uint8_t));

    if (NULL == dst_rel)
    {
        print_log(ERROR, "Failed to allocate %s %s relatives array", GET_ACT_TYPE_DESC(type), src_act->base_name);
        rc = -1;
    }
    else
    {
        uint8_t rid;
        const uint8_t *src_rel = (_AT_MONITOR == type) ? src_act->rel_mon_idx : src_act->rel_exec_idx;

        for (rid = 0; rid < src_act->rel_count; rid++)
        {
            dst_rel[rid] = src_rel[rid];
        }
        (*((_AT_MONITOR == type) ? &(dst_act->rel_mon_idx) : &(dst_act->rel_exec_idx))) = dst_rel;
        dst_act->rel_count = src_act->rel_count;
    }

    return rc;
}
/**
 * @brief Allocates and sets activity based on src_act settings
 * @param type activity type {_AT_MONITOR,_AT_EXECUTOR}
 * @param dst_act 
 * @param src_act 
 * @return int 
 */
static int alloc_set_activity(const activity_type_t type, activity_t *dst_act, const activity_t * src_act)
{
    size_t bn_len = strlen(src_act->base_name);
    int rc = 0;
 
    if (NULL == (dst_act->base_name = (char *)calloc(bn_len + 1, sizeof(char))))
    {
        print_log(ERROR, "Failed to allocate %s %s", GET_ACT_TYPE_DESC(type), src_act->base_name);
        return -1;
    }
    strlcpy(dst_act->base_name, src_act->base_name, bn_len + 1);
    dst_act->type = type;
    *((_AT_MONITOR == type) ? &(dst_act->voted) : &(dst_act->votes)) = (_AT_MONITOR == type) ? FALSE : 0;
    dst_act->state = _BSPS_ACTIVE;

    if (0 != src_act->rel_count)
    {
        rc = alloc_set_relatives(type, dst_act, src_act);
    }

    return rc;
}
/**
 * @brief Allocates and sets list of activities based on src_act list
 * @param type activity type {_AT_MONITOR,_AT_EXECUTOR}
 * @param count number of monitors/executors
 * @param src_act list of activities to add to the container
 * @return int 
 */
static int alloc_set_activities_container(const activity_type_t type, const uint32_t count, const activity_t *src_act_list)
{
    uint32_t idx;
    int rc = 0;
    activity_container_t *container = (_AT_MONITOR == type) ? &g_data.monitors : &g_data.executors;

    if(NULL == (container->activity = (activity_t *)calloc(count, sizeof(activity_t))))
    {
        print_log(ERROR, "Failed to allocate activity container");
        return -1;
    }

    for (idx = 0; (0 == rc) && (idx < count); idx++)
    {
        rc = alloc_set_activity(type, &container->activity[idx], &src_act_list[idx]);
    }
    /* If succeeded idx shall be count, if failed idx - 1 shall be the count of last successful entry/ies (if any) */
    container->count = (rc) ? idx - 1 : idx;

    return rc;
}
/**
 * @brief Cleans up particular activity container
 * @param type {_AT_MONITOR, _AT_EXECUTOR}
 */
static void cleanup_activities_container(const activity_type_t type)
{
    activity_container_t *container = (_AT_MONITOR == type) ? &g_data.monitors : &g_data.executors;
    uint32_t idx;
    if (NULL != container->activity)
    {
        for (idx = 0; idx < container->count; idx++)
        {
            activity_t *activity = &container->activity[idx];
            uint8_t *related = (_AT_MONITOR == type) ? 
                                activity->rel_mon_idx : activity->rel_exec_idx;
            if ((0 != activity->rel_count) && (NULL != related))
            {
                free(related);
            }
            if (NULL != activity->base_name)
            {
                free(activity->base_name);
                activity->base_name = NULL;
            }
        }
        container->count = 0;
        free(container->activity);
        container->activity = NULL;
    }
}
/**
 * @brief Clean up all activity containers created in alloc_set_activities_container
 */
static void cleanup_activities_containers(void)
{
    cleanup_activities_container(_AT_MONITOR);
    cleanup_activities_container(_AT_EXECUTOR);
}
/**
 * @brief Dynamically loads shared library
 * @param lib_name library base name
 * @return void* 
 */
static void *load_so(const char *lib_name)
{
    void *handler = NULL;
    char so_name[256] = {0};

    snprintf(so_name, sizeof(so_name), BCM_PMA_SO_TEMPLATE, lib_name);
    print_log(DBG, "Loading %s", so_name);
    if (NULL == (handler = dlopen(so_name, RTLD_LAZY | RTLD_NOW | RTLD_GLOBAL)))
    {
        print_log(ERROR, "Failed to load %s, reason: %s", so_name, dlerror());
    }

    return handler;
}
/**
 * @brief Loads Power Management Activity API
 * @param argc 
 * @param argv 
 * @param in 
 * @param activity 
 * @return int 
 */
static int load_pma(int argc, char **argv, ipc_data_t *in, activity_t *activity)
{
    int rc = EXIT_SUCCESS;
    char *error;
    init_activity_fp init;

    if (NULL == (activity->so_handler = load_so(activity->base_name)))
    {
        rc = EXIT_FAILURE;
    } 
    else
    {
        /* Clear any existing errors */
        dlerror();
        /* Get the function pointer to an entry point library method (constructor) */
        CAST_VOID_2_FP(init) = dlsym(activity->so_handler, BCM_ACT_INIT_MAIN_METHOD);
        if ((NULL != (error = dlerror())) || (NULL == init))
        {
            print_log(ERROR, "Failed to load " BCM_ACT_INIT_MAIN_METHOD " method, reason: %s", 
                              error ? error : "method not found");
            rc = EXIT_FAILURE;
        } 
        else if (NULL == (activity->api = init(argc, argv, (void **)&in))) 
        { 
            print_log(ERROR, "Failed to load %s API", activity->base_name);
            rc = EXIT_FAILURE;
        }
    }
    return rc;
}
/**
 * @brief Brings power management activity to its initial working condition
 * @param activity 
 * @return int 
 */
static int start_pma(activity_t *activity)
{
    int rc = EXIT_SUCCESS;
    switch (activity->type)
    {
    case _AT_MONITOR:
        if (_IPDSS_OK != activity->api->start(NULL))
        {
            print_log(ERROR, "Failed to start %s activity.", activity->base_name);
            rc = EXIT_FAILURE;
        }
        break;
    case _AT_EXECUTOR:
        if (0 != activity->api->deactivate())
        {
            /* This is not fatal error, ignoring */
            print_log(WARNING, "Failed to deactivate %s feature.", activity->base_name);
        }
        break;
    default:
        print_log(WARNING, "Skipping unknown activity type %u.", activity->type);
        break;
    }
    return rc;
}
/**
 * @brief Get the pma parameters chunck out of argv 
 * @param mod_argc 
 * @param base_name 
 * @param argc 
 * @param argv 
 * @return char** 
 */
static char **get_pma_argv_chunk(int *mod_argc, char *base_name, int argc, char **argv)
{
    int cnt = -1, i, rc = 0;
    char **mod_argv = NULL;

    for(i = 0; (0 == rc) && (i < argc); i++)
    {
        /* First module match (beginning of the module params chunck) */
        if ((-1 == cnt) && 
            (0 == strcmp(base_name, argv[i])))
        {
            mod_argv = argv + i;
            cnt = 1; /* First argument always module name */
        } 
        /* Inside the module params chunck */
        else if ((0 != strcmp(argv[i], MODULE_DELIMITER)) && 
                 ((PARAM_KEY_PREFIX == *argv[i]) || isdigit(*argv[i]))) /* parameter key or numeric value */
        {
            if (-1 != cnt)
            {
                cnt++;
            }
        }
        else 
        {
            rc = (-1 != cnt); /* End of module params chunck */
        }
    }
    *mod_argc = (-1 != cnt) ? cnt : 0;
    print_log(DBG, "mod_argv: %s, mod_argc: %d", (NULL != mod_argv) ? *mod_argv : base_name, *mod_argc);
    return mod_argv;
}
/**
 * @brief Load and initialize all PMA shared objects in one container.
 *        Sets *usage_request_flag on any failure so callers can switch to
 *        the usage-display path.  The final check enforces the invariant that
 *        at least one Runner monitor must be present for the monitor container
 *        (executors are allowed to be empty, e.g. Core DVFS runs in kernel).
 * @param type              {_AT_MONITOR, _AT_EXECUTOR}
 * @param usage_request_flag Pointer to the global usage-display flag.
 * @param argc              Full program argument count.
 * @param argv              Full program argument vector.
 * @return EXIT_SUCCESS if every activity loaded successfully, EXIT_FAILURE otherwise.
 */
static int load_activities_container(const activity_type_t type, BOOL *usage_request_flag, int argc, char **argv)
{
    activity_container_t *container = (_AT_MONITOR == type) ? &g_data.monitors : &g_data.executors;
    int rc = EXIT_SUCCESS;
    ipc_data_t in =
    {
        .pib =
        {
            .id            = 0,
            .notify        = (_AT_MONITOR == type) ? handle_mon_notify : NULL,
            .get_mon_state = (_AT_MONITOR == type) ? get_mon_exec_state : NULL,
        },
    };

    for (; in.pib.id < container->count; in.pib.id++)
    {
        char **mod_argv;
        int mod_argc = 0;
        activity_t *activity = &container->activity[in.pib.id];

        mod_argv = get_pma_argv_chunk(&mod_argc, activity->base_name, argc, argv);
        /* Consider load & init errors as usage request eventually activating termination path */
        if (EXIT_SUCCESS != load_pma(mod_argc, mod_argv, &in, activity))
        {
            *usage_request_flag = TRUE;
            rc = EXIT_FAILURE;
        }
    }
    /**
     * i.  At least one (Runner) monitor must be present.
     * ii. For Pine without GPON, the Core DVFS executor is run in Kernel, so we have 0 executors in U-Space.
     */
    return ((_AT_EXECUTOR == type) || (in.pib.id)) ? rc : EXIT_FAILURE;
}
/**
 * @brief Start every loaded PMA in one container.
 *        Skipped silently when *usage_request_flag is already TRUE (usage-display
 *        path) so callers do not need a separate guard.
 * @param type              {_AT_MONITOR, _AT_EXECUTOR}
 * @param usage_request_flag Pointer to the global usage-display flag.
 * @return EXIT_SUCCESS if every activity started successfully, EXIT_FAILURE otherwise.
 */
static int start_activities_container(const activity_type_t type, BOOL *usage_request_flag)
{
    activity_container_t *container = (_AT_MONITOR == type) ? &g_data.monitors : &g_data.executors;
    int rc = EXIT_SUCCESS;
    uint32_t idx;

    for (idx = 0; idx < container->count; idx++)
    {
        activity_t *activity = &container->activity[idx];
        /* Do not launch activities related session on Show-Usage request */
        if (FALSE == *usage_request_flag)
        {
            /* Show runtime plugin parameters (if any) */
            show_activity_params(activity, _SPT_RUNTIME);
            if (EXIT_FAILURE == start_pma(activity))
            {
                rc = EXIT_FAILURE;
                *usage_request_flag = TRUE;
            }
        }
    }
    return rc;
}
/**
 * @brief Load, initialise and start all PMAs in one container.
 *        Starting is only attempted when all loads succeeded.
 * @param type              {_AT_MONITOR, _AT_EXECUTOR}
 * @param usage_request_flag Pointer to the global usage-display flag.
 * @param argc              Full program argument count.
 * @param argv              Full program argument vector.
 * @return EXIT_SUCCESS if every activity loaded and started successfully, EXIT_FAILURE otherwise.
 */
static int launch_activities_container(const activity_type_t type, BOOL *usage_request_flag, int argc, char **argv)
{
    int rc;

    if (EXIT_SUCCESS == (rc = load_activities_container(type, usage_request_flag, argc, argv)))
    {
        rc = start_activities_container(type, usage_request_flag);
    }
    return rc;
}

/**
 * @brief Orchestrates launch of all PMAs
 * @param usage_request_flag 
 * @param argc 
 * @param argv 
 * @return int 
 */
static int launch_activities_containers(BOOL *usage_request_flag, int argc, char **argv)
{
    int rc_executor, rc_monitor;

    if (EXIT_SUCCESS != (rc_executor = launch_activities_container(_AT_EXECUTOR, usage_request_flag, argc, argv)))
    {
        print_log(ERROR, "Failed to launch executors");
    }

    if (EXIT_SUCCESS != (rc_monitor = launch_activities_container(_AT_MONITOR, usage_request_flag, argc, argv)))
    {
        print_log(ERROR, "Failed to launch monitors");
    }

    return *usage_request_flag ? -1 : ((EXIT_SUCCESS == rc_executor) && (EXIT_SUCCESS == rc_monitor) ? 0 : -1);
}
/**
 * @brief Get the pma params info object
 * @param handler 
 * @param size 
 * @param show_type 
 * @return char* 
 */
static char *get_pma_params_info(void *handler, uint32_t *size, const show_params_types_t show_type)
{
    char *info = NULL;

    if (handler)
    {
        get_act_prms_info_fp get_params_info;
        const char *plugin_method = (_SPT_USAGE == show_type) ? BCM_ACT_INFO_USAGE_METHOD : BCM_ACT_INFO_RUNTIME_METHOD;

        dlerror();
        CAST_VOID_2_FP(get_params_info) = dlsym(handler, plugin_method);
        if ((NULL == dlerror()) &&
            (NULL != get_params_info))
        {
            info = get_params_info(size);
        }
    }
    return info;
}
/**
 * @brief Prints PMA's parameters
 * @param activity
 * @param show_type {_SPT_USAGE, _SPT_RUNTIME}
 */
static void show_activity_params(activity_t *activity, const show_params_types_t show_type)
{
    uint32_t tmp_len = 0;
    char *info = get_pma_params_info(activity->so_handler, &tmp_len, show_type);

    if (_SPT_RUNTIME == show_type)
    {
        print_plain(ACT_NAME_FMT "%s", activity->base_name, GET_ACT_TYPE_DESC(activity->type), (info) ? info : USAGE_NO_PARAMS_MSG);
    }
    else
    {
        print_plain(ACT_NAME_USAGE_FMT "%s", activity->base_name, GET_ACT_TYPE_DESC(activity->type), activity->base_name, (info) ? info : USAGE_NO_PARAMS_MSG);
    }

    if (info)
    {
        free(info);
    }
}
/**
 * @brief Unload Power Management API & run module's destructor if provided
 * @param activity
 * @param show_activity_params_cb pointer to a print PMA parameters method
 */
static void unload_pma(activity_t *activity, usage_activity_show_fp_t show_activity_params_cb)
{
    if (NULL != activity->so_handler)
    {
        finalize_activity_fp finalize;

        if (NULL != show_activity_params_cb)
        {
            show_activity_params_cb(activity, _SPT_USAGE);
        }

        dlerror();
        /* Get the function pointer to a finalizer library method (destructor) */
        CAST_VOID_2_FP(finalize) = dlsym(activity->so_handler, BCM_ACT_FIN_MAIN_METHOD);
        if ((NULL == dlerror()) &&
            (NULL != finalize))
        {
            finalize((void **){NULL});
        }

        dlclose(activity->so_handler);
        activity->so_handler = NULL;
        activity->api = NULL;
    }
}
/**
 * @brief  Euthanize activities of particular type
 * @param type {_AT_MONITOR,_AT_EXECUTOR}
 * @param show_activity_params_cb pointer to a print PMA parameters method
 */
static void unload_activities_container(activity_type_t type, usage_activity_show_fp_t show_activity_params_cb)
{
    uint32_t idx;
    activity_container_t *container = (_AT_MONITOR == type) ? &g_data.monitors : &g_data.executors;
    for (idx = 0; idx < container->count; idx++)
    {
        activity_t *activity = &container->activity[idx];
        /* Terminate monitors thread / deactivate pwr feature
       @note In case of Usage-Show request the session was not started
       therefore we should skip session termination  */
        if ((NULL == show_activity_params_cb) &&
            (NULL != activity->api))
        {
            (_AT_MONITOR == type) ? activity->api->stop() : activity->api->deactivate();
        }
        /* Get activity usage info if required, run destructor and close the related lib */
        unload_pma(activity, show_activity_params_cb);
    }
}
/**
* @brief Euthanize all activities
* @param usage_request_flag 
*/
static void unload_activities_containers(BOOL usage_request_flag)
{
    usage_activity_show_fp_t usage_act_show = NULL;

    if (usage_request_flag)
    {
        /* Print main application usage info first */
        print_plain(USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST);
        /* Assign pma params-show function to be run per each activity */
        usage_act_show = show_activity_params;
    }

    unload_activities_container(_AT_MONITOR, usage_act_show);
    unload_activities_container(_AT_EXECUTOR, usage_act_show);
}
/**
 * @brief Handles monitor vote to de/activate related executors (if any)
 * @param src_mid voting monitor index
 * @param to voted power state 
 * @return int 
 */
static int handle_mon_vote(uint8_t src_mid, bcm_system_act_state_t to)
{
    int rc = 0;
    uint8_t eid, rid;

    print_log(DBG, "Handling monitor[%u] %s vote for %s", src_mid, g_data.monitors.activity[src_mid].base_name, 
                                           GET_SYSTEM_ACT_STATE_DESC(to));
    /* Handling case where execution is performed elsewhere 
       e.g. core dvfs executor is de/activated in kernel */
    if (0 == g_data.monitors.activity[src_mid].rel_count)
    {
        print_log(DBG, "No resident executor found");
        mon_pwr_state_set(src_mid, src_mid, BCM_ACT_PWR_EXEC_ID_NONE, to);
        return 0;
    }
    /* For each executor related to this monitor do: */
    for (rid = 0; rid < g_data.monitors.activity[src_mid].rel_count; rid++)
    {
        /* Get related executor id */
        eid = g_data.monitors.activity[src_mid].rel_exec_idx[rid];
        /* Range validation */
        if (eid >= g_data.executors.count)
        {
            print_log(ERROR, "Executor index (%u) exceeds container boundaries (%" PRIu32 ")", eid, g_data.executors.count);
            rc |= -1;
        }
        else
        {
            activity_t *exec_act = &g_data.executors.activity[eid];
            print_log(DBG, "Handling exec[%u] %s", eid, exec_act->base_name);
            /* Deactivation takes precedence over everything */
            if (_BSPS_ACTIVE == to)
            {
                print_log(DBG, "Deactivating %s", exec_act->base_name);
                rc |= mon_exec_pwr_state_set(exec_act, eid, src_mid, to);
            }
            else
            {
                /* Add current monitor's vote to the related executor's votes counter */
                exec_act->votes++;
                print_log(DBG, "Executor %s has %u votes", exec_act->base_name, exec_act->votes);
                /* All monitors responsible for this particular executor voted to activate it */
                if (exec_act->votes >= exec_act->rel_count)
                {
                    print_log(DBG, "Activating %s", exec_act->base_name);
                    rc |= mon_exec_pwr_state_set(exec_act, eid, src_mid, to);
                }
            }
        }
    }
    return rc;
}
/**
 * @brief Prints version and release date of this app
 * @param name 
 */
static void print_version(const char *name)
{
    print_plain("%s: %s\n", name, RELEASE_STRING);
}
/**
 * @brief Setter callback for the -v (version) flag option.
 *        Prints the version string and exits; never returns.
 */
static void print_version_cb(unsigned long long val __attribute__((unused)),
                              void               *ctx __attribute__((unused)))
{
    print_version(program_name);
    exit(EXIT_SUCCESS);
}
/**
 * @brief Parses and validates command line parameters.
 * @param argc              Argument count.
 * @param argv              Argument vector.
 * @param usage_request_flag  Set to TRUE when -h is given or an unknown option is encountered.
 * @param daemonize_flag      Set to TRUE when -d is given.
 * @return 0 always (unknown options set usage_request_flag rather than aborting).
 */
static int parse_program_args(int argc, char **argv, BOOL *usage_request_flag, BOOL *daemonize_flag)
{
    *usage_request_flag = FALSE;
    *daemonize_flag     = FALSE;
    const gpc_parse_opt_desc_t descs[] =
    {
        {
            .opt_char   = SHELL_IDLEPWD_LOG_LEVEL_PARAM,
            .min_val    = 0,
            .max_val    = _GPC_LL_ALL - 1,
            .type       = _GPC_POT_U32,
            .dst        = &tu_log_level,
            .setter     = NULL,
            .setter_ctx = NULL
        },
        {
            .opt_char   = SHELL_IDLEPWD_HELP_PARAM,
            .type       = _GPC_POT_FLAG,
            .dst        = usage_request_flag
        },
        {
            .opt_char   = SHELL_IDLEPWD_DAEMONIZE_PARAM,
            .type       = _GPC_POT_FLAG,
            .dst        = daemonize_flag
        },
        {
            .opt_char   = SHELL_IDLEPWD_VERSION_PARAM,
            .type       = _GPC_POT_FLAG,
            .setter     = print_version_cb
        },
    };

    /* '?' (unknown option) returns -1 from the generic parser; treat it
     * the same as -h: show usage rather than aborting.                  */
    if (-1 == gpc_parse_program_args(argc, argv, descs, sizeof(descs) / sizeof(descs[0])))
    {
        *usage_request_flag = TRUE;
    }

    if (FALSE == *usage_request_flag)
    {
        print_plain(RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST);
    }

    return 0;
}
