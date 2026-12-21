/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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

#include "cms_mdm.h"
#include "cms_phl.h"
#include "cms_util.h"
#include "cms_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"
#include "sysdir_zbus.h"


/*!\file sysdir_dbus_methods.c
 * \brief sys_directory specific D-Bus methods.  These are implemented inside
 *        sys_directory because only sys_directory needs them. 
 *
 */
void dbus_in_publishEvent(void *input, void **output)
{
    GVariant *parameters = (GVariant *) input;
    GVariant **result = (GVariant **) output;
    guint32 eventType=0;
    guint64 eid=0;
    guint32 flags=0;
    gchar *compName=NULL;
    gchar *strDataIn=NULL;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered");

    /* retrieve all input params */
    g_variant_get (parameters, "(ustus)",
                   &eventType, &compName, &eid, &flags, &strDataIn);
    bcmuLog_debug("eventType=%d compName=%s eid=0x%" PRIx64 " flags=0x%x strDataIn=%s",
                   eventType, compName, eid, flags, strDataIn);

    /*
     * Call common (Z-Bus) handler method.
     */
    ret = zbus_in_publishEvent(eventType, compName, (CmsEntityId)eid, flags, strDataIn);
    *result = g_variant_new ("(u)", ret);

    g_free (compName);
    g_free (strDataIn);
    bcmuLog_debug("Exit: ret=%d", ret);
    return;
}

void dbus_in_subscribeEvent(void *input, void **output)
{
    GVariant *parameters = (GVariant *) input;
    GVariant **result = (GVariant **) output;
    guint32 eventType=0;
    guint64 eid=0;
    guint32 flags=0;
    gchar *compName=NULL;
    gchar *strDataIn=NULL;
    gchar *strDataOut=NULL;
    gchar *response=NULL;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered");

    /* retrieve all input params */
    g_variant_get (parameters, "(ustus)",
                   &eventType, &compName, &eid, &flags, &strDataIn);
    bcmuLog_debug("eventType=%d compName=%s eid=0x%" PRIx64 " flags=0x%x strDataIn=%s",
                   eventType, compName, eid, flags, strDataIn);

    /*
     * Call common (Z-Bus) handler method.
     */
    ret = zbus_in_subscribeEvent(eventType, compName, (CmsEntityId)eid, flags, strDataIn,
                                 &strDataOut);
    if (ret == BCMRET_SUCCESS)
    {
       if (strDataOut != NULL)
          response = g_strdup_printf("%s", strDataOut);
       else
          response = g_strdup_printf("%s", "");  // unsubscribe returns no data
    }
    else
    {
       response = g_strdup_printf("ERROR");  // empty string not allowed.
    }

    *result = g_variant_new ("(su)", response, ret);
    CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
    g_free (response);
    g_free (compName);
    g_free (strDataIn);
    bcmuLog_debug("Exit: ret=%d", ret);
    return;
}

void dbus_in_getEventStatus(void *input, void **output)
{
    GVariant *parameters = (GVariant *) input;
    GVariant **result = (GVariant **) output;
    guint32 eventType=0;
    guint32 flags=0;
    gchar *strDataIn=NULL;
    gchar *strDataOut=NULL;
    gchar *response=NULL;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered:");

    /* retrieve all input params */
    g_variant_get (parameters, "(uus)", &eventType, &flags, &strDataIn);
    bcmuLog_debug("eventType=%d flags=0x%x msg=%s", eventType, flags, strDataIn);

    /*
     * Call common (Z-Bus) handler method.
     */
    ret = zbus_in_getEventStatus(eventType, flags, strDataIn, &strDataOut);
    if (ret == BCMRET_SUCCESS)
    {
       response = g_strdup_printf("%s", strDataOut);
    }
    else
    {
       response = g_strdup_printf("ERROR");  // empty string not allowed.
    }

    *result = g_variant_new ("(su)", response, ret);
    bcmuLog_debug("strDataOut=%s", strDataOut);
    CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
    g_free (response);
    g_free (strDataIn);
    bcmuLog_debug("Exit: ret=%d", ret);
    return;
}

void dbus_in_queryEventStatus(void *input, void **output)
{
    GVariant *parameters = (GVariant *) input;
    GVariant **result = (GVariant **) output;
    guint32 eventType=0;
    guint32 flags=0;
    gchar *strDataIn=NULL;
    gchar *strDataOut=NULL;
    gchar *response=NULL;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered:");

    /* retrieve all input params */
    g_variant_get (parameters, "(uus)", &eventType, &flags, &strDataIn);
    bcmuLog_debug("eventType=%d flags=0x%x msg=%s", eventType, flags, strDataIn);

    /*
     * Call common (Z-Bus) handler method.
     */
    ret = zbus_in_queryEventStatus(eventType, flags, strDataIn, &strDataOut);
    if (ret == BCMRET_SUCCESS)
    {
       response = g_strdup_printf("%s", strDataOut);
    }
    else
    {
       response = g_strdup_printf("ERROR");  // empty string not allowed.
    }

    *result = g_variant_new ("(su)", response, ret);
    bcmuLog_debug("strDataOut=%s", strDataOut);
    CMSMEM_FREE_BUF_AND_NULL_PTR(strDataOut);
    g_free (response);
    g_free (strDataIn);
    bcmuLog_debug("Exit: ret=%d", ret);
    return;
}
