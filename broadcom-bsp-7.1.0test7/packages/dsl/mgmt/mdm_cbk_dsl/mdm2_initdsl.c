/***********************************************************************
 *
 *  Copyright (c) 2006-2009  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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


#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "mdm.h"
#include "mdm_private.h"
#include "odl.h"
#include "oal.h"
#include "mdm_initdsl.h"
#include "adslctlapi.h"

// This is a file generated from the data model.
// It is now in $(BCM_FSBUILD_DIR)/private/include.
#include "mdm_cbk_dsl/mdm2_oidInfoArray.c"


/*!\file mdm2_initdsl.c
 * \brief This file contains DSL mdm init related functions for Device2.
 *
 */

#ifdef DMP_DEVICE2_DSL_1


/* forward declaration */
CmsRet mdm_addDefaultDslObjects_dev2(void);


/** This is the "weak" mdm_adjustForHardware_dev2.
 *  It will only be called in a distributed MDM build in the DSL component.
 */
#pragma weak mdm_adjustForHardware_dev2
CmsRet mdm_adjustForHardware_dev2()
{
   CmsRet ret=CMSRET_SUCCESS;

   cmsLog_notice("Distributed MDM build: adjustForHardware for DSL only");

   ret = mdm_addDefaultDslObjects_dev2();
   RETURN_IF_NOT_SUCCESS(ret);

   return ret;
}

CmsRet mdm_addDslLineAndChannel(int lineNumber)
{
   CmsRet ret = CMSRET_SUCCESS;
   int i;
   _Dev2DslLineObject *dslLineObj=NULL;
   _Dev2DslChannelObject *dslChannelObj=NULL;
   MdmPathDescriptor pathDesc;
   char *lineFullPathString=NULL;
   char lineNameStr[32]={0};
   char channelAliasStr[64]={0};

   INIT_PATH_DESCRIPTOR(&pathDesc);
   pathDesc.oid = MDMOID_DEV2_DSL_LINE;
   if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
   {
      cmsLog_error("mdm_addObjectInstance for DEV2_DSL_LINE %d failed, ret=%d", lineNumber,ret);
      return ret;
   }
   if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslLineObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get dslLineObj object for line %d, ret=%d", lineNumber,ret);
      return ret;
   }

   // In BDK, we automatically enable the DSL line.
   dslLineObj->enable = TRUE;
#ifdef DMP_X_RDK_DSL_1
   // In RDK, we leave DSL line disabled so the xdslManager can set some OEM
   // params (XTURSystemVendorId, XTURVersionNumber, and XTURSerialNumber) and
   // then enable the line.  TODO: since xdslManager does not enable the line yet,
   // leave it enabled by default until xdslManager is updated (after 2023q1).
   // dslLineObj->enable = FALSE;
#endif

   dslLineObj->X_BROADCOM_COM_BondingLineNumber = lineNumber;
   // Data model line number is 1 based, our numbering is 0 based.
   dslLineObj->lineNumber = lineNumber+1;

   /* initialize XTSE to all the standards we support.  XTSE is hex binary */
   char XTSE[24]={0};
   
   snprintf(XTSE, sizeof(XTSE),"%02X%02X%02X%02X%02X%02X%02X%02X",
            (unsigned char)(XTSE_REGIONAL_T1413|XTSE_G992_1_ANNEX_A_NONOVERLAPPED|XTSE_G992_1_ANNEX_B_NONOVERLAPPED|XTSE_G992_1_ANNEX_C_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_2_ANNEX_A_NONOVERLAPPED|XTSE_G992_2_ANNEX_C_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_3_ANNEX_A_NONOVERLAPPED|XTSE_G992_3_ANNEX_B_NONOVERLAPPED| XTSE_G992_3_ANNEX_C_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_3_ANNEX_I_NONOVERLAPPED|XTSE_G992_3_ANNEX_J_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_3_ANNEX_L_MODE1|XTSE_G992_3_ANNEX_L_MODE2|XTSE_G992_3_ANNEX_M_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_5_ANNEX_A_NONOVERLAPPED|XTSE_G992_5_ANNEX_B_NONOVERLAPPED|XTSE_G992_5_ANNEX_C_NONOVERLAPPED|XTSE_G992_5_ANNEX_I_NONOVERLAPPED),
            (unsigned char)(XTSE_G992_5_ANNEX_J_NONOVERLAPPED|XTSE_G992_5_ANNEX_M_NONOVERLAPPED),
            (unsigned char)(XTSE_G993_2_REGION_A|XTSE_G993_2_REGION_B|XTSE_G993_2_REGION_C)
            );
   CMSMEM_REPLACE_STRING_FLAGS(dslLineObj->XTSE, XTSE, mdmLibCtx.allocFlags);
   CMSMEM_REPLACE_STRING_FLAGS(dslLineObj->status, MDMVS_DOWN, mdmLibCtx.allocFlags);
   
   snprintf(lineNameStr, sizeof(lineNameStr), "dsl%d",lineNumber);
   CMSMEM_REPLACE_STRING_FLAGS(dslLineObj->name, lineNameStr, mdmLibCtx.allocFlags);
   dslLineObj->upstream = TRUE;
   ret = mdm_setObject((void **) &dslLineObj, &pathDesc.iidStack, FALSE);
   mdm_freeObject((void **)&dslLineObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set dslLineObj for line %d. ret=%d", lineNumber,ret);
      return ret;
   }

   cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &lineFullPathString);
   /* add two channels, each physical line has two channels (atm, ptm) */
   for (i=0; i < 2; i++)
   {
      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(lineFullPathString);
         cmsLog_error("failed add instance dslChannel object %d, ret=%d", i,ret);
         return ret;
      }
      if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslChannelObj)) != CMSRET_SUCCESS)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(lineFullPathString);
         cmsLog_error("failed to get dslChannelObj object, ret=%d", ret);
         return ret;
      }
      
      /* init channel object */
      dslChannelObj->enable = TRUE;
      CMSMEM_REPLACE_STRING_FLAGS(dslChannelObj->status, MDMVS_LOWERLAYERDOWN, mdmLibCtx.allocFlags);
      if (i == 0)
      {
         CMSMEM_REPLACE_STRING_FLAGS(dslChannelObj->linkEncapsulationUsed, MDMVS_G_992_3_ANNEX_K_ATM, mdmLibCtx.allocFlags);
         snprintf(channelAliasStr, sizeof(channelAliasStr), "cpe-%s-atm-channel",lineNameStr);
      }
      else
      {
         CMSMEM_REPLACE_STRING_FLAGS(dslChannelObj->linkEncapsulationUsed, MDMVS_G_993_2_ANNEX_K_PTM, mdmLibCtx.allocFlags);
         snprintf(channelAliasStr, sizeof(channelAliasStr), "cpe-%s-ptm-channel",lineNameStr);
      }
      CMSMEM_REPLACE_STRING_FLAGS(dslChannelObj->alias, channelAliasStr, mdmLibCtx.allocFlags);
      CMSMEM_REPLACE_STRING_FLAGS(dslChannelObj->lowerLayers, lineFullPathString, mdmLibCtx.allocFlags);
      ret = mdm_setObject((void **) &dslChannelObj, &pathDesc.iidStack, FALSE);
      mdm_freeObject((void **)&dslChannelObj); 
   } /* create 2 channels */
   CMSMEM_FREE_BUF_AND_NULL_PTR(lineFullPathString);
   return ret;
}

#ifdef DMP_DEVICE2_BONDEDDSL_1
CmsRet mdm_addDslBondingGroups(void)
{
   _Dev2DslChannelObject *dslChannelObj=NULL;
   _Dev2DslBondingGroupObject *dslBondingObj=NULL;
   _Dev2DslBondingGroupBondedChannelObject *dslBondedChannelObj=NULL;
   MdmPathDescriptor channelPathDesc;
   MdmPathDescriptor pathDesc;
   char *atmChannel1FullPathStr=NULL;
   char *ptmChannel1FullPathStr=NULL;
   char *atmChannel2FullPathStr=NULL;
   char *ptmChannel2FullPathStr=NULL;
   char atmChannelsCSL[64]={0};
   char ptmChannelsCSL[64]={0};
   int i=0, group=0;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack bondingGroupIidstack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;

   /* gather the ATM channels and PTM channels' full paths */
   while ((mdm_getNextObject(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj)) == CMSRET_SUCCESS)
   {
      INIT_PATH_DESCRIPTOR(&channelPathDesc);
      channelPathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
      channelPathDesc.iidStack = iidStack;
      if (!cmsUtl_strcmp(dslChannelObj->linkEncapsulationUsed, MDMVS_G_992_3_ANNEX_K_ATM))
      {
         if (atmChannel1FullPathStr == NULL)
         {
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,&atmChannel1FullPathStr);
            cmsUtl_addFullPathToCSL(atmChannel1FullPathStr,atmChannelsCSL,64);
         }
         else
         {
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,&atmChannel2FullPathStr);
            cmsUtl_addFullPathToCSL(atmChannel2FullPathStr,atmChannelsCSL,64);
         }
      }
      else
      {
         /* ptm */
         if (ptmChannel1FullPathStr == NULL)
         {
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,&ptmChannel1FullPathStr);
            cmsUtl_addFullPathToCSL(ptmChannel1FullPathStr,ptmChannelsCSL,64);
         }
         else
         {
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,&ptmChannel2FullPathStr);
            cmsUtl_addFullPathToCSL(ptmChannel2FullPathStr,ptmChannelsCSL,64);
         }
      }
      mdm_freeObject((void **) &dslChannelObj);
   }

   for (group=0; group < 2; group++)
   {
      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_DEV2_DSL_BONDING_GROUP;

      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
      {
         cmsLog_error("failed add instance dsl bonding group object (groupId %d), ret=%d", group,ret);
         goto dslBondingInitError;
      }
      if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslBondingObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("failed to get dslBondingObj object group %d, ret=%d", group,ret);
         goto dslBondingInitError;
      }
      bondingGroupIidstack = pathDesc.iidStack;
      /* init bonding object */
      dslBondingObj->enable = TRUE;
      /* group 0 is ATM, group 1 is PTM */
      dslBondingObj->groupID = group;
      if (group == 0)
      {
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->name,BONDING_GROUP_ATM_NAME, mdmLibCtx.allocFlags);
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->lowerLayers, atmChannelsCSL, mdmLibCtx.allocFlags);
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->bondScheme, MDMVS_ATM, mdmLibCtx.allocFlags);
      }
      else
      {
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->name,BONDING_GROUP_PTM_NAME, mdmLibCtx.allocFlags);
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->lowerLayers, ptmChannelsCSL, mdmLibCtx.allocFlags);
         CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->bondScheme, MDMVS_ETHERNET, mdmLibCtx.allocFlags);
      }
      CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->status, MDMVS_LOWERLAYERDOWN, mdmLibCtx.allocFlags);
      CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->groupStatus, MDMVS_NOPEER, mdmLibCtx.allocFlags);
         
      /* in this bonding group, there are 2 bonded channels */
      for (i=0; i < 2; i++)
      {
         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = MDMOID_DEV2_DSL_BONDING_GROUP_BONDED_CHANNEL;
         pathDesc.iidStack = bondingGroupIidstack;
         if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
         {
            cmsLog_error("failed add instance dsl bonded Channel object %d, ret=%d", i,ret);
            goto dslBondingInitError;
         }
         if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslBondedChannelObj)) != CMSRET_SUCCESS)
         {
            cmsLog_error("failed to get dslBondedChannelObj object, ret=%d", ret);
            goto dslBondingInitError;
         }
         if (group == 0)
         {
            /* atm group */
            if (i == 0)
            {
               /* first atm channel */
               CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, atmChannel1FullPathStr, mdmLibCtx.allocFlags);
            }
            else
            {
               /* 2nd atm channel */
               CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, atmChannel2FullPathStr, mdmLibCtx.allocFlags);
            }
         }
         else
         {
            /* ptm group*/
            if (i == 0)
            {
               /* first ptm channel */
               CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, ptmChannel1FullPathStr, mdmLibCtx.allocFlags);
            }
            else
            {
               /* 2nd ptm channel */
               CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, ptmChannel2FullPathStr, mdmLibCtx.allocFlags);
            }
         }
         ret = mdm_setObject((void **) &dslBondedChannelObj, &pathDesc.iidStack, FALSE);
         mdm_freeObject((void **)&dslBondedChannelObj); 
      } /* create 2 channels */
      dslBondingObj->bondedChannelNumberOfEntries += 2;
      ret = mdm_setObject((void **) &dslBondingObj, &bondingGroupIidstack, FALSE);
      mdm_freeObject((void **)&dslBondingObj); 
   } /* bonding group */
   CMSMEM_FREE_BUF_AND_NULL_PTR(atmChannel1FullPathStr);
   CMSMEM_FREE_BUF_AND_NULL_PTR(atmChannel2FullPathStr);
   CMSMEM_FREE_BUF_AND_NULL_PTR(ptmChannel1FullPathStr);
   CMSMEM_FREE_BUF_AND_NULL_PTR(ptmChannel2FullPathStr);
   return ret;

   dslBondingInitError:
      CMSMEM_FREE_BUF_AND_NULL_PTR(atmChannel1FullPathStr);
      CMSMEM_FREE_BUF_AND_NULL_PTR(atmChannel2FullPathStr);
      CMSMEM_FREE_BUF_AND_NULL_PTR(ptmChannel1FullPathStr);
      CMSMEM_FREE_BUF_AND_NULL_PTR(ptmChannel2FullPathStr);
      if (dslBondingObj != NULL)
      {
         mdm_freeObject((void **) &dslBondingObj);
      }
      if (dslBondedChannelObj != NULL)
      {
         mdm_freeObject((void **) &dslBondedChannelObj);
      }
      return ret;
}
#endif /* DMP_DEVICE2_BONDEDDSL_1 */

#if !defined(DMP_DEVICE2_BONDEDDSL_1) || \
    (defined(DMP_DEVICE2_FAST_1) && !defined(DMP_DEVICE2_BONDEDFAST_1))
enum { DSL_REFERENCE = 1, FAST_REFERENCE = 2 };

static UINT32 mdm_dslReferenceType(const char *fullPath)
{
   if (!strncmp(fullPath, "Device.DSL.Line.", strlen("Device.DSL.Line.")) ||
       !strncmp(fullPath, "Device.DSL.Channel.", strlen("Device.DSL.Channel.")))
   {
      return DSL_REFERENCE;
   }
   return !strncmp(fullPath, "Device.FAST.Line.", strlen("Device.FAST.Line.")) ? FAST_REFERENCE : 0;
}

static CmsRet mdm_checkDslReference(const char *fullPath, UBOOL8 *stale, UINT32 *types)
{
   MdmPathDescriptor pathDesc;
   void *obj = NULL;
   CmsRet ret;
   UBOOL8 isGroup;
   UINT32 ignoredTypes;

   if (types == NULL)
   {
      types = &ignoredTypes;
   }
   *types = 0;
   *stale = FALSE;
   if (IS_EMPTY_STRING(fullPath))
   {
      return CMSRET_SUCCESS;
   }

   *types = mdm_dslReferenceType(fullPath);
   isGroup = !strncmp(fullPath, "Device.DSL.BondingGroup.", strlen("Device.DSL.BondingGroup."));
   if (!isGroup && !*types)
   {
      return CMSRET_SUCCESS;
   }

   INIT_PATH_DESCRIPTOR(&pathDesc);
   ret = cmsMdm_fullPathToPathDescriptor(fullPath, &pathDesc);
   if (ret == CMSRET_INVALID_PARAM_NAME || ret == CMSRET_INVALID_ARGUMENTS)
   {
      /* The object may be absent from this image's data model. */
      *stale = TRUE;
      return CMSRET_SUCCESS;
   }
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }
   if (!IS_EMPTY_STRING(pathDesc.paramName) || DEPTH_OF_IIDSTACK(&pathDesc.iidStack) != 1)
   {
      *stale = TRUE;
      return CMSRET_SUCCESS;
   }

   if (isGroup)
   {
#if !defined(DMP_DEVICE2_BONDEDDSL_1) && !defined(DMP_DEVICE2_BONDEDFAST_1)
      /* Neither DSL nor FAST bonding is supported in this image. */
      *stale = TRUE;
      return CMSRET_SUCCESS;
#else
      if (pathDesc.oid != MDMOID_DEV2_DSL_BONDING_GROUP)
      {
         *stale = TRUE;
         return CMSRET_SUCCESS;
      }
#endif
   }
   else if (FALSE
#ifndef DMP_DEVICE2_BONDEDDSL_1
            || (pathDesc.oid == MDMOID_DEV2_DSL_LINE && PEEK_INSTANCE_ID(&pathDesc.iidStack) > 1)
            || (pathDesc.oid == MDMOID_DEV2_DSL_CHANNEL && PEEK_INSTANCE_ID(&pathDesc.iidStack) > 2)
#endif
#if defined(DMP_DEVICE2_FAST_1) && !defined(DMP_DEVICE2_BONDEDFAST_1)
            || (pathDesc.oid == MDMOID_DEV2_FAST_LINE && PEEK_INSTANCE_ID(&pathDesc.iidStack) > 1)
#endif
           )
   {
      *stale = TRUE;
      return CMSRET_SUCCESS;
   }

   ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, &obj);
   if (ret == CMSRET_INVALID_PARAM_NAME)
   {
      *stale = TRUE;
      return CMSRET_SUCCESS;
   }
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

#if defined(DMP_DEVICE2_BONDEDDSL_1) || defined(DMP_DEVICE2_BONDEDFAST_1)
   if (isGroup)
   {
      _Dev2DslBondingGroupObject *groupObj = obj;
      char *member = NULL, *savePtr = NULL;

      /* Validate each technology against its own bonding feature. */
      if (!IS_EMPTY_STRING(groupObj->lowerLayers))
      {
         member = strtok_r(groupObj->lowerLayers, ", \t\r\n", &savePtr);
      }
      *stale = (member == NULL);
      for (; member != NULL; member = strtok_r(NULL, ", \t\r\n", &savePtr))
      {
         void *memberObj = NULL;
         UBOOL8 supportedMember = FALSE;

         /* Read every member's type even after the group is known to be stale. */
         if (!strncmp(member, "Device.DSL.Channel.", strlen("Device.DSL.Channel.")))
         {
            *types |= DSL_REFERENCE;
         }
         if (!strncmp(member, "Device.FAST.Line.", strlen("Device.FAST.Line.")))
         {
            *types |= FAST_REFERENCE;
         }
         if (*stale)
         {
            continue;
         }
         INIT_PATH_DESCRIPTOR(&pathDesc);
         ret = cmsMdm_fullPathToPathDescriptor(member, &pathDesc);
#ifdef DMP_DEVICE2_BONDEDDSL_1
         supportedMember = (pathDesc.oid == MDMOID_DEV2_DSL_CHANNEL);
#endif
#ifdef DMP_DEVICE2_BONDEDFAST_1
         supportedMember = supportedMember || (pathDesc.oid == MDMOID_DEV2_FAST_LINE);
#endif
         if (ret == CMSRET_INVALID_PARAM_NAME || ret == CMSRET_INVALID_ARGUMENTS ||
             (ret == CMSRET_SUCCESS && (!supportedMember ||
              !IS_EMPTY_STRING(pathDesc.paramName) || DEPTH_OF_IIDSTACK(&pathDesc.iidStack) != 1)))
         {
            *stale = TRUE;
            ret = CMSRET_SUCCESS;
            continue;
         }
         if (ret != CMSRET_SUCCESS)
         {
            break;
         }
         ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, &memberObj);
         mdm_freeObject(&memberObj);
         if (ret == CMSRET_INVALID_PARAM_NAME)
         {
            *stale = TRUE;
            ret = CMSRET_SUCCESS;
         }
         if (ret != CMSRET_SUCCESS)
         {
            break;
         }
      }
   }
#endif
   mdm_freeObject(&obj);
   return ret;
}

static CmsRet mdm_cleanupBondingInterfaceStack(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _Dev2InterfaceStackObject *stackObj = NULL;
   _Dev2DeviceObject *deviceObj = NULL;
   MdmPathDescriptor pathDesc;
   CmsRet ret;
   UINT32 count = 0;
   UBOOL8 changed = FALSE;

   cmsLog_debug("Cleaning up stale DSL/FAST InterfaceStack entries");

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_INTERFACE_STACK, &iidStack, (void **) &stackObj)) == CMSRET_SUCCESS)
   {
      UBOOL8 delStack = FALSE;

      ret = mdm_checkDslReference(stackObj->higherLayer, &delStack, NULL);
      if (ret == CMSRET_SUCCESS && !delStack)
      {
         ret = mdm_checkDslReference(stackObj->lowerLayer, &delStack, NULL);
      }
      if (ret != CMSRET_SUCCESS)
      {
         mdm_freeObject((void **) &stackObj);
         return ret;
      }

      if (delStack)
      {
         cmsLog_notice("Deleting stale interface stack entry: %s -> %s",
                       stackObj->higherLayer ? stackObj->higherLayer : "",
                       stackObj->lowerLayer ? stackObj->lowerLayer : "");
         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = MDMOID_DEV2_INTERFACE_STACK;
         pathDesc.iidStack = iidStack;
         mdm_freeObject((void **) &stackObj);
         ret = mdm_deleteObjectInstance(&pathDesc, NULL, NULL);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to delete InterfaceStack entry, ret=%d", ret);
            return ret;
         }
         INIT_INSTANCE_ID_STACK(&iidStack);
         count = 0;
         changed = TRUE;
         continue;
      }
      count++;
      mdm_freeObject((void **) &stackObj);
   }
   if (ret != CMSRET_NO_MORE_INSTANCES)
   {
      return ret;
   }

   /* Raw MDM deletion does not invoke the RCL entry-count callback. */
   if (changed)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      ret = mdm_getObject(MDMOID_DEV2_DEVICE, &iidStack, (void **) &deviceObj);
      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
      deviceObj->interfaceStackNumberOfEntries = count;
      ret = mdm_setObject((void **) &deviceObj, &iidStack, FALSE);
      mdm_freeObject((void **) &deviceObj);
      return ret;
   }
   return CMSRET_SUCCESS;
}

#if defined(DMP_DEVICE2_ATMLINK_1) || defined(DMP_DEVICE2_PTMLINK_1)
static CmsRet mdm_findXtmLowerLayer(MdmObjectId oid, const char *selector, char **fullPath)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   void *obj = NULL;
   CmsRet ret;

   *fullPath = NULL;
   while ((ret = mdm_getNextObject(oid, &iidStack, &obj)) == CMSRET_SUCCESS)
   {
      UBOOL8 match = FALSE;

      if (oid == MDMOID_DEV2_DSL_CHANNEL)
      {
         match = !cmsUtl_strcmp(((_Dev2DslChannelObject *) obj)->linkEncapsulationUsed, selector);
      }
#if defined(DMP_DEVICE2_BONDEDDSL_1) || defined(DMP_DEVICE2_BONDEDFAST_1)
      else if (oid == MDMOID_DEV2_DSL_BONDING_GROUP)
      {
         match = !cmsUtl_strcmp(((_Dev2DslBondingGroupObject *) obj)->name, selector);
      }
#endif
#ifdef DMP_DEVICE2_FAST_1
      else if (oid == MDMOID_DEV2_FAST_LINE)
      {
         match = TRUE;
      }
#endif
      mdm_freeObject(&obj);
      if (match)
      {
         MdmPathDescriptor pathDesc;
         UBOOL8 stale;

         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = oid;
         pathDesc.iidStack = iidStack;
         ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, fullPath);
         if (ret != CMSRET_SUCCESS)
         {
            return ret;
         }
         ret = mdm_checkDslReference(*fullPath, &stale, NULL);
         if (ret == CMSRET_SUCCESS && !stale)
         {
            return CMSRET_SUCCESS;
         }
         CMSMEM_FREE_BUF_AND_NULL_PTR(*fullPath);
         if (ret != CMSRET_SUCCESS)
         {
            return ret;
         }
      }
   }
   return (ret == CMSRET_NO_MORE_INSTANCES) ? CMSRET_INTERNAL_ERROR : ret;
}

static CmsRet mdm_appendXtmLowerLayers(const char *encapsulation, UINT32 types,
                                     char *paths, size_t pathsLen)
{
   char *fullPath = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   /* Hardware adjustment precedes RCL activation: avoid driver-dependent STL. */
   if (types & DSL_REFERENCE)
   {
#ifdef DMP_DEVICE2_BONDEDDSL_1
      ret = mdm_findXtmLowerLayer(MDMOID_DEV2_DSL_BONDING_GROUP,
                                !cmsUtl_strcmp(encapsulation, MDMVS_G_992_3_ANNEX_K_ATM) ?
                                BONDING_GROUP_ATM_NAME : BONDING_GROUP_PTM_NAME, &fullPath);
#else
      ret = mdm_findXtmLowerLayer(MDMOID_DEV2_DSL_CHANNEL, encapsulation, &fullPath);
#endif
      if (ret == CMSRET_SUCCESS)
      {
         ret = cmsUtl_addFullPathToCSL(fullPath, paths, pathsLen);
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);
      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
   }
#ifdef DMP_DEVICE2_FAST_1
   /* FAST selection is independent of DSL bonding. */
   if (types & FAST_REFERENCE)
   {
#ifdef DMP_DEVICE2_BONDEDFAST_1
      ret = mdm_findXtmLowerLayer(MDMOID_DEV2_DSL_BONDING_GROUP, BONDING_GROUP_FAST_NAME, &fullPath);
#else
      ret = mdm_findXtmLowerLayer(MDMOID_DEV2_FAST_LINE, NULL, &fullPath);
#endif
      if (ret == CMSRET_SUCCESS)
      {
         ret = cmsUtl_addFullPathToCSL(fullPath, paths, pathsLen);
      }
      cmsMem_free(fullPath);
   }
#endif
   return ret;
}

static CmsRet mdm_repairXtmLowerLayers(char **lowerLayers,
                                     const char *encapsulation,
                                     UBOOL8 includeFast,
                                     UBOOL8 *changed)
{
   char *paths, *member, *writePtr, *savePtr = NULL, *replacement;
   UINT32 removed = 0, present = 0, supported = DSL_REFERENCE;
   size_t replacementLen;
   CmsRet ret = CMSRET_SUCCESS;

   *changed = FALSE;
   if (IS_EMPTY_STRING(*lowerLayers))
   {
      return CMSRET_SUCCESS;
   }
   (void) includeFast;
#ifdef DMP_DEVICE2_FAST_1
   if (includeFast)
   {
      supported |= FAST_REFERENCE;
   }
#endif
   paths = cmsMem_strdup(*lowerLayers);
   if (paths == NULL)
   {
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* Filter a private copy; leave the object's value intact on any failure. */
   writePtr = paths;
   for (member = strtok_r(paths, ", \t\r\n", &savePtr); member != NULL;
        member = strtok_r(NULL, ", \t\r\n", &savePtr))
   {
      UBOOL8 stale;
      UINT32 types;

      ret = mdm_checkDslReference(member, &stale, &types);
      if (ret != CMSRET_SUCCESS)
      {
         break;
      }
      if (stale)
      {
         *changed = TRUE;
         /* Missing group metadata: rebuild only missing supported transports. */
         removed |= types ? types : supported;
      }
      else
      {
         size_t len = strlen(member);

         if (writePtr != paths)
         {
            *writePtr++ = ',';
         }
         memmove(writePtr, member, len);
         writePtr += len;
         present |= types;
      }
   }
   *writePtr = '\0';
   if (ret == CMSRET_SUCCESS && *changed)
   {
      removed = IS_EMPTY_STRING(paths) ? supported : removed & supported & ~present;
      replacementLen = strlen(paths) + MDM_MULTI_FULLPATH_BUFLEN + 1;
      replacement = cmsMem_alloc(replacementLen, mdmLibCtx.allocFlags);
      if (replacement == NULL)
      {
         ret = CMSRET_RESOURCE_EXCEEDED;
      }
      else
      {
         cmsUtl_strncpy(replacement, paths, replacementLen);
         ret = mdm_appendXtmLowerLayers(encapsulation, removed, replacement, replacementLen);
         if (ret == CMSRET_SUCCESS)
         {
            cmsMem_free(*lowerLayers);
            *lowerLayers = replacement;
         }
         else
         {
            cmsMem_free(replacement);
         }
      }
   }
   cmsMem_free(paths);
   return ret;
}
#endif

static CmsRet mdm_resetXtmLowerLayers(void)
{
#if defined(DMP_DEVICE2_ATMLINK_1) || defined(DMP_DEVICE2_PTMLINK_1)
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   UBOOL8 changed;
#endif
#ifdef DMP_DEVICE2_ATMLINK_1
   _Dev2AtmLinkObject *atmLinkObj = NULL;
#endif
#ifdef DMP_DEVICE2_PTMLINK_1
   _Dev2PtmLinkObject *ptmLinkObj = NULL;
#endif

#ifdef DMP_DEVICE2_ATMLINK_1
   /* Restore the primary ATM channel while retaining valid lower layers. */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_ATM_LINK, &iidStack, (void **) &atmLinkObj)) == CMSRET_SUCCESS)
   {
      ret = mdm_repairXtmLowerLayers(&atmLinkObj->lowerLayers, MDMVS_G_992_3_ANNEX_K_ATM, FALSE, &changed);
      if (ret == CMSRET_SUCCESS && changed)
      {
         ret = mdm_setObject((void **) &atmLinkObj, &iidStack, FALSE);
      }
      mdm_freeObject((void **) &atmLinkObj);
      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
   }
   if (ret != CMSRET_NO_MORE_INSTANCES)
   {
      return ret;
   }
#endif

#ifdef DMP_DEVICE2_PTMLINK_1
   /* Preserve valid FAST bonding references in a mixed lowerLayers list. */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_PTM_LINK, &iidStack, (void **) &ptmLinkObj)) == CMSRET_SUCCESS)
   {
      ret = mdm_repairXtmLowerLayers(&ptmLinkObj->lowerLayers, MDMVS_G_993_2_ANNEX_K_PTM, TRUE, &changed);
      if (ret == CMSRET_SUCCESS && changed)
      {
         ret = mdm_setObject((void **) &ptmLinkObj, &iidStack, FALSE);
      }
      mdm_freeObject((void **) &ptmLinkObj);
      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
   }
   if (ret != CMSRET_NO_MORE_INSTANCES)
   {
      return ret;
   }
#endif
   return CMSRET_SUCCESS;
}

#endif /* DSL or FAST reference cleanup */

#ifndef DMP_DEVICE2_BONDEDDSL_1
CmsRet mdm_removeDslLineAndChannel(int lineNumber)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _Dev2DslChannelObject *dslChannelObj = NULL;
   _Dev2DslLineObject *dslLineObj = NULL;
   MdmPathDescriptor pathDesc;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Removing DSL line %d and associated channels", lineNumber);

   /* 1. Delete channels associated with this line (instance > 2 or lowerLayers pointing to this line) */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj)) == CMSRET_SUCCESS)
   {
      UBOOL8 stale;

      ret = mdm_checkDslReference(dslChannelObj->lowerLayers, &stale, NULL);
      if (ret != CMSRET_SUCCESS)
      {
         mdm_freeObject((void **) &dslChannelObj);
         return ret;
      }
      if (PEEK_INSTANCE_ID(&iidStack) > 2 || stale)
      {
         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
         pathDesc.iidStack = iidStack;
         mdm_freeObject((void **) &dslChannelObj);
         ret = mdm_deleteObjectInstance(&pathDesc, NULL, NULL);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to delete DSL channel, ret=%d", ret);
            return ret;
         }
         INIT_INSTANCE_ID_STACK(&iidStack);
         continue;
      }
      mdm_freeObject((void **) &dslChannelObj);
   }
   if (ret != CMSRET_NO_MORE_INSTANCES)
   {
      return ret;
   }

   /* 2. Delete the secondary DSL line object (instance > 1 or bonding line number matches) */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_DSL_LINE, &iidStack, (void **) &dslLineObj)) == CMSRET_SUCCESS)
   {
      if (PEEK_INSTANCE_ID(&iidStack) > 1 ||
          dslLineObj->X_BROADCOM_COM_BondingLineNumber == (UINT32)lineNumber ||
          dslLineObj->lineNumber == (UINT32)(lineNumber + 1))
      {
         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = MDMOID_DEV2_DSL_LINE;
         pathDesc.iidStack = iidStack;
         mdm_freeObject((void **) &dslLineObj);
         ret = mdm_deleteObjectInstance(&pathDesc, NULL, NULL);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to delete DSL line, ret=%d", ret);
            return ret;
         }
         INIT_INSTANCE_ID_STACK(&iidStack);
         continue;
      }
      mdm_freeObject((void **) &dslLineObj);
   }

   return (ret == CMSRET_NO_MORE_INSTANCES) ? CMSRET_SUCCESS : ret;
}
#endif /* !DMP_DEVICE2_BONDEDDSL_1 */

/* By default, the objects needed to be are are Device.DSL.Line and Device.DSL.Channel */
CmsRet mdm_addDefaultDslObjects_dev2(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _Dev2DslObject *dslObj=NULL;
   void *mdmObj=NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("Adding DSL. object (enter)");

   /* first check if there is a DSL.Line instance  first */
   ret = mdm_getNextObject(MDMOID_DEV2_DSL_LINE, &iidStack, &mdmObj);

   if (ret != CMSRET_SUCCESS)
   {
      /* Add the primary DSL LINE default object */
      mdm_addDslLineAndChannel(0);

      /* need to manually update the count when adding objects during mdm_init */
      if ((ret = mdm_getObject(MDMOID_DEV2_DSL, &iidStack, (void **) &dslObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get dslObj. ret=%d", ret);
         return ret;
      }
      dslObj->lineNumberOfEntries++;
      dslObj->channelNumberOfEntries += 2; /* 2 channels per line */

#ifdef DMP_DEVICE2_BONDEDDSL_1
      /* This is a bonded image running on bonded board, add another DSL line */
      if ((ret = mdm_addDslLineAndChannel(1)) == CMSRET_SUCCESS)
      {
         dslObj->lineNumberOfEntries++;
         dslObj->channelNumberOfEntries += 2; /* 2 channels per line */

         /* In addition, we need to add bonding groups as well.
          * There will be 2 default bonding groups: 1 with 2 ATM channels, and another with 2 PTM channels.
          * This is what we support on our reference hw/sw.  At runtime, the statuses are updated appropriately.
          */
         mdm_addDslBondingGroups();
         dslObj->bondingGroupNumberOfEntries+=2; /* 2 bonding groups added */
      }
#endif /* DMP_DEVICE2_BONDEDDSL_1 */
      ret = mdm_setObject((void **) &dslObj, &iidStack, FALSE);
      mdm_freeObject((void **) &dslObj);
   }
   else
   {
      /* DSL. present, */
#ifdef DMP_DEVICE2_BONDEDDSL_1
      INIT_INSTANCE_ID_STACK(&iidStack);      
      if ((ret = mdm_getObject(MDMOID_DEV2_DSL, &iidStack, (void **) &dslObj)) == CMSRET_SUCCESS)
      {
         if (dslObj->bondingGroupNumberOfEntries == 0)
         {
            /* This is a bonded image running on bonded board, add another DSL line */
            if ((ret = mdm_addDslLineAndChannel(1)) == CMSRET_SUCCESS)
            {
               dslObj->lineNumberOfEntries++;
               dslObj->channelNumberOfEntries += 2; /* 2 channels per line */

               /* In addition, we need to add bonding groups as well.
                * There will be 2 default bonding groups: 1 with 2 ATM channels, and another with 2 PTM channels.
                * This is what we support on our reference hw/sw.  At runtime, the statuses are updated appropriately.
                */
               mdm_addDslBondingGroups();
               dslObj->bondingGroupNumberOfEntries+=2; /* 2 bonding groups added */
               ret = mdm_setObject((void **) &dslObj, &iidStack, FALSE);
            }
         }
      }
#else
      /* In non-bonded profile, ensure secondary DSL line and its channels are removed */
      ret = mdm_removeDslLineAndChannel(1);
      if (ret != CMSRET_SUCCESS)
      {
         mdm_freeObject(&mdmObj);
         return ret;
      }

      INIT_INSTANCE_ID_STACK(&iidStack);      
      if ((ret = mdm_getObject(MDMOID_DEV2_DSL, &iidStack, (void **) &dslObj)) == CMSRET_SUCCESS)
      {
         if (dslObj->lineNumberOfEntries != 1 || dslObj->channelNumberOfEntries != 2)
         {
            dslObj->lineNumberOfEntries = 1;
            dslObj->channelNumberOfEntries = 2; /* 2 channels per line */
            ret = mdm_setObject((void **) &dslObj, &iidStack, FALSE);
         }
         mdm_freeObject((void **) &dslObj);
      }

#endif /* DMP_DEVICE2_BONDEDDSL_1 */

      mdm_freeObject(&mdmObj);
   } 

   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

#ifdef DMP_DEVICE2_FAST_1
   /* in our device, there is always DSL line.  FAST can be an addition. */
   /* add primary fast line, if supported */
   ret = mdm_addDefaultFastObjects_dev2();
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }
#endif

#if !defined(DMP_DEVICE2_BONDEDDSL_1) || \
    (defined(DMP_DEVICE2_FAST_1) && !defined(DMP_DEVICE2_BONDEDFAST_1))
   /* Resolve references only after both DSL and FAST objects are ready. */
   ret = mdm_cleanupBondingInterfaceStack();
   if (ret == CMSRET_SUCCESS)
   {
      ret = mdm_resetXtmLowerLayers();
   }
#endif
   return ret;
}

#endif /* DMP_DEVICE2_DSL_1 */

#ifdef DMP_DEVICE2_FAST_1

#ifdef DMP_DEVICE2_BONDEDFAST_1
CmsRet mdm_addFastBondingGroup(void)
{
   _Dev2FastLineObject *fastLineObj=NULL;
   _Dev2DslBondingGroupObject *dslBondingObj=NULL;
   _Dev2DslBondingGroupBondedChannelObject *dslBondedChannelObj=NULL;
   MdmPathDescriptor linePathDesc;
   MdmPathDescriptor pathDesc;
   int i=0, group=0;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack bondingGroupIidstack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
   char *line1FullPathStr=NULL;
   char *line2FullPathStr=NULL;
   char lineCSL[64]={0};

   /* gather the FAST.Lines' full paths */
   while ((mdm_getNextObject(MDMOID_DEV2_FAST_LINE, &iidStack, (void **) &fastLineObj)) == CMSRET_SUCCESS)
   {
      INIT_PATH_DESCRIPTOR(&linePathDesc);
      linePathDesc.oid = MDMOID_DEV2_FAST_LINE;
      linePathDesc.iidStack = iidStack;

      if (line1FullPathStr == NULL)
      {
         cmsMdm_pathDescriptorToFullPathNoEndDot(&linePathDesc,&line1FullPathStr);
         cmsUtl_addFullPathToCSL(line1FullPathStr,lineCSL,64);
      }
      else
      {
         cmsMdm_pathDescriptorToFullPathNoEndDot(&linePathDesc,&line2FullPathStr);
         cmsUtl_addFullPathToCSL(line2FullPathStr,lineCSL,64);
      }
      mdm_freeObject((void **) &fastLineObj);
   }
   
   /* add the bonding group for FAST interfaces */
   INIT_PATH_DESCRIPTOR(&pathDesc);
   pathDesc.oid = MDMOID_DEV2_DSL_BONDING_GROUP;

   if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed add instance fast bonding group object (groupId %d), ret=%d", group,ret);
      goto dslBondingInitError;
   }
   if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslBondingObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get dslBondingObj object group %d, ret=%d", group,ret);
      goto dslBondingInitError;
   }
   bondingGroupIidstack = pathDesc.iidStack;
   /* init bonding object */
   dslBondingObj->enable = TRUE;
   dslBondingObj->groupID = BONDING_GROUP_FAST;
   CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->name,BONDING_GROUP_FAST_NAME, mdmLibCtx.allocFlags);
   CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->lowerLayers, lineCSL, mdmLibCtx.allocFlags);
   CMSMEM_REPLACE_STRING_FLAGS(dslBondingObj->bondScheme, MDMVS_ETHERNET, mdmLibCtx.allocFlags);

   /* in this bonding group, there are 2 lines */
   for (i=0; i < 2; i++)
   {
      INIT_PATH_DESCRIPTOR(&pathDesc);
      pathDesc.oid = MDMOID_DEV2_DSL_BONDING_GROUP_BONDED_CHANNEL;
      pathDesc.iidStack = bondingGroupIidstack;
      if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
      {
         cmsLog_error("failed add instance fast bonded Channel object %d, ret=%d", i,ret);
         goto dslBondingInitError;
      }
      if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &dslBondedChannelObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("failed to get dslBondedChannelObj object for fast line, ret=%d", ret);
         goto dslBondingInitError;
      }
      if (i == 0)
      {
         /* first FAST line */
         CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, line1FullPathStr, mdmLibCtx.allocFlags);
         CMSMEM_FREE_BUF_AND_NULL_PTR(line1FullPathStr);
      }
      else
      {
         /* 2nd FAST line */
         CMSMEM_REPLACE_STRING_FLAGS(dslBondedChannelObj->channel, line2FullPathStr, mdmLibCtx.allocFlags);
         CMSMEM_FREE_BUF_AND_NULL_PTR(line2FullPathStr);
      }

      ret = mdm_setObject((void **) &dslBondedChannelObj, &pathDesc.iidStack, FALSE);
      mdm_freeObject((void **)&dslBondedChannelObj); 
   }

   dslBondingObj->bondedChannelNumberOfEntries += 2;
   ret = mdm_setObject((void **) &dslBondingObj, &bondingGroupIidstack, FALSE);
   mdm_freeObject((void **)&dslBondingObj); 

   return ret;

 dslBondingInitError:
   CMSMEM_FREE_BUF_AND_NULL_PTR(line1FullPathStr);
   CMSMEM_FREE_BUF_AND_NULL_PTR(line2FullPathStr);

   if (dslBondingObj != NULL)
   {
      mdm_freeObject((void **) &dslBondingObj);
   }
   if (dslBondedChannelObj != NULL)
   {
      mdm_freeObject((void **) &dslBondedChannelObj);
   }
   return ret;
}
#endif /* DMP_DEVICE2_BONDEDFAST_1 */

CmsRet mdm_addFastLine(int lineNumber)
{
   CmsRet ret = CMSRET_SUCCESS;
   _Dev2FastLineObject *fastLineObj=NULL;
   MdmPathDescriptor pathDesc;
   char lineNameStr[32];
  
   INIT_PATH_DESCRIPTOR(&pathDesc);
   pathDesc.oid = MDMOID_DEV2_FAST_LINE;
   if ((ret = mdm_addObjectInstance(&pathDesc, NULL, NULL)) != CMSRET_SUCCESS)
   {
      cmsLog_error("mdm_addObjectInstance for DEV2_FAST_LINE %d failed, ret=%d", lineNumber,ret);
      return ret;
   }
   if ((ret = mdm_getObject(pathDesc.oid, &pathDesc.iidStack, (void **) &fastLineObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get fastLineObj object for line %d, ret=%d", lineNumber,ret);
      return ret;
   }
   /* init line object */
   fastLineObj->enable = TRUE;
   fastLineObj->X_BROADCOM_COM_BondingLineNumber = lineNumber;
   CMSMEM_REPLACE_STRING_FLAGS(fastLineObj->status, MDMVS_DOWN, mdmLibCtx.allocFlags);
   snprintf(lineNameStr, sizeof(lineNameStr), "fast%d", lineNumber);
   CMSMEM_REPLACE_STRING_FLAGS(fastLineObj->name, lineNameStr, mdmLibCtx.allocFlags);
   fastLineObj->upstream = TRUE;
   ret = mdm_setObject((void **) &fastLineObj, &pathDesc.iidStack, FALSE);
   mdm_freeObject((void **)&fastLineObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set fastLineObj for line %d. ret=%d", lineNumber,ret);
   }
   return ret;
}

#if defined(DMP_DEVICE2_FAST_1) && !defined(DMP_DEVICE2_BONDEDFAST_1)
CmsRet mdm_removeFastLine(int lineNumber)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _Dev2FastLineObject *fastLineObj = NULL;
   MdmPathDescriptor pathDesc;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Removing FAST line %d", lineNumber);

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = mdm_getNextObject(MDMOID_DEV2_FAST_LINE, &iidStack, (void **) &fastLineObj)) == CMSRET_SUCCESS)
   {
      if (PEEK_INSTANCE_ID(&iidStack) > 1 ||
          fastLineObj->X_BROADCOM_COM_BondingLineNumber == (UINT32)lineNumber ||
          fastLineObj->lineNumber == (UINT32)(lineNumber + 1) ||
          (fastLineObj->name != NULL && !strcmp(fastLineObj->name, "fast1")))
      {
         INIT_PATH_DESCRIPTOR(&pathDesc);
         pathDesc.oid = MDMOID_DEV2_FAST_LINE;
         pathDesc.iidStack = iidStack;
         mdm_freeObject((void **) &fastLineObj);
         ret = mdm_deleteObjectInstance(&pathDesc, NULL, NULL);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to delete FAST line, ret=%d", ret);
            return ret;
         }
         INIT_INSTANCE_ID_STACK(&iidStack);
         continue;
      }
      mdm_freeObject((void **) &fastLineObj);
   }

   return (ret == CMSRET_NO_MORE_INSTANCES) ? CMSRET_SUCCESS : ret;
}
#endif /* DMP_DEVICE2_FAST_1 && !DMP_DEVICE2_BONDEDFAST_1 */

/* By default, the objects needed to be are are Device.FAST.Line */
CmsRet mdm_addDefaultFastObjects_dev2(void)
{
#ifdef DMP_DEVICE2_BONDEDFAST_1
   _Dev2DslObject *dslObj=NULL;
#endif /* DMP_DEVICE2_BONDEDFAST_1 */
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   _Dev2FastObject *fastObj=NULL;
   void *mdmObj=NULL;
   CmsRet ret = CMSRET_SUCCESS;

   /* first check if there is a FAST.Line instance  first */
   ret = mdm_getNextObject(MDMOID_DEV2_FAST_LINE, &iidStack, &mdmObj);

   if (ret != CMSRET_SUCCESS)
   {
      /* Add the primary FAST LINE default object */
      mdm_addFastLine(0);

      /* need to manually update the count when adding objects during mdm_init */
      if ((ret = mdm_getObject(MDMOID_DEV2_FAST, &iidStack, (void **) &fastObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get fastObj. ret=%d", ret);
         return ret;
      }
      fastObj->lineNumberOfEntries++;

#ifdef DMP_DEVICE2_BONDEDFAST_1
      /* This is a bonded image running on bonded board, add another DSL line */
      if ((ret = mdm_addFastLine(1)) == CMSRET_SUCCESS)
      {
         fastObj->lineNumberOfEntries++;

         /* In addition, we need to add bonding groups as well.
          * There will be 1 default bonding group consisting of these 2 FAST lines.
          * This is what we support on our reference hw/sw.  At runtime, the statuses are updated appropriately.
          */
         mdm_addFastBondingGroup();
         if ((ret = mdm_getObject(MDMOID_DEV2_DSL, &iidStack, (void **) &dslObj)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to get dslObj. ret=%d", ret);
         }
         else
         {
            dslObj->bondingGroupNumberOfEntries+=1; /* 1 bonding group added for gfast lines */  
            ret = mdm_setObject((void **) &dslObj, &iidStack, FALSE);
            mdm_freeObject((void **)&dslObj);
         }
      }
#endif /* DMP_DEVICE2_BONDEDFAST_1 */
      ret = mdm_setObject((void **) &fastObj, &iidStack, FALSE);
      mdm_freeObject((void **)&fastObj);
   }
   else
   {
      /* FAST. is present */

#ifdef DMP_DEVICE2_BONDEDFAST_1
      INIT_INSTANCE_ID_STACK(&iidStack);      
      if ((ret = mdm_getObject(MDMOID_DEV2_FAST, &iidStack, (void **) &fastObj)) == CMSRET_SUCCESS)
      {
         if (fastObj->lineNumberOfEntries < 2)
         {
            /* This is a bonded image running on bonded board, add another FAST line */
            if ((ret = mdm_addFastLine(1)) == CMSRET_SUCCESS)
            {
               fastObj->lineNumberOfEntries++;
               mdm_addFastBondingGroup();
               ret = mdm_setObject((void **) &fastObj, &iidStack, FALSE);
               mdm_freeObject((void **)&fastObj);
               if ((ret = mdm_getObject(MDMOID_DEV2_DSL, &iidStack, (void **) &dslObj)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("Failed to get dslObj. ret=%d", ret);
               }
               else
               {
                  dslObj->bondingGroupNumberOfEntries+=1; /* 1 bonding group added for gfast lines */  
                  ret = mdm_setObject((void **) &dslObj, &iidStack, FALSE);
                  mdm_freeObject((void **)&dslObj);
               }
            }
         }
      }
#else
      /* In non-bonded FAST profile, ensure secondary FAST line is removed */
      ret = mdm_removeFastLine(1);
      if (ret != CMSRET_SUCCESS)
      {
         mdm_freeObject(&mdmObj);
         return ret;
      }

      INIT_INSTANCE_ID_STACK(&iidStack);      
      if ((ret = mdm_getObject(MDMOID_DEV2_FAST, &iidStack, (void **) &fastObj)) == CMSRET_SUCCESS)
      {
         if (fastObj->lineNumberOfEntries != 1)
         {
            fastObj->lineNumberOfEntries = 1;
            ret = mdm_setObject((void **) &fastObj, &iidStack, FALSE);
         }
         mdm_freeObject((void **) &fastObj);
      }
#endif /* DMP_DEVICE2_BONDEDFAST_1 */

      mdm_freeObject(&mdmObj);
   }

   return ret;
}
#endif /* DMP_DEVICE2_FAST_1 */
