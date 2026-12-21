// SPDX-License-Identifier: GPL-2.0+
/*
 *  Copyright 2019 Broadcom Ltd.
 */

#include <linux/errno.h>
#include <string.h>
#include <asm/io.h>
#include "rdd_data_structures.h"

typedef char bdmf_boolean;

#define SBPM_INIT_OFFSET		    (SBPM_MAX_BUFFER_NUMBER)
#define SBPM_MAX_NUM_OF_BNS		    (SBPM_MAX_BUFFER_NUMBER + 1)

#define MIN(a, b) ((a) >= (b) ? (b) : (a))

#define SBPM_BUF_SIZE 128
#define SBPM_MAX_NUM_OF_ITERS 1000
#define HEADROOM_SIZE 18

#define SBPM_REGS_BN_ALLOC_RPLY_REG_OFFSET 0x00000008
#define SBPM_REGS_BN_FREE_WITHOUT_CONTXT_REG_OFFSET 0x00000038
#define SBPM_REGS_BN_CONNECT_RPLY_REG_OFFSET 0x00000020
#define SBPM_REGS_BN_ALLOC_REG_OFFSET 0x00000004
#define SBPM_REGS_BN_CONNECT_REG_OFFSET 0x0000001c
#define SBPM_INVALID_BUFFER_NUMBER 16383

/* SBPM type enum - used by all GENs for common interface */
typedef enum {
	SBPM_TYPE_INGRESS = 0,
	SBPM_TYPE_EGRESS = 1
} sbpm_type_e;

#if defined(GEN100)
/* GEN100: Support both ingress and egress SBPM with separate base addresses */
static inline uintptr_t _sbpm_get_base_addr(sbpm_type_e sbpm_type)
{
	return (sbpm_type == SBPM_TYPE_INGRESS) ? INGRESS_SBPM_ADDRS : EGRESS_SBPM_ADDRS;
}

static inline uintptr_t _psram_get_base_addr(sbpm_type_e sbpm_type)
{
	return (sbpm_type == SBPM_TYPE_INGRESS) ? PSRAM_INGRESS_MEM_ADDRS : PSRAM_EGRESS_MEM_ADDRS;
}
#else
/* Old GENs: sbpm_type parameter is ignored, always use single SBPM_ADDRS */
static inline uintptr_t _sbpm_get_base_addr(sbpm_type_e sbpm_type)
{
	(void)sbpm_type; /* unused */
	return SBPM_ADDRS;
}

static inline uintptr_t _psram_get_base_addr(sbpm_type_e sbpm_type)
{
	(void)sbpm_type; /* unused */
	return PSRAM_MEM_ADDRS;
}
#endif

static void _ag_drv_sbpm_regs_get_next_set(u16 bn)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(SBPM_TYPE_INGRESS);

	writel(bn << 0, sbpm_base + 0x00000024);
}

static void _ag_drv_sbpm_regs_bn_alloc_set(sbpm_type_e sbpm_type, u8 sa)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
#if !defined(GEN100)
	writel(sa << 14, sbpm_base + SBPM_REGS_BN_ALLOC_REG_OFFSET);
#else
	/* GEN100: simplified alloc - just write 1 to trigger allocation */
	(void)sa; /* unused in GEN100 */
	writel(1, sbpm_base + SBPM_REGS_BN_ALLOC_REG_OFFSET);
#endif
}

static void _ag_drv_sbpm_regs_bn_connect_set(sbpm_type_e sbpm_type, u16 bn,
					     bdmf_boolean ack_req, bdmf_boolean wr_req, u16 pointed_bn)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
#if !defined(GEN100)
	/* Old GENs: bn[13:0], ack_req[14], wr_req[15], pointed_bn[29:16] */
	writel(bn << 0 | ack_req << 14 | wr_req << 15 | pointed_bn << 16,
	       sbpm_base + SBPM_REGS_BN_CONNECT_REG_OFFSET);
#else
	/* GEN100/CRDP: bn[13:0], ack_req[14], pointed_bn[29:16] - NO wr_req field */
	(void)wr_req; /* unused in GEN100 */
	writel(bn << 0 | ack_req << 14 | pointed_bn << 16,
	       sbpm_base + SBPM_REGS_BN_CONNECT_REG_OFFSET);
#endif
}

#if !defined(GEN100)
/* Old GENs: free with sa and ack_req parameters */
static void _ag_drv_sbpm_regs_bn_free_without_contxt_set(sbpm_type_e sbpm_type,
							 u16 head_bn, u8 sa, bdmf_boolean ack_req, u8 num_bns)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
	(void)num_bns; /* unused in old GENs */
	writel(head_bn << 0 | sa << 14 | ack_req << 31,
	       sbpm_base + SBPM_REGS_BN_FREE_WITHOUT_CONTXT_REG_OFFSET);
}
#else
/* GEN100: free takes num_bns parameter to support freeing multiple buffers */
static void _ag_drv_sbpm_regs_bn_free_without_contxt_set(sbpm_type_e sbpm_type,
							 u16 head_bn, u8 sa, bdmf_boolean ack_req, u8 num_bns)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
	(void)sa; /* unused in GEN100 */
	(void)ack_req; /* unused in GEN100 */
	/* GEN100: Two-register write for free without context
	 * CRDP uses:
	 *	 reg1 (offset 0x38): plen, sop_offset, calc - set to 0
	 *	 reg2 (offset 0x3C): first_bn (14 bits) and num_packet (7 bits at bit 14)
	 */
	writel(0, sbpm_base + SBPM_REGS_BN_FREE_WITHOUT_CONTXT_REG_OFFSET);
	writel(head_bn << 0 | num_bns << 14, sbpm_base + SBPM_REGS_BN_FREE_WITHOUT_CONTXT_REG_OFFSET + 4);
}
#endif

static void _ag_drv_sbpm_regs_bn_free_without_contxt_rply_get(sbpm_type_e sbpm_type,
							      bdmf_boolean *free_ack, bdmf_boolean *rdy)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
	u32 reg_regs_bn_free_without_contxt_rply =
		readl(sbpm_base + 0x0000003c);

	*free_ack =
		(((reg_regs_bn_free_without_contxt_rply) & 0x00000001) >> 0);
	*rdy = (((reg_regs_bn_free_without_contxt_rply) & 0x80000000) >> 31);
}

static void _ag_drv_sbpm_regs_bn_alloc_rply_get(sbpm_type_e sbpm_type,
						bdmf_boolean *alloc_bn_valid, u16 *alloc_bn, bdmf_boolean *rdy)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
	u32 reg_regs_bn_alloc_rply =
		readl(sbpm_base + SBPM_REGS_BN_ALLOC_RPLY_REG_OFFSET);

#if !defined(GEN100)
	/* Old GENs: alloc_bn_valid at bit 0, alloc_bn at bits 1-14, rdy at bit 31 */
	*alloc_bn_valid = (((reg_regs_bn_alloc_rply) & 0x00000001) >> 0);
	*alloc_bn = (((reg_regs_bn_alloc_rply) & 0x00007ffe) >> 1);
	*rdy = (((reg_regs_bn_alloc_rply) & 0x80000000) >> 31);
#else
	/* GEN100/CRDP: alloc_bn_valid at bit 0, alloc_bn at bits 1-14, busy at bit 30, rdy at bit 31 */
	*alloc_bn_valid = (((reg_regs_bn_alloc_rply) & 0x00000001) >> 0);
	*alloc_bn = (((reg_regs_bn_alloc_rply) & 0x00007FFE) >> 1);
	*rdy = (((reg_regs_bn_alloc_rply) & 0x80000000) >> 31);
#endif
}

static void _ag_drv_sbpm_regs_bn_connect_rply_get(sbpm_type_e sbpm_type,
						  bdmf_boolean *connect_ack, bdmf_boolean *busy, bdmf_boolean *rdy)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(sbpm_type);
	u32 reg_regs_bn_connect_rply =
		readl(sbpm_base + SBPM_REGS_BN_CONNECT_RPLY_REG_OFFSET);

	/* Same for both old GENs and GEN100: connect_ack at bit 0, busy at bit 30, rdy at bit 31 */
	*connect_ack = (((reg_regs_bn_connect_rply) & 0x00000001) >> 0);
	*busy = (((reg_regs_bn_connect_rply) & 0x40000000) >> 30);
	*rdy = (((reg_regs_bn_connect_rply) & 0x80000000) >> 31);
}

#if !defined(GEN100)
/* Old GENs: get_next_rply has bn_null and mcnt_val fields */
struct sbpm_regs_get_next_rply {
	bdmf_boolean bn_valid;
	u16 next_bn;
	bdmf_boolean bn_null;
	u8 mcnt_val;
	bdmf_boolean busy;
	bdmf_boolean rdy;
};

static void _ag_drv_sbpm_regs_get_next_rply_get(struct sbpm_regs_get_next_rply *regs_get_next_rply)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(SBPM_TYPE_INGRESS);
	u32 get_next_rply = readl(sbpm_base + 0x00000028);

	regs_get_next_rply->bn_valid = (((get_next_rply) & 0x00000001) >> 0);
	regs_get_next_rply->bn_null = (((get_next_rply) & 0x00008000) >> 15);
	regs_get_next_rply->next_bn = (((get_next_rply) & 0x00007ffe) >> 1);
	regs_get_next_rply->mcnt_val = (((get_next_rply) & 0x00ff0000) >> 16);
	regs_get_next_rply->busy = (((get_next_rply) & 0x40000000) >> 30);
}
#else
/* GEN100/CRDP: get_next_rply is simplified - NO bn_null or mcnt_val */
struct sbpm_regs_get_next_rply {
	bdmf_boolean bn_valid;
	u16 next_bn;
	bdmf_boolean busy;
	bdmf_boolean rdy;
};

static void _ag_drv_sbpm_regs_get_next_rply_get(struct sbpm_regs_get_next_rply *regs_get_next_rply)
{
	uintptr_t sbpm_base = _sbpm_get_base_addr(SBPM_TYPE_INGRESS);
	u32 get_next_rply = readl(sbpm_base + 0x00000028);

	/* GEN100: bn_valid at bit 0, next_bn at bits 1-14, busy at bit 30, rdy at bit 31 */
	regs_get_next_rply->bn_valid = (((get_next_rply) & 0x00000001) >> 0);
	regs_get_next_rply->next_bn = (((get_next_rply) & 0x00007FFE) >> 1);
	regs_get_next_rply->busy = (((get_next_rply) & 0x40000000) >> 30);
	regs_get_next_rply->rdy = (((get_next_rply) & 0x80000000) >> 31);
}
#endif

/* Internal function: free list with all parameters */
static int _drv_sbpm_free_list(sbpm_type_e sbpm_type, u16 head_bn, u8 num_bns)
{
	int num_of_iters;
	bdmf_boolean free_ack;
	bdmf_boolean rdy;

	_ag_drv_sbpm_regs_bn_free_without_contxt_set(sbpm_type, head_bn,
						     SBPM_FREE_SA, 1, num_bns);
	for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS;
	     num_of_iters++) {
		_ag_drv_sbpm_regs_bn_free_without_contxt_rply_get(sbpm_type,
								  &free_ack, &rdy);
		if (rdy)
			break;
	}

	if (free_ack == 0) {
		printf("Failed to release bn =%d free_ack=0\n", head_bn);
		return -EFAULT;
	}

	if (num_of_iters == SBPM_MAX_NUM_OF_ITERS) {
		printf("Failed to release bn=%d max_iter\n", head_bn);
		return -EFAULT;
	}

	return 0;
}

/* Public API: free list with sbpm_type parameter */
int drv_sbpm_free_list(sbpm_type_e sbpm_type, u16 head_bn)
{
	return _drv_sbpm_free_list(sbpm_type, head_bn, 1);
}

#if defined(GEN100)
/* GEN100: Free list with specific number of buffers */
int drv_sbpm_free_list_num_bns(sbpm_type_e sbpm_type, u16 head_bn, u8 num_bns)
{
	return _drv_sbpm_free_list(sbpm_type, head_bn, num_bns);
}
#endif

static void drv_sbpm_copy_buf_to_bn(sbpm_type_e sbpm_type, u16 bn,
				    u32 headroom, u8 *data, u32 size)
{
	uintptr_t psram_base = _psram_get_base_addr(sbpm_type);
	void *foo = (void *)(unsigned long)(psram_base + bn * SBPM_BUF_SIZE);

	memcpy(foo + headroom, data, MIN(size, SBPM_BUF_SIZE - headroom));
}

static int drv_sbpm_alloc_single(sbpm_type_e sbpm_type, u32 size,
				 u32 headroom, u8 *data, u16 *bn)
{
	int rc, num_of_iters;
	bdmf_boolean alloc_bn_valid;
	u16 alloc_bn;
	bdmf_boolean rdy;

	_ag_drv_sbpm_regs_bn_alloc_set(sbpm_type, SBPM_ALLOC_SA);

	for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS;
	     num_of_iters++) {
		_ag_drv_sbpm_regs_bn_alloc_rply_get(sbpm_type, &alloc_bn_valid,
						    &alloc_bn, &rdy);
		if (rdy && alloc_bn_valid)
			break;
	}

	if (num_of_iters == SBPM_MAX_NUM_OF_ITERS) {
		printf("%s: alloc single\n", __func__);
		rc = -EFAULT;
		goto error;
	}

	drv_sbpm_copy_buf_to_bn(sbpm_type, alloc_bn, headroom, data, size);
	*bn = alloc_bn;
	return 0;

error:
	*bn = SBPM_INVALID_BUFFER_NUMBER;
	return rc;
}

static int drv_sbpm_connect_single(sbpm_type_e sbpm_type, u16 bn,
				   u16 next_bn)
{
	int num_of_iters;
	bdmf_boolean connect_ack, busy, rdy;

	_ag_drv_sbpm_regs_bn_connect_set(sbpm_type, bn, 1, 0, next_bn);
	for (num_of_iters = 0; num_of_iters < SBPM_MAX_NUM_OF_ITERS;
	     num_of_iters++) {
		_ag_drv_sbpm_regs_bn_connect_rply_get(sbpm_type, &connect_ack,
						      &busy, &rdy);
		if (rdy && connect_ack)
			break;
	}

	if (num_of_iters == SBPM_MAX_NUM_OF_ITERS)
		return -EFAULT;

	return 0;
}

int drv_sbpm_alloc_list(sbpm_type_e sbpm_type, u32 size, u32 headroom,
			u8 *data, u16 *bn0, u16 *bn1, u8 *bns_num)
{
	u16 head_bn = SBPM_INVALID_BUFFER_NUMBER, new_bn, curr_bn;
	int rc, _size, sbpm_buf_size_wo_headroom;
	u8 _bns_num = 1;

	_size = (int)size;
	sbpm_buf_size_wo_headroom = SBPM_BUF_SIZE - headroom;

	/* Allocate first; then in loop, copy and allocate next as long as
	 * needed. */
	rc = drv_sbpm_alloc_single(sbpm_type, _size, headroom, data, &head_bn);
	if (rc)
		goto error;

	if (_size <= sbpm_buf_size_wo_headroom) {
		/* We are done, short packet */
		new_bn = head_bn; /* Last BN = head BN */
		goto exit;
	}

	_size -= sbpm_buf_size_wo_headroom;
	data += sbpm_buf_size_wo_headroom;
	curr_bn = head_bn;
	for (; _size > 0; _size -= SBPM_BUF_SIZE, data += SBPM_BUF_SIZE,
	     curr_bn = new_bn) {
		rc = drv_sbpm_alloc_single(sbpm_type, _size, 0, data, &new_bn);
		if (rc)
			goto error;

		rc = drv_sbpm_connect_single(sbpm_type, curr_bn, new_bn);
		if (rc) {
#if defined(GEN100)
			drv_sbpm_free_list_num_bns(sbpm_type, new_bn, 1);
#else
			drv_sbpm_free_list(sbpm_type, new_bn);
#endif
			goto error;
		}

		_bns_num++;
	}

exit:
	if (bn0)
		*bn0 = head_bn;
	if (bn1)
		*bn1 = new_bn;
	if (bns_num)
		*bns_num = _bns_num;

	return 0;

error:
	if (head_bn != SBPM_INVALID_BUFFER_NUMBER) {
#if defined(GEN100)
		drv_sbpm_free_list_num_bns(sbpm_type, head_bn, _bns_num);
#else
		drv_sbpm_free_list(sbpm_type, head_bn);
#endif
	}

	if (bn0)
		*bn0 = SBPM_INVALID_BUFFER_NUMBER;
	if (bn1)
		*bn1 = SBPM_INVALID_BUFFER_NUMBER;
	if (bns_num)
		*bns_num = 0;

	return rc;
}

u16 drv_sbpm_get_next_bn(int16_t bn)
{
	int rc = 0;
	struct sbpm_regs_get_next_rply next_rply = {};
	u32 next_bn = SBPM_INVALID_BUFFER_NUMBER;

	_ag_drv_sbpm_regs_get_next_set(bn);
	while (1) {
		_ag_drv_sbpm_regs_get_next_rply_get(&next_rply);
		if (!next_rply.busy)
			break;
	}

	if (rc)
		return SBPM_INVALID_BUFFER_NUMBER;

#if !defined(GEN100)
	/* Old GENs: check bn_null field */
	if (next_rply.bn_valid) {
		if (!next_rply.bn_null)
			next_bn = next_rply.next_bn;
	} else {
		printf(" ### BN_NULL (0x%x)\n", next_rply.next_bn);
	}

	if (next_rply.mcnt_val != 0)
		printf("bn: %d, mcast value: %d\n", bn, next_rply.mcnt_val);
#else
	/* GEN100: simplified - just check bn_valid */
	if (next_rply.bn_valid)
		next_bn = next_rply.next_bn;
#endif

	return next_bn;
}

static void _drv_sbpm_copy_single(int bn, u8 **data, int skip)
{
	uintptr_t psram_base = _psram_get_base_addr(SBPM_TYPE_INGRESS);
	void *foo = (void *)(unsigned long)(psram_base + bn * SBPM_BUF_SIZE);

	memcpy(*data, foo + skip, SBPM_BUF_SIZE - skip);
	*data += SBPM_BUF_SIZE - skip;
}

/* this funnction copy list of sbpm to buffer */
int drv_sbpm_copy_list(u16 bn, u8 *dest_buffer)
{
	u16 next_bn;
	int i;

	_drv_sbpm_copy_single(bn, &dest_buffer, HEADROOM_SIZE);

	for (i = 0; i < SBPM_MAX_NUM_OF_BNS; i++) {
		next_bn = drv_sbpm_get_next_bn(bn);
		if (next_bn == SBPM_INVALID_BUFFER_NUMBER)
			break;

		bn = next_bn;
		_drv_sbpm_copy_single(bn, &dest_buffer, 0);
	}

	if (i == SBPM_MAX_NUM_OF_BNS) {
		printf("===== BAD LIST ALLOCATED, STOP SCANNING...., original bn is %d\n",
		       bn);
		return -EFAULT;
	}

	return 0;
}
