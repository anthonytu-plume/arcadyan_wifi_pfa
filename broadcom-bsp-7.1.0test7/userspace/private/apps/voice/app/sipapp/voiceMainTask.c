/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:sip
* 
*    Copyright (c) 2000 Broadcom 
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
*    Filename: sipCli.c
*
****************************************************************************
*    Description:
*
*     This file contains the entry point for initializing the SIP application
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/resource.h>
#include <sys/wait.h>

#include <cms.h>
#include <cms_log.h>
#include <cms_mdm.h>
#include <cms_mem.h>
#include <cms_msg_pubsub.h>
#include <dal_voice.h>
#include <bosInit.h>
#include <bosMutex.h>
#include <bosSleep.h>
#include <signalHandler.h>

#include <voice.h>
#include <voiceEnv.h>
#include <voiceMsgProcess.h>
#include <voiceMainFsm.h>
#include <voiceUtil.h>

#ifdef BRCM_PKTCBL_SUPPORT
#include <voiceEventLog.h>
#endif /* BRCM_PKTCBL_SUPPORT */

#include <vasapi.h>

/* ---- Private Constants -------------------------- */
#define VOICE_PROCESS_ADJUSTED_PRIORITY    (-15)
#define VOICE_SHUTDOWN_TIMEOUT 5000          /* 5 seconds */

/* ---- Private Types -------------------------- */

/* ---- Global Variables ------------------------------------ */
ENDPT_STATE vrgEndptArchive[ VOICE_MAX_PHYS_ENDPT ];     /* Endpoint archive repository */
void *msgHandle = NULL;                                  /* VOICE message handle */

/* ---- Private Variables ------------------------------------ */
static BOS_MUTEX voiceMainMutex;
static BOS_BOOL bShutdown = BOS_FALSE; /* Protected by voiceMainMutex */

/* ---- Private Function Prototypes -------------------------- */

/* ---- Private Functions ------------------------------------ */

/******************************************************************************
* FUNCTION:   changeProcessPriority
*
* PURPOSE:    Adjusts process priority
*
* PARAMETERS: adjustedPriority    -  Priority to set
*
* RETURNS:    None
*
* NOTE:       use -20 to + 20 for adjusted priority ( minus values indicate increased priority )
*
*****************************************************************************/
static void changeProcessPriority( int adjustedPriority )
{
   int oldpriority;
   int ps;

   ps = getpid();
   oldpriority = getpriority(PRIO_PROCESS, ps);

   voiceLogDebug("Process %d priority is %d", ps, oldpriority);

   if (setpriority(PRIO_PROCESS, ps, adjustedPriority) == 0)
   {
      voiceLogDebug("Process %d: old priority %d, new priority %d",
                    ps, oldpriority, adjustedPriority );
   }
   else
   {
      voiceLogWarning("Process %d: couldn't change priority", ps);
   }
}

/******************************************************************************
* FUNCTION:   signalHandler
*
* PURPOSE:    Signal handler for the SIP application
*
* PARAMETERS: sig    - signal number
*             siginfo- siginfo structure
*             notused- this parameter is not used
*
* RETURNS:    None
*
* NOTE:       The parameters should not be passed by the user
*             The parameters are passed when the registerd signal
*             handler is invoked.
*
*             THIS FUNCTION IS CALLED BY AN EXTERNAL TASK CONTEXT!!!
*
*****************************************************************************/
void signalHandler( int sig, siginfo_t* siginfo, void* notused)
{
   if ( sig == SIGCHLD )
   {
      pid_t chld_pid;

      do {
         chld_pid = waitpid( -1, NULL, WNOHANG );
      } while( chld_pid > 0 );

      return;
   }

   /* Print out the signal info */
   signalPrintInfo( sig, siginfo );

   /* Handle signal */
   if ( sig == SIGUSR1
        || sig == SIGQUIT
        || sig == SIGABRT
        || sig == SIGKILL
        || sig == SIGTERM
        || sig == SIGPWR )
   {
      /* Cannot send message because SMD may have already been killed */
      bosMutexAcquire( &voiceMainMutex );
      bShutdown = BOS_TRUE;
      bosMutexRelease( &voiceMainMutex );
   }

   /* For signals whose default action is to terminate the application, voice
   ** reverts to their default actions. */
   if ( sig == SIGILL  ||
        sig == SIGABRT ||
        sig == SIGFPE  ||
        sig == SIGSEGV ||
        sig == SIGPIPE ||
        sig == SIGINT  ||
        sig == SIGKILL ||
        sig == SIGBUS  ||
        sig == SIGXCPU ||
        sig == SIGXFSZ )
   {
      signal(sig, SIG_DFL);
   }
}

/*****************************************************************************
* FUNCTION:    initializeEndptArchiveList
*
* PURPOSE:     Clears all entries in the endpt archive list.
*
* PARAMETERS:  none
*
* RETURNS:     Nothing
*
* NOTE:
*****************************************************************************/
static void initializeEndptArchiveList(void)
{
   int i;
   for(i=0; i<VOICE_MAX_PHYS_ENDPT; i++)
   {
      vrgEndptArchive[i].lineId = -1;
   }
}

/*****************************************************************************
* FUNCTION:    oneTimeDeinit
*
* PURPOSE:     Do one time deinitializations.
*
* PARAMETERS:  None
*
* RETURNS:     Nothing
*
* NOTE:        None
*****************************************************************************/
static void oneTimeDeinit(void **ppHandle)
{
   vasDeinit();

   if ( vrgEndptDeinit() != EPSTATUS_SUCCESS )
   {
      voiceLogErr("Could NOT deinitialize the endpoint driver.");
   }

   bosMutexDestroy( &voiceMainMutex );

   /* Cleanup CMS */
   cmsMdm_cleanup();
   cmsMsg_cleanup(ppHandle);
   cmsLog_cleanup();

#if BUILD_AVS_DEVICE_SDK
   /* initialize wakeWordEngine event handler */
   wakeWordEngineDeinit();
#endif

   if( bosTerm() != BOS_STATUS_OK )
   {
      voiceLogErr("bosTerm failed!");
   }
}

/*****************************************************************************
* FUNCTION:    oneTimeInit
*
* PURPOSE:     Do one time initializations.  These initializations should not
*              have to be repeated for the life of the voice application.
*
* PARAMETERS:  ppHandle - Pointer to message handle pointer
*              pShmId   - Pointer to shared memory ID
*              bBdkMode - TRUE for BDK, FALSE otherwise
*
* RETURNS:     Nothing
*
* NOTE:        None
*****************************************************************************/
static CmsRet oneTimeInit(void **ppHandle, SINT32 *pShmId, BOS_BOOL bBdkMode)
{
   CmsRet ret;
   int numPhysEndpts = 0;

   /* Initialize BOS */
   bosInit();

   /* Initialize CMS logging */
   cmsLog_init(EID_VOICE);

   /* Initialize mutex */
   if (BOS_STATUS_OK != bosMutexCreate( "voiceMainMutex", &voiceMainMutex ))
   {
      voiceLogErr("Could NOT create voiceMainMutex mutex. Exiting...");
      return CMSRET_INTERNAL_ERROR;
   }

   /* Make sure endpoint is not initialized */
   if ( isEndptInitialized() )
   {
      voiceLogNotice("First deinitialize endpoint before starting voice");

      if ( vrgEndptDeinit() != EPSTATUS_SUCCESS )
      {
         voiceLogErr("Could NOT deinitialize the endpoint driver. Exiting...");
         return CMSRET_INTERNAL_ERROR;
      }
   }

   /* Initialize Messaging for VOICE */
   if (bBdkMode)
   {
      if ((ret = cmsMsg_initOnBus(EID_VOICE, 0, VOICE_MSG_BUS, ppHandle))
            != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMsg_initOnBus failed, ret=%d", ret);
         return ret;
      }
   }
   else
   {
      if ((ret = cmsMsg_init(EID_VOICE, ppHandle)) != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMsg_init failed, ret=%d", ret);
         return ret;
      }
   }

   /* Initialize Mdm layer for VOICE */
   if (bBdkMode)
   {
      MdmInitConfig mdmConfig;

      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_VOICE;
      mdmConfig.lockKeyOffset = VOICE_KEY_OFFSET;
      mdmConfig.eid = EID_VOICE;
      mdmConfig.accessBit = NDA_ACCESS_BDK_MD;

      if ((ret = cmsMdm_initWithConfig(&mdmConfig, *ppHandle, pShmId))
            != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMdm_initWithConfig failed, ret=%d", ret);
         cmsMsg_cleanup(ppHandle);
         return ret;
      }
   }
   else
   {
      if ((ret = cmsMdm_init(EID_VOICE, *ppHandle, pShmId)) != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMdm_init failed, ret=%d", ret);
         cmsMsg_cleanup(ppHandle);
         return ret;
      }
   }

   /* Finish initializing codecs in the mdm */
   if ((ret = voiceUtilFinishAdjustForVoiceHardware())
         != CMSRET_SUCCESS)
   {
      voiceLogErr("voiceUtilFinishAdjustForVoiceHardware failed with ret=%d", ret);
      cmsMsg_cleanup(ppHandle);
      return ret;
   }

   /* Update log levels as early as possible */
   updateVoiceLogLevel();

   /* Determine if we have valid number of physical endpoints configured */
   voiceCmsAcquireLock();
   ret = dalVoice_GetNumPhysFxsEndpt( &numPhysEndpts );
   voiceCmsReleaseLock();
   if ( !numPhysEndpts )
   {
      voiceLogErr("No Physical Endpoints Configured, ret=%d", ret);
      return ret;
   }

   /* Register signal handler */
   signalRegisterHandler( signalHandler );

   if ( vasInit() != VAS_STATUS_SUCCESS )
   {
      voiceLogErr("VAS Module initialization failed");
   }

   /* Increase the voice process priority */
   changeProcessPriority( VOICE_PROCESS_ADJUSTED_PRIORITY );

   /* Clear endpoint archive list */
   initializeEndptArchiveList();

#if BUILD_AVS_DEVICE_SDK
   /* initialize wakeWordEngine event handler */
   wakeWordEngineInit();
#endif

   /* Register for interested events */
   if (bBdkMode)
   {
      /* Need to wait for callback thread to be started first */
      voiceLogNotice("Sleeping for 1 seconds");
      sleep(1);
   }

   /* Register for events */
   registerInterestInEvent(CMS_MSG_CONFIG_WRITTEN, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_DHCPC_STATE_CHANGED, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_DHCP6C_STATE_CHANGED, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_WAN_CONNECTION_UP, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_WAN_CONNECTION_DOWN, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_LAN_CONNECTION_UP, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_LAN_CONNECTION_DOWN, TRUE, NULL, 0);

   /* voiceMsgProcess initialization */
   voiceMsgClearAllTimers();

   // Initialize FSM
   voiceMainFsmInit();

   // Start voice
   voiceMsgSendToVoice(CMS_MSG_VOICE_START, 0);
   
#ifdef RDK_BUILD
   /* 
    * For RDK build, we use /tmp/voice_detected file to trigger Telco Voice Manager start 
    *  If we are here, we have started the voice application successfully and can trigger
    *  TVM. If we do not reach this point, it means voice has not started successfully
    *  (e.g. voice daughercard is not present, number of FXS ports is 0, etc), and 
    *  TVM will not be triggered.
    */
   system("touch /tmp/voice_detected");
#endif

   return ret;
}

/* ---- Public Functions ------------------------------------ */

int main(int argc, char *argv[])
{
   SINT32 shmId = 0;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msgHdr = NULL;
   int c;
   BOS_BOOL bLocalShutdown = BOS_FALSE;
   BOS_BOOL bBdkMode = BOS_FALSE;
   BOS_BOOL bInitComplete = BOS_FALSE;

   // Parse command line arguments
   while ((c = getopt(argc, argv, "m:n")) != -1)
   {
      switch (c)
      {
         case 'm':
            shmId = atoi(optarg);
            break;

         case 'n':
            bBdkMode = BOS_TRUE;
            break;

         default:
            printf("usage: voice [-m num] [-n]\n"
                   "\tm: Shared memory ID\n"
                   "\tn: Distributed MDM mode\n");
            ret = CMSRET_INVALID_ARGUMENTS;
            break;
      }
   }

   // Use printf because voice logging has not been initialized yet
   printf("voiceMainTask: Voice application started, bBdkMode(%d), shmId(%d)\n",
          bBdkMode, shmId);

   // Do one time initializations
   if (CMSRET_SUCCESS == ret)
   {
      ret = oneTimeInit(&msgHandle, &shmId, bBdkMode);
      if (CMSRET_SUCCESS == ret)
      {
         bInitComplete = BOS_TRUE;
      }
   }

   // Start message handling loop
   while (CMSRET_SUCCESS == ret)
   {
      /* receive msg with 1 second timeout */
      ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHdr, 1000);
      if (ret == CMSRET_SUCCESS)
      {
         ret = voiceMsgProcessCmsMsg(msgHdr);

         /* Free message */
         cmsMem_free(msgHdr);
      }
      else
      {
         /* Handle timeout */
         voiceMsgProcessTimeout();

         /* Continue with message loop */
         ret = CMSRET_SUCCESS;
      }

      bosMutexAcquire( &voiceMainMutex );
      bLocalShutdown = bShutdown;
      bosMutexRelease( &voiceMainMutex );
      if (bLocalShutdown)
      {
         CmsMsgHeader msg = EMPTY_MSG_HEADER;
         msg.src = EID_VOICE;
         msg.dst = EID_VOICE;
         msg.flags_request = 1;
         msg.type = CMS_MSG_VOICE_STOP;

         /* Simulate shutdown event */
         voiceMsgProcessCmsMsg(&msg);

         /* Wait for system to shutdown */
         bosSleep(VOICE_SHUTDOWN_TIMEOUT);

         /* Exit application */
         ret = CMSRET_UNKNOWN_ERROR;

#ifdef BRCM_PKTCBL_SUPPORT
         char evInfo[64] = { 0 };
         snprintf(evInfo, sizeof(evInfo), "MAJOR: Voice Thread Shut Down.");
         voiceEventLogAddInfo( VOICELOGEVENT_VOICE_02, 0, evInfo, strlen(evInfo)+1 );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
   }

   // Final cleanup
   if (bInitComplete)
   {
      oneTimeDeinit(&msgHandle);
   }

   // Use printf because voice logging may not have been initialized yet
   printf("voiceMainTask: Exiting with ret=%d\n", ret);
}

