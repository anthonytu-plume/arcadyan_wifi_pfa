/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:sip
* 
*    Copyright (c) 2013 Broadcom 
*    All Rights Reserved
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
****************************************************************************
*    Filename: voiceMsgProcess.c
*
****************************************************************************
*    Description:
*
*     This file contains voice mains CMS message processing functions
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <time.h>
#include <cmgrApi.h>

#include <voice.h>
#include <voiceEnv.h>
#include <voiceUtil.h>
#include <voiceMsgProcess.h>
#include <voiceCmInterface.h>
#include <voiceDispatch.h>
#include <voiceAnnounce.h>
#if BRCM_VOICE_DECT_SUPPORT
#include <voiceCmInterfaceDECT.h>
#endif /* BRCM_VOICE_DECT_SUPPORT  */
#include <voiceSysAccess.h>
#ifdef BRCM_PKTCBL_SUPPORT
#include <voicePktcbl.h>
#include <voiceEventLog.h>
#endif /* BRCM_PKTCBL_SUPPORT */

/* ---- Private Constants -------------------------- */
#define MAX_NUM_CM_RESTARTS  5
#define MAX_TIMEOUT_TABLE_SIZE 10

/* ---- Private Types -------------------------- */
typedef struct timeoutType
{
   time_t timeout;            /* Timeout timestamp */
   VOICEMAINFSMEVENT event;   /* Timeout event */
} timeoutType;

/* ---- Private Function Prototypes -------------------------- */

/* ---- Private Variables ------------------------------------ */

static char anyWanIfName[MAX_STR] = { 0 };      // Storage for actual Any_WAN interface name
static int voiceChangedFlag = 0;                /* Indicates whether a change in voice
                                                 * parameters in mdm was recorded */
static time_t timeout = 0;                      /* Current timeout timestamp */
static timeoutType timeoutTable[MAX_TIMEOUT_TABLE_SIZE] = { 0 };

/* ---- Private Functions ------------------------------------ */

/*****************************************************************************
* FUNCTION:    getOmciRtpStats
*
* PURPOSE:     get rtp stats up to last call session
*
* PARAMETERS:  msgPtr - pointer to msg header of incoming message
*
* RETURNS:     Nothing
*
* NOTE:
*****************************************************************************/
static void getOmciRtpStats(CmsMsgHeader* msgPtr)
{
#ifdef BRCM_OMCI
#ifndef DMP_VOICE_SERVICE_2
   CmsRet cmsReturn;
   UINT32 voiceLineIndex;
   char outputBuffer[sizeof(CmsMsgHeader) + sizeof(BCM_OMCI_PM_RTP_COUNTER)] = {0};
   CmsMsgHeader* replyMsgPtr = (CmsMsgHeader*)outputBuffer;
   BCM_OMCI_PM_RTP_COUNTER* statPtr = (BCM_OMCI_PM_RTP_COUNTER*)&outputBuffer[sizeof(CmsMsgHeader)];

   // Get voice line index.
   voiceLineIndex = msgPtr->wordData;

   // Setup response message.
   replyMsgPtr->type = msgPtr->type;
   replyMsgPtr->dst = msgPtr->src;
   replyMsgPtr->src = EID_VOICE;
   replyMsgPtr->flags.all = 0;
   replyMsgPtr->flags_response = 1;
   replyMsgPtr->wordData = CMSRET_SUCCESS;
   replyMsgPtr->dataLength = sizeof(BCM_OMCI_PM_RTP_COUNTER);

   // Read current RTP stats.
   omciGetRtpStats(voiceLineIndex, statPtr);

   // Attempt to send CMS response message & test result.
   cmsReturn = cmsMsg_send(msgHandle, replyMsgPtr);
   if (cmsReturn != CMSRET_SUCCESS)
   {
      // Log error.
      voiceLogErr("Send message failure, cmsReturn: %d", cmsReturn);
   }
#endif /* DMP_VOICE_SERVICE_2 */
#endif /* BRCM_OMCI */
}

/******************************************************************************
* FUNCTION:   interfaceStateCheck
*
* PURPOSE:    This function will handle all interface related messages and
*             convert them into the appropriate events used in the state
*             machine.  Specifically, it must check if the event matches the
*             current voice bound interface setting and if all conditions are
*             met for that interface to be used, a IF_READY event will be
*             returned (unless the bound IP address has also changed, in which
*             case a VOICE_RESTART event will be returned).  Otherwise if the
*             interface matches but is not ready, then an IF_NOT_READY event
*             will be returned.
*
* PARAMETERS: msgHdr - Pointer to message header
*
* RETURNS:    None
*
* NOTE:
*****************************************************************************/
static VOICEMAINFSMEVENT interfaceStateCheck(CmsMsgHeader *msgHdr)
{
   VOICEMAINFSMEVENT evt = eVOICEMAINFSMEVENT_NULL;
   char boundIpAddr[MAX_STR] = { 0 };
   char boundIfName[MAX_STR] = { 0 };
   char ipFam[MAX_STR] = { 0 };
   DAL_VOICE_PARMS parmsList = { 0 };
   CmsRet ret;
   BOS_BOOL bCheckIf = BOS_FALSE;
   char ipAddrBuf[CMS_IPADDR_LENGTH] = { 0 };
   char emptyIfName[] = "";
   char *pInIfName;
   BOS_BOOL bIpv6 = BOS_FALSE;

   if (CMS_MSG_WAN_CONNECTION_UP == msgHdr->type
       || CMS_MSG_WAN_CONNECTION_DOWN == msgHdr->type
      )
   {
      pInIfName = (char *)(msgHdr + 1);
   }
   else
   {
      pInIfName = emptyIfName;
   }

   voiceCmsAcquireLock();
   ret = dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);
   voiceCmsReleaseLock();

   /* Get the bound interface name */
   if (CMSRET_SUCCESS == ret)
   {
      voiceCmsAcquireLock();
      ret = dalVoice_GetBoundIfName(&parmsList, boundIfName, sizeof(boundIfName));
      voiceCmsReleaseLock();
   }

   voiceLogDebug("type(0x%08X), pInIfName(%s), boundIfName(%s)",
                 msgHdr->type, pInIfName, boundIfName);

   /* Check if the event is for the bound interface */
   if (CMSRET_SUCCESS == ret)
   {
      if (CMS_MSG_VOICE_INTERNAL == msgHdr->type
          || CMS_MSG_CONFIG_WRITTEN == msgHdr->type)
      {
         bCheckIf = BOS_TRUE;
      }
      else if (!strcmp(boundIfName, "LAN"))
      {
         if (CMS_MSG_LAN_CONNECTION_UP == msgHdr->type
             || CMS_MSG_LAN_CONNECTION_DOWN == msgHdr->type)
         {
            bCheckIf = BOS_TRUE;
         }
      }
      else if (!strcmp(boundIfName, "Any_WAN"))
      {
         if ('\0' == anyWanIfName[0])
         {
            if (CMS_MSG_WAN_CONNECTION_UP == msgHdr->type)
            {
               bCheckIf = BOS_TRUE;
            }
         }
         else
         {
            if (!strcmp(anyWanIfName, pInIfName))
            {
               bCheckIf = BOS_TRUE;
            }
         }
      }
      else
      {
         /* Specific WAN */
         if (!strcmp(boundIfName, pInIfName))
         {
            bCheckIf = BOS_TRUE;
         }
      }
   }

   // Get IP address family
   if (CMSRET_SUCCESS == ret)
   {
      voiceCmsAcquireLock();
      ret = dalVoice_GetIpFamily(&parmsList, ipFam, sizeof(ipFam));
      voiceCmsReleaseLock();
   }

   /* Check if the event is for the interface family */
   if (CMSRET_SUCCESS == ret)
   {
      if (!strcmp(ipFam, MDMVS_IPV4))
      {
         if (CMS_MSG_DHCPC_STATE_CHANGED == msgHdr->type)
         {
            bCheckIf = BOS_TRUE;
         }
      }
      else
      {
         if (CMS_MSG_DHCP6C_STATE_CHANGED == msgHdr->type)
         {
            bCheckIf = BOS_TRUE;
         }

         bIpv6 = BOS_TRUE;
      }
   }

   // Get IF IP address
   if (CMSRET_SUCCESS == ret && bCheckIf)
   {
      char ifname[MAX_STR] = { 0 };

      /* Determine IF name to query */
      if (!strcmp(boundIfName, "LAN"))
      {
         /* Use virtual bridge, br0 */
         snprintf(ifname, sizeof(ifname), "%s", BRIDGEIFNAME );
      }
      else if (!strcmp(boundIfName, "Any_WAN"))
      {
         if ('\0' == anyWanIfName[0])
         {
            /* Use provided WAN */
            snprintf(ifname, sizeof(ifname), "%s", pInIfName );
         }
         else
         {
            /* Match WAN currently used */
            snprintf(ifname, sizeof(ifname), "%s", anyWanIfName );
         }
      }
      else
      {
         /* Look for specific WAN */
         snprintf(ifname, sizeof(ifname), "%s", boundIfName );
      }

      voiceLogDebug("ifname(%s), ipFam(%s)", ifname, ipFam);

      if ('\0' != ifname[0])
      {
         voiceSysAccessGetIpAddrForIface(ifname, bIpv6, ipAddrBuf, sizeof(ipAddrBuf));
      }
      else
      {
         bCheckIf = BOS_FALSE;
      }
   }

   // Get bound IP address
   if (CMSRET_SUCCESS == ret && bCheckIf)
   {
      voiceCmsAcquireLock();
      ret = dalVoice_GetBoundIPAddr(&parmsList, boundIpAddr, sizeof(boundIpAddr));
      voiceCmsReleaseLock();
   }

   /* Determine what event should be handled */
   if (CMSRET_SUCCESS == ret && bCheckIf)
   {
      voiceLogNotice("ipAddrBuf(%s), boundIpAddr(%s), boundIfName(%s)",
                     ipAddrBuf, boundIpAddr, boundIfName);

      if ('\0' != ipAddrBuf[0])
      {
         /* Valid IP address found */

         if ('\0' == boundIpAddr[0] || !strcmp(boundIpAddr, "undefined"))
         {
            // First time binding
            evt = eVOICEMAINFSMEVENT_IF_READY;
         }
         else if (!strcmp(ipAddrBuf, boundIpAddr))
         {
            // Bound IP address did not change.  Do nothing
         }
         else
         {
            // Bound IP address changed.
            evt = eVOICEMAINFSMEVENT_IF_CHANGE;
         }
      }
      else
      {
         /* Invalid IP address found */
         evt = eVOICEMAINFSMEVENT_IF_NOT_READY;
      }

      // Save bound IP address
      voiceCmsAcquireLock();
      dalVoice_SetBoundIPAddr(&parmsList, ipAddrBuf);
      voiceCmsReleaseLock();
   }

   /* Do special handling for DHCPC changed event */
   if (CMS_MSG_DHCPC_STATE_CHANGED == msgHdr->type
       || CMS_MSG_DHCP6C_STATE_CHANGED == msgHdr->type)
   {
      BOS_BOOL res = BOS_FALSE;
#ifdef BRCM_PKTCBL_SUPPORT
      ret = voicePktcblHandleDhcpcStateChanged();
#endif /* BRCM_PKTCBL_SUPPORT */

      if (res && eVOICEMAINFSMEVENT_NULL == evt)
      {
         evt = eVOICEMAINFSMEVENT_CONFIG_UPDATED;
      }
   }

   return evt;
}

/*****************************************************************************
**  FUNCTION:       voiceMsgSendEventMsg
**
**  PURPOSE:        Sends an event message.
**
**  INPUT PARMS:    type     - message type
**                  wordData - word data
**
**  OUTPUT PARMS:
**
**  RETURNS:        None
**
*****************************************************************************/
static void voiceMsgSendEventMsg(CmsEntityId dst, CmsMsgType type, UINT32 wordData)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader msg = EMPTY_MSG_HEADER;

   msg.type = type;
   msg.src = EID_VOICE;
   msg.dst = dst;
   msg.flags_event = 1;    /* This is an event message */
   msg.wordData = wordData;

   if ((ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
      voiceLogErr("could not send 0x%08x msg (0x%08x wordData) to dst(%d), ret=%d",
                  type, wordData, dst, ret);
   }
   else
   {
      voiceLogDebug("sent 0x%08x msg (0x%08x wordData) to dst(%d), ret=%d",
                    type, wordData, dst, ret);
   }
}

#ifdef DMP_VOICE_SERVICE_2
/*****************************************************************************
**  FUNCTION:       voiceCodecProfileDelete
**
**  PURPOSE:        Delete a voice codec profile.
**
**  INPUT PARMS:    vpInst - voice provider instance
**
**  OUTPUT PARMS:
**
**  RETURNS:        None
**
*****************************************************************************/
static void voiceCodecProfileDelete( int vpInst )
{
   CmsRet ret;
   DAL_VOICE_PARMS parms = {0};

   /* Loop for each network */
   voiceCmsAcquireLock();

   if ( vpInst > 0 )
   {
      int numNetworks = 0;

      parms.op[0] = vpInst;

      ret = dalVoice_GetNumSipNetwork( &parms, &numNetworks );

      if ( CMSRET_SUCCESS == ret )
      {
         int i;
         for ( i = 0; i < numNetworks; i++ )
         {
            int netInst = -1;
            parms.op[1] = i;
            ret = dalVoice_mapNetworkNumToInst( &parms, &netInst );
            if ( CMSRET_SUCCESS == ret )
            {
               char szNetCodecList[MAX_STR] = {0};
               parms.op[1] = netInst;

               /* Grab the current network codecList
                * Then write it back to the network.  This will re-map the
                * codecList entries.
                */
               ret = dalVoice_GetSipNetworkCodecList( &parms, szNetCodecList, sizeof(szNetCodecList) );

               if ( CMSRET_SUCCESS == ret )
               {
                  ret = dalVoice_SetSipNetworkCodecList( &parms, szNetCodecList );
               }
            }
         }
      }
   }

   voiceCmsReleaseLock();
}
#endif /* DMP_VOICE_SERVICE_2 */

/*****************************************************************************
**  FUNCTION:       updateTimeout
**
**  PURPOSE:        Update the global timeout with the next earliest time out.
**
**  INPUT PARMS:    None
**
**  OUTPUT PARMS:   None
**
**  RETURNS:        None
**
*****************************************************************************/
static void updateTimeout()
{
   // Reset the timer
   timeout = 0;

   // Find shortest timeout
   for (int i = 0; i < MAX_TIMEOUT_TABLE_SIZE; i++)
   {
      if (timeoutTable[i].timeout
          && (!timeout || timeoutTable[i].timeout < timeout))
      {
         timeout = timeoutTable[i].timeout;

         voiceLogDebug("Timeout set to 0x%X, current time(0x%X)", timeout, time(NULL));
      }
   }
}

/* ---- External Functions ------------------------------------ */

void voiceMsgSendToVoice(CmsMsgType type, UINT32 wordData)
{
   voiceMsgSendEventMsg(EID_VOICE, type, wordData);
}

void voiceMsgSendIntMsg(CmsMsgVoiceInternalEvent intEvt)
{
   voiceMsgSendEventMsg(EID_VOICE, CMS_MSG_VOICE_INTERNAL, intEvt);
}

#if BRCM_BDK_BUILD
void voiceMsgSendToCbThread(CmsMsgType type, UINT32 wordData)
{
   voiceMsgSendEventMsg(EID_VOICE_HAL_THREAD, type, wordData);
}
#endif /* BRCM_BDK_BUILD */

CmsRet voiceMsgProcessCmsMsg(CmsMsgHeader *msgHdr)
{
   VOICEMAINFSMEVENT evt = eVOICEMAINFSMEVENT_NULL;
   void *pData = NULL;
#ifdef BRCM_PKTCBL_SUPPORT
   char evInfo[MAX_STR] = { 0 };
#endif /* BRCM_PKTCBL_SUPPORT */

   voiceLogDebug("msgHdr->type(0x%08X), voiceChangedFlag(%d), msgHdr->wordData(0x%08X), msgHdr->src(0x%016llX)",
                 msgHdr->type, voiceChangedFlag, msgHdr->wordData, msgHdr->src);

#if BRCM_VOICE_DECT_SUPPORT
   /* Handle DECT messages */
   if (CMS_MSG_VOICE_DECT_START <= msgHdr->type
       && msgHdr->type <= CMS_MSG_VOICE_DECT_SYNC_DATE_TIME)
   {
      dectMsgHandler(msgHdr);
      return CMSRET_SUCCESS;
   }
#endif /* BRCM_VOICE_DECT_SUPPORT  */

   // Convert to local event
   switch (msgHdr->type)
   {
      case CMS_MSG_VOICE_INTERNAL:
      {
         voiceLogDebug("CMS_MSG_VOICE_INTERNAL msgHdr->wordData(%d)",
                       msgHdr->wordData);

         switch (msgHdr->wordData)
         {
            case CMSMSGVOICEINTERNAL_IF_CHECK:
               evt = interfaceStateCheck(msgHdr);
               break;

            case CMSMSGVOICEINTERNAL_PROV_COMPLETE:
               evt = eVOICEMAINFSMEVENT_INT_PROV_COMPLETE;
               break;

#ifdef BRCM_PKTCBL_SUPPORT
            case CMSMSGVOICEINTERNAL_PCSCFDISCOVERY_COMPLETE:
               evt = eVOICEMAINFSMEVENT_INT_PCSCFDISCOVERY_COMPLETE;
               break;
#endif /* BRCM_PKTCBL_SUPPORT */

            case CMSMSGVOICEINTERNAL_CMGR_START_SUCCESS:
#ifdef BRCM_PKTCBL_SUPPORT
               snprintf(evInfo, sizeof(evInfo), "MAJOR: Voice Thread Started Successfully.");
               voiceEventLogAddInfo( VOICELOGEVENT_VOICE_02, 0, evInfo, strlen(evInfo)+1 );
#endif /* BRCM_PKTCBL_SUPPORT */
               evt = eVOICEMAINFSMEVENT_INT_CMGR_START_SUCCESS;
               break;

            case CMSMSGVOICEINTERNAL_CMGR_START_FAIL:
#ifdef BRCM_PKTCBL_SUPPORT
               voiceEventLogAdd( VOICELOGEVENT_VOICE_01, 0 );
#endif /* BRCM_PKTCBL_SUPPORT */
               evt = eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED;
               break;

            case CMSMSGVOICEINTERNAL_CMGR_STOP_COMPLETE:
#ifdef BRCM_PKTCBL_SUPPORT
               snprintf(evInfo, sizeof(evInfo), "MAJOR: Voice Thread Stopped Successfully.");
               voiceEventLogAddInfo( VOICELOGEVENT_VOICE_01, 0, evInfo, strlen(evInfo)+1 );
#endif /* BRCM_PKTCBL_SUPPORT */
               evt = eVOICEMAINFSMEVENT_INT_CMGR_STOPPED;
               break;

            default:
               voiceLogErr("invalid CMS_MSG_VOICE_INTERNAL event (%d)",
                            msgHdr->wordData);
               break;
         }
      }
      break;

      case CMS_MSG_DHCPC_STATE_CHANGED:
      case CMS_MSG_DHCP6C_STATE_CHANGED:
      case CMS_MSG_WAN_CONNECTION_UP:
      case CMS_MSG_WAN_CONNECTION_DOWN:
      case CMS_MSG_LAN_CONNECTION_UP:
      case CMS_MSG_LAN_CONNECTION_DOWN:
         evt = interfaceStateCheck(msgHdr);
         break;

      case CMS_MSG_VOICE_STOP:
         evt = eVOICEMAINFSMEVENT_VOICE_STOP;
         break;

      case CMS_MSG_VOICE_START:
         evt = eVOICEMAINFSMEVENT_VOICE_START;
         break;

      case CMS_MSG_VOICE_RESTART:
#ifdef BRCM_PKTCBL_SUPPORT
         switch (msgHdr->src)
         {
            case EID_VOICE_MD:
            case EID_VOICE_HAL_THREAD:
            {
               snprintf(evInfo, sizeof(evInfo), "MTA RESET: Initiated by application other than voice (CLI, MTA HAL API etc).");
               voiceEventLogAddInfo( VOICELOGEVENT_DIAG_EV_2, 0, evInfo, strlen(evInfo)+1 );
               break;
            }
            case EID_VOICE:
            {
               snprintf(evInfo, sizeof(evInfo), "MTA RESET: Proactive reset by voice application.");
               voiceEventLogAddInfo( VOICELOGEVENT_DIAG_EV_2, 0, evInfo, strlen(evInfo)+1 );
               break;
            }
            case EID_SNMPD:
            {
               snprintf(evInfo, sizeof(evInfo), "MTA RESET: SNMP Reset.");
               voiceEventLogAddInfo( VOICELOGEVENT_DIAG_EV_2, 0, evInfo, strlen(evInfo)+1 );
               break;
            }
            default:
               break;
         }
#endif /* BRCM_PKTCBL_SUPPORT */
         evt = eVOICEMAINFSMEVENT_VOICE_RESTART;
         break;

      case CMS_MSG_TERMINATE:
         // The voice app will get this message either on a whole system
         // shutdown, or a shutdown of just the voice component.
         cmsLog_notice("got CMS_MSG_TERMINATE from %d (0x%x): reply, cleanup, and exit.",
                       msgHdr->src, msgHdr->src);

         // Even though this function is called "DiagMsgReply", it still
         // does what we need, which is to just reply to sender.
         voiceMsgDiagMsgReply(msgHdr, 0);

         // The voice team is free to customize this next part or spread it
         // out to the rest of the code.  But basically, the app needs to
         // clean up any internal state, call cmsMdm_cleanup(), and exit.
         // Do not sleep and wait to be killed because comp_voice_md needs to
         // collect the voice app for synchronization purposes.
         cmsMdm_cleanup();
         exit(0);
         break;

      case CMS_MSG_VOICE_CALLMGR_RESTART:
         evt = eVOICEMAINFSMEVENT_CMGR_RESTART;
         break;

      case CMS_MSG_VOICE_CONFIG_CHANGED:
      {
         voiceLogDebug("CMS_MSG_VOICE_CONFIG_CHANGED msgHdr->wordData(%d)",
                       msgHdr->wordData);

         switch (msgHdr->wordData)
         {
            case CMSMSGVOICECONFIGCHANGED_GENERAL:
            case CMSMSGVOICECONFIGCHANGED_ROUTING:
               voiceChangedFlag = 1;
               break;

            case CMSMSGVOICECONFIGCHANGED_BOUNDIF:
            case CMSMSGVOICECONFIGCHANGED_MGTPROT:
               evt = eVOICEMAINFSMEVENT_VOICE_RESTART;
               break;

            case CMSMSGVOICECONFIGCHANGED_MODLOGLEVEL:
               // Update logging regardless of state
               updateVoiceLogLevel();

               evt = eVOICEMAINFSMEVENT_UPDATE_LOGGING;
               break;

            case CMSMSGVOICECONFIGCHANGED_GLOBLOGLEVEL:
               // ignore global log level setting
               voiceLogInfo("CMS_MSG_VOICE_CONFIG_CHANGED(%d) is ignored, using module specific logging level setting instead",
                           msgHdr->wordData);
               break;

#ifdef DMP_VOICE_SERVICE_2
            case CMSMSGVOICECONFIGCHANGED_CLEARMWI:
            case CMSMSGVOICECONFIGCHANGED_SETMWI:
            case CMSMSGVOICECONFIGCHANGED_SVCRESTART_MWI:
               voiceLogDebug("CMS_MSG_VOICE_CONFIG_CHANGED(%d) is clearMWI",
                           msgHdr->wordData);
               evt = eVOICEMAINFSMEVENT_CHANGE_VMWI;
               pData = (void *)msgHdr;
               break;
#endif /* DMP_VOICE_SERVICE_2 */

            case CMSMSGVOICECONFIGCHANGED_PCSCFDISC:
               /* 
                * This will cause eCMCMD_RESTART command to be sent to call
                *  manager by the main voice FSM. Alternative way to do it is to 
                *  ensure that eCMCMD_NEWCONFIG is sent to CM, which will only 
                *  reset individual accounts after all calls are complete in the system.
                * This alternative approach requires marking all accounts for reconfig
                */
               evt =  eVOICEMAINFSMEVENT_CONFIG_UPDATED;
               break;

            default:
               voiceLogErr("CMS_MSG_VOICE_CONFIG_CHANGED(%d) not handled",
                           msgHdr->wordData);
               break;
         }
      }
      break;

      case CMS_MSG_CONFIG_WRITTEN:
         /* TODO: Check if IP address was changed.  This is only necessary because static IP
          *       address changes are not triggering an appropriate interface change event. */
         evt = interfaceStateCheck(msgHdr);

         if (voiceChangedFlag)
         {
            if (eVOICEMAINFSMEVENT_NULL == evt)
            {
               evt = eVOICEMAINFSMEVENT_CONFIG_UPDATED;
            }
            voiceChangedFlag = 0;
         }
         break;

      case CMS_MSG_VOICE_DEFAULT:
         // This can be done at any time regardless of the state
         voiceMainFsmDoDefaults();

         DAL_VOICE_PARMS parmsList = { 0 };
         char voiceAppState[MAX_STR] = { 0 };
         CmsRet ret;

         voiceCmsAcquireLock();
         ret = dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);
         if ( ret == CMSRET_SUCCESS )
         {
            ret = dalVoice_GetVoiceAppState(&parmsList, voiceAppState, sizeof(voiceAppState));
            if (ret != CMSRET_SUCCESS 
               || (ret == CMSRET_SUCCESS 
                   && strcmp(voiceAppState, "IDLE") 
                   && strcmp(voiceAppState, "STOPPING")))
            {
               evt = eVOICEMAINFSMEVENT_VOICE_RESTART;
            }
         }
         voiceCmsReleaseLock();
         break;

      case CMS_MSG_VOICE_DIAG:
         pData = (void *)msgHdr;
         evt = eVOICEMAINFSMEVENT_DIAG_REQ;
         break;

      case CMS_MSG_VOICE_OMCI_GET_RTP_STATS:
         // This can be done at any time regardless of the state
         getOmciRtpStats(msgHdr);
         break;

      case CMS_MSG_VOICE_STATISTICS_RESET:
         // This can be done at any time regardless of the state
         /* Reset Stats in Dispatch for line inst */
         dispClearRtpStatsLineInst(msgHdr->wordData);
         break;

      case CMS_MSG_VOICE_OMCI_UPLD_COMPLETE:
         evt = eVOICEMAINFSMEVENT_OMCI_UPLD_COMPLETE;
         break;

#ifdef DMP_VOICE_SERVICE_2
      case CMS_MSG_VOICE_ANNOUNCE_DOWNLOAD:
      {
         BOS_BOOL bSetFromCfg = BOS_FALSE;

         // This can be done at any time regardless of the state

#ifdef BRCM_PKTCBL_SUPPORT
         bSetFromCfg = !voicePktcblIsTlvProcessed();
#endif /* BRCM_PKTCBL_SUPPORT */
         voiceAnnounceTftpUpdate( bSetFromCfg );
      }
      break;

      case CMS_MSG_VOICE_CODEC_PROFILE_DELETE:
      {
         UINT32 vpInst = msgHdr->wordData;
         voiceCodecProfileDelete( (int)vpInst );
      }
      break;

#endif /* DMP_VOICE_SERVICE_2 */

#ifdef BRCM_PKTCBL_SUPPORT
      case CMS_MSG_VOICE_PKTCBL_EVENT:
      {
         /* These events are not dependent on the voice state */
         switch (msgHdr->wordData)
         {
            case CMSMSGVOICEPKTCBLEVENT_RESETEVENTLOGTABLE:
               voiceEventLogClearAll();
               break;
            case CMSMSGVOICEPKTCBLEVENT_RESETEVENTDESCRTABLE:
               voiceEventLogInit(1);
               break;
            case CMSMSGVOICEPKTCBLEVENT_RESETVOICEAFTERONHOOK:
               snprintf(evInfo, sizeof(evInfo), "MTA RESET: SNMP Reset After onhook.");
               voiceEventLogAddInfo( VOICELOGEVENT_DIAG_EV_2, 0, evInfo, strlen(evInfo)+1 );
               /* Fall Thru. We only want to log reset event on RESETVOICEAFTERONHOOK */
            case CMSMSGVOICEPKTCBLEVENT_CANCELRESETVOICEAFTERONHOOK:
            case CMSMSGVOICEPKTCBLEVENT_FXSONHOOK:
               voicePktcblProcessSafeVoiceResetEvt(msgHdr);
               break;
            case CMSMSGVOICEPKTCBLEVENT_LOGREMOTESNMPSET:
               snprintf(evInfo, sizeof(evInfo), "Source IP %s", (char *)(msgHdr + 1));
               voiceEventLogAddInfo( VOICELOGEVENT_MTACONFIG, 0, evInfo, strlen(evInfo)+1 );
               break;
            default:
               voiceLogErr("Invalid CMS_MSG_VOICE_PKTCBL_EVENT type %d",
                           msgHdr->wordData);
               break;
         }
      }
      break;
#endif /* BRCM_PKTCBL_SUPPORT */

      case CMS_MSG_SYSTEM_BOOT:
      case CMS_MSG_GET_EVENT_STATUS:
         break;

      default:
         voiceLogErr("type(0x%08X) not handled", msgHdr->type);
         voiceLogErr("dst(%d), src(%d), wordData(%d), dataLength(%d)",
                     msgHdr->dst, msgHdr->src, msgHdr->wordData, msgHdr->dataLength);
         break;
   }

   // Call state handler
   if (eVOICEMAINFSMEVENT_NULL != evt)
   {
      voiceMainFsmHandleEvent(evt, pData);
   }

   return CMSRET_SUCCESS;
}

int voiceMsgSetTimer(int seconds, VOICEMAINFSMEVENT eEvent)
{
   int i = 0;

   // Find empty slot
   for (i = 0; i < MAX_TIMEOUT_TABLE_SIZE; i++)
   {
      if (!timeoutTable[i].timeout)
      {
         break;
      }
   }

   if (i == MAX_TIMEOUT_TABLE_SIZE)
   {
      voiceLogErr("Could not add timer %d, %d", seconds, eEvent);
      return -1;
   }
   else
   {
      timeoutTable[i].timeout = time(NULL) + seconds;
      timeoutTable[i].event = eEvent;

      voiceLogDebug("Adding %d: event(%d), timeout(0x%X)",
                    i, timeoutTable[i].event, timeoutTable[i].timeout);
   }

   // Update current timer
   updateTimeout();

   // Return the array index as the ID
   return i;
}

void voiceMsgDelTimer(int id)
{
   // The ID is the array index
   if (0 <= id && id < MAX_TIMEOUT_TABLE_SIZE && timeoutTable[id].timeout)
   {
      // Clear timer
      memset(&timeoutTable[id], 0, sizeof(timeoutTable[0]));

      // Update current timer
      updateTimeout();
   }
}

void voiceMsgClearAllTimers()
{
   // Clear timer array
   memset(timeoutTable, 0, sizeof(timeoutTable));

   // Update current timer
   updateTimeout();
}

void voiceMsgProcessTimeout()
{
#ifdef BRCM_PKTCBL_SUPPORT
   voicePktcblCheckSafeResetTimeout();
#endif

   if (timeout && time(NULL) >= timeout)
   {
      for (int i = 0; i < MAX_TIMEOUT_TABLE_SIZE; i++)
      {
         if (timeoutTable[i].timeout && time(NULL) >= timeoutTable[i].timeout)
         {
            VOICEMAINFSMEVENT event = timeoutTable[i].event;

            voiceLogNotice("Handling event %d", event);

            // Clear timer
            memset(&timeoutTable[i], 0, sizeof(timeoutTable[0]));

            /* Call state handler */
            voiceMainFsmHandleEvent(event, NULL);
         }
      }

      // Update current timer
      updateTimeout();
   }
}

void voiceMsgDiagMsgReply(CmsMsgHeader *msgHdr, CmsRet result)
{
   CmsRet ret;
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;

   /* Prepare response message */
   replyMsg.type = msgHdr->type;
   replyMsg.src = EID_VOICE;
   replyMsg.dst = msgHdr->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;
   replyMsg.wordData = result;

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      voiceLogErr("msg send failed, ret=%d",ret);
   }
}

void voiceMsgDiagMsgHandler(CmsMsgHeader *msgHdr)
{
   VoiceDiagMsgBody *diagMsg = (VoiceDiagMsgBody *) (msgHdr + 1);

   /*
    * Do a basic length check only. We do not want to check msgHdr->src
    *  because that parameter could be easily spoofed by potential attacker,
    *  so that would not prevent the attack, only giving a false sense of closure
    *  by stopping accidental senders
    */	
   if (msgHdr->dataLength != sizeof(VoiceDiagMsgBody))
   {
      voiceLogErr("reject VOICE_DIAG: short body src=0x%x dataLength=%u",
                  msgHdr->src, (unsigned)msgHdr->dataLength);
      voiceMsgDiagMsgReply(msgHdr, CMSRET_INVALID_ARGUMENTS);
      return;
   }

   voiceLogInfo("voice dataLength=%d msg type=%d",  msgHdr->dataLength, diagMsg->type);

   switch (diagMsg->type)
   {
#ifdef DMP_VOICE_SERVICE_2
      case VOICE_DIAG_LINE_TEST_CMD:
      {
         char eptcmd[40] = { 0 };
         int  eptnum, testid = 0;

         voiceLogDebug("testing request item %s", diagMsg->cmdLine);

         eptnum = msgHdr->wordData;
         if( !strcmp( diagMsg->cmdLine, MDMVS_HAZARD_POTENTIAL) )
         {
             testid = VRG_LT_VOLT;
         }
         else if( !strcmp( diagMsg->cmdLine, MDMVS_FOREIGN_VOLTAGE) )
         {
             testid = VRG_LT_VOLT;
         }
         else if( !strcmp( diagMsg->cmdLine, MDMVS_RESISTIVE_FAULTS) )
         {
             testid = VRG_LT_IMPEDANCE;
         }
         else if( !strcmp( diagMsg->cmdLine, MDMVS_OFF_HOOK) )
         {
             testid = VRG_LT_OFFHOOK;
         }
         else if( !strcmp( diagMsg->cmdLine, MDMVS_REN) )
         {
             testid = VRG_LT_REN;
         }
         else
         {
             voiceLogErr("invalid testing request item %s", diagMsg->cmdLine);
         }

         snprintf(eptcmd, sizeof(eptcmd), "linetest %d %d", eptnum, testid);

         voiceLogDebug("eptcmd (%s)", eptcmd);

         endptcmd( eptcmd );
      }
      break;
#endif /* DMP_VOICE_SERVICE_2 */

      case VOICE_DIAG_EPTCMD:
      {
         endptcmd(diagMsg->cmdLine);
      }
      break;
#ifdef BRCM_PROFILER_ENABLED
      case VOICE_DIAG_PROFILE:
      {
         voiceLogInfo( "VOICE_DIAG_PROFILE: %s",diagMsg->cmdLine );
         sip_profcmd(diagMsg->cmdLine);
      }
      break;
#endif
      case VOICE_DIAG_STUNLKUP:
         break;

      case VOICE_DIAG_STATS_SHOW:
      {
         if( strstr( diagMsg->cmdLine, "memstats" ) != NULL )
         {
#ifdef BRCM_VOICE_MEM_DEBUG
            mdbg_showstats(VERBOSITY_FULL);
#else
            voiceLogWarning( "No stats available - BRCM_VOICE_MEM_DEBUG is disabled." );
#endif
         }
         else if( strstr( diagMsg->cmdLine, "cctkcmstats" ) != NULL )
         {
            CMGRSHOWSTATUS statusObj;

            statusObj.bShowCmgr = BOS_TRUE;
            statusObj.bShowCctk = BOS_TRUE;
            cmgrCmd(eCMCMD_STATUS, &statusObj);
         }
      }
      break;

      case VOICE_DIAG_EPTPROV:
      {
         voiceLogInfo( "VOICE_DIAG_EPTPROV: %s",diagMsg->cmdLine );
         endptprov(diagMsg->cmdLine);
      }
      break;

      default:
         break;
   } /* switch diagMsg->type */
}

void voiceMsgClearVoiceChangedFlag()
{
   voiceChangedFlag = 0;
}
