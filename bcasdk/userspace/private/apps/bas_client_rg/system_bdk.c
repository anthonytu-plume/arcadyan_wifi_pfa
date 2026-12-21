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
#include <signal.h>
#include <errno.h>
#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_zbus_intf.h"
#include "bas_rg.h"

extern BAS_ClientHandle client;
void *rgMsgHandle = NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;
fd_set readFdsMaster;
SINT32 rgFd=-1;
SINT32 maxFd=-1;

static BcmRet updateBasdStatus(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode);
static BcmRet updateBasClientStatus(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode);

static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive)
{
   CmsMsgHeader *msg = NULL;
   void *msgBuf = NULL;
   CmsRet ret;

   msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = EID_BAS_CLIENT_RG_BDK;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   /* coverity[tainted_data] Coverity is worried about dataLength, but it is 0, and cmsMsg_sendAndGetReply sanity checks it */
   ret = cmsMsg_sendAndGetReply(rgMsgHandle, msg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("%s_EVENT_INTEREST for 0x%x failed, ret=%d", (positive) ? "REGISTER" : "UNREGISTER", msgType, ret);
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   return;
}

void exit_handler(void)
{
   rg_client_stop();

   cmsMdm_cleanup();
   cmsMsg_cleanup(&rgMsgHandle);
   cmsLog_cleanup();
   exit(0);
}

int processCmsMsg(void)
{
   CmsEntityId myEid;
   CmsMsgHeader *msg=NULL;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   myEid = cmsMsg_getHandleEid(rgMsgHandle);

   ret = (BcmRet) cmsMsg_receive(rgMsgHandle, &msg);

   if (ret == BCMRET_TIMED_OUT)
   {
      cmsLog_notice("msg receive timeout");
      return ret;
   }
   else if (ret == BCMRET_DISCONNECTED)
   {
      exit_handler();
   }
   else if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("msg receive failed, ret=%d", ret);
      return ret;
   }

   cmsLog_debug("[eid=%" PRIx64 "] got type=0x%x src=%" PRIx64 " dst=%" PRIx64 " wordData=%d",
                myEid, msg->type, msg->src, msg->dst, msg->wordData);

   if (msg->dst == myEid)
   {
      switch(msg->type)
      {
      case CMS_MSG_SET_LOG_LEVEL:
          cmsLog_setLevel(msg->wordData);
          ret = cmsMsg_sendReply(rgMsgHandle, msg, (CmsRet)BCMRET_SUCCESS);
          if (ret != BCMRET_SUCCESS)
          {
              cmsLog_error("send response for msg 0x%x failed, ret=%d",
                           msg->type, ret);
          }
          break;
          
      case CMS_MSG_SET_LOG_DESTINATION:
          cmsLog_error("SET_LOG_DESTINATION not supported");
          ret = cmsMsg_sendReply(rgMsgHandle, msg, (CmsRet)BCMRET_INVALID_ARGUMENTS);
          if (ret != BCMRET_SUCCESS)
          {
              cmsLog_error("send response for msg 0x%x failed, ret=%d",
                           msg->type, ret);
          }       
          break;
          
      case CMS_MSG_APP_TERMINATED:
          {
              appTermiatedMsgBody *body = (appTermiatedMsgBody *) (msg + 1);
              if (body->eid == EID_BASD)
              {
                  updateBasdStatus(body->eid, body->sigNum, body->exitCode);
              }
              else
              {
                  updateBasClientStatus(body->eid, body->sigNum, body->exitCode);         
              }
              /* event message, there is no need to reply */
          }
          break;
          
      case CMS_MSG_TERMINATE:
          cmsLog_notice("got terminate msg!");

          /* cannot send this at this point because smd blocks and wait for the reply,
           * when an app is to be terminated.  This will be handled in smd instead.
           * registerInterestInEvent(CMS_MSG_APP_TERMINATED, FALSE);
           */
          ret = cmsMsg_sendReply(rgMsgHandle, msg, (CmsRet)BCMRET_SUCCESS);
          if (ret != BCMRET_SUCCESS)
          {
              cmsLog_error("send response for msg 0x%x failed, ret=%d",
                           msg->type, ret);
          }
          CMSMEM_FREE_BUF_AND_NULL_PTR(msg);            
          /* exiting app after clean up */
          exit_handler();
          break;
        
      default:
          break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return BCMRET_SUCCESS;   
}


BcmRet rg_sys_init(int argc, char **argv)
{
   CmsEntityId entityId = EID_BAS_CLIENT_RG_BDK;
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmRet ret = BCMRET_SUCCESS;
   MdmInitConfig mdmConfig;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;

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
                                   &rgMsgHandle)) != BCMRET_SUCCESS)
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

      r2 = cmsMsg_sendAndGetReplyWithTimeout(rgMsgHandle, &msg, timeoutMs);

      if (r2 == BCMRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId from smd (r2=%d)!", r2);
      }
      else
      {
         shmId = (SINT32) r2;
      }

      cmsLog_debug("got shmId=%d", shmId);
   }

   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.eid = EID_BAS_CLIENT_RG_BDK;
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
   mdmConfig.lockKeyOffset = SYSMGMT_KEY_OFFSET;

   if ((ret = cmsMdm_initWithConfig(&mdmConfig, rgMsgHandle,
                                    &shmId)) != BCMRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init failed, ret=%d", ret);
      cmsMsg_cleanup(&rgMsgHandle);
      cmsLog_cleanup();
   }
   registerInterestInEvent(CMS_MSG_APP_TERMINATED, TRUE);
   return ret;
}

int rgMessageLoop(void)
{
   BcmRet ret = BCMRET_SUCCESS;
   int rv, i;
   fd_set readFds;
   
   FD_ZERO(&readFdsMaster);
   ret =  cmsMsg_getEventHandle(rgMsgHandle, &rgFd);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("cannot get event handle for bas rg client, ret %d", ret);
   }
   FD_SET(rgFd, &readFdsMaster);
   UPDATE_MAXFD(rgFd);

   while (1)
   {
      /* set our bit masks according to the master */
      readFds = readFdsMaster;

      /* wait for one or more fds to become ready */
      rv = select(maxFd+1, &readFds, NULL, NULL, NULL);
      if (rv < 0)
      {
         // we shouldn't be getting any signals, so just quit.
         bcmuLog_error("select returned %d errno=%d", rv, errno);
         return -1;
      }
      if (rv == 0)
      {
         // we did not set a timeout, so a return of 0 means something wrong.
         bcmuLog_error("select returned 0.  Just exit.");
         return -2;
      }

      // rc > 0, look through fds
      for (i = 0; i < maxFd+1; i++)
      {
         if (!FD_ISSET(i, &readFds))
         {
            continue;
         }
         else
         {
            if (i == rgFd)
            {
               processCmsMsg();
            }
            else
            {
               bcmuLog_error("Unknown error %d on fd %i", ret, i);
            }
         }
      }
   }
   return 0;
}

/* rg_client has access to the MDM, it will update these parameters for basd's status
 */
static BcmRet updateBasdStatus(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode)
{
   BcmRet bcmRet=BCMRET_SUCCESS;
   char dateTimeBuf[BUFLEN_64];   
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   BasdCfgObject *basdObj = NULL;
   BasHistoryObject *basdHistoryObj = NULL;
   char signalReason[BUFLEN_1024] = {0};
   char status[BUFLEN_128] = {0};
   char timeChange[BUFLEN_64] = {0};
   
   const CmsEntityInfo *eInfo = cmsEid_getEntityInfo(eid);
   if (eInfo == NULL)
   {
       return bcmRet;
   }

   snprintf(signalReason,sizeof(signalReason)-1,"Signal %d received, exitCode %d",sigNum,exitCode);
   snprintf(status,sizeof(status)-1,MDMVS_IDLE);
   cmsTms_getXSIDateTime(0, dateTimeBuf, sizeof(dateTimeBuf));
   snprintf(timeChange,sizeof(timeChange)-1,dateTimeBuf);      

   bcmRet = cmsObj_get(MDMOID_BASD_CFG, &iidStack, 0, (void**)&basdObj);
   if (bcmRet != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed to get basdcfg object, ret %d\n", bcmRet);
   }
   else
   {
      if (basdObj->restarting)
      {
          /* clear the restart flag */
          basdObj->restarting = 0;
      }
      else
      {
          CMSMEM_REPLACE_STRING(basdObj->status, status);
          CMSMEM_REPLACE_STRING(basdObj->lastChange, timeChange);
          if (!basdObj->enable)
          {
              CMSMEM_REPLACE_STRING(basdObj->statusChangeReason,"Adminstratively stopped");
          }
          else
          {
              /* alarm bas-p only when there is an anomaly-- not the normal admin up/down/restart  */
              rg_client_sendBasdStoppedEvent(sigNum, exitCode);
              CMSMEM_REPLACE_STRING(basdObj->statusChangeReason, signalReason);
          }
      }
      /* setting read only parameters */
      bcmRet = cmsObj_setFlags(basdObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
      if (bcmRet != BCMRET_SUCCESS)
      {
     bcmuLog_error("Failed to set status for app name %s\n", eInfo->name);
      }
      cmsObj_free((void**)&basdObj);
     
      /* now we have to store the anamoly history */
      INIT_INSTANCE_ID_STACK(&iidStack);
      bcmRet = cmsObj_addInstance(MDMOID_BAS_HISTORY, &iidStack);
      if (bcmRet != BCMRET_SUCCESS)
      {
     bcmuLog_error("Failed to add basd anomaly instance\n");       
      }
      else
      {
         bcmRet = cmsObj_get(MDMOID_BAS_HISTORY, &iidStack, OGF_NO_VALUE_UPDATE, (void**)&basdHistoryObj);
         if (bcmRet != BCMRET_SUCCESS)
         {
            bcmuLog_error("Failed to get anamoly instance %x\n",bcmRet);
         }
         else
         {
           CMSMEM_REPLACE_STRING(basdHistoryObj->status, status);
           CMSMEM_REPLACE_STRING(basdHistoryObj->lastChange, timeChange);
           CMSMEM_REPLACE_STRING(basdHistoryObj->statusChangeReason, signalReason);
           bcmRet = cmsObj_setFlags(basdHistoryObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
           if (bcmRet != BCMRET_SUCCESS)
           {
              bcmuLog_error("Failed to set basd anomaly instance\n");
           }
           cmsObj_free((void**)&basdHistoryObj);
         }
      } 
   }
   return bcmRet;
}

/* rg_client has access to the MDM, it will update these parameters for clients or basd:
 * 1. "Device.X_BROADCOM_COM_BasClients.{i}.Status"
 * 2. "Device.X_BROADCOM_COM_BasClients.{i}.Lastchange"
 * 3. "Device.X_BROADCOM_COM_BasClients.{i}.StatusChangeReason"
 */
static BcmRet updateBasClientStatus(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode)
{
   BcmRet bcmRet=BCMRET_SUCCESS;
   bool found=FALSE;
   char dateTimeBuf[BUFLEN_64];   
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   BasClientObject *basClientObj = NULL;
   BasClientHistoryObject *basClientHistoryObj = NULL;
   char signalReason[BUFLEN_1024] = {0};
   char status[BUFLEN_128] = {0};
   char timeChange[BUFLEN_64] = {0};
   const CmsEntityInfo *eInfo = cmsEid_getEntityInfo(eid);

   if (eInfo == NULL)
   {
       return bcmRet;
   }
   
   snprintf(signalReason,sizeof(signalReason)-1,"Signal %d received, exitCode %d",sigNum,exitCode);
   snprintf(status,sizeof(status)-1,MDMVS_IDLE);
   cmsTms_getXSIDateTime(0, dateTimeBuf, sizeof(dateTimeBuf));
   snprintf(timeChange,sizeof(timeChange)-1,dateTimeBuf);      

   /* go through the clients in MDM */
   while (!found && (cmsObj_getNextFlags(MDMOID_BAS_CLIENT, &iidStack, 0, (void**)&basClientObj) == CMSRET_SUCCESS))
   {
       if (IS_EMPTY_STRING(basClientObj->exeName))
       {
           /* this is not possible, but CDrouter profile test just blindly adds the entry, and then delete it
              without setting the parameters properly.  We just ignore the entry */
           cmsObj_free((void**)&basClientObj);           
           continue;
       }
       if (strcmp(basClientObj->exeName, eInfo->name) == 0)
       {
          /* found the client */
          found = TRUE;
          if (basClientObj->restarting)
          {
             /* clear the restart flag */
             basClientObj->restarting = 0;
          } 
          else
          {
             CMSMEM_REPLACE_STRING(basClientObj->status, status);
             CMSMEM_REPLACE_STRING(basClientObj->lastChange, timeChange);
             if (!basClientObj->enable)
             {
                CMSMEM_REPLACE_STRING(basClientObj->statusChangeReason,"Adminstratively stopped" );
             }
             else
             {
                /* if not admined down, it probably crashed */
                rg_client_sendClientStoppedEvent(eInfo->name, sigNum, exitCode);
            CMSMEM_REPLACE_STRING(basClientObj->statusChangeReason,signalReason);
             }
          }
          /* setting read only parameters */
          bcmRet = cmsObj_setFlags(basClientObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
          if (bcmRet != BCMRET_SUCCESS)
          {
             bcmuLog_error("Failed to set status for app name %s\n", eInfo->name);
          }
          /* only critical status change is logged in the history:
           * admin up, down, restart will not be logged.   
           */
          bcmRet = cmsObj_addInstance(MDMOID_BAS_CLIENT_HISTORY, &iidStack);
          if (bcmRet != BCMRET_SUCCESS)
          {
             bcmuLog_error("Failed to add bas client anomaly instance\n");     
          }
          else
          {
             bcmRet = cmsObj_get(MDMOID_BAS_CLIENT_HISTORY, &iidStack, OGF_NO_VALUE_UPDATE, (void**)&basClientHistoryObj);
             if (bcmRet != BCMRET_SUCCESS)
             {
                bcmuLog_error("Failed to get bas client history instance, bcmRet %x\n",bcmRet);
             }
             else
             {
                 CMSMEM_REPLACE_STRING(basClientHistoryObj->status, status);
                 CMSMEM_REPLACE_STRING(basClientHistoryObj->lastChange, timeChange);
                 CMSMEM_REPLACE_STRING(basClientHistoryObj->statusChangeReason, signalReason);
                 bcmRet = cmsObj_setFlags(basClientHistoryObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
                 if (bcmRet != BCMRET_SUCCESS)
                 {
                    bcmuLog_error("Failed to set bas client anomaly instance, bcmRet %x\n",bcmRet);
                 }
                 cmsObj_free((void**)&basClientHistoryObj);
             }
          }
       } /* bas client found */
       cmsObj_free((void**)&basClientObj);
   } /* client loop */
   return bcmRet;
} /* bas client update */
