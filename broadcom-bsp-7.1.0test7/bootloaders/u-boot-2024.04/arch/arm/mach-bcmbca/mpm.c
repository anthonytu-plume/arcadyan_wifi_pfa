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

#include <stdio.h>
#include <stdlib.h>
#include <dm.h>
#include <dm/device_compat.h>
#include <fdtdec.h>
#include <asm/system.h>
#include <cpu_func.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/delay.h>
#include "mpm.h"

void __iomem *mpm_reg_base;
#define DEFAULT_MPM_EBUF_SIZE	1024
#define DEFAULT_PKT_BUF_SIZE	2048
#define MPM_BUFFER_ALIGN		(256)
#define MPM_MEMORY_SIZE		(16 * 1024 * 1024)
#define MPM_POINTER_SIZE                sizeof(void *)
#define MPM_POINTER_SIZE_IS_8B          ((MPM_POINTER_SIZE == 8) ? 1 : 0)
/* Addr Type to 1 (31:8 physical address)*/
#define MPM_ADDR_TYPE_CFG		1
#define MPM_FREE_CMD_BUFFFREE	    2
#define MPM_INIT_WAIT_CYCLES  100 // 1 cycle = 10usec
#define MPM_REGi_SET(_reg, _index, _val)	\
	({										\
		void __iomem *_reg_p = &(_reg);		\
		writel((_val), (_reg_p + (_index)));\
	})

#define MPM_REGi_GET(_reg, _index)			\
	({										\
		void __iomem *_reg_p = &(_reg);		\
		typeof(_reg) _val;					\
		_val = readl(_reg_p + (_index));	\
		_val;								\
	})

struct mpm_priv {
	int initialized;
	int ebuf_size;
	int ebuf_total;
	int pkt_buf_size;
	int ebuf_total_configured;
	uintptr_t phys_base_addr;
	u32 alloc_cnt;
	u32 free_cnt;
	struct udevice *dev;
};

/* 64 MB of MPM buffer allocated statically */
//u8 mpm_buffer[16 * 1024 * 1024];
static void *mpm_alloc(struct udevice *dev);
static int mpm_free(struct udevice *dev, void *buf);

static void mpm_free_ring_cfg(void)
{
	u32 ring_index;
	u32 reg;
	u32 ring_cfg_reg;

	//reg = MPM_DMA_BFREE->MPM_DMA_BFREE_CPU_PTR_CFG;
	reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_CPU_PTR_CFG, 0);
	if (MPM_POINTER_SIZE == 8)
		reg |= MPM_DMA_BFREE_CPU_PTR_CFG_SIZE_MASK;
	else if (MPM_POINTER_SIZE == 4)
		reg &= ~MPM_DMA_BFREE_CPU_PTR_CFG_SIZE_MASK;
	else
		printf("MPM: Incorrect MPM pointer size\n");

	//MPM_DMA_BFREE->MPM_DMA_BFREE_CPU_PTR_CFG = reg;
	MPM_REGi_SET(MPM_DMA_BFREE->MPM_DMA_BFREE_CPU_PTR_CFG, 0, reg);
	/* In uboot only the first ring is configured */
	ring_index = 0;
	reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_TIER1_ARB_RING_EN_i, ring_index);
	reg |= (1 << ring_index);
	MPM_REGi_SET(MPM_DMA_BFREE->MPM_DMA_BFREE_TIER1_ARB_RING_EN_i, ring_index, reg);

	ring_cfg_reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_RING_CFG_i, ring_index);
	ring_cfg_reg |= MPM_DMA_BFREE_RING_CFG_RING_MODE_MASK;
	ring_cfg_reg &= ~MPM_DMA_BFREE_RING_CFG_BUF_ADDR_TYPE_MASK;
	ring_cfg_reg |= (MPM_ADDR_TYPE_CFG << MPM_DMA_BFREE_RING_CFG_BUF_ADDR_TYPE_SHIFT);
	ring_cfg_reg &= ~MPM_DMA_BFREE_RING_CFG_CSB_CONTRIB_EN_MASK;
	ring_cfg_reg &= ~MPM_DMA_BFREE_RING_CFG_SYSRAM_RING_SIZE_LOG2_MASK;

	ring_cfg_reg |= MPM_DMA_BFREE_RING_CFG_RING_EN_MASK;

	MPM_REGi_SET(MPM_DMA_BFREE->MPM_DMA_BFREE_RING_CFG_i, ring_index, ring_cfg_reg);
}

int mpm_alloc_ring_cfg(void)
{
	u32 ring_cfg_reg;
	u32 ring_index = 0;

	ring_cfg_reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CFG_i, ring_index);

	if (!(MPM_DMA_BALLOC_RING_CFG_RING_EN_MASK & ring_cfg_reg)) {
		// Add new alloc ring to Tier 1 arbiter
		u32 reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_TIER1_ARB_RING_EN_i, 0);

		reg |= (1 << ring_index);
		MPM_REGi_SET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_TIER1_ARB_RING_EN_i, 0, reg);
		ring_cfg_reg |= MPM_DMA_BALLOC_RING_CFG_RING_MODE_MASK;
		ring_cfg_reg |= (MPM_ADDR_TYPE_CFG << MPM_DMA_BALLOC_RING_CFG_BUF_ADDR_TYPE_SHIFT);
		ring_cfg_reg &= ~MPM_DMA_BALLOC_RING_CFG_PSB_CONTRIB_EN_MASK;
		ring_cfg_reg &= ~MPM_DMA_BALLOC_RING_CFG_SYSRAM_RING_SIZE_LOG2_MASK;
		ring_cfg_reg |= MPM_DMA_BALLOC_RING_CFG_RING_EN_MASK;
		MPM_REGi_SET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CFG_i, ring_index, ring_cfg_reg);
		return 0;
	}
	return -1;
}

static void mpm_enable(void)
{
	u32 reg;
	int wait_cycles;
	/* Initialize MPM */
	reg = MPM_REGi_GET(MPM_COMMON->MPM_COMMON_CONTROL, 0);
	reg |= MPM_COMMON_CONTROL_MPM_INIT_MASK;
	MPM_REGi_SET(MPM_COMMON->MPM_COMMON_CONTROL, 0, reg);
	/* Wait for MPM to initialize */
	wait_cycles = MPM_INIT_WAIT_CYCLES;
	do {
		reg = MPM_COMMON->MPM_COMMON_CONTROL;

		if (!(MPM_COMMON_CONTROL_MPM_INIT_MASK & reg))
			break;
		udelay(10);
	} while (--wait_cycles);
	if (!wait_cycles) {
		printf("MPM: Could not initialize MPM\n");
		return;
	}
	/* Enable MPM */
	reg = MPM_REGi_GET(MPM_COMMON->MPM_COMMON_CONTROL, 0);
	reg &= ~MPM_COMMON_CONTROL_MPM_DA_POOL_EN_MASK;
	reg &= ~MPM_COMMON_CONTROL_MPM_MPM_FREE_EN_MASK;
	reg &= ~MPM_COMMON_CONTROL_MPM_MPM_ALLOC_EN_MASK;
	reg |= (0x1 << MPM_COMMON_CONTROL_MPM_DA_POOL_EN_SHIFT);
	reg |= (0x1 << MPM_COMMON_CONTROL_MPM_MPM_FREE_EN_SHIFT);
	reg |= (0x1 << MPM_COMMON_CONTROL_MPM_MPM_ALLOC_EN_SHIFT);
	MPM_REGi_SET(MPM_COMMON->MPM_COMMON_CONTROL, 0, reg);
	/* Wait for MPM to enable */
	wait_cycles = MPM_INIT_WAIT_CYCLES;
	do {
		reg = MPM_COMMON->MPM_COMMON_STATUS;

		if (!(MPM_COMMON_STATUS_MPM_DISABLED_MASK & reg)) {
			if ((MPM_COMMON_STATUS_CORE_READY_MASK & reg) &&
				(MPM_COMMON_STATUS_DA_READY_MASK & reg) &&
				(MPM_COMMON_STATUS_DMA_READY_MASK & reg))
				break;
		}
		udelay(10);
	} while (--wait_cycles);
	if (!wait_cycles)
		printf("MPM: Could not enable MPM\n");
}

void mpm_disable(struct udevice *dev)
{
	u32 reg;
	int wait_cycles;
	int i;
	void *buf;
	/* Disable alloc ring */
	reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CFG_i, 0);
	reg &= ~MPM_DMA_BALLOC_RING_CFG_RING_EN_MASK;
	MPM_REGi_SET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CFG_i, 0, reg);
	/* Free all buffers in the alloc ring*/
	for (i = 0; i < 0x20; i++) {
		buf = mpm_alloc(dev);
		if (buf == (void *)0xFFFFFFFF)
			break;
		mpm_free(dev, buf);
	}
	/* Read CPindex combo registers for both alloc and free */
	reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CPINDEX_COMBO_i, 0);
	reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_RING_CPINDEX_COMBO_i, 0);

	/* Halts MPM */
	reg = MPM_REGi_GET(MPM_CORE->MPM_CORE_CONTROL, 0);
	reg |= MPM_CORE_CONTROL_CORE_HALT_MASK;
	MPM_REGi_SET(MPM_CORE->MPM_CORE_CONTROL, 0, reg);
	/* Flush prefetch buffer */
	reg = MPM_REGi_GET(MPM_CORE->MPM_CORE_PFIFO_FLUSH_CTRL, 0);
	reg |= MPM_CORE_PFIFO_FLUSH_CTRL_FLUSH_REQ_MASK;
	MPM_REGi_SET(MPM_CORE->MPM_CORE_PFIFO_FLUSH_CTRL, 0, reg);
	/* Wait for prefetch buffer to flush */
	wait_cycles = MPM_INIT_WAIT_CYCLES;
	do {
		reg = MPM_CORE->MPM_CORE_PFIFO_FLUSH_CTRL;
		if (!(MPM_CORE_PFIFO_FLUSH_CTRL_FLUSH_REQ_MASK & reg))
			break;
		udelay(10);
	} while (--wait_cycles);
	if (!wait_cycles) {
		printf("MPM: Could not flush prefetch buffer\n");
	} else {
		printf("MPM: Flushed prefetch buffer\n");
		reg = MPM_REGi_GET(MPM_CORE->MPM_CORE_CONTROL, 0);
		reg &= ~MPM_CORE_CONTROL_CORE_HALT_MASK;
		MPM_REGi_SET(MPM_CORE->MPM_CORE_CONTROL, 0, reg);
	}
}

static void mpm_pool_init(struct udevice *dev)
{
	int mpm_size_log2_kb;
	int ebuf_size;
	int ebuf_total;
	int packet_buf_size;
	u32 reg;
	struct mpm_priv *priv = dev_get_priv(dev);

	/* Allocate 16MB of MPM buffer */
	priv->phys_base_addr = (uintptr_t)memalign(MPM_BUFFER_ALIGN, MPM_MEMORY_SIZE);
	if (priv->phys_base_addr == (uintptr_t)NULL) {
		printf("MPM: Failed to allocate MPM memory\n");
		return;
	}
	printf("MPM: Allocated MPM memory at %p\n", (void *)priv->phys_base_addr);
	printf("MPM_DMA_COMMON %p\n", MPM_DMA_COMMON);
	printf("MPM_DMA_BALLOC %p\n", MPM_DMA_BALLOC);
	printf("MPM_DMA_BFREE %p\n", MPM_DMA_BFREE);
	printf("MPM_CORE %p\n", MPM_CORE);
	printf("MPM_COMMON %p\n", MPM_COMMON);
	printf("MPM_DMA_COMMON_CONFIG %x\n", MPM_DMA_COMMON->MPM_DMA_COMMON_CONFIG);
	printf("MPM_CORE_CONFIG %x\n", MPM_CORE->MPM_CORE_CONFIG);

	invalidate_dcache_range((ulong)(priv->phys_base_addr),
				(ulong)(priv->phys_base_addr) + MPM_MEMORY_SIZE);

	ebuf_size = DEFAULT_MPM_EBUF_SIZE;
	ebuf_total = MPM_MEMORY_SIZE / ebuf_size;
	packet_buf_size = DEFAULT_PKT_BUF_SIZE;
	mpm_size_log2_kb = __ilog2(ebuf_total / 1024);
	reg = MPM_REGi_GET(MPM_DMA_COMMON->MPM_DMA_COMMON_CONFIG, 0);
	//printf("MPM: MPM_DMA_COMMON_CONFIG %x\n", reg);
	reg &= ~MPM_DMA_COMMON_CONFIG_MPM_EBUF_SIZE_MASK;
	reg |= ((ebuf_size / 256) << MPM_DMA_COMMON_CONFIG_MPM_EBUF_SIZE_SHIFT);
	MPM_REGi_SET(MPM_DMA_COMMON->MPM_DMA_COMMON_CONFIG, 0, reg);
	//MPM_DMA_COMMON->MPM_DMA_COMMON_CONFIG = reg;
	//printf("MPM: MPM_DMA_COMMON_CONFIG %x\n", MPM_DMA_COMMON->MPM_DMA_COMMON_CONFIG);
	/* Only Pool0 will be used */
	MPM_REGi_SET(MPM_COMMON->MPM_COMMON_POOL_CFG_0, 0,
			 ((packet_buf_size / ebuf_size) << MPM_COMMON_POOL_CFG_BUF_SIZE_SHIFT));
	//MPM_COMMON->MPM_COMMON_POOL_CFG_0 = ((packet_buf_size / ebuf_size) <<
	//					MPM_COMMON_POOL_CFG_BUF_SIZE_SHIFT);
	MPM_REGi_SET(MPM_DMA_COMMON->MPM_DMA_COMMON_MPM_PHYSICAL_BASE_ADDR, 0,
			 (priv->phys_base_addr >> 8)); // ADDR[39:8]
	//MPM_DMA_COMMON->MPM_DMA_COMMON_MPM_PHYSICAL_BASE_ADDR =
	//	(priv->phys_base_addr >> 8); // ADDR[39:8]
	reg = MPM_REGi_GET(MPM_CORE->MPM_CORE_CONFIG, 0);
	reg &= ~MPM_CORE_CONFIG_CACHE_EN_MASK;
	reg &= ~MPM_CORE_CONFIG_LL_EXT_EN_MASK;
	reg &= ~MPM_CORE_CONFIG_MPM_SIZE_LOG2_KB_MASK;
	reg |= (mpm_size_log2_kb << MPM_CORE_CONFIG_MPM_SIZE_LOG2_KB_SHIFT);
	MPM_REGi_SET(MPM_CORE->MPM_CORE_CONFIG, 0, reg);
	//MPM_CORE->MPM_CORE_CONFIG = reg;
	/* mpm_g.config.ebuf_total_configured to 2's exponential based on
	 * previously calculated mpm_size_log2_kb
	 */
	priv->ebuf_total_configured = 1 << (mpm_size_log2_kb + 10);
	/* BFREE Config */
	mpm_free_ring_cfg();
	/* BALLOC Config */
	mpm_alloc_ring_cfg();
	/* Enable MPM */
	mpm_enable();
	/* Read CPindex combo registers for both alloc and free */
	reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CPINDEX_COMBO_i, 0);
	reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_RING_CPINDEX_COMBO_i, 0);
	/* Following is a test code. Enable it if you want to test mpm alloc, free and disable */
#if defined(UBOOT_MPM_TEST)
	/* Test alloc and free */
	void *buf = mpm_alloc(dev);

	mpm_free(dev, buf);
	/* Read CPindex combo registers for both alloc and free */
	reg = MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_RING_CPINDEX_COMBO_i, 0);
	reg = MPM_REGi_GET(MPM_DMA_BFREE->MPM_DMA_BFREE_RING_CPINDEX_COMBO_i, 0);
	/* Disable MPM */
	mpm_disable(dev);
#endif
}

static int mpm_probe(struct udevice *dev)
{
	struct resource res;
	int ret;
	struct mpm_priv *priv = dev_get_priv(dev);

	ret = dev_read_resource(dev, 0, &res);
	if (!ret) {
		mpm_reg_base = (void __iomem *)devm_ioremap(dev, res.start, resource_size(&res));
		printf("MPM probe for device %s mpm_reg_base %p\\n", dev->name, mpm_reg_base);
		priv->initialized = 1;
		priv->dev = dev;
		mpm_pool_init(dev);
	} else {
		printf("MPM: Failed to read resource mpm\n");
		return -1;
	}
	return 0;
}

static int mpm_remove(struct udevice *dev)
{
	struct mpm_priv *priv = dev_get_priv(dev);

	printf("MPM remove for device %s\\n", dev->name);
	mpm_disable(dev);
	priv->initialized = 0;
	return 0;
}

static int mpm_init(struct udevice *dev)
{
	struct mpm_priv *priv = dev_get_priv(dev);

	if (!priv->initialized) {
		printf("MPM: Device %s not initialized\n", dev->name);
		return -EIO;
	}
	printf("MPM device %s initializing \\n", dev->name);
	return 0;
}

static int mpm_deinit(struct udevice *dev)
{
	struct mpm_priv *priv = dev_get_priv(dev);

	if (!priv->initialized) {
		printf("MPM: Device %s not initialized\n", dev->name);
		return -EIO;
	}
	priv->initialized = 0;
	printf("MPM device %s uninitializing\\n", dev->name);
	return 0;
}

static void *mpm_alloc(struct udevice *dev)
{
	void *ret_buf = NULL;
	struct mpm_priv *priv = dev_get_priv(dev);

	ret_buf = (void *)(uintptr_t)MPM_REGi_GET(MPM_DMA_BALLOC->MPM_DMA_BALLOC_REGIFC_ALLOC_i, 0);
	priv->alloc_cnt++;
//	printf("MPM: alloc_cnt %u, ret_buf %p\n", priv->alloc_cnt, ret_buf);
	return ret_buf;
}

static int mpm_free(struct udevice *dev, void *buf)
{
	u32 regifc_cmd = 0;
	struct mpm_priv *priv = dev_get_priv(dev);

	invalidate_dcache_range((ulong)(buf), (ulong)(buf) + DEFAULT_PKT_BUF_SIZE);

	priv->free_cnt++;
	regifc_cmd &= ~MPM_DMA_BFREE_REGIFC_CMD_ARG1_MASK;
	regifc_cmd |= ((u32)((uintptr_t)buf >> 8)) << MPM_DMA_BFREE_REGIFC_CMD_ARG1_SHIFT;
	regifc_cmd &= ~MPM_DMA_BFREE_REGIFC_CMD_ARG0_MASK;
	regifc_cmd &= ~MPM_DMA_BFREE_REGIFC_CMD_CMD_MASK;
	regifc_cmd |= (MPM_FREE_CMD_BUFFFREE << MPM_DMA_BFREE_REGIFC_CMD_CMD_SHIFT);
	MPM_REGi_SET(MPM_DMA_BFREE->MPM_DMA_BFREE_REGIFC_CMD_i, 0, regifc_cmd);
	return 0;
}

static const struct mpm_ops _mpm_ops = {
	.start = mpm_init,
	.stop = mpm_deinit,
	.alloc = mpm_alloc,
	.free = mpm_free,
};

static const struct udevice_id mpm_bcmbca_match_ids[] = {
	{ .compatible = "brcm,mpm" },
	{ /* sentinel */ }
};

U_BOOT_DRIVER(bcmbca_mpm) = {
	.name           = "bcmbca-mpm",
	.id             = UCLASS_MPM,
	.of_match       = mpm_bcmbca_match_ids,
	.flags          = DM_REMOVE_NORMAL,
	.probe          = mpm_probe,
	.remove         = mpm_remove,
	.ops            = &_mpm_ops,
	.priv_auto      = sizeof(struct mpm_priv),
};

UCLASS_DRIVER(mpm) = {
	.name	= "mpm",
	.id	= UCLASS_MPM,
	.flags	= DM_UC_FLAG_SEQ_ALIAS,
};

void mpm_class_init(void)
{
	struct udevice *dev;

	uclass_get_device_by_driver(UCLASS_MPM, DM_DRIVER_GET(bcmbca_mpm), &dev);
}
