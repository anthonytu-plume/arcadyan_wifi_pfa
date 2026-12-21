/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

/**
 * @file qos_netfilter.c
 * @brief Netfilter backend for QoS classification rules.
 *
 * Installs classification rules using nftables (preferred) or
 * ebtables/iptables. Supports all 6 classification sub-functions:
 *   - brLocalClass  (bridge OUTPUT / nft bridge br_filter Output)
 *   - roLocalClass  (iptables OUTPUT / nft ip/ip6 mangle Output)
 *   - brIngressClass (ebtables BROUTING / nft bridge br_nat Prerouting)
 *   - roIngressClass (iptables PREROUTING / nft ip/ip6 mangle Prerouting)
 *   - brEgressMark   (ebtables nat POSTROUTING / nft bridge Postrouting)
 *   - roEgressMark   (iptables mangle POSTROUTING / nft ip/ip6 Postrouting)
 *
 * The main dispatch function qos_nf_class_config() selects which
 * sub-functions to call based on the ingress interface type, mirroring
 * rutQos_qMgmtClassConfig().
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>   /* IPPROTO_* */
#include <linux/if_ether.h> /* ETH_P_* */

#include "qos_utils.h"
#include "qos_netfilter.h"

#define ME "qos-nf"

#define QOS_CMD_BUF     2048
#define QOS_MATCH_BUF   768
#define QOS_FIELD_BUF   64

/**
 * @brief Helper to check if a string is empty or NULL.
 *
 * @param s String to check.
 *
 * @return int 1 if empty, 0 otherwise.
 */
static int is_empty(const char *s)
{
    return (s == NULL || s[0] == '\0');
}

/* ============================================================
 * Common: nftables match string builder (mirrors rutQos_prepareClassStr)
 * ============================================================ */

#ifdef SUPPORT_NF_TABLES

/**
 * @brief Helper to convert an IPv4/IPv6 netmask string to CIDR notation.
 *
 * @param mask Netmask string.
 *
 * @return int CIDR value (number of bits).
 */
static int netmask_to_cidr(const char *mask)
{
    unsigned int a, b, c, d;
    if (sscanf(mask, "%u.%u.%u.%u", &a, &b, &c, &d) == 4) {
        unsigned int val = (a << 24) | (b << 16) | (c << 8) | d;
        int cidr = 0;
        while (val) {
            if (val & 0x80000000) {
                cidr++;
                val <<= 1;
            } else {
                break;
            }
        }
        return cidr;
    }
    int cidr = atoi(mask);
    if (cidr > 0 && cidr <= 128) {
        return cidr;
    }
    return 32;
}

/**
 * @brief Helper to check if a MAC mask is a full wildcard (ff:ff:ff:ff:ff:ff).
 *
 * @param mask MAC address mask string.
 *
 * @return int 1 if full mask or empty, 0 otherwise.
 */
static int is_full_mac_mask(const char *mask)
{
    return mask == NULL || mask[0] == '\0' || strcasecmp(mask, "ff:ff:ff:ff:ff:ff") == 0;
}

/**
 * @brief Builds the nftables match criteria string from the Classification parameters.
 *
 * Maps MACs, EtherType, protocols, ports, DSCP, and VLAN flags into a formatted nft match statement.
 *
 * @param buf Buffer to store the resulting match string.
 * @param len Size of the buffer.
 * @param c   Pointer to the classification parameters.
 *
 * @return int 0 on success.
 */
static int nft_build_match(char *buf, size_t len,
                           const qos_class_info_t *c)
{
    char smac[QOS_FIELD_BUF], dmac[QOS_FIELD_BUF];
    char ethertype[32], vlan_prio[32];
    char proto[32], ipver[8];
    char src[160], dst[160];
    char sport[32], dport[32];
    char dscp_chk[32];
    char icmp6[QOS_FIELD_BUF];
    const char *exc;
    unsigned int flow_id;
    int off;

    smac[0] = '\0'; dmac[0] = '\0';
    ethertype[0] = '\0'; vlan_prio[0] = '\0';
    proto[0] = '\0'; ipver[0] = '\0';
    src[0] = '\0'; dst[0] = '\0';
    sport[0] = '\0'; dport[0] = '\0';
    dscp_chk[0] = '\0'; icmp6[0] = '\0';

    /* Source MAC */
    if (!is_empty(c->source_mac)) {
        exc = c->source_mac_exclude ? "!= " : "";
        if (!is_full_mac_mask(c->source_mac_mask)) {
            snprintf(smac, sizeof(smac), "ether saddr & %s %s %s ",
                     c->source_mac_mask, c->source_mac_exclude ? "!=" : "==", c->source_mac);
        } else {
            snprintf(smac, sizeof(smac), "ether saddr %s%s ",
                     exc, c->source_mac);
        }
    }

    /* Dest MAC */
    if (!is_empty(c->dest_mac)) {
        exc = c->dest_mac_exclude ? "!= " : "";
        if (!is_full_mac_mask(c->dest_mac_mask)) {
            snprintf(dmac, sizeof(dmac), "ether daddr & %s %s %s ",
                     c->dest_mac_mask, c->dest_mac_exclude ? "!=" : "==", c->dest_mac);
        } else {
            snprintf(dmac, sizeof(dmac), "ether daddr %s%s ",
                     exc, c->dest_mac);
        }
    }

    /* EtherType (only when explicitly configured by the Classification) */
    exc = c->ether_type_exclude ? "!= " : "";
    switch (c->ether_type) {
    case ETH_P_IP:
        snprintf(ipver, sizeof(ipver), "ip");
        snprintf(ethertype, sizeof(ethertype), "meta protocol %s0x%x ",
                 exc, ETH_P_IP);
        break;

    case ETH_P_IPV6:
        snprintf(ipver, sizeof(ipver), "ip6");
        snprintf(ethertype, sizeof(ethertype), "meta protocol %s0x%x ",
                 exc, ETH_P_IPV6);
        break;

    case ETH_P_8021Q:
        if (c->eth_priority_check != QOS_CRITERION_UNUSED) {
            exc = c->eth_priority_check_exclude ? "!= " : "";
            snprintf(vlan_prio, sizeof(vlan_prio), "vlan pcp %s%d ",
                     exc, c->eth_priority_check);
        }
        break;

    case ETH_P_ARP:
    case ETH_P_PPP_DISC:
    case ETH_P_PPP_SES:
    case 0x8865:
    case 0x8866:
        snprintf(ethertype, sizeof(ethertype), "meta protocol %s0x%x ",
                 exc, c->ether_type);
        break;
    }

    /*
     * EtherType is commonly left unconfigured (QOS_CRITERION_UNUSED) when a
     * Classification only targets IP-layer criteria (Protocol, SourceIP,
     * DestIP, DSCPCheck, ICMPv6 Type/Code) -- e.g. an ICMP-only rule with no
     * port field, such as QoS.Classification.ICMP-DSCP-Mark (Protocol=1,
     * no DestPort/SourcePort). Previously the "ip protocol"/"ip6 nexthdr"
     * match (and the Source/Dest IP and DSCPCheck matches below, which also
     * require ipver[]) were only generated inside the ETH_P_IP/ETH_P_IPV6
     * cases above, so such rules ended up with no protocol condition at
     * all and matched ALL egress/ingress traffic on the interface. Infer
     * the IP version here instead. Default to IPv4 unless an IPv6-only
     * hint (ICMPv6 protocol/Type/Code, or a ':' in the configured address)
     * is present. No explicit ethertype match is emitted in this inferred
     * path since the user did not configure EtherType.
     */
    if (ipver[0] == '\0' && c->ether_type == QOS_CRITERION_UNUSED &&
        (c->protocol != QOS_CRITERION_UNUSED || !is_empty(c->source_ip) ||
         !is_empty(c->dest_ip) || c->dscp_check != QOS_CRITERION_UNUSED ||
         c->icmpv6_type != QOS_CRITERION_UNUSED ||
         c->icmpv6_code != QOS_CRITERION_UNUSED)) {
        int is_ipv6 = (c->protocol == IPPROTO_ICMPV6) ||
                      (c->icmpv6_type != QOS_CRITERION_UNUSED) ||
                      (c->icmpv6_code != QOS_CRITERION_UNUSED) ||
                      (strchr(c->source_ip, ':') != NULL) ||
                      (strchr(c->dest_ip, ':') != NULL);

        snprintf(ipver, sizeof(ipver), is_ipv6 ? "ip6" : "ip");
    }

    /* Protocol / ICMPv6 match, keyed off the resolved IP version */
    if (strcmp(ipver, "ip") == 0) {
        exc = c->protocol_exclude ? "!= " : "";
        switch (c->protocol) {
        case IPPROTO_TCP:
        case IPPROTO_UDP:
        case IPPROTO_ICMP:
        case IPPROTO_IGMP:
            snprintf(proto, sizeof(proto), "ip protocol %s%d ",
                     exc, c->protocol);
            break;
        }
    } else if (strcmp(ipver, "ip6") == 0) {
        exc = c->protocol_exclude ? "!= " : "";
        switch (c->protocol) {
        case IPPROTO_TCP:
        case IPPROTO_UDP:
        case IPPROTO_ICMPV6:
            snprintf(proto, sizeof(proto), "ip6 nexthdr %s%d ",
                     exc, c->protocol);
            break;
        }

        if (c->protocol == IPPROTO_ICMPV6 && !c->protocol_exclude) {
            if (c->icmpv6_type != QOS_CRITERION_UNUSED) {
                exc = c->icmpv6_type_code_exclude ? "!= " : "";
                if (c->icmpv6_code != QOS_CRITERION_UNUSED) {
                    snprintf(icmp6, sizeof(icmp6),
                             "icmpv6 type %s%d icmpv6 code %s%d ",
                             exc, c->icmpv6_type, exc, c->icmpv6_code);
                } else {
                    snprintf(icmp6, sizeof(icmp6),
                             "icmpv6 type %s%d ", exc, c->icmpv6_type);
                }
            }
        }
    }

    /* Source IP */
    if (!is_empty(c->source_ip) && ipver[0] != '\0') {
        exc = c->source_ip_exclude ? "!= " : "";
        if (!is_empty(c->source_mask)) {
            snprintf(src, sizeof(src), "%s saddr %s%s/%d ",
                     ipver, exc, c->source_ip, netmask_to_cidr(c->source_mask));
        } else {
            snprintf(src, sizeof(src), "%s saddr %s%s ",
                     ipver, exc, c->source_ip);
        }
    }

    /* Dest IP */
    if (!is_empty(c->dest_ip) && ipver[0] != '\0') {
        exc = c->dest_ip_exclude ? "!= " : "";
        if (!is_empty(c->dest_mask)) {
            snprintf(dst, sizeof(dst), "%s daddr %s%s/%d ",
                     ipver, exc, c->dest_ip, netmask_to_cidr(c->dest_mask));
        } else {
            snprintf(dst, sizeof(dst), "%s daddr %s%s ",
                     ipver, exc, c->dest_ip);
        }
    }

    /* Source port */
    if (c->source_port != QOS_CRITERION_UNUSED) {
        exc = c->source_port_exclude ? "!= " : "";
        if (c->source_port_end != QOS_CRITERION_UNUSED) {
            snprintf(sport, sizeof(sport), "th sport %s%d-%d ",
                     exc, c->source_port, c->source_port_end);
        } else {
            snprintf(sport, sizeof(sport), "th sport %s%d ",
                     exc, c->source_port);
        }
    }

    /* Dest port */
    if (c->dest_port != QOS_CRITERION_UNUSED) {
        exc = c->dest_port_exclude ? "!= " : "";
        if (c->dest_port_end != QOS_CRITERION_UNUSED) {
            snprintf(dport, sizeof(dport), "th dport %s%d-%d ",
                     exc, c->dest_port, c->dest_port_end);
        } else {
            snprintf(dport, sizeof(dport), "th dport %s%d ",
                     exc, c->dest_port);
        }
    }

    /* DSCP check */
    if (c->dscp_check != QOS_CRITERION_UNUSED && ipver[0] != '\0') {
        exc = c->dscp_check_exclude ? "!= " : "";
        snprintf(dscp_chk, sizeof(dscp_chk), "%s dscp %s0x%x ",
                 ipver, exc, c->dscp_check);
    }

    /* flowId mark */
    flow_id = MAKE_FLOW_ID(c->key);

    off = snprintf(buf, len,
                   "%s%s%s%s%s%s%s%s%s%s%s"
                   "mark set mark or 0x%x",
                   smac, dmac, ethertype, vlan_prio,
                   proto, icmp6, src, dst, sport, dport,
                   dscp_chk, flow_id);

    return off;
}

/**
 * @brief Deletes nftables rules by their comment name.
 *
 * @param table   The nftables table name (e.g., "filter", "mangle").
 * @param chain   The nftables chain name (e.g., "PREROUTING", "POSTROUTING").
 * @param comment The comment associated with the rules to be deleted.
 */
static void nft_remove_by_comment(const char *table, const char *chain,
                                  const char *comment)
{
    char cmd[QOS_CMD_BUF];

    snprintf(cmd, sizeof(cmd),
             "nft -a list chain %s %s 2>/dev/null | "
             "grep '%s' | awk '{print \"nft delete rule %s %s handle \" $NF}' | sh",
             table, chain, comment, table, chain);
    qos_util_run_cmd(cmd);
}

/* ============================================================
 * nftables: brLocalClass
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge local classification rules using nftables.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_br_local_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char egr[48], cls[QOS_MATCH_BUF], comment[QOS_FIELD_BUF];
    char nft[QOS_CMD_BUF];

    egr[0] = '\0';
    if (!is_empty(c->egress_intf)) {
        snprintf(egr, sizeof(egr), "oifname %s* ", c->egress_intf);
    }

    nft_build_match(cls, sizeof(cls), c);
    snprintf(comment, sizeof(comment), "QosBrLocalClass%u", c->key);

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nft, sizeof(nft),
                 "nft add rule bridge br_filter Output %s%s counter accept "
                 "comment %s",
                 egr, cls, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment("bridge br_filter", "Output", comment);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: roLocalClass
 * ============================================================ */
/**
 * @brief Configures/unconfigures router local classification rules using nftables.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_ro_local_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char egr[48], cls[QOS_MATCH_BUF], comment[QOS_FIELD_BUF];
    char nft[QOS_CMD_BUF];
    const char *tbl;

    egr[0] = '\0';
    if (!is_empty(c->egress_intf)) {
        snprintf(egr, sizeof(egr), "oifname %s* ", c->egress_intf);
    }

    nft_build_match(cls, sizeof(cls), c);
    snprintf(comment, sizeof(comment), "QosRoLocalClass%u", c->key);

    tbl = (c->ether_type == ETH_P_IPV6) ? "ip6 ip6_mangle" : "ip ip_mangle";

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nft, sizeof(nft),
                 "nft add rule %s Output %s%s counter accept comment %s",
                 tbl, egr, cls, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment(tbl, "Output", comment);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: roIngressClass
 * ============================================================ */
/**
 * @brief Configures/unconfigures router ingress classification rules using nftables.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_ro_ingress_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ingr[280], cls[QOS_MATCH_BUF], comment[QOS_FIELD_BUF];
    char nft[QOS_CMD_BUF];
    const char *tbl;

    ingr[0] = '\0';
    if (strcmp(c->ingress_intf, QOS_INTF_WAN) == 0) {
        snprintf(ingr, sizeof(ingr), "mark and 0x%x == 0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (!is_empty(c->ingress_intf)) {
        snprintf(ingr, sizeof(ingr), "iifname %s ", c->ingress_intf);
    }

    nft_build_match(cls, sizeof(cls), c);
    snprintf(comment, sizeof(comment), "QosRoIngressClass%u", c->key);

    tbl = (c->ether_type == ETH_P_IPV6) ? "ip6 ip6_mangle" : "ip ip_mangle";

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nft, sizeof(nft),
                 "nft add rule %s Prerouting %s%s counter accept comment %s",
                 tbl, ingr, cls, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment(tbl, "Prerouting", comment);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: brIngressClass
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge ingress classification rules using nftables.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_br_ingress_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ingr[280], cls[QOS_MATCH_BUF], comment[QOS_FIELD_BUF];
    char nft[QOS_CMD_BUF];

    ingr[0] = '\0';
    if (strcmp(c->ingress_intf, QOS_INTF_LAN) == 0) {
        snprintf(ingr, sizeof(ingr), "mark and 0x%x != 0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (strcmp(c->ingress_intf, QOS_INTF_WAN) == 0) {
        snprintf(ingr, sizeof(ingr), "mark and 0x%x == 0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (!is_empty(c->ingress_intf)) {
        snprintf(ingr, sizeof(ingr), "iifname %s ", c->ingress_intf);
    }

    nft_build_match(cls, sizeof(cls), c);
    snprintf(comment, sizeof(comment), "QosBrIngressClass%u", c->key);

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nft, sizeof(nft),
                 "nft add rule bridge br_nat Prerouting %s%s counter accept "
                 "comment %s",
                 ingr, cls, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment("bridge br_nat", "Prerouting", comment);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: brEgressMark
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge egress marking rules using nftables.
 *
 * Sets skb mark/priority, DSCP and VLAN tag markings on matched egress packets.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_br_egress_mark(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char nft[QOS_CMD_BUF], set_dscp[QOS_FIELD_BUF], set_dscp6[QOS_FIELD_BUF];
    char comment[QOS_FIELD_BUF];
    unsigned int flow_id, queue_mark;
    unsigned int inv_mask;

    set_dscp[0] = '\0'; set_dscp6[0] = '\0';
    flow_id = MAKE_FLOW_ID(c->key);
    queue_mark = MAKE_QUEUE_MARK(c->queue_priority, c->key);
    inv_mask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);

    if (c->dscp_mark != QOS_RESULT_NO_CHANGE) {
        if (c->dscp_mark == QOS_RESULT_AUTO_MARK) {
            snprintf(set_dscp, sizeof(set_dscp), "jump vtag-ftos");
        } else {
            snprintf(set_dscp, sizeof(set_dscp),
                     "ip dscp set 0x%x counter continue", c->dscp_mark);
            snprintf(set_dscp6, sizeof(set_dscp6),
                     "ip6 dscp set 0x%x counter continue", c->dscp_mark);
        }
    }

    snprintf(comment, sizeof(comment), "QosBrEgressMark%u", c->key);

    if (cmd == QOS_CMD_CONFIG) {
        /* Create per-rule chain */
        snprintf(nft, sizeof(nft),
                 "nft add chain bridge br_filter QosBrEgressMark%u",
                 c->key);
        qos_util_run_cmd(nft);

        /* Queue mark: clear flowId+Q bits, then set */
        snprintf(nft, sizeof(nft),
                 "nft add rule bridge br_filter QosBrEgressMark%u "
                 "mark set mark and 0x%x mark set mark or 0x%x "
                 "counter continue",
                 c->key, inv_mask, queue_mark);
        qos_util_run_cmd(nft);

        /* DSCP mark */
        if (set_dscp[0] != '\0') {
            snprintf(nft, sizeof(nft),
                     "nft add rule bridge br_filter QosBrEgressMark%u %s",
                     c->key, set_dscp);
            qos_util_run_cmd(nft);
        }
        if (set_dscp6[0] != '\0') {
            snprintf(nft, sizeof(nft),
                     "nft add rule bridge br_filter QosBrEgressMark%u %s",
                     c->key, set_dscp6);
            qos_util_run_cmd(nft);
        }

        /* 802.1p priority mark */
        if (c->eth_priority_mark != QOS_RESULT_NO_CHANGE) {
            snprintf(nft, sizeof(nft),
                     "nft add rule bridge br_filter QosBrEgressMark%u "
                     "meta priority set 0x%x counter continue",
                     c->key,
                     (unsigned int)(c->eth_priority_mark + SKB_PRIO_OFFSET));
            qos_util_run_cmd(nft);
        }

        /* Terminal accept */
        snprintf(nft, sizeof(nft),
                 "nft add rule bridge br_filter QosBrEgressMark%u "
                 "counter accept",
                 c->key);
        qos_util_run_cmd(nft);

        /* Jump from Postrouting on flowId match */
        snprintf(nft, sizeof(nft),
                 "nft add rule bridge br_filter Postrouting "
                 "meta mark and 0x%x == 0x%x "
                 "counter jump QosBrEgressMark%u comment %s",
                 SKBMARK_FLOW_ID_M, flow_id, c->key, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment("bridge br_filter", "Postrouting", comment);
        /* Flush chain before deleting to avoid "chain still has rules" error */
        snprintf(nft, sizeof(nft),
                 "nft flush chain bridge br_filter QosBrEgressMark%u "
                 "2>/dev/null",
                 c->key);
        qos_util_run_cmd(nft);
        snprintf(nft, sizeof(nft),
                 "nft delete chain bridge br_filter QosBrEgressMark%u "
                 "2>/dev/null",
                 c->key);
        qos_util_run_cmd(nft);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: roEgressMarkCfg (per-table helper)
 * ============================================================ */
/**
 * @brief Internal helper to configure router egress marking for a specific IP family table.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 * @param tbl Name of the target nftables table.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_ro_egress_mark_cfg(qos_cmd_t cmd, const qos_class_info_t *c,
                                  const char *tbl)
{
    char nft[QOS_CMD_BUF], set_dscp[QOS_FIELD_BUF], comment[QOS_FIELD_BUF];
    unsigned int flow_id, queue_mark, inv_mask;
    const char *ipfam;

    set_dscp[0] = '\0';
    flow_id = MAKE_FLOW_ID(c->key);
    queue_mark = MAKE_QUEUE_MARK(c->queue_priority, c->key);
    inv_mask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);

    ipfam = strstr(tbl, "ip6") ? "ip6" : "ip";

    if (c->dscp_mark != QOS_RESULT_NO_CHANGE &&
        c->dscp_mark != QOS_RESULT_AUTO_MARK) {
        snprintf(set_dscp, sizeof(set_dscp), "%s dscp set 0x%x",
                 ipfam, c->dscp_mark);
    }

    snprintf(comment, sizeof(comment), "QosRoEgressMark%u", c->key);

    if (cmd == QOS_CMD_CONFIG) {
        /* Create per-rule chain */
        snprintf(nft, sizeof(nft), "nft add chain %s QosRoEgressMark%u",
                 tbl, c->key);
        qos_util_run_cmd(nft);

        /* Queue mark */
        snprintf(nft, sizeof(nft),
                 "nft add rule %s QosRoEgressMark%u "
                 "mark set mark and 0x%x mark set mark or 0x%x "
                 "counter continue",
                 tbl, c->key, inv_mask, queue_mark);
        qos_util_run_cmd(nft);

        /* DSCP mark */
        if (set_dscp[0] != '\0') {
            snprintf(nft, sizeof(nft),
                     "nft add rule %s QosRoEgressMark%u %s counter continue",
                     tbl, c->key, set_dscp);
            qos_util_run_cmd(nft);
        }

        /* 802.1p / priority mark */
        if (c->eth_priority_mark != QOS_RESULT_NO_CHANGE) {
            snprintf(nft, sizeof(nft),
                     "nft add rule %s QosRoEgressMark%u "
                     "meta priority set 0x%x counter continue",
                     tbl, c->key,
                     (unsigned int)(c->eth_priority_mark + SKB_PRIO_OFFSET));
            qos_util_run_cmd(nft);
        }

        /* Terminal accept */
        snprintf(nft, sizeof(nft),
                 "nft add rule %s QosRoEgressMark%u counter accept",
                 tbl, c->key);
        qos_util_run_cmd(nft);

        /* Jump from Postrouting on flowId match */
        snprintf(nft, sizeof(nft),
                 "nft add rule %s Postrouting meta mark and 0x%x == 0x%x "
                 "counter jump QosRoEgressMark%u comment %s",
                 tbl, SKBMARK_FLOW_ID_M, flow_id, c->key, comment);
        qos_util_run_cmd(nft);
    } else {
        nft_remove_by_comment(tbl, "Postrouting", comment);
        /* Flush chain before deleting to avoid "chain still has rules" error */
        snprintf(nft, sizeof(nft),
                 "nft flush chain %s QosRoEgressMark%u 2>/dev/null",
                 tbl, c->key);
        qos_util_run_cmd(nft);
        snprintf(nft, sizeof(nft),
                 "nft delete chain %s QosRoEgressMark%u 2>/dev/null",
                 tbl, c->key);
        qos_util_run_cmd(nft);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * nftables: roEgressMark (dispatch to ip/ip6)
 * ============================================================ */
/**
 * @brief Configures/unconfigures router egress marking rules using nftables (dispatched to ip/ip6).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int nft_ro_egress_mark(qos_cmd_t cmd, const qos_class_info_t *c)
{
    int ret = QOS_SUCCESS;

    if (c->ether_type == ETH_P_IP || c->ether_type == (int32_t)ETH_P_ARP) {
        ret = nft_ro_egress_mark_cfg(cmd, c, "ip ip_mangle");
    } else if (c->ether_type == ETH_P_IPV6) {
        ret = nft_ro_egress_mark_cfg(cmd, c, "ip6 ip6_mangle");
    } else {
        ret = nft_ro_egress_mark_cfg(cmd, c, "ip ip_mangle");
        if (ret == QOS_SUCCESS) {
            ret = nft_ro_egress_mark_cfg(cmd, c, "ip6 ip6_mangle");
        }
    }
    return ret;
}

#endif /* SUPPORT_NF_TABLES */


/* ============================================================
 * Legacy ebtables/iptables backends
 * ============================================================ */

#ifndef SUPPORT_NF_TABLES

/* ============================================================
 * ebtables: brLocalClass (OUTPUT chain)
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge local classification rules using ebtables (OUTPUT chain).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ebt_br_local_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ebt[QOS_CMD_BUF];
    char ethertype[16], proto[24], icmp6[QOS_FIELD_BUF];
    char sport[24], dport[24], dscp_chk[24], egr[40];
    const char *exc;
    unsigned int flow_id;
    const char *act;

    ethertype[0] = '\0'; proto[0] = '\0'; icmp6[0] = '\0';
    sport[0] = '\0'; dport[0] = '\0'; dscp_chk[0] = '\0'; egr[0] = '\0';

    if (!is_empty(c->egress_intf)) {
        snprintf(egr, sizeof(egr), "-o %s+ ", c->egress_intf);
    }

    exc = c->ether_type_exclude ? "! " : "";
    switch (c->ether_type) {
    case ETH_P_IP:
        snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ",
                 exc, ETH_P_IP);
        if (c->dscp_check != QOS_CRITERION_UNUSED) {
            exc = c->dscp_check_exclude ? "! " : "";
            snprintf(dscp_chk, sizeof(dscp_chk),
                     "--ip-dscp-extend %s0x%x ", exc, c->dscp_check << 2);
        }
        exc = c->protocol_exclude ? "! " : "";
        switch (c->protocol) {
        case IPPROTO_TCP: case IPPROTO_UDP:
        case IPPROTO_ICMP: case IPPROTO_IGMP:
            snprintf(proto, sizeof(proto), "--ip-proto %s%d ",
                     exc, c->protocol);
            break;
        }
        if (c->source_port != QOS_CRITERION_UNUSED) {
            exc = c->source_port_exclude ? "! " : "";
            if (c->source_port_end != QOS_CRITERION_UNUSED) {
                snprintf(sport, sizeof(sport), "--ip-sport %s%d:%d ",
                         exc, c->source_port, c->source_port_end);
            } else {
                snprintf(sport, sizeof(sport), "--ip-sport %s%d ",
                         exc, c->source_port);
            }
        }
        if (c->dest_port != QOS_CRITERION_UNUSED) {
            exc = c->dest_port_exclude ? "! " : "";
            if (c->dest_port_end != QOS_CRITERION_UNUSED) {
                snprintf(dport, sizeof(dport), "--ip-dport %s%d:%d ",
                         exc, c->dest_port, c->dest_port_end);
            } else {
                snprintf(dport, sizeof(dport), "--ip-dport %s%d ",
                         exc, c->dest_port);
            }
        }
        break;

    case ETH_P_IPV6:
        snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ",
                 exc, ETH_P_IPV6);
        if (c->dscp_check != QOS_CRITERION_UNUSED) {
            exc = c->dscp_check_exclude ? "! " : "";
            snprintf(dscp_chk, sizeof(dscp_chk),
                     "--ip6-tclass %s0x%x ", exc, c->dscp_check << 2);
        }
        exc = c->protocol_exclude ? "! " : "";
        switch (c->protocol) {
        case IPPROTO_TCP: case IPPROTO_UDP: case IPPROTO_ICMPV6:
            snprintf(proto, sizeof(proto), "--ip6-proto %s%d ",
                     exc, c->protocol);
            break;
        }
        if (c->protocol == IPPROTO_ICMPV6 && !c->protocol_exclude &&
            c->icmpv6_type != QOS_CRITERION_UNUSED) {
            exc = c->icmpv6_type_code_exclude ? "! " : "";
            if (c->icmpv6_code != QOS_CRITERION_UNUSED) {
                snprintf(icmp6, sizeof(icmp6),
                         "--ip6-icmp-type %s%d/%d ",
                         exc, c->icmpv6_type, c->icmpv6_code);
            } else {
                snprintf(icmp6, sizeof(icmp6),
                         "--ip6-icmp-type %s%d ",
                         exc, c->icmpv6_type);
            }
        }
        if (c->source_port != QOS_CRITERION_UNUSED) {
            exc = c->source_port_exclude ? "! " : "";
            if (c->source_port_end != QOS_CRITERION_UNUSED) {
                snprintf(sport, sizeof(sport), "--ip6-sport %s%d:%d ",
                         exc, c->source_port, c->source_port_end);
            } else {
                snprintf(sport, sizeof(sport), "--ip6-sport %s%d ",
                         exc, c->source_port);
            }
        }
        if (c->dest_port != QOS_CRITERION_UNUSED) {
            exc = c->dest_port_exclude ? "! " : "";
            if (c->dest_port_end != QOS_CRITERION_UNUSED) {
                snprintf(dport, sizeof(dport), "--ip6-dport %s%d:%d ",
                         exc, c->dest_port, c->dest_port_end);
            } else {
                snprintf(dport, sizeof(dport), "--ip6-dport %s%d ",
                         exc, c->dest_port);
            }
        }
        break;
    }

    flow_id = MAKE_FLOW_ID(c->key);
    act = (cmd == QOS_CMD_CONFIG) ? "-A" : "-D";

    snprintf(ebt, sizeof(ebt),
             "ebtables --concurrent -t nat %s OUTPUT "
             "%s%s%s%s%s%s%s"
             "-j mark --mark-or 0x%x",
             act, egr, ethertype, proto, icmp6, sport, dport, dscp_chk,
             flow_id);

    if (cmd == QOS_CMD_UNCONFIG) {
        strncat(ebt, " 2>/dev/null", sizeof(ebt) - strlen(ebt) - 1);
    }
    qos_util_run_cmd(ebt);
    return QOS_SUCCESS;
}

/* ============================================================
 * iptables: roLocalClass (OUTPUT chain)
 * ============================================================ */
/**
 * @brief Configures/unconfigures router local classification rules using iptables (OUTPUT chain).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ipt_ro_local_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ipt[QOS_CMD_BUF];
    char proto[24], icmp6[QOS_FIELD_BUF];
    char sport[24], dport[24], dscp_chk[24], egr[40];
    const char *exc;
    unsigned int flow_id;
    const char *tbl_str;
    const char *act;

    proto[0] = '\0'; icmp6[0] = '\0';
    sport[0] = '\0'; dport[0] = '\0'; dscp_chk[0] = '\0'; egr[0] = '\0';

    tbl_str = (c->ether_type == ETH_P_IPV6) ? "ip6tables" : "iptables";

    if (!is_empty(c->egress_intf)) {
        snprintf(egr, sizeof(egr), "-o %s+ ", c->egress_intf);
    }

    if (c->dscp_check != QOS_CRITERION_UNUSED) {
        exc = c->dscp_check_exclude ? "! " : "";
        snprintf(dscp_chk, sizeof(dscp_chk), "-m dscp --dscp %s0x%x ",
                 exc, c->dscp_check);
    }

    exc = c->protocol_exclude ? "! " : "";
    switch (c->protocol) {
    case IPPROTO_TCP: case IPPROTO_UDP:
    case IPPROTO_ICMP: case IPPROTO_ICMPV6: case IPPROTO_IGMP:
        snprintf(proto, sizeof(proto), "-p %s%d ", exc, c->protocol);
        break;
    }

    if (c->protocol == IPPROTO_ICMPV6 && !c->protocol_exclude &&
        c->icmpv6_type != QOS_CRITERION_UNUSED) {
        exc = c->icmpv6_type_code_exclude ? "! " : "";
        if (c->icmpv6_code != QOS_CRITERION_UNUSED) {
            snprintf(icmp6, sizeof(icmp6), "%s--icmpv6-type %d/%d ",
                     exc, c->icmpv6_type, c->icmpv6_code);
        } else {
            snprintf(icmp6, sizeof(icmp6), "%s--icmpv6-type %d ",
                     exc, c->icmpv6_type);
        }
    }

    if (c->source_port != QOS_CRITERION_UNUSED) {
        exc = c->source_port_exclude ? "! " : "";
        if (c->source_port_end != QOS_CRITERION_UNUSED) {
            snprintf(sport, sizeof(sport), "--sport %s%d:%d ",
                     exc, c->source_port, c->source_port_end);
        } else {
            snprintf(sport, sizeof(sport), "--sport %s%d ",
                     exc, c->source_port);
        }
    }

    if (c->dest_port != QOS_CRITERION_UNUSED) {
        exc = c->dest_port_exclude ? "! " : "";
        if (c->dest_port_end != QOS_CRITERION_UNUSED) {
            snprintf(dport, sizeof(dport), "--dport %s%d:%d ",
                     exc, c->dest_port, c->dest_port_end);
        } else {
            snprintf(dport, sizeof(dport), "--dport %s%d ",
                     exc, c->dest_port);
        }
    }

    flow_id = MAKE_FLOW_ID(c->key);
    act = (cmd == QOS_CMD_CONFIG) ? "-A" : "-D";

    snprintf(ipt, sizeof(ipt),
             "%s -w -t mangle %s OUTPUT %s%s%s%s%s%s"
             "-j MARK --or-mark 0x%x",
             tbl_str, act, egr, proto, icmp6, sport, dport, dscp_chk,
             flow_id);

    if (cmd == QOS_CMD_UNCONFIG) {
        strncat(ipt, " 2>/dev/null", sizeof(ipt) - strlen(ipt) - 1);
    }
    qos_util_run_cmd(ipt);
    return QOS_SUCCESS;
}

/* ============================================================
 * iptables: roIngressClass (PREROUTING chain)
 * ============================================================ */
/**
 * @brief Configures/unconfigures router ingress classification rules using iptables (PREROUTING chain).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ipt_ro_ingress_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ipt[QOS_CMD_BUF];
    char ifcstr[280], smac[48], src[160], dst[160];
    char proto[24], icmp6[QOS_FIELD_BUF];
    char sport[24], dport[24], dscp_chk[24];
    const char *exc;
    unsigned int flow_id;
    const char *tbl_str;
    const char *act;

    ifcstr[0] = '\0'; smac[0] = '\0';
    src[0] = '\0'; dst[0] = '\0';
    proto[0] = '\0'; icmp6[0] = '\0';
    sport[0] = '\0'; dport[0] = '\0'; dscp_chk[0] = '\0';

    tbl_str = (c->ether_type == ETH_P_IPV6) ? "ip6tables" : "iptables";

    if (strcmp(c->ingress_intf, QOS_INTF_WAN) == 0) {
        snprintf(ifcstr, sizeof(ifcstr),
                 "-m mark --mark 0x%x/0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (!is_empty(c->ingress_intf) &&
               strcmp(c->ingress_intf, QOS_INTF_LAN) != 0 &&
               strcmp(c->ingress_intf, QOS_INTF_LOCAL) != 0) {
        snprintf(ifcstr, sizeof(ifcstr), "-i %s ", c->ingress_intf);
    }

    /* Source MAC (iptables uses -m mac --mac-source) */
    if (!is_empty(c->source_mac)) {
        exc = c->source_mac_exclude ? "! " : "";
        snprintf(smac, sizeof(smac), "-m mac --mac-source %s%s ",
                 exc, c->source_mac);
    }

    /* Source IP */
    if (!is_empty(c->source_ip)) {
        exc = c->source_ip_exclude ? "! " : "";
        if (!is_empty(c->source_mask)) {
            snprintf(src, sizeof(src), "-s %s%s/%s ",
                     exc, c->source_ip, c->source_mask);
        } else {
            snprintf(src, sizeof(src), "-s %s%s ", exc, c->source_ip);
        }
    }

    /* Dest IP */
    if (!is_empty(c->dest_ip)) {
        exc = c->dest_ip_exclude ? "! " : "";
        if (!is_empty(c->dest_mask)) {
            snprintf(dst, sizeof(dst), "-d %s%s/%s ",
                     exc, c->dest_ip, c->dest_mask);
        } else {
            snprintf(dst, sizeof(dst), "-d %s%s ", exc, c->dest_ip);
        }
    }

    /* DSCP */
    if (c->dscp_check != QOS_CRITERION_UNUSED) {
        exc = c->dscp_check_exclude ? "! " : "";
        snprintf(dscp_chk, sizeof(dscp_chk), "-m dscp --dscp %s0x%x ",
                 exc, c->dscp_check);
    }

    /* Protocol */
    exc = c->protocol_exclude ? "! " : "";
    switch (c->protocol) {
    case IPPROTO_TCP: case IPPROTO_UDP:
    case IPPROTO_ICMP: case IPPROTO_ICMPV6: case IPPROTO_IGMP:
        snprintf(proto, sizeof(proto), "-p %s%d ", exc, c->protocol);
        break;
    }

    /* ICMPv6 */
    if (c->protocol == IPPROTO_ICMPV6 && !c->protocol_exclude &&
        c->icmpv6_type != QOS_CRITERION_UNUSED) {
        exc = c->icmpv6_type_code_exclude ? "! " : "";
        if (c->icmpv6_code != QOS_CRITERION_UNUSED) {
            snprintf(icmp6, sizeof(icmp6), "%s--icmpv6-type %d/%d ",
                     exc, c->icmpv6_type, c->icmpv6_code);
        } else {
            snprintf(icmp6, sizeof(icmp6), "%s--icmpv6-type %d ",
                     exc, c->icmpv6_type);
        }
    }

    /* Ports */
    if (c->source_port != QOS_CRITERION_UNUSED) {
        exc = c->source_port_exclude ? "! " : "";
        if (c->source_port_end != QOS_CRITERION_UNUSED) {
            snprintf(sport, sizeof(sport), "--sport %s%d:%d ",
                     exc, c->source_port, c->source_port_end);
        } else {
            snprintf(sport, sizeof(sport), "--sport %s%d ",
                     exc, c->source_port);
        }
    }
    if (c->dest_port != QOS_CRITERION_UNUSED) {
        exc = c->dest_port_exclude ? "! " : "";
        if (c->dest_port_end != QOS_CRITERION_UNUSED) {
            snprintf(dport, sizeof(dport), "--dport %s%d:%d ",
                     exc, c->dest_port, c->dest_port_end);
        } else {
            snprintf(dport, sizeof(dport), "--dport %s%d ",
                     exc, c->dest_port);
        }
    }

    flow_id = MAKE_FLOW_ID(c->key);
    act = (cmd == QOS_CMD_CONFIG) ? "-A" : "-D";

    snprintf(ipt, sizeof(ipt),
             "%s -w -t mangle %s PREROUTING "
             "%s%s%s%s%s%s%s%s%s"
             "-j MARK --or-mark 0x%x",
             tbl_str, act,
             proto, icmp6, ifcstr, smac, src, dst, sport, dport, dscp_chk,
             flow_id);

    if (cmd == QOS_CMD_UNCONFIG) {
        strncat(ipt, " 2>/dev/null", sizeof(ipt) - strlen(ipt) - 1);
    }
    qos_util_run_cmd(ipt);
    return QOS_SUCCESS;
}

/* ============================================================
 * ebtables: brIngressClass (BROUTING chain)
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge ingress classification rules using ebtables (PREROUTING chain).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ebt_br_ingress_class(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ebt[QOS_CMD_BUF];
    char ethertype[16], proto[24], icmp6[QOS_FIELD_BUF];
    char src[160], dst[160], smac[96], dmac[96];
    char sport[24], dport[24], ifcstr[280], vlan_prio[40];
    char dscp_chk[24];
    const char *exc;
    unsigned int flow_id;
    const char *act;

    ethertype[0] = '\0'; proto[0] = '\0'; icmp6[0] = '\0';
    src[0] = '\0'; dst[0] = '\0'; smac[0] = '\0'; dmac[0] = '\0';
    sport[0] = '\0'; dport[0] = '\0'; ifcstr[0] = '\0';
    vlan_prio[0] = '\0'; dscp_chk[0] = '\0';

    /* Ingress interface criteria */
    if (strcmp(c->ingress_intf, QOS_INTF_LAN) == 0) {
        snprintf(ifcstr, sizeof(ifcstr), "--mark ! 0x%x/0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (strcmp(c->ingress_intf, QOS_INTF_WAN) == 0) {
        snprintf(ifcstr, sizeof(ifcstr), "--mark 0x%x/0x%x ",
                 SKBMARK_IFFWAN_MARK_M, SKBMARK_IFFWAN_MARK_M);
    } else if (!is_empty(c->ingress_intf)) {
        snprintf(ifcstr, sizeof(ifcstr), "-i %s ", c->ingress_intf);
    }

    /* Source MAC */
    if (!is_empty(c->source_mac)) {
        exc = c->source_mac_exclude ? "! " : "";
        if (!is_empty(c->source_mac_mask)) {
            snprintf(smac, sizeof(smac), "--src %s%s/%s ",
                     exc, c->source_mac, c->source_mac_mask);
        } else {
            snprintf(smac, sizeof(smac), "--src %s%s ",
                     exc, c->source_mac);
        }
    }

    /* Dest MAC */
    if (!is_empty(c->dest_mac)) {
        exc = c->dest_mac_exclude ? "! " : "";
        if (!is_empty(c->dest_mac_mask)) {
            snprintf(dmac, sizeof(dmac), "--dst %s%s/%s ",
                     exc, c->dest_mac, c->dest_mac_mask);
        } else {
            snprintf(dmac, sizeof(dmac), "--dst %s%s ",
                     exc, c->dest_mac);
        }
    }

    /* EtherType and protocol-specific fields */
    exc = c->ether_type_exclude ? "! " : "";
    switch (c->ether_type) {
    case ETH_P_IP:
        snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ", exc, ETH_P_IP);
        if (!is_empty(c->source_ip)) {
            exc = c->source_ip_exclude ? "! " : "";
            if (!is_empty(c->source_mask)) {
                snprintf(src, sizeof(src), "--ip-src %s%s/%s ",
                         exc, c->source_ip, c->source_mask);
            } else {
                snprintf(src, sizeof(src), "--ip-src %s%s ",
                         exc, c->source_ip);
            }
        }
        if (!is_empty(c->dest_ip)) {
            exc = c->dest_ip_exclude ? "! " : "";
            if (!is_empty(c->dest_mask)) {
                snprintf(dst, sizeof(dst), "--ip-dst %s%s/%s ",
                         exc, c->dest_ip, c->dest_mask);
            } else {
                snprintf(dst, sizeof(dst), "--ip-dst %s%s ",
                         exc, c->dest_ip);
            }
        }
        if (c->dscp_check != QOS_CRITERION_UNUSED) {
            exc = c->dscp_check_exclude ? "! " : "";
            snprintf(dscp_chk, sizeof(dscp_chk),
                     "--ip-dscp-extend %s0x%x ", exc, c->dscp_check << 2);
        }
        exc = c->protocol_exclude ? "! " : "";
        switch (c->protocol) {
        case IPPROTO_TCP: case IPPROTO_UDP:
        case IPPROTO_ICMP: case IPPROTO_IGMP:
            snprintf(proto, sizeof(proto), "--ip-proto %s%d ",
                     exc, c->protocol);
            break;
        }
        if (c->source_port != QOS_CRITERION_UNUSED) {
            exc = c->source_port_exclude ? "! " : "";
            if (c->source_port_end != QOS_CRITERION_UNUSED) {
                snprintf(sport, sizeof(sport), "--ip-sport %s%d:%d ",
                         exc, c->source_port, c->source_port_end);
            } else {
                snprintf(sport, sizeof(sport), "--ip-sport %s%d ",
                         exc, c->source_port);
            }
        }
        if (c->dest_port != QOS_CRITERION_UNUSED) {
            exc = c->dest_port_exclude ? "! " : "";
            if (c->dest_port_end != QOS_CRITERION_UNUSED) {
                snprintf(dport, sizeof(dport), "--ip-dport %s%d:%d ",
                         exc, c->dest_port, c->dest_port_end);
            } else {
                snprintf(dport, sizeof(dport), "--ip-dport %s%d ",
                         exc, c->dest_port);
            }
        }
        break;

    case ETH_P_IPV6:
        snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ", exc, ETH_P_IPV6);
        if (!is_empty(c->source_ip)) {
            exc = c->source_ip_exclude ? "! " : "";
            if (!is_empty(c->source_mask)) {
                snprintf(src, sizeof(src), "--ip6-src %s%s/%s ",
                         exc, c->source_ip, c->source_mask);
            } else {
                snprintf(src, sizeof(src), "--ip6-src %s%s ",
                         exc, c->source_ip);
            }
        }
        if (!is_empty(c->dest_ip)) {
            exc = c->dest_ip_exclude ? "! " : "";
            if (!is_empty(c->dest_mask)) {
                snprintf(dst, sizeof(dst), "--ip6-dst %s%s/%s ",
                         exc, c->dest_ip, c->dest_mask);
            } else {
                snprintf(dst, sizeof(dst), "--ip6-dst %s%s ",
                         exc, c->dest_ip);
            }
        }
        if (c->dscp_check != QOS_CRITERION_UNUSED) {
            exc = c->dscp_check_exclude ? "! " : "";
            snprintf(dscp_chk, sizeof(dscp_chk),
                     "--ip6-tclass %s0x%x ", exc, c->dscp_check << 2);
        }
        exc = c->protocol_exclude ? "! " : "";
        switch (c->protocol) {
        case IPPROTO_TCP: case IPPROTO_UDP: case IPPROTO_ICMPV6:
            snprintf(proto, sizeof(proto), "--ip6-proto %s%d ",
                     exc, c->protocol);
            break;
        }
        if (c->protocol == IPPROTO_ICMPV6 && !c->protocol_exclude &&
            c->icmpv6_type != QOS_CRITERION_UNUSED) {
            exc = c->icmpv6_type_code_exclude ? "! " : "";
            if (c->icmpv6_code != QOS_CRITERION_UNUSED) {
                snprintf(icmp6, sizeof(icmp6),
                         "--ip6-icmp-type %s%d/%d ",
                         exc, c->icmpv6_type, c->icmpv6_code);
            } else {
                snprintf(icmp6, sizeof(icmp6),
                         "--ip6-icmp-type %s%d ",
                         exc, c->icmpv6_type);
            }
        }
        if (c->source_port != QOS_CRITERION_UNUSED) {
            exc = c->source_port_exclude ? "! " : "";
            if (c->source_port_end != QOS_CRITERION_UNUSED) {
                snprintf(sport, sizeof(sport), "--ip6-sport %s%d:%d ",
                         exc, c->source_port, c->source_port_end);
            } else {
                snprintf(sport, sizeof(sport), "--ip6-sport %s%d ",
                         exc, c->source_port);
            }
        }
        if (c->dest_port != QOS_CRITERION_UNUSED) {
            exc = c->dest_port_exclude ? "! " : "";
            if (c->dest_port_end != QOS_CRITERION_UNUSED) {
                snprintf(dport, sizeof(dport), "--ip6-dport %s%d:%d ",
                         exc, c->dest_port, c->dest_port_end);
            } else {
                snprintf(dport, sizeof(dport), "--ip6-dport %s%d ",
                         exc, c->dest_port);
            }
        }
        break;

    case ETH_P_8021Q:
        if (c->eth_priority_check != QOS_CRITERION_UNUSED) {
            exc = c->eth_priority_check_exclude ? "! " : "";
            snprintf(vlan_prio, sizeof(vlan_prio), "--vlan-prio %s%d ",
                     exc, c->eth_priority_check);
            snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ",
                     c->ether_type_exclude ? "! " : "", ETH_P_8021Q);
        }
        break;

    case ETH_P_ARP:
    case ETH_P_PPP_DISC:
    case ETH_P_PPP_SES:
    case 0x8865:
    case 0x8866:
        snprintf(ethertype, sizeof(ethertype), "-p %s0x%x ",
                 exc, c->ether_type);
        break;
    }

    flow_id = MAKE_FLOW_ID(c->key);
    act = (cmd == QOS_CMD_CONFIG) ? "-A" : "-D";

    snprintf(ebt, sizeof(ebt),
             "ebtables --concurrent -t broute %s BROUTING "
             "%s%s%s%s%s%s%s%s%s%s%s"
             "-j mark --mark-or 0x%x",
             act,
             ethertype, proto, icmp6, src, sport, dst, dport,
             smac, dmac, vlan_prio, ifcstr,
             flow_id);

    if (cmd == QOS_CMD_UNCONFIG) {
        strncat(ebt, " 2>/dev/null", sizeof(ebt) - strlen(ebt) - 1);
    }
    qos_util_run_cmd(ebt);
    return QOS_SUCCESS;
}

/* ============================================================
 * ebtables: brEgressMark (nat POSTROUTING chain)
 * ============================================================ */
/**
 * @brief Configures/unconfigures bridge egress marking rules using ebtables (POSTROUTING chain).
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ebt_br_egress_mark(qos_cmd_t cmd, const qos_class_info_t *c)
{
    char ebt[QOS_CMD_BUF], set_dscp[QOS_FIELD_BUF], set_vtag[QOS_FIELD_BUF];
    unsigned int flow_id, queue_mark;
    unsigned int fq_inv_mask;
    int vlan_id_mark = 0, vlan_8021p_mark = 0;

    set_dscp[0] = '\0'; set_vtag[0] = '\0';
    flow_id = MAKE_FLOW_ID(c->key);
    queue_mark = MAKE_QUEUE_MARK(c->queue_priority, c->key);
    fq_inv_mask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);

    /* DSCP mark */
    if (c->dscp_mark != QOS_RESULT_NO_CHANGE) {
        if (c->dscp_mark == QOS_RESULT_AUTO_MARK) {
            snprintf(set_dscp, sizeof(set_dscp), "-j ftos --8021q-ftos");
        } else {
            snprintf(set_dscp, sizeof(set_dscp),
                     "-j dscp --set-dscp 0x%x --dscp-target CONTINUE",
                     c->dscp_mark);
        }
    }

    /* VLAN tag marking for non-vlanmux LAN/WLAN egress */
    if (!is_empty(c->egress_intf) && strchr(c->egress_intf, '.') == NULL) {
        if (c->vlan_id_tag != QOS_RESULT_NO_CHANGE ||
            c->eth_priority_mark != QOS_RESULT_NO_CHANGE) {
            vlan_id_mark = (c->vlan_id_tag != QOS_RESULT_NO_CHANGE)
                           ? (c->vlan_id_tag & 0xfff) + 1 : 0;
            vlan_8021p_mark = (c->eth_priority_mark != QOS_RESULT_NO_CHANGE)
                              ? (c->eth_priority_mark & 0x7) + 1 : 0;
            snprintf(set_vtag, sizeof(set_vtag),
                     "-j vtag --vtag-set 0x%x%x --vtag-target CONTINUE",
                     vlan_id_mark, vlan_8021p_mark);
        }
    }

    if (cmd == QOS_CMD_CONFIG) {
        /* Create per-rule chain */
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -N rule%u", c->key);
        qos_util_run_cmd(ebt);

        /* Clear and set flowId + queue bits */
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -A rule%u "
                 "-j mark --mark-and 0x%x --mark-target CONTINUE",
                 c->key, fq_inv_mask);
        qos_util_run_cmd(ebt);
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -A rule%u "
                 "-j mark --mark-or 0x%x --mark-target CONTINUE",
                 c->key, queue_mark);
        qos_util_run_cmd(ebt);

        /* DSCP mark */
        if (set_dscp[0] != '\0') {
            snprintf(ebt, sizeof(ebt),
                     "ebtables --concurrent -t nat -A rule%u %s",
                     c->key, set_dscp);
            qos_util_run_cmd(ebt);
        }

        /* VLAN tag mark */
        if (set_vtag[0] != '\0') {
            snprintf(ebt, sizeof(ebt),
                     "ebtables --concurrent -t nat -A rule%u %s",
                     c->key, set_vtag);
            qos_util_run_cmd(ebt);
        } else if (c->eth_priority_mark != QOS_RESULT_NO_CHANGE) {
            snprintf(ebt, sizeof(ebt),
                     "ebtables --concurrent -t nat -A rule%u "
                     "-j skbpriority --set-class 0:0x%x "
                     "--skbpriority-target CONTINUE",
                     c->key,
                     (unsigned int)((c->eth_priority_mark & 0x7)
                                    + SKB_PRIO_OFFSET));
            qos_util_run_cmd(ebt);
        }

        /* Jump from POSTROUTING on flowId match */
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -A POSTROUTING "
                 "--mark 0x%x/0x%x -j rule%u",
                 flow_id, SKBMARK_FLOW_ID_M, c->key);
        qos_util_run_cmd(ebt);
    } else {
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -D POSTROUTING "
                 "--mark 0x%x/0x%x -j rule%u 2>/dev/null",
                 flow_id, SKBMARK_FLOW_ID_M, c->key);
        qos_util_run_cmd(ebt);
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -F rule%u 2>/dev/null",
                 c->key);
        qos_util_run_cmd(ebt);
        snprintf(ebt, sizeof(ebt),
                 "ebtables --concurrent -t nat -X rule%u 2>/dev/null",
                 c->key);
        qos_util_run_cmd(ebt);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * iptables: roEgressMarkCfg (per-table helper)
 * ============================================================ */
/**
 * @brief Legacy helper to configure router egress marking for a specific IP family table using iptables.
 *
 * @param cmd     Command type (CONFIG or UNCONFIG).
 * @param c       Pointer to classification parameters.
 * @param tbl_str Target iptables command (e.g. "iptables" or "ip6tables").
 *
 * @return int QOS_SUCCESS on success.
 */
static int ipt_ro_egress_mark_cfg(qos_cmd_t cmd, const qos_class_info_t *c,
                                  const char *tbl_str)
{
    char ipt[QOS_CMD_BUF], set_dscp[32];
    unsigned int flow_id, queue_mark, fq_inv_mask;

    set_dscp[0] = '\0';
    flow_id = MAKE_FLOW_ID(c->key);
    queue_mark = MAKE_QUEUE_MARK(c->queue_priority, c->key);
    fq_inv_mask = ~(SKBMARK_FLOW_ID_M | SKBMARK_Q_M);

    if (c->dscp_mark != QOS_RESULT_NO_CHANGE &&
        c->dscp_mark != QOS_RESULT_AUTO_MARK) {
        snprintf(set_dscp, sizeof(set_dscp), "-j DSCP --set-dscp 0x%x",
                 c->dscp_mark);
    }

    if (cmd == QOS_CMD_CONFIG) {
        /* Create per-rule chain */
        snprintf(ipt, sizeof(ipt), "%s -w -t mangle -N rule%u",
                 tbl_str, c->key);
        qos_util_run_cmd(ipt);

        /* Clear and set queue+flowId bits */
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -A rule%u -j MARK --and-mark 0x%x",
                 tbl_str, c->key, fq_inv_mask);
        qos_util_run_cmd(ipt);
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -A rule%u -j MARK --or-mark 0x%x",
                 tbl_str, c->key, queue_mark);
        qos_util_run_cmd(ipt);

        /* DSCP mark */
        if (set_dscp[0] != '\0') {
            snprintf(ipt, sizeof(ipt),
                     "%s -w -t mangle -A rule%u %s",
                     tbl_str, c->key, set_dscp);
            qos_util_run_cmd(ipt);
        }

        /* 802.1p priority mark via CLASSIFY */
        if (c->eth_priority_mark != QOS_RESULT_NO_CHANGE) {
            snprintf(ipt, sizeof(ipt),
                     "%s -w -t mangle -A rule%u "
                     "-j CLASSIFY --set-class 0:0x%x",
                     tbl_str, c->key,
                     (unsigned int)(c->eth_priority_mark + SKB_PRIO_OFFSET));
            qos_util_run_cmd(ipt);
        }

        /* Terminal accept */
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -A rule%u -j ACCEPT",
                 tbl_str, c->key);
        qos_util_run_cmd(ipt);

        /* Jump from POSTROUTING on flowId match */
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -A POSTROUTING "
                 "-m mark --mark 0x%x/0x%x -j rule%u",
                 tbl_str, flow_id, SKBMARK_FLOW_ID_M, c->key);
        qos_util_run_cmd(ipt);
    } else {
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -D POSTROUTING "
                 "-m mark --mark 0x%x/0x%x -j rule%u 2>/dev/null",
                 tbl_str, flow_id, SKBMARK_FLOW_ID_M, c->key);
        qos_util_run_cmd(ipt);
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -F rule%u 2>/dev/null",
                 tbl_str, c->key);
        qos_util_run_cmd(ipt);
        snprintf(ipt, sizeof(ipt),
                 "%s -w -t mangle -X rule%u 2>/dev/null",
                 tbl_str, c->key);
        qos_util_run_cmd(ipt);
    }
    return QOS_SUCCESS;
}

/* ============================================================
 * iptables: roEgressMark (dispatch to iptables/ip6tables)
 * ============================================================ */
/**
 * @brief Configures/unconfigures router egress marking rules using iptables/ip6tables.
 *
 * @param cmd Command type (CONFIG or UNCONFIG).
 * @param c   Pointer to classification parameters.
 *
 * @return int QOS_SUCCESS on success.
 */
static int ipt_ro_egress_mark(qos_cmd_t cmd, const qos_class_info_t *c)
{
    int ret = QOS_SUCCESS;

    if (c->ether_type == ETH_P_IP || c->ether_type == (int32_t)ETH_P_ARP) {
        ret = ipt_ro_egress_mark_cfg(cmd, c, "iptables");
    } else if (c->ether_type == ETH_P_IPV6) {
        ret = ipt_ro_egress_mark_cfg(cmd, c, "ip6tables");
    } else {
        ret = ipt_ro_egress_mark_cfg(cmd, c, "iptables");
        if (ret == QOS_SUCCESS) {
            ret = ipt_ro_egress_mark_cfg(cmd, c, "ip6tables");
        }
    }
    return ret;
}

#endif /* !SUPPORT_NF_TABLES */


/* ============================================================
 * Main dispatch: qos_nf_class_config
 *
 * Dispatch by ingress interface:
 * - ingress=Local:  brLocal + roLocal + roEgressMark + brEgressMark
 * - ingress=LAN:    brIngress + brEgressMark + roEgressMark
 * - ingress=WAN:    brIngress + roIngress + brEgressMark
 * - ingress=specific: roIngress or brIngress + brEgressMark
 * ============================================================ */

/**
 * @brief Main API to configure/unconfigure a Classification rule in netfilter.
 *
 * Dispatches to the corresponding bridge/router local or ingress/egress functions
 * depending on the classification parameters and selected netfilter backend (nftables/ebtables/iptables).
 *
 * @param cmd  Command type (CONFIG or UNCONFIG).
 * @param info Pointer to the classification parameters structure.
 *
 * @return int QOS_SUCCESS on success, or negative error code on failure.
 */
int qos_nf_class_config(qos_cmd_t cmd, const qos_class_info_t *info)
{
    int ret = QOS_SUCCESS;

    if (info == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    SAH_TRACEZ_INFO(ME, "%s: name=%s key=%u intf=%s ether=0x%x",
                    cmd == QOS_CMD_CONFIG ? "CONFIG" : "UNCONFIG",
                    info->name, info->key, info->ingress_intf,
                    info->ether_type);

    if (strcmp(info->ingress_intf, QOS_INTF_LOCAL) == 0) {
        /*
         * Local traffic: both L2 (bridge) and L3 (routed) classification
         * on OUTPUT, plus egress marking on both paths.
         */
        if (cmd == QOS_CMD_CONFIG) {
#ifdef SUPPORT_NF_TABLES
            ret = nft_ro_local_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_br_local_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_ro_egress_mark(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_br_egress_mark(cmd, info);
#else
            ret = ipt_ro_local_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ebt_br_local_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ipt_ro_egress_mark(cmd, info);
            if (ret == QOS_SUCCESS) ret = ebt_br_egress_mark(cmd, info);
#endif
        } else {
            /* Unconfig in reverse order */
#ifdef SUPPORT_NF_TABLES
            nft_br_egress_mark(cmd, info);
            nft_ro_egress_mark(cmd, info);
            nft_br_local_class(cmd, info);
            nft_ro_local_class(cmd, info);
#else
            ebt_br_egress_mark(cmd, info);
            ipt_ro_egress_mark(cmd, info);
            ebt_br_local_class(cmd, info);
            ipt_ro_local_class(cmd, info);
#endif
        }
    } else if (strcmp(info->ingress_intf, QOS_INTF_LAN) == 0 ||
               info->ingress_is_specific_lan) {
        /*
         * Upstream (LAN -> WAN): L2 ingress classification on
         * bridge + egress marking on both L2 and L3 paths.
         */
        if (cmd == QOS_CMD_CONFIG) {
#ifdef SUPPORT_NF_TABLES
            ret = nft_br_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_br_egress_mark(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_ro_egress_mark(cmd, info);
#else
            ret = ebt_br_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ebt_br_egress_mark(cmd, info);
            if (ret == QOS_SUCCESS) ret = ipt_ro_egress_mark(cmd, info);
#endif
        } else {
#ifdef SUPPORT_NF_TABLES
            nft_ro_egress_mark(cmd, info);
            nft_br_egress_mark(cmd, info);
            nft_br_ingress_class(cmd, info);
#else
            ipt_ro_egress_mark(cmd, info);
            ebt_br_egress_mark(cmd, info);
            ebt_br_ingress_class(cmd, info);
#endif
        }
    } else if (strcmp(info->ingress_intf, QOS_INTF_WAN) == 0) {
        /*
         * Downstream (WAN -> LAN): L2 + L3 ingress classification
         * plus L2 egress marking.
         */
        if (cmd == QOS_CMD_CONFIG) {
#ifdef SUPPORT_NF_TABLES
            ret = nft_br_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_ro_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_br_egress_mark(cmd, info);
#else
            ret = ebt_br_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ipt_ro_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ebt_br_egress_mark(cmd, info);
#endif
        } else {
#ifdef SUPPORT_NF_TABLES
            nft_br_egress_mark(cmd, info);
            nft_ro_ingress_class(cmd, info);
            nft_br_ingress_class(cmd, info);
#else
            ebt_br_egress_mark(cmd, info);
            ipt_ro_ingress_class(cmd, info);
            ebt_br_ingress_class(cmd, info);
#endif
        }
    } else {
        /*
         * Specific WAN interface: downstream with either L3 (routed)
         * or L2 (bridged) ingress classification + L2 egress marking.
         * There is no bridged/routed WAN query available here, so this
         * defaults to routed ingress.
         */
        if (cmd == QOS_CMD_CONFIG) {
#ifdef SUPPORT_NF_TABLES
            ret = nft_ro_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = nft_br_egress_mark(cmd, info);
#else
            ret = ipt_ro_ingress_class(cmd, info);
            if (ret == QOS_SUCCESS) ret = ebt_br_egress_mark(cmd, info);
#endif
        } else {
#ifdef SUPPORT_NF_TABLES
            nft_br_egress_mark(cmd, info);
            nft_ro_ingress_class(cmd, info);
#else
            ebt_br_egress_mark(cmd, info);
            ipt_ro_ingress_class(cmd, info);
#endif
        }
    }

    /* Flush flow cache after rule changes */
#ifdef SUPPORT_FCCTL
    qos_util_run_cmd("fcctl flush --silent");
#endif

    return ret;
}



/* ============================================================
 * Default QoS policies.
 * Marks control-plane packets (DNS, DHCP relay, SNMP, RIP, TR69,
 * IGMP, MLD, ARP) to the highest priority queue so they survive
 * upstream saturation.
 * ============================================================ */

#define DEFAULT_QUEUE_MARK  ((unsigned int)(XTM_QOS_LEVELS - 1) << SKBMARK_Q_POS)

/**
 * @brief Installs default netfilter policies and classifications on WAN/LAN interfaces.
 *
 * Marks locally-originated control-plane traffic to the highest priority queue
 * on both the routed (ip/ip6 mangle Output) and bridged (br_filter Postrouting)
 * paths.
 */
void qos_nf_default_policies(void)
{
    char cmd[QOS_CMD_BUF];

    SAH_TRACEZ_INFO(ME, "Applying default netfilter policies (mark=0x%x)",
                    DEFAULT_QUEUE_MARK);

#ifdef SUPPORT_NF_TABLES
    /* Remove existing QosDefault rules first */
    nft_remove_by_comment("ip ip_mangle", "Output", "QosDefault");
#ifdef SUPPORT_IPV6
    nft_remove_by_comment("ip6 ip6_mangle", "Output", "QosDefault");
#endif

    /* IPv4: DNS(53) DHCP-relay(67,68) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip ip_mangle Output udp dport {53, 67, 68}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv4: SNMP(161) RIP(520) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip ip_mangle Output udp sport {161, 520}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv4: TR69(30005) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip ip_mangle Output tcp sport {30005}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv4: IGMP */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip ip_mangle Output ip protocol igmp"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

#ifdef SUPPORT_IPV6
    /* IPv6: DNS(53) DHCP-relay(67,68) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip6 ip6_mangle Output udp dport {53, 67, 68}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv6: SNMP(161) RIP(520) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip6 ip6_mangle Output udp sport {161, 520}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv6: TR69(30005) */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip6 ip6_mangle Output tcp sport {30005}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

    /* IPv6: MLD */
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule ip6 ip6_mangle Output icmpv6 type"
             " {mld-listener-query, mld-listener-report,"
             " mld-listener-reduction, mld2-listener-report}"
             " counter meta mark set mark or 0x%x comment QosDefault'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);
#endif /* SUPPORT_IPV6 */

    /* Bridge: ARP high priority */
    snprintf(cmd, sizeof(cmd),
             "nft 'delete rule bridge br_filter Postrouting"
             " ether type arp counter meta mark set mark or 0x%x' 2>/dev/null",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);
    snprintf(cmd, sizeof(cmd),
             "nft 'add rule bridge br_filter Postrouting"
             " ether type arp counter meta mark set mark or 0x%x'",
             DEFAULT_QUEUE_MARK);
    qos_util_run_cmd(cmd);

#else /* Legacy ebtables/iptables */

    {
        /* Default classification table for locally-generated packets */
        static const char *default_cls[] = {
            "-p udp --dport 53",    /* DNS */
            "-p 2",                 /* IGMP */
            "-p udp --sport 161",   /* SNMP */
            "-p udp --sport 520",   /* RIP */
            "-p tcp --sport 30005", /* TR69 */
            NULL
        };
        int i;

        /* ARP */
        snprintf(cmd, sizeof(cmd),
                 "ebtables --concurrent -t nat -D POSTROUTING"
                 " -j mark --mark-or 0x%x -p ARP 2>/dev/null",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);

        /* Remove old rules */
        for (i = 0; default_cls[i] != NULL; i++) {
            snprintf(cmd, sizeof(cmd),
                     "iptables -w -t mangle -D OUTPUT"
                     " -j MARK --or-mark 0x%x %s 2>/dev/null",
                     DEFAULT_QUEUE_MARK, default_cls[i]);
            qos_util_run_cmd(cmd);
#ifdef SUPPORT_IPV6
            snprintf(cmd, sizeof(cmd),
                     "ip6tables -w -t mangle -D OUTPUT"
                     " -j MARK --or-mark 0x%x %s 2>/dev/null",
                     DEFAULT_QUEUE_MARK, default_cls[i]);
            qos_util_run_cmd(cmd);
#endif
        }
        snprintf(cmd, sizeof(cmd),
                 "iptables -w -t mangle -D OUTPUT"
                 " -j MARK --or-mark 0x%x -p udp --dport 67:68 2>/dev/null",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);
#ifdef SUPPORT_IPV6
        snprintf(cmd, sizeof(cmd),
                 "ip6tables -w -t mangle -D OUTPUT"
                 " -j MARK --or-mark 0x%x -p udp --dport 546:547 2>/dev/null",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);
#endif

        /* Re-add ARP priority */
        snprintf(cmd, sizeof(cmd),
                 "ebtables --concurrent -t nat -A POSTROUTING"
                 " -j mark --mark-or 0x%x -p ARP",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);

        /* Re-add all default classifications */
        for (i = 0; default_cls[i] != NULL; i++) {
            snprintf(cmd, sizeof(cmd),
                     "iptables -w -t mangle -A OUTPUT"
                     " -j MARK --or-mark 0x%x %s",
                     DEFAULT_QUEUE_MARK, default_cls[i]);
            qos_util_run_cmd(cmd);
#ifdef SUPPORT_IPV6
            snprintf(cmd, sizeof(cmd),
                     "ip6tables -w -t mangle -A OUTPUT"
                     " -j MARK --or-mark 0x%x %s",
                     DEFAULT_QUEUE_MARK, default_cls[i]);
            qos_util_run_cmd(cmd);
#endif
        }

        /* DHCPv4 */
        snprintf(cmd, sizeof(cmd),
                 "iptables -w -t mangle -A OUTPUT"
                 " -j MARK --or-mark 0x%x -p udp --dport 67:68",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);

#ifdef SUPPORT_IPV6
        /* DHCPv6 */
        snprintf(cmd, sizeof(cmd),
                 "ip6tables -w -t mangle -A OUTPUT"
                 " -j MARK --or-mark 0x%x -p udp --dport 546:547",
                 DEFAULT_QUEUE_MARK);
        qos_util_run_cmd(cmd);
#endif
    }

#endif /* SUPPORT_NF_TABLES */
}

/* ============================================================
 * Default DSCP Mark Policy.
 * ============================================================ */

/**
 * @brief Configures/unconfigures global DefaultDSCPMark rules in netfilter.
 *
 * @param cmd       Command type (CONFIG or UNCONFIG).
 * @param dscp_mark DSCP mark value (0-63).
 */
void qos_nf_default_dscp_mark(qos_cmd_t cmd, int32_t dscp_mark)
{
    char nf_cmd[QOS_CMD_BUF];
    unsigned char dscp;

    SAH_TRACEZ_INFO(ME, "DefaultDSCPMark %s mark=%d",
                    cmd == QOS_CMD_CONFIG ? "CONFIG" : "UNCONFIG",
                    dscp_mark);

    if (dscp_mark == QOS_RESULT_AUTO_MARK) {
#ifdef SUPPORT_NF_TABLES
        if (cmd == QOS_CMD_CONFIG) {
            qos_util_run_cmd(
                "nft add rule bridge br_filter Postrouting"
                " jump vtag-ftos comment QosDefaultAutoDscp");
        } else {
            nft_remove_by_comment("bridge br_filter", "Postrouting",
                                  "QosDefaultAutoDscp");
        }
#else
        if (cmd == QOS_CMD_CONFIG) {
            qos_util_run_cmd(
                "ebtables --concurrent -t nat -A POSTROUTING"
                " -j ftos --8021q-ftos");
        } else {
            qos_util_run_cmd(
                "ebtables --concurrent -t nat -D POSTROUTING"
                " -j ftos --8021q-ftos 2>/dev/null");
        }
#endif
    } else if (dscp_mark != QOS_RESULT_NO_CHANGE) {
        dscp = (unsigned char)(dscp_mark & 0xff);
        if (cmd == QOS_CMD_CONFIG) {
#ifdef SUPPORT_NF_TABLES
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "nft add rule bridge br_filter Postrouting"
                     " ip dscp set 0x%x comment QosDefaultDscp", dscp);
            qos_util_run_cmd(nf_cmd);
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "nft add rule ip ip_mangle Postrouting"
                     " ip dscp set 0x%x comment QosDefaultDscp", dscp);
            qos_util_run_cmd(nf_cmd);
#ifdef SUPPORT_IPV6
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "nft add rule ip6 ip6_mangle Postrouting"
                     " ip6 dscp set 0x%x comment QosDefaultDscp", dscp);
            qos_util_run_cmd(nf_cmd);
#endif
#else
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "ebtables --concurrent -t nat -I POSTROUTING"
                     " -j dscp --set-dscp 0x%x --dscp-target CONTINUE",
                     dscp);
            qos_util_run_cmd(nf_cmd);
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "iptables -w -t mangle -A POSTROUTING"
                     " -j DSCP --set-dscp 0x%x", dscp);
            qos_util_run_cmd(nf_cmd);
#ifdef SUPPORT_IPV6
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "ip6tables -w -t mangle -A POSTROUTING"
                     " -j DSCP --set-dscp 0x%x", dscp);
            qos_util_run_cmd(nf_cmd);
#endif
#endif /* SUPPORT_NF_TABLES */
        } else {
#ifdef SUPPORT_NF_TABLES
            nft_remove_by_comment("bridge br_filter", "Postrouting",
                                  "QosDefaultDscp");
            nft_remove_by_comment("ip ip_mangle", "Postrouting",
                                  "QosDefaultDscp");
#ifdef SUPPORT_IPV6
            nft_remove_by_comment("ip6 ip6_mangle", "Postrouting",
                                  "QosDefaultDscp");
#endif
#else
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "ebtables --concurrent -t nat -D POSTROUTING"
                     " -j dscp --set-dscp 0x%x"
                     " --dscp-target CONTINUE 2>/dev/null", dscp);
            qos_util_run_cmd(nf_cmd);
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "iptables -w -t mangle -D POSTROUTING"
                     " -j DSCP --set-dscp 0x%x 2>/dev/null", dscp);
            qos_util_run_cmd(nf_cmd);
#ifdef SUPPORT_IPV6
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "ip6tables -w -t mangle -D POSTROUTING"
                     " -j DSCP --set-dscp 0x%x 2>/dev/null", dscp);
            qos_util_run_cmd(nf_cmd);
#endif
#endif /* SUPPORT_NF_TABLES */
        }
    }
}

/**
 * @brief Configures/unconfigures VLAN tag priority bits.
 *
 * Sets the 802.1p priority bits on VLAN sub-interfaces using the vlanctl
 * utility based on the class info.
 *
 * @param cmd          Command type (CONFIG or UNCONFIG).
 * @param info         Pointer to classification parameters.
 * @param l2_intf_name Layer 2 interface name.
 *
 * @return int QOS_SUCCESS on success, or negative error code on failure.
 */
int qos_nf_vlan_tag(qos_cmd_t cmd, const qos_class_info_t *info,
                     const char *l2_intf_name)
{
    char nf_cmd[QOS_CMD_BUF];
    unsigned int flow_id;
    const char *egress;

    if (info == NULL || l2_intf_name == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    if (info->eth_priority_mark == QOS_RESULT_NO_CHANGE) {
        return QOS_SUCCESS;
    }

    egress = info->egress_intf;
    if (egress[0] == '\0' || strchr(egress, '.') == NULL) {
        return QOS_SUCCESS;
    }

    flow_id = MAKE_FLOW_ID(info->key);

    SAH_TRACEZ_INFO(ME, "VlanTag %s: l2=%s egress=%s key=%u pbit=%d",
                    cmd == QOS_CMD_CONFIG ? "CONFIG" : "UNCONFIG",
                    l2_intf_name, egress, info->key,
                    info->eth_priority_mark);

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "vlanctl --if %s --tx --tags 1 --filter-skbmark 0x%x 0x%x"
                 " --set-pbits %d --rule-append 2>/dev/null",
                 l2_intf_name, flow_id, (unsigned int)SKBMARK_FLOW_ID_M,
                 info->eth_priority_mark);
    } else {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "vlanctl --if %s --tx --tags 1 --filter-skbmark 0x%x 0x%x"
                 " --rule-remove 2>/dev/null",
                 l2_intf_name, flow_id, (unsigned int)SKBMARK_FLOW_ID_M);
    }

    return qos_util_run_cmd(nf_cmd);
}

/* ============================================================
 * Classification Rate Limit (tc HTB).
 * ============================================================ */

/**
 * @brief Configures/unconfigures traffic-shaping rate limits (HTB class and filter) on an egress queue.
 *
 * @param cmd               Command type (CONFIG or UNCONFIG).
 * @param queue_intf        Egress network interface.
 * @param cls_key           Classification key.
 * @param class_rate_kbps   Shaping rate in kbps.
 *
 * @return int QOS_SUCCESS on success, or negative error code on failure.
 */
int qos_nf_rate_limit(qos_cmd_t cmd, const char *queue_intf,
                       uint32_t cls_key, int32_t class_rate_kbps)
{
    char nf_cmd[QOS_CMD_BUF];
    unsigned int cls_key_mark;

    if (queue_intf == NULL || queue_intf[0] == '\0') {
        return QOS_ERR_INVALID_PARAM;
    }
    if (class_rate_kbps == QOS_RESULT_NO_CHANGE) {
        return QOS_SUCCESS;
    }

    cls_key_mark = MAKE_FLOW_ID(cls_key);

    SAH_TRACEZ_INFO(ME, "RateLimit %s: intf=%s key=%u rate=%dkbps",
                    cmd == QOS_CMD_CONFIG ? "CONFIG" : "UNCONFIG",
                    queue_intf, cls_key, class_rate_kbps);

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc qdisc add dev %s root handle 100: htb 2>/dev/null",
                 queue_intf);
        qos_util_run_cmd(nf_cmd);

        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc class add dev %s parent 100: classid 100:%u"
                 " htb rate %dkbit ceil %dkbit 2>/dev/null",
                 queue_intf, cls_key, class_rate_kbps, class_rate_kbps);
        qos_util_run_cmd(nf_cmd);

        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc qdisc add dev %s parent 100:%u handle %u:"
                 " pfifo limit 10 2>/dev/null",
                 queue_intf, cls_key, 100 + cls_key);
        qos_util_run_cmd(nf_cmd);

        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc filter add dev %s parent 100: protocol 0x%x"
                 " prio 1 handle 0x%x/0x%x fw classid 100:%u 2>/dev/null",
                 queue_intf, 0x0003, cls_key_mark,
                 (unsigned int)SKBMARK_FLOW_ID_M, cls_key);
        qos_util_run_cmd(nf_cmd);
    } else {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc filter del dev %s parent 100: protocol 0x%x"
                 " prio 1 handle 0x%x/0x%x fw classid 100:%u 2>/dev/null",
                 queue_intf, 0x0003, cls_key_mark,
                 (unsigned int)SKBMARK_FLOW_ID_M, cls_key);
        qos_util_run_cmd(nf_cmd);

        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc qdisc del dev %s parent 100:%u handle %u:"
                 " pfifo limit 10 2>/dev/null",
                 queue_intf, cls_key, 100 + cls_key);
        qos_util_run_cmd(nf_cmd);

        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc class del dev %s parent 100: classid 100:%u"
                 " htb rate %dkbit ceil %dkbit 2>/dev/null",
                 queue_intf, cls_key, class_rate_kbps, class_rate_kbps);
        qos_util_run_cmd(nf_cmd);
    }

    return QOS_SUCCESS;
}

/* ============================================================
 * Software Policer (tc dsmark on ifb0).
 * Used on platforms without a hardware policer.
 * ============================================================ */

#define QOS_DSMARK_INDICES  64
#define CONFORM             0
#define PARTIALCONFORM      1
#define NONCONFORM          2

static int s_dsmark_supported = -1; /* -1: untested, 1: supported, 0: unsupported */

/**
 * @brief Configures a tc class for the software-level dsmark policer.
 *
 * Sets the mask and value for the dsmark class identified by the flow ID
 * according to the specified policing action.
 *
 * @param cmd     Command type (CONFIG or UNCONFIG).
 * @param flow_id Class/flow identifier.
 * @param action  Conforming, partial, or non-conforming action (e.g., "Drop", "Accept").
 */
static void sw_policer_class_cmd(qos_cmd_t cmd, unsigned int flow_id,
                                 const char *action)
{
    char nf_cmd[QOS_CMD_BUF];
    unsigned char mask = 0;

    if (s_dsmark_supported == 0) {
        /* Skip dsmark class configuration in fallback mode */
        return;
    }

    if (action == NULL) {
        return;
    }

    if (strcmp(action, "Drop") == 0) {
        mask = 0xff;
    } else if (strcmp(action, "Null") == 0 || strcmp(action, "Accept") == 0) {
        mask = 0;
    } else {
        mask = 0;
    }

    if (cmd == QOS_CMD_CONFIG) {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc class change dev ifb0 classid 10:%u dsmark"
                 " mask 0x%02x value 0x%02x 2>/dev/null",
                 flow_id, 0, mask);
    } else {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc class change dev ifb0 classid 10:%u dsmark"
                 " mask 0xff value 0x0 2>/dev/null", flow_id);
    }
    qos_util_run_cmd(nf_cmd);
}

/**
 * @brief Configures/unconfigures a tc filter with optional policing parameters.
 *
 * Adds or deletes a tc filter on the ifb0 device based on the skb mark flow ID,
 * associating it with the specified policing string and flow identifier.
 *
 * @param cmd        Command type (CONFIG or UNCONFIG).
 * @param prio       Filter priority.
 * @param handle     Filter handle matching the flow ID mark.
 * @param police_str Optional string describing the police action rate and burst.
 * @param flow_id    Target class flow identifier.
 */
static void sw_policer_filter_cmd(qos_cmd_t cmd, unsigned int prio,
                                  unsigned int handle, const char *police_str,
                                  unsigned int flow_id)
{
    char nf_cmd[QOS_CMD_BUF];
    unsigned int actual_flow_id = flow_id;

    if (s_dsmark_supported == 0) {
        actual_flow_id = 1; /* Redirect to standard prio class 10:1 */
    }

    if (cmd == QOS_CMD_CONFIG) {
        if (police_str != NULL && police_str[0] != '\0') {
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "tc filter add dev ifb0 parent 10:0 protocol 0x%x"
                     " prio %u handle 0x%x/0x%x fw %s flowid 10:%u"
                     " 2>/dev/null",
                     0x0003, prio, handle, (unsigned int)SKBMARK_FLOW_ID_M,
                     police_str, actual_flow_id);
        } else {
            snprintf(nf_cmd, sizeof(nf_cmd),
                     "tc filter add dev ifb0 parent 10:0 protocol 0x%x"
                     " prio %u handle 0x%x/0x%x fw flowid 10:%u"
                     " 2>/dev/null",
                     0x0003, prio, handle, (unsigned int)SKBMARK_FLOW_ID_M,
                     actual_flow_id);
        }
    } else {
        snprintf(nf_cmd, sizeof(nf_cmd),
                 "tc filter del dev ifb0 parent 10:0 protocol 0x%x"
                 " prio %u handle 0x%x/0x%x fw 2>/dev/null",
                 0x0003, prio, handle, (unsigned int)SKBMARK_FLOW_ID_M);
    }
    qos_util_run_cmd(nf_cmd);
}

/**
 * @brief Configures/unconfigures software-level policing (tc filter police) on an interface.
 *
 * This fallback soft policing is used when hardware-level policing is disabled or unsupported.
 *
 * @param cmd                       Command type (CONFIG or UNCONFIG).
 * @param queue_intf                Network interface (unused).
 * @param cls_key                   Classification key.
 * @param meter_type                Meter type (e.g. SingleRateThreeColor, TwoRateThreeColor).
 * @param committed_rate            Committed Information Rate (CIR).
 * @param committed_burst           Committed Burst Size (CBS).
 * @param excess_burst              Excess Burst Size (EBS).
 * @param peak_rate                 Peak Information Rate (PIR).
 * @param peak_burst                Peak Burst Size (PBS).
 * @param conforming_action         Action for conforming packets.
 * @param partial_conforming_action Action for partially conforming packets.
 * @param non_conforming_action     Action for non-conforming packets.
 *
 * @return int QOS_SUCCESS on success.
 */
int qos_nf_sw_policer(qos_cmd_t cmd, const char *queue_intf,
                       uint32_t cls_key, const char *meter_type,
                       uint32_t committed_rate, uint32_t committed_burst,
                       uint32_t excess_burst, uint32_t peak_rate,
                       uint32_t peak_burst,
                       const char *conforming_action,
                       const char *partial_conforming_action,
                       const char *non_conforming_action)
{
    unsigned int cls_key_mark;
    unsigned int tc_flow_id;
    char police_str[128];

    (void)queue_intf;
    (void)excess_burst;
    (void)peak_rate;
    (void)peak_burst;

    if (cls_key == 0) {
        return QOS_ERR_INVALID_PARAM;
    }

    cls_key_mark = MAKE_FLOW_ID(cls_key);
    tc_flow_id = (cls_key - 1) * 3;

    SAH_TRACEZ_INFO(ME, "SwPolicer %s: key=%u meter=%s cir=%u cbs=%u",
                    cmd == QOS_CMD_CONFIG ? "CONFIG" : "UNCONFIG",
                    cls_key, meter_type ? meter_type : "STB",
                    committed_rate, committed_burst);

    qos_util_run_cmd("ifconfig ifb0 up 2>/dev/null");

    if (cmd == QOS_CMD_CONFIG) {
        char tc_cmd[QOS_CMD_BUF];

        if (s_dsmark_supported == -1) {
            snprintf(tc_cmd, sizeof(tc_cmd),
                     "tc qdisc add dev ifb0 root handle 10:"
                     " dsmark indices %d 2>/dev/null",
                     QOS_DSMARK_INDICES);
            if (qos_util_run_cmd(tc_cmd) == 0) {
                s_dsmark_supported = 1;
            } else {
                s_dsmark_supported = 0;
                SAH_TRACEZ_WARNING(ME, "dsmark qdisc not supported in kernel, falling back to prio qdisc");
            }
        } else if (s_dsmark_supported == 1) {
            snprintf(tc_cmd, sizeof(tc_cmd),
                     "tc qdisc add dev ifb0 root handle 10:"
                     " dsmark indices %d 2>/dev/null",
                     QOS_DSMARK_INDICES);
            qos_util_run_cmd(tc_cmd);
        }

        if (s_dsmark_supported == 0) {
            snprintf(tc_cmd, sizeof(tc_cmd),
                     "tc qdisc add dev ifb0 root handle 10: prio 2>/dev/null");
            qos_util_run_cmd(tc_cmd);
        }

        sw_policer_class_cmd(cmd, tc_flow_id + CONFORM,
                             conforming_action);

        if (meter_type != NULL &&
            strcmp(meter_type, "SimpleTokenBucket") == 0) {
            sw_policer_class_cmd(cmd, tc_flow_id + NONCONFORM,
                                 non_conforming_action);

            if (non_conforming_action != NULL &&
                strcmp(non_conforming_action, "Drop") == 0) {
                snprintf(police_str, sizeof(police_str),
                         "police rate %ukbit burst %u mtu 2000 drop",
                         committed_rate / 1024, committed_burst);
            } else {
                snprintf(police_str, sizeof(police_str),
                         "police rate %ukbit burst %u mtu 2000 continue",
                         committed_rate / 1024, committed_burst);
            }
            sw_policer_filter_cmd(cmd, CONFORM + 1, cls_key_mark,
                                  police_str, tc_flow_id + CONFORM);

            if (non_conforming_action != NULL &&
                strcmp(non_conforming_action, "Drop") != 0) {
                sw_policer_filter_cmd(cmd, NONCONFORM + 1, cls_key_mark,
                                      "", tc_flow_id + NONCONFORM);
            }
        } else if (meter_type != NULL &&
                   strcmp(meter_type, "SingleRateThreeColor") == 0) {
            sw_policer_class_cmd(cmd, tc_flow_id + PARTIALCONFORM,
                                 partial_conforming_action);
            sw_policer_class_cmd(cmd, tc_flow_id + NONCONFORM,
                                 non_conforming_action);

            snprintf(police_str, sizeof(police_str),
                     "police rate %ukbit burst %u mtu 2000 continue",
                     committed_rate / 1000, committed_burst);
            sw_policer_filter_cmd(cmd, CONFORM + 1, cls_key_mark,
                                  police_str, tc_flow_id + CONFORM);
            sw_policer_filter_cmd(cmd, PARTIALCONFORM + 1, cls_key_mark,
                                  "", tc_flow_id + PARTIALCONFORM);
            sw_policer_filter_cmd(cmd, NONCONFORM + 1, cls_key_mark,
                                  "", tc_flow_id + NONCONFORM);
        }
    } else {
        sw_policer_filter_cmd(cmd, NONCONFORM + 1, cls_key_mark,
                              "", tc_flow_id + NONCONFORM);
        sw_policer_filter_cmd(cmd, PARTIALCONFORM + 1, cls_key_mark,
                              "", tc_flow_id + PARTIALCONFORM);
        sw_policer_filter_cmd(cmd, CONFORM + 1, cls_key_mark,
                              "", tc_flow_id + CONFORM);
        sw_policer_class_cmd(cmd, tc_flow_id + NONCONFORM, "Null");
        sw_policer_class_cmd(cmd, tc_flow_id + PARTIALCONFORM, "Null");
        sw_policer_class_cmd(cmd, tc_flow_id + CONFORM, "Null");
    }

    return QOS_SUCCESS;
}
