/*****************************************************************************
<:copyright-BRCM:2022:proprietary:standard

   Copyright (c) 2022 Broadcom 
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
*********************************************************************/

#include "bas.h"
#include "bas_client.h"
#include "bas_voice.h"

#include <signal.h>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>

#include "cms_log.h"

#include <cms.h>
#include <cms_core.h>
#include <cms_log.h>
#include <cms_msg.h>
#include <cms_util.h>
#include <dal_voice.h>

#include <bcm_retcodes.h>

#define NOTIFICATION_ALERT_VOICEQUALITY "voiceQuality"
#define VOICE_EVENT_LENGTH 64

/* ---- Global Variables ------------------------------------ */
Bool bBasdConnected = FALSE;     /* Guards against notification requests from voice if BAS-D is not connected */
Bool bVoiceInitialized = FALSE;  /* Guards against requests from BAS-D if voice app is not initialized yet */      

/* ---- Constants and Types ---------------------------------------------- */
typedef void (*SIGNAL_HANDLER)( int sig, siginfo_t* siginfo, void* notused );

/* ---- Function Prototypes ---------------------------------------------- */
static void logFile(char *fileName);

/*
*****************************************************************************
** FUNCTION:   signalRegisterHandler
**
** PURPOSE:    Registers signal handler for the application 
**
** PARAMETERS: handler    (in)  Signal handler passed by the application.
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
void signalRegisterHandler( SIGNAL_HANDLER handler );

/*
*****************************************************************************
** FUNCTION:   signalPrintInfo
**
** PURPOSE:    Get info about the signal that occurred.
**
** PARAMETERS: sig        (in)  Signal number
**             siginfo    (in)  Siginfo structure that was passed to the handler
**
** RETURNS:
**
** NOTE:       This function should only be called from the signal handler.
** 
** *****************************************************************************
*/
void signalPrintInfo( int sig, siginfo_t* siginfo );

static void signalHandler( int sig, siginfo_t* siginfo, void* notused);
static void iService_voice_handler(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
static BcmRet getShmId(void *handle, SINT32 *shmId);

void *msgHandle = NULL;

/*
*****************************************************************************
** FUNCTION:   voice_disconnect
**
** PURPOSE:    Disconnect callback for BAS voice client. Called when 
**                BAS-D disconnects from the BAS-S server
**
** PARAMETERS: context     (in)  Context from which this callback is called
**             param       (in)  parameters passed from the caller
**
** RETURNS:
**
** NOTE:       This function should only be called from the signal handler.
** 
** *****************************************************************************
*/
void voice_disconnect(void* context, void* param)
{
   cmsLog_debug("Voice client identity disconnect callback!\n");
   bBasdConnected = FALSE;
   return;
}

/*
*****************************************************************************
** FUNCTION:   voice_connect
**
** PURPOSE:    Connect callback for BAS voice client. Called when 
**                BAS-D connects with the BAS-S server
**
** PARAMETERS: context     (in)  Context from which this callback is called
**             param       (in)  parameters passed from the caller
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
void voice_connect(void* context, void* param)
{
   cmsLog_debug("Voice client identity connect callback.\n");
   bBasdConnected = TRUE;
   return;
}

/*
*****************************************************************************
** FUNCTION:   voice_config
**
** PURPOSE:    Config callback for BAS voice client. Called when 
**                BAS-D is configured by the server
**
** PARAMETERS: context     (in)  Context from which this callback is called
**             param       (in)  parameters passed from the caller
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
void voice_config(void* context, void* param)
{
   cmsLog_debug("Voice client identity config callback.\n");
   return;
}

/*
*****************************************************************************
** FUNCTION:   getShmId
**
** PURPOSE:    Obtains shared memory ID of the voice message bus
**
** PARAMETERS: handle      (in)   Message handle for the bus
**             shmId       (out)  Shared memory ID
**
** RETURNS:    BCMRET_SUCCESS if successful, BCMRET_TIMED_OUT otherwise
**
** NOTE:
** 
** *****************************************************************************
*/
static BcmRet getShmId(void *handle, SINT32 *shmId)
{
   UINT32 timeoutMs=1000;
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   BcmRet ret;

   msg.src = EID_BAS_CLIENT_VOICE;

   // Traditionally, this was sent to SMD.  In Distributed MDM, it will be
   // handled by the bus manager (*_md).
   msg.dst = EID_SMD;
   msg.type = CMS_MSG_GET_SHMID;
   msg.flags_request = 1;

   ret = cmsMsg_sendAndGetReplyWithTimeout(handle, &msg, timeoutMs);
   if (ret == BCMRET_TIMED_OUT)  /* assumes shmId is never 9809, which is value of BCMRET_TIMED_OUT */
   {
      cmsLog_error("could not get shmId from smd (ret=%d)", ret);
      return ret;
   }

   *shmId = (SINT32) ret;
   cmsLog_debug("got smdId=%d", *shmId);
   return BCMRET_SUCCESS;
}

/*
*****************************************************************************
** FUNCTION:   iService_voice_handler
**
** PURPOSE:    Handles iService request fom BAS-S to voice service
**
** PARAMETERS: req         (in)   Request from BAS-S
**             resp        (out)  Response to BAS-S
**             context     (in)   User-defined information to pass to callee
**
** RETURNS:
**
** NOTE:       Executed in BAS library context
** 
** *****************************************************************************
*/
static void iService_voice_handler(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
   DAL_VOICE_PARMS parms = {0};
   char tempObj[MAX_STR_LEN] = { 0 };
   int vpInst = 0, numOfLine = 0;
   CmsRet ret;

   /* MetadataHandle is the actual data that goes up to portal */
   BAS_ObjectHandle root = BAS_Object_Create();

   if (bVoiceInitialized == FALSE)
   {
      BAS_Object_AddString(root, "status", "Voice service is not initialized");
      BAS_Message_SetData(resp, root);
      return;
   }

   cmsLck_acquireLock();
   ret = dalVoice_mapSpNumToVpInst( 0, &vpInst );
   if (ret != CMSRET_SUCCESS || vpInst <= 0)
   {
      cmsLck_releaseLock();
      BAS_Object_AddString(root, "status", "Could not find voice service information");
      BAS_Message_SetData(resp, root);
      return;
   }

   BAS_Object_AddString(root, "service", "Information about VOIP service");

#ifdef DMP_VOICE_SERVICE_2
   BAS_Object_AddString(root, "dataModel", "TR104v2");
#else  // DMP_VOICE_SERVICE_2
   BAS_Object_AddString(root, "dataModel", "TR104v1");
#endif // DMP_VOICE_SERVICE_2

   parms.op[0] = vpInst;
   parms.op[1] = 0;
   GET_VOICE_APP_STATE(root, parms, tempObj);
#ifdef DMP_VOICE_SERVICE_2	
   ret = dalVoice_GetNumOfLine( &parms, &numOfLine );
#else
   ret = dalVoice_GetNumAccPerSrvProv( 0, &numOfLine );
#endif
   cmsLck_releaseLock();

   if (ret != CMSRET_SUCCESS || numOfLine <= 0)
   {
      BAS_Object_AddString(root, "numberOfVoipLines", "Could not get number of VOIP lines");
   }
   else
   {
      BAS_Object_AddInt32(root, "numberOfVoipLines", numOfLine);
   }

   /* passes ownership to caller so no need to close */
   BAS_Message_SetData(resp, root);
}

int main(int argc, char** argv)
{
   BAS_ClientOptions options;
   CmsRet ret;
   BcmRet bcmret;
   MdmInitConfig mdmConfig;
   SINT32 shmId = UNINITIALIZED_SHM_ID;
   CmsMsgHeader *msgHeader = NULL;
   char voiceEventStr[VOICE_EVENT_LENGTH] = {0};

   BAS_Client_GetDefaultOptions(&options);

   BAS_ClientHandle client = BAS_Client_Create(&options);
   BAS_Client_AddConnectCallback(client,voice_connect,NULL);
   BAS_Client_AddDisconnectCallback(client,voice_disconnect,NULL);
   BAS_Client_AddConfigurationChangeCallback(client,voice_config,NULL);

    /* Register datasets identity client supports */
   BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
   BAS_TelemetryService_AddDataset(dataService,  VOICE_TELEMETRY_NAME, voice_telemetry_handler);
   BAS_Client_AddService(client, dataService);

   /* Create custom service called iService with one method greeting */
   BAS_ServiceHandle iService = BAS_Service_Create("voice");
   BAS_Service_AddMethod(iService, "genericVoiceServiceData", iService_voice_handler, NULL);
   BAS_Client_AddService(client, iService);
   
   BAS_Client_Start(client);

   /* install signal handler */
   signalRegisterHandler( signalHandler );
 
#if defined(BRCM_BDK_BUILD)
   /* Initialize for BDK mode */
   if ((ret = cmsMsg_initOnBus(EID_BAS_CLIENT_VOICE, 0, VOICE_MSG_BUS, &msgHandle))
             != CMSRET_SUCCESS)
   {
      cmsLog_error("bas_voice: cmsMsg_initOnBus failed, ret=%d", ret);
      exit(-1);
   }

   while ((bcmret = getShmId(msgHandle, &shmId)) != BCMRET_SUCCESS)
   {
      cmsLog_error("Failed to obtain getShmId for voice message bus, ret=%d", bcmret);
      sleep(1);
   }

   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_VOICE;
   mdmConfig.lockKeyOffset = VOICE_KEY_OFFSET;
   mdmConfig.eid = EID_BAS_CLIENT_VOICE;
   mdmConfig.accessBit = NDA_ACCESS_BDK_MD;
   if ((ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId))
         != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_initWithConfig failed, ret=%d", ret);
      cmsMsg_cleanup(&msgHandle);
      exit(-1);
   }
   else
   {
      cmsLog_debug("Initialized BAS CMS successfully, shmId %d\n", shmId);
   }
#else
   /* Initialize for CMS mode */
   if ((ret = cmsMsg_init(EID_BAS_CLIENT_VOICE, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMsg_init failed, ret=%d", ret);
      return ret;
   }
   
   while (bcmret = getShmId(msgHandle, &shmId) != BCMRET_SUCCESS)
   {
      cmsLog_error("Failed to obtain getShmId for voice message bus, ret=%d", bcmret);
      sleep(1);
   }
   
   if ((ret = cmsMdm_init(EID_BAS_CLIENT_VOICE, msgHandle, &shmId)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init failed, ret=%d", shmId);
      cmsMsg_cleanup(&msgHandle);
      return ret;
   }  
#endif // defined(BRCM_BDK_BUILD)

   bVoiceInitialized = TRUE;

   while(1)
   {
      ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHeader, 1000);
      if (ret == CMSRET_SUCCESS)
      {
         if (bBasdConnected == FALSE)
         {
            cmsLog_error("BASD disconnected. Cannot handle notifications");
            cmsMem_free(msgHeader);
            continue;
         }
      
         if (msgHeader->type == CMS_MSG_VOICE_CONFIG_CHANGED 
             && msgHeader->wordData == CMSMSGVOICECONFIGCHANGED_LOW_VOICE_QUALITY)
         { 
            BAS_ObjectHandle md = BAS_Object_Create();
            if (md == NULL)
            {
               cmsLog_error("Could not allocate voice notification object");
               cmsMem_free(msgHeader);
               continue;
            }

            BAS_Object_AddInt32(md, "basVersion", 2);
            BAS_MessageHandle message = BAS_Message_Create();
            if (message == NULL)
            {
               BAS_Object_AddString(md, "message", "Could not get allocate notification message");
            }
            else
            {
               switch (msgHeader->wordData)
               {
                  case CMSMSGVOICECONFIGCHANGED_LOW_VOICE_QUALITY:
                  {
                     CmsMsgLowVoiceQualityEvent *lowVqEvt = (CmsMsgLowVoiceQualityEvent *)(msgHeader+1);
                     snprintf(voiceEventStr, VOICE_EVENT_LENGTH, "Low voice quality on line %d, session %d", 
                              lowVqEvt->lineNum, lowVqEvt->sessionNum);
                     BAS_Object_AddString(md, "voiceEvent", voiceEventStr);
                     
                     BAS_Message_SetVersion(message, 1);
                     BAS_Message_SetName(message, NOTIFICATION_ALERT_VOICEQUALITY);
                     BAS_Message_SetData(message, md);
                     BAS_Service_SendEvent(client, iService, message);
                     break;
                  }
                  default:
                  {
                     cmsLog_error("Unknown event discarded");
                     break;
                  }
               }
            }            
         }

         cmsMem_free(msgHeader);
      }
   }

   BAS_Client_Stop(client);
   BAS_Client_Destroy(client);
}

/******************************************************************************
* FUNCTION:   signalHandler
*
* PURPOSE:    Signal handler for the the BAS voice client application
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
*****************************************************************************/
void signalHandler( int sig, siginfo_t* siginfo, void* notused)
{
   if ( sig == SIGCHLD )
   {
      pid_t chld_pid;

      do{
         chld_pid = waitpid( -1, NULL, WNOHANG );
      } while( chld_pid > 0 );

      return;
   }

   /* Print out the signal info */
   signalPrintInfo( sig, siginfo );

   /* For signals whose default action is to terminate the application, revert
    * to their default actions. */
   if ( sig == SIGILL  || sig == SIGABRT || sig == SIGFPE  || sig == SIGSEGV ||
        sig == SIGPIPE || sig == SIGINT  || sig == SIGKILL || sig == SIGBUS  ||
        sig == SIGXCPU || sig == SIGXFSZ )
   {
      signal(sig, SIG_DFL);
   }
}

/*
*****************************************************************************
** FUNCTION:   signalRegisterHandler
**
** PURPOSE:    Registers signal handler for the application 
**
** PARAMETERS: handler     (in)  Signal handler passed by the application.
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
void signalRegisterHandler( SIGNAL_HANDLER handler )
{
   struct sigaction sa;

   sa.sa_sigaction = handler;
   sigemptyset(&sa.sa_mask);
   sa.sa_flags = SA_SIGINFO;

   sigaction( SIGHUP ,  &sa,  NULL );     /* Hangup (POSIX).  */
   sigaction( SIGINT ,  &sa,  NULL );     /* Interrupt (ANSI).  */
   sigaction( SIGQUIT,  &sa,  NULL );     /* Quit (POSIX).  */
   sigaction( SIGILL ,  &sa,  NULL );     /* Illegal instruction (ANSI).  */
   sigaction( SIGTRAP,  &sa,  NULL );     /* Trace trap (POSIX).  */
   sigaction( SIGABRT,  &sa,  NULL );     /* Abort (ANSI).  */
 //  sigaction( SIGEMT,   &sa,  NULL );
   sigaction( SIGFPE ,  &sa,  NULL );     /* Floating-point exception (ANSI).  */
   sigaction( SIGBUS,   &sa,  NULL );     /* BUS error (4.2 BSD).  */
   sigaction( SIGSEGV,  &sa,  NULL );     /* Segmentation violation (ANSI).  */
   sigaction( SIGSYS,   &sa,  NULL );
   sigaction( SIGALRM,  &sa,  NULL );     /* Alarm clock (POSIX).  */
   sigaction( SIGUSR1,  &sa,  NULL );     /* User-defined signal 1 (POSIX).  */
   sigaction( SIGUSR2,  &sa,  NULL );     /* User-defined signal 2 (POSIX).  */
   sigaction( SIGCHLD,  &sa,  NULL );     /* Child status has changed (POSIX).  */
   sigaction( SIGPWR,   &sa,  NULL );     /* Power failure restart (System V).  */
   sigaction( SIGWINCH, &sa,  NULL );     /* Window size change (4.3 BSD, Sun).  */
   sigaction( SIGURG,   &sa,  NULL );     /* Urgent condition on socket (4.2 BSD).  */
   sigaction( SIGIO,    &sa,  NULL );     /* I/O now possible (4.2 BSD).  */
   sigaction( SIGTSTP,  &sa,  NULL );     /* Keyboard stop (POSIX).  */
   sigaction( SIGTTIN,  &sa,  NULL );     /* Background read from tty (POSIX).  */
   sigaction( SIGTTOU,  &sa,  NULL );     /* Background write to tty (POSIX).  */
   sigaction( SIGVTALRM,&sa,  NULL );     /* Virtual alarm clock (4.2 BSD).  */
   sigaction( SIGPROF,  &sa,  NULL );     /* Profiling alarm clock (4.2 BSD).  */
   sigaction( SIGXCPU,  &sa,  NULL );     /* CPU limit exceeded (4.2 BSD).  */
   sigaction( SIGXFSZ,  &sa,  NULL );     /* File size limit exceeded (4.2 BSD).  */

   /* Ignore these signals */
   signal(SIGTERM, SIG_IGN );             /* Termination (ANSI).  */
   signal(SIGINT,  SIG_IGN);
   signal(SIGPIPE, SIG_IGN);   
   signal(SIGCONT, SIG_IGN);   
}


/*
*****************************************************************************
** FUNCTION:   signalPrintInfo
**
** PURPOSE:    Get info about the signal that occurred.
**
** PARAMETERS: sig         (in)  Signal number
**             siginfo     (in)  Siginfo structure that was passed to the handler
**
** RETURNS:
**
** NOTE:       This function should only be called from the signal handler.
** 
** *****************************************************************************
*/
void signalPrintInfo( int sig, siginfo_t* siginfo )
{
   char cmd[256];
   int pid;

   /* No need to print signal info when a voice stop is issued */
   if ( sig == SIGUSR1 )
   {
      cmsLog_notice("DECTD received signal %d specifically used for shutting down dectd...", sig);
      return;
   }

   memset (cmd, 0, sizeof(cmd));
   pid = getpid();

   cmsLog_error("------------------------------------------------------------");
   cmsLog_error("    *** Received signal %d on thread with PID %d", sig, pid );
   cmsLog_error("    *** siginfo->si_signo   = %d", siginfo->si_signo );
   cmsLog_error("    *** siginfo->si_errno   = %d", siginfo->si_errno );
   cmsLog_error("    *** siginfo->si_code    = %d", siginfo->si_code );
   cmsLog_error("    *** siginfo->si_pid     = %d", siginfo->si_pid );
   cmsLog_error("    *** siginfo->si_addr    = %p", siginfo->si_addr );
   cmsLog_error("    *** siginfo->si_status  = %p", siginfo->si_status );
   cmsLog_error("------------------------------------------------------------");

   cmsLog_notice("/proc/%d/stat : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/stat", pid);
   logFile(cmd);
   cmsLog_notice("");

   cmsLog_notice("/proc/%d/status : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/status", pid);
   logFile(cmd);
   cmsLog_notice("");

   cmsLog_notice("/proc/%d/maps : ", pid);
   snprintf(cmd, sizeof(cmd), "/proc/%d/maps", pid);
   logFile(cmd);
   cmsLog_notice("");
}

/*
*****************************************************************************
** FUNCTION:   logFile
**
** PURPOSE:    Reads the contents of a specific file and sends the lines to
**                the endpoint driver for output to the console.
**
** PARAMETERS: fileName      (in)  Name of the file to be read
**
** RETURNS:    Nothing
** *****************************************************************************
*/
static void logFile(char *fileName)
{
   FILE *fd;
   char line[1024];

   /* Open the specified file */
   if ( !(fd = fopen(fileName, "r")) )
   {
      cmsLog_error("Failed to open %s", fileName);
      return;
   }

   /* Read the file until END OF FILE */
   while( fgets(line, sizeof(line), fd) )
   {
      cmsLog_notice("%s", line);
   } 

   fclose(fd);
}
