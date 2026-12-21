/*
*    Copyright (c) 2003-2024 Broadcom
*    All Rights Reserved
*
<:label-BRCM:2024:DUAL/GPL:standard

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
#include <net/netfilter/nf_tables.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("nft: Broadcom bcmmark match support");
MODULE_ALIAS("nft_bcmmark");

#if 0
#define DEBUG_BCMMARK(fmt, ...) printk("@@[%s.%d] "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
#define DEBUG_BCMMARK(fmt, ...) {}
#endif

enum nft_bcmmark_attributes {
	NFTA_BCMMARK_UNSPEC,
	NFTA_BCMMARK_INVERT,
	NFTA_BCMMARK_MATCH_OP,
	NFTA_BCMMARK_MARK,
	NFTA_BCMMARK_MASK,
	NFTA_BCMMARK_SET_OP,
	NFTA_BCMMARK_SET_MARK,
	NFTA_BCMMARK_SET_MASK,
	NFTA_BCMMARK_MARK_FROM,
	NFTA_BCMMARK_MARK_TO,
	NFTA_BCMMARK_SET_OP2,
	NFTA_BCMMARK_SET_MASK2,
	NFTA_BCMMARK_MATCH_OP2,
	NFTA_BCMMARK_MATCH_MASK2,
	NFTA_BCMMARK_IS_RANGE,
	__NFTA_BCMMARK_MAX,
};
#define NFTA_BCMMARK_MAX (__NFTA_BCMMARK_MAX - 1)

struct nft_bcmmark {
	uint8_t invert;
	uint8_t match_op;    /* first match op: 0=none, 1=eq, 2=or, 3=and, 4=xor */
	uint64_t mark;
	uint64_t mask;
	uint8_t set_op;      /* first set op: 0=none, 1=set, 2=or, 3=and, 4=xor */
	uint64_t set_mark;
	uint64_t set_mask;
	uint64_t mark_from;
	uint64_t mark_to;
	uint8_t set_op2;     /* second set op: 0=none, 2=or, 3=and, 4=xor */
	uint64_t set_mask2;
	uint8_t match_op2;   /* second match op: 0=none, 2=or, 3=and, 4=xor */
	uint64_t match_mask2;
	uint8_t is_range;    /* 0=exact match, 1=range match */
};

static const struct nla_policy nft_bcmmark_policy[NFTA_BCMMARK_MAX + 1] = {
	[NFTA_BCMMARK_INVERT]   = { .type = NLA_U8 },
	[NFTA_BCMMARK_MATCH_OP]   = { .type = NLA_U8 },
	[NFTA_BCMMARK_MARK]     = { .type = NLA_U64 },
	[NFTA_BCMMARK_MASK]     = { .type = NLA_U64 },
	[NFTA_BCMMARK_SET_OP]   = { .type = NLA_U8 },
	[NFTA_BCMMARK_SET_MARK] = { .type = NLA_U64 },
	[NFTA_BCMMARK_SET_MASK] = { .type = NLA_U64 },
	[NFTA_BCMMARK_MARK_FROM] = { .type = NLA_U64 },
	[NFTA_BCMMARK_MARK_TO]  = { .type = NLA_U64 },
	[NFTA_BCMMARK_SET_OP2]  = { .type = NLA_U8 },
	[NFTA_BCMMARK_SET_MASK2] = { .type = NLA_U64 },
	[NFTA_BCMMARK_MATCH_OP2]  = { .type = NLA_U8 },
	[NFTA_BCMMARK_MATCH_MASK2] = { .type = NLA_U64 },
	[NFTA_BCMMARK_IS_RANGE] = { .type = NLA_U8 },
};

/* Match operations */
#define OP_MATCH 1
#define OP_MATCH_OR 2
#define OP_MATCH_AND 3
#define OP_MATCH_XOR 4
/* Set operations */
#define OP_SET 1
#define OP_SET_OR 2
#define OP_SET_AND 3
#define OP_SET_XOR 4
#define BCMMARK_MATCH_OP_MAX 4
#define BCMMARK_SET_OP_MAX 4
#define BCMMARK_OP_MIN 1

/* Helper function to apply bitwise operation */
static inline uint64_t apply_op(uint64_t val, uint8_t op, uint64_t mask)
{
	switch (op) {
	case OP_MATCH_OR:
		return val | mask;
	case OP_MATCH_AND:
		return val & mask;
	case OP_MATCH_XOR:
		return val ^ mask;
	default:
		return val;
	}
}

static void nft_bcmmark_eval(const struct nft_expr *expr, struct nft_regs *regs, const struct nft_pktinfo *pkt) {
	struct nft_bcmmark *priv = nft_expr_priv(expr);
	struct sk_buff *skb = pkt->skb;
	uint64_t bcmmark_val;
	uint64_t result_val;
	int match_result = 0;

	DEBUG_BCMMARK("invert=%u, match_op=%u, match_op2=%u, mark=0x%llx, mask=0x%llx, is_range=%u, set_op=%u, set_op2=%u.\n",
	               priv->invert, priv->match_op, priv->match_op2, priv->mark, priv->mask, priv->is_range, priv->set_op, priv->set_op2);

	if (priv->match_op >= BCMMARK_OP_MIN && priv->match_op <= BCMMARK_MATCH_OP_MAX)
	{
		bcmmark_val = skbuff_bcmmark_get(skb);

		/* Apply first operation */
		if (priv->match_op == OP_MATCH)
			result_val = bcmmark_val;
		else
			result_val = apply_op(bcmmark_val, priv->match_op, priv->mask);

		/* Apply second operation if present */
		if (priv->match_op2 >= OP_MATCH_OR && priv->match_op2 <= OP_MATCH_XOR)
			result_val = apply_op(result_val, priv->match_op2, priv->match_mask2);

		/* Check result */
		if (priv->is_range)
			match_result = (result_val >= priv->mark_from && result_val <= priv->mark_to);
		else
			match_result = (result_val == priv->mark);

		if ((match_result ^ priv->invert) == 0) {
			regs->verdict.code = NFT_BREAK;
			return;
		}
	}
	else if (priv->set_op >= BCMMARK_OP_MIN && priv->set_op <= BCMMARK_SET_OP_MAX)
	{
		uint64_t new_val = skbuff_bcmmark_get(skb);

		/* First operation */
		if (priv->set_op == OP_SET)
			new_val = priv->set_mark;
		else
			new_val = apply_op(new_val, priv->set_op, priv->set_mask);

		/* Second operation (if set) */
		if (priv->set_op2 >= OP_SET_OR && priv->set_op2 <= OP_SET_XOR)
			new_val = apply_op(new_val, priv->set_op2, priv->set_mask2);

		skbuff_bcmmark_set(skb, new_val);
	}

	regs->verdict.code = NFT_CONTINUE;
	return;

}

static int nft_bcmmark_init(const struct nft_ctx *ctx, const struct nft_expr *expr, const struct nlattr * const tb[]) {
	struct nft_bcmmark *priv = nft_expr_priv(expr);

	priv->invert = 0;
	priv->match_op = 0;
	priv->mark = 0;
	priv->mask = 0;
	priv->set_op = 0;
	priv->set_mark = 0;
	priv->set_mask = 0;
	priv->mark_from = 0;
	priv->mark_to = 0;
	priv->set_op2 = 0;
	priv->set_mask2 = 0;
	priv->match_op2 = 0;
	priv->match_mask2 = 0;
	priv->is_range = 0;

	if (tb[NFTA_BCMMARK_INVERT])
	{
		priv->invert = nla_get_u8(tb[NFTA_BCMMARK_INVERT]);
	}

	if (tb[NFTA_BCMMARK_MATCH_OP])
	{
		priv->match_op = nla_get_u8(tb[NFTA_BCMMARK_MATCH_OP]);
	}
	
	if (tb[NFTA_BCMMARK_MARK])
	{
		priv->mark = nla_get_u64(tb[NFTA_BCMMARK_MARK]);
	}

	if (tb[NFTA_BCMMARK_MASK])
	{
		priv->mask = nla_get_u64(tb[NFTA_BCMMARK_MASK]);
	}

	if (tb[NFTA_BCMMARK_SET_OP])
	{
		priv->set_op = nla_get_u8(tb[NFTA_BCMMARK_SET_OP]);
	}
	
	if (tb[NFTA_BCMMARK_SET_MARK])
	{
		priv->set_mark = nla_get_u64(tb[NFTA_BCMMARK_SET_MARK]);
	}

	if (tb[NFTA_BCMMARK_SET_MASK])
	{
		priv->set_mask = nla_get_u64(tb[NFTA_BCMMARK_SET_MASK]);
	}

	if (tb[NFTA_BCMMARK_MARK_FROM])
	{
		priv->mark_from = nla_get_u64(tb[NFTA_BCMMARK_MARK_FROM]);
	}

	if (tb[NFTA_BCMMARK_MARK_TO])
	{
		priv->mark_to = nla_get_u64(tb[NFTA_BCMMARK_MARK_TO]);
	}

	if (tb[NFTA_BCMMARK_SET_OP2])
	{
		priv->set_op2 = nla_get_u8(tb[NFTA_BCMMARK_SET_OP2]);
	}

	if (tb[NFTA_BCMMARK_SET_MASK2])
	{
		priv->set_mask2 = nla_get_u64(tb[NFTA_BCMMARK_SET_MASK2]);
	}

	if (tb[NFTA_BCMMARK_MATCH_OP2])
	{
		priv->match_op2 = nla_get_u8(tb[NFTA_BCMMARK_MATCH_OP2]);
	}

	if (tb[NFTA_BCMMARK_MATCH_MASK2])
	{
		priv->match_mask2 = nla_get_u64(tb[NFTA_BCMMARK_MATCH_MASK2]);
	}

	if (tb[NFTA_BCMMARK_IS_RANGE])
	{
		priv->is_range = nla_get_u8(tb[NFTA_BCMMARK_IS_RANGE]);
	}

	/* Validate range: mark_from should be <= mark_to when range is specified */
	if (priv->is_range && priv->mark_from > priv->mark_to)
	{
		return -EINVAL;
	}

	/* Validate match_op2 if present */
	if (priv->match_op2 != 0 &&
	    (priv->match_op2 < OP_MATCH_OR || priv->match_op2 > OP_MATCH_XOR))
	{
		return -EINVAL;
	}

	/* Validate set_op2 if present */
	if (priv->set_op2 != 0 &&
	    (priv->set_op2 < OP_SET_OR || priv->set_op2 > OP_SET_XOR))
	{
		return -EINVAL;
	}

	DEBUG_BCMMARK("invert=%u, match_op=%u, match_op2=%u, mark=0x%llx, mask=0x%llx, is_range=%u, set_op=%u, set_op2=%u.\n",
	               priv->invert, priv->match_op, priv->match_op2, priv->mark, priv->mask, priv->is_range, priv->set_op, priv->set_op2);

	return 0;

}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,3,0))
static int nft_bcmmark_dump(struct sk_buff *skb, const struct nft_expr *expr, bool reset)
#else
static int nft_bcmmark_dump(struct sk_buff *skb, const struct nft_expr *expr)
#endif
{
	const struct nft_bcmmark *priv = nft_expr_priv(expr);

	/* Always dump basic fields */
	if (nla_put_u8(skb, NFTA_BCMMARK_INVERT, priv->invert))
		return -1;

	if (nla_put_u8(skb, NFTA_BCMMARK_MATCH_OP, priv->match_op))
		return -1;

	if (nla_put_u64_64bit(skb, NFTA_BCMMARK_MARK, priv->mark, NFTA_BCMMARK_UNSPEC))
		return -1;

	if (nla_put_u64_64bit(skb, NFTA_BCMMARK_MASK, priv->mask, NFTA_BCMMARK_UNSPEC))
		return -1;

	if (nla_put_u8(skb, NFTA_BCMMARK_SET_OP, priv->set_op))
		return -1;

	if (nla_put_u64_64bit(skb, NFTA_BCMMARK_SET_MARK, priv->set_mark, NFTA_BCMMARK_UNSPEC))
		return -1;

	if (nla_put_u64_64bit(skb, NFTA_BCMMARK_SET_MASK, priv->set_mask, NFTA_BCMMARK_UNSPEC))
		return -1;

	/* Only dump range fields if range is used */
	if (priv->is_range) {
		if (nla_put_u64_64bit(skb, NFTA_BCMMARK_MARK_FROM, priv->mark_from, NFTA_BCMMARK_UNSPEC))
			return -1;

		if (nla_put_u64_64bit(skb, NFTA_BCMMARK_MARK_TO, priv->mark_to, NFTA_BCMMARK_UNSPEC))
			return -1;

		if (nla_put_u8(skb, NFTA_BCMMARK_IS_RANGE, priv->is_range))
			return -1;
	}

	/* Only dump second set operation if present */
	if (priv->set_op2 != 0) {
		if (nla_put_u8(skb, NFTA_BCMMARK_SET_OP2, priv->set_op2))
			return -1;

		if (nla_put_u64_64bit(skb, NFTA_BCMMARK_SET_MASK2, priv->set_mask2, NFTA_BCMMARK_UNSPEC))
			return -1;
	}

	/* Only dump second match operation if present */
	if (priv->match_op2 != 0) {
		if (nla_put_u8(skb, NFTA_BCMMARK_MATCH_OP2, priv->match_op2))
			return -1;

		if (nla_put_u64_64bit(skb, NFTA_BCMMARK_MATCH_MASK2, priv->match_mask2, NFTA_BCMMARK_UNSPEC))
			return -1;
	}

	DEBUG_BCMMARK("invert=%u, match_op=%u, match_op2=%u, mark=0x%llx, mask=0x%llx, is_range=%u, set_op=%u, set_op2=%u.\n",
	               priv->invert, priv->match_op, priv->match_op2, priv->mark, priv->mask, priv->is_range, priv->set_op, priv->set_op2);

	return 0;
}

static struct nft_expr_type nft_bcmmark_type;
static const struct nft_expr_ops nft_bcmmark_op = {
	.eval    = nft_bcmmark_eval,
	.size    = NFT_EXPR_SIZE(sizeof(struct nft_bcmmark)),
	.init    = nft_bcmmark_init,
	.dump    = nft_bcmmark_dump,
	.type    = &nft_bcmmark_type,
};

static struct nft_expr_type nft_bcmmark_type __read_mostly =  {
	.ops = &nft_bcmmark_op,
	.name = "bcmmark",
	.owner = THIS_MODULE,
	.policy = nft_bcmmark_policy,
	.maxattr = NFTA_BCMMARK_MAX,
};

static int __init nft_bcmmark_module_init(void)
{       
	return nft_register_expr(&nft_bcmmark_type);
}

static void __exit nft_bcmmark_module_exit(void)
{
	nft_unregister_expr(&nft_bcmmark_type);
}

module_init(nft_bcmmark_module_init);
module_exit(nft_bcmmark_module_exit);

