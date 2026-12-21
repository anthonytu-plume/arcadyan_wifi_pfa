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
#include <arpa/inet.h>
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
#include <qoectl.h>
#include <tables.h>
#include <field_printer.h>

/* --- types --- */
struct action {
	char	*name;
	int	(*handler_fn)(void);
};

/* ----- variables ----- */
struct global_state state;
static const char *short_opts = "+acvh";
static struct option long_opts[] = {
	{"active",	no_argument,	&state.active,			'a'},
	{"connections", no_argument,	&state.with_connections,	'c'},
	{"verbose",	no_argument,	&state.verbose,			'v'},
	{"help",	no_argument,	0,				'h'},
	{0, 0, 0, 0},
};

/* ----- functions ----- */
static void signal_handler(int signo, siginfo_t *info, void *data)
{
	/* most of the actual stuff to do on signals is done in main_loop() */
	switch (signo) {
	case SIGTERM:
	case SIGINT:
		if (state.quit) {
			fprintf(stderr, "Force killing app!\n");
			abort();
		}
		fprintf(stderr, "Caught signal %d (%s): Quitting\n", signo,
			strsignal(signo));
		state.quit = 1;
		exit(0);

		break;
	default:
		break;
	};
}

static int signals_to_catch[] = {
	SIGALRM,
	SIGCHLD,
	SIGHUP,
	SIGINT,
	SIGPIPE,
	SIGQUIT,
	SIGTERM,
	SIGUSR1,
	SIGXFSZ,
};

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

static char *format_connection(struct connection *ct)
{
	static DEFINE_FIELD_PRINTER(fp, 2048, ",");
	struct device *dev = find_device_by_id(ct->device);
	struct traffic_inst *ti =
		find_traffic_inst_by_id(ct->traffic_instance);
	char addr[INET6_ADDRSTRLEN];

	field_start(&fp, "");

	inet_ntop(ct->orig.tuple.family, &ct->orig.tuple.src.ip, addr,
		  sizeof(addr));
	field_sprintf(&fp, "%s", addr);
	field_sprintf(&fp, "%u", ct->orig.tuple.src.port);
	inet_ntop(ct->orig.tuple.family, &ct->orig.tuple.dst.ip, addr,
		  sizeof(addr));
	field_sprintf(&fp, "%s", addr);
	field_sprintf(&fp, "%u", ct->orig.tuple.dst.port);
	field_sprintf(&fp, "%u", ct->orig.tuple.proto);

	if (system_cfg.dpi_supported)
		field_sprintf(&fp, "%u", ti ? ti->dpi.id : 0);
	if (system_cfg.tcaml_supported)
		field_sprintf(&fp, "%u", ti ? ti->tcaml.cat_id : 0);

	field_sprintf(&fp, "%s", format_mac(dev ? dev->mac : NULL));
	field_sprintf(&fp, "%d", ct->orig.qos.queue);
	field_sprintf(&fp, "%u", ct->orig.qos.eg_prio);
	field_sprintf(&fp, "%u", ct->orig.qos.dscp);
	field_sprintf(&fp, "%d", ct->repl.qos.queue);
	field_sprintf(&fp, "%u", ct->repl.qos.eg_prio);
	field_sprintf(&fp, "%u", ct->repl.qos.dscp);
	field_sprintf(&fp, "%lu", ct->orig.stats.pkts);
	field_sprintf(&fp, "%lu", ct->orig.stats.bytes);
	field_sprintf(&fp, "%lu", ct->repl.stats.pkts);
	field_sprintf(&fp, "%lu", ct->repl.stats.bytes);

	field_end(&fp, "");

	return field_str(&fp);
}

static int has_active_cts(int (*matches)(struct connection *ct, void *data),
			  void *data)
{
	struct connection *ct;
	int bkt;
	int ret = 0;

	pthread_mutex_lock(&connections.lock);
	table_for_each_entry(connections, bkt, ct, node) {
		if (matches(ct, data)) {
			ret = 1;
			break;
		}
	}
	pthread_mutex_unlock(&connections.lock);

	return ret;
}

static void print_matching_cts(int (*matches)(struct connection *ct, void *data),
			       void *data)
{
	struct connection *ct;
	int count = 0;
	int bkt;

	pthread_mutex_lock(&connections.lock);
	table_for_each_entry(connections, bkt, ct, node) {
		if (!matches(ct, data))
			continue;
		printf("  ct[%d]=%s\n", count, format_connection(ct));
		count++;
	}
	pthread_mutex_unlock(&connections.lock);
}

static int ct_matches_ti(struct connection *ct, void *data)
{
	struct traffic_inst *ti = data;

	return ct->traffic_instance == ti->id;
}

static int handler_traffic(void)
{
	DEFINE_FIELD_PRINTER(fp, 1024, ",");
	struct traffic_inst *ti;
	int bkt;

	if (state.verbose) {
		field_start(&fp, "");
		if (system_cfg.dpi_supported) {
			field_sprintf(&fp, "dpi_app_id");
			field_sprintf(&fp, "dpi_app_name");
		}
		if (system_cfg.tcaml_supported) {
			field_sprintf(&fp, "tcaml_category_id");
			field_sprintf(&fp, "tcaml_category_name");
		}
		field_sprintf(&fp, "mac");
		field_sprintf(&fp, "us_pkts");
		field_sprintf(&fp, "us_bytes");
		field_sprintf(&fp, "ds_pkts");
		field_sprintf(&fp, "ds_bytes");
		field_sprintf(&fp, "orig_pkts");
		field_sprintf(&fp, "orig_bytes");
		field_sprintf(&fp, "repl_pkts");
		field_sprintf(&fp, "repl_bytes");
		field_end(&fp, "\n");
		printf("%s", field_str(&fp));
	}

	pthread_mutex_lock(&devices.lock);
	table_for_each_entry(traffic_insts, bkt, ti, node) {
		struct device *dev;

		if (state.active && !has_active_cts(ct_matches_ti, ti))
			continue;

		dev = find_device_by_id(ti->dev);

		field_start(&fp, "");
		if (system_cfg.dpi_supported) {
			field_sprintf(&fp, "%u", ti->dpi.id);
			field_sprintf(&fp, "%s",
				      db_to_str("dpi", "app_id", ti->dpi.id));
		}
		if (system_cfg.tcaml_supported) {
			field_sprintf(&fp, "%u", ti->tcaml.cat_id);
			field_sprintf(&fp, "%s",
				      db_to_str("tcaml", "category",
						ti->tcaml.cat_id));
		}
		field_sprintf(&fp, "%s", format_mac(dev ? dev->mac : NULL));
		field_sprintf(&fp, "%lu", ti->stats.us.pkts);
		field_sprintf(&fp, "%lu", ti->stats.us.bytes);
		field_sprintf(&fp, "%lu", ti->stats.ds.pkts);
		field_sprintf(&fp, "%lu", ti->stats.ds.bytes);
		field_sprintf(&fp, "%lu", ti->stats.orig.pkts);
		field_sprintf(&fp, "%lu", ti->stats.orig.bytes);
		field_sprintf(&fp, "%lu", ti->stats.repl.pkts);
		field_sprintf(&fp, "%lu", ti->stats.repl.bytes);
		field_end(&fp, "\n");
		printf("%s", field_str(&fp));

		if (state.with_connections)
			print_matching_cts(ct_matches_ti, ti);
	}
	pthread_mutex_unlock(&devices.lock);

	return 0;
}

static int ct_matches_dev(struct connection *ct, void *data)
{
	struct device *dev = data;

	return ct->device == dev->id;
}

static int handler_dev(void)
{
	DEFINE_FIELD_PRINTER(fp, 1024, ",");
	struct device *dev;
	int bkt;

	if (state.verbose) {
		field_start(&fp, "");

		field_sprintf(&fp, "mac");
		field_sprintf(&fp, "dev_id");
		field_sprintf(&fp, "dev_name");
		field_sprintf(&fp, "\"hostname\"");
		field_sprintf(&fp, "us_pkts");
		field_sprintf(&fp, "us_bytes");
		field_sprintf(&fp, "ds_pkts");
		field_sprintf(&fp, "ds_bytes");
		field_sprintf(&fp, "orig_pkts");
		field_sprintf(&fp, "orig_bytes");
		field_sprintf(&fp, "repl_pkts");
		field_sprintf(&fp, "repl_bytes");

		field_end(&fp, "\n");
		printf("%s", field_str(&fp));
	}

	pthread_mutex_lock(&devices.lock);
	table_for_each_entry(devices, bkt, dev, node) {
		if (state.active && !has_active_cts(ct_matches_dev, dev))
			continue;

		field_start(&fp, "");

		field_sprintf(&fp, "%s", format_mac(dev->mac));
		field_sprintf(&fp, "%u", dev->dpi.id);
		field_sprintf(&fp, "%s",
			      db_to_str("dpi", "device_id", dev->dpi.id));
		field_sprintf(&fp, "\"%s\"", dev->hostname ? : "");
		field_sprintf(&fp, "%lu", dev->stats.us.pkts);
		field_sprintf(&fp, "%lu", dev->stats.us.bytes);
		field_sprintf(&fp, "%lu", dev->stats.ds.pkts);
		field_sprintf(&fp, "%lu", dev->stats.ds.bytes);
		field_sprintf(&fp, "%lu", dev->stats.orig.pkts);
		field_sprintf(&fp, "%lu", dev->stats.orig.bytes);
		field_sprintf(&fp, "%lu", dev->stats.repl.pkts);
		field_sprintf(&fp, "%lu", dev->stats.repl.bytes);

		field_end(&fp, "\n");
		printf("%s", field_str(&fp));

		if (state.with_connections)
			print_matching_cts(ct_matches_dev, dev);
	}
	pthread_mutex_unlock(&devices.lock);

	return 0;
}

static char *format_connection_hdr(void)
{
	static DEFINE_FIELD_PRINTER(fp, 2048, ",");

	field_start(&fp, "");

	field_sprintf(&fp, "src_ip");
	field_sprintf(&fp, "src_port");
	field_sprintf(&fp, "dst_ip");
	field_sprintf(&fp, "dst_port");
	field_sprintf(&fp, "protocol");
	if (system_cfg.dpi_supported)
		field_sprintf(&fp, "dpi_app_id");
	if (system_cfg.tcaml_supported)
		field_sprintf(&fp, "tcaml_category_id");
	field_sprintf(&fp, "mac");
	field_sprintf(&fp, "orig_queue");
	field_sprintf(&fp, "orig_eg_prio");
	field_sprintf(&fp, "orig_dscp");
	field_sprintf(&fp, "repl_queue");
	field_sprintf(&fp, "repl_eg_prio");
	field_sprintf(&fp, "repl_dscp");
	field_sprintf(&fp, "orig_pkts");
	field_sprintf(&fp, "orig_bytes");
	field_sprintf(&fp, "repl_pkts");
	field_sprintf(&fp, "repl_bytes");

	field_end(&fp, "");

	return field_str(&fp);
}

static int handler_connections(void)
{
	struct connection *ct;
	int bkt;

	if (state.verbose)
		printf("%s\n", format_connection_hdr());

	pthread_mutex_lock(&connections.lock);
	table_for_each_entry(connections, bkt, ct, node)
		printf("%s\n", format_connection(ct));
	pthread_mutex_unlock(&connections.lock);

	return 0;
}

static struct action actions[] = {
	{"ti",			handler_traffic},
	{"tis",			handler_traffic},
	{"traffic",		handler_traffic},
	{"dev",			handler_dev},
	{"devs",		handler_dev},
	{"device",		handler_dev},
	{"devices",		handler_dev},
	{"ct",			handler_connections},
	{"cts",			handler_connections},
	{"connection",		handler_connections},
	{"connections",		handler_connections},
	{"flows",		handler_connections},
};

static int print_usage(int full)
{
	printf("Syntax: qoe <command> [options]\n");
	printf("\n");

	if (!full) {
		printf("See \'qoe --help\' for the full command list.\n");
		return 0;
	}

	/* hack for now */
	system_cfg.dpi_supported = true;
	system_cfg.tcaml_supported = true;

	printf("===== Commands =====\n");
	printf("   ti|traffic\n");
	printf("           Print statistics for current traffic instances\n");
	printf("   dev|devs|devices\n");
	printf("           Print statistics for current devices\n");
	printf("   ct|connections|flows\n");
	printf("           Print statistics for current connections\n");
	printf("\n");
	printf("===== General options =====\n");
	printf("   -a, --active\n");
	printf("           Only display items with active connections.\n");
	printf("   -c, --connections\n");
	printf("           Show connection information beneath displayed items.\n");
	printf("           Connections are displayed in the following format:\n");
	printf("\n");
	printf("               c[#]=%s\n", format_connection_hdr());
	printf("\n");
	printf("   -v, --verbose\n");
	printf("           Increase the logging verbosity.\n");
	printf("   -h, --help\n");
	printf("           Print this help text.\n");

	return 0;
}

static int parse_arguments(int argc, char *argv[])
{
	int index, ret = 0;

	state.argc = argc;
	state.argv = argv;
	state.cmd_argv = zalloc(state.argc * sizeof(*state.cmd_argv));

	/* initialize options parsing */
	optind = 1;
	opterr = 0;

	while (!ret) {
		index = -1;
		int c;

		c = getopt_long(argc, argv, short_opts, long_opts, &index);
		trace("getopt_long: %c (%d) - optind %d opterr %d\n", (char)c,
		      c, optind, opterr);
		if (c == -1) {
			/* if we have finished processing all args, stop */
			if (optind + 1 >= argc) {
				trace("optind %d, finished args\n", optind);
				break;
			}
			trace("cmd_argv[%d] = %s\n", state.cmd_argc,
			      argv[optind]);
			state.cmd_argv[state.cmd_argc] = argv[optind];
			state.cmd_argc++;
			optind++;
		} else if (c == '?') {
			if (index < 0 || index >= ARRAY_SIZE(long_opts)) {
				printf("Unknown option: %s\n",
				       argv[optind - 1]);
			} else {
				printf("No parameter passed for argument '%s'\n",
				       long_opts[index].name);
			}
			ret = 1;
		} else if (c == 'v') {
			state.verbose++;
		} else if (c == 'h') {
			print_usage(1);
			exit(0);
		}
	}

	/* fill in remaining args into cmd_argv */
	for (index = optind; index < argc; index++) {
		trace("cmd_argv[%d] = %s\n", state.cmd_argc, argv[index]);
		state.cmd_argv[state.cmd_argc] = argv[index];
		state.cmd_argc++;
	}

	return ret;
}

int main(int argc, char *argv[])
{
	int err, i;

	register_signal_handlers();

	err = parse_arguments(argc, argv);
	if (err)
		return err;

	if (!state.cmd_argc)
		return print_usage(0);

	/* map action to action handler */
	for (i = 0; i < sizeof(actions) / sizeof(*actions); i++) {
		if (strcmp(actions[i].name, state.cmd_argv[0]))
			continue;

		state.action = &actions[i];
		break;
	}

	if (!state.action) {
		printf("Invalid command: %s\n\n", state.cmd_argv[0]);
		return print_usage(0);
	}

	err = ipc_init();
	if (err)
		return err;

	ipc_request_tables();

	/* pass remaining arguments to handlers */
	err = state.action->handler_fn();

	state.quit = 1;
	ipc_exit();

	return err;
}
