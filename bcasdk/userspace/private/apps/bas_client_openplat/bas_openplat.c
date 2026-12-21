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

#include "bas.h"
#include "bas_client.h"
#include "bas_openplat.h"

#include "bcm_ulog.h"
#include "bcm_zbus_intf.h"   /* for ZbusAddr */
#include "bcm_generic_hal_utils.h"   /* for cmsUtl_freeParamInfoArray */
#include "cms_mem.h"
#include "cms_obj.h"

static void store_exec_env_info
   (BAS_ObjectHandle obj, const char *str_name, const char *str_value)
{
   const char *dot_p = strrchr(str_name, '.');

   if (dot_p == NULL)
      return;

   if (obj == NULL)
      return;

   if (strcmp(dot_p, ".Enable") == 0)
      BAS_Object_AddBool(obj, "enable", (bool)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".Status") == 0)
      BAS_Object_AddString(obj, "status", str_value);
   else if (strcmp(dot_p, ".Reset") == 0)
      BAS_Object_AddBool(obj, "reset", (bool)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".Alias") == 0)
      BAS_Object_AddString(obj, "alias", str_value);
   else if (strcmp(dot_p, ".Name") == 0)
      BAS_Object_AddString(obj, "name", str_value);
   else if (strcmp(dot_p, ".Type") == 0)
   {
      const char *pChar = NULL;
      /* Device.SoftwareModules.ExecEnv.1.Type
       * index_p points to the index number after ExecEnv. */
      const char *index_p = strstr(str_name, "ExecEnv.") + strlen("ExecEnv.") + 1;

      /* only get value of Type parameter at the first level
       * Device.SoftwareModules.ExecEnv.1.Type
       * since Type parameter can be in nested object also such as
       * Device.SoftwareModules.ExecEnv.1.X_BROADCOM_COM_Manifest.Mounts.1.Type */
      for (pChar = index_p;
           pChar != NULL && pChar < dot_p;
           pChar++)
      {
         /* break if characters is not number */
         if (*pChar < '0' || *pChar > '9')
            break;
      }
      if (pChar == dot_p)
         BAS_Object_AddString(obj, "description", str_value);
   }
   else if (strcmp(dot_p, ".InitialRunLevel") == 0)
      BAS_Object_AddInt32(obj, "initialRunLevel", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".RequestedRunLevel") == 0)
      BAS_Object_AddInt32(obj, "requestedRunLevel", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".CurrentRunLevel") == 0)
      BAS_Object_AddInt32(obj, "currentRunLevel", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".InitialExecutionUnitRunLevel") == 0)
      BAS_Object_AddInt32(obj, "initialExecutionUnitRunLevel", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".Vendor") == 0)
      BAS_Object_AddString(obj, "vendor", str_value);
   else if (strcmp(dot_p, ".Version") == 0)
      BAS_Object_AddString(obj, "version", str_value);
   else if (strcmp(dot_p, ".ParentExecEnv") == 0)
      BAS_Object_AddString(obj, "parentExecEnv", str_value);
   else if (strcmp(dot_p, ".AllocatedDiskSpace") == 0)
      BAS_Object_AddInt32(obj, "allocatedDiskSpace", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".AvailableDiskSpace") == 0)
      BAS_Object_AddInt32(obj, "availableDiskSpace", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".AllocatedMemory") == 0)
      BAS_Object_AddInt32(obj, "allocatedMemory", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".AvailableMemory") == 0)
      BAS_Object_AddInt32(obj, "availableMemory", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".X_BROADCOM_COM_ContainerName") == 0)
      BAS_Object_AddString(obj, "containerName", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_MngrAppName") == 0)
      BAS_Object_AddString(obj, "managementAppName", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IsPreinstall") == 0)
      BAS_Object_AddBool(obj, "preinstall", (bool)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".X_BROADCOM_COM_Username") == 0)
      BAS_Object_AddString(obj, "username", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IPv4Addresses") == 0)
      BAS_Object_AddString(obj, "ipv4Addresses", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IPv6Addresses") == 0)
      BAS_Object_AddString(obj,"ipv6Addresses", str_value);
}


static void store_deployment_unit_info
   (BAS_ObjectHandle obj, const char *str_name, const char *str_value)
{
   const char *dot_p = strrchr(str_name, '.');

   if (dot_p == NULL)
      return;

   if (obj == NULL)
      return;

   if (strcmp(dot_p, ".UUID") == 0)
      BAS_Object_AddString(obj, "uuid", str_value);
   else if (strcmp(dot_p, ".DUID") == 0)
      BAS_Object_AddString(obj, "duid", str_value);
   else if (strcmp(dot_p, ".Alias") == 0)
      BAS_Object_AddString(obj, "alias", str_value);
   else if (strcmp(dot_p, ".Name") == 0)
      BAS_Object_AddString(obj, "name", str_value);
   else if (strcmp(dot_p, ".Status") == 0)
      BAS_Object_AddString(obj, "status", str_value);
   else if (strcmp(dot_p, ".Resolved") == 0)
      BAS_Object_AddBool(obj, "resolved", (bool)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".URL") == 0)
      BAS_Object_AddString(obj, "url", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_Username") == 0)
      BAS_Object_AddString(obj, "username", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_Password") == 0)
      BAS_Object_AddString(obj, "password", str_value);
   else if (strcmp(dot_p, ".Description") == 0)
      BAS_Object_AddString(obj, "description", str_value);
   else if (strcmp(dot_p, ".Vendor") == 0)
      BAS_Object_AddString(obj, "vendor", str_value);
   else if (strcmp(dot_p, ".Version") == 0)
      BAS_Object_AddString(obj, "version", str_value);
   else if (strcmp(dot_p, ".ExecutionUnitList") == 0)
      BAS_Object_AddString(obj, "executionUnitList", str_value);
   else if (strcmp(dot_p, ".ExecutionEnvRef") == 0)
      BAS_Object_AddString(obj, "executionEnvRef", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_ExecutionEnvList") == 0)
      BAS_Object_AddString(obj, "executionEnvList", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_startTime") == 0)
      BAS_Object_AddString(obj, "startTime", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_completeTime") == 0)
      BAS_Object_AddString(obj, "completeTime", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IsPreinstall") == 0)
      BAS_Object_AddBool(obj, "preinstall", (bool)strtol(str_value, NULL, 10));
}


static void store_exec_unit_info
   (BAS_ObjectHandle obj, const char *str_name, const char *str_value)
{
   const char *dot_p = strrchr(str_name, '.');

   if (dot_p == NULL)
      return;

   if (obj == NULL)
      return;

   if (strcmp(dot_p, ".EUID") == 0)
      BAS_Object_AddString(obj, "euid", str_value);
   else if (strcmp(dot_p, ".Alias") == 0)
      BAS_Object_AddString(obj, "alias", str_value);
   else if (strcmp(dot_p, ".Name") == 0)
      BAS_Object_AddString(obj, "name", str_value);
   else if (strcmp(dot_p, ".ExecEnvLabel") == 0)
      BAS_Object_AddString(obj, "execEnvLabel", str_value);
   else if (strcmp(dot_p, ".Status") == 0)
      BAS_Object_AddString(obj, "status", str_value);
   else if (strcmp(dot_p, ".ExecutionFaultCode") == 0)
      BAS_Object_AddString(obj, "faultCode", str_value);
   else if (strcmp(dot_p, ".ExecutionFaultMessage") == 0)
      BAS_Object_AddString(obj, "faultMessage", str_value);
   else if (strcmp(dot_p, ".AutoStart") == 0)
      BAS_Object_AddBool(obj, "autoStart", (bool)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".RunLevel") == 0)
      BAS_Object_AddInt32(obj, "runLevel", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".Vendor") == 0)
      BAS_Object_AddString(obj, "vendor", str_value);
   else if (strcmp(dot_p, ".Version") == 0)
      BAS_Object_AddString(obj, "version", str_value);
   else if (strcmp(dot_p, ".Description") == 0)
      BAS_Object_AddString(obj, "description", str_value);
   else if (strcmp(dot_p, ".DiskSpaceInUse") == 0)
      BAS_Object_AddInt32(obj, "diskSpaceInUse", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".MemoryInUse") == 0)
      BAS_Object_AddInt32(obj, "memoryInUse", (int)strtol(str_value, NULL, 10));
   else if (strcmp(dot_p, ".ExecutionEnvRef") == 0)
      BAS_Object_AddString(obj, "executionEnvRef", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_MediaType") == 0)
      BAS_Object_AddString(obj, "mediaType", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_Username") == 0)
      BAS_Object_AddString(obj, "username", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_MngrAppName") == 0)
      BAS_Object_AddString(obj, "managementAppName", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IPv4Addresses") == 0)
      BAS_Object_AddString(obj, "ipv4Addresses", str_value);
   else if (strcmp(dot_p, ".X_BROADCOM_COM_IPv6Addresses") == 0)
      BAS_Object_AddString(obj, "ipv6Addresses", str_value);
}


static BcmRet get_ee_info(const ZbusAddr *zbusAddr, BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   const char *parmName = {"Device.SoftwareModules.ExecEnvNumberOfEntries"};
   const char *objName = {"Device.SoftwareModules.ExecEnv."};
   BcmGenericParamInfo *params = NULL;
   UINT32 paramsLen = 0;
   UINT32 ee_num_entries = 0;
   int i = 0, j = 0;
   char *dot_p = NULL;
   BAS_ObjectHandle obj = NULL;

   ret = zbus_out_getParameterValues(zbusAddr, &parmName, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Error getting parameter %s", parmName);
      return ret;
   }

   ee_num_entries = atoi(params[0].value);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   if (ee_num_entries == 0)
   {
      bcmuLog_notice("  There is no EE in the system\n");
      return BCMRET_SUCCESS;
   }
   
   params = NULL;
   paramsLen = 0;
   ret = zbus_out_getParameterValues(zbusAddr, &objName, 1, FALSE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS || paramsLen == 0)
   {
      bcmuLog_error("Error getting object %s", objName);
      return ret;
   }

   /* Assume internal error if processing of EE info fails in the middle of the way. */
   ret = BCMRET_INTERNAL_ERROR;

   /* This API creates the array EE and add it to the root object handle. */
   BAS_ArrayHandle arrayEE = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
   if (arrayEE == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for EE fails");
      goto out;
   }

   /* go through information */
   for (i = 0, j = 0; j < paramsLen; j++)
   {
      if (params[j].fullpath == NULL || params[j].value == NULL)
         continue;

      dot_p = strrchr(params[j].fullpath, '.');
      if (dot_p == NULL)
         continue;

      /* the first parameter of ExecEnv object is "Enable" */
      if (strcmp(dot_p, ".Enable") == 0)
      {
         if (++i > ee_num_entries)
            break;   /* done. ignore the extra params */

         /* Add obj to arrayEE */
         obj = BAS_Array_AddObject(arrayEE);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayEE");
            break;   /* error. ignore the extra params */
         }

         /* The EE identifier is the full path of the EE in openplat and
          * the row index (in string) of the EE entry of the sqlite EE
          * table in openplat-lite.
          */
         char identifier[BUFLEN_1024] = {0};
         strncpy(identifier, params[j].fullpath, dot_p - params[j].fullpath);
         BAS_Object_AddString(obj, "identifier", identifier);
      }

      store_exec_env_info(obj, params[j].fullpath, params[j].value);
   }
   
   /* Reset to success */
   ret = BCMRET_SUCCESS;

out:
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   return ret;
}


static BcmRet get_du_info(const ZbusAddr *zbusAddr, BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   const char *parmName = {"Device.SoftwareModules.DeploymentUnitNumberOfEntries"};
   const char *objName = {"Device.SoftwareModules.DeploymentUnit."};
   BcmGenericParamInfo *params = NULL;
   UINT32 paramsLen = 0;
   UINT32 du_num_entries = 0;
   int i = 0, j = 0;
   char *dot_p = NULL;
   BAS_ObjectHandle obj = NULL;

   ret = zbus_out_getParameterValues(zbusAddr, &parmName, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Error getting parameter %s", parmName);
      return ret;
   }

   du_num_entries = atoi(params[0].value);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   if (du_num_entries == 0)
   {
      bcmuLog_notice("  There is no DU in the system\n");
      return BCMRET_SUCCESS;
   }

   params = NULL;
   paramsLen = 0;
   ret = zbus_out_getParameterValues(zbusAddr, &objName, 1, FALSE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS || paramsLen == 0)
   {
      bcmuLog_error("Error getting object %s", objName);
      return ret;
   }

   /* Assume internal error if processing of DU info fails in the middle of the way. */
   ret = BCMRET_INTERNAL_ERROR;

   /* This API creates the array DU and add it to the root object handle. */
   BAS_ArrayHandle arrayDU = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
   if (arrayDU == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for DU fails");
      goto out;
   }

   /* go through information */
   for (i = 0, j = 0; j < paramsLen; j++)
   {
      if (params[j].fullpath == NULL || params[j].value == NULL)
         continue;

      dot_p = strrchr(params[j].fullpath, '.');
      if (dot_p == NULL)
         continue;

      /* the first parameter of DeploymentUnit object is "UUID" */
      if (strcmp(dot_p, ".UUID") == 0)
      {
         if (++i > du_num_entries)
            break;   /* done. ignore the extra params */

         /* Add obj to arrayDU */
         obj = BAS_Array_AddObject(arrayDU);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayDU");
            break;   /* error. ignore the extra params */
         }

         /* The DU identifier is the full path of the DU in openplat and
          * the row index (in string) of the DU entry of the sqlite DU
          * table in openplat-lite.
          */
         char identifier[BUFLEN_1024] = {0};
         strncpy(identifier, params[j].fullpath, dot_p - params[j].fullpath);
         BAS_Object_AddString(obj, "identifier", identifier);
      }

      /* Store information to obj */
      store_deployment_unit_info(obj, params[j].fullpath, params[j].value);
   }

   /* Reset to success */
   ret = BCMRET_SUCCESS;

out:
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   return ret;
}


static BcmRet get_eu_info(const ZbusAddr *zbusAddr, BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   const char *parmName = {"Device.SoftwareModules.ExecutionUnitNumberOfEntries"};
   const char *objName = {"Device.SoftwareModules.ExecutionUnit."};
   BcmGenericParamInfo *params = NULL;
   UINT32 paramsLen = 0;
   UINT32 eu_num_entries = 0;
   int i = 0, j = 0;
   char *dot_p = NULL;
   BAS_ObjectHandle obj = NULL;

   ret = zbus_out_getParameterValues(zbusAddr, &parmName, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Error getting parameter %s", parmName);
      return ret;
   }

   eu_num_entries = atoi(params[0].value);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   if (eu_num_entries == 0)
   {
      bcmuLog_notice("  There is no EU in the system\n");
      return BCMRET_SUCCESS;
   }

   params = NULL;
   paramsLen = 0;
   ret = zbus_out_getParameterValues(zbusAddr, &objName, 1, FALSE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS || paramsLen == 0)
   {
      bcmuLog_error("Error getting object %s", objName);
      return ret;
   }

   /*  Assume internal error if processing of EU info fails in the middle of the way. */
   ret = BCMRET_INTERNAL_ERROR;

   /* This API creates the array EU and add it to the root object handle. */
   BAS_ArrayHandle arrayEU = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
   if (arrayEU == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for EU fails");
      goto out;
   }

   /* go through information */
   for (i = 0, j = 0; j < paramsLen; j++)
   {
      if (params[j].fullpath == NULL || params[j].value == NULL)
         continue;

      dot_p = strrchr(params[j].fullpath, '.');
      if (dot_p == NULL)
         continue;

      /* the first parameter of ExecutionUnit object is "EUID" */
      if (strcmp(dot_p, ".EUID") == 0)
      {
         if (++i > eu_num_entries)
            break;   /* done. ignore the extra params */

         /* Add obj to arrayEU */
         obj = BAS_Array_AddObject(arrayEU);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayEU");
            break;   /* error. ignore the extra params */
         }

         /* The EU identifier is the full path of the EU in openplat and
          * the row index (in string) of the EU entry of the sqlite EU
          * table in openplat-lite.
          */
         char identifier[BUFLEN_1024] = {0};
         strncpy(identifier, params[j].fullpath, dot_p - params[j].fullpath);
         BAS_Object_AddString(obj, "identifier", identifier);
      }

      /* Store information to obj */
      store_exec_unit_info(obj, params[j].fullpath, params[j].value);
   }

   /* Reset to success */
   ret = BCMRET_SUCCESS;

out:
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   return ret;
}

void openplat_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   const ZbusAddr *zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_OPENPLAT);
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   if (filter == NULL || filter[0] == '\0')
   {
      get_ee_info(zbusAddr, root);

      get_du_info(zbusAddr, root);

      get_eu_info(zbusAddr, root);
   }
   else if (strstr(filter, OPENPLAT_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
Open Platform data model query:\n\
  request telemetry getData name=openplat for all information,\n\
  request telemetry getData name=openplat include=help for commands usage,\n\
  request telemetry getData name=openplat include=ee for Execution Environments,\n\
  request telemetry getData name=openplat include=du for Deployment Units, and\n\
  request telemetry getData name=openplat include=eu for Execution Units\n\
Open Platform service commands:\n\
  request lcm InstallDU url=url user=username passwd=password ee=name of ee\n\
    where url is mandatory, user, passwd, and ee are optional\n\
    ex: request lcm InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz\n\
  request lcm Uninstall uuid=uuid version=version ee=name of ee\n\
    where uuid is mandatory, version, and ee are optional\n\
    ex: request lcm Uninstall uuid=0a6d4df9-da79-393d-a07e-9f3c7623485c version=1.0 ee=ExampleEE3\n\
  request lcm Update uuid=uuid version=version url=url user=username passwd=password ee=name of ee\n\
    where uuid and url are mandatory, version, user, passwd, and ee are optional\n\
    ex: request lcm Update uuid=055a88d3-3287-3559-92ca-c8229200c43a url=http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz\n\
  request lcm SetRequestedState euid=euid (or name=name of ee) state=[Idle|Active]\n\
    where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n\
    ex: request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Active\n\
        request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Idle\n\
        request lcm SetRequestedState name=ExampleEE3 state=Active\n\
        request lcm SetRequestedState name=ExampleEE3 state=Idle\n\
  request openplatStats GetAllStatsFromRepoDevice url=url user=username passwd=password\n\
    where url is mandatory, user, and passwd are optional\n\
    ex: request openplatStats GetAllStatsFromRepoDevice url=http://192.168.1.102\n\
  request openplatStats GetOperationLogFromDevice type=ee|du|eu\n\
    where type is optional\n\
    ex: request openplatStats GetOperationLogFromDevice type=eu\n";

      BAS_Object_AddString( root, "help", helpStr );
   }
   else if (strstr(filter, OPENPLAT_EE_KEY_FILTER) != NULL)
   {
      get_ee_info(zbusAddr, root);
   }
   else if (strstr(filter, OPENPLAT_DU_KEY_FILTER) != NULL)
   {
      get_du_info(zbusAddr, root);
   }
   else if (strstr(filter, OPENPLAT_EU_KEY_FILTER) != NULL)
   {
      get_eu_info(zbusAddr, root);
   }

   BAS_Message_SetVersion(resp, OPENPLAT_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}
