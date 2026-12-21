/*
 * Decode functions which provides decoding of Hotspot2.0 ANQP packets
 * as defined in Hotspot2.0 specification.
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
* $Id: bcm_decode_hspot_anqp.c 878315 2026-09-01 07:55:22Z $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "802.11.h"
#include "trace.h"
#include "bcm_decode_hspot_anqp.h"

/* print decoded hotspot ANQP */
void bcm_decode_hspot_anqp_print(bcm_decode_hspot_anqp_t *hspot)
{
	WL_P2PO(("decoded hotspot ANQP frame:\n"));

	if (hspot->queryListBuffer) {
		WL_PRPKT("   query list",
			hspot->queryListBuffer, hspot->queryListLength);
	}
	if (hspot->capabilityListBuffer) {
		WL_PRPKT("   capability list",
			hspot->capabilityListBuffer, hspot->capabilityListLength);
	}
	if (hspot->operatorFriendlyNameBuffer) {
		WL_PRPKT("   operator friendly name",
			hspot->operatorFriendlyNameBuffer,
			hspot->operatorFriendlyNameLength);
	}
	if (hspot->wanMetricsBuffer) {
		WL_PRPKT("   wan metrics",
			hspot->wanMetricsBuffer, hspot->wanMetricsLength);
	}
	if (hspot->connectionCapabilityBuffer) {
		WL_PRPKT("   connection capability",
			hspot->connectionCapabilityBuffer,
			hspot->connectionCapabilityLength);
	}
	if (hspot->naiHomeRealmQueryBuffer) {
		WL_PRPKT("   NAI home realm query",
			hspot->naiHomeRealmQueryBuffer,
			hspot->naiHomeRealmQueryLength);
	}
	if (hspot->opClassIndicationBuffer) {
		WL_PRPKT("   operating class indication",
			hspot->opClassIndicationBuffer,
			hspot->opClassIndicationLength);
	}
	if (hspot->onlineSignupProvidersBuffer) {
		WL_PRPKT("   online sign-up providers",
			hspot->onlineSignupProvidersBuffer,
			hspot->onlineSignupProvidersLength);
	}
	if (hspot->anonymousNaiBuffer) {
		WL_PRPKT("   anonymous NAI",
			hspot->anonymousNaiBuffer,
			hspot->anonymousNaiLength);
	}
	if (hspot->iconRequestBuffer) {
		WL_PRPKT("   icon request",
			hspot->iconRequestBuffer,
			hspot->iconRequestLength);
	}
	if (hspot->iconBinaryFileBuffer) {
		WL_PRPKT("   icon binary file",
			hspot->iconBinaryFileBuffer,
			hspot->iconBinaryFileLength);
	}
}

/* decode hotspot ANQP frame */
int bcm_decode_hspot_anqp(bcm_decode_t *pkt, int isReset, bcm_decode_hspot_anqp_t *hspot)
{
	int nextIeOffset = 0;
	int ieCount = 0;

	WL_PRPKT("packet for hotspot ANQP decoding",
		bcm_decode_buf(pkt), bcm_decode_buf_length(pkt));

	if (isReset)
		memset(hspot, 0, sizeof(*hspot));

	while (nextIeOffset < bcm_decode_buf_length(pkt)) {
		uint16 infoId;
		uint16 length;
		uint8 oui[WFA_OUI_LEN];
		uint8 type;
		uint8 subtype;
		uint8 reserved;
		int dataLength;
		uint8 *dataPtr;

		bcm_decode_offset_set(pkt, nextIeOffset);
		WL_P2PO(("decoding offset 0x%x\n", bcm_decode_offset(pkt)));

		/* minimum ID and length */
		if (bcm_decode_remaining(pkt) < 4) {
			WL_P2PO(("ID and length too short\n"));
			break;
		}

		(void)bcm_decode_le16(pkt, &infoId);
		(void)bcm_decode_le16(pkt, &length);

		/* check length */
		if (length > bcm_decode_remaining(pkt)) {
			WL_P2PO(("length exceeds packet %d > %d\n",
				length, bcm_decode_remaining(pkt)));
			break;
		}
		nextIeOffset = bcm_decode_offset(pkt) + length;

		/* check ID */
		if (infoId != ANQP_ID_VENDOR_SPECIFIC_LIST) {
			WL_P2PO(("invalid ID 0x%04x\n", infoId));
			continue;
		}

		if (length < HSPOT_LENGTH_OVERHEAD) {
			WL_P2PO(("length too short %d < %d\n",
				length, HSPOT_LENGTH_OVERHEAD));
			continue;
		}

		/* check OUI */
		if (!bcm_decode_bytes(pkt, WFA_OUI_LEN, oui) ||
			memcmp(oui, WFA_OUI, WFA_OUI_LEN) != 0)
			continue;

		/* check type */
		if (!bcm_decode_byte(pkt, &type) || type != HSPOT_ANQP_OUI_TYPE)
			continue;

		if (!bcm_decode_byte(pkt, &subtype))
			continue;

		if (!bcm_decode_byte(pkt, &reserved))
			continue;

		/* remaining data */
		dataLength = length - HSPOT_LENGTH_OVERHEAD;
		dataPtr = bcm_decode_current_ptr(pkt);

		switch (subtype)
		{
		case HSPOT_SUBTYPE_QUERY_LIST:
			hspot->queryListLength = dataLength;
			hspot->queryListBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_CAPABILITY_LIST:
			hspot->capabilityListLength = dataLength;
			hspot->capabilityListBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_OPERATOR_FRIENDLY_NAME:
			hspot->operatorFriendlyNameLength = dataLength;
			hspot->operatorFriendlyNameBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_WAN_METRICS:
			hspot->wanMetricsLength = dataLength;
			hspot->wanMetricsBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_CONNECTION_CAPABILITY:
			hspot->connectionCapabilityLength = dataLength;
			hspot->connectionCapabilityBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_NAI_HOME_REALM_QUERY:
			hspot->naiHomeRealmQueryLength = dataLength;
			hspot->naiHomeRealmQueryBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_OPERATING_CLASS_INDICATION:
			hspot->opClassIndicationLength = dataLength;
			hspot->opClassIndicationBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_ONLINE_SIGNUP_PROVIDERS:
			hspot->onlineSignupProvidersLength = dataLength;
			hspot->onlineSignupProvidersBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_ANONYMOUS_NAI:
			hspot->anonymousNaiLength = dataLength;
			hspot->anonymousNaiBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_ICON_REQUEST:
			hspot->iconRequestLength = dataLength;
			hspot->iconRequestBuffer = dataPtr;
			break;
		case HSPOT_SUBTYPE_ICON_BINARY_FILE:
			hspot->iconBinaryFileLength = dataLength;
			hspot->iconBinaryFileBuffer = dataPtr;
			break;
		default:
			WL_P2PO(("invalid subtype %d\n", subtype));
			continue;
			break;
		}

		/* count IEs decoded */
		ieCount++;
	}

	return ieCount;
}

/* decode query list */
int bcm_decode_hspot_anqp_query_list(bcm_decode_t *pkt,
	bcm_decode_hspot_anqp_query_list_t *queryList)
{
	int count, i;

	WL_PRPKT("packet for hotspot query list decoding",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	memset(queryList, 0, sizeof(*queryList));

	if (bcm_decode_is_zero_length(pkt))
		return TRUE;

	count =  bcm_decode_remaining(pkt);
	for (i = 0; i < count; i++) {
		if (i >= BCM_DECODE_ANQP_MAX_LIST_SIZE) {
			WL_ERROR(("truncating query list to %d\n",
				BCM_DECODE_ANQP_MAX_LIST_SIZE));
			return FALSE;
		}
		(void)bcm_decode_byte(pkt, &queryList->queryId[queryList->queryLen++]);
	}

	queryList->isDecodeValid = TRUE;
	return TRUE;
}

static char *idToStr(int id)
{
	char *str;

	switch (id) {
	case HSPOT_SUBTYPE_QUERY_LIST:
		str = "HSPOT_SUBTYPE_QUERY_LIST";
		break;
	case HSPOT_SUBTYPE_CAPABILITY_LIST:
		str = "HSPOT_SUBTYPE_CAPABILITY_LIST";
		break;
	case HSPOT_SUBTYPE_OPERATOR_FRIENDLY_NAME:
		str = "HSPOT_SUBTYPE_OPERATOR_FRIENDLY_NAME";
		break;
	case HSPOT_SUBTYPE_WAN_METRICS:
		str = "HSPOT_SUBTYPE_WAN_METRICS";
		break;
	case HSPOT_SUBTYPE_CONNECTION_CAPABILITY:
		str = "HSPOT_SUBTYPE_CONNECTION_CAPABILITY";
		break;
	case HSPOT_SUBTYPE_NAI_HOME_REALM_QUERY:
		str = "HSPOT_SUBTYPE_NAI_HOME_REALM_QUERY";
		break;
	case HSPOT_SUBTYPE_OPERATING_CLASS_INDICATION:
		str = "HSPOT_SUBTYPE_OPERATING_CLASS_INDICATION";
		break;
	case HSPOT_SUBTYPE_ONLINE_SIGNUP_PROVIDERS:
		str = "HSPOT_SUBTYPE_ONLINE_SIGNUP_PROVIDERS";
		break;
	case HSPOT_SUBTYPE_ANONYMOUS_NAI:
		str = "HSPOT_SUBTYPE_ANONYMOUS_NAI";
		break;
	case HSPOT_SUBTYPE_ICON_REQUEST:
		str = "HSPOT_SUBTYPE_ICON_REQUEST";
		break;
	case HSPOT_SUBTYPE_ICON_BINARY_FILE:
		str = "HSPOT_SUBTYPE_ICON_BINARY_FILE";
		break;
	default:
		str = "unknown";
		break;
	}

	return str;
}

/* print decoded query list */
void bcm_decode_hspot_anqp_query_list_print(bcm_decode_hspot_anqp_query_list_t *queryList)
{
	int i;

	if (!queryList->isDecodeValid)
		return;

	WL_PRINT(("----------------------------------------\n"));
	WL_PRINT(("decoded hotspot ANQP query list:\n"));
	WL_PRINT(("query count = %d\n", queryList->queryLen));

	for (i = 0; i < queryList->queryLen; i++) {
		char *queryStr = idToStr(queryList->queryId[i]);
		BCM_REFERENCE(queryStr);
		WL_PRINT(("   %s (%d)\n", queryStr, queryList->queryId[i]));
	}
}

static int pktDecodeHspotAnqpNaiHomeRealmQueryData(bcm_decode_t *pkt,
	bcm_decode_hspot_anqp_nai_home_realm_data_t *data)
{

	if (!bcm_decode_byte(pkt, &data->encoding)) {
		WL_ERROR(("decode error\n"));
		return FALSE;
	}

	if (!bcm_decode_byte(pkt, &data->nameLen)) {
		WL_ERROR(("decode error\n"));
		return FALSE;
	}

	if (data->nameLen > bcm_decode_remaining(pkt)) {
		WL_ERROR(("decode error\n"));
		return FALSE;
	}

	if (data->nameLen && !bcm_decode_bytes(pkt, data->nameLen, (uint8 *)data->name)) {
		WL_ERROR(("decode error\n"));
		return FALSE;
	}
	data->name[data->nameLen] = 0;

	return TRUE;
}

/* decode home realm query */
int bcm_decode_hspot_anqp_nai_home_realm_query(bcm_decode_t *pkt,
	bcm_decode_hspot_anqp_nai_home_realm_query_t *realm)
{
	int i;
	WL_PRPKT("packet for hotspot NAI home realm decoding",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	memset(realm, 0, sizeof(*realm));

	if (bcm_decode_is_zero_length(pkt))
		return TRUE;

	if (!bcm_decode_byte(pkt, &realm->count)) {
		WL_ERROR(("decode error\n"));
		return FALSE;
	}

	if (realm->count > BCM_DECODE_HSPOT_ANQP_MAX_HOME_REALM) {
		WL_ERROR(("home realm count %d > %d\n", realm->count,
			BCM_DECODE_HSPOT_ANQP_MAX_HOME_REALM));
		return FALSE;
	}

	for (i = 0; i < realm->count; i++) {
		if (!pktDecodeHspotAnqpNaiHomeRealmQueryData(pkt,
			&realm->data[i])) {
			return FALSE;
		}
	}

	realm->isDecodeValid = TRUE;
	return TRUE;
}

/* print decoded home realm query */
void bcm_decode_hspot_anqp_nai_home_realm_query_print(
	bcm_decode_hspot_anqp_nai_home_realm_query_t *realm)
{
	int i;

	if (!realm->isDecodeValid)
		return;

	WL_PRINT(("----------------------------------------\n"));
	WL_PRINT(("decoded hotspot ANQP home realm query:\n"));
	WL_PRINT(("   count = %d\n", realm->count));
	for (i = 0; i < realm->count; i++) {
		WL_PRINT(("   realm = %s\n", realm->data[i].name));
	}
}

/* decode icon request */
int bcm_decode_hspot_anqp_icon_request(bcm_decode_t *pkt,
	bcm_decode_hspot_anqp_icon_request_t *request)
{
	WL_PRPKT("packet for hotspot icon request decoding",
		bcm_decode_current_ptr(pkt), bcm_decode_remaining(pkt));

	memset(request, 0, sizeof(*request));

	if (bcm_decode_is_zero_length(pkt))
		return TRUE;

	request->filenameLength = bcm_decode_remaining(pkt);
	if (request->filenameLength > BCM_DECODE_HSPOT_ANQP_MAX_ICON_FILENAME_LENGTH) {
		WL_ERROR(("icon filename exceeds buffer %d > %d\n",
			request->filenameLength, BCM_DECODE_HSPOT_ANQP_MAX_ICON_FILENAME_LENGTH));
		return FALSE;
	}
	if (!bcm_decode_bytes(pkt, request->filenameLength, (uint8 *)request->filename)) {
		WL_ERROR(("bcm_decode_bytes failed"));
		return FALSE;
	}
	request->filename[request->filenameLength] = 0;
	request->isDecodeValid = TRUE;
	return TRUE;

}

/* print icon request */
void bcm_decode_hspot_anqp_icon_request_print(
	bcm_decode_hspot_anqp_icon_request_t *request)
{
	if (!request->isDecodeValid)
		return;

	WL_PRINT(("----------------------------------------\n"));
	WL_PRINT(("decoded icon request:\n"));
	WL_PRINT(("   %s\n", request->filename));
}
