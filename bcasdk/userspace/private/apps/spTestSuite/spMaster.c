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
#include <stdlib.h>
#include <string.h>

#include "beep_common.h"
#include "spTestSuite.h"

#define SPMASTER_NAME SP_UNIQUE_NS"spMaster"
#define COMPUTATION_RESULT "/var/ComputationDone"
#define MEMORY_CONSUME_RESULT "/var/MemoryConsume"
#define FLASH_CONSUME_RESULT "/var/FlashConsume"

#include "bdk_dbus.h"
#include "bcm_generic_hal_defs.h"
typedef enum {
    MD_NONE = 0,
    MD_OPENPLAT,
    MD_WIFI,
    MD_ERROR
} MD_TYPE;

/* global variables */
GDBusConnection *master_conn = NULL;
GMainLoop       *main_loop   = NULL;

static int isRunning;

static void spMaster_signal_handler (GDBusConnection  *connection,
        const gchar      *sender_name,
        const gchar      *object_path,
        const gchar      *interface_name,
        const gchar      *signal_name,
        GVariant         *parameters,
        gpointer         user_data);


struct signalInfo {
    char *signal;
    char *bus;
    char *interface;
    char *objPath;
};

static struct signalInfo spMaster_signal_list[] =
{
    {SIGNAL_ACS_CONFIG_CHANGED, CWMPD_BUS_NAME, CWMPD_INTERFACE, CWMPD_OBJECT_PATH},
    {SIGNAL_TR69_ACTIVE_NOTIFICATION, CWMPD_BUS_NAME, CWMPD_INTERFACE, CWMPD_OBJECT_PATH},
    {SIGNAL_WAN_CONNECTION_UP, PMD_BUS_NAME, PMD_INTERFACE, PMD_OBJECT_PATH},
    {SIGNAL_PMD_TERMINATION, PMD_BUS_NAME, PMD_INTERFACE, PMD_OBJECT_PATH},
    {SIGNAL_SPROBOT_COMPUTATION_DONE, SPROBOT_BUS_NAME, SPROBOT_INTERFACE, SPROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_MEMORY_CONSUME, SPROBOT_BUS_NAME, SPROBOT_INTERFACE, SPROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_FLASH_CONSUME, SPROBOT_BUS_NAME, SPROBOT_INTERFACE, SPROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_CURL_ERROR_LOG, SPROBOT_BUS_NAME, SPROBOT_INTERFACE, SPROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_UNAME, SPROBOT_BUS_NAME, SPROBOT_INTERFACE, SPROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_COMPUTATION_DONE, SP_SUPER_ROBOT_BUS_NAME, SP_SUPER_ROBOT_INTERFACE, SP_SUPER_ROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_MEMORY_CONSUME, SP_SUPER_ROBOT_BUS_NAME, SP_SUPER_ROBOT_INTERFACE, SP_SUPER_ROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_FLASH_CONSUME, SP_SUPER_ROBOT_BUS_NAME, SP_SUPER_ROBOT_INTERFACE, SP_SUPER_ROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_CURL_ERROR_LOG, SP_SUPER_ROBOT_BUS_NAME, SP_SUPER_ROBOT_INTERFACE, SP_SUPER_ROBOT_OBJ_PATH},
    {SIGNAL_SPROBOT_UNAME, SP_SUPER_ROBOT_BUS_NAME, SP_SUPER_ROBOT_INTERFACE, SP_SUPER_ROBOT_OBJ_PATH}
};


/* Introspection data for the service we are exporting */
static const gchar introspection_xml[] =
"<node>"
SPMASTER_INTERFACE_XML_STRING   
"    <method name='SetParameterValues'>" \
"      <arg direction='in' type='as' name='name_list'/>" \
"      <arg direction='in' type='as' name='type_list'/>" \
"      <arg direction='in' type='as' name='value_list'/>" \
"      <arg direction='out' type='s' name='response'/>" \
"      <arg direction='out' type='u' name='result'/>" \
"      <arg direction='out' type='a*' name='error_list'/>" \
"    </method>" \
"    <method name='GetParameterValues'>" \
"      <arg direction='in' type='as' name='name_list'/>" \
"      <arg direction='out' type='a*' name='name_type_value_list'/>" \
"      <arg direction='out' type='s' name='response'/>" \
"      <arg direction='out' type='u' name='result'/>" \
"    </method>" \
"    <method name='SaveParameters'>" \
"      <arg direction='in' type='s' name='componentName'/>" \
"      <arg direction='out' type='s' name='response'/>" \
"      <arg direction='out' type='u' name='result'/>" \
"    </method>" \
"    <method name='Echo'>"
"      <arg direction='in' type='s' name='message'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='Ping'>"
"      <arg direction='in' type='s' name='ip_address'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='PingDiag'>"
"      <arg direction='in' type='s' name='ip_address'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='StealMemory'>"
"      <arg direction='in' type='u' name='size'/>"   // in KB
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='StealFlash'>"
"      <arg direction='in' type='u' name='size'/>"   // in KB
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='CreateDev'>"
"      <arg direction='in' type='s' name='deviceName'/>"
"      <arg direction='in' type='s' name='mode'/>"
"      <arg direction='in' type='u' name='major'/>"
"      <arg direction='in' type='u' name='minor'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='WriteDev'>"
"      <arg direction='in' type='s' name='deviceName'/>"
"      <arg direction='in' type='s' name='content'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='ReadDev'>"
"      <arg direction='in' type='s' name='device'/>"
"      <arg direction='in' type='u' name='length'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='Crash'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='SwitchOff'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='DoMath'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='StopMath'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='StartCpuDemo'>"
"      <arg direction='in' type='u' name='duration'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='GetCpuDemoResult'>"
"      <arg direction='out' type='a(sti)' name='result'/>"
"      <arg direction='out' type='s' name='response'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='GetStealMemoryResult'>"
"      <arg direction='out' type='a(su)' name='result'/>"
"      <arg direction='out' type='s' name='response'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='StealFlashV2'>"
"      <arg direction='in' type='u' name='size'/>"   // in KB
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='GetStealFlashResult'>"
"      <arg direction='out' type='a(su)' name='result'/>"
"      <arg direction='out' type='s' name='response'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='CleanTestResult'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='FreeResources'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='DoCurl'>"
"      <arg direction='in' type='s' name='ip_address'/>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <method name='GetUname'>"
"      <arg direction='out' type='u' name='ret'/>"
"    </method>"
"    <signal name='Echo'>"
"      <arg type='s'/>"
"    </signal>"
"    <signal name='Ping'>"
"      <arg type='s'/>"
"    </signal>"
"    <signal name='PingDiag'>"
"      <arg type='s'/>"
"    </signal>"
"    <signal name='StealMemory'>"
"      <arg type='u'/>"
"    </signal>"
"    <signal name='StealFlash'>"
"      <arg type='u'/>"
"    </signal>"
"    <signal name='StealFlashV2'>"
"      <arg type='u'/>"
"    </signal>"
"    <signal name='CreateDev'>"
"      <arg type='(ssuu)'/>"
"    </signal>"
"    <signal name='WriteDev'>"
"      <arg type='(ss)'/>"
"    </signal>"
"    <signal name='ReadDev'>"
"      <arg type='(su)'/>"
"    </signal>"
"    <signal name='Crash'/>"
"    <signal name='SwitchOff'/>"
"    <signal name='DoMath'/>"
"    <signal name='StopMath'/>"
"    <signal name='FreeResources'/>"
"    <signal name='DoCurl'>"
"      <arg type='s'/>"
"    </signal>"
"    <signal name='GetUname'/>"
"  </interface>"
"</node>";

static guint registration_id = 0;
static GDBusNodeInfo   *introspection_data = NULL;

static char* supportedMethods[] =
   {"Ping", "PingDiag", "Echo", "Crash", "SwitchOff", "StealMemory",
    "StealFlash", "DoMath", "StopMath", "CreateDev", "WriteDev",
    "ReadDev", "StartCpuDemo", "GetCpuDemoResult", "StealFlashV2",
    "GetStealMemoryResult", "GetStealFlashResult", "CleanTestResult",
    "FreeResources", "DoCurl", "GetUname"};

static int startCpuDemo = 0;

static gboolean cpu_demo_timer_handler(gpointer user_data __attribute__((unused)))
{
   GError *error = NULL;
   //GTimeVal time;
   gint64 time;

   //g_printf("===> cpu_demo_timer_handler\n");
   /* send signal to do StopMath after timeout */
   g_dbus_connection_emit_signal(master_conn,
                                 NULL,
                                 SPMASTER_OBJ_PATH,
                                 SPMASTER_INTERFACE,
                                 "StopMath",
                                 NULL,
                                 &error);
   g_assert_no_error(error);

   startCpuDemo = 0;

   //g_get_current_time(&time);
   time = g_get_real_time ();
   //g_print ("Timestamp: end [%ld s, %ld us]\n", time.tv_sec, time.tv_usec);
   g_message ("Timestamp: end %" G_GINT64_FORMAT, time / G_USEC_PER_SEC);
   return FALSE;
}

static int isSupportedMethods(const char *method_name)
{
    int i;
    int size = sizeof(supportedMethods)/sizeof(char*);

    for (i = 0 ; i < size ; i++)
    {
        if (strcmp(method_name, supportedMethods[i]) == 0)
            return TRUE;
    }
    return FALSE;
}

static void doCpuDemo(guint32 duration)
{
   if (startCpuDemo == 0)
   {
      GError *error = NULL;
      //GTimeVal   time;
      gint64 time;
      
      /* send signal to do DoMath */
      g_dbus_connection_emit_signal(master_conn,
                                    NULL,
                                    SPMASTER_OBJ_PATH,
                                    SPMASTER_INTERFACE,
                                    "DoMath",
                                    NULL,
                                    &error);
      g_assert_no_error(error);

      unlink(COMPUTATION_RESULT);

      //g_get_current_time(&time);
      time = g_get_real_time ();
      //g_print ("Timestamp: start [%ld s, %ld us]\n", time.tv_sec, time.tv_usec);
      g_message ("Timestamp: start %" G_GINT64_FORMAT, time / G_USEC_PER_SEC);

      startCpuDemo = 1;

      /* add timer */
      g_timeout_add_seconds_full(G_PRIORITY_HIGH,
                                 duration,
                                 (GSourceFunc)cpu_demo_timer_handler,
                                 NULL,
                                 NULL);
   }
   else {
      fprintf(stderr, "StartCpuDemo is on-going!\n");
   }
}


static GVariant *generateVariantForSet
    (GDBusProxy *proxy,
     const GVariantBuilder *a_name_type_value,
     GVariantBuilder *a_msg_error)
{
    guint32 flags = 0; 
    gchar *response = NULL;
    GError *error = NULL;
    GVariant *variant = NULL;

    /* call setParameterValues method synchronously */
    variant = g_dbus_proxy_call_sync (proxy,
                                      "setParameterValues",
                                      g_variant_new("(a*u)", a_name_type_value, flags),
                                      G_DBUS_CALL_FLAGS_NONE,
                                      -1,
                                      NULL,
                                      &error);

    if (error != NULL)
    {
        g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
        response = g_strdup_printf ("g_dbus_proxy_call_sync error: %s\n", error->message);
        g_variant_builder_add(a_msg_error, "(su)", response, BCMRET_INTERNAL_ERROR);
        variant = g_variant_new ("(sua*)", response, BCMRET_INTERNAL_ERROR, a_msg_error);
    }
    else
    {
        const gchar *msg = NULL, *fullpath = NULL;
        guint32 resultCode = 0, errorCode = 0;
        guint32 count = 0;
        GVariantIter *iter = NULL;

        g_variant_get(variant, "(a*&su)", &iter, &msg, &resultCode);

        g_variant_unref(variant);

        count = g_variant_iter_n_children(iter);

        if (count > 0)
        {
            while (g_variant_iter_loop(iter, "(&su)",
                                       &fullpath, &errorCode))
            {
                g_variant_builder_add
                    (a_msg_error,"(su)", fullpath, errorCode);
            }

            response = g_strdup (msg);
        }
        else
        {
            g_variant_builder_add
                (a_msg_error,"(su)", "Success", BCMRET_SUCCESS);

            response = g_strdup ("Success");
        }

        g_variant_iter_free (iter);

        variant = g_variant_new ("(sua*)", response, resultCode, a_msg_error);
    }

    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }

    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }

    return variant;
}

static GVariant *generateVariantForGet
    (GDBusProxy *proxy,
     const GVariantBuilder *names,
     GVariantBuilder *a_name_type_value)
{
    guint32 flags = 0; 
    gboolean nextLevel = 0;
    gchar *response = NULL;
    GError *error = NULL;
    GVariant *variant = NULL;

    /* call getParameterValues method synchronously */
    variant = g_dbus_proxy_call_sync (proxy,
                                      "getParameterValues",
                                      g_variant_new ("(asbu)", names, nextLevel, flags),
                                      G_DBUS_CALL_FLAGS_NONE,
                                      G_MAXINT,
                                      NULL,
                                      &error);

    if (error != NULL)
    {
        g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
        g_variant_builder_add (a_name_type_value, "(sss)", "", "", ""); 
        response = g_strdup_printf ("g_dbus_proxy_call_sync error: %s\n", error->message);
        variant = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INTERNAL_ERROR);
    }
    else
    {
        const gchar *fullpath = NULL, *type = NULL;
        const gchar *value = NULL, *profile = NULL;
        const gboolean writable = 0, isPassword = 0;
        const gchar *msg = NULL;
        guint32 ret = 0, count = 0;
        GVariantIter *iter = NULL;

        g_variant_get(variant, "(a*&su)", &iter, &msg, &ret);

        g_variant_unref(variant);

        count = g_variant_iter_n_children(iter);

        if (count > 0)
        {
            while (g_variant_iter_loop(iter, "(&s&s&s&sbb)",
                      &fullpath, &type, &value, &profile,
                      &writable,&isPassword))
            {
                g_variant_builder_add
                   (a_name_type_value,"(sss)", fullpath, type, value);
            }
        }
        else
        {
            g_variant_builder_add
               (a_name_type_value,"(sss)", "", "", "");
        }

        g_variant_iter_free (iter);

        if (msg != NULL && ret != BCMRET_SUCCESS)
            response = g_strdup (msg);
        else
            response = g_strdup ("");

        variant = g_variant_new ("(a*su)", a_name_type_value, response, ret);
    }

    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }

    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }

    return variant;
}

static GVariant *generateVariantForSave
    (GDBusProxy *proxy)
{
    gchar *response = NULL;
    GError *error = NULL;
    GVariant *variant = NULL;

    /* call mdmOp method synchronously */
    variant = g_dbus_proxy_call_sync (proxy,
                                      "mdmOp",
                                      g_variant_new ("(ss)", BCM_DATABASEOP_SAVECONFIG, ""),
                                      G_DBUS_CALL_FLAGS_NONE,
                                      -1,
                                      NULL,
                                      &error);

    if (error != NULL)
    {
        g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
        response = g_strdup_printf ("g_dbus_proxy_call_sync error: %s\n", error->message);
        variant = g_variant_new ("(su)", response, BCMRET_INTERNAL_ERROR);
    }

    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }

    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }

    return variant;
}


static void
doSetParameterValues(GDBusConnection       *connection,
                     const gchar           *sender,
                     GVariant              *parameters,
                     GDBusMethodInvocation *invocation)
{
    GError *error = NULL;
    GDBusProxy *proxy = NULL;
    GVariant *result = NULL;

    guint32 i = 0; 
    guint32 countName = 0, countType = 0, countValue = 0;
    const gchar *strName = NULL, *strType=NULL, *strValue=NULL;
    gchar *response = NULL;
    GVariantIter *iterName = NULL, *iterType = NULL, *iterValue = NULL;
    GVariantBuilder *a_name_type_value = NULL;
    GVariantBuilder *a_msg_error = NULL;

    printf("==> %s call setParameterValues\n", sender);

    /* retrieve array of parameters */
    g_variant_get (parameters, "(asasas)",
                   &iterName, &iterType, &iterValue);

    /* initialize variant builders */
    a_name_type_value = g_variant_builder_new (G_VARIANT_TYPE ("a*"));
    a_msg_error = g_variant_builder_new (G_VARIANT_TYPE ("a*"));

    /* get number of parameter names  */
    countName = g_variant_iter_n_children(iterName);
    countType = g_variant_iter_n_children(iterType);
    countValue = g_variant_iter_n_children(iterValue);

    /* return error when setParameterValues is called with wrong parameters  */
    if (countName == 0 || countName != countType || countName != countValue)
    {
        g_printf ("SetParameterValues is called with wrong parameters.\n");
        response = g_strdup_printf ("SetParameterValues is called with wrong parameters.");    
        g_variant_builder_add(a_msg_error, "(su)", "Invalid Arguments", BCMRET_INVALID_ARGUMENTS);
        result = g_variant_new ("(sua*)", response, BCMRET_INVALID_ARGUMENTS, a_msg_error);
        goto out;
    }

    MD_TYPE md_type = MD_NONE;

    /* convert iter to buildder a_name_type_value */
    i = 0;
    while (i < countName &&
           g_variant_iter_loop (iterName, "(&s)", &strName) &&
           g_variant_iter_loop (iterType, "(&s)", &strType) &&
           g_variant_iter_loop (iterValue, "(&s)", &strValue))
    {
        g_variant_builder_add(a_name_type_value, "(sss)", strName, strType, strValue);
        if (strstr(strName, "SoftwareModules") != NULL)
	    {
            if (md_type == MD_NONE || md_type == MD_OPENPLAT)
                md_type = MD_OPENPLAT;
            else
                md_type = MD_ERROR;
        }
        else if (strstr(strName, "WiFi") != NULL)
	    {
            if (md_type == MD_NONE || md_type == MD_WIFI)
                md_type = MD_WIFI;
            else
                md_type = MD_ERROR;
        }
        i++;
    }
    g_variant_iter_free (iterName);
    g_variant_iter_free (iterType);
    g_variant_iter_free (iterValue);

    switch (md_type)
    {
        case MD_OPENPLAT:
        {
            /* get synchronous proxy to openplat_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           OPENPLAT_MD_BUS_NAME,
                                           OPENPLAT_MD_OBJECT_PATH,
                                           OPENPLAT_MD_STRPROTO_INTERFACE,
                                           NULL,
                                           &error);
            if (error != NULL)
            {
                g_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                response = g_strdup_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                g_variant_builder_add(a_msg_error, "(su)", response, BCMRET_INTERNAL_ERROR);
                result = g_variant_new ("(sua*)", response, BCMRET_INTERNAL_ERROR, a_msg_error);
            }
            else
            {
                result = generateVariantForSet(proxy,
                                               a_name_type_value,
                                               a_msg_error);
            }
            
            break;
        }
        case MD_WIFI:
        {
            /* get synchronous proxy to wifi_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           WIFI_MD_BUS_NAME,
                                           WIFI_MD_OBJECT_PATH,
                                           WIFI_MD_INTERFACE_NAME,
                                           NULL,
                                           &error);
            if (error != NULL)
            {
                g_printf ("Get synchronous proxy to %s failed. Error: %s\n", WIFI_MD_BUS_NAME, error->message);
                response = g_strdup_printf ("Get synchronous proxy to %s failed. Error: %s\n", WIFI_MD_BUS_NAME, error->message);
                g_variant_builder_add(a_msg_error, "(su)", response, BCMRET_INTERNAL_ERROR);
                result = g_variant_new ("(sua*)", response, BCMRET_INTERNAL_ERROR, a_msg_error);
            }
            else
            {
                result = generateVariantForSet(proxy,
                                               a_name_type_value,
                                               a_msg_error);
            }

            break;
        }
        case MD_ERROR:
        {
            g_printf ("Attempt to do SetParameterValues on multiple components at the same time.\n");
            response = g_strdup_printf ("Attempt to do SetParameterValues on multiple components at the same time.");
            g_variant_builder_add(a_msg_error, "(su)", response, BCMRET_INVALID_ARGUMENTS);
            result = g_variant_new ("(sua*)", response, BCMRET_INVALID_ARGUMENTS, a_msg_error);
            break;
        }
        case MD_NONE:
        default:
        {
            g_printf ("Attempt to do SetParameterValues on unsupported component. Only openplat_md and wifi_md are supported.\n");
            response = g_strdup_printf ("Attempt to do SetParameterValues on unsupported component. Only openplat_md and wifi_md are supported.");
            g_variant_builder_add(a_msg_error, "(su)", response, BCMRET_INVALID_ARGUMENTS);
            result = g_variant_new ("(sua*)", response, BCMRET_INVALID_ARGUMENTS, a_msg_error);
            break;
        }
    }

out:

    /* send response with data */
    g_dbus_method_invocation_return_value (invocation, result);
    g_variant_unref (result);

    /* free builder */
    if (a_name_type_value != NULL)
    {
        g_variant_builder_unref (a_name_type_value);
        a_name_type_value = NULL;
    }
    /* free builder */
    if (a_msg_error != NULL)
    {
        g_variant_builder_unref (a_msg_error);
        a_msg_error = NULL;
    }
    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }
    /* free object */
    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }
    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }
}

static void
doGetParameterValues(GDBusConnection       *connection,
                     const gchar           *sender,
                     GVariant              *parameters,
                     GDBusMethodInvocation *invocation)
{
    GError *error = NULL;
    GDBusProxy *proxy = NULL;
    GVariant *result = NULL;

    guint32 i = 0, count = 0;
    const gchar *strName = NULL;
    gchar *response = NULL;
    GVariantIter *iter = NULL;
    GVariantBuilder *names = NULL;
    GVariantBuilder *a_name_type_value = NULL;

    printf("==> %s call GetParameterValues\n", sender);

    /* retrieve array of parameter names  */
    g_variant_get (parameters, "(as)", &iter);

    /* get number of parameter names  */
    count = g_variant_iter_n_children(iter);

    /* initialize variant builders */
    a_name_type_value = g_variant_builder_new (G_VARIANT_TYPE ("a*"));

    /* return error when GetParameterValues is called with 0 parameters  */
    if (count == 0)
    {
        g_printf ("GetParameterValues is called with 0 parameters.\n");
        g_variant_builder_add (a_name_type_value, "(sss)", "", "", "");
        response = g_strdup_printf ("GetParameterValues is called with 0 parameters.");
        result = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INVALID_ARGUMENTS);
        goto out;
    }

    /* initialize variant names */
    names = g_variant_builder_new (G_VARIANT_TYPE ("as"));

    MD_TYPE md_type = MD_NONE;

    /* convert iter of names to builder of names */
    i = 0;
    while (i < count &&
           g_variant_iter_loop (iter, "&s", &strName))
    {
        g_variant_builder_add(names, "s", strName);
        if (strstr(strName, "SoftwareModules") != NULL)
	    {
            if (md_type == MD_NONE || md_type == MD_OPENPLAT)
                md_type = MD_OPENPLAT;
            else
                md_type = MD_ERROR;
        }
        else if (strstr(strName, "WiFi") != NULL)
	    {
            if (md_type == MD_NONE || md_type == MD_WIFI)
                md_type = MD_WIFI;
            else
                md_type = MD_ERROR;
        }
        i++;
    }
    g_variant_iter_free (iter);

    switch (md_type)
    {
        case MD_OPENPLAT:
        {
            /* get synchronous proxy to openplat_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           OPENPLAT_MD_BUS_NAME,
                                           OPENPLAT_MD_OBJECT_PATH,
                                           OPENPLAT_MD_STRPROTO_INTERFACE,
                                           NULL,
                                           &error);
            if (error != NULL)
            {
                g_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                response = g_strdup_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                g_variant_builder_add (a_name_type_value, "(sss)", "", "", ""); 
                result = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INTERNAL_ERROR);
            }
            else
            {
                result = generateVariantForGet(proxy, names, a_name_type_value);
            }

            break;
        }
        case MD_WIFI:
        {
            /* get synchronous proxy to wifi_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           WIFI_MD_BUS_NAME,
                                           WIFI_MD_OBJECT_PATH,
                                           WIFI_MD_INTERFACE_NAME,
                                           NULL,
                                           &error);
            if (error != NULL)
            {
                g_printf ("Get synchronous proxy to %s failed. Error: %s\n", WIFI_MD_BUS_NAME, error->message);
                response = g_strdup_printf ("Get synchronous proxy to %s failed. Error: %s\n", WIFI_MD_BUS_NAME, error->message);
                g_variant_builder_add (a_name_type_value, "(sss)", "", "", ""); 
                result = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INTERNAL_ERROR);
            }
            else
            {
                result = generateVariantForGet(proxy, names, a_name_type_value);
            }

            break;
        }
        case MD_ERROR:
        {
            g_printf ("Attempt to do GetParameterValues on multiple components at the same time.\n");
            response = g_strdup_printf ("Attempt to do GetParameterValues on multiple components at the same time.");
            g_variant_builder_add (a_name_type_value, "(sss)", "", "", ""); 
            result = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INVALID_ARGUMENTS);
            break;
        }
        case MD_NONE:
        default:
        {
            g_printf ("Attempt to do GetParameterValues on unsupported component. Only openplat_md and wifi_md are supported.\n");
            response = g_strdup_printf ("Attempt to do GetParameterValues on unsupported component. Only openplat_md and wifi_md are supported.");
            g_variant_builder_add (a_name_type_value, "(sss)", "", "", ""); 
            result = g_variant_new ("(a*su)", a_name_type_value, response, BCMRET_INVALID_ARGUMENTS);
            break;
        }
    }

out:

    /* send response with data */
    g_dbus_method_invocation_return_value (invocation, result);
    g_variant_unref (result);

    /* free builder */
    if (a_name_type_value != NULL)
    {
        g_variant_builder_unref (a_name_type_value);
        a_name_type_value = NULL;
    }
    /* free builder */
    if (names != NULL)
    {
        g_variant_builder_unref (names);
        names = NULL;
    }
    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }
    /* free object */
    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }
    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }
}

static void
doSaveParameters(GDBusConnection       *connection,
                 const gchar           *sender,
                 GVariant              *parameters,
                 GDBusMethodInvocation *invocation)
{
    GError *error = NULL;
    GDBusProxy *proxy = NULL;
    GVariant *result = NULL;
    gchar *response = NULL;
    const gchar *strName = NULL;

    printf("==> %s call SaveParameters\n", sender);

    /* retrieve management daemon (MD) names  */
    g_variant_get (parameters, "(&s)", &strName);

    MD_TYPE md_type = MD_NONE;

    if (strstr(strName, "openplat_md") != NULL)
    {
        md_type = MD_OPENPLAT;
    }
    else if (strstr(strName, "wifi_md") != NULL)
	{
        md_type = MD_WIFI;
    }

    switch (md_type)
    {
        case MD_OPENPLAT:
        {
            /* get synchronous proxy to openplat_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           OPENPLAT_MD_BUS_NAME,
                                           OPENPLAT_MD_OBJECT_PATH,
                                           OPENPLAT_MD_STRPROTO_INTERFACE,
                                           NULL,
                                           &error);
            if (error != NULL)
            {
                g_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                response = g_strdup_printf ("Get synchronous proxy to %s failed. Error: %s\n", OPENPLAT_MD_BUS_NAME, error->message);
                result = g_variant_new ("(su)", response, BCMRET_INTERNAL_ERROR);
            }
            else
            {
                result = generateVariantForSave(proxy);
            }

            break;
        }
        case MD_WIFI:
        {
            /* get synchronous proxy to wifi_md */
            proxy = g_dbus_proxy_new_sync (connection,
                                           G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                           NULL,
                                           WIFI_MD_BUS_NAME,
                                           WIFI_MD_OBJECT_PATH,
                                           WIFI_MD_INTERFACE_NAME,
                                           NULL,
                                           &error);
            g_assert_no_error (error);

            result = generateVariantForSave(proxy);

            break;
        }
        case MD_ERROR:
        case MD_NONE:
        default:
        {
            g_printf ("SaveParameters error: unsupported component %s.\n", strName);
            response = g_strdup_printf ("SaveParameters error: unsupported component %s.\n", strName);
            result = g_variant_new ("(su)", response, BCMRET_INVALID_ARGUMENTS);
            break;
        }
    }

    goto out;

out:

    /* send response with data */
    g_dbus_method_invocation_return_value (invocation, result);
    g_variant_unref (result);

    /* free string */
    if (response != NULL)
    {
        g_free (response);
        response = NULL;
    }
    /* free object */
    if (proxy != NULL)
    {
        g_object_unref (proxy);
        proxy = NULL;
    }
    /* free error */
    if (error != NULL)
    {
        g_error_free (error);
        error = NULL;
    }
}

static void
process_method_call (GDBusConnection       *connection,
        const gchar           *sender,
        const gchar           *object_path __attribute__((unused)),
        const gchar           *interface_name __attribute__((unused)),
        const gchar           *method_name,
        GVariant              *parameters,
        GDBusMethodInvocation *invocation,
        gpointer               user_data __attribute__((unused)))
{
    GError *error = NULL;
    GDBusProxy *proxy = NULL;
    GVariant *result = NULL;

    printf("==> %s call %s\n", sender, method_name);
    if (isSupportedMethods(method_name))
    {
        if (strcmp(method_name, "StartCpuDemo") == 0)
        {
           guint32 duration;

           g_variant_get (parameters, "(u)", &duration);
           doCpuDemo(duration);
        }
        else if (strcmp(method_name, "GetCpuDemoResult") == 0)
        {
           unsigned long long computations = 0;
           gchar *sender_bus_name = NULL;
           GVariantBuilder *builder = NULL;
           gchar *response = NULL;
           guint32 ret = 0;
           int add = 0;

           builder = g_variant_builder_new (G_VARIANT_TYPE ("a(sti)"));
           {
              /* get synchronous proxy to spRobot*/
              proxy = g_dbus_proxy_new_sync (connection,
                                   G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                   NULL,                      /* GDBusInterfaceInfo */
                                   SPROBOT_BUS_NAME,            /* name */
                                   SPROBOT_OBJ_PATH,         /* object path */
                                   SPROBOT_INTERFACE,           /* interface */
                                   NULL,                      /* GCancellable */
                                   &error);
              g_assert_no_error (error);

              /* call GetComputationCount method synchronously */
              result = g_dbus_proxy_call_sync (proxy,
                                               "GetComputationCount",
                                               NULL,
                                               G_DBUS_CALL_FLAGS_NONE,
                                               -1,
                                               NULL,
                                               &error);
          
              if (error != NULL)
              {
                  g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
              }
              else
              {
                  /* display result information */
                  g_variant_get (result, "(st)", &sender_bus_name, &computations);
                  //g_print ("[===>]sender = %s, computationDone = %llu\n", sender_bus_name, computations);
                  g_variant_builder_add (builder, "(sti)", sender_bus_name, computations, 1);
                  add++;
              }

              if (result != NULL)
              {
                  g_variant_unref (result);
                  result = NULL;
              }
              if (proxy != NULL)
              {
                  g_object_unref (proxy);
                  proxy = NULL;
              }
              if (error != NULL)
              {
                  g_error_free (error);
                  error = NULL;
              }

              sender_bus_name = NULL;
              computations = 0;

              /* get synchronous proxy to spSuperRobot */
              proxy = g_dbus_proxy_new_sync (connection,
                                   G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                   NULL,                      /* GDBusInterfaceInfo */
                                   SP_SUPER_ROBOT_BUS_NAME,            /* name */
                                   SP_SUPER_ROBOT_OBJ_PATH,         /* object path */
                                   SP_SUPER_ROBOT_INTERFACE,           /* interface */
                                   NULL,                      /* GCancellable */
                                   &error);
              g_assert_no_error (error);

              /* call GetComputationCount method synchronously */
              result = g_dbus_proxy_call_sync (proxy,
                                               "GetComputationCount",
                                               NULL,
                                               G_DBUS_CALL_FLAGS_NONE,
                                               -1,
                                               NULL,
                                               &error);
          
              if (error != NULL)
              {
                  g_print ("g_dbus_proxy_call_sync error: %s\n", error->message);
              }
              else
              {
                  /* get result information */
                  g_variant_get (result, "(st)", &sender_bus_name, &computations);
                  //g_print ("[===>]sender = %s, computationDone = %llu\n", sender_bus_name, computations);
                  g_variant_builder_add (builder, "(sti)", sender_bus_name, computations, 1);
                  add++;
              }
           }
           
           if(add > 0)
           {
               response = g_strdup_printf ("Get results successfully");
               ret = 0;
           }
           else
           {
               printf("Error Reading CpuDemo Result\n");
               g_variant_builder_add (builder, "(sti)", "", computations, 0);
               response = g_strdup_printf ("No results returned");
               ret = 1;
           }
           g_dbus_method_invocation_return_value (invocation, g_variant_new ("(a(sti)su)", builder, response, ret));

           g_free (response);
           g_variant_builder_unref (builder);
           return;
        }
        else if (strcmp(method_name, "StealMemory") == 0)
        {
           /* clena up result before next action */
           unlink(MEMORY_CONSUME_RESULT);
        }
        else if (strcmp(method_name, "StealFlashV2") == 0)
        {
           /* clena up result before next action */
           unlink(FLASH_CONSUME_RESULT);
        }
        else if (strcmp(method_name, "GetStealMemoryResult") == 0)
        {
           FILE * fp = NULL;
           unsigned long totalConsumedMem = 0;
           char sender_bus_name[128]="\0";
           GVariantBuilder *builder = NULL;
           gchar *response = NULL;
           guint32 ret = 0;
           int add = 0;

           builder = g_variant_builder_new (G_VARIANT_TYPE ("a(su)"));

           fp = fopen (MEMORY_CONSUME_RESULT, "r");
           if (fp != NULL)
           {
               while(fscanf(fp, "%127s %lu", sender_bus_name, &totalConsumedMem) == 2)
               {
                  //g_print ("[===>]sender = %s, computationDone = %llu\n", sender_bus_name, computations);
                  g_variant_builder_add (builder, "(su)", sender_bus_name, totalConsumedMem);
                  add++;
               }
               fclose(fp);
           }
           
           if(add > 0)
           {
               response = g_strdup_printf ("Get results successfully");
               ret = 0;
           }
           else
           {
               //printf("Error Reading StealMemory Result\n");
               g_variant_builder_add (builder, "(su)", "", totalConsumedMem);
               response = g_strdup_printf ("No results returned");
               ret = 1;
           }
           g_dbus_method_invocation_return_value (invocation, g_variant_new ("(a(su)su)", builder, response, ret));

           g_free (response);
           g_variant_builder_unref (builder);
           return;
        }
        else if (strcmp(method_name, "GetStealFlashResult") == 0)
        {
           FILE * fp = NULL;
           char sender_bus_name[128]="\0";
           GVariantBuilder *builder = NULL;
           gchar *response = NULL;
           guint32 ret = 0;
           unsigned long rc = 0;
           int add = 0;

           builder = g_variant_builder_new (G_VARIANT_TYPE ("a(su)"));

           fp = fopen (FLASH_CONSUME_RESULT, "r");
           if (fp != NULL)
           {
               while(fscanf(fp, "%127s %lu", sender_bus_name, &rc) == 2)
               {
                  //g_print ("[===>]sender = %s, computationDone = %llu\n", sender_bus_name, computations);
                  g_variant_builder_add (builder, "(su)", sender_bus_name, rc);
                  add++;
               }
               fclose(fp);
           }
           
           if(add > 0)
           {
               response = g_strdup_printf ("Get results successfully");
               ret = 0;
           }
           else
           {
               //printf("Error Reading StealFlash Result\n");
               g_variant_builder_add (builder, "(su)", "", rc);
               response = g_strdup_printf ("No results returned");
               ret = 1;
           }
           g_dbus_method_invocation_return_value (invocation, g_variant_new ("(a(su)su)", builder, response, ret));

           g_free (response);
           g_variant_builder_unref (builder);
           return;
        }
        else if (strcmp(method_name, "CleanTestResult") == 0)
        {
           unlink(COMPUTATION_RESULT);
           unlink(MEMORY_CONSUME_RESULT);
           unlink(FLASH_CONSUME_RESULT);
        }

        {
           g_dbus_connection_emit_signal(master_conn,
                   NULL,
                   SPMASTER_OBJ_PATH,
                   SPMASTER_INTERFACE,
                   method_name,
                   parameters,
                   &error);
           g_assert_no_error(error);
        }
        
        /*All spMater methods have one output parameter, return 0 to show method call success.
         * Later if other method added with exception, handle it seperately
         */
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(u)", 0));
    }
    else if (strcmp(method_name, "SetParameterValues") == 0)
    {
        doSetParameterValues(connection, sender, parameters, invocation);
    }
    else if (strcmp(method_name, "GetParameterValues") == 0)
    {
        doGetParameterValues(connection, sender, parameters, invocation);
    }
    else if (strcmp(method_name, "SaveParameters") == 0)
    {
        doSaveParameters(connection, sender, parameters, invocation);
    }

    if (result != NULL)
        g_variant_unref (result);
    if (proxy != NULL)
        g_object_unref (proxy);
    if (error != NULL)
        g_error_free (error);
}

static const GDBusInterfaceVTable interface_vtable =
{
    process_method_call, NULL, NULL, { NULL}
};


static void on_bus_acquired (GDBusConnection *connection,
        const gchar     *name  __attribute__((unused)),
        gpointer         user_data  __attribute__((unused)))
{
    unsigned int i;
    /* Save connection */
    master_conn = connection;

    registration_id = g_dbus_connection_register_object(connection,
            SPMASTER_OBJ_PATH,
            introspection_data->interfaces[0],
            &interface_vtable,
            NULL,  /* user_data */
            NULL,  /* user_data_free_func */
            NULL); /* GError** */
    g_assert (registration_id > 0);

    /* subscribe interested signals in spMaster_signal_list */
    for (i = 0 ; i < sizeof(spMaster_signal_list)/sizeof(struct signalInfo) ; i ++)
    {
        g_dbus_connection_signal_subscribe (master_conn,
                spMaster_signal_list[i].bus,
                spMaster_signal_list[i].interface,
                spMaster_signal_list[i].signal,
                spMaster_signal_list[i].objPath,
                NULL,
                G_DBUS_SIGNAL_FLAGS_NONE,
                spMaster_signal_handler,
                NULL,
                NULL);
    }
}


static void on_name_acquired (GDBusConnection *connection  __attribute__((unused)),
        const gchar     *name __attribute__((unused)),
        gpointer         user_data  __attribute__((unused)))
{
//    g_print ("\nAcquired the name %s\n\n", name);
}


static void on_name_lost (GDBusConnection *connection __attribute__((unused)),
        const gchar     *name,
        gpointer         user_data  __attribute__((unused)))
{
    g_print ("\nLost the name %s\n\n", name);
    exit(1);
}


/** spMaster_signal_handler (signal).
 *  when receive subscribed signals, try not to do many things.
 */
static void spMaster_signal_handler (GDBusConnection  *connection __attribute__((unused)),
        const gchar      *sender_name,
        const gchar      *object_path __attribute__((unused)),
        const gchar      *interface_name __attribute__((unused)),
        const gchar      *signal_name,
        GVariant         *parameters,
        gpointer         user_data __attribute__((unused)))
{
    //    g_print("========>spMaster received signal %s from sender %s\n", signal_name, sender_name);

    if (strcmp(signal_name, SIGNAL_WAN_CONNECTION_UP) == 0)
    {
       g_print("========>spMaster received signal %s from sender %s\n", signal_name, sender_name);
    }
    else if (strcmp(signal_name, SIGNAL_PMD_TERMINATION) == 0)
    {
        g_print ("spMaster terminating....\n");           
        isRunning = 0;
    }
    else if (strcmp(signal_name, SIGNAL_SPROBOT_COMPUTATION_DONE) == 0)
    {
        unsigned long long computations;
        gchar *sender_bus_name;
        FILE * fp;

        //g_print("========>spMaster received signal %s from sender %s\n", signal_name, sender_name);
        g_variant_get (parameters, "(st)", &sender_bus_name, &computations);
        g_print("========>spMaster received computationDone Signal with count=%llu from %s\n", computations, sender_bus_name);

        fp = fopen (COMPUTATION_RESULT, "a+");

        if (fp != NULL)
        {
            fprintf(fp, "%s %llu\n", sender_bus_name, computations);
            fclose(fp);
        }
    }
    else if (strcmp(signal_name, SIGNAL_SPROBOT_MEMORY_CONSUME) == 0)
    {
        unsigned long totalConsumedMem = 0;
        gchar *sender_bus_name;
        FILE * fp;

        g_print("========>spMaster received signal %s from sender %s\n", signal_name, sender_name);
        g_variant_get (parameters, "(su)", &sender_bus_name, &totalConsumedMem);
        g_print ("===> sender = %s, totalConsumeMemSize = %lu\n", sender_bus_name, totalConsumedMem);

        fp = fopen (MEMORY_CONSUME_RESULT, "a+");

        if (fp != NULL)
        {
            fprintf(fp, "%s %lu\n", sender_bus_name, totalConsumedMem);
            fclose(fp);
        }
    }
    else if (strcmp(signal_name, SIGNAL_SPROBOT_FLASH_CONSUME) == 0)
    {
        gchar *sender_bus_name;
        unsigned long rc = 0;
        FILE * fp;

        g_print("========>spMaster received signal %s from sender %s\n", signal_name, sender_name);
        g_variant_get (parameters, "(su)", &sender_bus_name, &rc);
        g_print ("===> sender = %s, rc = %lu\n", sender_bus_name, rc);

        fp = fopen (FLASH_CONSUME_RESULT, "a+");

        if (fp != NULL)
        {
            fprintf(fp, "%s %lu\n", sender_bus_name, rc);
            fclose(fp);
        }
    }
    else if (strcmp(signal_name, SIGNAL_SPROBOT_CURL_ERROR_LOG) == 0)
    {
        gchar *sender_bus_name, *errlog;

        g_print("========>spMaster received signal %s from sender %s\n",
                signal_name, sender_name);
        g_variant_get (parameters, "(ss)", &sender_bus_name, &errlog);
        g_print ("===> sender = %s, errlog = %s\n", sender_bus_name, errlog);
    }
    else if (strcmp(signal_name, SIGNAL_SPROBOT_UNAME) == 0)
    {
        gchar *sender_bus_name, *uname;

        g_print("========>spMaster received signal %s from sender %s\n",
                signal_name, sender_name);
        g_variant_get (parameters, "(ss)", &sender_bus_name, &uname);
        g_print ("===> sender = %s, uname = %s\n", sender_bus_name, uname);
    }
}


// check isRunning 
static gboolean spMaster_loop(gpointer user_data __attribute__((unused)))
{
    if (!isRunning)
    {
        /* quit the main loop */
        g_main_loop_quit (main_loop);
    }
    return isRunning;
}

static gboolean sigterm_handler(gpointer user_data __attribute__((unused)))
{
    g_print ("spMaster received SIGTERM. Terminating....\n");           
    isRunning = 0;

    return TRUE;
}


/** spMaster_stack (main thread).
 *  main_loop will call spMaster_loop
 */
static int spMaster_stack(void)
{
    GSource *master_source = NULL;
    GSource *sigterm_source = NULL;
    guint   owner_id = 0;

    /* Parse introspection_xml and returns
     * a GDBusNodeInfo that can be used to
     * lookup interface information.
     * Note that this routine is using a
     * GMarkup-based parser that only accepts
     * a subset of valid XML documents */
    introspection_data = g_dbus_node_info_new_for_xml (introspection_xml, NULL);

    g_assert(introspection_data != NULL);

    /* Acquire "com.broadcom.spMaster" on the G_BUS_TYPE_SYSTEM,
     * and calls on_name_acquired and on_name_lost when
     * the name is acquired respectively lost.
     * Callbacks will be invoked in the thread-default main
     * context of the thread you are calling this function from */
    owner_id = g_bus_own_name (G_BUS_TYPE_SYSTEM,
            SPMASTER_NAME,
            G_BUS_NAME_OWNER_FLAGS_NONE,
            on_bus_acquired,
            on_name_acquired,
            on_name_lost,
            NULL,
            NULL);

    master_source = g_idle_source_new();
    g_source_set_name (master_source, "main loop");
    g_source_set_callback(master_source, (GSourceFunc)spMaster_loop,
            NULL, NULL);

    /* Attach robot source to the default context */
    g_source_attach (master_source, NULL);

    /* Unref the robot source */
    g_source_unref (master_source);

    /* Create a new GMainLoop structure */
    main_loop = g_main_loop_new (NULL, FALSE);

    /* Create sigterm source and configure its properties */
    sigterm_source = g_unix_signal_source_new (SIGTERM);
    g_source_set_name (sigterm_source, "SIGTERM handling");
    g_source_set_callback (sigterm_source, (GSourceFunc)sigterm_handler, NULL, NULL);
    g_source_set_priority (sigterm_source, G_PRIORITY_HIGH);

    /* Attach sigterm source to the default context */
    g_source_attach (sigterm_source, NULL);

    /* Unref the sigterm source */
    g_source_unref (sigterm_source);

    /* Runs a main loop */
    g_main_loop_run (main_loop);

    /* Decrease the reference count on a GMainLoop
     * object by one. If the result is zero,
     * free the loop and free all associated memory */
    g_main_loop_unref (main_loop);

    /* Stop owning a name */
    g_bus_unown_name (owner_id);

    /* Decrease the reference count of introspection_data.
     * When its reference count drops to 0, the memory used is freed */
    g_dbus_node_info_unref (introspection_data);

    return 0;
}

static int spMaster_init(void)
{
    /* Ignore broken pipes */
    signal(SIGPIPE, SIG_IGN);
    isRunning = 1;
    return 0;
}

static void spMaster_exit(void)
{
    printf("[%s]\n", __func__);
}

int main(int argc __attribute__((unused)), char **argv __attribute__((unused)))
{
    int rv = 0;

    rv = spMaster_init();

    if (!rv)
    {
        /* spMaster main loop */
        rv = spMaster_stack();
    }

    /* clean allocated resources */
    spMaster_exit();

    return rv;
}

