/*
 * IGMP Snooping Layer: IGMP Snooping module runs at layer 2. IGMP
 * Snooping layer uses the multicast information in the IGMP messages
 * exchanged between the participating hosts and multicast routers to
 * update the multicast forwarding database. This file contains the
 * common code routines of IGS module.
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
 * $Id: igsc.c 879478 2026-09-23 19:03:25Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmendian.h>
#include <bcmip.h>
#ifdef CMWIFI_WMF_IPV6
#include <bcmipv6.h>
#include <bcmutils.h>
#endif /* CMWIFI_WMF_IPV6 */
#include <osl.h>
#include <bcmnvram.h>
#include <clist.h>
#if defined(linux)
#include <osl_linux.h>
#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
#include <igs_linux.h>
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */
#else /* !defined(linux) */
#error "Unsupported osl"
#endif /* defined(linux) */
#include "igs_cfg.h"
#include "emfc_export.h"
#include "igs_export.h"
#include "igsc_export.h"
#include "igsc.h"
#include "igsc_sdb.h"

void igsc_rtlist_timer(igsc_rtlist_t *rtlist_ptr);
int32 igsc_rtlist_add(igsc_info_t *igsc_info, void *ifp, uint32 mr_ip);
void igsc_mldv2_state(igsc_info_t *igsc_info);
void igsc_mldv2_trigger_query(igsc_info_t *igsc_info);
void igsc_cfg_request_process(igsc_info_t *igsc_info, igs_cfg_request_t *cfg);
void *igsc_init(int8 *inst_id, void *igs_info, osl_t *osh, igsc_wrapper_t *wrapper);
void igsc_exit(igsc_info_t *igsc_info);
int32 igsc_interface_rtport_del(igsc_info_t *igsc_info, void *ifp);

#define IGSDB_MAX_RTLIST_ENTRIES 128

static mc_grp_spl_t mc_addr_rsvd[] =
{
	{ 0xe0000001, 0xffffffff },		/* All hosts */
	{ 0xe0000002, 0xffffffff },		/* All routers */
	{ 0xe0000004, 0xffffffff },		/* DVMRP routers */
	{ 0xe0000005, 0xffffffff },		/* OSPF1 routers */
	{ 0xe0000006, 0xffffffff },		/* OSPF2 routers */
	{ 0xe0000009, 0xffffffff },		/* RIP v2 routers */
	{ 0xe000000d, 0xffffffff },		/* PIMd routers */
	{ 0xe0000010, 0xffffffff },		/* IGMP v3 routers */
	{ 0xe00000fb, 0xffffffff },		/* Reserved */
	{ 0xe00000fc, 0xffffffff },		/* LLMNR address */
	{ 0xe00000fd, 0xffffffff },		/* Teredo tunneling client discovery */
	{ 0xe000ff87, 0xffffffff },		/* Reserved */
	{ 0xeffffffa, 0xffffffff },		/* UPnP */
};

static bool
igsc_is_reserved(uint32 addr)
{
	int32 i;

	for (i = 0; i < sizeof(mc_addr_rsvd)/sizeof(mc_grp_spl_t); i++)
	{
		if ((addr & mc_addr_rsvd[i].mask) ==
		    (mc_addr_rsvd[i].addr & mc_addr_rsvd[i].mask))
		{
			return (TRUE);
		}
	}

	return (FALSE);
}

/*
 * Description: This function is called if the snooper doesn't receive
 *              membership query from a router for timeout interval.
 *              It deletes the router port entry from the list. If this
 *              is the last router on the interface then the EMF router
 *              port entry is also deleted.
 *
 * Input:       rtlist_ptr - Multicast router interface/port entry
 */
void
igsc_rtlist_timer(igsc_rtlist_t *rtlist_ptr)
{
	clist_head_t *ptr;
	igsc_rtlist_t *rtl_ptr;
	bool mr_port_found = FALSE;
	igsc_info_t *igsc_info;
	igs_osl_timer_t *t;

	igsc_info = rtlist_ptr->igsc_info;

	OSL_LOCK(igsc_info->rtlist_lock);

	/*
	 * igsc_rtlist_cancel_timer() sets rtlist_timer to NULL under
	 * rtlist_lock before calling igs_osl_timer_del(). If we see NULL
	 * here it means a concurrent deletion has taken ownership of
	 * rtlist_ptr and of freeing this timer - return early without
	 * touching rtlist_ptr or t.
	 */
	if (rtlist_ptr->rtlist_timer == NULL) {
		OSL_UNLOCK(igsc_info->rtlist_lock);
		return;
	}

	/*
	 * A concurrent igsc_rtlist_add() saw this entry and requested a
	 * refresh while we were blocked acquiring rtlist_lock above.
	 * igs_osl_timer_update() cannot itself re-arm a timer whose callback
	 * is actually in flight (t->set already reads FALSE by the time
	 * it's called, so it silently no-ops instead of racing us) - so
	 * honor the request here instead, using the same
	 * igs_osl_timer_add()-from-within-fn() self-rearm pattern
	 * igsc_sdb_timer() already uses for its own retries. Without this,
	 * the refresh request would be silently dropped and this legitimate,
	 * just-queried router port would be deleted below anyway.
	 */
	if (rtlist_ptr->renewed) {
		rtlist_ptr->renewed = FALSE;
		igs_osl_timer_add(rtlist_ptr->rtlist_timer, igsc_info->query_intv, FALSE);
		OSL_UNLOCK(igsc_info->rtlist_lock);
		return;
	}

	/*
	 * Belt-and-suspenders: if rtlist_timer->set somehow reads TRUE here
	 * despite the above (e.g. some future caller re-arms it via a path
	 * other than the renewed flag), don't delete rtlist_ptr - its expiry
	 * has been legitimately pushed back. Matches the guard originally
	 * added upstream in r877592.
	 */
	if (rtlist_ptr->rtlist_timer->set) {
		OSL_UNLOCK(igsc_info->rtlist_lock);
		return;
	}

	/*
	 * Capture the timer that just fired. igs_osl_timer() no longer
	 * frees non-periodic timers itself (see osl_linux.c) - we own it
	 * now, and free it below once rtlist_lock is released.
	 */
	t = rtlist_ptr->rtlist_timer;

	/* Delete the expired router port entry */
	clist_delete(&rtlist_ptr->list);

	/* Check if there are more routers on this port/interface */
	for (ptr = igsc_info->rtlist_head.next;
	     ptr != &igsc_info->rtlist_head; ptr = ptr->next)
	{
		rtl_ptr = clist_entry(ptr, igsc_rtlist_t, list);
		if (rtl_ptr->ifp == rtlist_ptr->ifp)
		{
			mr_port_found = TRUE;
			break;
		}
	}

	/* Last multicast router on this port/interface */
	if (!mr_port_found)
	{
		IGS_DEBUG("Delete the router port %p in the EMF\n",
		          rtlist_ptr->ifp);
		emfc_rtport_del(igsc_info->emf_handle, rtlist_ptr->ifp);
	}

	OSL_UNLOCK(igsc_info->rtlist_lock);
	MFREE(igsc_info->osh, rtlist_ptr, sizeof(igsc_rtlist_t));

	/*
	 * Free the timer that just fired. igs_osl_timer() no longer frees
	 * non-periodic timers itself (see osl_linux.c) - we own it now.
	 * Safe without del_timer()/BCM_TIMER_DELETE_SYNC(): we are
	 * executing inside this very timer's callback.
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
 * igsc_rtlist_cancel_timer - safely cancel rtl_ptr->rtlist_timer while
 * rtlist_lock is held.
 * The caller MUST hold rtlist_lock.
 *
 * The timer callback (igsc_rtlist_timer) also acquires rtlist_lock, so we
 * cannot call BCM_TIMER_DELETE_SYNC() (via igs_osl_timer_del()) while
 * holding it - doing so would deadlock if the callback is concurrently
 * blocked waiting for this same lock. Mirrors igsc_sdb_cancel_timer() in
 * igsc_sdb.c:
 *   1. Clears rtl_ptr->rtlist_timer under rtlist_lock so the callback, if
 *      already blocked waiting for the lock, will see NULL and bail out
 *      without touching rtl_ptr.
 *   2. Drops rtlist_lock and calls igs_osl_timer_del() to wait for any
 *      in-flight callback to complete.
 *   3. Re-acquires rtlist_lock before returning.
 */
static void
igsc_rtlist_cancel_timer(igsc_info_t *igsc_info, igsc_rtlist_t *rtl_ptr)
{
	igs_osl_timer_t *t = rtl_ptr->rtlist_timer;

	if (t == NULL)
		return;

	rtl_ptr->rtlist_timer = NULL;

	OSL_UNLOCK(igsc_info->rtlist_lock);
	igs_osl_timer_del(t);
	OSL_LOCK(igsc_info->rtlist_lock);
}

/*
 * Description: This function is called to find the entry in the router
 *              port list given the IP Address and the interface pointer.
 * The caller MUST hold rtlist_lock.
 *
 * Input:       igsc_info - IGSC Global Instance handle
 *              ifp       - Interface pointer
 *              mr_ip     - IP address of the router
 *
 * Return:      Pointer to the entry found or NULL otherwise
 */
static inline igsc_rtlist_t *
igsc_rtlist_find(igsc_info_t *igsc_info, void *ifp, uint32 mr_ip)
{
	clist_head_t *ptr;
	igsc_rtlist_t *rtl_ptr;

	for (ptr = igsc_info->rtlist_head.next;
	     ptr != &igsc_info->rtlist_head; ptr = ptr->next)
	{
		rtl_ptr = clist_entry(ptr, igsc_rtlist_t, list);

		if ((rtl_ptr->ifp == ifp) && (rtl_ptr->mr_ip == mr_ip))
		{
			IGS_DEBUG("Router port entry %x %p found\n",
			          mr_ip, ifp);
			return (rtl_ptr);
		}
	}

	return (NULL);
}

/*
 * Description: This function is called when the snooper receives IGMP
 *              membership query on one of the ports. It adds an entry
 *              to the multicast router port list. Each entry of the
 *              list contains the IP address of the multicast router
 *              and the interface/port on which it is present. It calls
 *              the EMF function to add a router port entry to the list
 *              maintained by EMF.
 *
 * Input:       igsc_info - IGSC Global Instance handle
 *              ifp       - Interface pointer
 *              mr_ip     - IP address of the router
 *
 * Return:      SUCCESS/FAILURE
 */
int32
igsc_rtlist_add(igsc_info_t *igsc_info, void *ifp, uint32 mr_ip)
{
	igsc_rtlist_t *rtlist_ptr;
	clist_head_t *ptr;
	uint32 count = 0;

	OSL_LOCK(igsc_info->rtlist_lock);

	/*
	 * If the router port list entry exists already then refresh the
	 * timer for this entry. The lookup and the timer refresh must
	 * happen under one continuous rtlist_lock hold: releasing it in
	 * between (as igsc_rtlist_find() used to do internally) would let a
	 * concurrent igsc_rtlist_timer() firing (or an explicit
	 * igsc_rtlist_clear()/igsc_interface_rtport_del()) free the entry
	 * before this function got a chance to touch it. igsc_rtlist_find()
	 * no longer locks internally - the caller (here) now owns that.
	 */
	if ((rtlist_ptr = igsc_rtlist_find(igsc_info, ifp, mr_ip)) != NULL)
	{
		/*
		 * Record that a fresh query was seen for this entry
		 * unconditionally, regardless of whether igs_osl_timer_update()
		 * below actually succeeds: if rtlist_ptr's timer happens to be
		 * mid-fire right now (igsc_rtlist_timer() blocked on
		 * rtlist_lock, about to run), igs_osl_timer_update() silently
		 * does nothing (t->set already reads FALSE), and without this
		 * flag igsc_rtlist_timer() would have no way to know a refresh
		 * was requested and would unconditionally delete rtlist_ptr.
		 */
		rtlist_ptr->renewed = TRUE;
		igs_osl_timer_update(rtlist_ptr->rtlist_timer, igsc_info->query_intv, FALSE);
		IGS_DEBUG("Duplicate router port entry %x %p\n", mr_ip, ifp);
		OSL_UNLOCK(igsc_info->rtlist_lock);
		return (FAILURE);
	}

	for (ptr = igsc_info->rtlist_head.next;
	     ptr != &igsc_info->rtlist_head; ptr = ptr->next) {
		if (++count >= IGSDB_MAX_RTLIST_ENTRIES) {
			IGS_ERROR("Router port list limit reached, dropping %x\n", mr_ip);
			OSL_UNLOCK(igsc_info->rtlist_lock);
			return (FAILURE);
		}
	}

	/* Allocate and intialize the entry */
	rtlist_ptr = MALLOC(igsc_info->osh, sizeof(igsc_rtlist_t));
	if (rtlist_ptr == NULL)
	{
		OSL_UNLOCK(igsc_info->rtlist_lock);
		IGS_ERROR("Failed to allocate memory size %zu for rtport list\n",
		          sizeof(igsc_rtlist_t));
		return (FAILURE);
	}

	rtlist_ptr->ifp = ifp;
	rtlist_ptr->mr_ip = mr_ip;
	rtlist_ptr->igsc_info = igsc_info;
	rtlist_ptr->renewed = FALSE;

	/* Add the entry to the EMF router port list */
	if (emfc_rtport_add(igsc_info->emf_handle, ifp) != SUCCESS)
	{
		OSL_UNLOCK(igsc_info->rtlist_lock);
		MFREE(igsc_info->osh, rtlist_ptr, sizeof(igsc_rtlist_t));
		IGS_ERROR("Failed to add EMF rtport entry for %p\n", ifp);
		return (FAILURE);
	}

	/* Add timer to delete the entry on igmp query timeout */
	rtlist_ptr->rtlist_timer = igs_osl_timer_init("MR_PORT_LIST_TIMER",
	                                          (void (*)(void *))igsc_rtlist_timer,
	                                          (void *)rtlist_ptr);

	if (rtlist_ptr->rtlist_timer == NULL)
	{
		OSL_UNLOCK(igsc_info->rtlist_lock);
		emfc_rtport_del(igsc_info->emf_handle, ifp);
		MFREE(igsc_info->osh, rtlist_ptr, sizeof(igsc_rtlist_t));
		IGS_ERROR("Failed to allocate memory size %zu for timer\n",
			sizeof(igs_osl_timer_t));
		return (FAILURE);
	}

	igs_osl_timer_add(rtlist_ptr->rtlist_timer, igsc_info->query_intv, FALSE);

	/* Add the entry to IGS router port list */
	clist_add_head(&igsc_info->rtlist_head, &rtlist_ptr->list);

	OSL_UNLOCK(igsc_info->rtlist_lock);

	return (SUCCESS);
}

/*
 * Description: This function is called to clear the IGSC router port list.
 *              It also call the API to delete the corresponding EMF router
 *              port entry.
 *
 * Input:       igsc_info - IGSC Global Instance handle
 */
static void
igsc_rtlist_clear(igsc_info_t *igsc_info)
{
	igsc_rtlist_t *rtl_ptr;

	OSL_LOCK(igsc_info->rtlist_lock);

	/*
	 * igsc_rtlist_cancel_timer() temporarily drops rtlist_lock. Unlink
	 * rtl_ptr from the list BEFORE calling it, so a concurrent thread
	 * cannot find and double-free it during that window. Re-fetch from
	 * igsc_info->rtlist_head (a stable anchor embedded in igsc_info,
	 * never freed) every iteration instead of caching a "next" pointer
	 * across the drop - a concurrent deletion of that cached entry
	 * would otherwise leave it dangling.
	 */
	while (!clist_empty(&igsc_info->rtlist_head))
	{
		rtl_ptr = clist_entry(igsc_info->rtlist_head.next, igsc_rtlist_t, list);
		clist_delete(&rtl_ptr->list);
		igsc_rtlist_cancel_timer(igsc_info, rtl_ptr);
		emfc_rtport_del(igsc_info->emf_handle, rtl_ptr->ifp);
		MFREE(igsc_info->osh, rtl_ptr, sizeof(igsc_rtlist_t));
	}

	OSL_UNLOCK(igsc_info->rtlist_lock);

	return;
}

/* Add Joining Member or Update joined member */
static int32 igsc_update_join_member(igsc_info_t *igsc_info, void *ifp, uint32 dest_ip,
	uint32 mcast_ip, uint32 mh_ip)
{
	int32 ret = FAILURE;

	if (igsc_is_reserved(mcast_ip)) {
		IGSC_STATS_INCR(igsc_info, igmp_not_handled);
		IGS_DEBUG("Reserved multicast address %x frame\n",
		          mcast_ip);
		return EMF_FLOOD;
	}
	/* When a host membership report is received add/refresh the entry for the host. */
	IGS_DEBUG("Join mcast_addr=%x\n", mcast_ip);
	IGSC_STATS_INCR(igsc_info, igmp_v2reports);

	ret = igsc_sdb_member_add(igsc_info, ifp, mcast_ip, mh_ip);
	return ((ret == SUCCESS) ? EMF_FORWARD : EMF_FLOOD);
}

/* Remove leave members */
static int32
igsc_update_leave_member(igsc_info_t *igsc_info, void *ifp,
	uint32 mcast_ip, uint32 mh_ip)
{
	int32 ret = FAILURE;

	IGSC_STATS_INCR(igsc_info, igmp_leaves);
	IGS_DEBUG("Leave mcast_addr=%x\n", mcast_ip);

	ret = igsc_sdb_member_del(igsc_info, ifp, mcast_ip, mh_ip);

	if (ret != SUCCESS) {
		IGS_WARN("Deleting unknown member with grp %x host %x if %p",
				mcast_ip, mh_ip, ifp);
	}
	return ((ret == SUCCESS) ? EMF_FORWARD : EMF_FLOOD);
}

#ifdef CMWIFI_WMF_IPV6
/* specific function for CMWIFI to handle MLD frames */
static int32
igsc_mld_input(emfc_snooper_t *s, void *ifp, uint8 *iph, uint8 *mldh, bool from_rp)
{
	int32 ret = FAILURE;
	igsc_info_t *igsc_info;
	mldv2_report_t *mldv2h;
	mldv2_group_t  *mldv2g;
	uint16 grp_num;
	uint32 offset;
	struct ipv6_addr mgrp_ip;
	struct ipv6_hdr *hdr = (struct ipv6_hdr *)iph;

	igsc_info = IGSC_INFO(s);

	if (from_rp) {
		IGS_DEBUG("Ignoring MLD frame from router port\n");
		IGSC_STATS_IPV6_INCR(igsc_info, igmp_not_handled);
		return (EMF_FLOOD);
	}

	switch (*mldh) {
		case MLDV2_REPORT_TYPE:
			mldv2h = (mldv2_report_t*) mldh;
			mldv2g = (mldv2_group_t*)(mldv2h+1);

			IGS_DEBUG("group_num=%d\n", ntoh16(*(uint16 *)&mldv2h->group_num));

			for (grp_num = 0; grp_num < ntoh16(*(uint16 *)&mldv2h->group_num);
				grp_num++) {
				uint16 src_num;

				src_num = ntoh16(*(uint16 *)&mldv2g->src_num);
				memcpy(&mgrp_ip, &mldv2g->mcast_addr, sizeof(mgrp_ip));

				switch (mldv2g->type) {
					case IGMPV3_MODE_IS_EXCLUDE:
					case IGMPV3_BLOCK_OLD_SOURCES:
					case IGMPV3_CHANGE_TO_EXCLUDE:
						if (!BCM_IN6_MULTICAST(mgrp_ip.addr)) {
						IGS_ERROR("ignore EXCLUDE non-multicast %x\n",
								*(uint *)&mgrp_ip);
							break;
						}

						if (src_num == 0)
							ret = igsc_sdb_member_add_ipv6(igsc_info,
								ifp, mgrp_ip, hdr->saddr);
						else
							ret = igsc_sdb_member_del_ipv6(igsc_info,
								ifp, mgrp_ip, hdr->saddr);
						break;

					case IGMPV3_CHANGE_TO_INCLUDE:
					case IGMPV3_MODE_IS_INCLUDE:
					/* Treat ALLOW_NEW_SOURCE as leave when src_num=0 */
					case IGMPV3_ALLOW_NEW_SOURCES:
						if (!BCM_IN6_MULTICAST(mgrp_ip.addr)) {
						IGS_ERROR("ignore INCLUDE non-multicast %x\n",
								*(uint *)&mgrp_ip);
							break;
						}

						if (src_num == 0)
							ret = igsc_sdb_member_del_ipv6(igsc_info,
								ifp, mgrp_ip, hdr->saddr);
						else
							ret = igsc_sdb_member_add_ipv6(igsc_info,
								ifp, mgrp_ip, hdr->saddr);

						break;
					default:
						IGS_ERROR("MLV2 type=%x\n", mldv2g->type);
						break;
				}

				offset = sizeof(mldv2_group_t) + src_num * sizeof(struct ipv6_addr)
							+ mldv2g->aux_len;
				mldv2g = (mldv2_group_t*)(((unsigned char *)mldv2g) + offset);
			}
			break;

		default:
			IGSC_STATS_IPV6_INCR(igsc_info, igmp_not_handled);
			IGS_WARN("Warn: unrecongized MLDv2 Frame: %x \n", *mldh);
			break;
	}

	return (EMF_FLOOD);
}

#endif /* CMWIFI_WMF_IPV6 */
/*
 * Description: This function is called by EMFL when an IGMP frame
 *              is received. Based on the IGMP packet type it either
 *              adds, deletes or refreshes the MFDB entry.
 *
 * Input:       s       - Snooper global instance data cookie
 *              ifp     - Pointer to interface the frame arrived on.
 *              iph     - Points to start of IP header in the packet.
 *              igmph   - Points to start of IGMP header in the packet.
 *              from_rp - TRUE when received from router port.
 *
 * Return:      EMF_FLOOD  - Flood the frame.
 *              EMF_SENDUP - Deliver the packet to IP layer.
 */
static int32
igsc_input(emfc_snooper_t *s, void *ifp, uint8 *iph, uint8 *igmph, bool from_rp)
{
	int32 ret = EMF_FLOOD;
	igsc_info_t *igsc_info;
	uint32 mgrp_ip, mh_ip, dest_ip;
	uint16 grp_num = 0;
	uint32 offset;
	uint8 *igmp_end;
	igmpv3_report_t *igmpv3h;
	igmpv3_group_t  *igmpv3g;

	ASSERT(s != NULL);

	igsc_info = IGSC_INFO(s);

	IGSC_STATS_INCR(igsc_info, igmp_packets);

#ifdef CMWIFI_WMF_IPV6
	if ((IP_VER(iph)) == IP_VER_6) {
		return igsc_mld_input(s, ifp, iph, igmph, from_rp);
	}
#endif /* CMWIFI_WMF_IPV6 */
	if (from_rp)
	{
		IGS_DEBUG("Ignoring IGMP frame from router port\n");
		IGSC_STATS_INCR(igsc_info, igmp_not_handled);
#ifdef DSLCPE
		/* Convert Query to Unicast */
		if (igmph[IGMPV2_TYPE_OFFSET] == IGMPV2_HOST_MEMBERSHIP_QUERY) {
			return (EMF_CONVERT_QUERY);
		}
		else
#endif
		return (EMF_FLOOD);
	}

	igmp_end = iph + ntoh16(*((uint16 *)(iph + IPV4_PKTLEN_OFFSET)));
	if ((igmph < iph + IPV4_MIN_HEADER_LEN) ||
	    ((igmph + IGMPV2_GRP_ADDR_OFFSET + sizeof(uint32)) > igmp_end)) {
		IGS_ERROR("IGMP header out of packet bounds\n");
		IGSC_STATS_INCR(igsc_info, igmp_not_handled);
		return (EMF_FLOOD);
	}

	mgrp_ip = ntoh32(*((uint32 *)(igmph + IGMPV2_GRP_ADDR_OFFSET)));
	mh_ip = ntoh32(*((uint32 *)(iph + IPV4_SRC_IP_OFFSET)));
	dest_ip = ntoh32(*((uint32 *)(iph + IPV4_DEST_IP_OFFSET)));

	switch (igmph[IGMPV2_TYPE_OFFSET])
	{
		case IGMPV2_HOST_NEW_MEMBERSHIP_REPORT:
			if (!IP_ISMULTI(mgrp_ip)) {
				IGS_ERROR("igsc_input: IGMPv2 new membership report received with "
					"unicast ip - %x\n", mgrp_ip);
				break;
			} else {
				/* Move report to function igsc_update_join_member() */
				igsc_update_join_member(igsc_info, ifp, dest_ip,
					mgrp_ip, mh_ip);
#ifdef BCA_CPEROUTER
				ret = EMF_SENDUP;
#endif
			}
			break;

		case IGMPV2_LEAVE_GROUP_MESSAGE:
			if (!IP_ISMULTI(mgrp_ip)) {
				IGS_ERROR("igsc_input: IGMPv2 leave group received with "
					"unicast IP - %x\n", mgrp_ip);
			} else {
				/* Move Leave to function igsc_update_leave_member() */
				igsc_update_leave_member(igsc_info, ifp, mgrp_ip, mh_ip);
#ifdef BCA_CPEROUTER
				ret = EMF_SENDUP;
#endif
			}
			break;

		case IGMPV2_HOST_MEMBERSHIP_REPORT:
			IGSC_STATS_INCR(igsc_info, igmp_reports);
#ifdef BCA_CPEROUTER
			ret = EMF_SENDUP;
#endif
			break;

		case IGMPV2_HOST_MEMBERSHIP_QUERY:
			IGSC_STATS_INCR(igsc_info, igmp_queries);

			/* Update the multicast router port list */
			if (mh_ip != 0)
			{
				IGS_DEBUG("Updating router port list with %x %p\n",
				          mh_ip, ifp);
				igsc_rtlist_add(igsc_info, ifp, mh_ip);
			}
			break;
		case IGMPV3_HOST_MEMBERSHIP_REPORT:
			igmpv3h = (igmpv3_report_t *)igmph;
			igmpv3g = (igmpv3_group_t*)(igmpv3h+1);

			igmp_end = iph + ntoh16(*((uint16 *)(iph + IPV4_PKTLEN_OFFSET)));
			if ((uint8 *)igmpv3g > igmp_end) {
				IGS_ERROR("IGMPv3 report header exceeds packet bounds\n");
				IGSC_STATS_INCR(igsc_info, igmp_not_handled);
				break;
			}

			IGS_DEBUG("group_num=%d\n", ntoh16(*(uint16 *)&igmpv3h->group_num));

			for (grp_num = 0; grp_num < ntoh16(*(uint16 *)&igmpv3h->group_num);
				grp_num++) {
				uint16 src_num;

				if (((uint8 *)igmpv3g) + sizeof(igmpv3_group_t) > igmp_end) {
					IGS_ERROR("IGMPv3 group record exceeds packet bounds\n");
					IGSC_STATS_INCR(igsc_info, igmp_not_handled);
					break;
				}

				src_num = ntoh16(*(uint16 *)&igmpv3g->src_num);
				mgrp_ip = ntoh32(*(uint32 *)&igmpv3g->mcast_addr);

				IGS_DEBUG("IGMPv3 grp_num %d record 0x%p type %d mcast_addr=%x"
					", src_num=%x, aux_len=%d\n",
					grp_num,
					igmpv3g,
					igmpv3g->type,
					mgrp_ip,
					src_num, igmpv3g->aux_len);

				switch (igmpv3g->type) {
					case IGMPV3_MODE_IS_EXCLUDE:
					case IGMPV3_BLOCK_OLD_SOURCES:
					case IGMPV3_CHANGE_TO_EXCLUDE:
						if (!IP_ISMULTI(mgrp_ip)) {
						IGS_ERROR("ignore EXCLUDE non-multicast %x\n",
								mgrp_ip);
							break;
						}

						if (src_num == 0)
							igsc_update_join_member(igsc_info,
								ifp, dest_ip, mgrp_ip, mh_ip);
						else
							igsc_update_leave_member(igsc_info,
								ifp, mgrp_ip, mh_ip);
						break;

					case IGMPV3_CHANGE_TO_INCLUDE:
					case IGMPV3_MODE_IS_INCLUDE:
					/* Treat ALLOW_NEW_SOURCE as leave when src_num=0 */
					case IGMPV3_ALLOW_NEW_SOURCES:
						if (!IP_ISMULTI(mgrp_ip)) {
						IGS_ERROR("ignore INCLUDE non-multicast %x\n",
								mgrp_ip);
							break;
						}

						if (src_num == 0)
							igsc_update_leave_member(igsc_info,
								ifp, mgrp_ip, mh_ip);
						else
							igsc_update_join_member(igsc_info,
								ifp, dest_ip, mgrp_ip, mh_ip);
						break;
					default:
						break;
				}

				/* rfc3376 4.2.6 aux data unit in 32-bit word */
				offset = sizeof(igmpv3_group_t) +
					src_num * IGMPV3_SRC_ADDR_LEN + igmpv3g->aux_len * 4;
				if (((uint8 *)igmpv3g) + offset > igmp_end) {
					IGS_ERROR("IGMPv3 group record length "
						"exceeds packet bounds\n");
					IGSC_STATS_INCR(igsc_info, igmp_not_handled);
					break;
				}
				igmpv3g = (igmpv3_group_t*)(((unsigned char *)igmpv3g)+offset);
			}
			break;

		default:
			IGS_WARN("IGMP type %d not handled\n", igmph[IGMPV2_TYPE_OFFSET]);
			IGSC_STATS_INCR(igsc_info, igmp_not_handled);
			break;
	}

	return ret;
}

/*
* Internet checksum routine
*/
static uint16
inet_cksum(uint8 *buf, int32 len)
{
	uint32 sum = 0;
	uint16 val;

	while (len > 1)
	{
		val = *buf++ << 8;
		val |= *buf++;
		sum += val;
		len -= 2;
	}

	if (len > 0)
	{
		sum += (*buf) << 8;
	}

	while (sum >> 16)
	{
		sum = (sum & 0xffff) + (sum >> 16);
	}

	return (hton16(~sum));
}

/*
 * Description: This function adds the IP header, IGMP header and data.
 */
static void
igsc_igmp_pkt_encap(uint8 *ip, uint32 src_ip, uint32 dest_ip,
                    uint8 igmp_type, uint8 max_rsp, uint32 grp_addr)
{
	uint8 *igmp;

	/* Prepare the IP header */
	ip[IP_VER_OFFSET] = ((IP_VER_4 << 4) | (IPV4_MIN_HLEN >> 2));
	ip[IPV4_TOS_OFFSET] = 0xc0;
	*((uint16 *)(ip + IPV4_LEN_OFFSET)) = hton16(IPV4_MIN_HLEN + IGMP_HLEN);
	*((uint16 *)(ip + IPV4_ID_OFFSET)) = 0;
	*((uint16 *)(ip + IPV4_FRAG_OFFSET)) = 0;
	ip[IPV4_TTL_OFFSET] = 1;
	ip[IPV4_PROT_OFFSET] = IP_PROT_IGMP;
	*((uint16 *)(ip + IPV4_CHKSUM_OFFSET)) = 0;
	*((uint32 *)(ip + IPV4_SRC_IP_OFFSET)) = src_ip;
	*((uint32 *)(ip + IPV4_DEST_IP_OFFSET)) = dest_ip;
	*((uint16 *)(ip + IPV4_CHKSUM_OFFSET)) = inet_cksum(ip, IPV4_MIN_HLEN);

	/* Fill the IGMP header fields */
	igmp = ip + IPV4_MIN_HLEN;
	igmp[IGMPV2_TYPE_OFFSET] = igmp_type;
	igmp[IGMPV2_MAXRSP_TIME_OFFSET] = max_rsp;
	*((uint16 *)(igmp + IGMPV2_CHECKSUM_OFFSET)) = 0;
	*((uint32 *)(igmp + IGMPV2_GRP_ADDR_OFFSET)) = grp_addr;
	*((uint16 *)(igmp + IGMPV2_CHECKSUM_OFFSET)) = inet_cksum(ip,
	                                               IGMP_HLEN + IPV4_MIN_HLEN);

	return;
}

#ifdef CMWIFI_WMF_IPV6
int32
igsc_mldv2_query_pkt_encap(uint8 *ip)
{
	mldv2_query_t *mldv2_q;
	struct ipv6_hdr *ipv6 = (struct ipv6_hdr *) ip;
	uint8 ipv6nxthop[8] = {0x3A, 0x0, 0x5, 0x2, 0x0, 0x0, 0x0, 0x0};
	static const struct ipv6_addr mldv2_ipv6_saddr = {{
						{ 0xfe, 0x80, 0, 0,
						0, 0, 0, 0,
						0x02, 0x90, 0x4c, 0xff,
						0xfe, 0xab, 0x98, 0x76
						}}};

	/* Prepare the IP header */
	memset(ip, 0, sizeof(*ipv6) + sizeof(ipv6nxthop) + sizeof(*mldv2_q));
	ipv6->version = IP_VER_6;
	ipv6->nexthdr = 0;
	ipv6->hop_limit = 1;
	ipv6->payload_len = hton16(sizeof(ipv6nxthop) + sizeof(*mldv2_q));
	memcpy((void*)&ipv6->daddr, (void*)&all_node_ipv6_maddr, sizeof(ipv6->daddr));
	memcpy((void*)&ipv6->saddr, (void*)&mldv2_ipv6_saddr, sizeof(ipv6->daddr));
	memcpy(&ip[sizeof(*ipv6)], ipv6nxthop, sizeof(ipv6nxthop));

	/* Fill the MLDv2 header fields */
	mldv2_q = (mldv2_query_t *) (ip + sizeof(*ipv6) + sizeof(ipv6nxthop));

	mldv2_q->type = MLDV2_QUERY_TYPE;
	mldv2_q->code = 0;
	mldv2_q->checksum = 0;

	mldv2_q->max_resp_code = hton16(1000); /* 1000 ms */
	mldv2_q->reserverd = 0;
	memset(&mldv2_q->mcast_addr, 0, sizeof(mldv2_q->mcast_addr));

	/* use qrv = 2 and QQIC as 125s */
	mldv2_q->mld2q_qrv = 2;
	mldv2_q->mld2q_qqic = 125;

	/* directly uses Linux APIs, OS wrapper may be needed */
	 mldv2_q->checksum = csum_ipv6_magic((struct in6_addr *)&ipv6->saddr,
	                            (struct in6_addr *) &ipv6->daddr,
	                             sizeof(*mldv2_q), IPPROTO_ICMPV6,
	                             csum_partial(mldv2_q, sizeof(*mldv2_q), 0));

	return sizeof(*ipv6) + sizeof(ipv6nxthop) + sizeof(*mldv2_q);
}

void
igsc_mldv2_state(igsc_info_t *igsc_info)
{
	igs_osl_timer_t *t;

	OSL_LOCK(igsc_info->sdb_lock_ipv6);
	/* reset to idle for next query triggered */
	igsc_info->mldv2_query_state = MLD_QUERY_ST_IDLE;
	t = igsc_info->mldv2_query_timer;
	igsc_info->mldv2_query_timer = NULL;
	OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

	/*
	 * Free the timer that just fired. igs_osl_timer() no longer frees
	 * non-periodic timers itself (see osl_linux.c) - we own it now.
	 * Safe without del_timer()/BCM_TIMER_DELETE_SYNC(): we are
	 * executing inside this very timer's callback. 't' can be NULL
	 * here if igsc_exit() concurrently claimed and is freeing it
	 * instead - it also nulls this field under sdb_lock_ipv6 before
	 * dropping the lock, so exactly one of the two ever gets a
	 * non-NULL 't'.
	 */
	if (t != NULL) {
#ifdef BCMDBG
		if (t->name) {
			MFREE(NULL, t->name, strlen(t->name) + 1);
		}
#endif
		MFREE(NULL, t, sizeof(igs_osl_timer_t));
	}
}

/* This function triggers the mldv2 for this instance.
 * When the state is idle, the query is sent and state set to hold(1)
 * igsc_mldv2_state, after query interval time out the state is set back to idle .
 */
void
igsc_mldv2_trigger_query(igsc_info_t *igsc_info)
{
	char *p;

	p = nvram_get("wmf_mld2_query_spoof");
	if (!p || strcmp(p, "1") != 0) {
		return;
	}

	if (igsc_info->mldv2_query_state == MLD_QUERY_ST_IDLE) {
		uint32 ip[128];
		int32 len;

		len = igsc_mldv2_query_pkt_encap((uint8*)ip);
		IGS_DEBUG("Forwarding MLDv2 Query on to bridge ports\n");

		igsc_info->wrapper.igs_broadcast(igsc_info->igs_info, (uint8 *)ip,
		                                  len, 0);

		/* Add timer to clear the state for next trigger */
		igsc_info->mldv2_query_timer = igs_osl_timer_init("MLDV2_QUERY_STATE",
		                                    (void (*)(void *))igsc_mldv2_state,
		                                    (void *)igsc_info);

		if (igsc_info->mldv2_query_timer) {
			igsc_info->mldv2_query_state = MLD_QUERY_ST_HOLD;
			/* query state reset interval is set to grp_mem_intv/2 */
			igs_osl_timer_add(igsc_info->mldv2_query_timer,
					igsc_info->grp_mem_intv/2, FALSE);
		} else {
			IGS_ERROR("FAIL to Allocate Timer for IGSC MLDV2 Query state \n");
		}

	} else {
		IGS_DEBUG("Still under query hold state, do nothing\n");
	}
}

#endif /* CMWIFI_WMF_IPV6 */

/*
 * Description: This functions generates an IGMP Query. It is used to
 *              quickly determine the group members on the attached bridge
 *              ports.
 *
 * Return:      SUCCESS or FAILURE
 */
static int32
igsc_igmp_query_send(igsc_info_t *igsc_info)
{
	uint32 ip[64];
	uint32 lan_ip = 0;

	/* Build the IGMP Query packet */
	igsc_igmp_pkt_encap((uint8 *)ip, lan_ip, hton32(IPV4_MCADDR_ALLHOSTS),
	                    IGMPV2_HOST_MEMBERSHIP_QUERY, IGMPV2_MAXRSP_TIME / 100, 0);

	IGS_DEBUG("Forwarding IGMP Query on to bridge ports\n");

	return (igsc_info->wrapper.igs_broadcast(igsc_info->igs_info, (uint8 *)ip,
	                      IGMP_HLEN + IPV4_MIN_HLEN,
	                      IPV4_MCADDR_ALLHOSTS));
}

/*
 * Description: This function is called by the EMFL when forwarding
 *              is enabled.
 *
 * Input:       snooper - Snooper gloabl instance data.
 *
 * Return:      SUCCESS or FAILURE
 */
static int32
igsc_emf_enabled(emfc_snooper_t *snooper)
{
	IGS_INFO("EMF enable callback called\n");

	/* Send an IGMP Query packet to quickly learn the members present
	 * in the network.
	 */
#ifndef CMWIFI
	if (igsc_igmp_query_send(IGSC_INFO(snooper)) != SUCCESS)
	{
		IGS_ERROR("IGMP Query send failed\n");
		return (FAILURE);
	}
#endif /* CMWIFI */

	return (SUCCESS);
}

/*
 * Description: This function is called by the EMFL when forwarding
 *              is disabled.
 *
 * Input:       snooper - Snooper gloabl instance data.
 *
 * Return:      SUCCESS or FAILURE
 */
static int32
igsc_emf_disabled(emfc_snooper_t *snooper)
{
	IGS_INFO("EMF disable callback\n");
	igsc_sdb_clear(IGSC_INFO(snooper));
	igsc_rtlist_clear(IGSC_INFO(snooper));
	return (SUCCESS);
}

/*
 * Description: This function is called by the EMFL when interface is deleted.
 *              It clears interface from IGS database.
 *
 * Input:       snooper - Snooper gloabl instance data.
 *		ifp     - Pointer to interface deleted.
 *
 * Return:      SUCCESS or FAILURE
 */
static int32
igsc_emf_ifp_del(emfc_snooper_t *snooper, void *ifp)
{
	igsc_sdb_interface_del(IGSC_INFO(snooper), ifp);
	igsc_interface_rtport_del(IGSC_INFO(snooper), ifp);
	return (SUCCESS);
}

/*
 * IGSL Packet Counters/Statistics Function
 */
int32
igsc_stats_get(igsc_info_t *igsc_info, igs_stats_t *stats, uint32 size)
{
	if (igsc_info == NULL)
	{
		IGS_ERROR("Invalid IGSC handle passed\n");
		return (FAILURE);
	}

	if (stats == NULL)
	{
		IGS_ERROR("Invalid buffer input\n");
		return (FAILURE);
	}

	if (size < sizeof(igs_stats_t))
	{
		IGS_ERROR("Insufficient buffer size %d\n", size);
		return (FAILURE);
	}

	*stats = igsc_info->stats;

	return (SUCCESS);
}

/*
 * RTPORT Interface Listing
 */
static int32
igsc_rtport_list(igsc_info_t *igsc, igs_cfg_rtport_list_t *list, uint32 size)
{
	int32 index = 0, bytes = 0, if_name_size;
	clist_head_t *ptr;
	igsc_rtlist_t *rtl_ptr;

	for (ptr = igsc->rtlist_head.next; ptr != &igsc->rtlist_head; ptr = ptr->next)
	{
		rtl_ptr = clist_entry(ptr, igsc_rtlist_t, list);

		bytes += sizeof(igs_cfg_rtport_list_t);
		if (bytes > size)
			return (FAILURE);

		list->rtport_entry[index].mr_ip = rtl_ptr->mr_ip;
		if_name_size = sizeof(list->rtport_entry[index].if_name);
		strscpy(list->rtport_entry[index].if_name, DEV_IFNAME(rtl_ptr->ifp), if_name_size);
		index++;
	}

	/* Update the total number of entries */
	list->num_entries = index;

	return (SUCCESS);
}

void
igsc_cfg_request_process(igsc_info_t *igsc_info, igs_cfg_request_t *cfg)
{
	IGS_DEBUG("IGS command identifier: %d\n", cfg->command_id);

	switch (cfg->command_id)
	{
		case IGSCFG_CMD_IGS_STATS:
			if (igsc_stats_get(igsc_info, (igs_stats_t *)cfg->arg,
			                   cfg->size) != SUCCESS)
			{
				cfg->status = IGSCFG_STATUS_FAILURE;
				cfg->size = sprintf(cfg->arg, "IGS stats get failed\n");
				break;
			}
			cfg->status = IGSCFG_STATUS_SUCCESS;
			break;

		case IGSCFG_CMD_IGSDB_LIST:
			if (igsc_sdb_list(igsc_info, (igs_cfg_sdb_list_t *)cfg->arg,
			                  cfg->size) != SUCCESS)
			{
				cfg->status = IGSCFG_STATUS_FAILURE;
				cfg->size = sprintf(cfg->arg, "IGSDB listing failed\n");
				break;
			}
			cfg->status = IGSCFG_STATUS_SUCCESS;
			break;

#if defined(BCM_NBUFF_WLMCAST_IPV6) || defined(CMWIFI_WMF_IPV6)
		case IGSCFG_CMD_IGSDB_LIST_IPV6:
			if (igsc_sdb_list_ipv6(igsc_info, (igs_cfg_sdb_list_t *)cfg->arg,
			                  cfg->size) != SUCCESS)
			{
				cfg->status = IGSCFG_STATUS_FAILURE;
				cfg->size = sprintf(cfg->arg, "IGSDB listing failed\n");
				break;
			}
			cfg->status = IGSCFG_STATUS_SUCCESS;
			break;
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */

		case IGSCFG_CMD_RTPORT_LIST:
			if (igsc_rtport_list(igsc_info, (igs_cfg_rtport_list_t *)cfg->arg,
			                     cfg->size) != SUCCESS)
			{
				cfg->status = EMFCFG_STATUS_FAILURE;
				cfg->size = sprintf(cfg->arg, "RTPORT list get failed\n");
				break;
			}
			cfg->status = EMFCFG_STATUS_SUCCESS;
			break;

		default:
			cfg->status = IGSCFG_STATUS_CMD_UNKNOWN;
			cfg->size = sprintf(cfg->arg, "Unknown command id %d\n",
			                    cfg->command_id);
			break;
	}
}

#ifdef BCM_NBUFF_WLMCAST
/* igsc_remove_sta API is an obsolete function which will not be used in
 * BRANCH_KUDU_17_10 after IPV6 mc support is checked in, it is keep here to
 * make old KUDU)_TWIG branches like TWIG_17_10_25 branches to compile as it
 * use trunk emf source
 */
static int32
igsc_remove_sta(emfc_snooper_t *s, void *ifp, uint32 src_ip)
{
	return igsc_sdb_sta_del(IGSC_INFO(s), ifp, src_ip);
}
#endif /* BCM_NBUFF_WLMCAST */

/*
 * Description: This function is called from the OS specific module
 *              init routine to initialize the IGSL. This function
 *              primarily initializes the IGSL global data and IGSDB.
 *
 * Input:       inst_id   - IGS instance identifier.
 *              igs_info  - IGSL OS Specific global data handle
 *              osh       - OS abstraction layer handle
 *              wrapper   - wrapper specific info
 *
 * Return:      igsc_info - IGSL Common code global data handle
 */
void *
igsc_init(int8 *inst_id, void *igs_info, osl_t *osh, igsc_wrapper_t *wrapper)
{
	igsc_info_t *igsc_info;

	if (inst_id == NULL)
	{
		IGS_ERROR("Instance identifier NULL\n");
		return (NULL);
	}

	if (wrapper == NULL)
	{
		IGS_ERROR("wrapper info NULL\n");
		return (NULL);
	}

	IGS_DEBUG("Initializing IGMP Snooping Layer\n");

	/* Allocate memory */
	igsc_info = MALLOC(osh, sizeof(igsc_info_t));
	if (igsc_info == NULL)
	{
		IGS_ERROR("Failed to allocated memory size %zu for MFL\n",
		          sizeof(igsc_info_t));
		return (NULL);
	}

	IGS_DEBUG("Allocated memory for IGSC info\n");

	/* Initialize the IGS global data */
	bzero(igsc_info, sizeof(igsc_info_t));
	igsc_info->osh = osh;
	igsc_info->igs_info = igs_info;
	igsc_info->grp_mem_intv = IGMPV2_GRP_MEM_INTV;
	igsc_info->query_intv = IGMPV2_QUERY_INTV;
#ifdef CMWIFI
	igsc_info->wl = osl_pci_get_drvdata(osh_get_pdev(osh));
#endif

	/* Fill in the wrapper specific data */
	igsc_info->wrapper.igs_broadcast = wrapper->igs_broadcast;

#ifdef BCM_NBUFF_WLMCAST_IPV6
	if (igsc_init_ipv6(igsc_info, osh) == NULL) {
		MFREE(osh, igsc_info, sizeof(igsc_info_t));
		return NULL;
	}
#endif

#ifdef CMWIFI_WMF_IPV6
	if (nvram_get("wmf_grp_mem_intv")) {
		igsc_info->grp_mem_intv = 1000 * bcm_strtoul(
		                 nvram_get("wmf_grp_mem_intv"), NULL, 0);
	}

	igsc_info->sdb_lock_ipv6 = OSL_LOCK_CREATE("SDB6 Lock");
	if (igsc_info->sdb_lock_ipv6 == NULL)
	{
		igsc_sdb_clear_ipv6(igsc_info);
		MFREE(osh, igsc_info, sizeof(igsc_info_t));
		return (NULL);
	}
#endif /* CMWIFI_WMF_IPV6 */

	/* Initialize the IGSDB */
	igsc_sdb_init(igsc_info);

	igsc_info->sdb_lock = OSL_LOCK_CREATE("SDB Lock");

	if (igsc_info->sdb_lock == NULL)
	{
		igsc_sdb_clear(igsc_info);
		MFREE(osh, igsc_info, sizeof(igsc_info_t));
		return (NULL);
	}

	/* Register IGMP v2 Snooper with EMFL */
	igsc_info->snooper.input_fn = igsc_input;
	igsc_info->snooper.emf_enable_fn = igsc_emf_enabled;
	igsc_info->snooper.emf_disable_fn = igsc_emf_disabled;
	igsc_info->snooper.emf_ifp_del_fn = igsc_emf_ifp_del;
#ifdef BCM_NBUFF_WLMCAST
	igsc_info->snooper.remove_sta_fn = igsc_remove_sta;
#endif

	if (emfc_igmp_snooper_register(inst_id, &igsc_info->emf_handle,
	                               &igsc_info->snooper) != SUCCESS)
	{
		IGS_ERROR("IGMP Snooper couldn't register with EMF\n");
		igsc_sdb_clear(igsc_info);
		OSL_LOCK_DESTROY(igsc_info->sdb_lock);
		MFREE(osh, igsc_info, sizeof(igsc_info_t));
		return (NULL);
	}

	/* Initialize router port list head */
	clist_init_head(&igsc_info->rtlist_head);

	igsc_info->rtlist_lock = OSL_LOCK_CREATE("Router List Lock");

	if (igsc_info->rtlist_lock == NULL)
	{
		emfc_igmp_snooper_unregister(igsc_info->emf_handle);
		igsc_sdb_clear(igsc_info);
		OSL_LOCK_DESTROY(igsc_info->sdb_lock);
		MFREE(osh, igsc_info, sizeof(igsc_info_t));
		return (NULL);
	}

	IGS_DEBUG("Initialized IGSDB\n");

#if (defined(BCM_NBUFF_WLMCAST_IPV6) && defined(BCM_WMF_MCAST_DBG)) || \
	defined(CMWIFI_WMF_IPV6)
	if (!wrapper->cmdline_indicator) {
		igs_instance_add(inst_id, NULL, igsc_info);
	}
	strscpy(igsc_info->inst_id, inst_id, IFNAMSIZ);
#endif /* BCM_NBUFF_WLMCAST_IPV6 || CMWIFI_WMF_IPV6 */

	return (igsc_info);
}

/*
 * Description: This function is called from OS specific module cleanup
 *              routine. This routine primarily stops the group interval
 *              timers and cleans up the IGSDB entries.
 */
void
igsc_exit(igsc_info_t *igsc_info)
{
#ifdef BCM_NBUFF_WLMCAST_IPV6
#ifdef BCM_WMF_MCAST_DBG
	{
		igs_info_t *igs_info = igs_instance_find(igsc_info->inst_id);
		if (igs_info)
			igs_instance_del(igs_info, igsc_info);
	}
#endif
	igsc_exit_ipv6(igsc_info);
#endif /* BCM_NBUFF_WLMCAST_IPV6 */

#ifdef CMWIFI_WMF_IPV6
	igs_info_t *igs_info = igs_instance_find(igsc_info->inst_id);
	if (igs_info)
		igs_instance_del(igs_info, igsc_info);

	{
		igs_osl_timer_t *t;

		/*
		 * Safely claim mldv2_query_timer under sdb_lock_ipv6, mirroring
		 * igsc_sdb_cancel_timer(): igsc_mldv2_state() (this timer's own
		 * callback) also acquires sdb_lock_ipv6, so igs_osl_timer_del()
		 * (which can block in BCM_TIMER_DELETE_SYNC) must not be called
		 * while holding it - that would deadlock if the callback is
		 * concurrently blocked on the same lock. Nulling the field
		 * under the lock before dropping it also prevents a double
		 * free: without this, igsc_mldv2_state() and this teardown
		 * path could both read the same non-NULL timer pointer and
		 * each independently free it.
		 */
		OSL_LOCK(igsc_info->sdb_lock_ipv6);
		t = igsc_info->mldv2_query_timer;
		igsc_info->mldv2_query_timer = NULL;
		OSL_UNLOCK(igsc_info->sdb_lock_ipv6);

		if (t != NULL) {
			igs_osl_timer_del(t);
		}
	}
	igsc_sdb_clear_ipv6(igsc_info);
	OSL_LOCK_DESTROY(igsc_info->sdb_lock_ipv6);
#endif /* CMWIFI_WMF_IPV6 */
	/* Cleanup the IGS router port list entries */
	igsc_rtlist_clear(igsc_info);
	OSL_LOCK_DESTROY(igsc_info->rtlist_lock);

	/* Cleanup the IGSDB */
	igsc_sdb_clear(igsc_info);
	OSL_LOCK_DESTROY(igsc_info->sdb_lock);

	MFREE(igsc_info->osh, igsc_info, sizeof(igsc_info_t));

	IGS_DEBUG("Cleaned up IGSL, exiting common code\n");

	return;
}

/*
 * Description: This function is called to delete the IGSDB
 *              rtport entries on an interface
 *
 * Input:       igsc_info - igsc info pointer
 *		ifp       - interface pointer
 *
 * Return:      SUCCESS or FAILURE
 */
int32
igsc_interface_rtport_del(igsc_info_t *igsc_info, void *ifp)
{
	clist_head_t *ptr;
	igsc_rtlist_t *rtl_ptr;

	OSL_LOCK(igsc_info->rtlist_lock);

	/*
	 * igsc_rtlist_cancel_timer() temporarily drops rtlist_lock, during
	 * which a concurrent thread can free any cached "next" pointer.
	 * Unlink rtl_ptr BEFORE calling it (so it can't be double-freed),
	 * and restart the scan from igsc_info->rtlist_head (a stable
	 * anchor, never freed) after every deletion rather than resuming
	 * from a pointer computed before the drop.
	 */
restart:
	for (ptr = igsc_info->rtlist_head.next;
	     ptr != &igsc_info->rtlist_head; ptr = ptr->next)
	{
		rtl_ptr = clist_entry(ptr, igsc_rtlist_t, list);

		if (rtl_ptr->ifp == (igsc_rtlist_t *)ifp)
		{
			IGS_DEBUG("Router port entry %p found\n", ifp);
			clist_delete(&rtl_ptr->list);
			igsc_rtlist_cancel_timer(igsc_info, rtl_ptr);
			emfc_rtport_del(igsc_info->emf_handle, rtl_ptr->ifp);
			MFREE(igsc_info->osh, rtl_ptr, sizeof(igsc_rtlist_t));
			goto restart;
		}
	}

	OSL_UNLOCK(igsc_info->rtlist_lock);

	return SUCCESS;
}
