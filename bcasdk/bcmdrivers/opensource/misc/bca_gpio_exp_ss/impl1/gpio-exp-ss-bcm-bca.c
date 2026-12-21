// SPDX-License-Identifier: GPL-2.0

/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 *
 *    Copyright (c) 2019 Broadcom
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

#include <linux/io.h>
#include <linux/gpio.h>
#include <linux/of_device.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/gpio/driver.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/dev_printk.h>
#include <linux/pinctrl/consumer.h>
#include <linux/delay.h>

struct bcm_bca_gpio_exp {
	u32 ngpios;
	u64 value;
	u32 udelay;
	struct gpio_desc *clk;
	struct gpio_desc *data;
	struct gpio_desc *latch;
	struct gpio_desc *oe;
	struct gpio_chip gpio_chip;
	struct mutex lock;
};

static int bcm_bca_gpio_exp_get_direction(struct gpio_chip *chip, unsigned int gpio)
{
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 12, 0)
	return GPIOF_DIR_OUT;
#else
	return GPIOF_OUT_INIT_LOW;
#endif
}

static int bcm_bca_gpio_exp_get(struct gpio_chip *chip, unsigned int gpio)
{
	struct bcm_bca_gpio_exp *bca_gpio_exp;
	int value;

	bca_gpio_exp = gpiochip_get_data(chip);

	mutex_lock(&bca_gpio_exp->lock);
	value = (bca_gpio_exp->value >> gpio) & 1;
	mutex_unlock(&bca_gpio_exp->lock);

	return value;
}

static int bcm_bca_gpio_exp_data(struct bcm_bca_gpio_exp *bca_gpio_exp)
{
	int ret = 0, i;

	gpiod_set_value(bca_gpio_exp->latch, 0); // lower latch

	for (i = 0; i < bca_gpio_exp->ngpios; i++) {
		gpiod_set_value(bca_gpio_exp->data, (bca_gpio_exp->value >> i) & 0x1); // data out
		gpiod_set_value(bca_gpio_exp->clk, 0); // clock low
		udelay(bca_gpio_exp->udelay); // wait
		gpiod_set_value(bca_gpio_exp->clk, 1); // clock high
		udelay(bca_gpio_exp->udelay); // wait
	}

	gpiod_set_value(bca_gpio_exp->latch, 1); // latch data out
	udelay(bca_gpio_exp->udelay); // wait
	if (!IS_ERR_OR_NULL(bca_gpio_exp->oe))
		gpiod_set_value(bca_gpio_exp->oe, 1); // initially not output enabled

	return ret;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0)
static int bcm_bca_gpio_exp_set(struct gpio_chip *chip, unsigned int gpio, int value)
#else
static void bcm_bca_gpio_exp_set(struct gpio_chip *chip, unsigned int gpio, int value)
#endif
{
	struct bcm_bca_gpio_exp *bca_gpio_exp;

	bca_gpio_exp = gpiochip_get_data(chip);

	mutex_lock(&bca_gpio_exp->lock);
	bca_gpio_exp->value &= ~(1 << gpio);
	bca_gpio_exp->value |= (value & 1) << gpio;
	bcm_bca_gpio_exp_data(bca_gpio_exp);
	mutex_unlock(&bca_gpio_exp->lock);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0)
	return 0;
#endif
}

static int bcm_bca_gpio_exp_direction_output(struct gpio_chip *chip, unsigned int gpio, int value)
{
	bcm_bca_gpio_exp_set(chip, gpio, value);

	return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0)
static int bcm_bca_gpio_exp_set_multiple(struct gpio_chip *chip, unsigned long *mask,
					 unsigned long *bits)
#else
static void bcm_bca_gpio_exp_set_multiple(struct gpio_chip *chip, unsigned long *mask,
					  unsigned long *bits)
#endif
{
	struct bcm_bca_gpio_exp *bca_gpio_exp;

	bca_gpio_exp = gpiochip_get_data(chip);

	mutex_lock(&bca_gpio_exp->lock);
	bca_gpio_exp->value &= ~*mask;
	bca_gpio_exp->value |= *bits;
	bcm_bca_gpio_exp_data(bca_gpio_exp);
	mutex_unlock(&bca_gpio_exp->lock);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0)
	return 0;
#endif
}

static const struct of_device_id bcm_bca_gpio_exp_of_match[] = {
	{ .compatible = "74hc595-bitbang-gpio"},
	{}
};

MODULE_DEVICE_TABLE(of, bcm_bca_gpio_exp_of_match);



static int bcm_bca_gpio_exp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const struct of_device_id *match;
	struct bcm_bca_gpio_exp *bca_gpio_exp = NULL;
	int ret;

	match = of_match_device(bcm_bca_gpio_exp_of_match, dev);

	if (!match) {
		dev_err(dev, "Failed to find gpio expansion controller\n");
		return -ENODEV;
	}

	bca_gpio_exp = devm_kzalloc(dev, sizeof(struct bcm_bca_gpio_exp), GFP_KERNEL);
	if (!bca_gpio_exp)
		return -ENOMEM;

	bca_gpio_exp->gpio_chip.label = "bcm-bca-gpio-exp";
	bca_gpio_exp->gpio_chip.get_direction = bcm_bca_gpio_exp_get_direction;
	bca_gpio_exp->gpio_chip.direction_output = bcm_bca_gpio_exp_direction_output;
	bca_gpio_exp->gpio_chip.get = bcm_bca_gpio_exp_get;
	bca_gpio_exp->gpio_chip.set = bcm_bca_gpio_exp_set;
	bca_gpio_exp->gpio_chip.set_multiple = bcm_bca_gpio_exp_set_multiple;
	bca_gpio_exp->gpio_chip.base = -1;

	bca_gpio_exp->gpio_chip.can_sleep = true;
	bca_gpio_exp->gpio_chip.owner = THIS_MODULE;

	mutex_init(&bca_gpio_exp->lock);

	if (of_property_read_u32(dev->of_node, "ngpios", &bca_gpio_exp->ngpios) ||
	    (bca_gpio_exp->ngpios < 1) || (bca_gpio_exp->ngpios > 64) ||
	    (bca_gpio_exp->ngpios & 0x7)) {
		dev_err(dev, "Missing or malformed ngpios OF property\n");
		return -EINVAL;
	}

	bca_gpio_exp->gpio_chip.ngpio = bca_gpio_exp->ngpios;

	platform_set_drvdata(pdev, bca_gpio_exp);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 3, 0)
	bca_gpio_exp->gpio_chip.parent = dev;
#else
	bca_gpio_exp->gpio_chip.of_node = dev->of_node;
#endif

	if (of_property_read_u32(dev->of_node, "clk", &bca_gpio_exp->udelay)) {
		dev_err(dev, "Missing or malformed clk OF property\n");
		return -EINVAL;
	}

	if ((bca_gpio_exp->udelay > 500000) || (bca_gpio_exp->udelay < 1)) { // max period 1us x 2
		dev_warn(dev, "Exceeded clk boundary\n");
		bca_gpio_exp->udelay = 10; // default to 50kHz, 10us period x 2
	} else { // convert to usec delay
		bca_gpio_exp->udelay = DIV_ROUND_UP(500000, bca_gpio_exp->udelay);
	}

	if (of_property_read_u64(dev->of_node, "init-value", &bca_gpio_exp->value)) {
		bca_gpio_exp->value = 0;
		dev_warn(dev, "Missing or malformed init-value OF property\n");
	}

	// acquire dtsi property clk-gpio, simultaneously set as output and low
	bca_gpio_exp->clk = devm_gpiod_get(dev, "clk", GPIOD_OUT_LOW);
	if (IS_ERR_OR_NULL(bca_gpio_exp->clk)) {
		dev_err(dev, "Could not acquire clk GPIO, 0x%p\n", bca_gpio_exp->clk);
		return PTR_ERR(bca_gpio_exp->clk);
	}

	// acquire dtsi property data-gpio, simultaneously set as output and low
	bca_gpio_exp->data = devm_gpiod_get(dev, "data", GPIOD_OUT_LOW);
	if (IS_ERR_OR_NULL(bca_gpio_exp->data)) {
		dev_err(dev, "Could not acquire data GPIO, 0x%p\n", bca_gpio_exp->data);
		return PTR_ERR(bca_gpio_exp->data);
	}

	// acquire dtsi property latch-gpio, simultaneously set as output and low
	bca_gpio_exp->latch = devm_gpiod_get(dev, "latch", GPIOD_OUT_LOW);
	if (IS_ERR_OR_NULL(bca_gpio_exp->latch)) {
		dev_err(dev, "Could not acquire latch GPIO, 0x%p\n", bca_gpio_exp->latch);
		return PTR_ERR(bca_gpio_exp->latch);
	}

	// acquire dtsi property enable-gpio, simultaneously set as output and low
	bca_gpio_exp->oe = devm_gpiod_get_optional(dev, "enable", GPIOD_OUT_LOW);
	if (IS_ERR_OR_NULL(bca_gpio_exp->oe))
		dev_warn(dev, "Could not acquire enable GPIO, 0x%p\n", bca_gpio_exp->oe);

	bcm_bca_gpio_exp_data(bca_gpio_exp); // clock in and enable initial value

	dev_info(&pdev->dev, "Setting up BCA GPIO expanded controller\n");
	ret = devm_gpiochip_add_data(dev, &bca_gpio_exp->gpio_chip, bca_gpio_exp);
	if (ret < 0) {
		dev_err(dev, "Couldn't add GPIO expanded chip -- %d\n", ret);
		return ret;
	}

	return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0)
static void bcm_bca_gpio_exp_remove(struct platform_device *pdev)
#else
static int bcm_bca_gpio_exp_remove(struct platform_device *pdev)
#endif
{ // devm functions handle cleanup, just return
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 17, 0)
	return 0;
#endif
}

static struct platform_driver bcm_bca_gpio_exp_driver = {
	.driver = {
		.name = "bcm-bca-gpio-exp",
		.of_match_table = bcm_bca_gpio_exp_of_match,
	},
	.probe = bcm_bca_gpio_exp_probe,
	.remove = bcm_bca_gpio_exp_remove,
};

static int __init bcmbca_gpio_exp_drv_reg(void)
{
	return platform_driver_register(&bcm_bca_gpio_exp_driver);
}

module_init(bcmbca_gpio_exp_drv_reg);

MODULE_AUTHOR("David Regan");
MODULE_DESCRIPTION("Broadcom BCA GPIO Expansion Driver");
MODULE_LICENSE("GPL v2");
