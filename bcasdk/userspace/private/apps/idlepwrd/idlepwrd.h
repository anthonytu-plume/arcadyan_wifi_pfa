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
 * @file idlepwrd.h
 * @author
 * @brief Activity Monitor and Power Control Daemon header file.
 * @date 2024-11-05
 */
/************** V E R S I O N  D E S C R I P T I O N  *************
 * 0.0.1      Initial release
 * 0.0.4      Dynamic loading skeleton, orchestration mechanism, and PINE Core DVFS Governor logic design
 * 0.1.0      Multi-monitor to multi-executor dependency mechanism and state machine adaptation
 * 0.1.1      Platform enablement for GPON monitoring and support for non-GPON images
 * 0.1.2      Dynamic activities container generation based on runtime configuration
 * 0.1.3      Image-agnostic module loading and process lifecycle protection (lock/unlock)
 * 0.2.0      Per-module argument chunk passing and isolation
 * 0.2.1      Per-module log level isolation, generic argument parser, and safe load/start lifecycle separation
 * 0.2.2      KONA (968565) platform activities orchestration
 * 0.2.3      REDWOOD (968850) platform activities orchestration
******************************************************************/

#ifndef __IDLEPWRD_H__
#define __IDLEPWRD_H__

/************** M A C R O S  &  D E F I N I T I O N S *************/
/******************** R E L E A S E  I N F O **********************/
#define IPD_VERSION         "0.2.3"
#define RELEASE_STRING      "Released: " __DATE__ ", " __TIME__ ", Version: " IPD_VERSION

/******************** S H A R E D  D A T A ************************/
char                    program_name[256] = {0};
idle_pwr_global_data_t  g_data            =
{
    .pid_file = -1,
    .signal_caught = FALSE,
    .do_run = TRUE,
    .mon_exec_mutex = PTHREAD_MUTEX_INITIALIZER,
};

/************* F O R W A R D  D E C L A R A T I O N S *************/
static int alloc_set_activities_container (const activity_type_t type,
                                           const uint32_t count,
                                           const activity_t *src_act_list);

/************ P M A  T R E E S  G E N E R A T I O N ***************/
/**
 * @brief Creates activities' (monitor/s & executor/s) containers 
 *        according to the build time chip image configuration.
 * @return int 
 */
static inline int create_activities_containers(void)
{
     int rc = -1;

 /**
  * Platform-specific activity tree generation:
  * 
  * TAMPA     (CONFIG_BCM96837):  1 Monitor (gpon)          | 1 Executor (gpon)
  * PINE      (CONFIG_BCM968375): 2 Monitors (gpon+runner)  | 1 Executor (gpon)
  * EDMONTON  (CONFIG_BCM968880): 3 Monitors (gpon+runner+xlifrxoflw) | 2 Executors (gpon+xrdp)
  * KONA      (CONFIG_BCM968565): 1 Monitor (gpon)          | 1 Executor (gpon)
  * REDWOOD   (CONFIG_BCM968850): 1 Monitor (gpon)          | 1 Executor (gpon)
  */
 
 /* ============================================================================
  * TAMPA Platform (BCM96837)
  * Activity Tree: 1 Monitor (GPON) -> 1 Executor (GPON)
  * No XRDP/Runner monitoring - minimal power management
  * ============================================================================ */
 #if defined(CONFIG_BCM96837)
 #define MON_GPON_ACT_ID   0
 #define EXEC_GPON_ACT_ID  0

    if (0 == (rc = alloc_set_activities_container(_AT_MONITOR, 1,
                                                (activity_t [])
                                                {
                                                    [MON_GPON_ACT_ID] = 
                                                    {
                                                        .base_name = MON_GPON_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_GPON_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                })))
    {
        rc = alloc_set_activities_container(_AT_EXECUTOR, 1,
                                            (activity_t [])
                                            {
                                                [EXEC_GPON_ACT_ID] = 
                                                {
                                                    .base_name = EXEC_GPON_ACT,
                                                    .rel_mon_idx = (uint8_t [])
                                                    {
                                                        MON_GPON_ACT_ID,
                                                    },
                                                    .rel_count = 1,
                                                },
                                            });
    }

 /* ============================================================================
  * PINE Platform (BCM968375)
  * Activity Tree: 2 Monitors (GPON + Runner) -> 1 Executor (GPON)
  * Runner monitor has no userspace executor (core DVFS handled in kernel)
  * ============================================================================ */
#elif defined(CONFIG_BCM968375)
#define MON_GPON_ACT_ID   0
#define MON_RUNNER_ACT_ID 1
#define EXEC_GPON_ACT_ID  0

    if (0 == (rc = alloc_set_activities_container(_AT_MONITOR, 2,
                                                (activity_t [])
                                                {
                                                    [MON_GPON_ACT_ID] = 
                                                    {
                                                        .base_name = MON_GPON_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_GPON_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                    [MON_RUNNER_ACT_ID] = 
                                                    {
                                                        .base_name = MON_RUNNER_ACT,
                                                        .rel_count = 0, /* No related executor (core dvfs is de/activated in K-space) */
                                                    },
                                                })))
    {
        rc = alloc_set_activities_container(_AT_EXECUTOR, 1,
                                            (activity_t [])
                                            {
                                                [EXEC_GPON_ACT_ID] = 
                                                {
                                                    .base_name = EXEC_GPON_ACT,
                                                    .rel_mon_idx = (uint8_t [])
                                                    {
                                                        MON_GPON_ACT_ID,
                                                    },
                                                    .rel_count = 1,
                                                },
                                            });
    }

 /* ============================================================================
  * EDMONTON Platform (BCM968880)
  * Activity Tree: 3 Monitors (GPON + Runner + XLIF) -> 2 Executors (GPON + XRDP)
  * Full power management with XRDP clock divider support
  * ============================================================================ */
#elif defined(CONFIG_BCM968880)
#define MON_GPON_ACT_ID         0
#define MON_RUNNER_ACT_ID       1
#define MON_XLIFRXOFLW_ACT_ID   2
#define EXEC_GPON_ACT_ID        0
#define EXEC_XRDP_ACT_ID        1

    if (0 == (rc = alloc_set_activities_container(_AT_MONITOR, 3,
                                                (activity_t [])
                                                {
                                                    [MON_GPON_ACT_ID] = 
                                                    {
                                                        .base_name = MON_GPON_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_GPON_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                    [MON_RUNNER_ACT_ID] = 
                                                    {
                                                        .base_name = MON_RUNNER_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_XRDP_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                    [MON_XLIFRXOFLW_ACT_ID] = 
                                                    {
                                                        .base_name = MON_XLIFRXOFLW_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_XRDP_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                })))
    {
        rc = alloc_set_activities_container(_AT_EXECUTOR, 2,
                                            (activity_t [])
                                            {
                                                [EXEC_GPON_ACT_ID] = 
                                                {
                                                    .base_name = EXEC_GPON_ACT,
                                                    .rel_mon_idx = (uint8_t [])
                                                    {
                                                        MON_GPON_ACT_ID,
                                                    },
                                                    .rel_count = 1,
                                                },
                                                [EXEC_XRDP_ACT_ID] = 
                                                {
                                                    .base_name = EXEC_XRDP_ACT,
                                                    .rel_mon_idx = (uint8_t [])
                                                    {
                                                        MON_RUNNER_ACT_ID,
                                                        MON_XLIFRXOFLW_ACT_ID,
                                                    },
                                                    .rel_count = 2,
                                                },
                                            });
    }

 /* ============================================================================
  * KONA Platform (BCM968565)
  * Activity Tree: 1 Monitor (GPON) -> 1 Executor (GPON)
  * No XRDP/Runner monitoring - minimal power management
  * ============================================================================ */
#elif defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define MON_GPON_ACT_ID   0
#define EXEC_GPON_ACT_ID  0

    if (0 == (rc = alloc_set_activities_container(_AT_MONITOR, 1,
                                                (activity_t [])
                                                {
                                                    [MON_GPON_ACT_ID] = 
                                                    {
                                                        .base_name = MON_GPON_ACT,
                                                        .rel_exec_idx = (uint8_t [])
                                                        {
                                                            EXEC_GPON_ACT_ID,
                                                        },
                                                        .rel_count = 1,
                                                    },
                                                })))
    {
        rc = alloc_set_activities_container(_AT_EXECUTOR, 1,
                                            (activity_t [])
                                            {
                                                [EXEC_GPON_ACT_ID] = 
                                                {
                                                    .base_name = EXEC_GPON_ACT,
                                                    .rel_mon_idx = (uint8_t [])
                                                    {
                                                        MON_GPON_ACT_ID,
                                                    },
                                                    .rel_count = 1,
                                                },
                                            });
    }
 /* ============================================================================
  * REDWOOD Platform (BCM968850)
  * Activity Tree: 1 Monitor (GPON) -> 1 Executor (GPON)
  * ============================================================================ */
  #elif defined(CONFIG_BCM968850)
  #define MON_GPON_ACT_ID         0
  #define EXEC_GPON_ACT_ID        0
  
      if (0 == (rc = alloc_set_activities_container(_AT_MONITOR, 1,
                                                  (activity_t [])
                                                  {
                                                      [MON_GPON_ACT_ID] = 
                                                      {
                                                          .base_name = MON_GPON_ACT,
                                                          .rel_exec_idx = (uint8_t [])
                                                          {
                                                              EXEC_GPON_ACT_ID,
                                                          },
                                                          .rel_count = 1,
                                                      },
                                                  })))
      {
          rc = alloc_set_activities_container(_AT_EXECUTOR, 1,
                                              (activity_t [])
                                              {
                                                  [EXEC_GPON_ACT_ID] = 
                                                  {
                                                      .base_name = EXEC_GPON_ACT,
                                                      .rel_mon_idx = (uint8_t [])
                                                      {
                                                          MON_GPON_ACT_ID,
                                                      },
                                                      .rel_count = 1,
                                                  },
                                              });
      }
#endif /* Platform-specific activity tree configuration */
     return rc;
}

#endif /* !__IDLEPWRD_H__ */
