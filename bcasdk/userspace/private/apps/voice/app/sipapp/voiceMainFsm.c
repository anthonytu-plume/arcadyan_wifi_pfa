/****************************************************************************
*
* <:copyright-BRCM:2019:proprietary:sip
* 
*    Copyright (c) 2019 Broadcom 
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
*    Filename: voiceMainFsm.c
*
****************************************************************************
*    Description:
*
*     This file contains the main FSM processing functions for the voice
*     application.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <cmgrApi.h>
#include <voice.h>
#include <voiceEnv.h>
#include <voiceUtil.h>
#include <voiceMainFsm.h>
#include <voiceMsgProcess.h>
#include <voiceCmInterface.h>
#include <voiceSysAccess.h>
#include <voiceDispatch.h>
#include <voiceAnnounce.h>
#ifdef DMP_VOICE_SERVICE_2
#include <voiceDispatchRouting2.h>
#else  /* DMP_VOICE_SERVICE_2 */
#include <voiceDispatchRouting.h>
#endif /* DMP_VOICE_SERVICE_2 */
#if BRCM_VOICE_DECT_SUPPORT
#include <voiceCmInterfaceDECT.h>
#endif /* BRCM_VOICE_DECT_SUPPORT  */
#ifdef BRCM_PKTCBL_SUPPORT
#include <voicePktcbl.h>
#include <voiceEventLog.h>
#include <pcscfDiscovery.h>
#endif /* BRCM_PKTCBL_SUPPORT */

/* ---- Private Constants -------------------------- */
#define MAX_NUM_CM_RESTARTS  5
#define MAX_SIPCERT_LEN      4096
#define CERT_RETRY_SEC       1
#define MAX_PROV_RETRIES     5
#define PKTCBL_PROV_RETRY_SEC 5
#define SNMP_PORT            161
#define IDLE_LINES_CHECK_SEC 10

/* ---- Private Types -------------------------- */

typedef enum
{
   eFSMSTATE_IDLE,                  /* Idle state: will remain in this state
                                    ** until a start event is received.  If this
                                    ** state was entered because of a restart
                                    ** request then it will exit immediately and
                                    ** perform provisioning or starting (call
                                    ** manager) as required.
                                    */
   eFSMSTATE_PROVISIONING,          /* Provisioning state: will remain in this state
                                    ** until a valid IP address is available and the
                                    ** provisioning has completed.
                                    */
   eFSMSTATE_STARTING,              /* Starting state: will remain in this state
                                    ** while the call manager is starting.  Will
                                    ** exit this state when call manager startup
                                    ** has completed.
                                    */
   eFSMSTATE_ACTIVE,                /* Active state: will remain in this state while
                                    ** the call manager is running.  Will exit when
                                    ** the call manager needs to be shutdown or
                                    ** restarted.
                                    */
   eFSMSTATE_STOPPING,              /* Stopping state: will remain in this state
                                    ** while the call manager is shutting down.
                                    ** Will exit when the call manager shutdown has
                                    ** completed.
                                    */

   eFSMSTATE_NULL,                  /* INTERNAL */
   eFSMSTATE_SIZE = eFSMSTATE_NULL  /* INTERNAL */
} FSM_STATE;

/**********************************************************************************
** FUNCTION:   CURRSTATEFUNC
**
** PURPOSE:    Function for handling state machine event in the current state.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:
***********************************************************************************/
typedef FSM_STATE ( *CURRSTATEFUNC )( VOICEMAINFSMEVENT eEvent,
                                      void *pData );

/**********************************************************************************
** FUNCTION:   ENTRYSTATEFUNC
**
** PURPOSE:    State entry function handler.  Function for handling a state machine
**             transition into the next state.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
typedef void ( *ENTRYSTATEFUNC )( FSM_STATE prevState,
                                 VOICEMAINFSMEVENT eEvent,
                                 void *pData );

/* State transition:
 *
 *    State A ----- event -----> State B
 *
 *    Procedure:
 *       - Current state is State A
 *       - Execute currFunc(event) for State A
 *       - Update current state to State B
 *       - Execute entryFunc(event) for State B
 *
 *    Note:
 *       - Every state has a current state function handler and a entry/next
 *         state function handler.
 */
typedef struct
{
   CURRSTATEFUNC currFunc;   /* current state function pointer */
   ENTRYSTATEFUNC entryFunc; /* next state entry function pointer */
   char name[20];            /* state name */
} STATESTRUCT;

typedef struct
{
   VOICEMAINFSMEVENT stopReason;    /* Reason stop was triggered */
   BOS_BOOL bStartOnIfReady;        /* True if voice should start when IF is ready */
} IDLESTRUCT;

typedef struct
{
   BOS_BOOL bIfReady;         /* True if IF is ready */
   BOS_BOOL bProvComplete;    /* True if external provisioning complete was received */
   BOS_BOOL bCertReady;       /* True if TLS is disabled or TLS is enabled and certificates are ready */
   BOS_BOOL bPcscfDiscoveryComplete;    /* True if PCSCF discovery process completed successfully */
   int      nProvRetryCnt;    /* Provisioning retry count */
} PROVSTRUCT;

typedef struct
{
   BOS_UINT8 numCmRestarts;   /* Count of call manager restarts */
   CmsMsgType delayedMsg;     /* Delayed message to be resent */
} STARTINGSTRUCT;

typedef struct
{
   BOS_BOOL bIsRestarting;             /* True if call manager restart is in progress */
   BOS_BOOL bCmgrSafeResetPending;     /* True if the system is waiting for voice lines to go idle, with intention of resetting call manager after that */
   CmsMsgType delayedMsg;              /* Delayed message to be resent */
} ACTIVESTRUCT;

/* ---- Private Function Prototypes -------------------------- */

static FSM_STATE currStateFuncIdle(VOICEMAINFSMEVENT eEvent, void *pData);
static FSM_STATE currStateFuncProvisioning(VOICEMAINFSMEVENT eEvent, void *pData);
static FSM_STATE currStateFuncStarting(VOICEMAINFSMEVENT eEvent, void *pData);
static FSM_STATE currStateFuncActive(VOICEMAINFSMEVENT eEvent, void *pData);
static FSM_STATE currStateFuncStopping(VOICEMAINFSMEVENT eEvent, void *pData);

static void entryStateFuncIdle(FSM_STATE prevState, VOICEMAINFSMEVENT eEvent, void *pData);
static void entryStateFuncProvisioning(FSM_STATE prevState, VOICEMAINFSMEVENT eEvent, void *pData);
static void entryStateFuncStarting(FSM_STATE prevState, VOICEMAINFSMEVENT eEvent, void *pData);
static void entryStateFuncActive(FSM_STATE prevState, VOICEMAINFSMEVENT eEvent, void *pData);
static void entryStateFuncStopping(FSM_STATE prevState, VOICEMAINFSMEVENT eEvent, void *pData);

static void voiceHandleMWICommands( CmsMsgHeader *msgHdr );
/* ---- Private Variables ------------------------------------ */

static STATESTRUCT stateFuncArray[eFSMSTATE_SIZE] = {
      {currStateFuncIdle,         entryStateFuncIdle,         "IDLE"        },  /* eFSMSTATE_IDLE         */
      {currStateFuncProvisioning, entryStateFuncProvisioning, "PROVISIONING"},  /* eFSMSTATE_PROVISIONING */
      {currStateFuncStarting,     entryStateFuncStarting,     "STARTING"    },  /* eFSMSTATE_STARTING     */
      {currStateFuncActive,       entryStateFuncActive,       "ACTIVE"      },  /* eFSMSTATE_ACTIVE       */
      {currStateFuncStopping,     entryStateFuncStopping,     "STOPPING"    },  /* eFSMSTATE_STOPPING     */
};

static IDLESTRUCT idleCtrlBlk = { eVOICEMAINFSMEVENT_NULL, BOS_FALSE };
static PROVSTRUCT provCtrlBlk = { BOS_FALSE, BOS_FALSE, BOS_FALSE };
static STARTINGSTRUCT startingCtrlBlk = { 0, 0 };
static ACTIVESTRUCT activeCtrlBlk = { BOS_FALSE, BOS_FALSE, 0 };

/* ---- Private Functions ------------------------------------ */

/**********************************************************************************
** FUNCTION:   resetBoundIpAddress
**
** PURPOSE:    Helper function to reset bound IP address.
**
** PARAMETERS: None
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
static void resetBoundIpAddress()
{
   DAL_VOICE_PARMS parmsList = { 0 };
   CmsRet ret;

   // Acquire lock
   voiceCmsAcquireLock();

   ret = dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);

   if (CMSRET_SUCCESS == ret)
   {
      dalVoice_SetBoundIPAddr(&parmsList, "");
   }

   // Release lock
   voiceCmsReleaseLock();
}

/**********************************************************************************
** FUNCTION:   isOmciProt
**
** PURPOSE:    Helper function to see if the OMCI management protocol is set.
**
** PARAMETERS: None
**
** RETURNS:    BOS_TRUE if in OMCI protocol mode, BOS_FALSE otherwise.
**
** NOTE:
***********************************************************************************/
static BOS_BOOL isOmciProt()
{
   BOS_BOOL bRes = BOS_FALSE;
   DAL_VOICE_PARMS parmsList = { 0 };
   char mgtprot[MAX_STR] = { 0 };
   CmsRet ret;

   // Acquire lock
   voiceCmsAcquireLock();

   ret = dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);

   if (CMSRET_SUCCESS == ret)
   {
      ret = dalVoice_GetManagementProtocol(&parmsList, mgtprot, sizeof(mgtprot));
   }

   // Release lock
   voiceCmsReleaseLock();

   if (CMSRET_SUCCESS == ret && !strcmp(MDMVS_OMCI, mgtprot))
   {
      bRes = BOS_TRUE;
   }

   return bRes;
}

/**********************************************************************************
** FUNCTION:   getBoundIfName
**
** PURPOSE:    Helper function to get voice boundIfName from MDM.
**
** PARAMETERS: boundIfName - buffer to copy voice boundIfName into
**             nameLen - length of boundIfName buffer
**
** RETURNS:    Nothing.
**
** NOTE:
***********************************************************************************/
static void getBoundIfName( char *boundIfName, BOS_UINT32 nameLen )
{
   if ( !boundIfName || !nameLen )
   {
      return;
   }

   CmsRet ret;
   DAL_VOICE_PARMS parmsList; /* Used for dal functions */
   memset( &parmsList, 0, sizeof(parmsList) );

   /* Acquire lock */
   voiceCmsAcquireLock();

#ifdef DMP_VOICE_SERVICE_2
   int spInst = -1;
   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;
#endif /* DMP_VOICE_SERVICE_2 */

   // Get voice bound interface name
   ret = dalVoice_GetBoundIfName( &parmsList, boundIfName, nameLen );

   /* Release lock */
   voiceCmsReleaseLock();

   if ( ret != CMSRET_SUCCESS )
   {
      voiceLogErr( "Error in getting bound interface name, spInst = %d, ret=0x%08x",
         parmsList.op[0], ret );
   }
}

/**********************************************************************************
** FUNCTION:   isLANMode
**
** PURPOSE:    Helper function to see if the voice bound interface mode is LAN.
**
** PARAMETERS: None
**
** RETURNS:    BOS_TRUE if in LAN mode, BOS_FALSE otherwise.
**
** NOTE:
***********************************************************************************/
static BOS_BOOL isLANMode()
{
   char boundIfName[MAX_STR] = { 0 };

   getBoundIfName( boundIfName, sizeof(boundIfName) );

   return ( 0 == strcasecmp( MDMVS_LAN, boundIfName ) );
}

/**********************************************************************************
** FUNCTION:   resetReadonlyStatus
**
** PURPOSE:    Handler for clearing the read only parameters.
**
** PARAMETERS: None
**
** RETURNS:    None.
**
** NOTE:       None
***********************************************************************************/
static void resetReadonlyStatus()
{
   int vpInst, lineInst, numAcc, lineNo;
   DAL_VOICE_PARMS parms; /* Used for dal functions */

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Get voice service instance */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;

   /* Get max accounts per service provider */
   dalVoice_GetNumAccPerSrvProv( 0, &numAcc );

   for (lineNo = 0; lineNo < numAcc; lineNo++)
   {
      /* Get line instance */
      dalVoice_mapAcntNumToLineInst( vpInst, lineNo, &lineInst );
      parms.op[1] = lineInst;

#ifdef DMP_VOICE_SERVICE_2
      /* TR104v2 */
      dalVoice_SetSipClientStatus(&parms, MDMVS_DISABLED);
      dalVoice_SetCallCtrlLineCallStatus(&parms, MDMVS_IDLE);
#else  /* DMP_VOICE_SERVICE_2 */
      /* TR104v1 */
      dalVoice_SetVlVoipStatus(&parms, MDMVS_DISABLED);
      dalVoice_SetVlCallStatus(&parms, MDMVS_IDLE);
#endif /* DMP_VOICE_SERVICE_2 */
   }

   /* Release lock */
   voiceCmsReleaseLock();
}

/*****************************************************************************
* FUNCTION:    checkAndSetDefaults
*
* PURPOSE:     Check if defaults need to be applied and apply them as
*              necessary.
*
* PARAMETERS:  None
*
* RETURNS:     Nothing
*
* NOTE:        None
*****************************************************************************/
static void checkAndSetDefaults()
{
#ifdef DMP_VOICE_SERVICE_2
   /* TR104v2 */

   int spInst, netNum, clientNum;
   DAL_VOICE_PARMS parmsList = { 0 }; /* Used for dal functions */
   BOS_BOOL bDoDefault = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;
   dalVoice_GetNumSipNetwork( &parmsList, &netNum );
   dalVoice_GetNumSipClient( &parmsList, &clientNum );

   /* Release lock */
   voiceCmsReleaseLock();

   /* Determine if defaults need to be set */
   if ( voiceUtilIsPktcblMode() )
   {
      /* For PacketCable mode */
      bDoDefault = BOS_TRUE;
   }
   else if ( netNum <= 0 && clientNum <=0 )
   {
      voiceLogNotice("No SIP configured, set default value\n");
      bDoDefault = BOS_TRUE;
   }

   if ( bDoDefault )
   {
      voiceMainFsmDoDefaults();
   }
#endif /* DMP_VOICE_SERVICE_2 */

   /* Clear read-only status parameters */
   resetReadonlyStatus();
}

/**********************************************************************************
** FUNCTION:   basicInitializations
**
** PURPOSE:    Basic initializations when entering provisioning state.
**
** PARAMETERS: None.
**
** RETURNS:    None.
**
** NOTE:       There are no deinitializations associated with this function.  This
**             function can be called multiple times as necessary.
**
**             The operations in this function should not depend on the existence
**             of a valid interface state.
***********************************************************************************/
static void basicInitializations()
{
   /* Apply defaults if necessary */
   checkAndSetDefaults();

   /* Clear current bound IP address */
   resetBoundIpAddress();

   /* Clear all timers */
   voiceMsgClearAllTimers();

#ifdef DMP_VOICE_SERVICE_2
   /* Initialize the voice announcement map. */
   voiceAnnounceMapInit();
#endif /* DMP_VOICE_SERVICE_2 */

#ifdef BRCM_PKTCBL_SUPPORT
   /* If PCSCF Discovery was running, stop it. */
   pcscfDiscoveryDeinit();
#endif /* BRCM_PKTCBL_SUPPORT */
}

/**********************************************************************************
** FUNCTION:   saveState
**
** PURPOSE:    Helper function to save the current state to MDM.
**
** PARAMETERS: eState - State to save
**
** RETURNS:    None
**
** NOTE:
***********************************************************************************/
static void saveState(FSM_STATE eState)
{
   DAL_VOICE_PARMS parmsList = { 0 };
   CmsRet ret;

   // Acquire lock
   voiceCmsAcquireLock();

   ret = dalVoice_mapSpNumToVpInst(0, &parmsList.op[0]);

   if (CMSRET_SUCCESS == ret)
   {
      dalVoice_SetVoiceAppState(&parmsList, stateFuncArray[eState].name);
   }

   // Release lock
   voiceCmsReleaseLock();

#ifdef DMP_VOICE_SERVICE_2
   if (CMSRET_SUCCESS == ret)
   {
      char operStat[32];

      switch (eState)
      {
         case eFSMSTATE_IDLE:
            /* Assume there is an error if the state stays in IDLE */
            snprintf( operStat, sizeof(operStat), "%s", MDMVS_MTAERROR );
            break;
         case eFSMSTATE_PROVISIONING:
            snprintf( operStat, sizeof(operStat), "%s", MDMVS_MTAINIT );
            break;
         case eFSMSTATE_STARTING:
            snprintf( operStat, sizeof(operStat), "%s", MDMVS_MTASTART );
            break;
         case eFSMSTATE_ACTIVE:
         case eFSMSTATE_STOPPING:
            snprintf( operStat, sizeof(operStat), "%s", MDMVS_MTACOMPLETE );
            break;
         default:
            snprintf( operStat, sizeof(operStat), "%s", MDMVS_MTAERROR );
            break;
      }

      /* Set string */
      voiceCmsAcquireLock();
      dalVoice_SetMtaOperationalStatus(&parmsList, operStat);
      voiceCmsReleaseLock();
   }
#endif
}

/**********************************************************************************
** FUNCTION:   checkAndSendProvComplete
**
** PURPOSE:    Helper function to check if all provisioning conditions have been
**             and then send provisioning complete message.
**
** PARAMETERS: None
**
** RETURNS:    None
**
** NOTE:
***********************************************************************************/
static void checkAndSendProvComplete()
{
   voiceLogDebug("bIfReady(%d), bProvComplete(%d), bCertReady(%d), bPcscfDiscoveryComplete(%d)",
                  provCtrlBlk.bIfReady, provCtrlBlk.bProvComplete, provCtrlBlk.bCertReady, provCtrlBlk.bPcscfDiscoveryComplete);
 
   if (provCtrlBlk.bIfReady && provCtrlBlk.bProvComplete && provCtrlBlk.bCertReady && provCtrlBlk.bPcscfDiscoveryComplete)
   {
      voiceMsgSendIntMsg(CMSMSGVOICEINTERNAL_PROV_COMPLETE);
   }
}

/**********************************************************************************
** FUNCTION:   checkAndSetCertReady
**
** PURPOSE:    Helper function to check if TLS is enabled and set the CertReady
**             flag appropriately.  Will also kick off polling if required.
**
** PARAMETERS: None
**
** RETURNS:    None
**
** NOTE:
***********************************************************************************/
static void checkAndSetCertReady()
{
   BOS_BOOL bTlsEn = BOS_FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   /* get the first object */
   voiceCmsAcquireLock();
#ifdef DMP_VOICE_SERVICE_2
   SIPNetworkObject *pObj = NULL;
   ret = cmsObj_getNext(MDMOID_SIP_NETWORK, &iidStack, (void **) &pObj);
#else  /* DMP_VOICE_SERVICE_2 */
   VoiceProfSipObject *pObj = NULL;
   ret = cmsObj_getNext(MDMOID_VOICE_PROF_SIP, &iidStack, (void **) &pObj);
#endif /* DMP_VOICE_SERVICE_2 */
   voiceCmsReleaseLock();

   if (CMSRET_SUCCESS == ret)
   {
      if (pObj && pObj->registrarServerTransport
          && !strcmp(pObj->registrarServerTransport, MDMVS_TLS))
      {
         bTlsEn = BOS_TRUE;
      }

      cmsObj_free((void **) &pObj);
   }
   else
   {
      voiceLogErr("cmsObj_getNext() failed, ret(%d)", ret);
   }

   /* Set cert ready flag */
   if (bTlsEn)
   {
      provCtrlBlk.bCertReady = BOS_FALSE;
   }
   else
   {
      provCtrlBlk.bCertReady = BOS_TRUE;
   }

   if (bTlsEn && !provCtrlBlk.bCertReady)
   {
      char privKey[MAX_SIPCERT_LEN] = { 0 };
      char certCont[MAX_SIPCERT_LEN] = { 0 };
      char trustedCert[MAX_SIPCERT_LEN] = { 0 };

      voiceSysAccessGetCertInfo(privKey, certCont, trustedCert, MAX_SIPCERT_LEN);

      if (0 == privKey[0] || 0 == certCont[0] || 0 == trustedCert[0])
      {
         voiceLogNotice("TLS enabled but no valid certificates were found."
                        "  Waiting %d seconds to try again.", CERT_RETRY_SEC);

#if BRCM_BDK_BUILD
         /* Certificates are not valid, trigger refresh */
         voiceMsgSendToCbThread(CMS_MSG_VOICE_BDK_CERT_REFRESH, 0);
#endif /* BRCM_BDK_BUILD */

         /* Set timeout */
         voiceMsgSetTimer(CERT_RETRY_SEC, eVOICEMAINFSMEVENT_INT_TIMEOUT_CERT_RETRY);
      }
      else
      {
         provCtrlBlk.bCertReady = BOS_TRUE;
      }
   }

   voiceLogDebug("Exit: bCertReady(%d)", provCtrlBlk.bCertReady);
}

/**********************************************************************************
** FUNCTION:   doProvisioning
**
** PURPOSE:    Do provisioning.
**
** PARAMETERS: None.
**
** RETURNS:    BOS_TRUE if successful, BOS_FALSE otherwise.
**
** NOTE:       None
***********************************************************************************/
static BOS_BOOL doProvisioning()
{
   /* Assume provisioning has been completed by default */
   int nProvSuccess = 1;

   if (isOmciProt())
   {
      /* Need to wait for the eVOICEMAINFSMEVENT_OMCI_UPLD_COMPLETE signal */
      nProvSuccess = 0;
   }
   else if (voiceUtilIsPktcblMode())
   {
      nProvSuccess = 0;

#ifdef BRCM_PKTCBL_SUPPORT
      /* Initialize event log */
      if (!voiceEventLogInit(0))
      {
         /* Event log init failed.  Don't retry and stay
          * in PROVISIONING state.
          */
         return BOS_FALSE;
      }

      /* Start provisioning */
      nProvSuccess = voicePktcblStartProv(SNMP_PORT);
      if (-1 == nProvSuccess)
      {
         /* Provisioning init failed.  Don't retry and stay
          * in PROVISIONING state.
          */
         return BOS_FALSE;
      }
#endif /* BRCM_PKTCBL_SUPPORT */

      if (!nProvSuccess)
      {
         if (MAX_PROV_RETRIES > provCtrlBlk.nProvRetryCnt)
         {
            // Set a timer to retry
            voiceLogNotice("Setting Provisioning retry for %d seconds", PKTCBL_PROV_RETRY_SEC);
            voiceMsgSetTimer(PKTCBL_PROV_RETRY_SEC, eVOICEMAINFSMEVENT_INT_TIMEOUT_PROV_RETRY);

            provCtrlBlk.nProvRetryCnt++;
         }
         else
         {
            nProvSuccess = 1;
         }
      }
      else
      {
         if (voiceUtilIsComcastMode() && !isLANMode())
         {
#ifdef BRCM_PKTCBL_SUPPORT
            /*
            **  Kickoff PCSCF discovery task
            */
            voiceLogStr("Begin PCSCF Discovery...");
            pcscfDiscoveryInit();
#endif /* BRCM_PKTCBL_SUPPORT */
         }
      }
   }

   return nProvSuccess ? BOS_TRUE : BOS_FALSE;
}

/**********************************************************************************
** FUNCTION:   currStateFuncIdle
**
** PURPOSE:    Handler for state eFSMSTATE_IDLE.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional event data (may be NULL)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:       This state will wait until a user operation is requested.
***********************************************************************************/
static FSM_STATE currStateFuncIdle(VOICEMAINFSMEVENT eEvent,
                                   void *pData)
{
   FSM_STATE nextState = eFSMSTATE_NULL;

   voiceLogNotice("eEvent(%d), pData(%p)", eEvent, pData);

   switch (eEvent)
   {
      case eVOICEMAINFSMEVENT_VOICE_START:
      case eVOICEMAINFSMEVENT_VOICE_RESTART:
         /* STATE TRANSITION */
         nextState = eFSMSTATE_PROVISIONING;
         break;

      case eVOICEMAINFSMEVENT_CMGR_RESTART:
         /* STATE TRANSITION */
         nextState = eFSMSTATE_STARTING;
         break;

      case eVOICEMAINFSMEVENT_DIAG_REQ:
         voiceMsgDiagMsgReply((CmsMsgHeader *)pData, CMSRET_REQUEST_DENIED);
         break;

      case eVOICEMAINFSMEVENT_IF_READY:
         if (idleCtrlBlk.bStartOnIfReady)
         {
            idleCtrlBlk.bStartOnIfReady = BOS_FALSE;

            /* STATE TRANSITION */
            nextState = eFSMSTATE_STARTING;
         }
         break;

      case eVOICEMAINFSMEVENT_VOICE_STOP:
      case eVOICEMAINFSMEVENT_IF_NOT_READY:
      case eVOICEMAINFSMEVENT_IF_CHANGE:
      case eVOICEMAINFSMEVENT_UPDATE_LOGGING:
      case eVOICEMAINFSMEVENT_CONFIG_UPDATED:
      case eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK:
         /* Ignore */
         break;

      default:
         voiceLogErr("eEvent(%d) not handled", eEvent);
         break;
   }

   return nextState;
}

/**********************************************************************************
** FUNCTION:   entryStateFuncIdle
**
** PURPOSE:    Handler for entry into state eFSMSTATE_IDLE.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:       Need to check reason for coming to this state and trigger a restart
**             if required.
***********************************************************************************/
static void entryStateFuncIdle(FSM_STATE prevState,
                              VOICEMAINFSMEVENT eEvent,
                              void *pData)
{
   voiceLogNotice("prevState(%d), eEvent(%d), pData(%p), stopReason(%d)",
                  prevState, eEvent, pData, idleCtrlBlk.stopReason);

   // Reset start on IF ready
   idleCtrlBlk.bStartOnIfReady = BOS_FALSE;

#ifdef BRCM_PKTCBL_SUPPORT
   /* If PCSCF Discovery was running, stop it. */
   pcscfDiscoveryDeinit();
#endif /* BRCM_PKTCBL_SUPPORT */

   if (eVOICEMAINFSMEVENT_INT_CMGR_STOPPED == eEvent)
   {
      /* Check stop reason */
      switch (idleCtrlBlk.stopReason)
      {
         case eVOICEMAINFSMEVENT_VOICE_START:
            voiceMsgSendToVoice(CMS_MSG_VOICE_START, 0);
            break;

         case eVOICEMAINFSMEVENT_VOICE_RESTART:
            voiceMsgSendToVoice(CMS_MSG_VOICE_RESTART, 0);
            break;

         case eVOICEMAINFSMEVENT_IF_CHANGE:
         case eVOICEMAINFSMEVENT_CMGR_RESTART:
         case eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED:
            voiceMsgSendToVoice(CMS_MSG_VOICE_CALLMGR_RESTART, 0);
            break;

         case eVOICEMAINFSMEVENT_IF_NOT_READY:
            idleCtrlBlk.bStartOnIfReady = BOS_TRUE;
            break;

         default:
            /* Do nothing */
            break;
      }
   }

   // Reset stop reason
   idleCtrlBlk.stopReason = eVOICEMAINFSMEVENT_NULL;
   
   /* Clear read-only status parameters */
   resetReadonlyStatus();
}

/**********************************************************************************
** FUNCTION:   currStateFuncProvisioning
**
** PURPOSE:    Handler for state eFSMSTATE_PROVISIONING.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional event data (may be NULL)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:       This state will do all necessary provisioning either for OMCI, TR69,
**             or PKTCBL.  It will only exit this state when the provisioning
**             completes.  This includes getting a valid voice interface.
***********************************************************************************/
static FSM_STATE currStateFuncProvisioning(VOICEMAINFSMEVENT eEvent,
                                           void *pData)
{
   FSM_STATE nextState = eFSMSTATE_NULL;

   voiceLogNotice("eEvent(%d), pData(%p)", eEvent, pData);

   switch (eEvent)
   {
      case eVOICEMAINFSMEVENT_IF_READY:
         if (!provCtrlBlk.bIfReady)
         {
            /* Start provisioning */
            provCtrlBlk.bIfReady = BOS_TRUE;

            // Mode specific provisioning
            if (!provCtrlBlk.bProvComplete)
            {
               provCtrlBlk.bProvComplete = doProvisioning();
            }

            /* Only continue if all conditions have been met */
            checkAndSendProvComplete();
         }
         break;

      case eVOICEMAINFSMEVENT_INT_PCSCFDISCOVERY_COMPLETE:
         if (!provCtrlBlk.bPcscfDiscoveryComplete)
         {
            provCtrlBlk.bPcscfDiscoveryComplete = BOS_TRUE;

            /* Only continue if all conditions have been met */
            checkAndSendProvComplete();
         }
         break;

      case eVOICEMAINFSMEVENT_OMCI_UPLD_COMPLETE:
         if (!provCtrlBlk.bProvComplete)
         {
            provCtrlBlk.bProvComplete = BOS_TRUE;

            /* Only continue if all conditions have been met */
            checkAndSendProvComplete();
         }
         break;

      case eVOICEMAINFSMEVENT_INT_TIMEOUT_CERT_RETRY:
         checkAndSetCertReady();

         /* Only continue if all conditions have been met */
         checkAndSendProvComplete();
         break;

      case eVOICEMAINFSMEVENT_INT_TIMEOUT_PROV_RETRY:
         if (!provCtrlBlk.bProvComplete)
         {
            provCtrlBlk.bProvComplete = doProvisioning();
         }

         /* Only continue if all conditions have been met */
         checkAndSendProvComplete();
         break;

      case eVOICEMAINFSMEVENT_INT_PROV_COMPLETE:
         /* Clear the voice changed flag, as provisioning is complete. */
         voiceMsgClearVoiceChangedFlag();
         
         /* STATE TRANSITION */
         nextState = eFSMSTATE_STARTING;
         break;

      case eVOICEMAINFSMEVENT_VOICE_STOP:
         /* STATE TRANSITION */
         nextState = eFSMSTATE_IDLE;
         break;

      case eVOICEMAINFSMEVENT_VOICE_RESTART:
         /* Restart provisioning */
         /* STATE TRANSITION */
         nextState = eFSMSTATE_PROVISIONING;
         break;

      case eVOICEMAINFSMEVENT_DIAG_REQ:
         voiceMsgDiagMsgReply((CmsMsgHeader *)pData, CMSRET_REQUEST_DENIED);
         break;

      case eVOICEMAINFSMEVENT_IF_NOT_READY:
         provCtrlBlk.bIfReady = BOS_FALSE;
         break;

      case eVOICEMAINFSMEVENT_VOICE_START:
      case eVOICEMAINFSMEVENT_CMGR_RESTART:
      case eVOICEMAINFSMEVENT_UPDATE_LOGGING:
      case eVOICEMAINFSMEVENT_CONFIG_UPDATED:
      case eVOICEMAINFSMEVENT_IF_CHANGE:
      case eVOICEMAINFSMEVENT_CHANGE_VMWI:
      case eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK:
         /* Ignore */
         break;

      default:
         voiceLogErr("eEvent(%d) not handled", eEvent);
         break;
   }

   return nextState;
}

/**********************************************************************************
** FUNCTION:   entryStateFuncProvisioning
**
** PURPOSE:    Handler for entry into state eFSMSTATE_PROVISIONING.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:       This functioning will initiate the interface check.
***********************************************************************************/
static void entryStateFuncProvisioning(FSM_STATE prevState,
                                      VOICEMAINFSMEVENT eEvent,
                                      void *pData)
{
   /* Regardless of how we got into this state, we will want to do the same thing */

   // Basic initializations
   basicInitializations();

   /* Reset provisioning control block */
   provCtrlBlk.bIfReady = BOS_FALSE;
   provCtrlBlk.bProvComplete = BOS_FALSE;
   /* PCSCF discovery is a Comcast specific feature and is skipped in non-Comcast mode */
   if (voiceUtilIsComcastMode())
   {
      provCtrlBlk.bPcscfDiscoveryComplete = BOS_FALSE;
   }
   else
   {
      /* 
       * In Comcast mode, bPcscfDiscoveryComplete is BOS_FALSE until PCSCF discovery completes. 
       *  In modes other than Comcast, bPcscfDiscoveryComplete is always BOS_TRUE
       */
      provCtrlBlk.bPcscfDiscoveryComplete = BOS_TRUE;
   }
   provCtrlBlk.nProvRetryCnt = 0;
   checkAndSetCertReady();

   /* Trigger an interface check */
   voiceMsgSendIntMsg(CMSMSGVOICEINTERNAL_IF_CHECK);
}

/**********************************************************************************
** FUNCTION:   currStateFuncStarting
**
** PURPOSE:    Handler for state eFSMSTATE_STARTING.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional event data (may be NULL)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:       This state is responsible for initializing and starting the dispatch
**             and call manager.  It will only exit this state when these functions
**             complete.  Call manager restart will be ignored in this state
**             because it is already being started.
***********************************************************************************/
static FSM_STATE currStateFuncStarting (VOICEMAINFSMEVENT eEvent,
                                        void *pData)
{
   FSM_STATE nextState = eFSMSTATE_NULL;

   voiceLogNotice("eEvent(%d), pData(%p)", eEvent, pData);

   switch (eEvent)
   {
      case eVOICEMAINFSMEVENT_INT_CMGR_START_SUCCESS:
      case eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED:
      {
         /* Set next state */
         if (eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED == eEvent)
         {
            /* STATE TRANSITION */
            nextState = eFSMSTATE_STOPPING;

            if (startingCtrlBlk.numCmRestarts < MAX_NUM_CM_RESTARTS)
            {
               /* Increment counter */
               startingCtrlBlk.numCmRestarts++;

               voiceLogErr("CMGR startup failed, retry number %d...", startingCtrlBlk.numCmRestarts);
            }
            else
            {
               /* Max retries have been reached, stop voice unless a restart
                * was requested */
               if (CMS_MSG_VOICE_RESTART != startingCtrlBlk.delayedMsg)
               {
                  /* Send voice stop */
                  voiceMsgSendToVoice(CMS_MSG_VOICE_STOP, 0);

                  startingCtrlBlk.delayedMsg = 0;
               }

               voiceLogErr("CMGR startup failed, no more retries");
            }
         }
         else
         {
            /* STATE TRANSITION */
            nextState = eFSMSTATE_ACTIVE;

            /* Reset counter */
            startingCtrlBlk.numCmRestarts = 0;
         }

         /* Handle delayed event */
         if (startingCtrlBlk.delayedMsg)
         {
            /* Resend event to be processed in Stopping state */
            voiceMsgSendToVoice(startingCtrlBlk.delayedMsg, 0);

            /* Clear delayed message */
            startingCtrlBlk.delayedMsg = 0;
         }
      }
      break;

      /* Need to queue request and handle appropriately when the next event
       * is processed.
       */
      case eVOICEMAINFSMEVENT_IF_CHANGE:
         startingCtrlBlk.delayedMsg = CMS_MSG_VOICE_CALLMGR_RESTART;
         break;

      case eVOICEMAINFSMEVENT_VOICE_STOP:
         startingCtrlBlk.delayedMsg = CMS_MSG_VOICE_STOP;
         break;

      case eVOICEMAINFSMEVENT_IF_NOT_READY:
      case eVOICEMAINFSMEVENT_VOICE_RESTART:
         startingCtrlBlk.delayedMsg = CMS_MSG_VOICE_RESTART;
         break;

      case eVOICEMAINFSMEVENT_DIAG_REQ:
         voiceMsgDiagMsgReply((CmsMsgHeader *)pData, CMSRET_REQUEST_DENIED);
         break;

      case eVOICEMAINFSMEVENT_VOICE_START:
      case eVOICEMAINFSMEVENT_CMGR_RESTART:
      case eVOICEMAINFSMEVENT_IF_READY:
      case eVOICEMAINFSMEVENT_UPDATE_LOGGING:
      case eVOICEMAINFSMEVENT_CONFIG_UPDATED:
      case eVOICEMAINFSMEVENT_CHANGE_VMWI:
      case eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK:
         /* Ignore */
         break;

      default:
         voiceLogErr("eEvent(%d) not handled", eEvent);
         break;
   }

   return nextState;
}

/**********************************************************************************
** FUNCTION:   entryStateFuncStarting
**
** PURPOSE:    Handler for entry into state eFSMSTATE_STARTING.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:       Starts call manager.
***********************************************************************************/
static void entryStateFuncStarting(FSM_STATE prevState,
                                  VOICEMAINFSMEVENT eEvent,
                                  void *pData)
{
   /* Regardless of how we got into this state, we will want to do the same thing */

   /* Clear starting control block */
   startingCtrlBlk.delayedMsg = 0;
   if (eFSMSTATE_PROVISIONING == prevState)
   {
      startingCtrlBlk.numCmRestarts = 0;
   }

   /* Start call manager */

#if BRCM_VOICE_DECT_SUPPORT
   dect_start();
   voiceLogNotice("Voice start: request starting dectctl daemon");
#endif /* BRCM_VOICE_DECT_SUPPORT */

   /* Initialize the dispatch layer */
   if( dispInit() != BOS_STATUS_OK )
   {
      voiceLogErr("dispInit failed");
      /* Force stop */
      voiceMsgSendToVoice(CMS_MSG_VOICE_STOP, 0);
   }
   else
   {
      /* Initialize and start the callmanager */
      cmInit();
   }
}

/**********************************************************************************
** FUNCTION:   currStateFuncActive
**
** PURPOSE:    Handler for state eFSMSTATE_ACTIVE.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional event data (may be NULL)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:       This state will process all events while the call manager is active.
**             The call manager restart will also be processed in this state since
**             it does not require a deinit and reinit process.
***********************************************************************************/
static FSM_STATE currStateFuncActive (VOICEMAINFSMEVENT eEvent,
                                      void *pData)
{
   FSM_STATE nextState = eFSMSTATE_NULL;

   voiceLogNotice("eEvent(%d), pData(%p)", eEvent, pData);

   switch (eEvent)
   {
      case eVOICEMAINFSMEVENT_VOICE_STOP:
      case eVOICEMAINFSMEVENT_VOICE_RESTART:
      case eVOICEMAINFSMEVENT_IF_NOT_READY:
         if (activeCtrlBlk.bIsRestarting)
         {
            /* Save delayed event */
            if (eVOICEMAINFSMEVENT_VOICE_STOP == eEvent)
            {
               activeCtrlBlk.delayedMsg = CMS_MSG_VOICE_STOP;
            }
            else
            {
               activeCtrlBlk.delayedMsg = CMS_MSG_VOICE_RESTART;
            }
         }
         else
         {
            /* STATE TRANSITION */
            nextState = eFSMSTATE_STOPPING;
         }
         break;

      case eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK:
         if (activeCtrlBlk.bCmgrSafeResetPending == BOS_TRUE)
         {
            if (dispAllLinesIdle() == BOS_TRUE)
            {
               activeCtrlBlk.bCmgrSafeResetPending = BOS_FALSE;
               /* Active calls check timer has fired, we are waiting for lines to go idle, and they are now idle. Restart call manager */
               voiceMsgSendToVoice(CMS_MSG_VOICE_CALLMGR_RESTART, 0);
            }
            else
            {
               /* Continue waiting for all lines to go idle in Active state. Set up a new timer */
               voiceLogNotice("Setting active calls check for %d seconds", IDLE_LINES_CHECK_SEC);
               voiceMsgSetTimer(IDLE_LINES_CHECK_SEC, eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK);
            }
         }
         break;

      case eVOICEMAINFSMEVENT_CONFIG_UPDATED:
         if ( activeCtrlBlk.bCmgrSafeResetPending == BOS_TRUE )
         {
            /* Ignore the 'config updated' event if reset is already pending */
            voiceLogNotice("Reset already pending, ignoring the CONFIG_UPDATED event");
            break;
         }
         else if ( dispAllLinesIdle() == BOS_FALSE )
         {
            /* Remain in active state until all lines are idle */
            voiceLogNotice("Setting active calls check for %d seconds", IDLE_LINES_CHECK_SEC);
            activeCtrlBlk.bCmgrSafeResetPending = BOS_TRUE;
            voiceMsgSetTimer(IDLE_LINES_CHECK_SEC, eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK);
            break;
         }
         /* Fall thru. If all lines are idle, we will restart CM */
      case eVOICEMAINFSMEVENT_IF_CHANGE:
      case eVOICEMAINFSMEVENT_CMGR_RESTART:
         if (!activeCtrlBlk.bIsRestarting)
         {
            activeCtrlBlk.bIsRestarting = BOS_TRUE;

            /* Send a restart request to CM */
            cmgrCmd(eCMCMD_RESTART, NULL);
            /* Update routing table as well */
            dispUpdateRoutingTable();
         }
         break;

      case eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED:
      case eVOICEMAINFSMEVENT_INT_CMGR_START_SUCCESS:
         activeCtrlBlk.bIsRestarting = BOS_FALSE;

         if (eVOICEMAINFSMEVENT_INT_CMGR_START_FAILED == eEvent)
         {
            /* No delayed event */
            if (!activeCtrlBlk.delayedMsg)
            {
               /* Restart the voice */
               voiceMsgSendToVoice(CMS_MSG_VOICE_RESTART, 0);
            }
         }

         /* Handle delayed event */
         if (activeCtrlBlk.delayedMsg)
         {
            voiceMsgSendToVoice(activeCtrlBlk.delayedMsg, 0);

            activeCtrlBlk.delayedMsg = 0;
         }
         break;

      case eVOICEMAINFSMEVENT_UPDATE_LOGGING:
         voiceCmUpdateCctkTrace();
         break;

      case eVOICEMAINFSMEVENT_DIAG_REQ:
         voiceMsgDiagMsgHandler((CmsMsgHeader *)pData);
         break;

      case eVOICEMAINFSMEVENT_VOICE_START:
      case eVOICEMAINFSMEVENT_IF_READY:
      case eVOICEMAINFSMEVENT_INT_PCSCFDISCOVERY_COMPLETE:
         /* Ignore */
         break;

      case eVOICEMAINFSMEVENT_CHANGE_VMWI:
         voiceHandleMWICommands( (CmsMsgHeader *)pData );
         break;

      default:
         voiceLogErr("eEvent(%d) not handled", eEvent);
         break;
   }

   return nextState;
}

/**********************************************************************************
** FUNCTION:   entryStateFuncActive
**
** PURPOSE:    Handler for entry into state eFSMSTATE_ACTIVE.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:       None
***********************************************************************************/
static void entryStateFuncActive(FSM_STATE prevState,
                                VOICEMAINFSMEVENT eEvent,
                                void *pData)
{
   /* Reset active control block */
   activeCtrlBlk.bIsRestarting = BOS_FALSE;
   activeCtrlBlk.bCmgrSafeResetPending = BOS_FALSE;
   activeCtrlBlk.delayedMsg = 0;
}

/**********************************************************************************
** FUNCTION:   currStateFuncStopping
**
** PURPOSE:    Handler for state eFSMSTATE_STOPPING.
**
** PARAMETERS: eEvent - the event to handle
**             pData  - additional event data (may be NULL)
**
** RETURNS:    Next state to transition to.  eFSMSTATE_NULL if no transition is
**             required.
**
** NOTE:       This state is responsible for stopping and deinitializing all call
**             manager and dispatch functions.
***********************************************************************************/
static FSM_STATE currStateFuncStopping (VOICEMAINFSMEVENT eEvent,
                                        void *pData)
{
   FSM_STATE nextState = eFSMSTATE_NULL;

   voiceLogNotice("eEvent(%d), pData(%p), stopReason(%d)", eEvent, pData, idleCtrlBlk.stopReason);

   switch (eEvent)
   {
      /* Some of these events are delayed messages from Stopping state */
      case eVOICEMAINFSMEVENT_IF_CHANGE:
      case eVOICEMAINFSMEVENT_IF_NOT_READY:
      case eVOICEMAINFSMEVENT_VOICE_STOP:
      case eVOICEMAINFSMEVENT_VOICE_RESTART:
      case eVOICEMAINFSMEVENT_VOICE_START:
         /* Record the stop reason */
         idleCtrlBlk.stopReason = eEvent;
         break;

      case eVOICEMAINFSMEVENT_INT_CMGR_STOPPED:
      {
         /* Deinit dispatch layer */
         if( dispDeInit() != BOS_STATUS_OK )
         {
            voiceLogErr("dispDeinit failed");
         }

#if BRCM_VOICE_DECT_SUPPORT
         dect_stop();
#endif /* BRCM_VOICE_DECT_SUPPORT */

         /* STATE TRANSITION */
         nextState = eFSMSTATE_IDLE;
      }
      break;

      case eVOICEMAINFSMEVENT_DIAG_REQ:
         voiceMsgDiagMsgReply((CmsMsgHeader *)pData, CMSRET_REQUEST_DENIED);
         break;

      case eVOICEMAINFSMEVENT_IF_READY:
      case eVOICEMAINFSMEVENT_UPDATE_LOGGING:
      case eVOICEMAINFSMEVENT_CONFIG_UPDATED:
      case eVOICEMAINFSMEVENT_CHANGE_VMWI:
      case eVOICEMAINFSMEVENT_INT_TIMEOUT_IDLE_LINES_CHECK:
         /* Ignore */
         break;

      default:
         voiceLogErr("eEvent(%d) not handled", eEvent);
         break;
   }

   return nextState;
}

/**********************************************************************************
** FUNCTION:   entryStateFuncStopping
**
** PURPOSE:    Handler for entry into state eFSMSTATE_STOPPING.
**
** PARAMETERS: prevState - previous state
**             eEvent - the event to handle
**             pData  - additional data (may be NULL, depends on event)
**
** RETURNS:    None.
**
** NOTE:       None
***********************************************************************************/
static void entryStateFuncStopping(FSM_STATE prevState,
                                  VOICEMAINFSMEVENT eEvent,
                                  void *pData)
{
   /* Record the stop reason */
   idleCtrlBlk.stopReason = eEvent;

   /* Begin deinitialization */
   cmDeInit();
}

/* ---- External Functions ------------------------------------ */

void voiceMainFsmInit()
{
   /* None */
}

void voiceMainFsmHandleEvent(VOICEMAINFSMEVENT evt, void *pData)
{
   static FSM_STATE fsmStateCurrent = eFSMSTATE_IDLE;

   FSM_STATE prevState, nextState;

   voiceLogNotice("fsmStateCurrent(%d), evt(%d)",
                  fsmStateCurrent, evt);

   /* Log user functions to provide feedback */
   switch (evt)
   {
      case eVOICEMAINFSMEVENT_VOICE_STOP:
         voiceLogStr("Stopping voice processing at state %s.",
                     stateFuncArray[fsmStateCurrent].name);
         break;

      case eVOICEMAINFSMEVENT_VOICE_START:
         voiceLogStr("Starting voice processing at state %s.",
                     stateFuncArray[fsmStateCurrent].name);
         break;

      case eVOICEMAINFSMEVENT_VOICE_RESTART:
         voiceLogStr("Restarting voice processing at state %s.",
                     stateFuncArray[fsmStateCurrent].name);
         break;

      default:
         break;
   }

   /* Call current state handler */
   nextState = stateFuncArray[fsmStateCurrent].currFunc(evt, pData);

   if (eFSMSTATE_NULL != nextState)
   {
      voiceLogNotice("Updating state: fsmStateCurrent(%d) -> nextState(%d)",
                     fsmStateCurrent, nextState);

      /* Update current state */
      prevState = fsmStateCurrent;
      fsmStateCurrent = nextState;

      /* Call entry/next state handler */
      stateFuncArray[fsmStateCurrent].entryFunc(prevState, evt, pData);
   }

   /* Save the state */
   saveState(fsmStateCurrent);
}

void voiceMainFsmDoDefaults()
{
   voiceLogNotice("Calling dalVoice_SetDefaults()");

   voiceCmsAcquireLock();
   dalVoice_SetDefaults( NULL, NULL );
   voiceCmsReleaseLock();

   // Apply custom profile defaults
   voiceUtilLoadCustomProfile();
}

/*****************************************************************************
**  FUNCTION:       voiceHandleMWICommands
**
**  PURPOSE:        Handle MWI commands
**
**  INPUT PARMS:    msgHdr - CMS message header where:
**                  msgHdr->wordData - CmsMsgVoiceConfigChanged enum
**                  (char*)(msgHdr+1) - string containing netInst
**
**  OUTPUT PARMS:
**
**  RETURNS:        None
**
**  NOTES:          This is a helper function that handles MWI CMS
**                  commands, triggered by rcl2_voice.c.
*****************************************************************************/
static void voiceHandleMWICommands( CmsMsgHeader *msgHdr )
{
#ifdef DMP_VOICE_SERVICE_2
   int   vpInst, clientInst, lineInst, featInst;
   int   numLine;
   char *pBuff;
   char  szBuff[MAX_STR];
   CmsRet ret;
   DAL_VOICE_PARMS parms = {0};
   BOS_BOOL found = BOS_FALSE;

   if ( NULL == msgHdr )
   {
      return;
   }

   if ( msgHdr->wordData != CMSMSGVOICECONFIGCHANGED_CLEARMWI
        && msgHdr->wordData != CMSMSGVOICECONFIGCHANGED_SETMWI
        && msgHdr->wordData != CMSMSGVOICECONFIGCHANGED_SVCRESTART_MWI )
   {
      return;
   }

   pBuff = (char *)(msgHdr + 1);
   if ( strlen( pBuff ) <= 0 )
   {
      return;
   }

   featInst = atoi(pBuff);

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToSvcInst( 0, &vpInst );
   parms.op[0] = vpInst;

   if ( featInst > 0 )
   {
      ret = dalVoice_GetNumOfLine( &parms, &numLine );
      if ( CMSRET_SUCCESS == ret && numLine > 0 )
      {
         /* Loop through list of callctrl lines, match call feature and sip client. */
         for( int i = 0; i < numLine; i++ )
         {
            ret = dalVoice_mapAcntNumToLineInst(vpInst, i, &lineInst);
            if( ret == CMSRET_SUCCESS && lineInst > 0 )
            {
               parms.op[1]= lineInst;
               parms.op[2] = 0;

               /* match feature set instance */
               ret = dalVoice_GetCcLineFeatureSetAssoc(&parms);
               if( ret == CMSRET_SUCCESS && parms.op[2] > 0 && parms.op[2] == featInst )
               {
                  parms.op[2] = 0;

                  /* find associated sip client instance */
                  ret = dalVoice_GetCcLineSipClientAssoc(&parms);
                  if( ret == CMSRET_SUCCESS && parms.op[2] > 0 )
                  {
                     clientInst = parms.op[2]; /* parms.op[2] contains sip client instance */
                     parms.op[1] = clientInst;

                     /* get client URI user part */
                     memset(szBuff, 0, sizeof(szBuff));
                     ret = dalVoice_GetVlSipURIUser( &parms, szBuff, sizeof(szBuff ));
                     if( ret == CMSRET_SUCCESS && strlen( szBuff ) > 0 )
                     {
                        found = BOS_TRUE;
                        break;
                     }
                  }
               }
            }
         }
      }
   }

   voiceCmsReleaseLock();

   if( found == BOS_TRUE )
   {
      voiceLogInfo("change MWI(%d) on sip clientInst(%d)", 
                  msgHdr->wordData, clientInst);

      /* Send message to cm */
      switch( msgHdr->wordData )
      {
         case CMSMSGVOICECONFIGCHANGED_CLEARMWI:
         {
            cmgrCmd( eCMCMD_CLEARMWI, szBuff );
         }
         break;

         case CMSMSGVOICECONFIGCHANGED_SETMWI:
         {
            cmgrCmd( eCMCMD_SETMWI, szBuff );
         }
         break;

         case CMSMSGVOICECONFIGCHANGED_SVCRESTART_MWI:
         {
            CMGRSVCACT cmdSvcAct = {0};

            int uuidLen = snprintf( (char *) cmdSvcAct.uUid, sizeof(cmdSvcAct.uUid), "%s", szBuff );
            if ( uuidLen < 0 || uuidLen >= sizeof(cmdSvcAct.uUid) )
            {
               voiceLogErr( "error line=%u snprintf truncation attempt to write %d into buf size=%zu",
                            __LINE__,
                            uuidLen,
                            sizeof(cmdSvcAct.uUid) );
            }
            else
            {
               cmdSvcAct.service = CFGITEM(SIP,  MWIConcept);

               /* Stop MWI service */
               cmgrCmd( eCMCMD_SVCEND, (void *) &cmdSvcAct );

               /* Start MWI service if enabled */
               cmgrCmd( eCMCMD_SVCSTART, (void *) &cmdSvcAct );
            }
         }

         default:
         break;
      }
   }
   else
   {
      voiceLogInfo("CLEARMWI on featInst(%d) is ignored, didn't find associate client", featInst);
   }
#endif /* DMP_VOICE_SERVICE_2 */
}
