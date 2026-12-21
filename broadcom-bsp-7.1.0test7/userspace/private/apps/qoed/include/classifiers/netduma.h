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
#ifndef CLASSIFIERS_NETDUMA_H
#define CLASSIFIERS_NETDUMA_H

#include <stddef.h>
#include <types.h>
#include <linux/bcm_classify.h>

enum ndma_db_type {
	NDMA_DB_TYPE_UNSPEC,
	NDMA_DB_TYPE_APP,
	NDMA_DB_TYPE_DEV_CAT,
	NDMA_DB_TYPE_DEV_TYPE,
	__NDMA_DB_TYPE_MAX,
};

enum ndma_app_attr {
	NDMA_APP_UNSPEC,
	NDMA_APP_ID,
	__NDMA_APP_MAX
};
#define NDMA_APP_MAX	(__NDMA_APP_MAX - 1)

enum ndma_dev_attr {
	NDMA_DEV_UNSPEC,
	NDMA_DEV_CATEGORY,
	NDMA_DEV_TYPE,
	NDMA_DEV_MODEL_NAME,
	NDMA_DEV_OS,
	NDMA_DEV_RESOLUTION,
	NDMA_DEV_VERSION,
	__NDMA_DEV_MAX
};
#define NDMA_DEV_MAX	(__NDMA_DEV_MAX - 1)

struct netduma_app {
	u32	app_id;
};

#define NETDUMA_APP_BITS \
	MATCHER_BIT_NETDUMA_APP_ID

extern const struct app_classifier netduma_app_classifier;
extern struct rule_parser_entry netduma_app_yaml_entry;

#define NETDUMA_APP_MODULE(X) \
	X(netduma, NETDUMA, struct netduma_app, netduma_app_classifier, \
	  NETDUMA_APP_BITS)

struct netduma_dev {
	u64	device_id;
	u16	category;
	u32	type;
	char	*model_name;
	char	*os;
	char	*resolution;
	char	*version;
};

#define NETDUMA_DEV_BITS \
	MATCHER_BIT_NETDUMA_CATEGORY, \
	MATCHER_BIT_NETDUMA_TYPE

extern const struct dev_classifier netduma_dev_classifier;
extern struct rule_parser_entry netduma_dev_yaml_entry;

#define NETDUMA_DEV_MODULE(X) \
	X(netduma, NETDUMA, struct netduma_dev, netduma_dev_classifier, \
	  NETDUMA_DEV_BITS)

const char *netduma_app_str(u32 id);
const char *netduma_cat_str(u16 id);
const char *netduma_type_str(u32 id);

#endif /* CLASSIFIERS_NETDUMA_H */
