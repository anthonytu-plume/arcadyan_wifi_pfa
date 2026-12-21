/*
* <:copyright-BRCM:2022:proprietary:epon
* 
*    Copyright (c) 2022 Broadcom 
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

////////////////////////////////////////////////////////////////////////////////
/// \file CtcPortVlan.c
/// \brief China Telecom VLAN mode configuration module
///
///
////////////////////////////////////////////////////////////////////////////////

#include <string.h>
#include "TkOs.h"
#include "cms_dlist.h"
#include "cms_mem.h"
#include "PortCapability.h"
#include "CtcVlan.h"
#include "TkPlatform.h"
#include "ethswctl_api.h"
#include "EponDevInfo.h"
#include "UniConfigDb.h"
#include "Utils.h"
#include "VlanUtil_defs.h"

typedef struct
{
    U8 num_translate_entries;
    CtcVlanTranslatate xlate_entries[MAX_PERMITTED_VLANS];
} CtcVlanXlateEntries;

typedef struct
{
    U8 num_aggr_entries;
    EthernetVlanData aggregatedVlan;
    EthernetVlanData aggregate_vlans[MAX_PERMITTED_VLANS];
} CtcVlanN21AggrEntries;

typedef struct
{
    U8 mode;
    U16 default_tag_tpid;
    U16 default_tag_tci;
    U8 num_aggr_tables;
    union
    {
        CtcVlanTrunkEntries trunk_rules;
        CtcVlanXlateEntries xlate_tables;
        CtcVlanN21AggrEntries aggrN21_tables[MAX_PERMITTED_AG_GROUP];
    } vlanRules;
} CtcVlanRules;

static CtcVlanRules *uni_vlan_cfg = NULL;
static int ctcUniVlanCfgInited = 0;
/** Need to keep track of the ani side vlan which maybe used by multiple uni port.
 *  The first one is usually the last created one.
 */
typedef struct
{
    DlistNode dlist;
    UINT16 vlanId;   /**< vlan */
    UINT16 refCount; /**< refer count */
} AniVlanInfo;

/** aniVlanRefCountHead is the head of a linked list of AniVlanRefCount structs. */
DLIST_HEAD(aniVlanInfoHead);

typedef enum
{
    node_existed = 0,
    node_inserted,
    node_removed,
    node_notfound,
    node_opfailed
} AniVlanInfoOpRet;

static void getCtcVlanData(int port, U8 BULK *vlan, U32 *pOutLen);

static AniVlanInfoOpRet incAniVlanRefCount(UINT16 vlanId)
{
    AniVlanInfo *aniVlanInfo = NULL;
    UBOOL8 found = FALSE;

    dlist_for_each_entry(aniVlanInfo, &aniVlanInfoHead, dlist)
    {
        if (aniVlanInfo->vlanId == vlanId)
        {
            aniVlanInfo->refCount++;
            found = TRUE;
            break;
        }
    }

    if (found)
        return node_existed;

    /* allocate the struct to be added to the list */
    if ((aniVlanInfo = cmsMem_alloc(sizeof(AniVlanInfo), ALLOC_ZEROIZE)) == NULL)
    {
        EponSdkError("aniVlanInfo allocation failed");
        return node_opfailed;
    }
    else
    {
        aniVlanInfo->vlanId = vlanId;
        aniVlanInfo->refCount = 1;
        /* append this to the end of the list */
        dlist_prepend((DlistNode *)aniVlanInfo, &aniVlanInfoHead);
    }

    return node_inserted;
}

static AniVlanInfoOpRet decAniVlanRefCount(UINT16 vlanId)
{
    AniVlanInfo *aniVlanInfo = NULL;
    AniVlanInfoOpRet ret = node_notfound;

    dlist_for_each_entry(aniVlanInfo, &aniVlanInfoHead, dlist)
    {
        if (aniVlanInfo->vlanId == vlanId)
        {
            aniVlanInfo->refCount--;
            if (aniVlanInfo->refCount == 0)
            {
                dlist_unlink((DlistNode *)aniVlanInfo);
                cmsMem_free(aniVlanInfo);
                ret = node_removed;
            }
            else
            {
                ret = node_existed;
            }
            break;
        }
    }

    return ret;
}

static void showAniVlanInfo(void)
{
    AniVlanInfo *aniVlanInfo = NULL;

    EponSdkDebug("============showAniVlanInfo==============\n");
    dlist_for_each_entry(aniVlanInfo, &aniVlanInfoHead, dlist)
    {
        EponSdkDebug("vlan %u refcount %u\n", aniVlanInfo->vlanId, aniVlanInfo->refCount);
    }
}

static int tcQdiscConfig(UBOOL8 isAdd, const char *dev)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    if (isAdd && EponVlanTcQdiscExist(dev))
        return 0;

    snprintf(cmd, LINUX_CMD_LEN_MAX, "tc qdisc %s dev %s clsact", isAdd ? "add" : "delete", dev);
    return EponRunSystemCommand(cmd);
}

static int tcCreateRuleForFwdChain(const char *dev, UINT32 chainId)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};

    if (!chainId)
        return 0;

    snprintf(cmd, LINUX_CMD_LEN_MAX,
             "tc filter add dev %s ingress pref %u "
             "matchall action goto chain %u",
             dev, TC_QOS_PRI_BASE, chainId);

    return EponRunSystemCommand(cmd);
}

static int tcDeleteFwdChain(const char *dev, UINT32 chainId)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};
    int ret = 0;

    if (!chainId)
        return 0;

    snprintf(cmd, LINUX_CMD_LEN_MAX, "tc filter delete dev %s ingress pref %u", dev,
             TC_QOS_PRI_BASE);
    ret = EponRunSystemCommand(cmd);

    snprintf(cmd, LINUX_CMD_LEN_MAX, "tc chain delete dev %s ingress chain %u", dev, chainId);
    ret = EponRunSystemCommand(cmd);

    return ret;
}

/*
tc filter add dev eth0 ingress pri 60000 flower num_of_vlans 0 action mirred egress redirect dev eth0.0
tc filter add dev eth0 ingress pri 50000 flower num_of_vlans 1 vlan_id 0 action vlan pop mirred egress redirect dev eth0.0
*/
static int tcCreateDefaultTagRuleForVfrwdDev(const char *dev, const char *vfDev, UINT32 chainId)
{
    char cmd[LINUX_CMD_LEN_MAX] = {0};
    int ret = 0;

    snprintf(cmd, LINUX_CMD_LEN_MAX, "tc filter add dev %s ingress chain %u pref %d "
        "flower num_of_vlans 0 action mirred egress redirect dev %s",
        dev, chainId, TC_PRI_FOR_REDIRECT_RULE, vfDev);
    ret = EponRunSystemCommand(cmd);

    snprintf(cmd, LINUX_CMD_LEN_MAX, "tc filter add dev %s ingress chain %u pref %d "
        "flower num_of_vlans 1 vlan_id 0 action vlan pop mirred egress redirect dev %s",
        dev, chainId, TC_PRI_FOR_BASE_VLAN_DEV_RULE, vfDev);
    ret |= EponRunSystemCommand(cmd);

    return ret;
}

static int ipSetupBridge(const char *brDev, const char *uniVirtualDev,
                         const char *aniVirtualDev,
                         UBOOL8 isAniDevNewlyAdded)
{
    int ret = 0;

    if (uniVirtualDev)
    {
        ret |= ipSetDevMaster(uniVirtualDev, brDev);
        ipSetDevUpDown(uniVirtualDev, TRUE);
    }
    if ((aniVirtualDev) && (isAniDevNewlyAdded))
    {
        ret |= ipSetDevMaster(aniVirtualDev, brDev);
        ipSetDevUpDown(aniVirtualDev, TRUE);
    }

    return ret;
}

static int ipTeardownBridge(const char *brDev,
                            const char *uniVirtualDev,
                            const char *aniVirtualDev,
                            UBOOL8 isAniDevNewlyRemoved)
{
    int ret = 0;

    if (uniVirtualDev)
    {
        ret |= ipSetDevNoMaster(uniVirtualDev);
    }
    if ((aniVirtualDev) && (isAniDevNewlyRemoved))
    {
        ret |= ipSetDevNoMaster(aniVirtualDev);
    }

    return ret;
}

#define TRANSPARENT_USE_ANI_VLAN TRUE

/* When add an ani vlan, update the ports configuration which are transparent */
static void checkTransparentPortWhenCfgAniVlan(UINT32 aniVlanId, UBOOL8 isAdd)
{
    int i;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};

#if !defined(TRANSPARENT_USE_ANI_VLAN)
    return;
#endif

    snprintf(bridgeName, sizeof(bridgeName), "br%u", aniVlanId);

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        if (uni_vlan_cfg[i].mode == OamCtcVlanTransparent)
        {
            snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(i));
            snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, aniVlanId);
            if (isAdd)
            {
                ipCreateVlanDev(uniRealDevName, uniVirtualDevName, aniVlanId);
                ipSetupBridge(bridgeName, uniVirtualDevName, NULL, FALSE);
            }
            else
            {
                ipTeardownBridge(bridgeName, uniVirtualDevName, NULL, FALSE);
                ipDeleteVirtualDev(uniVirtualDevName);
            }
        }
    }
}

/* When a port is configured as transparent, check all ani vlans */
static void checkAniVlanWhenCfgTransparentPort(TkOnuEthPort uni_port, UBOOL8 isAdd)
{
    AniVlanInfo *aniVlanInfo = NULL;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    UINT32 vlanId = 0;

#if !defined(TRANSPARENT_USE_ANI_VLAN)
    return;
#endif

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));

    dlist_for_each_entry(aniVlanInfo, &aniVlanInfoHead, dlist)
    {
        EponSdkDebug("vlan %u refcount %u\n", aniVlanInfo->vlanId, aniVlanInfo->refCount);
        vlanId = aniVlanInfo->vlanId;
        if (vlanId == INVALID_VLAN_ID)
        {
            continue;
        }
        snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, vlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", vlanId);

        if (isAdd)
        {
            ipCreateVlanDev(uniRealDevName, uniVirtualDevName, vlanId);
            ipSetupBridge(bridgeName, uniVirtualDevName, NULL, FALSE);
        }
        else
        {
            ipTeardownBridge(bridgeName, uniVirtualDevName, NULL, FALSE);
            ipDeleteVirtualDev(uniVirtualDevName);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetInit - Enable Init mode
///
/// This function sets the current CTC VLAN mode to Init.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetInit(TkOnuEthPort uni_port)
{
    char uniRealDevName[IFNAMSIZ] = {0};

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    tcQdiscConfig(FALSE, uniRealDevName);
    ipSetupBridge(BASE_BRIDGE_NAME, uniRealDevName, NULL, FALSE);

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanClenUpInit - Cleanup the default rules from CMS
///
/// This function cleans the default rules for this LAN port.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanupInit(TkOnuEthPort uni_port)
{
    char uniRealDevName[IFNAMSIZ] = {0};

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    tcQdiscConfig(TRUE, uniRealDevName);

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetTransparent - Enable transparent mode
///
/// This function sets the current CTC VLAN mode to transparent.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetTransparent(TkOnuEthPort uni_port)
{
    char uniRealDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());
    EponSdkDebug("uni_port = %d, uniRealDevName %s aniRealDevName %s",
        uni_port, uniRealDevName, aniRealDevName);

    aniVlanInfoOpRet = incAniVlanRefCount(INVALID_VLAN_ID);
    if (aniVlanInfoOpRet == node_inserted)
    {
        ipSetupBridge(BASE_BRIDGE_NAME, uniRealDevName, aniRealDevName, TRUE);
    }
    else if (aniVlanInfoOpRet == node_existed)
    {
        ipSetupBridge(BASE_BRIDGE_NAME, uniRealDevName, aniRealDevName, FALSE);
    }
    checkAniVlanWhenCfgTransparentPort(uni_port, TRUE);
    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanClenUpTransparent - Disable transparent mode
///
/// This function cleans the CTC VLAN mode transparent configurations.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanupTransparent(TkOnuEthPort uni_port)
{
    char uniRealDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    aniVlanInfoOpRet = decAniVlanRefCount(INVALID_VLAN_ID);
    if (aniVlanInfoOpRet == node_removed)
    {
        ipTeardownBridge(BASE_BRIDGE_NAME, uniRealDevName, aniRealDevName, TRUE);
    }
    else
    {
        ipTeardownBridge(BASE_BRIDGE_NAME, uniRealDevName, aniRealDevName, FALSE);
    }

    checkAniVlanWhenCfgTransparentPort(uni_port, FALSE);

    showAniVlanInfo();

    return;
}

/*
For tag, translation, aggregation and trunck default vlan setup
*/
static void setupCtcDefVlan(TkOnuEthPort uni_port)
{
    UINT16 defaultVid = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    defaultVid = GET_VID(uni_vlan_cfg[uni_port].default_tag_tci);

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.0", uniRealDevName);

    EponSdkDebug("vlanid:0x%x", defaultVid);
    EponSdkDebug("uniRealDevName %s, uniVirtualDevName %s", uniRealDevName, uniVirtualDevName);

    ipCreateVfrwdDev(uniRealDevName, uniVirtualDevName);
    tcCreateDefaultTagRuleForVfrwdDev(uniRealDevName, uniVirtualDevName, TC_FWD_CHAIN_IDX);
    tcCreateRuleForFwdChain(uniRealDevName, TC_FWD_CHAIN_IDX);

    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());
    snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, defaultVid);
    snprintf(bridgeName, sizeof(bridgeName), "br%u", defaultVid);
    EponSdkDebug("aniVirtualDevName %s, bridgeName %s", aniVirtualDevName, bridgeName);

    aniVlanInfoOpRet = incAniVlanRefCount(defaultVid);
    if (aniVlanInfoOpRet == node_inserted)
    {
        ipCreateVlanDev(aniRealDevName, aniVirtualDevName, defaultVid);
        ipCreateBridge(bridgeName);
        ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
        checkTransparentPortWhenCfgAniVlan(defaultVid, TRUE);
    }
    else if (aniVlanInfoOpRet == node_existed)
    {
        ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
    }

    return;
}

/*
For tag, translation, aggregation and trunck default vlan teardown
*/
static void teardownCtcDefVlan(TkOnuEthPort uni_port)
{
    UINT16 defaultVid = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    defaultVid = GET_VID(uni_vlan_cfg[uni_port].default_tag_tci);

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.0", uniRealDevName);

    EponSdkDebug("vlanid:0x%x", defaultVid);
    EponSdkDebug("uniRealDevName %s, uniVirtualDevName %s", uniRealDevName, uniVirtualDevName);

    tcDeleteFwdChain(uniRealDevName, TC_FWD_CHAIN_IDX);

    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());
    snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, defaultVid);
    snprintf(bridgeName, sizeof(bridgeName), "br%u", defaultVid);
    EponSdkDebug("aniVirtualDevName %s, bridgeName %s", aniVirtualDevName, bridgeName);

    aniVlanInfoOpRet = decAniVlanRefCount(defaultVid);
    if (aniVlanInfoOpRet == node_removed)
    {
        checkTransparentPortWhenCfgAniVlan(defaultVid, FALSE);
        ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
        ipDeleteVirtualDev(aniVirtualDevName);
        ipDeleteVirtualDev(bridgeName);
    }
    else
    {
        ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
    }
    ipDeleteVirtualDev(uniVirtualDevName);
    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetTag - Enable VLAN tag mode
///
/// This function sets the current CTC VLAN mode to Tag
///
/// Parameters:
/// param port Port number, including EPON
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetTag(TkOnuEthPort uni_port, CtcOamVlanTag *pTagInfo)
{
    uni_vlan_cfg[uni_port].default_tag_tpid = OAM_NTOHS(pTagInfo->tag[0].type);
    uni_vlan_cfg[uni_port].default_tag_tci = OAM_NTOHS(pTagInfo->tag[0].tag);
    setupCtcDefVlan(uni_port);

    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanCleanUpTag - Disable VLAN tag mode
///
/// This function cleans the CTC VLAN mode tag configurations
///
// Parameters:
/// \param port Port number, including EPON
///
/// \return
/// True if operation was successful
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanUpTag(TkOnuEthPort uni_port)
{
    teardownCtcDefVlan(uni_port);
    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetTranslation - Enable translation mode
///
/// This function sets the current CTC VLAN mode to transparent.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetTranslation(TkOnuEthPort uni_port,
                                  CtcOamVlanTranslate *pVlanXlateEntry,
                                  U16 size)
{
    U32 entries;
    unsigned int i;
    UINT16 fromVlanId = 0;
    UINT16 toVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    entries = ((size - 4) / (sizeof(EthernetVlanData) * 2));
    if (entries > MAX_PERMITTED_VLANS)
    {
        EponSdkError("entries exceeds MAX_PERMITTED_VLANS\n");
        return;
    }

    uni_vlan_cfg[uni_port].default_tag_tpid = OAM_NTOHS(pVlanXlateEntry->defaultVlan.type);
    uni_vlan_cfg[uni_port].default_tag_tci = OAM_NTOHS(pVlanXlateEntry->defaultVlan.tag);
    uni_vlan_cfg[uni_port].vlanRules.xlate_tables.num_translate_entries = entries;

    setupCtcDefVlan(uni_port);

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    for (i = 0; i < entries; i++)
    {
        fromVlanId = GET_VID(OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].fromVid.tag));
        toVlanId = GET_VID(OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].toVid.tag));

        snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, fromVlanId);
        ipCreateVlanDev(uniRealDevName, uniVirtualDevName, fromVlanId);

        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, toVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", toVlanId);

        aniVlanInfoOpRet = incAniVlanRefCount(toVlanId);
        if (aniVlanInfoOpRet == node_inserted)
        {
            ipCreateVlanDev(aniRealDevName, aniVirtualDevName, toVlanId);

            ipCreateBridge(bridgeName);
            ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
            checkTransparentPortWhenCfgAniVlan(toVlanId, TRUE);
        }
        else if (aniVlanInfoOpRet == node_existed)
        {
            ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
        }

        uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].fromVid.tag =
            OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].fromVid.tag);
        uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].fromVid.type =
            OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].fromVid.type);
        uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].toVid.tag =
            OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].toVid.tag);
        uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].toVid.type =
            OAM_NTOHS(pVlanXlateEntry->vlanTranslateArry[i].toVid.type);
    }
    showAniVlanInfo();
}

////////////////////////////////////////////////////////////////////////////////
/// CtcCleanupTranslation - Disable VLAN tag mode
///
/// This function cleans the current CTC VLAN Translation configurations.
///
/// Parameters:
/// param port Port number, including EPON
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanupTranslation(TkOnuEthPort uni_port)
{
    U32 entries;
    unsigned int i;
    UINT16 fromVlanId = 0;
    UINT16 toVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    teardownCtcDefVlan(uni_port);

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    entries = uni_vlan_cfg[uni_port].vlanRules.xlate_tables.num_translate_entries;
    for (i = 0; i < entries; i++)
    {
        fromVlanId = GET_VID(uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].fromVid.tag);
        snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, fromVlanId);
        ipSetDevNoMaster(uniVirtualDevName);

        toVlanId = GET_VID(uni_vlan_cfg[uni_port].vlanRules.xlate_tables.xlate_entries[i].toVid.tag);
        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, toVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", toVlanId);

        aniVlanInfoOpRet = decAniVlanRefCount(toVlanId);
        if (aniVlanInfoOpRet == node_removed)
        {
            checkTransparentPortWhenCfgAniVlan(toVlanId, FALSE);
            ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
            ipDeleteVirtualDev(aniVirtualDevName);
            ipDeleteVirtualDev(bridgeName);
        }
        else
        {
            ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
        }

        ipDeleteVirtualDev(uniVirtualDevName);
    }
    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetAggregation - Enable aggregation mode
///
/// This function sets the current CTC VLAN mode to aggregation.
///
// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetAggregation(TkOnuEthPort uni_port, CtcOamVlanN21Translate *pVlanN21XlateEntry)
{
    U32 entries;
    unsigned int i, j;
    UINT16 fromVlanId = 0;
    UINT16 toVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;
    UBOOL8 flag;

    CtcOamVlanN21Table *pVlanN21Table = (CtcOamVlanN21Table *)pVlanN21XlateEntry->vlanAggrTable;

    uni_vlan_cfg[uni_port].default_tag_tpid = OAM_NTOHS(pVlanN21XlateEntry->defaultVlan.type);
    uni_vlan_cfg[uni_port].default_tag_tci = OAM_NTOHS(pVlanN21XlateEntry->defaultVlan.tag);
    uni_vlan_cfg[uni_port].num_aggr_tables = OAM_NTOHS(pVlanN21XlateEntry->numVlanAggrTables);

    setupCtcDefVlan(uni_port);

    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    for (j = 0; j < uni_vlan_cfg[uni_port].num_aggr_tables; j++)
    {
        entries = OAM_NTOHS(pVlanN21Table->numAggrEntries);

        uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[j].num_aggr_entries = entries;
        uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[j].aggregatedVlan.tag =
            OAM_NTOHS(pVlanN21Table->aggregatedVlan.tag);
        uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[j].aggregatedVlan.type =
            OAM_NTOHS(pVlanN21Table->aggregatedVlan.type);

        toVlanId = GET_VID(OAM_NTOHS(pVlanN21Table->aggregatedVlan.tag));
        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, toVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", toVlanId);

        aniVlanInfoOpRet = incAniVlanRefCount(toVlanId);
        if (aniVlanInfoOpRet == node_inserted)
        {
            ipCreateVlanDev(aniRealDevName, aniVirtualDevName, toVlanId);
            ipCreateBridge(bridgeName);
        }

        for (i = 0; i < entries; i++)
        {
            flag = ((aniVlanInfoOpRet == node_inserted) && (i == 0));
            fromVlanId = GET_VID(OAM_NTOHS(pVlanN21Table->vlanAggrArry[i].tag));
            snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, fromVlanId);

            ipCreateVlanDev(uniRealDevName, uniVirtualDevName, fromVlanId);
            ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, flag);

            /* Save the aggregation rules */
            uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[j].aggregate_vlans[i].tag =
                OAM_NTOHS(pVlanN21Table->vlanAggrArry[i].tag);
            uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[j].aggregate_vlans[i].type =
                OAM_NTOHS(pVlanN21Table->vlanAggrArry[i].type);
        }
        //point to the next table
        pVlanN21Table = (CtcOamVlanN21Table *)(((U8 *)pVlanN21Table) + 6 + (4 * entries));
        checkTransparentPortWhenCfgAniVlan(toVlanId, TRUE);
    }
    showAniVlanInfo();
    return;
}
////////////////////////////////////////////////////////////////////////////////
/// CtcCleanupAggregation - Disable VLAN tag mode
///
/// This function cleans the CTC VLAN mode Aggregation configurations.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanupAggregation(TkOnuEthPort uni_port)
{
    U32 num_aggr_tables, num_aggr_entries;
    unsigned int i, j;
    UINT16 aggVlanId = 0;
    UINT16 toVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;
    UBOOL8 flag;

    teardownCtcDefVlan(uni_port);
    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    num_aggr_tables = uni_vlan_cfg[uni_port].num_aggr_tables;
    for (i = 0; i < num_aggr_tables; i++)
    {
        toVlanId = GET_VID(uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[i].aggregatedVlan.tag);
        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, toVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", toVlanId);

        aniVlanInfoOpRet = decAniVlanRefCount(toVlanId);

        num_aggr_entries = uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[i].num_aggr_entries;
        for (j = 0; j < num_aggr_entries; j++)
        {
            flag = ((aniVlanInfoOpRet == node_removed) && (i==0));
            aggVlanId = GET_VID(uni_vlan_cfg[uni_port].vlanRules.aggrN21_tables[i].aggregate_vlans[j].tag);
            snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, aggVlanId);

            EponSdkDebug("uni_port = %d, uniRealDevName %s, uniVirtualDevName %s",
                uni_port, uniRealDevName, uniVirtualDevName);

            ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, flag);
            ipDeleteVirtualDev(uniVirtualDevName);
        }
        if (aniVlanInfoOpRet == node_removed)
        {
            checkTransparentPortWhenCfgAniVlan(toVlanId, FALSE);
            ipDeleteVirtualDev(aniVirtualDevName);
            ipDeleteVirtualDev(bridgeName);
        }
    }
    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanSetTrunk - Enable trunk mode
///
/// This function sets the current CTC VLAN mode to trunk.
///
/// Parameters:
/// param port Port number
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanSetTrunk(TkOnuEthPort uni_port, CtcOamVlanTrunk *pVlanTrunkEntry, U16 size)
{
    U32 entries;
    unsigned int i;
    UINT16 trunkVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    entries = (size / sizeof(EthernetVlanData)) - 1;

    /* Save the vlan tag mode info */
    uni_vlan_cfg[uni_port].default_tag_tpid = OAM_NTOHS(pVlanTrunkEntry->defaultVlan.type);
    uni_vlan_cfg[uni_port].default_tag_tci = OAM_NTOHS(pVlanTrunkEntry->defaultVlan.tag);
    uni_vlan_cfg[uni_port].vlanRules.trunk_rules.num_permitted_vlans = entries;

    setupCtcDefVlan(uni_port);
    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    for (i = 0; i < entries; i++)
    {
        trunkVlanId = GET_VID(OAM_NTOHS(pVlanTrunkEntry->vlanTrunkArry[i].tag));

        snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, trunkVlanId);
        ipCreateVlanDev(uniRealDevName, uniVirtualDevName, trunkVlanId);

        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, trunkVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", trunkVlanId);

        aniVlanInfoOpRet = incAniVlanRefCount(trunkVlanId);
        if (aniVlanInfoOpRet == node_inserted)
        {
            ipCreateVlanDev(aniRealDevName, aniVirtualDevName, trunkVlanId);
            ipCreateBridge(bridgeName);

            ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
            checkTransparentPortWhenCfgAniVlan(trunkVlanId, TRUE);
        }
        else if (aniVlanInfoOpRet == node_existed)
        {
            ipSetupBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
        }

        uni_vlan_cfg[uni_port].vlanRules.trunk_rules.permitted_vlans[i].tag =
            OAM_NTOHS(pVlanTrunkEntry->vlanTrunkArry[i].tag);
        uni_vlan_cfg[uni_port].vlanRules.trunk_rules.permitted_vlans[i].type =
            OAM_NTOHS(pVlanTrunkEntry->vlanTrunkArry[i].type);
    }

    showAniVlanInfo();
    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcCleanupTrunk - Disable VLAN tag mode
///
/// This function cleans the current CTC VLAN mode Trunck configurations.
///
/// Parameters:
/// param port Port number, including EPON
///
/// return
/// void
////////////////////////////////////////////////////////////////////////////////
static void CtcVlanCleanupTrunk(TkOnuEthPort uni_port)
{
    U32 entries;
    unsigned int i;
    UINT16 trunkVlanId = 0;
    char uniRealDevName[IFNAMSIZ] = {0};
    char uniVirtualDevName[IFNAMSIZ] = {0};
    char aniRealDevName[IFNAMSIZ] = {0};
    char aniVirtualDevName[IFNAMSIZ] = {0};
    char bridgeName[IFNAMSIZ] = {0};
    AniVlanInfoOpRet aniVlanInfoOpRet = node_opfailed;

    teardownCtcDefVlan(uni_port);
    snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(uni_port));
    snprintf(aniRealDevName, sizeof(aniRealDevName), "%s", EponGetEponRealIfName());

    entries = uni_vlan_cfg[uni_port].vlanRules.trunk_rules.num_permitted_vlans;
    for (i = 0; i < entries; i++)
    {
        trunkVlanId = GET_VID(uni_vlan_cfg[uni_port].vlanRules.trunk_rules.permitted_vlans[i].tag);

        snprintf(uniVirtualDevName, sizeof(uniVirtualDevName), "%s.%u", uniRealDevName, trunkVlanId);
        snprintf(aniVirtualDevName, sizeof(aniVirtualDevName), "%s.%u", aniRealDevName, trunkVlanId);
        snprintf(bridgeName, sizeof(bridgeName), "br%u", trunkVlanId);

        aniVlanInfoOpRet = decAniVlanRefCount(trunkVlanId);
        if (aniVlanInfoOpRet == node_removed)
        {
            checkTransparentPortWhenCfgAniVlan(trunkVlanId, FALSE);
            ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, TRUE);
            ipDeleteVirtualDev(aniVirtualDevName);
            ipDeleteVirtualDev(bridgeName);
        }
        else
        {
            ipTeardownBridge(bridgeName, uniVirtualDevName, aniVirtualDevName, FALSE);
        }

        ipDeleteVirtualDev(uniVirtualDevName);
    }
    showAniVlanInfo();

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanTranslateCfgCheck - Check if the CTC VLAN Translate config is valid
///
// Parameters:
/// \param vlan CTC VLAN translation mode data
/// \param size Size of optional data in bytes
///
/// \return
/// TRUE if configuration is valid, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
static BOOL CtcVlanTranslateCfgCheck(EthernetVlanData *provData, U16 size)
{
    U8 i;
    U8 j;
    U8 entries;
    CtcVlanTranslatate *vlanData;
    EthernetVlanData *DefaultVlan;

    entries = ((size / sizeof(EthernetVlanData)) - 1) / 2;
    vlanData = (CtcVlanTranslatate *)&(provData[1]);

    DefaultVlan = (EthernetVlanData *)&(provData[0]);
    if (OAM_NTOHS(DefaultVlan->type) == 0 && OAM_NTOHS(DefaultVlan->tag) == 0)
    {
        // bad oam
        return FALSE;
    }

    if (size != (sizeof(EthernetVlanData) + (entries * 2 * sizeof(EthernetVlanData))))
    {
        // Malformed VLAN Translate request
        return FALSE;
    }

    if (!entries)
    {
        return TRUE;
    }

    // Weed out duplicate Input VLAN configuration
    for (i = 0; i < (entries - 1); ++i)
    {
        for (j = (i + 1); j < entries; ++j)
        {
            if (OAM_NTOHS(vlanData[i].fromVid.tag) == OAM_NTOHS(vlanData[j].fromVid.tag))
            {
                return FALSE;
            }
        }
    }

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanAggregationCfgCheck - Check if the CTC VLAN aggregation config is valid
///
/// Parameters:
/// \param vlan CTC VLAN translation mode data
/// \param size Size of optional data in bytes
///
/// \return
/// TRUE if configuration is valid, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
static BOOL CtcVlanAggregationCfgCheck(U8 const *provData, U16 size)
{
    U8 i;
    U8 j;
    U8 Cvidnum = 0;
    CtcOamVlanN21Table *vlanData;
    CtcOamVlanN21Translate *OamCtcVlanAgg = (CtcOamVlanN21Translate *)provData;
    U16 remaining;
    U32 table_size;

    //check default VLAN
    if (size < sizeof(EthernetVlanData) + sizeof(U16))
    {
        return FALSE;
    }

    //check group number
    if (OAM_NTOHS(OamCtcVlanAgg->numVlanAggrTables) > MAX_PERMITTED_AG_GROUP)
    {
        return FALSE;
    }

    remaining = size - (U16)(sizeof(EthernetVlanData) + sizeof(U16));

    vlanData = (CtcOamVlanN21Table *)(OamCtcVlanAgg->vlanAggrTable);
    for (i = 0; i < OAM_NTOHS(OamCtcVlanAgg->numVlanAggrTables); i++)
    {
        if (remaining < sizeof(U16) + sizeof(EthernetVlanData))
        {
            return FALSE;
        }

        table_size = sizeof(U16) + (sizeof(EthernetVlanData) * ((U32)OAM_NTOHS(vlanData->numAggrEntries) + 1));
        if (table_size > remaining)
        {
            return FALSE;
        }

        Cvidnum += OAM_NTOHS(vlanData->numAggrEntries);
        //check per group entry number and SVID if valid
        if ((OAM_NTOHS(vlanData->numAggrEntries) > MAX_PERMITTED_VLANS) ||
            (OAM_NTOHS(vlanData->aggregatedVlan.type) != EthertypeCvlan))
        {
            return FALSE;
        }

        for (j = 0; j < OAM_NTOHS(vlanData->numAggrEntries); j++)
        {
            //check entry CVID if valid
            if (OAM_NTOHS(vlanData->vlanAggrArry[j].type) != EthertypeCvlan)
            {
                return FALSE;
            }
        }

        vlanData = (CtcOamVlanN21Table *)((U8 *)vlanData + table_size);
        remaining -= (U16)table_size;
    }

    //all CVID can not more than MAX_PERMITTED_VLANS
    if (Cvidnum > MAX_PERMITTED_VLANS)
    {
        return FALSE;
    }

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanTrunkCheck - Check if the CTC VLAN Trunk config is valid
///
/// Parameters:
/// param size Size of optional data in bytes
///
/// return
/// TRUE if configuration is valid, FALSE otherwise
////////////////////////////////////////////////////////////////////////////////
static BOOL CtcVlanTrunkCheck(U16 size)
{
    U8 entries;

    entries = (size / sizeof(EthernetVlanData)) - 1;

    if (size != (sizeof(EthernetVlanData) + (entries * sizeof(EthernetVlanData))))
    {
        // Malformed VLAN Trunk request
        return FALSE;
    }
    if (entries > MAX_PERMITTED_VLANS)
    {
        EponSdkError("entries (%d) exceeds MAX_PERMITTED_VLANS", entries);
        return FALSE;
    }

    return TRUE;
}

static void cleanUpPreviousMode(TkOnuEthPort uni_port)
{
    OamCtcVlanMode mode = CtcVlanGetMode(uni_port);

    EponSdkDebug("clean up old vlan mode %d", mode);

    /* Set the new mode and rules */
    switch (mode)
    {
        case OamCtcVlanInit:
            CtcVlanCleanupInit(uni_port);
            break;

        case OamCtcVlanTransparent:
            CtcVlanCleanupTransparent(uni_port);
            break;

        case OamCtcVlanTag:
            CtcVlanCleanUpTag(uni_port);
            break;

        case OamCtcVlanTranslation:
            CtcVlanCleanupTranslation(uni_port);
            break;

        case OamCtcVlanAggregation:
            CtcVlanCleanupAggregation(uni_port);
            break;

        case OamCtcVlanTrunk:
            CtcVlanCleanupTrunk(uni_port);
            break;
        default:
            EponSdkError("unkown vlan mode 0x%x", mode);
            break;
    }
    return;
}

static BOOL checkCtcVlanModeConfig(TkOnuEthPort uni_port,
                                   OamCtcVlanMode mode,
                                   const U8 BULK *provData,
                                   U16 size)
{
    if (!ctcUniVlanCfgInited)
    {
        EponSdkError("uni_vlan_cfg not inited.");
        return FALSE;
    }

    if ((uni_port >= UniCfgDbGetActivePortCount()))
    {
        EponSdkError("Invalid port: Given uni_port = %d", uni_port);
        return FALSE;
    }

    if (strlen(EponGetUniRealIfName(uni_port)) == 0 ||
        !strcmp(EponGetUniRealIfName(uni_port), "NULL"))
    {
        EponSdkError("Invalid port name: Given uni_port = %d", uni_port);
        return FALSE;
    }

    if (mode > OamCtcVlanInit)
    {
        EponSdkError("Invalid Vlan Mode = %d", mode);
        return FALSE;
    }

    //check parameter
    if ((mode == OamCtcVlanTranslation) &&
        (((size / sizeof(EthernetVlanData)) > (MAX_PERMITTED_VLANS * 2 + 1)) ||
         (!CtcVlanTranslateCfgCheck((EthernetVlanData BULK *)provData, size - 1))))
    {
        return FALSE;
    }
    else if ((mode == OamCtcVlanAggregation) && (!CtcVlanAggregationCfgCheck(provData, size - 1)))
    {
        return FALSE;
    }
    else if ((mode == OamCtcVlanTrunk) && (!CtcVlanTrunkCheck(size - 1)))
    {
        return FALSE;
    }
    else if ((mode == OamCtcVlanTransparent) && (size != 1))
    {
        return FALSE;
    }
    else if ((mode == OamCtcVlanTag) && (size != 1 + sizeof(EthernetVlanData)))
    {
        return FALSE;
    }

    //Return directly if configuration is the same as existing one
    {
        U32 len = 0;
        unsigned char tmp[OamMaxTlvLength];
        getCtcVlanData(uni_port, tmp, &len);

        if ((mode == CtcVlanGetMode(uni_port)) && 
            (len == size) &&
            ((OamCtcVlanInit == mode) ||
             (OamCtcVlanTransparent == mode) ||
             (!memcmp(tmp, provData, len))))
        {
            return TRUE;
        }
    }

    return TRUE;
}

UBOOL8 CtcVlanSetMode(TkOnuEthPort uni_port,
                      OamCtcVlanMode mode,
                      const U8 BULK *provData,
                      U16 size)
{
    EponSdkDebug("uni_port = %d, mode = %d, size = 0x%x", uni_port, mode, size);

    if (!checkCtcVlanModeConfig(uni_port, mode, provData, size))
    {
        return FALSE;
    }

    if (EponDevGetOnuType() == EponOnuSfu)
    {
        cleanUpPreviousMode(uni_port);

        memset(&(uni_vlan_cfg[uni_port]), 0, sizeof(CtcVlanRules));
        uni_vlan_cfg[uni_port].mode = mode;

        /* Set the new mode and rules */
        switch (mode)
        {
            case OamCtcVlanInit:
                CtcVlanSetInit(uni_port);
                break;

            case OamCtcVlanTransparent:
                CtcVlanSetTransparent(uni_port);
                break;

            case OamCtcVlanTag:
                CtcVlanSetTag(uni_port, (CtcOamVlanTag *)provData);
                break;

            case OamCtcVlanTranslation:
                CtcVlanSetTranslation(uni_port, (CtcOamVlanTranslate *)provData, size);
                break;

            case OamCtcVlanAggregation:
                CtcVlanSetAggregation(uni_port, (CtcOamVlanN21Translate *)provData);
                break;

            case OamCtcVlanTrunk:
                CtcVlanSetTrunk(uni_port, (CtcOamVlanTrunk *)provData, size);
                break;
            default:
                EponSdkError("unkown vlan mode 0x%x", mode);
                break;
        }
    }

    return TRUE;
}

static void getCtcVlanData(int port, U8 BULK *vlan, U32 *pOutLen)
{
    unsigned int size = 0, i, j;
    CtcOamVlanEntry *pVlan = (CtcOamVlanEntry *)vlan;

    size = sizeof(uni_vlan_cfg[port].mode);

    switch (uni_vlan_cfg[port].mode)
    {
        case OamCtcVlanTag:
        {
            EthernetVlanData *pTag = (EthernetVlanData *)pVlan->CtcOamVlanData;

            pTag->type = OAM_HTONS(uni_vlan_cfg[port].default_tag_tpid);
            pTag->tag = OAM_HTONS(uni_vlan_cfg[port].default_tag_tci);

            size += sizeof(EthernetVlanData);
        }
        break;

        case OamCtcVlanTranslation:
        {
            CtcOamVlanTranslate *pVlanXlateEntry = (CtcOamVlanTranslate *)pVlan->CtcOamVlanData;

            pVlanXlateEntry->defaultVlan.type = OAM_HTONS(uni_vlan_cfg[port].default_tag_tpid);
            pVlanXlateEntry->defaultVlan.tag = OAM_HTONS(uni_vlan_cfg[port].default_tag_tci);
            size += sizeof(EthernetVlanData);

            //EponSdkPrint("Number of Entries = %d \n",
            //             (unsigned int)uni_vlan_cfg[port].vlanRules.xlate_tables.num_translate_entries);

            for (i = 0; i < uni_vlan_cfg[port].vlanRules.xlate_tables.num_translate_entries; i++)
            {
                pVlanXlateEntry->vlanTranslateArry[i].fromVid.tag = 
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.xlate_tables.xlate_entries[i].fromVid.tag);
                pVlanXlateEntry->vlanTranslateArry[i].fromVid.type = 
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.xlate_tables.xlate_entries[i].fromVid.type);
                pVlanXlateEntry->vlanTranslateArry[i].toVid.tag = 
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.xlate_tables.xlate_entries[i].toVid.tag);
                pVlanXlateEntry->vlanTranslateArry[i].toVid.type = 
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.xlate_tables.xlate_entries[i].toVid.type);
            }
            size += (sizeof(CtcVlanTranslatate) *
                     uni_vlan_cfg[port].vlanRules.xlate_tables.num_translate_entries);
        }
        break;

        case OamCtcVlanAggregation:
        {
            CtcOamVlanN21Translate *pVlanN21XlateEntry = (CtcOamVlanN21Translate *)pVlan->CtcOamVlanData;
            CtcOamVlanN21Table *pVlanN21Table = (CtcOamVlanN21Table *)pVlanN21XlateEntry->vlanAggrTable;
            unsigned int tmpSize;

            pVlanN21XlateEntry->numVlanAggrTables = OAM_HTONS((U16)uni_vlan_cfg[port].num_aggr_tables);
            size += sizeof(pVlanN21XlateEntry->numVlanAggrTables);

            pVlanN21XlateEntry->defaultVlan.type = OAM_HTONS(uni_vlan_cfg[port].default_tag_tpid);
            pVlanN21XlateEntry->defaultVlan.tag = OAM_HTONS(uni_vlan_cfg[port].default_tag_tci);
            size += sizeof(EthernetVlanData);

            //EponSdkPrint("Number of Tables = %d \n", (unsigned int)uni_vlan_cfg[port].num_aggr_tables);
            for (j = 0; j < uni_vlan_cfg[port].num_aggr_tables; j++)
            {
                tmpSize = 0;
                pVlanN21Table->numAggrEntries = OAM_HTONS((U16)uni_vlan_cfg[port].vlanRules.aggrN21_tables[j].num_aggr_entries);
                tmpSize += sizeof(pVlanN21Table->numAggrEntries);

                pVlanN21Table->aggregatedVlan.tag =
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.aggrN21_tables[j].aggregatedVlan.tag);
                pVlanN21Table->aggregatedVlan.type =
                    OAM_HTONS(uni_vlan_cfg[port].vlanRules.aggrN21_tables[j].aggregatedVlan.type);
                tmpSize += sizeof(EthernetVlanData);

                //EponSdkPrint("Number of Entries = %d \n", (unsigned int)pVlanN21Table->numAggrEntries);
                for (i = 0; i < OAM_NTOHS(pVlanN21Table->numAggrEntries); i++)
                {
                    pVlanN21Table->vlanAggrArry[i].tag = 
                        OAM_HTONS(uni_vlan_cfg[port].vlanRules.aggrN21_tables[j].aggregate_vlans[i].tag);
                    pVlanN21Table->vlanAggrArry[i].type = 
                        OAM_HTONS(uni_vlan_cfg[port].vlanRules.aggrN21_tables[j].aggregate_vlans[i].type);
                }
                tmpSize += (sizeof(EthernetVlanData) * OAM_NTOHS(pVlanN21Table->numAggrEntries));
                pVlanN21Table = (CtcOamVlanN21Table *)(((U8 *)pVlanN21Table) + tmpSize);
                size += tmpSize;
            }
        }
        break;

        case OamCtcVlanTrunk:
        {
            CtcOamVlanTrunk *pVlanTrunkEntry = (CtcOamVlanTrunk *)pVlan->CtcOamVlanData;
            EthernetVlanData *pVlanTrunkTable = (EthernetVlanData *)pVlanTrunkEntry->vlanTrunkArry;

            pVlanTrunkEntry->defaultVlan.type = OAM_HTONS(uni_vlan_cfg[port].default_tag_tpid);
            pVlanTrunkEntry->defaultVlan.tag = OAM_HTONS(uni_vlan_cfg[port].default_tag_tci);
            size += sizeof(EthernetVlanData);

            for (i = 0; i < uni_vlan_cfg[port].vlanRules.trunk_rules.num_permitted_vlans; i++)
            {
                pVlanTrunkTable[i].type = OAM_HTONS(uni_vlan_cfg[port].vlanRules.trunk_rules.permitted_vlans[i].type);
                pVlanTrunkTable[i].tag = OAM_HTONS(uni_vlan_cfg[port].vlanRules.trunk_rules.permitted_vlans[i].tag);
                size += sizeof(EthernetVlanData);
            }
        }
        break;

        default:
            break;
    }

    *pOutLen = size;

    return;
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanGetMode - Get the currently provisioned VLAN mode
///
/// This function returns the currently provisioned CTC VLAN mode.
///
// Parameters:
/// \param port Port number, including EPON
///
/// \return
/// Active VLAN mode
////////////////////////////////////////////////////////////////////////////////
//extern
OamCtcVlanMode CtcVlanGetMode(TkOnuEthPort uni_port)
{
    if (!ctcUniVlanCfgInited)
    {
        EponSdkError("uni_vlan_cfg not inited.");
        return OamCtcVlanTransparent;
    }

    if ((uni_port >= UniCfgDbGetActivePortCount()))
    {
        EponSdkError("Invalid port: Given uni_port = %d", uni_port);
        return OamCtcVlanTransparent;
    }

    EponSdkDebug("mode = %d", uni_vlan_cfg[uni_port].mode);
    return uni_vlan_cfg[uni_port].mode;
} // CtcVlanGetMode

U16 CtcVlanGetData(TkOnuEthPort port, U8 BULK *vlan)
{
    EponSdkDebug("port = %d", port);
    U32 pOutLen = 0;

    if (!ctcUniVlanCfgInited)
    {
        EponSdkError("uni_vlan_cfg not inited.");
        return 0;
    }

    if ((port >= UniCfgDbGetActivePortCount()))
    {
        EponSdkError("Invalid port: Given uni_port = %d", port);
        return 0;
    }

    getCtcVlanData(port, vlan, &pOutLen);
    EponSdkDebug("pOutLen = %d", pOutLen);

    return pOutLen;
}

void CtcVlanProcessWanService(UBOOL8 enable)
{
    int i;
    OamCtcVlanMode vlanMode;
    static UBOOL8 isFirstEnable = TRUE;
    char uniRealDevName[IFNAMSIZ] = {0};

    if (enable && isFirstEnable)
    {
        isFirstEnable = FALSE;
        for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
        {
            snprintf(uniRealDevName, sizeof(uniRealDevName), "%s", EponGetUniRealIfName(i));
            tcQdiscConfig(FALSE, uniRealDevName);
        }
    }

    vlanMode = enable ? OamCtcVlanTransparent : OamCtcVlanInit;
    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        CtcVlanSetMode(i, vlanMode, NULL, 1);
    }

    tcQdiscConfig(enable ? TRUE : FALSE, EponGetEponRealIfName());
}

////////////////////////////////////////////////////////////////////////////////
/// CtcVlanInit - Initialize CTC VLAN mode
///
/// This function starts up the CTC VLAN provisioning if there are CTC Port
/// VLAN records in NVS.
///
// Parameters:
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcVlanInit(void)
{
    int i;
    EponSdkDebug("enter");

    if (!ctcUniVlanCfgInited)
    {
        uni_vlan_cfg = (CtcVlanRules *)calloc(EponDevUniPortNum, sizeof(CtcVlanRules));
        if (uni_vlan_cfg == NULL)
        {
            EponSdkError("no memory for uni_vlan_cfg!\n");
            return;
        }

        ctcUniVlanCfgInited = 1;
    }

    for (i = 0; i < UniCfgDbGetActivePortCount(); i++)
    {
        uni_vlan_cfg[i].mode = OamCtcVlanInit;
    }
}

// End of File CtcPortVlan.c
