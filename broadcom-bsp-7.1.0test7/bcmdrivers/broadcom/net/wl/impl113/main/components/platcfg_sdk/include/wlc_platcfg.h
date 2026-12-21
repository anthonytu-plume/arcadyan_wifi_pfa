/*
 * Platform Parameters Configuration (platcfg) feature interface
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
 */
#ifndef _wlc_platcfg_h
#define _wlc_platcfg_h

#include <wlc_types.h>

/* ===== structures and typedefs ====== */
typedef int (*wlc_platcfg_dump_data_fn_t)(void *ctx, uint32 seg_type,
	uint8 *obuf, size_t *olen);
typedef int (*wlc_platcfg_get_dload_status_fn_t)(void *ctx, uint32 seg_type,
	uint8 *obuf, size_t *olen);
typedef int (*wlc_platcfg_get_ver_fn_t)(void *ctx, uint32 seg_type,
	uint8 *obuf, size_t *olen);
typedef uint32 (*wlc_platcfg_parse_blob_fn_t)(void *ctx, wlc_blob_segment_t *segment);

typedef struct wlc_platcfg_cb_fns {
	/* dump data */
	wlc_platcfg_dump_data_fn_t		dump_data;
	/* get segment download status */
	wlc_platcfg_get_dload_status_fn_t	get_dload_status;
	/* get segment version info */
	wlc_platcfg_get_ver_fn_t		get_ver;
	/* parse blob segment */
	wlc_platcfg_parse_blob_fn_t		parse_blob_seg;
} wlc_platcfg_cb_fns_t;

/* ===== platcfg function declarations ====== */
wlc_platcfg_info_t* wlc_platcfg_attach(wlc_info_t *wlc);
void wlc_platcfg_detach(wlc_platcfg_info_t *platcfg);
int wlc_platcfg_register_mod(wlc_info_t *wlc, void *ctx,
	uint32 type, wlc_platcfg_cb_fns_t cb_fns);
int wlc_platcfg_unregister_mod(wlc_info_t *wlc, uint32 type);
#endif /* _wlc_platcfg_h */
