/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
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
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <getopt.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <string.h>
#include <sched.h>
#include <signal.h>
#include <unistd.h>

#include <linux/types.h>
#include <bcmdpi.h>
#include <qoed.h>
#include <qoed_local.h>
#include <classifier.h>

/* ----- variables ----- */
struct qoed_runtime qoedrt = {};

struct qoed_config qoedcfg = {
	.ds_qos_enabled	= 1,
	.log = {
		.main = {
			.level		= 1,
			.path		= "/var/log/qoed.log",
			.max_size	= 8 * 1024 * 1024,
		},
	},
};

static pthread_mutex_t sig_lock;
static pthread_cond_t sig_cond;
static volatile sig_atomic_t last_signo;
static int signals_to_catch[] = {
	SIGABRT,
	SIGALRM,
	SIGBUS,
	SIGCHLD,
	SIGFPE,
	SIGHUP,
	SIGINT,
	SIGPIPE,
	SIGQUIT,
	SIGSEGV,
	SIGTERM,
	SIGUSR1,
	SIGXFSZ,
};

/* ----- functions ----- */
static const char *short_opts = "+hvf";
static struct option long_opts[] = {
	{"help",	no_argument,	0,	'h'},
	{"verbose",	no_argument,	0,	'v'},
	{"foreground",	no_argument,	0,	'f'},
#if TEST_CLASSIFIER_SUPPORT
	{"test-classifier",	no_argument,	0,	 256 },   /* long-only */
#endif
	{0, 0, 0, 0},
};

static void qoed_print_help(void)
{
	printf("usage: qoed [OPTION]\n");
	printf("\n");
	printf("===== General options =====\n");
	printf("   -v, --verbose\n");
	printf("           Increase or decrease the logging verbosity.\n");
	printf("   -f, --foreground\n");
	printf("           Do not run as a daemon.\n");
	printf("   -h, --help\n");
	printf("           Print this help text.\n");
#if TEST_CLASSIFIER_SUPPORT
	printf("   --test-classifier\n");
	printf("           Key TIs on connection dst_port; disable all other classifiers.\n");
#endif
}

static int qoed_arguments(int argc, char *argv[])
{
	int ret = 0;

	/* initialize options parsing */
	optind = 1;
	opterr = 0;

	while (!ret) {
		int index = -1;
		int c;

		c = getopt_long(argc, argv, short_opts, long_opts, &index);
		if (c == -1) {
			if (optind + 1 < argc) {
				optind++;
				continue;
			} else {
				break;
			}
		} else if (c == '?') {
			if (index >= 0 && index < ARRAY_SIZE(long_opts)) {
				err("No parameter passed for argument '%s'\n",
				    long_opts[index].name);
				ret = 1;
			}
		} else if (c == 'f') {
			qoedcfg.foreground = 1;
		} else if (c == 'v') {
			qoedcfg.log.main.level++;
#if TEST_CLASSIFIER_SUPPORT
		} else if (c == 256) {
			qoedcfg.test_classifier = 1;
			notice("test classifier enabled: TIs keyed on connection dst_port; "
			       "all other classifiers disabled\n");
#endif
		} else if (c == 'h') {
			qoed_print_help();
			qos_print_help();
			exit(0);
		}
	}

	return 0;
}

static inline void print_backtrace(int signo)
{
	void *bt[40] = {};
	char **syms;
	int size, i;

	print_cont("----------------------------------\n");
	print_cont("Caught signal %d (%s)\n", signo, strsignal(signo));

	size = backtrace(bt, ARRAY_SIZE(bt));
	syms = backtrace_symbols(bt, size);
	if (syms) {
		for (i = 0; i < size; i++)
			print_cont("%s\n", syms[i]);
		free(syms);
	} else {
		print_cont(" [no backtrace symbols obtained]\n");
	}

	print_cont("----------------------------------\n");
}

static void signal_handler(int signo, siginfo_t *info, void *data)
{
	last_signo = signo;

	/* most of the actual stuff to do on signals is done in main_loop() */
	switch (signo) {
	case SIGABRT:
	case SIGBUS:
	case SIGFPE:
	case SIGSEGV:
		/* prevent recursive signals */
		signal(signo, SIG_DFL);

		print_backtrace(signo);
		log_stop(&qoedcfg.log.main);

		raise(signo);
		break;
	case SIGTERM:
	case SIGINT:
		if (qoedrt.quit) {
			fprintf(stderr, "Force killing app!\n");
			abort();
		}
		qoedrt.quit = 1;
		break;
	default:
		break;
	};
}

static int register_signal_handlers(void)
{
	struct sigaction action = {
		.sa_sigaction	= signal_handler,
		.sa_flags	= SA_SIGINFO,
	};
	int i;

	for (i = 0; i < ARRAY_SIZE(signals_to_catch); i++)
		sigaction(signals_to_catch[i], &action, NULL);

	return 0;
}

static int qoed_init_daemon(void)
{
	FILE *f;
	struct stat stats;
	int fd, pid;

	if (!stat(PID_FILE_PATH, &stats)) {
		f = fopen(PID_FILE_PATH, "r");
		if (!f) {
			fprintf(stderr, "pid file \"%s\" exists, but cannot be opened!\n",
				PID_FILE_PATH);
			return -1;
		}

		fscanf(f, "%d", &pid);
		fclose(f);

		if (!pid) {
			notice("pid file \"%s\" exists, but has no valid pid\n",
			       PID_FILE_PATH);
		} else if (kill(pid, 0) && errno == ESRCH) {
			notice("stale pid file \"%s\"\n",
			       PID_FILE_PATH);
		} else {
			fprintf(stderr, "qoed is already running; pid %d\n",
				pid);
			return -1;
		}

		unlink(PID_FILE_PATH);
	}

	if (!qoedcfg.foreground) {
		if (daemon(1, 1)) {
			error("could not daemonize process: %s (%d)\n",
			      strerror(errno), errno);
			goto err;
		}
	}

	fd = open(PID_FILE_PATH, O_RDWR | O_CREAT, 0644);
	if (fd < 0) {
		error("unable to create pidfile \"%s\": %s (%d)\n",
		      PID_FILE_PATH, strerror(errno), errno);
		goto err;
	}

	f = fdopen(fd, "r+");
	if (!f) {
		error("unable to fdopen pidfile: %s (%d)\n", strerror(errno),
		      errno);
		goto err_close_fd;
	}

	if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
		error("can't lock pidfile \"%s\": %s (%d)\n", PID_FILE_PATH,
		      strerror(errno), errno);
		goto err_close_file;
	}

	if (!fprintf(f, "%d\n", getpid())) {
		error("couldn't write pid to pidfile: %s (%d)\n",
		      strerror(errno), errno);
		goto err_close_file;
	}
	fflush(f);

	flock(fd, LOCK_UN);
	fclose(f);

	return 0;

err_close_file:
	fclose(f);
err_close_fd:
	close(fd);
err:
	return -1;
}

static void qoed_deinit_daemon(void)
{
	unlink(PID_FILE_PATH);
}

static void main_loop(void)
{
	struct timespec ts;

	pthread_mutex_lock(&sig_lock);
	while (!last_signo && !qoedrt.quit) {
		clock_gettime(CLOCK_REALTIME, &ts);
		ts.tv_nsec += POLL_TIMEOUT_MS * 1000 * 1000;
		if (ts.tv_nsec >= 1000000000L) {
			ts.tv_sec += ts.tv_nsec / 1000000000L;
			ts.tv_nsec %= 1000000000L;
		}
		pthread_cond_timedwait(&sig_cond, &sig_lock, &ts);
	}
	pthread_mutex_unlock(&sig_lock);

	/* printing inside the signal handler is not safe, so print signal info
	 * from the main thread when woken up
	 */
	switch (last_signo) {
	case SIGABRT:
	case SIGBUS:
	case SIGFPE:
	case SIGSEGV:
		err("Caught signal %d (%s): Dying\n", last_signo,
		    strsignal(last_signo));
		break;
	case SIGTERM:
	case SIGINT:
		info("Caught signal %d (%s): Quitting\n", last_signo,
		     strsignal(last_signo));
		qoedrt.quit = 1;
		break;
	case SIGCHLD:
		trace("Caught signal %d (%s): Ignoring\n", last_signo,
		      strsignal(last_signo));
		break;
	case 0:
		break;
	default:
		info("Caught signal %d (%s): Ignoring\n", last_signo,
		     strsignal(last_signo));
		break;
	}

	last_signo = 0;
}

int main(int argc, char *argv[])
{
	const struct app_classifier *mod;
	struct sched_param sp = {};
	int ret, i;

	register_signal_handlers();
	qoed_arguments(argc, argv);
	ret = qoed_init_daemon();
	if (ret)
		return ret;

	/* update scheduling priority */
	sp.sched_priority = sched_get_priority_max(SCHED_OTHER);
	ret = sched_setscheduler(0, SCHED_OTHER, &sp);
	if (ret)
		err("could not update thread priority: %s\n", strerror(errno));

	ret = log_init();
	if (ret)
		goto out;

	/* initialize boot id */
	random_bytes(&qoedrt.boot_id, sizeof(qoedrt.boot_id));
	print("Boot id: %u\n", qoedrt.boot_id);

	ret = tables_init();
	if (ret)
		goto out_cleanup_logs;
	ret = events_init();
	if (ret)
		goto out_cleanup_tables;
	ret = ndi_init();
	if (ret)
		goto out_cleanup_events;
	ret = kqoe_init();
	if (ret)
		goto out_cleanup_ndi;
	ret = interfaces_init();
	if (ret)
		goto out_cleanup_kqoe;
	ret = qos_init(argc, argv);
	if (ret)
		goto out_cleanup_interfaces;
	ret = conntrack_init();
	if (ret)
		goto out_cleanup_qos;
	for_each_app_classifier(mod, i) {
#if TEST_CLASSIFIER_SUPPORT
		if (qoedcfg.test_classifier && mod != &test_app_classifier)
			continue;
#endif
		if (!mod->init)
			continue;

		ret = mod->init();
		if (ret)
			goto out_cleanup_conntrack;
	}
	ret = ipc_init();
	if (ret)
		goto out_cleanup_classifiers;
	ret = ws_init();
	if (ret)
		goto out_cleanup_ipc;
	ret = telemetry_init();
	if (ret)
		goto out_cleanup_ws;

	/* wait for events from netlink socket */
	while (!qoedrt.quit)
		main_loop();

	telemetry_exit();
out_cleanup_ws:
	ws_exit();
out_cleanup_ipc:
	ipc_exit();
out_cleanup_classifiers:
	for_each_app_classifier(mod, i) {
#if TEST_CLASSIFIER_SUPPORT
		if (qoedcfg.test_classifier && mod != &test_app_classifier)
			continue;
#endif
		if (mod->exit)
			mod->exit();
	}
out_cleanup_conntrack:
	conntrack_exit();
out_cleanup_qos:
	qos_exit();
out_cleanup_interfaces:
	interfaces_exit();
out_cleanup_kqoe:
	kqoe_exit();
out_cleanup_ndi:
	ndi_exit();
out_cleanup_events:
	events_exit();
out_cleanup_tables:
	tables_exit();
out_cleanup_logs:
	log_exit();
out:
	qoed_deinit_daemon();
	return ret;
}
