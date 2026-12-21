/***********************************************************************
 *
 * Copyright (c) 2026  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#ifndef VLAN_SUBIF_NETLINK_H
#define VLAN_SUBIF_NETLINK_H

#include <stdint.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <linux/if_link.h>
#include <linux/if_vlan.h>
#include <linux/pkt_sched.h>
#include <linux/pkt_cls.h>
#include <linux/tc_act/tc_mirred.h>
#include <linux/tc_act/tc_gact.h>
#include <linux/tc_act/tc_vlan.h>

#define NETLINK_BUFSIZE 2048
#define NETLINK_FLAGS_CREATE     (NLM_F_REQUEST | NLM_F_CREATE | NLM_F_EXCL | NLM_F_ACK)
#define NETLINK_FLAGS_MODIFY     (NLM_F_REQUEST | NLM_F_ACK)
#define NETLINK_FLAGS_DUMP       (NLM_F_REQUEST | NLM_F_DUMP)

#define QDISC_EXIST_RECV_TIMEOUT_SEC  3

#ifdef RDK_BUILD
#define TCA_VLAN_ACT_SAVE           108
#endif

struct vlan_qos_mapping
{
    uint32_t from;
    uint32_t to;
};

typedef enum
{
    TC_FILTER_FLOWER,
    TC_FILTER_U32,
    TC_FILTER_MATCHALL,
} tc_filter_type_t;

typedef enum
{
    TC_ACT_PASS,             /* gact: TC_ACT_OK */
    TC_ACT_DROP,             /* gact: TC_ACT_SHOT */
    TC_ACT_CONTINUE,         /* gact: TC_ACT_UNSPEC (continue to next filter) */
    TC_ACT_MIRRED_MIRROR,    /* mirred: TCA_EGRESS_MIRROR, continue */
    TC_ACT_MIRRED_REDIRECT,  /* mirred: TCA_EGRESS_REDIR, stolen */
    TC_ACT_VLAN_SAVE,        /* vlan: TCA_VLAN_ACT_SAVE, pipe */
    /* reserve: TC_ACT_VLAN_POP, TC_ACT_VLAN_PUSH, etc. */
} tc_action_type_t;

#define TC_MAX_ACTIONS  4

typedef struct tc_action_spec
{
    tc_action_type_t type;
    unsigned int target_ifindex;  /* for mirred: target dev ifindex; 0 = N/A */
    /* reserve: vlan_id for push, etc. */
} tc_action_spec_t;

/** Flower match keys; omit key by NULL pointer or negative value as documented. */
typedef struct tc_flower_match
{
    const uint8_t *dst_mac;      /* 6 bytes, NULL = omit */
    const uint8_t *dst_mac_mask; /* 6 bytes, NULL = full mask when dst_mac set */
    const uint8_t *src_mac;      /* 6 bytes, NULL = omit (reserve) */
    const uint8_t *src_mac_mask; /* 6 bytes, NULL = omit (reserve) */
    int num_vlans;               /* -1 = omit; else add TCA_FLOWER_KEY_NUM_OF_VLANS */
    int vlan_id;                 /* -1 = omit; else 0..4095, add TCA_FLOWER_KEY_VLAN_ID */
    uint16_t vlan_eth_type;      /* 0 = omit; else e.g. ETH_P_8021Q, add TCA_FLOWER_KEY_ETH_TYPE */
    /* reserve: ip_proto, dst_ip, src_port, etc. */
} tc_flower_match_t;

/** U32 key format: u8/u16 at offset, or full 32-bit. */
typedef enum
{
    U32_KEY_U8,    /* match u8 val mask at off: high 8 bits of 32-bit BE load */
    U32_KEY_U16,   /* match u16 val mask at off: high 16 bits of 32-bit BE load */
    U32_KEY_U32,   /* match u32 val mask: full 32-bit */
} tc_u32_key_type_t;

/** U32 match: one key (u8, u16, or u32). Used when filter_type == TC_FILTER_U32. */
typedef struct tc_u32_match
{
    tc_u32_key_type_t key_type;  /* U32_KEY_U8, U32_KEY_U16, or U32_KEY_U32 */
    int32_t  key_off;            /* byte offset for u8/u16; 0 for u32 */
    uint32_t key_val32;          /* value: low 8/16 bits for u8/u16; full for u32 */
    uint32_t key_mask32;         /* mask: same */
} tc_u32_match_t;

typedef struct tc_rule_spec
{
    uint16_t protocol;           /* tcm_info lower 16 bits: ETH_P_ALL, ETH_P_8021Q, 0x800, etc. */
    int      is_ingress;         /* 1 = ingress, 0 = egress */
    tc_filter_type_t filter_type;
    tc_flower_match_t flower;    /* used when filter_type == TC_FILTER_FLOWER */
    tc_u32_match_t u32;          /* used when filter_type == TC_FILTER_U32 */
    tc_action_spec_t actions[TC_MAX_ACTIONS];
    int num_actions;             /* 1..TC_MAX_ACTIONS */
} tc_rule_spec_t;

/* Netlink helper functions for interface creation */
struct rtattr *vlanSubif_addAttrNest(struct nlmsghdr *nlh, int maxlen, int type);
void vlanSubif_addAttrNestEnd(struct nlmsghdr *nlh, struct rtattr *nest);
int vlanSubif_addAttr(struct nlmsghdr *nlh, int maxlen, int type, const void *data, int datalen);
int vlanSubif_addAttrStr(struct nlmsghdr *nlh, int maxlen, int type, const char *str);
int vlanSubif_addAttr32(struct nlmsghdr *nlh, int maxlen, int type, uint32_t data);
int vlanSubif_addAttr16(struct nlmsghdr *nlh, int maxlen, int type, uint16_t data);

int vlanSubif_netlinkOpen(void);
int vlanSubif_netlinkInit(char *buf, int bufsize, int msgType, int msgFlags,
                          int ifindex, struct nlmsghdr **nlh_out, struct tcmsg **tcm_out);
int vlanSubif_netlinkTalk(int fd, struct nlmsghdr *nlh);

/* Interface management using netlink */
int vlanSubif_netlinkCreateVlan(const char *lowerDevName,
                               const char *vlanDevName,
                               int vlanId,
                               int tpid,
                               const struct vlan_qos_mapping *qosMap,
                               int qosMapCount);

int vlanSubif_netlinkCreateMacvlan(const char *lowerDevName,
                                  const char *macvlanName,
                                  int mode);

int vlanSubif_netlinkCreateVfrwd(const char *lowerDevName, const char *vfrwdName);

int vlanSubif_netlinkDeleteIf(const char *ifName);

int vlanSubif_netlinkIfUp(const char *ifName);

int vlanSubif_netlinkIfDown(const char *ifName);

/* TC management using netlink */
int vlanSubif_qdiscExist(const char *ifName);
int vlanSubif_qdiscAdd(const char *ifName);
int vlanSubif_deleteTcFilterByPriority(const char *ifName, int isIngress, int prio);
int vlanSubif_tcRuleExists(const char *ifName, int isIngress, int prio);
int vlanSubif_addTcFilterRule_impl(const char *lowerDevName, int prio, const tc_rule_spec_t *spec);

/* High-level TC rule helpers */
int vlanSubif_addMatchallMirrorTcRule(const char *lowerDevName, int prio, const char *targetDevName);
int vlanSubif_addMatchallRedirectTcRule(const char *lowerDevName, int prio, const char *targetDevName);
int vlanSubif_addFlowerMacPassTcRule(const char *lowerDevName, int prio, const uint8_t *macAddr, int isTagged);
int vlanSubif_addFlowerDropUnicastTcRule(const char *lowerDevName, int prio);
int vlanSubif_addMatchallProtocolRedirectTcRule(const char *lowerDevName, int prio, uint16_t protocol, const char *targetDevName);
int vlanSubif_addLowerVlanTagTcRuleFlowerWithSave(const char *lowerDevName, int prio, int vlanId, int tpid);
int vlanSubif_addFlowerVlanPassTcRule(const char *lowerDevName, int prio, int vlanId, int tpid);

#endif /* VLAN_SUBIF_NETLINK_H */
