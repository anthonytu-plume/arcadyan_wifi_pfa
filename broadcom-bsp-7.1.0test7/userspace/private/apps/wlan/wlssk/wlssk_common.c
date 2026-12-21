/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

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

#include <string.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>

#include "wlssk_common.h"
#include "bcmnvram.h"
#include "nvram_api.h"

#include "wlssk.h"
#include "debug.h"

// Internal structure for event listeners
typedef struct Listener {
	int fd;
	EventListenerFunc func;
	void *data;
	struct Listener *next;
} Listener;

static Listener *listeners = NULL;

/* Validate interface name to prevent command injection */
int validate_ifname(const char *ifname)
{
	int i;

	if (!ifname)
		return 0;

	for (i = 0; ifname[i] != '\0'; i++) {
		char _c = ifname[i];

		if (i >= IFNAME_LENGTH - 1)
			return 0;
		if (!((_c >= 'A' && _c <= 'Z') || (_c >= 'a' && _c <= 'z') ||
		      (_c >= '0' && _c <= '9') || _c == '.' || _c == '_' || _c == '-'))
			return 0;
	}
	return 1;
}

void wlssk_set_restored(void)
{
	char *restored = NULL;
	/* Both wlssk and wlconf will restore default nvrams. As a result,
	 * _default_restored_ can only be set to 1 after both wlssk's restoration and
	 * wlconf. But we also want it be to earlier than wlssk_start_services()
	 * in order to reduce the time gap before nvram API can be used in other processes.
	 * See [JIRA SWBCACPE-58044]
	 */
	restored = nvram_unf_get("_default_restored_");
	if (restored == NULL)
	{
		nvram_set("_default_restored_", "1");
		nvram_commit();
		fprintf(stdout, "--WLSSK DEFAULT RESTORED--\n");
	}
	else
	{
		free(restored);
		nvram_commit();
	}
}

int wlssk_register_listener(int fd, EventListenerFunc func, void *data)
{
	Listener *listener = listeners;

	// Check if this file descriptor is already registered
	while (listener)
	{
		if (listener->fd == fd)
		{
			if ((func != listener->func) || (data != listener->data))
			{
				ERROR("register fd:%d conflict to old one\n", fd);
				return -1;
			}
			return 0;
		}
		listener = listener->next;
	}

	listener = (Listener *)malloc(sizeof(Listener));

	if (!listener)
		return -1;

	listener->fd = fd;
	listener->func = func;
	listener->data = data;
	listener->next = listeners;

	listeners = listener;
	return 0;
}

void wlssk_deregister_listener(int fd)
{
	Listener *previous = NULL;
	Listener *tmp = NULL;

	// no registered listener
	if (listeners == NULL)
		return;

	// check the head of list, if match remove it.
	if (listeners->fd == fd)
	{
		tmp = listeners;
		listeners = listeners->next;

		free(tmp);
		return;
	}

	previous = listeners;
	tmp = listeners->next;

	// find matched listener and remove it.
	while (tmp)
	{
		if (tmp->fd == fd)
		{
			previous->next = tmp->next;

			free(tmp);
			return;
		}

		previous = tmp;
		tmp = tmp->next;
	}
}

void wlssk_run_once(unsigned long timeout)
{
	int res, maxFd = 0;
	Listener *l = listeners;
	struct timeval selectTime;
	fd_set fds;

	FD_ZERO(&fds);

	// collect fd from listeners list.
	for (l = listeners; l; l = l->next)
	{
		FD_SET(l->fd, &fds);

		if (maxFd <= l->fd)
			maxFd = l->fd + 1;
	}

	selectTime.tv_sec = timeout / 1000;
	selectTime.tv_usec = (timeout % 1000) * 1000;

	// select fds with timerout for external events
	res = select(maxFd, &fds, NULL, NULL, &selectTime);

	if (res < 0 && errno != EINTR)
	{
		ERROR("error in select (%d=%s)", errno, strerror(errno));
		return;
	}
	else if (res < 0 && errno == EINTR)
	{
		return;
	}

	for (l = listeners; l; l = l->next)
	{
		if (FD_ISSET(l->fd, &fds))
		{
			/* clear fd in the fdset */
			FD_CLR(l->fd, &fds);
			l->func(l->data);
		}
	}
}