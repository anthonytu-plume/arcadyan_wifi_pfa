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

#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <net/if.h>

#include <802.11.h>
#include "appevent_access.h"
#include "security_ipc.h" //for APPS_EVENT_UDP_PORT
#include "util.h"

/* ============  Global Var  ============ */

static int g_event_socket = -1;
/* ============  Global Var  ============ */

extern void Postpone_Trigger_update();

static int
appeventd_socket_init(void)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int event_socket = -1;

	/* open loopback socket to communicate with apps */
	memset(&sockaddr, 0, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(APPS_EVENT_UDP_PORT);

	if ((event_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		ERROR("Unable to create loopback socket\n");
		return RET_FAIL;
	}

	if (setsockopt(event_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		ERROR("Unable to setsockopt to loopback socket %d.\n", event_socket);
		goto exit1;
	}

	if (bind(event_socket, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		ERROR("Unable to bind to loopback socket %d\n", event_socket);
		goto exit1;
	}

	NOTICE("opened loopback socket %d\n", event_socket);
	g_event_socket = event_socket;
	return RET_OK;

	/* error handling */
exit1:
	close(event_socket);
	return RET_FAIL;
}


int Get_Appevent_fd(int *fd)
{
	int ret = RET_FAIL;

	if (g_event_socket == -1)
	{
		appeventd_socket_init();
	}

	if (g_event_socket != -1)
	{
		*fd = g_event_socket;
		ret = RET_OK;

		//DEBUG("Get Appevent sock:%d", *fd);
	} else
	{
		DEBUG("Get Appevent sock fail");
	}

	return ret;
}


int Recv_App_Event(app_event_t *event)
{
	int ret = RET_FAIL;
	int fd = -1;
	int rc = -1;
	if (event && (g_event_socket != -1))
	{
		fd = g_event_socket;

		if (fd >= 0)
		{
			rc = read(fd, event, APPEVENTD_BUFSIZE);
			DEBUG(" fd:%d rc:%d", fd, rc);

			if (rc > sizeof(app_event_h))
			{
				ret = RET_OK;
			} else
			{
				ret = RET_FAIL;
			}
		}
	} else
	{
		ERROR(" fd:%d rc:%d", fd, rc);
	}

	return ret;
}


void AppEvent_handle(void)
{
	app_event_t *ev;
	int ret = RET_FAIL;
	int fd = -1;
	int rc = -1;
	int bytes = 0;
	char buf[APPEVENTD_BUFSIZE], *pkt = buf;

	fd = g_event_socket;

	if (fd >= 0)
	{
		bytes = read(fd, pkt, APPEVENTD_BUFSIZE);

		DEBUG(" fd:%d rc:%d", fd, rc);

		if (bytes > sizeof(app_event_h))
		{
			ret = RET_OK;
		} else
		{
			ret = RET_FAIL;
		}
	}

	if (ret == RET_OK)
	{
		//int len = 0;

		ev = (app_event_t *)(pkt);

		//len = bytes - sizeof(app_event_h);
		pkt += sizeof(app_event_h);

		if ((ev->h.event_id >= APP_E_STRING_LAST) || (ev->h.event_id < 0))
		{
			ERROR("Invalid event_id: %d", ev->h.event_id);
			return;
		}

		switch (ev->h.event_id)
		{
			case APP_E_WBD_MASTER_WEAK_CLIENT:
			case APP_E_WBD_MASTER_STEER_START:
			case APP_E_WBD_MASTER_STEER_RESP:
			case APP_E_WBD_MASTER_STEER_END:
/*			case APP_E_WBD_MASTER_MAP_INIT_START: */
			case APP_E_WBD_MASTER_MAP_INIT_END:
			case APP_E_WBD_MASTER_ANOTHER_CONTROLLER_FOUND:

#if 1 // May not trigger by local wbd_slave event
			case APP_E_WBD_SLAVE_WEAK_CLIENT:  //Local Agent event
			case APP_E_WBD_SLAVE_STEER_START:  //Local Agent event
			case APP_E_WBD_SLAVE_STEER_RESP:   //Local Agent event
			case APP_E_WBD_SLAVE_MAP_INIT_END: //Local Agent event
#endif
				NOTICE("WBD id: %s\n", APP_E_STRING[ev->h.event_id]);
				//trigger or postpone appevent update
				Postpone_Trigger_update();
				break;

			default:
				NOTICE("unhandle id: %s\n", APP_E_STRING[ev->h.event_id]);
				break;
		}

	} else {
		//read event fail, fd closed
		ERROR("read Appevent fail");
		close(g_event_socket);
		g_event_socket = -1;
	}

	return;
}
