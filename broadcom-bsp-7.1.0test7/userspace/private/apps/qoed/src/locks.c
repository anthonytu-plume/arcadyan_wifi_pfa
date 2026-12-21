/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <pthread.h>
#include <unistd.h>
#include <qoed_local.h>
#include <locks.h>

//#define LOCK_DEBUG

#undef pthread_mutex_lock
#undef pthread_mutex_unlock
#undef pthread_mutex_t

#if defined(LOCK_DEBUG)
struct lock_track {
	int tid;
	const char *func;
	int line;
	int depth;
	struct qoed_pthread_mutex *locks[20];
};

struct lock_order {
	int tid;
	const char *func;
	int line;
	struct qoed_pthread_mutex *a;
	struct qoed_pthread_mutex *b;
	struct list_head node;
};

static struct lock_track lock_tracks[20] = {};
static pthread_mutex_t lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
static LIST_HEAD(orders);

static struct lock_track *find_lock_track(int tid)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(lock_tracks); i++) {
		if (lock_tracks[i].tid == tid)
			return &lock_tracks[i];
	}
	for (i = 0; i < ARRAY_SIZE(lock_tracks); i++) {
		if (lock_tracks[i].tid)
			continue;

		lock_tracks[i].tid = tid;
		return &lock_tracks[i];
	}

	err("ran out of lock tracks space\n");

	return NULL;
}

static struct lock_order
*__find_order(struct qoed_pthread_mutex *a, struct qoed_pthread_mutex *b)
{
	struct lock_order *o;

	list_for_each_entry(o, &orders, node) {
		if (o->a == a && o->b == b)
			return o;
	}

	return NULL;
}

static struct lock_order *find_order(struct qoed_pthread_mutex *a,
				     struct qoed_pthread_mutex *b)
{
	struct lock_order *o;

	pthread_mutex_lock(&lock);
	o = __find_order(a, b);
	pthread_mutex_unlock(&lock);

	return o;
}

static struct lock_order *find_or_alloc_order(struct qoed_pthread_mutex *a,
					      struct qoed_pthread_mutex *b)
{
	struct lock_order *o;

	pthread_mutex_lock(&lock);
	o = __find_order(a, b);
	if (o)
		goto out;

	o = zalloc(sizeof(*o));
	o->a = a;
	o->b = b;
	INIT_LIST_HEAD(&o->node);
	list_add(&o->node, &orders);

out:
	pthread_mutex_unlock(&lock);
	return o;
}

static void check_order(struct lock_track *track)
{
	struct lock_order *o;
	int i;

	if (track->depth < 2)
		return;

	for (i = 0; i < track->depth - 1; i++) {
		struct qoed_pthread_mutex *a, *b;

		a = track->locks[i];
		b = track->locks[track->depth - 1];

		if (a == b)
			continue;

		o = find_order(b, a);
		if (o) {
			err("----------------------\n");
			err("LOCK ORDER INVERSION\n");
			err("%s -> %s from tid %d at %s [%d]\n", a->name,
			    b->name, track->tid, track->func, track->line);
			err("previously taken as %s -> %s from tid %d at %s [%d]\n",
			    b->name, a->name, o->tid, o->func, o->line);
			err("----------------------\n");
		} else {
			o = find_or_alloc_order(track->locks[i],
						track->locks[track->depth - 1]);
			o->tid = track->tid;
			o->func = track->func;
			o->line = track->line;
		}
	}
}

void qoed_pthread_mutex_lock(struct qoed_pthread_mutex *lock, const char *name,
			     const char *func, int line)
{
	struct timespec to;
	long lock_time;
	int ret = 0;
	int tid = gettid();
	struct lock_track *track = find_lock_track(tid);

	clock_gettime(CLOCK_REALTIME, &to);
	lock_time = to.tv_sec;
	to.tv_sec += 5;

	if (lock->tid != tid && lock->count) {
		debug("%s attempt lock (%d) %s [%d] tid %d, currently held by %s [%d] tid %d\n",
		      name, lock->count, func, line, tid, lock->func,
		      lock->line, lock->tid);
	}
	ret = pthread_mutex_timedlock(&lock->mutex, &to);
	if (!ret)
		goto out;
	clock_gettime(CLOCK_REALTIME, &to);
	warn("Retrying after %ld sec\n", to.tv_sec - lock_time);
	to.tv_sec += 5;
	ret = pthread_mutex_timedlock(&lock->mutex, &to);
	if (!ret)
		goto out;

	err("pthread_mutex_timedlock returned %d\n", ret);
	err_cont("*** %s -- possible dead lock detected!\n", lock->name);
	err_cont("*** %s [%d] tid %d\n", func, line, tid);
	err_cont("*** Last locked by %s [%d] tid %d\n", lock->func, lock->line,
		 lock->tid);
	usleep(10 * 1000 * 1000);
	log_stop(&qoedcfg.log.main);
	abort();

out:
	lock->count++;
	lock->name = name;
	lock->func = func;
	lock->line = line;
	lock->tid = tid;

	if (track) {
		track->tid = tid;
		track->func = func;
		track->line = line;
		if (track->depth < ARRAY_SIZE(track->locks))
			track->locks[track->depth] = lock;
		track->depth++;
		check_order(track);
	}

	debug("%s locked (%d) from %s [%d] tid %d\n", name, lock->count, func,
	      line, lock->tid);
}

void qoed_pthread_mutex_unlock(struct qoed_pthread_mutex *lock,
			       const char *name, const char *func, int line)
{
	int tid = gettid();
	struct lock_track *track = find_lock_track(tid);

	if (track)
		track->depth--;

	lock->count--;
	debug("%s unlocked (%d) from %s [%d] tid %d\n", name, lock->count,
	      func, line, lock->tid);
	pthread_mutex_unlock(&lock->mutex);
}
#else /* !defined(LOCK_DEBUG) */
void qoed_pthread_mutex_lock(struct qoed_pthread_mutex *lock, const char *name,
			     const char *func, int line)
{
	pthread_mutex_lock(&lock->mutex);
}

void qoed_pthread_mutex_unlock(struct qoed_pthread_mutex *lock,
			       const char *name, const char *func, int line)
{
	pthread_mutex_unlock(&lock->mutex);
}
#endif
