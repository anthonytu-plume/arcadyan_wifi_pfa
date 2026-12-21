/*
 * QoS Management - mscs include file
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
 * $Id: qm_mscs.h $
 */

#ifndef _qm_mscs_h_
#define _qm_mscs_h_

#include "qm_main.h"

#ifndef BCM_QOSMGMT_MSCS_DISABLED
int qosmgmt_process_mscs_request(qosmgmt_t *qosmgmt, char *ifname, void *data,
	uint32 datalen, const uint8 *da);
int qosmgmt_process_mscs_assoc(qosmgmt_t *qosmgmt, char *ifname, void *data,
	uint32 datalen, const uint8 *da);
int qosmgmt_process_mscs_terminate(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da);

int qosmgmt_process_mscs_ie(qosmgmt_t *qosmgmt, char *ifname, void *data,
	uint32 datalen, const uint8 *da);
#ifdef RESTORE_STA_MSCS
int qosmgmt_restore_sta_mscs_ie(qosmgmt_t *qosmgmt, char *ifname, const uint8 *mac);
#endif /* RESTORE_STA_MSCS */
bool qosmgmt_get_mscs_disallowed_list(qosmgmt_t *qosmgmt);
int qosmgmt_iptables_mscs_cmd(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	iptables_entry_type_t type);
bool qosmgmt_mscs_external_add(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e, wl_qosmgmt_map_t reason);
bool qosmgmt_mscs_external_del(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	wl_qosmgmt_map_t reason);
void qosmgmt_clear_mscs_iptables_all_entries(qosmgmt_t *qosmgmt);
int qosmgmt_auto_mscs_update(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da);
#else
static inline int qosmgmt_process_mscs_request(qosmgmt_t *qosmgmt, char *ifname,
	void *data, uint32 datalen, const uint8 *da)
{
	return BCME_OK;
}

static inline int qosmgmt_process_mscs_assoc(qosmgmt_t *qosmgmt, char *ifname,
	void *data, uint32 datalen, const uint8 *da)
{
	return BCME_OK;
}

static inline int qosmgmt_process_mscs_terminate(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *da)
{
	return BCME_OK;
}

static inline int qosmgmt_process_mscs_ie(qosmgmt_t *qosmgmt, char *ifname,
	void *data, uint32 datalen, const uint8 *da)
{
	return BCME_OK;
}
#ifdef RESTORE_STA_MSCS
static inline int qosmgmt_restore_sta_mscs_ie(qosmgmt_t *qosmgmt, char *ifname,
	const uint8 *mac)
{
	return BCME_OK;
}
#endif /* RESTORE_STA_MSCS */
static inline void qosmgmt_clear_mscs_iptables_all_entries(qosmgmt_t *qosmgmt)
{
	return;
}
static inline bool qosmgmt_mscs_external_add(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	wl_qosmgmt_map_t reason)
{
	return TRUE;
}
static inline bool qosmgmt_mscs_external_del(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	wl_qosmgmt_map_t reason)
{
	return TRUE;
}
static inline int qosmgmt_iptables_mscs_cmd(qosmgmt_t *qosmgmt, qm_sta_entry_t *sta_e,
	iptables_entry_type_t type)
{
	return TRUE;
}
static inline bool qosmgmt_get_mscs_disallowed_list(qosmgmt_t *qosmgmt)
{
	return TRUE;
}
static inline int qosmgmt_auto_mscs_update(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da)
{
	return BCME_OK;
}
#endif /* BCM_QOSMGMT_MSCS_DISABLED */
#endif /* _qm_mscs_h_ */
