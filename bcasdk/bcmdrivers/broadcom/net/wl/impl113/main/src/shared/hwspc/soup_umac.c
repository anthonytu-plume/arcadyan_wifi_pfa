/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC SOUP WALN UpperMAC Protocol Stack User Plane Implementation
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

#if defined(SOUP_UMAC_BUILD)

// Default SOUP_PORTID_BLOCK_ID_[BGN .. END] PortOPS soup_ops_fn_t for UMAC plane
static soup_rc_t
_soup_umac_blk_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t arg_rqst, soup_arg_t arg_resp)
{
	soup_rc_t       rc = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_umac_t     * soup_umac     = (soup_umac_t*)ops_obj;
	soup_vmsg_t     * rqst_vmsg;
	soup_vmsg_t     * resp_vmsg;

	HWSPC_ASSERT(soup_umac == SOUP_UMAC(soup));
	BCM_REFERENCE(soup);
	BCM_REFERENCE(soup_umac);

	rqst_vmsg = arg_rqst.vmsg;
	resp_vmsg = arg_resp.vmsg;

	// All response handlers are now centralized in the UMAC plane
	HWSPC_RESP_HANDLER(dev, rqst_vmsg, resp_vmsg);

	return rc;
}   /* _soup_umac_blk_ops() */

// SOUP_PORTID_EOT_D3 PortOPS handler for TXPOST EOT processing
static soup_rc_t
_soup_umac_eot_d3_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t arg_rqst, soup_arg_t arg_resp)
{
	soup_rc_t       rc = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_umac_t     * soup_umac     = (soup_umac_t*)ops_obj;
	soup_vmsg_t     * rqst_vmsg;
	soup_vmsg_t     * resp_vmsg;

	HWSPC_ASSERT(soup_umac == SOUP_UMAC(soup));
	HWSPC_ASSERT(arg_rqst.vptr != NULL);
	HWSPC_ASSERT(arg_resp.vptr != NULL);
	BCM_REFERENCE(soup);
	BCM_REFERENCE(soup_umac);

	rqst_vmsg = arg_rqst.vmsg;
	resp_vmsg = arg_resp.vmsg;

	// Verify this is a TXPOST command
	HWSPC_ASSERT(rqst_vmsg->trans_cmd == HWSPC_TRANS_CMD_TXPOST);
	HWSPC_ASSERT(resp_vmsg->trans_cmd == HWSPC_TRANS_CMD_TXPOST);

	HWSPC_RESP_EOT_HANDLER(dev, rqst_vmsg, resp_vmsg);

	return rc;
}   /* _soup_umac_eot_d3_ops() */

// SOUP_PORTID_EOTD11 PortOPS handler for RXDATA EOT processing
static soup_rc_t
_soup_umac_eotd11_ops(void * ops_obj, hwspc_dev_t * dev,
	soup_arg_t arg_rqst, soup_arg_t arg_resp)
{
	soup_rc_t       rc = SOUP_RC_OK_SUCC;
	soup_t          * soup          = HWSPC_DEV_SOUP(dev);
	soup_umac_t     * soup_umac     = (soup_umac_t*)ops_obj;
	soup_vmsg_t     * rqst_vmsg;
	soup_vmsg_t     * resp_vmsg;

	HWSPC_ASSERT(soup_umac == SOUP_UMAC(soup));
	HWSPC_ASSERT(arg_rqst.vptr != NULL);
	HWSPC_ASSERT(arg_resp.vptr != NULL);
	BCM_REFERENCE(soup);
	BCM_REFERENCE(soup_umac);

	rqst_vmsg = arg_rqst.vmsg;
	resp_vmsg = arg_resp.vmsg;

	// Verify this is a RXDATA command
	HWSPC_ASSERT(rqst_vmsg->trans_cmd == HWSPC_TRANS_CMD_RXDATA);
	HWSPC_ASSERT(resp_vmsg->trans_cmd == HWSPC_TRANS_CMD_RXDATA);

	HWSPC_RESP_EOT_HANDLER(dev, rqst_vmsg, resp_vmsg);

	return rc;
}   /* _soup_umac_eotd11_ops() */

static soup_rc_t
_soup_umac_open_ops(void * ops_obj, hwspc_dev_t * dev,
                    soup_arg_t arg1_null, soup_arg_t arg2_null)
{
	soup_rc_t       rc = SOUP_RC_OK_SUCC;
	soup_t          * soup = HWSPC_DEV_SOUP(dev);
	soup_umac_t     * soup_umac = SOUP_UMAC(soup);
	soup_portid_t   portid_iter;

	HWSPC_ASSERT(soup_umac == (soup_umac_t*)ops_obj);

	soup_umac->wlc = HWSPC_DEV_WLC(dev);
	soup_umac->adt_code = SOUP_UMAC_ADT_CODE;

	// Register UMAC callback for events occuring on HWSPC Blocks
	// All response handlers are now centralized in the UMAC plane,
	// even for blocks enabled in hardware(PHYS_CORE)
	for (portid_iter = SOUP_PORTID_BLOCK_ID_BGN;
	     portid_iter < SOUP_PORTID_BLOCK_ID_END; ++portid_iter)
	{
		rc += soup_register(dev, soup_umac, _soup_umac_blk_ops,
	                            portid_iter, SOUP_PLANEID_UMAC);
	}

	// Register UMAC callback for EOT_D3 to process TXPOST at EOT
	rc += soup_register(dev, soup_umac, _soup_umac_eot_d3_ops,
	                    SOUP_PORTID_EOT_D3, SOUP_PLANEID_UMAC);

	// Register UMAC callback for EOTD11 to process RXDATA at EOT
	rc += soup_register(dev, soup_umac, _soup_umac_eotd11_ops,
	                    SOUP_PORTID_EOTD11, SOUP_PLANEID_UMAC);

	if (! SOUP_RC_IS_OK(rc)) {
		HWSPC_ERROR((SOUP_FN_FMT "\n", SOUP_FN_VAL(rc)));
		HWSPC_ASSERT(SOUP_RC_IS_OK(rc));
	}

	// At this point SOUP UMAC Plane is bound to SOUP Framework, and open !
	HWSPC_TRACE((SOUP_FN_FMT "plane bound\n", SOUP_FN_VAL(rc)));
	return rc;
}   /* _soup_umac_open_ops() */

int
soup_umac_bind(hwspc_dev_t * dev)
{
	int rc = HWSPC_SUCCESS;
	soup_t * soup = HWSPC_DEV_SOUP(dev);
	soup_umac_t * soup_umac = SOUP_UMAC(soup);
	soup_ops_fn_t open_ops  = _soup_umac_open_ops;

	(void)soup_register(dev, (void*)soup_umac, open_ops,
	                    SOUP_PORTID_OPEN, SOUP_PLANEID_UMAC);

	HWSPC_TRACE((SOUP_FN_FMT "register %pS\n", SOUP_FN_VAL(rc), open_ops));
	return rc;
}   /* soup_umac_bind() */

#endif  /*  SOUP_UMAC_BUILD */
