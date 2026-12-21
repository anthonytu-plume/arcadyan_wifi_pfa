/*
* <:copyright-BRCM:2021:DUAL/GPL:standard
* 
*    Copyright (c) 2021 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :> 
*/
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/of_address.h>
#include <linux/of_fdt.h>
#include <linux/libfdt.h>

#include "board_dt.h"

struct platform_device *plat_dev = NULL;
unsigned long fdt_node = -FDT_ERR_NOTFOUND;

static int __init fdt_getprop_u32(unsigned long node, const char *name, uint32_t* value)
{
	const u32 *cell;
	int len;

	cell = of_get_flat_dt_prop(node, name, &len);
	if (!cell || len != sizeof(*cell))
		return -EINVAL;

	*value = fdt32_to_cpu(*cell);
	return 0;
}

static int __init fdt_get_reg_prop(unsigned long node, int index, uint64_t* base, uint64_t* size)
{
	const __be32 *endp, *reg, *as;
	int regsize, offset, addr_cells, size_cells;
	int idx = 0;
	uint64_t value;

	reg = of_get_flat_dt_prop(node, "reg", &regsize);
	if (reg == NULL)
		return 0;
	endp = reg + (regsize / sizeof(__be32));

	offset = fdt_parent_offset(initial_boot_params, node);
	as = of_get_flat_dt_prop(offset, "#size-cells", NULL);
	if (as)
		size_cells = be32_to_cpup(as);
	else
		size_cells = dt_root_size_cells;

	as = of_get_flat_dt_prop(offset, "#address-cells", NULL);
	if (as)
		addr_cells = be32_to_cpup(as);
	else
		addr_cells = dt_root_addr_cells;

	while ((endp - reg) >= (addr_cells + size_cells))
	{
		value = dt_mem_next_cell(addr_cells, &reg);
		if (base)
			*base = value;
		value = dt_mem_next_cell(size_cells, &reg);
		if (size)
			*size = value;
		if (idx == index)
			return 1;

		idx++;
	}

	return 0;
}

static int __init fdt_get_resource_byname(unsigned long node, const char *name, uint64_t *base, uint64_t *size)
{
	const char *resource_name;
	int ret_size = 0;
	int idx = 0;
	int found = 0;

	resource_name = of_get_flat_dt_prop(node, "reg-names", &ret_size);
	while (ret_size > 0)
	{
		if (strncmp(resource_name, name, ret_size) == 0)
		{
			found = 1;
			break;
		}
		idx++;
		resource_name += (strlen(resource_name) + 1);
		ret_size -= (strlen(resource_name) + 1);
	}
	if (!found)
		return -ENODEV;

	*base = of_flat_dt_translate_address_idx(node, idx);
	if (*base == OF_BAD_ADDR)
	{
		printk("Failed to translate %s base address\n", name);
		return -ENXIO;
	}

	found = fdt_get_reg_prop(node, idx, NULL, size);
	if (!found)
		return -EINVAL;

	return 0;
}

/* keep these old APIs for backward compatiability on WLAN Driver*/
void * __ref bcm_get_ioreg(const char *compat, const char *name)
{
	if (strcmp(compat, "brcm,misc-io")) {
		pr_err("bcm_get_ioreg does not support compat %s\n!", compat);
		return NULL;
	}
	return bcm_misc_io_get_reg(name);
}
EXPORT_SYMBOL(bcm_get_ioreg);

bool __ref bcm_get_prop32(const char *compat, const char *name, uint32_t *value)
{
	if (strcmp(compat, "brcm,misc-io")) {
		pr_err("bcm_get_prop32 does not support compat %s\n!", compat);
		return false;
	}
	return bcm_misc_io_get_prop32(name, value) ? false : true;
}
EXPORT_SYMBOL(bcm_get_prop32);

void __iomem * __ref bcm_misc_io_get_reg(const char *name)
{
	struct device *dev = NULL;
	struct resource *res;
	u64 base, size;

	if (!plat_dev) {
		if (fdt_node == -FDT_ERR_NOTFOUND )
			fdt_node = fdt_node_offset_by_compatible(initial_boot_params, -1, "brcm,misc-io");

		if (fdt_node == -FDT_ERR_NOTFOUND ) {
			pr_err("misc io driver fail to find the dts node\n!");
			return NULL;
		}
	}

	if (plat_dev) {
		dev = &plat_dev->dev;
		res = platform_get_resource_byname(plat_dev, IORESOURCE_MEM, name);
		if (!res) {
			/* dev_err(dev, "io resource %s not valid\n", name); */
			return NULL;
		}
		return ioremap(res->start, resource_size(res));
	} else {
		if (fdt_get_resource_byname(fdt_node, name, &base, &size))
			return NULL;
		return ioremap(base, size);
	}
}
EXPORT_SYMBOL(bcm_misc_io_get_reg);

int __ref bcm_misc_io_get_prop32(const char *name, uint32_t *value)
{
	struct device *dev = NULL;
	struct device_node *node;

	if (!plat_dev) {
		if (fdt_node == -FDT_ERR_NOTFOUND )
			fdt_node = fdt_node_offset_by_compatible(initial_boot_params, -1, "brcm,misc-io");

		if (fdt_node == -FDT_ERR_NOTFOUND ) {
			pr_err("misc io driver fail to find the dts node\n!");
			return -ENODEV;
		}
	}

	if (plat_dev) {
		dev = &plat_dev->dev;
		node = dev->of_node;
		return of_property_read_u32(node, name, value);
	} else {
		return fdt_getprop_u32(fdt_node, name, value);
	}
}
EXPORT_SYMBOL(bcm_misc_io_get_prop32);

static struct of_device_id const bcm_misc_io_of_match[] = {
	{ .compatible = "brcm,misc-io", },
	{}
};

static int bcm_misc_io_drv_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const struct of_device_id *match;

	match = of_match_device(bcm_misc_io_of_match, dev);
	if (!match)	{
		dev_err(dev, "Failed to match misc io driver\n");
		return -ENODEV;
	}

	plat_dev = pdev;
	dev_info(dev, "registered\n");
	return 0;
}

static struct platform_driver bcm_misc_io_driver = {
	.driver = {
		.name = "bcm-misc-io-drv",
		.of_match_table = bcm_misc_io_of_match,
	},
	.probe = bcm_misc_io_drv_probe,
};

static int __init bcm_misc_io_drv_reg(void)
{
	return platform_driver_register(&bcm_misc_io_driver);
}

core_initcall(bcm_misc_io_drv_reg);
MODULE_DESCRIPTION("Broadcom BCA MISC IO Driver");
MODULE_LICENSE("GPL v2");
