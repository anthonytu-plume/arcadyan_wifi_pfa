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
#ifndef __GPSM_API__
#define __GPSM_API__


/****  C O M M O N  A P P L I C A T I O N  P A R A M E T E R S ****/
#define PID_FILE_TEMPLATE "/tmp/%s.pid"

#define NL_SUBSCRIBE TRUE
#define NL_UNSUBSCRIBE FALSE

#define PTHREAD_DEFAULT_STACK_SIZE 0

/* To avoid division by zero on rollover */
#define NPOZ(n) ((n + 1) ? (n) : (n + 1))
/**
 * Suppose that a(n) is the average of the first n elements of the set and e is the (n + 1)th element. Then:
 * a(n + 1) = (n * a(n) + e) / (n + 1) = a(n) * (n / (n + 1)) + e / (n + 1).
 */
#define AVERAGE(avg, n, e, type_cast)                                    \
    (type_cast)(avg) * ((type_cast)NPOZ(n) / (type_cast)(NPOZ(n) + 1)) + \
        (type_cast)(e) / (type_cast)(NPOZ(n) + 1);
/**/
#define AVG_DBL(avg, n, e) AVERAGE(avg, n, e, double)
/**
 * @brief
 */
#define subPosRes(a, b) ((a) >= (b)) ? ((a) - (b)) : 0
#define IS_BIT_ON(bitmap, bit) ((bit) == ((bitmap) & (bit)))
#define SET_BIT(bitmap, bit) ((bitmap) |= (bit))
#define SET_BIT_NOT(bitmap, bit) ((bitmap) &= ~(bit))

#define SHOW_INFO_SPACE "\t"
#define SHELL_IDLEPWD_LOG_LEVEL_PARAM 'l'
#define SHELL_IDLEPWD_VERSION_PARAM 'v'
#define SHELL_IDLEPWD_HELP_PARAM 'h'
#define SHELL_IDLEPWD_DAEMONIZE_PARAM 'd'
#define SHELL_TIME_TO_MONITOR_TRAFFIC 't'
#define SHELL_INT_BETWEEN_SAMPLES 'i'
#define SHELL_HL_PKT_THRESHOLD 'p'
#define SHELL_THREAD_STACK_SIZE 's'

#define IS_VALID_STRTOULL(val, str, endptr) \
    !((ERANGE == errno) && (ULLONG_MAX == (val) || ((endptr) == (str))))

/**********************  T I M E  &  L O G ************************/
#define NSEC_PER_USEC (1000L)
#define MSEC_PER_SEC  (1000L)
#define USEC_PER_SEC  (1000000L)
#define NSEC_PER_SEC  (1000000000L)

#define DEFUALT_NL_RECV_TIMEOUT_USEC (100000L)
#define DEFUALT_NL_RECV_TIMEOUT_SEC  (0L)

#define DEFAULT_POLL_4_OPP_STATE_SLEEP_USEC (USEC_PER_SEC / 4)              /* 250 msec */

#define DEFAULT_SAMPLING_INTERVAL_USEC (5 * USEC_PER_SEC)                   /* 5 seconds */
#define DEFAULT_TTM_TRAFFIC_USEC (60 * DEFAULT_SAMPLING_INTERVAL_USEC)      /* 5 minutes */
#define DEFAULT_MAX_NUMBER_OF_SAMPLES DEFAULT_TTM_TRAFFIC_USEC / DEFAULT_SAMPLING_INTERVAL_USEC

#define DIV_USEC(usec) ((usec) / USEC_PER_SEC)
#define REM_USEC(usec) ((usec) % USEC_PER_SEC)
#define NORMALIZED_TIMEVAL(sec, usec) \
        ((const struct timeval) {.tv_sec = (sec) + DIV_USEC(usec), .tv_usec = REM_USEC(usec)})

#define GENROLLOVERDIFF(a, b, max_val) \
        (((a) >= (b)) ? ((a) - (b)) : ((max_val) - (b) + (a) + 1))
#define ROLL_OVER_DIFF(a, b, type_cast) GENROLLOVERDIFF(a, b, (type_cast)(~0))
#define ROLL_OVER_DIFF_UINT32(a, b) ROLL_OVER_DIFF(a, b, uint32_t)
#define ROLL_OVER_DIFF_UINT64(a, b) ROLL_OVER_DIFF(a, b, uint64_t)

#define SAFE_DIVIDER(y) ((y) ? (y) : 1)
#define DIV_CEIL(x, y) \
        (((uint64_t)(x) /(uint64_t)SAFE_DIVIDER(y)) + \
        !!((uint64_t)(x) % (uint64_t)SAFE_DIVIDER(y)))
#define DIV_ROUND(x, y) \
        ((uint64_t)((x) + ((y) >> 1)) / (uint64_t)SAFE_DIVIDER(y))
#define FRACTION_2_PERCENT(x,y) DIV_ROUND((x) * 100, y)

#define SAFE_DEC(num) ((num) = subPosRes(num, 1))
#define INC_2_MAX(idx, max_val)  (((max_val) > (idx) + 1) ? (idx) + 1 : (max_val) - 1)

#define TSPEC_GET_NSEC(t) (uint64_t)((t).tv_sec * NSEC_PER_SEC + (t).tv_nsec)
#define SUB_TSPEC_USEC(et, st) \
        (ROLL_OVER_DIFF_UINT64(TSPEC_GET_NSEC(et), TSPEC_GET_NSEC(st))) / NSEC_PER_USEC
#define PARSE_TIMESPEC(sec, nsec) \
        (uint32_t)(((sec) % 86400) / 3600), \
        (uint32_t)(((sec) % 3600) / 60), \
        (uint32_t)(((sec) % 3600) % 60), \
        (uint32_t)((nsec) / NSEC_PER_USEC)
#define USEC_2_SEC(usec) ((usec) / USEC_PER_SEC)
#define PARSE_USEC(usec) \
    (uint32_t)((USEC_2_SEC(usec) % 86400) / 3600),  \
        (uint32_t)((USEC_2_SEC(usec) % 3600) / 60), \
        (uint32_t)((USEC_2_SEC(usec) % 3600) % 60), \
        (uint32_t)(((usec) % USEC_PER_SEC))

#define __SHORT__FILE__NAME__ get_postfix(__FILE__, '/')
#define __TIME_FORMAT__ \
        "%02" PRIu32 ":%02" PRIu32 ":%02" PRIu32 ".%06" PRIu32
#define _LFS_ "|"
#define LOG_FORMAT_POSTFIX \
        _LFS_ "%s" _LFS_ "%s" _LFS_ "%s" _LFS_ "%04d" 
#define KMSG_LOG_PRIORITY_FMT "<%d>"
#define KMSG_LOG_ENTRY_FMT(llevel_postfix) \
        KMSG_LOG_PRIORITY_FMT "[" __TIME_FORMAT__ "" _LFS_ "" #llevel_postfix "" LOG_FORMAT_POSTFIX "]:"
#define PRINTF_LOG_ENTRY_FMT(llevel_postfix) \
        "[" __TIME_FORMAT__ "" _LFS_ "" #llevel_postfix "" LOG_FORMAT_POSTFIX "]:"

#define printl(program_name, fd, llog_level, llevel_prefix, llevel_postfix, fmt, arg...) \
    if ((llog_level) >= llevel_prefix##llevel_postfix) \
    { \
        struct timespec ctime; \
        clock_gettime(CLOCK_REALTIME, &ctime); \
        if (0 <= (fd)) \
        { \
            int log_len = snprintf(NULL, 0, \
                                   KMSG_LOG_ENTRY_FMT(llevel_postfix) "" fmt "\n", \
                                   llevel_prefix##llevel_postfix, \
                                   PARSE_TIMESPEC(ctime.tv_sec, ctime.tv_nsec), \
                                   program_name, __SHORT__FILE__NAME__, __FUNCTION__, __LINE__, ##arg); \
            if (0 < log_len) \
            { \
                char log_buffer[log_len + 1]; \
                ssize_t __unused_wr __attribute__((unused)); \
                (void)snprintf(log_buffer, log_len + 1, \
                         KMSG_LOG_ENTRY_FMT(llevel_postfix) "" fmt "\n", \
                         llevel_prefix##llevel_postfix, \
                         PARSE_TIMESPEC(ctime.tv_sec, ctime.tv_nsec), \
                         program_name, __SHORT__FILE__NAME__, __FUNCTION__, __LINE__, ##arg); \
                __unused_wr = write(fd, log_buffer, (size_t)log_len); \
            } \
        } \
        else \
        { \
            (void)printf(PRINTF_LOG_ENTRY_FMT(llevel_postfix) "" fmt "\n", \
                         PARSE_TIMESPEC(ctime.tv_sec, ctime.tv_nsec), \
                         program_name, __SHORT__FILE__NAME__, __FUNCTION__, __LINE__, ##arg); \
        } \
    } \

#define print_log(log_l, fmt, ...) printl(program_name, kmsg_fd, tu_log_level, _GPC_LL_, log_l, fmt, ##__VA_ARGS__);

#define print_plain(fmt, ...) \
    if (0 <= (kmsg_fd)) \
    { \
        int msg_len = snprintf(NULL, 0, fmt, ##__VA_ARGS__); \
        if (0 < msg_len) \
        { \
            char msg_buffer[msg_len + 1]; \
            ssize_t __unused_wr __attribute__((unused)); \
            (void)snprintf(msg_buffer, msg_len + 1, fmt, ##__VA_ARGS__); \
            __unused_wr = write(kmsg_fd, msg_buffer, (size_t)msg_len); \
        } \
    } \
    else \
    { \
        (void)printf(fmt "\n", ##__VA_ARGS__); \
    } \

/**
 * @brief Converts enum entry to its string description of the same entry
 * @note enum must start with zero based entry and be monotonic ascending
 */
#define GET_ENM_2_STR_DESC(enum_end_sentinel, idx, ...) \
    (const char * [(enum_end_sentinel) + 1]){__VA_ARGS__}[(0 > (signed)(idx)) || ((signed)(enum_end_sentinel) < (signed)(idx)) \
    ? (enum_end_sentinel) : (idx)]

#define GEN_SHORT_APP_NAME(long_app_name, short_app_name) \
    strncpy(short_app_name, get_postfix(long_app_name, '/'), sizeof(short_app_name) - 1);

#ifdef GPON_PWM
#define IS_PWM_SAVING_MODE(pwm_state) \
    (((pwm_state) == PON_PWM_STATE_AWARE) || ((pwm_state) == PON_PWM_STATE_LOW_POWER))

#define IS_SA_ON(pwm_state) \
    (IS_PWM_SAVING_MODE(pwm_state) || (PON_PWM_STATE_ACTIVE_FREE == (pwm_state)))
#endif /* GPON_PWM */

/***************** T Y P E S  D E F I N I T I O N S ***************/
/**
 * @brief State Machine return codes
 */
typedef enum
{
    _IPDSS_OK = 0,
    _IPDSS_ERROR,
    _IPDSS_KEEP_MONITORING,
    _IPDSS_RESTART_MONITORING,
    _IPDSS_RETRY_MONITORING,
    _IPDSS_SWITCH_MONITORING_STATE,
    _IPDSS_STACK_NOT_READY,
    _IPDSS_NOT_SUPPORTED,
    /* TODO: Add new states here */
    _IPDSS_SIZE /* End Sentinel */

} idlepwrd_status_t;
/**/
#define GET_PWR_STATE_STATUS_DESC(idx) \
    GET_ENM_2_STR_DESC(_IPDSS_SIZE, idx, "OK", "ERROR", \
                                         "KEEP MONITORING", "RESTART MONITORING", "RETRY MONITORING", "SWITCH MONITORING STATE", \
                                         "STACK NOT READY", "NOT SUPPORTED",\
                                         "N/A")
/**/
typedef struct
{
    uint32_t cap;
    char *disp_name;
} features_capabilities_desc_t;
/**/
typedef enum
{
    _GPC_LL_MUTE = 0x00, /** Mute all messages log level */
    _GPC_LL_ERROR,
    _GPC_LL_ERR = _GPC_LL_ERROR,
    _GPC_LL_WARNING,
    _GPC_LL_INFO,
    GPC_DEFAULT_LOG_LEVEL = _GPC_LL_INFO,
    _GPC_LL_DEBUG,
    _GPC_LL_DBG = _GPC_LL_DEBUG,
    _GPC_LL_TRACE,
    _GPC_LL_ALL /* End sentinel */
} gpc_log_level_t;
/**/
#define GET_LLEVEL_DESC(ilog) \
    GET_ENM_2_STR_DESC(_GPC_LL_ALL, ilog, "MUTE", "ERROR", "WARNING", "INFO", "DEBUG", "TRACE", "ALL")

/**/
typedef enum
{
    _BSPS_IDLE = 0,
    _BSPS_ACTIVE,
    _BSPS_NEUTRAL, /* Twighlight zones like not ranged (O1) gpon*/
    _BSPS_TERMINATE,
    _BSPS_ERROR,
    /* TODO: Add your states here */
    _BSPS_SIZE /* End Sentinel */
} bcm_system_act_state_t;
/**/
typedef void (*sig_handler_fp)(int);
/**/
typedef void * (*pthread_worker_fp)(void *);
/**/
typedef int (*idle_pwr_notify_fp)(bcm_system_act_state_t, uint8_t, const char *);
/**/
typedef bcm_system_act_state_t (*get_mon_pwr_state_fp)(uint8_t);
/**/
typedef bcm_system_act_state_t (*get_exec_pwr_state_fp)(uint8_t);
/**/
typedef struct
{
    uint8_t id;
    idle_pwr_notify_fp notify;
    union
    {
        get_mon_pwr_state_fp get_mon_state;
        get_exec_pwr_state_fp get_exec_state;
    };
} publisher_info_block_t;
/**/
typedef struct
{
    pthread_t tid;
    publisher_info_block_t pib;
    struct nl_sock *nl_sock;
    bcm_system_act_state_t state;
    size_t stack_size;
    void *proprietary;
} ipc_data_t;
/**/
typedef struct
{
    uint32_t sig_type;
    sig_handler_fp signal_handler;
} signal_hnd_t;
/**/
typedef struct
{
    unsigned type;
    unsigned msg;
    void *value;
} nl_attribute_set_t;
/**/
typedef struct
{
    struct nlattr **tb;
    uint32_t hdr_len;
    const struct nla_policy *policy;
    uint32_t max_type;
    nl_attribute_set_t *attr_set;
} nl_params_set_t;
/**/
#define GET_SYSTEM_ACT_STATE_DESC(ibsps) \
    GET_ENM_2_STR_DESC(_BSPS_SIZE, ibsps, "IDLE", "ACTIVE", "NEUTRAL", "TERMINATE", "ERROR", "N/A")

#define ACT_RES(rc) ((TRUE == g_data.do_run) ? ((rc) ? _BSPS_ACTIVE : _BSPS_IDLE) : _BSPS_TERMINATE)
#define DEACT_RES(rc) ((TRUE == g_data.do_run) ? ((rc) ? _BSPS_IDLE : _BSPS_ACTIVE) : _BSPS_TERMINATE)
#define ACT_STATE(orig_state) ((TRUE == g_data.do_run) ? orig_state : _BSPS_TERMINATE)

/**** G E N E R I C  P A R S E R  I N F R A S T R U C T U R E ****/
/**
 * @brief Option kind / destination variable width.
 *   _GPC_POT_FLAG : no argument taken  (e.g. -h, -d, -v).
 *   _GPC_POT_U32/U64 : numeric argument; value equals sizeof the target type
 *                      so a single comparison drives the correct cast inside
 *                      gpc_parse_program_args().
 */
typedef enum {
    _GPC_POT_FLAG = 0,                /* no argument                    */
    _GPC_POT_U32  = sizeof(uint32_t), /* uint32_t / 32-bit enum         */
    _GPC_POT_U64  = sizeof(uint64_t), /* uint64_t                       */
} gpc_parse_opt_type_t;

/**
 * @brief Descriptor for one parsed command-line option.
 *
 * Assignment modes (mutually exclusive):
 *   DIRECT : type != _GPC_POT_FLAG, dst != NULL, setter == NULL.
 *            Validates value in [min_val, max_val] then assigns to
 *            *dst, cast to 'type'.
 *   CUSTOM : type != _GPC_POT_FLAG, setter != NULL.
 *            Calls setter(parsed_val, setter_ctx); range check and
 *            assignment are the callback's responsibility.
 *   FLAG   : type == _GPC_POT_FLAG, no argument taken.
 *            dst != NULL   → *(BOOL *)dst = TRUE.
 *            setter != NULL → setter(1, setter_ctx)  (e.g. print_version + exit).
 */
typedef struct {
    int                  opt_char;    /* getopt single-char key                    */
    unsigned long long   min_val;     /* inclusive minimum  (DIRECT only)          */
    unsigned long long   max_val;     /* inclusive maximum  (DIRECT only)          */
    gpc_parse_opt_type_t type;        /* option kind / destination width           */
    void                *dst;         /* DIRECT: dest ptr; FLAG: BOOL * to set     */
    void               (*setter)(unsigned long long val, void *ctx); /* CUSTOM/FLAG */
    void                *setter_ctx;  /* context forwarded to setter               */
    const char          *param_name;  /* human-readable name for logging (may be NULL) */
} gpc_parse_opt_desc_t;

/**
 * @brief Info-string formatting callback (snprintf convention).
 *        buf == NULL  → measure only, return required char count (>= 0).
 *        buf != NULL  → write into buf[0..bufsz-1], return written count.
 *        Return -1 to signal a prerequisite error; the caller will return NULL.
 */
typedef int (*gpc_info_format_fp)(char *buf, size_t bufsz);

/**
 * @brief Generic info-string formatter — snprintf wrapper for use inside
 *        format_usage() / format_runtime() implementations.
 *        Calling convention mirrors snprintf: returns the number of
 *        characters that would be written (excl. NUL), never writing more
 *        than @p bufsz bytes (buf == NULL is measure-only).
 * @param buf    Buffer or NULL (measure-only mode).
 * @param bufsz  Buffer size (ignored when buf is NULL).
 * @param tmpl   printf-compatible format string.
 * @param ...    Arguments matching @p tmpl.
 */
#define GPC_FORMAT_INFO(buf, bufsz, tmpl, ...) \
    snprintf(buf, bufsz, tmpl, ##__VA_ARGS__)

/**
 * @brief Defines a complete static format_usage() function.
 *        All arguments (template + param list) are fixed at definition time.
 *        Typical use: GPC_DEFINE_FORMAT_USAGE(USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST)
 * @param tmpl  printf-compatible format string (typically USAGE_STRING_TEMPLATE).
 * @param ...   Arguments matching @p tmpl (typically USAGE_STRING_PARMS_LIST).
 */
#define GPC_DEFINE_FORMAT_USAGE(tmpl, ...)                          \
    static int format_usage(char *buf, size_t bufsz)                \
    {                                                                \
        return GPC_FORMAT_INFO(buf, bufsz, tmpl, ##__VA_ARGS__);    \
    }

/**
 * @brief Defines a complete static format_runtime() function.
 *        All arguments (template + param list) are fixed at definition time.
 *        Typical use: GPC_DEFINE_FORMAT_RUNTIME(RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST)
 *        When runtime params require local computation, define the function
 *        manually and use GPC_FORMAT_INFO() for the snprintf call instead.
 * @param tmpl  printf-compatible format string (typically RUNTIME_STRING_TEMPLATE).
 * @param ...   Arguments matching @p tmpl (typically RUNTIME_STRING_PARAMS_LIST).
 */
#define GPC_DEFINE_FORMAT_RUNTIME(tmpl, ...)                        \
    static int format_runtime(char *buf, size_t bufsz)              \
    {                                                                \
        return GPC_FORMAT_INFO(buf, bufsz, tmpl, ##__VA_ARGS__);    \
    }

/**
 * @brief Compound-literal initializer for a log-level option descriptor.
 *
 * Every monitor and executor that accepts a log-level argument needs an
 * identical gpc_parse_opt_desc_t element.  This macro captures the
 * definition once and lets callers embed it directly in a descriptor array,
 * specifying the option character and the destination variable explicitly:
 *
 *   const gpc_parse_opt_desc_t descs[] =
 *   {
 *       GPC_LOG_LEVEL_OPT_DESC(SHELL_IDLEPWD_LOG_LEVEL_PARAM, tu_log_level),
 *       { .opt_char = OTHER_PARAM, ... },
 *   };
 *
 * @param opt     getopt character for the log-level option (e.g. SHELL_IDLEPWD_LOG_LEVEL_PARAM).
 * @param log_dst uint32_t lvalue that receives the parsed log level (e.g. tu_log_level).
 */
#define GPC_LOG_LEVEL_OPT_DESC(opt, log_dst)            \
    {                                                   \
        .opt_char   = (opt),                            \
        .min_val    = 0,                                \
        .max_val    = _GPC_LL_ALL - 1,                 \
        .type       = _GPC_POT_U32,                    \
        .dst        = &(log_dst),                       \
        .setter     = NULL,                             \
        .setter_ctx = NULL,                             \
        .param_name = "log-level"                       \
    }

/************** F O R W A R D  D E C L A R A T I O N S ************/
struct nl_sock;

/********************* G L O B A L  D A T A ***********************/
/**
 * @brief Per-translation-unit log level.
 *
 * Defined as static so every compilation unit (application, each shared
 * object) that includes this header obtains its own independent instance
 * with internal linkage.  This enables direct PC-relative addressing and
 * avoids GOT overhead during high-frequency log checks.
 * Each module must assign its parsed -l value to this variable.
 */
static gpc_log_level_t tu_log_level __attribute__((unused)) = GPC_DEFAULT_LOG_LEVEL;
/** Global variables defined as extern since they are used in multiple translation units*/
extern int kmsg_fd;
extern char program_name[256];

/**************************** A P I ******************************/
int                      gpc_parse_program_args     (int argc, char **argv,
                                                    const gpc_parse_opt_desc_t *descs,
                                                    uint32_t ndesc);
char *                   gpc_alloc_info_string      (gpc_info_format_fp fmt, uint32_t *size);
int                      daemonize                  (void);
void                     undaemonize                (void);
BOOL                     is_runtime_gpon            (void);
int                      init_nl                    (struct nl_sock **sock, int *family_id,
                                                    const char *family, const char *group, 
                                                    const struct timeval *rcv_delay);
int                      clean_nl                   (struct nl_sock **sock);
int                      set_nl_session_rcv_tout    (struct nl_sock **sock, uint32_t pid,
                                                    const char *family, const char *group,
                                                    const char cmd, const nl_attribute_set_t *attr_set, 
                                                    const struct timeval *recv_tout);
int                      set_nl_session             (struct nl_sock **sock, uint32_t pid,
                                                    const char *family, const char *group,
                                                    const char cmd, const nl_attribute_set_t *attr_set);
int                      wait_4_nl_notification     (struct nl_sock *sock, void **buff);
int                      read_nl_response           (struct nl_sock *sock, nl_params_set_t *nl_params_set);
int                      lock_process               (const char *app_name);
void                     unlock_process             (int *fd, const char* app_name);
int                      create_thread              (ipc_data_t *out,
                                                    pthread_worker_fp pthread_worker_fun, 
                                                    const pthread_attr_t *attr, 
                                                    void *worker_data);
int                      set_pthread_stack_size_attr(size_t stack_size, 
                                                    pthread_attr_t *attr);
idlepwrd_status_t        start_generic_async_worker (ipc_data_t *io, void *(*worker_method)(void *));
idlepwrd_status_t        stop_generic_async_worker  (ipc_data_t *io);
int                      euthanise_thread           (pthread_t *tid);
int                      register_signal_handlers   (const signal_hnd_t *sig_hnd_list, uint32_t count);
BOOL                     file_exist                 (const char *filename);
void                     compensate_sleep           (const uint32_t clock_type, struct timespec *start_time, const uint32_t src_sleep_time_usec);
void                     set_publisher_info_block   (publisher_info_block_t *dst, const publisher_info_block_t *src);

#ifdef GPON_PWM
int                      poll_gpon_stack_mode       (BCM_Ploam_StackMode *mode, uint32_t timeout_msec);
#endif

/******************* I N L I N E  F U N C T I O N S ***************/
/**
 * @brief gets string postfix starting next character after the token
 * @param _string
 * @param token
 * @return
 */
static inline const char *get_postfix(const char *_string, int token)
{
    const char *tmp = strrchr(_string, token);
    return ((tmp) ? tmp + 1 : _string);
}
/**
 * @brief Get the caps description object
 * @param alloc_buf
 * @param alloc_buf_len
 * @param caps
 * @param caps_list
 * @param caps_list_len
 * @return char*
 */
static inline char *get_caps_description(char *alloc_buf,
                                         const uint32_t alloc_buf_len,
                                         const uint32_t caps,
                                         const features_capabilities_desc_t *caps_list,
                                         const uint32_t caps_list_len)
{

    alloc_buf[0] = '\0';
    /* Handling 'None' (0) entry */
    if (0x00 == caps)
    {
        snprintf(alloc_buf, alloc_buf_len, "%u - %s", caps_list[0].cap, caps_list[0].disp_name);
    }
    else
    {
        BOOL one_hit = FALSE;
        unsigned i, offset = 0;
        for (i = 1; i < caps_list_len; i++)
        {
            if (IS_BIT_ON(caps, caps_list[i].cap))
            {
                offset += snprintf(alloc_buf + offset, alloc_buf_len - offset, "%s%u - %s",
                                   one_hit ? ", " : "", caps_list[i].cap, caps_list[i].disp_name);
                one_hit = TRUE;
            }
        }
    }
    return alloc_buf;
}
/**
 * @brief
 * @return char*
 */
static inline char *get_log_levels_desc(void)
{

    static char llevel_desc[256];
    unsigned i, offset;
    llevel_desc[0] = '\0';
    for (i = 0, offset = 0; i < _GPC_LL_ALL; i++)
    {

        offset += snprintf(llevel_desc + offset, sizeof(llevel_desc) - offset, "%s%u - %s", (i) ? ", " : "", i, GET_LLEVEL_DESC(i));
    }
    return llevel_desc;
}
/**
 * @brief
 * @param val
 * @param line
 * @return BOOL
 */
static inline BOOL read_strtoull(unsigned long long *val, const char *line)
{
    BOOL rc = FALSE;
    if ((NULL != val) && (NULL != line))
    {
        char *pend;
        *val = strtoull(line, &pend, 0);
        rc = IS_VALID_STRTOULL(*val, line, pend);
    }
    return rc;
}
#endif /* __GPSM_API__ */
