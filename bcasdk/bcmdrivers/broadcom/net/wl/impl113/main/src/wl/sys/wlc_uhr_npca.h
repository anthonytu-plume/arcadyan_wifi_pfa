/*
 * UHR NPCA (Non Primary Channel Access) header file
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
 * $Id: wlc_uhr_npca.h 879539 2026-09-24 16:08:17Z $
 */

#ifndef _wlc_uhr_npca_h_
#define _wlc_uhr_npca_h_

void wlc_uhr_npca_attach(wlc_uhr_info_t *uhri);
void wlc_uhr_npca_on_home_chanspec_changed(wlc_uhr_info_t *uhri, wlc_bsscfg_t *bsscfg);
#ifdef AP
int wlc_uhr_npca_re_advertise_post_csa(wlc_uhr_info_t *uhri, wlc_bsscfg_t *bsscfg);
#endif /* AP */

int wlc_uhr_cmd_npca_enable(void *ctx, uint8 *params, uint16 plen, uint8 *result, uint16 *rlen,
				bool set, wlc_if_t *wlcif);
int wlc_uhr_cmd_npca_config(void *ctx, uint8 *params, uint16 plen, uint8 *result, uint16 *rlen,
				bool set, wlc_if_t *wlcif);
int wlc_uhr_cmd_npca_test(void *ctx, uint8 *params, uint16 plen, uint8 *result,	uint16 *rlen,
				bool set, wlc_if_t *wlcif);
int wlc_uhr_cmd_npca_dissubchan(void *ctx, uint8 *params, uint16 plen, uint8 *result, uint16 *rlen,
				bool set, wlc_if_t *wlcif);

void wlc_uhr_npca_wlc_up(wlc_uhr_info_t *uhri);
void wlc_uhr_npca_on_scb_state_chg(wlc_uhr_info_t *uhri, struct scb *scb, wlc_bsscfg_t *bsscfg,
					scb_state_upd_data_t *data);
void wlc_uhr_npca_maccap_init(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uhr_mac_cap_t *mac_cap);
void wlc_uhr_npca_parse_cap_ie(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, wlc_bss_info_t *bi,
				scb_uhr_t *uhr_scb);
uint8 wlc_uhr_npca_calc_op_ie_len(wlc_pub_t *pub, wlc_bsscfg_t *bsscfg);
uint8 wlc_uhr_npca_write_op_ie(wlc_pub_t *pub, wlc_bsscfg_t *bsscfg, uhr_op_ie_t *op,
	uint8 offset);

bool wlc_uhr_npca_active(wlc_pub_t *pub, chanspec_t home_chanspec);

#ifdef STA
void wlc_uhr_npca_op_ie_read_optional_fields(wlc_pub_t *pub, uhr_op_ie_t *op,
						uint8 *npca_op_params, wlc_bss_info_t *bi);
#endif /* STA */

#ifdef AP
int wlc_uhr_npca_ap_on_omp_rsp_acked(wlc_info_t *wlc, scb_t *scb, uint8 operation,
					uint8 *params, uint16 params_len);
#endif /* AP */
#ifdef STA
int wlc_uhr_npca_sta_on_omp_rsp_rcvd(wlc_info_t *wlc, scb_t *scb, wlc_bsscfg_t *bsscfg,
					uint8 operation, uint8 *params, uint16 params_len);
int wlc_uhr_npca_omp_build_buffer(wlc_info_t *wlc, const uhr_npca_mode_tuple_t npca_omp_cmd,
					uint8 *params_buf, uint16 *params_len);
#endif /* STA */

void BCMWATCHDOG(wlc_uhr_npca_fill_link_entry)(wlc_uhr_info_t *uhri, wlc_bsscfg_t *bsscfg,
						scb_uhr_t *uhr_scb, d11linkmem_entry_t *link_entry);

chanspec_t wlc_uhr_npca_get_chanspec(wlc_info_t *wlc, chanspec_t chspec);

/* periodic (~5s) re-check of the NPCA OBSS interferer bitmap, called from wlc uhr watchdog */
void wlc_uhr_npca_obss_wdtimer(wlc_uhr_info_t *uhri);

int wlc_uhr_npca_on_params_update_countdown_zero(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
						bss_uhr_cubby_t *uhr_bss,
						uint8 operation, uint8 *params, uint16 params_len);

#if defined(BCMDBG) || defined(BCMDBG_DUMP_UHR)
void wlc_uhr_npca_dump(wlc_uhr_info_t *uhri, struct bcmstrbuf *b);
void wlc_uhr_npca_scb_dump(wlc_uhr_info_t *uhri, scb_uhr_t *uhr_scb, struct bcmstrbuf *b);
#endif

#endif /* _wlc_uhr_npca_h_ */
