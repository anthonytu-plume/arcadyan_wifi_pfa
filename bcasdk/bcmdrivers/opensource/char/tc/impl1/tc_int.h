/*
   <:copyright-BRCM:2015:DUAL/GPL:standard

      Copyright (c) 2015 Broadcom 
      All Rights Reserved

   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:

      As a special exception, the copyright holders of this software give
      you permission to link this software with independent modules, and
      to copy and distribute the resulting executable under terms of your
      choice, provided that you also meet, for each linked independent
      module, the terms and conditions of the license of that module.
      An independent module is a module which is not derived from this
      software.  The special exception does not apply to any modifications
      of the software.

   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.

   :>
 */

#ifndef ___TC_INGRESS_H___
#define ___TC_INGRESS_H___

#include <rdpa_api.h>
#include <linux/bcm_log.h>
#include <linux/version.h>
#include <linux/rhashtable.h>

struct net_device;
struct flow_rule;
struct tc_cls_u32_offload;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
#include <net/flow_offload.h>
#endif

#define CC_TC_DEBUG_ENABLE

#define isLogDebug bcmLog_logIsEnabled(BCM_LOG_ID_TC, BCM_LOG_LEVEL_DEBUG)
#define __logDebug(fmt, arg...)   BCM_LOG_DEBUG(BCM_LOG_ID_TC, fmt, ##arg)
#define __logInfo(fmt, arg...)    BCM_LOG_INFO(BCM_LOG_ID_TC, fmt, ##arg)
#define __logNotice(fmt, arg...)  BCM_LOG_NOTICE(BCM_LOG_ID_TC, fmt, ##arg)
#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_TC, fmt, ##arg)

#define __print(fmt, arg...) bcm_print(fmt, ##arg)

#if defined(CC_TC_DEBUG_ENABLE)
#define __debug(fmt, arg...)                    \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
            __print("%s:%d: " fmt, __FUNCTION__, __LINE__, ##arg); )

#else
#define __debug(fmt, arg...)
#endif

#define TC_VERSION              "1.0"
#if defined (__KERNEL__)
#define TC_VER_STR              "v" TC_VERSION
#else
#define TC_VER_STR              "v" TC_VERSION " " __DATE__ " " __TIME__
#endif
#define TC_MODNAME              "Broadcom TC Driver"

typedef union {
    uint32_t flags;
    struct {
        uint32_t police : 1;
        uint32_t reserved : 32;
    };
} tc_actions_t;

/* Policer mapping entry */
typedef struct {
    int index; /* TC policer index (key) */
    union {
        int rdpa_policer_id;
        int rdpa_meter_id;
    };
    bool is_meter;
    struct rhash_head ht_node;  /* Hash table node */
} tc_policer_entry_t;

extern struct rhashtable tc_policer_map;
extern const struct rhashtable_params tc_policer_map_params;

enum tc_entry_type {
    TC_ENTRY_FILTER,
    TC_ENTRY_MIRROR,
    TC_ENTRY_IF_FILTER,
    TC_ENTRY_STATIC_REASON,
};

struct tc_entry {
    unsigned long key;
    struct rhash_head ht_node;
    enum tc_entry_type type;
    union {
        struct {
            rdpa_traffic_dir dir;
            bdmf_object_handle ingress_port;
            union {
                int policer_id;
                int meter_id;
            };
            union {
                struct {
                    rdpa_ic_cfg_t cfg;
                    rdpa_ic_info_t flow;
                };
                struct {
                   int filter_idx;
                   rdpa_filter_ctrl_t filter_ctrl;
                   uint32_t opaque;
                };
                struct {
                    int reason; /* raw rdpa_cpu_reason, TC_ENTRY_STATIC_REASON only */
                };
            };
        };
        struct {
            bdmf_object_handle src_port;
            bdmf_object_handle dst_port;
            bool is_rx;
        };
    };
};

extern struct rhashtable tc_entries_ht;
extern const struct rhashtable_params tc_entries_ht_params;

int tc_runner_create_ic_object(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, int meter_id);
int tc_runner_del_ic_rule(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, int meter_id);
int tc_runner_get_ic_rule_stats(rdpa_traffic_dir dir, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow,
    uint64_t *bytes, uint64_t *packets);

int tc_runner_set_if_rule(bdmf_object_handle port, int filter_idx, rdpa_filter_ctrl_t *filter_ctrl,
    uint32_t filter_opaque, int meter_id);

int tc_runner_set_static_reason_meter(int reason, int meter_id);

/* tc_mirror.c */
bdmf_object_handle tc_dev2rdpa_port_obj(struct net_device *dev);
int tc_handle_mirred(struct net_device *dev, struct flow_rule *rule,
                     bool is_ingress_block, unsigned long cookie,
                     struct netlink_ext_ack *extack);
#ifdef TC_BCM_SUPPORT_U32_BASED_MIRROR
int tc_handle_mirred_u32(struct net_device *dev, struct tc_cls_u32_offload *f);
#endif
int tc_del_mirror(struct tc_entry *entry);

/* Internal initialization/cleanup functions (not exposed in public API) */
int tc_policer_init(void);
void tc_policer_exit(void);
void tc_meter_init(void);
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
int tc_meter_stats(struct flow_offload_action *fl_act);
#endif

int tc_ingress_init(void);
void tc_ingress_exit(void);
int tc_egress_init(void);
void tc_egress_exit(void);

#endif /* ___TC_INGRESS_H___ */
