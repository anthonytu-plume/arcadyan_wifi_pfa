/*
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
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: $
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>
#include <net/if.h>

#include <typedefs.h>
#include <bcmnvram.h>
#include <shutils.h>
#include <confmtd_utils.h>

/* path */
#if !defined(BCA_HNDROUTER)
#define IQOS_CONFMTD_DIR	RAMFS_CONFMTD_DIR"/iqos"
#else
#define IQOS_CONFMTD_DIR	"/data/iqos"
#endif
#define TREND_DIR			"/tmp/trend"
#define SRC_FILE_DIR		"/usr/sbin"

/* file */
#define QOS_CONF	"qos.conf"
#define SETUP_SH	"setup.sh"
#define QOS_SH		"qos.sh"
#if defined(BCA_HNDROUTER)
#define IQOS_SETUP_SH	"iqos-setup.sh"
#endif

#define PATH_QOS_CONF			TREND_DIR"/"QOS_CONF
#define PATH_QOS_CONF_TMP		TREND_DIR"/"QOS_CONF".tmp"
#define PATH_SETUP_SH			TREND_DIR"/"SETUP_SH
#if defined(BCA_HNDROUTER)
#define PATH_QOS_SH			TREND_DIR"/"IQOS_SETUP_SH
#else /* BCA_HNDROUTER */
#define PATH_QOS_SH			TREND_DIR"/"QOS_SH
#endif /* !BCA_HNDROUTER */
#define PATH_CONFMTD_QOS_CONF		IQOS_CONFMTD_DIR"/"QOS_CONF
#define PATH_SRC_FILE_QOS_CONF		SRC_FILE_DIR"/"QOS_CONF

/* Backup iQos configuration file
 *
 * @return      0 if success, -1 if fail.
 */
static int
iqos_conf_backup(void)
{
	DIR *dir;

	if (!(dir = opendir(RAMFS_CONFMTD_DIR)))
		mkdir(RAMFS_CONFMTD_DIR, 0777);
	else
		closedir(dir);

	if (!(dir = opendir(IQOS_CONFMTD_DIR)))
		mkdir(IQOS_CONFMTD_DIR, 0777);
	else
		closedir(dir);

	eval("cp", PATH_QOS_CONF, IQOS_CONFMTD_DIR);

	return confmtd_backup();

}

/* Restore iQos configuration file
 *
 * @return      0 if success, -1 if fail.
 */
static int
iqos_conf_restore(void)
{
	char *conf_file = PATH_CONFMTD_QOS_CONF;
	struct stat tmp_stat;

	if (stat(conf_file, &tmp_stat) == 0) {
		eval("cp", conf_file, PATH_QOS_CONF);
		return 0;
	}

	return -1;
}

/* Place a file lock */
static int
file_lock(FILE *fp)
{
	int i;

	for (i = 0; i < 10; i++) {
		if (flock(fileno(fp), LOCK_EX | LOCK_NB))
			usleep(100000);
		else
			return 0;
	}

	fprintf(stderr, "file_lock: flock error\n");
	return -1;
}

static char *
getDefGW_Iface(void)
{
	char buf[4096];
	FILE * fp;
	uint32 dst;
	int find = 0;
	char tmp_iface[IF_NAMESIZE];
	static char iface[64] = "";
	size_t len = 0;

	/* Enforce at compile-time that tmp_iface is large enough for %15s */
	STATIC_ASSERT(sizeof(tmp_iface) > 15);

	bzero(buf, sizeof(buf));
	bzero(iface, sizeof(iface));

	fp = fopen("/proc/net/route", "r");

	if (fp) {
		while (fgets(buf, sizeof(buf), fp)) {
			if (sscanf(buf, "%15s %x", tmp_iface, &dst) == 2) {
				if (dst == 0) {
					int written;

					written = snprintf(iface + len, sizeof(iface) - len,
						"%s%s", (find ? "," : ""), tmp_iface);
					if (written > 0 && (size_t)written < sizeof(iface) - len) {
						len += (size_t)written;
					} else {
						iface[len] = '\0';
						break;
					}
					find = 1;
				}
			}
		}
		fclose(fp);
	}
	else
		perror("bcmiqosd get route error: ");

	return iface;
}

int
main(int argc, char **argv)
{
	struct stat file_stat;
	FILE *fp1, *fp2;
	char line[256], download[32], upload[32];
	int retry = 0, download_len, upload_len;
	char *wan_ifname;
	char *lan_ifname;
#ifndef BCA_CPEROUTER
	char *wan_proto;
#endif
	const char *const_down_str = "ceil_down=";
	const char *const_up_str = "ceil_up=";

	/* Filter out incorrect argument */
	if ((argc != 2) || ((strncmp(argv[1], "stop", strlen("stop")) != 0) &&
		(strncmp(argv[1], "start", strlen("start")) != 0) &&
		(strncmp(argv[1], "restart", strlen("restart")) != 0))) {
		return -1;
	}

	if (daemon(1, 1) == -1) {
		fprintf(stderr, "error from daemonize.\n");
		return -1;
	}

#ifndef BCA_CPEROUTER
	/* Retrieve WAN interface */
	wan_proto = nvram_safe_get("wan0_proto");

	if (strcmp(wan_proto, "pppoe") == 0) {
		wan_ifname = nvram_safe_get("wan0_pppoe_ifname");
	} else {
		wan_ifname = nvram_safe_get("wan0_ifname");
	}
#else
	wan_ifname = getDefGW_Iface();
	if (strlen(wan_ifname) == 0)	{
		fprintf(stderr, "fail to get default route interface\n");
	}
#endif
	/* Retrieve LAN interface */
	lan_ifname = nvram_safe_get("lan_ifname");

	chdir(TREND_DIR);
	if (strcmp(argv[1], "stop") == 0) {
		/* Stop iQos */
#if !defined(BCA_HNDROUTER)
		eval(PATH_SETUP_SH, "stop", wan_ifname, lan_ifname);
		eval(PATH_QOS_SH, "stop");
		eval("rm", PATH_QOS_CONF);
#else
		eval(PATH_SETUP_SH, "stop", wan_ifname, lan_ifname);
#endif

		return 0;
	}

	if (nvram_match("broadstream_iqos_default_conf", "1")) {
		eval("cp", PATH_SRC_FILE_QOS_CONF, PATH_QOS_CONF);
		iqos_conf_backup();
	} else {
		if (iqos_conf_restore()) {
			eval("cp", PATH_SRC_FILE_QOS_CONF, PATH_QOS_CONF);
			iqos_conf_backup();
		}
	}

	/* Execute WAN port bandwidth detection */
	if (nvram_match("broadstream_iqos_wan_bw_auto", "1")) {
		/* In case router is not ready to connect to internet
		 * and test whether speedtest server is reachable.
		 */
		do {
			sleep(1);
			eval("curl", "-s", "-o", "/tmp/speedtest-test",
				"http://c.speedtest.net/speedtest-config.php?x=5p33dy");
			if (stat("/tmp/speedtest-test", &file_stat)) {
				if (retry > 3) {
					fprintf(stderr, "speedtest server is not reachable\n");
					goto bypass_autowan;
				} else {
					retry++;
					continue;
				}
			}
			eval("rm", "/tmp/speedtest-test");
			break;
		} while (1);

		/* Execute speedtest_cli to test download and upload bandwidth */
#ifdef USE_CURL_7_57
		eval("speedtest_cli", "1", "1", "1", "1");
#else
		eval("speedtest_cli", "1", "3", "1", "2");
#endif

		if (stat("/tmp/speedtest_download_result", &file_stat)) {
			fprintf(stderr, "stat file /tmp/speedtest_download_result error\n");
			goto bypass_autowan;
		}
		if (stat("/tmp/speedtest_upload_result", &file_stat)) {
			fprintf(stderr, "stat file /tmp/speedtest_upload_result error\n");
			goto bypass_autowan;
		}

		/* Retrieve download bandwidth obtained by speedtest_cli */
		if (!(fp1 = fopen("/tmp/speedtest_download_result", "r"))) {
			perror("fopen /tmp/speedtest_download_result");
			goto bypass_autowan;
		}

		fgets(line, 255, fp1);
		if (strncmp(line, "ceil_down=", strlen("ceil_down=")) != 0) {
			fprintf(stderr, "incorrect content 1: /tmp/speedtest_download_result\n");
			fclose(fp1);
			eval("rm", "/tmp/speedtest_download_result");
			goto bypass_autowan;
		}

		download_len = (int)(strstr(line, "kbps") - line - strlen("ceil_down="));
		if (download_len >= sizeof(download)) {
			fprintf(stderr, "incorrect content 2: /tmp/speedtest_download_result\n");
			fclose(fp1);
			eval("rm", "/tmp/speedtest_download_result");
			goto bypass_autowan;
		}
		strncpy(download, &line[strlen("ceil_down=")], download_len);
		download[download_len] = '\0';

		fclose(fp1);

		/* Retrieve dupload bandwidth obtained by speedtest_cli */
		if (!(fp1 = fopen("/tmp/speedtest_upload_result", "r"))) {
			perror("fopen /tmp/speedtest_upload_result");
			goto bypass_autowan;
		}

		fgets(line, 255, fp1);
		if (strncmp(line, "ceil_up=", strlen("ceil_up=")) != 0) {
			fprintf(stderr, "incorrect content 1: /tmp/speedtest_upload_result\n");
			fclose(fp1);
			eval("rm", "/tmp/speedtest_upload_result");
			goto bypass_autowan;
		}

		upload_len = (int)(strstr(line, "kbps") - line - strlen("ceil_up="));
		if (upload_len >= sizeof(upload)) {
			fprintf(stderr, "incorrect content 2: /tmp/speedtest_upload_result\n");
			fclose(fp1);
			eval("rm", "/tmp/speedtest_upload_result");
			goto bypass_autowan;
		}
		strncpy(upload, &line[strlen("ceil_up=")], upload_len);
		upload[upload_len] = '\0';

		fclose(fp1);

		eval("cp", PATH_QOS_CONF, PATH_QOS_CONF_TMP);

		if (!(fp1 = fopen(PATH_QOS_CONF, "w"))) {
			perror("fopen "PATH_QOS_CONF);
			return errno;
		}

		if (!(fp2 = fopen(PATH_QOS_CONF_TMP, "r"))) {
			fclose(fp1);
			perror("fopen "PATH_QOS_CONF_TMP);
			return errno;
		}

		if (file_lock(fp1)) {
			fclose(fp1);
			fclose(fp2);

			eval("cp", PATH_QOS_CONF_TMP, PATH_QOS_CONF);
			eval("rm", PATH_QOS_CONF_TMP);
			return -1;
		}

		/* Update testing results of speedtest_cli to configuraton file of iQos */
		while (fgets(line, 255, fp2)) {
			if (strncmp(line, "ceil_down=", strlen("ceil_down=")) == 0) {
				fprintf(fp1, "%s%s%s\n", const_down_str, download, "kbps");
			} else if (strncmp(line, "ceil_up=", strlen("ceil_up=")) == 0) {
				fprintf(fp1, "%s%s%s\n", const_up_str, upload, "kbps");
			} else {
				fputs(line, fp1);
			}
		}

		flock(fileno(fp1), LOCK_UN | LOCK_NB);

		fclose(fp1);
		fclose(fp2);
		eval("rm", PATH_QOS_CONF_TMP);
		iqos_conf_backup();
	}

bypass_autowan:
	/* Start|restart iQos */
	chdir(TREND_DIR);
	if (strcmp(argv[1], "start") == 0) {
#if !defined(BCA_HNDROUTER)
		eval(PATH_SETUP_SH, "start", wan_ifname, lan_ifname);
#else
		eval(PATH_SETUP_SH, "restart", wan_ifname, lan_ifname);
#endif
		eval(PATH_QOS_SH, "start");
	} else if (strcmp(argv[1], "restart") == 0) {
		eval(PATH_SETUP_SH, "restart", wan_ifname, lan_ifname);
		eval(PATH_QOS_SH, "restart");
	}
	return 0;
}
