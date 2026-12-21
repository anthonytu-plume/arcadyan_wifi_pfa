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

#include <cms.h>
#include <cms_core.h>
#include <cms_log.h>
#include <cms_msg.h>
#include <cms_util.h>
#include <dal_voice.h>

extern Bool bVoiceInitialized;

static CmsRet basVoiceAddLineStats(BAS_ArrayHandle basLineStatsArray, int vpInst, int numLines);

#ifdef DMP_VOICE_SERVICE_2
#define ADD_STATS_ITEM(function, object, itemName)                                   \
{                                                                                  \
   if (function(&parms, tempObj, MAX_STR_LEN) == CMSRET_SUCCESS)                   \
   {                                                                               \
      BAS_Object_AddString(object, itemName, tempObj);                             \
   }                                                                               \
   else                                                                            \
   {                                                                               \
      BAS_Object_AddString(object, itemName, "Invalid");                           \
   }                                                                               \
}

static Bool bAddTelemetryDelimiter = FALSE;

static CmsRet basVoiceAddCallLogStats(BAS_ArrayHandle basCallLogArray, int vpInst, int numCallLogs);
static CmsRet basVoiceAddActiveCallInformation(BAS_ArrayHandle basActiveCallInfoArray, int numLines);
#endif

/*
*****************************************************************************
** FUNCTION:   basVoiceAddLineStats
**
** PURPOSE:    Adds line statistics for all voice lines, for sending to BAS-P
**
** PARAMETERS: basLineStatsArray         (in/out)  Voice lines array to populate
**             vpInst                    (in)        Voice profile instance
**             numLines                  (in)        Number of voice lines to populate the array with
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
static CmsRet basVoiceAddLineStats(BAS_ArrayHandle basLineStatsArray, int vpInst, int numLines)
{
   DAL_VOICE_PARMS parms = {0};
   int lineInst = 0;

   if (numLines <= 0)
   {
      cmsLog_error("Invalid numLines %d", numLines);
      return CMSRET_INTERNAL_ERROR;
   }

   parms.op[0] = vpInst;

   cmsLck_acquireLock();
   for (unsigned int i = 0; i < numLines; i++)
   {
      BAS_ObjectHandle objectLineStats = BAS_Array_AddObject(basLineStatsArray);

      if (objectLineStats == NULL)
      {
         cmsLog_error("Could not add object line status for line %d", i);
         continue;
      }

      BAS_Object_AddInt32(objectLineStats, "Line", i+1);
      parms.op[1] = i;
      if (dalVoice_mapAcntNumToLineInst( vpInst, i, &lineInst ) == CMSRET_SUCCESS)
      {
         parms.op[1] = lineInst;
#ifdef DMP_VOICE_SERVICE_2
         char tempObj[MAX_STR_LEN] = { 0 };
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsInCallConnString, objectLineStats, "incomingCallsConnected");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsInCallFailedString, objectLineStats, "incomingCallsFailed");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsInCallDropString, objectLineStats, "incomingCallsDropped");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsOutCallConnString, objectLineStats, "outgoingCallsConnected");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsOutCallFailedString, objectLineStats, "outgoingCallsFailed");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsOutCallDropString, objectLineStats, "outgoingCallsDropped");

         ADD_STATS_ITEM(dalVoice_GetCcLineStatsJbUnderrunString, objectLineStats, "dspJitterBufferUnderruns");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsJbOverrunString, objectLineStats, "dspJitterBufferOverruns");

         ADD_STATS_ITEM(dalVoice_GetCcLineStatsRtpPacketSentString, objectLineStats, "rtpPacketsSent");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsRtpPacketRecvString, objectLineStats, "rtpPacketsReceived");
         ADD_STATS_ITEM(dalVoice_GetCcLineStatsRtpPacketLostString, objectLineStats, "rtpPacketsLost");
#else  // DMP_VOICE_SERVICE_2
         VoiceLineStatsObject lineStats = {0};
         if (dalVoice_GetVlStats( &parms, &lineStats ) == CMSRET_SUCCESS)
         {
            BAS_Object_AddInt32(objectLineStats, "incomingCallsReceived", lineStats.incomingCallsReceived);
            BAS_Object_AddInt32(objectLineStats, "incomingCallsAnswered", lineStats.incomingCallsAnswered);
            BAS_Object_AddInt32(objectLineStats, "incomingCallsConnected", lineStats.incomingCallsConnected);
            BAS_Object_AddInt32(objectLineStats, "incomingCallsFailed", lineStats.incomingCallsFailed);

            BAS_Object_AddInt32(objectLineStats, "outgoingCallsAttempted", lineStats.outgoingCallsAttempted);
            BAS_Object_AddInt32(objectLineStats, "outgoingCallsAnswered", lineStats.outgoingCallsAnswered);
            BAS_Object_AddInt32(objectLineStats, "outgoingCallsConnected", lineStats.outgoingCallsConnected);
            BAS_Object_AddInt32(objectLineStats, "outgoingCallsFailed", lineStats.outgoingCallsFailed);

            BAS_Object_AddInt32(objectLineStats, "rtpPacketsReceived", lineStats.packetsReceived);
            BAS_Object_AddInt32(objectLineStats, "rtpPacketsSent", lineStats.packetsSent);
            BAS_Object_AddInt32(objectLineStats, "rtpPacketsLost", lineStats.packetsLost);
            BAS_Object_AddInt32(objectLineStats, "bytesReceived", lineStats.bytesReceived);
            BAS_Object_AddInt32(objectLineStats, "bytesSent", lineStats.bytesSent);
         }
         else
         {
            BAS_Object_AddString(objectLineStats, "lineStatistics", "Not available");
         }
#endif //DMP_VOICE_SERVICE_2	  
      }
      else
      {
         BAS_Object_AddString(objectLineStats, "lineStatistics", "Not available - error reading from MDM");
      }       
   }
 
   cmsLck_releaseLock();

   return CMSRET_SUCCESS;
}

#ifdef DMP_VOICE_SERVICE_2
/*
*****************************************************************************
** FUNCTION:   basVoiceAddCallLogStats
**
** PURPOSE:    Adds call log statistics for all call logs, for sending to BAS-P
**
** PARAMETERS: basCallLogArray            (in/out)  Call log array to populate
**             vpInst                     (in)        Voice profile instance
**             numLines                   (in)        Number of call logs to populate the array with
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
static CmsRet basVoiceAddCallLogStats(BAS_ArrayHandle basCallLogArray, int vpInst, int numCallLogs)
{
   DAL_VOICE_PARMS parms = {0};
   char tempObj[MAX_STR_LEN] = { 0 };
   int logInst = 0, sessionInst = 0;

   if (numCallLogs <= 0)
   {
      cmsLog_error("Invalid numCallLogs %d", numCallLogs);
      return CMSRET_INTERNAL_ERROR;
   }

   parms.op[0] = vpInst;

   cmsLck_acquireLock();
   for (unsigned int i = 0; i < numCallLogs; i++)
   {
      BAS_ObjectHandle objectSessionStats = BAS_Array_AddObject(basCallLogArray);

      if (objectSessionStats == NULL)
      {
         cmsLog_error("Could not add session stats for session %d", i);
         continue;
      }

      BAS_Object_AddInt32(objectSessionStats, "Session", i+1);
      parms.op[1] = i;

      if (dalVoice_mapCallLogNumToInst( &parms, &logInst ) == CMSRET_SUCCESS)
      {
         parms.op[1] = logInst;
         parms.op[2] = 0;

         /* Our system always assigns 1 session per call log */
         dalVoice_mapCallLogSessionNumToInst( &parms, &sessionInst);

         parms.op[2] = sessionInst;

         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsRERL, objectSessionStats, "rerl");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsMOSLQ, objectSessionStats, "mosLq");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsMOSCQ, objectSessionStats, "mosCq");

         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsRoundTripDelay, objectSessionStats, "roundTripDelay");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsLossRate, objectSessionStats, "packetLossRate");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsDiscardRate, objectSessionStats, "packetDiscardRate");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionStatsRemLossRate, objectSessionStats, "remoteLossRate");

         ADD_STATS_ITEM(dalVoice_GetCallLogSessionSrcRtpPacketsReceived, objectSessionStats, "rtpPacketsReceived");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionSrcRtpPacketsSent, objectSessionStats, "rtpPacketsSent");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionSrcRtpPeakJitter, objectSessionStats, "peakJitter");
         ADD_STATS_ITEM(dalVoice_GetCallLogSessionSrcRtpMeanJitter, objectSessionStats, "meanJitter");
      }
      else
      {
         BAS_Object_AddString(objectSessionStats, "sessionStatistics", "Not available");
      }
   }
 
   cmsLck_releaseLock();

   return CMSRET_SUCCESS;
}

/*
*****************************************************************************
** FUNCTION:   basVoiceAddActiveCallInformation
**
** PURPOSE:    Adds active call information for all voice lines, for sending to BAS-P
**
** PARAMETERS: basLineStatsArray         (in/out)  Voice lines array to populate
**             vpInst                    (in)        Voice profile instance
**             numLines                  (in)        Number of voice lines to populate the array with
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
static CmsRet basVoiceAddActiveCallInformation(BAS_ArrayHandle basActiveCallInfoArray, int numLines)
{
   unsigned int mosLq = 0, pseudoMos = 0, timestamp = 0;
   float mosLqFloat = 0.0, pseudoMosFloat = 0.0;
   unsigned int numberOfActiveCalls = 0;

   if (numLines <= 0)
   {
      cmsLog_error("Invalid numLines %d", numLines);
      return CMSRET_INTERNAL_ERROR;
   }

   cmsLck_acquireLock();

   for (unsigned int i = 0; i < numLines; i++)
   {
      BAS_ObjectHandle objectLineActiveCallInfo = BAS_Array_AddObject(basActiveCallInfoArray);
      if (objectLineActiveCallInfo == NULL)
      {
         cmsLog_error("Could not add objectLineActiveCallInfo");
         break;
      }

      BAS_Object_AddInt32(objectLineActiveCallInfo, "line", i+1);
      dalVoice_GetNumActiveCallsOnLine(i, &numberOfActiveCalls);
      BAS_Object_AddInt32(objectLineActiveCallInfo, "activeCalls", numberOfActiveCalls);
      if (numberOfActiveCalls > 0)
      {
         /* Add PESQ information for every line and every call, if this information is present */
         BAS_ArrayHandle objectMosScores = BAS_Object_AddArray(objectLineActiveCallInfo, "mosScores");
         if (objectMosScores == NULL)
         {
            cmsLog_error("Could not add objectPesqScores object"); 
         }
         else
         {
            for (unsigned int j = 0; j < numberOfActiveCalls; j++)
            {
               BAS_ObjectHandle objectLineMosScores = BAS_Array_AddObject(objectMosScores);
               if (objectLineMosScores == NULL )
               {
                  cmsLog_debug("Could not add objectLineMosScores");
                  continue;
               }

               BAS_Object_AddInt32(objectLineMosScores, "connection", j+1);
               dalVoice_GetActiveCallStatsMosScores(i, j, &pseudoMos, &mosLq, &timestamp);
               /* Convert from integer value (e.g. 40, 45) into standard MOS score range (4.0, 4.5) */
               mosLqFloat = 0.1*mosLq;
               pseudoMosFloat = 0.1*pseudoMos;
               BAS_Object_AddDouble(objectLineMosScores, "mosLqScore", mosLqFloat);
               BAS_Object_AddDouble(objectLineMosScores, "pseudoMosScore", pseudoMosFloat);
               BAS_Object_AddInt32(objectLineMosScores, "timestamp", timestamp);
            }
         }
         bAddTelemetryDelimiter = TRUE;
      }
   }

   cmsLck_releaseLock();

   return CMSRET_SUCCESS;
}
#endif  // DMP_VOICE_SERVICE_2

/*
*****************************************************************************
** FUNCTION:   voice_telemetry_handler
**
** PURPOSE:    Handles telemetry requests from BAS-P on the voice client side
**
** PARAMETERS: resp      (in/out)  response to BAS-P to populate with voice information
**
** RETURNS:
**
** NOTE:       Executed in BAS library context
** 
** *****************************************************************************
*/
void voice_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   DAL_VOICE_PARMS parms = {0};
   char tempObj[MAX_STR_LEN] = { 0 };
   int vpInst = 0, numOfLine = 0;
#ifdef DMP_VOICE_SERVICE_2   
   int numOfCallLog = 0, numOfFxs = 0, fxsInst, clientInst;
   unsigned int mosLq = 0, pseudoMos = 0, timestamp = 0, numberOfActiveCalls = 0;
   float mosLqFloat = 0.0, pseudoMosFloat = 0.0;
#endif   
   CmsRet ret;
   char *subString = NULL;

   BAS_Message_SetVersion(resp, VOICE_TELEMETRY_VERSION);

   // use helper functions to get platform info
   unsigned long long uptimeMsec = 0;
   BAS_Utsname uts;
   BAS_Uname(&uts);
   BAS_GetUptime(&uptimeMsec);

   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   BAS_ObjectHandle input = BAS_Message_GetData(req);

   /* Specifies which parts of voice query to include in response */
   subString = BAS_Object_GetString(input, "include");
   if (subString == NULL || subString[0] == '\0')
   {
      /* 
       * If no include substring is present, this means that the query
       *  requested all objects that voice is capable of returning.
       *  This is what NULL substring will indicate for the rest of this
       *  function, which will then populate all objects
       */ 
      cmsLog_debug("No include substring present");
      subString = NULL;
   }
   else
   {
      /* Only a specific object, denoted by substring, needs to be returned */
      cmsLog_debug("Substring %s", subString);
   } 

#ifdef DMP_VOICE_SERVICE_2
   if ( subString != NULL && !strncmp(subString, "activeCallInformation", MAX_STR_LEN) )
   {
      /* 
       * voice/activeCalls query is intended for use by the "push" of active calls data
       *  from BAS-D to BAS-P. If there are no active calls in the system, we do not 
       *  want to send any data from device to BAS-P. Setting response to NULL
       *  ensures that. A "pull" style query of voice/activeCalls will time out if
       *  there are no active calls in the system.
       */
      cmsLck_acquireLock();
      Bool bActiveCallsInSystem = dalVoice_CheckForActiveVoiceCalls();
      cmsLck_releaseLock();
      if (bActiveCallsInSystem == FALSE)
      {
         if (bAddTelemetryDelimiter == TRUE)
         {
            /* 
             * We add the telemetry delimiter with zero active calls for all lines. 
             *  Clear the flag to make sure we only do this once, and avoid doing it for
             *  further active call telemetry requests
             */
            bAddTelemetryDelimiter = FALSE;
         }
         else
         {
            cmsLog_debug("No active calls in system");
            BAS_Message_SetData(resp, NULL);
            return;
         }
      }
   }
#endif

   BAS_Object_AddString(root, "vendor", "rg");
   BAS_Object_AddString(root, "client", "voice");
   BAS_Object_AddString(root, "telemetry", "voice");
   BAS_Object_AddInt32(root, "basVersion", 2);
   BAS_Object_AddString(root, "machineArch", uts.machine);
   BAS_Object_AddString(root, "osName", uts.sysname);
   BAS_Object_AddString(root, "osVersion", uts.release);
   BAS_Object_AddString(root, "osBuild", uts.version);
   BAS_Object_AddDouble(root, "uptime", uptimeMsec);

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

   parms.op[0] = vpInst;
   parms.op[1] = 0;
   GET_VOICE_APP_STATE(root, parms, tempObj);
#ifdef DMP_VOICE_SERVICE_2
   ret = dalVoice_GetNumOfLine( &parms, &numOfLine );
#else
   ret = dalVoice_GetNumAccPerSrvProv( 0, &numOfLine );
#endif
   if (ret != CMSRET_SUCCESS )
   {
      cmsLog_error("Could not obtain number of VOIP lines");
      numOfLine = 0;
   }

   if (subString == NULL || !strncmp(subString, "lineStatus", MAX_STR_LEN) )
   {
      BAS_Object_AddInt32(root, "numberOfVoipLines", numOfLine);

      BAS_ArrayHandle objectVoipStatus = BAS_Object_AddArray(root, "lineStatus");
      if (objectVoipStatus == NULL)
      {
         cmsLog_error("Could not add objectVoipStatus object");
      }
      else
      {
         for (unsigned int i = 0; i < numOfLine; i++)
         {
            BAS_ObjectHandle objectLineStatus = BAS_Array_AddObject(objectVoipStatus);
            if (objectLineStatus == NULL)
            {
               cmsLog_error("Could not add objectLineStatus");
               break;
            }

            BAS_Object_AddInt32(objectLineStatus, "line", i+1);
            parms.op[1] = i;
#ifdef DMP_VOICE_SERVICE_2
            if (dalVoice_mapAcntNumToClientInst( &parms, &clientInst ) == CMSRET_SUCCESS)
            {
               parms.op[1] = clientInst;
               if (dalVoice_GetSipClientStatus(&parms, tempObj, MAX_STR_LEN) == CMSRET_SUCCESS)
#else
            int lineInst;
            if (dalVoice_mapAcntNumToLineInst( vpInst, i, &lineInst ) == CMSRET_SUCCESS)
            {
               parms.op[1] = lineInst;
               if (dalVoice_GetVlVoipStatus(&parms, tempObj, MAX_STR_LEN) == CMSRET_SUCCESS)
#endif
               {
                  BAS_Object_AddString(objectLineStatus, "lineStatus", tempObj);
               }
               else
               {
                  BAS_Object_AddString(objectLineStatus, "lineStatus", "Invalid");
               }
   
#ifdef DMP_VOICE_SERVICE_2
               /* Add PESQ information for every line and every call, if this information is present */
               dalVoice_GetNumActiveCallsOnLine(i, &numberOfActiveCalls);

               BAS_ArrayHandle objectMosScores = BAS_Object_AddArray(objectLineStatus, "mosScores");
               if (objectMosScores == NULL)
               {
                  cmsLog_error("Could not add objectPesqScores object"); 
               }
               else
               {
                  if (numberOfActiveCalls == 0)
                  {
                     /* 
                      * If the number of active calls on the line is zero, this code will ensure that 
                      *  we pass through the for loop below once, and as a result, add only one
                      *  MOS scores object, and populate it with zeros. This is needed for BAS display
                      *  of voice quality scores on the sliding graph when no calls are present
                      */
                     numberOfActiveCalls = 1;
                  }
                  for (unsigned int j = 0; j < numberOfActiveCalls; j++)
                  {
                     BAS_ObjectHandle objectLineMosScores = BAS_Array_AddObject(objectMosScores);
                     if (objectLineMosScores == NULL )
                     {
                        cmsLog_debug("Could not add objectLineMosScores");
                        continue;
                     }

                     BAS_Object_AddInt32(objectLineMosScores, "connection", j+1);
                     dalVoice_GetActiveCallStatsMosScores(i, j, &pseudoMos, &mosLq, &timestamp);
                     /* Convert from integer value (e.g. 40, 45) into standard MOS score range (4.0, 4.5) */
                     mosLqFloat = 0.1*mosLq;
                     pseudoMosFloat = 0.1*pseudoMos;
                     BAS_Object_AddDouble(objectLineMosScores, "mosLqScore", mosLqFloat);
                     BAS_Object_AddDouble(objectLineMosScores, "pseudoMosScore", pseudoMosFloat);
                     BAS_Object_AddInt32(objectLineMosScores, "timestamp", timestamp);
                  }
               }
#endif
            }
            else
            {
               BAS_Object_AddString(objectLineStatus, "lineStatus", "Not available");
            }
         }
      }
   }

   cmsLck_releaseLock();

#ifdef DMP_VOICE_SERVICE_2
   if ( subString != NULL && !strncmp(subString, "activeCallInformation", MAX_STR_LEN))
   {
      BAS_ArrayHandle objectLineActiveCallInfo = BAS_Object_AddArray(root, "activeCallInformation");
      if (objectLineActiveCallInfo == NULL)
      {
         cmsLog_error("Could not add objectLineActiveCallInfo object");
      }
      else
      {
         if (basVoiceAddActiveCallInformation(objectLineActiveCallInfo, numOfLine) != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not add active call information");       
         }
      }
   }
#endif

   if (subString == NULL || !strncmp(subString, "callStats", MAX_STR_LEN) )
   {
      BAS_ArrayHandle objectVoiceStats = BAS_Object_AddArray(root, "callStats");
      if (objectVoiceStats == NULL)
      {
         cmsLog_error("Could not add objectVoiceStats object");
      }
      else
      {
         if (basVoiceAddLineStats(objectVoiceStats, vpInst, numOfLine) != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not add line statistics");       
         }
      }
   }

   /* System, call log and FXS items are only available for TR-104v2 in MDM */
   if (subString == NULL || !strncmp(subString, "system", MAX_STR_LEN) )
   {
      BAS_ObjectHandle system = BAS_Object_AddObject(root, "system");
      if (system == NULL)
      {
         cmsLog_error("Could not add system object");
      }
#ifdef DMP_VOICE_SERVICE_2
      else
      {
         cmsLck_acquireLock();
         parms.op[0] = vpInst;
         parms.op[1] = 0;
         ret = dalVoice_GetDspHalUnderruns( &parms, (char*)tempObj, MAX_STR_LEN );
         if (ret != CMSRET_SUCCESS )
         {
            BAS_Object_AddString(system, "dspHalUnderruns", "Could not get DSP HAL underruns");
         }
         else
         {
            BAS_Object_AddString(system, "dspHalUnderruns", tempObj);
         }

         ret = dalVoice_GetPeakDspHalUnderruns( &parms, (char*)tempObj, MAX_STR_LEN );
         if (ret != CMSRET_SUCCESS )
         {
            BAS_Object_AddString(system, "peakDspHalUnderruns", "Could not get peak DSP HAL underruns");
         }
         else
         {
            BAS_Object_AddString(system, "peakDspHalUnderruns", tempObj);
         }
         cmsLck_releaseLock();
      }
#else // DMP_VOICE_SERVICE_2
      BAS_Object_AddString(system, "dspHalUnderruns", "N/A for TR104v1");
      BAS_Object_AddString(system, "peakDspHalUnderruns", "N/A for TR104v1");
#endif // DMP_VOICE_SERVICE_2
   }

#ifdef DMP_VOICE_SERVICE_2
   if (subString == NULL || !strncmp(subString, "session", MAX_STR_LEN) )
   {
      cmsLck_acquireLock();
      ret = dalVoice_GetNumCallLog( &parms, (char*)tempObj, MAX_STR_LEN );
      cmsLck_releaseLock();
      if (ret != CMSRET_SUCCESS )
      {
         cmsLog_error("Could not get number of call logs");  
      }
      else
      {
         numOfCallLog = atoi(tempObj);
      }

      if (numOfCallLog <= 0)
      {
         BAS_ObjectHandle session = BAS_Object_AddObject(root, "session");
         if (session == NULL)
         {
            cmsLog_error("Could not add session object");
         }
         else
         {
            BAS_Object_AddString(session, "calls", "No call logs recorded");
         }
      }
      else
      {
         BAS_ArrayHandle session = BAS_Object_AddArray(root, "session");
         if (session == NULL)
         {
            cmsLog_error("Could not add session object");
         }
         else
         {
            if (basVoiceAddCallLogStats(session, vpInst, numOfCallLog) != CMSRET_SUCCESS)
            {
               cmsLog_error("Could not add line statistics");       
            }
         }
      }
   }

   if (subString == NULL || !strncmp(subString, "fxs", MAX_STR_LEN) )
   {
      BAS_ArrayHandle objectFxsStatus = BAS_Object_AddArray(root, "fxs");

      if (objectFxsStatus == NULL)
      {
         cmsLog_error("Could not add fxs object");
      }
      else
      {
         cmsLck_acquireLock();
         dalVoice_GetNumPhysFxsEndpt( &numOfFxs );
         for (unsigned int i = 0; i < numOfFxs; i++)
         {
            BAS_ObjectHandle objectEcanStatus = BAS_Array_AddObject(objectFxsStatus);
            if (objectEcanStatus == NULL)
            {
               cmsLog_error("Could not add objectEcanStatus");
               break;
            }

            BAS_Object_AddInt32(objectEcanStatus, "Line", i+1);
            parms.op[1] = i;
            if ( dalVoice_mapPotsFxsNumToInst( &parms, &fxsInst ) == CMSRET_SUCCESS)
            {
               parms.op[1] = fxsInst;
               if (dalVoice_GetFxsEcanConvergeStatus(&parms, tempObj, MAX_STR_LEN) == CMSRET_SUCCESS)
               {
                  BAS_Object_AddString(objectEcanStatus, "ecanConvergenceStatus", tempObj);
               }
               else
               {
                  BAS_Object_AddString(objectEcanStatus, "ecanConvergenceStatus", "Invalid");
               }
            }
            else
            {
               BAS_Object_AddString(objectEcanStatus, "ecanConvergenceStatus", "Not available");
            }
         }
         cmsLck_releaseLock();
      }
   }
#endif // DMP_VOICE_SERVICE_2
   
#ifdef DMP_VOICE_SERVICE_2
   BAS_Object_AddString(root, "dataModel", "TR104v2");
#else  // DMP_VOICE_SERVICE_2
   BAS_Object_AddString(root, "dataModel", "TR104v1");
#endif // DMP_VOICE_SERVICE_2

   BAS_Message_SetData(resp, root);
}
