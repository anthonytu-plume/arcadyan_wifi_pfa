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
 * @file gpon_act_exec.c
 * @brief Gpon WAN Tx power controller — compile-time / runtime dispatcher.
 *        Provides the single public bcm_activity_* API and delegates to:
 *          - gpon_act_exec_pwm.c  when GPON_PWM is defined AND is_runtime_gpon()
 *            returns TRUE  (full GPON WAN Tx power saving support).
 *          - gpon_act_exec_no_pwm.c  in all other cases (dummy/no-op executor).
 *        Both implementation units are always compiled; the _pwm object is only
 *        linked when GPON_PWM is defined (controlled by the Makefile).
 * @date 2024-10-30
 */
#include "act_exec_common.h"

/************* F O R W A R D  D E C L A R A T I O N S *************/
/* No-PWM / dummy implementation — always linked */
activity_func_set_t *gpon_executor_no_pwm_init              (int argc, char **argv, void **in);
int                  gpon_executor_no_pwm_finalize          (void **in_data);
char                *gpon_executor_no_pwm_usage_info_get    (uint32_t *size);
char                *gpon_executor_no_pwm_runtime_info_get  (uint32_t *size);

#ifdef GPON_PWM
/* GPON_PWM-specific implementation — linked only when GPON_PWM is defined */
activity_func_set_t *gpon_executor_pwm_init                 (int argc, char **argv, void **in);
int                  gpon_executor_pwm_finalize             (void **in_data);
char                *gpon_executor_pwm_usage_info_get       (uint32_t *size);
char                *gpon_executor_pwm_runtime_info_get     (uint32_t *size);
#endif /* GPON_PWM */

/************** S T A T I C  &  G L O B A L  D A T A **************/
/** Assigned at init time (or runtime) based on the compile-time and runtime conditions */
static const activity_impl_ops_t *s_ops = NULL;

/******************************** A P I ****************************/
/**
 * @brief Main & single library method which returns a structure of API callbacks.
 *        Performs both the compile-time split (GPON_PWM defined vs. not) and the
 *        runtime split (is_runtime_gpon() TRUE vs. FALSE).
 * @param argc
 * @param argv
 * @param in   Caller-supplied in/out context pointer.
 * @return activity_func_set_t* on success, NULL on error.
 */
activity_func_set_t *bcm_activity_init(int argc, char **argv, void **in)
{
#ifdef GPON_PWM
    if (is_runtime_gpon())
    {
       static const activity_impl_ops_t pwm_ops = {
                    .init             = gpon_executor_pwm_init,
                    .finalize         = gpon_executor_pwm_finalize,
                    .usage_info_get   = gpon_executor_pwm_usage_info_get,
                    .runtime_info_get = gpon_executor_pwm_runtime_info_get,
                };
        s_ops = &pwm_ops;
    }
    else
#endif /* GPON_PWM */
    {
        static const activity_impl_ops_t no_pwm_ops = {
                    .init             = gpon_executor_no_pwm_init,
                    .finalize         = gpon_executor_no_pwm_finalize,
                    .usage_info_get   = gpon_executor_no_pwm_usage_info_get,
                    .runtime_info_get = gpon_executor_no_pwm_runtime_info_get,
                };  
        s_ops = &no_pwm_ops;
    }
    return s_ops->init(argc, argv, in);
}
/**
 * @brief Destructor — delegates to the implementation chosen at init time.
 * @param in_data Passed through to the active implementation.
 * @return 0 on success, -1 on error.
 */
int bcm_activity_finalize(void **in_data)
{
    return s_ops->finalize(in_data);
}
/**
 * @brief Return a malloc'd usage string — delegates to the active implementation.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_usage_info_get(uint32_t *size)
{
    return s_ops->usage_info_get(size);
}
/**
 * @brief Return a malloc'd runtime-configuration string — delegates to the active implementation.
 * @param size  Receives the string length (excluding NUL).
 * @return Heap-allocated string, caller must free().
 */
char *bcm_activity_runtime_info_get(uint32_t *size)
{
    return s_ops->runtime_info_get(size);
}
