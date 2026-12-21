/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/
#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_util.h"
#include <signal.h>
#include "bas_tr143.h"

extern BAS_ClientHandle client;
void *msgHandle = NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;

void exit_handler(void)
{
   tr143_client_stop();

   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();
   cmsMdm_cleanup();
}

BcmRet tr143_sys_init(int argc, char **argv)
{
   CmsEntityId entityId = EID_BAS_CLIENT_TR143;
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmRet ret = BCMRET_SUCCESS;
   MdmInitConfig mdmConfig;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
   char cmd[32];

   cmsLog_initWithName(entityId, argv[0]);

   while ((c = getopt(argc, argv, "v:m:")) != -1)
   {
      switch(c)
      {
       case 'v':
       {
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
          useConfiguredLogLevel = FALSE;
          break;
       }

       case 'm':
         shmId = atoi(optarg);
         break;

       default:
          break;
      }
   }

   if (useConfiguredLogLevel)
   {
      cmsLog_setLevel(logLevel);
   }

   /* Ignore broken pipes */
   signal(SIGPIPE, SIG_IGN);

   if (setsid() == -1)
   {
      cmsLog_error("Could not detach from terminal");
   }
   else
   {
      cmsLog_debug("Detached from terminal");
   }

   if ((ret = cmsMsg_initWithFlags(entityId, 0,
                                   &msgHandle)) != BCMRET_SUCCESS)
   {
      cmsLog_error("msg initialization failed, ret<%d>", ret);
      cmsLog_cleanup();
      return ret;
   }

   if (shmId == UNINITIALIZED_SHM_ID)
   {
      UINT32 timeoutMs=5000;
      BcmRet r2;
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = entityId;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      r2 = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);

      if (r2 == BCMRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId from smd (r2=%d)!", r2);
      }
      else
      {
         shmId = (SINT32) r2;
      }

      cmsLog_debug("got smdId=%d", shmId);
   }

   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.eid = EID_BAS_CLIENT_TR143;
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
   mdmConfig.lockKeyOffset = SYSMGMT_KEY_OFFSET;   

   snprintf(cmd, sizeof(cmd), "mkdir -p %s", BAS_TR143_HISTORY_DIR);
   system(cmd);

   if ((ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle,
                                    &shmId)) != BCMRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init failed, ret=%d", ret);
      cmsMsg_cleanup(&msgHandle);
      cmsLog_cleanup();
   }

   return ret;
}
