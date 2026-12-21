/*
 *<:copyright-BRCM:2022:proprietary:epon
 *
 *   Copyright (c) 2022 Broadcom 
 *   All Rights Reserved
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 * :>
 */
////////////////////////////////////////////////////////////////////////////////
/// \file CtcClassLinuxstd.c
////////////////////////////////////////////////////////////////////////////////

//generic includes
#include "cms_util.h"
#include <string.h>
#include "Teknovus.h"
#include "Build.h"
#include "PortCapability.h"

//base includes
#include "OntConfigDb.h"

//app includes
#include "OamIeee.h"
#include "CtcOnuOam.h"
#include "CtcMLlid.h"
#include "CtcClassification.h"
#include "Ethernet.h"
#include "CtcEthControl.h"
#include "TkPlatform.h"
#include "EponDevInfo.h"
#include <linux/bcm_skb_defines.h>
#include "ethswctl_api.h"
#include "UniConfigDb.h"
#include "VlanUtil_defs.h"
#include "CtcVlan.h"
#include "Utils.h"

#define MAX_TC_RULES_PER_CLASS_RULES 12
#define CHECK_ETHTYPE(curr, new) {                                             \
    if (*curr != -1 && new != *curr)                                           \
    {                                                                          \
        EponSdkError("Ether type mismatch in clause configuration\n");         \
        return CtcRuleRetCodeBadParameters;                                    \
    }                                                                          \
    *curr = new;                                                               \
}

enum
{
    QOS_FLT_NSET,    // type don't care
    QOS_FLT_SET_TBD, // to be extend new TC rules for utag/tag, ipv4/v6, or udp/tcp type.
    QOS_FLT_SET_TAG, // to be extend 802.1Q/802.1AD tag rule, exclude utag rule
    QOS_FLT_SET_DONE // type has been decided
} qos_flt;

typedef struct
{
    U32 ruleIdx;
    char ifStr[IFNAMESIZ];
    char vidStr[BUFLEN_16];
    char vpriStr[BUFLEN_16];
    char iptosStr[BUFLEN_32];
    char dipStr[BUFLEN_64];
    char sipStr[BUFLEN_64];
    char dportStr[BUFLEN_16];
    char sportStr[BUFLEN_16];
    char smacStr[BUFLEN_32];
    char dmacStr[BUFLEN_32];
    char flowidStr[BUFLEN_80];
    char qidStr[BUFLEN_32];
} tcFilter_t;

extern classConfig_t *class_cfg;
extern int classCfgInited;

////////////////////////////////////////////////////////////////////////////////
/// update_filter_tc_rule - Update QoS filter TC rules on ingress real device.
///
/// This function add/delete QoS filter TC rules on ingress real device,
/// result in marking queueId to SKB, and mark flowId according to OAM rule priority,
/// ebtable will filter this flowId and set SKB priority base OAM configured pbit,
/// tag packet pbit will be updated on upsteam egress vlan device according to QoS pri map.
/// \params:
///     tag_type: indicate if protocol need to extend this TC rule for utag/tag
///     ether_type: indicate if need to extend this TC rule for IPv4/IPv6
///     l4_type: indicate if need to extend this TC rule for udp/tcp
///     offset: for unique prority ID for each TC rule
///     protoStr: TC "protocol" string
///     etypeStr: TC "vlan_ethtype" string
///     ipProtoStr: TC "ip_proto" string
///     pf: all other filters got from OAM clause
///     add: add or delete this rule
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
/* 
   Recursive call for extend TC rules, the end loop contidition is that input params 
   "tag_type/ether_type/l4_type" all have been set to QOS_FLT_SET_DONE or QOS_FLT_NSET
*/
static void update_filter_tc_rule(int tag_type, int ether_type, int l4_type, int offset,
                                  char *protoStr, char *etypeStr, char *ipProtoStr, tcFilter_t *pf,
                                  bool add)
{
    EponSdkDebug("%s class tc rule, tag type: (%s), ether type: (%s), l4 type: (%s)",
                 add ? "Add" : "Delete", tag_type != QOS_FLT_SET_DONE ? "Undecided" : "Done",
                 ether_type != QOS_FLT_SET_DONE ? "Undecided" : "Done",
                 tag_type != QOS_FLT_SET_DONE ? "Undecided" : "Done");

    if (l4_type == QOS_FLT_SET_TBD)
    {
        /* generate new rules for udp/tcp ip protocol, l4_type set to QOS_FLT_SET_DONE */
        update_filter_tc_rule(tag_type, ether_type, QOS_FLT_SET_DONE, offset * 2, protoStr,
                              etypeStr, "ip_proto udp", pf, add);

        update_filter_tc_rule(tag_type, ether_type, QOS_FLT_SET_DONE, offset * 2 + 1, protoStr,
                              etypeStr, "ip_proto tcp", pf, add);
    }
    else if (ether_type == QOS_FLT_SET_TBD)
    {
        /* generate new rules for ipv4/ipv6 packet, ether_type set to QOS_FLT_SET_DONE */
        update_filter_tc_rule(tag_type, QOS_FLT_SET_DONE, l4_type, offset * 2, "protocol ipv4",
                              "vlan_ethtype ipv4", ipProtoStr, pf, add);

        update_filter_tc_rule(tag_type, QOS_FLT_SET_DONE, l4_type, offset * 2 + 1, "protocol ipv6",
                              "vlan_ethtype ipv6", ipProtoStr, pf, add);
    }
    else if (tag_type == QOS_FLT_SET_TBD)
    {
        /* generate new rules for filter utag/tag packet, tag_type set to QOS_FLT_NSET/QOS_FLT_SET_DONE */
        update_filter_tc_rule(QOS_FLT_NSET, ether_type, l4_type, offset * 3, protoStr, etypeStr,
                              ipProtoStr, pf, add);

        update_filter_tc_rule(QOS_FLT_SET_DONE, ether_type, l4_type, offset * 3 + 1,
                              "protocol 802.1Q", etypeStr, ipProtoStr, pf, add);

        update_filter_tc_rule(QOS_FLT_SET_DONE, ether_type, l4_type, offset * 3 + 2,
                              "protocol 802.1ad", etypeStr, ipProtoStr, pf, add);
    }
    else if (tag_type == QOS_FLT_SET_TAG)
    {
        /* in case of vlanid or pbit have been set to filter */
        /* generate new rules for 1q/1ad tag packet, tag_type set to QOS_FLT_SET_DONE */
        update_filter_tc_rule(QOS_FLT_SET_DONE, ether_type, l4_type, offset * 2, "protocol 802.1Q",
                              etypeStr, ipProtoStr, pf, add);

        update_filter_tc_rule(QOS_FLT_SET_DONE, ether_type, l4_type, offset * 2 + 1,
                              "protocol 802.1ad", etypeStr, ipProtoStr, pf, add);
    }
    else
    {
        char cmdStr[LINUX_CMD_LEN_MAX * 2];
        U32 priority;

        /* Let tc rule prioity to an even digit */
        priority = TC_QOS_PRI_TOP + ((pf->ruleIdx * MAX_TC_RULES_PER_CLASS_RULES) + offset) * 2;

        if (add)
        {
            /* TC flower rules L2/L3/L4 field filter examples:  */
            /* tc filter add dev eth0 ingress pri 1000 chain 0 protocol 0x800 flower ip_tos 3 dst_ip 1.1.1.1 ip_proto udp dst_port 1024 action... */
            /* tc filter add dev eth0 ingress pri 1010 chain 0 protocol 802.1Q flower vlan_id 100 vlan_ethtype 0x800 src_ip 1.1.1.2 action...*/
            /* tc filter add dev eth0 ingress pri 1020 chain 0 protocol 802.1ad flower vlan_prio 2 vlan_ethtype 0x88a8 dst_ip 2000::1 action...*/
            /* tc filter add dev eth0 ingress pri 1030 chain 0 flower dst 00:00:00:00:00:01 action...*/
                         
            snprintf(cmdStr, sizeof(cmdStr), "tc filter add "
                        "dev %s ingress pri %d chain 0 %s flower "
                        "%s %s %s %s %s %s %s %s %s %s %s "
                        "action %s %s "
                        "goto chain %d",
                        pf->ifStr,
                        priority,
                        protoStr,
                        tag_type == QOS_FLT_NSET? "" : pf->vidStr,
                        tag_type == QOS_FLT_NSET? "" : pf->vpriStr,
                        tag_type == QOS_FLT_NSET? "" : etypeStr,
                        pf->iptosStr,
                        pf->dipStr,
                        pf->sipStr,
                        ipProtoStr,
                        pf->sportStr,
                        pf->dportStr,
                        pf->smacStr,
                        pf->dmacStr,
                        pf->qidStr,
                        pf->flowidStr,
                        TC_FWD_CHAIN_IDX);
        }
        else
        {
            snprintf(cmdStr, sizeof(cmdStr), "tc filter del dev %s ingress pri %d chain 0",
                     pf->ifStr, priority);
        }

        EponSdkDebug("Qos class rule: %s", cmdStr);
        EponRunSystemCommand(cmdStr);
    }
}

static void update_filter_rule(int uni_port, U8 index, U16 prty, bool add)
{
    CtcRuleClause *pClause = NULL;
    classRule_t *pRule;
    tcFilter_t tcFilter;
    tcFilter_t *pf = &tcFilter;
    char protoStr[BUFLEN_48];
    char etypeStr[BUFLEN_48];
    char ipProtoStr[BUFLEN_48];

    int tag_type;
    int ether_type;
    int l4_type;
    int type = 0;
    int i;
    UINT32 qIdMark;
#if defined(SKB_BCMMARK_SUPPORT)
    UINT64 flowIdMark;
#else
    UINT32 flowIdMark;
#endif

#define SET_ETHTYPE(type)                                                          \
    {                                                                              \
        if (ether_type != QOS_FLT_SET_DONE)                                        \
        {                                                                          \
            ether_type = QOS_FLT_SET_DONE;                                         \
            snprintf(protoStr, sizeof(protoStr), "protocol 0x%x", type);           \
            snprintf(etypeStr, sizeof(etypeStr), "vlan_ethtype 0x%x", type);       \
            if (tag_type == QOS_FLT_NSET) tag_type = QOS_FLT_SET_TBD;              \
        }                                                                          \
    }

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return;
    }

    memset((void *)&tcFilter, 0, sizeof(tcFilter));
    tag_type = QOS_FLT_NSET;
    ether_type = QOS_FLT_NSET;
    l4_type = QOS_FLT_NSET;

    protoStr[0] = '\0';
    etypeStr[0] = '\0';
    ipProtoStr[0] = '\0';

    pRule = &class_cfg[uni_port].rule[index];
    for (i = 0; i < pRule->numClause; i++)
    {
        CtcMatchValue6 *matchVal6 = NULL;
        CtcMatchValue16 *matchVal16 = NULL;

        pClause = &pRule->clause[i];
        matchVal6 = (CtcMatchValue6 *)pClause->clause6.value;
        matchVal16 = (CtcMatchValue16 *)pClause->clause16.value;

        switch (pClause->field)
        {
            case OamCtcFieldVlanPri:
                if (matchVal6->byte[5] <= 7)
                {
                    snprintf(pf->vpriStr, sizeof(pf->vpriStr), "vlan_prio %d", matchVal6->byte[5]);
                    tag_type = QOS_FLT_SET_TAG;
                }
                break;

            case OamCtcFieldVlanId:
                snprintf(pf->vidStr, sizeof(pf->vidStr), "vlan_id %d",
                         GET_VID(OAM_NTOHS(matchVal6->word[2])));
                tag_type = QOS_FLT_SET_TAG;
                break;

            case OamCtcFieldEthertype:
                type = OAM_NTOHS(matchVal6->word[2]);
                SET_ETHTYPE(type);
                break;

            case OamCtcFieldIPv4v6Version:
                type = ((unsigned int)matchVal16->byte[15] == CtcIpV4Version) ? EthertypeIp
                                                                              : EthertypeIpv6;
                SET_ETHTYPE(type);
                break;

            case OamCtcFieldIpTos:
                SET_ETHTYPE(EthertypeIp);
                snprintf(pf->iptosStr, sizeof(pf->iptosStr), "ip_tos 0x%x/0xFC",
                         matchVal6->byte[5] << 2);
                break;

            case OamCtcFieldIpPrec:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(pf->iptosStr, sizeof(pf->iptosStr), "ip_tos 0x%x/0xFC",
                         matchVal6->byte[5] << 2);
                break;

            case OamCtcFieldDaMac:
                snprintf(pf->dmacStr, sizeof(pf->dmacStr), "dst %02x:%02x:%02x:%02x:%02x:%02x",
                         matchVal6->byte[0], matchVal6->byte[1], matchVal6->byte[2],
                         matchVal6->byte[3], matchVal6->byte[4], matchVal6->byte[5]);
                break;

            case OamCtcFieldSaMac:
                snprintf(pf->smacStr, sizeof(pf->smacStr), "src %02x:%02x:%02x:%02x:%02x:%02x",
                         matchVal6->byte[0], matchVal6->byte[1], matchVal6->byte[2],
                         matchVal6->byte[3], matchVal6->byte[4], matchVal6->byte[5]);
                break;

            case OamCtcFieldDestIp:
                SET_ETHTYPE(EthertypeIp);
                snprintf(pf->dipStr, sizeof(pf->dipStr), "dst_ip %d.%d.%d.%d", matchVal6->byte[2],
                         matchVal6->byte[3], matchVal6->byte[4], matchVal6->byte[5]);
                break;

            case OamCtcFieldSrcIp:
                SET_ETHTYPE(EthertypeIp);
                snprintf(pf->sipStr, sizeof(pf->sipStr), "src_ip %d.%d.%d.%d", matchVal6->byte[2],
                         matchVal6->byte[3], matchVal6->byte[4], matchVal6->byte[5]);
                break;

            case OamCtcFieldIPv6DestAddr:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(pf->dipStr, sizeof(pf->dipStr), "dst_ip %x:%x:%x:%x:%x:%x:%x:%x",
                         OAM_NTOHS(matchVal16->word[0]), OAM_NTOHS(matchVal16->word[1]),
                         OAM_NTOHS(matchVal16->word[2]), OAM_NTOHS(matchVal16->word[3]),
                         OAM_NTOHS(matchVal16->word[4]), OAM_NTOHS(matchVal16->word[5]),
                         OAM_NTOHS(matchVal16->word[6]), OAM_NTOHS(matchVal16->word[7]));
                break;

            case OamCtcFieldIPv6SrcAddr:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(pf->sipStr, sizeof(pf->sipStr), "src_ip %x:%x:%x:%x:%x:%x:%x:%x",
                         OAM_NTOHS(matchVal16->word[0]), OAM_NTOHS(matchVal16->word[1]),
                         OAM_NTOHS(matchVal16->word[2]), OAM_NTOHS(matchVal16->word[3]),
                         OAM_NTOHS(matchVal16->word[4]), OAM_NTOHS(matchVal16->word[5]),
                         OAM_NTOHS(matchVal16->word[6]), OAM_NTOHS(matchVal16->word[7]));
                break;

            case OamCtcFieldIPv6DestPrefix:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(pf->dipStr, sizeof(pf->dipStr), "dst_ip %x:%x:%x:%x:%x:%x:%x:%x/%d",
                         OAM_NTOHS(matchVal16->word[0]), OAM_NTOHS(matchVal16->word[1]),
                         OAM_NTOHS(matchVal16->word[2]), OAM_NTOHS(matchVal16->word[3]),
                         OAM_NTOHS(matchVal16->word[4]), OAM_NTOHS(matchVal16->word[5]),
                         OAM_NTOHS(matchVal16->word[6]), OAM_NTOHS(matchVal16->word[7]) & 0xff00,
                         matchVal16->byte[15]);
                break;

            case OamCtcFieldIPv6SrcPrefix:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(pf->sipStr, sizeof(pf->sipStr), "src_ip %x:%x:%x:%x:%x:%x:%x:%x/%d",
                         OAM_NTOHS(matchVal16->word[0]), OAM_NTOHS(matchVal16->word[1]),
                         OAM_NTOHS(matchVal16->word[2]), OAM_NTOHS(matchVal16->word[3]),
                         OAM_NTOHS(matchVal16->word[4]), OAM_NTOHS(matchVal16->word[5]),
                         OAM_NTOHS(matchVal16->word[6]), OAM_NTOHS(matchVal16->word[7]) & 0xff00,
                         matchVal16->byte[15]);
                break;

            case OamCtcFieldIpType:
                SET_ETHTYPE(EthertypeIp);
                snprintf(ipProtoStr, sizeof(ipProtoStr), "ip_proto 0x%x", matchVal6->byte[5]);

                l4_type = QOS_FLT_SET_DONE;
                break;

            case OamCtcFieldIPv6NextHeader:
                SET_ETHTYPE(EthertypeIpv6);
                snprintf(ipProtoStr, sizeof(ipProtoStr), "ip_proto 0x%x",
                         OAM_NTOHS(matchVal16->word[7]));

                l4_type = QOS_FLT_SET_DONE;
                break;

            case OamCtcFieldL4DestPort:
                snprintf(pf->dportStr, sizeof(pf->dportStr), "dst_port %d",
                         OAM_NTOHS(matchVal6->word[2]));

                if (tag_type == QOS_FLT_NSET)
                    tag_type = QOS_FLT_SET_TBD;
                if (ether_type == QOS_FLT_NSET)
                    ether_type = QOS_FLT_SET_TBD;
                if (l4_type == QOS_FLT_NSET)
                    l4_type = QOS_FLT_SET_TBD;
                break;

            case OamCtcFieldL4SrcPort:
                snprintf(pf->sportStr, sizeof(pf->sportStr), "src_port %d",
                         OAM_NTOHS(matchVal6->word[2]));

                if (tag_type == QOS_FLT_NSET)
                    tag_type = QOS_FLT_SET_TBD;
                if (ether_type == QOS_FLT_NSET)
                    ether_type = QOS_FLT_SET_TBD;
                if (l4_type == QOS_FLT_NSET)
                    l4_type = QOS_FLT_SET_TBD;
                break;

            default:
                break;
        }
    }

    snprintf(pf->ifStr, sizeof(pf->ifStr), "%s", EponGetUniRealIfName(uni_port));
    pf->ruleIdx = prty;
    qIdMark = 0;
    qIdMark = SKBMARK_SET_Q(qIdMark, pRule->queueMapped);
    snprintf(pf->qidStr, sizeof(pf->qidStr), "skbedit mark 0x%x/0x%x", qIdMark, SKBMARK_Q_M);

    if (pRule->pri <= 7)
    {
        flowIdMark = 0;
        flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, (FLOW_ID_BASE + pRule->pri));
#if defined(SKB_BCMMARK_SUPPORT)
        snprintf(pf->flowidStr, sizeof(pf->flowidStr), "skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64,
                 flowIdMark, SKBMARK_FLOW_ID_M);
#else
        snprintf(pf->flowidStr, sizeof(pf->flowidStr), "skbedit mark 0x%x/0x%x", flowIdMark,
                 SKBMARK_FLOW_ID_M);
#endif
    }

    update_filter_tc_rule(tag_type, ether_type, l4_type, 0, 
                      protoStr, etypeStr, ipProtoStr, pf, add);
}

void delete_class_rule(int uni_port, U8 index, U16 prty)
{
    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return;
    }

    update_filter_rule(uni_port, index, prty, 0);
}

void update_class_rules(int uni_port, U16 *newClassRulesIndex)
{
    int index;

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return;
    }

    for (index = 0; index < class_cfg[uni_port].numRules; index++)
    {
        if (!is_new_class_entry(newClassRulesIndex[index]))
            continue;

        update_filter_rule(uni_port, index, index, 1);
    }
}

void flush_flows(int uni_port)
{
#ifndef SUPPORT_FCCTL
    (void)uni_port;
#else
    char cmd[BUFLEN_64];
    snprintf(cmd, sizeof(cmd), "fcctl flush --if %s --silent", EponGetUniRealIfName(uni_port));
    EponRunSystemCommand(cmd);
#endif
}

/* check TC supported filters */
CtcRuleRetCode classClauseValidate(CtcRuleClause *pClause, int *etype)
{
    U16 type;
    U16 port;

    switch (pClause->field)
    {
        case OamCtcFieldVlanId:
            break;

        case OamCtcFieldEthertype:
            type = (pClause->clause6.value[4] << 8) | pClause->clause6.value[5];
            CHECK_ETHTYPE(etype, type);
            break;

        case OamCtcFieldIpType:
            CHECK_ETHTYPE(etype, EthertypeIp);
            break;

        case OamCtcFieldIPv6NextHeader:
            CHECK_ETHTYPE(etype, EthertypeIpv6);
            break;

        case OamCtcFieldIpTos:
            CHECK_ETHTYPE(etype, EthertypeIp);
            break;

        case OamCtcFieldIPv4v6Version:
            type = (pClause->clause16.value[15] == CtcIpV4Version) ? EthertypeIp : EthertypeIpv6;
            CHECK_ETHTYPE(etype, type);
            break;

        case OamCtcFieldDestIp:
        case OamCtcFieldSrcIp:
            CHECK_ETHTYPE(etype, EthertypeIp);
            break;

        case OamCtcFieldIPv6DestAddr:
        case OamCtcFieldIPv6SrcAddr:
        case OamCtcFieldIpPrec:
            CHECK_ETHTYPE(etype, EthertypeIpv6);
            break;

        case OamCtcFieldIPv6DestPrefix:
        case OamCtcFieldIPv6SrcPrefix:
            CHECK_ETHTYPE(etype, EthertypeIpv6);
            if (pClause->clause16.value[15] >= 128)
            {
                EponSdkError("The ipv6 prefix length (%d) is out of range\n",
                             pClause->clause16.value[15]);
                return CtcRuleRetCodeBadParameters;
            }
            break;

        case OamCtcFieldL4DestPort:
        case OamCtcFieldL4SrcPort:
            port = (pClause->clause6.value[4] << 8) | pClause->clause6.value[5];
            if (port == 0)
            {
                EponSdkError("UDP/TCP port (%d) is illegal\n", port);
                return CtcRuleRetCodeBadParameters;
            }
            break;

        case OamCtcFieldVlanPri:
            if (pClause->clause6.value[0] != 0 || pClause->clause6.value[1] != 0 ||
                pClause->clause6.value[2] != 0 || pClause->clause6.value[3] != 0 ||
                pClause->clause6.value[4] != 0 || pClause->clause6.value[5] > 7)
            {
                EponSdkError("The given cos (%d) is not  supported\n", pClause->clause6.value[5]);
                return CtcRuleRetCodeBadParameters;
            }
            break;

        case OamCtcFieldDaMac:
        case OamCtcFieldSaMac:
            break;

        case OamCtcFieldIPv6FlowLable:
        default:
            EponSdkError("The given field (%d) is not yet supported\n", pClause->field);
            return CtcRuleRetCodeBadParameters;
            break;
    }
    return CtcRuleRetCodeOk;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcQosPriMapInit - Initialize CTC QoS priority Map
///
/// This function adds ebtables rules to filter flowId marked by QoS TC
/// rules and set SKB priority, tag packet pbit will be updated on upsteam egress
/// vlan device.
///
/// \param:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
void CtcQosPriMapInit(void)
{
    char cmdStr[BUFLEN_256];
    int prty;
#if defined(SKB_BCMMARK_SUPPORT)
    UINT64 flowIdMark = 0;
#else
    UINT32 flowIdMark = 0;
#endif
    int index = 1;

    for (prty = 0; prty < 8; prty++)
    {
        flowIdMark = 0;
        flowIdMark = SKBMARK_SET_FLOW_ID(flowIdMark, (FLOW_ID_BASE + prty));

#if defined(SKB_BCMMARK_SUPPORT)
        snprintf(cmdStr, sizeof(cmdStr), "ebtables --concurrent -t nat -I POSTROUTING %d -o %s.+ --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " "
                               "-j skbpriority --set-class 0:%d --skbpriority-target CONTINUE",
                               index++, EponGetEponRealIfName(), flowIdMark, SKBMARK_FLOW_ID_M, prty);
#else
        snprintf(cmdStr, sizeof(cmdStr), "ebtables --concurrent -t nat -I POSTROUTING %d -o %s.+ --mark 0x%x/0x%x "
                                       "-j skbpriority --set-class 0:%d --skbpriority-target CONTINUE",
                                       index++, EponGetEponRealIfName(), flowIdMark, SKBMARK_FLOW_ID_M, prty);
#endif
        EponRunSystemCommand(cmdStr);

        /* the 8021p priority value in vtag should be incremented by 1 */
#if defined(SKB_BCMMARK_SUPPORT)
        snprintf(cmdStr, sizeof(cmdStr), "ebtables --concurrent -t nat -I POSTROUTING %d -p 802_1Q -o %s --bcmmark 0x%" PRIx64 "/0x%" PRIx64 " "
                               "-j vtag --vtag-set %d --vtag-target CONTINUE",
                               index++, EponGetEponRealIfName(), flowIdMark, SKBMARK_FLOW_ID_M, prty + 1);
#else
        snprintf(cmdStr, sizeof(cmdStr), "ebtables --concurrent -t nat -I POSTROUTING %d -p 802_1Q -o %s --mark 0x%x/0x%x "
                                       "-j vtag --vtag-set %d --vtag-target CONTINUE",
                                       index++, EponGetEponRealIfName(), flowIdMark, SKBMARK_FLOW_ID_M, prty + 1);
#endif
        EponRunSystemCommand(cmdStr);
    }
}
