/*
 * Frontend command-line utility for Linux RC layer
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: main.c 858151 2025-07-08 19:14:40Z $
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/file.h>
#include <errno.h>
#include <time.h>
#include <stdarg.h>
#include <bcmnvram.h>

#define WIFI_APPS_LOG_FILE "/rdklogs/logs/wifi_vendor_apps.log"

static char *wifi_setup_timestamp_filename = "/tmp/.wifi_setup_timestamp";
#define RC_MIN_DELAY_DEFAULT (3)
#ifdef RDKB
#define CCSP_WIFI_INIT_READY_FILENMAE "/tmp/wifi_initialized"
#define CCSP_WIFI_INIT_READY() (access(CCSP_WIFI_INIT_READY_FILENMAE, F_OK) == 0)
#endif /* RDKB */

static char *wifi_setup_lock_filename = "/tmp/wifi_setup_lock";

static char *wifi_setup_nvram_log = "/tmp/.wifi_setup_nvram_log";
static char *wifi_setup_nvram_log_last = "/tmp/.wifi_setup_nvram_log_last";

#ifdef BCA_CPEROUTER_EDPD
extern void wldpd_preinit(char *);
extern void wldpd_postinit(char *);
#endif  /* BCA_CPEROUTER_EDPD */

extern int nvram_set_novalidation(const char *name, const char *value);
int g_console_log = 0; /* dump log to console (default=0) */

void dbg(const char *fmt, ...)
{
	va_list args;
#ifdef RDKB
	FILE *fp = NULL;
	time_t ltime;
	char utcstring[64] = {0};
	struct tm time_info = {0};

	ltime = time(NULL);
	localtime_r(&ltime, &time_info);
	asctime_r(&time_info, utcstring);
	if (utcstring[strlen(utcstring) - 1] == '\n')
		utcstring[strlen(utcstring) - 1] = '\0';

	va_start(args, fmt);
	if (g_console_log) {
		FILE *console_fd = NULL;
		console_fd = fopen("/dev/console", "w");
		if (console_fd) {
			char tmpBuf[128] = {0};
			char outBuf[160] = {0};
			vsnprintf(tmpBuf, sizeof(tmpBuf), fmt, args);
			snprintf(outBuf, sizeof(outBuf), "\e[0;33m%s : %s\e[0m", utcstring, tmpBuf);
			fprintf(console_fd, outBuf);
			fflush(console_fd);
			fclose(console_fd);
		}
	}

	fp = fopen(WIFI_APPS_LOG_FILE, "a");
	if (fp) {
		fprintf(fp, "%s : ", utcstring);
		vfprintf(fp, fmt, args);
		fflush(fp);
		fclose(fp);
        }
	va_end(args);
#else /* RDKB */
	va_start(args, fmt);
	vfprintf(stdout, fmt, args);
	va_end(args);
#endif /* RDKB */
}

static int
pid_name(pid_t pid, char *name, int size)
{
	FILE *fd;
	char path[256], format[32] = {0};

	snprintf(path, sizeof(path), "/proc/%u/comm", pid);
	fd = fopen(path, "r");
	if (fd < 0) {
		dbg("%s: open %s failed!\n", __FUNCTION__, path);
		return -1;
	}
	/* leave one byte for string terminator. */
	snprintf(format, sizeof(format), "%%%03ds\n", size - 1);

	if (fscanf(fd, (const char *)format, name) != 1) {
		/* There is a '\n' at the end */
		dbg("%s: get name for pid=%u failed!\n", __FUNCTION__, pid);
		fclose(fd);
		return -2;
	}
	name[size - 1] = '\0';

	fclose(fd);
	return 0;
}

int
wifi_setup_restart_timestamp(int set)
{
	FILE *fp = NULL;
	int ret = -1;
	int ts;

	if (set) {
		ts = (int)time(NULL);
		fp = fopen(wifi_setup_timestamp_filename, "w");
		if (fp) {
			fprintf(fp, "%d", ts);
			fclose(fp);
			ret = ts;
		}
	} else {
		fp = fopen(wifi_setup_timestamp_filename, "r");
		if (fp) {
			fscanf(fp, "%d\n", &ts);
			fclose(fp);
			ret = ts;
		}
	}
	return ret;
}

int
main(int argc, char **argv) {
	int fd, i;
	pid_t ppid = getppid(), pid = getpid();
	char buf[256], ppid_name[256];
	char *pBuf = buf, *bufEnd = buf + sizeof(buf) - 1;
	int rem_size = sizeof(buf), size = 0, ret = 0;
	int rc_restart_delay = 0;
	char *strDelay;
	int ts, dt, rc_delay_reqd = 0;
	int rc_restart = 0;
	char *pValue = NULL;

#ifdef BCA_CPEROUTER_RDK
{
	/* check uboot var: 'console_log' */
	FILE *env_fd = fopen("/proc/environment/console_log", "r");
	if (env_fd) {
		int ch = fgetc(env_fd);
		g_console_log = (ch == '1') ? 1 : 0;
		fclose(env_fd);
	}
}
#endif /* BCA_CPEROUTER_RDK */

	/* check nvram var: 'console_log', override if exists */
	pValue = nvram_get("console_log");
	if (pValue) {
		g_console_log = (!strncmp(pValue, "1", 1)) ? 1 : 0;
	}

	if (pid_name(ppid, ppid_name, sizeof(ppid_name)) < 0) {
		dbg("%s: get ppid=%u name failed.\n", argv[0], ppid);
		snprintf(ppid_name, sizeof(ppid_name), "%s", "UNKNOWN");
	}

	//copy the parameters as is
	for (i = 0; i < argc; ++i) {
		if (i == 0) {
			if (!strncmp(argv[0], "erase", strlen("erase"))) {
				size = snprintf(buf, rem_size, "_wifi_setup.sh erase");
				break;
			}
			size = snprintf(buf, rem_size, "_wifi_setup.sh");
		} else {
			size = snprintf(pBuf, rem_size, " %s", argv[i]);
		}

		if (size < 0) {
			dbg("%s: ppid=%u[%s], pid=%u, snprintf failed, %s\n",
				argv[0], ppid, ppid_name, pid, strerror(errno));
			return -1;
		}
		pBuf += size;
		if (pBuf >= bufEnd) {
			dbg("%s: ppid=%u[%s], pid=%u, snprintf failed, insufficient cmd buf\n",
				argv[0], ppid, ppid_name, pid);
			return -1;
		}
		rem_size -= size;
	}

	if (argc > 1 && (!strncmp(argv[1], "restart", sizeof("restart")) ||
		!strncmp(argv[1], "restart_security_daemons", sizeof("restart_security_daemons")))) {
		rc_delay_reqd = 1;
		strDelay = nvram_get("rc_restart_min_delay");
		rc_restart_delay = (strDelay ? atoi(strDelay) : RC_MIN_DELAY_DEFAULT);
	}

	if (argc > 1 && !strncmp(argv[1], "restart", sizeof("restart"))) {
		rc_restart = 1;
	}

#ifdef RDKB
	if (!CCSP_WIFI_INIT_READY()) {
		rc_delay_reqd = 0;
		dbg("%s %u[%s], pid=%u, CcspWifiSsp not ready yet, skip rc delay\n",
			argv[0], ppid, ppid_name, pid);
	}
#endif /* RDKB */
	/* Initially, I tried to use named semaphore here to synchronize
	 * the exectuation of _wifi_setup.sh, but if process holds the
	 * semaphore does not exit normally, the semaphore cannot be released,
	 * which blocks future execution of _wifi_setup.sh.
	 * But lock on a specific file can be released when the calling process
	 * crashes.
	 */
	fd = open(wifi_setup_lock_filename, O_RDONLY | O_CREAT | O_CLOEXEC,
			S_IRUSR | S_IRGRP | S_IROTH);
	if (fd < 0) {
		dbg("%s: ppid=%u[%s], pid=%u, lock file open failed, %s\n",
			argv[0], ppid, ppid_name, pid, strerror(errno));
		return -1;
	}

	dbg("%s: ppid=%u[%s], pid=%u, wait lock\n", argv[0], ppid, ppid_name, pid);
	if (flock(fd, LOCK_EX) < 0) {
		dbg("%s: ppid=%u[%s], pid=%u, flock failed, %s\n",
			argv[0], ppid, ppid_name, pid, strerror(errno));
		(void)close(fd);
		return -1;
	}

	if (rc_restart && !nvram_match("rc_restart_dirty", "1") && !nvram_match("cmwifi_mesh_cert", "1") &&
		!nvram_match("cmwifi_mesh_svt_test", "1")) {
		dbg("%s %u[%s], pid=%u, nvram is not changed, rc restart not required\n",
			argv[0], ppid, ppid_name, pid);
#if RDKB
		printf("%s %u[%s], pid=%u, nvram is not changed, rc restart not required\n",
			argv[0], ppid, ppid_name, pid);
#endif /* RDKB */
		goto exit;
	}

	if (rc_delay_reqd) {
		ts = wifi_setup_restart_timestamp(0);
		if (ts < 0)
			dt = rc_restart_delay;
		else
			dt = time(NULL) - ts;

		if (dt < 0) {
			dbg("%s: time API has issues!\n", argv[0]);
		} else if (dt < rc_restart_delay) {
			dbg("%s %u[%s], pid=%u, consecutive rc restart, add delay for %d secs\n",
				argv[0], ppid, ppid_name, pid, rc_restart_delay - dt);
			sleep(rc_restart_delay - dt);
		}
	}

	dbg("%s: ppid=%u[%s], pid=%u, execute \"%s\"\n", argv[0], ppid, ppid_name, pid, buf);
#ifdef BCA_CPEROUTER_EDPD
	if (argc > 2 && strncmp(argv[1], "restart", 7) == 0) {
		wldpd_preinit(argv[2]);
	}
#endif /* BCA_CPEROUTER_EDPD */
	ret = system(buf);
	if (ret == -1) {
		dbg("%s: ppid=%u[%s], pid=%u, fork failed\n",
			argv[0], ppid, ppid_name, pid);
	} else {
		if (WIFEXITED(ret) && WEXITSTATUS(ret) == 0) {
			dbg("%s: ppid=%u[%s], pid=%u, \"%s\" succeeded\n",
				argv[0], ppid, ppid_name, pid, buf);
		} else {
			dbg("%s: ppid=%u[%s], pid=%u, \"%s\" failed\n",
				argv[0], ppid, ppid_name, pid, buf);
		}
	}

#ifdef BCA_CPEROUTER_EDPD
	if (argc > 2 && strncmp(argv[1], "restart", 7) == 0) {
		wldpd_postinit(argv[2]);
	}
#endif /* BCA_CPEROUTER_EDPD */

	if (rc_delay_reqd)
		wifi_setup_restart_timestamp(1);

exit:
	if (rc_restart) {
		nvram_set_novalidation("rc_restart_dirty", "0");
		rename(wifi_setup_nvram_log, wifi_setup_nvram_log_last);
	}

	(void)flock(fd, LOCK_UN);
	(void)close(fd);
	return 0;
}
