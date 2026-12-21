/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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
#include "bcm_ulog.h"
#include "ssk_util.h"
#include "sysutil_net.h"
#include "sysutil.h"
#include <linux/rtnetlink.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>

extern int terminalSignalReceived;

/** main function of the link monitor callback thread. */
void *link_monitor_thread(void *updateLinkStatusFunc)
{
	int stdNetlinkMonitorFd = CMS_INVALID_FD;  /* standard way to get link events */
	BcmNetlinkCallbacks callbacks = {0};
	sigset_t mask;
	int rc;

	// set all
	sigfillset(&mask);

	/*  masked all the signals for this thread to prevent from returning "EINTR" error
	 *  when it is blocking at system calls and library functions due to interruption
	 *  by signal handlers.
	 */
	rc = pthread_sigmask(SIG_BLOCK, &mask, NULL);
	if (rc != 0) {
		bcmuLog_error("pthread_sigmask error:%d, %s\n", rc, strerror(rc));
		return NULL;
	}

	if (updateLinkStatusFunc)
	{
		callbacks.updateLinkStatus = updateLinkStatusFunc;
	}

	stdNetlinkMonitorFd = sysUtl_openNetlinkSocket(NETLINK_ROUTE,
			(unsigned int) sysUtl_gettid(),
			RTMGRP_LINK);
	if (stdNetlinkMonitorFd < 0)
	{
		bcmuLog_error("Could not create netlink socket!");
		return NULL;
	}

	while (!terminalSignalReceived)
	{
		int rc;
		fd_set readFds;
		struct timeval tv;

		FD_ZERO(&readFds);
		FD_SET(stdNetlinkMonitorFd, &readFds);
		// set a timeout to check terminalSignalReceived
		tv.tv_sec = 2;
		tv.tv_usec = 0;
		rc = select(stdNetlinkMonitorFd+1, &readFds, NULL, NULL, &tv);
		if (rc > 0)
		{
			if (FD_ISSET(stdNetlinkMonitorFd, &readFds))
			{
				processStdNetlinkMonitor(stdNetlinkMonitorFd, &callbacks);
			}
		}
	}

	close(stdNetlinkMonitorFd);

	return NULL;
}
