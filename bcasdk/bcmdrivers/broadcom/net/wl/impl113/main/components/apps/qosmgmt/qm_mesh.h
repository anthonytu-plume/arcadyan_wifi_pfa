/*
 * QoS Management - QOSMGMT support for EASY Mesh include file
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
 * $Id: qm_mesh.h $
 */

#ifndef _qm_mesh_h_
#define _qm_mesh_h_

#include "ieee1905.h"

int qosmgmt_appevent_socket_init(qosmgmt_t *qosmgmt);

int qosmgmt_mesh_socket_init(qosmgmt_t *qosmgmt, int port_no);

void qosmgmt_send_wbd_ipc_mscs_success(qosmgmt_t *qosmgmt, void *data,
	uint32 datalen, uchar *da);

void qosmgmt_send_wbd_ipc_mscs_unsolicited_resp(qosmgmt_t *qosmgmt, void *data,
	uint32 datalen, uchar *da);

void qosmgmt_send_wbd_ipc_scs_success(qosmgmt_t *qosmgmt, uchar *descr_list_ptr,
	uint32 total_descr_len, uchar *da);

void qosmgmt_send_wbd_ipc_scs_unsolicited_resp(qosmgmt_t *qosmgmt, uchar *descr_list_ptr,
	uint32 total_descr_len, uchar *da);

void qosmgmt_mesh_agent_add(qosmgmt_t *qosmgmt, struct ether_addr *agent_mac);
void qosmgmt_mesh_sta_delete(qosmgmt_t *qosmgmt, const uint8 *da);
void process_mesh_ipc_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry);

#endif /* _qm_mesh_h_ */
