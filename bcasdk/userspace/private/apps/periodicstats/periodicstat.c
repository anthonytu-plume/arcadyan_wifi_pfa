/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2013:proprietary:standard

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
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#include "cms.h"
#include "cms_core.h"
#include "cms_qdm.h"
#include "cms_msg.h"
#include "cms_tmr.h"
#include "cms_tms.h"

#include "periodicstat.h"
#include "sampleset.h"
#include "parameter.h"


//#define PERIODICSTATS_DEBUG 1
#ifdef PERIODICSTATS_DEBUG
static void dumpResults(void);
#endif
pthread_mutex_t glbMutex;

void *msgHandle=NULL;
void *tmrHandle=NULL;

static SampleSetInfo *sampleList = NULL;

static SampleSetInfo * findSampleSet(SampleSetInfo *smpInfo)
{
   SampleSetInfo *info;
   for ( info = sampleList ; info != NULL ; info = info->next )
   {
      if ( info->id == smpInfo->id )
         return info;
   }
   return NULL;
}

static SampleParameterInfo * findParameterInSampleSet(SampleSetInfo *smpset, SampleParameterInfo *paramInfo)
{
   SampleParameterInfo *param = NULL;
   for ( param = smpset->parameters ; param != NULL ; param = param->next )
   {
      if ( param->id == paramInfo->id )
         return param;
   }
   return NULL;
}

static void fetchParameter(SampleParameterInfo *param, SampleSetInfo *smpset __attribute((unused)))
{
   CmsRet result;
   MdmPathDescriptor path;
   int valueCount;
   time_t currTime;
#ifdef SUPPORT_PERIODICSTATSADV
   int fail = FALSE;
#endif
  
   if ( param == NULL )
      return;

   valueCount = param->valueCount;
   param->valueCount ++;
   cmsLog_debug("fetch %s", param->name);
   currTime = time(NULL);
   result = cmsMdm_fullPathToPathDescriptor(param->name, &path);
   if ( result == CMSRET_SUCCESS )
   {
      PhlGetParamValue_t *pParamValue = NULL;
      if (path.paramName[0] != 0)
      {
         result = cmsPhl_getParamValue(&path, &pParamValue);
         if ( result != CMSRET_SUCCESS)
         {
            cmsLog_notice("get value of parameter (%s) failed!", param->name);
         }
         else
         {
            cmsLog_debug("get parameter value : %s(type:%s)",pParamValue->pValue, pParamValue->pParamType);
#ifdef SUPPORT_PERIODICSTATSADV
            if (cmsUtl_strcmp(pParamValue->pParamType,"unsignedInt") == 0)
            {
               SINT32 currValue = atol(pParamValue->pValue);
               if ( param->sampleMode == SAMPLEMODE_CURRENT )
               {
                  param->values[valueCount] = strdup(pParamValue->pValue);
                  if ((param->lowThreshold != param->highThreshold) && (currValue < param->lowThreshold || currValue > param->highThreshold))
                     fail = TRUE;
               }
               else if (param->sampleMode == SAMPLEMODE_CHANGE)
               {
                  char strValue[BUFLEN_16];
                  long diffValue = currValue - param->previousValue;
                  sprintf(strValue, "%ld", diffValue);
                  param->values[valueCount] = strdup(strValue);
                  param->previousValue = currValue; 
                  if ((param->lowThreshold != param->highThreshold) && (diffValue < param->lowThreshold || diffValue > param->highThreshold))
                     fail = TRUE;
               }
               else
                  cmsLog_error("Unknow Sample Mode detected!");
            }
            else
            {
               param->values[valueCount] = strdup(pParamValue->pValue);
            }
#else
            param->values[valueCount] = strdup(pParamValue->pValue);
#endif
            // TBD -- SuspectData have to remember the value's status of each parameter.
            param->suspectData[valueCount] = 0;
            param->sampleSeconds[valueCount] = (UINT32)(currTime - param->previousTime);
            cmsPhl_freeGetParamValueBuf(pParamValue, 1);
         }
      }
   }
   else
   {
      cmsLog_notice("Could not find parameter (%s)", param->name);
   }
   param->previousTime = currTime;


#ifdef SUPPORT_PERIODICSTATSADV 
   if (fail == TRUE)
      param->failure ++;
#endif /* SUPPORT_PERIODICSTATSADV */
   return;
}

static void sampleSetHandler(void *ctx)
{
   SampleSetInfo *smpset = (SampleSetInfo *)ctx;
   SampleParameterInfo *param;
   time_t currTime;

   pthread_mutex_lock(&glbMutex);
   if (smpset->sampleCount >= smpset->reportSamples)
   {
      // clear statistics.
      smpset->sampleCount = 0;
      memset(smpset->sampleSeconds, 0, sizeof(UINT32)*(smpset->reportSamples));
      memset(smpset->endTime, 0, BUFLEN_64);
      for ( param = smpset->parameters ; param != NULL ; param = param->next )
      {
         resetParameter(param, smpset);
      }
      cmsTms_getXSIDateTime(smpset->previousTime, smpset->startTime, BUFLEN_64);
   }
   
   /* restart a timer in sampleInterval without any delay */
   cmsTmr_set(tmrHandle, sampleSetHandler, smpset, smpset->sampleInterval*MSECS_IN_SEC, "");

   /* Fetch parameters listed in thie sample set */
   for ( param = smpset->parameters ; param != NULL ; param = param->next )
   {
      /* Coverity reported this defect: Call to fetchParameter might sleep while holding lock glbMutex.
       * Since the fetchParameter() will eventually call down to cmsPhl_getParamValueFlags(),
       * it's possible to do a short sleep while invoking writeLockedInfo. However we will very rarely
       * go down this path, and if we do, we only hold the lock for 100ms, which is not too long.
       * So it should be ok to ignore this defect.
       * */
      /* coverity[sleep] */
      fetchParameter(param, smpset);
   }

   currTime = time(NULL);
   cmsTms_getXSIDateTime(0, smpset->endTime, BUFLEN_64);
   smpset->sampleSeconds[smpset->sampleCount++] = (UINT32) (currTime - smpset->previousTime);
   sampleOutput(smpset);

#ifdef PERIODICSTATS_DEBUG
   dumpResults();
#endif

   smpset->previousTime = currTime;

   /** SampleSet stored in CPE is reach the ReportSamples
    *  send a message to inform ACS server.
    *  fetchSamples should always less or equal to reportSamples
    */  
#ifdef SUPPORT_PERIODICSTATSADV 
   if ( smpset->fetchSamples != 0 && smpset->sampleCount >= smpset->fetchSamples )
   {
      CmsMsgHeader *msg = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
      if (msg != NULL)
      {
         msg->src = EID_PERIODICSTAT;
         msg->dst = EID_SSK;
         msg->type = CMS_MSG_PERIODICSTAT_STATUS_CHANGE;
         msg->wordData = smpset->id;

         cmsMsg_send(msgHandle, msg);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
      }
      else
      {
         cmsLog_error("message allocation failed");
      }
   }
#else
   if (smpset->sampleCount >= smpset->reportSamples)
   {
      CmsMsgHeader *msg = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
      if (msg != NULL)
      {
         msg->src = EID_PERIODICSTAT;
         msg->dst = EID_SSK;
         msg->type = CMS_MSG_PERIODICSTAT_STATUS_CHANGE;
         msg->wordData = smpset->id;

         cmsMsg_send(msgHandle, msg);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
      }
      else
      {
         cmsLog_error("message allocation failed");
      }
   }
#endif /* SUPPORT_PERIODICSTATSADV */

   pthread_mutex_unlock(&glbMutex);
} 

static void periodicstatCleanup(void)
{
   pthread_mutex_lock(&glbMutex);
   while ( sampleList != NULL )
   {
      SampleSetInfo *temp = sampleList;
      sampleList = temp->next;
      destroySampleSet(temp);
   }
   pthread_mutex_unlock(&glbMutex);
}

#ifdef PERIODICSTATS_DEBUG
static void dumpResults(void)
{
   SampleSetInfo *tempSampleSet;
   SampleParameterInfo *tempParam;
   for ( tempSampleSet = sampleList ; tempSampleSet != NULL ; tempSampleSet = tempSampleSet->next )
   {
      printf("[SampleSet %p] (%d)(%d)------------\n", tempSampleSet, tempSampleSet->reportSamples, tempSampleSet->sampleCount);
      for ( tempParam = tempSampleSet->parameters ; tempParam != NULL ; tempParam = tempParam->next )
         printf("\t[Param %p]%d[v:%p][s:%p][d:%p]\n", tempParam, tempParam->valueCount,
               tempParam->values, tempParam->sampleSeconds, tempParam->suspectData);
   }
}
#endif

static void *cmsMsgHandler(void* arg __attribute((unused)))
{
   CmsRet ret;
   CmsMsgHeader *msg=NULL;
   SINT32 commFd;
   SINT32 n, maxFd;
   fd_set readFdsMaster, readFds;
   struct timeval tv;

   FD_ZERO(&readFdsMaster);
   cmsMsg_getEventHandle(msgHandle, &commFd);
   FD_SET(commFd, &readFdsMaster);
   maxFd = commFd;

   while(1)
   {
      readFds = readFdsMaster;
      int forceFetchNow = FALSE;
      SampleSetInfo *fetchSampleSet = NULL;

      tv.tv_sec = PERIODIC_STATS_CHECK_INTERVAL;
      tv.tv_usec = 0;

      n = select(maxFd+1, &readFds, NULL, NULL, &tv);

      if ( n < 0 )
      {
         cmsLog_error("error on select, errno=%d", errno);
         usleep(100);
         continue;
      }

      if (FD_ISSET(commFd, &readFds))
      {
         if ((ret = cmsMsg_receive(msgHandle, &msg)) != CMSRET_SUCCESS)
         {
            if (ret == CMSRET_DISCONNECTED)
            {
               if (cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
               {
                  /* smd is shutting down, I should quietly exit too */
                  break;
               }
               else
               {
                  cmsLog_error("detected exit of smd, periodicstats will also exit!");
                  break;
               }
            }
            else
            {
               /* try to keep running after a 100ms pause */
               cmsLog_error("error during cmsMsg_receive, ret=%d", ret);
               usleep(100);
               continue;
            }
         }
         cmsLog_debug("receive cms message type 0x%x from 0x%" PRIx64 " (flags=0x%x)", msg->type, msg->src, msg->flags.all);
         pthread_mutex_lock(&glbMutex);

         switch(msg->type)
         {
         case CMS_MSG_PERIODICSTAT_START_SAMPLESET:
            {
               SampleSetInfo *smpsetInfo = NULL;
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);

               if ( msg->dataLength < sizeof(SampleSetInfo) )
               {
                  cmsLog_error("Invalid dataLength %u for START_SAMPLESET", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               if ( smpset->reportSamples == 0 || smpset->reportSamples > (UINT32_MAX / sizeof(UINT32)) )
               {
                  cmsLog_error("Invalid reportSamples %u for START_SAMPLESET", smpset->reportSamples);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               smpsetInfo = findSampleSet(smpset);

               if ( smpsetInfo != NULL )
               {
                  cmsTmr_cancel(tmrHandle, sampleSetHandler, smpsetInfo);
                  updateSampleSet(smpsetInfo, smpset);
                  cmsLog_debug("restart smpset(%d):interval:%u, reportSamples:%u\n", smpsetInfo->id, smpsetInfo->sampleInterval, smpsetInfo->reportSamples);
               }
               else 
               {
                  smpsetInfo = (SampleSetInfo *)malloc(sizeof(SampleSetInfo));
                  if ( smpsetInfo == NULL )
                  {
                     cmsLog_error("Unable to create a new Sample Set!");
                     ret = CMSRET_RESOURCE_EXCEEDED;
                     break;
                  }
                  memcpy(smpsetInfo, smpset, sizeof(SampleSetInfo));
                  cmsLog_debug("new smpset(%d):interval:%u, reportSamples:%u\n", smpsetInfo->id, smpsetInfo->sampleInterval, smpsetInfo->reportSamples);
                  smpsetInfo->sampleSeconds = (UINT32 *)malloc(sizeof(UINT32)*smpset->reportSamples);
                  if ( smpsetInfo->sampleSeconds == NULL )
                  {
                     cmsLog_error("Unable to allocate sampleSeconds for Sample Set!");
                     free(smpsetInfo);
                     ret = CMSRET_RESOURCE_EXCEEDED;
                     break;
                  }
                  smpsetInfo->parameters = NULL;
                  /* Insert samplsetinfo into the sampleList */
                  smpsetInfo->next = sampleList;
                  sampleList = smpsetInfo;
               }

               cmsTms_getXSIDateTime(0, smpsetInfo->startTime, BUFLEN_64);
               smpsetInfo->previousTime = time(NULL);
               ret = cmsTmr_set(tmrHandle, sampleSetHandler, smpsetInfo, smpsetInfo->sampleInterval*MSECS_IN_SEC, "");
            }
            break;

         case CMS_MSG_PERIODICSTAT_STOP_SAMPLESET:
            {
               SampleSetInfo *smpsetInfo = NULL;
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);

               if ( msg->dataLength < sizeof(SampleSetInfo) )
               {
                  cmsLog_error("Invalid dataLength %u for STOP_SAMPLESET", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               smpsetInfo = findSampleSet(smpset);
               if ( smpsetInfo != NULL )
               {
                  SampleSetInfo *temp;
                  cmsTmr_cancel(tmrHandle, sampleSetHandler, smpsetInfo);
                  /* Delete samplesetinfo from the sampleList */
                  if ( smpsetInfo == sampleList )
                     sampleList = smpsetInfo->next;
                  for ( temp = sampleList ; temp != NULL ; temp = temp->next)
                     if ( temp->next == smpsetInfo )
                        temp->next = smpsetInfo->next;
                  destroySampleSet(smpsetInfo);
               }
            }
            break;

         case CMS_MSG_PERIODICSTAT_UPDATE_SAMPLESET:
            {
               SampleSetInfo *smpsetInfo = NULL;
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);

               if ( msg->dataLength < sizeof(SampleSetInfo) )
               {
                  cmsLog_error("Invalid dataLength %u for UPDATE_SAMPLESET", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               if ( smpset->reportSamples == 0 || smpset->reportSamples > (UINT32_MAX / sizeof(UINT32)) )
               {
                  cmsLog_error("Invalid reportSamples %u for UPDATE_SAMPLESET", smpset->reportSamples);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               smpsetInfo = findSampleSet(smpset);
               if ( smpsetInfo == NULL )
               {
                  cmsLog_error("Update SampleSet fail. SampleSet Info does not exist");
                  ret = CMSRET_INVALID_ARGUMENTS;
               }
               else
               {
                  cmsTmr_cancel(tmrHandle, sampleSetHandler, smpsetInfo);
                  updateSampleSet(smpsetInfo, smpset);
                  cmsLog_debug("restart smpset(%s):interval:%u, reportSamples:%u\n", smpsetInfo->name, smpsetInfo->sampleInterval, smpsetInfo->reportSamples);
                  ret = cmsTmr_set(tmrHandle, sampleSetHandler, smpsetInfo, smpsetInfo->sampleInterval*MSECS_IN_SEC, "");
               }
            }

#ifdef SUPPORT_PERIODICSTATSADV 
         case CMS_MSG_PERIODICSTAT_PAUSE_SAMPLESET:
            break;

         case CMS_MSG_PERIODICSTAT_FORCE_SAMPLE:
            /** Find the SampleSetInfo and reply message to release lock in RCL layer.
             * and then execute fetch sample function to avoid dead lock.*/
            {
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);

               if ( msg->dataLength < sizeof(SampleSetInfo) )
               {
                  cmsLog_error("Invalid dataLength %u for FORCE_SAMPLE", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               fetchSampleSet = findSampleSet(smpset);
               if ( fetchSampleSet != NULL ) 
               {
                  forceFetchNow = TRUE;
                  ret = CMSRET_SUCCESS;
               }
               else
                  ret = CMSRET_INVALID_PARAM_VALUE;
            }
            break;

#endif /* SUPPORT_PERIODICSTATSADV */

         case CMS_MSG_PERIODICSTAT_ADD_PARAMETER:
            {
               SampleSetInfo *smpsetInfo = NULL;
               SampleParameterInfo *parameterInfo = NULL;
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);
               SampleParameterInfo *param = (SampleParameterInfo *)(smpset + 1);

               if ( msg->dataLength < (sizeof(SampleSetInfo) + sizeof(SampleParameterInfo)) )
               {
                  cmsLog_error("Invalid dataLength %u for ADD_PARAMETER", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               smpsetInfo = findSampleSet(smpset);
               if ( smpsetInfo == NULL )
               {
                  cmsLog_error("Could not find related Sample Set");
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }
               parameterInfo = (SampleParameterInfo *)malloc(sizeof(SampleParameterInfo));
               if ( parameterInfo != NULL )
               {
                  memcpy(parameterInfo, param, sizeof(SampleParameterInfo));
                  insertParameterIntoSampleSet(smpsetInfo, parameterInfo);
               }
               else
               {
                  cmsLog_error("Unable to insert a parameter into SampleSet.");
                  ret = CMSRET_RESOURCE_EXCEEDED;
               }
            }
            break;

         case CMS_MSG_PERIODICSTAT_DELETE_PARAMETER:
            {
               SampleSetInfo *smpsetInfo = NULL;
               SampleParameterInfo *parameterInfo = NULL;
               SampleSetInfo *smpset = (SampleSetInfo *)(msg + 1);
               SampleParameterInfo *param = (SampleParameterInfo *)(smpset + 1);

               if ( msg->dataLength < (sizeof(SampleSetInfo) + sizeof(SampleParameterInfo)) )
               {
                  cmsLog_error("Invalid dataLength %u for DELETE_PARAMETER", msg->dataLength);
                  ret = CMSRET_INVALID_ARGUMENTS;
                  break;
               }

               smpsetInfo = findSampleSet(smpset);

               if ( smpsetInfo == NULL )
                  break;

               parameterInfo = findParameterInSampleSet(smpsetInfo, param);
               if ( parameterInfo != NULL )
                  deleteParameterFromSampleSet(smpsetInfo, parameterInfo);
            }
            break;

         default:
            cmsLog_error("cannot handle msg type 0x%x from 0x%" PRIx64 " (flags=0x%x)",
                         msg->type, msg->src, msg->flags.all);
            break;
         }

         pthread_mutex_unlock(&glbMutex);
         cmsMsg_sendReply(msgHandle, msg, ret);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
         cmsLog_debug("msg processing done");
      }  /* end of if (FD_ISSET(commFd, &readFds)) */

      if (forceFetchNow)
      {
         /* Cancel timer under glbMutex protection */
         pthread_mutex_lock(&glbMutex);
         cmsTmr_cancel(tmrHandle, sampleSetHandler, fetchSampleSet);
         pthread_mutex_unlock(&glbMutex);

         /* Note on removing cmsLck_acquireLockWithTimeout() here:
          * 1. Elimination of AB-BA deadlock: The original code acquired cmsLck first
          *    and then called sampleSetHandler (which acquires glbMutex). This caused
          *    a lock inversion with the regular timer sampling path, which holds glbMutex
          *    and subsequently acquires the MDM lock during cmsPhl_getParamValue().
          * 2. Why cmsLck is safely removable: Explicitly acquiring cmsLck here was
          *    completely redundant. sampleSetHandler() only fetches parameter values via
          *    cmsPhl_getParamValue(), which internally and automatically acquires and
          *    releases the appropriate MDM zone lock (lck_autoLockZones/autoUnlock).
          *    Removing cmsLck here breaks the deadlock without sacrificing data safety.
          *
          * sampleSetHandler manages its own glbMutex locking internally.
          */
         sampleSetHandler((void*)fetchSampleSet);
         forceFetchNow = FALSE;
         fetchSampleSet = NULL;
      }

   }

   pthread_exit(0);
}

static int periodicstatLoop(void)
{
   CmsRet ret=CMSRET_SUCCESS;
   UINT32 nextTimeout=0;
   while(1)
   {
      cmsLog_debug("execute events...");
      pthread_mutex_lock(&glbMutex);
      /* Coverity CID 133687: This is the exact same defect as already clarified
       * and suppressed in sampleSetHandler() (lines 219-225).
       * When cmsTmr_executeExpiredEvents() runs, it synchronously executes the
       * timer callback sampleSetHandler(), which calls fetchParameter(). The potential
       * sleep reported here originates entirely from fetchParameter() (writeLockedInfo
       * briefly sleeping ~100ms), which was already analyzed and accepted above.
       * Coverity propagates the defect up the call graph to this outer caller,
       * so we apply the same suppression here.
       */
      /* coverity[sleep] */
      cmsTmr_executeExpiredEvents(tmrHandle);
      ret = cmsTmr_getTimeToNextEvent(tmrHandle, &nextTimeout);
      pthread_mutex_unlock(&glbMutex);
      cmsLog_debug("exe events done!");

      if (ret != CMSRET_SUCCESS)
         sleep(PERIODIC_STATS_CHECK_INTERVAL);
      else
         usleep(nextTimeout * USECS_IN_MSEC);
   }
   return 0;
}

int main(int argc __attribute((unused)), char *argv[] __attribute((unused)))
{
   pthread_t msgThread;
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   int ret;

   cmsLog_init(EID_PERIODICSTAT);
   cmsLog_setHeaderMask(DEFAULT_LOG_HEADER_MASK|CMSLOG_HDRMASK_THREAD_ID);

   cmsLog_notice("initializing timers");
   /* Coverity CID 133686: Data race condition on tmrHandle.
    * Lock protection with glbMutex is completely unnecessary here:
    * 1. This is the process startup initialization in main(), which runs in a
    *    strictly single-threaded context. The secondary thread (msgThread) is
    *    not created until much later via pthread_create().
    * 2. glbMutex itself has not even been initialized yet at this point
    *    (pthread_mutex_init is called right before thread creation).
    * Therefore, no concurrent access or data race is possible on tmrHandle.
    */
   /* coverity[missing_lock] */
   if ((ret = cmsTmr_init(&tmrHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsTmr_init failed, ret=%d", ret);
      return -1;
   }

   // XXX probably better if each thread uses their own msgHandle.
   cmsLog_notice("calling cmsMsg_init");
   if ((ret = cmsMsg_initWithFlags(EID_PERIODICSTAT, 0, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMsg_init failed, ret=%d", ret);
      return 0;
   }

   // Get the shmId from smd, and attach to existing shmId
   cmsLog_notice("getting shmId from smd...");
   {
      UINT32 timeoutMs=5000;
      CmsRet r2;
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_PERIODICSTAT;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      r2 = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, timeoutMs);
      if (r2 == CMSRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId from smd (r2=%d)!", r2);
         exit(-1);
      }
      else
      {
         shmId = (SINT32) r2;
         cmsLog_debug("got smdId=%d", shmId);
      }
   }

   cmsLog_notice("calling cmsMdm_init (shmId=%d)", shmId);
   if ((ret = cmsMdm_initWithAcc(EID_PERIODICSTAT, 0, msgHandle, &shmId)) != CMSRET_SUCCESS)
   {
      cmsMsg_cleanup(&msgHandle);
      cmsLog_error("cmsMdm_init error ret=%d", ret);
      return 0;
   }

   // Create a folder to hold statistics
   mkdir(PERIODIC_STATS_DIRECTORY, S_IRWXU | S_IRWXG | S_IRWXO);
   cmsLog_notice("periodic statistic start ......\n");

   /* Initialize glbMutex as a recursive mutex (PTHREAD_MUTEX_RECURSIVE):
    * The main thread (periodicstatLoop) acquires glbMutex to protect the non-thread-safe
    * tmrHandle before calling cmsTmr_executeExpiredEvents().
    * When a timer expires, cmsTmr_executeExpiredEvents() synchronously invokes
    * sampleSetHandler(), which also acquires glbMutex to protect sampleList and its
    * parameter chains.
    * Using a recursive mutex allows safe re-entrancy on the same thread, preventing
    * self-deadlock.
    */
   pthread_mutexattr_t mutexAttr;
   if ((ret = pthread_mutexattr_init(&mutexAttr)) != 0)
   {
      cmsLog_error("ERROR! Failed to init mutexattr, ret=%d", ret);
      ret = -1;
      goto mdm_exit;
   }

   if ((ret = pthread_mutexattr_settype(&mutexAttr, PTHREAD_MUTEX_RECURSIVE)) != 0 ||
       (ret = pthread_mutex_init(&glbMutex, &mutexAttr)) != 0)
   {
      cmsLog_error("ERROR! Failed to init recursive mutex, ret=%d", ret);
      pthread_mutexattr_destroy(&mutexAttr);
      ret = -1;
      goto mdm_exit;
   }
   pthread_mutexattr_destroy(&mutexAttr);
   ret = pthread_create(&msgThread, NULL, cmsMsgHandler, NULL);
   if (ret)
   {
      cmsLog_error("ERROR! create thread failed, ret=%d", ret);
      goto p_exit;
   }

   ret = periodicstatLoop();

   periodicstatCleanup();

p_exit:
   pthread_mutex_destroy(&glbMutex);
mdm_exit:
   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   /* Coverity CID 133686: Data race condition on tmrHandle.
    * Lock protection with glbMutex is not needed here:
    * 1. If initialization failed, msgThread was never created, so the process
    *    is strictly single-threaded and no race condition is possible.
    * 2. In normal execution, periodicstatLoop() is an infinite loop (while(1))
    *    that never returns; this teardown path is unreachable while msgThread
    *    is active.
    * Therefore, msgThread can never concurrently access or modify tmrHandle here.
    */
   /* coverity[missing_lock] */
   cmsTmr_cleanup(&tmrHandle);
   cmsLog_cleanup();
   return ret;
}
