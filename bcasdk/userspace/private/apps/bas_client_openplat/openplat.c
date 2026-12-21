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

#include <unistd.h>
#include <sys/stat.h>

#include "bas_openplat.h"
#include "bas_debug_log.h"

#include "bcm_ulog.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_zbus_intf.h"
#include "bcm_dbus_intf.h"
#include "bdk_dbus.h"
#include "cms_mem.h"
#include "cms_obj.h"
#include "bdk_dbus.h"
#include "mdm_validstrings.h"
#include "beep_common.h"
#include "beep_pkg.h"
#include "cms_util.h"
#include "openplat.h"

static const ZbusAddr *zbusAddr = NULL;
GDBusProxy *ops_proxy = NULL;

static BcmRet init(void) __attribute__((constructor));

typedef struct
{
   char operation[BUFLEN_32];
   char URL[BUFLEN_1024];
   char UUID[BUFLEN_40];
   char username[BUFLEN_256];
   char password[BUFLEN_256];
   char eeRef[BUFLEN_256];
   char version[BUFLEN_32];
} DutStateChange_t;

#ifndef OPENPLAT_MD_MODSW_INTERFACE
#define OPENPLAT_MD_MODSW_INTERFACE      "com.broadcom.openplat_md_modsw"
#endif

static BAS_ClientHandle gClient = NULL;
static BAS_ServiceHandle gDataService = NULL;
static BAS_ServiceHandle gCmdService = NULL;
static BAS_ServiceHandle gStatsService = NULL;

static char downloadPackagesURL[BUFLEN_128] = {0};

/* parameters to record profile configuration for all events */
static UBOOL8 is_euCrash_event_enabled = 0;
static UBOOL8 is_euStopped_event_enabled = 0;
static UBOOL8 is_duExceed_event_enabled = 0;

static BcmRet getParamValue(const BcmGenericParamInfo *params,
                            const unsigned int paramsLen, const char *paramName,
                            char *paramValue, unsigned int len)
{
   BcmRet ret = BCMRET_INVALID_ARGUMENTS;
   char *dot_p=NULL;
   unsigned int i;

   paramValue[0] = '\0';

   for (i = 0; i < paramsLen; i++)
   {
      if (params[i].fullpath == NULL || params[i].value == NULL)
         continue;

      dot_p = strrchr(params[i].fullpath, '.');
      if (dot_p == NULL)
         continue;

      if (strcmp(++dot_p, paramName) == 0)
      {
         strncpy(paramValue, params[i].value, len-1);
         ret = BCMRET_SUCCESS;
         break;
      }
   }

   return ret;
}

static BcmRet getEeFullpath_by_name(const char *name,
                                    char *eeFullpath, unsigned int len)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.ExecEnv."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   bool found=FALSE;

   if (name == NULL)
   {
      bcmuLog_error("EE name is not specified");
      return BCMRET_INVALID_ARGUMENTS;
   }

   if (eeFullpath == NULL || len == 0)
   {
      bcmuLog_error("NULL EE fullpath");
      return BCMRET_INVALID_ARGUMENTS;
   }

   /* initialize full path */
   eeFullpath[0] = '\0';

   /* find EE instance by Name */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                        OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                        &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee Name */
      ret = getParamValue(params, paramsLen, "Name",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("Failed to get EE Name");
         goto loopend;
      }
      if (strcmp(paramValue, name) != 0)
         goto loopend;

      /* this is the EE instance with matching Name */
      found = TRUE;

      strncpy(eeFullpath, fullpath, len-1);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;
}

static BcmRet eeEnable(const char *name, int isStart)
{
   BcmRet bcmRet = BCMRET_SUCCESS;
   BcmGenericParamInfo *params = NULL;
   unsigned int paramsLen = 0;
   const char *limitSubtree = {"Device.SoftwareModules.ExecEnv."};
   char *fullpath = NULL;
   char *nextFullpath = NULL;
   char paramValue[BUFLEN_1024] = {0};
   char paramName[BUFLEN_1024] = {0};
   BcmGenericParamInfo setparam;
   bool eeEnable = false;
   bool found = false;

   /* find the EE instance by name */
   fullpath = cmsMem_strdup(limitSubtree);
   while (found == false &&
          (bcmRet = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                           OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                           &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee Name */
      getParamValue(params, paramsLen, "Name",
                    paramValue, sizeof(paramValue));

      if (strcmp(paramValue, name) == 0)
      {
         /* this EE instance has the matching name, vendor and version */
         found = TRUE;

         /* get ee Enable */
         getParamValue(params, paramsLen, "Enable",
                       paramValue, sizeof(paramValue));
         eeEnable = (bool)strtoul(paramValue, NULL, 10);

         memset(&setparam, 0, sizeof(BcmGenericParamInfo));

         if (isStart)
         {
            /* if EE is currently enable, do nothing */
            if (eeEnable == false)
            {
               setparam.value = cmsMem_strdup("1");
            }

         }
         else
         {
            /* if EE is currently disable, do nothing */
            if (eeEnable == true)
            {
               setparam.value = cmsMem_strdup("0");
            }

         }

         if (setparam.value != NULL)
         {
            snprintf(paramName, sizeof(paramName), "%sEnable", fullpath);
            setparam.fullpath = cmsMem_strdup(paramName);
            setparam.type = cmsMem_strdup("boolean");

            bcmRet = zbus_out_setParameterValues(zbusAddr, &setparam, 1, 0);
            if (bcmRet != BCMRET_SUCCESS)
            {
               bcmuLog_error("  Failed to set EE Enable to %s\n", setparam.value);
            }

            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.fullpath);
            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.type);
            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.value);
         }
      }

      cmsUtl_freeParamInfoArray(&params, paramsLen);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (!found || bcmRet != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed! found<%d> ret<%d>", found, bcmRet);
      bcmRet = BCMRET_INTERNAL_ERROR;
   }

   return bcmRet;
}

static BcmRet euStateChange(const char *euid, int isStart)
{
   BcmRet ret;
   BcmGenericParamInfo *params = NULL;
   unsigned int paramsLen = 0;
   const char *limitSubtree = {"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath = NULL;
   char *nextFullpath = NULL;
   char paramValue[BUFLEN_1024] = {0};
   char paramName[BUFLEN_1024] = {0};
   BcmGenericParamInfo setparam;
   bool found = false;

   /* find the EU instance by euid */
   fullpath = cmsMem_strdup(limitSubtree);
   while (found == false &&
          (ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                        OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                        &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      getParamValue(params, paramsLen, "EUID",
                    paramValue, sizeof(paramValue));

      if (strcmp(paramValue, euid) == 0)
      {
         found = TRUE;
         /* get eu RequestedState */
         getParamValue(params, paramsLen, "RequestedState",
                       paramValue, sizeof(paramValue));
         memset(&setparam, 0, sizeof(BcmGenericParamInfo));

         if (isStart)
         {
            /* if eu is currently active, do nothing */
            if (strcmp(paramValue, MDMVS_ACTIVE) != 0)
               setparam.value = cmsMem_strdup(MDMVS_ACTIVE);
         }
         else
         {
            /* if eu is currently idle, do nothing */
            if (strcmp(paramValue, MDMVS_IDLE) != 0)
               setparam.value = cmsMem_strdup(MDMVS_IDLE);
         }

         if (setparam.value != NULL)
         {
            snprintf(paramName, sizeof(paramName), "%sRequestedState", fullpath);
            setparam.fullpath = cmsMem_strdup(paramName);
            setparam.type = cmsMem_strdup("string");

            ret = zbus_out_setParameterValues(zbusAddr, &setparam, 1, 0);
            if (ret != BCMRET_SUCCESS)
            {
               bcmuLog_error("Failed to set EU RequestedState to %s", setparam.value);
            }

            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.fullpath);
            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.type);
            CMSMEM_FREE_BUF_AND_NULL_PTR(setparam.value);
         }
      }

      cmsUtl_freeParamInfoArray(&params, paramsLen);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (!found || ret != BCMRET_SUCCESS)
   {
      if (isStart)
         bcmuLog_error("Failed to start EU with euid<%s>, ret<%d>", euid, ret);
      else
         bcmuLog_error("Failed to stop EU with euid<%s>, ret<%d>", euid, ret);
   }

   return ret;
}

static BcmRet getOpsProxyHandle(void)
{
   ZbusAddr dest;

   snprintf(dest.busName, sizeof(dest.busName), "%s", OPENPLAT_MD_BUS_NAME);
   snprintf(dest.objPath, sizeof(dest.objPath), "%s", OPENPLAT_MD_OBJECT_PATH);
   snprintf(dest.intfName, sizeof(dest.intfName), "%s",
            OPENPLAT_MD_MODSW_INTERFACE);

   ops_proxy = dbusIntf_getOutboundHandle(&dest);
   if (ops_proxy == NULL)
   {
      bcmuLog_error("could not get handle to %s", dest.busName);
      return BCMRET_INTERNAL_ERROR;
   }

   return BCMRET_SUCCESS;
}

static BcmRet bus_freeOutboundHandle(void)
{
   BcmRet ret = BCMRET_SUCCESS;

   if (ops_proxy)
   {
      dbusIntf_freeOutboundHandle(ops_proxy);
   }

   return ret;
}

static BcmRet invokeDuStateChange(DutStateChange_t arg)
{
   BcmRet ret = BCMRET_SUCCESS;
   unsigned int resp_id = 0;
   GVariant *result = NULL;
   GError *error = NULL;

   bcmuLog_debug("enter");

   ret = getOpsProxyHandle();

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("failed to get ops_proxy");
      return ret;
   }

   /* If ChangeDuState is invoked from BAS-P, the last 4 parameters are not
    * supported:
    * requiredRoles (empty string), optionalRoles (empty string), privileged (0), 
    * and registerTrustPaths (empty string)
    * Last argument is introduced to inform openplat whether this is triggered
    * by CWMP (0) or USP (1)
    */
   result = g_dbus_proxy_call_sync(ops_proxy, "ChangeDuState",
                                   g_variant_new ("(isssssssssisi)", 1,
                                                  arg.operation, arg.URL,
                                                  arg.UUID, arg.username,
                                                  arg.password, arg.eeRef,
                                                  arg.version,"", "", 0,
                                                  "", OPS_CWMP_METHOD),
                                   G_DBUS_CALL_FLAGS_NONE,
                                   60000, NULL, &error);

   if (error != NULL)
   {
      bcmuLog_error("g_dbus_proxy_call_sync error: %s\n", error->message);
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   g_variant_get(result, "(ui)", &ret, &resp_id);

out:
   if (error != NULL)
      g_clear_error (&error);

   if (result != NULL)
      g_variant_unref(result);

   bus_freeOutboundHandle();

   return ret;
}

BcmRet init()
{
   zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_OPENPLAT);
   return BCMRET_SUCCESS;
}

/* command to install DU package. Its format should be:
 * request LCM InstallDU url='url' user='username' passwd='password' ee='name of ee'
 * where url is mandatory, but user, passwd, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz
 */
void cmdService_install(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *url = NULL, *user = NULL, *passwd = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat InstallDU service is requested.\n"));

    if (!input)
    {
        strncpy(msg, "Error: InstallDU is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        strncpy(msg, "Error: cannot InstallDU without URL information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    strncpy(arg.operation, "install", sizeof(arg.operation));
    strncpy(arg.URL, url, sizeof(arg.URL));

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
    {
        strncpy(arg.username, user, sizeof(arg.username));
    }

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
    {
        strncpy(arg.password, passwd, sizeof(arg.password));
    }

    ee = BAS_Object_GetString(input, "ee");
    if (ee != NULL)
    {
        char eeFullpath[BUFLEN_128]={0};

        ret = getEeFullpath_by_name(ee, eeFullpath,
                                    sizeof(eeFullpath));
        if (ret == BCMRET_SUCCESS)
        {
            strncpy(arg.eeRef, eeFullpath, sizeof(arg.eeRef));
        }
    }

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Package with URL %s is installed successfully.\n",
                 url);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1, "Error: failed to InstallDU package with URL %s.\n",
                 url);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_INSTALL, msg);
    BAS_Message_SetData(resp, root);
}

/* command to uninstall DU package. Its format should be:
 * request LCM Uninstall uuid='uuid' version='version' ee='name of ee'
 * where uuid is mandatory, but version, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM Uninstall uuid="9752de00-aec0-3c8f-aa2d-3c0c42190e7f" version="1.2"
 */
void cmdService_uninstall(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *uuid = NULL, *version = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat Uninstall service is requested.\n"));

    if (!input)
    {
        strncpy(msg, "Error: Uninstall is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    uuid = BAS_Object_GetString(input, "uuid");
    if (uuid == NULL || uuid[0] == '\0')
    {
        strncpy(msg, "Error: cannot Uninstall without UUID information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    strncpy(arg.operation, "uninstall", sizeof(arg.operation));
    strncpy(arg.UUID, uuid, sizeof(arg.UUID));

    version = BAS_Object_GetString(input, "version");
    if (version != NULL)
    {
        strncpy(arg.version, version, sizeof(arg.version));
    }

    ee = BAS_Object_GetString(input, "ee");
    if (ee != NULL)
    {
        char eeFullpath[BUFLEN_128]={0};

        ret = getEeFullpath_by_name(ee, eeFullpath,
                                    sizeof(eeFullpath));
        if (ret == BCMRET_SUCCESS)
        {
            strncpy(arg.eeRef, eeFullpath, sizeof(arg.eeRef));
        }
    }

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Package with UUID %s is uninstalled successfully.\n",
                 uuid);
    }
    else if (ret == BCMRET_UNINSTALL_IN_PROCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Uninstalling package with UUID %s.\n",
                 uuid);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1, "Error %d: failed to uninstall package with UUID %s.\n",
                 ret, uuid);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_UNINSTALL, msg);
    BAS_Message_SetData(resp, root);
}

/* command to update DU package. Its format should be:
 * request LCM Update uuid='uuid' version=<version> url='url' user='username' passwd='password' ee='name of ee'
 * where uuid and url are mandatory, but version, user, passwd, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM Update uuid='055a88d3-3287-3559-92ca-c8229200c43a' url='http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz'
 */
void cmdService_update(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *uuid = NULL, *version = NULL;
    char *url = NULL, *user = NULL, *passwd = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat Update service is requested.\n"));

    if (!input)
    {
        strncpy(msg, "Error: Update is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    uuid = BAS_Object_GetString(input, "uuid");
    if (uuid == NULL || uuid[0] == '\0')
    {
        strncpy(msg, "Error: cannot Update without UUID information.\n",
                sizeof(msg)-1);
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        strncpy(msg, "Error: cannot Update without URL information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    strncpy(arg.operation, "update", sizeof(arg.operation));
    strncpy(arg.UUID, uuid, sizeof(arg.UUID));
    strncpy(arg.URL, url, sizeof(arg.URL));

    version = BAS_Object_GetString(input, "version");
    if (version != NULL)
    {
        strncpy(arg.version, version, sizeof(arg.version));
    }

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
    {
        strncpy(arg.username, user, sizeof(arg.username));
    }

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
    {
        strncpy(arg.password, passwd, sizeof(arg.password));
    }

    ee = BAS_Object_GetString(input, "ee");
    if (ee != NULL)
    {
        char eeFullpath[BUFLEN_128]={0};

        ret = getEeFullpath_by_name(ee, eeFullpath,
                                    sizeof(eeFullpath));
        if (ret == BCMRET_SUCCESS)
        {
            strncpy(arg.eeRef, eeFullpath, sizeof(arg.eeRef));
        }
    }

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Package with UUID %s URL %s is updated successfully.\n",
                 uuid, url);
    }
    else if (ret == BCMRET_UPGRADE_IN_PROCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Updating package with UUID %s.\n",
                 uuid);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error %d: failed to update package with UUID %s URL %s.\n",
                 ret, uuid, url);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_UPDATE, msg);
    BAS_Message_SetData(resp, root);
}

/* command to start/stop eu or ee. Its format should be:
 * request LCM SetRequestedState euid='euid' (or name='name of ee') state='[Idle|Active]'\n"
 * where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n"
 * ex: request LCM SetRequestedState euid='OPS_HOSTEE_spMaster_2.2' state='Active'\n"
 *     request LCM SetRequestedState euid='OPS_HOSTEE_spMaster_2.2' state='Idle'\n"
 *     request LCM SetRequestedState name='ExampleEE3' state='Active'\n"
 *     request LCM SetRequestedState name='ExampleEE3' state='Idle'\n"
 */
void cmdService_setRequestedState(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 euidExist = FALSE, nameExist = FALSE;
    char *euid = NULL, *name = NULL, *state = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat SetRequestedState service is requested.\n"));

    if (!input)
    {
        strncpy(msg, "Error: SetRequestedState is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    state = BAS_Object_GetString(input, "state");
    if (state == NULL || state[0] == '\0')
    {
        strncpy(msg, "Error: cannot SetRequestedState without state information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (strcmp(state, "Idle") != 0 && strcmp(state, "Active") != 0)
    {
        snprintf(msg, sizeof(msg)-1, "Error: State %s must be either Active or Idle.\n",
                 state);
        goto out;
    }

    euid = BAS_Object_GetString(input, "euid");
    if (euid != NULL && euid[0] != '\0')
    {
        euidExist = TRUE;
    }
    name = BAS_Object_GetString(input, "name");
    if (name != NULL && name[0] != '\0')
    {
        nameExist = TRUE;
    }
    if (euidExist == FALSE && nameExist == FALSE)
    {
        strncpy(msg, "Error: cannot SetRequestedState without euid and name information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (euidExist == TRUE && nameExist == TRUE)
    {
        strncpy(msg, "Error: cannot SetRequestedState with both euid and name information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (euidExist == TRUE)
    {
        if (strcmp(state, "Idle") == 0)
        {
            ret = euStateChange(euid, FALSE);
        }
        else if (strcmp(state, "Active") == 0)
        {
            ret = euStateChange(euid, TRUE);
        }

        if (ret == BCMRET_SUCCESS)
        {
            snprintf(msg, sizeof(msg)-1, "%s is set to %s successfully.\n",
                     euid, state);
        }
        else
        {
            snprintf(msg, sizeof(msg)-1, "Error: failed to set %s to %s.\n",
                     euid, state);
        }
    }
    if (nameExist == TRUE)
    {
        if (strcmp(state, "Idle") == 0)
        {
            ret = eeEnable(name, FALSE);
        }
        else if (strcmp(state, "Active") == 0)
        {
            ret = eeEnable(name, TRUE);
        }

        if (ret == BCMRET_SUCCESS)
        {
            snprintf(msg, sizeof(msg)-1, "%s is set to %s successfully.\n",
                     name, state);
        }
        else
        {
            snprintf(msg, sizeof(msg)-1, "Error: failed to set %s to %s.\n",
                     name, state);
        }
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_SET_REQUESTED_STATE, msg);
    BAS_Message_SetData(resp, root);
}

/* In addition to the downloadable packages (software modules),
 * there is a Packages file that has special formatted info of
 * all the downloadable packages. */
static BcmRet downloadPackagesFile
    (const char *url, const char *user, const char *passwd)
{
    BcmRet ret = BCMRET_SUCCESS;
    char repoPkgInfoFile[BUFLEN_128] = {0};
    char file[BUFLEN_1024] = {0};
    char bbcdWorkDir[BUFLEN_128] = {0};
    const char *dataDirName = NULL;
    struct stat statbuf;

    beepParam_getPersistentDirName(&dataDirName);
    snprintf(repoPkgInfoFile, sizeof(repoPkgInfoFile)-1,
             "%s%s/Packages", dataDirName, BBCD_DIR);

    /* always download package file regardless the
     * current url is the same with the previous url */

    /* delete the old package file if it's present */
    if (stat(repoPkgInfoFile, &statbuf) == 0)
        unlink(repoPkgInfoFile);

    if (strcmp(downloadPackagesURL, url) != 0)
    {
        strncpy(downloadPackagesURL, url, sizeof(downloadPackagesURL)-1);
    }

    snprintf(file, sizeof(file)-1, "%s/%s", url, "Packages");

    snprintf(bbcdWorkDir, sizeof(bbcdWorkDir)-1,
             "%s%s/", dataDirName, BBCD_DIR);

    /* download the file from server */
    if (beepPkg_startDownload(file,
                              user,
                              passwd,
                              bbcdWorkDir) != SPDRET_SUCCESS)
    {
        ret = BCMRET_DOWNLOAD_FAILURE;
    }

    return ret;
}

static BcmRet getEEInfoFromFullPath
    (const char *eeFullPath, char *eeName, int eeNameLen,
     char *eeVersion, int eeVersionLen)
{
    char fullpath[BUFLEN_1024+BUFLEN_32] = {0};
    char **fullpathArray = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    BcmGenericParamInfo *params = NULL;
    UINT32 i = 0, len = 0;
    UINT32 numEntries = 2;
    UINT32 paramsLen = 0;

    fullpathArray = (char **) cmsMem_alloc(numEntries * sizeof(char *), ALLOC_ZEROIZE);
    if (fullpathArray == NULL)
    {
        BAS_LOG_ERROR(("Canot allocate memory to get EE info\n"));
        return BCMRET_RESOURCE_EXCEEDED;
    }
    
    for (i = 0; i < numEntries; i++)
    {
        memset(fullpath, 0, sizeof(fullpath));
        if (i == 0)
            snprintf(fullpath, BUFLEN_1024+BUFLEN_32-1, "%s.%s", eeFullPath, "Name");
        else
            snprintf(fullpath, BUFLEN_1024+BUFLEN_32-1, "%s.%s", eeFullPath, "Version");
        len = strlen(fullpath);
        fullpathArray[i] = (char *) cmsMem_alloc(len+1, ALLOC_ZEROIZE);
        strncpy(fullpathArray[i], fullpath, len);
    }

    ret = zbus_out_getParameterValues
        (zbusAddr, (const char **)fullpathArray, numEntries, FALSE,
         OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
    if (ret != BCMRET_SUCCESS)
    {
        BAS_LOG_ERROR(("Error getting value of EE info, ret %d\n", ret));
        return ret;
    }

    if (paramsLen == numEntries)
    {
        strncpy(eeName, params[0].value, eeNameLen);
        strncpy(eeVersion, params[1].value, eeVersionLen);
    }

    cmsUtl_freeParamInfoArray(&params, paramsLen);

    for (i = 0; i < numEntries; i++)
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(fullpathArray[i]);
    }

    return ret;
}

static void isDUInstalledOrUpdatable
    (const char *eeName, const char *eeVersion,
     const char *duName, const char *vendor, const char *version,
     bool *installed, bool *updatable, 
     char *uuid, int uuidLen, char *prevVersion, int prevVersionLen)
{
    BcmRet ret = BCMRET_SUCCESS;
    char *fullpath=NULL;
    char *nextFullpath=NULL;
    char duParamName[BUFLEN_32] = {0};
    char paramVendor[BUFLEN_32] = {0};
    char paramVersion[BUFLEN_32] = {0};
    char paramUUID[BUFLEN_64] = {0};
    char paramExecutionEnvRef[BUFLEN_1024]={0};
    const char *limitSubtree = {"Device.SoftwareModules.DeploymentUnit."};
    BcmGenericParamInfo *params = NULL;
    unsigned int paramsLen = 0;
    bool found = false;

    *installed = false;
    *updatable = false;

    fullpath = cmsMem_strdup(limitSubtree);

    while (found == false &&
           (ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                         OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                         &params, &paramsLen)) == BCMRET_SUCCESS)
    {
        CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
        CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

        getParamValue(params, paramsLen, "ExecutionEnvRef",
                      paramExecutionEnvRef, sizeof(paramExecutionEnvRef));

        if (paramExecutionEnvRef[0] != '\0')
        {
            char eeParamName[BUFLEN_32] = {0};
            char eeParamVersion[BUFLEN_32] = {0};

            getEEInfoFromFullPath(paramExecutionEnvRef,
                                  eeParamName,
                                  sizeof(eeParamName)-1,
                                  eeParamVersion,
                                  sizeof(eeParamVersion)-1);

            getParamValue(params, paramsLen, "UUID",
                          paramUUID, sizeof(paramUUID));
            getParamValue(params, paramsLen, "Name",
                          duParamName, sizeof(duParamName));
            getParamValue(params, paramsLen, "Vendor",
                          paramVendor, sizeof(paramVendor));
            getParamValue(params, paramsLen, "Version",
                          paramVersion, sizeof(paramVersion));

            if (strcmp(eeName, duName) == 0)
            {
                /* EE package has eeName == duName */
                if (strcmp(duName, duParamName) == 0 &&
                    beepUtil_strverscmp(eeVersion, eeParamVersion) <= 0 &&
                    strcmp(vendor, paramVendor) == 0)
                {
                    if (beepUtil_strverscmp(version, paramVersion) == 0)
                    {
                        *installed = true;
                        strncpy(uuid, paramUUID, uuidLen);
                        found = true;
                    }
                    else if (beepUtil_strverscmp(version, paramVersion) > 0)
                    {
                        *updatable = true;
                        strncpy(uuid, paramUUID, uuidLen);
                        strncpy(prevVersion, paramVersion, prevVersionLen);
                        found = true;
                    }
                }
            }
            else
            {
                /* DU package */
                if (strcmp(eeName, eeParamName) == 0 &&
                    beepUtil_strverscmp(eeVersion, eeParamVersion) <= 0 &&
                    strcmp(duName, duParamName) == 0 &&
                    strcmp(vendor, paramVendor) == 0)
                {
                    if (beepUtil_strverscmp(version, paramVersion) == 0)
                    {
                        *installed = true;
                        strncpy(uuid, paramUUID, uuidLen);
                        found = true;
                    }
                    else if (beepUtil_strverscmp(version, paramVersion) > 0)
                    {
                        *updatable = true;
                        strncpy(uuid, paramUUID, uuidLen);
                        strncpy(prevVersion, paramVersion, prevVersionLen);
                        found = true;
                    }
                }
            }
        }

        cmsUtl_freeParamInfoArray(&params, paramsLen);
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);
}

#define PKG_INFO_MAGIC		"BRCMBEEP"

static BcmRet parsePackagesFile(BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_INVALID_PACKAGE_FILE;
    bool addObj = false;
    size_t len = 0;
    ssize_t read = 0;
    const char *dataDirName = NULL;
    char *line = NULL;
    char repoPkgInfoFile[BUFLEN_128] = {0};
    char eeName[BUFLEN_32] = {0};
    char eeVersion[BUFLEN_32] = {0};
    char eeAlias[BUFLEN_128] = {0};
    char duName[BUFLEN_32] = {0};
    char vendor[BUFLEN_32] = {0};
    char version[BUFLEN_32] = {0};
    char uuid[BUFLEN_64] = {0};
    char prevVersion[BUFLEN_32] = {0};
    FILE *fp = NULL;
    BAS_ObjectHandle obj = NULL;

    beepParam_getPersistentDirName(&dataDirName);
    snprintf(repoPkgInfoFile, sizeof(repoPkgInfoFile)-1,
             "%s%s/Packages", dataDirName, BBCD_DIR);

    fp = fopen(repoPkgInfoFile, "r");
    if(!fp)
    {
        BAS_LOG_ERROR(("  Error: No package info file found\n"));
        goto out;
    }
   
    read = getline(&line, &len, fp);
    if (!line) 
        goto out;

    if (strncmp(line, PKG_INFO_MAGIC, strlen(PKG_INFO_MAGIC)) != 0)
    {
        BAS_LOG_ERROR(("  Error: Invalid package info file\n"));
        goto out;
    }   

    /* This API creates the array package and add it to the root object handle. */
    BAS_ArrayHandle packages = BAS_Object_AddArray(root, OPENPLAT_REPO_KEY_FILTER);
    if (packages == NULL)
    {
        BAS_LOG_ERROR(("  BAS_Object_AddArray for packages fail\n"));
        goto out;
    }

    while((read = getline(&line, &len, fp)) != -1)
    {   
        if((line[0] == 0x0A) || (line[0] == 0x0D))
        {
            /* Add installed or updatable parameter to previous obj */
            if (obj != NULL)
            {
                bool installed = false;
                bool updatable = false;

                isDUInstalledOrUpdatable
                    (eeName, eeVersion, duName, vendor, version,
                     &installed, &updatable,
                     uuid, sizeof(uuid)-1,
                     prevVersion, sizeof(prevVersion)-1);

                BAS_Object_AddString(obj, "eeAlias", eeAlias);
                BAS_Object_AddBool(obj, "installed", installed);
                if (installed == true)
                {
                    BAS_Object_AddString(obj, "uuid", uuid);
                }
                else
                {
                    BAS_Object_AddBool(obj, "updatable", updatable);
                    if (updatable == true)
                    {
                        BAS_Object_AddString(obj, "uuid", uuid);
                        BAS_Object_AddString(obj, "prevVersion", prevVersion);
                    }
                }

                /* Add EE Alias */
                if (strcmp(eeName, duName) == 0)
                {
                    /* EE package has its parent as default Host EE */
                    snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, OPS_VERSION);
                }
                else					
                {
                    if (strcmp(eeName, OPS_HOSTEE_NAME) == 0)
                        snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, eeVersion);
                    else
                        snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", eeName, eeVersion);
                }
                BAS_Object_AddString(obj, "eeAlias", eeAlias);
            }

            addObj = true;
        }  
        else
        {      
            line[strlen(line)-1] = '\0';
            char **entry = g_strsplit(line, ":", -1);
            char *key = entry[0];
            char *val = entry[1];

            /* Ignore information if name or value is NULL */
            if (key == NULL || val == NULL)
                continue;

            val = g_strchug(val);

            if (addObj == true)
            {
                /* Add obj to packages */
                obj = BAS_Array_AddObject(packages);
                if (obj == NULL)
                {
                    BAS_LOG_ERROR(("Cannot add obj to packages"));
                    ret = BCMRET_INTERNAL_ERROR;
                    goto out;
                }
                addObj = false;
            }

            if (g_strcmp0(key, "eeName") == 0)
            {
               strncpy(eeName, val, sizeof(eeName)-1);
               BAS_Object_AddString(obj, "eeName", val);
            }
            else if (g_strcmp0(key, "eeVersion") == 0)
            {
               strncpy(eeVersion, val, sizeof(eeVersion)-1);
               BAS_Object_AddString(obj, "eeVersion", val);
            }
            else if (g_strcmp0(key, "pkgName") == 0)
            {
               strncpy(duName, val, sizeof(duName) -1);
               BAS_Object_AddString(obj, "duName", val);
            }
            else if (g_strcmp0(key, "vendor") == 0)
            {
               strncpy(vendor, val, sizeof(vendor)-1);
               BAS_Object_AddString(obj, "vendor", val);
            }
            else if (g_strcmp0(key, "version") == 0)
            {
               strncpy(version, val, sizeof(version)-1);
               BAS_Object_AddString(obj, "version", val);
            }
            else if (g_strcmp0(key, "description") == 0)
            {
               BAS_Object_AddString(obj, "description", val);
            }
            else if (g_strcmp0(key, "file") == 0)
            {
               BAS_Object_AddString(obj, "pkgFile", val);
            }
            else if (g_strcmp0(key, "EEPkg") == 0)
            {
                if (g_strcmp0(val, "yes") == 0)
                {
                    BAS_Object_AddString(obj, "pkgType", "EE");
                    /* EE package. overwrite package name with ee name */
                    BAS_Object_AddString(obj, "duName", eeName);
                }
                else
                    BAS_Object_AddString(obj, "pkgType", "DU");
            }

            g_strfreev(entry);
        }
    }   

    ret = BCMRET_SUCCESS;

out:
    if (line) 
        free(line);
    if (fp)
        fclose(fp);

    return ret;
}

static BcmRet getRepoStatsFromRepoDevice
    (BAS_MessageHandle req, BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_SUCCESS;
    char msg[BUFLEN_1024] = {0};
    char username[BUFLEN_32] = {0};
    char password[BUFLEN_32] = {0};
    char *url = NULL, *user = NULL, *passwd = NULL;
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);

    if (!input)
    {
        strncpy(msg, "Error: GetPackages is requested without input.\n",
                sizeof(msg)-1);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        strncpy(msg, "Error: cannot GetPackages without URL information.\n",
                sizeof(msg)-1);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto out;
    }

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
        strncpy(username, user, sizeof(username)-1);

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
        strncpy(password, passwd, sizeof(password)-1);

    ret = downloadPackagesFile(url, username, password);
    if (ret != BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error: Failed to download packages file from %s.\n", url);
        ret = BCMRET_DOWNLOAD_FAILURE;
        goto out;
    }

    ret = parsePackagesFile(root);
    if (ret != BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error: Failed to parse packages file.\n");
        goto out;
    }

out:
    if (msg[0] != '\0')
    {
        BAS_LOG_MSG(("%s", msg));
        BAS_Object_AddString(root, "reposError", msg);
    }

    return ret;
}

static void getDUStatsFromDevice(BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_SUCCESS;
    char *fullpath = NULL;
    char *nextFullpath = NULL;
    char paramValue[BUFLEN_1024] = {0};
    char msg[BUFLEN_1024] = {0};
    const char *limitSubtree = {"Device.SoftwareModules.DeploymentUnit."};
    BcmGenericParamInfo *params = NULL;
    unsigned int paramsLen = 0;

    /* This API creates the DU list and add it to the root object handle. */
    BAS_ArrayHandle duList = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
    if (duList == NULL)
    {
        strncpy(msg, "Error: BAS_Object_AddArray for duList fail.",
                sizeof(msg)-1);
        BAS_LOG_ERROR((msg));
        goto out;
    }

    fullpath = cmsMem_strdup(limitSubtree);

    while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                         OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                        &params, &paramsLen)) == BCMRET_SUCCESS)
    {
        CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
        CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

        /* Add obj to duList */
        BAS_ObjectHandle obj = BAS_Array_AddObject(duList);
        if (obj == NULL)
        {
            strncpy(msg, "Error: Cannot add obj to duList.",
                    sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            cmsUtl_freeParamInfoArray(&params, paramsLen);
            break;
        }

        getParamValue(params, paramsLen, "ExecutionEnvRef",
                      paramValue, sizeof(paramValue));
        if (paramValue[0] != '\0')
        {
            char eeName[BUFLEN_32] = {0};
            char eeAlias[BUFLEN_1024] = {0};
            char eeVersion[BUFLEN_32] = {0};

            getEEInfoFromFullPath(paramValue,
                                  eeName, sizeof(eeName)-1,
                                  eeVersion, sizeof(eeVersion)-1);

            BAS_Object_AddString(obj, "eeName", eeName);
            if (strcmp(eeName, OPS_HOSTEE_NAME) == 0)
                snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, eeVersion);
            else
                snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", eeName, eeVersion);
            BAS_Object_AddString(obj, "eeAlias", eeAlias);
            BAS_Object_AddString(obj, "eeVersion", eeVersion);
        }

        getParamValue(params, paramsLen, "Name",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "duName", paramValue);
        getParamValue(params, paramsLen, "Resolved",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddBool(obj, "resolved", (bool)strtol(paramValue, NULL, 10));
        getParamValue(params, paramsLen, "Version",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "version", paramValue);
        getParamValue(params, paramsLen, "Vendor",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "vendor", paramValue);
        getParamValue(params, paramsLen, "Description",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "description", paramValue);
        BAS_Object_AddBool(obj, "installed", true);
        getParamValue(params, paramsLen, "UUID",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "uuid", paramValue);
        getParamValue(params, paramsLen, "ExecutionUnitList",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "executionUnitList", paramValue);

        cmsUtl_freeParamInfoArray(&params, paramsLen);
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

out:

    if (msg[0] != '\0')
    {
        BAS_LOG_MSG(("%s", msg));
        BAS_Object_AddString(root, OPENPLAT_DU_KEY_FILTER, msg);
    }
}

static void getEEStatsFromDevice(BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_SUCCESS;
    char *fullpath = NULL;
    char *nextFullpath = NULL;
    char paramValue[BUFLEN_1024] = {0};
    char msg[BUFLEN_1024] = {0};
    const char *limitSubtree = {"Device.SoftwareModules.ExecEnv."};
    BcmGenericParamInfo *params = NULL;
    unsigned int paramsLen = 0;

    /* This API creates the EE list and add it to the root object handle. */
    BAS_ArrayHandle eeList = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
    if (eeList == NULL)
    {
        strncpy(msg, "Error: BAS_Object_AddArray for eeList fail.",
                sizeof(msg)-1);
        BAS_LOG_ERROR((msg));
        goto out;
    }

    fullpath = cmsMem_strdup(limitSubtree);

    while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                         OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                        &params, &paramsLen)) == BCMRET_SUCCESS)
    {
        char eeName[BUFLEN_32] = {0};
        char eeAlias[BUFLEN_128] = {0};
        char eeVersion[BUFLEN_32] = {0};

        CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
        CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

        /* Add obj to eeList */
        BAS_ObjectHandle obj = BAS_Array_AddObject(eeList);
        if (obj == NULL)
        {
            strncpy(msg, "Error: Cannot add obj to eeList.",
                    sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            cmsUtl_freeParamInfoArray(&params, paramsLen);
            break;
        }

        getParamValue(params, paramsLen, "Enable",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddBool(obj, "enable", (bool)strtol(paramValue, NULL, 10));
        getParamValue(params, paramsLen, "Name",
                      eeName, sizeof(eeName));
        BAS_Object_AddString(obj, "name", eeName);
        getParamValue(params, paramsLen, "Version",
                      eeVersion, sizeof(eeVersion));
        if (strcmp(eeName, OPS_HOSTEE_NAME) == 0)
            snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, eeVersion);
        else
            snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", eeName, eeVersion);
        BAS_Object_AddString(obj, "alias", eeAlias);
        BAS_Object_AddString(obj, "version", eeVersion);
        getParamValue(params, paramsLen, "Vendor",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "vendor", paramValue);
        getParamValue(params, paramsLen, "Type",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "description", paramValue);

        cmsUtl_freeParamInfoArray(&params, paramsLen);
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

out:

    if (msg[0] != '\0')
    {
        BAS_LOG_MSG(("%s", msg));
        BAS_Object_AddString(root, OPENPLAT_EE_KEY_FILTER, msg);
    }
}

static void getEUStatsFromDevice(BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_SUCCESS;
    char *fullpath = NULL;
    char *nextFullpath = NULL;
    char paramValue[BUFLEN_1024] = {0};
    char msg[BUFLEN_1024] = {0};
    const char *limitSubtree = {"Device.SoftwareModules.ExecutionUnit."};
    BcmGenericParamInfo *params = NULL;
    unsigned int paramsLen = 0;

    /* This API creates the EU list and add it to the root object handle. */
    BAS_ArrayHandle euList = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
    if (euList == NULL)
    {
        strncpy(msg, "Error: BAS_Object_AddArray for euList fail.",
                sizeof(msg)-1);
        BAS_LOG_ERROR((msg));
        goto out;
    }

    fullpath = cmsMem_strdup(limitSubtree);

    while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree,
                                         OGF_LOCAL_MDM_ONLY, &nextFullpath,
                                        &params, &paramsLen)) == BCMRET_SUCCESS)
    {
        /* Add obj to euList */
        BAS_ObjectHandle obj = BAS_Array_AddObject(euList);
        if (obj == NULL)
        {
            strncpy(msg, "Error: Cannot add obj to euList.",
                    sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            cmsUtl_freeParamInfoArray(&params, paramsLen);
            break;
        }

        CMSMEM_REPLACE_STRING(fullpath, nextFullpath);

        /* remove the last '.' in nextFullpath */
        int len = strlen(nextFullpath) - 1;
        if (nextFullpath[len] == '.')
            nextFullpath[len] = '\0';
        BAS_Object_AddString(obj, "identifier", nextFullpath);
        CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);
        getParamValue(params, paramsLen, "EUID",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "euid", paramValue);
        getParamValue(params, paramsLen, "Name",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "name", paramValue);
        getParamValue(params, paramsLen, "Status",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "status", paramValue);
        getParamValue(params, paramsLen, "AutoStart",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddBool(obj, "autoStart", (bool)strtol(paramValue, NULL, 10));
        getParamValue(params, paramsLen, "Vendor",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "vendor", paramValue);
        getParamValue(params, paramsLen, "Version",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "version", paramValue);
        getParamValue(params, paramsLen, "Description",
                      paramValue, sizeof(paramValue));
        BAS_Object_AddString(obj, "description", paramValue);
        getParamValue(params, paramsLen, "ExecutionEnvRef",
                      paramValue, sizeof(paramValue));
        if (paramValue[0] != '\0')
        {
            char eeName[BUFLEN_32] = {0};
            char eeAlias[BUFLEN_128] = {0};
            char eeVersion[BUFLEN_32] = {0};

            getEEInfoFromFullPath(paramValue,
                                  eeName, sizeof(eeName)-1,
                                  eeVersion, sizeof(eeVersion)-1);
            BAS_Object_AddString(obj, "eeName", eeName);
            if (strcmp(eeName, OPS_HOSTEE_NAME) == 0)
                snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, eeVersion);
            else
                snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", eeName, eeVersion);
            BAS_Object_AddString(obj, "eeAlias", eeAlias);
            BAS_Object_AddString(obj, "eeVersion", eeVersion);
        }

        cmsUtl_freeParamInfoArray(&params, paramsLen);
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

out:
    cmsUtl_freeParamInfoArray(&params, paramsLen);

    if (msg[0] != '\0')
    {
        BAS_LOG_MSG(("%s", msg));
        BAS_Object_AddString(root, OPENPLAT_EU_KEY_FILTER, msg);
    }
}

void opsClient_sendEUStateChangeEvent(const char *name, const char *reason,
                                      const char *time)
{
   if (!is_euCrash_event_enabled && !is_euStopped_event_enabled)
   {
      return;
   }

   if (cmsUtl_strstr(reason, "Crash"))
   {
      if (!cmsUtl_strcmp(reason, "Terminated Crash") ||
          !cmsUtl_strcmp(reason, "Killed Crash"))
      {
         if (is_euStopped_event_enabled)
         {
            char type[BUFLEN_32] = {0};
            char *ptr;

            /* change description from Crash to Stopped */
            cmsUtl_strncpy(type, reason, sizeof(type));
            ptr = cmsUtl_strstr(type, "Crash");
            cmsUtl_strcpy(ptr, "Stopped");
            BAS_ObjectHandle obj = BAS_Object_Create();
            BAS_MessageHandle message = BAS_Message_Create();

            BAS_Object_AddString(obj, "type", type);
            BAS_Object_AddString(obj, "euName", name);
            BAS_Object_AddString(obj, "time", time);

            BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
            BAS_Message_SetName(message, OPENPLAT_EU_STOPPED_EVENT);
            BAS_Message_SetData(message, obj);
            BAS_Service_SendEvent(gClient, gCmdService, message);
         }
      }
      else if (is_euCrash_event_enabled)
      {
         BAS_ObjectHandle obj = BAS_Object_Create();
         BAS_MessageHandle message = BAS_Message_Create();

         BAS_Object_AddString(obj, "type", reason);
         BAS_Object_AddString(obj, "euName", name);
         BAS_Object_AddString(obj, "time", time);

         BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
         BAS_Message_SetName(message, OPENPLAT_EU_CRASH_EVENT);
         BAS_Message_SetData(message, obj);
         BAS_Service_SendEvent(gClient, gCmdService, message);
      }
   }

   return;
}

void opsClient_sendDUExceedEvent(int duNum)
{
   if (!is_duExceed_event_enabled)
   {
      return;
   }

   BAS_ObjectHandle obj = BAS_Object_Create();
   BAS_MessageHandle message = BAS_Message_Create();

   BAS_Object_AddInt32(obj, "duMax", duNum);

   BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
   BAS_Message_SetName(message, OPENPLAT_DUEXCEED_EVENT);
   BAS_Message_SetData(message, obj);
   BAS_Service_SendEvent(gClient, gCmdService, message);

   return;
}

/* command to download DU packages file from given URL, username, password,
 * then parse it and return the available Repo packages
 * Its format should be:
 * request OPENPLAT_SERVICE_STATS OPENPLAT_SERVICE_STATS_REPO
 *    url='url of server', user='username', passwd='password'
 * where url is mandatory, user, and passwd are optional.
 * ex: request openplatStats GetStatsRepo url=http://192.168.1.102
 */
void statsService_getStatsRepo
    (BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle root = BAS_Object_Create();

    getRepoStatsFromRepoDevice(req, root);
    getEEStatsFromDevice(root);

    BAS_Message_SetData(resp, root);
}

/* command to get DU, or EU information with the list of EE aliases
 * Its format should be:
 * request OPENPLAT_SERVICE_STATS OPENPLAT_SERVICE_STATS_DEVICE
 *    type='du or eu'
 * where type is optional, and can be either du or eu. When type
 * is obmitted both du and eu information are retrieved.
 * when type is DU the following information is returned:
 *    - DU List for showing DU information
 *    - EE List for filter display
 * when type is EU the following information is returned:
 *    - DU List for retrieving the resolve flag
 *    - EU List for showing EU information
 *    - EE List for filter display
 * ex: request openplatStats GetStatsDevice
 * ex: request openplatStats GetStatsDevice du
 * ex: request openplatStats GetStatsDevice eu
 */
void statsService_getStatsDevice
    (BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *type = NULL;
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    BAS_ObjectHandle root = BAS_Object_Create();

    type = BAS_Object_GetString(input, "type");

    if (type == NULL || type[0] == '\0')
    {
       getDUStatsFromDevice(root);
       getEUStatsFromDevice(root);
       getEEStatsFromDevice(root);
    }
    else if (strstr(type, OPENPLAT_EE_KEY_FILTER))
    {
       getEEStatsFromDevice(root);
    }
    else if (strstr(type, OPENPLAT_DU_KEY_FILTER))
    {
       getDUStatsFromDevice(root);
       getEEStatsFromDevice(root);
    }
    else if (strstr(type, OPENPLAT_EU_KEY_FILTER))
    {
       getDUStatsFromDevice(root);
       getEUStatsFromDevice(root);
       getEEStatsFromDevice(root);
    }
    else
    {
        char msg[BUFLEN_1024] = {0};

        snprintf(msg, sizeof(msg)-1,
                 "Error: GetStatsDevice failed: invalid type <%s>. \
Type can be either empty, du, eu.", type );
        BAS_LOG_ERROR(("%s", msg));
        BAS_Object_AddString(root, "errMsg", msg);
    }

    BAS_Message_SetData(resp, root);
}

void trimTailedSpaceOrNewline(char *str)
{
   char *end;

   if (str == NULL)
      return;

   end = str + strlen(str) - 1;

   while(end > str && (isspace((unsigned char)*end) || *end == '\n'))
      end--;

   end[1] = '\0';

   return;
}

static void get_log(const char *logfile, BAS_ObjectHandle root)
{
   FILE *fp = NULL;
   BAS_ArrayHandle array;

   if (!strncmp(logfile, BEEP_DEBUG_EE_LOG, sizeof(BEEP_DEBUG_EE_LOG)))
   {
      array = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
   }
   else if (!strncmp(logfile, BEEP_DEBUG_DU_LOG, sizeof(BEEP_DEBUG_DU_LOG)))
   {
      array = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
   }
   else
   {
      array = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
   }

   if (array == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for log fails");
      goto out;
   }

   if ((fp = fopen(logfile, "r")) == NULL)
   {
      bcmuLog_debug("%s not found (may be empty?)", logfile);
   }
   else
   {
      int reqId = 0;
      char line[BUFLEN_256];
      char dateTime[BUFLEN_64];
      char nameStr[BUFLEN_64];
      char operStr[BUFLEN_32];
      char logMsg[BUFLEN_128], *log;

      while (fgets(line, sizeof(line), fp) != NULL)
      {
         BAS_ObjectHandle obj = NULL;

         memset(dateTime, 0, sizeof(dateTime));
         memset(nameStr, 0, sizeof(nameStr));
         memset(operStr, 0, sizeof(operStr));
         memset(logMsg, 0, sizeof(logMsg));

         sscanf(line, "%63[^|]%*c %d | %63[^|]%*c %31[^|]%*c", dateTime, &reqId,
                nameStr, operStr);

         log = strrchr(line,'|');
         if(log != NULL)
         {
            log += 2;
            strncpy(logMsg, log, sizeof(logMsg)-1);
            logMsg[sizeof(logMsg)-1] = '\0';
         }

         obj = BAS_Array_AddObject(array);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to array");
            break;
         }

         trimTailedSpaceOrNewline(dateTime);
         trimTailedSpaceOrNewline(nameStr);
         trimTailedSpaceOrNewline(operStr);
         trimTailedSpaceOrNewline(logMsg);

         BAS_Object_AddString(obj, "dateTime", dateTime);
         BAS_Object_AddString(obj, "name", nameStr);
         BAS_Object_AddString(obj, "operation", operStr);
         BAS_Object_AddString(obj, "message", logMsg);
      }

      fclose(fp);
   }

out:
   return;
}

void statsService_getLog(BAS_MessageHandle req, BAS_MessageHandle resp,
                         void *context)
{
    char *type = NULL;
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat GetLog service is requested.\n"));

    type = BAS_Object_GetString(input, "type");
    if (type == NULL || type[0] == '\0')
    {
       get_log(BEEP_DEBUG_EE_LOG, root);
       get_log(BEEP_DEBUG_DU_LOG, root);
       get_log(BEEP_DEBUG_EU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_DU_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_DU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_EU_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_EU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_EE_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_EE_LOG, root);
    }

    BAS_Message_SetData(resp, root);
}

static void openplat_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_openplat: Caught signal %d\n", sig));

#ifdef TODO    
    updateOpenplatBasClientStatus(sig);
#endif

    BAS_Client_Stop(gClient);
    BAS_Client_Destroy(gClient);

    exit(0);
}

static void openplat_printUsage(void)
{
    printf(
    "usage: bas_openplat [options]\n"
    "\n"
    "  -h, --help\n"
    "  -d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n"
    "telemetry:\n"
    "  request telemetry getData name=openplat include='[ee|du|eu|help]'\n"
    "    where filter is optional and the filtervalue can be either ee, du, eu, or help\n"
    "\n"
    "commands:\n"
    "  request lcm InstallDU url=url user=username passwd=password ee=name of ee\n"
    "    where url is mandatory, user, passwd, and ee are optional.\n"
    "    ex: request lcm InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz\n"
    "  request lcm Uninstall uuid=uuid version=version ee=name of ee\n"
    "    where uuid is mandatory, version, and ee are optional\n"
    "    ex: request lcm Uninstall uuid=0a6d4df9-da79-393d-a07e-9f3c7623485c version=1.0 ee=ExampleEE3\n"
    "  request lcm Update uuid=uuid version=version url=url user=username passwd=password ee=name of ee\n"
    "    where uuid and url are mandatory, but version, user, passwd, and ee is optional\n"
    "    ex: request lcm Update uuid=055a88d3-3287-3559-92ca-c8229200c43a url=http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz\n"
    "  request lcm SetRequestedState euid=euid (or name=name of ee) state=[Idle|Active]\n"
    "    where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n"
    "    ex: request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Active\n"
    "        request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Idle\n"
    "        request lcm SetRequestedState name=ExampleEE3 state=Active\n"
    "        request lcm SetRequestedState name=ExampleEE3 state=Idle\n"
    "  request openplatStats GetAllStatsFromRepoDevice url=url user=username passwd=password\n"
    "    where url is mandatory, user, and passwd are optional.\n"
    "    ex: request openplatStats GetAllStatsFromRepoDevice url=http://192.168.1.102\n"
    "  request openplatStats GetOperationLogFromDevice  type=ee|du|eu\n"
    "    where type is optional.\n"
    "    ex: request openplatStats GetOperationLogFromDevice type=eu\n"
    "\n");
}

void openplat_disconnect(void* context, void* param)
{
   BAS_LOG_MSG(("Disconnect callback indicates %s service is disconnected\n",
      OPENPLAT_TELEMETRY_NAME));
   return;
}

void openplat_connect(void* context, void* param)
{
   is_euCrash_event_enabled = BAS_Events_GetEnabled(gClient,
                                                    OPENPLAT_EU_CRASH_EVENT);
   is_euStopped_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_EU_STOPPED_EVENT);
   is_duExceed_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_DUEXCEED_EVENT);
   BAS_LOG_MSG(("Connect callback indicates openplat is connected to the basd server\n"));
   return;
}

void openplat_configChanged(void* context, void* param)
{
   is_euCrash_event_enabled = BAS_Events_GetEnabled(gClient,
                                                    OPENPLAT_EU_CRASH_EVENT);
   is_euStopped_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_EU_STOPPED_EVENT);
   is_duExceed_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_DUEXCEED_EVENT);
   BAS_LOG_MSG(("Openplat config changed callback entry\n"));
   return;
}

void opsClient_stop(void)
{
    BAS_Client_Stop(gClient);
    BAS_Client_Destroy(gClient);
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugError;
    struct sigaction sigIntHandler;
    BAS_ClientOptions options;

    // SigHandler Init
    sigIntHandler.sa_handler = openplat_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);
    sigaction(SIGILL, &sigIntHandler, NULL);
    sigaction(SIGABRT, &sigIntHandler, NULL);
    sigaction(SIGFPE, &sigIntHandler, NULL);
    sigaction(SIGSEGV, &sigIntHandler, NULL);
    sigaction(SIGPIPE, &sigIntHandler, NULL);        
    sigaction(SIGBUS, &sigIntHandler, NULL);
    sigaction(SIGXCPU, &sigIntHandler, NULL);
    sigaction(SIGXFSZ, &sigIntHandler, NULL);
    
    // Args Parse
    while (argc > curarg)
    {
        if (!strcmp(argv[curarg], "--help") || !strcmp(argv[curarg], "-h"))
        {
            openplat_printUsage();
            return 0;
        }
        else if ((!strcmp(argv[curarg], "--debug") || !strcmp(argv[curarg], "-d"))
                && argc > curarg+1)
        {
            debug = atoi(argv[++curarg]);            
        }
        curarg++;
    }

    // Set BAS log level
    BAS_Log_SetLevel(debug);

    // Init, create, and start client
    BAS_Client_GetDefaultOptions(&options);
    gClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(gClient,openplat_connect,NULL);
    BAS_Client_AddDisconnectCallback(gClient,openplat_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(gClient,openplat_configChanged,NULL);

    // Register datasets that is supported by openplat
    gDataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(gDataService, OPENPLAT_TELEMETRY_NAME, openplat_handler);

    // Create lcm service that is supported by openplat
    gCmdService = BAS_Service_Create(OPENPLAT_SERVICE_LCM);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_INSTALL,
                          cmdService_install,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_UNINSTALL,
                          cmdService_uninstall,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_UPDATE,
                          cmdService_update,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_SET_REQUESTED_STATE,
                          cmdService_setRequestedState,NULL);

    // Create stats service that is supported by openplat
    gStatsService = BAS_Service_Create(OPENPLAT_SERVICE_STATS);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_REPO,
                          statsService_getStatsRepo,NULL);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_DEVICE,
                          statsService_getStatsDevice,NULL);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_GET_LOG,
                          statsService_getLog,NULL);
    BAS_Client_AddService(gClient, gDataService);      
    BAS_Client_AddService(gClient, gCmdService);
    BAS_Client_AddService(gClient, gStatsService);
    BAS_Client_Start(gClient);
    
    if (opsClient_sys_init(argc, argv) == BCMRET_SUCCESS)
    {
        opsClient_sys_main();
    }

    opsClient_stop();
}

#ifdef TODO
static updateOpenplatBasClientStatus(sig)
{
   /* since openplat client has access to the MDM, it will update the status, time change and
    * the reason ASAP before exiting.   For other clients, these info would need to be 
    * written to a file /var/clientName/statushistory for STL to read.
    */
   
}
#endif
