/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#include "cms_msg_modsw.h"
#include "cms_util.h"
#include "bas_openplat.h"
#include "lcm.h"

void *openplatClientMsgHandle = NULL;
SINT32 maxFd=-1;
SINT32 openplatClientFd=-1;
/* this point to a cms message with LcmGetTblFromDbResponse body and content */
void *gLbMsg=NULL;
extern int gReqSequenceNumber;

void exit_handler(void)
{
   cmsMsg_cleanup(&openplatClientMsgHandle);
}

void process_eu_state_change_event(const CmsMsgHeader *msg)
{
   if (msg->dataLength < sizeof(EuStateChangedMsgBody))
   {
      cmsLog_error("eu state change dataLength %u too small", msg->dataLength);
      return;
   }

   EuStateChangedMsgBody *body = (EuStateChangedMsgBody *)(msg+1);

   opsClient_sendEUStateChangeEvent(body->name, body->reason, body->time);
}

void process_du_exceed_event(const CmsMsgHeader *msg)
{
   if (msg->dataLength < sizeof(DUExceedEventMsgBody))
   {
      cmsLog_error("du exceed event dataLength %u too small", msg->dataLength);
      return;
   }

   DUExceedEventMsgBody *body = (DUExceedEventMsgBody *)(msg+1);

   opsClient_sendDUExceedEvent(body->duMaxNum);
}

/* if everything looks good, just store this message locally for this client to process later */
void process_lb_response(const CmsMsgHeader *msg)
{
   int msgSize = 0;

   if (msg->sequenceNumber == gReqSequenceNumber)
   {
      LcmGetTblFromDbResponse *resp;
      unsigned long long requiredSize;

      if (msg->dataLength < sizeof(LcmGetTblFromDbResponse))
      {
         cmsLog_error("lb response dataLength %u too small", msg->dataLength);
         return;
      }

      resp = (LcmGetTblFromDbResponse *)(msg + 1);

      requiredSize = sizeof(LcmGetTblFromDbResponse) 
                   + ((unsigned long long)resp->numberOfEEentries * sizeof(lcm_ee_entry_t))
                   + ((unsigned long long)resp->numberOfDUentries * sizeof(lcm_du_entry_t))
                   + ((unsigned long long)resp->numberOfEUentries * sizeof(lcm_eu_entry_t));

      if (requiredSize > 0xFFFFFFFFULL || msg->dataLength < (UINT32)requiredSize)
      {
         cmsLog_error("lb response payload too small for declared entries");
         return;
      }

      msgSize = sizeof(CmsMsgHeader) + msg->dataLength;
      cmsMem_free(gLbMsg);
      gLbMsg = cmsMem_alloc(msgSize,ALLOC_ZEROIZE);
      if (gLbMsg != NULL)
      {
         memcpy(gLbMsg,msg,msgSize);
      }
      else
      {
         cmsLog_error("cannot allocate gLbMsg");
      }
   }   
}

/* system init: mainly setup CMS messaging capability */
BcmRet opsClient_sys_init(int argc, char **argv)
{
   BcmRet ret = BCMRET_SUCCESS;
   UINT32 timeoutMs = 3000; /* 3 secs */
   
   
   ret = cmsMsg_initOnBusWithTimeout(EID_BAS_CLIENT_OPENPLAT, 0 , OPENPLAT_MSG_BUS,
                                     timeoutMs,&openplatClientMsgHandle);

   return ret;
}


/* this loops handle events */
int opsClient_mainLoop()
{
   BcmRet ret = BCMRET_SUCCESS;
   CmsMsgHeader *msg = NULL;
   int rv = 0;
   fd_set readFd;
   
   FD_ZERO(&readFd);
   ret =  cmsMsg_getEventHandle(openplatClientMsgHandle, &openplatClientFd);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("cannot get event handle for openplatClientMsgHandle, ret %d", ret);
   }
   FD_SET(openplatClientFd, &readFd);
   UPDATE_MAXFD(openplatClientFd);

   while (1)
   {
      rv = select(maxFd+1, &readFd, NULL, NULL, NULL);      
      if (rv < 0)
      {
         // we shouldn't be getting any signals, so just quit.
         cmsLog_error("openplatClient select returned %d errno=%d", rv, errno);
         return -1;
      }
      if (rv == 0)
      {
         // we did not set a timeout, so a return of 0 means something wrong.
         cmsLog_error("openplatClient select returned 0.  Just exit.");
         return -2;
      }
      if (FD_ISSET(openplatClientFd, &readFd))
      {
         ret = cmsMsg_receiveWithTimeout(openplatClientMsgHandle, &msg, 1000);
         if (ret == BCMRET_SUCCESS)
         {
            switch((UINT32)msg->type)
            {
            case CMS_MSG_EU_STATE_CHANGE_EVENT:
               process_eu_state_change_event(msg);
               break;

            case CMS_MSG_DU_MAX_EXCEED_EVENT:
               process_du_exceed_event(msg);
               break;
               
            case CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST:
               if (msg->flags_response == 1)
               {
                  process_lb_response(msg);
               }
               break;
               
            default:
               printf("opsClient_mainLoop(): receiving unsupported message %x\n",msg->type);
               break;
            }
            CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
         }
      }
   }
   return rv;
}

int opsClient_sys_main()
{
   int rv;
   
   rv = opsClient_mainLoop();

   cmsLog_debug("exiting with rv<%d>", rv);

   cmsMsg_cleanup(&openplatClientMsgHandle);
   cmsLog_cleanup();

   return rv;
}
