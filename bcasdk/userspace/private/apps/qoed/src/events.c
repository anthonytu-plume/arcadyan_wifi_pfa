/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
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
#include <errno.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/timerfd.h>
#include <sys/inotify.h>
#include <limits.h>
#include <time.h>
#include <qoed_local.h>
#include <tables.h>

/* --- variables --- */
DEFINE_LIST(events);
static int epfd;
static pthread_t events_epoll;

/* --- functions --- */
static void *events_epoll_thread(void *arg __maybe_unused)
{
	struct epoll_event ev;
	struct event_inst *inst;
	u64 res;
	int ret;

	debug("event thread started\n");
	while (!qoedrt.quit) {
		memset(&ev, 0, sizeof(ev));
		ret = epoll_wait(epfd, &ev, 1, POLL_TIMEOUT_MS);
		if (ret == 0)
			continue;

		if (ret < 0) {
			if (errno == EINTR)
				continue;
			warn("epoll wait failure errno %d (%s)\n", errno,
			     strerror(errno));
			break;
		}

		pthread_mutex_lock(&events.lock);
		inst = ev.data.ptr;
		if (list_empty(&inst->node))
			goto unlock_continue;
		get(event_inst, inst);
		pthread_mutex_unlock(&events.lock);

		if (inst->flags & EVENT_READ_ON_WAKE) {
			ret = read(inst->fd, &res, sizeof(res));
			if (ret == -1) {
				if (errno == ECANCELED)
					ret = 0;
			} else {
				ret = inst->handler(inst);
			}
		} else {
			ret = inst->handler(inst);
		}

		pthread_mutex_lock(&events.lock);
		/* coverity[use] - inst fields are immutable after creation, protected by refcount */
		put(event_inst, inst);
unlock_continue:
		pthread_mutex_unlock(&events.lock);

		if (ret)
			break;
	}
	debug("event thread done\n");

	return NULL;
}

int events_init(void)
{
	int ret;

	INIT_LIST_HEAD(&events.head);

	epfd = epoll_create1(0);
	if (epfd == -1) {
		ret = -1;
		err("epoll_create errno %d\n", errno);
		goto exit;
	}

	ret = pthread_create(&events_epoll, NULL, events_epoll_thread, NULL);
	if (ret) {
		err("failed to create events epoll thread %d\n", ret);
		goto exit_epfd;
	}

	return 0;

exit_epfd:
	close(epfd);
exit:
	return ret;
}

struct event_inst *event_alloc(int fd, int (*cb)(struct event_inst *inst),
			       void *data, unsigned int flags)
{
	struct event_inst *event;

	event = zalloc(sizeof(*event));
	if (!event)
		return NULL;

	event->handler = cb;
	event->data = data;
	event->fd = fd;
	event->flags = flags;

	get(event_inst, event);

	return event;
}

void event_free(struct event_inst *inst)
{
	put(event_inst, inst);
}

struct event_inst
*__event_create(int clockid, int clockflags, struct itimerspec *ts,
		int timerflags, int (*cb)(struct event_inst *inst), void *data)
{
	struct event_inst *event;
	int fd;

	fd = timerfd_create(clockid, clockflags);
	if (fd < 0) {
		err("timer_fd_create errno %s\n", strerror(errno));
		return NULL;
	}

	if (timerfd_settime(fd, timerflags, ts, NULL) < 0) {
		err("timerfd_settime %s\n", strerror(errno));
		close(fd);
		return NULL;
	}

	event = event_alloc(fd, cb, data, EVENT_READ_ON_WAKE);
	if (!event) {
		close(fd);
		return NULL;
	}

	event_register(event);

	return event;
}

DEFINE_OB_REFCOUNT(event_inst, struct event_inst, NULL);

struct event_inst *event_create_interval(int clockid, int clockflags,
					 u64 sec, long nsec,
					 int (*cb)(struct event_inst *inst),
					 void *data)
{
	struct itimerspec ts = {};
	struct timespec curr;

	clock_gettime(clockid, &curr);

	ts.it_interval.tv_sec = sec;
	ts.it_interval.tv_nsec = nsec;
	ts.it_value.tv_sec = curr.tv_sec + sec;
	ts.it_value.tv_nsec = nsec;

	return __event_create(clockid, clockflags, &ts, TFD_TIMER_ABSTIME, cb,
			      data);
}

void events_exit(void)
{
	struct event_inst *ti, *tmp;
	int ret;

	debug("waiting for events...\n");
	ret = pthread_join(events_epoll, NULL);
	if (ret)
		err("pthread_join for events_epoll ret %d\n", ret);

	/* clear both the events and watchers list */
	pthread_mutex_lock(&events.lock);
	list_for_each_entry_safe(ti, tmp, &events.head, node) {
		list_del_init(&ti->node);
		put(event_inst, ti);
	}
	pthread_mutex_unlock(&events.lock);

	close(epfd);
	debug("events exited\n");
}

int event_register(struct event_inst *inst)
{
	struct epoll_event ev;
	int ret;

	ev.events = EPOLLIN;
	ev.data.ptr = inst;

	pthread_mutex_lock(&events.lock);

	ret = epoll_ctl(epfd, EPOLL_CTL_ADD, inst->fd, &ev);
	if (ret == -1) {
		err("event register failing errno %s\n", strerror(errno));
		goto out;
	}
	INIT_LIST_HEAD(&inst->node);
	list_add(&inst->node, &events.head);

out:
	pthread_mutex_unlock(&events.lock);

	return ret;
}

int event_deregister(struct event_inst *inst)
{
	struct epoll_event ev;
	int ret;

	ev.events = EPOLLIN;
	ev.data.ptr = inst;

	ret = epoll_ctl(epfd, EPOLL_CTL_DEL, inst->fd, &ev);

	if (ret == -1) {
		err("event de-register failing errno %s fd %d\n",
		    strerror(errno), inst->fd);
	}

	pthread_mutex_lock(&events.lock);
	if (!list_empty(&inst->node))
		list_del_init(&inst->node);
	pthread_mutex_unlock(&events.lock);

	return ret;
}
