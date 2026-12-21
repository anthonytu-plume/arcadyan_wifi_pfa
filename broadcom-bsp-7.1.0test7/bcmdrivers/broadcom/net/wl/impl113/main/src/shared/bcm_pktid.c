/*
 * +---------------------------------------------------------------------------+
 * BCM PKTID Mapping Implementation
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id$
 *
 * +---------------------------------------------------------------------------+
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcm_pktid.h>

#if defined(BCM_PCIE_PKTID)

#if defined(BCM_PKTID_AUDIT_ENABLED)
#define USE_BCM_PKTID_AUDIT_LOCK 1
/* Audit the pktidmap allocator */
/* #define BCM_PKTID_AUDIT_MAP */

#ifdef USE_BCM_PKTID_AUDIT_LOCK
#define BCM_PKTID_AUDIT_LOCK_INIT(osh)		bcm_pktid_spin_lock_init(osh)
#define BCM_PKTID_AUDIT_LOCK_DEINIT(osh, lock)	bcm_pktid_spin_lock_deinit(osh, lock)
#define BCM_PKTID_AUDIT_LOCK(lock)		bcm_pktid_spin_lock(lock)
#define BCM_PKTID_AUDIT_UNLOCK(lock, flags)	bcm_pktid_spin_unlock(lock, flags)
#else
#define BCM_PKTID_AUDIT_LOCK_INIT(osh)		(void *)(1)
#define BCM_PKTID_AUDIT_LOCK_DEINIT(osh, lock)	do { /* noop */ } while (0)
#define BCM_PKTID_AUDIT_LOCK(lock)		0
#define BCM_PKTID_AUDIT_UNLOCK(lock, flags)	do { /* noop */ } while (0)
#endif /* !USE_BCM_PKTID_AUDIT_LOCK */

#define BCM_PKTID_AUDIT(osh, map, pktid, test_for) \
	bcm_pktid_audit((osh), (map), (pktid), (test_for), __FUNCTION__)

#endif /* BCM_PKTID_AUDIT_ENABLED */

/* #define USE_BCM_PKTID_LOCK		1 */

#ifdef USE_BCM_PKTID_LOCK
#define BCM_PKTID_LOCK_INIT(osh)		bcm_pktid_spin_lock_init(osh)
#define BCM_PKTID_LOCK_DEINIT(osh, lock)	bcm_pktid_spin_lock_deinit(osh, lock)
#define BCM_PKTID_LOCK(lock)			bcm_pktid_spin_lock(lock)
#define BCM_PKTID_UNLOCK(lock, flags)		bcm_pktid_spin_unlock(lock, flags)
#else
#define BCM_PKTID_LOCK_INIT(osh)		(void *)(1)
#define BCM_PKTID_LOCK_DEINIT(osh, lock)	\
	do {					\
		BCM_REFERENCE(osh);		\
		BCM_REFERENCE(lock);		\
	} while (0)
#define BCM_PKTID_LOCK(lock)			0
#define BCM_PKTID_UNLOCK(lock, flags)		\
	do {					\
		BCM_REFERENCE(lock);		\
		BCM_REFERENCE(flags);		\
	} while (0)
#endif /* !USE_BCM_PKTID_LOCK */

#if defined(USE_BCM_PKTID_AUDIT_LOCK) || defined(USE_BCM_PKTID_LOCK)
static void *
bcm_pktid_spin_lock_init(osl_t *osh)
{
	/* Adding 4 bytes since the sizeof(spinlock_t) could be 0 */
	/* if CONFIG_SMP and CONFIG_DEBUG_SPINLOCK are not defined */
	/* and this results in kernel asserts in internal builds */
	spinlock_t * lock = MALLOC(osh, sizeof(spinlock_t) + 4);

	if (lock)
		spin_lock_init(lock);

	return ((void *)lock);
}

static void
bcm_pktid_spin_lock_deinit(osl_t *osh, void *lock)
{
	if (lock)
		MFREE(osh, lock, sizeof(spinlock_t) + 4);
}

static unsigned long
bcm_pktid_spin_lock(void *lock)
{
	unsigned long flags = 0;

	if (lock)
		spin_lock_irqsave((spinlock_t *)lock, flags);

	return flags;
}

static void
bcm_pktid_spin_unlock(void *lock, unsigned long flags)
{
	if (lock)
		spin_unlock_irqrestore((spinlock_t *)lock, flags);
}
#endif /* USE_BCM_PKTID_AUDIT_LOCK || USE_BCM_PKTID_LOCK */

#define LOCKER_SZ			(sizeof(bcm_pktid_item_t))
#define MAX_LOCKERS			(BCM_MAX_PKTID_ITEMS + 1)
#define LOCKER_BLOCKS			((MAX_LOCKERS + LOCKERS_PER_BLOCK - 1) / LOCKERS_PER_BLOCK)
#define LOCKERS_PER_BLOCK		(1024)
#define LOCKER_BLOCK_SZ			(LOCKERS_PER_BLOCK * LOCKER_SZ)
#define GET_LOCKER_BLOCK(key_idx)	((key_idx) / LOCKERS_PER_BLOCK)
#define GET_LOCKER_IN_BLOCK(key_idx)	((key_idx) % LOCKERS_PER_BLOCK)
#define GET_LOCKER(map, key_idx)	\
	((bcm_pktid_item_t*)((map)->locker_blocks[GET_LOCKER_BLOCK((key_idx))]) \
	 + GET_LOCKER_IN_BLOCK((key_idx)))

/* Packet metadata saved in packet id mapper */

/* The Locker can be 3 states
 * LOCKER_IS_FREE - Locker is free and can be allocated
 * LOCKER_IS_BUSY - Locker is assigned and is being used, values in the
 *                  locker (buffer address, len, phy addr etc) are populated
 *		    with valid values
 * LOCKER_IS_RSVD - The locker is reserved for future use, but the values
 *                  in the locker are not valid. Especially pkt should be
 *                  NULL in this state. When the user wants to re-use the
 *                  locker bcm_pktid_map_free can be called with a flag
 *                  to reserve the pktid for future use, which will clear
 *                  the contents of the locker. When the user calls
 *                  bcm_pktid_map_save the locker would move to LOCKER_IS_BUSY
 */
enum bcm_locker_state {
	LOCKER_IS_FREE,
	LOCKER_IS_BUSY,
	LOCKER_IS_RSVD
};

typedef struct bcm_pktid_item {
	uint8		state;		/* tag a locker to be free, busy or reserved */
	uint8		dir;		/* dma map direction (Tx=flush or Rx=invalidate) */
	uint8		pkttype;	/* pktlists are maintained based on pkttype */
	void		*pkt;		/* opaque native pointer to a packet */
} bcm_pktid_item_t;

typedef struct bcm_pktid_map {
	uint32		items;		/* total items in map */
	uint32		avail;		/* total available items */
	uint32		failures;	/* lockers unavailable count */
	uint32		reserve_cnt;
	uint32		release_cnt;
	/* Spinlock to protect bcm_pktid_map in process/tasklet context */
	void		*pktid_lock;	/* Used when USE_BCM_PKTID_LOCK is defined */

#if defined(BCM_PKTID_AUDIT_ENABLED)
	void		*pktid_audit_lock;
	struct bcm_mwbmap *pktid_audit; /* multi word bitmap based audit */
#endif /* BCM_PKTID_AUDIT_ENABLED */

	uint32		keys[BCM_MAX_PKTID_ITEMS + 1]; /* stack of unique pkt ids */
	void		*locker_blocks[LOCKER_BLOCKS]; /* metadata storage */
	bcm_pktid_callbacks_t callbacks;
} bcm_pktid_map_t;

#if defined(BCM_PKTID_AUDIT_ENABLED)

/**
* bcm_pktid_audit - Use the mwbmap to audit validity of a pktid.
*/
int
bcm_pktid_audit(osl_t *osh, bcm_pktid_map_handle_t *map, uint32 pktid,
	const int test_for, const char *errmsg)
{
#define BCM_PKT_AUDIT_STR "ERROR: %16s Host PktId Audit: "

	bcm_pktid_map_t *pktid_map;
	const uint32 max_pktid_items = (BCM_MAX_PKTID_ITEMS);
	struct bcm_mwbmap *handle;
	uint32	flags;

	pktid_map = (bcm_pktid_map_t *)map;
	if (pktid_map == NULL) {
		printf(BCM_PKT_AUDIT_STR "Pkt id map NULL\n", errmsg);
		return BCME_OK;
	}

	flags = BCM_PKTID_AUDIT_LOCK(pktid_map->pktid_audit_lock);

	handle = pktid_map->pktid_audit;
	if (handle == (struct bcm_mwbmap *)NULL) {
		printf(BCM_PKT_AUDIT_STR "Handle NULL\n", errmsg);
		BCM_PKTID_AUDIT_UNLOCK(pktid_map->pktid_audit_lock, flags);
		return BCME_OK;
	}

	if ((pktid == BCM_PKTID_INVALID) || (pktid > max_pktid_items)) {
		printf(BCM_PKT_AUDIT_STR "PktId<%d> invalid\n", errmsg, pktid);
		/* lock is released in "error" */
		goto error;
	}

	/* Perform audit */
	switch (test_for) {
		case BCM_PKTID_DUPLICATE_ALLOC:
			if (!bcm_mwbmap_isfree(handle, pktid)) {
				printf(BCM_PKT_AUDIT_STR "PktId<%d> alloc duplicate\n",
					errmsg, pktid);
				goto error;
			}
			bcm_mwbmap_force(handle, pktid);
			break;

		case BCM_PKTID_DUPLICATE_FREE:
			if (bcm_mwbmap_isfree(handle, pktid)) {
				printf(BCM_PKT_AUDIT_STR "PktId<%d> free duplicate\n",
					errmsg, pktid);
				goto error;
			}
			bcm_mwbmap_free(handle, pktid);
			break;

		case BCM_PKTID_TEST_IS_ALLOC:
			if (bcm_mwbmap_isfree(handle, pktid)) {
				printf(BCM_PKT_AUDIT_STR "PktId<%d> is not allocated\n",
					errmsg, pktid);
				goto error;
			}
			break;

		case BCM_PKTID_TEST_IS_FREE:
			if (!bcm_mwbmap_isfree(handle, pktid)) {
				printf(BCM_PKT_AUDIT_STR "PktId<%d> is not free",
					errmsg, pktid);
				goto error;
			}
			break;

		default:
			goto error;
	}

	BCM_PKTID_AUDIT_UNLOCK(pktid_map->pktid_audit_lock, flags);
	return BCME_OK;

error:

	BCM_PKTID_AUDIT_UNLOCK(pktid_map->pktid_audit_lock, flags);

	/* May insert any trap mechanism here ! */
	printf("%s: Got Pkt Id Audit failure\n", __FUNCTION__);
	ASSERT(0);

	return BCME_ERROR;
}

#endif /* BCM_PKTID_AUDIT_ENABLED */

/* +------------------ End of PCIE BCM PKTID AUDIT ------------------------+ */

/**
 * +---------------------------------------------------------------------------+
 * Packet to Packet Id mapper using a <numbered_key, locker> paradigm.
 *
 * bcm_pktid_map manages a set of unique Packet Ids range[1..BCM_MAX_PKTID_ITEMS].
 *
 * bcm_pktid_map_alloc() may be used to save some packet metadata, and a unique
 * packet id is returned. This unique packet id may be used to retrieve the
 * previously saved packet metadata, using bcm_pktid_map_free(). On invocation
 * of bcm_pktid_map_free(), the unique packet id is essentially freed. A
 * subsequent call to bcm_pktid_map_alloc() may reuse this packet id.
 *
 * Implementation Note:
 * Convert this into a <key,locker> abstraction and place into bcmutils !
 * Locker abstraction should treat contents as opaque storage, and a
 * callback should be registered to handle busy lockers on destructor.
 *
 * +---------------------------------------------------------------------------+
 */

/** Allocate and initialize a mapper of num_items <numbered_key, locker> */

bcm_pktid_map_handle_t *
bcm_pktid_map_init(osl_t *osh, uint32 num_items, uint32 index, bcm_pktid_callbacks_t *callbacks)
{
	uint32 nkey;
	int i;

	bcm_pktid_map_t *map;
	bcm_pktid_item_t *locker;

	uint32 bcm_pktid_map_sz;
	uint32 map_items;

	ASSERT((num_items >= 1) && (num_items <= BCM_MAX_PKTID_ITEMS));
	bcm_pktid_map_sz = sizeof(bcm_pktid_map_t);

	map = (bcm_pktid_map_t *)(callbacks->mem_alloc)(callbacks->ctx, bcm_pktid_map_sz, index);
	if (map == NULL) {
		printf("%s:%d: MALLOC failed for size %d\n",
			__FUNCTION__, __LINE__, bcm_pktid_map_sz);
		goto error;
	}

	bzero(map, bcm_pktid_map_sz);

	map->callbacks = *callbacks;

	for (i = 0; i < LOCKER_BLOCKS; i++)
	{
		map->locker_blocks[i] = MALLOC(osh, LOCKER_BLOCK_SZ);
		if (map->locker_blocks[i] == NULL)
		{
			printf("%s:%d: MALLOC failed for lockerblock %d,lockerblock size %zu\n",
				__FUNCTION__, __LINE__, i, LOCKER_BLOCK_SZ);
			goto error;
		}
	}

	/* Initialize the lock that protects this structure */
	map->pktid_lock = BCM_PKTID_LOCK_INIT(osh);
	if (map->pktid_lock == NULL) {
		printf("%s:%d: Lock init failed \r\n", __FUNCTION__, __LINE__);
		goto error;
	}

	map->items = num_items;
	map->avail = num_items;

	map_items = map->items;

#if defined(BCM_PKTID_AUDIT_ENABLED)
	/* Incarnate a hierarchical multiword bitmap for auditing pktid allocator */
	map->pktid_audit = bcm_mwbmap_init(osh, map_items + 1);
	if (map->pktid_audit == (struct bcm_mwbmap *)NULL) {
		printf("%s:%d: pktid_audit init failed\r\n", __FUNCTION__, __LINE__);
		goto error;
	} else {
		printf("%s:%d: pktid_audit init succeeded %d\n",
			__FUNCTION__, __LINE__, map_items + 1);
	}

	map->pktid_audit_lock = BCM_PKTID_AUDIT_LOCK_INIT(osh);

#endif /* BCM_PKTID_AUDIT_ENABLED */

	for (nkey = 1; nkey <= map_items; nkey++) { /* locker #0 is reserved */
		map->keys[nkey] = nkey; /* populate with unique keys */
		locker = GET_LOCKER(map, nkey);
		locker->state = LOCKER_IS_FREE;
		locker->pkt = NULL; /* bzero: redundant */
	}

	/* Reserve pktid #0, i.e. BCM_PKTID_INVALID to be busy */
	locker = GET_LOCKER(map, BCM_PKTID_INVALID);
	locker->state = LOCKER_IS_BUSY;
	locker->pkt = NULL; /* bzero: redundant */

#if defined(BCM_PKTID_AUDIT_ENABLED)
	/* do not use bcm_pktid_audit() here, use bcm_mwbmap_force directly */
	bcm_mwbmap_force(map->pktid_audit, BCM_PKTID_INVALID);
#endif /* BCM_PKTID_AUDIT_ENABLED */

	return (bcm_pktid_map_handle_t *)map; /* opaque handle */

error:

	if (map) {

#if defined(BCM_PKTID_AUDIT_ENABLED)
		if (map->pktid_audit != (struct bcm_mwbmap *)NULL) {
			bcm_mwbmap_fini(osh, map->pktid_audit); /* Destruct pktid_audit */
			map->pktid_audit = (struct bcm_mwbmap *)NULL;
			if (map->pktid_audit_lock)
				BCM_PKTID_AUDIT_LOCK_DEINIT(osh, map->pktid_audit_lock);
		}
#endif /* BCM_PKTID_AUDIT_ENABLED */

		if (map->pktid_lock)
			BCM_PKTID_LOCK_DEINIT(osh, map->pktid_lock);

		for (i = 0; i < LOCKER_BLOCKS; i++)
		{
			if (map->locker_blocks[i] != NULL) {
				MFREE(osh, map->locker_blocks[i], LOCKER_BLOCK_SZ);
			}
		}

		MFREE(osh, map, bcm_pktid_map_sz);
	}

	return (bcm_pktid_map_handle_t *)NULL;
}

/**
 * Free the pktid map.
 */
int
bcm_pktid_map_fini(osl_t *osh, bcm_pktid_map_handle_t *handle)
{
	bcm_pktid_map_t *map;
	uint32 bcm_pktid_map_sz;
	int i;

	if (handle == NULL)
		return 0;

	map = (bcm_pktid_map_t *)handle;
	bcm_pktid_map_sz = sizeof(bcm_pktid_map_t);

	/* Free any pending packets */
	bcm_pktid_map_reset(osh, handle);

	for (i = 0; i < LOCKER_BLOCKS; i++) {
		if (map->locker_blocks[i] != NULL) {
			MFREE(osh, map->locker_blocks[i], LOCKER_BLOCK_SZ);
		}
	}

	BCM_PKTID_LOCK_DEINIT(osh, map->pktid_lock);

#if defined(BCM_PKTID_AUDIT_ENABLED)
	if (map->pktid_audit != (struct bcm_mwbmap *)NULL) {
		bcm_mwbmap_fini(osh, map->pktid_audit); /* Destruct pktid_audit */
		map->pktid_audit = (struct bcm_mwbmap *)NULL;
		if (map->pktid_audit_lock) {
			BCM_PKTID_AUDIT_LOCK_DEINIT(osh, map->pktid_audit_lock);
		}
	}
#endif /* BCM_PKTID_AUDIT_ENABLED */

	/* map will be free up by the caller */
	return bcm_pktid_map_sz;
}

/**
 * Retrieve all allocated keys and free all <numbered_key, locker>.
 * Freeing implies: unmapping the buffers and freeing the native packet
 * This could have been a callback registered with the pktid mapper.
 */

void
bcm_pktid_map_reset(osl_t *osh, bcm_pktid_map_handle_t *handle)
{
	uint32 nkey;
	bcm_pktid_map_t *map;
	uint32 map_items;
	uint32 flags;

	map = (bcm_pktid_map_t *)handle;
	flags = BCM_PKTID_LOCK(map->pktid_lock);
	map_items = map->items;

	/* skip reserved KEY #0, and start from 1 */
	for (nkey = 1; nkey <= map_items; nkey++) {
		bcm_pktid_item_t *locker = GET_LOCKER(map, nkey);

		if (locker->state == LOCKER_IS_BUSY) { /* numbered key still in use */

			locker->state = LOCKER_IS_FREE; /* force open the locker */

#if defined(BCM_PKTID_AUDIT_ENABLED)
			BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_ENABLED */

			map->callbacks.pkt_free(map->callbacks.ctx, locker->pkt, locker->dir);
		}
#if defined(BCM_PKTID_AUDIT_ENABLED)
		else {
			BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_TEST_IS_FREE);
		}
#endif /* BCM_PKTID_AUDIT_ENABLED */
		bzero(locker, LOCKER_SZ);
		map->keys[nkey] = nkey; /* populate with unique keys */
		locker->pkt = NULL; /* clear saved pkt */
	}

	map->avail = map_items;
	BCM_PKTID_UNLOCK(map->pktid_lock, flags);
}

/* Dump pktid state and stats */
void
bcm_pktid_map_dump(osl_t *osh, bcm_pktid_map_handle_t *handle, struct bcmstrbuf *b)
{
	bcm_pktid_map_t *map;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	bcm_bprintf(b, "BCM_PCIE_PKTID: items %u avail %u\n",
		map->items, map->avail);
	bcm_bprintf(b, "\tSTATS: failures %u reserve %u release %u\n",
		map->failures, map->reserve_cnt, map->release_cnt);
}

/** Get the pktid free count */
uint32 BCMFASTPATH
bcm_pktid_map_avail_cnt(bcm_pktid_map_handle_t *handle)
{
	bcm_pktid_map_t *map;
	uint32	flags;
	uint32	avail;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	flags = BCM_PKTID_LOCK(map->pktid_lock);
	avail = map->avail;
	BCM_PKTID_UNLOCK(map->pktid_lock, flags);

	return avail;
}

/**
 * Allocate locker, save pkt contents, and return the locker's numbered key.
 * bcm_pktid_map_alloc() is not reentrant, and is the caller's responsibility.
 * Caller must treat a returned value BCM_PKTID_INVALID as a failure case,
 * implying a depleted pool of pktids.
 */

static INLINE uint32
__pktid_map_reserve(osl_t *osh, bcm_pktid_map_handle_t *handle, void *pkt)
{
	uint32 nkey;
	bcm_pktid_map_t *map;
	bcm_pktid_item_t *locker;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	if (map->avail <= 0) { /* no more pktids to allocate */
		map->failures++;
		return BCM_PKTID_INVALID; /* failed alloc request */
	}

	ASSERT(map->avail <= map->items);
	nkey = map->keys[map->avail]; /* fetch a free locker, pop stack */
	locker = GET_LOCKER(map, nkey);
	map->avail--;
	locker->pkt = pkt; /* pkt is saved, other params not yet saved. */
	locker->state = LOCKER_IS_BUSY; /* reserve this locker */

	map->reserve_cnt++;

#if defined(BCM_PKTID_AUDIT_MAP)
	BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_DUPLICATE_ALLOC); /* Audit duplicate alloc */
#endif /* BCM_PKTID_AUDIT_MAP */

	ASSERT(nkey != BCM_PKTID_INVALID);

	return nkey; /* return locker's numbered key */
}

/**
 * bcm_pktid_map_reserve - reserve a unique numbered key. Reserved locker is not
 * yet populated. Invoke the pktid save api to populate the packet parameters
 * into the locker.
 * Wrapper that takes the required lock when called directly.
 */
uint32
bcm_pktid_map_reserve(osl_t *osh, bcm_pktid_map_handle_t *handle, void *pkt)
{
	bcm_pktid_map_t *map;
	uint32 flags;
	uint32 ret;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;
	flags = BCM_PKTID_LOCK(map->pktid_lock);
	ret = __pktid_map_reserve(osh, handle, pkt);
	BCM_PKTID_UNLOCK(map->pktid_lock, flags);

	return ret;
}

static INLINE void
__pktid_map_save(osl_t *osh, bcm_pktid_map_handle_t *handle, void *pkt,
	uint32 nkey, dmaaddr_t pa, uint32 len, uint8 dir, bcm_pkttype_t pkttype)
{
	bcm_pktid_map_t *map;
	bcm_pktid_item_t *locker;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	ASSERT((nkey != BCM_PKTID_INVALID) && (nkey <= map->items));

	if ((nkey == BCM_PKTID_INVALID) || (nkey > map->items)) {
		printf("%s:%d: Error! out-of-range pktid<%u>\n",
			__FUNCTION__, __LINE__, nkey);
		return;
	}

	locker = GET_LOCKER(map, nkey);

	ASSERT(((locker->state == LOCKER_IS_BUSY) && (locker->pkt == pkt)) ||
		((locker->state == LOCKER_IS_RSVD) && (locker->pkt == NULL)));

#if defined(BCM_PKTID_AUDIT_MAP)
	BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_TEST_IS_ALLOC); /* apriori, reservation */
#endif /* BCM_PKTID_AUDIT_MAP */

	/* store contents in locker and pkttag */
	locker->dir = dir;
	locker->pkttype = pkttype;
	locker->pkt = pkt;
	locker->state = LOCKER_IS_BUSY; /* make this locker busy */
}

/**
 * bcm_pktid_map_save - Save a packet's parameters into a locker corresponding
 * to a previously reserved unique numbered key.
 * Wrapper that takes the required lock when called directly.
 */
void
bcm_pktid_map_save(osl_t *osh, bcm_pktid_map_handle_t *handle, void *pkt,
	uint32 nkey, dmaaddr_t pa, uint32 len, uint8 dir, bcm_pkttype_t pkttype)
{
	bcm_pktid_map_t *map;
	uint32 flags;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;
	flags = BCM_PKTID_LOCK(map->pktid_lock);
	__pktid_map_save(osh, handle, pkt, nkey, pa, len, dir, pkttype);
	BCM_PKTID_UNLOCK(map->pktid_lock, flags);
}

/**
 * bcm_pktid_map_alloc - Allocate a unique numbered key and save the packet
 * contents into the corresponding locker. Return the numbered key.
 */
uint32 BCMFASTPATH
bcm_pktid_map_alloc(osl_t *osh, bcm_pktid_map_handle_t *handle, void *pkt,
	dmaaddr_t pa, uint32 len, uint8 dir, bcm_pkttype_t pkttype)
{
	uint32 nkey;
	uint32 flags;
	bcm_pktid_map_t *map;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	flags = BCM_PKTID_LOCK(map->pktid_lock);

	nkey = __pktid_map_reserve(osh, handle, pkt);
	if (nkey != BCM_PKTID_INVALID) {
		__pktid_map_save(osh, handle, pkt, nkey, pa, len, dir, pkttype);
#if defined(BCM_PKTID_AUDIT_MAP)
		/* apriori, reservation */
		BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_TEST_IS_ALLOC);
#endif /* BCM_PKTID_AUDIT_MAP */
	}

	BCM_PKTID_UNLOCK(map->pktid_lock, flags);

	return nkey;
}

void *BCMFASTPATH
bcm_pktid_map_pkt_get(osl_t *osh, bcm_pktid_map_handle_t *handle, uint32 nkey)
{
	uint32 flags;
	bcm_pktid_map_t *map;
	bcm_pktid_item_t *locker;
	void *pkt;

	ASSERT(handle != NULL);
	map = (bcm_pktid_map_t *)handle;

	flags = BCM_PKTID_LOCK(map->pktid_lock);

	ASSERT((nkey != BCM_PKTID_INVALID) && (nkey <= map->items));

	if ((nkey == BCM_PKTID_INVALID) || (nkey > map->items)) {
		printf("%s:%d: Error! out-of-range pktid<%u>\n",
			__FUNCTION__, __LINE__, nkey);
		BCM_PKTID_UNLOCK(map->pktid_lock, flags);
		return NULL;
	}

	locker = GET_LOCKER(map, nkey);
	pkt = locker->pkt;

	BCM_PKTID_UNLOCK(map->pktid_lock, flags);

	return pkt;
}

/**
 * bcm_pktid_map_free - Given a numbered key, return the locker contents.
 * bcm_pktid_map_free() is not reentrant, and is the caller's responsibility.
 * Caller may not free a pktid value BCM_PKTID_INVALID or an arbitrary pktid
 * value. Only a previously allocated pktid may be freed.
 */
void * BCMFASTPATH
bcm_pktid_map_free(osl_t *osh, bcm_pktid_map_handle_t *handle, uint32 nkey,
	dmaaddr_t *pa, uint32 *len, bcm_pkttype_t pkttype, bool rsv_locker)
{
	bcm_pktid_map_t *map;
	bcm_pktid_item_t *locker;
	void * pkt;
	uint32 flags;

	ASSERT(handle != NULL);

	map = (bcm_pktid_map_t *)handle;

	flags = BCM_PKTID_LOCK(map->pktid_lock);

	ASSERT((nkey != BCM_PKTID_INVALID) && (nkey <= map->items));

	if ((nkey == BCM_PKTID_INVALID) || (nkey > map->items)) {
		printf("%s:%d: Error! out-of-range pktid<%u>\n",
			__FUNCTION__, __LINE__, nkey);
		BCM_PKTID_UNLOCK(map->pktid_lock, flags);
		return NULL;
	}

	locker = GET_LOCKER(map, nkey);

#if defined(BCM_PKTID_AUDIT_MAP)
	BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_DUPLICATE_FREE); /* Audit duplicate FREE */
#endif /* BCM_PKTID_AUDIT_MAP */

	if (locker->state == LOCKER_IS_FREE) { /* Debug check for cloned numbered key */
		printf("%s:%d: Error! freeing invalid pktid<%u>\n",
			__FUNCTION__, __LINE__, nkey);
		ASSERT(locker->state != LOCKER_IS_FREE);

		BCM_PKTID_UNLOCK(map->pktid_lock, flags);
		return NULL;
	}

	/* Check for the colour of the buffer i.e The buffer posted for TX,
	 * should be freed for TX completion. Similarly the buffer posted for
	 * IOCTL should be freed for IOCT completion etc.
	 */
	if ((pkttype != PKTTYPE_NO_CHECK) && (locker->pkttype != pkttype)) {

		BCM_PKTID_UNLOCK(map->pktid_lock, flags);

		printf("%s:%d: Error! Invalid Buffer Free for pktid<%u>\n",
			__FUNCTION__, __LINE__, nkey);
		ASSERT(locker->pkttype == pkttype);

		return NULL;
	}

	if (rsv_locker == BCM_PKTID_FREE_LOCKER) {
		map->avail++;
		map->keys[map->avail] = nkey; /* make this numbered key available */
		locker->state = LOCKER_IS_FREE; /* open and free Locker */
	} else {
		/* pktid will be reused, but the locker does not have a valid pkt */
		locker->state = LOCKER_IS_RSVD;
	}

	map->release_cnt++;

#if defined(BCM_PKTID_AUDIT_MAP)
	BCM_PKTID_AUDIT(osh, handle, nkey, BCM_PKTID_TEST_IS_FREE);
#endif /* BCM_PKTID_AUDIT_MAP */

	pkt = locker->pkt;
	locker->pkt = NULL; /* Clear pkt */

	BCM_PKTID_UNLOCK(map->pktid_lock, flags);

	return pkt;
}
#endif /* BCM_PCIE_PKTID */
