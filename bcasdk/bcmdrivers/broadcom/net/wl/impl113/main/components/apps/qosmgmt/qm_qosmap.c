/*
 * QoS Management - Qosmap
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

#include <signal.h>
#include <getopt.h>
#include <ethernet.h>
#include <bcmeth.h>
#include <bcmevent.h>
#include <802.11.h>
#include <bcmiov.h>

#include "qm_utils.h"
#include "qm_qosmap.h"

#define COMMAND_LEN 128

static int
qosmgmt_del_qosmap_af_stalist(qosmgmt_t *qosmgmt, char *ifname)
{
	actframe_entry_t *af_entry = NULL;
	actframe_entry_t *af_entry_next = NULL;

	af_entry = qosmgmt->head;
	while (af_entry) {
		af_entry_next = af_entry->next;
		if ((af_entry->type == QOSMGMT_QOSMAP) &&
			(strncmp(af_entry->ifname, ifname, IFNAMSIZ) == 0)) {
			/* delete this entry */
			qosmgmt_delete_actframe_entry(qosmgmt, ifname,
				(char *)&af_entry->stamac, af_entry->type);
		}
		af_entry = af_entry_next;
	}

	return BCME_OK;
}

static int
qosmgmt_add_sta_cap_qosmap(char *ifname, const uint8 *stamac)
{
#ifdef NOT_YET
	qm_sta_entry_t *sta_e;

	sta_e = qosmgmt_get_sta_entry(stamac, ifname, TRUE);

	if (sta_e == NULL) {
		QOSMGMT_ERROR("Out of memory.\n");
		return BCME_NOMEM;
	}

	sta_e->sta_cap |= WL_QOSMGMT_QOSMAP;
#endif /* NOT_YET */
	return BCME_OK;
}

static int
qosmgmt_alloc_qosmap_af_stalist(qosmgmt_t *qosmgmt, char *ifname)
{
	int ret = BCME_OK;
	bcm_iov_buf_t *iov_buf = NULL;
	bcm_iov_buf_t *p_resp = NULL;
	uint8 *pxtlv = NULL;
	uint16 buflen = 0, buflen_start = 0;
	uint16 iovlen = 0;
	uint8 stacap = 0;
	uint8 *iov_resp = NULL;
	int sbuflen;
	int hdr_size;
	int sta_cnt = 0;

	iov_buf = (bcm_iov_buf_t *)MALLOCZ(WLC_IOCTL_MEDLEN);
	if (iov_buf == NULL) {
		return BCME_NOMEM;
	}
	iov_resp = (uint8 *)MALLOCZ(WLC_IOCTL_MAXLEN);
	if (iov_resp == NULL) {
		ret = BCME_NOMEM;
		goto fail;
	}

	/* fill header */
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = WL_QOSMGMT_CMD_STALIST;

	pxtlv = (uint8 *)&iov_buf->data[0];
	buflen = buflen_start = WLC_IOCTL_MEDLEN - sizeof(bcm_iov_buf_t);

	stacap = WL_STACAP_ID_QOSMAP;
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_QOSMGMT_XTLV_STACAP,
			sizeof(stacap), &stacap, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}
	iov_buf->len = buflen_start - buflen;
	iovlen = sizeof(bcm_iov_buf_t) + iov_buf->len;

	ret = wl_iovar_getbuf(ifname, "qosmgmt", iov_buf, iovlen, iov_resp, WLC_IOCTL_MAXLEN);
	if (ret != BCME_OK) {
		goto fail;
	}

	p_resp = (bcm_iov_buf_t *)iov_resp;
	if (p_resp->id != WL_QOSMGMT_CMD_STALIST) {
		goto fail;
	}

	pxtlv = (uint8 *)p_resp->data;
	sbuflen = p_resp->len;
	hdr_size = BCM_XTLV_HDR_SIZE_EX(BCM_XTLV_OPTION_ALIGN32);

	while (sbuflen >= hdr_size) {
		uint16 type, len;
		int size;
		const bcm_xtlv_t *ptlv;
		const uint8 *data;

		ptlv = (const bcm_xtlv_t *)pxtlv;

		bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);
		size = bcm_xtlv_size_for_data(len, BCM_XTLV_OPTION_ALIGN32);

		sbuflen -= size;
		if (sbuflen < 0) /* check for buffer overrun */
			break;

		/* add qosmgmt sta */
		sta_cnt++;
		if (!qosmgmt_add_actframe_entry(qosmgmt, ifname, &data[0], QOSMGMT_QOSMAP)) {
			QOSMGMT_ERROR("No memory\n");
			ret = BCME_NOMEM;
			goto fail;
		}
		qosmgmt_add_sta_cap_qosmap(ifname, &data[0]);

		pxtlv += size;
	}

	if (sta_cnt == 0) {
		ret = BCME_ERROR;
	}

fail:
	if (iov_buf) {
		MFREE(iov_buf);
	}
	if (iov_resp) {
		MFREE(iov_resp);
	}
	return ret;
}

static int
qosmgmt_update_qosmap_actframe(qosmgmt_t *qosmgmt, char *ifname, bcm_tlv_t *qosmap_ie, int ie_len)
{
	actframe_entry_t *af_entry = NULL;
	char *ioctl_buf = NULL;
	uint16 avail_len = 0;
	uint16 used_len = 0;
	wl_af_params_t *af_params;
	wl_action_frame_t *action_frame;
	dot11_action_frmhdr_t *fd_action_frame;
	int ret = BCME_OK;

	if (qosmgmt == NULL || qosmgmt->head == NULL) {
		QOSMGMT_ERROR("Error: qosmgmt or qosmgmt->head is NULL\n");
		return ret;
	}
	if ((qosmap_ie == NULL) ||
		(ie_len < QOS_MAP_FIXED_LENGTH) || ((ie_len % 2) != 0)) {
		QOSMGMT_ERROR("Error: invalid qosmapie recvd, len %d\n", ie_len);
		return BCME_ERROR;
	}
	if (qosmap_ie->len + 2 > ie_len) {
		QOSMGMT_ERROR("Error: invalid qosmapie recvd, len %d:%d\n",
			ie_len, qosmap_ie->len);
		return BCME_ERROR;
	}

	/* 9.6.3.6 QoS Map Configure frame format */
	qosmgmt_hexdump_ascii("QosMap ie", (char *)qosmap_ie, ie_len);

	af_entry = qosmgmt->head;
	while (af_entry) {
		if ((strncmp(ifname, af_entry->ifname, IFNAMSIZ) != 0) ||
			(af_entry->type != QOSMGMT_QOSMAP)) {
			af_entry = af_entry->next;
			continue;
		}

		ioctl_buf = (char *)af_entry->actframe_buf;
		avail_len = af_entry->actframe_buflen;

		if (avail_len < strlen("actframe") + 1) {
			af_entry = af_entry->next;
			continue;
		}
		strlcpy(ioctl_buf, "actframe", avail_len);
		used_len = strlen(ioctl_buf) + 1;
		avail_len -= strlen(ioctl_buf) + 1;

		if (avail_len < OFFSETOF(wl_af_params_t, action_frame)) {
			af_entry = af_entry->next;
			continue;
		}
		af_params = (wl_af_params_t *)(ioctl_buf + used_len);
		avail_len -= OFFSETOF(wl_af_params_t, action_frame);

		if (avail_len < OFFSETOF(wl_action_frame_t, data)) {
			af_entry = af_entry->next;
			continue;
		}
		action_frame = (wl_action_frame_t *)&af_params->action_frame;
		avail_len -= OFFSETOF(wl_action_frame_t, data);

		af_params->channel = 0;
		af_params->dwell_time = htod32(-1);

		if (avail_len < OFFSETOF(dot11_action_frmhdr_t, data)) {
			af_entry = af_entry->next;
			continue;
		}
		fd_action_frame = (dot11_action_frmhdr_t *)&action_frame->data[0];
		fd_action_frame->category = DOT11_ACTION_CAT_QOS;
		fd_action_frame->action = DOT11_QOS_ACTION_QOS_MAP;
		avail_len -= OFFSETOF(dot11_action_frmhdr_t, data);

		if (avail_len < ie_len) {
			af_entry = af_entry->next;
			continue;
		}
		ret = memcpy_s(fd_action_frame->data, avail_len, qosmap_ie, ie_len);
		if (ret != BCME_OK) {
			af_entry = af_entry->next;
			continue;
		}

		action_frame->len = htod16(DOT11_ACTION_FRMHDR_LEN + ie_len);

		eacopy(af_entry->stamac.octet, action_frame->da.octet);
		action_frame->packetId = af_entry->packetId;

		af_entry = af_entry->next;
	}

	return ret;
}

static int
qosmgmt_send_qosmap_actframe(qosmgmt_t *qosmgmt, char *ifname)
{
	actframe_entry_t *af_entry = NULL;

	af_entry = qosmgmt->head;
	while (af_entry) {
		if ((strncmp(ifname, af_entry->ifname, IFNAMSIZ) == 0) &&
			(af_entry->type == QOSMGMT_QOSMAP)) {
			qosmgmt_send_actionframe_entry(qosmgmt, af_entry);
		}
		af_entry = af_entry->next;
	}

	return BCME_OK;
}

int
qosmgmt_send_qosmap_all(qosmgmt_t *qosmgmt, char *if_name, bcm_tlv_t *qosmap_ie, int ie_len)
{
	char command[COMMAND_LEN];
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	int ret = BCME_ERROR;

	qosmgmt_get_iflist(buffer, sizeof(buffer));

	/* validate ifname */
	foreach(ifname, buffer, next) {
		if (strncmp(ifname, if_name, IFNAMSIZ) == 0) {
			ret = BCME_OK;
			break;
		}
	}
	if (ret != BCME_OK) {
		goto exit;
	}

	/* stop and delete any pending QOSMAP actframe */
	qosmgmt_del_qosmap_af_stalist(qosmgmt, ifname);

	/* find and allocate list of QOSMAP stas */
	ret = qosmgmt_alloc_qosmap_af_stalist(qosmgmt, ifname);
	if (ret == BCME_ERROR) {
		/* don't send qosmap action frame with no STA associated */
		goto exit;
	}

	/* update QOSMAP actionframe buffer for each sta */
	qosmgmt_update_qosmap_actframe(qosmgmt, ifname, qosmap_ie, ie_len);

#ifdef NOT_USED
	/* dump all sta in the list of type Qosmap */
	qosmgmt_dump_actframe_list(qosmgmt, ifname, QOSMGMT_QOSMAP);
#endif /* NOT_USED */

	/* transmit QOSMAP actframe */
	qosmgmt_send_qosmap_actframe(qosmgmt, ifname);

	if (COMMAND_VALID("fc") == TRUE) {
		/* Evict all existing flows of the interface */
		snprintf(command, COMMAND_LEN, "fc flush --if %s &> /dev/null\n", ifname);
		SYSTEM_CALL(command);
	} else if (DIRECTORY_VALID("/proc/driver/fpi_blog")) {
		/* flush all FPI flows */
		snprintf(command, COMMAND_LEN, "echo 1 > /proc/driver/fpi_blog/flush");
		SYSTEM_CALL(command);
	} else if (DIRECTORY_VALID("/proc/driver/flowmgr")) {
		/* Manual deletion all flows associated with specific interface,
		   set to the default mode (2) for now.
		 */
		snprintf(command, COMMAND_LEN,
				"echo flow_flushinf %s 2 > /proc/driver/flowmgr/cmd",
				ifname);
		QOSMGMT_INFO("Sending command %s\n", command);
		SYSTEM_CALL(command);
	}

exit:
	return ret;
}

int
qosmgmt_qosmap_entry_delete(const uint8 *da)
{
	qm_sta_entry_t *sta_e;
	char macstr[ETHER_ADDR_STR_LEN];

	ether_etoa(da, macstr);

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);

	if (sta_e == NULL) {
		/* No entry for this station */
		QOSMGMT_INFO("No entry for STA: %s\n", macstr);
		return BCME_OK;
	}

	if (!QOSMAP_ENAB(sta_e->sta_cap)) {
		QOSMGMT_INFO("STA : %s is not QOSMAP capable\n", macstr);
		return BCME_OK;
	}

	/* clear QOSMAP cap */
	sta_e->sta_cap &= (~WL_QOSMGMT_QOSMAP);

	/* Free station entry if sta_cap is zero */
	qosmgmt_free_sta_entry(sta_e->ea.octet);

	return BCME_OK;
}

void
qosmgmt_clear_all_qosmap_entries()
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			if (QOSMAP_ENAB(sta_e->sta_cap)) {
				/* clear QOSMAP cap */
				sta_e->sta_cap &= (~WL_QOSMGMT_QOSMAP);
			}
			/* Free station entry if sta_cap is zero */
			sta_ll = qosmgmt_free_sta_entry(sta_ll->ea.octet);
		}
	}
}
