/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2013:proprietary:standard
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 * $Change: 116460 $
 ***********************************************************************/

/*
 * IEEE1905 Message
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <linux/if_ether.h>
#include <wlioctl.h>
#include <bcmstdlib_s.h>
#include "ieee1905_timer.h"
#include "ieee1905_tlv.h"
#include "ieee1905_message.h"
#include "ieee1905_socket.h"
#include "ieee1905_datamodel_priv.h"
#include "ieee1905_interface.h"
#include "ieee1905_json.h"
#include "ieee1905_trace.h"
#include "ieee1905_wlcfg.h"
#include "ieee1905_security.h"
#include "ieee1905_flowmanager.h"
#include "ieee1905_glue.h"
#include "ieee1905_brutil.h"
#include "ieee1905_vendor.h"
#include "ieee1905_tlv_r3.h"

#define I5_TRACE_MODULE i5TraceMessage

typedef void i5MessageReceiveFnType(i5_message_type *pmsg);

void i5MessageTopologyDiscoveryReceive(i5_message_type *pmsg);
void i5MessageTopologyNotificationReceive(i5_message_type *pmsg);
void i5MessageTopologyQueryReceive(i5_message_type *pmsg);
void i5MessageTopologyResponseReceive(i5_message_type *pmsg);
void i5MessageVendorSpecificReceive(i5_message_type *pmsg);
void i5MessageLinkMetricQueryReceive(i5_message_type *pmsg);
void i5MessageLinkMetricResponseReceive(i5_message_type *pmsg);
void i5MessageApAutoconfigurationSearchReceive(i5_message_type *pmsg);
void i5MessageApAutoconfigurationResponseReceive(i5_message_type *pmsg);
void i5MessageApAutoconfigurationWscReceive(i5_message_type *pmsg);
void i5MessageApAutoconfigurationRenewReceive(i5_message_type *pmsg);
void i5MessagePushButtonEventNotificationReceive(i5_message_type *pmsg);
void i5MessagePushButtonJoinNotificationReceive(i5_message_type *pmsg);
void i5MessageHigherLayerQueryReceive(i5_message_type *pmsg);
void i5MessageHigherLayerResponseReceive(i5_message_type *pmsg);
void i5MessagePowerChangeRequestReceive(i5_message_type *pmsg);
void i5MessagePowerChangeResponseReceive(i5_message_type *pmsg);
void i5MessageGenericPhyTopologyResponseSend(i5_message_type *pmsg_req);
void i5MessageGenericPhyQueryReceive(i5_message_type *pmsg);
void i5MessageGenericPhyResponseReceive(i5_message_type *pmsg);

void i5MessageBridgeDiscoverySend(i5_socket_type *psock);
void i5MessageTopologyResponseSend(i5_message_type *pmsg_req);
//void i5MessageVendorSpecificSend(i5_socket_type *psock);
void i5MessageLinkMetricQuerySend(i5_socket_type *psock, unsigned char const * destAddr,
                                  unsigned char specifyNeighbor, unsigned char const * neighbor);
void i5MessagePushButtonEventNotificationSend();

void i5MessageTopologyQueryTimeout(void *arg);

void i5MessageGetVendorSpecificTlv(i5_message_type *pmsg, i5_message_type **vendorSpecMsg);
void i5MessageAddVendorSpecificTlv(i5_message_type *pmsg, i5_message_type *vendorSpecMsg);
/* Timeout to resend the message */
static void i5MessageRetryTimeout(void *arg);

#ifdef MULTIAP
void i5Message1905AckReceive(i5_message_type *pmsg);
void i5MessageAPCapabilityQueryReceive(i5_message_type *pmsg);

void i5MessageAllAPCapabilityReportReceive(i5_message_type *pmsg, bool early);
void i5MessageAPCapabilityReportReceive(i5_message_type *pmsg);
void i5MessageEarlyAPCapabilityReportReceive(i5_message_type *pmsg);

void i5MessageMultiAPPolicyConfigReceive(i5_message_type *pmsg);
void i5MessageClientCapabilityQueryReceive(i5_message_type *pmsg);
void i5MessageClientCapabilityReportReceive(i5_message_type *pmsg);
void i5MessageClientSteeringRequestReceive(i5_message_type *pmsg);
void i5MessageClientSteeringBTMReportReceive(i5_message_type *pmsg);
void i5MessageClientAssociationControlRequestReceive(i5_message_type *pmsg);
void i5MessageSteeringCompletedReceive(i5_message_type *pmsg);
void i5MessageHigherLayerDataReceive(i5_message_type *pmsg);
void i5MessageChannelPreferenceQueryReceive(i5_message_type *pmsg);
void i5MessageChannelPreferenceReportReceive(i5_message_type *pmsg);
void i5MessageChannelSelectionRequestReceive(i5_message_type *pmsg);
void i5MessageChannelSelectionResponseReceive(i5_message_type *pmsg);
void i5MessageOperatingChannelReportReceive(i5_message_type *pmsg_req);
void i5MessageUnsupportedCommonReceive(i5_message_type *pmsg);
void i5MessageAPMetricsQueryReceive(i5_message_type *pmsg);
void i5MessageAPMetricsResponseReceive(i5_message_type *pmsg);
void i5MessageAssociatedSTALinkMetricsQueryReceive(i5_message_type *pmsg);
void i5MessageAssociatedSTALinkMetricsResponseReceive(i5_message_type *pmsg);
void i5MessageUnAssociatedSTALinkMetricsQueryReceive(i5_message_type *pmsg);
void i5MessageUnAssociatedSTALinkMetricsResponseReceive(i5_message_type *pmsg);
void i5MessageBeaconMetricsQueryReceive(i5_message_type *pmsg);
void i5MessageBeaconMetricsResponseReceive(i5_message_type *pmsg);
void i5MessageBackhaulSteeringRequestReceive(i5_message_type *pmsg);
void i5MessageBackhaulSteeringResponseReceive(i5_message_type *pmsg);
void i5MessageCombinedInfrastructureMetricsReceive(i5_message_type *pmsg);
int i5MessagSendUnAssociatedSTALinkMetricsQueryAck(i5_message_type *pmsg_req,
  ieee1905_unassoc_sta_link_metric_query *query);
#ifdef MULTIAP_PLUGFEST
static void i5MessagRSSIBasedSteering();
#endif /* MULTIAP_PLUGFEST */
void i5MessageChannelScanRequestReceive(i5_message_type *pmsg);
void i5MessageChannelScanReportReceive(i5_message_type *pmsg);
void i5MessageAssociationStatusNotificationReceive(i5_message_type *pmsg);
/* Receive Tunneled Msg */
void i5MessageTunneledMessageReceive(i5_message_type *pmsg);
/* Received Client Disassociation Stats Message */
void i5MessageClientDisassociationStatsReceive(i5_message_type *pmsg);
/* Receive CAC request message at agent */
void i5MessageCACRequestReceive(i5_message_type *pmsg);
/* Received Failed Connection Message */
void i5MessageFailedConnectionMessageReceive(i5_message_type *pmsg);
/* Receive CAC terminate message at agent */
void i5MessageCACTerminationRecieve(i5_message_type *pmsg);
/* Receive Backhaul STA Capability Query message at agent */
void i5MessageBackhaulSTACapabilityQueryReceive(i5_message_type *pmsg);
/* Receive Backhaul STA Capability Report message at controller */
void i5MessageBackhaulSTACapabilityReportReceive(i5_message_type *pmsg);
/* Receive Service Prioritization Request Message */
void i5MessageServicePrioritizationRequestReceive(i5_message_type *pmsg);
/* Receive QoS Management Notification Message */
void i5MessageQoSManagementNotificationReceive(i5_message_type *pmsg);
/* Receive Error Response Message */
void i5MessageErrorResponseReceive(i5_message_type *pmsg);

extern void i5MessageBSSConfigurationResultReceive(i5_message_type *pmsg);
extern void i5MessageBSSConfigurationResponseReceive(i5_message_type *pmsg);
extern void i5MessageDPPCCEIndicationReceive(i5_message_type *pmsg);
extern void i5MessageChirpNotificationReceive(i5_message_type *pmsg);
extern void i5Message1905EncapEAPOLReceive(i5_message_type *pmsg);
extern void i5MessageProxiedEncapDPPReceive(i5_message_type *pmsg);
extern void i5MessageDirectEncapDPPReceive(i5_message_type *pmsg);
extern void i5MessageBSSConfigurationRequestReceive(i5_message_type *pmsg);
extern void i5MessageAgentListReceive(i5_message_type *pmsg);
extern void i5MessageReconfigurationTriggerReceive(i5_message_type *pmsg);
extern void i5MessageAPMLDConfigurationRequestReceive(i5_message_type *pmsg);
extern void i5MessageAPMLDConfigurationResponseReceive(i5_message_type *pmsg);
extern void i5MessagebSTAMLDConfigurationRequestReceive(i5_message_type *pmsg);
extern void i5MessagebSTAMLDConfigurationResponseReceive(i5_message_type *pmsg);
extern void i5MessageAvailableSpectrumInquiryReceive(i5_message_type *pmsg);
extern void i5MessageOperatingChannelChangeNotificationReceive(i5_message_type *pmsg);
extern void i5MessageOperatingChannelQueryReceive(i5_message_type *pmsg);
extern void i5MessageBSSConfigurationExtendedRequestReceive(i5_message_type *pmsg);
extern void i5MessageBSSConfigurationExtendedReportReceive(i5_message_type *pmsg);

static bool i5MessageEncryptionRequired(i5_message_type *pmsg, i5_dm_device_type *pdevice);
static bool i5MessageIsMulticast(i5_message_type *pmsg);
#endif /* MULTIAP */

typedef struct i5_message_rceive_types {
	i5MessageReceiveFnType *receiveFn;
	i5_message_types_t messageType;
  char i5MessageNames[50];
} i5_message_rceive_types_t;

static i5_message_rceive_types_t i5_message_process[] = {
  {i5MessageTopologyDiscoveryReceive, i5MessageTopologyDiscoveryValue, "Topology Discovery"},
  {i5MessageTopologyNotificationReceive, i5MessageTopologyNotificationValue, "Topology Notification"},
  {i5MessageTopologyQueryReceive, i5MessageTopologyQueryValue, "Topology Query"},
  {i5MessageTopologyResponseReceive, i5MessageTopologyResponseValue, "Topology Response"},
  {i5MessageVendorSpecificReceive, i5MessageVendorSpecificValue, "Vendor Specific"},
  {i5MessageLinkMetricQueryReceive, i5MessageLinkMetricQueryValue, "Link Metric Query"},
  {i5MessageLinkMetricResponseReceive, i5MessageLinkMetricResponseValue, "Link Metric Response"},
  {i5MessageApAutoconfigurationSearchReceive, i5MessageApAutoconfigurationSearchValue, "ApAutoconfig Search"},
  {i5MessageApAutoconfigurationResponseReceive, i5MessageApAutoconfigurationResponseValue, "ApAutoconfig Response"},
  {i5MessageApAutoconfigurationWscReceive, i5MessageApAutoconfigurationWscValue, "ApAutoconfig Wsc"},
  {i5MessageApAutoconfigurationRenewReceive, i5MessageApAutoconfigurationRenewValue, "ApAutoconfig Renew"},
  {i5MessagePushButtonEventNotificationReceive, i5MessagePushButtonEventNotificationValue, "Push Button Event"},
  {i5MessagePushButtonJoinNotificationReceive, i5MessagePushButtonJoinNotificationValue, "Push Button Join"},
  {i5MessageHigherLayerQueryReceive, i5MessageHigherLayerQueryValue, "Higher Layer Query"},
  {i5MessageHigherLayerResponseReceive, i5MessageHigherLayerResponseValue, "Higher Layer Response"},
  {i5MessagePowerChangeRequestReceive, i5MessagePowerChangeRequestValue, "Power Change Request"},
  {i5MessagePowerChangeResponseReceive, i5MessagePowerChangeResponseValue, "Power Change Response"},
  {i5MessageGenericPhyQueryReceive, i5MessageGenericPhyQueryValue, "Generic PHY Query"},
  {i5MessageGenericPhyResponseReceive, i5MessageGenericPhyResponseValue, "Generic Phy Response"},
#ifdef MULTIAP
  {i5Message1905AckReceive, i5Message1905AckValue, "Acknowledgement"},
  {i5MessageAPCapabilityQueryReceive, i5MessageAPCapabilityQueryValue, "AP Capability Query"},
  {i5MessageAPCapabilityReportReceive, i5MessageAPCapabilityReportValue, "AP Capability Report"},
  {i5MessageMultiAPPolicyConfigReceive, i5MessageMultiAPPolicyConfigRequestValue, "MultiAP Policy Config Request"},
  {i5MessageChannelPreferenceQueryReceive, i5MessageChannelPreferenceQueryValue, "Channel Preference Query"},
  {i5MessageChannelPreferenceReportReceive, i5MessageChannelPreferenceReportValue, "Channel Preference Report"},
  {i5MessageChannelSelectionRequestReceive, i5MessageChannelSelectionRequestValue, "Channel Selection Request"},
  {i5MessageChannelSelectionResponseReceive, i5MessageChannelSelectionResponseValue, "Channel Selection Response"},
  {i5MessageOperatingChannelReportReceive, i5MessageOperatingChannelReportValue, "Operating Channel Report"},
  {i5MessageClientCapabilityQueryReceive, i5MessageClientCapabilityQueryValue, "Client Capability Query"},
  {i5MessageClientCapabilityReportReceive, i5MessageClientCapabilityReportValue, "Client Capability Report"},
  {i5MessageAPMetricsQueryReceive, i5MessageAPMetricsQueryValue, "AP Metrics Query"},
  {i5MessageAPMetricsResponseReceive, i5MessageAPMetricsResponseValue, "AP Metrics Response"},
  {i5MessageAssociatedSTALinkMetricsQueryReceive, i5MessageAssociatedSTALinkMetricsQueryValue, "Associated STA LinkMetrics Query"},
  {i5MessageAssociatedSTALinkMetricsResponseReceive, i5MessageAssociatedSTALinkMetricsResponseValue, "Associated STA LinkMetrics Response"},
  {i5MessageUnAssociatedSTALinkMetricsQueryReceive, i5MessageUnAssociatedSTALinkMetricsQueryValue, "UnAssociated STA LinkMetrics Query"},
  {i5MessageUnAssociatedSTALinkMetricsResponseReceive, i5MessageUnAssociatedSTALinkMetricsResponseValue, "UnAssociated STA LinkMetrics Response"},
  {i5MessageBeaconMetricsQueryReceive, i5MessageBeaconMetricsQueryValue, "Beacon Metrics Query"},
  {i5MessageBeaconMetricsResponseReceive, i5MessageBeaconMetricsResponseValue, "Beacon Metrics Response"},
  {i5MessageCombinedInfrastructureMetricsReceive, i5MessageCombinedInfrastructureMetricsValue, "Combined Infrastructure Metrics"},
  {i5MessageClientSteeringRequestReceive, i5MessageClientSteeringRequestValue, "Client Steering Request"},
  {i5MessageClientSteeringBTMReportReceive, i5MessageClientSteeringBTMReportValue, "Client Steering BTM Report"},
  {i5MessageClientAssociationControlRequestReceive, i5MessageClientAssociationControlRequestValue, "Client Association Control Request"},
  {i5MessageSteeringCompletedReceive, i5MessageSteeringCompletedValue, "Steering Completed"},
  {i5MessageHigherLayerDataReceive, i5MessageHigherLayerDataValue, "HigherLayer Data"},
  {i5MessageBackhaulSteeringRequestReceive, i5MessageBackhaulSteeringRequestValue, "Backhaul Steering Request"},
  {i5MessageBackhaulSteeringResponseReceive, i5MessageBackhaulSteeringResponseValue, "Backhaul Steering Response"},
  {i5MessageChannelScanRequestReceive, i5MessageChannelScanRequestValue, "Channel Scan Request"},
  {i5MessageChannelScanReportReceive, i5MessageChannelScanReportValue, "Channel Scan Report"},
  {i5MessageDPPCCEIndicationReceive, i5MessageDPPCCEIndicationValue, "DPP CCE Indication Message Receive"},
  {i5MessageCACRequestReceive, i5MessageCACRequestValue, "CAC request"},
  {i5MessageCACTerminationRecieve, i5MessageCACTerminationValue, "CAC terminate"},
  {i5MessageClientDisassociationStatsReceive, i5MessageClientDisassociationStatsValue, "Client Disassociation Stats Message Receive"},
  {i5MessageServicePrioritizationRequestReceive, i5MessageServicePrioritizationRequestValue, "Service Prioritization Request Message Receive"},
  {i5MessageErrorResponseReceive, i5MessageErrorResponseValue, "Error Response Message Message Receive"},
  {i5MessageAssociationStatusNotificationReceive, i5MessageAssociationStatusNotificationValue, "Association status Notification"},
  {i5MessageTunneledMessageReceive, i5MessageTunneledMessageValue, "Tunnel Message"},
  {i5MessageBackhaulSTACapabilityQueryReceive, i5MessageBackhaulSTACapabilityQueryValue, "Backhaul STA Capability Query"},
  {i5MessageBackhaulSTACapabilityReportReceive, i5MessageBackhaulSTACapabilityReportValue, "Backhaul STA Capability Report"},
  {i5MessageProxiedEncapDPPReceive, i5MessageProxiedEncapDPPValue, "Proxied Encap DPP Message"},
  {i5MessageDirectEncapDPPReceive, i5MessageDirectEncapDPPValue, "Direct Encap DPP Message"},
  {i5MessageReconfigurationTriggerReceive, i5MessageReconfigurationTriggerValue, "Reconfiguration Trigger Message"},
  {i5MessageBSSConfigurationRequestReceive, i5MessageBSSConfigurationRequestValue, "Bss Configuration Request Message"},
  {i5MessageBSSConfigurationResponseReceive, i5MessageBSSConfigurationResponseValue, "BSS Configuration Response Message"},
  {i5MessageBSSConfigurationResultReceive, i5MessageBSSConfigurationResultValue, "BSS Configuration Result Message"},
  {i5MessageChirpNotificationReceive, i5MessageChirpNotificationValue, "Chirp Notificationt Message"},
  {i5Message1905EncapEAPOLReceive, i5Message1905EncapEAPOLValue, "1905 Encap EAPOL Message"},
  {i5MessageDPPBootstrappingURINotificationReceive, i5MessageDPPBootstrappingURINotificationValue, "DPP Bootstrapping URI Notification Message"},
  {i5MessageFailedConnectionMessageReceive, i5MessageFailedConnectionMessageValue, "Failed Connection Message"},
  {i5MessageAgentListReceive, i5MessageAgentListValue, "Agent List Message"},
  {i5MessageQoSManagementNotificationReceive, i5MessageQoSManagementNotificationValue, "QoS Management Notification Message Receive"},
  {i5MessageEarlyAPCapabilityReportReceive, i5MessageEarlyAPCapabilityReportValue, "Early AP Capability Report"},
  {i5MessageAPMLDConfigurationRequestReceive, i5MessageAPMLDConfigurationRequestValue, "AP MLD Configuration Request"},
  {i5MessageAPMLDConfigurationResponseReceive, i5MessageAPMLDConfigurationResponseValue, "AP MLD Configuration Response"},
  {i5MessagebSTAMLDConfigurationRequestReceive, i5MessagebSTAMLDConfigurationRequestValue, "bSTA MLD Configuration Request"},
  {i5MessagebSTAMLDConfigurationResponseReceive, i5MessagebSTAMLDConfigurationResponseValue, "bSTA MLD Configuration Response"},
  {i5MessageAvailableSpectrumInquiryReceive, i5MessageAvailableSpectrumInquiryValue, "Available Spectrum Inquiry"},
  {i5MessageOperatingChannelChangeNotificationReceive, i5MessageOperatingChannelChangeNotificationValue, "Operating Channel Change Notification"},
  {i5MessageOperatingChannelQueryReceive, i5MessageOperatingChannelQueryValue, "Operating Channel Query"},
  {i5MessageBSSConfigurationExtendedRequestReceive, i5MessageBSSConfigurationExtendedRequestValue, "BSS Configuration Extended Request"},
  {i5MessageBSSConfigurationExtendedReportReceive, i5MessageBSSConfigurationExtendedReportValue, "BSS Configuration Extended Report"},
#endif /* MULTIAP */
};

enum {
  i5MessageApSentM1_no = 0,
  i5MessageApSentM1_yes = 1,
};

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

#ifdef MULTIAP
#define i5TlvIsEncryptedPayloadType(tlvType) ((tlvType) == i5TlvEncryptedPayloadType)
#endif /* MULTIAP */

#ifdef MULTIAP
extern void i5WlmGetAssociatedSTALinkMetric(i5_dm_device_type *pDeviceController,
  i5_dm_clients_type *pdmclient, ieee1905_ifr_metricrpt *metricrpt, ieee1905_vendor_data *vndr_data);
extern void i5WlmUpdateMAPMetrics(void *arg);
/* Send AP Metrics Response Message. All the BSSIDs and ifrMACs are stored in the linear array */
static void i5MessageAPMetricsResponseSend(i5_message_type *pmsg, unsigned char *bssids,
  unsigned char count, unsigned char *radio_macs, unsigned char radio_count);
extern void i5VendorInformMessageSend(const unsigned char *dst_al_mac, const void *pmsg,
  const i5_message_types_t message_type, const void *reserved);
extern void i5VendorInformMessageRecieve(void *pmsg, int message_type,
  unsigned char pre_or_post_cb, const unsigned char *src_al_mac);
#endif /* MULTIAP */

static char const * getI5MessageName( unsigned int type)
{
    int i = 0;

    for (i = 0; i < ARRAY_SIZE(i5_message_process); i++) {
      if (type == i5_message_process[i].messageType) {
        return (i5_message_process[i].i5MessageNames);
      }
    }

    return "Unknown Message";
}

static i5MessageReceiveFnType *getI5MessageReceiveFn(unsigned int type)
{
    int i = 0;

    for (i = 0; i < ARRAY_SIZE(i5_message_process); i++) {
      if (type == i5_message_process[i].messageType) {
        return (i5_message_process[i].receiveFn);
      }
    }

    return NULL;
}

unsigned char I5_MULTICAST_MAC[6] = {0x01, 0x80, 0xC2, 0x00, 0x00, 0x13};
unsigned char LLDP_MULTICAST_MAC[6] = {0x01, 0x80, 0xC2, 0x00, 0x00, 0x0E};

i5_message_type i5_message_list;

i5_message_type *i5MessageNew(void)
{
  i5_message_type *pmsg;

  if ((pmsg = (i5_message_type *)malloc(sizeof(i5_message_type))) == NULL) {
    printf("Malloc error\n");
    return NULL;
  }

  bzero(pmsg, sizeof(i5_message_type));
  i5LlItemAdd(NULL, &i5_message_list, pmsg);
  pmsg->ppkt = &pmsg->packet_list;

  return pmsg;
}

static void i5MessageDumpHeader(i5_packet_type *ppkt, i5_socket_type *psock, unsigned int ifindex,
  unsigned int dir)
{
  struct ethhdr          *pEthHdr;
  const char             *pMsgName;
  i5_message_header_type *phdr;
  struct timeval          tv;
  time_t                  nowtime;
  struct tm               nowtm;

  pEthHdr = (struct ethhdr *)&ppkt->pbuf[0];
  if (pEthHdr->h_proto == htons(LLDP_PROTO)) {
    pMsgName = "Bridge Discovery";
  }
  else {
   phdr = (i5_message_header_type *)&ppkt->pbuf[sizeof(struct ethhdr)];
   pMsgName = getI5MessageName(ntohs(phdr->message_type));
  }

  gettimeofday(&tv, NULL);

  nowtime = tv.tv_sec;
  localtime_r(&nowtime, &nowtm);
  i5TracePacket(dir, ifindex, "%02d:%02d:%02d.%03d %s %s: if:%s-" I5_MAC_DELIM_FMT "\n",
    nowtm.tm_hour, nowtm.tm_min, nowtm.tm_sec, (unsigned int)(tv.tv_usec/1000),
    ((dir == I5_MESSAGE_DIR_RX) ? "Received" : ((dir == I5_MESSAGE_DIR_TX) ? "Sent" : "Relayed")),
    pMsgName, psock->u.sll.ifname,  I5_MAC_PRM(psock->u.sll.mac_address));
}

static void i5MessageDumpTlvsHex(unsigned char *pbuf, unsigned int length, unsigned int ifindex,
  unsigned int dir, unsigned long addr_idx)
{
  int i;
  unsigned long addr, rem;
  unsigned char *curPtr;

  addr   = 0;
  curPtr = pbuf;
  while ( addr < length )
  {
    i5TracePacket(dir, ifindex, "%08lx  ", (addr + addr_idx));

    rem = ((length - addr) > 16) ? 16 : (length - addr);
    for (i = 0; i < 16; ++i) {
      if ( i < rem ) {
        i5TracePacket(dir, ifindex, "%02x ", curPtr[i]);
      }
      else {
        i5TracePacket(dir, ifindex, "   ");
      }
    }

    for (i = 0; i < rem; ++i) {
      if ( ( curPtr[i] < 32 ) || ( curPtr[i] > 126 ) ) {
        i5TracePacket (dir, ifindex, "%c", '.');
      }
      else {
        i5TracePacket(dir, ifindex, "%c", curPtr[i] );
      }
    }
    addr = addr + 16;
    curPtr = curPtr + 16;
    i5TracePacket(dir, ifindex, "\n");
  }
}

/* This will dump the pmsg when trace command 22 is enabled where the decrypted data will be in
 * decrypted_data variable in after recieving the IEEE1905 packet
 */
static void i5MessageDumpReceivedDecryptedHex(i5_message_type *pmsg, unsigned int dir,
  i5_socket_type *psock)
{
  unsigned int rem;
  unsigned char pkt[32];

  if ((i5TraceDecryptedPacketEnabled() == 0) || !pmsg->decrypted_data) {
    return;
  }

  i5MessageDumpHeader(pmsg->ppkt, psock, psock->u.sll.sa.sll_ifindex, dir);

  /* In hexdump we should dump 16 bytes of hex values and its character representation in a line.
   * If we dump only 22 bytes of header initially, it will dump first line properly but in the next
   * line it will dump only 6 bytes of hex values and its character representation. To avoid this
   * In a first call I am dumping 32 bytes(2 lines) and remaining in the next call.
   */
  memcpy(pkt, &pmsg->ppkt->pbuf[0], I5_MESSAGE_TLV_OFFSET);
  rem = (unsigned int)((pmsg->decrypted_data_len > (sizeof(pkt) - I5_MESSAGE_TLV_OFFSET)) ?
    (sizeof(pkt) - I5_MESSAGE_TLV_OFFSET) : pmsg->decrypted_data_len);
  memcpy(pkt + I5_MESSAGE_TLV_OFFSET, &pmsg->decrypted_data[0], rem);
  i5MessageDumpTlvsHex(&pkt[0], sizeof(pkt), psock->u.sll.sa.sll_ifindex, dir, 0);

  i5MessageDumpTlvsHex(&pmsg->decrypted_data[0] + rem,
    (pmsg->decrypted_data_len - rem), psock->u.sll.sa.sll_ifindex, dir, sizeof(pkt));
}

/* This will dump the pmsg when trace command 22 is enabled */
void i5MessageDumpUnencryptedHex(i5_packet_type *ppkt, unsigned int dir, i5_socket_type *psock)
{
  if (0 == i5TraceDecryptedPacketEnabled()) {
    return;
  }

  i5MessageDumpHeader(ppkt, psock, psock->u.sll.sa.sll_ifindex, dir);

  i5MessageDumpTlvsHex(&ppkt->pbuf[0], ppkt->length, psock->u.sll.sa.sll_ifindex, dir, 0);
}

/* This will dump the pmsg when trace command 21 is enabled */
static void i5MessageDumpHex(i5_packet_type *ppkt, unsigned int dir, i5_socket_type *psock)
{
  if (0 == i5TracePacketEnabled()) {
    return;
  }

  i5MessageDumpHeader(ppkt, psock, psock->u.sll.sa.sll_ifindex, dir);

  i5MessageDumpTlvsHex(&ppkt->pbuf[0], ppkt->length, psock->u.sll.sa.sll_ifindex, dir, 0);
}

void i5MessageFree(i5_message_type *pmsg)
{
  while (pmsg->packet_list.ll.next != NULL) {
    free(((i5_packet_type *)pmsg->packet_list.ll.next)->pbuf);
    i5LlItemFree(&pmsg->packet_list, pmsg->packet_list.ll.next);
  }

  /* Free jumbo TLV data if it exists */
  if (pmsg->jumbo_tlv_data) {
    free(pmsg->jumbo_tlv_data);
    pmsg->jumbo_tlv_data = NULL;
  }

  /* Free decrypted TLV's if it exists */
  if (pmsg->decrypted_data) {
    free(pmsg->decrypted_data);
    pmsg->decrypted_data = NULL;
  }

  i5LlItemFree(&i5_message_list, pmsg);
}

unsigned int i5MessageSendLinkQueries(void)
{
   i5_dm_device_type *currDevice = (i5_dm_device_type *)(i5_dm_network_topology.device_list.ll.next);
   unsigned int numQueriesSent = 0;

   i5Trace("\n");

   /* Update link metrics of local device first */
   i5WlmUpdateMAPMetrics(NULL);

   while(currDevice) {
     /* loop through all devices that aren't self */
     if (!i5DmDeviceIsSelf(currDevice->DeviceId)) {
       /* send a link query message */
       /* TBD - could have multiple bridge sockets */
       //i5_socket_type *bridgeSocket = i5SocketFindDevSocketByType(i5_socket_type_bridge_ll);
       if ( currDevice->psock ) {
         i5MessageLinkMetricQuerySend(currDevice->psock, currDevice->DeviceId, 0, NULL);
         numQueriesSent ++;
       }
     }
     currDevice = (i5_dm_device_type *)(currDevice->ll.next);
   }
   return numQueriesSent;
}

i5_message_type *i5MessageCreate(i5_socket_type *psock, unsigned char const *dst_addr, unsigned short proto)
{
  i5_message_type *pmsg;
  i5_packet_type *ppkt;
  struct ethhdr *peh;

  if ((pmsg = i5MessageNew()) == NULL) {
    return NULL;
  }

  if ((ppkt = i5PacketNew()) == NULL) {
    i5MessageFree(pmsg);
    return NULL;
  }

  i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
  pmsg->ppkt = ppkt;

  /* set the ethernet header */
  peh = (struct ethhdr *)ppkt->pbuf;
  eacopy(dst_addr, peh->h_dest);
  eacopy(i5_config.i5_mac_address, peh->h_source);
  peh->h_proto = htons(proto);
  ppkt->length = sizeof(struct ethhdr);
  pmsg->psock = psock;

  return pmsg;
}

void i5MessageReset(i5_message_type *pmsg)
{
  if (I5_IS_MSG_DECRYPTED(pmsg->flags)) {
    pmsg->decrypted_data_offset = 0;
    return;
  }

  pmsg->ppkt = pmsg->packet_list.ll.next;
  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
}

/* Move the offset to next packet's first data */
static i5_packet_type *i5MessageMoveOffsetToNextPkt(i5_message_type *pmsg)
{
  i5_packet_type *ppkt = pmsg->ppkt;

  pmsg->ppkt = (i5_packet_type *)ppkt->ll.next;
  ppkt = pmsg->ppkt;
  if (ppkt) {
    ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  }

  return ppkt;
}

void i5MessageMoveOffset(i5_message_type *pmsg, unsigned int length)
{
  i5_packet_type *ppkt = pmsg->ppkt;
  unsigned int num_of_bytes_rem = length;

  while (num_of_bytes_rem && ppkt) {
    if ((ppkt->offset + num_of_bytes_rem) >= ppkt->length) {
      num_of_bytes_rem -= (ppkt->length - ppkt->offset);
      ppkt = i5MessageMoveOffsetToNextPkt(pmsg);
    } else {
      ppkt->offset += num_of_bytes_rem;
      return;
    }
  }

  return;
}

int i5MessageGetNextTlvType(i5_message_type *pmsg)
{
  i5_packet_type *ppkt = pmsg->ppkt;

  if ((ppkt) && (ppkt->length >= ppkt->offset + sizeof(i5_tlv_t))) {
    i5_tlv_t *ptlv_header = (i5_tlv_t *)&ppkt->pbuf[ppkt->offset];
    return ptlv_header->type;
  }
  return 0;
}

#ifdef MULTIAP_PLUGFEST
/* Buffer the message type and its TLV type */
static void i5MessageBufferMessage(i5_message_type *pmsg, unsigned int type)
{
  i5_buffered_messages_t *buffered_message;
  i5_message_header_type *phdr;
  unsigned short message_type, message_identifier;

  if (!i5_config.buffer_message_types.count) {
    return;
  }

  /* Check whether we need to buffer this message type or not */
  phdr = (i5_message_header_type *)&pmsg->ppkt->pbuf[sizeof(struct ethhdr)];
  message_type = ntohs(phdr->message_type);
  message_identifier = ntohs(phdr->message_identifier);
  if (!i5DmFindMessageTypeInList(&i5_config.buffer_message_types, message_type)) {
    return;
  }

  /* Check whether message type is already added or not. If added directly add the TLV type to it
   * else add the message type and then TLV type.
   * This is done because, for every TLV extract this function gets called
   */
  buffered_message = i5DmFindBufferedMessageInList(&i5_config.buffered_messages,
    message_type, message_identifier);
  if (!buffered_message) {
    buffered_message = i5DmAddToBufferedMessageList(&i5_config.buffered_messages,
      message_type, message_identifier);
    if (!buffered_message) {
      return;
    }
  }

  i5DmAddToBufferedTLVTypesList(&buffered_message->tlvs_list, type);
}
#endif /* MULTIAP_PLUGFEST */

/* Exctract jumbo TLV. The TLV payload will be continued in the next fragments also */
int i5MessageExtractJumboTlv(i5_message_type *pmsg, i5_message_header_type *phdr, unsigned int type,
  unsigned int plength, unsigned char **ppvalue)
{
  unsigned int num_bytes_in_this_pkt, copied_bytes = 0, num_of_bytes_rem = plength;
  unsigned int offset;

  /* If it is the last fragment, then there wasn't enough data present to be read */
  if (phdr->last_fragment_indicator == 1) {
    /* The TLV *type* was found, but there weren't enough bytes in the packet */
    i5TraceError("TLV %s is found but there wenen't enough bytes(%u) in this packet\n",
      i5TlvGetTlvTypeString(type), plength);
    return -1;
  }

  /* Free jumbo TLV data if it got allocated while parsing previous TLV */
  if (pmsg->jumbo_tlv_data) {
    free(pmsg->jumbo_tlv_data);
  }

  /* While parsing any TLV we just give the pointer of the packet buffer if we found the
   * TLV. But if there is any jumbo TLV we cannot give the pointer because the data will
   * be in the next packet in the list also. So, we allocate memory and copy the data
   * here and give this pointer
   */
  pmsg->jumbo_tlv_data = (unsigned char*)malloc(num_of_bytes_rem);
  if (!pmsg->jumbo_tlv_data) {
    i5TraceDirPrint("Failed to allocate jumbo TLV data for %u bytes\n", num_of_bytes_rem);
    return -1;
  }

  /* Get the offset from where the TLV data starts(excluding TLV header) */
  offset = pmsg->ppkt->offset + sizeof(i5_tlv_t);

  /* Loop through all the fragments till we read all the data required for this TLV */
  while (1) {

    /* Number of bytes in this fragment */
    num_bytes_in_this_pkt = pmsg->ppkt->length - offset;

    /* If there is more data present in this fragment than the actual required, then we
     * have to read only the data required for this TLV
     */
    if (num_bytes_in_this_pkt > num_of_bytes_rem) {
      num_bytes_in_this_pkt = num_of_bytes_rem;
    }

    /* Copy the data from this fragment */
    memcpy(pmsg->jumbo_tlv_data + copied_bytes, &pmsg->ppkt->pbuf[offset],
      num_bytes_in_this_pkt);
    /* Update the number of bytes read */
    copied_bytes += num_bytes_in_this_pkt;
    /* Update number of bytes still remaining to be read */
    num_of_bytes_rem -= num_bytes_in_this_pkt;

    /* If the data is still pending to be read, move to the next packet in the list.
     * Else, give the data pointer to the caller and move the offset to the next TLV
     */
    if (num_of_bytes_rem) {
      /* Still data is pending and it will be there in the next fragment.
       * So, move to next packet
       */
      i5MessageMoveOffsetToNextPkt(pmsg);
    } else {
#ifdef MULTIAP_PLUGFEST
      i5MessageBufferMessage(pmsg, type);
#endif /* MULTIAP_PLUGFEST */
      *ppvalue = pmsg->jumbo_tlv_data;
      /* The TLV was found at full length. So move the offset to the starting of
       * the next TLV
       */
      i5MessageMoveOffset(pmsg, num_bytes_in_this_pkt);
      return 0;
    }

    /* All the fragments are done but still some more data to be read */
    if (!pmsg->ppkt) {
      i5TraceError("%s: ppkt is NULL but still %u bytes remaining to be read out "
        "of %u bytes\n", i5TlvGetTlvTypeString(type), num_of_bytes_rem, plength);
      return -1;
    }

    /* Next fragment offset will be to the beginning of the packet without TLV header */
    offset = pmsg->ppkt->offset;
  }
  return -1;
}

/*
 * Scan through the entire decrypted data, searching for the requested "type"
 * return  0 : found
 *        -1 : found type, could not extract value
 *        -2 : not found
 */
int i5MessageTlvExtractFromDecryptedData(i5_message_type *pmsg, unsigned int type,
  unsigned int *plength, unsigned char **ppvalue, char withReset)
{
  i5_tlv_t *ptlv_header;
  i5TraceInfo("Looking for type %d (%s)\n", type, i5TlvGetTlvTypeString(type));
  *plength = 0;
  *ppvalue = NULL;

  if (withReset == i5MessageTlvExtractWithReset) {
    pmsg->decrypted_data_offset = 0;
  }

  while (pmsg->decrypted_data_len >= pmsg->decrypted_data_offset + sizeof(i5_tlv_t)) {
    ptlv_header = (i5_tlv_t *)&pmsg->decrypted_data[pmsg->decrypted_data_offset];
    *plength = ntohs(ptlv_header->length);

    if (i5TlvIsEndOfMessageType(ptlv_header->type)) {
      return -2;
    }
    if (ptlv_header->type == type) {
      if (pmsg->decrypted_data_len >= (pmsg->decrypted_data_offset + sizeof(i5_tlv_t) + *plength)) {
#ifdef MULTIAP_PLUGFEST
        i5MessageBufferMessage(pmsg, type);
#endif /* MULTIAP_PLUGFEST */
        *ppvalue = &pmsg->decrypted_data[pmsg->decrypted_data_offset + sizeof(i5_tlv_t)];
        /* The TLV was found at full length */
        pmsg->decrypted_data_offset += sizeof(i5_tlv_t) + *plength;
        return 0;
      } else {
        /* The TLV *type* was found, but there weren't enough bytes in the packet */
        return -1;
      }
    }
    /* This was the wrong TLV, so move along */
    pmsg->decrypted_data_offset += sizeof(i5_tlv_t) + *plength;
  }
  /* We searched all the way through and didn't find the TLV */
  return -2;
}

/*
 * Scan through the entire message (all packets), searching for the requested "type"
 * return  0 : found
 *        -1 : found type, could not extract value
 *        -2 : not found
 */
int i5MessageTlvExtract(i5_message_type *pmsg, unsigned int type, unsigned int *plength, unsigned char **ppvalue, char withReset)
{
  i5_tlv_t *ptlv_header;
  i5TraceInfo("Looking for type %d (%s)\n", type, i5TlvGetTlvTypeString(type));
  *plength = 0;
  *ppvalue = NULL;

#ifdef MULTIAP
  /* If data is decrypted then look for TLV's there */
  if (I5_IS_MSG_DECRYPTED(pmsg->flags)) {
    return i5MessageTlvExtractFromDecryptedData(pmsg, type, plength, ppvalue, withReset);
  }
#endif /* MULTIAP */

  if (withReset == i5MessageTlvExtractWithReset) {
    i5MessageReset(pmsg);
  }

  while (pmsg->ppkt) {
    i5_message_header_type *phdr;

    phdr = (i5_message_header_type *)&pmsg->ppkt->pbuf[sizeof(struct ethhdr)];
    if (pmsg->ppkt->length >= pmsg->ppkt->offset + sizeof(i5_tlv_t)) {
      ptlv_header = (i5_tlv_t *)&pmsg->ppkt->pbuf[pmsg->ppkt->offset];
      *plength = ntohs(ptlv_header->length);

      /* Some R1 devices can send End of Message TLV in all the fragments. So to interop, check
       * the last fragment indicator as well
       */
      if ((phdr->last_fragment_indicator == 1) && (i5TlvIsEndOfMessageType(ptlv_header->type))) {
        return -2;
      }
      if (ptlv_header->type == type) {
        if (pmsg->ppkt->length >= (pmsg->ppkt->offset + sizeof(i5_tlv_t) + *plength)) {
          *ppvalue = &pmsg->ppkt->pbuf[pmsg->ppkt->offset + sizeof(i5_tlv_t)];
#ifdef MULTIAP_PLUGFEST
          i5MessageBufferMessage(pmsg, type);
#endif /* MULTIAP_PLUGFEST */
          /* The TLV was found at full length */
          i5MessageMoveOffset(pmsg, sizeof(i5_tlv_t) + *plength);
          return 0;
        } else {
          /* This is a jumbo TLV and the data will be continued in the next pkt also */
          return i5MessageExtractJumboTlv(pmsg, phdr, type, *plength, ppvalue);
        }
      }
      /* This was the wrong TLV, so move along */
      i5MessageMoveOffset(pmsg, sizeof(i5_tlv_t) + *plength);
    }
    else {
      /* There wasn't enough room in the packet for even a TLV header, so move the offset off the end of the packet */
      i5MessageMoveOffset(pmsg, sizeof(i5_tlv_t));
    }
  }
  /* We searched all the way through and didn't find the TLV */
  return -2;
}

int i5MessageAddFragment(i5_message_type *pmsg)
{
  i5_packet_type *ppkt;
  i5_message_header_type *phdr;

  if ((ppkt = i5PacketNew()) == NULL) {
    return -1;
  }

  memcpy(ppkt->pbuf, pmsg->ppkt->pbuf, sizeof(struct ethhdr) + sizeof(i5_message_header_type));
  ppkt->length = sizeof(struct ethhdr) + sizeof(i5_message_header_type);

  /* change last fragment indicator of previous packet */
  phdr = (i5_message_header_type *)&pmsg->ppkt->pbuf[sizeof(struct ethhdr)];
  phdr->last_fragment_indicator = 0;

  i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
  pmsg->ppkt = ppkt;

  phdr = (i5_message_header_type *)&ppkt->pbuf[sizeof(struct ethhdr)];
  phdr->fragment_identifier = ++pmsg->fragment_identifier_count;

  return 0;
}

int i5MessageGetPacketSpace(i5_message_type *pmsg, unsigned int *currPacketSpace, unsigned int *nextPacketSpace)
{
  if (NULL == pmsg) {
    return -1;
  }

  if (currPacketSpace) {
    *currPacketSpace = I5_PACKET_BUF_LEN - pmsg->ppkt->length;
  }
  if (nextPacketSpace) {
    *nextPacketSpace = I5_MESSAGE_MAX_TLV_SIZE; // Subtract ETH Header and start of 1905 packet
  }
  return 0;
}

/* Insert Jumbo TLV. If the message is too large to fit within an Ethernet frame, then multiple
 * CMDU fragments can be created. Each CMDU fragment may carry a partial payload of the original
 * CMDU, fragmented at an octet boundary.
 */
static int i5MessageInsertJumboTlv(i5_message_type *pmsg, unsigned char const *buf,
  unsigned int len)
{
  i5_packet_type *ppkt;
  unsigned int pkt_len_rem, num_of_bytes_rem = len, inserted_bytes = 0, this_fragment_sz;

  /* Remaining packet length in the current packet(Fragment) */
  pkt_len_rem = I5_PACKET_BUF_LEN - pmsg->ppkt->length;

  /* If it cannot fill a TLV header, then add a fragment */
  if (pkt_len_rem <= sizeof(i5_tlv_t)) {
    if (i5MessageAddFragment(pmsg) == -1) {
      i5TraceDirPrint("Failed to add a fragment while inserting TLV %d (%s)\n",
          (int)((i5_tlv_t *)buf)->type, i5TlvGetTlvTypeString(((i5_tlv_t *)buf)->type));
      return -1;
    }

    /* Update remaining packet length after adding a new fragment. It will be full packet length.
     * pmsg->ppkt points to new fragment now
     */
    pkt_len_rem = I5_PACKET_BUF_LEN - pmsg->ppkt->length;
  }

  /* insert data into different fragments till all the data is filled */
  while (num_of_bytes_rem) {

    /* number of bytes to be filled in this fragment */
    this_fragment_sz = (num_of_bytes_rem <= pkt_len_rem) ?
      num_of_bytes_rem : pkt_len_rem;

    /* Current packet */
    ppkt = pmsg->ppkt;

    /* Copy the data in this fragment */
    memcpy(&ppkt->pbuf[ppkt->length], buf + inserted_bytes, this_fragment_sz);
    /* Update data present in this fragment */
    ppkt->length += this_fragment_sz;
    /* Update the number of bytes remaining to be filled */
    num_of_bytes_rem -= this_fragment_sz;
    /* Update the number of bytes filled */
    inserted_bytes += this_fragment_sz;

    /* If still some more data to be filled, add a fragment */
    if (num_of_bytes_rem > 0) {
      if (i5MessageAddFragment(pmsg) == -1) {
        i5TraceDirPrint("Failed to add a fragment while inserting TLV %d (%s)\n",
          (int)((i5_tlv_t *)buf)->type, i5TlvGetTlvTypeString(((i5_tlv_t *)buf)->type));
        return -1;
      }

      /* Update remaining packet length after adding a new fragment. It will be full
       * packet length
       */
      pkt_len_rem = I5_PACKET_BUF_LEN - pmsg->ppkt->length;
    }
  }

  return 0;
}

int i5MessageInsertTlv(i5_message_type *pmsg, unsigned char const *buf, unsigned int len)
{
  i5_packet_type *ppkt;

  if (len > I5_MESSAGE_MAX_TLV_SIZE) {
    /* Insert this using jumbo TLV method */
    i5Trace("Size of the TLV %u exceeds maximum size of fragment %zu for TLV 0x%x. Insert "
      "it as jumbo TLV.\n",
      len, I5_MESSAGE_MAX_TLV_SIZE, (unsigned short)((i5_tlv_t *)buf)->type);
    return i5MessageInsertJumboTlv(pmsg, buf, len);
  }

  if ((pmsg->ppkt->length + len) > I5_PACKET_BUF_LEN) {
    if (i5MessageAddFragment(pmsg) == -1) {
      return -1;
    }
  }

  ppkt = pmsg->ppkt;
  memcpy(&ppkt->pbuf[ppkt->length], buf, len);
  ppkt->length += len;

  return 0;
}

int i5MessageSend(i5_message_type *pmsg, int relay)
{
  int rc = 0;
  i5_packet_type *ppkt = (i5_packet_type *)pmsg->packet_list.ll.next;
#ifdef MULTIAP
  i5_dm_device_type *pdevice = i5DmDeviceFind(i5MessageDstMacAddressGet(pmsg));
  i5_message_type *enc_pmsg = NULL;
#endif /* MULTIAP */

  if (pmsg->psock == NULL) {
	  i5TraceDirPrint("Error: %s: sock is NULL, abort ieee1905 message sending, DIR = %d\n",
		__FUNCTION__, (relay ? I5_MESSAGE_DIR_TX_RELAY : I5_MESSAGE_DIR_TX));
	  return -1;
  }

#ifdef MULTIAP
  /* For Multicast message insert MIC TLV.
   * For unicast message check if it needs to be encrypted.
  */
  if (I5_IS_MSG_MCAST(pmsg->flags)) {
    if (i5_dm_network_topology.gtk && i5_dm_network_topology.gtk_len &&
        !I5_IS_MIC_TLV_PRESENT(pmsg->flags)) {
      i5TlvMICTypeInsert(pmsg);
    }
  } else if (i5MessageEncryptionRequired(pmsg, pdevice)) {
    enc_pmsg = i5TlvEncryptedPayloadTypeInsert(pmsg, pdevice);
  }

  if (enc_pmsg != NULL) {
    ppkt = (i5_packet_type *)enc_pmsg->packet_list.ll.next;
  }
#endif /* MULTIAP */

  while (ppkt != NULL) {
     i5MessageDumpHex(ppkt, relay ? I5_MESSAGE_DIR_TX_RELAY : I5_MESSAGE_DIR_TX, pmsg->psock);
     rc |= i5InterfacePacketSend(pmsg->psock, ppkt);
     ppkt = (i5_packet_type *)ppkt->ll.next;
  }

#ifdef MULTIAP
  if (enc_pmsg != NULL) {
    i5MessageFree(enc_pmsg);
  }
#endif /* MULTIAP */

  return rc;
}

static inline unsigned char* i5MessageGetFirstPbuf(i5_message_type *pmsg)
{
  i5_packet_type *firstPacket =  (i5_packet_type *)(pmsg->packet_list.ll.next);
  return firstPacket->pbuf;
}

unsigned short i5MessageVersionGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  i5_message_header_type *phdr = (i5_message_header_type *)&firstPbuf[sizeof(struct ethhdr)];
  return (phdr->message_version);
}

unsigned short i5MessageIdentifierGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  i5_message_header_type *phdr = (i5_message_header_type *)&firstPbuf[sizeof(struct ethhdr)];
  return (ntohs(phdr->message_identifier));
}

unsigned short i5MessageTypeGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  i5_message_header_type *phdr = (i5_message_header_type *)&firstPbuf[sizeof(struct ethhdr)];
  return (ntohs(phdr->message_type));
}

unsigned char *i5MessageSrcMacAddressGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  struct ethhdr *peh = (struct ethhdr *)firstPbuf;
  return (peh->h_source);
}

unsigned char *i5MessageDstMacAddressGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  struct ethhdr *peh = (struct ethhdr *)firstPbuf;
  return (peh->h_dest);
}

unsigned short i5MessageProtoGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  struct ethhdr *pEthHdr = (struct ethhdr *)&firstPbuf[0];
  return (ntohs(pEthHdr->h_proto));
}

unsigned char i5MessageRelayIndicatorGet(i5_message_type *pmsg) {
  unsigned char* firstPbuf = i5MessageGetFirstPbuf(pmsg);
  i5_message_header_type *phdr = (i5_message_header_type *)&firstPbuf[sizeof(struct ethhdr)];
  return (phdr->relay_indicator);
}

unsigned char i5MessageLastPacketFragmentIdentifierGet(i5_message_type *pmsg) {
  i5_packet_type *lastPacket = (i5_packet_type *)(pmsg->packet_list.ll.next);
  i5_message_header_type *phdr;

  if ( NULL == lastPacket ) {
   return -1;
  }
  else {
    while ( lastPacket->ll.next != NULL ) {
      lastPacket = lastPacket->ll.next;
    }
  }
  phdr = (i5_message_header_type *)&lastPacket->pbuf[sizeof(struct ethhdr)];
  return phdr->fragment_identifier;
}

void i5MessageDumpMessages(void)
{
  i5_message_type *item = (i5_message_type *)i5_message_list.ll.next;

  while (item != NULL) {
    printf("%p type=%d dest: " I5_MAC_DELIM_FMT " Timer : %s \n",
      item->psock, i5MessageTypeGet(item), I5_MAC_PRM(i5MessageDstMacAddressGet(item)),
      (item->ptmr != NULL) ? "YES" : "NO");
    item = (i5_message_type *)item->ll.next;
  }
  return;
}

void i5MessageCancel(i5_socket_type *psock)
{
  unsigned char *neighbor_al_mac_address;
  i5_message_type *item = (i5_message_type *)i5_message_list.ll.next;
  i5_message_type *next;

  i5Trace("\n");
  while (item != NULL) {
    next = (i5_message_type *)item->ll.next;
    if (item->psock == psock) {
      if (item->ptmr) {
        i5TimerFree(item->ptmr);
      }
      if ((i5MessageTypeGet(item) == i5MessageTopologyQueryValue) || (i5MessageTypeGet(item) == i5MessageGenericPhyQueryValue)) {
        neighbor_al_mac_address = i5MessageDstMacAddressGet(item);
        i5DmDeviceQueryStateSet(i5DmDeviceFind(neighbor_al_mac_address), i5DmStateNew);
      }
      i5MessageFree(item);
    }
    item = next;
  }
  return;
}

i5_message_type *i5MessageMatch(unsigned char *src_mac_addr, unsigned short message_identifier, unsigned short message_type)
{
  i5_message_type *item = (i5_message_type *)i5_message_list.ll.next;

  i5Trace("\n");
  while (item != NULL) {
    unsigned char *pmac = i5MessageSrcMacAddressGet(item);
    if ((i5MessageProtoGet(item) == I5_PROTO) &&
        (i5MessageIdentifierGet(item) == message_identifier) &&
        (i5MessageTypeGet(item) == message_type) &&
        (memcmp(src_mac_addr, pmac, ETH_ALEN) == 0) &&
        (item->ptmr != NULL)) {
      break;
    }
    item = (i5_message_type *)item->ll.next;
  }
  return (item);
}

/* Find the message in the list which matches the message_identifier */
static i5_message_type *i5MessageMatchMID(i5_message_type *pmsg_current,
  unsigned short message_identifier)
{
  i5_message_type *pmsg;

  foreach_i5glist_item(pmsg, i5_message_type, i5_message_list) {
    /* Messsage list will have the current message which is recieved(ack/response) so check
     * the message skipping the current message
     */
    if ((pmsg_current != pmsg) && (i5MessageIdentifierGet(pmsg) == message_identifier)) {
      return pmsg;
    }
  }

  i5Trace("Message with MID %04x not found\n", message_identifier);
  return NULL;
}

/* Remove the message if the message identifier is found in the message list */
void i5MessageRemoveRetryMsg(i5_message_type *pmsg_current,
  unsigned short message_identifier)
{
  i5_message_type *pmsg;

  /* Free the original message for which ack is received */
  pmsg = i5MessageMatchMID(pmsg_current, message_identifier);
  if (pmsg) {
    if (pmsg->ptmr) {
      i5TimerFree(pmsg->ptmr);
      pmsg->ptmr = NULL;
    }
    i5MessageFree(pmsg);
  }
}

/* Flush all the messages for a particular destination MAC */
void i5MessageFlushMessageForDstAlMAC(unsigned char *al_mac)
{
  i5_message_type *pmsg, *next;

  i5Trace("Flush messages for "I5_MAC_DELIM_FMT"\n", I5_MAC_PRM(al_mac));

  foreach_safe_i5glist_item(pmsg, i5_message_type, i5_message_list, next) {

    next = i5ll_next_p(pmsg);

    if ((eacmp(al_mac, i5MessageDstMacAddressGet(pmsg)) != 0) ) {
      continue;
    }

    i5Trace("Deleting retry message %04x(%s) with MID %04x to device "I5_MAC_DELIM_FMT"\n",
      i5MessageTypeGet(pmsg), getI5MessageName(i5MessageTypeGet(pmsg)),
      i5MessageIdentifierGet(pmsg), I5_MAC_PRM(i5MessageDstMacAddressGet(pmsg)));

    if (pmsg->ptmr) {
      i5TimerFree(pmsg->ptmr);
      pmsg->ptmr = NULL;
    }
    i5MessageFree(pmsg);
  }
}

/* Clear given Device pointer from messages */
void i5MessageClearSrcDevicePtr(i5_dm_device_type *device)
{
  i5_message_type *pmsg, *next;

  i5Trace("Clear Device pointer from messages for "I5_MAC_DELIM_FMT"\n",
    I5_MAC_PRM(device->DeviceId));

  foreach_safe_i5glist_item(pmsg, i5_message_type, i5_message_list, next) {
    next = i5ll_next_p(pmsg);
    if (device == pmsg->pDevice) {
       pmsg->pDevice = NULL;
       i5Trace("Clearing device pointer for message with MID %04x\n",
         i5MessageIdentifierGet(pmsg));
    }
  }
}

/* Create timer to wait for the response/ack */
void i5MessageCreateRetryTimer(i5_message_type *pmsg)
{
  /* check do we need to retry if not free the message */
  if (i5_config.msgRtryCnt <= 0) {
    i5MessageFree(pmsg);
    return;
  }

  pmsg->ptmr = i5TimerNew(i5_config.msgRtryTimeoutMsec, i5MessageRetryTimeout, pmsg);
  if (!pmsg->ptmr) {
    i5Trace("Failed to create timer(%d msec) to retry message %04x(%s) with MID %04x to "
      "device "I5_MAC_DELIM_FMT" on interface %s\n",
      i5_config.msgRtryTimeoutMsec, i5MessageTypeGet(pmsg),
      getI5MessageName(i5MessageTypeGet(pmsg)), i5MessageIdentifierGet(pmsg),
      I5_MAC_PRM(i5MessageDstMacAddressGet(pmsg)), pmsg->psock->u.sll.ifname);
    i5MessageFree(pmsg);
  }
}

/* Timeout to resend the message */
static void i5MessageRetryTimeout(void *arg)
{
  i5_message_type *pmsg = (i5_message_type *)arg;
  i5_packet_type *ppkt;
  i5_message_header_type *phdr;

  i5Trace("\n");

  if (!pmsg) {
    return;
  }

  /* Free the timer */
  if (pmsg->ptmr) {
    i5TimerFree(pmsg->ptmr);
    pmsg->ptmr = NULL;
  }

  pmsg->retry_count++;

  /* Change the message identifier and send the message again. Message identifier needs to
   * be changed in every packet header in case it has multiple fragments
   */
  i5_config.last_message_identifier++;
  i5Trace("Retrying message %04x(%s) %d times(Max %d) for MID %04x on interface %s to "
    "device "I5_MAC_DELIM_FMT" by changing MID to %04x\n",
    i5MessageTypeGet(pmsg), getI5MessageName(i5MessageTypeGet(pmsg)), pmsg->retry_count,
    i5_config.msgRtryCnt, i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname,
    I5_MAC_PRM(i5MessageDstMacAddressGet(pmsg)), i5_config.last_message_identifier);

  /* go through each fragment of a message and chang the MID */
  foreach_i5glist_item(ppkt, i5_packet_type, pmsg->packet_list) {
    phdr = (i5_message_header_type *)&ppkt->pbuf[sizeof(struct ethhdr)];
    phdr->message_identifier = htons(i5_config.last_message_identifier);
  }

  /* Send the message */
  i5MessageSend(pmsg, 0);

  /* Check is it required to create timer to retry the message if not free the message */
  if (pmsg->retry_count >= i5_config.msgRtryCnt) {
    i5MessageFree(pmsg);
    return;
  }

  i5MessageCreateRetryTimer(pmsg);
  return;
}

void i5MessageRelayWaitTimeout(void *arg)
{
  i5_message_type *pmsg = (i5_message_type *)arg;
  if (pmsg) {
    if (pmsg->ptmr) {
      i5TimerFree(pmsg->ptmr);
      pmsg->ptmr = NULL;
    }
    i5MessageFree(pmsg);
  }
}

/* Send the multicast message on all the interfaces */
void i5MessageMulticastSend(i5_message_type *pmsg)
{
  i5_socket_type *psock;

  for (psock = (i5_socket_type *)i5_config.i5_socket_list.ll.next; psock; psock = psock->ll.next) {
    /* Send it only on ll socket */
    if ((psock->type == i5_socket_type_ll)) {
      if (I5_SOCKET_IS_BLOCKING(psock->flags)) {
        i5TraceInfo("Do Not Send Multicast Message %x on %s. Port is not in forwarding state "
          "Flags %02x\n",
          i5MessageIdentifierGet(pmsg), psock->u.sll.ifname, psock->flags);
        continue;
      }

      pmsg->psock = psock;
      i5Trace("Sending Multicast Message %04x on %s\n", i5MessageIdentifierGet(pmsg),
        pmsg->psock->u.sll.ifname);
      i5MessageSend(pmsg, 0);
    }
  }
}

/* Send Different Content in Message based on Type of Socket : Ethernet/Wireless */
void i5MessageRelayMulticastSendBySockType(i5_message_type *pmsg_wifi, i5_message_type *pmsg_ether,
  i5_socket_type const *butNotThisSocket, unsigned char *pneighbor_al_mac_address)
{
  i5_socket_type *psock;
  i5_message_type *pmsg = NULL;
  struct ethhdr *peh = NULL;

  i5MessageReset(pmsg_wifi);
  i5MessageReset(pmsg_ether);
  pmsg_wifi->flags |= I5_FLAG_MSG_MCAST;
  pmsg_ether->flags |= I5_FLAG_MSG_MCAST;
  for (psock = (i5_socket_type *)i5_config.i5_socket_list.ll.next; psock; psock = psock->ll.next) {

    pmsg = ((I5_SOCKET_IS_IFR_ETHERNET(psock->flags) ||
      I5_SOCKET_IS_LOOPBACK(psock->flags)) ? pmsg_ether : pmsg_wifi);

    /* Send it only on ll socket, Do not send it on currently recieved socket(butNotThisSocket) */
    if ((psock->type == i5_socket_type_ll) && (psock != butNotThisSocket)) {
      /* If the butNotThisSocket is not NULL that means its relaying this message which was
       * received from other device. So, in that case do not send it on the loopback interface as
       * the device listening on the same device on loopback will get duplicate copies
       */
      if (butNotThisSocket && I5_SOCKET_IS_LOOPBACK(psock->flags)) {
        i5Trace("Not Sending Relay Multicast Message %x on %s. Flags %02x butNotThisSocket %s\n",
          i5MessageIdentifierGet(pmsg), psock->u.sll.ifname, psock->flags,
          butNotThisSocket->u.sll.ifname);
        continue;
      }

      if (I5_SOCKET_IS_BLOCKING(psock->flags)) {
        i5TraceInfo("Do Not Send Relay Multicast Message %x on %s. Port is not in forwarding state "
          "Flags %02x\n",
          i5MessageIdentifierGet(pmsg), psock->u.sll.ifname, psock->flags);
        continue;
      }

      pmsg->psock = psock;
      i5Trace("Sending Relay Multicast Message %x on %s\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
      i5MessageSend(pmsg, ((NULL == butNotThisSocket) ? 0 : 1));
    }
  }

  /* replace src mac with AL mac so that we can match packets as required by spec
     pneighbor_al_mac_address may be NULL for local messages which means AL MAC is already used and a copy is not needed */
  if ( pneighbor_al_mac_address ) {
    peh = (struct ethhdr *)pmsg_wifi->ppkt->pbuf;
    eacopy(pneighbor_al_mac_address, peh->h_source);
    peh = (struct ethhdr *)pmsg_ether->ppkt->pbuf;
    eacopy(pneighbor_al_mac_address, peh->h_source);
  }

  pmsg_wifi->ptmr = i5TimerNew(I5_MESSAGE_RELAY_WAIT_TIMEOUT_MSEC, i5MessageRelayWaitTimeout, pmsg_wifi);
  if ( NULL == pmsg_wifi->ptmr ) {
    i5MessageFree(pmsg_wifi);
  }
  pmsg_ether->ptmr = i5TimerNew(I5_MESSAGE_RELAY_WAIT_TIMEOUT_MSEC, i5MessageRelayWaitTimeout, pmsg_ether);
  if ( NULL == pmsg_ether->ptmr ) {
    i5MessageFree(pmsg_ether);
  }

}

void i5MessageRelayMulticastSend(i5_message_type *pmsg, i5_socket_type const *butNotThisSocket, unsigned char *pneighbor_al_mac_address)
{
  i5_socket_type *psock;

  i5MessageReset(pmsg);
  pmsg->flags |= I5_FLAG_MSG_MCAST;
  for (psock = (i5_socket_type *)i5_config.i5_socket_list.ll.next; psock; psock = psock->ll.next) {
    /* Send it only on ll socket, Do not send it on currently recieved socket(butNotThisSocket) */
    if ((psock->type == i5_socket_type_ll) && (psock != butNotThisSocket)) {
      /* If the butNotThisSocket is not NULL that means its relaying this message which was
       * received from other device. So, in that case do not send it on the loopback interface as
       * the device listening on the same device on loopback will get duplicate copies
       */
      if (butNotThisSocket && I5_SOCKET_IS_LOOPBACK(psock->flags)) {
        i5Trace("Not Sending Relay Multicast Message %x on %s. Flags %02x butNotThisSocket %s\n",
          i5MessageIdentifierGet(pmsg), psock->u.sll.ifname, psock->flags,
          butNotThisSocket->u.sll.ifname);
        continue;
      }

      if (I5_SOCKET_IS_BLOCKING(psock->flags)) {
        i5TraceInfo("Do Not Send Relay Multicast Message %x on %s. Port is not in forwarding state "
          "Flags %02x\n",
          i5MessageIdentifierGet(pmsg), psock->u.sll.ifname, psock->flags);
        continue;
      }

      pmsg->psock = psock;
      i5Trace("Sending Relay Multicast Message %x on %s\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
      i5MessageSend(pmsg, ((NULL == butNotThisSocket) ? 0 : 1));
    }
  }

  /* replace src mac with AL mac so that we can match packets as required by spec
     pneighbor_al_mac_address may be NULL for local messages which means AL MAC is already used and a copy is not needed */
  if ( pneighbor_al_mac_address ) {
    struct ethhdr *peh = (struct ethhdr *)pmsg->ppkt->pbuf;
    eacopy(pneighbor_al_mac_address, peh->h_source);
  }

  pmsg->ptmr = i5TimerNew(I5_MESSAGE_RELAY_WAIT_TIMEOUT_MSEC, i5MessageRelayWaitTimeout, pmsg);
  if ( NULL == pmsg->ptmr ) {
    i5MessageFree(pmsg);
  }

}

int i5MessageRelayMulticastCheck(i5_message_type *pmsg, unsigned char *pmac)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  unsigned short message_type = i5MessageTypeGet(pmsg);
  i5_message_type *pmsg_match;
  int rc = 0;
  const char *if_type;

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  rc |= i5TlvAlMacAddressTypeExtract(pmsg, pmac);
  if (i5DmDeviceIsSelf(pmac)) {
    i5TraceInfo("Received packet using local AL MAC\n");
    rc = -1;
  } else {
    i5DmRefreshDeviceTimer(NULL, pmac, 0);
  }
  if (rc == 0) {
    i5Trace("Received Relay Multicast Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
      I5_MAC_PRM(pmac), message_identifier, pmsg->psock->u.sll.ifname);
    pmsg->pDevice = i5DmDeviceFind(pmac);
    if (pmsg->pDevice) {
      time(&pmsg->pDevice->active_time);
    }
    if ((pmsg_match = i5MessageMatch(pmac, message_identifier, message_type)) != NULL) {
      // Received an existing message, don't relay it and restart the timer since the message continues to be received
      if (pmsg_match->ptmr) {
        i5TimerFree(pmsg_match->ptmr);
        pmsg_match->ptmr = NULL;
      }
      pmsg_match->ptmr = i5TimerNew(I5_MESSAGE_RELAY_WAIT_TIMEOUT_MSEC, i5MessageRelayWaitTimeout, pmsg_match);
      i5Trace("Multicast Message %x discarded on %s\n", message_identifier, pmsg->psock->u.sll.ifname);
      i5MessageFree(pmsg);
      return -1;
    }
    if (!(I5_SOCKET_IS_LOOPBACK(pmsg->psock->flags))) {
      if ((if_type = i5DmFindMacFromDevice(i5DmGetSelfDevice(), pmac)) != NULL) {
        i5TraceErrPrint("### !!! Warning Conflicting ALMAC ["I5_MAC_DELIM_FMT"] "
          "with own Device %s MAC. Please resolve MAC Conflict\n",
	  I5_MAC_PRM(pmac), if_type);
        if (i5_config.cbs.add_logs_in_wbd) {
          char logmsg[128];
          snprintf(logmsg, sizeof(logmsg), "Conflicting ALMAC ["I5_MAC_DELIM_FMT"] "
            "With Own Device %s MAC\n", I5_MAC_PRM(pmac), if_type);
            i5_config.cbs.add_logs_in_wbd(logmsg);
        }
      }
    }
  }
  else {
    i5MessageFree(pmsg);
    return -1;
  }

  /* Dont add MIC TLV for incoming relayed msgs */
  pmsg->flags |= I5_FLAG_MIC_TLV_PRESENT;
  return 0;
}

int i5MessageRawMessageSend(unsigned char *outputInterfaceMac, unsigned char *msgData, int msgLength)
{
  i5_socket_type *pifSocket = i5SocketFindDevSocketByAddr(outputInterfaceMac, NULL);

  /* there could be multiple interfaces sharing the same address
     this message will be sent to the first one found */
  if ( pifSocket ) {
    i5_packet_type ppkt;
    ppkt.length = msgLength;
    ppkt.offset = 0;
    ppkt.pbuf = msgData;
    i5MessageDumpHex(&ppkt, I5_MESSAGE_DIR_TX, pifSocket);
    i5InterfacePacketSend(pifSocket, &ppkt);
    return 0;
  }
  return -1;
}

/* return 1 if device is already being queried on this socket
 * return 0 if not
 */
int i5MessageCheckForQueryOnDeviceAndSocket(i5_socket_type *srcSock, unsigned char *srcAddr, int queryType)
{
  i5_message_type *item = (i5_message_type *)i5_message_list.ll.next;
  i5_message_type *next;

  i5Trace("Source addr: " I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(srcAddr));
  while (item != NULL) {
    next = (i5_message_type *)item->ll.next;
    unsigned char *neighbor_al_mac_address = i5MessageDstMacAddressGet(item);
    if ((item->psock == srcSock) && (i5MessageTypeGet(item) == queryType)&&
        (memcmp(neighbor_al_mac_address, srcAddr, 6) == 0) && (item->ptmr != NULL)) {
      return 1;
    }
    item = next;
  }
  return 0;
}

/* return 1 if device is already being queried
 * return 0 if not
 */
int i5MessageCheckForQueryOnDevice(unsigned char *srcAddr, int queryType)
{
  i5_message_type *item = (i5_message_type *)i5_message_list.ll.next;
  i5_message_type *next;

  i5Trace("Source addr: " I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(srcAddr));
  while (item != NULL) {
    next = (i5_message_type *)item->ll.next;
    unsigned char *neighbor_al_mac_address = i5MessageDstMacAddressGet(item);
    if ((i5MessageTypeGet(item) == queryType) &&
        (eacmp(neighbor_al_mac_address, srcAddr) == 0) && (item->ptmr != NULL)) {
      return 1;
    }
    item = next;
  }
  return 0;
}

static void i5MessageUpdateDeviceName (i5_dm_device_type *device, int rcVendName, char * friendlyName)
{
  if (device != NULL) {
    if (rcVendName == 0) {
      I5STRNCPY( device->friendlyName, friendlyName, sizeof(device->friendlyName));
      i5Trace("Received Friendly Name %s\n", friendlyName);
#ifndef MULTIAP
      i5JsonDeviceUpdate(I5_JSON_ALL_CLIENTS, device);
#endif
    }
    else {
      i5GlueAssignFriendlyName(device->DeviceId, (char *)friendlyName, I5_DEVICE_FRIENDLY_NAME_LEN);
      I5STRNCPY( (char*)device->friendlyName, (char*)friendlyName, sizeof(device->friendlyName));
      i5Trace("No Friendly Name or IP\n");
    }
  }
}

/* Create VLAN interface if not created if the message is received on ethernet.
 * This is added bcoz, now we are creating VLAN only if we find the MultiAP device connected over
 * ethernet
 */
static void i5MessageCreateEthVlanForMultiAPDevice(i5_message_type *pmsg)
{
  char *dotLocation;
  int vlan_id;

  /* We are interested only on ethernet interface here */
  if (I5_SOCKET_IS_LOOPBACK(pmsg->psock->flags) || !I5_SOCKET_IS_IFR_ETHERNET(pmsg->psock->flags) ||
    !i5GlueIsCreateVLANS()) {
    return;
  }

  /* We have to create VLAN interface if it is not created already. For this get the integer value
   * after last ".". if the VLAN is created then this will be the primary VLAN ID
   */
  dotLocation = strrchr(pmsg->psock->u.sll.ifname, '.');
  if (dotLocation) {
    vlan_id = (atoi(dotLocation+1) - i5_config.vid_offset);
    if (vlan_id == i5_config.policyConfig.prim_vlan_id) {
      return;
    }
  }

  i5GlueCreateVLAN(pmsg->psock->u.sll.ifname, 0, FALSE);
}

void i5MessageTopologyDiscoveryReceive(i5_message_type *pmsg)
{
  unsigned char neighbor_al_mac_address[MAC_ADDR_LEN];
  unsigned char neighbor_interface_id[MAC_ADDR_LEN];
  int rc = 0;
  i5_dm_device_type *pDevice;
  unsigned char *src_mac_addr;

  i5_message_type *vendorSpecMsg = NULL;
  char friendlyName[I5_DEVICE_FRIENDLY_NAME_LEN] = "";
  bool is_brcm = FALSE;

  if (!I5_IS_START_MESSAGE(i5_config.flags)) {
    i5Trace("Messaging not started\n");
    goto end;
  }

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Topology Discovery Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageTopologyDiscoveryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvAlMacAddressTypeExtract(pmsg, neighbor_al_mac_address);
  rc |= i5TlvMacAddressTypeExtract(pmsg, neighbor_interface_id);
  if (rc == 0) {
    if (i5DmDeviceIsSelf(neighbor_al_mac_address)) {
      // Received our own topology message
      i5Trace("Loopback Topology Discovery Message %x discarded on %s\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
      i5MessageFree(pmsg);
      return;
    } else {
      i5DmRefreshDeviceTimer(NULL, neighbor_al_mac_address, 0);
    }

    /* Create VLAN interface if not created if the message is received on ethernet. */
    i5MessageCreateEthVlanForMultiAPDevice(pmsg);

    i5MessageGetVendorSpecificTlv(pmsg, &vendorSpecMsg);
    if (vendorSpecMsg != NULL) {
      i5TlvFriendlyNameExtract(vendorSpecMsg, friendlyName, sizeof(friendlyName));
      i5MessageFree(vendorSpecMsg);
      is_brcm = TRUE;
    }

    pDevice = i5DmDeviceFind(neighbor_al_mac_address);
    /* This is the only place in the code where we allow the device timer to be created */
    i5DmRefreshDeviceTimer(pDevice, neighbor_al_mac_address, 1);
    if ( pDevice == NULL ) {
      pDevice = i5DmDeviceNew(neighbor_al_mac_address, i5MessageVersionGet(pmsg), friendlyName);
      if (pDevice == NULL) {
        i5TraceError("Device "I5_MAC_DELIM_FMT" not found\n", I5_MAC_PRM(neighbor_al_mac_address));
        goto end;
      }
    }
    pmsg->pDevice = pDevice;

    if (is_brcm) {
      pDevice->flags |= I5_CONFIG_FLAG_VNDR_BROADCOM;
    }

    time(&pDevice->active_time);
    if (pDevice->queryState != i5DmStateDone) {
      i5Trace("send topology query to Device "I5_MAC_DELIM_FMT" state[%d]\n",
        I5_MAC_PRM(neighbor_al_mac_address), pDevice->queryState);
      i5MessageTopologyQuerySend(pmsg->psock, neighbor_al_mac_address, pDevice);
    }

    /* if a neighbor entry does not exist for this device send a topology discovery */
    pDevice = i5DmGetSelfDevice();
    if ( pDevice ) {
      if ( NULL == i5Dm1905NeighborFind(pDevice, pmsg->psock->u.sll.mac_address, neighbor_al_mac_address) ) {
        i5MessageTopologyDiscoveryTimeout(pmsg->psock);
      }
    }
    i5Dm1905NeighborUpdate(i5DmGetSelfDevice(), i5_config.i5_mac_address,
      pmsg->psock->u.sll.mac_address, neighbor_al_mac_address, neighbor_interface_id,
      NULL, i5SocketGetIfName(pmsg->psock), i5SocketGetIfIndex(pmsg->psock), 1);
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageTopologyDiscoveryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

end:
  i5MessageFree(pmsg);
}

/* Restart the topology discovery by setting the retry period to 0 */
void i5MessageRestartTopologyDiscovery(i5_socket_type *psock)
{
  if (psock) {
    psock->u.sll.discoveryRetryPeriod = 0;
    i5MessageTopologyDiscoveryTimeout(psock);
  }
}

void i5MessageTopologyDiscoveryTimeout(void *arg)
{
  i5_socket_type *psock = (i5_socket_type *)arg;

  if (psock->ptmr != NULL) {
    i5TimerFree(psock->ptmr);
  }

  if (!I5_IS_START_MESSAGE(i5_config.flags)) {
    i5TraceInfo("Messaging Not Started Try after %d milliseconds on " I5_MAC_DELIM_FMT "\n",
      I5_MESSAGE_START_MESSAGE_DELAY_MSEC, I5_MAC_PRM(psock->u.sll.mac_address));
    psock->u.sll.discoveryRetryPeriod = I5_MESSAGE_START_MESSAGE_DELAY_MSEC;
    psock->ptmr = i5TimerNew(psock->u.sll.discoveryRetryPeriod, i5MessageTopologyDiscoveryTimeout, psock);
    return;
  }

  if (!I5_SOCKET_IS_BLOCKING(psock->flags)) {
    i5MessageTopologyDiscoverySend(psock);
    i5MessageBridgeDiscoverySend(psock->u.sll.pLldpProtoSock);
  }
  if (psock->u.sll.discoveryRetryPeriod == 0) {
    psock->u.sll.discoveryRetryPeriod = I5_MESSAGE_TOPOLOGY_DISCOVERY_RETRY_MSEC;
  }
  else if (psock->u.sll.discoveryRetryPeriod < I5_MESSAGE_TOPOLOGY_DISCOVERY_PERIOD_MSEC) {
    psock->u.sll.discoveryRetryPeriod = 4*psock->u.sll.discoveryRetryPeriod;
    if (psock->u.sll.discoveryRetryPeriod > I5_MESSAGE_TOPOLOGY_DISCOVERY_PERIOD_MSEC) {
      psock->u.sll.discoveryRetryPeriod = I5_MESSAGE_TOPOLOGY_DISCOVERY_PERIOD_MSEC;
    }
  }

#ifdef MULTIAP
  if (i5_config.discovery_timeout != 0) {
    psock->u.sll.discoveryRetryPeriod = i5_config.discovery_timeout;
  }
#endif /* MULTIAP */
  psock->ptmr = i5TimerNew(psock->u.sll.discoveryRetryPeriod, i5MessageTopologyDiscoveryTimeout, psock);
}

void i5MessageTopologyDiscoverySend(i5_socket_type *psock)
{
  i5_message_type *pmsg;
  i5_message_type *vendMsg;
  i5_dm_device_type *pdevice;

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  pmsg = i5MessageCreate(psock, I5_MULTICAST_MAC, I5_PROTO);
  if (NULL == pmsg) {
    return;
  }
  vendMsg = i5MessageCreate(psock, I5_MULTICAST_MAC, I5_PROTO);
  if (vendMsg == NULL) {
    i5MessageFree(pmsg);
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Topology Discovery Message %04x on %s\n", i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageTopologyDiscoveryValue, i5_config.last_message_identifier);
  i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);
  i5TlvMacAddressTypeInsert(pmsg, psock->u.sll.mac_address);
  i5TlvFriendlyNameInsert(vendMsg, pdevice->friendlyName);
  i5TlvEndOfMessageTypeInsert(vendMsg);
  i5MessageAddVendorSpecificTlv(pmsg, vendMsg);

  i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg,
    i5MessageTopologyDiscoveryValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  /* This is neighbor multicast message */
  pmsg->flags |= I5_FLAG_MSG_MCAST;
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
  i5MessageFree(vendMsg);
}

void i5MessageBridgeDiscoverySend(i5_socket_type *psock)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("pLldpProtoSock is NULL\n");
    return;
  }

  i5Trace("Sending Bridge Discovery Message %s\n", psock->u.sll.ifname);

  pmsg = i5MessageCreate(psock, LLDP_MULTICAST_MAC, LLDP_PROTO);
  if (pmsg != NULL) {
    i5TlvLldpTypeInsert(pmsg, &i5_config.i5_mac_address[0], &psock->u.sll.mac_address[0]);
    i5MessageSend(pmsg, 0);
    i5MessageFree(pmsg);
  }
}

void i5MessageBridgeDiscoveryReceive(i5_message_type *pmsg)
{
  unsigned char neighbor1905_al_mac_address[MAC_ADDR_LEN];
  unsigned char neighbor1905_interface_id[MAC_ADDR_LEN];
  unsigned char bridgeFlag = 0;
  int rc;

  i5Trace("On %s. Flags %02x\n", pmsg->psock->u.sll.ifname, pmsg->psock->flags);
  if (I5_SOCKET_IS_BLOCKING(pmsg->psock->flags)) {
    i5Trace("Do not process bridge discovery  on blocking socket %s. Flags %02x\n",
          pmsg->psock->u.sll.ifname, pmsg->psock->flags);
    goto end;
  }

  /* parse the packet */
  bzero(&neighbor1905_al_mac_address[0], MAC_ADDR_LEN);
  bzero(&neighbor1905_interface_id[0], MAC_ADDR_LEN);
  rc = i5TlvLldpTypeExtract(pmsg, &neighbor1905_al_mac_address[0], &neighbor1905_interface_id[0]);
  if ( 0 == rc ) {
    i5Dm1905NeighborUpdate(i5DmGetSelfDevice(), i5_config.i5_mac_address,
      pmsg->psock->u.sll.mac_address, neighbor1905_al_mac_address, neighbor1905_interface_id,
      &bridgeFlag, i5SocketGetIfName(pmsg->psock), i5SocketGetIfIndex(pmsg->psock), 0);
  }

end:
  i5MessageFree(pmsg);
}

void i5MessageUpdateDeviceSock(i5_message_type *pmsg)
{
  i5_dm_device_type *pdevice = pmsg->pDevice;

  if (!pdevice) {
    return;
  }
  if (!pdevice->psock) {
    pdevice->psock = pmsg->psock;
    return;
  }
  if (pdevice->psock != pmsg->psock) {
    pdevice->psock = pmsg->psock;
    if (I5_IS_MULTIAP_CONTROLLER(pdevice->flags)) {
    /* Controller socket changed - Dynamic backhaul. Send search and enable/disable bh sta
     * roaming based on the interface type on which autoconfiguration response is received
     */
      i5WlCfgMultiApControllerSearch(NULL);
    }
  }
}

void i5MessageTopologyNotificationReceive(i5_message_type *pmsg)
{
  unsigned char neighbor_al_mac_address[6];
  int rc = 0;

  i5Trace("Received Topology Notification Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  if (!I5_IS_START_MESSAGE(i5_config.flags)) {
    i5MessageFree(pmsg);
    return;
  }

  rc = i5MessageRelayMulticastCheck(pmsg, neighbor_al_mac_address);
  if (rc == 0) {
    /* Destination device is found inside i5MessageRelayMulticastCheck and stored in pmsg */
    i5VendorInformMessageRecieve(pmsg, i5MessageTopologyNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, neighbor_al_mac_address);

    i5MessageUpdateDeviceSock(pmsg);
#ifdef MULTIAP
    i5TlvClientAssociationEventTypeExtract(pmsg, neighbor_al_mac_address);
#endif /* MULTIAP */

    i5VendorInformMessageRecieve(pmsg, i5MessageTopologyNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, neighbor_al_mac_address);

    i5DmDeviceQueryStateSet(pmsg->pDevice, i5DmStatePending);
    i5MessageTopologyQuerySend(pmsg->psock, neighbor_al_mac_address, pmsg->pDevice);
    if (memcmp(i5MessageDstMacAddressGet(pmsg), I5_MULTICAST_MAC, MAC_ADDR_LEN) == 0) {
      i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, neighbor_al_mac_address);
    } else {
      i5MessageFree(pmsg);
    }
  }
}

#ifdef MULTIAP
/* MultiAP reliable multicast sending */
void i5MesssageReliableMultiCastSend(i5_message_type *pmsg)
{
  i5_dm_device_type *pdevice;
  struct ethhdr *peh;
  unsigned short tmp_msg_id = i5MessageIdentifierGet(pmsg);

  for (pdevice = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
    pdevice != NULL; pdevice = pdevice->ll.next) {
    if (memcmp(pdevice->DeviceId, i5_config.i5_mac_address, MAC_ADDR_LEN) == 0 ||
      !pdevice->psock) {
      continue;
    }

    /* set the destinataion address */
    peh = (struct ethhdr *)pmsg->ppkt->pbuf;
    i5_message_header_type *phdr = (i5_message_header_type *)(peh + 1);
    eacopy(pdevice->DeviceId, peh->h_dest);
    phdr->relay_indicator = 0;
    pmsg->psock = pdevice->psock;
    i5Trace("Sending Reliable Multicast(UNICAST) Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
      I5_MAC_PRM(pdevice->DeviceId), tmp_msg_id, pmsg->psock->u.sll.ifname);
    i5MessageSend(pmsg, 0);
  }
}
#endif /* MULTIAP */

void i5MessageTopologyNotificationSend(unsigned char *bssid, unsigned char *mac, unsigned char isAssoc)
{
  i5_message_type *pmsg;

  /* If the messaging is not started, dont send topology notification */
  if (!I5_IS_START_MESSAGE(i5_config.flags)) {
    return;
  }

  /* If any of the the interface not configured yet, dont send topology notification */
  if (!i5DmIsAllInterfacesConfigured()) {
    /* Keeping hasChanged to 1 for retry */
    i5DmGetSelfDevice()->hasChanged = 1;
    return;
  }

  i5Trace("Sending Topology Notification Message\n");

  pmsg = i5MessageCreate((i5_socket_type *)i5_config.i5_socket_list.ll.next, I5_MULTICAST_MAC, I5_PROTO);
  if (NULL != pmsg) {
    i5_config.last_message_identifier++;
    i5PacketHeaderInit(pmsg->ppkt, i5MessageTopologyNotificationValue, i5_config.last_message_identifier);
    i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);

#ifdef MULTIAP
    /* For Assoc and Disassoc notification insert Client Association Event TLV */
    if (bssid != NULL && mac != NULL) {
      i5TlvClientAssociationEventTypeInsert(pmsg, bssid, mac, isAssoc);
    }
#endif /* MULTIAP */

    i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg,
      i5MessageTopologyNotificationValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);

    i5MessageRelayMulticastSend(pmsg, NULL /* all sockets */, NULL);

#ifdef MULTIAP
    /* Reliability unicast */
    if (bssid != NULL && mac != NULL) {
      i5MesssageReliableMultiCastSend(pmsg);
    }
#endif /* MULTIAP */
  }
}

void i5MessageTopologyQueryReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;
  i5_dm_device_type *pdevice = pmsg->pDevice;

  if (!I5_IS_START_MESSAGE(i5_config.flags)) {
    i5MessageFree(pmsg);
    return;
  }

  /* Create VLAN interface if not created if the message is received on ethernet. */
  i5MessageCreateEthVlanForMultiAPDevice(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Topology Query Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageTopologyQueryValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5MessageUpdateDeviceSock(pmsg);
  i5TlvMultiAPProfileExtract(pmsg, pdevice);
  i5TlvProfile2APCapabilityExtract(pmsg, pdevice);

  i5VendorInformMessageRecieve(pmsg, i5MessageTopologyQueryValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageTopologyResponseSend(pmsg);
  i5MessageFree(pmsg);
}

void i5MessageTopologyQueryTimeout(void *arg)
{
  unsigned char neighbor_al_mac_address[MAC_ADDR_LEN];
  i5_socket_type *psock = NULL;
  i5_dm_device_type *deviceQueried = NULL;

  i5_message_type *pmsg = (i5_message_type *)arg;
  int queryType;

  if (!pmsg || !pmsg->psock) {
    i5TraceError("Query Message [pmsg %p] or Socket [pmsg->psock] is NULL\n", pmsg);
    return;
  }

  queryType = i5MessageTypeGet(pmsg);

  psock = pmsg->psock;
  i5Trace("%s Query Message Timeout %04x\n", (queryType==i5MessageGenericPhyQueryValue) ? "Generic PHY" : "Topology", i5MessageIdentifierGet(pmsg));
  if (pmsg->ptmr) {
    i5TimerFree(pmsg->ptmr);
    pmsg->ptmr = NULL;
  }

  eacopy(i5MessageDstMacAddressGet(pmsg), neighbor_al_mac_address);
  i5MessageFree(pmsg);

  deviceQueried = i5DmDeviceFind(neighbor_al_mac_address);
  if (NULL == deviceQueried) {
    i5TraceError("%s Query Message Timer for nonexistent " I5_MAC_DELIM_FMT " \n",
                 (queryType==i5MessageGenericPhyQueryValue) ? "Generic PHY" : "Topology",
                 I5_MAC_PRM(neighbor_al_mac_address));
    return;
  }
  if (0 == deviceQueried->validated) {
    time_t current_time, idle_time;

    current_time = time(NULL);
    idle_time = current_time - deviceQueried->active_time;

    deviceQueried->numTopQueryFailures ++;
    /* If the number of topology reties exceeds the count remove the device only if it is idle.
     * Let's say if it receieves any other message other than topology response, do not remove
     */
    if ((deviceQueried->numTopQueryFailures >= i5_config.topologyQueryRetries) &&
      (I5_SEC_MSEC(idle_time) >
      (i5_config.topologyQueryTimeoutMsec * i5_config.topologyQueryRetries))) {
      i5TraceError("%s Query Message Timers stopped for " I5_MAC_DELIM_FMT " after %d failures "
        "idle time[%lld] device active time [%lld] device state [%d] topologyQueryTimeoutMsec %d "
        "topologyQueryRetries %d\n",
        (queryType==i5MessageGenericPhyQueryValue) ? "Generic PHY" : "Topology",
        I5_MAC_PRM(neighbor_al_mac_address), deviceQueried->numTopQueryFailures,
        (long long)idle_time, (long long)deviceQueried->active_time, deviceQueried->state,
        i5_config.topologyQueryTimeoutMsec, i5_config.topologyQueryRetries);
      i5DmDeviceFree(deviceQueried);
      return;
    }
  }
  if (queryType==i5MessageGenericPhyQueryValue) {
    i5MessageGenericPhyTopologyQuerySend(psock, neighbor_al_mac_address, deviceQueried);
  }
  else {
    i5MessageTopologyQuerySend(psock, neighbor_al_mac_address, deviceQueried);
  }

}

void i5MessageRawTopologyQuerySend (i5_socket_type *psock, unsigned char *neighbor_al_mac_address,
  int withRetries, int queryType, i5_dm_device_type *pDestDevice)
{
  i5_message_type *pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();

  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5Trace("Sending Topology Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
            I5_MAC_PRM(neighbor_al_mac_address),
            i5_config.last_message_identifier, psock->u.sll.ifname);
    i5DmDeviceQueryStateSet(pDestDevice, i5DmStatePending);
    i5PacketHeaderInit(pmsg->ppkt, queryType, i5_config.last_message_identifier);
    i5TlvMultiAPProfileInsert(pmsg, neighbor_al_mac_address);
    if (pdevice) {
      i5TlvProfile2APCapabilityInsert(pmsg, &pdevice->p2ApCap);
    }

    i5VendorInformMessageSend(neighbor_al_mac_address, pmsg, queryType, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    if (withRetries) {
      pmsg->ptmr = i5TimerNew(i5_config.topologyQueryTimeoutMsec, i5MessageTopologyQueryTimeout,
        pmsg);
      if (!pmsg->ptmr) {
        i5Trace("Failed to create Timer for Topology Query Message to " I5_MAC_DELIM_FMT "\n",
            I5_MAC_PRM(neighbor_al_mac_address));
        i5MessageFree(pmsg);
        i5DmDeviceQueryStateSet(pDestDevice, i5DmStateDone);
      }
    }
    else {
      i5MessageFree(pmsg);
    }
  }
}

void i5MessageGenericPhyTopologyQuerySend(i5_socket_type *psock,
  unsigned char *neighbor_al_mac_address, i5_dm_device_type *pDevice)
{
  if (i5DmDeviceQueryStateGet(pDevice) == i5DmStateDone) {
    i5TraceInfo("Skipping Generic PHY Topology Query Message for device " I5_MAC_DELIM_FMT "\n",
                I5_MAC_PRM(neighbor_al_mac_address));
    return;
  }
  if (i5MessageCheckForQueryOnDeviceAndSocket(psock, neighbor_al_mac_address, i5MessageGenericPhyQueryValue) != 0) {
    i5TraceInfo("Already Doing Generic PHY topology Query Messages for device " I5_MAC_DELIM_FMT "on socket %p \n",
                I5_MAC_PRM(neighbor_al_mac_address), psock);
    return;
  }

  i5MessageRawTopologyQuerySend (psock, neighbor_al_mac_address, 1 /* with retries */,
    i5MessageGenericPhyQueryValue, pDevice);
}

void i5MessageTopologyQuerySend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address,
  i5_dm_device_type *pDevice)
{
  if (i5DmDeviceQueryStateGet(pDevice) == i5DmStateDone) {
    i5TraceInfo("Skipping Topology Query Message for device " I5_MAC_DELIM_FMT "\n",
                I5_MAC_PRM(neighbor_al_mac_address));
    return;
  }
  if (i5MessageCheckForQueryOnDeviceAndSocket(psock, neighbor_al_mac_address, i5MessageTopologyQueryValue) != 0) {
    i5TraceInfo("Already Doing Topology Query Messages for device " I5_MAC_DELIM_FMT "on socket %p \n",
                I5_MAC_PRM(neighbor_al_mac_address), psock);
    return;
  }

  i5MessageRawTopologyQuerySend (psock, neighbor_al_mac_address, 1 /* with retries */,
    i5MessageTopologyQueryValue, pDevice);
}

void i5MessageTopologyResponseReceive(i5_message_type *pmsg)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  i5_message_type *pmsg_req;
  unsigned char neighbor_al_mac_address[MAC_ADDR_LEN];
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received Topology Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), message_identifier, pmsg->psock->u.sll.ifname);

  if ((pmsg_req = i5MessageMatch(i5_config.i5_mac_address, message_identifier, i5MessageTopologyQueryValue)) != NULL) {
    i5_dm_device_type *pdevice;
    unsigned char genericPhysFound = 0;
#if defined(WIRELESS)
    i5_dm_interface_type *pinterface;
    char prevWlIfPresent[i5MessageFreqBand_Reserved] = { 0 };
    char newWlIfPresent[i5MessageFreqBand_Reserved] = { 0 };
    int i;
#endif
    i5_message_type *vendorSpecMsg = NULL;
    int rcVendName = -1;
    char friendlyName[I5_DEVICE_FRIENDLY_NAME_LEN] = "";
    bool is_brcm = FALSE;

    /* Create VLAN interface if not created if the message is received on ethernet. */
    i5MessageCreateEthVlanForMultiAPDevice(pmsg);

    if (pmsg_req->ptmr) {
      i5TimerFree(pmsg_req->ptmr);
      pmsg_req->ptmr = NULL;
    }
    i5MessageFree(pmsg_req);
    pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
    src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
    i5VendorInformMessageRecieve(pmsg, i5MessageTopologyResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

    rc |= i5TlvDeviceInformationTypeExtractAlMac(pmsg, neighbor_al_mac_address);
    if ( 0 == rc )
    {
      i5MessageGetVendorSpecificTlv(pmsg, &vendorSpecMsg);
      if (vendorSpecMsg != NULL) {
        rcVendName = i5TlvFriendlyNameExtract(vendorSpecMsg, friendlyName, sizeof(friendlyName));
        i5MessageFree(vendorSpecMsg);
        is_brcm = TRUE;
      }
    }

    pdevice = i5DmDeviceFind(neighbor_al_mac_address);
    if ( pdevice == NULL ) {
      pdevice = i5DmDeviceNew(neighbor_al_mac_address, i5MessageVersionGet(pmsg), friendlyName);
    }

    if ( pdevice == NULL ) {
      return;
    }
    pmsg->pDevice = pdevice;
    if (is_brcm) {
      pdevice->flags |= I5_CONFIG_FLAG_VNDR_BROADCOM;
    }
    pdevice->dev_flags |= I5_DEV_FLAG_TOPO_RESP_RECV;
    i5MessageUpdateDeviceSock(pmsg);

    time(&pdevice->active_time);
#ifdef MULTIAP
    i5DmInterfacePending(pdevice);
    i5DmBSSClientPending(pdevice);
    i5TlvMultiAPProfileExtract(pmsg, pdevice);
#endif /* MULTIAP */

#if defined(WIRELESS)
    pinterface = pdevice->interface_list.ll.next;
    while( pinterface ) {
      unsigned int index = i5TlvGetFreqBandFromMediaType(pinterface->MediaType);
      if ( index != i5MessageFreqBand_Reserved ) {
        prevWlIfPresent[index]++;
      }
      pinterface = pinterface->ll.next;
    }
#endif
    rc |= i5TlvDeviceInformationTypeExtract(pmsg, neighbor_al_mac_address, &genericPhysFound);
    rc |= i5TlvDeviceBridgingCapabilityTypeExtract(pmsg, neighbor_al_mac_address);
    rc |= i5TlvLegacyNeighborDeviceTypeExtract(pmsg, neighbor_al_mac_address);
    rc |= i5Tlv1905NeighborDeviceTypeExtract(pmsg, neighbor_al_mac_address);

#ifdef MULTIAP
    (void)i5TlvSupportedServiceTypeExtract(pmsg, &pdevice->flags);
    rc |= i5TlvAPOperationalBSSTypeExtract(pmsg);
    (void)i5TlvAssocaitedClientsTypeExtract(pmsg);
    (void)i5TlvBSSConfigurationReportTypeExtract(pmsg, pdevice, FALSE);
    (void)i5TlvBackhaulSTARadioCapabilitiesTypeExtract(pmsg);
    (void)i5MessageExtractAPAndbSTAMLDConfigurationTLVs(pmsg,
      &i5_config.policyConfig.agent_ap_mld_conf, &i5_config.policyConfig.bsta_mld_conf,
      (I5_TLV_MLD_TYPE_AP | I5_TLV_MLD_TYPE_bSTA));
    (void)i5DmProcessAPAndbSTAMLDConfigurationFromAgent(pdevice,
      &i5_config.policyConfig.agent_ap_mld_conf, i5_config.policyConfig.bsta_mld_conf);
    (void)i5MessageCleanupAPAndbSTAMLDConfiguration(&i5_config.policyConfig.agent_ap_mld_conf,
      &i5_config.policyConfig.bsta_mld_conf);
    (void)i5MessageExtractAssociatedSTAMLDConfigurationTlvs(pmsg, pdevice);
    if (I5_IS_MULTIAP_AGENT(i5_config.flags) && !I5_DEV_IS_UPDATED(pdevice)
      && i5_config.cbs.device_update) {
      i5_config.cbs.device_update(pdevice);
      pdevice->dev_flags |= I5_DEV_FLAG_UPDATED;
    }

    i5VendorInformMessageRecieve(pmsg, i5MessageTopologyResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

    i5DmInterfaceDone(pdevice);
    /* To remove the BSS and clients not present in the topology response */
    i5DmBSSClientDone(pdevice);

    /* Send AP capability query from controller, or from agents to profile2 and above agents.
     * Also, send it only if there is any change in the interfaces in topology
    */
    if ((I5_IS_MULTIAP_CONTROLLER(i5_config.flags) ||
      (I5_IS_MULTIAP_AGENT(pdevice->flags))) &&
      I5_IS_QUERY_AP_CAP(pdevice->flags)) {
      i5MessageAPCapabilityQuerySend(pmsg->psock, neighbor_al_mac_address);
    }
#endif /* MULTIAP */

    if ( 0 == rc ) {
      i5DmDeviceQueryStateSet(pdevice, i5DmStateDone);
      if ( genericPhysFound != 0 ) {
        // Send the request to the node that told us about it, not the node the message is talking about
        i5TraceInfo("Detected UNKNOWN interface.  Sending Generic Phy Request\n");
        i5DmDeviceQueryStateSet(pdevice, i5DmStatePending);
        i5MessageGenericPhyTopologyQuerySend(pmsg->psock, neighbor_al_mac_address, pdevice);
      }
      i5DmDeviceTopologyQuerySendToAllNew(pmsg->psock);

      i5MessageUpdateDeviceName(pdevice, rcVendName, friendlyName);

      /* In the controller, update the parent device pointers for all the devices */
      if (I5_IS_MULTIAP_CONTROLLER(i5_dm_network_topology.selfDevice->flags)) {
        i5DmUpdateParentDevice();
      }

#if defined(WIRELESS)
      pinterface = pdevice->interface_list.ll.next;
      while( pinterface ) {
        unsigned int index = i5TlvGetFreqBandFromMediaType(pinterface->MediaType);
        if ( index != i5MessageFreqBand_Reserved ) {
          newWlIfPresent[index]++;
        }
        pinterface = pinterface->ll.next;
      }

      /* if a new wireless interface is present then restart AP auto configuration */
      for( i = 0; i < i5MessageFreqBand_Reserved; i++ ) {
        if ( newWlIfPresent[i] > prevWlIfPresent[i] ) {
#ifdef MULTIAP
          /* If there is no search and M1 is in process, start the M1 again */
          if ((i5_config.ptmrApSearch == NULL) && (i5_config.ptmrWSCOrConfigReq == NULL)) {
            i5WlCfgMultiApWSCOrBSSConfigReqTimeout(NULL);
          }
#endif /* MULTIAP */
          break;
        }
      }
#ifdef MULTIAP
      if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags) &&
        I5_DEV_IS_UPDATED(pdevice) &&
        I5_DEV_IS_RECONFIG_NEEDED_FOR_OWE_TRANSITION(pdevice)) {
        i5Trace("Dev["I5_MAC_DELIM_FMT"] is updated and needs to be "
          "reconfigured flags[0x%x]\n", I5_MAC_PRM(pdevice->DeviceId),
          pdevice->dev_flags);
        i5WlCfgReconfigureDeviceForOweTransition(pdevice);
      }
#endif /* MULTIAP */
#endif
    }
  }
  else {
    i5Trace("Error: Received Unsolicited Topology Response Message %04x\n", message_identifier);
  }
  i5MessageFree(pmsg);
}

void i5MessageTopologyResponseSend(i5_message_type *pmsg_req)
{
  i5_message_type *pmsg;
  i5_message_type *vendMsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss = NULL;
  i5_dm_clients_type *pdmclient = NULL;
  char containsGenericPhy = 0;
  i5_dm_device_type *destDev = pmsg_req->pDevice;
  unsigned char useLegacyHpav = 0;
  unsigned char *src_al_mac = i5MessageSrcMacAddressGet(pmsg_req);

  if (destDev && (destDev->nodeVersion == I5_DM_NODE_VERSION_1905) ) {
    useLegacyHpav = 1;
  }

  if (destDev) {
    destDev->psock = pmsg_req->psock;
  }

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5Trace("Sending Topology Response Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_al_mac), i5MessageIdentifierGet(pmsg_req), pmsg_req->psock->u.sll.ifname);
  pmsg = i5MessageCreate(pmsg_req->psock, src_al_mac, I5_PROTO);
  if (NULL == pmsg) {
    return;
  }
  vendMsg = i5MessageCreate(pmsg_req->psock, I5_MULTICAST_MAC, I5_PROTO);
  if (vendMsg == NULL) {
    i5MessageFree(pmsg);
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageTopologyResponseValue, i5MessageIdentifierGet(pmsg_req));
  i5TlvDeviceInformationTypeInsert(pmsg, useLegacyHpav, &containsGenericPhy, destDev);
  i5TlvDeviceBridgingCapabilityTypeInsert(pmsg);
  i5TlvLegacyNeighborDeviceTypeInsert(pmsg);
  i5Tlv1905NeighborDeviceTypeInsert(pmsg);

#ifdef MULTIAP
  i5TlvSupportedServiceTypeInsert(pmsg);
  i5TlvAPOperationalBSSTypeInsert(pmsg);

  /* If it supports multi AP agent then only send Associated clients and
   * bss configuration report type TLV.
   */
  if (I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5TlvAssocaitedClientsTypeInsert(pmsg);
    i5TlvBSSConfigurationReportTypeInsert(pmsg, pdevice);
  }

  i5TlvMultiAPProfileInsert(pmsg, src_al_mac);

  /* If a Multi-AP Agent sends a 1905 Topology Response message (extended) and the Multi-AP Agent
   * is operating a bSTA MLD, the Multi-AP Agent shall include one Backhaul STA MLD Configuration
   * TLV and shall not include any Backhaul STA Radio Capabilities TLV.
   * For non MAP cert or MAP cert level < 6.1, always include Backhaul STA Radio Capabilities TLV.
   * For MAP cert level >= 6.1, include only if bSTA MLD Configuration is not present.
   */
  if (!I5_IS_MAP_CERT(i5_config.flags) ||
    (MAP_CERT_LEVEL_LT_6D1(i5_config.map_cert_level) || !i5_dm_network_topology.bsta_mld_conf)) {
    foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
      if (!I5_IS_BSS_STA(pdmif->mapFlags)) {
        continue;
      }
      (void)i5TlvBackhaulSTARadioCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId,
        I5_TLV_BSTA_RADIO_CAPS_MAC_INCLUDED, pdmif->InterfaceId);
    }
  }

  (void)i5TlvAgentAPMLDConfigurationInsert(pmsg, &i5_dm_network_topology.agent_ap_mld_conf);
  if (i5_dm_network_topology.bsta_mld_conf) {
    (void)i5TlvBackhaulSTAMLDConfigurationInsert(pmsg, i5_dm_network_topology.bsta_mld_conf);
  }

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
    foreach_i5glist_item(pdmbss, i5_dm_bss_type, pdmif->bss_list) {
      foreach_i5glist_item(pdmclient, i5_dm_clients_type, pdmbss->client_list) {
        if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
          (void)i5TlvAssociatedSTAMLDConfigurationInsert(pmsg, pdmclient);
        }
      }
    }
  }
#endif /* MULTIAP */

  i5TlvFriendlyNameInsert(vendMsg, pdevice->friendlyName);
  i5TlvEndOfMessageTypeInsert(vendMsg);
  i5MessageAddVendorSpecificTlv(pmsg, vendMsg);

  i5VendorInformMessageSend(src_al_mac, pmsg,
    i5MessageTopologyResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
  i5MessageFree(vendMsg);

  if ( (containsGenericPhy) && destDev && (I5_DM_NODE_VERSION_UNKNOWN == destDev->nodeVersion) ) {
    i5DmWaitForGenericPhyQuery(destDev);
  }
}

void i5MessageApAutoconfigurationSearchSend(unsigned int freqBand, bool force_send_chirp)
{
#if defined(WIRELESS)
    i5_message_type *pmsg;
#ifdef MULTIAP
    i5_message_type *pmsg_ether = NULL;
#endif /* MULTIAP */
    i5_dm_device_type *pdevice = i5DmGetSelfDevice();

    i5Trace("Sending AP Autoconfiguration Search Message for Freq Band = %x\n", freqBand);

    pmsg = i5MessageCreate(NULL, I5_MULTICAST_MAC, I5_PROTO);
    if (pmsg != NULL) {
        i5_config.last_message_identifier++;
        i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationSearchValue, i5_config.last_message_identifier);
        i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);
        i5TlvSearchedRoleTypeInsert (pmsg);
        i5TlvAutoconfigFreqBandTypeInsert (pmsg, freqBand);

#ifdef MULTIAP
        i5TlvSupportedServiceTypeInsert(pmsg);
        i5TlvSearchedServiceTypeInsert(pmsg, I5_CONFIG_FLAG_CONTROLLER);
        i5TlvMultiAPProfileInsert(pmsg, NULL);
        if (pdevice) {
          i5TlvProfile2APCapabilityInsert(pmsg, &pdevice->p2ApCap);
        }
#endif /* MULTIAP */

        i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg,
          i5MessageApAutoconfigurationSearchValue, NULL);

        i5TlvEndOfMessageTypeInsert (pmsg);

#ifdef MULTIAP
        /* Check if Flag is SET for, adding DPP Chirp in AutoConfiguration Search */
        if (force_send_chirp) {
          goto force_create_pmsg_ether;
        }

        /* If map_onboarded = 1, Skip Creating Ethernet Specific pmsg with Chirp TLV. As the UCC
         * expects DPP chirp TLV in all the Ap auto configuration search message, for certificaiton
         * always add DPP chirp TLV
         */
        if (I5_IS_MAP_ONBOARDED(i5_config.flags) && !I5_IS_MAP_CERT(i5_config.flags)) {
          goto send_search;
        }

force_create_pmsg_ether:
        /* If map_onboarded = 0, Create Ethernet Specific pmsg with Chirp TLV */
        pmsg_ether = i5MessageCreate(NULL, I5_MULTICAST_MAC, I5_PROTO);
        if (pmsg_ether != NULL) {
            i5PacketHeaderInit(pmsg_ether->ppkt, i5MessageApAutoconfigurationSearchValue, i5_config.last_message_identifier);
            i5TlvAlMacAddressTypeInsert(pmsg_ether, i5_config.i5_mac_address);
            i5TlvSearchedRoleTypeInsert (pmsg_ether);
            i5TlvAutoconfigFreqBandTypeInsert (pmsg_ether, freqBand);
            i5TlvSupportedServiceTypeInsert(pmsg_ether);
            i5TlvSearchedServiceTypeInsert(pmsg_ether, I5_CONFIG_FLAG_CONTROLLER);
            i5TlvMultiAPProfileInsert(pmsg_ether, NULL);
            if (pdevice) {
               i5TlvProfile2APCapabilityInsert(pmsg_ether, &pdevice->p2ApCap);
            }
            if (i5_dm_network_topology.own_dpp_chirp.hash && i5_dm_network_topology.own_dpp_chirp.hash_len) {
               i5Trace("Agent ["I5_MAC_DELIM_FMT"] Sending Own DPP Chirp Value in ApAutoconfigurationSearch "
                 "to Controller : Fields: Flags[0x%x] Hash Length[%d]\n",
                 I5_MAC_PRM(i5_config.i5_mac_address),
                 i5_dm_network_topology.own_dpp_chirp.flags, i5_dm_network_topology.own_dpp_chirp.hash_len);
               i5TlvDPPChirpValueInsert(pmsg_ether, &i5_dm_network_topology.own_dpp_chirp);
            }

            i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg_ether,
              i5MessageApAutoconfigurationSearchValue, NULL);

            i5TlvEndOfMessageTypeInsert (pmsg_ether);
        }

send_search:
        if (pmsg_ether != NULL) {
          if (force_send_chirp) {
            i5_dm_network_topology.dpp_chirp_in_search_msgid = i5MessageIdentifierGet(pmsg_ether);
            i5MessageRelayMulticastSend(pmsg_ether, NULL /* all sockets */, NULL);
	    return;
          } else {
            i5MessageRelayMulticastSendBySockType(pmsg, pmsg_ether, NULL /* all sockets */, NULL);
          }
        } else
#endif /* MULTIAP */
	i5MessageRelayMulticastSend (pmsg, NULL /* all sockets */, NULL);
        if (i5_config.cbs.ap_auto_config_search_sent) {
          i5_config.cbs.ap_auto_config_search_sent();
        }
    }
#endif
}

void i5MessageApAutoconfigurationRenewSend(i5_dm_device_type *pdevice, unsigned int freqBand)
{
  i5_message_type *pmsg;
  struct ethhdr *peh;
  i5_message_header_type *phdr;

  i5Trace("Sending AP Autoconfiguration Renew Message for Freq Band = %x\n", freqBand);
  pmsg = i5MessageCreate(NULL, I5_MULTICAST_MAC, I5_PROTO);

  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationRenewValue, i5_config.last_message_identifier);
    i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);
    i5TlvSupportedRoleTypeInsert(pmsg);
    i5TlvSupportedFreqBandTypeInsert (pmsg, freqBand);

    i5VendorInformMessageSend(pdevice ? pdevice->DeviceId : I5_MULTICAST_MAC, pmsg,
      i5MessageApAutoconfigurationRenewValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);

    if (pdevice && pdevice->psock) {
      i5Trace("Sending AP Autoconfiguration Renew to "MACDBG" %04x on %s \n",
        MAC2STRDBG(pdevice->DeviceId), i5_config.last_message_identifier,
        ((i5_socket_type*)pdevice->psock)->u.sll.ifname);
      /* update destination mac address and socket */
      peh = (struct ethhdr *)pmsg->ppkt->pbuf;
      phdr = (i5_message_header_type *)(peh + 1);
      eacopy(pdevice->DeviceId, peh->h_dest);
      phdr->relay_indicator = 0;
      pmsg->psock = pdevice->psock;
      /* This is Relayed multicast message */
      pmsg->flags |= I5_FLAG_MSG_MCAST;
      i5MessageSend(pmsg, 0);
      i5MessageFree(pmsg);
    } else {
      i5MessageRelayMulticastSend(pmsg, NULL /* all sockets */, NULL);
      i5MesssageReliableMultiCastSend(pmsg);
    }
  }
}

void i5MessageApAutoconfigurationResponseSend(i5_message_type *pmsg_req, unsigned int freqBand,
  unsigned char *searcher_al_mac_address, i5_dpp_chirp_value_t *peer_dpp_chirp)
{
  i5_message_type *pmsg;

  i5Trace("Sending AP Autoconfiguration Response Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(searcher_al_mac_address), i5MessageIdentifierGet(pmsg_req),
    pmsg_req->psock->u.sll.ifname);
  pmsg = i5MessageCreate(pmsg_req->psock, searcher_al_mac_address, I5_PROTO);
  if (pmsg != NULL) {
    i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationResponseValue,
      i5MessageIdentifierGet(pmsg_req));
    if (I5_IS_REGISTRAR(i5_config.flags)) {
      i5TlvSupportedRoleTypeInsert (pmsg);
    }
    i5TlvSupportedFreqBandTypeInsert (pmsg, freqBand);

#ifdef MULTIAP
    if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
      i5TlvSupportedServiceTypeInsert(pmsg);
    }

    i5Tlv1905LayerSecurityCapabilityTypeInsert(pmsg);
    i5TlvMultiAPProfileInsert(pmsg, searcher_al_mac_address);
    i5TlvControllerCapabilityTypeInsert(pmsg, i5DmGetSelfDevice(), peer_dpp_chirp);
    if (peer_dpp_chirp && peer_dpp_chirp->hash) {
       i5Trace("Controller Sending Peer DPP Chirp Value in ApAutoconfigurationResp "
         "to Agent ["I5_MAC_DELIM_FMT"] : Fields: Flags[0x%x] Hash Length[%d]\n",
         I5_MAC_PRM(searcher_al_mac_address),
         peer_dpp_chirp->flags, peer_dpp_chirp->hash_len);
       i5TlvDPPChirpValueInsert(pmsg, peer_dpp_chirp);
    }
#endif /* MULTIAP */

    i5VendorInformMessageSend(searcher_al_mac_address, pmsg,
      i5MessageApAutoconfigurationResponseValue, NULL);

    i5TlvEndOfMessageTypeInsert (pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageFree(pmsg);
  }
}

#ifdef MULTIAP
/* Send WSC M1 Message */
void i5MessageApAutoconfigurationWscM1Send(i5_dm_device_type *pdeviceController,
  unsigned char *radioMac)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice = NULL;
  i5_dm_interface_type *pdmif = NULL;
  i5_dm_device_type *pDestDevice = pdeviceController;
  i5_socket_type *psock;

  if (pDestDevice == NULL) {
    i5TraceError("Controller device NULL\n");
    return;
  }
  psock = pDestDevice->psock;

  pdevice = i5DmGetSelfDevice();
  if (pdevice == NULL) {
    i5TraceError("Local device not found for controller mac["I5_MAC_DELIM_FMT"]\n",
      I5_MAC_PRM(pDestDevice->DeviceId));
    return;
  }

  pdmif = i5DmInterfaceFind(pdevice, radioMac);
  if (pdmif == NULL) {
    i5TraceError("Interface["I5_MAC_DELIM_FMT"] not found\n", I5_MAC_PRM(radioMac));
    return;
  }

  pmsg = i5MessageCreate(psock, pDestDevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
    return;
  }

  i5_config.last_message_identifier ++;
  i5Trace("Sending AP Autoconfiguration Wsc M1 Message %04x on %s\n",
    i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationWscValue,
    i5_config.last_message_identifier);

  i5TlvAPRadioBasicCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId,
    pdmif->ApCaps.RadioCaps.maxBSSSupported, pdmif->ApCaps.RadioCaps.List,
    pdmif->ApCaps.RadioCaps.Len);

  i5TlvWscTypeInsert(pmsg, i5_config.stored_m1_data.m1, i5_config.stored_m1_data.m1_len);
  i5TlvProfile2APCapabilityInsert(pmsg, &pdevice->p2ApCap);
  if (pDestDevice->profile >= ieee1905_map_profile1) {
    /* After sending the AP capability update the byte_cntr_unit. So, from this time all the
     * units(bytes or kbytes or mbytes) to this device should be in byte_cntr_unit
     */
    pDestDevice->byte_cntr_unit = pdevice->p2ApCap.byte_cntr_unit;
  }

  i5TlvAPRadioAdvancedCapabilitiesTypeInsert(pmsg, pdmif);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg, i5MessageApAutoconfigurationWscValue,
    NULL);

  i5TlvEndOfMessageTypeInsert (pmsg);
  i5MessageSend(pmsg, 0);
  pdmif->flags |= I5_FLAG_IFR_M1_SENT;
  i5MessageFree(pmsg);
}

/* Check and insert Agent AP MLD Configuration TLV and Backhaul STA MLD Configuration TLV */
void i5MessageInsertAPAndbSTAMLDConfigurationTLVs(i5_message_type *pmsg, i5_dm_device_type *pdevice,
  uint8 mldtype, bool isReconfigure)
{
  ieee1905_glist_t agent_ap_mld_conf;
  i5_bsta_mld_conf_t bsta_mld_conf;
  uint8 max_ap_links_sup = 0, max_bsta_links_sup = 0;

  /* The maximum number of Affiliated APs supported by Agent. This value is set between 0 and 14,
   * which is the number of affiliated APs minus 1
   */
  max_ap_links_sup =
    ((pdevice->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_AP_MAX_LINKS_MASK)
      >>  IEEE1905_WiFi7_AP_MAX_LINKS_SHIFT) + 1;

  /* The maximum number of Affiliated bSTAs supported by Agent. This value is set between 0 and 14,
   * which is the number of affiliated bSTAs minus 1
   */
  max_bsta_links_sup = (pdevice->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_BSTA_MAX_LINKS_MASK) + 1;

  i5TraceInfo("On Device "I5_MAC_DELIM_FMT" Max MLDs %u Max Affliated APs %u Max Affiliated "
    "bSTAs %u\n",
    I5_MAC_PRM(pdevice->DeviceId), pdevice->WiFi7AgentCaps.MaxNumMLDs,
    max_ap_links_sup, max_bsta_links_sup);

  /* Insert AP MLD configuration and Backhaul STA MLD configuration TLV only if the
   * max MLD is greater than 0
   */
  if (pdevice->WiFi7AgentCaps.MaxNumMLDs > 0) {
    if (mldtype & I5_TLV_MLD_TYPE_AP) {
      i5DmCreateAPMLDConfiguration(pdevice, &agent_ap_mld_conf, isReconfigure);
      i5TlvAgentAPMLDConfigurationInsert(pmsg, &agent_ap_mld_conf);
      i5DmAgentAPMLDConfigListFree(&agent_ap_mld_conf);
    }

    if (mldtype & I5_TLV_MLD_TYPE_bSTA) {
      /* If the controller has the bSTA MLD conf list for each agent, then use that only.
       * This is mainly used in certification.
       */
      if (i5_config.ctrl_bsta_mld_confs.count) {
        i5_ctrl_bsta_mld_conf_t *ctrl_bsta_mld_conf;

        i5Trace("Use Controller's preloaded Backhaul STA MLD configuration for "
          "device "I5_MAC_DELIM_FMT"\n", I5_MAC_PRM(pdevice->DeviceId));

        foreach_iglist_item(ctrl_bsta_mld_conf, i5_ctrl_bsta_mld_conf_t,
          i5_config.ctrl_bsta_mld_confs) {
          if (eacmp(pdevice->DeviceId, ctrl_bsta_mld_conf->ALID)) {
            continue;
          }
          i5TlvBackhaulSTAMLDConfigurationInsert(pmsg, &ctrl_bsta_mld_conf->bsta_mld_conf);
          break;
        }
      } else {
        bzero(&bsta_mld_conf, sizeof(bsta_mld_conf));
        i5DmCreateBackhaulSTAMLDConfiguration(pdevice, &bsta_mld_conf, isReconfigure);
        i5TlvBackhaulSTAMLDConfigurationInsert(pmsg, &bsta_mld_conf);
        i5DmGlistCleanup(&bsta_mld_conf.affliated_bstas);
      }
    }
  }
}

/* Send WSC M2s/M8 Message */
void i5MessageApAutoconfigurationWscM2Send(i5_socket_type *psock, i5_dm_device_type *pdevice,
  unsigned char *radioMac)
{
  i5_message_type *pmsg;
  i5_wsc_m2_type *m2s;

  pmsg = i5MessageCreate(psock, pdevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
    return;
  }

  i5_config.last_message_identifier ++;
  i5Trace("Sending AP Autoconfiguration Wsc M2s/M8 Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(pdevice->DeviceId), i5_config.last_message_identifier, psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationWscValue,
    i5_config.last_message_identifier);

  i5TlvAPRadioIndentifierTypeInsert(pmsg, radioMac);

  m2s = (i5_wsc_m2_type*)i5_config.m2_list.ll.next;
  while (m2s != NULL) {
    i5TlvWscTypeInsert(pmsg, m2s->m2, m2s->m2_len);
    m2s = m2s->ll.next;
  }

  (void)i5TlvRSNParametersConfigurationTypeInsert(pmsg);
  (void)i5TlvBSSAdvancedConfigurationTypeInsert(pmsg);
  /* Send traffic separation policy irrespective of enabled or disabled. This is required if the
   * traffic separation disabled at later point of time
   */
  i5TlvDefault8021QSettingsTypeInsert(pmsg, &i5_config.policyConfig);
  i5TlvTrafficSeparationPolicyTypeInsert(pmsg, &i5_config.policyConfig);

  i5MessageInsertAPAndbSTAMLDConfigurationTLVs(pmsg, pdevice,
    (I5_TLV_MLD_TYPE_AP | I5_TLV_MLD_TYPE_bSTA), FALSE);

  i5VendorInformMessageSend(pdevice->DeviceId, pmsg,
    i5MessageApAutoconfigurationWscValue, NULL);

  i5TlvEndOfMessageTypeInsert (pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}
#else

void i5MessageApAutoconfigurationWscSend(i5_socket_type *psock, unsigned char *macAddr, unsigned char const * wscPacket,
	unsigned wscLen, unsigned char *radioMac)
{
    i5_message_type *pmsg;

    pmsg = i5MessageCreate(psock, macAddr, I5_PROTO);
    if (pmsg != NULL) {
        i5_config.last_message_identifier ++;
        i5Trace("Sending AP Autoconfiguration Wsc Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
          I5_MAC_PRM(macAddr), i5_config.last_message_identifier, psock->u.sll.ifname);
        i5PacketHeaderInit(pmsg->ppkt, i5MessageApAutoconfigurationWscValue, i5_config.last_message_identifier);
        i5TlvWscTypeInsert(pmsg, wscPacket, wscLen);

        i5VendorInformMessageSend(macAddr, pmsg,
          i5MessageApAutoconfigurationWscValue, NULL);

        i5TlvEndOfMessageTypeInsert (pmsg);
        i5MessageSend(pmsg, 0);
        i5MessageFree(pmsg);
    }
}
#endif /* MULTIAP */

void inline i5MessageGetLinkMetricsWanted(enum i5TlvLinkMetricType_Values metricTypes, char *rxWanted, char *txWanted)
{
   *rxWanted = (metricTypes == i5TlvLinkMetricType_RxOnly) || (metricTypes == i5TlvLinkMetricType_TxAndRx);
   *txWanted = (metricTypes == i5TlvLinkMetricType_TxOnly) || (metricTypes == i5TlvLinkMetricType_TxAndRx);
}

void i5MessageSetTxStats (i5_tlv_linkMetricTx_t* txStats, unsigned char const * local_interface_mac_addrs,
                          unsigned char const * neighbor_interface_mac_addrs, int numLinks)
{
  int linkIndex = 0;
  i5_dm_device_type *selfDevice = i5DmGetSelfDevice();

  i5Trace("\n");

  if (!selfDevice) {
    return;
  }

  for ( ; linkIndex < numLinks ; linkIndex ++) {
    unsigned char const * currNeighborMac = &neighbor_interface_mac_addrs[linkIndex * ETH_ALEN];
    i5_dm_1905_neighbor_type *thisNeighbor = i5Dm1905GetLocalNeighbor(currNeighborMac);
    i5_dm_interface_type *pinterface;
    i5_dm_bss_type *pbss;

    bzero(&txStats[linkIndex], sizeof(i5_tlv_linkMetricTx_t));

    if (!thisNeighbor) {
      return;
    }

    pinterface = i5DmInterfaceFind(selfDevice, &local_interface_mac_addrs[linkIndex * ETH_ALEN]);
    /* The interface can be virtual. In that case it will be in the BSS list */
    if (pinterface == NULL) {
      pbss = i5DmFindBSSFromDevice(selfDevice,
        (unsigned char*)&local_interface_mac_addrs[linkIndex * ETH_ALEN]);
      if (pbss) {
        pinterface = (i5_dm_interface_type*)I5LL_PARENT(pbss);
      } else {
        i5TraceInfo("SelfDev["I5_MAC_DELIM_FMT"] Local BSS["I5_MAC_DELIM_FMT"] not found\n",
          I5_MAC_PRM(selfDevice->DeviceId),
          I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]));
      }
    }

    if (pinterface) {
      txStats[linkIndex].intfType = pinterface->MediaType;
    } else {
      i5TraceInfo("SelfDev["I5_MAC_DELIM_FMT"] Local Ifr["I5_MAC_DELIM_FMT"] not found\n",
        I5_MAC_PRM(selfDevice->DeviceId),
        I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]));
    }

    eacopy(&local_interface_mac_addrs[linkIndex * ETH_ALEN],
      &txStats[linkIndex].localInterface);
    eacopy(&neighbor_interface_mac_addrs[linkIndex * ETH_ALEN],
      &txStats[linkIndex].neighborInterface);

#ifdef MULTIAP
    txStats[linkIndex].macThroughPutCapacity = thisNeighbor->metric.macThroughPutCapacity;
    txStats[linkIndex].linkAvailability = thisNeighbor->metric.linkAvailability;
    txStats[linkIndex].packetErrors = thisNeighbor->metric.txPacketErrors;
    txStats[linkIndex].transmittedPackets = thisNeighbor->metric.transmittedPackets;
    txStats[linkIndex].phyRate= thisNeighbor->metric.phyRate;
    i5TraceInfo("Local Ifr["I5_MAC_DELIM_FMT"] MediaType[%x] Adding Available[%d] "
      "MacThroughput[%d] Errors[%d] TxPackets[%d] Phyrate[%d]\n",
      I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]),
      pinterface ? pinterface->MediaType : 0,
      thisNeighbor->metric.linkAvailability, thisNeighbor->metric.macThroughPutCapacity,
      thisNeighbor->metric.txPacketErrors, thisNeighbor->metric.transmittedPackets,
      thisNeighbor->metric.phyRate);
#else
    txStats[linkIndex].macThroughPutCapacity = thisNeighbor->MacThroughputCapacity;
    txStats[linkIndex].linkAvailability = thisNeighbor->availableThroughputCapacity;
    i5TraceInfo("Local Ifr["I5_MAC_DELIM_FMT"] MediaType[%x] Adding %d/%d\n",
      I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]),
      pinterface ? pinterface->MediaType : 0,
      thisNeighbor->availableThroughputCapacity, thisNeighbor->MacThroughputCapacity);
#endif /* MULTIAP */

    txStats[linkIndex].ieee8021BridgeFlag = thisNeighbor->IntermediateLegacyBridge;
  }
}

void i5MessageSetRxStats (i5_tlv_linkMetricRx_t* rxStats, unsigned char const * local_interface_mac_addrs,
                          unsigned char const * neighbor_interface_mac_addrs, int numLinks)
{
  int linkIndex = 0;
  i5_dm_device_type *selfDevice = i5DmGetSelfDevice();

  i5Trace("\n");

  if (!selfDevice) {
    return;
  }

  for ( ; linkIndex < numLinks ; linkIndex ++) {
    unsigned char const *currNeighborMac = &neighbor_interface_mac_addrs[linkIndex * ETH_ALEN];
    i5_dm_1905_neighbor_type *thisNeighbor = i5Dm1905GetLocalNeighbor(currNeighborMac);
    i5_dm_interface_type *pinterface;
    i5_dm_bss_type *pbss;

    bzero(&rxStats[linkIndex], sizeof(i5_tlv_linkMetricRx_t));

    if (!thisNeighbor) {
      return;
    }

    pinterface = i5DmInterfaceFind(selfDevice, &local_interface_mac_addrs[linkIndex * ETH_ALEN]);
    /* The interface can be virtual. In that case it will be in the BSS list */
    if (pinterface == NULL) {
      pbss = i5DmFindBSSFromDevice(selfDevice,
        (unsigned char*)&local_interface_mac_addrs[linkIndex * ETH_ALEN]);
      if (pbss) {
        pinterface = (i5_dm_interface_type*)I5LL_PARENT(pbss);
      } else {
        i5TraceInfo("SelfDev["I5_MAC_DELIM_FMT"] Local BSS["I5_MAC_DELIM_FMT"] not found\n",
          I5_MAC_PRM(selfDevice->DeviceId),
          I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]));
      }
    }

    if (pinterface) {
      rxStats[linkIndex].intfType = pinterface->MediaType;
    } else {
      i5TraceInfo("SelfDev["I5_MAC_DELIM_FMT"] Local Ifr["I5_MAC_DELIM_FMT"] not found\n",
        I5_MAC_PRM(selfDevice->DeviceId),
        I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]));
    }

    eacopy(&local_interface_mac_addrs[linkIndex * ETH_ALEN],
      &rxStats[linkIndex].localInterface);
    eacopy(&neighbor_interface_mac_addrs[linkIndex * ETH_ALEN],
      &rxStats[linkIndex].neighborInterface);
#ifdef MULTIAP
    rxStats[linkIndex].packetErrors = thisNeighbor->metric.rxPacketErrors;
    rxStats[linkIndex].receivedPackets = thisNeighbor->metric.receivedPackets;
    rxStats[linkIndex].rssi = thisNeighbor->metric.rssi;
    i5TraceInfo("SelfDev["I5_MAC_DELIM_FMT"] Local Ifr["I5_MAC_DELIM_FMT"] MediaType[%x] "
      "Errors[%d] RxPackets[%d] RSSI[%d]\n",
      I5_MAC_PRM(selfDevice->DeviceId), I5_MAC_PRM(&local_interface_mac_addrs[linkIndex * ETH_ALEN]),
      pinterface ? pinterface->MediaType : 0, thisNeighbor->metric.rxPacketErrors,
      thisNeighbor->metric.receivedPackets, thisNeighbor->metric.rssi);
#endif /* MULTIAP */
  }
}

/* This should be called if the Querier asked for one specific Mac address */
void i5MessageLinkMetricResponseSendOne(i5_message_type *pmsg_req, unsigned char *macaddr, enum i5TlvLinkMetricType_Values metricTypes)
{
   char rxWanted, txWanted;
   int numLinksFound = 0;
   unsigned char local_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];
   unsigned char neighbor_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];

   i5_message_type *pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
   if (pmsg == NULL) {
      i5Trace("Unable to allocate pmsg for link metric response");
      return;
   }

   i5MessageGetLinkMetricsWanted(metricTypes, &rxWanted, &txWanted);

   numLinksFound = i5DmGetInterfacesWithNeighbor(macaddr, local_interface_mac[0], neighbor_interface_mac[0], I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR);
  /* If the number of links with neighbor's MAC from self device neighbor's list is zero,
   * then check number of links from neighbor's neighbor list with self device MAC.
   */
   if (!numLinksFound) {
     numLinksFound = i5DmGetInterfacesWithSelfFromNeighborsNeighborList(macaddr,
       i5_config.i5_mac_address, local_interface_mac[0], neighbor_interface_mac[0],
       I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR);
   }
   i5TraceInfo("Found %d links to neighbor " I5_MAC_DELIM_FMT "\n", numLinksFound, I5_MAC_PRM(macaddr));

   if (numLinksFound > 0) {
      /* get socket for local_interface_mac */
      i5PacketHeaderInit(pmsg->ppkt, i5MessageLinkMetricResponseValue, i5MessageIdentifierGet(pmsg_req));
      if (txWanted) {
        i5_tlv_linkMetricTx_t txStats[numLinksFound];
        i5MessageSetTxStats (txStats, local_interface_mac[0], neighbor_interface_mac[0], numLinksFound);
        i5TlvLinkMetricTxInsert(pmsg, i5_config.i5_mac_address, macaddr, txStats, numLinksFound);
      }
      if (rxWanted) {
        i5_tlv_linkMetricRx_t rxStats[numLinksFound];
        i5MessageSetRxStats(rxStats, local_interface_mac[0], neighbor_interface_mac[0], numLinksFound);
        i5TlvLinkMetricRxInsert(pmsg, i5_config.i5_mac_address, macaddr, rxStats, numLinksFound);
      }
      /* create Link Metric TLV */
   }
   else {
      /* create link metric result code TLV (indicates failure) */
      i5PacketHeaderInit(pmsg->ppkt, i5MessageLinkMetricResponseValue, i5MessageIdentifierGet(pmsg_req));
      i5TlvLinkMetricResultCodeInsert(pmsg);
   }

   i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageLinkMetricResponseValue, NULL);

   i5TlvEndOfMessageTypeInsert (pmsg);

   /* send TLV */
   i5MessageSend(pmsg, 0);
   i5MessageFree(pmsg);
}

/* This should be called if the Querier asked for all available link metrics */
void i5MessageLinkMetricResponseSendAll(i5_message_type *pmsg_req, enum i5TlvLinkMetricType_Values metricTypes)
{
   char rxWanted, txWanted;
   i5_dm_device_type *currDevice = (i5_dm_device_type *)(i5_dm_network_topology.device_list.ll.next);
   i5_message_type *pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
   if (pmsg == NULL) {
      i5Trace("Unable to allocate pmsg for link metric response");
      return;
   }

   i5MessageGetLinkMetricsWanted(metricTypes, &rxWanted, &txWanted);
   i5PacketHeaderInit(pmsg->ppkt, i5MessageLinkMetricResponseValue, i5MessageIdentifierGet(pmsg_req));

   while(currDevice) {

     /* loop through all devices that aren't self */
     if (!i5DmDeviceIsSelf(currDevice->DeviceId)) {
       /* get interfaces for that device */
       unsigned char local_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];
       unsigned char neighbor_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];

       int numLinksFound = i5DmGetInterfacesWithNeighbor(currDevice->DeviceId, local_interface_mac[0], neighbor_interface_mac[0], I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR);
       i5TraceInfo("Found %d links to neighbor " I5_MAC_DELIM_FMT "\n", numLinksFound, I5_MAC_PRM(currDevice->DeviceId));
       if (txWanted) {
         i5_tlv_linkMetricTx_t txStats[numLinksFound];
         i5MessageSetTxStats (txStats, local_interface_mac[0], neighbor_interface_mac[0], numLinksFound);
         i5TlvLinkMetricTxInsert(pmsg, i5_config.i5_mac_address, currDevice->DeviceId, txStats, numLinksFound);
       }
       if (rxWanted) {
         i5_tlv_linkMetricRx_t rxStats[numLinksFound];
         i5MessageSetRxStats(rxStats, local_interface_mac[0], neighbor_interface_mac[0], numLinksFound);
         i5TlvLinkMetricRxInsert(pmsg, i5_config.i5_mac_address, currDevice->DeviceId, rxStats, numLinksFound);
       }
     }

     currDevice = (i5_dm_device_type *)(currDevice->ll.next);

   }

   i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageLinkMetricResponseValue, NULL);

   i5TlvEndOfMessageTypeInsert (pmsg);

   /* send TLV */
   i5MessageSend(pmsg, 0);
   i5MessageFree(pmsg);
}

void i5MessageLinkMetricQuerySend(i5_socket_type *psock, unsigned char const * destAddr,
                                  unsigned char specifyNeighbor, unsigned char const * neighbor)
{
  i5_message_type *pmsg;

  if (specifyNeighbor && !neighbor) {
    i5TraceError("Neighbor not specified\n");
    return;
  }

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, destAddr, I5_PROTO);

  if (pmsg != NULL) {
   i5_config.last_message_identifier ++;
   i5Trace("Sending Link Metric Query message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(destAddr), i5_config.last_message_identifier, psock->u.sll.ifname);
   i5PacketHeaderInit(pmsg->ppkt, i5MessageLinkMetricQueryValue, i5_config.last_message_identifier);
   i5TlvLinkMetricQueryInsert(pmsg,
                              specifyNeighbor ? i5TlvLinkMetricNeighbour_Specify : i5TlvLinkMetricNeighbour_All,
                              neighbor,
                              i5TlvLinkMetricType_TxAndRx);

   i5VendorInformMessageSend(destAddr, pmsg, i5MessageLinkMetricQueryValue, NULL);

   i5TlvEndOfMessageTypeInsert(pmsg);
   i5MessageSend(pmsg, 0);
   i5MessageCreateRetryTimer(pmsg);
  } else {
   i5Trace("Unable to allocate pmsg for link metric query.\n");
  }
}

void i5MessageLinkMetricQueryReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char neighboursQueried;
  unsigned char alMacAddressQueried[MAC_ADDR_LEN];
  unsigned char *src_mac_addr;
  enum i5TlvLinkMetricType_Values linkMetricsQueried;

  i5Trace("Received Link Metric Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageLinkMetricQueryValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvLinkMetricQueryExtract(pmsg, &neighboursQueried, alMacAddressQueried , &linkMetricsQueried);

  i5VendorInformMessageRecieve(pmsg, i5MessageLinkMetricQueryValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc == 0) {
#ifdef MULTIAP
    /* For multiAP get the neighbor metrics whenever requested */
    i5WlmUpdateMAPMetrics(NULL);
#endif /* MULTIAP */
    if (neighboursQueried == i5TlvLinkMetricNeighbour_All) {
      i5Trace("Asked about: All neighbours for %s\n",
         (linkMetricsQueried == i5TlvLinkMetricType_TxOnly) ? "Tx Metrics" :
         (linkMetricsQueried == i5TlvLinkMetricType_RxOnly) ? "Rx Metrics" :
            "All Metrics");
      i5MessageLinkMetricResponseSendAll(pmsg, linkMetricsQueried);
    } else {
      i5Trace("Asked about:  %02x:%02x:%02x:%02x:%02x:%02x %s\n",
         alMacAddressQueried[0],alMacAddressQueried[1],alMacAddressQueried[2],
         alMacAddressQueried[3],alMacAddressQueried[4],alMacAddressQueried[5],
         (linkMetricsQueried == i5TlvLinkMetricType_TxOnly) ? "Tx Metrics" :
         (linkMetricsQueried == i5TlvLinkMetricType_RxOnly) ? "Rx Metrics" :
            "All Metrics");
      i5MessageLinkMetricResponseSendOne(pmsg, alMacAddressQueried, linkMetricsQueried);
    }

  } else {
    i5Trace("Invalid Link Metric Message\n");
  }
  i5MessageFree(pmsg);
}

void i5MessageLinkMetricResponseReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);
  /* Free the original message for which report is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Link Metric Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);

  i5VendorInformMessageRecieve(pmsg, i5MessageLinkMetricResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5TlvLinkMetricResponseExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageLinkMetricResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

void i5MessageApAutoconfigurationSearchReceive(i5_message_type *pmsg)
{
  int            rc = 0, rc_chirp_tlv = 0;
  unsigned char  searcher_al_mac_address[MAC_ADDR_LEN];
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
#if defined(WIRELESS)
  unsigned char  searchedRole[i5TlvSearchRole_Length];
  unsigned char  searchedBand[i5TlvAutoConfigFreqBand_Length];
  i5_dpp_chirp_value_t peer_dpp_chirp;

#ifdef MULTIAP
  unsigned int supportedService = 0, searchedService = 0;
  i5_dm_device_type *pdevice;

  BCM_REFERENCE(pdevice);
#endif /* MULTIAP */

#endif /* WIRELESS */

  i5Trace("Received AP Autoconfiguration Search Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), message_identifier, pmsg->psock->u.sll.ifname);

  bzero(&peer_dpp_chirp, sizeof(peer_dpp_chirp));

  rc = i5MessageRelayMulticastCheck(pmsg, searcher_al_mac_address);
  if (0 == rc) {
    pdevice = pmsg->pDevice;
    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationSearchValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, searcher_al_mac_address);

#if defined(WIRELESS)
    rc |= i5TlvSearchedRoleTypeExtract (pmsg, searchedRole);
    rc |= i5TlvAutoconfigFreqBandTypeExtract (pmsg, searchedBand);

#ifdef MULTIAP
    rc |= i5TlvSupportedServiceTypeExtract(pmsg, &supportedService);
    rc |= i5TlvSearchedServiceTypeExtract(pmsg, &searchedService);
    i5TlvMultiAPProfileExtract(pmsg, pdevice);
    i5TlvProfile2APCapabilityExtract(pmsg, pdevice);
    rc_chirp_tlv = i5TlvDPPChirpValueExtractOneTlv(pmsg, &peer_dpp_chirp);
    if (rc_chirp_tlv == 0) {
      i5Trace("Controller Received Peer DPP Chirp Value in ApAutoconfigurationSearch "
        "from Agent["I5_MAC_DELIM_FMT"] : Fields: Flags[0x%x] Hash Length[%d]\n",
        I5_MAC_PRM(searcher_al_mac_address),
        peer_dpp_chirp.flags, peer_dpp_chirp.hash_len);
    }

    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationSearchValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, searcher_al_mac_address);

    /* Whenevr device receives search the sender device might have restarted. So, start sending
     * topology discovery so that if the device sending search is our neighbor it can detect this
     * device quickly. If the search is from controller do not send topology discovery
     */
    if (!(supportedService & I5_CONFIG_FLAG_CONTROLLER)) {
      i5MessageRestartTopologyDiscovery(pmsg->psock);

      /* Create VLAN interface if not created if the message is received on ethernet.
       * Here it is added bcoz, from controller we don't create VLAN. So, if the message is received
       * from other agent as part of multicast messaging, then create VLAN
       */
      i5MessageCreateEthVlanForMultiAPDevice(pmsg);
    }
#endif /* MULTIAP */

    if ( (0 == rc)
#ifdef MULTIAP
    && (I5_IS_REGISTRAR(i5_config.flags)) && (I5_IS_MULTIAP_CONTROLLER(i5_config.flags))
#endif /* MULTIAP */
    )
    {
#ifdef MULTIAP
      i5WlCfgProcessAPAutoConfigSearch(pmsg, (unsigned int)searchedBand[0], searcher_al_mac_address,
        ((rc_chirp_tlv == 0) ? &peer_dpp_chirp : NULL));
#endif /* MULTIAP */
    }
#endif /* WIRELESS */
    if (!(I5_IS_REGISTRAR(i5_config.flags) && (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)))) {
      i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, searcher_al_mac_address);
    } else {
      i5MessageFree(pmsg);
    }
    if (peer_dpp_chirp.hash) {
      free(peer_dpp_chirp.hash);
    }
  }
}

void i5MessageApAutoconfigurationResponseReceive(i5_message_type *pmsg)
{
#if defined(WIRELESS)
  unsigned char supportedRole[i5TlvSearchRole_Length];
  unsigned char supportedBand[i5TlvAutoConfigFreqBand_Length];
  unsigned char *src_mac_addr;
#ifdef MULTIAP
  unsigned int supportedServices = 0;
#endif /* MULTIAP */
  int rc = 0, rc_chirp_tlv = 0;
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  i5_dm_device_type *pdevice = pmsg->pDevice;
  i5_dm_device_type *selfDevice = i5DmGetSelfDevice();
  i5_dpp_chirp_value_t recv_dpp_chirp;

  i5Trace("Received AP Autoconfiguration Response %04x on %s\n", message_identifier, pmsg->psock->u.sll.ifname);

  bzero(&recv_dpp_chirp, sizeof(recv_dpp_chirp));

  /* Create VLAN interface if not created if the message is received on ethernet */
  i5MessageCreateEthVlanForMultiAPDevice(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);

  /* When we recieve the response, if the device is not present, create it */
  if (pdevice == NULL) {
    pdevice = i5DmDeviceNew(src_mac_addr, 0, NULL);
    pmsg->pDevice = pdevice;
  }

  /* When it received response we can start sending the topology discovery so that the other
   * device can detect us quickly
   */
  i5Trace("Restart topology discovery in this socket %s old timeout %d\n",
    pmsg->psock->u.sll.ifname, pmsg->psock->u.sll.discoveryRetryPeriod);
  i5MessageRestartTopologyDiscovery(pmsg->psock);

  do {
    pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

    rc |= i5TlvSupportedRoleTypeExtract(pmsg, supportedRole);
    rc |= i5TlvSupportedFreqBandTypeExtract(pmsg, supportedBand);
#ifdef MULTIAP
    rc |= i5TlvSupportedServiceTypeExtract(pmsg, &supportedServices);
    i5Tlv1905LayerSecurityCapabilityTypeExtract(pmsg);

    if (pdevice) {
      i5TlvMultiAPProfileExtract(pmsg, pdevice);
      i5TlvControllerCapabilityTypeExtract(pmsg, pdevice);
      /* If the Multi-AP Agent onboards to a Profile-1 Multi-AP Controller the Multi-AP Agent
       * should set the Byte Counter Units field to 0x00 (bytes)
       */
      if (pdevice->profile == ieee1905_map_profile0) {
        selfDevice->p2ApCap.byte_cntr_unit = 0x00;
      }
      /* If a Multi-AP Agent onboards to a Multi-AP Controller that indicates support for Profile-1
       * and has not included a Controller Capability TLV with the KibMiB Counter bit set to one,
       * the Multi-AP Agent shall set the Byte Counter Units field to 0x00 (bytes)
       */
       if ((pdevice->profile == ieee1905_map_profile1) &&
        !(pdevice->dev_flags & I5_DEV_FLAG_KIBMIB_COUNTERS)) {
          pdevice->byte_cntr_unit = 0x00;
          selfDevice->p2ApCap.byte_cntr_unit = 0x00;
          i5TraceInfo("Controller doesn't supports KibMiB Counter\n");
      }
      rc_chirp_tlv = i5TlvDPPChirpValueExtractOneTlv(pmsg, &recv_dpp_chirp);
      if (rc_chirp_tlv == 0) {
        i5Trace("Agent["I5_MAC_DELIM_FMT"] Received Own DPP Chirp Value in ApAutoconfigurationResponse "
          "from Controller : Fields: Flags[0x%x] Hash Length[%d]\n",
          I5_MAC_PRM(selfDevice->DeviceId),
          recv_dpp_chirp.flags, recv_dpp_chirp.hash_len);

      /* IF Agent received a Failure ApAutoconfigurationResponse from Controller,
       * Which do NOT contain DPP Chirp Value TLV, sent in Response to a 30 seconds periodic
       * ApAutoconfigurationSearch Sent by Agent with DPP Chirp Value TLV.
       * Do not Process this ApAutoconfigurationResponse from Controller further.
       */
      } else if (message_identifier == i5_dm_network_topology.dpp_chirp_in_search_msgid) {
        i5Trace("Agent["I5_MAC_DELIM_FMT"] NOT Received DPP Chirp Value in ApAutoconfigurationResponse "
          "from Controller AND MsgID %04x Matches with Previous periodic ApAutoconfigurationSearch "
          "Sent by Agent with DPP Chirp. Do not Process this Msg.\n",
          I5_MAC_PRM(selfDevice->DeviceId), message_identifier);
	goto end;
      }
    }
#endif /* MULTIAP */

    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationResponseValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

    if (rc) {
      i5TraceError("ApAutoconfigurationResponse Tlvs Missing. Try AP Auto Configuration again...\n");
      break;
    }

    if (supportedRole[0] != i5TlvRole_Registrar) {
      i5TraceError("ApAutoconfigurationResponse received from non registar. Try AP Auto Configuration again...\n");
      break;
    }

#ifdef MULTIAP
    if (!I5_IS_MULTIAP_CONTROLLER(supportedServices)) {
      i5TraceError("ApAutoconfigurationResponse received from non controller. Try AP Auto Configuration again...\n");
      break;
    }
#endif /* MULTIAP */

    /* Update registrar and supported service in the device */
    if (pdevice) {
      pdevice->flags |= I5_CONFIG_FLAG_REGISTRAR;
#ifdef MULTIAP
      /* Supported Service Flag */
      if (supportedServices & I5_CONFIG_FLAG_CONTROLLER) {
        pdevice->flags |= I5_CONFIG_FLAG_CONTROLLER;
      }
      if (supportedServices & I5_CONFIG_FLAG_AGENT) {
        pdevice->flags |= I5_CONFIG_FLAG_AGENT;
      }
#endif /* MULTIAP */
    } else {
      i5Trace("ApAutoconfigurationResponse received from a non-existent device. Sending topology Query\n");
      i5MessageTopologyQuerySend(pmsg->psock, i5MessageSrcMacAddressGet(pmsg), pdevice);
      break;
    }

    /* In controller on rceiving the aotoconfig search resp, raise APPEVENTD notification for
     * duplicate controller detection.And if controller shutdown is in progress than unset
     * I5_CONFIG_FLAG_START_MESSAGE flag so that the controller does not responds to autoconfig
     * search msgs from other devices.
     */
    if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags) && i5_config.cbs.ap_auto_config_resp) {
      if (i5_config.cbs.ap_auto_config_resp(pdevice, NULL)) {
        i5TraceDirPrint("Another Controller device ["I5_MAC_DELIM_FMT"] is detected in the network "
	  "hence stopping the messaging from device["I5_MAC_DELIM_FMT"] which is shutting down\n",
	  I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(i5_config.i5_mac_address));
        i5_config.flags &= ~I5_CONFIG_FLAG_START_MESSAGE;
      }
    }

#ifdef MULTIAP
    /* Process the ap autoconfig response msg only for agent device. For the controller device,
     * it needs to just update that the another controller is detected in multiap n/w.
     * Which is getting handled inside ap_cuto_config_resp callback.
     */
    if (I5_IS_MULTIAP_AGENT(i5_config.flags)) {
      rc = i5WlCfgProcessAPAutoConfigSearch(pmsg, (unsigned int)supportedBand[0], pdevice->DeviceId,
        ((rc_chirp_tlv == 0) ? &recv_dpp_chirp : NULL));
    }
#endif /* MULTIAP */
    if ( rc < 0 ) {
      break;
    }
  } while (0);
#endif /* WIRELESS */
end:
  if (recv_dpp_chirp.hash) {
    free(recv_dpp_chirp.hash);
  }
  i5MessageFree(pmsg);
  return;
}

/* This function should be used if the contents of a the Vendor Specific TLV have been
   constructed using an i5_message_type.
   This function will locate the data and use the TLV code to add it to the real message

   If you are constructing the Vendor Specific TLV contents yourself, just use
   i5TlvVendorSpecificTypeInsert() to add them to your i5_message_type */
void i5MessageAddVendorSpecificTlv(i5_message_type *pmsg, i5_message_type *vendorSpecMsg)
{
   unsigned char *vendorSpec_data = NULL;

   i5Trace("Adding Data from Vendor Specific Msg as a TLV\n");

   if ((NULL == pmsg) || (NULL == vendorSpecMsg)) {
     return;
   }

   vendorSpec_data = vendorSpecMsg->ppkt->pbuf + sizeof(struct ethhdr);

   i5TlvVendorSpecificTypeInsert (pmsg, vendorSpec_data,
    vendorSpecMsg->ppkt->length - sizeof(struct ethhdr), I5_BRCM_VNDR_OUI);
}

/* If this function returns a pointer to vendorSpecMsg, the caller must free that msg */
void i5MessageGetVendorSpecificTlv(i5_message_type *pmsg, i5_message_type **vendorSpecMsg)
{
   i5Trace("\n");
   if (NULL == pmsg) {
     return;
   }

   /* create a local message to make processing the internal TLVs easier */
   *vendorSpecMsg = i5MessageCreate(pmsg->psock, i5_config.i5_mac_address, I5_PROTO);

   if (*vendorSpecMsg != NULL) {
     unsigned char * vendorSpec_data;
     unsigned int vendorSpec_len;
     i5PacketHeaderInit((*vendorSpecMsg)->ppkt, i5MessageVendorSpecificValue, 0);
     int rc = i5TlvVendorSpecificTypeExtract(pmsg, i5MessageTlvExtractWithReset,
       i5MessageVendorTlvExtractRemoveHeader, &vendorSpec_data, &vendorSpec_len,
       I5_BRCM_VNDR_OUI);
     if ((rc == 0) && (vendorSpec_data != NULL)) {
       i5MessageInsertTlv(*vendorSpecMsg, vendorSpec_data, vendorSpec_len);
       /* At this point, vendorSpecMsg looks just like a normal message,
          with the internal TLVs placed as if they're external and
          the offset pointed to the beginning of the IEEE1905 data */
     }
     else {
       i5MessageFree(*vendorSpecMsg);
       *vendorSpecMsg = NULL;
     }
   }
}

/* To get all the vendor specific TLVs for a particular OUI */
int i5MessageGetVendorSpecificTlvForOUI(i5_message_type *pmsg, const unsigned char *oui,
  char keepTLVHeader, unsigned char **vendorSpec_data, unsigned int *vendorSpec_len)
{
  int rc = 0, found = 0;
  ieee1905_vendor_data msg_data;
  unsigned char *pvalue;
  unsigned int length = 0;

  bzero(&msg_data, sizeof(msg_data));

  i5Trace("\n");
  if (NULL == pmsg) {
    return found;
  }

  /* There can be multiple vendor specific TLVs. So first reset the pointer and get the
   * TLVs one by one
   */
  i5MessageReset(pmsg);

  while ((rc = i5TlvVendorSpecificTypeExtract(pmsg, i5MessageTlvExtractWithoutReset,
    keepTLVHeader, &pvalue, &length, (const char*)oui)) == 0) {

    if (pvalue == NULL) {
      goto end;
    }

    if (!msg_data.vendorSpec_msg) {
      msg_data.vendorSpec_msg = (unsigned char*)malloc(sizeof(unsigned char) * length);
    } else {
      unsigned char *tmp;
      tmp = (unsigned char*)realloc(msg_data.vendorSpec_msg,
        (msg_data.vendorSpec_len + length));
      if (tmp == NULL) {
        i5TraceDirPrint("realloc failed. Already allocated %u asking %u\n",
          msg_data.vendorSpec_len, (msg_data.vendorSpec_len + length));
        goto end;
      }
      msg_data.vendorSpec_msg = tmp;
    }

    memcpy(&msg_data.vendorSpec_msg[msg_data.vendorSpec_len], pvalue, length);
    msg_data.vendorSpec_len += length;
    found = 1;
  }

end:
  *vendorSpec_data = msg_data.vendorSpec_msg;
  *vendorSpec_len = msg_data.vendorSpec_len;

  return found;
}

void i5MessageVendorSpecificReceive(i5_message_type *pmsg)
{
  unsigned char *dst_mac = i5MessageDstMacAddressGet(pmsg);
  unsigned char neighbor_al_mac_address[6];
  unsigned char relayed_multicast = 0;
  int rc = 0;

  /* vendor specific message can be multicast too */
  if ((eacmp(dst_mac, I5_MULTICAST_MAC) == 0) && i5MessageRelayIndicatorGet(pmsg)) {
    relayed_multicast = 1;
  }

  i5Trace("Received %sVendor Specific Message %04x from "I5_MAC_DELIM_FMT" on %s\n",
    (relayed_multicast ? "Relayed " : ""), i5MessageIdentifierGet(pmsg), I5_MAC_PRM(dst_mac),
    pmsg->psock->u.sll.ifname);

  if (relayed_multicast) {
    rc = i5MessageRelayMulticastCheck(pmsg, neighbor_al_mac_address);
    if (rc != 0) {
      goto end;
    }
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageVendorSpecificValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));

  if (relayed_multicast) {
    i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, neighbor_al_mac_address);
  } else {
    i5MessageFree(pmsg);
  }

end:
  return;
}

/* Used when the data model decides it is time to generate a new routing table for client 1905 nodes */
void i5MessageSendRoutingTableMessage(i5_socket_type *psock, unsigned char const * destAddr, i5_routing_table_type *table)
{
   i5_message_type *pmsg = NULL;
   i5_message_type *vendMsg = NULL;

   i5Trace("Send Proprietary Routing Table Message\n");

   if (!psock || !destAddr || !table) {
      i5TraceError("Null pointer(s) %p %p %p!\n", psock, destAddr, table);
      return;
   }

   pmsg = i5MessageCreate(psock, destAddr, I5_PROTO);
   if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Routing Table Send.\n");
     return;
   }

   vendMsg = i5MessageCreate(psock, destAddr, I5_PROTO);
   if (vendMsg != NULL) {
     i5_config.last_message_identifier ++;
     i5PacketHeaderInit(pmsg->ppkt, i5MessageVendorSpecificValue, i5_config.last_message_identifier);

     /* Put internal TLV into fake message */
     i5Tlv_brcm_RoutingTableInsert(vendMsg, table);
     /* Copy fake message into real TLV in real message */
     i5MessageAddVendorSpecificTlv(pmsg, vendMsg);

     i5VendorInformMessageSend(destAddr, pmsg, i5MessageVendorSpecificValue, NULL);

     i5TlvEndOfMessageTypeInsert(pmsg);

     i5MessageSend(pmsg, 0);
     i5MessageFree(vendMsg);
   } else {
     i5Trace("Unable to allocate pmsg for Routing Table Send.\n");
   }
   i5MessageFree(pmsg);
}

/* Extract Agent AP MLD Configuration TLV and Backhaul STA MLD Configuration TLV */
void i5MessageExtractAPAndbSTAMLDConfigurationTLVs(i5_message_type *pmsg,
  ieee1905_glist_t *agent_ap_mld_conf, i5_bsta_mld_conf_t **out_bsta_mld_conf, uint8 mldtype)
{
  i5_bsta_mld_conf_t *bsta_mld_conf;

  i5Trace("\n");
  if (mldtype & I5_TLV_MLD_TYPE_bSTA) {
    bsta_mld_conf = (i5_bsta_mld_conf_t*)calloc(1, sizeof(*bsta_mld_conf));
    if (!bsta_mld_conf) {
      i5TraceDirPrint("Malloc Failed for Backhaul STA MLD Configuration\n");
      return;
    }

    if (i5TlvBackhaulSTAMLDConfigurationExtract(pmsg, bsta_mld_conf) != 0) {
      i5DmGlistCleanup(&bsta_mld_conf->affliated_bstas);
      free(bsta_mld_conf);
      bsta_mld_conf = NULL;
    }
    *out_bsta_mld_conf = bsta_mld_conf;
  }

  if (mldtype & I5_TLV_MLD_TYPE_AP) {
    ieee1905_glist_init(agent_ap_mld_conf);
    (void)i5TlvAgentAPMLDConfigurationExtract(pmsg, agent_ap_mld_conf);
  }
}

/* Cleanup(Free) Agent AP MLD Configuration and Backhaul STA MLD Configuration */
void i5MessageCleanupAPAndbSTAMLDConfiguration(ieee1905_glist_t *agent_ap_mld_conf,
  i5_bsta_mld_conf_t **out_bsta_mld_conf)
{
  i5Trace("\n");

  if (agent_ap_mld_conf) {
    i5DmAgentAPMLDConfigListFree(agent_ap_mld_conf);
  }

  if (out_bsta_mld_conf) {
    i5_bsta_mld_conf_t *bsta_mld_conf = *out_bsta_mld_conf;

    if (bsta_mld_conf) {
      i5DmGlistCleanup(&bsta_mld_conf->affliated_bstas);
      free(bsta_mld_conf);
    }
    *out_bsta_mld_conf = NULL;
  }
}

void i5MessageApAutoconfigurationWscReceive(i5_message_type *pmsg)
{
#if defined(WIRELESS)
  unsigned char  mxMsg[2048];
  unsigned char *m2 = NULL;
  unsigned int   mxLength = 0;
  int            rc = 0;
  unsigned char *src_mac_addr;
#ifdef MULTIAP
  unsigned char mac_count = 0;
  unsigned char *mac = NULL;
  ieee1905_radio_caps_type RadioCaps;
  i5_dm_device_type *pDevice = pmsg->pDevice;
  i5_dm_interface_type *pdmif;
  unsigned char ts_policy_flag = 0;
#endif	/* MULTIAP */

  BCM_REFERENCE(m2);
  i5DmM2ListFree();
  bzero(&RadioCaps, sizeof(RadioCaps));

  /* Create VLAN interface if not created if the message is received on ethernet. */
  i5MessageCreateEthVlanForMultiAPDevice(pmsg);

  do {
    /* Extract TLV */
    pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
    src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationWscValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

#ifdef MULTIAP
    /* Note: Device pointer can be created in many ways(topology discovery, Ap auto configuration
     * response or neighbor list).
     * If the device pointer is not created, then send Topology Query. In case of controller,
     * due to MLO we need topology response from repeater to know about which interface supports
     * bSTA. For that we need topology response. So, if it is controller(Registrar) do not process
     * M1 if the topology response is not received
     */
    if ((pDevice == NULL) || (I5_IS_REGISTRAR(i5_config.flags) &&
      !I5_DEV_IS_TOPO_RESP_RECV(pDevice))) {
      i5MessageTopologyQuerySend(pmsg->psock, i5MessageSrcMacAddressGet(pmsg), pDevice);
      i5Trace("Reacieved WSC Message %04x on %s from Unknown Device["I5_MAC_DELIM_FMT"]\n",
        i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname,
        I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)));
      goto end;
    }

    if (I5_IS_REGISTRAR(i5_config.flags)) {
      mac = (unsigned char*)malloc(MAC_ADDR_LEN);
      if (mac == NULL) {
        i5TraceDirPrint("Malloc for Radio MAC failed\n");
        goto end;
      }
      rc |= i5TlvAPRadioBasicCapabilitiesTypeExtractFromWSCM1(pmsg, mac, &RadioCaps);
      i5TlvProfile2APCapabilityExtract(pmsg, pDevice);
      i5TlvAPRadioAdvancedCapabilitiesTypeExtract(pmsg, pDevice);
      i5TraceDirPrint("Received AP Autoconfiguration WSC M1 %04x on %s from "I5_MAC_DELIM_FMT" for radio "
        I5_MAC_DELIM_FMT"] agent teardown flag [%d]\n",
        i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname,
        I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), I5_MAC_PRM(mac),
        I5_IS_MAP_AGENT_TEARDOWN(pDevice->flags));
    } else {
      /* got M2 check if it is from valid controller or not */
      if (!I5_IS_MULTIAP_CONTROLLER(pDevice->flags)) {
        i5TraceDirPrint("Controller not found\n");
        break;
      }
      if (memcmp(pDevice->DeviceId, i5MessageSrcMacAddressGet(pmsg),
        sizeof(pDevice->DeviceId)) != 0) {
        i5TraceDirPrint("M2s/M8 %04x on %s got from different controller "I5_MAC_DELIM_FMT". Expected from "
          I5_MAC_DELIM_FMT"\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname,
          I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), I5_MAC_PRM(pDevice->DeviceId));
        break;
      }

      /* Only one radio MAC will be present in WSC TLV */
      rc |= i5TlvAPRadioIndentifierTypeExtract(pmsg, &mac, &mac_count);
      if ((rc != 0) || (mac_count == 0)) {
        i5TraceDirPrint("Radio MAC not present. rc[%d] mac_count[%d]\n", rc, mac_count);
        goto end;
      }

      ts_policy_flag = i5WlcfgGetTrafficSeparationPolicyFlag(pmsg);
      i5TraceDirPrint("Received AP Autoconfiguration WSC M2s/M8 %04x on %s from "I5_MAC_DELIM_FMT" for radio "
        I5_MAC_DELIM_FMT"\n",
        i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname,
        I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), I5_MAC_PRM(mac));
    }
#endif /* MULTIAP */
    if (I5_IS_REGISTRAR(i5_config.flags)) {
      rc |= i5TlvWscTypeExtract(pmsg, mxMsg, sizeof(mxMsg), &mxLength);
      m2 = &mxMsg[0];
    } else {
      rc |= i5TlvWscTypeM2Extract(pmsg);
      if (i5_config.m2_count > 0) {
        m2 = ((i5_wsc_m2_type*)i5_config.m2_list.ll.next)->m2;
        mxLength = ((i5_wsc_m2_type*)i5_config.m2_list.ll.next)->m2_len;
      }
      i5MessageExtractAPAndbSTAMLDConfigurationTLVs(pmsg, &i5_config.policyConfig.agent_ap_mld_conf,
        &i5_config.policyConfig.bsta_mld_conf, (I5_TLV_MLD_TYPE_AP | I5_TLV_MLD_TYPE_bSTA));
    }

    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationWscValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

    if (rc) {
      i5TraceError("Unable to extract WSC TLV\n");
      break;
    }

#ifdef MULTIAP
      if (I5_IS_REGISTRAR(i5_config.flags)) {
	/* Reset agent teardown device flag to get onboarded if max repeater count not reached */
        pDevice->flags &= ~I5_CONFIG_FLAG_TEARDOWN_AGENT;

	/* If interface is found, copy the radio caps */
        pdmif = i5DmInterfaceFind(pDevice, mac);
        if (pdmif == NULL) {
          i5Trace("Received AP Autoconfiguration WSC M1 from "I5_MAC_DELIM_FMT" for radio "
            I5_MAC_DELIM_FMT" which is not exists. Create it\n",
            I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), I5_MAC_PRM(mac));
          /* Create the interface as wireless interface here */
          pdmif = i5DmInterfaceUpdate(pDevice, mac, I5_MESSAGE_VERSION,
            I5_MEDIA_TYPE_WIFI_AC, NULL, 0, NULL, NULL, 0);
        }
        if (pdmif) {
          i5DmCopyRadioCaps(&pdmif->ApCaps.RadioCaps, &RadioCaps);
          pdmif->flags |= I5_FLAG_IFR_WIRELESS;
          pdmif->flags |= I5_FLAG_IFR_MAIN_WIRELESS;
        }
        i5WlCfgProcessAPAutoConfigWSCM1(pmsg, pDevice, &mxMsg[0], mxLength, mac, &RadioCaps);
      } else {
	ieee1905_cleanup_rsn_params_obj_list();
        (void)i5TlvRSNParametersConfigurationTypeExtract(pmsg);
	(void)i5TlvBSSAdvancedConfigurationTypeExtract(pmsg);
        i5WlCfgProcessAPAutoConfigWSCM2(pmsg, mac, ts_policy_flag);
        i5MessageCleanupAPAndbSTAMLDConfiguration(&i5_config.policyConfig.agent_ap_mld_conf,
          &i5_config.policyConfig.bsta_mld_conf);
        /* Process and Send the Error Response message in Profile 2 network */
        if (i5_config.err_code_list.count > 0) {
          i5MessageErrorResponseSend(pmsg);
        }
	if (i5_config.rsn_params_obj_list.count > 0) {
	  i5MessageBSSConfigurationExtendedReportSend(pmsg);
	}
      }
#else
      i5WlcfgApAutoConfigProcessMessage(pmsg, -1, m2, mxLength, mac);
#endif /* MULTIAP */
  } while (0);
#endif /* WIRELESS */

end:
  if (mac) {
    free(mac);
  }
  i5DmFreeRadioCaps(&RadioCaps);
  i5DmM2ListFree();
  i5MessageFree(pmsg);
}

void i5MessageApAutoconfigurationRenewReceive(i5_message_type *pmsg)
{
#if defined(WIRELESS)
  unsigned char neighbor_al_mac_address[6];
  unsigned char supportedRole[i5TlvSearchRole_Length];
  unsigned char supportedBand[i5TlvAutoConfigFreqBand_Length];
  int rc = 0;
  unsigned char *src_mac = i5MessageSrcMacAddressGet(pmsg);
  i5_dm_device_type *selfDevice = i5DmGetSelfDevice();
  i5_dm_device_type *ctrlDevice = i5DmFindController();

  BCM_REFERENCE(selfDevice);
  BCM_REFERENCE(ctrlDevice);
#ifdef MULTIAP
  /* Ignore AP-Autoconfiguration Renew message
   * 1) on controller device.
   * 2) In profile 2 agent if it's from different controller than it was previously onboarded with.
   */
  if (I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    i5Trace("Ignoring AP Autoconfig Renew Message in controller device received on %s "
      "from ["I5_MAC_DELIM_FMT"]\n", pmsg->psock->u.sll.ifname, I5_MAC_PRM(src_mac));
    i5MessageFree(pmsg);
    return;
  }
#endif	/* MULTIAP */

  i5Trace("Received AP Autoconfig Renew Message %04x on %s from ["I5_MAC_DELIM_FMT"]\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname, I5_MAC_PRM(src_mac));

  i5Trace("Restart topology discovery in this socket %s old timeout %d\n",
    pmsg->psock->u.sll.ifname, pmsg->psock->u.sll.discoveryRetryPeriod);
  /* It recieved renew, so there may be some devices got added or some change in the network,
   * so we can send the discovery so that other device's can detect us quickly
   */
  i5MessageRestartTopologyDiscovery(pmsg->psock);

  /* Create VLAN interface if not created if the message is received on ethernet. */
  i5MessageCreateEthVlanForMultiAPDevice(pmsg);

  rc = i5MessageRelayMulticastCheck(pmsg, neighbor_al_mac_address);
  if (rc == 0) {
#ifdef MULTIAP
    if (I5_IS_MULTIAP_AGENT(i5_config.flags) && I5_IS_CONTROLLER_FOUND(i5_config.flags) &&
      (selfDevice->profile >= ieee1905_map_profile1) && ctrlDevice &&
      (eacmp(neighbor_al_mac_address, ctrlDevice->DeviceId) != 0)) {
      i5Trace("Ignoring AP Autoconfig Renew Message received on %s from "I5_MAC_DELIM_FMT" "
        "which is different device than the current controller "I5_MAC_DELIM_FMT"\n",
        pmsg->psock->u.sll.ifname, I5_MAC_PRM(neighbor_al_mac_address),
        I5_MAC_PRM(ctrlDevice->DeviceId));
      i5MessageFree(pmsg);
      return;
    }
#endif	/* MULTIAP */
    pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationRenewValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, neighbor_al_mac_address);

    rc |= i5TlvSupportedRoleTypeExtract(pmsg, supportedRole);
    rc |= i5TlvSupportedFreqBandTypeExtract(pmsg, supportedBand);

    i5VendorInformMessageRecieve(pmsg, i5MessageApAutoconfigurationRenewValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, neighbor_al_mac_address);

    if (rc == 0) {
      i5WlcfgApAutoconfigurationRenewProcess(pmsg, (unsigned int)supportedBand[0],
        neighbor_al_mac_address);
    }
    if (memcmp(i5MessageDstMacAddressGet(pmsg), I5_MULTICAST_MAC, MAC_ADDR_LEN) == 0) {
      i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, neighbor_al_mac_address);
    } else {
      i5MessageFree(pmsg);
    }
    /* Return after sending relayed multicast. because we should not do i5MessageFree */
    return;
  }
#endif
  /* No need to free the message here as it is already freed inside i5MessageRelayMulticastCheck
   * in case of error
   */
}

void i5MessagePushButtonEventNotificationReceive(i5_message_type *pmsg)
{
  int             rc;
  unsigned char   neighbor_al_mac_address[6];
  unsigned int    mediaCount;
  unsigned short *pMediaList = NULL;
  unsigned char  *pPhyMediaList = NULL;

  i5Trace("Received i5Message Push Button Event Notification Message\n");

  rc = i5MessageRelayMulticastCheck(pmsg, neighbor_al_mac_address);
  if ( 0 == rc ) {

    i5VendorInformMessageRecieve(pmsg, i5MessagePushButtonEventNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, neighbor_al_mac_address);

    /* extract mediatype information */
    i5TlvPushButtonEventNotificationTypeExtract(pmsg, &mediaCount, &pMediaList);
    if (mediaCount) {
      i5SecurityProcessExternalPushButtonEvent(mediaCount, pMediaList);
    }
    i5TlvPushButtonEventNotificationTypeExtractFree(pMediaList);
    i5TlvPushButtonGenericPhyEventNotificationTypeExtract(pmsg, &mediaCount, &pPhyMediaList);
    if (mediaCount) {
      i5SecurityProcessGenericPhyExternalPushButtonEvent(mediaCount, pPhyMediaList);
    }
    i5TlvPushButtonGenericPhyEventNotificationTypeExtractFree(pPhyMediaList);

    i5VendorInformMessageRecieve(pmsg, i5MessagePushButtonEventNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, neighbor_al_mac_address);

    i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, neighbor_al_mac_address);
  }
}

void i5MessagePushButtonEventNotificationSend( )
{
  i5_message_type *pmsg;

  pmsg = i5MessageCreate(NULL, I5_MULTICAST_MAC, I5_PROTO);
  if (pmsg != NULL) {
    unsigned char genericPhyIncluded = 0;
    i5_config.last_message_identifier++;
    i5Trace("Sending i5Message Push Button Event Notification Message %04x\n", i5_config.last_message_identifier);
    i5PacketHeaderInit(pmsg->ppkt, i5MessagePushButtonEventNotificationValue, i5_config.last_message_identifier);
    i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);
    i5TlvPushButtonEventNotificationTypeInsert(pmsg, &genericPhyIncluded);
    if (genericPhyIncluded) {
      i5TlvPushButtonGenericPhyEventNotificationTypeInsert(pmsg);
    }

    i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg,
      i5MessagePushButtonEventNotificationValue, NULL);

    i5TlvEndOfMessageTypeInsert (pmsg);
    i5MessageRelayMulticastSend (pmsg, NULL /* all sockets */, NULL);
  }
}

void i5MessagePushButtonJoinNotificationReceive(i5_message_type *pmsg)
{
  i5MessageFree(pmsg);
  i5Trace("Message not handled\n");
}

void i5MessageHigherLayerQueryReceive(i5_message_type *pmsg)
{
  i5MessageFree(pmsg);
  i5Trace("Message not handled\n");
}

void i5MessageHigherLayerResponseReceive(i5_message_type *pmsg)
{
  i5MessageFree(pmsg);
  i5Trace("Message not handled\n");
}

void i5MessagePowerChangeRequestReceive(i5_message_type *pmsg)
{
  i5MessageFree(pmsg);
  i5Trace("Message not handled\n");
}

void i5MessagePowerChangeResponseReceive(i5_message_type *pmsg)
{
  i5MessageFree(pmsg);
  i5Trace("Message not handled\n");
}

void i5MessageGenericPhyTopologyResponseSend(i5_message_type *pmsg_req)
{
   i5Trace("Send Generic Phy Topology Response\n");

   i5_message_type *pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
   if (pmsg == NULL) {
      i5Trace("Unable to allocate pmsg for link metric response");
      return;
   }

   i5PacketHeaderInit(pmsg->ppkt, i5MessageGenericPhyResponseValue, i5MessageIdentifierGet(pmsg_req));
   i5TlvGenericPhyTypeInsert (pmsg);

   i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageGenericPhyResponseValue, NULL);

   i5TlvEndOfMessageTypeInsert (pmsg);

   /* send TLV */
   i5MessageSend(pmsg, 0);
   i5MessageFree(pmsg);
}

void i5MessageGenericPhyQueryReceive(i5_message_type *pmsg)
{
  i5_dm_device_type *destDev = pmsg->pDevice;
  i5Trace("Rx'd Generic PHY query\n");

  if (destDev) {
    destDev->nodeVersion = I5_DM_NODE_VERSION_19051A;
    if (destDev->nodeVersionTimer) {
      i5TimerFree(destDev->nodeVersionTimer);
    }
  }
  i5VendorInformMessageRecieve(pmsg, i5MessageGenericPhyQueryValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));
  i5MessageGenericPhyTopologyResponseSend(pmsg);
  i5MessageFree(pmsg);
}

void i5MessageGenericPhyResponseReceive(i5_message_type *pmsg)
{
  i5_dm_device_type *destDev = pmsg->pDevice;
  unsigned char *src_mac_addr;

  i5Trace("Rx'd Generic PHY Response\n");
  if (destDev) {
    destDev->nodeVersion = I5_DM_NODE_VERSION_19051A;
    if (destDev->nodeVersionTimer) {
      i5TimerFree(destDev->nodeVersionTimer);
    }
  }

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageGenericPhyResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5TlvGenericPhyTypeExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageGenericPhyResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Reconfiguration message timer timedout. Send the Reconfiguration Trigger message */
void i5MessageReconfigTriggerTimeout(void *arg)
{
  i5_dm_device_type *device = (i5_dm_device_type*)arg;

  if (!device) {
    return;
  }

  i5Trace("Reconfig Trigger for Device " I5_MAC_DELIM_FMT " Timedout\n",
    I5_MAC_PRM(device->DeviceId));

  if (device->reconfigTimer) {
    i5TimerFree(device->reconfigTimer);
    device->reconfigTimer = NULL;
  }

  i5MessageReconfigurationTriggerSend(device);

  device->reconfigTimer = i5TimerNew(I5_MESSAGE_RECONFIG_TRIGGER_INTERVAL_MSEC,
    i5MessageReconfigTriggerTimeout, (void *)device);
}

void i5MessageFragmentTimeout(void *arg)
{
  i5_message_type *pmsg = (i5_message_type *)arg;
  printf("Error: Timeout receiving all fragments\n");
  if (pmsg) {
    if (pmsg->ptmr) {
      i5TimerFree(pmsg->ptmr);
      pmsg->ptmr = NULL;
    }
    i5MessageFree(pmsg);
  }
}

void i5MessagePacketReceive(i5_socket_type *psock, i5_packet_type *ppkt)
{
  struct ethhdr *peh;
  i5_message_header_type *phdr;
  unsigned short message_type, message_identifier;
  i5_message_type *pmsg;
  unsigned char knownPacket = 1;
  i5MessageReceiveFnType *messageReceiveFnPtr = NULL;
  unsigned short proto;

  i5TraceInfo("\n");

  if (ppkt->length < sizeof(i5_message_header_type)) {
    printf("Received Invalid Packet Length %d\n", ppkt->length);
    i5PacketFree(ppkt);
    return;
  }

  peh = (struct ethhdr *)ppkt->pbuf;
  proto = ntohs(peh->h_proto);
  if (i5DmDeviceIsSelf(peh->h_source)) {
    if ((proto == I5_PROTO) && !(I5_SOCKET_IS_LOOPBACK(psock->flags))) {
      i5TraceErrPrint("### !!!! Warning Conflicting AL MAC address. proto 0x%04x, if %s " I5_MAC_DELIM_FMT " "
        "Change the ALMAC of the device \n",
        ntohs(peh->h_proto), psock->u.sll.ifname, I5_MAC_PRM(peh->h_source));
      if (i5_config.cbs.add_logs_in_wbd) {
        char logmsg[128];
        snprintf(logmsg, sizeof(logmsg), "Conflicting AL MAC address " I5_MAC_DELIM_FMT"\n",
          I5_MAC_PRM(peh->h_source));
        i5_config.cbs.add_logs_in_wbd(logmsg);
      }
    } else {
      i5TraceInfo("Received packet using local MAC as source: proto 0x%04x, if %s " I5_MAC_DELIM_FMT "\n",
        ntohs(peh->h_proto), psock->u.sll.ifname, I5_MAC_PRM(peh->h_source));
    }
    i5PacketFree(ppkt);
    return;
  }

  if ((memcmp(peh->h_dest, i5_config.i5_mac_address, MAC_ADDR_LEN) != 0) &&
    (memcmp(peh->h_dest, I5_MULTICAST_MAC, MAC_ADDR_LEN) != 0) &&
    (memcmp(peh->h_dest, LLDP_MULTICAST_MAC, MAC_ADDR_LEN) != 0)) {
    i5TraceInfo("Received packet for different destination : proto 0x%04x, if %s "
      I5_MAC_DELIM_FMT "\n",
      ntohs(peh->h_proto), psock->u.sll.ifname, I5_MAC_PRM(peh->h_dest) );
    i5PacketFree(ppkt);
    return;
  }

  if (proto == LLDP_PROTO) {
    if ((pmsg = i5MessageNew()) == NULL) {
      i5PacketFree(ppkt);
      return;
    }
    i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
    pmsg->psock = psock;
    pmsg->ppkt = ppkt;
    i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
    i5MessageBridgeDiscoveryReceive(pmsg);
  }
  else {
    if (proto != I5_PROTO) {
      i5TraceInfo("Received Invalid Protocol 0x%04x, if %s\n", ntohs(peh->h_proto), psock->u.sll.ifname);
      i5PacketFree(ppkt);
      return;
    }

    phdr = (i5_message_header_type *)&ppkt->pbuf[sizeof(struct ethhdr)];
    message_type = ntohs(phdr->message_type);
    message_identifier = ntohs(phdr->message_identifier);

    if (phdr->message_version != I5_MESSAGE_VERSION) {
      i5TraceError("Received Invalid Version 0x%02x\n", phdr->message_version);
      knownPacket = 0;
    }
    else if ((messageReceiveFnPtr = getI5MessageReceiveFn(message_type)) == NULL) {
      i5TraceError("Received Invalid Message Type 0x%04x\n", message_type);
      knownPacket = 0;
    }

    if (!knownPacket) {
      if (phdr->relay_indicator) {
        i5TraceInfo("Possibly relaying unknown message\n");
        pmsg = i5MessageNew();
        if (pmsg == NULL) {
          i5PacketFree(ppkt);
          return;
        }
        i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
        pmsg->psock = psock;
        pmsg->ppkt = ppkt;
        i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
        if (i5MessageMatch(peh->h_source, message_identifier, message_type) == NULL) {
          i5TraceInfo("RELAYING!\n");
          /* Dont add MIC TLV for incoming relayed msgs */
          pmsg->flags |= I5_FLAG_MIC_TLV_PRESENT;
          i5MessageRelayMulticastSend(pmsg, pmsg->psock, peh->h_source);
        }
        else {
          i5TraceInfo("NOT RELAYING ==-\n");
          i5MessageFree(pmsg);
        }
      }
      else {
        i5TraceInfo("dropping unknown message\n");
        i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
        i5PacketFree(ppkt);
      }
      return;
    }

    i5TraceInfo("Received I5PROTO - %s on %s (frag%d/%02x)\n", getI5MessageName(message_type), psock->u.sll.ifname, phdr->fragment_identifier, phdr->indicators);

    if (phdr->fragment_identifier == 0) {
      pmsg = i5MessageNew();
      if (pmsg == NULL) {
        i5PacketFree(ppkt);
        return;
      }
      i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
      pmsg->psock = psock;
      pmsg->ppkt = ppkt;
      i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
    }
    else {
      if ((pmsg = i5MessageMatch(peh->h_source, message_identifier, message_type)) == NULL) {
        printf("Error: Received a fragment with no previous message identifier 0x%04x\n", message_identifier);
        i5PacketFree(ppkt);
        return;
      }

      // Cancel the timer
      if (pmsg->ptmr) {
        i5TimerFree(pmsg->ptmr);
        pmsg->ptmr = NULL;
      }

      if (i5MessageLastPacketFragmentIdentifierGet(pmsg) != (phdr->fragment_identifier - 1)) {
        i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
        printf("Error: Received an out-of-order fragment id %d\n", phdr->fragment_identifier);
        i5PacketFree(ppkt);
        i5MessageFree(pmsg);
        return;
      }
      i5LlItemAdd(pmsg, pmsg->ppkt, ppkt);
      pmsg->ppkt = ppkt;
      i5MessageDumpHex(ppkt, I5_MESSAGE_DIR_RX, psock);
    }

    if (phdr->last_fragment_indicator == 1) {
      i5MessageReset(pmsg);
      pmsg->pDevice = i5DmDeviceFind(peh->h_source);
      if (pmsg->pDevice) {
        time(&pmsg->pDevice->active_time);
      }
#ifdef MULTIAP
      if (i5MessageIsMulticast(pmsg)) {
        /* If multicast message then check for MIC TLV */
        i5MessageCheckMIC(pmsg);
      } else if (i5TlvIsEncryptedPayloadType(i5MessageGetNextTlvType(pmsg))) {
        pmsg->flags |= I5_FLAG_MSG_ENCR_PAYLOAD_PRESENT;
        /* Decrypt message if Encrypted payload TLV is present */
        if (!i5TlvEncryptedPayloadTypeExtract(pmsg)) {
          /* For dumping decrypted packets */
          i5MessageDumpReceivedDecryptedHex(pmsg, I5_MESSAGE_DIR_RX, psock);
	} else {
          /* In controller, if the PTK is not present when it recieves encrypted payload TLV, send
           * the reconfiguration trigger message. At the agent side, when it receives, unencrypted
           * reconfiguraiton trigger message, it will start with NIP
           */
          if (pmsg->pDevice && !I5_DEV_IS_PTK_PRESENT(pmsg->pDevice) &&
            I5_IS_MULTIAP_CONTROLLER(i5_config.flags) && !pmsg->pDevice->reconfigTimer) {
            i5TraceInfo("Encrypted Payload TLV present but the PTK is not present. Send "
              "Reconfiguration Trigger message so that the agent will restart the NIP\n");
            pmsg->pDevice->psock = psock;
            i5MessageReconfigTriggerTimeout((void*)pmsg->pDevice);
          }
	  i5MessageFree(pmsg);
	  return;
	}
      }
#endif /* MULTIAP */
      messageReceiveFnPtr(pmsg);
    } else {
      // Allow a certain time to receive all fragments
      pmsg->ptmr = i5TimerNew(I5_MESSAGE_FRAGMENT_TIMEOUT_MSEC, i5MessageFragmentTimeout, pmsg);
    }
  }

  return;
}

void i5MessageDeinit( void )
{
   i5_message_type *pmsg;
   while (i5_message_list.ll.next != NULL ) {
     pmsg = i5_message_list.ll.next;
     if ( pmsg->ptmr ) {
       i5TimerFree(pmsg->ptmr);
     }
     i5MessageFree(pmsg);
   }
}

#ifdef MULTIAP
/* Send Ap Capability Query message to a Multi AP Devcice */
void i5MessageAPCapabilityQuerySend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5Trace("Sending AP Capability Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
            I5_MAC_PRM(neighbor_al_mac_address),
            i5_config.last_message_identifier, psock->u.sll.ifname);

    i5PacketHeaderInit(pmsg->ppkt, i5MessageAPCapabilityQueryValue, i5_config.last_message_identifier);

    i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
      i5MessageAPCapabilityQueryValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  }
}

/* Receive AP Capability Query Message */
void i5MessageAPCapabilityQueryReceive(i5_message_type *pmsg)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  i5Trace("Received Client Capability Query Message %04x on %s\n", message_identifier, pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageAPCapabilityQueryValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));
  i5MessageAllAPCapabilityReportSend(pmsg, NULL, 0);

end:
  i5MessageFree(pmsg);
}

/* Send Early or normal AP Capability Report Message */
void i5MessageAllAPCapabilityReportSend(i5_message_type *pmsg_req,
  i5_dm_device_type *pdeviceController, bool early)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss;
  int rc = 0;
  time_t old_col_time;
  unsigned int interval;
  i5_dm_device_type *pDestDevice = NULL;
  i5_socket_type *psock;

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  /* Agents will send early capability report to controller at bootup. But normal ap capability
   * report goes as a response to query and it can go agent to agent also
   * Both messages carry same TLVs. So reusing the existing function with changes to handle the
   * above mentioned differences
   */
  if (early) {
    pDestDevice = pdeviceController;
    if (pDestDevice == NULL) {
      i5TraceError("Controller device NULL\n");
      return;
    }

    psock = pDestDevice->psock;
    i5Trace("Sending Early AP Capability Report Message on %s\n", psock->u.sll.ifname);
    pmsg = i5MessageCreate(psock, pDestDevice->DeviceId, I5_PROTO);
    if (NULL == pmsg) {
      return;
    }

    i5_config.last_message_identifier ++;
    i5PacketHeaderInit(pmsg->ppkt, i5MessageEarlyAPCapabilityReportValue,
      i5_config.last_message_identifier);

  } else {
    /* Not checking for pDestDevice pointer. Check at the point of using */
    pDestDevice = pmsg_req->pDevice;

    i5Trace("Sending AP Capability Report Message %04x on %s\n", i5MessageIdentifierGet(pmsg_req),
      pmsg_req->psock->u.sll.ifname);
    pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
    if (NULL == pmsg) {
      return;
    }
    i5PacketHeaderInit(pmsg->ppkt, i5MessageAPCapabilityReportValue,
      i5MessageIdentifierGet(pmsg_req));
  }

  old_col_time = i5_config.ap_cap_collection_time;

  pdmif = (i5_dm_interface_type *)pdevice->interface_list.ll.next;

  i5TlvAPCapabilitiesTypeInsert(pmsg, pdevice->BasicCaps);
  i5TlvAKMSuiteCapabilitiesTypeInsert(pmsg, &pdevice->dev_akm_suites);

  while (pdmif != NULL) {
    if (I5_IS_IFR_WIRELESS(pdmif->flags)) {
      /* Update the AP capability */
      if (pdmif->mapFlags & IEEE1905_MAP_FLAG_STA) {
        /* Update the AP caps from any of the virtual BSS as primary interface is a STA */
        pdmbss = pdmif->bss_list.ll.next;
        if (pdmbss != NULL) {
          i5DmUpdateAPCaps(pdmbss->ifname, pdmif);
        } else {
          /* In case of dedicated backhaul. there wont be virtual BSS */
          i5DmUpdateAPCaps(pdmif->ifname, pdmif);
        }
      } else {
        i5DmUpdateAPCaps(pdmif->ifname, pdmif);
      }

      i5TlvAPRadioBasicCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId,
        pdmif->ApCaps.RadioCaps.maxBSSSupported, pdmif->ApCaps.RadioCaps.List,
        pdmif->ApCaps.RadioCaps.Len);
      if (pdmif->ApCaps.HTCaps) {
        i5TlvAPHTCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId, pdmif->ApCaps.HTCaps);
      }
      if (pdmif->ApCaps.VHTCaps.Valid) {
        i5TlvAPVHTCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId, pdmif->ApCaps.VHTCaps.TxMCSMap,
          pdmif->ApCaps.VHTCaps.RxMCSMap, pdmif->ApCaps.VHTCaps.CapsEx, pdmif->ApCaps.VHTCaps.Caps);
      }
      if (pdmif->ApCaps.HECaps.Valid) {
        i5TlvAPHECapabilitiesTypeInsert(pmsg, pdmif->InterfaceId, &pdmif->ApCaps.HECaps);
	i5TlvAPWiFi6CapabilitiesTypeInsert(pmsg, pdmif->InterfaceId, &pdmif->ApCaps.WiFi6Caps);
      }
    i5TlvAPRadioAdvancedCapabilitiesTypeInsert(pmsg, pdmif);
    }
    pdmif = pdmif->ll.next;
  }

  i5Tlv1905LayerSecurityCapabilityTypeInsert(pmsg);
  i5TlvProfile2APCapabilityInsert(pmsg, &pdevice->p2ApCap);
  /* After sending the AP capability update the byte_cntr_unit. So, from this time all the
   * units(bytes or kbytes or mbytes) to this device should be in byte_cntr_unit
   */
  if (pDestDevice && (pDestDevice->profile >= ieee1905_map_profile1)) {
    pDestDevice->byte_cntr_unit = pdevice->p2ApCap.byte_cntr_unit;
  }

  rc |= i5TlvChannelScanCapabilitiesTypeInsert(pmsg);

  interval = I5_SEC_MSEC((i5_config.ap_cap_collection_time - old_col_time));
  i5TlvMetricCollectionIntervalTypeInsert(pmsg, interval);

  /* insert cac capability TLV */
  if (i5_config.cbs.prepare_cac_capabilities) {
    if (!pdevice->cac_cap_info_buf) {
      pdevice->cac_cap_info_buf = (uint8*)malloc(I5_PACKET_BUF_LEN_512);
      if (!pdevice->cac_cap_info_buf) {
        i5TraceDirPrint("Malloc failed cac capability buffer\n");
        goto end;
      }

      bzero(pdevice->cac_cap_info_buf, I5_PACKET_BUF_LEN_512);
      i5Trace("prepare cac capability : \n");
      i5_config.cbs.prepare_cac_capabilities(
        &pdevice->cac_cap_info_buf, &pdevice->cac_cap_info_len);
    }
    i5TlvCacCapabilitiesTypeInsert(pmsg, pdevice->cac_cap_info_buf, pdevice->cac_cap_info_len);
  }
  i5TlvWiFi7AgentCapabilitiesTypeInsert(pmsg, pdevice);
  i5TlvEHTOperationsTypeInsert(pmsg, pdevice);

end:
  i5TlvDeviceInventoryTypeInsert(pmsg);

  if (early) {
    i5TlvSupportedCipherSuitesInsert(pmsg);
    i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
      i5MessageEarlyAPCapabilityReportValue, NULL);
  } else {
    i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
      i5MessageAPCapabilityReportValue, NULL);
  }

  /* end */
  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

/* Receive Early AP Capability Report Message */
void i5MessageEarlyAPCapabilityReportReceive(i5_message_type *pmsg)
{
  i5MessageAllAPCapabilityReportReceive(pmsg, 1);
}

/* Receive AP Capability Report Message */
void i5MessageAPCapabilityReportReceive(i5_message_type *pmsg)
{
  i5MessageAllAPCapabilityReportReceive(pmsg, 0);
}

/* Receive Early or Normal AP Capability Report Message */
void i5MessageAllAPCapabilityReportReceive(i5_message_type *pmsg, bool early)
{
  int rc = 0;
  i5_dm_device_type *pdevice = pmsg->pDevice;
  unsigned char *src_mac_addr;
  unsigned int interval = 0;
  unsigned short message_identifier;
  int message_type;

  message_identifier = i5MessageIdentifierGet(pmsg);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);

  if (early) {
    i5Trace("Received Early AP Capability Report Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
      I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
    message_type = i5MessageEarlyAPCapabilityReportValue;
  } else {
    i5Trace("Received AP Capability Report Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
      I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
    message_type = i5MessageAPCapabilityReportValue;
    /* Free the original message for which report is received */
    i5MessageRemoveRetryMsg(pmsg, message_identifier);
  }

  if (pdevice == NULL) {
    i5TraceError("Neighbour device does not exist\n");
    i5MessageFree(pmsg);
    return;
  }

  i5VendorInformMessageRecieve(pmsg, message_type,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);
  rc |= i5TlvAPCapabilitiesTypeExtract(pmsg, pdevice);
  rc |= i5TlvAKMSuiteCapabilitiesTypeExtract(pmsg, &pdevice->dev_akm_suites);
  rc |= i5TlvAPRadioBasicCapabilitiesTypeExtract(pmsg, pdevice, early);
  rc |= i5TlvAPHTCapabilitiesTypeExtract(pmsg, pdevice);
  rc |= i5TlvAPVHTCapabilitiesTypeExtract(pmsg, pdevice);
  rc |= i5TlvAPHECapabilitiesTypeExtract(pmsg, pdevice);
  rc |= i5TlvAPWiFi6CapabilitiesTypeExtract(pmsg, pdevice);

  rc |= i5TlvChannelScanCapabilitiesTypeExtract(pmsg);
  if ((rc == 0) && I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    /* Controller Create Empty Channel Scan Results Using Channel Scan Capabilities,
       * and store it to Current Device. To Save Result for Onboot Channel Scan for this Agent
       */
    i5DmStoreEmptyChScanResultsFmCapabilities(pdevice);
  }
  i5Tlv1905LayerSecurityCapabilityTypeExtract(pmsg);
  rc |= i5TlvCacCapabilitiesTypeExtract(pmsg, pdevice);

  i5TlvMetricCollectionIntervalTypeExtract(pmsg, &interval);
  i5TlvDeviceInventoryTypeExtract(pmsg, pdevice);
  rc |= i5TlvWiFi7AgentCapabilitiesTypeExtract(pmsg, pdevice);
  i5TlvEHTOperationsTypeExtract(pmsg, pdevice);
  if (early) {
    i5TlvSupportedCipherSuitesExtract(pmsg, pdevice);
  }

  i5VendorInformMessageRecieve(pmsg, message_type,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (!early) {
    pdevice->flags &= ~I5_CONFIG_FLAG_QUERY_AP_CAPS;
  }

  i5MessageFree(pmsg);
}

/* Send Multi AP policy configuration message to a device */
void i5MessageMultiAPPolicyConfigRequestSend(i5_dm_device_type *pdevice)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pbss;

  if (!pdevice || !pdevice->psock) {
    i5TraceError("device or psock is NULL\n");
    return;
  }
  psock = pdevice->psock;

  pmsg = i5MessageCreate(psock, pdevice->DeviceId, I5_PROTO);
  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5Trace("Sending Multi AP Policy Config Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
            I5_MAC_PRM(pdevice->DeviceId),
            i5_config.last_message_identifier, psock->u.sll.ifname);

    i5PacketHeaderInit(pmsg->ppkt, i5MessageMultiAPPolicyConfigRequestValue, i5_config.last_message_identifier);
    i5TlvSteeringPolicyTypeInsert(pmsg, pdevice, &i5_config.policyConfig);
    i5TlvMetricReportingPolicyTypeInsert(pmsg, pdevice, &i5_config.policyConfig);

    i5TlvChannelScanReportingPolicyTypeInsert(pmsg, &i5_config.policyConfig);

    i5TlvQoSManagementPolicyTypeInsert(pmsg, &i5_config.policyConfig.qosmgmt_config);

    if (i5_config.policyConfig.unsuccessful_assoc_config.report_flag &
        MAP_UNSUCCESSFUL_ASSOC_FLAG_REPORT) {
      i5TlvUnsuccessfulAssociationPolicyTypeInsert(pmsg, &i5_config.policyConfig);
    }

    /* Send traffic separation policy irrespective of enabled or disabled. This is required if the
     * traffic separation disabled at later point of time
     */
    i5TlvDefault8021QSettingsTypeInsert(pmsg, &i5_config.policyConfig);
    i5TlvTrafficSeparationPolicyTypeInsert(pmsg, &i5_config.policyConfig);

    /* For all the interfaces in this device */
    for (pdmif = pdevice->interface_list.ll.next; pdmif; pdmif = pdmif->ll.next) {
      /* For each BSS in a interface */
      for (pbss = pdmif->bss_list.ll.next; pbss; pbss = pbss->ll.next) {
        if (!I5_IS_BSS_BACKHAUL(pbss->mapFlags)) {
          continue;
        }
        if (I5_IS_BSS_PROF1_DISALLOWED(pbss->mapFlags) ||
          I5_IS_BSS_PROF2_DISALLOWED(pbss->mapFlags)) {
          i5TlvBackhaulBSSConfigurationTypeInsert(pmsg, pbss->BSSID,
            pbss->mapFlags);
        }
      }
    }

    i5Trace("Sending Vendor Specific TLV in AP Policy Config Request Message "
        "to " I5_MAC_DELIM_FMT " %04x on %s\n",
        I5_MAC_PRM(pdevice->DeviceId), i5_config.last_message_identifier, psock->u.sll.ifname);

    i5VendorInformMessageSend(pdevice->DeviceId, pmsg,
      i5MessageMultiAPPolicyConfigRequestValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  }
}

/* Receive Multi AP policy configuration message */
void i5MessageMultiAPPolicyConfigReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;
  unsigned short policy_flag = 0;
  int rc = 0;
  uint ts_policy_count;

  ieee1905_vendor_data msg_data;
  bzero(&msg_data, sizeof(msg_data));

  i5Trace("Received  Multi AP Policy Config Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  i5_config.self_flags |= I5_CFG_SELF_FLAG_MAP_POLICY_CFG_RCVD;

  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageMultiAPPolicyConfigRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc = i5TlvSteeringPolicyTypeExtract(pmsg);
  if (rc == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_STEER;
  }
  rc = i5TlvMetricReportingPolicyTypeExtract(pmsg);
  if (rc == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_METRIC_REPORT;
  }

  rc = i5TlvUnsuccessfulAssociationPolicyTypeExtract(pmsg, &i5_config.policyConfig);
  if (rc == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_UNSUCCESSFUL_ASSOCIATION;
  }
  rc = i5TlvChannelScanReportingPolicyTypeExtract(pmsg);
  if (rc == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_CHSCAN_REPORT;
  }
  rc = i5TlvQoSManagementPolicyTypeExtract(pmsg, &i5_config.policyConfig.qosmgmt_config);
  if (rc == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_QOSMGMT_POLICY;
  }

  if (policy_flag & MAP_POLICY_TYPE_FLAG_METRIC_REPORT) {

    rc = i5TlvVendorSpecificTypeExtract(pmsg, i5MessageTlvExtractWithReset,
      i5MessageVendorTlvExtractRemoveHeader, &msg_data.vendorSpec_msg, &msg_data.vendorSpec_len,
      I5_BRCM_VNDR_OUI);
    if ((rc == 0) && (msg_data.vendorSpec_msg != NULL)) {

      i5Trace("Received Vendor Specific TLV in Policy Config Request Message %04x on %s\n",
        i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
    }
  }

  /* Keep the old traffic separation policy count */
  ts_policy_count = i5_config.policyConfig.ts_policy_list.count;
  if (i5TlvTrafficSeparationPolicyTypeExtract(pmsg) == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_TS_POLICY;
    i5_config.self_flags |= I5_CFG_SELF_FLAG_TS_POLICY_IN_MAP_POLICY_CFG;
  } else {
    i5_config.self_flags &= ~I5_CFG_SELF_FLAG_TS_POLICY_IN_MAP_POLICY_CFG;
  }
  if (i5TlvDefault8021QSettingsTypeExtract(pmsg) == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_TS_8021QSET;
  }

  /* If there is no traffic separation policy in M2 and also if we didn't get any traffic
   * separation policy in MultiAP plicy config message, and in local agent, the traffic separation
   * is enabled, then we need to remove the policy
   */
  if (!(policy_flag & MAP_POLICY_TYPE_FLAG_TS_POLICY) &&
    (i5DmIsM2ReceivedByAnyOneWirelessInterface() &&
    !I5_IS_TS_POLICY_RECVD_IN_M2_OR_ASSOC(i5_config.self_flags)) &&
    (i5_config.policyConfig.ts_policy_list.count > 0)) {
    i5TraceInfo("There is no traffic separation policy now. policy_flag[0x%x] Self_flags[0x%x] "
      "Number of TS SSIDs[%d]\n", policy_flag, i5_config.self_flags,
      i5_config.policyConfig.ts_policy_list.count);
    i5DmTSPolicyCleanup(&i5_config.policyConfig.ts_policy_list);
    ieee1905_glist_init(&i5_config.policyConfig.ts_policy_list);
    /* To remove just add the flag saying we got the traffic separation policy and application
     * will take care of removing it when the callback is called by seeing number of policies
     * received as zero
     */
    policy_flag |= (MAP_POLICY_TYPE_FLAG_TS_POLICY | MAP_POLICY_TYPE_FLAG_TS_8021QSET);
  }

  /* If the old traffic separation policy count is 0 and the new count is also 0, then no need
   * to process that policy. This is to prevent processing traffic separation policy when the
   * controller sends empty TLVs
   */
  if ((ts_policy_count == 0) && (i5_config.policyConfig.ts_policy_list.count == 0)) {
    policy_flag &= ~(MAP_POLICY_TYPE_FLAG_TS_POLICY | MAP_POLICY_TYPE_FLAG_TS_8021QSET);
  }

  if (i5TlvBackhaulBSSConfigurationTypeExtract(pmsg) == 0) {
    policy_flag |= MAP_POLICY_TYPE_FLAG_BACKHAUL_BSS;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageMultiAPPolicyConfigRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

#ifdef MULTIAP_PLUGFEST
  /* For Multi-AP agent initiated RSSI based steering */
  if ((policy_flag & MAP_POLICY_TYPE_FLAG_STEER) && I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5MessagRSSIBasedSteering();
  }
#endif /* MULTIAP_PLUGFEST */

  /* Process the AP Metric Reporting Policy */
  if ((policy_flag & MAP_POLICY_TYPE_FLAG_METRIC_REPORT) && I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5DmProcessAPMetricReportingPolicy();
  }

  /* Process the Channel Scan Reporting Policy */
  if ((policy_flag & MAP_POLICY_TYPE_FLAG_CHSCAN_REPORT) && I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5DmProcessChannelScanReportingPolicy();
  }

  if (i5_config.cbs.configure_policy) {
    i5_config.cbs.configure_policy(&i5_config.policyConfig, policy_flag, &msg_data);
  }

  /* Process and Send the Error Response message in Profile 2 network */
  if (i5_config.err_code_list.count > 0) {
    i5MessageErrorResponseSend(pmsg);
  }

  i5MessageFree(pmsg);
}

/* Send Client Capability Query message to a Multi AP Devcice */
void i5MessageClientCapabilityQuerySend (i5_socket_type *psock, unsigned char *neighbor_al_mac_address, unsigned char *mac, unsigned char *bssid)
{
  i5_message_type *pmsg;

  if (i5DmIsMacNull(neighbor_al_mac_address) || i5DmIsMacNull(mac) || i5DmIsMacNull(bssid)) {
    i5TraceError("Empty MAC\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5Trace("Sending Client Capability Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
            I5_MAC_PRM(neighbor_al_mac_address),
            i5_config.last_message_identifier, psock->u.sll.ifname);

    i5PacketHeaderInit(pmsg->ppkt, i5MessageClientCapabilityQueryValue, i5_config.last_message_identifier);
    i5TlvClientInfoTypeInsert(pmsg, mac, bssid);

    i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
      i5MessageClientCapabilityQueryValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  }
}

void i5MessageClientCapabilityQueryReceive(i5_message_type *pmsg)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  unsigned char mac[MAC_ADDR_LEN] = {0}, bssid[MAC_ADDR_LEN] = {0};
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received Client Capability Query Message %04x on %s\n", message_identifier, pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientCapabilityQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvClientInfoTypeExtract(pmsg, mac, bssid);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientCapabilityQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);
  if (rc != 0) {
    i5Trace("Failed to parse TLV of Message %04x\n", message_identifier);
    goto end;
  }

  i5MessageClientCapabilityReportSend(pmsg, mac, bssid, rc);

end:
  i5MessageFree(pmsg);
}

/* Send Client Capability Report Message */
void i5MessageClientCapabilityReportSend(i5_message_type *pmsg_req, unsigned char *mac,
  unsigned char *bssid, int rc)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_bss_type *pbss;
  i5_dm_clients_type *pclient;
  i5TlvClientCapabilityReporResultCode_Values_t res = i5TlvClientCapabilityReporResultCode_Success;
  ieee1905_tlv_err_codes_t err = ieee1905_tlv_err_reserved;
  unsigned char *frame = NULL;
  unsigned short frame_len = 0;

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5Trace("Sending Client Capability Report Message %04x on %s\n", i5MessageIdentifierGet(pmsg_req),
    pmsg_req->psock->u.sll.ifname);
  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageClientCapabilityReportValue,
    i5MessageIdentifierGet(pmsg_req));
  i5TlvClientInfoTypeInsert(pmsg, mac, bssid);
  if (rc != 0) {
    res = i5TlvClientCapabilityReporResultCode_Failure;
    err = ieee1905_tlv_err_client_cap_report_error;
  } else {
    pbss = i5DmFindBSSFromDevice(pdevice, bssid);
    if (pbss == NULL) {
      res = i5TlvClientCapabilityReporResultCode_Failure;
      err = ieee1905_tlv_err_sta_not_associated;
    } else {
      pclient  = i5DmFindClientInBSS(pbss, mac);
      if (pclient == NULL) {
        res = i5TlvClientCapabilityReporResultCode_Failure;
        err = ieee1905_tlv_err_sta_not_associated;
      } else {
        frame = pclient->assoc_frame;
        frame_len = pclient->assoc_frame_len;
      }
    }
  }
  i5TlvClientCapabilityReportTypeInsert(pmsg, res, frame, frame_len);
  if (err != ieee1905_tlv_err_reserved) {
    i5TlvErrorCodeTypeInsert(pmsg, err, mac);
  }

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageClientCapabilityReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

void i5MessageClientCapabilityReportReceive(i5_message_type *pmsg)
{
  int rc = 0;
  ieee1905_tlv_err_codes_t err;
  i5TlvClientCapabilityReporResultCode_Values_t res;
  unsigned char mac[MAC_ADDR_LEN], bssid[MAC_ADDR_LEN], err_sta_mac[MAC_ADDR_LEN];
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  /* Free the original message for which report is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Client Capability Report Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientCapabilityReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvClientInfoTypeExtract(pmsg, mac, bssid);
  if (rc == 0) {
    rc |= i5TlvClientCapabilityReportTypeExtract(pmsg, i5MessageSrcMacAddressGet(pmsg), mac, bssid,
      &res);
    if (rc != 0) {
      i5Trace("BSSID["I5_MAC_DELIM_FMT"] STA["I5_MAC_DELIM_FMT"] Failed to parse "
        "Client Capability Report TLV of Message %04x\n",
        I5_MAC_PRM(bssid), I5_MAC_PRM(mac), message_identifier);
    } else if (res != i5TlvClientCapabilityReporResultCode_Success) {
      rc |= i5TlvErrorCodeTypeExtract(pmsg, &err, err_sta_mac);
      if (rc == 0) {
        i5Trace("BSSID["I5_MAC_DELIM_FMT"] STA["I5_MAC_DELIM_FMT"] Error Code %d\n",
          I5_MAC_PRM(bssid), I5_MAC_PRM(mac), err);
      } else {
        i5Trace("BSSID["I5_MAC_DELIM_FMT"] STA["I5_MAC_DELIM_FMT"] Failed to parse "
          "Error Code TLV of Message %04x\n",
          I5_MAC_PRM(bssid), I5_MAC_PRM(mac), message_identifier);
      }
    }
  } else {
    i5Trace("Failed to parse Client Info TLV of Message %04x\n", message_identifier);
  }
  i5VendorInformMessageRecieve(pmsg, i5MessageClientCapabilityReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Send Client Steering Rquuest message to a Multi AP Device */
void i5MessageClientSteeringRequestSend(i5_dm_device_type *device,
  ieee1905_steer_req *steer_req, ieee1905_vendor_data *vndr_msg_data)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  /* Check if the steering opportunity is there for the device or not if the request is
   * steering opportunity
   */
  if (IEEE1905_IS_STEER_OPPORTUNITY(steer_req->request_flags)) {
    if (!i5DmIsSteerOpportunity(device)) {
      i5TraceError("Steering Opportunity not there\n");
      return;
    }
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Client Steering Request Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Client Steering Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageClientSteeringRequestValue, i5_config.last_message_identifier);

  if ((device->profile >= ieee1905_map_profile1) &&
    (steer_req->profile >= map_steer_req_profile2)) {
    i5TlvProfile2SteeringRequestTypeInsert(pmsg, steer_req);
  } else {
    i5TlvSteeringRequestTypeInsert(pmsg, steer_req);
  }
  /* Insert Vendor Specific TLV Data if exists, in Message */
  if (vndr_msg_data && vndr_msg_data->vendorSpec_len > 0) {
    i5Trace("Sending Vendor Specific TLV in Client Steering Request Message "
      "%04x on %s\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

    i5TlvVendorSpecificTypeInsert(pmsg, vndr_msg_data->vendorSpec_msg,
      vndr_msg_data->vendorSpec_len, I5_BRCM_VNDR_OUI);
  }

  i5VendorInformMessageSend(device->DeviceId, pmsg, i5MessageClientSteeringRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);

  /* Now create the steering opportunity timer if the request is steering opportunity */
  if (IEEE1905_IS_STEER_OPPORTUNITY(steer_req->request_flags)) {
    i5DmSteerOpportunityTimer(device, steer_req->opportunity_window);
  }
}

#ifdef MULTIAP_PLUGFEST

/* Get all the STAs to steer */
static void i5MessageGetAllSTAsToSteer(ieee1905_steer_req *steer_req)
{
  i5_dm_device_type *pdmdev;
  i5_dm_bss_type *pdmbss;
  i5_dm_clients_type *pdmclient;
  ieee1905_sta_list *sta_info;

  pdmdev = i5DmGetSelfDevice();
  if (NULL == pdmdev) {
    return;
  }

  pdmbss = i5DmFindBSSFromDevice(pdmdev, steer_req->source_bssid);
  if (pdmbss == NULL) {
    i5TraceDirPrint("BSS " I5_MAC_DELIM_FMT " Not Found\n", I5_MAC_PRM(steer_req->source_bssid));
    return;
  }

  /* For each cleint in BSS */
  pdmclient = (i5_dm_clients_type *)pdmbss->client_list.ll.next;
  while (pdmclient != NULL) {
    /* Add the STA to sta list */
    sta_info = (ieee1905_sta_list*)malloc(sizeof(*sta_info));
    if (!sta_info) {
      i5TraceDirPrint("malloc error\n");
      return;
    }
    eacopy(pdmclient->mac, sta_info->mac);
    ieee1905_glist_append(&steer_req->sta_list, (dll_t*)sta_info);
    pdmclient = pdmclient->ll.next;
  }
}

/* Find BSS for a STA */
static i5_dm_bss_type *i5MessageFindBSSForSTA()
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss;

  while (device != NULL) {
    if (!i5DmDeviceIsSelf(device->DeviceId)) {
      /* Get any BSS from this device */
      /* For each interface in device */
      pdmif = (i5_dm_interface_type *)device->interface_list.ll.next;
      while (pdmif != NULL) {

        /* For each BSS in interface */
        pdmbss = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
        if (pdmbss != NULL) {
          return pdmbss;
        }
        pdmif = pdmif->ll.next;
      }
    }
    device = device->ll.next;
  }

  return NULL;
}

/* Find BSS for all STAs */
static void i5MessageFindBSSForAllSTAs(ieee1905_steer_req *steer_req)
{
  dll_t *item_p, *next_p;
  ieee1905_sta_list *staInfo;
  ieee1905_bss_list *bssInfo;
  i5_dm_bss_type *pdmbss;
  i5_dm_interface_type *pdmif;
  chanspec_t chanspec = 0;
  unsigned short rclass = 0;

  /* For each STA in the STA list */
  for (item_p = dll_head_p(&steer_req->sta_list.head);
    !dll_end(&steer_req->sta_list.head, item_p);
    item_p = next_p) {
    next_p = dll_next_p(item_p);
    staInfo = (ieee1905_sta_list*)item_p;
    pdmbss = i5MessageFindBSSForSTA();
    if (pdmbss == NULL) {
      i5Trace("Unable to find BSS for STA " I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(staInfo->mac));
      return;
    }

    i5Trace("For STA "I5_MAC_DELIM_FMT" BSS Is "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(staInfo->mac), I5_MAC_PRM(pdmbss->BSSID));
    bssInfo = (ieee1905_bss_list*)malloc(sizeof(*bssInfo));
    if (!bssInfo) {
      i5TraceDirPrint("malloc error\n");
      return;
    }
    pdmif = (i5_dm_interface_type*)I5LL_PARENT(pdmbss);
    eacopy(pdmbss->BSSID, bssInfo->bssid);
    i5WlCfgGetRclass(pdmif->ifname, pdmif->chanspec, &rclass);
    bssInfo->target_op_class = (unsigned char)rclass;
    chanspec = pdmif->chanspec;
    bssInfo->target_channel = wf_chspec_ctlchan(chanspec);
    bssInfo->reason_code = 9; /* Transitioning to a premium AP */
    ieee1905_glist_append(&steer_req->bss_list, (dll_t*)bssInfo);
  }
}

/* To update the steer request structure to find the BSS. Just for test event */
static void i5MessageUpdateSteerReqStructForMAPPlugfest(ieee1905_steer_req *steer_req)
{
  /* If the STA list is empty needs to steer all the STAs */
  if (steer_req->sta_list.count == 0) {
    i5MessageGetAllSTAsToSteer(steer_req);
  }

  /* If the BSS count is 1 and if it is wildcard delete the BSS and find the BSS for STAs */
  if (steer_req->bss_list.count == 1) {
    ieee1905_bss_list *bssInfo = (ieee1905_bss_list*)dll_head_p(&steer_req->bss_list.head);
    if (bssInfo && (i5DmIsMacNull(bssInfo->bssid) || i5DmIsMacWildCard(bssInfo->bssid))) {
      ieee1905_glist_delete(&steer_req->bss_list, (dll_t*)bssInfo);
      free(bssInfo);
    }
  }

  /* If there is no BSS find the BSS for all the STAs */
  if (steer_req->bss_list.count == 0) {
    i5MessageFindBSSForAllSTAs(steer_req);
  }
}

/* Agent initiated RSSI based steering */
static void i5MessagRSSIBasedSteering()
{
  dll_t *item_p, *next_p;
  i5_dm_device_type *pdmdev;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss;
  ieee1905_bss_steer_config *bssCfg;
  ieee1905_steer_req steer_req;

  pdmdev = i5DmGetSelfDevice();
  if (NULL == pdmdev) {
    return;
  }

  /* For each STA in the STA list */
  for (item_p = dll_head_p(&i5_config.policyConfig.steercfg_bss_list.head);
    !dll_end(&i5_config.policyConfig.steercfg_bss_list.head, item_p);
    item_p = next_p) {
    next_p = dll_next_p(item_p);
    bssCfg = (ieee1905_bss_steer_config*)item_p;

    pdmif = i5DmInterfaceFind(pdmdev, bssCfg->mac);
    if (pdmif == NULL) {
      continue;
    }

    /* Agent-initiated Steering Disallowed */
    if (bssCfg->policy == 0) {
      continue;
    }

    /* For all the BSS in the interface issue steer request */
    pdmbss = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
    while (pdmbss != NULL) {
      if (pdmbss->ClientsNumberOfEntries > 0) {
        bzero(&steer_req, sizeof(steer_req));
        /* Initialize sta and bss list */
        ieee1905_glist_init(&steer_req.sta_list);
        ieee1905_glist_init(&steer_req.bss_list);
        steer_req.profile = map_steer_req_profile2; /* In Plugfest it will be MBO STAs */
	eacopy(pdmbss->BSSID, steer_req.source_bssid);
        steer_req.request_flags |= IEEE1905_STEER_FLAGS_RSSI;
        i5MessageUpdateSteerReqStructForMAPPlugfest(&steer_req);
        i5_config.cbs.steer_req(&steer_req);
        i5DmSteerRequestInfoFree(&steer_req);
      }
      pdmbss = pdmbss->ll.next;
    }
  }

}
#endif /* MULTIAP_PLUGFEST */

/* Process Client Steering Request Message */
void i5MessageClientSteeringRequestReceive(i5_message_type *pmsg)
{
  ieee1905_steer_req steer_req;
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received Client Steering Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);

  bzero(&steer_req, sizeof(steer_req));
  eacopy(src_mac_addr, steer_req.neighbor_al_mac);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientSteeringRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  /* If the STA supports MBO then it will have Profile-2 Steering Request TLV. So, if the
   * steering request extract fails, check for profile-2 steering request TLV
   */
  rc = i5TlvSteeringRequestTypeExtract(pmsg, &steer_req);
  if (rc != 0) {
    rc = i5TlvProfile2SteeringRequestTypeExtract(pmsg, &steer_req);
    if (rc != 0) {
      i5Trace("Failed to parse Steering Request TLV of Message %04x\n",
        i5MessageIdentifierGet(pmsg));
      goto end;
    }
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageClientSteeringRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  /* If the steer request callback is registered call it */
  if (i5_config.cbs.steer_req) {
#ifdef MULTIAP_PLUGFEST
    i5MessageUpdateSteerReqStructForMAPPlugfest(&steer_req);
#endif /* MULTIAP_PLUGFEST */
    i5_config.cbs.steer_req(&steer_req);
  }

end:
  /* Free the memory allocated for STAs and BSSs */
  i5DmSteerRequestInfoFree(&steer_req);

  i5MessageFree(pmsg);
}

/* Send Steering completed message */
void i5MessageSteeringCompletedSend(i5_socket_type *psock, unsigned char *neighbor_al)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  /* If it is not agent dont send steering completed message */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5TraceError("Device " I5_MAC_FMT " does not support Multi AP Agent functionality\n",
      I5_MAC_PRM(i5_config.i5_mac_address));
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Steering Completde Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Steering Completed Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageSteeringCompletedValue,
    i5_config.last_message_identifier);

  i5VendorInformMessageSend(neighbor_al, pmsg, i5MessageSteeringCompletedValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Process Steering Completed Message */
void i5MessageSteeringCompletedReceive(i5_message_type *pmsg)
{
  i5_dm_device_type *device = pmsg->pDevice;

  i5Trace("Received Steering Completed Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg)), i5MessageIdentifierGet(pmsg),
    pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    goto end;
  }

  if (!I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    i5TraceError("Device " I5_MAC_FMT " does not support Multi AP Controller functionality\n",
      I5_MAC_PRM(i5_config.i5_mac_address));
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageSteeringCompletedValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));

  /* Close the steering opprotunity timer for this device */
  i5DmDeviceSteerOpportunityTimeout(device);

end:
  i5MessageFree(pmsg);
}

/* Send Client Association Control Rquuest message to a Multi AP Device */
void i5MessageClientAssociationControlRequestSend(i5_dm_device_type *device,
  ieee1905_block_unblock_sta *block_unblock_sta)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Client Association Control Request Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Client Association Control Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageClientAssociationControlRequestValue,
    i5_config.last_message_identifier);
  i5TlvClientAssociationControlRequestTypeInsert(pmsg, block_unblock_sta);

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageClientAssociationControlRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Send ACK to Client Association Control Request message, loop for all associated clients, add
 * error code TLV for each associated client present in block unblock sta list while sending the
 * Ack message
 */
static int i5MessagSendClientAssociationControlRequestAck(i5_message_type *pmsg_req,
  ieee1905_block_unblock_sta *block_unblock_sta)
{
  i5_message_type* pmsg = NULL;
  i5_dm_device_type *pdevice = NULL;
  i5_dm_bss_type *pbss;
  i5_dm_clients_type *pclient = NULL;
  ieee1905_sta_list *staInfo;
  dll_t *item_p, *next_p;

  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5Message1905AckValue, i5MessageIdentifierGet(pmsg_req));

  /* If any of the STAs specified in a Client Association Control Request TLV message with
   * Association Control field set to 0x00 (indicating Client Blocking) is associated with the
   * BSSID field specified in the same TLV (an error scenario), then for each of those associated
   * STAs, the Multi-AP Agent shall include an Error Code TLV
   */
  if (block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_BLOCK) {
    pdevice = i5DmGetSelfDevice();
    if (!pdevice) {
      i5TraceError("Local device does not exist\n");
      goto end;
    }

    pbss = i5DmFindBSSFromDevice(pdevice, block_unblock_sta->source_bssid);
    if (pbss == NULL) {
      i5TraceError("Local BSS["I5_MAC_DELIM_FMT"] Not exists in Device["I5_MAC_DELIM_FMT"]\n",
        I5_MAC_PRM(block_unblock_sta->source_bssid), I5_MAC_PRM(pdevice->DeviceId));
      goto end;
    }

    /* Traverse each STA MAC address in list. If the client is associated,
     * then add error code TLV
     */
    for (item_p = dll_head_p(&block_unblock_sta->sta_list.head);
      !dll_end(&block_unblock_sta->sta_list.head, item_p);
      item_p = next_p) {

      next_p = dll_next_p(item_p);
      staInfo = (ieee1905_sta_list*)item_p;

      pclient = i5DmFindClientInBSS(pbss, staInfo->mac);
      if (pclient) {
        i5TraceInfo("STA["I5_MAC_DELIM_FMT"] present in assoc list of BSS["I5_MAC_DELIM_FMT"] "
          "Device["I5_MAC_DELIM_FMT"]\n",
          I5_MAC_PRM(staInfo->mac), I5_MAC_PRM(block_unblock_sta->source_bssid),
          I5_MAC_PRM(pdevice->DeviceId));
        i5TlvErrorCodeTypeInsert(pmsg, ieee1905_tlv_err_sta_associated, staInfo->mac);
        /* Remove the STA item from list */
        ieee1905_glist_delete(&block_unblock_sta->sta_list, item_p);
        free(item_p);
      }
    }
  }

end:

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5Message1905AckValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
  return 0;
}

/* Process Client Steering Request Message */
void i5MessageClientAssociationControlRequestReceive(i5_message_type *pmsg)
{
  ieee1905_block_unblock_sta block_unblock_sta;
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received Client Association Control Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  bzero(&block_unblock_sta, sizeof(block_unblock_sta));

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientAssociationControlRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvClientAssociationControlRequestTypeExtract(pmsg, &block_unblock_sta);

  i5VendorInformMessageRecieve(pmsg, i5MessageClientAssociationControlRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  /* Send the acknowledgement */
  i5MessagSendClientAssociationControlRequestAck(pmsg, &block_unblock_sta);

  /* If the steer request callback is registered call it */
  if (i5_config.cbs.block_unblock_sta_req) {
    i5_config.cbs.block_unblock_sta_req(&block_unblock_sta);
  }

  i5DmBlockUnblockInfoFree(&block_unblock_sta);

  i5MessageFree(pmsg);
}

/* Send Client steering BTM Report to the controller */
void i5MessageClientSteeringBTMReportSend(ieee1905_btm_report *btm_report)
{
  i5_message_type *pmsg;
  i5_dm_device_type *device = btm_report->pDeviceController;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Client Steering BTM Report Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Client Steering BTM Report Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageClientSteeringBTMReportValue,
    i5_config.last_message_identifier);
  i5TlvSteeringBTMReportTypeInsert(pmsg, btm_report);

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageClientSteeringBTMReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Process Client Steering BTM report Message */
void i5MessageClientSteeringBTMReportReceive(i5_message_type *pmsg)
{
  ieee1905_btm_report btm_report;
  int rc = 0;
  unsigned char *src_mac_addr;

  bzero(&btm_report, sizeof(btm_report));

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Client Steering BTM Report Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientSteeringBTMReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvSteeringBTMReportTypeExtract(pmsg, &btm_report);

  i5VendorInformMessageRecieve(pmsg, i5MessageClientSteeringBTMReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc == 0 && i5_config.cbs.steering_btm_rpt) {
     i5_config.cbs.steering_btm_rpt(&btm_report);
  }

  i5MessageFree(pmsg);
}

/* Send Higher Layer Data Payload to a Multi AP Devcice */
void i5MessageHigherLayerDataMessageSend (i5_socket_type *psock,
  unsigned char *neighbor_al_mac_address, i5HigherLayerProtocolField_Values protocol,
  unsigned char *data, unsigned int data_len)
{
  i5_message_type *pmsg;

  if (i5DmIsMacNull(neighbor_al_mac_address)) {
    i5TraceError("Empty Neighbor AL MAC\n");
    return;
  }

  if (data_len <= 0) {
    i5TraceError("No data to send\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Higher Layer Data Payload Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Higher Layer Data Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al_mac_address),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageHigherLayerDataValue, i5_config.last_message_identifier);
  i5TlvHigherLayerDataTypeInsert(pmsg, protocol, data, data_len);

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageHigherLayerDataValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive Higher Layer Data Payload */
void i5MessageHigherLayerDataReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Higher Layer Data Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageHigherLayerDataValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvHigherLayerDataTypeExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageHigherLayerDataValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Send 1905 ACK Message */
void i5Message1905AckSend(i5_message_type *pmsg_req)
{
  i5_dm_device_type *pdevice;
  i5_message_type *pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req),
    I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for ACK Message");
     return;
  }

   i5Trace("Sending 1905 Ack Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(i5MessageSrcMacAddressGet(pmsg_req)),
          i5MessageIdentifierGet(pmsg_req), pmsg_req->psock->u.sll.ifname);

  pdevice = pmsg_req->pDevice;
  if (pdevice) {
    pdevice->psock = pmsg_req->psock;
  }

  /* get socket for local_interface_mac */
  i5PacketHeaderInit(pmsg->ppkt, i5Message1905AckValue, i5MessageIdentifierGet(pmsg_req));

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5Message1905AckValue, NULL);

  i5TlvEndOfMessageTypeInsert (pmsg);

  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

/* Receive 1905 Ack Message */
void i5Message1905AckReceive(i5_message_type *pmsg)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);

  i5Trace("Received 1905 Ack Message %04x on %s\n", message_identifier, pmsg->psock->u.sll.ifname);

  i5VendorInformMessageRecieve(pmsg, i5Message1905AckValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));

  /* Free the original message for which ack is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  i5MessageFree(pmsg);
}

void i5MessageUnsupportedCommonReceive(i5_message_type *pmsg)
{
  i5TraceError("Received Unsupported Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  i5MessageFree(pmsg);
}

/* Send Channel Preference Query message to a Multi AP Devcice */
void i5MessageChannelPreferenceQuerySend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg != NULL) {
    i5_config.last_message_identifier++;
    i5Trace("Sending Channel Preference Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
      I5_MAC_PRM(neighbor_al_mac_address),
      i5_config.last_message_identifier, psock->u.sll.ifname);

    i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelPreferenceQueryValue, i5_config.last_message_identifier);

    i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
      i5MessageChannelPreferenceQueryValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  }
}

/* Receive Channel Preference Query Message */
void i5MessageChannelPreferenceQueryReceive(i5_message_type *pmsg)
{
  unsigned short message_identifier = i5MessageIdentifierGet(pmsg);
  i5Trace("Received Channel Preference Query Message %04x on %s\n",
    message_identifier, pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelPreferenceQueryValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));

  /* send solicited channel preference report */
  i5MessageChannelPreferenceReportSend(pmsg->psock, i5MessageSrcMacAddressGet(pmsg),
    i5MessageIdentifierGet(pmsg), TRUE);

end:
  i5MessageFree(pmsg);
}

unsigned char i5MessagePrepareChannelPreferencebuffer(unsigned char reg_class_count,
  ieee1905_chan_pref_rc_map *rc_chan_pref, unsigned char* chan_pref_buf)
{
  int i = 0, j, k;

  if (!chan_pref_buf) {
    return 0;
  }

  /* Add preference data to a character buffer */
  chan_pref_buf[i++] = reg_class_count;
  for(k = 0;
    (k < reg_class_count) && ((i + 2 + rc_chan_pref[k].count * 2) < I5_RADIO_CAP_SIZE);
    k++) {
    chan_pref_buf[i++] = rc_chan_pref[k].regclass;
    chan_pref_buf[i++] = rc_chan_pref[k].count;
    for (j = 0; j < rc_chan_pref[k].count; j++) {
      chan_pref_buf[i++] = rc_chan_pref[k].channel[j];
    }
    chan_pref_buf[i++] = rc_chan_pref[k].pref << 4 | rc_chan_pref[k].reason;
  }
  /* return length of the buffer */
  return i;
}
/* Send Channel Preference Report Message */
void i5MessageChannelPreferenceReportSend(i5_socket_type *psock, unsigned char *dst_mac,
  unsigned short msg_token, bool solicited_msg)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  uint8 *pbuf_cac_complete_info = NULL;
  uint8 *pbuf_cac_status_info = NULL;
  uint32 payload_len = 0;
  uint16 cac_status_payload_len = 0;
  unsigned short pkt_token;
  unsigned char free_msg = 1;

  if (!psock || !dst_mac) {
    i5TraceError("Invalid argument to send channel prefernce report to controller \n");
    return;
  }

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  pmsg = i5MessageCreate(psock, dst_mac, I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  pkt_token = solicited_msg ? msg_token : ++i5_config.last_message_identifier;
  i5Trace("Sending Channel Preference Report Message %04x on %s\n", pkt_token, psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelPreferenceReportValue, pkt_token);

  for (pdmif = (i5_dm_interface_type *)pdevice->interface_list.ll.next;
    pdmif != NULL; pdmif = pdmif->ll.next) {
    unsigned char *chan_pref_buf;
    unsigned char len = 0;
    ieee1905_chan_pref_rc_map_array LocalChanPrefs;

    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }

    bzero(&LocalChanPrefs, sizeof(LocalChanPrefs));

    chan_pref_buf = (unsigned char *)malloc(I5_RADIO_CAP_SIZE);
    if (NULL == chan_pref_buf) {
      i5TraceError("Malloc failed channel preference buffer\n");
      goto end;
    }

    if (i5_config.cbs.prepare_channel_pref) {
      i5_config.cbs.prepare_channel_pref(pdmif, &LocalChanPrefs);
    }
    if (LocalChanPrefs.rc_count > 0) {
      len = i5MessagePrepareChannelPreferencebuffer(LocalChanPrefs.rc_count,
        LocalChanPrefs.rc_map, chan_pref_buf);
      i5TlvChannelPreferenceTypeInsert(pmsg, pdmif->InterfaceId, chan_pref_buf, len);
    }
    if (LocalChanPrefs.rc_map) {
      free(LocalChanPrefs.rc_map);
    }
    free(chan_pref_buf);
  }

  /* Add cac completion TLV:
   * TODO: get dynamic method to calculate number of radios being
   * requested for CAC request, accordingly allocate the buffer
   */
  pbuf_cac_complete_info = (uint8*)malloc(I5_PACKET_BUF_LEN_512);
  if (!pbuf_cac_complete_info) {
      i5TraceDirPrint("Malloc failed cac complete buffer\n");
      goto end;
  }
  bzero(pbuf_cac_complete_info, I5_PACKET_BUF_LEN_512);

  if (i5_config.cbs.prepare_cac_complete) {
    i5_config.cbs.prepare_cac_complete(&pbuf_cac_complete_info, &payload_len);
  }

  i5Trace("Debug: before add cac complete, msg length[%d] \n", pmsg->ppkt->length);

  if (payload_len) {
    i5TlvCacCompletionTypeInsert(pmsg, pbuf_cac_complete_info, payload_len);
  }

  i5Trace("Debug: after add cac complete, msg length[%d] \n", pmsg->ppkt->length);

  /* Add cac status TLV */
  pbuf_cac_status_info = (uint8*)malloc(I5_PACKET_BUF_LEN_1024);
  if (!pbuf_cac_status_info) {
      i5TraceDirPrint("Malloc failed cac status buffer\n");
      goto end;
  }
  bzero(pbuf_cac_status_info, I5_PACKET_BUF_LEN_1024);

  if (i5_config.cbs.prepare_cac_status) {
    i5_config.cbs.prepare_cac_status(&pbuf_cac_status_info, &cac_status_payload_len);
  }

  i5Trace("Debug: before add cac status report, msg length[%d] \n", pmsg->ppkt->length);

  i5TlvCacStatusReportTypeInsert(pmsg, pbuf_cac_status_info, cac_status_payload_len);
  i5TlvEHTOperationsTypeInsert(pmsg, pdevice);

  i5Trace("Debug: after add cac status TLV, msg length[%d] \n", pmsg->ppkt->length);

  i5VendorInformMessageSend(dst_mac, pmsg, i5MessageChannelPreferenceReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);

  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
  free_msg = 0; /* Do not free the message as the retry timer is created */

end:
  if (pbuf_cac_complete_info) {
    free(pbuf_cac_complete_info);
  }

  if (pbuf_cac_status_info) {
    free(pbuf_cac_status_info);
  }

  if (free_msg) {
   i5MessageFree(pmsg);
  }
}

/* Receive Channel Preference Report Message */
void i5MessageChannelPreferenceReportReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;
  unsigned short message_identifier;
  i5_dm_device_type *pdevice = pmsg->pDevice;

  message_identifier = i5MessageIdentifierGet(pmsg);

  i5Message1905AckSend(pmsg);

  /* Free the original message for which response is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Channel Preference Report Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageChannelPreferenceReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvChannelPreferenceTypeExtract(pmsg, 0, NULL);
  rc |= i5TlvCacCompletionTypeExtract(pmsg);
  rc |= i5TlvCacStatusTypeExtract(pmsg);
  i5TlvEHTOperationsTypeExtract(pmsg, pdevice);

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelPreferenceReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

void i5MessageChannelPreferenceReportSendUnsolicited(i5_dm_device_type *pdevice,
  unsigned char *data, unsigned short data_len)
{
  i5_message_type *pmsg;
  unsigned char *buf;
  int count;
  i5_socket_type *psock;

  if ( pdevice == NULL ) {
    i5TraceError("Neighbor device does not exist\n");
    return;
  }

  psock = pdevice->psock;

  pmsg = i5MessageCreate(psock, pdevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for channel preference Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Channel Preference Report Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(pdevice->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelPreferenceReportValue, i5_config.last_message_identifier);

  if (data && data_len > 0) {
    buf = malloc(data_len/2);
    for (count = 0; count < (data_len / 2); count++) {
      unsigned int tmp;
      sscanf((char *)(data + 2 * count), "%02x", &tmp);
      buf[count] =  (unsigned char)tmp;
    }
    i5MessageInsertTlv(pmsg, buf, data_len/2);
    free(buf);
  }

  i5VendorInformMessageSend(pdevice->DeviceId, pmsg,
    i5MessageChannelPreferenceReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

void i5MessageChannelSelectionRequestSend(i5_dm_device_type *pdevice, unsigned char *data,
  unsigned short data_len, unsigned char *ifr_mac, ieee1905_eht_op_type *EHTOp)
{
  i5_message_type *pmsg;
  unsigned char *buf;
  int count;
  i5_socket_type *psock;
  i5_dm_interface_type *pdmif;

  if ( pdevice == NULL ) {
    i5TraceError("Neighbor device does not exist\n");
    return;
  }

  psock = pdevice->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, pdevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for channel selection Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Channel selection request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(pdevice->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelSelectionRequestValue, i5_config.last_message_identifier);

  if (data && data_len > 0) {
    buf = malloc(data_len/2);
    for (count = 0; count < (data_len / 2); count++) {
      unsigned int tmp;
      sscanf((char *)(data + 2 * count), "%02x", &tmp);
      buf[count] =  (unsigned char)tmp;
    }
    i5MessageInsertTlv(pmsg, buf, data_len/2);
    free(buf);
  } else {
       i5Trace("Sending channel selection request without preference TLV\n");
  }

  /* If EHT Operations fields pesent, send the EHT Operations TLV */
  if (ifr_mac && EHTOp && (EHTOp->flags & I5_EHT_OP_FLAG_DIS_SUBCH_VALID)) {
    pdmif = i5DmInterfaceFind(pdevice, ifr_mac);
    if (pdmif) {
      i5TlvEHTOperationsTypeInsertOneIfr(pmsg, pdmif, EHTOp);
    }
  }

  i5VendorInformMessageSend(pdevice->DeviceId, pmsg,
    i5MessageChannelSelectionRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

i5_message_type *i5MessageChannelSelectionRequestCreate(i5_dm_device_type *pdevice)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (pdevice == NULL ) {
    i5TraceError("Neighbor device does not exist\n");
    return NULL;
  }

  psock = pdevice->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return NULL;
  }

  pmsg = i5MessageCreate(psock, pdevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for channel selection Message");
     return NULL;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Channel selection request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(pdevice->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelSelectionRequestValue, i5_config.last_message_identifier);

  return pmsg;
}

/* Receive Channel Selection Request Message */
void i5MessageChannelSelectionRequestReceive(i5_message_type *pmsg)
{
  int rc = 0;
  int8 resp_code = I5_CHAN_SEL_RESP_CODE_ACCEPT;
  unsigned char *src_mac_addr;
  /* Now with static puncturing, the channel selection request can come only with the EHT Operations
   * TLV. In that case the operating channel report will be sent from wbd_slave upon getting the
   * event from firmware after triggering the CSA. So, here operating channel report will be sent
   * only if it has channel preference TLV or Transmit power TLV. This is just to avoid sending
   * multiple operating channel reports. One for changing channel and one after applying
   * static puncturing.
   */
  int is_send_op_ch_rpt = 0;

  i5Trace("Received  Channel Selecetion Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageChannelSelectionRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5MessageReset(pmsg);
  rc |= i5TlvChannelPreferenceTypeExtract(pmsg, 1, &is_send_op_ch_rpt);
  i5Trace(" rc[%d] after parsing channel preference TLV \n", rc);
  rc |= i5TlvTransmitPowerLimitTypeExtract(pmsg, &is_send_op_ch_rpt);
  rc |= i5TlvEHTOperationsTypeExtract(pmsg, i5DmGetSelfDevice());

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelSelectionRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    resp_code = I5_CHAN_SEL_RESP_CODE_DECLINE_2;
  }
  i5MessageChannelSelectionResponseSend(pmsg, resp_code);
  if (is_send_op_ch_rpt && i5_config.cbs.send_opchannel_rpt) {
    i5_config.cbs.send_opchannel_rpt();
  }
end:

  i5MessageFree(pmsg);
}

/* Send Channel Selection Response Message */
void i5MessageChannelSelectionResponseSend(i5_message_type *pmsg_req, int8 resp_code)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  int8 iter_resp_code;

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5Trace("Sending Channel Selection Response Message %04x on %s\n", i5MessageIdentifierGet(pmsg_req), pmsg_req->psock->u.sll.ifname);
  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelSelectionResponseValue, i5MessageIdentifierGet(pmsg_req));

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {

    iter_resp_code = resp_code;

    /* If the disbaled sub channel bitmap was present in channel selection response, insert EHT
     * operations tlv in this message
     */
    if (I5_IS_IFR_DIS_SUB_CHAN(pdmif->flags)) {
      i5TlvEHTOperationsTypeInsertOneIfr(pmsg, pdmif, &pdmif->self_data->EHTOp);
    }

    /* Send chan select resp if agent recieved EHT operation TLV with Disabled_Subchannel_Bitmap
     * and without channel preference TLV
     */
    if (I5_IS_IFR_DIS_SUB_CHAN(pdmif->flags) &&
      (pdmif->chan_sel_resp_code == I5_CHAN_SEL_RESP_CODE_NONE)) {
      iter_resp_code = I5_CHAN_SEL_RESP_CODE_ACCEPT;
    } else if (!(pdmif->chan_sel_resp_code > I5_CHAN_SEL_RESP_CODE_NONE)) {
      /* Send Chan Select Resp, only for Requested Interfaces */
      pdmif->flags &= ~I5_FLAG_IFR_DIS_SUB_CHAN;
      continue;
    }

    /* If Resp_Code is sent from caller, Send it directly */
    if (pdmif->chan_sel_resp_code == I5_CHAN_SEL_RESP_CODE_ACCEPT) {
      if ((pdmif->bss_list.ll.next == NULL) || !pdmif->isConfigured) {
        /* override resp_code with error as interface is not operational Yet */
        iter_resp_code = I5_CHAN_SEL_RESP_CODE_DECLINE_2;
      }
    /* Decline because request would prevent operation of a currently operating backhaul link
    * (where backhaul STA and BSS share a radio)
    */
    } else if (pdmif->chan_sel_resp_code > I5_CHAN_SEL_RESP_CODE_ACCEPT) {
      iter_resp_code = pdmif->chan_sel_resp_code;
    }
    i5TlvChannelSelectionResponseTypeInsert(pmsg, pdmif->InterfaceId, iter_resp_code);
    pdmif->flags &= ~I5_FLAG_IFR_DIS_SUB_CHAN;
  }

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageChannelSelectionResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

/* Receive Channel Selection Response Message */
void i5MessageChannelSelectionResponseReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);

  /* Free the original message for which response is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Channel Selecetion Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageChannelSelectionResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvChannelSelectionResponseTypeExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelSelectionResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Receive Operating Channel Report Message */
void i5MessageOperatingChannelReportReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Operating Channel Report Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageOperatingChannelReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvOperatingChannelReportTypeExtract(pmsg, pmsg->pDevice);
  rc |= i5TlvEHTOperationsTypeExtract(pmsg, pmsg->pDevice);

  i5VendorInformMessageRecieve(pmsg, i5MessageOperatingChannelReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Prepare the client association control request for all the BSS except the source and target.
 * In case of mlo clients sending of client assoc control message to the target device is skipped.
 */
int i5MessagePrepareandSendClientAssociationControl(ieee1905_client_assoc_cntrl_info *assoc_cntrl)
{
  i5_dm_interface_type *pdmif, *pdmtargetIfr;
  i5_dm_bss_type *pdmbss, *pdmtargetBss;
  i5_dm_device_type *pdevice, *pdmtargetDevice = NULL;
  ieee1905_block_unblock_sta block_unblock_sta;
  ieee1905_sta_list *sta_info;
  i5_dm_clients_type *pdmclient;

  /* Prepare the block/unblock STA structure to send client association control message */
  bzero(&block_unblock_sta, sizeof(block_unblock_sta));
  block_unblock_sta.unblock = assoc_cntrl->unblock;
  block_unblock_sta.time_period = assoc_cntrl->time_period;
  ieee1905_glist_init(&block_unblock_sta.sta_list);
  sta_info = (ieee1905_sta_list*)malloc(sizeof(*sta_info));
  if (!sta_info) {
    i5TraceDirPrint("malloc error\n");
    goto end;
  }

  eacopy(assoc_cntrl->sta_mac, sta_info->mac);
  ieee1905_glist_append(&block_unblock_sta.sta_list, (dll_t*)sta_info);

  /* For mlo client skip sending assoc control to target device */
  pdmclient = i5DmFindClientInDevice(i5_dm_network_topology.selfDevice, assoc_cntrl->sta_mac, NULL);
  if (!pdmclient) {
    i5TraceError("Could not find client matching "I5_MAC_DELIM_FMT" in self device\n",
      I5_MAC_PRM(assoc_cntrl->sta_mac));
    goto end;
  }

  if (I5_CLIENT_IS_MLO(pdmclient)) {
    pdmtargetBss = i5DmFindAPMLDFromNetwork(assoc_cntrl->trgt_bssid, -1);
    if (!pdmtargetBss) {
      i5TraceError("Could not find bss matching "I5_MAC_DELIM_FMT" in topology\n",
        I5_MAC_PRM(assoc_cntrl->trgt_bssid));
      goto end;
    }
    pdmtargetIfr = (i5_dm_interface_type*)pdmtargetBss->ll.parent;
    pdmtargetDevice = (i5_dm_device_type*)pdmtargetIfr->ll.parent;
  }

  /* For each multiap device in the network. */
  foreach_i5glist_item(pdevice, i5_dm_device_type, i5_dm_network_topology.device_list) {
    if (pdevice == pdmtargetDevice) {
      continue;
    }
    /* For each interface in the device */
    foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
      /* For each BSS in the interface */
      foreach_i5glist_item(pdmbss, i5_dm_bss_type, pdmif->bss_list) {

        /* If the BSSID is not source BSS and target BSS send client association control message */
        if (eacmp(pdmbss->BSSID, assoc_cntrl->source_bssid) &&
          eacmp(pdmbss->BSSID, assoc_cntrl->trgt_bssid)) {
            /* Copy the BSSID */
            eacopy(pdmbss->BSSID, block_unblock_sta.source_bssid);

            /* For self device call the callback */
            if (i5DmDeviceIsSelf(pdevice->DeviceId)) {
              i5_config.cbs.block_unblock_sta_req(&block_unblock_sta);
            } else {
              i5MessageClientAssociationControlRequestSend(pdevice, &block_unblock_sta);
            }
        }
      }
    }
  }

end:
  i5DmBlockUnblockInfoFree(&block_unblock_sta);
  return 0;
}

/* Send AP Metrics Query Message to an agent. All the BSSIDs are stored in the linear array */
void i5MessageAPMetricsQuerySend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address,
  unsigned char *bssids, unsigned char count)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for AP Metrics Query Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Ap Metrics Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al_mac_address),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageAPMetricsQueryValue, i5_config.last_message_identifier);
  i5TlvAPMetricQueryTypeInsert(pmsg, bssids, count);

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageAPMetricsQueryValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive AP Metrics Query */
void i5MessageAPMetricsQueryReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char count = 0, radio_count = 0;
  unsigned char *bssids = NULL, *radio_macs = NULL;
  unsigned char *src_mac_addr;

  i5Trace("Received AP Metrics Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageAPMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvAPMetricQueryTypeExtract(pmsg, &bssids, &count);

  /* This is R2 TLV, if the AP Metrics Query is sent from R1 device, this TLV will not present
   * So check only for error in extraction
   */
  if (i5TlvAPRadioIndentifierTypeExtract(pmsg, &radio_macs, &radio_count) == -1) {
    i5TraceError("Failed to extract the TLV\n");
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageAPMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    goto end;
  }

  /* Send one AP Metrics TLV for each of the BSSs specified in the query and one Radio Metrics TLV
   * for each of the radios specified in the query in the AP metric response
   */
  i5MessageAPMetricsResponseSend(pmsg, bssids, count, radio_macs, radio_count);

end:
  if (bssids) {
    free(bssids);
  }
  i5MessageFree(pmsg);
}

/* Insert AP Metrics, AP Extended Metrics TLVs. Also based on policy insert associated STA
 * link metrics and associated STA traffic stats TLVs
 */
static int i5MessageReportAPMetricBSS(i5_message_type *pmsg, i5_dm_bss_type *pbss,
  ieee1905_ifr_metricrpt *metricrpt, i5_dm_device_type *pDeviceNeighbor,
  ieee1905_glist_t *mlo_sta_list)
{
  int rc = 0;
  i5_dm_clients_type *pdmclient;
  i5_dm_interface_type *pdmif = (i5_dm_interface_type*)I5LL_PARENT(pbss);
  i5_dm_device_type *pdevice = (i5_dm_device_type *)I5LL_PARENT(pdmif);
  unsigned char incl_trfc_stat = 0, incl_lnk_mtrc = 0, incl_wifi6_sta_status = 0;
  ieee1905_vendor_data msg_data;
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  bzero(&msg_data, sizeof(msg_data));

  if (pDeviceNeighbor == NULL) {
    i5TraceInfo("Failed to find Destination Device["I5_MAC_DELIM_FMT"]\n",
      I5_MAC_PRM(i5MessageDstMacAddressGet(pmsg)));
      return rc;
  }

  /* get the latest stats from WBD */
  if (i5_config.cbs.ap_metric) {
    i5_config.cbs.ap_metric(pbss->ifname, pbss->BSSID, &pbss->APMetric);
  }

  rc |= i5TlvAPMetricsTypeInsert(pmsg, pbss->BSSID, pbss->ClientsNumberOfEntries,
    &pbss->APMetric, &pdmif->ifrMetric);
  rc |= i5TlvAPExtendedMetricsTypeInsert(pmsg, pbss, pDeviceNeighbor);

  if (I5_BSS_IS_MLO_ENAB(pbss) || I5_BSS_IS_PSEUDO_MLO_ENAB(pbss)) {
    /* get the affiliated AP metrics */
    if (i5_config.cbs.get_affiliated_ap_metric) {
      i5_config.cbs.get_affiliated_ap_metric(pbss);
    }

    rc |= i5TlvAffiliatedAPMetricsInsert(pmsg, pbss, pDeviceNeighbor);
  }

  /* if the Metric Reporting Policy TLV has Associated STA Traffic Stats Inclusion Policy set to 1
   * for a specified radio, include Associated STA Traffic Stats.
   * if the Metric Reporting Policy TLV has Associated STA Link Metrics Inclusion Policy set to 1
   * for a specified radio, include Associated STA Link Metrics.
   */
  if (!metricrpt) {
    return rc;
  }

  incl_trfc_stat = metricrpt->sta_mtrc_policy_flag & MAP_STA_MTRC_TRAFFIC_STAT;
  incl_lnk_mtrc = metricrpt->sta_mtrc_policy_flag & MAP_STA_MTRC_LINK_MTRC;
  incl_wifi6_sta_status = metricrpt->sta_mtrc_policy_flag & MAP_STA_MTRC_WIFI6_STA_STATUS;
  if (incl_trfc_stat || incl_lnk_mtrc || incl_wifi6_sta_status) {
    /* Allocate Dynamic mem for Vendor data from Lib */
    msg_data.vendorSpec_msg = (unsigned char *)calloc(1, IEEE1905_MAX_VNDR_DATA_BUF);
    if (!msg_data.vendorSpec_msg) {
      i5TraceDirPrint("calloc error\n");
      rc = -1;
      goto end;
    }

    /* For all the associated clients */
    pdmclient = (i5_dm_clients_type *)pbss->client_list.ll.next;
    while (pdmclient != NULL) {
      bzero(msg_data.vendorSpec_msg, IEEE1905_MAX_VNDR_DATA_BUF);
      msg_data.vendorSpec_len = 0;

      /* Get the stats */
      i5WlmGetAssociatedSTALinkMetric(NULL, pdmclient, NULL, &msg_data);

      /* include Associated STA Traffic Stats and link metrics */
      if (incl_trfc_stat || incl_lnk_mtrc) {

        if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
          foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
            pdmclient->mld_conf->affiliated_stas) {
            if (!eacmp(affiliated_sta->bssid, pbss->BSSID)) {
              if (incl_trfc_stat) {
                /* one Associated STA Traffic Stats TLV for each STA MLD that has any Affiliated STA
                 * linked to an Affiliated AP on that radio
                 */
                if (!mlo_sta_list || !i5DmIsMACInList(mlo_sta_list, pdmclient->mac)) {
                  rc |= i5TlvAssociatedSTATrafficStatsTypeInsert(pmsg, pdmclient->mac,
                    &pdmclient->traffic_stats, pDeviceNeighbor);
		  if (mlo_sta_list) {
                    i5DmAddMACInList(mlo_sta_list, pdmclient->mac);
		  }
                }
                /* one Affiliated STA Metrics TLV for Affiliated STA linked to an Affiliated AP */
                i5TlvAffiliatedSTAMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                  &affiliated_sta->affiliated_metric, pDeviceNeighbor);
              }

              /* Include link metrics stats */
              if (incl_lnk_mtrc) {
                /* one Associated STA Link Metrics TLV and one Associated STA Extended Link Metrics
                 * TLV for each Affiliated STA linked to an Affiliated AP operating on that radio
                 */
                if (i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                  affiliated_sta->bssid, &pdmclient->link_metric, pdmif->link_id,
                  &affiliated_sta->affiliated_metric) != 0) {
                  goto end;
                }
                if (i5TlvAssociatedSTAExtendedLinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                  affiliated_sta->bssid, &pdmclient->link_metric, pdmif->link_id,
                  &affiliated_sta->affiliated_metric) != 0) {
                  goto end;
                }
              }
            }
          }
        } else {

          /* Include traffic stats */
          if (incl_trfc_stat) {
            /* one Associated STA Traffic Stats TLV for each STA not operating as a MLD associated
             * to a BSS being reported on that radio
             */
            rc |= i5TlvAssociatedSTATrafficStatsTypeInsert(pmsg, pdmclient->mac,
              &pdmclient->traffic_stats, pDeviceNeighbor);
          }

          /* Include link metrics stats */
          if (incl_lnk_mtrc) {
            /* one Associated STA Link Metrics TLV and one Associated STA Extended Link Metrics TLV
             * for each STA not operating as a MLD associated to a BSS being reported on that radio
             */
            rc |= i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, pdmclient->mac, pbss->BSSID,
              &pdmclient->link_metric, -1, NULL);
            rc |= i5TlvAssociatedSTAExtendedLinkMetricsTypeInsert(pmsg, pdmclient->mac, pbss->BSSID,
              &pdmclient->link_metric, -1, NULL);
          }
        }
      }

      /* include Associated Wi-Fi6 STA Status Report */
      if (incl_wifi6_sta_status) {
        rc |= i5TlvAssociatedWiFi6STAStatusReportTypeInsert(pmsg, pdmclient->mac,
          &pdmclient->wifi6_sta_status);
      }
      if (incl_lnk_mtrc) {
        /* Insert Vendor Specific TLV Data, in Message */
        if (msg_data.vendorSpec_len > 0) {
          i5Trace("Sending Vendor Specific TLV in AP Metrics Response Message "
            "%04x on %s\n", i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

          i5TlvVendorSpecificTypeInsert(pmsg, msg_data.vendorSpec_msg, msg_data.vendorSpec_len,
            I5_BRCM_VNDR_OUI);
        }
      }
      pdmclient = pdmclient->ll.next;
    }
  }

  /* For AAP include affiliated metrics TLV for this link */
  if ((incl_trfc_stat || incl_lnk_mtrc) && I5_BSS_IS_MLO_ENAB(pbss) &&
    !I5_IFR_IS_MAIN_LINK(pdmif)) {
    i5_dm_bss_type *i5_bss = i5DmFindMainMLOBSSFromAuxBSS(pdevice, pbss);
    if (i5_bss == NULL) {
      i5TraceDirPrint(" Error Getting main bss at line[%d] %s\n", __LINE__, __FUNCTION__);
      goto end;
    }
    foreach_i5glist_item(pdmclient, i5_dm_clients_type, i5_bss->client_list) {
      /* one Affiliated STA Metrics TLV for Affiliated STA linked to an Affiliated AP */
      if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
        i5WlmGetAssociatedSTALinkMetric(NULL, pdmclient, NULL, NULL);
        foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
          pdmclient->mld_conf->affiliated_stas) {
          if (!eacmp(affiliated_sta->bssid, pbss->BSSID)) {
            /* Include traffic stats */
            if (incl_trfc_stat) {
              /* include Associated STA Traffic Stats */
              if (!mlo_sta_list || !i5DmIsMACInList(mlo_sta_list, pdmclient->mac)) {
                rc |= i5TlvAssociatedSTATrafficStatsTypeInsert(pmsg, pdmclient->mac,
                  &pdmclient->traffic_stats, pDeviceNeighbor);
		if (mlo_sta_list) {
                  i5DmAddMACInList(mlo_sta_list, pdmclient->mac);
                }
              }
              /* include Affiliated STA metrics for this link */
              i5TlvAffiliatedSTAMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                &affiliated_sta->affiliated_metric, pDeviceNeighbor);
            }

            /* Include link metrics stats */
            if (incl_lnk_mtrc) {
              /* one Associated STA Link Metrics TLV and one Associated STA Extended Link Metrics
               * TLV for each Affiliated STA linked to an Affiliated AP operating on that radio
               */
              if (i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                affiliated_sta->bssid, &pdmclient->link_metric, pdmif->link_id,
                &affiliated_sta->affiliated_metric) != 0) {
                goto end;
              }
              if (i5TlvAssociatedSTAExtendedLinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
                affiliated_sta->bssid, &pdmclient->link_metric, pdmif->link_id,
                &affiliated_sta->affiliated_metric) != 0) {
                goto end;
              }
            }
          }
        }
      }
    }
  }

end:
  /* Free Dynamic mem for Vendor data */
  if (msg_data.vendorSpec_msg) {
    free(msg_data.vendorSpec_msg);
  }
  return rc;
}

/* Send AP Metrics Response Message. All the BSSIDs and ifrMACs are stored in the linear array */
static void i5MessageAPMetricsResponseSend(i5_message_type *pmsg_req, unsigned char *bssids,
  unsigned char count, unsigned char *radio_macs, unsigned char radio_count)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_bss_type *pbss;
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_ifr_metricrpt *metricrpt = NULL;
  int i, j, found = 0, rc = 0;

  BCM_REFERENCE(rc);

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5Trace("Sending AP Metrics Response Message %04x on %s\n", i5MessageIdentifierGet(pmsg_req),
    pmsg_req->psock->u.sll.ifname);
  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageAPMetricsResponseValue, i5MessageIdentifierGet(pmsg_req));

  /* If radio macs provided send radio matric TLVs as well */
  if (radio_count > 0 && radio_macs) {
    for (i = 0; i < radio_count; i++) {
      pdmif = i5DmInterfaceFind(pdevice, &radio_macs[i * MAC_ADDR_LEN]);
      if (pdmif == NULL) {
        continue;
      }

      /* get the interface metric */
      if (i5_config.cbs.interface_metric) {
        i5_config.cbs.interface_metric(pdmif->ifname, pdmif->InterfaceId, &pdmif->ifrMetric);
      }
      rc |= i5TlvRadioMetricsTypeInsert(pmsg, pdmif->InterfaceId, &pdmif->ifrMetric);
    }
  }

  /* If bssids provided send AP metrics TLV */
  if (count > 0 && bssids) {
    ieee1905_glist_t mlo_sta_list;

    /* Initialize MLO STA List */
    ieee1905_glist_init(&mlo_sta_list);

    for (i = 0; i < count; i++) {
      pbss = i5DmFindBSSFromDevice(pdevice, &bssids[i * MAC_ADDR_LEN]);
      if (pbss == NULL)
        continue;

      pdmif = (i5_dm_interface_type*)I5LL_PARENT(pbss);

      /* If the interface MAC is present in the radio_macs list, then getting the interface metric
       * is not required as it is already got before inseting the radio metrics TLV
       */
      found = 0;
      for (j = 0; radio_macs && (j < radio_count); j++) {
        if (memcmp(pdmif->InterfaceId, &radio_macs[j * MAC_ADDR_LEN], MAC_ADDR_LEN) == 0) {
          found = 1;
          break;
        }
      }
      if (!found) {
        /* get the interface metric */
        if (i5_config.cbs.interface_metric) {
          i5_config.cbs.interface_metric(pdmif->ifname, pdmif->InterfaceId, &pdmif->ifrMetric);
        }
      }
      metricrpt = i5DmFindMetricReportPolicy(pdmif->InterfaceId);
      /* Insert AP Metrics, AP Extended Metrics TLVs. Also based on policy insert associated STA
       * link metrics and associated STA traffic stats TLVs
       */
      if (i5MessageReportAPMetricBSS(pmsg, pbss, metricrpt, pmsg_req->pDevice, &mlo_sta_list)
        != 0) {
        i5DmGlistCleanup(&mlo_sta_list);
        goto end;
      }
    }
    i5DmGlistCleanup(&mlo_sta_list);
  }

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageAPMetricsResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);

end:
  i5MessageFree(pmsg);
}

/* Send AP Metrics Response Message. ifrMAC can be NULL. In that case send for all interfaces */
void i5MessageAPMetricsUnsolicitatedResponseSend(i5_dm_device_type *pDeviceNeighbor,
  unsigned char *ifrMAC)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_bss_type *pbss;
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_ifr_metricrpt *metricrpt = NULL;
  ieee1905_glist_t mlo_sta_list;
  int rc = 0;

  BCM_REFERENCE(rc);

  if (!pDeviceNeighbor || !pDeviceNeighbor->psock) {
    i5TraceError("Neighbor device or psock is NULL\n");
    return;
  }

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Unsolicitated AP Metrics Response Message %04x on %s\n",
    i5_config.last_message_identifier, ((i5_socket_type*)pDeviceNeighbor->psock)->u.sll.ifname);
  pmsg = i5MessageCreate((i5_socket_type*)pDeviceNeighbor->psock, pDeviceNeighbor->DeviceId,
    I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageAPMetricsResponseValue, i5_config.last_message_identifier);

  if (ifrMAC != NULL) {
    /* If interface is provided */
    pdmif = i5DmInterfaceFind(pdevice, ifrMAC);
    if (pdmif == NULL) {
      goto end;
    }

    /* Initialize MLO STA List */
    ieee1905_glist_init(&mlo_sta_list);

    /* get the interface metric */
    if (i5_config.cbs.interface_metric) {
      i5_config.cbs.interface_metric(pdmif->ifname, pdmif->InterfaceId, &pdmif->ifrMetric);
    }
    rc |= i5TlvRadioMetricsTypeInsert(pmsg, pdmif->InterfaceId, &pdmif->ifrMetric);

    metricrpt = i5DmFindMetricReportPolicy(pdmif->InterfaceId);

    /* For all the BSS */
    foreach_i5glist_item(pbss, i5_dm_bss_type, pdmif->bss_list) {
      /* Insert AP Metrics, AP Extended Metrics TLVs. Also based on policy insert associated STA
       * link metrics and associated STA traffic stats TLVs
       */
      if (i5MessageReportAPMetricBSS(pmsg, pbss, metricrpt, pDeviceNeighbor, &mlo_sta_list) != 0) {
        i5DmGlistCleanup(&mlo_sta_list);
        goto end;
      }
    }
    i5DmGlistCleanup(&mlo_sta_list);
  } else {
    /* Initialize MLO STA List */
    ieee1905_glist_init(&mlo_sta_list);

    /* Send for all the BSS in the device */
    foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
      if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
        continue;
      }
      /* get the interface metric */
      if (i5_config.cbs.interface_metric) {
        i5_config.cbs.interface_metric(pdmif->ifname, pdmif->InterfaceId, &pdmif->ifrMetric);
      }
      rc |= i5TlvRadioMetricsTypeInsert(pmsg, pdmif->InterfaceId, &pdmif->ifrMetric);

      metricrpt = i5DmFindMetricReportPolicy(pdmif->InterfaceId);
      /* For all the BSS */
      foreach_i5glist_item(pbss, i5_dm_bss_type, pdmif->bss_list) {
        /* Insert AP Metrics, AP Extended Metrics TLVs. Also based on policy insert associated STA
         * link metrics and associated STA traffic stats TLVs
         */
        if (i5MessageReportAPMetricBSS(pmsg, pbss, metricrpt, pDeviceNeighbor, &mlo_sta_list) != 0) {
          i5DmGlistCleanup(&mlo_sta_list);
          goto end;
        }
      }
    }
    i5DmGlistCleanup(&mlo_sta_list);
  }

  i5VendorInformMessageSend(pDeviceNeighbor->DeviceId, pmsg,
    i5MessageAPMetricsResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);

end:
  i5MessageFree(pmsg);
}

/* Receive AP Metrics Response */
void i5MessageAPMetricsResponseReceive(i5_message_type *pmsg)
{
  int sta_found = 0;
  i5_dm_device_type *pdevice = pmsg->pDevice;
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);

  /* Free the original message for which response is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received AP Metrics Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
  if (pdevice == NULL) {
    i5TraceError("Neighbour device does not exist\n");
    goto end;
  }

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  i5VendorInformMessageRecieve(pmsg, i5MessageAPMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5TlvAPMetricsTypeExtract(pmsg, 0);
  i5TlvAPExtendedMetricsTypeExtract(pmsg, pdevice);
  i5TlvRadioMetricsTypeExtract(pmsg, pdevice);
  i5TlvAssociatedSTATrafficStatsTypeExtract(pmsg);
  i5TlvAssociatedSTALinkMetricsTypeExtract(pmsg, &sta_found, AP_METRICS_RESP);
  i5TlvAssociatedSTAExtendedLinkMetricsTypeExtract(pmsg);
  i5TlvAssociatedWiFi6STAStatusReportTypeExtract(pmsg);
  i5TlvAffiliatedAPMetricsExtract(pmsg);
  i5TlvAffiliatedSTAMetricsTypeExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageAPMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

end:
  i5MessageFree(pmsg);
}

/* Send Associated STA Link Metrics query to an agent */
void i5MessageAssociatedSTALinkMetricsQuerySend(i5_socket_type *psock,
  unsigned char *neighbor_al_mac_address, unsigned char *mac)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Associated STA Link Metrics Query Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Associated STA Link Metrics Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al_mac_address),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageAssociatedSTALinkMetricsQueryValue,
    i5_config.last_message_identifier);
  i5TlvSTAMACAddressTypeInsert(pmsg, mac);

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageAssociatedSTALinkMetricsQueryValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive Associated STA Link Metrics query */
void i5MessageAssociatedSTALinkMetricsQueryReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char mac[MAC_ADDR_LEN];
  unsigned char *src_mac_addr;

  i5Trace("Received Associated STA Link Metrics Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageAssociatedSTALinkMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvSTAMACAddressTypeExtract(pmsg, mac);

  i5VendorInformMessageRecieve(pmsg, i5MessageAssociatedSTALinkMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0)
    goto end;

  i5MessageAssociatedSTALinkMetricsResponseSend(pmsg->psock, i5MessageSrcMacAddressGet(pmsg),
    i5MessageIdentifierGet(pmsg), mac, 1);

end:
  i5MessageFree(pmsg);
}

/* Send Associated STA Link Metrics Response. All the STA MAC are stored in the linear array */
void i5MessageAssociatedSTALinkMetricsResponseSend(i5_socket_type *psock,
  unsigned char *neighbor_al_mac_address, unsigned short msgIndentifier, unsigned char *macs,
  unsigned char count)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *i5_ifr;
  i5_dm_bss_type *i5_bss;
  i5_dm_clients_type *pclient;
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;
  unsigned char found = 0;
  int i;

  /* Initialize Vendor data */
  ieee1905_vendor_data msg_data;
  bzero(&msg_data, sizeof(msg_data));

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pdevice = i5DmGetSelfDevice();
  if ( pdevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return;
  }

  i5Trace("Sending Associated STA Link Metrics Response Message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(neighbor_al_mac_address), msgIndentifier, psock->u.sll.ifname);
  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageAssociatedSTALinkMetricsResponseValue, msgIndentifier);
    /* Allocate Dynamic mem for Vendor data from Lib */
    msg_data.vendorSpec_msg = (unsigned char *)calloc(1, IEEE1905_MAX_VNDR_DATA_BUF);
    if (!msg_data.vendorSpec_msg) {
      i5TraceDirPrint("calloc error\n");
      goto end;
    }

  for (i = 0; i < count; i++) {
    pclient = i5DmFindClientInDevice(pdevice, &macs[i * MAC_ADDR_LEN], NULL);
    if (pclient == NULL)
      continue;
    i5_bss = (i5_dm_bss_type *)I5LL_PARENT(pclient);
    i5_ifr = (i5_dm_interface_type *)I5LL_PARENT(i5_bss);

    found = 1;

    bzero(msg_data.vendorSpec_msg, IEEE1905_MAX_VNDR_DATA_BUF);
    msg_data.vendorSpec_len = 0;

    /* Get Vendor Specific Associated STA Link Metrics data from application */
    i5WlmGetAssociatedSTALinkMetric(NULL, pclient, NULL, &msg_data);

    if (!I5_CLIENT_IS_ANY_MLO(pclient)) {
      if (i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, pclient->mac,
        i5_bss->BSSID, &pclient->link_metric, -1, NULL) != 0) {
        goto end;
      }

      /* include Associated STA extended  Link Metrics */
      if (i5TlvAssociatedSTAExtendedLinkMetricsTypeInsert(pmsg, pclient->mac,
        i5_bss->BSSID, &pclient->link_metric, -1, NULL) != 0) {
        goto end;
      }
    } else {
      foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
        pclient->mld_conf->affiliated_stas) {
	i5_bss = i5DmFindBSSFromDevice(pdevice, affiliated_sta->bssid);
        if (i5_bss == NULL) {
          i5TraceError("Aff BSS["I5_MAC_DELIM_FMT"] Not exists in Device["I5_MAC_DELIM_FMT"]\n",
            I5_MAC_PRM(affiliated_sta->bssid), I5_MAC_PRM(pdevice->DeviceId));
          goto end;
        }
	i5_ifr =(i5_dm_interface_type *)I5LL_PARENT(i5_bss);

        if (i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
          affiliated_sta->bssid, &pclient->link_metric, i5_ifr->link_id,
	  &affiliated_sta->affiliated_metric) != 0) {
          goto end;
        }

        /* include Associated STA extended  Link Metrics */
        if (i5TlvAssociatedSTAExtendedLinkMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
          affiliated_sta->bssid, &pclient->link_metric, i5_ifr->link_id,
	  &affiliated_sta->affiliated_metric) != 0) {
          goto end;
        }
      }
    }
    /* Insert Vendor Specific TLV Data, in Message */
    if (msg_data.vendorSpec_len > 0) {
      i5Trace("Sending Vendor Specific TLV in Associated STA Link Metrics Response Message "
        "%04x on %s\n", msgIndentifier, psock->u.sll.ifname);

      i5TlvVendorSpecificTypeInsert(pmsg, msg_data.vendorSpec_msg, msg_data.vendorSpec_len,
        I5_BRCM_VNDR_OUI);
    }
  }

  /* If the specified STA is not associated with any of the BSS operated by the Multi-AP Agent,
   * the Multi-AP shall set the number of BSSIDs reported field to 0
   */
  if (!found && macs) {
    if (i5TlvAssociatedSTALinkMetricsTypeInsert(pmsg, &macs[0], NULL, NULL, -1, NULL) != 0) {
      goto end;
    }
    i5TlvErrorCodeTypeInsert(pmsg, ieee1905_tlv_err_sta_not_associated, &macs[0]);
  }

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageAssociatedSTALinkMetricsResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);

end:
  /* Free Dynamic mem for Vendor data */
  if (msg_data.vendorSpec_msg) {
    free(msg_data.vendorSpec_msg);
  }
  i5MessageFree(pmsg);
}

/* Receive Associated STA Link Metrics Response */
void i5MessageAssociatedSTALinkMetricsResponseReceive(i5_message_type *pmsg)
{
  int rc, sta_found = 0;
  unsigned char sta_mac[MAC_ADDR_LEN];
  ieee1905_tlv_err_codes_t err = ieee1905_tlv_err_reserved;
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);

  /* Free the original message for which response is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Associated STA Link Metrics Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageAssociatedSTALinkMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc = i5TlvAssociatedSTALinkMetricsTypeExtract(pmsg, &sta_found, ASSOC_LINK_METRIC_RESP);

  i5TlvAssociatedSTAExtendedLinkMetricsTypeExtract(pmsg);

  /* If STA not found, extract error code TLV */
  if (rc == 0 && sta_found == 0) {
    rc = i5TlvErrorCodeTypeExtract(pmsg, &err, sta_mac);
    if (rc == 0) {
      i5TraceInfo("STA["I5_MAC_DELIM_FMT"] Not found err[%d]\n", I5_MAC_PRM(sta_mac), err);
    } else {
      i5TraceInfo("Failed to parse error code TLV in Message %04x on %s\n",
        i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
    }
  }
  i5VendorInformMessageRecieve(pmsg, i5MessageAssociatedSTALinkMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Send UnAssociated STA Link Metrics query to an agent */
void i5MessageUnAssociatedSTALinkMetricsQuerySend(i5_dm_device_type *device,
  ieee1905_unassoc_sta_link_metric_query *query)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

#ifndef MULTIAP_PLUGFEST
  /* Check if it supports unassociated STA link metrics or not */
  if (!(device->BasicCaps & IEEE1905_AP_CAPS_FLAGS_UNASSOC_RPT)) {
    i5TraceError("Neighbor Device["I5_MAC_DELIM_FMT"] Does not supports Unassociated STA "
      "link metric reporting\n", I5_MAC_PRM(device->DeviceId));
    return;
  }
#endif /* MULTIAP_PLUGFEST */

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for UnAssociated STA Link Metrics Query Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending UnAssociated STA Link Metrics Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageUnAssociatedSTALinkMetricsQueryValue,
    i5_config.last_message_identifier);
  i5TlvUnAssociatedSTALinkMetricsQueryTypeInsert(pmsg, query);

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageUnAssociatedSTALinkMetricsQueryValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Send ACK to Unassociated link query, loop for all associated clients, send error
 * for each associated client present in unassoc sta link query's mac list
 */
int i5MessagSendUnAssociatedSTALinkMetricsQueryAck(i5_message_type *pmsg_req,
  ieee1905_unassoc_sta_link_metric_query *query)
{
  i5_message_type* pmsg = NULL;
  i5_dm_device_type *pdevice = NULL;
  i5_dm_clients_type *pclient = NULL;
  unassoc_query_per_chan_rqst *data = NULL;
  unsigned char *mac = NULL;
  int i = 0, count = 0;

  pdevice = i5DmGetSelfDevice();
  if (!pdevice) {
    i5TraceError("Local device does not exist\n");
    return -1;
  }

  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }

  i5Trace("Sending 1905 Ack message %04x on %s for UnAssociated STA Link Metrics Query\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5Message1905AckValue, i5MessageIdentifierGet(pmsg_req));
  if (!query || !query->chCount || !query->data) {
    /* send ack */
    goto finish;
  }
  data = query->data;
  for(i = 0; i < query->chCount; i++) {
    mac = data[i].mac_list;
    for (count = 0; count < data[i].n_sta; count++) {
      pclient = i5DmFindClientInDevice(pdevice, &mac[count * MAC_ADDR_LEN], NULL);
      if (pclient == NULL) {
        continue;
      } else {
        i5TlvErrorCodeTypeInsert(pmsg, ieee1905_tlv_err_sta_associated,
	  &mac[count * MAC_ADDR_LEN]);
      }
    }
  }
finish:

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5Message1905AckValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
  return 0;
}

/* Receive UnAssociated STA Link Metrics query */
void i5MessageUnAssociatedSTALinkMetricsQueryReceive(i5_message_type *pmsg)
{
  int rc = 0;
  int i;
  ieee1905_unassoc_sta_link_metric_query *query = NULL;
  unassoc_query_per_chan_rqst *plist = NULL;
  i5_dm_device_type *pdevice = NULL;
  unsigned char *src_mac_addr;

  i5Trace("Received UnAssociated STA Link Metrics Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  pdevice = i5DmGetSelfDevice();
  /* Check if it supports unassociated STA link metrics or not */
  if (!(pdevice->BasicCaps & IEEE1905_AP_CAPS_FLAGS_UNASSOC_RPT)) {
    i5TraceError("Device["I5_MAC_DELIM_FMT"] Does not supports Unassociated STA "
      "link metric reporting\n", I5_MAC_PRM(i5_config.i5_mac_address));
    goto end;
  }
  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageUnAssociatedSTALinkMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvUnAssociatedSTALinkMetricsQueryTypeExtract(pmsg, &query);
  /* send ack with error code = 0x01 for associated sta present in query */
  if ((i5MessagSendUnAssociatedSTALinkMetricsQueryAck(pmsg, query)) == -1) {
    i5TraceError(" error in sending ack for unassoc link metric query \n");
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageUnAssociatedSTALinkMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5TraceError(" error in extracting unassoc link metric query, rc= %d \n", rc);
    goto end;
  }
  eacopy(src_mac_addr, query->neighbor_al_mac);

  i5TraceInfo("Unassoc link metric query from AL_ID=" I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(query->neighbor_al_mac));

  if (i5_config.cbs.unassoc_sta_metric) {
    rc = i5_config.cbs.unassoc_sta_metric(query);
  }

end:
  if (query) {
    plist = query->data;
    if (plist) {
      for(i = 0; i < query->chCount; i++) {
	  if (plist[i].mac_list) {
            free(plist[i].mac_list);
	  }
      }
      free(plist);
    }
    free(query);
   }

  i5MessageFree(pmsg);
}

/* Send UnAssociated STA Link Metrics Response */
void i5MessageUnAssociatedSTALinkMetricsResponseSend(i5_socket_type *psock,
  unsigned char *neighbor_al, ieee1905_unassoc_sta_link_metric *metric)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al, I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending UnAssociated STA Link Metrics Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageUnAssociatedSTALinkMetricsResponseValue,
    i5_config.last_message_identifier);

  i5TlvUnAssociatedSTALinkMetricsResponseTypeInsert(pmsg, metric);

  i5VendorInformMessageSend(neighbor_al, pmsg,
    i5MessageUnAssociatedSTALinkMetricsResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive UnAssociated STA Link Metrics Response */
void i5MessageUnAssociatedSTALinkMetricsResponseReceive(i5_message_type *pmsg)
{
  int rc = 0;
  ieee1905_unassoc_sta_link_metric metric;
  unsigned char *src_mac_addr;

  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received UnAssociated STA Link Metrics Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageUnAssociatedSTALinkMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  bzero(&metric, sizeof(metric));
  ieee1905_glist_init(&metric.sta_list);
  rc = i5TlvUnAssociatedSTALinkMetricsResponseTypeExtract(pmsg, &metric);

  i5VendorInformMessageRecieve(pmsg, i5MessageUnAssociatedSTALinkMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc == 0 && i5_config.cbs.unassoc_sta_metric_resp) {
    i5_config.cbs.unassoc_sta_metric_resp(pmsg->pDevice, &metric);
  }

  i5DmGlistCleanup(&metric.sta_list);
  i5MessageFree(pmsg);
}

/* Sned Beacon Metrics Query Message */
void i5MessageBeaconMetricsQuerySend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address,
  ieee1905_beacon_request *query)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Beacon Metrics Query Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Beacon Metrics Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al_mac_address),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageBeaconMetricsQueryValue,
    i5_config.last_message_identifier);
  i5TlvBeaconMetricsQueryTypeInsert(pmsg, query);

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageBeaconMetricsQueryValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive Beacon Metrics Query */
void i5MessageBeaconMetricsQueryReceive(i5_message_type *pmsg)
{
  int rc = 0;
  ieee1905_beacon_request query;
  unsigned char *src_mac_addr;

  i5Trace("Received Beacon Metrics Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgment */
  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageBeaconMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  bzero(&query, sizeof(query));
  eacopy(src_mac_addr, query.neighbor_al_mac);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  rc |= i5TlvBeaconMetricsQueryTypeExtract(pmsg, &query);

  i5VendorInformMessageRecieve(pmsg, i5MessageBeaconMetricsQueryValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    goto end;
  }
  if (i5_config.cbs.beacon_metrics_query) {
    i5_config.cbs.beacon_metrics_query(&query);
  }

end:
  i5MessageFree(pmsg);

  if (query.ap_chan_report) {
    free(query.ap_chan_report);
  }
  if (query.element_list) {
    free(query.element_list);
  }
}

/* Sned Beacon Metrics response Message */
void i5MessageBeaconMetricsResponseSend(i5_socket_type *psock, unsigned char *neighbor_al_mac_address,
  ieee1905_beacon_report *report)
{
  i5_message_type *pmsg;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg == NULL) {
     i5Trace("Unable to allocate pmsg for Beacon Metrics Response Message");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Beacon Metrics Response Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(neighbor_al_mac_address),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageBeaconMetricsResponseValue,
    i5_config.last_message_identifier);
  i5TlvBeaconMetricsResponseTypeInsert(pmsg, report);

  i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
    i5MessageBeaconMetricsResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Receive Beacon Metrics Response */
void i5MessageBeaconMetricsResponseReceive(i5_message_type *pmsg)
{
  int rc = 0;
  ieee1905_beacon_report report;
  unsigned char *src_mac_addr;

  i5Message1905AckSend(pmsg);

  bzero(&report, sizeof(report));

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Beacon Metrics response Message from "I5_MAC_DELIM_FMT" %04x on %s. \n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageBeaconMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvBeaconMetricsResponseTypeExtract(pmsg, &report);

  i5VendorInformMessageRecieve(pmsg, i5MessageBeaconMetricsResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5Trace("Failed to extract becon report\n");
    goto end;
  }

  if (i5_config.cbs.beacon_metric_resp) {
    i5_config.cbs.beacon_metric_resp(pmsg->pDevice, &report);
  }

end:
  i5MessageFree(pmsg);

  if (report.report_element) {
    free(report.report_element);
  }
}

/* Used when application using 1905 lib, wants to send a Vendor Specific Message to other 1905 entity */
int i5MessageVendorSpecificMessageSend(i5_socket_type *inPsock, unsigned char *neighbor_al,
  ieee1905_vendor_data *msg_data, unsigned char relay, const char *oui)
{
   int rc = 0;
   i5_message_type *pmsg = NULL;
   unsigned char is_multicast = 0;
   i5_socket_type *psock = NULL;

   if (memcmp(neighbor_al, I5_MULTICAST_MAC, MAC_ADDR_LEN) == 0) {
     is_multicast = 1;
     psock = (i5_socket_type *)i5_config.i5_socket_list.ll.next;
   } else {
     psock = inPsock;
   }

   if (!psock) {
      i5TraceError("Null pointer(s) %p!\n", psock);
      return rc;
   }

   pmsg = i5MessageCreate(psock, neighbor_al, I5_PROTO);
   if (NULL == pmsg) {
     i5Trace("Unable to allocate pmsg for Vendor Specific Message Send\n");
     return rc;
   }

   i5_config.last_message_identifier++;
   i5Trace("Sending Proprietary %sVendor Specific Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
     (is_multicast ? (relay ? "Relayed Multicast " : "Multicast ") : ""), I5_MAC_PRM(neighbor_al),
     i5_config.last_message_identifier, psock->u.sll.ifname);

   i5PacketHeaderInit(pmsg->ppkt, i5MessageVendorSpecificValue,
     i5_config.last_message_identifier);
    /*Update the relay indicator */
    if (relay && is_multicast) {
      i5_message_header_type *phdr;

      phdr = (i5_message_header_type *)&pmsg->ppkt->pbuf[sizeof(struct ethhdr)];
      phdr->relay_indicator = 1;
    }

   i5TlvVendorSpecificTypeInsert(pmsg, msg_data->vendorSpec_msg, msg_data->vendorSpec_len,
    oui);

   /* relayed multicast should include AL MAC address type TLV */
   if (relay) {
    i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);
   }

   i5VendorInformMessageSend(neighbor_al, pmsg, i5MessageVendorSpecificValue, NULL);

   i5TlvEndOfMessageTypeInsert(pmsg);
   if (relay) {
     i5MessageRelayMulticastSend(pmsg, NULL /* all sockets */, NULL);
   } else if (is_multicast) {
     /* This is neighbor multicast message */
     pmsg->flags |= I5_FLAG_MSG_MCAST;
     i5MessageMulticastSend(pmsg);
     i5MessageFree(pmsg);
   } else {
     rc = i5MessageSend(pmsg, 0);
     i5MessageFree(pmsg);
   }
   return rc;
}

/* Send Backhaul Steering Request message to a Multi AP Device */
int i5MessageBackhaulSteeringRequestSend(i5_dm_device_type *device,
  ieee1905_backhaul_steer_msg *bh_steer_req)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return -1;
  }

  psock = device->psock;

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5TraceDirPrint("Unable to allocate pmsg for Backhaul Steering Request Message\n");
     return -1;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Backhaul Steering Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageBackhaulSteeringRequestValue, i5_config.last_message_identifier);
  i5TlvBhSteeringRequestTypeInsert(pmsg, bh_steer_req);

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageBackhaulSteeringRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);

  return 0;
}

/* Process Backhaul Steering Request Message */
void i5MessageBackhaulSteeringRequestReceive(i5_message_type *pmsg)
{
  ieee1905_backhaul_steer_msg *bh_steer_req = NULL;
  i5_dm_device_type *selfDevice;
  i5_dm_interface_type *i5_ifr;
  int rc = 0, steered = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received Backhaul Steering Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);

  if ((bh_steer_req = (ieee1905_backhaul_steer_msg *)malloc(sizeof(*bh_steer_req))) == NULL) {
    i5TraceError("Malloc error\n");
    goto end;
  }
  bzero(bh_steer_req, sizeof(*bh_steer_req));
  eacopy(src_mac_addr, bh_steer_req->neighbor_al_mac);

  /* Just initialize error code to default. We use error_code only if the backhaul steering is
   * failed that means resp_status_code is 1
   */
  bh_steer_req->error_code = ieee1905_tlv_err_backhaul_steer_reject_low_signal;

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSteeringRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvBhSteeringRequestTypeExtract(pmsg, bh_steer_req);

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSteeringRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5Trace("Failed to parse Steering Request TLV of Message %04x\n", i5MessageIdentifierGet(pmsg));
    goto end;
  }

  /* If the steer request callback is registered call it */
  if (i5_config.cbs.backhaul_steer_req) {
    unsigned char target_band = BAND_INV;

    selfDevice = i5DmGetSelfDevice();
    if ((i5_ifr = i5DmInterfaceFind(selfDevice, bh_steer_req->bh_sta_mac)) == NULL) {
      i5TraceError("IFR["I5_MAC_DELIM_FMT"] not found\n", I5_MAC_PRM(bh_steer_req->bh_sta_mac));
      goto end;
    }

    /* If the backhaul BSS band is not matching with the backhaul STA MAC, get the backhaul STA
     * with matching band
     */
    target_band = i5WlCfgChannelToband(bh_steer_req->opclass, bh_steer_req->channel);
    if (target_band == BAND_INV) {
      i5TraceError("Got Invalid band while converting opclass %d and channel %d to band for "
        "backhaul STA["I5_MAC_DELIM_FMT"] steering request\n",
        bh_steer_req->opclass, bh_steer_req->channel, I5_MAC_PRM(bh_steer_req->bh_sta_mac));
      bh_steer_req->error_code = ieee1905_tlv_err_backhaul_steer_reject_wrong_chan;
      goto end;
    } else if (!(target_band & i5_ifr->band)) {
      i5_ifr = i5DmFindInterfaceFromBand(selfDevice, target_band);
      if (i5_ifr == NULL || !I5_IS_BSS_STA(i5_ifr->mapFlags)) {
        i5TraceError("Did not find BSTA interface for the band[%x]\n",
          target_band);
        bh_steer_req->error_code = ieee1905_tlv_err_backhaul_steer_reject_wrong_chan;
        goto end;
      }
      i5TraceInfo("%s: Found BSTA["MACDBG"] interface for the band[%x]\n",
        i5_ifr->ifname, MAC2STRDBG(i5_ifr->InterfaceId), target_band);
      eacopy(i5_ifr->InterfaceId, bh_steer_req->bh_sta_mac);
    }

    i5_config.cbs.backhaul_steer_req(i5_ifr->ifname, bh_steer_req);
    steered = 1;
  }

end:
  if (!steered && bh_steer_req) {
    bh_steer_req->resp_status_code = 1;
    i5MessageBackhaulSteeringResponseSend(pmsg->pDevice, bh_steer_req);
    free(bh_steer_req);
  }
  i5MessageFree(pmsg);
}

/* Send Backhaul Steering Response message to a Multi AP Device */
void i5MessageBackhaulSteeringResponseSend(i5_dm_device_type *device,
  ieee1905_backhaul_steer_msg *bh_steer_resp)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5TraceDirPrint("Unable to allocate pmsg for Backhaul Steering Request Message\n");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Backhaul Steering Response Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
          I5_MAC_PRM(device->DeviceId),
          i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageBackhaulSteeringResponseValue, i5_config.last_message_identifier);
  i5TlvBhSteeringResponseTypeInsert(pmsg, bh_steer_resp);
  /* Insert Error Code TLV if Response is Reject */
  if (bh_steer_resp->resp_status_code) {
    i5TlvErrorCodeTypeInsert(pmsg, bh_steer_resp->error_code, bh_steer_resp->bh_sta_mac);
  }

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageBackhaulSteeringResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Process Backhaul Steering Response Message */
void i5MessageBackhaulSteeringResponseReceive(i5_message_type *pmsg)
{
  ieee1905_backhaul_steer_msg bh_steer_resp;
  int rc = 0;
  unsigned char *src_mac_addr;

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Backhaul Steering Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  bzero(&bh_steer_resp, sizeof(bh_steer_resp));
  eacopy(src_mac_addr, bh_steer_resp.neighbor_al_mac);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSteeringResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvBhSteeringResponseTypeExtract(pmsg, &bh_steer_resp);

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSteeringResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5Trace("Failed to parse Steering Response TLV of Message %04x\n", i5MessageIdentifierGet(pmsg));
    goto end;
  }

end:
  i5MessageFree(pmsg);
}

/* Send Channel Scan Request Message to a Multi AP Device */
int i5MessageChannelScanRequestSend(i5_dm_device_type *pDestDevice,
  ieee1905_chscan_req_msg *chscan_req)
{
  i5_message_type *pmsg;
  i5_socket_type *psock;

  if (!pDestDevice || !pDestDevice->psock || !chscan_req) {
    i5TraceError("Invalid argument to send Channel Scan Request Message to agent \n");
    return -1;
  }
  psock = (i5_socket_type*)pDestDevice->psock;

  pmsg = i5MessageCreate(psock, pDestDevice->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
     i5TraceDirPrint("Unable to allocate pmsg for Channel Scan Request Message\n");
     return -1;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Channel Scan Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId),
    i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelScanRequestValue, i5_config.last_message_identifier);
  i5TlvChannelScanRequestTypeInsert(pmsg, chscan_req);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
    i5MessageChannelScanRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);

  return 0;
}

/* Process Channel Scan Request Message */
void i5MessageChannelScanRequestReceive(i5_message_type *pmsg)
{
  ieee1905_chscan_req_msg chscan_req;
  int rc = 0;
  unsigned char *src_mac_addr;

  bzero(&chscan_req, sizeof(chscan_req));

  i5Trace("Received Channel Scan Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  /* Extract Channel Scan Request TLV */
  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageChannelScanRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvChannelScanRequestTypeExtract(pmsg, &chscan_req);

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelScanRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5TraceError("Failed to parse Channel Scan Request TLV of Message %04x\n", i5MessageIdentifierGet(pmsg));
    goto end;
  }

  /* If the Channel Scan Request callback is registered call it, and fwd Channel Scan Request */
  if (i5_config.cbs.channel_scan_req && chscan_req.num_of_radios) {
    i5_config.cbs.channel_scan_req(i5MessageSrcMacAddressGet(pmsg), &chscan_req);
    goto end;
  }

end:
  i5DmChannelScanRequestInfoFree(&chscan_req);
  i5MessageFree(pmsg);
}

/* Send Channel Scan Report Message to a Multi AP Device, which requested Channel Scan */
void i5MessageChannelScanReportSend(i5_dm_device_type *device,
  ieee1905_chscan_report_msg *chscan_rpt)
{
  i5_message_type *pmsg;
  time_t cur_time;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
    i5TraceDirPrint("Unable to allocate pmsg for Channel Scan Report Message\n");
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Channel Scan Report Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(device->DeviceId),
    i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageChannelScanReportValue, i5_config.last_message_identifier);
  cur_time = time(NULL);
  i5TlvTimestampTypeInsert(pmsg, cur_time);
  i5TlvChannelScanResultTypeInsert(pmsg, chscan_rpt);

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageChannelScanReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Process Channel Scan Report Message */
void i5MessageChannelScanReportReceive(i5_message_type *pmsg)
{
  ieee1905_chscan_report_msg chscan_rpt;
  int rc = 0;
  time_t ts_chscan_rpt;
  unsigned char *src_mac_addr;

  bzero(&chscan_rpt, sizeof(chscan_rpt));

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Channel Scan Report Message from "I5_MAC_DELIM_FMT" %04x on %s. \n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageChannelScanReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvTimestampTypeExtract(pmsg, &ts_chscan_rpt);
  rc |= i5TlvChannelScanResultTypeExtract(pmsg, &chscan_rpt);

  i5VendorInformMessageRecieve(pmsg, i5MessageChannelScanReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rc != 0) {
    i5TraceError("Failed to parse Channel Scan Result TLV of Message %04x\n", i5MessageIdentifierGet(pmsg));
    goto end;
  }

  /* If the Channel Scan Report callback is registered call it, and fwd Channel Scan Report */
  if (i5_config.cbs.channel_scan_rpt) {
    i5_config.cbs.channel_scan_rpt(pmsg->pDevice, ts_chscan_rpt, &chscan_rpt);
    goto end;
  }

end:
  i5DmChannelScanResultInfoFree(&chscan_rpt);
  i5MessageFree(pmsg);
}

/* Send Combined Infrastructure Metrics Message to a MultiAP Agent */
void i5MessageCombinedInfrastructureMetricsSend(i5_socket_type *psock, unsigned char *neighbor_al)
{
  i5_message_type *pmsg;
  i5_dm_device_type *pdevice;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pbss;
  char rxWanted = 1, txWanted = 1;

  pmsg = i5MessageCreate(psock, neighbor_al, I5_PROTO);
  if (pmsg == NULL) {
     i5TraceDirPrint("Unable to allocate pmsg for Combined Infrastructure Metrics Message\n");
     return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Combined Infrastructure Metrics Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(neighbor_al), i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageCombinedInfrastructureMetricsValue,
    i5_config.last_message_identifier);

  /* Include AP Metrics TLV for all the devices controller identifies */
  pdevice = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  while (pdevice != NULL) {
    /* Send for all the BSS in the device */
    pdmif = pdevice->interface_list.ll.next;
    while (pdmif) {
      /* For all the BSS */
      pbss = pdmif->bss_list.ll.next;
      while (pbss) {
	if (I5_IS_BSS_AP_METRICS_RCVD(pbss->flags)) {
          i5TlvAPMetricsTypeInsert(pmsg, pbss->BSSID, pbss->ClientsNumberOfEntries,
            &pbss->APMetric, &pdmif->ifrMetric);
	}
        pbss = pbss->ll.next;
      }
      pdmif = pdmif->ll.next;
    }
    pdevice = pdevice->ll.next;
  }

  /* Include trasmitter and receiver link metric for backhaul */
  pdevice = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  while (pdevice != NULL) {
    /* loop through all devices that aren't self */
    if (!i5DmDeviceIsSelf(pdevice->DeviceId)) {
      /* get interfaces for that device */
      unsigned char local_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];
      unsigned char neighbor_interface_mac[I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR][ETH_ALEN];
      int numLinksFound = i5DmGetInterfacesWithNeighbor(pdevice->DeviceId, local_interface_mac[0],
        neighbor_interface_mac[0], I5_MESSAGE_MAX_LINKMETRICS_INTERFACES_PER_NEIGHBOR);
      i5TraceInfo("Found %d links to neighbor " I5_MAC_DELIM_FMT "\n", numLinksFound,
        I5_MAC_PRM(pdevice->DeviceId));
      if (txWanted) {
        i5_tlv_linkMetricTx_t txStats[numLinksFound];

        i5MessageSetTxStats (txStats, local_interface_mac[0], neighbor_interface_mac[0],
          numLinksFound);
        i5TlvLinkMetricTxInsert(pmsg, i5_config.i5_mac_address, pdevice->DeviceId, txStats,
          numLinksFound);
      }
      if (rxWanted) {
        i5_tlv_linkMetricRx_t rxStats[numLinksFound];

        i5MessageSetRxStats(rxStats, local_interface_mac[0], neighbor_interface_mac[0],
          numLinksFound);
        i5TlvLinkMetricRxInsert(pmsg, i5_config.i5_mac_address, pdevice->DeviceId, rxStats,
          numLinksFound);
      }
    }
    pdevice = pdevice->ll.next;
  }

  i5VendorInformMessageSend(neighbor_al, pmsg,
    i5MessageCombinedInfrastructureMetricsValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
}

/* Process Combined Infrastructure Metrics Message */
void i5MessageCombinedInfrastructureMetricsReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;

  i5Trace("Received Combined Infrastructure Metrics Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageCombinedInfrastructureMetricsValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  i5TlvAPMetricsTypeExtract(pmsg, 1);
  i5TlvLinkMetricResponseExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageCombinedInfrastructureMetricsValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);
}

/* Update EHT operations from firmware and include the TLV in message. This is done from few
 * messages while sending because, agent might have disabled sub channel after receiving
 * Disabled_Subchannel_Bitmap field in EHT Operations TLV from controller
 */
void i5MessageUpdateAndIncludeEHTOperationsTLV(i5_message_type *pmsg, unsigned char *ifr_mac)
{
  ieee1905_eht_op_type EHTOp;
  i5_dm_device_type *pSelfDevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pdmif;

  if (!i5_config.cbs.get_eht_operations) {
    return;
  }

  for (pdmif = pSelfDevice->interface_list.ll.next; pdmif; pdmif = pdmif->ll.next) {
    if ((!I5_IS_IFR_WIRELESS(pdmif->flags)) || (!pdmif->ApCaps.EHTCaps.Valid)) {
      continue;
    }

    /* If MAC address is provided, get the EHT Operations only for that Interface. This is added
     * because, whenever the agent receives channel selection request, the operating channel
     * report is sent per radio seperately. and this will make sure that, the EHT operation
     * TLV is sent only for that radio
     */
    if (ifr_mac && eacmp(ifr_mac, pdmif->InterfaceId)) {
      continue;
    }

    bzero(&EHTOp, sizeof(EHTOp));
    i5_config.cbs.get_eht_operations(pdmif, &EHTOp);
    memcpy(&pdmif->ApCaps.EHTOp, &EHTOp, sizeof(pdmif->ApCaps.EHTOp));
    if (ifr_mac) {
      break;
    }
  }

  if (ifr_mac && pdmif) {
    i5TlvEHTOperationsTypeInsertOneIfr(pmsg, pdmif, &pdmif->ApCaps.EHTOp);
  } else {
    i5TlvEHTOperationsTypeInsert(pmsg, pSelfDevice);
  }
}

/* Send operating channel report */
int i5MessageOperatingChanReportSend(i5_socket_type *psock, unsigned char *dst_mac,
  ieee1905_operating_chan_report *chan_rpt)
{
  i5_message_type* pmsg = NULL;

  if (!psock || !dst_mac || !chan_rpt) {
    i5TraceError("Invalid argument to send operating channel report to controller \n");
    return -1;
  }
  pmsg = i5MessageCreate(psock, dst_mac, I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Operating Channel Report message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(dst_mac), i5_config.last_message_identifier, psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageOperatingChannelReportValue,
    i5_config.last_message_identifier);

  if (chan_rpt->list) {
    i5TlvOperatingChannelReportTypeInsert(pmsg, chan_rpt);

    i5VendorInformMessageSend(dst_mac, pmsg,
      i5MessageOperatingChannelReportValue, NULL);

    i5MessageUpdateAndIncludeEHTOperationsTLV(pmsg, chan_rpt->radio_mac);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  } else {
    i5MessageFree(pmsg);
  }

  return 0;
}

/* Send association status notification */
int i5MessageAssociationStatusNotificationSend(i5_socket_type *psock, unsigned char *dst_mac,
  ieee1905_association_status_notification *assoc_notif)
{
  i5_message_type* pmsg = NULL;

  if (!psock || !dst_mac || !assoc_notif || !(assoc_notif->list)) {
    i5TraceError("Invalid argument to send association status noitification to controller \n");
    return -1;
  }
  pmsg = i5MessageCreate((i5_socket_type *)i5_config.i5_socket_list.ll.next,
             I5_MULTICAST_MAC, I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }
  i5_config.last_message_identifier++;
  i5PacketHeaderInit(pmsg->ppkt, i5MessageAssociationStatusNotificationValue,
    i5_config.last_message_identifier);

  i5TlvAlMacAddressTypeInsert(pmsg, i5_config.i5_mac_address);

  i5TlvAssociationStatusNotificationTypeInsert(pmsg, assoc_notif);

  i5VendorInformMessageSend(I5_MULTICAST_MAC, pmsg,
    i5MessageAssociationStatusNotificationValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageRelayMulticastSend(pmsg, NULL /* all sockets */, NULL);
  /* Reliability unicast */
  i5MesssageReliableMultiCastSend(pmsg);

  return 0;
}

/* Receive Association status Notification message */
void i5MessageAssociationStatusNotificationReceive(i5_message_type *pmsg)
{
  unsigned char neighbor_al_mac_address[6];
  int rc = 0;

  i5Trace("Received association status notification Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  rc = i5MessageRelayMulticastCheck(pmsg, neighbor_al_mac_address);
  if (rc == 0) {
    i5VendorInformMessageRecieve(pmsg, i5MessageAssociationStatusNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, neighbor_al_mac_address);

    i5TlvAssociationStatusNotificationTypeExtract(pmsg);

    i5VendorInformMessageRecieve(pmsg, i5MessageAssociationStatusNotificationValue,
      I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, neighbor_al_mac_address);

    if (memcmp(i5MessageDstMacAddressGet(pmsg), I5_MULTICAST_MAC, MAC_ADDR_LEN) == 0) {
      i5MessageRelayMulticastSend(pmsg, pmsg->psock /* exclude socket */, neighbor_al_mac_address);
    } else {
      i5MessageFree(pmsg);
    }
  }
}

/* Prepare tunnel message with Tunnel message tlv type and payload, send to Controller. */
int i5MessageTunneledMessageSend(i5_dm_device_type *pDestDevice, ieee1905_tunnel_msg_t *tunnel_msg)
{
  i5_message_type* pmsg = NULL;

  if (!pDestDevice || !pDestDevice->psock || !tunnel_msg) {
    i5TraceError("Invalid argument to send tunnel message to controller \n");
    return -1;
  }

  if (!tunnel_msg->payload || !tunnel_msg->payload_len) {
    i5TraceError("Invalid argument to prepare Tunnel messag, exit \n");
    return -1;
  }
  pmsg = i5MessageCreate(pDestDevice->psock, pDestDevice->DeviceId, I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }
  i5_config.last_message_identifier++;
  i5Trace("Sending Tunneled message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId), i5_config.last_message_identifier, pmsg->psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageTunneledMessageValue, i5_config.last_message_identifier);

  i5TlvSourceInfoTypeInsert(pmsg, tunnel_msg->source_mac);
  i5TlvTunneledMessageTypeInsert(pmsg, tunnel_msg->payload_type);
  i5TlvTunneledTypeInsert(pmsg, tunnel_msg->payload, tunnel_msg->payload_len);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
    i5MessageTunneledMessageValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);

  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
  return 0;
}

/* Receive Tunneled Msg */
void i5MessageTunneledMessageReceive(i5_message_type *pmsg)
{
  ieee1905_tunnel_msg_t tunnel_msg;
  int rc = 0;
  unsigned char *src_mac_addr;

  bzero(&tunnel_msg, sizeof(tunnel_msg));

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Tunneled Message from "I5_MAC_DELIM_FMT" %04x on %s. \n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageTunneledMessageValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc = i5TlvSourceInfoTypeExtract(pmsg, tunnel_msg.source_mac);
  if (rc != 0) {
    i5TraceError("Error in extracting Source Info TLV, exit \n");
    goto end;
  }

  rc = i5TlvTunneledMessageTypeExtract(pmsg, &(tunnel_msg.payload_type));
  if (rc != 0) {
    i5TraceError("Error in extracting Tunneled Message type TLV, exit \n");
    goto end;
  }

  rc = i5TlvTunneledTypeExtract(pmsg, &tunnel_msg);
  if (rc != 0) {
    i5TraceError("Error in extracting Tunneled Message type TLV, exit \n");
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageTunneledMessageValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

end:
  i5MessageFree(pmsg);
}

/* Send Client Disassociation Stats message to controller */
int i5MessageClientDisassociationStatsSend(i5_dm_device_type *pDestDevice, unsigned char *bssid,
  uint16 reason ,i5_dm_clients_type *pdmclient)
{
  i5_message_type *pmsg = NULL;
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  if (!pDestDevice || !pDestDevice->psock) {
    i5TraceError("Invalid argument to send Client Disassociation stats message to controller \n");
    return -1;
  }

  pmsg = i5MessageCreate(pDestDevice->psock, pDestDevice->DeviceId, I5_PROTO);
  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Client Disassociation Stats Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId), i5_config.last_message_identifier,
    ((i5_socket_type*)pDestDevice->psock)->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageClientDisassociationStatsValue,
    i5_config.last_message_identifier);

  if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
    i5TlvSTAMACAddressTypeInsert(pmsg, pdmclient->sta_mld);
  } else {
    i5TlvSTAMACAddressTypeInsert(pmsg, pdmclient->mac);
  }

  i5TlvReasonCodeTypeInsert(pmsg, reason);
  /* Associated STA Traffic Stats TLV insert */
  if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
    foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
      pdmclient->mld_conf->affiliated_stas) {
      if (!eacmp(affiliated_sta->bssid, bssid)) {
        (void)i5TlvAssociatedSTATrafficStatsTypeInsert(pmsg, pdmclient->mac,
          &pdmclient->traffic_stats, pDestDevice);
      }
    }
  } else {
    (void)i5TlvAssociatedSTATrafficStatsTypeInsert(pmsg, pdmclient->mac,
      &pdmclient->traffic_stats, pDestDevice);
  }

  /* Affiliated STA Metrics TLV insert */
  if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
    foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
      pdmclient->mld_conf->affiliated_stas) {

      i5TlvAffiliatedSTAMetricsTypeInsert(pmsg, affiliated_sta->sta_mac,
        &affiliated_sta->affiliated_metric, pDestDevice);
    }
  }
  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
    i5MessageClientDisassociationStatsValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);

  return 0;
}

/* Received Client Disassociation Stats message */
void i5MessageClientDisassociationStatsReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char mac[MAC_ADDR_LEN];
  unsigned short reason_code;
  unsigned char *src_mac_addr;

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Client Disassociation Stats Message from "I5_MAC_DELIM_FMT" %04x on %s. \n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageClientDisassociationStatsValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvSTAMACAddressTypeExtract(pmsg, mac);

  if (rc == 0) {
    i5TlvReasonCodeTypeExtract(pmsg, &reason_code);
    /* Associated STA Traffic Stats TLV extract */
    i5TlvAssociatedSTATrafficStatsTypeExtract(pmsg);
    i5TlvAffiliatedSTAMetricsTypeExtract(pmsg);
  } else {
    i5Trace("Invalid Client Disassociation Stats Message\n");
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageClientDisassociationStatsValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);

}

/* Prepare CAC request message with tlv type and payload, send to agent */
int i5MessageCACRequestSend(i5_dm_device_type *pDestDevice, ieee1905_cac_rqst_list_t *cac_rqst)
{
  i5_message_type* pmsg = NULL;

  if (!pDestDevice || !pDestDevice->psock || !cac_rqst) {
    i5TraceError("Invalid argument to send CAC request message to controller \n");
    return -1;
  }
  if (!cac_rqst->count) {
    i5TraceError("No radio information passed to prepare CAC request, exit \n");
    return -1;
  }

  pmsg = i5MessageCreate(pDestDevice->psock, pDestDevice->DeviceId, I5_PROTO);
  if (!pmsg) {
    i5TraceDirPrint(" Memory mallor erroc, exiting \n");
    return -1;
  }
  i5_config.last_message_identifier++;
  i5Trace("Sending CAC request message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId), i5_config.last_message_identifier, pmsg->psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageCACRequestValue, i5_config.last_message_identifier);
  i5TlvCACRequestTypeInsert(pmsg, cac_rqst);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg, i5MessageCACRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);

  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
  return 0;
}

/* Receive CAC request message at agent */
void i5MessageCACRequestReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received CAC request message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageCACRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvCACRequestTypeExtract(pmsg);
  i5Trace(" rc[%d] after parsing CAC Request TLV \n", rc);

  i5VendorInformMessageRecieve(pmsg, i5MessageCACRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  /* cac completion TLV will be appended to channel preference
   * TLV in channel prefernce report message at the end of
   * CAC for all radio present in cac request message
   */
end:
  i5MessageFree(pmsg);
}

/* Send Failed Connection message to controller */
int i5MessageFailedConnectionMessageSend(i5_dm_device_type *pDestDevice, unsigned char *bssid, unsigned char *mac,
  uint16 status, uint16 reason)
{
  i5_message_type *pmsg = NULL;

  if (!pDestDevice || !pDestDevice->psock) {
    i5TraceError("Invalid argument to send Failed Connection message to controller \n");
    return -1;
  }

  pmsg = i5MessageCreate(pDestDevice->psock, pDestDevice->DeviceId, I5_PROTO);

  if (!pmsg) {
    i5TraceError(" Memory mallor erroc, exiting \n");
    return -1;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Failed Connection message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId), i5_config.last_message_identifier, pmsg->psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageFailedConnectionMessageValue,
    i5_config.last_message_identifier);

  i5TlvBSSIDTypeInsert(pmsg, bssid);

  i5TlvSTAMACAddressTypeInsert(pmsg, mac);

  /* Add One Status Code TLV even if the status is 0 */
  i5TlvStatusCodeTypeInsert(pmsg, status);

  /* Reason code TLV should be added only if the status is 0 */
  if (status == 0) {
    i5TlvReasonCodeTypeInsert(pmsg, reason);
  }

  i5TlvRSNDiagnosticReportTypeInsert(pmsg, bssid, mac);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
    i5MessageFailedConnectionMessageValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);

  return 0;
}

/* Received Failed Connection message */
void i5MessageFailedConnectionMessageReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char bssid[IEEE1905_MAC_ADDR_LEN];
  unsigned char mac[MAC_ADDR_LEN];
  unsigned short status_code;
  unsigned char *src_mac_addr;
  rsn_diagnostic_report_type *rsn_report;

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Failed Connection Message from "I5_MAC_DELIM_FMT" %04x on %s. \n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageFailedConnectionMessageValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvBSSIDTypeExtract(pmsg, bssid);

  rc |= i5TlvSTAMACAddressTypeExtract(pmsg, mac);
  if (rc == 0) {
    i5TlvStatusCodeTypeExtract(pmsg, &status_code);
  } else {
    i5Trace("Invalid Failed Connection Message\n");
  }

  rsn_report = (rsn_diagnostic_report_type *)malloc(sizeof(*rsn_report));
  rc |= i5TlvRSNDiagnosticReportTypeExtract(pmsg, rsn_report);

  i5VendorInformMessageRecieve(pmsg, i5MessageFailedConnectionMessageValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (rsn_report) {
    free(rsn_report);
  }

  i5MessageFree(pmsg);
}

/* Prepare CAC Terminate message with tlv type and payload, send to agent */
int i5MessageCACTerminationSend(i5_dm_device_type *pDestDevice,
  ieee1905_cac_termination_list_t *cac_terminate)
{
  i5_message_type* pmsg = NULL;

  if (!pDestDevice || !pDestDevice->psock || !cac_terminate) {
    i5TraceError("Invalid argument to send CAC Terminate message to controller \n");
    return -1;
  }
  if (!cac_terminate->count) {
    i5TraceError("No radio information passed to prepare CAC Terminate , exit \n");
    return -1;
  }

  pmsg = i5MessageCreate(pDestDevice->psock, pDestDevice->DeviceId, I5_PROTO);
  if (!pmsg) {
    i5TraceDirPrint(" Memory mallor erroc, exiting \n");
    return -1;
  }
  i5_config.last_message_identifier++;
  i5Trace("Sending CAC terminate message to "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(pDestDevice->DeviceId), i5_config.last_message_identifier, pmsg->psock->u.sll.ifname);
  i5PacketHeaderInit(pmsg->ppkt, i5MessageCACTerminationValue, i5_config.last_message_identifier);
  i5TlvCACTerminationTypeInsert(pmsg, cac_terminate);

  i5VendorInformMessageSend(pDestDevice->DeviceId, pmsg,
    i5MessageCACTerminationValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);

  i5MessageSend(pmsg, 0);
  i5MessageCreateRetryTimer(pmsg);
  return 0;
}

/* Receive CAC terminate message at agent */
void i5MessageCACTerminationRecieve(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;

  i5Trace("Received CAC terminate message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  i5Message1905AckSend(pmsg);

  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageCACTerminationValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvCACTerminationTypeExtract(pmsg);
  i5Trace(" rc[%d] after parsing channel preference TLV \n", rc);

  i5VendorInformMessageRecieve(pmsg, i5MessageCACTerminationValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  /* No response is required */
end:
  i5MessageFree(pmsg);
}

/* Send Backhaul STA Capability Query message to a Multi AP Device */
void i5MessageBackhaulSTACapabilityQuerySend(i5_socket_type *psock,
  unsigned char *neighbor_al_mac_address)
{
  i5_message_type *pmsg = NULL;

  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  /* Dont send if you are not controller */
  if (!I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    return;
  }

  pmsg = i5MessageCreate(psock, neighbor_al_mac_address, I5_PROTO);
  if (pmsg != NULL) {
    i5_config.last_message_identifier++;

    i5Trace("Sending Backhaul STA Capability Query Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
      I5_MAC_PRM(neighbor_al_mac_address),
      i5_config.last_message_identifier, psock->u.sll.ifname);

    i5PacketHeaderInit(pmsg->ppkt, i5MessageBackhaulSTACapabilityQueryValue,
      i5_config.last_message_identifier);

    i5VendorInformMessageSend(neighbor_al_mac_address, pmsg,
      i5MessageBackhaulSTACapabilityQueryValue, NULL);

    i5TlvEndOfMessageTypeInsert(pmsg);
    i5MessageSend(pmsg, 0);
    i5MessageCreateRetryTimer(pmsg);
  }
}

/* Receive Backhaul STA Capability Query Message */
void i5MessageBackhaulSTACapabilityQueryReceive(i5_message_type *pmsg)
{
  i5Trace("Received Backhaul STA Capability Query Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSTACapabilityQueryValue,
    (I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS | I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS),
    i5MessageSrcMacAddressGet(pmsg));

  i5MessageBackhaulSTACapabilityReportSend(pmsg);

end:
  if (pmsg != NULL) {
    i5MessageFree(pmsg);
  }
}

/* Send Backhaul STA Capability Report Message */
void i5MessageBackhaulSTACapabilityReportSend(i5_message_type *pmsg_req)
{
  i5_message_type *pmsg = NULL;
  i5_dm_device_type *pdmdev = NULL;
  i5_dm_interface_type *pdmif = NULL;

  /* Dont respond if you are not agent */
  if (!I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    goto end;
  }

  if ((pdmdev = i5DmGetSelfDevice()) == NULL) {
    return;
  }

  i5Trace("Sending Backhaul STA Capability Report Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg_req), pmsg_req->psock->u.sll.ifname);

  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageBackhaulSTACapabilityReportValue,
    i5MessageIdentifierGet(pmsg_req));

  /* For all the interfaces in this device get BSTA info */
  for (pdmif = pdmdev->interface_list.ll.next; pdmif; pdmif = pdmif->ll.next) {

    if (!I5_IS_BSS_STA(pdmif->mapFlags)) {
      continue;
    }

    i5TraceInfo("BSTA MAC [" I5_MAC_DELIM_FMT "] BSTA MACId [" I5_MAC_DELIM_FMT "]\n",
      I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(pdmif->InterfaceId));

    i5TlvBackhaulSTARadioCapabilitiesTypeInsert(pmsg, pdmif->InterfaceId,
      I5_TLV_BSTA_RADIO_CAPS_MAC_INCLUDED, pdmif->InterfaceId);
  }

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageBackhaulSTACapabilityReportValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);

end:
  if (pmsg != NULL) {
    i5MessageFree(pmsg);
  }
}

/* Receive Backhaul STA Capability Report Message */
void i5MessageBackhaulSTACapabilityReportReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;
  unsigned short message_identifier;

  message_identifier = i5MessageIdentifierGet(pmsg);

  /* Dont receive if you are not controller */
  if (!I5_IS_MULTIAP_CONTROLLER(i5_config.flags)) {
    goto end;
  }

  /* Free the original message for which report is received */
  i5MessageRemoveRetryMsg(pmsg, message_identifier);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received  Backhaul STA Capability Report Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), message_identifier, pmsg->psock->u.sll.ifname);
  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSTACapabilityReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvBackhaulSTARadioCapabilitiesTypeExtract(pmsg);

  i5VendorInformMessageRecieve(pmsg, i5MessageBackhaulSTACapabilityReportValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

end:
    i5MessageFree(pmsg);
}

/* Send Service Prioritization Request Message */
void i5MessageServicePrioritizationRequestSend(i5_dm_device_type *device,
  i5_serv_prio_req_msg_t *in_sp_req)
{
  i5_message_type *pmsg = NULL;
  i5_serv_prio_rule_t *serv_prio_rule = NULL;
  i5_qosmgmt_desc_t *qosmgmt_desc = NULL;
  i5_ttlm_policy_t *ttlm_policy = NULL;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
    i5TraceDirPrint("Unable to allocate pmsg for Service Prioritization Request Message\n");
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending Service Prioritization Request Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(device->DeviceId),
    i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageServicePrioritizationRequestValue, i5_config.last_message_identifier);

  /* Send Zero or more Service Prioritization Rule TLVs */
  foreach_iglist_item(serv_prio_rule, i5_serv_prio_rule_t, in_sp_req->serv_prio_rule_list) {
    i5TlvServicePrioritizationRuleTypeInsert(pmsg, serv_prio_rule);
  }

  /* Send ZERO or ONE DSCP Mapping Table TLV */
  i5TlvDSCPMappingTableTypeInsert(pmsg, &in_sp_req->dscp_pcp_map);

  /* Send Zero or more QoS Management Descriptor TLVs */
  foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, in_sp_req->qosmgmt_desc_list) {
    i5TlvQoSManagementDescriptorTypeInsert(pmsg, qosmgmt_desc);
  }

  /* Send Zero or more TID-To-Link Mapping(TTLM) Policy TLVs */
  foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, in_sp_req->ttlm_policy_list) {
    i5TlvTIDToLinkMappingPolicyTypeInsert(pmsg, ttlm_policy);
  }

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageServicePrioritizationRequestValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

/* Service Prioritization Request Message Receive */
void i5MessageServicePrioritizationRequestReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;
  i5_serv_prio_req_msg_t sp_req;

  /* Init Service Prioritization Request Message */
  ieee1905_init_serv_prio_req_msg(&sp_req);

  i5Trace("Received Service Prioritization Request Message %04x on %s\n",
    i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5VendorInformMessageRecieve(pmsg, i5MessageServicePrioritizationRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  /* Receive Zero or more Service Prioritization Rule TLVs */
  i5TlvServicePrioritizationRuleTypeExtract(pmsg, &sp_req.serv_prio_rule_list);

  /* Receive ZERO or ONE DSCP Mapping Table TLV */
  i5TlvDSCPMappingTableTypeExtract(pmsg, &sp_req.dscp_pcp_map);

  /* Receive Zero or more QoS Management Descriptor TLVs */
  i5TlvQoSManagementDescriptorTypeExtract(pmsg, &sp_req.qosmgmt_desc_list);

  /* Receive Zero or more TID-To-Link Mapping(TTLM) Policy TLVs */
  i5TlvTIDToLinkMappingPolicyTypeExtract(pmsg, &sp_req.ttlm_policy_list);

  i5VendorInformMessageRecieve(pmsg, i5MessageServicePrioritizationRequestValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (i5_config.cbs.process_serv_prio_req_msg) {
    i5_config.cbs.process_serv_prio_req_msg(&sp_req, src_mac_addr);
  }

  /* Clean up after Processing Service Prioritization Request Message */
  ieee1905_cleanup_serv_prio_req_msg(&sp_req);

  i5MessageFree(pmsg);
}

/* Send QoS Management Notification Message */
void i5MessageQoSManagementNotificationSend(i5_dm_device_type *device,
  i5_qosmgmt_notif_msg_t *in_qosmgmt_notif)
{
  i5_message_type *pmsg = NULL;
  i5_qosmgmt_desc_t *qosmgmt_desc = NULL;
  i5_socket_type *psock;

  if (!device) {
    i5TraceError("Neighbor Device Not Found\n");
    return;
  }

  psock = device->psock;
  if (!psock) {
    i5TraceError("psock is NULL\n");
    return;
  }

  pmsg = i5MessageCreate(psock, device->DeviceId, I5_PROTO);
  if (pmsg == NULL) {
    i5TraceDirPrint("Unable to allocate pmsg for QoS Management Notification Message\n");
    return;
  }

  i5_config.last_message_identifier++;
  i5Trace("Sending QoS Management Notification Message to " I5_MAC_DELIM_FMT " %04x on %s\n",
    I5_MAC_PRM(device->DeviceId),
    i5_config.last_message_identifier, psock->u.sll.ifname);

  i5PacketHeaderInit(pmsg->ppkt, i5MessageQoSManagementNotificationValue, i5_config.last_message_identifier);

  /* Send ONE OR MORE QoS Management Descriptor TLVs */
  foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, in_qosmgmt_notif->qosmgmt_desc_list) {
    i5TlvQoSManagementDescriptorTypeInsert(pmsg, qosmgmt_desc);
  }

  i5VendorInformMessageSend(device->DeviceId, pmsg,
    i5MessageQoSManagementNotificationValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);
  i5MessageFree(pmsg);
}

/* QoS Management Notification Message Receive */
void i5MessageQoSManagementNotificationReceive(i5_message_type *pmsg)
{
  unsigned char *src_mac_addr;
  i5_qosmgmt_notif_msg_t qosmgmt_notif;

  /* Init QoS Management Notification Message */
  bzero(&qosmgmt_notif, sizeof(qosmgmt_notif));
  ieee1905_glist_init(&qosmgmt_notif.qosmgmt_desc_list);

  /* Send the acknowledgement */
  i5Message1905AckSend(pmsg);

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received QoS Management Notification Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  i5VendorInformMessageRecieve(pmsg, i5MessageQoSManagementNotificationValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  /* Receive ONE OR MORE QoS Management Descriptor TLVs */
  i5TlvQoSManagementDescriptorTypeExtract(pmsg, &qosmgmt_notif.qosmgmt_desc_list);

  i5VendorInformMessageRecieve(pmsg, i5MessageQoSManagementNotificationValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  if (i5_config.cbs.process_qosmgmt_notif_msg) {
    i5_config.cbs.process_qosmgmt_notif_msg(&qosmgmt_notif, src_mac_addr);
  }

  /* Clean up after Processing QoS Management Notification Message */
  ieee1905_cleanup_qosmgmt_notif_msg(&qosmgmt_notif);

  i5MessageFree(pmsg);
}

/* Send Error Response Message */
void i5MessageErrorResponseSend(i5_message_type *pmsg_req)
{
  i5_message_type *pmsg = NULL;
  ieee1905_err_code_t *err_resp = NULL;

  i5Trace("Sending Error Response Message %04x on %s\n", i5MessageIdentifierGet(pmsg_req),
    pmsg_req->psock->u.sll.ifname);

  pmsg = i5MessageCreate(pmsg_req->psock, i5MessageSrcMacAddressGet(pmsg_req), I5_PROTO);
  if (NULL == pmsg) {
    return;
  }

  i5PacketHeaderInit(pmsg->ppkt, i5MessageErrorResponseValue, i5MessageIdentifierGet(pmsg_req));

  foreach_iglist_item(err_resp, ieee1905_err_code_t, i5_config.err_code_list) {
    i5TlvR2ErrorCodeTypeInsert(pmsg, err_resp);
  }

  i5VendorInformMessageSend(i5MessageSrcMacAddressGet(pmsg_req), pmsg,
    i5MessageErrorResponseValue, NULL);

  i5TlvEndOfMessageTypeInsert(pmsg);
  i5MessageSend(pmsg, 0);

  i5MessageFree(pmsg);

  /* Clean up after sending Error Response Message */
  i5DmGlistCleanup(&i5_config.err_code_list);
  ieee1905_glist_init(&i5_config.err_code_list);
}

/* Error Response Message Receive */
void i5MessageErrorResponseReceive(i5_message_type *pmsg)
{
  int rc = 0;
  unsigned char *src_mac_addr;

  pmsg->ppkt->offset = sizeof(struct ethhdr) + sizeof(i5_message_header_type);
  src_mac_addr = i5MessageSrcMacAddressGet(pmsg);
  i5Trace("Received Error Response Message from "I5_MAC_DELIM_FMT" %04x on %s\n",
    I5_MAC_PRM(src_mac_addr), i5MessageIdentifierGet(pmsg), pmsg->psock->u.sll.ifname);

  i5VendorInformMessageRecieve(pmsg, i5MessageErrorResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_PRE_PROCESS, src_mac_addr);

  rc |= i5TlvR2ErrorCodeTypeExtract(pmsg);

  if (i5_config.cbs.process_err_resp_msg) {
    i5_config.cbs.process_err_resp_msg();
  }

  i5VendorInformMessageRecieve(pmsg, i5MessageErrorResponseValue,
    I5_VNDR_RCV_FLAGS_CALL_CB_POST_PROCESS, src_mac_addr);

  i5MessageFree(pmsg);

  /* Clean up after sending Error Response Message */
  i5DmGlistCleanup(&i5_config.err_code_list);
  ieee1905_glist_init(&i5_config.err_code_list);
}

static bool i5MessageEncryptionRequired(i5_message_type *pmsg, i5_dm_device_type *pdevice)
{
  bool encrypt = TRUE;
  unsigned short message_type;
  if (!pdevice || !I5_DEV_IS_PTK_PRESENT(pdevice)) {
    /* when pdevice is NULL destination can be multicast address.
     *  Dont encrypt packets being sent to multicast address.
     *  Dont encrypt if ptk is not derived yet.
    */
    encrypt = FALSE;
  } else if (I5_IS_MSG_MCAST(pmsg->flags)) {
    /* If message is relayed multicast or reliable multicast then dont encrypt */
    encrypt = FALSE;
  } else {
    message_type = i5MessageTypeGet(pmsg);
    switch(message_type)
    {
      case i5MessageApAutoconfigurationResponseValue:
      case i5MessageDirectEncapDPPValue:
      case i5Message1905EncapEAPOLValue:
        encrypt = FALSE;
	break;
      default:
	break;
    }
  }
  return encrypt;
}

static bool i5MessageIsMulticast(i5_message_type *pmsg)
{
  bool is_multicast = FALSE;
  unsigned short message_type;

  if (i5MessageRelayIndicatorGet(pmsg)) {
     is_multicast = TRUE;
  } else if (memcmp(i5MessageDstMacAddressGet(pmsg), I5_MULTICAST_MAC, MAC_ADDR_LEN) == 0) {
     is_multicast = TRUE;
  } else {
    message_type = i5MessageTypeGet(pmsg);
    switch(message_type)
    {
      case i5MessageTopologyNotificationValue:
      case i5MessageAssociationStatusNotificationValue:
        is_multicast = TRUE;
	break;
      default:
	break;
    }
  }
  return is_multicast;
}

/* Extraxt associated STA MLD configuration tlv's. */
int i5MessageExtractAssociatedSTAMLDConfigurationTlvs(i5_message_type *pmsg, i5_dm_device_type *pdevice)
{
  unsigned char *pvalue, sta_mld_mac[MAC_ADDR_LEN] = {0};
  unsigned int length = 0;
  int rc = 0;
  i5_dm_clients_type *pdmclient;

  i5MessageReset(pmsg);

  /* In message there can be multiple associated STA MLD tlv's. For each tlv extract the sta mld
   * mac and fetch the matching client from device.
   * For valid client device update sta mld configuration along with affiliated sta details.
   */
  while ((rc = i5MessageTlvExtract(pmsg, i5TlvAssociatedSTAMLDConfigurationValueType,
    &length, &pvalue, i5MessageTlvExtractWithoutReset)) == 0) {
    if (length < i5TlvAssociatedSTAMLDConfiguration_Min_Length) {
      i5TraceError("Length %u is less than Minimum required length %u\n",
        length, i5TlvAssociatedSTAMLDConfiguration_Min_Length);
      continue;
    }
    eacopy(pvalue, sta_mld_mac);
    pdmclient = i5DmFindClientInDevice(pdevice, sta_mld_mac, NULL);
    if (!pdmclient) {
      i5TraceInfo("Could not find the client corresponding to sta mld mac ["I5_MAC_DELIM_FMT"] \n",
        I5_MAC_PRM(sta_mld_mac));
      continue;
    }

    if (pdmclient->mld_conf) {
      i5TraceInfo("Renew MLD configuration for sta mld mac ["I5_MAC_DELIM_FMT"]\n",
        I5_MAC_PRM(sta_mld_mac));
      i5DmGlistCleanup(&pdmclient->mld_conf->affiliated_stas);
      free(pdmclient->mld_conf);
    }

    pdmclient->mld_conf = (i5_sta_mld_conf_t*)calloc(1, sizeof(*(pdmclient->mld_conf)));
    if (!pdmclient->mld_conf) {
      i5TraceDirPrint("Failed to allocate memory to store sta mld configuration\n");
      rc = -1;
      goto end;
    }
    ieee1905_glist_init(&pdmclient->mld_conf->affiliated_stas);
    eacopy(sta_mld_mac, pdmclient->sta_mld);
    rc = i5TlvAssociatedSTAMLDConfigurationExtract(pvalue, length, pdmclient);
  }

end:
  return rc;
}
#endif /* MULTIAP */
