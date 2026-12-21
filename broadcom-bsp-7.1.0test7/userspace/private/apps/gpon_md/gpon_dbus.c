/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:gpon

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

#include <gio/gio.h>
#include <glib/gprintf.h>
#include <glib-unix.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_dbus_intf.h"
#include "gpon_md_private.h"


/*!\file gpon_dbus.c
 * \brief gpon specific D-Bus methods.
 *
 */

void bus_addCustomMethod(ZbusMethodInfo *customMethodP)
{
    snprintf(customMethodP->name, sizeof(customMethodP->name), "wanConf");
    customMethodP->handler = dbus_in_wanConf;
    customMethodP->introspection = DBUS_WANCONF_METHOD_INTROSPECTION;
}

void dbus_in_wanConf(void *input, void **output)
{
    GVariant *parameters = (GVariant *)input;
    GVariant **result = (GVariant **)output;
    gchar *cmd = NULL;
    gchar *arg = NULL;
    BcmRet ret;
 
    bcmuLog_debug("Entered:");

    /* retrieve all input parameters */
    g_variant_get(parameters, "(ss)", &cmd, &arg);

    /*
     * Call Z-Bus generic method to do the real work.
     */
    ret = zbus_in_wanConf(cmd, arg);

    *result = g_variant_new("(u)", ret);

    g_free(cmd);
    g_free(arg);
    bcmuLog_notice("exit: ret=%d", ret);
    return;
}

void bus_out_reloadMcastCtrl(const ZbusAddr *dest, const char *cmd,
                             GponMcastParams *mcastDataP)
{
    GDBusProxy *outProxy = NULL;
    GVariant *gresult = NULL;
    GError *error = NULL;

    bcmuLog_notice("Entered:");

    if (dest == NULL || cmd == NULL)
    {
        bcmuLog_error("one or more NULL input args");
        return;
    }

    outProxy = dbusIntf_getOutboundHandle(dest);
    if (outProxy == NULL)
    {
        // Possible that destination component is not there.  Don't complain
        // too loudly.
        bcmuLog_error("could not get handle to %s", dest->busName);
        return;
    }

    bcmuLog_notice("calling reloadMcastctrl method in %s (cmd=%s)", dest->compName, cmd);
    gresult = g_dbus_proxy_call_sync(outProxy,
                                     "reloadMcastCtrl",
                                     g_variant_new("(sbbss)", cmd,
                                     mcastDataP->igmpAdmission,
                                     mcastDataP->joinForceForward,
                                     mcastDataP->igmpMcastIfNames,
                                     mcastDataP->mcastBridgeIfNames),
                                     G_DBUS_CALL_FLAGS_NONE,
                                     -1,
                                     NULL,
                                     &error);
    if (error != NULL)
    {
        bcmuLog_error("g_dbus_proxy_call_sync error: %s", error->message);
        g_error_free(error);
        dbusIntf_freeOutboundHandle(outProxy);
        return;
    }

    {
        guint32 gret = 0;
        // The return value is ignored.
        g_variant_get(gresult, "(u)", &gret);
        bcmuLog_debug("dbus method returned %d", gret);
        g_variant_unref(gresult);
    }

    // Free the outbound proxy.
    dbusIntf_freeOutboundHandle(outProxy);

    bcmuLog_notice("exit.");
    return;
}
