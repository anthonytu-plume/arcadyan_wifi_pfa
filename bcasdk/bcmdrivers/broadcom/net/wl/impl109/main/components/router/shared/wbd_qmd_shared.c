/*
 * Broadcom Home Gateway Reference Design
 * Broadcom Wi-Fi SmartMesh & QoS Management
 * shared IPC definitions & functions
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: wbd_qmd_shared.c 764858 2018-06-06 13:27:56Z $
 */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <net/if.h>
#include <sys/types.h>

#include <typedefs.h>

#include "socket_utils.h"
#include "wbd_qmd_shared.h"

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#endif /* ARRAYSIZE */

#ifdef WBD_QMD_PRINT_ENB
#define WBD_QMD_PRINT(fmt, arg...) \
	printf("WBD_QMD-SHARED >> %s(%d) : "fmt, __FUNCTION__, __LINE__, ##arg)
#else
#define WBD_QMD_PRINT(fmt, arg...)
#endif /* WBD_QMD_PRINT_ENB */

/* ============================================================================ */
/* ------------------  Direction : SmartMesh Agent to QMD  -------------------- */

/* IPC Command ID + Name of IPC Command */
typedef struct wbd_qmd_ipc_cmd {
	wbd_qmd_ipc_cmd_type_t cmd_id;
	char* cmd_name;
} wbd_qmd_ipc_cmd_t;

/* MAP of < IPC Command ID > : < IPC Command Name > */
static wbd_qmd_ipc_cmd_t g_wbd_qmd_ipc_cmds[] = {
	{WBD_TO_QMD_MSCS_SUCCESS,		"WBD_TO_QMD_MSCS_SUCCESS"},
	{WBD_TO_QMD_MSCS_UNSOLICITED_RESP,	"WBD_TO_QMD_MSCS_UNSOLICITED_RESP"},
	{WBD_TO_QMD_SCS_SUCCESS,		"WBD_TO_QMD_SCS_SUCCESS"},
	{WBD_TO_QMD_SCS_UNSOLICITED_RESP,	"WBD_TO_QMD_SCS_UNSOLICITED_RESP"},
	{WBD_TO_QMD_DSCP_POLICY_UPDATE,		"WBD_TO_QMD_DSCP_POLICY_UPDATE"},
	{WBD_TO_QMD_POLICY_UPDATE,		"WBD_TO_QMD_POLICY_UPDATE"}
};

/* Agent to QMD : Gets the Name of IPC Command from the IPC Command ID */
const char*
wbd_qmd_ipc_get_command_name(const wbd_qmd_ipc_cmd_type_t id)
{
	if (id < ARRAYSIZE(g_wbd_qmd_ipc_cmds)) {
		return g_wbd_qmd_ipc_cmds[id].cmd_name;
	}

	return "";
}
/* ============================================================================ */

/* ============================================================================ */
/* ------------------  Direction : QMD to SmartMesh Agent  -------------------- */

/* IPC Command ID + Name of IPC Command */
typedef struct qmd_wbd_ipc_cmd {
	qmd_wbd_ipc_cmd_type_t cmd_id;
	char* cmd_name;
} qmd_wbd_ipc_cmd_t;

/* MAP of < IPC Command ID > : < IPC Command Name > */
static qmd_wbd_ipc_cmd_t g_qmd_wbd_ipc_cmds[] = {
	{QMD_TO_WBD_MSCS_SUCCESS,		"QMD_TO_WBD_MSCS_SUCCESS"},
	{QMD_TO_WBD_MSCS_UNSOLICITED_RESP,	"QMD_TO_WBD_MSCS_UNSOLICITED_RESP"},
	{QMD_TO_WBD_SCS_SUCCESS,		"QMD_TO_WBD_SCS_SUCCESS"},
	{QMD_TO_WBD_SCS_UNSOLICITED_RESP,	"QMD_TO_WBD_SCS_UNSOLICITED_RESP"}
};

/* QMD to Agent : Gets the Name of IPC Command from the IPC Command ID */
const char*
qmd_wbd_ipc_get_command_name(const qmd_wbd_ipc_cmd_type_t id)
{
	if (id < ARRAYSIZE(g_qmd_wbd_ipc_cmds)) {
		return g_qmd_wbd_ipc_cmds[id].cmd_name;
	}

	return "";
}
/* ============================================================================ */

/* Common : Loopback IP address */
#define WBD_QMD_LOOPBACK_IP	"127.0.0.1"

/* Common : Encode Generic IPC Command Header */
void
wbd_qmd_ipc_encode_cmd_hdr(wbd_qmd_ipc_cmd_hdr_t *in_cmd_hdr,
	unsigned short in_version, unsigned char in_cmd_id, unsigned int in_len)
{
	bzero(in_cmd_hdr, sizeof(*in_cmd_hdr));
	in_cmd_hdr->version = in_version;
	in_cmd_hdr->cmd_id = in_cmd_id;
	in_cmd_hdr->len = in_len;
}

/* Common : Send IPC Command Data */
int
wbd_qmd_ipc_send_data(int port_no, unsigned char *ipc_data, unsigned int ipc_data_len)
{
	int ret = 0;
	int connfd = -1;

	/* Connect to the server */
	connfd = sockutils_connect_to_server(WBD_QMD_LOOPBACK_IP, port_no);
	if (connfd == -1) {
		WBD_QMD_PRINT("Failed to connect to Server Port %d\n", port_no);
		return -1;
	}

	/* Send the IPC Command Data */
	if (sockutils_send_data(connfd, (char*)ipc_data, ipc_data_len) <= 0) {
		ret = -1;
		WBD_QMD_PRINT("Failed to Send Data to Server Port %d\n", port_no);
		goto end;
	}

end:
	sockutils_close_socket(&connfd);
	return ret;
}

/* Common : Receive IPC Command Data */
int
wbd_qmd_ipc_recv_data(const int connfd, wbd_qmd_ipc_cmd_hdr_t *cmd_hdr,
	char **out_ipc_data)
{
	int totalread = 0, rcv_ret = 0;
	char *ipc_data = NULL;
	unsigned int cmd_hdr_sz = 0;

	/* Validate Args */
	if (!out_ipc_data || !cmd_hdr) {
		WBD_QMD_PRINT("Invalid Arguments\n");
		goto end;
	}

	/* Initialize out data */
	cmd_hdr_sz = sizeof(*cmd_hdr);
	*out_ipc_data = NULL;

	/* First Pass : Read socket just till Header, to Get Total Read Buffer size from Header */
	bzero(cmd_hdr, cmd_hdr_sz);
	rcv_ret = sockutils_recv_data(connfd, (unsigned char*)cmd_hdr, cmd_hdr_sz);
	WBD_QMD_PRINT("Received data Len[%d] on connfd[%d]\n", rcv_ret, connfd);

	/* Check If socket read bytes are valid or not */
	if (rcv_ret <= 0) {
		WBD_QMD_PRINT("connfd[%d]. Read Failed.\n", connfd);
		goto end;
	}
	/* Check If socket read bytes are Less than Header size */
	if (rcv_ret < cmd_hdr_sz) {
		WBD_QMD_PRINT("Doesn't contain enough data. "
			"Only %u bytes available on connfd[%d]\n",
			rcv_ret, connfd);
		goto end;
	}
	/* Check If Total IPC Buffer size is Less than Header size or Greater than Max */
	if (cmd_hdr->len < cmd_hdr_sz) {
		WBD_QMD_PRINT("connfd[%d]. IPC Buffer length[%d] < Header Size[%d]",
			connfd, cmd_hdr->len, cmd_hdr_sz);
		goto end;
	}
	if (cmd_hdr->len > USHRT_MAX) {
		WBD_QMD_PRINT("Length specified in header %u exceeds "
			"maximum expected size %u on connfd[%d]\n",
			cmd_hdr->len, USHRT_MAX, connfd);
		goto end;
	}

	/* Allocate Read Buf of size "cmd_hdr->len", Note : it includes cmd_hdr_sz as well */
	WBD_QMD_PRINT("Received data version[%d] Command[%d] Len[%u] on connfd[%d]\n",
		cmd_hdr->version, cmd_hdr->cmd_id, cmd_hdr->len, connfd);
	ipc_data = (char*)calloc(1, cmd_hdr->len);
	if (ipc_data == NULL) {
		WBD_QMD_PRINT("Failed to allocate memory of %u bytes\n", cmd_hdr->len);
		goto end;
	}

	/* Copy Header bytes to Read Buffer */
	memcpy(ipc_data, (unsigned char*)cmd_hdr, cmd_hdr_sz);
	totalread = cmd_hdr_sz;

	/* Second Pass : Read Actual data, skipping Header bytes, which we already read */
	if (cmd_hdr->len > totalread) {
		totalread += sockutils_recv_data(connfd, (unsigned char*)(&ipc_data[totalread]),
			(cmd_hdr->len - totalread));
	}

	WBD_QMD_PRINT("Read %u bytes on connfd[%d]\n", totalread, connfd);

	/* Read Socket Data Success */
	*out_ipc_data = ipc_data;
	return totalread;

end:
	if (ipc_data) {
		free(ipc_data);
		ipc_data = NULL;
	}
	return -1;
}
