/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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
*********************************************************************/

/*
 *  Created on: May, 2025
 *  Author    : Fuguo Xu <fuguo.xu@broadcom.com>
 */

/* A part of implementation in this file is ported from basd core: bas/vendors/shared/data_models/network/bas_network.c */


#include <assert.h>

#include "bas_power.h"
#include "bas_network.h"
#include "blst_slist.h"

#include "sysutil_net.h"
#include "bcm_ethswutils.h"


#define NETWORK_STATS_FILENAME  "/proc/net/dev"


struct NetIfInfo {
    char name[IF_NAMESIZE];
    ifType_t ift;  /* interface type */
    unsigned long long int   rx_bytes;
    unsigned long long int   tx_bytes;
    BLST_S_ENTRY(NetIfInfo) link;
};
BLST_S_HEAD(NetIfInfoList, NetIfInfo);


typedef struct BAS_Network_t {
    unsigned int                       total_ifs;
    unsigned long long                 uptime_msec;  /* time when sample was taken */
    struct             NetIfInfoList   NetIfList;
} BAS_Network_t;

/* Free given BAS_Network_t */
#define FRE_NETWORK(net)                                                      \
    do {                                                                      \
        if (net) {                                                            \
            if (&(net)->NetIfList) {                                          \
                struct NetIfInfo * NetIf = BLST_S_FIRST(&(net)->NetIfList);   \
                while (NetIf) {                                               \
                    BLST_S_REMOVE(&(net)->NetIfList, NetIf, NetIfInfo, link); \
                    FRE(NetIf);                                               \
                    NetIf = BLST_S_FIRST(&net->NetIfList);                    \
                }                                                             \
            }                                                                 \
            FRE(net);                                                         \
        }                                                                     \
    }                                                                         \
    while (0)


static const char *g_ifStatus_str[] =
{
    [IFS_UN]     = "unknown",
    [IFS_UP]     = "up",
    [IFS_DOWN]   = "down"
};


static bool interestedIf(const char *ifName, ifType_t *ift)
{
    if (!strcmp(ifName, "gpondef"))
    {
        *ift = IFT_GPON;
        return true;
    }
    else if (!strcmp(ifName, "epon0"))
    {
        *ift = IFT_EPON;
        return true;
    }
    else if (!strcmp(ifName, "veip0"))
    {
        /* workaround interface for gpon, not counted in ifNum */
        *ift = IFT_WAN;
        return true;
    }
    else if ((!strncmp(ifName, "eth", 3)) && (strchr(ifName, '.') == NULL))
    {
        /* only physical interface */
        *ift = IFT_ETH;
        return true;
    }
#ifdef BRCM_WLAN
    else if ((!strncmp(ifName, "wl", 2)) && (strchr(ifName, '.') == NULL))
    {
        /* only physical interface */
        *ift = IFT_WL;
        return true;
    }
#endif // BRCM_WLAN

    return false;
}

/******************************************************************************
 * Scan through the /proc/net/dev file and look for valid network
 * interface names and the associated receive and transmit bytes and packets.
 * note: this implementation is a bit different from basd core bas_network.c
 ******************************************************************************/
static int BAS_GetProcNetDev(BAS_Network_t * pnetwork_data)
{
    char *             contents    = NULL;
    char *             token_value = NULL;
    char *             saveptr     = NULL;
    int                token_count = 0;
    struct NetIfInfo   entry       = {{ 0 }};
    struct NetIfInfo * tail        = NULL;
    char *             pos         = NULL;

    assert(NULL != pnetwork_data);

    do {
        contents = BAS_GetFileContentProc(NETWORK_STATS_FILENAME, 8192);
        if (contents == NULL) {
            fprintf(stderr, "%s - could not open (%s) \n", __FUNCTION__, NETWORK_STATS_FILENAME);
            break;
        }

        pos = contents;

        pos = strchr(pos, '\n'); /* find end of first line */
        if (pos == NULL) { break; }

        pos++;
        pos = strchr(pos, '\n'); /* find end of second line */
        if (pos == NULL) { break; }

        pos++;

        token_value = strtok_r(pos, " ", &saveptr);
        while (token_value) {
            if (token_count == 0) { /* first element on the line is the interface name */
                if ((strlen(token_value) > 1) && (token_value[strlen(token_value)-1] == ':')) {
                    token_value[strlen(token_value)-1] = '\0'; /* get rid of colon at the end of the interface name */
                }

                memset(&entry, 0, sizeof(entry));
                strlcpy(entry.name, token_value, sizeof(entry.name));
            } else if (token_count == 1) { /* rx_bytes */
                SSCANF(token_value, "%llu", &entry.rx_bytes);
            } else if (token_count == 9) { /* tx_bytes */
                SSCANF(token_value, "%llu", &entry.tx_bytes);

                /* after all of the fields are filled in, check if this is an interested interface */
                ifType_t ift;
                if (interestedIf(entry.name, &ift))
                {
                    /* only add interested interfaces to the list */
                    struct NetIfInfo * e = (struct NetIfInfo *)calloc(1, sizeof(*e));
                    BAS_CHECK_PTR_GOTO(e, error);
                    *e = entry; /* struct copy */
                    e->ift = ift;

                    /* always insert in the tail, to guarantees the interface order same as in Linux */
                    if (tail == NULL) {
                        BLST_S_INSERT_HEAD(&pnetwork_data->NetIfList, e, link);
                    } else {
                        BLST_S_INSERT_AFTER(&pnetwork_data->NetIfList, tail, e, link);
                    }
                    tail = e;
                }
            }

            token_count++;

            if (strchr(token_value, '\n')) { /* if end of this line */
                /* sometimes the last token also includes the next interface name on the next line ... 0\neth3   0   0   0 */
                token_count = 0;
                char * beginning_of_line = strchr(token_value, '\n');
                if (beginning_of_line) {
                    token_value = ++beginning_of_line;
                    /* sometimes, the end of line token does not contain the next interface name */
                    if (strlen(token_value) == 0) {
                        token_value = strtok_r(NULL, " ", &saveptr);
                    }
                }
            } else {
                token_value = strtok_r(NULL, " ", &saveptr);
            }
        }
    } while (0);
error:
    FRE(contents);
    return(0);
}

/* Get eth phy speed(MB) */
static int get_ethPhySpeed(const char *ifName, uint32_t *speed)
{
    char *cmdFmt = "cat /sys/class/net/%s/speed";
    char cmd[64] = {0};
    char buff[64] = {0};
    int size = sizeof(buff);

    snprintf(cmd, sizeof(cmd), cmdFmt, ifName);

    if (do_cmd(cmd, buff, &size) || (size == 0))
        return -1;

    sscanf(buff, "%u", speed);
    return 0;
}

const char *ifStatus_str(ifStatus_t status)
{
    if (status >= ARRAY_SIZE(g_ifStatus_str))
        return NULL;

    return g_ifStatus_str[status];
}

/* Sort NetIfList in ascending order by interface name.
 * consider performance for lists that are mostly already sorted (common case),
 * only sorts the unsorted tail portion, leaving the sorted prefix untouched.
 * example: eth0 eth1 eth2 eth3 eth4 gpondef veip0 ... wl1 wl0 eth5.
 */
static void sort_netIfList(struct NetIfInfoList *list)
{
    struct NetIfInfo *current = BLST_S_FIRST(list);

    if (current == NULL || BLST_S_NEXT(current, link) == NULL)
        return; /* empty or single item, already sorted */

    /* find the first out-of-order node (start of unsorted portion) */
    while (current && BLST_S_NEXT(current, link))
    {
        if (strcmp(current->name, BLST_S_NEXT(current, link)->name) > 0)
        {
            /* found first out-of-order pair, current is the last sorted node */
            break;
        }
        current = BLST_S_NEXT(current, link);
    }

    /* if we reached the end, the entire list is already sorted (common case) */
    if (current == NULL || BLST_S_NEXT(current, link) == NULL)
        return;

    /* current points to the last sorted node, unsorted portion starts after it */
    struct NetIfInfo *unsorted = BLST_S_NEXT(current, link);
    
    /* detach unsorted portion from sorted prefix */
    current->link.sl_next = NULL;

    /* insert each unsorted node into the correct position in the list */
    while (unsorted)
    {
        struct NetIfInfo *sorted = BLST_S_FIRST(list);
        struct NetIfInfo *next = BLST_S_NEXT(unsorted, link);

        /* find insertion point in the entire list (sorted prefix + already inserted nodes) */
        if (strcmp(unsorted->name, sorted->name) < 0)
        {
            /* insert at head */
            BLST_S_INSERT_HEAD(list, unsorted, link);
        }
        else
        {
            /* find the node after which to insert */
            struct NetIfInfo *pos = sorted;
            while (BLST_S_NEXT(pos, link) && 
                   strcmp(unsorted->name, BLST_S_NEXT(pos, link)->name) > 0)
            {
                pos = BLST_S_NEXT(pos, link);
            }
            /* insert after pos */
            BLST_S_INSERT_AFTER(list, pos, unsorted, link);
        }

        unsorted = next;
    }
}

/* Get net dev list, includes all physical interfaces, even ones missing in Linux */
static int bas_get_netDev(BAS_Network_t *pnetwork_data)
{
    /* get interested interfaces from Linux */
    BAS_GetProcNetDev(pnetwork_data);

#ifdef BRCM_WLAN
    /* some wl interfaces may be not present in Linux if WLDPD enabled,
    * here figure them out, and append into the NetIfList.
    */
    struct NetIfInfo *NetIf = NULL;
    struct NetIfInfo *tail  = NULL;
    uint8_t present[WL_MAX_NUM_RADIO] = {0}; /* whether the wl interface is present in Linux */
    int i;

    /* find which wl interfaces are present and locate the tail.
    * it is important to traverse NetIfList only once.
    */
    for (NetIf = BLST_S_FIRST(&pnetwork_data->NetIfList); NetIf; NetIf = BLST_S_NEXT(NetIf, link))
    {
        if (NetIf->ift == IFT_WL)
        {
            /* get idx number from name wl0, wl1, ... */
            char *pIdx = &NetIf->name[2];
            uint32_t idx = 0;

            if (isNumber(pIdx))
            {
                sscanf(pIdx, "%u", &idx);
                if (idx < WL_MAX_NUM_RADIO)
                {
                    present[idx] = 1;
                }
            }
        }
        tail = NetIf;
    }

    /* append the missing wl interfaces into list */
    for (i = 0; i < g_wl_ifNum; i++)
    {
        if (!present[i])
        {
            struct NetIfInfo *e = (struct NetIfInfo *)calloc(1, sizeof(*e));
            CHECK_PTR_ERROR_CONTINUE("Unable to alloc mem", e);

            strlcpy(e->name, wlIfName_str(i), sizeof(e->name));
            e->ift = IFT_WL; /* set the interface type */
            if (tail == NULL)
                BLST_S_INSERT_HEAD(&pnetwork_data->NetIfList, e, link);
            else
                BLST_S_INSERT_AFTER(&pnetwork_data->NetIfList, tail, e, link);
            tail = e;
        }
    }
#endif // BRCM_WLAN

    /* sort the list in ascending order by interface name */
    sort_netIfList(&pnetwork_data->NetIfList);

    return 0;
}

int bas_get_ifNum(uint16_t *ifNum)
{
    int rc = 0;
    BAS_Network_t *networkData = NULL;
    struct NetIfInfo *NetIf = NULL;
    uint16_t ifCnt = 0;

    networkData = calloc(1, sizeof(*networkData));
    if (!networkData)
    {
        BAS_LOG_ERROR(("Unable to allocate memory"));
        rc = -1;
        goto exit;
    }

    /* get receive/transmit data for networks */
    bas_get_netDev(networkData);

    for (NetIf = BLST_S_FIRST(&networkData->NetIfList); NetIf; NetIf = BLST_S_NEXT(NetIf, link))
    {
        /* skip IFT_WAN type (workaround interfaces like veip0) */
        if (NetIf->ift == IFT_WAN)
            continue;

        ifCnt++;
        BAS_LOG_TRACE(("%02d, ifName=%s\n", ifCnt, NetIf->name));
    }

    *ifNum = ifCnt;

exit:

    FRE_NETWORK(networkData);
    return rc;
}

int bas_get_ifStats(ifStats_t *ifStats, uint16_t ifNum)
{
    int rc = 0;
    BAS_Network_t *networkData = NULL;
    int idx = 0;
    int idx_wan = -1; /* workaround#gpon */
    struct NetIfInfo *NetIf = NULL;
    uint32_t rxSpeed = 0, txSpeed = 0;

    networkData = calloc(1, sizeof(*networkData));
    BAS_CHECK_PTR_ERROR_GOTO("Unable to alloc mem", networkData, rc, -1, exit);

    /* get receive/transmit data for networks */
    bas_get_netDev(networkData);

    for (NetIf = BLST_S_FIRST(&networkData->NetIfList); NetIf; NetIf = BLST_S_NEXT(NetIf, link))
    {
        /* workaround#gpon: the rx/tx stats on 'gpondef' is incorrect, so replace with stats on 'veip0' for now.
         * NetIfList is sorted, so 'gpondef' comes before 'veip0'.
         */
        if (NetIf->ift == IFT_WAN && !strcmp(NetIf->name, "veip0") && (idx_wan != -1))
        {
            ifStats[idx_wan].rxBytes = NetIf->rx_bytes;
            ifStats[idx_wan].txBytes = NetIf->tx_bytes;
            continue;
        }

        /* skip IFT_WAN type interfaces (they're not counted in ifNum) */
        if (NetIf->ift == IFT_WAN)
            continue;

        if (idx >= ifNum)
        {
            BAS_LOG_WARNING(("idx(%d) >= ifNum(%d). Too many upnp netdev(>2) plugged in?\n", idx, ifNum));
            break;
        }

        if ((NetIf->ift == IFT_GPON) || (NetIf->ift == IFT_EPON))
            strlcpy(ifStats[idx].name, "wan0", sizeof(ifStats[idx].name)); /* re-name for BAS-P */
        else
            strlcpy(ifStats[idx].name, NetIf->name, sizeof(ifStats[idx].name));

        ifStats[idx].ift = NetIf->ift;
        ifStats[idx].status = sysUtl_isInterfaceLinkUp(NetIf->name) ? IFS_UP : IFS_DOWN;
        ifStats[idx].rxBytes = NetIf->rx_bytes;
        ifStats[idx].txBytes = NetIf->tx_bytes;
        /* don't populate rxRate/txRate for now. no reqirements */

        ifStats[idx].pwrSav = get_ifPwrMode(NetIf->name, NetIf->ift);

        if (ifStats[idx].status != IFS_UP)
        {
            ifStats[idx].rxLineRate = ifStats[idx].txLineRate = 0;
            memset(&ifStats[idx].pri, 0, sizeof(ifStats[idx].pri));
            goto next_loop;
        }

        if (NetIf->ift == IFT_ETH)
        {
            rc = get_ethPhySpeed(NetIf->name, &rxSpeed); /* rxSpeed == txSpeed */
            if (!rc)
                ifStats[idx].rxLineRate = ifStats[idx].txLineRate = rxSpeed;
            else
                BAS_LOG_ERROR(("Unable to get ifStats (%s). rc=%d\n", NetIf->name, rc));
        }
        else if (NetIf->ift == IFT_GPON)
        {
            idx_wan = idx;
            rc = bcm_phy_speed_get(NetIf->name, 0, &txSpeed);
            rc = rc ? rc : bcm_phy_speed_get(NetIf->name, 1, &rxSpeed);
            if (!rc)
            {
                ifStats[idx].rxLineRate = rxSpeed;
                ifStats[idx].txLineRate = txSpeed;
            }
            else
            {
                BAS_LOG_ERROR(("Unable to get ifStats (%s). rc=%d\n", NetIf->name, rc));
            }
        }
        else if (NetIf->ift == IFT_EPON)
        {
            // TODO
        }
#ifdef BRCM_WLAN
        else if (NetIf->ift == IFT_WL)
        {
            ifStats[idx].pri.wl.bandwidth = wl_get_bw(NetIf->name);
            ifStats[idx].pri.wl.txChains = wl_get_chains(NetIf->name, "tx");
            ifStats[idx].pri.wl.rxChains = wl_get_chains(NetIf->name, "rx");
            ifStats[idx].pri.wl.rxRtChains = wl_get_rtChains(NetIf->name, "rx");
            // TODO: get phy rate. 
            // there is no any interface available for this. suggest BAS-P to get phy rate from bas_wifi client directly.
        }
#endif // BRCM_WLAN
        else
        {
            BAS_LOG_ERROR(("Unknown interface type=%d\n", NetIf->ift));
            ifStats[idx].status = IFS_UN;
        }

next_loop:
        idx++;
    }

    /* clean the reserved ifStats. this is necessary when netdev number reduce */
    while (idx < ifNum)
    {
        if (!IS_EMPTY_IFSTATS(ifStats[idx]))
        {
            memset(&ifStats[idx], 0, sizeof(ifStats_t));
        }

        idx++;
    }

exit:

    FRE_NETWORK(networkData);
    return rc;
}

