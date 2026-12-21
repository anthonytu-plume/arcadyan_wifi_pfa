/*
 * QoS Management - Smart Haul utilities include file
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
 * $Id: qm_mlo_sh_utils.h $
 */

#ifndef _qm_mlo_sh_utils_h_
#define _qm_mlo_sh_utils_h_

#ifdef BCM_QOSMGMT_MULTIAP
#include "qm_mesh_utils.h"
#endif

#define QM_SMART_HAUL_VER	1

#define MAX_FH_CLIENT	64
#define SH_MAX_DEVICE	(MAP_MAX_AGENT_COUNT + MAX_FH_CLIENT)
#define SH_IDX_MASK_LEN	(ROUNDUP(SH_MAX_DEVICE, NBBY) / NBBY)

/* forward opaque declaration */
struct sh_utils;

typedef uint32 sh_idx_t;

typedef struct sh_tidmap {
	sh_idx_t sh_idx;		// smarthaul interface index
	uint8 tids[MAX_MLO_LINKS];	// ordered by band, 6g, 5g, 2g, DC
} sh_tidmap_t;

typedef struct sh_mlo_link_info {
	uint8 wlc_unit;
	uint8 link_id;
	chanspec_t chspec;
} sh_mlo_link_info_t;

typedef struct sh_mlo_info {
	struct ether_addr self_mld_addr;
	uint8 mlo_num_links;
	sh_mlo_link_info_t mlo_link_info[MAX_MLO_LINKS];
} sh_mlo_info_t;

#ifdef BCM_SMART_HAUL
bool sh_utils_need_reload(struct sh_utils *sh, wl_event_msg_t *msg, uint evt_type, uint reason);
int sh_utils_init(qosmgmt_t *qosmgmt, char *if_buf, bool reload);
void sh_utils_deinit(struct sh_utils *sh);
int sh_utils_process_smart_haul_msg(struct sh_utils *sh, int cmd, char *data, int len);
int sh_tidmap_set(void *arg, sh_tidmap_t *tm);
int sh_utils_restart(struct sh_utils *sh, char *resp_buf, uint resp_size);
int sh_utils_stop(struct sh_utils *sh, char *resp_buf, uint resp_size);
void sh_utils_config_sh_enab(qosmgmt_t *qosmgmt, int enab);
#ifdef BCM_QOSMGMT_MULTIAP
void sh_utils_process_controller_event(struct sh_utils *sh,
		app_event_wbd_controller_status_changed_t *ctrl_data);
void sh_utils_process_agent_event(struct sh_utils *sh,
		app_event_wbd_agent_status_changed_t *agent_data);
void sh_utils_process_client_event(struct sh_utils *sh,
		app_event_wbd_client_status_changed_t *client_data);
#endif /* BCM_QOSMGMT_MULTIAP */
int sh_utils_dump(struct sh_utils *sh, char *resp_buf, uint resp_size);
#else	/* !BCM_SMART_HAUL */

#define sh_utils_find_bsscfg_by_id(sh, bsscfg_unit) FALSE
#define sh_utils_init(qosmgmt, if_buf, reload) 0
#define sh_utils_deinit(sh)
#define sh_utils_process_smart_haul_msg(sh, cmd, data, len) 0
#define sh_tidmap_set(arg, tm) 0
#define sh_utils_restart(sh, resp_buf, resp_size) 0
#define sh_utils_stop(sh, resp_buf, resp_size) 0
#define sh_utils_process_controller_event(sh, ctrl_data)
#define sh_utils_process_agent_event(sh, agent_data)
#define sh_utils_process_client_event(sh, client_data)
#define sh_utils_dump(sh, resp_buf, resp_size) 0

#endif	/* !BCM_SMART_HAUL */

#endif /* _qm_mlo_sh_utils_h_ */
