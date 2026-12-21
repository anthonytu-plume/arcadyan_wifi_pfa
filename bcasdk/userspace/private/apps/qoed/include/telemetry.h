/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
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
#ifndef _TELEMETRY_H
#define _TELEMETRY_H
#include <stdlib.h>
#include <string.h>
#include <compiler.h>
#include <list.h>
#include <types.h>

struct json_object;
struct ipc_client;
struct ipc_request_result;
struct telemetry_conntrack;
struct telemetry_item;

enum telemetry_type {
	TEL_TYPE_TI,
	TEL_TYPE_CT,
	TEL_TYPE_DEV,
};

/* telemetry items are stored as a list inside an ipc_client */
struct telemetry_item {
	int			type;
	void			*data;
	unsigned int		conntrack_count;
	struct list_head	telemetry_conntracks;
	struct list_head	node;
};

struct histogram {
	int		num_bins;
	u32		min;
	u32		max;
	u64		sum;
	u64		sum_sq;
	u32		count;
	unsigned int	bin[];
};

struct tm_metric_cfg {
	char			*name;
	bool			enabled;
	int			num_bins;
	unsigned int		*bin_limits;
	struct list_head	node;
};

struct tm_group_cfg {
	char			*name;
	struct list_head	metrics;
	struct list_head	node;
};

/* per-module telemetry configuration and state, per client. */
struct telemetry_module_cfg {
	u8			enabled;
	unsigned int		duration;
	unsigned int		rate;
	struct timespec		start_ts;
	struct timespec		last_ts;
	struct list_head	groups;
	/* module-private runtime state */
	void			*state;
};

struct telemetry_module {
	const char		*name;
	int			index;
	size_t			state_size;
	size_t			tc_priv_size;

	int			(*is_supported)(int force_recheck);
	struct json_object	*(*get_support)(const struct telemetry_module *mod);
	int			(*config_validate)(const struct telemetry_module *mod,
						   const struct telemetry_module_cfg *cfg,
						   struct ipc_request_result *res);
	int			(*config_differs)(const struct telemetry_module *mod,
						  const struct telemetry_module_cfg *old_cfg,
						  const struct telemetry_module_cfg *new_cfg);
	int			(*init)(const struct telemetry_module *mod,
					struct ipc_client *client,
					struct telemetry_module_cfg *cfg);
	void			(*deinit)(const struct telemetry_module *mod,
					  struct ipc_client *client,
					  struct telemetry_module_cfg *cfg);
	int			(*track_ct)(const struct telemetry_module *mod,
					    struct ipc_client *client,
					    struct telemetry_module_cfg *cfg,
					    struct telemetry_item *item,
					    struct telemetry_conntrack *tc);
	int			(*untrack_ct)(const struct telemetry_module *mod,
					      struct ipc_client *client,
					      struct telemetry_module_cfg *cfg,
					      struct telemetry_item *item,
					      struct telemetry_conntrack *tc);
	struct json_object	*(*get_stats)(const struct telemetry_module *mod,
					      struct ipc_client *client,
					      struct telemetry_module_cfg *cfg,
					      struct telemetry_item *item);
	int			(*should_run)(const struct telemetry_module *mod,
					      struct telemetry_module_cfg *cfg,
					      u64 cur);
};

extern struct telemetry_module bnl;
extern struct telemetry_module qstat;
extern struct telemetry_module wifi_mac_telemetry;

static struct telemetry_module *telemetry_modules[] = {
	&bnl,
	&qstat,
	&wifi_mac_telemetry,
};

#define for_each_telemetry_module(module, idx) \
	for ((idx) = 0; \
	     (idx) < ARRAY_SIZE(telemetry_modules) && \
		     ((module) = telemetry_modules[idx], 1); \
	     (idx)++)

#define for_each_telemetry_module_reverse_cont(module, idx) \
	for (; (idx) >= 0 && (module = telemetry_modules[idx], 1); (idx)--)

#define DECLARE_PERMODULE(args)	args[ARRAY_SIZE(telemetry_modules)]

/* per-client telemetry configuration */
struct telemetry_cfg {
	DECLARE_PERMODULE(struct telemetry_module_cfg mod);
};

enum telemetry_conntrack_flags {
	TCF_ORIG_ERROR_BIT = 0,
	TCF_REPL_ERROR_BIT,
};

/* each telemetry item has a list of attached conntracks and their
 * corresponding telemetry module info.
 */
struct telemetry_conntrack {
	struct conntrack	*ct;
	/* permodule telemetry_conntrack data is allocated for each telemetry
	 * module when the TC is added to the subscriptions list
	 */
	DECLARE_PERMODULE(void *priv);
	unsigned long		enabled_mask;
	unsigned long		flags;
	struct list_head	node;
};

#define telemetry_get_tc_priv(_mod, _tc)	((_tc)->priv[(_mod)->index])
#define telemetry_get_module_cfg(_mod, _client) \
	(&(_client)->subscriptions.telemetry.mod[(_mod)->index])

struct tm_metric_cfg *tm_find_metric(struct list_head *metrics,
				     const char *name);
struct tm_metric_cfg *tm_find_metric_in_group(struct list_head *groups,
					      const char *group_name,
					      const char *metric_name);
struct tm_group_cfg *tm_find_group(struct list_head *groups, const char *name);

/* Initialize a metric group with multiple metrics sharing the same bin config */
int tm_init_group(struct list_head *groups, const char *group_name,
		  const char * const *metric_names, int num_metrics,
		  const unsigned int *default_bins, int num_bins);
void tm_cfg_init(struct telemetry_module_cfg *cfg);
void tm_cfg_free(struct telemetry_module_cfg *cfg);
char *format_telemetry_item(struct telemetry_item *item);
char *tm_group_name(const struct telemetry_module *mod,
		    struct telemetry_item *item);

static inline bool
tm_bin_limits_equal(const unsigned int *a, const unsigned int *b, int num_bins)
{
	return memcmp(a, b, (num_bins - 1) * sizeof(*a)) == 0;
}

#define tm_publish_error(mod, client, item, title, fmt, ...) \
	({	\
		typeof(item) ___item = (item); \
		char ___title[256]; \
		snprintf(___title, sizeof(___title), "%s: %s", \
			 (mod)->name, title); \
		publish_notification(client, 0, ___title, \
				     tm_group_name(mod, ___item), \
				     json_object_new_telemetry_ref(___item), \
				     fmt, ##__VA_ARGS__); \
	})

void client_add_telemetry_item(struct ipc_client *client, int type, void *data);
void client_delete_telemetry_item(struct ipc_client *client,
				  struct telemetry_item *item);
void client_delete_telemetry(struct ipc_client *client);
void telemetry_add_conntrack(struct conntrack *ct);
int telemetry_set_subscriptions(struct ipc_client *client,
				struct json_object *telemetry_json,
				struct ipc_request_result *res);

struct json_object *json_object_new_telemetry_ref(struct telemetry_item *item);
struct histogram *alloc_histogram(int num_bins);
char *format_histogram(struct histogram *h);
struct json_object *json_object_new_bin_limits(const unsigned int *limits,
					       int num_limits);
struct json_object *json_object_new_histogram(struct histogram *hist);
struct json_object *json_object_new_named_metric(const char *name,
						 struct histogram *hist);
int tm_should_run_generic(const struct telemetry_module *mod,
			  struct telemetry_module_cfg *cfg, u64 cur);

int telemetry_init(void);
void telemetry_exit(void);

#endif /* _TELEMETRY_H */
