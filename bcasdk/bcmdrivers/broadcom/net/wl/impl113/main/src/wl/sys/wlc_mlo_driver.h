/*
 * 802.11be Multi-Link Operation - Driver State Management Module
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
 * $Id: wlc_mlo_driver.h$
 */

#ifndef _WLC_MLO_DRIVER_H_
#define _WLC_MLO_DRIVER_H_

#ifdef WL_MLO

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <wlc_types.h>
#include <wlc_scb.h>
#include <wlc_bsscfg.h>
#include <wlc_bts.h>
#include <d11.h>

/* Function declarations for external source files */
extern void wlc_mlo_scb_aid_update(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb, int aid);
extern int wlc_mlo_init_linkmem_and_sync(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);
extern int wlc_mlo_bss_up(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern int wlc_mlo_bss_down(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_mlo_scb_block_traffic(wlc_info_t *wlc, struct scb *scb, bool block);
extern int wlc_mlo_send_main_scbfree(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);
extern int wlc_mlo_scb_init(void *ctx, struct scb *scb);
extern void wlc_mlo_scb_deinit(void *ctx, struct scb *scb);
extern int wlc_mlo_bss_init(void *ctx, wlc_bsscfg_t *cfg);
extern void wlc_mlo_bss_deinit(void *ctx, wlc_bsscfg_t *cfg);
extern void wlc_mlo_bsscfg_state_upd(void *ctx, bsscfg_state_upd_data_t *evt);
extern void wlc_mlo_scb_state_chg(void *ctx, scb_state_upd_data_t *data);
extern void wlc_mlo_bsscfg_free(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern bool wlc_mlo_scb_cleanup_unused(wlc_info_t *wlc, scb_t *scb);
extern void wlc_mlo_hash_table_del_scb(wlc_info_t *wlc, scb_t *scb);
extern void wlc_mlo_hash_table_cleanup_orphaned_scbs(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern int wlc_mlo_scbfree_sync(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);
extern int wlc_linkmem_mlo_fill_link_entry(wlc_info_t *wlc, scb_t *scb,
	d11linkmem_entry_t *link_entry);
extern int wlc_mlo_fill_link_entry(wlc_info_t *wlc, scb_t *scb, d11linkmem_entry_t *link_entry);
extern int wlc_mlo_bsscfg_scbclear(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern int wlc_mlo_update_linkmem_on_specific_link(wlc_info_t *wlc, wlc_bsscfg_t *cfg, int link_id,
						scb_t *scb, uint16 amt_index, uint16 offset_addr,
						uint8 *buf, uint16 len);
extern void wlc_mlo_scb_link_info_update_self(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);
extern int wlc_mlo_main_get_scb_link_info(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);

#endif /* WL_MLO */
#endif /* _WLC_MLO_DRIVER_H_ */
