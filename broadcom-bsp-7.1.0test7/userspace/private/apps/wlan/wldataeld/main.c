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
#include <signal.h>
#include <getopt.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>


#include "cms_mdm.h"
#include "collection.h"
#include "encapsulation.h"
#include "notify_queue.h"
#include "ctl_main.h"


/* ============  Global Var  ============ */

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
UBOOL8 isDistributedMdm = FALSE;
SINT32 shmId = UNINITIALIZED_SHM_ID;
#endif

int verbose_mode = 0;
static int terminalSignalReceived = 0;

/* ============  Function    ============ */

extern void Collection_Timer_test(void);


static void signal_handler(int sigNum)
{
	switch (sigNum)
	{
		case SIGUSR2:
#if 1
{
			extern int Collection_Thread_Debug_action(void);
			Collection_Thread_Debug_action();
}
#endif
			break;

		case SIGTERM:
		default:
			terminalSignalReceived = 1;
			printf("#### %s:%d #### terminalSignalReceived:%d\n",
				__FUNCTION__, __LINE__, terminalSignalReceived);
			break;
	}
}


static void usage(char *progName)
{
	printf("usage: %s -m shmId [-n] [-v]\n", progName);
	printf("       n: tell app that it is running in Distributed MDM mode\n");
	printf("       v: Verbose mode\n");
}


int main(int argc, char** argv)
{
	int ret = 0;
	SINT32 c;

	if (strcmp(argv[0], "wldataelm_ctl") == 0)
	{
		ret = ctl_main(argc, argv);
		return ret;
	}

	signal(SIGUSR2, signal_handler);
	signal(SIGTERM, signal_handler);

	/* parse command line args */
	while ((c = getopt(argc, argv, "m:nv")) != -1)
	{
		switch (c)
		{
			case 'm':
				shmId = atoi(optarg);
				break;

			case 'n':
#if defined(BRCM_BDK_BUILD)
				isDistributedMdm = TRUE;
#else
				printf("ignore -n option since Distributed MDM "
						"is not supported!\n");
#endif
				break;

			case 'v':
				verbose_mode = 1;
				break;

			default:
				usage(argv[0]);
				printf("bad arguments, exit");
				exit(-1);
		}
	}

//    /* set signal masks */
//    signal(SIGPIPE, SIG_IGN); /* Ignore SIGPIPE signals */


#if defined(USE_ULOG)
	log_init();
#endif


	//Initial Collection and Encaplusion Thread ..
	if (RET_OK != Database_Init())
		goto exit;

	if (verbose_mode == 0)
	{
		int fd = -1;
		fd = open("/dev/null", O_RDWR);
		if (fd > 0) {
			dup2(fd, 0);
			dup2(fd, 1);
			dup2(fd, 2);
			close(fd);
		}
	}

	system("rm -f /var/wldataeld_notify > /dev/null");

	Collection_Thread_Init();
	Encap_Thread_Init();

	while (!terminalSignalReceived)
	{
		sleep(5);
		//printf("#### %s:%d #### Main loop\n", __FUNCTION__, __LINE__);
	}

	//Deinitial Collection and Encaplusion Thread ..
	Encap_Thread_Deinit();
	Collection_Thread_Deinit();
	Database_Deinit();

	system("rm -f /var/wldataeld_notify > /dev/null");

#if defined(USE_ULOG)
	log_cleanup();
#endif
exit:

	DEBUG("exit");

	return ret;
} /* main */
