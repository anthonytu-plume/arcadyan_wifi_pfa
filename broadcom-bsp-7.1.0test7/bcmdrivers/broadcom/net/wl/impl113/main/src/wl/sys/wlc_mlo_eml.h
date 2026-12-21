/*
 * 802.11be EML operation.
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
 * $Id: wlc_mlo_eml.h 872892 2026-05-21 03:58:56Z $
 */

#ifndef _wlc_mlo_eml_h_
#define _wlc_mlo_eml_h_

#ifdef WL_MLO

#define MLO_EMLSR_MAX_TRN_DLY	5

extern int wlc_mlo_cmd_eml_resp(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_cmd_emlsr(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_cmd_emlmr(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_cmd_mlsr(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_cmd_one_link_emlsr(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);
extern bool wlc_mlo_eml_cap_present(wlc_info_t *wlc, wlc_bsscfg_t *cfg, wlc_iem_ft_t ft);
extern bool wlc_mlo_one_link_emlsr_cap_present(wlc_info_t *wlc, wlc_bsscfg_t *cfg, wlc_iem_ft_t ft);
extern void wlc_mlo_proc_eml_oper_mode_req(wlc_mlo_info_t *mloi, scb_t *scb,
	wlc_d11rxhdr_t *wrxh, struct dot11_management_header *hdr, uint8 *body, uint body_len);
extern bool wlc_mlo_client_mode_emlsr(wlc_info_t *wlc, struct scb *scb);
extern bool wlc_mlo_client_multilink_bmp(wlc_info_t *wlc, struct scb *scb);
extern int wlc_mlo_write_client_emlomn_tsf(wlc_info_t *wlc, uint16 lmem_idx);
extern bool wl_mlo_is_emlsr_client(wlc_info_t *wlc, scb_t *scb);
extern void wlc_mlo_scb_update_eml_bitmap(wlc_info_t *wlc, scb_t *scb, uint16 new_eml_bmp,
	wlc_d11rxhdr_t *wrxh);
#endif /* WL_MLO */
#endif /* _wlc_mlo_eml_h_ */
