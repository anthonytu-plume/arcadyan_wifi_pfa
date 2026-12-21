/*
 * QoS Management - EASY Mesh utilities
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
 * $Id: qm_mesh_utils.c $
 */

#include <fcntl.h>
#include <sys/stat.h>

#include <bcmparams.h>
#include <bcmiov.h>
#include "qm_utils.h"
#include "qm_main.h"
#include "qm_llapi_cmn.h"
#ifdef BCM_SMART_HAUL
#include "qm_mlo_sh_utils.h"
#endif /* BCM_SMART_HAUL */
#include "qm_mesh_utils.h"
#include "qm_cli.h"
#include "qm_mesh.h"
#include "qm_dscp.h"

#define QOSMGMT_MESH_MAGIC 0x514F534Du /* {'Q', 'O', 'S', 'M'} */
#define QOSMGMT_MESH_SOCK_MAX_RETRIES  5u
typedef struct qm_msg_header {
	uint32 magic;
	uint32 subtype;
	uint32 len;
} qm_msg_header_t;

static int qosmgmt_mesh_process_data(qosmgmt_t *qosmgmt, int connfd);
static void qosmgmt_rsb_delete(qosmgmt_t *qosmgmt, const uint8 *rsb_ea);
static int qosmgmt_rsb_add(qosmgmt_t *qosmgmt, app_event_wbd_client_path_changed_t *client_path,
	bool retry);
static void qosmgmt_rsb_apply_llapi(qosmgmt_t *qosmgmt, char *wds_ifname,
	struct ether_addr *rsb_ea);
static int qosmgmt_get_wds_if_name(qosmgmt_t *qosmgmt, char *wds_ifname, int ifname_len,
	struct ether_addr *wds_ea);

void
process_mesh_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	struct sockaddr_in sockaddr;
	socklen_t socklen;
	int connfd = -1;
	int flags;

	if (!I5_IS_MULTIAP_AGENT(qosmgmt->multiap_mode)) {
		goto exit;
	}

	socklen = (socklen_t)sizeof(sockaddr);
	connfd = accept(qosmgmt->mesh_fd, (struct sockaddr*)&sockaddr, &socklen);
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

	qosmgmt_mesh_process_data(qosmgmt, connfd);

exit:
	if (connfd >= 0) {
		close(connfd);
	}
	return;
}

int
qosmgmt_mesh_socket_init(qosmgmt_t *qosmgmt, int port_no)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int mesh_socket = -1;

	/* open loopback socket to communicate with MESH */
	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(port_no);

	if ((mesh_socket = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
		QOSMGMT_ERROR("Unable to create loopback socket\n");
		goto exit;
	}

	if (setsockopt(mesh_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		QOSMGMT_ERROR("Unable to setsockopt to loopback socket %d.\n", mesh_socket);
		goto exit;
	}

	if (bind(mesh_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		QOSMGMT_ERROR("Unable to bind to loopback socket %d\n", mesh_socket);
		goto exit;
	}

	if (listen(mesh_socket, 10) < 0) {
		QOSMGMT_ERROR("Socket listen error. portno=%d sockfd=%d Error[%s]\n",
			port_no, mesh_socket, strerror(errno));
		goto exit;
	}

	QOSMGMT_INFO("opened loopback socket %d\n", mesh_socket);
	return mesh_socket;

exit:
	if (mesh_socket >= 0) {
		close(mesh_socket);
	}
	return -1;
}

static int
qosmgmt_mesh_readsock(qosmgmt_t *qosmgmt, int connfd, char *read_buf, int buf_len,
	char **data, int *len)
{
	i5_higher_layer_data_recv_t hl_data_obj = {0};
	i5_higher_layer_data_recv_t *hl_data = NULL;
	unsigned int rcv_length = 0;
	unsigned int sock_hdr_len = sizeof(hl_data_obj.tag) + sizeof(hl_data_obj.length);
	unsigned char header_buf[sizeof(hl_data_obj.tag) + sizeof(hl_data_obj.length)] = {0};
	unsigned int payload_offset = 0, payload_length = 0;

	int nbytes = 0, totalread = 0;
	struct timeval tv;
	fd_set read_fd;
	int ret = BCME_OK;
	int rc, retries = 0;

	/* check for available buffer size */
	if (buf_len < sock_hdr_len) {
		ret = BCME_ERROR;
		goto exit;
	}

	while (totalread < sock_hdr_len) {
		FD_ZERO(&read_fd);
		FD_SET(connfd, &read_fd);
		tv.tv_sec = 1;
		tv.tv_usec = 0;

		/* monitor multiple file descriptors */
		rc = select(connfd + 1, &read_fd, NULL, NULL, &tv);
		if ((rc <= 0) || !FD_ISSET(connfd, &read_fd)) {
			if (++retries > QOSMGMT_MESH_SOCK_MAX_RETRIES) {
				QOSMGMT_ERROR("mesh sock header read timeout\n");
				ret = BCME_ERROR;
				goto exit;
			}
			continue;
		}

		/* Receives the sock_data from socket */
		nbytes = read(connfd, &(header_buf[totalread]), (sock_hdr_len - totalread));
		if (nbytes < 0) {
			QOSMGMT_ERROR("Server-read() error");
			continue;
		} else if (nbytes == 0) {
			QOSMGMT_INFO("Client program has issued a close()\n");
			break;
		}

		totalread += nbytes;
	}

	/* Get the Total Read Buffer size from Header Buffer, skipping first 4 bytes of tag */
	if (totalread >= sock_hdr_len) {
		(void)memcpy_s(&rcv_length, sizeof(rcv_length),
			header_buf + sizeof(hl_data_obj.tag), sizeof(rcv_length));
	} else {
		ret = BCME_ERROR;
		goto exit;
	}

	/* check for available buffer size */
	if ((rcv_length < sock_hdr_len) || (buf_len < rcv_length)) {
		ret = BCME_ERROR;
		goto exit;
	}

	/* Copy Header 8 bytes to Read Buffer */
	(void)memcpy_s(read_buf, buf_len, header_buf, sock_hdr_len);

	/* Second Pass : Read Actual data, skipping Header 8 bytes, which we already read */
	nbytes = 0, totalread = 0, retries = 0;

	/* Keep on Reading, until Total Read Bytes is less than (rcv_length - sock_hdr_len) */
	while (totalread < (rcv_length - sock_hdr_len)) {
		FD_ZERO(&read_fd);
		FD_SET(connfd, &read_fd);
		tv.tv_sec = 10;
		tv.tv_usec = 0;

		/* monitor multiple file descriptors */
		rc = select(connfd + 1, &read_fd, NULL, NULL, &tv);
		if ((rc <= 0) || !FD_ISSET(connfd, &read_fd)) {
			if (++retries > QOSMGMT_MESH_SOCK_MAX_RETRIES) {
				QOSMGMT_ERROR("mesh sock body read timeout\n");
				ret = BCME_ERROR;
				goto exit;
			}
			continue;
		}

		/* Receives the sock_data from socket */
		nbytes = read(connfd, &(read_buf[sock_hdr_len + totalread]),
				((rcv_length - sock_hdr_len) - totalread));
		if (nbytes < 0) {
			QOSMGMT_ERROR("Server-read() error");
			continue;
		} else if (nbytes == 0) {
			QOSMGMT_INFO("Client program has issued a close()\n");
			break;
		}

		totalread += nbytes;
	}

	hl_data = (i5_higher_layer_data_recv_t *)read_buf;
	/* TBD: Network to host endian conversion */
	if ((hl_data->header_length <= 0) || (hl_data->header_length > hl_data->length)) {
		ret = BCME_ERROR;
		goto exit;
	}
	if (hl_data->protocol != i5TlvHigherLayerProtocol_QMD) {
		ret = BCME_ERROR;
		goto exit;
	}

	payload_offset = OFFSETOF(i5_higher_layer_data_recv_t, header) + hl_data->header_length;
	if (payload_offset > hl_data->length) {
		ret = BCME_ERROR;
		goto exit;
	}

	payload_length = hl_data->length - payload_offset;

	QOSMGMT_PRPKT("MESH REVD Raw", (uchar *)read_buf, rcv_length);
	QOSMGMT_PRPKT("MESH PayLoad", (uchar *)&read_buf[payload_offset], payload_length);

	*data = &read_buf[payload_offset];
	*len = payload_length;

exit:
	return ret;
}

static int
qosmgmt_mesh_update_maclist(char *pBuf, int buf_len, char *almac, qm_maclist_t *maclist, int flag)
{
	int devNum;
	int entryNum;
	int bssNum;
	i5_dm_network_topology_type *pDmNet = (i5_dm_network_topology_type *)pBuf;
	int index = 0;
	bool getmac = FALSE;
	int ret = BCME_OK;
	char *pBufEnd = pBuf + buf_len;

	pBuf += sizeof(i5_dm_network_topology_type);
	if (pBuf > pBufEnd) {
		ret = BCME_ERROR;
		goto exit;
	}

	for (devNum = 0; devNum < pDmNet->DevicesNumberOfEntries; devNum++) {
		i5_dm_device_type *device = (i5_dm_device_type *)pBuf;

		if (index >= maclist->count) {
			QOSMGMT_ERROR("out of memory, cannot update maclist\n");
			ret = BCME_NOMEM;
			goto exit;
		}

		pBuf += sizeof(i5_dm_device_type);
		if (pBuf > pBufEnd) {
			ret = BCME_ERROR;
			goto exit;
		}

		/* Agent MAC */
		if (I5_IS_MULTIAP_AGENT(device->flags) && (flag & MESH_FLAG_AGENT)) {
			eacopy(device->DeviceId, &maclist->ifinfo[index].ea);
			index++;
		}

		/* If Al MAC included */
		if ((flag & MESH_FLAG_ALMAC) && !eacmp(&device->DeviceId, almac)) {
			getmac = TRUE;
		}

		for (entryNum = 0; entryNum < device->InterfaceNumberOfEntries; entryNum++) {
			i5_dm_interface_type *interfaceType = (i5_dm_interface_type *)pBuf;

			pBuf += sizeof(i5_dm_interface_type);
			if (pBuf > pBufEnd) {
				ret = BCME_ERROR;
				goto exit;
			}

			for (bssNum = 0; bssNum < interfaceType->BSSNumberOfEntries; bssNum++) {
				i5_dm_bss_type *bss = (i5_dm_bss_type*)pBuf;

				/* Fronthaul MAC */
				if ((flag & MESH_FLAG_FHMAC) && (getmac == TRUE) &&
					(bss->mapFlags == IEEE1905_MAP_FLAG_FRONTHAUL)) {
					strlcpy(maclist->ifinfo[index].ifname,
						bss->ifname, IFNAMSIZ);
					eacopy(bss->BSSID, &maclist->ifinfo[index].ea);
					index++;
				}
				/* Backhaul MAC */
				if ((flag & MESH_FLAG_BHMAC) && (getmac == TRUE) &&
					(bss->mapFlags == IEEE1905_MAP_FLAG_BACKHAUL)) {
					strlcpy(maclist->ifinfo[index].ifname,
						bss->ifname, IFNAMSIZ);
					eacopy(bss->BSSID, &maclist->ifinfo[index].ea);
					index++;
				}

				pBuf += sizeof(i5_dm_bss_type);
				pBuf += bss->ClientsNumberOfEntries * sizeof(i5_dm_clients_type);
				if (pBuf > pBufEnd) {
					ret = BCME_ERROR;
					goto exit;
				}
			}
		}

		pBuf += device->LegacyNeighborNumberOfEntries *
			sizeof(i5_dm_legacy_neighbor_type);
		pBuf += device->Ieee1905NeighborNumberOfEntries *
			sizeof(i5_dm_1905_neighbor_type);
		pBuf += device->BridgingTuplesNumberOfEntries *
			sizeof(i5_dm_bridging_tuple_info_type);
		if (pBuf > pBufEnd) {
			ret = BCME_ERROR;
			goto exit;
		}

		/* reset the flag */
		getmac = FALSE;
	}
	maclist->count = index;

exit:
	if (ret != BCME_OK) {
		maclist->count = 0;
	}

	return ret;
}

int
qosmgmt_mesh_get_agent_list(qm_maclist_t *maclist)
{
	void *pbuf = NULL;
	int buf_len;
	int ret = BCME_ERROR;
	int flag = MESH_FLAG_AGENT;

	buf_len = i5apiTransaction(I5_API_CMD_RETRIEVE_DM, 0, 0, &pbuf, 0);
	if (buf_len != -1) {
		ret = qosmgmt_mesh_update_maclist(pbuf, buf_len, NULL, maclist, flag);
	}

	if (pbuf) {
		MFREE(pbuf);
	}
	return ret;
}

int
qosmgmt_mesh_get_almac(struct ether_addr *almac)
{
	void *pbuf = NULL;
	int ret = BCME_ERROR;
	int rc;

	/* Read ieee1905 AL mac address of agent */
	rc = i5apiTransaction(I5_API_CMD_SHOW_AL_MAC, 0, 0, &pbuf, 0);
	if (rc != -1) {
		eacopy(pbuf, almac);
		ret = BCME_OK;
	}

	if (pbuf) {
		MFREE(pbuf);
	}
	return ret;
}

int
qosmgmt_mesh_is_neighbor(struct ether_addr *almac)
{
	void *pbuf = NULL;
	int rc;
	int isNbr;

	/* Check if the given device (remote agent) is in this agent's neighbor list */
	rc = i5apiTransaction(I5_API_CMD_IS_NEIGHBOR, almac, sizeof(struct ether_addr), &pbuf, 0);

	if (rc == -1) {
		isNbr = 0;
	}
	else {
		isNbr = *((int *)pbuf);
	}

	if (pbuf) {
		MFREE(pbuf);
	}
	return isNbr;
}

int
qosmgmt_mesh_send_hldata(qosmgmt_t *qosmgmt, int cmd, struct ether_addr *ea,
	char *data, int len)
{
	t_I5_API_HIGHER_LAYER_DATA *msg = NULL;
	void *pBuf = 0;
	int ret = BCME_ERROR;
	int rc;
	uint msg_size = 0;
	uint avail_len = 0;
	qm_msg_header_t *qm_header;

	/* i5ctl sendHLData 02:10:18:01:e3:7b 1 130 /tmp/qm-mesh */

	msg_size = sizeof(*msg) + sizeof(*qm_header) + len;
	avail_len = msg_size;

	msg = MALLOCZ(msg_size);
	if (msg == NULL) {
		QOSMGMT_ERROR("Unable to allocate msg\n");
		return BCME_ERROR;
	}

	avail_len -= sizeof(*msg);
	eacopy(ea->octet, msg->msgInfo.macAddr);

	/* Host to network endain conversion */
	msg->protocol = i5TlvHigherLayerProtocol_QMD;
	msg->data_len = sizeof(*qm_header) + len;

	qm_header = (qm_msg_header_t *)msg->data;
	avail_len -= sizeof(*qm_header);
	qm_header->magic = QOSMGMT_MESH_MAGIC;
	qm_header->subtype = cmd;
	qm_header->len = len;

	(void)memcpy_s((qm_header + 1), avail_len, data, len);

	msg->msgInfo.messageId = i5MessageHigherLayerDataValue;

	rc = i5apiTransaction(I5_API_CMD_SEND_HL_DATA, msg, msg_size, &pBuf, 0);
	if (rc != -1) {
		ret = BCME_OK;
	}

	if (pBuf) {
		MFREE(pBuf);
	}
	if (msg) {
		MFREE(msg);
	}
	return ret;
}

static int
qosmgmt_mesh_process_data(qosmgmt_t *qosmgmt, int connfd)
{
	char read_buf[QOSMGMT_BUFSIZE_4K];
	int ret = BCME_OK;
	char *data = NULL;
	char *payload;
	int len = 0;
	qm_msg_header_t *qm_header = NULL;
	int cmd;

	bzero(read_buf, sizeof(read_buf));
	ret = qosmgmt_mesh_readsock(qosmgmt, connfd, read_buf, sizeof(read_buf), &data, &len);
	if (ret != BCME_OK) {
		return BCME_ERROR;
	}

	if ((data == NULL) || (len < (int)sizeof(*qm_header))) {
		QOSMGMT_ERROR("Invalid mesh HLD length %d\n", len);
		return BCME_BADLEN;
	}

	qm_header = (qm_msg_header_t *)data;
	if (qm_header->magic != QOSMGMT_MESH_MAGIC) {
		return BCME_OK;
	}
	if (qm_header->len != (uint32)(len - sizeof(*qm_header))) {
		QOSMGMT_ERROR("Invalid qm_header len %u (recv %d)\n", qm_header->len, len);
		return BCME_BADLEN;
	}
	cmd = qm_header->subtype;
	payload = data + sizeof(qm_msg_header_t);

	/* Accept only if the original Ethernet
	 * frame was actually addressed to this device (dst MAC == our own AL-MAC),
	 * confirming it genuinely arrived over the IEEE1905 backhaul
	 */
	if (cmd == QM_CMD_CLI_LLAPI_ADD || cmd == QM_CMD_CLI_LLAPI_DEL ||
		cmd == QM_CMD_SMART_HAUL_CAP_QUERY || cmd == QM_CMD_SMART_HAUL_BEACON ||
		cmd == QM_CMD_SMART_HAUL_SET_TIDMAP) {
		char *header_p = &read_buf[OFFSETOF(i5_higher_layer_data_recv_t, header)];
		struct ether_header *eth_hdr = (struct ether_header *)header_p;
		struct ether_addr almac;

		if ((qosmgmt_mesh_get_almac(&almac) != BCME_OK) ||
			(eacmp(eth_hdr->ether_dhost, almac.octet) != 0)) {
			QOSMGMT_ERROR("HLD cmd %d dst AL-MAC mismatch (not addressed to us), "
				"dropping\n", cmd);
			return BCME_ERROR;
		}
	}

	switch (cmd) {
		case QM_CMD_CLI_LLAPI_ADD:
		case QM_CMD_CLI_LLAPI_DEL:
			ret = qosmgmt_apply_llapi_mesh_cmd(qosmgmt, cmd, payload, qm_header->len);
			break;

		case QM_CMD_SMART_HAUL_CAP_QUERY:
		case QM_CMD_SMART_HAUL_CAP_RESP:
		case QM_CMD_SMART_HAUL_BEACON:
		case QM_CMD_SMART_HAUL_STATS:
		case QM_CMD_SMART_HAUL_SET_TIDMAP:
			if (qosmgmt->sh) {
				ret = sh_utils_process_smart_haul_msg(qosmgmt->sh, cmd, payload,
					qm_header->len);
				break;
			}

			QOSMGMT_TRACE("recved SH msgs unexpectedly\n");
			ret = BCME_ERROR;
			break;

		default:
			break;
	}
	return ret;
}

void
process_appevent_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	app_event_t *app_event;
	uchar *buffer;
	int len;

	buffer = (uchar *)MALLOCZ(QOSMGMT_BUFSIZE_4K);
	if (buffer == NULL) {
		QOSMGMT_ERROR("Out of memory\n");
		return;
	}

	len = recv(qosmgmt->appevent_fd, buffer, QOSMGMT_BUFSIZE_4K, 0);
	if (len < (int)sizeof(app_event_t)) {
		QOSMGMT_ERROR("Invalid received bytes length %d\n", len);
		goto exit;
	}

	QOSMGMT_PRPKT("APPEVENT REVD Raw", (uchar *)buffer, len);

	app_event = (app_event_t *)buffer;

	switch (app_event->h.event_id) {
		case APP_E_WBD_SLAVE_AGENT_STATUS_CHANGED:
		{
			app_event_wbd_agent_status_changed_t *agent_data = NULL;

			if (!I5_IS_MULTIAP_CONTROLLER(qosmgmt->multiap_mode)) {
				break;
			}

			agent_data = (app_event_wbd_agent_status_changed_t *)&app_event->data[0];

			QOSMGMT_DEBUG("AGENT["MACDBG"] status: %s\n",
				MAC2STRDBG(&agent_data->device_id),
				(agent_data->status == MAP_AGENT_ADDED) ? "ADDED" : "REMOVED");

			if (agent_data->status == MAP_AGENT_ADDED) {
				qosmgmt_mesh_agent_add(qosmgmt, &agent_data->device_id);
			}

			if (qosmgmt->sh)
				sh_utils_process_agent_event(qosmgmt->sh, agent_data);
		}
		break;

		case APP_E_WBD_SLAVE_CLIENT_STATUS_CHANGED:
		{
			app_event_wbd_client_status_changed_t *client_data;

			client_data = (app_event_wbd_client_status_changed_t *)&app_event->data[0];
			QOSMGMT_DEBUG("STA["MACDBG"] status: %s\n",
				MAC2STRDBG(&client_data->sta_addr),
				(client_data->status == MAP_CLIENT_ADDED) ? "ADDED" : "REMOVED");

			if (I5_IS_MULTIAP_CONTROLLER(qosmgmt->multiap_mode)) {
				if (qosmgmt->sh)
					sh_utils_process_client_event(qosmgmt->sh, client_data);

				if (client_data->status == MAP_CLIENT_REMOVED) {
					qosmgmt_mesh_sta_delete(qosmgmt,
						client_data->sta_addr.octet);
					if (qosmgmt->flowring_exp_enb) {
						qosmgmt_rsb_delete(qosmgmt,
							client_data->sta_addr.octet);
					}
				}
			} else if (client_data->status == MAP_CLIENT_REMOVED) {
				qm_sta_entry_t *sta_e;
				sta_e = qosmgmt_get_sta_entry(client_data->sta_addr.octet, NULL,
					FALSE);
				if (sta_e) {
					if ( DSCP_POLICY_ENAB(sta_e->sta_cap)) {
						qosmgmt_policy_del_all(sta_e);
						qm_sta_list.policy_sta_count--;
						sta_e->sta_cap &= (~WL_QOSMGMT_DSCP_POLICY);
					}

					/* Free station entry if sta_cap is zero */
					qosmgmt_free_sta_entry(sta_e->ea.octet);
				}
			}
		}
		break;

		case APP_E_WBD_SLAVE_CONTROLLER_STATUS_CHANGED:
		{
			app_event_wbd_controller_status_changed_t *controller_data =
				(app_event_wbd_controller_status_changed_t *)&app_event->data[0];

			QOSMGMT_DEBUG("Controller["MACDBG"] status: %s\n",
				MAC2STRDBG(&controller_data->device_id),
				(controller_data->status == MAP_CONTROLLER_ADDED)
				? "ADDED" : "REMOVED");

			if (qosmgmt->sh)
				sh_utils_process_controller_event(qosmgmt->sh,
						controller_data);
		}
		break;
		case APP_E_WBD_SLAVE_CLIENT_PATH_CHANGED:
		{
			if (qosmgmt->flowring_exp_enb) {
				app_event_wbd_client_path_changed_t *client_path =
					(app_event_wbd_client_path_changed_t *)&app_event->data[0];

				QOSMGMT_DEBUG("Remote STA["MACDBG"] %s BH_STA["MACDBG"]\n",
					MAC2STRDBG(&client_path->sta_addr),
					(client_path->status == MAP_CLIENT_ADDED)
					? "Added to" : "Removed from",
					MAC2STRDBG(&client_path->bh_addr));

				if (client_path->status == MAP_CLIENT_ADDED) {
					qosmgmt_rsb_add(qosmgmt, client_path, FALSE);
				} else if (client_path->status == MAP_CLIENT_REMOVED) {
					qosmgmt_rsb_delete(qosmgmt, client_path->sta_addr.octet);
				} else {
					QOSMGMT_ERROR("Unsupported path change status: %d\n",
						client_path->status);
				}
			}
		}
		break;

		default:
		break;
	}

exit:
	if (buffer) {
		MFREE(buffer);
	}
	return;
}

#define RSB_ADD_RETRY_INTERVAL_SEC	1
#define RSB_ADD_TRY_LIMIT		5
void
qm_retry_rsb_add(bcm_usched_handle *hdl, void *arg)
{
	qosmgmt_t *qosmgmt = (qosmgmt_t *)arg;
	qm_rsb_update_t *curr, *prev = NULL;
	int ret;
	time_t now = time(NULL);
	BCM_USCHED_STATUS status;

	ASSERT(qosmgmt->flowring_exp_enb);
	ASSERT(qosmgmt->rsb_update);
	curr = qosmgmt->rsb_update;

	while (curr) {
		if (now < curr->time_stamp + RSB_ADD_RETRY_INTERVAL_SEC) {
			/* Wait RSB_ADD_RETRY_INTERVAL_SEC to retry any entry */
			prev = curr;
			curr = curr->next;
			continue;
		}
		curr->try_count++;
		QOSMGMT_DEBUG("Try %d RSB ADD for client: "MACF"\n", curr->try_count,
			ETHER_TO_MACF(curr->updated_path.sta_addr));

		ret = qosmgmt_rsb_add(qosmgmt, &curr->updated_path, TRUE);
		if (ret == BCME_OK) {
			/* Delink and free this entry */
			if (prev == NULL) {
				qosmgmt->rsb_update = curr->next;
				MFREE(curr);
				curr = qosmgmt->rsb_update;

			} else {
				prev->next = curr->next;
				MFREE(curr);
				curr = prev->next;
			}
		} else {
			if (curr->try_count > RSB_ADD_TRY_LIMIT) {
				QOSMGMT_ERROR("WDS_STA IOVAR failed for EA: "MACF" after %d try\n",
					ETHER_TO_MACF(curr->updated_path.sta_addr),
					RSB_ADD_TRY_LIMIT);
				/* Delink and free this entry */
				if (prev == NULL) {
					qosmgmt->rsb_update = curr->next;
					MFREE(curr);
					curr = qosmgmt->rsb_update;
				} else {
					prev->next = curr->next;
					MFREE(curr);
					curr = prev->next;
				}
			} else {
				curr->time_stamp = now;
				prev = curr;
				curr = curr->next;
			}
		}
	}
	if(!qosmgmt->rsb_update) {
		/* There is no more RSB retry entry in the list. Stop timer */
		status = bcm_usched_remove_timer(qosmgmt->usched_hdl,
			 qm_retry_rsb_add, (void *)qosmgmt);
		if (status != BCM_USCHEDE_OK) {
			QOSMGMT_ERROR("Failed to stop RSB retry timer\n");
			return;
		}
	}
}

static int
qosmgmt_rsb_add(qosmgmt_t *qosmgmt, app_event_wbd_client_path_changed_t *client_path, bool retry)
{
	char ioctl_buf[WLC_IOCTL_SMLEN];
	char wds_ifname[IFNAMSIZ];
	wlc_wds_rsflow_config_t *wds_sta;
	int buflen;
	int ret = BCME_ERROR;
	BCM_USCHED_STATUS status;
	qm_rsb_update_t *new;
	uint8 *ret_ptr;
	int32 rsb_add_status;

	/* Qosmgmt init and MLO bsscfg init are asynchorous. It is possible that bh_ifname are
	 * not populated at the time of qosmgmt init. In that case bh_ifname[0] will be NULL.
	 * If so, attempt to get bh_ifname one more time.
	 */

	ASSERT(qosmgmt->flowring_exp_enb);
	if (!qosmgmt->if_list[0]) {
		QOSMGMT_ERROR("Interface list empty!!\n");
		qosmgmt_get_iflist(qosmgmt->if_list, sizeof(qosmgmt->if_list));
	}

	if (!qosmgmt->bh_ifname[0][0]) {
		qosmgmt_update_iflist(qosmgmt);
		if (qosmgmt_get_bh_ifname(qosmgmt) == BCME_OK) {
			QOSMGMT_INFO("Got BH AP ifname in retry. non-MLO/MAP: %s, AAP[0]: %s "
				"AAP[1]: %s\n", qosmgmt->bh_ifname[0],qosmgmt->bh_ifname[1],
				qosmgmt->bh_ifname[2]);
		} else {
			QOSMGMT_ERROR("Failed to find back haul AP interface\n");
			return BCME_ERROR;
		}
	}

	/* Call IOVAR to create remote station control block (RSB) */
	bzero(ioctl_buf, sizeof(ioctl_buf));
	strlcpy(ioctl_buf, "wds_sta", sizeof(ioctl_buf));
	ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
	buflen = strlen(ioctl_buf) + 1;
	wds_sta = (wlc_wds_rsflow_config_t *)(ioctl_buf + buflen);
	ret_ptr = (uint8 *)wds_sta;
	wds_sta->cmd = WDSSTA_CFG_CMD_ADD;
	eacopy(&client_path->sta_addr, &wds_sta->sta_ea);

	bzero(wds_ifname, sizeof(wds_ifname));
	ret = qosmgmt_get_wds_if_name(qosmgmt, wds_ifname, sizeof(wds_ifname),
		&client_path->bh_addr);
	if (ret != BCME_OK) {
		QOSMGMT_INFO("Client: "MACF" not found in a FRE capable BH AP's WDS IF\n",
			ETHER_TO_MACF(client_path->sta_addr));
		return ret;
	}

	ret = wl_ioctl(wds_ifname, WLC_SET_VAR, ioctl_buf, WLC_IOCTL_SMLEN);
	if (ret != BCME_OK) {
		QOSMGMT_ERROR("wds_sta IOVAR error: %d\n", ret);
		return ret;
	}

	/* Check add status */
	rsb_add_status = dtoh32(*(int32 *)ret_ptr);
	QOSMGMT_INFO("RSB add status: %d ret: %d\n", rsb_add_status, ret);
	if (rsb_add_status == BCME_OK) {
		qosmgmt_rsb_apply_llapi(qosmgmt, wds_ifname, &client_path->sta_addr);
	} else if(rsb_add_status == BCME_TRY_AGAIN) {
		if (!retry) {
			/* New add request. Retry RSB add after RSB_ADD_RETRY_INTERVAL_SEC */
			QOSMGMT_DEBUG("Client:" MACF " is associated. Retry RSB add in %d sec\n",
				ETHER_TO_MACF(client_path->sta_addr), RSB_ADD_RETRY_INTERVAL_SEC);

			new = MALLOCZ(sizeof(*new));
			if (new == NULL) {
				QOSMGMT_ERROR("WDS_STA IOVAR failed EA: "MACF" No mem to retry\n",
					ETHER_TO_MACF(client_path->sta_addr));
				return BCME_NOMEM;
			}
			new->try_count = 1;
			new->time_stamp = time(NULL);
			if (memcpy_s((void *)&new->updated_path, sizeof(new->updated_path),
				client_path, sizeof(app_event_wbd_client_path_changed_t))) {
				QOSMGMT_ERROR("Memcpy error: %s\n", strerror(errno));
				MFREE(new);
				return BCME_ERROR;
			}
			if (!qosmgmt->rsb_update) {
				/* Retry list is empty.  Start timer */
				status = bcm_usched_add_timer(qosmgmt->usched_hdl,
					RSB_ADD_RETRY_INTERVAL_SEC * 1000 * 1000, TRUE,
					 qm_retry_rsb_add, (void *)qosmgmt);
				if (status != BCM_USCHEDE_OK) {
					QOSMGMT_ERROR("Failed to add timer for RSB add retry\n");
					MFREE(new);
					return ret;
				}
				qosmgmt->rsb_update = new;
			} else {
				/* Link the new entry at the head */
				new->next = qosmgmt->rsb_update;
				qosmgmt->rsb_update = new;
			}
		}
	} else {
		QOSMGMT_ERROR("Add iovar return: %d \n", rsb_add_status);
	}

	return rsb_add_status;
}

int
qosmgmt_get_wds_iflist(qosmgmt_t *qosmgmt, char *buffer, int buflen)
{
	int i, j, l = 0, if_count = 0;
	char ioctl_buf[WLC_IOCTL_MEDLEN];
	struct dwds_maclist *dwds_maclist;
	uint max = DWDS_MAX_IF_COUNT;
	struct wds_client_info *client_info;
	uint16 data_offset;
	int ret = BCME_OK;

	bzero(buffer, buflen);

	/* Loop over all BH AP interfaces. In case of MLO AP, there will be one BH AP IF per active
	 * link. For non-MLO AP there will be only one BH AP IF in the entire device.
	 */
	for (i = 0; i < WL_MAXRADIOS; i++) {
		if (qosmgmt->bh_ifname[i][0] == 0) {
			/* No more active BH link */
			break;
		}
		bzero(ioctl_buf, WLC_IOCTL_MEDLEN);
		dwds_maclist = (struct dwds_maclist *) ioctl_buf;
		dwds_maclist->count = htod16(max);
		ret = wl_ioctl(qosmgmt->bh_ifname[i], WLC_GET_DWDSLIST, dwds_maclist,
			sizeof(ioctl_buf));
		QOSMGMT_IOVAR_ASSERT(qosmgmt->bh_ifname[i], "WLC_GET_DWDSLIST", ret);
		dwds_maclist->count = dtoh16(dwds_maclist->count);
		data_offset = dtoh16(dwds_maclist->data_offset);
		client_info = (struct wds_client_info *)((uint8 *)dwds_maclist + data_offset);
		QOSMGMT_INFO("WLC_GET_DWDSLIST count %d\n", dwds_maclist->count);
		for (j = 0; j < dwds_maclist->count; j++) {
			QOSMGMT_INFO("wds IF num: %d, name: %s\n",
				if_count + j + 1, qosmgmt->bh_ifname[i]);
			l += snprintf(buffer + l, buflen - l, " %s",
				client_info[j].ifname);
		}
		if_count += dwds_maclist->count;
	}
	QOSMGMT_INFO("Total count of wds IF %d\n", if_count);
	return ret;
}

int
qosmgmt_get_wds_if_name(qosmgmt_t *qosmgmt, char *wds_ifname, int ifname_len,
	struct ether_addr *wds_ea)
{
	int i, j;
	char ioctl_buf[WLC_IOCTL_MEDLEN];
	struct dwds_maclist *dwds_maclist;
	uint max = DWDS_MAX_IF_COUNT;
	struct wds_client_info *client_info;
	uint16 data_offset;
	int ret;

	/* Loop over all BH AP interfaces. In case of MLO AP, there will be one BH AP IF per active
	 * link. For non-MLO AP there will be only one BH AP IF in the device.
	 */
	for (i = 0; i < WL_MAXRADIOS; i++) {
		if (!qosmgmt->flowring_exp_cap[i]) {
			QOSMGMT_INFO("Skip searching non-FRE cap IF: wl%d\n", i);
			continue;
		}
		if (qosmgmt->bh_ifname[i][0] == 0) {
			/* No more active BH link */
			break;
		}
		bzero(ioctl_buf, WLC_IOCTL_MEDLEN);
		dwds_maclist = (struct dwds_maclist *) ioctl_buf;
		dwds_maclist->count = htod16(max);
		ret = wl_ioctl(qosmgmt->bh_ifname[i], WLC_GET_DWDSLIST, dwds_maclist,
			sizeof(ioctl_buf));
		QOSMGMT_IOVAR_ASSERT(qosmgmt->bh_ifname[i], "WLC_GET_DWDSLIST", ret);
		dwds_maclist->count = dtoh16(dwds_maclist->count);
		data_offset = dtoh16(dwds_maclist->data_offset);
		client_info = (struct wds_client_info *)((uint8 *)dwds_maclist + data_offset);
		QOSMGMT_INFO("WLC_GET_DWDSLIST count %d\n", dwds_maclist->count);
		for (j = 0; j < dwds_maclist->count; j++) {
			if(client_info[j].ifname[0] == 0) {
				/* AAP's WDS SCB. No interface name */
				continue;
			}
			QOSMGMT_INFO("wds IF name: %s ea: "MACF"\n", client_info[j].ifname,
				ETHER_TO_MACF(client_info[j].ea));
			if (!eacmp(wds_ea, &client_info[j].ea)) {
				if (memcpy_s((void *)wds_ifname, ifname_len, client_info[j].ifname,
					sizeof(client_info[j].ifname))) {
					QOSMGMT_ERROR("Memcpy error: %s\n", strerror(errno));
					return BCME_ERROR;
				}
				return BCME_OK;
			}
		}
	}
	return BCME_ERROR;
}

/* RSB delete function will be called only when:
 * 1. Auth sequence number is 1. Bescause driver creates SCB at seq == 1.
 * 2. If the bsscfg of assocaited IF is front haul AP.
 */

void
qosmgmt_attempt_rsb_del(qosmgmt_t *qosmgmt, char *event_data, char *ifname, struct ether_addr *sta)
{
	uint8 cmd_buf[WLC_IOCTL_SMLEN];
	struct dot11_auth *auth = (struct dot11_auth *)event_data;
	int auth_seq  = ltoh16(auth->seq);
	uint32 multiap_flag;
	int ret;

	QOSMGMT_INFO("Auth seq: %d\n", auth_seq);
	if (auth_seq != 1)
		return;

	bzero(cmd_buf, sizeof(cmd_buf));
	strlcpy((char *)cmd_buf, "map", sizeof(cmd_buf));
	ret = wl_ioctl(ifname, WLC_GET_VAR, cmd_buf, sizeof(cmd_buf));
	if (ret < 0) {
		QOSMGMT_ERROR("map IOVAR failed\n");
		return;
	}
	multiap_flag = dtoh32(*(uint32 *)cmd_buf);

	if (!(multiap_flag & IEEE1905_MAP_FLAG_FRONTHAUL)) {
		/* Not a front haul AP */
		QOSMGMT_INFO("multiap_flag: 0x%x. %s is not FH SSID\n", multiap_flag, ifname);
		return;
	}

	/* Apply RSB delete on BH AP IFs */
	qosmgmt_rsb_delete(qosmgmt, sta->octet);
}

static void
qosmgmt_rsb_delete(qosmgmt_t *qosmgmt, const uint8 *rsb_ea)
{
	int i;
	char ioctl_buf[WLC_IOCTL_SMLEN];
	int buflen;
	wlc_wds_rsflow_config_t *wds_sta;
	int ret;
	BCM_USCHED_STATUS status;
	qm_rsb_update_t *curr = qosmgmt->rsb_update, *prev = NULL;
	int32 rsb_del_status;
	uint8 *ret_ptr;

	ASSERT(qosmgmt->flowring_exp_enb);
	/* Check if RSB present in the retry list. If so delete it */
	while (curr) {
		if (!eacmp(&curr->updated_path.sta_addr, rsb_ea)) {
			if (prev == NULL) {
				qosmgmt->rsb_update = curr->next;
			} else {
				prev->next = curr->next;
			}
			MFREE(curr);

			if(!qosmgmt->rsb_update) {
				/* There is no more RSB in the retry list. Stop timer */
				status = bcm_usched_remove_timer(qosmgmt->usched_hdl,
					 qm_retry_rsb_add, (void *)qosmgmt);
				if (status != BCM_USCHEDE_OK) {
					QOSMGMT_ERROR("Failed to stop RSB retry timer\n");
					return;
				}
			}
			break;
		}
		prev = curr;
		curr = curr->next;
	}

	QOSMGMT_DEBUG("Delete RSB of client:" MACF " from IF: %s %s %s \n", ETHERP_TO_MACF(rsb_ea),
		qosmgmt->bh_ifname[0], qosmgmt->bh_ifname[1], qosmgmt->bh_ifname[2]);

	/* Call delete IOVAR on BH AP IFs. Iterate over all IFs and call iovar if the IF is BH AP.
	 * Exit from the loop if return status OK. Meaning, a RSB was found on the IF and it was
	 * deleted. No need to continue anymore.
	 */
	for (i = 0; i < WL_MAXRADIOS; i++) {
		if (!qosmgmt->flowring_exp_cap[i]) {
			QOSMGMT_INFO("Skip RSB delete attemp in non-FRE cap wl%d\n", i);
			continue;
		}
		if (qosmgmt->bh_ifname[i][0] == 0) {
			/* No more active MLO link */
			break;
		}
		bzero(ioctl_buf, sizeof(ioctl_buf));
		strlcpy(ioctl_buf, "wds_sta", sizeof(ioctl_buf));
		ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
		buflen = strlen(ioctl_buf) + 1;
		wds_sta = (wlc_wds_rsflow_config_t *)(ioctl_buf + buflen);
		ret_ptr = (uint8 *)wds_sta;
		wds_sta->cmd = WDSSTA_CFG_CMD_DEL;
		eacopy(rsb_ea, &wds_sta->sta_ea);

		ret = wl_ioctl(qosmgmt->bh_ifname[i], WLC_SET_VAR, ioctl_buf, WLC_IOCTL_SMLEN);
		if (ret != BCME_OK) {
			QOSMGMT_ERROR("IOVAR error");
			continue;
		}
		/* Check delete status */
		rsb_del_status = dtoh32(*(int32 *)ret_ptr);
		QOSMGMT_INFO("RSB delete status: %d\n", rsb_del_status);
		if (rsb_del_status == BCME_OK) {
			QOSMGMT_INFO("Deleted RSB\n");
			return;
		}
	}
	if (i == 0) {
		QOSMGMT_ERROR("Failed to del RSB:" MACF ". No BH IF found \n",
			ETHERP_TO_MACF(rsb_ea));
	}

	QOSMGMT_INFO("RSB not found.\n");
	return;
}

/* Apply LLAPI as needed. Get station entry. If it does not exist return.
 * If it does exist update ifname and call iovar.
 */
static void
qosmgmt_rsb_apply_llapi(qosmgmt_t *qosmgmt, char *wds_ifname, struct ether_addr *rsb_ea)
{
	qm_sta_entry_t *sta_e = NULL;
	qm_lsa_params_t *ll_params;
	qm_llapi_entry_t *llapi_e;
	int ret;

	sta_e = qosmgmt_get_sta_entry(rsb_ea->octet, NULL, FALSE);
	if (!sta_e) {
		QOSMGMT_INFO("Station entry does not exits\n");
		return;
	}

	/* overwrite of ifname will cover the case where station entry previously existed
	 * but ifname has changed. It will overwrite remote ifname with wdsX ifname.
	 */
	strlcpy(sta_e->ifname, wds_ifname, IFNAMSIZ);

	/* Apply LLAPI IOVAR if any */
	llapi_e = sta_e->llapi_list;
	while (llapi_e) {
		ll_params = &llapi_e->ll_params;
		QOSMGMT_INFO("LLAPI ADD MAC:" MACF ", dir:%s, tid:%d, min:%d, max:%d, "
				"mean:%d, srcid:%d\n",
				ETHER_TO_MACF(ll_params->ea),
				(ll_params->dir == LSA_DL) ? "dl" : "ul",
				ll_params->tid,
				ll_params->min_servintrvl,
				ll_params->max_servintrvl,
				ll_params->mean_datarate,
				ll_params->src_id);

		ret = qosmgmt_apply_llapi(qosmgmt, wds_ifname, rsb_ea, WL_LSA_CMD_LSA_ADD,
			ll_params);
		if (ret	!= BCME_OK) {
			QOSMGMT_ERROR("returned with error code: %d\n", ret);
			break;
		}
		llapi_e = llapi_e->next;
	}
}

int
qosmgmt_get_bh_ifname(qosmgmt_t *qosmgmt)
{
	char ifname[IFNAMSIZ], *next;
	uint8 cmd_buf[WLC_IOCTL_SMLEN];
	uint32 multiap_flag, mlo_unit;
	int ret = BCME_ERROR;
	int i, non_mlo_start_idx;
	int non_mlo_bh_idx = 0;	/* non MLO Backhaul AP counter */
	int max_mlo_unit = 0;
	bool mlo_backhaul = FALSE;
	char non_mlo_bh_ifname[WL_MAXRADIOS][IFNAMSIZ];

	bzero(qosmgmt->bh_ifname, sizeof(qosmgmt->bh_ifname));
	bzero(non_mlo_bh_ifname, sizeof(non_mlo_bh_ifname));
	foreach(ifname, qosmgmt->if_list, next) {
		ASSERT(non_mlo_bh_idx + max_mlo_unit < WL_MAXRADIOS);
		if (non_mlo_bh_idx + max_mlo_unit >= WL_MAXRADIOS) {
			ret = BCME_ERROR;
			goto fail;
		}

		/* Check multi AP flag */
		bzero(cmd_buf, sizeof(cmd_buf));
		strlcpy((char *)cmd_buf, "map", sizeof(cmd_buf));
		ret = wl_ioctl(ifname, WLC_GET_VAR, cmd_buf, sizeof(cmd_buf));
		if (ret < 0) {
			QOSMGMT_ERROR("map iovar failed on IF: %s err: %d", ifname, ret);
			goto fail;
		}
		multiap_flag = dtoh32(*(uint32 *)cmd_buf);

		if ((!(multiap_flag & IEEE1905_MAP_FLAG_BACKHAUL)) ||
			(multiap_flag & IEEE1905_MAP_FLAG_STA)) {
			/* Not a Back haul AP */
			continue;
		}
		if (qosmgmt_get_iface_mlo_enab(qosmgmt, ifname) == TRUE) {
			/* MLO interface. Find out mlo unit */
			mlo_backhaul = TRUE;
			bzero(cmd_buf, sizeof(cmd_buf));
			strlcpy((char *)cmd_buf, "mlo_unit", sizeof(cmd_buf));
			ret = wl_ioctl(ifname, WLC_GET_VAR, cmd_buf, sizeof(cmd_buf));
			if (ret < 0) {
				QOSMGMT_ERROR("mlo_unit iovar failed on IF: %s err: %d", ifname,
					ret);
				goto fail;
			}
			mlo_unit = dtoh32(*(uint32 *)cmd_buf);
			QOSMGMT_INFO("BH AP IF: %s mlo_unit: %d\n", ifname, mlo_unit);
			ASSERT(mlo_unit < WL_MAXRADIOS);
			if (mlo_unit >= WL_MAXRADIOS) {
				QOSMGMT_ERROR("mlo_unit %d out of range on IF: %s\n",
					mlo_unit, ifname);
				ret = BCME_ERROR;
				goto fail;
			}
			strlcpy(qosmgmt->bh_ifname[mlo_unit], ifname, IFNAMSIZ);
			if (mlo_unit > max_mlo_unit) {
				max_mlo_unit = mlo_unit;
			}
		} else {
			/* non MLO link */
			QOSMGMT_INFO("BH AP IF: %s is non-MLO\n", ifname);
			strlcpy(non_mlo_bh_ifname[non_mlo_bh_idx++], ifname, IFNAMSIZ);
		}
	}

	non_mlo_start_idx = 0;
	if (mlo_backhaul) {
		non_mlo_start_idx = max_mlo_unit + 1;
	}

	for (i = 0; i < non_mlo_bh_idx; i++) {
		strlcpy(qosmgmt->bh_ifname[non_mlo_start_idx + i], non_mlo_bh_ifname[i], IFNAMSIZ);
	}

	if (!qosmgmt->bh_ifname[0][0]) {
		/* At least one interface must be backhaul AP */
		QOSMGMT_INFO("Failed to find BH AP interface\n");
		ret = BCME_NOTFOUND;
	}

fail:
	if (ret != BCME_OK) {
		bzero(qosmgmt->bh_ifname, sizeof(qosmgmt->bh_ifname));
	}
	return ret;
}
