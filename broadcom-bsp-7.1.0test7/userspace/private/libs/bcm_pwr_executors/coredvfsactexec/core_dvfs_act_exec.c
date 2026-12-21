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
 * @file soc_dvfs_executor.c
 * @author
 * @brief SoC DVFS power executor.
 * Implements bcm_act_pwm_api.h interface
 * @date 2024-12-10
 */
#include <fcntl.h>
#include "act_exec_common.h"

/***************** D E F I N I T I O N S  &  M A C R O S *********/
#define USAGE_STRING_TEMPLATE \
    ACT_USAGE_LOG_LEVEL_FMT
#define USAGE_STRING_PARMS_LIST \
    ACT_USAGE_LOG_LEVEL_PARAMS

#define RUNTIME_STRING_TEMPLATE \
    ACT_RUNTIME_LOG_LEVEL_FMT
#define RUNTIME_STRING_PARAMS_LIST \
    ACT_RUNTIME_LOG_LEVEL_PARAMS(tu_log_level)

/**************** T Y P E S  &  D E F I N I T I O N S *************/
#define CORE_AVS "/sys/power/dvfs/Core_AVS"
#define CORE_AVS_P_STATE_FULL "full"
#define CORE_AVS_P_STATE_BASE "base"

/**/
typedef struct {
    int core_avs_fd;
} core_dvfs_cfg_t;

/************** S T A T I C & G L O B A L  D A T A ****************/
/**
 * @brief
 */
static ipc_data_t local_data = 
{
    .state = _BSPS_ACTIVE,
    .proprietary = (core_dvfs_cfg_t []) 
    {
        {
            .core_avs_fd = -1,
        },
    },
};

/************* F O R W A R D  D E C L A R A T I O N S *************/
/***** C A L L B A C K S ******/
static int                     activate_soc_dvfs    (void);
static int                     deactivate_soc_dvfs  (void);
static bcm_system_act_state_t  get_soc_dvfs_state   (void);
/***** H E L P E R S **********/
static int                     soc_dvfs_set         (BOOL en);
static int                     parse_program_args   (int argc, char **argv);
static int                     format_usage         (char *buf, size_t bufsz);
static int                     format_runtime       (char *buf, size_t bufsz);

/******************************** A P I ***************************/
/**
 * @brief Return a malloc'd usage string for this executor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_usage_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_usage, size);
}
/**
 * @brief Return a malloc'd runtime-configuration string for this executor.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_runtime_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_runtime, size);
}

/**
 * @brief Main & single library method which returns a structure of
 * API callbacks aka constructor
 * @param argc
 * @param argv
 * @param in_data
 * @return activity_func_set_t*
 */
activity_func_set_t *bcm_activity_init(int argc, char **argv, void **in)
{
    static activity_func_set_t api = 
    {
        .activate = activate_soc_dvfs,
        .deactivate = deactivate_soc_dvfs,
        .get_state = get_soc_dvfs_state,
    };
    activity_func_set_t *fs = NULL;

    if (0 == parse_program_args(argc, argv))
    {
        print_log(DBG, "construct");
        errno = 0;
        if ((-1 != ((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd) || 
            (-1 != ((((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd = open(CORE_AVS, O_WRONLY)))))
        {
            fs = &api;
            set_publisher_info_block(&local_data.pib, &(*((ipc_data_t **)in))->pib);
        }
        else
        {
            print_log(ERROR, "Failed to open " CORE_AVS " file, reason: %s", strerror(errno));
        }
    }

    print_log(TRACE, );
    return fs;
}
/**
 * @brief dvfs core activity destructor
 * @param __attribute__ 
 * @return int 
 */
int bcm_activity_finalize(void **in_data __attribute__ ((unused)))
{
    int rc = 0;
    if ((-1 != ((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd))
    {
        print_log(DBG, "destruct");
        rc = close(((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd);
        ((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd = -1;
    }
    return rc;
}
/************************* C A L L B A C K S **********************/
/**
 * @brief
 * @return int
 */
static int activate_soc_dvfs(void)
{
    return soc_dvfs_set(__ON__);
}
/**
 * @brief
 * @return int
 */
static int deactivate_soc_dvfs(void)
{
    return soc_dvfs_set(__OFF__);
}
/**
 * @brief Get the xrdp state object
 * @return bcm_system_act_state_t
 */
static bcm_system_act_state_t get_soc_dvfs_state(void)
{
    return ACT_STATE(local_data.state);
}

/**************************** H E L P E R S ***********************/
/**
 * @brief 
 * @param en 
 * @return int 
 */
static int soc_dvfs_set(BOOL en)
{
    int rc = (-1 == write(((core_dvfs_cfg_t *)(local_data.proprietary))->core_avs_fd,
                          en ? CORE_AVS_P_STATE_BASE : CORE_AVS_P_STATE_FULL,
                          en ? strlen(CORE_AVS_P_STATE_BASE) : strlen(CORE_AVS_P_STATE_FULL))) ? -1 : 0;

    local_data.state = ((en) ? ACT_RES(rc) : DEACT_RES(rc));
    print_log(DBG, "State: %s(%d), rc: %d", GET_SYSTEM_ACT_STATE_DESC(get_soc_dvfs_state()),
                                            get_soc_dvfs_state(), rc);
    return rc;
}
/**
 * @brief Parse executor-specific command-line arguments.
 * @param argc  Argument count.
 * @param argv  Argument vector.
 * @return 0 on success, -1 on error.
 */
static int parse_program_args(int argc, char **argv)
{
    const gpc_parse_opt_desc_t descs[] =
    {
        GPC_LOG_LEVEL_OPT_DESC(SHELL_IDLEPWD_LOG_LEVEL_PARAM, tu_log_level),
    };
    return gpc_parse_program_args(argc, argv, descs, sizeof(descs) / sizeof(descs[0]));
}
/* format_usage generated via the generic macro */
GPC_DEFINE_FORMAT_USAGE(USAGE_STRING_TEMPLATE, USAGE_STRING_PARMS_LIST)
/* format_runtime generated via the generic macro */
GPC_DEFINE_FORMAT_RUNTIME(RUNTIME_STRING_TEMPLATE, RUNTIME_STRING_PARAMS_LIST)