/*
 * FCBS Tuple Generation Module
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

#ifndef _phy_fcbs_tuple_h_
#define _phy_fcbs_tuple_h_

#include <typedefs.h>
#include <phy_fake_reg.h>

/* FCBS Command Types (4-bit type values) */
#define FCBS_TYPE_NULL              0
#define FCBS_TYPE_RADIO_REG         1
#define FCBS_TYPE_PHY_REG           2
#define FCBS_TYPE_PHY_TBL           3
#define FCBS_TYPE_DELAY             4
#define FCBS_TYPE_BP_ACCESS         5
#define FCBS_TYPE_RADIO_REG_BC      17  /* Radio register broadcast */
#define FCBS_TYPE_PHY_REG_BC        18  /* PHY register broadcast */

/* FCBS Bit Widths */
#define FCBS_BITWIDTH_LENGTH        7
#define FCBS_BITWIDTH_CD_SIZE       5
#define FCBS_BITWIDTH_TBL_WIDTH     4
#define FCBS_BITWIDTH_TBL_ID        12
#define FCBS_BITWIDTH_TBL_OFF       16
#define FCBS_BITWIDTH_TBL_LEN       16
#define FCBS_BITWIDTH_DELAY         12

/* FCBS Delay Unit (in microseconds) */
#define FCBS_DELAY_UNIT_US          0.125

/* Maximum length for a single FCBS command sequence */
#define FCBS_MAX_LENGTH             ((1 << FCBS_BITWIDTH_LENGTH) - 1)  /* 127 */

/* Maximum delay value (in delay units) */
#define FCBS_MAX_DELAY              ((1 << FCBS_BITWIDTH_DELAY) - 1)   /* 4095 */

/* PHY register broadcast address mask */
#define FCBS_PHY_REG_BC_MASK        0x4000  /* Bit 14 for broadcast */

/* Radio register broadcast address mask */
#define FCBS_RADIO_REG_BC_MASK      0x0C00  /* Bits 9-10 for broadcast (0x6 << 9) */

/* FCBS Tuple Buffer Structure */
typedef struct phy_fcbs_tuple_buf {
	uint16 *cmd_buf;        /* Command tuple buffer */
	uint32 cmd_len;         /* Number of 16-bit words in command buffer */
	uint32 cmd_capacity;    /* Capacity of command buffer */
	uint16 *data_buf;       /* Data tuple buffer */
	uint32 data_len;        /* Number of 16-bit words in data buffer */
	uint32 data_capacity;   /* Capacity of data buffer */
} phy_fcbs_tuple_buf_t;

/* FCBS Tuple Generation Context */
typedef struct phy_fcbs_tuple_ctx {
	phy_info_t *pi;                     /* PHY info pointer */
	phy_fcbs_tuple_buf_t *tuple_buf;    /* Tuple buffer */
	uint32 cmd_ptr_offset;              /* Command pointer offset in BM */
	uint32 data_ptr_offset;             /* Data pointer offset in BM */
	bool auto_null_terminate;           /* Auto-add NULL terminator */
} phy_fcbs_tuple_ctx_t;

/* Function Prototypes */

/* Context Management */
/**
 * Create and initialize FCBS tuple generation context
 *
 * @param pi            PHY info pointer
 * @param cmd_capacity  Initial capacity for command buffer (in 16-bit words)
 * @param data_capacity Initial capacity for data buffer (in 16-bit words)
 * @return              Pointer to context, or NULL on failure
 */
extern phy_fcbs_tuple_ctx_t* phy_fcbs_tuple_ctx_create(phy_info_t *pi,
	uint32 cmd_capacity, uint32 data_capacity);

/**
 * Destroy FCBS tuple generation context and free resources
 *
 * @param ctx   Context to destroy
 */
extern void phy_fcbs_tuple_ctx_destroy(phy_fcbs_tuple_ctx_t *ctx);

/**
 * Clear/reset tuple buffers without freeing memory
 *
 * @param ctx   Context to reset
 */
extern void phy_fcbs_tuple_ctx_reset(phy_fcbs_tuple_ctx_t *ctx);

/* Tuple Generation from Delta Entries */

/**
 * Generate FCBS tuples from an array of delta register entries
 *
 * This function processes phy_delta_reg_entry structures and generates
 * corresponding FCBS command and data tuples. It handles:
 * - PHY register writes
 * - Radio register writes
 * - Broadcast register writes
 * - Delay entries
 * - Automatic batching when sequences exceed max length
 *
 * @param ctx           FCBS tuple context
 * @param entries       Array of delta register entries
 * @param entry_count   Number of entries in the array
 * @return              BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_from_delta_entries(phy_fcbs_tuple_ctx_t *ctx,
	const phy_delta_reg_entry_t *entries, uint32 entry_count);

/**
 * Generate FCBS tuples for a single delta register entry
 *
 * @param ctx       FCBS tuple context
 * @param entry     Delta register entry
 * @return          BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_add_delta_entry(phy_fcbs_tuple_ctx_t *ctx,
	const phy_delta_reg_entry_t *entry);

/* Individual Tuple Generation Functions */

/**
 * Add PHY register write tuple(s)
 *
 * @param ctx           FCBS tuple context
 * @param reg_list      Array of register address/value pairs
 * @param count         Number of register pairs
 * @param is_broadcast  TRUE for broadcast writes
 * @return              BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_add_phy_regs(phy_fcbs_tuple_ctx_t *ctx,
	const uint16 *reg_list, uint32 count, bool is_broadcast);

/**
 * Add radio register write tuple(s)
 *
 * @param ctx           FCBS tuple context
 * @param reg_list      Array of register address/value pairs
 * @param count         Number of register pairs
 * @param is_broadcast  TRUE for broadcast writes
 * @return              BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_add_radio_regs(phy_fcbs_tuple_ctx_t *ctx,
	const uint16 *reg_list, uint32 count, bool is_broadcast);

/**
 * Add delay tuple
 *
 * @param ctx       FCBS tuple context
 * @param delay_us  Delay in microseconds
 * @return          BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_add_delay(phy_fcbs_tuple_ctx_t *ctx, uint16 delay_us);

/**
 * Add NULL terminator tuple
 *
 * @param ctx   FCBS tuple context
 * @return      BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_add_null(phy_fcbs_tuple_ctx_t *ctx);

/* Buffer Access and Management */

/**
 * Get pointer to command tuple buffer
 *
 * @param ctx   FCBS tuple context
 * @return      Pointer to command buffer
 */
extern uint16* phy_fcbs_tuple_get_cmd_buf(const phy_fcbs_tuple_ctx_t *ctx);

/**
 * Get command tuple buffer length
 *
 * @param ctx   FCBS tuple context
 * @return      Number of 16-bit words in command buffer
 */
extern uint32 phy_fcbs_tuple_get_cmd_len(const phy_fcbs_tuple_ctx_t *ctx);

/**
 * Get pointer to data tuple buffer
 *
 * @param ctx   FCBS tuple context
 * @return      Pointer to data buffer
 */
extern uint16* phy_fcbs_tuple_get_data_buf(const phy_fcbs_tuple_ctx_t *ctx);

/**
 * Get data tuple buffer length
 *
 * @param ctx   FCBS tuple context
 * @return      Number of 16-bit words in data buffer
 */
extern uint32 phy_fcbs_tuple_get_data_len(const phy_fcbs_tuple_ctx_t *ctx);

/**
 * Set custom BM offsets for tuple writing
 *
 * @param ctx               FCBS tuple context
 * @param cmd_ptr_offset    Command pointer offset in BM
 * @param data_ptr_offset   Data pointer offset in BM
 */
extern void phy_fcbs_tuple_set_offsets(phy_fcbs_tuple_ctx_t *ctx,
	uint32 cmd_ptr_offset, uint32 data_ptr_offset);

/* Tuple Writing and Execution */

/**
 * Setup PHY hardware for FCBS operation
 *
 * This function prepares the PHY hardware for FCBS by:
 * - Disabling clock stalls for table access
 * - Configuring RX clock gating
 * - Setting up table access clocks
 * - Configuring burst mode for IHRP writes
 *
 * Must be called before phy_fcbs_tuple_trigger()
 *
 * @param pi             PHY info pointer
 * @param burst_mode_en  TRUE to enable burst mode, FALSE to disable
 * @return               BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_trigger_setup(phy_info_t *pi, bool burst_mode_en);

/**
 * Cleanup PHY hardware after FCBS operation
 *
 * This function restores PHY hardware state after FCBS:
 * - Restores clock stall settings
 * - Restores RX clock gating
 * - Restores table access clocks
 * - Restores control/status register
 *
 * Must be called after phy_fcbs_tuple_trigger()
 *
 * @param pi   PHY info pointer
 * @return     BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_trigger_cleanup(phy_info_t *pi);

/**
 * Write tuples to buffer memory (BM)
 *
 * This function converts 16-bit tuples to 32-bit words and writes them
 * to the FCBS buffer memory via tplatewrptr/tplatewrdata registers.
 *
 * @param ctx   FCBS tuple context
 * @return      BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_write_to_bm(phy_fcbs_tuple_ctx_t *ctx);

#ifdef DONGLEBUILD
/**
 * Write tuples to buffer memory (BM) using BME DMA (mode 6)
 *
 * This function uses the Byte Move Engine (BME) DMA to transfer tuples
 * to buffer memory, which is much faster than PIO for large buffers.
 * Falls back to PIO if BME is not available.
 *
 * @param ctx   FCBS tuple context
 * @return      BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_write_to_bm_dma(phy_fcbs_tuple_ctx_t *ctx);
#endif /* DONGLEBUILD */

/**
 * Trigger FCBS hardware execution
 *
 * This function sets up the FCBS hardware pointers and triggers execution
 * of the tuples that have been written to buffer memory.
 *
 * @param ctx       FCBS tuple context
 * @param use_host  TRUE to use host registers, FALSE for ucode registers
 * @return          BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_trigger(phy_fcbs_tuple_ctx_t *ctx, bool use_host);

/* Utility Functions */

/**
 * Validate that a value fits within specified bit width
 *
 * @param val       Value to check
 * @param bitwidth  Maximum bit width
 * @return          TRUE if value fits, FALSE otherwise
 */
extern bool phy_fcbs_tuple_check_bitwidth(uint32 val, uint8 bitwidth);

/**
 * Calculate delay value in FCBS delay units
 *
 * @param delay_us  Delay in microseconds
 * @return          Delay value in FCBS units (rounded up)
 */
extern uint16 phy_fcbs_tuple_calc_delay_val(uint16 delay_us);

/**
 * Dump tuple buffers for debugging
 *
 * @param ctx       FCBS tuple context
 * @param filename  Output filename (NULL for console output)
 * @return          BCME_OK on success, error code otherwise
 */
extern int phy_fcbs_tuple_dump(const phy_fcbs_tuple_ctx_t *ctx, const char *filename);

#endif /* _phy_fcbs_tuple_h_ */
