/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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
/// \file MacLearning.c
/// \brief Generic interface for MAC address learning configuration
/// \author Jason Armstrong
/// \date August 31, 2010
///
/// This module is a generic interface for configuration of MAC address
/// learning.  Any module implementing this interface needs to implement every
/// function defined within.  Storage of provisioned values is up to the
/// implementor.
////////////////////////////////////////////////////////////////////////////////
#include <string.h>
#include <errno.h>
#include <linux/sockios.h>
#include <sys/ioctl.h>
#include "TkOs.h"
#include "Teknovus.h"
#include "Ethernet.h"
#include "PortCapability.h"
#include "MacLearning.h"
#include "EponDevInfo.h"
#include "cms_util.h"
#include <net/if.h>
#include "user_api.h"
#include <linux/if_bridge.h>
#include "ethswctl_api.h"
#include "maclimit_api.h"
#include <bridgeutil.h>

#define MacLearnSaSearch        0
#define MacLearnDaSearch        1
#define MacLearnSrchUpdateMap   1
#define MacLearnAgeTime         15      /* 2^15*10ms, approximately 5:46 */
#define MacLearnPriority        3
#define MacLearnDropVid         0xFFF

#define MirrorPriority 1 /* warning!, should define the same as value defined in Mirror.c */
#define MacLocalSwitchPriority (MirrorPriority+1)/* less than Mirror priority */
#define MacFloodPriority        2

#define MacLearnOnuMacDef       2048
#define MacLearnMaxMacDef       512
#define MacLearnMinMacDef       64

#define MacLearnCtcOamDefaultMacAgingTime      0x0000012c
#define MacLearnCtcAgingTimeFakeVal1 14
#define MacLearnCtcAgingTimeFakeVal2 15

#define MAC_LMT_PER_PORT    1
#define MAC_LMT_PER_ONU     0

////////////////////////////////////////////////////////////////////////////////
/// \brief Delete an entry from the learning table
///
///
/// \param port
/// \param entry
/// \param type
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void MacLearnDelEntry(const char *bridge, const char *ifName, const MacAddr *pMac)
{
    int rc = br_util_del_fdb_entry(ifName, pMac->mac);
    if (rc != 0)
    {
        EponSdkPrint("MacLearnDelEntry: unable to delete entry\n");
    }
} /* MacLearnDelEntry */

////////////////////////////////////////////////////////////////////////////////
/// \brief Add entry to learning/forwarding tables
///
///
/// \param port
/// \param entry
/// \param type
///
/// \return
/// TRUE if add successful
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnAddEntry(const char *bridge,
                      const char *ifName,
                      const MacAddr *pMac,
                      EntryType et)
{
    int rc;

    if (et == EntryTypeStatic)
    {
        rc = br_util_add_fdb_entry(ifName, pMac->mac, BR_UTIL_FDB_TYPE_STATIC);
    }
    else
    {
        rc = br_util_add_fdb_entry(ifName, pMac->mac, BR_UTIL_FDB_TYPE_DYNAMIC);
    }

    if (rc == 0)
    {
        return TRUE;
    }
    return FALSE;
} /* MacLearnAddEntry */

////////////////////////////////////////////////////////////////////////////////
/// MacLearnClearAllDyn - Clear all dynamic entries for a port
///
/// This function deletes all dynamically learned entries for a port.  Static or
/// blocked entries will be left alone.
///
// Parameters:
/// \param port User port number
///
/// \return
/// TRUE/FALSE
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnClearAll(const char *bridge, const char *ifName, BOOL isStatic)
{
    int rc;
    if (isStatic)
    {
        rc = br_util_flush_fdb(bridge, ifName, BR_UTIL_FDB_TYPE_STATIC);
    }
    else
    {
        rc = br_util_flush_fdb(bridge, ifName, BR_UTIL_FDB_TYPE_DYNAMIC);
    }
    if (rc == 0)
    {
        return TRUE;
    }
    return FALSE;
} /* MacLearnClearAllDyn */

static BOOL isStaticMac(struct __fdb_entry *fdb)
{
    BOOL ret = FALSE;
    if (fdb->is_local == 0)
    {
        if (fdb->ageing_timer_value == 0)
        {
            ret = TRUE;
        }
    }
    return ret;
}

static BOOL isDynamicMac(struct __fdb_entry *fdb)
{
    BOOL ret = FALSE;
    if (fdb->is_local == 0)
    {
        if (fdb->ageing_timer_value != 0)
        {
            ret = TRUE;
        }
    }
    return ret;
}

////////////////////////////////////////////////////////////////////////////////
static char *StrMacAddr(char *pMacAddrStr, const MacAddr *pMacAddr)
{
    sprintf(pMacAddrStr, "%2.2x:%2.2x:%2.2x:%2.2x:%2.2x:%2.2x",
            pMacAddr->u8[0],
            pMacAddr->u8[1],
            pMacAddr->u8[2],
            pMacAddr->u8[3],
            pMacAddr->u8[4],
            pMacAddr->u8[5]);
    return (pMacAddrStr);
} /* StrMacAddr */

////////////////////////////////////////////////////////////////////////////////
U16 MacLearnLrnTblGetByType(char *brname, Port port, U16 curOffset, MacAddr *mac, EntryType type)
{
    struct __fdb_entry fdb;
    char ifName[IFNAMSIZ] = {0};
    int port_no;
    int n;
    U16 newOffset = curOffset;

    if (port.pift == PortIfPon)
    {
        EponDevGetOamPonIfName(ifName, sizeof(ifName));
    }
    else
    {
        EponDevGetOamUniIfName(port.inst, ifName, sizeof(ifName));
    }

    port_no = br_util_get_port_number(ifName);
    if (port_no < 0)
    {
        EponSdkPrint("interface error\n");
        return MacEntryInvalidIndex;
    }

    for (;;)
    {
        char macStr[MacAddrStrSize];

        memset(&fdb, 0, sizeof(fdb));
        n = br_util_read_fdb(brname, &fdb, newOffset, 1);
        if (n == 0)
        {
            newOffset = MacEntryInvalidIndex;
            break;
        }

        if (n < 0)
        {
            EponSdkError("read of forward table failed: %s\n", strerror(errno));
            newOffset = MacEntryInvalidIndex;
            break;
        }

        StrMacAddr(&macStr[0], (MacAddr *)&fdb.mac_addr);

        if (port_no != fdb.port_no)
        {
            newOffset += n;
        }
        else if (isStaticMac(&fdb) && (type == EntryTypeStatic))
        {
            break;
        }
        else if (isDynamicMac(&fdb) && (type == EntryTypeDynamic))
        {
            break;
        }
        else
        {
            newOffset += n;
        }
    }

    if (newOffset != MacEntryInvalidIndex)
    {
        memcpy(mac, &fdb.mac_addr, sizeof(MacAddr));
        newOffset++; /* pointer to next item */
    }

    return newOffset;
}

/* Get MAC limit 
 *  paras:
 * brname - bridge name
 * lmtType - 0: bridge, 1: port 
 * port -  port index
 * isMin - min limit
 *
 * return
 * TRUE/FALSE
 * *maclimit
 */
static BOOL MacLimitGet(char *brname, U16 lmtType, TkOnuEthPort port, U16 *macLimit, U16 isMin)
{
    int rc = 0;
    struct mac_limit mac_limit;

    if (lmtType == MAC_LMT_PER_PORT)
    {
        char ifname[IFNAMSIZ];

        if (isPortVirtualInterface(port))
        {
            *macLimit = 0;
            return TRUE;
        }

        EponDevGetOamUniIfName(port, ifname, sizeof(ifname));
        rc = mac_limit_get(ifname, &mac_limit);
        if (!rc)
            *macLimit = isMin ? mac_limit.learning_min : mac_limit.learning_max;
    }
    else
    {
        rc = mac_limit_get(brname, &mac_limit);
        if (!rc)
            *macLimit = mac_limit.learning_max;
    }

    return (rc ? FALSE : TRUE);
}

/* Set MAC limit 
 *  paras:
 * brname - bridge name
 * lmtType - 0: bridge, 1: port 
 * port -  port index
 * macLimit - MAC limit
 * isMin - min limit
 *
 * return
 * TRUE/FALSE
 */
static BOOL MacLimitSet(char *brname, U16 lmtType, TkOnuEthPort port, U16 macLimit, U16 isMin)
{
    int rc = 0;

    if (lmtType == MAC_LMT_PER_PORT)
    {
        char ifname[IFNAMSIZ];

        if (isPortVirtualInterface(port))
            return TRUE;

        EponDevGetOamUniIfName(port, ifname, sizeof(ifname));
        if (isMin)
            rc = mac_limit_set_min(ifname, macLimit);
        else
            rc = mac_limit_set_max(ifname, macLimit, MAX_ZERO_DROP);

        if (rc)
            EponSdkPrint("%s mac limit set failed, ret[%d]", ifname, rc);
    }
    else
    {
        rc = mac_limit_set_max(brname, macLimit, MAX_ZERO_DROP);
    }

    return (rc ? FALSE : TRUE);
}

////////////////////////////////////////////////////////////////////////////////
//static
static BOOL setBridgeMacAgingTime(const char *brname, U64 age)
{
    FILE *f = NULL;
    char sfspath[BR_SYSFS_PATH_MAX];

    snprintf(sfspath, BR_SYSFS_PATH_MAX, "%s%s/bridge/ageing_time", BR_SYSFS_CLASS_NET, brname);
    f = fopen(sfspath, "w");
    if (f == NULL)
    {
        return FALSE;
    }
    fprintf(f, "%llu\n", age);
    fclose(f);

    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnSetAllBridgesMacAgingTime(U64 age)
{
#define MAX_BRIDGE_NUM 64

    int brindices[MAX_BRIDGE_NUM] = {0};
    unsigned int numbridges = MAX_BRIDGE_NUM;
    unsigned int brindex;

    if (br_util_get_bridges(brindices, &numbridges) < 0)
    {
        EponSdkError("could not get bridge interfaces");
        return FALSE;
    }

    if (numbridges == 0)
    {
        EponSdkError("0 bridges!?!");
        return FALSE;
    }
    EponSdkDebug("%d bridges found", numbridges);

    // for each bridge, check fdb entry and fill Eth device array
    for (brindex = 0; brindex < numbridges; brindex++)
    {
        char brname[IFNAMSIZ] = {0};

        if_indextoname(brindices[brindex], brname);
        if (FALSE == setBridgeMacAgingTime(brname, age))
            return FALSE;
    }
    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnClearMacFromRealDev(const char *ifName)
{
    char *ifNames = NULL;
    char ifNameBuf[IFNAMSIZ];
    UINT32 end, c = 0;
    UINT32 idx;
    UINT32 bridgeIfIdx;

    cmsNet_getIfNameList(&ifNames);
    if (ifNames == NULL)
    {
        EponSdkError("no interfaces found during initialization!");
        return FALSE;
    }
    end = strlen(ifNames);

    while (c < end)
    {
        idx = 0;
        while (c < end && ifNames[c] != ',')
        {
            ifNameBuf[idx] = ifNames[c];
            c++;
            idx++;
        }
        ifNameBuf[idx] = 0;
        c++;

        if (0 == cmsUtl_strncmp(ifNameBuf, ifName, strlen(ifName)))
        {
            char brname[IFNAMSIZ] = {0};
            bridgeIfIdx = br_util_get_bridge_ifindex_from_lower_ifname(ifNameBuf);
            if (bridgeIfIdx)
            {
                if_indextoname(bridgeIfIdx, brname);
                EponSdkDebug("clean mac of bridge %s itf %s", brname, ifNameBuf);
                MacLearnClearAll(brname, ifNameBuf, 0);
                MacLearnClearAll(brname, ifNameBuf, 1);
            }
        }
    }

    /* Free the LAN interface name list */
    cmsMem_free(ifNames);
    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
//extern
void MacLearnEnableMacLimit()
{
    mac_limit_enable(NULL);
}

////////////////////////////////////////////////////////////////////////////////
//extern
void MacLearnEnableIntfMacLimit(char *ifname)
{
    mac_limit_enable(ifname);
}

////////////////////////////////////////////////////////////////////////////////
//extern
void MacLearnDisableIntfMacLimit(char *ifname)
{
    mac_limit_disable(ifname);
}
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnGetMaxLimit(char *brname, TkOnuEthPort port, U16 *max)
{
    return MacLimitGet(brname, MAC_LMT_PER_PORT, port, max, 0);
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnSetMaxLimit(char *brname, TkOnuEthPort port, U16 max)
{
    return MacLimitSet(brname, MAC_LMT_PER_PORT, port, max, 0);
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnGetMinLimit(char *brname, TkOnuEthPort port, U16 *min)
{
    return MacLimitGet(brname, MAC_LMT_PER_PORT, port, min, 1);
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnSetMinLimit(char *brname, TkOnuEthPort port, U16 min)
{
    return MacLimitSet(brname, MAC_LMT_PER_PORT, port, min, 1);
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnGetOnuLimit(char *brname, U16 *limit)
{
    return MacLimitGet(brname, MAC_LMT_PER_ONU, 0, limit, 0);
}

////////////////////////////////////////////////////////////////////////////////
//extern
BOOL MacLearnSetOnuLimit(char *brname, U16 limit)
{
    return MacLimitSet(brname, MAC_LMT_PER_ONU, 0, limit, 0);
}

////////////////////////////////////////////////////////////////////////////////
//extern
Bool MacLearnSearchSaPort(char *brname, const MacAddr *mac, U8 *port)
{
    struct __fdb_entry fdb;
    U16 n;
    U16 newOffset = 0;

    for (;;)
    {
        memset(&fdb, 0, sizeof(fdb));
        n = br_util_read_fdb(brname, &fdb, newOffset, 1);

        if (n == 0)
        {
            break;
        }

        if (0 == memcmp(mac, (MacAddr *)&fdb.mac_addr, sizeof(MacAddr)))
        {
            *port = fdb.port_no;
            return TRUE;
        }

        newOffset += n;
    }

    return FALSE;
}

/* End of file MacLearning.c */
