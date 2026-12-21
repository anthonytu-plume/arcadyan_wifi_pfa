/*
<:copyright-BRCM:2025:DUAL/GPL:standard

   Copyright (c) 2025 Broadcom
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

/*
 *******************************************************************************
 * File Name : fpi_event.c
 *
 *******************************************************************************
 */

#include <linux/netdevice.h>
#include <linux/list.h>
#include <linux/blog.h>
#include <linux/bcm_log_mod.h>
#include <linux/bcm_log.h>

#include "fpi.h"
#include "fpi_int.h"

#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
DEFINE_SPINLOCK(FPI_EVENT_LOCK_BH);
#define FPI_EVENT_LOCK_BH()	spin_lock_bh(&FPI_EVENT_LOCK_BH)
#define FPI_EVENT_UNLOCK_BH()	spin_unlock_bh(&FPI_EVENT_LOCK_BH)
#else
#define FPI_EVENT_LOCK_BH()	do {} while (0)
#define FPI_EVENT_UNLOCK_BH()	do {} while (0)
#endif

#define FPI_EVENT_DEBUG(args...)	BCM_LOG_DEBUG(BCM_LOG_ID_FPI, ##args)
#define FPI_EVENT_INFO(args...)	BCM_LOG_INFO(BCM_LOG_ID_FPI, ##args)
#define FPI_EVENT_WARN(args...)	BCM_LOG_NOTICE(BCM_LOG_ID_FPI, ##args)
#define FPI_EVENT_ERR(args...)	BCM_LOG_ERROR(BCM_LOG_ID_FPI, ##args)

typedef struct {
	fpi_event_param_t param;
	blog_notify_async_cb_fn_t notify_cb_fn;
	void *notify_cb_data_p;
	struct list_head node;
} fpi_event_q_entry_t;

typedef struct {
	struct list_head async_event_head;
	wait_queue_head_t async_thread_wqh;
	struct task_struct *async_task;
	fpi_event_func_t event_cb;
} fpi_event_db_t;

static fpi_event_db_t fpi_event_db;

int fpi_event_notify(blog_notify_api_t notify_api, BlogNotify_t event,
		     void *net_p, unsigned long param1, unsigned long param2,
		     blog_notify_async_cb_fn_t notify_cb_fn,
		     void *notify_cb_data_p);

/*
 * Helper function to check if there's work available.
 * Must be called with FPI_EVENT_LOCK_BH held, or from wait_event context
 * where the spinlock provides the necessary memory barriers.
 */
static inline bool _fpi_event_has_work(void)
{
	return !list_empty(&fpi_event_db.async_event_head);
}

static int _fpi_event_async_thread(void *data)
{
	fpi_event_q_entry_t *q_entry_p, *tmp;
	int rc;


	while (1) {
		/*
		 * Use list_empty() as the condition instead of a separate flag.
		 * This avoids the race condition where:
		 * 1. Thread finishes processing and clears flag
		 * 2. New item is enqueued, flag is already set so no wake_up
		 * 3. Thread goes to sleep, missing the new item
		 *
		 * With list_empty(), the condition is checked atomically with
		 * the sleep by wait_event_interruptible().
		 */
		wait_event_interruptible(fpi_event_db.async_thread_wqh,
					 (_fpi_event_has_work() |
					  kthread_should_stop()));

		if (kthread_should_stop())
			return 0;

		FPI_EVENT_LOCK_BH();
		list_for_each_entry_safe(q_entry_p, tmp,
				&fpi_event_db.async_event_head, node) {
			list_del(&q_entry_p->node);

			FPI_EVENT_DEBUG("FPI event async thread handle event "
					"of type %d", q_entry_p->param.type);

			/* call the function */
			if (fpi_event_db.event_cb != NULL) {
				rc = fpi_event_db.event_cb(&q_entry_p->param);
			}
			/* should rc be handled? */

			FPI_EVENT_UNLOCK_BH();

			q_entry_p->notify_cb_fn(q_entry_p->notify_cb_data_p);

			kfree(q_entry_p);

			FPI_EVENT_LOCK_BH();
		}
		FPI_EVENT_UNLOCK_BH();
	}

	return 0;
}

static int _fpi_event_enqueue_async_call(fpi_event_param_t *event_param_p,
				  blog_notify_async_cb_fn_t notify_cb_fn,
				  void *notify_cb_data_p)
{
	fpi_event_q_entry_t *q_entry_p;

	if (notify_cb_fn == NULL) {
		return -EINVAL;
	}

	q_entry_p = kmalloc(sizeof(fpi_event_q_entry_t), GFP_ATOMIC);
	if (q_entry_p == NULL) {
		return -ENOMEM;
	}

	memcpy(&q_entry_p->param, event_param_p, sizeof(fpi_event_param_t));
	q_entry_p->notify_cb_fn = notify_cb_fn;
	q_entry_p->notify_cb_data_p = notify_cb_data_p;
	INIT_LIST_HEAD(&q_entry_p->node);
	list_add_tail(&q_entry_p->node, &fpi_event_db.async_event_head);

	FPI_EVENT_DEBUG("Adding an event of type %d to the list\n",
			event_param_p->type);

	/*
	 * Always wake up the async thread after adding an item.
	 * wake_up_interruptible() is safe to call even if the thread is
	 * already awake - it will just be a no-op in that case.
	 */
	wake_up_interruptible(&fpi_event_db.async_thread_wqh);

	return 0;
}

/* return true if successfully fill a valid FPI event. */
static bool _fpi_event_param_fill(BlogNotify_t event, void *net_p,
			   unsigned long param1, unsigned long param2,
			   fpi_event_param_t *event_param_p)
{
	bool valid_event = false;
	BlogFlushParams_t *blog_flush_params_p;

	memset(event_param_p, 0x0, sizeof(fpi_event_param_t));

	switch (event) {
	case FLUSH:
		blog_flush_params_p = (BlogFlushParams_t *)param1;
		if (blog_flush_params_p->flush_dev) {
			event_param_p->type = fpi_event_evict_by_device;
			event_param_p->dev_id = blog_flush_params_p->devid;
			valid_event = true;
			if (blog_flush_params_p->flush_meta) {
				event_param_p->type = fpi_event_evict_by_meta;
				event_param_p->meta.data_p =
					blog_flush_params_p->metadata_p;
				event_param_p->meta.func_p =
					blog_flush_params_p->func_p;
			}
		}
		if (blog_flush_params_p->flush_dstmac) {
			if (blog_flush_params_p->flush_srcmac)
				event_param_p->type = fpi_event_evict_by_mac;
			else
				event_param_p->type = fpi_event_evict_by_dstmac;
			memcpy(event_param_p->mac, blog_flush_params_p->mac,
				ETH_ALEN);
			valid_event = true;
		}
		break;
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	case UPDATE_SCOREINFO:
		event_param_p->type = fpi_event_update_scoreinfo;
		event_param_p->score_owner = net_p;
		event_param_p->score_stream_key = (uint16_t)param1;
		event_param_p->score_dcp_bitmask = (uint16_t)param2;
		valid_event = true;
		break;
	case DESTROY_FLOWTRACK:
		/* ct is still valid here; evict before kernel frees it */
		event_param_p->type = fpi_event_evict_by_score_owner;
		event_param_p->score_owner = net_p;
		valid_event = true;
		break;
#endif
	default:
		/* do nothing */
	}
	return valid_event;
}

int fpi_event_notify(blog_notify_api_t notify_api, BlogNotify_t event,
		     void *net_p, unsigned long param1, unsigned long param2,
		     blog_notify_async_cb_fn_t notify_cb_fn,
		     void *notify_cb_data_p)
{
	fpi_event_param_t fpi_event_param;
	int rc = 0;
	bool valid_event;

	FPI_EVENT_DEBUG("%d:event %d\n", __LINE__, event);

	if (event >= BLOG_NOTIFY_MAX) {
		return -EINVAL;
	}

	valid_event = _fpi_event_param_fill(event, net_p, param1, param2,
					    &fpi_event_param);
	if (valid_event == false) {
		return 0;
	}

	FPI_EVENT_LOCK_BH();
	if (notify_api == BLOG_NOTIFY_API_SYNC) {
		if (fpi_event_db.event_cb != NULL)
			rc = fpi_event_db.event_cb(&fpi_event_param);
		if (rc)
			FPI_EVENT_INFO("rc %d from event callback!\n", rc);
	} else {
		rc = _fpi_event_enqueue_async_call(&fpi_event_param,
				notify_cb_fn, notify_cb_data_p);
		if (rc == 0)
			rc = 1;
		else
			rc = 0;
	}
	FPI_EVENT_UNLOCK_BH();

	return rc;
}

static void _fpi_event_bind_blog(int enable)
{
	BlogBind_t hook_info;

	hook_info.bmap.RX_HOOK = 0;
	hook_info.bmap.TX_HOOK = 0;
	hook_info.bmap.XX_HOOK = 1;
	hook_info.bmap.QR_HOOK = 0;
	hook_info.bmap.SC_HOOK = 0;
	hook_info.bmap.SD_HOOK = 0;
	hook_info.bmap.FA_HOOK = 0;
	hook_info.bmap.FD_HOOK = 0;
	hook_info.bmap.BM_HOOK = 0;
	hook_info.bmap.HC_HOOK = 0;
	hook_info.bmap.GLC_HOOK = 0;

	if (enable)
		blog_bind(NULL, NULL, fpi_event_notify, NULL, NULL,
			  NULL, hook_info);
	else
		blog_bind(NULL, NULL, NULL, NULL, NULL, NULL, hook_info);
}

int fpi_event_register_callback(fpi_event_func_t func_p)
{
	if (func_p == NULL)
		return -EINVAL;

	FPI_EVENT_LOCK_BH();
	if (fpi_event_db.event_cb != NULL) {
		FPI_EVENT_UNLOCK_BH();
		FPI_EVENT_ERR("An existing function has been registerd!!\n");
		return -EEXIST;
	}

	fpi_event_db.event_cb = func_p;
	FPI_EVENT_UNLOCK_BH();

	_fpi_event_bind_blog(1);

	FPI_EVENT_INFO("FPI event callback is registered!");

	return 0;
}
EXPORT_SYMBOL(fpi_event_register_callback);

void fpi_event_unregister_callback(void)
{
	_fpi_event_bind_blog(0);

	FPI_EVENT_LOCK_BH();
	fpi_event_db.event_cb = NULL;
	FPI_EVENT_UNLOCK_BH();

	FPI_EVENT_INFO("FPI event callback is unregistered!");
}
EXPORT_SYMBOL(fpi_event_unregister_callback);

int __init fpi_event_init(void)
{
	memset(&fpi_event_db, 0x0, sizeof(fpi_event_db_t));
	INIT_LIST_HEAD(&fpi_event_db.async_event_head);
	init_waitqueue_head(&fpi_event_db.async_thread_wqh);

	fpi_event_db.async_task = kthread_create(_fpi_event_async_thread, NULL, "fpi_event");
	if (IS_ERR(fpi_event_db.async_task))
		return PTR_ERR(fpi_event_db.async_task);
	wake_up_process(fpi_event_db.async_task);

	return 0;
}

void fpi_event_exit(void)
{
	fpi_event_unregister_callback();

	kthread_stop(fpi_event_db.async_task);
}

