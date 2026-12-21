/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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


/*!\file sysdircli.c
 * \brief CLI interface to the system directory server (sys_directory).
 */

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "framework_cli.h"


/* forward declarations */
static SINT32 sysdir_cli_main();
static void processDumpKeyValues(char *cmdLine);
static void processDumpNamespaces(char *cmdLine);
static void processDumpMdmOwners(char *cmdLine);
static void processDumpInterfaces(char *cmdLine);

static CLI_CMD_ITEM cliCmdTableSysdir[] = {
   { "dumpKeyValues", "dump the key-value table",  processDumpKeyValues },
   { "dumpNamespaces", "dump the namespace table",  processDumpNamespaces },
   { "dumpMdmOwners", "dump the MDM owners table",  processDumpMdmOwners },
   { "dumpInterfaces", "dump the interface table",  processDumpInterfaces },
};


void *msgHandle=NULL;
CmsMsgHeader eventMsg = EMPTY_MSG_HEADER;


static void usage()
{
   printf("usage: sysdircli [-v num]\n");
   return;
}


int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         bcmuLog_setLevel(logLevel);
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   // Set the prompt in the CLI.
   frameworkCli_setPrompt(argv[0]);


   r = sysdir_cli_main();
   return r;
}


/** This is the main loop of the sys_directory CLI.
 */
SINT32 sysdir_cli_main()
{
   CmsEntityId eid=EID_SYSDIRCLI;
   const char *busName=SYS_DIRECTORY_MSG_BUS;
   UINT32 timeoutMs=3000;
   BcmRet ret;

   // Connect to message bus.
   ret = (BcmRet) cmsMsg_initOnBusWithTimeout(eid, 0, busName, timeoutMs, &msgHandle);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not init connection to %s, ret=%d", busName, ret);
      return -1;
   }
   // fill in common parts of eventMsg.  It will be used in multiple places.
   eventMsg.type = CMS_MSG_DUMP_SYSDIR;
   eventMsg.src = EID_MDM_CLI;
   eventMsg.dst = EID_SYS_DIRECTORY;
   eventMsg.flags_event = 1;

   // Register my local commands
   frameworkCli_registerAppCmds(cliCmdTableSysdir,
                          sizeof(cliCmdTableSysdir)/sizeof(CLI_CMD_ITEM));


   printf("\n\nEntering sys_directory CLI:\n");
   while (frameworkCli_keepLooping())
   {
      frameworkCli_processCliInput();
   }
   return 0;
}

void processDumpKeyValues(char *cmdLine __attribute__((unused)))
{
   // Tell the main sys_directory app to dump the info
   eventMsg.wordData = PUBSUB_EVENT_KEY_VALUE;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processDumpNamespaces(char *cmdLine __attribute__((unused)))
{
   // Tell the main sys_directory app to dump the info
   eventMsg.wordData = PUBSUB_EVENT_NAMESPACE;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processDumpMdmOwners(char *cmdLine __attribute__((unused)))
{
   // Tell the main sys_directory app to dump the info
   eventMsg.wordData = PUBSUB_EVENT_MDM_OWNER;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processDumpInterfaces(char *cmdLine __attribute__((unused)))
{
   // Tell the main sys_directory app to dump the info
   eventMsg.wordData = PUBSUB_EVENT_INTERFACE;
   cmsMsg_send(msgHandle, &eventMsg);
}


