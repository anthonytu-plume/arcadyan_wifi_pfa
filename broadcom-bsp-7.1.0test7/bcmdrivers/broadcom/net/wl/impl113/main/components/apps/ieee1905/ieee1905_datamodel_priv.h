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

#ifndef _IEEE1905_DATAMODEL_PRIV_H_
#define _IEEE1905_DATAMODEL_PRIV_H_

/*
 * IEEE1905 Data-Model
 */

#include "ieee1905_datamodel.h"
#include "ieee1905_socket.h"
#include "ieee1905_message.h"
#include "ieee1905_message_r3.h"

extern i5_dm_network_topology_type i5_dm_network_topology;

int i5DmIsMacNull(unsigned char *mac);
int i5DmIsMacWildCard(unsigned char *mac);
int i5DmAnyWirelessInterfaceUp(i5_dm_device_type *deviceToCheck);
int i5DmDeviceIsSelf(unsigned char *device_id);
/* Get the self device pointer */
i5_dm_device_type *i5DmGetSelfDevice();
void i5DmDeviceFree(i5_dm_device_type *device);
/* If STA is Backhaul STA, Remove the device also from Topology */
void i5DmDeviceFreeForBackhaulSTA(i5_dm_device_type const *parent_dev, unsigned char *bSTA_mac);
i5_dm_interface_type *i5DmInterfaceGetLocalPlcInterface(void);
int i5DmIsInterfaceWireless(unsigned short mediaType);
int i5DmIsInterfacePlc(unsigned short mediaType, unsigned char const *netTechOui);
int i5DmIsInterfaceEthernet(unsigned short mediaType);
i5_dm_interface_type *i5DmInterfaceFind(i5_dm_device_type const *parent, unsigned char const *interface_id);
i5_dm_interface_type *i5DmFindInterfaceFromIfname(i5_dm_device_type const *parent, char *ifname,
  unsigned char ifname_len);
/* Find the Interface from all the device in the network */
i5_dm_interface_type *i5DmFindInterfaceFromNetwork(unsigned char *interface_id);
/* Find interface based on the band */
i5_dm_interface_type *i5DmFindInterfaceFromBand(i5_dm_device_type *pDevice, unsigned char band);
void i5DmLinkMetricsActivate(void);
void i5DmSetLinkMetricInterval (unsigned int newIntervalMsec);
unsigned char const* i5DmGetNameForMediaType(unsigned short mediaType);
void i5DmInterfaceStatusSet(i5_dm_device_type *device, unsigned char * interfaceId, int ifindex,
  unsigned int status);
void i5DmInterfacePending(i5_dm_device_type *device);
void i5DmInterfaceDone(i5_dm_device_type *pDevice);
i5_dm_interface_type *i5DmInterfaceUpdate(i5_dm_device_type *device, unsigned char *interface_id, int version, unsigned short media_type,
                        unsigned char const *media_specific_info, unsigned int media_specific_info_size,
                        i5MacAddressDeliveryFunc deliverFunc, char const *ifname, unsigned char status);
int i5DmInterfacePhyUpdate(i5_dm_device_type *pdevice, unsigned char *interface_id,
                           unsigned char const *pNetTechOui, unsigned char const *pNetTechVariant, unsigned char const *pNetTechName, unsigned char const *url);
int i5DmBridgingTupleUpdate(i5_dm_device_type *device, int version, char *ifname,
  unsigned char tuple_num_macaddrs, unsigned char *bridging_tuple_list, unsigned char *br_addr);
int i5DmBridgingTuplePending(i5_dm_device_type *pdevice);
int i5DmBridgingTupleDone(i5_dm_device_type *pdevice);
int i5DmLegacyNeighborPending(i5_dm_device_type *device);
int i5DmLegacyNeighborDone(i5_dm_device_type *device);
int i5DmLegacyNeighborUpdate(i5_dm_device_type *device, unsigned char *local_interface_id,
  unsigned char *neighbor_interface_id);
i5_dm_legacy_neighbor_type *i5DmLegacyNeighborFind(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor_interface_id);
int i5Dm1905NeighborPending(i5_dm_device_type *device);
int i5Dm1905NeighborDone(i5_dm_device_type *device);
i5_dm_1905_neighbor_type * i5Dm1905NeighborUpdate(i5_dm_device_type *device,
  unsigned char *device_id, unsigned char *local_interface_id,
  unsigned char *neighbor1905_al_mac_address, unsigned char *neighbor1905_interface_id,
  unsigned char *intermediate_legacy_bridge, char *localifName, int localifindex,
  unsigned char createNeighbor);
i5_dm_1905_neighbor_type *i5Dm1905GetLocalNeighbor (unsigned char const *neighbor1905_interface_id);
i5_dm_1905_neighbor_type *i5Dm1905NeighborFind(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor1905_al_mac_address);
/* Is 'neighbor1905_al_mac_address" a neighbor. If parent is NULL then get local device or else use
 * parent device pointer. Return first neighbor entry if found
 */
i5_dm_1905_neighbor_type *i5DmIs1905ALMacANeighbor(i5_dm_device_type *parent,
  unsigned char *neighbor1905_al_mac_address);
int i5Dm1905NeighborFree(i5_dm_device_type *parent, i5_dm_1905_neighbor_type *neighbor_1905);
int i5Dm1905NeighborBandwidthUpdate (i5_dm_1905_neighbor_type *neighbor, unsigned short MacThroughputCapacity,
                                     unsigned short availableThroughputCapacity, unsigned int rxBytesCumulative, unsigned char* sourceAlMac);
i5_dm_interface_type *i5Dm1905GetLocalInterface(i5_dm_1905_neighbor_type const *neighbor);
void i5DmDeviceQueryStateSet(i5_dm_device_type *device, unsigned char state);
unsigned char i5DmDeviceQueryStateGet(i5_dm_device_type *device);
void i5DmWaitForGenericPhyQuery(i5_dm_device_type *destDev);
unsigned char i5DmAreThereNodesWithVersion(int nodeVersion);
i5_dm_device_type *i5DmDeviceNew(unsigned char *device_id, int version, char const* pDevFriendlyName);
i5_dm_device_type *i5DmDeviceFind(unsigned char const *device_id);
i5_dm_device_type *i5Dm1905NeighborDeviceFind(i5_dm_1905_neighbor_type *neighbor_1905);
void i5DmDeviceTopologyQuerySendToAllNew(i5_socket_type *psock);
int i5DmDeviceTopologyChangeProcess();
i5_dm_device_type *i5DmDeviceNewIfNew(unsigned char *neighbor_al_mac_address);
void i5DmTopologyFreeUnreachableDevices(bool idle_check);
void i5DmDeviceFreeUnreachableNeighbors(i5_dm_device_type *device, int ifindex,
  unsigned char *neighbor_interface_list, unsigned int length);
/* Remove neighbor entry based on the local interface ID */
void i5DmFreeNeibhorsFromInterfaceId(i5_dm_device_type *pDevice, unsigned char *interface_id);
void i5DmDeviceRemoveStaleNeighborsTimer(void *arg);
int i5DmIsWifiBandSupported(char *ifname, unsigned int freqBand);

int  i5DmCtlSizeGet(void);
void i5DmCtlAlMacRetrieve(char *pMsgBuf);
void i5DmCtlRetrieve(char * pMsgBuf);

void i5DmRetryPlcRegistry(void);
/* Find Neighbor other than Remote Interface for Same Neighbor AL MAC */
i5_dm_1905_neighbor_type *i5Dm1905FindNeighborOtherThanRemoteInterface(i5_dm_device_type const *parent,
                                  unsigned char *neighbor1905_al_mac_address, unsigned char const *remote_interface_id);
i5_dm_1905_neighbor_type *i5Dm1905FindNeighborByRemoteInterface(i5_dm_device_type const *parent, unsigned char const *remote_interface_id);
int i5DmGetInterfacesWithNeighbor(unsigned char const *neighbor_al_mac,
                                  unsigned char * local_interface_mac_addrs, unsigned char * neighbor_interface_mac_addrs, int maxInterfaces);
/* Find the number of links with self device MAC from neighbor's neighbor list */
int i5DmGetInterfacesWithSelfFromNeighborsNeighborList(unsigned char *neighbor_al_mac,
  unsigned char *self_al_mac, unsigned char *local_interface_mac_addrs,
  unsigned char *neighbor_interface_mac_addrs, int maxInterfaces);
void i5Dm1905NeighborUpdateIntermediateBridgeFlag(i5_dm_device_type *device, i5_dm_1905_neighbor_type *neighbor, unsigned char bridgeFlag);
void i5DmRefreshDeviceTimer(i5_dm_device_type *pNeighDevice, unsigned char *alMacAddress,
  char createFlag);
void i5DmSetFriendlyName(const char * name);
int  i5DmInit(unsigned int supServiceFlag, int isRegistrar, unsigned char device_mode);
void i5DmDeinit(void);
i5_wsc_m2_type *i5DmM2New(unsigned char *m2, unsigned int m2_len);
void i5DmM2ListFree();
void i5DmM1StoredDataReset();
/* Update the parent devices for all the devices in the network */
void i5DmUpdateParentDevice();

#ifdef MULTIAP
/* Count the number of agents in the network */
unsigned int i5DmCountNumOfAgents();
/* Count the number of BSS in the network based on mapFlags. But If the device pointer is provided
 * then count only for that device
 */
unsigned int i5DmCountNumOfBSS(i5_dm_device_type *pDevice, unsigned char mapFlags);
/* Count the number of bSTA interfaces on a device */
unsigned int i5DmCountNumOfbSTAInterfaces(i5_dm_device_type *pDevice);
/* Find the BSS from all the device in the network */
i5_dm_bss_type *i5DmFindBSSFromNetwork(unsigned char *bssid);
/* Find the APMLD from all the device in the network. If the link_id is not -1, then it will find
 * the AP MLD for a particular link
 */
i5_dm_bss_type *i5DmFindAPMLDFromNetwork(unsigned char *mld_addr, int8 link_d);
/* Find the BSS in a device */
i5_dm_bss_type *i5DmFindBSSFromDevice(i5_dm_device_type *pdmdev, unsigned char *bssid);
/* Find the BSS in Forced Inactive Main List of Network */
i5_dm_bss_type *i5DmFindBSSFromForcedInactList(unsigned char *bssid);
/* Find duplicate mac in a device */
const char *i5DmFindMacFromDevice(i5_dm_device_type *pdmdev, unsigned char *mac);
/* Find the AP MLD in a device. If the link_id is not -1, then it will find the AP MLD for a
 * particular link
 */
i5_dm_bss_type *i5DmFindAPMLDFromDevice(i5_dm_device_type *pdmdev, unsigned char *mld_addr,
  int8 link_id);
/* Find MLD interface in a device using link ID */
i5_dm_interface_type *i5DmFindMLDInterfaceFromLinkID(i5_dm_device_type *pdmdev, int8 link_id);
/* Find the BSS in a Interface */
i5_dm_bss_type *i5DmFindBSSFromInterface(i5_dm_interface_type *pdmif, unsigned char *bssid);
/* Find the BSS in a Interface from bss index */
i5_dm_bss_type *i5DmFindBSSFromInterfaceForBSSIdx(i5_dm_interface_type *pdmif,
  char bssidx);
/* Find the AP MLD in a Interface */
i5_dm_bss_type *i5DmFindAPMLDFromInterface(i5_dm_interface_type *pdmif, unsigned char *mld_addr);
/* Find the BSS in a Interface matching with ifname */
i5_dm_bss_type *i5DmGetBSSMatchingIfnameFromInterface(i5_dm_interface_type *pdmif,
  const char *bssid);
/* Find the BSS with matching SSID in the Interface */
i5_dm_bss_type *i5DmFindBSSMatchingSSIDFromInterface(i5_dm_interface_type *pdmif,
  ieee1905_ssid_type *ssid);
/* Find the BSS with matching SSID in the device */
i5_dm_bss_type *i5DmFindBSSMatchingSSIDFromDevice(i5_dm_device_type *pdmdev,
  ieee1905_ssid_type *ssid);
/* Find the BSS with matching SSID in the interface */
i5_dm_bss_type *i5DmFindBSSMatchingSSIDFromInterface(i5_dm_interface_type *pdmif,
  ieee1905_ssid_type *ssid);
/* Find the Client in a BSS */
i5_dm_clients_type *i5DmFindClientInBSS(i5_dm_bss_type *pdmbss, unsigned char *mac);
/* Find the Client(With Client MAC, MLD MAC or Affiliated STA MAC) in a Topology */
i5_dm_clients_type *i5DmFindClientInTopology(unsigned char *mac);
/* Find the Upstream Interface of a Client in Topology */
i5_dm_interface_type *i5DmFindUpstreamIFROfClientInTopology(unsigned char *sta_mac,
  unsigned char sta_ifr_band);
/* Find the Client's new entry in Topology (roamed and added to new device) */
i5_dm_clients_type *i5DmFindClientNewEntryInTopology(i5_dm_clients_type* i5_assoc_sta);
/* Find the Client in a Device */
i5_dm_clients_type *i5DmFindClientInDevice(i5_dm_device_type *pdmdev, unsigned char *mac,
  i5_sta_mld_affiliated_sta_conf_t **out_affiliated_sta);
/* Find the Client in a Interface */
i5_dm_clients_type *i5DmFindClientInInterface(i5_dm_interface_type *pdmif, unsigned char *mac);
/* Find a Bachahul BSS in a Device */
i5_dm_bss_type *i5DmFindBHBSSInDevice(i5_dm_device_type *pdmdev);
/* Create New BSS */
i5_dm_bss_type *i5DmBSSNew(i5_dm_interface_type *parent, char *ifname, unsigned char *bssid,
  unsigned char *ssid, unsigned char ssid_len, unsigned char mapFlags, unsigned char *mld_addr);
/* Remove BBS from the interface */
int i5DmBSSFree(i5_dm_interface_type *parent, i5_dm_bss_type *bss);
/* Create New Client */
i5_dm_clients_type *i5DmClientNew(i5_dm_bss_type *parent, unsigned char *mac,
  i5_timeval_t assoc_tm, i5_assoc_disassoc_fn_arg_t *args);
/* Remove STA from the BSS */
int i5DmClientFree(i5_dm_bss_type *parent, i5_dm_clients_type *client);
/* Add the BSS and update the SSID */
int i5DmBSSUpdate(i5_dm_device_type *pdevice, unsigned char *interface_id, unsigned char *bssid,
  ieee1905_ssid_type *ssid, uint8 caps);
/* Add the Client and update the time */
int i5DmClientUpdate(i5_message_type *pmsg, i5_dm_device_type *pdevice, unsigned char *bssid,
  unsigned char *mac, unsigned short time_elapsed);
/* Update the client capability */
void i5DmUpdateClientCapability(i5_dm_clients_type *pdmclient, unsigned char *assoc_frame,
  unsigned int assoc_frame_len);
/* Associate a client to device */
i5_dm_clients_type *i5DmAssociateClient(i5_dm_device_type *pdmdev, unsigned char *bssid,
  unsigned char *mac, i5_assoc_disassoc_fn_arg_t *args);
/* Disassociate a client from device */
void i5DmDisAssociateClient(i5_dm_device_type *pdmdev, unsigned char *bssid, unsigned char *mac,
  i5_assoc_disassoc_fn_arg_t *args);
/* Free the memory allocated for STAs and BSSs in steer request structure */
void i5DmSteerRequestInfoFree(ieee1905_steer_req *steer_req);
/* Free the memory allocated for Channel Scan Request Msg structure */
void i5DmChannelScanRequestInfoFree(ieee1905_chscan_req_msg *chscan_req);
/* (Re)Initialize Single Channel Scan Result Msg structure object */
void i5DmChannelScanResultItemInit(ieee1905_chscan_result_item *chscan_rpt_item);
/* (Re)Initialize All Channel Scan Result Msg structure objects in this Radio */
void i5DmChannelScanResultItemInitPerRadio(ieee1905_per_radio_opclass_list *ifr, ieee1905_chscan_report_msg *chscan_rpt);
/* Free the memory allocated for Channel Scan Result Msg structure */
void i5DmChannelScanResultInfoFree(ieee1905_chscan_report_msg *chscan_rpt);
/* Closes the steering opportunity timer */
void i5DmDeviceSteerOpportunityTimeout(void *arg);
/* Creates Steering Opportunity Timer for the particular device */
void i5DmSteerOpportunityTimer(i5_dm_device_type *destDev, unsigned short opportunity_window);
/* Check if is there any steer opportunity for the device */
int i5DmIsSteerOpportunity(i5_dm_device_type *destDev);
/* Free the memory allocated for block unblock request structure */
void i5DmBlockUnblockInfoFree(ieee1905_block_unblock_sta *block_unblock_sta);
/* Find controller in the network */
i5_dm_device_type *i5DmFindController();
/* Find Agent running with Controller on RootAP in the network */
i5_dm_device_type *i5DmFindControllerAgent();
/* Free the memory allocated for config list structure */
void i5DmConfigListFree(ieee1905_policy_config *config_list);
/* Find if the MAC is in ieee1905_sta_list list */
int i5DmIsMACInList(ieee1905_glist_t *list, unsigned char *mac);
/* Add the MAC in ieee1905_sta_list list */
int i5DmAddMACInList(ieee1905_glist_t *list, unsigned char *mac);
/* Update the transmitter and reciever link metric. updateFlag is 0 for TX, 1 for Rx and 2 for Both */
int i5Dm1905NeighborLinkMetricUpdate(i5_dm_1905_neighbor_type *neighbor,
  ieee1905_backhaul_link_metric *metric, unsigned int rxBytesCumulative, unsigned char updateFlag);
/* Get the Regulatory class to Channel mapping array */
i5_dm_rc_chan_map_type *i5DmGetRCChannelMap(unsigned int *reg_class_count);
/* Remove new channels for MAP certification tests */
void i5DmRemoveNewChannelsFromRCChannelMap();
/* Update the DFS status of the current operating channel from channel preference report */
void i5DmUpdateDFSStatusFromChannelPreference(i5_dm_interface_type *ifr);
/* Copy AP Capability */
int i5DmCopyAPCaps(ieee1905_ap_caps_type *ToApCaps, ieee1905_ap_caps_type *FromApCaps);
/* Copy Radio Capability */
int i5DmCopyRadioCaps(ieee1905_radio_caps_type *ToRadioCaps,
  ieee1905_radio_caps_type *FromRadioCaps);
/* Copy Channel Scan Capability */
int i5DmCopyChScanCaps(ieee1905_channel_scan_caps_type *ToChScanCaps,
  ieee1905_channel_scan_caps_type *FromChScanCaps);
/* Copy Channel Scan Request data for this Radio */
int i5DmCopyChScanRequestPerRadio(ieee1905_per_radio_opclass_list *ToChScanReq,
  ieee1905_per_radio_opclass_list *FromChScanReq);
/* Check if all the wireless interfaces configured */
int i5DmIsAllInterfacesConfigured();
/* Check M2 is sent to all the wireless interfaces and configured in controller for the Agent */
int i5DmIsM2SentToAllInterfaces(i5_dm_device_type *pdevice);
/* Check if M1 sent to all the wireless interfaces configured */
int i5DmIsM1SentToAllWirelessInterfaces();
/* Check if M2 received by all the wireless interfaces configured */
int i5DmIsM2ReceivedByAllWirelessInterfaces();
/* Check if M2 is received by any one of the wireless interface */
int i5DmIsM2ReceivedByAnyOneWirelessInterface();
/* Pre configure all virtual radios */
void i5DmPreConfigureVirtualInterfaces();
/* Process AP Metric Reporting Policy */
void i5DmProcessAPMetricReportingPolicy();
/* Process the Channel Scan Reporting Policy */
void i5DmProcessChannelScanReportingPolicy();
/* Find the interface metric policy */
ieee1905_ifr_metricrpt *i5DmFindMetricReportPolicy(unsigned char *ifrMAC);
/* Is this neighbor device running in the self device */
int i5DmIsNeighborDeviceOnSameDevice(i5_dm_device_type *neighbor_device);
/* Unset the state of all BSS and clients */
void i5DmBSSClientPending(i5_dm_device_type *device);
/* Remove all the BSS and clients with state not set */
void i5DmBSSClientDone(i5_dm_device_type *device);
/* Unset the state of all the clients */
void i5DmClientPending(i5_dm_device_type *device);
/* Remove all the clients whose state not set. Returns 1 if it removed any STA */
int i5DmClientDone(i5_dm_device_type *device);
/* Update AP Caps */
void i5DmUpdateAPCaps(char *ifname, i5_dm_interface_type *pdmif);
/* Free Radio Caps */
void i5DmFreeRadioCaps(ieee1905_radio_caps_type *RadioCaps);
/* Free Channel Scan Caps */
void i5DmFreeChScanCaps(ieee1905_channel_scan_caps_type *ChScanCaps);
/* Add the SSID to the BSS Info table */
ieee1905_client_bssinfo_type *i5DmAddSSIDToBSSTable(ieee1905_ssid_type *ssid,
  unsigned char mapFlags);
/* Find the SSID in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDInBSSTable(ieee1905_ssid_type *ssid);
/* Find the SSID and matching AKM in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDAndAKMInBSSTable(ieee1905_ssid_type *ssid,
  unsigned short AuthType);
/* Find the MDID in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindMDIDInBSSTable(unsigned short mdid);
/* Find the SSID and matching band flag in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDAndBandInBSSTable(ieee1905_ssid_type *ssid,
  unsigned char band_flag);
/* Check if the STA is backhaul STA */
int i5DmIsSTABackhaulSTA(i5_dm_bss_type *bss, i5_dm_clients_type *sta);
/* Update the MAP Flags in all the BSS of a interface from Controllers BSS Table */
void i5DmUpdateMAPFlagsFromControllerBSSTable(i5_dm_device_type *pdevice,
  i5_dm_interface_type *pdmif);
/* strcat function with relloc buffer functionality in-built */
int i5_dm_strcat_with_realloc_buffer(char **outdata, int* outlen, int *totlen,
  int len_extend, char *tmpline);
/* Convert to hex */
void i5_dm_bytes_to_hex(unsigned char* str, int strbuflen, unsigned char* utf8, int utf8buflen);
/* Get the printable data model buffer for etxtended data model CLI command */
char *i5DmGetExtendedDataModelBuffer(unsigned int *MsgBuf_len);

/* Extract Number of Channels and Channel List from rc_map for given Operating Class */
i5_dm_rc_chan_map_type *i5DmGetChannelListFmRCMap(unsigned char curr_opclass);
/* Set Interface Flag Channel Scan is Running */
void I5DmSetChScanRunning(i5_dm_interface_type *i5_ifr, t_I5_CHSCAN_TYPE scan_type, t_I5_CHSCAN_STATUS status);
/* If Operating Class is Found, Return Success = 1, else Failure = 0 */
int i5DmISOperatingClassSupported(i5_dm_interface_type *pdmif, unsigned char in_opclass);
/* If Channel found in Operating Class, Return Success = 1, else Failure = 0 */
int i5DmISChannelSupported(i5_dm_interface_type *pdmif, unsigned char in_opclass, unsigned char in_channel);
/* Create an Empty Channel Scan Result Item, and Append it to Channel Scan Result List */
ieee1905_chscan_result_item * i5DmAppendEmptyChScanResult(unsigned char *radio_mac, unsigned char curr_opclass,
  unsigned char curr_channel, unsigned char scan_status_code, ieee1905_chscan_report_msg *chscan_rpt);
/* Create Channel Scan Request Object in Self Device for OnBoot Scan */
int i5DmCreateChScanRequestFmCapabilities(ieee1905_chscan_req_msg *chscan_req);
/* Store Empty Channel Scan Results in Self Device to send Result for Requested Channel Scan - Stored */
/* Create MLO Channel Scan Request Object in Self Device for OnBoot Scan */
int i5DmCreateMloChScanRequestFmCapabilities(ieee1905_chscan_req_msg *chscan_req);
int i5DmStoreEmptyChScanResultsFmCapabilities(i5_dm_device_type *pDeviceCtrl);
/* Create Empty Channel Scan Results from received Channel Scan Request Structure */
int i5DmCreateEmptyChScanResultsFmRequest(ieee1905_chscan_req_msg *chscan_req,
  ieee1905_chscan_report_msg *chscan_rpt, unsigned char in_status_code);
/* Append Neighbor List Item, using Stored Result Item in Self Device */
int i5DmAppendStoredChScanResultNbr(ieee1905_chscan_result_item *emt_p,
  ieee1905_chscan_result_item *fild_p);
/* Free the memory allocated for Channel Scan Result Nbr list */
void i5DmChScanResultNbrFree(ieee1905_chscan_report_msg *fild_chscan_rpt, ieee1905_chscan_report_msg *chscan_rpt);
/* Copy Channel Scan Results from Results stored in Self Device */
int i5DmCopyChScanResults(ieee1905_chscan_report_msg *fild_chscan_rpt,
  ieee1905_chscan_report_msg *emt_chscan_rpt, unsigned char in_status_code, bool append_nbrs);
/* Check if All Channel Scan Results from Results stored in Self Device are Ready to Send */
int i5DmAreChScanResultsReady(ieee1905_chscan_report_msg *chscan_rpt);
/* Find the OpClass & Channel in Channel Scan Request per Radio */
ieee1905_per_opclass_chan_list *i5DmFindChannelInScanRequest(ieee1905_per_radio_opclass_list *ifr,
  unsigned char in_opclass, unsigned char in_channel, int *out_idx_chan);
/* Find the channel number in scan result of a device */
ieee1905_chscan_result_item *i5DmFindChannelInScanResult(ieee1905_chscan_report_msg *chscan_rpt,
  unsigned char opclass, unsigned char channel);
/* Find the channel number in scan result of a device */
ieee1905_chscan_result_nbr_item *i5DmFindBSSIDInScanResult(ieee1905_chscan_result_item *result,
  unsigned char *bssid);
/* Update Channel Scan Status Code of relavant Results in SelfDevice for a Radio to "set_status" */
void i5DmUpdateChannelScanStatusPerRadio(i5_dm_device_type *device, ieee1905_per_radio_opclass_list *ifr,
  int if_status, unsigned char set_status);
/* Update Scan_Required Flag, Checking when Last Scan happened */
void i5DmUpdateChScanRequiredPerRadio(i5_dm_device_type *device, ieee1905_per_radio_opclass_list *ifr);
/* Parse Chanspec For Pry Info pointer */
void i5DmParseChanspecForPry(chanspec_t chanspec, ieee1905_chan_pry_t* pry_ptr);
/* Increment Pry Count for This Channel */
void i5DmIncrementPryCount(ieee1905_chan_pry_info_t *pry_info,
  ieee1905_chan_pry_t *pry_ptr, uint8 channel);
/* Helper function to derive Bandwidth from Channel Scan Result String */
uint i5DmGetBandWidthFromChScanStr(char* str_ch_bw);
/* Remove duplicate sta entry from self device entry from assoclist */
int i5DmRemoveDuplicateStaFromSelfDevice(unsigned char *bssid, unsigned char *sta_mac,
  i5_dm_clients_type *pNewClient);
/* Find vlan id in traffic separation policy list */
ieee1905_ts_policy_t* i5DmTSPolicyFindVlanId(ieee1905_glist_t *list, unsigned short vlan_id);
/* Find vlan SSID in traffic separation policy list. Also return VLAN ID */
ieee1905_ssid_list_type* i5DmTSPolicyFindSSID(ieee1905_glist_t *list, unsigned char *ssid,
  unsigned short *vlan_id);
/* Find vlan SSID in traffic separation policy's SSID list */
ieee1905_ssid_list_type* i5DmTSPolicyFindSSIDinSSIDList(ieee1905_ts_policy_t *ts_policy,
  unsigned char *ssid);
/* Add VLAN ID to list of type ieee1905_ts_policy_t */
ieee1905_ts_policy_t *i5DmAddVLANIDToList(ieee1905_glist_t *list, unsigned short vlan_id);
/* Add SSID to list of type ieee1905_ssid_list_type */
ieee1905_ssid_list_type *i5DmAddSSIDToList(ieee1905_glist_t *ts_policy_list,
  ieee1905_glist_t *add_to_list, ieee1905_ssid_type *ssid);
/* Clean up Traffic separation policy */
void i5DmTSPolicyCleanup(ieee1905_glist_t *list);
/* Find STA MLD MAC in TID-To-Link Mapping(TTLM) List */
i5_ttlm_t* i5DmTTLMPolicyFindSTAMLDMACinTTLM(ieee1905_glist_t *ttlm_list,
  unsigned char *in_sta_mld_mac);
/* Find MLD MAC in TID-To-Link Mapping(TTLM) Policy List */
i5_ttlm_policy_t* i5DmTTLMPolicyFindMLDMAC(ieee1905_glist_t *ttlm_policy_list,
  unsigned char *in_mld_mac);
/* Clean up TID-To-Link Mapping (TTLM) Policy */
void i5DmTTLMPolicyCleanup(ieee1905_glist_t *ttlm_policy_list);
/* Clean up QoS Management Descriptor List */
void i5DmQoSMgmtDescriptorListCleanup(ieee1905_glist_t *qosmgmt_desc_list);
/* Clean up QoS Management Policy */
void i5DmQoSMgmtPolicyCleanup(ieee1905_qosmgmt_policy_t *qosmgmt_config);
/* Add Error Code to list of type ieee1905_err_code_t */
ieee1905_err_code_t *i5DmAddErrorCodeToList(map_p2_err_codes_t err_code, unsigned char *bssid,
  unsigned int service_prio_rule_id, unsigned short qm_id);
/* Cleanup fronthaul and backhaul AKM suites lists of device */
void i5DmAKMSuitesCleanup(i5_dm_akm_suite_caps_t *akm_suites);
/* Store JSON encoded dpp config resp obj to the list */
ieee1905_dpp_config_resp_type_t* i5DmDPPConfigRespNew(char *resp_data, unsigned int resp_len);
/* Free JSON encoded dpp config resp obj list */
void i5DmDPPConfigRespListFree();
/* Frees dpp config objects list */
void i5DmDppConfigObjsListFree();
/* Find dpp config object from list matching to RUID */
i5_dpp_config_objs_t *i5DmFindDppConfigObj(unsigned char *RUID);
/* Add client bss info retrieved from bss configuration response to the dpp config objects list */
i5_dpp_config_objs_t *i5DmAddClientBssInfoToDppConfigObjList(ieee1905_client_bssinfo_type *bssinfo);
/* Check if device has established 1905 layer security with the controller */
int i5DmDoesDeviceHasPtk();
/* New Agent AP MLD item */
i5_agent_ap_mld_conf_t *i5DmNewAgentAPMLD(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid, unsigned char *ap_mld_mac, bool append);
/* New Affliated AP item into agent AP MLD item */
i5_ap_mld_affliated_ap_conf_t *i5DmNewAffliatedAP(i5_agent_ap_mld_conf_t *agent_ap_mld,
  unsigned char *ruid, unsigned char *affliated_ap_mac, uint8 link_id);
/* Free affliated AP from affliated AP list stored in i5_dm_network_topology */
void i5DmFreeAffliatedAP(ieee1905_ssid_type *ssid, unsigned char *affliated_ap_mac);
/* Create AP MLD configuration in controller for a device based on the BSS info */
void i5DmCreateAPMLDConfiguration(i5_dm_device_type *pdevice,
  ieee1905_glist_t *agent_ap_mld_conf, bool isReconfigure);
/* Frees Agent AP MLD Configuration list */
void i5DmAgentAPMLDConfigListFree(ieee1905_glist_t *agent_ap_mld_conf);
/* Create Backhaul STA MLD configuration in controller for a device */
void i5DmCreateBackhaulSTAMLDConfiguration(i5_dm_device_type *pdevice,
  i5_bsta_mld_conf_t *bsta_mld_conf, bool isReconfigure);
/* Find SSID of an Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindSSIDInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid);
/* Find SSID of an non pseudo Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindNonPseudoSSIDInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid);
/* Find MLD Address of an Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindAPMLDMACInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  uint8 *ap_mld_mac);
/* Find the SSID and RUID in Agent AP MLD Configuration list. This is useful incase of pseudo
 * MLO APs are present in the list. SSID's will be same but RUIDs will be different.
 * return 1 if it finds else return 0
 * out_agent_ap_mld will point to i5_agent_ap_mld_conf_t and out_affliated_ap will point to
 * i5_ap_mld_affliated_ap_conf_t
 */
int i5DmFindAPMLDAndRUIDInApMLDConfForSSIDAndRUID(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid, unsigned char *ruid, i5_agent_ap_mld_conf_t **out_agent_ap_mld,
  i5_ap_mld_affliated_ap_conf_t **out_affliated_ap);
/* Find Affliated AP RUID from the Agent AP MLD(SSID) configuration */
i5_ap_mld_affliated_ap_conf_t *i5DmFindRUIDInAgentAPMLD(i5_agent_ap_mld_conf_t *agent_ap_mld,
  unsigned char *ruid);
/* Add a backhaul STA to the backhaul STA MLD conf whenever any association happens */
void i5AddBackhaulSTAMLDConf(unsigned char *ruid, unsigned char *bsta_mld_mac,
  unsigned char *ap_mld_mac);
/* Delete given ruid from affiliated bSTA list */
void i5DeleteBackhaulSTAMLDConf(unsigned char *ruid);
/* Find RUID of backhaul STA from Backhaul STA MLD Configuration */
i5_bsta_mld_affliated_bsta_conf_t *i5DmFindRUIDInbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf,
  unsigned char *ruid);
/* Add given ruid to affiliated bSTA list */
i5_bsta_mld_affliated_bsta_conf_t *i5DmAddAffiliatedbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf,
  unsigned char *ruid, unsigned char *bsta_mac);
/* Delete given ruid from affiliated bSTA list */
void i5DmDeleteAffiliatedbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf, unsigned char *ruid);
/* Process AP and Backhaul STA MLD Configuration which it got in BSS Configuration Result and
 * Topology Response messages
 */
void i5DmProcessAPAndbSTAMLDConfigurationFromAgent(i5_dm_device_type *pdevice,
  ieee1905_glist_t *agent_ap_mld_conf, i5_bsta_mld_conf_t *bsta_mld_conf);
/* Add Port to list of type ieee1905_hld_port_list_t */
ieee1905_hld_port_list_t *i5DmAddHLDportToList(ieee1905_glist_t *list, uint16 port);
/* Add protocol to list of type ieee1905_hld_protocol_list_t   */
ieee1905_hld_protocol_list_t *i5DmAddHLDprotocolToList(ieee1905_hld_port_list_t *port_list,
  uint8 protocol);
/* Find the interface which acts as a Main MLO Link in Self device */
i5_dm_interface_type *i5DmFindMainMLOLinkInterface();
/* Find the interface which acts as a Main MLO Link in a device */
i5_dm_interface_type *i5DmFindMainMLOLinkInterfaceInDevice(i5_dm_device_type *pDevice);
/* Find the main MLO BSS based on the AUX BSS */
i5_dm_bss_type *i5DmFindMainMLOBSSFromAuxBSS(i5_dm_device_type *pDevice, i5_dm_bss_type *pbss);
/* Find affiliated sta in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTAInSTAMLDConfig(i5_sta_mld_conf_t *sta_mld_conf,
  uint8 *sta_mac, uint8 *bssid);
/* Find affiliated sta MAC in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTAMACInSTAMLDConfig(
 i5_sta_mld_conf_t *sta_mld_conf, uint8 *sta_mac);
/* Find affiliated staBSSID in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTABSSIDInSTAMLDConfig(
 i5_sta_mld_conf_t *sta_mld_conf, uint8 *bssid);
/* Add affiliated sta to the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmAddAffiliatedSTAtoSTAMLD(i5_sta_mld_conf_t *sta_mld_conf,
  uint8 *sta_mac, uint8 *bssid, uint8 link_id);
/* Find Target Device is in PATH of Source Device or not */
int i5DmFindDeviceInPath(i5_dm_device_type *src_device, i5_dm_device_type *tgt_device,
  unsigned char *out_NbIF, int out_NbIF_len);
/* Find forced inactive main */
i5_frcd_inact_main_t *i5DmFindForcedInactiveMain(char *ifname);
/* Add forced inactive main to the list */
i5_frcd_inact_main_t *i5DmAddForcedInactiveMain(char *ifname, int8 mld_unit);
/* Find the BSS with highest band for a forced inactive main */
i5_dm_bss_type *i5DmFindMatchingBSSForForcedInactiveMain(i5_dm_device_type *pDevice, int8 mld_unit);
/* Returns the ifname to use for the "mlo scb_stats" iovar for a given MLO client */
char *i5DmGetMLOStatsIfnameForClient(i5_dm_clients_type *pdmclient);
/* Returns the bss where single link mlo sta is associated otherwise NULL */
i5_dm_bss_type *i5DmFindAssociatedBSSOfSingleLinkMLOSTA(i5_dm_clients_type *sta);
/* Find duplicate mac in a device bridging tuple */
i5_dm_bridging_tuple_info_type *i5DmFindMacFromDevBridgingTuple(i5_dm_device_type *pdmdev, unsigned char *mac);
/* Create new dummy BSS for forced inactive Main */
i5_dm_bss_type *i5DmForcedInactiveMainDummyBSSNew(unsigned char *bssid, char *ifname,
  unsigned char *ssid, unsigned char ssid_len, unsigned char mapFlags, int8 mld_unit);
/* Get the supported cipher suites and count */
i5_cipher_t *i5DmGetSupportedCipherSuites(uint8 *cipher_suite_count);
/* Returns 1 if owe transition mode is enabled in any interface otherwise 0 */
int i5DmOweTransitionEnabledInAnyIfr(i5_dm_device_type *pdevice);
#ifdef MULTIAP_PLUGFEST
/* Add message type to start buffer message list */
i5_message_types_list_t *i5DmAddMessageTypeToList(ieee1905_glist_t *list,
  unsigned short message_type);
/* Find message type in start buffer message list */
i5_message_types_list_t *i5DmFindMessageTypeInList(ieee1905_glist_t *list,
  unsigned short message_type);
/* Add message type and identifier to bufferred message list */
i5_buffered_messages_t *i5DmAddToBufferedMessageList(ieee1905_glist_t *list,
  unsigned short message_type, unsigned short message_identifier);
/* Find message type and identifier in bufferred message list */
i5_buffered_messages_t *i5DmFindBufferedMessageInList(ieee1905_glist_t *list,
  unsigned short message_type, unsigned short message_identifier);
/* Add TLV type to bufferred TLV types list */
i5_tlv_types_list_t *i5DmAddToBufferedTLVTypesList(ieee1905_glist_t *list,
  unsigned char type);
#endif /* MULTIAP_PLUGFEST */
/* Clean up BSS info table */
void i5DmBSSInfoListCleanup(ieee1905_glist_t *list);
/* In controller's stored bSTA MLD configuration list, find the bSTA MLD configuration for the
 * given AL MAC address
 */
i5_ctrl_bsta_mld_conf_t *i5DmFindControllerStoredbSTAMLDConf(unsigned char *al_mac);
#endif /* MULTIAP */
/* Returns an interface from self device which is in power down state */
i5_dm_interface_type* i5DmFindPoweredDownIfrInSelfDev(char *ifname);
#endif /* _IEEE1905_DATAMODEL_PRIV_H_ */
