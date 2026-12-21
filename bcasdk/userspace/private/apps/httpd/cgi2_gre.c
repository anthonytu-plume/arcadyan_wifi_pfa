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
#ifdef SUPPORT_GRE_TUNNEL_TR181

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
#include "cgi2_gre.h"


void fillGreInfo_dev2(FILE *fs)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackChild = EMPTY_INSTANCE_ID_STACK;
   Dev2GreTunnelObject *tunnelObj = NULL;
   Dev2GreTunnelInterfaceObject *intfObj = NULL;
   UBOOL8 found_if = FALSE;
   char wanIfname[CMS_IFNAME_LENGTH]={0};

   while (cmsObj_getNext(MDMOID_DEV2_GRE_TUNNEL, &iidStack,
                          (void **) &tunnelObj) == CMSRET_SUCCESS )
   {
      found_if = FALSE;
      fprintf(fs, "   <tr>\n");
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->alias);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->remoteEndpoints);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->deliveryHeaderProtocol);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->keepAlivePolicy);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->keepAliveTimeout);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->keepAliveThreshold);
      fprintf(fs, "      <td>%s</td>\n", tunnelObj->connectedRemoteEndpoint);
      fprintf(fs, "      <td>%d</td>\n", tunnelObj->defaultDSCPMark);
      fprintf(fs, "      <td align='center'><input type='button' onClick='addIfClick(\"%s\",\"%s\")', value='&nbsp;addIf&nbsp;'\n></td>\n",
                         tunnelObj->alias,  tunnelObj->deliveryHeaderProtocol);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_GRE_TUNNEL_INTERFACE, &iidStack, &iidStackChild,
                 OGF_NO_VALUE_UPDATE, (void **)&intfObj) == CMSRET_SUCCESS)
      {
         if (found_if == TRUE)
         {
            fprintf(fs, "<td class='hd' colspan='9'/td>\n");
         }

         fprintf(fs, "<td>%s</td>\n", intfObj->name);
         fprintf(fs, "<td>0x%x</td>\n", intfObj->protocolIdOverride);
         fprintf(fs, "<td>%s</td>\n", intfObj->useChecksum?"Enabled":"Disabled");
         fprintf(fs, "<td>%s</td>\n", intfObj->keyIdentifierGenerationPolicy);
         if (cmsUtl_strcmp(intfObj->keyIdentifierGenerationPolicy, MDMVS_DISABLED))
            fprintf(fs, "<td>%d</td>\n", intfObj->keyIdentifier);
         else
            fprintf(fs, "<td>/</td>\n");
         fprintf(fs, "<td>%s</td>\n", intfObj->useSequenceNumber?"Enabled":"Disabled");
         fprintf(fs, "<td>%s</td>\n", intfObj->X_BROADCOM_COM_TOS_Inherit?"Enabled":"Disabled");

         if (intfObj->X_BROADCOM_COM_L2_Mode)
         {
            fprintf(fs, "<td>(L2 Mode)</td>\n");
         }
         else
         {
            fprintf(fs, "<td>(L3 Mode)</td>\n");
         }


         if (qdmIntf_fullPathToIntfnameLocked_dev2(intfObj->lowerLayers, wanIfname) != CMSRET_SUCCESS)
         {
            cmsLog_error("qdmIntf_fullPathToIntfnameLocked_dev2 failed. lowerLayers=%s",
                             intfObj->lowerLayers);
         }
         fprintf(fs, "<td>%s</td>\n", wanIfname);

         fprintf(fs, "<td>%s</td>\n", intfObj->status);
         fprintf(fs, "      <td align='center'><input type='checkbox' name='rml' value='%s'></td>\n", intfObj->name);
         fprintf(fs, "   </tr>\n");
         found_if = TRUE;

         cmsObj_free((void **) &intfObj);
      }

      if (found_if == FALSE)
      {
          fprintf(fs, "<td class='hd' colspan='10'/td>\n");
          fprintf(fs, "      <td align='center'><input type='checkbox' name='rml' value='%s'></td>\n", tunnelObj->alias);
          fprintf(fs, "   </tr>\n");
      }
      cmsObj_free((void **) &tunnelObj);
   }

   return;
}


void writeGreHeader(FILE *fs)
{
   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
}

void writeGreBody(FILE *fs)
{
   fprintf(fs, "</head>\n<body>\n<blockquote>\n<form>\n");
}

void cgiGre(char *query, FILE *fs)
{
   char action[BUFLEN_264];

   cgiGetValueByName(query, "action", action);

   if (cmsUtl_strcmp(action, "add") == 0)
   {
      cgiGreTunnelAdd(query, fs);
   }
   else if (cmsUtl_strcmp(action, "preAdd") == 0)
   {
      cgiGreTunnelIfPreAdd(query, fs);
   }
   else if (cmsUtl_strcmp(action, "addIf") == 0)
   {
      cgiGreTunnelIfAdd(query, fs);
   }
   else if (cmsUtl_strcmp(action, "removeIf") == 0)
   {
      cgiGreTunnelIfRemove(query, fs);
   }
   else
   {
      cgiGreView(fs);
   }
}

void cgiGreTunnelAdd(char *query, FILE *fs)
{
   char cmdPR[BUFLEN_128];
   char greTunnelKeepAliveTimeout[BUFLEN_16];
   char greTunnelKeepAliveThrsd[BUFLEN_16];
   char greTunnelDftDSCPMark[BUFLEN_16];

   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "greTunnelRemoteEP", glbWebVar.greTunnelRemoteEP);


   cgiGetValueByName(query, "greTunnelProto", glbWebVar.greTunnelProto);
   cgiGetValueByName(query, "greTunnelKeepAlivePolicy", glbWebVar.greTunnelKeepAlivePolicy);
   cgiGetValueByName(query, "greTunnelKeepAliveTimeout", greTunnelKeepAliveTimeout);
   glbWebVar.greTunnelKeepAliveTimeout = atoi(greTunnelKeepAliveTimeout);

   cgiGetValueByName(query, "greTunnelKeepAliveThrsd", greTunnelKeepAliveThrsd);
   glbWebVar.greTunnelKeepAliveThrsd = atoi(greTunnelKeepAliveThrsd);

   cgiGetValueByName(query, "greTunnelDftDSCPMark", greTunnelDftDSCPMark);
   glbWebVar.greTunnelDftDSCPMark = atoi(greTunnelDftDSCPMark);

   /*
    * Create a new object instance and add it to the
    * tunnel configuration.
    */
   ret = dalGre_addTunnel_dev2(&glbWebVar);
   if ( ret != CMSRET_SUCCESS )
   {
      sprintf(cmdPR, "Add GRE Tunnel named %s failed. Status: %d.",
              glbWebVar.greTunnelId, ret);
      cgiWriteMessagePage(fs, "GRE Tunnel Add Error", cmdPR,
                          "gre.cmd?action=view");
   }
   else
   {
      glbSaveConfigNeeded = TRUE;
      cgiGreView(fs);
   }
}

void cgiGreTunnelIfPreAdd(char *query, FILE *fs)
{
   cgiGetValueByName(query, "greTunnelId", glbWebVar.greTunnelId);
   cgiGetValueByName(query, "greTunnelProto", glbWebVar.greTunnelProto);
   do_ej("/webs/greif.html", fs);
}

void cgiGreTunnelIfAdd(char *query, FILE *fs)
{
   char cmdPR[BUFLEN_128];
   char str[BUFLEN_128];
   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "greTunnelId", glbWebVar.greTunnelId);
   cgiGetValueByName(query, "greTunnelProto", glbWebVar.greTunnelProto);
   cgiGetValueByName(query, "greTunnelIfLocalGwIf", glbWebVar.greTunnelIfLocalGwIf);
   cgiGetValueByName(query, "greTunnelIfProtocol", str);
   glbWebVar.greTunnelIfProtocol = atoi(str);
   cgiGetValueByName(query, "greTunnelIfUseCS", str);
   glbWebVar.greTunnelIfUseCS = atoi(str)? TRUE : FALSE;
   cgiGetValueByName(query, "greTunnelIfKeyPolicy", glbWebVar.greTunnelIfKeyPolicy);
   cgiGetValueByName(query, "greTunnelIfKeyId", str);
   glbWebVar.greTunnelIfKeyId = atoi(str);
   cgiGetValueByName(query, "greTunnelIfUseSN", str);
   glbWebVar.greTunnelIfUseSN = atoi(str)? TRUE : FALSE;
   cgiGetValueByName(query, "greTunnelIfL2Mode", str);
   glbWebVar.greTunnelIfL2Mode = atoi(str);
   cgiGetValueByName(query, "greTunnelIfTosInherit", str);
   glbWebVar.greTunnelIfTosInherit = atoi(str)? TRUE : FALSE;


   ret = dalGre_addTunnelIf_dev2(&glbWebVar);
   if ( ret != CMSRET_SUCCESS )
   {
      sprintf(cmdPR, "Add GRE Tunnel Interface failed. Status: %d.", ret);
      cgiWriteMessagePage(fs, "GRE Tunnel Interface Add Error", cmdPR,
                          "gre.cmd?action=view");
   }
   else
   {
      glbSaveConfigNeeded = TRUE;
      cgiGreView(fs);
   }
}

void cgiGreTunnelIfRemove(char *query, FILE *fs)
{
   char *pToken = NULL, *pLast = NULL;
   char lst[BUFLEN_1024], cmd[BUFLEN_264];
   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "rmLst", lst);
   pToken = strtok_r(lst, ",", &pLast);
   while ( pToken != NULL )
   {
      ret = dalGre_deleteTunnelIf_dev2(pToken);
      if ( ret != CMSRET_SUCCESS )
         break;

      pToken = strtok_r(NULL, ",", &pLast);
   }

   if ( ret == CMSRET_SUCCESS )
   {
      glbSaveConfigNeeded = TRUE;
      cgiGreView(fs);
   }
   else
   {
      sprintf(cmd, "Cannot remove GRE Tunnel Interface entry.<br>"
                   "Status: %d.", ret);
      cgiWriteMessagePage(fs, "GRE Tunnel Interface Remove Error",
                          cmd, "gre.cmd?action=view");
   }
}

void writeGreScript(FILE *fs)
{
   fprintf(fs, "<script language='javascript'>\n");
   fprintf(fs, "<!-- hide\n\n");

   /*generate new session key in glbCurrSessionKey*/
   cgiGetCurrSessionKey(0,NULL,NULL);

   fprintf(fs, "function addClick() {\n");
   fprintf(fs, "   var loc = 'gre.html';\n\n");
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
   fprintf(fs, "   var loc = 'gre.cmd?action=removeIf&rmLst=' + lst;\n\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n",glbCurrSessionKey);
   fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
   fprintf(fs, "   eval(code);\n");
   fprintf(fs, "}\n\n");


   fprintf(fs, "function addIfClick(greTunnelId, greTunnelProto) {\n");
   fprintf(fs, "   var loc = 'gre.cmd?action=preAdd&greTunnelId=' + greTunnelId"
               " + '&greTunnelProto=' + greTunnelProto;\n\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n",glbCurrSessionKey);
   fprintf(fs, "   var code = 'location=\"' + loc + '\"';\n");
   fprintf(fs, "   eval(code);\n");
   fprintf(fs, "}\n\n");

   fprintf(fs, "// done hiding -->\n");
   fprintf(fs, "</script>\n");
}

void cgiGreView(FILE *fs)
{
   writeGreHeader(fs);
   writeGreScript(fs);
   writeGreBody(fs);
   fprintf(fs, "<b>GRE Tunnel Configuration</b><br><br>\n");
   fprintf(fs, "Add or remove GRE tunnel connections from this page.<br><br>\n");
   fprintf(fs, "<center>\n");
   fprintf(fs, "<table border='1' cellpadding='4' cellspacing='0'>\n");
   /* write table header */

   fprintf(fs, "    <br><br>\n");
   fprintf(fs, "    <tr align='center'>\n");
   fprintf(fs, "    <td class='hd' colspan='9' rowspan='1'>GRE Tunnel</td>\n");
   fprintf(fs, "    <td class='hd' colspan='10' rowspan='1'>Tunnel Interface</td>\n");
   fprintf(fs, "    <td class='hd' colspan='1' rowspan='3'>Remove</td>\n");
   fprintf(fs, "    <tr>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Id</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Remote EP</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>IP Version</td>\n");
   fprintf(fs, "      <td class='hd' colspan='4' rowspan='1'>Remote EP Keep Alive</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Default DSCP</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Add Interface</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Name</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>ProtocolId</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>UseChecksum</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>KeyPolicy</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>KeyId</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>UseSN</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>TosInherit</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Mode</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Gatway</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='2'>Status</td>\n");
   fprintf(fs, "    </tr>\n");
   fprintf(fs, "    <tr>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Policy </td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Timeout</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Thrsd</td>\n");
   fprintf(fs, "      <td class='hd' colspan='1' rowspan='1'>Connected</td>\n");
   fprintf(fs, "    </tr>\n");

   /* write table body */
   fillGreInfo_dev2(fs);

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

#endif /* SUPPORT_GRE_TUNNEL_TR181 */
