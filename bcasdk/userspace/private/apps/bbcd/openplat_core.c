/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <gio/gio.h>

#include "mdm_validstrings.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "beep_common.h"
#include "openplat.h"
#include "cms_obj.h"
#include "genutil_validate.h"

#include "config.h"
#include "log.h"
#include "util.h"
#include "beep_core.h"
#include "beepkg.h"
#include "protocol.h"

#define OPER_INSTALL   "install"
#define OPER_UPDATE    "update"
#define OPER_UNINSTALL "uninstall"
#define OPER_START     "start"
#define OPER_STOP      "stop"

/** global variables **/
extern GError *error;
extern GVariant *result;
extern GDBusProxy *ops_proxy;
extern DemoContext demoCnxt; /* use in beep_demo.c, beep_core.c, openplat_core.c */

/* eeName has to match with SupportedEE in beep_core.h */
char *eeName[EE_NBR] =
{
   "OPS_HOSTEE",
   "OpenWrt",
   "ExampleEE",
   "ExampleEE2",
   "ExampleEE3",
};

char *eeContainerName[EE_NBR] =
{
   "OPS",
   "OpenWrt",
   "ExampleEE",
   "ExampleEE2",
   "ExampleEE3",
};

char *euContainterPrefix[EE_NBR] =
{
   "OPS",
   "OpenWrt",
   "ExampleEE",
   "ExampleEE2",
   "ExampleEE3",
};

unsigned int eeCapability[EE_NBR] = 
{
   EE_SUPPORT_CONT,
   EE_SUPPORT_CONT,
   EE_SUPPORT_RMV | EE_SUPPORT_UGD | EE_SUPPORT_CONT,
   EE_SUPPORT_RMV | EE_SUPPORT_UGD | EE_SUPPORT_CONT,
   EE_SUPPORT_RMV | EE_SUPPORT_UGD | EE_SUPPORT_CONT,
};

static Monitor monitor =
{
   .inited = 0,
};

char *objName[OBJNBR] = {"OPS EE", "OPS DU", "OPS EU"};
char *eventName[EVTNBR] =
   {OPER_INSTALL, OPER_UPDATE, OPER_UNINSTALL,
    OPER_STOP, OPER_START};

int get_eeIdxByName(const char *name)
{
   int i = 0;

   if (NULL != name)
   {
      for (i = 0; i <= EE_MAX; i++)
      {
         if (g_str_has_prefix(name, eeName[i]))
            return i;
      }
   }

   return EE_INVALID;
}

#ifndef RUN_SIMULATION
#include "bcm_generic_hal_utils.h"
#include "bcm_zbus_intf.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "zbus_strproto.h"

extern const ZbusAddr *zbusAddr;

/*Life cycle action*/
char *lifeCycleAction[3] = 
{
   [INSTALL] = OPER_INSTALL,
   [UPDATE] = OPER_UPDATE,
   [UNINSTALL] = OPER_UNINSTALL
};


unsigned int get_reqID(void)
{
   static unsigned int reqID = 0;

   return reqID++;
}


bool isEEUidMatch(unsigned int eeIdx, char *uid)
{
   bool match = FALSE;

   if (eeName[eeIdx] && uid &&
       g_str_has_prefix(uid, eeName[eeIdx]))
      match = TRUE;

   return match;
}


static unsigned int change_duState
   (unsigned int eeIdx, const char *oper, const char *uuid,
    const char *version, const char *url, const char *user,
    const char *pwd)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   char paramName[BUFLEN_1024]={0};
   const char *paramName_p=(char *)paramName;
   unsigned int req_id = get_reqID();
   unsigned int resp_id = 0;
   char eeAlias[BUFLEN_64]={0};
   char username[BUFLEN_256]={0};
   char password[BUFLEN_256]={0};
   char eeFullpath[BUFLEN_1024]={0};
   char oper_request[BUFLEN_64]={0};

   if (strcmp(oper, OPER_INSTALL) == 0)
      strncpy(oper_request, "Install Request", sizeof(oper_request));
   else if (strcmp(oper, OPER_UNINSTALL) == 0)
      strncpy(oper_request, "Uninstall Request", sizeof(oper_request));
   else if (strcmp(oper, OPER_UPDATE) == 0)
      strncpy(oper_request, "Update Request", sizeof(oper_request));

   if (eeIdx > EE_MAX)
   {
      char log_line[BUFLEN_256]={0};

      snprintf(log_line, sizeof(log_line),
               "Invalid Execution Environment index %d.", eeIdx);
      bbcLog_error(log_line);
      return RESULT_EPRAM;
   }

   ret = getEeFullpath_by_name(eeName[eeIdx],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
   {
      char log_line[BUFLEN_256]={0};

      snprintf(log_line, sizeof(log_line),
               "Get Execution Environment full path from its name %s failed.",
               eeName[eeIdx]);
      bbcLog_error(log_line);
      return RESULT_EPRAM;
   }

   /* get ee Alias */
   strncpy(paramName, eeFullpath, sizeof(paramName)-1);
   strcat(paramName, "Alias");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_error("  Failed to get EE alias\n");
      return RESULT_EPRAM;
   }
   strncpy(eeAlias, params[0].value, sizeof(eeAlias)-1);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   if (strcmp(oper, OPER_UNINSTALL) == 0 ||
       strcmp(oper, OPER_UPDATE) == 0)
   {
      ret = getDuUsernamePassword(uuid, version, eeFullpath,
                                  username, sizeof(username),
                                  password, sizeof(password));
   }

   if (ret != BCMRET_SUCCESS)
   {
      char log_line[BUFLEN_1024*2]={0};

      snprintf(log_line, sizeof(log_line),
               "Call ChangeDuState for operation %s, uuid %s, version %s, EE ref %s, ret %d failed.",
               oper, uuid, version, eeFullpath, ret);
      bbcLog_error("%s", log_line);
      return RESULT_EPRAM;
   }

   /* Use new username and password if any */
   if (user != NULL && user[0] != '\0')
      strncpy(username, user, sizeof(username)-1);
   if (pwd != NULL && pwd[0] != '\0')
      strncpy(password, pwd, sizeof(password)-1);

   /* If ChangeDuState is invoked from bbcd, the last 5 parameters are not
    * supported:
    * requiredRoles (empty string), optionalRoles (empty string), privileged (0),
    * and registerTrustPaths (empty string)
    * Last argument is introduced to inform openplat whether this is triggered
    * by CWMP (0) or USP (1)
    */
   result = g_dbus_proxy_call_sync (ops_proxy,
                   "ChangeDuState",
                   g_variant_new ("(isssssssssisi)", req_id,
                                  oper, url, uuid,
                                  username, password,
                                  eeFullpath, version, "", "",
                                  0, "", OPS_CWMP_METHOD),
                   G_DBUS_CALL_FLAGS_NONE,
                   60000,
                   NULL,
                   &error);

   if (error != NULL)
   {
      char log_line[BUFLEN_256]={0};

      snprintf(log_line, sizeof(log_line),
               "Call ChangeDuState failed since g_dbus_proxy_call_sync error: %s.",
               error->message);
      bbcLog_error(log_line);
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   g_variant_get(result, "(ui)", &ret, &resp_id);

   switch (ret)
   {
      case BCMRET_SUCCESS:
         bbcLog_info("%s successfully for deployment unit: uuid %s, version %s, ee ref %s\n",
            oper, uuid, version, eeFullpath);
         break;
      case BCMRET_UPGRADE_IN_PROCESS:
      case BCMRET_UNINSTALL_IN_PROCESS:
      case BCMRET_OPERATION_IN_PROCESS:
         bbcLog_info("%s in progress for deployment unit: uuid %s, version %s, ee ref %s\n",
            oper, uuid, version, eeFullpath);
         /* set ret to be success since operation is in progress */
         ret = BCMRET_SUCCESS;
         break;
      default:
         bbcLog_error("Failed to %s for deployment unit uuid: %s, version %s, ee ref %s, ret %d\n",
            oper, uuid, version, eeFullpath, ret);
         break;
   }

out:

   if (error != NULL)
      g_clear_error (&error);

   if (result != NULL)
      g_variant_unref(result);
   
   return ret;
}


unsigned int euStateChange
   (unsigned int eeIdx, const char *euID, const char *euName,
    const char *euVer,  int action)
{
   unsigned int ret = RESULT_OK;
   BcmRet bcmRet = BCMRET_SUCCESS;
   char oper_request[BUFLEN_64]={0};
   char log_line[BUFLEN_256]={0};
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char paramName[BUFLEN_1024]={0};
   BcmGenericParamInfo setparam;
   bool found=FALSE;

   if (action == START)
      strncpy(oper_request, "Start", sizeof(oper_request));
   else if (action == STOP)
      strncpy(oper_request, "Stop", sizeof(oper_request));
   else
   {
      bbcLog_error("  Invalid action %d\n", action);
      return RESULT_EPRAM;
   }

   if(eeIdx > EE_MAX)
   {
      snprintf(log_line, sizeof(log_line),
               "Invalid EE index %d\n", eeIdx);
      bbcLog_error(log_line);
      return RESULT_EPRAM;
   }

   /* find the EU instance by euid */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get eu euid */
      bcmRet = getParamValue(params, paramsLen, "EUID",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU EUID\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, euID) != 0)
         goto loopend;

      /* this EU instance has the matching euid */ 
      found = TRUE;

      /* get eu RequestedState */
      bcmRet = getParamValue(params, paramsLen, "RequestedState",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU RequestedState\n");
         goto loopend;
      }

      memset(&setparam, 0, sizeof(BcmGenericParamInfo));

      if (action == START)
      {
         /* if eu is currently active, do nothing */
         if (cmsUtl_strcmp(paramValue, MDMVS_ACTIVE) == 0)
            goto loopend;
         setparam.value = cmsMem_strdup(MDMVS_ACTIVE);
      }
      else
      {
         /* if eu is currently idle, do nothing */
         if (cmsUtl_strcmp(paramValue, MDMVS_IDLE) == 0)
            goto loopend;
         setparam.value = cmsMem_strdup(MDMVS_IDLE);
      }

      strncpy(paramName, fullpath, sizeof(paramName)-1);
      strcat(paramName, "RequestedState");

      setparam.fullpath = cmsMem_strdup(paramName);
      setparam.type = cmsMem_strdup("string");

      bcmRet = zbus_out_setParameterValues(zbusAddr, &setparam, 1, 0);
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to set EU RequestedState to %s\n",
                         setparam.value);
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.value);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || bcmRet != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (!found || bcmRet != BCMRET_SUCCESS)
   {
      if (action == START)
         bbcLog_error("  Failed to start %s's EU: name=%s. version=%s. euID=%s, ret=%d\n",
                         eeName[eeIdx], euName, euVer, euID, bcmRet);
      else
         bbcLog_error("  Failed to stop %s's EU: name=%s. version=%s. euID=%s, ret=%d\n",
                         eeName[eeIdx], euName, euVer, euID, bcmRet);

      ret = RESULT_EINTERNAL;
   }

   return ret;
}


unsigned int eeStateChange
   (EE *pE, const char *username,
    const char *password, int action)
{
   BcmRet ret = BCMRET_SUCCESS;
   unsigned int req_id = get_reqID();
   unsigned int resp_id = 0;
   char uuid[BUFLEN_64]={0};
   char version[BUFLEN_32]={0};
   char eeFullpath[BUFLEN_1024]={0};
   char url[BUFLEN_1024]={0};
   char oper_request[BUFLEN_64]={0};

   if (action == INSTALL)
      strncpy(oper_request, "Install Request", sizeof(oper_request));
   else if (action == UNINSTALL)
      strncpy(oper_request, "Uninstall Request", sizeof(oper_request));
   else if (action == UPDATE)
      strncpy(oper_request, "Update Request", sizeof(oper_request));

   ret = getEeFullpath_by_name(eeName[EE_HOSTEE],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
   {
      char log_line[BUFLEN_256]={0};

      snprintf(log_line, sizeof(log_line),
               "Get Execution Environment full path from its name %s failed.",
               eeName[EE_HOSTEE]);
      bbcLog_error(log_line);

      return RESULT_EPRAM;
   }

   if (action == UNINSTALL || action == UPDATE)
   {
      char vendor_name[BUFLEN_256]={0};

      snprintf(vendor_name, sizeof(vendor_name), "%s.%s",
               pE->vendor, pE->name);

      util_generate_uuid_from_name
         (vendor_name, strlen(vendor_name), uuid, sizeof(uuid)-1);

      /* Uninstall: BBC does send in current version to be uninstalled */ 
      if (pE->version[0] != '\0')
         strncpy(version, pE->version, sizeof(version)-1);

      /* Update: BBC does not send in current version to be updated --> 
       * Look for DU that is installed and matched with UUID to get its version */
      if (action == UPDATE)
      {
         GPtrArray *du_array = duInfoGet(EE_HOSTEE, NULL);

         if (du_array)
         {
            unsigned int i = 0;
            DU *du = NULL;

            for (i = 0; i < du_array->len; i++)
            {
               du = g_ptr_array_index(du_array, i);

               if (cmsUtl_strcmp(du->status, MDMVS_INSTALLED) == 0 &&
                   cmsUtl_strcmp(du->uuid, uuid) == 0)
               {
                  strncpy(version, du->version, sizeof(version)-1);
                  break;
               }
            }

            infoPut((void *)du_array);

            if (i > du_array->len)
            {
               char log_line[BUFLEN_256]={0};

               snprintf(log_line, sizeof(log_line),
                        "Could not find DU info of package name %s, vendor %s",
                        pE->name, pE->vendor);
               bbcLog_error(log_line);
               return RESULT_EPRAM;
            }
         }
         else
         {
            char log_line[BUFLEN_256]={0};

            snprintf(log_line, sizeof(log_line),
                     "Could not find DU info of package name %s, vendor %s",
                     pE->name, pE->vendor);
            bbcLog_error(log_line);
            return RESULT_EPRAM;
         }
      }
   }

   if (pE->file != NULL && pE->file[0] != '\0')
      strncpy(url, pE->file, sizeof(url)-1);

   /* If ChangeDuState is invoked from bbcd, the last 5 parameters are not
    * supported:
    * requiredRoles (empty string), optionalRoles (empty string), privileged (0),
    * and registerTrustPaths (empty string)
    * Last argument is introduced to inform openplat whether this is triggered
    * by CWMP (0) or USP (1)
    */
   result = g_dbus_proxy_call_sync (ops_proxy,
                   "ChangeDuState",
                   g_variant_new ("(isssssssssisi)", req_id,
                                  lifeCycleAction[action],
                                  url, uuid,
                                  username, password,
                                  eeFullpath, version, "", "",
                                  0, "", OPS_CWMP_METHOD),
                   G_DBUS_CALL_FLAGS_NONE,
                   60000,
                   NULL,
                   &error);

   if (error != NULL)
   {
      bbcLog_error("g_dbus_proxy_call_sync error: %s\n", error->message);
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   g_variant_get(result, "(ui)", &ret, &resp_id);

   switch (ret)
   {
      case BCMRET_SUCCESS:
         bbcLog_info("%s successfully for execution environment: uuid %s, version %s, ee ref %s\n",
            lifeCycleAction[action], uuid, version, eeFullpath);
         break;
      case BCMRET_UPGRADE_IN_PROCESS:
      case BCMRET_UNINSTALL_IN_PROCESS:
      case BCMRET_OPERATION_IN_PROCESS:
         bbcLog_info("%s in progress for execution environment: uuid %s, version %s, ee ref %s\n",
            lifeCycleAction[action], uuid, version, eeFullpath);
         /* assume operation is done successfully */
         ret = BCMRET_SUCCESS;
         break;
      default:
         bbcLog_error("Failed to %s for execution environment: uuid %s, version %s, ee ref %s, ret %d\n",
            lifeCycleAction[action], uuid, version, eeFullpath, ret);
         break;
   }

out:

   if (error != NULL)
      g_clear_error (&error);

   if (result != NULL)
      g_variant_unref(result);

   return ret;
}


/*Enable/disable EE*/
unsigned int eeEnable(EE *pE, int action)
{
   unsigned int ret=RESULT_OK;
   BcmRet bcmRet=BCMRET_SUCCESS;
   char app_name[BUFLEN_64]={0};
   char oper_request[BUFLEN_64]={0};
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char paramName[BUFLEN_1024]={0};
   BcmGenericParamInfo setparam;
   bool eeEnable=FALSE;
   bool found=FALSE;

   if(((START != action) && (STOP != action)) || (!pE) || (!pE->path))
   {
      char log_line[BUFLEN_256]={0};

      snprintf(log_line, sizeof(log_line),
               "Invalid arguments for enable/disable Execution Environment.");
      bbcLog_error(log_line);

      return RESULT_EPRAM;
   }

   snprintf(app_name, sizeof(app_name), "%s:%s", pE->name, pE->version);

   if (action == START)
      strncpy(oper_request, "Start Request", sizeof(oper_request)-1);
   else
      strncpy(oper_request, "Stop Request", sizeof(oper_request)-1);

   /* find the EE instance by name, vendor and version */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee Name */
      bcmRet = getParamValue(params, paramsLen, "Name",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Name\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, pE->name) != 0)
         goto loopend;

      /* get ee Vendor */
      bcmRet = getParamValue(params, paramsLen, "Vendor",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Vendor\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, pE->vendor) != 0)
         goto loopend;

      /* get ee Version */
      bcmRet = getParamValue(params, paramsLen, "Version",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Version\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, pE->version) != 0)
         goto loopend;

      /* this EE instance has the matching name, vendor and version */         
      found = TRUE;

      /* get ee Enable */
      bcmRet = getParamValue(params, paramsLen, "Enable",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Enable\n");
         goto loopend;
      }
      eeEnable = (bool)strtoul(paramValue, NULL, 10);

      memset(&setparam, 0, sizeof(BcmGenericParamInfo));

      if (action == START)
      {
         /* if EE is currently enable, do nothing */
         if (eeEnable)
            goto loopend;
         setparam.value = cmsMem_strdup("1");
      }
      else
      {
         /* if EE is currently disable, do nothing */
         if (!eeEnable)
            goto loopend;
         setparam.value = cmsMem_strdup("0");
      }

      strncpy(paramName, fullpath, sizeof(paramName)-1);
      strcat(paramName, "Enable");

      setparam.fullpath = cmsMem_strdup(paramName);
      setparam.type = cmsMem_strdup("boolean");

      bcmRet = zbus_out_setParameterValues(zbusAddr, &setparam, 1, 0);
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to set EE Enable to %s\n", setparam.value);
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.fullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.value);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || bcmRet != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (!found || bcmRet != BCMRET_SUCCESS)
   {
      ret = RESULT_ERROR;
   }
   else
   {
      ret = RESULT_OK;
   }

   return ret; 
}

/*Check if EE installed or not
*  Param:
*     status(OUTPUT): carried returned status, DU_INSTALLED or DU_UNINSTLD
*  return: result code: 
*/
unsigned int isEEInstalled(unsigned int eeIdx, unsigned int *status)
{
   BcmRet ret = BCMRET_SUCCESS;
   char fullpath[BUFLEN_1024]={0};

   if ((NULL == status) ||(eeIdx > EE_MAX))
      return RESULT_EPRAM;

   ret = getEeFullpath_by_name(eeName[eeIdx], fullpath, sizeof(fullpath));
   if (ret == BCMRET_SUCCESS)
      *status = DU_INSTALLED;
   else
      *status = DU_UNINSTLD;

   bbcLog_debug(" %s is %s\n", eeName[eeIdx], (DU_INSTALLED == *status)? "installed" : "uninstalled");

   return ret;
}

/*Check if EE is active or not
*  Param:
*     status(OUTPUT): carried returned status, PRGM_ACTIVE or PRGM_INACTIVE
*  return: result code
*/
unsigned int isEEActive(unsigned int eeIdx, unsigned int *status)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   bool found=FALSE;

   if ((NULL == status) || (eeIdx > EE_MAX))
      return RESULT_EPRAM;

   *status = EE_INACTIVE;

   /* find the EE instance by name */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee Name */
      ret = getParamValue(params, paramsLen, "Name",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Name\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeName[eeIdx]) != 0)
         goto loopend;

      /* this EE instance has the matching name */
      found = TRUE;

      /* get ee Status */
      ret = getParamValue(params, paramsLen, "Status",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Status\n");
         goto loopend;
      }

      if (cmsUtl_strcmp(paramValue, MDMVS_UP) == 0)
         *status = EE_ACTIVE;

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   bbcLog_debug(" %s is %s\n", eeName[eeIdx], (EE_ACTIVE == *status)? "active" : "inactive");

   return ret;
}

/*Check if a package is installed or not
*  Param:
*     eeIdx(INPUT): index of EE, 0 for EE_HOSTEE
*     pkgName(INPUT): name of  package. only package name as a key to specify the package
*     status(OUTPUT): DU_INSTALLED or DU_UNINSTLD
*  return: result code
*/
unsigned int isPkgInstalled
   (unsigned int eeIdx, const char *pkgName, unsigned int *status)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.DeploymentUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char eeFullpath[BUFLEN_1024]={0};

   if ((NULL == status) || (NULL == pkgName) || (eeIdx > EE_MAX))
      return RESULT_EPRAM;

   *status = DU_UNINSTLD;

   /* Get EE full path  */
   ret = getEeFullpath_by_name(eeName[eeIdx],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
   {
      bbcLog_error("  Failed to get full path of EE %s\n", eeName[eeIdx]);
      return ret;
   }

   /* Remove the last dot (.) in eeFullpath */
   eeFullpath[strlen(eeFullpath)-1] = '\0';

   /* find the DU instance by Name and ExecutionEnvRef */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get du ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU ExecutionEnvRef\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeFullpath) != 0)
         goto loopend;

      /* get du Name */
      ret = getParamValue(params, paramsLen, "Name",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU Name\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, pkgName) != 0)
         goto loopend;

      /* this DU instance has the matching Name and ExecutionEnvRef. It is installed. */
      *status = DU_INSTALLED;

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (*status == DU_INSTALLED || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);
   
   bbcLog_debug(" %s is %s\n", pkgName, (DU_INSTALLED == *status)? "installed" : "uninstalled");

   return ret;
}


static void store_EE_info(EE *ee_bbc, const char *eeFullpath,
                          BcmGenericParamInfo *params, unsigned int paramsLen)
{
   char *dot_p=NULL;
   unsigned int i;

   for (i = 0; i < paramsLen; i++)
   {
      if (params[i].fullpath == NULL || params[i].value == NULL)
         continue;

      dot_p = strrchr(params[i].fullpath, '.');
      if (dot_p == NULL)
         continue;

      if (strcmp(dot_p, ".Status") == 0)
         strncpy(ee_bbc->status, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Name") == 0)
      {
         unsigned int eeIdx = 0;

         strncpy(ee_bbc->name, params[i].value, BUFLEN_32 -1);
         if ((eeIdx = get_eeIdxByName(ee_bbc->name)) < EE_INVALID)
            ee_bbc->capbility = eeCapability[eeIdx];
      }
      else if (strcmp(dot_p, ".Type") == 0)
         strncpy(ee_bbc->description, params[i].value, BUFLEN_256 -1);
      else if (strcmp(dot_p, ".Vendor") == 0)
         strncpy(ee_bbc->vendor, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Version") == 0)
         strncpy(ee_bbc->version, params[i].value, BUFLEN_32 -1);
   }

   ee_bbc->path = g_strdup(eeFullpath);
}


/*Get list of installed EE info
*  Param:
*     nameList(INPUT): list of EE name splitted by '|'. return info of all EEs if with NULL
*  return: GPtrArray * or NULL(failed to get)
*/
void * eeInfoGet(const char *name_list)
{
   BcmRet bcmRet = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char **ee_names = NULL;
   unsigned int name_entries = 0;
   unsigned int i = 0, counter = 0;
   GPtrArray * ee_array = NULL;
   EE *ee_bbc = NULL;

   ee_array = g_ptr_array_new_full(1, eeInfoDestroy);
   if (ee_array == NULL)
   {
      bbcLog_error("  Failed to allocate EE array\n");
      return NULL;
   }  

   if (NULL != name_list)
   {
      ee_names = g_strsplit(name_list, SPLITTER_NAME, -1);

      while (ee_names[i++] != NULL)
         name_entries++;         

      bbcLog_debug("Try to get %d EE's info\n", name_entries);
   }
   else
   {
      bbcLog_debug("Try to get all EE's info\n");
   }

   /* loop through all EE instances */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      if (name_entries > 0)
      {
         /* get ee Name */
         bcmRet = getParamValue(params, paramsLen, "Name",
                                paramValue, sizeof(paramValue));
         if (bcmRet != BCMRET_SUCCESS)
         {
            bbcLog_error("  Failed to get EE Name\n");
            goto loopend;
         }

         /* only store info of the EEs in the name list */
         for (i = 0; i < name_entries; i++)
         {
            if (cmsUtl_strcmp(paramValue, ee_names[i]) == 0)
            {
               ee_bbc = g_malloc0(sizeof(EE));
               store_EE_info(ee_bbc, fullpath, params, paramsLen);
               g_ptr_array_add(ee_array, (gpointer)ee_bbc);
               ee_bbc = NULL;
               counter++;
            }
         }
      }
      else
      {
         /* store info of any EEs */
         ee_bbc = g_malloc0(sizeof(EE));
         store_EE_info(ee_bbc, fullpath, params, paramsLen);
         g_ptr_array_add(ee_array, (gpointer)ee_bbc);
         ee_bbc = NULL;
         counter++;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (bcmRet != BCMRET_SUCCESS)
      {
         g_ptr_array_free(ee_array, TRUE);
         ee_array = NULL;
         break;
      }
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (ee_names != NULL)
      g_strfreev(ee_names);

   bbcLog_debug("%d EE's info have been retrieved\n", counter);

   return (void *)ee_array;
}


static void store_DU_info(DU *du_bbc,
                          BcmGenericParamInfo *params, unsigned int paramsLen)
{
   char *dot_p=NULL;
   unsigned int i;

   for (i = 0; i < paramsLen; i++)
   {
      if (params[i].fullpath == NULL || params[i].value == NULL)
         continue;

      dot_p = strrchr(params[i].fullpath, '.');
      if (dot_p == NULL)
         continue;

      if (strcmp(dot_p, ".UUID") == 0)
         strncpy(du_bbc->uuid, params[i].value, BUFLEN_64 -1);
      else if (strcmp(dot_p, ".DUID") == 0)
         strncpy(du_bbc->duid, params[i].value, BUFLEN_64 -1);
      else if (strcmp(dot_p, ".Name") == 0)
         strncpy(du_bbc->name, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Status") == 0)
         strncpy(du_bbc->status, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Description") == 0)
         strncpy(du_bbc->description, params[i].value, BUFLEN_256 -1);
      else if (strcmp(dot_p, ".Vendor") == 0)
         strncpy(du_bbc->vendor, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Version") == 0)
         strncpy(du_bbc->version, params[i].value, BUFLEN_32 -1);
   }
}


/*Get list of DU info
*  Param:
*     nameList(INPUT): list of EU name splitted by '|'. if NULL, get all installed DU; else, get DU specified by name list
*  return: GPtrArray * or NULL(failed to get)
*/
void * duInfoGet(unsigned int eeIdx, const char *name_list)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.DeploymentUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char **du_names = NULL;
   unsigned int name_entries = 0;
   unsigned int i = 0, counter = 0;
   char eeFullpath[BUFLEN_1024];
   GPtrArray *du_array = NULL;
   DU *du_bbc = NULL;

   if (eeIdx > EE_MAX)
      return NULL;

   /* Get EE full path  */
   ret = getEeFullpath_by_name(eeName[eeIdx],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
      return NULL;

   /* Remove the last dot (.) in eeFullpath */
   eeFullpath[strlen(eeFullpath)-1] = '\0';
   
   du_array = g_ptr_array_new_full(1, duInfoDestroy);
   if (du_array == NULL)
   {
      bbcLog_error("  Failed to allocate DU array\n");
      return NULL;
   }  

   if (NULL != name_list)
   {
      du_names = g_strsplit(name_list, SPLITTER_NAME, -1);

      while (du_names[i++] != NULL)
         name_entries++;         

      bbcLog_debug("Try to get %d DU's info\n", name_entries);
   }
   else
      bbcLog_debug("Try to get all DU's info that are matched with EE full path %s\n", eeFullpath);

   /* loop through all DU instances with matching ExecutionEnvRef with ee eeFullpath */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get du ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU ExecutionEnvRef\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeFullpath) != 0)
      {
         goto loopend;
      }

      /* this DU instance has the matching ExecutionEnvRef with ee eeFullpath */

      /* get du Name */
      ret = getParamValue(params, paramsLen, "Name",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU Name\n");
         goto loopend;
      }

      if (name_entries > 0)
      {
         /* only store info of the DUs in the name list */
         for (i = 0; i < name_entries; i++)
         {
            if (cmsUtl_strcmp(paramValue, du_names[i]) == 0)
            {
               du_bbc = g_malloc0(sizeof(DU));
               store_DU_info(du_bbc, params, paramsLen);
               g_ptr_array_add(du_array, (gpointer)du_bbc);
               du_bbc = NULL;
               counter++;
            }
         }
      }
      else
      {
         /* store info of any DUs */
         du_bbc = g_malloc0(sizeof(DU));
         store_DU_info(du_bbc, params, paramsLen);
         g_ptr_array_add(du_array, (gpointer)du_bbc);
         du_bbc = NULL;
         counter++;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (ret != BCMRET_SUCCESS)
      {
         g_ptr_array_free(du_array, TRUE);
         du_array = NULL;
         break;
      }
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (du_names != NULL)
      g_strfreev(du_names);

   bbcLog_debug("%d DU's info have been retrieved\n", counter);

   return (void *)du_array;
}


static void store_EU_info(EU *eu_bbc, const char *fullpath,
                          BcmGenericParamInfo *params, unsigned int paramsLen)
{
   BcmRet ret=BCMRET_SUCCESS;
   char *dot_p=NULL;
   BcmGenericParamInfo *params2=NULL;
   unsigned int paramsLen2;
   unsigned int objPathNumEntries=0;
   char paramName[BUFLEN_1024]={0};
   const char *paramName_p=(char *)paramName;
   unsigned int i;

   for (i = 0; i < paramsLen; i++)
   {
      if (params[i].fullpath == NULL || params[i].value == NULL)
         continue;

      dot_p = strrchr(params[i].fullpath, '.');
      if (dot_p == NULL)
         continue;

      if (strcmp(dot_p, ".Name") == 0)
         strncpy(eu_bbc->name, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".EUID") == 0)
         strncpy(eu_bbc->euid, params[i].value, BUFLEN_64 -1);
      else if (strcmp(dot_p, ".Status") == 0)
         strncpy(eu_bbc->status, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Version") == 0)
         strncpy(eu_bbc->version, params[i].value, BUFLEN_32 -1);
      else if (strcmp(dot_p, ".Description") == 0)
         strncpy(eu_bbc->description, params[i].value, BUFLEN_256 -1);
   }

   /* get eu service info */
   strncpy(paramName, fullpath, sizeof(paramName)-1);
   strcat(paramName, "Extensions.X_BROADCOM_COM_Bus.Name");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params2, &paramsLen2);
   if (ret == BCMRET_SUCCESS)
      strncpy(eu_bbc->service_name, params2[0].value, BUFLEN_256 -1);
   cmsUtl_freeParamInfoArray(&params2, paramsLen2);
   
   strncpy(paramName, fullpath, sizeof(paramName)-1);
   strcat(paramName, "Extensions.X_BROADCOM_COM_Bus.ObjectPathNumberOfEntries");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params2, &paramsLen2);
   if (ret == BCMRET_SUCCESS)
      objPathNumEntries = (unsigned int)strtoul(params2[0].value, NULL, 10);
   cmsUtl_freeParamInfoArray(&params2, paramsLen2);

   if (objPathNumEntries > 0)
   {
      strncpy(paramName, fullpath, sizeof(paramName)-1);
      strcat(paramName, "Extensions.X_BROADCOM_COM_Bus.ObjectPath.1.Path");
      ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params2, &paramsLen2);
      if (ret == BCMRET_SUCCESS)
         strncpy(eu_bbc->object_path, params2[0].value, BUFLEN_256 -1);
      cmsUtl_freeParamInfoArray(&params2, paramsLen2);
   }

   /* get eu manifest info */
   strncpy(paramName, fullpath, sizeof(paramName)-1);
   strcat(paramName, "Extensions.X_BROADCOM_COM_Manifest.MaxMemory");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params2, &paramsLen2);
   if (ret == BCMRET_SUCCESS)
      eu_bbc->maxMem = (long)strtoul(params2[0].value, NULL, 10);
   cmsUtl_freeParamInfoArray(&params2, paramsLen2);
   
   strncpy(paramName, fullpath, sizeof(paramName)-1);
   strcat(paramName, "Extensions.X_BROADCOM_COM_Manifest.MaxFlashSize");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params2, &paramsLen2);
   if (ret == BCMRET_SUCCESS)
      eu_bbc->maxFlash = (int)strtoul(params2[0].value, NULL, 10);
   cmsUtl_freeParamInfoArray(&params2, paramsLen2);
}


/*Get list of EU info
*  Param:
*     nameList(INPUT): list of EU name splitted by '|'
*  return: GPtrArray * or NULL(failed to get)
*/
void * euInfoGet(unsigned int eeIdx, const char *name_list)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char **eu_names = NULL;
   unsigned int name_entries = 0;
   unsigned int i = 0, counter = 0;
   char eeFullpath[BUFLEN_1024]={0};
   GPtrArray *eu_array = NULL;
   EU *eu_bbc = NULL;

   if (eeIdx > EE_MAX)
      return NULL;

   /* Get EE full path  */
   ret = getEeFullpath_by_name(eeName[eeIdx],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
      return NULL;

   /* Remove the last dot (.) in eeFullpath */
   eeFullpath[strlen(eeFullpath)-1] = '\0';
   
   eu_array = g_ptr_array_new_full(1, euInfoDestroy);
   if (eu_array == NULL)
   {
      bbcLog_error("  Failed to allocate EU array\n");
      return NULL;
   }  

   if (NULL != name_list)
   {
      eu_names = g_strsplit(name_list, SPLITTER_NAME, -1);

      while (eu_names[i++] != NULL)
         name_entries++;         

      bbcLog_debug("Try to get %d EU's info\n", name_entries);
   }
   else
      bbcLog_debug("Try to get all EU's info that are matched with EE label %s\n", eeName[eeIdx]);

   /* loop through all EU instances with matching ExecutionEnvRef with ee eeFullpath */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get eu ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU ExecutionEnvRef\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeFullpath) != 0)
      {
         goto loopend;
      }

      /* this eu instance has the matching ExecutionEnvRef with ee eeFullpath */

      /* get eu Name */
      ret = getParamValue(params, paramsLen, "Name",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU Name\n");
         goto loopend;
      }

      if (name_entries > 0)
      {
         /* only store info of the EUs in the name list */
         for (i = 0; i < name_entries; i++)
         {
            if (cmsUtl_strcmp(paramValue, eu_names[i]) == 0)
            {
               eu_bbc = g_malloc0(sizeof(EU));
               store_EU_info(eu_bbc, fullpath, params, paramsLen);
               g_ptr_array_add(eu_array, (gpointer)eu_bbc);
               eu_bbc = NULL;
               counter++;
            }
         }
      }
      else
      {
         /* store info of any EUs */
         eu_bbc = g_malloc0(sizeof(EU));
         store_EU_info(eu_bbc, fullpath, params, paramsLen);
         g_ptr_array_add(eu_array, (gpointer)eu_bbc);
         eu_bbc = NULL;
         counter++;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (ret != BCMRET_SUCCESS)
      {
         g_ptr_array_free(eu_array, TRUE);
         eu_array = NULL;
         break;
      }
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (eu_names != NULL)
      g_strfreev(eu_names);

   bbcLog_debug("%d EU's info have been retrieved\n", counter);

   return (void *)eu_array;
}


/*Free EU/DU info array get in EUInfoGet or duInfoGet
*  Param:
*     infoList(INPUT): list of EU or DU info
*  return: result code
*/
unsigned int infoPut(void *infoList)
{
   GPtrArray * infoArray = (GPtrArray *)infoList;
   if(infoArray)
      g_ptr_array_free (infoArray, TRUE);

   return RESULT_OK;
}


/*Dump EU/DU info array for debug
*  Param:
*     infoList(INPUT): list of DU or EU info
*  return: result code, always return RESULT_OK
*/
unsigned int infoDump(void *infoList, int type)
{
   if(infoList)
   {
      GPtrArray * infoArray = (GPtrArray *)infoList;
      unsigned int i, len=infoArray->len;
      
      printf("Total %d infos in the array\n", len);
      for(i=0; i<len; i++)
      {
         void * info = g_ptr_array_index(infoArray, i);
         if(TYPE_INFO_EU == type)
            euInfoDump((EU *) info);
         else if(TYPE_INFO_DU == type)
            duInfoDump((DU *) info);
      }
   }

   return RESULT_OK;
}


/*Install OPS DU
*  param:
*     fileURL(INPUT): package to install
*     userName(INPUT)/password: user name and password of user account for repository server
*  return: result code
*/
unsigned int duInstall
   (unsigned int eeIdx, const char *fileURL,
    const char *username, const char *password)
{
   BcmRet ret = BCMRET_SUCCESS;

   if (fileURL == NULL || fileURL[0] == '\0')
   {
      bbcLog_error("  Invalid file URL\n");
      return RESULT_EPRAM;
   }

   /*user name and password may be null or empty*/
   
   ret = change_duState
      (eeIdx, OPER_INSTALL, "", "", fileURL, username, password);

   return ret;
}


/*Uninstall OPS DU
*  param:
*     uuid(INPUT): uuid of DU to uninstall
*     version(INPUT): version of du
*  return: result code
*/
unsigned int duUninstall
   (unsigned int eeIdx, const char *uuid, const char *version)
{
   BcmRet ret = BCMRET_SUCCESS;

   if (uuid == NULL || uuid[0] == '\0')
   {
      bbcLog_error("  Invalid package UUID\n");
      return RESULT_EPRAM;
   }

   if (version == NULL || version[0] == '\0')
   {
      bbcLog_error("  Invalid package version\n");
      return RESULT_EPRAM;
   }
   
   ret = change_duState
      (eeIdx, OPER_UNINSTALL, uuid, version, "", "", "");

   return ret;
}


/*Update OPS DU
*  param:
*     fileURL(INPUT): package to update
*     userName(INPUT)/password: user name and password of user account for repository server
*     pkgName(INPUT): to specify which package to update
*  return: result code
*/
unsigned int duUpdate
   (unsigned int eeIdx, const char *fileURL, const char *username, 
    const char *password, const char *du_name)
{
   BcmRet ret = BCMRET_SUCCESS;
   GPtrArray *du_array = NULL;

   if (fileURL == NULL || fileURL[0] == '\0')
   {
      bbcLog_error("  Invalid file URL\n");
      return RESULT_EPRAM;
   }

   if (du_name == NULL || du_name[0] == '\0')
   {
      bbcLog_error("  Invalid package name\n");
      return RESULT_EPRAM;
   }

   du_array = (GPtrArray *)duInfoGet(eeIdx, du_name);

   if (du_array)
   {
      DU *du = g_ptr_array_index(du_array, 0);

      ret = change_duState
         (eeIdx, OPER_UPDATE, du->uuid, du->version,
          fileURL, username, password);

      infoPut((void *)du_array);
   }
   else
   {
      bbcLog_error("  Could not get DU info of package name %s to update\n",
                      du_name);
      ret = (BcmRet) RESULT_ERROR;
   }

   return ret;
}


static bool notification_task_ee(Monitor *pm, bool *found)
{
   bool ret = G_SOURCE_CONTINUE;  
   BcmRet bcmRet = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char eeVersion[BUFLEN_32]={0};
   char eeStatus[BUFLEN_32]={0};
   EE *ee = NULL;
   
   if (pm == NULL)
      return G_SOURCE_REMOVE;

   if (pm->data == NULL)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   *found = FALSE;
   ee = (EE *)pm->data;

   /* find the EE instance by ee->name */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee name */
      bcmRet = getParamValue(params, paramsLen, "Name",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE name\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, ee->name) != 0)
         goto loopend;

      /* this EE instance has the matching name with ee->name */
      *found = TRUE;
 
      /* get ee version */
      bcmRet = getParamValue(params, paramsLen, "Version",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE version\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      strncpy(eeVersion, paramValue, sizeof(eeVersion)-1);

      /* get ee status */
      bcmRet = getParamValue(params, paramsLen, "Status",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE status\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      strncpy(eeStatus, paramValue, sizeof(eeStatus)-1);

      if (pm->event == INSTALL ||
          (pm->event == UPDATE && util_vercmp(eeVersion, ee->version) > 0) ||
          (pm->event == START && cmsUtl_strcmp(eeStatus, MDMVS_UP) == 0) ||
          (pm->event == STOP && cmsUtl_strcmp(eeStatus, MDMVS_UP) != 0))
      {
         ret = G_SOURCE_REMOVE;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (*found || bcmRet != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;
}


static bool notification_task_du(Monitor *pm, bool *found)
{
   bool ret = G_SOURCE_CONTINUE;  
   BcmRet bcmRet = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.DeploymentUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char eeFullpath[BUFLEN_1024];
   DU *du = NULL;

   if (pm == NULL)
      return G_SOURCE_REMOVE;

   if (pm->data == NULL)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   du = (DU *)pm->data;
   if (du->eeIdx > EE_MAX)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   /* Get EE full path  */
   bcmRet = getEeFullpath_by_name(eeName[du->eeIdx],
                                  eeFullpath, sizeof(eeFullpath));
   if (bcmRet != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   /* Remove the last dot (.) in eeFullpath */
   eeFullpath[strlen(eeFullpath)-1] = '\0';

   *found = FALSE;

   /* find the DU instance by Name and ExecutionEnvRef */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get du name */
      bcmRet = getParamValue(params, paramsLen, "Name",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU name\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, du->name) != 0)
         goto loopend;

      /* get du executionEnvRef */
      bcmRet = getParamValue(params, paramsLen, "ExecutionEnvRef",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU executionEnvRef\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeFullpath) != 0)
         goto loopend;

      /* this DU instance has the matching Name and ExecutionEnvRef */
      *found = TRUE;

      /* get du version */
      bcmRet = getParamValue(params, paramsLen, "Version",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU version\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }

      if (pm->event == INSTALL ||
          (pm->event == UPDATE && cmsUtl_strcmp(paramValue, du->version) == 0))
      {
         ret = G_SOURCE_REMOVE;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (*found || bcmRet != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;
}


static bool notification_task_eu(Monitor *pm, bool *found)
{
   bool ret = G_SOURCE_CONTINUE;  
   BcmRet bcmRet = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   EU *eu = NULL;

   if (!pm)
      return G_SOURCE_REMOVE;

   if (pm->data == NULL)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   eu = (EU *)pm->data;

   if (eu->eeIdx > EE_MAX)
   {
      pm->result = 2;
      return G_SOURCE_REMOVE;
   }

   *found = FALSE;

   /* find the EU instance by Name and ExecutionEnvRef */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get eu name */
      bcmRet = getParamValue(params, paramsLen, "Name",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU name\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eu->name) != 0)
         goto loopend;

      /* get eu execEnvLabel */
      bcmRet = getParamValue(params, paramsLen, "ExecEnvLabel",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU execEnvLabel\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeName[eu->eeIdx]) != 0)
         goto loopend;

      /* this EU instance has the matching Name and ExecutionEnvRef */
      *found = TRUE;

      /* get eu status */
      bcmRet = getParamValue(params, paramsLen, "Status",
                             paramValue, sizeof(paramValue));
      if (bcmRet != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU status\n");
         pm->result = 2;
         ret = G_SOURCE_REMOVE;
         goto loopend;
      }

      if ((pm->event == START && cmsUtl_strcmp(paramValue, MDMVS_ACTIVE) == 0) ||
          (pm->event == STOP  && cmsUtl_strcmp(paramValue, MDMVS_IDLE) == 0))
      {
         ret = G_SOURCE_REMOVE;
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (*found || bcmRet != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;
}


static gboolean notification_task(gpointer user_data)
{
   bool ret = G_SOURCE_CONTINUE;  
   bool found = FALSE;    
   Monitor *pm = user_data;
   
   if (!pm)
      return G_SOURCE_REMOVE;

   switch (pm->object)
   {
      case OBJEE:
         ret = notification_task_ee(pm, &found);
         break;

      case OBJDU:
         ret = notification_task_du(pm, &found);
         break;

      case OBJEU:
         ret = notification_task_eu(pm, &found);
         break;

      default:
         ret = G_SOURCE_REMOVE;
         break;
   }

   if (pm->event == UNINSTALL && found == FALSE)
      ret = G_SOURCE_REMOVE;

   pm->round++;

   bbcLog_debug("rount %d. max: %d\n", pm->round, pm->maxDuration);

   if (pm->round == pm->maxDuration)
   {
      pm->result = 1;
      ret = G_SOURCE_REMOVE;
   }

   if (ret == G_SOURCE_REMOVE && pm->callback != NULL)
   {
      pm->callback(pm->event, pm->object, pm->data, pm->result);
   }

   if (ret == G_SOURCE_REMOVE)
   {
      bbcLog_debug("Exit BEEP monitor task\n");
   }

   return ret;
}

#else

static gboolean notification_task(gpointer user_data)
{
   Monitor *pm = user_data;

   if (pm && pm->data && pm->callback)
   {
      pm->callback(pm->event, pm->object, pm->data, 0);
   }

   return G_SOURCE_REMOVE;
}

#endif   /* #ifndef RUN_SIMULATION */


static unsigned int monitorCtx_reset(void)
{
   void *data = NULL;
   Monitor *pm = &monitor;

   if(0 == pm->inited)
   {
      int e = sizeof(EE), u = sizeof(EU), d = sizeof(DU);
      int len = (e >= u)? e : u;

      len = (len >= d)? len : d;
      pm->data = (void *)malloc(len);

      if (!pm->data)
         return RESULT_EMEM;
   }

   data = pm->data;
   memset(pm, 0, sizeof(Monitor));
   pm->data = data;
   pm->inited = 1;
   pm->maxDuration = 10;  /*max 10 cycles(10s)*/
  
   return RESULT_OK;
}


void euInfoDestroy(void *data)
{
   EU *eu = (EU *)data;

   if (eu == NULL)
      return;     

   g_free(eu);
}


void duInfoDestroy(void *data)
{
   DU *du = (DU *)data;

   if (du == NULL)
      return;

   if (du->file != NULL)
      g_free(du->file);

   if (du->path != NULL)
      g_free(du->path);

   g_free(du);
}


void eeInfoDestroy(void *data)
{
   EE *ee = (EE *)data;

   if (ee == NULL)
      return;

   if (ee->file != NULL)
      g_free(ee->file);

   if (ee->path != NULL)
      g_free(ee->path);

   g_free(ee);
}


void duInfoDump(void *info)
{
   DU *duinfo = (DU *)info;

   if (duinfo)
   {
      printf("DU %s:\n  ver=%s. status=%s\n  uuid=%s. duid=%s\n  description:%s\n  file=%s\n", 
               duinfo->name, duinfo->version, duinfo->status,
               duinfo->uuid,   duinfo->duid, duinfo->description,
               duinfo->file);
   }
}


void euInfoDump(void *info)
{
   EU *euinfo = (EU *)info;

   if (euinfo)
   {
      printf("EU %s:\n  ver=%s. status=%s\n  euid=%s. service=%s. path=%s\n  description:%s\n  flash=%d. mem=%ld. maxCPU=%d\n", 
               euinfo->name, euinfo->version, euinfo->status,
               euinfo->euid,   euinfo->service_name,
               euinfo->object_path, euinfo->description,
               euinfo->maxFlash, euinfo->maxMem, euinfo->maxCPU);
   }
}


unsigned int notifEnable(Object obj, Event evt, void *data, int dlen, Callback callback)
{
   unsigned int ret = RESULT_OK;
   GSource *src = NULL;
   Monitor *pm = &monitor;
   
   if (MONITOR_BUSY == pm->status)
   {
      bbcLog_debug("BBCD2 monitor is busy now(object=%d. event=%d)\n", pm->object, pm->event);
      return RESULT_OK;
   }

   if ((obj > OBJMAX) || (evt > EVTMAX) || !data || !callback)
      return RESULT_EPRAM;

   if (RESULT_OK != (ret = monitorCtx_reset()))
      return ret;

   pm->object = obj;
   pm->event = evt;
   memcpy(pm->data, data, dlen);
   pm->callback= callback;
   pm->status = MONITOR_BUSY;
   
   src  = g_timeout_source_new(1000);
   if (NULL == src)
   {
      pm->status = MONITOR_IDLE;
      return RESULT_EINTERNAL;
   }
   
   g_source_set_priority(src, G_PRIORITY_LOW);
   g_source_set_callback(src, notification_task, pm, NULL);
   g_source_attach(src, g_main_context_default());
   g_source_unref(src); 

   return RESULT_OK;
}


unsigned int notifDisable(void)
{
   monitor.status = MONITOR_IDLE;

   return RESULT_OK;
}

#ifdef RUN_SIMULATION
int get_container_info(const char *name, LinuxContainerInfo *info)
{
   if(0 == cmsUtl_strcmp("BEE::sambaservice::4", name))
   {
      FILE * fp;
      char * line = NULL;
      size_t len = 0;
      ssize_t read;
      if((fp = fopen("local/bbcd2_ws_container_samba_running", "r")) == NULL)
      {
         return RESULT_EINTERNAL;
      }

      while((read = getline(&line, &len, fp)) != -1)
      {
         char **entry;
         char *key, *val;
         line[strlen(line)-1] = '\0';
         entry = g_strsplit(line, ":  ",  -1);
         key = g_strstrip(entry[0]);
         val = g_strstrip(entry[1]);
         bbcLog_verbose("  key=%s. val=%s.\n", key, val);
         
         if(cmsUtl_strcmp("Name", key) == 0)
            snprintf(info->id, BUFLEN_32-1, "%s", val);
         else if(cmsUtl_strcmp("State", key) == 0)
            snprintf(info->status, BUFLEN_32-1, "%s", val);

         if(cmsUtl_strcmp(info->status, "RUNNING") == 0)
         {
            if(cmsUtl_strcmp("PID", key) == 0)
               snprintf(info->pid, BUFLEN_32-1, "%s", val);
            else if(cmsUtl_strcmp("CPU use", key) == 0)
               snprintf(info->cpu, BUFLEN_32-1, "%s", val);
            else if(cmsUtl_strcmp("Memory use", key) == 0)
               snprintf(info->mem, BUFLEN_32-1, "%s", val);
            else if(cmsUtl_strcmp("IP", key) == 0)
               snprintf(info->ipv4, BUFLEN_64-1, "%s", val);  /*TBD: handle ipv4 or ipv6*/
            else if(cmsUtl_strcmp("Link", key) == 0)
               snprintf(info->nface, BUFLEN_32-1, "%s", val);
            else if(cmsUtl_strcmp("TX bytes", key) == 0)
               snprintf(info->tx, BUFLEN_32-1, "%s", val);
            else if(cmsUtl_strcmp("RX bytes", key) == 0)
               snprintf(info->rx, BUFLEN_32-1, "%s", val);
         }
         g_strfreev(entry);
      }
      fclose(fp);
      free(line);

   }
   else
   {
      snprintf(info->id, BUFLEN_32-1, "%s", name);
      snprintf(info->status, BUFLEN_32-1, "%s", "STOPPED");
   }

   return RESULT_OK;
}
#else

int get_container_info(const char *name, LinuxContainerInfo *info)
{
   BcmRet ret = BCMRET_SUCCESS;
   size_t len = 0;
   ssize_t read;
   char cmd[BUFLEN_128] = {0};
   /* Make a copy of the container name to avoid modifying the original const string */
   char local_name[BUFLEN_32] = {0};
   char container_name[BUFLEN_64]={0};
   char eeFullpath[BUFLEN_1024]={0};
   char *ptr = NULL;
   char *line = NULL;
   FILE * fp = NULL;

   if (info == NULL || name == NULL || name[0] == '\0')
   {
      bbcLog_error("  Invalid input parameters\n");
      return RESULT_EINTERNAL;
   }

   if (strlen(name) >= BUFLEN_32)
   {
      /* There is no explicit limit on the container name length in data model, but it is limited 
       * to 31 characters in practice
       */
      bbcLog_error("  Container name is too long: [%s]\n", name);
      return RESULT_EINTERNAL;
   }

   snprintf(local_name, sizeof(local_name), "%s", name);

   ptr = strchr(local_name, '\n');
   if (ptr)
   {
      *ptr = '\0';
   }
   
   ptr = strchr(local_name, ' ');
   if (ptr)
   {
      *ptr = '\0';
   }

   if (local_name[strspn(local_name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-.")] != '\0')
   {
      /* Prevent unauthenticated command injection via container-info (refer to JIRA 72541) */
      bbcLog_error("  Invalid container name: [%s]\n", local_name);
      return RESULT_EINTERNAL;
   }

   /* Is any EE has its container name matched with name */
   ret = getEeFullpath_by_containerName(local_name, eeFullpath, sizeof(eeFullpath));
   if (ret == BCMRET_SUCCESS)
   {
      /* name is EE container name */
      snprintf(cmd, sizeof(cmd), "lxc-info -n %s", local_name);
   }
   else
   {
      ret = getEeContainerName_by_euid(local_name, container_name, sizeof(container_name));
      if (ret == BCMRET_SUCCESS)
      {
         if (container_name[0] != '\0')
            /* Run lxc-info inside the container to get correct info */
            snprintf(cmd, sizeof(cmd), "lxc-attach -n %s -- lxc-info -n %s", 
                    container_name, local_name);
         else
            /* Associated EE is not run in a container */
            snprintf(cmd, sizeof(cmd), "lxc-info -n %s", local_name);
      }
      else
      {
         /* Cannot get EE container name so use EU container name
          * directly -> IP information cannot be obtained */
         snprintf(cmd, sizeof(cmd), "lxc-info -n %s", local_name);
      }
   }

   if ((fp = popen(cmd, "r")) == NULL)
   {
      bbcLog_error("  Failed to retrieve info of container\n");
      return RESULT_EINTERNAL;
   }

   while((read = getline(&line, &len, fp)) != -1)
   {
      char **entry;
      char *key, *val;
      line[strcspn(line, "\r\n")] = '\0';
      entry = g_strsplit(line, ":  ",  -1);
      if (entry == NULL || entry[0] == NULL || entry[1] == NULL)
      {
         if (entry)
            g_strfreev(entry);
         continue;
      }
      key = g_strstrip(entry[0]);
      val = g_strstrip(entry[1]);
      bbcLog_verbose("  key=%s. val=%s.\n", key, val);
         
      if(cmsUtl_strcmp("Name", key) == 0)
         snprintf(info->id, sizeof(info->id), "%s", val);
      else if(cmsUtl_strcmp("State", key) == 0)
         snprintf(info->status, sizeof(info->status), "%s", val);

      if(cmsUtl_strcmp(info->status, "RUNNING") == 0)
      {
         if(cmsUtl_strcmp("PID", key) == 0)
            snprintf(info->pid, sizeof(info->pid), "%s", val);
         else if(cmsUtl_strcmp("CPU use", key) == 0)
            snprintf(info->cpu, sizeof(info->cpu), "%s", val);
         else if(cmsUtl_strcmp("Memory use", key) == 0)
            snprintf(info->mem, sizeof(info->mem), "%s", val);
         else if(cmsUtl_strcmp("Link", key) == 0)
            snprintf(info->nface, sizeof(info->nface), "%s", val);
         else if(cmsUtl_strcmp("TX bytes", key) == 0)
            snprintf(info->tx, sizeof(info->tx), "%s", val);
         else if(cmsUtl_strcmp("RX bytes", key) == 0)
            snprintf(info->rx, sizeof(info->rx), "%s", val);
         else if(cmsUtl_strcmp("IP", key) == 0)
         {
            if (strstr(val, ":"))
            {
               if (info->ipv6[0] == '\0')
               {
                  snprintf(info->ipv6, sizeof(info->ipv6), "%s", val);
               }
               else
               {
                  if (strlen(info->ipv6) + strlen(val) + 2 < sizeof(info->ipv6))
                  {
                     strcat(info->ipv6, ", ");
                     strcat(info->ipv6, val);
                  }
                  else
                  {
                     /* Just report the error, no need to return error code */
                     bbcLog_error("  Can't hold multiple IPv6 addresses(%s)\n", val);
                  }
               }
            }
            else
            {
               if (info->ipv4[0] == '\0')
               {
                  snprintf(info->ipv4, sizeof(info->ipv4), "%s", val);
               }
               else
               {
                  if (strlen(info->ipv4) + strlen(val) + 2 < sizeof(info->ipv4))
                  {
                     strcat(info->ipv4, ", ");
                     strcat(info->ipv4, val);
                  }
                  else
                  {
                     bbcLog_error("  Can't hold multiple IPv4 addresses(%s)\n", val  );
                  }
               }
            }
         }
      }
         
      g_strfreev(entry);
   }

   pclose(fp);
   free(line);
   return RESULT_OK;
}
#endif

unsigned int get_avl_flash(unsigned long *val, unsigned long *spval)
{
   FILE *fp = NULL;
   char * line = NULL;
   size_t len = 0;
   ssize_t read;
   char cmd[BUFLEN_128];
   unsigned int validmap = BIT_NONE;

   if((NULL == val) ||(NULL == spval))
      return validmap;

   *val = *spval = 0;

   if(EE_HOSTEE == demoCnxt.curEE)
   {
      const char *dataDirName;

      beepParam_getPersistentDirName(&dataDirName);
      sprintf(cmd,"cd %s/%s/%s", dataDirName, "modsw/tr157du", "Broadcom/OPS_HOSTEE/du");
      if (system(cmd))
         return validmap;
      sprintf(cmd,"df | grep overlay"); 
   }
   else if(EE_EXAMPLE3 == demoCnxt.curEE)
   {
      BcmRet ret = BCMRET_SUCCESS;
      BcmGenericParamInfo *params=NULL;
      unsigned int paramsLen=0;
      const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
      char *fullpath=NULL;
      char *nextFullpath=NULL;
      char paramValue[BUFLEN_1024]={0};
      bool found=FALSE;

      fullpath = cmsMem_strdup(limitSubtree);
      while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                           &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
      {
         CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
         CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

         /* get ee Name */
         ret = getParamValue(params, paramsLen, "Name",
                             paramValue, sizeof(paramValue));
         if (ret != BCMRET_SUCCESS)
         {
            bbcLog_error("  Failed to get EE Name\n");
            goto loopend;
         }
         if (cmsUtl_strcmp(paramValue, eeName[demoCnxt.curEE]) != 0)
            goto loopend;

         /* get ee Container Name */
         ret = getParamValue(params, paramsLen, "X_BROADCOM_COM_ContainerName",
                             paramValue, sizeof(paramValue));
         if (ret != BCMRET_SUCCESS)
         {
            bbcLog_error("  Failed to get EE Container Name\n");
            goto loopend;
         }
         else
         {
            char eeContName[BUFLEN_64]={0};

            strncpy(eeContName, paramValue, sizeof(eeContName)-1);
            if (!genutil_validateCmdArg(eeContName))
            {
               bbcLog_error("  Invalid EE Container Name %s\n", eeContName);
               goto loopend;
            }
            snprintf(cmd, sizeof(cmd), "lxc-attach -n %s df | grep overlay", eeContName);
         }

         found = TRUE;

loopend:
         cmsUtl_freeParamInfoArray(&params, paramsLen);
         if (found || ret != BCMRET_SUCCESS)
            break;
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

      if (ret != BCMRET_SUCCESS)
         return validmap;
   }
   else
      return 0;  /*both invalid*/
      
   fp = popen(cmd, "r");
   if(fp)
   {
      while((read = getline(&line, &len, fp)) != -1)
      { 
         if(g_str_has_prefix(line, KEY_OVERLAY))
         {
            unsigned int flag = 0;
            char **items;
            char *current;
            unsigned int i=0, index = 0;
            
            if(NULL != g_strstr_len(line, strlen(line), demoCnxt.spRobot->name))
               flag = BIT_PROGRAM;
            else if(NULL != g_strstr_len(line, strlen(line), demoCnxt.spSuperRobot->name))
               flag = BIT_SUPROGRAM;           
            else
               continue;

            items = g_strsplit(line, " ", -1);
            while(NULL != (current = items[i++]))
            {
               if(0 == cmsUtl_strcmp(current, ""))
                  continue;
               else
                  index++;
               if(4 == index)
               {
                  char *flash = g_strchug(current);
                  if(BIT_PROGRAM == flag)
                  {
                     *val = strtoul(flash, 0L, 10);
                     validmap |= BIT_PROGRAM;
                  }
                  else if(BIT_SUPROGRAM == flag)
                  {
                     *spval = strtoul(flash, 0L, 10);
                     validmap |= BIT_SUPROGRAM;
                  }
                  break;
               }
            }
            g_strfreev(items);
            if(BIT_BOTH == validmap)
               break;
         }         
      }
      pclose(fp);
   }
   else
      bbcLog_error(" Failed to execute lxc-attach command\n");
   if(line) 
      free(line);
      
   return validmap;
}

static BcmRet get_eu_stats(unsigned int eeIdx, DemoEuStats *eu_stats, int num_eus)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char eeFullpath[BUFLEN_1024]={0};
   int i;

   if (num_eus <= 0)
      return BCMRET_INVALID_ARGUMENTS;

   for (i = 0; i < num_eus; i++)
   {
      eu_stats[i].diskSpaceInUse = -1;
      eu_stats[i].memoryInUse = -1;
   }

   if (eeIdx > EE_MAX)
      return BCMRET_INVALID_ARGUMENTS;

   /* Get EE full path  */
   ret = getEeFullpath_by_name(eeName[eeIdx],
                               eeFullpath, sizeof(eeFullpath));
   if (ret != BCMRET_SUCCESS || strlen(eeFullpath) == 0)
   {
      bbcLog_error("  Failed to get full path of EE %s\n",
                      eeName[eeIdx]);
      return BCMRET_INVALID_ARGUMENTS;
   }

   /* Remove the last dot (.) in eeFullpath */
   eeFullpath[strlen(eeFullpath)-1] = '\0';

   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get eu ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU ExecutionEnvRef\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, eeFullpath) != 0)
      {
         goto loopend;
      }

      /* get eu EUID */
      ret = getParamValue(params, paramsLen, "EUID",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU EUID\n");
         goto loopend;
      }

      for (i = 0; i < num_eus; i++)
      {
         if (cmsUtl_strcmp(paramValue, eu_stats[i].euid) == 0)
         {
            ret = getParamValue(params, paramsLen, "DiskSpaceInUse",
                                paramValue, sizeof(paramValue));
            if (ret != BCMRET_SUCCESS)
            {
               bbcLog_error("  Failed to get EU DiskSpaceInUse\n");
               goto loopend;
            }
            eu_stats[i].diskSpaceInUse = (int)strtoul(paramValue, NULL, 10);

            ret = getParamValue(params, paramsLen, "MemoryInUse",
                                paramValue, sizeof(paramValue));
            if (ret != BCMRET_SUCCESS)
            {
               bbcLog_error("  Failed to get EU MemoryInUse\n");
               goto loopend;
            }
            eu_stats[i].memoryInUse = (int)strtoul(paramValue, NULL, 10);

            break;
         }
      }

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (ret == BCMRET_NO_MORE_INSTANCES)
      ret = BCMRET_SUCCESS;

   return ret;
}

unsigned int get_mem(unsigned long *val, unsigned long *suval)
{
   unsigned int valid = 0;

   if((NULL == val) ||(NULL == suval))
      return valid;

#ifdef RUN_SIMULATION
   *val = mval[demoCnxt.current_cycle];
   *suval = spmval[demoCnxt.current_cycle];
   if(demoCnxt.current_cycle >= (VAL_CNT - 2))
      valid = BIT_SUPROGRAM;
   else
      valid = BIT_PROGRAM | BIT_SUPROGRAM;
#else
   /*Get memory consumed by EU (Unit: KiB)
   * if EU is started, return the real value; else return 0
   */
   *val = *suval = 0;

   if (EE_HOSTEE == demoCnxt.curEE || EE_EXAMPLE3 == demoCnxt.curEE)
   {
      DemoEuStats eu_stats[2];

      strcpy(eu_stats[0].euid, demoCnxt.spRobot->euid);
      eu_stats[0].diskSpaceInUse = -1;
      eu_stats[0].memoryInUse = -1;

      strcpy(eu_stats[1].euid, demoCnxt.spSuperRobot->euid);
      eu_stats[1].diskSpaceInUse = -1;
      eu_stats[1].memoryInUse = -1;

      get_eu_stats(demoCnxt.curEE, &(eu_stats[0]), 2);

      if (eu_stats[0].memoryInUse > -1)
      {
         *val = (unsigned long)(eu_stats[0].memoryInUse);
         valid |= BIT_PROGRAM;
      }
      if (eu_stats[1].memoryInUse > -1)
      {
         *suval = (unsigned long)(eu_stats[1].memoryInUse);
         valid |= BIT_SUPROGRAM;
      }
   }
#endif
   return valid;
}
