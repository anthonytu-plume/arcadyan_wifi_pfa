/*
<:copyright-BRCM:2019:DUAL/GPL:standard 

   Copyright (c) 2019 Broadcom 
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

#include <linux/types.h>
#include <linux/seq_file.h>
#include <net/netfilter/nf_conntrack.h>
#include <net/netfilter/nf_conntrack_expect.h>
#include <linux/bcm_nf_conntrack.h>
#include <linux/bcm_nf_expect.h>
#include <linux/kallsyms.h>
#include <linux/module.h>

/* --- variables --- */
static int __rcu (*bcm_event_report_hook)(int eventmask, struct nf_conn *ct,
					  u32 portid, int report);

#if IS_ENABLED(CONFIG_NF_CONNTRACK) && (LINUX_VERSION_CODE > KERNEL_VERSION(6,15,0))
/* Function pointers for nf_conntrack functions with RCU protection 
 * Only needed for kernel > 6.15 where inline functions have symbol issues
 */
struct nf_conn_acct *(__rcu *bcm_nf_conn_acct_find_fn)(const struct nf_conn *ct);
struct nf_conn_help *(__rcu *bcm_nfct_help_fn)(const struct nf_conn *ct);
struct nf_conn_nat *(__rcu *bcm_nfct_nat_fn)(const struct nf_conn *ct);

EXPORT_SYMBOL(bcm_nf_conn_acct_find_fn);
EXPORT_SYMBOL(bcm_nfct_help_fn);
EXPORT_SYMBOL(bcm_nfct_nat_fn);

/* Initialize function pointers with RCU assignment */
static void bcm_nf_conntrack_resolve_symbols(void)
{
#if IS_BUILTIN(CONFIG_NF_CONNTRACK)
	/* If nf_conntrack is built-in, use direct function pointers */
	rcu_assign_pointer(bcm_nf_conn_acct_find_fn, nf_conn_acct_find);
	rcu_assign_pointer(bcm_nfct_help_fn, nfct_help);
	rcu_assign_pointer(bcm_nfct_nat_fn, nfct_nat);
	printk(KERN_INFO "bcm_nf_conntrack: using built-in nf_conntrack functions\n");
#else
	/* If nf_conntrack is a module, resolve wrapper symbols dynamically */
	void *acct_fn = (void *)kallsyms_lookup_name("bcm_nf_conn_acct_find_wrapper");
	void *help_fn = (void *)kallsyms_lookup_name("bcm_nfct_help_wrapper");
	void *nat_fn = (void *)kallsyms_lookup_name("bcm_nfct_nat_wrapper");
	
	if (acct_fn && help_fn && nat_fn) {
		/* coverity[overrun-local] - CID 127080 - coverity misses that kallsyms_lookup_name returns a kernel VA, not a buffer pointer */
		rcu_assign_pointer(bcm_nf_conn_acct_find_fn, acct_fn);
		/* coverity[overrun-local] - CID 127080 - coverity misses that kallsyms_lookup_name returns a kernel VA, not a buffer pointer */
		rcu_assign_pointer(bcm_nfct_help_fn, help_fn);
		/* coverity[overrun-local] - CID 127080 - coverity misses that kallsyms_lookup_name returns a kernel VA, not a buffer pointer */
		rcu_assign_pointer(bcm_nfct_nat_fn, nat_fn);
		printk(KERN_INFO "bcm_nf_conntrack: resolved nf_conntrack wrapper symbols\n");
	} else {
		printk(KERN_WARNING "bcm_nf_conntrack: failed to resolve nf_conntrack wrapper symbols\n");
		/* Set to NULL for safety */
		rcu_assign_pointer(bcm_nf_conn_acct_find_fn, NULL);
		rcu_assign_pointer(bcm_nfct_help_fn, NULL);
		rcu_assign_pointer(bcm_nfct_nat_fn, NULL);
	}
#endif /* IS_BUILTIN */
}

/* Clear function pointers with RCU assignment */
static void bcm_nf_conntrack_clear_symbols(void)
{
#if !IS_BUILTIN(CONFIG_NF_CONNTRACK)
	rcu_assign_pointer(bcm_nf_conn_acct_find_fn, NULL);
	rcu_assign_pointer(bcm_nfct_help_fn, NULL);
	rcu_assign_pointer(bcm_nfct_nat_fn, NULL);
	synchronize_rcu(); /* Wait for all readers to finish */
	printk(KERN_INFO "bcm_nf_conntrack: cleared nf_conntrack symbols\n");
#endif
}

#if !IS_BUILTIN(CONFIG_NF_CONNTRACK)
/* Module notification callback for nf_conntrack module load/unload */
static int bcm_nf_conntrack_module_notify(struct notifier_block *nb,
					  unsigned long action, void *data)
{
	struct module *mod = data;
	
	if (strncmp(mod->name, "nf_conntrack", MODULE_NAME_LEN) != 0)
		return NOTIFY_DONE;
	
	switch (action) {
	case MODULE_STATE_LIVE:
		/* nf_conntrack module just loaded, resolve symbols */
		bcm_nf_conntrack_resolve_symbols();
		break;
		
	case MODULE_STATE_GOING:
		/* nf_conntrack module being unloaded, clear symbols */
		bcm_nf_conntrack_clear_symbols();
		break;
		
	default:
		break;
	}
	
	return NOTIFY_DONE;
}

static struct notifier_block bcm_nf_conntrack_module_nb = {
	.notifier_call = bcm_nf_conntrack_module_notify,
	.priority = 0,
};
#endif /* !IS_BUILTIN(CONFIG_NF_CONNTRACK) */

#endif /* IS_ENABLED(CONFIG_NF_CONNTRACK) && LINUX_VERSION_CODE > 6.15.0 */

/* --- functions --- */
void bcm_conntrack_init_end(void)
{
	unsigned long f =
		kallsyms_lookup_name("nf_conntrack_eventmask_report");

	/* coverity[overrun-local] coverity misses union with char & u64 */
	rcu_assign_pointer(bcm_event_report_hook, (void *)f);

#if IS_ENABLED(CONFIG_NF_CONNTRACK) && (LINUX_VERSION_CODE > KERNEL_VERSION(6,15,0))
	/* Initialize nf_conntrack function pointers - only for kernel > 6.15 */
	bcm_nf_conntrack_resolve_symbols();
	
#if !IS_BUILTIN(CONFIG_NF_CONNTRACK)
	/* Register for module load/unload notifications */
	register_module_notifier(&bcm_nf_conntrack_module_nb);
#endif
#endif /* IS_ENABLED(CONFIG_NF_CONNTRACK) && LINUX_VERSION_CODE > 6.15.0 */

#if IS_ENABLED(CONFIG_BCM_DPI)
	dpi_conntrack_init();
#endif
}
EXPORT_SYMBOL(bcm_conntrack_init_end);

void bcm_conntrack_cleanup_end(void)
{
	rcu_assign_pointer(bcm_event_report_hook, NULL);
	synchronize_rcu();

#if IS_ENABLED(CONFIG_NF_CONNTRACK) && (LINUX_VERSION_CODE > KERNEL_VERSION(6,15,0)) && !IS_BUILTIN(CONFIG_NF_CONNTRACK)
	/* Unregister module notifier - only for kernel > 6.15 */
	unregister_module_notifier(&bcm_nf_conntrack_module_nb);
	/* Clear function pointers */
	bcm_nf_conntrack_clear_symbols();
#endif

#if IS_ENABLED(CONFIG_BCM_DPI)
	dpi_conntrack_cleanup();
#endif
}
EXPORT_SYMBOL(bcm_conntrack_cleanup_end);

int bcm_conntrack_event(int eventmask, struct nf_conn *ct, u32 portid,
			int report)
{
	typeof(bcm_event_report_hook) fun;
	int ret = 0;

	rcu_read_lock();
	fun = rcu_dereference(bcm_event_report_hook);
	if (fun)
		ret = fun(eventmask, ct, portid, report);
	rcu_read_unlock();

	return ret;
}
EXPORT_SYMBOL_GPL(bcm_conntrack_event);

int ct_show_bcm_ext(struct seq_file *s, const struct nf_conn *ct)
{
#if defined(CONFIG_BCM_INGRESS_QOS)
	seq_printf(s, "iqprio=%u ", ct->bcm_ext.iq_prio);
#endif

#if defined(CONFIG_BCM_KF_NF_REGARDLESS_DROP)
	seq_printf(s, "swaccel=%u ", ct->bcm_ext.sw_accel_flows);
	seq_printf(s, "hwaccel=%u ", ct->bcm_ext.hw_accel_flows);
#endif

	return seq_has_overflowed(s);
}
EXPORT_SYMBOL(ct_show_bcm_ext);

#if defined(CONFIG_BLOG)
bool bcm_nf_blog_ct_is_expired(const struct nf_conn *ct)
{
	BlogCtTime_t ct_time;

	/*query the timeout status from blog */
	memset(&ct_time, 0, sizeof(ct_time));
	blog_lock();
	if (ct->bcm_ext.blog_key[BLOG_PARAM1_DIR_ORIG] != BLOG_KEY_FC_INVALID ||
	    ct->bcm_ext.blog_key[BLOG_PARAM1_DIR_REPLY] != BLOG_KEY_FC_INVALID) {
		blog_query(QUERY_FLOWTRACK, (void *)ct,
			   ct->bcm_ext.blog_key[BLOG_PARAM1_DIR_ORIG],
			   ct->bcm_ext.blog_key[BLOG_PARAM1_DIR_REPLY],
			   (unsigned long) &ct_time);
	}
	blog_unlock();

	if (ct_time.flags.valid) {
		signed long newtimeout;

		newtimeout = ct->bcm_ext.extra_jiffies - (ct_time.idle * HZ);
		/* bcm_nf_blog_ct_set_timeout() returns true if timeout is refreshed */
		if (bcm_nf_blog_ct_set_timeout((struct nf_conn *)ct, newtimeout))
			return false;
	}

	/* ct is expired (or dying / fixed-timeout) */
	return true;
}
EXPORT_SYMBOL(bcm_nf_blog_ct_is_expired);
#endif /*CONFIG_BLOG */

#if defined(CONFIG_BCM_NF_DERIVED_CONN)
DEFINE_SPINLOCK(bcm_derived_conn_lock);
EXPORT_SYMBOL(bcm_derived_conn_lock);
#endif

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
bcm_ct_event_fn bcm_hwf_ct_event_fn;
EXPORT_SYMBOL(bcm_hwf_ct_event_fn);

bcm_hwf_expect_event_t __rcu bcm_hwf_expect_event_fn;
EXPORT_SYMBOL(bcm_hwf_expect_event_fn);
#endif

#if IS_ENABLED(CONFIG_BCM_SCORE)
bcm_ct_event_fn bcm_scoretrace_ct_event_fn;
EXPORT_SYMBOL(bcm_scoretrace_ct_event_fn);
#endif

#if defined(CONFIG_BCM_KF_NETFILTER)
bcm_ct_event_fn bcm_conncount_ct_event_fn;
EXPORT_SYMBOL(bcm_conncount_ct_event_fn);
#endif

