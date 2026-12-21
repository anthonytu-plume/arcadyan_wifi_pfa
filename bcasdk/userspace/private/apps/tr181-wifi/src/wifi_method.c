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
#include "wifi_main.h"
#include "wifi_method.h"
#include "keys.h"
#include "debug.h"
#include "wifi_diagnostic.h"
#include "wifi_restart_manager.h"

#include <inttypes.h>

#include <amxd/amxd_function.h>

typedef struct {
    uint64_t call_id;
    bool is_active;
} deferred_request_ctx_t;

static inline void diagnostic_context_reset(deferred_request_ctx_t* ctx)
{
    if (ctx) {
        ctx->is_active = false;
        ctx->call_id = 0;
    }
}

static void wifi_diagnostic_callback(diagnostic_status_t status, const amxc_var_t* result, void* priv)
{
    deferred_request_ctx_t* ctx = (deferred_request_ctx_t*)priv;
    amxc_var_t retval;
    const char* status_str[] = {
        [DIAGNOSTIC_STATUS_NONE] = "None",
        [DIAGNOSTIC_STATUS_REQUESTED] = "Requested",
        [DIAGNOSTIC_STATUS_CANCELED] = "Canceled",
        [DIAGNOSTIC_STATUS_COMPLETE] = "Complete",
        [DIAGNOSTIC_STATUS_ERROR] = "Error"
    };

    amxc_var_init(&retval);

    SAH_TRACEZ_NOTICE(ME, "WiFi diagnostic callback invoked with status %d", status);

    when_null_trace(ctx, exit, ERROR, "Context is NULL");
    if ((status <= DIAGNOSTIC_STATUS_NONE) || (status > DIAGNOSTIC_STATUS_ERROR)) {
        status = DIAGNOSTIC_STATUS_ERROR;
    }
    if (status == DIAGNOSTIC_STATUS_COMPLETE && result == NULL) {
        SAH_TRACEZ_ERROR(ME, "Result is NULL for complete status");
        status = DIAGNOSTIC_STATUS_ERROR;
    }

    uint64_t call_id = ctx->call_id;
    diagnostic_context_reset(ctx);

    amxc_var_set_type(&retval, AMXC_VAR_ID_HTABLE);
    if (status == DIAGNOSTIC_STATUS_COMPLETE && result != NULL) {
        amxc_var_t* result_list = amxc_var_add_key(amxc_llist_t, &retval, "Result", NULL);
        if (result_list != NULL) {
            amxc_var_copy(result_list, result);
        } else {
            SAH_TRACEZ_ERROR(ME, "Failed to add result list to retval");
            status = DIAGNOSTIC_STATUS_ERROR;
        }
    }
    amxc_var_add_key(cstring_t, &retval, "Status", status_str[status]);

    amxd_function_deferred_done(call_id, amxd_status_ok, NULL, &retval);

exit:
    amxc_var_clean(&retval);
    return;
}

static void wifi_diagnostic_cancel(uint64_t call_id, void* const priv)
{
    deferred_request_ctx_t* ctx = (deferred_request_ctx_t*)priv;
    SAH_TRACEZ_INFO(ME, "Diagnostic canceled with call_id %" PRIu64, call_id);

    wifi_diagnostic_stop();
    diagnostic_context_reset(ctx);

    return;
}

/**
 * Request a restart of the Wi-Fi subsystem.
 * This method is called when the user wants to trigger a Reset of the Wi-Fi subsystem.
 * It requests a restart via the wifi_restart_manager.
 * @return amxd_status_ok on success
 */
amxd_status_t _Reset(UNUSED amxd_object_t* object,
                     UNUSED amxd_function_t* func,
                     UNUSED amxc_var_t* args,
                     UNUSED amxc_var_t* ret)
{
    SAH_TRACEZ_INFO(ME, "WiFi Reset() method invoked, requesting wlssk restart");
    wifi_restart_manager_request_restart("WiFi.", "Reset");
    return amxd_status_ok;
}

/**
 * Perform neighboring WiFi diagnostic
 * This method is called when the user wants to perform a neighboring WiFi diagnostic. This method is
 * deferred and the result is returned via the callback.
 * @param ret - the arguments passed to the method, which is a htable including:
 *    "Status" - status of the request, which is one of the following strings:  "Canceled", "Complete", "Error"
 *    "Result" - list with all detected neighbor SSIDs on all available radios
 * @return amxd_status_ok if the method is deferred, amxd_status_error if the method fails
 */
amxd_status_t _NeighboringWiFiDiagnostic(UNUSED amxd_object_t* object,
                                         amxd_function_t* func,
                                         UNUSED amxc_var_t* args,
                                         amxc_var_t* ret)
{
    static deferred_request_ctx_t diag_ctx;

    SAH_TRACEZ_INFO(ME, "WiFi NeighboringWiFiDiagnostic() method invoked");

    if (diag_ctx.is_active) {
        SAH_TRACEZ_ERROR(ME, "Diagnostic is already in progress");
        return amxd_status_unknown_error;
    }

    diag_ctx.is_active = true;
    amxd_function_defer(func, &diag_ctx.call_id, ret,
                        wifi_diagnostic_cancel, &diag_ctx);

    if (wifi_diagnostic_start(&diag_ctx, wifi_diagnostic_callback) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to start diagnostic");
        amxd_function_deferred_remove(diag_ctx.call_id);
        diagnostic_context_reset(&diag_ctx);
        return amxd_status_unknown_error;
    }

    return amxd_status_deferred;
}

/**
 * Custom single-parameter set method for NVRAM writes.
 * Sets an internal flag, updates the parameter, and resets the flag.
 * @return amxd_status_ok on success, error status on failure
 */
amxd_status_t _nvram_set_param(UNUSED amxd_object_t* object,
                               UNUSED amxd_function_t* func,
                               amxc_var_t* args,
                               amxc_var_t* ret)
{
    const char* target_obj_path = amxc_var_constcast(cstring_t, amxc_var_get_key(args, "obj", AMXC_VAR_FLAG_DEFAULT));
    const char* param_name = amxc_var_constcast(cstring_t, amxc_var_get_key(args, "param", AMXC_VAR_FLAG_DEFAULT));
    const char* value = amxc_var_constcast(cstring_t, amxc_var_get_key(args, "value", AMXC_VAR_FLAG_DEFAULT));
    amxd_dm_t* dm = wifi_get_dm();
    amxd_object_t* target_obj = NULL;
    amxd_trans_t trans;
    amxd_status_t status = amxd_status_unknown_error;

    when_null_trace(dm, exit, ERROR, "Data model not initialized");
    when_null_trace(target_obj_path, exit, ERROR, "Object path is NULL");
    when_null_trace(param_name, exit, ERROR, "Parameter name is NULL");
    when_null_trace(value, exit, ERROR, "Value is NULL");

    target_obj = amxd_dm_findf(dm, "%s", target_obj_path);
    when_null_trace(target_obj, exit, ERROR, "Failed to find target object: %s", target_obj_path);

    /* 1. Read and dispatch any pre-existing queued signals before setting the flag.
     * Since g_is_nvram_write is still false, any pending external changes (e.g. from TR-069)
     * are dispatched now and will correctly trigger their scheduled restarts. */
    while (amxp_signal_read() == 0) {}

    /* 2. Set the process-global NVRAM write flag */
    wifi_restart_manager_set_nvram_write(true);

    /* 3. Update via a transaction, not amxd_object_set_value(): only
     * amxd_trans_apply()'s commit path emits "dm:object-changed".
     * Set amxd_tattr_change_ro so NVRAM synchronization can update read-only parameters. */
    amxd_trans_init(&trans);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, target_obj);
    amxd_trans_set_cstring_t(&trans, param_name, value);
    status = amxd_trans_apply(&trans, dm);
    amxd_trans_clean(&trans);

    /* 4. Read and dispatch only the signals generated by the update while the flag is still true */
    while (amxp_signal_read() == 0) {}

    /* 5. Reset the process-global NVRAM write flag */
    wifi_restart_manager_set_nvram_write(false);

    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to set parameter %s%s to %s: %d", target_obj_path, param_name, value, status);
        amxc_var_set(bool, ret, false);
    } else {
        SAH_TRACEZ_NOTICE(ME, "Successfully set parameter %s%s to %s via nvram_set_param", target_obj_path, param_name, value);
        amxc_var_set(bool, ret, true);
    }

    return status;

exit:
    amxc_var_set(bool, ret, false);
    return amxd_status_invalid_function_argument;
}
