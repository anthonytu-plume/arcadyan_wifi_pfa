/*
<:copyright-BRCM:2002-2003:proprietary:epon

   Copyright (c) 2002-2003 Broadcom 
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
:>*/
////////////////////////////////////////////////////////////////////////////////
/// \file Mcast.c
/// \brief multicast control module
///
////////////////////////////////////////////////////////////////////////////////
#include "Mcast.h"
#include "CmsWrapper.h"
#include "VlanUtil_defs.h"

static U32 defRuleInstalled[MAX_UNI_PORTS] = {0};
static McastConfig gMcastConfig;
static int gMcastResourceInited = 0;

#ifdef MCAST_DEBUG
static void McastDumpPortConfig(U16 port)
{
    int i;

    if (!gMcastResourceInited)
        return;

    if (port >= EponDevUniPortNum)
        return;

    EponSdkPrint("    port %d config:\n", port);
    EponSdkPrint("        max groups: %d; \n", gMcastConfig.mcastPortCfg[port].maxGroups);
    EponSdkPrint("        num vids: %d\n", gMcastConfig.mcastPortCfg[port].numVids);
    EponSdkPrint("            ");
    for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVids; i++)
        EponSdkPrint("%d ", gMcastConfig.mcastPortCfg[port].vids[i]);
    EponSdkPrint("\n");
    EponSdkPrint("        tag oper mode: %s\n", (gMcastConfig.mcastPortCfg[port].tagStripped == 0)? "keep" : 
                        ((gMcastConfig.mcastPortCfg[port].tagStripped == 1)? "detag" : "translate"));
    EponSdkPrint("        nbr vlan switches: %d\n", gMcastConfig.mcastPortCfg[port].numVlanSwitches);
    for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVlanSwitches; i++)
    {
        EponSdkPrint("            mcast vlan: %d; user vlan: %d\n",
                     gMcastConfig.mcastPortCfg[port].entry[i].mcastVlan,
                     gMcastConfig.mcastPortCfg[port].entry[i].userVlan);
    }
}
static void McastDumpIptvEntries(U16 num)
{
    U16 i;
    for (i = 0; i < num; i++)
    {
        EponSdkPrint("        user id: %d vlantag: %d identifier: %d\n",
                     gMcastConfig.fdbEntry[i].userId, gMcastConfig.fdbEntry[i].vlanTag,
                     gMcastConfig.fdbEntry[i].identifier);
    }
}

static char *mcastCtltype[] =
{
    "GDA MAC Only",
    "GDA MAC + VLAN",
    "GDA MAC + Source IPv4",
    "Group IPv4 + VLAN",    
    "Group IPv6 + VLAN",
    "GDA MAC + Source IPv6",
};

static char *mcastIptvLookupMethod[] =
{
    "GDA MAC Only",
    "GDA MAC + VLAN",
    "Group IP",
    "Group IP  + Srouce IP",
    "Group IP  + Srouce IP + VLAN",
};

/* 
   Dump internal data of gMcastConfig
   port: 0xFF, for all ports
   0~3 (max port): only dump info of one port
*/
void McastDumpConfigInfo(U8 port)
{
    U16 i = 0;

    EponSdkPrint("    dump mcast config info  \n");
    EponSdkPrint("    mcast mode: %s mode\n", 
                gMcastConfig.mcastMode == OamCtcMcastHostMode? "host controllable" : "igmp snooping");
    if (port != 0xFF)
    {
        McastDumpPortConfig(port);
    }
    else
    {
        for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
        {
            McastDumpPortConfig(i);
        }
    }

    EponSdkPrint("    multicast control type: %s\n", mcastCtltype[gMcastConfig.ctrlType]);
    EponSdkPrint("    nbr iptv entries: %d\n", gMcastConfig.numEntries);
    McastDumpIptvEntries(gMcastConfig.numEntries);
}
#endif

static int McastFindMcastVidInVlanSwitches(U16 port, VlanTag tag, U16 *foundIndex)
{
    U16 i = 0;
    U16 vid = 0;

    for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVlanSwitches; i++)
    {
        vid = GET_VID(gMcastConfig.mcastPortCfg[port].entry[i].mcastVlan);
        if (vid == GET_VID(tag))
        {
            *foundIndex = i;
            return 1;
        }
    }

    return 0;
}

static int McastFindFdbEntryFreeIndex(U16 *index)
{
    if (gMcastConfig.numEntries >= MAX_MCAST_FDB_ENTRIES)
    {
        return -1;
    }

    *index = gMcastConfig.numEntries;

    return 0;
}

static void McastVlanDefaultClear(U16 port)
{
    if (defRuleInstalled[port] != 0)
    {
        EponVlanMcastClrVlanDefault(EponGetEponRealIfName(), EponGetUniRealIfName(port));
        defRuleInstalled[port] = 0;
    }
}

static void McastSaveVlanRule(vlan_rule_record *pRule, int idx)
{
    pRule->valid = 1;
    pRule->idx = idx;
}

static void McastDeleteVlanRule(vlan_rule_record *pRule, int *pIdx)
{
    if (pRule->valid)
        *pIdx = pRule->idx;
    else
        *pIdx = -1;

    pRule->valid = 0;
    pRule->idx = -1;
}

//just remove iptv entries belonging to this port temporarily
static int McastDelFdbEntriesOnPort(U16 port)
{
    int ret = 0;
    U16 i = 0;

    for (i = 0; i < gMcastConfig.numEntries; i++)
    {
        if ((gMcastConfig.fdbEntry[i].userId == port) 
                && (gMcastConfig.fdbEntry[i].identifier != 0))
        {
            ret = McastAddOrRemoveFdbEntry(&(gMcastConfig.fdbEntry[i]), &i, McastFdbOpDel);
            if (ret)
            {
                EponSdkError("Failed to remove iptv entry %d\n", i);
                return ret;
            }

            gMcastConfig.fdbEntry[i].identifier = 0;
        }
    }

    return 0;
}

//remove all iptv entries.
int McastClearFdbEntries(void)
{
    int ret = 0;
    U16 i = 0;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    for (i = 0; i < gMcastConfig.numEntries; i++)
    {
        ret = McastAddOrRemoveFdbEntry(&(gMcastConfig.fdbEntry[i]), &i, McastFdbOpDel);
        if (ret)
        {
            EponSdkError("Failed to remove iptv entry %d\n", i);
            return ret;
        }

        gMcastConfig.fdbEntry[i].identifier = 0;
    }

    gMcastConfig.numEntries = 0;

    return 0;
}

/*check whether the entry of this vid is in the mcastPortCfg array
    or not
*/
static int McastFindVidOnPort(U16 port, U16 tag, U16 *foundIndex)
{
    U16 i = 0;
    U16 vid = 0;

    if (port != EPON_PORT_NUM)
    {
        for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVids; i++)
        {
            vid = GET_VID(gMcastConfig.mcastPortCfg[port].vids[i]);
            if (vid == GET_VID(tag))
            {
                *foundIndex = i;
                return 1;
            }
        }
    }
    else
    {
        for (i = 0; i < gMcastConfig.dsMcastIptvRxRules.numVids; i++)
        {
            vid = GET_VID(gMcastConfig.dsMcastIptvRxRules.vids[i]);
            if (vid == GET_VID(tag))
            {
                *foundIndex = i;
                return 1;
            }
        }
    }
    return 0;
}

/*for upstream IGMP/MLD control packet, push vlan tag with     
    vid = port number + 1;
*/
int McastSetUpStreamVlanTag(void)
{
    U16 i = 0;
    int ret = 0;
    vlan_rule_record *pRule;
    int ruleIdx = 0;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        if (EponVlanMcastSetUpStreamVlanTag(EponGetEponRealIfName(), EponGetUniRealIfName(i),
                                            McastPortToUserVid(i), &ruleIdx) < 0)
        {
            EponSdkError("Could not set mcast vlan us rule for lan - %s\r\n",
                         EponGetUniRealIfName(i));
            ret = -1;
        }

        pRule = &gMcastConfig.usMcastTagRules[i];
        McastSaveVlanRule(pRule, ruleIdx);
    }

    return ret;
}

int McastCheckFdbEntry(U8 ctltype, U8 *pEntry)
{
    int ret = 0;

    if (!pEntry)
    {
        return -1;
    }

    switch (ctltype)
    {
        case McastGrpDaMacOnly:
        case McastGrpDaMacVid:
        {
            mcastEntry_1 *entry = (mcastEntry_1 *)pEntry;
            if (entry->da.u8[0] == 0x01)
                ret = 0; // IPv4
            else if ((entry->da.u8[0] == 0x33) && (entry->da.u8[1] == 0x33))
                ret = 0; // IPv6
            else
                ret = -1;
            break;
        }
        case McastGrpDaIpv4Vid:
        {
            mcastEntry_3 *entry = (mcastEntry_3 *)pEntry;
            ret = ((entry->groupIp[2] & 0xF0) == 0xE0) ? 0 : -1;
            break;
        }
        case McastGrpDaIpv6Vid:
        {
            mcastEntry_4 *entry = (mcastEntry_4 *)pEntry;
            ret = (entry->groupIp[0] == 0xFF) ? 0 : -1;
            break;
        }
        case McastGrpDaIpv4:
        case McastGrpDaSaIpv4:
        case McastGrpDaSaIpv4Vid:
        {
            mcastEntry_6 *entry = (mcastEntry_6 *)pEntry;
            ret = ((entry->groupIp[12] & 0xF0) == 0xE0) ? 0 : -1;
            break;
        }
        case McastGrpDaIpv6:
        case McastGrpDaSaIpv6:
        case McastGrpDaSaIpv6Vid:
        {
            mcastEntry_6 *entry = (mcastEntry_6 *)pEntry;
            ret = (entry->groupIp[0] == 0xFF) ? 0 : -1;
            break;
        }
        case McastGrpDaMacSaIpv6:
        default:
        {
            ret = -1;
            break;
        }
    }

    return ret;
}

U8 McastFdbEntrySizeGet(U8 ctrlType)
{
    U8 size = 0;

    switch (ctrlType)
    {
        case McastGrpDaMacOnly:
        case McastGrpDaMacVid:
        {
            size = sizeof(mcastEntry_1);
            break;
        }
        case McastGrpDaMacSaIpv4:
        {
            size = sizeof(mcastEntry_2);
            break;
        }
        case McastGrpDaIpv4Vid:
        {
            size = sizeof(mcastEntry_3);
            break;
        }
        case McastGrpDaIpv6Vid:
        {
            size = sizeof(mcastEntry_4);
            break;
        }
        case McastGrpDaMacSaIpv6:
        {
            size = sizeof(mcastEntry_5);
            break;
        }
        case McastGrpDaSaIpv4Vid:
        case McastGrpDaSaIpv6Vid:
        {
            size = sizeof(mcastEntry_6);
            break;
        }
        default:
        {
            size = 0xFF;
            break;
        }
    }

    return size;
}

int McastConfigClear(void)
{
    U16 i = 0;
    U16 j = 0;
    int ruleIdx = -1;
    vlan_rule_record *pRule = NULL;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        gMcastConfig.mcastPortCfg[i].maxGroups = MAX_GROUPS_DEF_VALUE;
        gMcastConfig.mcastPortCfg[i].numVlanSwitches = 0;
        gMcastConfig.mcastPortCfg[i].tagStripped = McastVlanActNone;

        for (j = 0; j < gMcastConfig.mcastPortCfg[i].numVids; j++)
        {
            ruleIdx = -1;
            pRule = &gMcastConfig.mcastPortCfg[i].vidRules[j];
            McastDeleteVlanRule(pRule, &ruleIdx);
            EponVlanMcastClrPortVlanRules(ruleIdx);
        }
        gMcastConfig.mcastPortCfg[i].numVids = 0;
    }

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        ruleIdx = -1;
        pRule = &gMcastConfig.usMcastTagRules[i];
        McastDeleteVlanRule(pRule, &ruleIdx);
        EponVlanMcastClrUpStreamVlanTag(ruleIdx);
    }

    McastClearFdbEntries();

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        McastVlanDefaultClear(i);
    }

    gMcastConfig.ctrlType = McastGrpTypeInvalid;

    return 0;
}

BOOL McastSetMaxGroupsPortList(void)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    CmsRet ret = CMSRET_SUCCESS;
    U16 port = 0;
    U16 totalLen = 0;
    char buf[64] = {0};
    char tmpStr[MAX_MC_GROUP_PORT_LIST_STR_LEN] = {0};

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return FALSE;
    }

    for (port = 0; port < UniCfgDbGetActivePortCount(); port++)
    {
        memset(buf, 0, sizeof(buf));
        if (gMcastConfig.mcastPortCfg[port].maxGroups != 0)
        {
            sprintf(buf, "%s %d,", EponGetUniRealIfName(port),
                    gMcastConfig.mcastPortCfg[port].maxGroups);
            totalLen = strlen(buf) + strlen(tmpStr);

            if (totalLen < MAX_MC_GROUP_PORT_LIST_STR_LEN)
            {
                strcat(tmpStr, buf);
            }
        }
    }
    ret = dmWrapperSetMcastMaxGroupsPortList(tmpStr);

    return (ret == CMSRET_SUCCESS);
#else
    return TRUE;
#endif
}

int McastConvertControlType(int ctlType)
{
    int lookUpMethod;

    switch (ctlType)
    {
        case McastGrpDaMacOnly:
        {
            lookUpMethod = iptv_lookup_method_mac;
            break;
        }
        case McastGrpDaMacVid:
        {
            lookUpMethod = iptv_lookup_method_mac_vid;
            break;
        }
        case McastGrpDaIpv4:
        case McastGrpDaIpv6:
        {
            lookUpMethod = iptv_lookup_method_group_ip;
            break;
        }
        case McastGrpDaSaIpv4:
        case McastGrpDaSaIpv6:
        {
            lookUpMethod = iptv_lookup_method_group_ip_src_ip;
            break;
        }
        case McastGrpDaIpv4Vid:
        case McastGrpDaIpv6Vid:
        case McastGrpDaSaIpv4Vid:
        case McastGrpDaSaIpv6Vid:
        {
            lookUpMethod = iptv_lookup_method_group_ip_src_ip_vid;
            break;
        }
        default:
        {
            lookUpMethod = INVALID_VALUE_32;
            break;
        }
    }

    return lookUpMethod;
}

int McastHandleVlanRule(U16 port, U16 vlanTag, U8 shouldRemove)
{
    int ret = 0;
    U8 vlanOp = 0;
    U16 vlanId = 0;
    U16 i = 0;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return -1;
    }

    if (shouldRemove)
    {
        for (i = 0; i < gMcastConfig.numEntries; i++)
        {
            if ((port == gMcastConfig.fdbEntry[i].userId) &&
                (vlanTag == gMcastConfig.fdbEntry[i].vlanTag) &&
                (0 != gMcastConfig.fdbEntry[i].identifier))
            {
                return ret;
            }
        }

        vlanOp = McastVlanOpDel;
    }
    else
    {
        vlanOp = McastVlanOpAdd;
    }

    vlanId = OAM_NTOHS(vlanTag);
    ret = McastVlanTagSet(port, 1, &vlanId, vlanOp);
    if (ret != 0)
    {
        EponSdkError("Could not configure a new vlan rule\n");
        return ret;
    }

    McastVlanDefaultUpdate(port);

    return ret;
}

static int McastDeleteIptvByLeave(U16 index)
{
    U8 shouldRemove = 1;
    int ret = 0;
    U16 vlanTag = gMcastConfig.fdbEntry[index].vlanTag;

    ret = McastAddOrRemoveFdbEntry(&(gMcastConfig.fdbEntry[index]), &index, McastFdbOpDel);
    if (ret == CMSRET_SUCCESS)
    {
        McastAddOrRemoveConfig(&(gMcastConfig.fdbEntry[index]), index, McastFdbOpDel);

        if (vlanTag != 0)
        {
            McastHandleVlanRule(gMcastConfig.fdbEntry[index].userId, vlanTag, shouldRemove);
        }
    }

    return ret;
}

int McastUpdateIptvByLeave(int type, int rxDevIndex, struct in6_addr *grpIp)
{
    int lookUpMethod = 0;
    int port = 0;
    int i = 0;
    U16 idxEntries = 0;
    char ifName[IF_NAME_SIZE];
    char *subIf = NULL;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return CMSRET_INTERNAL_ERROR;
    }

    if (gMcastConfig.numEntries == 0)
    {
        return CMSRET_SUCCESS;
    }

    memset(ifName, 0, IF_NAME_SIZE);
    if (NULL == if_indextoname(rxDevIndex, ifName))
    {
        EponSdkError("Could not get ifname\n");
        return CMSRET_INTERNAL_ERROR;
    }

    /* Only keep the root device name */
    subIf = strchr(ifName, '.');
    if (subIf)
        *subIf = 0;

    /* Find out the interface oam index */
    for (i = 0; i < EponDevUniPortNum; i++)
    {
        if (strcmp(EponGetUniRealIfName(i), ifName) == 0)
            break;
    }

    if (i < EponDevUniPortNum)
    {
        port = i;
    }
    else
    {
        EponSdkError("Could not find interface %s in UNI ports list\n", ifName);
        return CMSRET_INTERNAL_ERROR;
    }

    idxEntries = gMcastConfig.numEntries - 1;

    lookUpMethod = McastLookUpMethodGet();

    switch (lookUpMethod)
    {
        case iptv_lookup_method_mac:
        case iptv_lookup_method_mac_vid:
        {
            for (i = idxEntries; i >= 0; i--)
            {
                if ((gMcastConfig.fdbEntry[i].userId == port) &&
                    ((gMcastConfig.fdbEntry[i].da.lowHi.low & OAM_HTONL(0x7fffff)) ==
                     (grpIp->s6_addr32[3] & OAM_HTONL(0x7fffff))))
                {
                    McastDeleteIptvByLeave(i);
                }
            }

            break;
        }
        case iptv_lookup_method_group_ip:
        case iptv_lookup_method_group_ip_src_ip:
        case iptv_lookup_method_group_ip_src_ip_vid:
        {
            if (type == BCM_MCAST_MSG_IGMP_PKT)
            {
                for (i = idxEntries; i >= 0; i--)
                {
                    if ((gMcastConfig.fdbEntry[i].userId == port) &&
                        (memcmp(&gMcastConfig.fdbEntry[i].groupIp.ipv4Addr[2], &grpIp->s6_addr32[3],
                                sizeof(grpIp->s6_addr32[3])) == 0))
                    {
                        McastDeleteIptvByLeave(i);
                    }
                }
            }
            else
            {
                for (i = idxEntries; i >= 0; i--)
                {
                    if ((gMcastConfig.fdbEntry[i].userId == port) &&
                        (memcmp(gMcastConfig.fdbEntry[i].groupIp.ipv6Addr, grpIp,
                                sizeof(struct in6_addr)) == 0))
                    {
                        McastDeleteIptvByLeave(i);
                    }
                }
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return CMSRET_SUCCESS;
}

int McastVlanTagSet(U16 port, U8 vidNum, const U16 *pVid, U8 vlanOp)
{
    U16 i = 0;
    U16 curIndex = 0;
    U16 index = 0;
    U16 foundIndex = 0;
    U16 tag = 0;
    int ruleIdx = -1;
    vlan_Action_t vlanAct = VLAN_ACTION_NONE;

    char realDevName[IFNAMESIZ] = {0};
    vlan_rule_record *pRule = NULL;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return 0;
    }

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return -1;
    }

    EponSdkNotice("port: %d, vidNum: %d; op:%d; strip mode: %d\n", port, vidNum, vlanOp,
                  gMcastConfig.mcastPortCfg[port].tagStripped);

    snprintf(realDevName, sizeof(realDevName), "%s", EponGetUniRealIfName(port));

    EponSdkNotice("num vids: %d\n", vidNum);
    switch (vlanOp)
    {
        case McastVlanOpAdd:
        {
            if ((vidNum + gMcastConfig.mcastPortCfg[port].numVids) > MAX_MCASTS_PER_PORT) //only have 32 slots
            {
                return -1;
            }
            for (i = 0; i < vidNum; i++)
            {
                /*
                for vid that is added for this port, setup vlan rule. 
                and multicast tag operation mode need to be considered
                as well
                */
                ruleIdx = -1;
                if (McastFindVidOnPort(port, OAM_NTOHS(pVid[i]), &foundIndex) == 0)
                {
                    curIndex = gMcastConfig.mcastPortCfg[port].numVids;

                    if (gMcastConfig.mcastPortCfg[port].tagStripped == McastVlanActTrans)
                    {
                        if (McastFindMcastVidInVlanSwitches(port, OAM_NTOHS(pVid[i]), &index))
                        {
                            tag = GET_VID(gMcastConfig.mcastPortCfg[port].entry[index].userVlan);
                            vlanAct = VLAN_ACTION_PUSH;
                        }
                    }
                    else if (gMcastConfig.mcastPortCfg[port].tagStripped == McastVlanActDel)
                    {
                        vlanAct = VLAN_ACTION_POP;
                    }

                    EponVlanMcastSetPortVlanRules(EponGetEponRealIfName(), realDevName,
                                                  GET_VID(OAM_NTOHS(pVid[i])), tag, vlanAct,
                                                  &ruleIdx);
                    pRule = &gMcastConfig.mcastPortCfg[port].vidRules[curIndex];
                    McastSaveVlanRule(pRule, ruleIdx);

                    gMcastConfig.mcastPortCfg[port].vids[curIndex] = OAM_NTOHS(pVid[i]);
                    gMcastConfig.mcastPortCfg[port].numVids++;
                }
            }
            break;
        }
        case McastVlanOpDel:
        {
            for (i = 0; i < vidNum; i++)
            {
                if (McastFindVidOnPort(port, OAM_NTOHS(pVid[i]), &foundIndex))
                {
                    ruleIdx = -1;
                    pRule = &gMcastConfig.mcastPortCfg[port].vidRules[foundIndex];
                    McastDeleteVlanRule(pRule, &ruleIdx);
                    EponVlanMcastClrPortVlanRules(ruleIdx);

                    curIndex = gMcastConfig.mcastPortCfg[port].numVids - 1;
                    gMcastConfig.mcastPortCfg[port].vids[foundIndex] =
                            gMcastConfig.mcastPortCfg[port].vids[curIndex];
                    memcpy(&gMcastConfig.mcastPortCfg[port].vidRules[foundIndex],
                           &gMcastConfig.mcastPortCfg[port].vidRules[curIndex],
                           sizeof(vlan_rule_record));
                    gMcastConfig.mcastPortCfg[port].numVids--;
                }
            }
            break;
        }
        case McastVlanOpClr:
        {
            if (gMcastConfig.mcastPortCfg[port].numVids > 0)
            {
                for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVids; i++)
                {
                    int ruleIdx = -1;
                    pRule = &gMcastConfig.mcastPortCfg[port].vidRules[i];
                    McastDeleteVlanRule(pRule, &ruleIdx);
                    EponVlanMcastClrPortVlanRules(ruleIdx);
                }
            }
            gMcastConfig.mcastPortCfg[port].numVids = 0;
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

void McastUpdateIptvRxVlan(U16 vlanTag, McastVlanOp vlanOpt)
{
    U16 i = 0;
    U16 foundIndex = 0;
    U16 curMaxIndex = 0;
    vlan_rule_record *pRule;
    int ruleIdx = -1;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (vlanOpt == McastVlanOpDel)
    {
        for (i = 0; i <= gMcastConfig.numEntries; i++)
        {
            if ((GET_VID(vlanTag) == GET_VID(gMcastConfig.fdbEntry[i].vlanTag)) &&
                (0 != gMcastConfig.fdbEntry[i].identifier))
            {
                return;
            }
        }

        if (McastFindVidOnPort(EPON_PORT_NUM, vlanTag, &foundIndex))
        {
            ruleIdx = -1;
            pRule = &gMcastConfig.dsMcastIptvRxRules.vidRules[foundIndex];
            McastDeleteVlanRule(pRule, &ruleIdx);
            EponVlanMcastClrDsIptvRxRules(ruleIdx);
            curMaxIndex = gMcastConfig.dsMcastIptvRxRules.numVids - 1;
            gMcastConfig.dsMcastIptvRxRules.vids[foundIndex] =
                        gMcastConfig.dsMcastIptvRxRules.vids[curMaxIndex];

            memcpy(&gMcastConfig.dsMcastIptvRxRules.vidRules[foundIndex],
                   &gMcastConfig.dsMcastIptvRxRules.vidRules[curMaxIndex],
                   sizeof(vlan_rule_record));

            gMcastConfig.dsMcastIptvRxRules.numVids--;
        }
    }
    else
    {
        if (!McastFindVidOnPort(EPON_PORT_NUM, vlanTag, &foundIndex))
        {
            ruleIdx = -1;
            curMaxIndex = gMcastConfig.dsMcastIptvRxRules.numVids;

            EponVlanMcastSetDsIptvRxRules(EponGetEponRealIfName(), eponVlanIfname,
                                          (vlanTag != MCAST_BLOG_ANY_VID) ? vlanTag : MCAST_ANY_VID,
                                          &ruleIdx);

            pRule = &gMcastConfig.dsMcastIptvRxRules.vidRules[curMaxIndex];
            McastSaveVlanRule(pRule, ruleIdx);

            gMcastConfig.dsMcastIptvRxRules.vids[curMaxIndex] = GET_VID(vlanTag);
            gMcastConfig.dsMcastIptvRxRules.numVids++;
        }
    }

    return;
}

void McastVlanDefaultUpdate(U16 port)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return;
    }

    if ((gMcastConfig.mcastPortCfg[port].numVids == 0) && (defRuleInstalled[port] == 0))
    {
        // Need to install the default rules
        EponVlanMcastSetVlanDefault(EponGetEponRealIfName(), EponGetUniRealIfName(port));
        defRuleInstalled[port] = 1;
    }
    else if ((gMcastConfig.mcastPortCfg[port].numVids != 0) && (defRuleInstalled[port] == 1))
    {
        EponVlanMcastClrVlanDefault(EponGetEponRealIfName(), EponGetUniRealIfName(port));
        defRuleInstalled[port] = 0;
    }
}

static int McastUpdateSnoopRule(U8 ipVer,
                                struct in6_addr *grpIp,
                                struct in6_addr *srcIp,
                                t_BCM_MCAST_PKT_INFO *pktInfo,
                                int  filterMode)
{
    int ret = CMSRET_SUCCESS;
    char mcastDevName[IF_NAME_SIZE] = {0};
    t_BCM_MCAST_WAN_INFO_ARRAY wanInfo;

    memset(&wanInfo, 0, sizeof(wanInfo));
    EponGetEponMcastName(&mcastDevName[0], EponGetEponRealIfName());
    wanInfo[0].ifi = if_nametoindex(mcastDevName);
    wanInfo[0].if_ops = BCM_MCAST_IF_BRIDGED;
    wanInfo[0].mcast_vlan = pktInfo->tci;

    EponSdkDebug("fdbOp(%d),parent_ifi(%d),to_acceldev_ifi(%d),portifi(%d),vid(%d),grpaddr(%x),"
                 "srcaddr(%x),ipv4rep(%x),ipv6rep(%x)\n",
                 filterMode, pktInfo->parent_ifi, pktInfo->to_acceldev_ifi, pktInfo->rxdev_ifi,
                 pktInfo->tci, grpIp->s6_addr32[3], srcIp->s6_addr32[3], pktInfo->ipv4rep.s_addr,
                 pktInfo->ipv6rep.s6_addr16[3]);

    if (ipVer == IpFamilyIpV4)
    {
        ret = bcm_mcast_api_update_igmp_snoop(-1, 
                                            pktInfo->parent_ifi,
                                            pktInfo->rxdev_ifi,
                                            pktInfo->to_acceldev_ifi,
                                            0,//tci
                                            pktInfo->lanppp,
                                            (struct in_addr*)&grpIp->s6_addr32[3],
                                            (struct in_addr*)&grpIp->s6_addr32[3], 
                                            (struct in_addr*)&srcIp->s6_addr32[3],
                                            (struct in_addr*)&pktInfo->ipv4rep,
                                            (UINT8 *)pktInfo->repMac,
                                            0,
                                            filterMode,
                                            &wanInfo,
                                            -1,
                                            0);
    }
    else
    {
        ret = bcm_mcast_api_update_mld_snoop(-1,
                                       pktInfo->parent_ifi,
                                       pktInfo->rxdev_ifi,
                                       pktInfo->to_acceldev_ifi,
                                       0,//tci
                                       pktInfo->lanppp,
                                       (const struct in6_addr *)grpIp,
                                       (const struct in6_addr *)srcIp,
                                       (const struct in6_addr *)&pktInfo->ipv6rep,
                                       (UINT8 *)pktInfo->repMac,
                                       0,
                                       filterMode,
                                       &wanInfo);
    }

    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Error while setting mcast update info. ret = %d\n", ret);
        return ret;
    }
    return ret;
}

void McastAddOrRemoveConfig(IptvEntry *pEntry, U16 index, McastFdbOp fdbOp)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (fdbOp == McastFdbOpAdd)
    {
        memcpy(&gMcastConfig.fdbEntry[gMcastConfig.numEntries], pEntry, sizeof(IptvEntry));
        gMcastConfig.fdbEntry[gMcastConfig.numEntries].identifier =
                gMcastConfig.globalIdentifier + 1;
        gMcastConfig.numEntries++;
        gMcastConfig.globalIdentifier++;

        if (gMcastConfig.globalIdentifier >= 0x00FFFFFE) //only use 24 bits
        {
            gMcastConfig.globalIdentifier = 0;
        }
    }
    else
    {
        if (index < (gMcastConfig.numEntries - 1))
        {
            memcpy(&gMcastConfig.fdbEntry[index],
                   &gMcastConfig.fdbEntry[gMcastConfig.numEntries - 1], sizeof(IptvEntry));
        }

        gMcastConfig.fdbEntry[gMcastConfig.numEntries - 1].identifier = 0;
        gMcastConfig.numEntries--;
    }

    return;
}

static int McastParseGroupInfo(IptvEntry *pEntry, U16 *grpVid, struct in6_addr *grpIp,
                               struct in6_addr *srcIp)
{
    int ret = 0;
    MacAddr tmpDaMac;
    memset(grpIp, 0, sizeof(struct in6_addr));
    memset(srcIp, 0, sizeof(struct in6_addr));

    switch (pEntry->fdbType)
    {
        case McastGrpDaMacOnly:
        case McastGrpDaMacVid:
        {
            memcpy(tmpDaMac.mac, pEntry->da.mac, sizeof(MacAddr));

            if (pEntry->ipFamily == IpFamilyIpV4)
            {
                tmpDaMac.mac[2] = 0; //ipv4 L2 mcast identifier of pktrunner
            }

            memcpy(&grpIp->s6_addr32[3], &tmpDaMac.lowHi.low, sizeof(struct in_addr));

            if (pEntry->fdbType == McastGrpDaMacVid)
                *grpVid = pEntry->vlanTag;

            break;
        }
        case McastGrpDaIpv4:
        case McastGrpDaIpv4Vid:
        {
            memcpy(&grpIp->s6_addr32[3], &pEntry->groupIp.ipv4Addr[2], sizeof(struct in_addr));

            if (pEntry->fdbType == McastGrpDaIpv4Vid)
                *grpVid = pEntry->vlanTag;

            break;
        }
        case McastGrpDaIpv6:
        case McastGrpDaIpv6Vid:
        {
            memcpy(grpIp, pEntry->groupIp.ipv6Addr, sizeof(struct in6_addr));

            if (pEntry->fdbType == McastGrpDaIpv6Vid)
                *grpVid = pEntry->vlanTag;

            break;
        }
        case McastGrpDaSaIpv4:
        case McastGrpDaSaIpv4Vid:
        {
            memcpy(&grpIp->s6_addr32[3], &pEntry->groupIp.ipv4Addr[2], sizeof(struct in_addr));
            memcpy(&srcIp->s6_addr32[3], &pEntry->sourceIp.ipv4Addr[2], sizeof(struct in_addr));

            if (pEntry->fdbType == McastGrpDaSaIpv4Vid)
                *grpVid = pEntry->vlanTag;

            break;
        }
        case McastGrpDaSaIpv6:
        case McastGrpDaSaIpv6Vid:
        {
            memcpy(grpIp, pEntry->groupIp.ipv6Addr, sizeof(struct in6_addr));
            memcpy(srcIp, pEntry->sourceIp.ipv6Addr, sizeof(struct in6_addr));

            if (pEntry->fdbType == McastGrpDaSaIpv6Vid)
                *grpVid = pEntry->vlanTag;

            break;
        }
        default:
        {
            EponSdkError("ctrType %d is not supported\n", pEntry->fdbType);
            ret = -1;
        }
    }

    return ret;
}

/*
Create virtual pktInfo based on the unique fdbIndex.
This virtual pktInfo will be used by bcmmcast module to 
create SW mcast FDB under /proc/net/igmp_snooping
*/
static void McastParseDevPktInfo(IptvEntry *pEntry, U32 identifier, U16 grpVid,
                                 t_BCM_MCAST_PKT_INFO *pktInfo)
{
    char ifname[IF_NAME_SIZE];
    char realDevName[IF_NAME_SIZE];
    U8 ipAddr[4];

    sprintf(realDevName, "%s", EponDevGetIfName(pEntry->userId + 1));
    EponGetUniMcastName(ifname, realDevName);
    memset(pktInfo, 0, sizeof(t_BCM_MCAST_PKT_INFO));

    pktInfo->rxdev_ifi = if_nametoindex(ifname);
    pktInfo->to_acceldev_ifi = if_nametoindex(realDevName);
    pktInfo->parent_ifi = br_util_get_bridge_ifindex_from_lower_ifname(ifname);
    pktInfo->tci = grpVid;

    pktInfo->repMac[0] = 0x00;
    pktInfo->repMac[1] = 0x18;
    pktInfo->repMac[2] = 0x00;
    pktInfo->repMac[3] = ((identifier >> 16) & 0x000000ff);
    pktInfo->repMac[4] = ((identifier >> 8) & 0x000000ff);
    pktInfo->repMac[5] = (identifier & 0x000000ff);

    if (pEntry->ipFamily == IpFamilyIpV4)
    {
        ipAddr[0] = 0xC0; //192.X.X.X
        ipAddr[1] = ((identifier >> 16) & 0x000000ff);
        ipAddr[2] = ((identifier >> 8) & 0x000000ff);
        ipAddr[3] = (identifier & 0x000000ff);

        memcpy(&pktInfo->ipv4rep.s_addr, ipAddr, sizeof(ipAddr));
    }
    else
    {
        ipAddr[0] = 0xFE;
        ipAddr[1] = 0x80;
        memcpy(&pktInfo->ipv6rep.s6_addr16[0], ipAddr, sizeof(U16));
        memcpy(&pktInfo->ipv6rep.s6_addr16[7], &identifier, sizeof(U16));
    }
}

int McastAddOrRemoveFdbEntry(IptvEntry *pEntry, U16 *index, McastFdbOp fdbOp)
{
    int ret = CMSRET_SUCCESS;
    int filterMode = 0;
    U32 identifier = 0;
    U16 grpVid = 0xFFF;
    struct in6_addr grpIp;
    struct in6_addr srcIp;
    t_BCM_MCAST_PKT_INFO pktInfo;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (fdbOp == McastFdbOpAdd)
    {
        filterMode = BCM_MCAST_SNOOP_EX_ADD;

        ret = McastFindFdbEntryFreeIndex(index);
        if (ret != 0)
        {
            EponSdkError("no free entry!\n");
            return ret;
        }
        /*Generate new identifier*/
        identifier = gMcastConfig.globalIdentifier + 1;
    }
    else
    {
        filterMode = BCM_MCAST_SNOOP_EX_CLEAR;

        /*Get the identifier from gMcastConfig*/
        identifier = gMcastConfig.fdbEntry[*index].identifier;
    }

    ret = McastParseGroupInfo(pEntry, &grpVid, &grpIp, &srcIp);
    if (ret != 0)
    {
        EponSdkError("Get Group Info error\n");
        return ret;
    }

    McastParseDevPktInfo(pEntry, identifier, grpVid, &pktInfo);

    ret = McastUpdateSnoopRule(pEntry->ipFamily, &grpIp, &srcIp, &pktInfo, filterMode);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Error while updating snooping info\n");
        return ret;
    }

    return CMSRET_SUCCESS;
}

int McastTagOpSet(U16 port, U8 switchVlanNum, U8 tagOp, const McastVlanEntry *pEntry)
{
    int ret = 0;
    int ruleIdx = -1;
    U16 foundIndex = 0;
    U16 index = 0;
    U16 i = 0;
    U16 tag = 0;
    char realDevName[IF_NAME_SIZE];
    vlan_rule_record *pRule;
    U8 oldTagOp = gMcastConfig.mcastPortCfg[port].tagStripped;

    EponSdkNotice("op: %d; switch entries: %d\n", tagOp, switchVlanNum);

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return -1;
    }

    if (tagOp > McastVlanActTrans)
    {
        EponSdkError("Error: Invalid tagStripped value (%d)", tagOp);
        return -1;
    }

    if (switchVlanNum > MAX_MCAST_SWITCHING_ENTRIES_PER_PORT)
    {
        EponSdkError("Error: Number of VLAN switches(%d) exceeded Max supported \n", switchVlanNum);
        return -1;
    }

    snprintf(realDevName, IF_NAME_SIZE, "%s", EponGetUniRealIfName(port));

    if (oldTagOp == McastVlanActTrans)
    {
        for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVlanSwitches; i++)
        {
            tag = gMcastConfig.mcastPortCfg[port].entry[i].mcastVlan;
            if (McastFindVidOnPort(port, tag, &foundIndex))
            {
                ruleIdx = -1;
                pRule = &gMcastConfig.mcastPortCfg[port].vidRules[foundIndex];
                McastDeleteVlanRule(pRule, &ruleIdx);
                EponVlanMcastClrPortVlanRules(ruleIdx);
            }
        }
    }
    else if (oldTagOp != tagOp)
    {
        for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVids; i++)
        {
            ruleIdx = -1;
            pRule = &gMcastConfig.mcastPortCfg[port].vidRules[i];
            McastDeleteVlanRule(pRule, &ruleIdx);
            EponVlanMcastClrPortVlanRules(ruleIdx);
        }
    }
    else
    {
        return ret;
    }

    gMcastConfig.mcastPortCfg[port].tagStripped = tagOp;

    if (tagOp == McastVlanActTrans)
    {
        gMcastConfig.mcastPortCfg[port].numVlanSwitches = switchVlanNum;
        for (i = 0; i < switchVlanNum; i++)
        {
            ruleIdx = -1;
            gMcastConfig.mcastPortCfg[port].entry[i].mcastVlan = OAM_NTOHS(pEntry[i].eponVid);
            gMcastConfig.mcastPortCfg[port].entry[i].userVlan = OAM_NTOHS(pEntry[i].iptvVid);
            if (McastFindVidOnPort(port, OAM_NTOHS(pEntry[i].eponVid), &foundIndex))
            {
                EponVlanMcastSetPortVlanRules(EponGetEponRealIfName(), realDevName, GET_VID(OAM_NTOHS(pEntry[i].eponVid)),
                                              GET_VID(OAM_NTOHS(pEntry[i].iptvVid)), VLAN_ACTION_PUSH, &ruleIdx);
                pRule = &gMcastConfig.mcastPortCfg[port].vidRules[foundIndex];
                McastSaveVlanRule(pRule, ruleIdx);
            }
        }
    }
    else if (tagOp != oldTagOp)
    {
        for (i = 0; i < gMcastConfig.mcastPortCfg[port].numVids; i++)
        {
            ruleIdx = -1;
            vlan_Action_t vlanAct = VLAN_ACTION_NONE;
            tag = GET_VID(gMcastConfig.mcastPortCfg[port].vids[i]);

            if (tagOp == McastVlanActDel)
            {
                vlanAct = VLAN_ACTION_POP;
            }

            EponVlanMcastSetPortVlanRules(EponGetEponRealIfName(), realDevName, tag, 0, vlanAct,
                                          &ruleIdx);
            pRule = &gMcastConfig.mcastPortCfg[port].vidRules[i];
            McastSaveVlanRule(pRule, ruleIdx);
        }
    }

    if (gMcastConfig.mcastMode == McastHostMode)
    {
        if ((ret = McastDelFdbEntriesOnPort(port)) != 0)
            return ret;

        for (i = 0; i < gMcastConfig.numEntries; i++)
        {
            if ((port == gMcastConfig.fdbEntry[i].userId) &&
                (gMcastConfig.fdbEntry[i].identifier == 0))
            {
                if ((ret = McastAddOrRemoveFdbEntry(&(gMcastConfig.fdbEntry[i]), &index,
                                                    McastFdbOpAdd)) != 0)
                {
                    EponSdkError("failed to add iptv entry");
                    return -1;
                }
                /* update the identifier*/
                gMcastConfig.fdbEntry[i].identifier = gMcastConfig.globalIdentifier + 1;
                gMcastConfig.globalIdentifier++;
            }
        }
    }

    return ret;
}

void McastVlanActionOnPortGet(IptvEntry *pEntry)
{
    U8 i = 0;

    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    pEntry->vlanAction.action = gMcastConfig.mcastPortCfg[pEntry->userId].tagStripped;
    pEntry->vlanAction.vlanId = 0;

    if (pEntry->vlanAction.action == McastVlanActTrans)
    {
        for (i = 0; i < gMcastConfig.mcastPortCfg[pEntry->userId].numVlanSwitches; i++)
        {
            if (gMcastConfig.mcastPortCfg[pEntry->userId].entry[i].mcastVlan == pEntry->vlanTag)
            {
                pEntry->vlanAction.vlanId =
                        gMcastConfig.mcastPortCfg[pEntry->userId].entry[i].userVlan;
                return;
            }
        }

        pEntry->vlanAction.action = McastVlanActNone;
    }
}

U8 McastModeGet(void)
{
    return gMcastConfig.mcastMode;
}

void McastModeSet(U8 ctrlMode)
{
    U8 snoopMode = BCM_MCAST_SNOOPING_BLOCKING_MODE;
    int mcast_hostctl_mode = 0;
    int ifindices[MAX_BRIDGES];
    U16 i = 0;
    U32 numbr = MAX_BRIDGES;

    if (gMcastConfig.mcastMode != ctrlMode)
    {
        gMcastConfig.mcastMode = ctrlMode;

        if (ctrlMode == McastHostMode)
        {
            snoopMode = BCM_MCAST_SNOOPING_DISABLED_FLOOD;
            mcast_hostctl_mode = BCM_MCAST_SNOOPING_DISABLED_HOSTCTL_ENABLED;
        }

        if (br_util_get_bridges(ifindices, &numbr) < 0)
        {
            EponSdkError("Cannot get bridge interfaces");
            return;
        }

        for (i = 0; i < numbr; i++)
        {
            bcm_mcast_api_set_snooping_cfg(-1, ifindices[i], BCM_MCAST_PROTO_IPV4, snoopMode);
            bcm_mcast_api_set_snooping_cfg(-1, ifindices[i], BCM_MCAST_PROTO_IPV6, snoopMode);
            bcm_mcast_api_set_hostctl_cfg(-1, ifindices[i], BCM_MCAST_PROTO_IPV4,
                                          mcast_hostctl_mode);
            bcm_mcast_api_set_hostctl_cfg(-1, ifindices[i], BCM_MCAST_PROTO_IPV6,
                                          mcast_hostctl_mode);
        }
    }

    bcm_mcast_api_uplink(-1, 1); //To disable lan-lan snooping
}

U8 McastFilterModeGet(void)
{
    return gMcastConfig.mcastFilterMode;
}

U16 McastFdbUserIdGet(int index)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return 0;
    }

    return gMcastConfig.fdbEntry[index].userId;
}

U16 McastFdbVlanGet(int index)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return 0;
    }

    return gMcastConfig.fdbEntry[index].vlanTag;
}

U16 McastFdbEntryNumGet(void)
{
    return gMcastConfig.numEntries;
}

void McastFdbDaCpy(int index, U8 *daMac)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return;
    }

    memcpy(daMac, gMcastConfig.fdbEntry[index].da.u8, 6);

    return;
}

void McastFdbIpCpy(int index, U8 *ipAddr, U8 ipVer)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return;
    }

    if (ipVer == IpFamilyIpV4)
    {
        memcpy(ipAddr, gMcastConfig.fdbEntry[index].groupIp.ipv4Addr, 6);
    }
    else
    {
        memcpy(ipAddr, gMcastConfig.fdbEntry[index].groupIp.ipv6Addr, 16);
    }

    return;
}

int McastFdbDaCmp(int index, U8 *daMac)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    return memcmp(gMcastConfig.fdbEntry[index].da.u8, daMac, 6);
}

int McastFdbGroupIpCmp(int index, U8 *ipAddr, U8 ipVer)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    if (ipVer == IpFamilyIpV4)
    {
        return memcmp(gMcastConfig.fdbEntry[index].groupIp.ipv4Addr, ipAddr, 6);
    }
    else
    {
        return memcmp(gMcastConfig.fdbEntry[index].groupIp.ipv6Addr, ipAddr, 16);
    }
}

int McastFdbSourceIpCmp(int index, U8 *ipAddr, U8 ipVer)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return -1;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    if (ipVer == IpFamilyIpV4)
    {
        return memcmp(gMcastConfig.fdbEntry[index].sourceIp.ipv4Addr, ipAddr, 6);
    }
    else
    {
        return memcmp(gMcastConfig.fdbEntry[index].sourceIp.ipv6Addr, ipAddr, 16);
    }
}

U8 McastCtrlTypeGet(void)
{
    return gMcastConfig.ctrlType;
}

void McastCtrlTypeSet(U8 ctrlType)
{
    gMcastConfig.ctrlType = ctrlType;
}

U8 McastLookUpMethodGet()
{
    return gMcastConfig.mcastLookUpMethod;
}

U8 McastPortVlanOpGet(U16 port)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    return gMcastConfig.mcastPortCfg[port].tagStripped;
}

U8 McastPortVlanSwitchNumGet(U16 port)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    return gMcastConfig.mcastPortCfg[port].numVlanSwitches;
}

U16 McastPortEntryMcastVlanGet(U16 port, int index)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    return gMcastConfig.mcastPortCfg[port].entry[index].mcastVlan;
}

U16 McastPortEntryUserVlanGet(U16 port, int index)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    return gMcastConfig.mcastPortCfg[port].entry[index].userVlan;
}

U8 McastPortVidNumGet(U16 port)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    return gMcastConfig.mcastPortCfg[port].numVids;
}

U16 McastPortVidGet(U16 port, int index)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    if (index >= MAX_MCAST_FDB_ENTRIES)
    {
        EponSdkError("index out of bounds:(%d).", index);
        return -1;
    }

    return gMcastConfig.mcastPortCfg[port].vids[index];
}

U8 McastGroupMaxGet(U16 port)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return 0;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return 0;
    }

    return gMcastConfig.mcastPortCfg[port].maxGroups;
}

void McastGroupMaxSet(U16 port, U8 max)
{
    if (!gMcastResourceInited)
    {
        EponSdkError("gMcastConfig not inited.");
        return;
    }

    if (port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", port);
        return;
    }

    gMcastConfig.mcastPortCfg[port].maxGroups = max;
}

U8 McastFastLeaveEnableGet(void)
{
    return gMcastConfig.mcastFastLeaveEnable;
}

void McastFastLeaveEnableSet(U8 enable)
{
    gMcastConfig.mcastFastLeaveEnable = enable;
}

int McastIngressFiltersSet(rdpa_filter filterType, rdpa_forward_action action)
{
    int ret = 0;
    rdpa_port_type port_type;
    rdpa_filter_ctrl_t filter_ctrl;
    bdmf_type_handle port_drv = rdpa_port_drv();
    bdmf_object_handle port_obj = 0;
    char ifname_epon[] = "epon0";
    UNUSED(action);

    ret = rdpa_port_get(ifname_epon, &port_obj);
    if (ret)
    {
        EponSdkError("Cannot find EPON network interface %s", ifname_epon);
        return -1;
    }

    rdpa_port_type_get(port_obj, &port_type);
    bdmf_put(port_obj);
    port_obj = 0;

    /* Check if the filter type is invalid */
    if (filterType != RDPA_FILTER_IGMP 
        && filterType != RDPA_FILTER_MLD
        && filterType != RDPA_FILTER_ICMPV6
        && filterType != RDPA_FILTER_MCAST_IPV4
        && filterType != RDPA_FILTER_MCAST_IPV6
        && filterType != RDPA_FILTER_IP_MCAST_CONTROL)
    {
        EponSdkError("Mcast Ingress Filters is invalid");
        return -1;
    }

    while ((port_obj = bdmf_get_next(port_drv, port_obj, NULL)))
    {
        rdpa_port_type type;

        ret = rdpa_port_type_get(port_obj, &type);
        if (ret)
        {
            EponSdkError("rdpa_port_type_get failed. ret=%d\n", ret);
            goto Exit;
        }

        if (type == port_type)
            break;
    }

    if (!port_obj)
    {
        EponSdkError("port type %d not found.\n", port_type);
        return -1;
    }

    filter_ctrl.enabled = 1;
    filter_ctrl.action = rdpa_forward_action_host;

    ret = rdpa_port_ingress_filter_set(port_obj, filterType, &filter_ctrl);
    if (ret)
        EponSdkError("Adding filter '%u' for port type '%d' failed, ret=%d\n", filterType,
                     port_type, ret);

Exit:
    bdmf_put(port_obj);
    return ret;
}

void McastResourceInit(void)
{
    if (!gMcastResourceInited)
    {
        gMcastConfig.mcastPortCfg = (McastPortCfg *)calloc(EponDevUniPortNum, sizeof(McastPortCfg));
        if (gMcastConfig.mcastPortCfg == NULL)
        {
            EponSdkError("no memory for mcastPortCfg!\n");
            return;
        }

        gMcastConfig.fdbEntry = (IptvEntry *)calloc(MAX_MCAST_FDB_ENTRIES, sizeof(IptvEntry));
        if (gMcastConfig.fdbEntry == NULL)
        {
            EponSdkError("no memory for fdbEntry!\n");
            return;
        }

        gMcastConfig.usMcastTagRules = (vlan_rule_record *)calloc(EponDevUniPortNum, sizeof(vlan_rule_record));
        if (gMcastConfig.usMcastTagRules == NULL)
        {
            EponSdkError("no memory for usMcastTagRules!\n");
            return;
        }

        gMcastConfig.dsMcastIptvRxRules.vids = (U16 *)calloc(MAX_MCAST_FDB_ENTRIES, sizeof(U16));
        if (gMcastConfig.dsMcastIptvRxRules.vids == NULL)
        {
            EponSdkError("no memory for dsMcastIptvRxRules.vids!\n");
            return;
        }

        gMcastConfig.dsMcastIptvRxRules.vidRules =
                (vlan_rule_record *)calloc(EponDevUniPortNum, sizeof(vlan_rule_record));
        if (gMcastConfig.dsMcastIptvRxRules.vidRules == NULL)
        {
            EponSdkError("no memory for vidRules!\n");
            return;
        }

        gMcastResourceInited = 1;
    }
}

void McastInit(void)
{
    memset(&gMcastConfig, 0, sizeof(gMcastConfig));

    McastResourceInit();

    gMcastConfig.mcastMode = McastInvalidMode;
}

int McastFilterModeSet(U8 filterMode)
{
    int ret = 0;
    bdmf_object_handle mcast_obj = 0;

    gMcastConfig.mcastFilterMode = filterMode;

#if defined(CONFIG_BCM_RUNNER_IPTV)
    EponSdkDebug("McastLookUpMethodSet IPTV filter Mode %d\n", filterMode);

    if (rdpa_iptv_get(&mcast_obj))
    {
        EponSdkError("Skip setting IPTV object\n");
        ret = -1;
    }

    if (rdpa_iptv_mcast_prefix_filter_set(mcast_obj, filterMode))
    {
        EponSdkError("Failed to set RDPA IPTV filter Mode %d\n", filterMode);
        ret = -1;
    }
#else
    EponSdkDebug("McastLookUpMethodSet Mcast whitelist filter Mode %d\n", filterMode);

    if (rdpa_mcast_whitelist_get(&mcast_obj))
    {
        EponSdkError("Skip setting RDPA Mcast whitelist object\n");
        ret = -1;
    }

    if (rdpa_mcast_whitelist_mcast_prefix_filter_set(mcast_obj, filterMode))
    {
        EponSdkError("Failed to set RDPA Mcast whitelist filter Mode %d\n", filterMode);
        ret = -1;
    }
#endif
    if (mcast_obj)
        bdmf_put(mcast_obj);

    return ret;
}

int McastLookUpMethodSet(U8 method)
{
    int ret = 0;
    bdmf_object_handle mcast_obj = 0;

    gMcastConfig.mcastLookUpMethod = method;

#if defined(CONFIG_BCM_RUNNER_IPTV)
    EponSdkDebug("McastLookUpMethodSet IPTV lookup method %d\n", method);

    if (rdpa_iptv_get(&mcast_obj))
    {
        EponSdkError("Skip setting IPTV object\n");
        ret = -1;
    }

    if (rdpa_iptv_lookup_method_set(mcast_obj, method))
    {
        EponSdkError("Failed to set RDPA IPTV lookup method %d\n", method);
        ret = -1;
    }
#else
    EponSdkDebug("McastLookUpMethodSet Mcast whitelist lookup method %d\n", method);

    if (rdpa_mcast_whitelist_get(&mcast_obj))
    {
        EponSdkError("Skip setting RDPA Mcast whitelist object\n");
        ret = -1;
    }

    if (rdpa_mcast_whitelist_lookup_method_set(mcast_obj, method))
    {
        EponSdkError("Failed to set RDPA Mcast whitelist method %d\n", method);
        ret = -1;
    }
#endif
    if (mcast_obj)
        bdmf_put(mcast_obj);

    return ret;
}

int McastGrpForwardEnable(void)
{
    U32 group_fwd_mask = 0;
    FILE *fp = NULL;
    int rc;

    fp = fopen("/sys/class/net/br0/bridge/group_fwd_mask", "r");
    if (!fp)
    {
        EponSdkError("error open file\n");
        return -1;
    }
    rc = fscanf(fp, "0x%x", &group_fwd_mask);
    fclose(fp);
    if (rc != 1)
    {
        EponSdkError("error read group forward mask\n");
        return -1;
    }

    fp = fopen("/sys/class/net/br0/bridge/group_fwd_mask", "w");
    if (!fp)
    {
        EponSdkError("error open file\n");
        return -1;
    }
    group_fwd_mask |= MASK_BR_GROUPFWD_ALL & ~(MASK_BR_GROUPFWD_RESTRICTED);

    fprintf(fp, "0x%x", group_fwd_mask);
    fclose(fp);
    return 0;
}
