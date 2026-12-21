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
#include <string.h>

#include "wifi_main.h"
#include "manager.h"
#include "debug.h"
#include "wifi_qos.h"
#include "wifi_link.h"
#include "wifi_ssid.h"
#include "wifi_event.h"
#include "wifi_restart_manager.h"

static amxd_dm_t* data_model_p = NULL;
static amxo_parser_t* parser_p = NULL;
static uint32_t debug_level = 0;
static bool log_to_console = false;

static inline void wifi_set_dm(amxd_dm_t* dm) {
    data_model_p = dm;
}

static inline void wifi_set_parser(amxo_parser_t* parser) {
    parser_p = parser;
}

amxd_dm_t* PRIVATE wifi_get_dm(void)
{
    return data_model_p;
}

amxo_parser_t* PRIVATE wifi_get_parser(void)
{
    return parser_p;
}

uint32_t wifi_get_debug_level(void) {
    return debug_level;
}

bool wifi_log_to_console(void) {
    return log_to_console;
}

static void handle_netlink_fd(int fd, UNUSED void* priv)
{
    when_false_trace(fd > 0, exit, ERROR, "Invalid fd [%d]", fd);
    wifi_link_handle_netlink_event(fd, ssid_handle_netlink_event);
exit:
    return;
}

static int wifi_init(amxd_dm_t* dm, amxo_parser_t* parser)
{
    int rc = -1;

    wifi_set_dm(dm);
    wifi_set_parser(parser);

    debug_level = GETP_UINT32(&parser->config, "sahtrace.level");
    const char* log_dest = GETP_CHAR(&parser->config, "sahtrace.type");
    if (log_dest) {
        if (strcmp(log_dest, "stdout") && strcmp(log_dest, "stderr")) {
            log_to_console = false;
        } else {
            log_to_console = true;
        }
    }

    /* TODO: Initialize other modules here */
    rc = wifi_link_init();
    when_false_trace(rc == 0, exit, ERROR, "Failed to initialize wifi_link");
    int netlink_fd = wifi_link_get_netlink_fd();
    if (netlink_fd > 0) {
        if (amxo_connection_add(parser_p, netlink_fd, handle_netlink_fd, NULL, AMXO_CUSTOM, NULL) != 0) {
            SAH_TRACE_ERROR("Failed to add netlink connection");
            goto exit;
        }
    }

    rc = wifi_qos_init();
    when_false_trace(rc == 0, exit, ERROR, "Failed to initialize wifi_qos");
    rc = manager_init();
    when_false_trace(rc == 0, exit, ERROR, "Failed to initialize manager");
    rc = wifi_event_init();
    when_false_trace(rc == 0, exit, ERROR, "Failed to initialize wifi_event");
    rc = wifi_restart_manager_init();
    when_false_trace(rc == 0, exit, ERROR, "Failed to initialize wifi_restart_manager");
    SAH_TRACEZ_NOTICE(ME, "tr181-wifi plugin initialized");

exit:
    return rc;
}

static int wifi_cleanup(UNUSED amxd_dm_t* dm, UNUSED amxo_parser_t* parser)
{
    wifi_set_dm(NULL);
    wifi_set_parser(NULL);

    /* Best effort cleanup */
    wifi_restart_manager_cleanup();
    wifi_event_cleanup();
    manager_cleanup();
    wifi_qos_cleanup();
    wifi_link_cleanup();
    return 0;
}

int _wifi_main(int reason,
               amxd_dm_t* dm,
               amxo_parser_t* parser)
{
    int rc = -1;

    switch (reason) {
        case AMXO_START:
            SAH_TRACEZ_NOTICE(ME, "Start the TR181-wifi plugin");
            rc = wifi_init(dm, parser);
            break;

        case AMXO_STOP:
            SAH_TRACEZ_NOTICE(ME, "Stop the TR181-wifi plugin");
            rc = wifi_cleanup(dm, parser);
            break;
        default:
            break;
    }

    return rc;
}
