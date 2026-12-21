/***********************************************************************
 *
 *  Copyright (c) 2000-2021  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard

 This program is the proprietary software of Broadcom  and/or its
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
#if defined(DMP_X_BROADCOM_COM_OPENVSWITCH_2)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "httpd.h"
#include "cgi_main.h"
#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_dal.h"

static char *selBrName = NULL;

#ifdef BRCM_WLAN
static UBOOL8 OpenVsWlPortsIsChanged(const char *oldOpenVSports, const char *newOpenVSports)
{
   char *tmpOldPortsList = NULL, *tmpNewPortsList=NULL;
   char *currIfName, *ptr, *saveOldPortsPtr=NULL, *saveNewPortsPtr=NULL;
   UBOOL8 changed = FALSE;

   if( oldOpenVSports != NULL)
      tmpOldPortsList = cmsMem_strdup(oldOpenVSports);
   if( newOpenVSports != NULL)
      tmpNewPortsList = cmsMem_strdup(newOpenVSports);
   if (!tmpOldPortsList || !tmpNewPortsList)
   {
      cmsLog_error("Memory allocation failure");
      goto wlPortsChangedExit;
   }

   ptr = strtok_r(tmpOldPortsList, ",", &saveOldPortsPtr);
   /* check those interface deleted */
   while (ptr )
   {
      currIfName=ptr;
      while ((isspace(*currIfName)) && (*currIfName != 0))
      {
         /* skip white space after comma */
         currIfName++;
      }

      if (strstr(currIfName, WLAN_IFC_STR) != NULL)
      {
         /*interfaces is deleted from ports list*/
         if (cmsUtl_findInList(newOpenVSports, currIfName) == NULL)
         {
            changed = TRUE;
            goto wlPortsChangedExit;
         }
      }
      ptr = strtok_r(NULL, ",", &saveOldPortsPtr);
   }

   ptr = strtok_r(tmpNewPortsList, ",", &saveNewPortsPtr);
   /* check those interface new added */
   while (ptr )
   {
      currIfName=ptr;
      while ((isspace(*currIfName)) && (*currIfName != 0))
      {
         /* skip white space after comma */
         currIfName++;
      }

      if (strstr(currIfName, WLAN_IFC_STR) != NULL)
      {
         /*interfaces is newly added into openvswitch ports list*/
         if (cmsUtl_findInList(oldOpenVSports, currIfName) == NULL)
         {
            changed = TRUE;
            goto wlPortsChangedExit;
         }
      }
      ptr = strtok_r(NULL, ",", &saveNewPortsPtr);
   }

wlPortsChangedExit:
   cmsMem_free(tmpOldPortsList);
   cmsMem_free(tmpNewPortsList);
   return changed;
}
#endif

void cgi2_openVSCfg(char *query, FILE *fs)
{
   char   enable[BUFLEN_4];
   char   path[HTTPD_BUFLEN_10K];
   char   ofControllerAddr[BUFLEN_16];
   UINT32 ofControllerPort;
   char   buf[BUFLEN_64] = "\0";
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 openVsEnabled = dalOpenVS_isEnabled_dev2();

   cgiGetValueByName(query, "enblOpenVS", enable);
   cgiGetValueByName(query, "ofControllerAddr", ofControllerAddr);
   cgiGetValueByName(query, "ofControllerPort", buf);
   ofControllerPort = atoi(buf);

   if ((!openVsEnabled) && (cmsUtl_strcmp(enable, "1") == 0))
   {
      fprintf(fs, "<html>\n");
      fprintf(fs, "<head></head>\n");
      fprintf(fs, "<body>\n");
      fprintf(fs, "<script>\n");
      fprintf(fs, "function jumpurl(){\n");
      fprintf(fs, "var loc = 'openvs_cfg.html';\n");
      fprintf(fs, "var code = 'location=\"' + loc + '\"';\n");
      fprintf(fs, "eval(code);\n");
      fprintf(fs, "}\n");
      fprintf(fs, "setTimeout('jumpurl()',1200);\n");
      fprintf(fs, "</script>\n");
      fprintf(fs, "</body>\n");
      fprintf(fs, "</html>\n");
      fflush(fs);
   }

   if ((ret = dalOpenVS_setCfg_dev2(enable, ofControllerAddr, ofControllerPort)) != CMSRET_SUCCESS)
   {
      cmsLog_error("dalOpenVSCfg failed, ret=%d", ret);
      return;
   }
   else
      glbSaveConfigNeeded = TRUE;

   if (openVsEnabled || (cmsUtl_strcmp(enable, "1") != 0))
   {
      makePathToWebPage(path, sizeof(path), "openvs_cfg.html");
      do_ej(path, fs);
   }
}

void cgi2_getOpenVSCfg(int argc __attribute__((unused)),
                       char **argv __attribute__((unused)),
                       char *varValue)
{
   cmsLog_debug("enter");
   dalOpenVS_getCfg_dev2(varValue);
   cmsLog_debug("info = %s", varValue);
}

void cgi2_openVSBridges(char *query, FILE *fs)
{
   char action[BUFLEN_16];
   char path[HTTPD_BUFLEN_10K];

   cgiGetValueByName(query, "action", action);
   cmsLog_notice("action=%s", action);

   CmsRet ret = CMSRET_SUCCESS;

   if (0 == cmsUtl_strcmp(action, "addbr"))
   {
      char bridgeName[BUFLEN_16];
      cgiGetValueByName(query, "bridgeName", bridgeName);
      ret = dalOpenVS_addBridge_dev2(bridgeName);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to add OVS bridge %s", bridgeName);
         return;
      }
      glbSaveConfigNeeded = TRUE;
      makePathToWebPage(path, sizeof(path), "openvs_cfg.html");
   }
   else if (0 == cmsUtl_strcmp(action, "delbr"))
   {
       char *brList, *br;
       char *saveptr = NULL;

       cgiGetValueByNameSafe(query, "rmLst", &brList, NULL, 0);
       for (br = strtok_r(brList, ",", &saveptr); br != NULL; br = strtok_r(NULL, ",", &saveptr))
       {
           ret = dalBridge_disassocAllFilterIntfFromBridge_dev2(br);
           if (ret != CMSRET_SUCCESS)
           {
               cmsLog_error("Failed to move ports under %s into the default bridge", br);
               cmsMem_free(brList);
               return;
           }

           ret = dalOpenVS_delBridge_dev2(br);
           if (ret != CMSRET_SUCCESS)
           {
               cmsLog_error("Failed to delete the OVS bridge %s", br);
               cmsMem_free(brList);
               return;
           }
           glbSaveConfigNeeded = TRUE;
       }
       cmsMem_free(brList);
       makePathToWebPage(path, sizeof(path), "openvs_cfg.html");
   }
   else if (0 == cmsUtl_strcmp(action, "editbr"))
   {
       char *br = NULL;

       cgiGetValueByNameSafe(query, "brName", &br, NULL, 0);
       if (selBrName != NULL)
       {
           cmsMem_free(selBrName);
       }
       selBrName = cmsMem_strdup(br);
       cgiGetCurrSessionKey(0, NULL, NULL);
       makePathToWebPage(path, sizeof(path), "openvs_edit.html");
       cmsMem_free(br);
   }
   else if (0 == cmsUtl_strcmp(action, "setbr"))
   {
       char *br = NULL;
       char *ports = NULL;
       char *oldPorts = NULL;

       cgiGetValueByNameSafe(query, "brName", &br, NULL, 0);
       cgiGetValueByNameSafe(query, "openVSPorts", &ports, NULL, 0);
       cmsLog_notice("setbr %s with ports %s", br, ports);

#ifdef BRCM_WLAN
       if ((ret = dalOpenVS_getBridgePorts_dev2(br, &oldPorts)) != CMSRET_SUCCESS)
       {
          cmsLog_error("dalGetOpenVSPorts failed, ret=%d", ret);
       }
#endif
       ret = dalOpenVS_setBridgePorts_dev2(br, ports);
       if (ret != CMSRET_SUCCESS)
       {
           cmsLog_error("Failed to set OVS bridge ports! ret=%d", ret);
       }

       makePathToWebPage(path, sizeof(path), "openvs_edit.html");
#ifdef BRCM_WLAN
       if (OpenVsWlPortsIsChanged(oldPorts, ports))
       {
           glbWlRestartNeeded = TRUE;
       }
#endif
       cmsMem_free(br);
       cmsMem_free(ports);
       cmsMem_free(oldPorts);
   }
   do_ej(path, fs);
}

void cgi2_getOpenVSBridges(int argc __attribute__((unused)),
                           char **argv __attribute__((unused)),
                           char *varValue)
{
   char *brList = NULL;

   dalOpenVS_getBridgeList_dev2(&brList);

   if (brList != NULL)
   {
      cmsUtl_strcpy(varValue, brList);
      cmsMem_free(brList);
   }

   return;
}

void cgi2_getOpenVsSelBrName(int argc __attribute__((unused)),
                             char **argv __attribute__((unused)),
                             char *varValue)
{
    if (selBrName != NULL)
    {
        cmsUtl_strcpy(varValue, selBrName);
    }

    cmsUtl_strcat(varValue, "");
    return;
}

void cgi2_getOpenVsSelBrPorts(int argc __attribute__((unused)),
                              char **argv __attribute__((unused)),
                              char *varValue)
{
    CmsRet ret;
    char *brPorts = NULL;

    if (selBrName == NULL)
    {
        cmsLog_error("No bridge has been specified!");
        return;
    }

    ret = dalOpenVS_getBridgePorts_dev2(selBrName, &brPorts);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to get ports for bridge %s", selBrName);
        return;
    }

    if (brPorts != NULL)
    {
        cmsUtl_strcpy(varValue, brPorts);
        cmsMem_free(brPorts);
    }

    cmsUtl_strcat(varValue, "");
    return;
}

#endif
