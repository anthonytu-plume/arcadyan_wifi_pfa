/*
<:copyright-BRCM:2023:DUAL/GPL:standard

   Copyright (c) 2023 Broadcom 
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
#include <linux/version.h>
#include <linux/hw_random.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include "bcm_otp.h"
#include "itc_rpc.h"
#include "ba_rpc_svc.h"

struct rng_smc_dev {
	struct hwrng rng;
	int rng_rpc_tunnel_id;
	struct device *dev;
};

#define to_rng_priv(rng)	container_of(rng, struct rng_smc_dev, rng)

static int rng_smc_read(struct hwrng *rng, void *buf, size_t max, bool wait)
{
	int ret = 0;
	rpc_msg msg;
	dma_addr_t dma_addr = 0;
	char *tmp_buf;
	struct ba_msg *ba_msg;
	struct rng_smc_dev *priv = to_rng_priv(rng);
	
	tmp_buf = rpc_dma_alloc(max, &dma_addr, GFP_KERNEL);
	if (!dma_addr)
	{
		dev_err(priv->dev, "Failed to allocate buffer for DMA use");
		return 0;
	}

	memset(tmp_buf, 0, max);

	rpc_msg_init(&msg, RPC_SERVICE_BA, BA_SVC_RNG_GET_RAND, 0, 0, 0, 0);

	msg.data[0] = max;
	msg.data[1] = dma_addr;

	ret = rpc_send_request(priv->rng_rpc_tunnel_id, &msg);
	if (ret) 
	{
		rpc_dma_free(max, tmp_buf, dma_addr);
		dev_err(priv->dev, "rpc_send_request failure (%d)\n", ret);
		return 0;
	}
	ba_msg = (struct ba_msg *)&msg;
	if(ba_msg->rc)
	{
		rpc_dma_free(max, tmp_buf, dma_addr);
		dev_err(priv->dev, "rpc_send_request failure (%d)\n", ba_msg->rc);
		return 0;
	}

	memcpy(buf, tmp_buf, msg.data[0]);

	rpc_dma_free(max, tmp_buf, dma_addr);

	return msg.data[0]; //read rng bytes
}

static int  rng_smc_init(struct hwrng *rng) { return 0; }

static void rng_smc_cleanup(struct hwrng *rng) { }

static int  rng_smc_probe(struct platform_device *pdev)
{
	struct rng_smc_dev *priv;
	struct device *dev = &pdev->dev;
	int ret = 0;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->rng_rpc_tunnel_id = rpc_get_fifo_tunnel_id("rg-smc");
	if (RPC_INVALID_TUNNEL == priv->rng_rpc_tunnel_id) 
	{
		dev_err(dev, "No tunnel for RPC request\n");
		return (-ENXIO);
	}

	priv->rng.name = "rng-smc",
	priv->rng.read = rng_smc_read,
	priv->rng.init = rng_smc_init,
	priv->rng.cleanup = rng_smc_cleanup,
	priv->dev = dev;
	/* Register driver */
	ret = devm_hwrng_register(dev, &priv->rng);
	if (ret) {
		dev_err(dev, "hwrng smc registration failed\n");
		return ret;
	}

	dev_info(dev, "hwrng smc registered\n");
	return 0;
}

static const struct of_device_id rng_smc_of_match[] = {
	{ .compatible = "brcm,rng-smc", },
	{},
};
MODULE_DEVICE_TABLE(of, rng_smc_of_match);

static struct platform_driver rng_smc_driver = {
	.driver = {
		.name		= "rng-smc",
		.of_match_table = rng_smc_of_match,
	},
	.probe	= rng_smc_probe,
};
module_platform_driver(rng_smc_driver);

MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("RNG SMC Random Number Generator driver");
MODULE_LICENSE("GPL");
