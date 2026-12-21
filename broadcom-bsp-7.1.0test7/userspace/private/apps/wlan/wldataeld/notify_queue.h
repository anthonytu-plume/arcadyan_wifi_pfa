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

#ifndef __NOTIFYQUEUE_H__
#define __NOTIFYQUEUE_H__

#include "util.h"
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "timer_list.h"

typedef enum
{
	NOTIFY_QUEUE_INIT,
	NOTIFY_HANDLE_BINDING,
	NOTIFY_FULL_UPDATE,
	NOTIFY_DEVICE_EVENT,
	NOTIFY_RADIO_EVENT,
	NOTIFY_BSS_EVENT,
	NOTIFY_BSS_SUBSCRIBE,
	NOTIFY_STA_EVENT,
	NOTIFY_STEER_EVENT,
	NOTIFY_ASSO_EVENT,
	NOTIFY_QUEUE_DEINIT,
	NOTIFY_DEBUG_ACTION,
	NOTIFY_MAX
} NOTIFY_TYPE;


static char* NOTIFY_TYPE_STRING[NOTIFY_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_STR(NOTIFY_QUEUE_INIT),
	ENUM_TO_STR(NOTIFY_HANDLE_BINDING),
	ENUM_TO_STR(NOTIFY_FULL_UPDATE),
	ENUM_TO_STR(NOTIFY_DEVICE_EVENT),
	ENUM_TO_STR(NOTIFY_RADIO_EVENT),
	ENUM_TO_STR(NOTIFY_BSS_EVENT),
	ENUM_TO_STR(NOTIFY_BSS_SUBSCRIBE),
	ENUM_TO_STR(NOTIFY_STA_EVENT),
	ENUM_TO_STR(NOTIFY_STEER_EVENT),
	ENUM_TO_STR(NOTIFY_ASSO_EVENT),
	ENUM_TO_STR(NOTIFY_QUEUE_DEINIT),
	ENUM_TO_STR(NOTIFY_DEBUG_ACTION),
	ENUM_TO_STR(NOTIFY_MAX)
};


typedef enum
{
	NOTIFY_HANDLE_UNKNOWN,
	NOTIFY_HANDLE_LISTEN,
	NOTIFY_HANDLE_CLI,
	NOTIFY_HANDLE_COLLECT,
	NOTIFY_HANDLE_ENCAP,
	NOTIFY_HANDLE_MAX
} NOTIFY_HANDLE_TYPE;


typedef struct
{
	NOTIFY_TYPE type;
	union {
		unsigned char macaddr[6];
		// NOTIFY_HANDLE_BINDING
		NOTIFY_HANDLE_TYPE handle_type;

		// NOTIFY_FULL_UPDATE
		unsigned int snap_buf_id;
		unsigned int buf_type;

		// NOTIFY_BSS_SUBSCRIBE
		struct {
			unsigned char device_mac[MAC_LEN];
			unsigned char    bss_mac[MAC_LEN];
		};
	};
} Notify_Event, *Notify_Event_p;


typedef void (*Notify_handle_callback)(void* handle, void *data);

typedef struct
{
	struct list_head hook;
	int fd; //fd for send/recv
	struct sockaddr_un serverAddr;
	NOTIFY_HANDLE_TYPE src_type;
	NOTIFY_HANDLE_TYPE dst_type;
	Notify_handle_callback callback;
	void *priv_data;

	//NOTIFY_BIND_TYPE dst_type;
	//handle_cb
} Notify_Handle;


typedef struct
{
	struct list_head hook;
	int tid;
	NOTIFY_HANDLE_TYPE local_type;
	Notify_Handle* handle_map[NOTIFY_HANDLE_MAX];
} Notify_Route;


#define NOTIFY_QUEUE_ADDR "/var/wldataeld_notify"

int Init_Notify_Queue(void);
//int Create_Notify_Handle(void** handle);


int Get_Notify_Handle_FD(void* handle);
int Get_Notify_Listen_FD(int *fd);
int Accept_Notify_Handle(void** handle);


int Get_Client_Notify_Handle(void** handle);
int Recv_Notify_Event(void* handle, Notify_Event_p event);

int Send_Notify_Event(void* handle, Notify_Event_p event, NOTIFY_HANDLE_TYPE dst_handle_type);
int Send_Notify_Simple_Event(void* handle, NOTIFY_TYPE type, NOTIFY_HANDLE_TYPE dst_handle_type);

int Create_Notify_Route(Notify_Route **rt);
int Create_Listen_FD(void* local_handle_p);
int Create_Client_FD(void* local_handle_p);

void Listen_handle_callback(void *handle_p, void *data);
void Unknown_handle_callback(void* handle_p, void *data);
void Empty_handle_callback(void* handle_p, void *data);


int Notify_FDSET(Notify_Route *rt, fd_set *set);
void Notify_FD_check(Notify_Route *rt, fd_set *set);

Notify_Handle* Register_Notify_handle(Notify_Route *rt, NOTIFY_HANDLE_TYPE type,
	Notify_handle_callback callback, void* data);

#endif /* _NOTIFYQUEUE_H__ */
