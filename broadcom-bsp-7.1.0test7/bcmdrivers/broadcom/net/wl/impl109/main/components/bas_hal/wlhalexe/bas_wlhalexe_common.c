
/*
 * wlhal unit test common APIs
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
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */
#include "bas_wlhalexe_common.h"

static bool
util_is_printable_string(const void *data, uint32_t len)
{
	const char *s = data;
	const char *ss, *se;

	/* zero length is not */
	if (len == 0)
		return 0;

	/* must terminate with zero */
	if (s[len - 1] != '\0')
		return 0;

	se = s + len;

	while (s < se) {
		ss = s;
		while (s < se && *s && isprint((unsigned char)*s))
			s++;

		/* not zero, or not done yet */
		if (*s != '\0' || s == ss)
			return 0;

		s++;
	}

	return 1;
}

static void
print_data(const char *data, uint32_t len)
{
	uint32_t i;
	const char *p = data;

	/* no data, don't print */
	if (len == 0)
		return;

	if (util_is_printable_string(data, len)) {
		printf(" = \"%s\"", (const char *)data);
	} else if ((len % 4) == 0) {
		//printf(" = <");
		printf(" = ");
		for (i = 0; i < len; i += 4)
			printf("0x%08x%s", fdt32_to_cpu(BAS_WLHAL_GET_CELL(p)),
			    i < (len - 4) ? " " : "");
		//printf(">");
	} else {
		printf(" = [");
		for (i = 0; i < len; i++)
			printf("%02x%s", *p++, i < len - 1 ? " " : "");
		printf("]");
	}
}

void
bas_wlhalexe_common_dtb_dump(void *blob)
{
	struct fdt_header *bph = blob;
	uint32_t off_mem_rsvmap = fdt32_to_cpu(bph->off_mem_rsvmap);
	uint32_t off_dt = fdt32_to_cpu(bph->off_dt_struct);
	uint32_t off_str = fdt32_to_cpu(bph->off_dt_strings);
	struct fdt_reserve_entry *p_rsvmap =
	    (struct fdt_reserve_entry *)((char *)blob + off_mem_rsvmap);
	const char *p_struct = (const char *)blob + off_dt;
	const char *p_strings = (const char *)blob + off_str;
	uint32_t version = fdt32_to_cpu(bph->version);
	uint32_t totalsize = fdt32_to_cpu(bph->totalsize);
	uint32_t tag;
	const char *p, *s, *t;
	int depth, sz, shift;
	int i;
	uint64_t addr, size;

	depth = 0;
	shift = 4;
	p = p_struct;
	while ((tag = fdt32_to_cpu(BAS_WLHAL_GET_CELL(p))) != FDT_END) {

		/* printf("tag: 0x%08x (%d)\n", tag, p - p_struct); */

		if (tag == FDT_BEGIN_NODE) {
			s = p;
			p = BAS_WLHAL_PALIGN(p + strlen(s) + 1, 4);

			if (*s == '\0')
				s = "/";

			printf("%*s%s {\n", depth * shift, "", s);

			depth++;
			continue;
		}

		if (tag == FDT_END_NODE) {
			depth--;

			printf("%*s};\n", depth * shift, "");
			continue;
		}

		if (tag == FDT_NOP) {
			printf("%*s// [NOP]\n", depth * shift, "");
			continue;
		}

		if (tag != FDT_PROP) {
			fprintf(stderr, "%*s ** Unknown tag 0x%08x\n", depth * shift, "", tag);
			break;
		}
		sz = fdt32_to_cpu(BAS_WLHAL_GET_CELL(p));
		s = p_strings + fdt32_to_cpu(BAS_WLHAL_GET_CELL(p));
		if (version < 16 && sz >= 8)
			p = BAS_WLHAL_PALIGN(p, 8);
		t = p;

		p = BAS_WLHAL_PALIGN(p + sz, 4);

		printf("%*s%s", depth * shift, "", s);
		print_data(t, sz);
		printf(";\n");
	}
}

void
bas_wlhalexe_common_socket_dump(uint8_t *dump_buf, uint32_t nbytes)
{
	char line[256];
	char *p;
	uint32_t i;
	if (nbytes == 0) {
		fprintf(stderr, "\n");
		return;
	}
	p = line;
	for (i = 0; i < nbytes; i++) {
		if (i % 16 == 0 && nbytes > 16) {
			p += sprintf(p, "%04d: ", i);   /* line prefix */
		}
		p += sprintf(p, "%02x ", dump_buf[i]);
		if (i % 16 == 15) {
			fprintf(stderr, "%s\n", line);           /* flush line */
			p = line;
		}
	}
	/* flush last partial line */
	if (p != line)
		fprintf(stderr, "%s\n", line);
}

pid_t
bas_wlhalexe_get_pid_from_process_name(char *process_name)
{
	char output[16];
	char input[256];
	pid_t pid = 0;
	FILE *cmd = NULL;
	sprintf(input, "pidof %s", process_name);
	cmd = popen((char *)&input[0], "r");
	fgets(output, sizeof(output), cmd);
	pid = strtoul(output, NULL, 10);
	printf("%s %s %d %s\n", input, process_name, pid, output);
	pclose(cmd);
	return pid;
}

int bas_wlhalexe_radio_index(char *wlan_iface)
{
	char *dot_pos, *unit_str, *endptr;
	int result;
	if (wlan_iface == NULL || strlen(wlan_iface) == 0) {
		printf("Error: Invalid input string.\n");
		return -1;
	}
	dot_pos = strrchr(wlan_iface, '.');

	unit_str = (dot_pos != NULL) ? dot_pos - 1 : wlan_iface + strlen(wlan_iface) - 1;

	while (unit_str >= wlan_iface && (*unit_str >= '0' && *unit_str <= '9')) {
		unit_str--;
	}
	unit_str++;
	result = strtol(unit_str, &endptr, 10);
	if (*endptr != '\0' && *endptr != '.') {
		printf("Error: Invalid characters in the number.\n");
		return -1;
	} else if (result == LONG_MIN || result == LONG_MAX) {
		printf("Error: Number out of range.\n");
		return -1;
	}
	return result;
}

int bas_wlhalexe_get_driver_name(char *wlan_iface, char *driver_name)
{
	int sock;
	struct ifreq ifr;
	struct ethtool_drvinfo drv_info;
	if (wlan_iface == NULL) {
		return -1;
	}
	/* open socket to kernel */
	if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		fprintf(stderr,"wifi_hal_read_interfaces: socket open failed \n");
		return  -1;
	}
	/* get device type */
	memset(&drv_info, 0, sizeof(drv_info));
	memset(&ifr, 0, sizeof(ifr));
	drv_info.cmd = ETHTOOL_GDRVINFO;
	ifr.ifr_data = (caddr_t) &drv_info;
	strncpy(ifr.ifr_name, wlan_iface, IFNAMSIZ - 1);

	if (ioctl(sock, SIOCETHTOOL, &ifr) < 0) {
		*(char *)driver_name = '\0';
	} else {
		strncpy(driver_name, drv_info.driver, IFNAMSIZ - 1);
	}
	close(sock);
	return 0;

}
