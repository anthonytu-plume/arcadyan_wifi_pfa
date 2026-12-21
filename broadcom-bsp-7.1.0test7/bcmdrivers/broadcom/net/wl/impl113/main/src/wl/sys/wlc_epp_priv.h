/*
 * EPP (Enhanced Packet Processing) - Private Definitions
 * Broadcom 802.11 Networking Device Driver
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
 * $Id: wlc_epp_priv.h 879556 2026-09-24 19:01:15Z $
 */

/*
 * wlc_epp_priv.h: Private definitions for 802.11bi Enhanced Privacy Protection (EPP)
 *
 * Copyright (C) Broadcom Corporation
 * All Rights Reserved.
 */

#ifndef _WLC_EPP_PRIV_H_
#define _WLC_EPP_PRIV_H_

#ifdef WL_EPP

/* ===== Module Info Structure (Per-Module, One Instance) ===== */

/**
 * struct wlc_epp_info - EPP module infrastructure
 *
 * Purpose: Holds module-level context and cubby handles for per-STA state management
 * Scope: One instance for entire EPP module
 * Lifetime: Created in wlc_epp_attach(), destroyed in wlc_epp_detach()
 */
typedef struct wlc_epp_info {
	wlc_info_t *wlc;        /* Back pointer to driver context */
	uint16 scb_sec_h;       /* SCB cubby secondary handle (for per-STA state) */
	uint16 bsscfg_h;        /* BSSCFG cubby handle (for per-BSS EPP config) */
} wlc_epp_info_t;

/* ===== Per-STA State Structure (Per-STA, One Per Connected STA) ===== */

/**
 * struct scb_epp - Per-STA EPP state
 *
 * Purpose: Track EPPKE/encryption state for each connected STA
 * Scope: One instance per connected STA (allocated in SCB cubby)
 * Lifetime: Allocated when STA connects (epp_scb_init), freed when disconnects (epp_scb_deinit)
 *
 * Why Needed:
 * - Each STA can have different EPPKE capabilities
 * - Multiple STAs require independent state tracking
 * - Prevents conflicts between STA1 and STA2 with different EPPKE states
 * - Enables per-frame encryption decisions per STA
 */
typedef struct scb_epp {
	uint8 epp_caps;                 /* EPP capability bitmask for this STA */
	                                /* Bit 0: SCB_EPP_ASSOC_ENCRYPT */
	                                /* Bit 1: SCB_EPP_IEEE8021X_AUTH */
	                                /* Bit 2: SCB_EPP_PMKSA_PRIVACY */
	bool ptk_derived;               /* Has PTK been computed for this STA? (STEP 5B) */
	bool encrypted_assoc_done;      /* Was association encrypted? (STEP 5B) */
	bool pmksa_privacy;             /* Is PMKSA privacy enabled? (STEP 5D.2) */
} scb_epp_t;

/* ===== Per-BSS EPP Configuration ===== */

typedef struct epp_bsscfg_cubby {
	bool epp_enabled;           /* EPP module enabled on this BSS */
	/* EPPKE enable is authoritative via BSSCFG_IS_EPPKE() which checks
	 * bsscfg->WPA_auth & WPA3_AUTH_EPPKE no separate cubby field needed.
	 */
	bool assoc_encrypt_enabled;  /* Association frame encryption enabled */
	bool pmksa_privacy_enabled;  /* PMKSA privacy enabled */
	bool eppke_unauth_enabled;   /* Unauthenticated EPPKE (AKM 29, PMKz) supported.
	                              * Set from RSNXE bit 36 via epp_unauth_enable iovar.
	                              * 802.11bi 12.16.9.1. */
} epp_bsscfg_cubby_t;

/* ===== Cubby Access Macros ===== */

/**
 * EPP_BSSCFG_CUBBY() - Fast cubby access macro for per-BSS EPP configuration
 *
 * Purpose: Access per-BSS config from EPP module info and BSSCFG
 * Usage: epp_bsscfg_cubby_t *bss_epp = EPP_BSSCFG_CUBBY(epp, cfg);
 */
#define EPP_BSSCFG_CUBBY(epp, cfg) \
	((epp_bsscfg_cubby_t *)BSSCFG_CUBBY((cfg), (epp)->bsscfg_h))

/**
 * EPP_SCB() - Fast cubby access macro for per-STA EPP state
 *
 * Purpose: Access per-STA state from EPP module info and SCB
 * Usage: scb_epp_t *scb_epp = EPP_SCB(epp, scb);
 *
 * Why Required:
 * - Converts cubby handle and SCB into pointer to per-STA state
 * - O(1) fast access (critical path for TX/RX)
 * - Encapsulates cubby implementation details
 * - Pattern: scb_cubby_access(scb, handle)
 */
#define EPP_SCB(epp, scb) \
	((scb_epp_t *)SCB_SECCUBBY((scb), (epp)->scb_sec_h))

/* ===== IOVAR Enum (For STEP 5A.3 Implementation) ===== */

/**
 * EPP IOVAR Index Enumeration
 *
 * Used in epp_iovars[] table to identify each IOVAR
 * Sequential format starting from 0
 *
 * Phase 5A (Current): Only epp_enable + epp_eppke
 * Future phases will add more IOVARs (see notes in STEP_5A3_DETAILED_ANALYSIS.md)
 */

#endif /* WL_EPP */

#endif /* _WLC_EPP_PRIV_H_ */
