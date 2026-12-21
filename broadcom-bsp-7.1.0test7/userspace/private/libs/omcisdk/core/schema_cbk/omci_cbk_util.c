/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:omcid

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
*      OMCI CRUD (Create, Read, Update, Delete) handler registry.
*      This file implements the registration and lookup mechanism for
*      object-specific CRUD handlers.
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_objectid.h"
#include "omci_cbk_util.h"
#include "omci_crud_api.h"
#include "omcilog_api.h"
#include "omcicust_defs.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void initCrudHandlers(void);


/* ---- Private Variables ------------------------------------------------- */

/*
 * Direct lookup table for CRUD handlers, index by (OID - MDMOID_G_988),
 * NULL entries use default handlers.
 * Note: Access is serialized by top-level OMCI MIB lock (see omcimib_wrap.h).
 */
static const OmciCrudHandlerEntry_t* CrudHandlerLookupTable[OMCI_MAX_OID -
  MDMOID_G_988 + 1] = {0};

/* Static handler entries - organized by ascending OID. */
static const OmciCrudHandlerEntry_t CrudHandlerEntries[] =
{
    {
        .oid = MDMOID_ONU_G,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)onuGObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU2_G,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)onu2GObject_get,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU3_G,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_SOFTWARE_IMAGE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_CARDHOLDER,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_CIRCUIT_PACK,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)circuitPackObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_POWER_SHEDDING,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_PORT_MAPPING_PACKAGE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_PROTECTION_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_EQPT_PROTECT_PROFILE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU_REMOTE_DEBUG,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)OnuRemoteDebugObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU_MFG_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_DYNAMIC_POWER_MGMT,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)dynamicPowerMgmtObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ONU_TIME_CONFIGURATION,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)onuTimeConfigObject_get,
        .updateFunc = (OmciCrudUpdateFunc)onuTimeConfigObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ANI_G,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)aniGObject_get,
        .updateFunc = (OmciCrudUpdateFunc)aniGObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_T_CONT,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)tContObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_GEM_PORT_NETWORK_CTP,
        .createFunc = (OmciCrudCreateFunc)gemPortNetworkCtpObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)gemPortNetworkCtpObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)gemPortNetworkCtpObject_delete
    },

    {
        .oid = MDMOID_GEM_INTERWORKING_TP,
        .createFunc = (OmciCrudCreateFunc)gemInterworkingTpObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)gemInterworkingTpObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)gemInterworkingTpObject_delete
    },

    {
        .oid = MDMOID_MULTICAST_GEM_INTERWORKING_TP,
        .createFunc = (OmciCrudCreateFunc)multicastGemInterworkingTpObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)multicastGemInterworkingTpObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)multicastGemInterworkingTpObject_delete
    },

    {
        .oid = MDMOID_GAL_ETHERNET_PROFILE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_GAL_ETHERNET_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)galEthernetPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_FEC_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)fecPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_X_GPON_TC_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)xGponTcPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_X_GPON_DS_MGMT_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)xGponDsMgmtPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_X_GPON_US_MGMT_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)xGponUsMgmtPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ENHANCED_FEC_PM_HD,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)enhancedFecPmHdObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ENHANCED_TC_PM_HD,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)enhancedTcPmHdObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ANI2_G,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_PRIORITY_QUEUE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)priorityQueueObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_TRAFFIC_SCHEDULER,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_TRAFFIC_DESCRIPTOR,
        .createFunc = (OmciCrudCreateFunc)trafficDescriptorObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)trafficDescriptorObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)trafficDescriptorObject_delete
    },

    {
        .oid = MDMOID_GEM_PORT_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)gemPortPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

#ifdef ENABLE_ME_GEM_PMHD_9844
    {
        .oid = MDMOID_GEM_PORT_PM_HISTORY_DATA9844,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)gemPortPmHistoryData9844Object_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },
#endif /* ENABLE_ME_GEM_PMHD_9844 */

    {
        .oid = MDMOID_ENERGY_CONSUMPTION_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)energyConsumptionPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE,
        .createFunc = (OmciCrudCreateFunc)macBridgeServiceProfileObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)macBridgeServiceProfileObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)macBridgeServiceProfileObject_delete
    },

    {
        .oid = MDMOID_MAC_BRIDGE_CONFIG_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)macBridgePmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
        .createFunc = (OmciCrudCreateFunc)macBridgePortConfigDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)macBridgePortConfigDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)macBridgePortConfigDataObject_delete
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_DESIGNATION_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_FILTER_TABLE_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_FILTER_PRE_ASSIGN_TABLE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_BRIDGE_TABLE_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)macBridgePortPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_MAPPER_SERVICE_PROFILE,
        .createFunc = (OmciCrudCreateFunc)mapperServiceProfileObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)mapperServiceProfileObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)mapperServiceProfileObject_delete
    },

    {
        .oid = MDMOID_VLAN_TAGGING_FILTER_DATA,
        .createFunc = (OmciCrudCreateFunc)vlanTaggingFilterDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)vlanTaggingFilterDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)vlanTaggingFilterDataObject_delete
    },

    {
        .oid = MDMOID_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
        .createFunc = (OmciCrudCreateFunc)vlanTaggingOperationConfigurationDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)vlanTaggingOperationConfigurationDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)vlanTaggingOperationConfigurationDataObject_delete
    },

    {
        .oid = MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA,
        .createFunc = (OmciCrudCreateFunc)extendedVlanTaggingOperationConfigurationDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)extendedVlanTaggingOperationConfigurationDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)extendedVlanTaggingOperationConfigurationDataObject_delete
    },

    {
        .oid = MDMOID_MULTICAST_OPERATIONS_PROFILE,
        .createFunc = (OmciCrudCreateFunc)multicastOperationsProfileObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)multicastOperationsProfileObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)dynamicAccessControlListTableObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)dynamicAccessControlListTableObject_delete
    },

    {
        .oid = MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO,
        .createFunc = (OmciCrudCreateFunc)multicastSubscriberConfigInfoObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)multicastSubscriberConfigInfoObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_MULTICAST_SUBSCRIBER_MONITOR,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)multicastSubscriberMonitorObject_get,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_UPSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)upstreamEthernetFramePmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_DOWNSTREAM_ETHERNET_FRAME_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)downstreamEthernetFramePmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ETHERNET_FRAME_EXTENDED_PM,
        .createFunc = (OmciCrudCreateFunc)extPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ethernetFrameExtendedPMObject_get,
        .updateFunc = (OmciCrudUpdateFunc)extPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)extPmHdObject_delete
    },

    {
        .oid = MDMOID_MAC_BRIDGE_PORT_ICMPV6_PROCESS_PREASSIGN_TABLE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT,
        .createFunc = (OmciCrudCreateFunc)extPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ethernetFrameExtendedPM64BitObject_get,
        .updateFunc = (OmciCrudUpdateFunc)extPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)extPmHdObject_delete
    },

    {
        .oid = MDMOID_IP_HOST_CONFIG_DATA,
        .createFunc = (OmciCrudCreateFunc)ipHostConfigDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)ipHostConfigDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)ipHostConfigDataObject_delete
    },

    {
        .oid = MDMOID_IP_HOST_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ipHostPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_TCP_UDP_CONFIG_DATA,
        .createFunc = (OmciCrudCreateFunc)tcpUdpConfigDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)tcpUdpConfigDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)tcpUdpConfigDataObject_delete
    },

    {
        .oid = MDMOID_IPV6_HOST_CONFIG_DATA,
        .createFunc = (OmciCrudCreateFunc)ipv6HostConfigDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)ipv6HostConfigDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)ipv6HostConfigDataObject_delete
    },

    {
        .oid = MDMOID_PPTP_ETHERNET_UNI,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)pptpEthernetUniObject_get,
        .updateFunc = (OmciCrudUpdateFunc)pptpEthernetUniObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)pptpEthernetUniObject_delete
    },

#ifdef ENABLE_ME_8021X_PORT_AUTH
    {
        .oid = MDMOID_DOT1_X_PORT_EXTENSION_PACKAGE,
        .createFunc = NULL,
        .readFunc = (OmciCrudReadFunc)dot1XPortExtensionPackageObject_get,
        .updateFunc = (OmciCrudUpdateFunc)dot1XPortExtensionPackageObject_set,
        .deleteFunc = NULL
    },
#endif /* ENABLE_ME_8021X_PORT_AUTH */

    {
        .oid = MDMOID_ETHERNET_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ethernetPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ETHERNET_PM_HISTORY_DATA2,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ethernetPmHistoryData2Object_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_ETHERNET_PM_HISTORY_DATA3,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)ethernetPmHistoryData3Object_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

    {
        .oid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT,
        .createFunc = (OmciCrudCreateFunc)virtualEthernetInterfacePointObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)virtualEthernetInterfacePointObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)virtualEthernetInterfacePointObject_delete
    },

#ifdef DMP_X_ITU_ORG_VOICE_1
    {
        .oid = MDMOID_PPTP_POTS_UNI,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)pptpPotsUniObject_set,
        .deleteFunc = NULL
    },

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    {
        .oid = MDMOID_SIP_USER_DATA,
        .createFunc = (OmciCrudCreateFunc)sipUserDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)sipUserDataObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)sipUserDataObject_delete
    },

    {
        .oid = MDMOID_SIP_AGENT_CONFIG_DATA,
        .createFunc = (OmciCrudCreateFunc)sipAgentConfigDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)sipAgentConfigDataObject_set,
        .deleteFunc = NULL
    },
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

    {
        .oid = MDMOID_VO_IP_VOICE_CTP,
        .createFunc = (OmciCrudCreateFunc)voIpVoiceCtpObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)voIpVoiceCtpObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)voIpVoiceCtpObject_delete
    },

    {
        .oid = MDMOID_VO_IP_MEDIA_PROFILE,
        .createFunc = (OmciCrudCreateFunc)voIpMediaProfileObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)voIpMediaProfileObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_VOICE_SERVICE_PROFILE,
        .createFunc = (OmciCrudCreateFunc)voiceServiceObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)voiceServiceObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_RTP_PROFILE_DATA,
        .createFunc = (OmciCrudCreateFunc)rtpProfileDataObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)rtpProfileDataObject_set,
        .deleteFunc = NULL
    },

#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
    {
        .oid = MDMOID_VO_IP_APP_SERVICE_PROFILE,
        .createFunc = (OmciCrudCreateFunc)voIpAppServiceProfileObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)voIpAppServiceProfileObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_VOICE_FEATURE_ACCESS_CODES,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_NETWORK_DIAL_PLAN_TABLE,
        .createFunc = (OmciCrudCreateFunc)networkDialPlanTableObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)networkDialPlanTableObject_set,
        .deleteFunc = NULL
    },
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

    {
        .oid = MDMOID_VO_IP_LINE_STATUS,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_CALL_CONTROL_PM_HISTORY_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_RTP_PM_HISTORY_DATA,
        .createFunc = (OmciCrudCreateFunc)classicPmHdObject_create,
        .readFunc = (OmciCrudReadFunc)rtpPmHistoryDataObject_get,
        .updateFunc = (OmciCrudUpdateFunc)classicPmHdObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)classicPmHdObject_delete
    },

#ifdef DMP_X_ITU_ORG_VOICE_MGC_1
    {
        .oid = MDMOID_MGC_CONFIG_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },
#endif /* DMP_X_ITU_ORG_VOICE_MGC_1 */

    {
        .oid = MDMOID_VO_IP_CONFIG_DATA,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)voIpConfigDataObject_set,
        .deleteFunc = NULL
    },

#ifdef DMP_X_ITU_ORG_VOICE_MGC_1
    {
        .oid = MDMOID_MGC_CONFIG_PORTAL,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },
#endif /* DMP_X_ITU_ORG_VOICE_MGC_1 */
#endif /* DMP_X_ITU_ORG_VOICE_1 */

    {
        .oid = MDMOID_UNI_G,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)uniGObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_OLT_G,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)oltGObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_NETWORK_ADDRESS,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_AUTHENTICATION_SECURITY_METHOD,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_LARGE_STRING,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_THRESHOLD_DATA1,
        .createFunc = (OmciCrudCreateFunc)cmnPmThrObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)cmnPmThrObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)cmnPmThrObject_delete
    },

    {
        .oid = MDMOID_THRESHOLD_DATA2,
        .createFunc = (OmciCrudCreateFunc)cmnPmThrObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)cmnPmThrObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)cmnPmThrObject_delete
    },

    {
        .oid = MDMOID_GENERAL_PURPOSE_BUFFER,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_GENERIC_STATUS_PORTAL,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = NULL,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_TR069_MANAGEMENT_SERVER,
        .createFunc = (OmciCrudCreateFunc)tr069ManagementServerObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)tr069ManagementServerObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)tr069ManagementServerObject_delete
    },

    {
        .oid = MDMOID_THRESHOLD_DATA64_BIT,
        .createFunc = (OmciCrudCreateFunc)cmnPmThrObject_create,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)cmnPmThrObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)cmnPmThrObject_delete
    },

    {
        .oid = MDMOID_ESC,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)eSCObject_set,
        .deleteFunc = NULL
    },

    {
        .oid = MDMOID_BROADCAST_KEY_TABLE,
        .createFunc = NULL,
        .readFunc = NULL,
        .updateFunc = (OmciCrudUpdateFunc)broadcastKeyTableObject_set,
        .deleteFunc = (OmciCrudDeleteFunc)broadcastKeyTableObject_delete
    }
};

static const UINT32 CrudHandlerEntryCount = sizeof(CrudHandlerEntries) /
  sizeof(CrudHandlerEntries[0]);
static UBOOL8 CrudHandlersInitialized = FALSE;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  initCrudHandlers
*  PURPOSE:   Initialize CRUD handlers.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initCrudHandlers(void)
{
    UINT32 i;
    const OmciCrudHandlerEntry_t *entryP;

    if (CrudHandlersInitialized)
    {
        return;
    }

    /* Initialize lookup table with NULLs. */
    for (i = 0; i <= (OMCI_MAX_OID - MDMOID_G_988); i++)
    {
        CrudHandlerLookupTable[i] = NULL;
    }

    /* Populate lookup table with registered handlers. */
    for (i = 0; i < CrudHandlerEntryCount; i++)
    {
        entryP = &CrudHandlerEntries[i];
        if ((entryP->oid >= MDMOID_G_988) && (entryP->oid <= OMCI_MAX_OID))
        {
            if (CrudHandlerLookupTable[entryP->oid - MDMOID_G_988] != NULL)
            {
                omciLog_error("Duplicate CRUD handler entry for OID %u",
                  entryP->oid);
            }

            CrudHandlerLookupTable[entryP->oid - MDMOID_G_988] = entryP;
        }
        else
        {
            omciLog_error("CRUD handler OID %u out of range [%u, %u]",
              entryP->oid, MDMOID_G_988, OMCI_MAX_OID);
        }
    }

    CrudHandlersInitialized = TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getCrudHandler
*  PURPOSE:   Get CRUD handler for a specific object and operation.
*  PARAMETERS:
*      oid - object id.
*      operation - CRUD operation type.
*  RETURNS:
*      Function pointer or NULL if not found (use default).
*  NOTES:
*      None.
*****************************************************************************/
void* omciUtl_getCrudHandler(UINT16 oid, OmciObjectAction operation)
{
    const OmciCrudHandlerEntry_t *entryP = NULL;

    if (!CrudHandlersInitialized)
    {
        initCrudHandlers();
    }

    if ((oid < MDMOID_G_988) || (oid > OMCI_MAX_OID))
    {
        return NULL;
    }

    entryP = CrudHandlerLookupTable[oid - MDMOID_G_988];
    if (entryP == NULL)
    {
        return NULL;
    }

    switch (operation)
    {
        case OMCI_ACTION_CREATE:
            return (void*)entryP->createFunc;
        case OMCI_ACTION_GET:
            return (void*)entryP->readFunc;
        case OMCI_ACTION_EDIT:
            return (void*)entryP->updateFunc;
        case OMCI_ACTION_DELETE:
            return (void*)entryP->deleteFunc;
        default:
            return NULL;
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_isCrudHandlerExisted
*  PURPOSE:   Check if an object has any registered CRUD handlers
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      TRUE if object has registered handlers, FALSE otherwise
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciUtl_isCrudHandlerExisted(UINT16 oid)
{
    if (!CrudHandlersInitialized)
    {
        initCrudHandlers();
    }

    if ((oid < MDMOID_G_988) || (oid > OMCI_MAX_OID))
    {
        return FALSE;
    }

    return (CrudHandlerLookupTable[oid - MDMOID_G_988] != NULL);
}

