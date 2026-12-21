/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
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

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <trace.h>
#include <util.h>
#include "itc_msg_q.h"

#define RPC_MSG_POOL_MSG_CNT	128

static uint8_t msg_pool[sizeof(rpc_queue_msg_pool) +
		 (RPC_MSG_POOL_MSG_CNT * sizeof(rpc_queue_msg))];
static unsigned int pool_lock = SPINLOCK_UNLOCK;

void rpc_init_queue(rpc_queue *q)
{
	q->lock = SPINLOCK_UNLOCK;
	q->sema = 0;
	q->head = 0;
	q->tail = 0;
	q->limit = 0;
	q->leaky_bucket = false;
}

static void rpc_add_to_queue_tail_atomic(rpc_queue *q, rpc_queue_msg *msg)
{
	msg->next = 0;

	if (q->tail)
		q->tail->next = msg;
	else
		q->head = msg;
	q->tail = msg;
}

static rpc_queue_msg *rpc_remove_head_from_queue_atomic(rpc_queue *q)
{
	rpc_queue_msg *msg = q->head;
	if (msg) {
		q->head = msg->next;
		if (msg == q->tail)
			q->tail = msg->next;
	}
	return msg;
}

rpc_queue_msg *rpc_add_to_queue_tail(rpc_queue *q, rpc_queue_msg *msg)
{
	rpc_queue_msg *ret = NULL;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	if (q->limit && (q->sema >= q->limit)) {
		if (q->leaky_bucket) {
			rpc_add_to_queue_tail_atomic(q, msg);
			ret = rpc_remove_head_from_queue_atomic(q);
		}
		else {
			ret = msg;
		}
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
	}
	else {
		rpc_add_to_queue_tail_atomic(q, msg);
		q->sema++;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
	}
	return ret;
}



rpc_queue_msg *rpc_remove_head_from_queue(rpc_queue *q)
{
	rpc_queue_msg *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	if (--q->sema < 0) {
		q->sema = 0;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
		return NULL;	/* ctrl-c ? */
	}

	msg = rpc_remove_head_from_queue_atomic(q);
	cpu_spin_unlock_xrestore(&q->lock, exceptions);

	return msg;
}

rpc_queue_msg *rpc_try_remove_head_from_queue(rpc_queue *q)
{
	rpc_queue_msg *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	if (--q->sema < 0) {
		q->sema = 0;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
		return NULL;
	}

	msg = q->head;
	if (msg) {
		q->head = msg->next;
		if (msg == q->tail)
			q->tail = msg->next;
	}
	cpu_spin_unlock_xrestore(&q->lock, exceptions);

	return msg;
}

rpc_queue_msg *rpc_remove_xid_from_queue(rpc_queue *q, uint32_t xid)
{
	rpc_queue_msg *prev, *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	/* if there is nothing in the queue then leave */
	if (--q->sema < 0)
	{
		q->sema = 0;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
		return NULL;
	}
	msg = q->head;
	prev = NULL;
	while (msg) {
		if (rpc_qmsg_xid(msg) == xid) {
			if (prev) {
				prev->next = msg->next;
				if (q->tail == msg)
					q->tail = prev;
			}
			else {
				q->head = msg->next;
				if (q->tail == msg)
					q->tail = msg->next; /* NULL */
			}
			break;
		}
		prev = msg;
		msg = msg->next;
	}
	if (msg == NULL)
		q->sema++;
	cpu_spin_unlock_xrestore(&q->lock, exceptions);
	
	return msg;
}

rpc_queue_msg *rpc_remove_func_from_queue(rpc_queue *q, uint32_t func_idx)
{
	rpc_queue_msg *prev, *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	/* if there is nothing in the queue then leave */
	if (--q->sema < 0)
	{
		q->sema = 0;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
		return NULL;
	}
	msg = q->head;
	prev = NULL;
	while (msg) {
		if (rpc_qmsg_function(msg) == func_idx) {
			if (prev) {
				prev->next = msg->next;
				if (q->tail == msg)
					q->tail = prev;
			}
			else {
				q->head = msg->next;
				if (q->tail == msg)
					q->tail = msg->next; /* NULL */
			}
			break;
		}
		prev = msg;
		msg = msg->next;
	}
	if (msg == NULL)
		q->sema++;
	cpu_spin_unlock_xrestore(&q->lock, exceptions);

	return msg;
}

rpc_queue_msg *rpc_remove_matching_from_queue(rpc_queue *q, rpc_queue_msg *m)
{
	rpc_queue_msg *prev, *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	/* if there is nothing in the queue then leave */
	if (--q->sema < 0)
	{
		q->sema = 0;
		cpu_spin_unlock_xrestore(&q->lock, exceptions);
		return NULL;
	}
	msg = q->head;
	prev = NULL;
	while (msg) {
		if ((rpc_qmsg_function(msg) == rpc_qmsg_function(m)) &&
		    (rpc_qmsg_request(msg) == rpc_qmsg_request(m)) &&
		    (rpc_qmsg_reply(msg) == rpc_qmsg_reply(m)) &&
		    (rpc_qmsg_service(msg) == rpc_qmsg_service(m)) &&
		    (msg->msg.data[0] == m->msg.data[0]) &&
		    (msg->msg.data[1] == m->msg.data[1]) &&
		    (msg->msg.data[2] == m->msg.data[2]))	{
			if (prev) {
				prev->next = msg->next;
				if (q->tail == msg)
					q->tail = prev;
			}
			else {
				q->head = msg->next;
				if (q->tail == msg)
					q->tail = msg->next; /* NULL */
			}
			break;
		}
		prev = msg;
		msg = msg->next;
	}
	if (msg == NULL)
		q->sema++;
	cpu_spin_unlock_xrestore(&q->lock, exceptions);
	
	return msg;
}


void rpc_dump_qmsg(rpc_queue_msg *msg)
{
	if (msg) {
		EMSG("req = %p next = %p", msg, msg->next);
		rpc_dump_msg(&msg->msg);
	}
	else
		EMSG("req = NULL");
}

void rpc_dump_queue(rpc_queue *q)
{
	rpc_queue_msg *msg;
	uint32_t exceptions = cpu_spin_lock_xsave(&q->lock);

	EMSG("QUEUE count: %d", q->sema);
	EMSG("head: ");
	rpc_dump_qmsg(q->head);
	EMSG("tail: ");
	rpc_dump_qmsg(q->tail);

	msg = q->head;
	while (msg) {
		rpc_dump_qmsg(msg);
		msg = msg->next;
	}
	cpu_spin_unlock_xrestore(&q->lock, exceptions);
}

/* queue_msg pool functions */

rpc_queue_msg_pool *rpc_queue_msg_pool_create(void)
{
	int i;
	rpc_queue_msg *msg;
	rpc_queue_msg_pool *qp;
	uint32_t exceptions = cpu_spin_lock_xsave(&pool_lock);

	qp = (rpc_queue_msg_pool *)(void *)&msg_pool;
	qp->bottom = (rpc_queue_msg *)(qp + 1);
	memset(qp->bottom, 0, RPC_MSG_POOL_MSG_CNT * sizeof(rpc_queue_msg));
	qp->top = qp->bottom + RPC_MSG_POOL_MSG_CNT;
	qp->free_pool = qp->bottom;

	for (i = 0, msg = qp->free_pool; i < RPC_MSG_POOL_MSG_CNT-1; i++, msg++)
		msg->next = msg + 1;

	qp->free_cnt = RPC_MSG_POOL_MSG_CNT;
	cpu_spin_unlock_xrestore(&pool_lock, exceptions);

	return qp;
}

rpc_queue_msg *rpc_queue_msg_pool_alloc(rpc_queue_msg_pool *qp)
{
	rpc_queue_msg *msg = NULL;
	uint32_t exceptions = cpu_spin_lock_xsave(&pool_lock);

	if (--qp->free_cnt < 0) {
		qp->free_cnt = 0;
		cpu_spin_unlock_xrestore(&pool_lock, exceptions);
		return NULL;
	}
	msg = qp->free_pool;
	qp->free_pool = msg->next;
	cpu_spin_unlock_xrestore(&pool_lock, exceptions);

	return msg;
}

int rpc_queue_msg_pool_free(rpc_queue_msg_pool *qp, rpc_queue_msg *msg)
{
	uint32_t exceptions = cpu_spin_lock_xsave(&pool_lock);

	if (msg >= qp->bottom && msg < qp->top)
	{
		msg->next = qp->free_pool;
		qp->free_pool = msg;
		qp->free_cnt++;
		cpu_spin_unlock_xrestore(&pool_lock, exceptions);
		return 0;
	}
	cpu_spin_unlock_xrestore(&pool_lock, exceptions);
	EMSG("%s: msg %p does not belong in pool %p - %p",
		__func__, msg, qp->bottom, qp->top);
	return -1;
}
