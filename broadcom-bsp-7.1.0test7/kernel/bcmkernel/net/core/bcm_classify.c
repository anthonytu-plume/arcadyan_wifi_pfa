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
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <net/genetlink.h>
#include <uapi/linux/bcm_classify.h>

static const struct nla_policy bcm_cl_policy[CL_ATTR_MAX + 1] = {
	[CL_ATTR_TRAFFIC_CLASS]	= { .type = NLA_NESTED },
	[CL_ATTR_DEV_CLASS]	= { .type = NLA_NESTED },
	[CL_ATTR_DB_ENTRY]	= { .type = NLA_NESTED },
};

static int bcm_cl_class_new(struct sk_buff *skb, struct genl_info *info)
{
	return 0;
}

static int bcm_cl_class_get(struct sk_buff *skb, struct genl_info *info)
{
	return 0;
}

static int bcm_cl_db_new(struct sk_buff *skb, struct genl_info *info)
{
	return 0;
}

static int bcm_cl_db_get(struct sk_buff *skb, struct genl_info *info)
{
	return 0;
}

static const struct genl_small_ops bcm_cl_ops[] = {
	{
		.cmd	= CL_CMD_CLASS_NEW,
		.doit	= bcm_cl_class_new,
		.flags	= GENL_ADMIN_PERM,
	},
	{
		.cmd	= CL_CMD_CLASS_GET,
		.doit	= bcm_cl_class_get,
	},
	{
		.cmd	= CL_CMD_DB_NEW,
		.doit	= bcm_cl_db_new,
		.flags	= GENL_ADMIN_PERM,
	},
	{
		.cmd	= CL_CMD_DB_GET,
		.doit	= bcm_cl_db_get,
	},
};

static const struct genl_multicast_group bcm_cl_mcgrps[] = {
	{ .name = "traffic" },
	{ .name = "device" },
	{ .name = "db" },
};

static struct genl_family bcm_classify_family = {
	.name		= "bcm-classify",
	.version	= 1,
	.maxattr	= CL_ATTR_MAX,
	.policy		= bcm_cl_policy,
	.netnsok	= false,
	.module		= THIS_MODULE,
	.small_ops	= bcm_cl_ops,
	.n_small_ops	= ARRAY_SIZE(bcm_cl_ops),
	.mcgrps		= bcm_cl_mcgrps,
	.n_mcgrps	= ARRAY_SIZE(bcm_cl_mcgrps),
};

static int __init bcm_classify_init(void)
{
	return genl_register_family(&bcm_classify_family);
}

static void __exit bcm_classify_exit(void)
{
	genl_unregister_family(&bcm_classify_family);
}

module_init(bcm_classify_init);
module_exit(bcm_classify_exit);
