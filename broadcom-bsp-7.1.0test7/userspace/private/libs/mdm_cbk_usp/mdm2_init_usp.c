/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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
 *
 ************************************************************************/

#ifdef DMP_DEVICE2_LOCALAGENT_1

/*!\file mdm2_init_usp.c
 * \brief MDM initialization for PURE181 Device based tree,
 *        LocalAgent objects.
 *
 */

#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "mdm.h"
#include "mdm_private.h"
#include "bcm_boardutils.h"

// This is a file generated from the data model.
// It is now in $(BCM_FSBUILD_DIR)/private/include.
#include "mdm_cbk_usp/mdm2_oidInfoArray.c"

/* these are the well known paths specified in the TR369 specification. */
#define USP_BROKER_AGENT_PATH "/var/run/usp/broker_agent_path"
#define USP_BROKER_CONTROLLER_PATH "/var/run/usp/broker_controller_path"

/* these paths are not specified by TR369 - they are additional sockets we provision
 * with AuthRequired=true, for testing the UDS Auth feature (Device.UnixDomainSockets.Authentication /
 * Device.TestUDS.Auth()). */
#define USP_BROKER_AGENT_AUTH_PATH "/var/run/usp/sockets/authenticated/broker_agent/broker_agent_path"
#define USP_BROKER_CONTROLLER_AUTH_PATH "/var/run/usp/sockets/authenticated/broker_controller/broker_controller_path"

#if defined(DMP_DEVICE2_UDSAGENT_1) || defined(DMP_DEVICE2_UDSCONTROLLER_1)
/* Adds a Device.LocalAgent.MTP.{i} entry referencing the given UnixDomainSocket instance, and
 * increments Device.LocalAgent.MTPNumberOfEntries. Needed because obuspa classifies a
 * UnixDomainSocket instance as the Broker's Agent path by checking whether any
 * Device.LocalAgent.MTP.{i} references it (DEVICE_MTP_CalcUdsPathType(), device_mtp.c) instead
 * of matching the socket path string - without this, classification always defaults to
 * "Controller path", breaking USP Services that connect on the Broker's agent socket(s).
 */
static CmsRet mdm_addUdsAgentMtpEntry(const MdmPathDescriptor *udsPathDesc)
{
   CmsRet ret;
   char *udsFullPath = NULL;
   MdmPathDescriptor mtpPathDesc;
   Dev2LocalagentMtpObject *mtpObj = NULL;
   Dev2LocalagentMtpUdsObject *mtpUdsObj = NULL;
   InstanceIdStack agentIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2LocalagentObject *freshAgentObj = NULL;

   if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(udsPathDesc, &udsFullPath)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get full path of UDS socket, ret=%d", ret);
      return ret;
   }

   INIT_PATH_DESCRIPTOR(&mtpPathDesc);
   mtpPathDesc.oid = MDMOID_DEV2_LOCALAGENT_MTP;
   INIT_INSTANCE_ID_STACK(&mtpPathDesc.iidStack);

   if ((ret = mdm_addObjectInstance(&mtpPathDesc, NULL, NULL)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not add UDS MTP entry, ret=%d", ret);
      CMSMEM_FREE_BUF_AND_NULL_PTR(udsFullPath);
      return ret;
   }

   if ((ret = mdm_getObject(MDMOID_DEV2_LOCALAGENT_MTP, &mtpPathDesc.iidStack,
                            (void **) &mtpObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get MTP obj, ret=%d", ret);
      CMSMEM_FREE_BUF_AND_NULL_PTR(udsFullPath);
      return ret;
   }

   CMSMEM_REPLACE_STRING_FLAGS(mtpObj->protocol, MDMVS_UDS, mdmLibCtx.allocFlags);
   mtpObj->enable = TRUE;

   if ((ret = mdm_setObject((void **)&mtpObj, &mtpPathDesc.iidStack,
                            FALSE)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set MTP obj, ret=%d", ret);
   }
   cmsObj_free((void **) &mtpObj);

   if ((ret = mdm_getObject(MDMOID_DEV2_LOCALAGENT_MTP_UDS, &mtpPathDesc.iidStack,
                            (void **) &mtpUdsObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get MTP UDS obj, ret=%d", ret);
      CMSMEM_FREE_BUF_AND_NULL_PTR(udsFullPath);
      return ret;
   }

   CMSMEM_REPLACE_STRING_FLAGS(mtpUdsObj->unixDomainSocketRef, udsFullPath,
                               mdmLibCtx.allocFlags);

   if ((ret = mdm_setObject((void **)&mtpUdsObj, &mtpPathDesc.iidStack,
                            FALSE)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set MTP UDS obj, ret=%d", ret);
   }
   cmsObj_free((void **) &mtpUdsObj);

   CMSMEM_FREE_BUF_AND_NULL_PTR(udsFullPath);

   if ((ret = mdm_getObject(MDMOID_DEV2_LOCALAGENT, &agentIidStack,
                            (void **) &freshAgentObj)) == CMSRET_SUCCESS)
   {
      freshAgentObj->MTPNumberOfEntries++;
      if ((ret = mdm_setObject((void **)&freshAgentObj, &agentIidStack,
                               FALSE)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set LOCALAGENT MTPNumberOfEntries, ret=%d", ret);
      }
      cmsObj_free((void **) &freshAgentObj);
   }
   else
   {
      cmsLog_error("Failed to get LOCALAGENT obj for MTPNumberOfEntries, ret=%d", ret);
   }

   return CMSRET_SUCCESS;
}
#endif

static CmsRet mdm_addDefaultUspAgentObjects(void)
{
   CmsRet ret=CMSRET_SUCCESS;
   Dev2LocalagentObject *agentObj=NULL;
#if defined(DMP_DEVICE2_UDSAGENT_1) || defined(DMP_DEVICE2_UDSCONTROLLER_1)
   Dev2UnixDomainSocketsUDSObject *udsObj=NULL;
   Dev2UnixDomainSocketsObject *unixDomainSocketObj = NULL;
   int numUdsAdded=0;
   UBOOL8 addBrokerAgent=TRUE;
   UBOOL8 addBrokerController=TRUE;
   UBOOL8 addBrokerAgentAuth=TRUE;
   UBOOL8 addBrokerControllerAuth=TRUE;
#endif
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   char buf[BUFLEN_16]={0};
   UINT8 macAddr[6]={0};
   char endpointID[BUFLEN_48]={0};
   char supportedProtocols[BUFLEN_1024]={0};

   ret = mdm_getObject(MDMOID_DEV2_LOCALAGENT, &iidStack, (void **)&agentObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Get LOCALAGENT object failed. ret=%d", ret);
      return ret;
   }

   /* endpointID: "os::<oui>-<serialnumber>"
    * serialnumber is the base mac addr of the board.
    * oui is the first 3 bytes of the mac addr.
    */
   devCtl_getBaseMacAddress(macAddr);
   sprintf(buf, "%02x%02x%02x%02x%02x%02x", 
           (unsigned char) macAddr[0], (unsigned char) macAddr[1],
           (unsigned char) macAddr[2], (unsigned char) macAddr[3],
           (unsigned char) macAddr[4], (unsigned char) macAddr[5]);

   snprintf(endpointID, sizeof(endpointID), "os::%.6s-%s", buf, buf);
   REPLACE_STRING_IF_NOT_EQUAL_FLAGS(agentObj->endpointID, endpointID,
                                     mdmLibCtx.allocFlags);

#ifdef DMP_DEVICE2_WEBSOCKETAGENT_1
   strcat(supportedProtocols, MDMVS_WEBSOCKET",");
#endif
#ifdef DMP_DEVICE2_STOMPAGENT_1
   strcat(supportedProtocols, MDMVS_STOMP",");
#endif
#ifdef DMP_DEVICE2_MQTTCLIENTBASE_1
   strcat(supportedProtocols, MDMVS_MQTT",");
#endif
#if defined(DMP_DEVICE2_UDSAGENT_1) || defined(DMP_DEVICE2_UDSCONTROLLER_1)
   strcat(supportedProtocols, MDMVS_UDS",");
#endif

   /* must support at least one protocol */
   if (strlen(supportedProtocols) == 0)
   {
      cmsLog_error("Local agent must support at least one protocol");
      ret = CMSRET_INTERNAL_ERROR;
      goto out;
   }
   /* get rid of the last ',' */
   supportedProtocols[strlen(supportedProtocols)-1] = '\0';

   REPLACE_STRING_IF_NOT_EQUAL_FLAGS(agentObj->supportedProtocols, supportedProtocols,
                                     mdmLibCtx.allocFlags);

   ret = mdm_setObject((void **)&agentObj, &iidStack, FALSE);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Set LOCALAGENT object failed, ret=%d", ret);
   }

#if defined(DMP_DEVICE2_UDSAGENT_1) || defined(DMP_DEVICE2_UDSCONTROLLER_1)
   /* add default UnixDomainSocket objects */
   /* 2 UDS specified in TR369 (the broker agent and broker controller paths) are added by
    * default. In addition, 2 more UDS with AuthRequired=true are added for testing the UDS
    * Auth feature - these authenticated paths are not specified by TR369.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (mdm_getNextObject(MDMOID_UD_S, &iidStack,
                            (void **)&udsObj) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(udsObj->mode, "Listen") &&
          !cmsUtl_strcmp(udsObj->path, USP_BROKER_AGENT_PATH))
      {
         addBrokerAgent = FALSE;
      }

      if (!cmsUtl_strcmp(udsObj->mode, "Listen") &&
          !cmsUtl_strcmp(udsObj->path, USP_BROKER_CONTROLLER_PATH))
      {
         addBrokerController = FALSE;
      }

      if (!cmsUtl_strcmp(udsObj->mode, "Listen") &&
          !cmsUtl_strcmp(udsObj->path, USP_BROKER_AGENT_AUTH_PATH))
      {
         addBrokerAgentAuth = FALSE;
      }

      if (!cmsUtl_strcmp(udsObj->mode, "Listen") &&
          !cmsUtl_strcmp(udsObj->path, USP_BROKER_CONTROLLER_AUTH_PATH))
      {
         addBrokerControllerAuth = FALSE;
      }

      mdm_freeObject((void **)&udsObj);
   }

   if (addBrokerAgent)
   {
      MdmPathDescriptor pathDesc;

      cmsLog_notice("Adding broker agent UDS");

      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_UD_S;
      INIT_INSTANCE_ID_STACK(&pathDesc.iidStack);

      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL))!=CMSRET_SUCCESS)
      {
         cmsLog_error("could not add broker agent UDS, ret=%d", ret);
         goto out;
      }
      
      if ((ret = mdm_getObject(MDMOID_UD_S, &pathDesc.iidStack,
                               (void **) &udsObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get UDS obj, ret=%d", ret);
         goto out;
      }

      CMSMEM_REPLACE_STRING_FLAGS(udsObj->path, USP_BROKER_AGENT_PATH,
                                  mdmLibCtx.allocFlags);
      udsObj->authRequired = 0;
      udsObj->registrationRestricted = 0;
      numUdsAdded++;

      if ((ret = mdm_setObject((void **)&udsObj, &pathDesc.iidStack,
                               FALSE)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set UDS obj, ret=%d", ret);
      }

      /* newer version of obuspa classifies a UnixDomainSocket instance as the Broker's Agent or
       * Controller path by checking whether any Device.LocalAgent.MTP.{i} references it
       * (DEVICE_MTP_CalcUdsPathType(), device_mtp.c) instead of matching the socket path
       * string. Without a LocalAgent.MTP entry pointing at this broker agent UDS instance,
       * that classification always defaults to "Controller path", breaking USP Services
       * that connect on both broker sockets.
       */
      if ((ret = mdm_addUdsAgentMtpEntry(&pathDesc)) != CMSRET_SUCCESS)
      {
         goto out;
      }

      cmsObj_free((void **) &udsObj);
   }

   if (addBrokerAgentAuth)
   {
      MdmPathDescriptor pathDesc;

      cmsLog_notice("Adding authenticated broker agent UDS");

      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_UD_S;
      INIT_INSTANCE_ID_STACK(&pathDesc.iidStack);

      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL))!=CMSRET_SUCCESS)
      {
         cmsLog_error("could not add authenticated broker agent UDS, ret=%d", ret);
         goto out;
      }

      if ((ret = mdm_getObject(MDMOID_UD_S, &pathDesc.iidStack,
                               (void **) &udsObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get UDS obj, ret=%d", ret);
         goto out;
      }

      CMSMEM_REPLACE_STRING_FLAGS(udsObj->path, USP_BROKER_AGENT_AUTH_PATH,
                                  mdmLibCtx.allocFlags);
      udsObj->authRequired = 1;
      udsObj->registrationRestricted = 0;
      numUdsAdded++;

      if ((ret = mdm_setObject((void **)&udsObj, &pathDesc.iidStack,
                               FALSE)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set UDS obj, ret=%d", ret);
      }

      /* same classification requirement as the unauthenticated broker agent path above. */
      if ((ret = mdm_addUdsAgentMtpEntry(&pathDesc)) != CMSRET_SUCCESS)
      {
         goto out;
      }

      cmsObj_free((void **) &udsObj);
   }

   if (addBrokerController)
   {
      MdmPathDescriptor pathDesc;

      cmsLog_notice("Adding broker controller UDS");

      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_UD_S;
      INIT_INSTANCE_ID_STACK(&pathDesc.iidStack);

      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL))!=CMSRET_SUCCESS)
      {
         cmsLog_error("could not add broker agent UDS, ret=%d", ret);
         goto out;
      }
      
      if ((ret = mdm_getObject(MDMOID_UD_S, &pathDesc.iidStack,
                               (void **) &udsObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get UDS obj, ret=%d", ret);
         goto out;
      }

      CMSMEM_REPLACE_STRING_FLAGS(udsObj->path, USP_BROKER_CONTROLLER_PATH,
                                  mdmLibCtx.allocFlags);
      /* default mode is Listen in the XML */
      udsObj->authRequired = 0;
      udsObj->registrationRestricted = 0;
      numUdsAdded++;

      if ((ret = mdm_setObject((void **)&udsObj, &pathDesc.iidStack,
                               FALSE)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set UDS obj, ret=%d", ret);
      }

      cmsObj_free((void **) &udsObj);
   }

   if (addBrokerControllerAuth)
   {
      MdmPathDescriptor pathDesc;

      cmsLog_notice("Adding authenticated broker controller UDS");

      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_UD_S;
      INIT_INSTANCE_ID_STACK(&pathDesc.iidStack);

      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL))!=CMSRET_SUCCESS)
      {
         cmsLog_error("could not add authenticated broker controller UDS, ret=%d", ret);
         goto out;
      }

      if ((ret = mdm_getObject(MDMOID_UD_S, &pathDesc.iidStack,
                               (void **) &udsObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get UDS obj, ret=%d", ret);
         goto out;
      }

      CMSMEM_REPLACE_STRING_FLAGS(udsObj->path, USP_BROKER_CONTROLLER_AUTH_PATH,
                                  mdmLibCtx.allocFlags);
      /* default mode is Listen in the XML */
      udsObj->authRequired = 1;
      /* Unlike the other 3 default UDS paths (used by trusted firmware-based USP Services),
       * this authenticated controller path is used for testing the UDS Auth feature, so USP
       * Services registering via it are restricted to the paths granted in the
       * Device.USPServices.Trust table, rather than being allowed to register anything. */
      udsObj->registrationRestricted = 1;
      numUdsAdded++;

      if ((ret = mdm_setObject((void **)&udsObj, &pathDesc.iidStack,
                               FALSE)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set UDS obj, ret=%d", ret);
      }

      cmsObj_free((void **) &udsObj);
   }
   if (numUdsAdded)
   {
       INIT_INSTANCE_ID_STACK(&iidStack);
       if (mdm_getObject(MDMOID_DEV2_UNIX_DOMAIN_SOCKETS, &iidStack, (void **)&unixDomainSocketObj) == CMSRET_SUCCESS)
       {
           unixDomainSocketObj->unixDomainSocketNumberOfEntries += numUdsAdded;
           if ((ret = mdm_setObject((void **)&unixDomainSocketObj, &iidStack,
                                    FALSE)) != CMSRET_SUCCESS)
           {
               cmsLog_error("Failed to set unixDomainSocket obj, ret=%d", ret);
           }
           cmsObj_free((void **)&unixDomainSocketObj);           
       }
   }
#endif
   
out:
   mdm_freeObject((void **)&agentObj);
   return ret;

}  /* End of mdm_addDefaultUspAgentObjects() */


/** This is the "weak" mdm_adjustForHardware_dev2.
 *  It will only be called in a distributed MDM build in the devinfo component.
 */
#pragma weak mdm_adjustForHardware_dev2
CmsRet mdm_adjustForHardware_dev2()
{
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Distributed MDM build: adjustForHardware for USP only");

   mdm_addDefaultUspAgentObjects();

   return ret;
}


#endif  /* DMP_DEVICE2_LOCALAGENT_1 */
