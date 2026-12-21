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


#ifndef _GNU_SOURCE
#define _GNU_SOURCE // for gettid
#endif  /* _GNU_SOURCE */
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#include "notify_queue.h"
#include "genutil_bcmstdlib_s.h"

/* ============  Global Var  ============ */

LIST_HEAD(Route_list);

/* ============  Function  ============ */

int Init_Notify_Queue(void)
{
	int ret = RET_OK;
	//void *Listen_handle = NULL;

	return ret;
}


#if 1
int Create_Listen_FD(void* handle_p)
{
	int ret = RET_FAIL;
	Notify_Handle *local_handle_p = NULL;
	int reuse = 1;
	int rc;

	local_handle_p = (Notify_Handle *)handle_p;

//    if ((local_handle_p = malloc(sizeof(Notify_Handle))) == NULL)
	if (!local_handle_p)
	{
		ERROR("Alloc Err");
		return ret;
	}
	//memset(local_handle_p, 0x00, sizeof(Notify_Handle));

	local_handle_p->fd = socket(AF_LOCAL, SOCK_STREAM, 0);
	if (local_handle_p->fd < 0)
	{
		ERROR("socket() failed: %d", local_handle_p->fd);
		return ret;
	}

	local_handle_p->serverAddr.sun_family = AF_LOCAL;
	(void)strlcpy(local_handle_p->serverAddr.sun_path, NOTIFY_QUEUE_ADDR,
		sizeof(local_handle_p->serverAddr.sun_path));

	if ((rc = fcntl(local_handle_p->fd, F_SETFD, FD_CLOEXEC)) != 0)
	{
		ERROR(" fcntl Err");
		goto exit_free;
	}

	if (setsockopt(local_handle_p->fd, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse,
		sizeof(reuse)) < 0) {
		printf(" Reuse Err");
		goto exit_close;
	}

	rc = bind(local_handle_p->fd, (struct sockaddr *)&local_handle_p->serverAddr,
		sizeof(local_handle_p->serverAddr));
	if (rc != 0)
	{
		ERROR(" bind Err");
		goto exit_close;
	}

	rc = listen((local_handle_p->fd), 3);
	if (rc != 0)
	{
		ERROR(" listen Err");
		goto exit_close;
	}

	DEBUG(" OK fd:%d", (local_handle_p->fd));

	ret = RET_OK;

	return ret;

exit_close:
	close(local_handle_p->fd);
	local_handle_p->fd = -1;
exit_free:

	return ret;
}


int Create_Client_FD(void* handle_p)
{
	int ret = RET_FAIL;
	Notify_Handle *local_handle_p = NULL;
	int rc;

	local_handle_p = (Notify_Handle *)handle_p;

	if (!local_handle_p)
	{
		ERROR(" Alloc Err");
		return ret;
	}
	//memset(local_handle_p, 0x00, sizeof(Notify_Handle));

	local_handle_p->fd = socket(AF_LOCAL, SOCK_STREAM, 0);
	if (local_handle_p->fd < 0)
	{
		ERROR("socket() failed: %d", local_handle_p->fd);
		return ret;
	}

	if ((rc = fcntl(local_handle_p->fd, F_SETFD, FD_CLOEXEC)) != 0)
	{
		ERROR(" fcntl Err");
		goto exit_free;
	}

	//    memset(&(local_handle_p->serverAddr), 0, sizeof(serverAddr));
	local_handle_p->serverAddr.sun_family = AF_LOCAL;
	(void)strlcpy(local_handle_p->serverAddr.sun_path, NOTIFY_QUEUE_ADDR,
		sizeof(local_handle_p->serverAddr.sun_path));

	rc = connect(local_handle_p->fd, (struct sockaddr *)&local_handle_p->serverAddr,
		sizeof(local_handle_p->serverAddr));
	if (rc != 0)
	{
		ERROR(" Connect Err");
		goto exit_close;
	}

	DEBUG(" OK Client FD:%d", local_handle_p->fd);

	ret = RET_OK;

	return ret;

exit_close:
	close(local_handle_p->fd);
	local_handle_p->fd = -1;
exit_free:
	return ret;
}
#endif /* 1 */

static int Get_NotifyRoute_by_tid(Notify_Route **rt)
{
	int ret = RET_FAIL;
	if (rt)
	{
		struct list_head *pos = NULL;
		Notify_Route *pos_rt = NULL;
		int tid = gettid();
		LIST_FOR_EACH((&(Route_list)), pos)
		{
			pos_rt = bcontainer_of(pos, Notify_Route, hook);
			//ERROR("tid:%d list_tid:%d", tid, pos_rt->tid);
			if (tid == pos_rt->tid)
			{
				*rt = pos_rt;
				DEBUG("Found: tid:%d list_tid:%d", tid, pos_rt->tid);
				return RET_OK;
			}
		}
	}

	return ret;
}

int Get_Notify_Handle_by_tid(void** handle, NOTIFY_HANDLE_TYPE dst_handle_type)
{
	int ret = RET_FAIL;
	Notify_Route *rt = NULL;

	if (Get_NotifyRoute_by_tid(&rt) == RET_OK)
	{
		*handle = rt->handle_map[dst_handle_type];

		DEBUG("Found: handle:%p, type:%d", handle, dst_handle_type);
		ret = RET_OK;
	}

	return ret;
}

//static inline int __Send_Notify_Event(void* handle, Notify_Event_p event)
static inline int __Send_Notify_Event(int fd, Notify_Event_p event)
{
	int ret = RET_FAIL;
	int rc;
	//int fd;
	int pkt_len;

	//local_handle_p = (Notify_Handle *)handle;
	//fd = local_handle_p->fd;
	if (fd < 0)
		return RET_FAIL;

	pkt_len = sizeof(Notify_Event);
	rc = write(fd, event, pkt_len);
//    rc = write(fd, event, pkt_len);
//    rc = sendto(fd, event, pkt_len, 0, (struct sockaddr *)&(local_handle_p->serverAddr),
//		sizeof(local_handle_p->serverAddr));

	DEBUG(" fd:%d %s rc:%d", fd, NOTIFY_TYPE_STRING[event->type], rc);

	if (rc < 0)
		ret = RET_FAIL;
	else
		ret = RET_OK;

	return ret;
}


int Send_Notify_Event(void* handle, Notify_Event_p event, NOTIFY_HANDLE_TYPE dst_handle_type)
{
	int ret = RET_FAIL;
	void *local_handle = NULL;

	if (!handle)
	{
		if (Get_Notify_Handle_by_tid(&local_handle, dst_handle_type) != RET_OK)
		{
			ERROR("dst_handle_type:%d not found", dst_handle_type);
			return ret;
		}

		DEBUG("local_handle:%p", local_handle);
	} else
	{
		local_handle = handle;
	}

	if (local_handle)
	{
		DEBUG("fd:%d dst_handle_type:%d", Get_Notify_Handle_FD(local_handle),
			dst_handle_type);
		ret = __Send_Notify_Event(Get_Notify_Handle_FD(local_handle), event);
	}
	return ret;
}


int Send_Notify_Simple_Event(void* handle, NOTIFY_TYPE type, NOTIFY_HANDLE_TYPE dst_handle_type)
{
	int ret = RET_FAIL;
	Notify_Event_p local_ev = NULL;
	void *local_handle = NULL;

	if (!handle)
	{
		if (Get_Notify_Handle_by_tid(&local_handle, dst_handle_type) != RET_OK)
		{
			ERROR("dst_handle_type:%d not found", dst_handle_type);
			return ret;
		}
	} else
	{
		local_handle = handle;
	}

	if (local_handle)
	{
		local_ev = malloc(sizeof(Notify_Event));
		memset(local_ev, 0x00, sizeof(Notify_Event));
		local_ev->type = type;

		DEBUG("fd:%d dst_handle_type:%d", Get_Notify_Handle_FD(local_handle),
			dst_handle_type);

		ret = __Send_Notify_Event(Get_Notify_Handle_FD(local_handle), local_ev);
		//if (ret != RET_OK)
		free(local_ev);
	}
	return ret;
}


int Recv_Notify_Event(void* handle, Notify_Event_p event)
{
	int ret = RET_FAIL;
	int fd = -1;
	int rc = -1;
	if (event && handle)
	{
		fd = Get_Notify_Handle_FD(handle);
		if (fd >= 0)
		{
			rc = read(fd, event, sizeof(Notify_Event));
			//rc = recv(fd, event, sizeof(Notify_Event), 0);
			//rc = recvfrom(fd, event, sizeof(Notify_Event), 0,
			//	(struct sockaddr *)&(local_handle_p->serverAddr),
			//	sizeof(local_handle_p->serverAddr));
			DEBUG(" fd:%d rc:%d", fd, rc);
			if (rc < 0)
			{
				ret = RET_FAIL;
			} else
			{
				ret = RET_OK;
			}
		}
	} else
	{
		ERROR(" fd:%d rc:%d", fd, rc);
	}

	return ret;
}

int Get_Notify_Handle_FD(void* handle)
{
	if (handle)
	{
		Notify_Handle *local_handle_p = NULL;
		local_handle_p = (Notify_Handle *)handle;
		return local_handle_p->fd;
	}
	return -1;
}

int Accept_New_Handle_From_Listen(Notify_Handle* Listen_handle, void** new_handle)
{
	int ret = RET_FAIL;
	Notify_Handle *local_handle_p = NULL;
	struct sockaddr_un clientAddr;
	UINT32 sockAddrSize;
	int ListenFD = -1;

#if 1
	if (!Listen_handle)
	{
		ERROR("Err");
		return ret;
	}

	if (Listen_handle->fd >= 0)
	{
		ListenFD = Listen_handle->fd;
	} else {
		ERROR("Err fd:%d", Listen_handle->fd);
		return ret;
	}

	if ((local_handle_p = malloc(sizeof(Notify_Handle))) == NULL)
	{
		ERROR("Alloc Err");
		return ret;
	}

	memset(local_handle_p, 0x00, sizeof(Notify_Handle));
	sockAddrSize = sizeof(clientAddr);
#endif /* 1 */

	DEBUG("ListenFD:%d sockAddrSize:%d", ListenFD, sockAddrSize);

	if ((local_handle_p->fd = accept(ListenFD, (struct sockaddr *)&clientAddr,
		&sockAddrSize)) < 0)
	{
		free(local_handle_p);
		ERROR("Accept IPC connection failed errno=%d", errno);
		return ret;
	}

	*new_handle = (void*)local_handle_p;
	ret = RET_OK;

	DEBUG("Accept OK FD:%d", local_handle_p->fd);

	return ret;
}


/*
	1. Handle Accept New Connection
	2. Save UNKNOWN type handle for wait type binding msg
*/

void Listen_handle_callback(void *handle_p, void *data)
{
#if 1
	Notify_Route *rt = (Notify_Route *)data;

	Notify_Handle* handle = handle_p;

	Notify_Handle* Accept_handle = NULL;
	NOTIFY_HANDLE_TYPE type = NOTIFY_HANDLE_UNKNOWN;

	/* Handle Accept New Connection */
	Accept_New_Handle_From_Listen(handle, (void**)&Accept_handle);

	//Save to UNKNOWN type handle for wait type binding msg
	if (Accept_handle)
	{
		/* Release previous one */
		if (rt->handle_map[type])
		{
			if (Get_Notify_Handle_FD(rt->handle_map[type]) != -1)
			{
				ERROR("local_type:%d close fd:%d", rt->local_type,
					(Get_Notify_Handle_FD(rt->handle_map[type])));
				close(Get_Notify_Handle_FD(rt->handle_map[type]));
			}
			//free(rt->handle_map[type]);
			//rt->handle_map[type] = NULL;

			rt->handle_map[type]->fd = Accept_handle->fd;
			//memcpy(&(rt->handle_map[type]->serverAddr),
			//	&(Accept_handle->serverAddr), 6);

			if ((Accept_handle->fd) != -1)
			{
				Notify_Event event;

				/* Send bind msg to peer for indicate who am I */
				event.type = NOTIFY_HANDLE_BINDING;
				event.handle_type = rt->local_type;
				__Send_Notify_Event(Accept_handle->fd, &event);
			}
		}
		free(Accept_handle);
	}
#endif /* 1 */
	return;
}


/*
    1. wait/recv type binding msg
    2. move handle to binding type slot
*/
void Unknown_handle_callback(void* handle_p, void *data)
{
	Notify_Event ev;
	int ret = RET_FAIL;
	Notify_Route *rt = (Notify_Route *)data;
	Notify_Handle* handle = handle_p;
	NOTIFY_HANDLE_TYPE type = NOTIFY_HANDLE_UNKNOWN;

	if (!handle)
	{
		ERROR("Invalid handle pointer");
		return;
	}

	if (!rt)
	{
		ERROR("Invalid route pointer");
		return;
	}

	if ((ret = Recv_Notify_Event(handle, &ev)) == RET_OK)
	{
		if ((ev.type >= NOTIFY_MAX) || (ev.type < 0))
		{
			ERROR("Invalid notify event type: %d", ev.type);
			return;
		}
		NOTICE("Get Notify ev : %s", NOTIFY_TYPE_STRING[(ev.type)]);
		switch (ev.type)
		{
			case NOTIFY_HANDLE_BINDING:
				type = ev.handle_type;
				if ((type >= NOTIFY_HANDLE_MAX) || (type < 0))
				{
					ERROR("Invalid notify handle type: %d", type);
					close(handle->fd);
					handle->fd = -1;
					break;
				}
				if (rt->handle_map[type])
				{
					rt->handle_map[type]->fd = handle->fd;
					//Reply Binding msg ...
					ev.handle_type = rt->local_type;
					Send_Notify_Event(rt->handle_map[type], &ev, type);
				} else
				{
					//Not register handle callback yet, ignore the connection.
					ERROR("local_type:%d close fd:%d", rt->local_type,
						handle->fd);
					close(handle->fd);
				}
				handle->fd = -1;
				break;

			default:
				break;
		}
	} else {
		/* read event fail , fd closed  ? */
	}

	return;
}

/*
    1. wait/recv type binding msg
    2. move handle to binding type slot
*/
void Empty_handle_callback(void* handle_p, void *data)
{
	Notify_Event ev;
	int ret = RET_FAIL;
	//Notify_Route *rt = (Notify_Route *)data;
	Notify_Handle* handle = handle_p;

	if (!handle)
	{
		ERROR("Invalid handle pointer");
		return;
	}

	if ((ret = Recv_Notify_Event(handle, &ev)) == RET_OK)
	{
		if ((ev.type >= NOTIFY_MAX) || (ev.type < 0))
		{
			ERROR("Invalid notify event type: %d", ev.type);
			return;
		}
		NOTICE("Get Notify ev : %s", NOTIFY_TYPE_STRING[(ev.type)]);
		switch (ev.type)
		{
			default:
				break;
		}
	} else {
		/* read event fail, fd closed  ? */
	}

	return;
}


int Create_Notify_Route(Notify_Route **rt)
{
	if (rt)
	{
		Notify_Route *new_rt = NULL;

		new_rt = malloc(sizeof(Notify_Route));
		bzero(new_rt, sizeof(Notify_Route));
		new_rt->tid = gettid();

		*rt = new_rt;

		list_add(&Route_list, &(new_rt->hook));

		return RET_OK;
	}

	return RET_FAIL;
}

Notify_Handle* Register_Notify_handle(Notify_Route *rt, NOTIFY_HANDLE_TYPE type,
	Notify_handle_callback callback, void* data)
{
	if (rt)
	{
		Notify_Handle* handle = NULL;

		if (rt->handle_map[type])
		{
			handle = (rt->handle_map[type]);
		} else
		{
			handle = malloc(sizeof(Notify_Handle));
			handle->fd = -1;
		}

		handle->callback  = callback;
		handle->dst_type  = type;
		handle->priv_data = data;

		rt->handle_map[type] = handle;

		DEBUG("#### type:%d cb:%p", type, callback);

		return handle;
	}

	return NULL;
}

//Return : Max of fd we set in this func.
int Notify_FDSET(Notify_Route *rt, fd_set *set)
{
	int max_fd = -1;

	if (rt)
	{
		NOTIFY_HANDLE_TYPE type;
		Notify_Handle* handle = NULL;
		//ERROR("####");
		for (type = NOTIFY_HANDLE_UNKNOWN; type < NOTIFY_HANDLE_MAX; type++)
		{
			if (rt->handle_map[type])
			{
				handle = rt->handle_map[type];
				if (handle->fd != -1)
				{
					//DEBUG("#### type:%d fd:%d", type, handle->fd);
					FD_SET(handle->fd, set);
					max_fd = MAX(max_fd, handle->fd);
				}
			}
		}
	}
	return max_fd;
}

void Notify_FD_check(Notify_Route *rt, fd_set *set)
{
	if (rt)
	{
		NOTIFY_HANDLE_TYPE type;
		Notify_Handle* handle = NULL;

		//ERROR("####");

		for (type = NOTIFY_HANDLE_UNKNOWN; type < NOTIFY_HANDLE_MAX; type++)
		{
			if (rt->handle_map[type])
			{
				handle = rt->handle_map[type];
				if (handle->fd != -1)
				{
					if (FD_ISSET(handle->fd, set))
					{
						//Perform callback func
						FD_CLR(handle->fd, set);

						DEBUG("#### type:%d fd:%d", type, handle->fd);
						if (handle->callback)
							(handle->callback)(handle,
								handle->priv_data);
					}
				}
			}
		}
	}

	return;
}
