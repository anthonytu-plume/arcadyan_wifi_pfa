/*
 * 802.11be Multi-Link Operation - Association and Scanning Management Module.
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
 * $Id: wlc_mlo_assoc.h$
 */

#ifndef _WLC_MLO_ASSOC_H_
#define _WLC_MLO_ASSOC_H_

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <wlc_types.h>
#include <wlc_scb.h>
#include <wlc_bsscfg.h>

/* Forward declarations for private types */
typedef struct mlo_sms_assoc_param mlo_sms_assoc_param_t;

extern int wlc_mlo_repeater_check_dfs_channel_sync(wlc_info_t *wlc, wlc_bsscfg_t *cfg);

/* Converted request flags (assoc_param->converted_req_flags) */
#define MLO_ASSOC_FROM_RECONFIG	0x01	/* Request originated from reconfiguration */
#define MLO_ASSOC_FROM_SBT		0x02	/* Request originated from SBT */
#define MLO_ASSOC_FROM_CONVERSION	0x04	/* Request was converted from another format */

/* Converted request flag management */
extern void wlc_mlo_set_converted_req_flags(mlo_sms_assoc_param_t *assoc_param, uint8 flags);

/* Returns sizeof(mlo_sms_assoc_param_t) + body_len, the allocation size needed for a
 * variable-length mlo_sms_assoc_param_t with a body_len-byte trailing buffer.
 */
extern uint wlc_mlo_assoc_param_alloc_size(uint body_len);
extern void wlc_mlo_assoc_param_set_link_ids(mlo_sms_assoc_param_t *assoc_param,
	int8 rx_link_id, uint8 link_id);

/* Convert an Association Request frame body (as produced by
 * wlc_mlo_sbt_reconfig_to_assoc_req()) into mlo_sms_assoc_param_t format for
 * wlc_mlo_process_assocreq_from_ap_mld_peer().
 */
extern int wlc_mlo_convert_assocreq_to_sms_param(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	uint8 *assoc_req_body, uint assoc_req_len,
	struct ether_addr *mld_addr, uint8 rx_link_id,
	struct ether_addr *reporting_link_addr,
	mlo_sms_assoc_param_t *assoc_param_out, uint assoc_param_size);

/* Process an mlo_sms_assoc_param_t (built by wlc_mlo_convert_assocreq_to_sms_param() or
 * received over S2S) as an Association Request from an AP MLD peer.
 */
extern int wlc_mlo_process_assocreq_from_ap_mld_peer(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	mlo_sms_assoc_param_t *assoc_param, int param_len, uint32 sender_linkid);

#endif /* _WLC_MLO_ASSOC_H_ */
