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

#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <getopt.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "bcmnvram.h"
#include "wlssk.h"
#include "wlssk_common.h"
#include "wlsysutil.h"
#include "bcm_fsutils.h"
#include "cms_tmr.h"
#include "cms_util.h"

/* for the Broadcom board driver ioctl codes, in bcmdrivers/opensource/include/bcm963xx */
#include <sys/stat.h>
#include "board.h"
#include "bcm_boarddriverctl.h"

#include "wlssk_bus.h"
#include "debug.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms.h"

#ifdef BUILD_NEO_BDK
extern int  cms_init(void);
#else
extern int  cms_init(UBOOL8 isDistributedMdm);
#endif /* BUILD_NEO_BDK */
extern void cms_cleanup(void);
static int cms_initialized = 0;
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

extern int act_wl_cnt;  /* defined in wldpd library */

#ifndef BUILD_NEO_BDK
#include "event.h"
SINT32 shmId = 0;
int wlevent_init_done = 0;
#endif /* !BUILD_NEO_BDK */

/* Track which subsystems have been initialized for proper cleanup */
static int log_initialized = 0;
int ubus_initialized = 0;

int terminalSignalReceived = 0;

int restartRequired        = 0;
unsigned long restartTargetMask      = 0x00000;

#ifdef RDK_BUILD
static volatile sig_atomic_t sigusr2_received = 0;
static volatile sig_atomic_t sigusr2_sender_pid = 0;
#endif

int wlssk_init_done = 0;
void *tmrHandle = NULL;

/*  We hope default bridge interface is ready before wlssk is launched because
 *  wlssk have to fill in the nvram "lan_hwaddr" with mac address of default bridge in
 *  the nvram restart process.
 *  Unfortunately, in BDK, it's possible that br0 has not yet been created when wlssk
 *  is running because ssk is initializing the Distributed MDM (BDK sysmgmt).
 *  So, adding "isBrReady" to indicate if br0 is created and up.
 *
 *  For classic CMS, we set "isBrReady" to "1" because ssk
 *  should already initialize the MDM(monolithic) before wlssk is launched.
 *
 *  For BDK, we subscribe PUBSUB_EVENT_INTERFACE event to sysdir for "br0" interface,
 *  and will set "isBrReady" according to the br0's link status reported by the received
 *  notification event.
 *  See processInterfaceEvent().
 *
 *  For other platform, the default bridge name would be defined in wlssk.h
 */
#if defined(BRCM_BDK_BUILD) && !defined(RDK_BUILD)
/* BDK, NEO BDK, BDK_OPENWRT */
int isBrReady = 0;
#else /* classic CMS, RDK, BaseShell */
int isBrReady = 1;
#endif /* BRCM_BDK_BUILD */

#ifdef RDK_BUILD
static void get_proc_name(pid_t pid, char *buf, size_t len)
{
	char path[64];
	int fd, n;

	snprintf(path, sizeof(path), "/proc/%d/comm", (int)pid);
	fd = open(path, O_RDONLY);
	if (fd < 0) { snprintf(buf, len, "<unknown>"); return; }
	n = read(fd, buf, len - 1);
	close(fd);
	if (n > 0)
	{
		buf[n] = '\0';
		if (buf[n - 1] == '\n') buf[n - 1] = '\0';
	}
	else
		snprintf(buf, len, "<unknown>");
}

static pid_t get_parent_pid(pid_t pid)
{
	char path[64], status_buf[512];
	int fd, n;
	pid_t ppid = 0;

	snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
	fd = open(path, O_RDONLY);
	if (fd < 0) return 0;
	n = read(fd, status_buf, sizeof(status_buf) - 1);
	close(fd);
	if (n > 0)
	{
		status_buf[n] = '\0';
		char *p = strstr(status_buf, "\nPPid:");
		if (p) sscanf(p, "\nPPid: %d", &ppid);
	}
	return ppid;
}
#endif /* RDK_BUILD */

static void signal_handler(int sigNum, siginfo_t *info, void *ctx)
{
	(void)ctx;
	if (sigNum == SIGUSR2)
	{
#ifdef RDK_BUILD
		sigusr2_sender_pid = (info != NULL) ? info->si_pid : 0;
		sigusr2_received = 1;
#else
		restartRequired = 1;
		restartTargetMask |= RESTART_ALL;
#endif
	}
	else if (sigNum == SIGTERM)
	{
		terminalSignalReceived = 1;
		if (bcmUtl_isShutdownInProgress())
		{
			exit(0);
		}
	}
}

#if defined(BRCM_ENGR_ONLY)
static void run_rc_local(void)
{
	int rc;
	char cmd[1024] = {0};
	struct stat tmp_stat;
	rc = devCtl_boardIoctl(BOARD_IOCTL_FLASH_READ, SCRATCH_PAD, "rclocal", 0,
			sizeof(cmd) - 1, cmd);

	if (rc >= 0 && rc < (int)(sizeof(cmd) - 1))
	{
		cmd[rc] = '\0';  /* Ensure null termination */
		if (stat(cmd, &tmp_stat) == 0)
		{
			bcmSystem(cmd);
		}
	}
}
#endif /* BRCM_ENGR_ONLY */

static void usage(char *progName)
{
#ifdef BUILD_NEO_BDK
	printf("usage: %s [-v logLevel]\n", progName);
#else
	printf("usage: %s -m shmId [-n] [-v logLevel]\n", progName);
	printf("       n: tell app that it is running in Distributed MDM mode\n");
#endif /* BUILD_NEO_BDK */
}

static void cleanup_all(void)
{
	/* Cleanup in reverse order of initialization */

	if (wlssk_init_done)
	{
		wlssk_cleanup();
		wlssk_init_done = 0;
	}

#ifndef BUILD_NEO_BDK
	wlevent_cleanup();
#endif /* !BUILD_NEO_BDK */

	if (log_initialized)
	{
		log_cleanup();
		log_initialized = 0;
	}

	if (ubus_initialized)
	{
		wlssk_bus_cleanup();
		ubus_initialized = 0;
	}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	if (cms_initialized)
	{
		cms_cleanup();
		cms_initialized = 0;
	}
#endif

	cmsTmr_cleanup(&tmrHandle);
}

int main(int argc, char** argv)
{
	int ret = -1;
	int c;
	int log_level = DEFAULT_LOG_LEVEL;
	unsigned long timeout = WLSSK_DELAY_TIMEOUT;
	char varValue[8] = {0};

#if !defined(BUILD_NEO_BDK) && (defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD))
	UBOOL8 isDistributedMdm = FALSE;
#endif /* !BUILD_NEO_BDK */

	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = signal_handler;
	sa.sa_flags = SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGUSR2, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);
	signal(SIGPIPE, SIG_IGN); /* Ignore SIGPIPE signals */

#ifdef BUILD_NEO_BDK
	while ((c = getopt(argc, argv, "v:")) != -1)
#else
	while ((c = getopt(argc, argv, "m:nv:")) != -1)
#endif /* BUILD_NEO_BDK */
	{
		switch (c)
		{
#ifndef BUILD_NEO_BDK
		case 'm':
			shmId = atoi(optarg);
			break;

		case 'n':
#if defined(BRCM_BDK_BUILD)
			isDistributedMdm = TRUE;
#else
			printf("ignore -n option since Distributed MDM is not supported!\n");
#endif
			break;
#endif /* !BUILD_NEO_BDK */

		case 'v':
			log_level = atoi(optarg);
			break;

		default:
			usage(argv[0]);
			printf("bad arguments, exit");
			exit(-1);
		}
	}

#if defined(BRCM_ENGR_ONLY)
	printf("WARNING: Dangerous BRCM_ENGR_ONLY is enabled in ssk\n");
	run_rc_local();
#endif /* BRCM_ENGR_ONLY */

	if (!act_wl_cnt)
	{
		fprintf(stdout, "\nNo Wifi Adapters found on system. "
				"Check hardware or software config.\n\n");
		goto exit;
	}

	if (cmsTmr_init(&tmrHandle) != CMSRET_SUCCESS)
	{
		fprintf(stderr, "cmsTmr_init failed\n");
		goto exit;
	}

	/* 1. log_init - set up logging based on -v command line option. */
	log_init(log_level);
	log_initialized = 1;

	/* 2. cms_init */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#ifdef BUILD_NEO_BDK
	if ((ret = cms_init()) != 0)
	{
		ERROR("cms_init failed: %d\n", ret);
		goto exit;
	}
#else
	if ((ret = cms_init(isDistributedMdm)) != 0)
	{
		goto exit;
	}
#endif /* BUILD_NEO_BDK */
	cms_initialized = 1;
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

#ifndef BUILD_NEO_BDK
	/** bind EAPD_WKSP_MEVENT_UDP_SPORT on loopback interface to listen MEVENT.
	 * If the binding fails, retry this in the mainloop. Before the initialization is done,
	 * wlssk could not receive association/disassociation events.
	 */
	wlevent_init();
#endif /* !BUILD_NEO_BDK */

	/* 3. ubus_init */
	if ((ret = wlssk_bus_init()) != 0)
	{
#ifdef BUILD_NEO_BDK
		ERROR("ubus_init failed: %d\n", ret);
		goto exit;
#endif /* BUILD_NEO_BDK */
	}
	else
	{
		ubus_initialized = 1;
	}

#if defined(BUILD_SMARTMESH_FOR_PRPL) || defined(BUILD_NEO_BDK)
	/* For prplOS/Neo BDK builds with tr181-wifi, nvram APIs route to TR-181 ODL data model.
	 * Wait for "WiFi." UBUS object to be published by tr181-wifi before setting nvram
	 * variables.
	 */
	if ((ret = wlssk_bus_wait_for_object("WiFi.", 30)) != 0)
	{
		ERROR("WiFi. UBUS object not available, exit for supervisor respawn\n");
		goto exit;
	}
#endif

	sprintf(varValue, "%d", act_wl_cnt);
	// for wifi Web-CGI usage.
	// we shall review these in a mean time if web design changed.
	nvram_set("wlInterface", varValue);

	/**  We will check if default bridge is ready in wlssk_init().
	 *  If default bridge is not ready, wlssk_init will do nothing.
	 *  But it might be done later once receiving notification event that
	 *  reports bridge is created and up.
	 *  See processInterfaceEvent().
	 */
	wlssk_init();

	while (!terminalSignalReceived)
	{
		UINT32 nextEventMs;

		wlssk_run_once(timeout);

		/* Reset timeout to default max before calculating next timer event */
		timeout = WLSSK_DELAY_TIMEOUT;
		/*
		 * service all timer events that are due
		 * (there may be no events due if we woke up from external events).
		 */
		cmsTmr_executeExpiredEvents(tmrHandle);
		cmsTmr_getTimeToNextEvent(tmrHandle, &nextEventMs);

		if (nextEventMs < timeout) {
			timeout = nextEventMs;
		}

#ifndef BUILD_NEO_BDK
		if (!wlevent_init_done)
		{
			wlevent_init();
		}
#endif /* !BUILD_NEO_BDK */

		/* Poll / reconnect UBUS if needed */
		wlssk_bus_poll();

		if (!wlssk_init_done)
		{
			wlssk_init();
		}

#ifdef RDK_BUILD
		if (sigusr2_received)
		{
			pid_t sender_pid = (pid_t)sigusr2_sender_pid;
			sigusr2_received = 0;
			sigusr2_sender_pid = 0;

			char sender_name[64], parent_name[64];
			pid_t ppid = get_parent_pid(sender_pid);

			get_proc_name(sender_pid, sender_name, sizeof(sender_name));
			if (ppid > 0)
				get_proc_name(ppid, parent_name, sizeof(parent_name));
			else
				snprintf(parent_name, sizeof(parent_name), "<unknown>");

			fprintf(stderr, "wlssk: SIGUSR2 from pid=%d (%s), parent pid=%d (%s)\n",
			        (int)sender_pid, sender_name, (int)ppid, parent_name);
		}
#endif /* RDK_BUILD */

		if (restartRequired && wlssk_init_done)
		{
			DEBUG("process wlssk restart\n");

			/* In the first wlssk start, _libwldpd_init() will check this */
			if (wldpd_wldrv_ready() != 0)
			{
				fprintf(stderr, "process wlssk restart failed! Re-try later\n");
				continue;
			}

			restartRequired = FALSE;
			wlssk_restart(restartTargetMask);
			DEBUG("done !!!\n");
			restartTargetMask = 0;
		}
	}

	ret = 0;

exit:
	cleanup_all();
	return ret;
} /* main */
