/***********************************************************************
 *
 *  Copyright (c) 2006-2007  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2006:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/


#include <time.h>
#include "cms.h"
#include "bdk.h"
#include "cms_mem.h"
#include "cms_msg.h"
#include "cms_log.h"
#include "cms_fil.h"
#include "cms_tms.h"
#include "oal.h"
#include "bcm_fsutils.h"


static inline void dumpCmsMsgInfo(CmsMsgHeader *msg)
{
   if(msg)
   {
      cmsLog_error("src=0x%" PRIx64 ", dst=0x%" PRIx64 ", type=0x%x, %s, wordData=%d, dataLength=%d",
                  msg->src,
                  msg->dst,
                  msg->type,
                  msg->flags_event? "event": (msg->flags_request? "request" : "response"),
                  msg->wordData,
                  msg->dataLength);
   }
}

/* message API functions go here */

CmsRet cmsMsg_initOnBusWithTimeout(CmsEntityId eid, UINT32 flags, const char *busName,
                        UINT32 timeoutMs,
                        void **msgHandle)
{
   CmsRet ret;
   int tries = 0;
   int max_tries = timeoutMs / CMS_INIT_ON_BUS_RETRY_TIMEOUT_MS;

   if ((busName == NULL) || (msgHandle == NULL))
   {
      cmsLog_error("NULL input args %p/%p", busName, msgHandle);
      return CMSRET_INVALID_ARGUMENTS;
   }

   do
   {
      cmsLog_notice("EID=0x%" PRIx64 " connecting to %s, flags=0x%x tries=%d/%d",
                    eid, busName, flags, tries, max_tries);
      ret = oalMsg_initClientSockets(eid, flags, busName, msgHandle);
      if (ret == CMSRET_SUCCESS)
      {
         return ret;
      }

      if (tries < max_tries)  // don't sleep if there are no more tries
      {
         struct timespec ts;
         ts.tv_sec = 0;
         ts.tv_nsec = CMS_INIT_ON_BUS_RETRY_TIMEOUT_MS * 1000000;  // 200ms
         nanosleep(&ts, NULL);
         tries++;
      }
   } while (tries < max_tries);

   if (bcmUtl_isShutdownInProgress())
   {
      return CMSRET_FAIL_REBOOT_REQUIRED;
   }
   else
   {
      cmsLog_error("EID=0x%" PRIx64 " could not connect to %s, flags=0x%x tries=%d/%d",
                    eid, busName, flags, tries, max_tries);
      return CMSRET_INTERNAL_ERROR;
   }
}

CmsRet cmsMsg_initOnBus(CmsEntityId eid, UINT32 flags, const char *busName,
                        void **msgHandle)
{
   return (cmsMsg_initOnBusWithTimeout(eid, flags, busName, 0, msgHandle));
}

CmsRet cmsMsg_initWithFlags(CmsEntityId eid, UINT32 flags, void **msgHandle)
{
   if (msgHandle == NULL)
   {
      cmsLog_error("msgHandle is NULL!");
      return CMSRET_INVALID_ARGUMENTS;
   }

   return cmsMsg_initOnBus(eid, flags, SMD_MESSAGE_ADDR, msgHandle);
}

CmsRet cmsMsg_init(CmsEntityId eid, void **msgHandle)
{
   const CmsEntityInfo *eInfo;

   if (msgHandle == NULL)
   {
      cmsLog_error("msgHandle is NULL!");
      return CMSRET_INVALID_ARGUMENTS;
   }

   if ((eInfo = cmsEid_getEntityInfo(eid)) == NULL)
   {
      cmsLog_error("Invalid eid 0x%" PRIx64, eid);
      return CMSRET_INVALID_ARGUMENTS;
   }

   return cmsMsg_initWithFlags(eid,
                         eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS),
                         msgHandle);
}

CmsRet cmsMsg_setBusManager(void *msgHandle, CmsEntityId eid)
{
   CmsMsgHeader msg=EMPTY_MSG_HEADER;
   CmsRet ret;

   cmsLog_notice("Setting eid=0x%" PRIx64 " as bus manager", eid);
   msg.type = CMS_MSG_SET_BUS_MANAGER;
   msg.src = eid;
   msg.dst = EID_BCM_MSGD;
   msg.flags_event = 1;
   ret = cmsMsg_send(msgHandle, &msg);
   if (ret == CMSRET_SUCCESS)
   {
      cmsLog_debug("done, success!");
   }
   else
   {
      cmsLog_error("Could not send SET_BUS_MANAGER msg! ret=%d", ret);
   }
   return ret;
}

void cmsMsg_cleanup(void **msgHandle)
{
   CmsMsgHandle *handle;

   if (msgHandle == NULL)
      return;

   handle = (CmsMsgHandle *) *msgHandle;
   if (handle == NULL)
      return;

   return oalMsg_cleanup(msgHandle);
}

CmsRet cmsMsg_send(void *msgHandle, const CmsMsgHeader *buf)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) msgHandle;

   if ((msgHandle == NULL) || (buf == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, buf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   return oalMsg_send(handle->commFd, buf);
}

CmsRet cmsMsg_sendRequest(void *msgHandle, CmsMsgHeader *msg)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) msgHandle;

   if ((msgHandle == NULL) || (msg == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, msg);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (msg->flags_request != 1)
   {
      cmsLog_error("The flag_request must be set to 1");
      return CMSRET_INVALID_ARGUMENTS;
   }

   msg->flags_useResponseFd = 1;
   return oalMsg_send(handle->commFd, msg);
}

CmsRet cmsMsg_sendReply(void *msgHandle, const CmsMsgHeader *msg, CmsRet retCode)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) msgHandle;
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;

   if ((msgHandle == NULL) || (msg == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, msg);
      return CMSRET_INVALID_ARGUMENTS;
   }

   replyMsg.dst = msg->src;
   replyMsg.src = msg->dst;
   replyMsg.type = msg->type;

   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;
   replyMsg.flags_bounceIfNotRunning = msg->flags_bounceIfNotRunning;
   replyMsg.sequenceNumber = msg->sequenceNumber;
   /* do we want to copy any other flags? */

   replyMsg.wordData = retCode;

   return oalMsg_send(handle->commFd, &replyMsg);
}


static void updateReceiveTimeout(const CmsTimestamp *startTs, UINT32 *timeout)
{
   if (timeout != NULL)
   {
      CmsTimestamp nowTs;
      UINT32 dec;
      UINT32 min=10;  // decrement a min of 10ms per call to ensure decrease.

      cmsTms_get(&nowTs);
      dec = cmsTms_deltaInMilliSeconds(&nowTs, startTs);
      dec = (dec < min) ? min : dec;
      if (*timeout <= dec)
         *timeout = 1;  // avoid 0, which might mean block indefinately.
      else
         *timeout -= dec;
   }
   return;
}



static CmsRet getReplyBuf(CmsMsgHandle *msgHandle, const CmsMsgHeader *req,
                          CmsMsgHeader **replyBuf, UINT32 *timeout)
{
   CmsMsgHeader *replyMsg = NULL;
   UBOOL8 doReceive = TRUE;
   CmsMsgType sentType;
   CmsEntityId sentDst;
   CmsRet ret = CMSRET_SUCCESS;

   sentType = req->type;
   sentDst = req->dst;

   while (doReceive)
   {
      CmsTimestamp startTs;
      cmsTms_get(&startTs);

      ret = oalMsg_receive(msgHandle->responseFd, &replyMsg, timeout);
      if (ret != CMSRET_SUCCESS)
      {
         if ((timeout == NULL) ||
             ((timeout != NULL) && (ret != CMSRET_TIMED_OUT)))
         {
            if (!bcmUtl_isShutdownInProgress())
            {
               cmsLog_error("error during get of reply, ret=%d", ret);
            }
         }
         cmsMem_free(replyMsg);
         doReceive = FALSE;
      }
      else
      {
         if ((replyMsg->type == sentType) &&
             (replyMsg->src == sentDst) &&
             (replyMsg->flags_response))
         {
            if (*replyBuf != NULL)
            {
               // The legacy interface used to accept a caller-supplied fixed-size
               // buffer here and memcpy sizeof(CmsMsgHeader) + replyMsg->dataLength
               // bytes into it.  replyMsg->dataLength is asserted by the responding
               // peer on the bus and is not bounded by the caller's buffer size, so
               // that copy was an unbounded write into caller memory.  That legacy
               // path has been removed; only the safe allocation interface below
               // (address of a NULL pointer) is supported now.
               cmsLog_error("pre-allocated replyBuf interface is no longer supported, pass address of a NULL pointer instead");
               CMSMEM_FREE_BUF_AND_NULL_PTR(replyMsg);
               ret = CMSRET_INVALID_ARGUMENTS;
            }
            else
            {
               // This is the safe interface.  We give our allocated
               // response buffer to the caller.  Caller is responsible for
               // freeing it.
               *replyBuf = replyMsg;
            }
            doReceive = FALSE;
         }
         else
         {
            /* We got a mesage, but it was not the reply we were expecting.
             * Just discard it notify an error.
             */
            cmsLog_error("Not the msg we wanted (0x%x from 0x%" PRIx64 ")! Discard 0x%x from 0x%" PRIx64 " (%d/%d/%d)",
                         sentType, sentDst, replyMsg->type, replyMsg->src,
                         replyMsg->flags_request, replyMsg->flags_response,
                         replyMsg->flags_event);
            CMSMEM_FREE_BUF_AND_NULL_PTR(replyMsg);
            updateReceiveTimeout(&startTs, timeout);
         }
      }
   }

   return ret;
}

static CmsRet sendAndGetReply(CmsMsgHandle *msgHandle, const CmsMsgHeader *buf, UINT32 *timeout)
{
   CmsMsgHeader *replyMsg = NULL;
   CmsRet ret;

   ret = oalMsg_send(msgHandle->commFd, buf);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   ret = getReplyBuf(msgHandle, buf, &replyMsg, timeout);
   if (ret == CMSRET_SUCCESS)
   {
       ret = replyMsg->wordData;
       CMSMEM_FREE_BUF_AND_NULL_PTR(replyMsg);
   }

   return ret;
}

static CmsRet sendAndGetReplyBuf(CmsMsgHandle *msgHandle, const CmsMsgHeader *req,
                                CmsMsgHeader **replyBuf, UINT32 *timeout)
{
   CmsRet ret;

   ret = oalMsg_send(msgHandle->commFd, req);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   ret = getReplyBuf(msgHandle, req, replyBuf, timeout);

   return ret;
}


CmsRet cmsMsg_sendAndGetReply(void *msgHandle, CmsMsgHeader *buf)
{
   if ((msgHandle == NULL) || (buf == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, buf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (buf->flags_request != 1)
   {
       cmsLog_error("The message must be a cms request!");
       return CMSRET_INVALID_ARGUMENTS;
   }

   buf->flags_useResponseFd = 1;
   return sendAndGetReply((CmsMsgHandle *)msgHandle, buf, NULL);
}


CmsRet cmsMsg_sendAndGetReplyWithTimeout(void *msgHandle,
                                         CmsMsgHeader *buf,
                                         UINT32 timeoutMilliSeconds)
{
   UINT32 timeout = timeoutMilliSeconds;

   if ((msgHandle == NULL) || (buf == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, buf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (buf->flags_request != 1)
   {
       cmsLog_error("The message must be a cms request!");
       return CMSRET_INVALID_ARGUMENTS;
   }

   buf->flags_useResponseFd = 1;
   return sendAndGetReply((CmsMsgHandle *)msgHandle, buf, &timeout);
}

CmsRet cmsMsg_sendAndGetReplyBuf(void *msgHandle, CmsMsgHeader *buf, CmsMsgHeader **replyBuf)
{
   if ((msgHandle == NULL) || (buf == NULL) || (replyBuf == NULL))
   {
      cmsLog_error("NULL input args %p/%p/%p", msgHandle, buf, replyBuf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (buf->flags_request != 1)
   {
       cmsLog_error("The message must be a cms request!");
       return CMSRET_INVALID_ARGUMENTS;
   }

   buf->flags_useResponseFd = 1;
   return sendAndGetReplyBuf((CmsMsgHandle *)msgHandle, buf, replyBuf, NULL);
}

CmsRet cmsMsg_sendAndGetReplyBufWithTimeout(void *msgHandle, CmsMsgHeader *buf,
                    CmsMsgHeader **replyBuf, UINT32 timeoutMilliSeconds)
{
   UINT32 timeout = timeoutMilliSeconds;

   if ((msgHandle == NULL) || (buf == NULL) || (replyBuf == NULL))
   {
      cmsLog_error("NULL input args %p/%p/%p", msgHandle, buf, replyBuf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (buf->flags_request != 1)
   {
       cmsLog_error("The message must be a cms request!");
       return CMSRET_INVALID_ARGUMENTS;
   }

   buf->flags_useResponseFd = 1;
   return sendAndGetReplyBuf((CmsMsgHandle *)msgHandle, buf, replyBuf, &timeout);
}

/* This api should only be called after the requset CMS message has been sent.
 * It is intended to provide higher level of control for the calling process.
 * For example, if the calling process wants to enforce sequenceNumber in replyBuf
 * should match the sequenceNumber in request. Since "sequenceNumber" is optional
 * field in CmsMsgHeader, the check for its match is done outside of cms msg library itself.
 */
CmsRet cmsMsg_getReplyBufWithTimeout(void *msgHandle, const CmsMsgHeader *buf,
                          CmsMsgHeader **replyBuf, UINT32 timeoutMilliSeconds)
{
   UINT32 timeout = timeoutMilliSeconds;

   if ((msgHandle == NULL) || (buf == NULL) || (replyBuf == NULL))
   {
      cmsLog_error("NULL input args %p/%p/%p", msgHandle, buf, replyBuf);
      return CMSRET_INVALID_ARGUMENTS;
   }

    return getReplyBuf((CmsMsgHandle *)msgHandle, buf, replyBuf, &timeout);
}

CmsRet cmsMsg_receive(void *msgHandle, CmsMsgHeader **buf)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) msgHandle;

   if ((msgHandle == NULL) || (buf == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, buf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   return oalMsg_receive(handle->commFd, buf, NULL);
}

CmsRet cmsMsg_receiveWithTimeout(void *msgHandle, CmsMsgHeader **buf, UINT32 timeoutMilliSeconds)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) msgHandle;
   UINT32 timeout = timeoutMilliSeconds;

   if ((msgHandle == NULL) || (buf == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, buf);
      return CMSRET_INVALID_ARGUMENTS;
   }

   return oalMsg_receive(handle->commFd, buf, &timeout);
}

UBOOL8 cmsMsg_isLengthAboveMax(UINT32 len)
{
   if (len > CMS_MSG_MAX_LENGTH)
   {
      cmsLog_error("len %d is above max %d", len, CMS_MSG_MAX_LENGTH);
      return TRUE;
   }
   return FALSE;
}

UBOOL8 cmsMsg_isValidMsgType(CmsMsgType t)
{
   if ((t >= CMS_MSG_SYSTEM_BOOT) && (t < CMS_MSG_FUTURE_RESERVED_BEGIN))
   {
      return TRUE;
   }
   cmsLog_error("CMS msgType 0x%x is not within valid range [0x%x - 0x%x]",
                t, CMS_MSG_SYSTEM_BOOT, CMS_MSG_FUTURE_RESERVED_BEGIN - 1);
   return FALSE;
}

UBOOL8 cmsMsg_endsWithNullTermString(const CmsMsgHeader *msg)
{
   const char *buf = NULL;

   if (msg->dataLength == 0)
      return FALSE;

   if (msg->dataLength > CMS_MSG_MAX_LENGTH)
      return FALSE;

   buf = (const char *)(msg + 1);
   if (buf[msg->dataLength - 1] != '\0')
       return FALSE;

   return TRUE;
}

CmsRet cmsMsg_getEventHandle(const void *msgHandle, void *eventHandle)
{
   if ((msgHandle == NULL) || (eventHandle == NULL))
   {
      cmsLog_error("NULL input args %p/%p", msgHandle, eventHandle);
      return CMSRET_INVALID_ARGUMENTS;
   }

   return (oalMsg_getEventHandle((CmsMsgHandle *) msgHandle, eventHandle));
}


CmsEntityId cmsMsg_getHandleEid(const void *msgHandle)
{
   const CmsMsgHandle *handle = (const CmsMsgHandle *) msgHandle;

   if (msgHandle == NULL)
   {
      cmsLog_error("msgHandle is NULL!");
      return EID_INVALID;
   }

   return (handle->eid);
}

CmsEntityId cmsMsg_getHandleSpecificEid(const void *msgHandle)
{
   return (cmsMsg_getHandleEid(msgHandle));
}

CmsEntityId cmsMsg_getHandleGenericEid(const void *msgHandle)
{
   const CmsMsgHandle *handle = (const CmsMsgHandle *) msgHandle;

   if (msgHandle == NULL)
   {
      cmsLog_error("msgHandle is NULL!");
      return EID_INVALID;
   }

   return (GENERIC_EID(handle->eid));
}


const char *cmsMsg_getBusName(const void *msgHandle)
{
   const CmsMsgHandle *handle = (const CmsMsgHandle *) msgHandle;

   if (msgHandle == NULL)
   {
      cmsLog_error("msgHandle is NULL!");
      return NULL;
   }

   return (handle->busName);
}

CmsMsgHeader *cmsMsg_duplicate(const CmsMsgHeader *msg)
{
   UINT32 totalLen;
   void *newMsg;

   if (msg == NULL)
   {
      cmsLog_error("msg is NULL!");
      return NULL;
   }

   totalLen = sizeof(CmsMsgHeader) + msg->dataLength;
   newMsg = cmsMem_alloc(totalLen, 0);
   if (newMsg != NULL)
   {
      memcpy(newMsg, msg, totalLen);
   }

   return newMsg;
}


UBOOL8 cmsMsg_isServiceReady(void)
{
   return cmsFil_isFilePresent(SMD_MESSAGE_ADDR);
}


/** Create both async and sync unix domain server sockets for a message bus.
 *
 * This function creates both the main communication socket and the synchronous
 * communication socket for handling ONLY incoming response messages.
 *
 * @param msgBusName (IN) SMD_MESSAGE_ADDR or *_MSG_BUS
 * @param backlog    (IN) *_MESSAGE_BACKLOG
 * @param commFd     (OUT) File descriptor for async communication socket
 *
 * @returns CMSRET_SUCCESS on success, error code on failure.
 */
CmsRet cmsMsg_initServerSocket(const char *msgBusName, SINT32 backlog,
                                         SINT32 *commFd)
{
   SINT32 commSocketFd;

   if ((msgBusName == NULL) || (commFd == NULL))
   {
      cmsLog_error("NULL input arguments");
      return CMSRET_INVALID_ARGUMENTS;
   }

   // Initialize comm server socket
   commSocketFd = oalMsg_initCommServerSocket(msgBusName, backlog);
   if (commSocketFd < 0)
   {
      cmsLog_error("Failed to initialize comm server socket");
      return CMSRET_INTERNAL_ERROR;
   }

   *commFd = commSocketFd;

   cmsLog_notice("Server socket initialized successfully: commFd=%d", 
                 commSocketFd);

   return CMSRET_SUCCESS;
}


typedef struct {
   const char *compName;
   const char *busName;
} CompNameToBusName;

CompNameToBusName compNameToBusNameTable[] =
{
   {BDK_COMP_DEVINFO,  DEVINFO_MSG_BUS},
   {BDK_COMP_DIAG,     DIAG_MSG_BUS},
   {BDK_COMP_DSL,      DSL_MSG_BUS},
   {BDK_COMP_GPON,     GPON_MSG_BUS},
   {BDK_COMP_EPON,     EPON_MSG_BUS},
   {BDK_COMP_WIFI,     WIFI_MSG_BUS},
   {BDK_COMP_VOICE,    VOICE_MSG_BUS},
   {BDK_COMP_STORAGE,  STORAGE_MSG_BUS},
   {BDK_COMP_TR69,     TR69_MSG_BUS},
   {BDK_COMP_USP,      USP_MSG_BUS},
   {BDK_COMP_SYSMGMT,  SYSMGMT_MSG_BUS},
   {BDK_COMP_OPENPLAT, OPENPLAT_MSG_BUS},
   {BDK_COMP_SYS_DIRECTORY,   SYS_DIRECTORY_MSG_BUS},
};

const char *cmsMsg_componentNameToBusName(const char *compName)
{
   UINT32 i;

   for (i=0; i < sizeof(compNameToBusNameTable)/sizeof(CompNameToBusName); i++)
   {
      if (!strcasecmp(compNameToBusNameTable[i].compName, compName))
      {
         return compNameToBusNameTable[i].busName;
      }
   }

   return NULL;
}

const char *cmsMsg_busNameToComponentName(const char *busName)
{
   UINT32 i;

   for (i=0; i < sizeof(compNameToBusNameTable)/sizeof(CompNameToBusName); i++)
   {
      if (!strcasecmp(compNameToBusNameTable[i].busName, busName))
      {
         return compNameToBusNameTable[i].compName;
      }
   }

   return NULL;
}
