/*
<:copyright-BRCM:2011:DUAL/GPL:standard

   Copyright (c) 2011 Broadcom 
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

/* PT for IP connection tracking. */
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/ip.h>
#include <linux/ctype.h>
#include <linux/hashtable.h>
#include <linux/jhash.h>
#include <linux/hash.h>
#include <linux/spinlock.h>
#include <linux/rcupdate.h>
#include <net/checksum.h>
#include <net/udp.h>
#include <net/tcp.h>
#include <net/netfilter/nf_conntrack_core.h>
#include <net/netfilter/nf_conntrack_helper.h>
#include <net/netfilter/nf_nat_helper.h>
#include <linux/string.h> // For strscpy
#include <linux/netfilter/nf_conntrack_pt.h>

#define PT_PROTO_TCP    1
#define PT_PROTO_UDP    2
#define PT_PROTO_ALL    (PT_PROTO_TCP|PT_PROTO_UDP)

/* Port range limits to prevent memory exhaustion */
#define PT_MAX_RANGE_SIZE  50  /* Max ports per range to prevent DoS */

/* Hash table bits for fast port lookup */
#define PT_HASH_BITS    8  /* 256 buckets */

/* 
// add/del entry 
- add trigger port (tcp, 100, 200) open port (udp, 300, 400) on interface eth0.1
- add trigger port (udp, 6000, 6000) open port (both, 8000, 8001) on interface ppp0
# echo a 1 100 200 2 300 400 eth0.1 > /proc/net/nf_nat_pt
# echo a 1 6000 6000 3 8000 8001 ppp0 > /proc/net/nf_nat_pt

// Read entry
# cat /proc/net/nf_nat_pt
idx: trigger port(protocol,start,end) : open port(protocol,start,end)  intf
  0:                1  100  200               2  300  400  eth0.1
  1:                1 6000 6000               3 8000 8001  ppp0
total_outport_cnt=102, total_inport_cnt=103, max_idx_used=2
*/

/* Improved data structure: Array of Structures for better cache locality */
struct pt_entry {
    struct hlist_node hnode;    /* Hash table linkage */
    struct rcu_head rcu;        /* RCU callback */
    
    /* Trigger port configuration */
    unsigned short trigger_proto;
    unsigned short trigger_start;
    unsigned short trigger_end;
    
    /* Open port configuration */
    unsigned short open_proto;
    unsigned short open_start;
    unsigned short open_end;
    
    /* Interface filtering */
    int ifindex;                /* Interface index (0 = any) */
    char ifname[IFNAMSIZ];      /* Interface name (for display) */
    
    /* Helper management - NOTE: helpers are now SHARED across entries with same trigger */
    struct nf_conntrack_helper *helpers;  /* Only set on first entry for this trigger */
    int helper_count;
    bool owns_helpers;          /* True if this entry owns the helpers */
    
    /* Entry management */
    int idx;
    atomic_t refcnt;
};

/* Hash table for O(1) port lookup instead of O(n) linear search */
static DEFINE_HASHTABLE(pt_hash_table, PT_HASH_BITS);

/* RCU-protected list of all entries for iteration */
static LIST_HEAD(pt_entry_list);

/* Spinlock protects modifications to hash table and entry list */
static DEFINE_SPINLOCK(pt_lock);

/* Statistics */
static atomic_t total_inport_cnt = ATOMIC_INIT(0);
static atomic_t total_outport_cnt = ATOMIC_INIT(0);
static atomic_t entry_count = ATOMIC_INIT(0);

/* Hash function for port lookup */
static inline u32 pt_hash_port(unsigned short port, unsigned short proto)
{
    u32 hash = jhash_2words(port, proto, 0);
    return hash_32(hash, PT_HASH_BITS);  /* Ensure hash fits in table size */
}

/* Find matching PT entry for given port/proto/ifindex - RCU protected */
static void trigger_ports(struct nf_conn *ct, int dir, struct pt_entry *entry)
{
    __be16 port;
    unsigned short iport, iproto;
    struct nf_conntrack_expect *exp;
    struct nf_conntrack_expect *exp2;
    int expect_count = 0;
    int max_expects = entry->open_end - entry->open_start + 1;
    
    pr_debug("nf_nat_pt: trigger_ports called for entry %d: %hu-%hu -> %hu-%hu\n",
            entry->idx, entry->trigger_start, entry->trigger_end,
            entry->open_start, entry->open_end);
    
    /* Limit expectations to prevent resource exhaustion */
    if (max_expects > PT_MAX_EXPECTED) {
        pr_warn("nf_nat_pt: too many expectations requested (%d), limiting to %d\n",
                max_expects, PT_MAX_EXPECTED);
        max_expects = PT_MAX_EXPECTED;
    }

    /* Setup expectations */
    for (iport = entry->open_start; 
         iport <= entry->open_end && expect_count < max_expects; 
         iport++) {
        port = htons(iport);
        
        pr_debug("nf_nat_pt: creating expectation for port %hu\n", iport);
        
        if ((exp = nf_ct_expect_alloc(ct)) == NULL) {
            pr_debug("nf_nat_pt: nf_ct_expect_alloc() error\n");
            return;
        }
        
        if (entry->open_proto == PT_PROTO_TCP)
            iproto = IPPROTO_TCP;
        else if (entry->open_proto == PT_PROTO_UDP)
            iproto = IPPROTO_UDP;
        else {
            /* PT_PROTO_ALL: create expectations for both protocols */
            if ((exp2 = nf_ct_expect_alloc(ct)) == NULL) {
                nf_ct_expect_put(exp);
                pr_debug("nf_nat_pt: nf_ct_expect_alloc() error\n");
                return;
            }   
            iproto = IPPROTO_TCP;
            nf_ct_expect_init(exp2, NF_CT_EXPECT_CLASS_DEFAULT,
                      AF_INET, NULL,
                      &ct->tuplehash[!dir].tuple.dst.u3,
                      iproto, NULL, &port);
            exp2->expectfn = nf_nat_follow_master;
            exp2->flags = NF_CT_EXPECT_PERMANENT;
            exp2->saved_proto.all = port;
            exp2->dir = !dir;
            
            if (NF_CT_EXPECT_RELATED(exp2) == 0) {
                expect_count++;
                pr_debug("nf_nat_pt: expect incoming connection to %pI4:%hu tcp\n",
                     &exp2->tuple.dst.u3.ip, iport);
             } else {
                pr_debug("nf_nat_pt: failed to expect incoming connection to %pI4:%hu tcp\n",
                     &exp2->tuple.dst.u3.ip, iport);
             }
             nf_ct_expect_put(exp2);
            
             iproto = IPPROTO_UDP;
        }

        nf_ct_expect_init(exp, NF_CT_EXPECT_CLASS_DEFAULT,
                  AF_INET, NULL,
                  &ct->tuplehash[!dir].tuple.dst.u3,
                  iproto, NULL, &port);
        exp->expectfn = nf_nat_follow_master;
        exp->flags = NF_CT_EXPECT_PERMANENT;
        exp->saved_proto.all = port;
        exp->dir = !dir;
        
        if (NF_CT_EXPECT_RELATED(exp) == 0) {
            expect_count++;
            pr_debug("nf_nat_pt: expect incoming connection to %pI4:%hu %s\n",
                     &exp->tuple.dst.u3.ip, iport,
                     iproto == IPPROTO_TCP ? "tcp" : "udp");
        } else {
            pr_debug("nf_nat_pt: failed to expect incoming connection to %pI4:%hu %s\n",
                     &exp->tuple.dst.u3.ip, iport,
                     iproto == IPPROTO_TCP ? "tcp" : "udp");
        }
        nf_ct_expect_put(exp);
    }
}

/* FIXME: This should be in userspace.  Later. */
static int help(struct sk_buff *skb, unsigned int protoff,
        struct nf_conn *ct, enum ip_conntrack_info ctinfo)
{
    int dir = CTINFO2DIR(ctinfo);
    unsigned short oport, oproto;
    struct net_device *dev;
    int ifindex = 0;

    pr_debug("nf_nat_pt: help() called, ct=%p ctinfo=%d dir=%d status=0x%lx\n", 
            ct, ctinfo, dir, ct->status);

    /* Check if helper structure exists */
    if (!nfct_help(ct)) {
        pr_err("nf_nat_pt: ERROR - nfct_help(ct) returned NULL!\n");
        return NF_ACCEPT;
    }

    if ((nfct_help(ct))->expecting[NF_CT_EXPECT_CLASS_DEFAULT]) {
        /* Already triggered */
        pr_debug("nf_nat_pt: already triggered\n");
        return NF_ACCEPT;
    }

    /* Check if this is a NATed connection */
    if (!(ct->status & (IPS_SRC_NAT | IPS_DST_NAT))) {
        pr_debug("nf_nat_pt: NOT a NAT connection (status=0x%lx)\n", ct->status);
        return NF_ACCEPT;
    }
    
    pr_debug("nf_nat_pt: This IS a NAT connection, proceeding...\n");
    
    /* Get out protocol and port - ALWAYS check ORIGINAL direction */
    if (nf_ct_protonum(ct) == IPPROTO_TCP) {
        /* For TCP, wait until at least SYN-ACK seen (RELATED or ESTABLISHED) */
        if (ctinfo != IP_CT_NEW && 
            ctinfo != IP_CT_RELATED &&
            ctinfo != IP_CT_ESTABLISHED &&
            ctinfo != IP_CT_ESTABLISHED + IP_CT_IS_REPLY) {
            pr_debug("nf_nat_pt: TCP in unexpected state (ctinfo=%d)\n", ctinfo);
            return NF_ACCEPT;
        }
        oproto = PT_PROTO_TCP;
        /* Always check ORIGINAL direction (dir=0) for trigger port */
        oport = ntohs(ct->tuplehash[IP_CT_DIR_ORIGINAL].tuple.dst.u.tcp.port);
    } else if (ct->tuplehash[IP_CT_DIR_ORIGINAL].tuple.dst.protonum == IPPROTO_UDP) {
        oproto = PT_PROTO_UDP;
        /* Always check ORIGINAL direction (dir=0) for trigger port */
        oport = ntohs(ct->tuplehash[IP_CT_DIR_ORIGINAL].tuple.dst.u.udp.port);
    } else {
        pr_debug("nf_nat_pt: Not TCP/UDP protocol=%d\n", 
                ct->tuplehash[IP_CT_DIR_ORIGINAL].tuple.dst.protonum);
        return NF_ACCEPT;
    }
    
    pr_debug("nf_nat_pt: Checking ORIGINAL direction port=%hu, proto=%d (current dir=%d)\n", 
            oport, oproto, dir);
    
    /* Get interface index for fast comparison */
    dev = skb_dst(skb)->dev;
    if (dev) {
        ifindex = dev->ifindex;
        pr_debug("nf_nat_pt: Interface: %s (ifindex=%d)\n", dev->name, ifindex);
    } else {
        pr_debug("nf_nat_pt: No interface in skb\n");
    }
    
    /* Hash-based lookup - TRIGGER ALL MATCHING ENTRIES */
    /* This allows multiple open port ranges for the same trigger port */
    /* NOTE: Since entries with port ranges are stored by their START port,
     * we need to iterate through ALL hash table entries to find matches.
     * A faster approach would be to hash each port individually, but that
     * uses more memory for large ranges. */
    rcu_read_lock();
    {
        struct pt_entry *entry;
        int match_count = 0;
        int i;
        
        /* Iterate through entire hash table to find matching entries */
        hash_for_each_rcu(pt_hash_table, i, entry, hnode) {
            if ((entry->trigger_proto & oproto) &&
                oport >= entry->trigger_start &&
                oport <= entry->trigger_end &&
                (entry->ifindex == 0 || entry->ifindex == ifindex)) {
                
                match_count++;
                pr_debug("nf_nat_pt: MATCH #%d - Triggering entry %d for port=%hu -> open %hu-%hu\n", 
                        match_count, entry->idx, oport, entry->open_start, entry->open_end);
                /* Always use ORIGINAL direction for trigger */
                trigger_ports(ct, IP_CT_DIR_ORIGINAL, entry);
            }
        }
        
        pr_debug("nf_nat_pt: Lookup complete - matched %d entries for port=%hu\n", 
                 match_count, oport);
    }
    rcu_read_unlock();

    return NF_ACCEPT;
}

/*
** Becareful with ports that are registered already.
** ftp:21
** irc:6667
** tftp:69
** snmp: 161,162
** talk: 517,518
** h323: 1720
** sip: 5060
** pptp: 1723
** http: 80
*/
static int check_port(unsigned short port, unsigned short proto)
{
    if (proto & PT_PROTO_TCP) {
        if (port == 21 || port == 6667 || port == 1720 ||
            port == 1723 || port == 80)
            return 1;
    }
    
    if (proto & PT_PROTO_UDP) {
        if (port == 69 || port == 161 || port == 162 || port == 517 ||
            port == 518 || port == 5060)
            return 1;
    }

    return 0;
}

/* Validate port range to prevent resource exhaustion */
static int validate_port_range(unsigned short start, unsigned short end,
                                 unsigned short proto, const char *desc)
{
    int range_size;
    
    if (start > end) {
        pr_err("nf_nat_pt: %s invalid range %hu-%hu (start > end)\n",
               desc, start, end);
        return -EINVAL;
    }
    
    if (start == 0 || end == 0) {
        pr_err("nf_nat_pt: %s invalid port 0\n", desc);
        return -EINVAL;
    }
    
    range_size = end - start + 1;
    if (range_size > PT_MAX_RANGE_SIZE) {
        pr_err("nf_nat_pt: %s range too large (%d ports, max %d)\n",
               desc, range_size, PT_MAX_RANGE_SIZE);
        return -EINVAL;
    }

    return 0;
}

static struct nf_conntrack_expect_policy pt_exp_policy = {
    .max_expected   = PT_MAX_EXPECTED,
    .timeout    = PT_TIMEOUT,
};

/* Free entry callback for RCU */
static void pt_entry_free_rcu(struct rcu_head *head)
{
    struct pt_entry *entry = container_of(head, struct pt_entry, rcu);
    /* Only free helpers if this entry owns them */
    if (entry->owns_helpers) {
        kfree(entry->helpers);
    }
    kfree(entry);
}

/* Check if helpers already exist for this trigger port range */
static struct pt_entry *find_existing_helper_owner(unsigned short trigger_proto,
                                                     unsigned short trigger_start,
                                                     unsigned short trigger_end,
                                                     int ifindex)
{
    struct pt_entry *entry;
    int i;
    
    /* Search for an existing entry with same trigger that owns helpers */
    hash_for_each(pt_hash_table, i, entry, hnode) {
        if (entry->owns_helpers &&
            entry->trigger_proto == trigger_proto &&
            entry->trigger_start == trigger_start &&
            entry->trigger_end == trigger_end &&
            entry->ifindex == ifindex) {
            return entry;
        }
    }
    return NULL;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
struct nf_conntrack_helper **helper_ptr;
#endif
/* Helper registration for a PT entry */
static int nat_pt_helper_register(struct pt_entry *entry)
{
    struct nf_conntrack_helper *h;
    struct pt_entry *owner;
    int port, helper_num = 0, registered = 0;
    int ret = 0;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
    int i=0;
#endif

    if (entry->helpers) {
        pr_err("nf_nat_pt: entry %d already has helpers\n", entry->idx);
        return -EEXIST;
    }

    /* Check if helpers already exist for this trigger port */
    owner = find_existing_helper_owner(entry->trigger_proto, entry->trigger_start,
                                        entry->trigger_end, entry->ifindex);
    if (owner) {
        pr_debug("nf_nat_pt: Reusing existing helpers from entry %d for trigger %d:%hu-%hu\n",
                owner->idx, entry->trigger_proto, entry->trigger_start, entry->trigger_end);
        entry->helpers = owner->helpers;
        entry->helper_count = owner->helper_count;
        entry->owns_helpers = false;  /* This entry doesn't own the helpers */
        return 0;  /* Success - using shared helpers */
    }

    /* No existing helpers - register new ones */
    pr_debug("nf_nat_pt: Registering NEW helpers for trigger %d:%hu-%hu\n",
            entry->trigger_proto, entry->trigger_start, entry->trigger_end);

    /* Calculate how many helper structures needed for this entry */
    for (port = entry->trigger_start; port <= entry->trigger_end; port++) {
        /* Don't register known ports */
        if (check_port(port, entry->trigger_proto)) {
            pr_debug("nf_nat_pt: skipping port %hu (already registered by other module)\n",
                  port);
           continue;
        }
        
        if (entry->trigger_proto == PT_PROTO_TCP || 
            entry->trigger_proto == PT_PROTO_UDP)
            helper_num++;
        else if (entry->trigger_proto == PT_PROTO_ALL)
            helper_num += 2;
        else {
            pr_err("nf_nat_pt: unknown protocol %d\n", entry->trigger_proto);
            return -EINVAL;
        }
    }
    
    if (helper_num == 0) {
        pr_warn("nf_nat_pt: no helpers to register (all ports in use)\n");
        return -EBUSY;
    }

    h = kzalloc(helper_num * sizeof(*h), GFP_KERNEL);
    if (!h) {
        pr_err("nf_nat_pt: OOM allocating %d helpers\n", helper_num);
        return -ENOMEM;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
    helper_ptr = kzalloc(helper_num * sizeof(h), GFP_KERNEL);
    if (!helper_ptr) {
        pr_err("nf_nat_pt: OOM allocating %d helpers\n", helper_num);
        return -ENOMEM;
    }
#endif

    entry->helpers = h;
    entry->helper_count = 0;  /* Track actually registered helpers */

    for (port = entry->trigger_start; port <= entry->trigger_end; port++) {
        if (check_port(port, entry->trigger_proto))
           continue;

        if (entry->trigger_proto == PT_PROTO_TCP) {
            nf_ct_helper_init(h, AF_INET, IPPROTO_TCP, "tcp",
#if LINUX_VERSION_CODE < KERNEL_VERSION(7,3,0)
                              0, port, port,
#endif
                              &pt_exp_policy, 1, help, NULL, THIS_MODULE);
        } else if (entry->trigger_proto == PT_PROTO_UDP) {
            nf_ct_helper_init(h, AF_INET, IPPROTO_UDP, "udp",
#if LINUX_VERSION_CODE < KERNEL_VERSION(7,3,0)
                              0, port, port,
#endif
                              &pt_exp_policy, 1, help, NULL, THIS_MODULE);
        } else if (entry->trigger_proto == PT_PROTO_ALL) {
            /* Register TCP helper */
            nf_ct_helper_init(h, AF_INET, IPPROTO_TCP, "tcp",
#if LINUX_VERSION_CODE < KERNEL_VERSION(7,3,0)
                              0, port, port,
#endif
                              &pt_exp_policy, 1, help, NULL, THIS_MODULE);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
            ret = nf_conntrack_helper_register(h, &helper_ptr[i]);
            i++;
#else
            ret = nf_conntrack_helper_register(h);
#endif
            if (ret < 0) {
                pr_err("nf_nat_pt: register helper tcp-%d failed: %d\n", port, ret);
                goto err_cleanup;
            }
            atomic_inc(&total_outport_cnt);
            registered++;
            entry->helper_count++;
            h++;

            /* Register UDP helper */
            nf_ct_helper_init(h, AF_INET, IPPROTO_UDP, "udp",
#if LINUX_VERSION_CODE < KERNEL_VERSION(7,3,0)
                              0, port, port,
#endif
                              &pt_exp_policy, 1, help, NULL, THIS_MODULE);
        }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(7,2,0)
        ret = nf_conntrack_helper_register(h, &helper_ptr[i]);
        i++;
#else
        ret = nf_conntrack_helper_register(h);
#endif
        if (ret < 0) {
            pr_err("nf_nat_pt: register helper %s failed: %d\n", h->name, ret);
            goto err_cleanup;
        }
        atomic_inc(&total_outport_cnt);
        registered++;
        entry->helper_count++;
        h++;
    }           
    
    entry->owns_helpers = true;  /* This entry owns the helpers */
    pr_debug("nf_nat_pt: Successfully registered %d helpers, entry OWNS them\n", registered);
    
    return 0;

err_cleanup:
    /* Unregister only the helpers that were successfully registered */
    h = entry->helpers;
    while (registered > 0) {
        if (!hlist_unhashed(&h->hnode)) {
            nf_conntrack_helper_unregister(h);
            atomic_dec(&total_outport_cnt);
            registered--;
        }
        h++;
    }
    kfree(entry->helpers);
    entry->helpers = NULL;
    entry->helper_count = 0;
    entry->owns_helpers = false;
    return ret;
}

/* Helper unregistration for a PT entry */
static void nat_pt_helper_unregister(struct pt_entry *entry)
{
    struct nf_conntrack_helper *h;
    struct pt_entry *other;
    int i, j;
    bool still_in_use = false;

    if (!entry->helpers || entry->helper_count == 0)
        return;

    /* If this entry doesn't own the helpers, just clear the pointer */
    if (!entry->owns_helpers) {
        pr_debug("nf_nat_pt: Entry %d shares helpers, not unregistering\n", entry->idx);
        entry->helpers = NULL;  /* Clear pointer but don't free */
        entry->helper_count = 0;
        return;
    }

    /* This entry owns the helpers - check if any OTHER entries still reference them */
    hash_for_each(pt_hash_table, j, other, hnode) {
        if (other != entry && other->helpers == entry->helpers) {
            still_in_use = true;
            pr_debug("nf_nat_pt: Entry %d still uses helpers from entry %d, not unregistering\n",
                    other->idx, entry->idx);
            break;
        }
    }

    if (still_in_use) {
        /* Transfer ownership to another entry that's using these helpers */
        hash_for_each(pt_hash_table, j, other, hnode) {
            if (other != entry && other->helpers == entry->helpers && !other->owns_helpers) {
                other->owns_helpers = true;
                pr_debug("nf_nat_pt: Transferring helper ownership from entry %d to entry %d\n",
                        entry->idx, other->idx);
                break;
            }
        }
        /* Clear this entry's ownership flag and pointer */
        entry->owns_helpers = false;
        entry->helpers = NULL;
        entry->helper_count = 0;
        return;
    }

    /* No other entries using these helpers - safe to unregister */
    pr_debug("nf_nat_pt: Entry %d OWNS helpers, no other entries using them, unregistering\n", 
            entry->idx);

    for (i = 0, h = entry->helpers; i < entry->helper_count; i++, h++) {
        if (!hlist_unhashed(&h->hnode)) {
            nf_conntrack_helper_unregister(h);
            atomic_dec(&total_outport_cnt);
        }
    }
    
    kfree(entry->helpers);
    entry->helpers = NULL;
    entry->helper_count = 0;
    entry->owns_helpers = false;
}

/* seq_file iterator for /proc entry - uses RCU for lock-free reads */
static void *pt_seq_start(struct seq_file *s, loff_t *pos)
{
    rcu_read_lock();
    
    /* We use a single "iteration" to show all entries */
    if (*pos == 0)
        return (void *)1;  /* Non-NULL to trigger show() */
    
    return NULL;  /* End of iteration */
}

static void *pt_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
    (*pos)++;
    return NULL;  /* Only one iteration needed */
}

static void pt_seq_stop(struct seq_file *s, void *v)
{
    rcu_read_unlock();
}

static int pt_seq_show(struct seq_file *s, void *v)
{
    struct pt_entry *entry;
    int i;
    
    /* Print header */
    seq_printf(s, "idx: trigger port(protocol,start,end) : "
                  "open port(protocol,start,end)        intf\n");
    
    /* Show all entries - use RCU-safe iteration */
    hash_for_each_rcu(pt_hash_table, i, entry, hnode) {
        seq_printf(s, "%3d:             %2d %6d %6d              %2d %6d %6d                %s\n",
                   entry->idx,
                   entry->trigger_proto, entry->trigger_start, entry->trigger_end,
                   entry->open_proto, entry->open_start, entry->open_end,
                   entry->ifname[0] ? entry->ifname : "any");
    }
    
    /* Print summary */
    seq_printf(s, "Registered helper count = %d, total entry count = %d\n",
               atomic_read(&total_outport_cnt), atomic_read(&entry_count));
    
    return 0;
}

static const struct seq_operations pt_seq_ops = {
    .start = pt_seq_start,
    .next  = pt_seq_next,
    .stop  = pt_seq_stop,
    .show  = pt_seq_show,
};

static int pt_proc_open(struct inode *inode, struct file *file)
{
    return seq_open(file, &pt_seq_ops);
}

/* Add a new PT entry to hash table */
static int pt_add_entry(int trigger_proto, int trigger_start, int trigger_end,
                        int open_proto, int open_start, int open_end,
                        const char *ifname)
{
    struct pt_entry *entry;
    struct net_device *dev = NULL;
    int ifindex = 0;
    int ret;
    u32 hash;
    int range_size;
    
    /* Validate port ranges */
    ret = validate_port_range(trigger_start, trigger_end, trigger_proto, "trigger");
    if (ret < 0)
        return ret;
        
    ret = validate_port_range(open_start, open_end, open_proto, "open");
    if (ret < 0)
        return ret;
    
    /* Check total port count limits */
    range_size = trigger_end - trigger_start + 1;
    if (trigger_proto == PT_PROTO_ALL)
        range_size *= 2;
        
    if (atomic_read(&total_outport_cnt) + range_size > PT_MAX_PORTS) {
        pr_err("nf_nat_pt: would exceed max ports (%d), current=%d\n",
               PT_MAX_PORTS, atomic_read(&total_outport_cnt));
        return -ENOSPC;
    }
    
    range_size = open_end - open_start + 1;
    if (atomic_read(&total_inport_cnt) + range_size > PT_MAX_EXPECTED) {
        pr_err("nf_nat_pt: would exceed max expected (%d), current=%d\n",
               PT_MAX_EXPECTED, atomic_read(&total_inport_cnt));
        return -ENOSPC;
    }
    
    /* Check entry count limit */
    if (atomic_read(&entry_count) >= PT_MAX_ENTRIES) {
        pr_err("nf_nat_pt: max entries (%d) reached\n", PT_MAX_ENTRIES);
        return -ENOSPC;
    }
    
    /* Resolve interface name to index if provided */
    if (ifname && ifname[0]) {
        dev = dev_get_by_name(&init_net, ifname);
        if (!dev) {
            pr_warn("nf_nat_pt: interface %s not found, using any interface\n", ifname);
            ifindex = 0;
        } else {
            ifindex = dev->ifindex;
            dev_put(dev);
        }
    }
    
    /* Allocate new entry */
    entry = kzalloc(sizeof(*entry), GFP_KERNEL);
    if (!entry)
        return -ENOMEM;
    
    /* Initialize entry */
    entry->trigger_proto = trigger_proto;
    entry->trigger_start = trigger_start;
    entry->trigger_end = trigger_end;
    entry->open_proto = open_proto;
    entry->open_start = open_start;
    entry->open_end = open_end;
    entry->ifindex = ifindex;
    entry->idx = atomic_read(&entry_count);
    atomic_set(&entry->refcnt, 1);
    INIT_HLIST_NODE(&entry->hnode);
    entry->owns_helpers = false;  /* Will be set by helper registration */
    
    if (ifname && ifname[0])
        strscpy(entry->ifname, ifname, IFNAMSIZ);
    else
        entry->ifname[0] = '\0';
    
    /* Register helpers BEFORE adding to hash table */
    ret = nat_pt_helper_register(entry);
    if (ret < 0) {
        pr_err("nf_nat_pt: failed to register helpers: %d\n", ret);
        kfree(entry);
        return ret;
    }
    
    /* Add to hash table under lock - use hash_add_rcu for DEFINE_HASHTABLE */
    spin_lock_bh(&pt_lock);
    
    /* For port ranges, we add the entry to the hash bucket of the START port */
    /* The lookup will iterate through buckets and check ranges */
    if (trigger_proto & PT_PROTO_TCP) {
        hash = pt_hash_port(trigger_start, PT_PROTO_TCP);
        hash_add_rcu(pt_hash_table, &entry->hnode, hash);
    } else if (trigger_proto & PT_PROTO_UDP) {
        hash = pt_hash_port(trigger_start, PT_PROTO_UDP);
        hash_add_rcu(pt_hash_table, &entry->hnode, hash);
    } else {
        pr_err("nf_nat_pt: unknown protocol\n");
        kfree(entry);
        spin_unlock_bh(&pt_lock);
        return ret;
    }
    
    atomic_inc(&entry_count);
    atomic_add(open_end - open_start + 1, &total_inport_cnt);
    
    spin_unlock_bh(&pt_lock);
    
    pr_debug("nf_nat_pt: added entry %d: trigger %d:%hu-%hu open %d:%hu-%hu if=%s\n",
            entry->idx, trigger_proto, trigger_start, trigger_end,
            open_proto, open_start, open_end,
            entry->ifname[0] ? entry->ifname : "any");
    
    return 0;
}

/* Delete a PT entry from hash table */
static int pt_del_entry(int trigger_proto, int trigger_start, int trigger_end,
                        int open_proto, int open_start, int open_end)
{
    struct pt_entry *entry;
    int i;
    bool found = false;
    int entry_idx = -1;
    
    spin_lock_bh(&pt_lock);
    
    /* Find matching entry */
    hash_for_each(pt_hash_table, i, entry, hnode) {
        if (entry->trigger_proto == trigger_proto &&
            entry->trigger_start == trigger_start &&
            entry->trigger_end == trigger_end &&
            entry->open_proto == open_proto &&
            entry->open_start == open_start &&
            entry->open_end == open_end) {
            
            /* Save index for logging outside spinlock */
            entry_idx = entry->idx;
            
            /* Remove from hash table */
            hash_del_rcu(&entry->hnode);
            found = true;
            
            atomic_dec(&entry_count);
            atomic_sub(open_end - open_start + 1, &total_inport_cnt);
            
            break;
        }
    }
    
    spin_unlock_bh(&pt_lock);
    
    if (!found) {
        pr_err("nf_nat_pt: entry not found for deletion\n");
        return -ENOENT;
    }
    
    /* Log outside spinlock */
    pr_debug("nf_nat_pt: deleted entry %d\n", entry_idx);
    
    /* Unregister helpers */
    nat_pt_helper_unregister(entry);
    
    /* Free entry after RCU grace period */
    call_rcu(&entry->rcu, pt_entry_free_rcu);
    
    return 0;
}

static ssize_t nat_pt_write_proc(struct file *f, const char __user *buf, 
                                  size_t cnt, loff_t *pos)
{
    char input[64], intf[IFNAMSIZ];
    char op;
    int argc;
    int trigger[3], open[3];
    int ret;

    /* Ensure cnt is within the bounds of the input buffer */
    if (cnt >= sizeof(input)) {
        pr_err("nf_nat_pt: input too long (%zu bytes, max %zu)\n", 
               cnt, sizeof(input) - 1);
        return -EINVAL;
    }

    /* Copy data from user space to kernel space */
    if (copy_from_user(input, buf, cnt))
        return -EFAULT;

    /* Null-terminate the input buffer */
    input[cnt] = '\0';

    /* Initialize intf to empty string */
    intf[0] = '\0';

    /* Parse the input string */
    argc = sscanf(input, "%c %d %d %d %d %d %d %15s\n", 
                  &op, &trigger[0], &trigger[1], &trigger[2], 
                  &open[0], &open[1], &open[2], intf);
    
    if (argc < 2) {
        pr_err("nf_nat_pt: invalid input\n");
        goto usage;
    }

    /* Validate operation */
    if (op != 'a' && op != 'd' && op != 'c') {
        pr_err("nf_nat_pt: unknown op=%c (use a=add, d=del, c=count)\n", op);
        return -EINVAL;
    }
    
    if (op == 'c') {
        /* Count operation - show helper count for a port */
        struct pt_entry *entry;
        int count = 0;
        int i;
        
        if (argc < 3) {
            pr_err("nf_nat_pt: count requires protocol and port\n");
            goto usage;
        }
        
        rcu_read_lock();
        hash_for_each_rcu(pt_hash_table, i, entry, hnode) {
            if ((trigger[0] == entry->trigger_proto || 
                 entry->trigger_proto == PT_PROTO_ALL) &&
                trigger[1] >= entry->trigger_start &&
                trigger[1] <= entry->trigger_end) {
                count++;
            }
        }
        rcu_read_unlock();
        
        printk(KERN_DEBUG "nf_nat_pt: ct helper %s-%d count=%d\n",
                trigger[0] == 1 ? "tcp" : "udp", trigger[1], count);
        return cnt;
    }

    /* Add/delete operations need full parameters */
    if (argc < 7) {
        pr_err("nf_nat_pt: %s requires 7 parameters\n", 
               op == 'a' ? "add" : "delete");
        goto usage;
    }
    
    /* Validate protocol */
    if (trigger[0] <= 0 || trigger[0] > PT_PROTO_ALL ||
        open[0] <= 0 || open[0] > PT_PROTO_ALL) {
        pr_err("nf_nat_pt: invalid protocol (use 1=TCP, 2=UDP, 3=BOTH)\n");
        return -EINVAL;
    }

    /* Add entry */
    if (op == 'a') {
        ret = pt_add_entry(trigger[0], trigger[1], trigger[2],
                          open[0], open[1], open[2],
                          argc == 8 ? intf : NULL);
        if (ret < 0)
            return ret;
            
    } else if (op == 'd') {
        /* Delete entry */
        ret = pt_del_entry(trigger[0], trigger[1], trigger[2],
                          open[0], open[1], open[2]);
        if (ret < 0)
            return ret;
    }

    return cnt;

usage:
    pr_info("nf_nat_pt: Usage:\n");
    pr_info("  Add:    echo a proto start end proto start end [iface] > /proc/net/nf_nat_pt\n");
    pr_info("  Delete: echo d proto start end proto start end > /proc/net/nf_nat_pt\n");
    pr_info("  Count:  echo c proto port > /proc/net/nf_nat_pt\n");
    pr_info("  Protocol: 1=TCP, 2=UDP, 3=BOTH\n");
    return -EINVAL;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0))
static struct proc_ops proc_fops = {
    .proc_open    = pt_proc_open,
    .proc_read    = seq_read,
    .proc_write   = nat_pt_write_proc,
    .proc_lseek   = seq_lseek,
    .proc_release = seq_release,
};
#else
static struct file_operations proc_fops = {
    .owner      = THIS_MODULE,
    .open       = pt_proc_open,
    .read       = seq_read,
    .write      = nat_pt_write_proc,
    .llseek     = seq_lseek,
    .release    = seq_release,
};
#endif

static void nat_pt_init_proc(void)
{
    struct proc_dir_entry *p;

    p = proc_create("nf_nat_pt", 0644, init_net.proc_net, &proc_fops);
    if (!p)
        pr_err("nf_nat_pt: failed to create /proc/net/nf_nat_pt\n");
}

static void nat_pt_cleanup_proc(void)
{
    remove_proc_entry("nf_nat_pt", init_net.proc_net);
}

static void fini(void)
{
    struct pt_entry *entry;
    struct hlist_node *tmp;
    int i;

    /* Remove all entries */
    spin_lock_bh(&pt_lock);
    hash_for_each_safe(pt_hash_table, i, tmp, entry, hnode) {
        hash_del_rcu(&entry->hnode);
        nat_pt_helper_unregister(entry);
        call_rcu(&entry->rcu, pt_entry_free_rcu);
    }
    spin_unlock_bh(&pt_lock);
    
    /* Wait for RCU grace period */
    rcu_barrier();
    
    nat_pt_cleanup_proc();
    
    pr_debug("nf_nat_pt: module unloaded\n");
}

static int __init init(void)
{
    /* Initialize hash table */
    hash_init(pt_hash_table);
    
    /* Init proc file */
    nat_pt_init_proc();
    
    pr_debug("nf_nat_pt: module loaded\n");
    
    return 0;
}

MODULE_AUTHOR("Eddie Shi <eddieshi@broadcom.com>");
MODULE_DESCRIPTION("Netfilter Conntrack helper for PT");
MODULE_LICENSE("GPL");

module_init(init);
module_exit(fini);


