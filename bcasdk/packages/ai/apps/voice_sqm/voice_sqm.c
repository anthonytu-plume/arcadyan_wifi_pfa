/***********************************************************************
 *
<:copyright-BRCM:2023:proprietary:voice

   Copyright (c) 2023 Broadcom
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

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>
#include <dirent.h>

#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "cms_core.h" // for MDMOID_VOICE_SQM_CFG
#include "cms_lck.h" // for cmsLck_acquireLock
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "dal_voice.h"
#include "tflow_api.h"
#include "endpoint_api.h"
#include "bp3_license.h"

#define MAX_STR 1024
#define LASTSTATSARRAY_SIZE 20   /* Max number of active call sessions to track */
#define CONTINUOUS_STATS_RATE 1  /* Num of seconds between stats updates */
#define MIN_AUDIO_ACTIVE_THRESHOLD_VAD_DISABLE 50 /* min 50ms threshold for active voice when vad disabled */
#define MIN_AUDIO_ACTIVE_THRESHOLD_VAD_ENABLE 900 /* 900ms threshold for active voice when VAD enabled */
#define ARRAY_ROW_SIZE ( TFLOW_API_INPUT_ARRAY_SIZE / TFLOW_API_INPUT_ARRAY_ROWS ) /* Number of elements in one row */

typedef struct
{
   UINT8 uValid;           /* invalid if 0, otherwise valid */
   UINT8 uEp;              /* endpoint ID */
   UINT8 uCnxId;           /* connection ID */

   EPZCNXSTATS epStats;    /* last endpoint stats */
   UINT32 uUnderruns;      /* last underruns */
   UINT32 uPeakUnderruns;  /* last peak underruns */
   UINT32 pcmUnderflow;    /* last pcm underruns */
   UINT32 pcmOverflow;     /* last pcm overruns */
   UINT32 bufUnderruns;    /* last buffer underruns */
   UINT32 bufOverruns;     /* last buffer overruns */
   long lastTimeSec;       /* last update timestamp in seconds */

   float inputData[TFLOW_API_INPUT_ARRAY_SIZE]; /* input data array */
   UINT8 uDataCnt;         /* Data array row index (max TFLOW_API_INPUT_ARRAY_ROWS) */
   UINT8 uActive_detected; /* active audio signal detected in this period
                              - the integer represents the row where the
                              first active audio signal was detected */
} LASTSTATSTYPE;

static void *msgHandle = NULL;            /* CMS message handle */
static char currTimeStr[512] = { 0 };     /* Current time string */
static int bp3Status = -1;                /* Current BP3 status, -1 = Uninitialized, 0 = Disabled, 1 = Enabled */
static LASTSTATSTYPE lastStatsArr[LASTSTATSARRAY_SIZE] = { 0 };/* Last received endpoint stats array */
static char modelFolder[] = "/etc/voice";
static char modelPrefix[] = "VSQM_";
static char modelSuffix[] = ".bstm";
static int criticalFailed = 0;          /* set this flag when unrecoverable errors: load model failed, incorrect model name etc */
static int bstmInited = 0;              /* set this flag after bstm initialized successfully */

/*------------------------------ FUNCTIONS ---------------------------------------*/
/***********************************************************************************
**  FUNCTION:   getLastStats
**
**  PURPOSE:    Retrieves a pointer to a matching last stats object.
**
**  PARAMETERS:
**              uEp    - Endpoint index
**              uCnxId - Connection ID
**
**  RETURNS:    Pointer to the last stats for the specific connection.
**
**  NOTES:      If no previous stats are available, an empty object is returned.
**
***********************************************************************************/
static LASTSTATSTYPE *getLastStats(UINT8 uEp, UINT8 uCnxId)
{
   LASTSTATSTYPE *pFirstEmptyStat = NULL;

   for (int i = 0; i < LASTSTATSARRAY_SIZE; i++)
   {
      if (!pFirstEmptyStat && !lastStatsArr[i].uValid)
      {
         pFirstEmptyStat = &lastStatsArr[i];
      }
      else if (lastStatsArr[i].uValid
               && uEp == lastStatsArr[i].uEp
               && uCnxId == lastStatsArr[i].uCnxId)
      {
         return &lastStatsArr[i];
      }
   }

   /* No existing stats found, try to reserve one */
   if (pFirstEmptyStat)
   {
      memset(pFirstEmptyStat, 0, sizeof(LASTSTATSTYPE));
      pFirstEmptyStat->uValid = TRUE;
      pFirstEmptyStat->uEp = uEp;
      pFirstEmptyStat->uCnxId = uCnxId;
   }
   else
   {
      bcmuLog_error("getLastStats:ERROR: No more space!");
   }

   return pFirstEmptyStat;
}

/***********************************************************************************
**  FUNCTION:   printStatsVoipMetrics
**
**  PURPOSE:    Prints the voip metrics stats to the console.  Can be used to collect
**              training data.
**
**  PARAMETERS:
**              epVoipMetrics - Pointer to VOIP metrics
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void printStatsVoipMetrics(EPVOIPMETRICS *epVoipMetrics)
{
   bcmuLog_debug("[%s]:filtered: " "%u,%u,%u,%u,%u,%u,%d,%d,%d,%u" ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u"
                  , currTimeStr
                  //epVoipMetrics->uSSRCOfSource;            /* SSRC of source */

                  , epVoipMetrics->uLossRate
                  , epVoipMetrics->uDiscardRate
                  , epVoipMetrics->uBurstDensity
                  , epVoipMetrics->uGapDensity
                  /*, epVoipMetrics->uBurstDuration */
                  /*, epVoipMetrics->uGapDuration */
                  , epVoipMetrics->uRoundTripDelay
                  , epVoipMetrics->uEndSystemDelay
                  , epVoipMetrics->sSignalLevel
                  , epVoipMetrics->sNoiseLevel
                  , epVoipMetrics->sRERL
                  , epVoipMetrics->uGMin

                  , epVoipMetrics->uRFactor
                  , epVoipMetrics->uExtRFactor
                  , epVoipMetrics->uMOSLQ
                  , epVoipMetrics->uMOSCQ
                  , epVoipMetrics->uPLC
                  , epVoipMetrics->uJbAdaptive
                  , epVoipMetrics->uJbRate
                  , epVoipMetrics->uJbNominal
                  , epVoipMetrics->uJbMax
                  , epVoipMetrics->uJbAbsMax
                 );
}

/***********************************************************************************
**  FUNCTION:   setActiveCallStatsMosLq
**
**  PURPOSE:    Sets the MOS-LQ value of active call stats
**
**  PARAMETERS:
**              epCid - Endpoint index
**              epId  - Connection ID
**              mosLq - MOS-LQ value to set
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void setActiveCallStatsMosLq(UINT8 epCid, UINT8 epId, UINT8 mosLq)
{
   cmsLck_acquireLock();
   if (dalVoice_SetActiveCallStatsMosLq(epCid, epId, mosLq) != CMSRET_SUCCESS)
   {
      bcmuLog_error("%s: Could not record MOS-LQ in MDM for endpoint %d, connection %d", __FUNCTION__, epId, epCid);
   }
   cmsLck_releaseLock();
}

/***********************************************************************************
**  FUNCTION:   setActiveCallStatsPseudoMos
**
**  PURPOSE:    Sets the pseudo-MOS value of active call stats
**
**  PARAMETERS:
**              epCid     - Endpoint index
**              epId      - Connection ID
**              pseudoMos - pseudo MOS value to set
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void setActiveCallStatsPseudoMos(UINT8 epCid, UINT8 epId, float pseudoMos)
{
   /* Rounded pseudo MOS will give one decimal point precision */
   if (pseudoMos < 0)
   {
       bcmuLog_notice("%s: Negative pseudo MOS %f reported; ignore", pseudoMos);
       return;
   }

   unsigned int roundedPseudoMos = pseudoMos*10;
   cmsLck_acquireLock();
   if (dalVoice_SetActiveCallStatsPseudoMos(epCid, epId, roundedPseudoMos) != CMSRET_SUCCESS)
   {
      bcmuLog_error("%s: Could not record pseudo-MOS in MDM for endpoint %d, connection %d", __FUNCTION__, epId, epCid);
   }
   cmsLck_releaseLock();
}

/***********************************************************************************
**  FUNCTION:   deleteActiveCallStatsInstance
**
**  PURPOSE:    delete active call stats object
**
**  PARAMETERS:
**              epCid - Endpoint index
**              epId  - Connection ID
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void deleteActiveCallStatsInstance(UINT8 epCid, UINT8 epId)
{
   cmsLck_acquireLock();
   if (dalVoice_DeleteActiveCallStatsInstance(epCid, epId) != CMSRET_SUCCESS)
   {
      bcmuLog_error("%s: Could not delete active call stats object in MDM for endpoint %d, connection %d", __FUNCTION__, epId, epCid);
   }
   cmsLck_releaseLock();
}

/***********************************************************************************
**  FUNCTION:   printStats
**
**  PURPOSE:    Prints the stats to the console.  Can be used to collect
**              training data.
**
**  PARAMETERS:
**              uEp            - Endpoint index
**              uCnxId         - Connection ID
**              epStats        - Pointer to stats
**              uUnderruns     - Underruns count
**              uPeakUnderruns - Peak underruns count
**              pLastStats     - Pointer to the last saved stats
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void printStats(UINT8 uEp, UINT8 uCnxId, EPZCNXSTATS *epStats,
                       UINT32 uUnderruns, UINT32 uPeakUnderruns,
                       UINT32 pcmUnderflow, UINT32 pcmOverflow,
                       UINT32 bufUnderruns, UINT32 bufOverruns,
                       LASTSTATSTYPE *pLastStats)
{
   bcmuLog_debug("[%s]:(%u,%u):filtered:v6: "
                 "%u,%u,%u,%u,%u,%d,%u,%u,%u,%u"
                 ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u"
                 ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u"
                 ",%u,%u"
                  , currTimeStr, uEp, uCnxId

                  , epStats->codecType        /* Codec type */
                  , epStats->txpkts - pLastStats->epStats.txpkts
                  , epStats->txbytes - pLastStats->epStats.txbytes
                  , epStats->rxpkts - pLastStats->epStats.rxpkts
                  , epStats->rxbytes - pLastStats->epStats.rxbytes
                  , epStats->lost - pLastStats->epStats.lost
                  , epStats->discarded - pLastStats->epStats.discarded
                  , epStats->overRuns - pLastStats->epStats.overRuns
                  , epStats->underRuns - pLastStats->epStats.underRuns
                  , epStats->jitter

                  , epStats->interarrMinJitter
                  , epStats->interarrMeanJitter
                  , epStats->interarrMaxJitter
                  , epStats->peakJitter
                  , epStats->jbMin
                  , epStats->jbAvg
                  , epStats->jbMax
                  , epStats->latency
                  , epStats->peakLatency
                  , epStats->MOSLQ

                  , epStats->MOSCQ
                  , uUnderruns - pLastStats->uUnderruns
                  , uPeakUnderruns - pLastStats->uPeakUnderruns
                  , epStats->extStats.egressRtpLossFraction
                  , epStats->extStats.meanAbsoluteJitter
                  , epStats->extStats.maxMeanAbsoluteJitter
                  , epStats->extStats.ajcRepeatCount - pLastStats->epStats.extStats.ajcRepeatCount
                  , epStats->extStats.ajcPhaseJitterCount  - pLastStats->epStats.extStats.ajcPhaseJitterCount
                  , pcmUnderflow - pLastStats->pcmUnderflow
                  , pcmOverflow - pLastStats->pcmOverflow

                  , bufUnderruns - pLastStats->bufUnderruns
                  , bufOverruns - pLastStats->bufOverruns

                  //,epStats->extStats.active_period /* the total active signal duration in this frame */
                  //,burstCount;       /* burstCount (RFC3611 A.2 c13)*/
                  //,maxPacketDelayVariationPositive; /* */
                  //,maxPacketDelayVariationNegative; /* */
                  //,epStats->bFinal;           /* if TRUE, connection statistics are final on call termination */
                  //,epStats->discarded_frames; /* discarded from jitter buffer */
                  //,txRtcpPkts;       /* Number of ingress RTCP packets */
                  //,rxRtcpPkts;       /* Number of egress RTCP packets */
                  //,txRtcpXrPkts;     /* Number of egress RTCP XR packets */
                  //,rxRtcpXrPkts;     /* Number of egress RTCP XR packets */
                 );

   bcmuLog_debug("[%s]:(%u,%u): " "%u,%u,%u,%u,%u,0x%X,0x%X,%u,%u"
                  , currTimeStr, uEp, uCnxId

                  , epStats->bFinal
                  , epStats->txRtcpPkts
                  , epStats->rxRtcpPkts
                  , epStats->txRtcpXrPkts
                  , epStats->rxRtcpXrPkts
                  , epStats->localSSRC
                  , epStats->remoteSSRC
                  , epStats->bLocalCollected
                  , epStats->bRemoteCollected
                 );

   printStatsVoipMetrics(&epStats->localVoipMetrics);
   printStatsVoipMetrics(&epStats->remoteVoipMetrics);

   setActiveCallStatsMosLq(pLastStats->uCnxId, pLastStats->uEp, epStats->MOSLQ);
}

/***********************************************************************************
**  FUNCTION:   printCnxParms
**
**  PURPOSE:    Prints the stats to the console.  Can be used to collect
**              training data.
**
**  PARAMETERS:
**              uEp            - Endpoint index
**              uCnxId         - Connection ID
**              epStats        - Pointer to stats
**              uUnderruns     - Underruns count
**              uPeakUnderruns - Peak underruns count
**              pLastStats     - Pointer to the last saved stats
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void printCnxParms(UINT8 uEp, UINT8 uCnxId, EPZCNXPARAM *epConnParms )
{
   bcmuLog_debug("[%s]:(%u,%u):filtered: " "%u,%u,%u,%u,%u,%u,%u,%u,%u"
                  , currTimeStr, uEp, uCnxId

                  , epConnParms->mode
                  , epConnParms->cnxParmList.recv.period[0]
                  , epConnParms->cnxParmList.send.period[0]
                  , epConnParms->silence
                  , epConnParms->comfortNoise
                  , epConnParms->dataMode
                  , epConnParms->digitRelayType
                  , epConnParms->rtcpXRConfig
                  , epConnParms->rtcpIntMs
                 );
}
/***********************************************************************************
**  FUNCTION:   checkBp3Status
**
**  PURPOSE:    Checks if BP3 license is provisioned
**
**  PARAMETERS: None
**
**  RETURNS:    1 if provisioned, 0 not provisioned
**
**  NOTES:      None
**
***********************************************************************************/
static int checkBp3Status()
{
   if (-1 == bp3Status)
   {
      /* Only check one time */
      int ret = bcm_license_check(BP3_FEATURE_ENABLE_ML);
      bcmuLog_notice("bcm_license_check returned = %d", ret);

      bp3Status = (1 == ret ? 1 : 0);
   }

   if (0 == bp3Status)
   {
      bcmuLog_error("BP3_FEATURE_ENABLE_ML is not provisioned on this board."
                    "  Please obtain a valid license to use this feature.");
   }

   return (1 == bp3Status ? 1 : 0);
}

/***********************************************************************************
**  FUNCTION:   checkInitTf
**
**  PURPOSE:    Checks if Tensorflow is initialized with the specified codec.
**
**  PARAMETERS:
**              codecType - Data codec type
**
**  RETURNS:    1 if successful, 0 otherwise
**
**  NOTES:      If the initialization fails, we will not try again.
**
***********************************************************************************/
static int checkInitTf(CODEC_TYPE codecType)
{
   const char *pFileStr = NULL;
   char vqModelStr[MAX_STR] = { 0 };
   int ret = 0;      /* default value as error */

   if( criticalFailed )
   {
      bcmuLog_notice("unrecoverable failure detected, need system reboot!");
      return ret;
   }

   /* check bstm model initialization status */
   if( !bstmInited )
   {
      // Search folder for model files
      struct dirent *pD = NULL;
      DIR *pDir = opendir(modelFolder);
      while (NULL != (pD = readdir(pDir)))
      {
         // Make sure the file is long enough
         if (strlen(modelPrefix) + strlen(modelSuffix) >= strlen(pD->d_name))
         {
            // Filename is too short
            continue;
         }

         // Check prefix
         if (0 == strncmp(modelPrefix, pD->d_name, strlen(modelPrefix)))
         {
            // Check suffix
            int suffixStart = strlen(pD->d_name) - strlen(modelSuffix);
            if (0 == strncmp(modelSuffix, &pD->d_name[suffixStart], strlen(modelSuffix)))
            {
               // Create full path
               snprintf(vqModelStr, sizeof(vqModelStr), "%s/%s", modelFolder, pD->d_name);
               pFileStr = vqModelStr;
               break;
            }
         }
      }
      closedir(pDir);

      /* check whether the model been found */
      if (!pFileStr)
      {
         /* unrecoverable error, return failure */
         bcmuLog_error("Failed to find a valid model in '%s'", modelFolder);
         criticalFailed = 1;
      }
      else
      {
         bcmuLog_notice("Loading model '%s'", pFileStr);

         // Initialize Tensorflow model
         int res = tflow_api_init(pFileStr);
         if (res < 0)
         {
            /* unrecoverable error, return failure */
            bcmuLog_error("tflow_api_init() failed (%d)", res);
            criticalFailed = 1;
         }
         else
         {
            /* initialized successfully, continue for codec check */
            bstmInited = 1;
         }
      }
   }

   /* check bstm model initialization status */
   if( bstmInited )
   {
      // Check if codec is supported
      if ( CODEC_PCMU == codecType ||
           CODEC_PCMA == codecType ||
           CODEC_G729B == codecType)
      {
          /* if codec is supported, and bstm is already initialized,
           * return 1 to indicates bstm is ready for inference
           */
          ret = 1;
      }
      else
      {
          /* bstm is ready but codec is not supported,
           * return 0 to indicates can't perform inference
           */
          bcmuLog_notice("unsupported codec type(%d)", codecType);
          ret = 0;
      }
   }

   return ret;
}

/***********************************************************************************
**  FUNCTION:   clearLastStats
**
**  PURPOSE:    Clear the last stats info.
**
**  PARAMETERS:
**              pLastStats     - Pointer to the last saved stats and input array
**
**  RETURNS:    Nothing
**
**  NOTES:      None
**
***********************************************************************************/
static void clearLastStats(LASTSTATSTYPE *pLastStats)
{
   memset(pLastStats->inputData, 0, sizeof(float) * TFLOW_API_INPUT_ARRAY_SIZE);
   pLastStats->uDataCnt = 0;
   pLastStats->uActive_detected = 0;
}

/***********************************************************************************
**  FUNCTION:   shiftUpLastStats
**
**  PURPOSE:    Shift the last stats info up by one row.
**
**  PARAMETERS:
**              pLastStats - Pointer to the last saved stats and input array
**
**  RETURNS:    Nothing
**
**  NOTES:      None
**
***********************************************************************************/
static void shiftUpLastStats(LASTSTATSTYPE *pLastStats)
{
   float newData[TFLOW_API_INPUT_ARRAY_SIZE] = { 0 };

   // Shift all values up one row
   memcpy(newData, pLastStats->inputData + ARRAY_ROW_SIZE,
          sizeof(float) * (TFLOW_API_INPUT_ARRAY_SIZE - ARRAY_ROW_SIZE));
   memcpy(pLastStats->inputData, newData, sizeof(float) * TFLOW_API_INPUT_ARRAY_SIZE);

   // Decrement number of rows
   pLastStats->uDataCnt--;

   // Decrement active detected row
   if (pLastStats->uActive_detected > 0)
   {
      pLastStats->uActive_detected--;
   }
}

/***********************************************************************************
**  FUNCTION:   checkActive
**
**  PURPOSE:    check whether the current data frame contains active
**              signal period longer then threshold
**
**  PARAMETERS:
**              epStats, RTP stats structure, contains current active time.
**              pLastStats, lastest stats structure, contains previous active time.
**
**  RETURNS:    TRUE - when current data collection active state detected
**              or FALSE - when not detected yet.
**
***********************************************************************************/
static UBOOL8 checkActive( EPZCNXSTATS *epStats, EPZCNXPARAM *epCnxParams, LASTSTATSTYPE *pLastStats)
{
   UINT32 duration = 0;

   duration = epStats->extStats.active_period - pLastStats->epStats.extStats.active_period;

   bcmuLog_debug("[%s]:the previous active period (%u)", currTimeStr, pLastStats->epStats.extStats.active_period);
   bcmuLog_debug("[%s]:the current active period (%u)", currTimeStr, epStats->extStats.active_period);
   bcmuLog_debug("[%s]:the active duration (%u)", currTimeStr, duration);

   /* vad enable */
   if( epCnxParams->silence )
   {
       /* when vad enabled, the total silence period within one stat
        * can't exceed 100ms, this value is about 10% of total packets
        * received in 1 seconds stats period.
        */
      if ( duration < MIN_AUDIO_ACTIVE_THRESHOLD_VAD_ENABLE )
          return FALSE; /* return false directly to reset the whole stat periods */
      else
          // increase total valid stats count by 1
          pLastStats->uActive_detected++;
   }
   else /* vad disabled */
   {
       if ( duration >= MIN_AUDIO_ACTIVE_THRESHOLD_VAD_DISABLE )
       {
          // increase total valid stats count by 1
          pLastStats->uActive_detected++;
       }
   }

   bcmuLog_debug("[%s]:the uActive_detected (%u)", currTimeStr, pLastStats->uActive_detected);

   return ( pLastStats->uActive_detected > 0 ) ? TRUE : FALSE;
}

/***********************************************************************************
**  FUNCTION:   fillInputData
**
**  PURPOSE:    Fills a float array with the stats info.
**
**  PARAMETERS:
**              pLastStats     - Pointer to the last saved stats and input array
**              currTimeSec    - Current time in seconds
**              epStats        - Pointer to stats
**              uUnderruns     - Underruns count
**              uPeakUnderruns - Peak underruns count
**
**  RETURNS:    Nothing
**
**  NOTES:      Each call will fill 61 entries in the array.
**
***********************************************************************************/
static void fillInputData(LASTSTATSTYPE *pLastStats, long currTimeSec,
                          EPZCNXSTATS *epStats, EPZCNXPARAM *epCnxParams,
                          UINT32 uUnderruns, UINT32 uPeakUnderruns,
                          UINT32 pcmUnderflow, UINT32 pcmOverflow,
                          UINT32 bufUnderruns, UINT32 bufOverruns)
{
   UINT32 idx = pLastStats->uDataCnt * ARRAY_ROW_SIZE;
   float *inputData = pLastStats->inputData;

   bcmuLog_debug("Codec type (%d)", epStats->codecType);

   /* Handle exceptions */
   if (CODEC_NULL != pLastStats->epStats.codecType &&
       pLastStats->epStats.codecType != epStats->codecType)
   {
      /* Codec type has changed */
      bcmuLog_notice("Codec type has changed, reset data collection. new(%d), old(%d)",
                     epStats->codecType, pLastStats->epStats.codecType);

      /* Reset data history and continue processing */
      clearLastStats(pLastStats);
   }

   if (pLastStats->lastTimeSec
       && currTimeSec - pLastStats->lastTimeSec > CONTINUOUS_STATS_RATE + 1)
   {
      /* Time stamp is not continuous */
      bcmuLog_notice("Time stamp is not continuous, reset data collection (%lu)",
                     currTimeSec - pLastStats->lastTimeSec);

      /* Reset data history and continue processing */
      clearLastStats(pLastStats);
   }

   if (!epStats->MOSLQ)
   {
      /* Stats data is not valid */
      bcmuLog_notice("data with Invalid MOSLQ(RTCP XR needed), stop processing at %u",
                    pLastStats->uDataCnt);

      /* Reset data history and stop processing */
      clearLastStats(pLastStats);

      return;
   }

   if (!checkInitTf(epStats->codecType))
   {
      /* Codec initialization failed */
      bcmuLog_error("Codec initialization failed, stop processing(%d)",
                    epStats->codecType);

      /* Reset data history and stop processing */
      clearLastStats(pLastStats);

      return;
   }

   /* no active signal been detected yet */
   if(!checkActive( epStats, epCnxParams, pLastStats ))
   {
       /* this frame of data doesn't contains sufficient active audio signal
        * and no previous audio signal detected (meaning this is part
        * of continues long silence period)
        */
       bcmuLog_notice("[%s]:the active duration is not enough to calculate the inference result, reset data collection Ep(%u), uCnxId(%u)",
                          currTimeStr, pLastStats->uEp, pLastStats->uCnxId);

       /* Clear input buffer and count */
       clearLastStats(pLastStats);

       /* drop the data. wait for next data frame with valid audio
        * signal.
        */
       return;
   }

   /* General stats */
   inputData[idx++] = (float)(epStats->codecType);

   inputData[idx++] = (float)(epStats->txpkts - pLastStats->epStats.txpkts);
   inputData[idx++] = (float)(epStats->txbytes - pLastStats->epStats.txbytes);
   inputData[idx++] = (float)(epStats->rxpkts - pLastStats->epStats.rxpkts);
   inputData[idx++] = (float)(epStats->rxbytes - pLastStats->epStats.rxbytes);
   inputData[idx++] = (float)(epStats->lost - pLastStats->epStats.lost);
   inputData[idx++] = (float)(epStats->discarded - pLastStats->epStats.discarded);
   inputData[idx++] = (float)(epStats->overRuns - pLastStats->epStats.overRuns);
   inputData[idx++] = (float)(epStats->underRuns - pLastStats->epStats.underRuns);
   inputData[idx++] = (float)(epStats->jitter);
   inputData[idx++] = (float)(epStats->interarrMinJitter);

   inputData[idx++] = (float)(epStats->interarrMeanJitter);
   inputData[idx++] = (float)(epStats->interarrMaxJitter);
   inputData[idx++] = (float)(epStats->peakJitter);
   inputData[idx++] = (float)(epStats->jbMin);
   inputData[idx++] = (float)(epStats->jbAvg);
   inputData[idx++] = (float)(epStats->jbMax);
   inputData[idx++] = (float)(epStats->latency);
   inputData[idx++] = (float)(epStats->peakLatency);
   inputData[idx++] = (float)(epStats->MOSLQ);
   inputData[idx++] = (float)(epStats->MOSCQ);

   inputData[idx++] = (float)(uUnderruns - pLastStats->uUnderruns);
   inputData[idx++] = (float)(uPeakUnderruns - pLastStats->uPeakUnderruns);
   inputData[idx++] = (float)(epStats->extStats.egressRtpLossFraction);
   inputData[idx++] = (float)(epStats->extStats.meanAbsoluteJitter);
   inputData[idx++] = (float)(epStats->extStats.maxMeanAbsoluteJitter);
   inputData[idx++] = (float)(epStats->extStats.ajcRepeatCount - pLastStats->epStats.extStats.ajcRepeatCount);
   inputData[idx++] = (float)(epStats->extStats.ajcPhaseJitterCount  - pLastStats->epStats.extStats.ajcPhaseJitterCount);

   /* system impairment parameters */
   inputData[idx++] = (float)(pcmUnderflow - pLastStats->pcmUnderflow);
   inputData[idx++] = (float)(pcmOverflow - pLastStats->pcmOverflow);
   inputData[idx++] = (float)(bufUnderruns - pLastStats->bufUnderruns);
   inputData[idx++] = (float)(bufOverruns - pLastStats->bufOverruns);

   /* epStats->localVoipMetrics */
   inputData[idx++] = (float)(epStats->localVoipMetrics.uLossRate);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uDiscardRate);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uBurstDensity);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uGapDensity);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uRoundTripDelay);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uEndSystemDelay);
   inputData[idx++] = (float)(epStats->localVoipMetrics.sSignalLevel);
   inputData[idx++] = (float)(epStats->localVoipMetrics.sNoiseLevel);
   inputData[idx++] = (float)(epStats->localVoipMetrics.sRERL);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uGMin);

   inputData[idx++] = (float)(epStats->localVoipMetrics.uRFactor);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uExtRFactor);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uMOSLQ);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uMOSCQ);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uPLC);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uJbAdaptive);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uJbRate);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uJbNominal);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uJbMax);
   inputData[idx++] = (float)(epStats->localVoipMetrics.uJbAbsMax);

   /* Cnx Parameters */
   inputData[idx++] = (float)(epCnxParams->mode);
   inputData[idx++] = (float)(epCnxParams->cnxParmList.recv.period[0]);
   inputData[idx++] = (float)(epCnxParams->cnxParmList.send.period[0]);
   inputData[idx++] = (float)(epCnxParams->silence);
   inputData[idx++] = (float)(epCnxParams->comfortNoise);
   inputData[idx++] = (float)(epCnxParams->dataMode);
   inputData[idx++] = (float)(epCnxParams->digitRelayType);
   inputData[idx++] = (float)(epCnxParams->rtcpXRConfig);
   inputData[idx++] = (float)(epCnxParams->rtcpIntMs);

   /* Increment row */
   pLastStats->uDataCnt++;

   bcmuLog_debug("uEp(%u), uCnxId(%u), uDataCnt(%u), idx(%d)", pLastStats->uEp,
                 pLastStats->uCnxId, pLastStats->uDataCnt, idx);
}

/***********************************************************************************
**  FUNCTION:   updateCurrTimeStr
**
**  PURPOSE:    Updates the global time string to be used in all stats print in
**              order to have a consistent time for data collection.
**
**  PARAMETERS:
**              pTm - timeval structure of current time
**
**  RETURNS:    None
**
**  NOTES:      currTimeStr is externally defined.  Note that this process is single
**              threaded so it is ok to use a global variable to store the string.
**
***********************************************************************************/
static void updateCurrTimeStr(struct timeval *pTm)
{
   struct tm *tm_ptr = gmtime(&pTm->tv_sec);
   snprintf(currTimeStr,
            sizeof(currTimeStr) - 1,
            "%02d:%02d:%02d.%03d",
            tm_ptr->tm_hour,
            tm_ptr->tm_min,
            tm_ptr->tm_sec,
            (unsigned int)(pTm->tv_usec/1000)
           );
}

/***********************************************************************************
**  FUNCTION:   runInference
**
**  PURPOSE:    Uses the data collected to run the model inference.
**
**  PARAMETERS:
**              pLastStats - Pointer to the last saved stats and input array
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void runInference(LASTSTATSTYPE *pLastStats)
{
   /* This data mask must match the mask that was applied during the model training.
    * This mask provides a flexible way to modify the input data without adjusting
    * the number of input parameters.
    */
   static UINT8 data_mask[TFLOW_API_INPUT_ARRAY_SIZE] = {
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0,
      1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,0,1,0,0,0,0,0,0,0
   };

   struct timeval tmBefore = (struct timeval){ 0 };
   struct timeval tmAfter = (struct timeval){ 0 };
   int i = 0;

   if (TFLOW_API_INPUT_ARRAY_ROWS == pLastStats->uDataCnt
       && checkInitTf(pLastStats->epStats.codecType))
   {
      /* Input buffer is full */

      /* Mask out invalid data */
      for (i = 0; i < TFLOW_API_INPUT_ARRAY_SIZE; i++)
      {
         pLastStats->inputData[i] = pLastStats->inputData[i] * data_mask[i];
      }

      /* Run inference */
      float pseudoMos = 0.0;
      float delay = 0.0;
      gettimeofday(&tmBefore, NULL);
      int res = tflow_api_run_infer(pLastStats->inputData, TFLOW_API_INPUT_ARRAY_SIZE,
                                    &pseudoMos, &delay);
      gettimeofday(&tmAfter, NULL);
      if (0 == res && pseudoMos < 5)
      {
         bcmuLog_notice("[%s]:inference result: uEp(%u), uCnxId(%u), PseudoMOS(%.2f)",
                        currTimeStr, pLastStats->uEp, pLastStats->uCnxId, pseudoMos);

         setActiveCallStatsPseudoMos(pLastStats->uCnxId, pLastStats->uEp, pseudoMos);
      }
      else
      {
         bcmuLog_error("inference failed: uEp(%u), uCnxId(%u), res(%d), PseudoMOS(%f)",
                       pLastStats->uEp, pLastStats->uCnxId, res, pseudoMos);
      }
      bcmuLog_debug("%d sec %d usec elapsed",
                    tmAfter.tv_sec - tmBefore.tv_sec,
                    tmAfter.tv_usec - tmBefore.tv_usec);

      /* Update input buffer and count */
      shiftUpLastStats(pLastStats);
   }
}

/***********************************************************************************
**  FUNCTION:   handleStats
**
**  PURPOSE:    Process the stats from the voice app.
**
**  PARAMETERS:
**              uEp     - Endpoint index
**              uCnxId  - Connection ID
**              epStats - Pointer to stats
**              epConnParm - Pointer to EPZCNXPARAM
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void handleStats(UINT8 uEp, UINT8 uCnxId, EPZCNXSTATS *epStats, EPZCNXPARAM *epCnxParms)
{
   LASTSTATSTYPE *pLastStats = getLastStats(uEp, uCnxId);
   UINT32 uUnderruns = 0;
   UINT32 uPeakUnderruns = 0;
   UINT32 bufUnderruns=0, bufOverruns=0;
   UINT32 pcmUnderflow=0, pcmOverflow=0;
   struct timeval tm = (struct timeval){ 0 };
   gettimeofday(&tm, NULL);

   if (!checkBp3Status())
   {
      return;
   }
   if (!pLastStats)
   {
      bcmuLog_error("handleStats failed! pLastStats(%p)", pLastStats);
      return;
   }
   if (epStats->bFinal)
   {
      /* Do not use the final stats since it is a summary of the intermediate
       * stats and does not come at the predefined rate. */
      memset((void *)pLastStats, 0, sizeof(LASTSTATSTYPE));
      /* Since we have received the final stats event, delete the active call stats object */
      deleteActiveCallStatsInstance(uEp, uCnxId);
      return;
   }

   if (BCMULOG_LEVEL_NOTICE <= bcmuLog_getLevel())
   {
      /* Update the time string */
      updateCurrTimeStr(&tm);
   }

   /* Get DSP underrun stats */
#ifdef DMP_VOICE_SERVICE_2
   /* TR104v2 */
   DAL_VOICE_PARMS parms = { 0 }; /* Used for dal functions */
   int vpInst = 0;
   char tempObj[MAX_STR] = { 0 };

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;

   if (CMSRET_SUCCESS == dalVoice_GetDspHalUnderruns(&parms, tempObj, sizeof(tempObj)))
   {
      uUnderruns = atoi(tempObj);
   }

   memset(tempObj, 0, sizeof(tempObj));
   if (CMSRET_SUCCESS == dalVoice_GetPeakDspHalUnderruns(&parms, tempObj, sizeof(tempObj)))
   {
      uPeakUnderruns = atoi(tempObj);
   }

   if (CMSRET_SUCCESS == dalVoice_GetDspHalPcmUnderflow(&parms, tempObj, sizeof(tempObj)))
   {
      pcmUnderflow = atoi(tempObj);
   }

   memset(tempObj, 0, sizeof(tempObj));
   if (CMSRET_SUCCESS == dalVoice_GetDspHalPcmOverflow(&parms, tempObj, sizeof(tempObj)))
   {
      pcmOverflow = atoi(tempObj);
   }

   if (CMSRET_SUCCESS == dalVoice_GetDspHalBufUnderruns(&parms, tempObj, sizeof(tempObj)))
   {
      bufUnderruns = atoi(tempObj);
   }

   memset(tempObj, 0, sizeof(tempObj));
   if (CMSRET_SUCCESS == dalVoice_GetDspHalBufOverruns(&parms, tempObj, sizeof(tempObj)))
   {
      bufOverruns = atoi(tempObj);
   }

#endif /* DMP_VOICE_SERVICE_2 */

   /* Print out the data we want to use for the data model */
   printStats(uEp, uCnxId, epStats, uUnderruns, uPeakUnderruns, pcmUnderflow, pcmOverflow, bufUnderruns, bufOverruns, pLastStats);

   /* Print out the data we want to use for the data model */
   printCnxParms(uEp, uCnxId, epCnxParms );

   /* Convert data to float array */
   fillInputData(pLastStats, tm.tv_sec, epStats, epCnxParms, uUnderruns, uPeakUnderruns, pcmUnderflow, pcmOverflow, bufUnderruns, bufOverruns);

   /* Use data to run inference */
   runInference(pLastStats);

   /* Save/Clear current saved stats */
   memcpy((void *)&pLastStats->epStats, (void *)epStats, sizeof(pLastStats->epStats));
   pLastStats->uUnderruns = uUnderruns;
   pLastStats->uPeakUnderruns = uPeakUnderruns;
   pLastStats->bufUnderruns=bufUnderruns;
   pLastStats->bufOverruns=bufOverruns;
   pLastStats->pcmUnderflow=pcmUnderflow;
   pLastStats->pcmOverflow=pcmOverflow;
   pLastStats->lastTimeSec = tm.tv_sec;
}

/***********************************************************************************
**  FUNCTION:   processCmsMsg
**
**  PURPOSE:    Process the CMS message from the voice app.
**
**  PARAMETERS:
**              msgHdr - Pointer to CMS message
**
**  RETURNS:    CMSRET_SUCCESS if successful, otherwise failure
**
**  NOTES:      None
**
***********************************************************************************/
static CmsRet processCmsMsg(CmsMsgHeader *msgHdr)
{
   if (CMS_MSG_VOICE_SQM_STATS == msgHdr->type
       && msgHdr->dataLength == (sizeof(EPZCNXSTATS) + sizeof(EPZCNXPARAM)))
   {
      UINT8 *pBuf = &((UINT8 *)msgHdr)[sizeof(CmsMsgHeader)];
      UINT8 *pData = (UINT8 *)&msgHdr->wordData;

      // Handle stats message
      handleStats(pData[1], pData[2], (EPZCNXSTATS *)pBuf, (EPZCNXPARAM *)(pBuf + sizeof( EPZCNXSTATS)));
   }
   else if (CMS_MSG_SET_LOG_LEVEL_EX == msgHdr->type)
   {
      /* Set log level */
      bcmuLog_setLevel(msgHdr->wordData);

      /* Send reply */
      msgHdr->dst = msgHdr->src;
      msgHdr->src = EID_VOICE_SQM;
      msgHdr->flags_request = 0;
      msgHdr->flags_response = 1;
      msgHdr->dataLength = 0;
      msgHdr->wordData = CMSRET_SUCCESS;
      cmsMsg_send(msgHandle, msgHdr);
   }
   else if (CMS_MSG_SET_LOG_DESTINATION_MASK_EX == msgHdr->type)
   {
      /* Set destination mask */
      bcmuLog_setDestMask(msgHdr->wordData);

      /* Send reply */
      msgHdr->dst = msgHdr->src;
      msgHdr->src = EID_VOICE_SQM;
      msgHdr->flags_request = 0;
      msgHdr->flags_response = 1;
      msgHdr->dataLength = 0;
      msgHdr->wordData = CMSRET_SUCCESS;
      cmsMsg_send(msgHandle, msgHdr);
   }
   else if (CMS_MSG_TERMINATE == msgHdr->type)
   {
      /* Cleanup MDM */
      cmsMdm_cleanup();

      /* Stop event loop */
      return CMSRET_OP_INTR;
   }

   return CMSRET_SUCCESS;
}

/***********************************************************************************
**  FUNCTION:   usage
**
**  PURPOSE:    Print usage to console
**
**  PARAMETERS: None
**
**  RETURNS:    None
**
**  NOTES:      None
**
***********************************************************************************/
static void usage()
{
   printf("usage: voice_sqm [-v num] [-n]\n");
   return;
}

/***********************************************************************************
**  FUNCTION:   main
**
**  PURPOSE:    Application entry point
**
**  PARAMETERS:
**              argc - Number of arguments
**              argv - Pointer to arguments
**
**  RETURNS:    0 if successful, otherwise failure
**
**  NOTES:      None
**
***********************************************************************************/
int main(int argc, char **argv)
{
   SINT32 r=0, c=0, verbosity=0;
   UBOOL8 useConfiguredLogLevel = TRUE;
   BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;
   UINT32 ulogDestMask = BCMULOG_DEFAULT_DESTMASK;
   SINT32 shmId = UNINITIALIZED_SHM_ID;
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 bBdkMode = FALSE;

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:m:n")) != -1)
   {
      switch(c)
      {
      case 'v':
         verbosity = atoi(optarg);
         if (verbosity == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (verbosity == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         useConfiguredLogLevel = FALSE;
         break;

      case 'm':
         shmId = atoi(optarg);
         break;

      case 'n':
         bBdkMode = TRUE;
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   // Initialize loglevel
   bcmuLog_setLevel(logLevel);
   bcmuLog_setDestMask(ulogDestMask);

   /* Initialize Messaging */
   if (bBdkMode)
   {
      if ((ret = cmsMsg_initOnBus(EID_VOICE_SQM, 0, VOICE_MSG_BUS, &msgHandle))
            != CMSRET_SUCCESS)
      {
         bcmuLog_error("cmsMsg_initOnBus failed, ret=%d", ret);
         return ret;
      }
   }
   else
   {
      if ((ret = cmsMsg_init(EID_VOICE_SQM, &msgHandle)) != CMSRET_SUCCESS)
      {
         bcmuLog_error("cmsMsg_init failed, ret=%d", ret);
         return ret;
      }
   }

   /* Initialize Mdm layer */
   if (bBdkMode)
   {
      MdmInitConfig mdmConfig;

      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_VOICE;
      mdmConfig.lockKeyOffset = VOICE_KEY_OFFSET;
      mdmConfig.eid = EID_VOICE_SQM;
      mdmConfig.accessBit = NDA_ACCESS_BDK_MD;

      if ((ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId))
            != CMSRET_SUCCESS)
      {
         bcmuLog_error("cmsMdm_initWithConfig failed, ret=%d", ret);
         cmsMsg_cleanup(&msgHandle);
         return ret;
      }
   }
   else
   {
      if ((ret = cmsMdm_init(EID_VOICE_SQM, msgHandle, &shmId)) != CMSRET_SUCCESS)
      {
         bcmuLog_error("cmsMdm_init failed, ret=%d", ret);
         cmsMsg_cleanup(&msgHandle);
         return ret;
      }
   }

   /* Set log level from MDM */
   if (useConfiguredLogLevel)
   {
      VoiceSqmCfgObject *obj = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

      if ((ret = cmsObj_get(MDMOID_VOICE_SQM_CFG, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
      {
         bcmuLog_error("get of MDMOID_VOICE_SQM_CFG object failed, ret=%d", ret);
      }
      else
      {
         /* Assume BcmuLogLevel and CmsLogLevel are equivalent */
         bcmuLog_setLevel((BcmuLogLevel)cmsUtl_logLevelStringToEnum(obj->loggingLevel));
         bcmuLog_setDestMask(obj->loggingDestinationMask);

         cmsObj_free((void **) &obj);
      }
   }

   // Start message handling loop
   while (CMSRET_SUCCESS == ret)
   {
      CmsMsgHeader *msgHdr = NULL;

      /* receive msg with 1 second timeout */
      ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHdr, 1000);
      if (ret == CMSRET_SUCCESS)
      {
         ret = processCmsMsg(msgHdr);

         /* Free message */
         cmsMem_free(msgHdr);
      }
      else
      {
         /* Handle timeout */

         /* Continue with message loop */
         ret = CMSRET_SUCCESS;
      }
   }

   // Deinitialize library
   tflow_api_deinit();
   bstmInited = 0;

   bcmuLog_notice("Exit");

   return r;
}
