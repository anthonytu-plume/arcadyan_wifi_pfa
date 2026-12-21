/*
 * QoS Management - LLAPI support for EASY Mesh common include file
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
 * $Id: qm_llapi_cmn.h $
 */

#ifndef _qm_llapi_cmn_h_
#define _qm_llapi_cmn_h_

int qosmgmt_apply_cmd(qosmgmt_t *qosmgmt, struct sockaddr_in *clientaddr,
	socklen_t clientlen, void *pkt, int pktlen);

void qosmgmt_copy_to_llparams(qm_lsa_api_params_t *lsa_api_params,
	qm_lsa_params_t *ll_params);

void qosmgmt_copy_from_llparams(qm_lsa_params_t *ll_params,
	qm_lsa_api_params_t *lsa_api_params);

int qosmgmt_apply_llparams(qosmgmt_t *qosmgmt, int cmd,
	qm_lsa_api_params_t *lsa_api_params);

int qosmgmt_llapi_assoc_update(qosmgmt_t *qosmgmt, char *ifname,
   const uint8 *da);

qm_llapi_entry_t *qosmgmt_get_llapi_entry(qm_sta_entry_t *sta_e, ll_api_dir_t dir, uint8 tid);

void qosmgmt_dump_entries(struct bcmstrbuf *strbuf);
int qosmgmt_apply_llapi(qosmgmt_t *qosmgmt, char *ifname, struct ether_addr *ea,
	int cmd, qm_lsa_params_t *ll_params);

#ifdef BCM_QOSMGMT_MULTIAP
int qosmgmt_mesh_apply_llparams(qosmgmt_t *qosmgmt, int cmd,
	qm_lsa_api_params_t *lsa_api_params);

int qosmgmt_apply_llapi_mesh_cmd(qosmgmt_t *qosmgmt, int cmd, char *data, int len);
#endif /* BCM_QOSMGMT_MULTIAP */

#endif /* _qm_llapi_cmn_h_ */
