/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom Corporation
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



#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

#include "mdm_validstrings.h"
#include "bcm_retcodes.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_zbus_intf.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "beep.h"
#include "config.h"
#include "log.h"
#include "cms_obj.h"


const ZbusAddr *zbusAddr=NULL;


BcmRet zbus_init(void)
{
   BcmRet ret=BCMRET_SUCCESS;

   zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_OPENPLAT);
   if (zbusAddr == NULL)
   {
      bbcLog_error("  Failed to get ZbusAddr for OPENPLAT_MD\n");
      ret = BCMRET_INTERNAL_ERROR;
   }
   return ret;

}  /* End of zbus_init() */


BcmRet getParamValue(const BcmGenericParamInfo *params,
                     const unsigned int paramsLen,
                     const char *paramName,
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
      
      if (cmsUtl_strcmp(++dot_p, paramName) == 0)
      {
         strncpy(paramValue, params[i].value, len-1);
         ret = BCMRET_SUCCESS;
         break;
      }
   }

   return ret;

}  /* End of getParamValue() */


BcmRet getEeFullpath_by_name(const char *name,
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
      bbcLog_error("  Name of execution environment cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   if (eeFullpath == NULL || len == 0)
   {
      bbcLog_error("  Full path of execution environment cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   /* initialize full path */
   eeFullpath[0] = '\0';

   /* find EE instance by Name */   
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
      if (cmsUtl_strcmp(paramValue, name) != 0)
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

   if (!found)
   {
      bbcLog_error("  Cannot find execution environment name %s.\n", name);
   }

   return ret;

}  /* End of getEeFullpath_by_name() */


BcmRet getEeFullpath_by_containerName(const char *containerName,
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

   if (containerName == NULL)
   {
      bbcLog_error("  Container name of execution environment cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   if (eeFullpath == NULL || len == 0)
   {
      bbcLog_error("  Full path of execution environment cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   /* initialize full path */
   eeFullpath[0] = '\0';
   
   /* find EE instance by container name */   
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get ee Container Name */
      ret = getParamValue(params, paramsLen, "X_BROADCOM_COM_ContainerName",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EE Container Name\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, containerName) != 0)
         goto loopend;

      /* this is the EE instance with matching container name */
      found = TRUE;

      strncpy(eeFullpath, fullpath, len-1);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_info("  Cannot find EE with container name %s.\n", containerName);
   }

   return ret;

}  /* End of getEeFullpath_by_containerName() */


BcmRet getEeContainerName_by_euid(const char *euid,
                                  char *containerName, unsigned int len)
{
   BcmRet ret = BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   char paramName[BUFLEN_1024]={0};
   const char *paramName_p=(char *)paramName;
   const char *limitSubtree={"Device.SoftwareModules.ExecutionUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   char eeFullpath[BUFLEN_1024]={0};
   char eeStatus[BUFLEN_32]={0};
   char eeContName[BUFLEN_64]={0};
   bool eeEnable=FALSE;
   bool found=FALSE;

   if (euid == NULL)
   {
      bbcLog_error("  euid cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   if (containerName == NULL || len == 0)
   {
      bbcLog_error("  containerName cannot be NULL.\n");
      return BCMRET_INVALID_ARGUMENTS;
   }

   /* initialize containerName */
   containerName[0] = '\0';

   /* find EU instance by EUID */   
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get eu EUID */
      ret = getParamValue(params, paramsLen, "EUID",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU EUID\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, euid) != 0)
         goto loopend;

      /* this is the EU instance with matching EUID */
      found = TRUE;

      /* get eu ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get EU ExecutionEnvRef\n");
         goto loopend;
      }
      strncpy(eeFullpath, paramValue, sizeof(eeFullpath)-1);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_info("  Cannot find ExecutionEnvRef by euid %s.\n", euid);
      return ret;
   }
   if (strlen(eeFullpath) == 0)
   {
      bbcLog_error("  EU ExecutionEnvRef is empty.\n");
      return BCMRET_INTERNAL_ERROR;
   }

   /* get ee Enable */
   strncpy(paramName, eeFullpath, sizeof(paramName)-1);
   strcat(paramName, ".Enable");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_error("  Failed to get parameter %s\n", paramName);
      return ret;
   }
   eeEnable = (bool)strtoul(params[0].value, NULL, 10);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   /* get ee Status */
   strncpy(paramName, eeFullpath, sizeof(paramName)-1);
   strcat(paramName, ".Status");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_error("  Failed to get parameter %s\n", paramName);
      return ret;
   }
   strncpy(eeStatus, params[0].value, sizeof(eeStatus)-1);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   /* get ee ContName */
   strncpy(paramName, eeFullpath, sizeof(paramName)-1);
   strcat(paramName, ".X_BROADCOM_COM_ContainerName");
   ret = zbus_out_getParameterValues(zbusAddr, &paramName_p, 1, TRUE, OGF_LOCAL_MDM_ONLY, &params, &paramsLen);
   if (ret != BCMRET_SUCCESS)
   {
      bbcLog_error("  Failed to get parameter %s\n", paramName);
      return ret;
   }
   strncpy(eeContName, params[0].value, sizeof(eeContName)-1);
   cmsUtl_freeParamInfoArray(&params, paramsLen);

   if (eeEnable == TRUE &&
       cmsUtl_strcmp(eeStatus, MDMVS_UP) == 0 &&
       eeContName[0] != '\0')
   {
      strncpy(containerName, eeContName, len-1);
   }

   return ret;

}  /* End of bbcd2_getEeContainerName_by_euid() */


BcmRet getDuUsernamePassword(const char *uuid, const char *version,
                             const char *execEnvRef,
                             char *username, unsigned int usernameLen,
                             char *password, unsigned int passwordLen)
{
   BcmRet ret=BCMRET_SUCCESS;
   BcmGenericParamInfo *params=NULL;
   unsigned int paramsLen=0;
   const char *limitSubtree={"Device.SoftwareModules.DeploymentUnit."};
   char *fullpath=NULL;
   char *nextFullpath=NULL;
   char paramValue[BUFLEN_1024]={0};
   bool found=FALSE;

   username[0] = '\0';
   password[0] = '\0';

   /* find DU instance by uuid, version and execEnvRef */
   fullpath = cmsMem_strdup(limitSubtree);
   while ((ret = zbus_out_getNextObject(zbusAddr, fullpath, limitSubtree, OGF_LOCAL_MDM_ONLY,
                        &nextFullpath, &params, &paramsLen)) == BCMRET_SUCCESS)
   {
      CMSMEM_REPLACE_STRING(fullpath, nextFullpath);
      CMSMEM_FREE_BUF_AND_NULL_PTR(nextFullpath);

      /* get du UUID */
      ret = getParamValue(params, paramsLen, "UUID",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU UUID\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, uuid) != 0)
         goto loopend;

      /* get du Version */
      ret = getParamValue(params, paramsLen, "Version",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU Version\n");
         goto loopend;
      }
      if (cmsUtl_strcmp(paramValue, version) != 0)
         goto loopend;

      /* get du ExecutionEnvRef */
      ret = getParamValue(params, paramsLen, "ExecutionEnvRef",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU ExecutionEnvRef\n");
         goto loopend;
      }
      if (cmsUtl_strncmp(paramValue, execEnvRef, strlen(paramValue)) != 0)
         goto loopend;

      /* this DU instance has the matching UUID, Version and ExecutionEnvRef */
      found = TRUE;

      /* get du username */
      ret = getParamValue(params, paramsLen, "X_BROADCOM_COM_Username",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU username\n");
         goto loopend;
      }
      strncpy(username, paramValue, sizeof(usernameLen)-1);

      /* get du password */
      ret = getParamValue(params, paramsLen, "X_BROADCOM_COM_Password",
                          paramValue, sizeof(paramValue));
      if (ret != BCMRET_SUCCESS)
      {
         bbcLog_error("  Failed to get DU password\n");
         goto loopend;
      }
      strncpy(password, paramValue, sizeof(passwordLen)-1);

loopend:
      cmsUtl_freeParamInfoArray(&params, paramsLen);
      if (found || ret != BCMRET_SUCCESS)
         break;
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);

   return ret;

}  /* End of getDuUsernamePassword() */
