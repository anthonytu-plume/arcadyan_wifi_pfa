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

#include "wifi_interfacestack.h"
#include "debug.h"
#include "keys.h"
#include <amxutils/amx_utils.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxd/amxd_dm.h>
#include <amxp/amxp.h>
#include <amxb/amxb.h>

#ifdef BUILD_NEO_BDK

#define OBJECT_DEVICE_INTERFACESTACK "Device.InterfaceStack."

/**
 * Cached bus context
 * tr181-wifi always waits for tr181-device to be ready, so the Interface object is already online.
 * Just cache this context here to avoid cache lookup and ubus lookup each time
 */
static amxb_bus_ctx_t* s_bus_context = NULL;

#ifdef BDK_15
static uint32_t next_interface_stack_index = 900001;

static inline uint32_t allocate_interface_stack_index(void)
{
    return next_interface_stack_index++;
}
#else
static inline uint32_t allocate_interface_stack_index(void)
{
    /* For BDK-2.0, There is no queue index range. Just let tr181-qos to allocate the index */
    return 0;
}
#endif

int wifi_interfacestack_add(const char* higherlayer, const char* higherlayer_alias,
    const char* lowerlayer,
    const char* lowerlayer_alias)
{
    int rc = -1;
    amxc_var_t args;
    amxc_var_t result;

    amxc_var_init(&args);
    amxc_var_init(&result);

    when_null(higherlayer, exit);
    when_null(lowerlayer, exit);
    if (s_bus_context == NULL) {
        s_bus_context = amxb_be_who_has(OBJECT_DEVICE_INTERFACESTACK);
    }
    when_null_trace(s_bus_context, exit, ERROR, "Failed to get bus context");

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &args, "HigherLayer", higherlayer);
    amxc_var_add_key(cstring_t, &args, "LowerLayer", lowerlayer);
    if (higherlayer_alias != NULL) {
        amxc_var_add_key(cstring_t, &args, "HigherAlias", higherlayer_alias);
    }
    if (lowerlayer_alias != NULL) {
        amxc_var_add_key(cstring_t, &args, "LowerAlias", lowerlayer_alias);
    }

    uint32_t index = allocate_interface_stack_index();
    rc = amxb_add(s_bus_context, OBJECT_DEVICE_INTERFACESTACK, index, NULL, &args, &result, TIMEOUT_METHOD_CALL);
    if (rc != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to add interface stack. Parameters: Index=%u,HigherLayer=[%s],LowerLayer=[%s],HigherAlias=[%s],LowerAlias=[%s]",
                index,
                higherlayer,
                lowerlayer,
                higherlayer_alias ? higherlayer_alias : "",
                lowerlayer_alias ? lowerlayer_alias : "");
    }

exit:
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    return rc;
}

/**
 * Remove the interface stack for a higherlayer and lowerlayer
 * @param higherlayer: the higherlayer
 * @param lowerlayer: the lowerlayer. If NULL, remove all interface stacks for the higherlayer.
 * @return 0 on success, -1 on failure
 */
int wifi_interfacestack_remove(const char* higherlayer, const char* lowerlayer)
{
    int rc = -1, rv;
    amxc_var_t get_result;
    amxc_string_t str_interface_stack_search;

    amxc_var_init(&get_result);
    amxc_string_init(&str_interface_stack_search, 64);

    when_null(higherlayer, exit);
    if (s_bus_context == NULL) {
        s_bus_context = amxb_be_who_has(OBJECT_DEVICE_INTERFACESTACK);
    }
    when_null_trace(s_bus_context, exit, ERROR, "Failed to get bus context");

    if (lowerlayer != NULL) {
        amxc_string_setf(&str_interface_stack_search, "%s[HigherLayer==\"%s\" && LowerLayer==\"%s\"].", OBJECT_DEVICE_INTERFACESTACK, higherlayer, lowerlayer);
    } else {
        amxc_string_setf(&str_interface_stack_search, "%s[HigherLayer==\"%s\"].", OBJECT_DEVICE_INTERFACESTACK, higherlayer);
    }
    rv = amxb_get(s_bus_context, amxc_string_get(&str_interface_stack_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    if (rv == 0) {
        amxc_var_t* interface_stacks = GETP_ARG(&get_result, "0");
        if (interface_stacks == NULL) {
            rc = 0; /* No interface stack found */
            goto exit;
        }

        amxc_var_for_each(interface_stack, interface_stacks) {
            if (interface_stack == NULL) {
                continue;
            }
            /* The interface_stack looks as below 
            {
                Alias = "cpe-InterfaceStack-900002",
                HigherAlias = "cpe-SSID-2",
                HigherLayer = "Device.WiFi.SSID.2",
                LowerAlias = "cpe-Radio-1",
                LowerLayer = "Device.WiFi.Radio.1"
            }
            */

            /* Basically there is only one interface stack for a higherlayer and lowerlayer */
            const char* alias = GET_CHAR(interface_stack, "Alias");
            if (alias == NULL) {
                /* alias is added by the amxd automatically, so it is impossible to be NULL */
                continue;
            }
            amxc_var_t del_ret;
            amxc_var_init(&del_ret);
            rv = amxb_del(s_bus_context, OBJECT_DEVICE_INTERFACESTACK, 0, alias, &del_ret, TIMEOUT_METHOD_CALL);
            if (rv != 0) {
                SAH_TRACEZ_ERROR(ME, "Failed to remove interface stack %s", alias);
                amxc_var_clean(&del_ret);
                goto exit;
            }
            amxc_var_clean(&del_ret);
        }
    } else {
        SAH_TRACEZ_WARNING(ME, "Failed to get interface stack:%s", amxc_string_get(&str_interface_stack_search, 0));
        goto exit;
    }

    rc = 0;

exit:
    amxc_var_clean(&get_result);
    amxc_string_clean(&str_interface_stack_search);
    return rc;
}

#endif // BUILD_NEO_BDK