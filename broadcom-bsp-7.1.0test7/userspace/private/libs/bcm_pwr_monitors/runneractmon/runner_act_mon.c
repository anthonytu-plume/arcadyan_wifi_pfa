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
 * @file runner_act_mon.c
 * @author
 * @brief Runner activity monitor.
 * Implements bcm_act_pwm_api.h interface
 * @date 2024-12-10
 */
#include "act_mon_common.h"
#include "pwr_mon.h"

/**************** T Y P E S  &  D E F I N I T I O N S *************/
#define RUNNER_ACT_MON_THR_STACK_SIZE      (256 * 1024)

#define DEFAULT_PWM_EVENT_POLL_TIMEOUT_MSEC 100L
#define DEFAULT_FLUSH_PFD_RETRIES_N         10
#define PWR_MON_DIR                         "/sys/" PWR_MONITOR_DEVNAME
#define PWR_MON_EN_PATH                     PWR_MON_DIR "/enable" 
#define PWR_MON_PSTATE_PATH                 PWR_MON_DIR "/pstate"
#define PWR_MON_DFT_PRMS_PATH               PWR_MON_DIR "/dft_params"
#define PWR_MON_PRMS_PATH                   PWR_MON_DIR "/params"
#define PWR_MON_ENABLE                      "1"
#define PWR_MON_DISABLE                     "0"

#define USAGE_STRING_TEMPLATE               ACT_USAGE_LOG_LEVEL_FMT \
                                            SHOW_INFO_SPACE "-%c: Time to monitor traffic in %s state before making a decision to switch to power saving mode(%s).\n" \
                                            SHOW_INFO_SPACE "    Default: %" PRIu64 " usec (" __TIME_FORMAT__ ")\n" \
                                            SHOW_INFO_SPACE "-%c: Interval between two consecutive samples aka monitoring frequency.\n" \
                                            SHOW_INFO_SPACE "    Default: %" PRIu64 " usec (" __TIME_FORMAT__ ")\n" \
                                            SHOW_INFO_SPACE "-%c: Threshold of packets per second the Runner can handle in IDLE.\n" \
                                            SHOW_INFO_SPACE "    Default: %" PRIu64 " pps\n"
#define USAGE_STRING_PARMS_LIST(dft_cfg) \
                                            ACT_USAGE_LOG_LEVEL_PARAMS, \
                                            SHELL_TIME_TO_MONITOR_TRAFFIC, GET_SYSTEM_ACT_STATE_DESC(_BSPS_ACTIVE), GET_SYSTEM_ACT_STATE_DESC(_BSPS_IDLE), \
                                            (dft_cfg).ttm_usec, PARSE_USEC((dft_cfg).ttm_usec), \
                                            SHELL_INT_BETWEEN_SAMPLES, \
                                            (uint64_t)(dft_cfg).samp_int_usec, PARSE_USEC((dft_cfg).samp_int_usec), \
                                            SHELL_HL_PKT_THRESHOLD, \
                                            (dft_cfg).low_threshold_pps

#define RUNTIME_STRING_TEMPLATE             ACT_RUNTIME_LOG_LEVEL_FMT \
                                            SHOW_INFO_SPACE "Monitor thread stack size:                                  %" PRIu32 " Bytes.\n" \
                                            SHOW_INFO_SPACE "Time interval between two consecutive RDPA samples:         %" PRIu32 " usec (" __TIME_FORMAT__ ").\n" \
                                            SHOW_INFO_SPACE "Time to monitor in %s state before switching to %s:\n" \
                                            SHOW_INFO_SPACE "                                                            %" PRIu64 " usec (" __TIME_FORMAT__ ").\n" \
                                            SHOW_INFO_SPACE "Max RDPA packets high threshold:                            %" PRIu64 " Pkts/second.\n" \
                                            SHOW_INFO_SPACE "Max RDPA packets low threshold:                             %" PRIu64 " Pkts/second.\n" \
                                            SHOW_INFO_SPACE "Minimum number of available RDPA dispatch buffers:          %" PRIu64 ".\n"
#define RUNTIME_STRING_PARAMS_LIST(data)                                                ACT_RUNTIME_LOG_LEVEL_PARAMS(tu_log_level), \
                                            (uint32_t)local_data.stack_size, \
                                            (data).samp_int_usec, PARSE_USEC((data).samp_int_usec), \
                                            GET_SYSTEM_ACT_STATE_DESC(_BSPS_ACTIVE), GET_SYSTEM_ACT_STATE_DESC(_BSPS_IDLE), \
                                            (data).ttm_usec, PARSE_USEC((data).ttm_usec), \
                                            (data).high_threshold_pps, \
                                            (data).low_threshold_pps, \
                                            (data).buffavail_min_threshold

/**/
typedef struct {
    int dft_prm_fd;
    int prm_fd;
    int en_fd;
    int state_fd;
    struct pollfd poll;
    BOOL is_initialized;
} pwr_mon_sysfs_t;
/**
 * @brief External (idlepwrd) pstate / notify state for this monitor
 */
typedef struct
{
    pthread_mutex_t mutex;
    BOOL flag; /* TRUE if updated by ext_mod_event (another monitor vote path) */
} pwr_mon_ext_mod_t;
/**/
typedef struct {
    pwr_mon_sysfs_t sysfs;
    pwr_mon_cfg_t   cfg;
#if defined(CONFIG_BCM968880)
    pwr_mon_ext_mod_t ext_mod;
#endif /* defined(CONFIG_BCM968880) */
} pwr_mon_ctrl_t;

/************* F O R W A R D  D E C L A R A T I O N S *************/
static void                    *monitor               (void *in);
/***** C A L L B A C K S ******/
static idlepwrd_status_t       start_async_monitor    (void *in);
static idlepwrd_status_t       stop_async_monitor     (void);
static bcm_system_act_state_t  get_state              (void);
/******* H E L P E R S ********/
static void                    flush_pfd              (struct pollfd *pfd, const uint32_t retries_n);
static bcm_system_act_state_t  poll_evt_2_pwr_state   (short revents);
static int                     mon_init               (const pwr_mon_cfg_t *cfg, pwr_mon_sysfs_t *sysfs);
static int                     read_dft_mon_params    (const int fd, pwr_mon_cfg_t *data);
#if defined(CONFIG_BCM968880)
static void                    ext_mod_event          (const uint8_t mid, const uint8_t eid,
                                                       const bcm_system_act_state_t exec_state);
static void                    update_mon_pstate      (const int fd, const bcm_system_act_state_t state);
static int                     read_mon_pstate        (const int fd, bcm_system_act_state_t *pwr_state);
static void                    sync_ext_mod_pstate    (pwr_mon_ctrl_t *ctrl, pwr_mon_sysfs_t *sysfs);
#endif /* defined(CONFIG_BCM968880) */
static int                     parse_program_args     (int argc, char **argv, pwr_mon_cfg_t *data);
static int                     format_usage           (char *buf, size_t bufsz);
static int                     format_runtime         (char *buf, size_t bufsz);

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
    .stack_size = RUNNER_ACT_MON_THR_STACK_SIZE,
    .proprietary = (pwr_mon_ctrl_t [])
    {
        [0] = 
        {
            .sysfs = 
            {
                .dft_prm_fd = -1,
                .prm_fd = -1,
                .en_fd = -1,
                .state_fd = -1,
                .poll = 
                {
                    .fd = -1,
                },
            },
#if defined(CONFIG_BCM968880)
            .ext_mod =
            {
                .flag = FALSE,
                .mutex = PTHREAD_MUTEX_INITIALIZER,
            },
#endif /* defined(CONFIG_BCM968880) */
        },
    },
};

/**************** I N L I N E  F U N C T I O N S ******************/
/**
 * @brief 
 * @todo move it to gpsm_api.h
 * @param file_path 
 * @param flags 
 * @param fd 
 * @return int 
 */
static inline int open_fd(const char *file_path, const int flags, int *pfd)
{
    int fd = -1;
    if ((NULL != file_path) && (NULL != pfd))
    {
        if (-1 == *pfd)
        {
            errno = 0;
            if (-1 == (*pfd = open(file_path, flags)))
            {
                print_log(ERROR, "Failed to open %s, reason: %s", file_path, strerror(errno));
            }
        }
        else
        {
            print_log(WARNING, "%s is already opened", file_path);
        }
        fd = *pfd;
    }
    else
    {
        print_log(ERROR, "File %s, fd ptr %p", file_path, pfd);
    }

    return fd;
}
/**
 * @brief 
 * @todo move it to gpsm_api.h
 * @param fd 
 */
static inline void close_fd(int * pfd)
{
    if (NULL != pfd)
    {
        if (-1 != *pfd)
        {
            close(*pfd);
            *pfd = -1;
        }
        else
        {
            print_log(WARNING, "File is already closed");
        }
    }
    else
    {
        print_log(ERROR, "pfd is NULL");
    }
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
    /* Load Runner PWM API */
    static activity_func_set_t api = 
    {
        .start = start_async_monitor,
        .stop = stop_async_monitor,
        .get_state = get_state,
#if defined(CONFIG_BCM968880)
        .ext_mod_event = ext_mod_event,
#endif /* defined(CONFIG_BCM968880) */
    };
    activity_func_set_t *fs = NULL;
    pwr_mon_ctrl_t *ctrl = (pwr_mon_ctrl_t *)local_data.proprietary;
    pwr_mon_cfg_t *cfg = &ctrl->cfg;
    pwr_mon_sysfs_t *sysfs = &ctrl->sysfs;

    if ((-1 != open_fd(PWR_MON_DFT_PRMS_PATH, O_RDONLY | O_CLOEXEC | O_NONBLOCK, &sysfs->dft_prm_fd)) &&
        (-1 != open_fd(PWR_MON_PRMS_PATH, O_WRONLY | O_CLOEXEC | O_NONBLOCK, &sysfs->prm_fd)) &&
        (-1 != open_fd(PWR_MON_EN_PATH, O_WRONLY | O_CLOEXEC | O_NONBLOCK, &sysfs->en_fd))  &&
        (-1 != open_fd(PWR_MON_PSTATE_PATH, O_RDWR | O_CLOEXEC | O_NONBLOCK, &sysfs->state_fd)) &&
        (-1 != open_fd(PWR_MON_DEV_PATH, O_RDONLY | O_CLOEXEC | O_NONBLOCK, &sysfs->poll.fd)) &&
        (0 == parse_program_args(argc, argv, cfg)))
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
    int rc = 0;
    pwr_mon_ctrl_t *ctrl = (pwr_mon_ctrl_t *)local_data.proprietary;
    pwr_mon_sysfs_t *sysfs = &ctrl->sysfs;

    print_log(DBG, "Terminating monitor session ...");

    close_fd(&sysfs->dft_prm_fd);
    close_fd(&sysfs->prm_fd);

    if (-1 != sysfs->en_fd)
    {
        /* Disable monitoring */
        ssize_t __unused_wr __attribute__((unused));
        __unused_wr = write(sysfs->en_fd, PWR_MON_DISABLE, strlen(PWR_MON_DISABLE));
    }
    close_fd(&sysfs->en_fd);
    close_fd(&sysfs->state_fd);
    /**
    After disabling monitor pwr_mon switches back to default (Active) state 
    (just in case the current state was IDLE) and sends back respective notification, 
    this notification must be flushed for session to come
    */
    if ((TRUE == sysfs->is_initialized) && (-1 != sysfs->poll.fd))
    {
        flush_pfd(&sysfs->poll, DEFAULT_FLUSH_PFD_RETRIES_N);
    }
    close_fd(&sysfs->poll.fd);

    return rc;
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
 * @brief Runner monitor worker launched asynchronously by start_async_monitor
 * @param in 
 * @return void* 
 */
static void *monitor(void *in) 
{
    pwr_mon_cfg_t *cfg = &((pwr_mon_ctrl_t *)local_data.proprietary)->cfg;
    pwr_mon_sysfs_t *sysfs = &((pwr_mon_ctrl_t *)local_data.proprietary)->sysfs;

    if (-1 != mon_init(cfg, sysfs))
    {
        for (sysfs->poll.events = PWR_MON_POLL_DATA_MASK; (TRUE == g_data.do_run); )
        {
            if ((0 < poll(&sysfs->poll, 1, DEFAULT_PWM_EVENT_POLL_TIMEOUT_MSEC)) &&
                (sysfs->poll.revents & PWR_MON_POLL_DATA_MASK) && 
                (TRUE == g_data.do_run)) 
            {
                local_data.pib.notify(poll_evt_2_pwr_state(sysfs->poll.revents) , local_data.pib.id, __SHORT__FILE__NAME__);
                print_log(DBG, "state: %s, sysfs->poll.revents %02X", GET_SYSTEM_ACT_STATE_DESC(get_state()), sysfs->poll.revents);
            }
#if defined(CONFIG_BCM968880)
            /* No pwr_mon poll event: apply idlepwrd-driven state to pstate sysfs when flagged. */
            else if (TRUE == g_data.do_run)
            {
                sync_ext_mod_pstate((pwr_mon_ctrl_t *)local_data.proprietary, sysfs);
            }
#endif /* defined(CONFIG_BCM968880) */
        }
    }

    print_log(DBG, "Exiting thread ...");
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
/**
 * @brief Format the module usage string (snprintf convention).
 *        Reads default monitor parameters from sysfs to populate default values.
 * @param buf    Buffer to write into, or NULL for measurement only.
 * @param bufsz  Usable size of buf (ignored when buf is NULL).
 * @return Number of characters that would be written (excl. NUL), or -1 on error.
 */
static int format_usage(char *buf, size_t bufsz)
{
    pwr_mon_cfg_t dft_cfg = {0};

    if (-1 == read_dft_mon_params(
            ((pwr_mon_ctrl_t *)local_data.proprietary)->sysfs.dft_prm_fd, &dft_cfg))
        return -1;
    return snprintf(buf, bufsz, USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST(dft_cfg));
}
/**
 * @brief Format the module runtime-configuration string (snprintf convention).
 * @param buf    Buffer to write into, or NULL for measurement only.
 * @param bufsz  Usable size of buf (ignored when buf is NULL).
 * @return Number of characters that would be written (excl. NUL), or -1 on error.
 */
static int format_runtime(char *buf, size_t bufsz)
{
    pwr_mon_ctrl_t *ctrl = (pwr_mon_ctrl_t *)local_data.proprietary;

    return snprintf(buf, bufsz, RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST(ctrl->cfg));
}
/**
 * @brief 
 * @param pfd 
 * @param retries_n 
 */
static void flush_pfd(struct pollfd *pfd, const uint32_t retries_n)
{
    if (pfd->fd)
    {
        uint32_t retry;
        for (retry = 0; retry < retries_n; retry++)
        {
            errno = 0;
            if (-1 == poll(pfd, 1, DEFAULT_PWM_EVENT_POLL_TIMEOUT_MSEC))
            {
                print_log(ERROR, "Failed to poll, reason: %s", strerror(errno));
            }
        }
    }
}
/**
 * @brief 
 * @param revents 
 * @return bcm_system_act_state_t 
 */
static bcm_system_act_state_t poll_evt_2_pwr_state(short revents)
{
    return (PWR_MON_POLL_ACTIVE_STATE == (revents & PWR_MON_POLL_ACTIVE_STATE)) ? _BSPS_ACTIVE : _BSPS_IDLE;
}
/**
 * @brief 
 * @param cfg 
 * @param sysfs 
 * @return int 
 */
static int mon_init(const pwr_mon_cfg_t *cfg, pwr_mon_sysfs_t *sysfs)
{
    int rc;
    char mon_params[256];

    snprintf(mon_params, sizeof(mon_params), SET_PWR_MON_PARAMS_FORMAT, 
            cfg->samp_int_usec,
            cfg->high_threshold_pps,
            cfg->low_threshold_pps,
            cfg->buffavail_min_threshold,
            cfg->ttm_usec);
    print_log(TRACE, "mon_params: %s", mon_params);

    if(-1 == (rc = write(sysfs->prm_fd, mon_params, strlen(mon_params))))
    {
        print_log(ERROR, "Failed to write to mon_params file, reason %s", strerror(errno));
    }
    else if(-1 == (rc = write(sysfs->en_fd, PWR_MON_ENABLE, strlen(PWR_MON_ENABLE))))
    {
        print_log(ERROR, "Failed to write to mon_enable file, reason %s", strerror(errno));
    }
    else
    {
       sysfs->is_initialized = TRUE;
    }

    return rc;
}
 /**
 * @brief Reads default platform related monitoring parameters
  * @param fd 
  * @param data 
  * @return int 
  */
static int read_dft_mon_params(const int fd, pwr_mon_cfg_t *data)
{
    int rc = 0;
    char buf[256] = {0};
    ssize_t n;

    errno = 0;
    if(0 >= (n = read(fd, buf, sizeof(buf) - 1)))
    {
        print_log(ERROR, "Failed to read default monitor params file, reason: %s", strerror(errno));
        rc = -1;
    }
    else
    {
        buf[n] = '\0';
        if (PWR_MON_PARAMS_NUM != sscanf(buf, SET_PWR_MON_PARAMS_FORMAT, 
                                         &data->samp_int_usec,
                                         &data->high_threshold_pps,
                                         &data->low_threshold_pps,
                                         &data->buffavail_min_threshold,
                                         &data->ttm_usec))
        {
            print_log(ERROR, "Failed to read default monitor parameters");
            rc = -1;
        }
        /* Reset the file offset to the beginning */
        if (-1 ==  lseek(fd, 0, SEEK_SET))
        {
            print_log(WARNING, "Failed to reset file offset");
        }
    }

    return rc;
}

#if defined(CONFIG_BCM968880)
/**
 * @brief idlepwrd notifies mutual monitor power-state updates (optional hook).
 * @param mid initiating state change monitor index
 * @param eid related executor index, or BCM_ACT_PWR_EXEC_ID_NONE when not executor-driven
 * @param exec_state new power state 
 */
static void ext_mod_event(const uint8_t mid, const uint8_t eid,
                                   const bcm_system_act_state_t exec_state)
{
    pwr_mon_ctrl_t *ctrl = (pwr_mon_ctrl_t *)local_data.proprietary;

    print_log(DBG, "mid: %d, eid: %d, exec_state: %s", mid, eid, GET_SYSTEM_ACT_STATE_DESC(exec_state));
    pthread_mutex_lock(&ctrl->ext_mod.mutex);
    if (mid != local_data.pib.id)
    {
        print_log(DBG, "Externally updating monitor power state to %s", GET_SYSTEM_ACT_STATE_DESC(exec_state));
        ctrl->ext_mod.flag = TRUE;
    }
    else
    {
        ctrl->ext_mod.flag = FALSE;
    }
    pthread_mutex_unlock(&ctrl->ext_mod.mutex);
}
/**
 * @brief Updates K-Space monitor P-State
 * @param fd 
 * @param state 
 */
static void update_mon_pstate(const int fd, const bcm_system_act_state_t state)
{
    char state_str[32];
    snprintf(state_str, sizeof(state_str), "%d", (int)state);

    if (-1 == write(fd, state_str, strlen(state_str)))
    {
        print_log(ERROR, "Failed to write to monitor P-State file, reason: %s", strerror(errno));
    }
    /* Reset the file offset to the beginning */
    if (-1 == lseek(fd, 0, SEEK_SET))
    {
        print_log(WARNING, "Failed to reset file offset");
    }
}
/**
 * @brief Reads K-Space monitor P-State
 * @param fd 
 * @param pwr_state 
 * @return int 
 */
__attribute__((unused)) static int read_mon_pstate(const int fd, bcm_system_act_state_t *pwr_state)
{
    int rc = 0;
    char buf[256] = {0};
    ssize_t n;
    int tmp;

    errno = 0;
    if (0 >= (n = read(fd, buf, sizeof(buf) - 1)))
    {
        print_log(ERROR, "Failed to read monitor P-State file, reason: %s", strerror(errno));
        rc = -1;
    }
    else
    {
        buf[n] = '\0';
        if (1 != sscanf(buf, "%d", &tmp))
        {
            print_log(ERROR, "Failed to read monitor P-State: '%s'", buf);
            rc = -1;
        }
        else
        {
            *pwr_state = (bcm_system_act_state_t)tmp;
        }
        /* Reset the file offset to the beginning */
        if (-1 == lseek(fd, 0, SEEK_SET))
        {
            print_log(WARNING, "Failed to reset file offset");
        }
    }

    return rc;
}
/**
 * @brief After idlepwrd ext_mod_event, reconcile pstate sysfs with get_state() when flagged.
 */
static void sync_ext_mod_pstate(pwr_mon_ctrl_t *ctrl, pwr_mon_sysfs_t *sysfs)
{
    pthread_mutex_lock(&ctrl->ext_mod.mutex);
    if (TRUE == ctrl->ext_mod.flag)
    {
        ctrl->ext_mod.flag = FALSE;
        pthread_mutex_unlock(&ctrl->ext_mod.mutex);

        update_mon_pstate(sysfs->state_fd, get_state());
    }
    else
    {
        pthread_mutex_unlock(&ctrl->ext_mod.mutex);
    }
}
#endif /* defined(CONFIG_BCM968880) */

/**
 * @brief Parses and validates command line parameters
 * @param argc 
 * @param argv 
 * @param stack_mode 
 * @param data 
 * @return int 
 */
static int parse_program_args(int argc, char **argv, pwr_mon_cfg_t *data)
{
    pwr_mon_ctrl_t *ctrl = (pwr_mon_ctrl_t *)local_data.proprietary;
    int rc = read_dft_mon_params(ctrl->sysfs.dft_prm_fd, data);

    if (-1 != rc)
    {
        const gpc_parse_opt_desc_t descs[] =
        {
            GPC_LOG_LEVEL_OPT_DESC(SHELL_IDLEPWD_LOG_LEVEL_PARAM, tu_log_level),
            {
                .opt_char   = SHELL_TIME_TO_MONITOR_TRAFFIC,
                .min_val    = MIN_PWR_MON_TTM_USEC,
                .max_val    = MAX_PWR_MON_TTM_USEC,
                .type       = _GPC_POT_U64,
                .dst        = &data->ttm_usec,
                .setter     = NULL,
                .setter_ctx = NULL
            },
            {
                .opt_char   = SHELL_INT_BETWEEN_SAMPLES,
                .min_val    = MIN_PWR_MON_INTERVAL_USEC,
                .max_val    = MAX_PWR_MON_INTERVAL_USEC,
                .type       = _GPC_POT_U32,
                .dst        = &data->samp_int_usec,
                .setter     = NULL,
                .setter_ctx = NULL
            },
            {
                .opt_char   = SHELL_HL_PKT_THRESHOLD,
                .min_val    = MIN_PWR_MON_LOW_THRESHOLD_PPS,
                .max_val    = MAX_PWR_MON_LOW_THRESHOLD_PPS,
                .type       = _GPC_POT_U64,
                .dst        = &data->low_threshold_pps,
                .setter     = NULL,
                .setter_ctx = NULL
            },
        };
        rc = gpc_parse_program_args(argc, argv, descs, sizeof(descs) / sizeof(descs[0]));
    }
    return rc;
}