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
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <limits.h>
#include <sys/file.h>
#include <inttypes.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <bcmtypes.h>

#ifdef BUILD_WANCONF
#include <wanconf_api.h>
#endif /* BUILD_WANCONF */

#ifdef GPON_PWM
#include <gponctl_api.h>
#include <bcm_ploam_api.h>
#endif /* GPON_PWM */

#include "gpsm_api.h"

/************* F O R W A R D  D E C L A R A T I O N S *************/
/***** C A L L B A C K S ******/
static int nl_cb_parse_params(struct nl_msg *msg, void *arg);
static int nl_cb_finish(struct nl_msg *msg, void *arg);
static int nl_cb_error(struct sockaddr_nl *nla, struct nlmsgerr *err, void *arg);

/******* H E L P E R S ********/
static int nla_put_parameters(struct nl_msg *msg, const nl_attribute_set_t *attr_set);
static int nla_get_parameters(nl_attribute_set_t *attr_set, const struct nlattr **tb);

/********************** S H A R E D  D A T A **********************/
int kmsg_fd = -1;
char program_name[256] = {0};

/**************************** A P I ******************************/
/**
 * @brief Generic argument parser driven by a descriptor array.
 *        Builds the getopt optstring from descs[], iterates options, validates
 *        each value and assigns it (DIRECT mode) or delegates to a callback
 *        (CUSTOM mode).  Resets optind before returning so subsequent getopt
 *        calls in the same process start fresh.
 * @param argc  Argument count as received by the calling module.
 * @param argv  Argument vector.
 * @param descs Array of option descriptors (one entry per supported option).
 * @param ndesc Number of elements in descs[].
 * @return int  0 on success, -1 if an unrecognised option is encountered.
 */
int gpc_parse_program_args(int argc, char **argv, const gpc_parse_opt_desc_t *descs, uint32_t ndesc)
{
    char               optstr[2 * ndesc + 1]; /* upper bound: each opt + optional ':' + NUL */
    uint32_t           i, j;
    int                ch, rc = 0;
    unsigned long long tmp;

    for (i = 0, j = 0; i < ndesc; i++)
    {
        optstr[j++] = (char)descs[i].opt_char;
        if (_GPC_POT_FLAG != descs[i].type)
        {
            /* numeric options require an argument */
            optstr[j++] = ':';
        }
    }
    optstr[j] = '\0';

    for (; (-1 != rc) && (-1 != (ch = getopt(argc, argv, optstr))); )
    {
        for (i = 0; (i < ndesc) && (descs[i].opt_char != ch); i++)
            ;

        if (i < ndesc)
        {
            if (_GPC_POT_FLAG == descs[i].type)
            {
                if (NULL != descs[i].setter)
                {
                    descs[i].setter(1, descs[i].setter_ctx);
                }
                else if (NULL != descs[i].dst)
                {
                    *(BOOL *)descs[i].dst = TRUE;
                }
                if (NULL != descs[i].param_name)
                    print_log(DBG, "arg -%c (%s): flag set", descs[i].opt_char, descs[i].param_name);
            }
            else if (TRUE == read_strtoull(&tmp, optarg))
            {
                if (NULL != descs[i].setter)
                {
                    descs[i].setter(tmp, descs[i].setter_ctx);
                }
                else if ((descs[i].min_val <= tmp) &&
                         (descs[i].max_val >= tmp))
                {
                    if (_GPC_POT_U64 == descs[i].type)
                    {
                        *(uint64_t *)descs[i].dst = (uint64_t)tmp;
                    }
                    else
                    {
                        *(uint32_t *)descs[i].dst = (uint32_t)tmp;
                    }
                }
                if (NULL != descs[i].param_name)
                    print_log(DBG, "arg -%c (%s): %llu", descs[i].opt_char, descs[i].param_name, tmp);
            }
        }
        else
        {
            /* Invalid argument, getopt prints error message */
            rc = -1;
        }
    }
    optind = 1; /* Reset opt index for the next caller */
    return rc;
}
/**
 * @brief Allocate and populate a heap string via a caller-supplied formatter.
 *        Calls fmt(NULL, 0) to measure the required length, malloc(length+1)
 *        to allocate, then fmt(buf, length+1) to fill.
 * @param fmt   Formatter callback (snprintf convention).
 *              Return value < 0 signals a prerequisite error; the function
 *              will return NULL without allocating.
 * @param size  If non-NULL, receives the string length (excluding NUL). zero if formatter error or allocation failure.
 * @return      Heap-allocated NUL-terminated string (caller must free()),
 *              or NULL on formatter error or allocation failure.
 */
char *gpc_alloc_info_string(gpc_info_format_fp fmt, uint32_t *size)
{
    char *info   = NULL;
    int   length = fmt(NULL, 0);

    if ((0 < length) && 
        (NULL != (info = (char *)malloc((uint32_t)length + 1))))
    {
        fmt(info, (size_t)length + 1);
    }

    if (NULL == info)
    {
        length = 0;
    }

    if (NULL != size)
    {
        *size = (uint32_t)length;
    }

    return info;
}
/**
 * @brief Transform the current process into a background daemon using double-fork technique
 * @return int 0 on success, -1 on failure
 */
int daemonize(void)
{
    pid_t pid;
    int fd;
    long max_fd;

    /* First fork: Create child process and exit parent */
    /* This returns control to the shell and ensures we're not a process group leader */
    pid = fork();
    if (0 > pid)
    {
        return -1;  /* Fork failed */
    }
    if (0 < pid)
    {
        exit(0);    /* Exit parent process */
    }

    /* Child continues here */
    /* Create new session and become process group leader */
    /* This detaches from controlling terminal */
    if (0 > setsid())
    {
        return -1;
    }

    /* Ignore SIGHUP signal */
    /* This ensures the process persists after session leader exits */
    signal(SIGHUP, SIG_IGN);

    /* Second fork: Fork again and exit first child (session leader) */
    /* This ensures the grandchild cannot re-acquire a controlling terminal */
    pid = fork();
    if (0 > pid)
    {
        return -1;  /* Fork failed */
    }
    if (0 < pid)
    {
        exit(0);    /* Exit first child (session leader) */
    }

    /* Grandchild continues here - this is our daemon process */

    /* Set file creation mask to 0 */
    /* This gives the daemon full control over file permissions */
    umask(0);

    /* Change working directory to root */
    /* This prevents the daemon from pinning any mounted file systems */
    if (0 > chdir("/"))
    {
        return -1;
    }

    /* Close all open file descriptors except stdin, stdout, stderr */
    /* We keep stdin/stdout/stderr open until after we redirect them */
    max_fd = sysconf(_SC_OPEN_MAX);
    if (0 > max_fd)
    {
        max_fd = 1024;  /* Fallback if sysconf fails */
    }

    /* Start from STDERR_FILENO + 1 to skip stdin, stdout, stderr */
    for (fd = STDERR_FILENO + 1; max_fd > fd; fd++)
    {
        (void)close(fd);  /* Ignore errors - EBADF is expected */
    }

    /* Redirect standard file descriptors to /dev/null */
    /* This prevents any accidental output to terminal */
    fd = open("/dev/null", O_RDWR);
    if (0 > fd)
    {
        return -1;
    }
    
    /* Redirect stdin to /dev/null */
    if (0 > dup2(fd, STDIN_FILENO))
    {
        close(fd);
        return -1;
    }
    
    /* Redirect stdout to /dev/null */
    if (0 > dup2(fd, STDOUT_FILENO))
    {
        close(fd);
        return -1;
    }
    
    /* Redirect stderr to /dev/null */
    if (0 > dup2(fd, STDERR_FILENO))
    {
        close(fd);
        return -1;
    }

    /* Always close the temporary fd. 
     * dup2 has already duplicated it into 0, 1, and 2.
     */
     close(fd);

    /* Open /dev/kmsg for kernel message logging */
    kmsg_fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    if (0 > kmsg_fd)
    {
        return -1;  /* Failed to open /dev/kmsg */
    }

    return 0;
}
/**
 * @brief Cleans up daemon resources by closing kernel message logging
 * @note Should be called before process termination if daemonize() was called
 */
void undaemonize(void)
{
    if (0 <= kmsg_fd)
    {
        close(kmsg_fd);
        kmsg_fd = -1;
    }
}
/**
 * @brief Checks if the runtime system belongs to GPON family
 * @return BOOL TRUE if belongs to GPON family, FALSE otherwise
 */
BOOL is_runtime_gpon(void)
{
#ifdef BUILD_WANCONF
    if (wanconf_is_gpon_variant())
        return TRUE;
#endif
    return FALSE;
}
/**
 * @brief Initializes Netlink socket
 * @param sock Netlink event socket listener (output parameter)
 * @param family_id Relevant family id to communicate with subscribed kernel module (output parameter)
 * @param family Netlink family name
 * @param group Netlink family group name
 * @param rcv_delay Receive timeout delay (NULL for default timeout)
 * @return int 0 for success, -1 otherwise
 */
int init_nl(struct nl_sock **sock, int *family_id, const char *family, const char *group, const struct timeval *rcv_delay)
{
    int grp_id, rc = -1;

    clean_nl(sock); 
    if (NULL == (*sock = nl_socket_alloc()))
    {
        print_log(ERROR, "Unable to allocate nl socket.");
        return -1;
    }

    /* Disable seq checks on multicast sockets */
    nl_socket_disable_seq_check(*sock);
    nl_socket_disable_auto_ack(*sock);

    /* Connect to Netlink socket */
    if (0 > nl_connect_trx_tmo(*sock, NETLINK_GENERIC, 
                                NULL, 
                                rcv_delay ? &NORMALIZED_TIMEVAL(rcv_delay->tv_sec, rcv_delay->tv_usec) : 
                                            &NORMALIZED_TIMEVAL(DEFUALT_NL_RECV_TIMEOUT_SEC, DEFUALT_NL_RECV_TIMEOUT_USEC)))
    {
        print_log(ERROR, "Unable to connect to Netlink.");
    }
    else if (0 > (*family_id = genl_ctrl_resolve(*sock, family)))
    {
        print_log(ERROR, "Unable to resolve family name %s, rc %d.", family, *family_id);
    }
    else if (0 > (grp_id = genl_ctrl_resolve_grp(*sock, family, group)))
    {
        print_log(ERROR, "Unable to resolve group name for %s.", group);
    }
    else if (0 > (rc = nl_socket_add_membership(*sock, grp_id)))
    {
        print_log(ERROR, "Unable to join group %s, rc %d.", group, rc);
    }

    return rc;
}
/**
 * @brief Cleans and frees Netlink socket resources
 * @param sock Netlink event socket listener (input/output parameter, set to NULL on success)
 * @return int 0 on success
 */
int clean_nl(struct nl_sock **sock)
{
    int rc = 0;
    if (NULL != *sock)
    {
        nl_socket_free(*sock);
        *sock = NULL;
    }
    return rc;
}
/**
 * @brief Un/subscribes to Netlink kernel event
 * @param sock Netlink event socket listener (input/output parameter)
 * @param pid -1 for unsubscribe, PID for subscribe
 * @param family Netlink family name
 * @param group Netlink family group
 * @param cmd Netlink command type
 * @param attr_set Netlink attribute set to send with the message
 * @return int 0 on success, -1 on failure
 */
int set_nl_session(struct nl_sock **sock, uint32_t pid,
                   const char *family, const char *group,
                   const char cmd, const nl_attribute_set_t *attr_set)
{
    return set_nl_session_rcv_tout(sock, pid, family, group, cmd, attr_set, NULL);
}
/**
 * @brief Un/subscribes to Netlink kernel event with custom receive timeout
 * @param sock Netlink event socket listener (input/output parameter)
 * @param pid -1 for unsubscribe, PID for subscribe
 * @param family Netlink family name
 * @param group Netlink family group
 * @param cmd Netlink command type
 * @param attr_set Netlink attribute set to send with the message
 * @param recv_tout Receive timeout period while waiting for response (NULL for default)
 * @return int 0 on success, -1 on failure
 */
int set_nl_session_rcv_tout(struct nl_sock **sock, uint32_t pid,
                            const char *family, const char *group,
                            const char cmd, const nl_attribute_set_t *attr_set, 
                            const struct timeval *recv_tout)
{

    int family_id = -1, rc = 0;
    struct nl_msg *msg = NULL;

    if (0 > init_nl(sock, &family_id, family, group, recv_tout))
    {
        rc = -1;
    }
    else if (NULL == (msg = nlmsg_alloc()))
    {
        print_log(ERROR, "Failed to allocate Netlink message.");
        rc = -1;
    }
    else if (NULL == genlmsg_put(msg, pid, NL_AUTO_SEQ, family_id, 0, NLM_F_REQUEST, cmd, 0))
    {
        print_log(ERROR, "Failed to put Netlink header.");
        rc = -ENOMEM;
    }
    else if (0 != (rc = nla_put_parameters(msg, attr_set)))
    {
        print_log(ERROR, "Failed to put Netlink parameter/s.");
    }
    else if (0 >= nl_send_auto(*sock, msg))
    {
        rc = -1;
        print_log(ERROR, "Failed to send Netlink message.");
    }

    if (NULL != msg)
    {
        nlmsg_free(msg);
    }
    return rc;
}
/**
 * @brief Netlink response listener - waits for and parses Netlink response messages
 * @param sock Netlink socket to receive messages from
 * @param nl_params_set Netlink parameters set structure for parsing response
 * @return int 0 on success, error code on failure
 */
int read_nl_response(struct nl_sock *sock, nl_params_set_t *nl_params_set)
{

    int rc = 0, ret;
    struct nl_cb *cb;

    if (NULL == (cb = nl_cb_alloc(NL_CB_DEFAULT)))
    {

        print_log(ERROR, "Failed to allocate callback container");
    }
    else if (NLE_SUCCESS != (ret = nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, nl_cb_parse_params, nl_params_set)))
    { /* Register callbacks */

        print_log(ERROR, "Failed to set Valid-Custom callback, reason: %s (%d)",
                  strerror(-ret), ret);
    }
    else if (NLE_SUCCESS != (ret = nl_cb_set(cb, NL_CB_FINISH, NL_CB_CUSTOM, nl_cb_finish, &rc)))
    {

        print_log(ERROR, "Failed to set Finish-Custom callback, reason: %s (%d)",
                  strerror(-ret), ret);
    }
    else if (NLE_SUCCESS != (ret = nl_cb_err(cb, NL_CB_CUSTOM, nl_cb_error, &rc)))
    {

        print_log(ERROR, "Failed to set Error callback, reason: %s (%d)",
                  strerror(-ret), ret);
    }
    else if ((0 > (ret = nl_recvmsgs(sock, cb)) || (0 != rc)))
    { /* Wait for response */

        print_log(ERROR, "Failed to read Netlink message:\n\ti.  %s (%d)\n\tii. %s (%d)",
                  strerror(-rc), rc, strerror(-ret), ret);
    }

    if (cb)
        nl_cb_put(cb);

    return rc;
}
/**
 * @brief Waits for and receives kernel Netlink event notification
 * @note Non-blocking, wakes up each period of time set in sock (setsockopt)
 * @param sock Netlink socket to receive notifications from
 * @param buff Preallocated buffer for inter-space communication (unused)
 * @return int Number of received bytes on success, -1 on failure and timeout
 */
int wait_4_nl_notification(struct nl_sock *sock, void **buff __attribute__((unused)))
{
    struct sockaddr_nl addr = {0};
    struct ucred *creds = NULL;
    unsigned char *msg = NULL;
    int rc;

    print_log(TRACE, "Start listenning");
    rc = nl_recv(sock, &addr, &msg, &creds);
    print_log(TRACE, "Stop listenning");
    if (msg)
    {
        free(msg);
    }

    return rc;
}
/**
 * @brief Checks whether this process is the only one resident in the system
 * @param app_name Application name used to construct the PID file path
 * @return int PID file descriptor if the process is a singleton, -1 otherwise
 */
int lock_process(const char *app_name)
{
    int pid_file = -1;
 
    if (NULL == app_name)
    {
        print_log(ERROR, "app_name parameter is NULL");
    }
    else
    {
        char pid_file_path[strlen(app_name) + strlen(PID_FILE_TEMPLATE) + 1];

        snprintf(pid_file_path, sizeof(pid_file_path), PID_FILE_TEMPLATE, app_name);
        if ((-1 != (pid_file = open(pid_file_path, O_CREAT | O_RDWR | O_CLOEXEC, 0666))) &&
            (0 != flock(pid_file, LOCK_EX | LOCK_NB)) &&
            (EWOULDBLOCK == errno))
        {
            pid_file = -1;
        }
    }

    return pid_file;
}
/**
 * @brief Releases the process lock by closing the PID file descriptor and removing the PID file
 * @param fd Pointer to the PID file descriptor obtained from lock_process()
 * @param app_name Application name used to construct the PID file path
 */
void unlock_process(int *fd, const char* app_name)
{
    if ((NULL != app_name) && (NULL != fd) && (-1 != *fd))
    {
        char pid_file_path[strlen(app_name) + strlen(PID_FILE_TEMPLATE) + 1];

        snprintf(pid_file_path, sizeof(pid_file_path), PID_FILE_TEMPLATE, app_name);
        errno = 0;
        if (-1 == close(*fd))
        {
            print_log(ERROR, "Failed to close %s file, reason: %s", pid_file_path, strerror(errno));
        }
        else
        {
            *fd = -1;
            errno = 0;
            if (-1 == remove(pid_file_path))
            {
                print_log(ERROR, "Failed to remove %s file, reason: %s", pid_file_path, strerror(errno));
            }
        }
    }
}
/**
 * @brief Creates a thread object
 * @note Not thread safe - to make it thread safe, synchronize the call to this method
 * @param out Output IPC data structure containing thread ID
 * @param pthread_worker_fun Thread worker function to execute
 * @param attr Thread attributes (NULL for default attributes)
 * @param worker_data Data to pass to the worker function
 * @return int 0 on success, error code on failure
 */
int create_thread(ipc_data_t *out, 
                  pthread_worker_fp pthread_worker_fun, 
                  const pthread_attr_t *attr, void *worker_data)
{
    int rc = -1;
    if ((pthread_t)-1 == out->tid) 
    {
        print_log(DBG, "Start worker thread");
        if (0 != (rc = pthread_create(&out->tid, attr, pthread_worker_fun, worker_data))) 
        {
            print_log(ERROR, "Failed to start, reason: %s.", strerror(rc));
        }
    }
    else
    {
        print_log(WARNING, "Thread  %" PRIu64 " is already launched", (uint64_t)(uintptr_t)out->tid);
    }
    return rc;
}
/**
 * @brief Sets thread attributes with custom stack size
 * @param stack_size Requested stack size (PTHREAD_DEFAULT_STACK_SIZE for default)
 * @param attr Pointer to pthread attributes structure to initialize
 * @return int 0 on success, 1 if default size (no initialization), negative on error
 */
int set_pthread_stack_size_attr(size_t stack_size, pthread_attr_t *attr)
{
    int rc = 1;

    if (PTHREAD_DEFAULT_STACK_SIZE != stack_size)
    {
        if (PTHREAD_STACK_MIN > stack_size)
        {
            print_log(WARNING, "Stack size %zu is less than minimum %d. Setting to minimum.", stack_size, PTHREAD_STACK_MIN);
            stack_size = PTHREAD_STACK_MIN;
        }

        if (0 != (rc = pthread_attr_init(attr)))
        {
            print_log(ERROR, "pthread_attr_init failed");
            rc = -1;
        }
        else if (0 != (rc = pthread_attr_setstacksize(attr, stack_size)))
        {
            print_log(ERROR, "pthread_attr_setstacksize failed");
            pthread_attr_destroy(attr);
            rc = -1;
        }
    }
    return rc;
}
/**
 * @brief starts a generic async worker thread
 * @param io
 * @param worker_method function pointer to a worker method launched by pthread_create
 * @return idlepwrd_status_t 
 */
idlepwrd_status_t start_generic_async_worker(ipc_data_t *io, void *(*worker_method)(void *))
{
    idlepwrd_status_t ips = _IPDSS_ERROR;

    print_log(DBG, "Start");
    if (NULL != io)
    {
        pthread_attr_t attr;
        int rc = 0;

        if (0 <= (rc = set_pthread_stack_size_attr(io->stack_size, &attr)))
        {
            ips = (0 != create_thread(io, 
                                        worker_method, 
                                        (0 == rc) ? &attr : NULL, 
                                        (void *)io)) ? 
                  _IPDSS_ERROR  : _IPDSS_OK;
        }

        if (0 == rc)
        {
            pthread_attr_destroy(&attr);
        }
    }
    print_log(DBG, "End %s", GET_PWR_STATE_STATUS_DESC(ips));
    return ips;
}
/**
 * @brief stops a generic async worker thread
 * @param io pointer to the IPC data structure containing the thread ID
 * @return idlepwrd_status_t 
 */
idlepwrd_status_t stop_generic_async_worker(ipc_data_t *io)
{
    idlepwrd_status_t ips = _IPDSS_ERROR;

    print_log(DBG, "Start");
    if (NULL != io)
    {
        ips = (0 != euthanise_thread(&io->tid)) ? _IPDSS_ERROR : _IPDSS_OK;
    }
    print_log(DBG, "End %s", GET_PWR_STATE_STATUS_DESC(ips));
    return ips;
}
/**
 * @brief Terminates and cleans up a thread
 * @note Not thread safe - to make it thread safe, synchronize the call to this method
 * @param tid Pointer to thread ID to terminate (set to (pthread_t)-1 on success)
 * @return int 0 on success, error code on failure
 */
int euthanise_thread(pthread_t *tid)
{
    void *res;
    int rc = -1;

    if ((pthread_t)-1 != *tid) 
    {
        if (0 != (rc = pthread_cancel(*tid)))
        {
            print_log(ERROR, "Failed to cancel thtread, reason: %s", strerror(rc));
        }
        if (0 != (rc = pthread_join(*tid, &res)))
        {
            print_log(ERROR, "Failed to join thread, reason: %s", strerror(rc));
        }
        if (PTHREAD_CANCELED == res)
        {
            print_log(DBG, "Thread was canceled");
        }

        *tid = (pthread_t)-1;
    }

    return rc;
}
/**
 * @brief Registers a list of termination signal handlers
 * @param sig_hnd_list Array of signal handler structures
 * @param count Number of signal handlers in the array
 * @return int 0 on success
 */
int register_signal_handlers(const signal_hnd_t *sig_hnd_list, uint32_t count)
{

    uint32_t idx;
    for (idx = 0; idx < count; idx++)
    {
        if (NULL != sig_hnd_list[idx].signal_handler)
        {
            signal(sig_hnd_list[idx].sig_type, sig_hnd_list[idx].signal_handler);
        }
    }
    return 0;
}
/**
 * @brief Checks if a file exists
 * @param filename Path to the file to check
 * @return BOOL TRUE if file exists, FALSE otherwise
 */
BOOL file_exist(const char *filename)
{
    return ((NULL != filename) && (0 == stat(filename, &(struct stat){0})));
}
/**
 * @brief Sleeps for the original time minus previous processing time calculated using start_time
 * @note Initial start_time must be set outside this function
 * @param clock_type Clock type (depends on clock_type used to get initial start_time)
 * @param start_time Processing start timestamp (updated after sleep)
 * @param src_sleep_time_usec Original sleep time in microseconds
 */
void compensate_sleep(const uint32_t clock_type, struct timespec *start_time, const uint32_t src_sleep_time_usec)
{
    uint32_t dst_sleep_time_usec;
    struct timespec end_time;

    /* Set end-processing time stamp */
    clock_gettime(clock_type, &end_time);
    if (0 != (dst_sleep_time_usec = subPosRes(src_sleep_time_usec, SUB_TSPEC_USEC(end_time, *start_time))))
    {
        usleep(dst_sleep_time_usec);
        print_log(TRACE, "\nOriginal interval %" PRIu32 " usec"
                         "\nProcessing time   %" PRIu64 " usec"
                         "\nFinal sleep time  %" PRIu32 " usec",
                  src_sleep_time_usec, SUB_TSPEC_USEC(end_time, *start_time), dst_sleep_time_usec);
    }
    /* Set new-loop-processing time stamp */
    clock_gettime(clock_type, start_time);
}
/**
 * @brief Sets the publisher info block object by copying from source to destination
 * @param dst Destination publisher info block structure
 * @param src Source publisher info block structure
 */
void set_publisher_info_block(publisher_info_block_t *dst, const publisher_info_block_t *src)
{
    dst->id = src->id;
    dst->get_mon_state = src->get_mon_state;
    dst->get_exec_state = src->get_exec_state;
    dst->notify = src->notify;
}
#ifdef GPON_PWM
/**
 * @brief Polls gponCtl_getStackMode until success or timeout
 * @param mode Pointer to BCM_Ploam_StackMode structure to receive the stack mode
 * @param timeout_msec Timeout in milliseconds
 * @return int 0 on success, gponCtl_getStackMode return value on failure/timeout
 */
int poll_gpon_stack_mode(BCM_Ploam_StackMode *mode, uint32_t timeout_msec)
{
    int rc = -1;
    struct timespec start_time, current_time;
    uint64_t elapsed_usec = 0;
    uint64_t timeout_usec = (uint64_t)timeout_msec * 1000;

    if (NULL == mode)
    {
        print_log(ERROR, "Invalid parameter: mode is NULL");
    }
    else
    {
        clock_gettime(CLOCK_MONOTONIC, &start_time);
        do
        {
            if (0 != (rc = gponCtl_getStackMode(mode)))
            {
                /* Check elapsed time using macro */
                clock_gettime(CLOCK_MONOTONIC, &current_time);
                elapsed_usec = SUB_TSPEC_USEC(current_time, start_time);
                if (elapsed_usec < timeout_usec)
                {
                    /* Sleep for 20ms before retrying */
                    usleep(20000);
                }
            }
        } while ((0 != rc) && (elapsed_usec < timeout_usec));

        if (0 != rc)
        {
            print_log(WARNING, "gponCtl_getStackMode timed out after %" PRIu32 " ms, last return value: %d", 
                      timeout_msec, rc);
        }
    }

    return rc;
}
#endif /* GPON_PWM */
/************************** C A L L B A C K S *********************/
/**
 * @brief Netlink response parsing callback
 * @param msg Netlink message to parse
 * @param arg User argument (nl_params_set_t structure)
 * @return int NL_SKIP to skip further processing
 */
static int nl_cb_parse_params(struct nl_msg *msg, void *arg)
{

    nl_params_set_t *nl_params_set = (nl_params_set_t *)arg;

    if (0 > nlmsg_parse(nlmsg_hdr(msg),
                        nl_params_set->hdr_len,
                        nl_params_set->tb,
                        nl_params_set->max_type,
                        nl_params_set->policy))
    {
        print_log(ERROR, "Failed to parse Netlink response");
    }
    else
    {
        nla_get_parameters(nl_params_set->attr_set, (const struct nlattr **)nl_params_set->tb);
    }

    return NL_SKIP;
}
/**
 * @brief Netlink session termination handling callback
 * @param msg Netlink message (unused)
 * @param arg User argument (unused)
 * @return int NL_SKIP to skip further processing
 */
static int nl_cb_finish(struct nl_msg *msg __attribute__((unused)), void *arg __attribute__((unused)))
{
    return NL_SKIP;
}
/**
 * @brief Netlink error response handling callback
 * @param nla Socket address (unused)
 * @param err Netlink error message structure
 * @param arg User argument (pointer to integer to store error code)
 * @return int NL_STOP to stop processing
 */
static int nl_cb_error(struct sockaddr_nl *nla __attribute__((unused)), struct nlmsgerr *err, void *arg)
{
    *(int *)arg = err->error;
    return NL_STOP;
}
/**************************** H E L P E R S ***********************/
/**
 * @brief Writes Netlink parameters to a Netlink message
 * @todo Expand and make it more generic
 * @param msg Netlink message to write parameters to
 * @param attr_set Array of Netlink attributes to write
 * @return int 0 on success, -1 on failure
 */
static int nla_put_parameters(struct nl_msg *msg, const nl_attribute_set_t *attr_set)
{
    int i = 0, rc = 0;

    for (; 0 == rc && __NLA_TYPE_MAX != attr_set[i].type; i++)
    {
        if(NULL != attr_set[i].value)
        {
            switch (attr_set[i].type)
            {
            case NLA_UNSPEC:
                break;
            case NLA_STRING:
                rc = nla_put_string(msg, attr_set[i].msg, (char *)attr_set[i].value);
                break;
            case NLA_U8:
                rc = nla_put_u8(msg, attr_set[i].msg, *(uint8_t *)attr_set[i].value);
                break;
            case NLA_U32:
                rc = nla_put_u32(msg, attr_set[i].msg, *(uint32_t *)attr_set[i].value);
                break;
            case NLA_U64:
                rc = nla_put_u64(msg, attr_set[i].msg, *(uint64_t *)attr_set[i].value);
                break;
            default:
                print_log(ERROR, "Unsupported NetLlink parameter type %u", attr_set[i].type);
                rc = -1;
                break;
            }
        }
    }
    return rc;
}
/**
 * @brief Parses Netlink response parameters from attribute table
 * @param attr_set Array of Netlink attributes to populate
 * @param tb Attribute table from parsed Netlink message
 * @return int 0 on success, -1 on failure
 */
static int nla_get_parameters(nl_attribute_set_t *attr_set, const struct nlattr **tb)
{
    int i = 0, rc = 0;

    for (; 0 == rc && __NLA_TYPE_MAX != attr_set[i].type; i++)
    {
        if ((NULL != tb[attr_set[i].msg]) && (NULL != attr_set[i].value))
        {
            switch (attr_set[i].type)
            {
            case NLA_UNSPEC:
                break;
            case NLA_STRING:
                strcpy((char *)attr_set[i].value, nla_get_string(tb[attr_set[i].msg]));
                break;
            case NLA_U32:
                *(uint32_t *)attr_set[i].value = nla_get_u32(tb[attr_set[i].msg]);
                break;
            case NLA_U64:
                *(uint64_t *)attr_set[i].value = nla_get_u64(tb[attr_set[i].msg]);
                print_log(TRACE, "%u: %" PRIu64, attr_set[i].msg, *(uint64_t *)attr_set[i].value);
                break;
            default:
                print_log(ERROR, "Unsupported NetLlink parameter type %u", attr_set[i].type);
                rc = -1;
                break;
            }
        }
    }
    return rc;
}
