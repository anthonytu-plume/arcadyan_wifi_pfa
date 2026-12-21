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

#include <stdio.h>
#include <unistd.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "openplat.h"

#include "proxy_zbus.h"

static SINT32 shmId=UNINITIALIZED_SHM_ID;
void *msgHandle=NULL;


static void usage(char *progName)
{
   printf("usage: %s [-v num] [-m shmId] \n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
   printf("       m: shared memory id, -1 if standalone or not using shared mem.\n");
   return;
}

static SINT32 proxy_main()
{
   int rv = 0;
   int msgFd=0;
   CompMdProcessMsgConfig msgConfig;

   cmsMsg_getEventHandle(msgHandle, &msgFd);

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = msgHandle;
   msgConfig.shmIdPtr = &shmId;

   bcmuLog_notice("going into D-Bus mainLoop with shmId %d", shmId);

   rv = proxy_mainLoop(msgFd, (void *) &msgConfig);

   bcmuLog_debug("exiting with rv=%d", rv);

   cmsMsg_cleanup(&msgHandle);

   cmsLog_cleanup();

   return rv;
}

int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   MdmInitConfig mdmConfig;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   while ((c = getopt(argc, argv, "v:m:")) != -1)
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
         useConfiguredLogLevel = FALSE;
         break;

      case 'm':
         shmId = atoi(optarg);
         break;

      default:
         usage(argv[0]);
         bcmuLog_error("bad arguments <%c>, exit", c);
         exit(-1);
      }
   }

   if (useConfiguredLogLevel)
   {
      bcmuLog_setLevel(logLevel);
   }

   cmsMsg_initOnBus(EID_TR69_PROXY, 0, TR69_MSG_BUS, &msgHandle);

   if (shmId == UNINITIALIZED_SHM_ID)
   {
      UINT32 timeoutMs=5000;
      CmsRet r2;
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_TR69_PROXY;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      r2 = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);
      if (r2 == CMSRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId from smd (r2=%d)!", r2);
      }
      else
      {
         shmId = (SINT32) r2;
      }

      bcmuLog_debug("got smdId=%d", shmId);
   }

   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.eid = EID_TR69_PROXY;
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_TR69;
   mdmConfig.lockKeyOffset = TR69_KEY_OFFSET;
   if ((r = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId)) !=
        BCMRET_SUCCESS)
   {
      bcmuLog_error("cmsMdm_initWithConfig failed, ret<%d>", r);
      cmsMsg_cleanup(&msgHandle);
      cmsLog_cleanup();
      return r;
   }

   r = proxy_main();

   return r;
}
