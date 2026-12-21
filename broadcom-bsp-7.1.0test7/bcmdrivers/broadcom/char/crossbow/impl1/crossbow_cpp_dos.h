/*
  <:copyright-BRCM:2026:DUAL/GPL:standard

  Copyright (c) 2026 Broadcom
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
/*Parts of code gennearted using genAI/Cursor*/
#ifndef __CROSSBOW_CPP_DOS_H__
#define __CROSSBOW_CPP_DOS_H__

#include <linux/types.h>

/* CPP-DoS TCAM has exactly 8 entries (priority encoder picks the
 * lowest-numbered matching entry).
 */
#define CPP_DOS_TCAM_ENTRIES            8

/* Global rate-meter defaults, written by cpp_dos_tcam_init().
 *
 * T_REFRESH unit is 40 ns (the same SDIV tick used by every other
 * Crossbow shaper/meter). T_REFRESH = 0xC3 = 195 -> 195 * 40 ns = 7800 ns.
 * TOKEN_SIZE_EXP = 4 -> 1 token represents 1/16 byte.
 *
 * Together: a 100 Mbps line consumes ~ 12.5 MB/s. Per 7.8us refresh
 * that's ~97.5 bytes, or 97.5 * 16 = 1560 tokens. So MAX_REFRESH 1560
 * caps that policer at 100 Mbps wire rate.
 */
#define CPP_DOS_T_REFRESH_DEFAULT       0x0C3   /* 7800 ns */
#define CPP_DOS_T_REFRESH_TICK_NS       40
#define CPP_DOS_TOKEN_SIZE_EXP_DEFAULT  4       /* 1 byte = 16 tokens */

/* Field widths (clamp helpers) */
#define CPP_DOS_MAX_REFRESH_BITS        16      /* MAX_REFRESH is 16 bits */
#define CPP_DOS_MAX_THRESHOLD_BITS      29      /* MAX_THRESHOLD is 29 bits */

/* TCAM command opcodes. The host writes one of these into
 * CPP_DOS_CAM_CMD.cmd with START_BUSY=1, then polls START_BUSY until 0.
 */
enum cpp_dos_tcam_opcode {
    CPP_DOS_CMD_WRIDX    = 0x0, /* write entry at IDX with DATA/MASK */
    CPP_DOS_CMD_CAMWR    = 0x1, /* auto-allocate; HW returns IDX */
    CPP_DOS_CMD_RDIDX    = 0x2, /* read DATA/MASK from entry IDX */
    CPP_DOS_CMD_SEARCH   = 0x3, /* return IDX of matching DATA, no write */
    CPP_DOS_CMD_CLR      = 0x4, /* clear entry matching DATA */
    CPP_DOS_CMD_CLRIDX   = 0x5, /* clear entry at IDX */
    CPP_DOS_CMD_INIT_CAM = 0x7, /* clear all entries */
};

/* Bitmask selecting which of the 4 CPP instances a rule is applied to.
 *
 * Bit N corresponds to CPPn:
 *   bit 0 = CPP0 (Ethernet port 0)
 *   bit 1 = CPP1 (Ethernet port 1)
 *   bit 2 = CPP2 (Ethernet port 2)
 *   bit 3 = CPP3 (CAIB / CPU acceleration interface)
 *
 * CPP_DOS_ALL_INSTANCES (0xF) means all four — use this for generic
 * DoS rules that should police traffic from any port.  Pass a single-bit
 * value to restrict a rule to one port (e.g. WAN-only SYN rate limiting).
 */
#define CPP_DOS_ALL_INSTANCES     0xF
#define CPP_DOS_INST_MASK_CPP0    (1U << 0)
#define CPP_DOS_INST_MASK_CPP1    (1U << 1)
#define CPP_DOS_INST_MASK_CPP2    (1U << 2)
#define CPP_DOS_INST_MASK_CPP3    (1U << 3)

/* One-shot init (called from crossbow_cpol_init() or crossbow_hw startup).
 *
 * Programs CPP_DOS_RATE_METERS_COMMON_CFG with the default T_REFRESH /
 * TOKEN_SIZE_EXP, flushes the TCAM via CMD_INIT_CAM, and clears the
 * NOT_IN_PROFILE_ACT_VECT register so no rule drops until the user
 * explicitly installs one via procfs.
 *
 * Returns 0 on success, negative errno on register access failure.
 */
int cpp_dos_tcam_init(void);

/* Allocate a new TCAM rule at a specific instance and index.
 *
 * @cpp_inst     CPP instance (0..3).
 * @hw_idx       TCAM entry index (0..7).
 * @protocol     L4 protocol byte (IPv4 protocol or IPv6 next-header,
 *               e.g. 6 = TCP, 17 = UDP, 1 = ICMPv4, 58 = ICMPv6).
 * @type_flags   TCP flags byte (if TCP) or ICMP type (if ICMP), 0 if
 *               unused (combine with a mask that ignores this byte).
 * @dst_port     L4 destination port 0..65535. 0 if unused.
 * @mask         32-bit mask. Bits set to 1 require an exact match
 *               against the corresponding bit of the data word
 *               (proto[31:24] type[23:16] dport[15:0]). Bits cleared
 *               are wildcards.
 * @rate_bps     Maximum rate in bits per second (wire rate).
 * @burst_bytes  Burst tolerance in bytes.
 *
 * Returns:
 *   0       on success.
 *   -EEXIST if the requested [cpp_inst][hw_idx] is already in use.
 *   -EINVAL on bad parameters.
 *   -EBUSY  if the HW CMD didn't complete within the timeout.
 */
int cpp_dos_tcam_add_rule(uint8_t cpp_inst, uint8_t hw_idx,
                          uint8_t protocol, uint8_t type_flags,
                          uint16_t dst_port, uint32_t mask,
                          uint64_t rate_bps, uint32_t burst_bytes);

/* Delete a rule at the given CPP instance and TCAM index. Also clears the rule's bit in
 * NOT_IN_PROFILE_ACT_VECT and disables its rate meter.
 *
 * Returns -EINVAL if idx >= 8 or the slot is not in use, -EBUSY on HW
 * CMD timeout, 0 on success.
 */
int cpp_dos_tcam_del_rule(uint8_t cpp_inst, uint8_t hw_idx);

/* Flush all 8 entries via CMD_INIT_CAM, clear NOT_IN_PROFILE_ACT_VECT,
 * and disable all rate meters. Returns 0 / -EBUSY.
 */
int cpp_dos_tcam_flush(void);

/* Return the live per-entry rate-meter status: in-profile flag (1 means
 * the bucket has tokens / packets are passing) and current bucket count
 * in tokens. Useful for tuning / debugging via /proc.
 *
 * idx must be 0..7. Returns -EINVAL on bad idx or unallocated slot.
 */
int cpp_dos_tcam_get_status(uint8_t cpp_inst, uint8_t hw_idx, int *in_profile,
                            uint32_t *bucket_count_tokens);

/* Read the global 32-bit packet discard counter (free-running). */
int cpp_dos_tcam_get_drop_count(uint32_t *count);

/* Token-math helpers. Exposed so the test suite and the procfs dump
 * code can verify and display the values that get programmed.
 *
 *   max_refresh = (rate_bps / 8) * (T_REFRESH * 40e-9) * (1 << TOKEN_SIZE_EXP)
 *   max_threshold = burst_bytes << TOKEN_SIZE_EXP
 *
 * Both are clamped to their respective field widths.
 */
uint32_t cpp_dos_rate_bps_to_max_refresh(uint64_t rate_bps);
uint32_t cpp_dos_burst_bytes_to_max_threshold(uint32_t burst_bytes);

/* /proc/crossbow/cpp_dos/{config,rules,status,stats} */
int cpp_dos_tcam_proc_init(void);
void cpp_dos_tcam_proc_exit(void);

#endif /* __CROSSBOW_CPP_DOS_H__ */
