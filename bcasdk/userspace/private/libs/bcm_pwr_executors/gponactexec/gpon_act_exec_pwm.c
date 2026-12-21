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
 * @file gpon_act_exec_pwm.c
 * @brief Gpon WAN Tx power controller — GPON_PWM implementation.
 *        Compiled as an independent object when GPON_PWM is defined.
 * @date 2026-05-10
 */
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

/***************** T Y P E S  D E F I N I T I O N S ***************/
/**/
typedef struct 
{
    ipc_data_t                      gen_data;
    BCM_Ploam_Pwm_Local_Indicators  lsi;
} gpon_exec_ipc_data_t;

/************** S T A T I C & G L O B A L  D A T A ****************/
/**
 * @brief
 */
static gpon_exec_ipc_data_t local_data =
{
    .gen_data = 
    {
        .state = _BSPS_ACTIVE,
    }
};

/************* F O R W A R D  D E C L A R A T I O N S *************/
/***** C A L L B A C K S ******/
static int                     activate_gpon_pwm    (void);
static int                     deactivate_gpon_pwm  (void);
static bcm_system_act_state_t  get_gpon_pwm_state   (void);
/******* H E L P E R S ********/
static int                     parse_program_args          (int argc, char **argv);
static int                     format_usage                (char *buf, size_t bufsz);
static int                     format_runtime              (char *buf, size_t bufsz);
/* Public API — called from gpon_act_exec.c dispatcher */
activity_func_set_t           *gpon_executor_pwm_init          (int argc, char **argv, void **in);
int                            gpon_executor_pwm_finalize      (void **in_data);
char                          *gpon_executor_pwm_usage_info_get (uint32_t *size);
char                          *gpon_executor_pwm_runtime_info_get(uint32_t *size);

/******************************** A P I ***************************/
/**
 * @brief No-op finalizer for the GPON_PWM executor.
 * @param in_data Unused.
 * @return 0
 */
int gpon_executor_pwm_finalize(void **in_data __attribute__ ((unused)))
{
    return 0;
}
/**
 * @brief Return a malloc'd usage string — GPON_PWM implementation.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *gpon_executor_pwm_usage_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_usage, size);
}
/**
 * @brief Return a malloc'd runtime-configuration string — GPON_PWM implementation.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *gpon_executor_pwm_runtime_info_get(uint32_t *size)
{
    return gpc_alloc_info_string(format_runtime, size);
}
/**
 * @brief GPON_PWM implementation init — called by gpon_act_exec.c when
 *        GPON_PWM is defined and is_runtime_gpon() returns TRUE.
 * @param argc
 * @param argv
 * @param in   Caller-supplied in/out context pointer.
 * @return activity_func_set_t* on success, NULL on error.
 */
activity_func_set_t *gpon_executor_pwm_init(int argc, char **argv, void **in)
{
    activity_func_set_t *func_set = NULL;
    static activity_func_set_t api = 
    {
        .activate = activate_gpon_pwm,
        .deactivate = deactivate_gpon_pwm,
        .get_state = get_gpon_pwm_state,
    };

    if (0 == parse_program_args(argc, argv))
    {
        BCM_Ploam_StackMode mode = {0};

        /* No stack mode, no support*/
        if (0 != poll_gpon_stack_mode(&mode, 2 * MSEC_PER_SEC))
        {
            print_log(ERROR, "Power feature is not supported");
        }
        else /* Choose the right LSI for GPON type and load API */
        {
            local_data.lsi = (BCM_PLOAM_MODE_GPON == (BCM_Ploam_StackModeEnum)mode.stackMode) ?
                PON_PWM_LOCAL_DOSE_INDICATOR : PON_PWM_LOCAL_SLEEP_INDICATOR;
            func_set = &api;
            set_publisher_info_block(&local_data.gen_data.pib, &(*((ipc_data_t **)in))->pib);
        }
    }
    print_log(TRACE, );
    return func_set;
}

/************************* C A L L B A C K S **********************/
/**
 * @brief
 * @return int
 */
static int activate_gpon_pwm(void)
{
    BCM_Ploam_Pwm_States pwm_state;
    int rc = -1;

    print_log(TRACE, );

    if (((!gponCtl_getPonPwmState(&pwm_state)) && (IS_SA_ON(pwm_state)) && (!IS_PWM_SAVING_MODE(pwm_state))))
    {
        rc = gponCtl_setGponPwmLocalIndicator(&local_data.lsi);
    }
    local_data.gen_data.state = ACT_RES(rc);
    return rc;
}
/**
 * @brief
 * @return int
 */
static int deactivate_gpon_pwm(void)
{
    BCM_Ploam_Pwm_States pwm_state;
    /**
     * Assuming success because once pwm saving mode is off,
     * the feature is already disabled by gpon pwm stack
     */
    int rc = 0;

    print_log(TRACE, );
    if (((!gponCtl_getPonPwmState(&pwm_state)) && (IS_PWM_SAVING_MODE(pwm_state))))
    {
        rc = gponCtl_setGponPwmLocalIndicator(&(BCM_Ploam_Pwm_Local_Indicators){PON_PWM_LOCAL_WAKE_INDICATOR});
    }
    local_data.gen_data.state = DEACT_RES(rc);
    return rc;
}
/**
 * @brief Get the gpon pwm status object
 * @return bcm_system_act_state_t
 */
static bcm_system_act_state_t get_gpon_pwm_state(void)
{
    return ACT_STATE(local_data.gen_data.state);
}

/*************************** H E L P E R S ************************/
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
