/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard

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
#include "sysmgmt_md_private.h"


/*!\file sysmgmt_dbus.c
 * \brief sysmgmt specific D-Bus methods.
 *
 */

void dbus_in_wanConf(void *input, void **output)
{
    GVariant *parameters = (GVariant *) input;
    GVariant **result = (GVariant **) output;
    gchar *cmd = NULL;
    gchar *arg = NULL;
    BcmRet ret;

    bcmuLog_debug("Entered:");

    /* retrieve all input parameters */
    g_variant_get (parameters, "(ss)", &cmd, &arg);
    bcmuLog_debug("Got cmd=%s arg=%s", cmd, arg);

    /*
     * Call Z-Bus generic method to do the real work.
     */
    ret = zbus_in_wanConf(cmd, arg);

    *result = g_variant_new ("(u)", ret);

    g_free (cmd);
    bcmuLog_notice("exit: ret=%d", ret);
    return;
}

void dbus_in_reloadMcastCtrl(void *input, void **output)
{
    GVariant *parameters = (GVariant *)input;
    GVariant **result = (GVariant **)output;
    gchar *cmd = NULL;
    gboolean mode1, mode2;
    gchar *ifList1 = NULL, *ifList2 = NULL;
    BcmRet ret;

    bcmuLog_debug("Entered:");

    /* retrieve all input parameters */
    g_variant_get (parameters, "(sbbss)", &cmd, &mode1, &mode2, &ifList1, &ifList2);
    bcmuLog_debug("Got cmd=%s, params(%u:%u:%s:%s)", cmd, mode1, mode2, ifList1, ifList2);

    /*
     * Call Z-Bus generic method to do the real work.
     */
    ret = zbus_in_reloadMcastCtrl(cmd);

    *result = g_variant_new("(u)", ret);

    g_free(cmd);
    bcmuLog_notice("exit: ret=%d", ret);
    return;
}
