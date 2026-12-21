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
* $Id: bcm_decode_anqp.h 878315 2026-09-01 07:55:22Z $
 */

#ifndef _BCM_DECODE_ANQP_H_
#define _BCM_DECODE_ANQP_H_

#include "typedefs.h"
#include "bcm_decode.h"
#include "bcm_decode_hspot_anqp.h"

typedef struct {
#ifndef BCM_DECODE_NO_ANQP
	int anqpQueryListLength;
	uint8 *anqpQueryListBuffer;
	int anqpCapabilityListLength;
	uint8 *anqpCapabilityListBuffer;
	int venueNameInfoLength;
	uint8 *venueNameInfoBuffer;
	int emergencyCallNumberInfoLength;
	uint8 *emergencyCallNumberInfoBuffer;
	int networkAuthenticationTypeInfoLength;
	uint8 *networkAuthenticationTypeInfoBuffer;
	int roamingConsortiumListLength;
	uint8 *roamingConsortiumListBuffer;
	int ipAddressTypeAvailabilityInfoLength;
	uint8 *ipAddressTypeAvailabilityInfoBuffer;
	int naiRealmListLength;
	uint8 *naiRealmListBuffer;
	int g3ppCellularNetworkInfoLength;
	uint8 *g3ppCellularNetworkInfoBuffer;
	int apGeospatialLocationLength;
	uint8 *apGeospatialLocationBuffer;
	int apCivicLocationLength;
	uint8 *apCivicLocationBuffer;
	int apLocationPublicIdUriLength;
	uint8 *apLocationPublicIdUriBuffer;
	int domainNameListLength;
	uint8 *domainNameListBuffer;
	int emergencyAlertIdUriLength;
	uint8 *emergencyAlertIdUriBuffer;
	int emergencyNaiLength;
	uint8 *emergencyNaiBuffer;
#endif	/* BCM_DECODE_NO_ANQP */
	int anqpVendorSpecificListLength;
	uint8 *anqpVendorSpecificListBuffer;
	int wfaServiceDiscoveryLength;
	uint8 *wfaServiceDiscoveryBuffer;
#ifndef BCM_DECODE_NO_HOTSPOT_ANQP
	/* hotspot specific */
	bcm_decode_hspot_anqp_t hspot;
#endif	/* BCM_DECODE_NO_HOTSPOT_ANQP */
} bcm_decode_anqp_t;

/* decode ANQP */
int bcm_decode_anqp(bcm_decode_t *pkt, bcm_decode_anqp_t *anqp);

#define BCM_DECODE_ANQP_MAX_LIST_SIZE	16
typedef struct
{
	int isDecodeValid;
	uint16 queryLen;
	uint16 queryId[BCM_DECODE_ANQP_MAX_LIST_SIZE];
} bcm_decode_anqp_query_list_t;

/* decode ANQP query list */
int bcm_decode_anqp_query_list(bcm_decode_t *pkt, bcm_decode_anqp_query_list_t *queryList);

/* print decoded ANQP query list */
void bcm_decode_anqp_query_list_print(bcm_decode_anqp_query_list_t *queryList);

typedef struct
{
	int isDecodeValid;
	uint16 vendorLen;
	uint8 vendorData[BCM_DECODE_ANQP_MAX_LIST_SIZE];
} bcm_decode_anqp_vendor_list_t;

typedef struct
{
	int isDecodeValid;
	uint16 capLen;
	uint16 capId[BCM_DECODE_ANQP_MAX_LIST_SIZE];
	bcm_decode_hspot_anqp_capability_list_t hspotCapList;
} bcm_decode_anqp_capability_list_t;

typedef struct
{
	uint8 langLen;
	char lang[VENUE_LANGUAGE_CODE_SIZE + 1];	/* null terminated */
	uint8 nameLen;
	char name[VENUE_NAME_SIZE + 1];		/* null terminated */
} bcm_decode_anqp_venue_name_duple_t;

#define BCM_DECODE_ANQP_MAX_VENUE_NAME	4
typedef struct
{
	int isDecodeValid;
	uint8 group;
	uint8 type;
	int numVenueName;
	bcm_decode_anqp_venue_name_duple_t venueName[BCM_DECODE_ANQP_MAX_VENUE_NAME];
} bcm_decode_anqp_venue_name_t;

#define BCM_DECODE_ANQP_MAX_URL_LENGTH	128
typedef struct
{
	uint8 type;
	uint16 urlLen;
	uint8 url[BCM_DECODE_ANQP_MAX_URL_LENGTH + 1];		/* null terminated */
} bcm_decode_anqp_network_authentication_unit_t;

#define BCM_DECODE_ANQP_MAX_AUTHENTICATION_UNIT	8
typedef struct
{
	int isDecodeValid;
	int numAuthenticationType;
	bcm_decode_anqp_network_authentication_unit_t unit[BCM_DECODE_ANQP_MAX_AUTHENTICATION_UNIT];
} bcm_decode_anqp_network_authentication_type_t;

#define BCM_DECODE_ANQP_MAX_OI_LENGTH	8
typedef struct
{
	uint8 oiLen;
	uint8 oi[BCM_DECODE_ANQP_MAX_OI_LENGTH];
} bcm_decode_anqp_oi_duple_t;

#define BCM_DECODE_ANQP_MAX_OI	16
typedef struct
{
	int isDecodeValid;
	int numOi;
	bcm_decode_anqp_oi_duple_t oi[BCM_DECODE_ANQP_MAX_OI];
} bcm_decode_anqp_roaming_consortium_t;

typedef struct
{
	int isDecodeValid;
	uint8 ipv6;
	uint8 ipv4;
} bcm_decode_anqp_ip_type_t;

#define BCM_DECODE_ANQP_MAX_AUTH_PARAM		16
typedef struct
{
	uint8 id;
	uint8 len;
	uint8 value[BCM_DECODE_ANQP_MAX_AUTH_PARAM];
} bcm_decode_anqp_auth_t;

#define BCM_DECODE_ANQP_MAX_AUTH			4
typedef struct
{
	uint8 eapMethod;
	uint8 authCount;
	bcm_decode_anqp_auth_t auth[BCM_DECODE_ANQP_MAX_AUTH];
} bcm_decode_anqp_eap_method_t;

#define BCM_DECODE_ANQP_MAX_REALM_LENGTH	255
#define BCM_DECODE_ANQP_MAX_EAP_METHOD		4
typedef struct
{
	uint8 encoding;
	uint8 realmLen;
	uint8 realm[BCM_DECODE_ANQP_MAX_REALM_LENGTH + 1];	/* null terminated */
	uint8 eapCount;
	bcm_decode_anqp_eap_method_t eap[BCM_DECODE_ANQP_MAX_EAP_METHOD];
} bcm_decode_anqp_nai_realm_data_t;

#define BCM_DECODE_ANQP_MAX_REALM			16
typedef struct
{
	int isDecodeValid;
	uint16 realmCount;
	bcm_decode_anqp_nai_realm_data_t realm[BCM_DECODE_ANQP_MAX_REALM];
} bcm_decode_anqp_nai_realm_list_t;

#define BCM_DECODE_ANQP_MCC_LENGTH	3
#define BCM_DECODE_ANQP_MNC_LENGTH	3
typedef struct
{
	char mcc[BCM_DECODE_ANQP_MCC_LENGTH + 1];
	char mnc[BCM_DECODE_ANQP_MNC_LENGTH + 1];
} bcm_decode_anqp_plmn_t;

#define BCM_DECODE_ANQP_MAX_PLMN	16
typedef struct
{
	int isDecodeValid;
	uint8 plmnCount;
	bcm_decode_anqp_plmn_t plmn[BCM_DECODE_ANQP_MAX_PLMN];
} bcm_decode_anqp_3gpp_cellular_network_t;

#define BCM_DECODE_ANQP_MAX_DOMAIN_NAME_SIZE 128
typedef struct
{
	uint8 len;
	char name[BCM_DECODE_ANQP_MAX_DOMAIN_NAME_SIZE + 1];	/* null terminated */
} bcm_decode_anqp_domain_name_t;

#define BCM_DECODE_ANQP_MAX_DOMAIN 	16
typedef struct
{
	int isDecodeValid;
	int numDomain;
	bcm_decode_anqp_domain_name_t domain[BCM_DECODE_ANQP_MAX_DOMAIN];
} bcm_decode_anqp_domain_name_list_t;

/* decode WFA service discovery */
int bcm_decode_anqp_wfa_service_discovery(bcm_decode_t *pkt, uint16 *serviceUpdateIndicator);

#define BCM_DECODE_ANQP_QUERY_REQUEST_TLV_MIN_LENGTH	4

typedef struct
{
	uint8 serviceProtocolType;
	uint8 serviceTransactionId;
	uint16 dataLen;
	uint8 *data;
} bcm_decode_anqp_query_request_vendor_specific_tlv_t;

#define BCM_DECODE_ANQP_QUERY_RESPONSE_TLV_MIN_LENGTH	5

typedef struct
{
	uint8 serviceProtocolType;
	uint8 serviceTransactionId;
	uint8 statusCode;
	uint8 numService;
	uint16 dataLen;
	uint8 *data;
} bcm_decode_anqp_query_response_vendor_specific_tlv_t;

typedef struct
{
	uint8 serviceNameLen;
	uint8 *serviceName;
	uint8 serviceInfoReqLen;
	uint8 *serviceInfoReq;
} bcm_decode_anqp_wfds_request_t;

typedef struct
{
	uint32 advertisementId;
	uint16 configMethod;
	uint8 serviceNameLen;
	uint8 *serviceName;
	uint8 serviceStatus;
	uint16 serviceInfoLen;
	uint8 *serviceInfo;
} bcm_decode_anqp_wfds_response_t;

const char *ieName(uint16 id);
#endif /* _BCM_DECODE_ANQP_H_ */
