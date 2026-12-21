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

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/stat.h>
#include <errno.h>

#include <gio/gio.h>
#include <glib-unix.h>

#include "libwebsockets.h"

#include "log.h"
#include "config.h"
#include "server.h"
#include "protocol.h"
#include "client.h"
#include "targets.h"

#ifndef RUN_SIMULATION
#include "cms_util.h"
#include "cms_log.h"
#include "cms_linklist.h"
#include "beep.h"
#include "beep_common.h"
#include "modsw.h"
#endif

#if defined(SUPPORT_OPENPLAT)
#include "dbus_intf.h"
#include "zbus_strproto.h"
#endif   /* SUPPORT_OPENPLAT */

#define TIMEOUT_MS         100

#if defined(SUPPORT_OPENPLAT)

static void usage(char *progName)
{
   printf("usage: %s [-v num] \n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
   exit(1);
}

static void openplat_main_init(int argc, char *argv[])
{
   int c = 0, logLevelNum = 0;
   LOG_LEVEL logLevel = BBC_LOG_ERROR;

   bbcLog_info("===>Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
         case 'v':
            logLevelNum = atoi(optarg);

            switch (logLevelNum)
            {
               case 1:
                  logLevel = BBC_LOG_INFO;
                  break;
               case 2:
                  logLevel = BBC_LOG_DEBUG;
                  break;
               case 3:
                  logLevel = BBC_LOG_VERBOSE;
                  break;
               default:
                  logLevel = BBC_LOG_ERROR;
                  break;
            }

            bbc_log_set(logLevel);

            break;

         default:
            usage(argv[0]);
            bbcLog_error("bad arguments, exit");
            exit(-1);
      }
   }
}

/** This is the main loop of the Broadcom Broadband Commander Service.
 */
static int openplat_main(void)
{
   int rv = 0;

   bbcLog_info("==>Entered:");

   bbcLog_info("going into D-Bus mainLoop with");

   zbus_init();

   rv = dbusIntf_mainLoop();

   bbcLog_info("exiting with rv=%d", rv);

   return rv;
}

#endif   /* SUPPORT_OPENPLAT */

int main(int argc, char *argv[])
{
   char bbcdWorkDir[BUFLEN_128];

#if defined(SUPPORT_OPENPLAT)

   openplat_main_init(argc, argv);

#endif   /* SUPPORT_OPENPLAT */

#ifdef RUN_SIMULATION
   sprintf(bbcdWorkDir, "%s", BBCD_WORK_DIR);
#else
   {
      const char *dataDirName;

      beepParam_getPersistentDirName(&dataDirName);
      sprintf(bbcdWorkDir, "%s%s/", dataDirName, BBCD_DIR);
   }
#endif

   if (mkdir(bbcdWorkDir, 0755) && (errno != EEXIST))
   {
      cmsLog_debug("  Warning: Failed to make work dir %s. errno=%d",
                   bbcdWorkDir, errno);
      return -1;
   }

   bbcLog_error("******************************************************************");
   bbcLog_error("* WARNING: bbcd is a demo tool and MUST NOT be enabled in        *");
   bbcLog_error("*          production environments due to security implications. *");
   bbcLog_error("******************************************************************");

   protocol_init();

   targets_init();

   if(0 != server_init())
   {
      cmsLog_debug("Failed to initialize BBCD server\n");
      return -1;
   }

#if defined(SUPPORT_OPENPLAT)

   openplat_main();

#endif   /* SUPPORT_OPENPLAT */

   client_exit();
   server_exit();

   return 0;
}
