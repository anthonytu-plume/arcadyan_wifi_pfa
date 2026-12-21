/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <errno.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <tables.h>
#include <log.h>
#include <qoed_local.h>

#undef pthread_mutex_t
#undef pthread_mutex_lock
#undef pthread_mutex_unlock
static pthread_mutex_t log_lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
static pthread_t tid;

static struct log_file *log_list[] = {
	&qoedcfg.log.main,
};

/* --- functions --- */
static int rotate_log(struct log_file *log, int max_size)
{
	char backup_path[256];
	char cmd[512];
	struct stat stat = {};
	FILE *fp;
	int ret;

	if (!log->path)
		return 0;

	pthread_mutex_lock(&log_lock);
	fp = log->fp;
	ret = fp ? fstat(fileno(fp), &stat) : 0;
	if (ret || stat.st_size < max_size) {
		pthread_mutex_unlock(&log_lock);
		return 0;
	}

	if (fp)
		fclose(fp);
	log->fp = NULL;

	/* rename current log as .bak, then try to gzip it to save space */
	sprintf(backup_path, "%s.bak", log->path);
	unlink(backup_path);
	rename(log->path, backup_path);
	sprintf(backup_path, "%s.bak.gz", log->path);
	unlink(backup_path);
	sprintf(cmd, "gzip %s.bak 2>/dev/null", log->path);
	system(cmd);

	log->fp = fopen(log->path, "w");

	/* if log was unable to open due to space issues, try removing the
	 * backup and reopening
	 */
	if (!log->fp && errno == ENOSPC) {
		unlink(backup_path);
		log->fp = fopen(log->path, "w");
	}
	pthread_mutex_unlock(&log_lock);

	if (!log->fp) {
		fprintf(stderr, "qoed: could not open new log file %s - %s (%d)\n",
			log->path, strerror(errno), errno);
	}

	return 1;
}

void log_start(struct log_file *log)
{
	log->enabled = 1;
	if (!log->fp && log->path) {
		log->fp = fopen(log->path, "a");
		if (!log->fp) {
			fprintf(stderr, "qoed: could not open log file %s - %s (%d)\n",
				log->path, strerror(errno), errno);
		}
	}
}

void log_stop(struct log_file *log)
{
	log->enabled = 0;

	/* force all open file handles to flush */
	fflush(NULL);
}

static void *log_thread(void *_)
{
	struct log_file *log;
	int count = 0;
	int i;

	debug("LOG thread started\n");
	while (!qoedrt.quit) {
		count++;
		if (count < 10) {
			usleep(100 * 1000);
			continue;
		}
		count = 0;

		for (i = 0; i < ARRAY_SIZE(log_list); i++) {
			log = log_list[i];
			if (!log->fp)
				continue;
			fflush(log->fp);
			rotate_log(log, log->max_size);
		}
	}
	debug("LOG thread stopped\n");
	return NULL;
}

int log_init(void)
{
	struct log_file *log;
	int i;
	int ret;

	/* force backup of old logs by "rotating" with max_size of 0 */
	for (i = 0; i < ARRAY_SIZE(log_list); i++) {
		log = log_list[i];

		rotate_log(log, 0);

		if (!log->enabled)
			log_start(log);
	}

	ret = pthread_create(&tid, NULL, log_thread, NULL);
	if (ret) {
		fprintf(stderr, "qoed: could not create log thread - %s (%d)\n",
			strerror(ret), ret);
		return ret;
	}

	return 0;
}

void log_exit(void)
{
	int i;

	debug("stopping logs...\n");

	/* disable logging, stop the logging thread, and finally close all the
	 * open log fps
	 */
	for (i = 0; i < ARRAY_SIZE(log_list); i++)
		log_stop(log_list[i]);

	debug("waiting for log thread...\n");
	pthread_join(tid, NULL);

	debug("closing log files...\n");
	for (i = 0; i < ARRAY_SIZE(log_list); i++) {
		if (!log_list[i]->fp)
			continue;
		fclose(log_list[i]->fp);
		log_list[i]->fp = NULL;
	}
	debug("log exited\n");
}

void log_print(struct log_file *log, const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);

	pthread_mutex_lock(&log_lock);
	if (!log->enabled || !log->fp)
		vprintf(fmt, args);
	else
		vfprintf(log->fp, fmt, args);
	pthread_mutex_unlock(&log_lock);

	va_end(args);
}
