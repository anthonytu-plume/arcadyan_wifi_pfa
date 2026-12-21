/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC SOUP Exported Helpers
 *
 *  Copyright 2026 Broadcom
 *
 *  This program is the proprietary software of Broadcom and/or
 *  its licensors, and may only be used, duplicated, modified or distributed
 *  pursuant to the terms and conditions of a separate, written license
 *  agreement executed between you and Broadcom (an "Authorized License").
 *  Except as set forth in an Authorized License, Broadcom grants no license
 *  (express or implied), right to use, or waiver of any kind with respect to
 *  the Software, and Broadcom expressly reserves all rights in and to the
 *  Software and all intellectual property rights therein.  IF YOU HAVE NO
 *  AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 *  WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 *  THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *  constitutes the valuable trade secrets of Broadcom, and you shall use
 *  all reasonable efforts to protect the confidentiality thereof, and to
 *  use this information only in connection with your use of Broadcom
 *  integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 *  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 *  REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 *  OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 *  DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 *  NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 *  ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 *  CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 *  OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 *  BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 *  SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 *  IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 *  ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 *  OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 *  NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 *  <<Broadcom-WL-IPTag/Proprietary:>>
 *
 *  $Id: $
 *
 *  vim: set ts=4 noet sw=4 tw=80:
 *  -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * ----------------------------------------------------------------------------
 */
#ifndef HWSPC_SOUP_H
#define HWSPC_SOUP_H

#include <hwspc_lib.h>          // includes soup_lib.h and soup_priv.h
#include <bcm_pktid.h>          // BCM_PKTID_INVALID

// SOUP uses highest possible HWSPC corerev so that corerev based HW WARs are NOT applied
#define HWSPC_SOUP_COREREV	(HWSPCCONF_BASE + HWSPCCONF_WIDTH)

//  SOUP Debug Dump: Verbosity Level
#define SOUPV                       (0)
#define SOUPVV                      (1)
#define SOUPVVV                     (2)

/*
 * ----------------------------------------------------------------------------
 *  On the SPC Messaging IPC, 802.3-facing MsgBUF IPC and D11-facing PUQ/RxFIFO
 *  IPC, an address is represented as a 64bit physical address of underlying
 *  memory. By design, IPC messages use 64bit aligned placement of these
 *  64bit physical address. IPCs refer to these 64bit physical addresses as
 *  pv64_t. See Linux BCM Kernel wkbuff.h .
 *
 *  PV64 library introduces a pv64_t permits storage and access for a 64b wide
 *  64bit aligned storage, assessible as a DMA Addr64 da64_t{lo hi}, uint64_t,
 *  void pointer, or a uintptr. Same Size and layout on AArch32 and AArch64.
 *
 *  +   Helper Routines based on role:
 *      +   HWSPC Device Driver
 *          +   PROD RQST(to_dev) : Perform V2P, present PA to HWSPC Core
 *          +   CONS RESP(to_cpu) : Perform P2V, present VA to UMAC
 *
 *      +   SOUP MODEL Plane (runs on CPU), and is cpu-based
 *          +   CONS RQST(to_cpu) : Perform P2V, present VA to MODEL plane
 *          +   PROD RESP(to_dev) : Perform V2P, present PA to HWSPC Driver
 *          SOUP Model may not use PKTNEXT/PKTLINK macros and hence uses
 *          raw wkbuff_t pointers (no pNBuffPtr_t encoding).
 *
 * ----------------------------------------------------------------------------
 */

#define HWSPC_DEV_PVMAP(_dev)	((&((HWSPC_DEV_SOUP(_dev))->pvmap)))

/*
 * ----------------------------------------------------------------------------
 *  Exported Helpers shared between User Planes
 * ----------------------------------------------------------------------------
 */

#if defined(SOUP_AUDIT_BUILD)
/*
 *  Exported Sanity Checkers: ASSERT on audit failures
 *  Implemented in soup_audit.c, using symbol prefix soup_check_xyz().
 */
extern void soup_check_fte_wkb(soup_t * soup,
                               wkbuff_t * fte_wkb, const bool pvmap_enab);
extern void soup_check_ldr_wkb(soup_t * soup,
                               wkbuff_t * ldr_wkb, const bool pvmap_enab);

extern void soup_check_pktlist(soup_t * soup,
                               wkbuff_t * list_head, wkbuff_t * list_tail,
                               uint32 list_size, const bool pvmap_enab);

extern void soup_check_blk3a_rqst(soup_t * soup, soup_vmsg_t * rqst_vmsg);

extern void soup_check_xxcple_rqst(soup_t * soup, soup_vmsg_t * rqst_vmsg,
                                   const bool is_rxcple);
#else   /* !SOUP_AUDIT_BUILD */
#define soup_check_fte_wkb(_soup, _wkb)                 SOUP_NOOP
#define soup_check_ldr_wkb(_soup, _wkb)                 SOUP_NOOP
#define soup_check_pktlist(_soup, _head, _tail, _size)  SOUP_NOOP
#define soup_check_blk3a_rqst(_soup, _vmsg)             SOUP_NOOP
#define soup_check_xcple_rqst(_soup, _vmsg, _is_rxcple) SOUP_NOOP
#endif  /* !SOUP_AUDIT_BUILD */

#endif  /* HWSPC_SOUP_H */
