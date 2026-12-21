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

/*
 *******************************************************************************
 * File Name  : bcm_shmring.h
 *
 * Description: Single-producer, single-consumer ring shared between the kernel,
 *              userspace and DMA masters.
 *
 * One allocation holds the ring, followed by one control page. Userspace maps
 * the control page at pgoff 0 of the queue, reads bcm_shmring_info_t from it,
 * then maps the ring at pgoff 1.
 *
 * Rules every side relies on:
 * - Each shared field has one writer. The producer writes prod and the
 *   producer stats; the consumer writes cons and the consumer stats; the
 *   creator writes bcm_shmring_info_t once, before anything is mapped.
 * - Each side keeps its view of the ring (base, depth, mask, entry size) in a
 *   private handle and never reads it back from the shared page.
 * - A peer's index is read once, validated against depth, and used only to
 *   decide full or empty. Slot addresses come from the side's own index and
 *   private mask, so a bad peer value cannot move an access outside the ring.
 * - The shared page holds no pointers.
 * - Ring pages the kernel or a device fills are mapped read-only, and only the
 *   file holding the consumer claim may map the control page writable.
 *
 *******************************************************************************
 */

#ifndef __BCM_SHMRING_H_INCLUDED__
#define __BCM_SHMRING_H_INCLUDED__

#if defined(__KERNEL__)
#include <linux/types.h>
#include <linux/build_bug.h>
#include <linux/stddef.h>
#include <linux/ioctl.h>
#else
#include <stdint.h>
#include <stddef.h>
#include <sys/ioctl.h>
#endif

/*******************************************************************************
 *
 * ABI v1: control page layout, shared by kernel, userspace and devices
 *
 *******************************************************************************/

#define BCM_SHMRING_MAGIC       0x42534D52u     /* "BSMR" */
#define BCM_SHMRING_ABI_MAJOR   1               /* incompatible change */
#define BCM_SHMRING_ABI_MINOR   0               /* compatible addition */

/* Indices are free-running u16, so (prod - cons) is unambiguous only up to 2^15. */
#define BCM_SHMRING_DEPTH_MIN   2
#define BCM_SHMRING_DEPTH_MAX   32768
#define BCM_SHMRING_ENTRY_MAX   65535           /* Runner's entry_size is 16 bits */

/* Mapping offsets, in pages, relative to the queue's pgoff base. */
#define BCM_SHMRING_PGOFF_CTRL  0
#define BCM_SHMRING_PGOFF_RING  1

/* bcm_shmring_info_t.flags */
#define BCM_SHMRING_F_PROD_KERNEL  (1u << 0)
#define BCM_SHMRING_F_PROD_DEVICE  (1u << 1)  /* DMA master; consumer uses outer-shareable barriers */
#define BCM_SHMRING_F_PROD_USER    (1u << 2)
#define BCM_SHMRING_F_RING_RO      (1u << 3)  /* ring pages are mapped read-only */
#define BCM_SHMRING_F_DOORBELL     (1u << 4)  /* consumer must honour cons_event */
#define BCM_SHMRING_F_WAKE_EVENT   (1u << 5)  /* producer honours prod_event */
#define BCM_SHMRING_F_IDX_PACKED   (1u << 6)  /* prod and cons share one 32-bit word */
#define BCM_SHMRING_F_PROD_MASK    (BCM_SHMRING_F_PROD_KERNEL | BCM_SHMRING_F_PROD_DEVICE | \
                                    BCM_SHMRING_F_PROD_USER)
#define BCM_SHMRING_F_ALL          ((1u << 7) - 1)

/* cons_flags, written by the consumer */
#define BCM_SHMRING_CF_WAKE_EVENT  (1u << 0)  /* consumer maintains prod_event */

/*
 * Doorbell, rung by the consumer of a BCM_SHMRING_F_DOORBELL ring when its
 * release crosses cons_event. The argument is the queue id by value (0 on a
 * single-queue fd), so no struct crosses and the 32-bit compat path needs no
 * translation. Returns the entries now available at cons, or -1/errno. The
 * driver's ioctl handler forwards it to the queue's relay, for the file that
 * holds the claim only (EPERM otherwise).
 */
#define BCM_SHMRING_IOC_TYPE       0xB5
#define BCM_SHMRING_IOC_DOORBELL   _IO(BCM_SHMRING_IOC_TYPE, 0x01)

/*
 * Event-index test, as in virtio's vring_need_event(): true iff event lies in
 * [old, new), i.e. an index moving from old to new has passed the point the
 * other side asked to hear about. Exact over the whole u16 space.
 */
static inline int bcm_shmring_need_event(uint16_t event, uint16_t new_idx, uint16_t old_idx)
{
    return (uint16_t)(new_idx - event - 1) < (uint16_t)(new_idx - old_idx);
}

/* Written once by the creator, before any mapping exists; never read back by it. */
typedef struct {
    uint32_t magic;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t info_size;          /* sizeof(bcm_shmring_info_t) as the creator built it */
    uint32_t flags;              /* BCM_SHMRING_F_* */
    uint32_t depth;              /* power of 2, BCM_SHMRING_DEPTH_MIN..MAX */
    uint32_t entry_size;         /* bytes per slot; 0 for a ring that carries no data */
    uint32_t ring_map_size;      /* bytes mapped at BCM_SHMRING_PGOFF_RING; 0 if none */
    uint16_t prod_off;           /* byte offsets within the control page */
    uint16_t cons_off;
    uint16_t prod_event_off;
    uint16_t cons_event_off;
    uint16_t cons_flags_off;
    uint16_t pstats_off;         /* 0: no producer stats block */
    uint16_t cstats_off;         /* 0: no consumer stats block */
    uint16_t reserved0;
    uint32_t required_flags;     /* flags a consumer must understand, else refuse the ring */
    uint32_t reserved[4];
} bcm_shmring_info_t;

/* Producer stats, written by the producer only. Informational: a 64-bit
 * counter read by 32-bit userspace can tear. */
typedef struct {
    uint64_t writes;
    uint64_t write_bytes;
    uint64_t discards;
    uint64_t discard_bytes;
    uint64_t peer_invalid;
} bcm_shmring_pstats_t;

/* Consumer stats, written by the consumer only. */
typedef struct {
    uint64_t reads;
} bcm_shmring_cstats_t;

/* Field placement in the control page. The consumer's fields are split by
 * write frequency: cons changes on every release, while prod_event and
 * cons_flags change only when the consumer is about to sleep but are read on
 * every publish. The packed layout puts cons at +2 in prod's 32-bit word,
 * which is the word Runner firmware reads and writes. */
#define BCM_SHMRING_OFF_INFO        0x000
#define BCM_SHMRING_OFF_PROD        0x040   /* producer line */
#define BCM_SHMRING_OFF_CONS_EVENT  0x044
#define BCM_SHMRING_OFF_CONS        0x080   /* consumer index line */
#define BCM_SHMRING_OFF_CONS_PACKED 0x042
#define BCM_SHMRING_OFF_CSTATS      0x088
#define BCM_SHMRING_OFF_PROD_EVENT  0x0C0   /* consumer event line */
#define BCM_SHMRING_OFF_CONS_FLAGS  0x0C4
#define BCM_SHMRING_OFF_PSTATS      0x100   /* producer stats line */
#define BCM_SHMRING_CTRL_USED       0x140   /* everything above fits below this */

#if defined(__KERNEL__)
#define BCM_SHMRING_STATIC_ASSERT(_e) static_assert(_e, #_e)
#elif defined(__cplusplus)
#define BCM_SHMRING_STATIC_ASSERT(_e) static_assert(_e, #_e)
#else
#define BCM_SHMRING_STATIC_ASSERT(_e) _Static_assert(_e, #_e)
#endif

BCM_SHMRING_STATIC_ASSERT(sizeof(bcm_shmring_info_t) == 64);
BCM_SHMRING_STATIC_ASSERT(offsetof(bcm_shmring_info_t, required_flags) == 44);
BCM_SHMRING_STATIC_ASSERT(sizeof(bcm_shmring_pstats_t) == 40);
BCM_SHMRING_STATIC_ASSERT(sizeof(bcm_shmring_cstats_t) == 8);
BCM_SHMRING_STATIC_ASSERT(BCM_SHMRING_OFF_PSTATS + sizeof(bcm_shmring_pstats_t) <=
                          BCM_SHMRING_CTRL_USED);
BCM_SHMRING_STATIC_ASSERT(BCM_SHMRING_OFF_PROD % 4 == 0 &&
                          BCM_SHMRING_OFF_CONS_PACKED == BCM_SHMRING_OFF_PROD + 2);

/*******************************************************************************
 *
 * Kernel side
 *
 *******************************************************************************/

#if defined(__KERNEL__)

#include <linux/compiler.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/kref.h>
#include <linux/spinlock.h>
#include <linux/mm.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/dma-mapping.h>
#include <linux/log2.h>
#include <linux/string.h>
#include <linux/version.h>
#include <asm/barrier.h>

#if defined(__BIG_ENDIAN)
#error "bcm_shmring: the control page is little-endian; Runner's packed index word depends on it"
#endif

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 3, 0))
#define bcm_shmring_vm_flags_set_(_vma, _f)     vm_flags_set(_vma, _f)
#define bcm_shmring_vm_flags_clear_(_vma, _f)   vm_flags_clear(_vma, _f)
#else
#define bcm_shmring_vm_flags_set_(_vma, _f)     ((_vma)->vm_flags |= (_f))
#define bcm_shmring_vm_flags_clear_(_vma, _f)   ((_vma)->vm_flags &= ~(_f))
#endif

struct bcm_shmring_cfg {
    uint32_t depth;
    uint32_t entry_size;
    uint32_t flags;              /* BCM_SHMRING_F_*: one producer type, plus IDX_PACKED */
    struct device *dma_dev;      /* non-NULL: coherent memory a device can write;
                                  * NULL: vmalloc, CPU access only */
};

/* What a device producer is programmed with. */
struct bcm_shmring_hw_info {
    void *ring;                  /* kernel VA of slot 0 */
    dma_addr_t ring_dma;         /* DMA address of slot 0; 0 without a dma_dev */
    uint32_t idx_word_off;       /* prod's byte offset from slot 0 */
    uint32_t depth;
    uint32_t entry_size;
};

/* The ring object. Its fields are the kernel's private copy of everything the
 * shared page also describes; none of them is ever read back from the page. */
struct bcm_shmring {
    struct kref ref;             /* owner + one per VMA */
    /* Claim, writable-mapping count, attach state. Taken with softirqs off,
     * so callers may hold their own spin_lock_bh() lock around claim and attach
     * calls; never taken from hard-IRQ context. */
    spinlock_t lock;
    uint32_t depth;
    uint32_t entry_size;
    uint32_t flags;
    uint16_t mask;
    uint16_t origin;             /* where prod and cons started */
    uint32_t ring_map_size;
    size_t alloc_size;
    uint8_t *buf;                /* ring at +0, control page at +ring_map_size */
    dma_addr_t dma;
    struct device *dma_dev;
    uint16_t prod_off;
    uint16_t cons_off;
    uint16_t pstats_off;
    uint16_t prod_event_off;
    uint16_t cons_event_off;
    uint16_t cons_flags_off;

    /* The consumer claim follows an open file. claim_file is compared, never
     * dereferenced, and the driver drops it from that file's .release. */
    struct file *claim_file;
    unsigned int wmaps;          /* writable control-page VMAs, in every process */
    bool claim_had_wmap;         /* claim_file has had a writable control VMA */
    bool prod_attached;          /* a producer or a relay */
};

/* Kernel producer handle, owned by the producing driver and never mapped. The
 * caller serializes every call on one handle. */
struct bcm_shmring_prod {
    uint8_t *ring;               /* kernel VA of slot 0 */
    uint32_t entry_size;
    uint32_t depth;
    uint16_t mask;
    uint16_t idx;                /* next slot to fill; authoritative */
    uint16_t pub;                /* last value published */
    uint16_t cons_cache;         /* last validated consumer index */
    uint16_t *prod_p;            /* into the control page */
    const uint16_t *cons_p;
    const uint16_t *prod_event_p;
    const uint32_t *cons_flags_p;
    bool wake_event;             /* ring created BCM_SHMRING_F_WAKE_EVENT */
    bcm_shmring_pstats_t *pstats_p;  /* published copy; NULL if the layout has none */
    bcm_shmring_pstats_t stats;      /* authoritative */
};

/*
 * Relay for a BCM_SHMRING_F_DOORBELL ring: a device fills the ring, but its
 * consumer index is a register the kernel moves. The relay publishes prod from
 * what the hardware reports and hands back to the hardware what the consumer
 * releases. Owned by the backend driver, which serializes every call on one
 * relay under its own lock (interrupt vs doorbell).
 */
struct bcm_shmring_relay {
    uint16_t *prod_p;
    const uint16_t *cons_p;
    uint16_t *cons_event_p;
    const uint16_t *prod_event_p;
    const uint32_t *cons_flags_p;
    uint32_t depth;
    bool wake_event;
    uint16_t synced;             /* entries already handed back to the hardware */
    uint16_t published;          /* entries made visible to the consumer */
    uint64_t peer_invalid;
};

static inline uint8_t *bcm_shmring_ctrl_(const struct bcm_shmring *q)
{
    return q->buf + q->ring_map_size;
}

static inline uint16_t *bcm_shmring_ctrl_u16_(const struct bcm_shmring *q, uint16_t off)
{
    return (uint16_t *)(bcm_shmring_ctrl_(q) + off);
}

static inline uint32_t *bcm_shmring_ctrl_u32_(const struct bcm_shmring *q, uint16_t off)
{
    return (uint32_t *)(bcm_shmring_ctrl_(q) + off);
}

/*
 * Process context, may sleep. The ring starts unclaimed, unmapped, with
 * prod == cons == 0 and one reference held by the caller.
 *
 * cfg->flags names one producer type and optionally IDX_PACKED, WAKE_EVENT
 * (the producer suppresses wake-ups the consumer did not ask for) and DOORBELL
 * (a device ring whose consumer index the kernel relays; implies the consumer
 * must ring, so it goes into required_flags).
 *
 * Returns ERR_PTR(-EINVAL) for bad geometry or flags, ERR_PTR(-EOPNOTSUPP) for
 * a user producer, which needs a kernel consumer this side does not implement,
 * or ERR_PTR(-ENOMEM).
 */
static inline struct bcm_shmring *bcm_shmring_create(const struct bcm_shmring_cfg *cfg)
{
    struct bcm_shmring *q;
    bcm_shmring_info_t *info;
    uint32_t prod_type = cfg->flags & BCM_SHMRING_F_PROD_MASK;
    uint64_t ring_bytes;

    might_sleep();

    if (cfg->depth < BCM_SHMRING_DEPTH_MIN || cfg->depth > BCM_SHMRING_DEPTH_MAX ||
        !is_power_of_2(cfg->depth) || cfg->entry_size > BCM_SHMRING_ENTRY_MAX ||
        (cfg->flags & ~BCM_SHMRING_F_ALL) || !is_power_of_2(prod_type))
    {
        return ERR_PTR(-EINVAL);
    }

    /* A user producer needs the copy-only kernel consumer, not implemented here. */
    if (prod_type == BCM_SHMRING_F_PROD_USER)
    {
        return ERR_PTR(-EOPNOTSUPP);
    }

    if (prod_type == BCM_SHMRING_F_PROD_DEVICE && !cfg->dma_dev)
    {
        return ERR_PTR(-EINVAL);
    }

    /* Only a device-filled ring has a hardware consumer index to relay. */
    if ((cfg->flags & BCM_SHMRING_F_DOORBELL) && prod_type != BCM_SHMRING_F_PROD_DEVICE)
    {
        return ERR_PTR(-EINVAL);
    }

    /* prod_event is honoured only where the kernel publishes prod: its own
     * producer, or a relay. A device that publishes for itself never reads it. */
    if ((cfg->flags & BCM_SHMRING_F_WAKE_EVENT) && prod_type != BCM_SHMRING_F_PROD_KERNEL &&
        !(cfg->flags & BCM_SHMRING_F_DOORBELL))
    {
        return ERR_PTR(-EINVAL);
    }

    q = kzalloc(sizeof(*q), GFP_KERNEL);
    if (!q)
    {
        return ERR_PTR(-ENOMEM);
    }

    ring_bytes = (uint64_t)cfg->depth * cfg->entry_size;
    q->depth = cfg->depth;
    q->entry_size = cfg->entry_size;
    q->mask = (uint16_t)(cfg->depth - 1);
    /* Neither the kernel nor a device producer needs the consumer to write the ring. */
    q->flags = cfg->flags | BCM_SHMRING_F_RING_RO;
    q->ring_map_size = (uint32_t)PAGE_ALIGN(ring_bytes);
    q->alloc_size = (size_t)q->ring_map_size + PAGE_SIZE;
    q->dma_dev = cfg->dma_dev;

    if (q->dma_dev)
    {
        q->buf = dma_alloc_coherent(q->dma_dev, q->alloc_size, &q->dma, GFP_KERNEL);
    }
    else
    {
        q->buf = vmalloc_user(q->alloc_size);
    }

    if (!q->buf)
    {
        kfree(q);
        return ERR_PTR(-ENOMEM);
    }

    q->prod_off = BCM_SHMRING_OFF_PROD;
    if (q->flags & BCM_SHMRING_F_IDX_PACKED)
    {
        q->cons_off = BCM_SHMRING_OFF_CONS_PACKED;
        q->pstats_off = 0;
    }
    else
    {
        q->cons_off = BCM_SHMRING_OFF_CONS;
        q->pstats_off = (prod_type == BCM_SHMRING_F_PROD_KERNEL) ? BCM_SHMRING_OFF_PSTATS : 0;
    }
    q->prod_event_off = BCM_SHMRING_OFF_PROD_EVENT;
    q->cons_event_off = BCM_SHMRING_OFF_CONS_EVENT;
    q->cons_flags_off = BCM_SHMRING_OFF_CONS_FLAGS;

    memset(bcm_shmring_ctrl_(q), 0, PAGE_SIZE);

    info = (bcm_shmring_info_t *)(bcm_shmring_ctrl_(q) + BCM_SHMRING_OFF_INFO);
    info->magic = BCM_SHMRING_MAGIC;
    info->abi_major = BCM_SHMRING_ABI_MAJOR;
    info->abi_minor = BCM_SHMRING_ABI_MINOR;
    info->info_size = sizeof(bcm_shmring_info_t);
    info->flags = q->flags;
    info->depth = q->depth;
    info->entry_size = q->entry_size;
    info->ring_map_size = q->ring_map_size;
    info->prod_off = q->prod_off;
    info->cons_off = q->cons_off;
    info->prod_event_off = q->prod_event_off;
    info->cons_event_off = q->cons_event_off;
    info->cons_flags_off = q->cons_flags_off;
    info->pstats_off = q->pstats_off;
    info->cstats_off = BCM_SHMRING_OFF_CSTATS;
    info->required_flags = q->flags & BCM_SHMRING_F_DOORBELL;

    kref_init(&q->ref);
    spin_lock_init(&q->lock);

    return q;
}

static inline void bcm_shmring_free_(struct kref *ref)
{
    struct bcm_shmring *q = container_of(ref, struct bcm_shmring, ref);

    if (q->dma_dev)
    {
        dma_free_coherent(q->dma_dev, q->alloc_size, q->buf, q->dma);
    }
    else
    {
        vfree(q->buf);
    }

    kfree(q);
}

/* Any context: the caller already holds a reference. */
static inline void bcm_shmring_get(struct bcm_shmring *q)
{
    kref_get(&q->ref);
}

/*
 * Process context, may sleep: the last reference frees coherent memory, which
 * can vunmap(). A driver that tears a ring down under a spinlock unpublishes it
 * there and drops its reference after unlocking. The memory outlives every
 * mapping; the producer must be detached before the owner's reference goes.
 */
static inline void bcm_shmring_put(struct bcm_shmring *q)
{
    might_sleep();

    if (q)
    {
        kref_put(&q->ref, bcm_shmring_free_);
    }
}

static inline void bcm_shmring_hw_info(const struct bcm_shmring *q,
                                       struct bcm_shmring_hw_info *info)
{
    info->ring = q->buf;
    info->ring_dma = q->dma_dev ? q->dma : 0;
    info->idx_word_off = q->ring_map_size + q->prod_off;
    info->depth = q->depth;
    info->entry_size = q->entry_size;
}

/* Bytes a consumer maps in all: the control page plus the ring. */
static inline size_t bcm_shmring_map_bytes(const struct bcm_shmring *q)
{
    return PAGE_SIZE + q->ring_map_size;
}

/*
 * Consumer claim. Not from hard-IRQ context. The driver calls it from the
 * ioctl that makes the caller the consumer (profile add, DCP add, downstream
 * enable), and calls bcm_shmring_unclaim() from that file's .release.
 *
 * The claim is held by one open file. Another file gets -EBUSY, unless the
 * claim is orphaned: its file has had a writable control mapping and now has
 * none in any process, which is what is left behind when a consumer exits
 * while a child it started still holds the inherited descriptor. A claim is
 * also refused while any writable control mapping exists, so every writable
 * mapping always belongs to the current claimer.
 */
static inline int bcm_shmring_claim(struct bcm_shmring *q, struct file *file,
                                    unsigned int flags)
{
    int ret = 0;

    if (flags || !file)
    {
        return -EINVAL;
    }

    spin_lock_bh(&q->lock);

    if (q->claim_file == file)
    {
        /* Already ours. */
    }
    else if (q->wmaps == 0 && (!q->claim_file || q->claim_had_wmap))
    {
        q->claim_file = file;
        q->claim_had_wmap = false;
    }
    else
    {
        ret = -EBUSY;
    }

    spin_unlock_bh(&q->lock);

    return ret;
}

/* Existing mappings stay, but no new claim can be made while a writable one
 * does; meant for teardown and for the claimer's .release. */
static inline void bcm_shmring_unclaim(struct bcm_shmring *q, struct file *file)
{
    spin_lock_bh(&q->lock);

    if (q->claim_file == file)
    {
        q->claim_file = NULL;
        q->claim_had_wmap = false;
    }

    spin_unlock_bh(&q->lock);
}

static inline bool bcm_shmring_is_claimer(struct bcm_shmring *q, struct file *file)
{
    bool ret;

    spin_lock_bh(&q->lock);
    ret = (file && q->claim_file == file);
    spin_unlock_bh(&q->lock);

    return ret;
}

/*
 * Sets prod = cons = idx, for a producer that does not start at 0 (a
 * register-backed ring whose hardware index is already running). Allowed only
 * while no writable control mapping exists, so no consumer has started from
 * the old value, and before a kernel producer attaches. -EBUSY otherwise.
 */
static inline int bcm_shmring_set_origin(struct bcm_shmring *q, uint16_t idx)
{
    int ret = 0;

    spin_lock_bh(&q->lock);

    if (q->wmaps || q->prod_attached)
    {
        ret = -EBUSY;
    }
    else
    {
        WRITE_ONCE(*bcm_shmring_ctrl_u16_(q, q->prod_off), idx);
        WRITE_ONCE(*bcm_shmring_ctrl_u16_(q, q->cons_off), idx);
        q->origin = idx;
    }

    spin_unlock_bh(&q->lock);

    return ret;
}

/*------------------------------------------------------------------------------
 * mmap
 *----------------------------------------------------------------------------*/

static inline void bcm_shmring_vm_open_(struct vm_area_struct *vma)
{
    struct bcm_shmring *q = vma->vm_private_data;

    kref_get(&q->ref);
}

static inline void bcm_shmring_vm_close_(struct vm_area_struct *vma)
{
    bcm_shmring_put(vma->vm_private_data);
}

/* fork() and mremap() call .open on the new VMA, so a writable control
 * mapping is counted in every process that has one. */
static inline void bcm_shmring_vm_open_wctrl_(struct vm_area_struct *vma)
{
    struct bcm_shmring *q = vma->vm_private_data;

    spin_lock_bh(&q->lock);
    q->wmaps++;
    if (vma->vm_file == q->claim_file)
    {
        q->claim_had_wmap = true;
    }
    spin_unlock_bh(&q->lock);

    kref_get(&q->ref);
}

static inline void bcm_shmring_vm_close_wctrl_(struct vm_area_struct *vma)
{
    struct bcm_shmring *q = vma->vm_private_data;

    spin_lock_bh(&q->lock);
    q->wmaps--;
    spin_unlock_bh(&q->lock);

    bcm_shmring_put(q);
}

/* Function-local, so a file that includes this header without mapping a ring
 * defines nothing it does not use. */
static inline const struct vm_operations_struct *bcm_shmring_vm_ops_(bool wctrl)
{
    static const struct vm_operations_struct ops = {
        .open  = bcm_shmring_vm_open_,
        .close = bcm_shmring_vm_close_,
    };
    static const struct vm_operations_struct wctrl_ops = {
        .open  = bcm_shmring_vm_open_wctrl_,
        .close = bcm_shmring_vm_close_wctrl_,
    };

    return wctrl ? &wctrl_ops : &ops;
}

/*
 * Called from the driver's .mmap with pgoff_rel = vm_pgoff minus the queue's
 * pgoff base. The driver holds a reference across the call (bcm_shmring_get()
 * under the lock it looks the ring up with). The module that calls this must
 * set fops.owner = THIS_MODULE: the VMA holds the file, which pins the module
 * that owns the vm_ops.
 *
 * pgoff_rel 0, one page: the control page. pgoff_rel 1, ring_map_size: the
 * ring. Anything else is -EINVAL. MAP_SHARED only. A writable control mapping
 * requires the claim (-EPERM otherwise); a read-only one, and the ring of a
 * kernel- or device-filled ring, lose VM_MAYWRITE so mprotect() cannot make
 * them writable later.
 */
static inline int bcm_shmring_mmap(struct bcm_shmring *q, struct file *file,
                                   struct vm_area_struct *vma, unsigned long pgoff_rel)
{
    unsigned long size = vma->vm_end - vma->vm_start;
    unsigned long phys_off;
    bool ctrl;
    bool wctrl = false;
    bool had_wmap = false;
    int ret;

    if (!(vma->vm_flags & VM_SHARED))
    {
        return -EINVAL;
    }

    if (pgoff_rel == BCM_SHMRING_PGOFF_CTRL && size == PAGE_SIZE)
    {
        ctrl = true;
        phys_off = q->ring_map_size;
    }
    else if (pgoff_rel == BCM_SHMRING_PGOFF_RING && q->ring_map_size &&
             size == q->ring_map_size)
    {
        ctrl = false;
        phys_off = 0;
    }
    else
    {
        return -EINVAL;
    }

    if (ctrl && (vma->vm_flags & VM_WRITE))
    {
        spin_lock_bh(&q->lock);
        if (q->claim_file != file)
        {
            spin_unlock_bh(&q->lock);
            return -EPERM;
        }
        /* Counted before the mapping exists, so no claim can change hands
         * while it is being built. */
        had_wmap = q->claim_had_wmap;
        q->wmaps++;
        q->claim_had_wmap = true;
        spin_unlock_bh(&q->lock);
        wctrl = true;
    }
    else if (!ctrl && (vma->vm_flags & VM_WRITE) && (q->flags & BCM_SHMRING_F_RING_RO))
    {
        return -EPERM;
    }

    if (!wctrl && (ctrl || (q->flags & BCM_SHMRING_F_RING_RO)))
    {
        bcm_shmring_vm_flags_clear_(vma, VM_MAYWRITE);
    }

    bcm_shmring_vm_flags_set_(vma, VM_DONTEXPAND | VM_DONTDUMP);

    if (q->dma_dev)
    {
        /* dma_mmap_coherent() takes the offset into the buffer from vm_pgoff
         * and populates the whole VMA. vm_pgoff then goes back to the file
         * offset the caller mapped, which is what the VMA reports and what a
         * later split of it is computed from, as for a vmalloc ring. */
        unsigned long file_pgoff = vma->vm_pgoff;

        vma->vm_pgoff = phys_off >> PAGE_SHIFT;
        ret = dma_mmap_coherent(q->dma_dev, vma, q->buf, q->dma, q->alloc_size);
        vma->vm_pgoff = file_pgoff;
    }
    else
    {
        ret = remap_vmalloc_range(vma, q->buf, phys_off >> PAGE_SHIFT);
    }

    if (ret)
    {
        if (wctrl)
        {
            spin_lock_bh(&q->lock);
            q->wmaps--;
            /* Unless another writable mapping was built meanwhile. */
            if (q->claim_file == file && q->wmaps == 0)
            {
                q->claim_had_wmap = had_wmap;
            }
            spin_unlock_bh(&q->lock);
        }
        return ret;
    }

    kref_get(&q->ref);
    vma->vm_private_data = q;
    vma->vm_ops = bcm_shmring_vm_ops_(wctrl);

    return 0;
}

/*------------------------------------------------------------------------------
 * Kernel producer
 *----------------------------------------------------------------------------*/

/* One producer per ring, -EBUSY for a second; -EINVAL unless the ring was
 * created BCM_SHMRING_F_PROD_KERNEL. The producer starts at the ring's origin. */
static inline int bcm_shmring_prod_attach(struct bcm_shmring *q, struct bcm_shmring_prod *p)
{
    int ret = 0;

    if (!(q->flags & BCM_SHMRING_F_PROD_KERNEL) || (q->flags & BCM_SHMRING_F_DOORBELL))
    {
        return -EINVAL;
    }

    spin_lock_bh(&q->lock);

    if (q->prod_attached)
    {
        ret = -EBUSY;
    }
    else
    {
        memset(p, 0, sizeof(*p));
        p->ring = q->buf;
        p->entry_size = q->entry_size;
        p->depth = q->depth;
        p->mask = q->mask;
        p->idx = q->origin;
        p->pub = q->origin;
        p->cons_cache = q->origin;
        p->prod_p = bcm_shmring_ctrl_u16_(q, q->prod_off);
        p->cons_p = bcm_shmring_ctrl_u16_(q, q->cons_off);
        p->prod_event_p = bcm_shmring_ctrl_u16_(q, q->prod_event_off);
        p->cons_flags_p = bcm_shmring_ctrl_u32_(q, q->cons_flags_off);
        p->wake_event = !!(q->flags & BCM_SHMRING_F_WAKE_EVENT);
        p->pstats_p = q->pstats_off ?
            (bcm_shmring_pstats_t *)(bcm_shmring_ctrl_(q) + q->pstats_off) : NULL;
        q->prod_attached = true;
    }

    spin_unlock_bh(&q->lock);

    return ret;
}

/* The caller has already stopped every path that can call the producer. A
 * producer attached later continues from what this one published. */
static inline void bcm_shmring_prod_detach(struct bcm_shmring *q, struct bcm_shmring_prod *p)
{
    spin_lock_bh(&q->lock);
    q->origin = p->pub;
    q->prod_attached = false;
    spin_unlock_bh(&q->lock);

    p->ring = NULL;
}

/* Returns the next free slot, or NULL (counted as a discard) when the ring is
 * full or the consumer index fails validation. The consumer's line is read
 * only when the cached view says full. */
static inline void *bcm_shmring_prod_reserve(struct bcm_shmring_prod *p)
{
    if ((uint16_t)(p->idx - p->cons_cache) >= p->depth)
    {
        /* Acquire: the consumer's reads of a slot happen before we refill it. */
        uint16_t c = smp_load_acquire(p->cons_p);
        uint16_t used = (uint16_t)(p->idx - c);

        if (unlikely(used > p->depth))
        {
            p->stats.peer_invalid++;
            p->stats.discards++;
            p->stats.discard_bytes += p->entry_size;
            return NULL;
        }

        p->cons_cache = c;

        if (used == p->depth)
        {
            p->stats.discards++;
            p->stats.discard_bytes += p->entry_size;
            return NULL;
        }
    }

    return p->ring + (uint32_t)(p->idx & p->mask) * p->entry_size;
}

/* The slot from the last reserve is filled. Not yet visible to the consumer. */
static inline void bcm_shmring_prod_commit(struct bcm_shmring_prod *p)
{
    p->idx++;
    p->stats.writes++;
    p->stats.write_bytes += p->entry_size;
}

/*
 * Shared by the producer and the relay, after prod has been stored. A consumer
 * that maintains prod_event is woken only when the published range passes it;
 * any other consumer is woken on every publish. cons_flags and prod_event are
 * untrusted, but they only decide whether to wake, so a hostile consumer can
 * lose only its own wake-ups.
 */
static inline bool bcm_shmring_wake_needed_(bool wake_event, const uint32_t *cons_flags_p,
                                            const uint16_t *prod_event_p,
                                            uint16_t new_idx, uint16_t old_idx)
{
    if (!wake_event || !(READ_ONCE(*cons_flags_p) & BCM_SHMRING_CF_WAKE_EVENT))
    {
        return true;
    }

    /* prod store before the prod_event load; the consumer pairs it with
     * prod_event store, barrier, prod load. One of the two sees the other. */
    smp_mb();

    return bcm_shmring_need_event(READ_ONCE(*prod_event_p), new_idx, old_idx);
}

/* Makes every committed slot visible. Returns true when the caller should wake
 * the consumer. */
static inline bool bcm_shmring_prod_publish(struct bcm_shmring_prod *p)
{
    uint16_t old = p->pub;
    uint16_t new = p->idx;

    if (p->pstats_p)
    {
        *p->pstats_p = p->stats;            /* store-only; never read back */
    }

    if (new == old)
    {
        return false;
    }

    smp_store_release(p->prod_p, new);      /* entries before the index */
    p->pub = new;

    return bcm_shmring_wake_needed_(p->wake_event, p->cons_flags_p, p->prod_event_p, new, old);
}

static inline const bcm_shmring_pstats_t *bcm_shmring_prod_stats(const struct bcm_shmring_prod *p)
{
    return &p->stats;
}

/*------------------------------------------------------------------------------
 * Relay, for a device ring with a register-backed consumer index
 *
 * The backend's two entry points are built from these:
 *
 *   interrupt:  wake = relay_publish(r, hw_avail);
 *               if (relay_request(r, relay_target(r))) act as on a doorbell;
 *   doorbell:   n = relay_released(r); hand n records back to the hardware;
 *               relay_synced(r, n); wake = relay_publish(r, hw_avail);
 *               if (relay_drained(r) && hw_avail == 0) re-arm the hardware;
 *               else if (relay_request(r, relay_target(r))) go round again;
 *               return relay_unreleased(r);
 *
 * hw_avail is what the hardware holds beyond what was handed back, i.e. the
 * records it has written that the relay has not yet returned to it.
 *----------------------------------------------------------------------------*/

/* -EINVAL unless the ring was created BCM_SHMRING_F_DOORBELL; -EBUSY if a
 * relay is already attached. The relay starts at the ring's origin, so the
 * backend sets the origin first (bcm_shmring_set_origin()). */
static inline int bcm_shmring_relay_attach(struct bcm_shmring *q, struct bcm_shmring_relay *r)
{
    int ret = 0;

    if (!(q->flags & BCM_SHMRING_F_DOORBELL))
    {
        return -EINVAL;
    }

    spin_lock_bh(&q->lock);

    if (q->prod_attached)
    {
        ret = -EBUSY;
    }
    else
    {
        memset(r, 0, sizeof(*r));
        r->prod_p = bcm_shmring_ctrl_u16_(q, q->prod_off);
        r->cons_p = bcm_shmring_ctrl_u16_(q, q->cons_off);
        r->cons_event_p = bcm_shmring_ctrl_u16_(q, q->cons_event_off);
        r->prod_event_p = bcm_shmring_ctrl_u16_(q, q->prod_event_off);
        r->cons_flags_p = bcm_shmring_ctrl_u32_(q, q->cons_flags_off);
        r->depth = q->depth;
        r->wake_event = !!(q->flags & BCM_SHMRING_F_WAKE_EVENT);
        r->synced = q->origin;
        r->published = q->origin;
        q->prod_attached = true;
    }

    spin_unlock_bh(&q->lock);

    return ret;
}

/* The caller has stopped the interrupt and doorbell paths. */
static inline void bcm_shmring_relay_detach(struct bcm_shmring *q, struct bcm_shmring_relay *r)
{
    spin_lock_bh(&q->lock);
    q->origin = r->published;
    q->prod_attached = false;
    spin_unlock_bh(&q->lock);
}

/* Entries the consumer has released since the last relay_synced(). An index
 * outside [synced, published] is ignored (0), so the hardware consumer index
 * can never pass what the hardware has written. */
static inline uint16_t bcm_shmring_relay_released(struct bcm_shmring_relay *r)
{
    /* Acquire: the consumer's reads of these entries happen before the
     * hardware is allowed to overwrite them. */
    uint16_t c = smp_load_acquire(r->cons_p);
    uint16_t n = (uint16_t)(c - r->synced);

    if (n > (uint16_t)(r->published - r->synced))
    {
        r->peer_invalid++;
        return 0;
    }

    return n;
}

/* n entries were handed back to the hardware. */
static inline void bcm_shmring_relay_synced(struct bcm_shmring_relay *r, uint16_t n)
{
    r->synced = (uint16_t)(r->synced + n);
}

/*
 * Publishes synced + hw_avail as prod. The caller read hw_avail from the
 * hardware, which counts only records already in memory. Returns true when
 * the caller should wake the consumer. A hw_avail above depth is a hardware
 * or backend fault and publishes nothing.
 */
static inline bool bcm_shmring_relay_publish(struct bcm_shmring_relay *r, uint16_t hw_avail)
{
    uint16_t old = r->published;
    uint16_t new;

    if (hw_avail > r->depth)
    {
        return false;
    }

    new = (uint16_t)(r->synced + hw_avail);
    if (new == old)
    {
        return false;
    }

    /* The hardware index read before the prod store that exposes its records. */
    dma_rmb();
    smp_store_release(r->prod_p, new);
    r->published = new;

    return bcm_shmring_wake_needed_(r->wake_event, r->cons_flags_p, r->prod_event_p, new, old);
}

/*
 * Default doorbell target: everything published, or half a ring past what was
 * handed back, whichever is sooner. The first lets the backend re-arm once the
 * consumer drains; the second returns space before the hardware starts
 * discarding. Policy only: the backend may pass any target to relay_request().
 */
static inline uint16_t bcm_shmring_relay_target(const struct bcm_shmring_relay *r)
{
    uint16_t pending = (uint16_t)(r->published - r->synced);
    uint16_t half = (uint16_t)(r->depth / 2);

    return (uint16_t)(r->synced + ((pending > half) ? half : pending));
}

/*
 * Asks the consumer to ring once its cons reaches target, which lies in
 * (synced, published]. Returns true when it already has, so the caller acts now
 * instead of waiting for a doorbell. The consumer pairs this with cons store,
 * barrier, cons_event load: either it sees the new event and rings, or this
 * sees the new cons. A cons outside [synced, published] reads as not reached,
 * so a hostile consumer cannot keep the caller looping.
 */
static inline bool bcm_shmring_relay_request(struct bcm_shmring_relay *r, uint16_t target)
{
    uint16_t done;
    uint16_t want = (uint16_t)(target - r->synced);

    if (want == 0 || want > (uint16_t)(r->published - r->synced))
    {
        return false;
    }

    WRITE_ONCE(*r->cons_event_p, (uint16_t)(target - 1));
    smp_mb();

    done = (uint16_t)(READ_ONCE(*r->cons_p) - r->synced);

    return done >= want && done <= (uint16_t)(r->published - r->synced);
}

/* Everything published has been handed back to the hardware. */
static inline bool bcm_shmring_relay_drained(const struct bcm_shmring_relay *r)
{
    return r->synced == r->published;
}

/* Entries published and not yet released, for the doorbell's return value;
 * 0 for a cons outside [synced, published]. */
static inline uint16_t bcm_shmring_relay_unreleased(const struct bcm_shmring_relay *r)
{
    uint16_t c = READ_ONCE(*r->cons_p);
    uint16_t done = (uint16_t)(c - r->synced);
    uint16_t pending = (uint16_t)(r->published - r->synced);

    return (done > pending) ? 0 : (uint16_t)(pending - done);
}

#else /* !__KERNEL__ */

/*******************************************************************************
 *
 * User side: consumer of a kernel- or device-produced ring
 *
 *******************************************************************************/

#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>

#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#error "bcm_shmring: the control page is little-endian"
#endif

/*
 * ENTER after reading prod and before reading the entries it covers; LEAVE
 * after reading entries and before advancing cons. FULL orders a store before
 * a later load. Outer-shareable, since the producer may be a device.
 */
#if defined(__aarch64__)
#define BCM_SHMRING_BARRIER_ENTER() __asm__ __volatile__("dmb oshld" ::: "memory")
#define BCM_SHMRING_BARRIER_LEAVE() __asm__ __volatile__("dmb osh" ::: "memory")
#define BCM_SHMRING_BARRIER_FULL()  __asm__ __volatile__("dmb osh" ::: "memory")
#elif defined(__arm__)
#define BCM_SHMRING_BARRIER_ENTER() __asm__ __volatile__("dmb osh" ::: "memory")
#define BCM_SHMRING_BARRIER_LEAVE() __asm__ __volatile__("dmb osh" ::: "memory")
#define BCM_SHMRING_BARRIER_FULL()  __asm__ __volatile__("dmb osh" ::: "memory")
#else
#define BCM_SHMRING_BARRIER_ENTER() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#define BCM_SHMRING_BARRIER_LEAVE() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#define BCM_SHMRING_BARRIER_FULL()  __atomic_thread_fence(__ATOMIC_SEQ_CST)
#endif

/* Flags this library can honour when a ring lists them in required_flags. */
#define BCM_SHMRING_LIB_KNOWN_FLAGS (BCM_SHMRING_F_PROD_KERNEL | BCM_SHMRING_F_PROD_DEVICE | \
                                     BCM_SHMRING_F_RING_RO | BCM_SHMRING_F_IDX_PACKED | \
                                     BCM_SHMRING_F_DOORBELL | BCM_SHMRING_F_WAKE_EVENT)

/* bcm_shmring_user_attach() flags */
#define BCM_SHMRING_USER_RDONLY     (1u << 0)   /* observe only: control page read-only */

/*
 * Consumer handle, private to the process. Past attach it holds only the
 * mapping and statistics: both indices are read from the shared page on every
 * call, never kept here, so a handle copied by fork() stays correct in
 * whichever process consumes next.
 */
typedef struct {
    const uint8_t *ring;                /* this process's mapping of slot 0 */
    uint32_t entry_size;
    uint32_t depth;
    uint16_t mask;
    uint32_t flags;                     /* bcm_shmring_info_t.flags */
    const volatile uint16_t *prod_p;
    volatile uint16_t *cons_p;
    const volatile uint16_t *cons_event_p;
    volatile uint16_t *prod_event_p;
    volatile uint32_t *cons_flags_p;
    volatile uint64_t *cstats_p;        /* NULL: no consumer stats block */
    void *ctrl_map;
    void *ring_map;
    size_t ctrl_map_size;
    size_t ring_map_size;
    int fd;
    uint32_t qid;
    unsigned int attach_flags;
    uint64_t reads;
    uint64_t doorbells;
    uint64_t peer_invalid;
} bcm_shmring_user_t;

/* A field of size bytes at off, naturally aligned to align, past the info
 * block and inside the page. */
static inline int bcm_shmring_off_ok_(uint32_t off, uint32_t size, uint32_t align,
                                      long page_size)
{
    return off >= sizeof(bcm_shmring_info_t) && (off % align) == 0 &&
           off + size <= (uint32_t)page_size;
}

/* 0, or -EPROTO for a ring this library cannot consume correctly. */
static inline int bcm_shmring_info_check_(const bcm_shmring_info_t *in, long page_size)
{
    uint32_t prod_type = in->flags & BCM_SHMRING_F_PROD_MASK;
    uint64_t ring_bytes = (uint64_t)in->depth * in->entry_size;
    uint64_t ring_map_size = (ring_bytes + page_size - 1) & ~(uint64_t)(page_size - 1);

    if (in->magic != BCM_SHMRING_MAGIC || in->abi_major != BCM_SHMRING_ABI_MAJOR ||
        in->info_size != sizeof(bcm_shmring_info_t))
    {
        return -EPROTO;
    }

    if ((in->required_flags & ~BCM_SHMRING_LIB_KNOWN_FLAGS) ||
        (in->required_flags & ~in->flags) ||
        prod_type == 0 || (prod_type & (prod_type - 1)) ||
        prod_type == BCM_SHMRING_F_PROD_USER)
    {
        return -EPROTO;
    }

    if (in->depth < BCM_SHMRING_DEPTH_MIN || in->depth > BCM_SHMRING_DEPTH_MAX ||
        (in->depth & (in->depth - 1)) || in->entry_size > BCM_SHMRING_ENTRY_MAX ||
        in->ring_map_size != ring_map_size)
    {
        return -EPROTO;
    }

    if (!bcm_shmring_off_ok_(in->prod_off, 2, 2, page_size) ||
        !bcm_shmring_off_ok_(in->cons_off, 2, 2, page_size) ||
        !bcm_shmring_off_ok_(in->prod_event_off, 2, 2, page_size) ||
        !bcm_shmring_off_ok_(in->cons_event_off, 2, 2, page_size) ||
        !bcm_shmring_off_ok_(in->cons_flags_off, 4, 4, page_size) ||
        (in->cstats_off &&
         !bcm_shmring_off_ok_(in->cstats_off, sizeof(bcm_shmring_cstats_t), 8, page_size)) ||
        (in->pstats_off &&
         !bcm_shmring_off_ok_(in->pstats_off, sizeof(bcm_shmring_pstats_t), 8, page_size)) ||
        in->prod_off == in->cons_off)
    {
        return -EPROTO;
    }

    if ((in->flags & BCM_SHMRING_F_IDX_PACKED) &&
        ((in->prod_off % 4) || in->cons_off != in->prod_off + 2))
    {
        return -EPROTO;
    }

    return 0;
}

/*
 * Maps the queue at pgoff_base on fd and checks its layout. As a consumer the
 * calling file must already hold the claim (the driver's create or enable
 * ioctl took it); BCM_SHMRING_USER_RDONLY maps only for observing. fd stays
 * owned by the caller. Returns 0, -EPROTO for a ring this library cannot
 * consume (version, required flag, or layout), or -errno from mmap().
 */
static inline int bcm_shmring_user_attach(bcm_shmring_user_t *h, int fd, unsigned long pgoff_base,
                                          uint32_t qid, unsigned int flags)
{
    const unsigned long long off_max = (sizeof(off_t) >= 8) ? INT64_MAX : INT32_MAX;
    long page_size = sysconf(_SC_PAGESIZE);
    int prot = PROT_READ | ((flags & BCM_SHMRING_USER_RDONLY) ? 0 : PROT_WRITE);
    bcm_shmring_info_t info;
    uint8_t *ctrl;
    void *ring = NULL;
    off_t off;
    int ret;

    memset(h, 0, sizeof(*h));
    h->fd = -1;

    /* The ring sits one page past pgoff_base; both offsets must fit in off_t. */
    if (page_size < (long)BCM_SHMRING_CTRL_USED || (flags & ~BCM_SHMRING_USER_RDONLY) ||
        pgoff_base >= off_max / (unsigned long long)page_size - 1)
    {
        return -EINVAL;
    }

    off = (off_t)pgoff_base * page_size;

    ctrl = (uint8_t *)mmap(NULL, (size_t)page_size, prot, MAP_SHARED, fd, off);
    if (ctrl == MAP_FAILED)
    {
        return -errno;
    }

    memcpy(&info, ctrl + BCM_SHMRING_OFF_INFO, sizeof(info));

    ret = bcm_shmring_info_check_(&info, page_size);
    if (ret)
    {
        munmap(ctrl, (size_t)page_size);
        return ret;
    }

    if (info.ring_map_size)
    {
        ring = mmap(NULL, info.ring_map_size, PROT_READ, MAP_SHARED, fd, off + page_size);
        if (ring == MAP_FAILED)
        {
            ret = -errno;
            munmap(ctrl, (size_t)page_size);
            return ret;
        }
    }

    h->ring = (const uint8_t *)ring;
    h->entry_size = info.entry_size;
    h->depth = info.depth;
    h->mask = (uint16_t)(info.depth - 1);
    h->flags = info.flags;
    h->prod_p = (const volatile uint16_t *)(ctrl + info.prod_off);
    h->cons_p = (volatile uint16_t *)(ctrl + info.cons_off);
    h->cons_event_p = (const volatile uint16_t *)(ctrl + info.cons_event_off);
    h->prod_event_p = (volatile uint16_t *)(ctrl + info.prod_event_off);
    h->cons_flags_p = (volatile uint32_t *)(ctrl + info.cons_flags_off);
    h->cstats_p = info.cstats_off ? (volatile uint64_t *)(ctrl + info.cstats_off) : NULL;
    h->ctrl_map = ctrl;
    h->ring_map = ring;
    h->ctrl_map_size = (size_t)page_size;
    h->ring_map_size = info.ring_map_size;
    h->fd = fd;
    h->qid = qid;
    h->attach_flags = flags;

    return 0;
}

/* Unmaps; fd stays open. */
static inline void bcm_shmring_user_detach(bcm_shmring_user_t *h)
{
    if (h->ring_map)
    {
        munmap(h->ring_map, h->ring_map_size);
    }

    if (h->ctrl_map)
    {
        munmap(h->ctrl_map, h->ctrl_map_size);
    }

    memset(h, 0, sizeof(*h));
    h->fd = -1;
}

/* This ring's consumer is the only writer of cons, so it is read back as is. */
static inline uint16_t bcm_shmring_user_cons(const bcm_shmring_user_t *h)
{
    return *h->cons_p;
}

/* Entries ready at cons; an invalid prod reads as empty. prod is loaded on
 * every call: once another process may have consumed (a fork handover), an
 * earlier prod cannot be checked against cons, since 16-bit indices that have
 * moved 65536 - depth or more apart pass the depth test again. Two values
 * loaded together cannot be that far apart, as the producer never runs more
 * than depth ahead of cons. */
static inline uint16_t bcm_shmring_user_avail(bcm_shmring_user_t *h)
{
    uint16_t c = bcm_shmring_user_cons(h);
    uint16_t p = *h->prod_p;
    uint16_t n = (uint16_t)(p - c);

    if (n > h->depth)
    {
        h->peer_invalid++;
        return 0;
    }

    BCM_SHMRING_BARRIER_ENTER();            /* prod before the entries it covers */

    return n;
}

/* n entries at cons, as avail() returned, clipped at the end of the mapping. */
static inline uint16_t bcm_shmring_user_contig(const bcm_shmring_user_t *h, uint16_t n)
{
    uint32_t to_end = h->depth - (bcm_shmring_user_cons(h) & h->mask);

    return ((uint32_t)n > to_end) ? (uint16_t)to_end : n;
}

/* Entries ready at cons that are contiguous in the mapping. */
static inline uint16_t bcm_shmring_user_avail_contig(bcm_shmring_user_t *h)
{
    return bcm_shmring_user_contig(h, bcm_shmring_user_avail(h));
}

/* Entry i past cons. Valid for i < the last avail(); read-only memory. NULL on
 * a ring that carries no data. */
static inline const void *bcm_shmring_user_peek_at(const bcm_shmring_user_t *h, uint16_t i)
{
    uint16_t slot = (uint16_t)(bcm_shmring_user_cons(h) + i) & h->mask;

    if (!h->ring)
    {
        return NULL;
    }

    return h->ring + (uint32_t)slot * h->entry_size;
}

static inline const void *bcm_shmring_user_peek(const bcm_shmring_user_t *h)
{
    return bcm_shmring_user_peek_at(h, 0);
}

/*
 * Hands n entries back to the producer. n must not exceed the entries
 * published at cons (-EINVAL), never fewer than avail() last reported, and an
 * observer handle cannot release (-EPERM).
 *
 * On a BCM_SHMRING_F_DOORBELL ring, a release that crosses the point the
 * kernel asked for rings the doorbell, which may publish more entries. Returns
 * the entries available after it (> 0: keep draining), 0, or -errno from the
 * doorbell. A caller that ignores a positive return loses nothing: the kernel
 * also wakes the consumer when it publishes.
 */
static inline int bcm_shmring_user_release(bcm_shmring_user_t *h, uint16_t n)
{
    uint16_t old, have, next;

    if (h->attach_flags & BCM_SHMRING_USER_RDONLY)
    {
        return -EPERM;
    }

    old = bcm_shmring_user_cons(h);
    have = (uint16_t)(*h->prod_p - old);
    next = (uint16_t)(old + n);

    if (have > h->depth)
    {
        have = 0;                           /* an invalid prod covers nothing */
    }

    if (n > have)
    {
        return -EINVAL;
    }

    BCM_SHMRING_BARRIER_LEAVE();            /* entry reads before the index store */
    *h->cons_p = next;
    h->reads += n;

    if (h->cstats_p)
    {
        *h->cstats_p = *h->cstats_p + n;    /* informational; shared across a handover */
    }

    if (h->flags & BCM_SHMRING_F_DOORBELL)
    {
        BCM_SHMRING_BARRIER_FULL();         /* cons store before the cons_event load */

        if (bcm_shmring_need_event(*h->cons_event_p, next, old))
        {
            int avail;

            h->doorbells++;
            avail = ioctl(h->fd, BCM_SHMRING_IOC_DOORBELL, (unsigned long)h->qid);

            return (avail < 0) ? -errno : avail;
        }
    }

    return 0;
}

/*
 * Call before sleeping on the driver's wake-up (eventfd, poll). Returns
 * non-zero when entries are already available, so the caller must not sleep.
 * On a BCM_SHMRING_F_WAKE_EVENT ring this also tells the producer to wake this
 * consumer only once the entry at cons is published; from the first call on,
 * the consumer must call it before every sleep. On other rings the producer
 * wakes on every publish and this only re-checks.
 */
static inline int bcm_shmring_user_arm_wakeup(bcm_shmring_user_t *h)
{
    if ((h->flags & BCM_SHMRING_F_WAKE_EVENT) && !(h->attach_flags & BCM_SHMRING_USER_RDONLY))
    {
        *h->prod_event_p = bcm_shmring_user_cons(h);

        if (!(*h->cons_flags_p & BCM_SHMRING_CF_WAKE_EVENT))
        {
            *h->cons_flags_p = *h->cons_flags_p | BCM_SHMRING_CF_WAKE_EVENT;
        }

        BCM_SHMRING_BARRIER_FULL();         /* prod_event store before the prod load */
    }

    return bcm_shmring_user_avail(h) != 0;
}

static inline uint32_t bcm_shmring_user_depth(const bcm_shmring_user_t *h)
{
    return h->depth;
}

static inline uint32_t bcm_shmring_user_entry_size(const bcm_shmring_user_t *h)
{
    return h->entry_size;
}

#endif /* __KERNEL__ */

#endif /* __BCM_SHMRING_H_INCLUDED__ */
