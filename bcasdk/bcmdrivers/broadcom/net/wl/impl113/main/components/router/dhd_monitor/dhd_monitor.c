/*
 * DHD Monitor Daemon
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: dhd_monitor.c 880241 2026-10-08 17:39:19Z $
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/ioctl.h>
#include <sys/random.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <dirent.h>
#include <shutils.h>
#include <pthread.h>
#include <limits.h>
#include <syslog.h>

#include <linux/elf.h>
#include <mtd/mtd-abi.h>

#include <wlioctl.h>
#include <wlutils.h>
#include <bcmutils.h>
#include <bcmevent.h>
#include <bcmnvram.h>
#ifdef BCA_HNDROUTER
#include <sys/utsname.h> /* for uname */
#endif /* BCA_HNDROUTER */

/* defines */
#ifndef RAMFS_MAGIC
#define RAMFS_MAGIC		0x858458f6
#endif

#ifndef TMPFS_MAGIC
#define TMPFS_MAGIC		0x01021994
#endif

#define	CRASH_LOG_FOLDERNAME_SZ		40
#define	LOG_BASE_PATH			"/tmp/crash_logs"
#define	LOG_HC_FOLDER			"healthcheck"
#define	CRASH_LOG_PREFIX		"debug-"
#define	DSTALL_LOG_PREFIX		"hc_dstall_"
#define	HC_DBG_DATA_PREFIX		"hc_"
#define	LOG_UNAME_FILENAME		"uname.txt"
#define	LOG_DMESG_FILENAME		"dmesg.txt"
#define LOG_TINYKCORE_FILENAME		"tinykcore.elf"
#define LOG_MODSECTIONS_FILENAME	"mod-sections.txt"
#define TINYKCORE_MTDDEV_PARAM_FILENAME "/sys/module/tkcore/parameters/mtddev"
#define LOG_MTD_PATH			"/tmp/mtd"
#define REGDUMP_FORMAT_VERSION_SUPPORT	2
#define REGDUMP_ID_MAX_LEN		20
#define HC_BASE_PATH			"/tmp/hc/"
#define HC_TEMP_FILE			"/tmp/hc/tmp.txt"
#define HC_SOCRAM_FILE			"/tmp/hc/socram_dump.txt"
#define HC_LOG_BUFF			(300)
#define IFNAMSIZ			16
#define SOCRAM_DUMP_ON_PROLONG_STALL	0
#define ETHER_ADDR_STR_LEN		18
#define MAX_WL_IFS			4
#define CONFLUENCE_LINK_DSTALL		"Confluence: [%cx+data+stall+health+check]"
#define LOG_NVRAM_DUMP_FILENAME		"nvram_dump.txt"
#define	DSTALL_HEADER			"%cxStall detected at %s level for MAC:%s"
#define LOGS_TO_RETAIN			3
#define BTRACE_PATH			"/var"
#define BTRACE_FILE_NAME_DEFAULT	"btrace_*.*"

#ifdef BCA_SUPPORT_UNFWLCFG
extern char *nvram_kget(const char *name);
#define nvram_safe_kget(nnn) (nvram_kget(nnn) ? : "")
#else
#define nvram_safe_kget(nnn) (nvram_get(nnn) ? : "")
#endif

#define PCIE_IPC_AP_UNIT_MAX	4
#define WL_MLO_DEFAULT		"-1 -1 -1 -1"

#if defined(BCA_CPEROUTER)
#define rc_stop()		/* do nothing */
#define rc_reboot()		system("reboot")
#if defined(BCA_CPEROUTER_RDK)
#define rc_start()		system("rc restart")
#define rc_restart()		system("rc restart")
#else
#define rc_start()		system("nvram restart")
#define rc_restart()		system("nvram restart")
#endif /* BCA_CPEROUTER_RDK */
#define unload_driver(nic)	(nic) ?					\
	system("/etc/init.d/bcm-wlan-drivers.sh stop wl") :		\
	system("/etc/init.d/bcm-wlan-drivers.sh stop dhd")
#define load_driver(nic)	(nic) ?					\
	system("/etc/init.d/bcm-wlan-drivers.sh start wl") :		\
	system("/etc/init.d/bcm-wlan-drivers.sh start dhd")

#elif defined(BCA_HNDROUTER)

#define rc_stop()		kill(1, SIGINT)
#define rc_start()		kill(1, SIGUSR2)
#define rc_restart()		kill(1, SIGHUP)

#if defined(CMWIFI)
#define rc_reboot()		system("reboot")
#else
#define rc_reboot()		kill(1, SIGTERM)
#endif /* CMWIFI */

#define unload_driver(nic)	eval("rmmod", (nic ? "wl" : "dhd"))
#define load_driver(nic)	{					\
	struct utsname name;						\
	char buf[PATH_MAX];						\
	uname(&name);							\
	snprintf(buf, sizeof(buf),					\
	(nic ? "/lib/modules/%s/extra/wl.ko" : "/lib/modules/%s/extra/dhd.ko"),	\
		name.release);						\
	eval("insmod", buf);						\
}

#else /* ! BCA_HNDROUTER && !BCA_CPEROUTER */

#define rc_stop()		kill(1, SIGINT)
#define rc_start()		kill(1, SIGUSR2)
#define rc_restart()		kill(1, SIGHUP)
#define rc_reboot()		kill(1, SIGTERM)

#define unload_driver(nic)	eval("rmmod", (nic ? "wl" : "dhd"))
#define load_driver(nic)	eval("insmod", (nic ? "/tmp/wl.ko" : "/tmp/dhd.ko"))
#endif /* !BCA_CPEROUTER && !BCA_HNDROUTER */

/* Number of crash logs to retain by default */
#define DEFAULT_CRASH_LOGS_LIMIT	3
/* In case of MLO */
#define DEFAULT_CRASH_LOGS_MLO_LIMIT	6

/* Number of HC logs (non trap cases) to retain */
#define MAX_HC_LOGS		(100)

/* A no crash HC like datastalls may only save some debug logs, not memdumps */
#define SIZE_SMALL_HC_LOGS (6*1024)

#ifndef TRUE
#define TRUE			1
#endif /* TRUE */
#ifndef FALSE
#define FALSE			0
#endif /* FALSE */

#define DM_BUF_SZ_512		512
#define DM_BUF_SZ_256		256
#define DM_BUF_SZ_128		128
#define DM_BUF_SZ_64		64
#define DM_DIR			"/tmp/dm"
#define DM_DEPENDENCY_DEPTH_MAX	6	// recurse up to DM_DEPENDENCY_DEPTH_MAX
#define DM_INTERVAL 5 /* call debug monitor at every 5th tick only */
#define KMEM_MONITOR_INTERVAL	15

#ifdef DM_INTERNAL_QUEUE_SIZE
#define DM_QUEUE_MAX		128
#else
#define DM_QUEUE_MAX		16
#endif /* DM_INTERNAL_QUEUE_SIZE */

#define DUMP_BASE_PATH		"/tmp"
#define DUMP_BASE_MISC_PATH	"/mnt/misc/crash_logs"
#define BACKUP_BASE_PATH	"/data"
#define IFNAME_STR		"wl%d"
#define AUX_IFNAME_STR		"aux%d"

/* bitmasks for Linux signal integer sinfo::si_int */
#define SINT_IFIDX_MASK		0x000000FF
#define SINT_DUMP_COMPLETION	0x00000100
#define SINT_NIC_MLO		0x00000200
#define SINT_NO_FAST_RESTART	0x00000400

#define CMD_TRY_CNT		5
/*
* Worst case
* It takes about 110 sec to get the dump completion
* Then the timeout for the completion is increased with additional 10 sec
*/
#define PENDING_CNT		120
#define WAIT_FOR_MLO_TIMEOUT	20
#define WAIT_FOR_MLO_RETRY	3
#define LIMIT_CHECK_REVINFO	15
#define CHECK_REVINFO_INTERVAL	10	/* about 10 sec */

#define CMD_LEN			2048
#define FILE_LEN		256
#define PATH_LEN		512
#define TIMESTAMP_LEN		64
#define OTHER_DUMP_NAME_LEN	16
#define DRIVER_NAME_LEN		10
#define IFNAME_LEN		5
#define DUMP_SIGN_LEN		5

/* MTD extracting definitions */
#define DUMPMAC_BUF_SZ (1024 * 1024)
#define REGDUMP_APPEND_LIMIT	50

enum {
	REGDUMP_TEXT,
	REGDUMP_BINARY,
	/* keep last */
	__REGDUMP_INVALID
};

struct tkc_regdump {
	uint16 version;
	uint32 dump_bufsz;
	uint8 *dump_buf;
	FILE *dump_fh;
	uint8 dump_append_count;
};

/* Signal processing status */
enum sig_process_status {
	NOTYETPROCESS = 0,
	INPROGRESS = 1,
	PROCESSED_DONE = 2
};

/* NIC or FD */
enum drv_type_val {
	UNKNOWN = 0,
	DHD = 1,
	NIC = 2
};

/* Worst case : the size of one tgz file is around 6M */
#define ONE_TGZ_SIZE		(6 * 1024 * 1024)
/*
 * Worst case :
 * the total size of all the dumps created by a driver is about 50M.
 * 3 interfaces x 50M = 150Mbytes
 */
#define LIMIT_RAM_DISK_SIZE	(150 * 1024 * 1024)

/* if a ram disk is used - the max number of tgz files */
#define CRASH_LOGS_RAMFS_MAX_LIMIT	(LIMIT_RAM_DISK_SIZE / ONE_TGZ_SIZE)

#define DM_PRINT(fmt, arg...)   do { printf("debug_monitor: "fmt, ##arg); } while (0)

char *_mod_name = NULL;
int dbg_mon_disab_rstrt = FALSE;

/* An instance of this structure is created upon the debug monitor receiving a signal */
typedef struct dm_sig_info {
	int signo; /* NIC, FD, HC, or MLO */
	int ifidx; /* for example, for wl1, 1 is ifidx */
	bool dump_cmpl; /* dump generation for one WL instance was done */
	bool is_recovery; /* need recovery or not */
	enum sig_process_status status; /* signal processed or not */
	bool mlo_sig; /* to check if the current signal is mlo or not */
	bool no_fast_restart; /* assert_type=5 on NIC requires a reboot instead */
	time_t rawtime; /* To save the time to receive a signal */
	bool check_init; /* a flag for CHECK_DUMPS_WHEN_INIT */
	char filename[FILE_LEN]; /* contain filename like debug-2023_02_07_07_17_06_5c02_wl1_DHD */
	char timestamp[TIMESTAMP_LEN]; /* time to get the signal */
	char drv_type[DRIVER_NAME_LEN]; /* save driver name. e.g DHD, NIC */
	char dump_signature[DUMP_SIGN_LEN + 1]; /* dump_iovar_5c02.txt - 5c02 */
} dm_sig_info_t;

typedef struct _dm_sig_status {
	dm_sig_info_t sig_queue[DM_QUEUE_MAX];
	int wr_idx;	/* sig_queue[] write index */
	/* The number of received signals */
	int tot_received;
	/* the number of processed signals */
	int tot_processed;
	int cur_idx; //Current processing index
	int overwrap;
	int recovery_cnt;
	/* For mlo,
	* need to wait for catching all the signals
	* from all the mlo interfaces
	*/
	bool wait_for_mlo;
	int wait_for_mlo_timeout;
	int wait_for_mlo_retry;
	/* To check which interface reported a signal for mlo */
	int if_check[PCIE_IPC_AP_UNIT_MAX];
	/* Current signal in progress */
	dm_sig_info_t cur_sig;
	/* time cnt for cur sig */
	int cur_time_cnt;
	/* check a version file creation */
	int if_version_check[PCIE_IPC_AP_UNIT_MAX];
	/* count to check version file creation */
	int check_file_cnt;
	/* count threshold */
	int check_file_cnt_limit;
	/* NIC or FD */
	int if_drv_type[PCIE_IPC_AP_UNIT_MAX];
} dm_sig_status_t;

/* Health check signal related local info */
typedef struct hc_sig_info {
	uint hc_sig;
	uint hc_log_only; /* Only collect small debug logs, not memdump */
	uint is_dstall;		/* Is it a data(rx or tx) stall signal */
	uint dstall_dir;	/* Rx stall or Tx stall */
	uint n_dstall_reports;
} hc_sig_info_t;

static int dm_is_process_active(char * dirname);
static void dm_trim(char *str, size_t sz);
static int dm_read_pid_info_file(char *path, char *dep_cmd, size_t dep_cmd_sz,
	char *process_cmd, size_t process_cmd_sz);
static int dm_handle_process(char *pid, unsigned int depth);
static unsigned char dm_match_cmd(char *pid, char *process_cmd_needle);
static unsigned char dm_get_pid_of_cmd(char *dep_cmd, char *dep_pid, size_t dep_pid_sz);
static void dm_watchdog(void);
extern void kmem_watchdog(void);

#if defined(__CONFIG_DHDAP__)

dm_sig_status_t dm_sig_status;
bool is_sig_inprogress = FALSE;

#if defined(UBUS_CAPT_WLAN)
static bool ubus_capt_generated = FALSE;
#endif /* UBUS_CAPT_WLAN */

static int create_log_tmp_dirs(void);
static int create_dir(char *pdir);
static void handle_hc_dstall(dm_sig_info_t *siginfo, int nic_wl, int ifidx,
	hc_sig_info_t *hc_sig_info, char *basepath);

static bool is_all_mlo_if(void);
static int check_file_size(const char *srcfile, const char *tofile);
static int scan_dump_dir(const char *path, const char *dsign);
static int compare_files(const char *from, const char *to,
	const char *fname, int ifidx, const char *dsign);
static bool copy_files(const char *from, const char *to,
	const char *fname, int ifidx, const char *dsign);
static void time_formatting(time_t *rawtime, char *fmt);
static void driver_type_str(dm_sig_info_t *siginfo);

static unsigned long get_dir_space(const char *dir, bool is_free);
static unsigned long get_sys_mem(bool is_free_mem);

static bool is_driver_dump_path_to_misc(void);
static bool is_misc_partition_mounted(void);
static void print_storage_size(void);

static void check_missing_mlo_signals(void);
static void sig_handler(int signo, siginfo_t *sinfo, void *ctx);
static void sig_handler_queueing(dm_sig_info_t *siginfo);
static void sig_handler_watchdog(void);

static void check_recovery(dm_sig_info_t *sinfo, hc_sig_info_t *hc_sig_info);
static bool is_fast_restart(void);
static bool is_watchdog_enabled(void);
static void check_max_crash_logs(void);

static int is_ramfs(const char *dir);
static bool is_ramfs_mounted(void);
static bool is_misc_size_enough(void);
static void check_auto_mount_ramdisk(void);

static int is_wlup(int ifidx);
static void dm_term_init(void);
static int check_dump_dir(char *path);

static int get_assert_type(int ifidx);

#ifdef DM_NO_NVRAM_RESTART
static bool is_nvram_restart(void);
static void check_nvram_restart_done(void);
#endif /* DM_NO_NVRAM_RESTART */

#define SIGUSR3 SIGWINCH

/* Define SIGUSR4 for health check exclusively
 * Use SIGURG(default action ignore) for hc handling in the process.
 */
#define SIGUSR4 SIGURG

/* Define 6711 aux driver and Use SIGPWR */
#define SIGAUX          SIGPWR

/* MLO_IPC: Initialize all array element to -1. */
int nvram_mlo[PCIE_IPC_AP_UNIT_MAX] = { [ 0 ... (PCIE_IPC_AP_UNIT_MAX-1) ] = -1 };

char *_backup_dir = NULL;

int max_crash_logs = DEFAULT_CRASH_LOGS_LIMIT;  /* by default 3 */

/**
 * Executes a shell command. Optionally returns the resulting stdout. Retries executing shell
 * command if an error happened.
 *
 * @param[inout] outbuf     - If non-NULL, the stdout produced by cmd is captured into outbuf
 *                            (NUL-terminated, truncated to outbuf_len - 1 bytes if needed)
 * @param[in]    outbuf_len - Length of outbuf in [bytes]
 *
 * @return                  - a BCME_ return code
 */
static int
do_command_stdout(const char *cmd, char *outbuf, size_t outbuf_len)
{
	int cnt = 0, ret = BCME_OK, status = -1;

	if (outbuf && outbuf_len == 0) {
		DM_PRINT("%s BUFLEN PROBLEM", __FUNCTION__);
		return -1;
	}

	/* system()/pclose() return -1 if error
	 * WIFEXITED() returns zero if error
	 * WEXITSTATUS () returns non-zero if error
	 */
	while ((status == -1) || !WIFEXITED(status) ||
		(WIFEXITED(status) && WEXITSTATUS(status))) {

		if (outbuf) {
			FILE *fp;
			size_t len = 0;

			outbuf[0] = '\0';

			fp = popen(cmd, "r");
			if (fp) {
				len = fread(outbuf, 1, outbuf_len - 1, fp);
				outbuf[len] = '\0';
				status = pclose(fp);
			} else {
				status = -1;
			}
		} else {
			status = system(cmd);
		}

		cnt++;

		if (cnt > CMD_TRY_CNT) {
			DM_PRINT("do_command cmd = %s, status = %d\n", cmd, status);
			DM_PRINT("WIFEXITED %d, WEXITSTATUS %d\n",
				WIFEXITED(status), WEXITSTATUS(status));
			DM_PRINT("errno(%d)  = %s\n", errno, strerror(errno));
			ret = BCME_ERROR;
			break;
		}
	}

	return ret;
} /* do_command_stdout */

static int
do_command(const char *cmd)
{
	return do_command_stdout(cmd, NULL, 0);
}

static void
get_timestamp(time_t *rawtime, char *buffer, int max_len)
{
	time_t tmptime;
	struct tm *info;

	if (rawtime) {
		info = localtime(rawtime);
	} else {
		time(&tmptime);
		info = localtime(&tmptime);
	}
	strftime(buffer, max_len, "%F_%T", info);
}

static void
time_formatting(time_t *rawtime, char *fmt)
{
	char *tmp;
	/* get current timestamp */
	get_timestamp(rawtime, fmt, TIMESTAMP_LEN - 1);
	fmt[TIMESTAMP_LEN - 1] = '\0';

	/* reformatting time stamp string */
	tmp = fmt;
	while (*tmp) {
		if (*tmp == '-' || *tmp == ':') {
			*tmp = '_';
		}
		tmp++;
	 }
}

#ifdef DM_NO_NVRAM_RESTART
static bool
is_nvram_restart(void)
{
	char *val = (char *) nvram_get("_wlrestart_");
	if (val && (val[0] == '1') && (val[1] == '\0')) {
		return TRUE;
	}
	return FALSE;
}

static void
check_nvram_restart_done()
{
	while (is_nvram_restart()) {
		sleep(1);
	}
}
#endif /* DM_NO_NVRAM_RESTART */

static int
is_wlup(int ifidx)
{
	int val = 0, ret = BCME_OK;
	char ifname[IFNAME_LEN] = {0, };

	snprintf(ifname, sizeof(ifname), IFNAME_STR, ifidx);
	ret = wl_ioctl(ifname, WLC_GET_UP, &val, sizeof(val));
	if (ret < 0) {
		return ret;
	}

	return val;
}

/**
 * After all data has been collected from the system, the router has to be recovered. Recovery can
 * for instance be a fast restart, but also a reboot.
 *
 * Prerequisite: all signals have been processed (so is_all_signals_done() == TRUE)
 */
static void
handle_recovery(int nic_wl, int ifidx, int is_full_reboot)
{
	char cmd[CMD_LEN] = {0, };

	/*
	* If reboot is triggered,
	* all things in the ram disk will go away.
	* For ramdisk, fast_restart is required for recovery.
	*/
	if (!is_full_reboot &&
		(is_fast_restart() || is_ramfs_mounted())) {
		/*
		 * check support of wifi deep sleep power save.
		 * Wifi dsps is not supported for MLO capable radios.
		 */
#ifdef DM_NO_NVRAM_RESTART
		check_nvram_restart_done();
#endif /* DM_NO_NVRAM_RESTART */
		if (!(nvram_mlo[ifidx] >= 0) && (system("which wifi_dsps.sh") == 0)) {
			/* Fast Restart:
			 * wlconf <wlx> power_down/power_up
			*/
			DM_PRINT("wlconf power_down & up for recovery\n");

			snprintf(cmd, sizeof(cmd), "wlconf "IFNAME_STR" power_down", ifidx);
			cmd[(int)sizeof(cmd) - 1] = '\0';
			do_command(cmd);
			sleep(1);

			snprintf(cmd, sizeof(cmd), "wlconf "IFNAME_STR" power_up", ifidx);
			cmd[(int)sizeof(cmd) - 1] = '\0';
			do_command(cmd);
			sleep(1);
		}

		if (is_wlup(ifidx) <= 0) {
			/* Fast Restart - rc_restart */
			/* stop all services */
			DM_PRINT("Stop services\n");
			rc_stop();

			/*
			* rc_stop is a non-blocking call. So, add sufficient sleep
			* to make sure all services are stopped before proceeding.
			*/
			sleep(3);

			/* unload dhd */
			DM_PRINT("Unload dhd\n");
			unload_driver(nic_wl);
			sleep(1);

			/* reload dhd */
			DM_PRINT("Reload dhd\n");
			load_driver(nic_wl);
			sleep(1);

			/* start all services */
			DM_PRINT("Restart services\n");
			rc_start();
		}

		/*
		* if wlan interface doesn't recover in the case of fast_restart,
		* reboot will be triggered for recovery.
		*/
#ifdef DM_NO_NVRAM_RESTART
		check_nvram_restart_done();
#endif /* DM_NO_NVRAM_RESTART */

		if (is_wlup(ifidx) <= 0) {
			DM_PRINT("Not up " IFNAME_STR "from fast_restart - reboot\n", ifidx);
			rc_reboot();
		}
	} else {
		if (is_watchdog_enabled()) {
			/* full reboot */
			rc_reboot();
		} else {
			DM_PRINT("Watchdog disabled, ignoring dongle trap/wl kernel panic\n");
		} /* is_watchdog_enabled() */
	} /* if (!is_full_reboot ... */
} /* handle_recovery */

/* Filter out none "*.tgz" files */
static int
dir_filter(const struct dirent *dptr)
{
	if (strstr(dptr->d_name, CRASH_LOG_PREFIX) && strstr(dptr->d_name, ".tgz")) {
		return 1;
	}
	return 0;
}

/*
* Remove any extra crash logs that might have accumulated over time
* Prune the oldest crash logs
* retains: Number of crash logs to retain
*/
static int
delete_extra_crash_files(const char *log_dir, uint retains, char *last_dump_sign)
{
	struct dirent **fnamelist;
	int n, i;
	char filepath[PATH_LEN];
	char *dump_sign;

	if (!log_dir) {
		DM_PRINT("log_dir is NULL\n");
		return -1;
	}

	n = scandir(log_dir, &fnamelist, dir_filter, alphasort);
	if (n < 0) {
		DM_PRINT("could not scan log_dir(%s) folder, error: %s\n",
			log_dir, strerror(errno));
	} else {
		int deletes = n - retains;

		dump_sign = nvram_get("crash_log_last_dump_sign");
		if (last_dump_sign) {
			/* dump signature length always is 4 */
			if (strlen(last_dump_sign) == 4) {
				dump_sign = last_dump_sign;
			}
		}

		for (i = 0; i < n; i++) {
			if (deletes > 0) {
				/* To keep a dump with the latest dump signature */
				if (dump_sign &&
					strstr(fnamelist[i]->d_name, dump_sign)) {
					DM_PRINT("the latest dump sign is %s, "
						"don't delete %s\n", dump_sign,
						fnamelist[i]->d_name);
					continue;
				}

				deletes--;
				DM_PRINT("pruning old crash log - %s/%s\n", log_dir,
					fnamelist[i]->d_name);
				snprintf(filepath, sizeof(filepath), "%s/%s", log_dir,
					fnamelist[i]->d_name);
				unlink(filepath);
			}
			/* free each entry allocated by scandir() */
			free(fnamelist[i]);
		}
		free(fnamelist);
	}

	return BCME_OK;
} /* delete_extra_crash_files */

static unsigned long
get_sys_mem(bool is_free_mem)
{
	FILE *fp;
	char buf[PATH_MAX];
	unsigned long mem = 0;

	if ((fp = fopen("/proc/meminfo", "r")) == NULL) {
		DM_PRINT("Read meminfo fail, %s\n", strerror(errno));
		return mem;
	}

	while (fgets(buf, sizeof(buf), fp) != NULL) {
		if (is_free_mem) {
			if (sscanf(buf, "MemFree: %lu kB", &mem)) {
				break;
			}
		} else {
			if (sscanf(buf, "MemTotal: %lu kB", &mem)) {
				break;
			}
		}
	}

	fclose(fp);
	return mem;
}

/* max unsigned log value */
#define MAX_ULONG_VAL	0xffffffff
/*
 * get_dir_space() will multiply an unsigned long value with 1024.
 * In order to avoid overflow, the maximum value is divided by 1024.
 */
#define MAX_SPACE_VAL	(MAX_ULONG_VAL / 1024)

static unsigned long
get_dir_space(const char *dir, bool is_free)
{
	struct statfs dir_statfs;
	unsigned long space = 0;

	if (statfs(dir, &dir_statfs)) {
		DM_PRINT("statfs backup dir %s fail, error: %s\n", dir, strerror(errno));
		return space;
	}

	if (dir_statfs.f_type == RAMFS_MAGIC || dir_statfs.f_type == TMPFS_MAGIC) {
		space = get_sys_mem(is_free);
		if (!space) {
			DM_PRINT("Failed to get sys mem or empty space\n");
			return space;
		}

		/* To avoid overflow */
		if (space < MAX_SPACE_VAL) {
			space = space * 1024;
		} else {
			DM_PRINT("space value is overflowed\n");
			space = MAX_ULONG_VAL;
		}
	} else {
		if (is_free) {
			/* free space */
			space = dir_statfs.f_bsize * dir_statfs.f_bfree;
		} else {
			/* total space */
			space = dir_statfs.f_bsize * dir_statfs.f_blocks;
		}
	}
	return space;
} /* get_dir_space */

static int
is_ramfs(const char *dir)
{
	struct statfs dir_statfs;
	int ret = FALSE;

	if (statfs(dir, &dir_statfs)) {
		DM_PRINT("statfs backup dir %s fail, error: %s\n", dir, strerror(errno));
		return ret;
	}

	if (dir_statfs.f_type == RAMFS_MAGIC || dir_statfs.f_type == TMPFS_MAGIC) {
		ret = TRUE;
	}

	return ret;
}

/**
 * Copies log file (.tgz file) from the /tmp directory to persistent storage (e.g. the /data dir)
 * for one specific wl interface.
 *
 * @param[in] backup_dir  Contains e.g. the string '/data'
 */
static int
backup_logs(dm_sig_info_t *siginfo, const char *backup_dir,
	hc_sig_info_t *hc_sig_info)
{
	char tgzfile[PATH_LEN] = {0, };
	char fullpath[PATH_LEN * 2] = {0, };
	char backup_path[PATH_LEN] = {0, };
	char src_path[PATH_LEN] = {0, };
	char cmd[CMD_LEN] = {0, };
	DIR *dir;
	struct stat log_stat;
	/* some customers use large storage so integer is not enough */
	unsigned long free_space = 0;
	int ret = -1;

	if (!backup_dir) {
		DM_PRINT("backup_dir is NULL\n");
		goto fail;
	}

	snprintf(src_path, sizeof(src_path), "%s/", LOG_BASE_PATH);	/* eg /tmp/crash_logs */
	if (hc_sig_info &&
		hc_sig_info->hc_log_only) {
		snprintf(backup_path, sizeof(backup_path), "%s/%s/", _backup_dir,
			LOG_HC_FOLDER);
	} else {
		snprintf(backup_path, sizeof(backup_path), "%s/", _backup_dir);
	}

	snprintf(tgzfile, sizeof(tgzfile), "%s.tgz", siginfo->filename);
	snprintf(fullpath, sizeof(fullpath), "%s%s", src_path, tgzfile);

	if (!(dir = opendir(backup_path))) {
		DM_PRINT("Open backup dir %s fail, %s\n", backup_path, strerror(errno));
		goto fail;
	}
	closedir(dir);

	if (access(backup_path, W_OK)) {
		DM_PRINT("Access backup dir %s fail, error: %s\n", backup_path, strerror(errno));
		goto fail;
	}

	if (stat(fullpath, &log_stat)) {
		DM_PRINT("Open log file %s fail, %s\n", tgzfile, strerror(errno));
		goto fail;
	}

	free_space = get_dir_space(backup_dir, TRUE);
	if (log_stat.st_size > free_space || log_stat.st_size == 0) {
		DM_PRINT("Log size (%lld) over backup dir (%s%s) available space (%lu bytes)\n",
			(long long)log_stat.st_size, backup_dir,
			is_ramfs(backup_dir)? " a ram based fs": "", free_space);
		goto fail;
	}

	if (!copy_files(src_path, backup_path, tgzfile,
		siginfo->ifidx, siginfo->dump_signature)) {
		DM_PRINT("Failed to copy %s to %s", fullpath, backup_path);
		goto fail;
	}

	/*
	* delete all the things in /tmp/crash_logs
	* because tgz files are successfully moved.
	*/
	snprintf(cmd, sizeof(cmd), "rm -rf %s*", src_path);
	do_command(cmd);

	nvram_set("crash_log_last_dump_sign", siginfo->dump_signature);

	DM_PRINT("tgzfile (%s) is backed up to (%s%s)\n",
		fullpath, backup_path, is_ramfs(backup_path)? " a ram based fs": "");

	if (is_ramfs(backup_path)) {
		DM_PRINT("Please copy tgz files before rebooting "
			"because tgz files are in a ram disk\n");
	}

	sync();
	fflush(stdout);
	return 0;

fail:
	fflush(stderr);
	return ret;
} /* backup_logs */

int
merge_logs(char *subcommand, const char *dest, const char *src)
{
	char *file_buff = NULL;
	char delimiter[] = "--------------------------------------"
		"---------------------------------------\n";
	FILE *fp = NULL, *fp_temp = NULL;
	char cmd[100] = {0};
	int ret = BCME_OK;

	file_buff = (char*) malloc(HC_LOG_BUFF);
	if (file_buff == NULL) {
		DM_PRINT("Malloc failure\n");
		ret = BCME_ERROR;
		goto exit;
	}

	fp = fopen(dest, "a+");
	if (fp == NULL) {
		DM_PRINT("Cannot open file %s\n", dest);
		ret = BCME_ERROR;
		goto exit;
	}

	fp_temp = fopen(src, "r");
	if (fp_temp == NULL) {
		DM_PRINT("Cannot open file %s\n", src);
		ret = BCME_ERROR;
		goto exit;
	}

	/* update confluence link,  delimiter and type of log info to  main file */
	if (subcommand) {
		fprintf(fp, "%s", "\n");
		fprintf(fp, "%s", delimiter);
		fprintf(fp, "%s", subcommand);
		fprintf(fp, "%s", "\n");
		fprintf(fp, "%s", delimiter);
	} else {
		fprintf(fp, "%s", "\n");
	}

	while (fgets(file_buff, HC_LOG_BUFF, fp_temp)) {
		fprintf(fp, "%s", file_buff);
	}

	/* remove temp file */
	snprintf(cmd, sizeof(cmd), "rm -f %s", src);
	do_command(cmd);

exit:
	if (file_buff)
		free(file_buff);
	if (fp)
		fclose(fp);
	if (fp_temp)
		fclose(fp_temp);

	return ret;
} /* merge_logs */

void
capture_dstall_generic_logs(char *logfile, char *ifname)
{
	/* update buffer length based on the command/subcommand length */
	char command[100] = {0};
	char subcommand[50] = {0};

	snprintf(command, sizeof(command), "wl -i %s counters > %s", ifname, HC_TEMP_FILE);
	snprintf(subcommand, sizeof(subcommand), "wl -i %s counters", ifname);
	do_command(command);
	merge_logs(subcommand, logfile, HC_TEMP_FILE);

	/* Reset the counters */
	snprintf(command, sizeof(command), "wl -i %s reset_cnts", ifname);
	do_command(command);

	/* chanim_stats logs */
	snprintf(command, sizeof(command), "wl -i %s chanim_stats > %s", ifname, HC_TEMP_FILE);
	snprintf(subcommand, sizeof(subcommand), "wl -i %s chanim_stats", ifname);
	do_command(command);
	merge_logs(subcommand, logfile, HC_TEMP_FILE);
}

void
capture_dstall_scb_logs(char *logfile, char *ifname, char *eabuf)
{
	/* update buffer length based on the command length */
	char command[150] = {0};
	char subcommand[150] = {0};

	/* dummy command here needed as first dpstats dumps are not displaying updated
	 * value and the second command does it.
	 */
	snprintf(command, sizeof(command), "wl -i %s dpstats c:// a:%s m:%s p:%s > %s",
		ifname, eabuf, eabuf, eabuf, HC_TEMP_FILE);
	do_command(command);

	/* dpstats dumps */
	do_command(command);

	snprintf(subcommand, sizeof(subcommand), "wl -i %s dpstats c:// a:%s m:%s p:%s",
		ifname, eabuf, eabuf, eabuf);
	merge_logs(subcommand, logfile, HC_TEMP_FILE);
}

/* place holder to add further logs in future */
void
capture_dstall_wlc_logs(char *logfile, char *ifname, char *eabuf)
{
	return;
}

/* place holder to add further logs in future */
void
capture_dstall_bsscfg_logs(char *logfile, char *ifname, char *eabuf)
{
	return;
}

void
capture_dstall_scb_bsscfg_logs(char *logfile, char *ifname)
{
	/* update buffer length based on the command length */
	char command[100] = {0};
	char subcommand[100] = {0};

	/* assoclist logs */
	snprintf(command, sizeof(command), "wl -i %s assoclist > %s", ifname, HC_TEMP_FILE);
	snprintf(subcommand, sizeof(subcommand), "wl -i %s assoclist", ifname);
	do_command(command);
	merge_logs(subcommand, logfile, HC_TEMP_FILE);
}

static int
check_file_size(const char *srcfile, const char *tofile)
{
	int src_size = 0, to_size = 0, ret = 0;
	struct stat file_stat;

	ret = stat(srcfile, &file_stat);

	if (!ret && (file_stat.st_size >= 0)) {
		if (!tofile) {
			DM_PRINT("log (%s) collected, file size %lld bytes\n",
				srcfile, (long long)file_stat.st_size);
		}
		src_size = file_stat.st_size;
	} else {
		DM_PRINT("log (%s) is not available or an empty file - ret = %d, err = %s\n",
			srcfile, ret, strerror(errno));
		return FALSE;
	}

	if (tofile) {
		ret = stat(tofile, &file_stat);

		if (!ret && (file_stat.st_size >= 0)) {
			to_size = file_stat.st_size;
			DM_PRINT("from %s %d bytes to %s %d bytes\n",
				srcfile, src_size, tofile, to_size);
		} else {
			DM_PRINT("log (%s) is not available or "
				"an empty file - ret = %d, err = %s\n",
				tofile, ret, strerror(errno));
			return FALSE;
		}

		/* compare size */
		if (to_size != src_size) {
			DM_PRINT("%s %d bytes, %s %d bytes - mismatch\n",
				srcfile, src_size, tofile, to_size);
			return FALSE;
		}
	}
	return TRUE;
} /* check_file_size */

static int
scan_dump_dir(const char *path, const char *dsign)
{
	int fcnt = 0;
	struct dirent *entry;
	DIR *dir = NULL;
	struct stat dir_stat;
	char filepath[PATH_LEN] = {0, };

	dir = opendir(path);
	if (dir) {
		while ((entry = readdir(dir)) != NULL) {
			snprintf(filepath, sizeof(filepath), "%s%s", path, entry->d_name);

			if (!stat(filepath, &dir_stat) && S_ISDIR(dir_stat.st_mode)) {
				continue;
			}

			/* to check dumps with same dump signature */
			if (strstr(entry->d_name, dsign)) {
				fcnt++;
			}
		}
		closedir(dir);
	}
	return fcnt;
} /* scan_dump_dir */

/*
* if copying all the files in a directory is done,
* the number of files is checked first and then
* each file's size is checked
*/
static int
compare_files(const char *from, const char *to,
	const char *fname, int ifidx, const char *dsign)
{
	int from_cnt = 0, to_cnt = 0, ret = 0;
	struct dirent *entry = NULL;
	DIR *dir = NULL;
	char srcfilepath[PATH_LEN] = {0, };
	char tofilepath[PATH_LEN] = {0, };
	struct stat dir_stat;

	if (!fname) {
		/* files in /tmp/wlX directory */
		from_cnt = scan_dump_dir(from, dsign);
		/* files in the basepath */
		to_cnt = scan_dump_dir(to, dsign);

		if (from_cnt != to_cnt) {
			DM_PRINT("The number of copyied file mismatch for wl%d = %d, %d\n",
				from_cnt, to_cnt, ifidx);
			return ret;
		}

		DM_PRINT("Collected %d files from %s to %s\n", from_cnt, from, to);

		dir = opendir(from);
		if (dir) {
			while ((entry = readdir(dir)) != NULL) {
				snprintf(srcfilepath, sizeof(srcfilepath), "%s%s",
					from, entry->d_name);
				snprintf(tofilepath, sizeof(tofilepath), "%s%s",
					to, entry->d_name);

				/* skip "." and ".." directories */
				if (!stat(srcfilepath, &dir_stat) &&
					S_ISDIR(dir_stat.st_mode)) {
					continue;
				}

				/* exclude dumps in case of dump sign mismatch */
				if (!strstr(entry->d_name, dsign)) {
					if (!strstr(entry->d_name, "log_revinfo_wl")) {
						continue;
					}
				}

				ret = check_file_size(srcfilepath, tofilepath);
				if (!ret) {
					break;
				}
			} /* while() loop */
			closedir(dir);
			dir = NULL;
		}
	} else {
		/* check one file */
		snprintf(srcfilepath, sizeof(srcfilepath), "%s%s", from, fname);
		snprintf(tofilepath, sizeof(tofilepath), "%s%s", to, fname);

		ret = check_file_size(srcfilepath, tofilepath);
	} /* if (!fname) */

	return ret;
} /* compare_files */

/**
 * Copies one file, eg from /tmp/wl0/ to /tmp/crash_logs/debug-2026_02_20_11_47_39_988a_wl0_DHD/,
 * or from /tmp/crash_logs/ to /data.
 * Checks if copy operation is succeeded or not and then retries again based on the number of the
 * files and size in src path and dst path
 *
 * @param[in] fname  - NULL for a move of a directory, otherwise this is the filename to copy.
 */
static bool
copy_files(const char *from, const char *to,
	const char *fname, int ifidx, const char *dsign)
{
	int c;
	char command[CMD_LEN] = {0, };
	char filepath[PATH_LEN] = {0, };
	DIR *dir = NULL;
	struct dirent *entry = NULL;
	struct stat dir_stat;

	for (c = 0; c < CMD_TRY_CNT; c++) {
		if (!fname) {
			bool failure_occurred = FALSE;

			dir = opendir(from);
			if (dir) {
				while ((entry = readdir(dir)) != NULL) {

					snprintf(filepath, sizeof(filepath), "%s%s",
						from, entry->d_name);

					/* to skip '.' and '..' */
					if (!stat(filepath, &dir_stat) &&
						S_ISDIR(dir_stat.st_mode)) {
						continue;
					}

					/* exclude dumps in case of dump sign mismatch */
					if (!strstr(entry->d_name, dsign)) {
						if (!strstr(entry->d_name,
							LOG_TINYKCORE_FILENAME)) {
							continue;
						}
					}
					/* reject filenames containing shell metacharacters */
					if (strspn(entry->d_name,
						"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
						"abcdefghijklmnopqrstuvwxyz"
						"0123456789._-") !=
						strlen(entry->d_name)) {
						char bad_filepath[PATH_MAX];
						snprintf(bad_filepath, sizeof(bad_filepath),
							"%s%s", from, entry->d_name);
						DM_PRINT("Bad filename : %s\n", entry->d_name);
						unlink(bad_filepath);
						continue;
					}

					/* dump_log_revinfo_XXX.txt is moved to
					 * log_revinfo_XXX.txt to keep tools unchanged. */
					if (strstr(entry->d_name, "log_revinfo")) {
						snprintf(command, sizeof(command),
							"mv %s%s %slog_revinfo_wl%d.txt",
							from, entry->d_name, to, ifidx);
					} else {
						snprintf(command, sizeof(command), "mv %s%s %s%s",
							from, entry->d_name, to, entry->d_name);
					}

					if (do_command(command) != BCME_OK) {
						failure_occurred = TRUE;
					}
				} /* while () loop */

				closedir(dir);

				/* not calling compare_files() since the source dir is empty after
				 * the linux 'mv' command line
				 */
				if (!failure_occurred) {
					return TRUE;
				}
			} /* if (dir) */
		} else {
			snprintf(command, sizeof(command), "cp %s%s %s%s",
				from, fname, to, fname);
			do_command(command);
			if (compare_files(from, to, fname, ifidx, dsign)) {
				return TRUE;
			}
		} /* if (!fname) */

		sleep(1);
	} /* for() loop */

	return FALSE;
} /* copy_files */

static void
create_otherdumpfiles(const char *path, bool mtd_dump)
{
	char command[CMD_LEN] = {0, };
	char filepath[PATH_LEN + OTHER_DUMP_NAME_LEN + 1] = {0, };
	int c;

	/* uname version - uname.txt */
	snprintf(filepath, sizeof(filepath), "%s/%s", path, LOG_UNAME_FILENAME);
	for (c = 0; c < CMD_TRY_CNT; c++) {
		snprintf(command, sizeof(command), "uname -a > %s/%s",
			path, LOG_UNAME_FILENAME);
		do_command(command);
		sleep(1);

		if (check_file_size(filepath, NULL)) {
			break;
		}
	}

	/* nvram dump - nvram_dump.txt */
	snprintf(filepath, sizeof(filepath), "%s/%s", path, LOG_NVRAM_DUMP_FILENAME);
	for (c = 0; c < CMD_TRY_CNT; c++) {
		/*
		 * Due to security reasons,
		 * the dump doesn't have security keys.
		 */
		snprintf(command, sizeof(command), "nvram dump | grep -Ev "
			"'(psk|radius_key|key[1-4]|pin|passwd|password)=' > %s/%s",
			path, LOG_NVRAM_DUMP_FILENAME);
		do_command(command);
		sleep(1);

		if (check_file_size(filepath, NULL)) {
			break;
		}
	}

	/* copy module section info */
	snprintf(command, sizeof(command), "cp %s/%s %s/%s",
		_backup_dir, LOG_MODSECTIONS_FILENAME, path, LOG_MODSECTIONS_FILENAME);
	do_command(command);
	sleep(1);

	/* move btrace output files */
	snprintf(command, sizeof(command), "mv %s/%s %s",
		BTRACE_PATH, BTRACE_FILE_NAME_DEFAULT, path);
	do_command(command);
	sleep(1);

	if (mtd_dump)
		return;

	/* dmesg - dmesg.txt */
	snprintf(filepath, sizeof(filepath), "%s/%s", path, LOG_DMESG_FILENAME);
	for (c = 0; c < CMD_TRY_CNT; c++) {
		snprintf(command, sizeof(command), "dmesg > %s", filepath);
		do_command(command);
		sleep(1);

		if (check_file_size(filepath, NULL)) {
			break;
		}
	}

	/* include tiny kernel coredump if present */
	if (access("/proc/tinykcore", F_OK) == 0) {
		snprintf(command, sizeof(command), "cp /proc/tinykcore %s/%s",
			path, LOG_TINYKCORE_FILENAME);
		do_command(command);
		sleep(1);
	}
} /* create_otherdumpfiles */

/* Filter only "hc_ts.bin" files */
static int
filter_hc_dbg_file(const struct dirent *dptr)
{
	if (dptr && strstr(dptr->d_name, HC_DBG_DATA_PREFIX) &&
		strstr(dptr->d_name, ".bin")) {
		return TRUE;
	}
	return FALSE;
}

/* Copy the health check debug data file (hc_timestamp.bin) for the health check event */
void
hc_cpy_dbg_logfile(hc_sig_info_t *hc_sig_info, char *basepath, int ifidx)
{
	char command[CMD_LEN] = {0, };
	char filepath[256];
	struct dirent **fnamelist = NULL;
	int i, n;

	/* Create the folder wlx */
	snprintf(filepath, sizeof(filepath), "%s/wl%u", basepath, ifidx);
	if (mkdir(filepath, 0777) < 0 && errno != EEXIST) {
		perror("could not create hc logbase/wlx folder");
		return;
	}
	/* Copy the hc_ts.bin file for non data stall health checks */
	if (hc_sig_info->n_dstall_reports == 0) {
		/* Scan the dir for hc_tx.bin files */
		snprintf(filepath, sizeof(filepath), "/tmp/hc/if%u", ifidx);
		n = scandir(filepath, &fnamelist, filter_hc_dbg_file, alphasort);
		if (n > 0) {
			/* Take the first(oldest file) for process */
			snprintf(command, sizeof(command), "cp -f /tmp/hc/if%u/%s %s/wl%u/",
				ifidx, fnamelist[0]->d_name, basepath, ifidx);
			do_command(command);

			snprintf(command, sizeof(command), "rm -f /tmp/hc/if%u/%s",
				ifidx, fnamelist[0]->d_name);
			do_command(command);

			for (i = 0; i < n; i++) {
				/* free each entry allocated by scandir() */
				free(fnamelist[i]);
			}

			free(fnamelist);
		}
	}
	return;
} /* hc_cpy_dbg_logfile */

static void
extract_dump_signature(char *path, char *sign)
{
	struct dirent *entry;
	DIR *dir = NULL;
	char temp[FILE_LEN] = {0, };
	char *tmp = NULL, *tmp1 = NULL, *tmp2 = NULL;

	dir = opendir(path);
	if (!dir) {
		DM_PRINT("Failed to extract dump sign\n");
		return;
	}

	while ((entry = readdir(dir)) != NULL) {
		if (strstr(entry->d_name, "dump_") ||
			strstr(entry->d_name, ".txt") || strstr(entry->d_name, ".bin")) {
			strlcpy(temp, entry->d_name, FILE_LEN);

			/* filter .txt or .bin */
			tmp = strtok(temp, ".");
			/* tokenize "_" because it's like dump_macx_5c02.txt */
			tmp1 = strtok(tmp, "_");

			while (tmp1 != NULL) {
				tmp2 = tmp1;
				tmp1 = strtok(NULL, "_");
			}

			strlcpy(sign, tmp2, DUMP_SIGN_LEN);
			break;
		}
	}
	closedir(dir);
} /* extract_dump_signature */

static void
tarball_name_formatting(dm_sig_info_t *siginfo, hc_sig_info_t *hc_sig_info)
{
	char crash_log_prefix[CRASH_LOG_FOLDERNAME_SZ] = CRASH_LOG_PREFIX;
	int nic_wl = (siginfo->signo == SIGUSR1), len = 0;

	/*
	* MTD : SIGTRAP
	* NIC : SIGUSR1
	* DHD : SIGUSR2
	* MLO : SIGUSR3
	* HC(health-check) : SIGUSR4 (HEALTH_CHECK_SIG == SIGURG)
	*/

	len = strlen(siginfo->timestamp);
	if (len >= sizeof(siginfo->timestamp)) {
		len = sizeof(siginfo->timestamp) - 1;
		siginfo->timestamp[len] = '\0';
	}

	switch (siginfo->signo) {
#ifdef DM_AUX_DRIVER_SUPPORT
	case SIGAUX:
		DM_PRINT("Handle signal(%s, %d) on interface aux%d, dump signature %s\n",
			siginfo->drv_type, siginfo->signo, siginfo->ifidx, siginfo->dump_signature);

		snprintf(siginfo->filename, sizeof(siginfo->filename),
			"%s%s_%s_"AUX_IFNAME_STR"_%s", crash_log_prefix,
			siginfo->timestamp, siginfo->dump_signature, siginfo->ifidx,
			siginfo->drv_type);
		break;
#endif /* DM_AUX_DRIVER_SUPPORT */
	case SIGUSR4:
		/*
		* HC signal can just report a health-check report.
		* So there is no dump signature.
		*/
		DM_PRINT("Handle signal(%s, %d) on interface wl%d, nic_wl %d\n",
			siginfo->drv_type, siginfo->signo, siginfo->ifidx, nic_wl);

		/* Format : debug-2022_08_01_03_46_57_wl1_HC */
		snprintf(siginfo->filename, sizeof(siginfo->filename), "%s%s_"IFNAME_STR"_%s",
			crash_log_prefix, siginfo->timestamp, siginfo->ifidx,
			siginfo->drv_type);
		break;
	case SIGTRAP:
		DM_PRINT("Handle trap info stored on MTD partition\n");
		snprintf(siginfo->filename, sizeof(siginfo->filename), "%s%s_%s_mtd_dumps",
			crash_log_prefix, siginfo->timestamp, siginfo->dump_signature);
		break;
	default:
		if (siginfo->check_init) {
			DM_PRINT("Create a tgz with dumps on interface wl%d, dump signature %s\n",
				siginfo->ifidx, siginfo->dump_signature);

			snprintf(siginfo->filename, sizeof(siginfo->filename), "%s%s_%s_"IFNAME_STR,
				crash_log_prefix, siginfo->timestamp, siginfo->dump_signature,
				siginfo->ifidx);
		} else {
			DM_PRINT("Handle signal(%s, %d) on interface wl%d, dump signature %s, "
				"nic_wl %d\n", siginfo->drv_type, siginfo->signo,
				siginfo->ifidx, siginfo->dump_signature, nic_wl);

			/*
			* Format - debug-timestamp_sign_wlX_type
			* -  debug-2022_08_01_03_46_57_abcd_wl1_DHD
			*/
			snprintf(siginfo->filename, sizeof(siginfo->filename),
				"%s%s_%s_"IFNAME_STR"_%s", crash_log_prefix,
				siginfo->timestamp, siginfo->dump_signature, siginfo->ifidx,
				siginfo->drv_type);
		}
		break;
	}

	/*
	* In case of MLO
	* - debug-2022_08_01_03_46_57_abcd_wl1_MLO_MAP
	* - debug-2022_08_01_03_46_57_abcd_wl1_MLO_AAP1
	*/
	if (siginfo->mlo_sig) {
		if (nvram_mlo[siginfo->ifidx] >= 0) {
			/* in case of MAP */
			if (!nvram_mlo[siginfo->ifidx]) {
				snprintf(siginfo->filename, sizeof(siginfo->filename),
					"%s%s_%s_"IFNAME_STR"_%s_MAP", crash_log_prefix,
					siginfo->timestamp, siginfo->dump_signature,
					siginfo->ifidx,	siginfo->drv_type);
			} else {
			/* in case of AAP */
				snprintf(siginfo->filename, sizeof(siginfo->filename),
					"%s%s_%s_"IFNAME_STR"_%s_AAP%d", crash_log_prefix,
					siginfo->timestamp, siginfo->dump_signature, siginfo->ifidx,
					siginfo->drv_type, nvram_mlo[siginfo->ifidx]);
			}
		} /* if(nvram_mlo[.... */
	} /* if (siginfo->signo == SIGUSR3) */

	siginfo->filename[FILE_LEN - 1] = '\0';
	DM_PRINT("%s.tgz creation start\n", siginfo->filename);
} /* tarball_name_formatting */

/* Maintain latest 3 sets of logs */
static int
cleanup_hc_logs(char *logdir, int to_retain)
{
	struct dirent **filelist = NULL;
	int num_log = 0, i = 0, delete = 0;
	char filepath[PATH_LEN + FILE_LEN + 1] = {0, };

	num_log = scandir(logdir, &filelist, NULL, alphasort);
	if (num_log < 0) {
		DM_PRINT("Health Check: logs not found\n");
		return -1;
	} else {
		if (num_log > to_retain) {
			delete = (num_log - to_retain);
			for (i = 0; (i < delete); i++) {
				snprintf(filepath, sizeof(filepath), "%s/%s", logdir,
					filelist[i]->d_name);
				unlink(filepath);
			}
		}
	}
	for (i = 0; i < num_log; i++)
		free(filelist[i]);
	free(filelist);
	return 0;
} /* cleanup_hc_logs */

static int
cp_hc_logs(char *backup_dir, char *basepath)
{
	char hc_dir[PATH_LEN] = {0};
	char cp_file[CMD_LEN] = {0};
	DIR *dir = NULL;
	struct dirent *read_dir = NULL;
	int ret = 0;

	snprintf(hc_dir, sizeof(hc_dir), "%s/%s", _backup_dir, LOG_HC_FOLDER);
	if (cleanup_hc_logs(hc_dir, LOGS_TO_RETAIN) < 0) {
		DM_PRINT("Health Check: logs empty\n");
		ret = BCME_ERROR;
		goto exit;
	}

	dir = opendir(hc_dir);
	if (!dir) {
		DM_PRINT("Health Check: opendir() empty\n");
		ret = BCME_ERROR;
		goto exit;
	}

	while ((read_dir = readdir(dir)) != NULL) {
		if (strstr(read_dir->d_name, "_HC.tgz")) {
			snprintf(cp_file, sizeof(cp_file), "cp %s/%s %s/%s",
				hc_dir, read_dir->d_name, basepath, read_dir->d_name);
			do_command(cp_file);
		}
	}

exit:
	if (dir)
		closedir(dir);

	return ret;
} /* cp_hc_logs */

#if defined(UBUS_CAPT_WLAN)
/* Return non-zero if path is a safe absolute filesystem path for an NVRAM-configured script:
 * begin with '/', contain no ".." traversal components, and consist entirely of [A-Za-z0-9/._-].
 */
 static int
 nvram_script_path_safe(const char *path)
 {
	static const char safe_chars[] =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789/._-";
	return ((path[0] == '/') &&
		(strstr(path, "..") == NULL) &&
		(path[strspn(path, safe_chars)] == '\0'));
 }
#endif /* UBUS_CAPT_WLAN */

/**
 * Is called for a specific wl instance. Checks driver generated dump files (in the /tmp/wlX dir),
 * copies them to a /tmp/crash_logs/.. directory and creates a .tgz file in the /tmp directory.
 */
static int
capture_logs(dm_sig_info_t *siginfo, hc_sig_info_t *hc_sig_info)
{
	/*
	* NIC : SIGUSR1
	* DHD : SIGUSR2
	* MLO : SIGUSR3
	* HC(health-check) : SIGUSR4 (HEALTH_CHECK_SIG == SIGURG)
	*/

	char basepath[PATH_LEN] = {0, };	/* eg: /tmp/crash_logs/debug-2022_08_01.. */
	char filepath[PATH_LEN * 2] = {0, };
	char command[CMD_LEN] = {0, };
	char topath[PATH_LEN + 1] = {0, };
	char tmp_path[PATH_LEN] = {0, };	/* eg: /tmp/wl1/ */
	int size = 0;
	int nic_wl = (siginfo->signo == SIGUSR1);
	int ifidx = siginfo->ifidx;
	bool incomplete = FALSE;
	bool mtd_dump_logs = FALSE;
	char ifname[IFNAME_LEN] = {0};
	char stdout_buf[CMD_LEN] = {0, };	/* contains stdout produced by a shell command */

	tarball_name_formatting(siginfo, hc_sig_info);

	if (mkdir(LOG_BASE_PATH, 0777) < 0 && errno != EEXIST) {
		DM_PRINT("Could not create %s folder\n", LOG_BASE_PATH);
		return BCME_ERROR;
	}

	/*
	* basepath has a whole path
	* like /tmp/crash_logs/debug-2022_08_01_03_46_57_abcd_wl1_MLO_MAP
	*/
	snprintf(basepath, sizeof(basepath), "%s/%s", LOG_BASE_PATH, siginfo->filename);

	if (mkdir(basepath, 0777) < 0 && errno != EEXIST) {
		DM_PRINT("Could not create %s folder\n", basepath);
		return BCME_ERROR;
	}

	/* Copy the hc folder structure(+rename ifx =>wlx) and client's event debug data files */
	if (hc_sig_info &&
		hc_sig_info->hc_sig) {

		hc_cpy_dbg_logfile(hc_sig_info, basepath, ifidx);

		/* Take the logs needed for data stall debug, copy the logs into basepath */
		if (hc_sig_info->n_dstall_reports) {
			handle_hc_dstall(siginfo, nic_wl, ifidx,
				hc_sig_info, basepath);
			goto exit;
		}
	}

	/* Print dump file list and files in a backup dir */
	switch (siginfo->signo) {
#ifdef DM_AUX_DRIVER_SUPPORT
		case SIGAUX:
			snprintf(tmp_path, sizeof(tmp_path),
					DUMP_BASE_PATH "/" AUX_IFNAME_STR "/", ifidx);
			break;
#endif /* DM_AUX_DRIVER_SUPPORT */
		case SIGTRAP:
			snprintf(tmp_path, sizeof(tmp_path),
					DUMP_BASE_PATH "/mtd/");
			mtd_dump_logs = TRUE;
			break;
		default:
			snprintf(tmp_path, sizeof(tmp_path),
					DUMP_BASE_PATH "/" IFNAME_STR "/", ifidx);
			break;
	}

	DM_PRINT("Print dump files in %s\n", tmp_path);
	snprintf(command, sizeof(command), "ls -alt %s", tmp_path);
	do_command(command);

#if defined(UBUS_CAPT_WLAN)
	if (!ubus_capt_generated) {
		/* create the capture files once, even in case of multiple wl instances */
		char *val = NULL;

		ubus_capt_generated = TRUE;
		val = (char *)nvram_get("dmon_script_on_crash");
		if (val == NULL) {
			val = "/etc/init.d/on_crash_detected.sh";
		} else if (!nvram_script_path_safe(val)) {
			DM_PRINT("Unsafe dmon_script_on_crash value, using default\n");
			val = "/etc/init.d/on_crash_detected.sh";
		}

		if (access(val, F_OK) == 0) {
			DM_PRINT("Calling script %s\n", val);
			do_command(val); /* ubus capture engines, writes 2 files to /data dir */
		}
	}
#endif /* UBUS_CAPT_WLAN */

	/*
	 * To check what files are in the backup directory, files in the directory are printed.
	 * In case it fails to move tgz files to the directory due to no space left, we need to
	 * check what files take up the space.
	 */
	DM_PRINT("Print files in backup (%s) directory\n", _backup_dir);
	snprintf(command, sizeof(command), "ls -l %s", _backup_dir);
	do_command(command);

	/*
	* all dumps are created by drivers
	* and dump files are in /tmp/wlX directory
	* and then copy the files into /tmp/crash_logs directory.
	* if a tgz file is successfully created,
	* it is copied in the backup dir
	*/

	/* basepath - /tmp/crash_logs/debug-timestamp_wlX */
	snprintf(topath, sizeof(topath), "%s/", basepath);

	if (!siginfo->dump_cmpl) {
		incomplete = TRUE;
		DM_PRINT("Driver didn't signal dump completion - copying dumps created so far\n");
	}

	/* from '/tmp/wlX/' to '/tmp/crash_logs/debug-timestamp_wlX' */
	if (!copy_files(tmp_path, topath, NULL, ifidx, siginfo->dump_signature)) {
		incomplete = TRUE;
		DM_PRINT("Storing some dumps in %s failed\n", topath);
	}

	/* copy health check logs */
	snprintf(ifname, sizeof(ifname), IFNAME_STR, siginfo->ifidx);
	if (strstr(basepath, ifname)) {
		if (cp_hc_logs(_backup_dir, basepath) < 0)
			DM_PRINT("cp health check logs failed\n");
	}

	/* dump PCIe root complex registers to a file - this do-while iterates only one time */
	if (!mtd_dump_logs) {
		uint rc_domain;
		uint rc_core_idx;

		snprintf(command, sizeof(command), "ethtool -i wl%d | grep bus-info:",
		         siginfo->ifidx);
		if (do_command_stdout(command, stdout_buf, sizeof(stdout_buf)) < 0) {
			goto other;
		}

		/* example stdout_buf: 'bus-info: 0001:01:00.0' */
		if (sscanf(stdout_buf, "bus-info: %x:", &rc_domain) != 1) {
			DM_PRINT("pcie rc domain not found\n");
			goto other;
		}

		/* given the domain number, find the pcie rc core number */
		snprintf(command, sizeof(command),
			 "cat /proc/pcie_hcd/coreinfo | grep 000%d", rc_domain);
		if (do_command_stdout(command, stdout_buf, sizeof(stdout_buf)) < 0) {
			DM_PRINT("failed to map pcie rc domain to core index (1)\n");
			goto other;
		}

		if (sscanf(stdout_buf, "%x: 000", &rc_core_idx) != 1) {
			DM_PRINT("failed to map pcie rc domain to core index (2)\n");
			goto other;
		}

		snprintf(command, sizeof(command),
			 "echo regdump %d > /proc/pcie_hcd/cmd", rc_core_idx);
		do_command(command);
		snprintf(command, sizeof(command),
			 "cat /proc/pcie_hcd/resp > %s/dump_pcie_rc_regs_wl%d_%s.txt",
			 basepath, siginfo->ifidx, siginfo->dump_signature);
		do_command(command);

		snprintf(command, sizeof(command),
			 "echo trace %d read > /proc/pcie_hcd/cmd", rc_core_idx);
		do_command(command);
		snprintf(command, sizeof(command),
			 "cat /proc/pcie_hcd/resp > %s/dump_pcie_rc_dbgfifo_wl%d_%s.txt",
			 basepath, siginfo->ifidx, siginfo->dump_signature);
		do_command(command);
	}

other:
	create_otherdumpfiles(basepath, mtd_dump_logs);

exit:
#if defined(UBUS_CAPT_WLAN)
	snprintf(command, sizeof(command), "cp /data/ubus_capture_blk_*.txt %s | true", basepath);
	do_command(command);
#endif /* UBUS_CAPT_WLAN */

	/* assure file handles are idle before creating tar */
	sync();

	/* tar/zip the logs and memory dump */
	snprintf(command, sizeof(command), "tar cf %s.tar -C %s %s", basepath,
		LOG_BASE_PATH, siginfo->filename);
	if (do_command(command) < 0) {
		DM_PRINT("%s error to create a tar\n", command);
		return BCME_ERROR;
	}

	snprintf(filepath, sizeof(filepath), "%s.tar", basepath);
	size = check_file_size(filepath, NULL);
	if (!size) {
		DM_PRINT("%s size is %d error\n", filepath, size);
		snprintf(command, sizeof(command), "rm -rf %s", filepath);
		do_command(command);
		return BCME_ERROR;
	}

	/*
	* If fast_restart is set, dumps are still in /tmp/wlX.
	* After recovery, the previous dumps can be included into another tgz file.
	* These will be still in there until reboot is triggered.
	* Not to mix up dumps, dumps are needed to be removed.
	* If dumps are in misc partition or on a ramdisk,
	* these will be there in case of deleting these.
	*/
	if (is_fast_restart() ||
		is_driver_dump_path_to_misc() ||
		is_ramfs_mounted()) {
		/* delete the dump folder /tmp/wlX */
		snprintf(command, sizeof(command), "rm -f " DUMP_BASE_PATH
			"/" IFNAME_STR "/*", ifidx);
		do_command(command);
#ifdef DM_AUX_DRIVER_SUPPORT
		snprintf(command, sizeof(command), "rm -f " DUMP_BASE_PATH
			"/" AUX_IFNAME_STR "/*", ifidx);
		do_command(command);
#endif /* DM_AUX_DRIVER_SUPPORT */
	}

	/*
	 * delete the raw folder
	 * like /tmp/crash_logs/debug-2022_08_01_03_46_57_abcd_wl1_MLO_MAP
	 * a tarball was successfully created.
	 */
	snprintf(command, sizeof(command), "rm -rf %s", basepath);
	do_command(command);

	snprintf(command, sizeof(command), "gzip -c %s.tar > %s.tgz", basepath,
		basepath);
	if (do_command(command) < 0) {
		DM_PRINT("%s error to create a tgz\n", command);
		return BCME_ERROR;
	}

	/* create a tgz file from a tar */
	snprintf(filepath, sizeof(filepath), "%s.tgz", basepath);
	size = check_file_size(filepath, NULL);
	/* return value is the size of the tgz file */
	if (!size) {
		DM_PRINT("%s size is %d error\n", filepath, size);
		snprintf(command, sizeof(command), "rm -rf %s", filepath);
			do_command(command);
		return BCME_ERROR;
	}

	if (incomplete) {
		DM_PRINT("Tarball (%s.tgz) content may be incomplete\n", basepath);
	}

	/* delete the .tar file after compression */
	snprintf(command, sizeof(command), "rm -rf %s.tar", basepath);
	do_command(command);

#if SOCRAM_DUMP_ON_PROLONG_STALL
	if (access(HC_SOCRAM_FILE, F_OK) == 0) {
		/* delete socram_dump.txt file */
		snprintf(command, sizeof(command), "rm -rf %s", HC_SOCRAM_FILE);
		do_command(command);
	}
#endif
	return size;
} /* capture_logs */

/* generates logs for one specific wl interface */
static void
collect_logs_by_if(dm_sig_info_t *siginfo, hc_sig_info_t *hc_sig_info)
{
	char basepath[FILE_LEN] = {0, };
	char ifname_string[IFNAME_LEN] = {0, };
	int log_size, retain_logs;
	/* some customers use large storage so integer is not enough */
	unsigned long free_space = 0;

	DM_PRINT("Logging timestamp: %s\n", siginfo->timestamp);

	/* capture_logs() checks dump files and creates a tgz file */
	log_size = capture_logs(siginfo, hc_sig_info);
#ifdef DM_AUX_DRIVER_SUPPRORT
	if (siginfo->signo == SIGAUX) {
		snprintf(ifname_string, IFNAME_LEN, AUX_IFNAME_STR, siginfo->ifidx);
	} else
#endif /* DM_AUX_DRIVER_SUPPORT */
	{
		snprintf(ifname_string, IFNAME_LEN, IFNAME_STR, siginfo->ifidx);
	}

	if (log_size < 0) {
		DM_PRINT("Capture failed for %s\n", ifname_string);
		return;
	} else if (hc_sig_info && (hc_sig_info->hc_log_only)) {
		if (log_size > SIZE_SMALL_HC_LOGS) {
			DM_PRINT("Log size:%u, is > %u Bytes, Not able to restore!!\n",
				log_size, SIZE_SMALL_HC_LOGS);
			return;
		} else {
			/* Limit the no of files in the hc folder */
			snprintf(basepath, sizeof(basepath), "%s/%s", _backup_dir,
				LOG_HC_FOLDER);
			delete_extra_crash_files(basepath, (MAX_HC_LOGS - 1), NULL);

			/* Small logs, just proceed to save */
			goto backup;
		}
	}

	/* Make space for the crash log dumps */
	for (retain_logs = (max_crash_logs - 1); retain_logs >= 0; retain_logs--) {
		DM_PRINT("going to retain %d log(s) under backup dir (%s)\n", retain_logs,
			_backup_dir);

		if (siginfo->mlo_sig) {
			delete_extra_crash_files(_backup_dir, retain_logs, siginfo->dump_signature);
		} else {
			delete_extra_crash_files(_backup_dir, retain_logs, NULL);
		}

		if (retain_logs) {
			free_space = get_dir_space(_backup_dir, TRUE);
			if (log_size > free_space) {
				DM_PRINT("Disk space (%lu bytes) not enough for "
					"new log (%d bytes), retain one less log\n",
					free_space, log_size);
			} else {
				/* free disk space is large enough for the new log */
				break;
			}
		} /* if (retain_logs) */
	} /* for() loop */

backup:
	/* back up the logs to persistent store (e.g. the /data directory) */
	backup_logs(siginfo, _backup_dir, hc_sig_info);
} /* collect_logs_by_if */

static int
mlo_read_nvram(void)
{
	char *wl_mlo_config_str;
	char nvram_str[64];

	snprintf(nvram_str, sizeof(nvram_str), "wl_mlo_config");

	if (!(wl_mlo_config_str = nvram_safe_kget(nvram_str)) ||
		(wl_mlo_config_str[0] == '\0')) {
		wl_mlo_config_str = WL_MLO_DEFAULT;
	}

	if (sscanf(wl_mlo_config_str, "%d %d %d %d",
		&nvram_mlo[0], &nvram_mlo[1], &nvram_mlo[2], &nvram_mlo[3]) !=
		(PCIE_IPC_AP_UNIT_MAX))
	{
		printf("%s: ERROR wl_mlo_config_str[%s]", _mod_name, wl_mlo_config_str);
		return -1;
	}

	return 0;
} /* mlo_read_nvram */

/* For mlo, check if all the signals have been caught or not */
static bool
is_all_mlo_if(void)
{
	int unit, ret = TRUE;

	if (!dm_sig_status.wait_for_mlo) {
		return ret;
	}

	/*
	* Check all the corresponding MLO AP logs are collected.
	* Note : In case of MLO,
	* the number of participating radios can be found by checking nvram wl_mlo_config.
	* eg. wl_mlo_config value of "0 1 -1 -1" implies wl0 and wl1 are participating in MLO.
	* It is positional. First entry is always about wl0, second about wl1 and so on.
	* Value of '-1' implies that the interface is not in any MLO
	*/
	for (unit = 0; unit < PCIE_IPC_AP_UNIT_MAX; unit++) {
		DM_PRINT("nvram_mlo[%d] = %d, if_check[%d] = %d\n",
			unit, nvram_mlo[unit], unit, dm_sig_status.if_check[unit]);

		if ((nvram_mlo[unit] >= 0) && (dm_sig_status.if_check[unit] != 1)) {
			/*
			 * nic driver can't report crash if assert_type isn't set to 3 or higher.
			 * In the case, it is assumed that nic driver sent a signal.
			 * Only skip when assert_type is explicitly known (>= 0); a negative
			 * return means the iovar failed (driver busy in deliberate lockup),
			 * so we must wait rather than skipping the interface.
			 */
			if (dm_sig_status.if_drv_type[unit] == NIC) {
				int atype = get_assert_type(unit);

				if (atype >= 0 && atype < 3) {
					DM_PRINT("nic assert type isn't set - skip wl%d check\n",
						unit);
					dm_sig_status.if_check[unit] = 1;
					continue;
				}
			}

			ret = FALSE;
			break;
		}
	}

	return ret;
} /* is_all_mlo_if */

/* The below data format should be in sync with the driver */
/* Health Check report structure for Tx packet failure check */
typedef struct {
	char  octet[6];
} ether_addr1_t;

wl_dstall_hc_info_extended_t hc_info;

/** Utility function to convert module type to string */
char *stallmodule2str(char stall_module)
{
	switch (stall_module)
	{
		case WLC_DSTALL_MODULE_GLOBAL:
			return "WLC";
		case WLC_DSTALL_MODULE_BSSCFG:
			return "BSSCFG";
		case WLC_DSTALL_MODULE_SCB:
			return "SCB";
		default:
			return "NONE";
	}
}

/** Utility function to covert stall type to string */
char *stalltype2str(char stall_type)
{
	switch (stall_type)
	{
		case 1:
			return "ONCE"; /* Reference: WLC_DSTALL_ONCE(wlioctl.h) */
		case 2:
			return "PROLONG"; /* Reference: WLC_DSTALL_PROLONG(wlioctl.h) */
		default:
			return "StallTypeErr";
	}
}

/* The function takes action on the data stall signal+data.
 * For a 1 sec stall - take the needed logs and store in persistent memory.
 * For continuous N sec stall - Reset the module.
 */

static void
handle_hc_dstall(dm_sig_info_t *siginfo, int nic_wl, int ifidx, hc_sig_info_t *hc_sig_info,
	char *basepath)
{
	uint idx = 0, skip = 0;
	char eabuf[ETHER_ADDR_STR_LEN] = {0};
	wl_dstall_hc_log_extended_t *hc_log;
	char ifname[IFNAMSIZ] = {0};
	char cmd[CMD_LEN] = {0};
	char subcmd[CMD_LEN] = {0};
	char logfile[FILE_LEN] = {0};
	uint8 generic_logs_taken = 0;
	uint8 take_bss_logs = 0;
	char curr_ifname[IFNAMSIZ] = "randomifname";
	uint nitems;
	char stall_type;
	char *timestamp = NULL;

	if (siginfo) {
		timestamp = siginfo->timestamp;
	}

	nitems = hc_sig_info->n_dstall_reports;
	stall_type = (hc_sig_info->dstall_dir == WL_HC_DD_RX_STALL) ? 'R': 'T';

	/* A file to merge all logs */
	snprintf(logfile, sizeof(logfile), "/tmp/hc/if%d/dstall/%cxStall_dumps_%s.txt",
		ifidx, stall_type, timestamp);

	/* update confluence link, delimiter and type of log info to main file */
	snprintf(cmd, sizeof(cmd), "echo "CONFLUENCE_LINK_DSTALL " > %s",
		stall_type, HC_TEMP_FILE);

	do_command(cmd);

	merge_logs(NULL, logfile, HC_TEMP_FILE);

	for (idx = 0; (idx < nitems) && (!skip); idx++) {
		hc_log = &(hc_info.dstall_log_ext[idx]);
		strlcpy(ifname, (char *) hc_log->ifname, IFNAMSIZ);

		if (strncmp(curr_ifname, ifname, IFNAMSIZ - 1) != 0)
			take_bss_logs = 1;

		snprintf(eabuf, sizeof(eabuf), "%02x:%02x:%02x:%02x:%02x:%02x",
			(char)hc_log->ethaddr.octet[0]&0xff,
			(char)hc_log->ethaddr.octet[1]&0xff,
			(char)hc_log->ethaddr.octet[2]&0xff,
			(char)hc_log->ethaddr.octet[3]&0xff,
			(char)hc_log->ethaddr.octet[4]&0xff,
			(char)hc_log->ethaddr.octet[5]&0xff);

		/* update txstall log info to main file */
		snprintf(cmd, sizeof(cmd), "echo "DSTALL_HEADER" > %s",
			stall_type, stallmodule2str(hc_log->stall_module), eabuf,
			HC_TEMP_FILE);
		do_command(cmd);
		merge_logs(NULL, logfile, HC_TEMP_FILE);

		/* Capture generic logs */
		if (!generic_logs_taken) {
			capture_dstall_generic_logs(logfile, ifname);
			generic_logs_taken = 1;
		}

		DM_PRINT("%cX stall, mod:%s, stall_Type:%s, eth:%s\n", stall_type,
			stallmodule2str(hc_log->stall_module),
			stalltype2str(hc_log->stall_type), eabuf);

		if (hc_log->stall_type == WLC_DSTALL_ONCE) {
			switch (hc_log->stall_module) {
				case WLC_DSTALL_MODULE_GLOBAL:
					capture_dstall_wlc_logs(logfile, ifname, eabuf);
					break;
				case WLC_DSTALL_MODULE_BSSCFG:
					capture_dstall_bsscfg_logs(logfile, ifname, eabuf);
					break;
				case WLC_DSTALL_MODULE_SCB:
					capture_dstall_scb_logs(logfile, ifname, eabuf);
					if (take_bss_logs) {
						capture_dstall_scb_bsscfg_logs(logfile,
							ifname);
						strlcpy(curr_ifname, ifname, IFNAMSIZ);
						take_bss_logs = 0;
					}
					break;
				default:
					break;
			}
		}
	}

	/* capture console logs on stall detection */
	snprintf(cmd, sizeof(cmd), "dmesg | grep -e x_Stall > %s\n", HC_TEMP_FILE);
	snprintf(subcmd, sizeof(subcmd), "Console messages for Tx/Rx Stall");
	do_command(cmd);
	merge_logs(subcmd, logfile, HC_TEMP_FILE);

	/* Copy the data stall file in the final log folder(.tgz folder) */
	snprintf(cmd, sizeof(cmd), "cp %s %s/wl%u/", logfile, basepath, ifidx);
	do_command(cmd);

	/* Delete the data stall log file after copying to backup dir */
	snprintf(cmd, sizeof(cmd), "rm -f %s", logfile);
	do_command(cmd);

	return;
} /* handle_hc_dstall */

/* Read the report and full in the structure, assume little endian */
uint
read_hc_dstall_report(FILE *fp, uint *dstall_dir)
{
	int ch = 0, tmp_len = 0;
	uint nitems_read = 0, nitems_expected = 0;

	/*
	 * Read the type of hc report
	 * range from 0 to 10.
	 */
	ch = fgetc(fp);
	if (ch == EOF) {
		return nitems_read;
	}
	hc_info.type = (uint16) ch;

	ch = fgetc(fp);
	if (ch == EOF) {
		return nitems_read;
	}

	if ((hc_info.type <= WL_HC_DD_UNDEFINED) ||
		(hc_info.type >= WL_HC_DD_MAX)) {
		DM_PRINT("hc_info.type = %u isn't in range\n", hc_info.type);
		return nitems_read;
	}

	/*
	 * Read the length of hc data stall log
	 * the length is up to 155 * sizeof(wl_dstall_hc_log_extended_t).
	 */
	ch = fgetc(fp);
	if (ch == EOF) {
		return nitems_read;
	}
	tmp_len = ch;

	ch = fgetc(fp);
	if (ch == EOF) {
		return nitems_read;
	}

	/* endian conversion */
	tmp_len |= (ch << 0x8);

	/*
	 * length can't exceed 155 * sizeof(wl_dstall_hc_log_extended_t).
	 * 155 * sizeof() = 3270.
	 */
	if (!tmp_len ||
		(tmp_len > (WLC_DSTALL_MAX_REPORTS * sizeof(wl_dstall_hc_log_extended_t))) ||
		(tmp_len % sizeof(wl_dstall_hc_log_extended_t))) {

		DM_PRINT("check HC data stall len = %d\n", tmp_len);
		return nitems_read;
	}

	hc_info.length = (uint16) tmp_len;

	*dstall_dir = (uint) hc_info.type;

	nitems_expected = (uint) (hc_info.length / sizeof(wl_dstall_hc_log_extended_t));

	nitems_read = (uint) fread(&hc_info.dstall_log_ext[0], sizeof(wl_dstall_hc_log_extended_t),
		nitems_expected, fp);

	if (nitems_read != nitems_expected) {
		DM_PRINT("%s, Could only read %u items(size:%zu) out of %u\n", __FUNCTION__,
			nitems_read, sizeof(wl_dstall_hc_log_extended_t), nitems_expected);
	}

	return nitems_read;
} /* read_hc_dstall_report */

/* Filter only "hc_dstall_ts.txt" files */
static int
filter_hc_dstall_file(const struct dirent *dptr)
{
	if (dptr && strstr(dptr->d_name, DSTALL_LOG_PREFIX) &&
		strstr(dptr->d_name, ".txt")) {
		return TRUE;
	}
	return FALSE;
}

uint
fetch_hc_dstall_report(int ifidx, hc_sig_info_t *hc_sig_info)
{
	char filepath[PATH_LEN] = {0}, command[CMD_LEN] = {0};
	struct dirent **fnamelist = NULL;
	FILE *fp = NULL;
	int n = 0, i = 0;

	snprintf(filepath, sizeof(filepath), "/tmp/hc/if%u/dstall", ifidx);
	DM_PRINT("ls %s\n", filepath);

	snprintf(command, sizeof(command), "ls -l /tmp/hc/if%u/dstall", ifidx);
	do_command(command);

	/* Check if dstall datafile exists */
	n = scandir(filepath, &fnamelist, filter_hc_dstall_file, alphasort);
	if (n <= 0) {
		hc_sig_info->n_dstall_reports = 0;
		return FALSE;
	} else {
		/* Take the first(oldest file) for process */
		snprintf(filepath, sizeof(filepath), "/tmp/hc/if%u/dstall/%s",
			ifidx, fnamelist[0]->d_name);
		DM_PRINT("Data stall file in process: %s\n", filepath);

		for (i = 0; i < n; i++) {
			/* free each entry allocated by scandir() */
			free(fnamelist[i]);
		}

		free(fnamelist);
	}

	fp = fopen(filepath, "r");
	if (fp) {
		hc_sig_info->n_dstall_reports =
			read_hc_dstall_report(fp, &(hc_sig_info->dstall_dir));
		fclose(fp);
		snprintf(command, sizeof(command), "rm -f %s", filepath);
		do_command(command);

		if (hc_sig_info->n_dstall_reports > 0) {
			return TRUE;
		} else {
			return FALSE;
		}
	} else {
		DM_PRINT("File doesn't exist %s\n", filepath);
		hc_sig_info->n_dstall_reports = 0;
		return FALSE;
	}
} /* fetch_hc_dstall_report */

static void
check_recovery(dm_sig_info_t *sinfo, hc_sig_info_t *hc_sig_info)
{
	if (hc_sig_info && hc_sig_info->is_dstall) {
		sinfo->is_recovery = FALSE;
	}

	if (sinfo->mlo_sig) {
		dm_sig_status.wait_for_mlo = TRUE;
	}

	if (sinfo->is_recovery) {
		dm_sig_status.recovery_cnt++;
	}
}

static int
gen_tarball(void)
{
	dm_sig_info_t *siginfo = &(dm_sig_status.cur_sig);
	hc_sig_info_t hc_sig_info = {0};
	char filepath[PATH_LEN] = {0, };
	char timestamp[TIMESTAMP_LEN] = {0, };
	char ifname_string[IFNAME_LEN] = {0, };
	char command[CMD_LEN] = {0, };

	/*
	* signal type
	* NIC : SIGUSR1
	* DHD : SIGUSR2
	* MLO : SIGUSR3
	* health-check : SIGUSR4 (HEALTH_CHECK_SIG == SIGURG)
	*/

#if defined(UBUS_CAPT_WLAN)
	if (!ubus_capt_generated)
#endif /* UBUS_CAPT_WLAN */
	{
		/* underneath rm command is deliberately not performed under #UBUS_CAPT_WLAN */
		snprintf(command, sizeof(command), "rm -f /data/ubus_capture_blk_*.txt | true");
		do_command(command);
	}

	driver_type_str(siginfo);
	time_formatting(&siginfo->rawtime, timestamp);
	strlcpy(siginfo->timestamp, timestamp, TIMESTAMP_LEN);

	if (siginfo->signo == SIGUSR4) {
		DM_PRINT("HEALTH CHECK signal from "IFNAME_STR"!\n", siginfo->ifidx);
		hc_sig_info.hc_sig = 1;
	} else {
#ifdef DM_AUX_DRIVER_SUPPORT
		if (siginfo->signo == SIGAUX) {
			snprintf(ifname_string, IFNAME_LEN, AUX_IFNAME_STR,
				siginfo->ifidx);
		} else
#endif /* DM_AUX_DRIVER_SUPPORT */
		{
			snprintf(ifname_string, IFNAME_LEN, IFNAME_STR,
				siginfo->ifidx);
		}

		/* to prevent a signal that has something wrong from not being handled */
		snprintf(filepath, sizeof(filepath),
			DUMP_BASE_PATH "/%s/", ifname_string);

		extract_dump_signature(filepath, siginfo->dump_signature);

		if (strlen(siginfo->timestamp) &&
			strlen(siginfo->drv_type) &&
			strlen(siginfo->dump_signature)) {

			DM_PRINT("Detected firmware trap/assert from %s!\n",
				ifname_string);

		} else {
			DM_PRINT("Skip a wrong signal - "
				"signo %d, ifidx %d, timestamp %s, drv_type %s, dump sig %s\n",
				siginfo->signo, siginfo->ifidx, siginfo->timestamp,
				siginfo->drv_type, siginfo->dump_signature);

			return FALSE;
		}
	}

	if (siginfo->mlo_sig) {
		dm_sig_status.if_check[siginfo->ifidx] = 1;
	}

	if (siginfo->signo == SIGUSR4) {
		hc_sig_info.is_dstall = fetch_hc_dstall_report(siginfo->ifidx,
			&hc_sig_info);
		/* Take only debug dumps for data stall */
		if (hc_sig_info.is_dstall) {
			hc_sig_info.hc_log_only = 1;
		}
	}

	collect_logs_by_if(siginfo, &hc_sig_info);
	check_recovery(siginfo, &hc_sig_info);

	sync();

	return TRUE;
} /* gen_tarball */

static bool
is_fast_restart(void)
{
	char *val = (char *) nvram_get("fast_restart");

	if (val && atoi(val)) {
		return TRUE;
	}

	return FALSE;
}

static bool
is_watchdog_enabled(void)
{
	/* Full restart - reboot - default is watchdog=4000 */
	char *val = (char *) nvram_get("watchdog");

#if defined(CMWIFI)
	/*
	* default reboot system if watchdog nvram is not defined.
	* take action based on watchdog config value if it is available
	*/
	if ((!val) || atoi(val)) {
#else
	if (val && atoi(val)) {
#endif /* CMWIFI */
		DM_PRINT("Rebooting system watchdog=%d \n", val ? atoi(val) : 0);
		return TRUE;
	}
	return FALSE;
}

static bool
is_all_signals_done(void)
{
	int i;
	dm_sig_info_t temp;

	if (!dm_sig_status.overwrap) {
		if (dm_sig_status.tot_processed == dm_sig_status.tot_received) {
			DM_PRINT("All signals complete %d, %d\n",
				dm_sig_status.tot_received, dm_sig_status.tot_processed);
			return TRUE;
		} else {
			return FALSE;
		}
	} else {
		for (i = 0; i < DM_QUEUE_MAX; i++) {
			temp = dm_sig_status.sig_queue[i];
			if (temp.status != PROCESSED_DONE) {
				return FALSE;
			}
		}
	}

	DM_PRINT("All signals are done in queue %d, %d\n",
		dm_sig_status.tot_received, dm_sig_status.tot_processed);

	return TRUE;
} /* is_all_signals_done */

static bool
is_dump_exist(int ifidx)
{
	char path[PATH_LEN] = {0, };
	int ret = FALSE;
	snprintf(path, sizeof(path), DUMP_BASE_PATH "/" IFNAME_STR, ifidx);

	if (check_dump_dir(path)) {
		ret = TRUE;
	}

	DM_PRINT("Dump %s exist in %s\n", ret ? "" : "not", path);
	return ret;
}

static int
get_assert_type(int ifidx)
{
	char ifname[IFNAME_LEN] = {0, };
	int assert_type;

	snprintf(ifname, sizeof(ifname), IFNAME_STR, ifidx);
	if (wl_iovar_getint(ifname, "assert_type", &assert_type)) {
		DM_PRINT("no response for assert_type iovar from %s\n", ifname);
		return -1;
	}

	DM_PRINT(IFNAME_STR " assert_type : %d\n", ifidx, assert_type);
	return assert_type;
}

static void
check_missing_mlo_signals(void)
{
	int unit;
	siginfo_t sinfo;
	char ifname[IFNAME_LEN] = {0, };

	if (dm_sig_status.wait_for_mlo) {
		for (unit = 0; unit < PCIE_IPC_AP_UNIT_MAX; unit++) {
			if ((nvram_mlo[unit] >= 0) &&
				(dm_sig_status.if_check[unit] != 1)) {

				if (dm_sig_status.wait_for_mlo_retry > WAIT_FOR_MLO_RETRY) {
					dm_sig_status.if_check[unit] = 1;
					continue;
				}

				sinfo.si_int = (unit | SINT_DUMP_COMPLETION);

				/* if dumps are in /tmp/wlX */
				if (is_dump_exist(unit)) {
					DM_PRINT("retrigger tgz creation for wl%d, drv = %d\n",
						unit, dm_sig_status.if_drv_type[unit]);

					if (dm_sig_status.if_drv_type[unit] == DHD) {
						sig_handler(SIGUSR3, &sinfo, NULL);
					} else {
						sinfo.si_int |= SINT_NIC_MLO;
						sig_handler(SIGUSR1, &sinfo, NULL);
					}
				} else {
					DM_PRINT("force dbgdump collect for wl%d\n", unit);
					snprintf(ifname, sizeof(ifname), IFNAME_STR, unit);

					if (wl_iovar_setint(ifname, "dbgdump",
							DBGDUMP_SUBCMD_COLLECT)) {
						DM_PRINT("failed dbgdump collect %s\n",
								ifname);
						dm_sig_status.if_check[unit] = 1;
					}
				} /* if (is_dump_exist() */
			} /* if ((nvram_mlo[ */
		} /* for(unit */
	} /* if(dm_sig_status */
} /* check_missing_mlo_signals */

/* Called once every second */
static void
sig_handler_watchdog(void)
{
	char *val = NULL;

	/* No signal received */
	if (!dm_sig_status.tot_received) {
		return;
	}

#ifdef DM_NO_NVRAM_RESTART
	if (is_sig_inprogress) {
		val = nvram_get("debug_monitor_proc_status");
		if (!val ||
			!(val && (val[0] == '1' && val[1] == '\0'))) {
			nvram_set("debug_monitor_proc_status", "1");
		}
	}
#endif /* DM_NO_NVRAM_RESTART */

	/* All the signals have been processed, will do recovery */
	if (is_all_signals_done()) {
		/*
		* check mlo interfaces
		* don't trigger recovery
		* until all the signals from mlo interfaces are received.
		*/
		if (!is_all_mlo_if()) {
			if (dm_sig_status.wait_for_mlo_timeout > WAIT_FOR_MLO_TIMEOUT) {
				/* just trigger a tarball */
				check_missing_mlo_signals();
				dm_sig_status.wait_for_mlo_retry++;
			}
			dm_sig_status.wait_for_mlo_timeout++;
			return;
		}

		/* Clear dmesg */
		do_command("dmesg -c > /dev/null");

		sync();

		/*
		* in case traps happen multiple interface across multiple interfaces,
		* just reboot instead turning off/on each interface.
		*/
		if (is_sig_inprogress) {
			is_sig_inprogress = FALSE;
#ifdef DM_NO_NVRAM_RESTART
			nvram_unset("debug_monitor_proc_status");
#endif /* DM_NO_NVRAM_RESTART */
			/* To save the last dump signature */
			nvram_commit();
		}

		if ((dm_sig_status.recovery_cnt > 1) ||
			dm_sig_status.wait_for_mlo) {
			handle_recovery(0, 0, TRUE); /* performs a reboot */
		} else {
			dm_sig_info_t temp;
			bool is_reboot = FALSE;

			for (int i = 0; i < DM_QUEUE_MAX; i++) {
				temp = dm_sig_status.sig_queue[i];
				if (temp.signo == 0) {
					continue;		 /* empty entry */
				}

#ifdef DM_AUX_DRIVER_SUPPORT
				/*
				 * If 6711 aux driver crashes, reboot will be always triggered.
				 * It's because fast_restart doesn't support 6711 aux.
				 */
				if (temp.signo == SIGAUX) {
					is_reboot = TRUE;
				}
#endif /* DM_AUX_DRIVER_SUPPORT */
				if (temp.signo == SIGUSR1 && temp.no_fast_restart &&
				    is_fast_restart() && !is_reboot) {
					is_reboot = TRUE;
					DM_PRINT("No fast_restart on driver request\n");
				}

				if ((temp.status == PROCESSED_DONE) &&
					temp.is_recovery) {
					handle_recovery((temp.signo == SIGUSR1),
						temp.ifidx, is_reboot);
				}
			}
		} /* if (dm_sig_status.recovery_cnt > 1) */

		memset(&dm_sig_status, 0, sizeof(dm_sig_status));
	} else { /* !is_all_signals_done */
		int cidx;

		/* If cur_idx is exceeded, reset to 0 */
		if (dm_sig_status.cur_idx >= DM_QUEUE_MAX) {
			dm_sig_status.cur_idx = 0;
		}

		cidx = dm_sig_status.cur_idx;

		/* Reset timeout */
		dm_sig_status.wait_for_mlo_timeout = 0;
		dm_sig_status.wait_for_mlo_retry = 0;

		if (dm_sig_status.cur_sig.status == NOTYETPROCESS) {
			/* Wait for dump completion */
			if (!dm_sig_status.cur_sig.dump_cmpl) {
				if (dm_sig_status.cur_time_cnt < PENDING_CNT) {
					dm_sig_status.cur_time_cnt++;
					return;
				}
			} /* if (!dm_sig_status.sig_queue[cidx].dump_cmpl) */

			dm_sig_status.sig_queue[cidx].status = INPROGRESS;
			dm_sig_status.cur_sig.status = INPROGRESS;

			/*
			* if some items of the signal information have problems,
			* tgz file creation is unnecessary.
			*/

			if (gen_tarball()) {
				dm_sig_status.sig_queue[cidx].status = PROCESSED_DONE;
				dm_sig_status.cur_sig.status = PROCESSED_DONE;
				dm_sig_status.sig_queue[cidx].is_recovery =
					dm_sig_status.cur_sig.is_recovery;

				dm_sig_status.cur_time_cnt = 0;
				dm_sig_status.cur_idx++;

				/*
				 * To avoid coverity issue,
				 * if cur_idx reaches to the max, it is reset to 0.
				 * DM_QUEUE_MAX is 128 for internal builds,
				 * and it can't exceed this
				 * because the number of max wlan cards is 4.
				 */
				if (dm_sig_status.cur_idx >= DM_QUEUE_MAX) {
					dm_sig_status.cur_idx = 0;
				}

				dm_sig_status.cur_sig =
					dm_sig_status.sig_queue[dm_sig_status.cur_idx];

				dm_sig_status.tot_processed++;
			} else {
			/* if the signal is wrong, don't count it as received signal */
				dm_sig_status.sig_queue[cidx].status = NOTYETPROCESS;
				dm_sig_status.cur_sig.status = NOTYETPROCESS;
				dm_sig_status.cur_time_cnt = 0;
				dm_sig_status.tot_received--;
			}
		} /* if (!dm_sig_status.sig_queue[cidx].status) */
	} /* if (is_all_signals_done()) */
} /* sig_handler_watchdog */

#define STDOUT			1
#define DECIMAL_BASE		10
#define INT_TO_CHAR_OFF		48
#define STR_BUF_LEN		32

static void
sig_int_to_str(int num, char *str, int len)
{
	int i, digit = 1, cnt = 0, tmp;

	if (num == 0) {
		str[0] = '0';
		str[1] = '\0';
		return;
	}

	while (TRUE) {
		if ((num / digit) > 0) {
			cnt++;
		} else {
			break;
		}
		digit *= DECIMAL_BASE;
	}

	digit /= DECIMAL_BASE;

	for (i = 0; i < cnt; i++) {
		tmp = num / digit;
		str[i] = tmp + INT_TO_CHAR_OFF;
		num -= (tmp * digit);
		digit /= DECIMAL_BASE;
	}

	str[len - 1] = '\0';
	str[i] = '\0';
} /* sig_int_to_str */

static void
sig_str_print(char *msg)
{
	if (msg) {
		write(STDOUT, "debug_monitor: ", strlen("debug_monitor: "));
		write(STDOUT, msg, strlen(msg));
	}
}

static void
sig_int_print(char *msg, int num)
{
	char val[STR_BUF_LEN] = {0, };

	sig_str_print(msg);

	sig_int_to_str(num, val, STR_BUF_LEN);
	write(STDOUT, val, strlen(val));
	write(STDOUT, "\n", strlen("\n"));
}

static void
sig_ifname_print(char *msg, int signo, int ifidx)
{
	sig_str_print(msg);

#ifdef DM_AUX_DRIVER_SUPPORT
	if (signo == SIGAUX) {
		write(STDOUT, "aux", strlen("aux"));
	} else
#endif /* DM_AUX_DRIVER_SUPPORT */
	{
		write(STDOUT, "wl", strlen("wl"));
	}

	sig_int_print(NULL, ifidx);
}

/**
 * After a signal has been received from e.g. the WLAN driver, the signal has to be processed
 * sequentially, in an orderly fashion, rather than adhoc. This function makes a copy of the caller
 * supplied struct and adds it to a queue for later processing.
 * Please use sig_int_print or sig_str_print to print a debug message for signal safe.
 */
static void
sig_handler_queueing(dm_sig_info_t *siginfo)
{
	int i = 0;
	int signum = siginfo->signo;
	int sifidx = siginfo->ifidx;
	int ridx = (dm_sig_status.wr_idx >= DM_QUEUE_MAX) ? 0:
		dm_sig_status.wr_idx;
	bool dump_cmpl = siginfo->dump_cmpl;

	/* to check if the signal queue has a signal without the dump completion */
	for (; i < ridx; i++) {
		dm_sig_info_t sinfo = dm_sig_status.sig_queue[i];

		/*
		* sometimes each psm can send a signal
		* so we need to ignore the signal
		*/
		if ((signum != SIGUSR4) &&
			(signum == sinfo.signo) &&
			(sifidx == sinfo.ifidx) &&
			(dump_cmpl == sinfo.dump_cmpl)) {
			sig_ifname_print("ignore - received same signal from", signum, sifidx);
			return;
		}

		/* to check if the signal queue has a signal without the dump completion */
		if (dump_cmpl) {
			/*
			* signal number, interface index,
			* and then the signal status are checked
			*/
			if ((signum == sinfo.signo) &&
				(sifidx == sinfo.ifidx) &&
				(!sinfo.dump_cmpl)) {
				/*
				* the signal is being processed in progress
				* after the dump completion timeout
				* the current tarball generation can be corrupted.
				* so the signal process status needs to be checked
				*/
				if (sinfo.status == NOTYETPROCESS) {
					dm_sig_status.sig_queue[i] = *siginfo;

					if (dm_sig_status.cur_idx == i) {
						dm_sig_status.cur_sig = *siginfo;
					}

					sig_ifname_print("received dump cmpl from ", signum, sifidx);
					return;
				} else {
					/*
					* if the signal status is "in progress" or "done",
					* the dump signal completion signal can be skipped.
					*/
					return;
				} /* if (sinfo.status == NOTYETPROCESS) { */
			} /* if ((signum == sinfo.signo) &&  */
		} /* if(dump_cmpl */
	} /* for (; i < DM_QUEUE_MAX; i++) */

	/* the received signal doesn't exist in the signal queue */
	sig_ifname_print("queued signal from ", signum, sifidx);

	dm_sig_status.sig_queue[ridx] = *siginfo;

	if (ridx == dm_sig_status.cur_idx) {
		dm_sig_status.cur_sig = *siginfo;
	}

	/*
	* dm_sig_status.wr_idx is reached to the max
	* and then reset to 0.
	*/
	if (dm_sig_status.wr_idx >= DM_QUEUE_MAX) {
		dm_sig_status.wr_idx = 0;
		dm_sig_status.overwrap = 1;
	} else {
		dm_sig_status.wr_idx++;
	}

	/*
	* If dm_sig_status.overwrap is set, it means dm_sig_status.wr_idx
	* is reached to the max. To protect the current signal from overwrapping,
	* dm_sig_status.wr_idx is limited.
	*/
	if (dm_sig_status.overwrap &&
		(dm_sig_status.wr_idx >= dm_sig_status.cur_idx)) {
		dm_sig_status.wr_idx = dm_sig_status.cur_idx - 1;
	}

	dm_sig_status.tot_received++;
} /* sig_handler_queueing */

/**
 * This function is called back by Linux in case a signal is received. It is also called by other
 * functions in this file. It converts the signal information into a debug_monitor internal
 * structure and puts that structure on a queue, for later sequential processing.
 */
static void
sig_handler(int signo, siginfo_t *sinfo, void *ctx)
{
	/*
	 * Note :
	 * Please use async-signal-safe functions inside the function
	 * because they could cause race condition.
	 * e.g.) snprintf and DM_PRINT() macro aren't async-signal-safe function.
	 * To print debug messages,
	 * please use sig_int_print() or sig_str_print() for signal safe.
	 */
	int sint = sinfo->si_int;

	sig_str_print("Enter sig handler\n");

	dm_sig_info_t siginfo = {
		.signo = signo,
		.ifidx = (sint & SINT_IFIDX_MASK),
		.dump_cmpl = (sint & SINT_DUMP_COMPLETION) ? TRUE : FALSE,
		.is_recovery = TRUE,
		.no_fast_restart = (sint & SINT_NO_FAST_RESTART) ? TRUE: FALSE,
		.status = NOTYETPROCESS,
		.drv_type = {0, },
		.timestamp = {0, },
		.check_init = FALSE,
		.mlo_sig = FALSE
	};

	time(&siginfo.rawtime);

	if (!is_sig_inprogress) {
		is_sig_inprogress = TRUE;
#if defined(UBUS_CAPT_WLAN)
		ubus_capt_generated = FALSE;
#endif /* UBUS_CAPT_WLAN */
	}

	if (signo == SIGUSR3 || (signo == SIGUSR1 && (sint & SINT_NIC_MLO))) {
		siginfo.mlo_sig = TRUE;
	}

	sig_int_print("received signo : ", siginfo.signo);
	sig_ifname_print("sent from : ", siginfo.signo, siginfo.ifidx);

	sig_handler_queueing(&siginfo);

	sig_int_print("total received sig = ", dm_sig_status.tot_received);
	sig_str_print("Exit sig handler\n");
} /* sig_handler */

static void
dm_term_init(void)
{
#ifdef DM_NO_NVRAM_RESTART
	char *val = (char *) nvram_get("debug_monitor_proc_status");

	if (val && atoi(val)) {
		nvram_unset("debug_monitor_proc_status");
		nvram_commit();
	}
#endif /* DM_NO_NVRAM_RESTART */
}

static void
driver_type_str(dm_sig_info_t *siginfo)
{
	switch (siginfo->signo) {
	/* NIC */
		case SIGUSR1:
		if (siginfo->mlo_sig) {
			strlcpy(siginfo->drv_type, "MLO_NIC", DRIVER_NAME_LEN);
		} else {
			strlcpy(siginfo->drv_type, "NIC", DRIVER_NAME_LEN);
		}
		break;
	/* DHD */
		case SIGUSR2:
			strlcpy(siginfo->drv_type, "DHD", DRIVER_NAME_LEN);
		break;
	/* MLO */
		case SIGUSR3:
			strlcpy(siginfo->drv_type, "MLO_DHD", DRIVER_NAME_LEN);
		break;
	/* Health-check (HC) */
		case SIGUSR4:
			strlcpy(siginfo->drv_type, "HC", DRIVER_NAME_LEN);
		break;
#ifdef DM_AUX_DRIVER_SUPPORT
	/* AUX driver */
		case SIGAUX:
			strlcpy(siginfo->drv_type, "AUX", DRIVER_NAME_LEN);
		break;
#endif /* DM_AUX_DRIVER_SUPPORT */
	/* default is N/A */
		default:
			strlcpy(siginfo->drv_type, "NA", DRIVER_NAME_LEN);
		break;
	}
} /* driver_type_str */

static int
check_dump_dir(char *path)
{
	int fcnt = 0;
	struct dirent *entry = NULL;
	DIR *dir = NULL;

	dir = opendir(path);
	if (dir) {
		while ((entry = readdir(dir)) != NULL) {
			if (strstr(entry->d_name, "dump_")) {
				fcnt++;
			}
		}
		closedir(dir);
	}
	return fcnt;
}

#ifdef CHECK_DUMPS_WHEN_INIT
static void
free_size_check(char *fname)
{
	int retain_logs, log_size = 0;
	unsigned long free_space = 0;
	struct stat file_stat;

	if (stat(fname, &file_stat)) {
		DM_PRINT("open log file %s fail, %s\n", fname, strerror(errno));
	} else {
		log_size = file_stat.st_size;
	}

	for (retain_logs = (max_crash_logs - 1); retain_logs >= 0; retain_logs--) {
		DM_PRINT("going to retain %d log(s) under backup dir (%s)\n",
			retain_logs, _backup_dir);
		delete_extra_crash_files(_backup_dir, retain_logs, NULL);

		if (retain_logs) {
			free_space = get_dir_space(_backup_dir, TRUE);
			if (log_size > free_space) {
				DM_PRINT("Disk space (%lu) not enough for new log (%d), "
					"retain one less log\n", free_space, log_size);
			} else {
			/* free disk space is large enough for the new log */
				break;
			}
		}
	}
} /* free_size_check */

static int
file_size_check(char *file)
{
	struct stat file_stat;
	int ret = 0;

	if ((stat(file, &file_stat) == 0) && file_stat.st_size) {
		DM_PRINT("%s, file size %lld bytes\n", file, (long long)file_stat.st_size);
		ret = file_stat.st_size;
	}
	return ret;
}

static void
check_crash_logs(void)
{
	int i;
	char command[CMD_LEN] = {0, };
	char ifpath[PATH_LEN] = {0, };
	char fname[FILE_LEN] = {0, };
	char timestamp[TIMESTAMP_LEN] = {0, };
	struct dirent *entry = NULL;
	DIR* dir = NULL;

	dm_sig_info_t siginfo = {
		.signo = -1,
		.ifidx = -1,
		.dump_cmpl = 1,
		.check_init = TRUE,
		.timestamp = {0, }
	};

	if (!_backup_dir) {
		return;
	}

	dir = opendir(LOG_BASE_PATH);
	if (dir) {
		while ((entry = readdir(dir)) != NULL) {
			/* If a file with the prefix, "debug-",in /tmp/crash_logs exists */
			if (strstr(entry->d_name, CRASH_LOG_PREFIX)) {
				/* If the file has a tgz file */
				if (strstr(entry->d_name, ".tgz")) {
					snprintf(ifpath, sizeof(ifpath), LOG_BASE_PATH"/%s",
						entry->d_name);

					/* Check the file size */
					if (file_size_check(ifpath)) {
						DM_PRINT("%s in %s directory, move into %s\n",
							entry->d_name, LOG_BASE_PATH, _backup_dir);

						/* Check current storage free size */
						free_size_check(ifpath);

						/* Move the tgz file to the backup dir */
						snprintf(command, sizeof(command),
							"mv "LOG_BASE_PATH"/%s %s",
							entry->d_name, _backup_dir);
						do_command(command);
					}
				}	/* strstr(entry->d_name, ".tgz") */
				else if (strstr(entry->d_name, ".tar")) {
					snprintf(ifpath, sizeof(ifpath), LOG_BASE_PATH "/%s",
						entry->d_name);

					if (file_size_check(ifpath)) {
						DM_PRINT("%s in %s directory, create a tgz\n",
							entry->d_name, LOG_BASE_PATH);
						/*
						* 4 is the length of ".tar"
						* so only debug-time_wlX will be copied
						*/
						memcpy(fname, entry->d_name,
							strlen(entry->d_name) - 4);

						/* the tar fill is converted to a tgz file */
						snprintf(command, sizeof(command),
							"gzip -c " LOG_BASE_PATH "/%s > "
							LOG_BASE_PATH "/%s.tgz", entry->d_name,
							fname);
						do_command(command);

						snprintf(ifpath, sizeof(ifpath),
							LOG_BASE_PATH "/%s.tgz", fname);

						if (file_size_check(ifpath)) {
							DM_PRINT("%s move into %s\n",
								ifpath, _backup_dir);
							free_size_check(ifpath);
							snprintf(command, sizeof(command),
								"mv %s %s", ifpath,
								_backup_dir);
							do_command(command);
						}
					} /* if (file_size_check()) */
				} /* strstr(entry->d_name, ".tar") */
			}
		} /* while */

		/* delete files in /tmp/crash_logs */
		snprintf(command, sizeof(command), "rm -rf " LOG_BASE_PATH);
		do_command(command);
		closedir(dir);
		dir = NULL;
		sync();
	} /* if (dir) */

	/* check if dumps are in /tmp/wlX */
	for (i = 0; i < MAX_WL_IFS; i++) {
		snprintf(ifpath, sizeof(ifpath), DUMP_BASE_PATH "/" IFNAME_STR, i);

		if (check_dump_dir(ifpath) > 0) {

			extract_dump_signature(ifpath, siginfo.dump_signature);
			if (strlen(siginfo.dump_signature) > 0) {

				DM_PRINT("Detected dumps in %s during init\n", ifpath);

				siginfo.ifidx = i;

				time_formatting(NULL, timestamp);

				strlcpy(siginfo.timestamp, timestamp, TIMESTAMP_LEN);

				collect_logs_by_if(&siginfo, NULL);

				sync();
			}
		} /* if (check_dump_dir()) */
	} /* for () */
} /* check_crash_logs */
#endif /* CHECK_DUMPS_WHEN_INIT */

static int
create_symlink(void)
{
	int ret = BCME_OK, unit = 0;
	char to[PATH_LEN] = {0, };
	char from[PATH_LEN] = {0, };

#ifdef DM_AUX_DRIVER_SUPPORT
	/* For aux driver */
	snprintf(to, sizeof(to), DUMP_BASE_PATH "/" AUX_IFNAME_STR, unit);
	snprintf(from, sizeof(from), DUMP_BASE_MISC_PATH "/" AUX_IFNAME_STR, unit);

	if ((symlink(from, to) < 0) && errno != EEXIST) {
		DM_PRINT("Failed to create sym link - err : %s\n", strerror(errno));
		ret = BCME_ERROR;
	}
#endif /* DM_AUX_DRIVER_SUPPORT */

	for (unit = 0; unit < MAX_WL_IFS; unit++) {
		snprintf(to, sizeof(to), DUMP_BASE_PATH "/" IFNAME_STR, unit);

		snprintf(from, sizeof(from), DUMP_BASE_MISC_PATH "/" IFNAME_STR, unit);

		if ((symlink(from, to) < 0) && errno != EEXIST) {
			DM_PRINT("Failed to create sym link - err : %s\n", strerror(errno));
			ret = BCME_ERROR;
		}
	}
	return ret;
}

static int
create_log_hc_dir(char *_backup_dir)
{
	char filepath[PATH_LEN] = {0, };
	int ret = BCME_OK;

	/* Create a healthcheck folder at the persistent folder */
	snprintf(filepath, sizeof(filepath), "%s/%s", _backup_dir, LOG_HC_FOLDER);

	if ((mkdir(filepath, 0777) < 0) && errno != EEXIST) {
		DM_PRINT("Unable to create health check log dir %s, err '%s'\n",
			filepath, strerror(errno));
		ret = BCME_ERROR;
	}
	return ret;
}

static int
create_log_tmp_dirs(void)
{
	char tmp_path[PATH_LEN] = {0, };
	char misc_path[PATH_LEN] = {0, };
	int ret = BCME_OK, unit;

	DM_PRINT("create log dirs in /tmp\n");
	/* Create a healthcheck parent folder */
	snprintf(tmp_path, sizeof(tmp_path), DUMP_BASE_PATH "/hc");
	ret = create_dir(tmp_path);

	if (ret) {
		goto exit;
	}

#ifdef DM_AUX_DRIVER_SUPPORT
	snprintf(tmp_path, sizeof(tmp_path), DUMP_BASE_PATH "/aux0");
	ret = create_dir(tmp_path);

	if (ret) {
		goto exit;
	}
#endif /* DM_AUX_DRIVER_SUPPORT */

	/* Create interface specific folders */
	for (unit = 0; unit < MAX_WL_IFS; unit++) {
		DM_PRINT("log dirs for wl%d\n", unit);
		snprintf(tmp_path, sizeof(tmp_path), DUMP_BASE_PATH "/hc/if%d", unit);
		ret = create_dir(tmp_path);

		snprintf(tmp_path, sizeof(tmp_path),  DUMP_BASE_PATH "/hc/if%d/dstall", unit);
		ret = create_dir(tmp_path);

		if (ret) {
			goto exit;
		}

		snprintf(tmp_path, sizeof(tmp_path), DUMP_BASE_PATH "/" IFNAME_STR, unit);

		if (is_driver_dump_path_to_misc()) {
			snprintf(misc_path, sizeof(misc_path),
				DUMP_BASE_MISC_PATH "/" IFNAME_STR, unit);

			ret = create_dir(misc_path);
			if (ret) {
				ret = create_dir(tmp_path);
			}
		} else {
			ret = create_dir(tmp_path);
		} /* if (is_driver_dump_path_to_misc()) */

		if (ret) {
			goto exit;
		}
	} /* for loop */

exit:
	return ret;
} /* create_log_tmp_dirs */

static int
create_dir(char *pdir)
{
	int ret = BCME_OK;

	if ((mkdir(pdir, 0777) < 0) && errno != EEXIST) {
		DM_PRINT("Unable to create log directory %s, err '%s'\n",
			pdir, strerror(errno));
		ret = BCME_ERROR;
	}
	return ret;
}

static void
remove_dirs(void)
{
	char path[PATH_LEN] = {0, };
	char cmd[CMD_LEN] = {0, };
	int i;

	snprintf(path, sizeof(path), "%s", LOG_BASE_PATH);

	if (!access(path, F_OK)) {
		snprintf(cmd, sizeof(cmd), "rm -rf %s", LOG_BASE_PATH);
	}

	for (i = 0; i < MAX_WL_IFS; i++) {
		snprintf(path, sizeof(path), DUMP_BASE_PATH "/" IFNAME_STR, i);
		if (!access(path, F_OK)) {
			snprintf(cmd, sizeof(cmd), "rm -rf %s", path);
			do_command(cmd);
		}
	} /* for loop */

#ifdef DM_AUX_DRIVER_SUPPORT
	snprintf(path, sizeof(path), DUMP_BASE_PATH "/aux0");
	if (!access(path, F_OK)) {
		snprintf(cmd, sizeof(cmd), "rm -rf %s", path);
		do_command(cmd);
	}
#endif /* DM_AUX_DRIVER_SUPPORT */
} /* remove_dirs */

static bool
is_driver_dump_path_to_misc(void)
{
	char *misc_var = (char *) nvram_get("crash_log_backup_mtd");
	char *dump_var = (char *) nvram_get("crash_dump_to_misc_backup_to_data");

	if (misc_var && !strncmp(misc_var, "misc", sizeof("misc")) &&
		is_misc_partition_mounted() &&
		dump_var && (atoi(dump_var) > 0)) {

		return TRUE;
	}
	return FALSE;
}

static bool
is_misc_partition_mounted(void)
{
	char *var = (char *)nvram_get("crash_log_backup_mtd");
	char buf[DM_BUF_SZ_256] = {0, };
	FILE *fp = NULL;
	int ret = FALSE;

	if (var && !strncmp(var, "misc", sizeof("misc"))) {
		fp = fopen("/proc/mounts", "r");

		if (!fp) {
			return ret;
		}

		while (!feof(fp)) {
			/* If NULL is returned, it means an error. */
			if (!fgets(buf, DM_BUF_SZ_256, fp)) {
				break;
			}

			if ((strlen(buf) > 0) && (buf[0] == '/')) {
				if (!strncmp("/mnt/misc", buf, DM_BUF_SZ_256 - 1)) {
					ret = TRUE;
					break;
				}
			} /* if (strlen( ... */
		} /* while loop */

		fclose(fp);
	} /* if (var && .... */
	return ret;
} /* is_misc_partition_mounted */

static void
print_storage_size(void)
{
	unsigned long backupdir_size_bytes = 0;
	unsigned long backupdir_size_mbytes = 0;
	/* This is allocated bytes to the misc partition */
	unsigned long partition_size = 0;
	char buf[DM_BUF_SZ_256] = {0, };
	FILE *fp = NULL;

	if (is_misc_partition_mounted()) {
		/* misc partition vol num is 12 */
		fp = fopen("/sys/class/ubi/ubi0_12/data_bytes", "r");

		if (!fp) {
			return;
		}

		if (fgets(buf, DM_BUF_SZ_256, fp)) {
			partition_size = atol(buf);
			/* Kbytes */
			partition_size /= 1024;
			/* Mbytes */
			partition_size /= 1024;

			DM_PRINT("Allocated misc partition size = %s bytes, %lu Mb\n",
				buf, partition_size);
		}
		fclose(fp);
	}

	/* backup dir total size */
	backupdir_size_bytes = get_dir_space(_backup_dir, FALSE);
	/* Kbytes */
	backupdir_size_mbytes = backupdir_size_bytes/1024;
	/* Mbytes */
	backupdir_size_mbytes /= 1024;

	DM_PRINT("dir %s total size %lu bytes(%lu Mbytes)\n",
		_backup_dir, backupdir_size_bytes, backupdir_size_mbytes);

	/* backup dir free size */
	backupdir_size_bytes = get_dir_space(_backup_dir, TRUE);
	/* Kbytes */
	backupdir_size_mbytes = backupdir_size_bytes/1024;
	/* Mbytes */
	backupdir_size_mbytes /= 1024;

	DM_PRINT("dir %s free size %lu bytes(%lu Mbytes)\n",
		_backup_dir, backupdir_size_bytes, backupdir_size_mbytes);
} /* print_storage_size */

/*
* crash_dump_to_misc_backup_to data is intended
* for drivers only to create dumps in directories on the misc partition.
*/
static void
check_backup_path(void)
{
	if (is_driver_dump_path_to_misc()) {
		/* BACKUP_BASE_PATH is /data */
		_backup_dir = BACKUP_BASE_PATH;

		DM_PRINT("Backup dir %s, dump dir %s\n", _backup_dir, DUMP_BASE_MISC_PATH);
	}
}

static bool
is_mlo_configured(void)
{
	int i;

	for (i = 0; i < PCIE_IPC_AP_UNIT_MAX; i++) {
		if (nvram_mlo[i] >= 0) {
			return TRUE;
		}
	}
	return FALSE;
}

static void
check_max_crash_logs(void)
{
	char *maxnum_var = (char *) nvram_get("crash_log_backup_max_num");
	int max_val = 0;

	if (maxnum_var) {
		max_val = atoi(maxnum_var);

	/*
	* "/data" directory is a common directory that all applications can access.
	* It normally has about 20Mbytes, and one tgz file is about 3~4Mbytes.
	* If the directory is filled with tgz files, applications can't work.
	* To avoid it, the max num is needed to set 3 by default.
	*/
		if (max_val <= 0) {
			goto exit;
		}

		max_crash_logs = max_val;
	}

	/*
	* "/data" directory is a common directory that all applications can access.
	* It normally has about 20Mbytes, and one tgz file is about 3~4Mbytes.
	* If the directory is filled with tgz files, applications can't work.
	* To avoid it, the max num is needed to set 3 by default.
	*/

	if (!strncmp(_backup_dir, BACKUP_BASE_PATH, sizeof(BACKUP_BASE_PATH))) {
		max_crash_logs = DEFAULT_CRASH_LOGS_LIMIT;
		goto exit;
	}

	/*
	* If the backup_dir isn't "/data" directory and
	* the mlo nvram configuration, wl_mlo_config, is set,
	* the number can be set to >=6.
	*/
	if (is_mlo_configured() &&
		(max_crash_logs < DEFAULT_CRASH_LOGS_MLO_LIMIT)) {
		max_crash_logs = DEFAULT_CRASH_LOGS_MLO_LIMIT;
	}

	/* if a ramdisk is mounted */
	if (is_ramfs_mounted()) {
		if ((get_dir_space(_backup_dir, TRUE) >= LIMIT_RAM_DISK_SIZE) &&
			(max_crash_logs > CRASH_LOGS_RAMFS_MAX_LIMIT)) {

			max_crash_logs = CRASH_LOGS_RAMFS_MAX_LIMIT;
		}
	}

exit:
	DM_PRINT("Up to %d files will be stored in %s\n", max_crash_logs, _backup_dir);

	/* print storage size /data dir or misc partition */
	print_storage_size();
} /* check_max_crash_logs */

static bool
is_ramfs_mounted(void)
{
	char *var = (char *) nvram_get("crash_log_backup_mtd");

	if (var && !strncmp(var, "ram", sizeof("ram")) &&
		is_ramfs(_backup_dir)) {
		return TRUE;
	}
	return FALSE;
}

static bool
is_misc_size_enough(void)
{
	unsigned long size_bytes = 0;
	char buf[DM_BUF_SZ_256] = {0, };
	FILE *fp = NULL;
	bool ret = TRUE;

	if (is_misc_partition_mounted()) {
		/* misc partition vol num is 12 */
		fp = fopen("/sys/class/ubi/ubi0_12/data_bytes", "r");

		if (!fp) {
			return ret;
		}

		if (fgets(buf, DM_BUF_SZ_256, fp)) {
			size_bytes = atol(buf);

			if ((max_crash_logs * ONE_TGZ_SIZE) > size_bytes) {
				ret = FALSE;
			}

		} /* if (ret > 0) */
		fclose(fp);
	}
	return ret;
}

static void
check_auto_mount_ramdisk(void)
{
	char cmd[CMD_LEN] = {0, };

	/* ram disk is already mounted */
	if (is_ramfs_mounted()) {
		return;
	}

	/*
	* misc partition is mounted but
	* no enough space to save files.
	*/

	if (!is_misc_size_enough()) {

		DM_PRINT("Try to mount ramdisk\n");

		/* set nvram to "ram" */
		nvram_set("crash_log_backup_mtd", "ram");
		nvram_commit();

		/* unmount misc */
		snprintf(cmd, sizeof(cmd),
			"hnddm.sh \"\" \"\" %s %s 2> /dev/null",
			"misc", "/mnt/misc/crash_logs");
		do_command(cmd);

		/* remove all things in /mnt/misc */
		snprintf(cmd, sizeof(cmd), "rm -rf /mnt/misc");
		do_command(cmd);

		/* mount a ramdisk */
		snprintf(cmd, sizeof(cmd),
			"hnddm.sh %s %s 2> /dev/null",
			"ram", "/mnt/misc/crash_logs");
		do_command(cmd);
	}
} /* check_auto_mount_ramdisk */

static bool
is_existing_wlan_if(int ifidx)
{
	char *lan_ifnames = (char *) nvram_get("lan_ifnames");
	char ifname[IFNAME_LEN] = {0, };

	if (!lan_ifnames) {
		return FALSE;
	}

	snprintf(ifname, sizeof(ifname), IFNAME_STR, ifidx);
	if (strstr(lan_ifnames, ifname)) {
		return TRUE;
	}
	return FALSE;
}

static void
check_driver_type(int ifidx)
{
	char buf[512] = {0, };
	char path[PATH_LEN] = {0, };
	int len = 0;
	bool is_nic = TRUE;

	snprintf(path, sizeof(path), "/sys/class/net/wl%d/device/driver/module", ifidx);
	/*
	 * if successful, readlink() returns the number of bytes in the symbolic link.
	 * But if not, it returns negative value.
	 */
	len = readlink(path, buf, sizeof(buf));
	if (len > 0) {
		/* readlink() doesn't ensure null termination. */
		if (len >= sizeof(buf)) {
			buf[sizeof(buf) - 1] = '\0';
		} else {
			buf[len] = '\0';
		}

		if (strstr(buf, "dhd")) {
			is_nic = FALSE;
		}
	}

	dm_sig_status.if_drv_type[ifidx] = is_nic ? NIC : DHD;
}

static void
check_driver_type_all(void)
{
	int ifidx;

	for (ifidx = 0; ifidx < MAX_WL_IFS; ifidx++) {
		if (is_existing_wlan_if(ifidx)) {
			check_driver_type(ifidx);
		}
	}
}

void
usage(char *progname)
{
	DM_PRINT("Usage: %s <backup directory>\n", progname);
}
#endif /* __CONFIG_DHDAP__ */

static int
dm_is_process_active(char * pid)
{
	char proc_path[DM_BUF_SZ_512] = {0};
	DIR *dir;

	snprintf(proc_path, sizeof(proc_path), "/proc/%s", pid);

	if ((dir = opendir(proc_path)) == NULL) {
		fprintf(stderr, "%s error opening %s\n", __FUNCTION__, proc_path);
		return FALSE;
	}

	closedir(dir);
	return TRUE;
}

/* trim trailing space like characters */
static void
dm_trim(char *str, size_t sz)
{
	size_t len = 0;
	int i;

	if (!str || !str[0]) {
		return;
	}

	len = strnlen(str, sz);

	for (i = len - 1; i > 0 && isspace(str[i]); i--) {
		str[i] = '\0';
	}
}

static int
dm_read_pid_info_file(char *path, char *dep_cmd, size_t dep_cmd_sz,
	char *process_cmd, size_t process_cmd_sz)
{
	FILE *fp;

	if ((fp = fopen(path, "r")) == 0) {
		return BCME_ERROR;
	}

	fgets(dep_cmd, dep_cmd_sz, fp);
	dm_trim(dep_cmd, dep_cmd_sz);

	fgets(process_cmd, process_cmd_sz, fp);
	dm_trim(process_cmd, process_cmd_sz);

	fclose(fp);

	return BCME_OK;
}

static int
dm_handle_process(char *pid, unsigned int depth)
{
	char process_dm_path[DM_BUF_SZ_512];
	char dep_cmd[DM_BUF_SZ_256] = {0};
	char process_cmd[DM_BUF_SZ_256] = {0};
	char dep_pid[DM_BUF_SZ_256] = {0};

	if (depth > DM_DEPENDENCY_DEPTH_MAX) {
		return BCME_ERROR;
	}

	if (dm_is_process_active(pid)) {
		/*
		 * TODO: Could check timestamp if agreed to touch DM_DIR
		 * at specific intervals
		 * if process is active; nothing to do
		 */
		return FALSE;
	}

	fprintf(stderr, "%s process id %s does not exist will restart\n",
		__FUNCTION__, pid);

	snprintf(process_dm_path, sizeof(process_dm_path), "%s/%s", DM_DIR, pid);

	/* if process is not active */
	if (dm_read_pid_info_file(process_dm_path, dep_cmd, sizeof(dep_cmd),
		process_cmd, sizeof(process_cmd)) != 0) {
		return FALSE;
	}

	/* if dependency is mentioned ... */
	if (dep_cmd[0] && dep_cmd[0] != '\r' && dep_cmd[0] != '\n') {
		/* ... find the pid of the dep_cmd */
		if (dm_get_pid_of_cmd(dep_cmd, dep_pid, sizeof(dep_pid))) {
			/* ... and handle the dep_cmd process first */
			dm_handle_process(dep_pid, depth + 1);
		}
	}

	/* remove entry of process in DM_DIR */
	if (remove(process_dm_path) != 0) {
		fprintf(stderr, "%s: Couldnt remove %s\n", __FUNCTION__, process_dm_path);
	}

	/* restart using process_cmd */
	fprintf(stderr, "%s Restarting process %s\n", __FUNCTION__, process_cmd);
	system(process_cmd);

	return TRUE;
} /* dm_handle_process */

static unsigned char
dm_match_cmd(char *pid, char *process_cmd_needle)
{
	char process_dm_path[DM_BUF_SZ_512] = {0};
	char dep_cmd[DM_BUF_SZ_256] = {0};
	char process_cmd[DM_BUF_SZ_256] = {0};

	snprintf(process_dm_path, sizeof(process_dm_path), "%s/%s", DM_DIR, pid);

	dm_read_pid_info_file(process_dm_path, dep_cmd, sizeof(dep_cmd),
		process_cmd, sizeof(process_cmd));

	if (strncmp(process_cmd, process_cmd_needle, sizeof(process_cmd)) == 0) {
		return TRUE;
	}

	return FALSE;
}

static unsigned char
dm_get_pid_of_cmd(char *dep_cmd, char *dep_pid, size_t dep_pid_sz)
{
	DIR *dir;
	struct dirent *de;

	if ((dir = opendir(DM_DIR)) == NULL) {
		fprintf(stderr, "%s error opening %s\n", __FUNCTION__, DM_DIR);
		return FALSE;
	}

	while ((de = readdir(dir)) != NULL) {
	/* walk through entries in DM_DIR and find respective pid */
		if (de->d_name[0] == '.')
			continue;
		if (dm_match_cmd(de->d_name, dep_cmd)) {
			strlcpy(dep_pid, de->d_name, dep_pid_sz);
			closedir(dir);
			return TRUE;
		}
	}

	closedir(dir);
	return FALSE;
}

static void
dm_watchdog(void)
{
	DIR *dir;
	struct dirent *de;

	if ((dir = opendir(DM_DIR)) == NULL) {
		fprintf(stderr, "%s error opening %s\n", __FUNCTION__, DM_DIR);
		return;
	}

	while ((de = readdir(dir)) != NULL) {
	/* walk through entries in DM_DIR and call dm_handle_process on each */
		if (de->d_name[0] == '.') {
			continue;
		}
		dm_handle_process(de->d_name, 0);
	}
	closedir(dir);
}

struct mtd_info {
	char devname[5];
	char mtdname[25];
	size_t size;
};

static int
get_mtd_info(struct mtd_info *mi)
{
	char syspath[50];
	FILE *fh;
	size_t n;
	char *line;
	ssize_t ret;

	snprintf(syspath, sizeof(syspath), "/sys/class/mtd/%s/name", mi->devname);
	fh = fopen(syspath, "r");
	if (!fh) {
		DM_PRINT("could not open MTD 'name' file\n");
		return -1;
	}
	line = mi->mtdname;
	n = sizeof(mi->mtdname);
	ret = getline(&line, &n, fh);
	fclose(fh);
	if (ret < 0) {
		return -1;
	}
	mi->mtdname[strnlen(mi->mtdname, sizeof(mi->mtdname)) - 1] = '\0';

	snprintf(syspath, sizeof(syspath), "/sys/class/mtd/%s/size", mi->devname);
	fh = fopen(syspath, "r");
	if (!fh) {
		return -1;
	}
	line = NULL;
	ret = getline(&line, &n, fh);
	if (ret > 0) {
		mi->size = strtol(line, NULL, 10);
	}
	free(line);
	fclose(fh);
	return ret < 0 ? -1 : 0;
} /* get_mtd_info */

static int mtd_erase(struct mtd_info *mi)
{
	struct erase_info_user ei = {
		.start = 0,
		.length = mi->size,
	};
	char path[20];
	int fd, ret;

	snprintf(path, sizeof(path), "/dev/%s", mi->devname);
	fd = open(path, O_RDWR | O_NONBLOCK);
	if (fd < 0)
		return -1;

	ret = ioctl(fd, MEMERASE, &ei);
	close(fd);
	if (ret < 0)
		DM_PRINT("failed to erase %s: %s\n", mi->devname, strerror(errno));
	else
		DM_PRINT("%s (%s) completely wiped\n", mi->devname, mi->mtdname);
	return ret;
}

static int
save_mtd_raw(FILE *fh, struct mtd_info *mi, uint16 signature)
{
	FILE *mtd_dump = NULL;
	void *mtd_data;
	char dump_name[80];
	char cmd[80];
	size_t sz;

	snprintf(cmd, sizeof(cmd), "rm -f %s/* 2>/dev/null", LOG_MTD_PATH);
	do_command(cmd);

	mtd_data = calloc(1024, 1024);
	if (!mtd_data) {
		goto fail;
	}
	if (fseek(fh, 0, SEEK_SET) < 0) {
		goto fail;
	}
	snprintf(dump_name, sizeof(dump_name), LOG_MTD_PATH"/dump_mtd_raw_%04x.bin",
		signature);
	mtd_dump = fopen(dump_name, "wb");
	if (!mtd_dump) {
		goto fail;
	}

	while (!feof(fh)) {
		sz = fread(mtd_data, 1024, 1024, fh);
		if (sz > 0) {
			fwrite(mtd_data, 1024, sz, mtd_dump);
		}
		if (ferror(fh) || ferror(mtd_dump))
			goto fail;
	}

	DM_PRINT("raw MTD content stored in %s\n", LOG_MTD_PATH);
	fclose(mtd_dump);
	free(mtd_data);
	return 0;

fail:
	DM_PRINT("failed to save raw MTD content\n");
	free(mtd_data);
	if (mtd_dump)
		fclose(mtd_dump);
	return -1;
} /* save_mtd_raw */

static void
check_mtd_tinykcore(void)
{
	dm_sig_info_t siginfo = {
		.signo = SIGTRAP,
	};
	struct {
		unsigned short version;
		union {
			struct _v1 {
				unsigned short compress;
			} v1;
			struct _v2 {
				unsigned char compress;
				unsigned char blocksize;
			} v2;
		};
		unsigned int start_offset;
	} regdump_offset;
	struct mtd_info mi;
	FILE *fh = NULL;
	char mtd_devname[15];
	char mtddev;
	uint8 elf_magic[SELFMAG];
	uint16 dump_sign = 0;
	size_t sz;
	bool save_raw = FALSE;

	if (check_dump_dir(LOG_MTD_PATH) > 0) {
		DM_PRINT("dumps found in log directory %s\n", LOG_MTD_PATH);
		extract_dump_signature(LOG_MTD_PATH, siginfo.dump_signature);
		goto capture;
	}

	fh = fopen(TINYKCORE_MTDDEV_PARAM_FILENAME, "r");
	if (!fh) {
		goto no_mtd;
	}
	sz = fread(&mtddev, sizeof(mtddev), 1, fh);
	fclose(fh);
	if (sz != 1) {
		goto no_mtd;
	}

	snprintf(mi.devname, sizeof(mi.devname), "mtd%c", mtddev);
	if (get_mtd_info(&mi) < 0) {
		DM_PRINT("failed to find info for %s\n", mi.devname);
		return;
	}
	DM_PRINT("Found mtd partition: %s (%s): %zuMB\n", mi.devname, mi.mtdname,
		mi.size >> 20);

	snprintf(mtd_devname, sizeof(mtd_devname), "/dev/%s", mi.devname);
	fh = fopen(mtd_devname, "rb");
	if (!fh) {
		DM_PRINT("unable to open mtd device %s\n", mi.devname);
		return;
	}

	sz = fread(&regdump_offset, sizeof(regdump_offset), 1, fh);
	if (sz != 1) {
		goto close;
	}

	sz = fread(elf_magic, sizeof(elf_magic), 1, fh);
	if (sz == 1 && memcmp(elf_magic, ELFMAG, sizeof(elf_magic)) == 0) {
		DM_PRINT("ELF magic found on MTD\n");

		if (create_dir(LOG_MTD_PATH) != BCME_OK) {
			DM_PRINT("unable to create temporary folder for MTD dumps\n");
			goto close;
		}

		save_raw = TRUE;
		if (getrandom(&dump_sign, sizeof(dump_sign), 0) < 0) {
			DM_PRINT("failed to obtain dump signature\n");
			dump_sign = 0x5ab6;
		}
		snprintf(siginfo.dump_signature, sizeof(siginfo.dump_signature), "%04x", dump_sign);
	} else {
		DM_PRINT("No ELF magic found\n");
		goto close;
	}

	DM_PRINT("regdump offset info found: version=%u compression=%u start=%x\n",
		regdump_offset.version, regdump_offset.version == 1 ? regdump_offset.v1.compress :
		regdump_offset.v2.compress, regdump_offset.start_offset);

capture:
	if (save_raw) {
		DM_PRINT("MTD processing failed/disabled; fallback to raw MTD dump\n");
		if (save_mtd_raw(fh, &mi, dump_sign) < 0)
			goto close;
	}

	/* mimic signal to trigger dump tarball creation */
	time_formatting(NULL, siginfo.timestamp);
	siginfo.dump_cmpl = 1;
	if (capture_logs(&siginfo, NULL) < 0)
		DM_PRINT("failed to capture mtd logs\n");

close:
	mtd_erase(&mi);
	if (fh)
		fclose(fh);
	return;

no_mtd:
	DM_PRINT("no mtd information found\n");
} /* check_mtd_tinykcore */

int
main(int argc, char **argv)
{
	_mod_name = argv[0];
	char cmd[80];
	char *nv_str;
#if defined(UBUS_CAPT_WLAN)
	char *fname = NULL;			/* file name of .sh script */
#endif /* UBUS_CAPT_WLAN */

#if defined(__CONFIG_DHDAP__)
	struct sigaction act_dmsig = {0, };
	int ret;
	int kmem_monitor_interval = KMEM_MONITOR_INTERVAL;

	dm_term_init();

	if (argc < 2) {
		DM_PRINT("Error no backup dir.\n");
		usage(_mod_name);
		return BCME_OK;
	} else {
		_backup_dir = argv[1];
		if (strpbrk(_backup_dir, ";|&`$()<>\"'\\ \t\n*?[]{}~#!") != NULL) {
			DM_PRINT("Error invalid characters in backup dir.\n");
			return BCME_ERROR;
		}
		check_backup_path();
	}

	check_mtd_tinykcore();

#if defined(UBUS_CAPT_WLAN)
	fname = (char *)nvram_get("dmon_script_on_start");
	if (fname == NULL) {
		fname = "/etc/init.d/on_start_monitor.sh";
	} else if (!nvram_script_path_safe(fname)) {
		DM_PRINT("Unsafe dmon_script_on_start value, using default\n");
		fname = "/etc/init.d/on_start_monitor.sh";
	}

	if (access(fname, F_OK) == 0) {
		DM_PRINT("Calling script %s\n", fname);
		do_command(fname);
	}
#endif /* UBUS_CAPT_WLAN */

	/* store module section information - run in background to not block boot */
	snprintf(cmd, sizeof(cmd), "dump-mod-sections.sh 2>/dev/null > /%s/%s &",
		_backup_dir, LOG_MODSECTIONS_FILENAME);
	system(cmd);

	/* Read and parse MLO nvram config */
	mlo_read_nvram();

	check_auto_mount_ramdisk();

	check_max_crash_logs();

	/* Register signal handlers to receive signals from drivers */
	memset(&dm_sig_status, 0, sizeof(dm_sig_status));
	/*
	 * sigfillset can temporarily block all the signals to debug_monitor
	 * while the signal handler is being executed.
	 */
	sigfillset(&act_dmsig.sa_mask);
	act_dmsig.sa_flags = SA_SIGINFO | SA_RESTART;
	act_dmsig.sa_sigaction = sig_handler;

	ret = sigaction(SIGUSR1, &act_dmsig, (struct sigaction *)NULL);
	if (ret != 0) {
		DM_PRINT("Error - %d setting up SIGUSR1 handler.\n", ret);
		return BCME_ERROR;
	}

	ret = sigaction(SIGUSR2, &act_dmsig, (struct sigaction *)NULL);
	if (ret != 0) {
		DM_PRINT("Error - %d setting up SIGUSR2 handler.\n", ret);
		return BCME_ERROR;
	}

	ret = sigaction(SIGUSR3, &act_dmsig, (struct sigaction *)NULL);
	if (ret != 0) {
		DM_PRINT("Error - %d setting up SIGUSR3 handler.\n", ret);
		return BCME_ERROR;
	}

	ret = sigaction(SIGUSR4, &act_dmsig, (struct sigaction *)NULL);
	if (ret != 0) {
		DM_PRINT("Error - %d setting up SIGUSR4 handler.\n", ret);
		return BCME_ERROR;
	}

#ifdef DM_AUX_DRIVER_SUPPORT
	ret = sigaction(SIGAUX, &act_dmsig, (struct sigaction *)NULL);
	if (ret != 0) {
		DM_PRINT("Error - %d setting up SIGAUX handler.\n", ret);
		return BCME_ERROR;
	}
#endif /* DM_AUX_DRIVER_SUPPORT */

#ifdef CHECK_DUMPS_WHEN_INIT
	/* When debug_monitor is launched, dumps are still in there */
	check_crash_logs();
#endif	/* CHECK_DUMPS_WHEN_INIT */

	 remove_dirs();
	/* Create separate log dirs for each interface */
	create_log_tmp_dirs();

	/* Create separate health check log dir folder */
	create_log_hc_dir(_backup_dir);

	/* if driver creates dumps to a dir on misc partition */
	if (is_driver_dump_path_to_misc()) {
	/*
	* Drivers still create dumps in /tmp/wlX.
	* but /tmp/wlX directories is linked to /mnt/misc/crash_logs/wlX.
	* Then the dumps exist in the directories on the misc partition
	*/
		create_symlink();
	}

	check_driver_type_all();

#endif /* __CONFIG_DHDAP__ */
	nv_str = (char *)nvram_get("debug_monitor_disable_app_restart");
	if (nv_str && (nv_str[0] == '1') && (nv_str[1] == '\0')) {
		dbg_mon_disab_rstrt = TRUE;
	}

	if (((nv_str = (char *) nvram_get("kmem_monitor_interval")) != NULL)) {
		kmem_monitor_interval = (uint32)strtoul(nv_str, NULL, 0);
	}

	if (daemon(1, 1) == -1) {
		DM_PRINT("Error daemonizing.\n");
	} else {
		unsigned int tick = 0;

		/*
		 * sig_handler() is an asynchronous function,
		 * and it can be called at any time.
		 * sig_handler_watchdog() runs periodically (with sleep()) inside while loop.
		 * Both access the global variable, dm_sig_status, to handle signals.
		 * Since sig_handler is asynchronous, it can interrupt the while(1) loop
		 * while sig_handler_watchdog() accesses the global variable and
		 * creates tgz files.
		 *
		 * This is a potential problem, and
		 * both can change global variables at the same time,
		 * and it could lead to a kind of race condition.
		 * In order that tgz file creation keeps safe,it needs to be run atomically.
		 *
		 * Then, all signals will be blocked while the watchdog is executed,
		 * and then will be restored when it is done.
		 *
		 * That is, sigfillset() and sigprocmask() help to execute sig_handler_watchdog()
		 * atomically.
		 */
		sigset_t newmask, oldmask;

		/*
		 * 1. Prepare a mask to block all signals during the loop.
		 *
		 * sigfillset() saves all signals to a variable, and
		 * it will be used when sigprocmask() configures signals to block.
		 */
		sigfillset(&newmask);

		while (1) {
			tick++;

			/*
			 * 2. Block signals not to be interrupted by sig_handler.
			 *
			 * SIG_BLOCK is a mask to block signals in the newmask variable.
			 * oldmask saves the current signal mask and
			 * will be used to restore the current signals.
			 */
			sigprocmask(SIG_BLOCK, &newmask, &oldmask);

#if defined(__CONFIG_DHDAP__)
			sig_handler_watchdog();
#endif /* __CONFIG_DHDAP__ */

			/* 3. Unblock signals before sleeping to allow handlers to run.
			 *
			 * SIG_SETMASK is used to replace the current signal mask with a new mask.
			 * oldmask has a set of signals to be restored.
			 * sigprocmask() will restore a signal mask in the oldmask,
			 * which the mask was used before blocking all the signals.
			 */
			sigprocmask(SIG_SETMASK, &oldmask, NULL);

			if (!dbg_mon_disab_rstrt &&
				((tick % DM_INTERVAL) == 0) &&
#if defined(__CONFIG_DHDAP__)
				!is_sig_inprogress &&
#endif /* __CONFIG_DHDAP__ */
				1) {
				dm_watchdog();
			}

			/* Kernel memory monitor */
			if (kmem_monitor_interval &&
					((tick % kmem_monitor_interval) == 0) &&
					!is_sig_inprogress) {
				kmem_watchdog();
			}

			sleep(1);
		}
	}

	return BCME_OK;
} /* main */
