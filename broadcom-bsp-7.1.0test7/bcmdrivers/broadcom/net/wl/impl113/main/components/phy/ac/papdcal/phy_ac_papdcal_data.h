/*
 * ACPHY PAPD CAL module data interface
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
 * $Id: phy_ac_papdcal_data.h 878537 2026-09-04 05:53:24Z $
 */

#ifndef _phy_ac_papdcal_data_h_
#define _phy_ac_papdcal_data_h_

#include <typedefs.h>

#define SZ_SCAL_TABLE_0			64
#define SZ_SCAL_TABLE_1			128
#define SZ_PGA_GAIN_ARRAY		256
#define SZ_WBPAPD_WAVEFORM		4800
#define SZ_WBPAPD_WAVEFORM_SHORT	3600 // 7200 words separated in two 3600-word segments.
#define SZ_MDPD_WAVEFORM		3600
#define SZ_MDPD_PSTX_WAVEFORM		128

extern const int8 lut_log20_bbmult[100];
extern const uint32 acphy_papd_scaltbl_128_plus3dB[SZ_SCAL_TABLE_1];
extern const uint32 acphy_papd_scaltbl_128[SZ_SCAL_TABLE_1];
#if defined(WL_WBPAPD) && !defined(WL_WBPAPD_DISABLED)
extern const uint32 acphy_wbpapd_waveform[SZ_WBPAPD_WAVEFORM];
extern const uint32 acphy_wbpapd_waveform_phyrev133_short1[SZ_WBPAPD_WAVEFORM_SHORT];
extern const uint32 acphy_wbpapd_waveform_phyrev133_short2[SZ_WBPAPD_WAVEFORM_SHORT];
#endif /* WL_WBPAPD && !WL_WBPAPD_DISABLED */
#ifdef PHY_MDPD
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p4[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p5[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p6[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p7[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p8[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p9[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p10[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p11[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p12[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_majorrev_ge139_p13[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb_majorrev_ge139_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb_majorrev_ge139_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb_majorrev_ge139_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb_majorrev_ge139_p4[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb_majorrev_ge139_p5[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb2_majorrev_ge139_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb2_majorrev_ge139_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb2_majorrev_ge139_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb2_majorrev_ge139_p4[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_wb2_majorrev_ge139_p5[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_ibw_majorrev_ge139_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_ibw_majorrev_ge139_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_ibw_majorrev_ge139_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_ibw_majorrev_ge139_p4[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_ibw_majorrev_ge139_p5[SZ_MDPD_WAVEFORM];
#ifdef ATE_BUILD
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p1[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p2[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p3[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p1[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p2[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p3[1];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p4[1];
#else
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_classic_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p1[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p2[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p3[SZ_MDPD_WAVEFORM];
extern const uint32 acphy_mdpd_waveform_postfarrow_compact_p4[SZ_MDPD_WAVEFORM];
#endif /* ATE_BUILD */
#endif /* PHY_MDPD */
extern const uint64 acphy_pstx_waveform[5][SZ_MDPD_PSTX_WAVEFORM];
#endif /* _phy_ac_papdcal_data_h_ */
