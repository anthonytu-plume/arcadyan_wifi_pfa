/*
 *  Copyright 2011, Broadcom Corporation
 *
 * <:copyright-BRCM:2011:proprietary:standard
 *
 *    Copyright (c) 2011 Broadcom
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

//**************************************************************************
// File Name  : EponDriver.c
//
// Description: Broadcom EPON  Interface Driver
//
//**************************************************************************
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/kernel.h> /* printk() */
#include <linux/slab.h>   /* kmalloc() */
#include <linux/fs.h>     /* everything... */
#include <linux/errno.h>  /* error codes */
#include <linux/types.h>  /* size_t */
#include <linux/proc_fs.h>
#include <linux/fcntl.h> /* O_ACCMODE */
#include <linux/aio.h>
#include <linux/cdev.h>
#include <linux/sched.h>
#include <asm/uaccess.h>
#include <linux/delay.h>
#include "bcm_OS_Deps.h"
#include <linux/bcm_log.h>
#include "bcm_epon_common.h"
#include "mac_drv.h"
#include <rdpa_api.h>
#include <net_port.h>
#ifdef EPON_NORMAL_MODE
#include "EponCtrl.h"
#if defined(CONFIG_COMPAT)
#include "EponCtrlCompat.h"
#include "EponUser.h"
#include "rdpa_epon.h"
#include "rdpa_ag_epon.h"
#endif
#endif
#include "AeDriver.h"
#include "ru_types.h"
#include "ru_remap.h"
#if defined(CONFIG_BCM968850)
#include "drv_wan10_pfb_wan10_cfg_ag.h"
#include "drv_wan10_pfb_wan10_if_tx_mac_config_ag.h"
#include "drv_wan10_pfb_if_rx_wan10_if_rx_config_ag.h"
#include "drv_wan10_pfb_if_tx_wan10_if_tx_config_ag.h"
#endif

#if defined(CONFIG_BRCM_SMC_BOOT)
#include <bp3_license.h>
#endif
#include <pmc_wan.h>

// Hardware specific libraries.
#define BCM_EPON_MODULE_VERSION "0.2"

#if defined(CONFIG_BCM968850)
#define EPON_PFB_WAN_10_ID                  10
#define EPON_PFB_WAN_10_ING_CHN_0            0
#define EPON_PFB_WAN_10_ING_CHN_1            1
#define EPON_PFB_WAN_10_ING_CHN_2            2
#define EPON_PFB_WAN_10_MY_CHN_0             0
#define EPON_PFB_WAN_10_MY_CHN_1             1
#define EPON_PFB_WAN_10_MY_CHN_2             2
#define EPON_PFB_WAN_10_WIDTH                1
#define EPON_PFB_WAN_10_ING_BB_ID            1
#endif

int epon_usr_init = 0;
int xepon_mode = 0;
int epon_chrdev_major = 313;
bdmf_object_handle *rdpa_port_obj;

module_param(epon_chrdev_major, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
module_param(epon_usr_init, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
module_param(xepon_mode, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
extern const ru_block_rec *RU_EPON_BLOCKS[];

#if defined(EPON_NX25G_SUPPORT)
extern const ru_block_rec *RU_XXV_ONU_BLOCKS[];
#endif

static DEFINE_MUTEX(EponIoctlMutex);
static struct cdev epon_chrdev_cdev;

#ifndef EPON_NORMAL_MODE
#define EponDriverInit()
#define EponDriverExit()
#endif

static long eponCoreDrvIoctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret = EponSTATUSSUCCESS;
    mutex_lock(&EponIoctlMutex);
#ifdef EPON_NORMAL_MODE
    ret = EponIoctlAccess(cmd, arg);
#endif
    mutex_unlock(&EponIoctlMutex);
    return ret;
}

#if defined(CONFIG_COMPAT)
static long eponCoreDrvIoctlCompat(struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret = EponSTATUSSUCCESS;
    mutex_lock(&EponIoctlMutex);
#ifdef EPON_NORMAL_MODE
    ret = EponIoctlAccessCompat(cmd, arg);
#endif
    mutex_unlock(&EponIoctlMutex);
    return ret;
}
#endif

/*
 * Open and close
 */
static int eponCoreDrvOpen(struct inode *inode, struct file *filp)
{
    // printk("%s:%d\n", __FUNCTION__, __LINE__);
    return 0;
}

static int eponCoreDrvRelease(struct inode *inode, struct file *filp)
{
    // printk("%s:%d\n", __FUNCTION__, __LINE__);
    return 0;
}

/*
 * The fops
 */
struct file_operations epon_core_fops =
{
    .owner = THIS_MODULE,
    .open = eponCoreDrvOpen,
    .release = eponCoreDrvRelease,
    .unlocked_ioctl = eponCoreDrvIoctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = eponCoreDrvIoctlCompat
#endif
};

static int EponChrdevInit(void)
{
    dev_t dev;
    int rc;

    if (!epon_chrdev_major)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "EPON Major number not defined.");
        return -1;
    }

    dev = MKDEV(epon_chrdev_major, 0);
    rc = register_chrdev_region(dev, 1, BCM_EPON_DRIVER_NAME);
    if (rc < 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "EPON register chrdev feailed..");
        return -1;
    }

    epon_chrdev_major = MAJOR(dev);
    cdev_init(&epon_chrdev_cdev, &epon_core_fops);

    rc = cdev_add(&epon_chrdev_cdev, dev, 1);
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "EPON dev create failed.");
        return -1;
    }

    return 0;
}

#if defined(CONFIG_BCM968850)
/* Simple error-propagation helper */
#define EPON_CHK(call) do { uint32_t __rc = (call); if (__rc) return __rc; } while (0)
/**
 * @brief WAN10 PFB configuration for NGPON/XGPON MAC
 * 
 */
static uint32_t epon_wan10_config_pfb(void)
{
    wan10_cfg_pfb_cfg_egr egr = {};

    ag_drv_wan10_cfg_pfb_cfg_egr_get(0, &egr);
    egr.fifo_en = BDMF_TRUE;                        /* Field: FIFO_EN = 0x1 */
    egr.cr_rep_gran = 0x2;                          /* Field: CR_REP_GRAN = 0x2 */
    egr.my_ch_addr = EPON_PFB_WAN_10_MY_CHN_0;      /* Field: MY_CH_ADDR = 0x0 */
    egr.ing_ch_addr = EPON_PFB_WAN_10_ING_CHN_0;    /* Field: ING_CH_ADDR = 0x0 */
    egr.init_cr = 0x0;                              /* Field: INIT_CR = 0x0 */
    egr.ing_bb_id = EPON_PFB_WAN_10_ING_BB_ID;      /* Field: ING_BB_ID = 0x1 */
    egr.init_addr_en = BDMF_TRUE;                   /* Field: INIT_ADDR_EN = 0x1 */
    egr.if_width = EPON_PFB_WAN_10_WIDTH;           /* Field: IF_WIDTH = 0x1 */
    egr.flush_en = BDMF_FALSE;                      /* Field: FLUSH_EN = 0x0 */
    egr.iso_input = BDMF_FALSE;                     /* Field: ISO_INPUT = 0x0 */
    EPON_CHK(ag_drv_wan10_cfg_pfb_cfg_egr_set(0, &egr));

    ag_drv_wan10_cfg_pfb_cfg_egr_get(1, &egr);
    egr.fifo_en = BDMF_TRUE;                        /* Field: FIFO_EN = 0x1 */
    egr.cr_rep_gran = 0x2;                          /* Field: CR_REP_GRAN = 0x2 */
    egr.my_ch_addr = EPON_PFB_WAN_10_MY_CHN_1;      /* Field: MY_CH_ADDR = 0x1 */
    egr.ing_ch_addr = EPON_PFB_WAN_10_ING_CHN_1;    /* Field: ING_CH_ADDR = 0x1 */
    egr.init_cr = 0x0;                              /* Field: INIT_CR = 0x0 */
    egr.ing_bb_id = EPON_PFB_WAN_10_ING_BB_ID;      /* Field: ING_BB_ID = 0x1 */
    egr.init_addr_en = BDMF_TRUE;                   /* Field: INIT_ADDR_EN = 0x1 */
    egr.if_width = EPON_PFB_WAN_10_WIDTH;           /* Field: IF_WIDTH = 0x1 */
    egr.flush_en = BDMF_FALSE;                      /* Field: FLUSH_EN = 0x0 */
    egr.iso_input = BDMF_FALSE;                     /* Field: ISO_INPUT = 0x0 */
    EPON_CHK(ag_drv_wan10_cfg_pfb_cfg_egr_set(1, &egr));

    ag_drv_wan10_cfg_pfb_cfg_egr_get(2, &egr);
    egr.fifo_en = BDMF_TRUE;                        /* Field: FIFO_EN = 0x1 */
    egr.cr_rep_gran = 0x2;                          /* Field: CR_REP_GRAN = 0x2 */
    egr.my_ch_addr = EPON_PFB_WAN_10_MY_CHN_2;      /* Field: MY_CH_ADDR = 0x2 */
    egr.ing_ch_addr = EPON_PFB_WAN_10_ING_CHN_2;    /* Field: ING_CH_ADDR = 0x2 */
    egr.init_cr = 0x0;                              /* Field: INIT_CR = 0x0 */
    egr.ing_bb_id = EPON_PFB_WAN_10_ING_BB_ID;      /* Field: ING_BB_ID = 0x1 */
    egr.init_addr_en = BDMF_TRUE;                   /* Field: INIT_ADDR_EN = 0x1 */
    egr.if_width = EPON_PFB_WAN_10_WIDTH;           /* Field: IF_WIDTH = 0x1 */
    egr.flush_en = BDMF_FALSE;                      /* Field: FLUSH_EN = 0x0 */
    egr.iso_input = BDMF_FALSE;                     /* Field: ISO_INPUT = 0x0 */
    EPON_CHK(ag_drv_wan10_cfg_pfb_cfg_egr_set(2, &egr));

    return 0;
}
#endif

static int __init moduleInit(void)
{
    int rc = 0;

    if (xepon_mode > NET_PORT_SPEED_1010)
    {
#if defined(EPON_NX25G_SUPPORT)
#if defined(CONFIG_BRCM_SMC_BOOT)
        if (bcm_license_check_msg(BP3_FEATURE_25G_EPON) <= 0)
            return -1;
#endif
        if (pmc_wan_interface_power_control(WAN_INTF_XXV, 1))
            return -1;
#endif
    }
    else if (xepon_mode >= NET_PORT_SPEED_1001)
    {
#if defined(CONFIG_BRCM_SMC_BOOT)
        if (bcm_license_check_msg(BP3_FEATURE_10G_EPON) <= 0)
            return -1;
#endif

        if (pmc_wan_interface_power_control(WAN_INTF_10GEPON, 1))
            return -1;

#if !defined(CONFIG_BCM968850)
        if (xepon_mode == NET_PORT_SPEED_1001)
        {
#if defined(CONFIG_BRCM_SMC_BOOT)
            if (bcm_license_check_msg(BP3_FEATURE_EPON) <= 0)
                return -1;
#endif

            if (pmc_wan_interface_power_control(WAN_INTF_EPON, 1))
                return -1;
        }
#endif
    }
    else
    {
#if defined(CONFIG_BRCM_SMC_BOOT)
        if (bcm_license_check_msg(BP3_FEATURE_EPON) <= 0)
            return -1;
#endif

        if (pmc_wan_interface_power_control(WAN_INTF_EPON, 1))
            return -1;
    }

    if (xepon_mode > NET_PORT_SPEED_1010)
    {
#if defined(EPON_NX25G_SUPPORT)
        rc = ru_remap_properties("brcm,xxv-epon-drv", RU_XXV_ONU_BLOCKS[0]->addr[0], RU_XXV_ONU_BLOCKS);
#endif
    }
    else
    {
        rc = ru_remap_properties("brcm,epon-drv", RU_EPON_BLOCKS[0]->addr[0], RU_EPON_BLOCKS);
    }

    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "EPON dev register remap failed.");
        return -1;
    }

    rc = EponChrdevInit();
    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_EPON, "EPON dev init failed.");
        return -1;
    }

    if (epon_usr_init)
    {
#if defined(CONFIG_BCM968850)
        if ((xepon_mode == NET_PORT_SPEED_1010) || (xepon_mode == NET_PORT_SPEED_1001))
            epon_wan10_config_pfb();
#endif
        EponDriverInit();
        BCM_LOG_INFO(BCM_LOG_ID_EPON, "EPON module initialization done");
    }
    else
    {
        EponAeDriverInit(1);
    }

    return 0;
}
static void EponChrdevExit(void)
{
    cdev_del(&epon_chrdev_cdev);
    if ((epon_chrdev_major))
        unregister_chrdev_region(MKDEV(epon_chrdev_major, 0), 1);
}

/*
 *     Module 'remove' entry point.
 *     o delete /proc/net/router directory and static entries.
 */
static void __exit moduleCleanup(void)
{
    EponChrdevExit();
    if (epon_usr_init)
    {
        EponDriverExit();
    }
    else
    {
        EponAeDriverExit();
    }

    ru_unmap_properties("brcm,epon-drv");

#if defined(EPON_NX25G_SUPPORT)
    ru_unmap_properties("brcm,xxv-epon-drv");
#endif

#if defined(CONFIG_BRCM_SMC_BOOT)
    if (bcm_license_check_msg(BP3_FEATURE_10G_EPON) > 0)
#endif
    {
        pmc_wan_interface_power_control(WAN_INTF_10GEPON, 0);
    }

#if defined(CONFIG_BRCM_SMC_BOOT)
    if (bcm_license_check_msg(BP3_FEATURE_EPON) > 0)
#endif
    {
        pmc_wan_interface_power_control(WAN_INTF_EPON, 0);
    }

#if defined(EPON_NX25G_SUPPORT)
#if defined(CONFIG_BRCM_SMC_BOOT)
    if (bcm_license_check_msg(BP3_FEATURE_25G_EPON) > 0)
#endif
    {
        pmc_wan_interface_power_control(WAN_INTF_XXV, 0);
    }
#endif

    BCM_LOG_INFO(BCM_LOG_ID_EPON, "EPON module cleanup done");
}

module_init(moduleInit);
module_exit(moduleCleanup);

MODULE_LICENSE("Proprietary");
MODULE_VERSION(BCM_EPON_MODULE_VERSION);
MODULE_DESCRIPTION("Broadcom EPON Driver");
