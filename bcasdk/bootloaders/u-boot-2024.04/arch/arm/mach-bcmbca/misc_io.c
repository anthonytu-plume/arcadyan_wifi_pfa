// SPDX-License-Identifier: GPL-2.0+
/*
 *<:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *   Copyright (c) 2025 Broadcom 
 *   All Rights Reserved
 *
 *Unless you and Broadcom execute a separate written software license
 *agreement governing use of this software, this software is licensed
 *to you under the terms of the GNU General Public License version 2
 *(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 *with the following added to such license:
 *
 *   As a special exception, the copyright holders of this software give
 *   you permission to link this software with independent modules, and
 *   to copy and distribute the resulting executable under terms of your
 *   choice, provided that you also meet, for each linked independent
 *   module, the terms and conditions of the license of that module.
 *   An independent module is a module which is not derived from this
 *   software.  The special exception does not apply to any modifications
 *   of the software.
 *
 *Not withstanding the above, under no circumstances may you combine
 *this software in any way with any other Broadcom software provided
 *under a license other than the GPL, without Broadcom's express prior
 *written consent.
 *
 * :>
 */

#include <dm.h>
#include <dm/device_compat.h>
#include <linux/io.h>
#include <linux/ioport.h>

struct udevice __section(".data") * misc_io_dev;

int bcmbca_get_prop32(const char *name, u32 *value)
{
	return dev_read_u32(misc_io_dev, name, value);
}

void __iomem *bcmbca_get_ioreg(const char *name)
{
	struct resource res;
	int ret = 0;
	void __iomem *addr;

	ret = dev_read_resource_byname(misc_io_dev, name, &res);
	if (ret) {
		dev_dbg(misc_io_dev, "%s: fail to read reg %s resource\n", __func__, name);
		return NULL;
	}

	addr = ioremap(res.start, resource_size(&res));
	return addr;
}

static int bcmbca_misc_io_probe(struct udevice *dev)
{
	misc_io_dev = dev;
	dev_info(dev, "bcmbca misc io driver registered\n");

	return 0;
}

int bcmbca_misc_io_drv_reg(void)
{
	int ret;
	struct udevice *dev;

	ret = uclass_get_device_by_driver(UCLASS_NOP, DM_DRIVER_GET(misc_io_drv), &dev);

	return ret;
}

static const struct udevice_id misc_io_ids[] = {
	{ .compatible = "brcm,misc-io" },
	{ }
};

U_BOOT_DRIVER(misc_io_drv) = {
	.name = "misc_io",
	.id = UCLASS_NOP,
	.of_match = misc_io_ids,
	.probe = bcmbca_misc_io_probe,
};
