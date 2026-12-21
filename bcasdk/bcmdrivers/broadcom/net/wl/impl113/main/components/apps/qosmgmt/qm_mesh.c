/*
 * QoS Management - QOSMGMT support for EASY Mesh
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
 * $Id: qm_mesh.c $
 */

#include <fcntl.h>
#include <sys/stat.h>

#include <bcmparams.h>
#include <bcmiov.h>
#include <dscp_policy.h>
#include "qm_utils.h"
#include "qm_mesh.h"
#include "qm_mscs.h"
#include "qm_scs.h"
#include "qm_llapi_cmn.h"
#include "qm_mesh_utils.h"
#include "qm_dscp.h"
#include "qm_reload.h"

#include "wbd_qmd_shared.h"

int
qosmgmt_appevent_socket_init(qosmgmt_t *qosmgmt)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int event_socket = -1;

	/* open loopback socket to communicate with EAPD */
	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(APPEVENTD_WKSP_QOSMGMT_UDP_SPORT);

	if ((event_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		QOSMGMT_ERROR("Unable to create loopback socket\n");
		return -1;
	}

#if defined(vxworks) || defined(__ECOS)
	if (setsockopt(event_socket, SOL_SOCKET, SO_REUSEPORT, (char*)&reuse,
		sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", event_socket);
		goto exit;
	}
#else
	if (setsockopt(event_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse,
		sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", event_socket);
		goto exit;
	}
#endif /* defined(vxworks) || defined(__ECOS) */

	if (bind(event_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		QOSMGMT_ERROR("Unable to bind to loopback socket %d\n", event_socket);
		goto exit;
	}

	QOSMGMT_INFO("opened loopback socket %d\n", event_socket);
	return event_socket;

	/* error handling */
exit:
	close(event_socket);
	event_socket = -1;
	return -1;
}

/* Process IPC Command Data For : WBD_TO_QMD_MSCS_SUCCESS */
static void
qosmgmt_process_wbd_ipc_mscs_success(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_mscs_success_t *cmd_data, int cmd_data_len)
{
	if (!cmd_data) {
		return;
	}
	if ((cmd_data->descriptor_len < DOT11_MSCS_DESCR_IE_HDR_LEN) ||
		(cmd_data->descriptor_len > (cmd_data_len -
		WBD_QMD_IPC_MSCS_SUCCESS_FIXED_LEN))) {
		return;
	}
	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_MSCS_SUCCESS "
		"for STA["MACDBG"] descriptor_len[%u]\n",
		MAC2STRDBG(cmd_data->sta_mac), cmd_data->descriptor_len);

	QOSMGMT_PRPKT("END: IPC : WBD_TO_QMD_MSCS_SUCCESS : Descriptor Data",
		cmd_data->descriptor, cmd_data->descriptor_len);

	qosmgmt_process_mscs_ie(qosmgmt, REMOTE_IFNAME,
		cmd_data->descriptor, cmd_data->descriptor_len,
		cmd_data->sta_mac);
}

/* Process IPC Command Data For : WBD_TO_QMD_MSCS_UNSOLICITED_RESP */
static void
qosmgmt_process_wbd_ipc_mscs_unsolicited_resp(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_mscs_unsolicited_resp_t *cmd_data, int cmd_data_len)
{
	if (!cmd_data) {
		return;
	}
	if ((cmd_data->descriptor_len < DOT11_MSCS_DESCR_IE_HDR_LEN) ||
		(cmd_data->descriptor_len > (cmd_data_len -
		WBD_QMD_IPC_MSCS_UNSOLICITED_RESP_FIXED_LEN))) {
		return;
	}
	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_MSCS_UNSOLICITED_RESP "
		"for STA["MACDBG"] descriptor_len[%u]\n",
		MAC2STRDBG(cmd_data->sta_mac), cmd_data->descriptor_len);

	QOSMGMT_PRPKT("END: IPC : WBD_TO_QMD_MSCS_UNSOLICITED_RESP : Descriptor Data",
		cmd_data->descriptor, cmd_data->descriptor_len);
}

/* Process IPC Command Data For : WBD_TO_QMD_SCS_SUCCESS */
static void
qosmgmt_process_wbd_ipc_scs_success(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_scs_success_t *cmd_data, int cmd_data_len)
{
	uint32 descr_offset, descr_len, total_descr_len;
	dot11_scs_descr_ie_t *scs_descr_ie;
#ifdef BCM_QOSMGMT_R2
	dot11_scs_status_duple_t scs_status[SCS_NUM_DESCR_PER_REQ_MAX];
	actframe_entry_t af_entry;
	int num_descr = 0;
	int ret;
	int i;
#endif /* BCM_QOSMGMT_R2 */
	int descr_count = 0;

	BCM_REFERENCE(descr_offset);
	BCM_REFERENCE(descr_len);
	BCM_REFERENCE(descr_count);
	BCM_REFERENCE(total_descr_len);
	BCM_REFERENCE(scs_descr_ie);

	if (!cmd_data) {
		return;
	}
	if ((cmd_data->descriptor_len < DOT11_SCS_DESCR_IE_HDR_LEN) ||
		(cmd_data->descriptor_len > (cmd_data_len -
		WBD_QMD_IPC_SCS_SUCCESS_FIXED_LEN))) {
		return;
	}
	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_SCS_SUCCESS "
		"for STA["MACDBG"] descriptor_len[%u]\n",
		MAC2STRDBG(cmd_data->sta_mac), cmd_data->descriptor_len);

#ifdef BCM_QOSMGMT_R2
	ret = qosmgmt_process_all_scs_descr(qosmgmt, REMOTE_IFNAME,
		(uint8 *)cmd_data->descriptor, cmd_data->descriptor_len,
		cmd_data->sta_mac, scs_status, &num_descr);
	if (ret == BCME_OK) {
		bzero(&af_entry, sizeof(af_entry));
		eacopy(cmd_data->sta_mac, af_entry.stamac.octet);

		/* update scs descriptor id associated with this frame */
		for (i = 0; i < num_descr; i++) {
			af_entry.descr_id[i] = scs_status[i].scsID;
		}
		af_entry.descr_count = num_descr;

		/* simulate action frame trasmit success */
		qosmgmt_scs_act_done(qosmgmt, &af_entry, TRUE, TRUE);
	}
#endif /* BCM_QOSMGMT_R2 */
}

/* Process IPC Command Data For : WBD_TO_QMD_SCS_UNSOLICITED_RESP */
static void
qosmgmt_process_wbd_ipc_scs_unsolicited_resp(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_scs_unsolicited_resp_t *cmd_data, int cmd_data_len)
{
	uint32 descr_offset, descr_len, total_descr_len;
	dot11_scs_descr_ie_t *scs_descr_ie;
	int descr_count = 0;

	BCM_REFERENCE(descr_offset);
	BCM_REFERENCE(descr_len);
	BCM_REFERENCE(descr_count);
	BCM_REFERENCE(total_descr_len);
	BCM_REFERENCE(scs_descr_ie);

	if (!cmd_data) {
		return;
	}
	if ((cmd_data->descriptor_len < DOT11_SCS_DESCR_IE_HDR_LEN) ||
		(cmd_data->descriptor_len > (cmd_data_len -
		WBD_QMD_IPC_SCS_UNSOLICITED_RESP_FIXED_LEN))) {
		return;
	}
	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_SCS_UNSOLICITED_RESP "
		"for STA["MACDBG"] descriptor_len[%u]\n",
		MAC2STRDBG(cmd_data->sta_mac), cmd_data->descriptor_len);
}

/* Process IPC Command Data For : WBD_TO_QMD_DSCP_POLICY_UPDATE */
static void
qosmgmt_process_wbd_ipc_dscp_policy_update(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_dscp_policy_update_t *cmd_data, int cmd_data_len)
{
	qm_sta_entry_t *sta_e;

	if (!cmd_data) {
		return;
	}
	if ((cmd_data->descriptor_len < QOS_MGMT_IE_HDR_SIZE) ||
		(cmd_data->descriptor_len > (cmd_data_len -
		WBD_QMD_IPC_DSCP_POLICY_UPDATE_FIXED_LEN))) {
		return;
	}
	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_DSCP_POLICY_UPDATE "
		"for STA["MACDBG"] descriptor_len[%u]\n",
		MAC2STRDBG(cmd_data->sta_mac), cmd_data->descriptor_len);

	QOSMGMT_PRPKT("END: IPC : WBD_TO_QMD_DSCP_POLICY_UPDATE : Descriptor Data",
		cmd_data->descriptor, cmd_data->descriptor_len);
	sta_e = qosmgmt_get_sta_entry(cmd_data->sta_mac, NULL, FALSE);

	if (!sta_e) {
		QOSMGMT_INFO("Can't find sta entry ("MACF")\n", ETHERP_TO_MACF(cmd_data->sta_mac));
		return;
	}
#ifdef BCM_QOSMGMT_R2
	qosmgmt_policy_send_request(qosmgmt, sta_e, ++qosmgmt->policy_dialog_token,
			FALSE, FALSE, TRUE, cmd_data->descriptor, cmd_data->descriptor_len);
#endif /* BCM_QOSMGMT_R2 */
}

/* Process IPC Command Data For : WBD_TO_QMD_POLICY_UPDATE */
static void
qosmgmt_process_wbd_ipc_policy_update(qosmgmt_t *qosmgmt,
	wbd_qmd_ipc_cmd_policy_update_t *cmd_data, int cmd_data_len)
{
	if (!cmd_data) {
		return;
	}

	QOSMGMT_DEBUG("Receiver's QMD Received WBD_TO_QMD_POLICY_UPDATE\n");

	if (cmd_data->updated) {
		(void)qosmgmt_reload_mscs_disallowed_list(qosmgmt);
#ifdef BCM_QOSMGMT_R2
		(void)qosmgmt_reload_scs_disallowed_list(qosmgmt);
#endif /* BCM_QOSMGMT_R2 */
	}
}

/* Check if QoSMgmt interfaces are ready to process Service Prioritization messages */
static bool
qosmgmt_are_interfaces_ready(qosmgmt_t *qosmgmt)
{
	char buffer[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG];
	char ifname[IFNAMSIZ], *next;
	qosmgmt_iface_info_t *iface_info;
	bool ready = FALSE;

	qosmgmt_get_iflist(buffer, sizeof(buffer));

	/* Check if we have any interfaces with QoSMgmt capabilities */
	foreach(ifname, buffer, next) {
		iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
		if (iface_info == NULL) {
			continue;
		}
		/* If we find at least one interface with capabilities, we're ready */
		if (iface_info->enable_flag != 0) {
			ready = TRUE;
			break;
		}
	}

	if (!ready) {
		QOSMGMT_INFO("QoSMgmt interfaces not ready yet\n");
	}

	return ready;
}

/* Process WBD_TO_QMD IPC Commands */
static int
qosmgmt_mesh_process_ipc_data(qosmgmt_t *qosmgmt, int connfd)
{
	int ipc_data_len = 0, cmd_data_len;
	char *ipc_data = NULL;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;

	/* Receive IPC Command Data */
	ipc_data_len = wbd_qmd_ipc_recv_data(connfd, &cmd_hdr, &ipc_data);
	if (!ipc_data || (ipc_data_len <= 0)) {
		QOSMGMT_ERROR("Failed to Read the Socket Data\n");
		goto end;
	}
	if ((ipc_data_len < (WBD_QMD_IPC_HDR_FIXED_LEN + 1)) || (ipc_data_len != cmd_hdr.len)) {
		QOSMGMT_ERROR("Length specified in Header %u or Received Bytes Length %d "
			"not expected.\n", cmd_hdr.len, ipc_data_len);
		goto end;
	}
	cmd_data_len = ipc_data_len - WBD_QMD_IPC_HDR_FIXED_LEN;

	/* Now Use this IPC Command Data */
	QOSMGMT_DEBUG("Receiver's QMD Received : WBD_TO_QMD IPC Command Name = %s\n",
		wbd_qmd_ipc_get_command_name(cmd_hdr.cmd_id));

	/* Safety check: Verify interfaces are ready before processing any IPC command */
	if (!qosmgmt_are_interfaces_ready(qosmgmt)) {
		QOSMGMT_WARNING("Received IPC (cmd=%s) but interfaces not ready. "
			"Ignoring request.\n",
			wbd_qmd_ipc_get_command_name(cmd_hdr.cmd_id));
		goto end;
	}

	switch (cmd_hdr.cmd_id) {
		case WBD_TO_QMD_MSCS_SUCCESS:
		{
			wbd_qmd_ipc_cmd_mscs_success_t *cmd_data =
				(wbd_qmd_ipc_cmd_mscs_success_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_mscs_success(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		case WBD_TO_QMD_MSCS_UNSOLICITED_RESP:
		{
			wbd_qmd_ipc_cmd_mscs_unsolicited_resp_t *cmd_data =
				(wbd_qmd_ipc_cmd_mscs_unsolicited_resp_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_mscs_unsolicited_resp(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		case WBD_TO_QMD_SCS_SUCCESS:
		{
			wbd_qmd_ipc_cmd_scs_success_t *cmd_data =
				(wbd_qmd_ipc_cmd_scs_success_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_scs_success(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		case WBD_TO_QMD_SCS_UNSOLICITED_RESP:
		{
			wbd_qmd_ipc_cmd_scs_unsolicited_resp_t *cmd_data =
				(wbd_qmd_ipc_cmd_scs_unsolicited_resp_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_scs_unsolicited_resp(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		case WBD_TO_QMD_DSCP_POLICY_UPDATE:
		{
			wbd_qmd_ipc_cmd_dscp_policy_update_t *cmd_data =
				(wbd_qmd_ipc_cmd_dscp_policy_update_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_dscp_policy_update(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		case WBD_TO_QMD_POLICY_UPDATE:
		{
			wbd_qmd_ipc_cmd_policy_update_t *cmd_data =
				(wbd_qmd_ipc_cmd_policy_update_t *)
				(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
			qosmgmt_process_wbd_ipc_policy_update(qosmgmt,
				cmd_data, cmd_data_len);
		}
		break;

		default:
			QOSMGMT_ERROR("Receiver's QMD Received WBD_TO_QMD IPC Command Type[%d] "
				"undefined\n", cmd_hdr.cmd_id);
			break;
	}

end:
	if (ipc_data) {
		MFREE(ipc_data);
	}
	return ipc_data_len;
}

/* QMD Send IPC Command to Local SmartMesh Agent : QMD_TO_WBD_MSCS_SUCCESS */
void
qosmgmt_send_wbd_ipc_mscs_success(qosmgmt_t *qosmgmt, void *data, uint32 datalen, uchar *da)
{
	uchar *mscs_descr = NULL;
	uint8 descriptor_len = datalen;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	qmd_wbd_ipc_cmd_mscs_success_t *cmd_data = NULL;
	uchar *ipc_data = NULL;

	if (data == NULL) {
		return;
	}

	mscs_descr = (uchar *)data;
	ASSERT(mscs_descr[1] + DOT11_MSCS_DESCR_IE_OFFSET == datalen);

	/* return if not agent */
	if (!I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		return;
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		QMD_TO_WBD_MSCS_SUCCESS,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		QMD_WBD_IPC_MSCS_SUCCESS_FIXED_LEN + descriptor_len));

	QOSMGMT_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		QMD_WBD_IPC_MSCS_SUCCESS_FIXED_LEN, MAC2STRDBG(da),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR */
	ipc_data = (uchar *)MALLOCZ(cmd_hdr.len);
	if (ipc_data == NULL) {
		QOSMGMT_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		return;
	}
	QOSMGMT_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	(void)memcpy_s(ipc_data, cmd_hdr.len, (uchar *)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (qmd_wbd_ipc_cmd_mscs_success_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(da, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;
	(void)memcpy_s(cmd_data->descriptor, descriptor_len, mscs_descr, descriptor_len);
	QOSMGMT_PRPKT("IPC : QMD_TO_WBD_MSCS_SUCCESS : Command Data",
		ipc_data, cmd_hdr.len);

	/* QMD Send IPC Command To WBD Agent */
	QOSMGMT_DEBUG("Sender's QMD Sending QMD_TO_WBD_MSCS_SUCCESS to Sender's Agent\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_WBD_IPC_FM_QMD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		MFREE(ipc_data);
	}
}

/* QMD Send IPC Command to Local SmartMesh Agent : QMD_TO_WBD_MSCS_UNSOLICITED_RESP */
void
qosmgmt_send_wbd_ipc_mscs_unsolicited_resp(qosmgmt_t *qosmgmt,
	void *data, uint32 datalen, uchar *da)
{
	uchar *mscs_descr = (uchar *)data;
	uint8 descriptor_len = datalen;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	qmd_wbd_ipc_cmd_mscs_unsolicited_resp_t *cmd_data = NULL;
	uchar *ipc_data = NULL;

	ASSERT(mscs_descr[1] + DOT11_MSCS_DESCR_IE_OFFSET == datalen);

	/* return if not agent */
	if (!I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		return;
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		QMD_TO_WBD_MSCS_UNSOLICITED_RESP,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		QMD_WBD_IPC_MSCS_UNSOLICITED_RESP_FIXED_LEN + descriptor_len));

	QOSMGMT_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		QMD_WBD_IPC_MSCS_UNSOLICITED_RESP_FIXED_LEN, MAC2STRDBG(da),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR */
	ipc_data = (uchar*)MALLOCZ(cmd_hdr.len);
	if (ipc_data == NULL) {
		QOSMGMT_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		return;
	}
	QOSMGMT_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	(void)memcpy_s(ipc_data, cmd_hdr.len, (uchar *)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (qmd_wbd_ipc_cmd_mscs_unsolicited_resp_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(da, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;
	(void)memcpy_s(cmd_data->descriptor, descriptor_len, mscs_descr, descriptor_len);
	QOSMGMT_PRPKT("IPC : QMD_TO_WBD_MSCS_UNSOLICITED_RESP : Command Data",
		ipc_data, cmd_hdr.len);

	/* QMD Send IPC Command To WBD Agent */
	QOSMGMT_DEBUG("Sender's QMD Sending QMD_TO_WBD_MSCS_UNSOLICITED_RESP to Sender's Agent\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_WBD_IPC_FM_QMD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		MFREE(ipc_data);
	}
}

/* QMD Send IPC Command to Local SmartMesh Agent : QMD_TO_WBD_SCS_SUCCESS */
void
qosmgmt_send_wbd_ipc_scs_success(qosmgmt_t *qosmgmt, uchar *descr_list_ptr,
	uint32 total_descr_len, uchar *da)
{
	uint8 descriptor_len = total_descr_len;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	qmd_wbd_ipc_cmd_scs_success_t *cmd_data = NULL;
	uchar *ipc_data = NULL;

	/* return if not agent */
	if (!I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		return;
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		QMD_TO_WBD_SCS_SUCCESS,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		QMD_WBD_IPC_SCS_SUCCESS_FIXED_LEN + descriptor_len));

	QOSMGMT_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		QMD_WBD_IPC_SCS_SUCCESS_FIXED_LEN, MAC2STRDBG(da),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR_LIST */
	ipc_data = (uchar*)MALLOCZ(cmd_hdr.len);
	if (ipc_data == NULL) {
		QOSMGMT_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		return;
	}
	QOSMGMT_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	(void)memcpy_s(ipc_data, cmd_hdr.len, (uchar *)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (qmd_wbd_ipc_cmd_scs_success_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(da, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;
	(void)memcpy_s(cmd_data->descriptor, descriptor_len, descr_list_ptr, descriptor_len);
	QOSMGMT_PRPKT("IPC : QMD_TO_WBD_SCS_SUCCESS : IPC Command Data",
		ipc_data, cmd_hdr.len);

	/* QMD Send IPC Command To WBD Agent */
	QOSMGMT_DEBUG("Sender's QMD Sending QMD_TO_WBD_SCS_SUCCESS to Sender's Agent\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_WBD_IPC_FM_QMD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		MFREE(ipc_data);
	}
}

/* QMD Send IPC Command to Local SmartMesh Agent : QMD_TO_WBD_SCS_UNSOLICITED_RESP */
void
qosmgmt_send_wbd_ipc_scs_unsolicited_resp(qosmgmt_t *qosmgmt, uchar *descr_list_ptr,
	uint32 total_descr_len, uchar *da)
{
	uint8 descriptor_len = total_descr_len;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	qmd_wbd_ipc_cmd_scs_unsolicited_resp_t *cmd_data = NULL;
	uchar *ipc_data = NULL;

	/* return if not agent */
	if (!I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		return;
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		QMD_TO_WBD_SCS_UNSOLICITED_RESP,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		QMD_WBD_IPC_SCS_UNSOLICITED_RESP_FIXED_LEN + descriptor_len));

	QOSMGMT_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		QMD_WBD_IPC_SCS_UNSOLICITED_RESP_FIXED_LEN, MAC2STRDBG(da),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR_LIST */
	ipc_data = (uchar*)MALLOCZ(cmd_hdr.len);
	if (ipc_data == NULL) {
		QOSMGMT_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		return;
	}
	QOSMGMT_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	(void)memcpy_s(ipc_data, cmd_hdr.len, (uchar *)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (qmd_wbd_ipc_cmd_scs_unsolicited_resp_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(da, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;
	(void)memcpy_s(cmd_data->descriptor, descriptor_len, descr_list_ptr, descriptor_len);
	QOSMGMT_PRPKT("IPC : QMD_TO_WBD_SCS_UNSOLICITED_RESP : IPC Command Data",
		ipc_data, cmd_hdr.len);

	/* QMD Send IPC Command To WBD Agent */
	QOSMGMT_DEBUG("Sender's QMD Sending QMD_TO_WBD_SCS_UNSOLICITED_RESP to Sender's Agent\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_WBD_IPC_FM_QMD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		MFREE(ipc_data);
	}
}

/* Process WBD_TO_QMD IPC Commands Callback Function */
void
process_mesh_ipc_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	struct sockaddr_in sockaddr;
	socklen_t socklen;
	int connfd = -1;
	int flags;

	ASSERT(I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode));

	socklen = (socklen_t)sizeof(sockaddr);
	connfd = accept(qosmgmt->mesh_ipc_fd, (struct sockaddr*)&sockaddr, &socklen);
	if (connfd < 0) {
		QOSMGMT_ERROR("accept connection failed. errno=%d\n", errno);
		goto exit;
	}

	flags = fcntl(connfd, F_GETFL, 0);
	if (flags < 0) {
		QOSMGMT_ERROR("cannot retrieve socket flags. errno=%d\n", errno);
		goto exit;
	}

	if (fcntl(connfd, F_SETFL, flags | O_NONBLOCK) < 0) {
		QOSMGMT_ERROR("cannot set socket to non-blocking. errno=%d\n", errno);
		goto exit;
	}

	qosmgmt_mesh_process_ipc_data(qosmgmt, connfd);

exit:
	if (connfd >= 0) {
		close(connfd);
	}
	return;
}

void
qosmgmt_mesh_agent_add(qosmgmt_t *qosmgmt, struct ether_addr *agent_mac)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_t *sta_e;
	qm_scs_entry_t *scs_e;
	uchar *buffer = NULL;
	uint32 total_descr_len = 0;

	buffer = (uchar *)MALLOCZ(QOSMGMT_BUFSIZE_4K);
	if (buffer == NULL) {
		QOSMGMT_ERROR("Out of memory\n");
		return;
	}

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;

			/* skip if (link != mld) */
			if (eacmp(sta_ll->ea.octet, sta_e->ea.octet)) {
				sta_ll = sta_ll->next;
				continue;
			}

			/* send stored mscs/scs descriptors to new agent */
			if (MSCS_ENAB(sta_e->sta_cap)) {
				qosmgmt_send_wbd_ipc_mscs_success(qosmgmt,
					sta_e->mscs_param.mscs_ie.descr_ie,
					sta_e->mscs_param.mscs_ie.descr_len,
					sta_e->ea.octet);
			}

			if (SCS_ENAB(sta_e->sta_cap)) {
				bzero(buffer, QOSMGMT_BUFSIZE_4K);
				total_descr_len = 0;

				scs_e = sta_e->scs_list;
				while (scs_e) {
					if (scs_e->scs_cur.descr_len + total_descr_len >
						QOSMGMT_BUFSIZE_4K) {
						break;
					}

					(void)memcpy_s(&buffer[total_descr_len],
						QOSMGMT_BUFSIZE_4K - total_descr_len,
						scs_e->scs_cur.descr_ie, scs_e->scs_cur.descr_len);
					total_descr_len += scs_e->scs_cur.descr_len;

					scs_e = scs_e->next;
				}

				if (total_descr_len != 0) {
					qosmgmt_send_wbd_ipc_scs_success(qosmgmt,
						buffer, total_descr_len, sta_e->ea.octet);
				}
			}

			if (LLAPI_ENAB(sta_e->sta_cap)) {
				qm_llapi_entry_t *llapi_e = NULL;
				qm_lsa_api_params_t lsa_api_params;

				/* send LLAPI to newly added agent */
				llapi_e = sta_e->llapi_list;
				while (llapi_e) {
					qosmgmt_copy_from_llparams(&llapi_e->ll_params,
						&lsa_api_params);

					QOSMGMT_INFO("Sending HLData to : " MACF "\n",
						ETHER_TO_MACF(*agent_mac));
					qosmgmt_mesh_send_hldata(qosmgmt, WL_LSA_CMD_LSA_ADD,
						agent_mac, (char *)&lsa_api_params,
						sizeof(qm_lsa_api_params_t));

					llapi_e = llapi_e->next;
				}
			}

			sta_ll = sta_ll->next;
		}
	}

	if (buffer) {
		MFREE(buffer);
	}
}

void
qosmgmt_mesh_sta_delete(qosmgmt_t *qosmgmt, const uint8 *da)
{
	qm_sta_entry_t *sta_e;
	qm_scs_entry_t *scs_e;

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);
	if (!sta_e) {
		QOSMGMT_INFO("Can't find sta entry ("MACF")\n", ETHERP_TO_MACF(da));
		return;
	}

	if (MSCS_ENAB(sta_e->sta_cap)) {
		dot11_mscs_descr_ie_t mscs_descr_ie;

		bzero(&mscs_descr_ie, sizeof(mscs_descr_ie));

		/* MSCS Descriptor */
		mscs_descr_ie.id = DOT11_MNG_ID_EXT_ID;
		mscs_descr_ie.id_ext = MSCS_EXTID_MNG_DESCR_ID;
		mscs_descr_ie.stream_timeout = 0;
		mscs_descr_ie.up_ctl = 0;
		mscs_descr_ie.req_type = DOT11_MSCS_REQ_TYPE_REMOVE;
		mscs_descr_ie.len = (uint8)(DOT11_MSCS_DESCR_IE_LEN);

		qosmgmt_send_wbd_ipc_mscs_success(qosmgmt, &mscs_descr_ie,
			sizeof(mscs_descr_ie), sta_e->ea.octet);

		qosmgmt_process_mscs_ie(qosmgmt, sta_e->ifname,
			&mscs_descr_ie, sizeof(mscs_descr_ie), sta_e->ea.octet);
	}

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);
	if (sta_e && SCS_ENAB(sta_e->sta_cap)) {
		dot11_scs_descr_ie_t scs_descr_ie_list[SCS_NUM_DESCR_PER_REQ_MAX];
		dot11_scs_status_duple_t scs_status[SCS_NUM_DESCR_PER_REQ_MAX];
		dot11_scs_descr_ie_t *scs_descr_ie;
		int descr_idx = 0;

		bzero(scs_descr_ie_list, sizeof(scs_descr_ie_list));
		bzero(scs_status, sizeof(scs_status));

		scs_e = sta_e->scs_list;
		while (scs_e) {
			scs_descr_ie = &scs_descr_ie_list[descr_idx];

			scs_descr_ie->id = DOT11_MNG_SCS_DESCR_ID;
			scs_descr_ie->scsID = scs_e->scsID;
			scs_descr_ie->req_type = DOT11_SCS_REQ_TYPE_REMOVE;
			scs_descr_ie->len = (uint8)(DOT11_SCS_DATA_LEN_MIN);

			descr_idx++;
			scs_e = scs_e->next;
		}

		if (descr_idx != 0) {
#ifdef BCM_QOSMGMT_R2
			actframe_entry_t af_entry;
			int num_descr;
			int ret;
			int i;

			ret = qosmgmt_process_all_scs_descr(qosmgmt, sta_e->ifname,
				(uint8 *)scs_descr_ie_list, sizeof(*scs_descr_ie) * descr_idx, da,
				scs_status, &num_descr);
			if (ret == BCME_OK) {
				bzero(&af_entry, sizeof(af_entry));
				eacopy(sta_e->ea.octet, af_entry.stamac.octet);

				/* update scs descriptor id associated with this frame */
				for (i = 0; i < num_descr; i++) {
					af_entry.descr_id[i] = scs_status[i].scsID;
				}
				af_entry.descr_count = num_descr;

				/* simulate action frame trasmit success */
				qosmgmt_scs_act_done(qosmgmt, &af_entry, TRUE, TRUE);
			}
#endif /* BCM_QOSMGMT_R2 */

			qosmgmt_send_wbd_ipc_scs_success(qosmgmt, (uchar *)scs_descr_ie_list,
				sizeof(*scs_descr_ie) * descr_idx, (uchar *)da);
		}
	}

	sta_e = qosmgmt_get_sta_entry(da, NULL, FALSE);
	if (sta_e) {
		/* delete sta entry */
		qosmgmt_del_sta_entry(qosmgmt, sta_e->ea.octet);
	}
}
