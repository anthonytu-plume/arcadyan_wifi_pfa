/*
 * VASIP related declarations
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_vasip.h 874442 2026-06-17 07:00:23Z $
 */

#ifndef _WLC_VASIP_H_
#define _WLC_VASIP_H_

#include "wlc_cfg.h"

/* VASIP FW Version 6.80 */
#define VASIP_FW_VER_MAJOR 6
#define VASIP_FW_VER_MINOR 80

/* Module states */
struct wlc_vasip_info {
	wlc_info_t *wlc;
};

#if defined(WLVASIP) || defined(SAVERESTORE) || defined(BCM_CSIMON)

/* VASIP FW verison */
#define VASIP_FW_VER_NUM(Vmaj, Vmin) ((Vmaj)*10000 + (((Vmin) < 100)? ((Vmin)*100): (Vmin)))
#define VASIP_FW_VER                 VASIP_FW_VER_NUM(VASIP_FW_VER_MAJOR, VASIP_FW_VER_MINOR)

bool wlc_vasip_present(wlc_hw_info_t *wlc_hw);

#if defined(BCMDBG)
/* dump vasip code info */
void wlc_vasip_code_info(wlc_info_t *wlc, struct bcmstrbuf *b);
#endif

/* attach/detach */
extern wlc_vasip_info_t *wlc_vasip_attach(wlc_info_t *wlc);
extern void wlc_vasip_detach(wlc_vasip_info_t *vasip);

#define VASIP_CODE_OFFSET   0
#define VASIP_ADDR_INVALID  0xfefefefe

uint32 *wlc_vasip_addr_int(wlc_hw_info_t *wlc_hw, uint32 offset);
uint32 *wlc_vasip_addr(wlc_hw_info_t *wlc_hw, uint32 offset);

/* copy svmp memory to a buffer starting from offset of length 'len', len is count of uint16's */
int wlc_svmp_mem_read(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 *val);
int wlc_svmp_mem_set(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 val);

#ifdef WL_AIR_IQ
int wlc_svmp_mem_set_axi(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 val);
int wlc_svmp_mem_read_axi(wlc_hw_info_t *wlc_hw, uint16 *ret_svmp_addr, uint32 offset, uint16 len);
#endif
#endif /* WLVASIP */
#endif /* _WLC_VASIP_H_ */
