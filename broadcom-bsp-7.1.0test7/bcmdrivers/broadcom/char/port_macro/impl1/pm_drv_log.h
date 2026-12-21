/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#ifndef _PM_DRV_LOG_H_
#define _PM_DRV_LOG_H_

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
extern void pm10_diag_out(const char *fmt, ...);
#define PM_ERROR(fmt, arg...)	pm10_diag_out(fmt, ##arg)
#define PM_PRINT(fmt, arg...)	pm10_diag_out(fmt, ##arg)
#else
#define PM_ERROR(fmt, arg...)	printk(KERN_ERR fmt, ##arg)
#define PM_PRINT(fmt, arg...)	pr_cont(fmt, ##arg)
#endif
#define PM_DEBUG(fmt, arg...)	//printk(KERN_ERR fmt, ##arg)

#endif
