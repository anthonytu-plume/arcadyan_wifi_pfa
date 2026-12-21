/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#include "timer_list.h"
#include "genutil_bcmstdlib_s.h"

int _update_fd_timeout(TimerList *list);

static inline int timespec_cmp(struct timespec *ts1, struct timespec *ts2)
{
	register int ret = 0;
	if (ts1 && ts2)
	{
		if (ts1->tv_sec == ts2->tv_sec)
			ret = (ts1->tv_nsec) > (ts2->tv_nsec) ? 1 : 0;
		else
			ret = (ts1->tv_sec) > (ts2->tv_sec) ? 1 : 0;
	}
	return ret;
}

int TimeElm_Compare(TimerElm* element_1, TimerElm* element_2)
{
	return (element_1 && element_2) ?
		timespec_cmp(&(element_1->clock.it_value), &(element_2->clock.it_value)) : 0;
}

static inline void unhook_timerlist(TimerList *list, TimerElm* element)
{
	if (element && list)
	{
		ACQ_LOCK(&(list->lock));

		list->elm_count--;

		if (LIST_IS_1ST_ENTRY(&(list->elmlist), &(element->hook)))
		{
			list_del(&(element->hook));
			_update_fd_timeout(list);
		} else {
			list_del(&(element->hook));
		}

		element->curr_list = NULL; //Not belong any list any more

		REL_LOCK(&(list->lock));
	}
}

static inline int _add_timer_list(TimerList *list, TimerElm* timer, unsigned int time_ms)
{
	if (list && timer)
	{
		//resort, reset fd timeout
		struct timespec curr;
		struct list_head *pos = NULL, *entry = NULL;
		TimerElm* pos_timer = NULL;

		if (bcm_libc_clock_gettime(CLOCK_MONOTONIC, &curr) != 0)
			return RET_FAIL;

		timer->clock.it_interval.tv_sec  = 0;
		timer->clock.it_interval.tv_nsec = 0;
		timer->clock.it_value.tv_sec  = curr.tv_sec  + (time_ms/1000);
		timer->clock.it_value.tv_nsec =
			curr.tv_nsec + 1000 * (time_ms - (1000*(time_ms/1000)));

		//insertion sort by clock
		entry = (&(list->elmlist));

		// DEBUG("#### %s:%d #### entry:%p next:%p",
		//			__FUNCTION__, __LINE__, entry, entry->next);

		//Note : list  may not same as timer->curr_list,
		//	occur when we hook a timer to different list
		if (timer->curr_list)
		{
			unhook_timerlist(timer->curr_list, timer);
		}

		ACQ_LOCK(&(list->lock));

		LIST_FOR_EACH((&(list->elmlist)), pos)
		{
			pos_timer = bcontainer_of(pos, TimerElm, hook);

			//DEBUG("#### %s:%d #### pos:%p pos_timer:%p",
			//	__FUNCTION__, __LINE__, pos, pos_timer);
			//sleep(1);

			if (TimeElm_Compare(pos_timer, timer))
			{
				//DEBUG("found !", __FUNCTION__, __LINE__);
				break;
			} else
			{
				entry = pos;
			}
		}
		//DEBUG("#### %s:%d ####", __FUNCTION__, __LINE__);

		if (entry)
		{
			list_add(entry, &(timer->hook));
			list->elm_count++;
			timer->curr_list = list;

			//reset fd timeout
			if (LIST_IS_1ST_ENTRY(&(list->elmlist), &(timer->hook)))
			{
				_update_fd_timeout(list);
			}
		}

		REL_LOCK(&(list->lock));
	}

	return RET_OK;
}


int _update_fd_timeout(TimerList *list)
{
	int ret = 0;
	int time_type = 0;
	if (list)
	{
		struct itimerspec clock, *clock_ptr = NULL;
		TimerElm* timer = NULL;

		ACQ_LOCK(&(list->lock));

		if (!LIST_IS_EMPTY(&(list->elmlist)))
		{
			struct list_head *entry = NULL;

			entry = LIST_GETNEXT(&(list->elmlist));
			timer = bcontainer_of(entry, TimerElm, hook);
			clock_ptr = &(timer->clock);
			time_type = TFD_TIMER_ABSTIME;
			ret = 1;
		} else
		{ //No more timer, Disable FD timeout.
			bzero(&clock, sizeof(struct itimerspec));
			clock_ptr = &(clock);
			time_type = 0;
		}

		DEBUG("Timer:%s(%p) set FD:%d timeout type:0x%x sec:%ld.%ld",
			(timer != NULL) ? (timer->name) : "EMPTY LIST", timer,
			list->fd,
			time_type,
			clock_ptr->it_value.tv_sec,
			clock_ptr->it_value.tv_nsec);

		if (timerfd_settime(list->fd, time_type, clock_ptr, NULL) == -1)
			ERROR("timerfd_settime error!!");

		REL_LOCK(&(list->lock));
	}

	return ret;
}

static inline int _del_timer_list(TimerList *list, TimerElm* element)
{
	unhook_timerlist(list, element);
	return RET_OK;
}

int Handle_TimerElm(TimerList *list, TimerElm* element)
{
	unhook_timerlist(list, element);

	if (element->cb)
	{
		NOTICE("Handle Timer:%s timeout on %ld.%ld",
			(element != NULL) ? (element->name) : "NO NAME",
			element->clock.it_value.tv_sec,
			element->clock.it_value.tv_nsec);

		(element->cb)(element->data);
	}

	return RET_OK;
}


#if 1

void Handle_TimerList(TimerList *list)
{
	struct timespec curr;
	struct list_head *pos = NULL, *pos_tmp = NULL;
	TimerElm* pos_timer = NULL;
	int s = 0;
	int count = 0;
	uint64_t exp = 0;

	s = read(list->fd, &exp, sizeof(uint64_t));

	if (s != sizeof(uint64_t))
		return;

#if 0
	if (exp > 1)
		ERROR("get exp_cnt:%ld", exp);
	else
		DEBUG("get exp_cnt:%ld", exp);
#endif

	if (s <= 0)
		return;

	if (bcm_libc_clock_gettime(CLOCK_MONOTONIC, &curr) != 0)
		return;

	ACQ_LOCK(&(list->lock));


	LIST_FOR_EACH_SAFE((&(list->elmlist)), pos, pos_tmp)
	{
		pos_timer = bcontainer_of(pos, TimerElm, hook);

		//DEBUG("#### %s:%d #### pos:%p pos_timer:%p",
		//	__FUNCTION__, __LINE__, pos, pos_timer);

		if (timespec_cmp(&curr, &(pos_timer->clock.it_value)))
		{
			count++;

			unhook_timerlist(list, pos_timer);

			REL_LOCK(&(list->lock));

			Handle_TimerElm(list, pos_timer);

			ACQ_LOCK(&(list->lock));

			if (bcm_libc_clock_gettime(CLOCK_MONOTONIC, &curr) != 0)
				break;
		} else
		{
			//DEBUG("#### %s:%d ####", __FUNCTION__, __LINE__);
			break;
		}
	}

	REL_LOCK(&(list->lock));


	if (count > 1)
	{
		NOTICE("expire count:%d", count);
	}

#if 0
	//reset fd timeout
	if (!LIST_IS_EMPTY(&(list->elmlist)))
	{
		pos = LIST_GETNEXT(&(list->elmlist));

		DEBUG("#### %s:%d #### pos:%p", __FUNCTION__, __LINE__, pos);
		pos_timer = bcontainer_of(pos, TimerElm, hook);
		DEBUG("#### %s:%d #### pos:%p pos_timer:%p",
			__FUNCTION__, __LINE__, pos, pos_timer);

		if (timerfd_settime(list->fd, TFD_TIMER_ABSTIME, &(pos_timer->clock), NULL) == -1)
			ERROR("#### %s:%d #### timerfd_settime error!!", __FUNCTION__, __LINE__);

	}
#endif
}

#endif /* 1 */

int add_timer(TimerList *list, TimerElm *timer, unsigned int timeout_ms)
{
	return _add_timer_list(list, timer, timeout_ms);
}


TimerElm* new_timer(TimerList *list, char* name, Time_Callback func, void* data,
	unsigned int time_ms)
{
	TimerElm* timer = NULL;

	if (list)
	{
		timer = malloc(sizeof(TimerElm));
		if (!timer)
		{
			ERROR("Failed to allocate memory for timer");
			return NULL;
		}
		bzero((void*)timer, sizeof(TimerElm));
		timer->cb   = func;
		timer->data = data;
		(void)strlcpy(timer->name, name, sizeof(timer->name));

		if (time_ms)
			if (add_timer(list, timer, time_ms) != RET_OK)
			{
				if (timer)
				{
					free(timer);
					timer = NULL;
				}
			}
	}
	return timer;
}


int del_timer(TimerList *list, TimerElm* element)
{
	return _del_timer_list(list, element);
}

int init_timer_list(TimerList **list_out)
{
	TimerList *list = NULL;

	list = malloc(sizeof(TimerList));
	if (!list)
		goto fail;

	list->fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
//    list->fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
	if (list->fd < 0)
	{
		ERROR("list->fd:%d", list->fd);
		goto fail;
	}

	INIT_LOCK(&(list->lock));

	INIT_LIST_HEAD(list->elmlist);
	list->elm_count = 0;

	DEBUG("list:%p fd:%d head:%p next:%p", list, list->fd, &(list->elmlist),
		(&(list->elmlist))->next);

	_update_fd_timeout(list);

	(*list_out) = list;

	return RET_OK;

fail:
	if (list)
		free(list);

	return RET_FAIL;
}

int deinit_timer_list(TimerList *list)
{
	return RET_OK;
}
