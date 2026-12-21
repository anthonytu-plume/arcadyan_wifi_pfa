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
#include <stdlib.h>
#include <string.h>
#include <sys/sysmacros.h>
#include <sys/utsname.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include "beep_common.h"
#include "spTestSuite.h"

#define SPROBOT_NAME SP_UNIQUE_NS"spRobot"

/* external global variables */
extern GMainLoop  *ping_loop;
extern GThread    *ping_thread;
static gchar      *ping_msg = NULL;
extern GMainLoop  *pingDiag_loop;
extern GThread    *pingDiag_thread;
static gchar      *pingDiag_msg = NULL;

extern gboolean ping_action(gpointer user_data);
extern gboolean pingDiag_action(gpointer user_data);

extern int errno;
static GThread    *math_thread;
static GMainLoop  *math_loop;
static int isCalculating = 0;
static unsigned long long do_math_counts = 0;

static int actionBitMap;
static char *msgData = NULL;
static unsigned int memSize = 0;
static unsigned long totalMemSize = 0;
static unsigned int flashSize = 0;
static char *steal_mem_ptr = NULL;

static void spRobot_signal_handler (GDBusConnection  *connection,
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

static struct signalInfo spRobot_signal_list[] =
{
    {"Echo",        SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"Ping",        SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"PingDiag",    SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"SwitchOff",   SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"Crash",       SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"StealMemory", SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"StealFlash",  SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"DoMath",      SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"StopMath",    SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"CreateDev",   SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"WriteDev",    SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"ReadDev",     SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"FreeResources",     SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"StealFlashV2",  SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"DoCurl",      SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {"GetUname",    SPMASTER_BUS_NAME, SPMASTER_INTERFACE, SPMASTER_OBJ_PATH},
    {SIGNAL_PMD_TERMINATION, PMD_BUS_NAME, PMD_INTERFACE, PMD_OBJECT_PATH}
};

/* Introspection data for the service we are exporting */
static const gchar introspection_xml[] =
"<node>"
SPROBOT_INTERFACE_XML_STRING   
"    <method name='GetComputationCount'>"
"      <arg direction='out' type='s' name='sender'/>"
"      <arg direction='out' type='t' name='counter'/>"
"    </method>"
"  </interface>"
"</node>";

static guint registration_id = 0;
static GDBusNodeInfo   *introspection_data = NULL;

/* global variables */
GDBusConnection *spRobot_connection = NULL;
GMainLoop       *main_loop          = NULL;
char containerName[64] = {0};
char appName[64] = {0};

/*---------------------------------------------------------------------------*/

/** ping-thread: Create a loop to perform ping-echo process */
static gpointer ping_handler(gpointer user_data)
{
    GMainContext *ping_context = NULL;
    GSource      *ping_source  = NULL;

    /* Create the GMainContext structure for this thread */
    ping_context = g_main_context_new ();

    /* Create a new ping source and configure its properties */
    //ping_source = g_timeout_source_new (SPTEST_DELAY);
    ping_source = g_timeout_source_new (1000);
    g_source_set_name (ping_source, "Ping Timeout");
    g_source_set_callback (ping_source, ping_action, user_data, NULL);
    g_source_set_priority (ping_source, G_PRIORITY_HIGH);

    /* Attach ping source to the context */
    g_source_attach (ping_source, ping_context);
    g_source_unref (ping_source);

    /* Create the thread GMainLoop structure */
    ping_loop = g_main_loop_new (ping_context, FALSE);

    /* Run ping loog */
    g_main_loop_run(ping_loop);

    /* Unref ping loop after finish ping process */
    if (ping_loop)
    {
        g_main_loop_unref (ping_loop);
        ping_loop = NULL;
    }

    /* Unref the thread context */
    g_main_context_unref (ping_context);
    g_free(user_data);

    if (ping_thread)
    {
        g_thread_unref(ping_thread);
        ping_thread = NULL;
    }

    g_thread_exit(NULL);
    return NULL;
} 


/** ping-thread: Create a loop to perform ping-echo process */
static gpointer pingDiag_handler(gpointer user_data)
{
    GMainContext *ping_context = NULL;
    GSource      *ping_source  = NULL;

    /* Create the GMainContext structure for this thread */
    ping_context = g_main_context_new ();

    /* Create a new ping source and configure its properties */
    //ping_source = g_timeout_source_new (SPTEST_DELAY);
    ping_source = g_timeout_source_new (1000);
    g_source_set_name (ping_source, "Ping Timeout");
    g_source_set_callback (ping_source, pingDiag_action, user_data, NULL);
    g_source_set_priority (ping_source, G_PRIORITY_HIGH);

    /* Attach ping source to the context */
    g_source_attach (ping_source, ping_context);
    g_source_unref (ping_source);

    /* Create the thread GMainLoop structure */
    pingDiag_loop = g_main_loop_new (ping_context, FALSE);

    /* Run ping loog */
    g_main_loop_run (pingDiag_loop);

    /* Unref ping loop after finish ping process */
    if (pingDiag_loop)
    {
        g_main_loop_unref (pingDiag_loop);
        pingDiag_loop = NULL;
    }

    /* Unref the thread context */
    g_main_context_unref (ping_context);
    g_free (user_data);

    if (pingDiag_thread)
    {
        g_thread_unref (pingDiag_thread);
        pingDiag_thread = NULL;
    }

    g_thread_exit (NULL);
    return NULL;
} 

static gboolean doMath(gpointer user_data __attribute__((unused)))
{
    int i = 0;
    long double result = 1.0f;

    if (isCalculating == 0)
    {
        //printf("%s: counts=%llu\n", appName, do_math_counts);
        g_main_loop_quit (math_loop);
        return FALSE;
    }

    for (i = 0 ; i < 99 ; i++)
        result = result * 15.0f;
    do_math_counts++;
    return TRUE;
}

/** math-thread: Create a loop to perform math process */
static gpointer math_handler(gpointer user_data)
{
    GMainContext *math_context = NULL;
    GSource      *math_source  = NULL;

    /* Create the GMainContext structure for this thread */
    math_context = g_main_context_new ();

    /* Create a new math source and configure its properties */
    math_source = g_timeout_source_new (0);  //no delay
    //g_source_set_name (math_source, "math");
    g_source_set_callback (math_source, doMath, user_data, NULL);
    g_source_set_priority (math_source, G_PRIORITY_HIGH);

    /* Attach math source to the context */
    g_source_attach (math_source, math_context);
    g_source_unref (math_source);

    /* Create the thread GMainLoop structure */
    math_loop = g_main_loop_new (math_context, FALSE);

    /* Run math loog */
    g_main_loop_run(math_loop);

    /* Unref math loop after finish math process */
    if (math_loop)
    {
        g_main_loop_unref (math_loop);
        math_loop = NULL;
    }

    /* Unref the thread context */
    g_main_context_unref (math_context);
    g_free(user_data);

    g_thread_exit(NULL);
    return NULL;
} 

static void
process_method_call (GDBusConnection       *connection  __attribute__((unused)),
        const gchar           *sender __attribute__((unused)),
        const gchar           *object_path __attribute__((unused)),
        const gchar           *interface_name __attribute__((unused)),
        const gchar           *method_name,
        GVariant              *parameters __attribute__((unused)),
        GDBusMethodInvocation *invocation,
        gpointer               user_data __attribute__((unused)))
{
    //GError *error = NULL;

    //printf("%s: ==> %s call %s\n", appName, sender, method_name);

    if (strcmp(method_name, "GetComputationCount") == 0)
    {
        g_dbus_method_invocation_return_value(invocation, g_variant_new("(st)", SPROBOT_BUS_NAME, do_math_counts));        
    }
}

static const GDBusInterfaceVTable interface_vtable =
{
    process_method_call, NULL, NULL, { NULL}
};

static void
on_bus_acquired (GDBusConnection *connection,
        const gchar     *name  __attribute__((unused)),
        gpointer         user_data  __attribute__((unused)))
{
    unsigned int i;
    /* Save connection */
    spRobot_connection = connection;

    registration_id = g_dbus_connection_register_object(connection,
            SPROBOT_OBJ_PATH,
            introspection_data->interfaces[0],
            &interface_vtable,
            NULL,  /* user_data */
            NULL,  /* user_data_free_func */
            NULL); /* GError** */
    g_assert (registration_id > 0);

    /* subscribe interested signals in spRobot_signal_list */
    for (i = 0 ; i < sizeof(spRobot_signal_list)/sizeof(struct signalInfo) ; i ++)
    {
        g_dbus_connection_signal_subscribe (spRobot_connection,
                spRobot_signal_list[i].bus,
                spRobot_signal_list[i].interface,
                spRobot_signal_list[i].signal,
                spRobot_signal_list[i].objPath,
                NULL,
                G_DBUS_SIGNAL_FLAGS_NONE,
                spRobot_signal_handler,
                NULL,
                NULL);
    } 
}


static void
on_name_acquired (GDBusConnection *connection  __attribute__((unused)),
        const gchar     *name __attribute__((unused)),
        gpointer         user_data  __attribute__((unused)))
{
//    g_print ("\n%s: Acquired the name %s\n\n", appName, name);
}


static void
on_name_lost (GDBusConnection *connection __attribute__((unused)),
        const gchar     *name,
        gpointer         user_data  __attribute__((unused)))
{
    g_print ("\n%s: Lost the name %s\n\n", appName, name);
    exit(1);
}


static void doCreateDev(GVariant *parameters)
{
    int ret = 0;
    dev_t dev = 0;
    const char *devName, *strMode /*c:character,b:block,r:read,w:write*/;
    unsigned int major, minor, mode = 0, mode1=0;
    g_variant_get(parameters, "(ssuu)", &devName, &strMode, &major, &minor);
    
    if (devName == NULL || strlen(devName) == 0)
    {
        fprintf(stderr, "Invalide argument, device name is required\n");
        return;
    }

    if (strchr(strMode, 'b') != NULL)
        mode |= S_IFBLK;
    else if (strchr(strMode, 'c') != NULL)
        mode |= S_IFCHR;

    if (strchr(strMode, 'r') != NULL)
        mode1 += 0444;
    if (strchr(strMode, 'w') != NULL)
        mode1 += 0222;

    mode |= mode1;

    // create device
    dev = makedev(major, minor);
    if ((ret = mknod(devName, mode, dev)) != 0)
        printf("%s: Failed to create device node %s, ret = %d!\n",
               appName, devName, ret);
    else
        printf("%s: Device %s is created successfully!\n",
               appName, devName);
}

static void doWriteDev(GVariant *parameters)
{
    const char *devName, *content;
    g_variant_get(parameters, "(ss)", &devName, &content);
    
    if (devName == NULL || strlen(devName) == 0)
    {
        fprintf(stderr, "%s: Invalid argument, device name is required\n",
                appName);
        return;
    }

    printf("%s: [devName: %s]\n", appName, devName);
    FILE *file = fopen(devName, "r+"); // make sure the device node is exist
    if (file != NULL)
    {
        int size;
        size = fprintf(file, "%s\n", content);
        fclose(file);
        printf("%s: wrote %d bytes!\n", appName, size);
    }
    else
        fprintf(stderr, "%s: Fail to access %s!\n", appName, devName);
}

static void doReadDev(GVariant *parameters)
{
    const char *devName;
    unsigned int length;
    g_variant_get(parameters, "(su)", &devName, &length);
    
    if (devName == NULL || strlen(devName) == 0)
    {
        fprintf(stderr, "%s: Invalid argument, device name is required\n",
                appName);
        return;
    }

    printf("%s: [devName: %s]\n", appName, devName);
    FILE *file = fopen(devName, "r"); // make sure the device node is exist
    if (file != NULL)
    {
        unsigned char *ptr = (unsigned char *)malloc(length+1);
        if (ptr != NULL)
        { 
            int i, size = fread(ptr, 1, length, file);
            printf("[READ] %d bytes from %s\n", size, devName);
            for (i = 0 ; i < size ; i++)
            {
                printf("%02X%s%s", *(ptr+i), ((i+1)%4)?"":" ", ((i+1)%16)?"":"\n");
            }
            printf("\n");
            free(ptr);
        }
        else 
            fprintf(stderr,"%s: not enough memory\n", appName);
        fclose(file);
    }
    else
        fprintf(stderr, "%s: Fail to access %s!\n", appName, devName);
}


static int getContainerName(char *containerName)
{
   int   ret = -1;
   char  buf[81];
   char  *ptr = NULL;
   FILE  *fp = NULL;

   /* find the container name from /proc/self/cgroup file.
    * For example, below is the content of a cgroup file:
    *  7:blkio:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  6:freezer:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  5:devices:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  4:memory:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  3:cpuacct:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  2:cpu:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *  1:cpuset:/lxc/BEEP_BEE/lxc/BEE::spRobot::6
    *
    * where container name is "BEE::spRobot::6"
    */
   strcpy(buf, "/proc/self/cgroup");
     
   if ((fp = fopen(buf, "r")) == NULL)
   {
      g_print ("%s: fopen %s failed\n", appName, buf);
      return ret;
   }

   while (fgets(buf, sizeof(buf), fp))
   {
      /* strip eol character */
      ptr = strchr(buf, 0xa);
      if (ptr)
      {
         *ptr = '\0';
      }

      *containerName = '\0';
//      g_print ("%s: ===>%s\n", appName, buf);

      /* find the last '/' in line */
      if ((ptr = strrchr(buf, '/')))
      {
         ptr++;
         strcpy(containerName, ptr);
         ret = 0;
         break;
      }
   }
//   g_print ("%s: ===>containerName=%s\n", appName, containerName);

   fclose(fp);
   return ret;

}  /* End of getContainerName() */


/** spRobot_signal_handler (signal).
 *  when receive subscribed signals, try not to do many things.
 *  only mark the actionBitMap.
 */
static void spRobot_signal_handler (GDBusConnection  *connection __attribute__((unused)),
        const gchar      *sender_name __attribute__((unused)),
        const gchar      *object_path __attribute__((unused)),
        const gchar      *interface_name __attribute__((unused)),
        const gchar      *signal_name,
        GVariant         *parameters,
        gpointer         user_data __attribute__((unused)))
{
    gchar *message = NULL;

    /*g_print("%s: ========>spRobot received signal %s from sender %s\n",
              appName, signal_name, sender_name);*/

    if (strcmp(signal_name, "Ping") == 0 && parameters != NULL)
    {
        g_variant_get( parameters, "(s)", &message);
        if (strlen(message)!=0)
        {
            sprintf(msgData, "%s", message);
            actionBitMap |= PING;
        }
    }
    else if (strcmp(signal_name, "PingDiag") == 0 && parameters != NULL)
    {
        g_variant_get( parameters, "(s)", &message);
        if (strlen(message)!=0)
            sprintf(msgData, "%s", message);
        else
            sprintf(msgData, "8.8.8.8");
        actionBitMap |= PINGDIAG;
    }
    else if (strcmp(signal_name, "Echo") == 0 && parameters != NULL)
    {
        g_variant_get( parameters, "(s)", &message);
        printf("spRobot[ECHO]:%s\n", message);
    }
    else if (strcmp(signal_name, "CreateDev") == 0)
    {
        doCreateDev(parameters);
    }
    else if (strcmp(signal_name, "WriteDev") == 0)
    {
        doWriteDev(parameters);
    }
    else if (strcmp(signal_name, "ReadDev") == 0)
    {
        doReadDev(parameters);
    }
    else if (strcmp(signal_name, "StealMemory") == 0 && parameters != NULL)
    {
        g_variant_get(parameters, "(u)", &memSize);
        if (memSize != 0)
            actionBitMap |= STEAL_M;
    }
    else if (strcmp(signal_name, "StealFlash") == 0 && parameters != NULL)
    {
        g_variant_get(parameters, "(u)", &flashSize);
        if (flashSize != 0)
            actionBitMap |= STEAL_F;
    }
    else if (strcmp(signal_name, "StealFlashV2") == 0 && parameters != NULL)
    {
        g_variant_get(parameters, "(u)", &flashSize);
        if (flashSize != 0)
            actionBitMap |= STEAL_F_V2;
    }
    else if (strcmp(signal_name, "FreeResources") == 0)
    {
        int ret = 0, errsv = 0;

        /* delete tmp file for stealing flash */
        ret = unlink(SPROBOT_TEST_FILE);
        if (ret != 0)
        {
            errsv = errno;
            /* 
             * if the file does not exist, could be first time running demo,
             * don't print the error
             */
            if (errsv != 2) 
            {
               printf("%s: [FreeResources] Failed to remove file, errno %d, errmsg '%s'\n",
                      appName, errsv, strerror(errsv));
            }
        }

        /* delete core dump file which was generated due to
         * out of memory and then oom-killer kills the process */
        ret = unlink(DEFAULT_CORE_DUMP_FILE);
        if (ret != 0)
        {
            errsv = errno;
            /* 
             * if the file does not exist, could be first time running demo,
             * don't print the error
             */
            if (errsv != 2)
            {
               printf("%s: [FreeResources] Failed to remove core dump file %s, errno %d, errmsg '%s'\n",
                      appName, DEFAULT_CORE_DUMP_FILE, errsv, strerror(errsv));
            }
        }

        /* free allocated memory for stealing memory */
        //printf("(steal_mem_ptr:%p)\n", steal_mem_ptr);
        g_free(steal_mem_ptr);
        steal_mem_ptr = NULL;
        totalMemSize = 0;

        do_math_counts=0;
    }
    else if (strcmp(signal_name, "SwitchOff") == 0)
        actionBitMap |= TERMINATE;
    else if (strcmp(signal_name, "Crash") == 0)
        actionBitMap |= CRASH;
    else if (strcmp(signal_name, "DoMath") == 0)
        actionBitMap |= DO_MATH;
    else if (strcmp(signal_name, "StopMath") == 0)
        actionBitMap |= STOP_MATH;
    else if (strcmp(signal_name, SIGNAL_PMD_TERMINATION) == 0)
        actionBitMap |= TERMINATE;
    else if (strcmp(signal_name, "DoCurl") == 0)
    {
        FILE *fp=NULL;
        char errlog[128]={0};
        GError *error = NULL;

        g_variant_get(parameters, "(s)", &message);
        if (strlen(message)!=0)
        {
           char cmd[128]={0};

           snprintf(cmd, sizeof(cmd)-1, "curl %s 2> /var/curl.log", message);
           if ( system(cmd) != 0 )
               printf("Failed to run curl command....\n");

           if ((fp = popen("cat /var/curl.log", "r")) != NULL)
           {
              if ( fgets(errlog, sizeof(errlog)-1, fp) == 0 )
                   printf("fgets error....\n");
              pclose(fp);
           }
        }
        else
        {
           strcpy(errlog, "empty ip_address");
        }

        g_dbus_connection_emit_signal(spRobot_connection,
                SPMASTER_BUS_NAME,
                SPROBOT_OBJ_PATH,
                SPROBOT_INTERFACE,
                SIGNAL_SPROBOT_CURL_ERROR_LOG,
                g_variant_new("(ss)", SPROBOT_BUS_NAME, errlog),
                &error);
        g_assert_no_error(error);
    }
    else if (strcmp(signal_name, "GetUname") == 0)
    {
        struct utsname unameData;
        GError *error = NULL;

        if (uname(&unameData) == 0)
        {
           g_dbus_connection_emit_signal(spRobot_connection,
                   SPMASTER_BUS_NAME,
                   SPROBOT_OBJ_PATH,
                   SPROBOT_INTERFACE,
                   SIGNAL_SPROBOT_UNAME,
                   g_variant_new("(ss)", SPROBOT_BUS_NAME, unameData.sysname),
                   &error);
           g_assert_no_error(error);
        }
        else
        {
           g_dbus_connection_emit_signal(spRobot_connection,
                   SPMASTER_BUS_NAME,
                   SPROBOT_OBJ_PATH,
                   SPROBOT_INTERFACE,
                   SIGNAL_SPROBOT_UNAME,
                   g_variant_new("(ss)", SPROBOT_BUS_NAME, "Fail to get uname"),
                   &error);
           g_assert_no_error(error);
        }
    }

    if (message != NULL)
        g_free (message);
}


// check actionBitMap and do actions
static gboolean spRobot_loop(gpointer user_data)
{
    gchar *param = (char*) user_data;
    GError *error = NULL;

    if (actionBitMap & TERMINATE)
    {
        printf("%s terminating....\n", appName);
        g_main_loop_quit (main_loop);
        return FALSE;
    }

    if (actionBitMap & PING)
    {
        printf("%s: ping %s\n", appName, param);
        if (ping_thread == NULL)
        {
            GError *error = NULL;
            ping_msg = g_strdup_printf("%s", (char *)user_data);

            /* Create the ping thread to handle ping action. */
            ping_thread = g_thread_try_new ("ping_thread", ping_handler,
                    ping_msg, &error);

            g_assert_no_error (error);
        }
        else {
            fprintf(stderr, "%s: Another ping process is on-going!\n",
                    appName);
        }
    }

    if (actionBitMap & PINGDIAG)
    {
        printf("%s: pingDiag %s\n", appName, param);
        if (pingDiag_thread == NULL)
        {
            GError *error = NULL;
            pingDiag_msg = g_strdup_printf("%s", (char *)user_data);

            /* Create the ping thread to handle ping action. */
            pingDiag_thread = g_thread_try_new ("pingDiag_thread", pingDiag_handler,
                    pingDiag_msg, &error);

            g_assert_no_error (error);
        }
        else {
            fprintf(stderr, "%s: Another pingDiag process is on-going!\n",
                    appName);
        }
    }

    if (actionBitMap & CRASH)
    {
        char *pointer=NULL;
        printf("%s: receive 'Crash' command, server will access NULL pointer\n",
               appName);
        // Access to NULL pointer, segmentation fault
	/* Also ignore the Coverity error here since we intentionally want to dereference null pointer */
        /* coverity[var_deref_op] */
        *pointer = 'a';
    }

    if (actionBitMap & STEAL_M)  // this test would cause memory leak until terminate this process.
    {
        char *ptr = NULL;

        printf("%s: Trying to allocate %d KB ....", appName, memSize);
        //printf("%s: (steal_mem_ptr:%p)\n", appName, steal_mem_ptr);
        ptr = (char *)realloc(steal_mem_ptr, (totalMemSize+memSize) * 1024);
        if (ptr != NULL)
        {
            totalMemSize += memSize;
            bzero(ptr, totalMemSize * 1024);
            printf("  Success! (ptr:%p)\n", ptr);
            steal_mem_ptr = ptr;
        }
        else
            printf("  %s: Failed!\n", appName);

        printf("%s: Total %lu KB memory allocated\n", appName, totalMemSize);

        g_dbus_connection_emit_signal(spRobot_connection,
                SPMASTER_BUS_NAME,
                SPROBOT_OBJ_PATH,
                SPROBOT_INTERFACE,
                SIGNAL_SPROBOT_MEMORY_CONSUME,
                g_variant_new("(su)", SPROBOT_BUS_NAME, totalMemSize),
                &error);
        g_assert_no_error(error);
    }

    /* StealFlash: write 1 byte for each write() */
    if (actionBitMap & STEAL_F)
    {
        unsigned long i;
        FILE *file = fopen(SPROBOT_TEST_FILE, "a+");
        if (file != NULL)
        {
            int fd = fileno(file);
            for(i = 0 ; i < flashSize * 1024 ; i++)
               if(write(fd, (unsigned char*)&i, 1) <= 0)
                  break;
            fclose(file);

            if (i ==  flashSize * 1024)
               printf("%s: %u KB stolen (written to file system) successfully.\n",
                      appName, flashSize);
            else if (i != 0)
               fprintf(stderr, "%s: Fail to write %uK bytes!! Only steal %lu bytes! Out of disk space!\n",
                       appName, flashSize, i);
            else
               fprintf(stderr, "%s: Fail to write %uK bytes!! Out of disk space!\n",
                       appName, flashSize);
        }
        else
            fprintf(stderr, "%s: could not open %s\n",
                    appName, SPROBOT_TEST_FILE);
    }

    /* StealFlashV2: write 1k bytes for each write() in order to having better execution speed for steal flash demo*/
    if (actionBitMap & STEAL_F_V2)
    {
        unsigned long i = 0;
        int fd;
        ssize_t s = 0;
        char data[1024] = {[0 ... 1023] = 5};
        int errnum = 0;
        guint32 rc = 0;

        fd = open(SPROBOT_TEST_FILE, O_CREAT | O_WRONLY | O_APPEND, S_IRUSR);
        if(fd != -1)
        {
           for(i = 0 ; i < flashSize ; i++)
           {
              s = write(fd, data, 1024);
              if(s == -1)
              {
                 errnum = errno;
                 break;
              }
           }
           close(fd);

           if(s == -1)
           {
              printf("%s: Error: %s\n", appName, strerror( errnum ));
              if(errnum == ENOSPC)
               rc = 1; /* No space left on device */
              else
               rc = 2; /* the other errors */
           }
           else
           {
              printf("%s: %lu KB stolen (written to file system) successfully.\n",
                     appName, i);
              errnum = 0;
           }
        }
        else
        {
           printf ("%s: could not open %s\n", appName, SPROBOT_TEST_FILE);
           rc = 2;
        }

        g_dbus_connection_emit_signal(spRobot_connection,
                SPMASTER_BUS_NAME,
                SPROBOT_OBJ_PATH,
                SPROBOT_INTERFACE,
                SIGNAL_SPROBOT_FLASH_CONSUME,
                g_variant_new("(su)", SPROBOT_BUS_NAME, rc),
                &error);
        g_assert_no_error(error);
        //g_free (response);
    }

    if (actionBitMap & DO_MATH)
    {
        if (math_thread == NULL)
        {
            GError *error = NULL;

            isCalculating = 1;
            do_math_counts=0;
            /* Create the ping thread to handle ping action. */
            math_thread = g_thread_try_new ("math_thread", math_handler,
                    NULL, &error);

            g_assert_no_error (error);
            printf("Calculating... 15^99\n");
        }
        else {
            fprintf(stderr, "%s: Another calculation is on-going!\n", appName);
        }
    }
    else if (actionBitMap & STOP_MATH)
    {
        isCalculating = 0;
        if (math_thread)
        {
            g_thread_join(math_thread);
            g_thread_unref(math_thread);
            math_thread = NULL;
            g_dbus_connection_emit_signal(spRobot_connection,
                SPMASTER_BUS_NAME,
                SPROBOT_OBJ_PATH,
                SPROBOT_INTERFACE,
                SIGNAL_SPROBOT_COMPUTATION_DONE,
                g_variant_new("(st)", SPROBOT_BUS_NAME, do_math_counts),
                &error);
            g_assert_no_error(error);
            //do_math_counts=0;
        }
    }

    actionBitMap = 0;
    return TRUE;
}

/** spRobot_stack (main thread).
 *  main_loop will call spRobot_loop periodically to check actionBitMap
 */
static int spRobot_stack(void)
{
    GSource *robot_source = NULL;
    guint   owner_id = 0;

    /* Parse introspection_xml and returns
     * a GDBusNodeInfo that can be used to
     * lookup interface information.
     * Note that this routine is using a
     * GMarkup-based parser that only accepts
     * a subset of valid XML documents */
    introspection_data = g_dbus_node_info_new_for_xml (introspection_xml, NULL);

    g_assert(introspection_data != NULL);

    /* Acquire "com.broadcom.spRobot" on the G_BUS_TYPE_SYSTEM,
     * and calls on_name_acquired and on_name_lost when
     * the name is acquired respectively lost.
     * Callbacks will be invoked in the thread-default main
     * context of the thread you are calling this function from */
    owner_id = g_bus_own_name (G_BUS_TYPE_SYSTEM,
            SPROBOT_NAME,
            G_BUS_NAME_OWNER_FLAGS_NONE,
            on_bus_acquired,
            on_name_acquired,
            on_name_lost,
            NULL,
            NULL);

    robot_source = g_timeout_source_new(SPTEST_DELAY);
    g_source_set_name (robot_source, "main loop timeour");
    g_source_set_callback(robot_source, (GSourceFunc)spRobot_loop,
            (gpointer)msgData, NULL);

    /* Attach robot source to the default context */
    g_source_attach (robot_source, NULL);

    /* Unref the robot source */
    g_source_unref (robot_source);

    /* Create a new GMainLoop structure */
    main_loop = g_main_loop_new (NULL, FALSE);

    /* Runs a main loop and perform actions */
    g_main_loop_run (main_loop);
   
    /* Quit the ping_loop before exit */
    if (ping_loop)
    {
        g_main_loop_quit (ping_loop);
        ping_loop = NULL;
    }

    /* Decrease the reference count on a GMainLoop
     * object by one. If the result is zero,
     * free the loop and free all associated memory */
    g_main_loop_unref (main_loop);

    /* Unref ping thread */
    if (ping_thread)
    {
        g_thread_unref (ping_thread);
        ping_thread = NULL;
    }

    /* Stop owning a name */
    g_bus_unown_name (owner_id);

    /* Decrease the reference count of introspection_data.
     * When its reference count drops to 0, the memory used is freed */
    g_dbus_node_info_unref (introspection_data);

    return 0;
}

static int spRobot_init(void)
{
    /* Ignore broken pipes */
    signal(SIGPIPE, SIG_IGN);
    actionBitMap = 0;

    /* get my container name */
    if (getContainerName(containerName) != 0)
        return -1;

    // allocate resources for message
    msgData = (char *)malloc(sizeof(char) * 1024);

    if (msgData == NULL)
        return -1;

    bzero(msgData, 1024);
    return 0;
}

static void spRobot_exit(void)
{
    free(msgData);
    printf("%s: [%s]\n", appName, __func__);
}

int main(int argc __attribute__((unused)), char **argv)
{
    int rv = 0;

    snprintf(appName, sizeof(appName)-1, "%s", argv[0]);

    rv = spRobot_init();

    if (!rv)
    {
        /* spRobot main loop */
        rv = spRobot_stack();
    }

    /* clean allocated resources */
    spRobot_exit();

    return rv;
}

