/*
 * PHY Fake Register Write Mode API Implementation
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

#ifdef FAKECHAN

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <phy_dbg.h>
#include <phy_fake_reg.h>
#include <phy_fake_reg_api.h>
#include <wlc_phy_int.h>

/* Helper function to convert function ID to name */
static const char*
phy_fake_reg_get_function_name(phy_chanspec_function_id_t function_id)
{
	switch (function_id) {
	case CHANSPEC_FUNC_SETUP:
		return "chanspec_setup";
	case CHANSPEC_FUNC_SETUP_CMN_BAND_CHG_GAIN_FEM:
		return "chanspec_setup_cmn_band_chg_gain_fem";
	case CHANSPEC_FUNC_NO_RESET_MAJOR_REV_133_135_139:
		return "no_reset_major_rev_133_135_139";
	case CHANSPEC_FUNC_MAJOR_REV_133_135_139_RADIO_SETUP:
		return "major_rev_133_135_139_radio_setup";
	case CHANSPEC_FUNC_OSR_MODE_CRS_320:
		return "osr_mode_crs_320";
	case CHANSPEC_FUNC_OSR_MODE_CRS_HIGHPOW:
		return "osr_mode_crs_highpow";
	case CHANSPEC_FUNC_NO_RESET_COEF:
		return "no_reset_coef";
	case CHANSPEC_FUNC_SETUP_CMN_CHAN_CHG_PDET:
		return "chanspec_setup_cmn_chan_chg_pdet";
	case CHANSPEC_FUNC_SETUP_RXGCRS_INIT:
		return "chanspec_setup_rxgcrs_init";
	case CHANSPEC_FUNC_SETUP_RXGCRS_DESENSE_LOOP_INIT:
		return "chanspec_setup_rxgcrs_desense_loop_init";
	case CHANSPEC_FUNC_TUNE_RADIO_EARLY_RETURNS:
		return "chanspec_tune_radio_early_returns";
	case CHANSPEC_FUNC_AFE_CAL_SETUP_ADC_EN:
		return "afe_cal_setup_adc_en";
	case CHANSPEC_FUNC_AFE_CAL_MAIN_RESTORE_PLL:
		return "afe_cal_main_restore_pll";
	case CHANSPEC_FUNC_TUNE_TXPATH:
		return "chanspec_tune_txpath";
	case CHANSPEC_FUNC_CLEANUP:
		return "chanspec_cleanup";
	default:
		return "unknown";
	}
}

/* Helper function to check if two values differ by exactly one bit */
static int
is_single_bit_toggle(uint16 orig_val, uint16 write_val, bool *toggle_direction)
{
	uint16 diff = orig_val ^ write_val;
	int bit_pos = -1;

	if (diff == 0) {
		return -1;  /* No change */
	}

	/* Check if exactly one bit differs (power of 2) */
	if (diff && !(diff & (diff - 1))) {
		/* Find bit position */
		for (bit_pos = 0; bit_pos < 16; bit_pos++) {
			if (diff & (1 << bit_pos)) {
				break;
			}
		}

		/* Determine direction: TRUE = 0->1, FALSE = 1->0 */
		if (toggle_direction != NULL) {
			*toggle_direction = (write_val & (1 << bit_pos)) != 0;
		}

		return bit_pos;
	}

	return -1;  /* Multiple bits differ */
}

/* Helper function to check if entry is a toggle */
static bool
is_toggle_entry(phy_fake_reg_info_t *fake_info, uint16 addr,
	bool is_radio_reg, uint8 *bit_pos, bool *toggle_dir)
{
	uint32 i;
	if (fake_info->toggle_entries == NULL) {
		return FALSE;
	}

	for (i = 0; i < fake_info->toggle_entry_count; i++) {
		phy_fake_reg_toggle_entry_t *toggle =
			&fake_info->toggle_entries[i];
		if (toggle->addr == addr &&
			toggle->is_radio_reg == is_radio_reg &&
			toggle->found_in_search) {
			if (bit_pos != NULL) {
				*bit_pos = toggle->bit_pos;
			}
			if (toggle_dir != NULL) {
				*toggle_dir = toggle->toggle_direction;
			}
			return TRUE;
		}
	}
	return FALSE;
}

/* Print summary of captured register accesses */
void
phy_fake_reg_print_summary(phy_info_t *pi)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 phy_count = 0, radio_count = 0;
	uint32 i;
	phy_delta_reg_entry_t *delta_entry;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		PHY_FAKECHAN(("Fake register mode not initialized\n"));
		return;
	}

	PHY_FAKECHAN(("=== PHY Fake Register Mode Summary ===\n"));
	PHY_FAKECHAN(("Enabled: %s\n", fake_info->enabled ? "YES" : "NO"));
	PHY_FAKECHAN(("Total delta entries captured: %u\n", fake_info->delta_entry_count));
	PHY_FAKECHAN(("Max delta entries: %u\n", fake_info->delta_max_entries));

	/* Count PHY vs radio registers and delays */
	uint32 delay_count = 0;
	for (i = 0; i < fake_info->delta_entry_count; i++) {
		delta_entry = &fake_info->delta_entries[i];
		if (delta_entry->is_delay) {
			delay_count++;
		} else if (delta_entry->is_radio_reg) {
			radio_count++;
		} else {
			phy_count++;
		}
	}

	PHY_FAKECHAN(("Register breakdown:\n"));
	PHY_FAKECHAN(("  PHY registers: %u\n", phy_count));
	PHY_FAKECHAN(("  Radio registers: %u\n", radio_count));
	PHY_FAKECHAN(("  Delays: %u\n", delay_count));

	/* Print ShrinkBW timing information if available */
	if (fake_info->ShrinkBW_enable) {
		PHY_FAKECHAN(("ShrinkBW timing:\n"));
		if (fake_info->highpower_elapsed_us > 0) {
			PHY_FAKECHAN(("  HighPowerChan chanspec_set: %u us\n",
				fake_info->highpower_elapsed_us));
		}
		if (fake_info->lowpower_elapsed_us > 0) {
			PHY_FAKECHAN(("  LowPowerChan chanspec_set: %u us\n",
				fake_info->lowpower_elapsed_us));
		}
		if (fake_info->highpower_elapsed_us > 0 &&
			fake_info->lowpower_elapsed_us > 0) {
			PHY_FAKECHAN(("  Total elapsed time: %u us\n",
			fake_info->highpower_elapsed_us +
			fake_info->lowpower_elapsed_us));
		}
	}

	/* Count toggle registers found during backward search
	 * Post-process delta entries to only count toggles in the last N entries
	 * (where N = max_backward_search) at the end of LowPowerChan operation
	 */
	uint32 toggle_count = 0;
	if (fake_info->toggle_detection_enabled &&
		fake_info->toggle_entries != NULL &&
		fake_info->delta_entries != NULL) {
		/* Reset all found_in_search flags first */
		for (i = 0; i < fake_info->toggle_entry_count; i++) {
			fake_info->toggle_entries[i].found_in_search = FALSE;
		}

		/* Post-process: Only count toggles in the last N delta entries
		 * We need to search backwards through N non-delay entries, not just
		 * N total entries (since delays don't contain toggles)
		 */
		uint32 start_idx = fake_info->delta_entry_count;
		uint32 entries_checked = 0;
		uint32 entries_to_check = fake_info->max_backward_search;

		/* Search backwards through last N non-delay delta_entries */
		for (i = 0; i < start_idx && entries_checked < entries_to_check; i++) {
			phy_delta_reg_entry_t *entry =
				&fake_info->delta_entries[start_idx - 1 - i];

			/* Skip delay entries and function entry markers -
			 * they don't count toward the search depth */
			if (entry->is_delay || entry->is_function_entry) {
				continue;
			}

			/* Count this non-delay entry */
			entries_checked++;

			/* Check if this entry is a toggle */
			bool toggle_dir;
			int bit_pos = is_single_bit_toggle(
				entry->orig_val, entry->write_val, &toggle_dir);

			if (bit_pos >= 0) {
				/* For PHY registers, handle broadcast address equivalence */
				uint16 check_addr = entry->addr;
				if (!entry->is_radio_reg) {
					check_addr = entry->addr & 0x3fff;
				}

				/* Find or create toggle entry */
				bool found = FALSE;
				uint32 j;
				for (j = 0; j < fake_info->toggle_entry_count; j++) {
					phy_fake_reg_toggle_entry_t *toggle_entry =
						&fake_info->toggle_entries[j];
					uint16 toggle_addr = toggle_entry->addr;
					if (!toggle_entry->is_radio_reg) {
						toggle_addr = toggle_entry->addr & 0x3fff;
					}
					if (toggle_addr == check_addr &&
						toggle_entry->is_radio_reg == entry->is_radio_reg &&
						toggle_entry->bit_pos == (uint8)bit_pos) {
						found = TRUE;
						toggle_entry->found_in_search = TRUE;
						toggle_count++;
						break;
					}
				}

				/* Add new toggle entry if not found and space available */
				if (!found && fake_info->toggle_entry_count <
					fake_info->toggle_max_entries) {
					phy_fake_reg_toggle_entry_t *toggle_entry =
						&fake_info->toggle_entries
						[fake_info->toggle_entry_count];
					toggle_entry->addr = entry->addr;
					toggle_entry->is_radio_reg = entry->is_radio_reg;
					toggle_entry->bit_pos = (uint8)bit_pos;
					toggle_entry->toggle_direction = toggle_dir;
					toggle_entry->found_in_search = TRUE;
					fake_info->toggle_entry_count++;
					toggle_count++;
				}
			}
		}
	}

	PHY_FAKECHAN(("Toggle registers (single-bit):\n"));
	PHY_FAKECHAN(("  Total toggle entries tracked: %u\n",
		fake_info->toggle_entry_count));
	PHY_FAKECHAN(("  Toggle entries found in backward search: %u\n",
		toggle_count));

	if (toggle_count > 0) {
		PHY_FAKECHAN(("  Toggle register list:\n"));
		for (i = 0; i < fake_info->toggle_entry_count; i++) {
			phy_fake_reg_toggle_entry_t *toggle =
				&fake_info->toggle_entries[i];
			if (toggle->found_in_search) {
				PHY_FAKECHAN(("    0x%04x (%s) bit[%u] %s->%s\n",
					toggle->addr,
					toggle->is_radio_reg ? "RADIO" : "PHY",
					toggle->bit_pos,
					toggle->toggle_direction ? "0" : "1",
					toggle->toggle_direction ? "1" : "0"));
			}
		}
	}

	/* Print RFSeqExt table contents if captured */
	if (fake_info->rfseqext.valid && fake_info->rfseqext.num_entries > 0) {
		PHY_FAKECHAN(("RFSeqExt Table (captured for ShrinkBW):\n"));
		PHY_FAKECHAN(("  Valid: YES, Entries: %u, Width: %u bits\n",
			fake_info->rfseqext.num_entries, fake_info->rfseqext.table_width));
		PHY_FAKECHAN(("  HighPower values:\n"));
		for (i = 0; i < fake_info->rfseqext.num_entries; i++) {
			uint64 val = fake_info->rfseqext.highpower[i];
			PHY_FAKECHAN(("    [%2u] 0x%04x_%04x_%04x_%04x\n",
				i,
				(uint16)((val >> 48) & 0xFFFF),
				(uint16)((val >> 32) & 0xFFFF),
				(uint16)((val >> 16) & 0xFFFF),
				(uint16)(val & 0xFFFF)));
			BCM_REFERENCE(val);
		}
		PHY_FAKECHAN(("  LowPower values:\n"));
		for (i = 0; i < fake_info->rfseqext.num_entries; i++) {
			uint64 val = fake_info->rfseqext.lowpower[i];
			PHY_FAKECHAN(("    [%2u] 0x%04x_%04x_%04x_%04x\n",
				i,
				(uint16)((val >> 48) & 0xFFFF),
				(uint16)((val >> 32) & 0xFFFF),
				(uint16)((val >> 16) & 0xFFFF),
				(uint16)(val & 0xFFFF)));
			BCM_REFERENCE(val);
		}
		/* Print differences between HighPower and LowPower */
		bool has_diff = FALSE;
		for (i = 0; i < fake_info->rfseqext.num_entries; i++) {
			if (fake_info->rfseqext.highpower[i] !=
				fake_info->rfseqext.lowpower[i]) {
				has_diff = TRUE;
				break;
			}
		}
		if (has_diff) {
			PHY_FAKECHAN(("  Differences (HighPower != LowPower):\n"));
			for (i = 0; i < fake_info->rfseqext.num_entries; i++) {
				uint64 hp = fake_info->rfseqext.highpower[i];
				uint64 lp = fake_info->rfseqext.lowpower[i];
				if (hp != lp) {
					PHY_FAKECHAN(("    [%2u] HP=0x%04x_%04x_%04x_%04x "
						"LP=0x%04x_%04x_%04x_%04x\n",
						i,
						(uint16)((hp >> 48) & 0xFFFF),
						(uint16)((hp >> 32) & 0xFFFF),
						(uint16)((hp >> 16) & 0xFFFF),
						(uint16)(hp & 0xFFFF),
						(uint16)((lp >> 48) & 0xFFFF),
						(uint16)((lp >> 32) & 0xFFFF),
						(uint16)((lp >> 16) & 0xFFFF),
						(uint16)(lp & 0xFFFF)));
				}
			}
		} else {
			PHY_FAKECHAN(("  HighPower and LowPower values are identical\n"));
		}
	} else {
		PHY_FAKECHAN(("RFSeqExt Table: Not captured or invalid\n"));
	}

	PHY_FAKECHAN(("=====================================\n"));
}

/* Print detailed entries
 * When is_lowpower_active is TRUE, prints restore_entries (values needed to go back to HighPower)
 * When is_lowpower_active is FALSE, prints delta_entries (values needed to go to LowPower)
 */
void
phy_fake_reg_print_entries(phy_info_t *pi, uint32 start_idx, uint32 count)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i, end_idx;
	phy_delta_reg_entry_t *entries;
	uint32 entry_count;
	const char *entry_type;
	char snapshot_hdr[96];

	if (fake_info == NULL) {
		PHY_FAKECHAN(("Fake register mode not initialized\n"));
		return;
	}

	if (fake_info->print_capture_enable) {
		/* Permanent snapshot captured just before the scan/trim cache
		 * freed its per-visit delta_entries (see
		 * phy_fake_reg_snapshot_for_print()).  Always has both orig_val
		 * and write_val for the captured visit, independent of the
		 * live is_lowpower_active/cache state. */
		entries = fake_info->print_delta_entries;
		entry_count = fake_info->print_delta_entry_count;
		snprintf(snapshot_hdr, sizeof(snapshot_hdr),
			"SNAPSHOT (path=%s reason=%s chanspec=0x%04x)",
			phy_fake_reg_path_name(fake_info->print_delta_path),
			phy_fake_reg_chansw_reason_name((uint8)fake_info->print_delta_reason),
			fake_info->print_delta_chanspec);
		entry_type = snapshot_hdr;
	} else {
		/* Use delta_entries which contain both orig_val and write_val */
		entries = fake_info->delta_entries;
		entry_count = fake_info->delta_entry_count;
		if (fake_info->is_lowpower_active) {
			/* Currently in lowpower mode - show orig_val (HighPower values) */
			entry_type = "DELTA (showing orig_val for restore to HighPower)";
		} else {
			/* Currently in highpower mode - show write_val (LowPower values) */
			entry_type = "DELTA (showing write_val for apply to LowPower)";
		}
	}

	if (entries == NULL || entry_count == 0) {
		PHY_FAKECHAN(("No %s entries available\n", entry_type));
		return;
	}

	if (start_idx >= entry_count) {
		PHY_FAKECHAN(("Start index %u exceeds entry count %u\n",
			start_idx, entry_count));
		return;
	}

	end_idx = start_idx + count;
	if (end_idx > entry_count) {
		end_idx = entry_count;
	}

	PHY_FAKECHAN(("=== PHY Fake Register %s Entries [%u-%u] ===\n",
		entry_type, start_idx, end_idx-1));
	BCM_REFERENCE(entry_type);
	if (!fake_info->print_capture_enable) {
		PHY_FAKECHAN(("is_lowpower_active: %s\n",
			fake_info->is_lowpower_active ? "TRUE" : "FALSE"));
	}
	if (fake_info->print_verbose_enable) {
		PHY_FAKECHAN(("Idx  Addr   OrigVal  WriteVal "
			"Bcast Radio Orig VcoCal Flags\n"));
		PHY_FAKECHAN(("---- ------ -------- -------- "
			"----- ----- ---- ------ -----\n"));
	} else {
		/* Compact default: addr + reg type only.  ~4x fewer bytes than
		 * the verbose format below -- a large capture (thousands of
		 * entries) in verbose form was observed contributing to
		 * console/UCLS ring gaps; this cuts the payload accordingly.
		 * Set phy_fake_reg_print_verbose_enable 1 for the full dump. */
		PHY_FAKECHAN(("Idx  Type  Addr\n"));
		PHY_FAKECHAN(("---- ----- ------\n"));
	}

	for (i = start_idx; i < end_idx; i++) {
		phy_delta_reg_entry_t *entry = &entries[i];
		const char *orig_src;

		if (entry->is_function_entry) {
			const char *func_name =
				phy_fake_reg_get_function_name(
					entry->function_id);
			PHY_FAKECHAN(("%4u [FUNC] %s\n",
				i, func_name));
			BCM_REFERENCE(func_name);
			continue;
		}
		if (entry->is_delay) {
			PHY_FAKECHAN(("%4u DELAY  %-8s %4u us\n",
				i, "N/A", entry->write_val));
		} else if (!fake_info->print_verbose_enable) {
			/* Compact default: just idx, reg type, addr. */
			PHY_FAKECHAN(("%4u %-5s 0x%04x\n",
				i, entry->is_radio_reg ? "RADIO" : "PHY",
				entry->addr));
		} else {
			/* Check if this entry is a toggle */
			uint8 toggle_bit = 0;
			bool toggle_dir = FALSE;
			bool is_toggle = is_toggle_entry(
				fake_info, entry->addr,
				entry->is_radio_reg,
				&toggle_bit, &toggle_dir);

			orig_src = entry->is_orig_from_hw ?
				"HW" : "VIRT";

			if (is_toggle) {
				PHY_FAKECHAN((
					"%4u 0x%04x 0x%04x   "
					"0x%04x   %-5s %-5s %-4s %-6s "
					"[TOGGLE bit[%u] %s->%s]\n",
					i, entry->addr,
					entry->orig_val,
					entry->write_val,
					entry->is_broadcast ?
						"YES" : "NO",
					entry->is_radio_reg ?
						"YES" : "NO",
					orig_src,
					entry->is_vcocal ? "YES" : "NO",
					toggle_bit,
					toggle_dir ? "0" : "1",
					toggle_dir ? "1" : "0"));
			} else {
				PHY_FAKECHAN((
					"%4u 0x%04x 0x%04x   "
					"0x%04x   %-5s %-5s %-4s %-6s\n",
					i, entry->addr,
					entry->orig_val,
					entry->write_val,
					entry->is_broadcast ?
						"YES" : "NO",
					entry->is_radio_reg ?
						"YES" : "NO",
					orig_src,
					entry->is_vcocal ? "YES" : "NO"));
			}
			BCM_REFERENCE(orig_src);
		}
	}
	PHY_FAKECHAN(("=======================================================\n"));
}

/* Find first occurrence of register address */
uint32
phy_fake_reg_find_addr(phy_info_t *pi, uint16 addr, uint32 start_idx)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		return 0xFFFFFFFF; /* Not found */
	}

	for (i = start_idx; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].addr == addr) {
			return i;
		}
	}

	return 0xFFFFFFFF; /* Not found */
}

/* Count occurrences of register address */
uint32
phy_fake_reg_count_addr(phy_info_t *pi, uint16 addr)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i, count = 0;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		return 0;
	}

	for (i = 0; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].addr == addr) {
			count++;
		}
	}

	return count;
}

/* Radio-specific analysis functions */

/* Get count of radio register operations */
uint32
phy_fake_reg_get_radio_count(phy_info_t *pi)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i, count = 0;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		return 0;
	}

	for (i = 0; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].is_radio_reg) {
			count++;
		}
	}

	return count;
}

/* Print summary of captured radio register accesses */
void
phy_fake_reg_print_radio_summary(phy_info_t *pi)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 radio_count = 0;
	uint32 i;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		PHY_FAKECHAN(("Fake register mode not initialized\n"));
		return;
	}

	PHY_FAKECHAN(("=== Radio Fake Register Mode Summary ===\n"));
	PHY_FAKECHAN(("Fake register mode enabled: %s\n", fake_info->enabled ? "YES" : "NO"));

	/* Count radio registers */
	for (i = 0; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].is_radio_reg) {
			radio_count++;
		}
	}

	PHY_FAKECHAN(("Total radio delta entries: %u\n", radio_count));
	PHY_FAKECHAN(("========================================\n"));
}

/* Print detailed radio register entries */
void
phy_fake_reg_print_radio_entries(phy_info_t *pi, uint32 start_idx, uint32 count)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i, printed = 0;
	phy_delta_reg_entry_t *delta_entry;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		PHY_FAKECHAN(("Fake register mode not initialized\n"));
		return;
	}

	PHY_FAKECHAN(("=== Radio Fake Register Delta Entries ===\n"));
	PHY_FAKECHAN(("Idx  Addr   WriteVal Broadcast\n"));
	PHY_FAKECHAN(("---- ------ -------- ---------\n"));

	for (i = 0; i < fake_info->delta_entry_count && printed < count; i++) {
		delta_entry = &fake_info->delta_entries[i];

		/* Only show radio register entries */
		if (!delta_entry->is_radio_reg) {
			continue;
		}

		/* Skip entries before start_idx */
		if (printed < start_idx) {
			printed++;
			continue;
		}

		PHY_FAKECHAN(("%4u 0x%04x 0x%04x    %-9s\n",
			i, delta_entry->addr, delta_entry->write_val,
			delta_entry->is_broadcast ? "YES" : "NO"));
		printed++;
	}
	PHY_FAKECHAN(("==========================================\n"));
}

/* Find first occurrence of radio register address */
uint32
phy_fake_reg_find_radio_addr(phy_info_t *pi, uint16 addr, uint32 start_idx)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		return 0xFFFFFFFF; /* Not found */
	}

	for (i = start_idx; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].is_radio_reg &&
			fake_info->delta_entries[i].addr == addr) {
			return i;
		}
	}

	return 0xFFFFFFFF; /* Not found */
}

/* Count occurrences of radio register address */
uint32
phy_fake_reg_count_radio_addr(phy_info_t *pi, uint16 addr)
{
	phy_fake_reg_info_t *fake_info = pi->fake_reg_info;
	uint32 i, count = 0;

	if (fake_info == NULL || fake_info->delta_entries == NULL) {
		return 0;
	}

	for (i = 0; i < fake_info->delta_entry_count; i++) {
		if (fake_info->delta_entries[i].is_function_entry) {
			continue;  /* Skip function entry markers */
		}
		if (fake_info->delta_entries[i].is_radio_reg &&
			fake_info->delta_entries[i].addr == addr) {
			count++;
		}
	}

	return count;
}

#endif /* FAKECHAN */
