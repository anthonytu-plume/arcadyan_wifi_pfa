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
 * $Id: igsc_sdb_ipv6.c 771177 2019-01-17 06:59:30Z $
 */
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <ethernet.h>
#include <bcmip.h>
#include <bcmipv6.h>
#include <osl.h>
#include <clist.h>
#if defined(linux)
#include <osl_linux.h>
#else /* defined(osl_xx) */
#error "Unsupported osl"
#endif /* defined(osl_xx) */
#include "emfc_export.h"
#include "igs_cfg.h"
#include "igsc_export.h"
#include "igsc.h"
#include "igsc_sdb.h"

static int32 _igsc_sdb_interface_del_ipv6(igsc_info_t *igsc_info, void *ifp);
#ifdef CMWIFI_WMF_IPV6
/* Forward declaration: igsc_sdb_mh_delete_ipv6() below calls this before
 * its definition further down the file.
 */
static void igsc_sdb_cancel_timer_ipv6(igsc_info_t *igsc_info, igsc_mh_t *mh);
#endif /* CMWIFI_WMF_IPV6 */
/*
 * Description: This function deletes the host entry of IGSDB. It also
 *				deletes the corresponding interfaces and group entries
 *				if this is the last member of the group.
 *
 * Input:		igsc_info - IGSL Common code global data handle
 *				mh		  - Pointer to Multicast host entry of IGSDB
 * return:		0 - when group is not deleted, only mh is delete
 *				1 - when group list is also deleted.
 */
static int
igsc_sdb_mh_delete_ipv6(igsc_info_t *igsc_info, igsc_mh_t *mh)
{
	int ret = 0;

	/* Delete the host entry list node FIRST while under lock, so no
	 * other thread can find mh in the list during any lock drop.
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
		 * mi_ref == 0 (a later igsc_sdb_member_add_ipv6() on this same
		 * interface would find it and trip ASSERT(mi->mi_ref > 0)),
		 * and left mh_mgrp permanently un-freed if this was its last
		 * host.
		 */
		if (emfc_mfdb_ipv6_membership_del(igsc_info->emf_handle,
				&(mh->mh_mgrp->mgrp_ipv6),
				mh->mh_mi->mi_ifp) != SUCCESS)
		{
			IGS_ERROR("Membership entry %p delete failed\n", mh->mh_mi->mi_ifp);
		}

		clist_delete(&mh->mh_mi->mi_list);
		MFREE(igsc_info->osh, mh->mh_mi, sizeof(igsc_mi_t));
	}

	IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_members);

	/* If the member being deleted is last node in the host list,
	 * delete the group entry also.
	 */
	if (clist_empty(&mh->mh_mgrp->mh_head))
	{
		IGS_IGSDB("Deleting group entry of %pI6c too\n", &(mh->mh_mgrp->mgrp_ipv6));

		clist_delete(&mh->mh_mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mh->mh_mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_groups);
		ret = 1;
	}

	/*
	 * Cancel and wait for mh's own timer LAST, only once mh_mi/mh_mgrp
	 * are fully done being referenced (mirrors igsc_sdb_mh_delete() in
	 * igsc_sdb.c - see that function's comment for why this ordering
	 * matters: igsc_sdb_cancel_timer_ipv6() briefly drops
	 * sdb_lock_ipv6, and doing this earlier would let a concurrent
	 * deletion of another host sharing this mh_mi/mh_mgrp free them
	 * during that window).
	 */
#ifdef CMWIFI_WMF_IPV6
	igsc_sdb_cancel_timer_ipv6(igsc_info, mh);
#endif /* CMWIFI_WMF_IPV6 */

	MFREE(igsc_info->osh, mh, sizeof(igsc_mh_t));

	return ret;
}

/*
 * Description: This function does the IGSDB lookup to locate a multicast
 *				group entry.
 *
 * Input:		mgrp_ip - Multicast group address of the entry.
 *
 * Return:		Returns NULL is no group entry is found. Otherwise
 *				returns pointer to the IGSDB group entry.
 */
static igsc_mgrp_t *
igsc_sdb_group_find_ipv6(igsc_info_t *igsc_info, struct ipv6_addr mgrp_ip)
{
	uint32 hash;
	igsc_mgrp_t *mgrp;
	clist_head_t *ptr;

	hash = IGSDB_MGRP_HASH_IPV6(mgrp_ip);

	for (ptr = igsc_info->mgrp_sdb_ipv6[hash].next;
			ptr != &igsc_info->mgrp_sdb_ipv6[hash]; ptr = ptr->next)
	{
		mgrp = clist_entry(ptr, igsc_mgrp_t, mgrp_hlist);

		/* Compare group address */
		if (ipv6_is_same(mgrp_ip, mgrp->mgrp_ipv6))
		{
			IGS_IGSDB("Multicast Group entry %pI6c\n", &(mgrp_ip));

			return (mgrp);
		}
	}

	return (NULL);
}

/*
 * Description: This fnction does the MFDB lookup to locate host entry
 *				of the specified group.
 *
 * Input:		igsc_info - IGMP Snooper instance handle.
 *				mgrp	  - Pointer to multicast group entry of IGSDB
 *				mh_ip	  - Member IP Address to find
 *				ifp		  - Pointer to the member interface.
 *
 * Return:		Returns pointer to host entry or NULL.
 */
static igsc_mh_t *
igsc_sdb_mh_entry_find_ipv6(igsc_info_t *igsc_info, igsc_mgrp_t *mgrp,
		struct ipv6_addr mh_ip, void *ifp)
{
	igsc_mh_t *mh;
	clist_head_t *ptr;

	for (ptr = mgrp->mh_head.next;
			ptr != &mgrp->mh_head; ptr = ptr->next)
	{
		mh = clist_entry(ptr, igsc_mh_t, mh_list);
		if (ipv6_is_same(mh_ip, mh->mh_ipv6) && (ifp == mh->mh_mi->mi_ifp))
		{
			return (mh);
		}
	}

	return (NULL);
}

static igsc_mi_t *
igsc_sdb_mi_entry_find_ipv6(igsc_info_t *igsc_info, igsc_mgrp_t *mgrp, void *ifp)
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

#ifdef CMWIFI_WMF_IPV6
#define MAX_MISS_MLDV2_REPORT_CNT	3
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
igsc_sdb_timer_ipv6(igsc_mh_t *mh)
{
	igsc_info_t *igsc_info;
	igs_osl_timer_t *t;

	/*
	 * Read igsc_info off mh directly (not via mh->mh_mgrp->igsc_info):
	 * mh_mgrp may already be freed by a concurrent igsc_sdb_mh_delete_ipv6()
	 * call for this same mh (which cancels the timer only after mh_mgrp
	 * is done being referenced), and this dereference happens before we
	 * can take any lock to check that. mh itself is always safe here:
	 * it stays allocated until its own timer is confirmed canceled.
	 */
	igsc_info = mh->mh_igsc_info;

	OSL_LOCK(igsc_info->sdb_lock_ipv6);

	/*
	 * igsc_sdb_cancel_timer_ipv6() sets mgrp_timer to NULL under
	 * sdb_lock_ipv6 before calling igs_osl_timer_del(). If we see NULL
	 * here it means a concurrent deletion has taken ownership of mh
	 * and of freeing this timer - return early without touching mh.
	 */
	if (mh->mgrp_timer == NULL) {
		OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
		return;
	}

	/*
	 * Capture the timer that just fired before mh->mgrp_timer is
	 * replaced or nulled below (mh itself may be freed by
	 * igsc_sdb_mh_delete_ipv6() in the branch below, which does not
	 * touch mh->mgrp_timer). igs_osl_timer() no longer frees this
	 * timer itself (see osl_linux.c) - we own it now, and free it
	 * explicitly below once sdb_lock_ipv6 is released.
	 */
	t = mh->mgrp_timer;

	if (mh->missed_report_cnt >= MAX_MISS_MLDV2_REPORT_CNT) {
		IGSC_STATS_IPV6_INCR(igsc_info, igmp_mem_timeouts);

		/* Timer expiry indicates that no report is seen from the
		 * member. First check the interface entry before deleting
		 * the host entry.
		 */
		mh->mgrp_timer = NULL;
		igsc_sdb_mh_delete_ipv6(igsc_info, mh);
	} else {
		if (mh->missed_report_cnt != 0) {
			igsc_mldv2_trigger_query(igsc_info);
		}
		mh->missed_report_cnt++;
		IGSC_STATS_IPV6_INCR(igsc_info, igmp_missed_report_to);

		mh->mgrp_timer = igs_osl_timer_init("MLDV2_GRP_MEM_INTV",
				(void (*)(void *))igsc_sdb_timer_ipv6, (void *)mh);

		igs_osl_timer_add(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);
	}

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

	/*
	 * Free the timer that just fired. Safe without del_timer()/
	 * BCM_TIMER_DELETE_SYNC(): we are executing inside this very
	 * timer's callback, so it is by definition no longer pending.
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
 * igsc_sdb_cancel_timer_ipv6 - safely cancel mh->mgrp_timer while
 * sdb_lock_ipv6 is held.
 *
 * The timer callback (igsc_sdb_timer_ipv6) also acquires sdb_lock_ipv6, so
 * we cannot call BCM_TIMER_DELETE_SYNC() (via igs_osl_timer_del()) while
 * holding it - doing so would deadlock if the callback is concurrently
 * blocked waiting for this same lock. Mirrors igsc_sdb_cancel_timer() in
 * igsc_sdb.c:
 *   1. Clears mh->mgrp_timer under sdb_lock_ipv6 so the callback, if
 *      already blocked waiting for the lock, will see NULL and bail out
 *      without touching mh.
 *   2. Drops sdb_lock_ipv6 and calls igs_osl_timer_del() to wait for any
 *      in-flight callback to complete.
 *   3. Re-acquires sdb_lock_ipv6 before returning.
 */
static void
igsc_sdb_cancel_timer_ipv6(igsc_info_t *igsc_info, igsc_mh_t *mh)
{
	igs_osl_timer_t *t = mh->mgrp_timer;

	if (t == NULL)
		return;

	mh->mgrp_timer = NULL;

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
	igs_osl_timer_del(t);
	OSL_LOCK(igsc_info->sdb_lock_ipv6);
}

#endif /* CMWIFI_WMF_IPV6 */

/*
 * Description: This function does the IGSDB lookup to locate a host
 *				entry of the specified multicast group.
 *
 * Input:		igsc_info - IGMP Snooper instance handle.
 *				mgrp_ip   - Multicast group IP address of the entry.
 *				mh_ip	  - Multicast host address.
 *				ifp		  - Pointer to the interface on which the member
 *							is present.
 *
 * Return:		Returns NULL is no host entry is found. Otherwise
 *				returns pointer to the IGSDB host entry.
 */
static igsc_mh_t *
igsc_sdb_member_find_ipv6(igsc_info_t *igsc_info, struct ipv6_addr mgrp_ip,
		struct ipv6_addr mh_ip, void *ifp)
{
	uint32 hash;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;

	hash = IGSDB_MGRP_HASH_IPV6(mgrp_ip);
	mgrp = igsc_sdb_group_find_ipv6(igsc_info, mgrp_ip);
	if (mgrp != NULL)
	{
		mh = igsc_sdb_mh_entry_find_ipv6(igsc_info, mgrp, mh_ip, ifp);
		if (mh != NULL)
		{
			IGS_IGSDB(" HOST ENTRY of %pI6c -- %pI6c found\n", &mgrp_ip, &mh_ip);
			return (mh);
		}
	}
	IGS_IGSDB(" HOST ENTRY of %pI6c -- %pI6c found\n", &mgrp_ip, &mh_ip);
	return (NULL);
}

/*
 * Description: This function is called by IGMP Snooper when it wants
 *				to add IGSDB entry or refresh the entry. This function
 *				is also called by the management application to add a
 *				static IGSDB entry.
 *
 *				If the IGSDB entry is not present, it allocates group
 *				entry, host entry, interface entry and links them
 *				together. Othewise it just updates the timer for the
 *				matched host entry.
 *
 * Input:		mgrp_ip - Multicast group IP address of the entry.
 *				mh_ip	- Multicast host address. When adding static
 *						  entry this parameter is zero.
 *				ifp		- Pointer to the interface on which the member
 *						  is present.
 *
 * Return:		SUCCESS or FAILURE
 */

int32
igsc_sdb_member_add_ipv6(igsc_info_t *igsc_info, void *ifp, struct ipv6_addr mgrp_ip,
		struct ipv6_addr mh_ip)
{
	igsc_mgrp_t *mgrp;
	int32 hash, ret;
	igsc_mh_t *mh;
	igsc_mi_t *mi;
	OSL_LOCK(igsc_info->sdb_lock_ipv6);

	mgrp = igsc_sdb_group_find_ipv6(igsc_info, mgrp_ip);

	if (mgrp != NULL)
	{
		IGS_IGSDB("Refreshing FDB entry for group %pI6c--- %pI6c", &mgrp_ip, &mh_ip);

		/* Avoid adding duplicate entries */
		mh = igsc_sdb_mh_entry_find_ipv6(igsc_info, mgrp, mh_ip, ifp);
		if (mh != NULL)
		{
			mh->missed_report_cnt = 0;
			IGS_IGSDB("Found the station and update the Timer Done!!!!!\n");
			OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
			return (SUCCESS);
		}
	}

	/* Limit the total number of members to prevent OOM by IGMP Snooping Database attack */
	if (igsc_info->stats_ipv6.igmp_mcast_members >= IGSDB_MAX_MCAST_MEMBERS)
	{
		IGS_IGSDB("Exceeded maximum IGSDB members: "
				"current(IPv6:%u) >= Max(%d)\n",
				igsc_info->stats_ipv6.igmp_mcast_members,
				IGSDB_MAX_MCAST_MEMBERS);
		goto sdb_add_exit0;
	}

	if (mgrp == NULL)
	{
		mgrp = MALLOC(igsc_info->osh, sizeof(igsc_mgrp_t));
		if (mgrp == NULL)
		{
			IGS_ERROR("Failed to alloc size %d for IGSDB group entry\n",
					(int)sizeof(igsc_mgrp_t));
			goto sdb_add_exit0;
		}

		memcpy(&mgrp->mgrp_ipv6, &mgrp_ip, sizeof(struct ipv6_addr));
		clist_init_head(&mgrp->mh_head);
		clist_init_head(&mgrp->mi_head);
		mgrp->igsc_info = igsc_info;

		IGS_IGSDB("Adding group entry %pI6c\n", &mgrp_ip);

		/* Add the group entry to hash table */
		hash = IGSDB_MGRP_HASH_IPV6(mgrp_ip);
		clist_add_head(&igsc_info->mgrp_sdb_ipv6[hash], &mgrp->mgrp_hlist);

		IGSC_STATS_IPV6_INCR(igsc_info, igmp_mcast_groups);
	}

	/* Allocate and initialize multicast host entry */
	mh = MALLOC(igsc_info->osh, sizeof(igsc_mh_t));
	if (mh == NULL)
	{
		IGS_ERROR("Failed to allocated memory size %d for IGSDB host entry\n",
				(int)sizeof(igsc_mh_t));
		goto sdb_add_exit1;
	}

	/* Initialize the host entry */
	memcpy(&mh->mh_ipv6, &mh_ip, sizeof(struct ipv6_addr));
	mh->mh_mgrp = mgrp;
	/* Set once, never changed - see igsc_sdb.h for why
	 * igsc_sdb_timer_ipv6() must reach igsc_info this way rather than
	 * via mh->mh_mgrp.
	 */
	mh->mh_igsc_info = igsc_info;
	mh->missed_report_cnt = 0;

	IGS_IGSDB("Adding host entry %pI6c\n", &mh_ip);

	IGSC_STATS_IPV6_INCR(igsc_info, igmp_mcast_members);

#ifdef CMWIFI_WMF_IPV6
	/* Set the group interval timer */
	mh->mgrp_timer = igs_osl_timer_init("MLDV2_GRP_MEM_INTV",
	                                (void (*)(void *))igsc_sdb_timer_ipv6,
	                                (void *)mh);
	if (mh->mgrp_timer == NULL) {
		IGS_ERROR("Failed to allocate memory size %zu for IGSDB timer\n",
			sizeof(igs_osl_timer_t));
		goto sdb_add_exit2;
	}

	igs_osl_timer_add(mh->mgrp_timer, igsc_info->grp_mem_intv, FALSE);

#endif /* CMWIFI_WMF_IPV6 */
	IGS_IGSDB("Added timer fo this SCB done!\n");
	/* Add the host entry to the group */
	clist_add_head(&mgrp->mh_head, &mh->mh_list);

	/* Avoid adding duplicate interface list entries */
	mi = igsc_sdb_mi_entry_find_ipv6(igsc_info, mgrp, ifp);
	if (mi != NULL)
	{
		/* Link the interface list entry */
		mh->mh_mi = mi;

		/* Increment ref count indicating a new reference from
		 * host entry.
		 */
		ASSERT(mi->mi_ref > 0);
		mi->mi_ref++;
		OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
		return (SUCCESS);
	}
	ret = emfc_mfdb_ipv6_membership_add(igsc_info->emf_handle, &mgrp->mgrp_ipv6, ifp);
	if (ret != SUCCESS)
	{
		IGS_ERROR("Failed to add MFDB entry for %p\n", ifp);
		goto sdb_add_exit3;
	}

	/* Allocate and initialize multicast interface entry */
	mi = MALLOC(igsc_info->osh, sizeof(igsc_mi_t));
	if (mi == NULL)
	{
		IGS_ERROR("Failed to allocated memory size %d for interface entry\n",
				(int)sizeof(igsc_mi_t));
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

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

	return (SUCCESS);

sdb_add_exit4:
	emfc_mfdb_ipv6_membership_del(igsc_info->emf_handle, (void *)&(mgrp->mgrp_ipv6), ifp);
sdb_add_exit3:
	clist_delete(&mh->mh_list);

	/*
	 * Check + free the group (if this was its last host) BEFORE
	 * calling igsc_sdb_cancel_timer_ipv6() below, which temporarily
	 * drops sdb_lock_ipv6. Checking mgrp->mh_head only after that drop
	 * would race against a concurrent thread independently freeing
	 * mgrp during the window. mgrp is set to NULL so the
	 * sdb_add_exit1 check below (reached via fallthrough from here)
	 * does not re-examine/double-free it.
	 */
	if (clist_empty(&mgrp->mh_head))
	{
		clist_delete(&mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_groups);
		mgrp = NULL;
	}

#ifdef CMWIFI_WMF_IPV6
	igsc_sdb_cancel_timer_ipv6(igsc_info, mh);
sdb_add_exit2:
#endif /* CMWIFI_WMF_IPV6 */
	MFREE(igsc_info->osh, mh, sizeof(igsc_mh_t));
sdb_add_exit1:
	/*
	 * Re-look-up mgrp by key rather than trust the local pointer: the
	 * igsc_sdb_cancel_timer_ipv6() call above may have dropped
	 * sdb_lock_ipv6, during which a concurrent, independent deletion of
	 * this group's other hosts could have freed mgrp even though our own
	 * check above (taken before the drop) found it non-empty. A
	 * key-based lookup is immune to that - it simply won't find mgrp if
	 * it is already gone.
	 */
	mgrp = igsc_sdb_group_find_ipv6(igsc_info, mgrp_ip);
	if (mgrp != NULL && clist_empty(&mgrp->mh_head))
	{
		clist_delete(&mgrp->mgrp_hlist);
		MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
		IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_groups);
	}
sdb_add_exit0:
	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
	return (FAILURE);
}

/*
 * Description: This function is called by the IGMP snooper layer
 *				to delete the IGSDB host entry. It deletes the group
 *				entry also if the host entry is last in the group.
 *
 * Input:		Same as above function.
 *
 * Return:		SUCCESS or FAILURE
 */
int32
igsc_sdb_member_del_ipv6(igsc_info_t *igsc_info, void *ifp, struct ipv6_addr mgrp_ip,
		struct ipv6_addr mh_ip)
{
	int32 ret = FAILURE;
	igsc_mh_t *mh;
	OSL_LOCK(igsc_info->sdb_lock_ipv6);
	mh = igsc_sdb_member_find_ipv6(igsc_info, mgrp_ip, mh_ip, ifp);
	if (mh != NULL) {
		/* igsc_sdb_mh_delete_ipv6() now cancels mh's timer itself,
		 * at the correct point (after mh is unlinked, and after
		 * mh_mi/mh_mgrp are done being referenced).
		 */
		igsc_sdb_mh_delete_ipv6(igsc_info, mh);
		IGS_IGSDB("Deleteing host entry %pI6c\n", &mh_ip);
		ret = SUCCESS;
	}
	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
	return ret;
}

int32 igsc_sdb_clear_group_ipv6(igsc_info_t *igsc_info, struct ipv6_addr *grp)
{
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;
	int32 ret;

	OSL_LOCK(igsc_info->sdb_lock_ipv6);

	mgrp = igsc_sdb_group_find_ipv6(igsc_info, *grp);
	if (mgrp != NULL)
	{
		/*
		 * igsc_sdb_mh_delete_ipv6() (via igsc_sdb_cancel_timer_ipv6())
		 * temporarily drops sdb_lock_ipv6, and it can also delete and
		 * free mgrp itself as a side effect of removing its last host.
		 * Re-fetch mgrp by key after every deletion rather than trust
		 * the pointer above, and keep pulling the current first host
		 * off the stable mgrp->mh_head anchor instead of a cached
		 * iterator - the same pattern igsc_sdb_clear_ipv6() uses for a
		 * full-table clear. This also fixes the previous version of
		 * this function never canceling mh->mgrp_timer before freeing
		 * mh: igsc_sdb_mh_delete_ipv6() now owns that.
		 */
		while (mgrp != NULL && !clist_empty(&mgrp->mh_head))
		{
			mh = clist_entry(mgrp->mh_head.next, igsc_mh_t, mh_list);
			IGS_IGSDB("%s:%d  clear STA entry.. \r\n", __FUNCTION__, __LINE__);
			igsc_sdb_mh_delete_ipv6(igsc_info, mh);
			mgrp = igsc_sdb_group_find_ipv6(igsc_info, *grp);
		}

		/*
		 * Defensive: an empty group shouldn't normally still be linked
		 * here, since igsc_sdb_mh_delete_ipv6() deletes an emptied
		 * group itself, but if one is, clean it up directly - there is
		 * no host/timer left to cancel for it.
		 */
		if (mgrp != NULL && clist_empty(&mgrp->mh_head))
		{
			clist_delete(&mgrp->mgrp_hlist);
			MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
			IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_groups);
		}

		ret = SUCCESS;
	}
	else
	{
		ret = FAILURE;
	}

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

	return (ret);
}

/*
 * Description: This function clears the group interval timers and
 *				deletes the group, host and interface entries of the
 *				IGSDB.
 *
 * A full clear (no ifp filtering) doesn't need
 * _igsc_sdb_interface_del_ipv6()'s O(N^2) restart-from-scratch scan -
 * that restart exists to safely re-locate matches after a filtered
 * delete may have invalidated cached list pointers, but with no filter
 * every entry is going to be deleted anyway, so it's safe (and O(N)) to
 * just keep taking whatever is currently first from the stable
 * igsc_info->mgrp_sdb_ipv6[]/mgrp->mh_head anchors.
 */
void igsc_sdb_clear_ipv6(igsc_info_t *igsc_info)
{
	uint32 i;
	igsc_mgrp_t *mgrp;
	igsc_mh_t *mh;

	OSL_LOCK(igsc_info->sdb_lock_ipv6);

	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		while (!clist_empty(&igsc_info->mgrp_sdb_ipv6[i]))
		{
			mgrp = clist_entry(igsc_info->mgrp_sdb_ipv6[i].next, igsc_mgrp_t,
				mgrp_hlist);

			if (clist_empty(&mgrp->mh_head))
			{
				/* Defensive: an empty group shouldn't normally exist,
				 * but if one does, unlink and free it directly - there
				 * is no host/timer to cancel for it.
				 */
				clist_delete(&mgrp->mgrp_hlist);
				MFREE(igsc_info->osh, mgrp, sizeof(igsc_mgrp_t));
				IGSC_STATS_IPV6_DECR(igsc_info, igmp_mcast_groups);
				continue;
			}

			mh = clist_entry(mgrp->mh_head.next, igsc_mh_t, mh_list);
			igsc_sdb_mh_delete_ipv6(igsc_info, mh);
		}
	}

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);
}

/*
 * IGSDB Listing Function
 */
int32
igsc_sdb_list_ipv6(igsc_info_t *igsc_info, igs_cfg_sdb_list_t *list, uint32 size)
{
	clist_head_t *ptr1, *ptr2;
	igsc_mh_t *mh;
	igsc_mgrp_t *mgrp;
	int32 i, index = 0;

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

	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		for (ptr1 = igsc_info->mgrp_sdb_ipv6[i].next;
				ptr1 != &igsc_info->mgrp_sdb_ipv6[i];
				ptr1 = ptr1->next)
		{
			mgrp = clist_entry(ptr1, igsc_mgrp_t, mgrp_hlist);
			for (ptr2 = mgrp->mh_head.next;
					ptr2 != &mgrp->mh_head; ptr2 = ptr2->next)
			{
				mh = clist_entry(ptr2, igsc_mh_t, mh_list);
				if (((uint8 *)&list->sdb_entry[index + 1] - (uint8 *)list) > size)
				{
					goto done;
				}
				memcpy(&list->sdb_entry[index].mgrp_ipv6, &mgrp->mgrp_ipv6,
						sizeof(struct ipv6_addr));
				memcpy(&list->sdb_entry[index].mh_ipv6, &mh->mh_ipv6,
						sizeof(struct ipv6_addr));
				index++;
			}
		}
	}

done:
	list->num_entries = index;

	return (SUCCESS);
}

int32
igsc_sdb_interface_del_ipv6(igsc_info_t *igsc_info, void *ifp)
{
	if (ifp == NULL)
	{
		IGS_ERROR("Invalid ifp passed in\n");
		return (FAILURE);
	}
	return _igsc_sdb_interface_del_ipv6(igsc_info, ifp);
}

/* * Description: This function is called to delete the IGSDB
 *				an interface
 *
 * Input:		igsc_info - igsc info pointer
 *		ifp		  - interface pointer
 *
 * Return:		SUCCESS or FAILURE
 */
static int32
_igsc_sdb_interface_del_ipv6(igsc_info_t *igsc_info, void *ifp)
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

	OSL_LOCK(igsc_info->sdb_lock_ipv6);

	/*
	 * igsc_sdb_mh_delete_ipv6() (via igsc_sdb_cancel_timer_ipv6())
	 * temporarily drops sdb_lock_ipv6, during which ANY concurrent,
	 * unrelated caller can free tmp1, tmp2, mgrp or anything else -
	 * regardless of whether OUR OWN deletion emptied anything. So on
	 * every single deletion, restart the entire scan from scratch,
	 * re-fetching from igsc_info->mgrp_sdb_ipv6[] (a stable anchor
	 * embedded in igsc_info, never freed) rather than trusting any
	 * previously observed mgrp/mh/tmp1/tmp2 pointer.
	 */
restart:
	for (i = 0; i < IGSDB_HASHT_SIZE; i++)
	{
		for (ptr1 = igsc_info->mgrp_sdb_ipv6[i].next;
				ptr1 != &igsc_info->mgrp_sdb_ipv6[i]; ptr1 = ptr1->next)
		{
			mgrp = clist_entry(ptr1, igsc_mgrp_t, mgrp_hlist);

			for (ptr2 = mgrp->mh_head.next; ptr2 != &mgrp->mh_head; ptr2 = ptr2->next)
			{
				mh = clist_entry(ptr2, igsc_mh_t, mh_list);

				if (ifp && mh->mh_mi->mi_ifp != ifp) continue;

				igsc_sdb_mh_delete_ipv6(igsc_info, mh);
				goto restart;
			}

		}
	}

	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

	return (SUCCESS);
}
