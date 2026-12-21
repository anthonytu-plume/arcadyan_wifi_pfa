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
 * @brief tr181-qos-brcm plugin entry point
 *
 * Main entry point for the Ambiorix plugin. Initializes all
 * sub-modules for Queue, Classification, Shaper, Policer,
 * QueueStats, WMM marking, and event subscription.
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

#include "qos_queue.h"
#include "qos_classification.h"
#include "qos_shaper.h"
#include "qos_policer.h"
#include "qos_queuestats.h"
#include "qos_utils.h"

#define ME "qos-main"

static amxd_dm_t *s_dm = NULL;
static amxo_parser_t *s_parser = NULL;

int _tr181_qos_brcm_main(int reason,
                          amxd_dm_t *dm,
                          amxo_parser_t *parser);

/*
 * ============================================================================
 * XTM/PON Event Subscription
 * ============================================================================
 */

/**
 * @brief Callback function triggered when an interface link status changes.
 *
 * This function processes the status change of a network link (e.g. ATM, PTM,
 * Ethernet). When a link goes up, it configures the default queues, applies
 * pending queues, configures shapers, and reconfigures classification rules.
 * When a link goes down, it marks the queues as pending.
 *
 * @param sig_name Signal name (unused).
 * @param data     A variant containing the path and status change details.
 * @param priv     Private user data (unused).
 */
static void qos_on_link_changed(UNUSED const char *sig_name,
                                const amxc_var_t *data,
                                UNUSED void *priv)
{
    const char *path = GETP_CHAR(data, "path");
    const char *new_status = GETP_CHAR(data, "parameters.Status.to");
    char intf_name[32];

    if (path == NULL || new_status == NULL) {
        return;
    }

    SAH_TRACEZ_INFO(ME, "Link event: %s -> %s", path, new_status);

    qos_util_fullpath_to_ifname(path, intf_name, sizeof(intf_name));

    if (strcmp(new_status, "Up") == 0) {
        qos_queue_ensure_defaults(intf_name);
        qos_queue_config_pending_on_intf(intf_name);
        qos_shaper_config_on_intf(intf_name);
        qos_class_reconfig_all(intf_name);
    } else {
        qos_queue_mark_pending_on_intf(intf_name);
    }
}

/**
 * @brief Initialize event subscriptions for physical and link layer interfaces.
 *
 * Subscribes to ATM Link, PTM Link, Optical Interface, Ethernet Interface,
 * and Ethernet Link status change events in the data model.
 */
static void qos_event_init(void)
{
    amxb_bus_ctx_t *bus_ctx = NULL;

    SAH_TRACEZ_INFO(ME, "Subscribing to interface link events");

#ifdef DMP_DEVICE2_ATMLINK_1
    bus_ctx = amxb_be_who_has("ATM.Link.");
    if (bus_ctx != NULL) {
        amxb_subscribe(bus_ctx, "ATM.Link.", NULL,
                       qos_on_link_changed, NULL);
        SAH_TRACEZ_INFO(ME, "Subscribed to ATM.Link events");
    }
#endif

#ifdef DMP_DEVICE2_PTMLINK_1
    bus_ctx = amxb_be_who_has("PTM.Link.");
    if (bus_ctx != NULL) {
        amxb_subscribe(bus_ctx, "PTM.Link.", NULL,
                       qos_on_link_changed, NULL);
        SAH_TRACEZ_INFO(ME, "Subscribed to PTM.Link events");
    }
#endif

#ifdef DMP_DEVICE2_OPTICAL_1
    bus_ctx = amxb_be_who_has("Optical.Interface.");
    if (bus_ctx != NULL) {
        amxb_subscribe(bus_ctx, "Optical.Interface.", NULL,
                       qos_on_link_changed, NULL);
        SAH_TRACEZ_INFO(ME, "Subscribed to Optical.Interface events");
    }
#endif

    /* Ethernet WAN / LAN events */
    bus_ctx = amxb_be_who_has("Ethernet.Interface.");
    if (bus_ctx != NULL) {
        amxb_subscribe(bus_ctx, "Ethernet.Interface.", NULL,
                       qos_on_link_changed, NULL);
        SAH_TRACEZ_INFO(ME, "Subscribed to Ethernet.Interface events");
    }

    bus_ctx = amxb_be_who_has("Ethernet.Link.");
    if (bus_ctx != NULL) {
        amxb_subscribe(bus_ctx, "Ethernet.Link.", NULL,
                       qos_on_link_changed, NULL);
        SAH_TRACEZ_INFO(ME, "Subscribed to Ethernet.Link events");
    }

    /* Suppress unused warning when no DMP flags are defined */
    (void)bus_ctx;
    (void)qos_on_link_changed;
}

/*
 * ============================================================================
 * Module Init/Cleanup
 * ============================================================================
 */

/**
 * @brief Initialize all QoS sub-modules and event handlers.
 *
 * This function is called on plugin startup to initialize the Queue,
 * Classification, Shaper, Policer, and QueueStats sub-modules, and
 * register link change events.
 *
 * @return int 0 on success, or non-zero on failure.
 */
static int qos_init(void)
{
    SAH_TRACEZ_INFO(ME, "Initializing tr181-qos-brcm...");

    qos_queue_init(s_dm);
    qos_class_init(s_dm);
    qos_shaper_init(s_dm);
    qos_policer_init(s_dm);
    qos_queuestats_init(s_dm);

    qos_event_init();

    return 0;
}

/**
 * @brief Clean up all QoS sub-modules.
 *
 * This function is called on plugin stop to clean up all modules
 * in the reverse order of initialization.
 */
static void qos_cleanup(void)
{
    SAH_TRACEZ_INFO(ME, "Cleanup tr181-qos-brcm");

    qos_queuestats_cleanup();
    qos_policer_cleanup();
    qos_shaper_cleanup();
    qos_class_cleanup();
    qos_queue_cleanup();
}

/*
 * ============================================================================
 * Plugin Entry Point
 * ============================================================================
 */

/**
 * @brief Main entry point for the tr181-qos-brcm Ambiorix plugin.
 *
 * This function handles the plugin startup (reason = 0) and shutdown (reason = 1)
 * events dispatched by the Ambiorix runtime.
 *
 * @param reason Entry reason (0 for start, 1 for stop).
 * @param dm     Pointer to the data model.
 * @param parser Pointer to the parser context.
 *
 * @return int 0 on success, or -1 on failure/unknown reason.
 */
int _tr181_qos_brcm_main(int reason,
                          amxd_dm_t *dm,
                          amxo_parser_t *parser)
{
    int rv = 0;

    switch (reason) {
    case 0:
        s_dm = dm;
        s_parser = parser;
        rv = qos_init();
        if (rv == 0) {
            SAH_TRACEZ_INFO(ME, "Started - Full QoS registered");
        }
        break;

    case 1:
        qos_cleanup();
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
