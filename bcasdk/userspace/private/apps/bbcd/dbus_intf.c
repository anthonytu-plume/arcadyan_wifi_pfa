/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include <gio/gio.h>
#include <glib/gprintf.h>
#include <glib-unix.h>

#include "openplat.h"
#include "bcm_retcodes.h"
#include "bdk_dbus.h"

#include "log.h"
#include "server.h"


GDBusProxy *ops_proxy = NULL;
GError *error = NULL;
GVariant *result = NULL;
static GDBusConnection *dbus_conn = NULL;
static GMainLoop *main_loop = NULL;
guint opsWatcherId = 0;
static GSource *task = NULL;


static void on_name_appeared (GDBusConnection *connection __attribute__((unused)),
                              const gchar     *name,
                              const gchar     *name_owner,
                              gpointer         user_data __attribute__((unused)))
{
   bbcLog_debug ("Name %s is owned by %s\n", name, name_owner);

   /* unreference to the previous ops_proxy if any */
   if (ops_proxy != NULL)
   {
      g_object_unref(ops_proxy);
      ops_proxy = NULL;
   }

   /* get ops proxy to communicate with Open Platform daemon. */
   ops_proxy = g_dbus_proxy_new_sync (dbus_conn,
                                      G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                      NULL,                           /* GDBusInterfaceInfo */
                                      OPENPLAT_MD_BUS_NAME,           /* name */
                                      OPENPLAT_MD_OBJECT_PATH,        /* object path */
                                      OPENPLAT_MD_MODSW_INTERFACE,    /* interface */
                                      NULL,                           /* GCancellable */
                                      &error);
   if (error != NULL)
   {
      bbcLog_error("Failed to get proxy to communicate with Open Platform service: %s\n",
                      error->message);

      g_error_free(error);

      if (ops_proxy != NULL)
      {
         g_object_unref(ops_proxy);
         ops_proxy = NULL;
      }
   }
}


static void
on_name_vanished (GDBusConnection *connection __attribute__((unused)),
                  const gchar     *name,
                  gpointer         user_data __attribute__((unused)))
{
   bbcLog_info ("Name %s does not exist.\n", name);
}


static int dbus_init(void)
{
   GError *error = NULL;

   /* get dbus connection */
   dbus_conn = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, &error);
   g_assert_no_error (error);

   /* Watch openplat bus name */
   opsWatcherId = g_bus_watch_name (G_BUS_TYPE_SYSTEM,
                                      OPENPLAT_MD_BUS_NAME,
                                      G_BUS_NAME_WATCHER_FLAGS_NONE,
                                      on_name_appeared,
                                      on_name_vanished,
                                      NULL,
                                      NULL);

   return BCMRET_SUCCESS;
}  /* End of dbus_init() */


static void dbus_exit(void)
{
   if (opsWatcherId != 0)
   {
      /* Unwatch openplat bus name */
      g_bus_unwatch_name(opsWatcherId);
      opsWatcherId = 0;
   }

   if (ops_proxy != NULL)
      g_object_unref (ops_proxy);
   if (dbus_conn != NULL)
      g_object_unref (dbus_conn);
}


static gboolean sigterm_handler(gpointer user_data)
{
   int signo = GPOINTER_TO_INT (user_data);

   bbcLog_debug("Broadcom Broadband Commander Service received SIGTERM. Terminating....\n");

   if (signo == SIGTERM || signo == SIGINT)
   {
      if (task)
      {
         g_source_destroy(task);
         task = NULL;
      }

      /* stop websockets server */
      server_stop();
      usleep(200000);  /* 200ms delay */
      /* quit the main loop */
      g_main_loop_quit(main_loop);
   }

   return G_SOURCE_CONTINUE;
}


static gboolean websockets_task(gpointer user_data  __attribute__((unused)))
{
   /* start websockets server */
   server_stack();
   return G_SOURCE_CONTINUE;
}


int dbusIntf_mainLoop(void)
{
#define TIMEOUT_MS         100

   if (dbus_init() != BCMRET_SUCCESS)
   {
      return BCMRET_INTERNAL_ERROR;
   }

   /* Create and store the websockets task source */
   task = g_timeout_source_new (TIMEOUT_MS);
   g_source_set_name(task, "bbcd2_wskd");
   /* start websockets server after TIMEOUT_MS delay */
   g_source_set_callback(task, (GSourceFunc)websockets_task,
                         NULL, NULL);
   g_source_set_priority(task, G_PRIORITY_HIGH);
   g_source_attach(task, NULL);
   g_source_unref(task);

   /* Add SIGTERM handler */
   g_unix_signal_add_full(G_PRIORITY_HIGH, SIGTERM,
                          (GSourceFunc)sigterm_handler,
                          GINT_TO_POINTER(SIGTERM), NULL);

   /* Create a new GMainLoop structure */
   main_loop = g_main_loop_new(NULL, FALSE);

   /* Enter main loop and process events from the loop */
   g_main_loop_run(main_loop);

   /* Remove the websockets task source to prevent further lws_service() calls */
   if (task != NULL)
   {
      g_source_destroy(task);
      task = NULL;
   }

   /* Decrease the reference count on a GMainLoop
    * object by one. If the result is zero,
    * free the loop and free all associated memory
    */
   g_main_loop_unref(main_loop);

   /* exit clean up for dbus daemon communication */
   dbus_exit();

   return 0;
}  /* End of dbus_connection() */
