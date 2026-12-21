/*
    <:copyright-BRCM:2025:DUAL/GPL:standard
    
       Copyright (c) 2025 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
*/
#ifndef RDP_OLT_CPE_COMPAT__H
#define RDP_OLT_CPE_COMPAT__H

#define RDP_DRV_CONCAT2(A, B)              A ## B
#define RDP_DRV_CONCAT3(A, B, C)           A ## B ## C
#define RDP_DRV_CONCAT4(A, B, C, D)        A ## B ## C ## D

#ifdef BCM_SUBSYSTEM_SWITCH
/* OLT */
#define BCM_OLT_DEVICE

#include <bcmos_system.h>
#include <bcmcli.h>
#include <bcmolt_utils.h>
#ifdef SIMULATION_BUILD
#include <sim_platform.h>
#endif
#include <rdp_platform.h>
#include <bcm_dev_log.h>

#define POSSIBLY_UNUSED(_v) ((void)_v)
#define BCM_LOG_ID_DECLARE(_scope, _id) _scope dev_log_id _id
#define BCM_LOG_LEVEL_DECLARE(_scope, _level) _scope bcm_dev_log_level _level
#define BCM_LOG_LEVEL_DECLARE_INIT(_scope, _level, _init_level) _scope bcm_dev_log_level _level = _init_level
#define BCM_LOG_REGISTER(_name, _level, _id)        (_id = bcm_dev_log_id_register(_name, _level, DEV_LOG_ID_TYPE_BOTH))
#define BCM_LOG_LEVEL_SET(_id, _level_id, _level)   bcm_dev_log_id_set_level(_id, _level, _level), _level_id = _level
#else
/* CPE */
#define ONU
#define TARGET_LINUX
#include "rdp_common.h"
#include "access_macros.h"
#include "bdmf_interface.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_autogens.h"
#include "rdp_platform.h"

#ifdef BDMF_SYSTEM_SIM
#define SIMULATION_BUILD
#endif

/* Error mapping */
#define bcmos_errno             bdmf_error_t
#define BCM_ERR_OK              BDMF_ERR_OK
#define BCM_ERR_PARM            BDMF_ERR_PARM
#define BCM_ERR_STATE           BDMF_ERR_STATE
#define BCM_ERR_OVERFLOW        BDMF_ERR_OVERFLOW
#define BCM_ERR_ALREADY         BDMF_ERR_ALREADY
#define BCM_ERR_INTERNAL        BDMF_ERR_INTERNAL
#define BCM_ERR_NOENT           BDMF_ERR_NOENT
#define BCM_ERR_IO              BDMF_ERR_IO
#define BCM_ERR_NOT_SUPPORTED   BDMF_ERR_NOT_SUPPORTED
#define BCM_ERR_INTERNAL        BDMF_ERR_INTERNAL
#define BCM_ERR_NOMEM           BDMF_ERR_NOMEM
#define BCM_ERR_TOO_MANY        BDMF_ERR_TOO_MANY
#define BCM_ERR_RANGE           BDMF_ERR_RANGE
#define bcmos_strerror(_e)      bdmf_strerror(_e)


#define bcmolt_vport_id_e tmgroup_id_e
#define bcmolt_rdp_mac_type_e bdmf_rdp_mac_type_e

/* Other common types mapping */
typedef char bcmos_bool;
typedef struct dev_log_id
{
    char name[32];
} dev_log_id;

#define BCMOS_TRUE  1
#define BCMOS_FALSE 0
#define BCMOS_ROUND_UP(n, m)    (((n) + (m) - 1) & ~((m) - 1))
#define POSSIBLY_UNUSED(_v)     ((void)_v)
#define BCMOS_TRACE(level, fmt, args...) BDMF_TRACE_INFO(fmt, ## args)
#define BCMOS_TRACE_ERR         BDMF_TRACE_ERR
#define BCMOS_TRACE_CHECK_RETURN BDMF_TRACE_RET_IF_COND
#define BCM_SIZEOFARRAY(arr)    (sizeof(arr) / sizeof(*arr))
#define BCM_SIZEOFFIELD(s, f)   (sizeof(((s *)NULL)->f))

/* CLI compatibility */
#define bcmcli_session                  bdmf_session
#define bcmcli_cmd_parm                 bdmfmon_cmd_parm_t
#define bcmcli_print                    bdmf_session_print
#define bcmcli_session_print            bdmf_session_print
#define bcmcli_parm_get                 bdmfmon_parm_get
#define bcmcli_enum_val                 bdmfmon_enum_val_t
#define bcmcli_dir_find(_dir, _name)    bdmfmon_dir_find(_dir, _name)
#define bcmcli_dir_add(_dir, _name, _help, _extras) bdmfmon_dir_add(_dir, _name, _help, _extras)
#define bcmcli_token_destroy(_token)    bdmfmon_token_destroy(_token)
static inline bcmos_bool bcmcli_parm_is_set(bcmcli_session *session, const bcmcli_cmd_parm *parm)
{
    bcmos_bool parm_is_set = BCMOS_FALSE;
    if (parm)
    {
        parm_is_set = (parm->flags & BDMFMON_PARM_FLAG_ASSIGNED) ? BCMOS_TRUE : BCMOS_FALSE;
    }
    return parm_is_set;
}

typedef struct bdmfmon_entry            bcmcli_entry;
#define BCMCLI_MAKE_CMD                 BDMFMON_MAKE_CMD
#define BCMCLI_MAKE_CMD_NOPARM          BDMFMON_MAKE_CMD_NOPARM
#define BCMCLI_MAKE_PARM                BDMFMON_MAKE_PARM
#define BCMCLI_MAKE_PARM_RANGE          BDMFMON_MAKE_PARM_RANGE
#define BCMCLI_MAKE_PARM_RANGE_DEFVAL   BDMFMON_MAKE_PARM_RANGE_DEFVAL
#define BCMCLI_MAKE_PARM_DEFVAL         BDMFMON_MAKE_PARM_DEFVAL
#define BCMCLI_MAKE_PARM_ENUM           BDMFMON_MAKE_PARM_ENUM
#define BCMCLI_MAKE_PARM_ENUM_DEFVAL    BDMFMON_MAKE_PARM_ENUM_DEFVAL
#define BCMCLI_PARM_FLAG_NONE           0
#define BCMCLI_PARM_FLAG_OPTIONAL       BDMFMON_PARM_FLAG_OPTIONAL
#define BCMCLI_PARM_NUMBER              BDMFMON_PARM_NUMBER
#define BCMCLI_PARM_STRING              BDMFMON_PARM_STRING
#define BCMCLI_ENUM_LAST                BDMFMON_ENUM_LAST

/* Common utilities mapping */
extern int bdmf_strhex(const char *src, uint8_t *dst, uint16_t dst_len);
#define bcmolt_strhex                   bdmf_strhex
static inline void bcmcli_session_hexdump(bcmcli_session *session, const uint8_t *buf, uint32_t offset, uint32_t size, const char *prefix)
{
    if (prefix)
        bdmf_session_print(session, "%s\n", prefix);
    bdmf_session_hexdump(session, buf, offset, size);
}
#define bcmos_printf bdmf_print

/* Logging */

/* Type and function definitions for logging conversion to BDMF environment */ 
/** Trace level */
typedef enum
{
    BCMOS_TRACE_LEVEL_NONE,     /**< No trace output */
    BCMOS_TRACE_LEVEL_ERROR,    /**< Trace errors */
    BCMOS_TRACE_LEVEL_WARNING,  /**< Trace errors + warnings */
    BCMOS_TRACE_LEVEL_INFO,     /**< Trace errors + warnings + info */
    BCMOS_TRACE_LEVEL_VERBOSE,  /**< Trace errors + warnings + info + verbose info */
    BCMOS_TRACE_LEVEL_DEBUG,    /**< Trace everything */
} bcmos_trace_level;

/* Log level enum */
typedef enum
{
    DEV_LOG_LEVEL_NO_LOG = 0,
    DEV_LOG_LEVEL_FATAL,
    DEV_LOG_LEVEL_ERROR,
    DEV_LOG_LEVEL_WARNING,
    DEV_LOG_LEVEL_INFO,
    DEV_LOG_LEVEL_DEBUG,

    DEV_LOG_LEVEL_NUM_OF
} bcm_dev_log_level;

#define BCM_LOG_ID_DECLARE(_scope, _id)
#define BCM_LOG_LEVEL_DECLARE(_scope, _level) _scope bcm_dev_log_level _level
#define BCM_LOG_LEVEL_DECLARE_INIT(_scope, _level, _init_level) _scope bcm_dev_log_level _level = _init_level
#define BCM_LOG_REGISTER(_name, _level, _id)
#define BCM_LOG_LEVEL_SET(_id, _level_id, _level)  (_level_id = _level)
#define BCM_LOG(_level, _log_id, _fmt, _args...) BDMF_TRACE_DBG("%s#%d " # _level ": " _fmt, __FUNCTION__, __LINE__, ## _args)

/* Endian swapping */
#define BCMOS_ENDIAN_CPU_TO_BIG_U32(n) htonl(n)
#define BCMOS_ENDIAN_BIG_TO_CPU_U32(n) ntohl(n)

/* bcmos utilities */
#define bcmos_alloc     bdmf_alloc
#define bcmos_calloc    bdmf_calloc
#define bcmos_free      bdmf_free
#define bcmos_usleep   bdmf_usleep
#define BCM_HW_USLEEP  bdmf_usleep

/* Log type enum */
typedef enum
{
    /* Bit[0] - Print Enable, Bit[1] - Save Enable */
    DEV_LOG_ID_TYPE_NONE = 0,       /* NO SAVE, NO PRINT*/
    DEV_LOG_ID_TYPE_PRINT = 1,
    DEV_LOG_ID_TYPE_SAVE = 1 << 1,
    DEV_LOG_ID_TYPE_BOTH = DEV_LOG_ID_TYPE_PRINT | DEV_LOG_ID_TYPE_SAVE, /* SAVE & PRINT */
} bcm_dev_log_id_type;

/************************************************************************/
/*                                                                      */
/* Name: bcm_dev_log_id_register                                        */
/*                                                                      */
/* Abstract: Return logging name under the wright format                */
/*                                                                      */
/* Arguments:                                                           */
/*   name                - ID name                                      */
/*   default_log_level   - ID default log level                         */
/*   default_log_type    - ID default log type                          */
/*                                                                      */
/* Return Value:                                                        */
/*   dev_log_id containing the logging name                             */
/*                                                                      */
/************************************************************************/
static inline dev_log_id bcm_dev_log_id_register(const char *name, bcm_dev_log_level default_log_level, bcm_dev_log_id_type default_log_type)
{
    dev_log_id log_id;

    bdmf_strscpy(log_id.name, name, sizeof(log_id.name));
    return log_id;
}

#ifndef BDMF_NO_TRACE
#if defined(__KERNEL__)
    #define BCM_LOG_TM(level, log_id, fmt, args...)                   \
        do {                                                            \
            if ((level == DEV_LOG_LEVEL_ERROR) && (bdmf_global_trace_level >= bdmf_trace_level_error))      \
                printk("ERR: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                                \
            else if ((level == DEV_LOG_LEVEL_WARNING) && (bdmf_global_trace_level >= bdmf_trace_level_info))   \
                printk("WRN: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                                \
            else if ((level == DEV_LOG_LEVEL_INFO) && (bdmf_global_trace_level >= bdmf_trace_level_info))   \
                printk("INF: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                                \
            else if ((level == DEV_LOG_LEVEL_DEBUG) && (bdmf_global_trace_level >= bdmf_trace_level_debug)) \
                printk("DBG: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                                \
        } while(0)
#else
    #define BCM_LOG_TM(level, log_id, fmt, args...)                   \
        do {                                                            \
            if ((level == DEV_LOG_LEVEL_ERROR) && (bdmf_global_trace_level >= bdmf_trace_level_error))      \
                bdmf_trace("ERR: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                            \
            else if ((level == DEV_LOG_LEVEL_WARNING) && (bdmf_global_trace_level >= bdmf_trace_level_info))   \
                bdmf_trace("WRN: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                            \
            else if ((level == DEV_LOG_LEVEL_INFO) && (bdmf_global_trace_level >= bdmf_trace_level_info))   \
                bdmf_trace("INF: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                            \
            else if ((level == DEV_LOG_LEVEL_DEBUG) && (bdmf_global_trace_level >= bdmf_trace_level_debug)) \
                bdmf_trace("DBG: #%4d - %16s: " fmt, __LINE__, log_id.name, ## args);                            \
        } while(0)
#endif
#else
#define BCM_LOG_TM(level, log_id, fmt, args...)
#endif

#define BCM_LOG_TM_DBG(level, id, ...) BCM_LOG_TM(level, id, __VA_ARGS__)
   
#define BCMOS_RETURN_IF_ERROR(err) if (err != BCM_ERR_OK) return err
#define BCMOS_BREAK_IF_ERROR(err) if (err != BCM_ERR_OK) break

#endif /* #ifdef BCM_SUBSYSTEM_SWITCH */

#endif
