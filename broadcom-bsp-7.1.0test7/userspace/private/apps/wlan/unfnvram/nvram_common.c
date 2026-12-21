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

#include <string.h>
#include "nvram_netlink.h"
#include "nvram_api.h"
#include "nvram_utils.h"

#define VALIDATE_BIT(bit) do { if ((bit < 0) || (bit > 31)) return NULL; } while (0)
#define VALIDATE_BIT_INT(bit) do { if ((bit < 0) || (bit > 31)) return 0; } while (0)
#define CODE_BUFF	16
#define HEX_BASE	16

#ifdef KERNEL_NVRAM_AUTO_SET


/*
 * Kernel NVRAM prefix table matching modes:
 *
 * By default, RDK_BUILD uses exact match (strncmp) and non-RDK (GW)
 * uses number-pattern match (sscanf with %d) to minimize overhead.
 *
 * Define MATCH_BOTH_PATTERNS to enable both exact and number-pattern
 * matching for all builds.  This is needed with future changes when:
 *   1. RDK table entries require number patterns (e.g. "Feature%d").
 *   2. GW table entries require exact name matching.
 *   3. Common entries shared across both builds use mixed patterns.
 */

//#define MATCH_BOTH_PATTERNS 1

static char *kernel_nvram_prefix_table[] = {
#ifdef RDK_BUILD
	"wl_mlo_config",
#else
	"pci/%d/",
	"sb/%d/",
	"%d:",
	"devpath%d",
#endif  /* RDK_BUILD */
	NULL,
};
#endif /* KERNEL_NVRAM_AUTO_SET */

/* Common API */

int common_nvram_kernel_set(const char *name, const char *value)
{
	int ret = -1;
	int buflen;
	t_WLCSM_NAME_VALUEPAIR *buf;
	char temp_buf[MAX_NLRCV_BUF_SIZE];

	buflen = _get_valuepair_total_len(name, value, 0);
	buf = get_namevalue_buf(name, value, 0);
	if (buf != NULL) {
		memset(temp_buf, 0, MAX_NLRCV_BUF_SIZE);
		if (netlink_send_mesg(WLCSM_MSG_NVRAM_SET, (char *)buf, buflen) == 0) {
			t_WLCSM_MSG_HDR *hdr = netlink_recv_mesg(temp_buf);
			/* kernel answers a rejected request with len 0 */
			if (hdr != NULL && hdr->type == WLCSM_MSG_NVRAM_SET && hdr->len) {
				ret = 0;
			}
		}
		free(buf);
	}
	return ret;
}

int common_nvram_kernel_get(const char *nvname, char *value, size_t size)
{
	int ret = -1;
	char temp_buf[MAX_NLRCV_BUF_SIZE] = {0};

	if (netlink_send_mesg(WLCSM_MSG_NVRAM_GET, (char *)nvname, strlen(nvname)+1) == 0)
	{
		t_WLCSM_MSG_HDR *hdr = netlink_recv_mesg(temp_buf);

		if (hdr != NULL && hdr->type == WLCSM_MSG_NVRAM_GET)
		{
			char *value_buf = NULL;
			char *payload = (char *)(hdr + 1);

			if (hdr->len) {
				t_WLCSM_NAME_VALUEPAIR *p;

				payload[hdr->len - 1] = '\0';
				p = _get_valuepair_value((t_WLCSM_NAME_VALUEPAIR *)payload);

				/* Validate intermediate pointer before reading its ->len */
				if ((char *)p >= payload &&
				    (char *)p + sizeof(int) <= payload + hdr->len) {
					value_buf = p->len ? p->value : NULL;
					if (value_buf < payload || value_buf >= payload + hdr->len)
						value_buf = NULL;
				}
			}

			if (value_buf != NULL)
			{
				if (strlen(value_buf) < size)
				{
					ret = 0;
					strncpy(value, value_buf, size - 1);
					value[size - 1] = '\0';  /* Ensure null termination */
				}
			}
		}
	}
	return ret;
}

int common_nvram_kernel_getall(const char *buf, size_t size)
{
	int ret = 0;
	t_WLCSM_MSG_HDR *hdr;
	int type = WLCSM_MSG_NVRAM_GETALL;
	char temp_buf[MAX_NLRCV_BUF_SIZE] = {0};
	int  msg_data[2];
	int len = 0, index = 0;

	if (!buf)
		return -1;

	memset((void*)buf, '\0', size);

	msg_data[0] = size;
	while (type != WLCSM_MSG_NVRAM_GETALL_DONE)
	{
		msg_data[1] = index;
		if (netlink_send_mesg(WLCSM_MSG_NVRAM_GETALL, (char *)msg_data,
			sizeof(msg_data)) == 0)
		{
			hdr = netlink_recv_mesg(temp_buf);
			if (!hdr)
			{
				ret = -1;
				break;
			}

			if (hdr->len == 0) break;

			type = hdr->type;
			if ((type == WLCSM_MSG_NVRAM_GETALL) ||
				(type == WLCSM_MSG_NVRAM_GETALL_DONE))
			{
				if ((size-len) > hdr->len)
				{
					memcpy((void*)buf, (char *)(hdr+1), hdr->len);
					buf += hdr->len;
					len += hdr->len;
					index++;
				}
				else
				{
					ret = -1;
					fprintf(stderr, "getall buf is not big enough!\n");
					break;
				}

			}
		}
	}
	return ret;
}

char * common_nvram_get_bitflag(const char *name, int bit)
{
	VALIDATE_BIT(bit);
	char *ptr = nvram_unf_get(name);
	unsigned long nvramvalue = 0;
	unsigned long bitflagvalue = 1;

	if (ptr) {
		bitflagvalue = bitflagvalue << bit;
		nvramvalue = strtoul(ptr, NULL, HEX_BASE);
		if (nvramvalue) {
			nvramvalue = nvramvalue & bitflagvalue;
		}
		free(ptr);
		return (nvramvalue ? "1" : "0");
	}
	return NULL;
}

int common_nvram_set_bitflag(const char *name, int bit, int value)
{
	VALIDATE_BIT_INT(bit);
	char nvram_val[CODE_BUFF];
	char *ptr = nvram_unf_get(name);
	unsigned long nvramvalue = 0;
	unsigned long bitflagvalue = 1;

	memset(nvram_val, 0, sizeof(nvram_val));

	if (ptr) {
		bitflagvalue = bitflagvalue << bit;
		nvramvalue = strtoul(ptr, NULL, HEX_BASE);
		if (value) {
			nvramvalue |= bitflagvalue;
		} else {
			nvramvalue &= (~bitflagvalue);
		}
		free(ptr);
	}
	snprintf(nvram_val, sizeof(nvram_val), "%lx", nvramvalue);
	return nvram_set(name, nvram_val);
}

#ifdef KERNEL_NVRAM_AUTO_SET

#define EXACT_MATCH(name, entry) \
	(strncmp((name), (entry), strlen(entry)) == 0)
#define PATTERN_MATCH(name, entry, out) \
	(sscanf((name), (entry), (out)) == 1)
#define BOTH_MATCHES(name, entry, out) \
	(EXACT_MATCH(name, entry) || PATTERN_MATCH(name, entry, out))

int match_kernel_nvram(const char *nvname)
{
	unsigned int i = 0;
	int ret = 0;
#if !defined(RDK_BUILD) || defined(MATCH_BOTH_PATTERNS)
	int item1;
#endif

	if (!nvname)
		return ret;

	while (kernel_nvram_prefix_table[i] != NULL)
	{
#ifdef MATCH_BOTH_PATTERNS
		if (BOTH_MATCHES(nvname, kernel_nvram_prefix_table[i], &item1))
#else
#ifdef RDK_BUILD
		if (EXACT_MATCH(nvname, kernel_nvram_prefix_table[i]))
#else
		if (PATTERN_MATCH(nvname, kernel_nvram_prefix_table[i], &item1))
#endif
#endif /* MATCH_BOTH_PATTERNS */
		{
			//printf("kernel nvram:%s matched!!\n", nvname);
			ret = 1;
			break;
		}
		i++;
		/* Prevent infinite loop if table is corrupted */
		if (i > sizeof(kernel_nvram_prefix_table)/sizeof(char*)) {
			break;
		}
	}
	return ret;
}
#endif /* KERNEL_NVRAM_AUTO_SET */

#define NVRAM_LINE_MAX NVRAM_MAX_VALUE_SIZE
/*
 * read from nvram files and populate it to the system
 */

int nvram_populate(char* file_name)
{
	int ret = 0;
	char *name, *value;
	char line_buffer[NVRAM_LINE_MAX];

	if (file_name)
	{
		FILE* fp = fopen(file_name, "r");
		if (fp)
		{
			while (fgets(line_buffer, NVRAM_LINE_MAX, fp) != NULL)
			{
				if (line_buffer[0] == '#')
					continue;
				value = line_buffer;
				name = strsep(&value, "=");
				if (name && value)
				{
					name = trim_str(name);
					value = trim_str(value);
					nvram_set(name, value);
				}
			}
			fclose(fp);
		}
		else
		{
			printf("Failed to open file: %s\n", file_name);
			ret = -1;
		}
	}
	else
	{
		printf("filename is NULL\n");
		ret = -1;
	}
	return ret;
}
