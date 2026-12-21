/*
<:copyright-BRCM:2019:DUAL/GPL:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
*/

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <linux/if_ether.h>
#include <linux/version.h>
#include <ifaddrs.h>
#include <os_defs.h>
#include <dirent.h>
#include <pthread.h>
#include "board.h"
#include "bcm_boardctl.h"
#include "sysutil_net.h"
#include "bcmnet.h"
#include "cms_dlist.h"
#include <linux/bcm_skb_defines.h>
#include "genutil_validate.h"
#include "vlan_subif_netlink.h"

#define VLANSUBIF_DEBUG
#include <vlan_subif.h>

#ifdef VLANSUBIF_DEBUG
static vlansubif_logLevel_t vlansubif_logLevel = VLANSUBIF_LOG_LEVEL_DEBUG;
#else
static vlansubif_logLevel_t vlansubif_logLevel = VLANSUBIF_LOG_LEVEL_ERROR;
#endif

#define vlansubif_err_print(fmt, arg...) \
     fprintf(stderr, "%s:%d >> " fmt, __FILE__, __LINE__, ##arg);

/*
 * Local variables
 */

typedef struct vlan_dev_node {
    DlistNode node;
    char deviceName[IFNAMSIZ];
    signed int vlanId;
    vlansubif_options_t options;
    uint8_t mac[MAC_ADDR_LEN];
} vlan_dev_node_t;

typedef struct lower_dev_node {
    DlistNode node;
    char lowerDevName[IFNAMSIZ];
    int vlanDevCount;
    DlistNode vlan_dev_list;
} lower_dev_node_t;

static DLIST_HEAD(lower_dev_list);
static pthread_mutex_t vlan_dev_list_mutex;
static pthread_once_t mutex_init_once = PTHREAD_ONCE_INIT;

static void init_mutex(void) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&vlan_dev_list_mutex, &attr);
    pthread_mutexattr_destroy(&attr);
}

#ifdef VLAN_SUBIF_LOG_REDIRECT_TO_FILE
typedef enum
{
    logDestStdErr = 0,
    logDestFile    
}logDestType;
logDestType logDestination = logDestStdErr;
#endif

#define VLAN_SUBIF_MAX_TAG_NUM             2
#define VLAN_SUBIF_MAX_CMD_LENGTH          200

#define VLAN_SUBIF_MATCHALL_PRIO           60000
#define VLAN_SUBIF_UNTAGGED_PRIO           10000
#define VLAN_SUBIF_TAGGED_PRIO_BASE        50000


#define macNumToStr(_macNum, _macStr) \
  sprintf(_macStr, "%2.2x:%2.2x:%2.2x:%2.2x:%2.2x:%2.2x", \
  (UINT8)_macNum[0], (UINT8)_macNum[1], (UINT8)_macNum[2], \
  (UINT8)_macNum[3], (UINT8)_macNum[4], (UINT8)_macNum[5]);

/* Default Egress QoS Mapping Table
 * 0 ~ 7: Normal data, or high priority data, or TOS mapping from ip forward
 * 8 ~ 15: Are used for pbit remark based on QoS rules */
#define DEF_EGRESS_QOS_MAPPING               "8:0 9:1 10:2 11:3 12:4 13:5 14:6 15:7"
#define REV_EGRESS_QOS_MAPPING(x)            "0:%u 1:%u 2:%u 3:%u 4:%u 5:%u 6:%u 7:%u", x,x,x,x,x,x,x,x
/*
 * Private functions
 */

#ifdef VLAN_SUBIF_LOG_REDIRECT_TO_FILE
/**
 * Redirects logging output to either standard error or a file.
 */
static void vlanSubif_logRedirect(logDestType dst)
{
    logDestination = dst;
}
#endif

/**
 * Executes a shell command using system() and returns the exit status.
 */
static int vlanSubif_system(const char *cmd)
{
    int ret;
    VLANSUBIF_LOG_DEBUG(">>> '%s'\n", cmd);
    ret = system(cmd);
    if (ret)
    {
        VLANSUBIF_LOG_ERROR("<<< Command '%s' failed with error %s\n", cmd,
            (ret == -1) ? "-1" : strerror(WEXITSTATUS(ret)));
    }
    else
    {
        VLANSUBIF_LOG_DEBUG("<<< Command '%s' executed successfully\n", cmd);
    }
    return ret;
}

/* Due to MSCS feature, the skb priority might be set none-zero value for the data coming from WiFi.
 * It will impact the QoS rules. We need to overwrite it, the conditions are that:
 *  Input interface is wlXX or wdsX.X.X ; skb flow id value is 0. */
#define DEFAULT_NF_WIFI_BR_RULE "def_wifi_br_rule"

/**
 * Adds default bridge rules for MSCS (Multicast Source Control Stream) using nftables.
 */
static void vlanSubif_addDefBrRulesForMscs(void)
{
    char cmd[BUFLEN_256] = {0};
    static int isAdded = 0;

#define RUN_CMD(...) \
    do { \
        int _len = snprintf(cmd, sizeof(cmd), __VA_ARGS__); \
        if (_len < 0 || _len >= sizeof(cmd)) { \
            VLANSUBIF_LOG_ERROR("Command truncated"); \
        } else { \
            (void)vlanSubif_system(cmd); \
        } \
    } while(0)

    VLANSUBIF_LOG_DEBUG("Entered:");

    if (isAdded)
        return;

#ifdef SUPPORT_NF_TABLES
    RUN_CMD("nft add table bridge %s 2>/dev/null", DEFAULT_NF_WIFI_BR_RULE);

    RUN_CMD("nft add chain bridge %s %s_forward {type filter hook forward priority 0\\;} 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE);

#if defined(SKB_BCMMARK_SUPPORT)
    RUN_CMD("nft add rule bridge %s %s_forward meta iifname {\"wl*\",\"wds*\"} oifname != {\"wl*\",\"wds*\"} "
             "bcmmark and 0x%" PRIx64 " == 0 meta priority set 0 counter 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE, SKBMARK_FLOW_ID_M);
#else
    RUN_CMD("nft add rule bridge %s %s_forward meta iifname {\"wl*\",\"wds*\"} oifname != {\"wl*\",\"wds*\"} "
             "mark and 0x%x == 0 meta priority set 0 counter 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE, SKBMARK_FLOW_ID_M);
#endif


    RUN_CMD("nft add chain bridge %s %s_input {type filter hook input priority 0\\;} 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE);

#if defined(SKB_BCMMARK_SUPPORT)
    RUN_CMD("nft add rule bridge %s %s_input meta iifname {\"wl*\",\"wds*\"} "
             "bcmmark and 0x%" PRIx64 " == 0 meta priority set 0 counter 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE, SKBMARK_FLOW_ID_M);
#else
    RUN_CMD("nft add rule bridge %s %s_input meta iifname {\"wl*\",\"wds*\"} "
             "mark and 0x%x == 0 meta priority set 0 counter 2>/dev/null",
             DEFAULT_NF_WIFI_BR_RULE, DEFAULT_NF_WIFI_BR_RULE, SKBMARK_FLOW_ID_M);
#endif
#else
    /*  ebtables unsupport multiple -i/-o options, use sub chain to perform similar match.
        if incoming and outgoing are wifi interface (wl* or wds*), do nothing and return to caller chain (-j RETURN)
        Fixme : have better way to identify wifi interface ?
     */

    /* remove old chain if any */
    RUN_CMD("ebtables --concurrent -t filter -X %s 2>/dev/null", "NON_WL_FWD");

    RUN_CMD("ebtables --concurrent -t filter -N %s -P RETURN 2>/dev/null", "NON_WL_FWD");


    /* Rule to check both in/out interface is wifi or not */

    /* wl to wl */
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD -i wl+ -o wl+ -j RETURN 2>/dev/null");

    /* wl to wds */
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD -i wl+ -o wds+ -j RETURN 2>/dev/null");

    /* wds to wl */
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD -i wds+ -o wl+ -j RETURN 2>/dev/null");

    /* wds to wds */
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD -i wds+ -o wds+ -j RETURN 2>/dev/null");

    /* Action for non wifi forward */
#if defined(SKB_BCMMARK_SUPPORT)
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD --bcmmark 0/0x%" PRIx64
             " -j skbpriority --set-class 0:0 --skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    /* Rule to hook sub chain from FORWARD chain */
    RUN_CMD("ebtables --concurrent -t filter -D FORWARD -i w+ --bcmmark 0/0x%" PRIx64 " -j NON_WL_FWD 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    RUN_CMD("ebtables --concurrent -t filter -I FORWARD -i w+ --bcmmark 0/0x%" PRIx64 " -j NON_WL_FWD 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    RUN_CMD("ebtables --concurrent -t filter -I INPUT -i wl+ --bcmmark 0/0x%" PRIx64
             " -j skbpriority --set-class 0:0 --skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);
    RUN_CMD("ebtables --concurrent -t filter -I INPUT -i wds+ --bcmmark 0/0x%" PRIx64
             " -j skbpriority --set-class 0:0 --skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);
#else
    RUN_CMD("ebtables --concurrent -t filter -A NON_WL_FWD --mark 0/0x%x -j skbpriority --set-class 0:0 "
             "--skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    /* Rule to hook sub chain from FORWARD chain */
    RUN_CMD("ebtables --concurrent -t filter -D FORWARD -i w+ --mark 0/0x%x -j NON_WL_FWD 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    RUN_CMD("ebtables --concurrent -t filter -I FORWARD -i w+ --mark 0/0x%x -j NON_WL_FWD 2>/dev/null",
             SKBMARK_FLOW_ID_M);

    RUN_CMD("ebtables --concurrent -t filter -I INPUT -i wl+ --mark 0/0x%x -j skbpriority --set-class 0:0 "
             "--skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);
    RUN_CMD("ebtables --concurrent -t filter -I INPUT -i wds+ --mark 0/0x%x -j skbpriority --set-class 0:0 "
             "--skbpriority-target CONTINUE 2>/dev/null",
             SKBMARK_FLOW_ID_M);
#endif
#endif

    isAdded = 1;
    return;
#undef RUN_CMD
}

/**
 * Validates if the provided VLAN ID is within the acceptable range (0-4095).
 */
static int vlanSubif_isVlanValid(int vlanId)
{
    return ((vlanId >= 0) && (vlanId < INVALID_VLANID));
}

/*************************************************************************************
 The matchall classifier simply matches all packets, then the VLAN devices will not
 receive any traffic if there is a matchall rule on the lowerlayer device.
 The solution is to add a classifier which matches VLANs with pass action to forward the
 VLAN traffic before hitting the matchall classifier.
 This function is to manage the priority(pref) for these classifiers.
*************************************************************************************/
static int vlanSubif_getFilterPriForVlanDev(int vlanId)
{
    return vlanId*2 + VLAN_SUBIF_TAGGED_PRIO_BASE;
}

#if defined(SUPPORT_BCM_VLAN_ROUTED_WAN_USES_ROOT_DEV_MAC)
/**
 * Allocates and assigns a new MAC address for a routed interface.
 */
static int vlanSubif_allocMacAddrForInterface(const char *baseDevName,
    const char *devName __attribute__((unused)),
    uint8_t *macNum,
    int isRoute __attribute__((unused)))
{
    int ret = 0;
    uint8_t baseDevMac[MAC_ADDR_LEN] = {0};

    ret = sysUtl_getInterfaceMacAddr(baseDevName, baseDevMac);
    if (ret == 0)
    {
        memcpy(macNum, baseDevMac, MAC_ADDR_LEN);
    }

    return ret;
}

/**
 * Releases the MAC address for a routed interface if it is not the base MAC.
 */
static void vlanSubif_releaseMacAddr(int isRoute __attribute__((unused)),
    const uint8_t *macNum __attribute__((unused)))
{
    //Do nothing
    return;
}
#else // !defined(SUPPORT_BCM_VLAN_ROUTED_WAN_USES_ROOT_DEV_MAC)
/* Zero MAC address constant for comparisons */
static const uint8_t ZERO_MAC[MAC_ADDR_LEN] = {0};

/**
 * Validates whether a given MAC address is valid (not all zeros or multicast).
 */
static int vlanSubif_macInvalid(const uint8_t *mac)
{
    return (((mac[0] & 0x01) == 0x01) ||
        (!mac[0] && !mac[1] && !mac[2] && !mac[3] && !mac[4] && !mac[5]));
}

/**
 * Checks if the provided MAC address matches the system base MAC address.
 */
static int vlanSubif_isBaseMac(const uint8_t *macNum)
{
    uint8_t baseMac[MAC_ADDR_LEN];

    devCtl_getBaseMacAddress(baseMac);

    if (memcmp(macNum, baseMac, MAC_ADDR_LEN)) //if not base mac, return 0.
        return 0;

    return 1;
}

/**
 * Releases a previously allocated MAC address back to the system pool.
 */
static int vlanSubif_releaseMacAddress(uint8_t *macNum)
{
    return devCtl_releaseMacAddress(macNum);
}

/**
 * Allocates and assigns a new MAC address for a routed interface.
 */
static int vlanSubif_allocMacAddrForInterface(const char *baseDevName __attribute__((unused)),
    const char *devName, uint8_t *macNum, int isRoute)
{
    char macStr[MAC_STR_LEN + 1] = {0};
    uint8_t allocMac[MAC_ADDR_LEN] = {0};
    int ret = 0;

    VLANSUBIF_LOG_DEBUG("Entered: isRoute %d", isRoute);

    /* Initialize output parameter to zero MAC */
    memset(macNum, 0, MAC_ADDR_LEN);

    /* alloc MAC for the interface */
    if (isRoute)
    {
        ret = devCtl_getMacAddress(allocMac, if_nametoindex(devName));

        /* Copy allocated MAC to output (even if allocation failed but returned non-zero MAC)
         * This is needed for rollback to release it properly */
        if (ret == 0 || memcmp(allocMac, ZERO_MAC, MAC_ADDR_LEN) != 0)
        {
            memcpy(macNum, allocMac, MAC_ADDR_LEN);
        }

        /* Check allocation result */
        if (ret != 0)
        {
            macNumToStr(allocMac, macStr);
            VLANSUBIF_LOG_ERROR("MAC allocation failed: ret=%d for %s (ifindex=%d), MAC=%s\n",
                               ret, devName, if_nametoindex(devName), macStr);
            if (memcmp(allocMac, ZERO_MAC, MAC_ADDR_LEN) != 0) {
                vlanSubif_releaseMacAddress(allocMac);
                memset(macNum, 0, MAC_ADDR_LEN);
            }
            return -EAGAIN;
        }

        /* Validate allocated MAC */
        if (vlanSubif_macInvalid(allocMac))
        {
            macNumToStr(allocMac, macStr);
            VLANSUBIF_LOG_ERROR("Invalid MAC %s allocated for %s\n", macStr, devName);
            vlanSubif_releaseMacAddress(allocMac);
            memset(macNum, 0, MAC_ADDR_LEN);
            return -EINVAL;
        }

        /* Set MAC address */
        macNumToStr(allocMac, macStr);
        ret = sysUtl_setInterfaceMacAddr(devName, allocMac);
        if (ret)
        {
            VLANSUBIF_LOG_ERROR("Failed to set MAC %s on %s: %d\n", macStr, devName, ret);
            vlanSubif_releaseMacAddress(allocMac);
            memset(macNum, 0, MAC_ADDR_LEN);
            return ret;
        }
        VLANSUBIF_LOG_DEBUG("MAC %s set successfully on %s\n", macStr, devName);
    }

    return ret;
}

/**
 * Releases the MAC address for a routed interface if it is not the base MAC.
 */
static void vlanSubif_releaseMacAddr(int isRoute, const uint8_t *macNum)
{
    int isBaseMacUsed = 0;

    if (isRoute)
    {
        isBaseMacUsed = vlanSubif_isBaseMac(macNum);
        if (!isBaseMacUsed)
        {
            vlanSubif_releaseMacAddress((uint8_t *)macNum);
        }
    }
}
#endif

/**
 * Enables or disables multicast processing on the specified interface.
 */
static int vlanSubif_setMulticast(const char *vlanIfaceName, int isDisabled)
{
    VLANSUBIF_LOG_DEBUG("Entered: %s multicast %s", vlanIfaceName, isDisabled ? "off" : "on");
    
    if (isDisabled)
        return sysUtl_setInterfaceFlags(vlanIfaceName, 0, IFF_MULTICAST);
    else
        return sysUtl_setInterfaceFlags(vlanIfaceName, IFF_MULTICAST, 0);
}

/**
 * Enables or disables all-multicast processing on the specified interface.
 */
static int vlanSubif_setAllMulticast(const char *vlanIfaceName, int isDisabled)
{
    VLANSUBIF_LOG_DEBUG("Entered: %s allmulticast %s", vlanIfaceName, isDisabled ? "off" : "on");
    
    if (isDisabled)
        return sysUtl_setInterfaceFlags(vlanIfaceName, 0, IFF_ALLMULTI);
    else
        return sysUtl_setInterfaceFlags(vlanIfaceName, IFF_ALLMULTI, 0);
}

/**
 * Get lowerDevNode and create if not found when create_if_not_found is set.
 */
static lower_dev_node_t *vlanSubif_getLowerDevNode(const char *lowerDevName,
    int create_if_not_found)
{
    lower_dev_node_t *pos;
    dlist_for_each_entry(pos, &lower_dev_list, node)
    {
        if (strcmp(pos->lowerDevName, lowerDevName) == 0)
        {
            return pos;
        }
    }
    if (create_if_not_found) {
        pos = (lower_dev_node_t *)malloc(sizeof(lower_dev_node_t));
        if (pos)
        {
            memset(pos, 0, sizeof(*pos));
            strncpy(pos->lowerDevName, lowerDevName, sizeof(pos->lowerDevName) - 1);
            pos->vlanDevCount = 0;
            DLIST_HEAD_IN_STRUCT_INIT(pos->vlan_dev_list);
            dlist_append(&pos->node, &lower_dev_list);
        }
        return pos;
    }
    return NULL;
}

/**
 * Frees a lower device node if it has no associated VLAN devices.
 */
static void vlanSubif_freeLowerDevNodeIfEmpty(lower_dev_node_t *lowerNode)
{
    if (lowerNode && dlist_empty(&lowerNode->vlan_dev_list))
    {
        dlist_unlink(&lowerNode->node);
        free(lowerNode);
    }
}

static vlan_dev_node_t *vlanSubif_findVlanDevNode(const char *vlanDevName,
    lower_dev_node_t **outLowerNode)
{
    lower_dev_node_t *l_pos;
    vlan_dev_node_t *v_pos;

    dlist_for_each_entry(l_pos, &lower_dev_list, node)
    {
        dlist_for_each_entry(v_pos, &l_pos->vlan_dev_list, node)
        {
            if (strcmp(v_pos->deviceName, vlanDevName) == 0)
            {
                if (outLowerNode) *outLowerNode = l_pos;
                return v_pos;
            }
        }
    }

    if (outLowerNode) 
        *outLowerNode = NULL;

    return NULL;
}

/**
 * Checks if a VLAN interface already exists and deletes it if so.
 */
static void vlanSubif_checkAndDeleteExisting(const char *vlanIfaceName)
{
    if (vlanSubif_findVlanDevNode(vlanIfaceName, NULL))
    {
        VLANSUBIF_LOG_DEBUG("Interface %s already existed, deleting it first\n", vlanIfaceName);
        vlanSubif_deleteVlanInterface(vlanIfaceName);
    }
}

/**
 * Creates an untagged vfrwd (virtual forward) interface.
 */
static int vlanSubif_createUntaggedVfrwdInterface(const char *lowerDevName,
    const char *vlanIfaceName)
{
    return vlanSubif_netlinkCreateVfrwd(lowerDevName, vlanIfaceName);
}

/**
 * Creates an untagged macvlan interface on the specified lower device.
 */
static int vlanSubif_createUntaggedMacvlanInterface(const char *lowerDevName,
    const char *vlanIfaceName)
{
    int ret;
    int mode;

#if defined(SUPPORT_BCM_VLAN_ROUTED_WAN_USES_ROOT_DEV_MAC)
    mode = MACVLAN_MODE_PASSTHRU;
#else
    mode = MACVLAN_MODE_PRIVATE;
#endif

    ret = vlanSubif_netlinkCreateMacvlan(lowerDevName, vlanIfaceName, mode);
    if (ret == 0)
        vlanSubif_setAllMulticast(vlanIfaceName, TRUE);

    return ret;
}

/**
 * Creates a tagged VLAN interface using the 802.1q protocol.
 */
static int vlanSubif_createTaggedInterface(const char *lowerDevName,
    const char *vlanIfaceName, signed int vlanId, int tpid, int pbit)
{
    struct vlan_qos_mapping qosMap[16];
    int qosMapCount = 0;
    int i;

    /*
      Build QoS mapping table.
      Linux may use skb priority 0~7 to do schedule (refer TC_PRIO_CONTROL).
      rut_qos_class.c uses skb priority 8~15 for classification.
    */
    if (pbit != 0)
    {
        if (pbit > 7)
        {
            VLANSUBIF_LOG_ERROR("Interface %s: invalid PBIT value %u\n", vlanIfaceName, pbit);
            return -EINVAL;
        }

        /* REV_EGRESS_QOS_MAPPING: map skb priority 0~7 to specified pbit */
        for (i = 0; i < 8; i++)
        {
            qosMap[qosMapCount].from = i;
            qosMap[qosMapCount].to = pbit;
            qosMapCount++;
        }
    }

    /* DEF_EGRESS_QOS_MAPPING: map skb priority 8~15 to pbit 0~7 */
    for (i = 0; i < 8; i++)
    {
        qosMap[qosMapCount].from = 8 + i;
        qosMap[qosMapCount].to = i;
        qosMapCount++;
    }

    return vlanSubif_netlinkCreateVlan(lowerDevName, vlanIfaceName, vlanId, tpid, qosMap, qosMapCount);
}

/**
 * Creates an untagged interface on the specified lower device.
 */
static int vlanSubif_createUntaggedInterface(const char *lowerDevName,
                                                           const char *vlanIfaceName,
                                                           int isRouted)
{
    int ret = 0;

    if (isRouted)
    {
        ret = vlanSubif_createUntaggedMacvlanInterface(lowerDevName, vlanIfaceName);
    }
    else
    {
        ret = vlanSubif_createUntaggedVfrwdInterface(lowerDevName, vlanIfaceName);
    }

    return ret;
}

/**
 * Adds traffic control (tc) rules for an un-tagged virtual interface.
 */
static int vlanSubif_addUntaggedTcRules(const char *lowerDevName,
    const char *vlanDevName, const uint8_t *macAddr, int isRouted)
{
    int  ret      = 0;

    if (isRouted)
    {
        ret = vlanSubif_addFlowerMacPassTcRule(lowerDevName, VLAN_SUBIF_UNTAGGED_PRIO, macAddr, 0);
    }
    else
    {
        ret = vlanSubif_addMatchallRedirectTcRule(lowerDevName, VLAN_SUBIF_MATCHALL_PRIO, vlanDevName);
    }

    return ret;
}

/**
 * Clears all traffic control (tc) rules associated with a specific virtual interface.
 */
static void vlanSubif_clearTcRulesByIfName(const char *lowerDevName, const char *vlanDevName,
    int isRouted, int vlanId, const uint8_t *macNum)
{
    int  prio = 0;
    int  isTagged = 0;

    isTagged = vlanSubif_isVlanValid(vlanId);
    if (isTagged)
    {
        prio = vlanSubif_getFilterPriForVlanDev(vlanId); /* vlan device rule */
    }
    else if (isRouted) /* untagged routed */
    {
        prio = VLAN_SUBIF_UNTAGGED_PRIO;
    }
    else /* untagged bridged */
    {
        prio = VLAN_SUBIF_MATCHALL_PRIO;
    }

    /* If prio is set */
    vlanSubif_deleteTcFilterByPriority(lowerDevName, 1, prio);
}

/**
 * Adds traffic control (tc) rules for a tagged virtual interface.
 */
static int vlanSubif_addTaggedTcRules(const char *lowerDevName, signed int vlanId, int tpid)
{
    int prio = 0;
    int ret = 0;

    /* Save VLAN tags and bypass any transparent matchall tc filter. */
    prio = vlanSubif_getFilterPriForVlanDev(vlanId);

    ret = vlanSubif_addLowerVlanTagTcRuleFlowerWithSave(lowerDevName, prio, vlanId, tpid);

    return ret;
}

/**
 * Adds traffic control (tc) rules for each virtual interface.
 */
static int vlanSubif_addTcRules(const char *lowerDevName, const char *vlanDevName,
    const uint8_t *macAddr, int isRouted, signed int vlanId, int tpid)
{
    if (vlanSubif_isVlanValid(vlanId))
        return vlanSubif_addTaggedTcRules(lowerDevName, vlanId, tpid);

    return vlanSubif_addUntaggedTcRules(lowerDevName, vlanDevName, macAddr, isRouted);
}

/**
 * Deletes traffic control (tc) rules associated with a VLAN interface.
 */
static int vlanSubif_deleteTcRules(const char *lowerDevName, const char *vlanDevName,
    int isRouted, signed int vlanId, const uint8_t *macNum)
{
    VLANSUBIF_LOG_INFO("Delete rules on Interface %s, with vlanDev %s\n", lowerDevName, vlanDevName);

    vlanSubif_clearTcRulesByIfName(lowerDevName, vlanDevName, isRouted, vlanId, macNum);

    return 0;
}

/**
 * Sets the arp_ignore sysctl parameter for the specified interface.
 */
static void vlanSubif_setArpIgnore(const char *ifName, int value)
{
    char path[128];
    char valStr[2];
    int fd;

    snprintf(path, sizeof(path), "/proc/sys/net/ipv4/conf/%s/arp_ignore", ifName);
    fd = open(path, O_WRONLY);
    if (fd >= 0)
    {
        valStr[0] = value ? '1' : '0';
        valStr[1] = '\n';
        if (write(fd, valStr, 2) < 0)
        {
            VLANSUBIF_LOG_ERROR("Failed to write to %s\n", path);
        }
        close(fd);
    }
    else
    {
        VLANSUBIF_LOG_ERROR("Failed to open %s\n", path);
    }
}

/*
 * Public functions
 */

static int init_ref_count = 0;

/**
 * Initializes the VLAN sub-interface module and its resources.
 */
int vlanSubif_init(void)
{
    pthread_once(&mutex_init_once, init_mutex);
    pthread_mutex_lock(&vlan_dev_list_mutex);
    if (init_ref_count == 0)
    {
#ifdef VLAN_SUBIF_LOG_REDIRECT_TO_FILE
        vlanSubif_logRedirect(logDestFile);
#endif
    }
    init_ref_count++;
    pthread_mutex_unlock(&vlan_dev_list_mutex);
    return 0;
}

/**
 * Cleans up and releases resources used by the VLAN sub-interface module.
 */
void vlanSubif_cleanup(void)
{
    pthread_once(&mutex_init_once, init_mutex);
    pthread_mutex_lock(&vlan_dev_list_mutex);
    if (init_ref_count > 0)
    {
        init_ref_count--;
        if (init_ref_count == 0)
        {
#ifdef VLAN_SUBIF_LOG_REDIRECT_TO_FILE
            vlanSubif_logRedirect(logDestStdErr);
#endif
        }
    }
    pthread_mutex_unlock(&vlan_dev_list_mutex);
}

/*
 * VLAN subif APIs
 */

/**
 * Creates a new VLAN sub-interface with the specified options and configuration.
 */
int vlanSubif_createVlanInterface(const char *lowerDevName, signed int vlanId,
    const vlansubif_options_t *options)
{
    char vlanIface[BUFLEN_32];
    const char *vlanIfaceName;
    int was_initialized = (init_ref_count > 0);
    UBOOL8 isTagged = vlanSubif_isVlanValid(vlanId);
    UBOOL8 isMcastDisabled = (options != NULL && options->is_multicast_disabled);
    UBOOL8 isRouted = (options != NULL &&
        (options->service_type == VLANSUBIF_WAN_ROUTE));
    UBOOL8 isWan = (options != NULL &&
        ((options->service_type == VLANSUBIF_WAN_ROUTE) ||
         (options->service_type == VLANSUBIF_WAN_BRIDGE)));
    int pbit = (options != NULL) ? options->pbit : 0;
    int tpid = (options != NULL && options->tpid) ? options->tpid : ETH_P_8021Q;
    int ret  = 0;
    char cmd[VLAN_SUBIF_MAX_CMD_LENGTH];
    uint8_t macNum[MAC_ADDR_LEN] = {0};
    vlan_dev_node_t *node;

    vlanSubif_init();
    pthread_mutex_lock(&vlan_dev_list_mutex);
    

    if (options != NULL && options->name != NULL)
    {
        vlanIfaceName = options->name;
    }
    else
    {
        vlanSubif_IntfName(lowerDevName, vlanId, vlanIface, sizeof(vlanIface));
        vlanIfaceName = vlanIface;
    }

    if (!genutil_validateIfname(lowerDevName) || !genutil_validateIfname(vlanIfaceName))
    {
        VLANSUBIF_LOG_ERROR("Invalid interface name(s) lower %s vlan %s.\n",
            lowerDevName, vlanIfaceName);
        return -EINVAL;
    }

    vlanSubif_addDefBrRulesForMscs();

    VLANSUBIF_LOG_DEBUG("Create %s over %s. vlan_id=%d is_mcast_disabled=%d "
                        "is_routed=%d pbit=%d tpid=0x%x\n",
                        vlanIfaceName, lowerDevName, vlanId, isMcastDisabled,
                        isRouted, pbit, tpid);

    /* Check if the virtual interface is already create, delete it if yes */
    vlanSubif_checkAndDeleteExisting(vlanIfaceName);

    cmd[sizeof(cmd) - 1] = 0;
    if(!vlanSubif_qdiscExist(lowerDevName))
    {
        vlanSubif_qdiscAdd(lowerDevName);
    }

    /* Create the virtual interface */
    if (isTagged)
    {
        ret = vlanSubif_createTaggedInterface(lowerDevName, vlanIfaceName, vlanId, tpid, pbit);
        if (ret)
            goto CreateItfFail;
    }
    else
    {
        ret = vlanSubif_createUntaggedInterface(lowerDevName, vlanIfaceName, isRouted);
        if (ret)
            goto CreateItfFail;
    }

    /* Allocate MAC address if needed */
    ret = vlanSubif_allocMacAddrForInterface(lowerDevName, vlanIfaceName, macNum, isRouted);
    if (ret)
        goto AllocaMacFail;

    /* Install traffic control rules for this virtual interface. */
    ret = vlanSubif_addTcRules(lowerDevName, vlanIfaceName, macNum, isRouted, vlanId, tpid);
    if (ret)
        goto AddRuleFail;

    /* Set IFF_MULTICAST flag */
    ret = vlanSubif_setMulticast(vlanIfaceName, isMcastDisabled);
    if (ret)
        goto SetMulticastFlagFail;

    if (isWan)
    {
        /* Do not reply ARP at WAN lower interface */
        VLANSUBIF_LOG_DEBUG("Lower interface %s arp_ignore set to 1\n", lowerDevName);
        vlanSubif_setArpIgnore(lowerDevName, 1);
    }
    VLANSUBIF_LOG_DEBUG("Interface %s created successfully\n", vlanIfaceName);

    /* Bring interface up */
    if (sysUtl_setInterfaceFlags(vlanIfaceName, IFF_UP, 0))
    {
        VLANSUBIF_LOG_DEBUG("sysUtl_setInterfaceFlags up %s failed\n", vlanIfaceName);
    }

    /* Store the node */
    lower_dev_node_t *lowerNode = vlanSubif_getLowerDevNode(lowerDevName, 1);
    if (!lowerNode)
    {
        ret = -ENOMEM;
        goto SetMulticastFlagFail;
    }

    node = (vlan_dev_node_t *)malloc(sizeof(vlan_dev_node_t));
    if (!node) 
    {
        VLANSUBIF_LOG_ERROR("Memory allocation failed");
        ret = -ENOMEM;
        goto SetMulticastFlagFail;
    }

    memset(node, 0, sizeof(*node));
    strncpy(node->deviceName, vlanIfaceName, sizeof(node->deviceName) - 1);
    node->vlanId = vlanId;
    memcpy(node->mac, macNum, sizeof(macNum));
    if (options)
    {
        memcpy(&node->options, options, sizeof(vlansubif_options_t));
    }
    dlist_append(&node->node, &lowerNode->vlan_dev_list);
    lowerNode->vlanDevCount++;

    /* Print the virtual devices */
    lower_dev_node_t *l_pos;
    vlan_dev_node_t *v_pos;
    dlist_for_each_entry(l_pos, &lower_dev_list, node)
    {
        dlist_for_each_entry(v_pos, &l_pos->vlan_dev_list, node)
        {
            VLANSUBIF_LOG_DEBUG("List the Node: %s on top of %s with vlan %u\n",
                v_pos->deviceName, l_pos->lowerDevName, v_pos->vlanId);
        }
    }

    if (!was_initialized)
        vlanSubif_cleanup();

    pthread_mutex_unlock(&vlan_dev_list_mutex);
    return 0;

SetMulticastFlagFail:
    vlanSubif_deleteTcRules(lowerDevName, vlanIfaceName, isRouted, vlanId, macNum);
AddRuleFail:
    vlanSubif_releaseMacAddr(isRouted, macNum);
AllocaMacFail:
    vlanSubif_netlinkDeleteIf(vlanIfaceName);
CreateItfFail:
    if (!was_initialized)
        vlanSubif_cleanup();

    pthread_mutex_unlock(&vlan_dev_list_mutex);
    return ret;
}

/**
 * Deletes an existing virtual interface and cleans up its associated rules and resources.
 */
int vlanSubif_deleteVlanInterface(const char *vlanDevName)
{
    int was_initialized = (init_ref_count > 0);
    int isRouted = 0;
    char lowerDevName[BUFLEN_32] = {0};
    int isWan = 1; /* RDKB context, it always is WAN. */
    int vlanId = 0;
    lower_dev_node_t *lowerNode = NULL;
    vlan_dev_node_t *found_node = NULL;
    int  ret;

    vlanSubif_init();
    pthread_mutex_lock(&vlan_dev_list_mutex);

    VLANSUBIF_LOG_DEBUG(">>>>>> vlanDevName %s\n", vlanDevName?vlanDevName:"NULL");

    if (!genutil_validateIfname(vlanDevName))
    {
        pthread_mutex_unlock(&vlan_dev_list_mutex);
        return -1;
    }

    found_node = vlanSubif_findVlanDevNode(vlanDevName, &lowerNode);

    if (!found_node || !lowerNode)
    {
        VLANSUBIF_LOG_ERROR("Interface %s not found in vlan_dev_list\n", vlanDevName);
        pthread_mutex_unlock(&vlan_dev_list_mutex);
        return 0;
    }

    isRouted = (found_node->options.service_type == VLANSUBIF_WAN_ROUTE);
    isWan = (found_node->options.service_type > VLANSUBIF_LAN_BRIDGE);
    vlanId = found_node->vlanId;
    strncpy(lowerDevName, lowerNode->lowerDevName, sizeof(lowerDevName) - 1);

    if (lowerDevName[0] == '\0')
    {
        VLANSUBIF_LOG_ERROR("Interface vlanDevName %s has no parent\n", vlanDevName);
        pthread_mutex_unlock(&vlan_dev_list_mutex);
        return -1;
    }

    VLANSUBIF_LOG_DEBUG("device %s lower %s isRouted %d isWan %d\n",
            vlanDevName, lowerDevName, isRouted, isWan);
    vlanSubif_deleteTcRules(lowerDevName, vlanDevName, isRouted, vlanId, found_node->mac);

    vlanSubif_releaseMacAddr(isRouted, found_node->mac);

    ret = vlanSubif_netlinkDeleteIf(vlanDevName);
    if (ret)
    {
        VLANSUBIF_LOG_ERROR("Deleting interface %s failed with error %d\n", vlanDevName, ret);
    }

    dlist_unlink(&found_node->node);
    free(found_node);
    if (lowerNode->vlanDevCount > 0)
    {
        lowerNode->vlanDevCount--;
    }
    vlanSubif_freeLowerDevNodeIfEmpty(lowerNode);

    if (isWan && (lowerNode->vlanDevCount == 0))
    {
        VLANSUBIF_LOG_DEBUG("Lower interface %s arp_ignore set to 0\n", lowerDevName);
        vlanSubif_setArpIgnore(lowerDevName, 0);
    }
    VLANSUBIF_LOG_DEBUG("Interface %s deleted successfully\n", vlanDevName);

    if (!was_initialized)
        vlanSubif_cleanup();

    pthread_mutex_unlock(&vlan_dev_list_mutex);
    return ret;
}

/*
 * vlanSubif_checkUnfreeMac - Stub for RDK build
 *
 * In RDK build, MAC allocation/release is handled differently.
 * This function is a no-op stub to satisfy the linker.
 */
void vlanSubif_checkUnfreeMac(const char *vlanDevName __attribute__((unused)))
{
    return;
}

/**
 * Adds QoS (Quality of Service) VLAN tagging rules for a specific interface.
 */
int vlanSubif_addQosVlanTagRule(const char *vlanDevName, const vlansubif_qos_options_t *options)
{
    /* The pbit remark is done by set skb priority in iptables and ebtables, 
     * then do the mapping at vlan device egress qos mapping.
     * */
    return 0;
}

/**
 * Deletes QoS (Quality of Service) VLAN tagging rules for a specific interface.
 */
int vlanSubif_delQosVlanTagRule(const char *vlanDevName, const vlansubif_qos_options_t *options)
{
    return 0;
}

const char *vlanSubif_IntfName(const char *lowerDevName, signed int vlanId, char *intf_name,
    size_t max_intf_name_size)
{
    if (vlanId < 0)
        vlanId = 0;
    intf_name[max_intf_name_size - 1] = 0;
    
    int vlanIdLen = snprintf(NULL, 0, "%u", vlanId);
    int maxLowerLen = IFNAMSIZ - 1 - 1 - vlanIdLen; // IFNAMSIZ-1 for null, 1 for dot
    
    if (maxLowerLen < 0) maxLowerLen = 0;
    
    snprintf(intf_name, max_intf_name_size, "%.*s.%u", maxLowerLen, lowerDevName, vlanId);
    return intf_name;
}

/**
 * Formats and outputs a log message to the configured destination.
 */
static void vlanSubif_outputBuf(const char * format, va_list args)
{
    char logBuf[512];
    const char * filename = VLAN_SUBIF_LOG_REDIRECT_TO_FILE;

    vsnprintf(logBuf, sizeof(logBuf), format, args);

    if (logDestination == logDestStdErr)
    {
        fprintf(stderr, "%s\n", logBuf);
        fflush(stderr);
    }
    else
    {
        int fd;

        fd = open(filename, O_CREAT | O_APPEND | O_WRONLY | O_NONBLOCK, 0644);
        if (fd < 0)
        {   
            return;
        }

        // write buffer to fd
        if (write(fd, logBuf, strlen(logBuf)) < (SINT32) strlen(logBuf))
           printf("ulog_trace: write failed!\n");

        close(fd);
    }
}

#ifdef CMS_MEM_LEAK_TRACING
 /*
  * Log control
  */
#define HAVE_BACKTRACE_SYMBOLS 1
#define HAVE_EXECINFO_H 1
#define BACKTRACE_STACK_SIZE 64

#ifdef HAVE_LIBUNWIND_H
#include <libunwind.h>
#endif

#ifdef HAVE_EXECINFO_H
#include <execinfo.h>
#endif

#ifdef HAVE_LIBEXC_H
#include <libexc.h>
#endif

/**
 * Custom printf implementation for logging stack traces or debug info.
 */
static void vlanSubif_printf(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vlanSubif_outputBuf(format, args);
    va_end(args);
}
/**
 * Generates and logs a backtrace of the current execution stack.
 */
static void log_stack_trace(void)
{
#ifdef HAVE_LIBUNWIND
    /* Try to use libunwind before any other technique since on ia64
     * libunwind correctly walks the stack in more circumstances than
     * backtrace.
     */
    unw_cursor_t cursor;
    unw_context_t uc;
    unsigned i = 0;

    char procname[256];
    unw_word_t ip, sp, off;

    procname[sizeof(procname) - 1] = '\0';

    if (unw_getcontext(&uc) != 0) {
        goto libunwind_failed;
    }

    if (unw_init_local(&cursor, &uc) != 0) {
        goto libunwind_failed;
    }

    vlanSubif_printf("BACKTRACE:\n");

    do {
        ip = sp = 0;
        unw_get_reg(&cursor, UNW_REG_IP, &ip);
        unw_get_reg(&cursor, UNW_REG_SP, &sp);

        switch (unw_get_proc_name(&cursor,
            procname, sizeof(procname) - 1, &off) ) {
        case 0:
            /* Name found. */
        case -UNW_ENOMEM:
            /* Name truncated. */
            vlanSubif_printf(" #%u %s + %#llx [ip=%#llx] [sp=%#llx]\n",
                i, procname, (long long)off,
                (long long)ip, (long long) sp);
            break;
         default:
         /* case -UNW_ENOINFO: */
         /* case -UNW_EUNSPEC: */
            /* No symbol name found. */
            vlanSubif_printf(" #%u %s [ip=%#llx] [sp=%#llx]\n",
                i, "<unknown symbol>",
                (long long)ip, (long long) sp);
        }
        ++i;
    } while (unw_step(&cursor) > 0);

    return;

libunwind_failed:
    vlanSubif_printf("unable to produce a stack trace with libunwind\n");

#elif HAVE_BACKTRACE_SYMBOLS
    void *backtrace_stack[BACKTRACE_STACK_SIZE];
    size_t backtrace_size;
    char **backtrace_strings;

    /* get the backtrace (stack frames) */
    backtrace_size = backtrace(backtrace_stack,BACKTRACE_STACK_SIZE);
    backtrace_strings = backtrace_symbols(backtrace_stack, backtrace_size);

    vlanSubif_printf("BACKTRACE: %lu stack frames:\n",
        (unsigned long)backtrace_size);

    if (backtrace_strings) {
        int i;

        for (i = 0; i < backtrace_size; i++)
            vlanSubif_printf(" #%u %s\n", i, backtrace_strings[i]);

        /* Leak the backtrace_strings, rather than risk what free() might do */
    }

#elif HAVE_LIBEXC

     /* The IRIX libexc library provides an API for unwinding the stack. See
     * libexc(3) for details. Apparantly trace_back_stack leaks memory, but
     * since we are about to abort anyway, it hardly matters.
     */

#define NAMESIZE 32 /* Arbitrary */

    __uint64_t  addrs[BACKTRACE_STACK_SIZE];
    char *names[BACKTRACE_STACK_SIZE];
    char  namebuf[BACKTRACE_STACK_SIZE * NAMESIZE];

    int i;
    int levels;

    ZERO_ARRAY(addrs);
    ZERO_ARRAY(names);
    ZERO_ARRAY(namebuf);

    /* We need to be root so we can open our /proc entry to walk
    * our stack. It also helps when we want to dump core.
    */
    become_root();

    for (i = 0; i < BACKTRACE_STACK_SIZE; i++) {
        names[i] = namebuf + (i * NAMESIZE);
    }

    levels = trace_back_stack(0, addrs, names,
            BACKTRACE_STACK_SIZE, NAMESIZE - 1);

    vlanSubif_printf("BACKTRACE: %d stack frames:\n", levels);
    for (i = 0; i < levels; i++) {
        vlanSubif_printf(" #%d 0x%" PRIx64 " %s\n", i, addrs[i], names[i]);
    }
#undef NAMESIZE

#else
    vlanSubif_printf("unable to produce a stack trace on this platform\n");
#endif
}

#endif /* CMS_MEM_LEAK_TRACING */

void vlanSubif_log(vlansubif_logLevel_t level, const char *fmt, ...)
{
    va_list args;

    if (level > vlansubif_logLevel)
        return;

    va_start(args, fmt);
    vlanSubif_outputBuf(fmt, args);
    va_end(args);
#ifdef CMS_MEM_LEAK_TRACING
    if (vlansubif_logLevel == VLANSUBIF_LOG_LEVEL_DEBUG)
        log_stack_trace();
#endif
    return;
}

/**
 * Sets the global log level for the VLAN sub-interface module.
 */
int vlansubif_setLogLevel(vlansubif_logLevel_t logLevel)
{
    if(logLevel > VLANSUBIF_LOG_LEVEL_MAX)
    {
        VLANSUBIF_LOG_ERROR("Invalid Log Level: %d (allowed values are 0 to %d)", logLevel, VLANSUBIF_LOG_LEVEL_MAX-1);
        return -EINVAL;
    }
    vlansubif_logLevel = logLevel;
    return 0;
}

/**
 * Retrieves the current global log level.
 */
vlansubif_logLevel_t vlansubif_getLogLevel(void)
{
    return vlansubif_logLevel;
}

/**
 * Checks if a specific log level is currently enabled.
 */
int vlansubif_logLevelIsEnabled(vlansubif_logLevel_t logLevel)
{
    return (vlansubif_logLevel >= logLevel);
}
