/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#ifndef _ACPE_API_H_
#define _ACPE_API_H_

#include <linux/types.h>
#include <linux/nbuff.h> /* because wkbuff.h is included in nbuff.h */

#ifndef CONFIG_BCM_WKB
/* FIXME: temporary definition when WKB is not enabled (non-WLAN builds). */
typedef u64 vu64_t;
#endif

/**
 * DOC: ACPE Public API
 *
 * This header provides the public API for the ACPE (ARM Cache Prefetch Engine)
 * module. Users of ACPE should only include this header and use the opaque
 * handle types and functions defined here.
 */

/* Forward declaration for opaque handle */
struct acpe_resource;

/**
 * typedef acpe_handle_t - Opaque handle for ACPE resources
 *
 * This handle represents an allocated ACPE resource. Users should not
 * access the internals of this structure directly.
 */
typedef struct acpe_resource *acpe_handle_t;

/* Number of entries in the ACPE resource pool, HW and SW together */
#define ACPE_MAX_RESOURCES	16

/**
 * enum acpe_request_type - ACPE resource request type
 * @ACPE_REQUEST_PRIVILEGED_HW: Reserve first HW cmd, fallback to SW
 * @ACPE_REQUEST_PREFER_HW: Use HW if available, fallback to SW
 * @ACPE_REQUEST_SW_ONLY: Always use SW
 *
 * Defines the type of resource allocation requested from ACPE.
 */
enum acpe_request_type {
	ACPE_REQUEST_PRIVILEGED_HW = 0,
	ACPE_REQUEST_PREFER_HW = 1,
	ACPE_REQUEST_SW_ONLY = 2,
};

/**
 * enum acpe_rule_well_known - Well-known ACPE rule indices
 * @ACPE_RULE_LINE: the cache line at the address (HW and SW)
 * @ACPE_RULE_WKB: the 4 cache lines of the WKB (HW and SW)
 * @ACPE_RULE_HEADROOM: RxStatus + D11 header, 2 headroom lines (HW and SW)
 * @ACPE_RULE_SW_LINE: as ACPE_RULE_LINE, SW only; partner of a HW frag walk
 * @ACPE_RULE_SW_WKB: as ACPE_RULE_WKB, SW only; partner of a HW link walk
 * @ACPE_RULE_SW_HEADROOM: as ACPE_RULE_HEADROOM, SW only; partner of RX_FRAGS
 * @ACPE_RULE_RX_FRAGS: headroom, then one line at each frag_data[i] (HW only)
 * @ACPE_RULE_FRAG_TARGET: applied by the frag iterator to each frag_data[i];
 *                         not invoked directly (HW only)
 * @ACPE_RULE_WKB_LINKS: the WKB, then the same on up to ACPE_WALK_LENGTH
 *                       linked WKBs (HW only)
 *
 * Rules missing from a mode's mask below do nothing in that mode.
 */
typedef enum acpe_rule_well_known {
	ACPE_RULE_LINE		= 0,
	ACPE_RULE_WKB		= 1,
	ACPE_RULE_HEADROOM	= 2,
	ACPE_RULE_SW_LINE	= 3,
	ACPE_RULE_SW_WKB	= 4,
	ACPE_RULE_SW_HEADROOM	= 5,
	ACPE_RULE_RX_FRAGS	= 6,
	ACPE_RULE_FRAG_TARGET	= 13,
	ACPE_RULE_WKB_LINKS	= 15,
} acpe_rule_well_known_t;

#define ACPE_RULE(r)		(1u << (r))

/* Rules each mode runs. The rest are no-ops in that mode. */
#define ACPE_RULES_BOTH		(ACPE_RULE(ACPE_RULE_LINE) | ACPE_RULE(ACPE_RULE_WKB) | \
				 ACPE_RULE(ACPE_RULE_HEADROOM))
#define ACPE_RULES_HW		(ACPE_RULES_BOTH | ACPE_RULE(ACPE_RULE_RX_FRAGS) | \
				 ACPE_RULE(ACPE_RULE_FRAG_TARGET) | \
				 ACPE_RULE(ACPE_RULE_WKB_LINKS))
#define ACPE_RULES_SW		(ACPE_RULES_BOTH | ACPE_RULE(ACPE_RULE_SW_LINE) | \
				 ACPE_RULE(ACPE_RULE_SW_WKB) | \
				 ACPE_RULE(ACPE_RULE_SW_HEADROOM))

/* How many buffers one link or frag walk visits */
#define ACPE_WALK_LENGTH	8

/* Rules that follow links: send one per ACPE_WALK_LENGTH buffers */
#define ACPE_RULES_WALK		ACPE_RULE(ACPE_RULE_WKB_LINKS)

/**
 * acpe_request - Request an ACPE resource
 * @name: Name of the requester (for tracking/debugging)
 * @unit: Unit number of the requester
 * @type: Type of resource requested
 *
 * Allocates an ACPE resource based on the request type. The function will
 * attempt to allocate hardware resources if available and requested, falling
 * back to software emulation as needed.
 *
 * Return: Opaque handle to allocated resource, or NULL on failure
 */
acpe_handle_t acpe_request(const char *name, int unit,
			   enum acpe_request_type type);

/**
 * acpe_invoke - Invoke ACPE prefetch operation
 * @handle: ACPE resource handle (can be NULL for fallback to SW)
 * @vaddr: Virtual address to prefetch
 * @rule_wkn: Rule index to apply for prefetch pattern
 *
 * Executes a prefetch operation using the specified resource handle.
 * If handle is NULL, the function falls back to software prefetch.
 */
void acpe_invoke(acpe_handle_t handle, void *vaddr,
		 acpe_rule_well_known_t rule_wkn);

/**
 * acpe_release - Release an ACPE resource
 * @handle: ACPE resource handle to release
 *
 * Releases a previously allocated ACPE resource, making it available
 * for other requesters. After calling this function, the handle should
 * not be used.
 *
 * Return: 0 on success, negative error code on failure
 */
int acpe_release(acpe_handle_t handle);

/**
 * acpe_invoke_direct - Invoke ACPE prefetch directly on resource pool entry
 * @num: Index into the acpe_resource_pool (0 to ACPE_MAX_RESOURCES-1)
 * @vaddr: Virtual address to prefetch
 * @rule_wkn: Rule index to apply for prefetch pattern
 *
 * This is an "unmanaged" API that directly accesses the resource pool
 * without checking if the resource has been requested. It uses the
 * underlying HW or SW resource at the specified index directly.
 *
 * Warning: This API bypasses resource allocation checks. The caller
 * is responsible for ensuring the resource at the given index is
 * properly configured.
 */
void acpe_invoke_direct(int num, void *vaddr, acpe_rule_well_known_t rule_wkn);

/**
 * acpe_index - Pool index of a handle, for acpe_invoke_direct()
 * @handle: ACPE resource handle
 *
 * Return: index into the resource pool, or -1 for a NULL handle
 */
int acpe_index(acpe_handle_t handle);

/**
 * acpe_is_hw - Check whether a handle is backed by the HW engine
 * @handle: ACPE resource handle
 *
 * Return: true for a HW resource, false for a SW or NULL handle
 */
bool acpe_is_hw(acpe_handle_t handle);

#if defined(CONFIG_BCM_WKB) && !defined(BCM_WKB_LITE)

#include <linux/wkbuff_prefetch.h>

/*
 * Line rules run inline in the caller, as CPU prefetches into L1: the CPU
 * beats the engine where a prefetch is issued just before use (it fills L2).
 * The SW_* rules are the CPU partners of HW walks; a caller with a HW entry
 * skips them.
 */
#define ACPE_RULES_INLINE	(ACPE_RULES_BOTH | ACPE_RULE(ACPE_RULE_SW_LINE) | \
				 ACPE_RULE(ACPE_RULE_SW_WKB) | \
				 ACPE_RULE(ACPE_RULE_SW_HEADROOM))

/* Run a line rule on the CPU; with a constant rule this folds to its prefetches */
static __always_inline void acpe_prefetch_inline(void *vaddr,
						 acpe_rule_well_known_t rule_wkn)
{
	wkbuff_t *wkb = (wkbuff_t *)PNBUFF_2_PBUF(vaddr);

	switch (rule_wkn) {
	case ACPE_RULE_LINE:
	case ACPE_RULE_SW_LINE:
		wkb_pref_line(vaddr);
		break;
	case ACPE_RULE_WKB:
	case ACPE_RULE_SW_WKB:
		wkb_pref(wkb, WKB_PREF_ALL_WKBUFF);
		break;
	case ACPE_RULE_HEADROOM:
	case ACPE_RULE_SW_HEADROOM:
		wkb_pref_headroom(wkb);
		break;
	default:
		break;
	}
}

/**
 * acpe_prefetch - Prefetch for a rule: inline for line rules, else pool entry num
 * @num: Index into the acpe_resource_pool, as for acpe_invoke_direct()
 * @vaddr: Address; may carry pnbuff tag bits
 * @rule_wkn: Rule index; a constant at the call site
 */
static __always_inline void acpe_prefetch(int num, void *vaddr,
					  acpe_rule_well_known_t rule_wkn)
{
	if (ACPE_RULES_INLINE & ACPE_RULE(rule_wkn))
		acpe_prefetch_inline(vaddr, rule_wkn);
	else
		acpe_invoke_direct(num, vaddr, rule_wkn);
}

#endif /* CONFIG_BCM_WKB && !BCM_WKB_LITE */

#endif /* _ACPE_API_H_ */

