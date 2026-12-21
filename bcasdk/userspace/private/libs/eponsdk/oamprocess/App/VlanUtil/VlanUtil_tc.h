/*
* <:copyright-BRCM:2021:proprietary:epon
* 
*    Copyright (c) 2021 Broadcom 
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
*/

#if !defined(VlanUtil_tc_h)
#define VlanUtil_tc_h
#include "bcm_tc.h"

#define VIF_PASSTHRU_CFG_CMD "ip link add link %s name %s type macvlan mode passthru"
#define VIF_VETH_CFG_CMD "ip link add %s type veth peer name %s"
#define VIF_VFRWD_CFG_CMD "ip link %s %s link %s type vfrwd"
#define VIF_DEL_CMD "ip link del %s"

#define TC_QDISC_CFG_CMD "tc qdisc add dev %s clsact"
#define TC_QDISC_DEL_CMD "tc qdisc del dev %s clsact"

#if defined(SKB_BCMMARK_SUPPORT)
#define TC_FILTER_FLOW_MARK_ALL \
  "tc filter add dev %s %s pri %u matchall action skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64

#define TC_FILTER_INGRESS_U32_MATCH_LLID_GOTO \
  "tc filter add dev %s ingress pri %u u32 match bcmmark 0x%" PRIx64 " 0x%" PRIx64 " action goto chain %u"

#define TC_FILTER_EGRESS_FLOWER_MATCH_ALL_SKBEDIT_MARK_PORT \
  "tc filter add dev %s egress pri %u matchall action skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64

#define TC_FILTER_U32_MARK \
  " match bcmmark 0x%" PRIx64 " 0x%" PRIx64
#else
#define TC_FILTER_FLOW_MARK_ALL \
  "tc filter add dev %s %s pri %u matchall action skbedit mark 0x%x/0x%x"

#define TC_FILTER_INGRESS_U32_MATCH_LLID_GOTO \
  "tc filter add dev %s ingress pri %u u32 match mark 0x%x 0x%x action goto chain %u"

#define TC_FILTER_EGRESS_FLOWER_MATCH_ALL_SKBEDIT_MARK_PORT \
  "tc filter add dev %s egress pri %u matchall action skbedit mark 0x%x/0x%x"

#define TC_FILTER_U32_MARK \
  " match mark 0x%x 0x%x"
#endif

#define TC_FILTER_DROP_ALL \
  "tc filter add dev %s %s pri %u matchall action drop"

#define TC_FILTER_REDIRECT_ALL \
  "tc filter add dev %s %s pri %u matchall action mirred egress redirect dev %s"

#define TC_FILTER_INRESS_POPSAVE_PASS_ALL \
  "tc filter add dev %s ingress pri %u chain 0 matchall action vlan pop_save pass"

#define TC_FILTER_INGRESS_CHAIN_DROP_ALL \
  "tc filter add dev %s ingress pri %u chain 0 matchall action drop"

#define TC_FILTER_EGRESS_CHAIN_DROP_ALL \
  "tc filter add dev %s egress pri %u chain 0 matchall action drop"

#define TC_FILTER_PUT_IF2VID_ALL \
  "tc filter add dev %s %s pri %u matchall action vlan push id %u continue"

#define TC_FILTER_POP_IF2VID_ALL \
  "tc filter add dev %s %s pri %u matchall action vlan pop continue"

#define TC_FILTER_EGRESS_FLOWER_MATCH_IFVID_GOTO \
  "tc filter add dev %s egress pri %u protocol 0x8100 flower vlan_id %u action vlan pop goto chain %u"

#define TC_FILTER_MATCH_FLOWER_DEL \
  "tc filter del dev %s %s pri %u 2>/dev/null || true"

#define TC_FILTER_MATCH_PROTOCOL_FLOWER \
  "tc filter add dev %s %s pri %u chain %u protocol 0x%x flower num_of_vlans %u"

#define TC_FILTER_MATCH_FLOWER \
  "tc filter add dev %s %s pri %u chain %u flower num_of_vlans %u"

#define TC_FILTER_MATCH_VLAN \
    "tc filter add dev %s %s pri %u protocol 802.1q flower vlan_id %d"

#define TC_FILTER_MATCH_DST_MAC \
  "tc filter add dev %s %s pri %d flower dst_mac %02x:%02x:%02x:%02x:%02x:%02x/ff:ff:ff:ff:ff:ff"

#define TC_FILTER_MATCH_U32 \
  "tc filter add dev %s %s pri %u u32"

#define TC_FILTER_ACT_CHAIN \
  " action goto chain %u"

#define TC_FILTER_DEV_DEL \
  "tc filter del dev %s %s"

#define TC_FILTER_CHAIN_DEL \
  "tc filter del dev %s %s pri %u chain %u"

#define TC_FILTER_CHAIN_MATCH_U32_DEL \
  "tc filter del dev %s %s pri %u chain %u"

#define TC_FILTER_CHAIN_MATCH_U32 \
  "tc filter add dev %s %s pri %u chain %u u32"

#define TC_FILTER_U32_MARK_PORT TC_FILTER_U32_MARK

#define TC_FILTER_U32_MARK_FLOW TC_FILTER_U32_MARK

#define TC_FILTER_U32_MARK_IFFWAN TC_FILTER_U32_MARK

#define TC_FILTER_U32_MARK_FLOW_ID TC_FILTER_U32_MARK

#define TC_FILTER_U32_ALWAYS_MATCH \
  " match u16 0 0x0 at 0"

#define TC_FILTER_U32_IN_DEV \
  " indev %s"

#define TC_ACTION \
  " action"

#define TC_ACTION_MIRRED \
  " mirred egress redirect dev %s"

#define TC_ACTION_MIRROR \
  " mirred egress mirror dev %s"

#define TC_ACTION_VLAN_POP_SAVE \
  " vlan pop_save"

#define TC_ACTION_VLAN_PUSH_RESTORE \
  " vlan push_restore"

#define TC_ACTION_VLAN_POP \
  " vlan pop"

#define TC_ACTION_VLAN_PUSH \
  " vlan push protocol %d priority %d id %d"

#define TC_ACTION_VLAN_MODIFY_ID \
  " vlan modify id %d"

#define TC_ACTION_VLAN_MODIFY_ID_PRI \
  " vlan modify id %d priority %d"

#define TC_ACTION_PEDIT_IP_DSCP \
  " pedit pedit munge ip dsfield set %d retain 0xfc"

#define TC_ACTION_PEDIT_IP6_TRAFFIC_CLASS \
  " pedit ex munge ip6 traffic_class set %d retain 0xfc"

#define SKB_MARK_PORT_VALUE(a)                 ((PORT_TYPE)(a)<<SKBMARK_PORT_S)
#define SKB_MARK_FLOWID_VALUE(a)               ((FLOW_ID_TYPE)(a)<<SKBMARK_FLOW_ID_S)
#define SKB_MARK_QUEUE_VALUE(a)                ((a)<<SKBMARK_Q_S)
#define SKB_MARK_IFFWAN_VALUE(a)               ((IFFWAN_TYPE)(a)<<SKBMARK_IFFWAN_MARK_S)

#define TC_ACTION_SKBEDIT_MARK \
  " skbedit mark 0x%x/0x%x"

#define TC_ACTION_SKBEDIT_BCMMARK \
  " skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64

#if defined(SKB_BCMMARK_SUPPORT)
#define TC_ACTION_SKBEDIT_MARK_PORT TC_ACTION_SKBEDIT_BCMMARK

#define TC_ACTION_SKBEDIT_MARK_FLOW TC_ACTION_SKBEDIT_BCMMARK
#else
#define TC_ACTION_SKBEDIT_MARK_PORT TC_ACTION_SKBEDIT_MARK

#define TC_ACTION_SKBEDIT_MARK_FLOW TC_ACTION_SKBEDIT_MARK
#endif

#define TC_ACTION_SKBEDIT_MARK_QUEUE TC_ACTION_SKBEDIT_MARK

#define TC_ACTION_DROP \
  " drop"

#define TC_ACTION_PASS \
  " pass"

#define TC_FILTER_FLOWER_OUT_VLAN_ID            " vlan_id %u"
#define TC_FILTER_FLOWER_OUT_VLAN_PRI           " vlan_prio %u"
#define TC_FILTER_FLOWER_OUT_VLAN_ETHTYPE       " vlan_ethtype 0x%x"

#define TC_FILTER_FLOWER_INN_VLAN_ID            " cvlan_id %u"
#define TC_FILTER_FLOWER_INN_VLAN_PRI           " cvlan_prio %u"
#define TC_FILTER_FLOWER_INN_VLAN_ETHTYPE       " cvlan_ethtype 0x%x"

#define TC_FILTER_FLOWER_INDEV                  " indev %s"

#define TC_FILTER_U32_INN_TPID                  " match u16 %u 0xffff at -2"
#define TC_FILTER_U32_INN_VLAN_ID               " match u16 %u 0x0fff at 0"
#define TC_FILTER_U32_INN_VLAN_PRI              " match u16 %u 0xf000 at 0"

#define TC_FILTER_U32_ETHERTYPE                 " match u16 %u 0xffff at 2"

#define TC_DIR_KEY(a)     (((a) == VLAN_DIRECTION_RX)?"ingress":"egress")

#define MATCH_OUTER_VLAN(clause)        ((clause).vlanFilter[0].fiedlFlags)
#define MATCH_INNER_VLAN(clause)        ((clause).vlanFilter[1].fiedlFlags)

#define MAX_VLAN_TC_RULES_NUM_PER_IF     (64*3)
#define PRIO_INTERVAL                    1024
#define DEF_TC_RULE_PRIO                 (2048*7)
#define LOWEST_RULE_PRIO                 (0xFFFF - 1)
#define HIGHEST_RULE_PRIO                 2

/* PKTCBL only */
#define SFU_ROUTE_IF_MAX_NUM           2
#define TC_FILTER_DST_MAC_EMTA_PRIO    10
#define TC_FILTER_DST_MAC_EPTA_PRIO    12
#define TC_FILTER_DST_MAC_MCAST_PRIO   14
#define TC_FILTER_DEFAULT_RULE_PRIO    60000
#define TC_FILTER_BCAST_RULE_PRIO      (LOWEST_RULE_PRIO - 2)

#define EAPOL_RULE_ID                    (BCM_TC_CHAIN_ID_EPON_BASE + 2) /* For EAPOL redirect to oam from epon0 */
#define CHAIN_INTERVAL                   10
#define LLID_CHAIN_ID(a)                 (BCM_TC_CHAIN_ID_EPON_BASE + (a+1)*CHAIN_INTERVAL)  /* LLID 0 - 31, chain 30 - 350 */
#define LLID_U32_MATCH_PRI(a)            LLID_CHAIN_ID(a)
#define LLID_NEXT_PRI(a)                 ((a) + 2)
#define FLOWID_CHAIN_ID_BASE             (BCM_TC_CHAIN_ID_EPON_BASE + 380) /*it is 400*/
#define FLOWID_CHAIN_ID(a)               (FLOWID_CHAIN_ID_BASE + (a)*CHAIN_INTERVAL)  /* veipx 0 - 7, chian 400 - 470 */
#define FLOWID_U32_MATCH_PRI(a)          FLOWID_CHAIN_ID(a)

#define STATIC_CHAIN_INTERVAL            (CHAIN_INTERVAL*4)

#define SKB_INVLAID_FLOWID SKBMARK_FLOW_ID_RESERVED_255

/* mcast tc rule definitions */
#define TC_MCAST_CHAIN_MATCH_VLAN\
    "tc filter add dev %s %s pri %u chain %u protocol 802.1q flower vlan_id %d"
/* mcast vlan mark: SKBMARK_FLOW_ID_M + SKBMARK_PORT_M*/
#if defined(SKB_BCMMARK_SUPPORT)
#define TC_MCAST_FILTER_INDEV_MARK \
    "tc filter add dev %s %s pri %u u32 indev %s match bcmmark 0x%" PRIx64 " 0x%" PRIx64

#define TC_MCAST_ACTION_MARK_POPVLAN_REDIRECT \
    " action skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64 " action vlan pop action mirred egress redirect dev %s"
#else
#define TC_MCAST_FILTER_INDEV_MARK \
    "tc filter add dev %s %s pri %u u32 indev %s match mark 0x%x 0x%x"

#define TC_MCAST_ACTION_MARK_POPVLAN_REDIRECT \
    " action skbedit mark 0x%x/0x%x action vlan pop action mirred egress redirect dev %s"
#endif
#define TC_MCAST_FILTER_INDEV \
    "tc filter add dev %s %s pri %u flower indev %s"

#define TC_ACTION_PUSHVLAN_PASS \
    " action vlan push id %u pass"
#define TC_ACTION_POPVLAN_PASS \
    " action vlan pop pass"

#define TC_ACTION_POLICER \
    " action police pkts_rate %u pkts_burst %u conform-exceed drop/continue"

#define TC_BCAST_ADDR_MATCH \
    "tc filter add dev %s %s pri %d flower dst_mac ff:ff:ff:ff:ff:ff"
#define TC_MCAST_ADDR_MATCH \
    "tc filter add dev %s %s pri %d flower dst_mac 01:00:00:00:00:00/01:00:00:00:00:00"
#define TC_MCAST_CHAIN_MATCH_BCAST \
    "tc filter add dev %s %s pri %d chain %u flower dst_mac ff:ff:ff:ff:ff:ff"
#define TC_IPV4_MCAST_ADDR_MATCH \
    "tc filter add dev %s %s pri %d flower dst_mac 01:00:5e:00:00:00/ff:ff:ff:00:00:00"
#define TC_IPV6_MCAST_ADDR_MATCH \
    "tc filter add dev %s %s pri %d flower dst_mac 33:33:00:00:00:00/ff:ff:00:00:00:00"
#define TC_MCAST_CHAIN_MATCH_PROTO \
    "tc filter add dev %s %s pri %d chain %u protocol %s"
#define TC_MCAST_MACTH_VLAN_IGMP \
    " 802.1q flower vlan_ethtype ip ip_prot 2"
#define TC_MCAST_MATCH_VLAN_MLDV2 \
    " 802.1q flower vlan_ethtype ipv6 ip_proto icmpv6 type 143"
#define TC_MCAST_MATCH_VLAN_MLDV1_REPORT \
    " 802.1q flower vlan_ethtype ipv6 ip_proto icmpv6 type 131"
#define TC_MCAST_MATCH_VLAN_MLDV1_DONE \
    " 802.1q flower vlan_ethtype ipv6 ip_proto icmpv6 type 132"
#define TC_MCAST_MACTH_IGMP \
    " ip flower ip_prot 2"
#define TC_MCAST_MATCH_MLDV2 \
    " ipv6 flower ip_proto icmpv6 type 143"
#define TC_MCAST_MATCH_MLDV1_REPORT \
    " ipv6 flower ip_proto icmpv6 type 131"
#define TC_MCAST_MATCH_MLDV1_DONE \
    " ipv6 flower ip_proto icmpv6 type 132"

/* use flow id and port id field to mark mcast vlan id , VLANID [11:8] ==> Mark Port, VLANID[7:0]==>Mark FlowId*/
#define SKB_MCAST_VLAN_MARK(a) (SKB_MARK_FLOWID_VALUE((a)&0xff)|SKB_MARK_PORT_VALUE((a)>>8))
#define MCAST_CHAIN_ID BCM_TC_CHAIN_ID_EPON_BASE

#define MAX_TC_MCAST_RULES_NUM 2048
typedef struct
{
    U8 dir;
    U8 valid;
    U8 used;
    S16 prevIdx;
    U16 vlanId;
    U16 chainId;
    U32 prio;
    char devName[IFNAMSIZ];
} vlan_tc_mcast_rule_data;

typedef struct
{
    vlan_direction_t dir;
    U8 valid;
    U8 tags;
    short skbMark;
    U32 prio;
} vlan_tc_rule_data;

typedef struct
{
    char devName[IFNAMSIZ];
    U32 lowestPri[VLAN_DIRECTION_MAX];
    vlan_tc_rule_data tcRules[MAX_VLAN_TC_RULES_NUM_PER_IF];
} vlan_tc_rule_if;

int EponVlanTcLocalSwitchDelRule(void);

int EponVlanTcLocalSwitchAddRule(void);

void EponVlanTcFloodUnknownRuleSet(const char *ifname, BOOL flood);

int  EponVlanTcInsertRule(const char* ifName,
                          const vlan_direction_t direction,
                          EponVlanRule *vlanRule,
                          U32 *ruleId);

int EponVlanTcDelRuleById(const char *devName, 
                          const vlan_direction_t direction,  
                          const U32 rule_idx);

int EponVlanTcCreateSubInterface(const char *ifName, const char *subIfName, U16 skbMarkPort);

int EponVlanTcSetDefaultRuleForSfuRoute(Bool emta, Bool epta);

void CtcMcastTcInterfaceCreate(void);
int EponVlanTcMcastSetVlanDefault(const char *rxIfName, const char *txIfName);

int EponVlanTcMcastClrVlanDefault(const char *rxIfName, const char *txIfName);
int EponVlanTcMcastSetUpStreamVlanTag(const char* txIfName, 
                                      const char* rxIfName, 
                                      U16 vid, int *pIdx);

int EponVlanTcMcastClrUpStreamVlanTag(int pIdx);
int EponVlanTcMcastSetPortVlanRules(const char* rxIfName, 
                                    const char* txIfName, 
                                    U16 rxVid, U16 txVid, 
                                    vlan_Action_t vlanAct, int *pIdx);
int EponVlanTcMcastClrPortVlanRules(int pIdx);
int EponVlanTcMcastSetDsIptvRxRules(const char* rxIfName, 
                                    const char* rxVlanIfName, 
                                    U16 vid, int *pIdx);

int EponVlanTcMcastClrDsIptvRxRules(int pIdx);

int EponVlanTcLinkLoopbackEnable(char *realDevName, U8 link);
int EponVlanTcLinkLoopbackDisable(char *realDevName, U8 link);
void CtcMcastTcInterfaceCreate(void);
int CtcTcMcastWanInit(void);
int CtcTcMcastLanInit(void);

int EponVlanTcSetDefaultAction(const char *ifName,
                                   vlan_direction_t tableDir,
                                   vlan_Action_t defaultAction,
                                   char *defaultRxDevName, 
                                   int minNumTags,
                                   int maxNumTags);
void EponTcSetCpuToWanService(const char *ifName, Bool enable);
void EponVlanTcCreateVlanFlows(char *rxVlanDevName, char *txVlanDevName);
void EponVlanTcDeleteVlanFlows(char *rxVlanDevName, char *txVlanDevName);
void EponVlanTcSetTpidTable(char *realDevName, unsigned int *tpidTable);
void EponVlanTcSetDevMode(char *realDevName, vlan_Mode_t mode);

int EponVlanTcCreateVlanInterface(char *realDevName, char *vlanDevName);
int EponVlanTcDeleteVlanInterface(char *vlanDevName);
int EponVlanTcSetSfuEponDefaultRule(void);
int EponVlanTcSetSfuUniDefaultRule(char *realDevName, char *vlanDevName);
int EponVlanTcDelSfuUniDefaultRule(char *realDevName, char *vlanDevName);
int EponVlanTcCreateHguEponBridge(void);
int EponVlanTcDeleteHguEponBridge(void);
int EponVlanTcCreateHguPeerInterface(U8 portId);
int EponVlanTcDeleteHguPeerInterface(U8 portId);
int EponVlanTcSetHguUniDefaultRule(char *vlanDevName);
int EponVlanTcSetHguEponDefaultRule(void);
int EponVlanTcSetDefaultRuleForSfuRoute(Bool emta, Bool epta);
int EponVlanTcQdiscExist(const char *ifName);
void EponVlanTcResourceInited(void);

int EponDpoeTcCreateEapolRule();
int EponDpoeTcDeleteEapolRule();

#endif /* VlanUtil_tc_h */
