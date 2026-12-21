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

/*
 * Local Wifi Util
 */

#include <local_wl_util_priv.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <assert.h>

#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <sys/ioctl.h>

#include <linux/if_packet.h>

#include "cms_base64.h"
#include "cms_mem.h"
#include <cms_net.h>
#include "nvram_api.h"

//#include "inttypes.h"
#if 1
#include "802.11.h"
#include "802.11ax.h"
#else
#include "proto/802.11.h"
#include "proto/802.11ax.h"
#endif
#include "wlioctl_defs.h"
#include "wlioctl.h"
#include "wlioctl_utils.h"
#include "bcmutils.h"

#include <bcmwifi_channels.h>
#include <bcmwifi_rclass.h>
#include <bcmdevs.h>


#include "bcmevent.h"
#include "history.h"
#include "apmld.h"

#include "bcm_boardutils.h"
#include "genutil_bcmstdlib_s.h"
#include "genutil_validate.h"

extern int Get_last_mesh_mode();

#if 1
#ifndef dtoh32
#define dtoh32(i) (i)
#endif

#ifndef htod32
#define htod32(i) (i)
#endif

#ifndef dtoh16
#define dtoh16(i) (i)
#endif

#ifndef htod16
#define htod16(i) (i)
#endif

#define SSID_FMT_BUF_LEN (128)
#endif /* 1 */

/* A logged DISASSOC_IND only waits for its duplicate, which follows within
 * milliseconds. Entries that stay unpaired are dropped after
 * DUP_DISSOC_AGE_SEC, and the list never holds more than
 * DUP_DISSOC_MAX_ENTRIES, so unpaired events cannot grow it without bound.
 */
#define DUP_DISSOC_AGE_SEC		5
#define DUP_DISSOC_MAX_ENTRIES		64
static int Dup_dissoc_evt_cnt = 0;

/* Probe Requests are unauthenticated, so the number of distinct source MACs is
 * attacker controlled. At most UNASSOC_STA_MAX_ENTRIES unassociated STAs are
 * kept per radio between two drains of the list (CreateUnassocSTAList()).
 */
#define UNASSOC_STA_MAX_ENTRIES		256

/* Util */
static char* WLC_EVENT_STRING[WLC_E_LAST+1] = {[0 ... (WLC_E_LAST)] = "Unknown" };

static int lcwl_get_rclass_by_chanspec(bcmwifi_rclass_type_t type, chanspec_t chanspec,
		bcmwifi_rclass_opclass_t *rclass);

static LCWL_CACSTATUS_ENTRY *g_cac_status[MAX_LOCAL_RADIO_NUM] = { NULL };

static const char *dfs_cacstate_str[WL_DFS_CACSTATES] = {
	"IDLE",
	"PRE-ISM Channel Availability Check(CAC)",
	"In-Service Monitoring(ISM)",
	"Channel Switching Announcement(CSA)",
	"POST-ISM Channel Availability Check",
	"PRE-ISM Ouf Of Channels(OOC)",
	"POST-ISM Out Of Channels(OOC)"
};
static LCWL_CAC_CAP_CACHE g_cac_cap_cache[MAX_LOCAL_RADIO_NUM] = {0x00};

extern int wl_ioctl(char *name, int cmd, void *buf, int len);
extern int wl_iovar_setbuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr,
                           int buflen);
extern int wl_iovar_getbuf(char *ifname, char *iovar, void *param, int paramlen, void *bufptr,
                           int buflen);
extern int wl_iovar_get(char *ifname, char *iovar, void *bufptr, int buflen);
extern int wl_probe(char *name);
extern int dhd_probe(char *name);

/* get all wl interfaces */
int lcwlu_get_intf_list(Local_wifi_context *lwifi_p)
{
	static const char *cli_cmd = "grep -e '^\\s*wl[0-9]' /proc/net/dev 2>/dev/null";
	int ret = RET_FAIL;
	FILE *fp = NULL;
	size_t line_sz = 0;
	char *line_str = NULL;
	ssize_t nread = 0;
	int scan_arg_cnt = 0;
	char devname[LEN_MIN]  = {0};

	if (!lwifi_p)
		return ret;

	if (!LIST_IS_EMPTY(&(lwifi_p->intf_list)))
		return ret;

	fp = popen(cli_cmd, "r");
	if (fp == NULL)
	{
		return ret;
	}

	while ((nread = getline(&line_str, &line_sz, fp)) != (-1))
	{
		if (line_str)
		{
			/*
			* Example of the line_str:
			* "   wl0:       0       0    0    0    0   840          0         0
			*      6613      27    0    0    0     0       0          0"
			*/
			scan_arg_cnt = sscanf(line_str, "%*[ ]%[^:]", devname);
			if (scan_arg_cnt)
			{
				if (lcwl_is_wlintf(devname) != 0x00)
				{
					LCWL_INTF_ENTRY *intf = NULL;
					intf = malloc(sizeof(LCWL_INTF_ENTRY));
					bzero(intf, sizeof(LCWL_INTF_ENTRY));
					INIT_LIST_HEAD(intf->sta_list);
					(void)strlcpy(intf->devname, devname,
							sizeof(intf->devname));
					//DEBUG("######## dev:%s", intf->devname);
					list_add_tail(&(lwifi_p->intf_list), &(intf->hook));
				}
			}
		}
	}

	if (line_str)
		free(line_str);

	if (fp != NULL)
		pclose(fp);

	return ret;
}

int lcwl_get_band(char *ifname, void* outbuf, int len)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname && outbuf)
	{
		snprintf(cli, sizeof(cli), "wl -i %s band", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### %s", buf);
			snprintf(outbuf, len, buf);
		}
	}
	return ret;
}

int lcwl_get_macAddrStr(char *ifname, void* outbuf)
{
	int i = 0;
	char *macAddr = (char*)outbuf;

	cmsNet_getMacAddrStringByIfname(ifname, macAddr);

	for (i = 0; i < MAC_STR_LEN; i++)
	{
		macAddr[i] = toupper(macAddr[i]);
	}
	macAddr[MAC_STR_LEN] = '\0';
	return RET_OK;
}

// Caller has to free the output buffer
int lcwl_macAddrStrToB64Encoded(char *macAddr, void** outbuf)
{
	char *b64_mac = NULL;
	unsigned char mac_byte[MAC_LEN] = {0};

	if (!macAddr)
		return RET_FAIL;

	sscanf(macAddr, "%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
	                (unsigned char *)&(mac_byte[0]),
	                (unsigned char *)&(mac_byte[1]),
	                (unsigned char *)&(mac_byte[2]),
	                (unsigned char *)&(mac_byte[3]),
	                (unsigned char *)&(mac_byte[4]),
	                (unsigned char *)&(mac_byte[5]));
	cmsB64_encode((unsigned char*)mac_byte, MAC_LEN, &b64_mac);
	*outbuf = (void*)b64_mac;
	return RET_OK;
}

/* BSS INFO */
int lcwl_get_bssid(char *ifname, void* outbuf, int len)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname && outbuf)
	{
		snprintf(cli, sizeof(cli), "wl -i %s bssid", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### %s", buf);
			snprintf(outbuf, len, buf);
		}
	}

	return ret;
}


int lcwl_get_ssid(unsigned char *ifname, void* outbuf, int len)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname && outbuf)
	{
		snprintf(cli, sizeof(cli), "wl -i %s ssid", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### %s", buf);
			snprintf(outbuf, len, buf);
		}
	}
	return ret;
}


int lcwl_is_up(char *ifname, uint8_t *up)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s isup", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			if (buf[0] == '1')
			{
				*up = 1;
			}
			else if (buf[0] == '0')
			{
				*up = 0;
			}
		}
	}
	return ret;
}

int lcwl_is_bss_up(char *ifname, uint8_t *up)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s bss", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			if (strncmp(buf, "up", 2) == 0)
			{
				*up = 1;
			}
			else if (strncmp(buf, "down", 4) == 0)
			{
				*up = 0;
			}
		}
	}
	return ret;
}

int lcwl_is_ap(unsigned char *ifname, uint8_t *ap)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s ap", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			if (buf[0] == '1')
			{
				*ap = 1;
			}
			else if (buf[0] == '0')
			{
				*ap = 0;
			}
		}
	}
	return ret;
}

int lcwl_is_ap_checked_by_nvram(char *ifname, int *ap)
{
	char *mode = NULL;
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		*ap = 0;

		snprintf(buf, sizeof(buf), "%s_mode", ifname);

		if ((mode = nvram_unf_get(buf)))
		{
			if (strcmp(mode, "ap") == 0)
			{
				*ap = 1;
			}
			free(mode);
		}
		ret = RET_OK;
	}
	return ret;
}

static int fill_bss_info(char *ifname, LCWL_BSS_INFO *info)
{
	int ret = RET_OK;
	struct ether_addr bssid;
	wl_bss_info_v109_1_t *bi;
	char buf[WLC_IOCTL_MAXLEN];

	if (info == NULL || ifname == NULL)
		return RET_FAIL;

	if ((ret = wl_ioctl(ifname, WLC_GET_BSSID, &bssid, ETHER_ADDR_LEN)) == 0) {
		*(uint32*)buf = (WLC_IOCTL_MAXLEN);
		if ((ret = wl_ioctl(ifname, WLC_GET_BSS_INFO, buf, WLC_IOCTL_MAXLEN)) < 0)
			return ret;

		bi = (wl_bss_info_v109_1_t*)(buf + 4);
		if ((bi->version) == WL_BSS_INFO_VERSION ||
			(bi->version) == LEGACY2_WL_BSS_INFO_VERSION ||
			(bi->version) == LEGACY_WL_BSS_INFO_VERSION) {
			(void)strlcpy(info->SSID, (char*)bi->SSID, sizeof(info->SSID));
			snprintf(info->BSSID, sizeof(info->BSSID), "%02X:%02X:%02X:%02X:%02X:%02X",
				((unsigned char *)&(bi->BSSID))[0],
				((unsigned char *)&(bi->BSSID))[1],
				((unsigned char *)&(bi->BSSID))[2],
				((unsigned char *)&(bi->BSSID))[3],
				((unsigned char *)&(bi->BSSID))[4],
				((unsigned char *)&(bi->BSSID))[5]);
			ret = RET_OK;
		}
		else {
			fprintf(stderr, "Sorry, your driver has bss_info_version %d "
				"but this program supports only versions "
				"%d, %d, and %d.\n",
				bi->version, WL_BSS_INFO_VERSION,
				LEGACY2_WL_BSS_INFO_VERSION,
				LEGACY_WL_BSS_INFO_VERSION);
			ret = RET_FAIL;
		}
	}
	else
		ret = RET_FAIL;

	return ret;
}

static int fill_bss_counters(const char *ifname, LCWL_BSS_INFO* info)
{
	char line[BUFLEN_1024] = {0};
	char buf[BUFLEN_1024] = {0};
	char dummy[BUFLEN_64] = {0};
	int count = 0;

	u_int64_t rxByte = 0, rxMultiByte = 0, rxPacketUni = 0, rxPacketBcast = 0;
	u_int64_t txByte = 0, txMultiByte = 0, txPacketUni = 0, txPacketBcast = 0;
	//u_int64_t rxPacket = 0, txPacket = 0;
	char strRxByte[LEN_MIN] = {0}, strRxPacket[LEN_MIN] = {0};
	char strRxMultiByte[LEN_MIN] = {0}, strRxPacketUni[LEN_MIN] = {0},
		strRxPacketBcast[LEN_MIN] = {0};
	char strTxByte[LEN_MIN] = {0}, strTxPacket[LEN_MIN] = {0};
	char strTxMultiByte[LEN_MIN] = {0}, strTxPacketUni[LEN_MIN] = {0},
		strTxPacketBcast[LEN_MIN] = {0};

	if (info == NULL || ifname == NULL)
		return RET_FAIL;

	FILE* fs = fopen("/proc/net/dev_extstats", "r");
	if (fs == NULL)
		return RET_FAIL;

	// find interface
	while (fgets(line, sizeof(line), fs)) {
		char *pcDevNameStart = NULL, *pChar = NULL;
		/* read pass 2 header lines */
		if (count++ < 2)
			continue;

		/* normally line will have the following example value
		 * "eth0: 19140785 181329 0 0 0 0 0 0 372073009 454948 0 0 0 0 0 0"
		 * but when the number is too big then line will have the following example value
		 * "eth0:19140785 181329 0 0 0 0 0 0 372073009 454948 0 0 0 0 0 0"
		 * so to make the parsing correctly, the following codes are added
		 * to insert space between ':' and number
		 */
		pChar = strchr(line, ':');
		if (pChar != NULL)
			pChar++;

		if (pChar != NULL && isdigit(*pChar)) {
			(void)strlcpy(buf, pChar, sizeof(buf));
			*pChar = ' ';
			*(++pChar) = '\0';
			(void)strlcat(line, buf, sizeof(line));
		}

		/* Find and test the interface name to see if it's the one we want.
		 * If so, then store statistic values.
		 */
		pcDevNameStart = strstr(line, ifname);
		if ((pcDevNameStart != NULL) && *(pcDevNameStart + strlen(ifname)) == ':') {
			sscanf(line, "%s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s "
				"%s %s %s %s %s",
				dummy, strRxByte, strRxPacket, dummy, dummy, dummy, dummy, dummy,
				dummy, strTxByte, strTxPacket, dummy, dummy, dummy, dummy, dummy,
				dummy, dummy, strRxMultiByte, strTxMultiByte, strRxPacketUni,
				strTxPacketUni, strRxPacketBcast, strTxPacketBcast, dummy);
			/* Interface found - break out of while() loop */
			break;
		} /* ifname */
	} /* while */
	fclose(fs);

	rxByte = strtoull(strRxByte, NULL, 10);
	txByte = strtoull(strTxByte, NULL, 10);
	rxMultiByte = strtoull(strRxMultiByte, NULL, 10);
	txMultiByte = strtoull(strTxMultiByte, NULL, 10);
	//rxPacket = strtoull(strRxPacket, NULL, 10);
	//txPacket = strtoull(strTxPacket, NULL, 10);
	rxPacketUni = strtoull(strRxPacketUni, NULL, 10);
	txPacketUni = strtoull(strTxPacketUni, NULL, 10);
	rxPacketBcast = strtoull(strRxPacketBcast, NULL, 10);
	txPacketBcast = strtoull(strTxPacketBcast, NULL, 10);

	info->MulticastBytesReceived = rxMultiByte;
	info->MulticastBytesSent = txMultiByte;

	if ((rxPacketUni+rxPacketBcast) > 0) {
		info->UnicastBytesReceived =
			((rxByte-rxMultiByte)/(rxPacketUni+rxPacketBcast)) * rxPacketUni;
		info->BroadcastBytesReceived =
			((rxByte-rxMultiByte)/(rxPacketUni+rxPacketBcast)) * rxPacketBcast;
	} else {
		info->UnicastBytesReceived = 0;
		info->BroadcastBytesReceived = 0;
	}

	if ((txPacketUni+txPacketBcast) > 0) {
		info->UnicastBytesSent =
			((txByte-txMultiByte)/(txPacketUni+txPacketBcast)) * txPacketUni;
		info->BroadcastBytesSent =
			((txByte-txMultiByte)/(txPacketUni+txPacketBcast)) * txPacketBcast;
	} else {
		info->UnicastBytesSent = 0;
		info->BroadcastBytesSent = 0;
	}
	return RET_OK;
}

static void get_ac_params(const char *buf, void* obuf, int obuf_sz)
{
	u_int8_t  aci = 0, ecw = 0;
	u_int16_t txop = 0;
	u_int32_t ac_params = 0;
	char *b64_ptr = NULL;
	char *p = NULL;

	if (buf && obuf)
	{
		if ((p = strstr(buf, "ACI ")) != NULL)
			sscanf(p+4, "%hhx", &aci);

		if ((p = strstr(buf, "ECW ")) != NULL)
			sscanf(p+4, "%hhx", &ecw);

		if ((p = strstr(buf, "TXOP ")) != NULL)
			sscanf(p+5, "%hx", &txop);

		ac_params = aci | (ecw << 8) | (txop << 16);
		cmsB64_encode((unsigned char*)&ac_params, 4, &b64_ptr);
		snprintf((char*)obuf, obuf_sz, "%s", b64_ptr);
		cmsMem_free(b64_ptr);
	}
}

static int fill_bss_ac_params(const char *ifname, LCWL_BSS_INFO* info)
{
	char cmd_buf[BUFLEN_64] = {0};
	char buf[BUFLEN_1024] = {0};
	int ret = RET_OK;
	FILE *fp = NULL;

	memset(info->EstServiceParametersBE, 0, sizeof(info->EstServiceParametersBE));
	memset(info->EstServiceParametersBK, 0, sizeof(info->EstServiceParametersBK));
	memset(info->EstServiceParametersVI, 0, sizeof(info->EstServiceParametersVI));
	memset(info->EstServiceParametersVO, 0, sizeof(info->EstServiceParametersVO));

	snprintf(cmd_buf, sizeof(cmd_buf), "wl -i %s wme_ac ap 2>/dev/null", ifname);

	if ((fp = popen(cmd_buf, "r")) == NULL)
		return -1;

	while (fgets(buf, BUFLEN_1024, fp) != NULL)
	{
		if (strstr(buf, "AC_BE:") != NULL)
			get_ac_params(buf, info->EstServiceParametersBE,
				sizeof(info->EstServiceParametersBE));
		else if (strstr(buf, "AC_BK:") != NULL)
			get_ac_params(buf, info->EstServiceParametersBK,
				sizeof(info->EstServiceParametersBK));
		else if (strstr(buf, "AC_VI:") != NULL)
			get_ac_params(buf, info->EstServiceParametersVI,
				sizeof(info->EstServiceParametersVI));
		else if (strstr(buf, "AC_VO:") != NULL)
			get_ac_params(buf, info->EstServiceParametersVO,
				sizeof(info->EstServiceParametersVO));
	}

	pclose(fp);
	return ret;
}

int lcwl_bss_info(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf)
{
	int ret = RET_FAIL;
	LCWL_BSS_INFO* bssinfo = NULL;
	uint8_t is_up = 0;

	bssinfo = calloc(1, sizeof(LCWL_BSS_INFO));
	if (bssinfo == NULL)
		return ret;

	if (fill_bss_info(intf->devname, bssinfo) != RET_OK)
	{
		free(bssinfo);
		return ret;
	}

	// fill Enabled
	ret = lcwl_is_bss_up(intf->devname, &is_up);
	if (ret != RET_OK)
	{
		ERROR("lcwl_is_up() returns error!");
		bssinfo->Enabled = 0;
	}
	else
	{
		bssinfo->Enabled = is_up;
	}

	fill_bss_counters(intf->devname, bssinfo);
	fill_bss_ac_params(intf->devname, bssinfo);
	intf->bss_info = bssinfo;
	return RET_OK;
}

int lcwl_get_max_num_of_op_classes(bcmwifi_rclass_type_t type, int *num_of_op_classes)
{
	int ret = RET_OK;
	const bcmwifi_rclass_info_t *rcinfo = NULL;
	int rct_len = 0;

	if (!num_of_op_classes)
	{
		ERROR("Invalid input parameters");
		return RET_FAIL;
	}
	else
	{
		rct_len = bcmwifi_rclass_info_iter_start(type, &rcinfo);
		*num_of_op_classes = rct_len;
		DEBUG("max_op_classes = %d \n", *num_of_op_classes);
	}

	return ret;
}

int lcwl_get_supported_op_classes(char *ifname,
	LCWL_CAPABLE_OP_CLASSES *cap_op_class, uint8_t max_num_op_class) {
	int ret = RET_OK;
	char ioctl_string[256] = "chanspec_txpwr_max";
	uint8_t * ioctl_buf = NULL;
	wl_chanspec_txpwr_max_t *chanspec_txpwr_max_list = NULL;
	wl_chanspec_txpwr_max_t params = {0};
	uint32_t i = 0, j = 0, k = 0, l = 0;
	LCWL_OP_CLASS *op_classes = NULL;
	int num_op_class = 0;
	wl_uint32_list_t *chanlist;
	int chanlist_req_len =
		OFFSETOF(wl_uint32_list_t, element) + (sizeof(chanlist->element[0]) * MAXCHANNEL);

	if (ifname == NULL || cap_op_class == NULL || max_num_op_class == 0) {
		ERROR("Invalid input parameters");
		return RET_FAIL;
	}

	op_classes = cap_op_class->op_classes;
	if (op_classes == NULL) {
		ERROR("Invalid input parameters: op_classes is NULL");
		return RET_FAIL;
	}
	cap_op_class->num_of_op_class = 0;

/* comment out this block of codes since iovar chanspec_txpwr_max is supported for 6715 now */
#if 0 //stop chanspec_txpwr_max on BCM6715
	{
	unsigned int chipid = 0x00;

	if (RET_OK == lcwl_get_chipid(ifname, &chipid))
	{
		NOTICE("== intf:%s chipid:0x%X ==", ifname, chipid);

		switch (chipid)
		{
			case BCM6715_CHIP_ID:
				NOTICE("skip chanspec_txpwr_max for dhd:%s chipid:0x%X",
					ifname, chipid);
				return RET_FAIL;
				break;

			default:
				break;
		}
	}
	}
#endif /* 0 */

	ioctl_buf = (uint8_t *)calloc(1, WLC_IOCTL_MAXLEN);
	if (!ioctl_buf) {
		ERROR("ioctl buffer allocation failed");
		return RET_FAIL;
	}

	chanlist = (wl_uint32_list_t *)calloc(1, chanlist_req_len);
	if (!chanlist) {
		ERROR("chanlist buffer allocation failed");
		free(ioctl_buf);
		return RET_FAIL;
	}

	params.ver = htod16(WL_CHANSPEC_TXPWR_MAX_VER);
	params.len = htod16(WL_CHANSPEC_TXPWR_MAX_LEN);
	params.count = htod32(1);

	ret = wl_iovar_getbuf(ifname, "chanspec_txpwr_max", &params,
		sizeof(wl_chanspec_txpwr_max_t), ioctl_buf, WLC_IOCTL_MAXLEN);
	if (ret < 0)
	{
	    ERROR("WLC_GET_VAR:%s failed, error = %d\n", ioctl_string, ret);
	    free(ioctl_buf);
	    free(chanlist);
	    return RET_FAIL;
	}
	else
	{
	    ret = RET_FAIL;
	    chanspec_txpwr_max_list = (wl_chanspec_txpwr_max_t *)ioctl_buf;
	    if (chanspec_txpwr_max_list)
	    {
	        if (chanspec_txpwr_max_list->ver == WL_CHANSPEC_TXPWR_MAX_VER)
	        {
	            for (i = 0, k = 0; i < chanspec_txpwr_max_list->count; i++)
	            {
	                uint8_t rclass = 0;

	                lcwl_get_rclass_by_chanspec(BCMWIFI_RCLASS_TYPE_GBL,
	                    chanspec_txpwr_max_list->txpwr[i].chanspec, &rclass);
	                for (j = 0; j < max_num_op_class; j++)
	                {
	                    if (rclass == op_classes[j].op_class) {
	                        break;
	                    }
	                }
	                if (j == max_num_op_class)
	                {
	                    if (k >= max_num_op_class) {
	                        ERROR("op_classes overflow: k=%u max=%u", k, max_num_op_class);
	                        break;
	                    }
	                    op_classes[k].op_class = rclass;
	                    op_classes[k].max_txPower =
	                        chanspec_txpwr_max_list->txpwr[i].txpwr_max/4;
	                    op_classes[k].channels[op_classes[k].num_of_opChannels] =
	                        CHSPEC_CHANNEL(chanspec_txpwr_max_list->txpwr[i].chanspec);
	                    op_classes[k].num_of_opChannels++;
	                    k++;
	                }
	                else
	                {
	                    for (l = 0; l < op_classes[j].num_of_opChannels; l++)
	                    {
	                        if (op_classes[j].channels[l] ==
	                            CHSPEC_CHANNEL(chanspec_txpwr_max_list->txpwr[i].chanspec))
	                        {
	                            break;
	                        }
	                    }
	                    if (l == op_classes[j].num_of_opChannels)
	                    {
	                        op_classes[j].channels[op_classes[j].num_of_opChannels] =
	                            CHSPEC_CHANNEL(chanspec_txpwr_max_list->txpwr[i].chanspec);
	                        op_classes[j].num_of_opChannels++;
	                    }
	                }
	            }

	            num_op_class = cap_op_class->num_of_op_class = k;
	            for (i = 0; i < num_op_class; i++)
	            {
	                bzero(chanlist, chanlist_req_len);
	                chanlist->count = MAXCHANNEL;
	                bcmwifi_rclass_get_chanlist("GBL", op_classes[i].op_class, chanlist);
	                for (j = 0; j < chanlist->count; j++) {
	                    for (k = 0; k < op_classes[i].num_of_opChannels; k++) {
	                        if (op_classes[i].channels[k] == (uint8_t)chanlist->element[j]) {
	                            break;
	                        }
	                    }
	                    if (k == op_classes[i].num_of_opChannels) {
	                        op_classes[i].non_opChannels[op_classes[i].num_of_non_opChannels] =
	                            (uint8_t)chanlist->element[j];
	                        op_classes[i].num_of_non_opChannels++;
	                    }
	                }
	            }

	            for (i = 0; i < num_op_class; i++) {
	                DEBUG("op_class %d", op_classes[i].op_class);
	                DEBUG("operating channels %d ", op_classes[i].num_of_opChannels);
	                for (j = 0; j < op_classes[i].num_of_opChannels; j++) {
	                    DEBUG("%d", op_classes[i].channels[j]);
	                }
	                DEBUG("non operating channels %d", op_classes[i].num_of_non_opChannels);
	                for (j = 0; j < op_classes[i].num_of_non_opChannels; j++) {
	                    DEBUG("%d", op_classes[i].non_opChannels[j]);
	                }
	            }

	            ret = RET_OK;
	        }
	        else
	        {
	            ERROR("incorrect version of chanspec_txpwr_max: %d",
	                chanspec_txpwr_max_list->ver);
	        }
	    }
	    else
	    {
	        ERROR("ioctl_buf is null");
	    }
	}
	free(ioctl_buf);
	free(chanlist);
	return ret;
}

static LCWL_CAPABLE_OP_CLASSES_CACHE g_op_class_cache[MAX_LOCAL_RADIO_NUM] = {0x00};

int lcwl_get_capable_op_classes(char *ifname, LCWL_CAPABLE_OP_CLASSES *cap_op_class)
{
	int ret = RET_FAIL;
	int i = 0;
	int hit = 0;
	int max_num_of_op_class = 0;
	LCWL_CAPABLE_OP_CLASSES_CACHE *cache_ptr = NULL;
	LCWL_CAPABLE_OP_CLASSES_CACHE *iter = NULL;
	char curr_band[LEN_MIN] = "";

	if (ifname == NULL) {
		ERROR("Invalid input parameters");
		return RET_FAIL;
	}

	lcwl_get_band(ifname, curr_band, LEN_MIN);

	for (i = 0; i < MAX_LOCAL_RADIO_NUM; i++)
	{
		iter = &(g_op_class_cache[i]);

		if (iter)
		{
			if (!strncmp(iter->ifname, ifname, strlen(ifname)))
			{ //found slot
				cache_ptr = iter;

				//Check current band match with cache or not
				if (!strncmp(iter->band, curr_band, strlen(curr_band)))
				{
					hit = 1;
					DEBUG("hit=%d !!", hit);
				}
				break;
			}

			if (cache_ptr == NULL && strlen(iter->ifname) == 0)
			{ //Find first empty slot for new cache
				cache_ptr = iter;
			}
		}
	}

	DEBUG("hit=%d cache_ptr=%p !!", hit, cache_ptr);

	if (hit != 1 && cache_ptr != NULL)
	{
		//cache not ready, perform cache update

		if (cache_ptr->cap_op_class.op_classes)
		{ //Release old cache
			free(cache_ptr->cap_op_class.op_classes);
			cache_ptr->cap_op_class.op_classes = NULL;
		}

		(void)strlcpy(cache_ptr->ifname, ifname, sizeof(cache_ptr->ifname));
		(void)strlcpy(cache_ptr->band, curr_band, sizeof(cache_ptr->band));

		lcwl_get_max_num_of_op_classes(BCMWIFI_RCLASS_TYPE_GBL, &max_num_of_op_class);

		cache_ptr->cap_op_class.op_classes =
			(LCWL_OP_CLASS*)malloc(sizeof(LCWL_OP_CLASS)*max_num_of_op_class);
		bzero(cache_ptr->cap_op_class.op_classes,
			sizeof(LCWL_OP_CLASS) * max_num_of_op_class);

		DEBUG("cache_ptr: ifname:%s max_opclass:%d op_classes:%p",
			cache_ptr->ifname, max_num_of_op_class, cache_ptr->cap_op_class.op_classes);

		if (RET_OK == lcwl_get_supported_op_classes(ifname, &(cache_ptr->cap_op_class),
				max_num_of_op_class))
		{
			hit = 1;
			NOTICE("Update cache   ok hit=%d !!", hit);
		} else
		{
			NOTICE("Update cache fail hit=%d !!", hit);
		}
	}

	DEBUG("cache_ptr=%p hit=%d", cache_ptr, hit);

	if ((hit == 1) && cache_ptr)
	{
		//cache ready, retrieve data from cache
		unsigned int op_classes_sz = 0;
		op_classes_sz = (sizeof(LCWL_OP_CLASS)*(cache_ptr->cap_op_class.num_of_op_class));
		cap_op_class->op_classes = (LCWL_OP_CLASS*)malloc(op_classes_sz);
		(void)memcpy_s(cap_op_class->op_classes, op_classes_sz,
				cache_ptr->cap_op_class.op_classes, op_classes_sz);
		cap_op_class->num_of_op_class = cache_ptr->cap_op_class.num_of_op_class;

		NOTICE("retrieve cache hit=%d band:%s num_of_op_class:%d sz:%d ",
			hit, cache_ptr->band, cap_op_class->num_of_op_class, op_classes_sz);

		ret = RET_OK;
	}

	return ret;
}


int lcwl_get_tx_power(char *ifname, int32_t *tx_pwr)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	int32_t txpwr, temp_txpwr;
	bool override = FALSE;
	int divquo, divrem;
	bool neg;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s qtxpower", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%d ", &txpwr);
			override = ((txpwr & WL_TXPWR_OVERRIDE) != 0);
			txpwr &= ~WL_TXPWR_OVERRIDE;
			temp_txpwr = txpwr & 0xff;

			divquo = DIV_QUO(temp_txpwr, 4);
			divrem = DIV_REM(temp_txpwr, 4);
			neg = (divrem < 0) || (divquo < 0);
			divrem = ABS(divrem);
			divquo = ABS(divquo);

			DEBUG("TxPower is %d qdbm, %s%d.%d dbm, Override is %s\n",
				temp_txpwr, neg ? "-" : "", divquo, divrem,
				override ? "On" : "Off");

			*tx_pwr = (neg) ? (-1 * divquo) : (divquo);
		}
	}
	return ret;
}

int lcwl_get_curr_op_class(char *ifname, LCWL_CHANNEL_STATS *chanim_stat,
	LCWL_CURR_OP_CLASS *opClass)
{
	int ret = RET_OK;

	if (ifname && chanim_stat && opClass)
	{
		lcwl_get_tx_power(ifname, &(opClass->txPower));

		lcwl_get_rclass_by_chanspec(BCMWIFI_RCLASS_TYPE_GBL, chanim_stat->chanspec,
			&(opClass->opClass));

		opClass->channel = CHSPEC_CHANNEL(chanim_stat->chanspec);
	}
	return ret;
}

int lcwl_get_chanim_stats(char *ifname, LCWL_CHANNEL_STATS *chanim_stat)
{
	char cli[LEN_MIN] = {0};
	char buf[256] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s chanim_stats", ifname);
		if ((ret = util_runcli(cli, buf, 256)) == RET_OK)
		{
			char *line_str = NULL;
			int ver = 0;
			int line_num = 1;
			char *saveptr = NULL;

			DEBUG("#### buf=[%s]", buf);
			line_str = strtok_r(buf, "\n", &saveptr);
			while (line_str)
			{
				char chanspec_str[LEN_MIN] = {0};
				switch (line_num)
				{
					case 1:
						// first line would be like "version: 3"
						sscanf(line_str, "version: %d", &ver);
						if (ver < 3 || ver > 4)
						{
							ERROR("only support chanim_stats below V4, "
								"but you are V%d", ver);
							return ret;
						}
						break;

					case 2:
						// skip the second line
						break;

					case 3:
						if (ver == 3)
						{
//chanspec tx inbss obss nocat nopkt doze txop goodtx badtx glitch badplcp knoise idle timestamp
//0x1006  3     0     2    1     1    0    97    0      0      0     1      -101   100  76599601
	sscanf(line_str, "%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%hhd\t%hhu\t%u",
		chanspec_str, &chanim_stat->tx, &chanim_stat->ibss, &chanim_stat->obss,
		&chanim_stat->nocat, &chanim_stat->nopkt, &chanim_stat->doze, &chanim_stat->txop,
		&chanim_stat->goodtx, &chanim_stat->badtx, &chanim_stat->glitchcnt,
		&chanim_stat->badplcp, &chanim_stat->bgnoise, &chanim_stat->chan_idle,
		&chanim_stat->timestamp);

							chanim_stat->chanspec =
								(uint32_t)strtoull(chanspec_str,
									NULL, 16);
#if 0
							ERROR("0x%x %u %u %u %u %u %u %u %u %u %u "
								"%u %d %u %d",
								chanim_stat->chanspec,
								chanim_stat->tx,
								chanim_stat->ibss,
								chanim_stat->obss,
								chanim_stat->nocat,
								chanim_stat->nopkt,
								chanim_stat->doze,
								chanim_stat->txop,
								chanim_stat->goodtx,
								chanim_stat->badtx,
								chanim_stat->glitchcnt,
								chanim_stat->badplcp,
								chanim_stat->bgnoise,
								chanim_stat->chan_idle,
								chanim_stat->timestamp);
#endif /* 0 */
						} else if (ver == 4)
						{
							uint8_t chan_busy; /* normalized as 0~100 */

							//version: 4
//chanspec tx inbss obss nocat nopkt doze txop goodtx badtx glitch badplcp knoise idle busy
// timestamp
//149/80   1   0     20   7     1     0    65    1     0     15      14     -88    65   28
// 71430656
	sscanf(line_str, "%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%hhd\t%hhu\t%hhu\t%u",
		chanspec_str, &chanim_stat->tx, &chanim_stat->ibss, &chanim_stat->obss,
		&chanim_stat->nocat, &chanim_stat->nopkt, &chanim_stat->doze, &chanim_stat->txop,
		&chanim_stat->goodtx, &chanim_stat->badtx, &chanim_stat->glitchcnt,
		&chanim_stat->badplcp, &chanim_stat->bgnoise, &chanim_stat->chan_idle,
		&chan_busy, &chanim_stat->timestamp);

							chanim_stat->chanspec =
							    (uint16_t)wf_chspec_aton(chanspec_str);
						}
						break;

					default:
						break;
				}

				line_num++;
				line_str  = strtok_r(NULL, "\n", &saveptr);
			}
		}
	}
	return ret;
}

int lcwl_get_tx_bfr_cap(char *ifname, u_int32_t *tx_bfr_cap)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	u_int32_t cap;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s txbf_bfr_cap", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%u", &cap);
			*tx_bfr_cap = cap;
		}
	}
	return ret;
}

int lcwl_get_tx_bfe_cap(char *ifname, u_int32_t *tx_bfe_cap)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	u_int32_t cap;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s txbf_bfe_cap", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%u", &cap);
			*tx_bfe_cap = cap;
		}
	}
	return ret;
}

int lcwl_get_txchain(char *ifname, u_int32_t *txchain)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	u_int32_t chain = 0x0;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s txchain", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%u", &chain);
			*txchain = chain;
		}
	}
	return ret;
}

int lcwl_get_rxchain(char *ifname, u_int32_t *rxchain)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	u_int32_t chain = 0x0;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s rxchain", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%u", &chain);
			*rxchain = chain;
		}
	}
	return ret;
}

int lcwl_get_he_features(char *ifname, u_int32_t *he_features)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_128] = {0};
	int ret = RET_FAIL;
	u_int32_t features;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s he features", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_128)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			sscanf(buf, "%u", &features);
			*he_features = features;
		}
	}
	return ret;
}

int lcwl_get_he_muedca(char *ifname, u_int8_t *muedca)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_1024] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s he muedca", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_1024)) == RET_OK)
		{
			DEBUG("#### buf=[%s]", buf);
			*muedca = 1;
		}
		else
			*muedca = 0;
	}
	return ret;
}

int lcwl_get_he_sr(char *ifname, u_int8_t *sr)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_1024] = {0};
	int ret = RET_FAIL;

	*sr = 0;
	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s he sr", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_1024)) == RET_OK)
		{
			if (strstr(buf, "Enabled") != NULL)
					*sr = 1;
		}
	}
	return ret;

}

int lcwl_get_country(char *ifname, char *out_buff, int out_buff_size)
{
	char cli[LEN_MIN] = {0};
	char buf[BUFLEN_1024] = {0};
	int ret = RET_OK;

	if (ifname && out_buff)
	{
		snprintf(cli, sizeof(cli), "wl -i %s country", ifname);
		if ((ret = util_runcli(cli, buf, BUFLEN_1024)) == RET_OK)
		{
			DEBUG("%s", buf);
			if (sscanf(buf, "%s ", buf) == 1)
			{
				snprintf(out_buff, out_buff_size, "%s", buf);
			}
		}
	}
	return ret;

}

int lcwl_get_driver_capability(char *ifname, char* out_buff, int out_buff_size)
{
	return wl_iovar_get(ifname, "cap", out_buff, out_buff_size);
}
int lcwl_get_is_edcrs_eu(char *ifname, int *is_edcrs_eu)
{
	return wl_iovar_get(ifname, "is_edcrs_eu", is_edcrs_eu, sizeof(*is_edcrs_eu));
}

static int get_he_nss_count(wl_bss_info_v109_1_t *bi)
{
	uint16 *he_mcsmap;
	int i, j, nss = 0;
	uint rx_mcs, tx_mcs;
	uint16 he_txmcsmap, he_rxmcsmap;

	if (bi->he_neg_bw80_tx_mcs != 0xffff) {
		/* Negotiated HE MCS */
		he_mcsmap = &bi->he_neg_bw80_tx_mcs;
	} else {
		/* Supported HE MCS */
		he_mcsmap = &bi->he_sup_bw80_tx_mcs;
	}

	for (i = 0; i < 3; i++)
	{
		// i = 0 : "20/40/80 MHz"
		// i = 1 : "160 MHz"
		// i = 2 : "80+80 MHz"

		/* get he bw80, bw160, bw80p80 tx mcs from mcsset[0], mcsset[2], and mcsset[4] */
		he_txmcsmap = (he_mcsmap[i * 2]);
		/* get he bw80, bw160, bw80p80 rx mcs from mcsset[1], mcsset[3], and mcsset[5] */
		he_rxmcsmap = (he_mcsmap[(i * 2) + 1]);

		for (j = 1; j <= HE_CAP_MCS_MAP_NSS_MAX; j++)
		{
			tx_mcs = HE_CAP_MAX_MCS_NSS_GET_MCS(j, he_txmcsmap);
			rx_mcs = HE_CAP_MAX_MCS_NSS_GET_MCS(j, he_rxmcsmap);

			if ((tx_mcs != HE_CAP_MAX_MCS_NONE) ||
				(rx_mcs != HE_CAP_MAX_MCS_NONE))
			{
				nss = j;
			}
		}
	}
	DEBUG("HE NSS=%d", nss);
	return nss;
}

static int get_vht_nss_count(wl_bss_info_v109_1_t *bi)
{
	int i;
	uint mcs, rx_mcs;
	int nss = 0;

	if (bi->vht_mcsmap)
	{
		/* Negotiated VHT MCS */
		for (i = 1; i <= VHT_CAP_MCS_MAP_NSS_MAX; i++)
		{
			mcs = VHT_MCS_MAP_GET_MCS_PER_SS(i, bi->vht_mcsmap);

			if (mcs != VHT_CAP_MCS_MAP_NONE)
			{
				nss = i;
			}
		}
	}
	else
	{
		/* Supported VHT MCS */
		for (i = 1; i <= VHT_CAP_MCS_MAP_NSS_MAX; i++)
		{
			mcs = VHT_MCS_MAP_GET_MCS_PER_SS(i,
			bi->vht_txmcsmap);

			rx_mcs = VHT_MCS_MAP_GET_MCS_PER_SS(i,
			bi->vht_rxmcsmap);

			if ((mcs != VHT_CAP_MCS_MAP_NONE) ||
				(rx_mcs != VHT_CAP_MCS_MAP_NONE))
			{
				nss = i;
			}
		}
	}
	DEBUG("VHT NSS=%d", nss);
	return nss;
}


static int fill_wifi6_ap(wl_bss_info_v109_1_t *bi, char *ifname,
                         LCWL_DEV_WIFI6CAPS *wifi6caps)
{
	// fille WiFi6 Capabilities(AP)
	if (bi && bi->he_cap && wifi6caps)
	{
		u_int32_t txbf_cap = 0;
		u_int32_t he_features = 0;

		// sup:AP, neg:STA
		memset(wifi6caps->MCSNSS, 0x00, (4*sizeof(uint16_t)));
		if ((bi->he_sup_bw80_tx_mcs & bi->he_sup_bw80_rx_mcs) != HE_CAP_MAX_MCS_NONE_ALL)
		{
			wifi6caps->MCSNSS[0] = bi->he_sup_bw80_tx_mcs;
			wifi6caps->MCSNSS[1] = bi->he_sup_bw80_rx_mcs;
		}

		if ((bi->he_sup_bw160_tx_mcs & bi->he_sup_bw160_rx_mcs) != HE_CAP_MAX_MCS_NONE_ALL)
		{
			wifi6caps->MCSNSS[2] = bi->he_sup_bw160_tx_mcs;
			wifi6caps->MCSNSS[3] = bi->he_sup_bw160_rx_mcs;
		}

		if ((bi->he_sup_bw160_tx_mcs & bi->he_sup_bw160_rx_mcs) != HE_CAP_MAX_MCS_NONE_ALL)
		    wifi6caps->HE160 = 1;

		if ((bi->he_sup_bw80p80_tx_mcs & bi->he_sup_bw80p80_rx_mcs)
		     != HE_CAP_MAX_MCS_NONE_ALL)
		    wifi6caps->HE8080 = 1;

		if (lcwl_get_tx_bfr_cap(ifname, &txbf_cap) == RET_OK)
		{
		    wifi6caps->SUBeamformer = txbf_cap & TXBF_HE_SU_BFR_CAP;
		    wifi6caps->MUBeamformer = txbf_cap & TXBF_HE_MU_BFR_CAP;
		}
		txbf_cap = 0;
		if (lcwl_get_tx_bfe_cap(ifname, &txbf_cap) == RET_OK)
		{
		    wifi6caps->SUBeamformee = txbf_cap & TXBF_HE_SU_BFE_CAP;
		    wifi6caps->Beamformee80orLess = txbf_cap & TXBF_HE_SU_BFE_CAP;
		    wifi6caps->BeamformeeAbove80 = txbf_cap & TXBF_HE_SU_BFE_CAP;
		}

		if (lcwl_get_he_features(ifname, &he_features) == RET_OK)
		{
		    wifi6caps->ULMUMIMO = he_features & WL_HE_FEATURES_ULMMU;
		    wifi6caps->ULOFDMA = he_features & WL_HE_FEATURES_ULOMU;
		}

		lcwl_get_he_muedca(ifname, &wifi6caps->MUEDCA);
		lcwl_get_he_sr(ifname, &wifi6caps->SpatialReuse);
	}
	return RET_OK;
}

static int fill_he_caps_info(wl_bss_info_v109_1_t *bi, char *ifname, LCWL_DEV_CAPS* caps)
{
	// fille HE caps
	if (bi && bi->he_cap && caps)
	{
		int rc;
		u_int32_t tx_bfr_cap = 0;
		u_int32_t he_features = 0;
		unsigned char he_caps[2] = {0};
		char *b64_ptr = NULL;

		rc = lcwl_get_tx_bfr_cap(ifname, &tx_bfr_cap);
		if (rc == RET_OK)
		{
			if (tx_bfr_cap & TXBF_HE_SU_BFR_CAP) {
				DEBUG("TXBF_HE_SU_BFR_CAP");
				he_caps[0] |= LWU_HE_CAP_SU_BEAMFMR;
			}
			if (tx_bfr_cap & TXBF_HE_MU_BFR_CAP) {
				DEBUG("TXBF_HE_MU_BFR_CAP");
				he_caps[0] |= LWU_HE_CAP_MU_BEAMFMR;
			}
		}

		rc = lcwl_get_he_features(ifname, &he_features);
		if (rc == RET_OK)
		{
			if (he_features & WL_HE_FEATURES_DLOMU) {
				DEBUG("WL_HE_FEATURES_DLOMU");
				he_caps[0] |= LWU_HE_CAP_DL_OFDMA;
			}
			if (he_features & WL_HE_FEATURES_ULOMU) {
				DEBUG("WL_HE_FEATURES_ULOMU");
				he_caps[0] |= LWU_HE_CAP_UL_OFDMA;
			}
			if (he_features & WL_HE_FEATURES_DLMMU) {
				DEBUG("WL_HE_FEATURES_DLMMU");
				he_caps[0] |= LWU_HE_CAP_DL_MU_OFDMA | LWU_HE_CAP_UL_MU_OFDMA;
			}
		}

		switch (get_he_nss_count(bi))
		{
			case 2:
				he_caps[1] |= LWU_HE_CAP_RX_NSS_2;
				he_caps[1] |= LWU_HE_CAP_TX_NSS_2;
				break;

			case 3:
				he_caps[1] |= LWU_HE_CAP_RX_NSS_3;
				he_caps[1] |= LWU_HE_CAP_TX_NSS_3;
				break;

			case 4:
				he_caps[1] |= LWU_HE_CAP_RX_NSS_4;
				he_caps[1] |= LWU_HE_CAP_TX_NSS_4;
				break;

			case 8:
				he_caps[1] |= LWU_HE_CAP_RX_NSS_8;
				he_caps[1] |= LWU_HE_CAP_TX_NSS_8;
				break;

			default:
				break;
		}
		DEBUG("he_caps[0]=0x%x", he_caps[0]);
		DEBUG("he_caps[1]=0x%x", he_caps[1]);
		cmsB64_encode((unsigned char*)&he_caps, 2, &b64_ptr);
		snprintf(caps->HECapabilities, sizeof(caps->HECapabilities), "%s", b64_ptr);
		cmsMem_free(b64_ptr);
	}
	return RET_OK;
}

static int fill_ht_vht_caps_info(wl_bss_info_v109_1_t *bi, char *ifname, LCWL_DEV_CAPS* caps)
{
	if (bi && caps)
	{
		DEBUG("he_cap=0x%x, vht_cap=0x%x, n_cap=0x%x, nbss_cap=0x%x",
			bi->he_cap, bi->vht_cap, bi->n_cap, bi->nbss_cap);

		// fille HT caps
		if (bi->n_cap)
		{
			unsigned char ht_caps = 0;
			char *b64_ptr = NULL;

			if (bi->nbss_cap & HT_CAP_40MHZ) {
				DEBUG("HT_CAP_40MHZ");
				ht_caps |= LWU_HT_CAP_40MHZ;
			}
			if (bi->nbss_cap & HT_CAP_SHORT_GI_20) {
				DEBUG("HT_CAP_SHORT_GI_20");
				ht_caps |= LWU_HT_CAP_SGI_20MHZ;
			}
			if (bi->nbss_cap & HT_CAP_SHORT_GI_40) {
				DEBUG("HT_CAP_SHORT_GI_40");
				ht_caps |= LWU_HT_CAP_SGI_40MHZ;
			}
			DEBUG("caps->ht_cap=0x%x", ht_caps);


			/* There no HT TX/RX NSS in bss info,
			   use IOV_STF_RXCHAIN/TXCHAIN as result.
			 */
			if (ifname)
			{
				uint32_t txchain = 0x0;
				uint32_t rxchain = 0x0;
				uint32_t nss = 0x0;
				uint32_t mask = 0x0;

				lcwl_get_rxchain(ifname, &rxchain);

				for (nss = 0x0, mask = 0x1; mask < (1<<4); )
				{
					if (rxchain & mask)
						nss++;
					mask <<= 1;
				}

				switch (nss)
				{
					case 1:
						ht_caps |= LWU_HT_CAP_RX_NSS_1;
						break;
					case 2:
						ht_caps |= LWU_HT_CAP_RX_NSS_2;
						break;
					case 3:
						ht_caps |= LWU_HT_CAP_RX_NSS_3;
						break;
					case 4:
						ht_caps |= LWU_HT_CAP_RX_NSS_4;
						break;
					default:
						break;
				}

				lcwl_get_txchain(ifname, &txchain);

				for (nss = 0x0, mask = 0x1; mask < (1<<4);)
				{
					if (txchain & mask)
						nss++;
					mask <<= 1;
				}

				switch (nss)
				{
					case 1:
						ht_caps |= LWU_HT_CAP_TX_NSS_1;
						break;
					case 2:
						ht_caps |= LWU_HT_CAP_TX_NSS_2;
						break;
					case 3:
						ht_caps |= LWU_HT_CAP_TX_NSS_3;
						break;
					case 4:
						ht_caps |= LWU_HT_CAP_TX_NSS_4;
						break;
					default:
						break;
				}
			}

			cmsB64_encode((unsigned char*)&ht_caps, 1, &b64_ptr);
			snprintf(caps->HTCapabilities, sizeof(caps->HTCapabilities), "%s", b64_ptr);
			cmsMem_free(b64_ptr);
		}

		// fille VHT caps
		if (bi->vht_cap)
		{
			unsigned char vht_caps[2] = {0};
			char *b64_ptr = NULL;

			if (bi->nbss_cap & VHT_BI_80MHZ) {
				DEBUG("VHT_BI_80MHZ");
			}
			if (bi->nbss_cap & VHT_BI_160MHZ) {
				DEBUG("VHT_BI_160MHZ");
				vht_caps[0] |= LWU_VHT_CAP_160MHZ;
			}
			if (bi->nbss_cap & VHT_BI_8080MHZ) {
				DEBUG("VHT_BI_8080MHZ");
				vht_caps[0] |= LWU_VHT_CAP_8080MHZ;
			}
			if (bi->nbss_cap & VHT_BI_SGI_160MHZ) {
				DEBUG("VHT_BI_SGI_160MHZ");
				vht_caps[1] |= LWU_VHT_CAP_SGI_160MHZ;
			}
			if (bi->nbss_cap & VHT_BI_SGI_80MHZ) {
				DEBUG("VHT_BI_SGI_80MHZ");
				vht_caps[1] |= LWU_VHT_CAP_SGI_80MHZ;
			}
			if (bi->nbss_cap & VHT_BI_CAP_SU_BEAMFMR) {
				DEBUG("VHT_BI_CAP_SU_BEAMFMR");
				vht_caps[0] |= LWU_VHT_CAP_SU_BEAMFMR;
			}
			if (bi->nbss_cap & VHT_BI_CAP_MU_BEAMFMR) {
				DEBUG("VHT_BI_CAP_MU_BEAMFMR");
				vht_caps[0] |= LWU_VHT_CAP_MU_BEAMFMR;
			}

			switch (get_vht_nss_count(bi))
			{
				case 2:
					vht_caps[1] |= LWU_VHT_CAP_RX_NSS_2;
					vht_caps[1] |= LWU_VHT_CAP_TX_NSS_2;
					break;

				case 3:
					vht_caps[1] |= LWU_VHT_CAP_RX_NSS_3;
					vht_caps[1] |= LWU_VHT_CAP_TX_NSS_3;
					break;

				case 4:
					vht_caps[1] |= LWU_VHT_CAP_RX_NSS_4;
					vht_caps[1] |= LWU_VHT_CAP_TX_NSS_4;
					break;

				case 8:
					vht_caps[1] |= LWU_VHT_CAP_RX_NSS_8;
					vht_caps[1] |= LWU_VHT_CAP_TX_NSS_8;
					break;

				default:
					break;
			}
			DEBUG("vht_caps[0]=0x%x", vht_caps[0]);
			DEBUG("vht_caps[1]=0x%x", vht_caps[1]);
			cmsB64_encode((unsigned char*)&vht_caps, 2, &b64_ptr);
			snprintf(caps->VHTCapabilities, sizeof(caps->VHTCapabilities),
            		"%s", b64_ptr);
			cmsMem_free(b64_ptr);
		}

	}

	return RET_OK;
}

int lcwl_get_chipid(char *ifname, unsigned int *chipid)
{
	int ret = RET_OK;
	if (chipid)
	{
		wlc_rev_info_t rev;
		if ((ret = wl_ioctl(ifname, WLC_GET_REVINFO, &rev, sizeof(rev))) == 0)
		{
			*chipid = rev.chipnum;
			ret = RET_OK;
		}
	}
	return ret;
}

int lcwl_get_dev_caps(char *ifname, LCWL_DEV_CAPS* caps)
{
	int ret = RET_OK;
	struct ether_addr bssid;
	wl_bss_info_v109_1_t *bi;
	char buf[WLC_IOCTL_MAXLEN];

	if (!caps)
	{
		ERROR("caps is NULL!");
		return RET_FAIL;
	}

	if ((ret = wl_ioctl(ifname, WLC_GET_BSSID, &bssid, ETHER_ADDR_LEN)) == 0)
	{
		/* The adapter is associated. */
		*(uint32*)buf = (WLC_IOCTL_MAXLEN);
		if ((ret = wl_ioctl(ifname, WLC_GET_BSS_INFO, buf, WLC_IOCTL_MAXLEN)) < 0)
			return ret;

		bi = (wl_bss_info_v109_1_t*)(buf + 4);
		if ((bi->version) == WL_BSS_INFO_VERSION ||
			(bi->version) == LEGACY2_WL_BSS_INFO_VERSION ||
			(bi->version) == LEGACY_WL_BSS_INFO_VERSION)
		{
			fill_ht_vht_caps_info(bi, ifname, caps);
			fill_he_caps_info(bi, ifname, caps);
			fill_wifi6_ap(bi, ifname, (LCWL_DEV_WIFI6CAPS *)&(caps->WiFi6APRole));
		}
		else
		{
			ERROR("Sorry, your driver has bss_info_version %d "
				"but this program supports only versions "
				"%d, %d, and %d.\n",
				bi->version, WL_BSS_INFO_VERSION,
				LEGACY2_WL_BSS_INFO_VERSION,
				LEGACY_WL_BSS_INFO_VERSION);
		}
	}
	return ret;
}

int lcwl_radio_info(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf)
{
	LCWL_RADIO_INFO* radioinfo = NULL;
	uint8_t is_up = 0;
	int rc;

	radioinfo = (LCWL_RADIO_INFO*)malloc(sizeof(LCWL_RADIO_INFO));
	bzero(radioinfo, sizeof(LCWL_RADIO_INFO));
	if (!radioinfo)
	{
		ERROR("failed to malloc for radioinfo!");
		return RET_FAIL;
	}

	// fill Enabled
	rc = lcwl_is_up(intf->devname, &is_up);
	if (rc != RET_OK)
	{
		ERROR("lcwl_is_up() returns error!");
		radioinfo->Enabled = 0;
	}
	else
	{
		radioinfo->Enabled = is_up;
	}

	// fill Capabilities
	bzero(&(radioinfo->Capabilities), sizeof(LCWL_DEV_CAPS));
	lcwl_get_dev_caps(intf->devname, &(radioinfo->Capabilities));

	// fill chanim stats
	bzero(&(radioinfo->Chanim_stat), sizeof(LCWL_CHANNEL_STATS));
	lcwl_get_chanim_stats(intf->devname, &(radioinfo->Chanim_stat));

	// fill current op class
	bzero(&(radioinfo->Curr_opClass), sizeof(LCWL_CURR_OP_CLASS));
	lcwl_get_curr_op_class(intf->devname, &(radioinfo->Chanim_stat),
		&(radioinfo->Curr_opClass));

	// fill capable op classes
	bzero(&(radioinfo->Capable_opClasses), sizeof(LCWL_CAPABLE_OP_CLASSES));
	lcwl_get_capable_op_classes(intf->devname, &(radioinfo->Capable_opClasses));

	// fill CAC capability
	bzero(&(radioinfo->Cac_Capability), sizeof(LCWL_CAC_CAP));
	lcwl_get_cac_capability(intf->devname, &(radioinfo->Cac_Capability));

	intf->radio_info = radioinfo;

	return RET_OK;
}


/* STA */
struct list_head sta_info_list = LIST_HEAD_INIT(sta_info_list);

static void compose_ht_caps(unsigned int ht_cap, int nss, unsigned char *buf)
{
	unsigned char caps = 0;
	/* Bit 0 is reserved.
	 * 1	HT support for 40MHz.
	 * 2	SGI support for 40MHz.
	 * 3	SGI suppoprt for 20 mhz.
	 */
	if (ht_cap & WL_STA_CAP_40MHZ)
		caps |= LWU_HT_CAP_40MHZ;
	if (ht_cap & WL_STA_CAP_SHORT_GI_40)
		caps |= LWU_HT_CAP_SGI_40MHZ;
	if (ht_cap & WL_STA_CAP_SHORT_GI_20)
		caps |= LWU_HT_CAP_SGI_20MHZ;

	/* Bits 5-4 are used for max Rx Chains and 7-6 for Tx chains with below mapping:
	 *		Rx			Tx		NSS
	 * Bits		5  4			7  6		Value
	 *
	 *		0  0			0  0		1
	 *		0  1			0  1		2
	 *		1  0			1  0		3
	 *		1  1			1  1		4
	 */
	switch (nss) {
		case 2:
			caps |= LWU_HT_CAP_RX_NSS_2;
			caps |= LWU_HT_CAP_TX_NSS_2;
			break;

		case 3:
			caps |= LWU_HT_CAP_RX_NSS_3;
			caps |= LWU_HT_CAP_TX_NSS_3;
			break;

		case 4:
			caps |= LWU_HT_CAP_RX_NSS_4;
			caps |= LWU_HT_CAP_TX_NSS_4;
			break;

		default:
			break;
	}
	*buf = caps;
}

static void compose_vht_caps(unsigned int vht_cap, int nss, unsigned char *buf)
{
	unsigned char caps = 0, caps_ex = 0;
	/* Set caps, bits 0-3 are reserved.
	 * 4	MU Beamformer capable.
	 * 5	SU Beamformer capable.
	 * 6	VHT support for 160 MHz.
	 * 7	VHT support for 80+80 MHz.
	 */
	if (vht_cap & WL_STA_MU_BEAMFORMER)
		caps |= LWU_VHT_CAP_MU_BEAMFMR;
	if (vht_cap & WL_STA_SU_BEAMFORMER)
		caps |= LWU_VHT_CAP_SU_BEAMFMR;

	/* Set caps_ex.
	 * 0	SGI support for 160 MHz and 80+80 MHz.
	 * 1	SGI support for 80 MHz.
	 */
	if (vht_cap & WL_STA_SGI160)
		caps_ex |= LWU_VHT_CAP_SGI_160MHZ;
	if (vht_cap & WL_STA_SGI80)
		caps_ex |= LWU_VHT_CAP_SGI_80MHZ;

	/* Bits 4-2 are used for max Rx Chains and 7-5 for Tx chains with below mapping:
	 *		Rx			Tx		NSS
	 * Bits 	4  3  2 		7  6  5 	Value
	 *
	 *		0  0  0 		0  0  0 	1
	 *		0  0  1 		0  0  1 	2
	 *		0  1  0 		0  1  0 	3
	 *		0  1  1 		0  1  1 	4
	 *		1  1  1 		1  1  1 	8
	 */
	switch (nss) {
		case 2:
			caps_ex |= LWU_VHT_CAP_RX_NSS_2;
			caps_ex |= LWU_VHT_CAP_TX_NSS_2;
			break;

		case 3:
			caps_ex |= LWU_VHT_CAP_RX_NSS_3;
			caps_ex |= LWU_VHT_CAP_TX_NSS_3;
			break;

		case 4:
			caps_ex |= LWU_VHT_CAP_RX_NSS_4;
			caps_ex |= LWU_VHT_CAP_TX_NSS_4;
			break;

		case 8:
			caps_ex |= LWU_VHT_CAP_RX_NSS_8;
			caps_ex |= LWU_VHT_CAP_TX_NSS_8;
			break;

		default:
			break;
	}

	buf[0] = caps;
	buf[1] = caps_ex;
}

static void compose_he_caps(unsigned int he_cap, int nss, unsigned char *buf)
{
	/* Can not retrieve enough information for STA HECapabilities */
	;
}

int lcwl_get_sta_info(const char *devname, const char *staMACAddress, LCWL_STA_INFO **pSta)
{
	LCWL_STA_INFO *sta = NULL;
	int found = 0;

	LIST_FOR_EACH_SAFE_POS(&sta_info_list, sta, LCWL_STA_INFO, sta_hook)
	{
		if (strcmp(sta->bssName, devname) == 0 &&
			strcmp(sta->MACAddress, staMACAddress) == 0)
		{
			found = 1;
			break;
		}
	}

	if (!found) {
		NOTICE("Create sta_info for %s@%s\n", staMACAddress, devname);
		sta = malloc(sizeof(LCWL_STA_INFO));
		bzero(sta, sizeof(LCWL_STA_INFO));
		(void)strlcpy(sta->bssName, devname, sizeof(sta->bssName));
		(void)strlcpy(sta->MACAddress, staMACAddress, sizeof(sta->MACAddress));
		list_add_tail(&(sta_info_list), &(sta->sta_hook));
	}

	*pSta = sta;
	return 0;
}

int lcwl_update_sta_info(LCWL_STA_INFO *sta)
{
	Station_Info  staInfo = {0};
	Station_Stats staStats = {0};
	char *b64_ptr = NULL;
	unsigned char b64_buf[LEN_MIN] = {0};

	if (sta == NULL)
		return RET_FAIL;

	wlgetStationInfo(sta->bssName, sta->MACAddress, &staInfo);
	wlgetStationStats(sta->bssName, sta->MACAddress, &staStats);

	if (sta->HTCapabilities[0] == '\0')
	{
		memset(b64_buf, 0, sizeof(b64_buf));
		if (staInfo.HTCaps != 0)
			compose_ht_caps(staInfo.HTCaps, staInfo.max_nss, b64_buf);
		cmsB64_encode((unsigned char*)b64_buf, 1, &b64_ptr);
		snprintf(sta->HTCapabilities, sizeof(sta->HTCapabilities), "%s", b64_ptr);
		cmsMem_free(b64_ptr);
	}

	if (sta->VHTCapabilities[0] == '\0')
	{
		memset(b64_buf, 0, sizeof(b64_buf));
		if (staInfo.VHTCaps != 0)
			compose_vht_caps(staInfo.VHTCaps, staInfo.max_nss, b64_buf);
		cmsB64_encode((unsigned char*)b64_buf, 2, &b64_ptr);
		snprintf(sta->VHTCapabilities, sizeof(sta->VHTCapabilities), "%s", b64_ptr);
		cmsMem_free(b64_ptr);
	}

	if (sta->HECapabilities[0] == '\0')
	{
		memset(b64_buf, 0, sizeof(b64_buf));
		if (staInfo.HECaps != 0)
			compose_he_caps(staInfo.HECaps, staInfo.max_nss, b64_buf);
		cmsB64_encode((unsigned char*)b64_buf, 4, &b64_ptr);
		snprintf(sta->HECapabilities, sizeof(sta->HECapabilities), "%s", b64_ptr);
		cmsMem_free(b64_ptr);
	}

	sta->LastDataDownlinkRate = staInfo.rxRate; /* kbps */
	sta->LastDataUplinkRate = staInfo.txRate;   /* kbps */
	sta->EstMACDataRateDownlink = staInfo.rxRate / 1024; /* Mbps */
	sta->EstMACDataRateUplink = staInfo.txRate / 1024;    /* Mbps */
	sta->LastConnectTime = staInfo.connectTime;
	sta->SignalStrength = staInfo.signalStrength;

	/* Fill STA Statistics */
	sta->BytesSent = staStats.bytesSent;
	sta->BytesReceived = staStats.bytesReceived;
	sta->PacketsSent = staStats.packetsSent;
	sta->PacketsReceived = staStats.packetsReceived;
	sta->ErrorsSent = staStats.errorsSent;
	//sta->ErrorsReceived = staStats.errorsReceived;
	sta->RetransCount = staStats.retransCount;
	return RET_OK;
}

int lcwl_get_sta_list(Local_wifi_context *lwifi_p, LCWL_INTF_ENTRY* intf)
{
	int ret = RET_OK, err = 0, i = 0;
	struct maclist* maclist = NULL;
	char *buf = NULL;
	/* If sta_info all is not supported then
	 * get assoclist & wdslist and send sta_info for each client
	 */

	if (!intf)
		return RET_FAIL;

	buf = (char *)malloc(WLC_IOCTL_MAXLEN);
	if (!buf) {
		ERROR("unable to allocate memory\n");
		return RET_FAIL;
	}

	maclist = (struct maclist *)buf;
	maclist->count = ((WLC_IOCTL_MAXLEN - sizeof(int)) / ETHER_ADDR_LEN);

	/* Get assoclist */
	if ((err = wl_ioctl(intf->devname, WLC_GET_ASSOCLIST, maclist, WLC_IOCTL_MAXLEN)) < 0) {
		ERROR("Cannot get assoclist\n");
		ret = RET_FAIL;
	} else
	{
		int *utilization_list = NULL;
// stop using wlgetStationBSData since it will cause wifi performance drop
// TODO: need to find a proper way for replacement
#if 0
		utilization_list = (int*) malloc(sizeof(int)*maclist->count);
		if (utilization_list != NULL)
			wlgetStationBSData(intf->devname, utilization_list, maclist->count);
#endif

		for (i = 0; i < maclist->count; i++) {
			LCWL_STA_INFO *sta = NULL;
			char staMACAddress[LEN_MIN];
			struct ether_addr *ea =
				(struct ether_addr *)((int8_t *)maclist->ea + ETHER_ADDR_LEN*i);

			// Retrieve sta from local sta info table
			util_etoa(staMACAddress, (unsigned char *)(ea->octet));
			lcwl_get_sta_info(intf->devname, staMACAddress, &sta);
			if (sta == NULL)
				continue;

			DEBUG("#### STA:%s", sta->MACAddress);

			lcwl_update_sta_info(sta);

			if (utilization_list != NULL) {
				sta->UtilizationReceive = utilization_list[i];
				sta->UtilizationTransmit = utilization_list[i];
			}

			list_add_tail(&(intf->sta_list), &(sta->bss_hook));
		}

		if (utilization_list != NULL)
			free(utilization_list);
	}

	free(buf);
	return ret;
}


int lcwl_about_scan(char *ifname)
{
	char cli[LEN_MIN] = {0};
	int ret = RET_FAIL;

	if (ifname)
	{
		snprintf(cli, sizeof(cli), "wl -i %s scanabort", ifname);
		ret = util_runcli(cli, NULL, 0);
	}
	return ret;
}


/* Returns 1 if ifname is a valid wlX[.Y]-style interface name, 0 otherwise.
 * ifname originates from an RX L2 frame (bcm_event_t) and may flow into
 * snprintf()/popen(); reject anything outside [a-zA-Z0-9._] before use.
 */
static int lcwl_event_ifname_ok(const char *ifname)
{
	int i;
	for (i = 0; i < BCM_MSG_IFNAME_MAX && ifname[i] != '\0'; i++)
	{
		char c = ifname[i];
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') || c == '.' || c == '_'))
		{
			NOTICE("drop event, bad ifname char 0x%02x", (unsigned char)c);
			return 0;
		}
	}
	if (i == 0 || i >= BCM_MSG_IFNAME_MAX)
	{
		NOTICE("drop event, bad ifname length %d", i);
		return 0;
	}
	return 1;
}

int lcwl_trigger_scan(char *ifname)
{
	char cli[LEN_MID] = {0};
	char out[LEN_MID] = {0};

	int ret = RET_FAIL;

	if (ifname)
	{
		if (scan_behavior & (TRIG_SCAN_PASSIVE))
			snprintf(cli, sizeof(cli), "wl -i %s escan -t passive", ifname);
		else
			snprintf(cli, sizeof(cli), "wl -i %s escan", ifname);

		if ((ret = util_runcli(cli, out, LEN_MID) == RET_OK))
		{
			DEBUG("Scan fail");
		}
	}
	return ret;
}

typedef struct drv_dissoc_event
{
	struct list_head hook;
	int evt_type;
	char ifname[LEN_MIN];
	struct ether_addr addr;
	int64_t stamp;	/* CLOCK_MONOTONIC seconds when logged */
} DRV_DISSOC_EVENT;

//share by all intf, usually is empty ..
struct list_head Dup_dissoc_evt_list = LIST_HEAD_INIT(Dup_dissoc_evt_list);

static int64_t lcwl_mono_sec(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return 0;
	return ts.tv_sec;
}

static void lcwl_dup_dissoc_remove(DRV_DISSOC_EVENT *evt)
{
	list_del(&(evt->hook));
	free(evt);
	Dup_dissoc_evt_cnt--;
}

/* Drop entries older than DUP_DISSOC_AGE_SEC. An expired entry must also not
 * match, or it would swallow a later genuine disassociation of the same STA.
 */
static void lcwl_dup_dissoc_purge(int64_t now)
{
	DRV_DISSOC_EVENT *seek = NULL;

	LIST_FOR_EACH_SAFE_POS((&(Dup_dissoc_evt_list)), seek, DRV_DISSOC_EVENT, hook)
	{
		if (now - seek->stamp >= DUP_DISSOC_AGE_SEC)
			lcwl_dup_dissoc_remove(seek);
	}
}

int lcwl_assoc_event_handle(char *ifname, bcm_event_t *evt)
{
	int ret = RET_FAIL;
	//uint32 status;
	int evt_type;

	evt_type = ntohl(evt->event.event_type);
	//status = ntohl(evt->event.status);

	if (!lcwl_event_ifname_ok(ifname))
		return ret;

	NOTICE("%s: type:%d [%s]", ifname, evt_type, WLC_EVENT_STRING[evt_type]);

	/* Block dup WLC_E_ASSOC_IND */
	if (evt_type == WLC_E_DISASSOC_IND)
	{
		DRV_DISSOC_EVENT *drv_disso_seek = NULL;
		DRV_DISSOC_EVENT *drv_disso_evt = NULL;
		int64_t now = lcwl_mono_sec();

		lcwl_dup_dissoc_purge(now);

		/* check dup or not */
		LIST_FOR_EACH_SAFE_POS((&(Dup_dissoc_evt_list)), drv_disso_seek,
			DRV_DISSOC_EVENT, hook)
		{
			if ((memcmp((char*)drv_disso_seek->addr.octet,
				(char*)evt->event.addr.octet, MAC_ADDR_LEN) == 0) &&
				(!strcmp(ifname, drv_disso_seek->ifname)) &&
				evt_type == drv_disso_seek->evt_type)
			{ //Hit
				drv_disso_evt = drv_disso_seek;
			}
		}

		if (drv_disso_evt)
		{ //Recv log evt
			DEBUG("#### DUP %s %s STA:%02X:%02X:%02X:%02X:%02X:%02X ",
				drv_disso_evt->ifname,
				WLC_EVENT_STRING[evt_type],
				MACBYTE_PER_CHAR(((drv_disso_evt->addr).octet)));

			lcwl_dup_dissoc_remove(drv_disso_evt);
			return ret;
		} else
		{ //Log evt
			/* Full: evict the oldest entry (list is in logging order) */
			if (Dup_dissoc_evt_cnt >= DUP_DISSOC_MAX_ENTRIES)
			{
				lcwl_dup_dissoc_remove(bcontainer_of(Dup_dissoc_evt_list.next,
					DRV_DISSOC_EVENT, hook));
			}

			drv_disso_evt = calloc(1, sizeof(DRV_DISSOC_EVENT));
			if (drv_disso_evt == NULL)
			{
				ERROR("%s: out of memory", __FUNCTION__);
				return ret;
			}

			drv_disso_evt->addr = (evt->event.addr);
			drv_disso_evt->evt_type = evt_type;
			drv_disso_evt->stamp = now;

			(void)strlcpy(drv_disso_evt->ifname, ifname, sizeof(drv_disso_evt->ifname));

			DEBUG("#### LOG %s %s STA:%02X:%02X:%02X:%02X:%02X:%02X ",
				drv_disso_evt->ifname,
				WLC_EVENT_STRING[evt_type],
				MACBYTE_PER_CHAR(((drv_disso_evt->addr).octet)));

			list_add_tail(&(Dup_dissoc_evt_list), &(drv_disso_evt->hook));
			Dup_dissoc_evt_cnt++;
		}
	}

	{
	ROAM_LOG_EVENT roam_ev = {0};

	roam_ev.type = ROAM_EVENT_ASSO;
	roam_ev.timestamp = time(NULL);

	util_etoa(roam_ev.sta_info.sta_mac, (unsigned char *)((evt->event.addr).octet));

	/* Get BSSID by bss index ... */
	lcwl_get_bssid(ifname, &(roam_ev.sta_info.bss_mac[0]), MAC_STR_LEN+1);

	switch (evt_type)
	{
		case WLC_E_ASSOC:
		case WLC_E_ASSOC_IND:
			roam_ev.sta_info.assoc = 1;
			break;

		case WLC_E_DISASSOC:
		case WLC_E_DISASSOC_IND:
			roam_ev.sta_info.assoc = 0;
			break;
	}

	/* 1 .For Asso Get STA INFO for Capability
	   2. For Disasso get counter snapshot
	*/

	if (roam_ev.sta_info.assoc == 1)
	{
		LCWL_STA_INFO *sta_info = NULL;
		lcwl_get_sta_info(ifname, roam_ev.sta_info.sta_mac, &sta_info);
		if (sta_info != NULL && lcwl_update_sta_info(sta_info) == RET_OK)
		{
			DEBUG("#### %s %s bss:%s %s ",
				roam_ev.sta_info.sta_mac,
				ifname,
				roam_ev.sta_info.bss_mac,
				roam_ev.sta_info.assoc ? "ASSO" : "DIASSO");

			(void)strlcpy(roam_ev.sta_info.htCaps, sta_info->HTCapabilities,
					sizeof(roam_ev.sta_info.htCaps));
			(void)strlcpy(roam_ev.sta_info.vhtCaps, sta_info->VHTCapabilities,
					sizeof(roam_ev.sta_info.vhtCaps));
			(void)strlcpy(roam_ev.sta_info.heCaps, sta_info->HECapabilities,
					sizeof(roam_ev.sta_info.heCaps));

			roam_ev.sta_info.bytesSent = sta_info->BytesSent;
			roam_ev.sta_info.bytesReceived = sta_info->BytesReceived;
			roam_ev.sta_info.packetsSent = sta_info->PacketsSent;
			roam_ev.sta_info.packetsReceived = sta_info->PacketsReceived;
			roam_ev.sta_info.errorsSent = sta_info->ErrorsSent;
			roam_ev.sta_info.errorsReceived = sta_info->ErrorsReceived;
		} else {
			DEBUG("#### staInfo fail !! %s %s bss:%s %s ",
				roam_ev.sta_info.sta_mac,
				ifname,
				roam_ev.sta_info.bss_mac,
				roam_ev.sta_info.assoc ? "ASSO" : "DIASSO");
		}

		//history_dump_list(history_get_list());
	} else
	{
		LCWL_STA_INFO *sta_info = NULL;
		lcwl_get_sta_info(ifname, roam_ev.sta_info.sta_mac, &sta_info);
		list_del(&(sta_info->sta_hook));

		roam_ev.sta_info.bytesSent = sta_info->BytesSent;
		roam_ev.sta_info.bytesReceived = sta_info->BytesReceived;
		roam_ev.sta_info.packetsSent = sta_info->PacketsSent;
		roam_ev.sta_info.packetsReceived = sta_info->PacketsReceived;
		roam_ev.sta_info.errorsSent = sta_info->ErrorsSent;
		roam_ev.sta_info.errorsReceived = sta_info->ErrorsReceived;

		free(sta_info);
	}

	roam_log_genarate_event(&roam_ev);

	/* Should Trigger Full update or not ? */
	ret = RET_OK;
	}

	return ret;
}


void dump_neigbss(LCWL_NEIGHBORBSS_ENTRY *entry)
{
	if (entry)
	{
		printf("BSSID:%s ", entry->BSSID);
		printf("SignalStrength:%-3d dBm ", entry->SignalStrength);
		printf("OpClass:%3d Chan:%d BW:%s ", entry->OpClass, entry->Channel,
			entry->ChannelBandwidth);
		printf("SSID:%s ", entry->SSID);
		printf("\n");
	}
}


static LCWL_UNASSOSTA_ENTRY *g_unassosta_list[MAX_LOCAL_RADIO_NUM] = { NULL };
/* Number of entries hooked on g_unassosta_list[radio] */
static int g_unassosta_cnt[MAX_LOCAL_RADIO_NUM] = { 0 };

int lcwl_Set_Unassoc_list(char *intf_name, LCWL_UNASSOSTA_ENTRY *unassosta_list)
{
	int ret = RET_FAIL;
	int radio_index = -1;

	if (intf_name)
	{
		sscanf(intf_name, "wl%d", &radio_index);

		//DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
		//	intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		g_unassosta_list[radio_index] = unassosta_list;
		/* Callers only detach the list (NULL); it restarts empty */
		g_unassosta_cnt[radio_index] = 0;

		ret = RET_OK;
	}

	return ret;
}

int lcwl_Get_Unassoc_list(char *intf_name, LCWL_UNASSOSTA_ENTRY **out_unassosta_list)
{
	int ret = RET_FAIL;
	int radio_index = -1;
	LCWL_UNASSOSTA_ENTRY *unassosta_list = NULL;

	if (intf_name)
	{
		sscanf(intf_name, "wl%d", &radio_index);

		//DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
		//	intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		unassosta_list = g_unassosta_list[radio_index];

		if (!unassosta_list)
		{
			unassosta_list = calloc(1, sizeof(LCWL_UNASSOSTA_ENTRY));
			if (!unassosta_list)
			{
				ERROR("Failed to allocate memory for unassosta_list");
				return ret;
			}
			INIT_LIST_HEAD(unassosta_list->hook);
			g_unassosta_list[radio_index] = unassosta_list;
		}

		*out_unassosta_list = (unassosta_list);

		if (*out_unassosta_list)
		{
			ret = RET_OK;
		} else
		{
			ERROR("intf_name:%s fail", intf_name);
		}
	}

	return ret;
}


static int lcwl_Append_Unassoc_list(char *ifname, LCWL_UNASSOSTA_ENTRY *unassosta_list,
		LCWL_UNASSOSTA_ENTRY *new_unassosta)
{
	LCWL_UNASSOSTA_ENTRY *unassosta_seek = NULL;
	LCWL_UNASSOSTA_ENTRY *unassosta_item = NULL;
	int radio_index = -1;

	int ret = RET_FAIL;

	if (ifname)
		sscanf(ifname, "wl%d", &radio_index);

	if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
		return ret;

	if (new_unassosta && unassosta_list)
	{
		//Match exist entry
		LIST_FOR_EACH_SAFE_POS((&(unassosta_list->hook)),
			unassosta_seek, LCWL_UNASSOSTA_ENTRY, hook)
		{
			if (!strcmp(new_unassosta->MACAddress, unassosta_seek->MACAddress))
			{
				unassosta_item = unassosta_seek;
				break;
			}
		}

		if (!unassosta_item)
		{
			/* Not found exist entry, hook new one to list directly */
			LCWL_UNASSOSTA_ENTRY *local_unassosta_item = NULL;

			/* Full: drop the new STA, known STAs above still get updated */
			if (g_unassosta_cnt[radio_index] >= UNASSOC_STA_MAX_ENTRIES)
			{
				DEBUG("%s: unassoc list full (%d), drop %s", ifname,
					g_unassosta_cnt[radio_index], new_unassosta->MACAddress);
				return ret;
			}

			local_unassosta_item = calloc(1, sizeof(LCWL_UNASSOSTA_ENTRY));

			if (!local_unassosta_item)
			{
				ERROR("Failed to allocate memory for local_unassosta_item");
				return ret;
			}

			(void)memcpy_s(local_unassosta_item, sizeof(LCWL_UNASSOSTA_ENTRY),
					new_unassosta, sizeof(LCWL_UNASSOSTA_ENTRY));

			list_add_tail(&(unassosta_list->hook), (&(local_unassosta_item->hook)));
			g_unassosta_cnt[radio_index]++;
#if 1
			DEBUG("#### %s:%d #### NEW sta:%s rssi: %d", __FUNCTION__, __LINE__,
				local_unassosta_item->MACAddress,
				local_unassosta_item->SignalStrength);
#endif
		} else
		{
			unassosta_item->SignalStrength = new_unassosta->SignalStrength;
			//ret = RET_FAIL; /* Indicate caller to free */
#if 0
			ERROR("#### %s:%d #### HIT sta:%s rssi: %d", __FUNCTION__, __LINE__,
				unassosta_item->MACAddress,
				unassosta_item->SignalStrength);
#endif
		}
		ret = RET_OK;
	}

	return ret;
}

int lcwl_handle_probe_rx(char *ifname, bcm_event_t *event)
{
	int ret = RET_FAIL;
	//uint32 status;
	//int event_type;
	wl_event_rx_frame_data_t* rx_frame_data = NULL;
	LCWL_UNASSOSTA_ENTRY *unassosta_list = NULL;
	LCWL_UNASSOSTA_ENTRY unassosta_item = {0};

	//status = ntohl(event->event.status);
	//event_type = ntohl(event->event.event_type);

	rx_frame_data = (wl_event_rx_frame_data_t*)(((void*)event) + sizeof(bcm_event_t));

	//printf("#### %s:%d #### dev:%s sta:%s rssi: %d\n", __FUNCTION__, __LINE__,
	//	ifname, sta_mac, ntohl(rx_frame_data->rssi));

	if (RET_OK == lcwl_Get_Unassoc_list(ifname, &unassosta_list))
	{
		unassosta_item.SignalStrength = dBm2rcpi(ntohl(rx_frame_data->rssi));
		util_etoa(unassosta_item.MACAddress, (unsigned char *)((event->event.addr).octet));

#if 0
		DEBUG("#### %s:%d #### dev:%s sta:%s rssi: %d", __FUNCTION__, __LINE__,
			ifname,
			unassosta_item.MACAddress,
			unassosta_item.SignalStrength);
#endif
		lcwl_Append_Unassoc_list(ifname, unassosta_list, &unassosta_item);
	}

	return ret;
}


typedef struct
{
	struct list_head hook;
	wl_bss_info_t bi;
} LCWL_SCAN_ITEM;

/*
 *  For now it only access in collect thread only.
 *  No need lock to protect
 */
//LIST_HEAD(escan_data_list);
static LCWL_SCANRESULT_ENTRY *g_scanresult[MAX_LOCAL_RADIO_NUM] = { NULL };

int lcwl_Set_Scan_result(char *intf_name, LCWL_SCANRESULT_ENTRY *input_scanresult)
{
	int ret = RET_FAIL;
	int radio_index = -1;

	if (intf_name)
	{
		sscanf(intf_name, "wl%d", &radio_index);

		DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
			intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		g_scanresult[radio_index] = input_scanresult;

		ret = RET_OK;
	}
	return ret;
}


int lcwl_Get_Scan_result(char *intf_name, LCWL_SCANRESULT_ENTRY **out_scanresult)
{
	int ret = RET_FAIL;
	int radio_index = -1;
	LCWL_SCANRESULT_ENTRY *scanresult = NULL;

	if (intf_name)
	{
		sscanf(intf_name, "wl%d", &radio_index);

		DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
			intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		scanresult = g_scanresult[radio_index];

		if (!scanresult)
		{
			scanresult = calloc(1, sizeof(LCWL_SCANRESULT_ENTRY));
			if (!scanresult)
			{
				ERROR("Failed to allocate memory for scanresult");
				return ret;
			}
			INIT_LIST_HEAD(scanresult->hook);
			INIT_LIST_HEAD(scanresult->next_lv_list);
			g_scanresult[radio_index] = scanresult;
		}

		*out_scanresult = (scanresult);

		if (*out_scanresult)
		{
			DEBUG("#### %s:%d ####", __FUNCTION__, __LINE__);
			ret = RET_OK;
		} else
		{
			ERROR("intf_name:%s fail", intf_name);
		}
	}
	return ret;
}

static int lcwl_Append_Scan_result(LCWL_SCANRESULT_ENTRY *scanresult,
		LCWL_NEIGHBORBSS_ENTRY *new_neig_bss)
{
	int ret = RET_FAIL;

	LCWL_SCANRESULT_ENTRY*  scan_res = NULL;

	LCWL_OPCLASSSCAN_ENTRY* op_scan = NULL;
	LCWL_OPCLASSSCAN_ENTRY* op_scan_seek = NULL;

	LCWL_CHANNELSCAN_ENTRY* chan_scan = NULL;
	LCWL_CHANNELSCAN_ENTRY* chan_scan_seek = NULL;

	LCWL_NEIGHBORBSS_ENTRY* neig_bss = NULL;
	LCWL_NEIGHBORBSS_ENTRY* neig_bss_seek = NULL;

	if (new_neig_bss)
	{
		scan_res = scanresult;

		//Match exist entry
		LIST_FOR_EACH_SAFE_POS((&(scan_res->next_lv_list)), op_scan_seek,
			LCWL_OPCLASSSCAN_ENTRY, hook)
		{
			if (new_neig_bss->OpClass == op_scan_seek->OperationClass)
			{
				op_scan = op_scan_seek;
				break;
			}
		}

		if (!op_scan)
		{
			op_scan = calloc(1, sizeof(LCWL_OPCLASSSCAN_ENTRY));

			INIT_LIST_HEAD(op_scan->hook);
			INIT_LIST_HEAD(op_scan->next_lv_list);

			list_add_tail(&(scan_res->next_lv_list), (&(op_scan->hook)));

			op_scan->OperationClass = new_neig_bss->OpClass;
		}

		//Match exist entry
		LIST_FOR_EACH_SAFE_POS(&(op_scan->next_lv_list), chan_scan_seek,
			LCWL_CHANNELSCAN_ENTRY, hook)
		{
			if (new_neig_bss->Channel == chan_scan_seek->Channel)
			{
				chan_scan = chan_scan_seek;
				break;
			}
		}

		if (!chan_scan)
		{
			chan_scan = calloc(1, sizeof(LCWL_CHANNELSCAN_ENTRY));

			INIT_LIST_HEAD(chan_scan->hook);
			INIT_LIST_HEAD(chan_scan->next_lv_list);

			list_add_tail(&(op_scan->next_lv_list), (&(chan_scan->hook)));

			chan_scan->Channel = new_neig_bss->Channel;
			util_get_curr_timestamp(chan_scan->TimeStamp, LEN_MIN);
		}
		chan_scan->Noise = new_neig_bss->PhyNoise;
		chan_scan->Utilization = new_neig_bss->ChannelUtilization;

		//Match exist entry
		LIST_FOR_EACH_SAFE_POS(&(chan_scan->next_lv_list), neig_bss_seek,
			LCWL_NEIGHBORBSS_ENTRY, hook)
		{
			//compare mac and ssid
			if ((!strcmp(new_neig_bss->SSID, neig_bss_seek->SSID)) &&
				(!strcmp(new_neig_bss->BSSID, neig_bss_seek->BSSID)))
			{
				neig_bss = neig_bss_seek;
				break;
			}
		}

		if (!neig_bss)
		{
			/* Not found exist entry , hook new one to list directly */
			list_add_tail(&(chan_scan->next_lv_list), (&(new_neig_bss->hook)));
			ret = RET_OK;
			//DEBUG("#### %s:%d #### Append New new_neig_bss:%p",
			//	__FUNCTION__, __LINE__, new_neig_bss);
			//dump_neigbss(new_neig_bss);
		} else
		{
			/* found exist entry, update exist one */
			neig_bss->SignalStrength = new_neig_bss->SignalStrength;
			neig_bss->PhyNoise = new_neig_bss->PhyNoise;
			neig_bss->StationCount = new_neig_bss->StationCount;
			ret = RET_FAIL; /* Indicate caller to free new_neig_bss */
			//DEBUG("#### %s:%d #### Update exist", __FUNCTION__, __LINE__);
			//dump_neigbss(neig_bss);
		}
	}

	return ret;
}


int lcwl_get_rclass_by_chanspec(bcmwifi_rclass_type_t type, chanspec_t chanspec,
	bcmwifi_rclass_opclass_t *rclass)
{
	int ret = RET_FAIL;
	static chanspec_t last_chanspec = 0x00;
	static bcmwifi_rclass_opclass_t last_rclass = 0x00;
	static bcmwifi_rclass_type_t last_type = 0x00;

	if (type == last_type && last_rclass && chanspec == last_chanspec)
	{
		*rclass = last_rclass;
		ret = RET_OK;
	}
	else if (BCME_OK == bcmwifi_rclass_get_opclass(type, chanspec, rclass))
	{
		// *rclass = rclass;
		last_rclass = *rclass;
		last_chanspec = chanspec;
		ret = RET_OK;
	}

	return ret;
}


int lcwl_escanresults(char *ifname, bcm_event_t *data)
{
	int ret = RET_FAIL;
	bcm_event_t *event;
	uint32 status;
	//int event_type;
	wl_escan_result_v2_t* escan_data;
	wl_bss_info_v109_1_t *bi;
	uint32 max_ie_len = 0;

	LCWL_SCANRESULT_ENTRY *scanresult = NULL;
	int append_ok = 0;

	event = (bcm_event_t *)data;
	status = ntohl(event->event.status);
	//event_type = ntohl(event->event.event_type);

	escan_data = (wl_escan_result_v2_t*)(((void*)event) + sizeof(bcm_event_t));

	bi = (wl_bss_info_v109_1_t*) &escan_data->bss_info[0];

	// Prevent uint32 underflow that bypasses bounds check
	if (escan_data->buflen < WL_ESCAN_RESULTS_FIXED_SIZE) {
		return ret;
	}

	// buflen comes from the frame; keep it inside the received payload
	// (datalen was checked against the recv() length in lcwl_drv_evt_frame_ok())
	if (escan_data->buflen > ntohl(event->event.datalen)) {
		return ret;
	}

	max_ie_len = escan_data->buflen - WL_ESCAN_RESULTS_FIXED_SIZE;
	if (bi->ie_length > max_ie_len)
	{
		return ret;
	}

	// Prevent out-of-bounds tlvs pointer from ie_offset/length
	if ((bi->length > max_ie_len) || (bi->ie_offset > bi->length) ||
		(bi->ie_length > bi->length - bi->ie_offset)) {
		return ret;
	}

	DEBUG("#### %s:%d #### sync_id: %d, status:%d", __FUNCTION__, __LINE__,
		escan_data->sync_id, status);

	if (status == WLC_E_STATUS_PARTIAL)
	{
		LCWL_NEIGHBORBSS_ENTRY *scan_bss = calloc(1, sizeof(LCWL_NEIGHBORBSS_ENTRY));
		if (scan_bss)
		{
			(void)strlcpy(scan_bss->SSID, (char*)&bi->SSID, sizeof(scan_bss->SSID));
			util_etoa(scan_bss->BSSID, (unsigned char*)&bi->BSSID);
			scan_bss->SignalStrength = dBm2rcpi(bi->RSSI);
			scan_bss->PhyNoise = dBm2rcpi(bi->phy_noise);
			scan_bss->ChannelUtilization = 0;
			scan_bss->StationCount = 0;

			// parse QBSS IE for retrieving channel util. and sta. count.
			{
				uint32 tlvs_len = bi->ie_length;
				uint8_t *tlvs = (uint8_t *)(((uint8_t *)bi) + bi->ie_offset);

				dot11_qbss_load_ie_t *qbss_load_ie =
				(dot11_qbss_load_ie_t *)bcm_parse_tlvs(tlvs, tlvs_len,
					DOT11_MNG_QBSS_LOAD_ID);

			if (qbss_load_ie == NULL ||
				qbss_load_ie->length != (sizeof(*qbss_load_ie) - TLV_HDR_LEN))
			{
				/* doesn't support QBSS Load IE */
			}
			else
			{
				scan_bss->ChannelUtilization = qbss_load_ie->channel_utilization;
				scan_bss->StationCount = qbss_load_ie->station_count;
			}
			}

			//wf_chspec_ntoa(bi->chanspec, &(scan_bss->Channel));
			scan_bss->Channel = wf_chspec_primary20_chan(bi->chanspec);
			snprintf(scan_bss->ChannelBandwidth,
				sizeof(scan_bss->ChannelBandwidth), "%s",
				wf_chspec_to_bw_str(bi->chanspec));
			lcwl_get_rclass_by_chanspec(BCMWIFI_RCLASS_TYPE_GBL, (bi->chanspec),
				&(scan_bss->OpClass));

			append_ok = 0;

			/* Dispatch data by Radio */
			lcwl_Get_Scan_result(ifname, &scanresult);

			if (scanresult)
			{
				if (RET_OK == lcwl_Append_Scan_result(scanresult, scan_bss))
				{ //entry be appended
					append_ok = 1;
					ret = RET_OK;
				}
			}

			if (!append_ok)
				free(scan_bss);
		}
	}

	return ret;
}

int lcwl_get_per_chan_info(char *ifname, chanspec_t sub_chspec, char *buf, int length)
{
	return wl_iovar_getbuf(ifname, "per_chan_info", &sub_chspec, sizeof(chanspec_t), buf,
		length);
}

static int fill_cac_method_opclass(char *ifname, LCWL_CAC_METHOD *cac_method,
		LCWL_CAPABLE_OP_CLASSES *cap_op_class, int is_edcrs_eu, bool weather)
{
	char resbuf[PER_CHAN_INFO_BUF_LEN];
	int ret;
	uint8 channel;
	chanspec_t chanspec = 0;
	uint32 chinfo = 0, sub_chinfo;
	int band_index = 0;
	int i = 0, j = 0, k = 0, l = 0;
	LCWL_CAC_METHOD_OP_CLASS *OpClassChannels = NULL;
	struct band_info bi[] = {{MAXCHANNEL, WL_CHANSPEC_BAND_5G},
		{MAXCHANNEL, WL_CHANSPEC_BAND_6G},
		{MAX_CHANSPEC, MAX_CHANSPEC}};

	OpClassChannels = cac_method->OpClassChannels =
		(LCWL_CAC_METHOD_OP_CLASS*)malloc(sizeof(LCWL_CAC_METHOD_OP_CLASS) *
		cap_op_class->num_of_op_class);
	bzero(OpClassChannels,
		sizeof(LCWL_CAC_METHOD_OP_CLASS) * cap_op_class->num_of_op_class);
	cac_method->num_of_op_class_channel = cap_op_class->num_of_op_class;

	DEBUG("maximum capable opclasses=%d", cac_method->num_of_op_class_channel);

	if (is_edcrs_eu && weather)
	{
		cac_method->NumberOfSeconds = 600;
	} else {
		cac_method->NumberOfSeconds = 60;
	}
	DEBUG("cac_method->NumberOfSeconds=%d", cac_method->NumberOfSeconds);

	for (band_index = 0; bi[band_index].band != MAX_CHANSPEC; band_index++)
	{
		for (channel = 0; channel <= bi[band_index].max_channel; channel++)
		{
			chanspec = wf_create_20MHz_chspec(channel, bi[band_index].band);
			if (chanspec == INVCHANSPEC)
			{
				continue;
			}
			ret = lcwl_get_per_chan_info(ifname, chanspec, resbuf,
				PER_CHAN_INFO_BUF_LEN);
			if (ret < 0) {
				ERROR("%s Failed to get channel (0x%02x) info: %d\n",
					ifname, chanspec, ret);
				return RET_FAIL;
			}

			// only consider DFS channels
			sub_chinfo = dtoh32(*(uint32 *)resbuf);
			if (!(sub_chinfo & WL_CHAN_VALID_HW) ||
				!(sub_chinfo & WL_CHAN_VALID_SW) ||
				!(sub_chinfo & WL_CHAN_RADAR))
			{
				continue;
			}
			if (is_edcrs_eu) {
				if (!weather && (sub_chinfo & WL_CHAN_RADAR_EU_WEATHER)) {
					DEBUG("skipping channel [%d] "
						"since it is weather channel\n",
						channel);
					continue;
				}
				if (weather && !(sub_chinfo & WL_CHAN_RADAR_EU_WEATHER)) {
					DEBUG("skipping channel [%d] "
						"since it is NOT weather channel\n",
						channel);
					continue;
				}
			}
			for (i = 0; i < cap_op_class->num_of_op_class; i++)
			{
				for (j = 0; j < cap_op_class->op_classes[i].num_of_opChannels; j++)
				{
					if (channel == cap_op_class->op_classes[i].channels[j])
					{
						DEBUG("MATCH: channel=%d, opclass=%d", channel,
							cap_op_class->op_classes[i].op_class);
						goto out;
					}
				}

			}
out:
			for (j = 0; j < cap_op_class->num_of_op_class; j++)
			{
				if (OpClassChannels[j].op_class ==
						cap_op_class->op_classes[i].op_class)
				{
					break;
				}
			}
			if (j == cap_op_class->num_of_op_class)
			{
				OpClassChannels[k].op_class = cap_op_class->op_classes[i].op_class;
				OpClassChannels[k].channels[OpClassChannels[k].num_of_opChannels] =
					channel;
				DEBUG("add new oplass[%d], channel=%d", OpClassChannels[k].op_class,
					channel);
				OpClassChannels[k].num_of_opChannels++;
				k++;
			}
			else
			{
				int num_of_opChannels = OpClassChannels[j].num_of_opChannels;
				for (l = 0; l < num_of_opChannels; l++)
				{
					if (OpClassChannels[j].channels[l] == channel)
					{
						break;
					}
				}
				if (l == num_of_opChannels)
				{
					OpClassChannels[j].channels[num_of_opChannels] = channel;
					DEBUG("add new channel=%d for oplass[%d]",
							channel, OpClassChannels[j].op_class);
					OpClassChannels[j].num_of_opChannels++;
				}
			}
			DEBUG("num_of_op_class for DFS=%d", k);
		}
	}
	return chinfo;
}

static int __lcwl_get_cac_capability(char *ifname, LCWL_CAC_CAP *cac_cap)
{
	int ret = RET_OK;
	LCWL_CAPABLE_OP_CLASSES cap_op_class;
	char driver_cap[BUFLEN_1024] = {0};
	char *str = NULL;
	char *token = " ";
	char *saveptr = NULL;
	int cac_method_flag = 0;
	int method_count = 0;
	int i = 0;
	int method_index = -1;
	int is_edcrs_eu = 0;

	if (ifname == NULL)
	{
		ERROR("Invalid input parameters");
		return RET_FAIL;
	}

	lcwl_get_is_edcrs_eu(ifname, &is_edcrs_eu);
	DEBUG("is_edcrs_eu=[%d]", is_edcrs_eu);

	lcwl_get_driver_capability(ifname, driver_cap, sizeof(driver_cap));
	DEBUG("driver_cap=[%s]", driver_cap);

	str = strtok_r(driver_cap, token, &saveptr);

	while (str != NULL)
	{
		// Continous CAC is by default enabled
		if (!strcmp(str, "cac"))
		{
			cac_method_flag |= 1 << CAC_METHOD_CONTINOUS_CAC;
			method_count++;
		}
		else // supports 3+1 BGDFS
		if (!strcmp(str, "bgdfs"))
		{
			cac_method_flag |= 1 << CAC_METHOD_MIMO_DIMENSION_REDUCED_CAC;
			method_count++;
		}

		str = strtok_r(NULL, token, &saveptr);
	}

	if (method_count <= 0)
	{
		DEBUG("CAC is not supported for %s ???", ifname);
		return RET_OK;
	}
	DEBUG("cac_method_flag=0x%x, method_count=%d", cac_method_flag, method_count);
	method_count *= ((is_edcrs_eu) ? 2 : 1);

	bzero(&cap_op_class, sizeof(LCWL_CAPABLE_OP_CLASSES));
	lcwl_get_capable_op_classes(ifname, &cap_op_class);

	if (cap_op_class.num_of_op_class == 0)
	{
		// just return if we can't get capable op classes
		ERROR("Can't get cap op classes for %s", ifname);
		ret =  RET_NOT_FOUND;
		goto done;
	}

	cac_cap->cac_method =
		(LCWL_CAC_METHOD*)malloc(sizeof(LCWL_CAC_METHOD) * method_count);

	if (!cac_cap->cac_method)
	{
		ERROR("failed to malloc");
		ret =  RET_FAIL;
		goto done;
	}

	bzero(cac_cap->cac_method, sizeof(LCWL_CAC_METHOD) * method_count);
	cac_cap->num_of_cac_methods = method_count;

	for (i = 0; i < CAC_METHOD_MAX; i++)
	{
		if (cac_method_flag & (1 << i))
		{
			method_index++;
			cac_cap->cac_method[method_index].Method = i;
			DEBUG("support cac method=%d", cac_cap->cac_method[method_index].Method);

			fill_cac_method_opclass(ifname, &(cac_cap->cac_method[method_index]),
					&cap_op_class, is_edcrs_eu, 0);

			if (is_edcrs_eu)
			{
				method_index++;
				DEBUG("support cac method=%d, is_edcrs_eu=%d",
					cac_cap->cac_method[method_index].Method, is_edcrs_eu);
				cac_cap->cac_method[method_index].Method = i;
				fill_cac_method_opclass(ifname,
					&(cac_cap->cac_method[method_index]),
					&cap_op_class, is_edcrs_eu, 1);
			}
		}
	}

	DEBUG("get cap op classes for %s", ifname);
	ret = RET_OK;

done:
	if (cap_op_class.op_classes)
	{
		free(cap_op_class.op_classes);
	}

	return ret;
}

int lcwl_get_cac_capability(char *ifname, LCWL_CAC_CAP *cac_cap)
{
	int ret = RET_FAIL;
	int i = 0;
	int hit = 0;
	LCWL_CAC_CAP_CACHE *cache_ptr = NULL;
	LCWL_CAC_CAP_CACHE *iter = NULL;
	char curr_band[LEN_MIN] = "";

	if (ifname == NULL) {
		ERROR("Invalid input parameters");
		return RET_FAIL;
	}

	/* Normally we read the data from driver and store it into
	  * the cache only when this daemon is launched for the
	  * first time and the "band" gets changed.
	  */

	lcwl_get_band(ifname, curr_band, LEN_MIN);

	for (i = 0; i < MAX_LOCAL_RADIO_NUM; i++)
	{
		iter = &(g_cac_cap_cache[i]);

		if (iter)
		{
			if (!strncmp(iter->ifname, ifname, strlen(ifname)))
			{ //found slot
				cache_ptr = iter;

				//Check current band match with cache or not
				if (!strncmp(iter->band, curr_band, strlen(curr_band)))
				{
					hit = 1;
					DEBUG("hit=%d !!", hit);
				}
				break;
			}

			if (cache_ptr == NULL && strlen(iter->ifname) == 0)
			{ //Find first empty slot for new cache
				cache_ptr = iter;
			}
		}
	}

	DEBUG("hit=%d cache_ptr=%p !!", hit, cache_ptr);

	//create/update cache
	if (hit != 1 && cache_ptr != NULL)
	{
		LCWL_CAC_CAP *cache_cac_cap = &(cache_ptr->cac_cap);

		//Release old cache
		if (cache_cac_cap->cac_method)
		{
			int i;
			for (i = 0; i < cache_cac_cap->num_of_cac_methods; i++)
			{
				if (cache_cac_cap->cac_method[i].OpClassChannels)
				{
					free(cache_cac_cap->cac_method[i].OpClassChannels);
				}
			}
			free(cache_cac_cap->cac_method);
			bzero(cache_cac_cap, sizeof(LCWL_CAC_CAP));
		}

		(void)strlcpy(cache_ptr->ifname, ifname, sizeof(cache_ptr->ifname));
		(void)strlcpy(cache_ptr->band, curr_band, sizeof(cache_ptr->band));

		// collect cac cap and write into the cache
		__lcwl_get_cac_capability(ifname, cache_cac_cap);

		if (cache_cac_cap->cac_method)
		{
			hit = 1;
			NOTICE("Update cache   ok hit=%d !!", hit);
			DEBUG("cache_ptr: ifname:%s num_of_cac_methods:%d",
			cache_ptr->ifname, cache_cac_cap->num_of_cac_methods);
		}
		else
		{
			NOTICE("Update cache fail hit=%d !!", hit);
		}
	}

	DEBUG("cache_ptr=%p hit=%d", cache_ptr, hit);

	// In most cases, gets data from cache
	if ((hit == 1) && cache_ptr)
	{
		cac_cap->num_of_cac_methods = cache_ptr->cac_cap.num_of_cac_methods;
		cac_cap->cac_method = cache_ptr->cac_cap.cac_method;

		NOTICE("retrieve cache hit=%d band:%s num_of_cac_methods:%d",
			hit, cache_ptr->band, cac_cap->num_of_cac_methods);

		ret = RET_OK;
	}

	return ret;
}

int lcwl_is_cac_status_init(char *intf_name)
{
	int ret = RET_OK;
	int radio_index = -1;
	LCWL_CACSTATUS_ENTRY *cac_status = NULL;

	if (!intf_name)
	{
		return RET_FAIL;
	}
	else
	{
		sscanf(intf_name, "wl%d", &radio_index);

		DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
			intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		cac_status = g_cac_status[radio_index];

		if (!cac_status)
		{
			return 0;
		}
		else
		{
			return 1;
		}
	}
}

// get g_cac_status(internal data) for a radio
int lcwl_get_cac_status_by_ifname(char *intf_name, LCWL_CACSTATUS_ENTRY **out_cac_status)
{
	int ret = RET_OK;
	int radio_index = -1;
	LCWL_CACSTATUS_ENTRY *cac_status = NULL;

	if (!intf_name)
	{
		return RET_FAIL;
	}
	else
	{
		sscanf(intf_name, "wl%d", &radio_index);

		DEBUG("#### %s:%d #### %s radio_index:%d", __FUNCTION__, __LINE__,
			intf_name, radio_index);

		if (radio_index > (MAX_LOCAL_RADIO_NUM-1) || radio_index < 0)
			return ret;

		cac_status = g_cac_status[radio_index];

		if (!cac_status)
		{
			cac_status = calloc(1, sizeof(LCWL_CACSTATUS_ENTRY));
			if (!cac_status)
			{
				goto out;
			}
			INIT_LIST_HEAD(cac_status->hook);
			INIT_LIST_HEAD(cac_status->avail_channel_list);
			INIT_LIST_HEAD(cac_status->non_occupancy_channel_list);
			INIT_LIST_HEAD(cac_status->active_channel_list);
			g_cac_status[radio_index] = cac_status;
		}

out:
		*out_cac_status = (cac_status);

		if (*out_cac_status)
		{
			DEBUG("#### %s:%d ####", __FUNCTION__, __LINE__);
			ret = RET_OK;
		}
		else
		{
			ERROR("failed to get cac_status for %s", intf_name);
			ret = RET_FAIL;
		}
	}
	return ret;
}

static int lcwl_set_cac_channel_list
	(struct list_head *channel_list, chanspec_t curr_chanspec, int op)
{
	int ret = RET_OK;
	LCWL_CAC_CHANNEL_ENTRY *channel_entry = NULL;

	if (!channel_list)
	{
		ERROR("list_head is NULL");
		return RET_FAIL;
	}

	// op: 1 -> add/update
	// op: 2 -> remove
	if (op == 1)
	{
		int found = 0;
		LIST_FOR_EACH_SAFE_POS(channel_list, channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
		{
			if (channel_entry->Chanspec == curr_chanspec)
			{
				// just update the start_time
				bcm_libc_clock_gettime(CLOCK_MONOTONIC, &channel_entry->Start_time);
				found = 1;
				ERROR("found an existing entry, just update it!");
				break;
			}
		}

		if (!found) //add new
		{
			channel_entry = calloc(1, sizeof(LCWL_CAC_CHANNEL_ENTRY));
			if (channel_entry)
			{
				uint8_t rclass = 0;

				bcm_libc_clock_gettime(CLOCK_MONOTONIC, &channel_entry->Start_time);
				channel_entry->Chanspec = curr_chanspec;
				lcwl_get_rclass_by_chanspec(BCMWIFI_RCLASS_TYPE_GBL,
					curr_chanspec, &rclass);
				channel_entry->OpClass = rclass;
				channel_entry->Channel = CHSPEC_CHANNEL(curr_chanspec);
				list_add_tail(channel_list, (&(channel_entry->hook)));
				DEBUG("Add to list: OpClass=%d, Channel=%d",
					channel_entry->OpClass, channel_entry->Channel);
			}
			else
			{
				ERROR("failed to calloc channel_entry!");
				return RET_FAIL;
			}
		}
	}
	else if (op == 2)
	{
		LIST_FOR_EACH_SAFE_POS(channel_list, channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
		{
			DEBUG("FOREACH: OpClass=%d, Channel=%d",
				channel_entry->OpClass, channel_entry->Channel);
			DEBUG("FOREACH: channel_entry->Chanspec=0x%x, curr_chanspec=0x%x",
				channel_entry->Chanspec, curr_chanspec);
			if (channel_entry->Chanspec == curr_chanspec)
			{
				list_del(&(channel_entry->hook));
				free(channel_entry);
				DEBUG("found an existing entry, delete it!");
			}
		}
	}
	return ret;
}

int lcwl_handle_cac_state_changed(char *ifname, bcm_event_t *data)
{
	int ret = RET_OK;
	bcm_event_t *event;
	uint32 status;
	int event_type;
	wlc_cac_event_t *ce = NULL;
	wl_dfs_status_all_t *dfs_status_all;

	event = (bcm_event_t *)data;
	status = ntohl(event->event.status);
	event_type = ntohl(event->event.event_type);

	ce = (wlc_cac_event_t*)(((void*)event) + sizeof(bcm_event_t));

	DEBUG("cac event type=%d status=%d, ver=%d or len=%d or type=%d\n",
			event_type, status, ce->version, ce->length, ce->type);

	if (ce->version != WLC_E_CAC_STATE_VERSION ||
			ce->length < sizeof(*ce) ||
			ce->type != WLC_E_CAC_STATE_TYPE_DFS_STATUS_ALL)
	{
		ERROR("%s:unsupported cac event ver=%d or len=%d or type=%d\n",
			__func__, dtoh16(ce->version), dtoh16(ce->length), dtoh16(ce->type));
		return RET_OK;
	}

	if (!(dfs_status_all = &ce->scan_status))
	{
		ERROR("No scan_status!\n");
		ret = RET_FAIL;
	}

	if (dfs_status_all->version != WL_DFS_STATUS_ALL_VERSION)
	{
		ERROR("\twl_dfs_status_all_t->version(%d) is not supported\n",
			dfs_status_all->version);
		return RET_FAIL;
	}

	/* Maximum number of cores possible in a radio is 2 incase of supporting BGDFS.
	 * (refer to blanket_get_dfs_status_all())
	 */
	if (dfs_status_all->num_sub_status > 2)
	{
		ERROR("num_sub_status (%d) exceeds maximum allowed (2)\n",
			dfs_status_all->num_sub_status);
		return RET_FAIL;
	}

	/* dfs_sub_status[] entries must lie inside the received payload */
	if ((OFFSETOF(wlc_cac_event_t, scan_status.dfs_sub_status) +
		(dfs_status_all->num_sub_status * sizeof(wl_dfs_sub_status_t))) >
		ntohl(event->event.datalen))
	{
		ERROR("num_sub_status (%d) exceeds event datalen (%u)\n",
			dfs_status_all->num_sub_status, ntohl(event->event.datalen));
		return RET_FAIL;
	}

	if (dfs_status_all->num_sub_status > 0)
	{
		LCWL_CACSTATUS_ENTRY *cac_status_head = NULL; //internal data

		lcwl_get_cac_status_by_ifname(ifname, &cac_status_head);

		if (cac_status_head)
		{
			int count;

			for (count = 0; count < dfs_status_all->num_sub_status; ++count)
			{
				wl_dfs_sub_status_t *sub = &dfs_status_all->dfs_sub_status[count];
				char chanspec_str[CHANSPEC_STR_LEN];
				(void) chanspec_str;
				(void) dfs_cacstate_str;

				DEBUG("\t@%d: ", count);
				if (sub->state >= WL_DFS_CACSTATES)
				{
					ERROR("Unknown dfs state %d", sub->state);
					continue;
				}

				DEBUG("state: [%s], time elapsed: %dms, chanspec: %s (0x%04X) \n",
						dfs_cacstate_str[sub->state], sub->duration,
						wf_chspec_ntoa(sub->chanspec, chanspec_str),
						sub->chanspec);

				if (sub->state == WL_DFS_CACSTATE_PREISM_CAC) /* CAC in progress */
				{
					// add an entry and append to active_channel_list
					ret = lcwl_set_cac_channel_list(
					&(cac_status_head->active_channel_list),
					sub->chanspec, 1);
				}
				else if (sub->state == WL_DFS_CACSTATE_ISM) /* ISM in progress */
				{
					// finished CAC, and entering to ISM
					// 1. add an new entry and append to avail_channel_list
					ret = lcwl_set_cac_channel_list(
					&(cac_status_head->avail_channel_list),
					sub->chanspec, 1);

					// 2. remove the existing entry from active_channel_list
					ret = lcwl_set_cac_channel_list(
					&(cac_status_head->active_channel_list),
					sub->chanspec, 2);
				}
				else if (sub->state == WL_DFS_CACSTATE_IDLE)
				{
					// remove the existing entry from active_channel_list
					// while receiving event with "idle" state
					// it might happen when bss is going to down
					// druing the ongoing CAC
					ret = lcwl_set_cac_channel_list(
					&(cac_status_head->active_channel_list),
					sub->chanspec, 2);
				}
			}
		}
	}

	return ret;
}

int lcwl_set_inactive_dfs_chan(char *ifname)
{
	char resbuf[PER_CHAN_INFO_BUF_LEN];
	int ret;
	uint8 channel;
	chanspec_t chanspec = 0;
	uint32 chinfo = 0, sub_chinfo;
	int band_index = 0;

	struct band_info bi[] = {{MAXCHANNEL, WL_CHANSPEC_BAND_5G},
		{MAXCHANNEL, WL_CHANSPEC_BAND_6G},
		{MAX_CHANSPEC, MAX_CHANSPEC}};
	LCWL_CACSTATUS_ENTRY *cac_status_head = NULL;

	for (band_index = 0; bi[band_index].band != MAX_CHANSPEC; band_index++)
	{
		for (channel = 0; channel <= bi[band_index].max_channel; channel++)
		{
			chanspec = wf_create_20MHz_chspec(channel, bi[band_index].band);
			if (chanspec == INVCHANSPEC)
			{
				continue;
			}
			ret = lcwl_get_per_chan_info(ifname, chanspec, resbuf,
				PER_CHAN_INFO_BUF_LEN);
			if (ret < 0) {
				ERROR("%s Failed to get channel (0x%02x) info: %d\n",
					ifname, chanspec, ret);
				return RET_FAIL;
			}

			sub_chinfo = dtoh32(*(uint32 *)resbuf);
			if (!(sub_chinfo & WL_CHAN_VALID_HW) ||
				!(sub_chinfo & WL_CHAN_VALID_SW) ||
				!(sub_chinfo & WL_CHAN_RADAR) ||
				!(sub_chinfo & WL_CHAN_INACTIVE))
			{
				continue;
			}

			if (!cac_status_head)
			{
				lcwl_get_cac_status_by_ifname(ifname, &cac_status_head);
			}
			if (cac_status_head)
			{
				// add an entry and append to non_occupancy_channel_list
				struct list_head *channel_list = NULL;
				LCWL_CAC_CHANNEL_ENTRY *channel_entry = NULL;

				channel_list = &(cac_status_head->non_occupancy_channel_list);
				channel_entry = calloc(1, sizeof(LCWL_CAC_CHANNEL_ENTRY));
				if (channel_entry)
				{
					uint8_t rclass = 0;

					bcm_libc_clock_gettime(CLOCK_MONOTONIC,
						&channel_entry->Start_time);
					channel_entry->Chanspec = chanspec;
					lcwl_get_rclass_by_chanspec(BCMWIFI_RCLASS_TYPE_GBL,
						chanspec, &rclass);
					channel_entry->OpClass = rclass;
					channel_entry->Channel = CHSPEC_CHANNEL(chanspec);
					channel_entry->Seconds = 60 * GET_INACT_TIME(sub_chinfo);
					list_add_tail(channel_list, (&(channel_entry->hook)));
					DEBUG("Add to list: OpClass=%d, Channel=%d, seconds=%d",
							channel_entry->OpClass,
							channel_entry->Channel,
							channel_entry->Seconds);
				}
			}

			DEBUG("%s: sub_chspec 0x%04x(channel:%d) info %08x (%s, %d minutes)\n",
				ifname, chanspec, channel, sub_chinfo,
				(sub_chinfo & WL_CHAN_INACTIVE) ? "inactive" :
				((sub_chinfo & WL_CHAN_PASSIVE) ? "passive" : "active"),
				GET_INACT_TIME(sub_chinfo));
		}
	}
	return chinfo;
}

int lcwl_handle_radar_detected(char *ifname, bcm_event_t *data)
{
	int ret = RET_OK;
	uint32 reason = 0;
	wl_event_radar_detect_data_t *radar_data = NULL;
	LCWL_CACSTATUS_ENTRY *cac_status_head = NULL; //internal data

	radar_data = (wl_event_radar_detect_data_t*)(((void*)data) + sizeof(bcm_event_t));
	reason = (data->event.reason);

	DEBUG("Ifname[%s] RADAR DETECTED, current chanspec[0x%x],"
			"target chanspec[0x%x], reason[%d]\n", ifname,
			radar_data->current_chanspec, radar_data->target_chanspec, reason);

	lcwl_get_cac_status_by_ifname(ifname, &cac_status_head);
	if (cac_status_head)
	{
		LCWL_CAC_CHANNEL_ENTRY *channel_entry;

		// remove entry from avail_channel_list
		ret = lcwl_set_cac_channel_list(&(cac_status_head->avail_channel_list),
		radar_data->current_chanspec, 2);

		// remove entry from active_channel_list
		ret = lcwl_set_cac_channel_list(&(cac_status_head->active_channel_list),
		radar_data->current_chanspec, 2);

		//clear non_occupancy_channel_list first
		LIST_FOR_EACH_SAFE_POS(&(cac_status_head->non_occupancy_channel_list),
			channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
		{
			list_del(&(channel_entry->hook));
			free(channel_entry);
		}
		// read the data of "per_chan_info" (WL IOVAR) and
		// then create the non_occupancy_channel_list in g_cac_status
		// when receiving radar detected event
		lcwl_set_inactive_dfs_chan(ifname);
	}

	return ret;
}

/*
    check netdev exist or not
 */
int lcwl_exist_netdev(char *ifname)
{
	char cli_cmd[LEN_MID] = "";
	int ret = RET_FAIL;
	FILE *fp = NULL;
	size_t line_sz = 0;
	char *line_str = NULL;
	ssize_t nread = 0;
	int scan_arg_cnt = 0;
	char devname[LEN_MIN]  = {0};

	if (!ifname)
		return ret;

	/* ifname may originate from NVRAM (e.g. lan_ifname/lan1_ifname), which must be
	 * treated as attacker-influenced. Reject anything that isn't a well-formed
	 * interface name before it is interpolated into the popen() command line below.
	 */
	if (!genutil_validateIfname(ifname))
		return ret;

	snprintf(cli_cmd, sizeof(cli_cmd), "grep -e '^[ ]*%s:' /proc/net/dev 2>/dev/null", ifname);

	fp = popen(cli_cmd, "r");
	if (fp != NULL)
	{
		DEBUG("#### %s:%d ####", __FUNCTION__, __LINE__);
		while ((nread = getline(&line_str, &line_sz, fp)) != (-1))
		{
			if (line_str)
			{
				scan_arg_cnt = sscanf(line_str, "%s:", devname);
				if (scan_arg_cnt)
				{
					if (!strncmp(ifname, devname, strlen(devname)-1))
					{
						ret = RET_OK;
						break;
					}

				}
			}
		}
	}

	if (line_str)
		free(line_str);

	DEBUG("ifname:%s ret:%d", ifname, ret);

	if (fp != NULL)
		pclose(fp);

	return ret;
}

/* return value : bit 0 mean is wl nic
 *                bit 1 mean is dhd
 * So wl nic intf will be 0x01
 * dhd intf will be 0x02
 */
int lcwl_is_wlintf(char *ifname)
{
	int is_wl = 0; //dhd also is a wl
	int is_dhd = 0;

	if (ifname)
	{
		//ERROR("wl_probe(%s):%d", ifname, wl_probe(ifname));

		is_dhd = (dhd_probe(ifname) == 0);

		if (!is_dhd)
		{
			//ERROR("dhd_probe(%s):%d", ifname, dhd_probe(ifname));
			is_wl = (wl_probe(ifname) != -1);
		}

		DEBUG("%s dhd:%d wl:%d", ifname, is_dhd, is_wl);
	}
	return (is_dhd << 1) |(is_wl << 0);
}

#ifndef ETHER_TYPE_BRCM
#define ETHER_TYPE_BRCM 0x886c
#endif

//Per physical wl adapter need one socket.
int lcwl_drvsocket_init(char *ifname, int *out_socket)
{
	struct ifreq ifr;
	struct sockaddr_ll ll;
	size_t rcv_buf_size = (512*1024);
	size_t snd_buf_size = (512*1024);
	socklen_t buf_size = sizeof(rcv_buf_size);
	int drv_socket = -1;
	int ret = RET_FAIL;
	int rc = 0;

	*out_socket = -1;
	lcwl_event_subscribe(ifname);

	drv_socket = socket(PF_PACKET, SOCK_RAW, htons(ETHER_TYPE_BRCM));
	if (drv_socket < 0) {
		ERROR("open socket error!!");
		return ret;
	}

	/* Let's bump up the sock buffer sizes for the driver socket
	 * to make sure we don't loose any events from the driver.
	 */
	if ((setsockopt(drv_socket, SOL_SOCKET, SO_RCVBUF, &rcv_buf_size, buf_size)) < 0) {
		ERROR("%s: Error setting SO_RCVBUF errno=%d", __FUNCTION__, errno);
	}
	if ((setsockopt(drv_socket, SOL_SOCKET, SO_SNDBUF, &snd_buf_size, buf_size)) < 0) {
		ERROR("%s: Error setting SO_SNDBUF errno=%d", __FUNCTION__, errno);
	}

	/* Read back and log the values for reference */
	rcv_buf_size = snd_buf_size = 0;
	if ((getsockopt(drv_socket, SOL_SOCKET, SO_RCVBUF, &rcv_buf_size, &buf_size)) < 0) {
		ERROR("%s: Error getting SO_RCVBUF errno=%d", __FUNCTION__, errno);
	}
	if ((getsockopt(drv_socket, SOL_SOCKET, SO_SNDBUF, &snd_buf_size, &buf_size)) < 0) {
		ERROR("%s: Error getting SO_SNDBUF errno=%d", __FUNCTION__, errno);
	}

	NOTICE("%s: Sock buffer size  SO_RCVBUF=%zu  SO_SNDBUF=%zu",
			__FUNCTION__, rcv_buf_size, snd_buf_size);

	memset(&ifr, 0, sizeof(ifr));

	(void)strlcpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));

	if ((rc = ioctl(drv_socket, SIOCGIFINDEX, &ifr)) < 0) {
		DEBUG("%s, ioctl(SIOCGIFINDEX), close drvSocket %d rc:%d",
			ifr.ifr_name, drv_socket, rc);
		close(drv_socket);
		return ret;
	}

	memset(&ll, 0, sizeof(ll));
	ll.sll_family = AF_PACKET;
	ll.sll_protocol = htons(ETHER_TYPE_BRCM);
	ll.sll_ifindex = ifr.ifr_ifindex;

	if (bind(drv_socket, (struct sockaddr *) &ll, sizeof(ll)) < 0) {
		ERROR("%s, bind fail, close drvSocket %d!!",
			ifname, drv_socket);
		close(drv_socket);
		return ret;
	}

	NOTICE("%s[idx:%d]: drvsocket %d opened proto:0x%04X", ifr.ifr_name, ifr.ifr_ifindex,
		drv_socket, htons(ETHER_TYPE_BRCM));

	*out_socket = drv_socket;

	return RET_OK;
}


/* Returns 1 if a raw ETHER_TYPE_BRCM frame of len bytes is a well-formed
 * WL driver event, 0 otherwise. The frame comes from a PF_PACKET socket,
 * so every header field is untrusted until checked here.
 */
static int
lcwl_drv_evt_frame_ok(const bcm_event_t *evt, size_t len)
{
	uint32 datalen;

	if (len < sizeof(bcm_event_t))
	{
		NOTICE("drop event, short frame len=%zu < %zu", len, sizeof(bcm_event_t));
		return 0;
	}

	if ((ntohs(evt->bcm_hdr.subtype) != BCMILCP_SUBTYPE_VENDOR_LONG) ||
		(evt->bcm_hdr.version != BCMILCP_BCM_SUBTYPEHDR_VERSION) ||
		(ntohs(evt->bcm_hdr.length) < BCMILCP_BCM_SUBTYPEHDR_MINLENGTH) ||
		(ntohs(evt->bcm_hdr.usr_subtype) != BCMILCP_BCM_SUBTYPE_EVENT) ||
		(memcmp(BRCM_OUI, evt->bcm_hdr.oui, sizeof(evt->bcm_hdr.oui)) != 0))
	{
		NOTICE("drop event, bad bcmeth header");
		return 0;
	}

	/* Payload offset depends on the wl_event_msg_t layout */
	if (ntohs(evt->event.version) != BCM_EVENT_MSG_VERSION)
	{
		NOTICE("drop event, unsupported version %u", ntohs(evt->event.version));
		return 0;
	}

	datalen = ntohl(evt->event.datalen);
	if (datalen > len - sizeof(bcm_event_t))
	{
		NOTICE("drop event, datalen %u exceeds frame payload %zu", datalen,
			len - sizeof(bcm_event_t));
		return 0;
	}

	return 1;
}

/* Returns 1 if the event's ifname belongs to the interface the socket is
 * bound to: sock_ifname itself ("wl0") or one of its virtual interfaces
 * ("wl0.1"). A frame must not name an interface other than the one it
 * arrived on.
 */
static int
lcwl_event_ifname_matches_sock(const char *ifname, const char *sock_ifname)
{
	size_t n;

	if (sock_ifname == NULL)
		return 0;

	n = strlen(sock_ifname);
	if (strncmp(ifname, sock_ifname, n) != 0 ||
		(ifname[n] != '\0' && ifname[n] != '.'))
	{
		NOTICE("drop event, ifname %.*s does not match socket %s",
			BCM_MSG_IFNAME_MAX, ifname, sock_ifname);
		return 0;
	}
	return 1;
}

/* Minimum payload (bytes after bcm_event_t) each dispatched handler reads */
static uint32
lcwl_drv_evt_min_datalen(int type)
{
	switch (type)
	{
		case WLC_E_PROBREQ_MSG_RX:
			return sizeof(wl_event_rx_frame_data_t);
		case WLC_E_ESCAN_RESULT:
			return WL_ESCAN_RESULTS_FIXED_SIZE;
		case WLC_E_CAC_STATE_CHANGE:
			return sizeof(wlc_cac_event_t);
		case WLC_E_RADAR_DETECTED:
			return sizeof(wl_event_radar_detect_data_t);
		default:
			return 0;
	}
}

static int
lcwl_drv_evt_handle(void *data, const char *sock_ifname)
{
	int ret = RET_FAIL;
	int type = WLC_E_LAST;
	char *ifname = NULL;
	bcm_event_t *evt = (bcm_event_t *)data;

	//Drop All event when operate on mesh mode.

	if (Get_last_mesh_mode() == 1)
		return ret;

	type = ntohl(evt->event.event_type);
	ifname = evt->event.ifname;

	if (!lcwl_event_ifname_ok(ifname))
		return ret;

	if (!lcwl_event_ifname_matches_sock(ifname, sock_ifname))
		return ret;

	if (ntohl(evt->event.datalen) < lcwl_drv_evt_min_datalen(type))
	{
		NOTICE("%s: drop event type:%d, datalen %u too short", ifname, type,
			ntohl(evt->event.datalen));
		return ret;
	}

//    NOTICE("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);

	switch (type)
	{
//      	case WLC_E_ASSOC:
		case WLC_E_ASSOC_IND:
//		case WLC_E_REASSOC:
//		case WLC_E_REASSOC_IND:
//		case WLC_E_DISASSOC:
		case WLC_E_DISASSOC_IND:
			/* associate/diassociate STA History */
			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			lcwl_assoc_event_handle(ifname, evt);
			break;

		case WLC_E_PROBREQ_MSG_RX:
			/* Retrieve RSSI for unassociate STA */
//			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			lcwl_handle_probe_rx(ifname, evt);
			break;

		case WLC_E_ESCAN_RESULT:
			/* ESCAN done, Retrieve the result by Scan ID */
			NOTICE("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			lcwl_escanresults(ifname, evt);
			break;

		case WLC_E_RRM:
			/* Meansurement Report */
			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			break;

		case WLC_E_LINK: //Trigger SCAN when BSS up
			DEBUG("%s: type:%d [%s] FLAG:0x%X WLC_EVENT_MSG_LINK:%X",
				ifname, type, WLC_EVENT_STRING[type],
				ntohs(evt->event.flags), WLC_EVENT_MSG_LINK);
			if (ntohs(evt->event.flags) & WLC_EVENT_MSG_LINK) //BSS UP
			{
				if (scan_behavior & TRIG_SCAN_ON_E_LINK)
				{
					DEBUG("Trigger scan %s: type:%d [%s]", ifname, type,
						WLC_EVENT_STRING[type]);
					lcwl_trigger_scan(ifname);
				}
			}
			break;

		case WLC_E_AP_CHAN_CHANGE:
			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			//lcwl_trigger_scan(ifname);
			break;

		case WLC_E_CAC_STATE_CHANGE:
			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			lcwl_handle_cac_state_changed(ifname, evt);
			break;

		case WLC_E_RADAR_DETECTED:
			DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			lcwl_handle_radar_detected(ifname, evt);
			break;

		default:
			//DEBUG("%s: type:%d [%s]", ifname, type, WLC_EVENT_STRING[type]);
			break;
	}

	return ret;
}

/* Recv data from driver socket */
int
lcwl_drvsocket_recv(int fd, const char *sock_ifname)
{
	void *buf = NULL;
	int rc = 0;
	buf = malloc(8192);

	if (buf == NULL) {
		ERROR("%s:Invalid input parameters ", __FUNCTION__);
		goto error;
	}
	memset(buf, 0, 8192);

	//DEBUG("%s: fd:%d", __FUNCTION__, fd);

	rc = recv(fd, buf, 8192, MSG_DONTWAIT);
	if (rc > 0)
	{
		/* Reject short/malformed/forged frames before treating buf as a
		 * bcm_event_t; lcwl_drv_evt_handle() and its callees index into the
		 * header fields and trust event.datalen after this check.
		 */
		if (!lcwl_drv_evt_frame_ok((bcm_event_t *)buf, (size_t)rc)) {
			goto error;
		}
		lcwl_drv_evt_handle(buf, sock_ifname);
	}

error:
	if (buf)
		free(buf);

	return RET_OK;
}


#define EAPD_WL_EVENTING_MASK_LEN \
	MAX(WL_EVENTING_MASK_LEN, (ROUNDUP(WLC_E_LAST, NBBY)/NBBY))

void lcwl_event_subscribe(char *ifname)
{
	int ret;
	/* apply bitvec to driver */
	uchar bitvec[EAPD_WL_EVENTING_MASK_LEN];
	uchar buf_param[WLC_IOCTL_MAXLEN], buf[WLC_IOCTL_MAXLEN];
	eventmsgs_ext_t *eventmask;

	if (lcwl_is_wlintf(ifname) == 0x00) //subscribe on Wifi intf only
		return;

	memset(bitvec, 0, EAPD_WL_EVENTING_MASK_LEN);

	DEBUG("#### %s:%d #### ifname:%s ", __FUNCTION__, __LINE__, ifname);

	/* get current bitvec value */
	memset(buf_param, 0, sizeof(buf_param));
	eventmask = (eventmsgs_ext_t *)buf_param;
	eventmask->ver = EVENTMSGS_VER;
	eventmask->command = EVENTMSGS_NONE;
	eventmask->len = EAPD_WL_EVENTING_MASK_LEN;
	ret = wl_iovar_getbuf(ifname, "event_msgs_ext",
		(void *)buf_param, EVENTMSGS_EXT_STRUCT_SIZE,
		(void *)buf, sizeof(buf));
	if (ret) {
		NOTICE("Get event_msg error %d on %s[%s]",
			ret, ifname, ifname);
		return;
	}
	eventmask = (eventmsgs_ext_t *)buf;
	(void)memcpy_s(bitvec, sizeof(bitvec), eventmask->mask, eventmask->len);

	/* Subscribe event */
//	setbit(bitvec, WLC_E_ASSOC);
	setbit(bitvec, WLC_E_ASSOC_IND);
//	setbit(bitvec, WLC_E_DISASSOC);
	setbit(bitvec, WLC_E_DISASSOC_IND);
//	setbit(bitvec, WLC_E_RRM);
	setbit(bitvec, WLC_E_PROBREQ_MSG_RX);

	setbit(bitvec, WLC_E_ESCAN_RESULT);

	setbit(bitvec, WLC_E_LINK);
//	setbit(bitvec, WLC_E_AP_CHAN_CHANGE);

	WLC_EVENT_STRING[WLC_E_ASSOC]          = TO_STR(WLC_E_ASSOC);
	WLC_EVENT_STRING[WLC_E_ASSOC_IND]      = TO_STR(WLC_E_ASSOC_IND);
	WLC_EVENT_STRING[WLC_E_DISASSOC]       = TO_STR(WLC_E_DISASSOC);
	WLC_EVENT_STRING[WLC_E_DISASSOC_IND]   = TO_STR(WLC_E_DISASSOC_IND);
	WLC_EVENT_STRING[WLC_E_RRM]            = TO_STR(WLC_E_RRM);
	WLC_EVENT_STRING[WLC_E_PROBREQ_MSG_RX] = TO_STR(WLC_E_PROBREQ_MSG_RX);

	WLC_EVENT_STRING[WLC_E_ESCAN_RESULT]   = TO_STR(WLC_E_ESCAN_RESULT);

	WLC_EVENT_STRING[WLC_E_LINK]           = TO_STR(WLC_E_LINK);
//    WLC_EVENT_STRING[WLC_E_AP_CHAN_CHANGE] = TO_STR(WLC_E_AP_CHAN_CHANGE);
	WLC_EVENT_STRING[WLC_E_CAC_STATE_CHANGE] = TO_STR(WLC_E_CAC_STATE_CHANGE);
	WLC_EVENT_STRING[WLC_E_RADAR_DETECTED] = TO_STR(WLC_E_RADAR_DETECTED);

	memset(buf_param, 0, sizeof(buf_param));
	eventmask = (eventmsgs_ext_t*)buf_param;
	eventmask->ver = EVENTMSGS_VER;
	eventmask->command = EVENTMSGS_SET_MASK;
	eventmask->len = EAPD_WL_EVENTING_MASK_LEN;
	(void)memcpy_s(eventmask->mask, EAPD_WL_EVENTING_MASK_LEN, bitvec, sizeof(bitvec));
	ret = wl_iovar_setbuf(ifname, "event_msgs_ext",
	(void *)buf_param, sizeof(bitvec) + EVENTMSGS_EXT_STRUCT_SIZE,
	(void *)buf, sizeof(buf));

	DEBUG("#### %s:%d #### ifname:%s done ret:%d sizeof(buf):%zu sizeof(bitvec):%zu",
		__FUNCTION__, __LINE__, ifname, ret, sizeof(buf), sizeof(bitvec));

	return;
}

int lcwl_get_manufacturer(char *buf, UINT32 bufLen)
{
	return bcmUtl_getManufacturer(buf, bufLen);
}
int lcwl_get_manufacturer_model(char *buf, UINT32 bufLen)
{
	const char *fileName = "/proc/environment/boardid";
	UINT32 len;
	FILE *fp = NULL;

	if (buf == NULL)
	{
		bcmuLog_error("NULL buf!");
		return BCMRET_INVALID_ARGUMENTS;
	}

	if ((fp = fopen(fileName, "r")) == NULL)
	{
		bcmuLog_notice("failed to open file %s. Could be cfe boot image.", fileName);
		return BCMRET_INTERNAL_ERROR;
	}

	if (fgets(buf, bufLen-1, fp) == NULL)
	{
		bcmuLog_error("Could not read %s", fileName);
		fclose(fp);
		return BCMRET_INTERNAL_ERROR;
	}
	fclose(fp);

	len = strlen(buf);

	if ((len > 0) && (buf[len-1] == '\n'))  //remove char '\n'
	{
		buf[len-1] = '\0';
		len = strlen(buf);
	}

	return 0;
}
int lcwl_get_serial_number(char *buf, UINT32 bufLen)
{
	return bcmUtl_getSerialNumber(buf, bufLen);
}

// 0: Represents P < -109.5 dBm
// 1-219: Power levels in the range -109.5 <= P < 0 are represented by RCPI = 2 x(P + 110)
// 220: Represents P >= 0 dBm
// 221-254: Reserved
int dBm2rcpi(int rssi)
{
	if (rssi < -110)
	{
		return 0;
	}
	else if (rssi >= 0)
	{
		return 220;
	}
	else
	{
		return (rssi + 110) * 2;
	}
}

bool lcwl_is_mlo_capable(char *ifname)
{
	int ret = 0;
	char caps[WLC_IOCTL_MEDLEN] = {0};
	char *cap;
	bool mlo_cap = false;
	char *saveptr;

	ret = wl_iovar_get(ifname, "cap", (void *)caps, sizeof(caps));
	if (ret != BCME_OK)
	{
		goto exit;
	}

	cap = strtok_r(caps, " ", &saveptr);
	while (cap != NULL)
	{
		if (strcmp(cap, "mlo") == 0)
		{
			mlo_cap = true;
			break;
		}
		cap = strtok_r(NULL, " ", &saveptr);
	}

exit:
	return mlo_cap;
}

int lcwl_get_mld_info_per_intf(char *ifname, wl_mlo_info_v1_t **mlo_info)
{
	int ret = 0;
	uint8_t mybuf[64];
	uint8_t *rem = mybuf;
	uint16_t rem_len = sizeof(mybuf);
	uint16_t in_len = BCM_XTLV_HDR_SIZE;
	uint8_t *resp = NULL;
	wl_mlo_info_v1_t *result = NULL;

	if (mlo_info == NULL)
	{
		return -1;
	}

	resp = (uint8_t *)calloc(WLC_IOCTL_MAXLEN, 1);
	if (resp == NULL)
	{
		ERROR("Failed to allocate memory!");
		return -1;
	}

	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_INFO,
			in_len, (uint8 *)mlo_info, BCM_XTLV_OPTION_ALIGN32);
	if (ret != 0)
	{
		ERROR("%s: Failed to create mlo_info xtlv entry! ret=%d\n", ifname, ret);
		goto end;
	}

	ret = wl_iovar_getbuf(ifname, "mlo", &mybuf, sizeof(mybuf), resp, WLC_IOCTL_MAXLEN);
	if (ret != 0)
	{
		ERROR("%s: Failed to get mlo iovar! ret=%d\n", ifname, ret);
		goto end;
	}

	result = (wl_mlo_info_v1_t *)resp;
	result->len = dtoh16(result->len);

	if (result->ver > WL_MLO_INFO_VER)
	{
		ERROR("%s: Supported mlo_info version: %d but received version: %d\n",
			ifname, WL_MLO_INFO_VER, result->ver);
		ret = -1;
		goto end;
	}

	if (result->len > WLC_IOCTL_MAXLEN || (result->len < (sizeof(*result) +
		result->no_of_mlo_scb * sizeof(*(result->msi)))))
	{
		ERROR("%s: mlo info buffer length validation failde!\n", ifname);
		ret = -1;
		goto end;
	}

	*mlo_info = malloc(result->len);
	(void)memcpy_s(*mlo_info, result->len, result, result->len);
end:
	if (resp) {
		free(resp);
	}
	return ret;
}
