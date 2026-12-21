/******************************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2023:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ************************************************************************/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>

#include "cms_util.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "mdm_cli.h"
#include "cms_cli.h"


/*
 * In the standard CMS/BDK distribution, the gateway can be accessed via
 * serial port (consoled), ssh, or telnet.  These 3 access methods would
 * authenticate the user using the CMS/BDK user database of admin, support, or
 * user, and if authentication was successful, drop the user into the "CMS CLI",
 * which has many useful configuration and debug commands.
 *
 * However, some customers may want to customize their platform to not use
 * the CMS/BDK consoled, sshd, or telnetd.  For example, they may want to use a
 * vanilla sshd that authenticates the user using the system /etc/passwd,
 * ssh keys, or some other customer defined mechanism.  If they do this,
 * once the user is authenticated, the user will drop into the busybox shell (or
 * whatever shell is configured in /etc/passwd).  At this point, if the user
 * still wants to use the CMS CLI, they can just type "cmscli".
 *
 * Another way to think about it: cmscli is just the CLI portion of
 * consoled, sshd, and telnet.  cmscli does not do authentication nor does it
 * implement any network access protocol.
 */


/* file local vars */
static void *msgHandle=NULL;


static void usage(char *progName)
{
   printf("usage: %s [-v num] [-a] \n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
   printf("       a: authenticate user before entering CMS CLI\n");
}


SINT32 main(SINT32 argc, char *argv[])
{
   SINT32 c, logLevelNum;
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
   CmsRet ret;
   UBOOL8 authenticate = FALSE;

   cmsLog_initWithName(EID_CMSCLI, argv[0]);

   /* update cli lib with the application data */
   cmsCli_setAppData("cmscli", NULL, NULL, 0);

   /*
    * block SIGINT because user might press control-c to stop
    * a ping command or something.
    */
   signal(SIGINT, SIG_IGN);


   while ((c = getopt(argc, argv, "v:a")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = LOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = LOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = LOG_LEVEL_DEBUG;
         }
         cmsLog_setLevel(logLevel);
         break;

      case 'a':
         authenticate = TRUE;
         break;

      default:
         cmsLog_error("bad arguments, exit");
         usage(argv[0]);
         cmsLog_cleanup();
         exit(-1);
      }
   }

   /* Try to connect to smd (main control app of CMS/BDK sysmgmt) */
   if ((ret = cmsMsg_initWithFlags(EID_CMSCLI, EIF_MULTIPLE_INSTANCES, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not connect to CMS smd (ret=%d)", ret);
      exit(-1);
   }

   if (!authenticate)
   {
      printf("Requesting Shared Memory ID (shmId)...\n");
      fflush(stdout);
   }
   
   {
      UINT32 timeoutMs=5000;
      CmsRet r2;
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_CMSCLI;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      r2 = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);
      if (r2 == CMSRET_TIMED_OUT)  /* assumes shmId is never 9809, which is value of CMSRET_TIMED_OUT */
      {
         cmsLog_error("could not get shmId from smd (r2=%d)", r2);
         cmsMsg_cleanup(&msgHandle);
         exit(-1);
      }

      shmId = (SINT32) r2;
   }

   if (!authenticate)
   {
      printf("Attaching to shmId %d...\n", shmId);
      fflush(stdout);
   }
   // This app shares consoled's access bit since they are very similar.
   if ((ret = cmsMdm_initWithAcc(EID_CMSCLI, NDA_ACCESS_CONSOLED, msgHandle, &shmId)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not initialize mdm, ret=%d", ret);
      cmsMsg_cleanup(&msgHandle);
      cmsLog_cleanup();
      exit(-1);
   }

   if (authenticate)
   {
      /* Authenticate user before entering CMS CLI */
      cmsCli_printWelcomeBanner();
      
      if (cmsCli_authenticate(NETWORK_ACCESS_LAN_SIDE, 0) != CMSRET_SUCCESS)
      {
         printf("Authentication failed or timed out.\n");
         cmsMdm_cleanup();
         cmsMsg_cleanup(&msgHandle);
         cmsLog_cleanup();
         exit(-1);
      }
      cmsCli_setAppData("cmscli", NULL, NULL, 0);
      cmsCli_setPrompt(" >");
   }
   else
   {
      printf("attached to shmId %d!\n\n", shmId);

      cmsCli_setAppData("cmscli", NULL, NULL, 0);
      cmsCli_setPrompt("cmscli>");
      /* No authentication required, set admin permission directly */
      cmsCli_setPermAdmin();
   }

   printf("\n\nEntering CMS CLI:\n");
   cmsCli_run(msgHandle, 0);


   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   return 0;
}
