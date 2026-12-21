/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI ME CRUD (Create, Read, Update, Delete) handlers API.
*      These functions are registered via the CRUD handler registry.
*
*****************************************************************************/

#ifndef _OMCI_CRUD_API_H_
#define _OMCI_CRUD_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omciobj_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

/*
 * Extract meId from object structure for UPDATE operations
 * (newObjP/currObjP).
 */
#define getObjMeIdUpdateRetOnErr(newObjP, currObjP, meId) \
  do \
  { \
      if ((newObjP) != NULL) \
      { \
          (meId) = MEID(newObjP); \
      } \
      else if ((currObjP) != NULL) \
      { \
          (meId) = MEID(currObjP); \
      } \
      else \
      { \
          return CMSRET_INVALID_ARGUMENTS; \
      } \
  } while (0)

/*
 * Extract meId from object structure for single object operations
 * (CREATE/DELETE/GET).
 */
#define getObjMeIdRetOnErr(objP, meId) \
  do \
  { \
      if ((objP) != NULL) \
      { \
          (meId) = MEID(objP); \
      } \
      else \
      { \
          return CMSRET_INVALID_ARGUMENTS; \
      } \
  } while (0)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Common PM handlers. */

CmsRet classicPmHdObject_create(
  PmHdObjCmnHdr_t *objP);

CmsRet classicPmHdObject_set(
  PmHdObjCmnHdr_t *newObjP, PmHdObjCmnHdr_t *currObjP);

CmsRet classicPmHdObject_delete(
  PmHdObjCmnHdr_t *objP);

CmsRet extPmHdObject_create(
  EthFrameExtPmCmnHdr_t *objP);

CmsRet extPmHdObject_set(
  EthFrameExtPmCmnHdr_t *newObjP,
  EthFrameExtPmCmnHdr_t *currObjP);

CmsRet extPmHdObject_delete(
  EthFrameExtPmCmnHdr_t *objP);

CmsRet cmnPmThrObject_create(
  ThrDataCmnHdr_t *objP);

CmsRet cmnPmThrObject_set(
  ThrDataCmnHdr_t *newObjP,
  ThrDataCmnHdr_t *currObjP);

CmsRet cmnPmThrObject_delete(
  ThrDataCmnHdr_t *objP);

/* ME-specific Create/Update/Delete handlers. */

CmsRet trafficDescriptorObject_create(
  TrafficDescriptorObject *objP);

CmsRet trafficDescriptorObject_set(
  TrafficDescriptorObject *newObjP,
  TrafficDescriptorObject *currObjP);

CmsRet trafficDescriptorObject_delete(
  TrafficDescriptorObject *objP);

CmsRet priorityQueueObject_set(
  PriorityQueueObject *newObjP,
  PriorityQueueObject *currObjP);

CmsRet onuGObject_set(
  OnuGObject *newObjP,
  OnuGObject *currObjP);

CmsRet circuitPackObject_set(
  CircuitPackObject *newObjP,
  CircuitPackObject *currObjP);

CmsRet dynamicPowerMgmtObject_set(
  DynamicPowerMgmtObject *newObjP,
  DynamicPowerMgmtObject *currObjP);

CmsRet onuTimeConfigObject_get(
  OnuTimeConfigurationObject *objP);

CmsRet onuTimeConfigObject_set(
  OnuTimeConfigurationObject *newObjP,
  OnuTimeConfigurationObject *currObjP);

CmsRet aniGObject_set(
  AniGObject *newObjP,
  AniGObject *currObjP);

CmsRet tContObject_set(
  TContObject *newObjP,
  TContObject *currObjP);

CmsRet gemPortNetworkCtpObject_create(
  GemPortNetworkCtpObject *objP);

CmsRet gemPortNetworkCtpObject_set(
  GemPortNetworkCtpObject *newObjP,
  GemPortNetworkCtpObject *currObjP);

CmsRet gemPortNetworkCtpObject_delete(
  GemPortNetworkCtpObject *objP);

CmsRet gemInterworkingTpObject_create(
  GemInterworkingTpObject *objP);

CmsRet gemInterworkingTpObject_set(
  GemInterworkingTpObject *newObjP,
  GemInterworkingTpObject *currObjP);

CmsRet gemInterworkingTpObject_delete(
  GemInterworkingTpObject *objP);

CmsRet multicastGemInterworkingTpObject_create(
  MulticastGemInterworkingTpObject *objP);

CmsRet multicastGemInterworkingTpObject_set(
  MulticastGemInterworkingTpObject *newObjP,
  MulticastGemInterworkingTpObject *currObjP);

CmsRet multicastGemInterworkingTpObject_delete(
  MulticastGemInterworkingTpObject *objP);

CmsRet mapperServiceProfileObject_create(
  MapperServiceProfileObject *objP);

CmsRet mapperServiceProfileObject_set(
  MapperServiceProfileObject *newObjP,
  MapperServiceProfileObject *currObjP);

CmsRet mapperServiceProfileObject_delete(
  MapperServiceProfileObject *objP);

CmsRet macBridgeServiceProfileObject_create(
  MacBridgeServiceProfileObject *objP);

CmsRet macBridgeServiceProfileObject_set(
  MacBridgeServiceProfileObject *newObjP,
  MacBridgeServiceProfileObject *currObjP);

CmsRet macBridgeServiceProfileObject_delete(
  MacBridgeServiceProfileObject *objP);

CmsRet macBridgePortConfigDataObject_create(
  MacBridgePortConfigDataObject *objP);

CmsRet macBridgePortConfigDataObject_set(
  MacBridgePortConfigDataObject *newObjP,
  MacBridgePortConfigDataObject *currObjP);

CmsRet macBridgePortConfigDataObject_delete(
  MacBridgePortConfigDataObject *objP);

CmsRet vlanTaggingFilterDataObject_create(
  VlanTaggingFilterDataObject *objP);

CmsRet vlanTaggingFilterDataObject_set(
  VlanTaggingFilterDataObject *newObjP,
  VlanTaggingFilterDataObject *currObjP);

CmsRet vlanTaggingFilterDataObject_delete(
  VlanTaggingFilterDataObject *objP);

CmsRet vlanTaggingOperationConfigurationDataObject_create(
  VlanTaggingOperationConfigurationDataObject *objP);

CmsRet vlanTaggingOperationConfigurationDataObject_set(
  VlanTaggingOperationConfigurationDataObject *newObjP,
  VlanTaggingOperationConfigurationDataObject *currObjP);

CmsRet vlanTaggingOperationConfigurationDataObject_delete(
  VlanTaggingOperationConfigurationDataObject *objP);

CmsRet extendedVlanTaggingOperationConfigurationDataObject_create(
  ExtendedVlanTaggingOperationConfigurationDataObject *objP);

CmsRet extendedVlanTaggingOperationConfigurationDataObject_set(
  ExtendedVlanTaggingOperationConfigurationDataObject *newObjP,
  ExtendedVlanTaggingOperationConfigurationDataObject *currObjP);

CmsRet extendedVlanTaggingOperationConfigurationDataObject_delete(
  ExtendedVlanTaggingOperationConfigurationDataObject *objP);

CmsRet dot1XPortExtensionPackageObject_set(
  Dot1XPortExtensionPackageObject *newObjP,
  Dot1XPortExtensionPackageObject *currObjP);

CmsRet multicastOperationsProfileObject_create(
  MulticastOperationsProfileObject *objP);

CmsRet multicastOperationsProfileObject_set(
  MulticastOperationsProfileObject *newObjP,
  MulticastOperationsProfileObject *currObjP);

CmsRet dynamicAccessControlListTableObject_set(
  DynamicAccessControlListTableObject *newObjP,
  DynamicAccessControlListTableObject *currObjP);

CmsRet dynamicAccessControlListTableObject_delete(
  DynamicAccessControlListTableObject *objP);

CmsRet multicastSubscriberConfigInfoObject_create(
  MulticastSubscriberConfigInfoObject *objP);

CmsRet multicastSubscriberConfigInfoObject_set(
  MulticastSubscriberConfigInfoObject *newObjP,
  MulticastSubscriberConfigInfoObject *currObjP);

CmsRet ipHostConfigDataObject_create(
  IpHostConfigDataObject *objP);

CmsRet ipHostConfigDataObject_set(
  IpHostConfigDataObject *newObjP,
  IpHostConfigDataObject *currObjP);

CmsRet ipHostConfigDataObject_delete(
  IpHostConfigDataObject *objP);

CmsRet ipv6HostConfigDataObject_create(
  Ipv6HostConfigDataObject *objP);

CmsRet ipv6HostConfigDataObject_set(
  Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP);

CmsRet ipv6HostConfigDataObject_delete(
  Ipv6HostConfigDataObject *objP);

CmsRet tcpUdpConfigDataObject_create(
  TcpUdpConfigDataObject *objP);

CmsRet tcpUdpConfigDataObject_set(
  TcpUdpConfigDataObject *newObjP,
  TcpUdpConfigDataObject *currObjP);

CmsRet tcpUdpConfigDataObject_delete(
  TcpUdpConfigDataObject *objP);

CmsRet virtualEthernetInterfacePointObject_create(
  VirtualEthernetInterfacePointObject *objP);

CmsRet virtualEthernetInterfacePointObject_set(
  VirtualEthernetInterfacePointObject *newObjP,
  VirtualEthernetInterfacePointObject *currObjP);

CmsRet virtualEthernetInterfacePointObject_delete(
  VirtualEthernetInterfacePointObject *objP);

CmsRet pptpEthernetUniObject_set(
  PptpEthernetUniObject *newObjP,
  PptpEthernetUniObject *currObjP);

CmsRet pptpEthernetUniObject_delete(
  PptpEthernetUniObject *objP);

CmsRet uniGObject_set(
  UniGObject *newObjP,
  UniGObject *currObjP);

CmsRet oltGObject_set(
  OltGObject *newObjP,
  OltGObject *currObjP);

CmsRet OnuRemoteDebugObject_set(
  OnuRemoteDebugObject *newObjP,
  OnuRemoteDebugObject *currObjP);

CmsRet tr069ManagementServerObject_create(
  Tr069ManagementServerObject *objP);

CmsRet tr069ManagementServerObject_set(
  Tr069ManagementServerObject *newObjP,
  Tr069ManagementServerObject *currObjP);

CmsRet tr069ManagementServerObject_delete(
  Tr069ManagementServerObject *objP);

CmsRet eSCObject_set(
  ESCObject *newObjP,
  ESCObject *currObjP);

CmsRet broadcastKeyTableObject_set(
  BroadcastKeyTableObject *newObjP,
  BroadcastKeyTableObject *currObjP);

CmsRet broadcastKeyTableObject_delete(
  BroadcastKeyTableObject *objP);

CmsRet pptpPotsUniObject_set(
  PptpPotsUniObject *newObjP,
  PptpPotsUniObject *currObjP);

CmsRet sipUserDataObject_create(
  SipUserDataObject *objP);

CmsRet sipUserDataObject_set(
  SipUserDataObject *newObjP,
  SipUserDataObject *currObjP);

CmsRet sipUserDataObject_delete(
  SipUserDataObject *objP);

CmsRet sipAgentConfigDataObject_create(
  SipAgentConfigDataObject *objP);

CmsRet sipAgentConfigDataObject_set(
  SipAgentConfigDataObject *newObjP,
  SipAgentConfigDataObject *currObjP);

CmsRet voIpMediaProfileObject_create(
  VoIpMediaProfileObject *objP);

CmsRet voIpMediaProfileObject_set(
  VoIpMediaProfileObject *newObjP,
  VoIpMediaProfileObject *currObjP);

CmsRet voIpVoiceCtpObject_create(
  VoIpVoiceCtpObject *objP);

CmsRet voIpVoiceCtpObject_set(
  VoIpVoiceCtpObject *newObjP,
  VoIpVoiceCtpObject *currObjP);

CmsRet voIpVoiceCtpObject_delete(
  VoIpVoiceCtpObject *objP);

CmsRet voiceServiceObject_create(
  VoiceServiceProfileObject *objP);

CmsRet voiceServiceObject_set(
  VoiceServiceProfileObject *newObjP,
  VoiceServiceProfileObject *currObjP);

CmsRet rtpProfileDataObject_create(
  RtpProfileDataObject *objP);

CmsRet rtpProfileDataObject_set(
  RtpProfileDataObject *newObjP,
  RtpProfileDataObject *currObjP);

CmsRet voIpAppServiceProfileObject_create(
  VoIpAppServiceProfileObject *objP);

CmsRet voIpAppServiceProfileObject_set(
  VoIpAppServiceProfileObject *newObjP,
  VoIpAppServiceProfileObject *currObjP);

CmsRet networkDialPlanTableObject_create(
  NetworkDialPlanTableObject *objP);

CmsRet networkDialPlanTableObject_set(
  NetworkDialPlanTableObject *newObjP,
  NetworkDialPlanTableObject *currObjP);

CmsRet voIpConfigDataObject_set(
  VoIpConfigDataObject *newObjP,
  VoIpConfigDataObject *currObjP);

/* ME-specific Read handlers. */

CmsRet aniGObject_get(
  AniGObject *objP);

CmsRet gemPortPmHistoryDataObject_get(
  GemPortPmHistoryDataObject *objP);

CmsRet gemPortPmHistoryData9844Object_get(
  GemPortPmHistoryData9844Object *objP);

CmsRet galEthernetPmHistoryDataObject_get(
  GalEthernetPmHistoryDataObject *objP);

CmsRet fecPmHistoryDataObject_get(
  FecPmHistoryDataObject *objP);

CmsRet enhancedFecPmHdObject_get(
  EnhancedFecPmHdObject *objP);

CmsRet xGponTcPmHistoryDataObject_get(
  XGponTcPmHistoryDataObject *objP);

CmsRet enhancedTcPmHdObject_get(
  EnhancedTcPmHdObject *objP);

CmsRet xGponUsMgmtPmHistoryDataObject_get(
  XGponUsMgmtPmHistoryDataObject *objP);

CmsRet xGponDsMgmtPmHistoryDataObject_get(
  XGponDsMgmtPmHistoryDataObject *objP);

CmsRet energyConsumptionPmHistoryDataObject_get(
  EnergyConsumptionPmHistoryDataObject *objP);

CmsRet onu2GObject_get(
  Onu2GObject *objP);

CmsRet pptpEthernetUniObject_get(
  PptpEthernetUniObject *objP);

CmsRet ethernetPmHistoryDataObject_get(
  EthernetPmHistoryDataObject *objP);

CmsRet ethernetPmHistoryData2Object_get(
  EthernetPmHistoryData2Object *objP);

CmsRet ethernetPmHistoryData3Object_get(
  EthernetPmHistoryData3Object *objP);

CmsRet upstreamEthernetFramePmHistoryDataObject_get(
  UpstreamEthernetFramePmHistoryDataObject *objP);

CmsRet downstreamEthernetFramePmHistoryDataObject_get(
  DownstreamEthernetFramePmHistoryDataObject *objP);

CmsRet ethernetFrameExtendedPMObject_get(
  EthernetFrameExtendedPMObject *objP);

CmsRet ethernetFrameExtendedPM64BitObject_get(
  EthernetFrameExtendedPM64BitObject *objP);

CmsRet macBridgePmHistoryDataObject_get(
  MacBridgePmHistoryDataObject *objP);

CmsRet macBridgePortPmHistoryDataObject_get(
  MacBridgePortPmHistoryDataObject *objP);

CmsRet dot1XPortExtensionPackageObject_get(
  Dot1XPortExtensionPackageObject *objP);

CmsRet multicastSubscriberMonitorObject_get(
  MulticastSubscriberMonitorObject *objP);

CmsRet ipHostPmHistoryDataObject_get(
  IpHostPmHistoryDataObject *objP);

CmsRet rtpPmHistoryDataObject_get(
  RtpPmHistoryDataObject *objP);


#endif /* _OMCI_CRUD_API_H_ */

