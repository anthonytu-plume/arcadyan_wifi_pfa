/*
 * FCBS core module impl
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: fcbs.c 877957 2026-08-25 16:03:57Z $
 */

#ifdef DONGLEBUILD

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <siutils.h>
#include <d11.h>
#include <hndd11.h>
#include <fcbs.h>
#include <fcbsutils.h>
#include <osl.h>

/* prints */
#define FCBS_DBG_BMDUMP 0

#define FCBS_DYN_SEQ	{FCBS_BLK_DYNAMIC, {NULL}}
#define FCBS_ROM_SEQ(n)	{FCBS_BLK_ROM, {n}}

#define FCBS_DS0_BLK(block, halt_on_err, core) \
		{block, ARRAYSIZE(block), NULL, halt_on_err, FCBS_DS0, core}
#define FCBS_DS1_BLK(block, halt_on_err, core) \
		{block, ARRAYSIZE(block), NULL, halt_on_err, FCBS_DS1, core}

#define FCBS_CMD_PTR_LSB_SZ		16
#define FCBS_CMD_PTR_LSB_MASK		0xFFFF
#define FCBS_CMD_PTR_MSB_SHIFT		0
#define FCBS_CMD_PTR_MSB_MASK		0x7

#define FCBS_DAT_PTR_LSB_SZ		16
#define FCBS_DAT_PTR_LSB_MASK		0xFFFF
#define FCBS_DAT_PTR_MSB_SHIFT		3
#define FCBS_DAT_PTR_MSB_MASK		0x7

#define FCBS_CTRL_HALTONERR_SHIFT	14
#define FCBS_CTRL_HALTONERR_MASK	0x1

#define FCBS_CTRL_PHYBACKTOBACKEN_SHIFT	11
#define FCBS_CTRL_PHYBACKTOBACKEN_MASK	0x1

#define FCBS_MAX_WAIT_TIME		100
#define	FCBS_CTRL_STATUS_MAGIC		0xABBA
#define FCBS_ACT_CMPL_TIME_MAGIC	0xCDDC

/* Enabling the FCBS sequnces */
#define	FCBS_DS1_MAC_INIT_BLOCK_ENABLE	1
#define	FCBS_DS1_PHY_RADIO_BLOCK_ENABLE	1
#define	FCBS_DS1_RADIO_PD_BLOCK_ENABLE	1
#define	FCBS_DS1_EXIT_BLOCK_ENABLE	1
#define	FCBS_DS0_RADIO_PU_BLOCK_ENABLE	1
#define FCBS_DS0_RADIO_PD_BLOCK_ENABLE	1

#define HALTONERR	1
#define NO_HALTONERR	0

typedef enum fcbs_cores {
	FCBS_MAIN_CORE,
	FCBS_AUXI_CORE,
	MAX_FCBS_CORES
} fcbs_cores_t;

typedef enum fcbs_blk_type {
	FCBS_BLK_DYNAMIC,	/* 0 */
	FCBS_BLK_ROM	/* 1 */
} fcbs_blk_type_t;

typedef struct fcbs_block {
	fcbs_blk_type_t type;
	union {
		int rom_seq_num;
		fcbs_input_data_t *fid;
	} data;
} fcbs_seq_t;

typedef struct fcbs_block_info {
	fcbs_seq_t *seq;
	int blk_sz;
	int blk_addr;
	uint8 halt_on_err;
	uint8 ds_inx;
	uint8 core;
} fcbs_blk_info_t;

typedef struct fcbs_shmdefs {
	const shmdefs_t *shmdefs;
} fcbs_shmdefs_t;

/* private data */
struct fcbs_info {
	osl_t        *osh;	/* OS handle */
	si_t         *sih;	/* SB handle */
	d11regs_info_t *reginfo;	/* d11 regs  */

	uint32       cmdptr_curr_offset[FCBS_DS_MAX];
	uint32       datptr_curr_offset[FCBS_DS_MAX];

	uint32       bm_usage;
	uint8 core;
};

/* M_FCBS_DS0_RADIO_PU_BLOCK for D11 core 0 */
static fcbs_seq_t fcbs_ds0_radio_pu_blk_core0[] = {
#if FCBS_DS0_RADIO_PU_BLOCK_ENABLE
	FCBS_DYN_SEQ,	/* 0 Minipmu PU */
	FCBS_DYN_SEQ,	/* 1 PLL, LOGEN PU and VCO Cal */
	FCBS_DYN_SEQ	/* 2 Chan tune */
#endif /* */
};

/* M_FCBS_DS0_RADIO_PD_BLOCK for D11 core 0 */
static fcbs_seq_t fcbs_ds0_radio_pd_blk_core0[] = {
#if FCBS_DS0_RADIO_PD_BLOCK_ENABLE
#ifdef USE_FCBS_ROM
	FCBS_ROM_SEQ(PWR_DN_RADIO)
#else
	FCBS_DYN_SEQ  /* 0 Radio PD */
#endif /* USE_FCBS_ROM */
#endif /* FCBS_DS0_RADIO_PD_BLOCK_ENABLE */
};

/* M_FCBS_DS0_RADIO_PU_BLOCK for D11 core 1 */
static fcbs_seq_t fcbs_ds0_radio_pu_blk_core1[] = {
#if FCBS_DS0_RADIO_PU_BLOCK_ENABLE
	FCBS_DYN_SEQ,	/* 0 Minipmu PU */
	FCBS_DYN_SEQ,	/* 1 PLL, LOGEN PU and VCO Cal */
	FCBS_DYN_SEQ	/* 2 Chan tune */
#endif /* */
};

/* M_FCBS_DS0_RADIO_PD_BLOCK for D11 core 1 */
static fcbs_seq_t fcbs_ds0_radio_pd_blk_core1[] = {
#if FCBS_DS0_RADIO_PD_BLOCK_ENABLE
#ifdef USE_FCBS_ROM
	FCBS_ROM_SEQ(PWR_DN_RADIO)
#else
	FCBS_DYN_SEQ,			/* Radio PD Dynamic sequence 0 */
#endif /* USE_FCBS_ROM */
#endif /* FCBS_DS0_RADIO_PD_BLOCK_ENABLE */
};

enum {
	FCBS_DS0_BLK_RADIO_PD_CORE0 = 0,
	FCBS_DS0_BLK_RADIO_PU_CORE0 = 1,
	FCBS_DS0_BLK_RADIO_PD_CORE1 = 2,
	FCBS_DS0_BLK_RADIO_PU_CORE1 = 3
};

static fcbs_blk_info_t _blocks[] = {
	FCBS_DS0_BLK(fcbs_ds0_radio_pd_blk_core0, HALTONERR, FCBS_MAIN_CORE),
	FCBS_DS0_BLK(fcbs_ds0_radio_pu_blk_core0, HALTONERR, FCBS_MAIN_CORE),
	FCBS_DS0_BLK(fcbs_ds0_radio_pd_blk_core1, HALTONERR, FCBS_AUXI_CORE),
	FCBS_DS0_BLK(fcbs_ds0_radio_pu_blk_core1, HALTONERR, FCBS_AUXI_CORE),
};

/* === Chip spedicific data: For Chip:43012 Rev: A0 [END] === */
static fcbs_blk_info_t*
BCMRAMFN(get_fcbs_blocks)(uint *size)
{
	*size = ARRAYSIZE(_blocks);
	return _blocks;
}

#ifdef USE_FCBS_ROM
static uchar*
BCMRAMFN(get_fcbs_metadata)(void)
{
	return fcbs_metadata;
}

static uchar*
BCMRAMFN(get_fcbs_ram_data)(void)
{
	return fcbs_ram_data;
}

#endif /* USE_FCBS_ROM */

#ifdef USE_FCBS_ROM
/*
 * FCBS ROM start address = BM base address + BM size
 * FCBS ROM start address = 0xE8400000 + 96K
 */
#define FCBS_ROM_BASE (0xE8400000 + 96 * 1024)

#define ROMSEQ(offset) ((FCBS_ROM_BASE + offset) >> 2)

int
fcbs_reset_cmd_dat_ptrs(void* ctx, int ds_inx, uint32 cmd_ptr, uint32 data_ptr)
{
	fcbs_info_t *fi = (fcbs_info_t *)ctx;
	int err = BCME_OK;

	if ((ds_inx >= FCBS_DS_MAX) || ((fi == NULL) || (fi->core >= MAX_FCBS_CORES))) {
		FCBS_ERR(("%s: Wrong DS index! %d\n", __FUNCTION__, ds_inx));
		err = BCME_BADOPTION;
	} else {
		fi->cmdptr_curr_offset[ds_inx] = cmd_ptr;
		fi->datptr_curr_offset[ds_inx] = data_ptr;
	}

	fi->bm_usage = 0;
	return err;
}

/* attach & detach */
fcbs_info_t *
BCMATTACHFN(fcbs_attach)(osl_t *osh, si_t *sih, d11regs_t *regs, uint8 core)
{
	fcbs_info_t *fi;
	uint32 ds0_cmdptr_base[MAX_FCBS_CORES] =
		{FCBS_DS0_BM_CMDPTR_BASE_CORE0, FCBS_DS0_BM_CMDPTR_BASE_CORE1};
	uint32 ds0_datptr_base[MAX_FCBS_CORES] =
		{FCBS_DS0_BM_DATPTR_BASE_CORE0, FCBS_DS0_BM_DATPTR_BASE_CORE1};

	if ((fi = MALLOCZ(osh, sizeof(fcbs_info_t) + sizeof(d11regs_info_t))) == NULL) {
		FCBS_ERR(("%s: out of memory, malloced %d bytes\n",
			__FUNCTION__, MALLOCED(osh)));
		goto fail;
	}
	fi->osh = osh;
	fi->sih = sih;
	fi->core = core;
	fi->reginfo = (d11regs_info_t *)(fi + 1);

	if (BCME_OK != hndd11_get_reginfo(sih, fi->reginfo, 0)) {
		goto fail;
	}

	/* reset cmd and dat ptr offsets */
	if ((BCME_OK != fcbs_reset_cmd_dat_ptrs(fi, FCBS_DS0, ds0_cmdptr_base[fi->core],
		ds0_datptr_base[fi->core]))) {
		FCBS_ERR(("%s: Failed to reset FCBS cmd/data ptrs\n", __FUNCTION__));
		goto fail;
	}

	return fi;
fail:
	fcbs_detach(fi);
	return NULL;
}

void
BCMATTACHFN(fcbs_detach)(fcbs_info_t *fi)
{
	if (fi) {
		MFREE(fi->osh, fi, sizeof(fcbs_info_t));
	}
}

static uint32
fcbs_get_tuple_size(fcbs_tuples_t *ft[], int num_tuples, fcbs_tpl_type_t tpl_type)
{
	int i = 0, sz = 0;

	for (i = 0; i < num_tuples; i++) {
		if (tpl_type == CMD_TUPLE)
			sz += ft[i]->cmd_size;
		else
			sz += ft[i]->dat_size;
	}

	/* Head room for appending NULL cmd */
	if (tpl_type == CMD_TUPLE)
		sz += 1;

	/* return size as uint32 type */
	return ((sz >> 1) + (sz % 2));
}

static void
fcbs_fill_buffer(fcbs_tuples_t *ft[], int num_tuples, bool select, uint32 *buf)
{
	int i = 0, len = 0;
	uint16 *ptr = NULL;

	for (i = 0; i < num_tuples; i++) {
		if (select == CMD_TUPLE) {
			len = ft[i]->cmd_size;
			ptr = ft[i]->cmd_ptr;
		} else {
			len = ft[i]->dat_size;
			ptr = ft[i]->dat_ptr;
		}

		memcpy(buf, ptr, len * FCBS_TUPLE_NUM_BYTES);
		buf = (uint32 *)(((uint8 *)buf) + len * FCBS_TUPLE_NUM_BYTES);
	}

	/* Stage Ends: append NULL command */
	if (select == CMD_TUPLE) {
		*((uint16 *) buf) = FCBS_NULL;
	}
}

static void
fcbs_transfer_tuples(fcbs_info_t *fi, fcbs_tuples_t *ft[], int num_tuples, int ds_inx)
{
	uint32 sz = 0, dump_addr = 0;
	uint32 *buf = NULL;

	FCBS_DBG(("---- %s ----\n", __FUNCTION__));

	/* transfer cmd tuples to bm */
	sz = fcbs_get_tuple_size(ft, num_tuples, CMD_TUPLE);
	buf = (uint32 *)MALLOCZ(fi->osh, sizeof(uint32) * sz);
	if (!buf) {
		FCBS_ERR(("(cmd) Mem alloc failed\n"));
		goto exit;
	}

	fcbs_fill_buffer(ft, num_tuples, CMD_TUPLE, buf);
	dump_addr = fi->cmdptr_curr_offset[ds_inx];
	fi->cmdptr_curr_offset[ds_inx] = hndd11_bm_write(fi->osh, fi->reginfo,
			fi->cmdptr_curr_offset[ds_inx], sz, buf);

	FCBS_DBG((" CMD tuple size : %d bytes\n", sz * 4));
	fi->bm_usage += sz;
	hndd11_bm_dump(fi->osh, fi->reginfo, dump_addr, sz);

	MFREE(fi->osh, buf, sizeof(uint32) * sz); buf = NULL;

	/* transfer data tuples to bm */
	sz = fcbs_get_tuple_size(ft, num_tuples, DAT_TUPLE);
	buf = (uint32 *)MALLOCZ(fi->osh, sizeof(uint32) * sz);
	if (!buf) {
		FCBS_ERR(("(dat) Mem alloc failed\n"));
		goto exit;
	}

	fcbs_fill_buffer(ft, num_tuples, DAT_TUPLE, buf);
	dump_addr = fi->datptr_curr_offset[ds_inx];
	fi->datptr_curr_offset[ds_inx] = hndd11_bm_write(fi->osh, fi->reginfo,
			fi->datptr_curr_offset[ds_inx],	sz, buf);

	FCBS_DBG(("DATA tuple size : %d bytes\n", sz * 4));
	fi->bm_usage += sz;
	hndd11_bm_dump(fi->osh, fi->reginfo, dump_addr, sz);

	MFREE(fi->osh, buf, sizeof(uint32) * sz); buf = NULL;

	FCBS_DBG(("Total BM used %d bytes\n", fi->bm_usage * 4));

exit:
	return;

}

fcbs_out_t
fcbs_populate(fcbs_info_t* fi, fcbs_input_data_t *input, int num_tuples, int ds_inx)
{
	int i = 0;

	fcbs_out_t ret = {0, 0};
	fcbs_tuples_t **tuple;
	fcbs_tuples_t **ft = NULL;

	tuple = (fcbs_tuples_t **)MALLOCZ(fi->osh, sizeof(fcbs_tuples_t *) * num_tuples);
	if (!tuple) {
		FCBS_ERR(("%s: Failed to allocate memory for tuples\n", __func__));
		goto exit;
	}

	for (i = 0; i < num_tuples; i++, input++) {
		if (input->flags & FCBS_DATA_TUPLE) {
			tuple[i] = ((fcbs_tuples_t *)(input->data));
		} else {
			tuple[i] = fcbs_create_tuples(fi->osh, input);
		}
		fcbs_print_tuples(tuple[i]);
	}

	ft = tuple;

	if (!IS_WORD_ALIGN(fi->cmdptr_curr_offset[ds_inx])) {
		WORD_ALIGN(fi->cmdptr_curr_offset[ds_inx]);
	}

	if (!IS_WORD_ALIGN(fi->datptr_curr_offset[ds_inx])) {
		WORD_ALIGN(fi->datptr_curr_offset[ds_inx]);
	}

	/* start addresses of cmd and data tuples in BM */
	ret.cmd_start = fi->cmdptr_curr_offset[ds_inx] >> 2;
	ret.dat_start = fi->datptr_curr_offset[ds_inx] >> 2;

	fcbs_transfer_tuples(fi, ft, num_tuples, ds_inx);

	for (i = 0; i < num_tuples; i++)
		fcbs_free_tuples(fi->osh, tuple[i]);

	MFREE(fi->osh, tuple, sizeof(fcbs_tuples_t *) * num_tuples);

	FCBS_DBG(("%s: cmd_start = 0x%08x(0x%08x) data_start = 0x%08x(0x%08x)\n\n",
		__FUNCTION__, ret.cmd_start, ret.cmd_start << 2,
		ret.dat_start, ret.dat_start << 2));

exit:
	return ret;
}

#endif /* DONGLEBUILD */
