/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      Linux tc utility common (not application-specific) definitions.
*
*****************************************************************************/

#ifndef _OMCIPAL_TCDEFS_H_
#define _OMCIPAL_TCDEFS_H_

/* ---- Include Files ----------------------------------------------------- */


/* ---- Constants and Types ----------------------------------------------- */

/*
 * Preference determines the rule evaluation order. Rules with lower
 * preference value are evaluated before rules with higher preference.
 * The preference range is 0..49152.
 */
#define TC_PREF_MAX             0xC000
#define TC_PREF_INVALID         0xFFFF

/*
 * The Linux tc implementation uses "802.1q" keyword for frames with
 * TPID 0x8100 (single tagged or double tagged), and "802.1ad" for
 * TPID 0x88a8 (single tagged or double tagged).
 */
#define TC_TPID8100_NAME        "802.1q"
#define TC_TPID88A8_NAME        "802.1ad"

/* Linux tc ingress/egress names. */
#define TC_INGRESS_NAME         "ingress"
#define TC_EGRESS_NAME          "egress"

/*
 * Command for enabling/disabling filtering on a device. Note as a result,
 * all chains and rules on the device will be removed. Parameters to fill:
 *   <add/del>, <dev>.
 */
#define TC_QDISC_CONFIG \
  "tc qdisc %s dev %s clsact"

/*
 * Command for deleting a chain. Note as a result, all rules on the chain
 * will be removed. Parameters to fill:
 *   <dev>, <ingress/egress>, <chain_id>.
 */
#define TC_CHAIN_DELETE \
  "tc chain del dev %s %s chain %u"

/*
 * Command for match on default chain (#0). Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>.
 */
#define TC_FILTER_MATCH_HDR \
  "tc filter add dev %s %s pref %u flower"

/*
 * Command for match on a specific chain. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <chain_id>.
 */
#define TC_FILTER_MATCH_CHAIN_HDR \
  "tc filter add dev %s %s pref %u chain %u flower"

/*
 * Command for VLAN match. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <tpid>, <chain_id>.
 * Note <tpid> is limited to 0x8100/0x88a8 (802.1q/802.1ad) in Linux tc.
 */
#define TC_FILTER_MATCH_VLAN_TPID_HDR \
  "tc filter add dev %s %s pref %u protocol 0x%x chain %u flower"

/*
 * Command for VLAN match without using TPID. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <chain_id>.
 */
#define TC_FILTER_MATCH_VLAN_HDR \
  "tc filter add dev %s %s pref %u chain %u flower"

/*
 * Filter on inner VLAN TPID. Parameter to fill: <tpid>.
 * Note <tpid> is limited to 0x8100/0x88a8 (802.1q/802.1ad) in Linux tc.
 */
#define TC_FILTER_INNER_TPID \
  " vlan_ethtype 0x%x"

/*
 * Filter on EtherType for untagged/tagged frames.
 */
#define TC_FILTER_ETHTYPE_NAMES \
{ \
  "protocol", \
  "vlan_ethtype", \
  "cvlan_ethtype" \
}

/*
 * Command for number of VLAN tags match. Parameter to fill:
 * <num>.
 */
#define TC_FILTER_MATCH_NUM_OF_VLANS \
  " num_of_vlans %u"

/*
 * Command for ingress device match. Parameter to fill:
 * <dev>.
 */
#define TC_FILTER_MATCH_INDEV \
  " indev %s"

/*
 * Command for destination MAC address match. Parameter to fill:
 * <mac_addr>.
 */
#define TC_FILTER_MATCH_DSTMAC \
  " dst_mac %s"

#if defined(SKB_BCMMARK_SUPPORT)
/*
 * Command for u32 match on the default chain. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <val>, <mask>.
 */
#define TC_FILTER_MATCH_U32_HDR \
  "tc filter add dev %s %s pref %u u32 match bcmmark 0x%" PRIx64 " 0x%" PRIx64

/*
 * Command for u32 match on a given chain. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <chain_id>, <val>, <mask>.
 */
#define TC_FILTER_CHAIN_MATCH_U32_HDR \
  "tc filter add dev %s %s pref %u chain %u u32 match bcmmark 0x%" PRIx64 " 0x%" PRIx64
#else
/*
 * Command for u32 match on the default chain. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <val>, <mask>.
 */
#define TC_FILTER_MATCH_U32_HDR \
  "tc filter add dev %s %s pref %u u32 match mark 0x%x 0x%x"

/*
 * Command for u32 match on a given chain. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <chain_id>, <val>, <mask>.
 */
#define TC_FILTER_CHAIN_MATCH_U32_HDR \
  "tc filter add dev %s %s pref %u chain %u u32 match mark 0x%x 0x%x"
#endif

#define TC_FILTER_MATCH_ALL \
  "tc filter add dev %s %s pref %u chain %u matchall"

/*
 * Command to flush ALL rules on the default chain (chain 0) of a device
 * without specifying a preference. Higher-numbered chains are unaffected.
 * Parameters to fill:
 *   <dev>, <ingress/egress>.
 */
#define TC_FILTER_DEL_CHAIN0 \
  "tc filter del dev %s %s"

/*
 * Command for deleting rules with the given preference. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>.
 */
#define TC_FILTER_DEL_PREF \
  "tc filter del dev %s %s pref %u"

/*
 * Command for deleting rules with the given preference and chain.
 * Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <chain_id>.
 */
#define TC_FILTER_CHAIN_DEL_PREF \
  "tc filter del dev %s %s pref %u chain %u"

#define TC_FILTER_VID_NAMES \
{ \
    "vlan_id",  \
    "cvlan_id", \
}

#define TC_FILTER_PBIT_NAMES \
{ \
    "vlan_prio",  \
    "cvlan_prio", \
}

#define TC_FILTER_DEI_NAMES \
{ \
    "vlan_dei",  \
    "cvlan_dei", \
}

/*
 * Command for untagged ethtype match. Parameters to fill:
 *   <dev>, <ingress/egress>, <pref>, <ethtype>, <chain_id>.
 */
#define TC_FILTER_MATCH_ETHTYPE_HDR_0TAG \
  "tc filter add dev %s %s pref %u protocol 0x%x chain %u flower"

/*
 * Filter on ip protocol (such as ICMP/IGMP). Parameter to fill:
 * <ip_proto> in hex (8bit).
 */
#define TC_FILTER_IPPROTO \
  " ip_proto 0x%x"

/* Command for skbedit mark action. Note the values are in hex format. */
#define TC_ACTION_SKBEDIT_MARK \
  " action skbedit mark 0x%x/0x%x"

#define TC_ACTION_SKBEDIT_BCMMARK \
  " action skbedit bcmmark 0x%" PRIx64 "/0x%" PRIx64

/* Command for goto chain action. Parameters to fill: <chain_id>. */
#define TC_ACTION_GOTO_CHAIN \
  " action goto chain %u"

/*
 * Command for packet forwarding action. Parameters to fill:
 *   <ingress/egress>, <dev>.
 */
#define TC_ACTION_REDIRECT \
  " action mirred %s redirect dev %s"

/*
 * Command for packet mirroring/replication action. Parameters to fill:
 *   <ingress/egress>, <dev>.
 */
#define TC_ACTION_MIRROR \
  " action mirred %s mirror dev %s"

#define TC_ACTION_DROP          " action drop"
#define TC_ACTION_FORWARD       " action pass"
#define TC_ACTION_VLAN          " action vlan %s"
#define TC_ACTION_CONTINUE      " action continue"

/*
 * Command to display filter rules on a device. Parameters to fill:
 *   <dev>, <ingress/egress>.
 */
#define TC_FILTER_SHOW \
  "tc -s filter show dev %s %s"

/*
 * Command for executing a batch file. Parameters to fill:
 *   <filename>.
 */
#define TC_RUN_FORCE_BATCH \
  "tc -force -batch %s"


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIPAL_TCDEFS_H_ */
