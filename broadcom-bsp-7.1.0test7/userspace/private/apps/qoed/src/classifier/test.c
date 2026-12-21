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
#include <compiler.h>
#include <classifier.h>
#include <json-c/json.h>
#include <qoed_local.h>
#include <rules.h>
#include <tables.h>
#include <util.h>

static unsigned int test_hash(const void *data)
{
	const struct test_app *d = data;

	return d->dst_port;
}

static int test_cmp(const void *a, const void *b)
{
	const struct test_app *da = a, *db = b;

	return da->dst_port != db->dst_port;
}

static struct json_object *test_to_json(const void *data)
{
	const struct test_app *d = data;
	struct json_object *ob;

	ob = json_object_new_object();
	json_object_object_add(ob, "dst_port", json_object_new_int(d->dst_port));

	return ob;
}

static const char *test_format(const void *data, int concise)
{
	static char __thread buf[32];
	const struct test_app *d = data;

	snprintf(buf, sizeof(buf), "port=%u", d->dst_port);

	return buf;
}

static const struct classifier_field test_app_fields[] = {
	{
		.key			= "dst_port",
		.description		= "Test destination port",
		.type			= FIELD_U16,
		.data_offset		= offsetof(struct test_app, dst_port),
		.is_primary		= 1,
		.specificity		= 90,
		.specificity_group	= 0,
	},
};

const struct app_classifier test_app_classifier = {
	.name		= "test",
	.display	= "Test",
	.fields		= test_app_fields,
	.num_fields	= ARRAY_SIZE(test_app_fields),
	.bit_base	= MATCHER_BIT_TEST_DST_PORT,
	.hash		= test_hash,
	.cmp		= test_cmp,
	.to_json	= test_to_json,
	.format		= test_format,
};

struct rule_parser_entry test_app_yaml_entry = {
	.name	= "test_app_entry",
	.key	= "test",
	.start	= YAML_MAPPING_START_EVENT,
	.end	= YAML_MAPPING_END_EVENT,
	.events = {
		RULE_SCALAR_ENTRY("dst_port", rules_parse_u16,
				  MATCHER_BIT_TEST_DST_PORT,
				  matcher.classifiers.test.dst_port),
		NULL
	},
};

void test_update_ti_from_ct(struct conntrack *ct, struct ti_change *change)
{
	/* the ORIG tuple's destination port is the service port the
	 * connection was initiated toward; ct_tuple stores it in host
	 * byte order already (see conntrack.c's htons() on the way back
	 * out to the kernel), matching the decimal value parsed from YAML
	 */
	change->classifiers.test.dst_port = ct->orig.tuple.dst.port;
	set_bit(APP_CLASSIFIER_TEST, &change->__set_mask);

	debug("test classifier: dst_port=%u\n",
	      change->classifiers.test.dst_port);
}
