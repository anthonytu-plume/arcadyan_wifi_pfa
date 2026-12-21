/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#if defined(DMP_DEVICE2_ATMLINK_1) || defined(DMP_DEVICE2_PTMLINK_1)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <errno.h>
#include "mdm_validstrings.h"
#include "prctl.h"
#include "cms_util.h"

#include "cgi_main.h"
#include "cgi_sts.h"
#include "cgi_util.h"
#include "syscall.h"
#include "cms_boardcmds.h"
#include "cms_dal.h"
#include "cms_qdm.h"
#include "cgi_cmd.h"
#include "devctl_xtm.h"

/* this one can be used to display PTM and ATM traffic */
void cgiDisplayStsXtm_dev2(FILE *fs)
{
   CmsRet ret=CMSRET_SUCCESS;
   char dslPortNum[BUFLEN_64] = {0};
   char commaSeparatedList[BUFLEN_256] = {0};
   MdmPathDescriptor pathDesc;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2DslBondingGroupObject *bondingGroupObj=NULL;
   Dev2DslChannelObject *channelObj=NULL;
   Dev2DslLineObject *dslLineObj=NULL;
   Dev2DslLineStatsObject *dslLineStatsObj=NULL;
   char bondingGroupList[BUFLEN_1024+1]={0};
   char channelList[BUFLEN_1024+1]={0};
   char lineList[BUFLEN_1024+1]={0};
   char *pStr=NULL;
   char *bondingGroupPath=NULL;
   char *channelPath=NULL;
   char *linePath=NULL;
   char *pLast=NULL;
   XTM_BOND_INFO bondInfo;
   UBOOL8 trainBonded=TRUE;
   UINT32 interfaceId=0;
   UINT32 portNumber=0;
   UBOOL8 isAtm = FALSE;

   // write html header
   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
   fprintf(fs, "<meta http-equiv='refresh' content='10'>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");

   // write Java Script
   writeStsXtmScript(fs);

   // write body
   fprintf(fs, "</head>\n<body>\n<blockquote>\n<center>\n<form>\n");

   /* in the new xtm driver, errors such as Hec, PTI, invalid VPI/VCI, GFC errors are
    * no longer available for display.  They are not available in 6368.
    * If necessary, SAR registers can be dumped to see these errors.  WEBUI is not
    * displaying these anymore, unless xtm drivers distinguish the different chips and
    * return different stats available on them. 
    */

   /* Check if this is DSL Bonding. */
   memset((UINT8 *)&bondInfo, 0, sizeof(XTM_BOND_INFO));
   ret = devCtl_xtmGetBondingInfo(&bondInfo);
   if (ret == CMSRET_SUCCESS || ret == CMSRET_METHOD_NOT_SUPPORTED)
   {
      if (bondInfo.ulNumGroups == 0)
      {
         /* Not DSL Bonding. Get the interfaceId from bondInfo. */
         trainBonded = FALSE;
         interfaceId = bondInfo.grpInfo[0].portInfo[0].ulInterfaceId;
         cmsLog_debug("interfaceId=%u", interfaceId);
      }
   }
   else
   {
      cmsLog_error("devCtl_xtmGetBondingInfo failed. ret=%d", ret);
      return;
   }

   dalDsl_displayXtmStatsType_dev2(&isAtm);

   if (isAtm)
   {
      Dev2AtmLinkObject *atmLinkObj = NULL;

      // write table 

      fprintf(fs, "<b><strong>ATM Link Statistics</strong></b><br><br>\n");

      fprintf(fs, "<table border='1' cellpadding='3' cellspacing='0'>\n");

      // write table header
      fprintf(fs, "   <tr align='center'>\n");
      fprintf(fs, "      <td class='hd'>Port Number</td>\n");
      fprintf(fs, "      <td class='hd'>In Octets</td>\n");
      fprintf(fs, "      <td class='hd'>Out Octets</td>\n");
      fprintf(fs, "      <td class='hd'>In Packets</td>\n");
      fprintf(fs, "      <td class='hd'>Out Packets</td>\n");
      fprintf(fs, "      <td class='hd'>In OAM Cells</td>\n");
      fprintf(fs, "      <td class='hd'>Out OAM Cells</td>\n");
      fprintf(fs, "      <td class='hd'>In ASM Cells</td>\n");
      fprintf(fs, "      <td class='hd'>Out ASM Cells</td>\n");
      fprintf(fs, "      <td class='hd'>In Packet Errors</td>\n");
      fprintf(fs, "      <td class='hd'>In Cell Errors</td>\n");
      fprintf(fs, "   </tr>\n");

      INIT_INSTANCE_ID_STACK(&iidStack);

      while (cmsObj_getNext(MDMOID_DEV2_ATM_LINK, &iidStack, (void **)&atmLinkObj) == CMSRET_SUCCESS)
      {
         /* atm link could be bonding. We want to display the statistics of
          * each of its lower layer lines.
          */
          
         /* lowerlayers of atm link object could be one of the path lists below:
          * (a) one or two DSL.Channel paths.
          * (b) one DSL Bonding group path.
          */
         channelList[0] = '\0';

         cmsLog_debug("linkLowerLayers=%s", atmLinkObj->lowerLayers);

         if (cmsUtl_strstr(atmLinkObj->lowerLayers, "DSL.Channel"))
         {
            cmsUtl_strncpy(channelList, atmLinkObj->lowerLayers, sizeof(channelList));
         }
         else if (cmsUtl_strstr(atmLinkObj->lowerLayers, "DSL.BondingGroup"))
         {
            cmsUtl_strncpy(bondingGroupList, atmLinkObj->lowerLayers, sizeof(bondingGroupList));

            pStr = bondingGroupList;
            pLast = NULL;
            while ((bondingGroupPath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(bondingGroupPath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               bondingGroupPath, ret);
               }
               else
               {
                  ret = cmsObj_get(MDMOID_DEV2_DSL_BONDING_GROUP, &pathDesc.iidStack,
                                   OGF_NO_VALUE_UPDATE, (void **)&bondingGroupObj);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("cmsObj_get BONDING GROUP object failed for %s, ret=%d",
                                  bondingGroupPath, ret);
                  }
                  else
                  {
                     if (cmsUtl_strcmp(bondingGroupObj->status, MDMVS_UP) == 0 &&
                         !IS_EMPTY_STRING(bondingGroupObj->lowerLayers))
                     {
                        /* lowerlayers of BondingGroup should be "DSL.Channel" */
                        cmsLog_debug("bondingGroupLowerLayers=%s", bondingGroupObj->lowerLayers);
                        if (cmsUtl_strstr(bondingGroupObj->lowerLayers, "DSL.Channel"))
                        {
                           /* add to channelList */
                           if (strlen(channelList))
                              cmsUtl_strcat(channelList, ",");
                           cmsUtl_strcat(channelList, bondingGroupObj->lowerLayers);
                        }
                     }
                     cmsObj_free((void **) &bondingGroupObj);
                  }
               }
            }  /* while */
         }

         if (strlen(channelList))
         {
            /* channelList should contain DSL.Channel paths */
            cmsLog_debug("channelList=%s", channelList);
            pStr = channelList;
            pLast = NULL;
            while ((channelPath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               cmsLog_debug("channelPath=%s", channelPath);
               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(channelPath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               channelPath, ret);
               }
               else
               {
                  if (cmsUtl_strstr(channelPath, "DSL.Channel"))
                  {
                     /* find line path of this channel */
                     ret = cmsObj_get(MDMOID_DEV2_DSL_CHANNEL, &pathDesc.iidStack,
                                      OGF_NO_VALUE_UPDATE, (void **)&channelObj);
                     if (ret != CMSRET_SUCCESS)
                     {
                        cmsLog_error("cmsObj_get CHANNEL object failed for %s, ret=%d",
                                     channelPath, ret);
                     }
                     else
                     {
                        if (cmsUtl_strcmp(channelObj->status, MDMVS_UP) == 0 &&
                            !IS_EMPTY_STRING(channelObj->lowerLayers))
                        {
                           /* add to lineList */
                           if (strlen(lineList))
                              cmsUtl_strcat(lineList, ",");
                           cmsUtl_strcat(lineList, channelObj->lowerLayers);
                        }
                        cmsObj_free((void **) &channelObj);
                     }
                  }
               }
            }  /* while */
         }

         if (strlen(lineList))
         {         
            XTM_INTERFACE_CFG Cfg;
            XTM_INTERFACE_STATS IntfStats;

            /* lineList should contain DSL.Line paths */
            /* get the stats of each line in the line list */
            cmsLog_debug("lineList=%s", lineList);
            pStr = lineList;
            pLast = NULL;
            while ((linePath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               cmsLog_debug("linePath=%s", linePath);
               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(linePath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               linePath, ret);
               }
               else if (cmsUtl_strstr(linePath, "DSL.Line"))
               {
                  ret = cmsObj_get(MDMOID_DEV2_DSL_LINE, &pathDesc.iidStack,
                                   OGF_NO_VALUE_UPDATE, (void **)&dslLineObj);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("cmsObj_get DSL LINE object failed for %s, ret=%d",
                                  linePath, ret);
                  }
                  else
                  {
                     if (cmsUtl_strcmp(dslLineObj->status, MDMVS_UP) == 0)
                     {
                        /* If this is DSL bonding, portNumber is BondingLineNumber. */
                        if (trainBonded)
                           portNumber = dslLineObj->X_BROADCOM_COM_BondingLineNumber;
                        else
                           portNumber = interfaceId;

                        snprintf(dslPortNum, sizeof(dslPortNum), "%d", PORT_TO_PORTID(portNumber));
                        /* skip showing statistics for dsl port that is already shown */
                        if (cmsUtl_isFullPathInCSL(dslPortNum, commaSeparatedList) == TRUE)
                        {
                           goto doneatmportstats;
                        }
                        cmsUtl_addFullPathToCSL(dslPortNum,
                                                commaSeparatedList,
                                                sizeof(commaSeparatedList) - 1);

                        ret = cmsObj_get(MDMOID_DEV2_DSL_LINE_STATS, &pathDesc.iidStack,
                                         0, (void **)&dslLineStatsObj);
                        if (ret != CMSRET_SUCCESS)
                        {
                           cmsLog_error("cmsObj_get DSL LINE STATS object failed for %s, ret=%d",
                                        linePath, ret);
                        }
                        else
                        {
                           memset((UINT8 *) &IntfStats, 0x00, sizeof(IntfStats));

                           /* then some SAR specific statistics */
                           ret = devCtl_xtmGetInterfaceCfg(PORT_TO_PORTID(portNumber), &Cfg);
                           if ((ret == CMSRET_SUCCESS) && (Cfg.ulIfOperStatus != OPRSTS_DOWN))
                           {
                              ret = devCtl_xtmGetInterfaceStatistics(PORT_TO_PORTID(portNumber), &IntfStats, FALSE);
                              if (ret != CMSRET_SUCCESS)
                              {
                                 IntfStats.ulIfInOamRmCells = 0;
                                 IntfStats.ulIfOutOamRmCells = 0;
                                 IntfStats.ulIfInAsmCells = 0;
                                 IntfStats.ulIfOutAsmCells = 0;
                                 IntfStats.ulIfInCellErrors = 0;
                              }
                           }

                           fprintf(fs, "   <tr align='center'>\n");
                           fprintf(fs, "      <td>%u</td>\n", portNumber);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->bytesReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->bytesSent);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->packetsReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->packetsSent);
                           fprintf(fs, "      <td>%u</td>\n", IntfStats.ulIfInOamRmCells);
                           fprintf(fs, "      <td>%u</td>\n", IntfStats.ulIfOutOamRmCells);
                           fprintf(fs, "      <td>%u</td>\n", IntfStats.ulIfInAsmCells);
                           fprintf(fs, "      <td>%u</td>\n", IntfStats.ulIfOutAsmCells);
                           fprintf(fs, "      <td>%u</td>\n", dslLineStatsObj->errorsReceived);
                           fprintf(fs, "      <td>%u</td>\n", IntfStats.ulIfInCellErrors);
                           fprintf(fs, "   </tr>\n");

                           cmsObj_free((void **) &dslLineStatsObj);
                        }
                     }
doneatmportstats:
                     cmsObj_free((void **) &dslLineObj);
                  }
               }
            }  /* while */
         }
         
         cmsObj_free((void **) &atmLinkObj);
      }
   }
#ifdef DMP_DEVICE2_PTMLINK_1
   else 
   {
      Dev2PtmLinkObject *ptmLinkObj;
      Dev2FastLineObject *fastLineObj=NULL;
      Dev2FastLineStatsObject *fastLineStatsObj=NULL;

      // write table 
   
      fprintf(fs, "<b><strong>PTM Link Statistics</strong></b><br><br>\n");

      fprintf(fs, "<table border='1' cellpadding='3' cellspacing='0'>\n");

      // write table header
      fprintf(fs, "   <tr align='center'>\n");
      fprintf(fs, "      <td class='hd'>Port Number</td>\n");
      fprintf(fs, "      <td class='hd'>In Octets</td>\n");
      fprintf(fs, "      <td class='hd'>Out Octets</td>\n");
      fprintf(fs, "      <td class='hd'>In Packets</td>\n");
      fprintf(fs, "      <td class='hd'>Out Packets</td>\n");
      fprintf(fs, "      <td class='hd'>In Packet Errors</td>\n");
      fprintf(fs, "   </tr>\n");

      INIT_INSTANCE_ID_STACK(&iidStack);

      while (cmsObj_getNext(MDMOID_DEV2_PTM_LINK, &iidStack, (void **)&ptmLinkObj) == CMSRET_SUCCESS)
      {
         /* ptm link could be bonding. We want to display the statistics of
          * each of its lower layer lines.
          */
          
         /* lowerlayers of ptm link object could be one of the path lists below:
          * (a) one or two DSL.Channel paths.
          * (b) one DSL.Channel path and/or one FAST.Line path.
          * (c) one DSL Bonding group and/or one GFAST Bonding group
          */
         channelList[0] = '\0';

         cmsLog_debug("linkLowerLayers=%s", ptmLinkObj->lowerLayers);

         if (cmsUtl_strstr(ptmLinkObj->lowerLayers, "DSL.Channel"))
         {
            /* lowerLayers can contain DSL.Channel and FAST.Line paths. */
            cmsUtl_strncpy(channelList, ptmLinkObj->lowerLayers, sizeof(channelList));
         }
         else if (cmsUtl_strstr(ptmLinkObj->lowerLayers, "FAST.Line"))
         {
            /* Since "DSL.Channel" was checked before "FAST.Line",
             * lowerLayers should contain only FAST.Line paths.
             */
            cmsUtl_strncpy(lineList, ptmLinkObj->lowerLayers, sizeof(lineList));
         }
         else if (cmsUtl_strstr(ptmLinkObj->lowerLayers, "DSL.BondingGroup"))
         {
            cmsUtl_strncpy(bondingGroupList, ptmLinkObj->lowerLayers, sizeof(bondingGroupList));

            pStr = bondingGroupList;
            pLast = NULL;
            while ((bondingGroupPath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(bondingGroupPath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               bondingGroupPath, ret);
               }
               else
               {
                  ret = cmsObj_get(MDMOID_DEV2_DSL_BONDING_GROUP, &pathDesc.iidStack,
                                   OGF_NO_VALUE_UPDATE, (void **)&bondingGroupObj);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("cmsObj_get BONDING GROUP object failed for %s, ret=%d",
                                  bondingGroupPath, ret);
                  }
                  else
                  {
                     if (cmsUtl_strcmp(bondingGroupObj->status, MDMVS_UP) == 0 &&
                         !IS_EMPTY_STRING(bondingGroupObj->lowerLayers))
                     {
                        /* lowerlayers of BondingGroup can be either "DSL.Channel"
                         * or "FAST.Line"
                         */
                        cmsLog_debug("bondingGroupLowerLayers=%s", bondingGroupObj->lowerLayers);
                        if (cmsUtl_strstr(bondingGroupObj->lowerLayers, "DSL.Channel"))
                        {
                           /* add to channelList */
                           if (strlen(channelList))
                              cmsUtl_strcat(channelList, ",");
                           cmsUtl_strcat(channelList, bondingGroupObj->lowerLayers);
                        }
                        else if (cmsUtl_strstr(bondingGroupObj->lowerLayers, "FAST.Line"))
                        {
                           /* add to lineList */
                           if (strlen(lineList))
                              cmsUtl_strcat(lineList, ",");
                           cmsUtl_strcat(lineList, bondingGroupObj->lowerLayers);
                        }
                     }
                     cmsObj_free((void **) &bondingGroupObj);
                  }
               }
            }  /* while */
         }

         if (strlen(channelList))
         {
            /* Note that channelList may contain DSL.Channel or FAST.Line paths */
            cmsLog_debug("channelList=%s", channelList);
            pStr = channelList;
            pLast = NULL;
            while ((channelPath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               cmsLog_debug("channelPath=%s", channelPath);
               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(channelPath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               channelPath, ret);
               }
               else
               {
                  if (cmsUtl_strstr(channelPath, "DSL.Channel"))
                  {
                     /* find line path of this channel */
                     ret = cmsObj_get(MDMOID_DEV2_DSL_CHANNEL, &pathDesc.iidStack,
                                      OGF_NO_VALUE_UPDATE, (void **)&channelObj);
                     if (ret != CMSRET_SUCCESS)
                     {
                        cmsLog_error("cmsObj_get CHANNEL object failed for %s, ret=%d",
                                     channelPath, ret);
                     }
                     else
                     {
                        if (cmsUtl_strcmp(channelObj->status, MDMVS_UP) == 0 &&
                            !IS_EMPTY_STRING(channelObj->lowerLayers))
                        {
                           /* add to lineList */
                           if (strlen(lineList))
                              cmsUtl_strcat(lineList, ",");
                           cmsUtl_strcat(lineList, channelObj->lowerLayers);
                        }
                        cmsObj_free((void **) &channelObj);
                     }
                  }
                  else if (cmsUtl_strstr(channelPath, "FAST.Line"))
                  {
                     /* add to lineList */
                     if (strlen(lineList))
                        cmsUtl_strcat(lineList, ",");
                     cmsUtl_strcat(lineList, channelPath);
                  }
               }
            }  /* while */
         }

         if (strlen(lineList))
         {         
            /* Note that lineList may contain DSL.Line or FAST.Line paths */
            /* get the stats of each line in the line list */
            cmsLog_debug("lineList=%s", lineList);
            pStr = lineList;
            pLast = NULL;
            while ((linePath = strtok_r(pStr, ",", &pLast)))
            {
               pStr = NULL;   /* set pStr to NULL to get the next token */

               cmsLog_debug("linePath=%s", linePath);
               INIT_PATH_DESCRIPTOR(&pathDesc);
               ret = cmsMdm_fullPathToPathDescriptor(linePath, &pathDesc);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                               linePath, ret);
               }
               else if (cmsUtl_strstr(linePath, "DSL.Line"))
               {
                  ret = cmsObj_get(MDMOID_DEV2_DSL_LINE, &pathDesc.iidStack,
                                   OGF_NO_VALUE_UPDATE, (void **)&dslLineObj);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("cmsObj_get DSL LINE object failed for %s, ret=%d",
                                  linePath, ret);
                  }
                  else
                  {
                     if (cmsUtl_strcmp(dslLineObj->status, MDMVS_UP) == 0)
                     {
                        /* If this is DSL bonding, portNumber is BondingLineNumber. */
                        if (trainBonded)
                           portNumber = dslLineObj->X_BROADCOM_COM_BondingLineNumber;
                        else
                           portNumber = interfaceId;

                        snprintf(dslPortNum, sizeof(dslPortNum), "%d", PORT_TO_PORTID(portNumber));
                        /* skip showing statistics for dsl port that is already shown */
                        if (cmsUtl_isFullPathInCSL(dslPortNum, commaSeparatedList) == TRUE)
                        {
                           goto doneptmportstats;
                        }
                        cmsUtl_addFullPathToCSL(dslPortNum,
                                                commaSeparatedList,
                                                sizeof(commaSeparatedList) - 1);

                        ret = cmsObj_get(MDMOID_DEV2_DSL_LINE_STATS, &pathDesc.iidStack,
                                         0, (void **)&dslLineStatsObj);
                        if (ret != CMSRET_SUCCESS)
                        {
                           cmsLog_error("cmsObj_get DSL LINE STATS object failed for %s, ret=%d",
                                        linePath, ret);
                        }
                        else
                        {
                           fprintf(fs, "   <tr align='center'>\n");
                           fprintf(fs, "      <td>%u</td>\n", PORT_TO_PORTID(portNumber));
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->bytesReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->bytesSent);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->packetsReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)dslLineStatsObj->packetsSent);
                           fprintf(fs, "      <td>%u</td>\n", dslLineStatsObj->errorsReceived);
                           fprintf(fs, "   </tr>\n");

                           cmsObj_free((void **) &dslLineStatsObj);
                        }
                     }
doneptmportstats:
                     cmsObj_free((void **) &dslLineObj);
                  }
               }
               else if (cmsUtl_strstr(linePath, "FAST.Line"))
               {
                  ret = cmsObj_get(MDMOID_DEV2_FAST_LINE, &pathDesc.iidStack,
                                   OGF_NO_VALUE_UPDATE, (void **)&fastLineObj);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("cmsObj_get FAST LINE object failed for %s, ret=%d",
                                  linePath, ret);
                  }
                  else
                  {
                     if (cmsUtl_strcmp(fastLineObj->status, MDMVS_UP) == 0)
                     {
                        /* If this is DSL bonding, portNumber is BondingLineNumber. */
                        if (trainBonded)
                           portNumber = fastLineObj->X_BROADCOM_COM_BondingLineNumber;
                        else
                           portNumber = interfaceId;

                        snprintf(dslPortNum, sizeof(dslPortNum), "%d", PORT_TO_PORTID(portNumber));
                        /* skip showing statistics for dsl port that is already shown */
                        if (cmsUtl_isFullPathInCSL(dslPortNum, commaSeparatedList) == TRUE)
                        {
                           goto donefastportstats;
                        }
                        cmsUtl_addFullPathToCSL(dslPortNum,
                                                commaSeparatedList,
                                                sizeof(commaSeparatedList) - 1);

                        ret = cmsObj_get(MDMOID_DEV2_FAST_LINE_STATS, &pathDesc.iidStack,
                                         0, (void **)&fastLineStatsObj);
                        if (ret != CMSRET_SUCCESS)
                        {
                           cmsLog_error("cmsObj_get LINE STATS object failed for %s, ret=%d",
                                        linePath, ret);
                        }
                        else
                        {
                           fprintf(fs, "   <tr align='center'>\n");
                           fprintf(fs, "      <td>%u</td>\n", PORT_TO_PORTID(portNumber));
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)fastLineStatsObj->bytesReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)fastLineStatsObj->bytesSent);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)fastLineStatsObj->packetsReceived);
                           fprintf(fs, "      <td>%u</td>\n", (UINT32)fastLineStatsObj->packetsSent);
                           fprintf(fs, "      <td>%u</td>\n", fastLineStatsObj->errorsReceived);
                           fprintf(fs, "   </tr>\n");

                           cmsObj_free((void **) &fastLineStatsObj);
                        }
                     }
donefastportstats:
                     cmsObj_free((void **) &fastLineObj);
                  }
               }
            }  /* while */
         }
         
         cmsObj_free((void **) &ptmLinkObj);
      }
   }
#endif /* #ifdef DMP_DEVICE2_PTMLINK_1 */
   fprintf(fs, "</table>\n");
   fprintf(fs, "<br><br>\n");

   fprintf(fs, "<p align='center'>\n");
   fprintf(fs, "<input type='button' onClick='btnReset()' value='Reset'> \n");
   fprintf(fs, "</form>\n</center>\n</blockquote>\n</body>\n</html>\n");

   fflush(fs);
}

void cgiResetStatsXtm_dev2(void) 
{
   UBOOL8 isAtm = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   dalDsl_displayXtmStatsType_dev2(&isAtm);

   if (isAtm)
   {
      Dev2AtmLinkStatsObject *atmLinkStats = NULL;

      while (cmsObj_getNext(MDMOID_DEV2_ATM_LINK_STATS, &iidStack,(void **)&atmLinkStats) == CMSRET_SUCCESS)
      {
         cmsObj_clearStatistics(MDMOID_DEV2_ATM_LINK_STATS, &iidStack);
         cmsObj_free((void **) &atmLinkStats);
      }
   }
#ifdef DMP_DEVICE2_PTMLINK_1
   else
   {
      Dev2PtmLinkStatsObject *ptmLinkStats = NULL;

      while (cmsObj_getNext(MDMOID_DEV2_PTM_LINK_STATS, &iidStack,(void **)&ptmLinkStats) == CMSRET_SUCCESS)
      {
         cmsObj_clearStatistics(MDMOID_DEV2_PTM_LINK_STATS, &iidStack);
         cmsObj_free((void **) &ptmLinkStats);
      }
   }
#endif /* DMP_DEVICE2_PTMLINK_1 */
}


#endif /* defined(DMP_DEVICE2_ATMLINK_1) || defined(DMP_DEVICE2_PTMLINK_1) */ 

#endif /* DMP_DEVICE2_BASELINE_1 */
