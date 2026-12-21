/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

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
 * @file qos_main.c
 * @brief tr181-qos-brcm-lite plugin entry point
 *
 * This is the main entry point for the Ambiorix plugin.
 * Module-specific callbacks are implemented in separate files:
 *   - qos_queue.c:  Queue object callbacks
 *   - qos_shaper.c: Shaper object callbacks
 *   - qos_wmm.c:    WMM marking handler
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxo/amxo.h>
#include <amxb/amxb.h>

#include <debug/sahtrace.h>

#include "qos_common.h"
#include "qos_queue.h"
#include "qos_shaper.h"
#include "qos_wmm.h"

#define ME "qos-main"

static amxd_dm_t* s_dm = NULL;
static amxo_parser_t* s_parser = NULL;

/*
 * ============================================================================
 * Forward Declaration for Entry Point
 * ============================================================================
 */
int _tr181_qos_brcm_lite_main(int reason,
                              amxd_dm_t* dm,
                              amxo_parser_t* parser);

/*
 * ============================================================================
 * Module Init/Cleanup
 * ============================================================================
 */

/**
 * @brief Initialize the QoS lite module
 *
 * Initializes all sub-modules:
 * - Queue callbacks
 * - Shaper callbacks
 * - WMM marking handler (waits for WiFi.SSID. and subscribes to events)
 *
 * @return 0 on success, non-zero on failure
 */
static int qos_lite_init(void) {
    SAH_TRACEZ_INFO(ME, "Initializing...");

    /* Initialize Queue module */
    qos_queue_init(s_dm);

    /* Initialize Shaper module */
    qos_shaper_init(s_dm);

    /*
     * Initialize WMM handler - it will wait for WiFi.SSID. to become
     * available and then subscribe to events. This is non-blocking.
     */
    qos_wmm_init();

    /*
     * ODL handles:
     * - Device.QoS namespace registration
     * - Queue/Shaper object definitions
     * - Parameter persistence
     */

    return 0;
}

/**
 * @brief Cleanup the QoS lite module
 */
static void qos_lite_cleanup(void) {
    SAH_TRACEZ_INFO(ME, "Cleanup");

    /* Cleanup WMM handler */
    qos_wmm_cleanup();

    /* Cleanup Shaper module */
    qos_shaper_cleanup();

    /* Cleanup Queue module */
    qos_queue_cleanup();

    /*
     * Ambiorix handles object/parameter cleanup automatically
     */
}

/*
 * ============================================================================
 * Plugin Entry Point
 * ============================================================================
 */

/**
 * @brief Main entry point for the Ambiorix plugin
 *
 * This function is called by Ambiorix runtime (amxrt) when:
 * - reason=0: Plugin is being started
 * - reason=1: Plugin is being stopped
 *
 * @param reason 0 = start, 1 = stop
 * @param dm Pointer to data model
 * @param parser Pointer to ODL parser
 * @return 0 on success, non-zero on failure
 */
int _tr181_qos_brcm_lite_main(int reason,
                              amxd_dm_t* dm,
                              amxo_parser_t* parser) {
    int rv = 0;

    switch (reason) {
        case 0: /* Start */
            s_dm = dm;
            s_parser = parser;
            rv = qos_lite_init();
            if (rv == 0) {
                SAH_TRACEZ_INFO(ME, "Started - QoS namespace registered");
            }
            break;

        case 1: /* Stop */
            qos_lite_cleanup();
            s_dm = NULL;
            s_parser = NULL;
            SAH_TRACEZ_INFO(ME, "Stopped");
            break;

        default:
            rv = -1;
            break;
    }

    return rv;
}
