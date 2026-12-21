/*
  <:copyright-BRCM:2017:proprietary:standard

  Copyright (c) 2017 Broadcom 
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

/*
*******************************************************************************
*
* File Name  : archer_host.c
*
* Description: Management of Host MAC Addresses
*
*******************************************************************************
*/

#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include <linux/netdevice.h>
#include <linux/inetdevice.h>
#if defined(CONFIG_IPV6)
#include <net/ipv6.h>
#endif
#include <net/addrconf.h>

#include "sysport_rsb.h"
#include "sysport_classifier.h"
#include "sysport_driver.h"

#include "archer.h"
#include "archer_driver.h"
#include "archer_host.h"

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/

#define ARCHER_HOST_MODE_DEFAULT    ARCHER_MODE_L2_L3

/* Device MAC address */
typedef struct {
    BlogEthAddr_t mac_addr;
    uint16_t ref_count;
} host_mac_addr_table_t;

/* Device, and index to MAC address in host_mac_addr_table */
#if !IS_ENABLED(CONFIG_BCM_FPI)
typedef struct {
    struct net_device *dev_p;
    uint16_t mac_index;
    uint16_t ref_count;
} host_dev_table_t;
#endif

static host_mac_addr_table_t host_mac_addr_table_g[ARCHER_HOST_MAC_ADDR_TABLE_SIZE];

archer_mode_t archer_mode_g = ARCHER_HOST_MODE_DEFAULT;

/*******************************************************************************
 *
 * MAC Address Hash Table
 *
 *******************************************************************************/

archer_host_hash_table_t archer_host_hash_table_g;

static int archer_host_hash_table_add(BlogEthAddr_t *addr_p)
{
    int bucket_index = archer_host_hash_table_bucket_index(addr_p);
    archer_host_hash_table_bucket_t *bucket_p =
        &archer_host_hash_table_g.bucket[bucket_index];
    int entry_index;

    for(entry_index=0; entry_index<ARCHER_HOST_HASH_TABLE_ENTRY_MAX; ++entry_index)
    {
        archer_host_hash_table_entry_t *entry_p = &bucket_p->entry[entry_index];

        if(!entry_p->valid)
        {
            entry_p->valid = 1;
            entry_p->addr = *addr_p;

            return 0;
        }
    }

    archer_host_hash_table_g.enabled = 0;

    bcm_print("Could not Add MAC Address to Hash Table: " BLOG_ETH_ADDR_FMT,
              addr_p->u8[0], addr_p->u8[1], addr_p->u8[2],
              addr_p->u8[3], addr_p->u8[4], addr_p->u8[5]);

    return -1;
}

static int archer_host_hash_table_delete(BlogEthAddr_t *addr_p)
{
    int bucket_index = archer_host_hash_table_bucket_index(addr_p);
    archer_host_hash_table_bucket_t *bucket_p =
        &archer_host_hash_table_g.bucket[bucket_index];
    int entry_index;

    for(entry_index=0; entry_index<ARCHER_HOST_HASH_TABLE_ENTRY_MAX; ++entry_index)
    {
        archer_host_hash_table_entry_t *entry_p = &bucket_p->entry[entry_index];

        if(entry_p->valid)
        {
            if(entry_p->addr.u16[0] == addr_p->u16[0] &&
               entry_p->addr.u16[1] == addr_p->u16[1] &&
               entry_p->addr.u16[2] == addr_p->u16[2])
            {
                memset(entry_p, 0, sizeof(archer_host_hash_table_entry_t));

                return 0;
            }
        }
    }

    __logError("Could not Delete MAC Address from Hash Table: " BLOG_ETH_ADDR_FMT,
               addr_p->u8[0], addr_p->u8[1], addr_p->u8[2],
               addr_p->u8[3], addr_p->u8[4], addr_p->u8[5]);

    return -1;
}

static void archer_host_hash_table_init(void)
{
    memset(&archer_host_hash_table_g, 0, sizeof(archer_host_hash_table_t));

    archer_host_hash_table_g.enabled = 1;
}

/*******************************************************************************
 *
 * System Port MLT
 *
 *******************************************************************************/

static int archer_host_mlt_config(sysport_driver_mlt_cmd_t cmd,
                                  unsigned char *dev_addr)
{
#if !IS_ENABLED(CONFIG_BCM_CROSSBOW)
    int rxq_index = SYSPORT_DRIVER_RXQ_INDEX_LAN;
#endif
    sysport_driver_mlt_data_t mlt_data;
    sysport_driver_mlt_index_t mlt_index;
    uint16_t mac_da_47_32;
    uint32_t mac_da_31_0;

    mlt_data.data1 = 0;
    mlt_data.valid = 1;
#if !IS_ENABLED(CONFIG_BCM_CROSSBOW)
    mlt_data.mac_da_type = SYSPORT_MLT_MAC_ADDR_TYPE_HOST;
    mlt_data.rxq_index = rxq_index;
#endif
    memcpy(&mac_da_47_32, &dev_addr[0], 2);
    memcpy(&mac_da_31_0, &dev_addr[2], 4);
    mlt_data.mac_da_47_32 = ntohs(mac_da_47_32);
    mlt_data.mac_da_31_0 = ntohl(mac_da_31_0);

//    bcm_print("%s: cmd %d, valid %d, mac_da_type %d, rxq_index %d, mac_da_47_32 0x%04X, mac_da_31_0 0x%08X\n", __FUNCTION__, cmd, mlt_data.valid, mlt_data.mac_da_type, mlt_data.rxq_index, mlt_data.mac_da_47_32, mlt_data.mac_da_31_0);

    return sysport_driver_mlt_cmd(cmd, &mlt_data, &mlt_index);
}

static inline void archer_host_mlt_add(BlogEthAddr_t *addr_p)
{
    int ret = archer_host_mlt_config(SYSPORT_DRIVER_MLT_CMD_WRITE, addr_p->u8);
    if(ret < SYSPORT_DRIVER_MLT_CMD_SUCCESS)
    {
        __logError("Could not SYSPORT_DRIVER_MLT_CMD_WRITE: ret %d", ret);
    }
}

static inline void archer_host_mlt_delete(BlogEthAddr_t *addr_p)
{
    archer_host_mlt_config(SYSPORT_DRIVER_MLT_CMD_CLEAR, addr_p->u8);
}

/*******************************************************************************
 *
 * MAC Address Table
 *
 *******************************************************************************/

static ARCHER_HOST_ERROR_t archer_host_mac_addr_table_set(uint32_t xi_table_index,
                                                          const BlogEthAddr_t *xi_host_mac_addr,
                                                          uint16_t xi_ref_count)
{
    if(xi_table_index >= ARCHER_HOST_MAC_ADDR_TABLE_SIZE)
    {
        return ARCHER_HOST_ERROR_HOST_MAC_ADDR_TABLE_INDEX_INVALID;
    }

    /* Store MAC address in a local table so we can return in the get accessor */
    host_mac_addr_table_g[xi_table_index].mac_addr = *xi_host_mac_addr;
    host_mac_addr_table_g[xi_table_index].ref_count = xi_ref_count;

    return ARCHER_HOST_OK;
}

ARCHER_HOST_ERROR_t archer_host_mac_addr_table_get(uint32_t xi_table_index,
                                                   BlogEthAddr_t *xo_host_mac_addr,
                                                   uint16_t *xo_ref_count)
{
    if(xi_table_index >= ARCHER_HOST_MAC_ADDR_TABLE_SIZE)
    {
        return ARCHER_HOST_ERROR_HOST_MAC_ADDR_TABLE_INDEX_INVALID;
    }

    /* Look up address in local table. */
    *xo_host_mac_addr = host_mac_addr_table_g[xi_table_index].mac_addr;
    *xo_ref_count = host_mac_addr_table_g[xi_table_index].ref_count;

    return ARCHER_HOST_OK;
}

static ARCHER_HOST_ERROR_t archer_host_mac_addr_table_find(uint16_t *index_p,
                                                           host_mac_addr_table_t *entry)
{
    uint32_t ii;

    /*Search for entry with matching address and greater than zero reference count*/
    for(ii = 0; ii < ARCHER_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        BlogEthAddr_t test_val;
        uint16_t ref_count;
        int res = archer_host_mac_addr_table_get(ii, &test_val, &ref_count);
        BCM_ASSERT(!res);

        if(ref_count && !memcmp(test_val.u8, entry->mac_addr.u8, sizeof(BlogEthAddr_t)))
        {
            /* Entry found. Set the index to return */
            *index_p = ii;

            return ARCHER_HOST_OK;
        }
    }

    /* Not found */
    return ARCHER_HOST_ERROR_NOENT;
}

static ARCHER_HOST_ERROR_t archer_host_mac_addr_table_add(uint16_t *index_p,
                                                          host_mac_addr_table_t *entry)
{
    BlogEthAddr_t dummy;
    uint16_t ref_count;
    uint32_t ii;
    int res;

    /* Search for entry. Bump reference count if found. */
    if(!archer_host_mac_addr_table_find(index_p, entry))
    {
        res = archer_host_mac_addr_table_get(*index_p, &dummy, &ref_count);
        BCM_ASSERT(!res);

        archer_host_mac_addr_table_set(*index_p, &entry->mac_addr, ++ref_count);

        return ARCHER_HOST_OK;
    }

    /* Find a free entry. Reference count 0 means entry is free. */
    for(ii = 0; ii < ARCHER_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        res = archer_host_mac_addr_table_get(ii, &dummy, &ref_count);
        BCM_ASSERT(!res);

        if(!ref_count)
        {
            /* Free entry found. Use it */
            archer_host_mac_addr_table_set(ii, &entry->mac_addr, 1);

            /* Add MAC Address to Hash Table */
            archer_host_hash_table_add(&entry->mac_addr);

            /* Add MAC Address to MLT */
            archer_host_mlt_add(&entry->mac_addr);

            /* set the index to return */
            *index_p = ii;

            return ARCHER_HOST_OK;
        }
    }

    /* No free entries available */
    return ARCHER_HOST_ERROR_NORES;
}

static ARCHER_HOST_ERROR_t archer_host_mac_addr_table_delete(uint16_t index)
{
    BlogEthAddr_t host_mac_addr;
    uint16_t ref_count;
    int res;

    /*Decrement reference count at index if not zero.*/
    res = archer_host_mac_addr_table_get(index, &host_mac_addr, &ref_count);
    BCM_ASSERT(!res);

    if(ref_count)
    {
        archer_host_mac_addr_table_set(index, &host_mac_addr, --ref_count);

        if(!ref_count)
        {
            /* Delete MAC Address from Hash Table */
            archer_host_hash_table_delete(&host_mac_addr);

            /* Delete MAC Address from MLT */
            archer_host_mlt_delete(&host_mac_addr);
        }

        return ARCHER_HOST_OK;
    }
    else
    {
        return ARCHER_HOST_ERROR_NOENT;
    }
}

static void archer_host_mac_addr_table_dump(void)
{
    BlogEthAddr_t mac_addr;
    uint16_t ref_count;
    uint32_t ii;
    int res;

    bcm_print("idx                  MAC  mac_ref  hash_table (%s)\n",
              archer_host_hash_table_g.enabled ? "Enabled" : "Disabled");

    for(ii = 0; ii < ARCHER_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        res = archer_host_mac_addr_table_get(ii, &mac_addr, &ref_count);
        BCM_ASSERT(!res);

        if(ref_count)
        {
            bcm_print("%3u  <%02x:%2x:%02x:%02x:%02x:%02x>  %7d  %s\n", ii, 
                      mac_addr.u8[0], mac_addr.u8[1], mac_addr.u8[2],
                      mac_addr.u8[3], mac_addr.u8[4], mac_addr.u8[5], ref_count,
                      archer_host_hash_table_match(&mac_addr) ? "Yes" : "No");
        }
    }
}

/*******************************************************************************
 *
 * API
 *
 *******************************************************************************/

#if !IS_ENABLED(CONFIG_BCM_FPI)

int archer_add_host_mac(char *mac_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    BlogEthAddr_t zero_mac = {};
    uint16_t mac_index;
    int ret;

    if((mac_p == NULL) || !memcmp(mac_p, zero_mac.u8, sizeof(BlogEthAddr_t)))
    {
        return ARCHER_HOST_ERROR_HOST_MAC_INVALID;
    }

    memcpy(host_mac_addr_entry.mac_addr.u8, mac_p, ETH_ALEN);
    host_mac_addr_entry.ref_count = 0;
    ret = archer_host_mac_addr_table_add(&mac_index, &host_mac_addr_entry);
    return ret;
}

int archer_del_host_mac(char *mac_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    uint16_t mac_index;
    int ret;

    if((mac_p == NULL))
    {
        return ARCHER_HOST_ERROR_HOST_MAC_INVALID;
    }

    memcpy(host_mac_addr_entry.mac_addr.u8, mac_p, ETH_ALEN);
    host_mac_addr_entry.ref_count = 0;

    ret = archer_host_mac_addr_table_find(&mac_index, &host_mac_addr_entry);

    if(ret == ARCHER_HOST_OK)
    {
		ret = archer_host_mac_addr_table_delete(mac_index);
    }


    return ret;
}

#endif /* !CONFIG_BCM_FPI */

#if IS_ENABLED(CONFIG_BCM_FPI) && IS_ENABLED(CONFIG_BCM_CROSSBOW)

ARCHER_HOST_ERROR_t archer_host_fpi_mac_addr_add(BlogEthAddr_t *mac_addr_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    uint16_t index;

    host_mac_addr_entry.mac_addr = *mac_addr_p;
    host_mac_addr_entry.ref_count = 0;

    return archer_host_mac_addr_table_add(&index, &host_mac_addr_entry);
}

ARCHER_HOST_ERROR_t archer_host_fpi_mac_addr_delete(BlogEthAddr_t *mac_addr_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    uint16_t index;
    int ret;

    host_mac_addr_entry.mac_addr = *mac_addr_p;
    host_mac_addr_entry.ref_count = 0;

    ret = archer_host_mac_addr_table_find(&index, &host_mac_addr_entry);

    if(ret == ARCHER_HOST_OK)
    {
        return archer_host_mac_addr_table_delete(index);
    }

    return ARCHER_HOST_ERROR_NOENT;
}

#endif /* CONFIG_BCM_FPI && CONFIG_BCM_CROSSBOW */

int archer_host_mac_table_match(uint8_t *packet_p)
{
    int ii;

    for(ii = 0; ii < ARCHER_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        host_mac_addr_table_t *table_p = &host_mac_addr_table_g[ii];

        if(table_p->ref_count)
        {
            uint32_t *table_u32_p = (uint32_t *)&table_p->mac_addr.u16[0];
            uint32_t *packet_u32_p = (uint32_t *)packet_p;

            if(*table_u32_p == *packet_u32_p &&
               table_p->mac_addr.u16[2] == ((BlogEthAddr_t *)(packet_p))->u16[2])
            {
                return 1;
            }
        }
    }

    return 0;
}

int archer_host_mode_set(archer_mode_t mode)
{
    char *mode_name;

    switch(mode)
    {
        case ARCHER_MODE_L3:
            sysport_driver_parser_mode_set(1);
            archer_mode_g = mode;
            mode_name = "L3";
            break;

        case ARCHER_MODE_L2_L3:
            sysport_driver_parser_mode_set(0);
            archer_mode_g = mode;
            mode_name = "L2+L3";
            break;

        default:
            __logError("Invalid mode %d\n", mode);
            return -1;
    }

    bcm_print("Archer Mode set to %s\n", mode_name);

    return 0;
}

void archer_host_mode_get(archer_mode_t *mode_p)
{
    *mode_p = archer_mode_g;
}

static int archer_host_fc_accel_mode_set(uint32_t accel_mode)
{
    int ret;

    switch(accel_mode)
    {
        case BLOG_ACCEL_MODE_L3:
            ret = archer_host_mode_set(ARCHER_MODE_L3);
            break;

        case BLOG_ACCEL_MODE_L23:
            ret = archer_host_mode_set(ARCHER_MODE_L2_L3);
            break;

        default:
            __logError("Invalid accel_mode %d\n", accel_mode);
            ret = -1;
    }

    return ret;
}

void archer_host_info_dump(void)
{
    bcm_print("Archer Mode: %s\n\n",
              (archer_mode_g == ARCHER_MODE_L3) ? "L3" : "L2+L3");

    bcm_print("\nArcher Host MAC Address Table\n");
    archer_host_mac_addr_table_dump();
}

int __init archer_host_construct(void)
{
    archer_host_hash_table_init();

    memset(host_mac_addr_table_g, 0,
           sizeof(host_mac_addr_table_t) * ARCHER_HOST_MAC_ADDR_TABLE_SIZE);

    archer_host_mode_set(ARCHER_HOST_MODE_DEFAULT);

    /* bind to acceleration mode function hook used by blog/flow_cache */
    blog_accel_mode_set_fn = archer_host_fc_accel_mode_set;

    /* Set the Archer acceleration mode to be in sync with blog/flow cache */
    archer_host_fc_accel_mode_set( blog_support_get_accel_mode() );

    bcm_print("Initialized Archer Host Layer\n");

    return 0;
}

void __exit archer_host_destruct(void)
{
    blog_accel_mode_set_fn = NULL;
}
