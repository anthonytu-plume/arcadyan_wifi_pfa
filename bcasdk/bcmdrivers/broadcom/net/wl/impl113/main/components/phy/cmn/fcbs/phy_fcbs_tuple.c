/*
 * FCBS Tuple Generation Module Implementation
 *
 * This module provides functionality to generate FCBS command and data tuples
 * from phy_delta_reg_entry structures for hardware-accelerated register writes.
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
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_utils_reg.h>
#include <phy_fcbs_tuple.h>
#include <phy_fake_reg.h>
#include <wlc_phy_shim.h>
#include <d11.h>
#ifdef DONGLEBUILD
#include <hndbme.h>
#include <osl.h>
#ifdef SW_PAGING
#include <swpaging.h>
#endif
#endif /* DONGLEBUILD */

/* Local constants */
#define FCBS_TUPLE_DEFAULT_CMD_CAPACITY     4096
#define FCBS_TUPLE_DEFAULT_DATA_CAPACITY    4096
#define FCBS_TUPLE_GROWTH_FACTOR            2

/* FCBS Buffer Memory base address and offsets
 * fcbs_bmc_strtaddr = sc_bm_bufs * bmcbufsz
 * Typical values: sc_bm_bufs=64, bmcbufsz=512 => 0x8000
 * This matches TCL: set def(fcbs_bmc_strtaddr) [expr $def(sc_bm_bufs) * $bmcbufsz]
 */
/* Base address for FCBS in template RAM */
#define FCBS_BM_BASE_ADDR                   0x0000
/* AXI slave base for Buffer Memory (Template RAM) */
#define AXISL_BM_BASE                       0x00C00000
#define FCBS_BM_CMD_PTR_START_OFFSET        0x55800
#define FCBS_BM_DATA_PTR_START_OFFSET       0x57800

/* FCBS Ucode Register Addresses (Shared Memory)
 * Base: 0x6F0
 * These registers are used when use_host=FALSE (ucode mode)
 */
#define FCBS_UCODE_CMD_PTR_L                0x6F0   /* StrtCmdPtrIHR_L: Command ptr [15:0] */
#define FCBS_UCODE_CMD_PTR_H                0x6F1   /* StrtCmdPtrIHR_H: Command ptr MSB [3:0] */
#define FCBS_UCODE_DATA_PTR_L               0x6F2   /* StrtDataPtrIHR_L: Data ptr [15:0] */
#define FCBS_UCODE_DATA_PTR_H               0x6F3   /* StrtDataPtrIHR_H: Data ptr MSB [3:0] */
#define FCBS_UCODE_CTRL_STS_REG             0x6F4   /* UcodeCtrlStsReg: Control/Status */

/* FCBS Ucode Control/Status Register Bit Definitions */
#define FCBS_UCODE_START_BUSY_BIT           (1 << 15)  /* Trigger/Busy bit */
#define FCBS_UCODE_HALT_ON_ERROR_BIT        (1 << 14)  /* Halt on error enable */
#define FCBS_UCODE_PHY_WAIT_EN_BIT          (1 << 13)  /* Force 1 cycle between PHY writes */
#define FCBS_UCODE_BP_BURST_EN_BIT          (1 << 12)  /* BP burst mode enable */
#define FCBS_UCODE_PHY_BURST_EN_BIT         (1 << 11)  /* PHY burst mode enable */
#define FCBS_UCODE_ERROR_TYPE_MASK          0x0700     /* Error type [10:8] */
#define FCBS_UCODE_ERROR_TYPE_SHIFT         8
#define FCBS_UCODE_DISABLE_BP_BURST_BIT     (1 << 7)   /* Disable BP burst */
#define FCBS_UCODE_DELAY_START_END_BIT      (1 << 6)   /* Delay indication (RO) */

/* FCBS Ucode Error Type Codes */
#define FCBS_UCODE_ERROR_SUCCESS            0  /* No error */
#define FCBS_UCODE_ERROR_CMD_TYPE           1  /* Command type error */
#define FCBS_UCODE_ERROR_CMD_PARAM          2  /* Command parameter error */
#define FCBS_UCODE_ERROR_PHY_IHRP           3  /* PHY IHRP error */
#define FCBS_UCODE_ERROR_RADIO_IHRP         4  /* Radio IHRP error */
#define FCBS_UCODE_ERROR_BP_ACCESS          5  /* Backplane access error */

/* Local function prototypes */
static int fcbs_tuple_buf_ensure_capacity(phy_fcbs_tuple_ctx_t *ctx,
	uint32 cmd_needed, uint32 data_needed);
static int fcbs_tuple_add_reg_batch(phy_fcbs_tuple_ctx_t *ctx,
	uint8 type, const uint16 *reg_list, uint32 count);
static uint16 fcbs_tuple_make_cmd_hdr(uint8 type, uint8 length, uint8 cd_size);

/* ============================================================================
 * Context Management Functions
 * ============================================================================
 */

phy_fcbs_tuple_ctx_t*
phy_fcbs_tuple_ctx_create(phy_info_t *pi, uint32 cmd_capacity, uint32 data_capacity)
{
	phy_fcbs_tuple_ctx_t *ctx = NULL;
	phy_fcbs_tuple_buf_t *buf = NULL;

	if (pi == NULL) {
		return NULL;
	}

	/* Use default capacities if not specified */
	if (cmd_capacity == 0) {
		cmd_capacity = FCBS_TUPLE_DEFAULT_CMD_CAPACITY;
	}
	if (data_capacity == 0) {
		data_capacity = FCBS_TUPLE_DEFAULT_DATA_CAPACITY;
	}

	/* Allocate context structure */
	ctx = (phy_fcbs_tuple_ctx_t *)phy_malloc(pi, sizeof(phy_fcbs_tuple_ctx_t));
	if (ctx == NULL) {
		PHY_ERROR(("%s: Failed to allocate context\n", __FUNCTION__));
		return NULL;
	}
	bzero(ctx, sizeof(phy_fcbs_tuple_ctx_t));

	/* Allocate tuple buffer structure */
	buf = (phy_fcbs_tuple_buf_t *)phy_malloc(pi, sizeof(phy_fcbs_tuple_buf_t));
	if (buf == NULL) {
		PHY_ERROR(("%s: Failed to allocate tuple buffer structure\n", __FUNCTION__));
		phy_mfree(pi, ctx, sizeof(phy_fcbs_tuple_ctx_t));
		return NULL;
	}
	bzero(buf, sizeof(phy_fcbs_tuple_buf_t));

	/* Allocate command buffer - use MALLOCZ to keep in sysmem (not DDR/host swap) */
	buf->cmd_buf = (uint16 *)MALLOCZ(pi->sh->osh, cmd_capacity * sizeof(uint16));
	if (buf->cmd_buf == NULL) {
		PHY_ERROR(("%s: Failed to allocate command buffer\n", __FUNCTION__));
		phy_mfree(pi, buf, sizeof(phy_fcbs_tuple_buf_t));
		phy_mfree(pi, ctx, sizeof(phy_fcbs_tuple_ctx_t));
		return NULL;
	}
	buf->cmd_capacity = cmd_capacity;
	buf->cmd_len = 0;

	/* Allocate data buffer - use MALLOCZ to keep in sysmem (not DDR/host swap) */
	buf->data_buf = (uint16 *)MALLOCZ(pi->sh->osh, data_capacity * sizeof(uint16));
	if (buf->data_buf == NULL) {
		PHY_ERROR(("%s: Failed to allocate data buffer\n", __FUNCTION__));
		MFREE(pi->sh->osh, buf->cmd_buf, cmd_capacity * sizeof(uint16));
		phy_mfree(pi, buf, sizeof(phy_fcbs_tuple_buf_t));
		phy_mfree(pi, ctx, sizeof(phy_fcbs_tuple_ctx_t));
		return NULL;
	}
	buf->data_capacity = data_capacity;
	buf->data_len = 0;

	/* Initialize context */
	ctx->pi = pi;
	ctx->tuple_buf = buf;
	ctx->cmd_ptr_offset = FCBS_BM_CMD_PTR_START_OFFSET;
	ctx->data_ptr_offset = FCBS_BM_DATA_PTR_START_OFFSET;
	ctx->auto_null_terminate = TRUE;

	PHY_INFORM(("%s: Created FCBS tuple context (cmd_cap=%d, data_cap=%d)\n",
		__FUNCTION__, cmd_capacity, data_capacity));

	return ctx;
}

void
phy_fcbs_tuple_ctx_destroy(phy_fcbs_tuple_ctx_t *ctx)
{
	phy_info_t *pi;
	phy_fcbs_tuple_buf_t *buf;

	if (ctx == NULL) {
		return;
	}

	pi = ctx->pi;
	buf = ctx->tuple_buf;

	if (buf != NULL) {
		if (buf->cmd_buf != NULL) {
			MFREE(pi->sh->osh, buf->cmd_buf,
				buf->cmd_capacity * sizeof(uint16));
		}
		if (buf->data_buf != NULL) {
			MFREE(pi->sh->osh, buf->data_buf,
				buf->data_capacity * sizeof(uint16));
		}
		phy_mfree(pi, buf, sizeof(phy_fcbs_tuple_buf_t));
	}

	phy_mfree(pi, ctx, sizeof(phy_fcbs_tuple_ctx_t));

	PHY_INFORM(("%s: Destroyed FCBS tuple context\n", __FUNCTION__));
}

void
phy_fcbs_tuple_ctx_reset(phy_fcbs_tuple_ctx_t *ctx)
{
	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return;
	}

	ctx->tuple_buf->cmd_len = 0;
	ctx->tuple_buf->data_len = 0;
	ctx->cmd_ptr_offset = FCBS_BM_CMD_PTR_START_OFFSET;
	ctx->data_ptr_offset = FCBS_BM_DATA_PTR_START_OFFSET;

	PHY_INFORM(("%s: Reset FCBS tuple context\n", __FUNCTION__));
}

/* ============================================================================
 * Tuple Generation from Delta Entries
 * ============================================================================
 */

int
phy_fcbs_tuple_from_delta_entries(phy_fcbs_tuple_ctx_t *ctx,
	const phy_delta_reg_entry_t *entries, uint32 entry_count)
{
	uint32 i, batch_count;
	uint16 *batch_regs = NULL;
	bool curr_is_radio, curr_is_bc;
	bool batch_is_radio, batch_is_bc;
	int ret = BCME_OK;
	uint32 max_batch_size;
	uint32 total_batches = 0;
	uint32 total_delays = 0;
	uint32 start_time, end_time, elapsed_us;

	if (ctx == NULL || entries == NULL || entry_count == 0) {
		return BCME_BADARG;
	}

	start_time = OSL_SYSUPTIME_US();
	PHY_INFORM(("%s: Processing %d delta entries with batching\n", __FUNCTION__, entry_count));

	/* Allocate temporary buffer for batching registers
	 * Each register needs 2 words: address + value
	 * Max batch size is FCBS_MAX_LENGTH (127 registers)
	 */
	max_batch_size = (FCBS_MAX_LENGTH < entry_count) ? FCBS_MAX_LENGTH : entry_count;
	/* Use MALLOCZ to keep batch buffer in sysmem (not DDR/host swap) */
	batch_regs = (uint16 *)MALLOCZ(ctx->pi->sh->osh,
		max_batch_size * 2 * sizeof(uint16));
	if (batch_regs == NULL) {
		PHY_ERROR(("%s: Failed to allocate batch buffer\n", __FUNCTION__));
		return BCME_NOMEM;
	}

	i = 0;
	while (i < entry_count) {
		/* Skip function entry markers and delays - process them individually */
		if (entries[i].is_function_entry) {
			//PHY_INFORM(("%s: Skipping function entry marker at index %d\n",
			//	__FUNCTION__, i));
			i++;
			continue;
		}

		if (entries[i].is_delay) {
			/* Accumulate consecutive delays into a single delay command */
			uint32 total_delay_us = 0;
			uint32 delay_count = 0;
			while (i < entry_count && entries[i].is_delay) {
				total_delay_us += entries[i].write_val;
				delay_count++;
				i++;
			}

			/* Add accumulated delay */
			ret = phy_fcbs_tuple_add_delay(ctx, (uint16)total_delay_us);
			if (ret != BCME_OK) {
				PHY_ERROR(("%s: Failed to add accumulated ", __FUNCTION__));
				PHY_ERROR(("delay at index %d (total=%d us from %d delays)\n",
					i, total_delay_us, delay_count));
				goto cleanup;
			}

			total_delays++;
		if (delay_count > 1) {
			//PHY_INFORM(("%s: Accumulated %d consecutive ",
			//	__FUNCTION__, delay_count));
			//PHY_INFORM(("delays into single %d us delay\n",
			//	total_delay_us));
		}
			continue;
		}

		/* Start a new batch with this entry */
		batch_count = 0;
		batch_is_radio = entries[i].is_radio_reg;
		batch_is_bc = entries[i].is_broadcast;

		/* Collect consecutive registers of the same type into a batch */
		while (i < entry_count && batch_count < FCBS_MAX_LENGTH) {
			curr_is_radio = entries[i].is_radio_reg;
			curr_is_bc = entries[i].is_broadcast;

			/* Check if this entry can be added to the current batch */
			if (entries[i].is_function_entry || entries[i].is_delay ||
			    curr_is_radio != batch_is_radio || curr_is_bc != batch_is_bc) {
				/* Different type - end current batch */
				break;
			}

			/* Add register to batch buffer */
			batch_regs[batch_count * 2] = entries[i].addr;
			batch_regs[batch_count * 2 + 1] = entries[i].write_val;
			batch_count++;
			i++;
		}

		/* Process the batch */
		if (batch_count > 0) {
			if (batch_is_radio) {
				ret = phy_fcbs_tuple_add_radio_regs(ctx, batch_regs,
					batch_count, batch_is_bc);
			} else {
				ret = phy_fcbs_tuple_add_phy_regs(ctx, batch_regs,
					batch_count, batch_is_bc);
			}

			if (ret != BCME_OK) {
				PHY_ERROR(("%s: Failed to add batch (start=%d, count=%d, ret=%d)\n",
					__FUNCTION__, i, batch_count, ret));
				goto cleanup;
			}

			total_batches++;
			//PHY_INFORM(("%s: Batch #%d: %s %s, start=%d, count=%d\n",
			//	__FUNCTION__, total_batches,
			//	batch_is_radio ? "RADIO" : "PHY",
			//	batch_is_bc ? "BC" : "REG",
			//	i, batch_count));
		}
	}

	/* Add NULL terminator if auto-terminate is enabled */
	if (ctx->auto_null_terminate) {
		ret = phy_fcbs_tuple_add_null(ctx);
		if (ret != BCME_OK) {
			PHY_ERROR(("%s: Failed to add NULL terminator (ret=%d)\n",
				__FUNCTION__, ret));
			goto cleanup;
		}
	}

	end_time = OSL_SYSUPTIME_US();
	elapsed_us = end_time - start_time;

	PHY_INFORM(("%s: Processed %d entries into %d reg batches + %d delays (took %d us)\n",
		__FUNCTION__, entry_count, total_batches, total_delays, elapsed_us));
	PHY_INFORM(("%s: Generated %d cmd words, %d data words\n",
		__FUNCTION__, ctx->tuple_buf->cmd_len, ctx->tuple_buf->data_len));

	BCM_REFERENCE(elapsed_us);

cleanup:
	if (batch_regs != NULL) {
		MFREE(ctx->pi->sh->osh, batch_regs, max_batch_size * 2 * sizeof(uint16));
	}

	return ret;
}

int
phy_fcbs_tuple_add_delta_entry(phy_fcbs_tuple_ctx_t *ctx,
	const phy_delta_reg_entry_t *entry)
{
	uint16 reg_pair[2];
	int ret;

	if (ctx == NULL || entry == NULL) {
		return BCME_BADARG;
	}

	/* Skip function entry markers - they're for debugging only */
	if (entry->is_function_entry) {
		PHY_INFORM(("%s: Skipping function entry marker (func_id=%d)\n",
			__FUNCTION__, entry->function_id));
		return BCME_OK;
	}

	/* Handle delay entries */
	if (entry->is_delay) {
		return phy_fcbs_tuple_add_delay(ctx, entry->write_val);
	}

	/* Handle register writes */
	reg_pair[0] = entry->addr;
	reg_pair[1] = entry->write_val;

	if (entry->is_radio_reg) {
		/* Radio register write */
		ret = phy_fcbs_tuple_add_radio_regs(ctx, reg_pair, 1, entry->is_broadcast);
	} else {
		/* PHY register write */
		ret = phy_fcbs_tuple_add_phy_regs(ctx, reg_pair, 1, entry->is_broadcast);
	}

	return ret;
}

/* ============================================================================
 * Individual Tuple Generation Functions
 * ============================================================================
 */

int
phy_fcbs_tuple_add_phy_regs(phy_fcbs_tuple_ctx_t *ctx,
	const uint16 *reg_list, uint32 count, bool is_broadcast)
{
	uint8 type;

	if (ctx == NULL || reg_list == NULL || count == 0) {
		return BCME_BADARG;
	}

	type = is_broadcast ? FCBS_TYPE_PHY_REG_BC : FCBS_TYPE_PHY_REG;

	return fcbs_tuple_add_reg_batch(ctx, type, reg_list, count);
}

int
phy_fcbs_tuple_add_radio_regs(phy_fcbs_tuple_ctx_t *ctx,
	const uint16 *reg_list, uint32 count, bool is_broadcast)
{
	uint8 type;

	if (ctx == NULL || reg_list == NULL || count == 0) {
		return BCME_BADARG;
	}

	type = is_broadcast ? FCBS_TYPE_RADIO_REG_BC : FCBS_TYPE_RADIO_REG;

	return fcbs_tuple_add_reg_batch(ctx, type, reg_list, count);
}

int
phy_fcbs_tuple_add_delay(phy_fcbs_tuple_ctx_t *ctx, uint16 delay_us)
{
	phy_fcbs_tuple_buf_t *buf;
	uint16 delay_val;
	uint16 cmd_hdr;
	int ret;

	if (ctx == NULL) {
		return BCME_BADARG;
	}

	buf = ctx->tuple_buf;

	/* Calculate delay value in FCBS units */
	delay_val = phy_fcbs_tuple_calc_delay_val(delay_us);

	/* Check if delay value fits in bitwidth */
	if (!phy_fcbs_tuple_check_bitwidth(delay_val, FCBS_BITWIDTH_DELAY)) {
		PHY_ERROR(("%s: Delay value %d exceeds max (%d us -> %d units)\n",
			__FUNCTION__, delay_us, delay_val, FCBS_MAX_DELAY));
		return BCME_RANGE;
	}

	/* Ensure buffer capacity */
	ret = fcbs_tuple_buf_ensure_capacity(ctx, 1, 0);
	if (ret != BCME_OK) {
		return ret;
	}

	/* Create command header: delay_val in upper bits, type in lower 4 bits */
	cmd_hdr = (delay_val << 4) | FCBS_TYPE_DELAY;

	/* Add to command buffer */
	buf->cmd_buf[buf->cmd_len++] = cmd_hdr;

	PHY_INFORM(("%s: Added delay %d us (val=%d, hdr=%d)\n",
		__FUNCTION__, delay_us, delay_val, cmd_hdr));

	return BCME_OK;
}

int
phy_fcbs_tuple_add_null(phy_fcbs_tuple_ctx_t *ctx)
{
	phy_fcbs_tuple_buf_t *buf;
	int ret;

	if (ctx == NULL) {
		return BCME_BADARG;
	}

	buf = ctx->tuple_buf;

	/* Ensure buffer capacity */
	ret = fcbs_tuple_buf_ensure_capacity(ctx, 1, 0);
	if (ret != BCME_OK) {
		return ret;
	}

	/* Add NULL command (type=0, all other bits=0) */
	buf->cmd_buf[buf->cmd_len++] = 0x0000;

	PHY_INFORM(("%s: Added NULL terminator\n", __FUNCTION__));

	return BCME_OK;
}

/* ============================================================================
 * Buffer Access Functions
 * ============================================================================
 */

uint16*
phy_fcbs_tuple_get_cmd_buf(const phy_fcbs_tuple_ctx_t *ctx)
{
	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return NULL;
	}
	return ctx->tuple_buf->cmd_buf;
}

uint32
phy_fcbs_tuple_get_cmd_len(const phy_fcbs_tuple_ctx_t *ctx)
{
	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return 0;
	}
	return ctx->tuple_buf->cmd_len;
}

uint16*
phy_fcbs_tuple_get_data_buf(const phy_fcbs_tuple_ctx_t *ctx)
{
	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return NULL;
	}
	return ctx->tuple_buf->data_buf;
}

uint32
phy_fcbs_tuple_get_data_len(const phy_fcbs_tuple_ctx_t *ctx)
{
	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return 0;
	}
	return ctx->tuple_buf->data_len;
}

void
phy_fcbs_tuple_set_offsets(phy_fcbs_tuple_ctx_t *ctx,
	uint32 cmd_ptr_offset, uint32 data_ptr_offset)
{
	if (ctx == NULL) {
		return;
	}
	ctx->cmd_ptr_offset = cmd_ptr_offset;
	ctx->data_ptr_offset = data_ptr_offset;
}

/* ============================================================================
 * Tuple Writing and Execution Functions
 * ============================================================================
 */

int
phy_fcbs_tuple_write_to_bm(phy_fcbs_tuple_ctx_t *ctx)
{
	phy_info_t *pi;
	phy_fcbs_tuple_buf_t *buf;
	uint32 cmd_len_32bit, data_len_32bit;
	uint32 start_time, end_time, elapsed_us;

	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return BCME_BADARG;
	}

	start_time = OSL_SYSUPTIME_US();
	pi = ctx->pi;
	buf = ctx->tuple_buf;

	/* Ensure NULL terminator exists */
	if (buf->cmd_len == 0 || buf->cmd_buf[buf->cmd_len - 1] != 0x0000) {
		PHY_ERROR(("%s: Command buffer missing NULL terminator\n", __FUNCTION__));
		return BCME_ERROR;
	}

	/* Make command buffer length even for 32-bit alignment */
	if ((buf->cmd_len % 2) != 0) {
		if (fcbs_tuple_buf_ensure_capacity(ctx, 1, 0) != BCME_OK) {
			return BCME_NOMEM;
		}
		buf->cmd_buf[buf->cmd_len++] = 0x0000;
	}

	/* Make data buffer length even for 32-bit alignment */
	if ((buf->data_len % 2) != 0) {
		if (fcbs_tuple_buf_ensure_capacity(ctx, 0, 1) != BCME_OK) {
			return BCME_NOMEM;
		}
		buf->data_buf[buf->data_len++] = 0x0000;
	}

	/* Bounds check: each FCBS context owns a fixed BM region. Command tuples
	 * occupy [cmd_ptr_offset, data_ptr_offset) and data tuples an equally
	 * sized region following data_ptr_offset. Overrunning either silently
	 * corrupts the adjacent context (e.g. lowpower spilling into highpower),
	 * which then replays as garbage PHY/radio writes. Fail loudly instead.
	 */
	if (ctx->data_ptr_offset > ctx->cmd_ptr_offset) {
		uint32 region_bytes = ctx->data_ptr_offset - ctx->cmd_ptr_offset;
		uint32 cmd_bytes = buf->cmd_len * sizeof(uint16);
		uint32 data_bytes = buf->data_len * sizeof(uint16);
		if (cmd_bytes > region_bytes || data_bytes > region_bytes) {
			PHY_ERROR(("%s: FCBS tuple overflow: cmd=%u data=%u bytes "
				"exceed region=%u bytes (cmd_off=0x%x, data_off=0x%x)\n",
				__FUNCTION__, cmd_bytes, data_bytes, region_bytes,
				ctx->cmd_ptr_offset, ctx->data_ptr_offset));
			phy_fake_reg_record_event(ctx->pi,
				PHY_FAKE_REG_EV_FCBS_BM_REGION_OVERFLOW,
				0, CHANSW_UNKNOWN, PHY_FAKE_REG_PATH_UNKNOWN);
			return BCME_BUFTOOSHORT;
		}
	}

	PHY_INFORM(("%s: Writing %d cmd bytes, %d data bytes to BM ",
		__FUNCTION__, buf->cmd_len * 2, buf->data_len * 2));
	PHY_INFORM(("(cmd_off=%d, data_off=%d)\n",
		ctx->cmd_ptr_offset, ctx->data_ptr_offset));

	/* Write command tuples to buffer memory using wlapi_bmac_write_template_ram
	 * This function writes to template RAM (buffer memory)
	 * Parameters: physhim, offset (in bytes), length (in bytes), data buffer
	 */
	cmd_len_32bit = buf->cmd_len * sizeof(uint16);
	wlapi_bmac_write_template_ram(pi->sh->physhim, ctx->cmd_ptr_offset,
		cmd_len_32bit, buf->cmd_buf);

	/* Write data tuples to buffer memory */
	if (buf->data_len > 0) {
		data_len_32bit = buf->data_len * sizeof(uint16);
		wlapi_bmac_write_template_ram(pi->sh->physhim, ctx->data_ptr_offset,
			data_len_32bit, buf->data_buf);
	}

	PHY_INFORM(("%s: CMD_PTR=%d, DATA_PTR=%d\n",
		__FUNCTION__, ctx->cmd_ptr_offset, ctx->data_ptr_offset));

	end_time = OSL_SYSUPTIME_US();
	elapsed_us = end_time - start_time;

	PHY_INFORM(("%s: Writing to BM took %d us\n", __FUNCTION__, elapsed_us));
	BCM_REFERENCE(elapsed_us);

	return BCME_OK;
}

#ifdef DONGLEBUILD
/**
 * Write FCBS tuples to Buffer Memory using BME DMA (mode 6)
 * This is much faster than PIO for large tuple buffers
 */
int
phy_fcbs_tuple_write_to_bm_dma(phy_fcbs_tuple_ctx_t *ctx)
{
	phy_info_t *pi;
	phy_fcbs_tuple_buf_t *buf;
	uint32 cmd_len_bytes, data_len_bytes;
	uint32 cmd_bm_addr, data_bm_addr;
	dmaaddr_t cmd_src_pa, data_src_pa;
	uint64 src_pa_u64, dst_pa_u64;
	int bme_key, eng_idx;
	uint32 start_time, end_time, elapsed_us;
	uint32 reg_count = 0;
	uint16 i;
#if defined(SW_PAGING_SWAP)
	haddr64_t hme64;
#endif

	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return BCME_BADARG;
	}

	start_time = OSL_SYSUPTIME_US();
	pi = ctx->pi;
	buf = ctx->tuple_buf;

	/* Count actual register writes from command buffer tuples */
	for (i = 0; i < buf->cmd_len && buf->cmd_buf[i] != 0x0000; i++) {
		uint16 cmd = buf->cmd_buf[i];
		uint16 opcode = (cmd >> 12) & 0xF;
		uint16 count = cmd & 0xFFF;

		/* Opcodes 0x1-0x4 are register write operations */
		if (opcode >= 0x1 && opcode <= 0x4) {
			reg_count += count;
		}
		/* Opcode 0x5 is delay, 0x6 is function call, 0x0 is NULL terminator */
	}
	BCM_REFERENCE(reg_count);

	/* Ensure NULL terminator exists */
	if (buf->cmd_len == 0 || buf->cmd_buf[buf->cmd_len - 1] != 0x0000) {
		PHY_ERROR(("%s: Command buffer missing NULL terminator\n", __FUNCTION__));
		return BCME_ERROR;
	}

	/* Make command buffer length even for 32-bit alignment */
	if ((buf->cmd_len % 2) != 0) {
		if (fcbs_tuple_buf_ensure_capacity(ctx, 1, 0) != BCME_OK) {
			return BCME_NOMEM;
		}
		buf->cmd_buf[buf->cmd_len++] = 0x0000;
	}

	/* Make data buffer length even for 32-bit alignment */
	if ((buf->data_len % 2) != 0) {
		if (fcbs_tuple_buf_ensure_capacity(ctx, 0, 1) != BCME_OK) {
			return BCME_NOMEM;
		}
		buf->data_buf[buf->data_len++] = 0x0000;
	}

	/* Bounds check: same fixed-region constraint as the PIO path above.
	 * Refuse to DMA tuples that would overrun this context's BM region and
	 * corrupt the neighbouring context.
	 */
	if (ctx->data_ptr_offset > ctx->cmd_ptr_offset) {
		uint32 region_bytes = ctx->data_ptr_offset - ctx->cmd_ptr_offset;
		uint32 cmd_bytes = buf->cmd_len * sizeof(uint16);
		uint32 data_bytes = buf->data_len * sizeof(uint16);
		if (cmd_bytes > region_bytes || data_bytes > region_bytes) {
			PHY_ERROR(("%s: FCBS tuple overflow: cmd=%u data=%u bytes "
				"exceed region=%u bytes (cmd_off=0x%x, data_off=0x%x)\n",
				__FUNCTION__, cmd_bytes, data_bytes, region_bytes,
				ctx->cmd_ptr_offset, ctx->data_ptr_offset));
			phy_fake_reg_record_event(ctx->pi,
				PHY_FAKE_REG_EV_FCBS_BM_REGION_OVERFLOW,
				0, CHANSW_UNKNOWN, PHY_FAKE_REG_PATH_UNKNOWN);
			return BCME_BUFTOOSHORT;
		}
	}

	PHY_INFORM(("%s: Using BME DMA to write %d cmd words (%d bytes), "
		"%d data words (%d bytes) to BM\n", __FUNCTION__, buf->cmd_len,
		buf->cmd_len * 2, buf->data_len, buf->data_len * 2));
	PHY_INFORM(("%s: Offsets: cmd_off=%d, data_off=%d\n",
		__FUNCTION__, ctx->cmd_ptr_offset, ctx->data_ptr_offset));

	/* Get BME key - use BME_USR_RLM for SysMem to MAC internal RAM transfer */
	bme_key = bme_get_key(pi->sh->osh, BME_USR_RLM);
	if (bme_key < 0) {
		PHY_ERROR(("%s: BME not available (key=%d), falling back to PIO\n",
			__FUNCTION__, bme_key));
		return phy_fcbs_tuple_write_to_bm(ctx);  /* Fallback to PIO */
	}

	/* Calculate Buffer Memory addresses for DMA
	 * For BME DMA, we need the absolute AXI backplane address:
	 * - SI_ENUM_BASE_BP_POV_PA gives chip base from BME point of view (0x28000000)
	 * - AXISL_BM_BASE (0x00C00000) is the AXI slave offset for Template RAM
	 * - Add the offset within Template RAM (ctx->cmd_ptr_offset)
	 * Note: This is DNGL2CHIP transfer (SysMem -> MAC internal RAM)
	 */
	{
		uint32 d11_axi_base = SI_ENUM_BASE_BP_POV_PA(pi->sh->sih) + AXISL_BM_BASE;
		cmd_bm_addr = d11_axi_base + ctx->cmd_ptr_offset + FCBS_BM_BASE_ADDR;
		data_bm_addr = d11_axi_base + ctx->data_ptr_offset + FCBS_BM_BASE_ADDR;
	}

	/* Get physical address of command buffer */
	cmd_len_bytes = buf->cmd_len * sizeof(uint16);

	/* Flush source buffer so BME RLM engine sees coherent data (non-coherent dongle caches) */
#if defined(OSL_CACHE_FLUSH) && !defined(OSL_CACHE_COHERENT)
	OSL_CACHE_FLUSH(pi->sh->osh, buf->cmd_buf, cmd_len_bytes);
#endif

	cmd_src_pa = DMA_MAP(pi->sh->osh, buf->cmd_buf, cmd_len_bytes,
	                     DMA_TX, NULL, NULL);
	if (PHYSADDRISZERO(cmd_src_pa)) {
		PHY_ERROR(("%s: DMA_MAP failed for cmd_buf, falling back to PIO\n",
			__FUNCTION__));
		return phy_fcbs_tuple_write_to_bm(ctx);
	}

#if defined(SW_PAGING_SWAP)
	/* cmd_buf is sysmem (MALLOCZ), so use normal physical address.
	 * Only flush to DDR if somehow allocated from swap (defensive). */
	if (DVM_ALLOCATED(buf->cmd_buf)) {
		swp_swapper_dtoh_flush((uint32)buf->cmd_buf, &hme64, cmd_len_bytes);
		PHYSADDR64HISET(hme64, PHYSADDRHI(hme64) | SI_PCIE_DMA_H32);
		HADDR64_TO_U64(hme64, src_pa_u64);
	} else {
		PHYSADDRTOULONG(cmd_src_pa, src_pa_u64);
	}
#else
	PHYSADDRTOULONG(cmd_src_pa, src_pa_u64);
#endif /* SW_PAGING_SWAP */

	dst_pa_u64 = (uint64)cmd_bm_addr;

	PHY_INFORM(("%s: BME copy CMD: src" HADDR64_FMT
		" dst " HADDR64_FMT " len=%d\n", __FUNCTION__,
		U64_TO_HI32(src_pa_u64), U64_TO_LO32(src_pa_u64),
		U64_TO_HI32(dst_pa_u64), U64_TO_LO32(dst_pa_u64),
		cmd_len_bytes));

	/* Copy command buffer using BME DMA */
	eng_idx = bme_copy64(pi->sh->osh, bme_key,
	                     src_pa_u64,    /* Source: System memory */
	                     dst_pa_u64,    /* Dest: Template RAM (BM) */
	                     cmd_len_bytes);

	if (eng_idx < 0) {
		PHY_ERROR(("%s: BME copy CMD failed (eng=%d), falling back to PIO\n",
			__FUNCTION__, eng_idx));
		DMA_UNMAP(pi->sh->osh, cmd_src_pa, cmd_len_bytes, DMA_TX, NULL, NULL);
		return phy_fcbs_tuple_write_to_bm(ctx);  /* Fallback to PIO */
	}

	/* Wait for command buffer DMA to complete */
	bme_sync_eng(pi->sh->osh, eng_idx);

	/* Unmap command buffer */
	DMA_UNMAP(pi->sh->osh, cmd_src_pa, cmd_len_bytes, DMA_TX, NULL, NULL);

	/* Copy data buffer if present */
	if (buf->data_len > 0) {
		data_len_bytes = buf->data_len * sizeof(uint16);

#if defined(OSL_CACHE_FLUSH) && !defined(OSL_CACHE_COHERENT)
		OSL_CACHE_FLUSH(pi->sh->osh, buf->data_buf, data_len_bytes);
#endif

		data_src_pa = DMA_MAP(pi->sh->osh, buf->data_buf, data_len_bytes,
		                      DMA_TX, NULL, NULL);
		if (PHYSADDRISZERO(data_src_pa)) {
			PHY_ERROR(("%s: DMA_MAP failed for data_buf, falling back to PIO\n",
				__FUNCTION__));
			return phy_fcbs_tuple_write_to_bm(ctx);
		}

#if defined(SW_PAGING_SWAP)
		/* data_buf is sysmem (MALLOCZ), so use normal physical address.
		 * Only flush to DDR if somehow allocated from swap (defensive). */
		if (DVM_ALLOCATED(buf->data_buf)) {
			swp_swapper_dtoh_flush((uint32)buf->data_buf, &hme64,
				data_len_bytes);
			PHYSADDR64HISET(hme64, PHYSADDRHI(hme64) | SI_PCIE_DMA_H32);
			HADDR64_TO_U64(hme64, src_pa_u64);
		} else {
			PHYSADDRTOULONG(data_src_pa, src_pa_u64);
		}
#else
		PHYSADDRTOULONG(data_src_pa, src_pa_u64);
#endif /* SW_PAGING_SWAP */

		dst_pa_u64 = (uint64)data_bm_addr;

		PHY_INFORM(("%s: BME copy DATA: src" HADDR64_FMT
			" dst " HADDR64_FMT " len=%d\n", __FUNCTION__,
			U64_TO_HI32(src_pa_u64), U64_TO_LO32(src_pa_u64),
			U64_TO_HI32(dst_pa_u64), U64_TO_LO32(dst_pa_u64),
			data_len_bytes));

		eng_idx = bme_copy64(pi->sh->osh, bme_key,
		                     src_pa_u64,    /* Source: System memory */
		                     dst_pa_u64,    /* Dest: Template RAM (BM) */
		                     data_len_bytes);
		if (eng_idx >= 0) {
			/* Wait for data buffer DMA to complete */
			bme_sync_eng(pi->sh->osh, eng_idx);
		} else {
			PHY_ERROR(("%s: BME copy DATA failed (eng=%d), falling back to PIO\n",
				__FUNCTION__, eng_idx));
			DMA_UNMAP(pi->sh->osh, data_src_pa, data_len_bytes, DMA_TX, NULL, NULL);
			return phy_fcbs_tuple_write_to_bm(ctx);
		}

		/* Unmap data buffer */
		DMA_UNMAP(pi->sh->osh, data_src_pa, data_len_bytes, DMA_TX, NULL, NULL);
	}

	end_time = OSL_SYSUPTIME_US();
	elapsed_us = end_time - start_time;

	PHY_INFORM(("%s: BME DMA completed: %d register writes, %d total words "
		"(%d cmd + %d data), took %d us\n", __FUNCTION__, reg_count,
		buf->cmd_len + buf->data_len, buf->cmd_len, buf->data_len, elapsed_us));
	PHY_INFORM(("%s: Final pointers: CMD_PTR=%d, DATA_PTR=%d\n",
		__FUNCTION__, ctx->cmd_ptr_offset, ctx->data_ptr_offset));
	BCM_REFERENCE(elapsed_us);

	return BCME_OK;
}
#endif /* DONGLEBUILD */

int
phy_fcbs_tuple_trigger_setup(phy_info_t *pi, bool burst_mode_en)
{
	/* NOTE: This is a placeholder function.
	 * The actual PHY-specific setup is implemented in phy_fake_reg.c
	 * which has access to AC-PHY specific headers and macros.
	 * This function is provided for API compatibility only.
	 */
	PHY_INFORM(("%s: Placeholder - actual setup in phy_fake_reg.c\n", __FUNCTION__));
	return BCME_OK;
}

int
phy_fcbs_tuple_trigger_cleanup(phy_info_t *pi)
{
	/* NOTE: This is a placeholder function.
	 * The actual PHY-specific cleanup is implemented in phy_fake_reg.c
	 * which has access to AC-PHY specific headers and macros.
	 * This function is provided for API compatibility only.
	 */
	PHY_INFORM(("%s: Placeholder - actual cleanup in phy_fake_reg.c\n", __FUNCTION__));
	return BCME_OK;
}

int
phy_fcbs_tuple_trigger(phy_fcbs_tuple_ctx_t *ctx, bool use_host)
{
	phy_info_t *pi;
	uint32 cmd_ptr_addr, data_ptr_addr;
	uint32 ctrl_sts_val;

	if (ctx == NULL) {
		return BCME_BADARG;
	}

	pi = ctx->pi;

	/* Calculate word addresses (without base address)
	 * Formula: offset >> 2
	 * FCBS hardware expects word addresses relative to buffer memory start
	 */
	cmd_ptr_addr = ctx->cmd_ptr_offset >> 2;
	data_ptr_addr = ctx->data_ptr_offset >> 2;

	PHY_INFORM(("%s: ===== FCBS Pointer Calculation =====\n", __FUNCTION__));
	PHY_INFORM(("%s:   cmd_ptr_offset=%d -> cmd_ptr_addr=%d (word addr)\n",
		__FUNCTION__, ctx->cmd_ptr_offset, cmd_ptr_addr));
	PHY_INFORM(("%s:   data_ptr_offset=%d -> data_ptr_addr=%d (word addr)\n",
		__FUNCTION__, ctx->data_ptr_offset, data_ptr_addr));
	PHY_INFORM(("%s:   cmd_len=%d words (%d bytes), data_len=%d words (%d bytes)\n",
		__FUNCTION__, ctx->tuple_buf->cmd_len, ctx->tuple_buf->cmd_len * 2,
		ctx->tuple_buf->data_len, ctx->tuple_buf->data_len * 2));
	PHY_INFORM(("%s:   BM locations: CMD at %d, DATA at %d\n",
		__FUNCTION__, ctx->cmd_ptr_offset, ctx->data_ptr_offset));

	/* Enable FCBS-specific stall disable (FCBSstallCtrl.disable_stalls_FCBS)
	 * Register: 0x1af, bit 0
	 * This matches fcbs_test.tcl behavior
	 */
	{
		uint16 fcbs_stall_ctrl_addr = 0x1af;
		uint16 fcbs_stall_val = phy_utils_read_phyreg(pi, fcbs_stall_ctrl_addr);
		uint16 fcbs_stall_new = fcbs_stall_val | 0x1;  /* Set bit 0 */
		phy_utils_write_phyreg(pi, fcbs_stall_ctrl_addr, fcbs_stall_new);
		PHY_INFORM(("%s: FCBSstallCtrl enabled (%d -> %d)\n",
			__FUNCTION__, fcbs_stall_val, fcbs_stall_new));
	}

	if (use_host) {
		PHY_INFORM(("%s: Triggering FCBS using host registers (IHR)\n", __FUNCTION__));

		/* FCBS Host register offsets (IHR offsets):
		 * Non-gen2 (legacy) addresses:
		 * HOST_FCBS_CMD_PTR = 0x03a4
		 * HOST_FCBS_DATA_PTR = 0x03a8
		 * HOST_CTRL_STS_REG = 0x03ac
		 * Gen2 addresses (not used for our chip):
		 * HostFCBSCmdPtr = 0x03b4
		 * HostFCBSDataPtr = 0x03b8
		 * HostCtrlStsReg = 0x03bc
		 * These are IHR registers, accessed via OBJADDR_IHR_SEL.
		 */
		uint16 fcbs_cmd_ptr_offset = 0x03b4;
		uint16 fcbs_data_ptr_offset = 0x03b8;
		uint16 fcbs_ctrl_sts_offset = 0x03bc;

		/* All FCBS host registers use direct BAR0 access (similar to ctrl_sts_reg) */
		volatile uint32 *cmd_ptr_reg = (volatile uint32*)
			((volatile uint8*)(pi->regs) + fcbs_cmd_ptr_offset);
		volatile uint32 *data_ptr_reg = (volatile uint32*)
			((volatile uint8*)(pi->regs) + fcbs_data_ptr_offset);
		volatile uint32 *ctrl_sts_reg = (volatile uint32*)
			((volatile uint8*)(pi->regs) + fcbs_ctrl_sts_offset);

		/* Write command and data pointers using direct register access */
		W_REG(pi->sh->osh, cmd_ptr_reg, cmd_ptr_addr);
		W_REG(pi->sh->osh, data_ptr_reg, data_ptr_addr);

		/* Read back and verify the pointers */
		{
			uint32 cmd_ptr_readback = 0;
			uint32 data_ptr_readback = 0;

			cmd_ptr_readback = R_REG(pi->sh->osh, cmd_ptr_reg);
			data_ptr_readback = R_REG(pi->sh->osh, data_ptr_reg);

			PHY_INFORM(("%s: CMD_PTR  written_hi=%d written_lo=%d, readback_hi=%d "
				"readback_lo=%d %s\n", __FUNCTION__, (cmd_ptr_addr >> 16),
				(cmd_ptr_addr & 0xFFFF), (cmd_ptr_readback >> 16),
				(cmd_ptr_readback & 0xFFFF),
				(cmd_ptr_readback == cmd_ptr_addr) ? "MATCH" : "MISMATCH"));
			PHY_INFORM(("%s: DATA_PTR written_hi=%d written_lo=%d, readback_hi=%d "
				"readback_lo=%d %s\n", __FUNCTION__, (data_ptr_addr >> 16),
				(data_ptr_addr & 0xFFFF), (data_ptr_readback >> 16),
				(data_ptr_readback & 0xFFFF),
				(data_ptr_readback == data_ptr_addr) ? "MATCH" : "MISMATCH"));

			BCM_REFERENCE(cmd_ptr_readback);
			BCM_REFERENCE(data_ptr_readback);
		}

		/* Read current control/status register */
		ctrl_sts_val = R_REG(pi->sh->osh, ctrl_sts_reg);

		/* Configure control register:
		 * - Clear trigger bit (bit 15)
		 * - Enable burst modes (bits 12, 11) for faster operation
		 */
		ctrl_sts_val &= 0x7FFF;  /* Clear trigger bit */
		ctrl_sts_val |= FCBS_UCODE_BP_BURST_EN_BIT;   /* Enable BP burst mode (bit 12) */
		ctrl_sts_val |= FCBS_UCODE_PHY_BURST_EN_BIT;  /* Enable PHY burst mode (bit 11) */

		/* Set trigger bit (bit 15) to start FCBS */
		ctrl_sts_val |= 0x8000;

		/* Trigger FCBS engine */
		W_REG(pi->sh->osh, ctrl_sts_reg, ctrl_sts_val);

		PHY_INFORM(("%s: FCBS triggered (ctrl_sts=%d)\n",
			__FUNCTION__, ctrl_sts_val));
	} else {
		/* Ucode mode: Use shared memory registers (base 0x6F0) */
		uint32 cmd_addr, data_addr;
		uint16 cmd_addr_low, cmd_addr_high;
		uint16 data_addr_low, data_addr_high;

		PHY_INFORM(("%s: Triggering FCBS using ucode registers\n", __FUNCTION__));

		/* Calculate absolute byte addresses (not word addresses for ucode mode) */
		cmd_addr = ctx->cmd_ptr_offset + FCBS_BM_BASE_ADDR;
		data_addr = ctx->data_ptr_offset + FCBS_BM_BASE_ADDR;

		/* Split addresses into low (16-bit) and high (4-bit) parts
		 * Hardware supports 20-bit addressing: {high[3:0], low[15:0]}
		 */
		cmd_addr_low = cmd_addr & 0xFFFF;
		cmd_addr_high = (cmd_addr >> 16) & 0xF;
		data_addr_low = data_addr & 0xFFFF;
		data_addr_high = (data_addr >> 16) & 0xF;

		PHY_INFORM(("%s: cmd_addr (low=%d, high=%d)\n",
			__FUNCTION__, cmd_addr_low, cmd_addr_high));
		PHY_INFORM(("%s: data_addr (low=%d, high=%d)\n",
			__FUNCTION__, data_addr_low, data_addr_high));

		/* Write command pointer registers */
		wlapi_bmac_write_shm(pi->sh->physhim, FCBS_UCODE_CMD_PTR_L, cmd_addr_low);
		wlapi_bmac_write_shm(pi->sh->physhim, FCBS_UCODE_CMD_PTR_H, cmd_addr_high);

		/* Write data pointer registers */
		wlapi_bmac_write_shm(pi->sh->physhim, FCBS_UCODE_DATA_PTR_L, data_addr_low);
		wlapi_bmac_write_shm(pi->sh->physhim, FCBS_UCODE_DATA_PTR_H, data_addr_high);

		/* Read current control/status register */
		ctrl_sts_val = wlapi_bmac_read_shm(pi->sh->physhim, FCBS_UCODE_CTRL_STS_REG);

		/* Configure control register:
		 * - Clear trigger bit (bit 15)
		 * - Enable burst modes (bits 12, 11)
		 * - Disable halt on error (bit 14 = 0) to continue on error
		 * - Disable PHY wait (bit 13 = 0) for back-to-back PHY writes
		 */
		ctrl_sts_val &= ~FCBS_UCODE_START_BUSY_BIT;  /* Clear trigger bit */
		ctrl_sts_val |= FCBS_UCODE_BP_BURST_EN_BIT;   /* Enable BP burst mode */
		ctrl_sts_val |= FCBS_UCODE_PHY_BURST_EN_BIT;  /* Enable PHY burst mode */

		/* Set trigger bit (bit 15) to start FCBS */
		ctrl_sts_val |= FCBS_UCODE_START_BUSY_BIT;

		/* Trigger FCBS engine */
		wlapi_bmac_write_shm(pi->sh->physhim, FCBS_UCODE_CTRL_STS_REG, ctrl_sts_val);

		PHY_INFORM(("%s: FCBS triggered (ucode mode, ctrl_sts=%d)\n",
			__FUNCTION__, ctrl_sts_val));
	}

	/* Disable FCBS-specific stall disable (FCBSstallCtrl.disable_stalls_FCBS)
	 * Register: 0x1af, bit 0
	 * This matches fcbs_test.tcl behavior
	 */
	{
		uint16 fcbs_stall_ctrl_addr = 0x1af;
		uint16 fcbs_stall_val = phy_utils_read_phyreg(pi, fcbs_stall_ctrl_addr);
		uint16 fcbs_stall_new = fcbs_stall_val & ~0x1;  /* Clear bit 0 */
		phy_utils_write_phyreg(pi, fcbs_stall_ctrl_addr, fcbs_stall_new);
		PHY_INFORM(("%s: FCBSstallCtrl disabled (%d -> %d)\n",
			__FUNCTION__, fcbs_stall_val, fcbs_stall_new));
	}

	return BCME_OK;
}

/* ============================================================================
 * Utility Functions
 * ============================================================================
 */

bool
phy_fcbs_tuple_check_bitwidth(uint32 val, uint8 bitwidth)
{
	uint32 max_val = (1u << bitwidth) - 1;
	return (val <= max_val);
}

uint16
phy_fcbs_tuple_calc_delay_val(uint16 delay_us)
{
	/* Convert microseconds to FCBS delay units (0.125 us)
	 * delay_val = ceil(delay_us / 0.125) = ceil(delay_us * 8)
	 */
	return (uint16)((delay_us * 8) + 7) / 8;  /* Round up */
}

int
phy_fcbs_tuple_dump(const phy_fcbs_tuple_ctx_t *ctx, const char *filename)
{
	phy_fcbs_tuple_buf_t *buf;
	uint32 i;

	if (ctx == NULL || ctx->tuple_buf == NULL) {
		return BCME_BADARG;
	}

	buf = ctx->tuple_buf;

	/* Note: filename parameter ignored in kernel space - always use PHY_INFORM */
	BCM_REFERENCE(filename);

	PHY_INFORM(("FCBS Tuple Dump\n"));
	PHY_INFORM(("===============\n\n"));

	PHY_INFORM(("Command Tuples (%d words):\n", buf->cmd_len));
	for (i = 0; i < buf->cmd_len; i++) {
		PHY_INFORM(("  [%4d] %d\n", i, buf->cmd_buf[i]));
	}
	PHY_INFORM(("\n"));

	PHY_INFORM(("Data Tuples (%d words):\n", buf->data_len));
	for (i = 0; i < buf->data_len; i++) {
		PHY_INFORM(("  [%4d] %d\n", i, buf->data_buf[i]));
	}
	PHY_INFORM(("\n"));

	return BCME_OK;
}

/* ============================================================================
 * Local Helper Functions
 * ============================================================================
 */

static int
fcbs_tuple_buf_ensure_capacity(phy_fcbs_tuple_ctx_t *ctx,
	uint32 cmd_needed, uint32 data_needed)
{
	phy_fcbs_tuple_buf_t *buf = ctx->tuple_buf;

	/* Check if we need to grow buffers - not implemented for now, just
	 * return BCME_NOMEM if we exceed capacity.  Do NOT ASSERT/trap: callers
	 * propagate the error so the tuple build fails gracefully, leaving
	 * fcbs_ctx NULL and the runtime cache falls back to delta-entry replay
	 * (see phy_fake_reg scan/trim apply).  A capacity overflow must never
	 * crash the chip.
	 */
	if (buf->cmd_len + cmd_needed > buf->cmd_capacity) {
		PHY_ERROR(("%s: cmd buffer overflow: len=%u + need=%u > cap=%u "
			"-- aborting tuple build, delta-replay fallback\n",
			__FUNCTION__, buf->cmd_len, cmd_needed, buf->cmd_capacity));
		phy_fake_reg_record_event(ctx->pi, PHY_FAKE_REG_EV_FCBS_TUPLE_OVERFLOW,
			0, CHANSW_UNKNOWN, PHY_FAKE_REG_PATH_UNKNOWN);
		return BCME_NOMEM;
	}

	if (buf->data_len + data_needed > buf->data_capacity) {
		PHY_ERROR(("%s: data buffer overflow: len=%u + need=%u > cap=%u "
			"-- aborting tuple build, delta-replay fallback\n",
			__FUNCTION__, buf->data_len, data_needed, buf->data_capacity));
		phy_fake_reg_record_event(ctx->pi, PHY_FAKE_REG_EV_FCBS_TUPLE_OVERFLOW,
			0, CHANSW_UNKNOWN, PHY_FAKE_REG_PATH_UNKNOWN);
		return BCME_NOMEM;
	}

	return BCME_OK;
}

static int
fcbs_tuple_add_reg_batch(phy_fcbs_tuple_ctx_t *ctx,
	uint8 type, const uint16 *reg_list, uint32 count)
{
	phy_fcbs_tuple_buf_t *buf;
	uint32 batch_start, batch_count;
	uint32 i, j;
	uint16 cmd_hdr;
	int ret;

	if (ctx == NULL || reg_list == NULL || count == 0) {
		return BCME_BADARG;
	}

	buf = ctx->tuple_buf;

	/* Process registers in batches if count exceeds max length */
	batch_start = 0;
	while (batch_start < count) {
		/* Calculate batch size (limited by FCBS_MAX_LENGTH) */
		batch_count = count - batch_start;
		if (batch_count > FCBS_MAX_LENGTH) {
			batch_count = FCBS_MAX_LENGTH;
		}

		/* Ensure buffer capacity:
		 * - Command: 1 header + batch_count addresses
		 * - Data: batch_count values
		 */
		ret = fcbs_tuple_buf_ensure_capacity(ctx,
			1 + batch_count, batch_count);
		if (ret != BCME_OK) {
			return ret;
		}

		/* Create command header */
		cmd_hdr = fcbs_tuple_make_cmd_hdr(type, (uint8)(batch_count - 1), 0);
		buf->cmd_buf[buf->cmd_len++] = cmd_hdr;

		/* Add register addresses to command buffer and values to data buffer */
		for (i = 0, j = batch_start * 2; i < batch_count; i++, j += 2) {
			buf->cmd_buf[buf->cmd_len++] = reg_list[j];      /* Address */
			buf->data_buf[buf->data_len++] = reg_list[j + 1]; /* Value */
		}

		PHY_TRACE(("%s: Added %d %s registers (batch %d-%d, hdr=%d)\n",
			__FUNCTION__, batch_count,
			(type == FCBS_TYPE_PHY_REG || type == FCBS_TYPE_PHY_REG_BC) ?
				"PHY" : "radio",
			batch_start, batch_start + batch_count - 1, cmd_hdr));

		batch_start += batch_count;
	}

	return BCME_OK;
}

static uint16
fcbs_tuple_make_cmd_hdr(uint8 type, uint8 length, uint8 cd_size)
{
	/* Command header format:
	 * Bits [15:11] = cd_size (5 bits)
	 * Bits [10:4]  = length (7 bits)
	 * Bits [3:0]   = type (4 bits)
	 */
	return (uint16)(((cd_size & 0x1F) << 11) |
		((length & 0x7F) << 4) |
		(type & 0x0F));
}
