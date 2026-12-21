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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxp/amxp_timer.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_parameter.h>
#include <amxb/amxb.h>
#include <debug/sahtrace.h>

#include "wifi_restart_manager.h"
#include "wifi_main.h"

#define ME "restart_mgr"

#define WIFI_RESTART_DEBOUNCE_DELAY_MS 500

static bool g_is_nvram_write = false;

void wifi_restart_manager_set_nvram_write(bool is_nvram_write)
{
    g_is_nvram_write = is_nvram_write;
}

bool wifi_restart_manager_get_nvram_write(void)
{
    return g_is_nvram_write;
}

static amxp_timer_t* restart_timer = NULL;

static int call_wlssk_restart(void)
{
    amxb_bus_ctx_t* bus_ctx = amxb_be_who_has("wlssk.service");
    if (!bus_ctx) {
        SAH_TRACEZ_ERROR(ME, "Failed to find bus context for wlssk.service");
        return -1;
    }

    amxc_var_t ret;
    amxc_var_init(&ret);

    SAH_TRACEZ_NOTICE(ME, "Invoking wlssk.service restart method");
    int rc = amxb_call(bus_ctx, "wlssk.service", "restart", NULL, &ret, 5);
    amxc_var_clean(&ret);

    if (rc != AMXB_STATUS_OK) {
        SAH_TRACEZ_ERROR(ME, "wlssk.service restart call failed: %d", rc);
        return -1;
    }

    SAH_TRACEZ_NOTICE(ME, "Successfully requested wlssk restart via amxb");
    return 0;
}

static void restart_timer_cb(amxp_timer_t* timer, void* priv)
{
    (void)timer;
    (void)priv;

    SAH_TRACEZ_NOTICE(ME, "Debounce timer expired, calling wlssk restart");
    call_wlssk_restart();
}

int wifi_restart_manager_init(void)
{
    int rc = amxp_timer_new(&restart_timer, restart_timer_cb, NULL);
    if (rc != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to create restart debounce timer: %d", rc);
        return -1;
    }

    SAH_TRACEZ_NOTICE(ME, "WiFi Restart Manager initialized successfully");
    return 0;
}

void wifi_restart_manager_cleanup(void)
{
    if (restart_timer) {
        amxp_timer_delete(&restart_timer);
        restart_timer = NULL;
    }
    SAH_TRACEZ_NOTICE(ME, "WiFi Restart Manager cleaned up");
}

void wifi_restart_manager_request_restart(const char* object_path, const char* parameter)
{
    /* Suppress restart requests during boot before wlssk has completed initial setup */
    if (access("/tmp/wlssk_init_done", F_OK) != 0) {
        SAH_TRACEZ_NOTICE(ME, "Restart suppressed: wlssk initial startup in progress!");
        return;
    }

    if (!restart_timer) {
        SAH_TRACEZ_ERROR(ME, "Restart manager not initialized, triggering immediate restart");
        call_wlssk_restart();
        return;
    }

    SAH_TRACEZ_NOTICE(ME, "Restart requested by %s (param: %s). Starting/re-starting %d ms debounce timer",
                      object_path ? object_path : "unknown",
                      parameter ? parameter : "unknown",
                      WIFI_RESTART_DEBOUNCE_DELAY_MS);

    /* amxp_timer_start will automatically reset/restart the timer if it was already running */
    amxp_timer_start(restart_timer, WIFI_RESTART_DEBOUNCE_DELAY_MS);
}

static bool parameter_triggers_restart(const char* object_path, const char* param_name)
{
    amxd_dm_t* dm = wifi_get_dm();
    if (!dm || !object_path || !param_name) {
        return false;
    }

    amxd_object_t* object = amxd_dm_findf(dm, "%s", object_path);
    if (!object) {
        return false;
    }

    amxd_param_t* param = amxd_object_get_param_def(object, param_name);
    if (!param) {
        return false;
    }

    return amxd_param_has_flag(param, "wlssk_restart");
}

void wifi_restart_manager_check_and_request_restart(const amxc_var_t* const data)
{
    if (g_is_nvram_write) {
        SAH_TRACEZ_NOTICE(ME, "Restart suppressed (nvram write in progress), ignoring change event");
        return;
    }

    if (!data) {
        return;
    }

    const char* path = amxc_var_constcast(cstring_t, amxc_var_get_key(data, "path", AMXC_VAR_FLAG_DEFAULT));
    const amxc_var_t* parameters = amxc_var_get_key(data, "parameters", AMXC_VAR_FLAG_DEFAULT);
    if (!parameters) {
        return;
    }

    const amxc_htable_t* params_table = amxc_var_constcast(amxc_htable_t, parameters);
    if (!params_table) {
        return;
    }

    bool need_restart = false;
    const char* triggering_param = NULL;

    amxc_htable_for_each(it, params_table) {
        const char* param_name = amxc_htable_it_get_key(it);
        if (parameter_triggers_restart(path, param_name)) {
            need_restart = true;
            triggering_param = param_name;
            break;
        }
    }

    if (need_restart) {
        wifi_restart_manager_request_restart(path, triggering_param);
    }
}
