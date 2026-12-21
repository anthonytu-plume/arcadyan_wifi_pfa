/*
	<:copyright-BRCM:2025:DUAL/GPL:standard

	Copyright (c) 2025 Broadcom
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

/* ebt_bcmmark - Ebtables module to match/update skb->bcmmark value */
/* Independent module for ebtables, separate from xt_bcmmark */
/* Portions of this code may have been modified by generative ai. */

#include <linux/module.h>
#include <linux/skbuff.h>

#include <linux/netfilter/x_tables.h>
#include <linux/netfilter_bridge/ebtables.h>
#include <linux/netfilter_bridge/ebt_bcmmark_t.h>
#include <linux/netfilter_bridge/ebt_bcmmark_m.h>
#include <linux/bcm_skbuff.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("Ebtables: packet bcmmark match and target operations");
MODULE_ALIAS("ebt_BCMMARK");
MODULE_ALIAS("ebt_bcmmark");

/* Target function */
static unsigned int
ebt_bcmmark_tg(struct sk_buff *skb, const struct xt_action_param *par)
{
	const struct ebt_bcmmark_t_info *info = par->targinfo;

	/* Apply mark operation: (current_mark & ~mask) ^ mark */
	skbuff_bcmmark_set(skb, (skbuff_bcmmark_get(skb) & ~info->mask) ^ info->mark);

	return info->target | ~EBT_VERDICT_BITS;
}

static int
ebt_bcmmark_tg_check(const struct xt_tgchk_param *par)
{
	const struct ebt_bcmmark_t_info *info = par->targinfo;

	if (BASE_CHAIN && info->target == EBT_RETURN)
		return -EINVAL;

	if (ebt_invalid_target(info->target))
		return -EINVAL;

	return 0;
}

/* Match function */
static bool
ebt_bcmmark_mt(const struct sk_buff *skb, struct xt_action_param *par)
{
	const struct ebt_bcmmark_m_info *info = par->matchinfo;

	return ((skbuff_bcmmark_get(skb) & info->mask) == info->mark) ^ info->invert;
}

static struct xt_target ebt_bcmmark_tg_reg __read_mostly = {
	.name		= "BCMMARK",
	.revision	= 0,
	.family		= NFPROTO_BRIDGE,
	.target		= ebt_bcmmark_tg,
	.checkentry	= ebt_bcmmark_tg_check,
	.targetsize	= XT_ALIGN(sizeof(struct ebt_bcmmark_t_info)),
	.me		= THIS_MODULE,
};

static struct xt_match ebt_bcmmark_mt_reg __read_mostly = {
	.name		= "bcmmark",
	.revision	= 0,
	.family		= NFPROTO_BRIDGE,
	.match		= ebt_bcmmark_mt,
	.matchsize	= XT_ALIGN(sizeof(struct ebt_bcmmark_m_info)),
	.me		= THIS_MODULE,
};

static int __init ebt_bcmmark_init(void)
{
	int ret;

	ret = xt_register_target(&ebt_bcmmark_tg_reg);
	if (ret < 0)
		return ret;

	ret = xt_register_match(&ebt_bcmmark_mt_reg);
	if (ret < 0) {
		xt_unregister_target(&ebt_bcmmark_tg_reg);
		return ret;
	}

	return 0;
}

static void __exit ebt_bcmmark_fini(void)
{
	xt_unregister_match(&ebt_bcmmark_mt_reg);
	xt_unregister_target(&ebt_bcmmark_tg_reg);
}

module_init(ebt_bcmmark_init);
module_exit(ebt_bcmmark_fini);
