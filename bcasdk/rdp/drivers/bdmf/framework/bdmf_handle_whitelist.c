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
 * bdmf_handle_whitelist.c
 *
 * Kernel-side whitelist of valid BDMF handles.  See bdmf_handle_whitelist.h
 * for the rationale and public API.
 *
 * Implementation: a bdmf_lock-protected chained hash table (1024 buckets) with
 * per-entry allocation from a dedicated kmem_cache.
 *******************************************************************/

#include <bdmf_system.h>

#include "bdmf_handle_whitelist.h"

/* Number of hash buckets = 2^BDMF_WL_BITS */
#define BDMF_WL_BITS  8

#ifdef RDP_SIM
/* ---- Userspace (RDP_SIM) stubs ------------------------------------------- *
 * In simulation there is no ioctl boundary, so all whitelist checks trivially
 * pass and add/remove/init/exit are no-ops.
 */

int  bdmf_wl_init(void)                             { return 0; }
void bdmf_wl_exit(int do_lock)                      { (void)do_lock; }
void bdmf_wl_add(void *ptr, bdmf_wl_kind_t kind, int do_lock)
{
    (void)ptr; (void)kind; (void)do_lock;
}
void bdmf_wl_remove(void *ptr, int do_lock)         { (void)ptr; (void)do_lock; }
int bdmf_wl_check(void *ptr, unsigned int kinds, int do_lock)
{
    (void)ptr; (void)kinds; (void)do_lock;
    return 1;
}

#else /* !RDP_SIM */
/* ---- Kernel implementation ----------------------------------------------- */

#include <linux/hashtable.h>
#include <linux/slab.h>
#include <bdmf_interface.h>

struct bdmf_wl_entry {
    void             *ptr;    /**< registered kernel pointer */
    bdmf_wl_kind_t    kind;    /**< actual handle kind */
    struct hlist_node  hnode; /**< intrusive hash-table node */
};

static DEFINE_HASHTABLE(bdmf_wl_ht, BDMF_WL_BITS);
static struct kmem_cache *bdmf_wl_cache;

/* ---- public API --------------------------------------------------------- */

int bdmf_wl_init(void)
{
    hash_init(bdmf_wl_ht);
    bdmf_wl_cache = kmem_cache_create("bdmf_wl",
                                      sizeof(struct bdmf_wl_entry),
                                      0, SLAB_HWCACHE_ALIGN, NULL);
    if (!bdmf_wl_cache) {
        BDMF_TRACE_ERR("bdmf_wl: failed to create slab cache\n");
        return -ENOMEM;
    }
    return 0;
}

void bdmf_wl_exit(int do_lock)
{
    struct bdmf_wl_entry *e;
    struct hlist_node *tmp;
    int bkt;

    if (do_lock)
        bdmf_lock();
    hash_for_each_safe(bdmf_wl_ht, bkt, tmp, e, hnode) {
        hash_del(&e->hnode);
        kmem_cache_free(bdmf_wl_cache, e);
    }
    if (do_lock)
        bdmf_unlock();

    kmem_cache_destroy(bdmf_wl_cache);
    bdmf_wl_cache = NULL;
}

void bdmf_wl_add(void *ptr, bdmf_wl_kind_t kind, int do_lock)
{
    struct bdmf_wl_entry *e;

    if (WARN_ON(!bdmf_wl_cache))
        return;

    e = kmem_cache_alloc(bdmf_wl_cache, GFP_ATOMIC);
    if (WARN_ON(!e))
        return;

    e->ptr = ptr;
    e->kind = kind;
    if (do_lock)
        bdmf_lock();
    hash_add(bdmf_wl_ht, &e->hnode, (unsigned long)ptr);
    if (do_lock)
        bdmf_unlock();
}

void bdmf_wl_remove(void *ptr, int do_lock)
{
    struct bdmf_wl_entry *e;
    struct hlist_node *tmp;

    if (do_lock)
        bdmf_lock();
    hash_for_each_possible_safe(bdmf_wl_ht, e, tmp, hnode, (unsigned long)ptr) {
        if (e->ptr == ptr) {
            hash_del(&e->hnode);
            if (do_lock)
                bdmf_unlock();
            kmem_cache_free(bdmf_wl_cache, e);
            return;
        }
    }
    if (do_lock)
        bdmf_unlock();
    /* Not found — log but do not crash; could be a stack-allocated mattr */
    BDMF_TRACE_DBG("bdmf_wl: bdmf_wl_remove: ptr %px not in whitelist\n", ptr);
}

int bdmf_wl_check(void *ptr, unsigned int kinds, int do_lock)
{
    struct bdmf_wl_entry *e;
    int found = 0;

    if (do_lock)
        bdmf_lock();
    hash_for_each_possible(bdmf_wl_ht, e, hnode, (unsigned long)ptr) {
        if (e->ptr == ptr) {
            found = !!(e->kind & kinds);
            break;
        }
    }
    if (do_lock)
        bdmf_unlock();
    return found;
}
EXPORT_SYMBOL(bdmf_wl_check);

#endif /* RDP_SIM */

