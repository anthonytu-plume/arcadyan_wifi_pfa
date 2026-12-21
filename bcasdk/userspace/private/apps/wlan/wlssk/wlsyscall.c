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

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <netinet/if_ether.h>
#include <ctype.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>


#include "board.h"
#include "debug.h"

#include <bcmnvram.h>

#include "wlsyscall.h"
#include "wlssk.h"

#include "wlsysutil.h"
#include "genutil_validate.h"
#include "nvram_api.h"

#include <sys/socket.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_packet.h>

#include <pwd.h>
#include <sys/utsname.h>
#include <dirent.h>
#include <os_defs.h>

extern int act_wl_cnt;
extern int dhd_probe(char *name);

#define MBSSID_ENAB(mbssid, mbssid_band) ((mbssid == -1 && mbssid_band == 4) || mbssid == 1)

void clearSesLed(void)
{
	int f = open("/dev/brcmboard", O_RDWR);
	/* set led off */
	if (f >= 0) {
		int  led = 0;
		BOARD_IOCTL_PARMS IoctlParms;
		memset(&IoctlParms, 0x00, sizeof(IoctlParms));
		IoctlParms.result = -1;
		IoctlParms.string = (char *)&led;
		IoctlParms.strLen = sizeof(led);
		ioctl(f, BOARD_IOCTL_SET_SES_LED, &IoctlParms);
		close(f);
	}
}

static int getRandomBytes(unsigned char* bytes, int len)
{
	int dev_random_fd, ret;

	dev_random_fd = open("/dev/urandom", O_RDONLY|O_NONBLOCK);
	if (dev_random_fd < 0)
	{
		ERROR("Could not open /dev/urandom\n");
		return -1;
	}

	ret = read(dev_random_fd, bytes, len);
	close(dev_random_fd);

	if (ret < 0)
		return -1;

	return 0;
}

void genWscPin(void)
{
	unsigned long PIN = 0;
	unsigned long accum = 0;
	int digit;
	char devPwd[BUF_SIZE_32] = {0};
	unsigned long randNum = 0;

	srand(time((time_t *)NULL));
	if (!getRandomBytes((unsigned char*)&randNum, sizeof(unsigned long)))
	{
		PIN = randNum % 10000000UL;
		PIN *= 10;
		accum += 3 * ((PIN / 10000000) % 10);
		accum += 1 * ((PIN / 1000000) % 10);
		accum += 3 * ((PIN / 100000) % 10);
		accum += 1 * ((PIN / 10000) % 10);
		accum += 3 * ((PIN / 1000) % 10);
		accum += 1 * ((PIN / 100) % 10);
		accum += 3 * ((PIN / 10) % 10);
		digit = (accum % 10);
		accum = (10 - digit) % 10;
		PIN += accum;
		snprintf(devPwd, sizeof(devPwd), "%08lu", PIN);
		devPwd[8] = '\0';
	}

	if (strlen(devPwd) > 1)
		nvram_set("wps_device_pin", devPwd);
	else
	{
		ERROR("WPS PIN generation failed; disabling WPS-PIN mode\n");
		nvram_set("wps_device_pin", "");
	}
}

int getHwAddress(const char* ifname, char* hwaddr)
{
	struct ifreq s = {0};
	int ret = 1;
	int fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_IP);

	if (fd < 0)
		return ret;

	strncpy(s.ifr_name, ifname, IF_NAMESIZE-1);
	s.ifr_name[IF_NAMESIZE-1] = '\0';
	if (ioctl(fd, SIOCGIFHWADDR, &s) == 0) {
		sprintf(hwaddr, "%02x:%02x:%02x:%02x:%02x:%02x",
			(unsigned char) s.ifr_addr.sa_data[0],
			(unsigned char) s.ifr_addr.sa_data[1],
			(unsigned char) s.ifr_addr.sa_data[2],
			(unsigned char) s.ifr_addr.sa_data[3],
			(unsigned char) s.ifr_addr.sa_data[4],
			(unsigned char) s.ifr_addr.sa_data[5]);
		ret = 0;
	}

	close(fd);
	return ret;
}

int getMACBuf(const char* ifname, unsigned char* buf)
{
	struct ifreq s = {0};
	int i, ret = 1;
	int fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_IP);

	if (fd < 0)
		return ret;

	strncpy(s.ifr_name, ifname, IF_NAMESIZE-1);
	s.ifr_name[IF_NAMESIZE-1] = '\0';
	if (ioctl(fd, SIOCGIFHWADDR, &s) == 0) {
		for (i = 0; i < 6; i++)
			buf[i] = (unsigned char) s.ifr_addr.sa_data[i];
		ret = 0;
	}

	close(fd);
	return ret;
}

int isAdapterEnabled(const char* ifname)
{
	char nvname[NVNAME_SIZE] = {0};
	char *radio = NULL;
	int ret = 0;

	if (!ifname)
		return ret;

	snprintf(nvname, sizeof(nvname), "%s_radio", ifname);
	radio = nvram_unf_get(nvname);
	if (radio)
	{
		if (radio[0] == '1')
			ret = 1;
		free(radio);
	}

	return ret;
}

int isInterfaceEnabled(const char* ifname)
{
	char nvname[NVNAME_SIZE] = {0};
	char *bssEnabled;
	int ret = 0;

	if (!ifname)
		return ret;

	snprintf(nvname, sizeof(nvname), "%s_bss_enabled", ifname);
	bssEnabled = nvram_unf_get(nvname);
	if (bssEnabled)
	{
		if (bssEnabled[0] == '1')
			ret = 1;
		free(bssEnabled);
	}

	return ret;
}

int isStaInterface(const char* ifname)
{
	char nvname[NVNAME_SIZE] = {0};
	int ret = 0;
	char *nv_value;

	if (!ifname)
		return ret;

	snprintf(nvname, sizeof(nvname), "%s_mode", ifname);
	nv_value = nvram_unf_get(nvname);

	if (nv_value)
	{
		if (strcmp(nv_value, "ap") != 0) // non-AP mode (Implicit sta mode)
		{
			ret = 1;
		}
		free(nv_value);
	}

	return ret;
}


void clientMode_BSS_downup(void)
{
	char ifname[IFNAME_LENGTH] = {0};
	char cmd[CMD_BUF_SIZE] = {0};
	char nvname[NVNAME_SIZE] = {0};
	unsigned char idx, subIdx;
	char *nv_value;

	for (idx = 0; idx < act_wl_cnt; idx++)
	{
		int NumOfVifs;

		if (WLDPD_RADIO_PWRDN(idx))
			continue;

		NumOfVifs = wlgetVirtIntfNo(idx);
		for (subIdx = 0; subIdx < NumOfVifs; subIdx++)
		{
			if (subIdx == 0)
				snprintf(ifname, sizeof(ifname), "wl%d", idx);
			else
				snprintf(ifname, sizeof(ifname), "wl%d.%d", idx, subIdx);

			if (isInterfaceEnabled(ifname))
			{
				snprintf(nvname, sizeof(nvname), "%s_mode", ifname);
				nv_value = nvram_unf_get(nvname);

				if (nv_value)
				{
					if (strcmp(nv_value, "ap") != 0)
					{
						/* non-AP mode (Implicit sta mode) */
						snprintf(cmd, sizeof(cmd),
						"wl -i %s bss down ; wl -i %s bss up 2> /dev/null",
							ifname, ifname);
						bcmSystem(cmd);
					}
					free(nv_value);
				}
			}
		}
	}
}

static int is_crash_log_mtd_mounted(void)
{
	FILE *fp = NULL;
	char temp[BUF_SIZE_256] = {0};

	fp = fopen("/proc/mounts", "r");

	if (!fp)
	{
		return 0;
	}

	while (!feof(fp))
	{
		if (fscanf(fp, "%255s", temp) != 1)
			break;
		if ((strlen(temp) > 0) &&
			(temp[0] == '/'))
		{
			if (!strncmp("/mnt/misc", temp, sizeof(temp)-1))
			{
				fclose(fp);
				return 1;
			}
		}
	}
	fclose(fp);
	return 0;
}

static char *s_currentMtd = NULL;
static char *s_currentDir = NULL;

static int is_crash_log_dir_mounted(const char *dir)
{
	FILE *fp = NULL;
	char temp[BUF_SIZE_256] = {0};

	if (!dir)
		return 0;

	/* /proc/mounts has mounted points */
	fp = fopen("/proc/mounts", "r");

	/*
	* # cat /proc/mounts
	* ubi:rootfs1 / ubifs ro,relatime,assert=read-only,ubi=0,vol=4 0 0
	* devtmpfs /dev devtmpfs rw,relatime 0 0
	* proc /proc proc rw,relatime 0 0
	* tmpfs /var tmpfs rw,relatime 0 0
	* tmpfs /mnt tmpfs rw,relatime 0 0
	* sysfs /sys sysfs rw,relatime 0 0
	* debugfs /sys/kernel/debug debugfs rw,relatime 0 0
	* devpts /dev/pts devpts rw,relatime,mode=600,ptmxmode=000 0 0
	* ubi:data /data ubifs rw,relatime,assert=read-only,ubi=0,vol=10 0 0
	* ubi:defaults /mnt/defaults ubifs rw,relatime,assert=read-only,ubi=0,vol=11 0 0
	*/

	if (!fp)
	{
		return 1;
	}

	while (!feof(fp))
	{
		if (fscanf(fp, "%255s", temp) != 1)
			break;
		if ((strlen(temp) > 0) &&
			(temp[0] == '/'))
		{
			if (strcmp(temp, "/data") &&
				!strcmp(dir, temp))
			{
				fclose(fp);
				return 1;
			}
		}
	}
	fclose(fp);
	return 0;
}

/* if not empty, return 1 */
static int is_crash_log_dir_not_empty(char *path)
{
	struct dirent *entry;
	DIR *dir;
	int ret = 0;

	/* check if it is empty */
	dir = opendir(path);
	if (dir)
	{
		while ((entry = readdir(dir)) != NULL)
		{
			if (strcmp(entry->d_name, ".") &&
				strcmp(entry->d_name, ".."))
			{
				/* if there is any file */
				ret = 1;
				break;
			}
		}
	}
	closedir(dir);
	return ret;
}

/*
* These functions are to check if the path is available
*
* Conditions (False - unavailable / True - available)
* 1) False - if the dir is matched with a directory
*    in PATH, LD_LIBRARY_PATH, or mounted directories
* 2) True  - otherwise
*/
static int is_crash_log_dir_available(const char *dir)
{
	char *path = NULL;

	/*
	* if crash_log_backup_dir isn't, it is null.
	* In the case, the dir is set to "/data".
	*/
	if (!dir || !genutil_validateFilePath(dir))
	{
		return 0;
	}

	/* default directory skip */
	if (!strcmp(dir, "/data"))
	{
		return 1;
	}

	path = getenv("PATH");
	if (path && (strlen(path) > 0))
	{
		if (strstr(path, dir))
		{
			return 0;
		}
	}

	path = NULL;
	path = getenv("LD_LIBRARY_PATH");
	if (path && (strlen(path) > 0))
	{
		if (strstr(path, dir))
		{
			return 0;
		}
	}

	/* check to avoid /proc, /dev, .... */
	if (is_crash_log_dir_mounted(dir))
	{
		return 0;
	}

	return 1;
}

int is_crash_log_dir_exist(const char *dir)
{
	struct stat dir_stat;

	if (!dir)
		return 0;

	/* Check if the directory is accessble */
	if (!access(dir, F_OK) &&
		!stat(dir, &dir_stat) &&
		S_ISDIR(dir_stat.st_mode))
	{
		return 1;
	}
	return 0;
}

void crash_log_backup_init(void)
{
	char cmd[CMD_BUF_SIZE] = {0};
	char *mtd = nvram_unf_get("crash_log_backup_mtd");
	char *dir = nvram_unf_get("crash_log_backup_dir");

	if (!mtd && !is_crash_log_dir_available(dir))
	{
		nvram_set("crash_log_backup_dir", "/data");
		if (dir)
			free(dir);
		dir = nvram_unf_get("crash_log_backup_dir");
	}

	/* always set misc partition except for ramdisk */
	if (mtd)
	{
		/*
		 * if mtd isn't either ram or misc,
		 * use defalut directory.
		 */
		if (strcmp(mtd, "ram") && strcmp(mtd, "misc")) {
			nvram_set("crash_log_backup_dir", "/data");
			if (dir)
				free(dir);
			dir = nvram_unf_get("crash_log_backup_dir");
			nvram_unset("crash_log_backup_mtd");
			free(mtd);
			mtd = NULL;
		}
		else
		{
			/*
			* if mtd is set, fixed - "/mnt/misc/crash_logs" is used.
			* ramdisk uses the same directory as well.
			*/
			if (!dir || strcmp(dir, "/mnt/misc/crash_logs"))
			{
				nvram_set("crash_log_backup_dir", "/mnt/misc/crash_logs");
				if (dir)
					free(dir);
				dir = nvram_unf_get("crash_log_backup_dir");
			}

			/* if it's not mounted */
			if (!is_crash_log_mtd_mounted())
			{
				/*
				* if it is empty, mount
				* then make sure it's empty first
				*/
				if (!is_crash_log_dir_not_empty("/mnt/misc"))
				{
					if (!strcmp(mtd, "ram")) {
						snprintf(cmd, sizeof(cmd),
							"hnddm.sh %s %s 2> /dev/null",
							"ram", "/mnt/misc/crash_logs");
					}
					else
					{
						snprintf(cmd, sizeof(cmd),
							"hnddm.sh %s %s 2> /dev/null",
							"misc", "/mnt/misc/crash_logs");
					}
					bcmSystem(cmd);
				}
				else
				{
					/* if not empty, no mount */
					nvram_unset("crash_log_backup_mtd");
					if (mtd)
						free(mtd);
					mtd = nvram_unf_get("crash_log_backup_mtd");

					nvram_set("crash_log_backup_dir", "/data");
					if (dir)
						free(dir);
					dir = nvram_unf_get("crash_log_backup_dir");
				} /* if (!is_crash_log_dir_not_empty()) */
			}
		}
	}

	if (s_currentMtd)
		free(s_currentMtd);
	s_currentMtd = mtd;

	if (s_currentDir)
		free(s_currentDir);
	s_currentDir = dir;
}

/* it will be called through "nvram restart" */
void crash_log_backup_reinit(void)
{
	int needUnmount = FALSE, needMount = FALSE;
	char cmd[CMD_BUF_SIZE] = {0};
	char *mtd = nvram_unf_get("crash_log_backup_mtd");
	char *dir = nvram_unf_get("crash_log_backup_dir");

	if (!mtd && !is_crash_log_dir_available(dir))
	{
		nvram_set("crash_log_backup_dir", "/data");
		if (dir)
			free(dir);
		dir = nvram_unf_get("crash_log_backup_dir");
	}

	if (mtd)
	{
		if (strcmp(mtd, "ram") && strcmp(mtd, "misc"))
		{
			/* back to the previous one */
			if (s_currentDir)
				nvram_set("crash_log_backup_dir", s_currentDir);
			else
				nvram_set("crash_log_backup_dir", "/data");

			if (dir)
				free(dir);
			dir = nvram_unf_get("crash_log_backup_dir");

			if (s_currentMtd) {
				nvram_set("crash_log_backup_mtd", s_currentMtd);
			} else {
				nvram_unset("crash_log_backup_mtd");
			}

			free(mtd);
			mtd = nvram_unf_get("crash_log_backup_mtd");
		}
		else
		{
			/*
			 * if mtd is set, fixed - "/mnt/misc/crash_logs" is used.
			 * ramdisk uses the same directory as well.
			 */
			if (!dir || strcmp(dir, "/mnt/misc/crash_logs"))
			{
				nvram_set("crash_log_backup_dir", "/mnt/misc/crash_logs");
				if (dir)
					free(dir);
				dir = nvram_unf_get("crash_log_backup_dir");
			}
		}
	}

	/* if mtd is unset, unmount */
	if ((!mtd && s_currentMtd) ||
		(s_currentMtd && mtd && strcmp(mtd, s_currentMtd)))
	{
		needUnmount = TRUE;
	}

	/* mounting if mtd isn't null */
	if ((mtd && !s_currentMtd) ||
		(s_currentMtd && mtd && strcmp(mtd, s_currentMtd)))
	{
		needMount = TRUE;
	}

	if (needUnmount)
	{
		if (s_currentMtd && !strcmp(s_currentMtd, "misc")) {
			snprintf(cmd, sizeof(cmd),
				"hnddm.sh \"\" \"\" %s %s 2> /dev/null",
				"misc", "/mnt/misc/crash_logs");
		} else {
			snprintf(cmd, sizeof(cmd),
				"hnddm.sh \"\" \"\" %s %s 2> /dev/null",
				"ram", "/mnt/misc/crash_logs");
		}

		bcmSystem(cmd);

		/* delete base location /mnt/misc after unmount */
		snprintf(cmd, sizeof(cmd), "rm -rf /mnt/misc");
		bcmSystem(cmd);

		/* if unchanged, set to the default */
		if (dir && s_currentDir && !strcmp(dir, s_currentDir)) {
			nvram_set("crash_log_backup_dir", "/data");
			if (dir)
				free(dir);
			dir = nvram_unf_get("crash_log_backup_dir");
		}
	}

	if (needMount)
	{
		/*
		* The reinit will be called by "nvram restart".
		* It can raise unexpected problems
		* because mount is triggered runtime.
		* If it's not empty, mount isn't triggered.
		* Please check if /mnt/misc is empty first.
		*/
		if (is_crash_log_dir_not_empty("/mnt/misc"))
		{
			fprintf(stdout, "don't mount - "
				"make sure /mnt/misc is empty\n");

			/* don't mount - mtd is unset */
			nvram_unset("crash_log_backup_mtd");
			if (mtd)
				free(mtd);
			mtd = nvram_unf_get("crash_log_backup_mtd");

			/* dir is back to s_currentDir */
			if (s_currentDir)
				nvram_set("crash_log_backup_dir", s_currentDir);
			else
				nvram_set("crash_log_backup_dir", "/data");

			if (dir)
				free(dir);
			dir = nvram_unf_get("crash_log_backup_dir");
		}
		else
		{
			if (mtd && !strcmp(mtd, "ram"))
			{
				snprintf(cmd, sizeof(cmd),
					"hnddm.sh %s %s 2> /dev/null",
					"ram", "/mnt/misc/crash_logs");
			}
			else
			{
				snprintf(cmd, sizeof(cmd),
					"hnddm.sh %s %s 2> /dev/null",
					"misc", "/mnt/misc/crash_logs");
			}
			bcmSystem(cmd);
		}
	}

	if (s_currentMtd)
		free(s_currentMtd);
	s_currentMtd = mtd;

	if (s_currentDir)
		free(s_currentDir);
	s_currentDir = dir;
}

void crash_log_backup_uninit(void)
{
	if (s_currentMtd)
	{
		free(s_currentMtd);
		s_currentMtd = NULL;
	}

	if (s_currentDir)
	{
		free(s_currentDir);
		s_currentDir = NULL;
	}
}

void setup_mbss_Mac_addr(void)
{
	char ifname[IFNAME_LENGTH];
	char mbssid_name[64];
	char bandtype_name[64];
	char macAddr[BUF_SIZE_32];
	unsigned char macBuf[6] = {0};
	unsigned char macs[BUF_SIZE_32] = {0};
	char nvname[NVNAME_SIZE] = {0};
	int idx, i, j, collision;
	int mbssid = -1, bandtype = 0;
	char *mbssid_enab_str, *bandtype_str;

	for (idx = 0; idx < act_wl_cnt; idx++)
	{
		int NumOfVifs;

		if (WLDPD_RADIO_PWRDN(idx))
			continue;

		NumOfVifs = wlgetVirtIntfNo(idx);
		snprintf(ifname, sizeof(ifname), "wl%d", idx);
		getHwAddress(ifname, macAddr);

		snprintf(mbssid_name, sizeof(mbssid_name), "wl%d_%s", idx, "mbssid");
		mbssid_enab_str = nvram_get(mbssid_name);
		if (mbssid_enab_str && mbssid_enab_str[0]) {
			mbssid = atoi(mbssid_enab_str);
		} else {
			mbssid = -1;
		}
		snprintf(bandtype_name, sizeof(bandtype_name), "wl%d_%s", idx, "nband");
		bandtype_str = nvram_get(bandtype_name);
		if (bandtype_str && bandtype_str[0]) {
			bandtype = atoi(bandtype_str);
		} else {
			bandtype = 0;
		}

		snprintf(nvname, sizeof(nvname), "wl%d_hwaddr", idx);
		nvram_set(nvname, macAddr);

		// make local address
		getMACBuf(ifname, macBuf);
		if (!MBSSID_ENAB(mbssid, bandtype)) {
			macBuf[0] = 96 + (macBuf[5] % (NumOfVifs -1) * 8);
			macBuf[0] |= 0x02;
		}

		for (i = 1; i < NumOfVifs; i++)
		{
			char *hwaddr = NULL;
			// construct virtual hw_addr
			snprintf(nvname, sizeof(nvname), "wl%d.%d_hwaddr", idx, i);
			hwaddr = nvram_unf_get(nvname);
			if (hwaddr)
			{
				if (genutil_validateMacAddress(hwaddr))
				{
					free(hwaddr);
					continue;
				}
				free(hwaddr);
			}

			if ((i - 1) >= (int)sizeof(macs))
				break;

			macBuf[5] = (macBuf[5]&~(NumOfVifs-1)) | ((NumOfVifs-1)&(macBuf[5]+1));
			do {
				collision = FALSE;
				for (j = 0; j < (i-1); j++) {
					if (macs[j] == macBuf[5]) {
						collision = TRUE;
						macBuf[5]++;
						break;
					}
				}
			} while (collision);
			macs[i-1] = macBuf[5];
			snprintf(macAddr, sizeof(macAddr), "%02x:%02x:%02x:%02x:%02x:%02x",
				macBuf[0], macBuf[1], macBuf[2], macBuf[3], macBuf[4], macBuf[5]);
			nvram_set(nvname, macAddr);
		}
	}
}

int is_dm_process(char *name)
{
	FILE *fp;
	DIR *dir;
	struct dirent *entry;
	char fname[BUF_SIZE_256+BUF_SIZE_32] = {0, };
	char comm[BUF_SIZE_256] = {0, };
	int ret = 0;

	if (name == NULL) {
		return ret;
	}

	if ((dir = opendir("/proc")) == NULL) {
		return ret;
	}

	while ((entry = readdir(dir)) != NULL) {
		/* proceed only when dir name is a number, i.e., pid */
		if (strlen(entry->d_name) != strspn(entry->d_name, "0123456789"))
			continue;

		snprintf(fname, sizeof(fname), "/proc/%s/comm", entry->d_name);
		fp = fopen(fname, "r");
		if (!fp) {
			continue;
		}

		memset(comm, 0, sizeof(comm));
		if (fgets(comm, sizeof(comm), fp) != NULL) {
			if (!strncmp(comm, name, strlen(name))) {
				ret = 1;
				fclose(fp);
				break;
			}
		}
		fclose(fp);
	}
	closedir(dir);
	return ret;
}


const char valid_psk_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				"abcdefghijklmnopqrstuvwxyz"
				"0123456789"
				"~!@#$%^&*()_+";
const int valid_chars_count = sizeof(valid_psk_chars) - 1; // -1 for null terminator

static unsigned int getRandomNumberInRange(unsigned int min, unsigned int max)
{
	int fd = -1;
	ssize_t n;
	unsigned int r = 0;
	unsigned int range = 0;
	unsigned int offset = 0;

	if (max <= min)
	{
		ERROR("invalid range %u - %u", min, max);
		return min;
	}

	fd = open("/dev/urandom", O_RDONLY|O_NONBLOCK);
	if (fd < 0)
	{
		// Could not even open /dev/urandom
		ERROR("could not open /dev/urandom, fail closed");
		return max;
	}
	else
	{
		n = read(fd, &r, sizeof(r));
		close(fd);
		if (n != sizeof(r))
		{
			// The only reason this will fail is if there is not enough randomness
			// in the system, which could happen very early during startup.
			ERROR("could not read from /dev/urandom, expected 4 got %zd, "
				"fail closed", n);
			return max;
		}
	}

	range = max - min;
	offset = r % range;
	if (offset < range)
	{
		r = offset + min;
	}
	else
	{
		r = min;
	}

	if ((r >= min) && (r < max))
	{
		/* coverity[return_overflow] the algorithm is correct */
		return r;
	}
	else
	{
		return min;
	}
}

int generate_random_psk(char* psk_buffer, size_t buffer_size, int length)
{
	int i;

	if (!psk_buffer || buffer_size <= DEFAULT_PSK_LENGTH || buffer_size <= length)
		return -1;

	for (i = 0; i < length; i++)
	{
		unsigned int random_index = getRandomNumberInRange(0, valid_chars_count);
		if (random_index >= (unsigned int)valid_chars_count)
		{
			ERROR("CSPRNG unavailable, refusing to generate weak PSK");
			memset(psk_buffer, 0, buffer_size);
			return -1;
		}
		psk_buffer[i] = valid_psk_chars[random_index];
	}
	// NULL terminate the string
	psk_buffer[length] = '\0';
	return 0;
}
//endof wsyscall.c
