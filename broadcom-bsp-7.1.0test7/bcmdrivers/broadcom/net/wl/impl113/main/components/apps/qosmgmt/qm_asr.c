/*
 * QoS Management - ASR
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: $
 */

#include "qm_asr.h"
#include "qm_llapi_cmn.h"

static int qosmgmt_asr_entry_delete(qosmgmt_t *qosmgmt, const uint8 *da);

/* As per ASR spec, min allocation rate is in unit of 16Kbps */
#define ASR_RATE_PER_UNIT 16u

static const char ac_names[AC_COUNT][6] = {"AC_BE", "AC_BK", "AC_VI", "AC_VO"};
const uint8 ac2tid[AC_COUNT][2] = {{0, 3}, {1, 2}, {4, 5}, {6, 7}};

void
qosmgmt_asr_ie(char *ifname, bool add)
{
	vndr_ie_setbuf_t *ie_setbuf;
	char ioctl_buf[WLC_IOCTL_SMLEN];
	uint32 flag = VNDR_IE_BEACON_FLAG | VNDR_IE_PRBRSP_FLAG;
	int buflen;
	vndr_ie_info_t *ieinfo;
	int ret;

	bzero(ioctl_buf, sizeof(ioctl_buf));
	strncpy(ioctl_buf, "vndr_ie", sizeof(ioctl_buf));
	ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
	buflen = strlen(ioctl_buf) + 1;

	ie_setbuf = (vndr_ie_setbuf_t *)(ioctl_buf + buflen);
	if (add) {
		strncpy(ie_setbuf->cmd, "add", VNDR_IE_CMD_LEN);
	} else {
		strncpy(ie_setbuf->cmd, "del", VNDR_IE_CMD_LEN);
	}

	/* Buffer contains only 1 IE */
	ie_setbuf->vndr_ie_buffer.iecount = htod32(1);

	ieinfo = (vndr_ie_info_t *)&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0];
	ieinfo->pktflag = flag;

	/* Apple OUI */
	ieinfo->vndr_ie_data.oui[0] = 0x00;
	ieinfo->vndr_ie_data.oui[1] = 0x17;
	ieinfo->vndr_ie_data.oui[2] = 0xf2;

	ieinfo->vndr_ie_data.data[0] = 0x0d; /* ASR info */
	ieinfo->vndr_ie_data.data[1] = 0x01; /* Bit 0 indicates AP is ASR capable */
	ieinfo->vndr_ie_data.len = 5;
	ieinfo->vndr_ie_data.id = DOT11_MNG_VS_ID;

	ret = wl_ioctl(ifname, WLC_SET_VAR, ioctl_buf, WLC_IOCTL_SMLEN);
	if (ret < 0) {
		QOSMGMT_ERROR("Error: Failed to add ASR IE for interface: %s\n", ifname);
	} else {
		QOSMGMT_TRACE("Success: %s ASR IE for interface: %s\n",
			add ? "Added": "Deleted", ifname);
	}

}

int
qosmgmt_asr_ll_iovar_clear_sta(char *ifname, const uint8 *sa)
{
	uint16 buflen, buflen_start, cmd_len;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	int ret;
	char ioctl_buf[WLC_IOCTL_MEDLEN];
	ll_api_srcid_t src_id;

	bzero(ioctl_buf, sizeof(ioctl_buf));
	strncpy(ioctl_buf, "lsa", sizeof(ioctl_buf));
	ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
	cmd_len = strlen(ioctl_buf) + 1;
	iov_buf = (bcm_iov_buf_t *)(ioctl_buf + cmd_len);

	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = WL_LSA_CMD_LSA_DEL;
	pxtlv = (uint8 *)&iov_buf->data[0];

	buflen = buflen_start = WLC_IOCTL_MEDLEN - cmd_len - sizeof(bcm_iov_buf_t);

	/* STA MAC Address */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
		ETHER_ADDR_LEN, sa, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	src_id = LL_API_ASR;
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
		WL_LSA_XTLV_SRCID, sizeof(src_id),
		(const uint8 *)&src_id, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	iov_buf->len = buflen_start - buflen;
	ret = wl_ioctl(ifname, WLC_SET_VAR, ioctl_buf, WLC_IOCTL_MEDLEN);
	if (ret < 0) {
		QOSMGMT_ERROR("Error: Failed in LSA IOVAR on interface: %s\n", ifname);
		return BCME_ERROR;
	} else {
		QOSMGMT_INFO("Success: LSA IOVAR on interface: %s\n", ifname);
	}

	return BCME_OK;
fail:
	QOSMGMT_ERROR("Error: TLV packing of IOVAR param error.\n");
	return BCME_ERROR;

}

static int
qosmgmt_asr_apply_llapi(qosmgmt_t *qosmgmt, char *ifname, const uint8 *sa, int ac,
	qos_asr_sched_param_t *ac_param, ll_api_dir_t dir, int *llapi_del_count)
{
	uint32 min_trig_interval = ac_param->min_trig_interval;
	uint32 max_trig_interval = ac_param->max_trig_interval;
	uint32 mean_datarate = ac_param->min_alloc_rate * ASR_RATE_PER_UNIT;
	qm_lsa_api_params_t lsa_api_params;
	int ret = BCME_OK;
	int j;

	QOSMGMT_INFO("%s: min_trig_interval:%d, max_trig_interval:%d, "
		"mean_datarate:%d\n", ac_names[ac], min_trig_interval,
		max_trig_interval, mean_datarate);

	bzero(&lsa_api_params, sizeof(lsa_api_params));

	eacopy(sa, lsa_api_params.ea.octet);
	lsa_api_params.dir = dir;
	lsa_api_params.min_servintrvl = min_trig_interval;
	lsa_api_params.max_servintrvl = max_trig_interval;
	lsa_api_params.mean_datarate = mean_datarate;
	lsa_api_params.src_id = LL_API_ASR;
	lsa_api_params.force = FALSE;

	if (min_trig_interval || max_trig_interval || mean_datarate)
	{
		/* Add command.
		 * Improper param checks.
		 * 1. mean_datarate/dataRate can't be zero.
		 * 2. Both max and min intervals can't be zero.
		 * 3. if non-zero max_trig_interval, it can't be less than min value
		 */
		if (mean_datarate == 0)
		{
			QOSMGMT_ERROR("mean_datarate or dataRate can't be zero\n");
			return BCME_ERROR;
		}
		if (max_trig_interval == 0 && min_trig_interval == 0)
		{
			QOSMGMT_ERROR("Both min and max trig intervals can't be zero\n");
			return BCME_ERROR;
		}
		if (max_trig_interval != 0 && max_trig_interval < min_trig_interval)
		{
			QOSMGMT_ERROR("Trig interval max(%d). Less than min(%d)\n",
				max_trig_interval, min_trig_interval);
			return BCME_ERROR;
		}
		if (max_trig_interval == 0)
		{
			max_trig_interval = min_trig_interval;
		}
		if (min_trig_interval == 0)
		{
			min_trig_interval = max_trig_interval;
		}

		QOSMGMT_INFO("Send LL %s ADD command to ifname: %s TIDs: %d %d\n",
			(dir == LSA_DL) ? "DL" : "UL", ifname, ac2tid[ac][0], ac2tid[ac][1]);

		lsa_api_params.min_servintrvl = min_trig_interval;
		lsa_api_params.max_servintrvl = max_trig_interval;
		lsa_api_params.mean_datarate = mean_datarate;

		for (j = 0; j < 2; j++)  /* For two TID per AC */
		{
			lsa_api_params.tid = ac2tid[ac][j];

			ret = qosmgmt_apply_llparams(qosmgmt, WL_LSA_CMD_LSA_ADD, &lsa_api_params);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
	} else {

		QOSMGMT_INFO("Send LL %s DEL command to ifname: %s TIDs: %d %d\n",
			(dir == LSA_DL) ? "DL" : "UL", ifname, ac2tid[ac][0], ac2tid[ac][1]);

		/* All param zeros. Delete command */
		if (llapi_del_count) {
			(*llapi_del_count)++;
		}

		for (j = 0; j < 2; j++)  /* For two TID per AC */
		{
			lsa_api_params.tid = ac2tid[ac][j];

			ret = qosmgmt_apply_llparams(qosmgmt, WL_LSA_CMD_LSA_DEL, &lsa_api_params);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
	}

	return BCME_OK;

fail:
	QOSMGMT_ERROR("ret: %d\n", ret);
	return BCME_ERROR;
}

static int
qosmgmt_process_asr_req(qosmgmt_t *qosmgmt, char *ifname, uint8 *data,
	const uint8 *sa, int num_ac_param)
{
	int ac;
	char macstr[ETHER_ADDR_STR_LEN];
	qos_asr_sched_param_t *ac_param;
	qm_sta_entry_t *sta_e;
	int llapi_del_count = 0;
	uint8 *params = NULL;

	ether_etoa(sa, macstr);
	QOSMGMT_INFO("ASR req params from %s, num_ac_param: %d ifname: %s\n",
		macstr, num_ac_param, ifname);

	sta_e = qosmgmt_get_sta_entry(sa, ifname, TRUE);
	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory\n");
		return BCME_NOMEM;
	}

	/* if num_ac_param is 1 than we have only AC_VO param and index i should be 3
	 * if num_ac_param is 2 than we have params for AC_VI and AC_VO. Index i should
	 * point to AC_VI and for loop will consider AC_VI and AC_VO.
	 * So on ...
	 */
	 /* applying DL LLAPI and then UL LLAPI to optimize utxd usage in fw */
	for (ac = AC_COUNT - num_ac_param, params = data; ac < AC_COUNT; ac++)
	{
		ac_param = (qos_asr_sched_param_t *)params;
		params += sizeof(qos_asr_sched_param_t);

		qosmgmt_asr_apply_llapi(qosmgmt, sta_e->ifname, sta_e->ea.octet, ac, ac_param,
			LSA_DL, &llapi_del_count);
	}

	for (ac = AC_COUNT - num_ac_param, params = data; ac < AC_COUNT; ac++)
	{
		ac_param = (qos_asr_sched_param_t *) params;
		params += sizeof(qos_asr_sched_param_t);

		qosmgmt_asr_apply_llapi(qosmgmt, sta_e->ifname, sta_e->ea.octet, ac, ac_param,
			LSA_UL, NULL);
	}

	if (llapi_del_count == num_ac_param) {
		/* All AC params are zero in the request. Delete station entry from the sta list */
		qosmgmt_asr_entry_delete(qosmgmt, sa);
		return BCME_OK;
	}

	if (ASR_ENAB(sta_e->sta_cap)) {
		/* Station is already ASR capable */
	} else {
		sta_e->sta_cap |= WL_QOSMGMT_ASR;
		qm_sta_list.asr_sta_count++;
	}

	/* Based on router qosmgmt cap add a MSCS entry */
	qosmgmt_mscs_external_add(qosmgmt, sta_e, WL_QOSMGMT_ASR_AUTO_MSCS);

	return BCME_OK;
}

int
qosmgmt_process_asr_ie(qosmgmt_t *qosmgmt, char *ifname, uint8 *data, int len, const uint8 *sa)
{
	qos_asr_ie_t *asr_ie = (qos_asr_ie_t *) data;
	qos_asr_sub_type_cap_data_t *asr_cap;
	char macstr[ETHER_ADDR_STR_LEN];
	int num_ac_param;

	ether_etoa(sa, macstr);
	if (asr_ie->type != 0x0D)
	{
		QOSMGMT_ERROR("ASR type: 0x%x. Allowed type is 0xD \n", asr_ie->type);
		return BCME_ERROR;
	}

	if (asr_ie->version != 1)
	{
		QOSMGMT_ERROR("ASR version: %d. Supported version is 1\n", asr_ie->version);
		return BCME_ERROR;
	}

	switch (asr_ie->sub_type) {
		case QOS_ASR_SUBTYPE_CAP:
			asr_cap = (qos_asr_sub_type_cap_data_t *)asr_ie->data;
			QOSMGMT_INFO("ASR STA: %s cap: 0x%x\n", macstr, asr_cap->cap);
			break;
		case QOS_ASR_SUBTYPE_REQUEST:
			QOSMGMT_INFO("ASR process request from STA: %s\n", macstr);
			num_ac_param = asr_ie->length / sizeof(qos_asr_sched_param_t);
			if (AC_COUNT < num_ac_param) {
				QOSMGMT_ERROR("ASR len: %u OOB, num_ac_param %u\n",
					asr_ie->length, num_ac_param);
				return BCME_ERROR;
			}
			qosmgmt_process_asr_req(qosmgmt, ifname, asr_ie->data, sa, num_ac_param);
			break;

		case QOS_ASR_SUBTYPE_MEASUREMENT_REPORT:
			break;

		default:
			QOSMGMT_ERROR("ASR sub type: %d undefined\n", asr_ie->sub_type);
			break;

	}

	return BCME_OK;
}

void
qosmgmt_clear_all_asr_entries()
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;

	if (qm_sta_list.asr_sta_count == 0) {
		/* Nothing to clear */
		return;
	}

	/* Delete all LSA IOVAR entries created by this app. */
	QOSMGMT_INFO("Delete all ASR IOVAR entries\n");

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (ASR_ENAB(sta_e->sta_cap)) {
				qosmgmt_asr_ll_iovar_clear_sta(sta_e->ifname, sta_e->ea.octet);
				qm_sta_list.asr_sta_count--;

				/* clear ASR cap */
				sta_e->sta_cap &= (~WL_QOSMGMT_ASR);
			}

			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}

	if (qm_sta_list.asr_sta_count != 0) {
		QOSMGMT_ERROR("ASR Station list is corrupted\n");
		ASSERT(0);
	}
}

static int
qosmgmt_asr_entry_delete(qosmgmt_t *qosmgmt, const uint8 *da)
{
	int ret = BCME_OK;
	qm_sta_entry_t *sta_e;
	char macstr[ETHER_ADDR_STR_LEN];

	ether_etoa(da, macstr);

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (sta_e == NULL) {
		/* No entry for this station */
		QOSMGMT_INFO("No entry for STA: %s\n", macstr);
		return BCME_OK;
	}

	if (!ASR_ENAB(sta_e->sta_cap)) {
		QOSMGMT_INFO("STA : %s is not ASR capable\n", macstr);
		return BCME_OK;
	}

	/* Delete LSA IOVAR entry */
	qosmgmt_asr_ll_iovar_clear_sta(sta_e->ifname, sta_e->ea.octet);

	/* clear ASR cap */
	sta_e->sta_cap &= (~WL_QOSMGMT_ASR);

	if (MSCS_ENAB(sta_e->sta_cap)) {
		qosmgmt_mscs_external_del(qosmgmt, sta_e, WL_QOSMGMT_ASR_AUTO_MSCS);
	}

	/* Free station entry if sta_cap is zero */
	qosmgmt_free_sta_entry(sta_e->ea.octet);

	qm_sta_list.asr_sta_count--;
	return ret;
}
