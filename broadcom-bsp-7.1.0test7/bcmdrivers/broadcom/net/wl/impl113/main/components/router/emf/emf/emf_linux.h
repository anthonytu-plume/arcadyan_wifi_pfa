/*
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
 * <<Broadcom-WL-IPTag/Dual>>
 *
 * $Id: emf_linux.h 875661 2026-07-02 15:54:44Z $
 */

#ifndef _EMF_LINUX_H_
#define _EMF_LINUX_H_

#include <linux/netlink.h>
#include <emf/emf/emf_cfg.h>
#ifdef BCM_NBUFF_WLMCAST_IPV6
#include <net/ipv6.h>
#include <bcmipv6.h>
typedef struct priv_link {
	void *(*nic_hook_fn)(int cmd, void *p, void *p2);
} priv_link_t;
#endif

#define EMF_MAX_INST          8

#ifdef EMFDBG
#define EMF_DUMP_PKT(data) \
{ \
	int32 i; \
	for (i = 0; i < 64; i++) \
		printk("%02x ", (data)[i]); \
	printk("\n"); \
}
#else /* EMFDBG */
#define EMF_DUMP_PKT(data)
#endif /* EMFDBG */

#define EMF_BRPORT_STATE(if)  (((br_port_t *)((if)->br_port))->state)

typedef struct emf_iflist
{
	struct emf_iflist  *next;        /* Next pointer */
	struct net_device  *if_ptr;      /* Interface pointer */
} emf_iflist_t;

typedef struct emf_info
{
	struct emf_info    *next;        /* Next pointer */
	int8               inst_id[16];  /* EMF Instance identifier */
	osl_t              *osh;         /* OS layer handle */
	struct net_device  *br_dev;      /* Bridge device pointer */
	struct emfc_info   *emfci;       /* EMFC Global data handle */
	uint32             hooks_reg;    /* EMF Hooks registration */
	emf_iflist_t       *iflist_head; /* EMF interfaces list */
} emf_info_t;

typedef struct emf_struct
{
	struct sock *nl_sk;              /* Netlink socket */
	emf_info_t  *list_head;          /* EMF instance list */
	osl_lock_t  lock;                /* EMF locking */
	int32       hooks_reg;           /* EMF hooks registration ref count */
	int32       inst_count;          /* EMF instance count */
} emf_struct_t;

typedef struct br_port
{
	struct net_bridge	*br;
	struct net_device	*dev;
	struct list_head	list;
	/* STP */
	u8			priority;
	u8			state;
} br_port_t;

void emf_sendup(emf_info_t *emfi, struct sk_buff *skb);
int32 emf_iflist_list(emf_info_t *emfi, emf_cfg_if_list_t *list, uint32 size);
void emf_cfg_request_process(emf_cfg_request_t *cfg);

#ifdef BCM_NBUFF_WLMCAST_IPV6
int ipv6_type(const struct ipv6_addr *addr);
void * emfc_wmf_get_igsc(int ifindex);
void * emfc_wmf_get_igsc_by_dev(struct net_device *from_device);
void * emfc_wmf_scbfind(int ifindex, unsigned char *mac);
#endif

#ifdef CMWIFI_WMF_IPV6
emf_info_t * emf_instance_find_by_instid(emf_struct_t *emf, int8 *inst_id);
int32 emf_instance_append(void *p, uint8 *inst_id);
int32 emf_instance_unlink(uint8 *inst_id);
#endif

#endif /* _EMF_LINUX_H_ */
