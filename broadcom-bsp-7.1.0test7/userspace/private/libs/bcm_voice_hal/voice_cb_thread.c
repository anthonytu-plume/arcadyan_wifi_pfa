/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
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

/*!\file voice_cb_thread.c
 * \brief Functions used by the voice hal callback thread.
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#include "bcm_ulog.h"
#include "sysutil.h"
#include "voice_hal_private.h"
#include "cms_msg.h"
#include "cms_mem.h"

#include "cms_core.h"
#include "cms_util.h"
#include "dal_voice.h"
#include "cms_msg_pubsub.h"      // This is only temporary until the NOTIFY_EVENT can be handled by voice_md
#include "bcm_comp_md.h"

#define MAX_TMPSTR_LEN 32
#define MAX_RECORD 20         // Max registration records
#define VOICE_BRIDGE_IF_NAME "br0"

/* HAL defined */
extern sem_t semVoiceHalInit;

/* Message handle and shared memory ID (per process) for cb thread */
void *voiceCbMsgHandle = NULL;
SINT32 voiceCbShmId = UNINITIALIZED_SHM_ID;  // Must be initialized in order for shared mem to work

int voice_hal_enable_restart = 1;  // restart voice app if it dies unexpectedly

/* Registration event structures */
typedef struct {
   CmsEntityId src;
   CmsMsgType msgType;
} regRecordType;
static regRecordType regRecord[MAX_RECORD] = { 0 };

/*****************************************************************************
* FUNCTION:    processTR69ActiveNotification
*
* PURPOSE:     Process TR69 Active Notification event.
*
* PARAMETERS:  None
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void processTR69ActiveNotification( CmsMsgHeader *msg)
{
   char keyBuf[PUBSUB_KEY_MAX_LEN+1] = {0};
   char valueBuf[BUFLEN_128] = {0};
   publishKeyValueFp pfn_pkv = NULL;

   cmsTms_getXSIDateTime(0, valueBuf, sizeof(valueBuf));

   snprintf(keyBuf, sizeof(keyBuf), "%s:%s",
            (msg->type == CMS_MSG_TR69_ACTIVE_NOTIFICATION)? 
            PUBSUB_KEY_MDM_NOTIFICATION_PREFIX : PUBSUB_KEY_MDM_ALT_NOTIFICATION_PREFIX, 
            BDK_COMP_VOICE);

   /* Note that we are calling the callback function outside of the mutex
    * because some implementations of the callback function will block. We
    * do not want to hold this mutex longer than necessary.
    */
   pthread_mutex_lock(&callBackCtrlBlk.lock);
   pfn_pkv = callBackCtrlBlk.cbPublishKeyValue;
   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   /* Call registered callback function */
   if (pfn_pkv)
   {
      pfn_pkv(1, keyBuf, valueBuf);
   }
   else
   {
      bcmuLog_notice("BCMVOICESYS_CB_PUB_KEY_VALUE callback not registered!");
   }
}

/*****************************************************************************
* FUNCTION:    resetInterfaceName
*
* PURPOSE:     Reset interface name and info in System Access object.
*
* PARAMETERS:  pIfName - Pointer to interface name string
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void resetInterfaceName(const char *pIfName)
{
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   cmsLck_acquireLock();

   /* get the first object */
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      cmsLck_releaseLock();
      return;
   }

   /* Reset interface info */
   CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_IfName, pIfName);
   pObj->X_BROADCOM_COM_IsPhyUp = FALSE;
   pObj->X_BROADCOM_COM_IsIpv4Up = FALSE;
   CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4Addr, "");
   CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv4DnsServers, "");
   pObj->X_BROADCOM_COM_IsIpv6Up = FALSE;
   CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6Addr, "");
   CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_Ipv6DnsServers, "");

   ret = cmsObj_set((void *)pObj, &iidStack);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error( "could not set MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
   }

   cmsLck_releaseLock();

   /* Free object */
   cmsObj_free((void **) &pObj);
}

/*****************************************************************************
* FUNCTION:    doSubsIfaceInfo
*
* PURPOSE:     Do subscribe/unsubscribe.
*
* PARAMETERS:  None
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void doSubsIfaceInfo()
{
   static char currentBoundIfName[BCMVOICESYS_IFNAME_LEN] = { 0 };
   char boundIfName[BCMVOICESYS_IFNAME_LEN] = { 0 };
   DAL_VOICE_PARMS parmsList = { 0 };
   BCMVOICESYS_CB_SUBS_IF_INFO pfn_subs = NULL;
   CmsRet ret;

   bcmuLog_notice("currentBoundIfName(%s)", currentBoundIfName);

   /* Get the bound interface name */
   cmsLck_acquireLock();
   dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);
   ret = dalVoice_GetBoundIfName(&parmsList, boundIfName, sizeof(boundIfName));
   cmsLck_releaseLock();
   if (CMSRET_SUCCESS != ret)
   {
      bcmuLog_error("dalVoice_GetBoundIfName failed!");
      return;
   }

   /* Handle non-standard interface names */
   if (!strcmp(boundIfName, "LAN"))
   {
      /* Change to br0 */
      snprintf(boundIfName, sizeof(boundIfName), VOICE_BRIDGE_IF_NAME);
   }

   /* If bound IF has not changed, don't do anything */
   if (!strcmp(currentBoundIfName, boundIfName))
   {
      return;
   }
   else
   {
      /* The new interface name is saved here before sending
       * subInterface request to sysdir service, when the
       * response/notify message come back, the result will be compared
       * to expect interface name, if the notify interface is not
       * match to the expected interface, the message will be ignored.
       *
       * This will avoid racing condition when SUB response returned,
       * both MD thread and HAL thread tried to write to sysAccess
       * object.
       */
      resetInterfaceName(boundIfName);
   }

   /* Note that we are calling the callback function outside of the mutex
    * because some implementations of the callback function will block. We
    * do not want to hold this mutex longer than necessary.
    */
   pthread_mutex_lock(&callBackCtrlBlk.lock);
   pfn_subs = callBackCtrlBlk.cbSubIfInfo;
   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   /* Call registered callback function */
   if (pfn_subs)
   {
      /* Unsubscribe old IF */
      if ('\0' != currentBoundIfName[0])
      {
         if (!pfn_subs(currentBoundIfName, FALSE))
         {
            /* Do not set error flag because unsubscribe failure is not that
             * important */
            bcmuLog_error("Unsubscribe failed!");
         }
         else
         {
            /* clear the currentBoundIfName on successfully
             * unsubscribe the interface
             */
            memset(currentBoundIfName, 0, sizeof(currentBoundIfName));
         }
      }

      /* Subscribe new IF */
      if ('\0' != boundIfName[0])
      {
         if (!pfn_subs(boundIfName, TRUE))
         {
            bcmuLog_error("Subscribe failed!");
         }
         else
         {
            /* set currentBoundIfName on successfully subscribe the
             * interface
             */
            snprintf(currentBoundIfName, sizeof(currentBoundIfName), "%s", boundIfName);
         }
      }
   }
   else
   {
      bcmuLog_error("BCMVOICESYS_CB_SUBS_IFACE_INFO callback not registered!");
   }

   return;
}

/*****************************************************************************
* FUNCTION:    processSetFirewallRule
*
* PURPOSE:     Process set firewall rule event.
*
* PARAMETERS:  pHandle - Local message handle
*              msg     - Pointer to received message
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void processSetFirewallRule(void *pHandle, CmsMsgHeader *msg)
{
   BCMVOICESYS_CB_SET_FIREWALL_RULE pfn_sfr = NULL;

   /* Note that we are calling the callback function outside of the mutex
    * because some implementations of the callback function will block. We
    * do not want to hold this mutex longer than necessary.
    */
   pthread_mutex_lock(&callBackCtrlBlk.lock);
   pfn_sfr = callBackCtrlBlk.cbSetFwRule;
   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   /* Call registered callback function */
   if (pfn_sfr)
   {
      pfn_sfr((BcmVoiceSysFirewallRuleType *)(msg + 1));
   }
   else
   {
      bcmuLog_error("BCMVOICESYS_CB_SET_FIREWALL_RULE callback not registered!");
   }
}

/*****************************************************************************
* FUNCTION:    doGetCertInfo
*
* PURPOSE:     Get certificate and store in MDM.
*
* PARAMETERS:  None
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void doGetCertInfo()
{
   CmsRet ret;
   BcmVoiceSysCertificateInfoType certInfo = { 0 };
   BCMVOICESYS_CB_GET_CERT_INFO pfn_gci = NULL;

   bcmuLog_notice("Entry");

   /* Note that we are calling the callback function outside of the mutex
    * because some implementations of the callback function will block. We
    * do not want to hold this mutex longer than necessary.
    */
   pthread_mutex_lock(&callBackCtrlBlk.lock);
   pfn_gci = callBackCtrlBlk.cbGetCertInfo;
   pthread_mutex_unlock(&callBackCtrlBlk.lock);

   /* Call registered callback function */
   if (pfn_gci)
   {
      if (pfn_gci(&certInfo))
      {
         ret = CMSRET_SUCCESS;
      }
      else
      {
         ret = CMSRET_INTERNAL_ERROR;

         bcmuLog_error("cbGetCertInfo callback failed!");
      }
   }
   else
   {
      ret = CMSRET_METHOD_NOT_SUPPORTED;

      bcmuLog_error("BCMVOICESYS_CB_GET_CERT_INFO callback not registered!");
   }

   /* Copy to MDM */
   if (CMSRET_SUCCESS == ret)
   {
      VoiceSysAccessObject *pObj = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

      bcmuLog_debug("privSize(%d), contSize(%d), trustSize(%d)",
                    strlen(certInfo.localSipCertPrivKey),
                    strlen(certInfo.localSipCertContents),
                    strlen(certInfo.trustedCaSipCertContents));

      cmsLck_acquireLock();

      /* get the first object */
      ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
         cmsLck_releaseLock();
         return;
      }

      /* localSipCertPrivKey */
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_LocalSipCertPrivKey, certInfo.localSipCertPrivKey);

      /* localSipCertContents */
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_LocalSipCertContents, certInfo.localSipCertContents);

      /* trustedCaSipCertContents */
      CMSMEM_REPLACE_STRING(pObj->X_BROADCOM_COM_TrustedCaSipCertContents, certInfo.trustedCaSipCertContents);

      /* Save changes */
      ret = cmsObj_set(pObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error( "could not set MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      }

      cmsLck_releaseLock();

      /* Free object */
      cmsObj_free((void **) &pObj);
   }
}

/*****************************************************************************
* FUNCTION:    initSysAccess
*
* PURPOSE:     Initialize system access parameters.
*
* PARAMETERS:  None
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void initSysAccess()
{
   static UBOOL8 oneTime = FALSE;
   UBOOL8 cbReg = FALSE;

   /* Only do this once */
   if (oneTime)
   {
      return;
   }
   oneTime = 1;

   /* Wait until callbacks are registered */
   while (!cbReg)
   {
      /* Check callbacks */
      pthread_mutex_lock(&callBackCtrlBlk.lock);
      if (callBackCtrlBlk.cbSubIfInfo)
      {
         cbReg = TRUE;
      }
      pthread_mutex_unlock(&callBackCtrlBlk.lock);

      if (!cbReg)
      {
         sleep(1);
      }
   }

   /* Subscribe for events */
   doSubsIfaceInfo();

   /* Update certificate cache */
   doGetCertInfo();
}

/*****************************************************************************
* FUNCTION:    registerEvent
*
* PURPOSE:     Register or deregister an event.
*
* PARAMETERS:  bReg    - TRUE for registration, FALSE for deregistration
*              src     - source ID
*              msgType - Event type to register
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static void registerEvent(UBOOL8 bReg, CmsEntityId src, CmsMsgType msgType)
{
   int i;

   if (bReg)
   {
      regRecordType *pEmpty = NULL;
      UBOOL8 bMatch = FALSE;

      /* Check if record exists */
      for (i = 0; i < MAX_RECORD && !bMatch; i++)
      {
         /* Save first empty slot */
         if (!regRecord[i].src)
         {
            if (!pEmpty)
            {
               pEmpty = &regRecord[i];
            }
         }
         else if (regRecord[i].src == src && regRecord[i].msgType == msgType)
         {
            /* Match found */
            bMatch = TRUE;
         }
      }

      if (!bMatch)
      {
         if (pEmpty)
         {
            /* Save entry */
            pEmpty->src = src;
            pEmpty->msgType = msgType;
         }
         else
         {
            bcmuLog_error("cannot register src(%d), type(0x%08X), no more room", src, msgType);
         }
      }
   }
   else
   {
      /* Check if record exists */
      for (i = 0; i < MAX_RECORD; i++)
      {
         if (regRecord[i].src == src && regRecord[i].msgType == msgType)
         {
            /* Match found - remove entry */
            regRecord[i].src = 0;
            regRecord[i].msgType = 0;
            break;
         }
      }

      if (MAX_RECORD == i)
      {
         bcmuLog_error("cannot unregister src(%d), type(0x%08X), not found", src, msgType);
      }
   }
}

/*****************************************************************************
* FUNCTION:    forwardRegisteredEvent
*
* PURPOSE:     Forward registered CMS messages.
*
* PARAMETERS:  msg     - Pointer to received message
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static int forwardRegisteredEvent(CmsMsgHeader *msg)
{
   int i;
   int msgProcessed = 0;
   CmsEntityId orgDst = msg->dst;

   /* Check if record exists */
   for (i = 0; i < MAX_RECORD; i++)
   {
      if (regRecord[i].src && regRecord[i].msgType == msg->type)
      {
         /* Match found - forward message */
         msg->dst = regRecord[i].src;
         cmsMsg_send(voiceCbMsgHandle, msg);

         bcmuLog_notice("CMS msg 0x%x forwarded to 0x%x src=0x%x",
                        msg->type, msg->dst, msg->src);
         msgProcessed = 1;
      }
   }

   /* Revert dst */
   msg->dst = orgDst;
   return msgProcessed;
}

/*****************************************************************************
* FUNCTION:    voiceCb_processSpecificCmsMessage
*
* PURPOSE:     Process CMS messages.
*
* PARAMETERS:  msg     - Pointer to received message
*
* RETURNS:     None
*
* NOTE:        None
*****************************************************************************/
static int voiceCb_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   static UBOOL8 voiceAppRunning = 0;
   static UBOOL8 snmpdAppRunning = 0;
   static UBOOL8 voicesqmAppRunning = 0;
   int msgProcessed = 0;

   bcmuLog_notice("got type(0x%08X) src=%d (0x%x) dst=%d (0x%x) wordData=%d dataLength=%d",
                  msg->type, msg->src, msg->src, msg->dst, msg->dst,
                  msg->wordData, msg->dataLength);

   msgProcessed = forwardRegisteredEvent(msg);
   // Even if we forwarded the message, we still process it here.

   switch(msg->type)
   {
      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_debug("Got APP_LAUNCHED from %d (0x%d)", msg->src, msg->src);
         if (EID_VOICE == msg->src)
         {
            voiceAppRunning = 1;

            initSysAccess();
         }
         else if (EID_SNMPD == msg->src)
         {
            snmpdAppRunning = 1;
         }
         else if (EID_VOICE_SQM == msg->src)
         {
            voicesqmAppRunning = 1;
         }
         msgProcessed = 1;
         break;

      case CMS_MSG_IS_APP_RUNNING:
      {
         CmsEntityId targetEid = (CmsEntityId) msg->wordData;
         BcmRet rv;
         bcmuLog_debug("got IS_APP_RUNNING for eid %d", targetEid);
         // return result, 0 means is running.
         if (EID_VOICE == targetEid)
         {
            rv = voiceAppRunning ? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
         }
         else if (EID_SNMPD == targetEid)
         {
            rv = snmpdAppRunning ? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
         }
         else if (EID_VOICE_SQM == targetEid)
         {
            rv = voicesqmAppRunning ? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
         }
         else
         {
            rv = CMSRET_OBJECT_NOT_FOUND;
         }
         cmsMsg_sendReply(voiceCbMsgHandle, msg, rv);
         msgProcessed = 1;
      }
      break;

      case CMS_MSG_APP_TERMINATED:
      {
         appTermiatedMsgBody *body = (appTermiatedMsgBody *) (msg + 1);
         bcmuLog_notice("got CMS_MSG_APP_TERMINATED for eid %d", body->eid);
         if (body->eid == EID_VOICE)
         {
            bcmuLog_notice("Voice app termination detected!!");

            voiceAppRunning = 0;

            // restart voice app
            if (voice_hal_enable_restart)
            {
               BcmRet bcmret;
               const char *prefix = "/bin";
               char appArgs[512]={0};
               snprintf(appArgs, sizeof(appArgs), "-m %d -n", voiceCbShmId);
               bcmuLog_knotice("Voice app termination detected, restart!!");
               bcmuLog_notice("Calling '%s/voice %s'", prefix, appArgs);
               bcmret = compMd_launchApp(prefix, "voice", appArgs, &compMd_voicePid);
               if (bcmret != BCMRET_SUCCESS)
               {
                  bcmuLog_error("Could not launch voice app, bcmret=%d", bcmret);
               }
            }
         }
         if (body->eid == EID_VOICE_SQM)
         {
            bcmuLog_notice("Voice_sqm app termination detected!!");

            voicesqmAppRunning = 0;

            // restart voice_sqm app
            if (voice_hal_enable_restart)
            {
               BcmRet bcmret;
               const char *prefix = "/bin";
               char appArgs[512]={0};
               snprintf(appArgs, sizeof(appArgs), "-m %d -n", voiceCbShmId);
               bcmuLog_knotice("Voice_sqm app termination detected, restart!!");
               bcmuLog_notice("Calling '%s/voice_sqm %s'", prefix, appArgs);
               bcmret = compMd_launchApp(prefix, "voice_sqm", appArgs, NULL);
               if (bcmret != BCMRET_SUCCESS)
               {
                  bcmuLog_error("Could not launch voice_sqm app, bcmret=%d", bcmret);
               }
            }
         }
         else if (body->eid == EID_SNMPD)
         {
            bcmuLog_knotice("SNMPD app termination detected!!");

            snmpdAppRunning = 0;
         }
         else
         {
            bcmuLog_notice("Got APP_TERMINATED from %d", msg->src);
         }

         msgProcessed = 1;
         // No response is needed.  This is an event msg.
      }
      break;

      case CMS_MSG_START_APP:
      {
         if (EID_SNMPD == msg->wordData && !snmpdAppRunning)
         {
            BcmRet bcmret;
            const char *prefix = "/bin";
            char appArgs[512]={0};
            snprintf(appArgs, sizeof(appArgs), "-m %d -n", voiceCbShmId);
            bcmuLog_notice("Calling '%s/snmpd %s'", prefix, appArgs);
            bcmret = compMd_launchApp(prefix, "snmpd", appArgs, NULL);
            if (bcmret != BCMRET_SUCCESS)
            {
               bcmuLog_error("Could not launch snmpd app, bcmret=%d", bcmret);
            }
         }
         cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
      }
      break;

      case CMS_MSG_RESTART_APP:
      {
         RestartAppMsgBody *restartAppMsg;
         CmsEntityId targetEid;
         
         if (msg->dataLength < sizeof(RestartAppMsgBody))
         {
            bcmuLog_error("Invalid RESTART_APP message length %d, expected %zu", 
                          msg->dataLength, sizeof(RestartAppMsgBody));
            cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_INVALID_ARGUMENTS);
            msgProcessed = 1;
            break;
         }
         
         restartAppMsg = (RestartAppMsgBody *)(msg + 1);
         targetEid = restartAppMsg->eid;
         
         if (EID_SNMPD == targetEid && !snmpdAppRunning)
         {
            BcmRet bcmret;
            const char *prefix = "/bin";
            char appArgs[4096]={0};
            
            /* Avoid using untrusted and unneeded cmdLine from restartAppMsg */
            snprintf(appArgs, sizeof(appArgs), "-m %d -n", voiceCbShmId);
            bcmuLog_notice("Restarting '%s/snmpd %s'", prefix, appArgs);
            bcmret = compMd_launchApp(prefix, "snmpd", appArgs, NULL);
            if (bcmret != BCMRET_SUCCESS)
            {
               bcmuLog_error("Could not restart snmpd app, bcmret=%d", bcmret);
            }
         }
         cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
      }
      break;

      case CMS_MSG_STOP_APP:  /* TBD: Not supported yet */
         cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_REGISTER_EVENT_INTEREST:
         registerEvent(TRUE, msg->src, msg->wordData);
         cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_UNREGISTER_EVENT_INTEREST:
         registerEvent(FALSE, msg->src, msg->wordData);
         cmsMsg_sendReply(voiceCbMsgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_MDM_INIT_DONE:
      case CMS_MSG_CONFIG_WRITTEN:
         /* Ignore */
         msgProcessed = 1;
         break;

      case CMS_MSG_VOICE_CONFIG_CHANGED:
         if (msg->wordData == CMSMSGVOICECONFIGCHANGED_REGSTATUS)
         {
            BCMMTAHAL_CB_LINE_REG_STATUS_CHANGE pfn_glrs = NULL;

            /* Note that we are calling the callback function outside of the mutex
             * because some implementations of the callback function will block. We
             * do not want to hold this mutex longer than necessary.
             */
            pthread_mutex_lock(&callBackCtrlBlk.lock);
            pfn_glrs = callBackCtrlBlk.lineRegisterStatusCbFunc;
            pthread_mutex_unlock(&callBackCtrlBlk.lock);

            /* Call registered callback function */
            if (pfn_glrs)
            {
               pfn_glrs();
            }
         }
         else if (msg->wordData == CMSMSGVOICECONFIGCHANGED_BOUNDIF)
         {
            doSubsIfaceInfo();
         }
         msgProcessed = 1;
         break;

      case CMS_MSG_VOICE_BDK_SET_FIREWALL:
         processSetFirewallRule(voiceCbMsgHandle, msg);
         msgProcessed = 1;
         break;

      case CMS_MSG_TR69_ACTIVE_NOTIFICATION:
      case CMS_MSG_ALT_NOTIFICATION:
         processTR69ActiveNotification( msg );
         msgProcessed = 1;
         break;

      case CMS_MSG_VOICE_BDK_CERT_REFRESH:
         doGetCertInfo();
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE from %lu (0x%lx) dst=%lu (0x%lx)",
                       msg->src, msg->src, msg->dst, msg->dst);
         // do not to respawn voice app when it exits.
         voice_hal_enable_restart = 0;
         compMd_cleanupVoice(voiceCbMsgHandle);

         // Even though we handled the message here, leave msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}

/* -------------------- External Functions ---------------------- */

/** main function of the voice hal callback thread. */
void *voice_cb_thread_main(void *context __attribute__((unused)))
{
   BcmRet bcmret;
   CompMdProcessMsgConfig msgConfig;
   SINT32 threadId = sysUtl_getThreadId();
   CmsEntityId eid = EID_VOICE_HAL_THREAD;

   // Set my thread name and create a EID to threadId mapping.
   bcmuLog_setNameEx("voice_cb_thread", threadId, (UINT32) eid);

   bcmuLog_notice("Entered: eid=%d threadId=%d", eid, threadId);

   /* Initialize all voice component blocks */
   bcmret = compMd_initVoiceSouth(&voiceCbMsgHandle, &voiceCbShmId);

   /* Tell HAL that initialization has completed  */
   sem_post(&semVoiceHalInit);

   if (bcmret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Voice component (south) init failed!");
      return NULL;
   }

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = voiceCbMsgHandle;
   msgConfig.shmIdPtr = &voiceCbShmId;
   msgConfig.processSpecificCmsMessageFp = voiceCb_processSpecificCmsMessage;

   while (1)
   {
      compMd_processMsg(&msgConfig);
   }

   return NULL;
}
