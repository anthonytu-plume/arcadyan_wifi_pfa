/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "bas_tr143.h"

extern int downloadStart;
extern int uploadStart;
extern int udpEchoStart;

typedef struct tr143History
{
   int enable;
   char state[64];
   char startTime[64];
   char endTime[64];
   unsigned long long testBytes;
   unsigned long long totalBytesReceived;
   unsigned long long totalBytesSent;
} tr143History_t;

typedef struct tr143UdpechoHistory
{
   int enable;
   char state[64];
   unsigned int successCnt;
   unsigned int failCnt;
   unsigned int minimumTime;
   unsigned int maximumTime;
   unsigned int averageTime;
   int userStop;
} tr143UdpechoHistory_t;

static tr143History_t downloadHistory;
static tr143History_t uploadHistory;
static tr143UdpechoHistory_t udpechoHistory;


static void updateHistoryFile(const char *filename, tr143_service_t type)
{
   FILE *fp = NULL;
   char line[512]={0};

   if (type == TR143_SERVICE_DOWNLOAD)
   {
      snprintf(line, sizeof(line), "%s %s %s %llu %llu %llu",
            downloadHistory.state, downloadHistory.startTime,
            downloadHistory.endTime, downloadHistory.testBytes,
            downloadHistory.totalBytesReceived, downloadHistory.totalBytesSent);
   }
   else if (type == TR143_SERVICE_UPLOAD)
   {
      snprintf(line, sizeof(line), "%s %s %s %llu %llu %llu",
               uploadHistory.state, uploadHistory.startTime,
               uploadHistory.endTime, uploadHistory.testBytes,
               uploadHistory.totalBytesReceived, uploadHistory.totalBytesSent);
   }
   else //type == TR143_SERVICE_UDPECHO
   {
      snprintf(line, sizeof(line), "%s %u %u %u %u %u",
               udpechoHistory.state, udpechoHistory.successCnt,
               udpechoHistory.failCnt, udpechoHistory.minimumTime,
               udpechoHistory.maximumTime, udpechoHistory.averageTime);
   }

   fp = fopen(filename, "a");
   if (fp)
   {
      fputs(line, fp);
      fclose(fp);
   }
   else
   {
      cmsLog_error("cannot open file<%s>", filename);
   }
}

static void history_file_save(tr143_service_t type)
{
   int i;
   char cmd[1024]={0};

   for (i=BAS_TR143_HISTORY_RESULT_MAX - 1; i>=1; i--)
   {
      if (type == TR143_SERVICE_DOWNLOAD)
      {
         snprintf(cmd, sizeof(cmd),"cp %s/%s%02d.log %s/%s%02d.log 2>/dev/null",
                  BAS_TR143_HISTORY_DIR, BAS_TR143_DOWNLOAD_HISTORY_RESULT, i,
                  BAS_TR143_HISTORY_DIR,BAS_TR143_DOWNLOAD_HISTORY_RESULT, i+1);
      }
      else if (type == TR143_SERVICE_UPLOAD)
      {
         snprintf(cmd, sizeof(cmd),"cp %s/%s%02d.log %s/%s%02d.log 2>/dev/null",
                  BAS_TR143_HISTORY_DIR, BAS_TR143_UPLOAD_HISTORY_RESULT, i,
                  BAS_TR143_HISTORY_DIR, BAS_TR143_UPLOAD_HISTORY_RESULT, i+1);
      }
      else //type == TR143_SERVICE_UDPECHO
      {
         snprintf(cmd, sizeof(cmd),"cp %s/%s%02d.log %s/%s%02d.log 2>/dev/null",
                  BAS_TR143_HISTORY_DIR, BAS_TR143_UDPECHO_HISTORY_RESULT, i,
                  BAS_TR143_HISTORY_DIR, BAS_TR143_UDPECHO_HISTORY_RESULT, i+1);
      }

      system(cmd);
   }

   if (type == TR143_SERVICE_DOWNLOAD)
   {
      snprintf(cmd, sizeof(cmd), "cp %s/%s %s/%s01.log 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_DOWNLOAD_HISTORY,
               BAS_TR143_HISTORY_DIR, BAS_TR143_DOWNLOAD_HISTORY_RESULT);
   }
   else if (type == TR143_SERVICE_UPLOAD)
   {
      snprintf(cmd, sizeof(cmd), "cp %s/%s %s/%s01.log 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_UPLOAD_HISTORY,
               BAS_TR143_HISTORY_DIR, BAS_TR143_UPLOAD_HISTORY_RESULT);
   }
   else //type == TR143_SERVICE_UDPECHO
   {
      snprintf(cmd, sizeof(cmd), "cp %s/%s %s/%s01.log 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_UDPECHO_HISTORY,
               BAS_TR143_HISTORY_DIR, BAS_TR143_UDPECHO_HISTORY_RESULT);
   }

   system(cmd);

   if (type == TR143_SERVICE_DOWNLOAD)
   {
      snprintf(cmd, sizeof(cmd), "rm %s/%s 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_DOWNLOAD_HISTORY);
   }
   else if (type == TR143_SERVICE_UPLOAD)
   {
      snprintf(cmd, sizeof(cmd), "rm %s/%s 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_UPLOAD_HISTORY);
   }
   else //type == TR143_SERVICE_UDPECHO
   {
      snprintf(cmd, sizeof(cmd), "rm %s/%s 2>/dev/null",
               BAS_TR143_HISTORY_DIR, BAS_TR143_UDPECHO_HISTORY);
   }

   system(cmd);
}

static inline void convert_history_to_bas(BAS_ArrayHandle array,
                                         tr143_service_t type, const char *file)
{
   BAS_ObjectHandle obj = NULL;
   FILE *fp = NULL;

   fp = fopen(file, "r");
   if (fp)
   {
      size_t numBytes;
      char contents[256]={0};
      char state[64]={0};

      obj = BAS_Array_AddObject(array);
      if (obj == NULL)
      {
         cmsLog_error("Cannot add obj to history array");
         fclose(fp);
         goto out;
      }

      numBytes = fread(contents, 1, sizeof(contents)-1, fp);

      if (type == TR143_SERVICE_UDPECHO)
      {
         unsigned int successCnt=0, failCnt=0, minT=0, maxT=0, avgT=0;

         if (numBytes > 0 )
         {
            sscanf(contents, "%63s %u %u %u %u %u", state,
                   &successCnt, &failCnt, &minT, &maxT, &avgT);
         }

         BAS_Object_AddString(obj, "diagnosticsState", state);
         BAS_Object_AddUint32(obj, "successCount", successCnt);
         BAS_Object_AddUint32(obj, "failureCount", failCnt);
         BAS_Object_AddUint32(obj, "minimumResponseTime", minT);
         BAS_Object_AddUint32(obj, "maximumResponseTime", maxT);
         BAS_Object_AddUint32(obj, "averageResponseTime", avgT);
      }
      else
      {
         char startTime[64]={0};
         char endTime[64]={0};
         unsigned long long testBytes=0;
         unsigned long long totalBytesReceived=0;
         unsigned long long totalBytesSent=0;

         if (numBytes > 0 )
         {
            sscanf(contents, "%63s %63s %63s %llu %llu %llu", state, startTime, endTime,
                   &testBytes, &totalBytesReceived, &totalBytesSent);
         }

         BAS_Object_AddString(obj, "diagnosticsState", state);
         BAS_Object_AddString(obj, "bomTime", startTime);
         BAS_Object_AddString(obj, "eomTime", endTime);
         if (type == TR143_SERVICE_DOWNLOAD)
         {
            BAS_Object_AddUint64(obj, "testBytesReceived", testBytes);
         }
         else //type == TR143_SERVICE_UPLOAD
         {
            BAS_Object_AddUint64(obj, "testBytesSent", testBytes);
         }
         BAS_Object_AddUint64(obj, "totalBytesReceived", totalBytesReceived);
         BAS_Object_AddUint64(obj, "totalBytesSent", totalBytesSent);
      }

      fclose(fp);
   }
   else
   {
      cmsLog_error("cannot open file<%s>", file);
   }

out:
   return;
}

static void store_history_info(BAS_ArrayHandle array, tr143_service_t type)
{
   int i;

   /* find all history files and update to array handle */
   for (i=1; i<BAS_TR143_HISTORY_RESULT_MAX+1; i++)
   {
      char file[32];

      if (type == TR143_SERVICE_DOWNLOAD)
      {
         snprintf(file, sizeof(file), "%s/%s%02d.log", BAS_TR143_HISTORY_DIR,
                  BAS_TR143_DOWNLOAD_HISTORY_RESULT, i);
      }
      else if (type == TR143_SERVICE_UPLOAD)
      {
         snprintf(file, sizeof(file), "%s/%s%02d.log", BAS_TR143_HISTORY_DIR,
                  BAS_TR143_UPLOAD_HISTORY_RESULT, i);
      }
      else //type == TR143_SERVICE_UDPECHO
      {
         snprintf(file, sizeof(file), "%s/%s%02d.log", BAS_TR143_HISTORY_DIR,
                  BAS_TR143_UDPECHO_HISTORY_RESULT, i);
      }

      if (access(file, F_OK) != -1)
      {
         convert_history_to_bas(array, type, file);
      }
      else
      {
         /* history file does not exist. exit this function */
         break;
      }
   }
}

static void store_incremental_info(BAS_ObjectHandle obj, int isDownload)
{
   FILE *fp = NULL;
   char * line = NULL;
   size_t len = 0;
   ssize_t read;
   unsigned long long rxbyte=0, txbyte=0;
   char startTime[64]={0}, endTime[64]={0};
   char filename[32]={0};

   snprintf(filename, sizeof(filename), "%s",
            isDownload?BAS_TR143_DOWNLOAD_INCREMENTAL_FILE:BAS_TR143_UPLOAD_INCREMENTAL_FILE);

   fp = fopen(filename, "r");
   if (fp)
   {
      while ((read = getline(&line, &len, fp)) != -1)
      {
         int idx=0; 
         int length;
         char buf[128]={0};

         strncpy(buf, line, sizeof(buf)-1);
         length = strlen(buf);
         if (buf[length-1] == '\n')
             buf[length-1] = '\0';

         sscanf(buf, "%d %llu %llu %63s %63s", &idx, &rxbyte, &txbyte,
                startTime, endTime);
      }

      if (rxbyte != 0 || txbyte != 0)
      {
         BAS_Object_AddUint64(obj, "testBytesReceived", rxbyte);
         BAS_Object_AddUint64(obj, "testBytesSent", txbyte);
         BAS_Object_AddString(obj, "startTime", startTime);
         BAS_Object_AddString(obj, "endTime", endTime);
      }

      fclose(fp);
   }
   else
   {
      cmsLog_notice("cannot open file<%s>", filename);
   }
}

static BcmRet get_upload_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpDiagUploadObject *uploadObj = NULL;
   BAS_ObjectHandle obj = NULL;
   BAS_ObjectHandle obj1 = NULL;

   ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &iidStack, 0, (void**)&uploadObj);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("Error getting object upload diag obj %x", ret);
      return ret;
   }   

   obj = BAS_Object_AddObject(root, BAS_TR143_UPLOAD_FILTER);
   if (obj == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for upload diag fails");
      ret = BCMRET_INTERNAL_ERROR;      
      goto out;
   }

   memset(&uploadHistory, 0, sizeof(uploadHistory));
   BAS_Object_AddString(obj, "diagnosticsState", uploadObj->diagnosticsState);
   strncpy(uploadHistory.state, uploadObj->diagnosticsState, sizeof(uploadHistory.state)-1);
   BAS_Object_AddString(obj, "uploadURL", uploadObj->uploadURL);
   BAS_Object_AddInt32(obj, "dscp", uploadObj->DSCP);
   BAS_Object_AddInt32(obj, "ethernetPriority", uploadObj->ethernetPriority);
   BAS_Object_AddUint32(obj, "testFileLength", uploadObj->testFileLength);
   BAS_Object_AddInt32(obj, "numberOfConnections", uploadObj->numberOfConnections);
   BAS_Object_AddString(obj, "ipAddressUsed", uploadObj->IPAddressUsed);
   BAS_Object_AddString(obj, "romTime", uploadObj->ROMTime);
   BAS_Object_AddString(obj, "bomTime", uploadObj->BOMTime);
   strncpy(uploadHistory.startTime, uploadObj->BOMTime, sizeof(uploadHistory.startTime)-1);
   BAS_Object_AddString(obj, "eomTime", uploadObj->EOMTime);
   strncpy(uploadHistory.endTime, uploadObj->EOMTime,sizeof(uploadHistory.endTime)-1);
   BAS_Object_AddUint64(obj, "testBytesSent",uploadObj->testBytesSent);
   uploadHistory.testBytes = uploadObj->testBytesSent;
   BAS_Object_AddUint64(obj, "totalBytesReceived",uploadObj->totalBytesReceived);
   uploadHistory.totalBytesReceived = uploadObj->totalBytesReceived;
   BAS_Object_AddUint64(obj, "totalBytesSent",uploadObj->totalBytesSent);
   uploadHistory.totalBytesSent = uploadObj->totalBytesSent;
   BAS_Object_AddString(obj, "tcpOpenRequestTime", uploadObj->TCPOpenRequestTime);
   BAS_Object_AddString(obj, "tcpOpenResponseTime", uploadObj->TCPOpenResponseTime);
   BAS_Object_AddBool(obj, "userStop", uploadObj->X_BROADCOM_COM_UserStop);
      
   if (strcmp(uploadObj->diagnosticsState, "Requested") != 0)
   {
       uploadHistory.enable = 1;
   }      
   if (uploadHistory.enable)
   {
      char file[32];

      snprintf(file, sizeof(file), "%s/%s", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UPLOAD_HISTORY);
      if (uploadStart)
      {
         updateHistoryFile(file, TR143_SERVICE_UPLOAD);
         history_file_save(TR143_SERVICE_UPLOAD);
         uploadStart = 0;
      }
   }

   obj1 = BAS_Object_AddObject(obj, "incrementalResult");
   if (obj1 == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for IncrementalResult fails");
      ret = BCMRET_INTERNAL_ERROR;      
      goto out;
   }

   /* only update incremental result if state is Requested */
   if (uploadHistory.enable == 0)
   {
      store_incremental_info(obj1, 0);
   }
   BAS_ArrayHandle array = BAS_Object_AddArray(obj, "history");
   if (array == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for Upload History fails");
      ret = BCMRET_INTERNAL_ERROR;      
      goto out;
   }
   store_history_info(array, TR143_SERVICE_UPLOAD);

out:
   if (uploadObj != NULL)
   {
       cmsObj_free((void **)&uploadObj);
   }
   return ret;
}

static BcmRet get_download_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpDiagDownloadObject *downloadObj = NULL;
   BAS_ObjectHandle obj = NULL;
   BAS_ObjectHandle obj1 = NULL;

   ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &iidStack, 0, (void**)&downloadObj);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("Error getting object download obj, ret %x", ret);
      return ret;
   }
   obj = BAS_Object_AddObject(root, BAS_TR143_DOWNLOAD_FILTER);
   if (obj == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for download diag fails");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }
   memset(&downloadHistory, 0, sizeof(downloadHistory));

   BAS_Object_AddString(obj, "diagnosticsState", downloadObj->diagnosticsState);
   strncpy(downloadHistory.state, downloadObj->diagnosticsState, sizeof(downloadHistory.state)-1);
   if (strcmp(downloadObj->diagnosticsState, "Requested") != 0)
   {
       downloadHistory.enable = 1;
   }      
   BAS_Object_AddString(obj, "downloadURL", downloadObj->downloadURL);
   BAS_Object_AddInt32(obj, "dscp", downloadObj->DSCP);
   BAS_Object_AddInt32(obj, "ethernetPriority",downloadObj->ethernetPriority);   
   BAS_Object_AddInt32(obj, "numberOfConnections", downloadObj->numberOfConnections);
   BAS_Object_AddString(obj, "ipAddressUsed", downloadObj->IPAddressUsed);
   BAS_Object_AddString(obj, "romTime", downloadObj->ROMTime);
   BAS_Object_AddString(obj, "bomTime", downloadObj->BOMTime);
   strncpy(downloadHistory.startTime, downloadObj->BOMTime, sizeof(downloadHistory.startTime)-1);   
   BAS_Object_AddString(obj, "eomTime", downloadObj->EOMTime);
   strncpy(downloadHistory.endTime, downloadObj->EOMTime, sizeof(downloadHistory.endTime)-1);   
   BAS_Object_AddUint64(obj, "testBytesReceived", downloadObj->testBytesReceived);
   downloadHistory.testBytes = downloadObj->testBytesReceived;
   BAS_Object_AddUint64(obj, "totalBytesReceived", downloadObj->totalBytesReceived);
   downloadHistory.totalBytesReceived = downloadObj->totalBytesReceived;
   BAS_Object_AddString(obj, "tcpOpenRequestTime", downloadObj->TCPOpenRequestTime);
   BAS_Object_AddString(obj, "tcpOpenResponseTime",downloadObj->TCPOpenResponseTime);
   BAS_Object_AddBool(obj, "userStop", downloadObj->X_BROADCOM_COM_UserStop);
   
   if (downloadHistory.enable)
   {
      char file[32];

      snprintf(file, sizeof(file), "%s/%s", BAS_TR143_HISTORY_DIR,
               BAS_TR143_DOWNLOAD_HISTORY);
      
      if (downloadStart)
      {
          updateHistoryFile(file, TR143_SERVICE_DOWNLOAD);
          history_file_save(TR143_SERVICE_DOWNLOAD);
          downloadStart = 0;
      }
   }

   obj1 = BAS_Object_AddObject(obj, "incrementalResult");
   if (obj1 == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for IncrementalResult fails");
      ret = BCMRET_INTERNAL_ERROR;      
      goto out;
   }

   /* only update incremental result if state is Requested */
   if (downloadHistory.enable == 0)
   {
      store_incremental_info(obj1, 1);
   }

   BAS_ArrayHandle array = BAS_Object_AddArray(obj, "history");
   if (array == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for Download History fails");
      ret = BCMRET_INTERNAL_ERROR;      
      goto out;
   }

   store_history_info(array, TR143_SERVICE_DOWNLOAD);

out:
   cmsObj_free((void **)&downloadObj);
   return ret;
}

static BcmRet get_udpecho_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UDPEchoDiagObject *udpechoObj = NULL;
   BAS_ObjectHandle obj = NULL;
   BAS_ObjectHandle obj1 = NULL;
   BAS_ArrayHandle array = NULL;
   FILE *fp = NULL;
   char *line = NULL;
   size_t len = 0;
   ssize_t read;

   ret = cmsObj_get(MDMOID_UDP_ECHO_DIAG, &iidStack, 0, (void**)&udpechoObj);   
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("Error getting object udp echo diag obj %x", ret);
      return ret;
   }
 
   obj = BAS_Object_AddObject(root, BAS_TR143_UDPECHO_FILTER);
   if (obj == NULL)
   {
      cmsLog_error("BAS_Object_AddObject for udpecho diag fails");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   memset(&udpechoHistory, 0, sizeof(udpechoHistory));
   BAS_Object_AddString(obj, "diagnosticsState", udpechoObj->diagnosticsState);
   strncpy(udpechoHistory.state, udpechoObj->diagnosticsState, sizeof(udpechoHistory.state)-1);
   if (strcmp(udpechoObj->diagnosticsState, "Requested") != 0)
   {
       udpechoHistory.enable = 1;
   }
   BAS_Object_AddString(obj, "host", udpechoObj->host);
   BAS_Object_AddInt32(obj, "port", udpechoObj->port);
   BAS_Object_AddInt32(obj, "numberOfRepetitions",udpechoObj->numberOfRepetitions);
   BAS_Object_AddInt32(obj, "timeout", udpechoObj->timeout);
   BAS_Object_AddInt32(obj, "dscp", udpechoObj->DSCP);
   BAS_Object_AddInt32(obj, "interTransmissionTime", udpechoObj->interTransmissionTime);
   BAS_Object_AddString(obj, "ipAddressUsed", udpechoObj->IPAddressUsed);
   BAS_Object_AddUint32(obj, "successCount", udpechoObj->successCount);
   udpechoHistory.successCnt = udpechoObj->successCount;
   BAS_Object_AddUint32(obj, "failureCount", udpechoObj->failureCount);
   udpechoHistory.failCnt = udpechoObj->failureCount;
   BAS_Object_AddUint32(obj, "averageResponseTime", udpechoObj->averageResponseTime);
   udpechoHistory.averageTime = udpechoObj->averageResponseTime;
   BAS_Object_AddUint32(obj, "minimumResponseTime", udpechoObj->minimumResponseTime);
   udpechoHistory.minimumTime = udpechoObj->minimumResponseTime;
   BAS_Object_AddUint32(obj, "maximumResponseTime", udpechoObj->maximumResponseTime);
   BAS_Object_AddBool(obj, "userStop", udpechoObj->X_BROADCOM_COM_UserStop);
   
   array = BAS_Object_AddArray(obj, "incrementalResult");
   if (array == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for udpEcho fails");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   /* always update incremental result regardless of state */
   {
       int idx=0, success=0, outSec=0, outMsec=0, rcvSec=0, rcvMsec=0;
       int delta;
       char outTime[64]={0}, rcvTime[64]={0};

       fp = fopen(BAS_TR143_UDPECHO_INCREMENTAL_FILE, "r");
       if (fp)
       {
           while ((read = getline(&line, &len, fp)) != -1)
           {
               int length;
               char buf[1024]={0};
               
               strncpy(buf, line, sizeof(buf)-1);
               length = strlen(buf);
               if (buf[length-1] == '\n')
                   buf[length-1] = '\0';
               
               sscanf(buf, "%d %d %d %d %63s %d %d %63s", &idx, &success, &outSec,
                      &outMsec, outTime, &rcvSec, &rcvMsec, rcvTime);

               obj1 = BAS_Array_AddObject(array);
               if (obj1 == NULL)
               {
                   cmsLog_error("Cannot add obj to udpecho array");
                   fclose(fp);
                   ret = BCMRET_INTERNAL_ERROR;
                   goto out;
               }

               delta = ((rcvSec-outSec)*1000000+rcvMsec) - outMsec;
               BAS_Object_AddInt32(obj1, "iteration", idx);
               BAS_Object_AddBool(obj1, "success", (bool)success);
               BAS_Object_AddInt32(obj1, "responseTime", delta);
           }
           fclose(fp);
       }
       else
       {
           cmsLog_notice("cannot open udpecho incremental file");
       }
   }

   if (udpechoHistory.enable)
   {
      char file[32];

      snprintf(file, sizeof(file), "%s/%s", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UDPECHO_HISTORY);

      if (udpEchoStart)
      {
         updateHistoryFile(file, TR143_SERVICE_UDPECHO);
         history_file_save(TR143_SERVICE_UDPECHO);
         udpEchoStart = 0;
      }
   }

   array = BAS_Object_AddArray(obj, "history");
   if (array == NULL)
   {
      cmsLog_error("BAS_Object_AddArray for UDPEcho History fails");
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }
   store_history_info(array, TR143_SERVICE_UDPECHO);

out:
   cmsObj_free((void **)&udpechoObj);   
   return ret;
}

void tr143_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   if (filter == NULL || filter[0] == '\0')
   {
      get_download_info(root);
      get_upload_info(root);
      get_udpecho_info(root);
   }
   else if (strstr(filter, BAS_TR143_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
TR143 data model query:\n\
  request telemetry getData name=tr143 for all information,\n\
  request telemetry getData name=tr143 include=help for commands usage,\n\
  request telemetry getData name=tr143 include=download for Download Diagnostics,\n\
  request telemetry getData name=tr143 include=upload for Upload Diagnostics,\n\
  request telemetry getData name=tr143 include=udpecho for UdpEcho Diagnostics,\n\
TR143 service commands:\n\
  request tr143 UDPEchoDiagnostics Host=url Port=host's UDP port Timeout=timeout in millisecond for the test NumberOfRepetitions=number of repetitions for the test InterTransmissionTime=time in millisecond for the test between packets\n\
    where Host/Port/Timeout is mandatory, others are optional\n\
    ex: request tr143 UDPEchoDiagnostics Host=bas-demo-vm.dhcp.broadcom.net Port=30006 Timeout=1000 NumberOfRepetitions=5\n\
  request tr143 StopDiagnostics Type=type of diagnostics to be stopped\n\
    where Type is mandatory\n\
    ex: request tr143 StopDiagnostics Type=download\n\
  request tr143 ClearHistory Type=type of diagnostics history to be deleted\n\
    where Type is optional\n\
    ex: request tr143 ClearHistory Type=udpecho\n\
  request tr143 DownloadDiagnostics DownloadURL=url Interface=full path to interface DSCP=DSCP value EthernetPriority=ethernet priority code NumberOfConnections=number of connections for the test EnablePerConnectionResults=results returned in perConnectionResult table\n\
    where DownloadURL is mandatory, others are optional\n\
    ex: request tr143 DownloadDiagnostics DownloadURL=http://bas-demo-control.dhcp.broadcom.net/bas_demo_image/test.img\n\
  request tr143 UploadDiagnostics UploadURL=url Interface=full path to interface TestFileLength=the size of the file in bytes for the test DSCP=DSCP value EthernetPriority=ethernet priority code NumberOfConnections=number of connections for the test EnablePerConnectionResults=results returned in perConnectionResult table\n\
    where UploadURL is mandatory, others are optional\n\
    ex: request tr143 UploadDiagnostics UploadURL=ftp://bas-demo-control.dhcp.broadcom.net/upload/uploadTest.img TestFileLength=10000000\n";

      BAS_Object_AddString(root, "help", helpStr );
   }
   else if (strstr(filter, BAS_TR143_DOWNLOAD_FILTER) != NULL)
   {
      get_download_info(root);
   }
   else if (strstr(filter, BAS_TR143_UPLOAD_FILTER) != NULL)
   {
      get_upload_info(root);
   }
   else if (strstr(filter, BAS_TR143_UDPECHO_FILTER) != NULL)
   {
      get_udpecho_info(root);
   }

   BAS_Message_SetVersion(resp, BAS_TR143_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}
