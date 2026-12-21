/*
  <:copyright-BRCM:2025:proprietary:standard

  Copyright (c) 2025 Broadcom 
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
* File Name  : crossbow_host.c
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
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#if defined(CONFIG_IPV6)
#include <net/ipv6.h>
#endif
#include <net/addrconf.h>

#include "crossbow_rsb.h"
#include "crossbow_classifier.h"
#include "crossbow_driver.h"
#include "crossbow_host.h"

/*******************************************************************************
 *
 * Global Variables and Definitions
 *
 *******************************************************************************/

#define CROSSBOW_HOST_MODE_DEFAULT    CROSSBOW_MODE_L2_L3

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

static host_mac_addr_table_t host_mac_addr_table_g[CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE];

static crossbow_mode_t crossbow_mode_g = CROSSBOW_HOST_MODE_DEFAULT;

/*******************************************************************************
 *
 * Crossbow MLT
 *
 *******************************************************************************/

static int crossbow_host_mlt_config(crossbow_hw_mlt_cmd_t cmd,
                                    unsigned char *dev_addr)
{
    crossbow_hw_mlt_data_t mlt_data;
    crossbow_hw_mlt_index_t mlt_index;
    uint16_t mac_da_47_32;
    uint32_t mac_da_31_0;

    mlt_data.data1 = 0;
    mlt_data.valid = 1;

    memcpy(&mac_da_47_32, &dev_addr[0], 2);
    memcpy(&mac_da_31_0, &dev_addr[2], 4);

    mlt_data.mac_da_47_32 = ntohs(mac_da_47_32);
    mlt_data.mac_da_31_0 = ntohl(mac_da_31_0);

//    bcm_print("%s: cmd %d, valid %d, mac_da_type %d, rxq_index %d, mac_da_47_32 0x%04X, mac_da_31_0 0x%08X\n", __FUNCTION__, cmd, mlt_data.valid, mlt_data.mac_da_type, mlt_data.rxq_index, mlt_data.mac_da_47_32, mlt_data.mac_da_31_0);

    return crossbow_hw_mlt_cmd(cmd, &mlt_data, &mlt_index);
}

static inline void crossbow_host_mlt_add(BlogEthAddr_t *addr_p)
{
    int ret = crossbow_host_mlt_config(CROSSBOW_HW_MLT_CMD_WRITE, addr_p->u8);
    if(ret < CROSSBOW_HW_MLT_CMD_SUCCESS)
    {
        __logError("Could not CROSSBOW_HW_MLT_CMD_WRITE: ret %d", ret);
    }
}

static inline void crossbow_host_mlt_delete(BlogEthAddr_t *addr_p)
{
    crossbow_host_mlt_config(CROSSBOW_HW_MLT_CMD_CLEAR, addr_p->u8);
}

/*******************************************************************************
 *
 * MAC Address Table
 *
 *******************************************************************************/

static crossbow_host_ret_t
crossbow_host_mac_addr_table_set(uint32_t xi_table_index,
                                 const BlogEthAddr_t *xi_host_mac_addr,
                                 uint16_t xi_ref_count)
{
    if(xi_table_index >= CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE)
    {
        return CROSSBOW_HOST_ERROR_HOST_MAC_ADDR_TABLE_INDEX_INVALID;
    }

    /* Store MAC address in a local table so we can return in the get accessor */
    host_mac_addr_table_g[xi_table_index].mac_addr = *xi_host_mac_addr;
    host_mac_addr_table_g[xi_table_index].ref_count = xi_ref_count;

    return CROSSBOW_HOST_OK;
}

static crossbow_host_ret_t
crossbow_host_mac_addr_table_get(uint32_t xi_table_index,
                                 BlogEthAddr_t *xo_host_mac_addr,
                                 uint16_t *xo_ref_count)
{
    if(xi_table_index >= CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE)
    {
        return CROSSBOW_HOST_ERROR_HOST_MAC_ADDR_TABLE_INDEX_INVALID;
    }

    /* Look up address in local table. */
    *xo_host_mac_addr = host_mac_addr_table_g[xi_table_index].mac_addr;
    *xo_ref_count = host_mac_addr_table_g[xi_table_index].ref_count;

    return CROSSBOW_HOST_OK;
}

static crossbow_host_ret_t
crossbow_host_mac_addr_table_find(uint16_t *index_p,
                                  host_mac_addr_table_t *entry)
{
    uint32_t ii;

    /*Search for entry with matching address and greater than zero reference count*/
    for(ii = 0; ii < CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        BlogEthAddr_t test_val;
        uint16_t ref_count;
        int res = crossbow_host_mac_addr_table_get(ii, &test_val, &ref_count);
        BCM_ASSERT(!res);

        if(ref_count && !memcmp(test_val.u8, entry->mac_addr.u8, sizeof(BlogEthAddr_t)))
        {
            /* Entry found. Set the index to return */
            *index_p = ii;

            return CROSSBOW_HOST_OK;
        }
    }

    /* Not found */
    return CROSSBOW_HOST_ERROR_NOENT;
}

static crossbow_host_ret_t
crossbow_host_mac_addr_table_add(uint16_t *index_p,
                                 host_mac_addr_table_t *entry)
{
    BlogEthAddr_t dummy;
    uint16_t ref_count;
    uint32_t ii;
    int res;

    /* Search for entry. Bump reference count if found. */
    if(!crossbow_host_mac_addr_table_find(index_p, entry))
    {
        res = crossbow_host_mac_addr_table_get(*index_p, &dummy, &ref_count);
        BCM_ASSERT(!res);

        crossbow_host_mac_addr_table_set(*index_p, &entry->mac_addr, ++ref_count);

        return CROSSBOW_HOST_OK;
    }

    /* Find a free entry. Reference count 0 means entry is free. */
    for(ii = 0; ii < CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        res = crossbow_host_mac_addr_table_get(ii, &dummy, &ref_count);
        BCM_ASSERT(!res);

        if(!ref_count)
        {
            /* Free entry found. Use it */
            crossbow_host_mac_addr_table_set(ii, &entry->mac_addr, 1);

            /* Add MAC Address to MLT */
            crossbow_host_mlt_add(&entry->mac_addr);

            /* set the index to return */
            *index_p = ii;

            return CROSSBOW_HOST_OK;
        }
    }

    /* No free entries available */
    return CROSSBOW_HOST_ERROR_NORES;
}

static crossbow_host_ret_t
crossbow_host_mac_addr_table_delete(uint16_t index)
{
    BlogEthAddr_t host_mac_addr;
    uint16_t ref_count;
    int res;

    /*Decrement reference count at index if not zero.*/
    res = crossbow_host_mac_addr_table_get(index, &host_mac_addr, &ref_count);
    BCM_ASSERT(!res);

    if(ref_count)
    {
        crossbow_host_mac_addr_table_set(index, &host_mac_addr, --ref_count);

        if(!ref_count)
        {
            /* Delete MAC Address from MLT */
            crossbow_host_mlt_delete(&host_mac_addr);
        }

        return CROSSBOW_HOST_OK;
    }
    else
    {
        return CROSSBOW_HOST_ERROR_NOENT;
    }
}

static void crossbow_host_mac_addr_table_dump(struct seq_file *s)
{
    BlogEthAddr_t mac_addr;
    uint16_t ref_count;
    uint32_t ii;
    int res;

    xbow_print(s, "idx                  MAC  mac_ref\n");

    for(ii = 0; ii < CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE; ++ii)
    {
        res = crossbow_host_mac_addr_table_get(ii, &mac_addr, &ref_count);
        BCM_ASSERT(!res);

        if(ref_count)
        {
            xbow_print(s, "%3u  <%02x:%2x:%02x:%02x:%02x:%02x>  %7d\n", ii, 
                      mac_addr.u8[0], mac_addr.u8[1], mac_addr.u8[2],
                      mac_addr.u8[3], mac_addr.u8[4], mac_addr.u8[5], ref_count);
        }
    }
}

/*******************************************************************************
 *
 * API
 *
 *******************************************************************************/

int crossbow_add_host_mac(char *mac_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    BlogEthAddr_t zero_mac = {};
    uint16_t mac_index;
    int ret;

    if((mac_p == NULL) || !memcmp(mac_p, zero_mac.u8, sizeof(BlogEthAddr_t)))
    {
        return CROSSBOW_HOST_ERROR_HOST_MAC_INVALID;
    }

    memcpy(host_mac_addr_entry.mac_addr.u8, mac_p, ETH_ALEN);
    host_mac_addr_entry.ref_count = 0;
    ret = crossbow_host_mac_addr_table_add(&mac_index, &host_mac_addr_entry);
    return ret;
}

int crossbow_del_host_mac(char *mac_p)
{
    host_mac_addr_table_t host_mac_addr_entry;
    uint16_t mac_index;
    int ret;

    if((mac_p == NULL))
    {
        return CROSSBOW_HOST_ERROR_HOST_MAC_INVALID;
    }

    memcpy(host_mac_addr_entry.mac_addr.u8, mac_p, ETH_ALEN);
    host_mac_addr_entry.ref_count = 0;

    ret = crossbow_host_mac_addr_table_find(&mac_index, &host_mac_addr_entry);

    if(ret == CROSSBOW_HOST_OK)
    {
        ret = crossbow_host_mac_addr_table_delete(mac_index);
    }


    return ret;
}

int crossbow_host_mode_set(crossbow_mode_t mode)
{
    char *mode_name;

    switch(mode)
    {
        case CROSSBOW_MODE_L3:
            crossbow_hw_l3_force_enable(1);
            crossbow_mode_g = mode;
            mode_name = "L3";
            break;

        case CROSSBOW_MODE_L2_L3:
            crossbow_hw_l3_force_enable(0);
            crossbow_mode_g = mode;
            mode_name = "L2+L3";
            break;

        default:
            __logError("Invalid mode %d\n", mode);
            return -1;
    }

    bcm_print("Crossbow Mode set to %s\n", mode_name);

    return 0;
}

void crossbow_host_mode_get(crossbow_mode_t *mode_p)
{
    *mode_p = crossbow_mode_g;
}

static int crossbow_host_fc_accel_mode_set(uint32_t accel_mode)
{
    int ret;

    switch(accel_mode)
    {
        case BLOG_ACCEL_MODE_L3:
            ret = crossbow_host_mode_set(CROSSBOW_MODE_L3);
            break;

        case BLOG_ACCEL_MODE_L23:
            ret = crossbow_host_mode_set(CROSSBOW_MODE_L2_L3);
            break;

        default:
            __logError("Invalid accel_mode %d\n", accel_mode);
            ret = -1;
    }

    return ret;
}

void crossbow_host_info_dump(struct seq_file *s)
{
    xbow_print(s, "Crossbow Mode: %s\n\n",
              (crossbow_mode_g == CROSSBOW_MODE_L3) ? "L3" : "L2+L3");

    xbow_print(s, "\nCrossbow Host MAC Address Table\n");
    crossbow_host_mac_addr_table_dump(s);
}

/*******************************************************************************
 * Proc Interface
 *******************************************************************************/

static struct proc_dir_entry *host_info_proc_entry = NULL;

/*
 * Show function for host_info proc file
 */
static int host_info_proc_show(struct seq_file *s, void *v)
{
    crossbow_host_info_dump(s);
    return 0;
}

/*
 * Open function for host_info proc file
 */
static int host_info_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, host_info_proc_show, NULL);
}

/*
 * File operations for host_info proc file
 */
static const struct proc_ops host_info_proc_fops = {
    .proc_open    = host_info_proc_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize host_info proc interface
 */
static int host_info_proc_init(void)
{
    if (!crossbow_proc_dir) {
        __logError("Crossbow proc directory not available\n");
        return -ENOENT;
    }

    host_info_proc_entry = proc_create("host", 0444, crossbow_proc_dir,
                                       &host_info_proc_fops);
    if (!host_info_proc_entry) {
        __logError("Failed to create /proc/crossbow/host\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/host\n");
    return 0;
}

/*
 * Cleanup host_info proc interface
 */
static void host_info_proc_exit(void)
{
    if (host_info_proc_entry) {
        remove_proc_entry("host", crossbow_proc_dir);
        host_info_proc_entry = NULL;
    }
}

int __init crossbow_host_construct(void)
{
    memset(host_mac_addr_table_g, 0,
           sizeof(host_mac_addr_table_t) * CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE);

    crossbow_host_mode_set(CROSSBOW_HOST_MODE_DEFAULT);

    /* bind to acceleration mode function hook used by blog/flow_cache */
    blog_accel_mode_set_fn = crossbow_host_fc_accel_mode_set;

    /* Set the Crossbow acceleration mode to be in sync with blog/flow cache */
    crossbow_host_fc_accel_mode_set( blog_support_get_accel_mode() );

    /* Initialize proc interface */
    host_info_proc_init();

    bcm_print("Initialized Crossbow Host Layer\n");

    return 0;
}

void __exit crossbow_host_destruct(void)
{
    /* Cleanup proc interface */
    host_info_proc_exit();

    blog_accel_mode_set_fn = NULL;
}
