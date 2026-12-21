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
 * $Id: wbd_tlv.c 878347 2026-09-01 14:14:44Z $
 */

#include <ctype.h>
#include <fcntl.h>
#include <limits.h>

#include "ieee1905_tlv.h"

#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_ds.h"
#include "wbd_tlv.h"

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

typedef struct wbd_tlv_types_name {
	wbd_tlv_types_t tlv_type;
	char tlv_name[45];
} wbd_tlv_types_name_t;

static wbd_tlv_types_name_t wbd_tlv_list_type_name[] = {
	{WBD_TLV_FBT_CONFIG_REQ_TYPE, "Brcm FBT Config Request TLV"},
	{WBD_TLV_FBT_CONFIG_RESP_TYPE, "Brcm FBT Config Response TLV"},
	{WBD_TLV_VNDR_ASSOC_STA_METRICS_TYPE, "Brcm Assoc STA Metrics Vndr TLV"},
	{WBD_TLV_VNDR_METRIC_POLICY_TYPE, "Brcm Metric Reporting Policy Vndr TLV"},
	{WBD_TLV_WEAK_CLIENT_RESP_TYPE, "Brcm Weak Client Response TLV"},
	{WBD_TLV_REMOVE_CLIENT_REQ_TYPE, "Brcm Remove Client Request TLV"},
	{WBD_TLV_BSS_CAPABILITY_QUERY_TYPE, "Brcm BSS Capability Query TLV"},
	{WBD_TLV_BSS_CAPABILITY_REPORT_TYPE, "Brcm BSS Capability Report TLV"},
	{WBD_TLV_TYPE_UNUSED_9, "Unused TLV"},
	{WBD_TLV_TYPE_UNUSED_10, "Unused TLV"},
	{WBD_TLV_STEER_RESP_REPORT_TYPE, "Brcm Steer Response Report TLV"},
	{WBD_TLV_STEER_REQUEST_TYPE, "Brcm Steer Request TLV"},
	{WBD_TLV_ZWDFS_TYPE, "Brcm Zero wait DFS TLV"},
	{WBD_TLV_BH_STA_METRIC_POLICY_TYPE, "Brcm Backhaul STA Metric Policy TLV"},
	{WBD_TLV_NVRAM_SET_TYPE, "Brcm NVRAM Set TLV"},
	{WBD_TLV_CHAN_SET_TYPE, "Brcm CHAN SET TLV"},
	{WBD_TLV_CHAN_INFO_TYPE, "Brcm CHAN INFO TLV"},
	{WBD_TLV_DFS_CHAN_INFO_TYPE, "Brcm DFS CHAN INFO TLV"},
	{WBD_TLV_VNDR_STRONG_STA_POLICY_TYPE, "Brcm Strong STA Reporting Policy Vndr TLV"},
	{WBD_TLV_EHT_CAPABILITY_TYPE, "Brcm EHT Capability TLV"},
	{WBD_TLV_AFC_REQUEST_TYPE, "Brcm AFC Request TLV"},
	{WBD_TLV_AFC_RESPONSE_TYPE, "Brcm AFC Response TLV"},
	{WBD_TLV_OPERATING_CHANSPEC_TYPE, "Brcm Operating Chanspec TLV"},
	{WBD_TLV_VNDR_GEN_REQ_TYPE, "Brcm Vendor Generic Request TLV"},
	{WBD_TLV_DEVICE_CAPABILITIES_TYPE, "Brcm Device Capabilities TLV"},
};

/* Device Capabilities Flags */
#define WBD_TLV_DEVICE_CAPS_HAS_MASTER_KEY	0x80	/* Has Master Key */

/* Get TLV Type String from TLV Type Enum Value */
char const*
wbd_tlv_get_type_str(int tlv_type)
{
	int i = 0;

	for (i = 0; i < ARRAY_SIZE(wbd_tlv_list_type_name); i++) {

		if (tlv_type == wbd_tlv_list_type_name[i].tlv_type) {

			return (wbd_tlv_list_type_name[i].tlv_name);
		}
	}

	return "Unknown Tlv";
}

#ifdef WLHOSTFBT
/* Encode Vendor Specific TLV for Message : FBT_CONFIG_REQ to send */
void
wbd_tlv_encode_fbt_config_request(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_fbt_config_t *cmd = (wbd_cmd_fbt_config_t *)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	dll_t *fbt_item_p = NULL;
	wbd_fbt_bss_entry_t *fbt_data = NULL;
	i5_dm_device_type *controller_device = NULL;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	WBD_SAFE_GET_I5_CTLR_DEVICE(controller_device, &ret);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 1 byte for the num of FBT enabled BSSs included in this TLV */
	*pbuf = (unsigned char)cmd->entry_list.count;
	pbuf++;

	/* Travese FBT Config Request List items */
	foreach_glist_item(fbt_item_p, cmd->entry_list) {

		fbt_data = (wbd_fbt_bss_entry_t *)fbt_item_p;

		/* 6 bytes for BSSID of the BSS */
		eacopy(fbt_data->bssid, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 6 bytes for MAC Address of Bridge Address */
		eacopy(fbt_data->bss_br_mac, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 1 byte for the size of R0KH_ID length = n */
		*pbuf = (unsigned char)fbt_data->len_r0kh_id;
		pbuf++;

		/* n bytes for the R0KH_ID */
		memcpy(pbuf, fbt_data->r0kh_id, fbt_data->len_r0kh_id);
		pbuf += fbt_data->len_r0kh_id;

		/* 1 byte for the size of R0KH_KEY length = k */
		*pbuf = (unsigned char)fbt_data->len_r0kh_key;
		pbuf++;

		/* k bytes for the R0KH_KEY */
		memcpy(pbuf, fbt_data->r0kh_key, fbt_data->len_r0kh_key);
		pbuf += fbt_data->len_r0kh_key;

		if (I5_IS_SPLIT_VNDR_MSG(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
			/* 2 bytes for mdid */
			memcpy(pbuf, (unsigned char *) &(fbt_data->fbt_info.mdid), 2);
			pbuf += 2;
		}
	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_FBT_CONFIG_REQ_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return;
}

/* Decode Vendor Specific TLV for Message : FBT_CONFIG_REQ on receive */
int
wbd_tlv_decode_fbt_config_request(void* data, unsigned char* tlv_data, unsigned int tlv_data_len,
	i5_dm_device_type *src_device)
{
	int ret = WBDE_TLV_ERROR, iter = 0, num_entries = 0;
	wbd_cmd_fbt_config_t *cmd = (wbd_cmd_fbt_config_t *)data;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_FBT_CONFIG_REQUEST) {
		WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Request Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_FBT_CONFIG_REQUEST);
		goto end;
	}

	/* 1 byte for the num of FBT enabled BSSs included in this TLV */
	num_entries = (unsigned char)pValue[pos];
	pos++;

	if (num_entries <= 0) {
		ret = WBDE_OK;
		goto end;
	}

	for (iter = 0; iter < num_entries; iter++) {

		wbd_fbt_bss_entry_t new_fbt_bss;
		bzero(&new_fbt_bss, sizeof(new_fbt_bss));
		bzero(&(new_fbt_bss.fbt_info), sizeof(new_fbt_bss.fbt_info));

		if (tlv_data_len < (pos + 6 + 6 + 1)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Request Len[%d]\n",
				tlv_data_len, (pos + 6 + 6 + 1));
			goto end;
		}

		/* 6 bytes for BSSID of the BSS */
		eacopy(&pValue[pos], new_fbt_bss.bssid);
		pos += MAC_ADDR_LEN;

		/* 6 bytes for MAC Address of Bridge Address */
		eacopy(&pValue[pos], new_fbt_bss.bss_br_mac);
		pos += MAC_ADDR_LEN;

		/* 1 byte for the size of R0KH_ID length = n */
		new_fbt_bss.len_r0kh_id = (unsigned char)pValue[pos];
		pos++;

		if (tlv_data_len < (pos + new_fbt_bss.len_r0kh_id + 1)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Request Len[%d]\n",
				tlv_data_len, (pos + new_fbt_bss.len_r0kh_id + 1));
			goto end;
		}

		/* Secure R0KH_ID copy with bounds checking. Cap dest size at sizeof - 1 so
		 * len == sizeof(buf) is rejected here, leaving room for the NUL below.
		 */
		if (memcpy_s(new_fbt_bss.r0kh_id, sizeof(new_fbt_bss.r0kh_id) - 1,
			     &pValue[pos], new_fbt_bss.len_r0kh_id) != 0) {
			WBD_ERROR("R0KH_ID copy failed: length %d exceeds buffer size %zu\n",
				new_fbt_bss.len_r0kh_id, sizeof(new_fbt_bss.r0kh_id));
			ret = WBDE_TLV_ERROR;
			goto end;
		}
		new_fbt_bss.r0kh_id[new_fbt_bss.len_r0kh_id] = '\0';
		pos += new_fbt_bss.len_r0kh_id;

		/* 1 byte for the size of R0KH_KEY length = k. Read is in bounds (covered by
		 * the R0KH_ID check's "+ 1" above); k is validated below before use.
		 */
		new_fbt_bss.len_r0kh_key = (unsigned char)pValue[pos];
		pos++;

		if (tlv_data_len < (pos + new_fbt_bss.len_r0kh_key)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Request Len[%d]\n",
				tlv_data_len, (pos + new_fbt_bss.len_r0kh_key));
			goto end;
		}

		/* Secure R0KH_KEY copy with bounds checking. Cap dest size at sizeof - 1 so
		 * len == sizeof(buf) is rejected here, leaving room for the NUL below.
		 */
		if (memcpy_s(new_fbt_bss.r0kh_key, sizeof(new_fbt_bss.r0kh_key) - 1,
			     &pValue[pos], new_fbt_bss.len_r0kh_key) != 0) {
			WBD_ERROR("R0KH_KEY copy failed: length %d exceeds buffer size %zu\n",
				new_fbt_bss.len_r0kh_key, sizeof(new_fbt_bss.r0kh_key));
			ret = WBDE_TLV_ERROR;
			goto end;
		}
		new_fbt_bss.r0kh_key[new_fbt_bss.len_r0kh_key] = '\0';
		pos += new_fbt_bss.len_r0kh_key;

		if (I5_IS_SPLIT_VNDR_MSG(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
			if (tlv_data_len < (pos + 2)) {
				WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Request "
					"Len[%d]\n", tlv_data_len, (pos + 2));
				goto end;
			}
			/* 2 bytes for mdid */
			memcpy((unsigned char *) &(new_fbt_bss.fbt_info.mdid), &pValue[pos], 2);
			pos += 2;
		}

		/* Add a FBT BSS item in a Slave's FBT Request List */
		wbd_add_item_in_fbt_cmdlist(&new_fbt_bss, cmd, NULL, FALSE);
	}
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : FBT_CONFIG_RESP to send */
void
wbd_tlv_encode_fbt_config_response(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len,
	bool split_vndr_msg)
{
	int ret = WBDE_OK;
	wbd_cmd_fbt_config_t *cmd = (wbd_cmd_fbt_config_t *)data;
	unsigned char *pbuf, *pmem;
	unsigned char count = 0;
	i5_tlv_t *ptlv;
	dll_t *fbt_item_p = NULL;
	wbd_fbt_bss_entry_t *fbt_data = NULL;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 1 byte for the num of FBT enabled BSSs included in this TLV */
	*pbuf = (unsigned char)cmd->entry_list.count;
	/* For older devices which dont support split vendor message limit the no. of
	 * config response entries to 35
	*/
	if (!split_vndr_msg && *pbuf > WBD_MAX_FBT_BSS_IN_FRAME) {
		*pbuf = WBD_MAX_FBT_BSS_IN_FRAME;
	}
	count = *pbuf;
	pbuf++;

	/* Travese FBT Config Response List items */
	foreach_glist_item_ex(fbt_item_p, cmd->entry_list, count > 0) {

		count--;
		fbt_data = (wbd_fbt_bss_entry_t *)fbt_item_p;

		/* 2 bytes for MDID */
		pbuf += i5_cpy_host16_to_netbuf(pbuf, fbt_data->fbt_info.mdid);

		/* 1 byte for FT Capability and Policy field */
		*pbuf = (unsigned char)fbt_data->fbt_info.ft_cap_policy;
		pbuf++;

		/* 4 bytes for Reassoc Deadline Interval in Time units (TUs) for FBT enabled BSS */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, fbt_data->fbt_info.tie_reassoc_interval);

		/* 6 bytes for BSSID of the BSS */
		eacopy(fbt_data->bssid, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 6 bytes for Bridge MAC of the BSS */
		eacopy(fbt_data->bss_br_mac, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 1 byte for the size of R0KH_ID length = n */
		*pbuf = (unsigned char)fbt_data->len_r0kh_id;
		pbuf++;

		/* n bytes for the R0KH_ID */
		memcpy(pbuf, fbt_data->r0kh_id, fbt_data->len_r0kh_id);
		pbuf += fbt_data->len_r0kh_id;

		/* 1 byte for the size of R0KH_KEY length = k */
		*pbuf = (unsigned char)fbt_data->len_r0kh_key;
		pbuf++;

		/* k bytes for the R0KH_KEY */
		memcpy(pbuf, fbt_data->r0kh_key, fbt_data->len_r0kh_key);
		pbuf += fbt_data->len_r0kh_key;

	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_FBT_CONFIG_RESP_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return;
}

/* Decode Vendor Specific TLV for Message : FBT_CONFIG_RESP on receive */
int
wbd_tlv_decode_fbt_config_response(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_TLV_ERROR, iter = 0, num_entries = 0;
	wbd_cmd_fbt_config_t *cmd = (wbd_cmd_fbt_config_t *)data;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_FBT_CONFIG_RESP) {
		WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Response Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_FBT_CONFIG_RESP);
		goto end;
	}

	/* 1 byte for the num of FBT enabled BSSs included in this TLV */
	num_entries = (unsigned char)pValue[pos];
	pos++;

	if (num_entries <= 0) {
		ret = WBDE_OK;
		goto end;
	}

	for (iter = 0; iter < num_entries; iter++) {

		wbd_fbt_bss_entry_t new_fbt_bss;
		bzero(&new_fbt_bss, sizeof(new_fbt_bss));
		bzero(&(new_fbt_bss.fbt_info), sizeof(new_fbt_bss.fbt_info));

		if (tlv_data_len < (pos + 2 + 1 + 4 + 6 + 6 + 1)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Response Len[%d]\n",
				tlv_data_len, (pos + 2 + 1 + 4 + 6 + 6 + 1));
			goto end;
		}

		/* 2 bytes for MDID */
		pos += i5_cpy_netbuf_to_host16(&(new_fbt_bss.fbt_info.mdid), &pValue[pos]);

		/* 1 byte for the num of FBT enabled BSSs included in this TLV */
		new_fbt_bss.fbt_info.ft_cap_policy = (unsigned char)pValue[pos];
		pos++;

		/* 4 bytes for Reassoc Deadline Interval in Time units (TUs) for FBT enabled BSS */
		pos += i5_cpy_netbuf_to_host32(&(new_fbt_bss.fbt_info.tie_reassoc_interval),
			&pValue[pos]);

		/* 6 bytes for BSSID of the BSS */
		eacopy(&pValue[pos], new_fbt_bss.bssid);
		pos += MAC_ADDR_LEN;

		/* 6 bytes for Bridge MAC of the BSS */
		eacopy(&pValue[pos], new_fbt_bss.bss_br_mac);
		pos += MAC_ADDR_LEN;

		/* 1 byte for the size of R0KH_ID length = n. Read is in bounds (covered by
		 * the check above); n is validated below before use.
		 */
		new_fbt_bss.len_r0kh_id = (unsigned char)pValue[pos];
		pos++;

		/* "+ 1" also covers the len_r0kh_key byte read below. */
		if (tlv_data_len < (pos + new_fbt_bss.len_r0kh_id + 1)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Response Len[%d]\n",
				tlv_data_len, (pos + new_fbt_bss.len_r0kh_id + 1));
			goto end;
		}

		/* Secure R0KH_ID copy with bounds checking. Cap dest size at sizeof - 1 so
		 * len == sizeof(buf) is rejected here, leaving room for the NUL below.
		 */
		if (memcpy_s(new_fbt_bss.r0kh_id, sizeof(new_fbt_bss.r0kh_id) - 1,
			     &pValue[pos], new_fbt_bss.len_r0kh_id) != 0) {
			WBD_ERROR("R0KH_ID copy failed: length %d exceeds buffer size %zu\n",
				new_fbt_bss.len_r0kh_id, sizeof(new_fbt_bss.r0kh_id));
			ret = WBDE_TLV_ERROR;
			goto end;
		}
		new_fbt_bss.r0kh_id[new_fbt_bss.len_r0kh_id] = '\0';
		pos += new_fbt_bss.len_r0kh_id;

		/* 1 byte for the size of R0KH_KEY length = k. Read is in bounds (covered by
		 * the R0KH_ID check's "+ 1" above); k is validated below before use.
		 */
		new_fbt_bss.len_r0kh_key = (unsigned char)pValue[pos];
		pos++;

		if (tlv_data_len < (pos + new_fbt_bss.len_r0kh_key)) {
			WBD_WARNING("tlv_data_len[%d] < Vendor FBT Config Response Len[%d]\n",
				tlv_data_len, (pos + new_fbt_bss.len_r0kh_key));
			goto end;
		}

		/* Secure R0KH_KEY copy with bounds checking. Cap dest size at sizeof - 1 so
		 * len == sizeof(buf) is rejected here, leaving room for the NUL below.
		 */
		if (memcpy_s(new_fbt_bss.r0kh_key, sizeof(new_fbt_bss.r0kh_key) - 1,
			     &pValue[pos], new_fbt_bss.len_r0kh_key) != 0) {
			WBD_ERROR("R0KH_KEY copy failed: length %d exceeds buffer size %zu\n",
				new_fbt_bss.len_r0kh_key, sizeof(new_fbt_bss.r0kh_key));
			ret = WBDE_TLV_ERROR;
			goto end;
		}
		new_fbt_bss.r0kh_key[new_fbt_bss.len_r0kh_key] = '\0';
		pos += new_fbt_bss.len_r0kh_key;

		/* Add a FBT BSS item in a Slave's FBT Response List */
		wbd_add_item_in_fbt_cmdlist(&new_fbt_bss, cmd, NULL, FALSE);
	}
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}
#endif /* WLHOSTFBT */

/* Encode Vendor Specific TLV : Associated STA Link Metrics Vendor Data to send */
void
wbd_tlv_encode_vndr_assoc_sta_metrics(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK, l_num_bss = 0;
	wbd_cmd_vndr_assoc_sta_metric_t *cmd = (wbd_cmd_vndr_assoc_sta_metric_t *)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for MAC address of the associated STA */
	eacopy(cmd->sta_mac, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 1 byte for the num of BSSIDs reported for this STA */
	l_num_bss = (cmd->num_bss == 1) ? 1 : 0;
	*pbuf = (unsigned char)l_num_bss;
	pbuf++;

	/* Considering only ONE BSSID is possible to be associated with sta */
	if (l_num_bss != 1) {
		goto encode_hdr;
	}

	/* 6 bytes for BSSID of the BSS for which the STA is associated */
	eacopy(cmd->src_bssid, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 4 bytes for data rate to measure STA is idle */
	pbuf += i5_cpy_host32_to_netbuf(pbuf, cmd->vndr_metrics.idle_rate);

	/* 4 bytes for Tx failures */
	pbuf += i5_cpy_host32_to_netbuf(pbuf, cmd->vndr_metrics.tx_failures);

	/* 4 bytes for Tx Total failures */
	pbuf += i5_cpy_host32_to_netbuf(pbuf, cmd->vndr_metrics.tx_tot_failures);

	/* 1 byte for the STA capability */
	*pbuf = (unsigned char)cmd->vndr_metrics.sta_cap;
	pbuf++;

encode_hdr :

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_VNDR_ASSOC_STA_METRICS_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return;
}

/* Decode Vendor Specific TLV : Associated STA Link Metrics Vendor Data on receive */
int
wbd_tlv_decode_vndr_assoc_sta_metrics(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_vndr_assoc_sta_metric_t *cmd = (wbd_cmd_vndr_assoc_sta_metric_t *)data;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MAX_LEN_TLV_ASSOC_STA_METRICS) {
		WBD_WARNING("tlv_data_len[%d] < Vendor Assoc STA Metrics Len[%d]\n",
			tlv_data_len, WBD_MAX_LEN_TLV_ASSOC_STA_METRICS);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 6 bytes for MAC address of the associated STA */
	eacopy(&pValue[pos], cmd->sta_mac);
	pos += MAC_ADDR_LEN;

	/* 1 byte for the num of BSSIDs reported for this STA */
	cmd->num_bss = (unsigned char)pValue[pos];
	pos++;

	/* Considering only ONE BSSID is possible to be associated with sta */
	if (cmd->num_bss != 1) {
		goto end;
	}

	/* 6 bytes for BSSID of the BSS for which the STA is associated */
	eacopy(&pValue[pos], cmd->src_bssid);
	pos += MAC_ADDR_LEN;

	/* 4 bytes for data rate to measure STA is idle */
	pos += i5_cpy_netbuf_to_host32(&(cmd->vndr_metrics.idle_rate), &pValue[pos]);

	/* 4 bytes for Tx failures */
	pos += i5_cpy_netbuf_to_host32(&(cmd->vndr_metrics.tx_failures), &pValue[pos]);

	/* 4 bytes for Tx total failures */
	pos += i5_cpy_netbuf_to_host32(&(cmd->vndr_metrics.tx_tot_failures), &pValue[pos]);

	/* 1 byte for the STA capability */
	cmd->vndr_metrics.sta_cap = (unsigned char)pValue[pos];
	pos++;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV : Metric Reporting Policy Vendor Data to send */
void wbd_tlv_encode_vndr_metric_policy(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_vndr_metric_policy_config_t *cmd = (wbd_cmd_vndr_metric_policy_config_t *)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	dll_t *policy_item_p = NULL;
	wbd_metric_policy_ifr_entry_t *policy_data = NULL;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 1 byte for the num of radios included in this TLV */
	*pbuf = (unsigned char)cmd->entry_list.count;
	pbuf++;

	/* Travese Metric Reporting Policy Vendor Config List items */
	foreach_glist_item(policy_item_p, cmd->entry_list) {

		policy_data = (wbd_metric_policy_ifr_entry_t *)policy_item_p;

		/* 6 bytes for Radio Interface MAC address */
		eacopy(policy_data->ifr_mac, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 4 bytes for data rate to measure STA is idle */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_idle_rate);

		/* 4 bytes for Tx Rate in Mbps */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_tx_rate);

		/* 4 bytes for Tx Failures */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_tx_failures);

		/* 4 bytes for Flags */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.flags);
	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_VNDR_METRIC_POLICY_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return;
}

/* Decode Vendor Specific TLV : Metric Reporting Policy Vendor Data on receive */
int wbd_tlv_decode_vndr_metric_policy(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len, unsigned int *read)
{
	int ret = WBDE_TLV_ERROR, iter = 0;
	wbd_cmd_vndr_metric_policy_config_t *cmd = (wbd_cmd_vndr_metric_policy_config_t *)data;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	*read = 0;
	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_METRIC_POLICY) {
		WBD_WARNING("tlv_data_len[%d] < Vendor Metric Policy Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_METRIC_POLICY);
		goto end;
	}

	/* 1 byte for the num of radios included in this TLV */
	cmd->num_entries = (unsigned char)pValue[pos];
	pos++;

	if (cmd->num_entries <= 0) {
		ret = WBDE_OK;
		goto end;
	}

	if (tlv_data_len < (pos + (cmd->num_entries * (WBD_MAX_LEN_TLV_METRIC_POLICY_ITEM)))) {
		WBD_INFO("tlv_data_len[%d] < Vendor Metric Policy Len[%d]\n",
			tlv_data_len,
			(pos + (cmd->num_entries * (WBD_MAX_LEN_TLV_METRIC_POLICY_ITEM))));
		goto end;
	}

	for (iter = 0; iter < cmd->num_entries; iter++) {

		wbd_metric_policy_ifr_entry_t new_policy_ifr;
		bzero(&new_policy_ifr, sizeof(new_policy_ifr));
		bzero(&(new_policy_ifr.vndr_policy), sizeof(new_policy_ifr.vndr_policy));

		/* 6 bytes for Radio Interface MAC address */
		eacopy(&pValue[pos], new_policy_ifr.ifr_mac);
		pos += MAC_ADDR_LEN;

		/* 4 bytes for data rate to measure STA is idle */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_idle_rate),
			&pValue[pos]);

		/* 4 bytes for Tx Rate in Mbps */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_tx_rate),
			&pValue[pos]);

		/* 4 bytes for Tx Failures */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_tx_failures),
			&pValue[pos]);

		/* 4 bytes for Flags */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.flags),
			&pValue[pos]);

		/* Add a Metric Policy item in a Metric Policy List */
		wbd_add_item_in_metric_policylist(&new_policy_ifr, cmd, NULL);
	}
	*read = pos + sizeof(i5_tlv_t);
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : weak/strong client response to send */
int
wbd_tlv_encode_weak_strong_client_response(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_weak_strong_client_resp_t *cmdclientresp = (wbd_cmd_weak_strong_client_resp_t*)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for MAC address of the STA */
	eacopy(&cmdclientresp->sta_mac, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 6 bytes for BSSID of the BSS for which the STA is associated */
	eacopy(&cmdclientresp->BSSID, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 1 bytes for reason code */
	*pbuf = (unsigned char)cmdclientresp->error_code;
	pbuf++;

	/* 4 bytes for dwell time */
	*((unsigned int *)pbuf) = htonl(cmdclientresp->dwell_time);
	pbuf += 4;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_WEAK_CLIENT_RESP_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : weak/strong client response on recieve */
int
wbd_tlv_decode_weak_strong_client_response(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_weak_strong_client_resp_t *cmdclientresp = (wbd_cmd_weak_strong_client_resp_t*)data;
	unsigned char *pValue;
	unsigned char pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MAX_LEN_TLV_WEAK_CLIENT_RESP) {
		WBD_WARNING("tlv_data_len[%d] < Weak/Strong Client Resp Len[%d]\n",
			tlv_data_len, WBD_MAX_LEN_TLV_WEAK_CLIENT_RESP);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 6 bytes for STA MAC of the STA */
	eacopy(&pValue[pos], &cmdclientresp->sta_mac);
	pos += MAC_ADDR_LEN;

	/* 6 bytes for BSSID of the BSS for which the STA is associated */
	eacopy(&pValue[pos], &cmdclientresp->BSSID);
	pos += MAC_ADDR_LEN;

	/* 1 byte for the reason code */
	cmdclientresp->error_code = (unsigned char)pValue[pos];
	pos++;

	/* 4 byte for the dwell time */
	cmdclientresp->dwell_time = ntohl(*((unsigned int *)&pValue[pos]));
	pos += 4;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : BSS capability query */
int
wbd_tlv_encode_bss_capability_query(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *radio_mac = (unsigned char*)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for Radio Unique Identifier */
	eacopy(radio_mac, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 1 bytes for number of BSS. Which is 0, means ask the details of all the BSS */
	*pbuf = (unsigned char)0;
	pbuf++;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_BSS_CAPABILITY_QUERY_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : BSS capability query on recieve */
int
wbd_tlv_decode_bss_capability_query(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *radio_mac = (unsigned char*)data;
	unsigned char *pValue;
	unsigned char pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MAX_LEN_TLV_BSS_CAPABILITY_QUERY) {
		WBD_WARNING("tlv_data_len[%d] < BSS Capability Query Len[%d]\n",
			tlv_data_len, WBD_MAX_LEN_TLV_BSS_CAPABILITY_QUERY);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 6 bytes for Radio Unique Identifier */
	eacopy(&pValue[pos], radio_mac);
	pos += MAC_ADDR_LEN;

	/* No need to read 1 byte of BSS count, as it is always be 0 for now. In future,
	 * List of BSSID of a BSS operated by the MAP device can be provided here. So that the
	 * agent will send the response only for those BSSID's
	 */

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : BSS capability Report */
int
wbd_tlv_encode_bss_capability_report(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	unsigned char bss_count = 0;
	int ret = WBDE_OK;
	i5_dm_interface_type *i5_ifr = (i5_dm_interface_type*)data;
	i5_dm_bss_type *i5_bss;
	wbd_bss_item_t *bss_vndr_data;
	unsigned char *pbuf, *pmem, *pbsscount_mem = NULL;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for Radio Unique Identifier */
	eacopy(i5_ifr->InterfaceId, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 1 bytes for number of BSS. Fill later */
	pbsscount_mem = pbuf;
	pbuf++;

	/* Traverse BSS List */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
		unsigned char map_flags = 0;

		bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;
		if (bss_vndr_data == NULL) {
			continue;
		}

		/* 6 bytes for BSSID */
		eacopy(i5_bss->BSSID, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* Get MAP flags */
		if (I5_IS_BSS_FRONTHAUL(i5_bss->mapFlags)) {
			map_flags |= IEEE1905_FRONTHAUL_BSS;
		}
		if (I5_IS_BSS_BACKHAUL(i5_bss->mapFlags)) {
			map_flags |= IEEE1905_BACKHAUL_BSS;
		}
		if (I5_IS_BSS_STA(i5_bss->mapFlags)) {
			map_flags |= IEEE1905_BACKHAUL_STA;
		}

		/* 1 bytes for MAP flags */
		*pbuf = (unsigned char)map_flags;
		pbuf++;

		/* 4 bytes for BSSID Information field */
		*((unsigned int *)pbuf) = htonl(bss_vndr_data->bssid_info);
		pbuf += 4;

		/* 1 bytes for PHY Type */
		*pbuf = (unsigned char)bss_vndr_data->phytype;
		pbuf++;

		bss_count++;
	}

	/* Fill the BSS count */
	*pbsscount_mem = (unsigned char)bss_count;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_BSS_CAPABILITY_REPORT_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : BSS capability report on recieve */
int
wbd_tlv_decode_bss_capability_report(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char idx, bss_count = 0, radio_mac[MAC_ADDR_LEN], bssid[MAC_ADDR_LEN];
	unsigned char *pValue;
	unsigned short pos = 0;
	unsigned char map_flags;
	uint32 bssid_info;
	uint8 phytype;
	i5_dm_device_type *i5_device = (i5_dm_device_type*)data;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	wbd_bss_item_t *bss_vndr_data;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_BSS_CAPABILITY_REPORT) {
		WBD_WARNING("tlv_data_len[%d] < BSS Capability Report Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_BSS_CAPABILITY_REPORT);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 6 bytes for Radio Unique Identifier */
	eacopy(&pValue[pos], radio_mac);
	pos += MAC_ADDR_LEN;

	bss_count = (unsigned char)pValue[pos];
	pos++;

	WBD_INFO("BSS Capability Report Radio["MACDBG"] BSS Count[%d]\n",
		MAC2STRDBG(radio_mac), bss_count);
	if (bss_count <= 0) {
		goto end;
	}

	if (tlv_data_len < (pos + (bss_count * (MAC_ADDR_LEN + 6)))) {
		WBD_WARNING("tlv_data_len[%d] != BSS Capability Report Len[%d]\n",
			tlv_data_len, (pos + (bss_count * (MAC_ADDR_LEN + 6))));
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Prevent pos overflow */
	if (bss_count > ((USHRT_MAX - pos) / (MAC_ADDR_LEN + 6))) {
		WBD_ERROR("Excessive BSS count %d would cause position "
			"overflow (pos=%u, record_size=%d)\n",
			bss_count, pos, (MAC_ADDR_LEN + 6));
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	i5_ifr = wbd_ds_get_i5_ifr_in_device(i5_device, radio_mac, &ret);
	if (i5_ifr == NULL) {
		WBD_WARNING("Failed to find Interface["MACDBG"] in Device["MACDBG"]\n",
			MAC2STRDBG(radio_mac), MAC2STRDBG(i5_device->DeviceId));
		goto end;
	}

	for (idx = 0; idx < bss_count; idx++) {
		/* 6 bytes for BSSID */
		eacopy(&pValue[pos], bssid);
		pos += MAC_ADDR_LEN;

		/* One byte for map flags */
		map_flags = (unsigned char)pValue[pos];
		pos++;

		/* Get 4 octets of BSSID Information */
		bssid_info = ntohl(*((unsigned int *)&pValue[pos]));
		pos += 4;

		/* One byte for PHY Type */
		phytype = (unsigned char)pValue[pos];
		pos++;

		WBD_INFO("Radio["MACDBG"] BSS Count[%d] idx[%d] BSSID["MACDBG"] MAP[%02x] "
			"BSSIDINFO[0x%x] PHYType[0x%x]\n",
			MAC2STRDBG(radio_mac), bss_count, idx+1, MAC2STRDBG(bssid), map_flags,
			bssid_info, phytype);

		i5_bss = wbd_ds_get_i5_bss_in_ifr(i5_ifr, bssid, &ret);
		if (ret != WBDE_OK) {
			WBD_WARNING("Failed to find BSS["MACDBG"] in Interface["MACDBG"] "
				"Device["MACDBG"]\n",
				MAC2STRDBG(bssid), MAC2STRDBG(i5_ifr->InterfaceId),
				MAC2STRDBG(i5_device->DeviceId));
			continue;
		}

		bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;
		if (bss_vndr_data == NULL) {
			WBD_WARNING("BSS["MACDBG"] NULL Vendor Data\n", MAC2STRDBG(i5_bss->BSSID));
			continue;
		}

		/* No need to update the mapFlags as we update it from the BSS info table in
		 * IEEE1905 module itslef
		 */

		bss_vndr_data->bssid_info = bssid_info;
		bss_vndr_data->phytype = phytype;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : REMOVE_CLIENT_REQ to send */
int
wbd_tlv_encode_remove_client_request(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_remove_client_t *cmd = (wbd_cmd_remove_client_t*)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for MAC address of the STA to be Removed */
	eacopy(&(cmd->stamac), pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 6 bytes for latest bssid of the STA */
	eacopy(&(cmd->bssid), pbuf);
	pbuf += MAC_ADDR_LEN;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_REMOVE_CLIENT_REQ_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : Steer Response Report */
int
wbd_tlv_encode_steer_resp_report(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	int ret = WBDE_OK, len = 0;
	wbd_cmd_steer_resp_rpt_t *steer_resp_rpt = (wbd_cmd_steer_resp_rpt_t*)data;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	ptlv = (i5_tlv_t*)tlv_data;
	ptlv->type = WBD_TLV_STEER_RESP_REPORT_TYPE;
	ptlv->length = htons(WBD_LEN_TLV_STEER_RESP_REPORT);
	len += sizeof(i5_tlv_t);

	/* 6 Bytes for bssid */
	eacopy(steer_resp_rpt->bssid, &tlv_data[len]);
	len += MAC_ADDR_LEN;

	/* 6 Bytes for sta mac */
	eacopy(steer_resp_rpt->sta_mac, &tlv_data[len]);
	len += MAC_ADDR_LEN;

	/* 1 Byte for status code */
	tlv_data[len] =  steer_resp_rpt->status;
	len++;

	/* Update out data length */
	*tlv_data_len = len;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Steer Response Report on recieve */
int
wbd_tlv_decode_steer_resp_report(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK, pos = 0;
	unsigned char *pValue;
	wbd_cmd_steer_resp_rpt_t *steer_resp_rpt = (wbd_cmd_steer_resp_rpt_t*)data;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	if (tlv_data_len < WBD_LEN_TLV_STEER_RESP_REPORT) {
		WBD_WARNING("tlv_data_len[%d] < Steer Resp  Report Len[%d]\n",
			tlv_data_len, WBD_LEN_TLV_STEER_RESP_REPORT);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	/* 6 bytes for bssid */
	eacopy(&pValue[pos], steer_resp_rpt->bssid);
	pos += MAC_ADDR_LEN;

	/* 6 bytes for sta mac */
	eacopy(&pValue[pos], steer_resp_rpt->sta_mac);
	pos += MAC_ADDR_LEN;

	/* 1 bytes for status code */
	steer_resp_rpt->status = (unsigned char)pValue[pos];
	pos++;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : Vendor Steer Request */
int
wbd_tlv_encode_vendor_steer_request(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_steer_req_vndr_data_t *steer_data = (wbd_steer_req_vndr_data_t *)data;
	i5_dm_bss_type *i5_bss;
	wbd_bss_item_t *bss_vndr_data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	int idx;
	unsigned char *bss_count, count = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size and bss count, gets filled in the end */
	pbuf = pmem + sizeof(i5_tlv_t);
	bss_count = pbuf;
	pbuf++;

	for (idx = 0; idx < steer_data->count; idx++) {
		i5_bss = steer_data->bss_ptrs[idx];
		bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;

		if (!bss_vndr_data) {
			WBD_WARNING("BSS["MACDBG"] NULL Vendor Data\n", MAC2STRDBG(i5_bss->BSSID));
			continue;
		}

		/* 6 bytes for BSSID */
		eacopy(i5_bss->BSSID, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 4 bytes for BSSID Information field */
		*((unsigned int *)pbuf) = htonl(bss_vndr_data->bssid_info);
		pbuf += 4;

		/* 1 bytes for PHY Type */
		*pbuf = (unsigned char)bss_vndr_data->phytype;
		pbuf++;

		count++;

		WBD_INFO("Encoded vendor data BSS[%d] bssid["MACDBG"] bssid_info[0x%x] "
			"phytype[%d]\n", count, MAC2STRDBG(i5_bss->BSSID),
			bss_vndr_data->bssid_info, bss_vndr_data->phytype);
	}

	*bss_count = count;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_STEER_REQUEST_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Vendor Steer Request on recieve */
int
wbd_tlv_decode_vendor_steer_request(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char idx, bss_count = 0;
	unsigned char *pValue;
	unsigned short pos = 0;
	unsigned char bssid[MAC_ADDR_LEN];
	wbd_bss_item_t *bss_vndr_data;
	i5_dm_bss_type *i5_bss;
	uint32 bssid_info;
	uint8 phytype;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_LEN_TLV_STEER_REQUEST) {
		WBD_INFO("tlv_data_len[%d] < Vendor Steer Request Len[%d]\n",
			tlv_data_len, WBD_LEN_TLV_STEER_REQUEST);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 1 byte of BSS count */
	bss_count = (unsigned char)pValue[pos];
	pos++;

	WBD_INFO("Vendor Steer Request BSS Count[%d]\n", bss_count);
	if (bss_count <= 0) {
		goto end;
	}

	if (tlv_data_len < (pos + (bss_count * (MAC_ADDR_LEN + 5)))) {
		WBD_INFO("tlv_data_len[%d] < Vendor Steer Request Len[%d]\n",
			tlv_data_len, (pos + (bss_count * (MAC_ADDR_LEN + 5))));
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Prevent pos overflow */
	if (bss_count > ((USHRT_MAX - pos) / (MAC_ADDR_LEN + 5))) {
		WBD_ERROR("Excessive BSS count %d would cause position "
			"overflow (pos=%u, record_size=%d)\n",
			bss_count, pos, (MAC_ADDR_LEN + 5));
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	for (idx = 0; idx < bss_count; idx++) {
		/* 6 bytes for BSSID */
		eacopy(&pValue[pos], bssid);
		pos += MAC_ADDR_LEN;

		/* Get 4 octets of BSSID Information */
		bssid_info = ntohl(*((unsigned int *)&pValue[pos]));
		pos += 4;

		/* One byte for PHY Type */
		phytype = (unsigned char)pValue[pos];
		pos++;

		WBD_INFO("BSS Count[%d] idx[%d] BSSID["MACDBG"] BSSIDINFO[0x%x] PHYType[0x%x]\n",
			bss_count, idx+1, MAC2STRDBG(bssid), bssid_info, phytype);

		i5_bss = wbd_ds_get_i5_bss_in_topology(bssid, &ret);
		if (i5_bss && i5_bss->vndr_data) {
			bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;
			bss_vndr_data->bssid_info = bssid_info;
			bss_vndr_data->phytype = phytype;
		}
	}
end:
	WBD_EXIT();
	return ret;
}

/* Generic routine to encode/decode Vendor Specific TLV for Message : */
int
wbd_tlv_encode_msg(void* data, unsigned int data_len, unsigned char tlv_type,
	unsigned char *tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	memcpy(pbuf, data, data_len);
	pbuf += data_len;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = tlv_type;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;
end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : Zero wait DFS */
int
wbd_tlv_encode_zwdfs_msg(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	wbd_cmd_vndr_zwdfs_msg_t *zwdfs_msg = NULL;
	wbd_cmd_vndr_zwdfs_msg_t *zwdfs_pbuf = NULL;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	zwdfs_msg = (wbd_cmd_vndr_zwdfs_msg_t*)data;
	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	zwdfs_pbuf = (wbd_cmd_vndr_zwdfs_msg_t *)pbuf;
	zwdfs_pbuf->cntrl_chan = zwdfs_msg->cntrl_chan;
	zwdfs_pbuf->opclass = zwdfs_msg->opclass;
	zwdfs_pbuf->reason = htonl(zwdfs_msg->reason);
	eacopy(&zwdfs_msg->mac, &zwdfs_pbuf->mac);

	pbuf += sizeof(wbd_cmd_vndr_zwdfs_msg_t);

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_ZWDFS_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;
end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Zero wait DFS */
int
wbd_tlv_decode_zwdfs_msg(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	uint8 *ptlv = NULL;
	wbd_cmd_vndr_zwdfs_msg_t *zwdfs_msg = NULL;
	wbd_cmd_vndr_zwdfs_msg_t *zwdfs_tlv = NULL;

	WBD_ENTER();

	if (!data || !tlv_data) {
		WBD_ERROR("Invalid arg, return \n");
		ret = WBDE_INV_ARG;
		goto end;
	}
	if (tlv_data_len < sizeof(*zwdfs_msg)) {
		WBD_WARNING("tlv_data_len[%d] < Minimum zwdfs control block[%zu]\n",
			tlv_data_len, sizeof(*zwdfs_msg));
		ret = WBDE_TLV_ERROR;
		goto end;
	}
	zwdfs_msg = (wbd_cmd_vndr_zwdfs_msg_t*)data;
	ptlv = tlv_data;
	ptlv += sizeof(i5_tlv_t);

	zwdfs_tlv = (wbd_cmd_vndr_zwdfs_msg_t*)ptlv;

	zwdfs_msg->cntrl_chan = zwdfs_tlv->cntrl_chan;
	zwdfs_msg->opclass = zwdfs_tlv->opclass;
	zwdfs_msg->reason = ntohl(zwdfs_tlv->reason);
	eacopy(&zwdfs_tlv->mac, &zwdfs_msg->mac);

	WBD_EXIT();
end:
	return ret;
}

/* Encode Vendor Specific TLV for Message : Backhaul STA Vendor Metric Reporting Policy Config */
int
wbd_tlv_encode_backhaul_sta_metric_report_policy(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_weak_sta_policy_t *cmd = (wbd_weak_sta_policy_t*)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 1 bytes for STA Metrics Reporting RCPI Threshold */
	*pbuf = (unsigned char)WBD_RSSI_TO_RCPI(cmd->t_rssi);
	pbuf++;

	/* 1 bytes for STA Metrics Reporting RCPI Hysteresis Margin Override */
	*pbuf = (unsigned char)cmd->t_hysterisis;
	pbuf++;

	/* 4 bytes for STA Metrics Reporting Idle rate Threshold */
	*((unsigned int *)pbuf) = htonl(cmd->t_idle_rate);
	pbuf += 4;

	/* 4 bytes for STA Metrics Reporting Tx rate Threshold */
	*((unsigned int *)pbuf) = htonl(cmd->t_tx_rate);
	pbuf += 4;

	/* 4 bytes for STA Metrics Reporting Tx_failures Threshold */
	*((unsigned int *)pbuf) = htonl(cmd->t_tx_failures);
	pbuf += 4;

	/* 1 bytes for Flags which indicates which fields to consider from policy config */
	*pbuf = (unsigned char)cmd->flags;
	pbuf++;

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_BH_STA_METRIC_POLICY_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Backhaul STA Vendor Metric Reporting Policy Config */
int
wbd_tlv_decode_backhaul_sta_metric_report_policy(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_weak_sta_policy_t *cmd = (wbd_weak_sta_policy_t*)data;
	unsigned char *pValue;
	unsigned char pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_LEN_TLV_BH_STA_METRIC_POLICY) {
		WBD_WARNING("tlv_data_len[%d] < Backhaul STA Metric Policy Len[%d]\n",
			tlv_data_len, WBD_LEN_TLV_BH_STA_METRIC_POLICY);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* 1 bytes for STA Metrics Reporting RCPI Threshold */
	cmd->t_rssi = WBD_RCPI_TO_RSSI((unsigned char)pValue[pos]);
	pos++;

	/* 1 bytes for STA Metrics Reporting RCPI Hysteresis Margin Override */
	cmd->t_hysterisis = (unsigned char)pValue[pos];
	pos++;

	/* 4 bytes for STA Metrics Reporting Idle rate Threshold */
	cmd->t_idle_rate = ntohl(*((unsigned int *)&pValue[pos]));
	pos += 4;

	/* 4 bytes for STA Metrics Reporting Tx rate Threshold */
	cmd->t_tx_rate = ntohl(*((unsigned int *)&pValue[pos]));
	pos += 4;

	/* 4 bytes for STA Metrics Reporting Tx_failures Threshold */
	cmd->t_tx_failures = ntohl(*((unsigned int *)&pValue[pos]));
	pos += 4;

	/* 1 bytes for Flags which indicates which fields to consider from policy config */
	cmd->flags = (unsigned char)pValue[pos];
	pos++;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : NVRAM Set Vendor TLV */
int wbd_tlv_encode_nvram_set(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_sz, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK, idx, k;
	wbd_cmd_vndr_nvram_set_t *cmd = (wbd_cmd_vndr_nvram_set_t*)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);
	tlv_data_sz -= sizeof(i5_tlv_t);

	/* 1 bytes for Number of NVRAMs independent of Radio/BSS */
	*pbuf = (unsigned char)cmd->n_common_nvrams;
	pbuf++; tlv_data_sz--;

	/* Fill all the common NVRAMs */
	if (cmd->n_common_nvrams > 0 && cmd->common_nvrams) {
		for (idx = 0; idx < cmd->n_common_nvrams; idx++) {
			/* 1 bytes for NVRAM name length */
			*pbuf = cmd->common_nvrams[idx].n_name;
			pbuf++; tlv_data_sz--;

			/* Name of the NVRAM */
			if (cmd->common_nvrams[idx].n_name > 0) {
				(void)memcpy_s(pbuf, tlv_data_sz,
					cmd->common_nvrams[idx].name,
					cmd->common_nvrams[idx].n_name);
				pbuf += cmd->common_nvrams[idx].n_name;
				tlv_data_sz -= cmd->common_nvrams[idx].n_name;
			}

			/* 1 bytes for NVRAM value length */
			*pbuf = cmd->common_nvrams[idx].n_value;
			pbuf++; tlv_data_sz--;

			/* Value of the NVRAM */
			if (cmd->common_nvrams[idx].n_value > 0) {
				(void)memcpy_s(pbuf, tlv_data_sz,
					cmd->common_nvrams[idx].value,
					cmd->common_nvrams[idx].n_value);
				pbuf += cmd->common_nvrams[idx].n_value;
				tlv_data_sz -= cmd->common_nvrams[idx].n_value;
			}
		}
	}

	/* 1 bytes for Number of Number of Radio Unique Identifiers */
	*pbuf = (unsigned char)cmd->n_radios;
	pbuf++; tlv_data_sz--;

	/* Fill all the Radios */
	if (cmd->n_radios > 0 && cmd->radio_nvrams) {
		for (idx = 0; idx < cmd->n_radios; idx++) {
			/* 6 bytes for Radio Uinque Identifier */
			eacopy(&cmd->radio_nvrams[idx].mac, pbuf);
			pbuf += sizeof(cmd->radio_nvrams[idx].mac);
			tlv_data_sz -= sizeof(cmd->radio_nvrams[idx].mac);

			/* 1 bytes for Number of NVRAMs */
			*pbuf = (unsigned char)cmd->radio_nvrams[idx].n_nvrams;
			pbuf++; tlv_data_sz--;

			/* Fill all the Radio NVRAMs */
			if (cmd->radio_nvrams[idx].n_nvrams <= 0 ||
				!cmd->radio_nvrams[idx].nvrams) {
				continue;
			}

			for (k = 0; k < cmd->radio_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM name length */
				*pbuf = cmd->radio_nvrams[idx].nvrams[k].n_name;
				pbuf++; tlv_data_sz--;

				/* Name of the NVRAM */
				if (cmd->radio_nvrams[idx].nvrams[k].n_name) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->radio_nvrams[idx].nvrams[k].name,
						cmd->radio_nvrams[idx].nvrams[k].n_name);
					pbuf += cmd->radio_nvrams[idx].nvrams[k].n_name;
					tlv_data_sz -= cmd->radio_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM value length */
				*pbuf = cmd->radio_nvrams[idx].nvrams[k].n_value;
				pbuf++; tlv_data_sz--;

				/* Value of the NVRAM */
				if (cmd->radio_nvrams[idx].nvrams[k].n_value > 0) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->radio_nvrams[idx].nvrams[k].value,
						cmd->radio_nvrams[idx].nvrams[k].n_value);
					pbuf += cmd->radio_nvrams[idx].nvrams[k].n_value;
					tlv_data_sz -= cmd->radio_nvrams[idx].nvrams[k].n_value;
				}
			}
		}
	}

	/* 1 bytes for Number of Number of BSSIDs */
	*pbuf = (unsigned char)cmd->n_bsss;
	pbuf++; tlv_data_sz--;

	/* Fill all the BSSs */
	if (cmd->n_bsss > 0 && cmd->bss_nvrams) {
		for (idx = 0; idx < cmd->n_bsss; idx++) {
			/* 6 bytes for BSSID */
			eacopy(&cmd->bss_nvrams[idx].mac, pbuf);
			pbuf += sizeof(cmd->bss_nvrams[idx].mac);
			tlv_data_sz -= sizeof(cmd->bss_nvrams[idx].mac);

			/* 1 bytes for Number of NVRAMs */
			*pbuf = (unsigned char)cmd->bss_nvrams[idx].n_nvrams;
			pbuf++; tlv_data_sz--;

			/* Fill all the BSS NVRAMs */
			if (cmd->bss_nvrams[idx].n_nvrams <= 0 ||
				!cmd->bss_nvrams[idx].nvrams) {
				continue;
			}

			for (k = 0; k < cmd->bss_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM name length */
				*pbuf = cmd->bss_nvrams[idx].nvrams[k].n_name;
				pbuf++; tlv_data_sz--;

				/* Name of the NVRAM */
				if (cmd->bss_nvrams[idx].nvrams[k].n_name > 0) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->bss_nvrams[idx].nvrams[k].name,
						cmd->bss_nvrams[idx].nvrams[k].n_name);
					pbuf += cmd->bss_nvrams[idx].nvrams[k].n_name;
					tlv_data_sz -= cmd->bss_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM value length */
				*pbuf = cmd->bss_nvrams[idx].nvrams[k].n_value;
				pbuf++; tlv_data_sz--;

				/* Value of the NVRAM */
				if (cmd->bss_nvrams[idx].nvrams[k].n_value > 0) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->bss_nvrams[idx].nvrams[k].value,
						cmd->bss_nvrams[idx].nvrams[k].n_value);
					pbuf += cmd->bss_nvrams[idx].nvrams[k].n_value;
					tlv_data_sz -= cmd->bss_nvrams[idx].nvrams[k].n_value;
				}
			}
		}
	}

	/* 6 bytes for MAC address of interface */
	eacopy(&cmd->mac, pbuf);
	pbuf += sizeof(cmd->mac);
	tlv_data_sz -= sizeof(cmd->mac);

	/* 1 bytes for Number of Number of SSIDs */
	*pbuf = (unsigned char)cmd->n_ssid;
	pbuf++; tlv_data_sz--;

	/* Fill all the BSSs */
	if (cmd->n_ssid > 0 && cmd->ssid_nvrams) {
		for (idx = 0; idx < cmd->n_ssid; idx++) {
			/* 1 bytes for SSID length */
			*pbuf = (unsigned char)cmd->ssid_nvrams[idx].ssid.SSID_len;
			pbuf++; tlv_data_sz--;

			/* SSID */
			(void)memcpy_s(pbuf, tlv_data_sz,
				&cmd->ssid_nvrams[idx].ssid.SSID,
				cmd->ssid_nvrams[idx].ssid.SSID_len);
			pbuf += cmd->ssid_nvrams[idx].ssid.SSID_len;
			tlv_data_sz -= cmd->ssid_nvrams[idx].ssid.SSID_len;

			/* 1 bytes for Number of NVRAMs */
			*pbuf = (unsigned char)cmd->ssid_nvrams[idx].n_nvrams;
			pbuf++; tlv_data_sz--;

			/* Fill all the BSS NVRAMs */
			if (cmd->ssid_nvrams[idx].n_nvrams <= 0 ||
				!cmd->ssid_nvrams[idx].nvrams) {
				continue;
			}

			for (k = 0; k < cmd->ssid_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM name length */
				*pbuf = cmd->ssid_nvrams[idx].nvrams[k].n_name;
				pbuf++; tlv_data_sz--;

				/* Name of the NVRAM */
				if (cmd->ssid_nvrams[idx].nvrams[k].n_name > 0) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->ssid_nvrams[idx].nvrams[k].name,
						cmd->ssid_nvrams[idx].nvrams[k].n_name);
					pbuf += cmd->ssid_nvrams[idx].nvrams[k].n_name;
					tlv_data_sz -= cmd->ssid_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM value length */
				*pbuf = cmd->ssid_nvrams[idx].nvrams[k].n_value;
				pbuf++; tlv_data_sz--;

				/* Value of the NVRAM */
				if (cmd->ssid_nvrams[idx].nvrams[k].n_value > 0) {
					(void)memcpy_s(pbuf, tlv_data_sz,
						cmd->ssid_nvrams[idx].nvrams[k].value,
						cmd->ssid_nvrams[idx].nvrams[k].n_value);
					pbuf += cmd->ssid_nvrams[idx].nvrams[k].n_value;
					tlv_data_sz -= cmd->ssid_nvrams[idx].nvrams[k].n_value;
				}
			}
		}
	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_NVRAM_SET_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len = pbuf-pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : NVRAM Set Vendor TLV */
int wbd_tlv_decode_nvram_set(void* data, unsigned char* tlv_data,
	unsigned int tlv_data_len)
{
	int ret = WBDE_OK, pos = 0, idx, k;
	unsigned char *pValue;
	wbd_cmd_vndr_nvram_set_t *cmd = (wbd_cmd_vndr_nvram_set_t*)data;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	if (tlv_data_len < WBD_MIN_LEN_TLV_NVRAM_SET) {
		WBD_WARNING("tlv_data_len[%d] < NVRAM Set Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_NVRAM_SET);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size */
	pValue += sizeof(i5_tlv_t);

	/* 1 bytes for Number of common NVRAMs */
	cmd->n_common_nvrams = (unsigned char)pValue[pos];
	pos++;

	/* Decode common NVRAMs */
	if (cmd->n_common_nvrams > 0) {
		cmd->common_nvrams = (wbd_cmd_vndr_nvram_t*)
			wbd_malloc((sizeof(wbd_cmd_vndr_nvram_t) * cmd->n_common_nvrams), &ret);
		WBD_ASSERT();

		for (idx = 0; idx < cmd->n_common_nvrams; idx++) {
			/* 1 bytes for NVRAM Name length */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->common_nvrams[idx].n_name = (unsigned char)pValue[pos];
			pos++;

			/* name_len bytes NVRAM name */
			if (cmd->common_nvrams[idx].n_name > 0) {
				if (tlv_data_len < pos + cmd->common_nvrams[idx].n_name) {
					goto end;
				}
				(void)memcpy_s(cmd->common_nvrams[idx].name,
					sizeof(cmd->common_nvrams[idx].name),
					&pValue[pos],
					cmd->common_nvrams[idx].n_name);
				pos += cmd->common_nvrams[idx].n_name;
			}

			/* 1 bytes for NVRAM Value length */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->common_nvrams[idx].n_value = (unsigned char)pValue[pos];
			pos++;

			/* value_len bytes NVRAM value */
			if (cmd->common_nvrams[idx].n_value > 0) {
				if (tlv_data_len < pos + cmd->common_nvrams[idx].n_value) {
					goto end;
				}
				(void)memcpy_s(cmd->common_nvrams[idx].value,
					sizeof(cmd->common_nvrams[idx].value),
					&pValue[pos],
					cmd->common_nvrams[idx].n_value);
				pos += cmd->common_nvrams[idx].n_value;
			}
			WBD_DEBUG("pos[%d] tlv_data_len[%d] name_len[%d] name[%s] value_len[%d] "
				"value[%s]\n", pos, tlv_data_len,
				cmd->common_nvrams[idx].n_name,
				cmd->common_nvrams[idx].name,
				cmd->common_nvrams[idx].n_value,
				cmd->common_nvrams[idx].value);
		}
	}

	/* 1 bytes for Number of Radios */
	if (tlv_data_len < pos + 1) {
		goto end;
	}
	cmd->n_radios = (unsigned char)pValue[pos];
	pos++;

	/* Decode Primary Prefix NVRAMs */
	if (cmd->n_radios > 0) {
		cmd->radio_nvrams = (wbd_cmd_vndr_prefix_nvram_t*)
			wbd_malloc((sizeof(wbd_cmd_vndr_prefix_nvram_t) * cmd->n_radios), &ret);
		WBD_ASSERT();

		for (idx = 0; idx < cmd->n_radios; idx++) {
			/* 6 bytes for MAC */
			if (tlv_data_len < pos + MAC_ADDR_LEN) {
				goto end;
			}
			eacopy(&pValue[pos], &cmd->radio_nvrams[idx].mac);
			pos += sizeof(cmd->radio_nvrams[idx].mac);

			/* 1 bytes for Number of Radio NVRAMs */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->radio_nvrams[idx].n_nvrams = (unsigned char)pValue[pos];
			pos++;

			if (cmd->radio_nvrams[idx].n_nvrams <= 0) {
				continue;
			}

			cmd->radio_nvrams[idx].nvrams = (wbd_cmd_vndr_nvram_t*)
				wbd_malloc((sizeof(wbd_cmd_vndr_nvram_t) *
				cmd->radio_nvrams[idx].n_nvrams), &ret);
			WBD_ASSERT();

			/* Decode NVRAMs for each radio */
			for (k = 0; k < cmd->radio_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM Name length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->radio_nvrams[idx].nvrams[k].n_name =
					(unsigned char)pValue[pos];
				pos++;

				/* name_len bytes NVRAM name */
				if (cmd->radio_nvrams[idx].nvrams[k].n_name > 0) {
					if (tlv_data_len < pos +
						cmd->radio_nvrams[idx].nvrams[k].n_name) {
						goto end;
					}
					(void)memcpy_s(cmd->radio_nvrams[idx].nvrams[k].name,
						sizeof(cmd->radio_nvrams[idx].nvrams[k].name),
						&pValue[pos],
						cmd->radio_nvrams[idx].nvrams[k].n_name);
					pos += cmd->radio_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM Value length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->radio_nvrams[idx].nvrams[k].n_value =
					(unsigned char)pValue[pos];
				pos++;

				/* value_len bytes NVRAM value */
				if (cmd->radio_nvrams[idx].nvrams[k].n_value > 0) {
					if (tlv_data_len < pos +
						cmd->radio_nvrams[idx].nvrams[k].n_value) {
						goto end;
					}
					(void)memcpy_s(cmd->radio_nvrams[idx].nvrams[k].value,
						sizeof(cmd->radio_nvrams[idx].nvrams[k].value),
						&pValue[pos],
						cmd->radio_nvrams[idx].nvrams[k].n_value);
					pos += cmd->radio_nvrams[idx].nvrams[k].n_value;
				}
				WBD_DEBUG("pos[%d] tlv_data_len[%d] MAC["MACDBG"] name_len[%d] "
					"name[%s] value_len[%d] value[%s]\n", pos, tlv_data_len,
					MAC2STRDBG(cmd->radio_nvrams[idx].mac),
					cmd->radio_nvrams[idx].nvrams[k].n_name,
					cmd->radio_nvrams[idx].nvrams[k].name,
					cmd->radio_nvrams[idx].nvrams[k].n_value,
					cmd->radio_nvrams[idx].nvrams[k].value);
			}
		}
	}

	/* 1 bytes for Number of BSSs */
	if (tlv_data_len < pos + 1) {
		goto end;
	}
	cmd->n_bsss = (unsigned char)pValue[pos];
	pos++;

	/* Decode BSS NVRAMs */
	if (cmd->n_bsss > 0) {
		cmd->bss_nvrams = (wbd_cmd_vndr_prefix_nvram_t*)
			wbd_malloc((sizeof(wbd_cmd_vndr_prefix_nvram_t) * cmd->n_bsss), &ret);
		WBD_ASSERT();

		for (idx = 0; idx < cmd->n_bsss; idx++) {
			/* 6 bytes for MAC */
			if (tlv_data_len < pos + MAC_ADDR_LEN) {
				goto end;
			}
			eacopy(&pValue[pos], &cmd->bss_nvrams[idx].mac);
			pos += sizeof(cmd->bss_nvrams[idx].mac);

			/* 1 bytes for Number of Radio NVRAMs */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->bss_nvrams[idx].n_nvrams = (unsigned char)pValue[pos];
			pos++;

			if (cmd->bss_nvrams[idx].n_nvrams <= 0) {
				continue;
			}

			cmd->bss_nvrams[idx].nvrams = (wbd_cmd_vndr_nvram_t*)
				wbd_malloc((sizeof(wbd_cmd_vndr_nvram_t) *
				cmd->bss_nvrams[idx].n_nvrams), &ret);
			WBD_ASSERT();

			/* Decode NVRAMs for each radio */
			for (k = 0; k < cmd->bss_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM Name length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->bss_nvrams[idx].nvrams[k].n_name =
					(unsigned char)pValue[pos];
				pos++;

				/* name_len bytes NVRAM name */
				if (cmd->bss_nvrams[idx].nvrams[k].n_name > 0) {
					if (tlv_data_len < pos +
						cmd->bss_nvrams[idx].nvrams[k].n_name) {
						goto end;
					}
					(void)memcpy_s(cmd->bss_nvrams[idx].nvrams[k].name,
						sizeof(cmd->bss_nvrams[idx].nvrams[k].name),
						&pValue[pos],
						cmd->bss_nvrams[idx].nvrams[k].n_name);
					pos += cmd->bss_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM Value length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->bss_nvrams[idx].nvrams[k].n_value =
					(unsigned char)pValue[pos];
				pos++;

				/* value_len bytes NVRAM value */
				if (cmd->bss_nvrams[idx].nvrams[k].n_value > 0) {
					if (tlv_data_len < pos +
						cmd->bss_nvrams[idx].nvrams[k].n_value) {
						goto end;
					}
					(void)memcpy_s(cmd->bss_nvrams[idx].nvrams[k].value,
						sizeof(cmd->bss_nvrams[idx].nvrams[k].value),
						&pValue[pos],
						cmd->bss_nvrams[idx].nvrams[k].n_value);
					pos += cmd->bss_nvrams[idx].nvrams[k].n_value;
				}
				WBD_DEBUG("pos[%d] tlv_data_len[%d] MAC["MACDBG"] name_len[%d] "
					"name[%s] value_len[%d] value[%s]\n", pos, tlv_data_len,
					MAC2STRDBG(cmd->bss_nvrams[idx].mac),
					cmd->bss_nvrams[idx].nvrams[k].n_name,
					cmd->bss_nvrams[idx].nvrams[k].name,
					cmd->bss_nvrams[idx].nvrams[k].n_value,
					cmd->bss_nvrams[idx].nvrams[k].value);
			}
		}
	}

	/* 6 bytes for MAC */
	if (tlv_data_len < pos + MAC_ADDR_LEN) {
		goto end;
	}
	eacopy(&pValue[pos], &cmd->mac);
	pos += sizeof(cmd->mac);

	/* 1 bytes for Number of SSIDs */
	if (tlv_data_len < pos + 1) {
		goto end;
	}
	cmd->n_ssid = (unsigned char)pValue[pos];
	pos++;

	/* Decode SSID NVRAMs */
	if (cmd->n_ssid > 0) {
		cmd->ssid_nvrams = (wbd_cmd_vndr_ssid_nvram_t*)
			wbd_malloc((sizeof(wbd_cmd_vndr_ssid_nvram_t) * cmd->n_ssid), &ret);
		WBD_ASSERT();

		for (idx = 0; idx < cmd->n_ssid; idx++) {
			/* 1 bytes for Length of SSID */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->ssid_nvrams[idx].ssid.SSID_len = (unsigned char)pValue[pos];
			pos++;

			/* SSID */
			if (tlv_data_len < pos + cmd->ssid_nvrams[idx].ssid.SSID_len) {
				goto end;
			}
			(void)memcpy_s(cmd->ssid_nvrams[idx].ssid.SSID,
				sizeof(cmd->ssid_nvrams[idx].ssid.SSID),
				&pValue[pos],
				cmd->ssid_nvrams[idx].ssid.SSID_len);
			pos += cmd->ssid_nvrams[idx].ssid.SSID_len;

			/* 1 bytes for Number of SSID NVRAMs */
			if (tlv_data_len < pos + 1) {
				goto end;
			}
			cmd->ssid_nvrams[idx].n_nvrams = (unsigned char)pValue[pos];
			pos++;

			if (cmd->ssid_nvrams[idx].n_nvrams <= 0) {
				continue;
			}

			cmd->ssid_nvrams[idx].nvrams = (wbd_cmd_vndr_nvram_t*)
				wbd_malloc((sizeof(wbd_cmd_vndr_nvram_t) *
				cmd->ssid_nvrams[idx].n_nvrams), &ret);
			WBD_ASSERT();

			/* Decode NVRAMs for each radio */
			for (k = 0; k < cmd->ssid_nvrams[idx].n_nvrams; k++) {
				/* 1 bytes for NVRAM Name length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->ssid_nvrams[idx].nvrams[k].n_name =
					(unsigned char)pValue[pos];
				pos++;

				/* name_len bytes NVRAM name */
				if (cmd->ssid_nvrams[idx].nvrams[k].n_name > 0) {
					if (tlv_data_len < pos +
						cmd->ssid_nvrams[idx].nvrams[k].n_name) {
						goto end;
					}
					(void)memcpy_s(cmd->ssid_nvrams[idx].nvrams[k].name,
						sizeof(cmd->ssid_nvrams[idx].nvrams[k].name),
						&pValue[pos],
						cmd->ssid_nvrams[idx].nvrams[k].n_name);
					pos += cmd->ssid_nvrams[idx].nvrams[k].n_name;
				}

				/* 1 bytes for NVRAM Value length */
				if (tlv_data_len < pos + 1) {
					goto end;
				}
				cmd->ssid_nvrams[idx].nvrams[k].n_value =
					(unsigned char)pValue[pos];
				pos++;

				/* value_len bytes NVRAM value */
				if (cmd->ssid_nvrams[idx].nvrams[k].n_value > 0) {
					if (tlv_data_len < pos +
						cmd->ssid_nvrams[idx].nvrams[k].n_value) {
						goto end;
					}
					(void)memcpy_s(cmd->ssid_nvrams[idx].nvrams[k].value,
						sizeof(cmd->ssid_nvrams[idx].nvrams[k].value),
						&pValue[pos],
						cmd->ssid_nvrams[idx].nvrams[k].n_value);
					pos += cmd->ssid_nvrams[idx].nvrams[k].n_value;
				}
				WBD_DEBUG("pos[%d] tlv_data_len[%d] SSID[%s] name_len[%d] "
					"name[%s] value_len[%d] value[%s]\n", pos, tlv_data_len,
					cmd->ssid_nvrams[idx].ssid.SSID,
					cmd->ssid_nvrams[idx].nvrams[k].n_name,
					cmd->ssid_nvrams[idx].nvrams[k].name,
					cmd->ssid_nvrams[idx].nvrams[k].n_value,
					cmd->ssid_nvrams[idx].nvrams[k].value);
			}
		}
	}
	WBD_DEBUG("pos[%d] tlv_data_len[%d] Decode Successfull\n", pos, tlv_data_len);

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific DFS CHAN INFO TLV Message, list of common channels for all agents
 * to prepare same dfs channel forced list in single channel topology.
 */
int
wbd_tlv_encode_dfs_chan_info(void* data, unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	wbd_cmd_vndr_controller_dfs_chan_info_t *pinbuf = NULL;
	wbd_cmd_vndr_controller_dfs_chan_info_t *poutbuf = NULL;
	wbd_dfs_chan_info_t *chan_info = NULL;
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	uint32 i = 0;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	pinbuf = (wbd_cmd_vndr_controller_dfs_chan_info_t*)data;
	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	poutbuf = (wbd_cmd_vndr_controller_dfs_chan_info_t*)pbuf;

	eacopy(&pinbuf->mac, &poutbuf->mac);

	pbuf += ETHER_ADDR_LEN;
	poutbuf->band = pinbuf->band;

	pbuf += sizeof(pinbuf->band);

	WBD_DEBUG("Before encoding chan info: pbuf[%p] intf band[%d] MAC["MACF"]\n",
		pbuf, pinbuf->band, ETHERP_TO_MACF(&(poutbuf->mac)));

	chan_info = (wbd_dfs_chan_info_t*)pbuf;

	chan_info->count = pinbuf->chan_info->count;
	pbuf += sizeof(pinbuf->chan_info->count);

	WBD_DEBUG("Encode dfs chan info, with count [%d] \n", pinbuf->chan_info->count);

	for (i = 0; i < pinbuf->chan_info->count; i++) {
		chan_info->channel[i] = pinbuf->chan_info->channel[i];
		WBD_DEBUG("Encode dfs chan[%d] \n", chan_info->channel[i]);
		pbuf++;
	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_DFS_CHAN_INFO_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	WBD_DEBUG("after encoding pbuf[%p] \n", pbuf);
	/* Update out data length */
	*tlv_data_len = pbuf-pmem;
end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific DFS chan info TLV from controller. */
int
wbd_tlv_decode_dfs_chan_info(void* data, unsigned char* tlv_data, unsigned short tlv_data_len)
{
	wbd_cmd_vndr_controller_dfs_chan_info_t *pmsg = NULL;
	wbd_dfs_chan_info_t *pchan_info = NULL;
	int ret = WBDE_OK;
	uint32 i = 0;
	uint8 *ptlv = NULL;
	uint8 *pbuf = NULL;
	uint8 chan_count = 0;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Validate minimum required TLV length: MAC + band + count
	 * (tlv_data_len excludes i5_tlv_t header)
	 */
	if (tlv_data_len < (ETHER_ADDR_LEN + 2)) {
		WBD_ERROR("DFS chan info TLV too short: len[%u]\n", tlv_data_len);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	pmsg = (wbd_cmd_vndr_controller_dfs_chan_info_t*)data;

	ptlv = tlv_data;
	ptlv += sizeof(i5_tlv_t);

	eacopy(ptlv, &pmsg->mac);
	ptlv += ETHER_ADDR_LEN;

	pmsg->band = *ptlv++;

	chan_count = *ptlv++;

	if (chan_count == 0) {
		WBD_DEBUG("No channels in dfs chan info, exit \n");
		goto end;
	}

	/* Validate channel count bounds before allocation */
	if (chan_count > WBD_MAXCHANNEL) {
		WBD_WARNING("Channel count[%u] is more than expected[%u]\n", chan_count,
			WBD_MAXCHANNEL);
		chan_count = WBD_MAXCHANNEL;
	}

	/* Validate available data for channel array
	 * Note: tlv_data_len already excludes the i5_tlv_t header
	 * Structure: MAC[6] + band[1] + count[1] + channels[chan_count]
	 */
	if ((chan_count > 0) &&
		(tlv_data_len < (ETHER_ADDR_LEN + sizeof(pmsg->band) + 1 + chan_count))) {
		WBD_ERROR("DFS chan info TLV insufficient data: need[%u] have[%u]\n",
			(unsigned int)(ETHER_ADDR_LEN + sizeof(pmsg->band) + 1 + chan_count),
			tlv_data_len);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Allocate memory only after validation passes */
	pchan_info = (wbd_dfs_chan_info_t *)wbd_malloc(sizeof(wbd_dfs_chan_info_t), &ret);
	WBD_ASSERT();

	pchan_info->count = chan_count;
	pbuf = ptlv;

	for (i = 0; i < pchan_info->count; i++) {
		pchan_info->channel[i] = *pbuf++;
	}
	/* debugging purpose */
	WBD_DEBUG("Decode DFS chan info for count[%d] \n", pchan_info->count);
	for (i = 0; i < pchan_info->count; i++) {
		WBD_DEBUG("Decode DFS chan info: channel[%d] \n", pchan_info->channel[i]);
	}

	pmsg->chan_info = pchan_info;
end:
	/* Cleanup on error - but only if we failed after allocation */
	if (ret != WBDE_OK && pchan_info) {
		free(pchan_info);
		if (pmsg) {
			pmsg->chan_info = NULL;
		}
	}
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV : Strong Sta Reporting Policy Vendor Data to send */
void wbd_tlv_encode_vndr_strong_sta_policy(void* data,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	wbd_cmd_vndr_strong_sta_policy_config_t *cmd =
		(wbd_cmd_vndr_strong_sta_policy_config_t *)data;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	dll_t *policy_item_p = NULL;
	wbd_strong_sta_policy_ifr_entry_t *policy_data = NULL;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data + *tlv_data_len;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 1 byte for the num of radios included in this TLV */
	*pbuf = (unsigned char)cmd->entry_list.count;
	pbuf++;

	/* Travese Metric Reporting Policy Vendor Config List items */
	foreach_glist_item(policy_item_p, cmd->entry_list) {

		policy_data = (wbd_strong_sta_policy_ifr_entry_t *)policy_item_p;

		/* 6 bytes for Radio Interface MAC address */
		eacopy(policy_data->ifr_mac, pbuf);
		pbuf += MAC_ADDR_LEN;

		/* 4 bytes for data rate to measure STA is idle */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_idle_rate);

		/* 4 bytes for RSSI to measure STA is strong */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_rssi);

		/* 4 bytes for RSSI hysterisis */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.t_hysterisis);

		/* 4 bytes for Flags */
		pbuf += i5_cpy_host32_to_netbuf(pbuf, policy_data->vndr_policy.flags);
	}

	/* Fill the TLV Hdr now */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_VNDR_STRONG_STA_POLICY_TYPE;
	ptlv->length = htons(pbuf-pmem-sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len += pbuf-pmem;

end:
	WBD_EXIT();
	return;
}

/* Decode Vendor Specific TLV : Metric Reporting Policy Vendor Data on receive */
int wbd_tlv_decode_vndr_strong_sta_policy(void* data,
	unsigned char* tlv_data, unsigned int tlv_data_len, unsigned int *read)
{
	int ret = WBDE_TLV_ERROR, iter = 0;
	wbd_cmd_vndr_strong_sta_policy_config_t *cmd =
		(wbd_cmd_vndr_strong_sta_policy_config_t *)data;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	*read = 0;
	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_STRONG_STA_POLICY) {
		WBD_WARNING("tlv_data_len[%d] < Vendor Metric Policy Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_STRONG_STA_POLICY);
		goto end;
	}

	/* 1 byte for the num of radios included in this TLV */
	cmd->num_entries = (unsigned char)pValue[pos];
	pos++;

	if (cmd->num_entries <= 0) {
		ret = WBDE_OK;
		goto end;
	}

	if (tlv_data_len < (pos + (cmd->num_entries * (WBD_MAX_LEN_TLV_STRONG_STA_POLICY_ITEM)))) {
		WBD_INFO("tlv_data_len[%d] < Vendor Metric Policy Len[%d]\n",
			tlv_data_len,
			(pos + (cmd->num_entries * (WBD_MAX_LEN_TLV_STRONG_STA_POLICY_ITEM))));
		goto end;
	}

	for (iter = 0; iter < cmd->num_entries; iter++) {

		wbd_strong_sta_policy_ifr_entry_t new_policy_ifr;
		bzero(&new_policy_ifr, sizeof(new_policy_ifr));
		bzero(&(new_policy_ifr.vndr_policy), sizeof(new_policy_ifr.vndr_policy));

		/* 6 bytes for Radio Interface MAC address */
		eacopy(&pValue[pos], new_policy_ifr.ifr_mac);
		pos += MAC_ADDR_LEN;

		/* 4 bytes for data rate to measure STA is idle */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_idle_rate),
			&pValue[pos]);

		/* 4 bytes for rssi of STA */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_rssi),
			&pValue[pos]);

		/* 4 bytes for hysterisis */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.t_hysterisis),
			&pValue[pos]);

		/* 4 bytes for Flags */
		pos += i5_cpy_netbuf_to_host32(&(new_policy_ifr.vndr_policy.flags),
			&pValue[pos]);

		/* Add a Metric Policy item in a Metric Policy List */
		wbd_add_item_in_strong_sta_policylist(&new_policy_ifr, cmd, NULL);
	}
	*read = pos + sizeof(i5_tlv_t);
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV : EHT Capability Data to send */
int
wbd_tlv_encode_eht_capability(ieee1905_eht_caps_type *eht_caps, unsigned char *radio_mac,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem, *mcs_len;
	i5_tlv_t *ptlv;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(eht_caps, WBDE_INV_ARG);
	WBD_ASSERT_ARG(radio_mac, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data + *tlv_data_len;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for Radio Interface MAC address */
	eacopy(radio_mac, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* Reserve for mcs length */
	mcs_len = pbuf++;

	/* Add mcs map of 80MHz, 160MHz and 320 MHz */
	pbuf += i5_cpy_host32_to_netbuf(pbuf, eht_caps->BWle80MCSMap);

	if ((eht_caps->Caps & IEEE1905_AP_EHTCAP_160MHZ) &&
		(eht_caps->BW160MCSMap != WLC_EHT_MCS_MAP_MCS_NONE)) {
		pbuf += i5_cpy_host32_to_netbuf(pbuf, eht_caps->BW160MCSMap);
	}

	if ((eht_caps->Caps & IEEE1905_AP_EHTCAP_160MHZ) &&
		(eht_caps->BW320MCSMap != WLC_EHT_MCS_MAP_MCS_NONE)) {
		pbuf += i5_cpy_host32_to_netbuf(pbuf, eht_caps->BW320MCSMap);
	}

	/* Fill mcs length */
	*mcs_len = pbuf - mcs_len - 1;

	/* Add Max NSS and Caps */
	*pbuf++ = eht_caps->MaxNSS;
	*pbuf++ = eht_caps->Caps;

	/* Fill the TLV Hdr */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_EHT_CAPABILITY_TYPE;
	ptlv->length = htons(pbuf - pmem - sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len += pbuf - pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV : EHT Capability Data on receive */
int wbd_tlv_decode_eht_capability(unsigned char* tlv_data, unsigned int tlv_data_len,
	ieee1905_eht_caps_type *out_eht_caps, unsigned char *out_radio_mac)
{
	int ret = WBDE_TLV_ERROR;
	unsigned char *pValue, mcs_len;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_eht_caps, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_radio_mac, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if ((tlv_data_len < WBD_MIN_LEN_TLV_EHT_CAPABILITY) ||
		(tlv_data_len > WBD_MAX_LEN_TLV_EHT_CAPABILITY)) {
		WBD_ERROR("Unexpected EHT Capability tlv data len[%d], Min Len[%d] Max Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_EHT_CAPABILITY,
			WBD_MAX_LEN_TLV_EHT_CAPABILITY);
		goto end;
	}

	/* 6 bytes for Radio Interface MAC address */
	/* Based on Radio Mac and AL Mac find the interface in the device */
	eacopy(&pValue[pos], out_radio_mac);
	pos += MAC_ADDR_LEN;

	mcs_len = pValue[pos];
	pos++;

	/* Validate mcs and remaining tlv length against tlv data length */
	if ((tlv_data_len - (MAC_ADDR_LEN + 1)) != (mcs_len + 2)) {
		WBD_ERROR("Unexpected mcs len. Tlv data len[%d], mcs len[%d] and [%d] != [%d]\n",
			tlv_data_len, mcs_len, tlv_data_len - (MAC_ADDR_LEN + 1), mcs_len + 2);
		goto end;
	}

	out_eht_caps->MaxNSS = pValue[pos + mcs_len];
	out_eht_caps->Caps = pValue[pos + mcs_len + 1];

	/* Extract 20/40/80 MHz MCS Map */
	if (mcs_len >= 4) {
		pos += i5_cpy_netbuf_to_host32(&out_eht_caps->BWle80MCSMap, &pValue[pos]);
		mcs_len -= 4;
	}

	/* Extract 160 MHz MCS Map */
	if (mcs_len >= 4) {
		pos += i5_cpy_netbuf_to_host32(&out_eht_caps->BW160MCSMap, &pValue[pos]);
		mcs_len -= 4;
	}

	/* Extract 320 MHz MCS Map */
	if (mcs_len >= 4) {
		pos += i5_cpy_netbuf_to_host32(&out_eht_caps->BW320MCSMap, &pValue[pos]);
		mcs_len -= 4;
	}

	out_eht_caps->Valid = 1;

	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : AFC Request */
int
wbd_tlv_encode_afc_request(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	int ret = WBDE_OK, len = 0, afc_req_datalen = 0;
	wbd_cmd_afc_request_t *afc_request = (wbd_cmd_afc_request_t*)data;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Validate AFC Request Data */
	WBD_ASSERT_ARG(afc_request, WBDE_INV_ARG);
	WBD_ASSERT_ARG(afc_request->afc_req_data, WBDE_INV_ARG);
	afc_req_datalen = strlen(afc_request->afc_req_data);
	WBD_ASSERT_ARG(afc_req_datalen, WBDE_INV_ARG);

	/* Pointing to out data */
	ptlv = (i5_tlv_t*)tlv_data;
	ptlv->type = WBD_TLV_AFC_REQUEST_TYPE;
	ptlv->length = htons(afc_req_datalen);
	len += sizeof(i5_tlv_t);

	/* AFC Request Data Length Bytes */
	memcpy(&tlv_data[len], afc_request->afc_req_data, afc_req_datalen);
	len += afc_req_datalen;

	/* Update out data length */
	*tlv_data_len = len;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : AFC Request on recieve */
int
wbd_tlv_decode_afc_request(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK, pos = 0, afc_req_datalen = 0;
	unsigned char *pValue;
	wbd_cmd_afc_request_t *afc_request = (wbd_cmd_afc_request_t*)data;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	if (tlv_data_len < WBD_MIN_LEN_TLV_AFC_REQUEST) {
		WBD_WARNING("tlv_data_len[%d] < AFC REQUEST Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_AFC_REQUEST);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Initialize data pointer */
	pValue = tlv_data;

	/* Fetch AFC Request Data Length */
	afc_req_datalen = tlv_data_len;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	/* AFC Request Data Length Bytes */
	afc_request->afc_req_data = (char*)wbd_malloc(
		((sizeof(char) * afc_req_datalen) + 1), &ret); /* + 1 For '\0' */
	WBD_ASSERT();
	memcpy(afc_request->afc_req_data, &pValue[pos], afc_req_datalen);
	pos += afc_req_datalen;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : AFC Response */
int
wbd_tlv_encode_afc_response(void* data, unsigned char* tlv_data,
	unsigned int* tlv_data_len)
{
	int ret = WBDE_OK, len = 0, afc_resp_datalen = 0;
	wbd_cmd_afc_response_t *afc_response = (wbd_cmd_afc_response_t*)data;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Validate AFC Response Data */
	WBD_ASSERT_ARG(afc_response, WBDE_INV_ARG);
	WBD_ASSERT_ARG(afc_response->afc_resp_data, WBDE_INV_ARG);
	afc_resp_datalen = strlen(afc_response->afc_resp_data);
	WBD_ASSERT_ARG(afc_resp_datalen, WBDE_INV_ARG);

	/* Pointing to out data */
	ptlv = (i5_tlv_t*)tlv_data;
	ptlv->type = WBD_TLV_AFC_RESPONSE_TYPE;
	ptlv->length = htons(afc_resp_datalen);
	len += sizeof(i5_tlv_t);

	/* AFC Response Data Length Bytes */
	memcpy(&tlv_data[len], afc_response->afc_resp_data, afc_resp_datalen);
	len += afc_resp_datalen;

	/* Update out data length */
	*tlv_data_len = len;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : AFC Response on recieve */
int
wbd_tlv_decode_afc_response(void* data, unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_OK, pos = 0, afc_resp_datalen = 0;
	unsigned char *pValue;
	wbd_cmd_afc_response_t *afc_response = (wbd_cmd_afc_response_t*)data;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);

	if (tlv_data_len < WBD_MIN_LEN_TLV_AFC_RESPONSE) {
		WBD_WARNING("tlv_data_len[%d] < AFC RESPONSE Min Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_AFC_RESPONSE);
		ret = WBDE_TLV_ERROR;
		goto end;
	}

	/* Initialize data pointer */
	pValue = tlv_data;

	/* Fetch AFC Response Data Length */
	afc_resp_datalen = tlv_data_len;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	/* AFC Response Data Length Bytes */
	afc_response->afc_resp_data = (char*)wbd_malloc(
		((sizeof(char) * afc_resp_datalen) + 1), &ret); /* + 1 For '\0' */
	WBD_ASSERT();
	memcpy(afc_response->afc_resp_data, &pValue[pos], afc_resp_datalen);
	pos += afc_resp_datalen;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV : Operating Chanspec Data to send */
int
wbd_tlv_encode_operating_chanspec(unsigned short oper_chspec, unsigned char *radio_mac,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(oper_chspec, WBDE_INV_ARG);
	WBD_ASSERT_ARG(radio_mac, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data + *tlv_data_len;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 6 bytes for Radio Interface MAC address */
	eacopy(radio_mac, pbuf);
	pbuf += MAC_ADDR_LEN;

	/* 2 bytes for Operating Chanspec */
	pbuf += i5_cpy_host16_to_netbuf(pbuf, oper_chspec);

	/* Fill the TLV Hdr */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_OPERATING_CHANSPEC_TYPE;
	ptlv->length = htons(pbuf - pmem - sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len += pbuf - pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV : Operating Chanspec Data on receive */
int wbd_tlv_decode_operating_chanspec(unsigned char* tlv_data, unsigned int tlv_data_len,
	unsigned short *out_oper_chspec, unsigned char *out_radio_mac)
{
	int ret = WBDE_TLV_ERROR;
	unsigned char *pValue;
	unsigned short pos = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_oper_chspec, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_radio_mac, WBDE_INV_ARG);

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pValue += sizeof(i5_tlv_t);

	if (tlv_data_len != WBD_LEN_TLV_OPERATING_CHANSPEC) {
		WBD_ERROR("Unexpected Operating Chanspec tlv data len[%d], Min Len[%d]\n",
			tlv_data_len, WBD_LEN_TLV_OPERATING_CHANSPEC);
		goto end;
	}

	/* 6 bytes for Radio Interface MAC address */
	eacopy(&pValue[pos], out_radio_mac);
	pos += MAC_ADDR_LEN;

	/* 2 bytes for Operating Chanspec */
	pos += i5_cpy_netbuf_to_host16(out_oper_chspec, &pValue[pos]);

	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : Generic Request Vendor TLV */
int wbd_tlv_encode_vndr_gen_req(wbd_tlv_vndr_gen_req_types_t in_gen_req_type,
	unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_TLV_ERROR;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	/* 2 bytes for Request Type */
	pbuf += i5_cpy_host16_to_netbuf(pbuf, (unsigned short)in_gen_req_type);

	/* Fill the TLV Hdr */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_VNDR_GEN_REQ_TYPE;
	ptlv->length = htons(pbuf - pmem - sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len += pbuf - pmem;

	/* Encode Success */
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Generic Request Vendor TLV */
int wbd_tlv_decode_vndr_gen_req(wbd_tlv_vndr_gen_req_types_t *out_gen_req_type,
	unsigned char* tlv_data, unsigned int tlv_data_len)
{
	int ret = WBDE_TLV_ERROR, pos = 0;
	unsigned char *pValue;
	unsigned short gen_req_type = 0;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_gen_req_type, WBDE_INV_ARG);

	if (tlv_data_len < WBD_MIN_LEN_TLV_VNDR_GEN_REQ) {
		WBD_WARNING("tlv_data_len[%d] < Generic Request TLV Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_VNDR_GEN_REQ);
		goto end;
	}

	/* Initialize data pointer */
	pValue = tlv_data;

	/* bytes skiped for TLV Hdr size */
	pValue += sizeof(i5_tlv_t);

	/* 2 bytes for Request Type */
	pos += i5_cpy_netbuf_to_host16(&gen_req_type, &pValue[pos]);
	*out_gen_req_type = (wbd_tlv_vndr_gen_req_types_t)gen_req_type;

	/* Decode Success */
	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}

/* Encode Vendor Specific TLV for Message : Device Capabilities TLV */
int wbd_tlv_encode_vndr_device_capabilities(unsigned char* tlv_data, unsigned int* tlv_data_len)
{
	int ret = WBDE_OK;
	unsigned char *pbuf, *pmem;
	i5_tlv_t *ptlv;
	uint8 cap = 0;
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	if (I5_DEV_HAS_MASTER_KEY(self_device)) {
		cap |= WBD_TLV_DEVICE_CAPS_HAS_MASTER_KEY;
		WBD_INFO("Self Device["MACF"] has Master Key\n",
			ETHERP_TO_MACF(self_device->DeviceId));
	} else {
		WBD_INFO("Self Device["MACF"] does not have Master Key\n",
			ETHERP_TO_MACF(self_device->DeviceId));
	}
	pbuf[0] = cap;
	pbuf++;

	/* Fill the TLV Hdr */
	ptlv = (i5_tlv_t *)pmem;
	ptlv->type = WBD_TLV_DEVICE_CAPABILITIES_TYPE;
	ptlv->length = htons(pbuf - pmem - sizeof(i5_tlv_t));

	/* Update out data length */
	*tlv_data_len += pbuf - pmem;

end:
	WBD_EXIT();
	return ret;
}

/* Decode Vendor Specific TLV for Message : Device Capabilities TLV */
int wbd_tlv_decode_vndr_device_capabilities(unsigned char *neighbor_al_mac, unsigned char* tlv_data,
	unsigned int tlv_data_len)
{
	int ret = WBDE_TLV_ERROR;
	unsigned char *pbuf, *pmem;
	uint8 cap = 0;
	i5_dm_device_type *nbr_device;
	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(tlv_data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(tlv_data_len, WBDE_INV_ARG);

	nbr_device = i5DmDeviceFind(neighbor_al_mac);
	if (!nbr_device) {
		WBD_ERROR("Failed to find neighbor device["MACF"]\n",
			ETHERP_TO_MACF(neighbor_al_mac));
		goto end;
	}

	/* Pointing to out data */
	pmem = tlv_data;

	/* bytes skiped for TLV Hdr size, fill the TLV Hdr in the end */
	pbuf = pmem + sizeof(i5_tlv_t);

	if (tlv_data_len < WBD_MIN_LEN_TLV_DEVICE_CAPABILITIES) {
		WBD_WARNING("tlv_data_len[%d] < Device Capabilities TLV Len[%d]\n",
			tlv_data_len, WBD_MIN_LEN_TLV_DEVICE_CAPABILITIES);
		goto end;
	}

	/* 1 byte for Device Capabilities */
	cap = pbuf[0];
	pbuf++;
	if (cap & WBD_TLV_DEVICE_CAPS_HAS_MASTER_KEY) {
		nbr_device->dev_flags |= I5_DEV_FLAG_HAS_MASTER_KEY;
		WBD_INFO("Neighbor Device["MACF"] has Master Key\n",
			ETHERP_TO_MACF(neighbor_al_mac));
	} else {
		nbr_device->dev_flags &= ~I5_DEV_FLAG_HAS_MASTER_KEY;
		WBD_INFO("Neighbor Device["MACF"] does not have Master Key\n",
			ETHERP_TO_MACF(neighbor_al_mac));
	}

	ret = WBDE_OK;

end:
	WBD_EXIT();
	return ret;
}
