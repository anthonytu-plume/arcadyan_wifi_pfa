/*
 * wlc_sup.c -- driver-resident supplicants.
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
 * $Id: wlc_sup.c 879561 2026-09-24 20:13:51Z $
 */

/**
 * @file
 * @brief
 * Internal WPA supplicant
 */

#ifndef	STA
#error "STA must be defined for wlc_sup.c"
#endif /* STA */
#if !defined(WLFBT)
#error "BCMSUP_PSK and/or WLFBT must be defined"
#endif

#include <stdio.h>
#include <typedefs.h>
#include <wlioctl.h>
#include <eapol.h>
#include <eap.h>
#include <bcmwpa.h>
#include <sup_dbg.h>
#include <bcmutils.h>
#include <string.h>
#include <bcmendian.h>
#include <eapol.h>
#include <bcm_osl.h>
#include "bcm_supenv.h"
#include "wpaif.h"
#include "wlc_sup.h"
#include "wlc_wpa.h"
#if defined(WLFBT)
#include "wlc_fbt.h"
#endif
#ifdef WL_PROXDETECT
#include <wlc_ftm.h>
#endif /* WL_PROXDETECT */

#include <802.11.h>
#include <wlc_keymgmt.h>

#ifdef MFP
#include <wlc_mfp.h>
#define SUPMFP(s) (s)->wlc->mfp
#endif

#include <wlc_event_utils.h>
#include <wlc_iocv_reg.h>
#include <wlc_iocv.h>

#if defined(WLFBT)
uint8
wlc_sup_get_wpa_state(wlc_sup_info_t *sup_info, wlc_bsscfg_t *cfg)
{
	supplicant_t *sup = sup_info ? SUP_BSSCFG_CUBBY(sup_info, cfg) : NULL;

	return (sup && sup->sup_enable_wpa) ? sup->wpa->state : 0;
}
#endif
