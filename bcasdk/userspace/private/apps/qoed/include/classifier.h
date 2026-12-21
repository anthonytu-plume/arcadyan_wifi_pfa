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
#ifndef _CLASSIFIER_H
#define _CLASSIFIER_H

#include <stddef.h>
#include <types.h>
#include <compiler.h>

enum classifier_field_type {
	FIELD_U8,
	FIELD_U16,
	FIELD_U32,
	FIELD_U64,
};

struct classifier_field {
	const char			*key;
	const char			*description;
	enum classifier_field_type	type;
	size_t				data_offset;
	/* is_primary determines if the UI will show this field as part of the
	 * traffic instance
	 */
	int				is_primary;
	int				specificity;
	int				specificity_group;
};

struct json_object;

struct app_classifier {
	const char			*name;
	const char			*display;

	const struct classifier_field	*fields;
	int				num_fields;
	int				bit_base;

	/* optional overrides (NULL = use generic derived from fields) */
	unsigned int		(*hash)(const void *data);
	int			(*cmp)(const void *a, const void *b);
	int			(*match)(const void *matcher_data,
					 unsigned long set_mask,
					 int bit_offset, const void *ti_data);

	struct json_object	*(*to_json)(const void *data);
	const char		*(*format)(const void *data, int concise);
	void			(*get_db)(struct json_object *parent);

	int			(*init)(void);
	void			(*exit)(void);
};

struct dev_classifier {
	const char			*name;

	const struct classifier_field	*fields;
	int				num_fields;
	int				specificity_group;
	int				bit_base;

	/* device data callbacks */
	struct json_object	*(*to_json)(const void *data);
	const char		*(*format)(const void *data, int concise);
	void			(*on_device_free)(void *data);
};

/* forward declaration so classifier sub-headers can expose yaml entry externs */
struct rule_parser_entry;

/* include classifier type headers */
#if TEST_CLASSIFIER_SUPPORT
#include <classifiers/test.h>
#endif
#if DPI_SUPPORT
#include <classifiers/dpi.h>
#endif
#if TCAML_SUPPORT
#include <classifiers/tcaml.h>
#endif
#if NETDUMA_SUPPORT
#include <classifiers/netduma.h>
#endif

/* FOREACH_APP_CLASSIFIER(X) - iterate over all enabled app classifiers.
 * X(lower, UPPER, data_type, instance, NUM_FIELDS)
 *
 * lower     - token used as the struct field name and in offsetof()
 * UPPER     - token pasted after APP_CLASSIFIER_ to form APP_CLASSIFIER_<UPPER>
 *             enum values and array indices
 * data_type - full type including "struct", e.g. "struct dpi_app"
 * instance  - global struct app_classifier * for this classifier
 * bits      - list of matcher bits
 */
#define FOREACH_APP_CLASSIFIER(X) \
	IF_ENABLED(TEST_CLASSIFIER_SUPPORT, TEST_APP_MODULE(X)) \
	IF_ENABLED(DPI_SUPPORT, DPI_APP_MODULE(X)) \
	IF_ENABLED(TCAML_SUPPORT, TCAML_APP_MODULE(X)) \
	IF_ENABLED(NETDUMA_SUPPORT, NETDUMA_APP_MODULE(X))

/* FOREACH_DEV_CLASSIFIER(X) - iterate over all enabled device classifiers.
 * X(lower, UPPER, data_type, instance)
 *
 * lower     - token used as the struct field name and in offsetof()
 * UPPER     - token pasted after DEV_CLASSIFIER_ to form DEV_CLASSIFIER_<UPPER>
 *             enum values and array indices
 * data_type - full type including "struct", e.g. "struct dpi_dev"
 * instance  - global struct dev_classifier * for this classifier
 * bits      - list of matcher bits
 */
#define FOREACH_DEV_CLASSIFIER(X) \
	IF_ENABLED(DPI_SUPPORT, DPI_DEV_MODULE(X)) \
	IF_ENABLED(NETDUMA_SUPPORT, NETDUMA_DEV_MODULE(X))

#define _GEN_APP_ENUM(lower, UPPER, ...) \
	APP_CLASSIFIER_##UPPER,
enum app_classifier_id {
	FOREACH_APP_CLASSIFIER(_GEN_APP_ENUM)
	NUM_APP_CLASSIFIERS,
};

#define _GEN_APP_ARRAY(lower, UPPER, data_type, instance, ...) \
	[APP_CLASSIFIER_##UPPER] = &(instance),
static const struct app_classifier * const app_classifiers[] = {
	FOREACH_APP_CLASSIFIER(_GEN_APP_ARRAY)
};

#define _GEN_APP_FIELD(lower, UPPER, data_type, ...) \
	data_type lower;
struct classifier_app {
	FOREACH_APP_CLASSIFIER(_GEN_APP_FIELD)
};

#define _GEN_APP_OFFSET(lower, UPPER, ...) \
	[APP_CLASSIFIER_##UPPER] = offsetof(struct classifier_app, lower),
static const size_t app_classifier_offsets[] = {
	FOREACH_APP_CLASSIFIER(_GEN_APP_OFFSET)
};

#define _GEN_APP_SIZE(lower, UPPER, data_type, ...) \
	[APP_CLASSIFIER_##UPPER] = sizeof(data_type),
static const size_t app_classifier_sizes[] = {
	FOREACH_APP_CLASSIFIER(_GEN_APP_SIZE)
};

/* app classifier helpers */
static inline void *app_classifier_get_data(void *classifiers, int id)
{
	return classifiers + app_classifier_offsets[id];
}

static inline const void
*app_classifier_get_data_const(const void *classifiers, int id)
{
	return classifiers + app_classifier_offsets[id];
}

#define for_each_app_classifier(mod, idx)			\
	for ((idx) = 0;						\
	     (idx) < NUM_APP_CLASSIFIERS &&			\
	     ((mod) = app_classifiers[(idx)], 1);		\
	     (idx)++)

#define _GEN_DEV_ENUM(lower, UPPER, ...) DEV_CLASSIFIER_##UPPER,
enum dev_classifier_id {
	FOREACH_DEV_CLASSIFIER(_GEN_DEV_ENUM)
	NUM_DEV_CLASSIFIERS,
};

/* Aggregate device data struct: one entry per device */
#define _GEN_DEV_FIELD(lower, UPPER, dev_data_type, ...) dev_data_type lower;
struct classifier_dev {
	FOREACH_DEV_CLASSIFIER(_GEN_DEV_FIELD)
};

#define _GEN_DEV_ARRAY(lower, UPPER, dev_data_type, instance, ...) \
	[DEV_CLASSIFIER_##UPPER] = &instance,
static const struct dev_classifier * const dev_classifiers[] = {
	FOREACH_DEV_CLASSIFIER(_GEN_DEV_ARRAY)
};

#define _GEN_DEV_OFFSET(lower, UPPER, ...) \
	[DEV_CLASSIFIER_##UPPER] = offsetof(struct classifier_dev, lower),
static const size_t dev_classifier_offsets[] = {
	FOREACH_DEV_CLASSIFIER(_GEN_DEV_OFFSET)
};

/* device classifier helpers */
static inline void *dev_classifier_get_data(void *classifiers, int id)
{
	return classifiers + dev_classifier_offsets[id];
}

static inline const void *dev_classifier_get_data_const(const void *classifiers,
							int id)
{
	return classifiers + dev_classifier_offsets[id];
}

#define for_each_dev_classifier(mod, idx)			\
	for ((idx) = 0;						\
	     (idx) < NUM_DEV_CLASSIFIERS &&			\
	     ((mod) = dev_classifiers[(idx)], 1);		\
	     (idx)++)

/* matcher bits */
#define _GEN_APP_BITS(lower, UPPER, data_type, instance, bits) bits,
#define _GEN_DEV_BITS(lower, UPPER, data_type, instance, bits) bits,
enum matcher_field_bit {
	FOREACH_APP_CLASSIFIER(_GEN_APP_BITS)
	__MATCHER_CLASSIFIERS_END,

	MATCHER_MAC_BIT = __MATCHER_CLASSIFIERS_END,

	FOREACH_DEV_CLASSIFIER(_GEN_DEV_BITS)
	__MATCHER_DEV_CLASSIFIERS_END,

	__MATCHER_MAX_BIT = __MATCHER_DEV_CLASSIFIERS_END,
};

/* Generic helper declarations (implemented in src/classifier/classifier.c) */
struct specificity_group {
	int value;
	int group;
};

unsigned int classifier_hash(const struct classifier_field *fields,
			     int num_fields, const void *data);
int classifier_cmp(const struct classifier_field *fields,
		   int num_fields, const void *a, const void *b);
int classifier_match(const struct classifier_field *fields, int num_fields,
		     const void *matcher_data, unsigned long set_mask,
		     int bit_offset, const void *ti_data);
struct json_object *classifier_to_json(const struct classifier_field *fields,
				       int num_fields, const void *data);
int app_classifier_parse_matcher(const struct app_classifier *mod,
				 struct json_object *root, void *matcher_data,
				 unsigned long *set_mask, int bit_offset);
struct json_object
*app_classifier_matcher_to_json(const struct app_classifier *mod,
				const void *matcher_data,
				unsigned long set_mask, int bit_offset);
const char *classifier_format(const struct classifier_field *fields,
			      int num_fields, const void *data, int concise);
void app_classifier_build_specificity(struct specificity_group *table);

int dev_classifier_parse_matcher(const struct dev_classifier *mod,
				 struct json_object *root,
				 void *matcher_data,
				 unsigned long *set_mask,
				 int bit_base);
struct json_object
*dev_classifier_matcher_to_json(const struct dev_classifier *mod,
				const void *matcher_data,
				unsigned long set_mask, int bit_base);
void dev_classifier_build_specificity(struct specificity_group *table);

#endif /* _CLASSIFIER_H */
