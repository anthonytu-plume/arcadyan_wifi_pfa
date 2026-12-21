/*
 * Decode functions which provides decoding of ANQP packets as defined in 802.11u.
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
* $Id: bcm_decode_anqp.c 878315 2026-09-01 07:55:22Z $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "802.11.h"
#include "trace.h"
#include "bcm_decode_anqp.h"

#define IENAME_OFFSET 256

const char IENAME_UNKNOWN[] = "unknown";
const char IENAME_VENDOR_SPEC[] = "ANQP_ID_VENDOR_SPECIFIC_LIST";
const char *IENAME_STRINGS[] = {
	"ANQP_ID_QUERY_LIST",
	"ANQP_ID_CAPABILITY_LIST",
	"ANQP_ID_VENUE_NAME_INFO",
	"ANQP_ID_EMERGENCY_CALL_NUMBER_INFO",
	"ANQP_ID_NETWORK_AUTHENTICATION_TYPE_INFO",
	"ANQP_ID_ROAMING_CONSORTIUM_LIST",
	"ANQP_ID_IP_ADDRESS_TYPE_AVAILABILITY_INFO",
	"ANQP_ID_NAI_REALM_LIST",
	"ANQP_ID_G3PP_CELLULAR_NETWORK_INFO",
	"ANQP_ID_AP_GEOSPATIAL_LOCATION",
	"ANQP_ID_AP_CIVIC_LOCATION",
	"ANQP_ID_AP_LOCATION_PUBLIC_ID_URI",
	"ANQP_ID_DOMAIN_NAME_LIST",
	"ANQP_ID_EMERGENCY_ALERT_ID_URI",
	"ANQP_ID_UNUSED",
	"ANQP_ID_EMERGENCY_NAI",
	"ANQP_ID_NEIGHBOR_REPORT"
};

static void printAnqpDecode(bcm_decode_anqp_t *anqp)
{
	WL_P2PO(("decoded ANQP IEs:\n"));

#ifndef BCM_DECODE_NO_ANQP
	if (anqp->anqpQueryListBuffer) {
		WL_PRPKT("   ANQP_QUERY_LIST",
			anqp->anqpQueryListBuffer, anqp->anqpQueryListLength);
	}
	if (anqp->anqpCapabilityListBuffer) {
		WL_PRPKT("   ANQP_CAPABILITY_LIST",
			anqp->anqpCapabilityListBuffer, anqp->anqpCapabilityListLength);
	}
	if (anqp->venueNameInfoBuffer) {
		WL_PRPKT("   VENUE_NAME_INFO",
			anqp->venueNameInfoBuffer, anqp->venueNameInfoLength);
	}
	if (anqp->emergencyCallNumberInfoBuffer) {
		WL_PRPKT("   EMERGENCY_CALL_NUMBER_INFO",
			anqp->emergencyCallNumberInfoBuffer,
			anqp->emergencyCallNumberInfoLength);
	}
	if (anqp->networkAuthenticationTypeInfoBuffer) {
		WL_PRPKT("   NETWORK_AUTHENTICATION_TYPE_INFO",
			anqp->networkAuthenticationTypeInfoBuffer,
			anqp->networkAuthenticationTypeInfoLength);
	}
	if (anqp->roamingConsortiumListBuffer) {
		WL_PRPKT("   ROAMING_CONSORTIUM_LIST",
			anqp->roamingConsortiumListBuffer,
			anqp->roamingConsortiumListLength);
	}
	if (anqp->ipAddressTypeAvailabilityInfoBuffer) {
		WL_PRPKT("   IP_ADDRESS_TYPE_AVAILABILITY_INFO",
			anqp->ipAddressTypeAvailabilityInfoBuffer,
			anqp->ipAddressTypeAvailabilityInfoLength);
	}
	if (anqp->naiRealmListBuffer) {
		WL_PRPKT("   NAI_REALM_LIST",
			anqp->naiRealmListBuffer, anqp->naiRealmListLength);
	}
	if (anqp->g3ppCellularNetworkInfoBuffer) {
		WL_PRPKT("   G3PP_CELLULAR_NETWORK_INFO",
			anqp->g3ppCellularNetworkInfoBuffer,
			anqp->g3ppCellularNetworkInfoLength);
	}
	if (anqp->apGeospatialLocationBuffer) {
		WL_PRPKT("   AP_GEOSPATIAL_LOCATION",
			anqp->apGeospatialLocationBuffer, anqp->apGeospatialLocationLength);
	}
	if (anqp->apCivicLocationBuffer) {
		WL_PRPKT("   AP_CIVIC_LOCATION",
			anqp->apCivicLocationBuffer, anqp->apCivicLocationLength);
	}
	if (anqp->apLocationPublicIdUriBuffer) {
		WL_PRPKT("   AP_LOCATION_PUBLIC_ID_URI",
			anqp->apLocationPublicIdUriBuffer,
			anqp->apLocationPublicIdUriLength);
	}
	if (anqp->domainNameListBuffer) {
		WL_PRPKT("   DOMAIN_NAME_LIST",
			anqp->domainNameListBuffer, anqp->domainNameListLength);
	}
	if (anqp->emergencyAlertIdUriBuffer) {
		WL_PRPKT("   EMERGENCY_ALERT_ID_URI",
			anqp->emergencyAlertIdUriBuffer, anqp->emergencyAlertIdUriLength);
	}
	if (anqp->emergencyNaiBuffer) {
		WL_PRPKT("   EMERGENCY_NAI",
			anqp->emergencyNaiBuffer, anqp->emergencyNaiLength);
	}
	if (anqp->anqpVendorSpecificListBuffer) {
		WL_PRPKT("   ANQP_VENDOR_SPECIFIC_LIST",
			anqp->anqpVendorSpecificListBuffer,
			anqp->anqpVendorSpecificListLength);
	}
	if (anqp->wfaServiceDiscoveryBuffer) {
		WL_PRPKT("   WFA service discovery",
			anqp->wfaServiceDiscoveryBuffer,
			anqp->wfaServiceDiscoveryLength);
	}

#endif	/* BCM_DECODE_NO_ANQP */

#ifndef BCM_DECODE_NO_HOTSPOT_ANQP
	bcm_decode_hspot_anqp_print(&anqp->hspot);
#endif	/* BCM_DECODE_NO_HOTSPOT_ANQP */
}

/* decode ANQP */
int bcm_decode_anqp(bcm_decode_t *pkt, bcm_decode_anqp_t *anqp)
{
	int nextIeOffset = 0;
	int ieCount = 0;

	WL_PRPKT("packet for ANQP decoding",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	memset(anqp, 0, sizeof(*anqp));

	while (nextIeOffset < bcm_decode_buf_length(pkt)) {
		uint16 id;
		uint16 length;
		int dataLength;
		uint8 *dataPtr;

		bcm_decode_offset_set(pkt, nextIeOffset);
		WL_TRACE(("decoding offset 0x%x\n", bcm_decode_offset(pkt)));

		/* minimum ID and length */
		if (bcm_decode_remaining(pkt) < 4) {
			WL_P2PO(("ID and length too short\n"));
			break;
		}

		(void)bcm_decode_le16(pkt, &id);
		(void)bcm_decode_le16(pkt, &length);

		/* check length */
		if (length > bcm_decode_remaining(pkt)) {
			WL_P2PO(("length exceeds packet %d > %d\n",
				length, bcm_decode_remaining(pkt)));
			break;
		}
		nextIeOffset = bcm_decode_offset(pkt) + length;

		/* data */
		dataLength = length;
		dataPtr = bcm_decode_current_ptr(pkt);

		switch (id)
		{
#ifndef BCM_DECODE_NO_ANQP
		case ANQP_ID_QUERY_LIST:
			anqp->anqpQueryListLength = dataLength;
			anqp->anqpQueryListBuffer = dataPtr;
			break;
		case ANQP_ID_CAPABILITY_LIST:
			anqp->anqpCapabilityListLength = dataLength;
			anqp->anqpCapabilityListBuffer = dataPtr;
			break;
		case ANQP_ID_VENUE_NAME_INFO:
			anqp->venueNameInfoLength = dataLength;
			anqp->venueNameInfoBuffer = dataPtr;
			break;
		case ANQP_ID_EMERGENCY_CALL_NUMBER_INFO:
			anqp->emergencyCallNumberInfoLength = dataLength;
			anqp->emergencyCallNumberInfoBuffer = dataPtr;
			break;
		case ANQP_ID_NETWORK_AUTHENTICATION_TYPE_INFO:
			anqp->networkAuthenticationTypeInfoLength = dataLength;
			anqp->networkAuthenticationTypeInfoBuffer = dataPtr;
			break;
		case ANQP_ID_ROAMING_CONSORTIUM_LIST:
			anqp->roamingConsortiumListLength = dataLength;
			anqp->roamingConsortiumListBuffer = dataPtr;
			break;
		case ANQP_ID_IP_ADDRESS_TYPE_AVAILABILITY_INFO:
			anqp->ipAddressTypeAvailabilityInfoLength = dataLength;
			anqp->ipAddressTypeAvailabilityInfoBuffer = dataPtr;
			break;
		case ANQP_ID_NAI_REALM_LIST:
			anqp->naiRealmListLength = dataLength;
			anqp->naiRealmListBuffer = dataPtr;
			break;
		case ANQP_ID_G3PP_CELLULAR_NETWORK_INFO:
			anqp->g3ppCellularNetworkInfoLength = dataLength;
			anqp->g3ppCellularNetworkInfoBuffer = dataPtr;
			break;
		case ANQP_ID_AP_GEOSPATIAL_LOCATION:
			anqp->apGeospatialLocationLength = dataLength;
			anqp->apGeospatialLocationBuffer = dataPtr;
			break;
		case ANQP_ID_AP_CIVIC_LOCATION:
			anqp->apCivicLocationLength = dataLength;
			anqp->apCivicLocationBuffer = dataPtr;
			break;
		case ANQP_ID_AP_LOCATION_PUBLIC_ID_URI:
			anqp->apLocationPublicIdUriLength = dataLength;
			anqp->apLocationPublicIdUriBuffer = dataPtr;
			break;
		case ANQP_ID_DOMAIN_NAME_LIST:
			anqp->domainNameListLength = dataLength;
			anqp->domainNameListBuffer = dataPtr;
			break;
		case ANQP_ID_EMERGENCY_ALERT_ID_URI:
			anqp->emergencyAlertIdUriLength = dataLength;
			anqp->emergencyAlertIdUriBuffer = dataPtr;
			break;
		case ANQP_ID_EMERGENCY_NAI:
			anqp->emergencyNaiLength = dataLength;
			anqp->emergencyNaiBuffer = dataPtr;
			break;
#endif	/* BCM_DECODE_NO_ANQP */
		case ANQP_ID_VENDOR_SPECIFIC_LIST:
		{
			bcm_decode_t vs;
			uint16 sui;

			bcm_decode_init(&vs, dataLength, dataPtr);
			if (bcm_decode_anqp_wfa_service_discovery(&vs, &sui)) {
				anqp->wfaServiceDiscoveryLength = dataLength;
				anqp->wfaServiceDiscoveryBuffer = dataPtr;
				break;
			}

#ifndef BCM_DECODE_NO_HOTSPOT_ANQP
			/* include ID and length */
			bcm_decode_init(&vs, dataLength + 4, dataPtr - 4);
			/* hotspot decode */
			if (bcm_decode_hspot_anqp(&vs, FALSE, &anqp->hspot) == 0)
#endif	/* BCM_DECODE_NO_HOTSPOT_ANQP */
			{
				/* not decoded */
				anqp->anqpVendorSpecificListLength = dataLength;
				anqp->anqpVendorSpecificListBuffer = dataPtr;
			}
		}
			break;
		default:
			WL_P2PO(("invalid ID %d\n", id));
			continue;
			break;
		}

		/* count IEs decoded */
		ieCount++;
	}

	if (ieCount > 0)
		printAnqpDecode(anqp);

	return ieCount;
}

const char *ieName(uint16 id)
{
	const char *str;
	BCM_REFERENCE(str);

	if (id == ANQP_ID_VENDOR_SPECIFIC_LIST) {
		str = IENAME_VENDOR_SPEC;
	} else if (id > ANQP_ID_NEIGHBOR_REPORT || id < ANQP_ID_QUERY_LIST) {
		str = IENAME_UNKNOWN;
	} else {
		str = IENAME_STRINGS[id - IENAME_OFFSET];
	}
	return str;
}

/* decode ANQP query list */
int bcm_decode_anqp_query_list(bcm_decode_t *pkt, bcm_decode_anqp_query_list_t *queryList)
{
	int count, i;

	WL_PRPKT("packet for ANQP query list decoding",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	memset(queryList, 0, sizeof(*queryList));

	if (bcm_decode_is_zero_length(pkt))
		return TRUE;

	count =  bcm_decode_remaining(pkt) / 2;
	for (i = 0; i < count; i++) {
		if (i >= BCM_DECODE_ANQP_MAX_LIST_SIZE) {
			WL_ERROR(("truncating query list to %d\n",
				BCM_DECODE_ANQP_MAX_LIST_SIZE));
			return FALSE;
		}
		(void)bcm_decode_le16(pkt, &queryList->queryId[queryList->queryLen++]);
	}

	queryList->isDecodeValid = TRUE;
	return TRUE;
}

/* print decoded ANQP query list */
void bcm_decode_anqp_query_list_print(bcm_decode_anqp_query_list_t *queryList)
{
	int i;

	if (!queryList->isDecodeValid)
		return;

	WL_PRINT(("----------------------------------------\n"));
	WL_PRINT(("decoded ANQP query list:\n"));
	WL_PRINT(("query count = %d\n", queryList->queryLen));

	for (i = 0; i < queryList->queryLen; i++) {
		WL_PRINT(("   %s (%d)\n",
			ieName(queryList->queryId[i]), queryList->queryId[i]));
	}
}

/* decode WFA service discovery */
int bcm_decode_anqp_wfa_service_discovery(bcm_decode_t *pkt, uint16 *serviceUpdateIndicator)
{
	uint8 oui[WFA_OUI_LEN];
	uint8 ouiSubtype;

	WL_PRPKT("packet for ANQP query vendor specific",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	/* check OUI */
	if (!bcm_decode_bytes(pkt, WFA_OUI_LEN, oui) ||
		memcmp(oui, WFA_OUI, WFA_OUI_LEN) != 0) {
		return FALSE;
	}
	if (!bcm_decode_byte(pkt, &ouiSubtype) || ouiSubtype != ANQP_OUI_SUBTYPE) {
		return FALSE;
	}
	if (!bcm_decode_le16(pkt, serviceUpdateIndicator)) {
		return FALSE;
	}
	return TRUE;
}
