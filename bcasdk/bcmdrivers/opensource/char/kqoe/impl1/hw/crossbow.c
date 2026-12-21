/*
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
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
#if !IS_ENABLED(CONFIG_BCM_ARCHER)

#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/types.h>
#include <bp3_license.h>
#include <bcm_crossbow.h>
#include <crossbow_gpl.h>
#include <crossbow_gpl_hooks.h>
#include <linux/kqoe.h>
#include "../kqoe_local.h"

#define DEFAULT_MBS		2000
#define BW_MIN_LIMIT_KBPS	66	/* minimum non-zero BW in crossbow shaper units */

struct __cq {
	u64	bw_min;
	u64	bw_max;
};

struct __acfg {
	u64		bw_max;
	struct __cq	ds[CROSSBOW_DPI_DS_QUEUE_MAX];
};

static struct __acfg acfg = {};

static u64 cq_bw_to_bw(u64 val)
{
	return val * 1000;
}

static u64 bw_to_cq_bw(u64 val)
{
	u64 tmp = val;

	do_div(tmp, 1000);
	if (val)
		tmp = max_t(u64, tmp, BW_MIN_LIMIT_KBPS);

	return tmp;
}

static struct __cq *kq2crossbow_queue_get(struct kq_queue *q, u8 dir)
{
	if (dir != KQ_DIR_DS)
		return ERR_PTR(-EINVAL);
	if (q->id >= ARRAY_SIZE(acfg.ds))
		return ERR_PTR(-ENOENT);
	return &acfg.ds[q->id];
}

int kq_hw_queue_fill(struct kq_queue *q, u8 dir)
{
	struct __cq *cq;

	memset(&q->bw, 0, sizeof(q->bw));

	cq = kq2crossbow_queue_get(q, dir);
	if (IS_ERR(cq))
		return PTR_ERR(cq);
	if (cq) {
		q->bw.min = cq_bw_to_bw(cq->bw_min);
		q->bw.max = cq_bw_to_bw(cq->bw_max);
	}

	return 0;
}

int kq_hw_queue_set(struct kq_queue *q, u8 dir)
{
	struct __cq *cq;
	int ret;

	cq = kq2crossbow_queue_get(q, dir);
	if (IS_ERR(cq))
		return PTR_ERR(cq);
	if (!cq)
		return -EPERM;

	cq->bw_min = bw_to_cq_bw(q->bw.min);
	cq->bw_max = bw_to_cq_bw(q->bw.max);

	pr_debug("kqoe: queue[%u] min=%llu kbps max=%llu kbps\n",
		 q->id, cq->bw_min, cq->bw_max);

	crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_DISABLE);
	ret = crossbow_gpl_dpi_ds_queue_config(q->id, cq->bw_min, DEFAULT_MBS,
					       cq->bw_max, DEFAULT_MBS);
	crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_ENABLE);

	return ret;
}

int kq_hw_config_fill(struct kq_cfg_dir *c, u8 dir)
{
	memset(&c->bw, 0, sizeof(c->bw));

	if (dir == KQ_DIR_DS) {
		c->bw.min = 0;
		c->bw.max = cq_bw_to_bw(acfg.bw_max);
	}
	return 0;
}

int kq_hw_config_set(struct kq_cfg_dir *c, u8 dir)
{
	int ret;

	if (dir != KQ_DIR_DS)
		return -EPERM;

	acfg.bw_max = bw_to_cq_bw(c->bw.max);

	pr_debug("kqoe: port max=%llu kbps\n", acfg.bw_max);

	crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_DISABLE);
	ret = crossbow_gpl_dpi_ds_port_config(acfg.bw_max, DEFAULT_MBS);
	crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_ENABLE);

	return ret;
}

int __init kq_hw_init(void)
{
	if (bcm_license_check(BP3_FEATURE_SERVICE_QUEUE) <= 0) {
		pr_warn("kqoe: missing BP3_FEATURE_SERVICE_QUEUE. QoS will be unavailable.\n");
		return 0;
	}

	kqcfg.ds.num_queues	= CROSSBOW_DPI_DS_QUEUE_MAX;
	kqcfg.ds.bypass		= CROSSBOW_DPI_BYPASS_QUEUE;
	kqcfg.us.num_queues	= CROSSBOW_DPI_US_QUEUE_MAX;
	kqcfg.us.bypass		= CROSSBOW_DPI_BYPASS_QUEUE;

	return crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_ENABLE);
}

void kq_hw_exit(void)
{
	crossbow_gpl_dpi_mode_set(CROSSBOW_SQ_MODE_DISABLE);
}
#endif /* !IS_ENABLED(CONFIG_BCM_ARCHER) */
