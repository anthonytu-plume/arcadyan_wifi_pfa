/*
 * WBD Vendor Message TLV definitions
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
 * $Id: wbd_tlv.h 875375 2026-06-29 13:08:05Z $
 */

#ifndef _WBD_TLV_H_
#define _WBD_TLV_H_

/* Length of the TLVs */
#define WBD_MIN_LEN_TLV_FBT_CONFIG_REQUEST		1
#define WBD_MIN_LEN_TLV_FBT_CONFIG_RESP			1
#define WBD_MAX_LEN_TLV_ASSOC_STA_METRICS		26
#define WBD_MIN_LEN_TLV_METRIC_POLICY			1
#define WBD_MAX_LEN_TLV_METRIC_POLICY_ITEM		22
#define WBD_MAX_LEN_TLV_WEAK_CLIENT_RESP		17
#define WBD_MAX_LEN_TLV_BSS_CAPABILITY_QUERY		7
#define WBD_MIN_LEN_TLV_BSS_CAPABILITY_REPORT		7
#define WBD_LEN_TLV_STEER_RESP_REPORT			13
#define WBD_LEN_TLV_STEER_REQUEST			1
#define WBD_LEN_TLV_BH_STA_METRIC_POLICY		15
#define WBD_MIN_LEN_TLV_NVRAM_SET			3
#define WBD_MIN_LEN_TLV_STRONG_STA_POLICY		1
#define WBD_MAX_LEN_TLV_STRONG_STA_POLICY_ITEM		22
#define WBD_MIN_LEN_TLV_EHT_CAPABILITY			13u
#define WBD_MAX_LEN_TLV_EHT_CAPABILITY			21u
#define WBD_MIN_LEN_TLV_AFC_REQUEST			4
#define WBD_MIN_LEN_TLV_AFC_RESPONSE			4
#define WBD_LEN_TLV_OPERATING_CHANSPEC			8u
#define WBD_MIN_LEN_TLV_VNDR_GEN_REQ			2u
#define WBD_MIN_LEN_TLV_DEVICE_CAPABILITIES		1u

/* Modify wbd_tlv_list_type_name when modifying this.
 * Values 1 to 127 are reserved for Broadcom Vendor TLVs.
 * Clients must use values more than 127 to define their Vendor TLVs.
 */
typedef enum wbd_tlv_types {
	WBD_TLV_FBT_CONFIG_REQ_TYPE			= 1,
	WBD_TLV_FBT_CONFIG_RESP_TYPE			= 2,
	WBD_TLV_VNDR_ASSOC_STA_METRICS_TYPE		= 3,
	WBD_TLV_VNDR_METRIC_POLICY_TYPE			= 4,
	WBD_TLV_WEAK_CLIENT_RESP_TYPE			= 5,
	WBD_TLV_REMOVE_CLIENT_REQ_TYPE			= 6,
	WBD_TLV_BSS_CAPABILITY_QUERY_TYPE		= 7,
	WBD_TLV_BSS_CAPABILITY_REPORT_TYPE		= 8,
	/* Kept the below next 2 enums to maintain the backward compatibility with smartmesh v1 */
	WBD_TLV_TYPE_UNUSED_9				= 9,
	WBD_TLV_TYPE_UNUSED_10				= 10,
	WBD_TLV_STEER_RESP_REPORT_TYPE			= 11,
	WBD_TLV_STEER_REQUEST_TYPE			= 12,
	WBD_TLV_ZWDFS_TYPE				= 13,
	WBD_TLV_BH_STA_METRIC_POLICY_TYPE		= 14,
	WBD_TLV_NVRAM_SET_TYPE				= 15,
	WBD_TLV_CHAN_SET_TYPE				= 16,
	WBD_TLV_GUEST_SSID_TYPE				= 17,
	WBD_TLV_CHAN_INFO_TYPE				= 18,
	WBD_TLV_DFS_CHAN_INFO_TYPE			= 19,
	WBD_TLV_VNDR_STRONG_STA_POLICY_TYPE		= 20,
	WBD_TLV_EHT_CAPABILITY_TYPE			= 21,
	WBD_TLV_AFC_REQUEST_TYPE			= 22,
	WBD_TLV_AFC_RESPONSE_TYPE			= 23,
	WBD_TLV_OPERATING_CHANSPEC_TYPE			= 24,
	WBD_TLV_VNDR_GEN_REQ_TYPE			= 25,
	/* Type 26 is RESERVED for the HLD authentication MIC Broadcom inner vendor TLV.
	 * It is defined and used by the ieee1905 layer as I5_HLD_AUTH_MIC_TLV_TYPE
	 * (see components/apps/ieee1905/ieee1905_tlv.h). wbd2 never encodes/decodes it,
	 * but it shares this same Broadcom inner-TLV namespace, so DO NOT reuse 26 here.
	 */
	WBD_TLV_HLD_AUTH_MIC_TYPE_RESERVED		= 26,
	WBD_TLV_DEVICE_CAPABILITIES_TYPE		= 27,
	WBD_TLV_MAX_BRCM_TYPE				= 127
} wbd_tlv_types_t;

typedef enum wbd_tlv_vndr_gen_req_types {
	WBD_TLV_VNDR_GEN_REQ_INVALID_TYPE		= 0,
	WBD_TLV_VNDR_GEN_REQ_ALL_AP_CONFIGURED		= 1,
} wbd_tlv_vndr_gen_req_types_t;

/* Associated STA Link Metrics Capability Flags */
#define WBD_TLV_ASSOC_STA_CAPS_BAND_5G			0x80
#define WBD_TLV_ASSOC_STA_CAPS_BAND_6G			0x40

/* Get TLV Type String from TLV Type Enum Value */
extern char const* wbd_tlv_get_type_str(int tlv_type);

#ifdef WLHOSTFBT
/* Encode Vendor Specific TLV for Message : FBT_CONFIG_REQ to send */
extern void wbd_tlv_encode_fbt_config_request(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : FBT_CONFIG_REQ on receive */
extern int wbd_tlv_decode_fbt_config_request(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len,
	i5_dm_device_type *src_device);

/* Encode Vendor Specific TLV for Message : FBT_CONFIG_RESP to send */
extern void wbd_tlv_encode_fbt_config_response(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len,
	bool split_vndr_msg);

/* Decode Vendor Specific TLV for Message : FBT_CONFIG_RESP on receive */
extern int wbd_tlv_decode_fbt_config_response(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len);

#endif /* WLHOSTFBT */

/* Encode Vendor Specific TLV : Associated STA Link Metrics Vendor Data to send */
extern void wbd_tlv_encode_vndr_assoc_sta_metrics(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV : Associated STA Link Metrics Vendor Data on receive */
extern int wbd_tlv_decode_vndr_assoc_sta_metrics(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len);

/* Encode Vendor Specific TLV : Metric Reporting Policy Vendor Data to send */
extern void wbd_tlv_encode_vndr_metric_policy(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV : Metric Reporting Policy Vendor Data on receive */
extern int wbd_tlv_decode_vndr_metric_policy(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len, unsigned int *bytes_read);

/* Encode Vendor Specific TLV for Message : weak/strong client response */
extern int wbd_tlv_encode_weak_strong_client_response(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : weak/strong client response on recieve */
extern int wbd_tlv_decode_weak_strong_client_response(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : BSS capability query */
extern int wbd_tlv_encode_bss_capability_query(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : BSS capability query on recieve */
extern int wbd_tlv_decode_bss_capability_query(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : BSS capability Report */
extern int wbd_tlv_encode_bss_capability_report(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : BSS capability report on recieve */
extern int wbd_tlv_decode_bss_capability_report(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : REMOVE_CLIENT_REQ to send */
extern int wbd_tlv_encode_remove_client_request(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Encode Vendor Specific TLV for Message : Steer resp report */
int wbd_tlv_encode_steer_resp_report(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Steer resp report on recieve */
int wbd_tlv_decode_steer_resp_report(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : Vendor Steer Request */
int wbd_tlv_encode_vendor_steer_request(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Vendor Steer Request on recieve */
int wbd_tlv_decode_vendor_steer_request(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : Zero wait DFS */
int wbd_tlv_encode_zwdfs_msg(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Zero wait DFS */
int wbd_tlv_decode_zwdfs_msg(void* data, unsigned char* tlv_data, unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : Backhaul STA Vendor Metric Reporting Policy Config */
int wbd_tlv_encode_backhaul_sta_metric_report_policy(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Backhaul STA Vendor Metric Reporting Policy Config */
int wbd_tlv_decode_backhaul_sta_metric_report_policy(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : NVRAM Set Vendor TLV */
int wbd_tlv_encode_nvram_set(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_sz, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : NVRAM Set Vendor TLV */
int wbd_tlv_decode_nvram_set(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len);

/* Generic routine to create vendor message with specific TLV */
int wbd_tlv_encode_msg(void* data, unsigned int data_len, unsigned char tlv_type,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Encode Vendor Specific DFS CHAN INFO TLV Message, list of common channels for all agents
 * to prepare same dfs channel forced list in single channel topology.
 */
int wbd_tlv_encode_dfs_chan_info(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific DFS chan info TLV from controller. */
int wbd_tlv_decode_dfs_chan_info(void* data, unsigned char* tlv_data, unsigned short tlv_data_len);

/* Encode Vendor Specific TLV : Strong Sta Reporting Policy Vendor Data to send */
extern void wbd_tlv_encode_vndr_strong_sta_policy(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV : Strong Sta Reporting Policy Vendor Data on receive */
extern int wbd_tlv_decode_vndr_strong_sta_policy(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len, unsigned int *bytes_read);

/* Encode Vendor Specific TLV : EHT Capability Data to send */
int wbd_tlv_encode_eht_capability(ieee1905_eht_caps_type *eht_caps, unsigned char *radio_mac,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV : EHT Capability Data on receive */
int wbd_tlv_decode_eht_capability(unsigned char* tlv_data, unsigned int tlv_data_len,
	ieee1905_eht_caps_type *out_eht_caps, unsigned char *out_radio_mac);

/* Encode Vendor Specific TLV for Message : AFC Request */
extern int wbd_tlv_encode_afc_request(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : AFC Request on recieve */
extern int wbd_tlv_decode_afc_request(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : AFC Response */
extern int wbd_tlv_encode_afc_response(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : AFC Response on recieve */
extern int wbd_tlv_decode_afc_response(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len);

/* Encode Vendor Specific TLV : Operating Chanspec Data to send */
extern int wbd_tlv_encode_operating_chanspec(
	unsigned short oper_chspec, unsigned char *radio_mac,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV : Operating Chanspec Data on receive */
extern int wbd_tlv_decode_operating_chanspec(
	unsigned char* tlv_data, unsigned int tlv_data_len,
	unsigned short *out_oper_chspec, unsigned char *out_radio_mac);

/* Encode Vendor Specific TLV for Message : Generic Request Vendor TLV */
extern int wbd_tlv_encode_vndr_gen_req(wbd_tlv_vndr_gen_req_types_t in_gen_req_type,
	unsigned char* tlv_data, unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Generic Request Vendor TLV */
extern int wbd_tlv_decode_vndr_gen_req(wbd_tlv_vndr_gen_req_types_t *out_gen_req_type,
	unsigned char* tlv_data, unsigned int tlv_data_len);

/* Encode Vendor Specific TLV for Message : Device Capabilities TLV */
extern int wbd_tlv_encode_vndr_device_capabilities(unsigned char* tlv_data,
	unsigned int* tlv_data_len);

/* Decode Vendor Specific TLV for Message : Device Capabilities TLV */
extern int wbd_tlv_decode_vndr_device_capabilities(unsigned char *neighbor_al_mac,
	unsigned char* tlv_data, unsigned int tlv_data_len);

#endif /* _WBD_TLV_H_ */
