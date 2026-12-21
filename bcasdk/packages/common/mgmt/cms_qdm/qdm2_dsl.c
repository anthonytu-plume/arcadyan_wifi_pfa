/***********************************************************************
 *
 *  Copyright (c) 2012  Broadcom Corporation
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
 
#ifdef DMP_DEVICE2_BASELINE_1

#ifdef DMP_DEVICE2_DSL_1

#include "cms.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "bcm_boardctl.h"

#include "adslctlapi.h"
#include "AdslMibDef.h"
#include "devctl_adsl.h"


#ifdef SUPPORT_DSL_GFAST
// in qdm2_fast.c
void qdmFast_cfgProfileInit_dev2(adslCfgProfile *pAdslCfg, unsigned char lineId);
#endif


UBOOL8 qdmDsl_isAtmConnectionLocked(const char *lowerLayers)
{
   adslMibInfo adslMib;
   MdmPathDescriptor pathDesc;
   Dev2DslLineObject *dslLineObj;
   CmsRet ret = CMSRET_SUCCESS;
   long adslMibSize=sizeof(adslMib);
   UBOOL8 isAtm=TRUE;  /* assume an ATM connection by default */

   /* first get the line object underneath this channel */
   INIT_PATH_DESCRIPTOR(&pathDesc);
   ret = cmsMdm_fullPathToPathDescriptor(lowerLayers, &pathDesc);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("qdmDsl_isAtmConnectionLocked : cmsMdm_fullPathToPathDescriptor fail. ret = %d", ret);
      return FALSE;
   }
   if ((ret = cmsObj_get(MDMOID_DEV2_DSL_LINE,&pathDesc.iidStack,0,(void **)&dslLineObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Cannot get line object for this channel to determine encapsulation type, ret=%d", ret);
      return FALSE;
   }
   ret = (CmsRet) xdslCtl_GetObjectValue(dslLineObj->X_BROADCOM_COM_BondingLineNumber, NULL, 0, (char *) &adslMib, &adslMibSize);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get MIB for line %d", dslLineObj->X_BROADCOM_COM_BondingLineNumber);
      cmsObj_free((void **) &dslLineObj);
      return FALSE;
   }
   cmsObj_free((void **) &dslLineObj);

   /* the following logic is copied from rut_dsl.c to figure out if the channel is trained for ATM or PTM mode */
#if defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1)
   UBOOL8 isVdsl=(adslMib.adslConnection.modType == kVdslModVdsl2);
   cmsLog_debug("isVdsl=%d", isVdsl);
   cmsLog_debug("MIB rcv2Info %d %d", adslMib.vdslInfo[0].rcv2Info.tmType[0], adslMib.vdslInfo[0].rcv2Info.tmType[1]);
   cmsLog_debug("MIB xmt2Info %d %d", adslMib.vdslInfo[0].xmt2Info.tmType[0], adslMib.vdslInfo[0].xmt2Info.tmType[1]);

   /* a 1 in tmType[0] means DPAPI_DATA_ATM */
   /* a 4 in tmType[0] means DPAPI_DATA_NITRO - ATM with header compression, possible with Broadcom CO */
   if (isVdsl)
   {
      if ((adslMib.vdslInfo[0].xmt2Info.tmType[0] != 1) &&
          (adslMib.vdslInfo[0].xmt2Info.tmType[0] != 4))
      {
         /* this is a PTM connection */
         isAtm = FALSE;
      }
   }
   else
#endif /* defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1) */
   {
      UINT8 connType=adslMib.adsl2Info2lp[0].xmtChanInfo.connectionType;

      cmsLog_debug("adsl connType=%d", connType);
      if ((connType != 1) && (connType != 4))
      {
         /* this is a PTM connection */
         isAtm = FALSE;
      }
   }
   cmsLog_debug("isAtm=%d", isAtm);
   return isAtm;
}

/* given a dsl line full path, find the active channel above it */
UBOOL8 qdmDsl_getChannelFullPathFromLineFullPathLocked(const char *lineFullPath, char **channelFullPath)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslChannelObject *dslChannelObj = NULL;
   MdmPathDescriptor channelPathDesc;
   UBOOL8 found = FALSE;

   while ((!found) &&
          (cmsObj_getNext(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(dslChannelObj->lowerLayers, lineFullPath))
      {
         if ((dslChannelObj->enable) &&
             (!cmsUtl_strcmp(dslChannelObj->status, MDMVS_UP)))
         {
            found= TRUE;
            INIT_PATH_DESCRIPTOR(&channelPathDesc);
            channelPathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
            channelPathDesc.iidStack = iidStack;
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,channelFullPath);
         }
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   return (found);
}

void qdmDsl_getPath1LineRateLocked_dev2(int *lineRate)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslChannelObject *dslChannelObj = NULL;
   UBOOL8 found = FALSE;
   int rate = 0;

   while ((!found) &&
          (cmsObj_getNext(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj) == CMSRET_SUCCESS))
   {
      if ((dslChannelObj->enable) &&
          (!cmsUtl_strcmp(dslChannelObj->status, MDMVS_UP)))
      {
         /* Path/Bearer 1: Up Stream Rate */
         rate = dslChannelObj->X_BROADCOM_COM_UpstreamCurrRate_2;
         found = TRUE;
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   *lineRate = rate;
}

/* isVdsl is TRUE if VDSL, else ADSL of some sort. isAtm is TRUE if ATM mode, else PTM mode */
void qdmDsl_getDSLTrainedModeLocked_dev2(UBOOL8 *isVdsl, UBOOL8 *isAtm)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found=FALSE;
   Dev2DslLineObject *dslLineObj;
   *isVdsl = FALSE;
   *isAtm = TRUE;
   adslMibInfo adslMib;
   long adslMibSize=sizeof(adslMib);
   UINT32 lineNumber = 0;
   CmsRet ret = CMSRET_SUCCESS;
   
   /* first check to see if the Line is trained for VDSL */
   while (!found &&
          cmsObj_getNext(MDMOID_DEV2_DSL_LINE, &iidStack, (void **)&dslLineObj) == CMSRET_SUCCESS)

   {
      if (dslLineObj->enable && !cmsUtl_strcmp(dslLineObj->status, MDMVS_UP))
      {
         found = TRUE;
         if (!cmsUtl_strncmp(dslLineObj->standardUsed, "G.993.2",strlen("G.993.2")))
         {
            *isVdsl = TRUE;
         }
         lineNumber = dslLineObj->X_BROADCOM_COM_BondingLineNumber;
      }
      cmsObj_free((void **) &dslLineObj);
   }
#ifdef DMP_DEVICE2_FAST_1
   if (!found)
   {
      /* is DSL Line is not up, try FAST Line */
      Dev2FastLineObject *fastLineObj=NULL;
   
      INIT_INSTANCE_ID_STACK(&iidStack);
      while (!found &&
             cmsObj_getNext(MDMOID_DEV2_FAST_LINE, &iidStack, (void **)&fastLineObj) == CMSRET_SUCCESS)
      {
         if (fastLineObj->enable && !cmsUtl_strcmp(fastLineObj->status, MDMVS_UP))
         {
            found = TRUE;
            *isVdsl = TRUE;
            lineNumber = fastLineObj->X_BROADCOM_COM_BondingLineNumber;
         }
         cmsObj_free((void **) &fastLineObj);
      }
   }
#endif   
   if (found)
   {
      ret = (CmsRet) xdslCtl_GetObjectValue(lineNumber, NULL, 0, (char *) &adslMib, &adslMibSize);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get MIB for line %d", lineNumber);
      }
      else
      {

         /* the following logic is copied from rut_dsl.c to figure out if the channel is trained for ATM or PTM mode */
#if defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1)
         cmsLog_debug("MIB rcv2Info %d %d", adslMib.vdslInfo[0].rcv2Info.tmType[0], adslMib.vdslInfo[0].rcv2Info.tmType[1]);
         cmsLog_debug("MIB xmt2Info %d %d", adslMib.vdslInfo[0].xmt2Info.tmType[0], adslMib.vdslInfo[0].xmt2Info.tmType[1]);
	   
         /* a 1 in tmType[0] means DPAPI_DATA_ATM */
         /* a 4 in tmType[0] means DPAPI_DATA_NITRO - ATM with header compression, possible with Broadcom CO */
         if (*isVdsl)
         {
            if ((adslMib.vdslInfo[0].xmt2Info.tmType[0] != 1) &&
                (adslMib.vdslInfo[0].xmt2Info.tmType[0] != 4))
            {
               /* this is a PTM connection */
               *isAtm = FALSE;
            }
         }
         else
#endif /* defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1) */
         {
            UINT8 connType=adslMib.adsl2Info2lp[0].xmtChanInfo.connectionType;
            
            cmsLog_debug("adsl connType=%d", connType);
            if ((connType != 1) && (connType != 4))
            {
               /* this is a PTM connection */
               *isAtm = FALSE;
            }
         }            
      } /* get adslMib ok */
   } /*found */   
   cmsLog_debug("isAtm=%d, isVdsl=%d", *isAtm,*isVdsl);
}

UBOOL8 qdmDsl_isXdslLinkUpLocked_dev2()
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslLineObject *dslLineObj;

   while (cmsObj_getNext(MDMOID_DEV2_DSL_LINE, &iidStack, (void **)&dslLineObj) == CMSRET_SUCCESS)
   {
      if (dslLineObj->enable && !cmsUtl_strcmp(dslLineObj->status, MDMVS_UP))
      {
         cmsObj_free((void **) &dslLineObj);
         return TRUE;
      }
      cmsObj_free((void **) &dslLineObj);
   }
#ifdef DMP_DEVICE2_FAST_1
   {
   /* is DSL Line is not up, try FAST Line */
   Dev2FastLineObject *fastLineObj=NULL;
   
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (cmsObj_getNext(MDMOID_DEV2_FAST_LINE, &iidStack, (void **)&fastLineObj) == CMSRET_SUCCESS)
   {
      if (fastLineObj->enable && !cmsUtl_strcmp(fastLineObj->status, MDMVS_UP))
      {
         cmsObj_free((void **) &fastLineObj);
         return TRUE;
      }
      cmsObj_free((void **) &fastLineObj);
   }
   }
#endif
   return FALSE;
}

#ifdef DMP_DEVICE2_BONDEDDSL_1
/* Returns Admin status enabled/not enabled */
void qdmDsl_isDslBondingEnabled_dev2(UBOOL8 *enabled)
{
   UBOOL8 found = FALSE;
   Dev2DslBondingGroupObject *dslBondingGroupObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   while (!found && cmsObj_getNext(MDMOID_DEV2_DSL_BONDING_GROUP, &iidStack, (void **) &dslBondingGroupObj) == CMSRET_SUCCESS)
   {
      if (dslBondingGroupObj->enable == TRUE) 
      {
         found = TRUE;
      }
      cmsObj_free((void **) &dslBondingGroupObj);      
   }
   if (found)
   {
      *enabled = TRUE;
   }
   else
   {
      *enabled = FALSE;
   }
}

/* The bonding scheme of the group: ATM or Ethernet. 
 * Operational in this routine means the bonding group is active even though it may be down now.
 *     1. if bonding is enabled, bonding status is UP but bonding group status is not NONE, this is not used for lowerLayer
 *     2. if (bonding is enabled, bonding status is UP, bonding group status is NONE) OR
 *           (bonding is enabled, bonding status is DOWN, this is used for lowerLayer since DSL Channel is down too)
 */
void qdmDsl_isDslBondingGroupStatusOperational_dev2(char *name,UBOOL8 *operational)
{
   UBOOL8 found = FALSE;
   Dev2DslBondingGroupObject *dslBondingGroupObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;


   while (!found && cmsObj_getNext(MDMOID_DEV2_DSL_BONDING_GROUP, &iidStack, (void **) &dslBondingGroupObj) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(dslBondingGroupObj->name, name))
      {
         found = TRUE;
         if (dslBondingGroupObj->enable)
         {
            if (((!cmsUtl_strcmp(dslBondingGroupObj->groupStatus, MDMVS_NONE)) &&
                 (!cmsUtl_strcmp(dslBondingGroupObj->status, MDMVS_UP))) ||
                (!cmsUtl_strcmp(dslBondingGroupObj->status, MDMVS_LOWERLAYERDOWN)))
            {
               *operational = TRUE;
            }
            else
            {
               *operational = FALSE;
            }
         }
         else
         {
            *operational = FALSE;
         }
      }
      cmsObj_free((void **) &dslBondingGroupObj);      
   }
}
#endif /* DMP_DEVICE2_BONDEDDSL_1 */

/* given a dsl line full path, return the ATM channel above it */
UBOOL8 qdmDsl_getATMChannelFullPathFromLineFullPathLocked(const char *lineFullPath, char **channelFullPath)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslChannelObject *dslChannelObj = NULL;
   MdmPathDescriptor channelPathDesc;
   UBOOL8 found = FALSE;

   while ((!found) &&
          (cmsObj_getNext(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(dslChannelObj->lowerLayers, lineFullPath))
      {
         if ((dslChannelObj->enable) &&
             (!cmsUtl_strcmp(dslChannelObj->status, MDMVS_UP)))
         {
            found= TRUE;
            INIT_PATH_DESCRIPTOR(&channelPathDesc);
            channelPathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
            channelPathDesc.iidStack = iidStack;
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,channelFullPath);
         }
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   return (found);
}

/* given a dsl line full path, return the PTM channel above it */
UBOOL8 qdmDsl_getPTMChannelFullPathFromLineFullPathLocked(const char *lineFullPath, char **channelFullPath)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslChannelObject *dslChannelObj = NULL;
   MdmPathDescriptor channelPathDesc;
   UBOOL8 found = FALSE;

   while ((!found) &&
          (cmsObj_getNext(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(dslChannelObj->lowerLayers, lineFullPath))
      {
         if ((dslChannelObj->enable) &&
             (!cmsUtl_strcmp(dslChannelObj->status, MDMVS_UP)))
         {
            found= TRUE;
            INIT_PATH_DESCRIPTOR(&channelPathDesc);
            channelPathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
            channelPathDesc.iidStack = iidStack;
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,channelFullPath);
         }
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   return (found);
}

/* lowerLayers is a CSL of lower layer.
 * This routine will look at the current status and not read from driver(???)
 */
UBOOL8 qdmDsl_isAnyLowerLayerChannelUpLocked_dev2(char *lowerLayers)
{
   char *pLowerLayers;
   char *pNext=NULL;
   char *pToken;
   int found = FALSE;
   MdmPathDescriptor lowerLayerPathDesc;
   
   pLowerLayers = cmsMem_strdup(lowerLayers);
   pToken = strtok_r(pLowerLayers,",",&pNext);
   while (pToken)
   {
      INIT_PATH_DESCRIPTOR(&lowerLayerPathDesc);
      if (cmsMdm_fullPathToPathDescriptor(pToken, &lowerLayerPathDesc) == CMSRET_SUCCESS)
      {
         if (lowerLayerPathDesc.oid == MDMOID_DEV2_FAST_LINE)
         {
            Dev2FastLineObject *fastLineObj=NULL;
            
            if (cmsObj_get(lowerLayerPathDesc.oid,&lowerLayerPathDesc.iidStack,
                           0,(void **)&fastLineObj) == CMSRET_SUCCESS)
            {
               if (!cmsUtl_strcmp(fastLineObj->status,MDMVS_UP))
               {
                  found = TRUE;
               }
               cmsObj_free((void **)&fastLineObj);
            }
         }
         else if (lowerLayerPathDesc.oid == MDMOID_DEV2_DSL_CHANNEL)
         {
            Dev2DslChannelObject *dslChannelObj=NULL;
            
            if (cmsObj_get(lowerLayerPathDesc.oid,&lowerLayerPathDesc.iidStack,
                           0,(void **)&dslChannelObj) == CMSRET_SUCCESS)
            {
               if (!cmsUtl_strcmp(dslChannelObj->status,MDMVS_UP))
               {
                  found = TRUE;
               }
               cmsObj_free((void **)&dslChannelObj);
            }
         }
         else if (lowerLayerPathDesc.oid == MDMOID_DEV2_DSL_BONDING_GROUP)
         {
            Dev2DslBondingGroupObject *dslBondingGroupObj=NULL;
            
            if (cmsObj_get(lowerLayerPathDesc.oid,&lowerLayerPathDesc.iidStack,
                           0,(void **)&dslBondingGroupObj) == CMSRET_SUCCESS)
            {
               if (!cmsUtl_strcmp(dslBondingGroupObj->status,MDMVS_UP))
               {
                  found = TRUE;
               }
               cmsObj_free((void **)&dslBondingGroupObj);
            }
         }
         else
         {
            cmsLog_error("Unexpected lowerlayer %s (oid=%d)", pToken, lowerLayerPathDesc.oid);
         }

         if (found)
         {
            break;
         }

         pToken = strtok_r(NULL,",",&pNext);
      } 
      else
      {
         /* something is wrong */
         break;
      }
   } /* while */
   CMSMEM_FREE_BUF_AND_NULL_PTR(pLowerLayers);
   return (found);
}

void qdmDsl_getModulationTypeStrLocked(int lineNumber, char *modeStr)
{
   adslMibInfo adslMib;
   long adslMibSize=sizeof(adslMib);
   CmsRet ret = CMSRET_SUCCESS;

   ret = (CmsRet) xdslCtl_GetObjectValue(lineNumber, NULL, 0, (char *) &adslMib, &adslMibSize);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get MIB for line %d", lineNumber);
   }
   else
   {
      switch (adslMib.adslConnection.modType)
      {
      case kAdslModGdmt:
         cmsUtl_strcpy(modeStr,"ADSL_G.dmt");
         break;
      case kAdslModT1413:
         cmsUtl_strcpy(modeStr,"ADSL_ANSI_T1.413");
         break;
      case kAdslModGlite:
         cmsUtl_strcpy(modeStr,"ADSL_G.lite");
         break;
      case kAdslModAdsl2:
         cmsUtl_strcpy(modeStr,"ADSL_G.dmt.bis");
         break;
      case kAdslModAdsl2p:
         cmsUtl_strcpy(modeStr,"ADSL_2plus");
         break;
      case kAdslModReAdsl2:
         cmsUtl_strcpy(modeStr,"ADSL_re-adsl");
         break;
      case kVdslModVdsl2:
         cmsUtl_strcpy(modeStr,"VDSL2");
         break;
#ifdef DMP_DEVICE2_FAST_1
      case kXdslModGfast:
         cmsUtl_strcpy(modeStr,"G.fast");
         break;
#endif
      default:
         cmsUtl_strcpy(modeStr,"unknown");
         break;
      } /* modulationType */
   }
}

CmsRet qdmDsl_getLineIdFromChannelFullPathLocked_dev2(const char *fullPath,
                                                      UINT32 *lineId)
{
   MdmPathDescriptor pathDesc;
   CmsRet ret = CMSRET_SUCCESS;
   Dev2DslChannelObject *dslChannelObj = NULL;
   Dev2DslLineObject *dslLineObj = NULL;

   *lineId = 0;

   INIT_PATH_DESCRIPTOR(&pathDesc);
   ret = cmsMdm_fullPathToPathDescriptor(fullPath, &pathDesc);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d", fullPath, ret);
      return ret;
   }
   if ((cmsObj_get(pathDesc.oid, &(pathDesc.iidStack), 0, (void **) &dslChannelObj)) == CMSRET_SUCCESS)
   {
      /* the lower layer is the dsl line full path */
      INIT_PATH_DESCRIPTOR(&pathDesc);
      ret = cmsMdm_fullPathToPathDescriptor(fullPath, &pathDesc);
      if (ret == CMSRET_SUCCESS)
      {
         if ((cmsObj_get(pathDesc.oid, &(pathDesc.iidStack), 0, (void **) &dslLineObj)) == CMSRET_SUCCESS)
         {
            *lineId = dslLineObj->X_BROADCOM_COM_BondingLineNumber;
            cmsObj_free((void **) &dslLineObj);
         }
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   return (ret);
}

void qdmDsl_cfgProfileInit_dev2(adslCfgProfile *pAdslCfg, const Dev2DslLineObject *pDslLineObj)
{
    long dslCfgParam = pDslLineObj->X_BROADCOM_COM_DslCfgParam;

    pAdslCfg->adslHsModeSwitchTime = pDslLineObj->X_BROADCOM_COM_DslHsModeSwitchTime;
    pAdslCfg->adslLOMTimeThldSec = pDslLineObj->X_BROADCOM_COM_DslLOMTimeThldSec;
    pAdslCfg->adslPwmSyncClockFreq = pDslLineObj->X_BROADCOM_COM_DslPwmSyncClockFreq;
    pAdslCfg->adslShowtimeMarginQ4 = pDslLineObj->X_BROADCOM_COM_DslShowtimeMarginQ4;
    pAdslCfg->adslTrainingMarginQ4 = pDslLineObj->X_BROADCOM_COM_DslTrainingMarginQ4;
    pAdslCfg->adslDemodCapMask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg1Mask;
    pAdslCfg->adslDemodCapValue = pDslLineObj->X_BROADCOM_COM_DslPhyCfg1Value;
    pAdslCfg->adslDemodCap2Mask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg2Mask;
    pAdslCfg->adslDemodCap2Value = pDslLineObj->X_BROADCOM_COM_DslPhyCfg2Value;
    pAdslCfg->adsl2Param = pDslLineObj->X_BROADCOM_COM_DslParam;
#ifdef SUPPORT_CFG_PROFILE
    pAdslCfg->xdslAuxFeaturesMask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg3Mask;
    pAdslCfg->xdslAuxFeaturesValue = pDslLineObj->X_BROADCOM_COM_DslPhyCfg3Value;
    pAdslCfg->vdslCfgFlagsMask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg4Mask;
    pAdslCfg->vdslCfgFlagsValue = pDslLineObj->X_BROADCOM_COM_DslPhyCfg4Value;
    pAdslCfg->xdslCfg1Mask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg5Mask;
    pAdslCfg->xdslCfg1Value = pDslLineObj->X_BROADCOM_COM_DslPhyCfg5Value;
    pAdslCfg->xdslCfg2Mask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg6Mask;
    pAdslCfg->xdslCfg2Value = pDslLineObj->X_BROADCOM_COM_DslPhyCfg6Value;
    pAdslCfg->xdslCfg3Mask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg7Mask;
    pAdslCfg->xdslCfg3Value = pDslLineObj->X_BROADCOM_COM_DslPhyCfg7Value;
    pAdslCfg->xdslCfg4Mask = pDslLineObj->X_BROADCOM_COM_DslPhyCfg8Mask;
    pAdslCfg->xdslCfg4Value = pDslLineObj->X_BROADCOM_COM_DslPhyCfg8Value;
#endif
    pAdslCfg->maxUsDataRateKbps = pDslLineObj->X_BROADCOM_COM_DslPhyUsDataRateKbps;
    pAdslCfg->maxDsDataRateKbps = pDslLineObj->X_BROADCOM_COM_DslPhyDsDataRateKbps;
    pAdslCfg->maxAggrDataRateKbps = pDslLineObj->X_BROADCOM_COM_DslPhyAggrDataRateKbps;
    pAdslCfg->xdslMiscCfgParam = pDslLineObj->X_BROADCOM_COM_DslPhyMiscCfgParam;

    cmsLog_debug("AdslModulationCfg=%s\n", pDslLineObj->X_BROADCOM_COM_AdslModulationCfg);

    /* Modulation type */
    dslCfgParam &= ~kAdslCfgModMask;
    if(cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg, MDMVS_ADSL_MODULATION_ALL)) {
        /* Note: MDMVS_ADSL_MODULATION_ALL does not include AnnexM */
        dslCfgParam |= kAdslCfgModGdmtOnly | kAdslCfgModGliteOnly | kAdslCfgModAdsl2Only | kAdslCfgModAdsl2pOnly | kAdslCfgModT1413Only;
#if defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1)
        dslCfgParam |= kDslCfgModVdsl2Only;
#ifdef SUPPORT_DSL_GFAST
        dslCfgParam |= kDslCfgModGfastOnly;
#endif
#ifdef CONFIG_MGFAST_SUPPORT
        // dslCfgParam |= kDslCfgModMgfastOnly;   /* TO DO: Uncomment this when MG.fast is officially supported */
#endif
#endif
        pAdslCfg->adsl2Param |= kAdsl2CfgReachExOn;
    }
    else {
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_G_DMT))
            dslCfgParam |= kAdslCfgModGdmtOnly;
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_G_LITE))
            dslCfgParam |= kAdslCfgModGliteOnly;
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_G_DMT_BIS))
            dslCfgParam |= kAdslCfgModAdsl2Only;
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_RE_ADSL))
            pAdslCfg->adsl2Param |= kAdsl2CfgReachExOn;
        else
            pAdslCfg->adsl2Param &= ~kAdsl2CfgReachExOn;
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_2PLUS))
            dslCfgParam |= kAdslCfgModAdsl2pOnly;
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_ADSL_ANSI_T1_413))
            dslCfgParam |= kAdslCfgModT1413Only;
#if defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1)
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_VDSL2))
            dslCfgParam |= kDslCfgModVdsl2Only;
#ifdef SUPPORT_DSL_GFAST
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_G_FAST))
            dslCfgParam |= kDslCfgModGfastOnly;
#endif
#ifdef CONFIG_MGFAST_SUPPORT
        if (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg,MDMVS_MG_FAST))
            dslCfgParam |= kDslCfgModMgfastOnly;
#endif
#endif
    }

    if ( (cmsUtl_isSubOptionPresent(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg, MDMVS_ANNEXM)) ||
        (pDslLineObj->X_BROADCOM_COM_ADSL2_AnnexM == TRUE) )
        pAdslCfg->adsl2Param |= kAdsl2CfgAnnexMEnabled;
    else
        pAdslCfg->adsl2Param &= ~(kAdsl2CfgAnnexMEnabled | kAdsl2CfgAnnexMOnly | kAdsl2CfgAnnexMpXMask);

    /* Phone line pair */
    dslCfgParam &= ~kAdslCfgLinePairMask;
    if (pDslLineObj->lineNumber == ADSL_LINE_INNER_PAIR)
        dslCfgParam |= kAdslCfgLineInnerPair;
    else
        dslCfgParam |= kAdslCfgLineOuterPair;

    /* Bit swap */
    pAdslCfg->adslDemodCapMask |= kXdslBitSwapEnabled;
    if (!strcmp(pDslLineObj->X_BROADCOM_COM_Bitswap, MDMVS_ON))
        pAdslCfg->adslDemodCapValue |= kXdslBitSwapEnabled;
    else
        pAdslCfg->adslDemodCapValue &= ~kXdslBitSwapEnabled;

    /* SRA */
    pAdslCfg->adslDemodCapMask |= kXdslSRAEnabled;
    if (!strcmp(pDslLineObj->X_BROADCOM_COM_SRA, MDMVS_ON))
        pAdslCfg->adslDemodCapValue |= kXdslSRAEnabled;
    else
        pAdslCfg->adslDemodCapValue &= ~kXdslSRAEnabled;

    if(pAdslCfg->adsl2Param & kAdsl2CfgAnnexMEnabled) {
        if(kAdslCfgModAny == (dslCfgParam & kAdslCfgModMask))
            pAdslCfg->adsl2Param |= kAdsl2CfgAnnexMOnly;
        else
            pAdslCfg->adsl2Param &= ~kAdsl2CfgAnnexMOnly;
    }
#ifdef DMP_VDSL2WAN_1
    pAdslCfg->vdslParam = 0;
    pAdslCfg->vdslParam1 = 0;
    if( dslCfgParam & kDslCfgModVdsl2Only ){
        if(pDslLineObj->X_BROADCOM_COM_VDSL_8a)
            pAdslCfg->vdslParam |= kVdslProfile8a;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_8b)
            pAdslCfg->vdslParam |= kVdslProfile8b;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_8c)
            pAdslCfg->vdslParam |= kVdslProfile8c;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_8d)
            pAdslCfg->vdslParam |= kVdslProfile8d;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_12a)
            pAdslCfg->vdslParam |= kVdslProfile12a;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_12b)
            pAdslCfg->vdslParam |= kVdslProfile12b;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_17a)
            pAdslCfg->vdslParam |= kVdslProfile17a;
        if(pDslLineObj->X_BROADCOM_COM_VDSL_30a)
            pAdslCfg->vdslParam |= kVdslProfile30a;
#ifdef CONFIG_VDSLBRCMPRIV1_SUPPORT
        if(pDslLineObj->X_BROADCOM_COM_VDSL_35b)
            pAdslCfg->vdslParam |= kVdslProfile35b;
#endif
#ifdef CONFIG_VDSLBRCMPRIV2_SUPPORT
        if(pDslLineObj->X_BROADCOM_COM_VDSL_BrcmPriv2)
            pAdslCfg->vdslParam |= kVdslProfileBrcmPriv2;
#endif
        if(pDslLineObj->X_BROADCOM_COM_VDSL_US0_8a)
            pAdslCfg->vdslParam |= kVdslUS0Mask;
    }
#ifdef SUPPORT_DSL_GFAST
    if((dslCfgParam & kDslCfgModGfastOnly)
#ifdef CONFIG_MGFAST_SUPPORT
        || (dslCfgParam & kDslCfgModMgfastOnly)
#endif
        )
    {
        qdmFast_cfgProfileInit_dev2(pAdslCfg,pDslLineObj->X_BROADCOM_COM_BondingLineNumber);
    }
#endif
#endif

    dslCfgParam &= ~kAdslCfgDemodCapMask;
    if(pAdslCfg->adslDemodCapMask)
        dslCfgParam |= kAdslCfgDemodCapOn;

    dslCfgParam &= ~kAdslCfgDemodCap2Mask;
    if(pAdslCfg->adslDemodCap2Mask)
        dslCfgParam |= kAdslCfgDemodCap2On;

    dslCfgParam &= ~kAdslCfgTrellisMask;
    if(pAdslCfg->adslDemodCapValue&kXdslTrellisEnabled)
        dslCfgParam |= kAdslCfgTrellisOn;
    else
        dslCfgParam |= kAdslCfgTrellisOff;

#ifdef ANNEX_C
    pAdslCfg->adslAnnexCParam = dslCfgParam;
#else
    pAdslCfg->adslAnnexAParam = dslCfgParam;
#endif

#ifdef CONFIG_MGFAST_SUPPORT
  {
    BcmRet ret;
    ret = devCtl_getBaseMacAddress((UINT8 *)&pAdslCfg->p2mp_ntid[0]);
    if(BCMRET_SUCCESS != ret)
        cmsLog_error("*** devCtl_getBaseMacAddress() failed(%d)! ***\n", ret);
  }
#endif

    cmsLog_debug("*** adslCfgParam=0x%lX vdslParam=0x%X ***\n", dslCfgParam, pAdslCfg->vdslParam);
}

void qdmDsl_intfCfgInit_dev2(const adslCfgProfile *pAdslCfg,  Dev2DslLineObject *pDslLineObj)
{
    int len;
    char    cfgModType[BUFLEN_128];
#ifdef ANNEX_C
    ulong   dslCfgParam = pAdslCfg->adslAnnexCParam;
#else
    ulong   dslCfgParam = pAdslCfg->adslAnnexAParam;
#endif
    pDslLineObj->X_BROADCOM_COM_DslCfgParam = dslCfgParam;
    pDslLineObj->X_BROADCOM_COM_DslHsModeSwitchTime = pAdslCfg->adslHsModeSwitchTime;
    pDslLineObj->X_BROADCOM_COM_DslLOMTimeThldSec = pAdslCfg->adslLOMTimeThldSec;
    pDslLineObj->X_BROADCOM_COM_DslPwmSyncClockFreq = pAdslCfg->adslPwmSyncClockFreq;
    pDslLineObj->X_BROADCOM_COM_DslShowtimeMarginQ4 = pAdslCfg->adslShowtimeMarginQ4;
    pDslLineObj->X_BROADCOM_COM_DslTrainingMarginQ4 = pAdslCfg->adslTrainingMarginQ4;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg1Mask = pAdslCfg->adslDemodCapMask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg1Value = pAdslCfg->adslDemodCapValue;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg2Mask = pAdslCfg->adslDemodCap2Mask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg2Value = pAdslCfg->adslDemodCap2Value;
    pDslLineObj->X_BROADCOM_COM_DslParam = pAdslCfg->adsl2Param;
#ifdef SUPPORT_CFG_PROFILE
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg3Mask = pAdslCfg->xdslAuxFeaturesMask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg3Value = pAdslCfg->xdslAuxFeaturesValue;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg4Mask = pAdslCfg->vdslCfgFlagsMask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg4Value = pAdslCfg->vdslCfgFlagsValue;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg5Mask = pAdslCfg->xdslCfg1Mask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg5Value = pAdslCfg->xdslCfg1Value;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg6Mask = pAdslCfg->xdslCfg2Mask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg6Value = pAdslCfg->xdslCfg2Value;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg7Mask = pAdslCfg->xdslCfg3Mask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg7Value = pAdslCfg->xdslCfg3Value;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg8Mask = pAdslCfg->xdslCfg4Mask;
    pDslLineObj->X_BROADCOM_COM_DslPhyCfg8Value = pAdslCfg->xdslCfg4Value;
#endif

    pDslLineObj->X_BROADCOM_COM_DslPhyUsDataRateKbps = pAdslCfg->maxUsDataRateKbps;
    pDslLineObj->X_BROADCOM_COM_DslPhyDsDataRateKbps = pAdslCfg->maxDsDataRateKbps;
    pDslLineObj->X_BROADCOM_COM_DslPhyAggrDataRateKbps = pAdslCfg->maxAggrDataRateKbps;
    pDslLineObj->X_BROADCOM_COM_DslPhyMiscCfgParam = pAdslCfg->xdslMiscCfgParam;

    /* Modulations */
    cmsMem_free(pDslLineObj->X_BROADCOM_COM_AdslModulationCfg);
    if((kAdslCfgModAny == (dslCfgParam & kAdslCfgModMask)) && !(pAdslCfg->adsl2Param & kAdsl2CfgAnnexMEnabled)) {
        pDslLineObj->X_BROADCOM_COM_AdslModulationCfg = cmsMem_strdup(MDMVS_ADSL_MODULATION_ALL);
    }
    else {
        memset(cfgModType, 0, BUFLEN_128);

        if(dslCfgParam & kAdslCfgModGdmtOnly) {
            strcat(cfgModType,MDMVS_ADSL_G_DMT);
            strcat(cfgModType,", ");
        }
        if(dslCfgParam & kAdslCfgModGliteOnly) {
            strcat(cfgModType,MDMVS_ADSL_G_LITE);
            strcat(cfgModType,", ");
        }
        if(dslCfgParam & kAdslCfgModT1413Only) {
            strcat(cfgModType,MDMVS_ADSL_ANSI_T1_413);
            strcat(cfgModType,", ");
        }
        if(dslCfgParam & kAdslCfgModAdsl2Only) {
            strcat(cfgModType,MDMVS_ADSL_G_DMT_BIS);
            strcat(cfgModType,", ");
        }
        if(pAdslCfg->adsl2Param & kAdsl2CfgReachExOn) {
            strcat(cfgModType,MDMVS_ADSL_RE_ADSL);
            strcat(cfgModType,", ");
        }
        if(dslCfgParam & kAdslCfgModAdsl2pOnly) {
            strcat(cfgModType,MDMVS_ADSL_2PLUS);
            strcat(cfgModType,", ");
        }
        if(pAdslCfg->adsl2Param & kAdsl2CfgAnnexMEnabled) {
            strcat(cfgModType,MDMVS_ANNEXM);
            strcat(cfgModType,", ");
        }
#if defined(DMP_VDSL2WAN_1) || defined(DMP_X_BROADCOM_COM_VDSL2WAN_1)
        if(dslCfgParam & kDslCfgModVdsl2Only) {
            strcat(cfgModType,MDMVS_VDSL2);
            strcat(cfgModType,", ");
        }
#ifdef SUPPORT_DSL_GFAST
        if(dslCfgParam & kDslCfgModGfastOnly) {
            strcat(cfgModType,MDMVS_G_FAST);
            strcat(cfgModType,", ");
        }
#endif
#ifdef CONFIG_MGFAST_SUPPORT
        if(dslCfgParam & kDslCfgModMgfastOnly) {
            strcat(cfgModType,MDMVS_MG_FAST);
            strcat(cfgModType,", ");
        }
#endif
#endif
        /* take out the last ", " */
        len = strlen(cfgModType);
        if (len > 2) {
           cfgModType[len-2] = '\0';
           pDslLineObj->X_BROADCOM_COM_AdslModulationCfg = cmsMem_strdup(cfgModType);
        }
        else {
           /* default will be all */
           pDslLineObj->X_BROADCOM_COM_AdslModulationCfg = cmsMem_strdup(MDMVS_ADSL_MODULATION_ALL);
        }
    }
    pDslLineObj->X_BROADCOM_COM_ADSL2_AnnexM = ((pAdslCfg->adsl2Param & kAdsl2CfgAnnexMEnabled) != 0);

    /* VDSL2 profile */
#ifdef  DMP_VDSL2WAN_1
    pDslLineObj->X_BROADCOM_COM_VDSL_8a = ((pAdslCfg->vdslParam & kVdslProfile8a) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_8b = ((pAdslCfg->vdslParam & kVdslProfile8b) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_8c = ((pAdslCfg->vdslParam & kVdslProfile8c) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_8d = ((pAdslCfg->vdslParam & kVdslProfile8d) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_12a = ((pAdslCfg->vdslParam & kVdslProfile12a) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_12b = ((pAdslCfg->vdslParam & kVdslProfile12b) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_17a = ((pAdslCfg->vdslParam & kVdslProfile17a) != 0);
    pDslLineObj->X_BROADCOM_COM_VDSL_30a = ((pAdslCfg->vdslParam & kVdslProfile30a) != 0);
#ifdef CONFIG_VDSLBRCMPRIV1_SUPPORT
    pDslLineObj->X_BROADCOM_COM_VDSL_35b = ((pAdslCfg->vdslParam & kVdslProfile35b) != 0);
#endif
#ifdef CONFIG_VDSLBRCMPRIV2_SUPPORT
    pDslLineObj->X_BROADCOM_COM_VDSL_BrcmPriv2 = ((pAdslCfg->vdslParam & kVdslProfileBrcmPriv2) != 0);
#endif
    pDslLineObj->X_BROADCOM_COM_VDSL_US0_8a = ((pAdslCfg->vdslParam & kVdslUS0Mask) != 0);
#endif

    /* Capability */
   /* sra */
    cmsMem_free(pDslLineObj->X_BROADCOM_COM_SRA);
    if (pAdslCfg->adslDemodCapValue & kXdslSRAEnabled)
        pDslLineObj->X_BROADCOM_COM_SRA = cmsMem_strdup(MDMVS_ON);
    else
        pDslLineObj->X_BROADCOM_COM_SRA = cmsMem_strdup(MDMVS_OFF);
    /* bitswap */
    cmsMem_free(pDslLineObj->X_BROADCOM_COM_Bitswap);
    if (pAdslCfg->adslDemodCapValue & kXdslBitSwapEnabled)
        pDslLineObj->X_BROADCOM_COM_Bitswap = cmsMem_strdup(MDMVS_ON);
    else
        pDslLineObj->X_BROADCOM_COM_Bitswap = cmsMem_strdup(MDMVS_OFF);

    if(kAdslCfgLineOuterPair == (dslCfgParam & kAdslCfgLinePairMask))
       pDslLineObj->lineNumber = ADSL_LINE_OUTER_PAIR;
    else
       pDslLineObj->lineNumber = ADSL_LINE_INNER_PAIR;
}


#ifdef DMP_DEVICE2_FAST_1
// TODO: move all this FAST code to qdm_fast.c
/* Given a fast line full path, find the ptm channel above it.
 * In FAST data model, there is no concept of channel; there are a lot of shared parameters
 * in in FAST and DSL data model.   We need to get the channel object and get those parameters.
 * The channel won't be up.
 */
UBOOL8 qdmDsl_getChannelFullPathFromFastLineFullPathLocked(const char *lineFullPath, char **channelFullPath)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslChannelObject *dslChannelObj = NULL;
   MdmPathDescriptor channelPathDesc;
   UBOOL8 found = FALSE;

   while ((!found) &&
          (cmsObj_getNext(MDMOID_DEV2_DSL_CHANNEL, &iidStack, (void **) &dslChannelObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(dslChannelObj->lowerLayers, lineFullPath))
      {
         if (!cmsUtl_strcmp(dslChannelObj->linkEncapsulationUsed, MDMVS_G_993_2_ANNEX_K_PTM))
         {
            found= TRUE;
            INIT_PATH_DESCRIPTOR(&channelPathDesc);
            channelPathDesc.oid = MDMOID_DEV2_DSL_CHANNEL;
            channelPathDesc.iidStack = iidStack;
            cmsMdm_pathDescriptorToFullPathNoEndDot(&channelPathDesc,channelFullPath);
         }
      }
      cmsObj_free((void **) &dslChannelObj);
   }
   return (found);
}
#endif /* DMP_DEVICE2_FAST_1 */

#endif /* DMP_DEVICE2_DSL_1 */

#endif /* DMP_DEVICE2_BASELINE_1 */

