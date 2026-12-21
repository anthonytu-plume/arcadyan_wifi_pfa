/***********************************************************************
 *
 *  Copyright (c) 2005-2021  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard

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
#ifdef SUPPORT_VXLAN_TUNNEL_TR181

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "cms.h"
#include "httpd.h"
#include "cgi_cmd.h"
#include "cgi_main.h"
#include "secapi.h"
#include "syscall.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "qdm_intf.h"
#include "cgi2_vxlan.h"

CmsRet dalVxlan_get_intf_ipAddr_dev2(char *ifname, char *ipaddr)
{
    CmsRet ret = CMSRET_SUCCESS;
    Dev2IpInterfaceObject *ipIntfObj=NULL;
    Dev2Ipv4AddressObject *ipv4AddrObj=NULL;
    Dev2Ipv6AddressObject *ipv6AddrObj=NULL;
    InstanceIdStack iidStackIpIf = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidStackIpAddress = EMPTY_INSTANCE_ID_STACK;
    UBOOL8 ipFound = FALSE;
    UBOOL8 ifFound = FALSE;

    while (!ifFound &&
            cmsObj_getNext(MDMOID_DEV2_IP_INTERFACE, &iidStackIpIf,
                          (void **) &ipIntfObj) == CMSRET_SUCCESS )
    {
        if (!cmsUtl_strcmp(ipIntfObj->name, ifname))
        {
            ifFound = TRUE;

            INIT_INSTANCE_ID_STACK(&iidStackIpAddress);
            while (!ipFound &&
                    cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_IPV4_ADDRESS,
                                                &iidStackIpIf,
                                                &iidStackIpAddress,
                                                OGF_NO_VALUE_UPDATE,
                                                (void **) &ipv4AddrObj) == CMSRET_SUCCESS)
            {
                if (cmsUtl_isValidIpAddress(AF_INET, ipv4AddrObj->IPAddress) == TRUE)
                {
                    cmsUtl_strncpy(ipaddr, ipv4AddrObj->IPAddress, CMS_IPADDR_LENGTH);
                    ipFound = TRUE;
                }

                cmsObj_free((void **) &ipv4AddrObj);
            }
           

            INIT_INSTANCE_ID_STACK(&iidStackIpAddress);
            while (!ipFound &&
                    cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_IPV6_ADDRESS,
                                                &iidStackIpIf,
                                                &iidStackIpAddress,
                                                OGF_NO_VALUE_UPDATE,
                                                (void **) &ipv6AddrObj) == CMSRET_SUCCESS)
            {
                if (cmsUtl_isValidIpAddress(AF_INET6, ipv6AddrObj->IPAddress) == TRUE)
                {
                   cmsUtl_strncpy(ipaddr, ipv6AddrObj->IPAddress, CMS_IPADDR_LENGTH);
                   ipFound = TRUE;
                }
                
                cmsObj_free((void **) &ipv6AddrObj);
            }
        }

        cmsObj_free((void **) &ipIntfObj);
    }

    return ret;
}

void fillVxlanInfo_dev2(FILE *fs)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackChild = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelObject *tunnelObj = NULL;
   Dev2VxlanTunnelInterfaceObject *intfObj = NULL;
   UBOOL8 found_if = FALSE;
   char wanIfname[CMS_IFNAME_LENGTH]={0};
   char ipaddr[CMS_IPADDR_LENGTH] = {0};

   while (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL, &iidStack,
                          (void **) &tunnelObj) == CMSRET_SUCCESS )
   {
      found_if = FALSE;
      fprintf(fs, "   <tr>\n");
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->alias);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->remoteEndpoints);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->deliveryHeaderProtocol);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->sourcePort);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->remotePort);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->keepAlivePolicy);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->keepAliveTimeout);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->keepAliveThreshold);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->connectedRemoteEndpoint);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->defaultDSCPMark);
      fprintf(fs, "      <td align='center'><input type='button' onClick='addIfClick(\"%s\",\"%s\")', value='&nbsp;addIf&nbsp;'\n></td>\n",
                         tunnelObj->alias,  tunnelObj->deliveryHeaderProtocol);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE, &iidStack, &iidStackChild,
                 OGF_NO_VALUE_UPDATE, (void **)&intfObj) == CMSRET_SUCCESS)
      {
         if (found_if == TRUE)
         {
            fprintf(fs, "<td class='hd' colspan='11'/td>\n");
         }

         fprintf(fs, "<td>%s</td>\n", intfObj->name);
         fprintf(fs, "<td>%d</td>\n", intfObj->VNI);

         if (intfObj->X_BROADCOM_COM_L2_Mode)
         {
            fprintf(fs, "<td>(L2 Mode)</td>\n");
         }
         else
         {
            dalVxlan_get_intf_ipAddr_dev2(intfObj->name, ipaddr);
            fprintf(fs, "<td>%s</td>\n", ipaddr);
         }


         if (qdmIntf_fullPathToIntfnameLocked_dev2(intfObj->lowerLayers, wanIfname) != CMSRET_SUCCESS)
         {
            cmsLog_error("qdmIntf_fullPathToIntfnameLocked_dev2 failed. lowerLayers=%s",
                             intfObj->lowerLayers);
         }
         fprintf(fs, "<td>%s</td>\n", wanIfname);

         if (cmsUtl_strcmp(tunnelObj->deliveryHeaderProtocol, MDMVS_IPV6) == 0)
         {
             if (intfObj->X_BROADCOM_COM_ZeroCsumTx)
                fprintf(fs, "<td>Yes</td>\n");
             else
                fprintf(fs, "<td>No</td>\n");

             if (intfObj->X_BROADCOM_COM_ZeroCsumRx)
                fprintf(fs, "<td>Yes</td>\n");
             else
                fprintf(fs, "<td>No</td>\n");
         }
         else
             fprintf(fs, "<td>-</td><td>-</td>\n");

         fprintf(fs, "<td>%s</td>\n", intfObj->status);
         fprintf(fs, "      <td align='center'><input type='checkbox' name='rml' value='%s'></td>\n", intfObj->name);
         fprintf(fs, "   </tr>\n");
         found_if = TRUE;

         cmsObj_free((void **) &intfObj);
      }

      if (found_if == FALSE)
      {
          fprintf(fs, "<td class='hd' colspan='7'/td>\n");
          fprintf(fs, "      <td align='center'><input type='checkbox' name='rml' value='%s'></td>\n", tunnelObj->alias);
          fprintf(fs, "   </tr>\n");
      }
      cmsObj_free((void **) &tunnelObj);
   }

   return;
}

int bcmVxlanNumEntries_dev2(void)
{
   int numTun = 0;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelObject *tunnelObj = NULL;

   while (cmsObj_getNextFlags(MDMOID_DEV2_VXLAN_TUNNEL, &iidStack,
                    OGF_NO_VALUE_UPDATE, (void **)&tunnelObj) == CMSRET_SUCCESS)
   {
      if (tunnelObj->enable)
      {
         numTun++;
      }
      cmsObj_free((void **)&tunnelObj);
   }

   return numTun;
}

int bcmVxlanIfNumEntries_dev2(void)
{
   int numTun = 0;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelInterfaceObject *intfObj = NULL;

   while (cmsObj_getNextFlags(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE, &iidStack,
                    OGF_NO_VALUE_UPDATE, (void **)&intfObj) == CMSRET_SUCCESS)
   {
      if (intfObj->enable)
      {
         numTun++;
      }
      cmsObj_free((void **)&intfObj);
   }

   return numTun;
}

/*
 * This routine loads the id of all Vxlan tunnels into an
 * array in Javascript format
 */
void cgiLoadVxlanTunnelIdList_dev2(FILE* fs)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelObject *tunnelObj = NULL;

   fprintf(fs, "[");
   if (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL, &iidStack, (void **) &tunnelObj) == CMSRET_SUCCESS)
   {
      fprintf(fs, "\"%s\"", tunnelObj->alias);
      cmsObj_free((void **) &tunnelObj);
      while (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL, &iidStack,
             (void **) &tunnelObj) == CMSRET_SUCCESS)
      {
         fprintf(fs, ", \"%s\"", tunnelObj->alias);
         cmsObj_free((void **) &tunnelObj);
      }
   }

   fprintf(fs, "]");
}

/*
 * This routine loads the names of all Vxlan tunnels interface an
 * array in Javascript format
 */
void cgiLoadVxlanTunnelIfNameList_dev2(FILE* fs)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelInterfaceObject *intfObj = NULL;

   fprintf(fs, "[");
   if (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE, &iidStack, (void **) &intfObj) == CMSRET_SUCCESS)
   {
      fprintf(fs, "\"%s\"", intfObj->name);
      cmsObj_free((void **) &intfObj);
      while (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE, &iidStack,
             (void **) &intfObj) == CMSRET_SUCCESS)
      {
         fprintf(fs, ", \"%s\"", intfObj->name);
         cmsObj_free((void **) &intfObj);
      }
   }
   fprintf(fs, "]");
}

void writeVxlanHeader(FILE *fs)
{
   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
}

void writeVxlanBody(FILE *fs)
{
   fprintf(fs, "</head>\n<body>\n<blockquote>\n<form>\n");
}

void cgiVxlan(char *query, FILE *fs)
{
   char action[BUFLEN_264];

   cgiGetValueByName(query, "action", action);

   if (cmsUtl_strcmp(action, "add") == 0)
   {
      cgiVxlanTunnelAdd(query, fs);
   }
   else if (cmsUtl_strcmp(action, "preAdd") == 0)
   {
      cgiVxlanTunnelIfPreAdd(query, fs);
   }
   else if (cmsUtl_strcmp(action, "addIf") == 0)
   {
      /* have to use a global lock to protect this transaction, otherwise vxlan wan service cannot come UP */
      cmsLck_acquireLock();
      cgiVxlanTunnelIfAdd(query, fs);
      cmsLck_releaseLock();
   }
   else if (cmsUtl_strcmp(action, "removeIf") == 0)
   {
      cgiVxlanTunnelIfRemove(query, fs);
   }
   else
   {
      cgiVxlanView(fs);
   }
}

void cgiVxlanTunnelAdd(char *query, FILE *fs)
{
   char cmdPR[BUFLEN_128];
   char vxlanTunnelSourcePort[BUFLEN_16];
   char vxlanTunnelRemotePort[BUFLEN_16];
   char vxlanTunnelKeepAliveTimeout[BUFLEN_16];
   char vxlanTunnelKeepAliveThrsd[BUFLEN_16];
   char vxlanTunnelDftDSCPMark[BUFLEN_16];

   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "vxlanTunnelRemoteEP", glbWebVar.vxlanTunnelRemoteEP);
   cgiGetValueByName(query, "vxlanTunnelSourcePort", vxlanTunnelSourcePort);
   glbWebVar.vxlanTunnelSourcePort = atoi(vxlanTunnelSourcePort);
   cgiGetValueByName(query, "vxlanTunnelRemotePort", vxlanTunnelRemotePort);
   glbWebVar.vxlanTunnelRemotePort = atoi(vxlanTunnelRemotePort);

   cgiGetValueByName(query, "vxlanTunnelProto", glbWebVar.vxlanTunnelProto);
   cgiGetValueByName(query, "vxlanTunnelKeepAlivePolicy", glbWebVar.vxlanTunnelKeepAlivePolicy);
   cgiGetValueByName(query, "vxlanTunnelKeepAliveTimeout", vxlanTunnelKeepAliveTimeout);
   glbWebVar.vxlanTunnelKeepAliveTimeout = atoi(vxlanTunnelKeepAliveTimeout);

   cgiGetValueByName(query, "vxlanTunnelKeepAliveThrsd", vxlanTunnelKeepAliveThrsd);
   glbWebVar.vxlanTunnelKeepAliveThrsd = atoi(vxlanTunnelKeepAliveThrsd);

   cgiGetValueByName(query, "vxlanTunnelDftDSCPMark", vxlanTunnelDftDSCPMark);
   glbWebVar.vxlanTunnelDftDSCPMark = atoi(vxlanTunnelDftDSCPMark);

   /*
    * Create a new object instance and add it to the
    * tunnel configuration.
    */
   ret = dalVxlan_addTunnel_dev2(&glbWebVar);
   if ( ret != CMSRET_SUCCESS )
   {
      snprintf(cmdPR, sizeof(cmdPR), "Add Vxlan Tunnel named %s failed. Status: %d.",
              glbWebVar.vxlanTunnelId, ret);
      cgiWriteMessagePage(fs, "Vxlan Tunnel Add Error", cmdPR,
                          "vxlan.cmd?action=view");
   }
   else
   {
      glbSaveConfigNeeded = TRUE;
      cgiVxlanView(fs);
   }
}

void cgiVxlanTunnelIfPreAdd(char *query, FILE *fs)
{
   cgiGetValueByName(query, "vxlanTunnelId", glbWebVar.vxlanTunnelId);
   cgiGetValueByName(query, "vxlanTunnelProto", glbWebVar.vxlanTunnelProto);
   do_ej("/webs/vxlanif.html", fs);
}

void cgiVxlanTunnelIfAdd(char *query, FILE *fs)
{
   char cmdPR[BUFLEN_128];
   char vxlanTunnelIfVNI[BUFLEN_16];
   char vxlanTunnelIsBridge[BUFLEN_16];
   char vxlanTunnelIfZeroCsumTx[BUFLEN_16];
   char vxlanTunnelIfZeroCsumRx[BUFLEN_16];
   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "vxlanTunnelId", glbWebVar.vxlanTunnelId);
   cgiGetValueByName(query, "vxlanTunnelProto", glbWebVar.vxlanTunnelProto);
   cgiGetValueByName(query, "vxlanTunnelIfLocalGwIf", glbWebVar.vxlanTunnelIfLocalGwIf);
   cgiGetValueByName(query, "vxlanTunnelIfVNI", vxlanTunnelIfVNI);
   glbWebVar.vxlanTunnelIfVNI = atoi(vxlanTunnelIfVNI);
   cgiGetValueByName(query, "vxlanTunnelIfIpAddress", glbWebVar.vxlanTunnelIfIpAddress);
   cgiGetValueByName(query, "vxlanTunnelIfSubnet", glbWebVar.vxlanTunnelIfSubnet);
   cgiGetValueByName(query, "vxlanTunnelIsBridge", vxlanTunnelIsBridge);
   glbWebVar.vxlanTunnelIsBridge = atoi(vxlanTunnelIsBridge);

   cgiGetValueByName(query, "vxlanTunnelIfZeroCsumTx", vxlanTunnelIfZeroCsumTx);
   glbWebVar.vxlanTunnelIfZeroCsumTx = atoi(vxlanTunnelIfZeroCsumTx);

   cgiGetValueByName(query, "vxlanTunnelIfZeroCsumRx", vxlanTunnelIfZeroCsumRx);
   glbWebVar.vxlanTunnelIfZeroCsumRx = atoi(vxlanTunnelIfZeroCsumRx);

   if (bcmVxlanIfNumEntries_dev2() >= MAX_VXLAN_TUNNELS_INTF)
   {
      cmsLog_error("Vxlan Error: Tunnel Interface table full");
      snprintf(cmdPR, sizeof(cmdPR), "Configure Vxlan Tunnel Interface error because max tunnels exceeded");
      cgiWriteMessagePage(fs, "Vxlan Tunnel Interface Add Error", cmdPR,
                          "vxlan.cmd?action=view");
      return;
   }

   ret = dalVxlan_addTunnelIf_dev2(&glbWebVar);
   if ( ret != CMSRET_SUCCESS )
   {
      snprintf(cmdPR, sizeof(cmdPR), "Add Vxlan Tunnel Interface failed. Status: %d.", ret);
      cgiWriteMessagePage(fs, "Vxlan Tunnel Interface Add Error", cmdPR,
                          "vxlan.cmd?action=view");
   }
   else
   {
      glbSaveConfigNeeded = TRUE;
      cgiVxlanView(fs);
   }
}

void cgiVxlanTunnelIfRemove(char *query, FILE *fs)
{
   char *pToken = NULL, *pLast = NULL;
   char lst[BUFLEN_1024], cmd[BUFLEN_264];
   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "rmLst", lst);
   pToken = strtok_r(lst, ",", &pLast);
   while ( pToken != NULL )
   {
      ret = dalVxlan_deleteTunnelIf_dev2(pToken);
      if ( ret != CMSRET_SUCCESS )
         break;

      pToken = strtok_r(NULL, ",", &pLast);
   }

   if ( ret == CMSRET_SUCCESS )
   {
      glbSaveConfigNeeded = TRUE;
      cgiVxlanView(fs);
   }
   else
   {
      snprintf(cmd, sizeof(cmd), "Cannot remove Vxlan Tunnel Interface entry.<br>"
                   "Status: %d.", ret);
      cgiWriteMessagePage(fs, "Vxlan Tunnel Interface Remove Error",
                          cmd, "vxlan.cmd?action=view");
   }
}

void writeVxlanScript(FILE *fs)
{
   fprintf(fs, "<script language='javascript'>\n");
   fprintf(fs, "<!-- hide\n\n");

   /*generate new session key in glbCurrSessionKey*/
   cgiGetCurrSessionKey(0,NULL,NULL);

   fprintf(fs, "function addClick() {\n");
   fprintf(fs, "   var loc = 'vxlan.html';\n\n");
   fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
   fprintf(fs, "   eval(code);\n");
   fprintf(fs, "}\n\n");

   fprintf(fs, "function removeClick(rml) {\n");
   fprintf(fs, "   var lst = '';\n");
   fprintf(fs, "   if (rml.length > 0)\n");
   fprintf(fs, "      for (i = 0; i < rml.length; i++) {\n");
   fprintf(fs, "         if ( rml[i].checked == true )\n");
   fprintf(fs, "            lst += rml[i].value + ',';\n");
   fprintf(fs, "      }\n");
   fprintf(fs, "   else if ( rml.checked == true )\n");
   fprintf(fs, "      lst = rml.value;\n");
   fprintf(fs, "   var loc = 'vxlan.cmd?action=removeIf&rmLst=' + lst;\n\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n",glbCurrSessionKey);
   fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
   fprintf(fs, "   eval(code);\n");
   fprintf(fs, "}\n\n");


   fprintf(fs, "function addIfClick(vxlanTunnelId, vxlanTunnelProto) {\n");
   fprintf(fs, "   var loc = 'vxlan.cmd?action=preAdd&vxlanTunnelId=' + vxlanTunnelId"
               " + '&vxlanTunnelProto=' + vxlanTunnelProto;\n\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n",glbCurrSessionKey);
   fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
   fprintf(fs, "   eval(code);\n");
   fprintf(fs, "}\n\n");

   fprintf(fs, "// done hiding -->\n");
   fprintf(fs, "</script>\n");
}

void cgiVxlanView(FILE *fs)
{
   writeVxlanHeader(fs);
   writeVxlanScript(fs);
   writeVxlanBody(fs);
   fprintf(fs, "<b>Vxlan Tunnel Configuration</b><br><br>\n");
   fprintf(fs, "Add, remove or enable/disable Vxlan tunnel connections from this page.<br><br>\n");
   fprintf(fs, "<center>\n");
   fprintf(fs, "<table border='1' cellpadding='4' cellspacing='0'>\n");
   /* write table header */

   fprintf(fs, "    <br><br>\n");
   fprintf(fs, "    <tr align='center'>\n");
   fprintf(fs, "    <td class='hd' colspan='11' rowspan='1'>VxLan Tunnel</td>\n");
   fprintf(fs, "    <td class='hd' colspan='7' rowspan='1'>Tunnel Interface</td>\n");
   fprintf(fs, "    <td class='hd' colspan='1' rowspan='3'>Remove</td>\n");
   fprintf(fs, "    <tr>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Id</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Remote EP</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>IP Version</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Source Port</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Remote port</td>\n");
   fprintf(fs, "      <td class='hd' colspan='4' rowspan='1'>Remote EP Keep Alive</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Default DSCP</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Add Interface</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Name</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>VNI</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>IP</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Gatway</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>ZeroCsumTx</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>ZeroCsumRx</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Status</td>\n");
   fprintf(fs, "    </tr>\n");
   fprintf(fs, "    <tr>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Policy </td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Timeout</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Thrsd</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Connected</td>\n");
   fprintf(fs, "    </tr>\n");

   /* write table body */
   fillVxlanInfo_dev2(fs);

   fprintf(fs, "</table><br>\n");
   fprintf(fs, "<input type='button' onClick='addClick()' value='Add New Tunnel'>\n");
   fprintf(fs, "<input type='button' onClick='removeClick(this.form.rml)' value='Remove'><br><br>\n");

   fprintf(fs, "</center>\n");
   fprintf(fs, "</form>\n");
   fprintf(fs, "</blockquote>\n");
   fprintf(fs, "</body>\n");
   fprintf(fs, "</html>\n");
   fflush(fs);
}

#endif /* SUPPORT_VXLAN_TUNNEL_TR181 */
