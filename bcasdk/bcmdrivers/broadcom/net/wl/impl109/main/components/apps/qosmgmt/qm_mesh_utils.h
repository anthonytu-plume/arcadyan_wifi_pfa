/*
 * QoS Management - Smart Mesh utilities include file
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
 * $Id: qm_mesh_utils.h $
 */

#ifndef _qm_mesh_utils_h_
#define _qm_mesh_utils_h_

#include "i5api.h"
#include "ieee1905.h"
#include "ieee1905_message.h"
#include "i5ctl.h"
#include "appeventd.h"
#include "appeventd_wbd.h"

struct qm_ifinfo {
	char ifname[IFNAMSIZ];
	struct ether_addr ea;
};

typedef struct qm_maclist {
	uint32 count;        /**< number of MAC addresses */
	struct qm_ifinfo ifinfo[1];   /**< variable length array of interface info */
} qm_maclist_t;

#define MESH_FLAG_AGENT			0x00000001
#define MESH_FLAG_CONTROLLER		0x00000002
#define MESH_FLAG_ALMAC			0x00000004
#define MESH_FLAG_FHMAC			0x00000008
#define MESH_FLAG_BHMAC			0x00000010

#define MAP_MAX_REPATERS	(MAP_MAX_AGENT_COUNT - 1)
#define DWDS_MAX_IF_COUNT	MAP_MAX_REPATERS

int qosmgmt_mesh_socket_init(qosmgmt_t *qosmgmt, int port_no);

void process_mesh_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry);
void process_appevent_sock(bcm_usched_handle *handle, void *arg, bcm_usched_fds_entry_t *entry);

void qosmgmt_mesh_dump_entries();

int qosmgmt_mesh_get_agent_list(qm_maclist_t *maclist);
int qosmgmt_mesh_get_almac(struct ether_addr *almac);
int qosmgmt_mesh_send_hldata(qosmgmt_t *qosmgmt, int cmd, struct ether_addr *ea,
	char *data, int len);
int qosmgmt_mesh_is_neighbor(struct ether_addr *almac);
int qosmgmt_get_wds_iflist(qosmgmt_t *qosmgmt, char *buffer, int buflen);
bool qosmgmt_get_bh_ifname(qosmgmt_t *qosmgmt);
void qosmgmt_attempt_rsb_del(qosmgmt_t *qosmgmt, char *event_data, char *ifname,
	struct ether_addr *sta);

#endif /* _qm_mesh_utils_h_ */
