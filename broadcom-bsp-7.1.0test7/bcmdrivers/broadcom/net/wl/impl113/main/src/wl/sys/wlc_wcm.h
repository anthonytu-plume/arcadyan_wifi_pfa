/*
 * WLAN Channel Mirror Module interface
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
 * $Id: wlc_wcm.h 876324 2026-07-17 17:14:49Z $
 */

#ifndef _WLC_WCM_H_
#define _WLC_WCM_H_
#include <wlc_types.h>
#include <bcm_wcm.h>
#include <bcmwifi_rspec.h>

/*
 * wcm_metadata_committed - firmware-side hook, called after a WCM
 * filter/config/MLO-visible change: either a successful host iovar/ioctl
 * apply (src = WCM_META_SRC_HOST_IOVAR), or a firmware-internal MLO link/BSS
 * transition that changes what self_mld_addr reports (src =
 * WCM_META_SRC_FW_INTERNAL). Implementation lives in wlc_wcm.c, split by
 * DONGLEBUILD; call sites live in wlc_wcm.c (filter, config),
 * wlc_mlo.c (MLO, host iovar), and wlc_mlo_driver.c (MLO,
 * wlc_mlo_bss_up()/wlc_mlo_bss_down()), all via wlc->wcm_info.
 */
void wcm_metadata_committed(wlc_wcm_info_t *wcm, uint8 scope, uint8 wif_idx, uint8 src);

extern uint32 wlc_get_wcm_enable(wlc_wcm_info_t *wcm);
extern uint32 wlc_get_wcm_config(wlc_wcm_info_t *wcm);

wlc_wcm_info_t *wlc_wcm_attach(wlc_info_t *wlc);
void wlc_wcm_detach(wlc_wcm_info_t *wcm);
void wlc_wcm_intr_handler(wlc_info_t *wlc);
extern void wlc_wcm_set_chanspec(wlc_info_t *wlc, chanspec_t chanspec);

#ifdef DONGLEBUILD
void wlc_wcm_pciedev_register(void* ctx, void* arg);
extern int wlc_wcm_link_hme(wlc_info_t *wlc);
#endif /* DONGLEBUILD */
bool wlc_wcm_filter(wlc_info_t *wlc, uint16 type, uint16 subtype);
extern int wlc_wcm_init(wlc_info_t *wcm);
extern int wlc_wcm_deinit(wlc_info_t *wcm);

/* Trigger capture APIs */
extern int wlc_wcm_trigger_capture(wlc_wcm_info_t *wcm, uint32 trigger_reason,
	uint8 *trigger_data, uint16 trigger_data_len);

// WCM RX OBBS/IBBS and TX maxlen needs to align on 8 byte boundary
#define WCM_MAX_LEN_ALIGN_MASK	0xFFF8

/* WCM related MAC regsiters defines - range 0x00000C00 - 0x00000C3F */
// 0x000009CE(ihr 0x2e7)	TXE_BMC_CONFIG
#define D11_TXE_BMC_CONFIG_WCM_OVRD_SHIFT	0
#define D11_TXE_BMC_CONFIG_WCM_OVRD_EN		(1 << D11_TXE_BMC_CONFIG_WCM_OVRD_SHIFT)

// 0x00001C00(ihr 0xc00)	WCM_RX_CFG
#define D11_WCM_RX_CFG_RXOBSS_EN_SHIFT		0
#define D11_WCM_RX_CFG_RXOBSS_EN		(1 << D11_WCM_RX_CFG_RXOBSS_EN_SHIFT)
#define D11_WCM_RX_CFG_RXOBSS_1ST_MPDU_SHIFT	1
#define D11_WCM_RX_CFG_RXOBSS_1ST_MPDU		(1 << D11_WCM_RX_CFG_RXOBSS_1ST_MPDU_SHIFT)
#define D11_WCM_RX_CFG_RXOBSS_NONDECODE_SHIFT	2
#define D11_WCM_RX_CFG_RXOBSS_NONDECODE		(1 << D11_WCM_RX_CFG_RXOBSS_NONDECODE_SHIFT)
#define D11_WCM_RX_CFG_RXIBSS_EN_SHIFT		3
#define D11_WCM_RX_CFG_RXIBSS_EN		(1 << D11_WCM_RX_CFG_RXIBSS_EN_SHIFT)
#define D11_WCM_RX_CFG_RXIBSS_1ST_MPDU_SHIFT	4
#define D11_WCM_RX_CFG_RXIBSS_1ST_MPDU		(1 << D11_WCM_RX_CFG_RXIBSS_1ST_MPDU_SHIFT)
#define D11_WCM_RX_CFG_PHYRX_EN_SHIFT		5
#define D11_WCM_RX_CFG_PHYRX_EN			(1 << D11_WCM_RX_CFG_PHYRX_EN_SHIFT)
#define D11_WCM_RX_CFG_SHM2WCM_EN_SHIFT		6
#define D11_WCM_RX_CFG_SHM2WCM_EN		(1 << D11_WCM_RX_CFG_SHM2WCM_EN_SHIFT)
// 1: HW based phy RXS, 0: ucode triggered RXS
#define D11_WCM_RX_CFG_PHYRX_HW_MODE_EN_SHIFT	7
#define D11_WCM_RX_CFG_PHYRX_HW_MODE_EN		(1 << D11_WCM_RX_CFG_PHYRX_HW_MODE_EN_SHIFT)
#define D11_WCM_RX_CFG_PHYRX_AMPDUINFO_EN_SHIFT	8
#define D11_WCM_RX_CFG_PHYRX_AMPDUINFO_EN	(1 << D11_WCM_RX_CFG_PHYRX_AMPDUINFO_EN_SHIFT)
// valid corerev 145/146 and 149+
#define D11_WCM_RX_CFG_PHYRX_FILTER_EN_SHIFT	9
#define D11_WCM_RX_CFG_PHYRX_FILTER_EN		(1 << D11_WCM_RX_CFG_PHYRX_FILTER_EN_SHIFT)
// valid after corerev 150+
#define D11_WCM_RX_CFG_PHYRX_RXSTS_FORCE_SHIFT	10
#define D11_WCM_RX_CFG_PHYRX_RXSTS_FORCE_EN	(1 << D11_WCM_RX_CFG_PHYRX_RXSTS_FORCE_SHIFT)
#define D11_WCM_RX_CFG_PHYRX_CMNINFO_READY_SHIFT 11
#define D11_WCM_RX_CFG_PHYRX_CMNINFO_READY_EN	(1 << D11_WCM_RX_CFG_PHYRX_CMNINFO_READY_SHIFT)

// 0x00001C02(ihr 0xc01)	WCM_RXOBSS_MAXLEN
// 0x00001C04(ihr 0xc02)	WCM_RXIBSS_MAXLEN
// 0x00001C06(ihr 0xc03)	WCM_RXOBSS_FLTR
// 0x00001C08(ihr 0xc04)	WCM_RXOBSS_FLTR1
// 0x00001C0A(ihr 0xc05)	WCM_RXOBSS_FLTR2
// 0x00001C0C(ihr 0xc06)	WCM_RXOBSS_FLTR3
// 0x00001C0E(ihr 0xc07)	WCM_RXIBSS_FLTR
// 0x00001C10(ihr 0xc08)	WCM_RXIBSS_FLTR1
// 0x00001C12(ihr 0xc09)	WCM_RXIBSS_FLTR2
// 0x00001C14(ihr 0xc0a)	WCM_RXIBSS_FLTR3
// 0x00001C16(ihr 0xc0b)	WCM_TX_CFG
#define D11_WCM_TX_CFG_TX_EN_SHIFT		0
#define D11_WCM_TX_CFG_TX_EN			(1 << D11_WCM_TX_CFG_TX_EN_SHIFT)
#define D11_WCM_TX_CFG_TX_1ST_MPDU_SHIFT	1
#define D11_WCM_TX_CFG_TX_1ST_MPDU_EN		(1 << D11_WCM_TX_CFG_TX_1ST_MPDU_SHIFT)
#define D11_WCM_TX_CFG_PHYTX_EN_SHIFT		2
#define D11_WCM_TX_CFG_PHYTX_EN			(1 << D11_WCM_TX_CFG_PHYTX_EN_SHIFT)
#define D11_WCM_TX_CFG_PHYTX_AMPDUINFO_EN_SHIFT	3
#define D11_WCM_TX_CFG_PHYTX_AMPDUINFO_EN	(1 << D11_WCM_TX_CFG_PHYTX_AMPDUINFO_EN_SHIFT)
#define D11_WCM_TX_CFG_PHYTX_FILTER_EN_SHIFT	4 /* added  for mac_rev 145/6, 149+ */
#define D11_WCM_TX_CFG_PHYTX_FILTER_EN		(1 << D11_WCM_TX_CFG_PHYTX_FILTER_EN_SHIFT)

// 0x00001C18(ihr 0xc0c)	WCM_TX_MAXLEN
// 0x00001C1A(ihr 0xc0d)	WCM_TX_FLTR
// 0x00001C1C(ihr 0xc0e)	WCM_TX_FLTR1
// 0x00001C1E(ihr 0xc0f)	WCM_TX_FLTR2
// 0x00001C20(ihr 0xc10)	WCM_TX_FLTR3
// 0x00001C22(ihr 0xc11)	WCM_RX_CTL
// 0x00001C24(ihr 0xc12)	WCM_RX_CTL1
#define D11_WCM_RX_CTL1_SP_MAXLEN_EN_SHIFT	0
#define D11_WCM_RX_CTL1_SP_MAXLEN_EN		(1 << D11_WCM_RX_CTL1_SP_MAXLEN_EN_SHIFT)
#define D11_WCM_RX_CTL1_FP_MAXLEN_EN_SHIFT	1
#define D11_WCM_RX_CTL1_FP_MAXLEN_EN		(1 << D11_WCM_RX_CTL1_FP_MAXLEN_EN_SHIFT)

// 0x00001C26(ihr 0xc13)	WCM_DBG_STS0
// 0x00001C28(ihr 0xc14)	WCM_DBG_STS1
// 0x00001C2A(ihr 0xc15)	WCM_RX_STS
// 0x00001C2C(ihr 0xc16)	WCM_RX_STS1
// 0x00001C2E(ihr 0xc17)	WCM_RX_STS2
// 0x00001C30(ihr 0xc18)	WCM_RX_STS3
// 0x00001C32(ihr 0xc19)	WCM_PHYRX_CTL
// 0x00001C32(ihr 0xc1a)	WCM_PUSHDMA_CTL
// 0x00001C32(ihr 0xc1b)	WCM_RESET
/* _WLC_WCM_H_ */
#endif /* _WLC_WCM_H_ */
