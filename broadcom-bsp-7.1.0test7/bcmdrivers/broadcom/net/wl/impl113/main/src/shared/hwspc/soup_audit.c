/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC SOUP Interface AUDIT User Plane Implementation
 *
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
#include <hwspc_soup.h>

#if defined(SOUP_AUDIT_BUILD)

// #define SOUP_CHECK_LVL          3

#define SOUP_PORTID_SEC_TOT \
	(1 + SOUP_PORTID_BLOCK_ID_TOT + SOUP_PORTID_EOT_TOT + \
	 SOUP_PORTID_RTE_TOT + SOUP_PORTID_DBG_TOT)

static soup_rc_t
_soup_audit_open_ops(void * ops_obj, hwspc_dev_t * dev,
                 soup_arg_t arg1_null, soup_arg_t arg2_null)
{
	soup_rc_t rc = SOUP_RC_OK_SUCC;
	soup_t * soup = HWSPC_DEV_SOUP(dev);
	soup_audit_t * soup_audit = SOUP_AUDIT(soup);
	HWSPC_ASSERT(soup_audit == (soup_audit_t*)ops_obj);

	soup_audit->dev  = dev;
	soup_audit->soup = soup;
	soup_audit->adt_code = SOUP_AUDIT_ADT_CODE;

	// At this point SOUP AUDIT Plane is bound to SOUP Framework, and open !
	HWSPC_TRACE((SOUP_FN_FMT "plane bound\n", SOUP_FN_VAL(rc)));
	return rc;
}   /* _soup_audit_open_ops() */

int
soup_audit_bind(hwspc_dev_t * dev)
{
	int rc = HWSPC_SUCCESS;
	soup_t * soup = HWSPC_DEV_SOUP(dev);
	soup_audit_t * soup_audit = SOUP_AUDIT(soup);
	soup_ops_fn_t open_ops    = _soup_audit_open_ops;

	HWSPC_ASSERT(SOUP_PORTID_TOT == SOUP_PORTID_SEC_TOT);

	(void)soup_register(dev, (void*)soup_audit, open_ops,
	                    SOUP_PORTID_OPEN, SOUP_PLANEID_AUDIT);

	HWSPC_TRACE((SOUP_FN_FMT "register %pS\n", SOUP_FN_VAL(rc), open_ops));
	return rc;
}   /* soup_audit_bind() */

/*
 *  Exported Sanity Check Helpers:  ASSERT on audit failures
 *  May use SOUP_CHECK_LVL to control extent of audits at compile time.
 */

void
soup_check_fte_wkb(soup_t * soup, wkbuff_t * fte_wkb, const bool pvmap_enab)
{
	// Confirm wkb is compliant from a HW perspective
	// Addresses : in_pvmap_va(vptr) ? va64 : pa64
	// Frag accounting and frag key in ldr and single fte_wkb

}   /* soup_check_fte_wkb() */

void
soup_check_ldr_wkb(soup_t * soup, wkbuff_t * ldr_wkb, const bool pvmap_enab)
{
	// Confirm wkb is compliant from a HW perspective
	// Addresses : in_pvmap_va(vptr) ? va64 : pa64
	// Frag accounting and frag key in ldr and single fte_wkb

}   /* soup_check_ldr_wkb() */

void
soup_check_pktlist(soup_t * soup,
                   wkbuff_t * list_head, wkbuff_t * list_tail, uint32 list_size,
                   const bool pvmap_enab)
{
	// Traverse LDR wkb list
	// PVMAP assist enabled / disabled
	//       at a spc_out request to device or spc_in response to_cpu

}   /* soup_check_pktlist() */

void
soup_check_blk3a_rqst(soup_t * soup, soup_vmsg_t * rqst_vmsg)
{
	/*
	 * Transaction: trans_cmd points to modelled block,
	 * Assists: are supported
	 * Descriptor: sdu_value is smaller than rqst::fifo_depth (flowring depth)
	 */

}   /* soup_check_blk3a_rqst() */

void
soup_check_xxcple_rqst(soup_t * soup, soup_vmsg_t * rqst_vmsg,
                       const bool is_rxcple)
{
	/*
	 * Transaction: trans_cmd points to modelled block,
	 * Assists: are supported
	 * Descriptor: sdu_value is smaller than rqst::fifo_depth (flowring depth)
	 *
	 * LIST form: fifo_idx, pktlist_head_paddr64, pktlist_tail_paddr64
	 * If PVMAP assist is enabled, head and tail may be virt WKBUFF_PTR
	 */

}   /* soup_check_xxcple_rqst() */

#endif  /* SOUP_AUDIT_BUILD */
