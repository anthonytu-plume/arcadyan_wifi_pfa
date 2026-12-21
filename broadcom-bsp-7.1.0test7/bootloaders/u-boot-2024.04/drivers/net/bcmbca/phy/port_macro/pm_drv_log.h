// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _PM_DRV_LOG_H_
#define _PM_DRV_LOG_H_

#define PM_ERROR(fmt, arg...)	printk(KERN_ERR fmt, ##arg)
#define PM_DEBUG(fmt, arg...)	//printk(KERN_ERR fmt, ##arg)
#define PM_PRINT(fmt, arg...)	printk(fmt, ##arg)

#endif
