/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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
#ifdef DMP_X_BROADCOM_COM_PPTPNS_2
#include "cms_core.h"
#include "cms_dal.h"
#include "cms_util.h"
#include "dal.h"
#include "dal_wan.h"
#include "rut2_pptpns.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PS_BUF_STR_LEN  512

/* Client info file paths - must match pptpmanager.c */
#define PPTPD_CLIENT_INFO_FILE  "/var/run/pptpd_clients"
#define LINE_BUF_STR_LEN  128
#define DAL_PPTPNS_CLIENT_BUF_SIZE  4096

CmsRet dalPptpNsCfg(PPTPNS pptpns)
{
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2PppInterfaceObject *pppIntfObj=NULL;
   Dev2PppInterfacePptpNsObject *pptpNsCfg = NULL;
   UBOOL8 found = FALSE; 
   
   while (!found &&
          (cmsObj_getNextFlags(MDMOID_DEV2_PPP_INTERFACE, &iidStack,
                               OGF_NO_VALUE_UPDATE,
                               (void **)&pppIntfObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(pppIntfObj->name, "PptpNs"))
      {
         InstanceIdStack pptpNsIidStack = EMPTY_INSTANCE_ID_STACK;
               
         if ((ret = cmsObj_getNextInSubTree(MDMOID_DEV2_PPP_INTERFACE_PPTP_NS, &iidStack, 
                                             &pptpNsIidStack, (void **) &pptpNsCfg)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to get pptpNsCfg, error=%d", ret);
            cmsObj_free((void **)&pppIntfObj);
            return ret;
         }
         
         found = TRUE;
         cmsLog_debug("pptpns object found");          
                      
         if (pptpNsCfg)
         {
            if (cmsUtl_strncmp(pptpns.enablepptpns, "1", 1) == 0)
            {
               pptpNsCfg->enable = TRUE;
               CMSMEM_REPLACE_STRING(pptpNsCfg->pptpnsName, pptpns.pptpnsname);
               CMSMEM_REPLACE_STRING(pptpNsCfg->pptpnsLocalIp, pptpns.pptpnslocalip);
               CMSMEM_REPLACE_STRING(pptpNsCfg->peerSatrtIp, pptpns.peerstartip);
               CMSMEM_REPLACE_STRING(pptpNsCfg->peerEndIp, pptpns.peerendip);
               CMSMEM_REPLACE_STRING(pptpNsCfg->username, pptpns.pptpnsusername);
               CMSMEM_REPLACE_STRING(pptpNsCfg->password, pptpns.pptpnspassword);
               if (cmsUtl_strncmp(pptpns.enablechap, "1", 1) == 0) 
                  pptpNsCfg->enableCHAP = TRUE;
               else 
                  pptpNsCfg->enableCHAP = FALSE;
                  
               if (cmsUtl_strncmp(pptpns.enablepap, "1", 1) == 0) 
                  pptpNsCfg->enablePAP = TRUE;
               else 
                  pptpNsCfg->enablePAP = FALSE;   
                  
               if (cmsUtl_strncmp(pptpns.enablemschap, "1", 1) == 0) 
                  pptpNsCfg->enableMSCHAP = TRUE;
               else 
                  pptpNsCfg->enableMSCHAP = FALSE;     
                  
               if (cmsUtl_strncmp(pptpns.enablemschapv2, "1", 1) == 0) 
                  pptpNsCfg->enableMSCHAPv2 = TRUE;
               else 
                  pptpNsCfg->enableMSCHAPv2 = FALSE;  
                  
               if (cmsUtl_strncmp(pptpns.enabledebugpptpns, "1", 1) == 0) 
                  pptpNsCfg->enableDebugPptpns = TRUE;
               else 
                  pptpNsCfg->enableDebugPptpns = FALSE;  
            }
            else
            {
               pptpNsCfg->enable = FALSE;
            }

            ret = cmsObj_set(pptpNsCfg, &iidStack);
            cmsObj_free((void **) &pptpNsCfg);
         }
      }
      else
      {
         cmsObj_free((void **)&pppIntfObj);
      }
   }
   
   if (found)
      cmsObj_free((void **)&pppIntfObj);
   else
   {
      /* Add PPP interface instance*/
      cmsLog_debug("Create new pptpns object");  
       
      if ((ret = cmsObj_addInstance(MDMOID_DEV2_PPP_INTERFACE, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to add PPP intf Instance, ret = %d", ret);
         return ret;
      } 
    
      /* Get PPP interface object */
      if ((ret = cmsObj_get(MDMOID_DEV2_PPP_INTERFACE, &iidStack, 0, (void **) &pppIntfObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get pppIntfObj, ret = %d", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_PPP_INTERFACE, &iidStack);
         return ret;
      }
   
      if ((ret = cmsObj_get(MDMOID_DEV2_PPP_INTERFACE_PPTP_NS, &iidStack, 0, (void **) &pptpNsCfg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2PppInterfacePptpNsObject, ret=%d", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_PPP_INTERFACE_PPTP_NS, &iidStack);
         cmsObj_free((void **) &pppIntfObj);   
         return ret;
      }

      pppIntfObj->enable = TRUE;

      /* fill in service name */
      CMSMEM_REPLACE_STRING(pppIntfObj->name, "PptpNs");   /* todo. just assign some thing for now */

      /* Set and Activate PPP interface */
      if ((ret = cmsObj_set(pppIntfObj, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Set pppIntf failed , ret = %d", ret);
      }
      cmsObj_free((void **) &pppIntfObj);

      if (cmsUtl_strncmp(pptpns.enablepptpns, "1", 1) == 0)
      {
         pptpNsCfg->enable = TRUE;
         CMSMEM_REPLACE_STRING(pptpNsCfg->pptpnsName, pptpns.pptpnsname);
         CMSMEM_REPLACE_STRING(pptpNsCfg->pptpnsLocalIp, pptpns.pptpnslocalip);
         CMSMEM_REPLACE_STRING(pptpNsCfg->peerSatrtIp, pptpns.peerstartip);
         CMSMEM_REPLACE_STRING(pptpNsCfg->peerEndIp, pptpns.peerendip);
         CMSMEM_REPLACE_STRING(pptpNsCfg->username, pptpns.pptpnsusername);
         CMSMEM_REPLACE_STRING(pptpNsCfg->password, pptpns.pptpnspassword);       
           
         if (cmsUtl_strncmp(pptpns.enablechap, "1", 1) == 0) 
            pptpNsCfg->enableCHAP = TRUE;
         else 
            pptpNsCfg->enableCHAP = FALSE;
                  
         if (cmsUtl_strncmp(pptpns.enablepap, "1", 1) == 0) 
            pptpNsCfg->enablePAP = TRUE;
         else 
            pptpNsCfg->enablePAP = FALSE;   
                  
         if (cmsUtl_strncmp(pptpns.enablemschap, "1", 1) == 0) 
            pptpNsCfg->enableMSCHAP = TRUE;
         else 
            pptpNsCfg->enableMSCHAP = FALSE;     
                  
         if (cmsUtl_strncmp(pptpns.enablemschapv2, "1", 1) == 0) 
            pptpNsCfg->enableMSCHAPv2 = TRUE;
         else 
            pptpNsCfg->enableMSCHAPv2 = FALSE;  
                  
         if (cmsUtl_strncmp(pptpns.enabledebugpptpns, "1", 1) == 0) 
            pptpNsCfg->enableDebugPptpns = TRUE;
         else 
            pptpNsCfg->enableDebugPptpns = FALSE;  
      }
      else
      {
         pptpNsCfg->enable = FALSE;
      }

      ret = cmsObj_set(pptpNsCfg, &iidStack);
      cmsObj_free((void **) &pptpNsCfg);
   }

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set Dev2PppInterfacePptpNsObject, ret = %d", ret);
   }
   
   return ret;
}

CmsRet dalGetPptpNsInfo(char *info)
{
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2PppInterfaceObject *pppIntfObj = NULL;
   Dev2PppInterfacePptpNsObject *pptpNsCfg = NULL;
   UBOOL8 found = FALSE;
   
   if(info == NULL)
   {
      return CMSRET_INVALID_PARAM_TYPE;
   }
   else
   {
      cmsUtl_strcpy(info, "0|||||||1|1|1|1|1"); //set default value to info string
   }
   
   /* Look thru  all l interfaces and check for the lowerlayer matches with
   * the layer 2 interface (vlantermation here).  
   */
   
   while (!found &&
          (cmsObj_getNextFlags(MDMOID_DEV2_PPP_INTERFACE, &iidStack,
                               OGF_NO_VALUE_UPDATE,
                               (void **)&pppIntfObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(pppIntfObj->name, "PptpNs"))
      {
         InstanceIdStack pptpNsIidStack = EMPTY_INSTANCE_ID_STACK;
               
         if ((ret = cmsObj_getNextInSubTree(MDMOID_DEV2_PPP_INTERFACE_PPTP_NS, &iidStack, 
                                             &pptpNsIidStack, (void **) &pptpNsCfg)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to get pptpNsCfg, error=%d", ret);
            cmsObj_free((void **)&pppIntfObj);
            return ret;
         }

         found = TRUE;

         if (pptpNsCfg)
         {
             snprintf(info, BUFLEN_128, "%d|%s|%s|%s|%s|%s|%s|%d|%d|%d|%d|%d", 
             pptpNsCfg->enable, pptpNsCfg->pptpnsName, 
             pptpNsCfg->pptpnsLocalIp, pptpNsCfg->peerSatrtIp, pptpNsCfg->peerEndIp,
             pptpNsCfg->username, pptpNsCfg->password,
             pptpNsCfg->enableCHAP, pptpNsCfg->enablePAP, pptpNsCfg->enableMSCHAP, 
             pptpNsCfg->enableMSCHAPv2, pptpNsCfg->enableDebugPptpns);
             cmsObj_free((void **) &pptpNsCfg);
         }
      }
      cmsObj_free((void **)&pppIntfObj);
   }
   
   return ret;
}

/**
 * Get PPTP NS client list.
 * 
 * @param info (OUT) Buffer to store client list. 
 *        Caller must provide buffer of at least DAL_PPTPNS_CLIENT_BUF_SIZE bytes.
 *        Output format: "count|mac1|src1|remote1|local1|mac2|src2|remote2|local2|..."
 * @return CmsRet
 */
CmsRet dalGetPptpNsClientList(char *info)
{
   FILE *fp;
   char line[512];
   int count = 0;
   size_t offset = 0;
   const size_t countReserve = 16;
   char pptpnsLocalIp[BUFLEN_32] = "192.168.50.1";
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2PppInterfaceObject *pppIntfObj = NULL;
   Dev2PppInterfacePptpNsObject *pptpNsCfg = NULL;
   UBOOL8 found = FALSE;
   
   if (info == NULL) {
      return CMSRET_INVALID_PARAM_TYPE;
   }
   
   /* Default: no clients */
   cmsUtl_strcpy(info, "0");

   /* Retrieve pptpnsLocalIp from MDM */
   while (!found &&
          (cmsObj_getNextFlags(MDMOID_DEV2_PPP_INTERFACE, &iidStack,
                               OGF_NO_VALUE_UPDATE,
                               (void **)&pppIntfObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(pppIntfObj->name, "PptpNs"))
      {
         InstanceIdStack pptpNsIidStack = EMPTY_INSTANCE_ID_STACK;
               
         if (cmsObj_getNextInSubTree(MDMOID_DEV2_PPP_INTERFACE_PPTP_NS, &iidStack, 
                                             &pptpNsIidStack, (void **) &pptpNsCfg) == CMSRET_SUCCESS)
         {
            if (pptpNsCfg && pptpNsCfg->pptpnsLocalIp)
            {
               cmsUtl_strncpy(pptpnsLocalIp, pptpNsCfg->pptpnsLocalIp, sizeof(pptpnsLocalIp));
            }
            cmsObj_free((void **) &pptpNsCfg);
            pptpNsCfg = NULL;
         }
         found = TRUE;
      }
      cmsObj_free((void **)&pppIntfObj);
   }
   
   /* Execute accel-cmd show sessions, redirect stderr to suppress connection error logs when daemon is stopped */
   fp = popen("accel-cmd show sessions 2> /dev/null", "r");
   if (!fp) {
      return CMSRET_SUCCESS;
   }
   
   /* Parse output line by line on-the-fly */
   offset = countReserve;
   
   while (fgets(line, sizeof(line), fp)) {
      /* Remove newline */
      line[strcspn(line, "\r\n")] = 0;
      
      /* Look for pptp session lines - skip header and separator lines */
      if (strstr(line, "pptp") && !strstr(line, "ifname") && !strstr(line, "---")) {
         /* Parse table format: pptp0  | admin    | 192.168.3.2 | 192.168.50.2 | pptp |      | active | 00:07:56 */
         char *ifname = NULL, *username = NULL, *calling_sid = NULL, *tunnel_ip = NULL;
         char *token, *saveptr;
         char line_copy[512];
         
         cmsUtl_strncpy(line_copy, line, sizeof(line_copy));
         
         /* Split by | and trim spaces */
         token = strtok_r(line_copy, "|", &saveptr);
         if (token) {
            /* Trim spaces */
            while (*token == ' ') token++;
            char *end = token + strlen(token) - 1;
            while (end > token && *end == ' ') *end-- = '\0';
            ifname = token;
         }
         
         token = strtok_r(NULL, "|", &saveptr);
         if (token) {
            while (*token == ' ') token++;
            char *end = token + strlen(token) - 1;
            while (end > token && *end == ' ') *end-- = '\0';
            username = token;
         }
         
         token = strtok_r(NULL, "|", &saveptr);
         if (token) {
            while (*token == ' ') token++;
            char *end = token + strlen(token) - 1;
            while (end > token && *end == ' ') *end-- = '\0';
            calling_sid = token;
         }
         
         token = strtok_r(NULL, "|", &saveptr);
         if (token) {
            while (*token == ' ') token++;
            char *end = token + strlen(token) - 1;
            while (end > token && *end == ' ') *end-- = '\0';
            tunnel_ip = token;
         }
         
         if (ifname && username && calling_sid && tunnel_ip) {
            /* Format expected by frontend: |mac|source_ip|tunnel_ip|server_ip */
            int written = snprintf(info + offset, DAL_PPTPNS_CLIENT_BUF_SIZE - offset,
                                   "|%s|%s|%s|%s",
                                   "N/A",        /* MAC not available */
                                   calling_sid,  /* source IP (calling-sid) */
                                   tunnel_ip,    /* tunnel IP */
                                   pptpnsLocalIp); /* server IP */
            
            if (written > 0 && (size_t)written < DAL_PPTPNS_CLIENT_BUF_SIZE - offset) {
               offset += written;
               count++;
            } else {
               break; /* Buffer full */
            }
         }
      }
   }
   pclose(fp);
   
   /* Format final result */
   char countStr[16];
   int countLen = snprintf(countStr, sizeof(countStr), "%d", count);
   
   if (count == 0) {
      cmsUtl_strcpy(info, "0");
   } else {
      /* Move client data to make room for count */
      memmove(info + countLen, info + countReserve, offset - countReserve + 1);
      memcpy(info, countStr, countLen);
   }
   
   return CMSRET_SUCCESS;
}

#endif /* DMP_X_BROADCOM_COM_PPTPNS_2 */
