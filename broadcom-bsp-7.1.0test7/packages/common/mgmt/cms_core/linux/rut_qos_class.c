/***********************************************************************
 *
 *  Copyright 2011, Broadcom Corporation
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

#ifdef SUPPORT_QOS

/** This file contains a mix of common QoS function and TR98 specific
 *  Qos functions.
 */


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/stat.h>
#include <ctype.h>
#include <linux/if_ether.h>
#include <net/if.h>
#include <net/route.h>
#include <fcntl.h>
#include <unistd.h>

#include "bcmnet.h"
#include "cms_core.h"
#include "cms_qdm.h"
#include "cms_util.h"
#include "cms_eid.h"
#include "cms_qos.h"
#include "cms_dal.h"
#include "cms_boardcmds.h"
#include "rcl.h"
#include "odl.h"
#include "rut_util.h"
#include "rut_qos.h"
#include "rut_atm.h"
#include "rut_dsl.h"
#include "rut_wan.h"
#include "rut_wanlayer2.h"
#include "rut_xtmlinkcfg.h"
#include "rut_nftables.h"
#include "rut_qos_batch.h"
#include <linux/bcm_skb_defines.h>
#include "rut_ethswitch.h"
#include "vlan_subif.h"
#include "genutil_validate.h"

/*
linux may use skb priority 0~7 to do schedule(refer TC_PRIO_CONTROL) 
here use skb priority 8~15(priority + SKB_PRIO_OFFSET) to do classification.
*/
#define SKB_PRIO_OFFSET  8

/** Local functions **/
static CmsRet rutQos_roLocalClass(const CmsQosClassInfo *clsObj,
                                  QosCommandType cmdType);
static CmsRet rutQos_brLocalClass(const CmsQosClassInfo *clsObj,
                                  QosCommandType cmdType);
static CmsRet rutQos_roIngressClass(const CmsQosClassInfo *clsObj,
                                    QosCommandType cmdType);
static CmsRet rutQos_brIngressClass(const CmsQosClassInfo *clsObj,
                                    QosCommandType cmdType);
static CmsRet rutQos_roEgressMarkCfg(const CmsQosClassInfo *clsObj,
                                  UINT32 priority,
                                  QosCommandType cmdType,
                                  char *tblStr);
static CmsRet rutQos_roEgressMark(const CmsQosClassInfo *clsObj,
                                  UINT32 priority,
                                  QosCommandType cmdType);
static CmsRet rutQos_brEgressMark(const CmsQosClassInfo *clsObj,
                                  UINT32 priority,
                                  UBOOL8 egressWlan,
                                  QosCommandType cmdType);
#if defined(SUPPORT_WANVLANMUX) && defined(SUPPORT_VLANSUBIF)
static CmsRet rutQos_vlanTag(const CmsQosClassInfo *clsObj,
                             const char *l2IfName, QosCommandType cmdType);
#endif

#ifndef SUPPORT_NF_TABLES
static void rutQos_sendDhcp(SINT32 type, char *text);
#endif

CmsRet rutQos_qMgmtClassConfig(QosCommandType cmdType, const void *cObj)
{
   CmsQosClassInfo classInfo;
   CmsQosClassInfo *cInfo = &classInfo;
   char egressQueueIntfNameBuf[CMS_IFNAME_LENGTH]={0};
   UBOOL8 egressQueueEnabled=FALSE;
#ifdef SUPPORT_POLICING
   CmsQosPolicerInfo policerInfo;
#endif
   UINT32 priority = 0;
   UBOOL8 egressWlan = FALSE;
   CmsRet ret;

   /* convert TR98 or TR181 QoS qObj to common classInfo struct */
   qdmQos_convertDmClassObjToCmsClassInfoLocked(cObj, cInfo);

   /* Reject shell-metacharacters in attacker-controllable string criteria */
   if (!IS_EMPTY_STRING(cInfo->sourceIP) && !genutil_validateIpAddress(cInfo->sourceIP))
   {
      cmsLog_error("Invalid sourceIP %s", cInfo->sourceIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->destIP) && !genutil_validateIpAddress(cInfo->destIP))
   {
      cmsLog_error("Invalid destIP %s", cInfo->destIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress) && !genutil_validateMacAddress(cInfo->sourceMACAddress))
   {
      cmsLog_error("Invalid sourceMACAddress %s", cInfo->sourceMACAddress);
      return CMSRET_INVALID_ARGUMENTS;
   }

   cmsLog_debug("%s classification instance:", (cmdType == QOS_COMMAND_CONFIG)? "Config" : "Unconfig");
   cmsLog_debug("name=%s", cInfo->name);
   cmsLog_debug("classificationEnable=%d", cInfo->enable);
   cmsLog_debug("classificationOrder=%d", cInfo->order);
   cmsLog_debug("ethertype=%x", cInfo->etherType);
   cmsLog_debug("classInterface=%s", cInfo->ingressIntfFullPath);
   cmsLog_debug("destIP=%s", cInfo->destIP);
   cmsLog_debug("destMask=%s", cInfo->destMask);
   cmsLog_debug("destIPExclude=%d", cInfo->destIPExclude);
   cmsLog_debug("sourceIP=%s", cInfo->sourceIP);
   cmsLog_debug("sourceMask=%s", cInfo->sourceMask);
   cmsLog_debug("sourceIPExclude=%d", cInfo->sourceIPExclude);
   cmsLog_debug("protocol=%d", cInfo->protocol);
   cmsLog_debug("protocolExclude=%d", cInfo->protocolExclude);
   cmsLog_debug("icmpv6Type=%d", cInfo->icmpv6Type);
   cmsLog_debug("icmpv6Code=%d", cInfo->icmpv6Code);
   cmsLog_debug("icmpv6TypeCodeExclude=%d", cInfo->icmpv6TypeCodeExclude);
   cmsLog_debug("destPort=%d", cInfo->destPort);
   cmsLog_debug("destPortRangeMax=%d", cInfo->destPortRangeMax);
   cmsLog_debug("destPortExclude=%d", cInfo->destPortExclude);
   cmsLog_debug("sourcePort=%d", cInfo->sourcePort);
   cmsLog_debug("sourcePortRangeMax=%d", cInfo->sourcePortRangeMax);
   cmsLog_debug("sourcePortExclude=%d", cInfo->sourcePortExclude);
   cmsLog_debug("destMACAddress=%s", cInfo->destMACAddress);
   cmsLog_debug("destMACMask=%s", cInfo->destMACMask);
   cmsLog_debug("destMACExclude=%d", cInfo->destMACExclude);
   cmsLog_debug("sourceMACAddress=%s", cInfo->sourceMACAddress);
   cmsLog_debug("sourceMACMask=%s", cInfo->sourceMACMask);
   cmsLog_debug("sourceMACExclude=%d", cInfo->sourceMACExclude);
   cmsLog_debug("sourceVendorClassID=%s", cInfo->sourceVendorClassID);
   cmsLog_debug("sourceVendorClassIDExclude=%d", cInfo->sourceVendorClassIDExclude);
   cmsLog_debug("sourceUserClassID=%s", cInfo->sourceUserClassID);
   cmsLog_debug("sourceUserClassIDExclude=%d", cInfo->sourceUserClassIDExclude);
   cmsLog_debug("DSCPCheck=%d", cInfo->DSCPCheck);
   cmsLog_debug("DSCPExclude=%d", cInfo->DSCPExclude);
   cmsLog_debug("ethernetPriorityCheck=%d", cInfo->ethernetPriorityCheck);
   cmsLog_debug("ethernetPriorityExclude=%d", cInfo->ethernetPriorityExclude);
   cmsLog_debug("DSCPMark=%d", cInfo->DSCPMark);
   cmsLog_debug("ethernetPriorityMark=%d", cInfo->ethernetPriorityMark);
   cmsLog_debug("classQueue=%d", cInfo->egressQueueInstance);
   cmsLog_debug("classPolicer=%d", cInfo->policerInstance);

   /* config the classification rule only if it is enabled */
   if (cmdType == QOS_COMMAND_CONFIG && !cInfo->enable)
   {
      cmsLog_debug("classification is not enabled. No action is taken.");
      return CMSRET_SUCCESS;
   }

   if (cInfo->egressQueueInstance > 0)
   {
      if ((ret = qdmQos_getQueueInfoByClassQueueLocked(cInfo->egressQueueInstance,
                                                       &egressQueueEnabled,
                                                       &priority,
                                                       egressQueueIntfNameBuf)) != CMSRET_SUCCESS)
      {
         cmsLog_error("qdmQos_getQueueInfoByClassQueueLocked on %d returns error. ret=%d",
                      cInfo->egressQueueInstance, ret);
         return ret;
      }

      if (cmdType == QOS_COMMAND_CONFIG && !egressQueueEnabled)
      {
         cmsLog_debug("class queue is not enabled. No action is taken.");
         return CMSRET_SUCCESS;
      }
   }

#ifdef BRCM_WLAN
   if (cmsUtl_strncmp(cInfo->egressIntfName, WLAN_IFC_STR, strlen(WLAN_IFC_STR)) == 0)
   {
      egressWlan = TRUE;
   }
#endif

#ifdef SUPPORT_POLICING
   if (cInfo->policerInstance > 0)
   {
      if ((ret = qdmQos_getClassPolicerInfoLocked(cInfo->policerInstance, &policerInfo)) != CMSRET_SUCCESS)
      {
         cmsLog_error("qdmQos_getClassPolicerInfo returns error. ret=%d", ret);
         return ret;
      }

      if (cmdType == QOS_COMMAND_CONFIG && !policerInfo.enable)
      {
         cmsLog_error("class policer is not enabled. No action is taken.");
         return CMSRET_INVALID_ARGUMENTS;
      }
   }
#endif

#ifndef SUPPORT_IPV6
   if (cInfo->etherType == ETH_P_IPV6)
   {
      cmsLog_error("IPv6 is not enabled.");
      return CMSRET_INVALID_ARGUMENTS;
   }
#endif

   rutQos_startBatchMode();

   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_LOCAL) == 0)
   {
      /* LOCAL traffic QoS */
      cmsLog_debug("Local: ingress=%s", cInfo->ingressIntfFullPath);
      if (cmdType == QOS_COMMAND_CONFIG)
      {
         if ((ret = rutQos_roLocalClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roLocalClass returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brLocalClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brLocalClass returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_roEgressMark(cInfo, priority, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
         }
      }
      else
      {
         /* delete classification rules. Do it in reverse order. */
         if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_roEgressMark(cInfo, priority, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brLocalClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brLocalClass returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_roLocalClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roLocalClass returns error. ret=%d", ret);
         }
      }
   }
   else if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_LAN) == 0 ||
            cInfo->ingressIsSpecificLan)
   {
      /* upstream QoS */
      cmsLog_debug("LAN: ingress=%s specificLan=%d",
                   cInfo->ingressIntfFullPath, cInfo->ingressIsSpecificLan);

      if (cmdType == QOS_COMMAND_CONFIG)
      {
         /* config classification rules */
         if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_roEgressMark(cInfo, priority, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roEgressMark returns error. ret=%d", ret);
         }
#if defined(SUPPORT_WANVLANMUX) && defined(SUPPORT_VLANSUBIF)
         else if (strchr(cInfo->egressIntfName, '.') != NULL && qdmVlan_getVlanIdByIntfNameLocked(cInfo->egressIntfName) > 0)
         {
            if ((ret = rutQos_vlanTag(cInfo, egressQueueIntfNameBuf, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_vlanTag returns error. ret=%d", ret);
            }
         }
#endif
      }
      else
      {
         /* delete classification rules. Do it in reverse order. */
#if defined(SUPPORT_WANVLANMUX) && defined(SUPPORT_VLANSUBIF)
         if ((ret = rutQos_vlanTag(cInfo, egressQueueIntfNameBuf, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_vlanTag returns error. ret=%d", ret);
         }
         else
#endif
         if ((ret = rutQos_roEgressMark(cInfo, priority, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_roEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
         }
         else if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
         }
      }
   }	     
   else
   {
      /* downstream QoS */

      if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
      {
         /* classInterface is WAN */
         cmsLog_debug("generic WAN: ingress=%s specificWan=%d",
                       cInfo->ingressIntfFullPath, cInfo->ingressIsSpecificWan);

         if (cmdType == QOS_COMMAND_CONFIG)
         {
            /* config classification rules */
            if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
            }
            else if ((ret = rutQos_roIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_roIngressClass returns error. ret=%d", ret);
            }
            else if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
            }
         }
         else
         {
            /* delete classification rules. Do it in reverse order. */
            if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
            }
            else if ((ret = rutQos_roIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_roIngressClass returns error. ret=%d", ret);
            }
            else if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
            }
         }
      }
      else
      {
         char intfname[CMS_IFNAME_LENGTH]={0};

         /* classInterface is a specific WAN interface */
         cmsLog_debug("specific WAN: ingress=%s specificWan=%d",
                       cInfo->ingressIntfFullPath, cInfo->ingressIsSpecificWan);

         if ((ret = qdmIntf_fullPathToIntfnameLocked(cInfo->ingressIntfFullPath, intfname)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not convert %s to intfName, ret=%d",
                         cInfo->ingressIntfFullPath, ret);
         }
         else if (cmdType == QOS_COMMAND_CONFIG)
         {
            /* config classification rules */
            if (qdmIpIntf_isWanInterfaceBridgedLocked(intfname))
            {
               if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
               }
            }
            else
            {
               if ((ret = rutQos_roIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("rutQos_roIngressClass returns error. ret=%d", ret);
               }
            }
            if (ret == CMSRET_SUCCESS)
            {
               if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
               }
            }
         }
         else
         {
            /* delete classification rules. Do it in reverse order. */
            if ((ret = rutQos_brEgressMark(cInfo, priority, egressWlan, cmdType)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_brEgressMark returns error. ret=%d", ret);
            }
            if (ret == CMSRET_SUCCESS)
            {
               if (qdmIpIntf_isWanInterfaceBridgedLocked(intfname))
               {
                  if ((ret = rutQos_brIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("rutQos_brIngressClass returns error. ret=%d", ret);
                  }
               }
               else
               {
                  if ((ret = rutQos_roIngressClass(cInfo, cmdType)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("rutQos_roIngressClass returns error. ret=%d", ret);
                  }
               }
            }
         }
      }
   }

   rutQos_endBatchMode();

#ifdef SUPPORT_POLICING
   if (cInfo->policerInstance > 0)
   {
      if (ret == CMSRET_SUCCESS)
      {
         if ((ret = rutQos_policer(cmdType,
                                   egressQueueIntfNameBuf,
                                   cInfo,
                                   &policerInfo)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutQos_policer returns error. ret=%d", ret);
         }
      }
   }
#endif

#ifdef SUPPORT_RATE_LIMIT
   if (ret == CMSRET_SUCCESS)
   {
      if ((ret = rutQos_rateLimit(cmdType,
                                  egressQueueIntfNameBuf,
                                  cInfo->key,
                                  cInfo->classRate)) != CMSRET_SUCCESS)
      {
         cmsLog_error("rutQos_rateLimit returns error. ret=%d", ret);
      }
   }
#endif

#ifndef BCM_PON /* Not for PON product*/
   {
      UINT32 excludeClsKey=QOS_CLS_INVALID_INDEX;
      if (cmdType == QOS_COMMAND_UNCONFIG)
      {
         excludeClsKey = cInfo->key;
      }

      rutEsw_updateRealHwSwitchingSetting(excludeClsKey);
   }
#endif

#ifdef SUPPORT_FCCTL
   /* Skip fcctl flush in batch mode; flush is handled per-interface or by callers upon completion */
   if (!rutQos_inBatchMode())
   {
      rut_doSystemAction("rutQos_qMgmtClassConfig", "fcctl flush --silent");
   }
#endif

   return ret;

}  /* End of rutQos_qMgmtClassConfig() */

#ifndef SUPPORT_NF_TABLES

/***************************************************************************
// Function Name: rutQos_brLocalClass
// Description  : set up OUTPUT nat ebtables rules for local traffic classification.
// Parameters   : clsObj - QoS class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brLocalClass(const CmsQosClassInfo *cInfo,
                           QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char ethertype[BUFLEN_16];
   char proto[BUFLEN_24];   
   char icmp6TypeCode[BUFLEN_64];
   char sport[BUFLEN_24], dport[BUFLEN_24];
   char dscpCheck[BUFLEN_24];
   char egressIfc[BUFLEN_40];
   UINT32 clsKey;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowId = 0;
#else
   UINT32 flowId = 0;
#endif
   char *exclude = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0] = '\0';
   ethertype[0] = '\0';
   proto[0] = '\0';
   icmp6TypeCode[0] = '\0';
   sport[0] = '\0'; dport[0] = '\0';
   dscpCheck[0] = '\0';
   egressIfc[0] = '\0';

   clsKey = cInfo->key;

   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      snprintf(egressIfc, sizeof(egressIfc), "-o %s+", cInfo->egressIntfName);
   }

   exclude = cInfo->etherTypeExclude? "!" : "";
   switch (cInfo->etherType)
   {
      case ETH_P_IP:
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, ETH_P_IP);

         /* DSCP check */
         if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->DSCPExclude? "!" : "";
            snprintf(dscpCheck, sizeof(dscpCheck), "--ip-dscp-extend %s 0x%x", exclude, cInfo->DSCPCheck << 2);
         }

         /* protocol */
         exclude = cInfo->protocolExclude? "!" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMP:
            case IPPROTO_IGMP:
               snprintf(proto, sizeof(proto), "--ip-proto %s %d", exclude, cInfo->protocol);
               break;
         }

         /* source port */
         if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->sourcePortExclude? "!" : "";
            if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(sport, sizeof(sport), "--ip-sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
            }
            else
            {
               snprintf(sport, sizeof(sport), "--ip-sport %s %d", exclude, cInfo->sourcePort);
            }
         }

         /* destination port */
         if (cInfo->destPort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->destPortExclude? "!" : "";
            if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(dport, sizeof(dport), "--ip-dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
            }
            else
            {
               snprintf(dport, sizeof(dport), "--ip-dport %s %d", exclude, cInfo->destPort);
            }
         }
         break;

      case ETH_P_IPV6:
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, ETH_P_IPV6);

         /* DSCP check */
         if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->DSCPExclude? "!" : "";
            snprintf(dscpCheck, sizeof(dscpCheck), "--ip6-tclass %s 0x%x", exclude, cInfo->DSCPCheck << 2);
         }

         /* protocol */
         exclude = cInfo->protocolExclude? "!" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMPV6:
               snprintf(proto, sizeof(proto), "--ip6-proto %s %d", exclude, cInfo->protocol);
               break;
         }

         /* ICMPv6 type and code */
         if(cInfo->protocol == IPPROTO_ICMPV6 && !cInfo->protocolExclude)
         {
            if(cInfo->icmpv6Type != QOS_CRITERION_UNUSED)
            {
               exclude = cInfo->icmpv6TypeCodeExclude? "!" : "";
               if(cInfo->icmpv6Code != QOS_CRITERION_UNUSED)
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "--ip6-icmp-type %s %d/%d", exclude, cInfo->icmpv6Type, cInfo->icmpv6Code);
               }
               else
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "--ip6-icmp-type %s %d", exclude, cInfo->icmpv6Type);
               }
            }
         }               

         /* source port */
         if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->sourcePortExclude? "!" : "";
            if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(sport, sizeof(sport), "--ip6-sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
            }
            else
            {
               snprintf(sport, sizeof(sport), "--ip6-sport %s %d", exclude, cInfo->sourcePort);
            }
         }

         /* destination port */
         if (cInfo->destPort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->destPortExclude? "!" : "";
            if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(dport, sizeof(dport), "--ip6-dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
            }
            else
            {
               snprintf(dport, sizeof(dport), "--ip6-dport %s %d", exclude, cInfo->destPort);
            }
         }
         break;
   }

   /* flowId mark */
   flowId = SKBMARK_SET_FLOW_ID(flowId, clsKey);

   /* set up ebtable rules
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set matching rule in ebtables OUTPUT chain to mark flowId */
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A OUTPUT %s %s %s %s %s %s %s -j BCMMARK --bcmmark-or 0x%" PRIx64,
              egressIfc, ethertype, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A OUTPUT %s %s %s %s %s %s %s -j mark --mark-or 0x%x",
              egressIfc, ethertype, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#endif
   }
   else
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -D OUTPUT %s %s %s %s %s %s %s -j BCMMARK --bcmmark-or 0x%" PRIx64 " 2>/dev/null",
              egressIfc, ethertype, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -D OUTPUT %s %s %s %s %s %s %s -j mark --mark-or 0x%x 2>/dev/null",
              egressIfc, ethertype, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#endif
   }
   rut_doSystemAction("rutQos_brLocalClass", cmd);

   return ret;

}  /* End of rutQos_brLocalClass() */

/***************************************************************************
// Function Name: rutQos_roLocalClass
// Description  : set up OUTPUT mangle iptables rules for local traffic classification.
// Parameters   : clsObj - QoS class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_roLocalClass(const CmsQosClassInfo *cInfo,
                           QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char tblStr[BUFLEN_16];
   char proto[BUFLEN_24];   
   char icmp6TypeCode[BUFLEN_64];
   char sport[BUFLEN_24], dport[BUFLEN_24];
   char dscpCheck[BUFLEN_24];
   char egressIfc[BUFLEN_40];
   UINT32 clsKey;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowId = 0;
#else
   UINT32 flowId = 0;
#endif
   char *exclude = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0] = '\0';
   proto[0] = '\0';
   icmp6TypeCode[0] = '\0';
   sport[0] = '\0'; dport[0] = '\0';
   dscpCheck[0] = '\0';
   egressIfc[0] = '\0';

   if (cInfo->etherType == ETH_P_IPV6)
   {
      cmsUtl_strlcpy(tblStr, "ip6tables", sizeof(tblStr));
   }
   else
   {
      cmsUtl_strlcpy(tblStr, "iptables", sizeof(tblStr));
   }

   clsKey = cInfo->key;

   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      snprintf(egressIfc, sizeof(egressIfc), "-o %s+", cInfo->egressIntfName);
   }
   
   /* DSCP check */
   if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->DSCPExclude? "!" : "";
      snprintf(dscpCheck, sizeof(dscpCheck), "-m dscp --dscp %s 0x%x", exclude, cInfo->DSCPCheck);
   }

   /* protocol */
   exclude = cInfo->protocolExclude? "!" : "";
   switch (cInfo->protocol)
   {
      case IPPROTO_TCP:
      case IPPROTO_UDP:
      case IPPROTO_ICMP:
      case IPPROTO_ICMPV6:
      case IPPROTO_IGMP:
         snprintf(proto, sizeof(proto), "-p %s %d", exclude, cInfo->protocol);
         break;
   }

   /* ICMPv6 type and code */
   if(cInfo->protocol == IPPROTO_ICMPV6 && !cInfo->protocolExclude)
   {
      if(cInfo->icmpv6Type != QOS_CRITERION_UNUSED)
      {
         exclude = cInfo->icmpv6TypeCodeExclude? "!" : "";
         if(cInfo->icmpv6Code != QOS_CRITERION_UNUSED)
         {
            snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "%s --icmpv6-type %d/%d", exclude, cInfo->icmpv6Type, cInfo->icmpv6Code);
         }
         else
         {
            snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "%s --icmpv6-type %d", exclude, cInfo->icmpv6Type);
         }
      }
   }

   /* source port */
   if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->sourcePortExclude? "!" : "";
      if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(sport, sizeof(sport), "--sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
      }
      else
      {
         snprintf(sport, sizeof(sport), "--sport %s %d", exclude, cInfo->sourcePort);
      }
   }

   /* destination port */
   if (cInfo->destPort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->destPortExclude? "!" : "";
      if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(dport, sizeof(dport), "--dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
      }
      else
      {
         snprintf(dport, sizeof(dport), "--dport %s %d", exclude, cInfo->destPort);
      }
   }

   /* flowId mark */
   flowId = SKBMARK_SET_FLOW_ID(flowId, clsKey);

   /* set up iptable rules
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set matching rule in iptables OUTPUT chain to mark flowId */
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A OUTPUT %s %s %s %s %s %s -j BCMMARK --or-mark 0x%" PRIx64,
              tblStr, egressIfc, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A OUTPUT %s %s %s %s %s %s -j MARK --or-mark 0x%x",
              tblStr, egressIfc, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#endif
   }
   else
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D OUTPUT %s %s %s %s %s %s -j BCMMARK --or-mark 0x%" PRIx64 " 2>/dev/null",
              tblStr, egressIfc, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D OUTPUT %s %s %s %s %s %s -j MARK --or-mark 0x%x 2>/dev/null",
              tblStr, egressIfc, proto, icmp6TypeCode, sport, dport, dscpCheck, flowId);
#endif
   }
#ifdef SUPPORT_NF_MANGLE
   rut_doSystemAction("rutQos_roLocalClass", cmd);
#endif // SUPPORT_NF_MANGLE

   return ret;

}  /* End of rutQos_roLocalClass() */

/***************************************************************************
// Function Name: rutQos_roIngressClass
// Description  : set up PREROUTING mangle iptables rules for traffic classification.
// Parameters   : clsObj - QoS class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_roIngressClass(const CmsQosClassInfo *cInfo,
                             QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char tblStr[BUFLEN_16];
   char ifcStr[BUFLEN_80];
   char proto[BUFLEN_24];   
   char icmp6TypeCode[BUFLEN_64];
   char smac[BUFLEN_48];
   char src[BUFLEN_80], dst[BUFLEN_64];
   char sport[BUFLEN_24], dport[BUFLEN_24];
   char dscpCheck[BUFLEN_24];
   char ifName[CMS_IFNAME_LENGTH]={0};
   UINT32 clsKey;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowId = 0;
#else
   UINT32 flowId = 0;
#endif
   char *exclude = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0] = '\0';
   ifcStr[0] = '\0';
   proto[0] = '\0';
   icmp6TypeCode[0] = '\0';
   smac[0] = '\0';
   src[0] = '\0'; dst[0] = '\0'; sport[0] = '\0'; dport[0] = '\0';
   dscpCheck[0] = '\0';

   /* Reject shell-metacharacters in attacker-controllable string criteria */
   if (!IS_EMPTY_STRING(cInfo->sourceIP) && !genutil_validateIpAddress(cInfo->sourceIP))
   {
      cmsLog_error("Invalid sourceIP %s", cInfo->sourceIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->destIP) && !genutil_validateIpAddress(cInfo->destIP))
   {
      cmsLog_error("Invalid destIP %s", cInfo->destIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress) && !genutil_validateMacAddress(cInfo->sourceMACAddress))
   {
      cmsLog_error("Invalid sourceMACAddress %s", cInfo->sourceMACAddress);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (cInfo->etherType == ETH_P_IPV6)
   {
      cmsUtl_strlcpy(tblStr, "ip6tables", sizeof(tblStr));
   }
   else
   {
      cmsUtl_strlcpy(tblStr, "iptables", sizeof(tblStr));
   }

   clsKey = cInfo->key;

   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(ifcStr, sizeof(ifcStr), "-m bcmmark --bcmmark 0x%" PRIx64 "/0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#else
      snprintf(ifcStr, sizeof(ifcStr), "-m mark --mark 0x%x/0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#endif
   }
   else if (!IS_EMPTY_STRING(cInfo->ingressIntfFullPath))
   {
      if ((ret = qdmIntf_fullPathToIntfnameLocked(cInfo->ingressIntfFullPath, ifName)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not convert %s to ifName, ret=%d", cInfo->ingressIntfFullPath, ret);
         return ret;
      }
      snprintf(ifcStr, sizeof(ifcStr), "-i %s", ifName);
   }

   /* Source MAC address */
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress))
   {
      exclude = cInfo->sourceMACExclude? "!" : "";
      snprintf(smac, sizeof(smac), "-m mac --mac-source %s %s", exclude, cInfo->sourceMACAddress);
   }

   /* source address/mask */
   if (!IS_EMPTY_STRING(cInfo->sourceIP))
   {
      exclude = cInfo->sourceIPExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->sourceMask))
      {
         snprintf(src, sizeof(src), "-s %s %s/%d", exclude, cInfo->sourceIP,
                 cmsNet_getLeftMostOneBitsInMask(cInfo->sourceMask));
      }
      else
      {
         snprintf(src, sizeof(src), "-s %s %s", exclude, cInfo->sourceIP);
      }
   }

   /* destination address/mask */
   if (!IS_EMPTY_STRING(cInfo->destIP))
   {
      exclude = cInfo->destIPExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->destMask))
      {
         snprintf(dst, sizeof(dst), "-d %s %s/%d", exclude, cInfo->destIP,
                 cmsNet_getLeftMostOneBitsInMask(cInfo->destMask));
      }
      else
      {
         snprintf(dst, sizeof(dst), "-d %s %s", exclude, cInfo->destIP);
      }
   }

   /* DSCP check */
   if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->DSCPExclude? "!" : "";
      snprintf(dscpCheck, sizeof(dscpCheck), "-m dscp --dscp %s 0x%x", exclude, cInfo->DSCPCheck);
   }

   /* protocol */
   exclude = cInfo->protocolExclude? "!" : "";
   switch (cInfo->protocol)
   {
      case IPPROTO_TCP:
      case IPPROTO_UDP:
      case IPPROTO_ICMP:
      case IPPROTO_ICMPV6:
      case IPPROTO_IGMP:
         snprintf(proto, sizeof(proto), "-p %s %d", exclude, cInfo->protocol);
         break;
   }

   /* ICMPv6 type and code */
   if(cInfo->protocol == IPPROTO_ICMPV6 && !cInfo->protocolExclude)
   {
      if(cInfo->icmpv6Type != QOS_CRITERION_UNUSED)
      {
         exclude = cInfo->icmpv6TypeCodeExclude? "!" : "";
         if(cInfo->icmpv6Code != QOS_CRITERION_UNUSED)
         {
            snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "%s --icmpv6-type %d/%d", exclude, cInfo->icmpv6Type, cInfo->icmpv6Code);
         }
         else
         {
            snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "%s --icmpv6-type %d", exclude, cInfo->icmpv6Type);
         }
      }
   }

   /* source port */
   if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->sourcePortExclude? "!" : "";
      if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(sport, sizeof(sport), "--sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
      }
      else
      {
         snprintf(sport, sizeof(sport), "--sport %s %d", exclude, cInfo->sourcePort);
      }
   }

   /* destination port */
   if (cInfo->destPort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->destPortExclude? "!" : "";
      if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(dport, sizeof(dport), "--dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
      }
      else
      {
         snprintf(dport, sizeof(dport), "--dport %s %d", exclude, cInfo->destPort);
      }
   }

   /*
    * Now construct strings for marking.
    */
   /* flowId mark */
   flowId = SKBMARK_SET_FLOW_ID(flowId, clsKey);

   /* set up iptable rules
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set matching rule in iptables PREROUTING chain to mark flowId */
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A PREROUTING %s %s %s %s %s %s %s %s %s -j BCMMARK --or-mark 0x%" PRIx64,
              tblStr, proto, icmp6TypeCode, ifcStr, smac, src, dst, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A PREROUTING %s %s %s %s %s %s %s %s %s -j MARK --or-mark 0x%x",
              tblStr, proto, icmp6TypeCode, ifcStr, smac, src, dst, sport, dport, dscpCheck, flowId);
#endif
   }
   else
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D PREROUTING %s %s %s %s %s %s %s %s %s -j BCMMARK --or-mark 0x%" PRIx64 " 2>/dev/null",
              tblStr, proto, icmp6TypeCode, ifcStr, smac, src, dst, sport, dport, dscpCheck, flowId);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D PREROUTING %s %s %s %s %s %s %s %s %s -j MARK --or-mark 0x%x 2>/dev/null",
              tblStr, proto, icmp6TypeCode, ifcStr, smac, src, dst, sport, dport, dscpCheck, flowId);
#endif
   }
#ifdef SUPPORT_NF_MANGLE
   rut_doSystemAction("rutQos_roIngressClass", cmd);
#endif // SUPPORT_NF_MANGLE

   return ret;

}  /* End of rutQos_roIngressClass() */

/***************************************************************************
// Function Name: rutQos_brIngressClass
// Description  : set up BROUTING broute ebtables rules for traffic classification.
// Parameters   : clsObj - QoS class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brIngressClass(const CmsQosClassInfo *cInfo,
                             QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char ethertype[BUFLEN_16];
   char proto[BUFLEN_24];   
   char icmp6TypeCode[BUFLEN_64];
   char src[BUFLEN_80], dst[BUFLEN_64];
   char smac[BUFLEN_48], dmac[BUFLEN_48];
   char sport[BUFLEN_24], dport[BUFLEN_24];
   char ifcStr[BUFLEN_40], vlan8021p[BUFLEN_40];
   char dscpCheck[BUFLEN_24];
   char ifName[CMS_IFNAME_LENGTH]={0};
   UINT32 clsKey;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowId = 0;
#else
   UINT32 flowId = 0;
#endif
   char *exclude = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0] = '\0';
   ethertype[0] = '\0'; proto[0] = '\0';
   icmp6TypeCode[0] = '\0';
   src[0] = '\0'; dst[0] = '\0'; sport[0] = '\0'; dport[0] = '\0';
   smac[0] = '\0'; dmac[0] = '\0';
   ifcStr[0] = '\0'; vlan8021p[0] = '\0';
   dscpCheck[0] = '\0';

   clsKey = cInfo->key;

   /*
    * Construct the criterion strings.
    */
   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_LAN) == 0)
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(ifcStr, sizeof(ifcStr), "--bcmmark ! 0x%" PRIx64 "/0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#else
      snprintf(ifcStr, sizeof(ifcStr), "--mark ! 0x%x/0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#endif
   }
   else if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(ifcStr, sizeof(ifcStr), "--bcmmark 0x%" PRIx64 "/0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#else
      snprintf(ifcStr, sizeof(ifcStr), "--mark 0x%x/0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#endif
   }
   else if (!IS_EMPTY_STRING(cInfo->ingressIntfFullPath))
   {
      if ((ret = qdmIntf_fullPathToIntfnameLocked(cInfo->ingressIntfFullPath, ifName)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not convert %s to ifName, ret=%d", cInfo->ingressIntfFullPath, ret);
         return ret;
      }
      if (strstr(ifName, ETH_IFC_STR) != NULL && strstr(ifName, ".") == NULL)
      {
         snprintf(ifcStr, sizeof(ifcStr), "-i %s+", ifName);
      }
      else
      {
         snprintf(ifcStr, sizeof(ifcStr), "-i %s", ifName);
      }
   }

   /* Source MAC address and mask */
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress))
   {
      exclude = cInfo->sourceMACExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->sourceMACMask))
      {
         snprintf(smac, sizeof(smac), "--src %s %s/%s", exclude, cInfo->sourceMACAddress, cInfo->sourceMACMask);
      }
      else
      {
         snprintf(smac, sizeof(smac), "--src %s %s", exclude, cInfo->sourceMACAddress);
      }
   }

   /* Destination MAC address and mask */
   if (!IS_EMPTY_STRING(cInfo->destMACAddress))
   {
      exclude = cInfo->destMACExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->destMACMask))
      {
         snprintf(dmac, sizeof(dmac), "--dst %s %s/%s", exclude, cInfo->destMACAddress, cInfo->destMACMask);
      }
      else
      {
         snprintf(dmac, sizeof(dmac), "--dst %s %s", exclude, cInfo->destMACAddress);
      }
   }

   exclude = cInfo->etherTypeExclude? "!" : "";
   switch (cInfo->etherType)
   {
      case ETH_P_IP:
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, ETH_P_IP);

         /* source address/mask */
         if (!IS_EMPTY_STRING(cInfo->sourceIP))
         {
            exclude = cInfo->sourceIPExclude? "!" : "";
            if (!IS_EMPTY_STRING(cInfo->sourceMask))
            {
               snprintf(src, sizeof(src), "--ip-src %s %s/%d", exclude, cInfo->sourceIP,
                       cmsNet_getLeftMostOneBitsInMask(cInfo->sourceMask));
            }
            else
            {
               snprintf(src, sizeof(src), "--ip-src %s %s", exclude, cInfo->sourceIP);
            }
         }
         else if (!IS_EMPTY_STRING(cInfo->sourceVendorClassID))
         {
            if (!genutil_validateShellSafe(cInfo->sourceVendorClassID))
            {
               cmsLog_error("Invalid characters in sourceVendorClassID");
               return CMSRET_INVALID_ARGUMENTS;
            }
            snprintf(src, sizeof(src), "--ip-src [%s]", cInfo->sourceVendorClassID);
         }
         else if (!IS_EMPTY_STRING(cInfo->sourceUserClassID))
         {
            if (!genutil_validateShellSafe(cInfo->sourceUserClassID))
            {
               cmsLog_error("Invalid characters in sourceUserClassID");
               return CMSRET_INVALID_ARGUMENTS;
            }
            snprintf(src, sizeof(src), "--ip-src [%s]", cInfo->sourceUserClassID);
         }

         /* destination address/mask */
         if (!IS_EMPTY_STRING(cInfo->destIP))
         {
            exclude = cInfo->destIPExclude? "!" : "";
            if (!IS_EMPTY_STRING(cInfo->destMask))
            {
               snprintf(dst, sizeof(dst), "--ip-dst %s %s/%d", exclude, cInfo->destIP,
                       cmsNet_getLeftMostOneBitsInMask(cInfo->destMask));
            }
            else
            {
               snprintf(dst, sizeof(dst), "--ip-dst %s %s", exclude, cInfo->destIP);
            }
         }

         /* DSCP check */
         if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->DSCPExclude? "!" : "";
            snprintf(dscpCheck, sizeof(dscpCheck), "--ip-dscp-extend %s 0x%x", exclude, cInfo->DSCPCheck << 2);
         }

         /* protocol */
         exclude = cInfo->protocolExclude? "!" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMP:
            case IPPROTO_IGMP:
               snprintf(proto, sizeof(proto), "--ip-proto %s %d", exclude, cInfo->protocol);
               break;
         }

         /* source port */
         if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->sourcePortExclude? "!" : "";
            if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(sport, sizeof(sport), "--ip-sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
            }
            else
            {
               snprintf(sport, sizeof(sport), "--ip-sport %s %d", exclude, cInfo->sourcePort);
            }
         }

         /* destination port */
         if (cInfo->destPort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->destPortExclude? "!" : "";
            if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(dport, sizeof(dport), "--ip-dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
            }
            else
            {
               snprintf(dport, sizeof(dport), "--ip-dport %s %d", exclude, cInfo->destPort);
            }
         }
         break;

      case ETH_P_IPV6:
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, ETH_P_IPV6);

         /* source address/mask */
         if (!IS_EMPTY_STRING(cInfo->sourceIP))
         {
            exclude = cInfo->sourceIPExclude? "!" : "";
            if (!IS_EMPTY_STRING(cInfo->sourceMask))
            {
               snprintf(src, sizeof(src), "--ip6-src %s %s/%d", exclude, cInfo->sourceIP,
                       cmsNet_getLeftMostOneBitsInMask(cInfo->sourceMask));
            }
            else
            {
               snprintf(src, sizeof(src), "--ip6-src %s %s", exclude, cInfo->sourceIP);
            }
         }

         /* destination address/mask */
         if (!IS_EMPTY_STRING(cInfo->destIP))
         {
            exclude = cInfo->destIPExclude? "!" : "";
            if (!IS_EMPTY_STRING(cInfo->destMask))
            {
               snprintf(dst, sizeof(dst), "--ip6-dst %s %s/%d", exclude, cInfo->destIP,
                       cmsNet_getLeftMostOneBitsInMask(cInfo->destMask));
            }
            else
            {
               snprintf(dst, sizeof(dst), "--ip6-dst %s %s", exclude, cInfo->destIP);
            }
         }

         /* DSCP check */
         if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->DSCPExclude? "!" : "";
            snprintf(dscpCheck, sizeof(dscpCheck), "--ip6-tclass %s 0x%x", exclude, cInfo->DSCPCheck << 2);
         }

         /* protocol */
         exclude = cInfo->protocolExclude? "!" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMPV6:
               snprintf(proto, sizeof(proto), "--ip6-proto %s %d", exclude, cInfo->protocol);
               break;
         }

         /* ICMPv6 type and code */
         if(cInfo->protocol == IPPROTO_ICMPV6 && !cInfo->protocolExclude)
         {
            if(cInfo->icmpv6Type != QOS_CRITERION_UNUSED)
            {
               exclude = cInfo->icmpv6TypeCodeExclude? "!" : "";
               if(cInfo->icmpv6Code != QOS_CRITERION_UNUSED)
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "--ip6-icmp-type %s %d/%d", exclude, cInfo->icmpv6Type, cInfo->icmpv6Code);
               }
               else
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "--ip6-icmp-type %s %d", exclude, cInfo->icmpv6Type);
               }
            }
         } 
         
         /* source port */
         if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->sourcePortExclude? "!" : "";
            if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(sport, sizeof(sport), "--ip6-sport %s %d:%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
            }
            else
            {
               snprintf(sport, sizeof(sport), "--ip6-sport %s %d", exclude, cInfo->sourcePort);
            }
         }

         /* destination port */
         if (cInfo->destPort != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->destPortExclude? "!" : "";
            if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
            {
               snprintf(dport, sizeof(dport), "--ip6-dport %s %d:%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
            }
            else
            {
               snprintf(dport, sizeof(dport), "--ip6-dport %s %d", exclude, cInfo->destPort);
            }
         }
         break;

      case ETH_P_8021Q:
#ifdef SUPPORT_LANVLAN 
         /* ethernet skbvlan check */
         if (cInfo->ethernetPriorityCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->ethernetPriorityExclude? "!" : "";
            snprintf(vlan8021p, sizeof(vlan8021p), "--skbvlan-prio %s %d", exclude, cInfo->ethernetPriorityCheck);
         } 
#else
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, ETH_P_8021Q);

         /* ethernet priority (8012p) check */
         if (cInfo->ethernetPriorityCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->ethernetPriorityExclude? "!" : "";
            snprintf(vlan8021p, sizeof(vlan8021p), "--vlan-prio %s %d", exclude, cInfo->ethernetPriorityCheck);
         } 
#endif
         break;

      case ETH_P_ARP:
      case ETH_P_PPP_DISC:
      case ETH_P_PPP_SES:
      case 0x8865:
      case 0x8866:
         snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, cInfo->etherType);
         break;
   }

   /* flowId mark */
   flowId = SKBMARK_SET_FLOW_ID(flowId, clsKey);

   /* Set up ebtables rules.
    */
#if defined(SKB_BCMMARK_SUPPORT)
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set the matching rule in ebtables BROUTING chain */
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t broute -A BROUTING %s %s %s %s %s %s %s %s %s %s %s %s -j BCMMARK --bcmmark-or 0x%" PRIx64,
              ethertype, proto, icmp6TypeCode, src, sport, dst, dport, smac, dmac, vlan8021p, ifcStr, dscpCheck, flowId);
   }
   else
   {
      snprintf(cmd, sizeof(cmd),"ebtables --concurrent -t broute -D BROUTING %s %s %s %s %s %s %s %s %s %s %s %s -j BCMMARK --bcmmark-or 0x%" PRIx64 " 2>/dev/null",
              ethertype, proto, icmp6TypeCode, src, sport, dst, dport, smac, dmac, vlan8021p, ifcStr, dscpCheck, flowId);
   }
#else
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set the matching rule in ebtables BROUTING chain */
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t broute -A BROUTING %s %s %s %s %s %s %s %s %s %s %s %s -j mark --mark-or 0x%x",
              ethertype, proto, icmp6TypeCode, src, sport, dst, dport, smac, dmac, vlan8021p, ifcStr, dscpCheck, flowId);
   }
   else
   {
      snprintf(cmd, sizeof(cmd),"ebtables --concurrent -t broute -D BROUTING %s %s %s %s %s %s %s %s %s %s %s %s -j mark --mark-or 0x%x 2>/dev/null",
              ethertype, proto, icmp6TypeCode, src, sport, dst, dport, smac, dmac, vlan8021p, ifcStr, dscpCheck, flowId);
   }
#endif
   if (!IS_EMPTY_STRING(cInfo->sourceVendorClassID))
   {
      rutQos_sendDhcp(CMS_MSG_QOS_DHCP_OPT60_COMMAND, cmd);
   }
   else if (!IS_EMPTY_STRING(cInfo->sourceUserClassID))
   {
      rutQos_sendDhcp(CMS_MSG_QOS_DHCP_OPT77_COMMAND, cmd);
   }
   else
   {
      rut_doSystemAction("rutQos_brIngressClass", cmd);
   }
   
   return ret;

}  /* End of rutQos_brIngressClass() */

/***************************************************************************
// Function Name: rutQos_brEgressMark
// Description  : set up POSTROUTING nat ebtables rules for traffic class marking.
// Parameters   : clsObj - QoS class information.
//                priority - egress queue priority information.
//                egressWlan - egress Wlan interface flag.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brEgressMark(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           UBOOL8 egressWlan __attribute__((unused)),
                           QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char egressIfc[BUFLEN_40];
   char set_tos_dscp[BUFLEN_64];
   char set_vtag[BUFLEN_64];
   UINT32 clsKey;
   UINT32 queueMark = 0;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowIdMarkInvMask = ~SKBMARK_FLOW_ID_M;
   UINT64 flowIdMark = 0;
   UINT32 queueMarkInvMask = ~SKBMARK_Q_M;
#else
   UINT32 flowIdQueueMarkInvMask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);
   UINT32 flowIdMark = 0;
#endif
   SINT32 vlanIdMark = 0;
   SINT32 vlan8021pMark = 0;
   UBOOL8 skiplogNeeded = FALSE;
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0]       = '\0';
   egressIfc[0] = '\0';
   set_tos_dscp[0]  = '\0';
   set_vtag[0]  = '\0';

   clsKey = cInfo->key;

   /* flowId mark */
   flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, clsKey);

   /* priority queue mark */
   queueMark = SKBMARK_SET_Q(queueMark, priority);
#if !defined(SKB_BCMMARK_SUPPORT)
   queueMark = SKBMARK_SET_FLOW_ID(queueMark, clsKey); 
#endif

   /* dscp mark */
   if (cInfo->DSCPMark != QOS_RESULT_NO_CHANGE)
   {
      if (cInfo->DSCPMark == QOS_RESULT_AUTO_MARK)
      {
         /* set_tos_dscp is used by ebtables command */
         snprintf(set_tos_dscp, sizeof(set_tos_dscp), "-j ftos --8021q-ftos");
      }
      else
      {
         /* set_tos_dscp is used by ebtables command */
         snprintf(set_tos_dscp, sizeof(set_tos_dscp), "-j dscp --set-dscp 0x%x --dscp-target CONTINUE", cInfo->DSCPMark);
      }
   }

   /* see if egress is vlanmux interface */
   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      const char *p = strchr(cInfo->egressIntfName, '.');

      /* if egress is not vlanmux interface and not ipoa and not pppoa,
       * and either vid or pbits is specified, set up ebtables rule to
       * do vlan remarking.
       * Since all EoA type wan interfaces are now in vlanmux mode, this
       * code is only applicable to LAN or WLAN egress.
       */
      if (p == NULL &&
          strstr(cInfo->egressIntfName, IPOA_IFC_STR)  == NULL &&
          strstr(cInfo->egressIntfName, PPPOA_IFC_STR) == NULL &&
          (cInfo->vlanIdTag != QOS_RESULT_NO_CHANGE ||
           cInfo->ethernetPriorityMark     != QOS_RESULT_NO_CHANGE))
      {
         /* VLAN ID and Ethernet priority mark */
         /* Valid vlan id ranges from 0 to 4094. 
          * When setting vlanIdMark, we shift the id range to (1, 4095)
          * and use the value 0 to indicate no change.
          */
         if (cInfo->vlanIdTag != QOS_RESULT_NO_CHANGE)
         {
            vlanIdMark = (cInfo->vlanIdTag & 0xfff) + 1;
         }
         else
         {
            vlanIdMark = 0;   /* no change */
         }
         /* Valid 8021p priority value ranges from 0 to 7.
          * When setting vlan8021pMark, we shift the priority value range to (1, 8)
          * and use the value 0 to indicate no change.
          */
         if (cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
         {                                                                                 
            vlan8021pMark = (cInfo->ethernetPriorityMark & 0x7) + 1;
         }
         else
         {
            vlan8021pMark = 0;   /* no change */
         }
         snprintf(set_vtag, sizeof(set_vtag), "-j vtag --vtag-set 0x%x%x", vlanIdMark, vlan8021pMark);
   
         /* change the mark target to be non-terminating */
         strcat(set_vtag, " --vtag-target CONTINUE");
      }
   }

   /* Set up ebtables and iptables rules.
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set the marking rules in ebtables POSTROUTING chain for bridged egress interface
       */
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -N rule%d", clsKey);
      rut_doSystemAction("rutQos_brEgressMark", cmd);

#if defined(SUPPORT_RATE_LIMIT)
      if (cInfo->classRate != QOS_RESULT_NO_CHANGE)
      {
         skiplogNeeded = TRUE;
      }
#endif
#if defined(SUPPORT_POLICING) && defined(TC_POLICING)
      if (cInfo->policerInstance > 0)
      {
         skiplogNeeded = TRUE;
      }
#endif
      if(skiplogNeeded)
      {
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -o %s+ -j SKIPLOG", clsKey, cInfo->egressIntfName);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
      }

#ifdef BRCM_WLAN
      if (egressWlan)
      {
         /* egress interface is wlan */
         char priorityStr[BUFLEN_128]; 
         char ethertype[BUFLEN_16];
         char *exclude = NULL;

         ethertype[0] = '\0';

         exclude = cInfo->etherTypeExclude? "!" : "";
         switch (cInfo->etherType)
         {
            case ETH_P_IP:
            case ETH_P_ARP:
            case ETH_P_IPV6:
            case ETH_P_8021Q:
            case ETH_P_PPP_DISC:
            case ETH_P_PPP_SES:
            case 0x8865:
            case 0x8866:
               snprintf(ethertype, sizeof(ethertype), "-p %s 0x%x", exclude, cInfo->etherType);
               break;
         }

         snprintf(priorityStr, sizeof(priorityStr), "%s -j wmm-mark --wmm-markset 0x%x0%02x", ethertype, vlan8021pMark, priority);
         if (cInfo->etherType == ETH_P_8021Q)
         {
            strcat(priorityStr, " --wmm-marktag vlan");
         }

         /* mark priority queue */
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d %s --wmm-mark-target CONTINUE", clsKey, priorityStr);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
      }
      else
#endif
      {
         /* egress interface is not wlan */
         /* clear and mark priority queue */
#if defined(SKB_BCMMARK_SUPPORT)
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j BCMMARK --bcmmark-and 0x%" PRIx64 " --bcmmark-target CONTINUE",
                clsKey, flowIdMarkInvMask);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j mark --mark-and 0x%x --mark-target CONTINUE",
                 clsKey, queueMarkInvMask);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j BCMMARK --bcmmark-or 0x%" PRIx64 " --bcmmark-target CONTINUE",
                clsKey, flowIdMark);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j mark --mark-or 0x%x --mark-target CONTINUE",
                 clsKey, queueMark);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
#else
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j mark --mark-and 0x%x --mark-target CONTINUE",
                 clsKey, flowIdQueueMarkInvMask);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j mark --mark-or 0x%x --mark-target CONTINUE",
                 clsKey, queueMark);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
#endif
      }

      if (!IS_EMPTY_STRING(set_tos_dscp))
      {
         /* mark dscp */
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d %s", clsKey, set_tos_dscp);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
      }
      
      if (!IS_EMPTY_STRING(set_vtag))
      {
         /* mark 8021p */
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d %s", clsKey, set_vtag);
         rut_doSystemAction("rutQos_brEgressMark", cmd);
      }
      else if(cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
      {
         snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A rule%d -j skbpriority --set-class 0:0x%x --skbpriority-target CONTINUE",
                    clsKey, (cInfo->ethernetPriorityMark & 0x7) + SKB_PRIO_OFFSET);   

         rut_doSystemAction("rutQos_brEgressMark", cmd);
      }
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A POSTROUTING %s --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " -j rule%d",
              egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#else
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -A POSTROUTING %s --mark 0x%x/0x%x -j rule%d",
              egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#endif
      rut_doSystemAction("rutQos_brEgressMark", cmd);
   }
   else
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -D POSTROUTING %s --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " -j rule%d 2>/dev/null",
           egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#else
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -D POSTROUTING %s --mark 0x%x/0x%x -j rule%d 2>/dev/null",
              egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#endif
      rut_doSystemAction("rutQos_brEgressMark", cmd);
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -F rule%d 2>/dev/null", clsKey);
      rut_doSystemAction("rutQos_brEgressMark", cmd);
      snprintf(cmd, sizeof(cmd), "ebtables --concurrent -t nat -X rule%d 2>/dev/null", clsKey);
      rut_doSystemAction("rutQos_brEgressMark", cmd);
   }
   
   return ret;

}  /* End of rutQos_brEgressMark() */

/***************************************************************************
// Function Name: rutQos_roEgressMarkCfg
// Description  : set up POSTROUTING mangle iptables rules for traffic class marking.
// Parameters   : clsObj - QoS class information.
//                priority - egress queue priority information.
//                cmdType - command type either config or unconfig.
//                tblStr - iptables or ip6tables
// Returns      : CmsRet
****************************************************************************/
static CmsRet rutQos_roEgressMarkCfg(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           QosCommandType cmdType,
                           char *tblStr)
{
   CmsRet ret = CMSRET_SUCCESS;
#ifdef SUPPORT_NF_MANGLE
   char cmd[BUFLEN_1024];
   char egressIfc[BUFLEN_40];
   char set_dscp[BUFLEN_32];
   UINT32 clsKey;
   UINT32 queueMark = 0;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowIdMarkInvMask = ~SKBMARK_FLOW_ID_M;
   UINT64 flowIdMark = 0;
   UINT32 queueMarkInvMask = ~SKBMARK_Q_M;
#else
   UINT32 flowIdQueueMarkInvMask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);
   UINT32 flowIdMark = 0;
#endif
   UBOOL8 skiplogNeeded = FALSE;

   cmd[0]       = '\0';
   egressIfc[0] = '\0';
   set_dscp[0]  = '\0';


   clsKey = cInfo->key;

//   if (!IS_EMPTY_STRING(clsObj->X_BROADCOM_COM_egressInterface))
//   {
//      snprintf(egressIfc, sizeof(egressIfc), "-o %s", clsObj->X_BROADCOM_COM_egressInterface);
//   }

   /* flowId mark */
   flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, clsKey);

   /* priority queue mark */
   queueMark = SKBMARK_SET_Q(queueMark, priority);
   #if !defined(SKB_BCMMARK_SUPPORT)
   queueMark = SKBMARK_SET_FLOW_ID(queueMark, clsKey);
   #endif

   /* dscp mark */
   if (cInfo->DSCPMark != QOS_RESULT_NO_CHANGE &&
       cInfo->DSCPMark != QOS_RESULT_AUTO_MARK)
   {
      snprintf(set_dscp, sizeof(set_dscp), "-j DSCP --set-dscp 0x%x", cInfo->DSCPMark);
   }

   /* Set up iptables rules.
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Also set the marking rules in iptables POSTROUTING chain for routed egress interface
       */
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -N rule%d", tblStr, clsKey);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);

#if defined(SUPPORT_RATE_LIMIT)
      if (cInfo->classRate != QOS_RESULT_NO_CHANGE)
      {
         skiplogNeeded = TRUE;
      }
#endif
#if defined(SUPPORT_POLICING) && defined(TC_POLICING)
      if (cInfo->policerInstance > 0)
      {
         skiplogNeeded = TRUE;
      }
#endif
      if(skiplogNeeded)
      {
         snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -o %s+ -j SKIPLOG", tblStr, clsKey, cInfo->egressIntfName);
         rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      }

      /* mark priority queue */
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j BCMMARK --and-mark 0x%" PRIx64, tblStr, clsKey, flowIdMarkInvMask);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j MARK --and-mark 0x%x", tblStr, clsKey, queueMarkInvMask);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j MARK --and-mark 0x%x", tblStr, clsKey, flowIdQueueMarkInvMask);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
#endif
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j BCMMARK --or-mark 0x%" PRIx64, tblStr, clsKey, flowIdMark);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j MARK --or-mark 0x%x", tblStr, clsKey, queueMark);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j MARK --or-mark 0x%x", tblStr, clsKey, queueMark);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
#endif

      if (!IS_EMPTY_STRING(set_dscp))
      {
         /* mark dscp */
         snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d %s", tblStr, clsKey, set_dscp);
         rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      }
      
      if (cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
      {
         snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j CLASSIFY --set-class 0:0x%x", tblStr, clsKey, cInfo->ethernetPriorityMark + SKB_PRIO_OFFSET);
         rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      }
      
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A rule%d -j ACCEPT", tblStr, clsKey);      
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);

#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A POSTROUTING %s -m bcmmark --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " -j rule%d",
              tblStr, egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -A POSTROUTING %s -m mark --mark 0x%x/0x%x -j rule%d",
              tblStr, egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#endif
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
   }
   else
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D POSTROUTING %s -m bcmmark --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " -j rule%d 2>/dev/null",
              tblStr, egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#else
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -D POSTROUTING %s -m mark --mark 0x%x/0x%x -j rule%d 2>/dev/null",
              tblStr, egressIfc, flowIdMark, SKBMARK_FLOW_ID_M, clsKey);
#endif
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -F rule%d 2>/dev/null", tblStr, clsKey);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
      snprintf(cmd, sizeof(cmd), "%s -w -t mangle -X rule%d 2>/dev/null", tblStr, clsKey);
      rut_doSystemAction("rutQos_roEgressMarkCfg", cmd);
   }
#endif // SUPPORT_NF_MANGLE

   return ret;

}  /* End of rutQos_roEgressMarkCfg() */

/***************************************************************************
// Function Name: rutQos_roEgressMark
// Description  : set up POSTROUTING mangle iptables rules for traffic class marking.
// Parameters   : clsObj - QoS class information.
//                priority - egress queue priority information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet
****************************************************************************/
CmsRet rutQos_roEgressMark(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           QosCommandType cmdType)
{
   CmsRet ret = CMSRET_SUCCESS;
   char tblStr[BUFLEN_16];

   if (cInfo->etherType == ETH_P_IP || cInfo->etherType == ETH_P_ARP)
   {
      cmsUtl_strlcpy(tblStr, "iptables", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
   }
   else if (cInfo->etherType == ETH_P_IPV6)
   {
#ifdef SUPPORT_IPV6
      cmsUtl_strlcpy(tblStr, "ip6tables", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
#endif
   }
   else
   {
      cmsUtl_strlcpy(tblStr, "iptables", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);

#ifdef SUPPORT_IPV6
      if (ret == CMSRET_SUCCESS)
      {
          cmsUtl_strlcpy(tblStr, "ip6tables", sizeof(tblStr));
          ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
      }
#endif
   }
   return ret;
}  /* End of rutQos_roEgressMark() */

#else

/***************************************************************************
// Function Name: rutQos_prepareClassStr
// Description  : prepare common nftables classification strings
// Parameters   : clsObj - qos class information.
//                clsStr - nftables classification strings based on class information.
//                len - the length of input clsStr string.
// Returns      : CmsRet.
****************************************************************************/
static CmsRet rutQos_prepareClassStr(const CmsQosClassInfo *cInfo, char *clsStr, unsigned int len)
{
   char smac[BUFLEN_64], dmac[BUFLEN_64];
   char ethertype[BUFLEN_32];
   char vlanPrio[BUFLEN_24];
   char proto[BUFLEN_24];
   char ipVer[BUFLEN_8];
   char src[BUFLEN_80], dst[BUFLEN_80];
   char sport[BUFLEN_24], dport[BUFLEN_24];
   char dscpCheck[BUFLEN_24];
   char icmp6TypeCode[BUFLEN_64];
   UINT8 macNum[MAC_ADDR_LEN]= {0};
   UINT8 macMaskLen = 0;
   UINT32 clsKey;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowId = 0;
#else
   UINT32 flowId = 0;
#endif
   char *exclude = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   clsStr[0] = '\0';
   smac[0] = '\0'; dmac[0] = '\0';
   ethertype[0] = '\0';
   vlanPrio[0] = '\0';
   proto[0] = '\0';
   ipVer[0] = '\0';
   src[0] = '\0'; dst[0] = '\0';
   sport[0] = '\0'; dport[0] = '\0';
   dscpCheck[0] = '\0';
   icmp6TypeCode[0] = '\0';

   clsKey = cInfo->key;

   /* source mac address and mask */
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress))
   {
      exclude = cInfo->sourceMACExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->sourceMACMask))
      {
         cmsUtl_macStrToNum(cInfo->sourceMACMask, macNum);
         cmsUtl_macNumToMaskLen(macNum, &macMaskLen);
         snprintf(smac, sizeof(smac), "ether saddr %s %s/%d", exclude, cInfo->sourceMACAddress, macMaskLen);
      }
      else
      {
         snprintf(smac, sizeof(smac), "ether saddr %s %s", exclude, cInfo->sourceMACAddress);
      }
   }

   /* destination mac address and mask */
   if (!IS_EMPTY_STRING(cInfo->destMACAddress))
   {
      exclude = cInfo->destMACExclude? "!" : "";
      if (!IS_EMPTY_STRING(cInfo->destMACMask))
      {
         cmsUtl_macStrToNum(cInfo->destMACMask, macNum);
         cmsUtl_macNumToMaskLen(macNum, &macMaskLen);
         snprintf(dmac, sizeof(dmac), "ether daddr %s %s/%d", exclude, cInfo->destMACAddress, macMaskLen);
      }
      else
      {
         snprintf(dmac, sizeof(dmac), "ether daddr %s %s", exclude, cInfo->destMACAddress);
      }
   }

   /* ethertype */
   exclude = cInfo->etherTypeExclude? "!=" : "";
   switch (cInfo->etherType)
   {
      case ETH_P_IP:
         snprintf(ipVer, sizeof(ipVer), "ip");
         snprintf(ethertype, sizeof(ethertype), "meta protocol %s 0x%x", exclude, ETH_P_IP);

         /* protocol */
         exclude = cInfo->protocolExclude? "!=" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMP:
            case IPPROTO_IGMP:
               snprintf(proto, sizeof(proto), "ip protocol %s %d", exclude, cInfo->protocol);
               break;
         }
         break;

      case ETH_P_IPV6:
         snprintf(ipVer, sizeof(ipVer), "ip6");
         snprintf(ethertype, sizeof(ethertype), "meta protocol %s 0x%x", exclude, ETH_P_IPV6);

         /* protocol */
         exclude = cInfo->protocolExclude? "!=" : "";
         switch (cInfo->protocol)
         {
            case IPPROTO_TCP:
            case IPPROTO_UDP:
            case IPPROTO_ICMPV6:
               snprintf(proto, sizeof(proto), "ip6 nexthdr %s %d", exclude, cInfo->protocol);
               break;
         }

         /* icmpv6 type and code */
         if(cInfo->protocol == IPPROTO_ICMPV6 && !cInfo->protocolExclude)
         {
            if(cInfo->icmpv6Type != QOS_CRITERION_UNUSED)
            {
               exclude = cInfo->icmpv6TypeCodeExclude? "!=" : "";
               if(cInfo->icmpv6Code != QOS_CRITERION_UNUSED)
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "icmpv6 type %s %d icmpv6 code %s %d", exclude, cInfo->icmpv6Type, exclude, cInfo->icmpv6Code);
               }
               else
               {
                  snprintf(icmp6TypeCode, sizeof(icmp6TypeCode), "icmpv6 type %s %d", exclude, cInfo->icmpv6Type);
               }
            }
         }
         break;

      case ETH_P_8021Q:
#ifdef SUPPORT_LANVLAN 
         /* ethernet bcmvlan check */
         if (cInfo->ethernetPriorityCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->ethernetPriorityExclude? "!=" : "";
            snprintf(vlanPrio, sizeof(vlanPrio), "bcmvlan prio %s %d", exclude, cInfo->ethernetPriorityCheck);
         } 
#else
         snprintf(ethertype, sizeof(ethertype), "ether type %s 0x%x", exclude, ETH_P_8021Q);

         /* ethernet priority (8012p) check */
         if (cInfo->ethernetPriorityCheck != QOS_CRITERION_UNUSED)
         {
            exclude = cInfo->ethernetPriorityExclude? "!=" : "";
            snprintf(vlanPrio, sizeof(vlanPrio), "vlan pcp %s %d", exclude, cInfo->ethernetPriorityCheck);
         }
#endif
         break;

      case ETH_P_ARP:
      case ETH_P_PPP_DISC:
      case ETH_P_PPP_SES:
      case 0x8865:
      case 0x8866:
         snprintf(ethertype, sizeof(ethertype), "meta protocol %s 0x%x", exclude, cInfo->etherType);
         break;

   }

   /* source address/mask */
   if (!IS_EMPTY_STRING(cInfo->sourceIP))
   {
      exclude = cInfo->sourceIPExclude? "!=" : "";
      if (!IS_EMPTY_STRING(cInfo->sourceMask))
      {
         snprintf(src, sizeof(src), "%s saddr %s %s/%d", ipVer, exclude, cInfo->sourceIP,
                 cmsNet_getLeftMostOneBitsInMask(cInfo->sourceMask));
      }
      else
      {
         snprintf(src, sizeof(src), "%s saddr %s %s", ipVer, exclude, cInfo->sourceIP);
      }
   }

   /* destination address/mask */
   if (!IS_EMPTY_STRING(cInfo->destIP))
   {
      exclude = cInfo->destIPExclude? "!=" : "";
      if (!IS_EMPTY_STRING(cInfo->destMask))
      {
         snprintf(dst, sizeof(dst), "%s daddr %s %s/%d", ipVer, exclude, cInfo->destIP,
                 cmsNet_getLeftMostOneBitsInMask(cInfo->destMask));
      }
      else
      {
         snprintf(dst, sizeof(dst), "%s daddr %s %s", ipVer, exclude, cInfo->destIP);
      }
   }

   /* source port */
   if (cInfo->sourcePort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->sourcePortExclude? "!=" : "";
      if (cInfo->sourcePortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(sport, sizeof(sport), "th sport %s %d-%d", exclude, cInfo->sourcePort, cInfo->sourcePortRangeMax);
      }
      else
      {
         snprintf(sport, sizeof(sport), "th sport %s %d", exclude, cInfo->sourcePort);
      }
   }

   /* destination port */
   if (cInfo->destPort != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->destPortExclude? "!=" : "";
      if (cInfo->destPortRangeMax != QOS_CRITERION_UNUSED)
      {
         snprintf(dport, sizeof(dport), "th dport %s %d-%d", exclude, cInfo->destPort, cInfo->destPortRangeMax);
      }
      else
      {
         snprintf(dport, sizeof(dport), "th dport %s %d", exclude, cInfo->destPort);
      }
   }

   /* dscp check */
   if (cInfo->DSCPCheck != QOS_CRITERION_UNUSED)
   {
      exclude = cInfo->DSCPExclude? "!=" : "";
      snprintf(dscpCheck, sizeof(dscpCheck), "%s dscp %s 0x%x", ipVer, exclude, cInfo->DSCPCheck);
   }

   /* flowId mark */
   flowId = SKBMARK_SET_FLOW_ID(flowId, clsKey);

#if defined(SKB_BCMMARK_SUPPORT)
   snprintf(clsStr, len, "%s %s %s %s %s %s %s %s %s %s %s bcmmark set bcmmark or 0x%" PRIx64,
         smac, dmac, ethertype, vlanPrio, proto, icmp6TypeCode, src, dst, sport, dport, dscpCheck, flowId);
#else
   snprintf(clsStr, len, "%s %s %s %s %s %s %s %s %s %s %s mark set mark or 0x%x",
            smac, dmac, ethertype, vlanPrio, proto, icmp6TypeCode, src, dst, sport, dport, dscpCheck, flowId);
#endif

   return ret;

}

/***************************************************************************
// Function Name: rutQos_brLocalClass
// Description  : set up output nat nftables rules for local traffic classification.
// Parameters   : clsObj - qos class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brLocalClass(const CmsQosClassInfo *cInfo,
                           QosCommandType cmdType)
{
   char egressIfc[BUFLEN_48];
   char cmd[BUFLEN_1024];
   char clsStr[BUFLEN_512+BUFLEN_256];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   CmsRet ret = CMSRET_SUCCESS;

   egressIfc[0] = '\0';
   cmd[0] = '\0';
   clsStr[0] = '\0';
   comment[0] = '\0';

   clsKey = cInfo->key;

   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      snprintf(egressIfc, sizeof(egressIfc), "oifname %s*", cInfo->egressIntfName);
   }

   rutQos_prepareClassStr(cInfo, clsStr, sizeof(clsStr));

   snprintf(comment, sizeof(comment), "QosBrLocalClass%d", clsKey);

   if (cmdType == QOS_COMMAND_CONFIG)
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter Output %s %s counter accept comment %s",
               egressIfc, clsStr, comment);
      rutQos_doCommand("rutQos_brLocalClass", cmd);
   }
   else
   {
      remove_nft_rules_by_comment_exact("bridge br_filter", "Output", comment);
   }

   return ret;

}  /* End of rutQos_brLocalClass() */


/***************************************************************************
// Function Name: rutQos_roLocalClass
// Description  : set up ip/ip6 mangle output nftables rules for local traffic classification.
// Parameters   : clsObj - qos class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_roLocalClass(const CmsQosClassInfo *cInfo,
                           QosCommandType cmdType)
{
   char egressIfc[BUFLEN_48];
   char cmd[BUFLEN_1024];
   char clsStr[BUFLEN_512+BUFLEN_256];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   CmsRet ret = CMSRET_SUCCESS;

   egressIfc[0] = '\0';
   cmd[0] = '\0';
   clsStr[0] = '\0';
   comment[0] = '\0';

   clsKey = cInfo->key;

   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      snprintf(egressIfc, sizeof(egressIfc), "oifname %s*", cInfo->egressIntfName);
   }

   rutQos_prepareClassStr(cInfo, clsStr, sizeof(clsStr));

   snprintf(comment, sizeof(comment), "QosRoLocalClass%d", clsKey);

   if (cmdType == QOS_COMMAND_CONFIG)
   {
      if (cInfo->etherType == ETH_P_IPV6)
      {
         snprintf(cmd, sizeof(cmd), "nft add rule ip6 ip6_mangle Output %s %s counter accept comment %s",
                  egressIfc, clsStr, comment);
      }
      else
      {
         snprintf(cmd, sizeof(cmd), "nft add rule ip ip_mangle Output %s %s counter accept comment %s",
                  egressIfc, clsStr, comment);
      }
      rutQos_doCommand("rutQos_roLocalClass", cmd);
   }
   else
   {
      if (cInfo->etherType == ETH_P_IPV6)
      {
         remove_nft_rules_by_comment_exact("ip6 ip6_mangle", "Output", comment);
      }
      else
      {
         remove_nft_rules_by_comment_exact("ip ip_mangle", "Output", comment);
      }
   }

   return ret;

}  /* End of rutQos_roLocalClass() */

/***************************************************************************
// Function Name: rutQos_roIngressClass
// Description  : set up prerouting mangle nftables rules for traffic classification.
// Parameters   : clsObj - qos class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_roIngressClass(const CmsQosClassInfo *cInfo,
                             QosCommandType cmdType)
{
   char ingressIfc[BUFLEN_48];
   char ifName[CMS_IFNAME_LENGTH];
   char cmd[BUFLEN_1024];
   char clsStr[BUFLEN_512+BUFLEN_256];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   CmsRet ret = CMSRET_SUCCESS;

   ingressIfc[0] = '\0';
   ifName[0] = '\0';
   cmd[0] = '\0';
   clsStr[0] = '\0';
   comment[0] = '\0';

   /* Reject shell-metacharacters in attacker-controllable string criteria */
   if (!IS_EMPTY_STRING(cInfo->sourceIP) && !genutil_validateIpAddress(cInfo->sourceIP))
   {
      cmsLog_error("Invalid sourceIP %s", cInfo->sourceIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->destIP) && !genutil_validateIpAddress(cInfo->destIP))
   {
      cmsLog_error("Invalid destIP %s", cInfo->destIP);
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(cInfo->sourceMACAddress) && !genutil_validateMacAddress(cInfo->sourceMACAddress))
   {
      cmsLog_error("Invalid sourceMACAddress %s", cInfo->sourceMACAddress);
      return CMSRET_INVALID_ARGUMENTS;
   }

   clsKey = cInfo->key;

   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
   {
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(ingressIfc, sizeof(ingressIfc), "bcmmark and 0x%" PRIx64 " == 0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#else
      snprintf(ingressIfc, sizeof(ingressIfc), "mark and 0x%x == 0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
#endif
   }
   else if (!IS_EMPTY_STRING(cInfo->ingressIntfFullPath))
   {
      if ((ret = qdmIntf_fullPathToIntfnameLocked(cInfo->ingressIntfFullPath, ifName)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not convert %s to ifName, ret=%d", cInfo->ingressIntfFullPath, ret);
         return ret;
      }
      snprintf(ingressIfc, sizeof(ingressIfc), "iifname %s", ifName);
   }

   rutQos_prepareClassStr(cInfo, clsStr, sizeof(clsStr));

   snprintf(comment, sizeof(comment), "QosRoIngressClass%d", clsKey);

   if (cmdType == QOS_COMMAND_CONFIG)
   {
      if (cInfo->etherType == ETH_P_IPV6)
      {
         snprintf(cmd, sizeof(cmd), "nft add rule ip6 ip6_mangle Prerouting %s %s counter accept comment %s",
                  ingressIfc, clsStr, comment);
      }
      else
      {
         snprintf(cmd, sizeof(cmd), "nft add rule ip ip_mangle Prerouting %s %s counter accept comment %s",
                  ingressIfc, clsStr, comment);
      }
      rutQos_doCommand("rutQos_roIngressClass", cmd);
   }
   else
   {
      if (cInfo->etherType == ETH_P_IPV6)
      {
         remove_nft_rules_by_comment_exact("ip6 ip6_mangle", "Prerouting", comment);
      }
      else
      {
         remove_nft_rules_by_comment_exact("ip ip_mangle", "Prerouting", comment);
      }
   }

   return ret;

}  /* End of rutQos_roIngressClass() */

/***************************************************************************
// Function Name: rutQos_brIngressClass
// Description  : set up bridge br_nat prerouting nftables rules for traffic classification.
// Parameters   : clsObj - qos class information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brIngressClass(const CmsQosClassInfo *cInfo,
                             QosCommandType cmdType)
{
   char ingressIfc[BUFLEN_48];
   char ifName[CMS_IFNAME_LENGTH];
   char cmd[BUFLEN_1024];
   char clsStr[BUFLEN_512+BUFLEN_256];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   CmsRet ret = CMSRET_SUCCESS;

   ingressIfc[0] = '\0';
   ifName[0] = '\0';
   cmd[0] = '\0';
   clsStr[0] = '\0';
   comment[0] = '\0';

   clsKey = cInfo->key;

   /*
    * Construct the criterion strings.
    */
#if defined(SKB_BCMMARK_SUPPORT)
   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_LAN) == 0)
   {
      snprintf(ingressIfc, sizeof(ingressIfc), "bcmmark and 0x%" PRIx64 " != 0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
   }
   else if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
   {
      snprintf(ingressIfc, sizeof(ingressIfc), "bcmmark and 0x%" PRIx64 " == 0x%" PRIx64, SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
   }
#else
   if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_LAN) == 0)
   {
      snprintf(ingressIfc, sizeof(ingressIfc), "mark and 0x%x != 0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
   }
   else if (cmsUtl_strcmp(cInfo->ingressIntfFullPath, MDMVS_WAN) == 0)
   {
      snprintf(ingressIfc, sizeof(ingressIfc), "mark and 0x%x == 0x%x", SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
   }
#endif
   else if (!IS_EMPTY_STRING(cInfo->ingressIntfFullPath))
   {
      if ((ret = qdmIntf_fullPathToIntfnameLocked(cInfo->ingressIntfFullPath, ifName)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not convert %s to ifName, ret=%d", cInfo->ingressIntfFullPath, ret);
         return ret;
      }
      if (strstr(ifName, ETH_IFC_STR) != NULL && strstr(ifName, ".") == NULL)
      {
         snprintf(ingressIfc, sizeof(ingressIfc), "iifname %s*", ifName);
      }
      else
      {
         snprintf(ingressIfc, sizeof(ingressIfc), "iifname %s", ifName);
      }
   }

   rutQos_prepareClassStr(cInfo, clsStr, sizeof(clsStr));

   snprintf(comment, sizeof(comment), "QosBrIngressClass%d", clsKey);

   if (cmdType == QOS_COMMAND_CONFIG)
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_nat Prerouting %s %s counter accept comment %s",
               ingressIfc, clsStr, comment);
      rutQos_doCommand("rutQos_brIngressClass", cmd);

      /* Add additional rule for DWDS interface if it exists */
      if (strstr(ifName, WLAN_IFC_STR) == ifName && strstr(ifName, ".") == NULL)
      {
         char wdsIfName[BUFLEN_32];
         char wdsPath[BUFLEN_256];
         struct stat st;
         int wlanIdx = 0;

         /* Extract wlan index from ifName (e.g., "wl0" -> 0, "wl1" -> 1) */
         if (sscanf(ifName, WLAN_IFC_STR "%d", &wlanIdx) == 1)
         {
            /* Check if any wds<idx>.* interface exists in /sys/class/net/ */
            snprintf(wdsPath, sizeof(wdsPath), "/sys/class/net/wds%d.0.1", wlanIdx);
            if (stat(wdsPath, &st) == 0)
            {
               snprintf(wdsIfName, sizeof(wdsIfName), "wds%d*", wlanIdx);
               snprintf(comment, sizeof(comment), "QosBrIngressClass%d_wds", clsKey);
               snprintf(cmd, sizeof(cmd), "nft add rule bridge br_nat Prerouting iifname %s %s counter accept comment %s",
                        wdsIfName, clsStr, comment);
               rutQos_doCommand("rutQos_brIngressClass", cmd);
               cmsLog_notice("Added DWDS rule for %s", wdsIfName);
            }
         }
      }
   }
   else
   {
      remove_nft_rules_by_comment_exact("bridge br_nat", "Prerouting", comment);

      /* Remove DWDS rule if it was created */
      if (strstr(ifName, WLAN_IFC_STR) == ifName && strstr(ifName, ".") == NULL)
      {
         char wdsComment[BUFLEN_64];
         snprintf(wdsComment, sizeof(wdsComment), "QosBrIngressClass%d_wds", clsKey);
         remove_nft_rules_by_comment_exact("bridge br_nat", "Prerouting", wdsComment);
      }
   }

   return ret;

}  /* End of rutQos_brIngressClass() */

/***************************************************************************
// Function Name: rutQos_brEgressMark
// Description  : set up bridge br_filter postrouting nftables rules for traffic class marking.
// Parameters   : clsObj - qos class information.
//                priority - egress queue priority information.
//                egressWlan - egress wlan interface flag.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet.
****************************************************************************/
CmsRet rutQos_brEgressMark(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           UBOOL8 egressWlan __attribute__((unused)),
                           QosCommandType cmdType)
{
   char cmd[BUFLEN_1024];
   char set_tos_dscp[BUFLEN_64];
   char set_ip6_tos_dscp[BUFLEN_64];
   char set_vtag[BUFLEN_64];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   UINT32 queueMark = 0;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowIdMarkInvMask = ~SKBMARK_FLOW_ID_M;
   UINT64 flowIdMark = 0;
   UINT32 queueMarkInvMask = ~SKBMARK_Q_M;
#else
   UINT32 flowIdQueueMarkInvMask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);
   UINT32 flowIdMark = 0;
#endif

   SINT32 vlan8021pMark = 0;
   UBOOL8 skiplogNeeded = FALSE;   
   CmsRet ret = CMSRET_SUCCESS;

   cmd[0] = '\0';
   set_tos_dscp[0] = '\0';
   set_ip6_tos_dscp[0] = '\0';
   set_vtag[0] = '\0';
   comment[0] = '\0';

   clsKey = cInfo->key;

   /* flowId mark */
   flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, clsKey);

   /* priority queue mark */
   queueMark = SKBMARK_SET_Q(queueMark, priority);
#if !defined(SKB_BCMMARK_SUPPORT)
   queueMark = SKBMARK_SET_FLOW_ID(queueMark, clsKey);
#endif

   /* dscp mark */
   if (cInfo->DSCPMark != QOS_RESULT_NO_CHANGE)
   {
      if (cInfo->DSCPMark == QOS_RESULT_AUTO_MARK)
      {
         snprintf(set_tos_dscp, sizeof(set_tos_dscp), "jump vtag-ftos");
      }
      else
      {
         snprintf(set_tos_dscp, sizeof(set_tos_dscp), "ip dscp set 0x%x counter continue", cInfo->DSCPMark);
         snprintf(set_ip6_tos_dscp, sizeof(set_ip6_tos_dscp), "ip6 dscp set 0x%x counter continue", cInfo->DSCPMark);
      }
   }

   /* see if egress is vlanmux interface */
   if (!IS_EMPTY_STRING(cInfo->egressIntfName))
   {
      const char *p = strchr(cInfo->egressIntfName, '.');

      /* If the egress interface is not VLANMUX, IPOA, or PPPOA,
       * and pbit mark is specified, set up an nftables rule for VLAN remarking.
       * Since all EoA-type WAN interfaces are now in VLANMUX mode, 
       * this code only applies to LAN or WLAN egress.
       */
      if (p == NULL &&
          strstr(cInfo->egressIntfName, IPOA_IFC_STR)  == NULL &&
          strstr(cInfo->egressIntfName, PPPOA_IFC_STR) == NULL &&
          cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
      {
         vlan8021pMark = cInfo->ethernetPriorityMark & 0x7;
         snprintf(set_vtag, sizeof(set_vtag), "vtag-set prio %d", vlan8021pMark);
      }
   }

   snprintf(comment, sizeof(comment), "QosBrEgressMark%d", clsKey);

   /* Set up nftables rules.
    */
   if (cmdType == QOS_COMMAND_CONFIG)
   {
      /* Set the marking rules in nftables bridge br_filter Postrouting chain for bridged egress interface
       */
      snprintf(cmd, sizeof(cmd), "nft add chain bridge br_filter QosBrEgressMark%d", clsKey);
      rutQos_doCommand("rutQos_brEgressMark", cmd);

#if defined(SUPPORT_RATE_LIMIT)
      if (cInfo->classRate != QOS_RESULT_NO_CHANGE)
      {
         skiplogNeeded = TRUE;
      }
#endif
#if defined(SUPPORT_POLICING) && defined(TC_POLICING)
      if (cInfo->policerInstance > 0)
      {
         skiplogNeeded = TRUE;
      }
#endif
      if(skiplogNeeded)
      {
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d oifname %s* skiplog counter", clsKey, cInfo->egressIntfName);
         rutQos_doCommand("rutQos_brEgressMark", cmd);
      }

#ifdef BRCM_WLAN
      if (egressWlan)
      {
         /* egress interface is wlan */
         char priorityStr[BUFLEN_128];
         snprintf(priorityStr, sizeof(priorityStr), "wmm_mark set 0x%x0%02x", vlan8021pMark, priority);
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d %s counter continue", clsKey, priorityStr);
      }
      else
#endif
      {
         /* egress interface is not wlan */
#if defined(SKB_BCMMARK_SUPPORT)
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d bcmmark set bcmmark and 0x%" PRIx64 " bcmmark set bcmmark or 0x%" PRIx64 " "\
                "mark set mark and 0x%x mark set mark or 0x%x  counter continue",
                clsKey, flowIdMarkInvMask, flowIdMark, queueMarkInvMask, queueMark);
#else
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d mark set mark and 0x%x mark set mark or 0x%x counter continue",
                 clsKey, flowIdQueueMarkInvMask, queueMark);
#endif
      }
      /* mark priority queue */
      rutQos_doCommand("rutQos_brEgressMark", cmd);

      if (!IS_EMPTY_STRING(set_tos_dscp))
      {
         /* mark dscp */
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d %s", clsKey, set_tos_dscp);
         rutQos_doCommand("rutQos_brEgressMark", cmd);
      }

      if (!IS_EMPTY_STRING(set_ip6_tos_dscp))
      {
         /* mark ip6 dscp */
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d %s", clsKey, set_ip6_tos_dscp);
         rutQos_doCommand("rutQos_brEgressMark", cmd);
      }

      if (!IS_EMPTY_STRING(set_vtag))
      {
         /* mark 8021p */
         snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d %s counter continue", clsKey, set_vtag);
         rutQos_doCommand("rutQos_brEgressMark", cmd);
      }
      else if(cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
      {
          snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d meta priority set 0x%x counter continue", clsKey, cInfo->ethernetPriorityMark + SKB_PRIO_OFFSET);
         rutQos_doCommand("rutQos_brEgressMark", cmd);
      }

      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter QosBrEgressMark%d counter accept", clsKey);
      rutQos_doCommand("rutQos_brEgressMark", cmd);

#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter Postrouting bcmmark and 0x%" PRIx64 " == 0x%" PRIx64 " counter jump QosBrEgressMark%d comment %s",
              SKBMARK_FLOW_ID_M, flowIdMark, clsKey, comment);
#else
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter Postrouting meta mark and 0x%x == 0x%x counter jump QosBrEgressMark%d comment %s",
              SKBMARK_FLOW_ID_M, flowIdMark, clsKey, comment);
#endif
      rutQos_doCommand("rutQos_brEgressMark", cmd);
   }
   else
   {
      remove_nft_rules_by_comment_exact("bridge br_filter", "Postrouting", comment);

      snprintf(cmd, sizeof(cmd), "nft destroy chain bridge br_filter QosBrEgressMark%d", clsKey);
      rutQos_doCommand("rutQos_brEgressMark", cmd);
   }

   return ret;

}  /* End of rutQos_brEgressMark() */

/***************************************************************************
// Function Name: rutQos_roEgressMarkCfg
// Description  : set up postrouting mangle nftables rules for traffic class marking.
// Parameters   : clsObj - qos class information.
//                priority - egress queue priority information.
//                cmdType - command type either config or unconfig.
//                tblStr - "ip ip_mangle" or "ip6 ip6_mangle"
// Returns      : CmsRet
****************************************************************************/
static CmsRet rutQos_roEgressMarkCfg(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           QosCommandType cmdType,
                           char *tblStr)
{
   CmsRet ret = CMSRET_SUCCESS;
   char cmd[BUFLEN_1024];
   char set_dscp[BUFLEN_32];
   char comment[BUFLEN_64];
   UINT32 clsKey;
   UINT32 queueMark = 0;
#if defined(SKB_BCMMARK_SUPPORT)
   UINT64 flowIdMarkInvMask = ~SKBMARK_FLOW_ID_M;
   UINT64 flowIdMark = 0;
   UINT32 queueMarkInvMask = ~SKBMARK_Q_M;
#else
   UINT32 flowIdQueueMarkInvMask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);
   UINT32 flowIdMark = 0;
#endif

   UBOOL8 skiplogNeeded = FALSE;

   cmd[0] = '\0';
   set_dscp[0] = '\0';
   comment[0] = '\0';

   clsKey = cInfo->key;

   /* flowId mark */
   flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, clsKey);

   /* priority queue mark */
   queueMark = SKBMARK_SET_Q(queueMark, priority);
#if !defined(SKB_BCMMARK_SUPPORT)
   queueMark = SKBMARK_SET_FLOW_ID(queueMark, clsKey);
#endif

   /* dscp mark */
   if (cInfo->DSCPMark != QOS_RESULT_NO_CHANGE &&
       cInfo->DSCPMark != QOS_RESULT_AUTO_MARK)
   {
      snprintf(set_dscp, sizeof(set_dscp), "%s dscp set 0x%x", cmsUtl_strstr(tblStr, "ip6")? "ip6" : "ip", cInfo->DSCPMark);
   }

   snprintf(comment, sizeof(comment), "QosRoEgressMark%d", clsKey);

   if (cmdType == QOS_COMMAND_CONFIG)
   {
      snprintf(cmd, sizeof(cmd), "nft add chain %s QosRoEgressMark%d", tblStr, clsKey);
      rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);

#if defined(SUPPORT_RATE_LIMIT)
      if (cInfo->classRate != QOS_RESULT_NO_CHANGE)
      {
         skiplogNeeded = TRUE;
      }
#endif
#if defined(SUPPORT_POLICING) && defined(TC_POLICING)
      if (cInfo->policerInstance > 0)
      {
         skiplogNeeded = TRUE;
      }
#endif
      if(skiplogNeeded)
      {
         snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d oifname %s* skiplog counter", tblStr, clsKey, cInfo->egressIntfName);
         rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);
      }

      /* mark priority queue */
#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d bcmmark set bcmmark and 0x%" PRIx64 " bcmmark set bcmmark or 0x%" PRIx64 " "\
            "mark set mark and 0x%x mark set mark or 0x%x counter continue", tblStr, clsKey, flowIdMarkInvMask, flowIdMark, queueMarkInvMask, queueMark);
#else
      snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d mark set mark and 0x%x mark set mark or 0x%x counter continue", tblStr, clsKey, flowIdQueueMarkInvMask, queueMark);
#endif
      rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);

      if (!IS_EMPTY_STRING(set_dscp))
      {
         /* mark dscp */
         snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d %s counter continue", tblStr, clsKey, set_dscp);
         rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);
      }

      if (cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
      {
         snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d meta priority set 0x%x counter continue", tblStr, clsKey, cInfo->ethernetPriorityMark + SKB_PRIO_OFFSET);
         rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);
      }

      snprintf(cmd, sizeof(cmd), "nft add rule %s QosRoEgressMark%d counter accept", tblStr, clsKey);
      rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);

#if defined(SKB_BCMMARK_SUPPORT)
      snprintf(cmd, sizeof(cmd), "nft add rule %s Postrouting bcmmark and 0x%" PRIx64 " == 0x%" PRIx64 " counter jump QosRoEgressMark%d comment %s",
              tblStr, SKBMARK_FLOW_ID_M, flowIdMark, clsKey, comment);
#else
      snprintf(cmd, sizeof(cmd), "nft add rule %s Postrouting meta mark and 0x%x == 0x%x counter jump QosRoEgressMark%d comment %s",
              tblStr, SKBMARK_FLOW_ID_M, flowIdMark, clsKey, comment);
#endif
      rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);
   }
   else
   {
      remove_nft_rules_by_comment_exact(tblStr, "Postrouting", comment);

      snprintf(cmd, sizeof(cmd), "nft destroy chain %s QosRoEgressMark%d", tblStr, clsKey);
      rutQos_doCommand("rutQos_roEgressMarkCfg", cmd);
   }

   return ret;

}  /* End of rutQos_roEgressMarkCfg() */

/***************************************************************************
// Function Name: rutQos_roEgressMark
// Description  : set up postrouting mangle iptables rules for traffic class marking.
// Parameters   : clsObj - qos class information.
//                priority - egress queue priority information.
//                cmdType - command type either config or unconfig.
// Returns      : CmsRet
****************************************************************************/
CmsRet rutQos_roEgressMark(const CmsQosClassInfo *cInfo,
                           UINT32 priority,
                           QosCommandType cmdType)
{
   CmsRet ret = CMSRET_SUCCESS;
   char tblStr[BUFLEN_16];

   if (cInfo->etherType == ETH_P_IP || cInfo->etherType == ETH_P_ARP)
   {
      cmsUtl_strlcpy(tblStr, "ip ip_mangle", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
   }
   else if (cInfo->etherType == ETH_P_IPV6)
   {
#ifdef SUPPORT_IPV6
      cmsUtl_strlcpy(tblStr, "ip6 ip6_mangle", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
#endif
   }
   else
   {
      cmsUtl_strlcpy(tblStr, "ip ip_mangle", sizeof(tblStr));
      ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);

#ifdef SUPPORT_IPV6
      if (ret == CMSRET_SUCCESS)
      {
          cmsUtl_strlcpy(tblStr, "ip6 ip6_mangle", sizeof(tblStr));
          ret = rutQos_roEgressMarkCfg(cInfo, priority, cmdType, tblStr);
      }
#endif
   }
   return ret;
}  /* End of rutQos_roEgressMark() */

#endif /* SUPPORT_NF_TABLES */


#if defined(SUPPORT_WANVLANMUX) && defined(SUPPORT_VLANSUBIF)
/***************************************************************************
// Function Name: rutQos_vlanTag
// Description  : set up vlan rules for traffic egress to a vlanmux interface.
// Parameters  : clsObj - QoS class information.
//               l2IfName - egress L2 intf name.
//                    cmdType - command type either config or unconfig.
// Returns      : CmsRet
****************************************************************************/
CmsRet rutQos_vlanTag(const CmsQosClassInfo *cInfo,
                      const char *l2IfName,
                      QosCommandType cmdType)
{
   if (cInfo->ethernetPriorityMark != QOS_RESULT_NO_CHANGE)
   {
#if defined(SKB_BCMMARK_SUPPORT)
      UINT64 flowIdMark = 0;
#else
      UINT32 flowIdMark = 0;
#endif
      char l3IfName[CMS_IFNAME_LENGTH]={0};
      const char *p;

      /* Do nothing if egress interface is not a vlan mux interface */
      if ((p = strchr(cInfo->egressIntfName, '.')) == NULL)
         return CMSRET_SUCCESS;

      /* Get layer3(base) interface name */
      if (cmsUtl_strstr(cInfo->egressIntfName, "ppp"))
         snprintf(l3IfName, sizeof(l3IfName), "%s%s", l2IfName, p);
      else  
         cmsUtl_strlcpy(l3IfName, cInfo->egressIntfName, sizeof(l3IfName));

      /* flowId mark */
      flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, cInfo->key);

      if (cmdType == QOS_COMMAND_CONFIG)
      {
         SINT32 vlanId = -1;
         UINT32 tpId = 0x8100;
         vlansubif_qos_options_t vlan_subif_qos_options = {
         .tx_if_name = l3IfName,
         .flow_id    = (UINT32)SKBMARK_GET_FLOW_ID(flowIdMark),
         .tpid       = 0x8100,
         .pbit       = cInfo->ethernetPriorityMark,
         .vid        = 0
         };

         /* Get interface VID */
         vlanId = qdmVlan_getVlanIdByIntfNameLocked(cInfo->egressIntfName);
         if (vlanId < 0)
         {
            cmsLog_error("could not get vlanId on ifName %s", cInfo->egressIntfName);
            return CMSRET_INTERNAL_ERROR;
         }

         tpId = qdmVlan_getVlanTPIDByIntfNameLocked(cInfo->egressIntfName);
         
         vlan_subif_qos_options.vid = vlanId;
         vlan_subif_qos_options.tpid = tpId!=0?tpId:0x8100;
         (void)vlanSubif_addQosVlanTagRule(l2IfName, &vlan_subif_qos_options);

         cmsLog_debug("vlanSubif_addQosVlanTagRule: l2IfName = %s, l3IfName = %s, flowId = %u", l2IfName, l3IfName, (UINT32)SKBMARK_GET_FLOW_ID(flowIdMark));
      }
      else
      {
         vlansubif_qos_options_t vlan_subif_qos_options = {
         .tx_if_name  = l3IfName,
         .flow_id     = (UINT32)SKBMARK_GET_FLOW_ID(flowIdMark),
         .pbit        = 0,
         .vid         = 0
         };

         (void)vlanSubif_delQosVlanTagRule(l2IfName, &vlan_subif_qos_options);
         cmsLog_debug("vlanSubif_delQosVlanTagRule: l2IfName = %s, l3IfName = %s, flowId = %u", l2IfName, l3IfName, (UINT32)SKBMARK_GET_FLOW_ID(flowIdMark));
      }
   }
   
   return CMSRET_SUCCESS;
}  /* End of rutQos_vlanTag() */
#endif          

#ifndef SUPPORT_NF_TABLES
/** This function sends a message to DHCP daemon.
 *
 * @param type    (IN) the message type.
 * @param text    (IN) the message text.
 * @return void.
 */
void rutQos_sendDhcp(SINT32 type, char *cmd)
{
   char msg[sizeof(CmsMsgHeader) + BUFLEN_1024] = {0};
   CmsMsgHeader *hdr = (CmsMsgHeader *)msg;
   char *body = &msg[sizeof(CmsMsgHeader)];
   void *msgHandle = cmsMdm_getThreadMsgHandle();
   CmsRet ret = CMSRET_SUCCESS;

   hdr->type          = type;
   hdr->src           = cmsMsg_getHandleEid(msgHandle);
   hdr->dst           = EID_DHCPD;
   hdr->flags_request = 1;
   hdr->flags_bounceIfNotRunning = 1;
   hdr->dataLength    = strlen(cmd);
   cmsUtl_strlcpy(body, cmd, BUFLEN_1024);

   ret = cmsMsg_send(msgHandle, hdr);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to send message to DHCP daemon (ret=%d)", ret);
   }

}  /* End of rutQos_sendDhcp() */

#endif /* SUPPORT_NF_TABLES */


#ifdef DMP_QOS_1

UBOOL8 rutQos_isAnotherClassPolicerExist_igd(UINT32 excludeClsKey,
                                             const char *egressL2IntfName)
{
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   QMgmtClassificationObject *cObj = NULL;
   UBOOL8 exist=FALSE;

   cmsLog_debug("Entered: egressL2IntfName=%s exclude=%d", egressL2IntfName, excludeClsKey);

   while (!exist &&
          cmsObj_getNext(MDMOID_Q_MGMT_CLASSIFICATION, &iidStack, (void **) &cObj) == CMSRET_SUCCESS)
   {
      if (cObj->X_BROADCOM_COM_ClassKey != excludeClsKey &&
          cObj->classificationEnable &&
          cObj->classQueue > 0)
      {
         CmsRet r2;
         char l2IntfName[CMS_IFNAME_LENGTH]={0};

         r2 = qdmQos_getQueueInfoByClassQueueLocked(cObj->classQueue,
                                             NULL, NULL, l2IntfName);
         if (r2 != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not get QueueInfo on %d, ret=%d",
                          cObj->classQueue, r2);
         }
         else
         {
            if (cmsUtl_strcmp(egressL2IntfName, l2IntfName) == 0)
            {
               cmsLog_debug("Found exist l2IntfName %s at %d",
                             l2IntfName, cObj->classQueue);
               exist = TRUE;
            }
         }
      }

      cmsObj_free((void **)&cObj);
   }

   return exist;
}

CmsRet rutQos_fillPolicerInfo_igd(const SINT32 instance, const UINT32 policerInfo)
{
    QMgmtPolicerObject *pObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;
    
    if (instance <= 0)
    {
        cmsLog_error("invalid instance=%d", instance);
        return CMSRET_INVALID_ARGUMENTS;
    }
    
    cmsLog_debug("policerUpdateIndex insance %d, policerInfo %d.", instance, policerInfo);
    /* the fullpath of the Policer table is InternetGatewayDevice.QueueManagement.Policer.{i}.
     * so we just need to push the instance number into the first position
     * of the instance id stack.
     */
    PUSH_INSTANCE_ID(&iidStack, instance);
    if ((ret = cmsObj_get(MDMOID_Q_MGMT_POLICER, &iidStack, 0, (void **) &pObj)) != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsObj_get <MDMOID_Q_MGMT_POLICER> returns error. ret=%d", ret);
        return ret;
    }
    
    pObj->X_BROADCOM_COM_PolicerInfo = policerInfo;
    
    if ((ret = cmsObj_set((void *)pObj, &iidStack)) != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsObj_set <MDMOID_Q_MGMT_POLICER> returns error. ret=%d", ret);	  
    }
    
    cmsObj_free((void **) &pObj);	
    return ret;
}

UBOOL8 rutQos_isAnotherClassRateLimitExist_igd(UINT32 excludeClsKey,
                                               const char *egressL2IntfName)
{
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   QMgmtClassificationObject *cObj = NULL;
   UBOOL8 exist=FALSE;

   cmsLog_debug("Entered: egressL2IntfName=%s exclude=%d", egressL2IntfName, excludeClsKey);

   while (!exist &&
          cmsObj_getNext(MDMOID_Q_MGMT_CLASSIFICATION, &iidStack, (void **) &cObj) == CMSRET_SUCCESS)
   {
      if (cObj->X_BROADCOM_COM_ClassKey != excludeClsKey &&
          cObj->X_BROADCOM_COM_ClassRate != QOS_RESULT_NO_CHANGE &&
          cObj->classificationEnable &&
          cObj->classQueue > 0)
      {
         CmsRet r2;
         char l2IntfName[CMS_IFNAME_LENGTH]={0};

         r2 = qdmQos_getQueueInfoByClassQueueLocked(cObj->classQueue,
                                             NULL, NULL, l2IntfName);
         if (r2 != CMSRET_SUCCESS)
         {
            cmsLog_error("Could not get QueueInfo on %d, ret=%d",
                          cObj->classQueue, r2);
         }
         else
         {
            if (cmsUtl_strcmp(egressL2IntfName, l2IntfName) == 0)
            {
               cmsLog_debug("Found exist l2IntfName %s at %d",
                             l2IntfName, cObj->classQueue);
               exist = TRUE;
            }
         }
      }

      cmsObj_free((void **)&cObj);
   }

   return exist;
}


/* Delete all the QoS classes associated with a layer 3 interface.
 */
CmsRet rutQos_qMgmtClassDelete_igd(const char *l3Ifcname)
{
   InstanceIdStack iidStack, iidStackPrev;
   _QMgmtClassificationObject *cObj = NULL;
   char   ifcname[CMS_IFNAME_LENGTH];
   CmsRet ret;

   cmsLog_debug("enter. ifcname=%s", l3Ifcname);

   INIT_INSTANCE_ID_STACK(&iidStack);
   iidStackPrev = iidStack;
   while ((ret = cmsObj_getNext(MDMOID_Q_MGMT_CLASSIFICATION, &iidStack, (void **)&cObj)) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(l3Ifcname, cObj->X_BROADCOM_COM_egressInterface) == 0)
      {
         MdmPathDescriptor pathDesc;

         /* delete this class object instance */
         pathDesc.oid = MDMOID_Q_MGMT_CLASSIFICATION;
         pathDesc.iidStack = iidStack;
         pathDesc.paramName[0] = '\0';
         if ((ret = cmsObj_deleteInstance(pathDesc.oid, &pathDesc.iidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsObj_deleteInstance error %d", ret);
            cmsObj_free((void **)&cObj);
            return ret;
         }

         /* since this instance has been deleted, we want to set the iidStack to
          * the previous instance, so that we can continue to do getNext.
          */
         iidStack = iidStackPrev;
      }
      else
      {
         ifcname[0] = '\0';

         if (cmsUtl_strcmp(cObj->classInterface, MDMVS_LOCAL) == 0 ||
             cmsUtl_strcmp(cObj->classInterface, MDMVS_LAN)   == 0 ||
             cmsUtl_strcmp(cObj->classInterface, MDMVS_WAN)   == 0)
         {
            cmsObj_free((void **)&cObj);
            /* save this iidStack in case we want to do a getNext from this instance */
            iidStackPrev = iidStack;
            continue;
         }

         /* find intfname from class interface full path */
         if ((ret = rut_fullPathToIntfname(cObj->classInterface, ifcname)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rut_fullPathToIntfname returns error. ret=%d", ret);
            cmsLog_error("classIntf=%s", cObj->classInterface);
            cmsObj_free((void **)&cObj);
            return ret;
         }

         if (cmsUtl_strcmp(l3Ifcname, ifcname) == 0)
         {
            MdmPathDescriptor pathDesc;

            /* delete this class object instance */
            pathDesc.oid = MDMOID_Q_MGMT_CLASSIFICATION;
            pathDesc.iidStack = iidStack;
            pathDesc.paramName[0] = '\0';
            if ((ret = cmsObj_deleteInstance(pathDesc.oid, &pathDesc.iidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("cmsObj_deleteInstance error %d", ret);
               cmsObj_free((void **)&cObj);
               return ret;
            }

            /* since this instance has been deleted, we want to set the iidStack to
             * the previous instance, so that we can continue to do getNext.
             */
            iidStack = iidStackPrev;
         }
      }
      cmsObj_free((void **)&cObj);

      /* save this iidStack in case we want to do a getNext from this instance */
      iidStackPrev = iidStack;
   }
   if (ret != CMSRET_NO_MORE_INSTANCES && ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_getNext <MDMOID_Q_MGMT_CLASSIFICATION> returns error. ret=%d", ret);
      return ret;
   }

   return CMSRET_SUCCESS;

}  /* End of rutQos_qMgmtClassDelete() */

/* Delete or unconfigure all the QoS classes associated with a queue instance.
 */
CmsRet rutQos_qMgmtClassOperation_igd(SINT32 queueInstance, UBOOL8 isRealDel)
{
   InstanceIdStack iidStack, iidStackPrev;
   _QMgmtClassificationObject *cObj = NULL;
   CmsRet ret;

   cmsLog_debug("Enter: instance=%d isRealDel=%d", queueInstance, isRealDel);

   INIT_INSTANCE_ID_STACK(&iidStack);
   iidStackPrev = iidStack;
   while ((ret = cmsObj_getNext(MDMOID_Q_MGMT_CLASSIFICATION, &iidStack, (void **)&cObj)) == CMSRET_SUCCESS)
   {
      if (cObj->classQueue == queueInstance)
      {
         if (isRealDel)
         {
            MdmPathDescriptor pathDesc;

            /* delete this class object instance */
            pathDesc.oid = MDMOID_Q_MGMT_CLASSIFICATION;
            pathDesc.iidStack = iidStack;
            pathDesc.paramName[0] = '\0';
            if ((ret = cmsObj_deleteInstance(pathDesc.oid, &pathDesc.iidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("cmsObj_deleteInstance error %d", ret);
               cmsObj_free((void **)&cObj);
               return ret;
            }

            /* since this instance has been deleted, we want to set the iidStack to
             * the previous instance, so that we can continue to do getNext.
             */
            iidStack = iidStackPrev;
         }
         else
         {
            /* just unconfig the class */
            if ((ret = rutQos_qMgmtClassConfig(QOS_COMMAND_UNCONFIG, cObj)) != CMSRET_SUCCESS)
            {
               cmsLog_error("rutQos_qMgmtClassConfig <QOS_COMMAND_UNCONFIG> returns error. ret=%d", ret);
               cmsObj_free((void **)&cObj);
               return ret;
            }
         }
      }
      cmsObj_free((void **)&cObj);

      /* save this iidStack in case we want to do a getNext from this instance */
      iidStackPrev = iidStack;
   }
   if (ret != CMSRET_NO_MORE_INSTANCES && ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_getNext <MDMOID_Q_MGMT_CLASSIFICATION> returns error. ret=%d", ret);
      return ret;
   }

   return CMSRET_SUCCESS;

}  /* End of rutQos_qMgmtClassOperation() */


CmsRet rutQos_fillClassKeyArray_igd(UINT32 *keyArray)
{
   InstanceIdStack iidStack;
   QMgmtClassificationObject *cObj = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   INIT_INSTANCE_ID_STACK(&iidStack);
   while ((ret = cmsObj_getNext(MDMOID_Q_MGMT_CLASSIFICATION, &iidStack, (void **)&cObj)) == CMSRET_SUCCESS)
   {
      if (cObj->X_BROADCOM_COM_ClassKey < 1 || cObj->X_BROADCOM_COM_ClassKey > QOS_CLS_MAX_ENTRY)
      {
         cmsLog_error("Found invalid clsKey %d", cObj->X_BROADCOM_COM_ClassKey);
         ret = CMSRET_INTERNAL_ERROR;
         cmsObj_free((void **)&cObj);
         break;
      }

      keyArray[cObj->X_BROADCOM_COM_ClassKey - 1] = 1;
      cmsObj_free((void **)&cObj);
   }

   if (ret == CMSRET_NO_MORE_INSTANCES)
   {
      ret = CMSRET_SUCCESS;
   }

   return ret;
}

#endif  /* DMP_QOS_1 */


CmsRet rutQos_getAvailableClsKey(UINT32 *clsKey)
{
   UINT32 key;
   UINT32 keyArray[QOS_CLS_MAX_ENTRY] = {0};
   CmsRet ret = CMSRET_SUCCESS;

   /* initialize the return class key to 0 */
   *clsKey = 0;
      
   /* find out which keys are in use, this is data model dependent */
   ret = rutQos_fillClassKeyArray(keyArray);
   if (ret == CMSRET_SUCCESS)
   {
      for (key = 0; key < QOS_CLS_MAX_ENTRY; key++)
      {
         cmsLog_debug("keyArray[%d]=%d", key, keyArray[key]);
      }

      for (key = 0; key < QOS_CLS_MAX_ENTRY; key++)
      {
         if (keyArray[key] == 0)
         {
            cmsLog_debug("found available clsKey=%d", key);
            *clsKey = key + 1;   /* class key starts at 1 */
            ret = CMSRET_SUCCESS;
            break;
         }
      }

      if (key >= QOS_CLS_MAX_ENTRY)
      {
         cmsLog_error("Classification key is not available");
      }
   }
   
   return ret;
   
}  /* End of rutQos_getAvailableClsKey() */


#endif  /* SUPPORT_QOS */
