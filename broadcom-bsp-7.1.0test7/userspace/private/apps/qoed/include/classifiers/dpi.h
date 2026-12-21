/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#ifndef CLASSIFIERS_DPI_H
#define CLASSIFIERS_DPI_H

#include <stddef.h>
#include <types.h>

struct nfnl_ct;
struct ti_change;

struct dpi_app {
	u32	id;
	u16	category;
};

#define DPI_APP_BITS \
	MATCHER_BIT_DPI_APP_ID, \
	MATCHER_BIT_DPI_APP_CAT

extern const struct app_classifier dpi_app_classifier;
extern struct rule_parser_entry dpi_app_yaml_entry;

#define DPI_APP_MODULE(X) \
	X(dpi, DPI, struct dpi_app, dpi_app_classifier, DPI_APP_BITS)

struct dpi_dev {
	u32	id;
	u16	cat;
	u16	family;
	u16	vendor;
	u16	os;
	u16	os_class;
	u16	prio;
};

#define DPI_DEV_BITS \
	MATCHER_BIT_DPI_DEV_ID, \
	MATCHER_BIT_DPI_DEV_CAT, \
	MATCHER_BIT_DPI_DEV_FAMILY, \
	MATCHER_BIT_DPI_DEV_VENDOR, \
	MATCHER_BIT_DPI_DEV_OS, \
	MATCHER_BIT_DPI_DEV_OS_CLASS

extern const struct dev_classifier dpi_dev_classifier;
extern struct rule_parser_entry dpi_dev_yaml_entry;

#define DPI_DEV_MODULE(X) \
	X(dpi, DPI, struct dpi_dev, dpi_dev_classifier, DPI_DEV_BITS)

void dpi_update_ti_from_netlink(struct nfnl_ct *nfct, struct ti_change *change);

#endif /* CLASSIFIERS_DPI_H */
