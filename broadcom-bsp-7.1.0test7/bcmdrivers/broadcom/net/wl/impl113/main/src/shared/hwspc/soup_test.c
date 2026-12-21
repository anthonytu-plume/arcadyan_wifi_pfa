/*
 * ----------------------------------------------------------------------------
 *
 *  HWSPC SOUP TEST-Harness User Plane Implementation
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

#if defined(SOUP_TEST_BUILD)

static soup_rc_t
_soup_test_open_ops(void * ops_obj, hwspc_dev_t * dev,
                 soup_arg_t arg1_null, soup_arg_t arg2_null)
{
	soup_rc_t rc = SOUP_RC_OK_SUCC;
	soup_t * soup = HWSPC_DEV_SOUP(dev);
	soup_test_t * soup_test = SOUP_TEST(soup);

	HWSPC_ASSERT(soup_test == (soup_test_t*)ops_obj);

	soup_test->soup = HWSPC_DEV_SOUP(dev);
	soup_test->adt_code = SOUP_TEST_ADT_CODE;

	// At this point SOUP TEST Plane is bound to SOUP Framework, and open !
	HWSPC_TRACE((SOUP_FN_FMT "plane bound\n", SOUP_FN_VAL(rc)));
	return rc;
}   /* _soup_test_open_ops() */

int
soup_test_bind(hwspc_dev_t * dev)
{
	int rc = HWSPC_SUCCESS;
	soup_t * soup = HWSPC_DEV_SOUP(dev);
	soup_test_t * soup_test = SOUP_TEST(soup);
	soup_ops_fn_t open_ops  = _soup_test_open_ops;

	(void)soup_register(dev, (void*)soup_test, open_ops,
	                    SOUP_PORTID_OPEN, SOUP_PLANEID_TEST);

	HWSPC_TRACE((SOUP_FN_FMT "register %pS\n", SOUP_FN_VAL(rc), open_ops));
	return rc;
}   /* soup_test_bind() */

#endif  /*  SOUP_TEST_BUILD */
