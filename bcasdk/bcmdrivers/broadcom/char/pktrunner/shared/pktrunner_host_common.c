/*
<:copyright-BRCM:2022:proprietary:standard

   Copyright (c) 2022 Broadcom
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
*/

#include "pktrunner_shared_arch.h"
#include <rdpa_mw_blog_parse.h>

#include <rdpa_api.h>
#include "pktrunner_common.h"
#include "pktrunner_host_common.h"
#include <bcm_util_func.h>

#if defined(CONFIG_BCM_CSO)
#include <linux/netdevice.h>
#include <linux/inetdevice.h>
#include <net/addrconf.h>
#include <linux/bcm_netdevice.h>
#endif

extern bdmf_object_handle system_obj;

int pktrunner_system_add_host_mac(char *mac_p)
{
    int ret;
    bdmf_index index_unused=0;
    bdmf_mac_t host_mac_entry;

    memcpy(&host_mac_entry, mac_p, sizeof(bdmf_mac_t));

    __logInfo("Adding host MAC <%pM>\n", host_mac_entry.b);

    if (bdmf_mac_is_zero(&host_mac_entry))
        return PKTRUNNER_ERROR_HOST_MAC_INVALID;

    bdmf_lock();

    ret = rdpa_system_host_mac_address_table_add(system_obj, &index_unused, &host_mac_entry);
    if (ret == BDMF_ERR_NORES)
    {
        __logError("ip_class route mac table full\n");
    }
    else
    if (ret != 0)
    {
        __logError("Could not rdpa_system_host_mac_address_table_add\n");
    }


    bdmf_unlock();

    return ret;
}

int pktrunner_system_delete_host_mac(char *mac_p)
{
    int ret;
    bdmf_index index=0;
    bdmf_mac_t host_mac_entry;

    memcpy(&host_mac_entry, mac_p, sizeof(bdmf_mac_t));

    __logInfo("Removing host MAC <%pM>\n", host_mac_entry.b);

    if (bdmf_mac_is_zero(&host_mac_entry))
        return PKTRUNNER_ERROR_HOST_MAC_INVALID;

    bdmf_lock();

    ret = rdpa_system_host_mac_address_table_find(system_obj, &index, &host_mac_entry);
    if (ret != 0)
    {
        __logError("Could not rdpa_system_host_mac_address_table_find\n");
    }
    else
    {
        ret = rdpa_system_host_mac_address_table_delete(system_obj, index);
        if (ret != 0)
        {
            __logError("Error executing rdpa_system_host_mac_address_table_delete index %d ret %d\n", (int)index, ret);
        }
    }

    bdmf_unlock();

    return ret;
}

#if defined(CONFIG_BCM_CSO)
#if defined(CONFIG_IPV6)
static int pktrunner_host_inet6addr_event(struct notifier_block *this, unsigned long event, void *ptr);
#endif
static int pktrunner_host_inetaddr_event(struct notifier_block *this, unsigned long event, void *ptr);

#if defined(CONFIG_IPV6)
static struct notifier_block pktrunner_host_inet6addr_notifier = {
    .notifier_call = pktrunner_host_inet6addr_event,
};
#endif

static struct notifier_block pktrunner_host_inetaddr_notifier = {
    .notifier_call = pktrunner_host_inetaddr_event,
};

/* Loopback/dummy netdevs never get real traffic - don't waste a HW table slot on them. */
static inline bool pktrunner_host_addr_dev_is_excluded(struct net_device *dev)
{
    return (dev->flags & IFF_LOOPBACK) || is_netdev_dummy_dev(dev);
}

#if defined(CONFIG_IPV6)
static int pktrunner_host_inet6addr_event(struct notifier_block *this, unsigned long event, void *ptr)
{
    struct inet6_ifaddr *ifa = (struct inet6_ifaddr *)ptr;
    int ret;
    bdmf_index index=0;
    bdmf_ipv6_t ipv6_host_address;
    uint32_t accel = 0;

    if (pktrunner_host_addr_dev_is_excluded(ifa->idev->dev))
        return NOTIFY_DONE;

    memcpy(&ipv6_host_address, &ifa->addr, 16);

    switch (event) {
    case NETDEV_UP:
        __logDebug("Adding IPv6 host address %pI6", &ifa->addr);
        ret = rdpa_system_ipv6_host_address_table_add(system_obj, &index, &ipv6_host_address);
        if((ret != 0) || (index == BDMF_INDEX_UNASSIGNED))
        {
            PKTRUNNER_STATE(accel).ipv6_add_fail++;
            __logDebug("Could not rdpa_system_ipv6_host_address_table_add ret=%d", ret);
        }

        break;
    case NETDEV_DOWN:
        __logInfo("Removing IPv6 host address %pI6", &ifa->addr);
        ret = rdpa_system_ipv6_host_address_table_find(system_obj, &index, &ipv6_host_address);
        if(ret != 0)
        {
            PKTRUNNER_STATE(accel).ipv6_del_fail++;
            __logDebug("Could not rdpa_system_ipv6_host_address_table_find ret=%d", ret);
        }
        else
        {
            ret = rdpa_system_ipv6_host_address_table_delete(system_obj, index);
            if(ret != 0)
            {
                PKTRUNNER_STATE(accel).ipv6_del_fail++;
                __logDebug("Could not rdpa_system_ipv6_host_address_table_delete ret=%d", ret);
            }
        }

        break;
    }

    return NOTIFY_DONE;
}
#endif /* CONFIG_IPV6 */

static int pktrunner_host_inetaddr_event(struct notifier_block *this, unsigned long event, void *ptr)
{
    struct in_ifaddr *ifa = (struct in_ifaddr *)ptr;
    int ret;
    bdmf_index index=0;
    bdmf_ipv4 ipv4_host_address;
    uint32_t accel = 0;

    if (pktrunner_host_addr_dev_is_excluded(ifa->ifa_dev->dev))
        return NOTIFY_DONE;

    ipv4_host_address = (bdmf_ipv4)be32_to_cpu(ifa->ifa_local);

    switch (event) {
    case NETDEV_UP:
        __logDebug("Adding IPv4 host address %pI4", &ifa->ifa_local);
        ret = rdpa_system_ipv4_host_address_table_add(system_obj, &index, ipv4_host_address);
        if((ret != 0) || (index == BDMF_INDEX_UNASSIGNED))
        {
            PKTRUNNER_STATE(accel).ipv4_add_fail++;
            __logDebug("Could not rdpa_system_ipv4_host_address_table_add ret=%d", ret);
        }
        break;

    case NETDEV_DOWN:
        __logDebug("Removing IPv4 host address %pI4", &ifa->ifa_local);
        ret = rdpa_system_ipv4_host_address_table_find(system_obj, &index, &ipv4_host_address);
        if(ret != 0)
        {
            PKTRUNNER_STATE(accel).ipv4_del_fail++;
            __logDebug("Could not rdpa_system_ipv4_host_address_table_find ret=%d", ret);
        }
        else
        {
            ret = rdpa_system_ipv4_host_address_table_delete(system_obj, index);
            if(ret != 0)
            {
                PKTRUNNER_STATE(accel).ipv4_del_fail++;
                __logDebug("Could not rdpa_system_ipv4_host_address_table_delete ret=%d", ret);
            }
        }
        break;
    }

    return NOTIFY_DONE;
}

void pktrunner_host_common_construct(void)
{
    register_inetaddr_notifier(&pktrunner_host_inetaddr_notifier);
#if defined(CONFIG_IPV6)
    register_inet6addr_notifier(&pktrunner_host_inet6addr_notifier);
#endif
}

void pktrunner_host_common_destruct(void)
{
    unregister_inetaddr_notifier(&pktrunner_host_inetaddr_notifier);
#if defined(CONFIG_IPV6)
    unregister_inet6addr_notifier(&pktrunner_host_inet6addr_notifier);
#endif
}
#endif /* CONFIG_BCM_CSO */
