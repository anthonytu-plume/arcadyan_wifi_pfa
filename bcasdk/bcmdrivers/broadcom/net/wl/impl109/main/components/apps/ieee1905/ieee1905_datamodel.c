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
 * IEEE1905 Data-Model
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <linux/if.h>
#include <sys/time.h>
#include <bcmnvram.h>
#include "ieee1905_json.h"
#include "ieee1905_message.h"
#include "ieee1905_trace.h"
#include "ieee1905_tlv.h"
#include "ieee1905_wlcfg.h"
#include "ieee1905_plc.h"
#include "ieee1905_flowmanager.h"
#include "ieee1905_interface.h"
#include "ieee1905_ethstat.h"
#include "ieee1905_wlmetric.h"
#include "ieee1905_utils.h"
#include "ieee1905_glue.h"
#include "ieee1905_timer.h"
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
#include "ieee1905_cmsmdm.h"
#endif
#include "ieee1905.h"
#include "wlif_utils.h"

#define I5_TRACE_MODULE i5TraceDm

#define I5_DM_MAX_LINK_METRICS_LIST_SIZE 16

#define I5_DM_NEIGHBOR_BRIDGE_DISCOVERY_TIMEOUT (2*I5_MESSAGE_TOPOLOGY_DISCOVERY_PERIOD_MSEC)

#ifdef MULTIAP
#define I5_DM_LINK_METRICS_DEFAULT_AUTO_FETCH_INTERVAL_MSEC 0 /* disabled */
#else
/* One timer for fetching link metrics from all devices, NOT "one timer per device" */
#if defined(SUPPORT_IEEE1905_GOLDENNODE)
#define I5_DM_LINK_METRICS_DEFAULT_AUTO_FETCH_INTERVAL_MSEC 0
#else
#define I5_DM_LINK_METRICS_DEFAULT_AUTO_FETCH_INTERVAL_MSEC 10000
#endif
#endif /* MULTIAP */
#define I5_DM_LINK_METRICS_MINIMUM_AUTO_FETCH_INTERVAL_MSEC 5000
#define I5_DM_LINK_METRICS_MAXIMUM_AUTO_FETCH_INTERVAL_MSEC 600000

#define I5_DM_DEVICE_TIMER_ROBUSTNESS            1
#define I5_DM_DEVICE_TIMER_LATENCY_MSEC          2000
#define I5_DM_TOP_DISC_DEVICE_GONE_TIMER         I5_DM_DEVICE_TIMER_ROBUSTNESS*I5_MESSAGE_STANDARD_TOPOLOGY_DISCOVERY_PERIOD_MSEC + I5_DM_DEVICE_TIMER_LATENCY_MSEC

#ifdef MULTIAP
/* Regulatory class to channel map */
static i5_dm_rc_chan_map_type rc_chan_map[] =
{
  /*************************************************************************
  rclass cnt				channels
  **************************************************************************/
  { 81, 13, {  1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13}},
  { 82,  1, { 14,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  { 83,  9, {  1,   2,   3,   4,   5,   6,   7,   8,   9,   0,   0,   0,   0}},
  { 84,  9, {  5,   6,   7,   8,   9,  10,  11,  12,  13,   0,   0,   0,   0}},
  {115,  4, { 36,  40,  44,  48,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {116,  2, { 36,  44,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {117,  2, { 40,  48,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {118,  4, { 52,  56,  60,  64,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {119,  2, { 52,  60,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {120,  2, { 56,  64,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {121, 12, {100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144,   0}},
  {122,  6, {100, 108, 116, 124, 132, 140,   0,   0,   0,   0,   0,   0,   0}},
  {123,  6, {104, 112, 120, 128, 136, 144,   0,   0,   0,   0,   0,   0,   0}},
  {124,  4, {149, 153, 157, 161,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {125,  8, {149, 153, 157, 161, 165, 169, 173, 177,   0,   0,   0,   0,   0}},
  {126,  4, {149, 157, 165, 173,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {127,  4, {153, 161, 169, 177,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {128,  7, { 42,  58, 106, 122, 138, 155, 171,   0,   0,   0,   0,   0,   0}},
  {129,  3, { 50, 114, 163,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
  {130,  7, { 42,  58, 106, 122, 138, 155, 171,   0,   0,   0,   0,   0,   0}},
/* add 6g specific */
  {131,  59, {1, 5, 9, 13, 17, 21, 25, 29, 33, 37, 41, 45, 49, 53, 57, 61, 65,
		69, 73, 77, 81, 85, 89, 93, 97, 101, 105, 109, 113,117, 121, 125, 129,
		133, 137, 141, 145, 149, 153, 157, 161, 165, 169, 173, 177, 181, 185, 189, 193,
		197, 201, 205, 209, 213, 217, 221, 225, 229, 233}},

  {132,  29, {3, 11, 19, 27, 35, 43, 51, 59, 67, 75, 83, 91, 99, 107, 115, 123,
		131, 139, 147, 155, 163, 171, 179, 187, 195, 203, 211, 219, 227, 0}},
  {133,  14, {7, 23, 39, 55, 71, 87, 103, 119, 135, 151, 167, 183, 199, 215, 0}},
  {134,  7, {15, 47, 79, 111, 143, 175, 207, 0}},
  {135,  14, {7, 23, 39, 55, 71, 87, 103, 119, 135, 151, 167, 183, 199, 215, 0}},
  {136,  1, {2, 0}},
  {137,  6, {31, 63, 95, 127, 159, 191, 0}},
};

/* Supported cipher suite selectors supported for BSS(s) by this Multi-AP Agent */
static i5_cipher_t i5_dm_supported_ciphers[] =
{
  {{0x00, 0x0F, 0xAC}, 4}, /* CCMP-128(AES) */
  {{0x00, 0x0F, 0xAC}, 6}, /* BIP-CMAC-128 */
  {{0x00, 0x0F, 0xAC}, 9}, /* GCMP-256 */
  {{0x00, 0x0F, 0xAC}, 12}  /* BIP-GMAC-256 */
};
#endif /* MULTIAP */

void i5DmDeviceFree(i5_dm_device_type *device);

i5_dm_network_topology_type i5_dm_network_topology = {};

unsigned char const* i5DmGetNameForMediaType(unsigned short mediaType)
{
   return i5UtilsGetNameForMediaType(mediaType);
}

int i5DmIsInterfaceWireless(unsigned short mediaType)
{
   return ((mediaType >= I5_MEDIA_TYPE_WIFI_B) && (mediaType <= I5_MEDIA_TYPE_WIFI_BE));
}

int i5DmIsInterfacePlc(unsigned short mediaType, unsigned char const *netTechOui)
{
   return ((mediaType >= I5_MEDIA_TYPE_1901_WAVELET) && (mediaType <= I5_MEDIA_TYPE_1901_FFT)) ||
           ((mediaType == I5_MEDIA_TYPE_UNKNOWN) && (netTechOui) &&
            (I5_GEN_PHY_HPAV2_NETTECHOUI_01 == netTechOui[0]) &&
            (I5_GEN_PHY_HPAV2_NETTECHOUI_02 == netTechOui[1]) &&
            (I5_GEN_PHY_HPAV2_NETTECHOUI_03 == netTechOui[2]) );
}

int i5DmIsInterfaceEthernet(unsigned short mediaType)
{
   return (mediaType <= I5_MEDIA_TYPE_GIGA_ETH);
}

int i5DmIsMacNull(unsigned char *mac)
{
  int index = 0;
  for ( ; index < MAC_ADDR_LEN; index ++) {
    if (mac[index] != 0) {
      return 0;
    }
  }
  return 1;
}

int i5DmIsMacWildCard(unsigned char *mac)
{
  int index = 0;

  for ( ; index < MAC_ADDR_LEN; index ++) {
    if (mac[index] != 0xff) {
      return 0;
    }
  }
  return 1;
}

int i5DmAnyWirelessInterfaceUp(i5_dm_device_type *deviceToCheck)
{
  if (NULL == deviceToCheck) {
    i5TraceError("NULL device passed in\n");
    return 0;
  }
  i5_dm_interface_type*interfaceToCheck = deviceToCheck->interface_list.ll.next;
  while (interfaceToCheck) {
    if ((I5_IS_IFR_WIRELESS(interfaceToCheck->flags)) && (interfaceToCheck->Status != IF_OPER_DOWN)) {
      return 1;
    }
    interfaceToCheck = interfaceToCheck->ll.next;
  }
  return 0;
}

/*
 *  Searches through the available interfaces and returns
 *  whether or not the given frequency band is supported.
 */
int i5DmIsWifiBandSupported(char *ifname, unsigned int freqBand)
{
#if defined(WIRELESS)
  i5_dm_device_type *pdmdev;
  i5_dm_interface_type *pdmif;

  if ((pdmdev = i5DmGetSelfDevice()) != NULL) {
    pdmif = (i5_dm_interface_type *)pdmdev->interface_list.ll.next;
    while (pdmif != NULL) {
      unsigned int freqBandSupported = i5TlvGetFreqBandFromMediaType (pdmif->MediaType);
      if ((i5MessageFreqBand_Reserved != freqBandSupported) && (freqBandSupported == freqBand)) {
        strcpy(ifname, pdmif->wlParentName);
        return 1;
      }
      pdmif = pdmif->ll.next;
    }
  }
#endif
  return 0;
}

void i5DmFillNeighborInterfaceId( void )
{
  i5_dm_device_type        *pCurrDev;
  i5_dm_device_type        *pNeighDev;
  i5_dm_interface_type     *pCurrDevIf;
  i5_dm_1905_neighbor_type *pCurrDevNeigh;
  i5_dm_1905_neighbor_type *pNeighDevNeigh;
  i5_dm_interface_type     *pNeighDevIf;
#ifdef MULTIAP
  i5_dm_bss_type            *pCurrDevBSS;
  i5_dm_bss_type            *pNeighDevBSS;
#endif /* MULTIAP */

  i5Trace("\n");

  pCurrDev = i5_dm_network_topology.device_list.ll.next;
  while ( pCurrDev != NULL ) {
    for (pCurrDevNeigh = pCurrDev->neighbor1905_list.ll.next; pCurrDevNeigh;
      pCurrDevNeigh = pCurrDevNeigh->ll.next) {

      /* For loopback interface the MAC will be NULL so skip NULL interface ID */
      if (i5DmIsMacNull(pCurrDevNeigh->LocalInterfaceId)) {
        continue;
      }

      pCurrDevIf = i5DmInterfaceFind(pCurrDev, pCurrDevNeigh->LocalInterfaceId);
#ifdef MULTIAP
      /* The neighbor interface can be virtual. In that case it will be in the BSS list */
      if (pCurrDevIf == NULL) {
        pCurrDevBSS = i5DmFindBSSFromDevice(pCurrDev, pCurrDevNeigh->LocalInterfaceId);
        if (pCurrDevBSS) {
          pCurrDevIf = (i5_dm_interface_type*)I5LL_PARENT(pCurrDevBSS);
        }
      }
#endif /* MULTIAP */
      pNeighDev = i5Dm1905NeighborDeviceFind(pCurrDevNeigh);
      if (pNeighDev != NULL) {
        pNeighDevNeigh = pNeighDev->neighbor1905_list.ll.next;
        for (pNeighDevNeigh = pNeighDev->neighbor1905_list.ll.next; pNeighDevNeigh;
          pNeighDevNeigh = pNeighDevNeigh->ll.next) {

          /* For loopback interface the MAC will be NULL so skip NULL interface ID */
          if (i5DmIsMacNull(pNeighDevNeigh->LocalInterfaceId)) {
            continue;
          }

          pNeighDevIf = i5DmInterfaceFind(pNeighDev, pNeighDevNeigh->LocalInterfaceId);
#ifdef MULTIAP
          if (pNeighDevIf == NULL) {
            pNeighDevBSS = i5DmFindBSSFromDevice(pNeighDev, pNeighDevNeigh->LocalInterfaceId);
            if (pNeighDevBSS) {
              pNeighDevIf = (i5_dm_interface_type*)I5LL_PARENT(pNeighDevBSS);
            }
          }
#endif /* MULTIAP */
          if (!pCurrDevIf) {
            i5TraceError("i5DmFillNeighborInterfaceId NULL==pCurrDevIf (" I5_MAC_DELIM_FMT ")\n",
              I5_MAC_PRM(pCurrDevNeigh->LocalInterfaceId));
          }
          else
          if (!pNeighDevIf) {
            i5TraceError("i5DmFillNeighborInterfaceId NULL==pNeighDevIf (" I5_MAC_DELIM_FMT ")\n",
              I5_MAC_PRM(pNeighDevNeigh->LocalInterfaceId));
          }
          else
          if ( 0 == memcmp(pCurrDev->DeviceId, pNeighDevNeigh->Ieee1905Id, MAC_ADDR_LEN) ) {
            /* note that if we have multiple connections between two neighbors and two or more
               of the connections use interfces of the same mediatype then we will not be able
               to pick the correct neighbor interface */

            /* Compare the bit 8 to 15 instead of comparing complete media type. Because in WiFi
             * 802.11n interface can connect to 802.11ac interface
             */
            if (I5_MEDIA_TYPE_GET_INTF_TYPE(pCurrDevIf->MediaType) ==
              I5_MEDIA_TYPE_GET_INTF_TYPE(pNeighDevIf->MediaType)) {
              /* we can update the neighbor id of the current devices neighbour entry using the
                 local device id of the neighbour devives neighbor entry
                 for the local device this is technically a device change but the neighbor
                 interface id is not in the topology response so no need to flag the change */
	      eacopy(&pNeighDevNeigh->LocalInterfaceId[0], &pCurrDevNeigh->NeighborInterfaceId[0]);
#ifndef MULTIAP
              i5Json1905NeighborPrint(I5_JSON_ALL_CLIENTS, pCurrDevNeigh, i5Json_Add);
#endif
            }
          }
        }
      }
    }
    pCurrDev = pCurrDev->ll.next;
  }
}

i5_dm_legacy_neighbor_type *i5DmLegacyNeighborNew(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor_interface_id)
{
  i5_dm_legacy_neighbor_type *new = (i5_dm_legacy_neighbor_type *)malloc(sizeof(i5_dm_legacy_neighbor_type));

  i5Trace( I5_MAC_FMT "\n", I5_MAC_PRM(neighbor_interface_id) );

  if (NULL != new) {
    bzero(new, sizeof(i5_dm_legacy_neighbor_type));
    i5LlItemAdd(parent, &parent->legacy_list, new);
    ++parent->LegacyNeighborNumberOfEntries;
    eacopy(local_interface_id, new->LocalInterfaceId);
    eacopy(neighbor_interface_id, new->NeighborInterfaceId);
  }

  return new;
}

i5_dm_legacy_neighbor_type *i5DmLegacyNeighborFind(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor_interface_id)
{
  i5_dm_legacy_neighbor_type *item = (i5_dm_legacy_neighbor_type *)parent->legacy_list.ll.next;

  while ((item != NULL) && (memcmp(item->LocalInterfaceId, local_interface_id, MAC_ADDR_LEN) || memcmp(item->NeighborInterfaceId, neighbor_interface_id, MAC_ADDR_LEN))) {
    item = item->ll.next;
  }
  return item;
}

int i5DmLegacyNeighborFree(i5_dm_device_type *parent, i5_dm_legacy_neighbor_type *legacy_neighbor)
{
#ifndef MULTIAP
  i5Json1905LegacyNeighborPrint(I5_JSON_ALL_CLIENTS, legacy_neighbor, i5Json_Delete);
#endif
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmRemoveNetworkTopologyDevLegacyNeighbor(parent, legacy_neighbor);
#endif
  if (i5LlItemFree(&parent->legacy_list, legacy_neighbor) == 0) {
    --parent->LegacyNeighborNumberOfEntries;
    if ( i5DmDeviceIsSelf(parent->DeviceId) ) {
       parent->hasChanged++;
    }
    return 0;
  }
  return -1;
}

int i5DmLegacyNeighborPending(i5_dm_device_type *device)
{
  i5_dm_legacy_neighbor_type *item;

  if (device == NULL) {
    return -1;
  }

  item = (i5_dm_legacy_neighbor_type *)device->legacy_list.ll.next;

  while (item != NULL) {
    item->state = i5DmStatePending;
    item = item->ll.next;
  }
  return 0;
}

int i5DmLegacyNeighborDone(i5_dm_device_type *device)
{
  i5_dm_legacy_neighbor_type *item;
  i5_dm_legacy_neighbor_type *next;

  if (device == NULL) {
    return -1;
  }

  item = (i5_dm_legacy_neighbor_type *)device->legacy_list.ll.next;
  while (item != NULL) {
    next = item->ll.next;
    if (item->state == i5DmStatePending) {
      i5DmLegacyNeighborFree(device, item);
    }
    item = next;
  }
  return 0;
}

/* Find duplicate mac in a device bridging tuple */
i5_dm_bridging_tuple_info_type *i5DmFindMacFromDevBridgingTuple(i5_dm_device_type *pdmdev, unsigned char *mac)
{
  i5_dm_bridging_tuple_info_type *pdmbrtuple;

  /* For all the interfaces in this devices */
  foreach_i5glist_item(pdmbrtuple, i5_dm_bridging_tuple_info_type, pdmdev->bridging_tuple_list) {

    if (eacmp(pdmbrtuple->br_addr, mac) == 0) {
      return pdmbrtuple;
    }
  }

  return NULL;
}

int i5DmLegacyNeighborUpdate(i5_dm_device_type *device, unsigned char *local_interface_id,
  unsigned char *neighbor_interface_id)
{
  i5_dm_legacy_neighbor_type *neighbor;

  i5TraceInfo(I5_MAC_FMT "\n", I5_MAC_PRM(neighbor_interface_id));
  if (device == NULL) {
    return -1;
  }

  if ((neighbor = i5DmLegacyNeighborFind(device, local_interface_id, neighbor_interface_id)) == NULL) {
    if ((neighbor = i5DmLegacyNeighborNew(device, local_interface_id, neighbor_interface_id)) == NULL) {
      return -1;
    }
    else {
#ifndef MULTIAP
      i5Json1905LegacyNeighborPrint(I5_JSON_ALL_CLIENTS, neighbor, i5Json_Add);
#endif
      device->hasChanged++;
    }
  }

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmUpdateNetworkTopologyDevLegacyNeighbor(device, neighbor);
#endif

  neighbor->state = i5DmStateDone;

  return 0;
}

static int i5DmLegacyNeighborRemove(unsigned char *id)
{
  i5_dm_device_type          *pDmDevice;
  i5_dm_legacy_neighbor_type *pLegNeighbor;

  i5TraceInfo("\n");

  pDmDevice = i5DmGetSelfDevice();
  if ( pDmDevice != NULL ) {
    pLegNeighbor = (i5_dm_legacy_neighbor_type *)pDmDevice->legacy_list.ll.next;
    while ( pLegNeighbor != NULL ) {
       if ( 0 == memcmp(id, pLegNeighbor->NeighborInterfaceId, MAC_ADDR_LEN) ) {
         break;
       }
       pLegNeighbor = pLegNeighbor->ll.next;
    }
    if ( pLegNeighbor != NULL ) {
      i5TraceInfo("Removing legacy neighbor matching 1905 neighbor: " I5_MAC_FMT "\n", I5_MAC_PRM(pLegNeighbor->NeighborInterfaceId));
      i5DmLegacyNeighborFree(pDmDevice, pLegNeighbor);
      pDmDevice->hasChanged++;
    }
  }

  return 0;
}

void i5DmSetLocalInterfaceInfoForNeighbor(i5_dm_device_type *parent, i5_dm_1905_neighbor_type *neighbor, char const *localifName, int localifindex)
{
#if defined(SUPPORT_IEEE1905_FM)
  i5_dm_interface_type *pLocalInterface;
#endif

  if (!i5DmDeviceIsSelf(parent->DeviceId)) {
    return;
  }

  if ((NULL == localifName) || (0 == strlen(localifName))) {
#ifndef MULTIAP
    i5TraceAssert(1==0);
#endif	/* !MULTIAP */
    return;
  }

  i5Trace("Neighbor " I5_MAC_DELIM_FMT " LocalIf: %s (%d)\n",
          I5_MAC_PRM(neighbor->Ieee1905Id), localifName, localifindex);

  snprintf(neighbor->localIfname, sizeof(neighbor->localIfname), localifName);
  neighbor->localIfname[sizeof(neighbor->localIfname)-1] = '\0';
  neighbor->localIfindex = localifindex;

#if defined(SUPPORT_IEEE1905_FM)
  pLocalInterface = i5DmInterfaceFind(parent, neighbor->LocalInterfaceId);
  if (I5_IS_IFR_WIRELESS(pLocalInterface->flags) || i5DmIsInterfacePlc(pLocalInterface->MediaType, pLocalInterface->netTechOui)) {
    i5FlowManagerAddConnectionIndex(neighbor->Ieee1905Id, neighbor->localIfindex);
  }
#endif /* defined(SUPPORT_IEEE1905_FM) */
}

i5_dm_1905_neighbor_type *i5Dm1905NeighborNew(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor1905_al_mac_address)
{
  i5_dm_1905_neighbor_type *newNeighbor = (i5_dm_1905_neighbor_type *)malloc(sizeof(i5_dm_1905_neighbor_type));

  i5Trace(I5_MAC_FMT "\n", I5_MAC_PRM(neighbor1905_al_mac_address));
  if (NULL != newNeighbor) {
    bzero(newNeighbor, sizeof(i5_dm_1905_neighbor_type));
    i5LlItemAdd(parent, &parent->neighbor1905_list, newNeighbor);
    ++parent->Ieee1905NeighborNumberOfEntries;
    eacopy(local_interface_id, newNeighbor->LocalInterfaceId);
    eacopy(neighbor1905_al_mac_address, newNeighbor->Ieee1905Id);
#if defined(SUPPORT_IEEE1905_FM)
    i5FlowManagerProcessNewNeighbor (newNeighbor);
#endif /* defined(SUPPORT_IEEE1905_FM) */
    i5Dm1905NeighborUpdateIntermediateBridgeFlag(parent, newNeighbor, 0);
#ifdef MULTIAP
    if (i5_config.cbs.neighbor_init) {
      i5_config.cbs.neighbor_init(newNeighbor);
    }
#endif /* MULTIAP */
  }
  return newNeighbor;
}

/* returns (0 and up) the number of interfaces found
 * returns -1 if the local mac isn't in the device list
 * (It will never return more actual interfaces than "maxInterfaces",
 *    but the return *value* of the function will be higher if more interfaces are available)
 */
int i5DmGetInterfacesWithNeighbor(unsigned char const *neighbor_al_mac,
                                  unsigned char * local_interface_mac_addrs, unsigned char * neighbor_interface_mac_addrs, int maxInterfaces)
{
  i5_dm_device_type * currentDevice = i5DmGetSelfDevice();
  int totalInterfacesFound = 0;

  i5_dm_1905_neighbor_type * currentNeighbor = &currentDevice->neighbor1905_list;
  while (currentNeighbor != NULL) {
    if (memcmp (currentNeighbor->Ieee1905Id, neighbor_al_mac, MAC_ADDR_LEN) == 0) {
      if (totalInterfacesFound < maxInterfaces && !i5DmIsMacNull(currentNeighbor->LocalInterfaceId)) {
	eacopy(currentNeighbor->LocalInterfaceId, local_interface_mac_addrs);
        local_interface_mac_addrs += MAC_ADDR_LEN;
	eacopy(currentNeighbor->NeighborInterfaceId, neighbor_interface_mac_addrs);
        neighbor_interface_mac_addrs += MAC_ADDR_LEN;
      }
      totalInterfacesFound ++;
    }
    // check next neighbor
    currentNeighbor = (i5_dm_1905_neighbor_type *)currentNeighbor->ll.next;
  }

   return totalInterfacesFound;
}

/* This func find the number of links with self device MAC from neighbor's neighbor list.
 * Return 1 or More the number of interface link with self device
 * returns 0 if the local mac isn't in their neighbor neighbor's list
 */
int i5DmGetInterfacesWithSelfFromNeighborsNeighborList(unsigned char *neighbor_al_mac,
  unsigned char *self_al_mac, unsigned char *local_interface_mac_addrs,
  unsigned char *neighbor_interface_mac_addrs, int maxInterfaces)
{
  int totalInterfacesFound = 0;
  i5_dm_device_type *parent;
  i5_dm_1905_neighbor_type *item, *next = NULL;

  parent = i5DmDeviceFind(neighbor_al_mac);
  if (!parent) {
    return 0;
  }

  foreach_safe_i5glist_item(item, i5_dm_1905_neighbor_type, parent->neighbor1905_list, next) {
    next = i5ll_next_p(item);
    if (eacmp(item->Ieee1905Id, self_al_mac) == 0) {
      if (totalInterfacesFound < maxInterfaces &&
	!i5DmIsMacNull(item->LocalInterfaceId)) {
        eacopy(item->LocalInterfaceId, neighbor_interface_mac_addrs);
        neighbor_interface_mac_addrs += MAC_ADDR_LEN;
	eacopy(item->NeighborInterfaceId, local_interface_mac_addrs);
        local_interface_mac_addrs += MAC_ADDR_LEN;
      }
      totalInterfacesFound ++;
    }
  }

  return totalInterfacesFound;
}

void i5DmProcessLocalInterfaceChange (i5_dm_device_type *parent, unsigned char * localInterfaceId)
{
   i5_dm_interface_type *dmInterface = NULL;
   unsigned char macAddressList[I5_DM_MAX_LINK_METRICS_LIST_SIZE][MAC_ADDR_LEN];
   unsigned char numMacsInList = 0;

   i5Trace("called for interfaceId " I5_MAC_FMT "\n", I5_MAC_PRM(localInterfaceId) );

   /* Go through all of our neighbors */
   i5_dm_1905_neighbor_type * currNeighbor = (i5_dm_1905_neighbor_type *)&parent->neighbor1905_list.ll.next;

   while (currNeighbor != NULL) {
      if (memcmp(currNeighbor->LocalInterfaceId, localInterfaceId, MAC_ADDR_LEN) == 0){
         /* add to MAC address list */
         if (numMacsInList >= I5_DM_MAX_LINK_METRICS_LIST_SIZE) {
            i5Trace("Too many neighbors for MAC Address List (more than %d)\n", I5_DM_MAX_LINK_METRICS_LIST_SIZE);
         } else {
	    eacopy(currNeighbor->NeighborInterfaceId, macAddressList[numMacsInList]);
            numMacsInList ++;
         }
      }
      currNeighbor = currNeighbor->ll.next;
   }

   i5Trace("MAC Address List ready: %d addresses in list\n", numMacsInList);
   dmInterface = i5DmInterfaceFind(parent, localInterfaceId);
   if ((dmInterface != NULL) && (dmInterface->i5MacAddrDeliver != NULL)) {
      dmInterface->i5MacAddrDeliver( &macAddressList[0][0], numMacsInList);
   }
   else {
      i5Trace("Nowhere to deliver list\n");
   }
}

void i5DmRetryPlcRegistry(void)
{
  unsigned char *localId = i5DmInterfaceGetLocalPlcInterface()->InterfaceId;
  i5_dm_device_type *selfDevice = i5DmGetSelfDevice();
  if (NULL == selfDevice) {
    return;
  }
  i5Trace("adding all PLC registries\n");
  i5DmProcessLocalInterfaceChange(selfDevice, localId);
}

/* Find Neighbor other than Remote Interface for Same Neighbor AL MAC */
i5_dm_1905_neighbor_type *i5Dm1905FindNeighborOtherThanRemoteInterface(i5_dm_device_type const *parent,
  unsigned char *neighbor1905_al_mac_address, unsigned char const *remote_interface_id)
{
  i5_dm_1905_neighbor_type *item = (i5_dm_1905_neighbor_type *)parent->neighbor1905_list.ll.next;

  while (item != NULL) {

    if ((memcmp(item->NeighborInterfaceId, remote_interface_id, MAC_ADDR_LEN) != 0) &&
      (memcmp(item->Ieee1905Id, neighbor1905_al_mac_address, MAC_ADDR_LEN) == 0)) {

      return item;
    }

    item = item->ll.next;
  }

  return NULL;
}

i5_dm_1905_neighbor_type *i5Dm1905FindNeighborByRemoteInterface(i5_dm_device_type const *parent, unsigned char const *remote_interface_id)
{
  i5_dm_1905_neighbor_type *item = (i5_dm_1905_neighbor_type *)parent->neighbor1905_list.ll.next;

  while ((item != NULL) && memcmp(item->NeighborInterfaceId, remote_interface_id, MAC_ADDR_LEN)) {
    item = item->ll.next;
  }
  return item;
}

i5_dm_1905_neighbor_type *i5Dm1905NeighborFind(i5_dm_device_type *parent, unsigned char *local_interface_id, unsigned char *neighbor1905_al_mac_address)
{
  i5_dm_1905_neighbor_type *item = (i5_dm_1905_neighbor_type *)parent->neighbor1905_list.ll.next;

  while ((item != NULL) && (memcmp(item->LocalInterfaceId, local_interface_id, MAC_ADDR_LEN) || memcmp(item->Ieee1905Id, neighbor1905_al_mac_address, MAC_ADDR_LEN))) {
    item = item->ll.next;
  }
  return item;
}

/* Is 'neighbor1905_al_mac_address" a neighbor. If parent is NULL then get local device or else use
 * parent device pointer. Return first neighbor entry if found
 */
i5_dm_1905_neighbor_type *i5DmIs1905ALMacANeighbor(i5_dm_device_type *parent,
  unsigned char *neighbor1905_al_mac_address)
{
  i5_dm_1905_neighbor_type *neigh = NULL;

  if (parent == NULL) {
    if ((parent = i5DmGetSelfDevice()) == NULL) {
      return NULL;
    }
  }

  /* Loop neighbor list */
  for (neigh = parent->neighbor1905_list.ll.next; neigh; neigh = neigh->ll.next) {
    /* If the nighbor is in parent's neighbor return */
    if (eacmp(neigh->Ieee1905Id, neighbor1905_al_mac_address) == 0) {
      return neigh;
    }
  }

  return NULL;
}

int i5Dm1905NeighborFree(i5_dm_device_type *parent, i5_dm_1905_neighbor_type *neighbor_1905)
{
  unsigned char local_interface_id[MAC_ADDR_LEN];
  i5_dm_device_type *selfDevice;
  i5_dm_1905_neighbor_type *item, *next = NULL;

  if ( i5DmDeviceIsSelf(parent->DeviceId) ) {
    if ( neighbor_1905->bridgeDiscoveryTimer ) {
      i5TimerFree(neighbor_1905->bridgeDiscoveryTimer);
    }
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
    i5CmsMdmLocalNeighborRemove(neighbor_1905);
#endif
  }

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmRemoveNetworkTopologyDevNeighbor(parent, neighbor_1905);
#endif

  i5Trace("From Device " I5_MAC_FMT " Neighbor Devcie " I5_MAC_FMT " Local IFR " I5_MAC_FMT
    " Neighbor IFR " I5_MAC_FMT "\n", I5_MAC_PRM(parent->DeviceId),
    I5_MAC_PRM(neighbor_1905->Ieee1905Id), I5_MAC_PRM(neighbor_1905->LocalInterfaceId),
    I5_MAC_PRM(neighbor_1905->NeighborInterfaceId));
#ifndef MULTIAP
  i5Json1905NeighborPrint(I5_JSON_ALL_CLIENTS, neighbor_1905, i5Json_Delete);
#endif
#if defined(SUPPORT_IEEE1905_FM)
  i5FlowManagerProcessNeighborRemoved(neighbor_1905);
#else /* defined(SUPPORT_IEEE1905_FM) */
  i5InterfaceProcessNeighborRemoved(neighbor_1905);
#endif /* defined(SUPPORT_IEEE1905_FM) */

#ifdef MULTIAP
  if (i5_config.cbs.neighbor_deinit) {
    i5_config.cbs.neighbor_deinit(neighbor_1905);
  }
#endif /* MULTIAP */

  /* If self device receives notification from a device, to remove a neighbor entry
   * from its data model AND if the neighbor entry's AL MAC happens to be the self device itself
   * AND if both device's neighbor entry are through the same interfaces THEN self device can also
   * remove neighbor from its neighbor entry
   */
  if (parent != i5DmGetSelfDevice() && i5DmDeviceIsSelf(neighbor_1905->Ieee1905Id)) {
    selfDevice = i5DmGetSelfDevice();
    foreach_safe_i5glist_item(item, i5_dm_1905_neighbor_type, selfDevice->neighbor1905_list, next) {
      next = i5ll_next_p(item);
      /* Ieee1905Id should be the neighbor device's AL MAC and NeighborInterfaceId in our device
       * shoul be the LocalInterfaceId in the neighbor's device.
       */
      if ((eacmp(item->Ieee1905Id, parent->DeviceId) == 0) &&
        (eacmp(item->NeighborInterfaceId, neighbor_1905->LocalInterfaceId) == 0) &&
        (eacmp(item->LocalInterfaceId, neighbor_1905->NeighborInterfaceId) == 0)) {
        i5TraceInfo("Removing Neighbor Enrty from Self Device "I5_MAC_FMT " Neighbor device "
          I5_MAC_FMT " Local Interface " I5_MAC_FMT " Neighbor Interface " I5_MAC_FMT "\n",
          I5_MAC_PRM(selfDevice->DeviceId), I5_MAC_PRM(item->Ieee1905Id),
          I5_MAC_PRM(item->LocalInterfaceId), I5_MAC_PRM(item->NeighborInterfaceId));
        i5Dm1905NeighborFree(selfDevice, item);
      }
    }
  }

  eacopy(neighbor_1905->LocalInterfaceId, local_interface_id);
  if (i5LlItemFree(&parent->neighbor1905_list, neighbor_1905) == 0) {
    --parent->Ieee1905NeighborNumberOfEntries;
    if (i5DmDeviceIsSelf(parent->DeviceId)) {
      /* update the MAC address list based on media type*/
      i5DmProcessLocalInterfaceChange (parent, local_interface_id);
      parent->hasChanged++;
    }
    return 0;
  }
  return -1;
}

void i5Dm1905NeighborFreeAllLinksRemoteDevice(unsigned char *remoteDeviceAlMac)
{
  i5Trace(I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(remoteDeviceAlMac));
  i5_dm_device_type *localDevice = i5DmGetSelfDevice();
  i5_dm_1905_neighbor_type *neigh = localDevice->neighbor1905_list.ll.next;
  while (neigh) {
    i5_dm_1905_neighbor_type *nextNeigh = neigh->ll.next;
    if (memcmp(neigh->Ieee1905Id, remoteDeviceAlMac, MAC_ADDR_LEN) == 0) {
      i5Dm1905NeighborFree(localDevice, neigh);
    }
    neigh = nextNeigh;
  }

}

int i5Dm1905NeighborPending(i5_dm_device_type *device)
{
  i5_dm_1905_neighbor_type *item;

  i5Trace("\n");
  if (device == NULL) {
    return -1;
  }

  item = (i5_dm_1905_neighbor_type *)device->neighbor1905_list.ll.next;

  while (item != NULL) {
    item->state = i5DmStatePending;
    item = item->ll.next;
  }
  return 0;
}

int i5Dm1905NeighborDone(i5_dm_device_type *device)
{
  i5_dm_1905_neighbor_type *item;
  i5_dm_1905_neighbor_type *next;

  i5Trace("\n");
  if (device == NULL) {
    return -1;
  }

  item = (i5_dm_1905_neighbor_type *)device->neighbor1905_list.ll.next;
  while (item != NULL) {
    next = item->ll.next;
    if (item->state == i5DmStatePending) {
      i5Dm1905NeighborFree(device, item);
    }
    item = next;
  }
  return 0;
}

#ifndef MULTIAP
void i5DmUpdateNeighborLinkMetrics(void *arg)
{
  i5_dm_device_type *pDevice;

  i5TraceInfo("\n");

  i5TimerFree(i5_dm_network_topology.pLinkMetricTimer);

  pDevice = i5DmGetSelfDevice();
  if ( NULL != pDevice ) {
    i5_dm_interface_type *pInterface = pDevice->interface_list.ll.next;
    while ( pInterface != NULL ) {
      /* update the metrics for each Ethernet interface and then update
         the corresponding neighbor entries */
      if ( i5DmIsInterfaceEthernet(pInterface->MediaType) ) {
        i5_socket_type *pif = i5SocketFindDevSocketByAddr(pInterface->InterfaceId, NULL);
        while ( pif != NULL ) {
          i5TraceModuleInfo(i5TraceEthStat, "Update stats for %s (%d)\n", i5SocketGetIfName(pif), i5SocketGetIfIndex(pif));
          if ( pif->u.sll.pInterfaceCtx != NULL ) {
            int rt = 0;
            long capacity;
            long dataRate;
            rt = i5EthStatGetDataRateAndCapacity(pif->u.sll.pInterfaceCtx, &dataRate, &capacity);
            if (rt >= 0) {
              i5_dm_1905_neighbor_type *pNeighbor = pDevice->neighbor1905_list.ll.next;
              const long MBit = 1000000L;
              i5TraceModuleInfo(i5TraceEthStat, "capacity=%ld, dataRate=%ld\n", capacity, dataRate);
              while (pNeighbor != NULL) {
                if ( pNeighbor->localIfindex == i5SocketGetIfIndex(pif)) {
                  i5Dm1905NeighborBandwidthUpdate(pNeighbor, (capacity*8)/MBit, ((capacity - dataRate)*8)/MBit, 0, pDevice->DeviceId);
                }
                pNeighbor = pNeighbor->ll.next;
              }
            }
          }
          pif = i5SocketFindDevSocketByAddr(pInterface->InterfaceId, pif);
        }
      }

#if defined(WIRELESS)
      /* collect WL neigbour devices and query WL for metrics*/
      if ( I5_IS_IFR_WIRELESS(pInterface->flags) ) {
         unsigned char macAddressList[I5_DM_MAX_LINK_METRICS_LIST_SIZE][MAC_ADDR_LEN];
         int count = 0;

         i5_dm_1905_neighbor_type *pNeighbor = pDevice->neighbor1905_list.ll.next;
         while (pNeighbor != NULL) {
           if ( 0 == memcmp(pNeighbor->LocalInterfaceId, pInterface->InterfaceId, MAC_ADDR_LEN) ) {
	     eacopy(pNeighbor->NeighborInterfaceId, &macAddressList[count][0]);
             count++;
           }
           pNeighbor = pNeighbor->ll.next;
         }
         if ( count > 0 ) {
           i5wlmMetricUpdateLinkMetrics(pInterface->wlParentName, count, &macAddressList[0][0]);
         }
      }
#endif
      pInterface = pInterface->ll.next;
    }
  }

  i5_dm_network_topology.pLinkMetricTimer = i5TimerNew(I5_DM_LINK_METRICS_GET_INTERVAL_MSEC,
    i5DmUpdateNeighborLinkMetrics, NULL);
}
#endif /* MULTIAP */

i5_dm_1905_neighbor_type *i5Dm1905NeighborUpdate(i5_dm_device_type *device,
  unsigned char *device_id, unsigned char *local_interface_id,
  unsigned char *neighbor1905_al_mac_address, unsigned char *neighbor1905_interface_id,
  unsigned char *intermediate_legacy_bridge, char *localifName, int localifindex,
  unsigned char createNeighbor)
{
  i5_dm_device_type *neighbor_dev;
  i5_dm_1905_neighbor_type *neighbor = NULL;

  if (neighbor1905_interface_id) {
    i5Trace("Dev_id " I5_MAC_FMT " Loc IF " I5_MAC_FMT
            " Nei_id " I5_MAC_FMT " Nei IF " I5_MAC_FMT "\n",
      I5_MAC_PRM(device_id), I5_MAC_PRM(local_interface_id),
      I5_MAC_PRM(neighbor1905_al_mac_address), I5_MAC_PRM(neighbor1905_interface_id)
      );
  } else {
    i5Trace("Dev_id " I5_MAC_FMT " Loc IF " I5_MAC_FMT
            " Nei_id " I5_MAC_FMT " Nei IF  { NULL } \n",
      I5_MAC_PRM(device_id), I5_MAC_PRM(local_interface_id),
      I5_MAC_PRM(neighbor1905_al_mac_address)
      );
  }

  if (device == NULL) {
    return neighbor;
  }

  /* Update the controller agent flag for the device wich is running on the same device.
   * Do it only for controller.
   */
  if (I5_IS_MULTIAP_CONTROLLER(i5_dm_network_topology.selfDevice->flags) &&
    device == i5_dm_network_topology.selfDevice) {

    /* If the neighbor device present and if the local devices interface MAC is NULL(loopback), then
     * its an other 1905 stack running on the same device
     */
    if (i5DmIsMacNull(local_interface_id)) {
      if ((neighbor_dev = i5DmDeviceFind(neighbor1905_al_mac_address)) != NULL) {
        neighbor_dev->flags |= I5_CONFIG_FLAG_CTRLAGENT;
      }
    }
  }

  neighbor = i5Dm1905NeighborFind(device, local_interface_id, neighbor1905_al_mac_address);
  if ( neighbor == NULL ) {
    if (0 == createNeighbor) {
      return neighbor;
    }

    i5Trace("Creating New Neighbor\n");
    if ((neighbor = i5Dm1905NeighborNew(device, local_interface_id, neighbor1905_al_mac_address)) == NULL) {
      return neighbor;
    }
    else {
      i5Trace("Device has new neighbor\n");
      device->hasChanged++;
    }
  }

  if ( neighbor1905_interface_id && memcmp(neighbor1905_interface_id, neighbor->NeighborInterfaceId, MAC_ADDR_LEN)) {
    eacopy(neighbor1905_interface_id, neighbor->NeighborInterfaceId);
    i5DmLegacyNeighborRemove(neighbor1905_interface_id);
    /* for the local device this is technically a device change but the neighbor
       interface id is not in the topology response so no need to flag the change */
    if (i5DmDeviceIsSelf(device_id)) {
      i5DmSetLocalInterfaceInfoForNeighbor (neighbor->ll.parent, neighbor, localifName, localifindex);
      /* update the MAC address list based on media type*/
      i5DmProcessLocalInterfaceChange (device, local_interface_id);
    }
#ifndef MULTIAP
    if (!i5DmIsMacNull(neighbor->NeighborInterfaceId)) {
      i5Json1905NeighborPrint(I5_JSON_ALL_CLIENTS, neighbor, i5Json_Add);
    }
#endif
  }

  if (intermediate_legacy_bridge) {
   i5Dm1905NeighborUpdateIntermediateBridgeFlag(device, neighbor, *intermediate_legacy_bridge);
  }

  i5DmFillNeighborInterfaceId();
  neighbor->state = i5DmStateDone;

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  if (i5DmDeviceIsSelf(device_id)) {
    i5CmsMdmLocalNeighborUpdate(neighbor);
  }
  i5CmsMdmUpdateNetworkTopologyDevNeighbor(device, neighbor);
#endif

  return neighbor;
}

/* For a given remote interface MAC, this function searches through the neighbors of the local device
   and returns the neighbor structure that corresponds to the given remote MAC */
i5_dm_1905_neighbor_type *i5Dm1905GetLocalNeighbor (unsigned char const *neighbor1905_interface_id)
{
   i5_dm_device_type const *selfDevice = i5DmGetSelfDevice();
   if (NULL == selfDevice) {
     return NULL;
   }
   i5_dm_1905_neighbor_type *neighbor = i5Dm1905FindNeighborByRemoteInterface(selfDevice, neighbor1905_interface_id);
   if (NULL == neighbor) {
     return NULL;
   }

   i5TraceInfo("%02x:%02x:%02x:%02x:%02x:%02x\n",
      neighbor1905_interface_id[0], neighbor1905_interface_id[1], neighbor1905_interface_id[2],
      neighbor1905_interface_id[3], neighbor1905_interface_id[4], neighbor1905_interface_id[5]);

   return neighbor;
}

int i5Dm1905NeighborBandwidthUpdate ( i5_dm_1905_neighbor_type *neighbor,
                                      unsigned short MacThroughputCapacity,
                                      unsigned short availableThroughputCapacity,
                                      unsigned int rxBytesCumulative,
                                      unsigned char* sourceAlMac)
{
    /* Note: capacities are in Mbit/s here */

   if (!neighbor) {
      return -1;
   }
   neighbor->MacThroughputCapacity = MacThroughputCapacity;
   neighbor->availableThroughputCapacity = availableThroughputCapacity;
   neighbor->prevRxBytes = neighbor->latestRxBytes;
   neighbor->latestRxBytes = rxBytesCumulative;

   if (neighbor->ignoreLinkMetricsCountdown) {
      neighbor->ignoreLinkMetricsCountdown --;
      i5Trace("Countdown now %d\n",neighbor->ignoreLinkMetricsCountdown);
      if (!neighbor->ignoreLinkMetricsCountdown) {
         i5_dm_network_topology.updateStpNeeded = 1;
      }
   }

#ifndef MULTIAP
   if (i5DmDeviceIsSelf(sourceAlMac)) {
     /* Data from our local drivers is given preference */
     i5Json1905NeighborUpdatePrint(I5_JSON_ALL_CLIENTS, neighbor, NULL);
   }
   else if (i5DmDeviceIsSelf(neighbor->Ieee1905Id)) {
     /* Don't listen to another device telling us about ourselves */
   }
   else {
     /* This is a link between two devices which aren't us, so take an average of both ends */
     i5_dm_device_type *symmDevice = i5Dm1905NeighborDeviceFind(neighbor);
     i5_dm_1905_neighbor_type *symmNeighbor = NULL;
     int success = 0;

     if (symmDevice != NULL) {
       symmNeighbor = i5Dm1905NeighborFind(symmDevice, neighbor->NeighborInterfaceId, sourceAlMac);
       if (symmNeighbor != NULL) {
         i5Json1905NeighborUpdatePrint(I5_JSON_ALL_CLIENTS, neighbor, symmNeighbor);
         success = 1;
       }
     }

     if (0 == success) {
       /* couldn't do the average, so take what was given */
       i5Json1905NeighborUpdatePrint(I5_JSON_ALL_CLIENTS, neighbor, NULL);
     }
   }
#endif

#if defined(SUPPORT_IEEE1905_FM) && defined(SUPPORT_FBCTL)
   i5FlowManagerCheckNeighborForOverload(neighbor);
#endif /* defined(SUPPORT_IEEE1905_FM) */

   return 0;
}

#ifdef MULTIAP
/* Update the transmitter and reciever link metric. updateFlag is 0 for TX, 1 for Rx and 2 for Both */
int i5Dm1905NeighborLinkMetricUpdate(i5_dm_1905_neighbor_type *neighbor,
  ieee1905_backhaul_link_metric *metric, unsigned int rxBytesCumulative, unsigned char updateFlag)
{
  i5_dm_device_type *pDeviceSource, *pDeviceNeighbor;

  /* Note: capacities are in Mbit/s here */

  if (!neighbor) {
    return -1;
  }
  pDeviceSource = neighbor->ll.parent;

  if ((pDeviceNeighbor = i5Dm1905NeighborDeviceFind(neighbor)) == NULL) {
    return -1;
  }

  clock_gettime(CLOCK_REALTIME, &neighbor->metric.queried);
  i5TraceModuleInfo(i5TraceEthStat, "capacity=%d linkAvailability=%d latestRxBytes=%d "
    "rxBytesCumulative=%d txPacketErrors=%d transmittedPackets=%d metric->phyRate=%d "
    "receivedPackets=%d rxPacketErrors=%d rssi=%d\n",
    metric->macThroughPutCapacity, metric->linkAvailability, metric->latestRxBytes,
    rxBytesCumulative, metric->txPacketErrors, metric->transmittedPackets,
    metric->phyRate, metric->receivedPackets, metric->rxPacketErrors, metric->rssi);

  /* Update Tx */
  if (updateFlag & I5_DM_LINK_METRIC_UPDATE_TX) {
    /* if capacity droped too much, don't update it */
    if (neighbor->metric.macThroughPutCapacity &&
      ((neighbor->metric.macThroughPutCapacity / 4) > metric->macThroughPutCapacity)) {
       i5TraceDirPrint("Sudden drop in throughput capacity (cur:%d, new:%d) received for NbIf "
       I5_MAC_DELIM_FMT"\n", neighbor->metric.macThroughPutCapacity, metric->macThroughPutCapacity,
        I5_MAC_PRM(neighbor->NeighborInterfaceId));
    }
    neighbor->metric.macThroughPutCapacity = metric->macThroughPutCapacity;
    neighbor->metric.linkAvailability = metric->linkAvailability;

    /* Store link rate between the sending device and the parent device. Dont store the rate if
     * the sending agent is running in the same device
     */
    if (!I5_IS_CTRLAGENT(pDeviceSource->flags) && pDeviceSource->parentDevice == pDeviceNeighbor) {
      pDeviceSource->macThroughPutCapacity = metric->macThroughPutCapacity;
    }

    if (updateFlag & I5_DM_LINK_METRIC_UPDATE_RAW) { /* Dont take the delta values */
      neighbor->metric.txPacketErrors = metric->txPacketErrors;
      neighbor->metric.transmittedPackets = metric->transmittedPackets;
    } else {
      neighbor->metric.txPacketErrors = metric->txPacketErrors - neighbor->old_metric.txPacketErrors;
      neighbor->metric.transmittedPackets =
        (metric->transmittedPackets - neighbor->old_metric.transmittedPackets);
      neighbor->old_metric.txPacketErrors = metric->txPacketErrors;
      neighbor->old_metric.transmittedPackets = metric->transmittedPackets;
    }
    neighbor->metric.phyRate = metric->phyRate;
  }

  /* Update Rx */
  if (updateFlag & I5_DM_LINK_METRIC_UPDATE_RX) {
    if (updateFlag & I5_DM_LINK_METRIC_UPDATE_RAW) { /* Dont take the delta values */
      neighbor->metric.receivedPackets = metric->receivedPackets;
      neighbor->metric.rxPacketErrors = metric->rxPacketErrors;
    } else {
      neighbor->metric.receivedPackets = metric->receivedPackets - neighbor->old_metric.receivedPackets;
      neighbor->metric.rxPacketErrors = metric->rxPacketErrors - neighbor->old_metric.rxPacketErrors;
      neighbor->old_metric.receivedPackets = metric->receivedPackets;
      neighbor->old_metric.rxPacketErrors = metric->rxPacketErrors;
    }
    neighbor->metric.rssi = metric->rssi;
  }

  if (updateFlag & I5_DM_LINK_METRIC_UPDATE_LOCAL) {
    neighbor->metric.prevRxBytes = metric->latestRxBytes;
    neighbor->metric.latestRxBytes = rxBytesCumulative;
  }

  if (neighbor->ignoreLinkMetricsCountdown) {
    neighbor->ignoreLinkMetricsCountdown --;
    i5Trace("Countdown now %d\n",neighbor->ignoreLinkMetricsCountdown);
    if (!neighbor->ignoreLinkMetricsCountdown) {
      i5_dm_network_topology.updateStpNeeded = 1;
    }
  }

  return 0;
}
#endif /* MULTIAP */

/* Given a neighbor device, return the interface structure of the interface that connects to it */
i5_dm_interface_type *i5Dm1905GetLocalInterface(i5_dm_1905_neighbor_type const *neighbor)
{
   i5_dm_device_type* devSelf = i5DmGetSelfDevice();
   if (NULL == devSelf) {
      return NULL;
   }
   return i5DmInterfaceFind(devSelf, neighbor->LocalInterfaceId);
}

i5_dm_bridging_tuple_info_type *i5DmBridgingTupleNew(i5_dm_device_type *parent, char *ifname,
  unsigned char tuple_num_macaddrs, unsigned char *forwarding_interface_list, unsigned char *br_addr)
{
  i5_dm_bridging_tuple_info_type *new = (i5_dm_bridging_tuple_info_type *)malloc(sizeof(i5_dm_bridging_tuple_info_type));

  i5Trace("\n");
  if (NULL != new) {
    bzero(new, sizeof(i5_dm_bridging_tuple_info_type));
    i5LlItemAdd(parent, &parent->bridging_tuple_list, new);
    ++parent->BridgingTuplesNumberOfEntries;
    if ( ifname ) {
      memcpy(new->ifname, ifname, I5_MAX_IFNAME);
    }
    new->forwardingInterfaceListNumEntries = tuple_num_macaddrs;
    memcpy(new->ForwardingInterfaceList, forwarding_interface_list, tuple_num_macaddrs*MAC_ADDR_LEN);
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
    i5CmsMdmUpdateBridgingTuple(parent, new);
#endif
    if (br_addr) {
      eacopy(br_addr, new->br_addr);
    }
    return new;
  }
  return NULL;
}

int i5DmBridgingTupleFree(i5_dm_device_type *parent, i5_dm_bridging_tuple_info_type *bridging_tuple)
{
  if ( NULL == bridging_tuple) {
    return -1;
  }

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmDeleteBridgingTuple(parent, bridging_tuple);
#endif

  if (i5LlItemFree(&parent->bridging_tuple_list, bridging_tuple) == 0) {
    --parent->BridgingTuplesNumberOfEntries;
    return 0;
  }
  return -1;
}

int i5DmBridgingTupleUpdate(i5_dm_device_type *device, int version, char *ifname,
  unsigned char tuple_num_macaddrs, unsigned char *bridging_tuple_list, unsigned char *br_addr)
{
  i5_dm_bridging_tuple_info_type *pdmbrtuple;
  int is_self_device = 0;

  i5Trace("ifname %s, numentries %d\n", ifname ? ifname : "NULL", tuple_num_macaddrs );
  if (device == NULL) {
    return -1;
  }

  is_self_device = i5DmDeviceIsSelf(device->DeviceId);

  if ( 0 == tuple_num_macaddrs ) {
    pdmbrtuple = (i5_dm_bridging_tuple_info_type *)device->bridging_tuple_list.ll.next;
    while(pdmbrtuple != NULL) {
      i5_dm_bridging_tuple_info_type *nexttuple = pdmbrtuple->ll.next;
      /* NULL ifname means delete all, otherwise delete matching entry */
      if ( (NULL == ifname) || (0 == strcmp(ifname, pdmbrtuple->ifname)) ) {
        if ( is_self_device ) {
          device->hasChanged++;
        }
        i5DmBridgingTupleFree(device, pdmbrtuple);
      }
      pdmbrtuple = nexttuple;
    }
  }
  else {
    if ( tuple_num_macaddrs > I5_DM_BRIDGE_TUPLE_MAX_INTERFACES ) {
      return -1;
    }

    /* find a matching tuple */
    if ( NULL == ifname ) {
      i5_dm_bridging_tuple_info_type *savedTuple = NULL;
      /* NULL ifname means this is not the local device.
         A matching device is one that is in the pending state.
         To maintain the order, we want the entry that is closest to the
         last entry of the list since this was the first one added */
      pdmbrtuple = (i5_dm_bridging_tuple_info_type *)device->bridging_tuple_list.ll.next;
      while (pdmbrtuple != NULL) {
        if ( pdmbrtuple->state == i5DmStatePending ) {
          savedTuple = pdmbrtuple;
        }
        pdmbrtuple = pdmbrtuple->ll.next;
      }
      pdmbrtuple = savedTuple;
    }
    else {
      pdmbrtuple = (i5_dm_bridging_tuple_info_type *)device->bridging_tuple_list.ll.next;
      while (pdmbrtuple != NULL) {
        if (0 == strcmp(ifname, pdmbrtuple->ifname)) {
          break;
        }
        pdmbrtuple = pdmbrtuple->ll.next;
      }
    }

    /* found an entry to update */
    if (pdmbrtuple) {
      int i, j;
      int found;
      int changed = 0;

      for (i = 0; i < tuple_num_macaddrs; i++ ) {
        found = 0;
        for ( j = 0; j < pdmbrtuple->forwardingInterfaceListNumEntries; j++) {
          if (0 == memcmp(&bridging_tuple_list[i*MAC_ADDR_LEN], &pdmbrtuple->ForwardingInterfaceList[j*MAC_ADDR_LEN], MAC_ADDR_LEN)) {
            found = 1;
            break;
          }
        }
        if ( found == 0 ) {
          /* interface added */
          changed = 1;
        }
      }

      for (i = 0; i < pdmbrtuple->forwardingInterfaceListNumEntries; i++ ) {
        found = 0;
        for ( j = 0; j < tuple_num_macaddrs; j++) {
          if (0 == memcmp(&pdmbrtuple->ForwardingInterfaceList[i*MAC_ADDR_LEN], &bridging_tuple_list[j*MAC_ADDR_LEN], MAC_ADDR_LEN)) {
            found = 1;
            break;
          }
        }
        if ( found == 0 ) {
          /* interface removed */
          changed = 1;
        }
      }

      pdmbrtuple->state = i5DmStateDone;
      if ( changed ) {
        /* update entry */
        for (i = 0; i < tuple_num_macaddrs; i++ ) {
	  eacopy(&bridging_tuple_list[i*MAC_ADDR_LEN], &pdmbrtuple->ForwardingInterfaceList[i*MAC_ADDR_LEN]);
        }
        pdmbrtuple->forwardingInterfaceListNumEntries = tuple_num_macaddrs;
        if ( is_self_device ) {
          device->hasChanged++;
        }
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
        i5CmsMdmUpdateBridgingTuple(device, pdmbrtuple);
#endif
      }
    }
    else {
      i5DmBridgingTupleNew(device, ifname, tuple_num_macaddrs, bridging_tuple_list, br_addr);
      if ( is_self_device ) {
        device->hasChanged++;
      }
    }
  }
  return 0;
}

int i5DmBridgingTuplePending(i5_dm_device_type *pdevice)
{
  i5_dm_bridging_tuple_info_type *item;

  if (pdevice == NULL) {
    return -1;
  }

  item = (i5_dm_bridging_tuple_info_type *)pdevice->bridging_tuple_list.ll.next;
  while (item != NULL) {
    item->state = i5DmStatePending;
    item = item->ll.next;
  }
  return 0;
}

int i5DmBridgingTupleDone(i5_dm_device_type *pdevice)
{
  i5_dm_bridging_tuple_info_type *item;
  i5_dm_bridging_tuple_info_type *next;

  if (pdevice == NULL) {
    return -1;
  }

  item = (i5_dm_bridging_tuple_info_type *)pdevice->bridging_tuple_list.ll.next;
  while (item != NULL) {
    next = item->ll.next;
    if (item->state == i5DmStatePending) {
      i5DmBridgingTupleFree(pdevice, item);
    }
    item = next;
  }
  return 0;
}

void i5Dm1905NeighborBridgeDiscoveryTimeout(void *arg)
{
  i5_dm_device_type* selfDevice = i5DmGetSelfDevice();
  if (NULL == selfDevice) {
    return;
  }
  i5_dm_1905_neighbor_type *neighbor = (i5_dm_1905_neighbor_type *)arg;

  i5Dm1905NeighborUpdateIntermediateBridgeFlag(selfDevice, neighbor, 1);
}

void i5Dm1905NeighborUpdateIntermediateBridgeFlag(i5_dm_device_type *device, i5_dm_1905_neighbor_type *neighbor, unsigned char bridgeFlag)
{
  if ( i5DmDeviceIsSelf(device->DeviceId) ) {
    if ( neighbor->bridgeDiscoveryTimer ) {
      i5TimerFree(neighbor->bridgeDiscoveryTimer);
    }
    neighbor->bridgeDiscoveryTimer = i5TimerNew(I5_DM_NEIGHBOR_BRIDGE_DISCOVERY_TIMEOUT, i5Dm1905NeighborBridgeDiscoveryTimeout, neighbor);
  }

  if ( neighbor->IntermediateLegacyBridge != bridgeFlag) {
    neighbor->IntermediateLegacyBridge = bridgeFlag;
    device->hasChanged++;
  }
}

i5_dm_interface_type *i5DmInterfaceGetLocalPlcInterface(void)
{
  i5_dm_device_type* selfDevice = i5DmGetSelfDevice();
  if (NULL == selfDevice) {
    return NULL;
  }
  i5_dm_interface_type *currInterface = (i5_dm_interface_type *)selfDevice->interface_list.ll.next;

  while (currInterface != NULL) {
    if (i5DmIsInterfacePlc(currInterface->MediaType, currInterface->netTechOui)) {
      return currInterface;
    }
    currInterface = currInterface->ll.next;
  }
  return NULL;
}

/* parentDev, destinterface and interface_id MUST NOT be null
 * media_type MUST be set (i.e. GEN PHY calls MUST set it to 0xFFFF even if that's already known)
 */
void i5DmInterfaceCopyInfo(i5_dm_device_type* parentDev, i5_dm_interface_type *destInterface,
                           unsigned char *interface_id, unsigned short media_type,
                           unsigned char const *media_specific_info, unsigned int media_specific_info_size,
                           unsigned char const *pNetTechOui, unsigned char const *pNetTechVariant, unsigned char const *pNetTechName, unsigned char const *url,
                           i5MacAddressDeliveryFunc deliverFunc)
{
  i5Trace(I5_MAC_DELIM_FMT " %s %d %s\n", I5_MAC_PRM(interface_id),
          i5DmIsInterfaceWireless(media_type) ? "WL" : "NOT-WL",
          destInterface->Status,
          (destInterface->Status == IF_OPER_DOWN) ? "DOWN" : "UP" );
  if (destInterface) {
    unsigned char mediaTypeChanged = 0;
    int DeviceIsSelf = i5DmDeviceIsSelf(parentDev->DeviceId);

    eacopy(interface_id, destInterface->InterfaceId);
    if (destInterface->MediaType != media_type) {
      destInterface->MediaType = media_type;
      mediaTypeChanged = 1;
      parentDev->flags |= I5_CONFIG_FLAG_QUERY_AP_CAPS;
      if (!DeviceIsSelf && i5DmIsInterfaceWireless(media_type) &&
        (media_type > parentDev->Max_MediaType)) {
        parentDev->Max_MediaType = media_type;
      }
    }
    if (deliverFunc == NULL) {
      if (destInterface->i5MacAddrDeliver == NULL) {
        i5Trace("  DeliveryFunc not set.\n");
      }
    }
    else {
      destInterface->i5MacAddrDeliver = deliverFunc;
    }

    if ((NULL != media_specific_info) && (media_specific_info_size > 0)) {
      if (media_specific_info_size > I5_MEDIA_SPECIFIC_INFO_MAX_SIZE) {
        printf("Error media_specific_info_size > I5_MEDIA_SPECIFIC_INFO_MAX_SIZE\n");
      } else {
        /* If there is any change in Media specific info query AP caps */
        if ((media_specific_info_size != destInterface->MediaSpecificInfoSize) ||
          memcmp(destInterface->MediaSpecificInfo, media_specific_info, media_specific_info_size)) {
          parentDev->flags |= I5_CONFIG_FLAG_QUERY_AP_CAPS;
        }
        destInterface->MediaSpecificInfoSize = media_specific_info_size;
        memcpy(destInterface->MediaSpecificInfo, media_specific_info, media_specific_info_size);
      }
    }
    if (pNetTechOui) {
      memcpy(destInterface->netTechOui, pNetTechOui, I5_PHY_INTERFACE_NETTECHOUI_SIZE );
    }
    if (pNetTechVariant) {
      destInterface->netTechVariant = *pNetTechVariant;
    }
    if (pNetTechName) {
      memcpy(destInterface->netTechName, pNetTechName, I5_PHY_INTERFACE_NETTECHNAME_SIZE );
    }
    if (url) {
      strncpy((char *)destInterface->url, (char *)url, sizeof(destInterface->url)-1);
      ((char *)destInterface->url)[sizeof(destInterface->url)-1] = '\0';
    }
    if (destInterface->state != i5DmStateNew) {
      if (mediaTypeChanged == 1) {
        /* This will cause only the label (the ifname) to be updated */
#ifndef MULTIAP
        i5JsonUpdateInterfacePrint(I5_JSON_ALL_CLIENTS, destInterface);
#endif
        if (DeviceIsSelf) {
          parentDev->hasChanged++;
        }
      }
    }
#ifndef MULTIAP
    else {
      i5JsonInterfacePrint(I5_JSON_ALL_CLIENTS, parentDev, destInterface, i5Json_Add);
    }
#endif
#if defined(SUPPORT_IEEE1905_FM) && defined(SUPPORT_IEEE1905_AUTO_WDS)
    if (i5DmIsInterfaceWireless(media_type) && (destInterface->Status != IF_OPER_DOWN ) ) {
      i5FlowManagerProcessWirelessUp();
    }
#endif
    if (DeviceIsSelf) {
      i5DmLegacyNeighborRemove(interface_id);
    }
  }
}

i5_dm_interface_type *i5DmInterfaceNew(i5_dm_device_type *parent)
{
  i5_dm_interface_type *newIf = (i5_dm_interface_type *)malloc(sizeof(i5_dm_interface_type));

  if (NULL != newIf) {
    bzero(newIf, sizeof(i5_dm_interface_type));

    /* For the interface's of self device */
    if (i5DmDeviceIsSelf(parent->DeviceId)) {
      /* Allocare self_data only for the interfaces of self device */
      newIf->self_data = (i5_dm_self_interface_type*)calloc(1, sizeof(*newIf->self_data));
      if (newIf->self_data == NULL) {
        i5TraceErrPrint("Failed to allocate memory for self_data\n");
        free(newIf);
        return NULL;
      }
    }

#ifdef MULTIAP
    newIf->chan_sel_resp_code = I5_CHAN_SEL_RESP_CODE_NONE;
#endif	/* MULTIAP */
    newIf->link_id = -1;
    i5LlItemAdd(parent, &parent->interface_list, newIf);
    ++parent->InterfaceNumberOfEntries;
    parent->flags |= I5_CONFIG_FLAG_QUERY_AP_CAPS;
    return newIf;
  }

  return NULL;
}

i5_dm_interface_type *i5DmInterfaceFind(i5_dm_device_type const *parent, unsigned char const *interface_id)
{
  i5_dm_interface_type *item = (i5_dm_interface_type *)parent->interface_list.ll.next;

  while ((item != NULL) && (memcmp(item->InterfaceId, interface_id, MAC_ADDR_LEN))) {
    item = item->ll.next;
  }
  return item;
}

i5_dm_interface_type *i5DmFindInterfaceFromIfname(i5_dm_device_type const *parent, char *ifname,
  unsigned char ifname_len)
{
  i5_dm_interface_type *item = (i5_dm_interface_type *)parent->interface_list.ll.next;

  while (item != NULL) {
    if (strlen(item->ifname) == ifname_len && (strcmp(ifname, item->ifname) == 0)) {
      return item;
    }
    item = item->ll.next;
  }
  return NULL;
}

/* Find the Interface from all the device in the network */
i5_dm_interface_type *i5DmFindInterfaceFromNetwork(unsigned char *interface_id)
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  i5_dm_interface_type *pdmifr = NULL;

  while (device != NULL) {
    if ((pdmifr = i5DmInterfaceFind(device, interface_id)) != NULL) {
      break;
    }
    device = device->ll.next;
  }

  return pdmifr;
}

/* Find interface based on the band */
i5_dm_interface_type *i5DmFindInterfaceFromBand(i5_dm_device_type *pDevice, unsigned char band)
{
  i5_dm_interface_type *ifr;

  foreach_i5glist_item(ifr, i5_dm_interface_type, pDevice->interface_list) {
    if (band & ifr->band) {
      return ifr;
    }
  }

  return NULL;
}

int i5DmInterfaceFree(i5_dm_device_type *parent, i5_dm_interface_type *interface)
{
#ifndef MULTIAP
  i5JsonInterfacePrint(I5_JSON_ALL_CLIENTS, parent, interface, i5Json_Delete);
#endif
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmRemoveNetworkTopologyDevIfc(parent, interface);
#endif

#ifdef MULTIAP
  /* First Free all the BSS */
  while (interface->bss_list.ll.next != NULL) {
    i5DmBSSFree(interface, interface->bss_list.ll.next);
  }
#endif /* MULTIAP */

  if (interface->self_data) {
    free(interface->self_data);
    interface->self_data = NULL;
  }

  i5DmFreeRadioCaps(&interface->ApCaps.RadioCaps);
  i5DmFreeChScanCaps(&interface->ApCaps.ChScanCaps);
  if (interface->ApCaps.cac_cap) {
    free(interface->ApCaps.cac_cap);
    interface->ApCaps.cac_cap = NULL;
  }

#ifdef MULTIAP
  if (interface->ptmrGetBSSID) {
    i5TimerFree(interface->ptmrGetBSSID);
    interface->ptmrGetBSSID = NULL;
  }
  if (interface->ChanPrefs.rc_map) {
    free(interface->ChanPrefs.rc_map);
    interface->ChanPrefs.rc_map = NULL;
  }

  if (i5_config.cbs.interface_deinit) {
    i5_config.cbs.interface_deinit(interface);
  }
#endif /* MULTIAP */

  if (i5LlItemFree(&parent->interface_list, interface) == 0) {
    --parent->InterfaceNumberOfEntries;
    if ( i5DmDeviceIsSelf(parent->DeviceId) ) {
      parent->hasChanged++;
    }
    return 0;
  }
  return -1;
}

void i5DmInterfacePending(i5_dm_device_type *device)
{
  i5_dm_interface_type *interface;

  if (device == NULL) {
    return;
  }

  interface = (i5_dm_interface_type *)device->interface_list.ll.next;
  while (interface != NULL) {
    interface->state = i5DmStatePending;
    interface = interface->ll.next;
  }
}

void i5DmInterfaceDone(i5_dm_device_type *device)
{
  i5_dm_interface_type *interface, *next;

  if (device == NULL) {
    return;
  }

  interface = (i5_dm_interface_type *)device->interface_list.ll.next;
  while (interface != NULL) {
    next = interface->ll.next;
    if (interface->state == i5DmStatePending) {
      i5DmInterfaceFree(device, interface);
    }
    interface = next;
  }
}

i5_dm_interface_type *i5DmInterfaceUpdate(i5_dm_device_type *pdevice, unsigned char *interface_id, int version, unsigned short media_type,
                        unsigned char const *media_specific_info, unsigned int media_specific_info_size,
                        i5MacAddressDeliveryFunc deliverFunc, char const *ifname, unsigned char status)
{
  i5_dm_device_type *pdev_top;
  i5_dm_interface_type *pinterface;
  i5_dm_clients_type *pdmclient;

  i5Trace(I5_MAC_FMT ", ifname (%s)\n", I5_MAC_PRM(interface_id), ifname ? ifname : "NULL");

  if ( pdevice == NULL ) {
    return NULL;
  }

  if ((pinterface = i5DmInterfaceFind(pdevice, interface_id)) == NULL) {
    if ((pinterface = i5DmInterfaceNew(pdevice)) == NULL) {
      return NULL;
    }
    pdevice->hasChanged++;
    pinterface->state = i5DmStateNew;
    pinterface->Status = status;
    if (ifname != NULL) {
      memcpy(pinterface->ifname, ifname, sizeof(pinterface->ifname));
    }
#if defined(WIRELESS)
    if (i5DmIsInterfaceWireless(media_type)) {
      pinterface->flags |= I5_FLAG_IFR_WIRELESS;
      if ( (ifname != NULL) && i5DmDeviceIsSelf(pdevice->DeviceId)) {
        char wlname[I5_MAX_IFNAME];
        char *wlparent;
        wlparent = i5WlcfgGetWlParentInterface(ifname, &wlname[0]);
        if (wlparent) {
          strncpy(pinterface->wlParentName, wlparent, I5_MAX_IFNAME-1);
          pinterface->wlParentName[I5_MAX_IFNAME-1] = '\0';
        }
        i5WlCfgMakeWlPrefix(ifname, pinterface->prefix, sizeof(pinterface->prefix));
      }

#ifdef MULTIAP
      /* If Vendor TLV Operating Chanspec in Topology Response is NOT received yet,
       * Update Neighbor Device's Chanspec using Media Specific Info. This is done to
       * Avoid Correct Operating Chanspec received in Vendor TLV, getting over-written
       */
      if (!I5_DEV_IS_VNDR_OPCHAN_RECV(pdevice)) {

        /* For neighbor device get the chanspec from media information */
        if ((pinterface->chanspec == 0) && !i5DmDeviceIsSelf(pdevice->DeviceId) && media_specific_info) {
          i5WlCfgGetChanspecFromMediaInfo((unsigned char*)media_specific_info, pinterface->band,
            &pinterface->chanspec);
        }
      }
#endif /* MULTIAP */
    }
#endif

#ifdef MULTIAP
    if (i5_config.cbs.interface_init) {
      i5_config.cbs.interface_init(pinterface);
    }
#endif /* MULTIAP */
  } else {
    /* If all the ethernet interface has same MAC address, then it will update the status only once,
     * So if the first interface status is down, it will always treat it as down. Here if the status
     * is up, then just update the interface status
     */
    if (status == IF_OPER_UP) {
      pinterface->Status = status;
    }
#ifdef MULTIAP
    /* If Vendor TLV Operating Chanspec in Topology Response is NOT received yet,
     * Update Neighbor Device's Chanspec using Media Specific Info. This is done to
     * Avoid Correct Operating Chanspec received in Vendor TLV, getting over-written
     */
    if (!I5_DEV_IS_VNDR_OPCHAN_RECV(pdevice)) {

      /* For neighbor device get the chanspec from media information */
      if (!I5_IS_MULTIAP_CONTROLLER(i5_dm_network_topology.selfDevice->flags) &&
        !I5_IS_MULTIAP_CONTROLLER(pdevice->flags) && !i5DmDeviceIsSelf(pdevice->DeviceId) &&
        media_specific_info) {
        chanspec_t chanspec = pinterface->chanspec;
        i5WlCfgGetChanspecFromMediaInfo((unsigned char*)media_specific_info, pinterface->band,
          &pinterface->chanspec);
        /* Check if channel changed and valid */
        if (i5_config.cbs.interface_chan_change && pinterface->chanspec && (pinterface->chanspec != chanspec)) {
          i5_config.cbs.interface_chan_change(pinterface);
        }
      }
    }
#endif /* MULTIAP */
  }

  /* If the interface is STA, update some flags */
  if (media_specific_info && (media_specific_info[MAC_ADDR_LEN] & I5_MEDIA_INFO_ROLE_STA)) {
    pinterface->mapFlags |= IEEE1905_MAP_FLAG_STA;
    pdevice->bsta_band |= pinterface->band;
    /* check if it is backhaul sta associated to any interface, update flag accordingly */
    for (pdev_top = i5_dm_network_topology.device_list.ll.next; pdev_top;
      pdev_top = pdev_top->ll.next) {
      /* In self device, we update the pdmclient flags while the STA associates */
      if (i5DmDeviceIsSelf(pdev_top->DeviceId)) {
        continue;
      }

      if ((pdmclient = i5DmFindClientInDevice(pdev_top, interface_id, NULL)) != NULL) {
        /* update as backhaul sta and exit */
        pdmclient->flags |= IEEE1905_MAP_FLAG_STA;
        break;
      }
    }
  }

  i5DmInterfaceCopyInfo(pdevice, pinterface, interface_id, media_type,
                        media_specific_info, media_specific_info_size,
                        NULL, NULL, NULL, NULL,
                        deliverFunc);

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  if (i5DmDeviceIsSelf(device_id)) {
    i5CmsMdmLocalInterfaceUpdate(pinterface);
  }
  i5CmsMdmUpdateNetworkTopologyDevIfc(pdevice, pinterface);
#endif

  pinterface->state = i5DmStateDone;

  return pinterface;
}

int i5DmInterfacePhyUpdate(i5_dm_device_type *pdevice, unsigned char *interface_id,
                           unsigned char const *pNetTechOui, unsigned char const *pNetTechVariant, unsigned char const *pNetTechName, unsigned char const *url)
{
  i5_dm_interface_type *pinterface;

  i5Trace(I5_MAC_FMT "\n", I5_MAC_PRM(interface_id) );

  if ( pdevice == NULL ) {
    i5Trace("Generic Phy Info received for a non-existent device\n");
    return -1;
  }

  if ((pinterface = i5DmInterfaceFind(pdevice, interface_id)) == NULL) {
    i5Trace("Generic Phy Info received for a non-existent interface ID\n");
    return -1;
  }

  i5DmInterfaceCopyInfo(pdevice, pinterface, interface_id, I5_MEDIA_TYPE_UNKNOWN,
                        NULL, 0,
                        pNetTechOui, pNetTechVariant, pNetTechName, url,
                        NULL);

#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  if (i5DmDeviceIsSelf(device_id)) {
    i5CmsMdmLocalInterfaceUpdate(pinterface);
  }
  i5CmsMdmUpdateNetworkTopologyDevIfc(pdevice, pinterface);
#endif

  pinterface->state = i5DmStateDone;

  return 0;
}

static void i5DmLinkMetricsFreeTimer(void)
{
  if (NULL != i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer) {
    i5TimerFree(i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer);
    i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer = NULL;
  }
}

static void i5DmLinkMetricsFreeMetricsActivatedTimer(void)
{
  if (NULL != i5_dm_network_topology.linkMetricAuto.dmLinkMetricActivatedTimer) {
    i5TimerFree(i5_dm_network_topology.linkMetricAuto.dmLinkMetricActivatedTimer);
    i5_dm_network_topology.linkMetricAuto.dmLinkMetricActivatedTimer = NULL;
  }
}

void i5DmLinkMetricsActivateTimedOut(void *arg)
{
  i5Trace("\n");
  i5DmLinkMetricsFreeMetricsActivatedTimer();
  i5DmLinkMetricsFreeTimer();
}

static void i5DmValidateLinkMetricInterval (void)
{
  if (!i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalValid) {
    i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec = I5_DM_LINK_METRICS_DEFAULT_AUTO_FETCH_INTERVAL_MSEC;
    i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalValid = 1;
    i5Trace("Validated: %dms\n", i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec);
  }
}

static void i5DmLinkMetricsQueryTimeout(void *arg)
{
  i5Trace("Next Interval: %dms\n", i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec);
  i5DmLinkMetricsFreeTimer();

  if (i5MessageSendLinkQueries() > 0) {
    /* If there were actual Devices to which we can send queries, start a new timer */
    i5DmValidateLinkMetricInterval();
    if (0 != i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec) {
      i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer = i5TimerNew(i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec,
                                                                           i5DmLinkMetricsQueryTimeout, NULL);
    }
  } else {
    i5TraceInfo("No more devices to Query.  Stopping Timer.\n");
  }
}

void i5DmLinkMetricsActivate(void)
{
  i5Trace("\n");
  i5DmLinkMetricsFreeMetricsActivatedTimer();
  i5_dm_network_topology.linkMetricAuto.dmLinkMetricActivatedTimer = i5TimerNew(I5_DM_LINK_METRIC_ACTIVATED_TIME_MSEC, i5DmLinkMetricsActivateTimedOut, NULL);

  /* Only trigger a link metric query if we're not doing queries yet */
  if (NULL == i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer) {
    i5DmLinkMetricsQueryTimeout(NULL);
  }
}

/* Returns 1 if the device is still present
 *         0 if the device can be timed out
 */
int i5DmIsDeviceConnected(i5_dm_device_type *device)
{
  time_t current_time;
  time_t idle_time;

  current_time = time(NULL);
  idle_time = current_time - device->active_time;

  i5Trace("device["I5_MAC_FMT"]: idle time[%lld] device active time[%lld] current_time[%lld] "
    "device state[%d] deviceWatchdogTimeoutMsec[%u]\n", I5_MAC_PRM(device->DeviceId),
    (long long)idle_time, (long long)device->active_time, (long long)current_time, device->state,
    i5_config.deviceWatchdogTimeoutMsec);

  /* Compare the idle time with the device watchdog timeout before removing */
  if (I5_SEC_MSEC(idle_time) < i5_config.deviceWatchdogTimeoutMsec) {
    return 1;
  }

  return 0;
}

void i5DmDeviceWatchDogTimeout(void *arg)
{
  i5_dm_device_type *device = NULL;
  unsigned char *pmac = (unsigned char *)arg;

  if (!pmac) {
    return;
  }
  if ((device = i5DmDeviceFind(pmac)) == NULL) {
    return;
  }

  i5TraceError("Device Timed Out: " I5_MAC_DELIM_FMT " \"%s\" \n", I5_MAC_PRM(device->DeviceId),
               device->friendlyName);
  // Before freeing, check for traffic in link metrics
  if (i5DmIsDeviceConnected (device)) {
    i5TraceError("Ignoring Time Out and resetting timer for Device["I5_MAC_DELIM_FMT"] state %d\n",
      I5_MAC_PRM(device->DeviceId), device->queryState);
    /* Restart timer only if it is immediate neighbor or the querystate is not done. We are
     * checking neighbor bcoz we are creating watchdog timer even for non neighbor's in
     * i5DmDeviceDone to remove inactive devices
     */
    if (i5DmIs1905ALMacANeighbor(i5DmGetSelfDevice(), device->DeviceId) ||
      (device->queryState != i5DmStateDone)) {
      i5Trace("Device["I5_MAC_DELIM_FMT"]\n", I5_MAC_PRM(device->DeviceId));
      i5DmRefreshDeviceTimer(device, device->DeviceId, 0);
    }
    return;
  }

  if (device->watchdogTimer) {
    i5TimerFree(device->watchdogTimer);
    device->watchdogTimer = NULL;
  }

  /* if the psock is present then only send the topology query else, remove the device */
  if (device->psock) {
    /* Send multiple topology queries to the device before removing it */
    device->validated = 0;
    i5MessageRawTopologyQuerySend (device->psock, device->DeviceId, 1 /* with retries */,
      i5MessageTopologyQueryValue, device);
  } else {
    i5TraceError("Device Timed Out: " I5_MAC_DELIM_FMT " and socket is NULL. So, remvoe device \n",
      I5_MAC_PRM(device->DeviceId));
    i5DmDeviceFree(device);
  }
}

void i5DmRefreshDeviceTimer(i5_dm_device_type *pNeighDevice, unsigned char *alMacAddress,
  char createFlag)
{
  i5_dm_device_type *device = pNeighDevice;

  if (i5DmDeviceIsSelf(alMacAddress)) {
    return;
  } else if (device == NULL) {
    device = i5DmDeviceFind(alMacAddress);
    if (device == NULL) {
      return;
    }
  }

  if (device->watchdogTimer != NULL) {
    i5TimerFree(device->watchdogTimer);
    createFlag = 1;
  }
  if (1 == createFlag) {
    device->watchdogTimer = i5TimerNew(i5_config.deviceWatchdogTimeoutMsec,
      i5DmDeviceWatchDogTimeout, (void *)device->DeviceId);
  }
}

void i5DmRefreshAllDeviceTimer(void)
{
  i5_dm_device_type *device = i5_dm_network_topology.device_list.ll.next;

  i5Trace("All device timers Reset to %d ms\n", i5_config.deviceWatchdogTimeoutMsec);

  while (device != NULL) {
    i5DmRefreshDeviceTimer(device, device->DeviceId, 0);
    device = device->ll.next;
  }
}

void i5DmConfigureDeviceWatchdogTimer(void)
{
  unsigned int linkMetricInt = i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec;

  /* Check if Link Metric Queries are currently in use */
  if (0 != linkMetricInt) {
    i5_config.deviceWatchdogTimeoutMsec = linkMetricInt * I5_DM_DEVICE_TIMER_ROBUSTNESS + I5_DM_DEVICE_TIMER_LATENCY_MSEC;
    if (i5_config.deviceWatchdogTimeoutMsec > I5_DM_TOP_DISC_DEVICE_GONE_TIMER) {
      /* Link Queries are so far apart that it's faster to use Top Disc Timer Value */
      i5_config.deviceWatchdogTimeoutMsec = I5_DM_TOP_DISC_DEVICE_GONE_TIMER;
    }
  }
  else {
    /* There are no more link queries going out, so use the Topology Discovery Timer Value */
    i5_config.deviceWatchdogTimeoutMsec = I5_DM_TOP_DISC_DEVICE_GONE_TIMER;
  }

  i5DmRefreshAllDeviceTimer();
}

void i5DmSetLinkMetricInterval (unsigned int newIntervalMsec)
{
  int oldIntervalMsec = i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec;
  i5Trace("Called with %dms\n", newIntervalMsec);

  if (newIntervalMsec == i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec) {
    i5TraceInfo("No change.  Exiting.\n");
    return;
  }

  if (0 == newIntervalMsec) {
    /* this means turn it off */
  }
  else if (newIntervalMsec < I5_DM_LINK_METRICS_MINIMUM_AUTO_FETCH_INTERVAL_MSEC) {
    newIntervalMsec = I5_DM_LINK_METRICS_MINIMUM_AUTO_FETCH_INTERVAL_MSEC;
  }
  else if (newIntervalMsec > I5_DM_LINK_METRICS_MAXIMUM_AUTO_FETCH_INTERVAL_MSEC) {
    newIntervalMsec = I5_DM_LINK_METRICS_MAXIMUM_AUTO_FETCH_INTERVAL_MSEC;
  }

  i5Trace("Using %dms\n", newIntervalMsec);
  i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec = newIntervalMsec;
  i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalValid = 1;
  if ((oldIntervalMsec == 0) || (oldIntervalMsec > i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec)){
    if (i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer) {
      i5TimerFree(i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer);
    }
    i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer = i5TimerNew(i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec,
                                                                         i5DmLinkMetricsQueryTimeout, NULL);
  }

  i5DmConfigureDeviceWatchdogTimer();
}

void i5DmDeviceVersionTimeout(void *arg)
{
  i5_dm_device_type *destDev = arg;
  i5_dm_device_type *pdevice;

  i5TraceError("Device Version Timed Out: " I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(destDev->DeviceId) );

  if ( (NULL != destDev) && (I5_DM_NODE_VERSION_UNKNOWN == destDev->nodeVersion) ){
    i5Trace("  Treating as Legacy Device\n");
    // Since it didn't send us a Generic PHY in time, we regard it as a Legacy Node
    destDev->nodeVersion = I5_DM_NODE_VERSION_1905;
    pdevice = i5DmGetSelfDevice();
    pdevice->hasChanged++;
  }
  else {
    i5Trace("  Treating as 1905.1a Device\n");
  }

  if (destDev && destDev->nodeVersionTimer) {
    i5TimerFree(destDev->nodeVersionTimer);
    destDev->nodeVersionTimer = NULL;
  }
}

void i5DmWaitForGenericPhyQuery(i5_dm_device_type *destDev)
{
  if (destDev) {
    i5Trace("Starting Timer for Generic Phy query: " I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(destDev->DeviceId) );
    if (destDev->nodeVersionTimer) {
      i5TimerFree(destDev->nodeVersionTimer);
    }
    destDev->nodeVersionTimer = i5TimerNew(I5_DM_VERSION_TIMER_MSEC, i5DmDeviceVersionTimeout, destDev);
  }
}

unsigned char i5DmAreThereNodesWithVersion(int nodeVersion)
{
  i5_dm_device_type *device = i5_dm_network_topology.device_list.ll.next;

  while (device != NULL) {
    if(device->nodeVersion == nodeVersion) {
      return 1;
    }
    device = device->ll.next;
  }
  return 0;
}

i5_dm_device_type *i5DmDeviceNew(unsigned char *device_id, int version, char const* pDevFriendlyName)
{
  i5_dm_device_type *new = (i5_dm_device_type *)malloc(sizeof(i5_dm_device_type));

  i5Trace(I5_MAC_FMT "\n", I5_MAC_PRM(device_id));
  if (NULL != new) {
    bzero(new, sizeof(i5_dm_device_type));
    i5LlItemAdd(&i5_dm_network_topology, &i5_dm_network_topology.device_list, new);
    ++i5_dm_network_topology.DevicesNumberOfEntries;
    eacopy(device_id, new->DeviceId);
    new->Version = version;
    /* Initialize with profile1(MultiAP-R1) */
    new->profile = ieee1905_map_profile0;
    time(&new->active_time);
    time(&new->added_time);
    /* Now initialize it with default ethernet rate and fill it when we get the rate from nieghbor
     * link metrics report
     */
    new->macThroughPutCapacity = I5_DM_DEFAULT_ETH_TX_RATE;
    new->Max_BW = WL_CHANSPEC_BW_20;
    if ( pDevFriendlyName ) {
      strncpy(new->friendlyName, (char *)pDevFriendlyName, I5_DEVICE_FRIENDLY_NAME_LEN-1);
      new->friendlyName[I5_DEVICE_FRIENDLY_NAME_LEN-1] = '\0';
    }
    if (i5DmDeviceIsSelf(device_id)) {
      /* Never need to query self */
      new->queryState = i5DmStateDone;
      /* Store the self device pointer for easy access */
      i5_dm_network_topology.selfDevice = new;
      /* Current version is profile-2 */
      new->profile = (unsigned char)i5_config.map_profile;

      /* Maximum number of VLAN ID's supported */
      new->p2ApCap.max_vids = WLIFU_MAX_NO_BRIDGE;
      /* Set the Max Number Service Prioritization Rules in the Profile-2 AP Capability TLV
       * to 0 or greater
       */
      new->p2ApCap.max_sp_rules = 0;
      if (new->profile >= ieee1905_map_profile1) {
        /* Set the Byte Counter Units field to 0x01 (KiB (kibibytes)) (which is bits 7 to 6) */
        new->p2ApCap.byte_cntr_unit =
          (unsigned char)(I5_P2APCAP_COUNTER_UNITS_SET(I5_P2APCAP_COUNTER_UNITS_KBYTES));
      }

      /* Below capabilities are introduced after MultiAP R1 */
      if (new->profile != ieee1905_map_profile0) {
        new->p2ApCap.flags |= I5_P2_AP_CAP_TS;
        new->dev_flags |= I5_DEV_FLAG_KIBMIB_COUNTERS;
        /* DPP onboarding is supported after profile-2 */
        if ((new->profile != ieee1905_map_profile2) && I5_IS_DPP_ENABLED(i5_config.flags)) {
          new->p2ApCap.flags |= I5_P2_AP_CAP_DPP_ONBOARD;
        }
      }
    }
    else {
      new->queryState = i5DmStateNew;
      new->validated = 0;
      new->numTopQueryFailures = 0;
      /* Start doing Link Metrics Queries if this is the first new device */
      if (NULL == i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer) {
        i5DmValidateLinkMetricInterval();
        if (0 != i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec) {
          i5TraceInfo("Start Link Metric Query Timer\n");
          i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer = i5TimerNew(i5_dm_network_topology.linkMetricAuto.dmLinkMetricIntervalMsec,
                                                                               i5DmLinkMetricsQueryTimeout, NULL);
        }
      }

      /* Start neighbor link metrics get timer only if the timeout is specified */
      if (NULL == i5_dm_network_topology.pLinkMetricTimer && i5_config.selfLinkMetricTimeout) {
#ifdef MULTIAP
        i5_dm_network_topology.pLinkMetricTimer = i5TimerNew(
          I5_SEC_MSEC(i5_config.selfLinkMetricTimeout), i5WlmUpdateMAPMetrics, NULL);
#else
        i5_dm_network_topology.pLinkMetricTimer = i5TimerNew(
          I5_SEC_MSEC(i5_config.selfLinkMetricTimeout), i5DmUpdateNeighborLinkMetrics, NULL);
#endif /* MULTIAP */
      }

      i5DmLegacyNeighborRemove(device_id);
    }

    /* Initialize STORED Channel Scan Result list for Each Device */
    bzero(&new->stored_chscan_results, sizeof(new->stored_chscan_results));
    new->stored_chscan_results.num_of_results = 0;
    ieee1905_glist_init(&new->stored_chscan_results.chscan_result_list);

#ifndef MULTIAP
    i5JsonDevicePrint(I5_JSON_ALL_CLIENTS, new, i5Json_Add);
#endif
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
    i5CmsMdmUpdateNetworkTopologyDev(new);
#endif

#ifdef MULTIAP
    if (i5_config.cbs.device_init) {
      i5_config.cbs.device_init(new);
    }
    bzero(&new->dev_akm_suites, sizeof(new->dev_akm_suites));
    ieee1905_glist_init(&new->dev_akm_suites.bh_akm_suites);
    ieee1905_glist_init(&new->dev_akm_suites.fh_akm_suites);
#endif /* MULTIAP */

    return new;
  }

  return NULL;
}

i5_dm_device_type *i5DmDeviceFind(unsigned char const *device_id)
{
  i5_dm_device_type *item = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;

  while ((item != NULL) && (memcmp(item->DeviceId, device_id, MAC_ADDR_LEN))) {
    item = item->ll.next;
  }
  return item;
}

/* Find the 1905 neighbor device from 1905 neighbor list's AL MAC address */
i5_dm_device_type *i5Dm1905NeighborDeviceFind(i5_dm_1905_neighbor_type *neighbor_1905)
{
  if (neighbor_1905->pNeighDevice) {
    return neighbor_1905->pNeighDevice;
  }

  neighbor_1905->pNeighDevice = i5DmDeviceFind(neighbor_1905->Ieee1905Id);

  return neighbor_1905->pNeighDevice;
}

void i5DmDeviceQueryStateSet(i5_dm_device_type *device, unsigned char queryState)
{
  if (device == NULL) {
    return;
  }

  if (i5DmStateDone == queryState) {
    device->validated = 1;
    device->numTopQueryFailures = 0;
  }
  device->queryState = queryState;
}

unsigned char i5DmDeviceQueryStateGet(i5_dm_device_type *device)
{
  if (device == NULL) {
    return i5DmStateNotFound;
  }

  return (device->queryState);
}

/* Update the neighbor device pointer which we stored in the neighbor list to NULL */
static void i5DmUpdatedNeighborListDevPointerToNULL(i5_dm_device_type *device)
{
  i5_dm_device_type *pIterDevice;
  i5_dm_1905_neighbor_type *pIterDevNeigh;

  foreach_i5glist_item(pIterDevice, i5_dm_device_type, i5_dm_network_topology.device_list) {

    for (pIterDevNeigh = pIterDevice->neighbor1905_list.ll.next; pIterDevNeigh;
      pIterDevNeigh = pIterDevNeigh->ll.next) {

      if (pIterDevNeigh->pNeighDevice == device) {
        pIterDevNeigh->pNeighDevice = NULL;
      }
    }
  }
}

void i5DmDeviceFree(i5_dm_device_type *device)
{
  int isController = 0;
  int isSelfDevice = 0;
  i5_dm_device_type *iter_device;

  i5DmUpdatedNeighborListDevPointerToNULL(device);

  if (device == i5DmGetSelfDevice()) {
    isSelfDevice = 1;
    /* Free cac capabilities buffer */
    if (device->cac_cap_info_buf) {
      free(device->cac_cap_info_buf);
      device->cac_cap_info_buf = NULL;
    }
  }

  /* Free active channel info */
  if (device->active_info) {
    free(device->active_info);
    device->active_info = NULL;
  }

  /* Free PTK */
  if (device->ptk) {
    free(device->ptk);
    device->ptk = NULL;
    device->ptk_len = 0;
  }

  if (!isSelfDevice && (device == i5_dm_network_topology.currentControllerDevice)) {
    isController = 1;
  }
  i5Trace(I5_MAC_FMT "\n", I5_MAC_PRM(device->DeviceId));
  while (device->interface_list.ll.next != NULL) {
    i5DmInterfaceFree(device, device->interface_list.ll.next);
  }

  while (device->legacy_list.ll.next != NULL) {
    i5DmLegacyNeighborFree(device, device->legacy_list.ll.next);
  }

  while (device->neighbor1905_list.ll.next != NULL) {
    i5Dm1905NeighborFree(device, device->neighbor1905_list.ll.next);
  }

  if (!isSelfDevice) {
    i5MessageFlushMessageForDstAlMAC(device->DeviceId);
    i5MessageClearSrcDevicePtr(device);
  }

#ifdef MULTIAP
  i5DmAKMSuitesCleanup(&device->dev_akm_suites);
  if (i5_config.cbs.device_deinit) {
    i5_config.cbs.device_deinit(device);
  }

  /* Free the memory allocated for Channel Scan Result Msg structure */
  i5DmChannelScanResultInfoFree(&device->stored_chscan_results);

  /* Go through each device and check if that device parent is this device. If yes make it NULL */
  foreach_i5glist_item(iter_device, i5_dm_device_type, i5_dm_network_topology.device_list) {
    if (iter_device->parentDevice == device) {
      iter_device->parentDevice = NULL;
    }
  }
#endif /* MULTIAP */

  i5Dm1905NeighborFreeAllLinksRemoteDevice(device->DeviceId);

  while (device->bridging_tuple_list.ll.next != NULL) {
    i5DmBridgingTupleFree(device, device->bridging_tuple_list.ll.next);
  }

  if (device->watchdogTimer) {
    i5TimerFree(device->watchdogTimer);
  }

  if (device->reconfigTimer) {
    i5TimerFree(device->reconfigTimer);
  }

  if (device->nodeVersionTimer) {
    i5TimerFree(device->nodeVersionTimer);
  }

  if (device->oweTransTimer) {
    i5TimerFree(device->oweTransTimer);
  }
#ifndef MULTIAP
  i5JsonDevicePrint(I5_JSON_ALL_CLIENTS, device, i5Json_Delete);
#endif
#if defined(DMP_DEVICE2_IEEE1905BASELINE_1)
  i5CmsMdmRemoveNetworkTopologyDev(device->DeviceId);
#endif

  if (device == i5_dm_network_topology.selfDevice) {
    i5_dm_network_topology.selfDevice = NULL;
  }

  if (device == i5_dm_network_topology.currentControllerDevice) {
    i5_dm_network_topology.currentControllerDevice = NULL;
    eacopy(&ether_null, i5_dm_network_topology.upstream_lcif);
  }

  i5LlItemFree(&i5_dm_network_topology.device_list, device);
  --i5_dm_network_topology.DevicesNumberOfEntries;

  if (isController) {
    /* If the controller got removed, enable BH STA roaming,
     * make all interfaces unconfigured and start controller search
     */
    if(i5_config.cbs.set_bh_sta_params) {
      i5_config.cbs.set_bh_sta_params(IEEE1905_BH_STA_ROAM_ENAB_VAP_FOLLOW, NULL);
    }
    i5WlcfgMarkAllInterfacesUnconfigured();
    i5WlCfgMultiApControllerSearch(NULL);
  }
}

/* If STA is Backhaul STA, Remove the device also from Topology */
void i5DmDeviceFreeForBackhaulSTA(i5_dm_device_type const *parent_dev, unsigned char *bSTA_mac)
{
  i5_dm_interface_type *sta_ifr = NULL;
  i5_dm_device_type *i5_device_to_rm = NULL;
  i5_dm_1905_neighbor_type *neighbor = NULL;

  /* Find the Interface from all the device in the network */
  sta_ifr = i5DmFindInterfaceFromNetwork(bSTA_mac);
  if (NULL == sta_ifr) {
    return;
  }

  /* Parent of this Interface is the device to be removed */
  i5_device_to_rm = I5LL_PARENT(sta_ifr);
  if (NULL == i5_device_to_rm) {
    return;
  }

  /* Do not remove self device */
  if (i5_device_to_rm == i5DmGetSelfDevice()) {
    i5Trace("Do Not remove self device. STA["I5_MAC_DELIM_FMT"] Associated to "
      "Device["I5_MAC_DELIM_FMT"]. STA Interface present in SelfDevice["I5_MAC_DELIM_FMT"]\n",
      I5_MAC_PRM(bSTA_mac), I5_MAC_PRM(parent_dev->DeviceId),
      I5_MAC_PRM(i5_device_to_rm->DeviceId));
    return;
  }

  /* Check if Device to Remove is connected to Parent by any other backhaul except Backhaul STA */
  neighbor = i5Dm1905FindNeighborOtherThanRemoteInterface(parent_dev,
    i5_device_to_rm->DeviceId, bSTA_mac);
  if (NULL != neighbor) {
    return; /* If such neighbor exists, do not Free the Device */
  }

  /* Finally Remove the Parent Device */
  i5DmDeviceFree(i5_device_to_rm);

}

void i5DmDevicePending(void)
{
  i5_dm_device_type *device;

  i5Trace("\n");
  device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  while (device != NULL) {
    device->state = i5DmStatePending;
    device = device->ll.next;
  }
}

void i5DmDeviceDone(bool idle_check)
{
  i5_dm_device_type *device, *next;
  time_t current_time;
  time_t idle_time, added;

  current_time = time(NULL);

  i5Trace("\n");
  foreach_safe_i5glist_item(device, i5_dm_device_type, i5_dm_network_topology.device_list, next) {
    next = i5ll_next_p(device);

    /* Skip self device */
    if (i5DmDeviceIsSelf(device->DeviceId)) {
      continue;
    }

    idle_time = current_time - device->active_time;
    added = current_time - device->added_time;
    i5Trace("device["I5_MAC_FMT"] idle_check[%d] psock[%s]: idle time[%lld] "
      "device active time [%lld] added[%lld] device state [%d] Validated[%d] Watchdog[%s]\n",
      I5_MAC_PRM(device->DeviceId), idle_check, device->psock ? "Present" : "Not Present",
      (long long)idle_time, (long long)device->active_time, (long long)device->added_time,
      device->state, device->validated, device->watchdogTimer ? "Present" : "Not Present");

    /* If the device state is pending, that means its not reachable and its safe to remove. But
     * in some cases we are not removing because neighbor entry may not be added at that time. So
     * depending on the idle_check variable its removed.
     */
    if (device->state != i5DmStatePending) {
      continue;
    }

    /* If the idle_check is FALSE remove immediately */
    if (!idle_check) {
      i5Trace("Free device "I5_MAC_DELIM_FMT" because its not reachable\n",
        I5_MAC_PRM(device->DeviceId));
      i5DmDeviceFree(device);
      continue;
    }

    /* Do not remove device till 1 minute. Here handling a special case where we should not
     * delete the device for first one minute as the neighbor entry update can take maximum of
     * one minute. "idle_time" is for whole duration of the device. If the device is present for
     * more than one minute we can directly start sending Topology Query and device can be removed
     * after 21 seconds(i5_config.topologyQueryTimeoutMsec * i5_config.topologyQueryRetries). If we
     * use idle_time the device removal will take
     * ((i5_config.deviceWatchdogTimeoutMsec - idle_time) + 21 seconds)
     */
    if (I5_SEC_MSEC(added) < i5_config.deviceWatchdogTimeoutMsec) {
      if (!device->watchdogTimer) {
        int timeout_msecs;

        timeout_msecs = (i5_config.deviceWatchdogTimeoutMsec - I5_SEC_MSEC(added));
        i5Trace("For Device "I5_MAC_DELIM_FMT" watchdog timer is not present so, create timer "
          "timeout %d\n", I5_MAC_PRM(device->DeviceId), timeout_msecs);
        /* Create device watchdog timer to remove it after some time */
        device->watchdogTimer = i5TimerNew(timeout_msecs, i5DmDeviceWatchDogTimeout,
          (void*)device->DeviceId);
      }
      continue;
    }

    /* Avoid flooding topology query when received topology response without neighbor list */
    if (idle_time < i5_config.topologyQueryTimeoutMsec) {
      i5Trace("Skip Sending topology query to device "I5_MAC_DELIM_FMT". cur_t[%lld], act_t[%lld]\n",
        I5_MAC_PRM(device->DeviceId), (long long) current_time, (long long) device->active_time);
      continue;
    }

    /* If "idle_check" is TRUE, then start sending topology query to device multiple times till it
     * gets topology response or number of retry exceeds. Once the retry count exceeds, it
     * will remove the device. We need to check validated and psock variables
     */
    if (device->validated && device->psock) {
      /* Send multiple topology queries to the device before removing it */
      i5Trace("Send topology query to device "I5_MAC_DELIM_FMT" before removing it. Number "
        "of Topology Query Failures %d\n",
        I5_MAC_PRM(device->DeviceId), device->numTopQueryFailures);
      device->validated = 0;
      i5MessageRawTopologyQuerySend(device->psock, device->DeviceId, 1,
        i5MessageTopologyQueryValue, device);
    } else if (!i5MessageCheckForQueryOnDevice(device->DeviceId, i5MessageTopologyQueryValue) &&
        !device->watchdogTimer) {
      /* if validated is 0 topology query might have started already. Still refresh device timer
       * if there is no timer and toplogy query sending is not started yet
       */
      i5Trace("For Device "I5_MAC_DELIM_FMT" Topology query is not going and watchdog timer is "
        "not present so, create timer\n", I5_MAC_PRM(device->DeviceId));
      /* Create device watchdog timer to remove it after some time */
      i5DmRefreshDeviceTimer(device, device->DeviceId, 1);
    }
  }
}

i5_dm_device_type *i5DmDeviceNewIfNew(unsigned char *neighbor_al_mac_address)
{
  i5_dm_device_type *pDevice = NULL;

  if ((pDevice = i5DmDeviceFind(neighbor_al_mac_address)) == NULL) {
    pDevice = i5DmDeviceNew(neighbor_al_mac_address, 0, NULL);
  }

  return pDevice;
}

void i5DmDeviceTopologyQuerySendToAllNew(i5_socket_type *psock)
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;

  while (device != NULL) {
    if (device->queryState == i5DmStateNew) {
      i5MessageTopologyQuerySend(psock, device->DeviceId, device);
    }
    device = device->ll.next;
  }
}

int i5DmDeviceIsSelf(unsigned char *device_id)
{
   return (memcmp(device_id, i5_config.i5_mac_address, MAC_ADDR_LEN) == 0);
}

/* Get the self device pointer */
i5_dm_device_type *i5DmGetSelfDevice()
{
  return (i5_dm_network_topology.selfDevice ? i5_dm_network_topology.selfDevice :
    i5DmDeviceFind(i5_config.i5_mac_address));
}

/* Process the Topology change of current device */
int i5DmDeviceTopologyChangeProcess()
{
  i5_dm_device_type *device;

  if ((device = i5DmGetSelfDevice()) == NULL) {
    return 0;
  }

  if (device->hasChanged) {
    device->hasChanged = 0;
    i5TraceInfo("Local device has changed\n");
    return 1;
  }

  return 0;
}

void i5DmTopologyFreeUnreachableDevices(bool idle_check)
{
  i5_dm_device_type *device;
  i5_dm_device_type *neighbor_device;
  i5_dm_1905_neighbor_type *neighbor_1905;
  i5_ll_search_item_type search_list = {{0}};

  i5Trace("\n");

  /* Start with self and traverse all devices based on reachable neighbors */
  i5DmDevicePending();
  if ((device = i5DmGetSelfDevice()) != NULL) {
    i5LlSearchItemPush(&search_list, device);
    device->state = i5DmStateDone;
  }
  else {
    i5Trace("Self not found!\n");
  }

  while ((device = (i5_dm_device_type *)i5LlSearchItemPop(&search_list)) != NULL) {
    neighbor_1905 = (i5_dm_1905_neighbor_type *)device->neighbor1905_list.ll.next;
    while (neighbor_1905 != NULL) {
      neighbor_device = i5Dm1905NeighborDeviceFind(neighbor_1905);
      if (neighbor_device != NULL && neighbor_device->state == i5DmStatePending) {
        i5LlSearchItemPush(&search_list, neighbor_device);
        neighbor_device->state = i5DmStateDone;
      }
      neighbor_1905 = (i5_dm_1905_neighbor_type *)neighbor_1905->ll.next;
    }
  }
  i5DmDeviceDone(idle_check);
}

void i5DmDeviceFreeUnreachableNeighbors(i5_dm_device_type *device, int ifindex,
  unsigned char *neighbor_interface_list, unsigned int length)
{
  i5_dm_1905_neighbor_type *item;
  i5_dm_1905_neighbor_type *next;
  int i;

  if (device == NULL) {
    return;
  }

  i5Trace(I5_MAC_FMT " Ifindex=%d \n", I5_MAC_PRM(device->DeviceId), ifindex);

  item = (i5_dm_1905_neighbor_type *)device->neighbor1905_list.ll.next;
  while (item != NULL) {
    next = item->ll.next;
    if (item->localIfindex == ifindex) {
      if (NULL == neighbor_interface_list) {
        i5Dm1905NeighborFree(device, item);
      }
      else {
        for (i=0;i<length-5;i+=6) {
          if (memcmp(item->NeighborInterfaceId, &neighbor_interface_list[i], MAC_ADDR_LEN) == 0) {
            i5Dm1905NeighborFree(device, item);
          }
        }
      }
    }
    item = next;
  }
  i5DmTopologyFreeUnreachableDevices(TRUE);
}

/* Remove neighbor entry based on the local interface ID */
void i5DmFreeNeibhorsFromInterfaceId(i5_dm_device_type *pDevice, unsigned char *interface_id)
{
  i5_dm_1905_neighbor_type *item;
  i5_dm_1905_neighbor_type *next;

  item = (i5_dm_1905_neighbor_type *)pDevice->neighbor1905_list.ll.next;
  while (item != NULL) {
    next = item->ll.next;
    if (memcmp(item->LocalInterfaceId, interface_id, MAC_ADDR_LEN) == 0) {
      i5Trace("Removing Neighbor Entry: LcIf "I5_MAC_DELIM_FMT", NbAL "I5_MAC_DELIM_FMT
        " NbIf "I5_MAC_DELIM_FMT"",
        I5_MAC_PRM (item->LocalInterfaceId), I5_MAC_PRM (item->Ieee1905Id),
        I5_MAC_PRM(item->NeighborInterfaceId));
      i5Dm1905NeighborFree(pDevice, item);
    }
    item = next;
  }

  /* Safe to remove the unreachable device immediately as the backhaul connection is not present */
  i5DmTopologyFreeUnreachableDevices(FALSE);
}

void i5DmDeviceRemoveStaleNeighborsTimer(void *arg)
{
  i5_dm_device_type *pSelfDevice = i5DmGetSelfDevice();

  i5Trace("\n");
  i5Dm1905NeighborDone(pSelfDevice);
  i5Dm1905NeighborPending(pSelfDevice);
}

void i5DmInterfaceStatusSet(i5_dm_device_type *device, unsigned char * interfaceId, int ifindex,
  unsigned int status)
{
  i5_dm_interface_type *interface;

  if (device == NULL) {
    return;
  }

  i5Trace(I5_MAC_FMT " %d %s \n", I5_MAC_PRM(device->DeviceId), ifindex,
    (status==IF_OPER_DOWN) ? "DOWN" : ((status==IF_OPER_UP) ? "UP" : "OTHER") );

  if ((interface = i5DmInterfaceFind(device, interfaceId)) != NULL) {
    interface->Status = status;
  }
  if (IF_OPER_DOWN == status) {
    i5DmDeviceFreeUnreachableNeighbors(device, ifindex, NULL, 0);
  }
}

int i5DmCtlSizeGet( void )
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
#ifdef MULTIAP
  i5_dm_interface_type *pinterface;
  i5_dm_bss_type *bss;
#endif /* MULTIAP */
  int msgSize;

  msgSize = sizeof(i5_dm_network_topology_type);
  while (device != NULL) {
    msgSize += sizeof(i5_dm_device_type);
    msgSize += sizeof(i5_dm_interface_type) * device->InterfaceNumberOfEntries;
#ifdef MULTIAP
    pinterface = device->interface_list.ll.next;
    while (pinterface != NULL) {
      msgSize += sizeof(i5_dm_bss_type) * pinterface->BSSNumberOfEntries;
      bss = pinterface->bss_list.ll.next;
      while (bss != NULL) {
        msgSize += sizeof(i5_dm_clients_type) * bss->ClientsNumberOfEntries;
        bss = bss->ll.next;
      }
      pinterface = pinterface->ll.next;
    }
#endif /* MULTIAP */
    msgSize += sizeof(i5_dm_legacy_neighbor_type) * device->LegacyNeighborNumberOfEntries;
    msgSize += sizeof(i5_dm_1905_neighbor_type) * device->Ieee1905NeighborNumberOfEntries;
    msgSize += sizeof(i5_dm_bridging_tuple_info_type) * device->BridgingTuplesNumberOfEntries;
    device = device->ll.next;
  }

  return msgSize;
}

void i5DmCtlAlMacRetrieve(char *pMsgBuf)
{
  eacopy(i5_config.i5_mac_address, pMsgBuf);
}

void i5DmCtlRetrieve(char *pMsgBuf)
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;

  memcpy(pMsgBuf, &i5_dm_network_topology, sizeof(i5_dm_network_topology_type));
  pMsgBuf += sizeof(i5_dm_network_topology_type);

  device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  while (device != NULL) {
    i5_dm_interface_type *interface;
    i5_dm_1905_neighbor_type *neighbor;
    i5_dm_legacy_neighbor_type *legacy;
    i5_dm_bridging_tuple_info_type *bridging;
#ifdef MULTIAP
    i5_dm_bss_type *bss;
    i5_dm_clients_type *clients;
#endif /* MULTIAP */

    memcpy(pMsgBuf, device, sizeof(i5_dm_device_type));
    pMsgBuf += sizeof(i5_dm_device_type);

    interface = (i5_dm_interface_type *)device->interface_list.ll.next;
    while (interface != NULL) {
      memcpy(pMsgBuf, interface, sizeof(i5_dm_interface_type));
      pMsgBuf += sizeof(i5_dm_interface_type);

#ifdef MULTIAP
      /* Add all the BSS */
      bss = (i5_dm_bss_type*)interface->bss_list.ll.next;
      while (bss != NULL) {
        memcpy(pMsgBuf, bss, sizeof(i5_dm_bss_type));
        pMsgBuf += sizeof(i5_dm_bss_type);

        /* Add all the clients */
        clients = (i5_dm_clients_type*)bss->client_list.ll.next;
        while (clients != NULL) {
          memcpy(pMsgBuf, clients, sizeof(i5_dm_clients_type));
          pMsgBuf += sizeof(i5_dm_clients_type);
          clients = clients->ll.next;
        }
        bss = bss->ll.next;
      }
#endif /* MULTIAP */
      interface = interface->ll.next;
    }

    legacy = (i5_dm_legacy_neighbor_type *)device->legacy_list.ll.next;
    while (legacy != NULL) {
      memcpy(pMsgBuf, legacy, sizeof(i5_dm_legacy_neighbor_type));
      pMsgBuf += sizeof(i5_dm_legacy_neighbor_type);
      legacy = legacy->ll.next;
    }

    neighbor = (i5_dm_1905_neighbor_type *)device->neighbor1905_list.ll.next;
    while (neighbor != NULL) {
      memcpy(pMsgBuf, neighbor, sizeof(i5_dm_1905_neighbor_type));
      pMsgBuf += sizeof(i5_dm_1905_neighbor_type);
      neighbor = neighbor->ll.next;
    }

    bridging = (i5_dm_bridging_tuple_info_type *)device->bridging_tuple_list.ll.next;
    while (bridging != NULL) {
      memcpy(pMsgBuf, bridging, sizeof(i5_dm_bridging_tuple_info_type));
      pMsgBuf += sizeof(i5_dm_bridging_tuple_info_type);
      bridging = bridging->ll.next;
    }

    device = device->ll.next;
  }
}

void i5DmSetFriendlyName(const char * name)
{
    i5_dm_device_type *device;
    device = i5DmGetSelfDevice();
    if (device == NULL) {
        // can't find myself...
        i5TraceError("Self not found!\n");
        return;
    }
    snprintf(device->friendlyName, I5_DEVICE_FRIENDLY_NAME_LEN, "%s", name);
}

void i5DmDeinit(void)
{
  /* Free GTK */
  if ( i5_dm_network_topology.gtk ) {
    free(i5_dm_network_topology.gtk);
    i5_dm_network_topology.gtk = 0;
    i5_dm_network_topology.gtk_len = 0;
  }
  if ( i5_dm_network_topology.pLinkMetricTimer ) {
    i5TimerFree(i5_dm_network_topology.pLinkMetricTimer);
  }
  if (i5_dm_network_topology.pPerAPLinkMetricTimer) {
    i5TimerFree(i5_dm_network_topology.pPerAPLinkMetricTimer);
  }
  if ( i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer ) {
    i5TimerFree(i5_dm_network_topology.linkMetricAuto.dmLinkMetricTimer);
  }
  while ( i5_dm_network_topology.device_list.ll.next ) {
    i5DmDeviceFree(i5_dm_network_topology.device_list.ll.next);
  }
}

i5_wsc_m2_type *i5DmM2New(unsigned char *m2, unsigned int m2_len)
{
  i5_wsc_m2_type *newM2 = (i5_wsc_m2_type *)malloc(sizeof(i5_wsc_m2_type));

  if (NULL != newM2) {
    bzero(newM2, sizeof(*newM2));
    i5LlItemAppend(&i5_config, &i5_config.m2_list, newM2);
    newM2->m2 = m2;
    newM2->m2_len = m2_len;
    i5_config.m2_count++;
  }
  return newM2;
}

static void i5DmM2Free(i5_wsc_m2_type *m2_item)
{
  free(m2_item->m2);
  i5LlItemFree(&i5_config.m2_list, m2_item);
}

void i5DmM2ListFree()
{
  while (i5_config.m2_list.ll.next != NULL) {
    i5DmM2Free(i5_config.m2_list.ll.next);
  }
  i5_config.m2_count = 0;
}

void i5DmM1StoredDataReset()
{
  if (i5_config.stored_m1_data.m1 != NULL) {
    free(i5_config.stored_m1_data.m1);
    i5_config.stored_m1_data.m1 = NULL;
  }
  bzero(&i5_config.stored_m1_data, sizeof(i5_config.stored_m1_data));
}

int i5DmInit(unsigned int supServiceFlag, int isRegistrar, unsigned char device_mode)
{
  /* create local device */
  i5_dm_device_type *pdevice = i5DmDeviceNew(i5_config.i5_mac_address, I5_MESSAGE_VERSION, i5_config.friendlyName);

  if (NULL == pdevice) {
    return -1;
  }

  pdevice->flags |= I5_CONFIG_FLAG_VNDR_BROADCOM;

#ifdef MULTIAP
  /* Supported Service Flag */
  if (I5_IS_MULTIAP_CONTROLLER(supServiceFlag)) {
    pdevice->flags |= I5_CONFIG_FLAG_CONTROLLER;
    i5_config.flags |= I5_CONFIG_FLAG_CONTROLLER_FOUND;
    i5_dm_network_topology.currentControllerDevice = pdevice;
  }
  if (I5_IS_MULTIAP_AGENT(supServiceFlag)) {
    pdevice->flags |= I5_CONFIG_FLAG_AGENT;

    /* If the controller is also running on the same device, then set the controller agent flag */
    if (I5_IS_MULTIAP_CONTROLLER(device_mode)) {
      pdevice->flags |= I5_CONFIG_FLAG_CTRLAGENT;
    }
  }
#endif /* MULTIAP */
  if (isRegistrar) {
    pdevice->flags |= I5_CONFIG_FLAG_REGISTRAR;
  }
  /* Remove new channels from RC channel map data for certification
   * because testbeds are not supporting it
   */
  if (I5_IS_MAP_CERT(i5_config.flags) ||
    strtol(nvram_safe_get("map_skip_unii4_channels"), NULL, 0)) {
    i5DmRemoveNewChannelsFromRCChannelMap();
  }
  i5DmValidateLinkMetricInterval();
  i5DmConfigureDeviceWatchdogTimer();

  return 0;
}

#ifdef MULTIAP

/* Count the number of agents in the network */
unsigned int i5DmCountNumOfAgents()
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  unsigned int count = 0;

  for (; device; device = device->ll.next) {
    if (I5_IS_MULTIAP_AGENT(device->flags)) {
      count++;
    }
  }

  return count;
}

/* Count the number of BSS in the network based on mapFlags. But If the device pointer is provided
 * then count only for that device
 */
unsigned int i5DmCountNumOfBSS(i5_dm_device_type *pDevice, unsigned char mapFlags)
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  i5_dm_interface_type *ifr;
  i5_dm_bss_type *bss;
  unsigned int count = 0;

  foreach_i5glist_item(device, i5_dm_device_type, i5_dm_network_topology.device_list) {
    if (!I5_IS_MULTIAP_AGENT(device->flags)) {
      continue;
    }

    /* If the device pointer is provided then count only for that device */
    if (pDevice && (device != pDevice)) {
      continue;
    }

    foreach_i5glist_item(ifr, i5_dm_interface_type, device->interface_list) {
      foreach_i5glist_item(bss, i5_dm_bss_type, ifr->bss_list) {
        if (bss->mapFlags & mapFlags) {
          count++;
        }
      }
    }
  }

  return count;
}

/* Count the number of bSTA interfaces on a device */
unsigned int i5DmCountNumOfbSTAInterfaces(i5_dm_device_type *pDevice)
{
  i5_dm_interface_type *i5_iter_ifr;
  unsigned int num_bsta_interfaces = 0;

  /* Count the number of bSTA interfaces */
  foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, pDevice->interface_list) {
    if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
      continue;
    }
    num_bsta_interfaces++;
  }

  return num_bsta_interfaces;
}

/* Find the BSS in a Interface */
i5_dm_bss_type *i5DmFindBSSFromInterface(i5_dm_interface_type *pdmif, unsigned char *bssid)
{
  i5_dm_bss_type *item;

  if (!pdmif || !bssid) {
    i5TraceError("i5DmFindBSSFromInterface: NULL parameter - pdmif=%p bssid=%p\n",
      pdmif, bssid);
    return NULL;
  }

  /* Use the standard foreach macro for consistency and safety */
  foreach_i5glist_item(item, i5_dm_bss_type, pdmif->bss_list) {
    /* Use eacmp for MAC address comparison (same as other functions) */
    if (eacmp(item->BSSID, bssid) == 0) {
      return item;
    }
  }

  return NULL;
}

/* Find the BSS in a Interface from bss index */
i5_dm_bss_type *i5DmFindBSSFromInterfaceForBSSIdx(i5_dm_interface_type *pdmif, char bssidx)
{
  i5_dm_bss_type *pdmbss;

  foreach_i5glist_item(pdmbss, i5_dm_bss_type, pdmif->bss_list) {
    if (pdmbss->bssidx == bssidx) {
      return pdmbss;
    }
  }

  return NULL;
}

/* Find the AP MLD in a Interface */
i5_dm_bss_type *i5DmFindAPMLDFromInterface(i5_dm_interface_type *pdmif, unsigned char *mld_addr)
{
  i5_dm_bss_type *pdmbss = (i5_dm_bss_type *)pdmif->bss_list.ll.next;

  foreach_i5glist_item(pdmbss, i5_dm_bss_type, pdmif->bss_list) {
    if (eacmp(pdmbss->mld_addr, mld_addr) == 0) {
      break;
    }
  }

  return pdmbss;
}

/* Find the BSS in a Interface with matching ifname */
i5_dm_bss_type *i5DmGetBSSMatchingIfnameFromInterface(i5_dm_interface_type *pdmif,
	const char *ifname)
{
  i5_dm_bss_type *item = (i5_dm_bss_type *)pdmif->bss_list.ll.next;

  while ((item != NULL) && (strcmp(item->ifname, ifname))) {
    item = item->ll.next;
  }

  return item;
}

/* Find the BSS with matching SSID in the Interface */
i5_dm_bss_type *i5DmFindBSSMatchingSSIDFromInterface(i5_dm_interface_type *pdmif,
  ieee1905_ssid_type *ssid)
{
  i5_dm_bss_type *pdmbss;

  pdmbss = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
  while (pdmbss != NULL) {
    if (I5_SSIDS_MATCH(pdmbss->ssid, *ssid)) {
      return pdmbss;
    }
    pdmbss = pdmbss->ll.next;
  }
  return NULL;
}

/* Find the BSS with matching SSID in the device */
i5_dm_bss_type *i5DmFindBSSMatchingSSIDFromDevice(i5_dm_device_type *pdmdev,
  ieee1905_ssid_type *ssid)
{
  i5_dm_interface_type *pdmif = (i5_dm_interface_type *)pdmdev->interface_list.ll.next;
  i5_dm_bss_type *pdmbss = NULL;

  while (pdmif != NULL) {
    pdmbss = i5DmFindBSSMatchingSSIDFromInterface(pdmif, ssid);
    if (pdmbss != NULL) {
      break;
    }
    pdmif = pdmif->ll.next;
  }

  return pdmbss;
}

/* Find the BSS from all the device in the network */
i5_dm_bss_type *i5DmFindBSSFromNetwork(unsigned char *bssid)
{
  i5_dm_device_type *device = (i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;
  i5_dm_bss_type *pdmbss = NULL;

  while (device != NULL) {
    if ((pdmbss = i5DmFindBSSFromDevice(device, bssid)) != NULL) {
      break;
    }
    device = device->ll.next;
  }

  return pdmbss;
}

/* Find the APMLD from all the device in the network */
i5_dm_bss_type *i5DmFindAPMLDFromNetwork(unsigned char *mld_addr, int8 link_id)
{
  i5_dm_device_type *device;
  i5_dm_bss_type *pdmbss = NULL;

  foreach_i5glist_item(device, i5_dm_device_type, i5_dm_network_topology.device_list) {
    if ((pdmbss = i5DmFindAPMLDFromDevice(device, mld_addr, link_id)) != NULL) {
      break;
    }
  }

  return pdmbss;
}

/* Find the BSS in a device */
i5_dm_bss_type *i5DmFindBSSFromDevice(i5_dm_device_type *pdmdev, unsigned char *bssid)
{
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss = NULL;

  /* Validate input parameters */
  if (!pdmdev || !bssid) {
    i5TraceError("i5DmFindBSSFromDevice: NULL parameter - pdmdev=%p bssid=%p\n",
      pdmdev, bssid);
    return NULL;
  }

  /* For all the interfaces in this devices */
  pdmif = (i5_dm_interface_type *)pdmdev->interface_list.ll.next;
  while (pdmif != NULL) {
    if ((pdmbss = i5DmFindBSSFromInterface(pdmif, bssid)) != NULL) {
      break;
    }
    pdmif = pdmif->ll.next;
  }

  return pdmbss;
}

/* Find duplicate mac in a device */
const char *i5DmFindMacFromDevice(i5_dm_device_type *pdmdev, unsigned char *mac)
{
  i5_dm_interface_type *pdmif;
  /* For all the interfaces in this devices */
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdmdev->interface_list) {
    if (eacmp(pdmif->InterfaceId, mac) == 0) {
      if (I5_IS_IFR_WIRELESS(pdmif->flags)) {
        return "Radio";
      } else {
        return "Ethernet";
      }
    }
    if (i5DmFindBSSFromInterface(pdmif, mac) != NULL) {
      return "BSS";
    }
  }

  return NULL;
}

/* Find the AP MLD in a device. If the link_id is not -1, then it will find the AP MLD for a
 * particular link
 */
i5_dm_bss_type *i5DmFindAPMLDFromDevice(i5_dm_device_type *pdmdev, unsigned char *mld_addr,
  int8 link_id)
{
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss = NULL;

  /* For all the interfaces in this devices */
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdmdev->interface_list) {

    /* If the link_id is provided(not -1), then find the AP MLD for a particular link */
    if ((link_id != -1) && (pdmif->link_id != link_id)) {
      continue;
    }

    if ((pdmbss = i5DmFindAPMLDFromInterface(pdmif, mld_addr)) != NULL) {
      break;
    }
  }

  return pdmbss;
}

/* Find MLD interface in a device using link ID */
i5_dm_interface_type *i5DmFindMLDInterfaceFromLinkID(i5_dm_device_type *pdmdev, int8 link_id)
{
  i5_dm_interface_type *pdmif;

  if (!pdmdev || link_id < 0) {
    return NULL;
  }
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdmdev->interface_list) {
    if (pdmif->link_id == link_id) {
      return pdmif;
    }
  }
  return NULL;
}

/* Find the Client in a BSS */
i5_dm_clients_type *i5DmFindClientInBSS(i5_dm_bss_type *pdmbss, unsigned char *mac)
{
  i5_dm_clients_type *item = (i5_dm_clients_type *)pdmbss->client_list.ll.next;

  while ((item != NULL) && (memcmp(item->mac, mac, MAC_ADDR_LEN))) {
    item = item->ll.next;
  }

  return item;
}

/* Find the Client in a Topology */
i5_dm_clients_type *i5DmFindClientInTopology(unsigned char *mac)
{
  i5_glbl_clients_t *glbl_client;
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_dm_network_topology.g_clients) {

    if (!eacmp(glbl_client->pdmclient->mac, mac)) {
     return glbl_client->pdmclient;
    }

    if (!I5_CLIENT_IS_ANY_MLO(glbl_client->pdmclient)) {
      continue;
    }

    affiliated_sta = i5DmFindAffiliatedSTAMACInSTAMLDConfig(glbl_client->pdmclient->mld_conf,
      mac);
    if (affiliated_sta) {
      return glbl_client->pdmclient;
    }
  }

  return NULL;
}

/* Find the Upstream Interface of a Client in Topology */
i5_dm_interface_type *i5DmFindUpstreamIFROfClientInTopology(unsigned char *sta_mac,
  unsigned char sta_ifr_band)
{
  i5_dm_clients_type *i5_bsta = NULL;
  i5_dm_interface_type *i5_parent_ifr = NULL, *i5_upstream_ifr = NULL;;
  i5_dm_device_type *i5_parent_dev = NULL;

  /* Find bSTA in Topology */
  i5_bsta = i5DmFindClientInTopology(sta_mac);
  if (!i5_bsta) {
    i5TraceError("STA " I5_MAC_FMT " Not Found in Topology\n",
      I5_MAC_PRM(sta_mac));
    goto end;
  }

  /* Find Parent IFR & Device */
  i5_parent_ifr = I5_IFR_FROM_CLIENT(i5_bsta);
  i5_parent_dev = I5_DEV_FROM_CLIENT(i5_bsta);

  /* Get Upstream AP Interface for Non-MLO STA */
  if (!I5_CLIENT_IS_ANY_MLO(i5_bsta)) {

    /* Upstream AP Interface = Parent IFR, Return Parent IFR */
    i5_upstream_ifr = i5_parent_ifr;
    goto end;

  /* Get Upstream AP Interface for MLO STA */
  } else {

    /* If Affiliated STA's band is matching to Parent IFR band */
    if ((i5_parent_ifr->band & sta_ifr_band)) {

      /* Upstream AP Interface = Parent IFR, Return Parent IFR */
      i5_upstream_ifr = i5_parent_ifr;
      goto end;

    /* If Affiliated STA's band is NOT matching to Parent IFR band */
    } else {

      /* Find Upstream AP Interface, Return it if Valid, else Return NULL */
      i5_upstream_ifr = i5DmFindInterfaceFromBand(i5_parent_dev, sta_ifr_band);
      if (!i5_upstream_ifr) {
        i5TraceError("Upstream IFR for STA " I5_MAC_FMT " Not Found in Topology\n",
          I5_MAC_PRM(sta_mac));
        goto end;
      }
    }
  }

end:
  return i5_upstream_ifr;
}

/* Find the Client's new entry in Topology when client roamed and added to new device
 * while it's removal from old device is in progress. This case can happen when out of order
 * topology change notifications are received; add to new device came before removal from old
 * device
 */
i5_dm_clients_type *i5DmFindClientNewEntryInTopology(i5_dm_clients_type* client)
{
  i5_glbl_clients_t *glbl_client;

  foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_dm_network_topology.g_clients) {
    if((glbl_client->pdmclient != client) &&
      !eacmp(glbl_client->pdmclient->mac, client->mac)) {
      return glbl_client->pdmclient;
    }
  }
  return NULL;
}
/* Find the Client in a Device */
i5_dm_clients_type *i5DmFindClientInDevice(i5_dm_device_type *pdmdev, unsigned char *mac,
  i5_sta_mld_affiliated_sta_conf_t **out_affiliated_sta)
{
  i5_glbl_clients_t *glbl_client;
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  if (out_affiliated_sta) {
    *out_affiliated_sta = NULL;
  }

  foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_dm_network_topology.g_clients) {

    if (I5_DEV_FROM_CLIENT(glbl_client->pdmclient) != pdmdev) {
      continue;
    }

    if (!eacmp(glbl_client->pdmclient->mac, mac)) {
      /* One of the affiliated STA MAC and MLD address can be same. If the out_affiliated_sta is not
       * NULL, caller is expecting affiliated STA, then find the affiliated STA from list
       */
      if (out_affiliated_sta && I5_CLIENT_IS_ANY_MLO(glbl_client->pdmclient)) {
        *out_affiliated_sta = i5DmFindAffiliatedSTAMACInSTAMLDConfig(
          glbl_client->pdmclient->mld_conf, mac);
      }
      return glbl_client->pdmclient;
    }

    if (!I5_CLIENT_IS_ANY_MLO(glbl_client->pdmclient)) {
      continue;
    }

    affiliated_sta = i5DmFindAffiliatedSTAMACInSTAMLDConfig(glbl_client->pdmclient->mld_conf,
      mac);
    if (affiliated_sta) {
      if (out_affiliated_sta) {
        *out_affiliated_sta = affiliated_sta;
      }
      return glbl_client->pdmclient;
    }
  }

  return NULL;
}

/* Find the Client in a Interface */
i5_dm_clients_type *i5DmFindClientInInterface(i5_dm_interface_type *pdmif, unsigned char *mac)
{
  i5_dm_bss_type *item = (i5_dm_bss_type *)pdmif->bss_list.ll.next;
  i5_dm_clients_type *pdmclient = NULL;

  while (item != NULL) {
    if ((pdmclient = i5DmFindClientInBSS(item, mac)) != NULL) {
      break;
    }
    item = item->ll.next;
  }

  return pdmclient;
}

/* Find a Bachahul BSS in a Device */
i5_dm_bss_type *i5DmFindBHBSSInDevice(i5_dm_device_type *pdmdev)
{
	i5_dm_interface_type *i5_iter_ifr;
	i5_dm_bss_type *i5_iter_bss;

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, pdmdev->interface_list) {
		foreach_i5glist_item(i5_iter_bss, i5_dm_bss_type, i5_iter_ifr->bss_list) {
			if (I5_IS_BSS_BACKHAUL(i5_iter_bss->mapFlags)) {
				return i5_iter_bss;
			}
		}
	}
	return NULL;
}

/* Create New BSS */
i5_dm_bss_type *i5DmBSSNew(i5_dm_interface_type *parent, char *ifname, unsigned char *bssid,
  unsigned char *ssid, unsigned char ssid_len, unsigned char mapFlags, unsigned char *mld_addr)
{
  i5_dm_bss_type *newBSS = (i5_dm_bss_type *)malloc(sizeof(i5_dm_bss_type));
  ieee1905_client_bssinfo_type *bss_table;
  i5_dm_device_type *pdevice = I5LL_PARENT(parent);

  i5Trace("New BSS " I5_MAC_FMT "\n", I5_MAC_PRM(bssid));
  if (NULL != newBSS) {
    bzero(newBSS, sizeof(*newBSS));
    i5LlItemAdd(parent, &parent->bss_list, newBSS);
    ++parent->BSSNumberOfEntries;
    if (ifname != NULL) {
      I5STRNCPY(newBSS->ifname, ifname, sizeof(newBSS->ifname));
    }
    eacopy(bssid, newBSS->BSSID);
    I5STRNCPY((char*)newBSS->ssid.SSID, (char*)ssid, sizeof(newBSS->ssid.SSID));
    newBSS->ssid.SSID_len = ssid_len;
    /* Include bit for the Estimated Service Parameters Information field for AC=BE. */
    newBSS->APMetric.include_bit_esp |= IEEE1905_INCL_BIT_ESP_BE;
    /* Initialize to 1 to make it allow the association to this BSS */
    newBSS->assoc_allowance_status = 1;
    newBSS->mld_unit = I5_INVALID_MLD_UNIT;
    newBSS->prev_mld_unit = I5_INVALID_MLD_UNIT;

    /* If the STA associated to the self device, create the BSS info table with SSID and mapFlags
     * information. For the other BSS fill the mapFlags from BSS info table based on the SSID
     */
    if (i5DmDeviceIsSelf(pdevice->DeviceId)) {
      i5Trace("Self New BSSID["I5_MAC_DELIM_FMT"] SSID[%s] mapFlags %x\n", I5_MAC_PRM(bssid),
        ssid, mapFlags);
      i5DmAddSSIDToBSSTable(&newBSS->ssid, mapFlags);
      newBSS->mapFlags = mapFlags;
      if (mld_addr) {
        eacopy(mld_addr, newBSS->mld_addr);
      }
      pdevice->hasChanged++;
    } else {
      bss_table = i5DmFindSSIDInBSSTable(&newBSS->ssid);
      if (bss_table) {
        newBSS->mapFlags = bss_table->map_flag;
        parent->mapFlags |= newBSS->mapFlags;
	if (IS_MAP_BSSINFO_CONFIG_STEER_DISABLED(bss_table->flags)) {
	  newBSS->flags |= I5_BSS_FLAG_CONFIG_STEER_DISABLED;
	}
        i5Trace("New BSSID["I5_MAC_DELIM_FMT"] SSID[%s] mapFlags %x ifrmapFlags %x flags %x\n",
          I5_MAC_PRM(bssid), ssid, newBSS->mapFlags, parent->mapFlags, newBSS->flags);
      }
    }
    newBSS->flags |= I5_BSS_FLAG_QUERY_STATE; /* Set the state to done */

    if (I5_IS_BSS_BACKHAUL(newBSS->mapFlags)) {
      pdevice->flags |= I5_CONFIG_FLAG_HAS_BH_BSS;
    }

#ifdef MULTIAP
    if (i5_config.cbs.bss_init) {
      i5_config.cbs.bss_init(newBSS);
    }
#endif /* MULTIAP */
  }
  return newBSS;
}

/* Remove BBS from the interface */
int i5DmBSSFree(i5_dm_interface_type *parent, i5_dm_bss_type *bss)
{
  i5_dm_device_type *pdevice;
  bool isSelfDevice;

  pdevice = I5LL_PARENT(parent);
  isSelfDevice = (i5DmGetSelfDevice() == pdevice) ? TRUE : FALSE;

  /* First Free all the Clients */
  while (bss->client_list.ll.next != NULL) {
    i5DmClientFree(bss, bss->client_list.ll.next);
  }

  /* If the EBTABLE rule is created for a BSS. remove it */
  if (bss->flags & I5_BSS_FLAG_EBTABLE_RULE) {
    i5GlueRemoveTSBSSRules(bss->ifname);
    bss->flags &= ~I5_BSS_FLAG_EBTABLE_RULE;
  }

  /* Make the forced inactive main also NULL if it is pointing to this BSS */
  if (I5_IS_MULTIAP_AGENT(i5_config.flags) && isSelfDevice) {
    i5_frcd_inact_main_t *frcd_inact_main;

    foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
      i5_dm_network_topology.frcd_inact_main) {
      if (frcd_inact_main->alt_bss == bss) {
        frcd_inact_main->alt_bss = NULL;
        break;
      }
    }
  }

#ifdef MULTIAP
  if (i5_config.cbs.bss_deinit) {
    i5_config.cbs.bss_deinit(bss);
  }
#endif /* MULTIAP */

  if (i5LlItemFree(&parent->bss_list, bss) == 0) {

    --parent->BSSNumberOfEntries;

    /* Modify the hasChanged in self device */
    if ( isSelfDevice ) {
      pdevice->hasChanged++;
    }
    return 0;
  }

  return -1;
}

/* Add client to global list */
static i5_glbl_clients_t *i5DmAddToGlbalClientsList(i5_dm_clients_type *newClient)
{
  i5_glbl_clients_t *glbl_client;

  glbl_client = (i5_glbl_clients_t *)calloc(1, sizeof(i5_glbl_clients_t));
  if (!glbl_client) {
    return NULL;
  }

  glbl_client->pdmclient = newClient;
  ieee1905_glist_append(&i5_dm_network_topology.g_clients, (dll_t*)glbl_client);

  return glbl_client;
}

/* Create New Client */
i5_dm_clients_type *i5DmClientNew(i5_dm_bss_type *parent, unsigned char *mac,
  struct timeval assoc_tm, i5_assoc_disassoc_fn_arg_t *args)
{
  i5_dm_clients_type *newClient = (i5_dm_clients_type *)malloc(sizeof(i5_dm_clients_type));

  i5Trace("New STA " I5_MAC_FMT "\n", I5_MAC_PRM(mac));
  if (NULL != newClient) {
    bzero(newClient, sizeof(*newClient));
    i5LlItemAdd(parent, &parent->client_list, newClient);
    ++parent->ClientsNumberOfEntries;
    eacopy(mac, newClient->mac);
    newClient->assoc_tm = assoc_tm;

    (void)i5DmAddToGlbalClientsList(newClient);

    if (i5DmIsSTABackhaulSTA(parent, newClient)) {
      /* This flag is same as IEEE1905_MAP_FLAG_STA */
      newClient->flags |= I5_CLIENT_FLAG_BSTA;
    }

    if (I5_IS_AS_FLG_MLO(args->flags) || I5_IS_AS_FLG_PSEUDO_MLO(args->flags)) {
      newClient->mld_conf = (i5_sta_mld_conf_t*)calloc(1, sizeof(*(newClient->mld_conf)));
      if (!newClient->mld_conf) {
        i5TraceDirPrint("Malloc Failed for Associated STA MLD Configuration\n");
        return NULL;
      }

      if (I5_IS_AS_FLG_MLO(args->flags)) {
        newClient->flags |= I5_CLIENT_FLAG_MLO;
      } else {
        newClient->flags |= I5_CLIENT_FLAG_PSEUDO_MLO;
      }
      eacopy(mac, newClient->sta_mld);
      newClient->mld_conf->mld_mode = I5_MLD_MODE_STR;
      ieee1905_glist_init(&newClient->mld_conf->affiliated_stas);
    }
#ifdef MULTIAP
    if (i5_config.cbs.client_init) {
      i5_config.cbs.client_init(newClient);
    }
#endif /* MULTIAP */
  }
  return newClient;
}

/* Remove client from global list */
static void i5DmRemoveFromGlbalClientsList(i5_dm_clients_type *client)
{
  i5_glbl_clients_t *glbl_client;

  /* Traverse through global client list */
  foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_dm_network_topology.g_clients) {

    if (glbl_client->pdmclient != client) {
      continue;
    }

    ieee1905_glist_delete(&i5_dm_network_topology.g_clients, (dll_t*)glbl_client);
    free(glbl_client);
    break;
  }
}

/* Remove STA from the BSS */
int i5DmClientFree(i5_dm_bss_type *parent, i5_dm_clients_type *client)
{
  if (client->assoc_frame) {
    free(client->assoc_frame);
    client->assoc_frame = NULL;
  }

#ifdef MULTIAP
  if (i5_config.cbs.client_deinit) {
    i5_config.cbs.client_deinit(client);
  }
#endif /* MULTIAP */

  if (client->mld_conf) {
    i5DmGlistCleanup(&client->mld_conf->affiliated_stas);
    free(client->mld_conf);
  }

  i5DmRemoveFromGlbalClientsList(client);

  if (i5LlItemFree(&parent->client_list, client) == 0) {
    --parent->ClientsNumberOfEntries;

    /* No need to updated hasChanged variable as we have already sent topology notification */

    return 0;
  }

  return -1;
}

/* Add the BSS and update the SSID */
int i5DmBSSUpdate(i5_dm_device_type *pdevice, unsigned char *interface_id, unsigned char *bssid,
  ieee1905_ssid_type *ssid, uint8 caps)
{
  i5_dm_interface_type *pinterface;
  i5_dm_bss_type *pdmbss;
  unsigned char map_flags, bss_flags;
  int old_bss_count = 0;

  i5Trace("Device : " I5_MAC_DELIM_FMT " Interface : " I5_MAC_DELIM_FMT " "
    "BSSID " I5_MAC_DELIM_FMT " caps 0x%x\n",
    I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(interface_id), I5_MAC_PRM(bssid), caps);

  /* First check if the interface exist. If not, it could be because the RUID
   * and interface mac are different.
   * According to spec, device information TLV should have all the operational
   * BSS as interfaces. So find an interface with bssid and create another interface
   * by copying the information from it and using RUID as interface mac
   */
  if ((pinterface = i5DmInterfaceFind(pdevice, interface_id)) == NULL) {
    if ((pinterface = i5DmInterfaceFind(pdevice, bssid)) == NULL) {
      i5TraceError("In Device " I5_MAC_DELIM_FMT " BSS "I5_MAC_DELIM_FMT" not found in interface list\n",
        I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(bssid));
      return -1;
    } else {
      pinterface = i5DmInterfaceUpdate(pdevice, interface_id, I5_MESSAGE_VERSION,
        pinterface->MediaType,
        pinterface->MediaSpecificInfo, pinterface->MediaSpecificInfoSize, NULL, NULL, 0);
      if (pinterface == NULL) {
        i5TraceError("In Device " I5_MAC_DELIM_FMT " Interface "I5_MAC_DELIM_FMT" not found\n",
          I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(interface_id));
        return -1;
      }
    }
  }

  /* Here the interface can be in pending state if the RUID comes only in AP Operational BSS TLV but
   * not in Device Information TLV.
   * example: Let's say one RUID comes only in AP Operational BSS TLV. When we get first topology
   * response we add the interface from function i5DmBSSUpdate->i5DmInterfaceUpdate. Next time when
   * topology response comes, we set all interface to pending(using i5DmInterfacePending) and all
   * the interfaces except the RUID one will be set to Done from
   * i5TlvDeviceInformationTypeExtract->i5DmInterfaceUpdate but the RUID one will still be in
   * pending state. So, setting the state to i5DmStateDone from here.
   */
  pinterface->state = i5DmStateDone;

  pinterface->flags |= I5_FLAG_IFR_WIRELESS;
  pinterface->flags |= I5_FLAG_IFR_MAIN_WIRELESS;
  old_bss_count = pinterface->BSSNumberOfEntries;

  /* If BSS already exists, dont create */
  if ((pdmbss = i5DmFindBSSFromInterface(pinterface, bssid)) != NULL) {
    pdmbss->flags |= I5_BSS_FLAG_QUERY_STATE; /* Set the state to done */
    memcpy(&pdmbss->ssid, ssid, sizeof(pdmbss->ssid));
    goto update_flags;
  }

  /* Create New BSS */
  if ((pdmbss = i5DmBSSNew(pinterface, NULL, bssid, ssid->SSID, ssid->SSID_len, 0, NULL)) == NULL) {
    i5TraceError("In Device " I5_MAC_DELIM_FMT " Interface "I5_MAC_DELIM_FMT" Failed to add BSS "
      I5_MAC_DELIM_FMT "\n",
      I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(interface_id), I5_MAC_PRM(bssid));
    return -1;
  }

    if (old_bss_count == 0) {
      if (i5_config.cbs.send_channel_select_req) {
        i5_config.cbs.send_channel_select_req(pdevice, interface_id);
      }
    }
update_flags:
  /* Update mapFlags and flags based on the bss caps received in bss configuration report */
  map_flags = bss_flags = 0;
  if (caps) {
    /* Clear the old values from mapFlags and flags for the bss */
    pdmbss->mapFlags &= ~(IEEE1905_MAP_FLAG_BACKHAUL | IEEE1905_MAP_FLAG_FRONTHAUL |
      IEEE1905_MAP_FLAG_PROF1_DISALLOWED | IEEE1905_MAP_FLAG_PROF2_DISALLOWED);
    pdmbss->flags &= ~(I5_BSS_FLAG_MBSSID_SET | I5_BSS_FLAG_TRANSMITTED_BSS);

    map_flags |= (isset(&caps, 7) ? IEEE1905_MAP_FLAG_BACKHAUL : 0);
    map_flags |= (isset(&caps, 6) ? IEEE1905_MAP_FLAG_FRONTHAUL : 0);
    map_flags |= (isset(&caps, 5) ? IEEE1905_MAP_FLAG_PROF1_DISALLOWED : 0);
    map_flags |= (isset(&caps, 4) ? IEEE1905_MAP_FLAG_PROF2_DISALLOWED : 0);
    bss_flags |= (isset(&caps, 3) ? I5_BSS_FLAG_MBSSID_SET : 0);
    bss_flags |= (isset(&caps, 2) ? I5_BSS_FLAG_TRANSMITTED_BSS : 0);
  }

  pdmbss->mapFlags |= map_flags;
  pdmbss->flags |= bss_flags;

  return 0;
}

/* Add the Client and update the time */
int i5DmClientUpdate(i5_message_type *pmsg, i5_dm_device_type *pdevice, unsigned char *bssid,
  unsigned char *mac, unsigned short time_elapsed)
{
  int rc = 0;
  i5_assoc_disassoc_fn_arg_t args = {0};

  i5Trace(" BSSID " I5_MAC_FMT " MAC " I5_MAC_FMT "\n", I5_MAC_PRM(bssid), I5_MAC_PRM(mac));

  args.time_elapsed = time_elapsed;
  (void)i5DmAssociateClient(pdevice, bssid, mac, &args);
  if (args.ret == IEEE1905_OK) {
    pdevice->hasChanged++;
  }

  if (args.ret == IEEE1905_STA_ALREADY_EXISTS) {
    rc = 0;
  }

  return rc;
}

/* Update the client capability */
void i5DmUpdateClientCapability(i5_dm_clients_type *pdmclient, unsigned char *assoc_frame,
  unsigned int assoc_frame_len)
{
  if (assoc_frame && (assoc_frame_len > 0)) {
    if (pdmclient->assoc_frame != NULL) {
      free(pdmclient->assoc_frame);
      pdmclient->assoc_frame = NULL;
      pdmclient->assoc_frame_len= 0;
    }

    if ((pdmclient->assoc_frame = (unsigned char *)malloc(assoc_frame_len)) == NULL) {
      printf("malloc error\n");
      return;
    }
    memcpy(pdmclient->assoc_frame, assoc_frame, assoc_frame_len);
    pdmclient->assoc_frame_len = assoc_frame_len;
  }
}

/* Remove duplicate sta entry from self device entry from assoclist */
int i5DmRemoveDuplicateStaFromSelfDevice(unsigned char *bssid, unsigned char *sta_mac,
  i5_dm_clients_type *pNewClient)
{
  i5_dm_interface_type *i5_ifr;
  i5_dm_bss_type *i5_bss;
  i5_dm_clients_type *i5_assoc_sta = NULL;
  i5_dm_device_type *sdev = i5DmGetSelfDevice();

  if (sdev == NULL) {
    return 0;
  }

  /* For each interface in the device */
  foreach_i5glist_item(i5_ifr, i5_dm_interface_type, sdev->interface_list) {
    /* For each BSS in the interface */
    foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
      i5_assoc_sta = i5DmFindClientInBSS(i5_bss,sta_mac);
      if (i5_assoc_sta == NULL) {
        continue;
      }

      if (timercmp(&(i5_assoc_sta->assoc_tm), &(pNewClient->assoc_tm), <)) {
        /* Remove and deauth duplicate sta entry from assoclist  */
        if (i5_config.cbs.remove_and_deauth_sta_entry) {
          i5_config.cbs.remove_and_deauth_sta_entry(i5_bss->ifname, i5_bss->BSSID, sta_mac);
        }
      }
    }
  }

  return 0;
}

/* Associate a client to device */
i5_dm_clients_type *i5DmAssociateClient(i5_dm_device_type *pdmdev, unsigned char *bssid,
  unsigned char *mac, i5_assoc_disassoc_fn_arg_t *args)
{
  i5_dm_bss_type *pdmbss;
  i5_dm_clients_type *pdmclient = NULL;
  i5_dm_interface_type *pdmifr, *iter_ifr;
  struct timeval assoc_tm;

  /* Find the BSS in the device */
  pdmbss = i5DmFindBSSFromDevice(pdmdev, bssid);
  if (pdmbss == NULL) {
    i5TraceError("BSS " I5_MAC_FMT "Not Found\n", I5_MAC_PRM(bssid));
    args->ret = IEEE1905_BSS_NOT_FOUND;
    goto end;
  }

  /* If the Client is there in the BSS dont add */
  if ((pdmclient = i5DmFindClientInBSS(pdmbss, mac)) != NULL) {
    pdmclient->flags |= I5_CLIENT_FLAG_QUERY_STATE; /* Set the state to done */
    i5DmUpdateClientCapability(pdmclient, args->assoc_frame, args->assoc_frame_len);
    args->ret = IEEE1905_STA_ALREADY_EXISTS;
    goto end;
  }

  /* If current interface is MLO and the STA is also MLO, then look for the client in
   * other radios. Assoc event for MLO client can come on both MAP and AAP.
  */
  pdmifr = I5LL_PARENT(pdmbss);
  if (I5_IS_AS_FLG_MLO(args->flags) && I5_IS_IFR_MLO_ENAB(pdmifr->flags)) {
    foreach_i5glist_item(iter_ifr, i5_dm_interface_type, pdmdev->interface_list) {
      if (!I5_IS_IFR_MLO_ENAB(pdmifr->flags)) {
        continue;
      }
      if (eacmp(iter_ifr->InterfaceId, pdmifr->InterfaceId) == 0) {
        continue;
      }

      if ((pdmclient = i5DmFindClientInInterface(iter_ifr, mac)) != NULL) {
        args->ret = IEEE1905_STA_ALREADY_EXISTS;
        goto end;
      }
    }
  }

  /* To get the assoc time get the current time and deduct the time elapsed */
  gettimeofday(&assoc_tm, NULL);
  assoc_tm.tv_sec -= args->time_elapsed;

  if ((pdmclient = i5DmClientNew(pdmbss, mac, assoc_tm, args)) == NULL) {
    i5TraceError("Failed to Add STA " I5_MAC_FMT "In BSS " I5_MAC_FMT "\n", I5_MAC_PRM(mac),
      I5_MAC_PRM(bssid));
    args->ret = IEEE1905_FAIL;
    goto end;
  }

  pdmclient->flags |= I5_CLIENT_FLAG_QUERY_STATE; /* Set the state to done */

  /* For the current device */
  i5DmUpdateClientCapability(pdmclient, args->assoc_frame, args->assoc_frame_len);

  i5TraceInfo("BSSID "I5_MAC_DELIM_FMT" MAC "I5_MAC_DELIM_FMT" Successfully added",
        I5_MAC_PRM(bssid), I5_MAC_PRM(mac));
  /* Send topology notification if the client newly joined */
  if (I5_IS_AS_FLG_NOTIFY(args->flags) && I5_IS_MULTIAP_AGENT(i5_config.flags) &&
    i5DmDeviceIsSelf(pdmdev->DeviceId)) {
    if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
      i5MessageTopologyNotificationSend(pdmbss->mld_addr, pdmclient->sta_mld, 1);
    } else {
      i5MessageTopologyNotificationSend(bssid, mac, 1);
    }
  }

  i5DmRemoveDuplicateStaFromSelfDevice(bssid, mac, pdmclient);

  args->ret = IEEE1905_OK;

end:
  return pdmclient;
}

/* Disassociate a client from device */
void i5DmDisAssociateClient(i5_dm_device_type *pdmdev, unsigned char *bssid, unsigned char *mac,
  i5_assoc_disassoc_fn_arg_t *args)
{
  i5_dm_bss_type *pdmbss;
  i5_dm_clients_type *pdmclient;
  bool is_bsta;

  /* Find the BSS in the device */
  pdmbss = i5DmFindBSSFromDevice(pdmdev, bssid);
  if (pdmbss == NULL) {
    i5TraceError("BSS " I5_MAC_FMT "Not Found\n", I5_MAC_PRM(bssid));
    args->ret = IEEE1905_BSS_NOT_FOUND;
    goto end;
  }

  /* If the client is not there return error */
  if ((pdmclient = i5DmFindClientInDevice(pdmdev, mac, NULL)) == NULL) {
    i5TraceError("STA " I5_MAC_FMT "In Device " I5_MAC_FMT "Not Found\n",
      I5_MAC_PRM(mac), I5_MAC_PRM(pdmdev->DeviceId));
    args->ret = IEEE1905_STA_NOT_FOUND;
    goto end;
  }

  /* For MLO client Disassoc event will come on MAP */
  if (I5_CLIENT_IS_MLO(pdmclient)) {
    pdmbss = I5LL_PARENT(pdmclient);
  } else {
    if ((pdmclient = i5DmFindClientInBSS(pdmbss, mac)) == NULL) {
      i5TraceError("non MLO STA " I5_MAC_FMT "In BSS " I5_MAC_FMT "Not Found\n",
        I5_MAC_PRM(mac), I5_MAC_PRM(pdmdev->DeviceId));
      args->ret = IEEE1905_STA_NOT_FOUND;
      goto end;
    }
  }

  i5TraceInfo("BSSID "I5_MAC_DELIM_FMT" MAC "I5_MAC_DELIM_FMT" Successfully Removed",
        I5_MAC_PRM(bssid), I5_MAC_PRM(mac));

  /* Send topology notification if the client is left BSS */
  if (I5_IS_AS_FLG_NOTIFY(args->flags) && i5DmDeviceIsSelf(pdmdev->DeviceId) &&
    I5_IS_MULTIAP_AGENT(i5_config.flags)) {
    i5_dm_device_type *pDeviceController = i5DmFindController();

    if (pDeviceController == NULL) {
      i5TraceError("In Device " I5_MAC_FMT " Controller not found\n",
        I5_MAC_PRM(i5_config.i5_mac_address));
    } else {
      i5MessageClientDisassociationStatsSend(pDeviceController, bssid, args->reason, pdmclient);
    }

    if (I5_CLIENT_IS_ANY_MLO(pdmclient)) {
      i5MessageTopologyNotificationSend(pdmbss->mld_addr, pdmclient->sta_mld, 0);
    } else {
      i5MessageTopologyNotificationSend(bssid, mac, 0);
    }
  }

  /* Check if STA is a Backhaul STA */
  is_bsta = I5_CLIENT_IS_BSTA(pdmclient);

  /* Delete the STA */
  if (i5DmClientFree(pdmbss, pdmclient) != 0) {
    args->ret = IEEE1905_FAIL;
    goto end;
  }

  /* Remove bsta device also from Topology */
  if (is_bsta) {
    i5DmDeviceFreeForBackhaulSTA(pdmdev, mac);
    i5DmTopologyFreeUnreachableDevices(FALSE);
  }
  args->ret = 0;

end:
  return;
}

/* Delete all the node from generic list */
void i5DmGlistCleanup(ieee1905_glist_t *list)
{
  dll_t *item_p, *next_p;

   if (list->count == 0) {
    return;
  }

  /* Travese List */
  for (item_p = dll_head_p(&list->head);
    !dll_end(&list->head, item_p);
    item_p = next_p) {

    /* need to keep next item incase we remove node in between */
    next_p = dll_next_p(item_p);

    /* Remove item itself from list */
    ieee1905_glist_delete(list, item_p);
    free(item_p);
  }
}

/* Free the memory allocated for STAs and BSSs in steer request structure */
void i5DmSteerRequestInfoFree(ieee1905_steer_req *steer_req)
{
  i5DmGlistCleanup(&steer_req->sta_list);
  i5DmGlistCleanup(&steer_req->bss_list);
}

/* Free the memory allocated for Channel Scan Request Msg structure */
void i5DmChannelScanRequestInfoFree(ieee1905_chscan_req_msg *chscan_req)
{
  ieee1905_per_radio_opclass_list *radio_info = NULL;

  if (chscan_req->num_of_radios > 0) {

    foreach_iglist_item(radio_info, ieee1905_per_radio_opclass_list, chscan_req->radio_list) {

      if (radio_info->num_of_opclass > 0) {

        i5DmGlistCleanup(&radio_info->opclass_list);
        radio_info->num_of_opclass = 0;
      }
    }

    i5DmGlistCleanup(&chscan_req->radio_list);
    chscan_req->num_of_radios = 0;
  }
}

/* (Re)Initialize Single Channel Scan Result Msg structure object */
void i5DmChannelScanResultItemInit(ieee1905_chscan_result_item *chscan_rpt_item)
{
  if (chscan_rpt_item->num_of_neighbors > 0) {
    i5DmGlistCleanup(&chscan_rpt_item->neighbor_list);
  }

  chscan_rpt_item->scan_status_code = MAP_CHSCAN_STATUS_UNCOMPLETE;
  chscan_rpt_item->timestamp_length = 0;
  bzero(chscan_rpt_item->timestamp, sizeof(chscan_rpt_item->timestamp));
  chscan_rpt_item->utilization = 0;
  chscan_rpt_item->noise = 0;
  chscan_rpt_item->num_of_neighbors = 0;
  ieee1905_glist_init(&chscan_rpt_item->neighbor_list);
  chscan_rpt_item->aggregate_scan_duration = 0;
  chscan_rpt_item->chscan_result_flag = 0;
  chscan_rpt_item->ts_scan_start = time(NULL);
  chscan_rpt_item->ts_scan_end   = time(NULL);

  /* Result Interpretation Fields used by Controller */
  bzero(chscan_rpt_item->ifname, sizeof(chscan_rpt_item->ifname));
  chscan_rpt_item->chanspec_20 = 0;
  bzero(&chscan_rpt_item->pry_info, sizeof(chscan_rpt_item->pry_info));

  i5TraceInfo("(Re)INIT ChScan Result: radio_mac[" I5_MAC_DELIM_FMT "] opclass[%d] channel[%d]\n"
	"ts_scan_start[%lld] ts_scan_end[%lld]\n", I5_MAC_PRM(chscan_rpt_item->radio_mac),
	chscan_rpt_item->opclass, chscan_rpt_item->channel,
	(long long)chscan_rpt_item->ts_scan_start, (long long)chscan_rpt_item->ts_scan_end);

}

/* (Re)Initialize All Channel Scan Result Msg structure objects in this Radio */
void i5DmChannelScanResultItemInitPerRadio(ieee1905_per_radio_opclass_list *ifr, ieee1905_chscan_report_msg *chscan_rpt)
{
  ieee1905_chscan_result_item *emt_p = NULL;
  ieee1905_per_opclass_chan_list *opcls = NULL;
  int idx_chan = 0;

  if (chscan_rpt->num_of_results <= 0) {
    return;
  }

  /* Traverse Channel Scan Request Opclass List, to see if curr Report Item's Opclass matches */
  foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list, ifr->opclass_list) {

    /* If OpClass is not Supported */
    if (!opcls->supported) {
      continue; /* Skip this OpClass */
    }

    /* Traverse Channel Scan Request Channel List, to see if curr Report Item's Channel matches */
    for (idx_chan = 0; idx_chan < opcls->num_of_channels; idx_chan++) {

      /* If Channel is not Supported for Scanning OR Scanning is not Required on this Channel */
      if (!isset(&opcls->supported_chan_list, idx_chan) ||
        !isset(&opcls->scan_required, idx_chan)) {

        continue; /* Skip this Channel */
      }

      /* Find the channel number in scan result of a device */
      emt_p = i5DmFindChannelInScanResult(chscan_rpt, opcls->opclass_val, opcls->chan_list[idx_chan]);
      if (!emt_p) {
        continue; /* Skip this Channel */
      }

      /* If curr Report Item's RAdio MAC, Opclass and Channel Matches, Re-Init this item */
      i5DmChannelScanResultItemInit(emt_p);

    } /* end of for (idx_chan = 0 */

  } /* end of foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list */

}

/* Free the memory allocated for Channel Scan Result Msg structure */
void i5DmChannelScanResultInfoFree(ieee1905_chscan_report_msg *chscan_rpt)
{
  ieee1905_chscan_result_item *emt_p = NULL;

  if (chscan_rpt->num_of_results > 0) {

    foreach_iglist_item(emt_p, ieee1905_chscan_result_item, chscan_rpt->chscan_result_list) {

      if (emt_p->num_of_neighbors > 0) {
        i5DmGlistCleanup(&emt_p->neighbor_list);
      }
      emt_p->num_of_neighbors = 0;
    }

    i5DmGlistCleanup(&chscan_rpt->chscan_result_list);
  }
  chscan_rpt->num_of_results = 0;
}

/* Closes the steering opportunity timer */
void i5DmDeviceSteerOpportunityTimeout(void *arg)
{
  i5_dm_device_type *destDev = arg;

  if (!destDev || !destDev->steerOpportunityTimer) {
    return;
  }

  i5TraceError("Steering Opportunity Timed Out: " I5_MAC_DELIM_FMT "\n",
    I5_MAC_PRM(destDev->DeviceId));

  i5TimerFree(destDev->steerOpportunityTimer);
  destDev->steerOpportunityTimer = NULL;
}

/* Creates Steering Opportunity Timer for the particular device */
void i5DmSteerOpportunityTimer(i5_dm_device_type *destDev, unsigned short opportunity_window)
{
  if (!destDev) {
    return;
  }

  i5Trace("Starting Timer for Steer Opportunity: " I5_MAC_DELIM_FMT "\n",
    I5_MAC_PRM(destDev->DeviceId) );
  if (destDev->steerOpportunityTimer) {
    i5TimerFree(destDev->steerOpportunityTimer);
    destDev->steerOpportunityTimer = NULL;
  }

  if (opportunity_window > 0) {
    destDev->steerOpportunityTimer = i5TimerNew(I5_SEC_MSEC(opportunity_window),
      i5DmDeviceSteerOpportunityTimeout, destDev);
  }
}

/* Check if is there any steer opportunity for the device */
int i5DmIsSteerOpportunity(i5_dm_device_type *destDev)
{
  /* If the steerOpportunityTimer is NULL, steer opportunity is there */
  if ((destDev) && (destDev->steerOpportunityTimer == NULL)) {
    return 1;
  }

  return 0;
}

/* Free the memory allocated for block unblock request structure */
void i5DmBlockUnblockInfoFree(ieee1905_block_unblock_sta *block_unblock_sta)
{
  i5DmGlistCleanup(&block_unblock_sta->sta_list);
}

/* Find controller in the network */
i5_dm_device_type *i5DmFindController()
{
    return i5_dm_network_topology.currentControllerDevice;
}

/* Find Agent running with Controller on RootAP in the network */
i5_dm_device_type *i5DmFindControllerAgent()
{
  i5_dm_device_type *pDeviceController = i5DmFindController();
  i5_dm_device_type *iter_agt, *pDeviceControllerAgent = NULL;
  i5_dm_1905_neighbor_type *iter_ctrl_nbr, *iter_agt_nbr;
  unsigned char static_al_mac[IEEE1905_MAC_ADDR_LEN];
  char *nvval;

  /* Check if Repeater sets CtlrAgent Static AL_MAC using NVRAM */
  nvval = nvram_safe_get(I5_WLCFG_NVRAM_CTLAGT_AL_MAC);
  if ((nvval[0] != '\0')) {

    /* IF Controller Agent AL MAC not Valid, return NULL with Error */
    if (i5String2MacAddr(nvval, static_al_mac) == NULL) {
      i5TraceError("Controller Agent AL MAC %s is not valid\n", nvval);
      goto end;
    }
    /* IF Controller Agent Not Found, return NULL with Error */
    pDeviceControllerAgent = i5DmDeviceFind(static_al_mac);
    if (pDeviceControllerAgent == NULL) {
      i5TraceError("Controller Agent with AL MAC %s not found\n", nvval);
      goto end;
    }
    /* IF Controller Agent Found, return Device */
    goto end;
  }

  if (pDeviceController == NULL) {
    i5TraceError("In Device " I5_MAC_FMT " Controller not found\n",
      I5_MAC_PRM(i5_config.i5_mac_address));
    goto end;
  }

  /* Traverse Controller Device's Neighbor List */
  foreach_i5glist_item(iter_ctrl_nbr, i5_dm_1905_neighbor_type,
    pDeviceController->neighbor1905_list) {

    /* Traverse Network Topology's Each Agent */
    foreach_i5glist_item(iter_agt, i5_dm_device_type,
      i5_dm_network_topology.device_list) {

        if (!I5_IS_MULTIAP_AGENT(iter_agt->flags)) {
	  continue;
	}

        /* Check if, This Agent Device's any Neighbor is same as Controller Device's Neighbor */
        foreach_i5glist_item(iter_agt_nbr, i5_dm_1905_neighbor_type,
          iter_agt->neighbor1905_list) {

          /* Compare NbAL */
          if (memcmp(iter_agt_nbr->Ieee1905Id,
	    iter_ctrl_nbr->Ieee1905Id, MAC_ADDR_LEN) != 0) {
            continue;
          }
          /* Compare LcIf */
          if (memcmp(iter_agt_nbr->LocalInterfaceId,
	    iter_ctrl_nbr->LocalInterfaceId, MAC_ADDR_LEN) != 0) {
            continue;
          }
	  /* If NbAL & LcIf matches with Controller Device's Neighbor, Controller Agent Found */
	  pDeviceControllerAgent = iter_agt;
          goto end;

        } /* foreach_i5glist_item(iter_agt_nbr, i5_dm_1905_neighbor_type */

    } /* foreach_i5glist_item(iter_agt, i5_dm_device_type */

  } /* foreach_i5glist_item(iter_ctrl_nbr, i5_dm_1905_neighbor_type */

end:
  return pDeviceControllerAgent;
}

/* Free the memory allocated for config list */
void i5DmConfigListFree(ieee1905_policy_config *config_list)
{
  i5DmGlistCleanup(&config_list->no_steer_sta_list);
  i5DmGlistCleanup(&config_list->no_btm_steer_sta_list);
  i5DmGlistCleanup(&config_list->steercfg_bss_list);
  i5DmGlistCleanup(&config_list->metricrpt_config.ifr_list);
  i5DmTSPolicyCleanup(&config_list->ts_policy_list);
  i5DmGlistCleanup(&config_list->no_bh_bss_list);
  i5DmQoSMgmtPolicyCleanup(&config_list->qosmgmt_config);
  i5DmTTLMPolicyCleanup(&config_list->ttlm_policy_list);
}

/* Find if the MAC is in ieee1905_sta_list list */
int i5DmIsMACInList(ieee1905_glist_t *list, unsigned char *mac)
{
  ieee1905_sta_list *sta;

  /* For each item in the list */
  foreach_iglist_item(sta, ieee1905_sta_list, *list) {
    if (memcmp(sta->mac, mac, sizeof(sta->mac)) == 0) {
      return 1;
    }
  }

  return 0;
}

/* Add the MAC in ieee1905_sta_list list */
int i5DmAddMACInList(ieee1905_glist_t *list, unsigned char *mac)
{
  ieee1905_sta_list *sta_item;

  if (i5DmIsMACInList(list, mac)) {
    i5TraceInfo("MAC["I5_MAC_DELIM_FMT"] already present in the maclist\n", I5_MAC_PRM(mac));
    return 0;
  }

  sta_item = (ieee1905_sta_list*)malloc(sizeof(*sta_item));
  if (!sta_item) {
    i5TraceDirPrint("malloc error\n");
    return -1;
  }

  eacopy(mac, sta_item->mac);
  ieee1905_glist_append(list, (dll_t*)sta_item);
  i5Trace("MAC["I5_MAC_DELIM_FMT"] Successfully added into the maclist\n", I5_MAC_PRM(mac));
  return 1;
}

/* Get the Regulatory class to Channel mapping array */
i5_dm_rc_chan_map_type *i5DmGetRCChannelMap(unsigned int *reg_class_count)
{
  *reg_class_count = sizeof(rc_chan_map) / sizeof(rc_chan_map[0]);

  return rc_chan_map;
}

void i5DmRemoveNewChannelsFromRCChannelMap()
{
  i5_dm_rc_chan_map_type *rc_chan_map;
  unsigned int reg_class_count = 0;
  int i;

  rc_chan_map = i5DmGetRCChannelMap(&reg_class_count);

  for (i = 0; i < reg_class_count; i++) {
    if (rc_chan_map[i].regclass < 125) {
      continue;
    }
    if (rc_chan_map[i].regclass > 130) {
      break;
    }

    /* Skip last two channels for operating class 125,126 and 127 AND
     * Skip last one channel for operating class 128, 129 and 130
     * So the new channels to skip are:
     * 125 : 173, 177
     * 126 : 165, 173
     * 127 : 169, 177
     * 128 : 171
     * 129 : 163
     * 130 : 171
     */
    if (rc_chan_map[i].regclass < 128) {
      rc_chan_map[i].count--;
    }
    rc_chan_map[i].count--;
  }
}
/* Update the DFS status of the current operating channel from channel preference report */
void i5DmUpdateDFSStatusFromChannelPreference(i5_dm_interface_type *ifr)
{
  int i, j, found = 0;
  ieee1905_chan_pref_rc_map_array *cp;
  uint8 channel, old_flags;

  if (!ifr) {
   i5TraceError("IFR is NULL\n");
    return;
  }

  if (ifr->chanspec == 0) {
    i5Trace("For IFR["I5_MAC_DELIM_FMT"] Chanspec not updated yet\n", I5_MAC_PRM(ifr->InterfaceId));
    return;
  }

  cp = &ifr->ChanPrefs;
  channel = CHSPEC_CHANNEL(ifr->chanspec);
  old_flags = ifr->flags;
  i5Trace("For IFR["I5_MAC_DELIM_FMT"] RClass[%d] Channel[%d] Chanspec[%x] Flags[%x]\n",
    I5_MAC_PRM(ifr->InterfaceId), ifr->opClass, channel, ifr->chanspec, ifr->flags);

  /* For each regulatory class in the channel preference report */
  for (i = 0; i < cp->rc_count; i++) {
    if (ifr->opClass != cp->rc_map[i].regclass) {
      continue;
    }

    if (cp->rc_map[i].count == 0) {
      continue;
    }

    /* For each channel in the regulatory class */
    for (j = 0; j < cp->rc_map[i].count; j++) {
      if (channel == cp->rc_map[i].channel[j]) {
        /* Update the DFS status based on reason code */
        if (cp->rc_map[i].reason == I5_REASON_DFS_PASSIVE) {
          ifr->flags |= I5_FLAG_IFR_CAC_PENDING;
          i5Trace("For IFR["I5_MAC_DELIM_FMT"] OldFlags[%x] Flags[%x], CAC pending\n",
            I5_MAC_PRM(ifr->InterfaceId), old_flags, ifr->flags);
        } else if (cp->rc_map[i].reason == I5_REASON_DFS_CAC_COMPLETE){
          ifr->flags &= ~I5_FLAG_IFR_CAC_PENDING;
          i5Trace("For IFR["I5_MAC_DELIM_FMT"] OldFlags[%x] Flags[%x], CAC Completed\n",
            I5_MAC_PRM(ifr->InterfaceId), old_flags, ifr->flags);
        }
        found = 1;
        break;
      }
    }
    if (found) {
      i5Trace("For IFR["I5_MAC_DELIM_FMT"] RClass[%d] Channel[%d] Found in Channel Preference\n",
        I5_MAC_PRM(ifr->InterfaceId), ifr->opClass, channel);
      break;
    }
  }

  /* If there is any change inform the application */
  if (old_flags != ifr->flags) {
    if (i5_config.cbs.operating_channel_dfs_update) {
      i5_config.cbs.operating_channel_dfs_update(ifr, old_flags, ifr->flags);
    }
  }
}

/* Copy Channel Scan Capability */
int i5DmCopyChScanCaps(ieee1905_channel_scan_caps_type *ToChScanCaps,
  ieee1905_channel_scan_caps_type *FromChScanCaps)
{
  /* Update Channel Scan Capabilities */
  if (FromChScanCaps != NULL && ToChScanCaps != NULL) {
    if (ToChScanCaps->List) {
      free(ToChScanCaps->List);
      ToChScanCaps->ListSize = 0;
    }

    ToChScanCaps->chscan_cap_flag = FromChScanCaps->chscan_cap_flag;
    ToChScanCaps->min_scan_interval = FromChScanCaps->min_scan_interval;
    ToChScanCaps->List = (unsigned char *)malloc(I5_CHSCAN_CAP_SIZE);
    if (NULL == ToChScanCaps->List) {
      i5TraceError("Malloc failed for Channel Scan Caps List\n");
      return -1;
    } else {
      ToChScanCaps->ListSize = I5_CHSCAN_CAP_SIZE;
      ToChScanCaps->Valid = FromChScanCaps->Valid;
      ToChScanCaps->Len = (FromChScanCaps->Len > I5_CHSCAN_CAP_SIZE) ?
        I5_CHSCAN_CAP_SIZE : FromChScanCaps->Len;
      bzero(ToChScanCaps->List, I5_CHSCAN_CAP_SIZE);
      if (FromChScanCaps->Valid) {
        memcpy(ToChScanCaps->List, FromChScanCaps->List,
          ToChScanCaps->Len);
      }
    }
  }

  return 0;
}

/* Copy Channel Scan Request data for this Radio */
int i5DmCopyChScanRequestPerRadio(ieee1905_per_radio_opclass_list *ToChScanReq,
  ieee1905_per_radio_opclass_list *FromChScanReq)
{
  ieee1905_per_opclass_chan_list *opcls = NULL, *opclass_info = NULL;

  if (!FromChScanReq || !ToChScanReq) {
    return -1;
  }

  /* Erase Last Fresh Channel Scan Request data saved on this Radio */
  if (ToChScanReq->num_of_opclass > 0) {
    i5DmGlistCleanup(&ToChScanReq->opclass_list);
    ToChScanReq->num_of_opclass = 0;
  }

  /* Equate ieee1905_per_radio_opclass_list item */
  ToChScanReq->scan_type = FromChScanReq->scan_type;
  ToChScanReq->ts_scan_recvd = FromChScanReq->ts_scan_recvd;
  ToChScanReq->supported = FromChScanReq->supported;
  eacopy(FromChScanReq->radio_mac, ToChScanReq->radio_mac);
  ToChScanReq->num_of_opclass = FromChScanReq->num_of_opclass;
  ieee1905_glist_init(&ToChScanReq->opclass_list);

  /* Extract details for each Operating Class */
  foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list, FromChScanReq->opclass_list) {

    /* Allocate per_opclass_chan Info structure */
    opclass_info = (ieee1905_per_opclass_chan_list *)malloc(sizeof(*opclass_info));
    if (!opclass_info) {
      i5TraceDirPrint("malloc error\n");
      return -1;
    }
    bzero(opclass_info, sizeof(*opclass_info));

    /* Equate ieee1905_per_opclass_chan_list item */
    opclass_info->supported = opcls->supported;
    opclass_info->opclass_val = opcls->opclass_val;
    opclass_info->num_of_channels = opcls->num_of_channels;
    memcpy(opclass_info->supported_chan_list, opcls->supported_chan_list,
      sizeof(opclass_info->supported_chan_list));
    memcpy(opclass_info->scan_required, opcls->scan_required,
      sizeof(opclass_info->scan_required));
    memcpy(opclass_info->chan_list, opcls->chan_list,
      sizeof(opclass_info->chan_list));

    /* Append per_radio_opclass Info structure 1 */
    ieee1905_glist_append(&ToChScanReq->opclass_list, (dll_t*)opclass_info);
  }

  return 0;
}

/* Copy Radio Capability */
int i5DmCopyRadioCaps(ieee1905_radio_caps_type *ToRadioCaps,
  ieee1905_radio_caps_type *FromRadioCaps)
{
  /* Update Radio Capabilities */
  if (FromRadioCaps != NULL && ToRadioCaps != NULL) {
    if (ToRadioCaps->List) {
      free(ToRadioCaps->List);
      ToRadioCaps->ListSize = 0;
    }
    ToRadioCaps->maxBSSSupported = FromRadioCaps->maxBSSSupported;
    ToRadioCaps->List = (unsigned char *)malloc(I5_RADIO_CAP_SIZE);
    if (NULL == ToRadioCaps->List) {
      i5TraceError("Malloc failed for Radio Caps List\n");
      return -1;
    } else {
      ToRadioCaps->ListSize = I5_RADIO_CAP_SIZE;
      ToRadioCaps->Valid = FromRadioCaps->Valid;
      ToRadioCaps->Len = (FromRadioCaps->Len > I5_RADIO_CAP_SIZE) ?
        I5_RADIO_CAP_SIZE : FromRadioCaps->Len;
      bzero(ToRadioCaps->List, I5_RADIO_CAP_SIZE);
      if (FromRadioCaps->Valid) {
        memcpy(ToRadioCaps->List, FromRadioCaps->List,
          ToRadioCaps->Len);
      }
    }
  }

  return 0;
}

/* Copy AP Capability */
int i5DmCopyAPCaps(ieee1905_ap_caps_type *ToApCaps, ieee1905_ap_caps_type *FromApCaps)
{
  if (FromApCaps != NULL && ToApCaps != NULL) {

    /* Update HT Capabilities */
    ToApCaps->HTCaps = FromApCaps->HTCaps;

    /* Update VHT Capabilities */
    memcpy(&ToApCaps->VHTCaps, &FromApCaps->VHTCaps, sizeof(ToApCaps->VHTCaps));

    /* Update Radio Capabilities */
    i5DmCopyRadioCaps(&ToApCaps->RadioCaps, &FromApCaps->RadioCaps);

    /* Update Channel Scan Capabilities */
    i5DmCopyChScanCaps(&ToApCaps->ChScanCaps, &FromApCaps->ChScanCaps);

    /* Update HE Capabilities */
    memcpy(&ToApCaps->HECaps, &FromApCaps->HECaps, sizeof(ToApCaps->HECaps));

    /* Update WiFi6 Capabilities */
    memcpy(&ToApCaps->WiFi6Caps, &FromApCaps->WiFi6Caps, sizeof(ToApCaps->WiFi6Caps));

    /* Update EHT Capabilities */
    memcpy(&ToApCaps->EHTCaps, &FromApCaps->EHTCaps, sizeof(ToApCaps->EHTCaps));

    /* Update EHT Operations */
    memcpy(&ToApCaps->EHTOp, &FromApCaps->EHTOp, sizeof(ToApCaps->EHTOp));
  }

  return 0;
}

/* Check M2 is sent to all the wireless interfaces and configured in controller for the Agent */
int i5DmIsM2SentToAllInterfaces(i5_dm_device_type *pdevice)
{
  i5_dm_interface_type *ifr;

  if (pdevice == NULL) {
    return 0;
  }

  foreach_i5glist_item(ifr, i5_dm_interface_type, pdevice->interface_list) {
    if (I5_IS_IFR_MAIN_WIRELESS(ifr->flags) && !ifr->isConfigured) {
      return 0;
    }
  }

  return 1;
}

/* Check if all the wireless interfaces configured */
int i5DmIsAllInterfacesConfigured()
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pinterface = NULL;

  if (pdevice == NULL) {
    return 0;
  }

  pinterface = pdevice->interface_list.ll.next;

  while (pinterface) {
    if (I5_IS_IFR_WIRELESS(pinterface->flags) && !pinterface->isConfigured) {
      return 0;
    }
    pinterface = pinterface->ll.next;
  }

  return 1;
}

/* Check if M1 is sent for all the interfaces */
int i5DmIsM1SentToAllWirelessInterfaces()
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pinterface = NULL;

  if (pdevice == NULL) {
    return 0;
  }

  pinterface = pdevice->interface_list.ll.next;

  while (pinterface) {
    if (I5_IS_IFR_WIRELESS(pinterface->flags) && !I5_IS_M1_SENT(pinterface->flags)) {
      return 0;
    }
    pinterface = pinterface->ll.next;
  }

  return 1;
}

/* Check if M2 is received by all the wireless interfaces */
int i5DmIsM2ReceivedByAllWirelessInterfaces()
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pinterface = NULL;

  if (pdevice == NULL) {
    return 0;
  }

  pinterface = pdevice->interface_list.ll.next;

  while (pinterface) {
    if (I5_IS_IFR_WIRELESS(pinterface->flags) && !I5_IS_M2_RECEIVED(pinterface->flags)) {
      return 0;
    }
    pinterface = pinterface->ll.next;
  }

  return 1;
}

/* Check if M2 is received by any one of the wireless interface */
int i5DmIsM2ReceivedByAnyOneWirelessInterface()
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *i5_iter_ifr = NULL;

  foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, pdevice->interface_list) {
    if (I5_IS_M2_RECEIVED(i5_iter_ifr->flags)) {
      return 1;
    }
  }

  return 0;
}

/* Pre configure all virtual radios */
void i5DmPreConfigureVirtualInterfaces()
{
  i5_dm_device_type *pdevice = i5DmGetSelfDevice();
  i5_dm_interface_type *pdmif = NULL;

  if (pdevice == NULL) {
    return;
  }

  pdmif = pdevice->interface_list.ll.next;
  while (pdmif) {
    if (I5_IS_IFR_WIRELESS(pdmif->flags) && i5WlCfgIsVirtualInterface(pdmif->ifname)) {
      pdmif->isConfigured = 1;
    }
    pdmif = pdmif->ll.next;
  }
}

/* Process Per AP Link metrics timer callback */
static void i5DmPerAPlinkMetricsTimerProcess(void *arg)
{
  i5_dm_device_type *pDeviceController = i5DmFindController();

  i5Trace("Per AP Link Metrics Timeout\n");

  if (pDeviceController == NULL) {
    i5TraceError("In Device " I5_MAC_FMT " Controller not found\n",
      I5_MAC_PRM(i5_config.i5_mac_address));
    return;
  }

  /* Send the AP Metrics response packet to the controller once every reporting interval expires */
  i5MessageAPMetricsUnsolicitatedResponseSend(pDeviceController, NULL);
}

/* Process AP Metric Reporting Policy */
void i5DmProcessAPMetricReportingPolicy()
{
  unsigned int interval_msec;
  /* If the AP Metrics Reporting Interval field is 0 then dont send AP metric anymore */
  if (i5_config.policyConfig.metricrpt_config.ap_rpt_intvl == 0) {
    if (i5_dm_network_topology.pPerAPLinkMetricTimer) {
      i5TimerFree(i5_dm_network_topology.pPerAPLinkMetricTimer);
      i5_dm_network_topology.pPerAPLinkMetricTimer = NULL;
    }
  } else {
    /* send an AP Metrics Response message once every reporting interval specified */
    if (i5_dm_network_topology.pPerAPLinkMetricTimer) {
      i5TimerFree(i5_dm_network_topology.pPerAPLinkMetricTimer);
      i5_dm_network_topology.pPerAPLinkMetricTimer = NULL;
    }
    interval_msec = I5_SEC_MSEC(i5_config.policyConfig.metricrpt_config.ap_rpt_intvl);
    i5_dm_network_topology.pPerAPLinkMetricTimer = i5TimerNew(interval_msec,
      i5DmPerAPlinkMetricsTimerProcess, NULL);
  }
}

/* Process Channel Scan Reporting Policy */
void i5DmProcessChannelScanReportingPolicy()
{
  i5Trace("Channel Scan Params : INDEP_SCAN[0x%X]\n",
    i5_config.policyConfig.chscanrpt_config.chscan_rpt_policy_flag &
    MAP_CHSCAN_RPT_POL_INDEP_SCAN);
}

/* Find the interface metric policy */
ieee1905_ifr_metricrpt *i5DmFindMetricReportPolicy(unsigned char *ifrMAC)
{
  dll_t *item_p, *next_p;
  ieee1905_ifr_metricrpt *metricrpt = NULL;

  /* Find the metric report policy for the interface */
  for (item_p = dll_head_p(&i5_config.policyConfig.metricrpt_config.ifr_list.head);
    !dll_end(&i5_config.policyConfig.metricrpt_config.ifr_list.head, item_p);
    item_p = next_p) {
    next_p = dll_next_p(item_p);
    metricrpt = (ieee1905_ifr_metricrpt*)item_p;

    if (memcmp(metricrpt->mac, ifrMAC, MAC_ADDR_LEN) == 0) {
      return metricrpt;
    }
  }

  return  NULL;
}

/* Helper function to derive Bandwidth from Channel Scan Result String */
uint i5DmGetBandWidthFromChScanStr(char* str_ch_bw)
{
  if (strcmp(str_ch_bw, "20") == 0) {
    return WL_CHANSPEC_BW_20;
  } else if (strcmp(str_ch_bw, "40") == 0) {
    return WL_CHANSPEC_BW_40;
  } else if (strcmp(str_ch_bw, "80") == 0) {
    return WL_CHANSPEC_BW_80;
  } else if (strcmp(str_ch_bw, "160") == 0) {
    return WL_CHANSPEC_BW_160;
  } else if (strcmp(str_ch_bw, "80+80") == 0) {
    return WL_CHANSPEC_BW_8080;
  } else if (strcmp(str_ch_bw, "320") == 0) {
    return WL_CHANSPEC_BW_320;
  }

  return WL_CHANSPEC_BW_20;
}

/* Unset the state of all BSS and clients */
void i5DmBSSClientPending(i5_dm_device_type *device)
{
  i5_dm_interface_type *pinterface;
  i5_dm_bss_type *pbss;
  i5_dm_clients_type *pclient;

  for (pinterface = device->interface_list.ll.next; pinterface; pinterface = pinterface->ll.next) {

    for (pbss = pinterface->bss_list.ll.next; pbss; pbss = pbss->ll.next) {

      /* Unset the state */
      pbss->flags &= ~I5_BSS_FLAG_QUERY_STATE;
      for (pclient = pbss->client_list.ll.next; pclient; pclient = pclient->ll.next) {

        /* Unset the state */
        pclient->flags &= ~I5_CLIENT_FLAG_QUERY_STATE;
      }
    }
  }
}

/* Remove all the BSS and clients with state not set */
void i5DmBSSClientDone(i5_dm_device_type *device)
{
  i5_dm_interface_type *pinterface;
  i5_dm_bss_type *pbss, *pnextbss;
  i5_dm_clients_type *pclient, *pnextclient;

  for (pinterface = device->interface_list.ll.next; pinterface; pinterface = pinterface->ll.next) {

    for (pbss = pinterface->bss_list.ll.next; pbss; pbss = pnextbss) {

      pnextbss = pbss->ll.next;
      /* If the state is not set, remove the BSS */
      if (!(pbss->flags & I5_BSS_FLAG_QUERY_STATE)) {
        i5TraceInfo("Remove BSS "I5_MAC_DELIM_FMT" which is not in topology response\n",
            I5_MAC_PRM(pbss->BSSID));
        i5DmBSSFree(pinterface, pbss);
        continue;
      }

      for (pclient = pbss->client_list.ll.next; pclient; pclient = pnextclient) {

        pnextclient = pclient->ll.next;
        /* If the state is not set, remove the client */
        if (!(pclient->flags & I5_CLIENT_FLAG_QUERY_STATE)) {
          i5TraceInfo("Remove Client "I5_MAC_DELIM_FMT" From BSS "I5_MAC_DELIM_FMT" which is "
            "not in topology response\n",
            I5_MAC_PRM(pclient->mac), I5_MAC_PRM(pbss->BSSID));
          i5DmClientFree(pbss, pclient);
        }
      }
    }
  }
}

/* Unset the state of all the clients */
void i5DmClientPending(i5_dm_device_type *device)
{
  i5_glbl_clients_t *glbl_client;

  foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_dm_network_topology.g_clients) {

    if (I5_DEV_FROM_CLIENT(glbl_client->pdmclient) != device) {
      continue;
    }

    glbl_client->pdmclient->flags &= ~I5_CLIENT_FLAG_QUERY_STATE;
  }
}

/* Remove all the clients whose state not set. Returns 1 if it removed any STA */
int i5DmClientDone(i5_dm_device_type *device)
{
  int sta_removed = 0;
  i5_dm_interface_type *i5_iter_ifr;
  i5_dm_bss_type *i5_iter_bss;
  i5_dm_clients_type *pclient, *pnextclient;
  i5_assoc_disassoc_fn_arg_t args = {0};

  args.flags = I5_AS_FLG_DISASSOC;

  foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, device->interface_list) {

    foreach_i5glist_item(i5_iter_bss, i5_dm_bss_type, i5_iter_ifr->bss_list) {

      foreach_safe_i5glist_item(pclient, i5_dm_clients_type, i5_iter_bss->client_list,
        pnextclient) {

        pnextclient = ((i5_dm_clients_type *)dll_next_p((dll_t*)(pclient)));

        /* If the state is not set, remove the client */
        if (!(pclient->flags & I5_CLIENT_FLAG_QUERY_STATE)) {
          i5TraceInfo("Remove Client "I5_MAC_DELIM_FMT" From BSS "I5_MAC_DELIM_FMT"\n",
            I5_MAC_PRM(pclient->mac), I5_MAC_PRM(i5_iter_bss->BSSID));
          i5DmDisAssociateClient(device, i5_iter_bss->BSSID, pclient->mac, &args);
          sta_removed = 1;
        }
      }
    }
  }

  return sta_removed;
}
#endif /* MULTIAP */

/* Is this neighbor device running in the self device */
int i5DmIsNeighborDeviceOnSameDevice(i5_dm_device_type *neighbor_device)
{
  i5_dm_device_type *localDevice;
  i5_dm_1905_neighbor_type *neigh;

  if ((localDevice = i5DmGetSelfDevice()) == NULL) {
    return 0;
  }

  /* Loop local devices neighbor list */
  for (neigh = localDevice->neighbor1905_list.ll.next; neigh; neigh = neigh->ll.next) {
    /* If the nighbor is not our neighbor skip it */
    if (memcmp(neigh->Ieee1905Id, neighbor_device->DeviceId, MAC_ADDR_LEN) != 0) {
      continue;
    }

    /* If the neighbor device present and if the local devices interface MAC is NULL(loopback), then
     * its an other 1905 stack running on the same device
     */
    if (i5DmIsMacNull(neigh->LocalInterfaceId)) {
      return 1;
    }
  }

  return 0;
}

/* Update AP Caps */
void i5DmUpdateAPCaps(char *ifname, i5_dm_interface_type *pdmif)
{
  ieee1905_ifr_info info;

  bzero(&info, sizeof(info));

  if (i5_config.cbs.get_interface_info) {
    if (i5_config.cbs.get_interface_info(ifname, &info) != 0) {
      i5TraceError("Failed to get interface info[%s]\n",
        ifname);
      return;
    }

    i5DmCopyAPCaps(&pdmif->ApCaps, &info.ap_caps);
    i5DmFreeRadioCaps(&info.ap_caps.RadioCaps);
    i5DmFreeChScanCaps(&info.ap_caps.ChScanCaps);
    /* Current time of collection */
    i5_config.ap_cap_collection_time = time(NULL);
  }
}

/* Free Radio Caps */
void i5DmFreeRadioCaps(ieee1905_radio_caps_type *RadioCaps)
{
  if (RadioCaps && RadioCaps->List) {
    free(RadioCaps->List);
    RadioCaps->List = NULL;
    RadioCaps->ListSize = 0;
  }
}

/* Free Channel Scan Caps */
void i5DmFreeChScanCaps(ieee1905_channel_scan_caps_type *ChScanCaps)
{
  if (ChScanCaps && ChScanCaps->List) {
    free(ChScanCaps->List);
    ChScanCaps->List = NULL;
    ChScanCaps->ListSize = 0;
  }
}

/* Add the SSID to the BSS Info table */
ieee1905_client_bssinfo_type *i5DmAddSSIDToBSSTable(ieee1905_ssid_type *ssid,
  unsigned char mapFlags)
{
  ieee1905_client_bssinfo_type *bss = NULL;

  if ((bss = i5DmFindSSIDInBSSTable(ssid)) != NULL) {
    i5TraceInfo("SSID[%s] already present in the BSS info table\n", ssid->SSID);
    goto end;
  }

  bss = (ieee1905_client_bssinfo_type *)malloc(sizeof(*bss));
  if (!bss) {
    i5TraceDirPrint("Malloc Failed\n");
    goto end;
  }
  bzero(bss, sizeof(*bss));

  memcpy(&bss->ssid, ssid, sizeof(*ssid));
  bss->map_flag = mapFlags;
  ieee1905_glist_append(&i5_config.client_bssinfo_list, (dll_t*)bss);

end:
  return bss;
}

/* Find the SSID in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDInBSSTable(ieee1905_ssid_type *ssid)
{
  ieee1905_client_bssinfo_type *bss;
  dll_t *item_p;

  for (item_p = dll_head_p(&i5_config.client_bssinfo_list.head);
    !dll_end(&i5_config.client_bssinfo_list.head, item_p);
    item_p = dll_next_p(item_p)) {

    bss = (ieee1905_client_bssinfo_type*)item_p;

    if ((bss->ssid.SSID_len == ssid->SSID_len) &&
      memcmp((char*)bss->ssid.SSID, (char*)ssid->SSID, bss->ssid.SSID_len) == 0) {
      return bss;
    }
  }

  return NULL;
}

/* Find the SSID and matching AKM in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDAndAKMInBSSTable(ieee1905_ssid_type *ssid,
  unsigned short AuthType)
{
  ieee1905_client_bssinfo_type *bss;

  foreach_iglist_item(bss, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {

    if ((bss->AuthType == AuthType) && (bss->ssid.SSID_len == ssid->SSID_len) &&
      (memcmp((char*)bss->ssid.SSID, (char*)ssid->SSID, bss->ssid.SSID_len) == 0)) {
      return bss;
    }
  }

  return NULL;
}

/* Find the MDID in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindMDIDInBSSTable(unsigned short mdid)
{
  ieee1905_client_bssinfo_type *bss;

  foreach_iglist_item(bss, ieee1905_client_bssinfo_type,
    i5_config.client_bssinfo_list) {

    /* MDID cannot be 0. Backhaul will always have 0 MDID and without this condition it will always
     * return bss table of backhaul
     */
    if (bss->fbt_info.mdid == 0) {
      continue;
    }

    if (bss->fbt_info.mdid == mdid) {
      return bss;
    }
  }

  return NULL;
}

/* Find the SSID and matching band flag in BSS info table */
ieee1905_client_bssinfo_type *i5DmFindSSIDAndBandInBSSTable(ieee1905_ssid_type *ssid,
  unsigned char band_flag)
{
  ieee1905_client_bssinfo_type *bss;

  foreach_iglist_item(bss, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {

    if ((bss->band_flag & band_flag) && I5_SSIDS_MATCH(bss->ssid, *ssid)) {
      return bss;
    }
  }

  return NULL;
}

/* Check if the STA is backhaul STA */
int i5DmIsSTABackhaulSTA(i5_dm_bss_type *bss, i5_dm_clients_type *sta)
{
  /* If the Associated STA is connected to backhaul BSS, then it can be backhaul STA unless,
   * the BSS also supports Fronthaul. If the BSS also supports Fronthaul BSS, then find the
   * interface in the network which matches with STA MAC address. If found it is backhaul STA
   */
  if (I5_IS_BSS_BACKHAUL(bss->mapFlags)) {
    /* If there is no fronthaul its safe to assume that its a backhaul STA */
    if (!I5_IS_BSS_FRONTHAUL(bss->mapFlags)) {
      return 1;
    } else if (i5DmFindInterfaceFromNetwork(sta->mac)) {
      return 1;
    } else {
      i5TraceError("MAC["I5_MAC_DELIM_FMT"] Not found in the network\n", I5_MAC_PRM(sta->mac));
    }
  }

  return 0;
}

/* Update the MAP flags from controller BSS Table */
void i5DmUpdateMAPFlagsFromControllerBSSTable(i5_dm_device_type *pdevice,
  i5_dm_interface_type *pdmif)
{
  i5_dm_device_type *pDeviceCtrl = i5DmGetSelfDevice();
  unsigned char tmpALMac[MAC_ADDR_LEN];
  unsigned char ifrMapFlags = 0;
  dll_t *item_p, *next_p;
  ieee1905_client_bssinfo_type *list;
  i5_dm_bss_type *pbss;

  /* Validate Arguments */
  if (!pdevice || !pDeviceCtrl || !pdmif) {
    return;
  }

  /* If it is not controller exit */
  if (!I5_IS_MULTIAP_CONTROLLER(pDeviceCtrl->flags)) {
    return;
  }

  /* Just to handle the case where the BSS info for agent is not specified. In that case
   * Try to provide the default set
   */
  if (!i5WlCfgIsALMACPresentInControllerTable(pdevice->DeviceId)) {
    bzero(tmpALMac, sizeof(tmpALMac));
  } else {
    eacopy(pdevice->DeviceId, tmpALMac);
  }

  /* For each BSS in a interface */
  for (pbss = pdmif->bss_list.ll.next; pbss; pbss = pbss->ll.next) {

    /* For each BSS info in controller table check the matching AL MAC address */
    for (item_p = dll_head_p(&i5_config.client_bssinfo_list.head);
      !dll_end(&i5_config.client_bssinfo_list.head, item_p);
      item_p = next_p) {
      next_p = dll_next_p(item_p);
      list = (ieee1905_client_bssinfo_type*)item_p;

      /* Compare AL MAC */
      if (memcmp(list->ALID, tmpALMac, sizeof(list->ALID)) != 0) {
        continue;
      }
      if ((list->ssid.SSID_len != pbss->ssid.SSID_len) ||
        strcmp((char*)list->ssid.SSID, (char*)pbss->ssid.SSID) != 0) {
        continue;
      }
      /* If the band is not populated, populate it */
      if (pdmif->band == 0) {
        pdmif->band = (unsigned char)ieee1905_get_band_from_radiocaps(&pdmif->ApCaps.RadioCaps);
      }

      /* Validate the band as well */
      if (pdmif->band & list->band_flag) {
        pbss->mapFlags = list->map_flag;
        ifrMapFlags |= pbss->mapFlags;
        i5Trace("Device["I5_MAC_DELIM_FMT"] BSS["I5_MAC_DELIM_FMT"] band[0x%x] list->band[0x%x] "
          "Update MAPFLAGS[0x%x] ifrMapFlags[0x%x]\n", I5_MAC_PRM(pdevice->DeviceId),
          I5_MAC_PRM(pbss->BSSID), pdmif->band, list->band_flag, pbss->mapFlags, ifrMapFlags);
      }
    }
  }

  /* If there is a backhaul without frothaul on any of the BSS in an interface, then it is a
   * Dedicated Backhaul
   */
  if (I5_IS_BSS_BACKHAUL(ifrMapFlags)) {
    if (I5_IS_BSS_FRONTHAUL(ifrMapFlags)) {
      pdevice->flags &= ~I5_CONFIG_FLAG_DEDICATED_BK;
    } else {
      pdevice->flags |= I5_CONFIG_FLAG_DEDICATED_BK;
    }
    pdevice->flags |= I5_CONFIG_FLAG_HAS_BH_BSS;
  }
}

/* Update the parent device of the neighbors in pDevice except for pDevicePrev Device */
static void i5DmFindNeighborsParentDevice(i5_dm_device_type *pDevice, unsigned char *visited,
  unsigned int *visit_index, unsigned char *updated, unsigned int *update_index)
{
  i5_dm_1905_neighbor_type *neighbor;
  int i;

  i5TraceInfo("Device"I5_MAC_DELIM_FMT" visit_index %d update_index %d\n",
    I5_MAC_PRM(pDevice->DeviceId), *visit_index, *update_index);

  /* Mark Device as Visited */
  eacopy(pDevice->DeviceId, visited + ((*visit_index) * IEEE1905_MAC_ADDR_LEN));
  (*visit_index)++;

  /* First loop to update the parent device of all its neighbors */
  for (neighbor = pDevice->neighbor1905_list.ll.next; neighbor; neighbor = neighbor->ll.next) {
    i5_dm_device_type *pDeviceTmp = i5Dm1905NeighborDeviceFind(neighbor);
    i5_dm_interface_type *pInterface = NULL;
    unsigned char found = 0;

    if (pDeviceTmp == NULL) {
      continue;
    }

    /* Check if the device's parent pointer is updated or not. If not update it */
    for (i = 0; i < *update_index; i++) {
      if (memcmp(&updated[i * IEEE1905_MAC_ADDR_LEN], pDeviceTmp->DeviceId,
        IEEE1905_MAC_ADDR_LEN) == 0) {
        found = 1;
        break;
      }
    }

    if (found) {
      continue;
    }

    /* Don't process the another instance running on the same device as it will become loop */
    if (I5_IS_CTRLAGENT(pDeviceTmp->flags)) {
      pDeviceTmp->flags &= ~I5_CONFIG_FLAG_DWDS;
      pDeviceTmp->parentDevice = i5_dm_network_topology.selfDevice;
      /* Mark Device as Updated */
      eacopy(pDeviceTmp->DeviceId, updated + ((*update_index) * IEEE1905_MAC_ADDR_LEN));
      (*update_index)++;
      i5TraceInfo("Device "I5_MAC_DELIM_FMT" Parent "I5_MAC_DELIM_FMT"\n",
        I5_MAC_PRM(pDeviceTmp->DeviceId), I5_MAC_PRM(i5_dm_network_topology.selfDevice->DeviceId));
      continue;
    }

    pDeviceTmp->parentDevice = pDevice;
    if (((pInterface = i5DmInterfaceFind(pDevice, neighbor->LocalInterfaceId)) != NULL) &&
      (I5_IS_IFR_WIRELESS(pInterface->flags))) {
      pDeviceTmp->flags |= I5_CONFIG_FLAG_DWDS;
    } else {
      pDeviceTmp->flags &= ~I5_CONFIG_FLAG_DWDS;
    }
    /* Mark Device as Updated */
    eacopy(pDeviceTmp->DeviceId, updated + ((*update_index) * IEEE1905_MAC_ADDR_LEN));
    (*update_index)++;
    i5TraceInfo("Device "I5_MAC_DELIM_FMT" Parent "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(pDeviceTmp->DeviceId), I5_MAC_PRM(pDevice->DeviceId));
  }

  /* This loop to visit all it neighbors */
  for (neighbor = pDevice->neighbor1905_list.ll.next; neighbor; neighbor = neighbor->ll.next) {
    i5_dm_device_type *pDeviceTmp = i5Dm1905NeighborDeviceFind(neighbor);
    unsigned char found = 0;

    if (pDeviceTmp == NULL) {
      continue;
    }

    /* Don't process the another instance running on the same device as it will become loop */
    if (I5_IS_CTRLAGENT(pDeviceTmp->flags)) {
      continue;
    }

    /* Check if the device is visited or not. If not visit it */
    for (i = 0; i < *visit_index; i++) {
      if (memcmp(&visited[i * IEEE1905_MAC_ADDR_LEN], pDeviceTmp->DeviceId,
        IEEE1905_MAC_ADDR_LEN) == 0) {
        found = 1;
        break;
      }
    }

    if (found) {
      continue;
    }

    i5DmFindNeighborsParentDevice(pDeviceTmp, visited, visit_index, updated, update_index);
  }
}

/* Update the parent devices for all the devices in the network */
void i5DmUpdateParentDevice()
{
  i5_dm_device_type *pDeviceCtrl = i5_dm_network_topology.selfDevice;
  unsigned char *visited = NULL, *updated = NULL;
  unsigned int visit_index = 0, update_index = 0;

  /* Validate Arguments */
  if (!pDeviceCtrl) {
    return;
  }

  /* Allocated memory for updated and visited nodes. We update AL MAC of the device in visited
   * and updated list whenever we visite a node or update the parent of node
   */
  visited = (unsigned char*)malloc(IEEE1905_MAC_ADDR_LEN *
    i5_dm_network_topology.DevicesNumberOfEntries);
  if (!visited) {
    i5TraceDirPrint("Malloc error while allocating memory for visited nodes\n");
    goto end;
  }
  bzero(visited, IEEE1905_MAC_ADDR_LEN * i5_dm_network_topology.DevicesNumberOfEntries);

  updated = (unsigned char*)malloc(IEEE1905_MAC_ADDR_LEN *
    i5_dm_network_topology.DevicesNumberOfEntries);
  if (!updated) {
    i5TraceDirPrint("Malloc error while allocating memory for updated nodes\n");
    goto end;
  }
  bzero(updated, IEEE1905_MAC_ADDR_LEN * i5_dm_network_topology.DevicesNumberOfEntries);

  pDeviceCtrl->parentDevice = NULL;

  /* Mark Controller Device as Updated */
  eacopy(pDeviceCtrl->DeviceId, updated + (update_index * IEEE1905_MAC_ADDR_LEN));
  update_index++;

  i5DmFindNeighborsParentDevice(pDeviceCtrl, visited, &visit_index, updated, &update_index);

end:
  if (visited) {
    free(visited);
  }
  if (updated) {
    free(updated);
  }
}

/* strcat function with relloc buffer functionality in-built */
int i5_dm_strcat_with_realloc_buffer(char **outdata, int* outlen, int *totlen,
  int len_extend, char *tmpline)
{
  int ret = 0;
  char *tmp = NULL;

  if ((*totlen + strlen(tmpline) + 1) > *outlen) {
    *outlen += len_extend;
    tmp = (char*)realloc(*outdata, sizeof(char) * (*outlen));
    if (tmp == NULL) {
      i5TraceDirPrint("Malloc Failed for %d\n", (*outlen));
      ret = -1;
      goto end;
    }
    *outdata = tmp;
  }
  strncat(*outdata, tmpline, ((*outlen) - (*totlen) - 1));
  *totlen += strlen(tmpline);

end:
  return ret;
}

/* Convert to hex */
void i5_dm_bytes_to_hex(unsigned char* str, int strbuflen, unsigned char* utf8, int utf8buflen)
{
	char temp[3] = {0};
	uchar *src = str, *dst = utf8;
	int len = strbuflen, i, optlen;
	optlen = len < (utf8buflen-1) ? len : (utf8buflen-1);

	for (i = 0; i < optlen; i++) {
		bzero(temp, sizeof(temp));
		snprintf(temp, sizeof(temp), "%02X", (uchar)src[i]);
		*dst++ = temp[0];
		*dst++ = temp[1];
	}
}

/* Get the printable data model buffer for etxtended data model CLI command */
char *i5DmGetExtendedDataModelBuffer(unsigned int *MsgBuf_len)
{
  char *buf = NULL;
  char tmpBuf[4096] = {0}, mac_str[I5_MAC_STR_BUF_LEN], tmpchbuf[CHANSPEC_STR_LEN], chan_info[1024];
  unsigned char null_mac[MAC_ADDR_LEN] = {0};
  int buf_len = 4096, data_len = 0;
  i5_dm_device_type *device;
  i5_dm_interface_type *ifr;
  i5_dm_bss_type *bss;
  i5_dm_clients_type *client;
  i5_dm_legacy_neighbor_type *legacy;
  i5_dm_1905_neighbor_type *neighbor;
  time_t now;
  struct timeval cur_day_tm;
  char rcpiBuf[64];

  gettimeofday(&cur_day_tm, NULL);
  time(&now);

  buf = (char*)calloc(1, buf_len);
  if (buf == NULL) {
    i5TraceDirPrint("Malloc Failed for %d\n", buf_len);
    goto end;
  }

  /* For all device */
  for (device = i5_dm_network_topology.device_list.ll.next; device; device = device->ll.next) {
    bzero(tmpBuf, sizeof(tmpBuf));
    snprintf(tmpBuf, sizeof(tmpBuf), "\nDevice: " I5_MAC_DELIM_FMT " %s%s%s%s%s v%d\n",
           I5_MAC_PRM(device->DeviceId),
           I5_IS_REGISTRAR(device->flags) ? "Registrar" : "",
           I5_IS_MULTIAP_CONTROLLER(device->flags) ? " Controller" : "",
           I5_IS_MULTIAP_AGENT(device->flags) ? (I5_IS_CTRLAGENT(device->flags) ?
           " CtrlAgent" : " Agent") : "",
           I5_IS_DWDS(device->flags) ? " DWDS" : "",
           I5_IS_DEDICATED_BK(device->flags) ? " Dedicated" : "",
           device->profile);
    if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf), tmpBuf) == -1) {
      goto end;
    }

    bzero(tmpBuf, sizeof(tmpBuf));
    if (device->parentDevice) {
      snprintf(mac_str, sizeof(mac_str), I5_MAC_DELIM_FMT,
        I5_MAC_PRM(device->parentDevice->DeviceId));
    } else {
      snprintf(mac_str, sizeof(mac_str), I5_MAC_DELIM_FMT, I5_MAC_PRM(null_mac));
    }
    snprintf(tmpBuf, sizeof(tmpBuf), "Flags 0x%x dev_flags 0x%x PsockIfname %s ThroughputToParent %d "
      "ParentDev %s LastActive %.f Sec BHBand 0x%02x BSTABand 0x%02x\n BasicCap 0x%02x "
      "Changed %u Validated %d QueryFail %d QueryState %d state %d\n",
      device->flags, device->dev_flags, device->psock ? ((i5_socket_type*)device->psock)->u.sll.ifname : "NULL",
      device->macThroughPutCapacity, mac_str, difftime(now, device->active_time),
      device->bh_bss_band, device->bsta_band, device->BasicCaps, device->hasChanged,
      device->validated, device->numTopQueryFailures, device->queryState, device->state);
    if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf), tmpBuf) == -1) {
      goto end;
    }

    snprintf(tmpBuf, sizeof(tmpBuf), "Local Unit: 0x%02x APCAP: Unit 0x%02x MaxSPRules %d "
      "MaxVIDs %d\n",
      device->byte_cntr_unit, device->p2ApCap.byte_cntr_unit, device->p2ApCap.max_sp_rules,
      device->p2ApCap.max_vids);
    if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf), tmpBuf) == -1) {
      goto end;
    }

    /* For all interface */
    for (ifr = device->interface_list.ll.next; ifr; ifr = ifr->ll.next) {

      bzero(chan_info, sizeof(chan_info));
      if (I5_IS_IFR_WIRELESS(ifr->flags)) {
        wf_chspec_ntoa_ex(ifr->chanspec, tmpchbuf);
        snprintf(chan_info, sizeof(chan_info), " MAPFlags 0x%x Channel %s(0x%x) OpClass %d "
          "Band 0x%x TxPwr %d ChanUtil %d BSSID "I5_MAC_DELIM_FMT" PEER MLD "I5_MAC_DELIM_FMT" "
          "linkID %d assoc_bitmap 0x%x SelfMLD "I5_MAC_DELIM_FMT" ",
          ifr->mapFlags, tmpchbuf, ifr->chanspec, ifr->opClass, ifr->band, ifr->TxPowerLimit,
          ifr->ifrMetric.chan_util, I5_MAC_PRM(ifr->bssid), I5_MAC_PRM(ifr->bsta_peer_mld),
          ifr->link_id, ifr->assoc_link_bitmap, I5_MAC_PRM(ifr->self_mld_addr));
      }

      bzero(tmpBuf, sizeof(tmpBuf));
      snprintf(tmpBuf, sizeof(tmpBuf), "  Interface: "I5_MAC_DELIM_FMT" %s (%s) %s%s "
        "Flags 0x%x\n",
        I5_MAC_PRM(ifr->InterfaceId), (ifr->Status == 2) ? "DOWN" : "UP",
        i5UtilsGetNameForMediaType(ifr->MediaType),
        strlen(ifr->ifname) > 0 ? ifr->ifname : "", chan_info,
        ifr->flags);
        if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
          tmpBuf) == -1) {
          goto end;
        }

        /* If it has media specific info then print it */
        if (ifr->MediaSpecificInfoSize) {
          bzero(tmpBuf, sizeof(tmpBuf));
          snprintf(tmpBuf, sizeof(tmpBuf),
            "      MediaSpecificInfo: Size %d %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x\n",
            ifr->MediaSpecificInfoSize, ifr->MediaSpecificInfo[0], ifr->MediaSpecificInfo[1],
            ifr->MediaSpecificInfo[2], ifr->MediaSpecificInfo[3], ifr->MediaSpecificInfo[4],
            ifr->MediaSpecificInfo[5], ifr->MediaSpecificInfo[6], ifr->MediaSpecificInfo[7],
            ifr->MediaSpecificInfo[8], ifr->MediaSpecificInfo[9]);
          if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
            tmpBuf) == -1) {
            goto end;
          }
        }

        /* For all BSS */
        for (bss = ifr->bss_list.ll.next; bss; bss = bss->ll.next) {
          bzero(tmpBuf, sizeof(tmpBuf));
          snprintf(tmpBuf, sizeof(tmpBuf), "      BSS: " I5_MAC_DELIM_FMT " SSID %s "
            "MapFlags  0x%x %s Flags 0x%x ESP 0x%x ESP IE[0x%x %x %x] MLDUnit %d "
            "MLDAddr "I5_MAC_DELIM_FMT" %s\n",
            I5_MAC_PRM(bss->BSSID), bss->ssid.SSID, bss->mapFlags, bss->ifname, bss->flags,
            bss->APMetric.include_bit_esp, bss->APMetric.esp_ac_be[0], bss->APMetric.esp_ac_be[1],
            bss->APMetric.esp_ac_be[2], bss->mld_unit, I5_MAC_PRM(bss->mld_addr),
            (I5_BSS_IS_MLO_ENAB(bss) ? "MLO" : (I5_BSS_IS_PSEUDO_MLO_ENAB(bss) ?
            "Pseudo MLO" : "")));
          if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
            tmpBuf) == -1) {
            goto end;
          }

          /* For all BSS */
          for (client = bss->client_list.ll.next; client; client = client->ll.next) {
            unsigned short time_elapsed;

            time_elapsed = (unsigned short)(cur_day_tm.tv_sec - client->assoc_tm.tv_sec);
            bzero(tmpBuf, sizeof(tmpBuf));
            snprintf(tmpBuf, sizeof(tmpBuf), "          Client: " I5_MAC_DELIM_FMT " "
              "in network %d Sec %sAssocFrLen %d Flags 0x%x MLD: "I5_MAC_DELIM_FMT" Mode: 0x%x "
              "%s\n",
              I5_MAC_PRM(client->mac), time_elapsed, I5_IS_BSS_STA(client->flags) ? "bSTA ": "",
              client->assoc_frame_len, client->flags, I5_MAC_PRM(client->sta_mld),
              I5_CLIENT_IS_MLO(client) ? client->mld_conf->mld_mode : 0,
              (I5_CLIENT_IS_MLO(client) ? "MLO" : (I5_CLIENT_IS_PSEUDO_MLO(client) ?
              "Pseudo MLO" : "")));
            if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
              tmpBuf) == -1) {
              goto end;
            }

            bzero(tmpBuf, sizeof(tmpBuf));
            bzero(rcpiBuf, sizeof(rcpiBuf));
            if(I5_CLIENT_IS_MLO(client)) {
              snprintf(rcpiBuf, sizeof(rcpiBuf), "[%d %d %d %d]",
                client->link_metric.rcpi[0], client->link_metric.rcpi[1],
              client->link_metric.rcpi[2], client->link_metric.rcpi[3]);
            } else {
              snprintf(rcpiBuf, sizeof(rcpiBuf), "%d", client->link_metric.rcpi[0]);
            }
            snprintf(tmpBuf, sizeof(tmpBuf), "                ExtraInfo: Delta %d Drate %d "
              "Urate %d rcpi %s BS %llu BR %llu PS %u PR %u TxE %u RxE %u Retry %u\n",
              client->link_metric.delta, client->link_metric.downlink_rate,
              client->link_metric.uplink_rate, rcpiBuf,
              client->traffic_stats.bytes_sent, client->traffic_stats.bytes_recv,
              client->traffic_stats.packets_sent, client->traffic_stats.packets_recv,
              client->traffic_stats.tx_packet_err, client->traffic_stats.rx_packet_err,
              client->traffic_stats.retransmission_count);
            if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
              tmpBuf) == -1) {
              goto end;
            }
            if (I5_CLIENT_IS_ANY_MLO(client)) {
              i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

              foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
                client->mld_conf->affiliated_stas) {
                bzero(tmpBuf, sizeof(tmpBuf));
                snprintf(tmpBuf, sizeof(tmpBuf), "                Affliated STA: "I5_MAC_DELIM_FMT
                  " BSS : "I5_MAC_DELIM_FMT" tx_rate %u rx_rate %u LnkID %d\n",
                  I5_MAC_PRM(affiliated_sta->sta_mac), I5_MAC_PRM(affiliated_sta->bssid),
                  affiliated_sta->affiliated_metric.tx_rate,
                  affiliated_sta->affiliated_metric.rx_rate, affiliated_sta->link_id);
                if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
                  tmpBuf) == -1) {
                  goto end;
                }
              }
            }
          }
        }
    }

    /* For all legacy Neighbors */
    for (legacy = device->legacy_list.ll.next; legacy; legacy = legacy->ll.next) {
      bzero(tmpBuf, sizeof(tmpBuf));
      snprintf(tmpBuf, sizeof(tmpBuf), "  Legacy Neighbor: LcIf " I5_MAC_DELIM_FMT " , "
        "NbIf " I5_MAC_DELIM_FMT " state %d\n",
        I5_MAC_PRM(legacy->LocalInterfaceId), I5_MAC_PRM(legacy->NeighborInterfaceId),
        legacy->state);
      if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
        tmpBuf) == -1) {
        goto end;
      }
    }

    /* For all 1905 Neighbors */
    for (neighbor = device->neighbor1905_list.ll.next; neighbor; neighbor = neighbor->ll.next) {
      bzero(tmpBuf, sizeof(tmpBuf));
      snprintf(tmpBuf, sizeof(tmpBuf), "  Neighbor: LcIf " I5_MAC_DELIM_FMT ", "
        "NbAL " I5_MAC_DELIM_FMT ", NbIf " I5_MAC_DELIM_FMT ", Bridge %d, (via %s/%d) State %d\n",
        I5_MAC_PRM (neighbor->LocalInterfaceId), I5_MAC_PRM (neighbor->Ieee1905Id),
        I5_MAC_PRM(neighbor->NeighborInterfaceId), neighbor->IntermediateLegacyBridge,
        neighbor->localIfname, neighbor->localIfindex, neighbor->state);
      if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
        tmpBuf) == -1) {
        goto end;
      }

      bzero(tmpBuf, sizeof(tmpBuf));
      snprintf(tmpBuf, sizeof(tmpBuf), "      MacThroughputCapacity=%d, linkAvailability=%d, "
        "TxErr=%d, TxPkts=%d, phyRate=%d, RxPkts=%d, RxErr=%d, rssi=%d\n",
        neighbor->metric.macThroughPutCapacity, neighbor->metric.linkAvailability,
        neighbor->metric.txPacketErrors, neighbor->metric.transmittedPackets,
        neighbor->metric.phyRate, neighbor->metric.receivedPackets, neighbor->metric.rxPacketErrors,
        neighbor->metric.rssi);
      if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf),
        tmpBuf) == -1) {
        goto end;
      }
    }
  }

  if (i5_dm_network_topology.selfDevice) {
    snprintf(mac_str, sizeof(mac_str), I5_MAC_DELIM_FMT,
      I5_MAC_PRM(i5_dm_network_topology.selfDevice->DeviceId));
  } else {
    snprintf(mac_str, sizeof(mac_str), I5_MAC_DELIM_FMT, I5_MAC_PRM(null_mac));
  }

  bzero(tmpBuf, sizeof(tmpBuf));
  snprintf(tmpBuf, sizeof(tmpBuf), "\nTotal %d SelfDev %s ConfigFlags 0x%x LastMsgId 0x%04x "
    "DevMode 0x%x\n",
    i5_dm_network_topology.DevicesNumberOfEntries,
    mac_str, i5_config.flags, i5_config.last_message_identifier, i5_config.device_mode);
  if (i5_dm_strcat_with_realloc_buffer(&buf, &buf_len, &data_len, sizeof(tmpBuf), tmpBuf) == -1) {
    goto end;
  }

  if (MsgBuf_len) {
    *MsgBuf_len = buf_len;
  }

  return buf;

end:
  if (buf) {
    free(buf);
  }
  return NULL;
}

/* Extract Number of Channels and Channel List from rc_map for given Operating Class */
i5_dm_rc_chan_map_type *i5DmGetChannelListFmRCMap(unsigned char curr_opclass)
{
  unsigned int reg_class_count = 0, idx_regcls = 0;
  i5_dm_rc_chan_map_type *rc_chan_map;

  /* Get Global Regulatory Class to Channel Mapping */
  rc_chan_map = i5DmGetRCChannelMap(&reg_class_count);

  /* Find Operating Class and its Channels from rc_map */
  for (idx_regcls = 0; idx_regcls < reg_class_count; idx_regcls++) {

    /* Compare Capability Rclass with rc_map's Rclass */
    if (curr_opclass == rc_chan_map[idx_regcls].regclass) {
      return(&rc_chan_map[idx_regcls]);
    }
  }

  i5TraceError("Invalid regclass: %d\n", curr_opclass);
  return NULL;
}

/* Set Interface Flag Channel Scan is Running */
void I5DmSetChScanRunning(i5_dm_interface_type *i5_ifr, t_I5_CHSCAN_TYPE scan_type, t_I5_CHSCAN_STATUS status)
{
  i5TraceInfo("Channel Scan : Curr_State[%s] New_State[%s] Curr_Type[%s] New_Type[%s]\n",
    I5_IS_CHSCAN_RUNNING(i5_ifr->flags) ? "RUNNING" : "STOPPED",
    (status == I5_CHSCAN_RUNNING) ? "RUN" : "STOP",
    I5_IS_CHSCAN_ONBOOT(i5_ifr->flags) ? "ONBOOT" : "REQUESTED",
    (scan_type == I5_CHSCAN_ONBOOT) ? "ONBOOT" : "REQUESTED");

  if (scan_type == I5_CHSCAN_ONBOOT) {
    i5_ifr->flags = (status == I5_CHSCAN_RUNNING) ? (i5_ifr->flags | I5_FLAG_IFR_CHSCAN_ONBOOT) :
      (i5_ifr->flags & (~I5_FLAG_IFR_CHSCAN_ONBOOT));
  }

  i5_ifr->flags = (status == I5_CHSCAN_RUNNING) ? (i5_ifr->flags | I5_FLAG_IFR_CHSCAN_RUNNING) :
    (i5_ifr->flags & (~I5_FLAG_IFR_CHSCAN_RUNNING));
}

/* If Operating Class is Found, Return Success = 1, else Failure = 0 */
int i5DmISOperatingClassSupported(i5_dm_interface_type *pdmif, unsigned char in_opclass)
{
  int ret = 0, num_of_opclass = 0, num_of_chan = 0;
  int idx_opclass = 0, idx_list = 1;
  ieee1905_channel_scan_caps_type *ChScanCaps = &pdmif->ApCaps.ChScanCaps;
  unsigned char curr_opclass;

  /* Extract Number of Operating Classes : value of 0th element */
  num_of_opclass = ChScanCaps->List[0];

  /* Extract details of each Operating Class */
  for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++) {

    num_of_chan = 0;

    /* Extract Currnet Operating class Octet */
    curr_opclass = ChScanCaps->List[idx_list];
    idx_list++;

    /* If Operating Class is Found, Return Success */
    if (curr_opclass == in_opclass) {
      ret = 1;
      goto end;
    }

    /* Extract Number of Channels Octet */
    num_of_chan = ChScanCaps->List[idx_list];
    idx_list++;

    if (num_of_chan > 0) {
      /* Increament Channels Octets */
      idx_list += num_of_chan;
    }
  }

end:
  i5TraceInfo("IFR[%s] opclass[%d] Supported[%s]\n",
    pdmif->wlParentName, in_opclass, ret ? "YES" :"NO");

  /* If Operating Class is not Found, Return Failure */
  return ret;
}

/* If Channel found in Operating Class, Return Success = 1, else Failure = 0 */
int i5DmISChannelSupported(i5_dm_interface_type *pdmif, unsigned char in_opclass, unsigned char in_channel)
{
  int ret = 0, num_of_opclass = 0, num_of_chan = 0;
  int idx_opclass = 0, idx_chan = 0, idx_list = 1;
  ieee1905_channel_scan_caps_type *ChScanCaps = &pdmif->ApCaps.ChScanCaps;
  i5_dm_rc_chan_map_type *rc_chan_map;
  unsigned char curr_opclass;
  uint8 per_opclass_chanlist[IEEE1905_80211_CHAN_PER_REGCLASS];

  /* Extract Number of Operating Classes : value of 0th element */
  num_of_opclass = ChScanCaps->List[0];

  /* Extract details of each Operating Class */
  for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++) {

    num_of_chan = 0;

    /* Extract Currnet Operating class Octet */
    curr_opclass = ChScanCaps->List[idx_list];
    idx_list++;

    /* Extract Number of Channels Octet */
    num_of_chan = ChScanCaps->List[idx_list];
    idx_list++;

    /* If Operating Class is not matching, skip to next Operating Class */
    if (curr_opclass != in_opclass) {

      if (num_of_chan > 0) {
        /* Increament Channels Octets */
        idx_list += num_of_chan;
      }
      continue;
    }

    /* If All Chanspecs in Current Operating class are present, Number of Channels
     * Octet in ChScanCaps, will be = 0, and Channel List will be empty.
     * We have to take Channel List from rc_map in this case.
     */
    if (num_of_chan <= 0) {

      /* Extract Number of Channels and Channel List from rc_map for given Operating Class */
      rc_chan_map = i5DmGetChannelListFmRCMap(curr_opclass);
      if (!rc_chan_map) {
        i5TraceError("Invalid regclass: %d\n", curr_opclass);
        continue;
      }
      memcpy(per_opclass_chanlist, &(rc_chan_map->channel[0]), rc_chan_map->count);
      num_of_chan = rc_chan_map->count;

    } else {

      /* Extract Channel List Octets from Channel Scan Capabilities */
      memcpy(per_opclass_chanlist, &(ChScanCaps->List[idx_list]), num_of_chan);
      idx_list += num_of_chan;

    }

    /* Extract details of each Channel */
    for (idx_chan = 0; idx_chan < num_of_chan; idx_chan++) {

      /* If In Channel is Found in Operating Class, Return Success */
      if (per_opclass_chanlist[idx_chan] == in_channel) {
        ret = 1;
	goto end;
      }

    }

    /* If Channel is not Found in Operating Class, Return Failure */
    ret = 0;
    goto end;

  }

end:
  i5TraceInfo("IFR[%s] opclass[%d] channel[%d] Supported[%s]\n",
    pdmif->wlParentName, in_opclass, in_channel, ret ? "YES" :"NO");

  /* If Operating Class is not Found, Return Failure */
  return ret;
}

/* Create an Empty Channel Scan Result Item, and Append it to Channel Scan Result List */
ieee1905_chscan_result_item * i5DmAppendEmptyChScanResult(unsigned char *radio_mac, unsigned char curr_opclass,
  unsigned char curr_channel, unsigned char scan_status_code, ieee1905_chscan_report_msg *chscan_rpt)
{
  /* Allocate chscan_result_item structure */
  ieee1905_chscan_result_item *result_item =
    (ieee1905_chscan_result_item *)malloc(sizeof(*result_item));
  if (!result_item) {
    i5TraceDirPrint("malloc error\n");
    return NULL;
  }
  bzero(result_item, sizeof(*result_item));

  i5TraceInfo("Channel Scan Result : radio[" I5_MAC_DELIM_FMT "] opclass[%d] channel[%d] "
    "scan_status_code[%d] Appended\n", I5_MAC_PRM(radio_mac), curr_opclass,
    curr_channel, scan_status_code);

  /* Fill Current Radio mac address */
  eacopy(radio_mac, result_item->radio_mac);

  /* Fill Current Operating Class Value */
  result_item->opclass = curr_opclass;

  /* Fill Current Channel Value */
  result_item->channel = curr_channel;

  /* Fill Scan Status Code */
  result_item->scan_status_code = scan_status_code;

  /* Initialize Length of Timestamp Octets */
  result_item->timestamp_length = 0;

  /* Initialize Timestamp Octets */
  bzero(result_item->timestamp, sizeof(result_item->timestamp));

  /* Initialize Utilization : Utilization measured by the radio for this 20 MHz channel */
  result_item->utilization = 0;

  /* Initialize Noise : An indicator of the average radio noise plus interference power */
  result_item->noise = 0;

  /* Initialize Number of Neighbors */
  result_item->num_of_neighbors = 0;

  /* Initialize List of Neighbors */
  ieee1905_glist_init(&result_item->neighbor_list);

  /* Initialize Aggregate Scan Duration */
  result_item->aggregate_scan_duration = 0;

  /* Initialize Channel Scan Result TLV Flags : Scan Type */
  result_item->chscan_result_flag = 0;

  /* Initialize Channel Scan Start and End Time-Stamps */
  result_item->ts_scan_start = time(NULL);
  result_item->ts_scan_end   = time(NULL);

  /* Initialize Result Interpretation Fields used by Controller */
  bzero(result_item->ifname, sizeof(result_item->ifname));
  result_item->chanspec_20 = 0;
  bzero(&result_item->pry_info, sizeof(result_item->pry_info));

  /* Append result_item to Channel Scan Result list for Self Device and Increament result count */
  ieee1905_glist_append(&chscan_rpt->chscan_result_list, (dll_t*)result_item);
  chscan_rpt->num_of_results++;

  return result_item;
}

/* Create Channel Scan Request Object in Self Device for OnBoot Scan */
int i5DmCreateChScanRequestFmCapabilities(ieee1905_chscan_req_msg *chscan_req)
{
  int ret = -1;
  i5_dm_device_type *pDeviceCtrl = i5_dm_network_topology.selfDevice;
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_channel_scan_caps_type *ChScanCaps = NULL;
  i5_dm_rc_chan_map_type *rc_chan_map;
  int idx_opclass = 0, idx_list = 1, num_of_radios = 0, i = 0;
  ieee1905_per_radio_opclass_list *radio_info = NULL;
  ieee1905_per_opclass_chan_list *opclass_info = NULL;

  /* Validate Arguments */
  if (!pDeviceCtrl) {
    return -1;
  }

  /* Initialize Channel Scan Request list */
  bzero(chscan_req, sizeof(*chscan_req));
  chscan_req->num_of_radios = 0;
  ieee1905_glist_init(&chscan_req->radio_list);

  /* Extract details of each Radio */
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pDeviceCtrl->interface_list) {

    /* Do below operation only for Wireless interfaces */
    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }

    /* Allocate per_radio_opclass Info structure */
    radio_info = (ieee1905_per_radio_opclass_list*)malloc(sizeof(*radio_info));
    if (!radio_info) {
      i5TraceDirPrint("malloc error\n");
      goto end;
    }
    bzero(radio_info, sizeof(*radio_info));
    radio_info->supported = 1;
    eacopy(pdmif->InterfaceId, radio_info->radio_mac);
    /* Initialize opclass list */
    ieee1905_glist_init(&radio_info->opclass_list);

    ChScanCaps = &pdmif->ApCaps.ChScanCaps;
    idx_list = 1;

    /* Extract & Update Number of Operating Classes : value of 0th element */
    radio_info->num_of_opclass = ChScanCaps->List[0];

    i5TraceInfo("IFR[%s] radio_supported[%d] num_of_opclass[%d]\n",
      pdmif->wlParentName, radio_info->supported, radio_info->num_of_opclass);

    /* Extract details of each Operating Class */
    for (idx_opclass = 0; idx_opclass < radio_info->num_of_opclass; idx_opclass++) {

      /* Allocate per_opclass_chan Info structure */
      opclass_info = (ieee1905_per_opclass_chan_list *)malloc(sizeof(*opclass_info));
      if (!opclass_info) {
        i5TraceDirPrint("malloc error\n");
        goto end;
      }
      bzero(opclass_info, sizeof(*opclass_info));
      opclass_info->supported = 1;

      /* Extract Currnet Operating class Octet */
      opclass_info->opclass_val = ChScanCaps->List[idx_list];
      idx_list++;

      /* Extract Number of Channels Octet */
      opclass_info->num_of_channels = ChScanCaps->List[idx_list];
      idx_list++;

      i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] opclass_supported[%d]\n",
        pdmif->wlParentName, opclass_info->opclass_val, opclass_info->num_of_channels,
        opclass_info->supported);

      /* If All Chanspecs in Current Operating class are present, Number of Channels
           * Octet in ChScanCaps, will be = 0, and Channel List will be empty.
           * We have to take Channel List from rc_map in this case.
           */
      if (opclass_info->num_of_channels <= 0) {

        /* Extract Number of Channels and Channel List from rc_map for given Operating Class */
        rc_chan_map = i5DmGetChannelListFmRCMap(opclass_info->opclass_val);
        if (!rc_chan_map) {
          i5TraceError("Invalid regclass: %d\n", opclass_info->opclass_val);
          free(opclass_info);
          continue;
        }
        memcpy(opclass_info->chan_list, &(rc_chan_map->channel[0]), rc_chan_map->count);
        for (i = 0; i < rc_chan_map->count; i++) {
          setbit(&opclass_info->supported_chan_list, i);
          setbit(&opclass_info->scan_required, i);
        }
        opclass_info->num_of_channels = rc_chan_map->count;

      } else {

        /* Extract Channel List Octets from Channel Scan Capabilities */
        memcpy(opclass_info->chan_list, &(ChScanCaps->List[idx_list]), opclass_info->num_of_channels);
        for (i = 0; i < opclass_info->num_of_channels; i++) {
          setbit(&opclass_info->supported_chan_list, i);
          setbit(&opclass_info->scan_required, i);
        }
        idx_list += opclass_info->num_of_channels;

      }

      /* Extract details of each Channel */
      int idx_chan = 0;
      for (idx_chan = 0; idx_chan < opclass_info->num_of_channels; idx_chan++) {

        i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] supported_chans[%s] scan_req[%s] chan[%d]=[%d]\n",
          pdmif->wlParentName, opclass_info->opclass_val, opclass_info->num_of_channels,
          isset(&opclass_info->supported_chan_list, idx_chan) ? "Y" : "N",
          isset(&opclass_info->scan_required, idx_chan) ? "Y" : "N",
          idx_chan, opclass_info->chan_list[idx_chan]);
      }

      /* Append per_radio_opclass Info structure */
      ieee1905_glist_append(&radio_info->opclass_list, (dll_t*)opclass_info);

    } /* end of for idx_opclass = 0 */

    /* Append per_radio_opclass Info structure */
    ieee1905_glist_append(&chscan_req->radio_list, (dll_t*)radio_info);

    num_of_radios++;

  } /* end of foreach_i5glist_item pdmif */

  /* Update Number of radios : upon which channel scans are requested : Fill now */
  chscan_req->num_of_radios = num_of_radios;
  ret = 0;

end:
  if (ret != 0) {
    if (radio_info) {
      i5DmGlistCleanup(&radio_info->opclass_list);
      free(radio_info);
    }
    i5DmChannelScanRequestInfoFree(chscan_req);
  }

  return ret;
}

/* Create Empty Channel Scan Results in this Device to send Result for Requested Channel Scan - Stored */
int i5DmStoreEmptyChScanResultsFmCapabilities(i5_dm_device_type *pDeviceCtrl)
{
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_channel_scan_caps_type *ChScanCaps = NULL;
  i5_dm_rc_chan_map_type *rc_chan_map;
  int num_of_opclass = 0, num_of_chan = 0;
  int idx_opclass = 0, idx_chan = 0, idx_list = 1;
  unsigned char curr_opclass;
  uint8 per_opclass_chanlist[IEEE1905_80211_CHAN_PER_REGCLASS];

  /* Validate Arguments */
  if (!pDeviceCtrl) {
    return -1;
  }

  /* Extract details of each Radio */
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pDeviceCtrl->interface_list) {

    /* Do below operation only for Wireless interfaces or valid channel cap or if it is not done */
    if (!I5_IS_IFR_WIRELESS(pdmif->flags) || !pdmif->ApCaps.ChScanCaps.Valid ||
      I5_IS_INIT_STORED_SCAN_RES(pdmif->flags)) {
      continue;
    }

    ChScanCaps = &pdmif->ApCaps.ChScanCaps;
    idx_list = 1;

    /* Extract Number of Operating Classes : value of 0th element */
    num_of_opclass = ChScanCaps->List[0];

    i5TraceInfo("IFR[%s] num_of_opclass[%d]\n", pdmif->wlParentName, num_of_opclass);

    /* Extract details of each Operating Class */
    for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++) {

      bzero(per_opclass_chanlist, sizeof(per_opclass_chanlist));

      /* Extract Currnet Operating class Octet */
      curr_opclass = ChScanCaps->List[idx_list];
      idx_list++;

      /* Extract Number of Channels Octet */
      num_of_chan = ChScanCaps->List[idx_list];
      idx_list++;

      /* If All Chanspecs in Current Operating class are present, Number of Channels
           * Octet in ChScanCaps, will be = 0, and Channel List will be empty.
           * We have to take Channel List from rc_map in this case.
           */
      if (num_of_chan <= 0) {

        /* Extract Number of Channels and Channel List from rc_map for given Operating Class */
        rc_chan_map = i5DmGetChannelListFmRCMap(curr_opclass);
        if (!rc_chan_map) {
          i5TraceError("Invalid regclass: %d\n", curr_opclass);
          continue;
        }
        memcpy(per_opclass_chanlist, &(rc_chan_map->channel[0]), rc_chan_map->count);
        num_of_chan = rc_chan_map->count;

      } else {

        /* Extract Channel List Octets from Channel Scan Capabilities */
        memcpy(per_opclass_chanlist, &(ChScanCaps->List[idx_list]), num_of_chan);
        idx_list += num_of_chan;

      }

      i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d]\n",
        pdmif->wlParentName, curr_opclass, num_of_chan);

      /* Extract details of each Channel */
      for (idx_chan = 0; idx_chan < num_of_chan; idx_chan++) {

        ieee1905_chscan_result_item *result_item = NULL;

        /* Find Existing Channel Scan Result Item */
        result_item = i5DmFindChannelInScanResult(&pDeviceCtrl->stored_chscan_results,
          curr_opclass, per_opclass_chanlist[idx_chan]);
        if (!result_item) {

          /* Create an Empty Channel Scan Result Item, and Append it to Channel Scan Result List */
          i5DmAppendEmptyChScanResult(pdmif->InterfaceId, curr_opclass,
            per_opclass_chanlist[idx_chan], MAP_CHSCAN_STATUS_UNCOMPLETE,
            &pDeviceCtrl->stored_chscan_results);
        }

      } /* end of for idx_chan = 0 */

    } /* end of for idx_opclass = 0 */

    pdmif->flags |= I5_FLAG_IFR_INIT_STORED_SCAN_RES;

  } /* end of foreach_i5glist_item pdmif */

  return 0;
}

/* Create Empty Channel Scan Results from received Channel Scan Request Structure */
int i5DmCreateEmptyChScanResultsFmRequest(ieee1905_chscan_req_msg *chscan_req,
  ieee1905_chscan_report_msg *chscan_rpt, unsigned char in_status_code)
{
  i5_dm_device_type *self_device = i5_dm_network_topology.selfDevice;
  ieee1905_per_radio_opclass_list *radio_info = NULL;
  ieee1905_per_opclass_chan_list *opclass_info = NULL;
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_channel_scan_caps_type *ChScanCaps = NULL;
  int idx_chan = 0, radio_onboot_scan = 0, radio_busy_or_req_soon = 0;
  ieee1905_chscan_result_item *fild_p = NULL;
  i5_dm_rc_chan_map_type *rc_chan_map;

  bzero(chscan_rpt, sizeof(*chscan_rpt));

  /* Initialize List of Channel Scan Results */
  ieee1905_glist_init(&chscan_rpt->chscan_result_list);

  if (!chscan_req->num_of_radios) {
    i5TraceError("Channel scan request msg does not have radios.\n");
    return 0;
  }

  /* Go Through details for each Radio */
  foreach_iglist_item(radio_info, ieee1905_per_radio_opclass_list, chscan_req->radio_list) {

    radio_onboot_scan = 0;

    /* Check if Radio is available in Multi-AP Agent topology */
    pdmif = i5DmInterfaceFind(self_device, radio_info->radio_mac);

    if (pdmif == NULL) {
      radio_info->supported = 0;
      i5TraceError("Radio ["I5_MAC_DELIM_FMT"] not Supported for Channel Scan.\n",
        I5_MAC_PRM(radio_info->radio_mac));
      if (i5DmIsMacNull(radio_info->radio_mac)) {
        continue;
      }
      goto create_scan_results_for_radio;
    }

    i5TraceInfo("IFR[%s] supported[%d]\n", pdmif->wlParentName, (pdmif == NULL) ? 0 : 1);

    ChScanCaps = &pdmif->ApCaps.ChScanCaps;

    i5TraceInfo("Fresh_Scan_Required[%s] Agent_Support_On-Boot[%s]\n",
      (chscan_req->chscan_req_msg_flag & MAP_CHSCAN_REQ_FRESH_SCAN) ? "YES" : "NO",
      (ChScanCaps->chscan_cap_flag & MAP_CHSCAN_CAP_ONBOOT_ONLY) ? "ONBOOT" : "FRESH");

    /* Check If Fresh Scan is Required in Request, But This Agent only Support On-Boot Scan */
    if ((ChScanCaps->chscan_cap_flag & MAP_CHSCAN_CAP_ONBOOT_ONLY) &&
      (chscan_req->chscan_req_msg_flag & MAP_CHSCAN_REQ_FRESH_SCAN)) {

      radio_onboot_scan = 1;
      i5TraceError("Device Only Support On Boot Channel Scan.\n");
      goto create_scan_results_for_radio;
    }

    /* Check If { FRESH } Scan is is Requested, But Radio is BUSY OR Request is TOO SOON */
    if (((in_status_code == MAP_CHSCAN_STATUS_RADIO_BUSY) ||
      (in_status_code == MAP_CHSCAN_STATUS_REQ_SOON)) &&
      (chscan_req->chscan_req_msg_flag & MAP_CHSCAN_REQ_FRESH_SCAN)) {

      radio_busy_or_req_soon = 1;
      i5TraceError("Radio too busy to perform Channel Scan. OR Request Too Soon. "
        "In_Status[%d]\n", in_status_code);
      goto create_scan_results_for_radio;
    }

    i5TraceInfo("Scan_Required[%s] num_of_opclass[%d]\n",
      (chscan_req->chscan_req_msg_flag & MAP_CHSCAN_REQ_FRESH_SCAN) ? "FRESH" : "STORED",
      radio_info->num_of_opclass);

    /* Check If Fresh Scan Not Requied, Number of Operating Classes should be = 0
     * Copy Empty Channel Scan Results from Stored Scan Results
     */
    if (!(chscan_req->chscan_req_msg_flag & MAP_CHSCAN_REQ_FRESH_SCAN) &&
      (radio_info->num_of_opclass == 0)) {

      /* Validity Check for Existance of stored_chscan_results in Self Device */
      if (self_device->stored_chscan_results.num_of_results <= 0) {

        /* Skip to next Radio */
        continue;
      }

      /* Find this Radio in Stored Results in Self Device, And Add all Results in Out Result List */
      foreach_iglist_item(fild_p, ieee1905_chscan_result_item, self_device->stored_chscan_results.chscan_result_list) {

        /* Skip the Results with Non-Matching Radios */
        if (memcmp(radio_info->radio_mac, fild_p->radio_mac, sizeof(radio_info->radio_mac))!= 0) {
          /* Skip to next Result */
          continue;
        }

        /* Create a Channel Scan Result Item as UnComplete, and Append it to Channel Scan Result List */
        i5DmAppendEmptyChScanResult(fild_p->radio_mac, fild_p->opclass,
          fild_p->channel, MAP_CHSCAN_STATUS_UNCOMPLETE, chscan_rpt);
      }

      /* Skip to next Radio */
      continue;

    } /* end of If not Fresh Scan */

create_scan_results_for_radio:
    /* Go Through details for each Operating Class */
    foreach_iglist_item(opclass_info, ieee1905_per_opclass_chan_list, radio_info->opclass_list) {

      int all_chans = 0, ch_count = 0;
      rc_chan_map = NULL;

      if (!opclass_info) {
        i5TraceError("Uninitialized opclass_list\n");
        break;
      }

      /* If Number of Channels == 0. Add all the supported channels in this Operating Class */
      if (opclass_info->num_of_channels == 0) {

	all_chans = 1;

        /* Extract Number of Channels and Channel List from rc_map for given Operating Class */
        rc_chan_map = i5DmGetChannelListFmRCMap(opclass_info->opclass_val);
        if (!rc_chan_map) {
          i5TraceError("Invalid regclass: %d\n", opclass_info->opclass_val);
          continue;
        }

      } /* end of If opclass_info->num_of_channels == 0 */

      /* Find out Total Channel Count in this Operating Class */
      ch_count = (all_chans) ? rc_chan_map->count : opclass_info->num_of_channels;

      i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] opclass_supported[%d]\n",
        pdmif ? pdmif->wlParentName: "NULL", opclass_info->opclass_val, opclass_info->num_of_channels,
        opclass_info->supported);

      /* Go Through details for each Channel */
      for (idx_chan = 0; idx_chan < ch_count; idx_chan++) {

	/* Find out Current Channel in this List of Channels */
	int curr_channel = (all_chans) ? rc_chan_map->channel[idx_chan] :
	  opclass_info->chan_list[idx_chan];

        i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] supported_chans[%s] scan_req[%s] chan[%d]=[%d]\n",
          pdmif ? pdmif->wlParentName: "NULL", opclass_info->opclass_val, opclass_info->num_of_channels,
          isset(&opclass_info->supported_chan_list, idx_chan) ? "Y" : "N",
          isset(&opclass_info->scan_required, idx_chan) ? "Y" : "N",
          idx_chan, opclass_info->chan_list[idx_chan]);

        /* If Radio MAC, Operating Class or Channel is not Supported */
        if (!radio_info->supported || !opclass_info->supported ||
          (!all_chans && !isset(&opclass_info->supported_chan_list, idx_chan))) {

          /* Create a Channel Scan Result Item as Unsupported, and Append it to Channel Scan Result List */
          i5DmAppendEmptyChScanResult(radio_info->radio_mac, opclass_info->opclass_val,
            curr_channel, MAP_CHSCAN_STATUS_UNSUPPORTED, chscan_rpt);

          /* Skip to next Channel */
          continue;
	}

        /* If Fresh Scan is Required in Request, But This Agent only Support On-Boot Scan */
        if (radio_onboot_scan) {

          /* Create a Channel Scan Result Item as OnBootOnly, and Append it to Channel Scan Result List */
          i5DmAppendEmptyChScanResult(radio_info->radio_mac, opclass_info->opclass_val,
            curr_channel, MAP_CHSCAN_STATUS_ONLY_ONBOOT, chscan_rpt);

          /* Skip to next Channel */
          continue;
        }

        /* If { FRESH } Scan is is Requested, But Radio is BUSY OR Request is TOO SOON */
        if (radio_busy_or_req_soon) {

          /* Create a ChScan Result Item as RadioBusy or ScanTooSoon, Append to Result List */
          i5DmAppendEmptyChScanResult(radio_info->radio_mac, opclass_info->opclass_val,
            curr_channel, in_status_code, chscan_rpt);

          /* Skip to next Channel */
          continue;
        }

        /* Create a Channel Scan Result Item as UnComplete, and Append it to Channel Scan Result List */
        i5DmAppendEmptyChScanResult(radio_info->radio_mac, opclass_info->opclass_val,
          curr_channel, MAP_CHSCAN_STATUS_UNCOMPLETE, chscan_rpt);

      } /* end of for idx_chan = 0 */

    } /* end of foreach_iglist_item opclass_info */

  } /* end of foreach_iglist_item radio_info */

  return 0;
}

/* Append Neighbor List Item, using Stored Result Item in Self Device */
int i5DmAppendStoredChScanResultNbr(ieee1905_chscan_result_item *emt_p,
  ieee1905_chscan_result_item *fild_p)
{
  ieee1905_chscan_result_nbr_item *fild_nbr_p = NULL, *emt_nbr_p = NULL;

  /* Fill Empty Item's Neighbor List using Stored Result Item in Self Device */
  foreach_iglist_item(fild_nbr_p, ieee1905_chscan_result_nbr_item, fild_p->neighbor_list) {

    /* Allocate chscan_result_item structure */
    emt_nbr_p = (ieee1905_chscan_result_nbr_item *)malloc(sizeof(*emt_nbr_p));
    if (!emt_nbr_p) {
      i5TraceDirPrint("malloc error\n");
      return -1;
    }
    bzero(emt_nbr_p, sizeof(*emt_nbr_p));

    /* Fill BSSID indicated by the neighboring BSS */
    eacopy(fild_nbr_p->nbr_bssid, emt_nbr_p->nbr_bssid);

    /* Fill SSID of the neighboring BSS */
    if ((fild_nbr_p->nbr_ssid.SSID_len > 0) &&
      (fild_nbr_p->nbr_ssid.SSID_len <= sizeof(emt_nbr_p->nbr_ssid.SSID))) {
      memcpy(emt_nbr_p->nbr_ssid.SSID, fild_nbr_p->nbr_ssid.SSID, fild_nbr_p->nbr_ssid.SSID_len);
      emt_nbr_p->nbr_ssid.SSID_len = fild_nbr_p->nbr_ssid.SSID_len;
    }
    /* Fill SignalStrength */
    emt_nbr_p->nbr_rcpi = fild_nbr_p->nbr_rcpi;

    /* Fill Channel Bandwidth Length */
    emt_nbr_p->ch_bw_length = fild_nbr_p->ch_bw_length;

    /* Fill Channel Bandwidth Octets */
    memcpy(emt_nbr_p->ch_bw, fild_nbr_p->ch_bw, fild_nbr_p->ch_bw_length);

    /* Fill Channel Scan  Result TLV Neighbor Flags */
    emt_nbr_p->chscan_result_nbr_flag = fild_nbr_p->chscan_result_nbr_flag;

    /* Fill ChannelUtilization */
    emt_nbr_p->channel_utilization = fild_nbr_p->channel_utilization;

    /* Fill StationCount */
    emt_nbr_p->station_count = fild_nbr_p->station_count;

    /* Append result_item to Channel Scan Result list for Self Device and Increament result count */
    ieee1905_glist_append(&emt_p->neighbor_list, (dll_t*)emt_nbr_p);
    emt_p->num_of_neighbors++;

    i5TraceInfo("Channel Scan Result: Neighbor[%d] : BSSID["I5_MAC_DELIM_FMT"] "
      "Appended\n", emt_p->num_of_neighbors, I5_MAC_PRM(emt_nbr_p->nbr_bssid));
  }

  return 0;
}

/* Free the memory allocated for Channel Scan Result Nbr list */
void i5DmChScanResultNbrFree(ieee1905_chscan_report_msg *fild_chscan_rpt, ieee1905_chscan_report_msg *chscan_rpt)
{
  ieee1905_chscan_result_item *emt_p = NULL, *fild_p = NULL;

  if (chscan_rpt && chscan_rpt->num_of_results > 0) {
    foreach_iglist_item(emt_p, ieee1905_chscan_result_item, chscan_rpt->chscan_result_list) {
      fild_p = i5DmFindChannelInScanResult(fild_chscan_rpt, emt_p->opclass, emt_p->channel);
      if (!fild_p || (emt_p->scan_status_code != MAP_CHSCAN_STATUS_SUCCESS)) {
        continue;
      }
      if (emt_p->num_of_neighbors > 0) {
        i5DmGlistCleanup(&emt_p->neighbor_list);
        ieee1905_glist_init(&emt_p->neighbor_list);
        emt_p->num_of_neighbors = 0;
      }
    }
  }
}

/* Check if All Channel Scan Results from Results stored in Self Device are Ready to Send */
int i5DmAreChScanResultsReady(ieee1905_chscan_report_msg *chscan_rpt)
{
  int cnt_ready_results = 0;
  i5_dm_device_type *self_device = i5_dm_network_topology.selfDevice;
  ieee1905_chscan_result_item *emt_p = NULL, *fild_p = NULL;

  /* Go Through details for Empty Result Item and Fill It */
  foreach_iglist_item(emt_p, ieee1905_chscan_result_item, chscan_rpt->chscan_result_list) {

    /* Find this Empty Item with each Stored Result Item in Self Device */
    fild_p = i5DmFindChannelInScanResult(&self_device->stored_chscan_results,
      emt_p->opclass, emt_p->channel);
    if (!fild_p) {
      continue;
    }

    /* Check Scan Status Code should be Other than Default 0x04 */
    if (fild_p->scan_status_code != MAP_CHSCAN_STATUS_UNCOMPLETE) {
      cnt_ready_results++;
    }

  } /* End of foreach_iglist_item from Empty Results */

  return (chscan_rpt->num_of_results == cnt_ready_results) ? 1 : 0;
}

/* Copy Channel Scan Results from Results stored in Self Device */
int i5DmCopyChScanResults(ieee1905_chscan_report_msg *fild_chscan_rpt,
  ieee1905_chscan_report_msg *emt_chscan_rpt, unsigned char in_status_code, bool append_nbrs)
{
  ieee1905_chscan_result_item *emt_p = NULL, *fild_p = NULL;

  /* Go Through details for Empty Result Item and Fill It */
  foreach_iglist_item(emt_p, ieee1905_chscan_result_item, emt_chscan_rpt->chscan_result_list) {

    /* Find this Empty Item with each Stored Result Item in Self Device */
    fild_p = i5DmFindChannelInScanResult(fild_chscan_rpt, emt_p->opclass, emt_p->channel);
    if (!fild_p) {
      continue;
    }

    /* Once Found Start Filling up the the Empty Item from Stored Item */
    emt_p->scan_status_code = in_status_code ? in_status_code : fild_p->scan_status_code;
    emt_p->timestamp_length = fild_p->timestamp_length;
    memcpy(emt_p->timestamp, fild_p->timestamp, fild_p->timestamp_length);
    emt_p->utilization = fild_p->utilization;
    emt_p->noise = fild_p->noise;
    emt_p->num_of_neighbors = 0;
    ieee1905_glist_init(&emt_p->neighbor_list);
    emt_p->aggregate_scan_duration = fild_p->aggregate_scan_duration;
    emt_p->chscan_result_flag = fild_p->chscan_result_flag;
    emt_p->ts_scan_start = fild_p->ts_scan_start;
    emt_p->ts_scan_end = fild_p->ts_scan_end;

    /* Result Interpretation Fields used by Controller */
    memcpy(emt_p->ifname, fild_p->ifname, I5_MAX_IFNAME);
    emt_p->chanspec_20 = fild_p->chanspec_20;
    memcpy(&emt_p->pry_info, &fild_p->pry_info, sizeof(emt_p->pry_info));

    i5TraceInfo("Channel Scan Result: [%s] radio_mac[" I5_MAC_DELIM_FMT "] opclass[%d] "
      "channel[%d] chanspec_20[0x%X] scan_status_code[%d] utilization[%d] noise[%d] agr_scan_dur[%d] "
      "Start TS[%lld] End TS[%lld] "
      "nCtrl[%u] nExt20[%u] nExt40[%u] nExt80[%u] nExt160[%u] Copied\n",
      emt_p->ifname, I5_MAC_PRM(emt_p->radio_mac), emt_p->opclass,
      emt_p->channel, emt_p->chanspec_20, emt_p->scan_status_code, emt_p->utilization, emt_p->noise,
      emt_p->aggregate_scan_duration, (long long)emt_p->ts_scan_start,
      (long long)emt_p->ts_scan_end, emt_p->pry_info.n_ctrl, emt_p->pry_info.n_ext20,
      emt_p->pry_info.n_ext40, emt_p->pry_info.n_ext80, emt_p->pry_info.n_ext160);

    if (append_nbrs) {
      /* Append Neighbor List Items */
      i5DmAppendStoredChScanResultNbr(emt_p, fild_p);
    }

  }

  return 0;
}

/* Find the OpClass & Channel in Channel Scan Request per Radio */
ieee1905_per_opclass_chan_list *i5DmFindChannelInScanRequest(ieee1905_per_radio_opclass_list *ifr,
  unsigned char in_opclass, unsigned char in_channel, int *out_idx_chan)
{
  ieee1905_per_opclass_chan_list *opcls = NULL;
  int idx_chan = 0;
  *out_idx_chan = -1;

  /* Traverse Channel Scan Request Opclass List, to see if IN Opclass matches */
  foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list, ifr->opclass_list) {

    /* If OpClass is not matching, Skip it */
    if (opcls->opclass_val != in_opclass) {
      continue;
    }

    /* Traverse Channel Scan Request Channel List, to see if IN Channel matches */
    for (idx_chan = 0; idx_chan < opcls->num_of_channels; idx_chan++) {

      /* If Channel is matching, Return Channel Index */
      if (opcls->chan_list[idx_chan] == in_channel) {
        *out_idx_chan = idx_chan;
        break;
      }
    }

    /* Return OpClass Found */
    return opcls;
  }

  return NULL;
}

/* Find the channel number in scan result of a device */
ieee1905_chscan_result_item *i5DmFindChannelInScanResult(ieee1905_chscan_report_msg *chscan_rpt,
  unsigned char opclass, unsigned char channel)
{
  ieee1905_chscan_result_item *item_p = NULL;

  /* For each channel scan result */
  foreach_iglist_item(item_p, ieee1905_chscan_result_item, chscan_rpt->chscan_result_list) {

    if ((opclass == item_p->opclass) && (channel == item_p->channel)) {
        return item_p;
    }
  }

  return NULL;
}

/* Find the channel number in scan result of a device */
ieee1905_chscan_result_nbr_item *i5DmFindBSSIDInScanResult(ieee1905_chscan_result_item *result,
  unsigned char *bssid)
{
  ieee1905_chscan_result_nbr_item *fild_nbr_p = NULL;

  /* For each neighbor BSS in the scan result of a channel */
  foreach_iglist_item(fild_nbr_p, ieee1905_chscan_result_nbr_item, result->neighbor_list) {

    if (memcmp(bssid, fild_nbr_p->nbr_bssid, sizeof(fild_nbr_p->nbr_bssid))== 0) {
        return fild_nbr_p;
    }
  }

  return NULL;
}

/* Update Channel Scan Status Code of relavant Results in SelfDevice for a Radio to "set_status" */
void i5DmUpdateChannelScanStatusPerRadio(i5_dm_device_type *device, ieee1905_per_radio_opclass_list *ifr,
  int if_status, unsigned char set_status)
{
  ieee1905_chscan_result_item *emt_p = NULL;
  ieee1905_chscan_report_msg *chscan_rpt = &device->stored_chscan_results;
  ieee1905_per_opclass_chan_list *opcls = NULL;
  int idx_chan = 0;

  if (chscan_rpt->num_of_results <= 0) {
    return;
  }

  /* Traverse Channel Scan Request Opclass List, to see if curr Report Item's Opclass matches */
  foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list, ifr->opclass_list) {

    /* If OpClass is not Supported */
    if (!opcls->supported) {
      continue; /* Skip this OpClass */
    }

    /* Traverse Channel Scan Request Channel List, to see if curr Report Item's Channel matches */
    for (idx_chan = 0; idx_chan < opcls->num_of_channels; idx_chan++) {

      /* If Channel is not Supported for Scanning OR Scanning is not Required on this Channel */
      if (!isset(&opcls->supported_chan_list, idx_chan) ||
        !isset(&opcls->scan_required, idx_chan)) {

        continue; /* Skip this Channel */
      }

      /* Find the channel number in scan result of a device */
      emt_p = i5DmFindChannelInScanResult(chscan_rpt, opcls->opclass_val, opcls->chan_list[idx_chan]);
      if (!emt_p) {
        continue; /* Skip this Channel */
      }

      /* If curr Report Item's RAdio MAC, Opclass and Channel Matches, Re-Init this item */
      if (if_status == -1) {
        emt_p->scan_status_code = set_status;

      } else if (emt_p->scan_status_code == if_status) {
        emt_p->scan_status_code = set_status;
      }

      /* If Status is going to Updated as SUCCESS or ABORTED, Updated the Scan End Timestamp */
      if ((set_status == MAP_CHSCAN_STATUS_SUCCESS) ||
          (set_status == MAP_CHSCAN_STATUS_ABORTED)) {

        emt_p->ts_scan_end = time(NULL);

        emt_p->aggregate_scan_duration = ((emt_p->ts_scan_end - emt_p->ts_scan_start) * 1000) +
          ((emt_p->ts_scan_end - emt_p->ts_scan_start) / 1000);

        bzero(emt_p->timestamp, sizeof(emt_p->timestamp));
        emt_p->timestamp_length = getYANGTimeStampToString(emt_p->ts_scan_start,
          (char *)emt_p->timestamp, sizeof(emt_p->timestamp));

        i5TraceInfo("Channel Scan Result: radio_mac[" I5_MAC_DELIM_FMT "] opclass[%d] "
          "channel[%d] scan_status_code[%d] utilization[%d] noise[%d] agr_scan_dur[%d] "
          "Start TS[%lld] End TS[%lld] Updated Post Scan.\n", I5_MAC_PRM(emt_p->radio_mac), emt_p->opclass,
          emt_p->channel, emt_p->scan_status_code, emt_p->utilization, emt_p->noise,
          emt_p->aggregate_scan_duration, (long long)emt_p->ts_scan_start,
		  (long long)emt_p->ts_scan_end);
      }

    } /* end of for (idx_chan = 0 */

  } /* end of foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list */

}

/* Update Scan_Required Flag, Checking when Last Scan happened */
void i5DmUpdateChScanRequiredPerRadio(i5_dm_device_type *device, ieee1905_per_radio_opclass_list *ifr)
{
  ieee1905_chscan_result_item *emt_p = NULL;
  ieee1905_chscan_report_msg *chscan_rpt = &device->stored_chscan_results;
  ieee1905_per_opclass_chan_list *opcls = NULL;
  int idx_chan = 0;

  if (chscan_rpt->num_of_results <= 0) {
    return;
  }

  /* Traverse Channel Scan Request Opclass List, to see if curr Report Item's Opclass matches */
  foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list, ifr->opclass_list) {

    /* If OpClass is not Supported */
    if (!opcls->supported) {
      continue;
    }

    /* Traverse Channel Scan Request Channel List, to see if curr Report Item's Channel matches */
    for (idx_chan = 0; idx_chan < opcls->num_of_channels; idx_chan++) {

      /* If Channel is not Supported for Scanning */
      if (!isset(&opcls->supported_chan_list, idx_chan)) {
        clrbit(&opcls->scan_required, idx_chan);
        i5TraceInfo("chan[%d]=[%d] Updated scan_req[%s]\n", idx_chan,
          opcls->chan_list[idx_chan], isset(&opcls->scan_required, idx_chan) ? "Y" : "N");
        continue;
      }

      /* Find the channel number in scan result of a device */
      emt_p = i5DmFindChannelInScanResult(chscan_rpt, opcls->opclass_val, opcls->chan_list[idx_chan]);
      if (!emt_p) {
        continue;
      }

      /* skip scanning for available Results */
      if ((emt_p->ts_scan_end > ifr->ts_scan_recvd) &&
        (emt_p->scan_status_code == MAP_CHSCAN_STATUS_SUCCESS)) {
        clrbit(&opcls->scan_required, idx_chan);
      } else {
        setbit(&opcls->scan_required, idx_chan);
      }

      i5TraceInfo("chan[%d]=[%d] Updated scan_req[%s]\n", idx_chan,
        opcls->chan_list[idx_chan], isset(&opcls->scan_required, idx_chan) ? "Y" : "N");

    } /* end of for (idx_chan = 0 */

  } /* end of foreach_iglist_item(opcls, ieee1905_per_opclass_chan_list */

}

/* Parse Chanspec For Pry Info pointer */
void i5DmParseChanspecForPry(chanspec_t chanspec, ieee1905_chan_pry_t* pry_ptr)
{
	bzero(pry_ptr, sizeof(ieee1905_chan_pry_t));
	GET_ALL_EXT(chanspec, (uint8 *) pry_ptr);
}

/* Increment Pry Count for This Channel */
void i5DmIncrementPryCount(ieee1905_chan_pry_info_t *pry_info,
	ieee1905_chan_pry_t *pry_ptr, uint8 channel)
{
	int i = 0;
	uint8 *chan_parse = (uint8 *) pry_ptr;
	uint8 *pry_info_chan = (uint8 *) pry_info;
	uint8 channel_info_length = sizeof(ieee1905_chan_pry_t)/sizeof(uint8);

	for (i = 0; i < channel_info_length; i++) {
		if (*(chan_parse + i * sizeof(*chan_parse)) == channel) {
			int j = 2;
			int k = i;
			/* Find the bss count index to increment
			 * index - 0			- increase nCtrl
			 * index - 1			- increase nExt20
			 * index - 2,3			- increase nExt40
			 * index - 4,5,6,7			- increase nExt80
			 * index - 8,9,10,11,12,13,14,15	- increase nExt160
			 */
			while (k) {
				k >>= 1;
				j++;
			}
			*(pry_info_chan + j * sizeof(*chan_parse)) += 1;
		}
	}
}

/* Find vlan id in traffic separation policy list */
ieee1905_ts_policy_t* i5DmTSPolicyFindVlanId(ieee1905_glist_t *list, unsigned short vlan_id)
{
  dll_t *item_p;
  ieee1905_ts_policy_t *ts_policy;

  /* Travese List */
  for (item_p = dll_head_p(&list->head); !dll_end(&list->head, item_p);
    item_p = dll_next_p(item_p)) {

    ts_policy = (ieee1905_ts_policy_t *)item_p;

    if (ts_policy->vlan_id == vlan_id)
      return ts_policy;
  }

  return NULL;
}

/* Find vlan SSID in traffic separation policy list. Also return VLAN ID */
ieee1905_ssid_list_type* i5DmTSPolicyFindSSID(ieee1905_glist_t *list, unsigned char *ssid,
  unsigned short *vlan_id)
{
  dll_t *item_p, *ssid_item_p;
  ieee1905_ts_policy_t *ts_policy;
  ieee1905_ssid_list_type *ssid_type;

  /* Travese Traffic Separation Policy List */
  for (item_p = dll_head_p(&list->head); !dll_end(&list->head, item_p);
    item_p = dll_next_p(item_p)) {

    ts_policy = (ieee1905_ts_policy_t *)item_p;

    /* Traverse each SSID in SSID list for a VLAN ID */
    for (ssid_item_p = dll_head_p(&ts_policy->ssid_list.head);
      !dll_end(&ts_policy->ssid_list.head, ssid_item_p);
      ssid_item_p = dll_next_p(ssid_item_p)) {

      ssid_type = (ieee1905_ssid_list_type*)ssid_item_p;
      if (strcmp((char*)ssid_type->ssid.SSID, (char*)ssid) == 0) {
        if (vlan_id) {
          *vlan_id = ts_policy->vlan_id;
        }
        return ssid_type;
      }
    }
  }

  return NULL;
}

/* Find vlan SSID in traffic separation policy's SSID list */
ieee1905_ssid_list_type* i5DmTSPolicyFindSSIDinSSIDList(ieee1905_ts_policy_t *ts_policy,
  unsigned char *ssid)
{
  ieee1905_ssid_list_type *ssid_type;

  /* Traverse each SSID in SSID list for a VLAN ID */
  foreach_iglist_item(ssid_type, ieee1905_ssid_list_type, ts_policy->ssid_list) {

    if (strcmp((char*)ssid_type->ssid.SSID, (char*)ssid) == 0) {
      i5Trace("SSID[%s] found\n", ssid);
      return ssid_type;
    }
  }

  return NULL;
}

/* Add VLAN ID to list of type ieee1905_ts_policy_t */
ieee1905_ts_policy_t *i5DmAddVLANIDToList(ieee1905_glist_t *list, unsigned short vlan_id)
{
  ieee1905_ts_policy_t *ts_policy = NULL;

  ts_policy = i5DmTSPolicyFindVlanId(list, vlan_id);
  if (ts_policy) {
    i5Trace("VLANID[%d] already found\n", vlan_id);
    return ts_policy;
  }

  ts_policy = (ieee1905_ts_policy_t *)malloc(sizeof(*ts_policy));
  if (!ts_policy) {
    i5TraceDirPrint("malloc error\n");
    goto end;
  }

  bzero(ts_policy, sizeof(*ts_policy));
  ts_policy->vlan_id = vlan_id;
  ieee1905_glist_append(list, (dll_t*)ts_policy);
  ieee1905_glist_init(&ts_policy->ssid_list);
  i5Trace("Added VLANID[%d]\n", vlan_id);

end:
  return ts_policy;
}

/* Add SSID to list of type ieee1905_ssid_list_type */
ieee1905_ssid_list_type *i5DmAddSSIDToList(ieee1905_glist_t *ts_policy_list,
  ieee1905_glist_t *add_to_list, ieee1905_ssid_type *ssid)
{
  ieee1905_ssid_list_type *ssid_list = NULL;

  ssid_list = i5DmTSPolicyFindSSID(ts_policy_list, ssid->SSID, NULL);
  if (ssid_list) {
    i5Trace("SSID[%s] already found\n", ssid->SSID);
    return ssid_list;
  }

  ssid_list = (ieee1905_ssid_list_type*)malloc(sizeof(*ssid_list));
  if (!ssid_list) {
    i5TraceDirPrint("malloc error\n");
    goto end;
  }

  bzero(ssid_list, sizeof(*ssid_list));
  memcpy(&ssid_list->ssid, ssid, sizeof(ssid_list->ssid));
  ieee1905_glist_append(add_to_list, (dll_t*)ssid_list);
  i5Trace("SSID[%s] Added\n", ssid->SSID);

end:
  return ssid_list;
}

/* Clean up Traffic separation policy */
void i5DmTSPolicyCleanup(ieee1905_glist_t *list)
{
  dll_t *item_p, *next_p;
  ieee1905_ts_policy_t *ts_policy = NULL;

  /* Clean up traffic separation policy list */
  for (item_p = dll_head_p(&list->head);
    !dll_end(&list->head, item_p);
    item_p = next_p) {
    next_p = dll_next_p(item_p);
    ts_policy = (ieee1905_ts_policy_t *)item_p;
    i5DmGlistCleanup(&ts_policy->ssid_list);
  }
  i5DmGlistCleanup(list);
}

/* Find STA MLD MAC in TID-To-Link Mapping(TTLM) List */
i5_ttlm_t* i5DmTTLMPolicyFindSTAMLDMACinTTLM(ieee1905_glist_t *ttlm_list,
  unsigned char *in_sta_mld_mac)
{
  i5_ttlm_t *ttlm = NULL;

  /* Traverse each STA MLD MAC in TID-To-Link Mapping (TTLM) List */
  foreach_iglist_item(ttlm, i5_ttlm_t, *ttlm_list) {

    if (eacmp(ttlm->sta_mld_mac_addr, in_sta_mld_mac) == 0) {
      i5Trace("STA MLD MAC["I5_MAC_DELIM_FMT"] in TTLM List found\n",
        I5_MAC_PRM(ttlm->sta_mld_mac_addr));
      return ttlm;
    }
  }

  return NULL;
}

/* Find MLD MAC in TID-To-Link Mapping(TTLM) Policy List */
i5_ttlm_policy_t* i5DmTTLMPolicyFindMLDMAC(ieee1905_glist_t *ttlm_policy_list,
  unsigned char *in_mld_mac)
{
  i5_ttlm_policy_t *ttlm_policy = NULL;

  /* Traverse each MLD MAC in TID-To-Link Mapping (TTLM) Policy List */
  foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, *ttlm_policy_list) {

    if (eacmp(ttlm_policy->mld_mac_addr, in_mld_mac) == 0) {
      i5Trace("MLD MAC["I5_MAC_DELIM_FMT"] in TTLM Policy List found\n",
        I5_MAC_PRM(ttlm_policy->mld_mac_addr));
      return ttlm_policy;
    }
  }

  return NULL;
}

/* Clean up TID-To-Link Mapping(TTLM) Policy */
void i5DmTTLMPolicyCleanup(ieee1905_glist_t *ttlm_policy_list)
{
  i5_ttlm_policy_t *ttlm_policy = NULL;

  /* Cleanup Each TID-To-Link Mapping Policy List Item's Mapping List */
  foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, *ttlm_policy_list) {

    /* Cleanup TID-To-Link Mapping List */
    i5DmGlistCleanup(&ttlm_policy->ttlm_list);
  }
  /* Cleanup TID-To-Link Mapping Policy List */
  i5DmGlistCleanup(ttlm_policy_list);
}

/* Clean up QoS Management Descriptor List */
void i5DmQoSMgmtDescriptorListCleanup(ieee1905_glist_t *qosmgmt_desc_list)
{
  i5_qosmgmt_desc_t *qosmgmt_desc = NULL;

  /* Cleanup Each QoS Management Descriptor List Item's Descriptor */
  foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {
    if (qosmgmt_desc->descriptor) {
      free(qosmgmt_desc->descriptor);
      qosmgmt_desc->descriptor = NULL;
    }
  }
  /* Cleanup QoS Management Descriptor List */
  i5DmGlistCleanup(qosmgmt_desc_list);
}

/* Clean up QoS Management Policy */
void i5DmQoSMgmtPolicyCleanup(ieee1905_qosmgmt_policy_t *qosmgmt_config)
{
  /* Clean up QoS Management Policy Flags */
  qosmgmt_config->flags = 0;

  /* Clean up MSCS Disallowed STA List */
  i5DmGlistCleanup(&qosmgmt_config->mscs_disallowed_sta_list);

  /* Clean up SCS Disallowed STA List */
  i5DmGlistCleanup(&qosmgmt_config->scs_disallowed_sta_list);
}

/* Add Error Code to list of type ieee1905_err_code_t */
ieee1905_err_code_t *i5DmAddErrorCodeToList(map_p2_err_codes_t err_code, unsigned char *bssid,
  unsigned int service_prio_rule_id, unsigned short qm_id)
{
  ieee1905_err_code_t *err_resp = NULL;

  err_resp = (ieee1905_err_code_t*)malloc(sizeof(*err_resp));
  if (!err_resp) {
    i5TraceDirPrint("malloc error\n");
    goto end;
  }

  bzero(err_resp, sizeof(*err_resp));
  err_resp->err_code = err_code;
  if ((NULL != bssid) &&
    ((err_code == map_p2_err_ts_fh_prof1_not_supported) ||
    (err_code == map_p2_err_ts_prof1_prof2_not_supported))) {
    eacopy(bssid, &err_resp->bssid);
  }
  if ((err_code == map_p2_err_sp_servprio_rule_not_found) ||
    (err_code == map_p2_err_sp_servprio_rules_exceeded_max)) {
    err_resp->service_prio_rule_id = service_prio_rule_id;
  }
  if (err_code == map_p2_err_sp_cant_config_req_qosmgmt_pol) {
    err_resp->qm_id = qm_id;
  }
  ieee1905_glist_append(&i5_config.err_code_list, (dll_t*)err_resp);
  i5Trace("Added err_code[%d]\n", err_code);

end:
  return err_resp;
}

/* Cleanup the fronthaul and backhaul akm suites of the device */
void i5DmAKMSuitesCleanup(i5_dm_akm_suite_caps_t *akm_suites)
{
  i5DmGlistCleanup(&akm_suites->bh_akm_suites);
  i5DmGlistCleanup(&akm_suites->fh_akm_suites);
}

/* Stores the JSON encoded dpp config resp to the list */
ieee1905_dpp_config_resp_type_t *i5DmDPPConfigRespNew(char *resp_str, unsigned int resp_len)
{
  ieee1905_dpp_config_resp_type_t *resp;

  resp = (ieee1905_dpp_config_resp_type_t *)malloc(sizeof(*resp));
  if (resp) {
    bzero(resp, sizeof(*resp));
    resp->config_resp_str = resp_str;
    resp->config_resp_len = resp_len;
    ieee1905_glist_append(&i5_config.dpp_config_resp_str_list, (dll_t*)resp);
  }

  return resp;
}

/* Free's the list of JSON encoded dpp config resp objects */
void i5DmDPPConfigRespListFree()
{
  ieee1905_dpp_config_resp_type_t *resp;

  foreach_iglist_item(resp, ieee1905_dpp_config_resp_type_t, i5_config.dpp_config_resp_str_list) {
    if (resp->config_resp_str) {
      free(resp->config_resp_str);
    }
  }
  i5DmGlistCleanup(&i5_config.dpp_config_resp_str_list);
}

/* Frees dpp config objects list */
void i5DmDppConfigObjsListFree()
{
  i5_dpp_config_objs_t *obj = NULL;

  foreach_iglist_item(obj, i5_dpp_config_objs_t, i5_config.dpp_config_objs_list) {
    i5DmBSSInfoListCleanup(&obj->client_bssinfo_list);
  }

  i5DmGlistCleanup(&i5_config.dpp_config_objs_list);
  ieee1905_glist_init(&i5_config.dpp_config_objs_list);
}

/* Find dpp config object from list matching to RUID */
i5_dpp_config_objs_t *i5DmFindDppConfigObj(unsigned char *RUID)
{
  i5_dpp_config_objs_t *obj = NULL;

  foreach_iglist_item(obj, i5_dpp_config_objs_t, i5_config.dpp_config_objs_list) {
    if (eacmp(obj->InterfaceId, RUID) == 0) {
      return obj;
    }
  }

  return NULL;
}

/* Add client bss info retrieved from bss configuration response to the dpp config objects list */
i5_dpp_config_objs_t *i5DmAddClientBssInfoToDppConfigObjList(ieee1905_client_bssinfo_type *bss_info)
{
   i5_dpp_config_objs_t *obj = NULL;

   if ((obj = i5DmFindDppConfigObj(bss_info->RUID)) == NULL) {
     obj = (i5_dpp_config_objs_t *)malloc(sizeof(*obj));
     if (!obj) {
       i5TraceDirPrint("Malloc Failed\n");
       return NULL;
     }
     bzero(obj, sizeof(*obj));
     eacopy(&bss_info->RUID, &obj->InterfaceId);
     ieee1905_glist_init(&obj->client_bssinfo_list);
     ieee1905_glist_append(&i5_config.dpp_config_objs_list, (dll_t*)obj);
     (void)ieee1905_is_bssinfo_valid(bss_info);
   }

   ieee1905_glist_append(&obj->client_bssinfo_list, (dll_t*)bss_info);

   return obj;
}

/* Check if device has established 1905 layer security with the controller */
int i5DmDoesDeviceHasPtk()
{
    i5_dm_device_type *pDeviceController;

    if ((pDeviceController = i5DmFindController()) == NULL) {
      return 0;
    }

    return pDeviceController->ptk ? 1 : 0;
}

/* New Agent AP MLD item */
i5_agent_ap_mld_conf_t *i5DmNewAgentAPMLD(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid, unsigned char *ap_mld_mac, bool append)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;

  agent_ap_mld = (i5_agent_ap_mld_conf_t*)calloc(1, sizeof(*agent_ap_mld));
  if (!agent_ap_mld) {
    i5TraceDirPrint("Malloc Failed for Agent AP MLD Configuration\n");
    return NULL;
  }

  ieee1905_glist_init(&agent_ap_mld->affliated_aps);

  memcpy(&agent_ap_mld->ssid, ssid, sizeof(agent_ap_mld->ssid));
  /* STR mode is enabled by default */
  agent_ap_mld->mld_mode = I5_MLD_MODE_STR;

  if (ap_mld_mac) {
    agent_ap_mld->ap_mld_flag |= I5_AP_MLD_FLAG_MAC_ADDR_VALID;
    eacopy(ap_mld_mac, agent_ap_mld->ap_mld_mac);
  }

  if (append) {
    ieee1905_glist_append(agent_ap_mld_conf, (dll_t*)agent_ap_mld);
  }

  i5TraceInfo("Adding SSID %s with MLD address "I5_MAC_DELIM_FMT"\n",
    (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(agent_ap_mld->ap_mld_mac));

  return agent_ap_mld;
}

/* New Affliated AP item into agent AP MLD item */
i5_ap_mld_affliated_ap_conf_t *i5DmNewAffliatedAP(i5_agent_ap_mld_conf_t *agent_ap_mld,
  unsigned char *ruid, unsigned char *affliated_ap_mac, uint8 link_id)
{
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;

  affliated_ap = (i5_ap_mld_affliated_ap_conf_t*)calloc(1, sizeof(*affliated_ap));
  if (!affliated_ap) {
    i5TraceDirPrint("Malloc Failed for Affliated AP Configuration for a AP MLD\n");
    return NULL;
  }

  eacopy(ruid, affliated_ap->ruid);
  if (affliated_ap_mac) {
    affliated_ap->ap_flag |= I5_AFFILIATED_AP_FLAG_MAC_ADDR_VALID;
    eacopy(affliated_ap_mac, affliated_ap->ap_mac);
  }

  if (link_id != 255) {
    affliated_ap->ap_flag |= I5_AFFILIATED_AP_FLAG_LINKID_VALID;
    affliated_ap->link_id = link_id;
  }
  ieee1905_glist_append(&agent_ap_mld->affliated_aps, (dll_t*)affliated_ap);

  i5TraceInfo("Adding RUID["I5_MAC_DELIM_FMT"] link id %d AP MAC "I5_MAC_DELIM_FMT" for SSID %s\n",
    I5_MAC_PRM(affliated_ap->ruid), affliated_ap->link_id, I5_MAC_PRM(affliated_ap->ap_mac),
    agent_ap_mld->ssid.SSID);

  return affliated_ap;
}

/* Free affliated AP from affliated AP list stored in i5_dm_network_topology */
void i5DmFreeAffliatedAP(ieee1905_ssid_type *ssid, unsigned char *affliated_ap_mac)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;

  agent_ap_mld = i5DmFindSSIDInApMLDConf(&i5_dm_network_topology.agent_ap_mld_conf, ssid);
  if (agent_ap_mld == NULL) {
    i5TraceInfo("SSID %s not found in Agent AP MLD Configuration\n", (char*)ssid->SSID);
    return;
  }

  /* Traverse through Affliated AP list */
  foreach_iglist_item(affliated_ap, i5_ap_mld_affliated_ap_conf_t, agent_ap_mld->affliated_aps) {

    if (eacmp(affliated_ap->ap_mac, affliated_ap_mac) != 0) {
      continue;
    }

    ieee1905_glist_delete(&agent_ap_mld->affliated_aps, (dll_t*)affliated_ap);
    free(affliated_ap);
    break;
  }
}

/* Check whether interface can be part of the Agent AP MLD configuration or not */
static bool i5DmIsInterfaceCanBeAffiliatedToAgentAPMLD(i5_dm_device_type *pdevice,
  ieee1905_client_bssinfo_type *bss_info, i5_dm_interface_type *pdmif,
  i5_dm_interface_type **out_first_affiliated_ifr)
{
  int i;
  i5_dm_interface_type *first_affiliated_ifr = *out_first_affiliated_ifr;
  ieee1905_wifi7_radio_caps_type *RadioMLDCaps = &pdmif->RadioMLDCaps;

  if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
    return FALSE;
  }

  if (pdmif->band == BAND_INV) {
    return FALSE;
  }

  if (!(pdmif->band & bss_info->apmld_band_flag)) {
    i5Trace("Interface["I5_MAC_DELIM_FMT"] will not be part of MLD. IFR band[0x%x] and "
      "AP MLD band[0x%x]\n",
      I5_MAC_PRM(pdmif->InterfaceId), pdmif->band, bss_info->apmld_band_flag);
    return FALSE;
  }

  if (!(RadioMLDCaps->APMLDModeFlags & I5_MLD_MODE_STR)) {
    i5Trace("Interface["I5_MAC_DELIM_FMT"] mode [0x%x] is not supporting AP STR mode. "
      "Controller supports only STR mode. skip this interface\n",
      I5_MAC_PRM(pdmif->InterfaceId), RadioMLDCaps->APMLDModeFlags);
    return FALSE;
  }
  if (RadioMLDCaps->NumAPSTRRecords == 0) {
    i5Trace("Interface["I5_MAC_DELIM_FMT"] NO affiliated APs in STR records. "
      "Controller supports only STR mode. skip this interface\n",
      I5_MAC_PRM(pdmif->InterfaceId));
    return FALSE;
  }

  if (!(pdmif->band & bss_info->band_flag) ||
    (I5_IS_BSS_ROOTAP_ONLY(bss_info->map_flag) && !I5_IS_CTRLAGENT(pdevice->flags))) {
    i5Trace("For ifr["I5_MAC_DELIM_FMT"] skipping Bss Info: ALID["I5_MAC_DELIM_FMT"] "
      "ifr_band[0x%x]/band_flag[0x%x] map_flags[0x%x] dev flags[0x%x] dev profile[%d]\n",
      I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(bss_info->ALID), pdmif->band,
      bss_info->band_flag, bss_info->map_flag, pdevice->flags, pdevice->profile);
    return FALSE;
  }

  if (first_affiliated_ifr == NULL) {
    first_affiliated_ifr = pdmif;
    *out_first_affiliated_ifr = first_affiliated_ifr;
  }

  if (first_affiliated_ifr != pdmif) {
    mld_records_type *APSTRRecords = first_affiliated_ifr->RadioMLDCaps.APSTRRecords;
    int ifr_match = 0;

    for (i = 0; i < first_affiliated_ifr->RadioMLDCaps.NumAPSTRRecords; i++) {
      if (eacmp(APSTRRecords[i].mac, pdmif->InterfaceId) == 0) {
        ifr_match = 1;
        break;
      }
    }
    if (ifr_match == 0) {
      i5Trace("AP Interface["I5_MAC_DELIM_FMT"] not affiliated to ["I5_MAC_DELIM_FMT "]\n",
        I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(first_affiliated_ifr->InterfaceId));
      return FALSE;
    }
  }

  return TRUE;
}

/* Create AP MLD configuration in controller for a device based on the BSS info */
void i5DmCreateAPMLDConfiguration(i5_dm_device_type *pdevice,
  ieee1905_glist_t *agent_ap_mld_conf, bool isReconfigure)
{
  unsigned char tmpALMac[MAC_ADDR_LEN] = {0};
  ieee1905_client_bssinfo_type *bss_info;
  i5_dm_interface_type *pdmif;
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;
  uint8 max_ap_links_sup = 0;

  i5TraceInfo("AP MLD configuration for device "I5_MAC_DELIM_FMT"\n",
    I5_MAC_PRM(pdevice->DeviceId));

  ieee1905_glist_init(agent_ap_mld_conf);

  /* If teardown bit is set, no need of sending AP MLD configuration */
  if (I5_IS_MAP_AGENT_TEARDOWN(pdevice->flags)) {
    return;
  }

  if (i5WlCfgIsALMACPresentInControllerTable(pdevice->DeviceId)) {
    eacopy(pdevice->DeviceId, tmpALMac);
  }

  /* The maximum number of Affiliated APs supported by Agent. This value is set between 0 and 14,
   * which is the number of affiliated APs minus 1
   */
  max_ap_links_sup =
    ((pdevice->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_AP_MAX_LINKS_MASK)
      >>  IEEE1905_WiFi7_AP_MAX_LINKS_SHIFT) + 1;

  /* TODO: In certification setup, the testbed AP's are sending this field starting from 1 not
   * from 0. This results in Broadcom MCUT sending the two affiliated APs in Agent AP MLD
   * configuration TLV even if the agent is capable of only one affiliated AP.
   * So, to pass the certification test decrementing by 1
   */
  if (MAP_CERT_LEVEL_LT_6D1(i5_config.map_cert_level) && max_ap_links_sup) {
    max_ap_links_sup--;
    i5TraceInfo("For certification test changing the maximum number of Affiliated APs supported "
      "from %u to %u\n", (max_ap_links_sup+1), max_ap_links_sup);
  }

  /* Here, considering each SSID as a separate MLD */
  foreach_iglist_item(bss_info, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {
    i5_dm_interface_type *first_affiliated_ifr = NULL;
    bool new_mld = FALSE, ifr_added = FALSE;
    i5_agent_ap_mld_conf_t *agent_ap_mld = NULL;

    if (pdevice->WiFi7AgentCaps.MaxNumMLDs == agent_ap_mld_conf->count) {
      i5TraceInfo("The maximum number of MLDs that the Agent can support[%u] reached. "
        "Do not add any more MLDs\n", agent_ap_mld_conf->count);
      break;
    }

    /* If MLO is disbaled on this BSS or this BSS is disabled, dont consider */
    if (IS_MAP_BSSINFO_MLO_DISABLED(bss_info->flags) || bss_info->disabled) {
      i5TraceInfo("MLO is disabled on %s for band 0x%x\n", (char*)bss_info->ssid.SSID,
        bss_info->band_flag);
      continue;
    }

    /* This BSS is not for this device */
    if (memcmp(bss_info->ALID, tmpALMac, sizeof(bss_info->ALID)) != 0) {
      continue;
    }

    /* Add SSID to Agent AP MLD Configuration. First find whether the same SSID is present or
     * not(this is in case of same SSID but different AKM in BSS info). If present set new_mld
     * to TRUE so that in the end it should not append agent_ap_mld to the conf list.
     * If the SSID is pseudo MLO, then always create a new agent AP MLD.
     */
    if (!IS_MAP_BSSINFO_IS_PSEUDO_MLO(bss_info->flags)) {
      /* Find the non pseudo AP MLD. Only for non psuedo we need to add the new affiliated AP */
      agent_ap_mld = i5DmFindNonPseudoSSIDInApMLDConf(agent_ap_mld_conf, &bss_info->ssid);
    }
    if (agent_ap_mld == NULL) {
      agent_ap_mld = i5DmNewAgentAPMLD(agent_ap_mld_conf, &bss_info->ssid, NULL, FALSE);
      if (agent_ap_mld == NULL) {
        i5TraceDirPrint("Failed to create Agent AP MLD for SSID %s\n",
          (char*)bss_info->ssid.SSID);
        return;
      }
      /* New one is created, so we have to append it to the agent_ap_mld_conf list */
      new_mld = TRUE;
      if (IS_MAP_BSSINFO_IS_PSEUDO_MLO(bss_info->flags)) {
        agent_ap_mld->flags |= I5_AGENT_AP_MLD_FLAG_PSEUDO;
      }
    }

    foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
      ieee1905_wifi7_radio_caps_type *RadioMLDCaps = &pdmif->RadioMLDCaps;

      if (max_ap_links_sup == agent_ap_mld->affliated_aps.count) {
        i5TraceInfo("The maximum number of Affiliated APs supported by Agent[%u] reached. "
          "Do not add any more affliated APs\n", agent_ap_mld->affliated_aps.count);
        break;
      }

      /* Check whether interface can be part of the Agent AP MLD configuration or not */
      if (!i5DmIsInterfaceCanBeAffiliatedToAgentAPMLD(pdevice, bss_info, pdmif,
        &first_affiliated_ifr)) {
        continue;
      }

       /* This case is to handle, a map_bss_name's band flag with multiple bands but pseudo MLO is
       * TRUE. Add the already added IFR to agent AP MLD conf and create a new agent AP MLD
       */
      if (ifr_added && IS_MAP_BSSINFO_IS_PSEUDO_MLO(bss_info->flags)) {
        ieee1905_glist_append(agent_ap_mld_conf, (dll_t*)agent_ap_mld);
        agent_ap_mld = i5DmNewAgentAPMLD(agent_ap_mld_conf, &bss_info->ssid, NULL, FALSE);
        if (agent_ap_mld == NULL) {
          i5TraceDirPrint("Failed to create Agent AP MLD for SSID %s\n",
            (char*)bss_info->ssid.SSID);
          return;
        }
        /* New one is created, so we have to append it to the agent_ap_mld_conf list */
        new_mld = TRUE;
        ifr_added = FALSE;
        first_affiliated_ifr = NULL;
      }

      affliated_ap = i5DmNewAffliatedAP(agent_ap_mld, pdmif->InterfaceId, NULL, 255);
      if (!affliated_ap) {
        i5TraceDirPrint("Failed to create Affliated AP for RUID["I5_MAC_DELIM_FMT"]\n",
            I5_MAC_PRM(pdmif->InterfaceId));
        if (new_mld) {
          i5DmGlistCleanup(&agent_ap_mld->affliated_aps);
          free(agent_ap_mld);
        }
        goto end;
      }

      /* Set MLO operational mode based on the mode supported by the agent's radio.
       * STR mode is enabled by default in i5DmNewAgentAPMLD. Add additional modes here
       */
      if (RadioMLDCaps->APMLDModeFlags & IEEE1905_WiFi7_AP_EMLSR_SUPPORT) {
        agent_ap_mld->mld_mode |= I5_MLD_MODE_EMLSR;
      }

      ifr_added = TRUE;

      /* If we are sending this TLV as part of AP MLD Configuration Request message, then additional
       * details needs to be added
       */
      if (isReconfigure) {
        i5_dm_bss_type *pbss;

        pbss = i5DmFindBSSMatchingSSIDFromInterface(pdmif, &bss_info->ssid);
        if (pbss) {
          if (!i5DmIsMacNull(pbss->mld_addr)) {
            eacopy(pbss->mld_addr, agent_ap_mld->ap_mld_mac);
            agent_ap_mld->ap_mld_flag |= I5_AP_MLD_FLAG_MAC_ADDR_VALID;
          }
          affliated_ap->ap_flag |= I5_AFFILIATED_AP_FLAG_MAC_ADDR_VALID;
          eacopy(pbss->BSSID, affliated_ap->ap_mac);
        }
      }
    }

    /* If we have to append(new_mld is TRUE) and atleast one interface is added, then append the
     * agent_ap_mld to agent_ap_mld_conf list
     */
    if (new_mld) {
      if (ifr_added) {
        ieee1905_glist_append(agent_ap_mld_conf, (dll_t*)agent_ap_mld);
      } else {
        free(agent_ap_mld);
      }
    }
  }

  return;

end:
  i5DmAgentAPMLDConfigListFree(agent_ap_mld_conf);
}

/* Frees Agent AP MLD Configuration list */
void i5DmAgentAPMLDConfigListFree(ieee1905_glist_t *agent_ap_mld_conf)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;

  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t, *agent_ap_mld_conf) {
    i5DmGlistCleanup(&agent_ap_mld->affliated_aps);
  }

  i5DmGlistCleanup(agent_ap_mld_conf);
  ieee1905_glist_init(agent_ap_mld_conf);
}

/* Create Backhaul STA MLD configuration in controller for a device */
void i5DmCreateBackhaulSTAMLDConfiguration(i5_dm_device_type *pdevice,
  i5_bsta_mld_conf_t *bsta_mld_conf, bool isReconfigure)
{
  i5_dm_interface_type *pdmif;
  i5_dm_interface_type *first_affiliated_ifr = NULL;
  i5_bsta_mld_affliated_bsta_conf_t *affliated_bsta;
  uint8 max_bsta_links_sup = 0;
  ieee1905_client_bssinfo_type *bss_info;

  i5TraceInfo("Backhaul STA MLD configuration for device "I5_MAC_DELIM_FMT"\n",
    I5_MAC_PRM(pdevice->DeviceId));

  ieee1905_glist_init(&bsta_mld_conf->affliated_bstas);

  /* Check whether the MLD is disabled for backhaul or not. If disabled no need of backhaul
   * STA MLD configuration
   */
  foreach_iglist_item(bss_info, ieee1905_client_bssinfo_type, i5_config.client_bssinfo_list) {

    /* If MLO is disbaled on backhaul BSS, disable MLO for backhaul STA */
    if (I5_IS_BSS_BACKHAUL(bss_info->map_flag) && IS_MAP_BSSINFO_MLO_DISABLED(bss_info->flags)) {
      i5TraceInfo("For device "I5_MAC_DELIM_FMT" MLO is disabled on Backhaul BSS %s in band 0x%x. "
        "So, Disable Backhaul STA MLD.\n",
        I5_MAC_PRM(pdevice->DeviceId), (char*)bss_info->ssid.SSID, bss_info->band_flag);
      goto end;
    }
  }

  /* The maximum number of Affiliated bSTAs supported by Agent. This value is set between 0 and 14,
   * which is the number of affiliated bSTAs minus 1
   */
  max_bsta_links_sup = (pdevice->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_BSTA_MAX_LINKS_MASK) + 1;

  bsta_mld_conf->mld_mode |= I5_MLD_MODE_STR;

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pdevice->interface_list) {
    ieee1905_wifi7_radio_caps_type *RadioMLDCaps = &pdmif->RadioMLDCaps;

    if (max_bsta_links_sup == bsta_mld_conf->affliated_bstas.count) {
      i5TraceInfo("The maximum number of Affiliated bSTAs supported by Agent[%u] reached. "
        "Do not add any more Affliated bSTAs\n", bsta_mld_conf->affliated_bstas.count);
      break;
    }

    if (!I5_IS_IFR_WIRELESS(pdmif->flags) || (pdmif->band == BAND_INV)) {
      continue;
    }

    if (!I5_IS_BSS_STA(pdmif->mapFlags)) {
      continue;
    }

    if (!(pdmif->band & i5_dm_network_topology.bsta_mld_band)) {
      i5Trace("Interface["I5_MAC_DELIM_FMT"] will not be part of MLD. IFR band[0x%x] and "
        "MLD band[0x%x]\n",
        I5_MAC_PRM(pdmif->InterfaceId), pdmif->band, i5_dm_network_topology.bsta_mld_band);
      continue;
    }

    if (!(RadioMLDCaps->bSTAMLDModeFlags & I5_MLD_MODE_STR)) {
      i5Trace("Interface["I5_MAC_DELIM_FMT"] mode [0x%x] is not supporting BSTA STR mode. "
        "Controller supports only STR mode. skip this interface\n",
        I5_MAC_PRM(pdmif->InterfaceId), RadioMLDCaps->bSTAMLDModeFlags);
      continue;
    }
    if (RadioMLDCaps->NumbSTASTRRecords == 0) {
      i5Trace("Interface["I5_MAC_DELIM_FMT"] NO affiliated bSTAs in STR records. "
        "Controller supports only STR mode. skip this interface\n",
        I5_MAC_PRM(pdmif->InterfaceId));
      continue;
    }
    affliated_bsta = (i5_bsta_mld_affliated_bsta_conf_t*)calloc(1, sizeof(*affliated_bsta));
    if (!affliated_bsta) {
      i5TraceDirPrint("Malloc Failed for Affliated bSTA Configuration for a bSTA MLD\n");
      i5DmGlistCleanup(&bsta_mld_conf->affliated_bstas);
      ieee1905_glist_init(&bsta_mld_conf->affliated_bstas);
      goto end;
    }

    if (!first_affiliated_ifr) {
      first_affiliated_ifr = pdmif;
    } else {
      mld_records_type *bSTASTRRecords = first_affiliated_ifr->RadioMLDCaps.bSTASTRRecords;
      int ifr_match = 0;
      int i;

      for (i = 0; i < first_affiliated_ifr->RadioMLDCaps.NumAPSTRRecords; i++) {
        if (eacmp(bSTASTRRecords[i].mac, pdmif->InterfaceId) == 0) {
          ifr_match = 1;
          break;
        }
      }
      if (ifr_match == 0) {
        i5Trace("bSTA Interface["I5_MAC_DELIM_FMT"] not affiliated to ["I5_MAC_DELIM_FMT "]\n",
          I5_MAC_PRM(pdmif->InterfaceId), I5_MAC_PRM(first_affiliated_ifr->InterfaceId));
        free(affliated_bsta);
        continue;
      }
    }

    eacopy(pdmif->InterfaceId, affliated_bsta->ruid);
    i5TraceInfo("Adding RUID["I5_MAC_DELIM_FMT"] of Affliated bSTA Configuration\n",
      I5_MAC_PRM(affliated_bsta->ruid));
    ieee1905_glist_append(&bsta_mld_conf->affliated_bstas, (dll_t*)affliated_bsta);

    /* If we are sending this TLV as part of bSTA MLD Configuration Request message, then additional
     * details needs to be added
     */
    if (isReconfigure) {
      if (!i5DmIsMacNull(pdmif->self_mld_addr)) {
        eacopy(pdmif->self_mld_addr, bsta_mld_conf->bsta_mld_mac);
        bsta_mld_conf->bsta_mld_flag |= I5_BSTA_MLD_FLAG_BSTA_MAC_ADDR_VALID;
      }
      eacopy(pdmif->InterfaceId, affliated_bsta->bsta_mac);
      bsta_mld_conf->bsta_mld_flag |= I5_AFFILIATED_BSTA_FLAG_MAC_ADDR_VALID;
    }
  }

end:
  return;
}

/* Find SSID of an Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindSSIDInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;

  /* Traverse through Agent AP MLD Configuration list */
  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t,
    *agent_ap_mld_conf) {

    if ((agent_ap_mld->ssid.SSID_len == ssid->SSID_len) &&
      memcmp((char*)agent_ap_mld->ssid.SSID, (char*)ssid->SSID, agent_ap_mld->ssid.SSID_len) == 0) {
      return agent_ap_mld;
    }
  }

  return NULL;
}

/* Find SSID of an non pseudo Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindNonPseudoSSIDInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;

  /* Traverse through Agent AP MLD Configuration list */
  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t,
    *agent_ap_mld_conf) {

    if ((agent_ap_mld->ssid.SSID_len == ssid->SSID_len) &&
      memcmp((char*)agent_ap_mld->ssid.SSID, (char*)ssid->SSID, agent_ap_mld->ssid.SSID_len) == 0) {
      return agent_ap_mld;
    }
  }

  return NULL;
}

/* Find AP MLD Address of an Agent AP MLD from Agent AP MLD Configuration list */
i5_agent_ap_mld_conf_t *i5DmFindAPMLDMACInApMLDConf(ieee1905_glist_t *agent_ap_mld_conf,
  uint8 *ap_mld_mac)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;

  /* Traverse through Agent AP MLD Configuration list */
  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t,
    *agent_ap_mld_conf) {

    if (eacmp(agent_ap_mld->ap_mld_mac, ap_mld_mac) == 0) {
      return agent_ap_mld;
    }
  }

  return NULL;
}

/* Find the SSID and RUID in Agent AP MLD Configuration list. This is useful incase of pseudo
 * MLO APs are present in the list. SSID's will be same but RUIDs will be different.
 * return 1 if it finds else return 0
 * out_agent_ap_mld will point to i5_agent_ap_mld_conf_t and out_affliated_ap will point to
 * i5_ap_mld_affliated_ap_conf_t
 */
int i5DmFindAPMLDAndRUIDInApMLDConfForSSIDAndRUID(ieee1905_glist_t *agent_ap_mld_conf,
  ieee1905_ssid_type *ssid, unsigned char *ruid, i5_agent_ap_mld_conf_t **out_agent_ap_mld,
  i5_ap_mld_affliated_ap_conf_t **out_affliated_ap)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;

  /* Traverse through Agent AP MLD Configuration list */
  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t, *agent_ap_mld_conf) {

    if (!I5_SSIDS_MATCH(agent_ap_mld->ssid, *ssid)) {
      continue;
    }

    /* Found SSID, now Traverse through Affliated AP list */
    foreach_iglist_item(affliated_ap, i5_ap_mld_affliated_ap_conf_t, agent_ap_mld->affliated_aps) {

      if (eacmp(affliated_ap->ruid, ruid)) {
        continue;
      }

      /* Found SSID and RUID combination */
      if (out_agent_ap_mld) {
        *out_agent_ap_mld = agent_ap_mld;
      }
      if (out_affliated_ap) {
        *out_affliated_ap = affliated_ap;
      }
      return 1;
    }
  }

  return 0;
}

/* Find Affliated AP RUID from the Agent AP MLD(SSID) configuration */
i5_ap_mld_affliated_ap_conf_t *i5DmFindRUIDInAgentAPMLD(i5_agent_ap_mld_conf_t *agent_ap_mld,
  unsigned char *ruid)
{
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;

  /* Traverse through Affliated AP list */
  foreach_iglist_item(affliated_ap, i5_ap_mld_affliated_ap_conf_t, agent_ap_mld->affliated_aps) {

    if (eacmp(affliated_ap->ruid, ruid) == 0) {
      return affliated_ap;
    }
  }

  return NULL;
}

/* Add a backhaul STA to the backhaul STA MLD conf whenever any association happens */
void i5AddBackhaulSTAMLDConf(unsigned char *ruid, unsigned char *bsta_mld_mac,
  unsigned char *ap_mld_mac)
{
  i5_bsta_mld_conf_t *bsta_mld_conf = i5_dm_network_topology.bsta_mld_conf;

  /* No need to add it if it is not MLO */
  if (bsta_mld_mac == NULL) {
    return;
  }

  /* If it is the first item, allocate memory for the list */
  if (bsta_mld_conf == NULL) {
    bsta_mld_conf = (i5_bsta_mld_conf_t*)calloc(1, sizeof(*bsta_mld_conf));
    if (!bsta_mld_conf) {
      i5TraceDirPrint("Malloc Failed for Backhaul STA MLD Configuration\n");
      return;
    }
    ieee1905_glist_init(&bsta_mld_conf->affliated_bstas);
    bsta_mld_conf->mld_mode = I5_MLD_MODE_STR;
    i5_dm_network_topology.bsta_mld_conf = bsta_mld_conf;
  }

  bsta_mld_conf->bsta_mld_flag |= I5_BSTA_MLD_FLAG_BSTA_MAC_ADDR_VALID;
  eacopy(bsta_mld_mac, bsta_mld_conf->bsta_mld_mac);

  if (ap_mld_mac) {
    bsta_mld_conf->bsta_mld_flag |= I5_BSTA_MLD_FLAG_AP_MAC_ADDR_VALID;
    eacopy(ap_mld_mac, bsta_mld_conf->ap_mld_mac);
  }

  /* Check if the backhaul STA is already there in the list or not */
  if (i5DmFindRUIDInbSTAMLDConf(bsta_mld_conf, ruid) != NULL) {
    i5TraceInfo("bSTA RUID "I5_MAC_DELIM_FMT" Already Present\n", I5_MAC_PRM(ruid));
    return;
  }

  i5DmAddAffiliatedbSTAMLDConf(bsta_mld_conf, ruid, ruid);
}

/* Delete given ruid from affiliated bSTA list */
void i5DeleteBackhaulSTAMLDConf(unsigned char *ruid)
{
  i5_bsta_mld_conf_t *bsta_mld_conf = i5_dm_network_topology.bsta_mld_conf;

  if (bsta_mld_conf == NULL) {
    return;
  }

  i5DmDeleteAffiliatedbSTAMLDConf(bsta_mld_conf, ruid);
}

/* Find RUID of backhaul STA from Backhaul STA MLD Configuration */
i5_bsta_mld_affliated_bsta_conf_t *i5DmFindRUIDInbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf,
  unsigned char *ruid)
{
  i5_bsta_mld_affliated_bsta_conf_t *affliated_bsta;

  /* If there is no backhaul STA MLD configuration do not continue */
  if (bsta_mld_conf == NULL) {
    return NULL;
  }

  /* Traverse through Affliated bSTA list */
  foreach_iglist_item(affliated_bsta, i5_bsta_mld_affliated_bsta_conf_t,
    bsta_mld_conf->affliated_bstas) {

    if (eacmp(affliated_bsta->ruid, ruid) == 0) {
      return affliated_bsta;
    }
  }

  return NULL;
}

/* Add given ruid to affiliated bSTA list */
i5_bsta_mld_affliated_bsta_conf_t *i5DmAddAffiliatedbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf,
  unsigned char *ruid, unsigned char *bsta_mac)
{
  i5_bsta_mld_affliated_bsta_conf_t *affliated_bsta;

  affliated_bsta = (i5_bsta_mld_affliated_bsta_conf_t*)calloc(1, sizeof(*affliated_bsta));
  if (!affliated_bsta) {
    i5TraceDirPrint("Malloc Failed for Affliated bSTA Configuration for a bSTA MLD\n");
    return NULL;
  }

  eacopy(ruid, affliated_bsta->ruid);
  if (bsta_mac && !i5DmIsMacNull(bsta_mac)) {
    affliated_bsta->bsta_flag |= I5_AFFILIATED_BSTA_FLAG_MAC_ADDR_VALID;
    eacopy(bsta_mac, affliated_bsta->bsta_mac);
  }
  ieee1905_glist_append(&bsta_mld_conf->affliated_bstas, (dll_t*)affliated_bsta);
  i5TraceInfo("Added RUID "I5_MAC_DELIM_FMT" with MLD MAC "I5_MAC_DELIM_FMT"\n",
    I5_MAC_PRM(affliated_bsta->ruid), I5_MAC_PRM(bsta_mld_conf->bsta_mld_mac));

  return affliated_bsta;
}

/* Delete given ruid from affiliated bSTA list */
void i5DmDeleteAffiliatedbSTAMLDConf(i5_bsta_mld_conf_t *bsta_mld_conf, unsigned char *ruid)
{
  i5_bsta_mld_affliated_bsta_conf_t *affliated_bsta;

  affliated_bsta = i5DmFindRUIDInbSTAMLDConf(bsta_mld_conf, ruid);
  if (!affliated_bsta) {
    i5TraceInfo("bSTA RUID "I5_MAC_DELIM_FMT" Not Present\n", I5_MAC_PRM(ruid));
    return;
  }

  i5TraceInfo("Deleting RUID "I5_MAC_DELIM_FMT"\n", I5_MAC_PRM(affliated_bsta->ruid));
  ieee1905_glist_delete(&bsta_mld_conf->affliated_bstas, (dll_t*)affliated_bsta);
  free(affliated_bsta);
}

/* Process AP and Backhaul STA MLD Configuration which it got in BSS Configuration Result and
 * Topology Response messages
 */
void i5DmProcessAPAndbSTAMLDConfigurationFromAgent(i5_dm_device_type *pdevice,
  ieee1905_glist_t *agent_ap_mld_conf, i5_bsta_mld_conf_t *bsta_mld_conf)
{
  i5_agent_ap_mld_conf_t *agent_ap_mld;
  i5_ap_mld_affliated_ap_conf_t *affliated_ap;
  i5_bsta_mld_affliated_bsta_conf_t *affliated_bsta;
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *pdmbss;

  i5Trace("\n");

  if (!agent_ap_mld_conf) {
    i5TraceInfo("Do not process AP MLD Configuration for device "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(pdevice->DeviceId));
    goto process_bsta_mld;
  }

  if (agent_ap_mld_conf->count == 0) {
    i5TraceInfo("Agent AP MLD Configuration not present from device "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(pdevice->DeviceId));
    goto process_bsta_mld;
  }

  /* Traverse through Agent AP MLD Configuration list */
  foreach_iglist_item(agent_ap_mld, i5_agent_ap_mld_conf_t,
    *agent_ap_mld_conf) {

    if (agent_ap_mld->mld_mode == 0) {
      i5TraceInfo("for SSID %s MLO is not enabled in device "I5_MAC_DELIM_FMT"\n",
        (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(pdevice->DeviceId));
      continue;
    }

    if (!(agent_ap_mld->ap_mld_flag & I5_AP_MLD_FLAG_MAC_ADDR_VALID)) {
      i5TraceInfo("for SSID %s AP MLD MAC address is not present in device "I5_MAC_DELIM_FMT"\n",
        (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(pdevice->DeviceId));
      continue;
    }

    pdevice->dev_flags |= I5_DEV_FLAG_MLO;
    /* Traverse through Affliated AP list */
    foreach_iglist_item(affliated_ap, i5_ap_mld_affliated_ap_conf_t, agent_ap_mld->affliated_aps) {

      if ((pdmif = i5DmInterfaceFind(pdevice, affliated_ap->ruid)) == NULL) {
        i5TraceError("for SSID %s Interface " I5_MAC_FMT " Not Found in device "I5_MAC_DELIM_FMT"\n",
          (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(affliated_ap->ruid),
            I5_MAC_PRM(pdevice->DeviceId));
        continue;
      }
      pdmif->flags |= I5_FLAG_IFR_MLO_ENAB;

      if (!(affliated_ap->ap_flag & I5_AFFILIATED_AP_FLAG_MAC_ADDR_VALID)) {
        i5TraceInfo("for SSID %s and Interface " I5_MAC_FMT " AP MAC address is not present "
          "in Device "I5_MAC_DELIM_FMT"\n",
          (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(pdmif->InterfaceId),
            I5_MAC_PRM(pdevice->DeviceId));
        continue;
      }

      /* Find the BSS in the interface */
      pdmbss = i5DmFindBSSFromInterface(pdmif, affliated_ap->ap_mac);
      if (pdmbss == NULL) {
        i5TraceError("for SSID %s BSS " I5_MAC_FMT " not present in Interface " I5_MAC_FMT "\n",
          (char*)agent_ap_mld->ssid.SSID, I5_MAC_PRM(affliated_ap->ap_mac),
            I5_MAC_PRM(affliated_ap->ruid));
        continue;
      }

      /* Mark BSS as MLO if there are more than 1 affiliated APs else mark it as pseudo MLO */
      if (!I5_IS_AGENT_AP_MLD_PSEUDO_MLO(agent_ap_mld)) {
        pdmbss->flags |= I5_BSS_FLAG_MLO_ENAB;
        pdmif->link_id = affliated_ap->link_id;
      } else {
        pdmbss->flags |= I5_BSS_FLAG_PSEUDO_MLO_ENAB;
        if (pdmif->link_id == -1) {
          pdmif->link_id = affliated_ap->link_id;
        }
      }
      eacopy(agent_ap_mld->ap_mld_mac, pdmbss->mld_addr);

      i5TraceInfo("Device "I5_MAC_DELIM_FMT" Interface " I5_MAC_FMT " mld_mode 0x%x "
        "link ID %d AP MAC "I5_MAC_DELIM_FMT" ap_mld_mac "I5_MAC_DELIM_FMT"\n",
        I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(affliated_ap->ruid), agent_ap_mld->mld_mode,
        affliated_ap->link_id, I5_MAC_PRM(affliated_ap->ap_mac),
        I5_MAC_PRM(agent_ap_mld->ap_mld_mac));
    }
  }

process_bsta_mld:
  /* If there is no backhaul STA MLD configuration do not continue */
  if (!bsta_mld_conf) {
    i5TraceInfo("backhaul STA MLD configuration not present from device "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(pdevice->DeviceId));
    goto end;
  }

  if (bsta_mld_conf->mld_mode == 0) {
    i5TraceInfo("MLO is not enabled in device "I5_MAC_DELIM_FMT"\n",
      I5_MAC_PRM(pdevice->DeviceId));
    goto end;
  }

  pdevice->dev_flags |= I5_DEV_FLAG_MLO;
  /* Traverse through Affliated bSTA list */
  foreach_iglist_item(affliated_bsta, i5_bsta_mld_affliated_bsta_conf_t,
    bsta_mld_conf->affliated_bstas) {

    if ((pdmif = i5DmInterfaceFind(pdevice, affliated_bsta->ruid)) == NULL) {
      i5TraceError("Interface " I5_MAC_FMT " Not Found in device "I5_MAC_DELIM_FMT"\n",
        I5_MAC_PRM(affliated_bsta->ruid), I5_MAC_PRM(pdevice->DeviceId));
      continue;
    }

    pdmif->flags |= I5_FLAG_IFR_MLO_ENAB;
    pdmif->flags |= I5_FLAG_IFR_BSTA_MLO_ENAB;
    pdmif->mapFlags |= IEEE1905_MAP_FLAG_STA;
    pdevice->bsta_band |= pdmif->band;

    if (bsta_mld_conf->bsta_mld_flag & I5_BSTA_MLD_FLAG_BSTA_MAC_ADDR_VALID) {
      eacopy(bsta_mld_conf->bsta_mld_mac, pdmif->self_mld_addr);
    }
    if (bsta_mld_conf->bsta_mld_flag & I5_BSTA_MLD_FLAG_AP_MAC_ADDR_VALID) {
      eacopy(bsta_mld_conf->ap_mld_mac, pdmif->bsta_peer_mld);
    }

    i5TraceInfo("Device "I5_MAC_DELIM_FMT" Interface " I5_MAC_FMT " mld_mode 0x%x "
      "bsta_mld_mac "I5_MAC_DELIM_FMT" ap_mld_mac "I5_MAC_DELIM_FMT" Device BSTA band[0x%x] "
      "IFR band[0x%x] MapFlag[0x%x]\n",
      I5_MAC_PRM(pdevice->DeviceId), I5_MAC_PRM(affliated_bsta->ruid), bsta_mld_conf->mld_mode,
      I5_MAC_PRM(bsta_mld_conf->bsta_mld_mac), I5_MAC_PRM(bsta_mld_conf->ap_mld_mac),
      pdevice->bsta_band, pdmif->band, pdmif->mapFlags);
  }

end:
  return;
}

/* To find whether port is already registered or not */
static
ieee1905_hld_port_list_t* i5DmFindHLDport(ieee1905_glist_t *list, uint16 port)
{
  ieee1905_hld_port_list_t *port_list = NULL;

  /* Travese List */
  foreach_iglist_item(port_list, ieee1905_hld_port_list_t, *list) {
    if (port_list->port == port)  {
      i5TraceInfo("port[%d] found\n", port);
      return port_list;
    }
  }

  return NULL;
}

/* To find whether protocol is already registered or not */
static
ieee1905_hld_protocol_list_t* i5DmFindHLDprotocol(ieee1905_hld_port_list_t *portlist,
  uint8 protocol)
{
  ieee1905_hld_protocol_list_t *protocol_list = NULL;

  /* Traverse each protocol in protocol list for a port */
  foreach_iglist_item(protocol_list, ieee1905_hld_protocol_list_t, portlist->protocol_list) {
    if (protocol_list->protocol == protocol) {
      i5TraceInfo("Port [%d] protocol[%d] found\n", portlist->port, protocol);
      return protocol_list;
    }
  }
  return NULL;
}

/* Add Port to list of type ieee1905_hld_port_list_t */
ieee1905_hld_port_list_t *i5DmAddHLDportToList(ieee1905_glist_t *list, uint16 port)
{
  ieee1905_hld_port_list_t *portlist = NULL;

  portlist = i5DmFindHLDport(list, port);
  if (portlist) {
    i5TraceInfo("Port [%d] already found\n", port);
    return portlist;
  }

  portlist = (ieee1905_hld_port_list_t *)malloc(sizeof(*portlist));
  if (!portlist) {
    i5TraceInfo("malloc error\n");
    goto end;
  }

  bzero(portlist, sizeof(*portlist));
  portlist->port = port;
  ieee1905_glist_init(&portlist->protocol_list);
  ieee1905_glist_append(list, (dll_t*)portlist);
  i5TraceInfo("Added Port[%d]\n", port);

end:
  return portlist;
}

/* Add protocol to list of type ieee1905_hld_protocol_list_t   */
ieee1905_hld_protocol_list_t *i5DmAddHLDprotocolToList(ieee1905_hld_port_list_t *port_list,
  uint8 protocol)
{
  ieee1905_hld_protocol_list_t *protocol_list = NULL;

  protocol_list = i5DmFindHLDprotocol(port_list, protocol);
  if (protocol_list) {
    i5TraceInfo("protocol[%d] already found\n", protocol);
    return protocol_list;
  }

  protocol_list = (ieee1905_hld_protocol_list_t*)malloc(sizeof(*protocol_list));
  if (!protocol_list) {
    i5TraceInfo("malloc error\n");
    goto end;
  }

  bzero(protocol_list, sizeof(*protocol_list));
  protocol_list->protocol = protocol;
  ieee1905_glist_append(&port_list->protocol_list, (dll_t*)protocol_list);
  i5TraceInfo("Port [%d] protocol [%d] Added\n", port_list->port, protocol);

end:
  return protocol_list;
}

/* Find the interface which acts as a Main MLO Link in Self device */
i5_dm_interface_type *i5DmFindMainMLOLinkInterface()
{
  i5_dm_device_type *pSelfDevice;

  pSelfDevice = i5DmGetSelfDevice();
  if ( pSelfDevice == NULL ) {
    i5TraceError("Local device does not exist\n");
    return NULL;
  }

  return i5DmFindMainMLOLinkInterfaceInDevice(pSelfDevice);
}

/* Find the interface which acts as a Main MLO Link in a device */
i5_dm_interface_type *i5DmFindMainMLOLinkInterfaceInDevice(i5_dm_device_type *pDevice)
{
  i5_dm_interface_type *pdmif;

  foreach_i5glist_item(pdmif, i5_dm_interface_type, pDevice->interface_list) {
    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }
    if (I5_IFR_IS_MAIN_LINK(pdmif)) {
      i5TraceInfo("Main MLO link Interface ["I5_MAC_DELIM_FMT"]\n",
        I5_MAC_PRM(pdmif->InterfaceId));
      return pdmif;
    }
  }

  return NULL;
}

/* Find the main MLO BSS based on the mld_unit of the AUX BSS */
i5_dm_bss_type *i5DmFindMainMLOBSSFromAuxBSS(i5_dm_device_type *pDevice, i5_dm_bss_type *pbss)
{
  i5_dm_interface_type *pdmif;
  i5_dm_bss_type *iter_bss;

  /* Current BSS itself can be Main BSS */
  pdmif = (i5_dm_interface_type*)I5LL_PARENT(pbss);
  if (I5_IFR_IS_MAIN_LINK(pdmif)) {
    i5TraceInfo("Main MLO link BSS ["I5_MAC_DELIM_FMT"] is same as the one provided\n",
      I5_MAC_PRM(pbss->BSSID));
    return pbss;
  }

  /* Now find the main link interface in device */
  pdmif = i5DmFindMainMLOLinkInterfaceInDevice(pDevice);
  if (pdmif == NULL) {
    i5TraceError("Main MLO link interface for BSS ["I5_MAC_DELIM_FMT"] not found\n",
      I5_MAC_PRM(pbss->BSSID));
    return NULL;
  }

  /* Traverse through all the BSS in the interface, The one matching the mld_unit is the main BSS */
  foreach_i5glist_item(iter_bss, i5_dm_bss_type, pdmif->bss_list) {
    if (iter_bss->mld_unit == pbss->mld_unit) {
      i5TraceInfo("Main MLO link for BSS ["I5_MAC_DELIM_FMT"] is ["I5_MAC_DELIM_FMT"]\n",
        I5_MAC_PRM(pbss->BSSID), I5_MAC_PRM(iter_bss->BSSID));
      return iter_bss;
    }
  }

  return NULL;
}

/* Find affiliated sta in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTAInSTAMLDConfig(i5_sta_mld_conf_t *sta_mld_conf,
  uint8 *sta_mac, uint8 *bssid)
{
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  if (!sta_mld_conf) {
    return NULL;
  }

  foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
    sta_mld_conf->affiliated_stas) {
    if (!eacmp(affiliated_sta->sta_mac, sta_mac) && !eacmp(affiliated_sta->bssid, bssid)) {
      return affiliated_sta;
    }
  }

  return NULL;
}

/* Find affiliated sta MAC in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTAMACInSTAMLDConfig(
 i5_sta_mld_conf_t *sta_mld_conf, uint8 *sta_mac)
{
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  if (!sta_mld_conf) {
    return NULL;
  }

  foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
    sta_mld_conf->affiliated_stas) {
    if (!eacmp(affiliated_sta->sta_mac, sta_mac)) {
      return affiliated_sta;
    }
  }

  return NULL;
}

/* Find affiliated staBSSID in the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmFindAffiliatedSTABSSIDInSTAMLDConfig(
 i5_sta_mld_conf_t *sta_mld_conf, uint8 *bssid)
{
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;

  if (!sta_mld_conf) {
    return NULL;
  }

  foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
    sta_mld_conf->affiliated_stas) {
    if (!eacmp(affiliated_sta->bssid, bssid)) {
      return affiliated_sta;
    }
  }

  return NULL;
}

/* Add affiliated sta to the STA MLD config */
i5_sta_mld_affiliated_sta_conf_t *i5DmAddAffiliatedSTAtoSTAMLD(i5_sta_mld_conf_t *sta_mld_conf,
  uint8 *sta_mac, uint8 *bssid, uint8 link_id)
{
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;
  i5_dm_device_type *selfdevice = i5DmGetSelfDevice();

  affiliated_sta = i5DmFindAffiliatedSTAInSTAMLDConfig(sta_mld_conf, sta_mac, bssid);
  if (affiliated_sta) {
    return affiliated_sta;
  }

  affiliated_sta = (i5_sta_mld_affiliated_sta_conf_t *)calloc(1, sizeof(*affiliated_sta));
  if (!affiliated_sta) {
    i5TraceDirPrint("Failed to allocate memory for affiliated sta for STA MLD configuration obj\n");
    return NULL;
  }

  eacopy(sta_mac, affiliated_sta->sta_mac);
  eacopy(bssid, affiliated_sta->bssid);
  affiliated_sta->link_id = link_id;

  ieee1905_glist_append(&sta_mld_conf->affiliated_stas, (dll_t*)affiliated_sta);
  selfdevice->hasChanged++;

  return affiliated_sta;
}

/* Create Channel Scan Request Object in Self Device for MLO OnBoot Scan */
int i5DmCreateMloChScanRequestFmCapabilities(ieee1905_chscan_req_msg *chscan_req)
{
  int ret = -1;
  i5_dm_device_type *pDeviceCtrl = i5_dm_network_topology.selfDevice;
  i5_dm_interface_type *pdmif = NULL;
  ieee1905_channel_scan_caps_type *ChScanCaps = NULL;
  i5_dm_rc_chan_map_type *rc_chan_map;
  int idx_opclass = 0, idx_list = 1, i = 0;
  ieee1905_per_radio_opclass_list *radio_info = NULL;
  ieee1905_per_opclass_chan_list *opclass_info = NULL;

  /* Validate Arguments */
  if (!pDeviceCtrl) {
    return -1;
  }

  /* Initialize Channel Scan Request list */
  bzero(chscan_req, sizeof(*chscan_req));
  ieee1905_glist_init(&chscan_req->radio_list);

  /* Allocate per_radio_opclass Info structure */
  radio_info = (ieee1905_per_radio_opclass_list*)malloc(sizeof(*radio_info));
  if (!radio_info) {
    i5TraceDirPrint("malloc error\n");
    goto end;
  }
  bzero(radio_info, sizeof(*radio_info));
  radio_info->supported = 1;

  /* Get Main interface */
  pdmif = i5DmFindMainMLOLinkInterfaceInDevice(pDeviceCtrl);
  if (NULL == pdmif) {
    i5TraceDirPrint("failed to get main interface\n");
    goto end;
  }

  eacopy(pdmif->InterfaceId, radio_info->radio_mac);
  /* Initialize opclass list */
  ieee1905_glist_init(&radio_info->opclass_list);

  /* Extract details of each Radio */
  foreach_i5glist_item(pdmif, i5_dm_interface_type, pDeviceCtrl->interface_list) {

    /* Do below operation only for Wireless interfaces */
    if (!I5_IS_IFR_WIRELESS(pdmif->flags)) {
      continue;
    }

    ChScanCaps = &pdmif->ApCaps.ChScanCaps;
    idx_list = 1;

    /* Extract & Update Number of Operating Classes : value of 0th element */
    radio_info->num_of_opclass += ChScanCaps->List[0];

    i5TraceInfo("IFR[%s] radio_supported[%d] num_of_opclass[%d]\n",
      pdmif->wlParentName, radio_info->supported, ChScanCaps->List[0]);

    /* Extract details of each Operating Class */
    for (idx_opclass = 0; idx_opclass < ChScanCaps->List[0]; idx_opclass++) {
      int idx_chan = 0;

      /* Allocate per_opclass_chan Info structure */
      opclass_info = (ieee1905_per_opclass_chan_list *)malloc(sizeof(*opclass_info));
      if (!opclass_info) {
        i5TraceDirPrint("malloc error\n");
        goto end;
      }
      bzero(opclass_info, sizeof(*opclass_info));
      opclass_info->supported = 1;

      /* Extract Currnet Operating class Octet */
      opclass_info->opclass_val = ChScanCaps->List[idx_list];
      idx_list++;

      /* Extract Number of Channels Octet */
      opclass_info->num_of_channels = ChScanCaps->List[idx_list];
      idx_list++;

      i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] opclass_supported[%d]\n",
        pdmif->wlParentName, opclass_info->opclass_val, opclass_info->num_of_channels,
        opclass_info->supported);

      /* If All Chanspecs in Current Operating class are present, Number of Channels
       * Octet in ChScanCaps, will be = 0, and Channel List will be empty.
       * We have to take Channel List from rc_map in this case.
       */
      if (opclass_info->num_of_channels <= 0) {

        /* Extract Number of Channels and Channel List from rc_map for given Operating Class */
        rc_chan_map = i5DmGetChannelListFmRCMap(opclass_info->opclass_val);
        if (!rc_chan_map) {
          i5TraceError("Invalid regclass: %d\n", opclass_info->opclass_val);
          free(opclass_info);
          continue;
        }
        memcpy(opclass_info->chan_list, &(rc_chan_map->channel[0]), rc_chan_map->count);
        for (i = 0; i < rc_chan_map->count; i++) {
          setbit(&opclass_info->supported_chan_list, i);
          setbit(&opclass_info->scan_required, i);
        }
        opclass_info->num_of_channels = rc_chan_map->count;

      } else {

        /* Extract Channel List Octets from Channel Scan Capabilities */
        memcpy(opclass_info->chan_list, &(ChScanCaps->List[idx_list]), opclass_info->num_of_channels);
        for (i = 0; i < opclass_info->num_of_channels; i++) {
          setbit(&opclass_info->supported_chan_list, i);
          setbit(&opclass_info->scan_required, i);
        }
        idx_list += opclass_info->num_of_channels;

      }

      /* Extract details of each Channel */
      for (idx_chan = 0; idx_chan < opclass_info->num_of_channels; idx_chan++) {

        i5TraceInfo("IFR[%s] opclass[%d] num_of_channels[%d] supported_chans[%s] scan_req[%s] chan[%d]=[%d]\n",
          pdmif->wlParentName, opclass_info->opclass_val, opclass_info->num_of_channels,
          isset(&opclass_info->supported_chan_list, idx_chan) ? "Y" : "N",
          isset(&opclass_info->scan_required, idx_chan) ? "Y" : "N",
          idx_chan, opclass_info->chan_list[idx_chan]);
      }

      /* Append per_radio_opclass Info structure */
      ieee1905_glist_append(&radio_info->opclass_list, (dll_t*)opclass_info);

    } /* end of for idx_opclass = 0 */
  } /* end of foreach_i5glist_item pdmif */

  /* Append per_radio_opclass Info structure */
  ieee1905_glist_append(&chscan_req->radio_list, (dll_t*)radio_info);

  /* Update Number of radios : upon which channel scans are requested : This will be 1 for MLO device */
  chscan_req->num_of_radios = 1;
  ret = 0;

end:
  if (ret != 0) {
    if (radio_info) {
      i5DmGlistCleanup(&radio_info->opclass_list);
      free(radio_info);
    }
    i5DmChannelScanRequestInfoFree(chscan_req);
  }

  return ret;
}

/* Find Target Device is in PATH of Source Device or not */
int i5DmFindDeviceInPath(i5_dm_device_type *src_device, i5_dm_device_type *tgt_device,
  unsigned char *out_NbIF, int out_NbIF_len)
{
  int device_in_path;
  i5_dm_bss_type *bh_bss;
  unsigned char iter_NbIF[MAC_ADDR_LEN];
  i5_dm_1905_neighbor_type *neighbor;

  /* Reset Local Variables */
  device_in_path = 0;
  bh_bss = NULL;
  bzero(iter_NbIF, MAC_ADDR_LEN);

  /* Validate Args */
  if (!src_device || !tgt_device) {
    goto end;
  }
  if (!out_NbIF || !(out_NbIF_len == MAC_ADDR_LEN) ||
    !src_device->Ieee1905NeighborNumberOfEntries) {
    i5Trace("SEARCH END EXIT_1: SRC["MACDBG"] for TGT["MACDBG"]\n",
      MAC2STRDBG(src_device->DeviceId), MAC2STRDBG(tgt_device->DeviceId));
    goto end;
  }

  /* Loop through all Neighbors in Source Device */
  for (neighbor = src_device->neighbor1905_list.ll.next; neighbor; neighbor = neighbor->ll.next) {

    /* Reset Loop Variables */
    device_in_path = 0;
    bh_bss = NULL;
    bzero(iter_NbIF, MAC_ADDR_LEN);

    /* Validate Current Neighbor : Make Sure :
     * Current Neighbor's NbAL (Nbr Device Ptr) & NbIF (Nbr Device's BH STA MAC) are Valid,
     * Current Neighbor's LcIf is Backhaul BSS to ensure Search happens only Downstream
     */
    if (!neighbor->pNeighDevice ||
      (eacmp(neighbor->NeighborInterfaceId, &ether_null) == 0) ||
      ((bh_bss = i5DmFindBSSFromDevice(src_device, neighbor->LocalInterfaceId)) == NULL) ||
      !I5_IS_BSS_BACKHAUL(bh_bss->mapFlags)) {
      i5Trace("SEARCH NA: SRC["MACDBG"] NOT searching for TGT["MACDBG"] "
        "in its INVALID Neighbor["MACDBG"]\n", MAC2STRDBG(src_device->DeviceId),
        MAC2STRDBG(tgt_device->DeviceId), MAC2STRDBG(neighbor->Ieee1905Id));
      continue;
    }
    i5Trace("SEARCH START: SRC["MACDBG"] searching for TGT["MACDBG"] "
      "in its VALID Neighbor["MACDBG"]\n", MAC2STRDBG(src_device->DeviceId),
      MAC2STRDBG(tgt_device->DeviceId), MAC2STRDBG(neighbor->Ieee1905Id));

    /* Remember Current Neighbor's NbIF = BH STA MAC */
    eacopy(neighbor->NeighborInterfaceId, iter_NbIF);

    /* IF NbAL == Target Device's AL, Set Device In PATH = 1, Break Out */
    if (eacmp(neighbor->Ieee1905Id, tgt_device->DeviceId) == 0) {
      device_in_path = 1;
      i5Trace("SEARCH END EXIT_2: SRC["MACDBG"] FOUND TGT["MACDBG"] "
        "== Neighbor["MACDBG"]\n", MAC2STRDBG(src_device->DeviceId),
        MAC2STRDBG(tgt_device->DeviceId), MAC2STRDBG(neighbor->Ieee1905Id));
      goto end;
    }

    /* Loop through all Neighbors in Current Neighbor Device */
    device_in_path = i5DmFindDeviceInPath(neighbor->pNeighDevice, tgt_device,
      out_NbIF, out_NbIF_len);

    /* IF Any of the Neighbors in Current Neighbor Device has Target Device, Break Out */
    if ((device_in_path == 1) && (eacmp(out_NbIF, &ether_null) != 0)) {
    i5Trace("SEARCH END EXIT_3: SRC["MACDBG"] FOUND TGT["MACDBG"] "
      "in its VALID Neighbor["MACDBG"]\n", MAC2STRDBG(src_device->DeviceId),
      MAC2STRDBG(tgt_device->DeviceId), MAC2STRDBG(neighbor->Ieee1905Id));
      goto end;
    }
  }

end:
  if (device_in_path == 1) {
    /* Return Current Neighbor's NbIF = BH STA MAC */
    eacopy(iter_NbIF, out_NbIF);
  } else if (out_NbIF) {
    /* Return NULL MAC */
    bzero(out_NbIF, out_NbIF_len);
  }
  return device_in_path;
}

/* Find forced inactive main */
i5_frcd_inact_main_t *i5DmFindForcedInactiveMain(char *ifname)
{
  i5_frcd_inact_main_t *frcd_inact_main = NULL;

  /* Traverse each forced inactive list */
  foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
    i5_dm_network_topology.frcd_inact_main) {

    /* Check for ifname */
    if (!strncmp(frcd_inact_main->ifname, ifname, sizeof(frcd_inact_main->ifname))) {
      i5TraceInfo("%s found with mld_unit %d\n", ifname, frcd_inact_main->mld_unit);
      return frcd_inact_main;
    }
  }

  return NULL;
}

/* Add forced inactive main to the list */
i5_frcd_inact_main_t *i5DmAddForcedInactiveMain(char *ifname, int8 mld_unit)
{
  i5_frcd_inact_main_t *frcd_inact_main = NULL;

  /* Check whether the BSS already present or not */
  frcd_inact_main = i5DmFindForcedInactiveMain(ifname);
  if (frcd_inact_main) {
    frcd_inact_main->mld_unit = mld_unit;
    goto end;
  }

  /* Create a Forced inactive BSS item */
  frcd_inact_main = (i5_frcd_inact_main_t*)calloc(1, sizeof(*frcd_inact_main));
  if (!frcd_inact_main) {
    goto end;
  }

  I5STRNCPY(frcd_inact_main->ifname, ifname, sizeof(frcd_inact_main->ifname));
  frcd_inact_main->mld_unit = mld_unit;

  ieee1905_glist_append(&i5_dm_network_topology.frcd_inact_main, (dll_t*)frcd_inact_main);

  i5TraceInfo("Added %s with mld_unit %d to forced inactive list\n",
    frcd_inact_main->ifname, frcd_inact_main->mld_unit);

end:
  return frcd_inact_main;
}

/* Find the BSS with highest band for a forced inactive main */
i5_dm_bss_type *i5DmFindMatchingBSSForForcedInactiveMain(i5_dm_device_type *pDevice, int8 mld_unit)
{
  i5_dm_interface_type *iter_ifr;
  i5_dm_bss_type *iter_bss, *pbss = NULL;
  uint8 band = 0;

  foreach_i5glist_item(iter_ifr, i5_dm_interface_type, pDevice->interface_list) {

    if (I5_IFR_IS_MAIN_LINK(iter_ifr)) {
      continue;
    }

    foreach_i5glist_item(iter_bss, i5_dm_bss_type, iter_ifr->bss_list) {
      if (iter_bss->mld_unit != mld_unit) {
        continue;
      }

      if (iter_ifr->band > band) {
        band = iter_ifr->band;
        pbss = iter_bss;
      }
    }
  }

  return pbss;
}

/* Returns the bss where single link mlo sta is associated otherwise NULL */
i5_dm_bss_type *i5DmFindAssociatedBSSOfSingleLinkMLOSTA(i5_dm_clients_type *sta)
{
  i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;
  i5_dm_device_type *device = NULL;
  i5_dm_bss_type *bss = NULL;

  if (!I5_CLIENT_IS_ANY_MLO(sta)) {
    return NULL;
  }

  if (sta->mld_conf->affiliated_stas.count > 1) {
    return NULL;
  }

  device = I5_DEV_FROM_CLIENT(sta);
  foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
    sta->mld_conf->affiliated_stas) {
    bss = i5DmFindBSSFromDevice(device, affiliated_sta->bssid);
  }

  return bss;
}

/* Create new dummy BSS for forced inactive main */
i5_dm_bss_type *i5DmForcedInactiveMainDummyBSSNew(unsigned char *bssid, char *ifname, unsigned char *ssid,
  unsigned char ssid_len, unsigned char mapFlags, int8 mld_unit)
{
  i5_dm_bss_type *newBSS = (i5_dm_bss_type *)malloc(sizeof(i5_dm_bss_type));

  if (!newBSS) {
    i5TraceDirPrint("Malloc Failed to Add Dummy BSS " I5_MAC_FMT "In Interface\n",
      I5_MAC_PRM(bssid));
    return  NULL;
  }

  i5Trace("Dummy New BSSID["I5_MAC_DELIM_FMT"] mapFlags 0x%x\n", I5_MAC_PRM(bssid), mapFlags);
  bzero(newBSS, sizeof(*newBSS));
  I5STRNCPY(newBSS->ifname, ifname, sizeof(newBSS->ifname));
  eacopy(bssid, newBSS->BSSID);
  I5STRNCPY((char*)newBSS->ssid.SSID, (char*)ssid, sizeof(newBSS->ssid.SSID));
  newBSS->ssid.SSID_len = ssid_len;

  newBSS->mapFlags = mapFlags;

  newBSS->mld_unit = mld_unit;
  newBSS->flags |= I5_BSS_FLAG_MLO_ENAB;

  return newBSS;
}

/* Get the supported cipher suites and count */
i5_cipher_t *i5DmGetSupportedCipherSuites(uint8 *cipher_suite_count)
{
  *cipher_suite_count = (uint8)(sizeof(i5_dm_supported_ciphers) / sizeof(i5_dm_supported_ciphers[0]));

  return i5_dm_supported_ciphers;
}

/* Check if owe is enabled in any wireless interfaces  */
int i5DmOweTransitionEnabledInAnyIfr(i5_dm_device_type *pdevice)
{
  i5_dm_interface_type *ifr;

  if (pdevice == NULL) {
    return 0;
  }

  foreach_i5glist_item(ifr, i5_dm_interface_type, pdevice->interface_list) {
    if (I5_IS_IFR_MAIN_WIRELESS(ifr->flags) &&
      I5_IS_IFR_OWE_TRANSITON_ENAB(ifr->flags)) {
      return 1;
    }
  }

  return 0;
}

#ifdef MULTIAP_PLUGFEST
/* Add message type to start buffer message list */
i5_message_types_list_t *i5DmAddMessageTypeToList(ieee1905_glist_t *list,
  unsigned short in_message_type)
{
  i5_message_types_list_t *message_type;

  message_type = (i5_message_types_list_t*)calloc(1, sizeof(*message_type));
  if (!message_type) {
    i5TraceDirPrint("malloc error\n");
    return NULL;
  }

  message_type->message_type = in_message_type;
  ieee1905_glist_append(list, (dll_t*)message_type);
  i5Trace("Added message type 0x%04x\n", in_message_type);
  return message_type;
}

/* Find message type in start buffer message list */
i5_message_types_list_t *i5DmFindMessageTypeInList(ieee1905_glist_t *list,
  unsigned short in_message_type)
{
  i5_message_types_list_t *message_type;

  /* For each item in the list */
  foreach_iglist_item(message_type, i5_message_types_list_t, *list) {
    if (message_type->message_type == in_message_type) {
      return message_type;
    }
  }

  return NULL;
}

/* Add message type and identifier to bufferred message list */
i5_buffered_messages_t *i5DmAddToBufferedMessageList(ieee1905_glist_t *list,
  unsigned short message_type, unsigned short message_identifier)
{
  i5_buffered_messages_t *buffered_message;

  buffered_message = (i5_buffered_messages_t*)calloc(1, sizeof(*buffered_message));
  if (!buffered_message) {
    i5TraceDirPrint("malloc error\n");
    return NULL;
  }

  ieee1905_glist_init(&buffered_message->tlvs_list);
  buffered_message->message_type = message_type;
  buffered_message->message_identifier = message_identifier;
  ieee1905_glist_append(list, (dll_t*)buffered_message);
  i5Trace("Added message type 0x%04x identifier 0x%04x\n", message_type, message_identifier);
  return buffered_message;
}

/* Find message type and identifier in bufferred message list */
i5_buffered_messages_t *i5DmFindBufferedMessageInList(ieee1905_glist_t *list,
  unsigned short message_type, unsigned short message_identifier)
{
  i5_buffered_messages_t *buffered_message;

  /* For each item in the list */
  foreach_iglist_item(buffered_message, i5_buffered_messages_t, *list) {
    if ((buffered_message->message_type == message_type) &&
      (!message_identifier || (buffered_message->message_identifier == message_identifier))) {
      return buffered_message;
    }
  }

  return NULL;
}

/* Add TLV type to bufferred TLV types list */
i5_tlv_types_list_t *i5DmAddToBufferedTLVTypesList(ieee1905_glist_t *list,
  unsigned char type)
{
  i5_tlv_types_list_t *tlv_type;

  tlv_type = (i5_tlv_types_list_t*)calloc(1, sizeof(*tlv_type));
  if (!tlv_type) {
    i5TraceDirPrint("malloc error\n");
    return NULL;
  }

  tlv_type->type = type;
  ieee1905_glist_append(list, (dll_t*)tlv_type);
  i5Trace("Added TLV type 0x%02x\n", type);
  return tlv_type;
}
#endif /* MULTIAP_PLUGFEST */

/* Clean up BSS info table */
void i5DmBSSInfoListCleanup(ieee1905_glist_t *list)
{
  ieee1905_client_bssinfo_type *bss_info;

  /* Cleanup Each BSS info table Item's allocated element */
  foreach_iglist_item(bss_info, ieee1905_client_bssinfo_type, *list) {
    if (bss_info->security_ie) {
      free(bss_info->security_ie);
    }
    bss_info->security_ie_len = 0;
  }

  /* cleaunp BSS info table */
  i5DmGlistCleanup(list);
}

/* In controller's stored bSTA MLD configuration list, find the bSTA MLD configuration for the
 * given AL MAC address
 */
i5_ctrl_bsta_mld_conf_t *i5DmFindControllerStoredbSTAMLDConf(unsigned char *al_mac)
{
  i5_ctrl_bsta_mld_conf_t *ctrl_bsta_mld_conf;

  foreach_iglist_item(ctrl_bsta_mld_conf, i5_ctrl_bsta_mld_conf_t,
    i5_config.ctrl_bsta_mld_confs) {
    if (eacmp(al_mac, ctrl_bsta_mld_conf->ALID)) {
      continue;
    }

    return ctrl_bsta_mld_conf;
  }

  return NULL;
}
