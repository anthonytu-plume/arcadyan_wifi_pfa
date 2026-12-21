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

#include <net/if.h>
#include <stdio.h>
#include "cms_util.h"
#include "VlanUtil_common.h"
#include "VlanUtil_tc.h"
#include "bcm_epon_cfg.h"
#include "Utils.h"
#include "EponDevInfo.h"
#include "bcm_boardctl.h"
#include "TkOs.h"
#include "UniConfigDb.h"
#include <linux/bcm_skb_defines.h>
#include "eponctl_api.h"

#define EponVlanTcDebug 0

#define macNumToStr(_macNum, _macStr) \
  sprintf(_macStr, "%2.2x:%2.2x:%2.2x:%2.2x:%2.2x:%2.2x", \
  (UINT8)_macNum[0], (UINT8)_macNum[1], (UINT8)_macNum[2], \
  (UINT8)_macNum[3], (UINT8)_macNum[4], (UINT8)_macNum[5]);

/* EPON + UNI ports */
vlan_tc_rule_if **gTc_rule_if = NULL;
vlan_tc_mcast_rule_data gTc_mcast_rule[MAX_TC_MCAST_RULES_NUM] = {0};
int tcRuleResourceInited = 0;

char const * const  VlanActionStr[VLAN_ACTION_MAX] =
{
    "Accept",
    "Drop",
    "Pop",
    "Push",
    "Contiue",
    "None",
    "Deaggr",
    "Copy",
};

int EponVlanTcQdiscExist(const char *ifName)
{
    char cmdstr[BUFLEN_128] = {0};
    char data[BUFLEN_128] = {0};
    FILE *file = NULL;
    int ret = 0;

    sprintf(cmdstr, "tc qdisc show dev %s clsact", ifName);

    file = popen(cmdstr, "r");
    if (!file)
        return 0;

    if (fgets(data, sizeof(data), file) != NULL)
    {
        ret = 1;
    }

    pclose(file);

    return ret;
}

static void EponVlanTcDumpRule(const EponVlanRule *vlanRule)
{
#if (EponVlanTcDebug)
    int i;

    EponSdkPrint("\r\n**********EPON VLAN RULE Start**********\r\n");

    /*Dump Clause */
    EponSdkPrint("Clauses:\r\n");

    if (vlanRule->clause.ethTypeValid)
    {
        EponSdkPrint("\tEtherType:\t0x%04x\r\n", vlanRule->clause.ethType);
    }

    if (vlanRule->clause.ipProtoValid)
    {
        EponSdkPrint("\tIP Protocol:\t0x%02x\r\n", vlanRule->clause.ipProto);
    }

    if (vlanRule->clause.ipTosValid)
    {
        EponSdkPrint("\tIP TOS:\t0x%02x\r\n", vlanRule->clause.ipTos);
    }

    if (vlanRule->clause.srcMacValid)
    {
        EponSdkPrint("\tSrc MAC:\t");
        EponSdkPrint("%02x:%02x:%02x:%02x:%02x:%02x", 
                    vlanRule->clause.srcMac[0],
                    vlanRule->clause.srcMac[1],
                    vlanRule->clause.srcMac[2],
                    vlanRule->clause.srcMac[3],
                    vlanRule->clause.srcMac[4],
                    vlanRule->clause.srcMac[5]);

        EponSdkPrint("\r\n");
    }

    if (vlanRule->clause.dstMacValid)
    {
        EponSdkPrint("\tDst MAC:\t");
        EponSdkPrint("%02x:%02x:%02x:%02x:%02x:%02x", 
                    vlanRule->clause.dstMac[0],
                    vlanRule->clause.dstMac[1],
                    vlanRule->clause.dstMac[2],
                    vlanRule->clause.dstMac[3],
                    vlanRule->clause.dstMac[4],
                    vlanRule->clause.dstMac[5]);

        EponSdkPrint("\r\n");
    }

    if (vlanRule->clause.skbMarkFlwIdValid)
    {
        EponSdkPrint("\tSKB Flow ID:\t%d\r\n", vlanRule->clause.skbMarkFlwId);
    }

    if (vlanRule->clause.skbMarkPortValid)
    {
        EponSdkPrint("\tSKB Port:\t%d\r\n", vlanRule->clause.skbMarkPort);
    }

    if (vlanRule->clause.devMacAddr)
    {
        EponSdkPrint("\tDev Mac Addr:\tYes\r\n");
    }

    if (vlanRule->clause.qosValid)
    {
        EponSdkPrint("\tQoS Rule:\tYes\r\n");
    }

    if (vlanRule->clause.filterRxIfName[0] != 0)
    {
        EponSdkPrint("\tFilter Rx IfName:\t%s\r\n", vlanRule->clause.filterRxIfName);
    }

    if (vlanRule->clause.filterTxIfName[0] != 0)
    {
        EponSdkPrint("\tFilter Tx IfName:\t%s\r\n", vlanRule->clause.filterTxIfName);
    }

    EponSdkPrint("\tFilter VLAN NUM:\t%d\r\n", vlanRule->clause.vlanNum);

    if (vlanRule->clause.vlanNum)
    {
        for (i = 0; i < MAX_VLAN_NUM; i++)
        {
            if (!vlanRule->clause.vlanFilter[i].fiedlFlags)
            {
                continue;
            }

            EponSdkPrint("\tVLAN Filter - %d\r\n", i);

            if (vlanRule->clause.vlanFilter[i].tpidValid)
            {
                EponSdkPrint("\t\tVLAN[%d]TPID:\t0x%04x\r\n",
                             vlanRule->clause.vlanFilter[i].tagIndex,
                             vlanRule->clause.vlanFilter[i].tpid);
            }

            if (vlanRule->clause.vlanFilter[i].vidValid)
            {
                EponSdkPrint("\t\tVLAN[%d]VLAN ID:\t%d\r\n",
                             vlanRule->clause.vlanFilter[i].tagIndex,
                             vlanRule->clause.vlanFilter[i].vid);
            }

            if (vlanRule->clause.vlanFilter[i].pbitValid)
            {
                EponSdkPrint("\t\tVLAN[%d]Pbit:\t0x%02x\r\n",
                             vlanRule->clause.vlanFilter[i].tagIndex,
                             vlanRule->clause.vlanFilter[i].pbit);
            }
        }
    }

    /* Dump Result */
    EponSdkPrint("\r\nResults:\r\n");

    if (vlanRule->result.skbPriorityValid)
    {
        EponSdkPrint("\tSKB Priority:\t%d\r\n", vlanRule->result.skbPriority);
    }

    if (vlanRule->result.skbMarkFlowIdValid)
    {
        EponSdkPrint("\tSKB Flow ID:\t%d\r\n", vlanRule->result.skbMarkFlowId);
    }

    if (vlanRule->result.skbMarkPortValid)
    {
        EponSdkPrint("\tSKB Port ID:\t%d\r\n", vlanRule->result.skbMarkPort);
    }

    if (vlanRule->result.skbMarkQueueValid)
    {
        EponSdkPrint("\tSKB Queue ID:\t%d\r\n", vlanRule->result.skbMarkQueue);
    }

    if (vlanRule->result.dropFrameValid)
    {
        EponSdkPrint("\tAction:\tDrop\r\n");
    }

    if (vlanRule->result.ethTypeValid)
    {
        EponSdkPrint("\tEtherType:\t0x%04x\r\n", vlanRule->result.ethType);
    }

    if (vlanRule->result.ipTosValid)
    {
        EponSdkPrint("\tIP TOS:\t0x%02x\r\n", vlanRule->result.ipTos);
    }

    if (vlanRule->result.rxIfName[0] != 0)
    {
        EponSdkPrint("\tSet Rx IfName:\t%s\r\n", vlanRule->result.rxIfName);
    }

    for (i = 0; i < vlanRule->result.vlanActionNum; i++)
    {
        EponSdkPrint("\tVLAN Actions - %d\r\n", i);

        if (vlanRule->result.vlanData[i].tpidValid)
        {
            EponSdkPrint("\t\tVLAN[%d]TPID:\t0x%04x\r\n", vlanRule->result.vlanData[i].tagIndex,
                         vlanRule->result.vlanData[i].tpid);
        }

        if (vlanRule->result.vlanData[i].vidValid)
        {
            EponSdkPrint("\t\tVLAN[%d]VLAN ID:\t%d\r\n", vlanRule->result.vlanData[i].tagIndex,
                         vlanRule->result.vlanData[i].vid);
        }

        if (vlanRule->result.vlanData[i].pbitValid)
        {
            EponSdkPrint("\t\tVLAN[%d]Pbit:\t0x%02x\r\n", vlanRule->result.vlanData[i].tagIndex,
                         vlanRule->result.vlanData[i].pbit);
        }

        if (vlanRule->result.vlanData[i].vlan_action < VLAN_ACTION_MAX)
        {
            EponSdkPrint("\t\tVLAN Action:\t%s\r\n",
                         VlanActionStr[vlanRule->result.vlanData[i].vlan_action]);
        }
        else
        {
            EponSdkPrint("\t\tVLAN Action:\tUnknown(%d)\r\n",
                         vlanRule->result.vlanData[i].vlan_action);
        }
    }

    EponSdkPrint("**********EPON VLAN RULE End**********\r\n");
#endif
}

int EponVlanTcLocalSwitchDelRule(void)
{
    //TODO
    return 0;
}

int EponVlanTcLocalSwitchAddRule(void)
{
    //TODO
    return 0;
}

void EponVlanTcFloodUnknownRuleSet(const char *ifname, BOOL flood)
{
    char cmdStr[BUFLEN_256] = {0};

    snprintf(cmdStr, sizeof(cmdStr), "ip link set dev %s type bridge_slave flood %s", ifname,
             flood ? "on" : "off");
    EponRunSystemCommand(cmdStr);
}

static int isMacInvalid(const uint8_t *mac)
{
    return (((mac[0] & 0x01) == 0x01) ||
            (!mac[0] && !mac[1] && !mac[2] && !mac[3] && !mac[4] && !mac[5]));
}

/*****************************************************************************
 *   - In HGU mode, epon0 is purely an L2 bridge slave. This dummy MAC is never
 *     exposed externally and carries no network traffic.
 *   - Prevents bridge-internal FDB MAC collision with veip0 (which uses Base MAC).
 *   - Avoids consuming board MAC pool quota and eliminates deallocation race during
 *     system teardown / deep sleep
 *****************************************************************************/
static void generateEponSlaveLocalMac(uint8_t *mac)
{
    if (!mac)
    {
        return;
    }

    if (devCtl_getBaseMacAddress(mac) != 0 || isMacInvalid(mac))
    {
        mac[3] = 0x00;
        mac[4] = 0x00;
        mac[5] = 0x01;
    }

    /* 
     * Derive a deterministic locally administered unicast MAC
     * 1. Byte 0 = 0x02: IEEE 802 LAA unicast.
     * 2. Byte 1~2 = 0x45, 0x50 ('E''P'=EPON): Space isolated from board driver's OUI pool, zero collision.
     * 3. Byte 3~5 inherit Base MAC: Ensure cross-device uniqueness and ulIdx == 0 in board_util.c.
     * No allocation from board driver pool, zero consumption of MAC pool quota.
    */
    mac[0] = 0x02; /* Local Administered, Unicast */
    mac[1] = 0x45; /* 'E' */
    mac[2] = 0x50; /* 'P' */
}

static BOOL realIfNameToVlanIfName(const char *realDevName, char *vlanDevName)
{
    if (!strcmp(realDevName, eponRealIfname))
        snprintf(vlanDevName, IFNAMSIZ, eponVlanIfname);
    else if (strlen(realDevName) < (IFNAMSIZ - 2))
        snprintf(vlanDevName, IFNAMSIZ, "%s", realDevName);
    else
        return FALSE;

    return TRUE;
}

int EponVlanTcLinkLoopbackEnable(char *realDevName, U8 link)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_INGRESS_U32_MATCH_LLID_GOTO, realDevName, 
            LLID_U32_MATCH_PRI(link), SKB_MARK_PORT_VALUE(link), SKBMARK_PORT_M,
            LLID_CHAIN_ID(link) + 2);
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_PROTOCOL_FLOWER TC_ACTION TC_ACTION_MIRRED     
            TC_ACTION_SKBEDIT_MARK_PORT TC_ACTION_SKBEDIT_MARK_QUEUE,                           \
            realDevName, TC_DIR_KEY(VLAN_DIRECTION_RX),                                         \
            LLID_U32_MATCH_PRI(link) + 2, LLID_CHAIN_ID(link) + 2, EthertypeLoopback, 0,        \
            realDevName, SKB_MARK_PORT_VALUE(link),SKBMARK_PORT_M,                              \
            0, SKBMARK_Q_M);
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_PROTOCOL_FLOWER TC_FILTER_FLOWER_OUT_VLAN_ETHTYPE 
            TC_ACTION TC_ACTION_MIRRED TC_ACTION_SKBEDIT_MARK_PORT TC_ACTION_SKBEDIT_MARK_QUEUE,   \
            realDevName, TC_DIR_KEY(VLAN_DIRECTION_RX), LLID_U32_MATCH_PRI(link) + 4,              \
            LLID_CHAIN_ID(link) + 2, EthertypeCvlan, 1, EthertypeLoopback,                         \
            realDevName, SKB_MARK_PORT_VALUE(link) ,SKBMARK_PORT_M,                                \
            0, SKBMARK_Q_M);
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_CHAIN_MATCH_U32 TC_FILTER_U32_INN_TPID           
            TC_FILTER_U32_ETHERTYPE TC_ACTION TC_ACTION_MIRRED TC_ACTION_SKBEDIT_MARK_PORT  
            TC_ACTION_SKBEDIT_MARK_QUEUE,                                                   \
            realDevName, TC_DIR_KEY(VLAN_DIRECTION_RX), LLID_U32_MATCH_PRI(link) + 6,       \
            LLID_CHAIN_ID(link) + 2, EthertypeCvlan, EthertypeLoopback,                     \
            realDevName, SKB_MARK_PORT_VALUE(link) ,SKBMARK_PORT_M,                         \
            0, SKBMARK_Q_M);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcLinkLoopbackDisable(char *realDevName, U8 link)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER_DEL, realDevName, 
            TC_DIR_KEY(VLAN_DIRECTION_RX),  LLID_U32_MATCH_PRI(link));
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_CHAIN_DEL, realDevName, 
            TC_DIR_KEY(VLAN_DIRECTION_RX),  LLID_U32_MATCH_PRI(link) + 2, LLID_CHAIN_ID(link) + 2);
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_CHAIN_DEL, realDevName, 
            TC_DIR_KEY(VLAN_DIRECTION_RX),  LLID_U32_MATCH_PRI(link) + 4, LLID_CHAIN_ID(link) + 2);
    ret = EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_CHAIN_DEL, realDevName, 
            TC_DIR_KEY(VLAN_DIRECTION_RX),  LLID_U32_MATCH_PRI(link) + 6, LLID_CHAIN_ID(link) + 2);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcCreateVlanInterface(char *realDevName, char *vlanDevName)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};
    char macStr[MAC_STR_LEN + 1];
    uint8_t allocMac[MAC_ADDR_LEN];

    snprintf(cmdStr, BUFLEN_256, VIF_VFRWD_CFG_CMD, "add", vlanDevName, realDevName);
    ret = EponRunSystemCommand(cmdStr);

    if (!EponVlanTcQdiscExist(realDevName))
    {
        snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, realDevName);
        ret = EponRunSystemCommand(cmdStr);
    }

    if (!EponVlanTcQdiscExist(vlanDevName))
    {
        snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, vlanDevName);
        ret = EponRunSystemCommand(cmdStr);
    }

    ret = devCtl_getBaseMacAddress(allocMac);
    if (ret)
    {
        EponSdkError("Failed to get the base mac address!!!");
    }

    /* set MAC to the interface */
    (void)cmsUtl_macNumToStr(allocMac, macStr);
    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s hw ether %s", vlanDevName, macStr);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore", realDevName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore", vlanDevName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s up", vlanDevName);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcDeleteVlanInterface(char *vlanDevName)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s down", vlanDevName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, VIF_DEL_CMD, vlanDevName);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcCreateHguEponBridge(void)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};
    uint8_t localMac[MAC_ADDR_LEN] = {0};
    char macStr[MAC_STR_LEN + 1] = {0};

    generateEponSlaveLocalMac(localMac);
    (void)cmsUtl_macNumToStr(localMac, macStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s down", eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s hw ether %s", eponRealIfname, macStr);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore",
             eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s up", eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    /*create eponbr and add epon0 into eponbr*/
    snprintf(cmdStr, sizeof(cmdStr), "brctl addbr %s", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    EponDevSetBcmHooKSkip(EponDevDpoeBridgeName, 1);

    snprintf(cmdStr, sizeof(cmdStr), "bcmmcastctl mode set -i %s -p 1 -m 0", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "bcmmcastctl mode set -i %s -p 2 -m 0", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "brctl stp %s off", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore",
             EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv6/conf/%s/disable_ipv6",
             EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    /*add epon0 into eponbr, eponbr will inherite new mac from epon0*/
    snprintf(cmdStr, sizeof(cmdStr), "brctl addif %s %s", EponDevDpoeBridgeName, eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s up", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcDeleteHguEponBridge(void)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};

    /* 
     * Restore eponRealIfname back to Base MAC if it still exists.
     * No board pool MAC was allocated, so no pool release or counter decrement is required.
     */
    if (if_nametoindex(eponRealIfname) != 0)
    {
        uint8_t baseMac[MAC_ADDR_LEN] = {0};
        char macStr[MAC_STR_LEN + 1] = {0};

        (void)devCtl_getBaseMacAddress(baseMac);
        (void)cmsUtl_macNumToStr(baseMac, macStr);

        snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s down", eponRealIfname);
        (void)EponRunSystemCommand(cmdStr);

        snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s hw ether %s", eponRealIfname, macStr);
        (void)EponRunSystemCommand(cmdStr);
    }

    /* delete eponbr */
    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s down", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "brctl delbr %s", EponDevDpoeBridgeName);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcCreateHguPeerInterface(U8 portId)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};
    uint8_t allocMac[MAC_ADDR_LEN] = {0};
    char macStr[MAC_STR_LEN + 1] = {0};
    uint16_t mtu = 0;

    if ((portId >= UniCfgDbGetOamManagedPortCount()) || (portId >= MAX_VEIP_If_NUM))
    {
        return ret;
    }

    ret = devCtl_getBaseMacAddress(allocMac);
    if (ret)
    {
        EponSdkError("Failed to get the base mac address!!!");
    }

    ret = EponDevGetPortMtu(0, &mtu);
    if (ret)
    {
        EponSdkError("Failed to get the epon0 mtu!!!");
    }

    /*create peer veth unix<-->veipx*/
    snprintf(cmdStr, BUFLEN_256, VIF_VETH_CFG_CMD, EponDevGetDpoePortIfName(portId),
             eponVeipIfname[portId]);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "tc qdisc add dev %s clsact",
             EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    /* set MAC to the interface */
    (void)cmsUtl_macNumToStr(allocMac, macStr);
    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s hw ether %s", eponVeipIfname[portId], macStr);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s mtu %d", eponVeipIfname[portId], mtu);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s mtu %d", EponDevGetDpoePortIfName(portId), mtu);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore",
             eponVeipIfname[portId]);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv4/conf/%s/arp_ignore",
             EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv6/conf/%s/disable_ipv6",
             eponVeipIfname[portId]);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "echo 1 > /proc/sys/net/ipv6/conf/%s/disable_ipv6",
             EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ip link set %s allmulticast on", eponVeipIfname[portId]);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ip link set %s allmulticast on",
             EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    EponDevInheritlowerDevFlags(eponVeipIfname[portId], eponRealIfname);

    EponDevSetBcmHooKSkip(EponDevGetDpoePortIfName(portId), 1);

    /*add unix into eponbr*/
    snprintf(cmdStr, sizeof(cmdStr), "brctl addif %s %s", EponDevDpoeBridgeName,
             EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s up", EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcDeleteHguPeerInterface(U8 portId)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};

    if ((portId >= UniCfgDbGetOamManagedPortCount()) || (portId >= MAX_VEIP_If_NUM))
    {
        return ret;
    }

    /* delete peer veth unix<-->veipx */
    snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s down", EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, VIF_DEL_CMD, EponDevGetDpoePortIfName(portId));
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcSetSfuUniDefaultRule(char *realDevName, char *vlanDevName)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    /********************************************************************
    * for DPoE SFU mode TC, the flow 0 and flow 255 are reserved. The data streams are assigned to 
    * flow 255 by default with TC rule. If the stream are matched by the ebtables rule, it will be assigned 
    * a new flowid.  Flow 0 is for local web access specially.
    ********************************************************************/
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_FLOW_MARK_ALL TC_ACTION TC_ACTION_VLAN_POP_SAVE,
             vlanDevName, TC_DIR_KEY(VLAN_DIRECTION_RX), LOWEST_RULE_PRIO,
             SKB_MARK_FLOWID_VALUE(SKB_INVLAID_FLOWID), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    /* Local web access, permit flow 0. The packet from CPU will have the flow id 0 */
    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_FLOW TC_ACTION TC_ACTION_PASS, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2, (FLOW_ID_TYPE)0,
             SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    /*  flow id 254 is reserved for local switch, the match is done in the ebtables filter chain FORWARD, tc rule is to let flow 254 pass */
    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_FLOW TC_ACTION TC_ACTION_PASS, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 4,
             SKB_MARK_FLOWID_VALUE(SKBMARK_FLOW_ID_RESERVED_254), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    /* If no output rule is matched, assigned the flowid 255 and drop the packet on tx */
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_DROP_ALL, vlanDevName, TC_DIR_KEY(VLAN_DIRECTION_TX),
             LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcDelSfuUniDefaultRule(char *realDevName, char *vlanDevName)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER_DEL, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_RX), LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER_DEL, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER_DEL, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 4);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER_DEL, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcSetSfuEponDefaultRule(void)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    /* default epon0 ingress rule */
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_REDIRECT_ALL, eponRealIfname,
             TC_DIR_KEY(VLAN_DIRECTION_RX), TC_FILTER_DEFAULT_RULE_PRIO, eponVlanIfname);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, "ip link set %s multicast on", eponVlanIfname);
    ret = EponRunSystemCommand(cmdStr);

    /* DPOE SFU need to add a default rule to drop all at epon0.1 ingress and egress */
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_DROP_ALL, eponVlanIfname, TC_DIR_KEY(VLAN_DIRECTION_RX),
             LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_FLOW TC_ACTION TC_ACTION_DROP, eponRealIfname,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO,
             SKB_MARK_FLOWID_VALUE(SKB_INVLAID_FLOWID), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, TC_MCAST_FILTER_INDEV TC_ACTION TC_ACTION_PASS, eponRealIfname,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2, eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcSetHguUniDefaultRule(char *vlanDevName)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    /********************************************************************
    * for DPoE HGU mode TC, flow 255 are reserved. The data streams are assigned to 
    * flow 255 by default with TC rule. If the stream are matched by the nftables rule, it will be assigned 
    * a new flowid.
    ********************************************************************/
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_FLOW_MARK_ALL TC_ACTION TC_ACTION_VLAN_POP_SAVE,
             vlanDevName, TC_DIR_KEY(VLAN_DIRECTION_RX), LOWEST_RULE_PRIO,
             SKB_MARK_FLOWID_VALUE(SKB_INVLAID_FLOWID), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    /* drop the loop back packets which has iffwan_mark flag */
    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_IFFWAN TC_ACTION TC_ACTION_DROP, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_RX), LOWEST_RULE_PRIO - 2, SKB_MARK_IFFWAN_VALUE(1),
             SKBMARK_IFFWAN_MARK_M);
    ret = EponRunSystemCommand(cmdStr);

    /* flow id 254 is reserved for local switch, the match is done in the nftables filter chain FORWARD, tc rule is to let flow 254 pass */
    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_FLOW TC_ACTION TC_ACTION_PASS, vlanDevName,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2,
             SKB_MARK_FLOWID_VALUE(SKBMARK_FLOW_ID_RESERVED_254), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    /* If no output rule is matched drop the packet on tx */
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_EGRESS_CHAIN_DROP_ALL, vlanDevName, LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

int EponVlanTcSetHguEponDefaultRule(void)
{
    char cmdStr[BUFLEN_256] = {0};
    int ret = 0;

    /* add a default rule to drop all at epon0 ingress and egress */
    snprintf(cmdStr, BUFLEN_256, TC_FILTER_DROP_ALL, eponRealIfname, TC_DIR_KEY(VLAN_DIRECTION_RX),
             LOWEST_RULE_PRIO);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256,
             TC_FILTER_MATCH_U32 TC_FILTER_U32_MARK_FLOW TC_ACTION TC_ACTION_DROP, eponRealIfname,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO,
             SKB_MARK_FLOWID_VALUE(SKB_INVLAID_FLOWID), SKBMARK_FLOW_ID_M);
    ret = EponRunSystemCommand(cmdStr);

    snprintf(cmdStr, BUFLEN_256, TC_MCAST_FILTER_INDEV TC_ACTION TC_ACTION_PASS, eponRealIfname,
             TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2, eponRealIfname);
    ret = EponRunSystemCommand(cmdStr);

    return ret;
}

static int EponVlanTcFindfreeIdxInIfArray(vlan_tc_rule_if *ifArray)
{
    int idx = 0;

    for (idx = 0; idx < MAX_VLAN_TC_RULES_NUM_PER_IF; idx++)
    {
        if (!ifArray->tcRules[idx].valid)
        {
            return idx;
        }
    }

    return -1;
}

static vlan_tc_rule_data *EponVlanTcFindIfRuleData(vlan_tc_rule_if *ifArray, U32 prio,
                                                   vlan_direction_t direction)
{
    int idx = 0;

    for (idx = 0; idx < MAX_VLAN_TC_RULES_NUM_PER_IF; idx++)
    {
        if (!ifArray->tcRules[idx].valid)
        {
            continue;
        }

        if ((ifArray->tcRules[idx].prio == prio) && (ifArray->tcRules[idx].dir == direction))
        {
            return &ifArray->tcRules[idx];
        }
    }

    return NULL;
}

static void EponVlanTcFreeIfRuleData(vlan_tc_rule_data *ifRule)
{
    memset(ifRule, 0, sizeof(vlan_tc_rule_data));
    return;
}

static int EponVlanTcFindFreeIfRuleByIfName(const char *ifName, U16 *ifIdxOut, U16 *freeIdxOut)
{
    int ifIdx = 0;
    int maxIdx = UniCfgDbGetOamManagedPortCount() + 1;
    int freeIdx = maxIdx;

    /* Find the if entry */
    for (ifIdx = 0; ifIdx < maxIdx; ifIdx++)
    {
        if (!gTc_rule_if[ifIdx])
        {
            freeIdx = ifIdx;
            continue;
        }

        if (!strcmp(gTc_rule_if[ifIdx]->devName, ifName))
        {
            break;
        }
    }

    /* If is not eixst, allocate a new If. */
    if (ifIdx == maxIdx)
    {
        if (freeIdx == maxIdx)
        {
            EponSdkError("No free space for the rule at interface %s!!!", ifName);
            return -1;
        }

        ifIdx = freeIdx;
        gTc_rule_if[ifIdx] = (vlan_tc_rule_if *)malloc(sizeof(vlan_tc_rule_if));
        if (!gTc_rule_if[ifIdx])
        {
            EponSdkError("No free memory for the rule at interface %s!!!", ifName);
            return -1;
        }

        memset(gTc_rule_if[ifIdx], 0, sizeof(vlan_tc_rule_if));
        snprintf(gTc_rule_if[ifIdx]->devName, IFNAMSIZ, "%s", ifName);
        gTc_rule_if[ifIdx]->lowestPri[VLAN_DIRECTION_RX] = DEF_TC_RULE_PRIO;
        gTc_rule_if[ifIdx]->lowestPri[VLAN_DIRECTION_TX] = DEF_TC_RULE_PRIO;
    }

    freeIdx = EponVlanTcFindfreeIdxInIfArray(gTc_rule_if[ifIdx]);
    if (freeIdx < 0)
    {
        EponSdkError("Interface %s rule list is full!!!", ifName);
        return -1;
    }

    *ifIdxOut = ifIdx;
    *freeIdxOut = freeIdx;

    return 0;
}

static vlan_tc_rule_data *EponVlanTcStaticPriMapping(const vlan_direction_t direction, U16 key,
                                                     U16 portId, const char *ifName, U32 *prio,
                                                     U16 *ifIndex)
{
    U16 ifIdx = 0;
    U16 freeIdx = 0;

    if (EponVlanTcFindFreeIfRuleByIfName(ifName, &ifIdx, &freeIdx) < 0)
    {
        EponSdkError("Static map TC rule at %s failed!!!", ifName);
        return NULL;
    }

    /******************************************************************************
    (1)EPON Rx rule - matching LLID,
       prio = (LLID+1)*40
    (2)EPON Tx rule - matching flow id + Rx dev,
       prio = (uni_port id)*40 + skbMarkFlwId*2 + FLOWID_CHAIN_ID_BASE
       (dpoe max 16 rules on every port)
    (3)Eth Rx rule  - none
    (4)Eth Tx rule  - matching flow id + Rx dev,
       prio = (flow id)*40 + FLOWID_CHAIN_ID_BASE
       key  = flow id
    *******************************************************************************/

    if (direction == VLAN_DIRECTION_RX)
    {
        if (!strcmp(ifName, eponRealIfname))
        {
            *prio = (key + 1) * STATIC_CHAIN_INTERVAL;
        }
    }
    else
    {
        if (!strcmp(ifName, eponRealIfname))
        {
            *prio = portId * STATIC_CHAIN_INTERVAL + key * 2 + FLOWID_CHAIN_ID_BASE;
        }
        else
        {
            *prio = key * STATIC_CHAIN_INTERVAL + FLOWID_CHAIN_ID_BASE;
        }
    }

    EponSdkDebug("prio map: dir %s, ke %u, if %s, prio %d\r\n",
                 (direction == VLAN_DIRECTION_RX) ? "Rx" : "Tx", key, ifName, *prio);

    *ifIndex = ifIdx;

    return &gTc_rule_if[ifIdx]->tcRules[freeIdx];
}

int EponVlanTcInsertRule(const char *ifName, const vlan_direction_t direction,
                         EponVlanRule *vlanRule, U32 *ruleId)
{
    vlan_tc_rule_data *tcRuleData = NULL;
    char tcCmdStr[BUFLEN_512] = {0};
    char tcIfName[IFNAMSIZ] = {0};
    U32 flowerChainFirst = 0;
    U32 flowerChainLast = 0;
    U32 flowerChainRollBack = 0;
    U16 key = 0;
    U16 ifIdx = 0;
    U16 chainId = 0;
    U16 interval = 0;
    U16 portId = MAX_UNI_PORTS;
    U32 prio = 0;
    int wrote = 0;
    int offset = 0;
    int max = BUFLEN_512;
    int ret = 0;
    bool rollBack = FALSE;
    short skbMark = -1;
    int i = 0;

    EponSdkNotice("Vlan Add Rule (%s, dir - %s, vlanRule->clause.vlanNum=%d, "
                  "vlanRule->result.vlanActionNum=%d)",
                  ifName, direction == VLAN_DIRECTION_RX ? "Rx" : "Tx", vlanRule->clause.vlanNum,
                  vlanRule->result.vlanActionNum);

    if (!tcRuleResourceInited)
    {
        EponSdkNotice("gTc_rule_if not inited");
        return -1;
    }

    EponVlanTcDumpRule(vlanRule);

    /******************************************************************************************************
     SFU mode, epon0 Rx direction will use default rule to accept all data. It would be added by CMS code. 
     When enable user traffic, we need to add a rule at epon0.X to set flow id as non-zero, then set a rule at 
     egress of eth port to drop non-zero frames.
    *******************************************************************************************************/
    if (vlanRule->clause.skbMarkFlwIdValid)
    {
        key = (U16)vlanRule->clause.skbMarkFlwId;
    }
    else if (vlanRule->clause.skbMarkPortValid)
    {
        key = (U16)vlanRule->clause.skbMarkPort;
    }
    else
    {
        EponSdkError("No expected clauses: 0x%x", vlanRule->clause.fiedlFlags);

        *ruleId = 0;
        goto exit_none;
    }

    /* Epon Tx need filter UNI rx dev, use UNI portId to get tc rule prio.
       SFU: eth0.0/eth1.0...
       HGU: uni0/uni1... */
    if ((direction == VLAN_DIRECTION_TX) && !strcmp(ifName, eponRealIfname))
    {
        if (vlanRule->clause.filterRxIfName[0] != 0)
        {
            portId = EponDevGetUniPortIdByIfName(vlanRule->clause.filterRxIfName);
            if (portId == MAX_UNI_PORTS)
            {
                EponSdkError("No Rx port info");
                return -1;
            }
        }
    }

    if (EponDevGetOnuType() == EponOnuSfu)
    {
        /*PKTCBL or SPDSVC save epon0.1/epon0.2 into gTc_rule_if*/
        if ((vlanRule->clause.filterTxIfName[0] != 0) &&
            (!strcmp(vlanRule->clause.filterTxIfName, eponSfuEmtaIfname) ||
             !strcmp(vlanRule->clause.filterTxIfName, eponSfuEptaIfname)))
        {
            cmsUtl_strlcpy(tcIfName, vlanRule->clause.filterTxIfName, IFNAMSIZ);
        }
        else
        {
            cmsUtl_strlcpy(tcIfName, ifName, IFNAMSIZ);
        }
    }
    else
    {
        cmsUtl_strlcpy(tcIfName, ifName, IFNAMSIZ);
    }

    tcRuleData = EponVlanTcStaticPriMapping(direction, key, portId, tcIfName, &prio, &ifIdx);
    if (!tcRuleData)
    {
        EponSdkError("Failed add rule(%s, dir - %s)", ifName,
                     direction == VLAN_DIRECTION_RX ? "Rx" : "Tx");
        return -1;
    }

    *ruleId = prio;
    interval = STATIC_CHAIN_INTERVAL;
    flowerChainFirst = prio;
    flowerChainLast = flowerChainFirst + STATIC_CHAIN_INTERVAL;

    for (chainId = flowerChainFirst; chainId < flowerChainLast; chainId = chainId + interval)
    {
        offset = 0;
        max = BUFLEN_512;

        memset(tcCmdStr, 0, sizeof(tcCmdStr));

        if (EponDevGetOnuType() == EponOnuSfu)
        {
            if (vlanRule->clause.filterTxIfName[0] != 0)
            {
                cmsUtl_strlcpy(tcIfName, vlanRule->clause.filterTxIfName, IFNAMSIZ);
            }
            else
            {
                if (!realIfNameToVlanIfName(ifName, tcIfName))
                {
                    EponSdkError("realIfNameToVlanIfName failed !!!");
                    rollBack = TRUE;
                    goto exit_add;
                }
            }
        }

        wrote = snprintf(&tcCmdStr[offset], max - offset, TC_FILTER_MATCH_U32, tcIfName,
                         TC_DIR_KEY(direction), prio);
        offset += wrote;

        if (vlanRule->clause.skbMarkFlwIdValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_FILTER_U32_MARK_FLOW, 
                            SKB_MARK_FLOWID_VALUE(vlanRule->clause.skbMarkFlwId),
                            SKBMARK_FLOW_ID_M);
            offset += wrote;
        }
        else if (vlanRule->clause.skbMarkPortValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_FILTER_U32_MARK_PORT,
                             SKB_MARK_PORT_VALUE(vlanRule->clause.skbMarkPort), SKBMARK_PORT_M);

            offset += wrote;
        }

        if (vlanRule->clause.filterRxIfName[0] != 0)
        {
            char inDevName[IFNAMSIZ] = {0};

            if (EponDevGetOnuType() == EponOnuSfu)
            {
                if (!realIfNameToVlanIfName(vlanRule->clause.filterRxIfName, inDevName))
                {
                    EponSdkError("realIfNameToVlanIfName failed !!!");
                    rollBack = TRUE;
                    goto exit_add;
                }
            }
            else
            {
                snprintf(inDevName, IFNAMSIZ, vlanRule->clause.filterRxIfName);
            }

            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_FILTER_U32_IN_DEV, inDevName);
            offset += wrote;
        }

        /* Process results */
        wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION);
        offset += wrote;

        wrote = snprintf(&tcCmdStr[offset], max - offset, 
                        (direction == VLAN_DIRECTION_TX) ? TC_ACTION_VLAN_PUSH_RESTORE : TC_ACTION_VLAN_POP_SAVE);
        offset += wrote;

        if (vlanRule->result.skbMarkPortValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_SKBEDIT_MARK_PORT,
                             SKB_MARK_PORT_VALUE(vlanRule->result.skbMarkPort), SKBMARK_PORT_M);
            offset += wrote;
        }

        if (vlanRule->result.skbMarkFlowIdValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_SKBEDIT_MARK_FLOW,
                            SKB_MARK_FLOWID_VALUE(vlanRule->result.skbMarkFlowId), SKBMARK_FLOW_ID_M);
            offset += wrote;
        }
        else
        {
            if ((direction == VLAN_DIRECTION_RX))
            {
                wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_SKBEDIT_MARK_FLOW,
                                 SKB_MARK_FLOWID_VALUE(SKB_INVLAID_FLOWID), SKBMARK_FLOW_ID_M);
                offset += wrote;
            }
            else if (EponDevGetOnuType() != EponOnuSfu)
            {
                wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_SKBEDIT_MARK_FLOW,
                                 SKB_MARK_FLOWID_VALUE(0), SKBMARK_FLOW_ID_M);
                offset += wrote;
            }
        }

        if (vlanRule->result.skbMarkQueueValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_SKBEDIT_MARK_QUEUE,
                             SKB_MARK_QUEUE_VALUE(vlanRule->result.skbMarkQueue), SKBMARK_Q_M);
            offset += wrote;
        }

        if (vlanRule->result.dropFrameValid)
        {
            wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_DROP);
            offset += wrote;
        }

        if (vlanRule->result.rxIfName[0] != 0)
        {
            {
                wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_PASS);
            }
            offset += wrote;
        }

        for (i = 0; i < vlanRule->result.vlanActionNum; i++)
        {
            switch (vlanRule->result.vlanData[i].vlan_action)
            {
                case VLAN_ACTION_POP:
                    wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_VLAN_POP);
                    break;

                case VLAN_ACTION_PUSH:
                case VLAN_ACTION_PUSH2:
                    wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_VLAN_PUSH, 
                                    vlanRule->result.vlanData[i].tpid,
                                    vlanRule->result.vlanData[i].pbitValid ? vlanRule->result.vlanData[i].pbit : 0,
                                    vlanRule->result.vlanData[i].vid);
                    break;

                case VLAN_ACTION_REPLACE:
                    if (vlanRule->result.vlanData[i].pbitValid)
                    {
                        wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_VLAN_MODIFY_ID_PRI,
                                        vlanRule->result.vlanData[i].vid, vlanRule->result.vlanData[i].pbit);
                    }
                    else
                    {
                        wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_VLAN_MODIFY_ID,
                                         vlanRule->result.vlanData[i].vid);
                    }
                    break;

                default:
                    break;
            }
            offset += wrote;
        }

        if (vlanRule->result.ipTosValid)
        {
            if (vlanRule->result.isIPv6)
            {
                wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_PEDIT_IP6_TRAFFIC_CLASS,
                                 vlanRule->result.ipTos << 2);
            }
            else
            {
                wrote = snprintf(&tcCmdStr[offset], max - offset, TC_ACTION_PEDIT_IP_DSCP,
                                 vlanRule->result.ipTos << 2);
            }
            offset += wrote;
        }

        ret = EponRunSystemCommand(tcCmdStr);
        if (ret)
        {
            flowerChainRollBack = (chainId == flowerChainFirst)?flowerChainFirst:(chainId-interval);
            EponSdkError("Tc Rule Insert failed at prio(%d):chain(%d)\n", prio, flowerChainRollBack);   
            rollBack = TRUE;

            goto exit_add;
        }
    }

exit_add:
    /* Success */
    if (!rollBack)
    {
        tcRuleData->dir = direction;
        tcRuleData->prio = prio;
        tcRuleData->valid = 1;
        tcRuleData->skbMark = skbMark;

        if (prio > gTc_rule_if[ifIdx]->lowestPri[direction])
        {
            gTc_rule_if[ifIdx]->lowestPri[direction] = prio;
        }
    }
    else
    {
       /*remove what have configured*/
       for(chainId = flowerChainRollBack; chainId > flowerChainFirst; chainId = chainId-interval)
       {
           snprintf(tcCmdStr, BUFLEN_512, TC_FILTER_CHAIN_DEL, ifName,
                   TC_DIR_KEY(direction), prio, chainId);

           ret = EponRunSystemCommand(tcCmdStr);
       }
    }

exit_none:
    return rollBack ? -1 : 0;
}

static void EponVlanTcRollBackLowestPri(vlan_tc_rule_if *ifArray, vlan_direction_t direction)
{
    int i = 0;
    U32 newLowestPri = DEF_TC_RULE_PRIO;

    for (i = 0; i < MAX_VLAN_TC_RULES_NUM_PER_IF; i++)
    {
        if (!ifArray->tcRules[i].valid)
        {
            continue;
        }

        if ((ifArray->tcRules[i].prio >= newLowestPri) && (ifArray->tcRules[i].dir == direction))
        {
            newLowestPri = ifArray->tcRules[i].prio;
        }
    }

    ifArray->lowestPri[direction] = newLowestPri;
}

int EponVlanTcDelRuleById(const char *devName, const vlan_direction_t direction, const U32 rule_idx)
{
    int ifIdx = 0;
    int idx = 0;
    int ret = 0;
    char tcCmdStr[BUFLEN_512] = {0};
    char tcIfName[IFNAMSIZ] = {0};
    U32 flowerChainFirst = 0;
    U32 flowerChainLast = 0;
    U32 ruleDataPrio = 0;
    U16 interval = 0;
    U16 maxIdx = UniCfgDbGetOamManagedPortCount() + 1;
    vlan_tc_rule_data *ruleData = NULL;

    EponSdkNotice("Vlan Del Rule (%s, dir - %s, posRuleId - %d)", devName,
                  direction == VLAN_DIRECTION_RX ? "Rx" : "Tx", rule_idx);

    if (!tcRuleResourceInited)
    {
        EponSdkNotice("gTc_rule_if not inited");
        return 0;
    }

    if (EponDevGetOnuType() == EponOnuSfu)
    {
        if (!strcmp(devName, eponRealIfname))
        {
            snprintf(tcIfName, IFNAMSIZ, eponVlanIfname);
        }
        else
        {
            snprintf(tcIfName, IFNAMSIZ, "%s", devName);
        }
    }
    else
    {
        snprintf(tcIfName, IFNAMSIZ, devName);
    }

    /* Find the if entry */
    for (ifIdx = 0; ifIdx < maxIdx; ifIdx++)
    {
        if (!gTc_rule_if[ifIdx])
        {
            continue;
        }

        if (!strcmp(gTc_rule_if[ifIdx]->devName, devName))
        {
            break;
        }
    }

    if (ifIdx >= maxIdx)
    {
        return 0;
    }

    ruleData = EponVlanTcFindIfRuleData(gTc_rule_if[ifIdx], rule_idx, direction);
    if (ruleData == NULL)
    {
        return 0;
    }

    interval = STATIC_CHAIN_INTERVAL;
    flowerChainFirst = 0;
    flowerChainLast = flowerChainFirst + STATIC_CHAIN_INTERVAL;

    for (idx = flowerChainFirst; idx < flowerChainLast && ruleData; idx = idx + interval)
    {
        snprintf(tcCmdStr, BUFLEN_512, TC_FILTER_CHAIN_DEL, tcIfName, TC_DIR_KEY(ruleData->dir),
                 ruleData->prio, idx);

        ret = EponRunSystemCommand(tcCmdStr);
    }

    if (ruleData)
    {
        ruleDataPrio = ruleData->prio;

        EponVlanTcFreeIfRuleData(ruleData);

        if (ruleDataPrio == gTc_rule_if[ifIdx]->lowestPri[direction])
        {
            EponVlanTcRollBackLowestPri(gTc_rule_if[ifIdx], direction);
        }
    }

    return ret;
}

void EponVlanTcResourceInited(void)
{
    U16 portCount = UniCfgDbGetOamManagedPortCount() + 1;

    if (!tcRuleResourceInited)
    {
        gTc_rule_if = (vlan_tc_rule_if **)malloc(portCount * sizeof(vlan_tc_rule_if *));
        if (gTc_rule_if == NULL)
        {
            EponSdkPrint("no memory for gTc_rule_if!\n");
            return;
        }
        memset(gTc_rule_if, 0, portCount * sizeof(vlan_tc_rule_if *));

        tcRuleResourceInited = 1;
    }

    return;
}

static int EponVlanTcSetDefaultRuleForLLid(const char *realDevName,
                                           const char *vlanDevName,
                                           U16 llid)
{
    int ret = 0;
    int numTags = 0;
    int prio = 0;
    char cmdStr[BUFLEN_256] = {0};

    if (llid == 0)
    {
        snprintf(cmdStr, BUFLEN_256, TC_FILTER_EGRESS_FLOWER_MATCH_ALL_SKBEDIT_MARK_PORT,
                 realDevName, HIGHEST_RULE_PRIO, (PORT_TYPE)0, SKBMARK_PORT_M);

        ret = EponRunSystemCommand(cmdStr);
    }

    snprintf(cmdStr, BUFLEN_256, TC_FILTER_INGRESS_U32_MATCH_LLID_GOTO, realDevName,
             LLID_U32_MATCH_PRI(llid), SKB_MARK_PORT_VALUE(llid), SKBMARK_PORT_M,
             LLID_CHAIN_ID(llid));

    ret = EponRunSystemCommand(cmdStr);

    prio = LLID_U32_MATCH_PRI(llid);
    for (numTags = 0; numTags < 3; numTags++)
    {
        snprintf(cmdStr, BUFLEN_256, TC_FILTER_MATCH_FLOWER TC_ACTION TC_ACTION_MIRRED, realDevName,
                 "ingress", prio, LLID_CHAIN_ID(llid), numTags, vlanDevName);

        ret = EponRunSystemCommand(cmdStr);

        prio = LLID_NEXT_PRI(prio);
    }

    return ret;
}

int EponVlanTcCreateSubInterface(const char *realDevName, const char *vlanDevName, U16 skbMarkPort)
{
    int ret = 0;
    char cmdStr[BUFLEN_256] = {0};
    char macStr[MAC_STR_LEN + 1];
    uint8_t allocMac[MAC_ADDR_LEN];

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        snprintf(cmdStr, BUFLEN_256, VIF_VFRWD_CFG_CMD, "add", vlanDevName, realDevName);
        ret = EponRunSystemCommand(cmdStr);

        if (!EponVlanTcQdiscExist(realDevName))
        {
            snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, realDevName);
            ret = EponRunSystemCommand(cmdStr);
        }

        if (!EponVlanTcQdiscExist(vlanDevName))
        {
            snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, vlanDevName);
            ret = EponRunSystemCommand(cmdStr);
        }

        ret = devCtl_getBaseMacAddress(allocMac);
        if (ret)
        {
            EponSdkError("Failed to get the base mac address!!!");
        }

        /* set MAC to the interface */
        (void)cmsUtl_macNumToStr(allocMac, macStr);
        snprintf(cmdStr, sizeof(cmdStr), "ifconfig %s hw ether %s", vlanDevName, macStr);
        ret = EponRunSystemCommand(cmdStr);

        /*setup vlan rule for llid 0*/
        ret = EponVlanTcSetDefaultRuleForLLid(realDevName, vlanDevName, 0);

        /*setup vlan rule for broadcast llid*/
        ret = EponVlanTcSetDefaultRuleForLLid(realDevName, vlanDevName, skbMarkPort);
    }

    return ret;
}

/* Currently, PKTCBL or SPDSVC only */

/* Currently, PKTCBL or SPDSVC only */
int EponVlanTcSetDefaultRuleForSfuRoute(Bool emta, Bool epta)
{
    unsigned char macAddr[MAC_ADDR_LEN];
    char tc_cmd[BUFLEN_256] = {0};
    char *routeIf[SFU_ROUTE_IF_MAX_NUM] = {NULL, NULL};
    int routeTcPrio[SFU_ROUTE_IF_MAX_NUM];
    int offset = 0;
    int i;

    if (emta)
    {
        routeIf[0] = eponSfuEmtaIfname;
        routeTcPrio[0] = TC_FILTER_DST_MAC_EMTA_PRIO;
    }

    if (epta)
    {
        routeIf[1] = eponSfuEptaIfname;
        routeTcPrio[1] = TC_FILTER_DST_MAC_EPTA_PRIO;
    }

    /* clean up */
    snprintf(tc_cmd, sizeof(tc_cmd) - 1, TC_FILTER_DEV_DEL, EponGetEponRealIfName(), "ingress");
    if (EponRunSystemCommand(tc_cmd) != 0)
        return -1;

    /* default rule */
    snprintf(tc_cmd, sizeof(tc_cmd) - 1, TC_FILTER_REDIRECT_ALL, EponGetEponRealIfName(), "ingress",
             TC_FILTER_DEFAULT_RULE_PRIO, eponVlanIfname);
    if (EponRunSystemCommand(tc_cmd) != 0)
        return -1;

    /* mirror(copy) b/m cast to vfrwd device(epon0.1), and leave original one pass through Linux stack to macvlan devices(epon0.2, epon0.3) */
    offset += snprintf(&tc_cmd[offset], sizeof(tc_cmd) - 1,
                      TC_MCAST_ADDR_MATCH
                      TC_ACTION 
                      TC_ACTION_MIRROR,
                      EponGetEponRealIfName(), "ingress", TC_FILTER_DST_MAC_MCAST_PRIO, eponVlanIfname);
    if (EponRunSystemCommand(tc_cmd) != 0)
        return -1;

    for (i = 0; i < SFU_ROUTE_IF_MAX_NUM; i++)
    {
        if (routeIf[i] != NULL)
        {
            if (cmsNet_getMacAddrByIfname(routeIf[i], macAddr) != CMSRET_SUCCESS)
            {
                EponSdkError("getMacAddr(%s) fail", routeIf[i]);
            }
            else
            {
                /* filter route interface own mac */
                snprintf(tc_cmd, sizeof(tc_cmd) - 1, TC_FILTER_MATCH_DST_MAC
                        TC_ACTION 
                        TC_ACTION_PASS,
                        EPON_WAN_IF_NAME, "ingress", routeTcPrio[i], 
                        macAddr[0],
                        macAddr[1], 
                        macAddr[2],
                        macAddr[3],
                        macAddr[4],
                        macAddr[5]);
                if (EponRunSystemCommand(tc_cmd) != 0)
                    return -1;

                /* EPTA/EMTA need to add a default rule to drop all at egress */
                snprintf(tc_cmd, sizeof(tc_cmd), TC_FILTER_DROP_ALL, routeIf[i],
                        "egress", LOWEST_RULE_PRIO);

                if (EponRunSystemCommand(tc_cmd) != 0)
                    return -1;
            }
        }
    }

    return 0;
}

static void VlanTcMcastUniProtoRedirect(const char *rxIfName, U16 prio, const char *protocol)
{
    char cmdStr[BUFLEN_256] = {0};
    char mcastDev[IFNAMSIZ] = {0};

    EponGetUniMcastName(mcastDev, rxIfName);
    snprintf(cmdStr, BUFLEN_256,
             TC_MCAST_CHAIN_MATCH_PROTO TC_ACTION TC_ACTION_VLAN_POP TC_ACTION TC_ACTION_MIRRED,
             rxIfName, TC_DIR_KEY(VLAN_DIRECTION_RX), prio, MCAST_CHAIN_ID, protocol, mcastDev);

    EponRunSystemCommand(cmdStr);
}

static void VlanTcMcastDsRxRules(const char *rxIfName, U16 prio, const char *mcastRxDev, U16 rxVid)
{
    char cmdStr[BUFLEN_256] = {0};

    /* mcast chain check, redirect to rxVlanIfName */
    snprintf(cmdStr, BUFLEN_256, TC_MCAST_CHAIN_MATCH_VLAN TC_MCAST_ACTION_MARK_POPVLAN_REDIRECT,
             rxIfName, TC_DIR_KEY(VLAN_DIRECTION_RX), prio, MCAST_CHAIN_ID, rxVid,
             SKB_MCAST_VLAN_MARK(rxVid), SKBMARK_FLOW_ID_M | SKBMARK_PORT_M, mcastRxDev);

    EponRunSystemCommand(cmdStr);
}

static void VlanTcMcastDsTxRules(vlan_Action_t vlanAct, const char *txIfName, U16 prio,
                                 const char *mcastRxDev, U16 rxVid, U16 txVid)
{
    char cmdStr[BUFLEN_256] = {0};
    int len = 0;

    len = snprintf(cmdStr, BUFLEN_256, TC_MCAST_FILTER_INDEV_MARK, txIfName,
                   TC_DIR_KEY(VLAN_DIRECTION_TX), prio, mcastRxDev, SKB_MCAST_VLAN_MARK(rxVid),
                   SKBMARK_FLOW_ID_M | SKBMARK_PORT_M);

    if (vlanAct == VLAN_ACTION_PUSH)
    {
        snprintf(cmdStr + len, BUFLEN_256 - len, TC_ACTION_PUSHVLAN_PASS, txVid);
    }
    else if (vlanAct == VLAN_ACTION_POP)
    {
        snprintf(cmdStr + len, BUFLEN_256 - len, TC_ACTION_POPVLAN_PASS);
    }
    else
    {
        /* don't care, restore rx vlan from mark */
        snprintf(cmdStr + len, BUFLEN_256 - len, TC_ACTION_PUSHVLAN_PASS, rxVid);
    }

    EponRunSystemCommand(cmdStr);
}

static void VlanTcMcastDelRule(S16 ruleIdx)
{
    char cmdStr[BUFLEN_256] = {0};
    vlan_tc_mcast_rule_data *rule = NULL;

    /* delete linked rules */
    while ((ruleIdx < MAX_TC_MCAST_RULES_NUM) && (ruleIdx >= 0))
    {
        rule = &gTc_mcast_rule[ruleIdx];
        ruleIdx = rule->prevIdx;
        rule->used--;
        if ((rule->used > 0) || !rule->valid)
        {
            continue;
        }
        EponSdkDebug("delete mcast rule %d\n", ruleIdx);
        snprintf(cmdStr, BUFLEN_256, TC_FILTER_CHAIN_DEL, rule->devName, TC_DIR_KEY(rule->dir),
                 rule->prio, rule->chainId);
        EponRunSystemCommand(cmdStr);

        rule->valid = 0;
    }
}

static S16 VlanTcMcastFindFreeRuleIdx(void)
{
    U16 i;

    for (i = 0; i < MAX_TC_MCAST_RULES_NUM; i++)
    {
        if (gTc_mcast_rule[i].used == 0)
        {
            EponSdkDebug("free mcast rule %d found\n", i);
            gTc_mcast_rule[i].used = 1;
            return i;
        }
    }

    return -1;
}

static S16 VlanTcMcastSearchRule(const char *devName, vlan_direction_t dir, U32 prio, U16 chainId)
{
    vlan_tc_mcast_rule_data *rule = NULL;
    U16 i;

    EponSdkDebug("%s: devName %s, dir %d, prio %d, chainId %d\n",
                 __FUNCTION__, devName, dir, prio, chainId);

    for (i = 0; i < MAX_TC_MCAST_RULES_NUM; i++)
    {
        rule = &gTc_mcast_rule[i];
        if (!rule->valid)
            continue;

        if ((rule->dir == dir) && (rule->prio == prio) && (rule->chainId == chainId))
        {
            if (!strcasecmp(rule->devName, devName))
            {
                EponSdkDebug("find mcast rule %d \n", i);
                return i;
            }
        }
    }

    return -1;
}

static void VlanTcMcastSaveRule(U16 ruleIdx, const char *devName, vlan_direction_t dir, U32 prio,
                                U16 chainId, S16 prevIdx)
{
    vlan_tc_mcast_rule_data *rule = NULL;

    EponSdkDebug("%s: ruleIdx %d, devName %s, dir %d, prio %d, chainId %d, prevIdx %d\n",
                 __FUNCTION__, ruleIdx, devName, dir, prio, chainId, prevIdx);

    rule = &gTc_mcast_rule[ruleIdx];
    if (rule->valid)
    {
        rule->used++;
        return;
    }

    rule->dir = dir;
    rule->prio = prio;
    rule->chainId = chainId;
    rule->prevIdx = prevIdx;
    rule->valid = 1;
    cmsUtl_strlcpy(rule->devName, devName, IFNAMSIZ);
}

int EponVlanTcMcastSetVlanDefault(const char *rxIfName, const char *txIfName)
{
    /* Seems unnecessary */
    return 0;
}

int EponVlanTcMcastClrVlanDefault(const char *rxIfName, const char *txIfName)
{
    /* Seems unnecessary */
    return 0;
}

int EponVlanTcMcastSetUpStreamVlanTag(const char *txIfName, const char *rxIfName, U16 vid,
                                      int *pIdx)
{
    /* ethx.m vlan user id set */
    char cmdStr[BUFLEN_256] = {0};
    char mcastTxDev[IFNAMSIZ], mcastRxDev[IFNAMSIZ];
    S16 freeIdx = 0, rulePri = 0;
    int ret = 0;

    EponSdkDebug("%s: txIfName %s, rxIfName %s, vid %d\n", __FUNCTION__, txIfName, rxIfName, vid);

    rulePri = HIGHEST_RULE_PRIO + 2 * vid;
    freeIdx = VlanTcMcastSearchRule(rxIfName, VLAN_DIRECTION_RX, rulePri, MCAST_CHAIN_ID);
    if (freeIdx < 0)
    {
        if ((freeIdx = VlanTcMcastFindFreeRuleIdx()) < 0)
        {
            EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
            return -1;
        }
    }
    else
    {
        EponSdkDebug("duplicate us port rule");
        return 0;
    }

    EponGetEponMcastName(mcastTxDev, txIfName);
    EponGetUniMcastName(mcastRxDev, rxIfName);
    /* epon0.m egress rule */
    snprintf(cmdStr, BUFLEN_256, TC_MCAST_FILTER_INDEV TC_ACTION_PUSHVLAN_PASS, mcastTxDev,
             TC_DIR_KEY(VLAN_DIRECTION_TX), rulePri, mcastRxDev, vid);
    ret = EponRunSystemCommand(cmdStr);

    VlanTcMcastSaveRule(freeIdx, mcastTxDev, VLAN_DIRECTION_TX, rulePri, 0, -1);
    *pIdx = freeIdx;

    return ret;
}

int EponVlanTcMcastClrUpStreamVlanTag(int pIdx)
{
    EponSdkDebug("%s: pIdx %d\n", __FUNCTION__, pIdx);
    if (pIdx < 0 || pIdx >= MAX_TC_MCAST_RULES_NUM)
    {
        EponSdkDebug("%s:%d failed!!!", __FUNCTION__, __LINE__);
        return -1;
    }

    VlanTcMcastDelRule(pIdx);

    return 0;
}

int EponVlanTcMcastSetPortVlanRules(const char *rxIfName, const char *txIfName, U16 rxVid,
                                    U16 txVid, vlan_Action_t vlanAct, int *pIdx)
{
    char mcastTxDev[IFNAMSIZ], mcastRxDev[IFNAMSIZ];
    S16 freeIdx0 = 0, freeIdx1 = 0, rulePri = 0;
    U8 rule_set = FALSE;

    EponSdkDebug("%s: rxIfName %s, txIfName %s, rxVid %d, txVid %d vlanAct %d\n", __FUNCTION__,
                 rxIfName, txIfName, rxVid, txVid, vlanAct);

    EponGetEponMcastName(mcastRxDev, rxIfName);
    EponGetUniMcastName(mcastTxDev, txIfName);
    rulePri = HIGHEST_RULE_PRIO + 2 * rxVid;

    freeIdx0 = VlanTcMcastSearchRule(rxIfName, VLAN_DIRECTION_RX, rulePri, MCAST_CHAIN_ID);
    if (freeIdx0 < 0)
    {
        if ((freeIdx0 = VlanTcMcastFindFreeRuleIdx()) < 0)
        {
            EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
            return -1;
        }
    }
    else
    {
        rule_set = TRUE;
        EponSdkDebug("wan rule exists\n");
    }

    freeIdx1 = VlanTcMcastSearchRule(mcastTxDev, VLAN_DIRECTION_TX, rulePri, MCAST_CHAIN_ID);
    if (freeIdx1 < 0)
    {
        if ((freeIdx1 = VlanTcMcastFindFreeRuleIdx()) < 0)
        {
            VlanTcMcastDelRule(freeIdx0);
            EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
            return -1;
        }
    }
    else
    {
        EponSdkError("duplicate port rule\n");
        return 0;
    }

    EponSdkDebug("freeIdx0 %d, freeIdx1 %d\n", freeIdx0, freeIdx1);
    /* epon0 mcast chain ingress rule */
    if ((freeIdx0 >= 0) && (rule_set == FALSE))
    {
        VlanTcMcastDsRxRules(rxIfName, rulePri, mcastRxDev, rxVid);
    }

    if (freeIdx1 >= 0)
    {
        /* ethx.m egress rule */
        VlanTcMcastDsTxRules(vlanAct, mcastTxDev, rulePri, mcastRxDev, rxVid, txVid);
    }

    VlanTcMcastSaveRule(freeIdx0, rxIfName, VLAN_DIRECTION_RX, rulePri, MCAST_CHAIN_ID, -1);
    VlanTcMcastSaveRule(freeIdx1, mcastTxDev, VLAN_DIRECTION_TX, rulePri, 0, freeIdx0);
    *pIdx = freeIdx1;

    return 0;
}

int EponVlanTcMcastClrPortVlanRules(int pIdx)
{
    EponSdkDebug("%s: pIdx %d\n", __FUNCTION__, pIdx);
    if (pIdx < 0 || pIdx >= MAX_TC_MCAST_RULES_NUM)
    {
        EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
        return -1;
    }

    VlanTcMcastDelRule(pIdx);

    return 0;
}

int EponVlanTcMcastSetDsIptvRxRules(const char *rxIfName, const char *rxVlanIfName, U16 vid,
                                    int *pIdx)
{
    S16 freeIdx0 = 0, rulePri;

    EponSdkDebug("%s: rxIfName %s, vid %d\n", __FUNCTION__, rxIfName, vid);

    if ((freeIdx0 = VlanTcMcastFindFreeRuleIdx()) < 0)
    {
        EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
        return -1;
    }

    rulePri = HIGHEST_RULE_PRIO + 2 * vid;
    /* epon0 mcast chain ingress rule */
    VlanTcMcastDsRxRules(rxIfName, rulePri, rxVlanIfName, vid);

    *pIdx = freeIdx0;
    VlanTcMcastSaveRule(freeIdx0, rxIfName, VLAN_DIRECTION_RX, rulePri, MCAST_CHAIN_ID, -1);

    return 0;
}

int EponVlanTcMcastClrDsIptvRxRules(int pIdx)
{
    EponSdkDebug("%s: pIdx %d \n", __FUNCTION__, pIdx);
    if (pIdx < 0 || pIdx >= MAX_TC_MCAST_RULES_NUM)
    {
        EponSdkError("%s:%d failed!!!", __FUNCTION__, __LINE__);
        return -1;
    }

    VlanTcMcastDelRule(pIdx);

    return 0;
}

static int VlanTcMcastClear(const char *dev, int chainId)
{
    char cmd[BUFLEN_256] = {0};
    int ret = 0;

    snprintf(cmd, BUFLEN_256, "tc filter del dev %s ingress chain %d", dev, chainId);
    ret |= EponRunSystemCommand(cmd);

    snprintf(cmd, BUFLEN_256, "tc filter del dev %s egress chain %d", dev, chainId);
    ret |= EponRunSystemCommand(cmd);

    return ret;
}

static int VlanTcMcastCreateVfrwdDev(const char *dev, const char *vfdev)
{
    char cmd[BUFLEN_256] = {0};
    int ret = 0;

    EponSdkDebug("%s enter\n", __FUNCTION__);
    ret = ipCreateVfrwdDev(dev, vfdev);
    ret |= ipSetDevUpDown(vfdev, TRUE);
    snprintf(cmd, BUFLEN_256, "ip link set %s multicast on", vfdev);
    ret |= EponRunSystemCommand(cmd);

    return ret;
}

void CtcMcastTcInterfaceCreate(void)
{
    char mcastDev[IFNAMSIZ] = {0};
    char cmdStr[BUFLEN_256] = {0};
    char bridge[] = "brmsw";
    int i = 0;

    EponSdkDebug("%s enter\n", __FUNCTION__);

    ipCreateBridge(bridge);
    /* create mcast vfrwd device */
    EponGetEponMcastName(mcastDev, EponGetEponRealIfName());
    VlanTcMcastCreateVfrwdDev(EponGetEponRealIfName(), mcastDev);
    snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, mcastDev);
    EponRunSystemCommand(cmdStr);
    snprintf(cmdStr, sizeof(cmdStr) - 1, "brctl addif %s %s", bridge, mcastDev);
    EponRunSystemCommand(cmdStr);

    for (i = 0; i < EponDevUniPortNum; i++)
    {
        /* create mcast vfrwd device */
        EponGetUniMcastName(mcastDev, EponGetUniRealIfName(i));
        VlanTcMcastCreateVfrwdDev(EponGetUniRealIfName(i), mcastDev);

        snprintf(cmdStr, BUFLEN_256, TC_QDISC_CFG_CMD, mcastDev);
        EponRunSystemCommand(cmdStr);
        snprintf(cmdStr, BUFLEN_256, "brctl addif %s %s", bridge, mcastDev);
        EponRunSystemCommand(cmdStr);
    }
}

int CtcTcMcastWanInit(void)
{
    char mcastDev[IFNAMSIZ] = {0};
    char cmdStr[BUFLEN_256] = {0};
    char *ifname = EponGetEponRealIfName();

    EponSdkDebug("%s enter\n", __FUNCTION__);

    /* clear rules */
    VlanTcMcastClear(ifname, MCAST_CHAIN_ID);
    EponGetEponMcastName(mcastDev, ifname);
    VlanTcMcastClear(mcastDev, 0);

    /* redirect to mcast/bcast chain */
    snprintf(cmdStr, BUFLEN_256, TC_MCAST_ADDR_MATCH TC_FILTER_ACT_CHAIN, ifname,
             TC_DIR_KEY(VLAN_DIRECTION_RX), HIGHEST_RULE_PRIO, MCAST_CHAIN_ID);
    EponRunSystemCommand(cmdStr);

    /* skip bcast in wan downstream */
    snprintf(cmdStr, BUFLEN_256, TC_MCAST_CHAIN_MATCH_BCAST TC_ACTION TC_ACTION_PASS, ifname,
             TC_DIR_KEY(VLAN_DIRECTION_RX), HIGHEST_RULE_PRIO, MCAST_CHAIN_ID);
    EponRunSystemCommand(cmdStr);

    return 0;
}

int CtcTcMcastLanInit(void)
{
    char mcastDev[IFNAMSIZ] = {0};
    char cmdStr[BUFLEN_256] = {0};
    int i = 0;

    EponSdkDebug("%s enter\n", __FUNCTION__);
    for (i = 0; i < EponDevUniPortNum; i++)
    {
        char *ifname = EponGetUniRealIfName(i);

        /* clear rules */
        VlanTcMcastClear(ifname, MCAST_CHAIN_ID);
        EponGetUniMcastName(mcastDev, ifname);
        VlanTcMcastClear(mcastDev, 0);

        /* redirect to mcast chain */
        snprintf(cmdStr, BUFLEN_256, TC_IPV4_MCAST_ADDR_MATCH TC_FILTER_ACT_CHAIN, ifname,
                 TC_DIR_KEY(VLAN_DIRECTION_RX), HIGHEST_RULE_PRIO, MCAST_CHAIN_ID);
        EponRunSystemCommand(cmdStr);

        snprintf(cmdStr, BUFLEN_256, TC_IPV6_MCAST_ADDR_MATCH TC_FILTER_ACT_CHAIN, ifname,
                 TC_DIR_KEY(VLAN_DIRECTION_RX), HIGHEST_RULE_PRIO, MCAST_CHAIN_ID);
        EponRunSystemCommand(cmdStr);

        /* accept management protocols */
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 10, TC_MCAST_MACTH_VLAN_IGMP);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 20, TC_MCAST_MATCH_VLAN_MLDV2);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO+30, TC_MCAST_MATCH_VLAN_MLDV1_REPORT);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 40, TC_MCAST_MATCH_VLAN_MLDV1_DONE);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 50, TC_MCAST_MACTH_IGMP);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 60, TC_MCAST_MATCH_MLDV2);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 70, TC_MCAST_MATCH_MLDV1_REPORT);
        VlanTcMcastUniProtoRedirect(ifname, HIGHEST_RULE_PRIO + 80, TC_MCAST_MATCH_MLDV1_DONE);

        snprintf(cmdStr, BUFLEN_256, TC_MCAST_FILTER_INDEV TC_ACTION TC_ACTION_PASS, mcastDev,
                 TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO - 2, ifname);
        EponRunSystemCommand(cmdStr);
        snprintf(cmdStr, BUFLEN_256, TC_FILTER_DROP_ALL, mcastDev,
                TC_DIR_KEY(VLAN_DIRECTION_TX), LOWEST_RULE_PRIO);
        EponRunSystemCommand(cmdStr);
    }

    return 0;
}

int EponDpoeTcCreateEapolRule()
{
    U8 mac[6] = {0};
    char cmdStr[BUFLEN_256] = {0};

    if (eponStack_CtlGetOltOamMacAddr(mac) != 0)
    {
        EponSdkNotice("OAM: Failed to get OLT MAC addr for tc filter\n");
    }

    /* Filter 802.1X (EAPOL) with OLT MAC and redirect to oam */
    snprintf(cmdStr, sizeof(cmdStr),
        "tc filter add dev %s ingress protocol 0x888e pref %u u32 "
        "match u32 0x%02x%02x%02x%02x 0xffffffff at -8 "
        "match u32 0x%02x%02x0000 0xffff0000 at -4 "
        "action mirred ingress redirect dev oam",
        EponGetEponRealIfName(), EAPOL_RULE_ID,
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    EponRunSystemCommand(cmdStr);

    return 0;
}

int EponDpoeTcDeleteEapolRule()
{
    char cmdStr[BUFLEN_256] = {0};

    /* Delete the rule to filter 802.1X (EAPOL) with OLT MAC and redirect to oam */
    snprintf(cmdStr, sizeof(cmdStr),
        "tc filter del dev %s ingress protocol 0x888e pref %u 2>/dev/null || true",
        EponGetEponRealIfName(), EAPOL_RULE_ID);
    EponRunSystemCommand(cmdStr);

    return 0;
}

/* End of file VlanUitl_tc.c */
