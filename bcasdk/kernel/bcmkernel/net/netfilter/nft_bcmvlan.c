/*
 * Copyright (c) 2003-2024 Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2024:DUAL/GPL:standard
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
#include <linux/version.h>
#include <linux/module.h>
#include <net/netfilter/nf_tables.h>
#include <linux/if_ether.h>
#include <linux/if_vlan.h>
#include <linux/bitops.h>

#include "bcm_vlan_defs.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("nft: Broadcom VLAN header match support");
MODULE_ALIAS("nft_bcmvlan");

#if 0
#define DEBUG_BCMVLAN(fmt, ...) pr_debug("@@[%s.%d] " fmt, __func__, __LINE__, ##__VA_ARGS__)
#else
#define DEBUG_BCMVLAN(fmt, ...) {}
#endif

static inline u16 bcmvlan_get_id(u32 vtag)
{
	return vtag & VLAN_VID_MASK;
}

static inline u8 bcmvlan_get_prio(u32 vtag)
{
	return (vtag & VLAN_PRIO_MASK) >> VLAN_PRIO_SHIFT;
}

#define NFT_TPID_MASK		0xFFFF0000

enum nft_bcmvlan_flags {
	NFT_BCMVLAN_ID		= BIT(0),
	NFT_BCMVLAN_PRIO	= BIT(1),
	NFT_BCMVLAN_ENCAP	= BIT(2),
	NFT_BCMVLAN_SVLAN0	= BIT(3),
	NFT_BCMVLAN_SVLAN1	= BIT(4),
	NFT_BCMVLAN_CVLAN0	= BIT(5),
	NFT_BCMVLAN_CVLAN1	= BIT(6),
	NFT_BCMVLAN_MASK	= (NFT_BCMVLAN_ID | NFT_BCMVLAN_PRIO | \
				   NFT_BCMVLAN_ENCAP | NFT_BCMVLAN_SVLAN0 | \
				   NFT_BCMVLAN_SVLAN1 | NFT_BCMVLAN_CVLAN0 | \
				   NFT_BCMVLAN_CVLAN1),
};

enum nft_bcmvlan_attributes {
	NFTA_BCMVLAN_UNSPEC,
	NFTA_BCMVLAN_ID,
	NFTA_BCMVLAN_PRIO,
	NFTA_BCMVLAN_ENCAP,
	NFTA_BCMVLAN_BITMASK,
	NFTA_BCMVLAN_INVFLAGS,
	NFTA_BCMVLAN_SVLAN0,
	NFTA_BCMVLAN_SVLAN0_MASK,
	NFTA_BCMVLAN_SVLAN1,
	NFTA_BCMVLAN_SVLAN1_MASK,
	NFTA_BCMVLAN_CVLAN0,
	NFTA_BCMVLAN_CVLAN0_MASK,
	NFTA_BCMVLAN_CVLAN1,
	NFTA_BCMVLAN_CVLAN1_MASK,
	__NFTA_BCMVLAN_MAX,
};

#define NFTA_BCMVLAN_MAX (__NFTA_BCMVLAN_MAX - 1)

struct nft_bcmvlan {
	u16 id;
	u8  prio;
	u16 encap;
	u16 bitmask;
	u16 invflags;
	u32 svlan0[2];
	u32 svlan0_mask;
	u32 svlan1[2];
	u32 svlan1_mask;
	u32 cvlan0[2];
	u32 cvlan0_mask;
	u32 cvlan1[2];
	u32 cvlan1_mask;
};

static const struct nla_policy nft_bcmvlan_policy[NFTA_BCMVLAN_MAX + 1] = {
	[NFTA_BCMVLAN_ID]		= { .type = NLA_U16 },
	[NFTA_BCMVLAN_PRIO]		= { .type = NLA_U8 },
	[NFTA_BCMVLAN_ENCAP]		= { .type = NLA_U16 },
	[NFTA_BCMVLAN_BITMASK]		= { .type = NLA_U16 },
	[NFTA_BCMVLAN_INVFLAGS]		= { .type = NLA_U16 },
	[NFTA_BCMVLAN_SVLAN0]		= { .len = 2 * sizeof(u32) },
	[NFTA_BCMVLAN_SVLAN0_MASK]	= { .type = NLA_U32 },
	[NFTA_BCMVLAN_SVLAN1]		= { .len = 2 * sizeof(u32) },
	[NFTA_BCMVLAN_SVLAN1_MASK]	= { .type = NLA_U32 },
	[NFTA_BCMVLAN_CVLAN0]		= { .len = 2 * sizeof(u32) },
	[NFTA_BCMVLAN_CVLAN0_MASK]	= { .type = NLA_U32 },
	[NFTA_BCMVLAN_CVLAN1]		= { .len = 2 * sizeof(u32) },
	[NFTA_BCMVLAN_CVLAN1_MASK]	= { .type = NLA_U32 },
};

static bool nft_bcmvlan_get_ext_vlan_by_type(const struct sk_buff *skb, u32 tpid,
					     u8 layer, u32 *ext_vlan)
{
	int vlan_count = skbuff_bcm_ext_vlan_get(skb, vlan_count);
	int max_tags = (vlan_count < SKB_VLAN_MAX_TAGS) ? vlan_count : SKB_VLAN_MAX_TAGS;
	u32 vlantag;
	u8 count = 0;
	int i;

	if (max_tags == 0)
		return false;

	vlantag = (skbuff_bcm_ext_vlan_get(skb, vlan_tpid) << 16) |
		  (skbuff_bcm_ext_vlan_get(skb, vlan_header)[0] >> 16);
	if ((vlantag & NFT_TPID_MASK) == tpid) {
		if (count == layer) {
			*ext_vlan = vlantag;
			return true;
		}
		count++;
	}

	for (i = 1; i < max_tags; i++) {
		vlantag = (skbuff_bcm_ext_vlan_get(skb, vlan_header)[i - 1] << 16) |
			  (skbuff_bcm_ext_vlan_get(skb, vlan_header)[i] >> 16);
		if ((vlantag & NFT_TPID_MASK) == tpid) {
			if (count == layer) {
				*ext_vlan = vlantag;
				return true;
			}
			count++;
		}
	}

	return false;
}

static inline bool bcmvlan_check_match(u16 priv_match, u16 match, bool invert,
				       u8 vlan_count)
{
	if (!vlan_count)
		return false;

	if ((priv_match == match) == invert)
		return false;

	return true;
}

static inline bool bcmvlan_in_range(u32 val, const u32 match[2], u32 mask)
{
	u32 masked_val = val & mask;
	u32 min = match[0] & mask;
	u32 max = match[1] & mask;

	return (masked_val >= min && masked_val <= max);
}

static inline bool bcmvlan_check_ext_match(const struct sk_buff *skb, const u32 match[2],
					   u32 match_mask, bool invert, u8 inst, u8 vlan_count)
{
	u32 ext_vlan = 0;
	bool find;

	if (match_mask >= NFT_TPID_MASK) {
		find = nft_bcmvlan_get_ext_vlan_by_type(skb, match[0] & NFT_TPID_MASK,
							inst, &ext_vlan);
		if (find) {
			if (bcmvlan_in_range(ext_vlan, match, match_mask) == invert)
				return false;
		} else {
			if (!(invert && match_mask == NFT_TPID_MASK &&
			      (match[0] & VLAN_VID_MASK) == 0))
				return false;
		}
	} else {
		if (!vlan_count) {
			if (!invert)
				return false;
		} else {
			ext_vlan = (skbuff_bcm_ext_vlan_get(skb, vlan_tpid) << 16) |
				   (skbuff_bcm_ext_vlan_get(skb, vlan_header)[0] >> 16);

			if (bcmvlan_in_range(ext_vlan, match, match_mask) == invert)
				return false;
		}
	}

	return true;
}

static void nft_bcmvlan_eval(const struct nft_expr *expr, struct nft_regs *regs,
			     const struct nft_pktinfo *pkt)
{
	struct nft_bcmvlan *priv = nft_expr_priv(expr);
	struct sk_buff *skb = pkt->skb;
	u16 id = 0;
	__be16 encap = 0;
	u8 vlan_count = 0;
	u8 prio = 0;

	if (!skb) {
		regs->verdict.code = NFT_BREAK;
		return;
	}

	vlan_count = skbuff_bcm_ext_vlan_get(skb, vlan_count);

	if (vlan_count) {
		u32 vhdr0 = skbuff_bcm_ext_vlan_get(skb, vlan_header)[0];

		id = bcmvlan_get_id(vhdr0 >> 16);
		prio = bcmvlan_get_prio(vhdr0 >> 16);
		encap = vhdr0;
	}

	if (priv->bitmask & NFT_BCMVLAN_PRIO) {
		if (!bcmvlan_check_match(priv->prio, prio,
					 priv->invflags & NFT_BCMVLAN_PRIO,
					 vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	/* Checking VLAN Identifier (VID) */
	if (priv->bitmask & NFT_BCMVLAN_ID) {
		if (!bcmvlan_check_match(priv->id, id,
					 priv->invflags & NFT_BCMVLAN_ID,
					 vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	/* Checking Encapsulated Proto (Length/Type) field */
	if (priv->bitmask & NFT_BCMVLAN_ENCAP) {
		if (!bcmvlan_check_match(priv->encap, encap,
					 priv->invflags & NFT_BCMVLAN_ENCAP,
					 vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	if (priv->bitmask & NFT_BCMVLAN_SVLAN0) {
		if (!bcmvlan_check_ext_match(skb, priv->svlan0, priv->svlan0_mask,
					     priv->invflags & NFT_BCMVLAN_SVLAN0,
					     0, vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	if (priv->bitmask & NFT_BCMVLAN_SVLAN1) {
		if (!bcmvlan_check_ext_match(skb, priv->svlan1, priv->svlan1_mask,
					     priv->invflags & NFT_BCMVLAN_SVLAN1,
					     1, vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	if (priv->bitmask & NFT_BCMVLAN_CVLAN0) {
		if (!bcmvlan_check_ext_match(skb, priv->cvlan0, priv->cvlan0_mask,
					     priv->invflags & NFT_BCMVLAN_CVLAN0,
					     0, vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	if (priv->bitmask & NFT_BCMVLAN_CVLAN1) {
		if (!bcmvlan_check_ext_match(skb, priv->cvlan1, priv->cvlan1_mask,
					     priv->invflags & NFT_BCMVLAN_CVLAN1,
					     1, vlan_count)) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}

	regs->verdict.code = NFT_CONTINUE;
}

static int nft_bcmvlan_init(const struct nft_ctx *ctx, const struct nft_expr *expr,
			    const struct nlattr * const tb[])
{
	struct nft_bcmvlan *priv = nft_expr_priv(expr);

	memset(priv, 0, sizeof(struct nft_bcmvlan));

	if (tb[NFTA_BCMVLAN_ID])
		priv->id = nla_get_u16(tb[NFTA_BCMVLAN_ID]);

	if (tb[NFTA_BCMVLAN_PRIO])
		priv->prio = nla_get_u8(tb[NFTA_BCMVLAN_PRIO]);

	if (tb[NFTA_BCMVLAN_ENCAP])
		priv->encap = nla_get_u16(tb[NFTA_BCMVLAN_ENCAP]);

	if (tb[NFTA_BCMVLAN_BITMASK])
		priv->bitmask = nla_get_u16(tb[NFTA_BCMVLAN_BITMASK]);

	if (tb[NFTA_BCMVLAN_INVFLAGS])
		priv->invflags = nla_get_u16(tb[NFTA_BCMVLAN_INVFLAGS]);

	if (tb[NFTA_BCMVLAN_SVLAN0]) {
		const u32 *tags = nla_data(tb[NFTA_BCMVLAN_SVLAN0]);

		priv->svlan0[0] = tags[0];
		priv->svlan0[1] = tags[1];
	}

	if (tb[NFTA_BCMVLAN_SVLAN0_MASK])
		priv->svlan0_mask = nla_get_u32(tb[NFTA_BCMVLAN_SVLAN0_MASK]);

	if (tb[NFTA_BCMVLAN_SVLAN1]) {
		const u32 *tags = nla_data(tb[NFTA_BCMVLAN_SVLAN1]);

		priv->svlan1[0] = tags[0];
		priv->svlan1[1] = tags[1];
	}

	if (tb[NFTA_BCMVLAN_SVLAN1_MASK])
		priv->svlan1_mask = nla_get_u32(tb[NFTA_BCMVLAN_SVLAN1_MASK]);

	if (tb[NFTA_BCMVLAN_CVLAN0]) {
		const u32 *tags = nla_data(tb[NFTA_BCMVLAN_CVLAN0]);

		priv->cvlan0[0] = tags[0];
		priv->cvlan0[1] = tags[1];
	}

	if (tb[NFTA_BCMVLAN_CVLAN0_MASK])
		priv->cvlan0_mask = nla_get_u32(tb[NFTA_BCMVLAN_CVLAN0_MASK]);

	if (tb[NFTA_BCMVLAN_CVLAN1]) {
		const u32 *tags = nla_data(tb[NFTA_BCMVLAN_CVLAN1]);

		priv->cvlan1[0] = tags[0];
		priv->cvlan1[1] = tags[1];
	}

	if (tb[NFTA_BCMVLAN_CVLAN1_MASK])
		priv->cvlan1_mask = nla_get_u32(tb[NFTA_BCMVLAN_CVLAN1_MASK]);

	return 0;
}

static inline int bcmvlan_dump_ext_vlan(struct sk_buff *skb, int attr_type, int mask_attr_type,
					const u32 vlan[2], u32 vlan_mask)
{
	if (nla_put(skb, attr_type, 2 * sizeof(u32), vlan))
		return -1;

	if (nla_put_u32(skb, mask_attr_type, vlan_mask))
		return -1;

	return 0;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 3, 0))
static int nft_bcmvlan_dump(struct sk_buff *skb, const struct nft_expr *expr, bool reset)
#else
static int nft_bcmvlan_dump(struct sk_buff *skb, const struct nft_expr *expr)
#endif
{
	const struct nft_bcmvlan *priv = nft_expr_priv(expr);

	if (nla_put_u16(skb, NFTA_BCMVLAN_ID, priv->id))
		return -1;

	if (nla_put_u8(skb, NFTA_BCMVLAN_PRIO, priv->prio))
		return -1;

	if (nla_put_u16(skb, NFTA_BCMVLAN_ENCAP, priv->encap))
		return -1;

	if (nla_put_u16(skb, NFTA_BCMVLAN_BITMASK, priv->bitmask))
		return -1;

	if (nla_put_u16(skb, NFTA_BCMVLAN_INVFLAGS, priv->invflags))
		return -1;

	if (bcmvlan_dump_ext_vlan(skb, NFTA_BCMVLAN_SVLAN0, NFTA_BCMVLAN_SVLAN0_MASK,
				  priv->svlan0, priv->svlan0_mask))
		return -1;

	if (bcmvlan_dump_ext_vlan(skb, NFTA_BCMVLAN_SVLAN1, NFTA_BCMVLAN_SVLAN1_MASK,
				  priv->svlan1, priv->svlan1_mask))
		return -1;

	if (bcmvlan_dump_ext_vlan(skb, NFTA_BCMVLAN_CVLAN0, NFTA_BCMVLAN_CVLAN0_MASK,
				  priv->cvlan0, priv->cvlan0_mask))
		return -1;

	if (bcmvlan_dump_ext_vlan(skb, NFTA_BCMVLAN_CVLAN1, NFTA_BCMVLAN_CVLAN1_MASK,
				  priv->cvlan1, priv->cvlan1_mask))
		return -1;

	return 0;
}

static struct nft_expr_type nft_bcmvlan_type;

static const struct nft_expr_ops nft_bcmvlan_op = {
	.eval		= nft_bcmvlan_eval,
	.size		= NFT_EXPR_SIZE(sizeof(struct nft_bcmvlan)),
	.init		= nft_bcmvlan_init,
	.dump		= nft_bcmvlan_dump,
	.type		= &nft_bcmvlan_type,
};

static struct nft_expr_type nft_bcmvlan_type __read_mostly = {
	.ops		= &nft_bcmvlan_op,
	.name		= "bcmvlan",
	.owner		= THIS_MODULE,
	.policy		= nft_bcmvlan_policy,
	.maxattr	= NFTA_BCMVLAN_MAX,
};

static int __init nft_bcmvlan_module_init(void)
{
	return nft_register_expr(&nft_bcmvlan_type);
}

static void __exit nft_bcmvlan_module_exit(void)
{
	nft_unregister_expr(&nft_bcmvlan_type);
}

module_init(nft_bcmvlan_module_init);
module_exit(nft_bcmvlan_module_exit);
