/*
 * Timer functions used by EMFL. These Functions can be moved to
 * shared/linux_osl.c, include/linux_osl.h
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
 * $Id: osl_linux.c 878534 2026-09-04 05:17:52Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include "osl_linux.h"

#ifdef CMWIFI
#include <siutils.h>
#include <bcmutils.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_pub.h>
#include <wl_export.h>
#include <wl_linux.h>

osl_timer_t *
igsc_osl_timer_init(wl_info_t *wl, const char *name, void (*fn)(void *arg), void *arg)
{
	ASSERT(wl);
	return (osl_timer_t *)wl_init_timer(wl, fn, arg, name);
}

void
igsc_osl_timer_add(wl_info_t *wl, osl_timer_t *t, uint32 ms, bool periodic)
{
	ASSERT(wl);
	wl_add_timer(wl, t,  ms, periodic);
}

void
igsc_osl_timer_update(wl_info_t *wl, osl_timer_t *t, uint32 ms, bool periodic)
{
	ASSERT(wl);
	wl_del_timer(wl, t);
	wl_add_timer(wl, t,  ms, periodic);
}

bool
igsc_osl_timer_del(wl_info_t *wl, osl_timer_t *t)
{
	ASSERT(wl);
	return (wl_del_timer(wl, t));
}

#else
static void
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
igs_osl_timer(struct timer_list *data)
#else
igs_osl_timer(ulong data)
#endif
{
	igs_osl_timer_t *t;

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 16, 0))
	t = timer_container_of(t, data, timer);
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
	t = from_timer(t, data, timer);
#else
	t = (igs_osl_timer_t *)data;
#endif

	ASSERT(t->set);

	if (t->periodic) {
#if defined(BCMJTAG) || defined(BCMSLTGT)
		t->timer.expires = jiffies + t->ms*HZ/1000*htclkratio;
#else
		t->timer.expires = jiffies + t->ms*HZ/1000;
#endif /* defined(BCMJTAG) || defined(BCMSLTGT) */
		add_timer(&t->timer);
		t->set = TRUE;
		t->fn(t->arg);
	} else {
		t->set = FALSE;
		/*
		 * Ownership of 't' passes to t->fn() (and whatever it decides to
		 * do with the timer it was invoked for) from this point on -
		 * do NOT free 't' here. A concurrent igs_osl_timer_del()/
		 * igsc_sdb_cancel_timer() call may already be referencing 't'
		 * via BCM_TIMER_DELETE_SYNC(), and freeing it here as well as
		 * there would be a double free; never freeing it here is safe
		 * because igsc_sdb_timer() (t->fn) is responsible for freeing
		 * the timer that just fired once it is done needing it.
		 *
		 * NOTE (merge r877592): upstream independently patched this
		 * same self-free with "if (!t->set) { ...free...t...}" here in
		 * the dispatcher. That check is incompatible with the ownership
		 * model above and was intentionally NOT carried over: every
		 * t->fn() in this design (igsc_rtlist_timer(),
		 * igsc_sdb_timer(), igsc_sdb_timer_ipv6(), igsc_mldv2_state())
		 * already frees 't' itself once done, so re-adding a
		 * conditional free here would double-free 't' on essentially
		 * every non-periodic timer firing (t->set reads FALSE at this
		 * point in the normal, non-raced case too, not just the raced
		 * one r877592's check meant to guard against).
		 */
		t->fn(t->arg);
	}

	return;
}

igs_osl_timer_t *
igs_osl_timer_init(const char *name, void (*fn)(void *arg), void *arg)
{
	igs_osl_timer_t *t;

	if ((t = MALLOC(NULL, sizeof(igs_osl_timer_t))) == NULL) {
		printk(KERN_ERR "igs_osl_timer_init: out of memory, malloced %zu bytes\n",
		       sizeof(igs_osl_timer_t));
		return (NULL);
	}

	bzero(t, sizeof(igs_osl_timer_t));

	t->fn = fn;
	t->arg = arg;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4, 19, 0))
	t->timer.data = (ulong)t;
#endif
	t->timer.function = igs_osl_timer;
#ifdef BCMDBG
	if ((t->name = MALLOC(NULL, strlen(name) + 1)) != NULL) {
		strcpy(t->name, name);
	}
#endif

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
	timer_setup(&t->timer, igs_osl_timer, 0);
#else
	init_timer(&t->timer);
#endif

	return (t);
}

void
igs_osl_timer_add(igs_osl_timer_t *t, uint32 ms, bool periodic)
{
	ASSERT(!t->set);

	t->set = TRUE;
	t->ms = ms;
	t->periodic = periodic;
#if defined(BCMJTAG) || defined(BCMSLTGT)
	t->timer.expires = jiffies + ms*HZ/1000*htclkratio;
#else
	t->timer.expires = jiffies + ms*HZ/1000;
#endif /* defined(BCMJTAG) || defined(BCMSLTGT) */

	add_timer(&t->timer);

	return;
}

void
igs_osl_timer_update(igs_osl_timer_t *t, uint32 ms, bool periodic)
{
	if (!t || !t->set) {
		return;
	}

	if (!BCM_TIMER_DELETE(&t->timer)) {
		/* Timer is no longer pending in the kernel wheel (already firing/fired).
		 * Do not re-arm a timer that is executing or completed.
		 */
		return;
	}

	t->ms = ms;
	t->periodic = periodic;
	t->set = TRUE;
#if defined(BCMJTAG) || defined(BCMSLTGT)
	t->timer.expires = jiffies + ms*HZ/1000*htclkratio;
#else
	t->timer.expires = jiffies + ms*HZ/1000;
#endif /* defined(BCMJTAG) || defined(BCMSLTGT) */

	add_timer(&t->timer);

	return;
}

/*
 * Delete a timer and free its memory.  Always returns TRUE.
 *
 * IMPORTANT: must NOT be called while holding any lock that the timer
 * callback also acquires (e.g. sdb_lock), as BCM_TIMER_DELETE_SYNC() will
 * wait for an in-flight callback to complete and would deadlock.
 * Use igsc_sdb_cancel_timer() instead when sdb_lock is held.
 *
 * NOTE: deletion/wait is NOT gated on t->set. igs_osl_timer() clears t->set
 * before invoking t->fn(), i.e. before the callback has done any real work -
 * so t->set only tells us whether the timer is still armed in the kernel
 * wheel, not whether a firing of it is currently in flight. Gating on it
 * previously caused igs_osl_timer_del() to skip BCM_TIMER_DELETE_SYNC()
 * entirely whenever it raced a timer that had just fired and was blocked
 * acquiring sdb_lock, which could free the timer's owner out from under
 * the still-in-flight callback.
 */
bool
igs_osl_timer_del(igs_osl_timer_t *t)
{
	if (t == NULL)
		return (TRUE);

	if (!BCM_TIMER_DELETE(&t->timer)) {
		/*
		 * Timer is not pending in the kernel wheel - its callback is
		 * either currently executing or has already run to completion.
		 * Wait for it either way. This is safe to reference &t->timer
		 * here because igs_osl_timer() no longer frees 't' itself
		 * (see osl_linux.c); the only free is the one below, performed
		 * once by whichever path (here, or igsc_sdb_timer()) is
		 * currently the sole owner of 't'.
		 */
		BCM_TIMER_DELETE_SYNC(&t->timer);
	}

#ifdef BCMDBG
	if (t->name) {
		MFREE(NULL, t->name, strlen(t->name) + 1);
	}
#endif
	MFREE(NULL, t, sizeof(igs_osl_timer_t));

	return (TRUE);
}
#endif /* CMWIFI */

#ifdef CMWIFI
osl_lock_t
OSL_LOCK_CREATE(uint8 *name)
{
	osl_lock_t lock;

	lock = MALLOC(NULL, sizeof(osl_lock_t));

	if (lock == NULL)
	{
		printf("Memory alloc for lock object failed\n");
		return (NULL);
	}

	spin_lock_init(&lock->slock);
	strncpy(lock->name, name, 16);

	return (lock);
}

void
OSL_LOCK_DESTROY(osl_lock_t lock)
{
	MFREE(NULL, lock, sizeof(osl_lock_t));
	return;
}

void OSL_LOCK(osl_lock_t lock)
{
	return;
}

void OSL_UNLOCK(osl_lock_t lock)
{
	return;
}

char *DEV_IFNAME(void *dev)
{
	return (((struct net_device *)dev)->name);
}

void *osl_pci_get_drvdata(struct pci_dev *pdev)
{
	return (pci_get_drvdata(pdev));
}

#endif /* CMWIFI */
