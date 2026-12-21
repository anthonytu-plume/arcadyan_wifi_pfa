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
 * assoc_frame_parser.h
 *
 * Parser for 802.11 Association Request frames to extract capability IEs
 * for wbd_dataelms (WBD Data Elements)
 */

#ifndef _WBD_ASSOC_FRAME_PARSER_H_
#define _WBD_ASSOC_FRAME_PARSER_H_

#include <stdint.h>

/* IEEE 802.11 Information Element IDs */
#define IE_ID_HT_CAPABILITIES       45
#define IE_ID_EXT_CAPABILITIES      127
#define IE_ID_VHT_CAPABILITIES      191
#define IE_ID_EXTENSION             255

/* IEEE 802.11 Extension Element IDs */
#define EXT_IE_ID_HE_CAPABILITIES   35


/* Extended Capabilities IE Length (IEEE 802.11-2020) */
#define EXT_CAPABILITIES_IE_LEN     11

/* HT Capabilities IE Length (IEEE 802.11-2020) */
#define HT_CAPABILITIES_IE_LEN      26

/* VHT Capabilities IE Length (IEEE 802.11-2020) */
#define VHT_CAPABILITIES_IE_LEN     12

/* HE Capabilities IE minimum length (IEEE 802.11ax-2021) */
#define HE_CAPABILITIES_IE_MIN_LEN  21

/* Association Request fixed fields length */
#define ASSOC_REQ_FIXED_FIELDS_LEN  4

/* Return codes */
#define ASSOC_PARSER_OK             0
#define ASSOC_PARSER_ERROR          -1
#define ASSOC_PARSER_NOT_FOUND      -2

/*
 * HT Capabilities Information structure
 */
typedef struct {
	uint16_t ht_capabilities_info;
	uint8_t ampdu_params;
	uint8_t supported_mcs_set[16];
	uint16_t ht_extended_capabilities;
	uint32_t tx_beamforming_capabilities;
	uint8_t asel_capabilities;
} __attribute__ ((packed)) ht_capabilities_ie_t;

/*
 * VHT Capabilities Information structure
 */
typedef struct {
	uint32_t vht_capabilities_info;
	uint64_t vht_supported_mcs_set;
} __attribute__ ((packed)) vht_capabilities_ie_t;

/*
 * HE Capabilities Information structure
 */
typedef struct {
	uint8_t mac_capabilities_info[6];
	uint8_t phy_capabilities_info[11];
	uint8_t supported_mcs_nss[4];
} __attribute__ ((packed)) he_capabilities_ie_t;

/*
 * WiFi 6 Capabilities (parsed from HE Capabilities IE)
 */
typedef struct {
	uint8_t he160;
	uint8_t he8080;
	uint16_t mcsnss;
	uint8_t su_beamformer;
	uint8_t su_beamformee;
	uint8_t mu_beamformer;
	uint8_t ul_mu_mimo;
	uint8_t ul_ofdma;
	uint8_t dl_ofdma;
	uint8_t twt_requestor;
	uint8_t twt_responder;
} wifi6_capabilities_t;

/*
 * Find IE in association frame
 */
const uint8_t* find_ie_in_assoc_frame(
	const uint8_t *frame,
	uint16_t frame_len,
	uint8_t ie_id,
	uint8_t ie_ext_id,
	uint16_t *ie_len_out
);

/*
 * Parse HT Capabilities IE
 */
int parse_ht_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	ht_capabilities_ie_t *ht_caps_out
);

/*
 * Parse VHT Capabilities IE
 */
int parse_vht_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	vht_capabilities_ie_t *vht_caps_out
);

/*
 * Parse HE Capabilities IE
 */
int parse_he_capabilities_ie(
	const uint8_t *ie_data,
	uint16_t ie_len,
	he_capabilities_ie_t *he_caps_out
);

/*
 * Extract WiFi 6 capabilities
 */
int extract_wifi6_capabilities(
	const he_capabilities_ie_t *he_caps,
	wifi6_capabilities_t *wifi6_caps_out
);

/*
 * Get max NSS from MCS sets
 */
uint8_t get_ht_max_nss(const uint8_t *mcs_set);
uint8_t get_vht_max_nss(uint16_t mcs_map);
uint8_t get_he_max_nss(const uint8_t *mcs_nss);

#endif /* _WBD_ASSOC_FRAME_PARSER_H_ */
