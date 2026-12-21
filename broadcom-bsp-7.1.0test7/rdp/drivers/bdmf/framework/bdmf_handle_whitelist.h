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


/*******************************************************************
 * bdmf_handle_whitelist.h
 *
 * Kernel-side whitelist of every valid BDMF handle that has been exposed to
 * userspace.  Membership and the registered handle kind (not a magic-byte
 * comparison) validate a pointer supplied through an ioctl.
 *
 * The magic fields in the BDMF structures are kept for defence-in-depth
 * (they help debuggers and the use-after-free poison value BDMF_INVALID_MAGIC
 * gives an extra safety net), but the ioctl boundary validation is performed
 * exclusively via this whitelist.
 *******************************************************************/

#ifndef _BDMF_HANDLE_WHITELIST_H_
#define _BDMF_HANDLE_WHITELIST_H_

typedef enum {
    BDMF_WL_OBJECT = 1U << 0,
    BDMF_WL_TYPE   = 1U << 1,
    BDMF_WL_MATTR  = 1U << 2,
    BDMF_WL_LINK   = 1U << 3
} bdmf_wl_kind_t;

/**
 * Initialise the whitelist subsystem.  Must be called once from bdmf_init()
 * before any object is created.
 *
 * Returns 0 on success, negative errno on failure.
 */
int  bdmf_wl_init(void);

/**
 * Tear down the whitelist and free all remaining entries.
 * Called from bdmf_exit().
 *
 * @do_lock: non-zero if the function should acquire/release bdmf_lock
 *           internally; zero if the caller already holds bdmf_lock.
 */
void bdmf_wl_exit(int do_lock);

/**
 * Register @ptr as a valid handle of @kind (one bdmf_wl_kind_t value).
 * Called at every object/type/link/mattr creation point.
 *
 * @do_lock: non-zero if the function should acquire/release bdmf_lock
 *           internally; zero if the caller already holds bdmf_lock.
 */
void bdmf_wl_add(void *ptr, bdmf_wl_kind_t kind, int do_lock);

/**
 * Deregister @ptr.  Called at every object/type/link/mattr destruction point.
 *
 * @do_lock: non-zero if the function should acquire/release bdmf_lock
 *           internally; zero if the caller already holds bdmf_lock.
 */
void bdmf_wl_remove(void *ptr, int do_lock);

/**
 * Return 1 iff @ptr is registered with a kind accepted by @kinds.
 * @kinds: bitwise OR of accepted bdmf_wl_kind_t values.
 * The supplied pointer is not dereferenced during validation.
 *
 * @do_lock: non-zero if the function should acquire/release bdmf_lock
 *           internally; zero if the caller already holds bdmf_lock.
 */
int bdmf_wl_check(void *ptr, unsigned int kinds, int do_lock);


#endif /* _BDMF_HANDLE_WHITELIST_H_ */
