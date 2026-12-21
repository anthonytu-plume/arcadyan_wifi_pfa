/***********************************************************************
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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

/*
 * assoc_frame_parser.c
 *
 * Parser implementation for 802.11 Association Request frames
 * Extracts HT/VHT/HE capability Information Elements
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>

#include "assoc_frame_parser.h"
#include "genutil_bcmstdlib_s.h"

/* Endian conversion helpers */
#ifndef le16toh
#define le16toh(x) (x)
#endif
#ifndef le32toh
#define le32toh(x) (x)
#endif
#ifndef le64toh
#define le64toh(x) (x)
#endif

/*
 * Find a specific Information Element in the association frame
 */
const uint8_t* find_ie_in_assoc_frame(
	const uint8_t *frame,
	uint16_t frame_len,
	uint8_t ie_id,
	uint8_t ie_ext_id,
	uint16_t *ie_len_out)
{
	const uint8_t *pos = frame + ASSOC_REQ_FIXED_FIELDS_LEN;
	const uint8_t *end = frame + frame_len;

	if (!frame || !ie_len_out || frame_len < ASSOC_REQ_FIXED_FIELDS_LEN) {
		return NULL;
	}

	/* Scan through IEs */
	while ((pos + 2) <= end) {
		uint8_t element_id = pos[0];
		uint8_t length = pos[1];

		/* Check for malformed IE or potential overflow
		 * Verify that length doesn't cause overflow when added to pointer
		 */
		if (length > (size_t)(end - pos - 2)) {
			break;
		}

		/* Double-check bounds (defense in depth) */
		if ((pos + 2 + length) > end) {
			break;
		}

		/* Check if this is the IE we're looking for */
		if (element_id == ie_id) {
			/* For extension elements, check extension ID */
			if (element_id == IE_ID_EXTENSION) {
				if (length > 0 && pos[2] == ie_ext_id) {
					*ie_len_out = length - 1; /* Exclude ext ID */
					return pos + 3; /* Skip IE header + ext ID */
				}
			} else {
				*ie_len_out = length;
				return pos + 2; /* Skip IE header */
			}
		}

		/* Move to next IE */
		pos += (2 + length);
	}

	return NULL;
}

/*
 * Parse HT Capabilities IE
 */
int parse_ht_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	ht_capabilities_ie_t *ht_caps_out)
{
	if (!ie_data || !ht_caps_out || ie_len != HT_CAPABILITIES_IE_LEN) {
		return ASSOC_PARSER_ERROR;
	}

	 (void)memcpy_s(ht_caps_out, sizeof(ht_capabilities_ie_t),
	             ie_data, sizeof(ht_capabilities_ie_t));

	/* Convert from little-endian if needed */
	ht_caps_out->ht_capabilities_info = le16toh(ht_caps_out->ht_capabilities_info);
	ht_caps_out->ht_extended_capabilities = le16toh(ht_caps_out->ht_extended_capabilities);
	ht_caps_out->tx_beamforming_capabilities =
	                    le32toh(ht_caps_out->tx_beamforming_capabilities);

	return ASSOC_PARSER_OK;
}

/*
 * Parse VHT Capabilities IE
 */
int parse_vht_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	vht_capabilities_ie_t *vht_caps_out)
{
	if (!ie_data || !vht_caps_out || ie_len != VHT_CAPABILITIES_IE_LEN) {
		return ASSOC_PARSER_ERROR;
	}

	(void)memcpy_s(vht_caps_out, sizeof(vht_capabilities_ie_t),
	              ie_data, sizeof(vht_capabilities_ie_t));

	/* Convert from little-endian if needed */
	vht_caps_out->vht_capabilities_info = le32toh(vht_caps_out->vht_capabilities_info);
	vht_caps_out->vht_supported_mcs_set = le64toh(vht_caps_out->vht_supported_mcs_set);

	return ASSOC_PARSER_OK;
}

/*
 * Parse HE Capabilities IE
 */
int parse_he_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	he_capabilities_ie_t *he_caps_out)
{
	if (!ie_data || !he_caps_out || ie_len < HE_CAPABILITIES_IE_MIN_LEN) {
		return ASSOC_PARSER_ERROR;
	}

	/* Copy fixed portions */
	(void)memcpy_s(he_caps_out->mac_capabilities_info,
	        sizeof(he_caps_out->mac_capabilities_info), ie_data, 6);
	(void)memcpy_s(he_caps_out->phy_capabilities_info,
	        sizeof(he_caps_out->phy_capabilities_info), ie_data + 6, 11);

	/* Copy at least the basic MCS/NSS set (4 bytes minimum) */
	if (ie_len >= HE_CAPABILITIES_IE_MIN_LEN) {
		(void)memcpy_s(he_caps_out->supported_mcs_nss,
		        sizeof(he_caps_out->supported_mcs_nss),
		       ie_data + 17, (ie_len - 17) < 4 ? (ie_len - 17) : 4);
	}

	return ASSOC_PARSER_OK;
}

/*
 * Get maximum NSS from HT MCS set
 */
uint8_t get_ht_max_nss(const uint8_t *mcs_set)
{
	uint8_t nss = 1;

	if (!mcs_set) {
		return 1;
	}

	/* MCS 0-7: NSS=1, MCS 8-15: NSS=2, MCS 16-23: NSS=3, MCS 24-31: NSS=4 */
	if (mcs_set[3] != 0) nss = 4;
	else if (mcs_set[2] != 0) nss = 3;
	else if (mcs_set[1] != 0) nss = 2;
	else if (mcs_set[0] != 0) nss = 1;

	return nss;
}

/*
 * Get maximum NSS from VHT MCS map
 */
uint8_t get_vht_max_nss(uint16_t mcs_map)
{
	uint8_t nss = 1;
	int i;

	/* MCS map: 2 bits per stream, 8 streams max */
	for (i = 7; i >= 0; i--) {
		uint8_t mcs = (mcs_map >> (i * 2)) & 0x3;
		if (mcs != 3) {  /* Not "not supported" */
			nss = i + 1;
			break;
		}
	}

	return nss;
}

/*
 * Get maximum NSS from HE MCS map
 */
uint8_t get_he_max_nss(const uint8_t *mcs_nss)
{
	uint8_t nss = 1;
	uint16_t rx_mcs_map;
	int i;

	if (!mcs_nss) {
		return 1;
	}

	/* Rx HE-MCS Map is first 2 bytes */
	rx_mcs_map = mcs_nss[0] | (mcs_nss[1] << 8);

	/* Similar to VHT: 2 bits per stream, 8 streams max */
	for (i = 7; i >= 0; i--) {
		uint8_t mcs = (rx_mcs_map >> (i * 2)) & 0x3;
		if (mcs != 3) {
			nss = i + 1;
			break;
		}
	}

	return nss;
}

/*
 * Extract WiFi 6 capabilities from HE Capabilities IE
 */
int extract_wifi6_capabilities(
	const he_capabilities_ie_t *he_caps,
	wifi6_capabilities_t *wifi6_caps_out)
{
	const uint8_t *mac_caps;
	const uint8_t *phy_caps;
	uint16_t rx_mcs_map;

	if (!he_caps || !wifi6_caps_out) {
		return ASSOC_PARSER_ERROR;
	}

	bzero(wifi6_caps_out, sizeof(wifi6_capabilities_t));

	mac_caps = he_caps->mac_capabilities_info;
	phy_caps = he_caps->phy_capabilities_info;

	/* Extract channel width support from PHY caps bits 1-7 */
	uint8_t ch_width_set = (phy_caps[0] >> 1) & 0x7F;
	wifi6_caps_out->he160 = (ch_width_set & 0x0C) ? 1 : 0;
	wifi6_caps_out->he8080 = (ch_width_set & 0x18) ? 1 : 0;

	/* MCS/NSS from HE-MCS and NSS Set */
	rx_mcs_map = he_caps->supported_mcs_nss[0] | (he_caps->supported_mcs_nss[1] << 8);
	wifi6_caps_out->mcsnss = rx_mcs_map;

	/* Beamforming capabilities from PHY caps */
	wifi6_caps_out->su_beamformer = (phy_caps[4] & 0x20) ? 1 : 0;
	wifi6_caps_out->su_beamformee = (phy_caps[4] & 0x40) ? 1 : 0;
	wifi6_caps_out->mu_beamformer = (phy_caps[4] & 0x80) ? 1 : 0;

	/* Multi-user capabilities */
	wifi6_caps_out->ul_mu_mimo = (phy_caps[3] & 0x08) ? 1 : 0;
	wifi6_caps_out->ul_mu_mimo |= (phy_caps[3] & 0x10) ? 1 : 0;
	wifi6_caps_out->dl_ofdma = (phy_caps[7] & 0x02) ? 1 : 0;
	wifi6_caps_out->ul_ofdma = (mac_caps[3] & 0x02) ? 1 : 0;

	/* TWT capabilities from MAC caps */
	wifi6_caps_out->twt_responder = (mac_caps[0] & 0x02) ? 1 : 0;
	wifi6_caps_out->twt_requestor = (mac_caps[0] & 0x04) ? 1 : 0;

	return ASSOC_PARSER_OK;
}
