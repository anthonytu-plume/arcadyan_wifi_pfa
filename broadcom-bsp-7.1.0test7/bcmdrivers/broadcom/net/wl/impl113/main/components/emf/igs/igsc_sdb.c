/*
 * This file contains the common code routines to access/update the
 * IGMP Snooping database.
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
 * $Id: igsc_sdb.c 879478 2026-09-23 19:03:25Z $
 */
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <ethernet.h>
#include <bcmip.h>
#include <osl.h>
#include <clist.h>
#if defined(linux)
#include <osl_linux.h>
#else /* !defined(linux) */
#error "Unsupported osl"
#endif /* defined(linux) */
#include "emfc_export.h"
#include "igs_cfg.h"
#include "igsc_export.h"
#include "igsc.h"
#include "igsc_sdb.h"

/* Forward declaration: igsc_sdb_mh_delete() below calls this before its
 * definition further down the file.
 */
static void igsc_sdb_cancel_timer(igsc_info_t *igsc_info, igsc_mh_t *mh);

/*
 * Description: This function initializes the IGSDB. IGSDB group
 *              entries are organized as a hash table with chaining
 *              for collision resolution. Each IGSDB group entry
 *              points to the chain of IGSDB host entries that are
 *              members of the group.
 *
 * Input:       igsc_info - IGSL Common code global data handle
 */
void
igsc_sdb_init(igsc_info_t *igsc_info)
{
	int32 i;

	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		clist_init_head(&igsc_info->mgrp_sdb[i]);
#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
		clist_init_head(&igsc_info->mgrp_sdb_ipv6[i]);
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */
	}

	return;
}

/*
 * Description: This function deletes the host entry of IGSDB. It also
 *              deletes the corresponding interfaces and group entries
 *              if this is the last member of the group.
 *
 * Input:       igsc_info - IGSL Common code global data handle
 *              mh        - Pointer to Multicast host entry of IGSDB
 *
 * Return:      TRUE if mh->mh_mgrp (the group entry) was also deleted and
 *              freed as a side effect of removing its last host - callers
 *              that keep iterating over a group's host list (or the group
 *              list itself) MUST check this and stop touching that mgrp,
 *              rather than dereferencing it again (use-after-free).
 */
static bool
igsc_sdb_mh_delete(igsc_info_t *igsc_info, igsc_mh_t *mh)
{
	bool group_deleted = FALSE;

	/* Delete the host entry list node FIRST while under lock,
	 * so no other thread can find mh in the list during any lock drop.
	 */
	clist_delete(&mh->mh_list);

	/* Delete the interface entry if no stream is going on it */
	if (--mh->mh_mi->mi_ref == 0)
	{
		IGS_DEBUG("Deleting interface entry %p\n", mh->mh_mi);

		/*
		 * Delete the MFDB entry if no more members of the group are
		 * present on the interface. This is best-effort: even if it
		 * fails, still fall through and unlink+free our local 'mh_mi'
		 * bookkeeping below (and still run the mh_mgrp cascade-check
		 * further down) rather than returning early. Returning early
		 * here used to leave mh_mi linked in mgrp->mi_head with
		 * mi_ref == 0 (a later igsc_sdb_member_add() on this same
		 * interface would find it and trip ASSERT(mi->mi_ref > 0)),
		 * and left mh_mgrp permanently un-freed if this was its last
		 * host.
		 */
		if (emfc_mfdb_membership_del(igsc_info->emf_handle,
		                             mh->mh_mgrp->mgrp_ip,
		                             mh->mh_mi->mi_ifp) != SUCCESS)
		{
			IGS_ERROR("Membership entry %x %p delete failed\n",
			          mh->mh_mgrp->mgrp_ip, mh->mh_mi->mi_ifp);
		}

		clist_delete(&mh->mh_mi->mi_list);
		MFREE(igsc_info->osh, mh->mh_mi, sizeof(igsc_mi_t));
	}

	IGSC_STATS_DECR(igsc_info, igmp_mcast_members);

	/* If the member being deleted is last node in the host list,
	 * delete the group entry also.
	 */
	if (clist_empty(&mh->mh_mgrp->mh_head))
	{
		IGS_IGSDB("Deleting group entry of %d.%d.%d.%d too\n",
		          (mh->mh_mgrp->mgrp_ip >> 24),
		          ((mh->mh_mgrp->mgrp_ip >> 16) & 0xff),
		          ((mh->mh_mgrp->mgrp_ip >> 8) & 0xff),
		          (mh->mh_mgrp->mgrp_ip & 0xff));

		clist_delete(&mh->mh_mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mh->mh_mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_DECR(igsc_info, igmp_mcast_groups);
		group_deleted = TRUE;
	}

	/*
	 * Cancel and wait for mh's own timer LAST, only once mh_mi/mh_mgrp
	 * are fully done being referenced. igsc_sdb_cancel_timer() briefly
	 * drops sdb_lock; if it ran earlier (before the mh_mi/mh_mgrp
	 * handling above), a concurrent, fully-legitimate deletion of a
	 * different host sharing the same mh_mi/mh_mgrp could free them
	 * during that window, and mh_mi->mi_ref / mh_mgrp->mh_head above
	 * would then be dereferencing freed memory. Doing this last means
	 * there is nothing left in this function to resume using afterward
	 * except mh itself, which stays safe throughout (unlinked at the
	 * top, and not reachable by any other path).
	 */
	igsc_sdb_cancel_timer(igsc_info, mh);

	MFREE(igsc_info->osh, mh, sizeof(igsc_mh_t));

	return group_deleted;
}

#define MAX_MISS_REPORT_CNT	3

/*
 * igsc_sdb_cancel_timer - safely cancel mh->mgrp_timer while sdb_lock is held.
 *
 * The timer callback (igsc_sdb_timer) also acquires sdb_lock, so we cannot
 * call BCM_TIMER_DELETE_SYNC() while holding it (deadlock).  This helper:
 *   1. Clears mh->mgrp_timer under sdb_lock so the callback, if already
 *      blocked waiting for the lock, will see NULL and bail out without
 *      touching mh.
 *   2. Drops sdb_lock and calls igs_osl_timer_del() to wait for any
 *      in-flight callback to complete.
 *   3. Re-acquires sdb_lock before returning.
 */
static void
igsc_sdb_cancel_timer(igsc_info_t *igsc_info, igsc_mh_t *mh)
{
	igs_osl_timer_t *t = mh->mgrp_timer;

	if (t == NULL)
		return;

	/* Signal to a blocked callback that mh is being torn down */
	mh->mgrp_timer = NULL;

	OSL_UNLOCK(igsc_info->sdb_lock);

	igs_osl_timer_del(t);

	OSL_LOCK(igsc_info->sdb_lock);
}

/*
 * Description: This function is called when no reports are received
 *              from any of the participating group members with in
 *              multicast group membership interval time. It deletes
 *              all the group member information from IGSDB so that
 *              the multicast stream forwarding is stopped.
 *
 * Input:       mh - Pointer to multicast host entry that timed out.
 */
static void
igsc_sdb_timer(igsc_mh_t *mh)
{
	igsc_info_t *igsc_info;
	igs_osl_timer_t *t;

	/*
	 * Read igsc_info off mh directly (not via mh->mh_mgrp->igsc_info):
	 * mh_mgrp may already be freed by a concurrent igsc_sdb_mh_delete()
	 * call for this same mh (which cancels the timer only after mh_mgrp
	 * is done being referenced - see igsc_sdb_mh_delete()), and this
	 * dereference happens before we can take any lock to check that.
	 * mh itself is always safe here: it stays allocated until its own
	 * timer is confirmed canceled.
	 */
	igsc_info = mh->mh_igsc_info;
	OSL_LOCK(igsc_info->sdb_lock);

	/*
	 * igsc_sdb_cancel_timer() sets mgrp_timer to NULL under sdb_lock
	 * before calling igs_osl_timer_del(). If we see NULL here it means
	 * a concurrent deletion has taken ownership of mh and of freeing
	 * the timer that just fired - return early without touching mh
	 * or t.
	 */
	if (mh->mgrp_timer == NULL) {
		OSL_UNLOCK(igsc_info->sdb_lock);
		return;
	}

	/*
	 * Capture the timer that just fired before mh->mgrp_timer is
	 * replaced or nulled below. igs_osl_timer() no longer frees this
	 * timer itself (see osl_linux.c) - from here on we own it, and
	 * free it explicitly below once sdb_lock is released.
	 */
	t = mh->mgrp_timer;

	if (mh->missed_report_cnt >= MAX_MISS_REPORT_CNT) {
		IGSC_STATS_INCR(igsc_info, igmp_mem_timeouts);

		IGS_IGSDB("Multicast host entry %d.%d.%d.%d for %d.%d.%d.%d timed out\n",
			(mh->mh_ip >> 24), ((mh->mh_ip >> 16) & 0xff),
			((mh->mh_ip >> 8) & 0xff), (mh->mh_ip & 0xff),
			(mh->mh_mgrp->mgrp_ip >> 24), ((mh->mh_mgrp->mgrp_ip >> 16) & 0xff),
			((mh->mh_mgrp->mgrp_ip >> 8) & 0xff), (mh->mh_mgrp->mgrp_ip & 0xff));

		mh->mgrp_timer = NULL;
		igsc_sdb_mh_delete(igsc_info, mh);
	} else {
		mh->missed_report_cnt++;
		IGSC_STATS_INCR(igsc_info, igmp_missed_report_to);
		IGS_IGSDB("Missed report from %d.%d.%d.%d for %d.%d.%d.%d %d times.Waiting..\n",
				(mh->mh_ip >> 24), ((mh->mh_ip >> 16) & 0xff),
				((mh->mh_ip >> 8) & 0xff), (mh->mh_ip & 0xff),
				(mh->mh_mgrp->mgrp_ip >> 24), ((mh->mh_mgrp->mgrp_ip >> 16) & 0xff),
				((mh->mh_mgrp->mgrp_ip >> 8) & 0xff), (mh->mh_mgrp->mgrp_ip & 0xff),
				mh->missed_report_cnt);

		mh->mgrp_timer = igs_osl_timer_init("IGMPV2_GRP_MEM_INTV",
				(void (*)(void *))igsc_sdb_timer, (void *)mh);

		igs_osl_timer_add(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);
	}

	OSL_UNLOCK(igsc_info->sdb_lock);

	/*
	 * Free the timer that just fired. This is done lock-free and without
	 * del_timer()/BCM_TIMER_DELETE_SYNC(): we are currently executing
	 * inside that very timer's callback, so it is by definition no
	 * longer pending and no concurrent invocation of it can exist.
	 * No other code path can reach 't' anymore either, since
	 * mh->mgrp_timer was updated (above, under sdb_lock) to no longer
	 * point at it before we dropped the lock.
	 */
#ifdef BCMDBG
	if (t->name) {
		MFREE(NULL, t->name, strlen(t->name) + 1);
	}
#endif
	MFREE(NULL, t, sizeof(igs_osl_timer_t));

	return;
}

/*
 * Description: This function does the IGSDB lookup to locate a multicast
 *              group entry.
 *
 * Input:       mgrp_ip - Multicast group address of the entry.
 *
 * Return:      Returns NULL is no group entry is found. Otherwise
 *              returns pointer to the IGSDB group entry.
 */
static igsc_mgrp_t *
igsc_sdb_group_find(igsc_info_t *igsc_info, uint32 mgrp_ip)
{
	uint32 hash;
	igsc_mgrp_t *mgrp;
	clist_head_t *ptr;

	ASSERT(IP_ISMULTI(mgrp_ip));

	hash = IGSDB_MGRP_HASH(mgrp_ip);

	for (ptr = igsc_info->mgrp_sdb[hash].next;
	     ptr != &igsc_info->mgrp_sdb[hash]; ptr = ptr->next)
	{
		mgrp = clist_entry(ptr, igsc_mgrp_t, mgrp_hlist);

		/* Compare group address */
		if (mgrp_ip == mgrp->mgrp_ip)
		{
			IGS_IGSDB("Multicast Group entry %d.%d.%d.%d found\n",
			          (mgrp_ip >> 24), ((mgrp_ip >> 16) & 0xff),
			          ((mgrp_ip >> 8) & 0xff), (mgrp_ip & 0xff));

			return (mgrp);
		}
	}

	return (NULL);
}

/*
 * Description: This fnction does the MFDB lookup to locate host entry
 *              of the specified group.
 *
 * Input:       igsc_info - IGMP Snooper instance handle.
 *              mgrp      - Pointer to multicast group entry of IGSDB
 *              mh_ip     - Member IP Address to find
 *              ifp       - Pointer to the member interface.
 *
 * Return:      Returns pointer to host entry or NULL.
 */
static igsc_mh_t *
igsc_sdb_mh_entry_find(igsc_info_t *igsc_info, igsc_mgrp_t *mgrp,
                       uint32 mh_ip, void *ifp)
{
	igsc_mh_t *mh;
	clist_head_t *ptr;

	for (ptr = mgrp->mh_head.next;
	     ptr != &mgrp->mh_head; ptr = ptr->next)
	{
		mh = clist_entry(ptr, igsc_mh_t, mh_list);
		if ((mh_ip == mh->mh_ip) && (ifp == mh->mh_mi->mi_ifp))
		{
			return (mh);
		}
	}

	return (NULL);
}

static igsc_mi_t *
igsc_sdb_mi_entry_find(igsc_info_t *igsc_info, igsc_mgrp_t *mgrp, void *ifp)
{
	igsc_mi_t *mi;
	clist_head_t *ptr;

	for (ptr = mgrp->mi_head.next;
	     ptr != &mgrp->mi_head; ptr = ptr->next)
	{
		mi = clist_entry(ptr, igsc_mi_t, mi_list);
		if (ifp == mi->mi_ifp)
		{
			return (mi);
		}
	}

	return (NULL);
}

/*
 * Description: This function does the IGSDB lookup to locate a host
 *              entry of the specified multicast group.
 *
 * Input:       igsc_info - IGMP Snooper instance handle.
 *              mgrp_ip   - Multicast group IP address of the entry.
 *              mh_ip     - Multicast host address.
 *              ifp       - Pointer to the interface on which the member
 *                          is present.
 *
 * Return:      Returns NULL is no host entry is found. Otherwise
 *              returns pointer to the IGSDB host entry.
 */
static igsc_mh_t *
igsc_sdb_member_find(igsc_info_t *igsc_info, uint32 mgrp_ip,
                     uint32 mh_ip, void *ifp)
{
	uint32 hash;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;

	ASSERT(IP_ISMULTI(mgrp_ip));

	hash = IGSDB_MGRP_HASH(mgrp_ip);

	/* Find group entry */
	mgrp = igsc_sdb_group_find(igsc_info, mgrp_ip);

	if (mgrp != NULL)
	{
		/* Find host entry */
		mh = igsc_sdb_mh_entry_find(igsc_info, mgrp, mh_ip, ifp);

		if (mh != NULL)
		{
			IGS_IGSDB("Host entry of %d.%d.%d.%d:%d.%d.%d.%d:%p found\n",
			          (mgrp_ip >> 24), ((mgrp_ip >> 16) & 0xff),
			          ((mgrp_ip >> 8) & 0xff), (mgrp_ip & 0xff),
			          (mh_ip >> 24), ((mh_ip >> 16) & 0xff),
			          ((mh_ip >> 8) & 0xff), (mh_ip & 0xff), ifp);
			return (mh);
		}
	}

	IGS_IGSDB("Host entry %x %x %p not found\n", mgrp_ip, mh_ip, ifp);

	return (NULL);
}

#ifdef MEDIAROOM_IGMP_WAR
/* MSFT MediaRoom clients are aware of the entire group. If one client sends out a membership
 * report and the other clients see it, the other clients will not send out separate membership
 * reports. This causes us to age out perfectly good streaming clients and causes packet loss.
 * WAR this by updating the timer for entire group
 */
static void
update_all_timers_in_group(igsc_info_t *igsc_info, igsc_mgrp_t *mgrp,
                       uint32 mh_ip, void *ifp)
{
	igsc_mh_t *mh;
	clist_head_t *ptr;

	for (ptr = mgrp->mh_head.next;
	     ptr != &mgrp->mh_head; ptr = ptr->next)
	{
		mh = clist_entry(ptr, igsc_mh_t, mh_list);
		IGS_IGSDB("Refreshing timer for group %x and host %x\n",
			mh->mh_mgrp->mgrp_ip, mh->mh_ip);
		igs_osl_timer_update(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);
	}

	return;
}
#endif /* MEDIAROOM_IGMP_WAR */

/*
 * Description: This function is called by IGMP Snooper when it wants
 *              to add IGSDB entry or refresh the entry. This function
 *              is also called by the management application to add a
 *              static IGSDB entry.
 *
 *              If the IGSDB entry is not present, it allocates group
 *              entry, host entry, interface entry and links them
 *              together. Othewise it just updates the timer for the
 *              matched host entry.
 *
 * Input:       mgrp_ip - Multicast group IP address of the entry.
 *              mh_ip   - Multicast host address. When adding static
 *                        entry this parameter is zero.
 *              ifp     - Pointer to the interface on which the member
 *                        is present.
 *
 * Return:      SUCCESS or FAILURE
 */

int32
igsc_sdb_member_add(igsc_info_t *igsc_info, void *ifp, uint32 mgrp_ip,
                    uint32 mh_ip)
{
	int32 hash, ret;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;
	igsc_mi_t *mi;

	ASSERT(IP_ISMULTI(mgrp_ip));
	ASSERT(!IP_ISMULTI(mh_ip));

	if (!ifp)
		return (FAILURE);

	OSL_LOCK(igsc_info->sdb_lock);

	/* If the group entry doesn't exist, add a new entry and update
	 * the member/host information.
	 */
	mgrp = igsc_sdb_group_find(igsc_info, mgrp_ip);

	if (mgrp != NULL) {
		IGS_IGSDB("Refreshing FDB entry for group %d.%d.%d.%d:%d.%d.%d.%d\n",
			(mgrp_ip >> 24), ((mgrp_ip >> 16) & 0xff),
			((mgrp_ip >> 8) & 0xff), (mgrp_ip & 0xff),
			(mh_ip >> 24), ((mh_ip >> 16) & 0xff),
			((mh_ip >> 8) & 0xff), (mh_ip & 0xff));

		/* Avoid adding duplicate entries */
		mh = igsc_sdb_mh_entry_find(igsc_info, mgrp, mh_ip, ifp);
		if (mh != NULL)
		{
			mh->missed_report_cnt = 0;
#ifdef MEDIAROOM_IGMP_WAR
			/* Refresh the group interval timer for all group members */
			update_all_timers_in_group(igsc_info, mgrp, mh_ip, ifp);
#else
			/* Refresh the group interval timer for this group */
			igs_osl_timer_update(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);
#endif
			OSL_UNLOCK(igsc_info->sdb_lock);
			return (SUCCESS);
		}
	}

	/* Limit the total number of members to prevent OOM by IGMP Snooping Database attack */
	if (igsc_info->stats.igmp_mcast_members >= IGSDB_MAX_MCAST_MEMBERS)
	{
		IGS_IGSDB("Exceeded maximum IGSDB members: "
				"current(IPv4:%u) >= Max(%d)\n",
				igsc_info->stats.igmp_mcast_members,
				IGSDB_MAX_MCAST_MEMBERS);
		goto sdb_add_exit0;
	}

	if (mgrp == NULL)
	{
		/* Allocate and initialize multicast group entry */
		mgrp = MALLOC(igsc_info->osh, sizeof(igsc_mgrp_t));
		if (mgrp == NULL)
		{
			IGS_ERROR("Failed to alloc size %zu for IGSDB group entry\n",
			          sizeof(igsc_mgrp_t));
			goto sdb_add_exit0;
		}

		mgrp->mgrp_ip = mgrp_ip;
		clist_init_head(&mgrp->mh_head);
		clist_init_head(&mgrp->mi_head);
		mgrp->igsc_info = igsc_info;

		IGS_IGSDB("Adding group entry %d.%d.%d.%d\n",
		          (mgrp_ip >> 24), ((mgrp_ip >> 16) & 0xff),
		          ((mgrp_ip >> 8) & 0xff), (mgrp_ip & 0xff));

		/* Add the group entry to hash table */
		hash = IGSDB_MGRP_HASH(mgrp_ip);
		clist_add_head(&igsc_info->mgrp_sdb[hash], &mgrp->mgrp_hlist);

		IGSC_STATS_INCR(igsc_info, igmp_mcast_groups);
	}

	/* Allocate and initialize multicast host entry */
	mh = MALLOC(igsc_info->osh, sizeof(igsc_mh_t));
	if (mh == NULL)
	{
		IGS_ERROR("Failed to allocated memory size %zu for IGSDB host entry\n",
		          sizeof(igsc_mh_t));
		goto sdb_add_exit1;
	}

	/* Initialize the host entry */
	mh->missed_report_cnt = 0;
	mh->mh_ip = mh_ip;
	mh->mh_mgrp = mgrp;
	/* Set once, never changed - see igsc_sdb.h for why igsc_sdb_timer()
	 * must reach igsc_info this way rather than via mh->mh_mgrp.
	 */
	mh->mh_igsc_info = igsc_info;

	IGS_IGSDB("Adding host entry %d.%d.%d.%d on interface %p\n",
	          (mh_ip >> 24), ((mh_ip >> 16) & 0xff),
	          ((mh_ip >> 8) & 0xff), (mh_ip & 0xff), ifp);

	IGSC_STATS_INCR(igsc_info, igmp_mcast_members);

	/* Set the group interval timer */
	mh->mgrp_timer = igs_osl_timer_init("IGMPV2_GRP_MEM_INTV",
	                                (void (*)(void *))igsc_sdb_timer,
	                                (void *)mh);
	if (mh->mgrp_timer == NULL)
	{
		IGS_ERROR("Failed to allocate memory size %zu for IGSDB timer\n",
			sizeof(igs_osl_timer_t));
		goto sdb_add_exit2;
	}

	igs_osl_timer_add(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);

	/* Add the host entry to the group */
	clist_add_head(&mgrp->mh_head, &mh->mh_list);

	/* Avoid adding duplicate interface list entries */
	mi = igsc_sdb_mi_entry_find(igsc_info, mgrp, ifp);
	if (mi != NULL)
	{
		/* Link the interface list entry */
		mh->mh_mi = mi;

		/* Increment ref count indicating a new reference from
		 * host entry.
		 */
		ASSERT(mi->mi_ref > 0);
		mi->mi_ref++;

		OSL_UNLOCK(igsc_info->sdb_lock);
		return (SUCCESS);
	}

	ret = emfc_mfdb_membership_add(igsc_info->emf_handle,
	                               mgrp->mgrp_ip, ifp);
	if (ret != SUCCESS)
	{
		IGS_ERROR("Failed to add MFDB entry for %x %p\n",
		          mgrp_ip, ifp);
		goto sdb_add_exit3;
	}

	/* Allocate and initialize multicast interface entry */
	mi = MALLOC(igsc_info->osh, sizeof(igsc_mi_t));
	if (mi == NULL)
	{
		IGS_ERROR("Failed to allocated memory size %zu for interface entry\n",
		          sizeof(igsc_mi_t));
		goto sdb_add_exit4;
	}

	/* Initialize the multicast interface list entry */
	mi->mi_ifp = ifp;
	mi->mi_ref = 1;

	IGS_IGSDB("Adding interface entry for interface %p\n", mi->mi_ifp);

	/* Add the multicast interface entry */
	clist_add_head(&mgrp->mi_head, &mi->mi_list);

	/* Link the interface list entry to host entry */
	mh->mh_mi = mi;

	OSL_UNLOCK(igsc_info->sdb_lock);

	return (SUCCESS);

sdb_add_exit4:
	emfc_mfdb_membership_del(igsc_info->emf_handle, mgrp->mgrp_ip, ifp);
sdb_add_exit3:
	clist_delete(&mh->mh_list);

	/*
	 * Check + free the group (if this was its last host) BEFORE
	 * calling igsc_sdb_cancel_timer() below, which temporarily drops
	 * sdb_lock. Checking mgrp->mh_head only after that drop would
	 * race against a concurrent thread independently freeing mgrp
	 * during the window. mgrp is set to NULL so the sdb_add_exit1
	 * check below (reached via fallthrough from here) does not
	 * re-examine/double-free it.
	 */
	if (clist_empty(&mgrp->mh_head))
	{
		clist_delete(&mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_DECR(igsc_info, igmp_mcast_groups);
		mgrp = NULL;
	}

	igsc_sdb_cancel_timer(igsc_info, mh);
sdb_add_exit2:
	MFREE(igsc_info->osh, mh, sizeof(igsc_mh_t));
sdb_add_exit1:
	/*
	 * Re-look-up mgrp by key rather than trust the local pointer: the
	 * igsc_sdb_cancel_timer() call above may have dropped sdb_lock, during
	 * which a concurrent, independent deletion of this group's other
	 * hosts could have freed mgrp even though our own check above (taken
	 * before the drop) found it non-empty. A key-based lookup is immune
	 * to that - it simply won't find mgrp if it is already gone.
	 */
	mgrp = igsc_sdb_group_find(igsc_info, mgrp_ip);
	if (mgrp != NULL && clist_empty(&mgrp->mh_head))
	{
		clist_delete(&mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_DECR(igsc_info, igmp_mcast_groups);
	}
sdb_add_exit0:
	OSL_UNLOCK(igsc_info->sdb_lock);
	return (FAILURE);
}

#ifdef BCM_NBUFF_WLMCAST
/* igsc_sdb_sta_del API is an obsolete function which will not be used in
 * BRANCH_KUDU_17_10 after IPV6 mc support is checked in, it is keep here to
 * make old KUDU)_TWIG branches like TWIG_17_10_25 branches to compile as it
 * use trunk emf source
 */
int32
igsc_sdb_sta_del(igsc_info_t *igsc_info, void *ifp, uint32 mh_ip)
{
	uint32 hash;
	igsc_mgrp_t *mgrp;
	clist_head_t *ptr;
	int32 ret = SUCCESS;
	igsc_mh_t *mh;
	OSL_LOCK(igsc_info->sdb_lock);
	/*
	 * igsc_sdb_mh_delete() (via igsc_sdb_cancel_timer()) may temporarily
	 * drop sdb_lock. Advancing ptr to ptr->next before calling it only
	 * protects against OUR OWN deletion freeing the current mgrp - it
	 * does not protect against a concurrent, unrelated caller freeing
	 * the group ptr was just advanced to during that dropped-lock
	 * window, which would leave ptr dangling. So restart the whole scan
	 * from scratch after every deletion, the same way
	 * igsc_sdb_interface_del() does.
	 */
restart:
	/* go through all mutlicast group and find the sta to remove it */
	for (hash = 0; hash < IGSDB_HASHT_SIZE; hash++) {
		for (ptr = igsc_info->mgrp_sdb[hash].next;
				ptr != &igsc_info->mgrp_sdb[hash]; ptr = ptr->next)
		{
			mgrp = clist_entry(ptr, igsc_mgrp_t, mgrp_hlist);
			mh = igsc_sdb_member_find(igsc_info, mgrp->mgrp_ip, mh_ip, ifp);
			if (mh != NULL)
			{
				IGS_IGSDB("Deleting host entry %d.%d.%d.%d\n",
						(mh_ip >> 24), ((mh_ip >> 16) & 0xff),
						((mh_ip >> 8) & 0xff), (mh_ip & 0xff));
				igsc_sdb_mh_delete(igsc_info, mh);
				goto restart;
			}
		}
	}
	OSL_UNLOCK(igsc_info->sdb_lock);
	return ret;
}
#endif /* BCM_NBUFF_WLMCAST */

/*
 * Description: This function is called by the IGMP snooper layer
 *              to delete the IGSDB host entry. It deletes the group
 *              entry also if the host entry is last in the group.
 *
 * Input:       Same as above function.
 *
 * Return:      SUCCESS or FAILURE
 */
int32
igsc_sdb_member_del(igsc_info_t *igsc_info, void *ifp, uint32 mgrp_ip,
                    uint32 mh_ip)
{
	igsc_mh_t *mh;

	OSL_LOCK(igsc_info->sdb_lock);

	mh = igsc_sdb_member_find(igsc_info, mgrp_ip, mh_ip, ifp);

	if (mh != NULL)
	{
		IGS_IGSDB("Deleting host entry %d.%d.%d.%d\n",
		          (mh_ip >> 24), ((mh_ip >> 16) & 0xff),
		          ((mh_ip >> 8) & 0xff), (mh_ip & 0xff));

		igsc_sdb_mh_delete(igsc_info, mh);

		OSL_UNLOCK(igsc_info->sdb_lock);

		return (SUCCESS);
	}

	OSL_UNLOCK(igsc_info->sdb_lock);

	return (FAILURE);
}

/*
 * Description: This function clears the group interval timers and
 *              deletes the group, host and interface entries of the
 *              IGSDB.
 */
void
igsc_sdb_clear(igsc_info_t *igsc_info)
{
	uint32 i;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;

	OSL_LOCK(igsc_info->sdb_lock);

	/*
	 * Delete all group entries. igsc_sdb_mh_delete() (via
	 * igsc_sdb_cancel_timer()) may temporarily drop sdb_lock. During
	 * that window ANY concurrent, unrelated caller can mutate this
	 * bucket - including freeing the very mgrp/mh we were about to
	 * look at next, regardless of whether OUR OWN deletion emptied it.
	 * So after every single deletion we re-fetch from igsc_info->
	 * mgrp_sdb[i] (a stable anchor embedded in igsc_info, never freed)
	 * instead of trusting any previously observed mgrp or mh pointer.
	 */
	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		while (!clist_empty(&igsc_info->mgrp_sdb[i]))
		{
			mgrp = clist_entry(igsc_info->mgrp_sdb[i].next, igsc_mgrp_t, mgrp_hlist);

			if (clist_empty(&mgrp->mh_head))
			{
				/* Defensive: an empty group shouldn't normally exist,
				 * but if one does, unlink and free it directly - there
				 * is no host/timer to cancel for it.
				 */
				clist_delete(&mgrp->mgrp_hlist);
				MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
				IGSC_STATS_DECR(igsc_info, igmp_mcast_groups);
				continue;
			}

			mh = clist_entry(mgrp->mh_head.next, igsc_mh_t, mh_list);
			igsc_sdb_mh_delete(igsc_info, mh);
		}
	}

	OSL_UNLOCK(igsc_info->sdb_lock);

	return;
}

/*
 * IGSDB Listing Function
 */
int32
igsc_sdb_list(igsc_info_t *igsc_info, igs_cfg_sdb_list_t *list, uint32 size)
{
	clist_head_t *ptr1, *ptr2;
	igsc_mh_t *mh;
	igsc_mgrp_t *mgrp;
	int32 i, index = 0, if_name_size;

	if (igsc_info == NULL)
	{
		IGS_ERROR("Invalid IGSC handle passed\n");
		return (FAILURE);
	}

	if (list == NULL)
	{
		IGS_ERROR("Invalid buffer input\n");
		return (FAILURE);
	}

#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
	OSL_LOCK(igsc_info->sdb_lock);
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */
	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		for (ptr1 = igsc_info->mgrp_sdb[i].next;
		     ptr1 != &igsc_info->mgrp_sdb[i];
		     ptr1 = ptr1->next)
		{
			mgrp = clist_entry(ptr1, igsc_mgrp_t, mgrp_hlist);
			for (ptr2 = mgrp->mh_head.next;
			     ptr2 != &mgrp->mh_head; ptr2 = ptr2->next)
			{
				mh = clist_entry(ptr2, igsc_mh_t, mh_list);

				if ((uint32)((uint8 *)&list->sdb_entry[index + 1] -
				             (uint8 *)list) > size)
					goto done;

				list->sdb_entry[index].mgrp_ip = mgrp->mgrp_ip;
				list->sdb_entry[index].mh_ip = mh->mh_ip;
				if_name_size = sizeof(list->sdb_entry[index].if_name);
				strscpy(list->sdb_entry[index].if_name,
#ifdef BCM_NBUFF_WLMCAST_IPV6
						igsc_info->inst_id, if_name_size);
						// here, mh_ifp is not device, but it is STA, so
						// DEV_IFNAME wont' retrun device name
#else
						DEV_IFNAME(mh->mh_mi->mi_ifp), if_name_size);
#endif
				index++;
			}
		}
	}

done:
	list->num_entries = index;
#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
	OSL_UNLOCK(igsc_info->sdb_lock);
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */

	return (SUCCESS);
}

/*
 * Description: This function is called to delete the IGSDB
 *              an interface
 *
 * Input:       igsc_info - igsc info pointer
 *		ifp       - interface pointer
 *
 * Return:      SUCCESS or FAILURE
 */
int32
igsc_sdb_interface_del(igsc_info_t *igsc_info, void *ifp)
{
	uint32 i;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;
	clist_head_t *ptr1, *ptr2;

	if (igsc_info == NULL)
	{
		IGS_ERROR("Invalid IGSC handle passed\n");
		return (FAILURE);
	}

	if (ifp == NULL)
	{
		IGS_ERROR("Invalid interface input\n");
		return (FAILURE);
	}

	OSL_LOCK(igsc_info->sdb_lock);

	/*
	 * Delete all group entries matching interface. igsc_sdb_mh_delete()
	 * (via igsc_sdb_cancel_timer()) may temporarily drop sdb_lock, and
	 * during that window ANY concurrent, unrelated caller can free
	 * mgrp, the group tmp1 would have pointed to, or anything else -
	 * regardless of whether OUR OWN deletion emptied anything. There is
	 * no pointer computed before a deletion that remains safe to use
	 * after it. So on every single deletion, restart the entire scan
	 * from scratch, re-fetching from igsc_info->mgrp_sdb[] (a stable
	 * anchor embedded in igsc_info, never freed) rather than trusting
	 * any previously observed mgrp/mh/tmp1 pointer. This makes the scan
	 * up to O(matches^2) in the worst case, which is acceptable given
	 * interface deletion is not a hot path.
	 */
restart:
	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		for (ptr1 = igsc_info->mgrp_sdb[i].next;
		     ptr1 != &igsc_info->mgrp_sdb[i]; ptr1 = ptr1->next)
		{
			mgrp = clist_entry(ptr1, igsc_mgrp_t, mgrp_hlist);

			for (ptr2 = mgrp->mh_head.next; ptr2 != &mgrp->mh_head; ptr2 = ptr2->next)
			{
				mh = clist_entry(ptr2, igsc_mh_t, mh_list);

				if (mh->mh_mi->mi_ifp == ifp)
				{
					igsc_sdb_mh_delete(igsc_info, mh);
					goto restart;
				}
			}
		}
	}

	OSL_UNLOCK(igsc_info->sdb_lock);
#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
	igsc_sdb_interface_del_ipv6(igsc_info, ifp);
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */
	return (SUCCESS);
}
