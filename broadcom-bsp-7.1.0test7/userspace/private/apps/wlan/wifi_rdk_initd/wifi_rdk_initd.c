/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

 Copyright (c) 2019 Broadcom
 All Rights Reserved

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

#include <stdio.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"

#include "sysutil.h"
SINT32 shmId = UNINITIALIZED_SHM_ID;
void *msgHandle = NULL;
CompMdProcessMsgConfig msgConfig;


static SINT32 wifi_cli_main();


static void usage()
{
	printf("usage: wifi_rdk_initd [-v num]\n");
	return;
}


// Used by daemonization code(!foreground)
static SINT32 parent_pid = -1;
static SINT32 parent_got_hup = 0;
void sighup_catcher(int sig __attribute__ ((unused)))
{
	parent_got_hup = 1;
}


SINT32 mdmInitialized = 1;

int wifi_hal_processSpecificMsg(CmsMsgHeader *msg)
{
	int msgProcessed = 0;

	bcmuLog_notice("got msg type=0x%x src=%d (0x%x) dst=%d (0x%x) wordData=%d dataLength=%d",
		msg->type, msg->src, msg->src, msg->dst, msg->dst,
		msg->wordData, msg->dataLength);

	switch (msg->type)
	{
		case CMS_MSG_PUBLISH_EVENT:
		case CMS_MSG_UNPUBLISH_EVENT:
		case CMS_MSG_SUBSCRIBE_EVENT:
		case CMS_MSG_UNSUBSCRIBE_EVENT:
		case CMS_MSG_TR69_ACTIVE_NOTIFICATION:
		case CMS_MSG_WAN_LINK_UP:
		case CMS_MSG_WAN_LINK_DOWN:
			/* ignore this..  this event is published in BDK */
			bcmuLog_notice("Got and ignored WAN_LINK_UP/DOWN from %d (0x%d)",
				msg->src, msg->src);
			msgProcessed = 1;
			break;

		case CMS_MSG_APP_LAUNCHED:
			bcmuLog_notice("Got APP_LAUNCHED from %d (0x%d)",
				msg->src, msg->src);
			msgProcessed = 1;
			break;

		case CMS_MSG_APP_TERMINATED:
			bcmuLog_notice("Got APP_TERMINATED from %d (0x%d)",
				msg->src, msg->src);
			msgProcessed = 1;
			break;

		default:
			// Leave msgProcessed at 0 so the common message processing function
			// will try to process this message.
			break;
	}

	// compMd_processMsg will free the msg buf, so don't do it here.
	return msgProcessed;
}

/* main function of wifi HAL thread. */
//void *wifi_hal_thread_main(void)
void *wifi_hal_thread_main(void *context __attribute__ ((unused)))
{
	CompMdProcessMsgConfig msgConfig;
	// Since we are a multi-threaded process, add thread id to the logs.
	bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
	bcmuLog_notice("Entered: thread id=%d", sysUtl_getThreadId());
	memset(&msgConfig, 0, sizeof(msgConfig));
	msgConfig.msgHandle = msgHandle;
	bcmuLog_notice(" !!!!! shmId is :%d\n", shmId);
	msgConfig.shmIdPtr = &shmId;
	msgConfig.mdmInitializedPtr = &mdmInitialized;
	bcmuLog_notice(" !!!!! mdm initlized:%d\n", *(msgConfig.mdmInitializedPtr));
	msgConfig.processSpecificCmsMessageFp = wifi_hal_processSpecificMsg;
	sleep(1);
	while (1)
	{
		compMd_processMsg(&msgConfig);
	}
	return NULL;
}

int main(int argc, char **argv)
{
	SINT32 r = 0, c, logLevelNum = 0;
	UBOOL8 useConfiguredLogLevel = TRUE;
	BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;
	UBOOL8 foreground = FALSE;
	BcmRet ret;

	/* parse command line args */
	while ((c = getopt(argc, argv, "fv:")) != -1)
	{
		switch (c)
		{
			case 'f':
				foreground = TRUE;
				break;

			case 'v':
				logLevelNum = atoi(optarg);
				if (logLevelNum == 0)
				{
					logLevel = BCMULOG_LEVEL_ERR;
				}
				else if (logLevelNum == 1)
				{
					logLevel = BCMULOG_LEVEL_NOTICE;
				}
				else
				{
					logLevel = BCMULOG_LEVEL_DEBUG;
				}
				useConfiguredLogLevel = FALSE;
				break;

			default:
				usage();
				printf("%s: bad arguments, exit\n", argv[0]);
				exit(-1);
		}
	}

	// if launched as CLI, always run in foreground.
	if (compMd_launchedAsCli(argv[0]))
	{
		foreground = TRUE;
	}

	/*
	 * If not running in foreground, create a child that will run as the
	 * daemon.  The parent will keep SYSV init from continuing until it gets
	 * a signal from the child (SIGHUP) that everything is read.
	 */
	if (!foreground)
	{
		SINT32 pid;

		parent_pid = getpid();
		pid = fork();
		if (pid < 0)
		{
			printf("%s: could not fork!  Startup failed.\n", argv[0]);
			exit(-1);
		}

		if (pid  > 0)
		{
			/* this is the parent */
			signal(SIGHUP, sighup_catcher);
			signal(SIGCHLD, sighup_catcher);  // in case child dies
			while (parent_got_hup == 0)
			{
				sleep(30);
			}
			if (!parent_got_hup)
			{
				printf("%s: child daemon process not initialized!\n", argv[0]);
				exit(-1);
			}
			exit(0);
		}

		// Child process calls this to cleanup and setup its environment.
		compMd_initDaemon();
	}

	if (useConfiguredLogLevel)
	{
		// TODO: read saved logLevel from MDM and set it.
	}
	else
	{
		bcmuLog_setLevel(logLevel);
	}

	if (compMd_launchedAsCli(argv[0]))
	{
		ret = compMd_initCli(WIFI_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_WIFI,
			WIFI_MSG_BUS, &msgHandle, &shmId);
		if (ret != BCMRET_SUCCESS)
		{
			bcmuLog_error("wifi_cli init failed ret=%d", ret);
			exit(-1);
		}
		r = wifi_cli_main();
	}
	else
	{
		/* pass the log level number to wlssk, wifi_msg too */
		/* namespace registration (first arg) is not applicable in RDK. */
		ret = compMd_initWiFi(NULL, &msgHandle, &shmId, logLevelNum);
		if (ret != BCMRET_SUCCESS)
		{
			bcmuLog_error("wifi_md init failed ret=%d", ret);
			exit(-1);
		}

		{
			if (parent_pid != -1)
			{
				// Let parent know iniialization is done.
				kill(parent_pid, SIGHUP);
			}

			wifi_hal_thread_main(NULL);
		}
	}

	return r;

}  /* End of main() */


/* This is the main loop of the wifi CLI.
*/
SINT32 wifi_cli_main()
{
	printf("\n\nEntering wifi CLI:\n");
	while (mdmCli_keepLooping())
	{
		mdmCli_processCliInput();
	}
	return 0;
}
