/*
 * 
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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

*/

/**
 * \file vendor_op_ipdiag.c
 *
 * Implements all IP diagnostics commands: 
 * 1. Device.IP.Diagnostics.IPPing()
 * 2. Device.IP.Diagnostics.TraceRoute()
 * 3. Device.IP.Diagnostics.DownloadDiagnostics()
 * 4. Device.IP.Diagnostics.UploadDiagnostics()
 * 5. Device.IP.Diagnostics.UDPEchoDiagnostics()
 * 6. Device.IP.Diagnostics.UDPEchoConfig()
 * 7. Device.X_BROADCOM_COM_SpeedService.()
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_log.h"
#include "data_model.h"
#include "msg_handler.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_phl.h"
#include "bcm_fsutils.h"
#include "bcm_boardutils.h"
#include "bcm_ulog.h"
#include "bcm_generic_hal.h"
#include "bcm_retcodes.h"
#include "bdk_usp.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "vendor_op_diag.h"

/* vendor_init calls this func to register supported diagnostic operations to obuspa 
 * When an async command is received from the controller:
 * 1. obuspa will create a request entry,
 * 2. call the registered callback with the instance number of this request entry
 * 3. callback signal beginning of command operation, read the input args, and go perform the operation
 * 4. when finish, prepare the output, send a complete signal
 * 5. create operation complete message with output to mq_tx_socket
 * 6. dm_exec calls function to delete the request entry and free output arguments
 * 
 * Persistent request:
 * When registration comes with a restart_cb, it means the request is persisent.
 * For persistency, obuspa stores all the data into proprietary dm and save it.
 * Then the restart function is called at reboot (interrupted) to continue with the operation
 */

int sendIpDiagOutput(int type, int err, char *err_msg)
{
   kv_vector_t *output_args = NULL;
   int instance = 0;
   
   /* first check if a test has been initiated by a USP controller rather than a TR69 ACS */
   switch (type)
   {
   case DIAG_IP_PING:
      instance = requestPathToInstance(DIAG_IP_PING_COMMAND_PATH);
      break;
   case DIAG_IP_TRACEROUTE:
      instance = requestPathToInstance(DIAG_IP_TRACEROUTE_COMMAND_PATH);
      break;
   case DIAG_IP_DOWNLOAD:
      instance = requestPathToInstance(DIAG_IP_DOWNLOAD_COMMAND_PATH);
      break;
   case DIAG_IP_UPLOAD:
      instance = requestPathToInstance(DIAG_IP_UPLOAD_COMMAND_PATH);
      break;
   case DIAG_IP_UDPECHO:
      instance = requestPathToInstance(DIAG_IP_UDPECHO_COMMAND_PATH);
      break;
   case DIAG_IP_SEVERSELECTION:
      instance = requestPathToInstance(DIAG_IP_SEVERSELECTION_COMMAND_PATH);
      break;
   case DIAG_IP_LAYERCAPACITY:
      instance = requestPathToInstance(DIAG_IP_LAYERCAPACITY_COMMAND_PATH);
      break;
   default:
      /* this should not happen though */
      bcmuLog_error("IP Diagnostics type %d not supported yet", type);
      break;
   }

   /* if instance is 0, this means usp controller did not initiate
    * the diag request (i.e. WEBUI initiated a PING diagnostics, but
    * usp agent is notified when the diag is completed), 
    * we can simply ignore this notification. */
   if (instance != 0)
   {
      /* create output ARG, add the key/value to it */
      output_args = USP_ARG_Create();

      switch (type)
      {
      case DIAG_IP_PING:
         fetchPingStats(output_args,err,err_msg);
         break;
      case DIAG_IP_TRACEROUTE:
         fetchTraceRouteStats(output_args,err,err_msg);
         break;
      case DIAG_IP_DOWNLOAD:
         fetchDownloadStats(output_args,err,err_msg);
         break;
      case DIAG_IP_UPLOAD:
         fetchUploadStats(output_args,err,err_msg);
         break;
      case DIAG_IP_UDPECHO:
         fetchUdpechoStats(output_args,err,err_msg);
         break;
      case DIAG_IP_SEVERSELECTION:
         fetchServerSelectionStats(output_args,err,err_msg);
         break;
      case DIAG_IP_LAYERCAPACITY:
         fetchIpCapStats(output_args,err,err_msg);
         break;
      default:
         /* this should not happen though */
         bcmuLog_error("IP Diagnostics type %d not supported yet", type);
         USP_ARG_Destroy(output_args);
         /* coverity[leaked_storage] */
         /* USP_ARG_Destroy would free the output_args created here*/
         return USP_ERR_COMMAND_FAILURE;
      } /* type */
      
      /* coverity[leaked_storage] */
      /* operation complete handler would free the output_args created here*/
      USP_SIGNAL_OperationComplete(instance, err, err_msg, output_args);
   } /* request made by USP */
   return (USP_ERR_OK);
}

void fetchPingStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpPingDiagObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   bool ipAddrUsed;
   char ipAddr[45] = {0};
   char status[256] = {0};

   ret = cmsObj_get_wrapper(mdmoid_dev2_ip_ping_diag, &iidStack,0,(void **)&ipDiagObj);
   if (ret != CMSRET_SUCCESS)
   {
      /* this really should never happen */
      bcmuLog_error("Cannot get ip diag trace route  object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Unable to get IP Ping Diagnostics object";
   }
   else
   {
      /* should really check the protocol version, now, just try ipv6, ipv4 */
      ipAddrUsed = cmsUtl_isValidIpAddress(AF_INET6,ipDiagObj->host);
      if (!ipAddrUsed)
      {
         /* if not ipv6, it's any or ipv4 */
         ipAddrUsed = cmsUtl_isValidIpAddress(AF_INET,ipDiagObj->host);
      }
      if (ipAddrUsed)
      {
         strncpy(ipAddr,ipDiagObj->host,sizeof(ipAddr)-1);
      }
      if (commandErr == USP_ERR_OK)
      {
         /* this means Ping command went through, BDK notifies ping is completed, go fetch the result */
         if (strcmp(ipDiagObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,ipDiagObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }         
      }
      else
      {
         /* command was never executed */
         if (commandErr == USP_ERR_COMMAND_FAILURE)
         {
            /* problem with setting the IPPing Requested state */
            strncpy(status,"Error_Internal",sizeof(status)-1);
            err_msg= "Error initiating IP Ping test";
         }
         else
         {
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg= "Invalid input parameters";
         }
      }
   }
   USP_ARG_Add(output_args, "Status", status);
   USP_ARG_Add(output_args, "IPAddressUsed", ipAddr);
   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      USP_ARG_AddUnsigned(output_args, "SuccessCount", ipDiagObj->successCount);
      USP_ARG_AddUnsigned(output_args, "FailureCount", ipDiagObj->failureCount);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTime", ipDiagObj->averageResponseTime);
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTime", ipDiagObj->minimumResponseTime);
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTime", ipDiagObj->maximumResponseTime);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTimeDetailed",
                          (ipDiagObj->averageResponseTime *1000));
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTimeDetailed",
                          (ipDiagObj->minimumResponseTime*1000));
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTimeDetailed",
                          (ipDiagObj->maximumResponseTime*1000));
   }
   else
   {
      USP_ARG_AddUnsigned(output_args, "SuccessCount", 0);
      USP_ARG_AddUnsigned(output_args, "FailureCount", 0);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTime", 0);
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTime", 0);
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTime", 0);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTimeDetailed", 0);
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTimeDetailed", 0);
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTimeDetailed", 0);
   }
   if (ipDiagObj != NULL)
   {
      cmsObj_free((void **)&ipDiagObj);
   }
}

void fetchTraceRouteStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpDiagTraceRouteObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   bool ipAddrUsed = 0;
   char ipAddr[45] = {0};
   char status[256] = {0};
   int numOfHops = 0;
   Dev2IpDiagTraceRouteRouteHopsObject *hopsObj = NULL;
   
   /* BDK notifies ping is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_trace_route, &iidStack,0,(void **)&ipDiagObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get ip trace route diag object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
   }
   else
   {
      /* should really check the protocol version, now, just try ipv6, ipv4 */
      ipAddrUsed = cmsUtl_isValidIpAddress(AF_INET6,ipDiagObj->host);
      if (!ipAddrUsed)
      {
         /* if not 6, it's any or ipv4 */
         ipAddrUsed = cmsUtl_isValidIpAddress(AF_INET,ipDiagObj->host);
      }
      if (ipAddrUsed)
      {
         strncpy(ipAddr,ipDiagObj->host,sizeof(ipAddr)-1);
      }
      if (commandErr == USP_ERR_OK)
      {
         /* this means trace route command went through, 
          * BDK notifies trace route is completed, go fetch the result */      
         if (strcmp(ipDiagObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,ipDiagObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }
   if (err == USP_ERR_INTERNAL_ERROR)
   {
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Error_Other";
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);
   USP_ARG_Add(output_args, "IPAddressUsed", ipAddr);
   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      USP_ARG_AddUnsigned(output_args, "ResponseTime", ipDiagObj->responseTime);
      
      numOfHops = ipDiagObj->routeHopsNumberOfEntries;
      if (numOfHops != 0)
      {
         int index = 1;
         char outputString[256] ={0};
         while (cmsObj_getNextFlags_wrapper(mdmoid_dev2_ip_diag_trace_route_route_hops, &iidStack,
                                    0,(void **)&hopsObj) == CMSRET_SUCCESS)
         {
            /* the array must be indexed with 1,2,3 ... no gap */
            USP_SNPRINTF(outputString,sizeof(outputString),"RouteHops.{%d}.Host",index);
            USP_ARG_Add(output_args, outputString, hopsObj->host);
            USP_SNPRINTF(outputString,sizeof(outputString),"RouteHops.{%d}.HostAddress",index);
            USP_ARG_Add(output_args, outputString, hopsObj->hostAddress);
            USP_SNPRINTF(outputString,sizeof(outputString),"RouteHops.{%d}.ErrorCode",index);
            USP_ARG_AddUnsigned(output_args, outputString, hopsObj->errorCode);
            USP_SNPRINTF(outputString,sizeof(outputString),"RouteHops.{%d}.RTTimes",index);            
            USP_ARG_Add(output_args, outputString, hopsObj->RTTimes);
            index++;
            cmsObj_free((void **)&hopsObj);
         }
      } /* numOfHops */
   } /* command executed */
   else
   {
      USP_ARG_AddUnsigned(output_args, "ResponseTime", 0);
   }
   if (ipDiagObj != NULL)
   {
      cmsObj_free((void **)&ipDiagObj);
   }
}

void fetchDownloadStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpDiagDownloadObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char status[256] = {0};

   /* BDK notifies download is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_download, &iidStack,0,(void **)&ipDiagObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get ip download diag object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Error_Other";
   }
   else
   {
      if (commandErr == USP_ERR_OK)
      {
         /* this means download command went through, 
          * BDK notifies download is completed, go fetch the result */      
         if (strcmp(ipDiagObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,ipDiagObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);

   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      Dev2DownloadPerConnResultObject *connResultObj = NULL;
      int index = 0;
      char outputStr[256] = {0};
      bool dmp_downloadTCP = FALSE;

      /* Check if DMP_DEVICE2_DOWNLOADTCP_1 is defined in the data model */
      if (DM_PRIV_GetNodeFromPath("Device.IP.Diagnostics.DownloadDiagnostics.TCPOpenRequestTime",
                                  NULL, NULL, 0) != NULL)
      {
         dmp_downloadTCP = TRUE;
      }
   
      USP_ARG_Add(output_args, "ROMTime", (char *)(ipDiagObj->ROMTime));
      USP_ARG_Add(output_args, "BOMTime", (char *)(ipDiagObj->BOMTime));
      USP_ARG_Add(output_args, "EOMTime", (char *)(ipDiagObj->EOMTime));
      USP_ARG_AddUnsigned(output_args, "TestBytesReceived", ipDiagObj->testBytesReceived);
      USP_ARG_AddUnsigned(output_args, "TotalBytesReceived", ipDiagObj->totalBytesReceived);
      USP_ARG_AddUnsigned(output_args, "TotalBytesSent", ipDiagObj->totalBytesSent);
      USP_ARG_AddUnsigned(output_args, "PeriodOfFullLoading", ipDiagObj->periodOfFullLoading);

      if (dmp_downloadTCP)
      {
#ifdef DMP_DEVICE2_DOWNLOADTCP_1
         USP_ARG_Add(output_args, "TCPOpenRequestTime", (char *)(ipDiagObj->TCPOpenRequestTime));
         USP_ARG_Add(output_args, "TCPOpenResponseTime", (char *)(ipDiagObj->TCPOpenResponseTime));
#endif
      }
      
      while (cmsObj_getNextFlags_wrapper(mdmoid_dev2_download_per_conn_result, &iidStack,
                                 0,(void **)&connResultObj) == CMSRET_SUCCESS)
      {
         /* the array must be indexed with 1,2,3 ... no gap */
         index++;
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.ROMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->ROMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.BOMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->BOMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.EOMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->EOMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TestBytesReceived", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->testBytesReceived);
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TotalBytesReceived", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->totalBytesReceived);
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TotalBytesSent", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->totalBytesSent);

         if (dmp_downloadTCP)
         {
#ifdef DMP_DEVICE2_DOWNLOADTCP_1
            USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TCPOpenRequestTime", index);
            USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->TCPOpenRequestTime));
            USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TCPOpenResponseTime", index);
            USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->TCPOpenResponseTime));
#endif
         }
         cmsObj_free((void **)&connResultObj);
      }
   } /* command executed */

   if (ipDiagObj != NULL)
   {
      cmsObj_free((void **)&ipDiagObj);
   }
}

void fetchUploadStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpDiagUploadObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char status[256] = {0};

   /* BDK notifies download is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_upload, &iidStack,0,(void **)&ipDiagObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get ip upload diag object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Error_Other";
   }
   else
   {
      if (commandErr == USP_ERR_OK)
      {
         /* this means upload command went through, 
          * BDK notifies upload is completed, go fetch the result */      
         if (strcmp(ipDiagObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,ipDiagObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);

   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      Dev2UploadPerConnResultObject *connResultObj = NULL;
      int index = 0;
      char outputStr[256] = {0};
      bool dmp_uploadTCP = FALSE;

      /* Check if DMP_DEVICE2_UPLOADTCP_1 is defined in the data model */
      if (DM_PRIV_GetNodeFromPath("Device.IP.Diagnostics.UploadDiagnostics.TCPOpenRequestTime",
                                  NULL, NULL, 0) != NULL)
      {
         dmp_uploadTCP = TRUE;
      }

      USP_ARG_Add(output_args, "ROMTime", (char *)(ipDiagObj->ROMTime));
      USP_ARG_Add(output_args, "BOMTime", (char *)(ipDiagObj->BOMTime));
      USP_ARG_Add(output_args, "EOMTime", (char *)(ipDiagObj->EOMTime));
      USP_ARG_AddUnsigned(output_args, "TestBytesSent", ipDiagObj->testBytesSent);
      USP_ARG_AddUnsigned(output_args, "TotalBytesReceived", ipDiagObj->totalBytesReceived);
      USP_ARG_AddUnsigned(output_args, "TotalBytesSent", ipDiagObj->totalBytesSent);

      if (dmp_uploadTCP)
      {
#ifdef DMP_DEVICE2_UPLOADTCP_1
         USP_ARG_Add(output_args, "TCPOpenRequestTime", (char *)(ipDiagObj->TCPOpenRequestTime));
         USP_ARG_Add(output_args, "TCPOpenResponseTime", (char *)(ipDiagObj->TCPOpenResponseTime));
#endif
      }
      
      while (cmsObj_getNextFlags_wrapper(mdmoid_dev2_upload_per_conn_result, &iidStack,
                                 0,(void **)&connResultObj) == CMSRET_SUCCESS)
      {
         /* the array must be indexed with 1,2,3 ... no gap */
         index++;
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.ROMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->ROMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.BOMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->BOMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.EOMTime", index);
         USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->EOMTime));
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TestBytesSent", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->testBytesSent);
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TotalBytesReceived", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->totalBytesReceived);
         USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TotalBytesSent", index);
         USP_ARG_AddUnsigned(output_args, outputStr, connResultObj->totalBytesSent);

         if (dmp_uploadTCP)
         {
#ifdef DMP_DEVICE2_UPLOADTCP_1
            USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TCPOpenRequestTime", index);
            USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->TCPOpenRequestTime));
            USP_SNPRINTF(outputStr, sizeof(outputStr), "PerConnectionResult.{%d}.TCPOpenResponseTime", index);
            USP_ARG_Add(output_args, outputStr, (char *)(connResultObj->TCPOpenResponseTime));
#endif
         }
         cmsObj_free((void **)&connResultObj);
      }
   } /* command executed */

   if (ipDiagObj != NULL)
   {
      cmsObj_free((void **)&ipDiagObj);
   }
}

void fetchUdpechoStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2UDPEchoDiagObject *udpechoObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char status[256] = {0};

   /* BDK notifies udpecho is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_udp_echo_diag, &iidStack,0,(void **)&udpechoObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get ip udpecho diag object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Error_Other";
   }
   else
   {
      if (commandErr == USP_ERR_OK)
      {
         /* this means udpecho command went through, 
          * BDK notifies udpecho is completed, go fetch the result */      
         if (strcmp(udpechoObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,udpechoObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);

   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      USP_ARG_Add(output_args, "IPAddressUsed", (char *)(udpechoObj->IPAddressUsed));
      USP_ARG_AddUnsigned(output_args, "SuccessCount", udpechoObj->successCount);
      USP_ARG_AddUnsigned(output_args, "FailureCount", udpechoObj->failureCount);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTime", udpechoObj->averageResponseTime);
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTime", udpechoObj->minimumResponseTime);
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTime", udpechoObj->maximumResponseTime);
   } /* command executed */

   if (udpechoObj != NULL)
   {
      cmsObj_free((void **)&udpechoObj);
   }
}

void fetchServerSelectionStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpDiagServerSelectionObject* serverSelectionObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char status[256] = {0};

   /* BDK notifies udpecho is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_server_selection, &iidStack,0,(void **)&serverSelectionObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get ip server selection diag object ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status,"Error_Other",sizeof(status)-1);
      err_msg = "Error_Other";
   }
   else
   {
      if (commandErr == USP_ERR_OK)
      {
         /* this means udpecho command went through, 
          * BDK notifies udpecho is completed, go fetch the result */      
         if (strcmp(serverSelectionObj->diagnosticsState,MDMVS_NONE) != 0)
         {
            strncpy(status,serverSelectionObj->diagnosticsState,sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);

   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      USP_ARG_Add(output_args, "FastestHost", (char *)(serverSelectionObj->fastestHost));
      USP_ARG_AddUnsigned(output_args, "MinimumResponseTime", serverSelectionObj->minimumResponseTime);
      USP_ARG_AddUnsigned(output_args, "AverageResponseTime", serverSelectionObj->averageResponseTime);
      USP_ARG_AddUnsigned(output_args, "MaximumResponseTime", serverSelectionObj->maximumResponseTime);
      USP_ARG_Add(output_args, "IPAddressUsed", (char *)(serverSelectionObj->IPAddressUsed));
   } /* command executed */

   if (serverSelectionObj != NULL)
   {
      cmsObj_free((void **)&serverSelectionObj);
   }
}

void fetchIpCapStats(kv_vector_t *output_args, int commandErr, char *err_msg)
{
   int err = USP_ERR_OK;
   Dev2IpDiagIPCapObject *ipCapObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char status[256] = {0};

   /* BDK notifies test is completed, go fetch the result */
   ret = cmsObj_get_wrapper(mdmoid_ip_cap, &iidStack, 0, (void **)&ipCapObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get Dev2IpDiagIPCapObject ret=%d",ret);
      err = USP_ERR_INTERNAL_ERROR;
      strncpy(status, "Error_Other", sizeof(status)-1);
      err_msg = "Error_Other";
   }
   else
   {
      if (commandErr == USP_ERR_OK)
      {
         /* this means obudpst command went through, 
          * BDK notifies obudpst is completed, go fetch the result */      
         if (strcmp(ipCapObj->diagnosticsState, MDMVS_NONE) != 0)
         {
            strncpy(status, ipCapObj->diagnosticsState, sizeof(status)-1);
         }
         else
         {
            err = USP_ERR_INTERNAL_ERROR;         
            strncpy(status,"Error_Other",sizeof(status)-1);
            err_msg = "Status is None";
         }
      }
   }

   /* start adding the output.... */
   USP_ARG_Add(output_args, "Status", status);

   if ((commandErr == USP_ERR_OK) && (err == USP_ERR_OK))
   {
      Dev2IpDiagIPCapIncResObject *incResObj = NULL;
      Dev2IpDiagIPCapModResObject *modResObj = NULL;
      InstanceIdStack iidStack2 = EMPTY_INSTANCE_ID_STACK;
      int index = 0;
      char outputStr[256] = {0};

      USP_ARG_Add(output_args, "BOMTime", (char *)(ipCapObj->BOMTime));
      USP_ARG_Add(output_args, "EOMTime", (char *)(ipCapObj->EOMTime));
      USP_ARG_AddUnsigned(output_args, "TmaxUsed", ipCapObj->tmaxUsed);
      USP_ARG_AddUnsigned(output_args, "TestInterval", ipCapObj->testInterval);
      USP_ARG_Add(output_args, "MaxIPLayerCapacity",
                  ipCapObj->maxIPLayerCapacity);
      USP_ARG_Add(output_args, "TimeOfMax", ipCapObj->timeOfMax);
      USP_ARG_Add(output_args, "MaxETHCapacityNoFCS",
                  ipCapObj->maxETHCapacityNoFCS);
      USP_ARG_Add(output_args, "MaxETHCapacityWithFCS",
                  ipCapObj->maxETHCapacityWithFCS);
      USP_ARG_Add(output_args, "MaxETHCapacityWithFCSVLAN",
                  ipCapObj->maxETHCapacityWithFCSVLAN);
      USP_ARG_Add(output_args, "LossRatioAtMax", ipCapObj->lossRatioAtMax);
      USP_ARG_Add(output_args, "RTTRangeAtMax", ipCapObj->RTTRangeAtMax);
      USP_ARG_Add(output_args, "PDVRangeAtMax", ipCapObj->PDVRangeAtMax);
      USP_ARG_Add(output_args, "MinOnewayDelayAtMax",
                  ipCapObj->minOnewayDelayAtMax);
      USP_ARG_Add(output_args, "ReorderedRatioAtMax",
                  ipCapObj->reorderedRatioAtMax);
      USP_ARG_Add(output_args, "ReplicatedRatioAtMax",
                  ipCapObj->replicatedRatioAtMax);
      USP_ARG_Add(output_args, "InterfaceEthMbpsAtMax",
                  ipCapObj->interfaceEthMbpsAtMax);
      USP_ARG_Add(output_args, "IPLayerCapacitySummary",
                  ipCapObj->IPLayerCapacitySummary);
      USP_ARG_Add(output_args, "LossRatioSummary", ipCapObj->lossRatioSummary);
      USP_ARG_Add(output_args, "RTTRangeSummary", ipCapObj->RTTRangeSummary);
      USP_ARG_Add(output_args, "PDVRangeSummary", ipCapObj->PDVRangeSummary);
      USP_ARG_Add(output_args, "MinOnewayDelaySummary",
                  ipCapObj->minOnewayDelaySummary);
      USP_ARG_Add(output_args, "MinRTTSummary", ipCapObj->minRTTSummary);
      USP_ARG_Add(output_args, "ReorderedRatioSummary",
                  ipCapObj->reorderedRatioSummary);
      USP_ARG_Add(output_args, "ReplicatedRatioSummary",
                  ipCapObj->replicatedRatioSummary);
      USP_ARG_Add(output_args, "InterfaceEthMbpsSummary",
                  ipCapObj->interfaceEthMbpsSummary);
      USP_ARG_AddUnsigned(output_args, "TmaxRTTUsed", ipCapObj->tmaxRTTUsed);
      USP_ARG_AddUnsigned(output_args, "TimestampResolutionUsed",
                          ipCapObj->timestampResolutionUsed);

      while (cmsObj_getNextFlags_wrapper(mdmoid_ip_cap_mod_res, &iidStack2, 0,
                                 (void **)&modResObj) == CMSRET_SUCCESS)
      {
         /* the array must be indexed with 1,2,3 ... no gap */
         index++;
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.MaxIPLayerCapacity", index);
         USP_ARG_Add(output_args, outputStr, modResObj->maxIPLayerCapacity);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.TimeOfMax", index);
         USP_ARG_Add(output_args, outputStr,
                     (char *)(modResObj->timeOfMax));
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.MaxETHCapacityNoFCS", index);
         USP_ARG_Add(output_args, outputStr, modResObj->maxETHCapacityNoFCS);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.MaxETHCapacityWithFCS", index);
         USP_ARG_Add(output_args, outputStr, modResObj->maxETHCapacityWithFCS);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.MaxETHCapacityWithFCSVLAN", index);
         USP_ARG_Add(output_args, outputStr,
                     modResObj->maxETHCapacityWithFCSVLAN);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.LossRatioAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->lossRatioAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.RTTRangeAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->RTTRangeAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.PDVRangeAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->PDVRangeAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.MinOnewayDelayAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->minOnewayDelayAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.ReorderedRatioAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->reorderedRatioAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.ReplicatedRatioAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->replicatedRatioAtMax);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "ModalResult.{%d}.InterfaceEthMbpsAtMax", index);
         USP_ARG_Add(output_args, outputStr, modResObj->interfaceEthMbpsAtMax);

         cmsObj_free((void **)&modResObj);
      }

      index = 0;
      INIT_INSTANCE_ID_STACK(&iidStack2);
      while (cmsObj_getNextFlags_wrapper(mdmoid_ip_cap_inc_res, &iidStack2, 0,
                                 (void **)&incResObj) == CMSRET_SUCCESS)
      {
         /* the array must be indexed with 1,2,3 ... no gap */
         index++;
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.IPLayerCapacity", index);
         USP_ARG_Add(output_args, outputStr, incResObj->IPLayerCapacity);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.TimeOfSubInterval", index);
         USP_ARG_Add(output_args, outputStr,
                     (char *)(incResObj->timeOfSubInterval));
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.LossRatio", index);
         USP_ARG_Add(output_args, outputStr, incResObj->lossRatio);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.RTTRange", index);
         USP_ARG_Add(output_args, outputStr, incResObj->RTTRange);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.PDVRange", index);
         USP_ARG_Add(output_args, outputStr, incResObj->PDVRange);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.MinOnewayDelay", index);
         USP_ARG_Add(output_args, outputStr, incResObj->minOnewayDelay);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.ReorderedRatio", index);
         USP_ARG_Add(output_args, outputStr, incResObj->reorderedRatio);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.ReplicatedRatio", index);
         USP_ARG_Add(output_args, outputStr, incResObj->replicatedRatio);
         USP_SNPRINTF(outputStr, sizeof(outputStr),
                      "IncrementalResult.{%d}.InterfaceEthMbps", index);
         USP_ARG_Add(output_args, outputStr, incResObj->interfaceEthMbps);

         cmsObj_free((void **)&incResObj);
      }
   } /* command executed */

   if (ipCapObj != NULL)
   {
      cmsObj_free((void **)&ipCapObj);
   }
}

int vendorDiagTraceRouteCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipTraceRouteDiagInput input;
   Dev2IpDiagTraceRouteObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;
   
   /* Get all the trace route input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""), sizeof(input.interface)-1);
   strncpy(input.host, USP_ARG_Get(input_args, "Host", ""), sizeof(input.host)-1);
   if (strlen(input.host) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      /* input argument, input name, default, min, max, input value */
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfTries",3,
                                           1,3,&input.numOfTries);
   }
   if (err == USP_ERR_OK)
   {
      USP_ARG_GetUnsignedWithinRange(input_args,"Timeout",5000,1,4294967295,&input.timeout);
   }
   if (err == USP_ERR_OK)
   {   
      USP_ARG_GetUnsignedWithinRange(input_args,"DataBlockSize",38,1,65535,&input.dataSize);
   }
   if (err == USP_ERR_OK)
   {
      USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",0,0,63,&input.DSCP);
   }
   if (err == USP_ERR_OK)
   {
      USP_ARG_GetUnsignedWithinRange(input_args,"MaxHopCount",30,1,64,&input.maxHopCount);
   }
   if (err == USP_ERR_OK)
   {      
      /* we do not support this parameter now, but we can easily support it */
      strncpy(input.protocolVersion, USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"), sizeof(input.protocolVersion)-1);
   }
   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_trace_route, &iidStack,0,(void **)&ipDiagObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get ip diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->diagnosticsState,MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->host,input.host);
         ipDiagObj->numberOfTries = input.numOfTries;
         ipDiagObj->timeout = input.timeout;
         ipDiagObj->dataBlockSize = input.dataSize;
         ipDiagObj->DSCP = input.DSCP;
         ipDiagObj->maxHopCount= input.maxHopCount;
         ret = cmsObj_set(ipDiagObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set ip diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&ipDiagObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the traceroute diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_TRACEROUTE, err, errMsg);
   }
   return (err);   
}

int vendorDiagIpPingCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipPingDiagInput input;
   Dev2IpPingDiagObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;
   
   /* Get all the ping input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""), sizeof(input.interface)-1);
   strncpy(input.host, USP_ARG_Get(input_args, "Host", ""), sizeof(input.host)-1);
   if (strlen(input.host) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      /* input argument, input name, default, min, max, input value */
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfRepetitions",3,
                                           1,4294967295,&input.numOfRepetitions);
   }
   if (err == USP_ERR_OK)
   {
      USP_ARG_GetUnsignedWithinRange(input_args,"Timeout",5000,1,4294967295,&input.timeout);
   }
   if (err == USP_ERR_OK)
   {   
      USP_ARG_GetUnsignedWithinRange(input_args,"DataBlockSize",38,1,65535,&input.dataSize);
   }
   if (err == USP_ERR_OK)
   {
      USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",0,0,63,&input.DSCP);
   }
   if (err == USP_ERR_OK)
   {      
      /* we do not support this parameter now, but we can easily support it */
      strncpy(input.protocolVersion, USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"), sizeof(input.protocolVersion)-1);
   }
   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_dev2_ip_ping_diag, &iidStack,0,(void **)&ipDiagObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get ip diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->diagnosticsState,MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->host,input.host);
         ipDiagObj->numberOfRepetitions = input.numOfRepetitions;
         ipDiagObj->dataBlockSize = input.dataSize;
         ipDiagObj->DSCP = input.DSCP;
         ipDiagObj->timeout= input.timeout;
         ret = cmsObj_set(ipDiagObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set ip diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&ipDiagObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the Ping diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_PING, err, errMsg);
   }
   return (err);
}

int vendorDiagDownloadCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipDownloadDiagInput input;
   Dev2IpDiagDownloadObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;

   /* Get all the Download input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""), sizeof(input.interface)-1);
   strncpy(input.downloadURL, USP_ARG_Get(input_args, "DownloadURL", ""), sizeof(input.downloadURL)-1);
   if (strlen(input.downloadURL) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",0,0,63,&input.DSCP);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"EthernetPriority",0,0,7,&input.ethernetPriority);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestDuration",0,0,999,&input.timeBasedTestDuration);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestMeasurementInterval",0,0,999,&input.timeBasedTestMeasurementInterval);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestMeasurementOffset",0,0,255,&input.timeBasedTestMeasurementOffset);
   }
   if (err == USP_ERR_OK)
   {      
      /* we do not support this parameter now, but we can easily support it */
      strncpy(input.protocolVersion, USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"), sizeof(input.protocolVersion)-1);
   }
   if (err == USP_ERR_OK)
   {   
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfConnections",1,1,4294967295,&input.numberOfConnections);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetBool(input_args, "EnablePerConnectionResults", 0, &input.enablePerConnectionResults);
   }

   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_download, &iidStack,0,(void **)&ipDiagObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get ip diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->diagnosticsState,MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->downloadURL,input.downloadURL);
         ipDiagObj->DSCP = input.DSCP;
         ipDiagObj->ethernetPriority = input.ethernetPriority;
         ipDiagObj->enablePerConnectionResults = input.enablePerConnectionResults;
         ipDiagObj->numberOfConnections= input.numberOfConnections;
         ret = cmsObj_set(ipDiagObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set ip diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&ipDiagObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the download diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_DOWNLOAD, err, errMsg);
   }
   return (err);   
}

int vendorDiagUploadCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipUploadDiagInput input;
   Dev2IpDiagUploadObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;

   /* Get all the Download input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""), sizeof(input.interface)-1);
   strncpy(input.uploadURL, USP_ARG_Get(input_args, "UploadURL", ""), sizeof(input.uploadURL)-1);
   if (strlen(input.uploadURL) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",0,0,63,&input.DSCP);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"EthernetPriority",0,0,7,&input.ethernetPriority);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsigned(input_args,"TestFileLength",0,&input.testFileLength);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestDuration",0,0,999,&input.timeBasedTestDuration);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestMeasurementInterval",0,0,999,&input.timeBasedTestMeasurementInterval);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"TimeBasedTestMeasurementOffset",0,0,255,&input.timeBasedTestMeasurementOffset);
   }
   if (err == USP_ERR_OK)
   {      
      /* we do not support this parameter now, but we can easily support it */
      strncpy(input.protocolVersion, USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"), sizeof(input.protocolVersion)-1);
   }
   if (err == USP_ERR_OK)
   {   
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfConnections",1,1,4294967295,&input.numberOfConnections);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetBool(input_args, "EnablePerConnectionResults", 0, &input.enablePerConnectionResults);
   }

   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_upload, &iidStack,0,(void **)&ipDiagObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get ip diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->diagnosticsState,MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->uploadURL,input.uploadURL);
         ipDiagObj->DSCP = input.DSCP;
         ipDiagObj->ethernetPriority = input.ethernetPriority;
         ipDiagObj->testFileLength = input.testFileLength;
         ipDiagObj->enablePerConnectionResults = input.enablePerConnectionResults;
         ipDiagObj->numberOfConnections= input.numberOfConnections;
         ret = cmsObj_set(ipDiagObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set ip diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&ipDiagObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the upload diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_UPLOAD, err, errMsg);
   }
   return (err);   
}

int vendorDiagUdpechoCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipUdpechoDiagInput input;
   Dev2UDPEchoDiagObject *ipDiagObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;

   /* Get all the Download input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""),
           sizeof(input.interface)-1);
   strncpy(input.host, USP_ARG_Get(input_args, "Host", ""),
           sizeof(input.host)-1);
   if (strlen(input.host) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"Port",
                                           1,1,65535,&input.port);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfRepetitions",
                                     1,1,4294967295,&input.numberOfRepetitions);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"Timeout",
                                           1,1,4294967295,&input.timeout);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"DataBlockSize",
                                           24,1,65535,&input.dataBlockSize);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",
                                           0,0,63,&input.DSCP);
   }
   if (err == USP_ERR_OK)
   {      
      strncpy(input.protocolVersion,
              USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"),
              sizeof(input.protocolVersion)-1);
      if (strlen(input.protocolVersion) && 
          !strcmp(input.protocolVersion, MDMVS_IPV6))
      {
         /* IPv6 is not supported now */
         err = USP_ERR_INVALID_VALUE;
      }
   }
   if (err == USP_ERR_OK)
   {   
      err = USP_ARG_GetUnsignedWithinRange(input_args,"InterTransmissionTime",
                                     1000,1,65535,&input.interTransmissionTime);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetBool(input_args, "EnableIndividualPacketResults",
                            0, &input.enableIndividualPacketResults);
   }

   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_udp_echo_diag, &iidStack,0,(void **)&ipDiagObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get udpecho diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->diagnosticsState,
                                     MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(ipDiagObj->host,input.host);
         ipDiagObj->port = input.port;
         ipDiagObj->numberOfRepetitions = input.numberOfRepetitions;
         ipDiagObj->timeout = input.timeout;
         ipDiagObj->dataBlockSize = input.dataBlockSize;
         ipDiagObj->DSCP = input.DSCP;
         ipDiagObj->interTransmissionTime = input.interTransmissionTime;
         ipDiagObj->enableIndividualPacketResults = input.enableIndividualPacketResults;
         ret = cmsObj_set(ipDiagObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set udpecho diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&ipDiagObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the upload diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_UDPECHO, err, errMsg);
   }
   return (err);   
}

int vendorDiagServerSelectionCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipServerSelectionDiagInput input;
   Dev2IpDiagServerSelectionObject* serverSelectionObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;

   /* Get all the server selection input arguments */
   strncpy(input.interface, USP_ARG_Get(input_args, "Interface", ""),
           sizeof(input.interface)-1);
   strncpy(input.hostList, USP_ARG_Get(input_args, "HostList", ""),
           sizeof(input.hostList)-1);
   if (strlen(input.hostList) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"NumberOfRepetitions",
                                     1,1,4294967295,&input.numberOfRepetitions);
   }
   if (err == USP_ERR_OK)
   {
      err = USP_ARG_GetUnsignedWithinRange(input_args,"Timeout",
                                           1,1,4294967295,&input.timeout);
   }
   if (err == USP_ERR_OK)
   {      
      strncpy(input.protocolVersion,
              USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"),
              sizeof(input.protocolVersion)-1);
      if (strlen(input.protocolVersion) && 
          !strcmp(input.protocolVersion, MDMVS_IPV6))
      {
         /* IPv6 is not supported now */
         err = USP_ERR_INVALID_VALUE;
      }
   }

   if (err == USP_ERR_OK)
   {      
      strncpy(input.protocol,
              USP_ARG_Get(input_args, "Protocol", "ICMP"),
              sizeof(input.protocol)-1);
      if (strlen(input.protocol))
      {  
          if (strcmp(input.protocol, MDMVS_ICMP) &&
              strcmp(input.protocol, MDMVS_UDP_ECHO))
          {
             err = USP_ERR_INVALID_VALUE;
          }
      }
      else
         err = USP_ERR_INVALID_VALUE;
   }

   if (err == USP_ERR_OK)
   {
      ret = cmsObj_get_wrapper(mdmoid_dev2_ip_diag_server_selection, &iidStack,0,(void **)&serverSelectionObj);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot get server selection diag object ret=%d",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      else
      {
         REPLACE_STRING_IF_NOT_EQUAL(serverSelectionObj->diagnosticsState,
                                     MDMVS_REQUESTED);
         REPLACE_STRING_IF_NOT_EQUAL(serverSelectionObj->interface,input.interface);
         REPLACE_STRING_IF_NOT_EQUAL(serverSelectionObj->hostList,input.hostList);
         REPLACE_STRING_IF_NOT_EQUAL(serverSelectionObj->protocol,input.protocol);
         REPLACE_STRING_IF_NOT_EQUAL(serverSelectionObj->protocolVersion,input.protocolVersion);

         serverSelectionObj->numberOfRepetitions = input.numberOfRepetitions;
         serverSelectionObj->timeout = input.timeout;
         ret = cmsObj_set(serverSelectionObj, &iidStack);
         if (ret != CMSRET_SUCCESS)
         {
            bcmuLog_error("Cannot set udpecho diag object ret=%d",ret);
            err = USP_ERR_COMMAND_FAILURE;
         }
         cmsObj_free((void **)&serverSelectionObj);
         /* everything is set, we wait for the diag complete from BDK and continue there */
         /* we should probably save the input parameters as well for async persistent? */
      }
   }
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the server selection diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_SEVERSELECTION, err, errMsg);
   }
   return (err);   
}

int vendorIpLayerCapCb(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   char *errMsg = NULL;
   ipLayerCapInput input;
   Dev2IpDiagIPCapObject *ipCapObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   memset(&input,0,sizeof(input));
   input.requestInstance = instance;

   /* Get all the tr471 input arguments */
   /* mandatory parameters */
   strncpy(input.role, USP_ARG_Get(input_args,"Role",""), sizeof(input.role)-1);
   if (strlen(input.role) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }
   strncpy(input.serverList, USP_ARG_Get(input_args,"ServerList",""), sizeof(input.serverList)-1);
   if (strlen(input.serverList) == 0)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }
   
   /* optional parameters */
   err = USP_ARG_GetUnsignedWithinRange(input_args, "FlowCount", 0, 0, 65535,
                                        &input.flowCount);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "MaximumFlows", 0, 0, 65535,
                                        &input.maximumFlows);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   USP_ARG_GetBool(input_args, "AuthenticationEnabled", 0,
                   &input.authenticationEnabled);
                   
   strncpy(input.authenticationCode, USP_ARG_Get(input_args,"AuthenticationCode",""), sizeof(input.authenticationCode)-1);
   strncpy(input.authenticationAlias, USP_ARG_Get(input_args,"AuthenticationAlias",""), sizeof(input.authenticationAlias)-1);
   strncpy(input.authenticationKeyFileLocation, USP_ARG_Get(input_args,"AuthenticationKeyFileLocation",""), sizeof(input.authenticationKeyFileLocation)-1);
   
   USP_ARG_GetBool(input_args, "LocalInterfaceRateIncluded", 0,
                   &input.localInterfaceRateIncluded);

   err = USP_ARG_GetUnsignedWithinRange(input_args, "RetryThresh", 5, 0, 65535,
                                        &input.retryThresh);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "MTU", 1500, 0, 65535,
                                        &input.MTU);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "MaximumTestBandwidth", 0, 0, 4294967295U,
                                        &input.maximumTestBandwidth);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "StartSendingRateIndex", 0, 0, 65535,
                                        &input.startSendingRateIndex);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   strncpy(input.rateAdjAlgorithm, USP_ARG_Get(input_args, "RateAdjAlgorithm", "B"), sizeof(input.rateAdjAlgorithm)-1);

   USP_ARG_GetBool(input_args, "ReordDupIgnoreEnable", 1, &input.reordDupIgnoreEnable);

   USP_ARG_GetBool(input_args, "JumboFramesPermitted", 0,
                   &input.jumboFramesPermitted);
   err = USP_ARG_GetUnsignedWithinRange(input_args,"DSCP",0,0,63,&input.DSCP);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   strncpy(input.protocolVersion,
           USP_ARG_Get(input_args, "ProtocolVersion", "IPv4"),
           sizeof(input.protocolVersion)-1);

   strncpy(input.UDPPayloadContent,
           USP_ARG_Get(input_args, "UDPPayloadContent", "zeroes"),
           sizeof(input.UDPPayloadContent)-1);

   strncpy(input.testType, USP_ARG_Get(input_args, "TestType", "Search"),
           sizeof(input.testType)-1);

   USP_ARG_GetBool(input_args, "IPDVEnable", 0, &input.IPDVEnable);
   USP_ARG_GetBool(input_args, "IPRREnable", 0, &input.IPRREnable);

   err = USP_ARG_GetUnsignedWithinRange(input_args, "StartSendingRate", 500,
                                        500, 10000000, &input.startSendingRate);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "NumberTestSubIntervals",10,
                                        1, 100, &input.numberTestSubIntervals);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args,
                                   "NumberFirstModeTestSubIntervals", 0, 0, 100,
                                   &input.numberFirstModeTestSubIntervals);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "TestSubInterval", 1000,
                                        100, 6000, &input.testSubInterval);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "StatusFeedbackInterval",
                                     50, 5, 250, &input.statusFeedbackInterval);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "SeqErrThresh", 10, 0, 100,
                                        &input.seqErrThresh);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "LowerThresh", 30, 5, 250,
                                        &input.lowerThresh);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "UpperThresh", 90, 5, 250,
                                        &input.upperThresh);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "HighSpeedDelta", 10, 2,
                                        65535, &input.highSpeedDelta);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   err = USP_ARG_GetUnsignedWithinRange(input_args, "SlowAdjThresh", 3, 2,
                                        65535, &input.slowAdjThresh);
   if (err != USP_ERR_OK)
   {
      err = USP_ERR_INVALID_VALUE;
      goto out;
   }

   ret = cmsObj_get_wrapper(mdmoid_ip_cap, &iidStack, 0, (void **)&ipCapObj);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Cannot get Dev2IpDiagIPCapObject ret<%d>", ret);
      err = USP_ERR_COMMAND_FAILURE;
   }
   else
   {
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->diagnosticsState,MDMVS_REQUESTED);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->role, input.role);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->serverList, input.serverList);
      ipCapObj->flowCount = input.flowCount;
      ipCapObj->maximumFlows = input.maximumFlows;
      ipCapObj->authenticationEnabled = input.authenticationEnabled;
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->authenticationCode, input.authenticationCode);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->authenticationAlias, input.authenticationAlias);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->authenticationKeyFileLocation, input.authenticationKeyFileLocation);
      ipCapObj->localInterfaceRateIncluded = input.localInterfaceRateIncluded;
      ipCapObj->retryThresh = input.retryThresh;
      ipCapObj->MTU = input.MTU;
      ipCapObj->maximumTestBandwidth = input.maximumTestBandwidth;
      ipCapObj->startSendingRateIndex = input.startSendingRateIndex;
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->rateAdjAlgorithm, input.rateAdjAlgorithm);
      ipCapObj->reordDupIgnoreEnable = input.reordDupIgnoreEnable;
      ipCapObj->jumboFramesPermitted = input.jumboFramesPermitted;
      ipCapObj->DSCP = input.DSCP;
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->protocolVersion,
                                  input.protocolVersion);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->UDPPayloadContent,
                                  input.UDPPayloadContent);
      REPLACE_STRING_IF_NOT_EQUAL(ipCapObj->testType, input.testType);
      ipCapObj->IPDVEnable = input.IPDVEnable;
      ipCapObj->IPRREnable = input.IPRREnable;
      ipCapObj->startSendingRate = input.startSendingRate;
      ipCapObj->numberTestSubIntervals = input.numberTestSubIntervals;
      ipCapObj->numberFirstModeTestSubIntervals = input.numberFirstModeTestSubIntervals;
      ipCapObj->testSubInterval = input.testSubInterval;
      ipCapObj->statusFeedbackInterval = input.statusFeedbackInterval;
      ipCapObj->seqErrThresh = input.seqErrThresh;
      ipCapObj->lowerThresh = input.lowerThresh;
      ipCapObj->upperThresh = input.upperThresh;
      ipCapObj->highSpeedDelta = input.highSpeedDelta;
      ipCapObj->slowAdjThresh = input.slowAdjThresh;

      /* initialize non-used parameters to satisfy the range */
      ipCapObj->UDPPayloadMin = 1000;
      ipCapObj->UDPPayloadMax = 1472;
      ipCapObj->portMin = 49152;
      ipCapObj->portMax = 49153;

      ret = cmsObj_set(ipCapObj, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         bcmuLog_error("Cannot set Dev2IpDiagIPCapObject ret<%d>",ret);
         err = USP_ERR_COMMAND_FAILURE;
      }
      cmsObj_free((void **)&ipCapObj);
      /* everything is set, we wait for the diag complete from BDK and continue there */
      /* we should probably save the input parameters as well for async persistent? */
   }

out:
   if (err != USP_ERR_OK)
   {
      /* so when we get here, the upload diagnostics never get started, we need to create some 
       * output for this situation and signal complete */
      sendIpDiagOutput(DIAG_IP_LAYERCAPACITY, err, errMsg);
   }
   return (err);   
}

