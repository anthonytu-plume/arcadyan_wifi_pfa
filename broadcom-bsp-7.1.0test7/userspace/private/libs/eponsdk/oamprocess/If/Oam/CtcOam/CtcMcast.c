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
/// \file CtcMcast.c
/// \brief China Telecom multicast control module
///
////////////////////////////////////////////////////////////////////////////////
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* for strcasestr */
#endif
#include "Mcast.h"
#include "CtcOamDiscovery.h"
#include "CtcVlan.h"
#include "CtcMcast.h"
#include <string.h>

extern int netlinkSnoopFd;
extern void CtcMcastTcInterfaceCreate(void);
extern int CtcTcMcastWanInit(void);
extern int CtcTcMcastLanInit(void);

#define MCPD_CFG_LINE_MAX 512
#define MCPD_CONF_FILE "/var/mcpd.conf"
#define MCPD_CONF_TMP "/var/mcpd.tmp"
#define MCPD_IGMP_SNOOPING_IF "igmp-snooping-interfaces"
#define MCPD_MLD_SNOOPING_IF "mld-snooping-interfaces"
#define MCPD_IGMP_MCAST_IF "igmp-mcast-interfaces"
#define MCPD_MLD_MCAST_IF "mld-mcast-interfaces"
#define MCPD_IGMP_FAST_LEAVE "igmp-fast-leave"
#define MCPD_MLD_FAST_LEAVE "mld-fast-leave"
#define CTC_TC_MCAST_WAN "epon0.m"
#define CTC_TC_MCAST_BRIDGE "brmsw"

static void CtcMcastMcpdTokenUpdate(FILE *fp, FILE *fw, const char *name, const char *val)
{
    char s[MCPD_CFG_LINE_MAX];
    char line[MCPD_CFG_LINE_MAX];
    char buf[MCPD_CFG_LINE_MAX];
    char *tokenP = NULL;
    unsigned short offset = 0, wrote = 0, max = MCPD_CFG_LINE_MAX;

    while (fgets(s, sizeof(s), fp) != NULL)
    {
        /*
         * The following lines are copied from the implementation in
         * mcpd_config.c to get the token (parameter name).
         */
        strcpy(buf, s);
        if (strchr(buf, '\n'))
        {
            *(strchr(buf, '\n')) = '\0';
        }

        if (strchr(buf, '#'))
        {
            *(strchr(buf, '#')) = '\0';
        }

        tokenP = buf + strspn(buf, " \t");

        if (strcasestr(tokenP, name) != NULL)
        {
            memset(line, 0x0, sizeof(line));
            offset = 0;
            wrote = snprintf(&line[offset], max - offset, "%s", name);
            offset += wrote;
            wrote = snprintf(&line[offset], max - offset, " %s\n", val);

            fputs(line, fw);
        }
        else
        {
            /*
             * Reading a line from the current configuration file and
             * copying to a new one.
             */
            fputs(s, fw);
        }
    }
}

static void CtcMcastMcpdConfigUpdate(const char *name, const char *val)
{
    FILE *fp = NULL, *fw = NULL;

    fp = fopen(MCPD_CONF_FILE, "r");
    if (fp == NULL)
    {
        EponSdkError("fopen(%s) failed, errno=%d", MCPD_CONF_FILE, errno);
        goto out;
    }

    fw = fopen(MCPD_CONF_TMP, "w");
    if (fw == NULL)
    {
        EponSdkError("fopen(%s) failed, errno=%d", MCPD_CONF_TMP, errno);
        goto out;
    }

    CtcMcastMcpdTokenUpdate(fp, fw, name, val);
out:
    if (fp != NULL)
    {
        fclose(fp);
    }

    if (fw != NULL)
    {
        fclose(fw);

        /* Check both files exist. */
        if ((access(MCPD_CONF_FILE, F_OK) == 0) && (access(MCPD_CONF_TMP, F_OK) == 0))
        {
            char cmd[BUFLEN_128] = {0};
            int __unused_ret __attribute__((unused));

            snprintf(cmd, BUFLEN_128, "rm -rf %s", MCPD_CONF_FILE);
            __unused_ret = system(cmd);
            snprintf(cmd, BUFLEN_128, "mv -f %s %s", MCPD_CONF_TMP, MCPD_CONF_FILE);
            __unused_ret = system(cmd);
        }
    }
}

U8 CtcToHostForGroupType(U8 ctcType)
{
    U8 hostType;

    switch (ctcType)
    {
        case CtcMcastGrpDaMacOnly:
            hostType = McastGrpDaMacOnly;
            break;
        case CtcMcastGrpDaMacVid:
            hostType = McastGrpDaMacVid;
            break;
        case CtcMcastGrpDaIpv4Vid:
            hostType = McastGrpDaIpv4Vid;
            break;
        case CtcMcastGrpDaIpv6Vid:
            hostType = McastGrpDaIpv6Vid;
            break;
        default:
            hostType = McastGrpTypeInvalid;
            break;
    }

    return hostType;
}

U8 HostToCtcForGroupType(U8 hostType)
{
    U8 ctcType;

    switch (hostType)
    {
        case McastGrpDaMacOnly:
            ctcType = CtcMcastGrpDaMacOnly;
            break;
        case McastGrpDaMacVid:
            ctcType = CtcMcastGrpDaMacVid;
            break;
        case McastGrpDaIpv4Vid:
            ctcType = CtcMcastGrpDaIpv4Vid;
            break;
        case McastGrpDaIpv6Vid:
            ctcType = CtcMcastGrpDaIpv6Vid;
            break;
        default:
            ctcType = CtcMcastGrpTypeInvalid;
            break;
    }

    return ctcType;
}

int CtcMcastIgmpProcessInput(t_BCM_MCAST_PKT_INFO *pktInfo)
{
    t_IGMPv12_REPORT *igmp_hdr;
    struct in6_addr grpIp;

    int ret = CMSRET_SUCCESS;

    if (!pktInfo)
    {
        return ret;
    }

    if (pktInfo->data_len < (int)sizeof(t_IGMPv12_REPORT))
    {
        return ret;
    }

    igmp_hdr = (t_IGMPv12_REPORT *)&pktInfo->pkt[0];

    switch (igmp_hdr->type)
    {
        case IGMP_MEMBERSHIP_QUERY:
        case IGMP_V1_MEMBERSHIP_REPORT:
        case IGMP_V2_MEMBERSHIP_REPORT:
        {
            break;
        }
        case IGMP_V2_MEMBERSHIP_LEAVE:
        {
            memset(&grpIp, 0, sizeof(struct in6_addr));
            grpIp.s6_addr32[3] = igmp_hdr->group.s_addr;

            EponSdkDebug("IGMP_V2_MEMBERSHIP_LEAVE, FastLeaveEnabled()=%d\n",
                         McastFastLeaveEnableGet());

            if (McastFastLeaveEnableGet())
            {
                ret = McastUpdateIptvByLeave(BCM_MCAST_MSG_IGMP_PKT, pktInfo->rxdev_ifi, &grpIp);
            }

            break;
        }
        case IGMP_V3_MEMBERSHIP_REPORT:
        {
            memset(&grpIp, 0, sizeof(struct in6_addr));
            t_IGMPv3_REPORT *report3 = (t_IGMPv3_REPORT *)igmp_hdr;
            grpIp.s6_addr32[3] = report3->group->group.s_addr;

            if (report3->group->type == MODE_TO_INCLUDE)
            {
                EponSdkDebug("IGMP_V3_MEMBERSHIP_REPORT, FastLeaveEnabled()=%d\n",
                             McastFastLeaveEnableGet());

                if (McastFastLeaveEnableGet())
                {
                    ret =
                        McastUpdateIptvByLeave(BCM_MCAST_MSG_IGMP_PKT, pktInfo->rxdev_ifi, &grpIp);
                }
            }

            break;
        }
        default:
        {
            break;
        }
    }

    return ret;
}

int CtcMcastMldProcessInput(t_BCM_MCAST_PKT_INFO *pktInfo)
{
    t_MLDv1_REPORT *mldv1;
    int ret = CMSRET_SUCCESS;

    if (!pktInfo)
    {
        return ret;
    }

    if (pktInfo->data_len < (int)sizeof(t_MLDv1_REPORT))
    {
        return ret;
    }

    mldv1 = (t_MLDv1_REPORT *)&pktInfo->pkt[0];
    switch (mldv1->icmp6_hdr.icmp6_type)
    {
        case ICMPV6_MLD_V1_REPORT:
        case ICMPV6_MLD_V1V2_QUERY:
        {
            break;
        }
        case ICMPV6_MLD_V1_DONE:
        {
            EponSdkDebug("ICMPV6_MLD_V1_DONE, FastLeaveEnabled()=%d\n", McastFastLeaveEnableGet());

            if (McastFastLeaveEnableGet())
            {
                ret = McastUpdateIptvByLeave(BCM_MCAST_MSG_MLD_PKT, pktInfo->rxdev_ifi,
                                             &mldv1->grp_addr);
            }

            break;
        }
        case ICMPV6_MLD_V2_REPORT:
        {
            t_MLDv2_REPORT *mldv2 = (t_MLDv2_REPORT *)mldv1;

            if (mldv2->group->type == MODE_TO_INCLUDE)
            {
                EponSdkDebug("ICMPV6_MLD_V2_REPORT, FastLeaveEnabled()=%d\n",
                             McastFastLeaveEnableGet());

                if (McastFastLeaveEnableGet())
                {
                    ret = McastUpdateIptvByLeave(BCM_MCAST_MSG_MLD_PKT, pktInfo->rxdev_ifi,
                                                 &mldv2->group->group);
                }
            }

            break;
        }
        default:
        {
            break;
        }
    }

    return ret;
}

int CtcMcastParseEntryVlan(IptvEntry *pEntry)
{
    if (EponDevGetOnuType() != EponOnuSfu)
    {
        return 1;
    }

    if (pEntry->userId < 1)
    {
        EponSdkError("userId should start at 1!\n");
        return 0;
    }

    pEntry->userId = pEntry->userId - 1;

    McastVlanActionOnPortGet(pEntry);

    return 1;
}

int CtcMcastFindFdbEntryIndex(U8 ctltype, U8 *entry, U16 *foundIndex)
{
    int i;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        return 0;
    }

    for (i = 0; i < McastFdbEntryNumGet(); i++)
    {
        switch (ctltype)
        {
            case McastGrpDaMacOnly:
            case McastGrpDaMacVid:
            {
                mcastEntry_1 *mcastEntry = (mcastEntry_1 *)entry;
                if ((McastFdbUserIdGet(i) + 1 == OAM_NTOHS(mcastEntry->userId)) &&
                    (McastFdbVlanGet(i) == OAM_NTOHS(mcastEntry->vlanTag)) &&
                    (McastFdbDaCmp(i, mcastEntry->da.u8) == 0))
                {
                    *foundIndex = i;
                    return 1;
                }

                break;
            }
            case McastGrpDaIpv4Vid:
            {
                mcastEntry_3 *mcastEntry = (mcastEntry_3 *)entry;
                if ((McastFdbUserIdGet(i) + 1 == OAM_NTOHS(mcastEntry->userId)) &&
                    (McastFdbVlanGet(i) == OAM_NTOHS(mcastEntry->vlanTag)) &&
                    (McastFdbGroupIpCmp(i, mcastEntry->groupIp, IpFamilyIpV4) == 0))
                {
                    *foundIndex = i;
                    return 1;
                }

                break;
            }
            case McastGrpDaIpv6Vid:
            {
                mcastEntry_4 *mcastEntry = (mcastEntry_4 *)entry;
                if ((McastFdbUserIdGet(i) + 1 == OAM_NTOHS(mcastEntry->userId)) &&
                    (McastFdbVlanGet(i) == OAM_NTOHS(mcastEntry->vlanTag)) &&
                    (McastFdbGroupIpCmp(i, mcastEntry->groupIp, IpFamilyIpV6) == 0))
                {
                    *foundIndex = i;
                    return 1;
                }

                break;
            }
        }
    }

    return 0;
}

int CtcMcastParseFdbEntry(U8 ctltype, U8 *pEntry, IptvEntry *fdbEntry)
{
    int ret = 0;

    if (!pEntry || !fdbEntry)
    {
        return -1;
    }

    memset(fdbEntry, 0, sizeof(IptvEntry));
    fdbEntry->fdbType = ctltype;

    switch (ctltype)
    {
        case McastGrpDaMacOnly:
        case McastGrpDaMacVid:
        {
            mcastEntry_1 *entry = (mcastEntry_1 *)pEntry;
            memcpy(fdbEntry->da.mac, entry->da.mac, sizeof(MacAddr));
            fdbEntry->vlanTag = OAM_NTOHS(entry->vlanTag);
            fdbEntry->userId = OAM_NTOHS(entry->userId);
            if (fdbEntry->da.lowHi.hi == 0x3333)
            {
                fdbEntry->ipFamily = IpFamilyIpV6;
            }
            else
            {
                fdbEntry->ipFamily = IpFamilyIpV4;
            }
            break;
        }
        case McastGrpDaIpv4Vid:
        {
            mcastEntry_3 *entry = (mcastEntry_3 *)pEntry;
            memcpy(fdbEntry->groupIp.ipv4Addr, entry->groupIp, 6);
            fdbEntry->vlanTag = OAM_NTOHS(entry->vlanTag);
            fdbEntry->userId = OAM_NTOHS(entry->userId);
            fdbEntry->ipFamily = IpFamilyIpV4;
            break;
        }
        case McastGrpDaIpv6Vid:
        {
            mcastEntry_4 *entry = (mcastEntry_4 *)pEntry;
            memcpy(fdbEntry->groupIp.ipv6Addr, entry->groupIp, 16);
            fdbEntry->vlanTag = OAM_NTOHS(entry->vlanTag);
            fdbEntry->userId = OAM_NTOHS(entry->userId);
            fdbEntry->ipFamily = IpFamilyIpV6;
            break;
        }
        case McastGrpDaSaIpv4Vid:
        {
            mcastEntry_6 *entry = (mcastEntry_6 *)pEntry;
            memcpy(fdbEntry->groupIp.ipv4Addr, &entry->groupIp[10], 6);
            memcpy(fdbEntry->sourceIp.ipv4Addr, &entry->sourceIp[10], 6);

            fdbEntry->vlanTag = OAM_NTOHS(entry->vlanTag);
            fdbEntry->userId = OAM_NTOHS(entry->userId);
            fdbEntry->ipFamily = IpFamilyIpV4;
            break;
        }
        case McastGrpDaSaIpv6Vid:
        {
            mcastEntry_6 *entry = (mcastEntry_6 *)pEntry;
            memcpy(fdbEntry->groupIp.ipv6Addr, entry->groupIp, 16);
            memcpy(fdbEntry->sourceIp.ipv6Addr, entry->sourceIp, 16);
            fdbEntry->vlanTag = OAM_NTOHS(entry->vlanTag);
            fdbEntry->userId = OAM_NTOHS(entry->userId);
            fdbEntry->ipFamily = IpFamilyIpV6;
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

////////////////////////////////////////////////////////////////////////////////
/// \brief Get grpIdx group entry from the port
///
/// \Param port      Port to get
/// \param ctrlEntry Group entry buffer
///
/// \return
/// The size of this entry, zero means reaching end or error
////////////////////////////////////////////////////////////////////////////////
U8 CtcMcastCtrlGrpGet(OamVarContainer *cont)
{
    OamCtcTlvMcastCtrl *pMcastCtrl = NULL;
    U8 *pEntry = NULL;
    U8 entrySize = 0;
    U8 ctrlType = McastCtrlTypeGet();
    U16 numEntries = McastFdbEntryNumGet();
    U32 index = 0;

#ifdef CTC_MCAST_DEBUG
    McastDumpConfigInfo(0xFF);
#endif

    EponSdkNotice("numEntries:%d", numEntries);

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        cont->length = OamVarErrAttrUnsupported;
        return TRUE;
    }

    entrySize = McastFdbEntrySizeGet(McastCtrlTypeGet());

    if (numEntries)
    {
        if (entrySize == 0xFF)
        {
            EponSdkPrint("%s: error entry size: %d\n", __FUNCTION__, entrySize);
            cont->length = OamVarErrActBadParameters;
            return FALSE;
        }

        cont->length = sizeof(OamCtcTlvMcastCtrlHdr);

        while (TRUE)
        {
            if (cont->length == sizeof(OamCtcTlvMcastCtrlHdr))
            {
                pMcastCtrl = (OamCtcTlvMcastCtrl BULK *)(&cont->value[0]);
                pMcastCtrl->action = OamCtcMcastGroupList;
                pMcastCtrl->ctrlType = HostToCtcForGroupType(ctrlType);
                pMcastCtrl->numEntries = numEntries - index;
            }

            pEntry = pMcastCtrl->entry;
            for (; index < numEntries; index++)
            {
                // CTC suerId starts at 1
                ((mcastEntry_1 *)pEntry)->userId = OAM_HTONS(McastFdbUserIdGet(index) + 1);

                switch (ctrlType)
                {
                    case McastGrpDaMacOnly:
                    case McastGrpDaMacVid:
                    {
                        mcastEntry_1 *entry = (mcastEntry_1 *)pEntry;
                        entry->vlanTag = OAM_HTONS(McastFdbVlanGet(index));
                        McastFdbDaCpy(index, entry->da.u8);

                        break;
                    }
                    case McastGrpDaIpv4Vid:
                    {
                        mcastEntry_3 *entry = (mcastEntry_3 *)pEntry;
                        entry->vlanTag = OAM_HTONS(McastFdbVlanGet(index));
                        McastFdbIpCpy(index, entry->groupIp, IpFamilyIpV4);

                        break;
                    }
                    case McastGrpDaIpv6Vid:
                    {
                        mcastEntry_4 *entry = (mcastEntry_4 *)pEntry;
                        entry->vlanTag = OAM_HTONS(McastFdbVlanGet(index));
                        McastFdbIpCpy(index, entry->groupIp, IpFamilyIpV6);

                        break;
                    }
                }

                pEntry += entrySize;
                cont->length += entrySize;

                if (index >= numEntries - 1)
                {
                    return TRUE;
                }

                if (cont->length + entrySize > 0x80)
                {
                    StreamSkip(&oamParser.reply, OamContSize(cont));
                    cont = OamCtcNextCont(cont);
                    cont->length = sizeof(OamCtcTlvMcastCtrlHdr);
                    index++;

                    break;
                }
            }
        }
    }
    else
    {
        cont->branch = OamCtcBranchExtAttribute;
        cont->leaf = OAM_HTONS(OamCtcAttrMcastCtrl);
        pMcastCtrl = (OamCtcTlvMcastCtrl *)(&cont->value[0]);
        pMcastCtrl->action = OamCtcMcastGroupList;

        if (ctrlType == McastGrpTypeInvalid)
        {
            pMcastCtrl->ctrlType = CtcMcastGrpDaMacOnly;
        }
        else
        {
            pMcastCtrl->ctrlType = HostToCtcForGroupType(ctrlType);
        }
        pMcastCtrl->numEntries = 0;
        cont->length = sizeof(OamCtcTlvMcastCtrlHdr);
    }

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Add a group entry from the port
///
/// \Param port    Port to add
/// \Param grpType Group Type to add
/// \Param ctrlEntry  Point to group entry
///
/// \return
/// 0 if success, failed otherwise
////////////////////////////////////////////////////////////////////////////////
//extern
int CtcMcastCtrlGrpSet(OamVarContainer *src, OamVarContainer *cont)
{
    U32 i = 0;
    U32 ret = 0;
    U16 foundIndex = 0;
    U16 index = 0;
    int leftEntryLen = 0;
    int lookUpMethod = -1;
    int masgelen = src->length;
    U8 entrySize = 0;
    U8 mcastCtrlType = 0;
    IptvEntry fdbEntry;
    OamCtcTlvMcastCtrl *pMcastCtrl = (OamCtcTlvMcastCtrl *)src->value;
    U32 numEntries;
    U8 *pEntry;

    UNUSED(cont);

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return 0;
    }

    if (McastModeGet() != McastHostMode)
    {
        EponSdkError("Error: The multicast mode is not McastHostMode \n");
        return -1;
    }

    if (pMcastCtrl->action == OamCtcMcastGroupClear)
    {
        EponSdkNotice("action: OamCtcMcastGroupClear");
        if ((ret = McastClearFdbEntries()) != 0)
        {
            return ret;
        }

        for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
        {
            McastVlanTagSet(i, 0, NULL, McastVlanOpClr);
            McastVlanDefaultUpdate(i);
        }

        return 0;
    }

    numEntries = pMcastCtrl->numEntries;
    pEntry = pMcastCtrl->entry;

    EponSdkNotice("action:%d, ctrlType:%d, numEntries:%d", pMcastCtrl->action, pMcastCtrl->ctrlType,
                  pMcastCtrl->numEntries);

    if (pMcastCtrl->ctrlType > CtcMcastGrpDaMacSaIpv6)
    {
        EponSdkError("Invalid Multicast Control Type \n");
        return -1;
    }

    /*now rdpa only supports these multicast control types: 
        00: GDA mac only
        01: GDA mac + vlan
        03: GDA IPv4 + vlan
        04: GDA IPv6 + vlan
    */
    if ((pMcastCtrl->ctrlType == CtcMcastGrpDaMacSaIpv4) ||
        (pMcastCtrl->ctrlType == CtcMcastGrpDaMacSaIpv6))
    {
        EponSdkError("Multicast control type %d is not supported now\n", pMcastCtrl->ctrlType);
        return -1;
    }

    mcastCtrlType = CtcToHostForGroupType(pMcastCtrl->ctrlType);

    if ((entrySize = McastFdbEntrySizeGet(mcastCtrlType)) == 0xFF)
    {
        EponSdkError("error entry size: %d\n", entrySize);
        return -1;
    }

    //offset action, ctrlType and numEntries 
    leftEntryLen = masgelen - 3*sizeof(pMcastCtrl->action);

    if ((leftEntryLen < 0) || (leftEntryLen < entrySize))
    {
        EponSdkError("Invalid multicast control length: %d entries %d size %d\n", masgelen, numEntries, entrySize);
        return -1;
    }

    for (i = 0; i < pMcastCtrl->numEntries; i++)
    {
        if (McastCheckFdbEntry(mcastCtrlType, pEntry) != 0)
        {
            EponSdkError("invalid parameters at entry %d\n", i);
            return -1;
        }
        pEntry += entrySize;

        leftEntryLen -= entrySize;

        if (leftEntryLen <= 0)
        {
            numEntries = i + 1;
            break;
        }
    }

    pEntry = pMcastCtrl->entry;

    lookUpMethod = McastConvertControlType(mcastCtrlType);
    if (lookUpMethod == INVALID_VALUE_32)
    {
        EponSdkError("not supported multicast control type");
        return -1;
    }

    switch (pMcastCtrl->action)
    {
        case OamCtcMcastGroupAdd:
        {
            if ((numEntries + McastFdbEntryNumGet()) >
                (MAX_MCASTS_PER_PORT * UniCfgDbGetActivePortCount()))
            {
                EponSdkError("Max number of Mcast entries supported per port = %d \n",
                             MAX_MCASTS_PER_PORT);
                return -1;
            }

            if (McastCtrlTypeGet() != mcastCtrlType)
            {
                if ((ret = McastClearFdbEntries()) != 0)
                {
                    return ret;
                }

                for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
                {
                    McastVlanTagSet(i, 0, NULL, McastVlanOpClr);
                    McastVlanDefaultUpdate(i);
                }

                ret = McastLookUpMethodSet(lookUpMethod);
                if (ret)
                {
                    EponSdkError("failed to change iptv lookup method: %d\n", pMcastCtrl->ctrlType);
                    return ret;
                }

                McastCtrlTypeSet(mcastCtrlType);
            }

            for (i = 0; i < numEntries; i++)
            {
                if (CtcMcastFindFdbEntryIndex(mcastCtrlType, pEntry, &foundIndex) == 0)
                {
                    if ((ret = CtcMcastParseFdbEntry(mcastCtrlType, pEntry, &fdbEntry)) != 0)
                    {
                        EponSdkError("not supported control type: %d\n", pMcastCtrl->ctrlType);
                        return ret;
                    }

                    if (!CtcMcastParseEntryVlan(&fdbEntry))
                    {
                        EponSdkError("have a wrong userId");
                        return -1;
                    }

                    if ((lookUpMethod == iptv_lookup_method_mac_vid) ||
                        (lookUpMethod == iptv_lookup_method_group_ip_src_ip_vid))
                    {
                        if (fdbEntry.vlanTag != 0)
                        {
                            McastHandleVlanRule(fdbEntry.userId, fdbEntry.vlanTag,
                                                (pMcastCtrl->action != OamCtcMcastGroupAdd));
                        }
                    }

                    if ((ret = McastAddOrRemoveFdbEntry(&fdbEntry, &index, McastFdbOpAdd)) != 0)
                    {
                        EponSdkError("failed to add iptv entry");
                        return -1;
                    }

                    McastAddOrRemoveConfig(&fdbEntry, index, McastFdbOpAdd);
                }

                pEntry += entrySize;
            }

            break;
        }

        case OamCtcMcastGroupDel:
        {
            for (i = 0; i < numEntries; i++)
            {
                mcastEntry_1 *mcastEntry = (mcastEntry_1 *)pEntry;

                if (CtcMcastFindFdbEntryIndex(mcastCtrlType, pEntry, &foundIndex))
                {
                    if ((ret = CtcMcastParseFdbEntry(mcastCtrlType, pEntry, &fdbEntry)) != 0)
                    {
                        EponSdkError("not supported control type: %d\n", pMcastCtrl->ctrlType);
                        return ret;
                    }

                    if (!CtcMcastParseEntryVlan(&fdbEntry))
                    {
                        EponSdkError("have a wrong userId");
                        return -1;
                    }

                    if ((ret = McastAddOrRemoveFdbEntry(&fdbEntry, &foundIndex, McastFdbOpDel)) != 0)
                    {
                        EponSdkError("failed to add iptv entry");
                        return ret;
                    }

                    McastAddOrRemoveConfig(&fdbEntry, foundIndex, McastFdbOpDel);

                    if ((lookUpMethod == iptv_lookup_method_mac_vid) ||
                        (lookUpMethod == iptv_lookup_method_group_ip_src_ip_vid))
                    {
                        if (fdbEntry.vlanTag != 0)
                        {
                            McastHandleVlanRule(fdbEntry.userId, fdbEntry.vlanTag,
                                                (pMcastCtrl->action != OamCtcMcastGroupAdd));
                        }
                    }
                }
                else
                {
                    // not found, print error
                    EponSdkError("Multicast entry 0x%06x%06x not found\n",
                                 OAM_NTOHS(mcastEntry->da.lowHi.hi),
                                 OAM_NTOHL(mcastEntry->da.lowHi.low));

                    if (McastFdbEntryNumGet() == 0) //directly return error when mcast lib is empty
                    {
                        return -1;
                    }
                }
                pEntry += entrySize;
            }

            break;
        }

        default:
            break;
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the multicast vlan tag process for the port
///
/// \Param port Port to set
/// \param cfg  Configuration to set
///
/// \return
/// 0 if successful, fail otherwise
////////////////////////////////////////////////////////////////////////////////
int CtcMcastTagOpSet(TkOnuEthPort port, const CtcMcastTagOpCfg *cfg)
{
    int ret = 0;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return ret;
    }

    ret = McastTagOpSet(port, cfg->switchVlanNum, cfg->op, cfg->entry);

    return ret;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the multicast vlan tag process for the port
///
/// \Param port Port to get
/// \param cfg  Pointer to the configuration buffer to get
///
/// \return
/// The length of the configuration
////////////////////////////////////////////////////////////////////////////////
U8 CtcMcastTagOpGet(TkOnuEthPort port, CtcMcastTagOpCfg *cfg)
{
    U8 len = 0;
    U8 i = 0;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return len;
    }

    cfg->op = McastPortVlanOpGet(port);
    len += sizeof(cfg->op);

#ifdef CTC_MCAST_DEBUG
    McastDumpConfigInfo(port);
#endif

    if (cfg->op == McastVlanActTrans)
    {
        cfg->switchVlanNum = McastPortVlanSwitchNumGet(port);
        len += sizeof(cfg->switchVlanNum);

        for (i = 0; i < cfg->switchVlanNum; i++)
        {
            cfg->entry[i].eponVid = OAM_HTONS(McastPortEntryMcastVlanGet(port, i));
            len += sizeof(VlanTag);
            cfg->entry[i].iptvVid = OAM_HTONS(McastPortEntryUserVlanGet(port, i));
            len += sizeof(VlanTag);
        }
    }

    return len;
}

/*analogous to setCtcMcastVlanData in 6828 solution.
    only call this function in IGMP/MLD snooping mode. 
    the port is already converted by OamCtcPortToEth.
*/
int CtcMcastVlanSet(TkOnuEthPort port, U8 len, const CtcMcastVlanOpCfg *cfg, int TriggeredByMcGroup)
{
    int ret = 0;
    U8 vidNum = 0;
    U8 vlanOp = cfg->op;
    U16 *vlanId = (U16 *)cfg->vlan;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return ret;
    }

    if (TriggeredByMcGroup == FALSE && McastModeGet() == McastHostMode)
    {
        /* Nothing to do as this does not apply for CTC Host Controllable Mode */
        return -1;
    }

    if (len != 0)
    {
        vidNum = (len - sizeof(cfg->op)) / sizeof(VlanTag);
        ret = McastVlanTagSet(port, vidNum, vlanId, vlanOp);
    }

    return ret;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the multicast vlanfor the port
///
/// \Param port Port to get
/// \param cfg  Pointer to the configuration buffer to get
///
/// \return
/// The length of the configuration
////////////////////////////////////////////////////////////////////////////////
U8 CtcMcastVlanGet(TkOnuEthPort port, CtcMcastVlanOpCfg *cfg)
{
    U8 FAST len = 0;
    int FAST i;
    VlanTag *pVid = cfg->vlan;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return len;
    }

    cfg->op = McastVlanOpList;
    len += sizeof(cfg->op);

#ifdef CTC_MCAST_DEBUG
    McastDumpConfigInfo(port);
#endif

    for (i = 0; i < McastPortVidNumGet(port); i++)
    {
        pVid[i] = OAM_HTONS(McastPortVidGet(port, i));
        len += sizeof(VlanTag);
    }

    return len;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the multicast vlan
///
/// \Param port Port to set
/// \Param max  Maximum number of groups for the port
///
/// \return
/// TRUE if successful, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
//extern
int CtcMcastGroupMaxSet(TkOnuEthPort port, U8 max)
{
    int ret = 0;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return ret;
    }

    if (!CtcMcastIsSnoopingMode())
    {
        EponSdkError("Group Num Max only support for Snooping mode.\n");
        return -1;
    }

    if (max <= MAX_MCASTS_PER_PORT)
    {
        McastGroupMaxSet(port, max);
    }
    else
    {
        ret = -1;
    }

    return ret;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the multicast vlan
///
/// \Param port Port to get
///
/// \return
/// Maximum number of groups for the port
////////////////////////////////////////////////////////////////////////////////
//extern
U8 CtcMcastGroupMaxGet(TkOnuEthPort port)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        return McastGroupMaxGet(port);
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set the fast leave admin control
///
/// \Param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
int CtcMcastFastLeaveStateSet(CtcMcastFastLeaveState admin)
{
    UBOOL8 igmpFastLeaveEnable = 0;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return igmpFastLeaveEnable;
    }

    igmpFastLeaveEnable = (admin == CtcMcastFastLeaveEnable) ? 1 : 0;

    CtcMcastMcpdConfigUpdate(MCPD_IGMP_FAST_LEAVE, igmpFastLeaveEnable ? "1" : "0");
    CtcMcastMcpdConfigUpdate(MCPD_MLD_FAST_LEAVE, igmpFastLeaveEnable ? "1" : "0");
    McastFastLeaveEnableSet(igmpFastLeaveEnable);

    system("mcpctl reload");

    EponSdkNotice("fast leave state %d \n", admin);
    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the fast leave state
///
/// \Param None
///
/// \return
/// The current fast leave state
////////////////////////////////////////////////////////////////////////////////
//extern
CtcMcastFastLeaveState CtcMcastFastLeaveStateGet(void)
{
    U32 fastLeaveState = CtcMcastFastLeaveEnable;

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return fastLeaveState;
    }

    fastLeaveState = McastFastLeaveEnableGet() ? CtcMcastFastLeaveEnable : CtcMcastFastLeaveDisable;

    return fastLeaveState;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Set IP multicast control method: igmp/mld snooping or host controllable mode
///
/// \Param mode The new mode to set
///
/// \return
/// 0: success; other value: fail
////////////////////////////////////////////////////////////////////////////////
int CtcMcastSwitchSetMode(OamCtcMcastMode mode)
{
    int ret = 0;
    U8 port = 0;
    McastMode mcastMode = McastInvalidMode;

    EponSdkNotice("mode = %d", mode);

    if (EponDevGetOnuType() != EponOnuSfu)
    {
        EponSdkPrint("%s: this is SFU feature. not supported in HGU\n", __FUNCTION__);
        return 0;
    }

    if (mode > OamCtcMcastHostMode)
    {
        EponSdkError("Invalid Multicast Mode (%d)", mode);
        return -1;
    }

    if (McastModeGet() == mode)
    {
        return 0;
    }

    ret = McastConfigClear();
    if (ret)
    {
        EponSdkError("Multicast Config Clear Failed");
        return -1;
    }

    bcm_mcast_api_fdb_cleanup(-1);

    if (mode == OamCtcMcastIgmpMode)
    {
        mcastMode = McastIgmpMode;

        bcm_mcast_api_unregister(netlinkSnoopFd, 1);

        if (McastLookUpMethodGet() != iptv_lookup_method_group_ip_src_ip_vid)
        {
            McastLookUpMethodSet(iptv_lookup_method_group_ip_src_ip_vid);
        }
    }
    else
    {
        mcastMode = McastHostMode;

        bcm_mcast_api_register(netlinkSnoopFd, 1);

        McastSetUpStreamVlanTag();

        for (port = 0; port < UniCfgDbGetActivePortCount(); port++)
        {
            McastVlanDefaultUpdate(port);
        }
    }

    CtcMcastFastLeaveStateSet(CtcMcastFastLeaveDisable);

    McastModeSet(mcastMode);

    usleep(300 * 1000); //sleep 300ms, wait for netlink message finished
    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Get the IP multicast control method
///
/// \Param None
///
/// \return
/// The current IP multicast control method
////////////////////////////////////////////////////////////////////////////////
//extern
U8 CtcMcastSwitchGetMode(void)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        return McastModeGet();
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Return whether it is host control mode
///
/// \Param None
///
/// \return
/// TRUE if Yes, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
//extern
U8 CtcMcastIsHostCtrlMode(void)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        return (McastModeGet() == McastHostMode) ? 1 : 0;
    }

    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// \brief Return whether it is snooping mode
///
/// \Param None
///
/// \return
/// TRUE if Yes, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
//extern
U8 CtcMcastIsSnoopingMode(void)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        return (McastModeGet() == McastIgmpMode) ? 1 : 0;
    }

    return 1;
}

void CtcMcastTcCreate(void)
{
    CtcTcMcastWanInit();
    CtcTcMcastLanInit();
    CtcMcastUpdateConfig();
}

void CtcMcastUpdateConfig(void)
{
    int __unused_ret __attribute__((unused));
    CtcMcastMcpdConfigUpdate(MCPD_IGMP_SNOOPING_IF, CTC_TC_MCAST_BRIDGE);
    CtcMcastMcpdConfigUpdate(MCPD_MLD_SNOOPING_IF, CTC_TC_MCAST_BRIDGE);
    CtcMcastMcpdConfigUpdate(MCPD_IGMP_MCAST_IF, CTC_TC_MCAST_WAN);
    CtcMcastMcpdConfigUpdate(MCPD_MLD_MCAST_IF, CTC_TC_MCAST_WAN);
    __unused_ret = system("mcpctl reload");
}
////////////////////////////////////////////////////////////////////////////////
/// \brief Initialize the CTC multicast module
///
/// \Param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcMcastInit(void)
{
    if (EponDevGetOnuType() == EponOnuSfu)
    {
        McastInit();

        McastIngressFiltersSet(RDPA_FILTER_IGMP, rdpa_forward_action_host);

        McastIngressFiltersSet(RDPA_FILTER_MLD, rdpa_forward_action_host);

        CtcMcastSwitchSetMode(OamCtcMcastIgmpMode);

        CtcMcastFastLeaveStateSet(CtcMcastFastLeaveDisable);
#ifdef EPON_ENABLE_LINUXTC
        if (EponDevGetOnuType() == EponOnuSfu)
        {
            CtcMcastTcInterfaceCreate();
        }
#endif
        eponsdk_igmp_process_input_func = CtcMcastIgmpProcessInput;

        eponsdk_mld_process_input_func = CtcMcastMldProcessInput;
    }

    McastLookUpMethodSet(iptv_lookup_method_group_ip_src_ip_vid);
}

// End of File CtcMcast.c
