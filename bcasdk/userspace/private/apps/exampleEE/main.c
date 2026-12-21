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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdbool.h>

#include <gio/gio.h>
#include <glib-unix.h>

#include "beep.h"

GMainLoop *main_loop = NULL;

GDBusProxy *user_proxy = NULL;
GDBusProxy *busgate_proxy = NULL;

static GDBusNodeInfo *introspection_data = NULL;
static GDBusConnection *dbus_conn = NULL;
static guint registration_id = 0;
static GError *error = NULL;

static int uid = 0;

static const gchar introspection_xml[] =
  "<node>"
  "  <interface name='com.broadcom.exampleEE'>"
  "    <method name='updateBusGate'>"
  "      <arg direction='out' type='u' name='result'/>"
  "    </method>"
  "    <method name='getMyUsername'>"
  "      <arg direction='out' type='u' name='result'/>"
  "      <arg direction='out' type='s' name='username'/>"
  "    </method>"
  "    <method name='addUser'>"
  "      <arg direction='out' type='u' name='result'/>"
  "      <arg direction='out' type='s' name='username'/>"
  "      <arg direction='out' type='i' name='uid'/>"
  "    </method>"
  "  </interface>"
  "</node>";


#define EEMNGR_BUS_NAME             "com.broadcom.exampleEE"
#define EEMNGR_OBJECT_PATH          "/com/broadcom/exampleEE"
#define EEMNGR_INTERFACE            "com.broadcom.exampleEE"


void create_passwdFile(void)
{
   FILE *fp;

   if ((fp = fopen("/etc/passwd", "r")) == NULL)
   {
      if ((fp = fopen("/etc/passwd", "w")) == NULL)
      {
         printf("cannot create passwd file\n");
         return;
      }
      else
      {
         fclose(fp);
      }
   }
   else
   {
      /* update uid accordingly */
      char str[512];
      int tmpUid=0;

      while (fgets(str, sizeof(str), fp) != NULL)
      {
         char *string, *token;
         int idx = 0;

         string = str;
         while ((string != NULL) && (idx < 3))
         {
            token = strsep(&string, ":");
            if (idx == 2)
            {
               tmpUid = atoi(token);
            }
            idx++;
         }

         if (tmpUid > uid)
         {
            uid = tmpUid;
         }
      }

      fclose(fp);
   }

   uid++;

   return;   
}

static gboolean sigterm_handler(gpointer user_data __attribute__((unused)))
{
   g_print ("exampleEE received SIGTERM. Prepare to STOP...\n");
   g_main_loop_quit (main_loop);
   return TRUE;   
}

static gboolean sigusr2_handler(gpointer user_data __attribute__((unused)))
{
   g_print ("exampleEE received SIGUSR2. Prepare to be uninstalled...\n");
   g_main_loop_quit (main_loop);
   return TRUE;   
}

static void signal_handler (GDBusConnection  *connection __attribute__((unused)),
                            const gchar      *sender_name,
                            const gchar      *object_path __attribute__((unused)),
                            const gchar      *interface_name __attribute__((unused)),
                            const gchar      *signal_name,
                            GVariant         *parameters,
                            gpointer         user_data __attribute__((unused)))
{
   g_print ("exampleEE received signal %s from sender %s\n", signal_name, sender_name);

   if (strcmp(signal_name, SIGNAL_WAN_CONNECTION_DOWN) == 0 ||
       strcmp(signal_name, SIGNAL_WAN_CONNECTION_UP) == 0)
   {
      if (parameters != NULL)
      {
         gchar *ifName = NULL;

         /* retrieve parameters */
         g_variant_get (parameters, "(s)", &ifName);
         printf("ifname: %s\n", ifName);
         g_free(ifName);
      }
   }
}

static void
handle_method_call(GDBusConnection    *connection __attribute__((unused)),
                   const gchar        *sender __attribute__((unused)),
                   const gchar        *object_path __attribute__((unused)),
                   const gchar        *interface_name __attribute__((unused)),
                   const gchar        *method_name,
                   GVariant           *parameters __attribute__((unused)),
                   GDBusMethodInvocation *invocation,
                   gpointer            user_data __attribute__((unused)))
{
   if (strcmp(method_name, "updateBusGate") == 0)
   {
      unsigned int retval;
      char buf[1024];
      FILE  *fp = NULL;
      gchar *username;
      gchar *response;
      GVariantBuilder *privileges = NULL;
      GVariant *result = NULL;

      result = g_dbus_proxy_call_sync (user_proxy,
                   "GetMyContainerUsername",
                   NULL,
                   G_DBUS_CALL_FLAGS_NONE,
                   -1,
                   NULL,
                   &error);
      if (error != NULL)
      {
         printf("g_dbus_proxy_call_sync error: %s\n", error->message);
         g_variant_unref(result);
         g_dbus_method_invocation_return_value(invocation,
                                 g_variant_new("(u)", 0));
         return;
      }

      g_variant_get(result, "(ssu)", &username, &response, &retval);

#ifdef EXAMPLEEE_DEBUG
      printf("username<%s> response<%s> retval<%u>\n",
             username, response, retval);
#endif

      g_free(response);
      g_variant_unref(result);

      sprintf(buf, "%s", "/etc/config/busgateconf");
      fp = fopen(buf, "r");
      if (fp == NULL)
      {
         printf("busgateconf file open error\n");
         g_dbus_method_invocation_return_value(invocation,
                                 g_variant_new("(u)", 0));
         return;
      }

      /* initialize variant builder */
      privileges = g_variant_builder_new (G_VARIANT_TYPE ("as"));

      while (fgets(buf, sizeof(buf), fp) != NULL)
      {
         g_variant_builder_add (privileges, "s", buf);
      }

      fclose(fp);

      /* call spd method to set bus gate policy */
      result = g_dbus_proxy_call_sync (busgate_proxy,
                                       "SetBusGatePolicy",
                                       g_variant_new ("(sas)", username, privileges),
                                       G_DBUS_CALL_FLAGS_NO_AUTO_START,
                                       -1,
                                       NULL,
                                       &error);
      if (error != NULL)
      {
         printf("g_dbus_proxy_call_sync error: %s\n", error->message);
         g_variant_unref(result);
         g_dbus_method_invocation_return_value(invocation,
                                 g_variant_new("(u)", 0));
         return;
      }

      g_free(username);

      /* unref variant builder */
      g_variant_builder_unref (privileges);

      g_variant_unref (result);

      g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(u)", 0));
   }
   else if (strcmp(method_name, "getMyUsername") == 0)
   {
      gchar *username;
      gchar *response;
      unsigned int retval;
      GVariant *result = NULL;

      result = g_dbus_proxy_call_sync (user_proxy,
                   "GetMyContainerUsername",
                   NULL,
                   G_DBUS_CALL_FLAGS_NONE,
                   -1,
                   NULL,
                   &error);

      if (error != NULL)
      {
         printf("g_dbus_proxy_call_sync error: %s\n", error->message);
         g_variant_unref(result);
         return;
      }

      g_variant_get(result, "(ssu)", &username, &response, &retval);

#ifdef EXAMPLEEE_DEBUG
      printf("username<%s> response<%s> retval<%u>\n",
             username, response, retval);
#endif

      g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(us)", retval, username));

      g_free(username);
      g_free(response);
      g_variant_unref(result);
   }
   else if (strcmp(method_name, "addUser") == 0)
   {
      gchar *username;
      gchar *response;
      int eeUid = -1;
      unsigned int retval;
      GVariant *result = NULL;
      char cmdLine[1024]={0};
      char info[64]={0};
      int rc = 0;

      result = g_dbus_proxy_call_sync (user_proxy,
                   "GetUniqueUsername",
                   NULL,
                   G_DBUS_CALL_FLAGS_NONE,
                   -1,
                   NULL,
                   &error);

      if (error != NULL)
      {
         printf("g_dbus_proxy_call_sync error: %s\n", error->message);
         g_variant_unref(result);
         return;
      }

      g_variant_get(result, "(ssu)", &username, &response, &retval);

#ifdef EXAMPLEEE_DEBUG
      printf("username<%s> response<%s> retval<%u>\n",
             username, response, retval);
#endif

      g_free(response);
      g_variant_unref(result);

      if (retval != 0)
      {
         g_free(username);
         g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(usi)", retval, "", -1));
         return;
      }

      snprintf(info, sizeof(info), "user%d", uid);
      /* Add user in the container and update the user info to host */
      snprintf(cmdLine, sizeof(cmdLine), "busybox adduser %s -D -H -u %d -g %s -h / -s /bin/sh", username, uid, info);
      if ((rc = system(cmdLine))  < 0)
      {
         printf("cmdLine<%s> failed with rc=%d", cmdLine, rc);
         g_free(username);
         g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(usi)", 1, "", -1));
         return;
      }

      result = g_dbus_proxy_call_sync (user_proxy,
                   "AddUser",
                   g_variant_new ("(sis)", username, uid, info),
                   G_DBUS_CALL_FLAGS_NONE,
                   -1,
                   NULL,
                   &error);

      if (error != NULL)
      {
         printf("g_dbus_proxy_call_sync error: %s\n", error->message);
         g_free(username);
         g_variant_unref(result);
         g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(usi)", 1, "", -1));
         return;
      }

      g_variant_get(result, "(isu)", &eeUid, &response, &retval);

      g_dbus_method_invocation_return_value(invocation,
                              g_variant_new("(usi)", retval, username, eeUid));

      uid++;

      g_free(username);
      g_free(response);
      g_variant_unref(result);
   }
}


static const GDBusInterfaceVTable interface_vtable =
{
   handle_method_call, NULL, NULL, { NULL}
};


static void
on_bus_acquired (GDBusConnection *connection,
                 const gchar     *name __attribute__((unused)),
                 gpointer         user_data __attribute__((unused)))
{
   registration_id = g_dbus_connection_register_object(connection,
                                              EEMNGR_OBJECT_PATH,
                                              introspection_data->interfaces[0],
                                              &interface_vtable,
                                              NULL,
                                              NULL,
                                              NULL);
   g_assert (registration_id > 0);

   /* subscribe to SPD signal SIGNAL_WAN_CONNECTION_DOWN */
   g_dbus_connection_signal_subscribe (connection,
                                       SPD_BUS_NAME,
                                       SPD_INTERFACE,
                                       SIGNAL_WAN_CONNECTION_DOWN,
                                       SPD_OBJECT_PATH,
                                       NULL,
                                       G_DBUS_SIGNAL_FLAGS_NONE,
                                       signal_handler,
                                       NULL,
                                       NULL);

   /* subscribe to SPD signal SIGNAL_WAN_CONNECTION_UP */
   g_dbus_connection_signal_subscribe (connection,
                                       SPD_BUS_NAME,
                                       SPD_INTERFACE,
                                       SIGNAL_WAN_CONNECTION_UP,
                                       SPD_OBJECT_PATH,
                                       NULL,
                                       G_DBUS_SIGNAL_FLAGS_NONE,
                                       signal_handler,
                                       NULL,
                                       NULL);

}


static void
on_name_acquired (GDBusConnection *connection __attribute__((unused)),
                  const gchar     *name       __attribute__((unused)),
                  gpointer         user_data __attribute__((unused)))
{
}


static void
on_name_lost (GDBusConnection *connection,
              const gchar     *name __attribute__((unused)),
              gpointer         user_data __attribute__((unused)))
{
   g_dbus_connection_unregister_object(connection, registration_id);
   exit(1);
}


static int eeMngr_dbus_init(void)
{
   GError *error = NULL;

   dbus_conn = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, &error);
   g_assert_no_error (error);

   /* create dbus proxy to communicate with BEEP. */
   user_proxy = g_dbus_proxy_new_sync (dbus_conn,
                                       G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                       NULL,
                                       SPD_BUS_NAME,
                                       SPD_USER_MANAGEMENT_OBJECT_PATH,
                                       SPD_USER_MANAGEMENT_INTERFACE,
                                       NULL,
                                       &error);
   g_assert_no_error (error);

   busgate_proxy = g_dbus_proxy_new_sync (dbus_conn,
                                       G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                       NULL,
                                       SPD_BUS_NAME,
                                       SPD_BUSGATE_OBJECT_PATH,
                                       SPD_BUSGATE_INTERFACE,
                                       NULL,
                                       &error);
   g_assert_no_error (error);

   return 0;
}


static void eeMngr_dbus_exit(void)
{
   if (user_proxy != NULL)
      g_object_unref (user_proxy);
   if (busgate_proxy != NULL)
      g_object_unref (busgate_proxy);
   if (dbus_conn != NULL)
      g_object_unref (dbus_conn);
}


static int eeMngr_stack(void)
{
   guint owner_id = 0;

   if (eeMngr_dbus_init() != 0)
   {
      return -1;
   }

   introspection_data = g_dbus_node_info_new_for_xml (introspection_xml, NULL);
   g_assert (introspection_data != NULL);

   owner_id = g_bus_own_name (G_BUS_TYPE_SYSTEM,
                              EEMNGR_BUS_NAME,
                              G_BUS_NAME_OWNER_FLAGS_NONE,
                              on_bus_acquired,
                              on_name_acquired,
                              on_name_lost,
                              NULL,
                              NULL);

   main_loop = g_main_loop_new (NULL, FALSE);

   /* BEEP will notify EE to stop by SIGTERM */
   g_unix_signal_add(SIGTERM, sigterm_handler, GINT_TO_POINTER(SIGTERM));
   /* BEEP will notify EE to uninstall by SIGUSR2 */
   g_unix_signal_add(SIGUSR2, sigusr2_handler, GINT_TO_POINTER(SIGUSR2));
   
   g_main_loop_run (main_loop);

   g_bus_unown_name (owner_id);
   g_main_loop_unref (main_loop);
   g_dbus_node_info_unref (introspection_data);

   eeMngr_dbus_exit();

   return 0;
}

int main(int argc __attribute__((unused)), char **argv __attribute__((unused)))
{
   int rv = 0;

   create_passwdFile();

   if ((rv = eeMngr_stack()) != 0)
   {
      printf("eeMngr stack failed, ret=%d\n", rv);
   }

   return rv;
}
