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

/* Most of the code in this file is created using GenAI */

/*
 * bcm_skb_bcmmark_procfs.c
 *
 * Procfs interface to display SKB bcmmark bit field layout information
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/errno.h>
#include <linux/bcm_skb_defines.h>

#define PROCFS_NAME "bcm_skb_bcmmark"

/* Macro to stringify field types for automatic storage detection */
#define STRINGIFY(x) #x
#define STORAGE_TYPE(type) STRINGIFY(type)

/* Helper macro to show field info - automatically determines storage from field type 
 * 
 * The naming convention in bcm_skb_defines.h is:
 *   - Position/Bits/Mask: SKBMARK_XXX_POS, SKBMARK_XXX_BITS, SKBMARK_XXX_M
 *   - Type: YYY_TYPE (where YYY is XXX with _MARK suffix removed if present)
 * 
 * Examples:
 *   SKBMARK_Q_POS, SKBMARK_Q_BITS, SKBMARK_Q_M -> Q_TYPE
 *   SKBMARK_SQ_EN_MARK_POS, SKBMARK_SQ_EN_MARK_BITS, SKBMARK_SQ_EN_MARK_M -> SQ_EN_TYPE
 *   SKBMARK_POLICER_ID_POS, SKBMARK_POLICER_ID_BITS, SKBMARK_POLICER_ID_M -> POLICER_ID_TYPE
 */
#define SHOW_FIELD_IMPL(m, name, type_name, pos_name) \
    show_field_info(m, name, \
                   STORAGE_TYPE(type_name), \
                   pos_name##_POS, \
                   pos_name##_BITS, \
                   (unsigned long long)pos_name##_M)

/* Wrapper macros for each field - maps position macro name to type macro name */
#define SHOW_FIELD_Q(m, name)               SHOW_FIELD_IMPL(m, name, Q_TYPE, SKBMARK_Q)
#define SHOW_FIELD_Q_PRIO(m, name)          SHOW_FIELD_IMPL(m, name, Q_PRIO_TYPE, SKBMARK_Q_PRIO)
#define SHOW_FIELD_SQ_EN_MARK(m, name)      SHOW_FIELD_IMPL(m, name, SQ_EN_TYPE, SKBMARK_SQ_EN_MARK)
#define SHOW_FIELD_POLICER_ID(m, name)      SHOW_FIELD_IMPL(m, name, POLICER_ID_TYPE, SKBMARK_POLICER_ID)
#define SHOW_FIELD_FLOW_ID(m, name)         SHOW_FIELD_IMPL(m, name, FLOW_ID_TYPE, SKBMARK_FLOW_ID)
#define SHOW_FIELD_IQPRIO_MARK(m, name)     SHOW_FIELD_IMPL(m, name, IQPRIO_TYPE, SKBMARK_IQPRIO_MARK)
#define SHOW_FIELD_PORT(m, name)            SHOW_FIELD_IMPL(m, name, PORT_TYPE, SKBMARK_PORT)
#define SHOW_FIELD_IFFWAN_MARK(m, name)     SHOW_FIELD_IMPL(m, name, IFFWAN_TYPE, SKBMARK_IFFWAN_MARK)
#define SHOW_FIELD_SQ_ID_MARK(m, name)      SHOW_FIELD_IMPL(m, name, SQ_ID_TYPE, SKBMARK_SQ_ID_MARK)
#define SHOW_FIELD_POLICY_RTNG(m, name)     SHOW_FIELD_IMPL(m, name, POLICY_RTNG_TYPE, SKBMARK_POLICY_RTNG)
#define SHOW_FIELD_DROP_ELIGIBILITY(m, name) SHOW_FIELD_IMPL(m, name, DROP_ELIGIBILITY_TYPE, SKBMARK_DROP_ELIGIBILITY)
#define SHOW_FIELD_DROP_MONITOR(m, name)   SHOW_FIELD_IMPL(m, name, DROP_MONITOR_TYPE, SKBMARK_DROP_MONITOR)
#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT)
#define SHOW_FIELD_LOOPBACK(m, name)       SHOW_FIELD_IMPL(m, name, LOOPBACK_TYPE, SKBMARK_LOOPBACK)
#endif

/* Conditional display macros - only show if field matches the target storage type */
#define SHOW_FIELD_IF_MARK(m, name, type_name, pos_name) \
    do { \
        if (!is_bcmmark_field(STORAGE_TYPE(type_name))) { \
            show_field_info(m, name, STORAGE_TYPE(type_name), pos_name##_POS, pos_name##_BITS, (unsigned long long)pos_name##_M); \
        } \
    } while(0)

#define SHOW_FIELD_IF_BCMMARK(m, name, type_name, pos_name) \
    do { \
        if (is_bcmmark_field(STORAGE_TYPE(type_name))) { \
            show_field_info(m, name, STORAGE_TYPE(type_name), pos_name##_POS, pos_name##_BITS, (unsigned long long)pos_name##_M); \
        } \
    } while(0)

/* Helper to determine if a field is in bcmmark (returns 1) or mark (returns 0) */
static int is_bcmmark_field(const char *storage_type)
{
    /* If the type is uint64_t, it's stored in bcmmark */
    if (strstr(storage_type, "uint64_t")) {
        return 1;
    }
    return 0;
}

static void show_field_info(struct seq_file *m, const char *field_name, 
                           const char *storage_type, int pos, int bits, 
                           unsigned long long mask)
{
    /* Storage location is already indicated by section headers, so we don't need to show it per field */
    seq_printf(m, "  %-40s [%2d:%-2d] (%2d bits)  Mask: 0x%llx\n",
               field_name, pos + bits - 1, pos, bits, mask);
}

static int bcm_skb_bcmmark_proc_show(struct seq_file *m, void *v)
{
    seq_printf(m, "================================================================================\n");
    seq_printf(m, "                    BCM SKB BCMMARK BIT FIELD LAYOUT\n");
    seq_printf(m, "================================================================================\n\n");

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT)
    seq_printf(m, "Configuration: CONFIG_BCM_SKB_BCMMARK_SUPPORT is ENABLED\n\n");
#else
    seq_printf(m, "Configuration: CONFIG_BCM_SKB_BCMMARK_SUPPORT is DISABLED\n\n");
#endif
    
    /* Display mark fields - automatically filtered by type */
    seq_printf(m, "--- skb->mark fields (32 bits) ---\n");
    SHOW_FIELD_IF_MARK(m, "queue_priority (Q_PRIO)", Q_PRIO_TYPE, SKBMARK_Q_PRIO);
    SHOW_FIELD_IF_MARK(m, "egress_queue (Q)", Q_TYPE, SKBMARK_Q);
    SHOW_FIELD_IF_MARK(m, "service_queue_enable (SQ_EN_MARK)", SQ_EN_TYPE, SKBMARK_SQ_EN_MARK);
    SHOW_FIELD_IF_MARK(m, "policer_id (POLICER_ID)", POLICER_ID_TYPE, SKBMARK_POLICER_ID);
    SHOW_FIELD_IF_MARK(m, "flow_id (FLOW_ID)", FLOW_ID_TYPE, SKBMARK_FLOW_ID);
    SHOW_FIELD_IF_MARK(m, "iqprio_mark (IQPRIO_MARK)", IQPRIO_TYPE, SKBMARK_IQPRIO_MARK);
    SHOW_FIELD_IF_MARK(m, "port/gem_id (PORT)", PORT_TYPE, SKBMARK_PORT);
    SHOW_FIELD_IF_MARK(m, "iffwan_mark (IFFWAN_MARK)", IFFWAN_TYPE, SKBMARK_IFFWAN_MARK);
    SHOW_FIELD_IF_MARK(m, "service_queue_id (SQ_ID_MARK)", SQ_ID_TYPE, SKBMARK_SQ_ID_MARK);
    SHOW_FIELD_IF_MARK(m, "policy_routing (POLICY_RTNG)", POLICY_RTNG_TYPE, SKBMARK_POLICY_RTNG);
    SHOW_FIELD_IF_MARK(m, "drop_eligibility (DROP_ELIGIBILITY)", DROP_ELIGIBILITY_TYPE, SKBMARK_DROP_ELIGIBILITY);
    SHOW_FIELD_IF_MARK(m, "drop_monitor (DROP_MONITOR)", DROP_MONITOR_TYPE, SKBMARK_DROP_MONITOR);
    
    /* Display bcmmark fields - automatically filtered by type */
    seq_printf(m, "\n--- skb->bcmmark fields (64 bits) ---\n");
    SHOW_FIELD_IF_BCMMARK(m, "iffwan_mark (IFFWAN_MARK)", IFFWAN_TYPE, SKBMARK_IFFWAN_MARK);
    SHOW_FIELD_IF_BCMMARK(m, "iqprio_mark (IQPRIO_MARK)", IQPRIO_TYPE, SKBMARK_IQPRIO_MARK);
    SHOW_FIELD_IF_BCMMARK(m, "service_queue_enable (SQ_EN_MARK)", SQ_EN_TYPE, SKBMARK_SQ_EN_MARK);
    SHOW_FIELD_IF_BCMMARK(m, "service_queue_id (SQ_ID_MARK)", SQ_ID_TYPE, SKBMARK_SQ_ID_MARK);
    SHOW_FIELD_IF_BCMMARK(m, "policer_id (POLICER_ID)", POLICER_ID_TYPE, SKBMARK_POLICER_ID);
    SHOW_FIELD_IF_BCMMARK(m, "flow_id (FLOW_ID)", FLOW_ID_TYPE, SKBMARK_FLOW_ID);
    SHOW_FIELD_IF_BCMMARK(m, "port/gem_id (PORT)", PORT_TYPE, SKBMARK_PORT);
    SHOW_FIELD_IF_BCMMARK(m, "drop_eligibility (DROP_ELIGIBILITY)", DROP_ELIGIBILITY_TYPE, SKBMARK_DROP_ELIGIBILITY);
    SHOW_FIELD_IF_BCMMARK(m, "drop_monitor (DROP_MONITOR)", DROP_MONITOR_TYPE, SKBMARK_DROP_MONITOR);
#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT)
    SHOW_FIELD_IF_BCMMARK(m, "loopback (LOOPBACK)", LOOPBACK_TYPE, SKBMARK_LOOPBACK);
#endif

    seq_printf(m, "\n");
    seq_printf(m, "================================================================================\n");

    return 0;
}

static int bcm_skb_bcmmark_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, bcm_skb_bcmmark_proc_show, NULL);
}

static const struct proc_ops bcm_skb_bcmmark_proc_ops = {
    .proc_open    = bcm_skb_bcmmark_proc_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static struct proc_dir_entry *bcm_skb_bcmmark_proc_entry;

static int __init bcm_skb_bcmmark_procfs_init(void)
{
    bcm_skb_bcmmark_proc_entry = proc_create(PROCFS_NAME, 0444, NULL, 
                                             &bcm_skb_bcmmark_proc_ops);
    if (!bcm_skb_bcmmark_proc_entry) {
        pr_err("bcm_skb_bcmmark: Failed to create /proc/%s\n", PROCFS_NAME);
        return -ENOMEM;
    }

    pr_info("bcm_skb_bcmmark: Created /proc/%s\n", PROCFS_NAME);
    return 0;
}

static void __exit bcm_skb_bcmmark_procfs_exit(void)
{
    if (bcm_skb_bcmmark_proc_entry) {
        proc_remove(bcm_skb_bcmmark_proc_entry);
        pr_info("bcm_skb_bcmmark: Removed /proc/%s\n", PROCFS_NAME);
    }
}

module_init(bcm_skb_bcmmark_procfs_init);
module_exit(bcm_skb_bcmmark_procfs_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Broadcom");
MODULE_DESCRIPTION("Procfs interface for BCM SKB bcmmark bit field information");
MODULE_VERSION("1.0");

