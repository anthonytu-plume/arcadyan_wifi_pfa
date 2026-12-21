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
:>
*/

#include <linux/module.h>
#include <linux/types.h>
#include <linux/spinlock.h>
#include <linux/nbuff.h>
#include <linux/bcm_recycle_key.h>

#if defined(CONFIG_BCM_SUPPORT_BUFFER_CONTEXT)
struct bcm_buffer_ctxt bcm_buffer_registry[BCM_MAX_BUFFER_CONTEXT] = {0};
EXPORT_SYMBOL(bcm_buffer_registry);

static DEFINE_SPINLOCK(registry_lock);

void bcm_register_buff_ctxt(bcm_buf_layout_t layout,
                                         void *buf_metadata_p,
                                         void (*buf_metadata_display)(void *),
                                         void (*hook)(void *, unsigned long, uint32_t),
					 void *key_ptr)
{
    bcm_recycle_key_t key = {0};
    int i;

    if (!key_ptr)
    {
	pr_err("key_ptr is null\n");
	goto err_ret;
    }
    if (!hook)
    {
	pr_err("Recycle_hook is null\n");
        goto update_key_ptr_and_ret;
    }

	/*
	 * We use write-side spinlock but not on the read side as it will be very heavy on fast path.
	 * If we want to fix it cleanly, then we may use RCU locks or other synchronization mechanisms.
	 * We don't need it right now.
	*/
    spin_lock_bh(&registry_lock);

    /* Start from index 1. Index 0 is reserved for NULL / fallback */
    for (i = 1; i < BCM_MAX_BUFFER_CONTEXT; i++) {
        if (!bcm_buffer_registry[i].is_valid) {
            bcm_buffer_registry[i].layout = layout;
            bcm_buffer_registry[i].buf_metadata_p = buf_metadata_p;
            bcm_buffer_registry[i].buf_metadata_display = buf_metadata_display;
            /* coverity[overrun-local : FALSE] */
            /* coverity[false_positive] Macro expansion causes false OVERRUN */
            smp_store_release(&bcm_buffer_registry[i].recycle_func, hook);
            bcm_buffer_registry[i].is_valid = 1;

            bcm_recycle_key_set_idx(&key, i);
            bcm_recycle_key_set_layout(&key, layout == BCM_BUF_LAYOUT_BCM_PKTBUF ? 1 : 0);
            break;
        }
    }

    spin_unlock_bh(&registry_lock);

    if (i == BCM_MAX_BUFFER_CONTEXT) {
        pr_err("bcm_register_buff_ctxt: Registry full!\n");
    }

update_key_ptr_and_ret:
    *((bcm_recycle_key_t *)key_ptr) = key;
err_ret:
    return;
}
EXPORT_SYMBOL(bcm_register_buff_ctxt);

void bcm_unregister_buff_ctxt(bcm_recycle_key_t key)
{
    uint8_t idx = bcm_recycle_key_get_idx(key);

    if (idx == 0 || idx >= BCM_MAX_BUFFER_CONTEXT)
        return;

    spin_lock_bh(&registry_lock);
    /* coverity[overrun-local : FALSE] */
    /* coverity[false_positive] Macro expansion causes false OVERRUN */
    smp_store_release(&bcm_buffer_registry[idx].recycle_func, NULL);
    bcm_buffer_registry[idx].is_valid = 0;
    bcm_buffer_registry[idx].buf_metadata_p = NULL;
    bcm_buffer_registry[idx].buf_metadata_display = NULL;
    spin_unlock_bh(&registry_lock);
}
EXPORT_SYMBOL(bcm_unregister_buff_ctxt);

RecycleFuncP bcm_get_recycle_func_from_key(bcm_recycle_key_t key)
{
    uint8_t idx = bcm_recycle_key_get_idx(key);
    if (likely(idx != 0 && idx < BCM_MAX_BUFFER_CONTEXT)) {
        /* coverity[overrun-local : FALSE] */
        /* coverity[false_positive] Macro expansion causes false OVERRUN */
        return smp_load_acquire(&bcm_buffer_registry[idx].recycle_func);
    }
    return NULL;
}
EXPORT_SYMBOL(bcm_get_recycle_func_from_key);

#else /* !CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

void bcm_register_buff_ctxt(bcm_buf_layout_t layout,
                                         void *buf_metadata_p,
                                         void (*buf_metadata_display)(void *),
                                         void (*hook)(void *, unsigned long, uint32_t),
					 void *key_ptr)
{
    if (!key_ptr) {
	pr_err("key_ptr is null\n");
	return;
    }
    *((bcm_recycle_key_t *)key_ptr) = (bcm_recycle_key_t)hook;
}
EXPORT_SYMBOL(bcm_register_buff_ctxt);

#endif /* CONFIG_BCM_SUPPORT_BUFFER_CONTEXT */

void bcm_set_fkb_recycle_key(struct fkbuff *fkbp, void *key_ptr)
{
    bcm_recycle_key_t key = *((bcm_recycle_key_t *)key_ptr);
    bcm_set_recycle_key(fkbp, key);
}
EXPORT_SYMBOL(bcm_set_fkb_recycle_key);

void bcm_set_skb_recycle_key(struct sk_buff *skbp, void *key_ptr)
{
    bcm_recycle_key_t key = *((bcm_recycle_key_t *)key_ptr);
    bcm_set_recycle_key(skbp, key);
}
EXPORT_SYMBOL(bcm_set_skb_recycle_key);

void bcm_reset_fkb_recycle_key(struct fkbuff *fkbp)
{
    bcm_set_recycle_key(fkbp, BCM_NULL_RECYCLE_KEY);
}
EXPORT_SYMBOL(bcm_reset_fkb_recycle_key);

void bcm_reset_skb_recycle_key(struct sk_buff *skbp)
{
    bcm_set_recycle_key(skbp, BCM_NULL_RECYCLE_KEY);
}
EXPORT_SYMBOL(bcm_reset_skb_recycle_key);
