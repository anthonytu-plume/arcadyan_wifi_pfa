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
#include "bcm_ulog.h"

/* these are used to know when to log the history data */
int downloadStart = 0;
int uploadStart = 0;
int udpEchoStart = 0;

void tr143_service_download(BAS_MessageHandle req, BAS_MessageHandle resp,
                            void *context __attribute__((unused)))
{
    char *url = NULL;
    char msg[1024] = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BAS_ObjectHandle root = BAS_Object_Create();
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    Dev2IpDiagDownloadObject *downloadObj = NULL;
   
    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: download diag is requested without input.\n",
                       sizeof(msg));
        goto out;
    }

    url = BAS_Object_GetString(input, "DownloadURL");
    if (url == NULL || url[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot download without URL.\n",
                       sizeof(msg));
        goto out;
    }

    ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_DOWNLOAD, &iidStack, 0, (void**)&downloadObj);
    if (ret != BCMRET_SUCCESS)
    {
        cmsUtl_strncpy(msg, "Error: internal error, unable to get download diag object.\n",
                       sizeof(msg));       
        cmsLog_error("Error getting object download obj, ret %x", ret);
        goto out;
    }
   
    CMSMEM_REPLACE_STRING(downloadObj->diagnosticsState, MDMVS_REQUESTED);
    CMSMEM_REPLACE_STRING(downloadObj->downloadURL, url);
    BAS_Object_GetUint32(input, "DownloadTbtDuration", &downloadObj->timeBasedTestDuration);
    BAS_Object_GetUint32(input, "DownloadTbtInterval", &downloadObj->timeBasedTestMeasurementInterval);
    BAS_Object_GetUint32(input, "DownloadTbtOffset", &downloadObj->timeBasedTestMeasurementOffset);


    ret = cmsObj_set(downloadObj, &iidStack);
    if (ret != BCMRET_SUCCESS)
    {
        cmsUtl_strncpy(msg, "Error: unable to start download diag.\n",
                       sizeof(msg));
        bcmuLog_error("Failed to start download diag, ret %x\n", ret);
        goto out;
    }
    downloadStart = 1;
    snprintf(msg, sizeof(msg)-1, "download diag to server<%s> initiated %s.\n",
             url, (ret==BCMRET_SUCCESS)?"successfully":"unsuccessfully");
   
out:
    if (downloadObj != NULL)
    {
        cmsObj_free((void**)&downloadObj);
    }
    BAS_Object_AddString(root, "DownloadDiag", msg);
    BAS_Message_SetData(resp, root);
}

void tr143_service_upload(BAS_MessageHandle req, BAS_MessageHandle resp,
                          void *context __attribute__((unused)))
{
    char *url = NULL;
    char msg[1024] = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BAS_ObjectHandle root = BAS_Object_Create();
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    Dev2IpDiagUploadObject *uploadObj = NULL;
    double tmpdouble=0;

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: upload diag is requested without input.\n",
                       sizeof(msg));
        goto out;
    }
   
    url = BAS_Object_GetString(input, "UploadURL");
    if (url == NULL || url[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot upload without URL.\n",
                       sizeof(msg));
        goto out;
    }

    BAS_Object_GetDouble(input, "TestFileLength", &tmpdouble);
    
    if (tmpdouble <= 0)
    {
        cmsUtl_strncpy(msg, "Error: cannot upload without TestFileSize.\n",
                       sizeof(msg));
        goto out;
    }

    ret = cmsObj_get(MDMOID_DEV2_IP_DIAG_UPLOAD, &iidStack, 0, (void**)&uploadObj);

    if (ret != BCMRET_SUCCESS)
    {
        cmsLog_error("Error getting object upload obj, ret %x", ret);
        cmsUtl_strncpy(msg, "Error: internal error, unable to get upload diag object.\n",
                       sizeof(msg));      
        goto out;
    }
    uploadObj->testFileLength = (UINT32)tmpdouble;
    CMSMEM_REPLACE_STRING(uploadObj->diagnosticsState, MDMVS_REQUESTED);
    CMSMEM_REPLACE_STRING(uploadObj->uploadURL, url);
    BAS_Object_GetUint32(input, "UploadTbtDuration", &uploadObj->timeBasedTestDuration);
    BAS_Object_GetUint32(input, "UploadTbtInterval", &uploadObj->timeBasedTestMeasurementInterval);
    BAS_Object_GetUint32(input, "UploadTbtOffset", &uploadObj->timeBasedTestMeasurementOffset);
   
    ret = cmsObj_set(uploadObj, &iidStack);
    if (ret != BCMRET_SUCCESS)
    {
        cmsUtl_strncpy(msg, "Error: unable to start upload diag.\n",
                       sizeof(msg));
        bcmuLog_error("Failed to start upload diag, ret %x\n", ret);
        goto out;
    }
    uploadStart = 1;
    snprintf(msg, sizeof(msg)-1, "upload diag to server<%s> initiated %s.\n",
             url, (ret==BCMRET_SUCCESS)?"successfully":"unsuccessfully");

 out:
    if (uploadObj != NULL)
    {
        cmsObj_free((void**)&uploadObj);
    }   
    BAS_Object_AddString(root, "UploadDiag", msg);
    BAS_Message_SetData(resp, root);
}

static void clear_history_result(tr143_service_t type)
{
   char cmd[256]={0};

   if (type == TR143_SERVICE_DOWNLOAD)
   {
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_DOWNLOAD_HISTORY_RESULT);
      system(cmd);
   }
   else if (type == TR143_SERVICE_UPLOAD)
   {
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UPLOAD_HISTORY_RESULT);
      system(cmd);
   }
   else if (type == TR143_SERVICE_UDPECHO)
   {
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UDPECHO_HISTORY_RESULT);
      system(cmd);
   }
   else //type == TR143_SERVICE_MAX, delete all histories
   {
      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_DOWNLOAD_HISTORY_RESULT);
      system(cmd);

      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UPLOAD_HISTORY_RESULT);
      system(cmd);

      snprintf(cmd, sizeof(cmd), "rm -f %s/%s*.log", BAS_TR143_HISTORY_DIR,
               BAS_TR143_UDPECHO_HISTORY_RESULT);
      system(cmd);
   }
}

void tr143_service_clearHistory(BAS_MessageHandle req, BAS_MessageHandle resp,
                                void *context __attribute__((unused)))
{
   char *type = NULL;
   char msg[1024] = {0};
   BAS_ObjectHandle root = BAS_Object_Create();
   BAS_ObjectHandle input = BAS_Message_GetData(req);

   if (input)
   {
      type = BAS_Object_GetString(input, "Type");

      if (type)
      {
         if (strcmp(type, "download") == 0)
         {
            clear_history_result(TR143_SERVICE_DOWNLOAD);
         }
         else if (strcmp(type, "upload") == 0)
         {
            clear_history_result(TR143_SERVICE_UPLOAD);
         }
         else if (strcmp(type, "udpecho") == 0)
         {
            clear_history_result(TR143_SERVICE_UDPECHO);
         }
         else
         {
            cmsUtl_strncpy(msg, "Error: unknown Type value.\n", sizeof(msg));
            goto out;
         }
      }
      else
      {
         clear_history_result(TR143_SERVICE_MAX);
      }
   }
   else
   {
      clear_history_result(TR143_SERVICE_MAX);
   }

   snprintf(msg, sizeof(msg)-1, "ClearHistory is done.\n");

out:
   BAS_Object_AddString(root, "ClearHistory", msg);
   BAS_Message_SetData(resp, root);
}

static void stop_diag(tr143_service_t type)
{
   char cmd[256]={0};
   char exe[32]={0};

   if (type == TR143_SERVICE_DOWNLOAD)
   {
      cmsUtl_strncpy(exe, BAS_TR143_DOWNLOAD_EXE, sizeof(exe));
   }
   else if (type == TR143_SERVICE_UPLOAD)
   {
      cmsUtl_strncpy(exe, BAS_TR143_UPLOAD_EXE, sizeof(exe));
   }
   else if (type == TR143_SERVICE_UDPECHO)
   {
      cmsUtl_strncpy(exe, BAS_TR143_UDPECHO_EXE, sizeof(exe));
   }
   else
   {
      cmsLog_error("invalid type<%d>", type);
      return;
   }

   snprintf(cmd, sizeof(cmd), "killall -SIGUSR2 %s 2>/dev/null", exe);
   system(cmd);
}

void tr143_service_stop(BAS_MessageHandle req, BAS_MessageHandle resp,
                        void *context __attribute__((unused)))
{
   char *type = NULL;
   char msg[1024] = {0};
   BAS_ObjectHandle root = BAS_Object_Create();
   BAS_ObjectHandle input = BAS_Message_GetData(req);

   if (input)
   {
      type = BAS_Object_GetString(input, "Type");

      if (type)
      {
         if (strcmp(type, "download") == 0)
         {
            stop_diag(TR143_SERVICE_DOWNLOAD);
         }
         else if (strcmp(type, "upload") == 0)
         {
            stop_diag(TR143_SERVICE_UPLOAD);
         }
         else if (strcmp(type, "udpecho") == 0)
         {
            stop_diag(TR143_SERVICE_UDPECHO);
         }
         else
         {
            cmsUtl_strncpy(msg, "Error: unknown Type value.\n", sizeof(msg));
            goto out;
         }
      }
      else
      {
         cmsUtl_strncpy(msg, "Error: cannot stop without Type.\n",
                        sizeof(msg));
         goto out;
      }
   }
   else
   {
      cmsUtl_strncpy(msg, "Error: Stop is requested without input.\n",
                     sizeof(msg));
      goto out;
   }

   snprintf(msg, sizeof(msg)-1, "StopDiag is done.\n");

out:
   BAS_Object_AddString(root, "StopDiag", msg);
   BAS_Message_SetData(resp, root);
}

void tr143_service_udpEcho(BAS_MessageHandle req, BAS_MessageHandle resp,
                           void *context __attribute__((unused)))
{
   BcmRet ret = BCMRET_SUCCESS;
   char *host = NULL;
   char msg[1024] = {0};
   BAS_ObjectHandle root = BAS_Object_Create();
   BAS_ObjectHandle input = BAS_Message_GetData(req);
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UDPEchoDiagObject *udpechoObj = NULL;
   int port=0, timeout=0, tries=0, waitTime=0;

   if (!input)
   {
      cmsUtl_strncpy(msg, "Error: udpecho diag is requested without input.\n",
              sizeof(msg));
      goto out;
   }

   host = BAS_Object_GetString(input, "Host");
   if (host == NULL || host[0] == '\0')
   {
      cmsUtl_strncpy(msg, "Error: cannot udpecho without host.\n",
                     sizeof(msg));
      goto out;
   }


   BAS_Object_GetInt32(input, "Port", &port);
   if (port == 0)
   {
      cmsUtl_strncpy(msg, "Error: cannot udpecho without port.\n",
                     sizeof(msg));
      goto out;
   }

   BAS_Object_GetInt32(input, "Timeout", &timeout);
   if (timeout == 0)
   {
      cmsUtl_strncpy(msg, "Error: cannot udpecho without timeout.\n",
                     sizeof(msg));
      goto out;
   }

   BAS_Object_GetInt32(input, "NumberOfRepetitions", &tries);
   BAS_Object_GetInt32(input, "InterTransmissionTime", &waitTime);

   ret = cmsObj_get(MDMOID_UDP_ECHO_DIAG, &iidStack, 0, (void**)&udpechoObj);
   if (ret != BCMRET_SUCCESS)
   {
       cmsUtl_strncpy(msg, "Error: internal error, unable to get udpecho diag object.\n",
                      sizeof(msg));       
       cmsLog_error("Error getting object udpecho obj, ret %x", ret);
       goto out;
   }
   CMSMEM_REPLACE_STRING(udpechoObj->diagnosticsState, MDMVS_REQUESTED);
   
   if (host != NULL && host[0] != '\0')
   {
       CMSMEM_REPLACE_STRING(udpechoObj->host, host);       
   }

   udpechoObj->port = port;
   udpechoObj->numberOfRepetitions = tries;
   udpechoObj->timeout = timeout;
   udpechoObj->interTransmissionTime = waitTime;

   ret = cmsObj_set(udpechoObj, &iidStack);
   if (ret != BCMRET_SUCCESS)
   {
       cmsUtl_strncpy(msg, "Error: unable to start udpecho diag.\n",
                      sizeof(msg));
       bcmuLog_error("Failed to start download diag, ret %x\n", ret);
       goto out;
   }
   udpEchoStart = 1;
   snprintf(msg, sizeof(msg)-1, "udpEchoDiag to host<%s> initiated %s.\n",
            host, "successfully");

out:
   if (udpechoObj != NULL)
   {
       cmsObj_free((void**)&udpechoObj);
   }
   BAS_Object_AddString(root, "UDPEchoDiag", msg);
   BAS_Message_SetData(resp, root);
}

