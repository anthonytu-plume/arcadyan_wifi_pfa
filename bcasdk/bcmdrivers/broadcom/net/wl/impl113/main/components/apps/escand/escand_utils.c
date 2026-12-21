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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: escand_utils.c 756552 2018-04-09 20:06:37Z $
 */

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include <assert.h>
#include <typedefs.h>
#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmtimer.h>
#include <bcmendian.h>
#include <shutils.h>
#include <bcmendian.h>
#include <bcmwifi_channels.h>
#include <wlioctl.h>
#include <wlutils.h>
#include <ctype.h> /* isprint() */
#include "escand.h"
#include "escand_svr.h"

bool escand_swap = FALSE;
int escand_debug_level = ESCAND_DEBUG_ERROR;

static const char *
capmode2str(uint16 capability)
{
	capability &= (DOT11_CAP_ESS | DOT11_CAP_IBSS);

	if (capability == DOT11_CAP_ESS)
		return "Managed";
	else if (capability == DOT11_CAP_IBSS)
		return "Ad Hoc";
	else
		return "<unknown>";
}

int
wl_format_ssid(char* ssid_buf, uint8* ssid, int ssid_len)
{
	int i, c;
	char *p = ssid_buf;

	if (ssid_len > 32) ssid_len = 32;

	for (i = 0; i < ssid_len; i++) {
		c = (int)ssid[i];
		if (c == '\\') {
			*p++ = '\\';
			*p++ = '\\';
		} else if (isprint((uchar)c)) {
			*p++ = (char)c;
		} else {
			p += sprintf(p, "\\x%02X", c);
		}
	}
	*p = '\0';

	return p - ssid_buf;
}

char *
wl_ether_etoa(const struct ether_addr *n)
{
	static char etoa_buf[ETHER_ADDR_LEN * 3];
	char *c = etoa_buf;
	int i;

	for (i = 0; i < ETHER_ADDR_LEN; i++) {
		if (i)
			*c++ = ':';
		c += sprintf(c, "%02X", n->octet[i] & 0xff);
	}
	return etoa_buf;
}

void
dump_rateset(uint8 *rates, uint count)
{
	uint i;
	uint r;
	bool b;

	printf("[ ");
	for (i = 0; i < count; i++) {
		r = rates[i] & 0x7f;
		b = rates[i] & 0x80;
		if (r == 0)
			break;
		printf("%d%s%s ", (r / 2), (r % 2)?".5":"", b?"(b)":"");
	}
	printf("]");
}

bool
escand_bss_get_view(wl_bss_info_t *bi, escand_bss_view_t *v)
{
	uint32 bi_len = dtoh32(bi->length);

	STATIC_ASSERT(OFFSETOF(aux_bss_info_v118_t, flags) == AUX_BSS_V118_FLAGS_OFS);
	STATIC_ASSERT(OFFSETOF(aux_bss_info_v118_t, basic_mcs) == AUX_BSS_V118_BASIC_MCS_OFS);
	STATIC_ASSERT(OFFSETOF(aux_bss_info_v118_t, ie_offset) == AUX_BSS_V118_IE_OFFSET_OFS);
	STATIC_ASSERT(OFFSETOF(aux_bss_info_v118_t, ie_length) == AUX_BSS_V118_IE_LENGTH_OFS);
	STATIC_ASSERT(OFFSETOF(aux_bss_info_v118_t, SNR) == AUX_BSS_V118_SNR_OFS);

	if (dtoh32(bi->version) == AUX_BSS_INFO_VERSION_118) {
		aux_bss_info_v118_t *abi = (aux_bss_info_v118_t *)bi;

		if (bi_len < OFFSETOF(aux_bss_info_v118_t, SNR) + sizeof(abi->SNR)) {
			return FALSE;
		}
		v->ie_offset = dtoh16(abi->ie_offset);
		v->ie_length = dtoh32(abi->ie_length);
		v->flags = &abi->flags;
		v->basic_mcs = abi->basic_mcs;
		v->snr = &abi->SNR;
		v->has_ctl_ch = FALSE;
		v->has_snr = TRUE;
	} else {
		if (bi_len < OFFSETOF(wl_bss_info_t, ie_length) + sizeof(bi->ie_length)) {
			return FALSE;
		}
		v->ie_offset = dtoh16(bi->ie_offset);
		v->ie_length = dtoh32(bi->ie_length);
		v->flags = &bi->flags;
		v->basic_mcs = bi->basic_mcs;
		v->has_ctl_ch = TRUE;
		/* SNR is only valid in the 109 version of the legacy layouts; in older
		 * versions its offset falls inside the IEs, so it must not be exposed.
		 */
		if (dtoh32(bi->version) == WL_BSS_INFO_VERSION) {
			if (bi_len < OFFSETOF(wl_bss_info_t, SNR) + sizeof(bi->SNR)) {
				return FALSE;
			}
			v->snr = &bi->SNR;
			v->has_snr = TRUE;
		} else {
			v->snr = NULL;
			v->has_snr = FALSE;
		}
	}
	return TRUE;
}

static void
dump_bss_info(wl_bss_info_t *bi)
{
	char ssidbuf[SSID_FMT_BUF_LEN];
	int mcs_idx = 0;
	escand_bss_view_t v;

	if (dtoh32(bi->version) == LEGACY_WL_BSS_INFO_VERSION) {
		printf("%s: bss v107 has been obsoleted\n", __FUNCTION__);
		return;
	}

	if (!escand_bss_get_view(bi, &v)) {
		printf("%s: bss_info too short\n", __FUNCTION__);
		return;
	}

	wl_format_ssid(ssidbuf, bi->SSID, bi->SSID_len);

	printf("SSID: \"%s\"\n", ssidbuf);

	printf("Mode: %s\t", capmode2str(dtoh16(bi->capability)));
	printf("RSSI: %d dBm\t", (int16)(dtoh16(bi->RSSI)));

	if (v.has_snr) {
		printf("SNR: %d dB\t", (int16)(dtoh16(*v.snr)));
	}

	printf("noise: %d dBm\t", bi->phy_noise);
	if (*v.flags) {
		printf("Flags: ");
		if (*v.flags & WL_BSS_FLAGS_FROM_BEACON) printf("FromBcn ");
		if (*v.flags & WL_BSS_FLAGS_FROM_CACHE) printf("Cached ");
		if (*v.flags & WL_BSS_FLAGS_RSSI_ONCHANNEL) printf("RSSI on-channel ");
		printf("\t");
	}
	printf("chanspec: %x\n", dtohchanspec(bi->chanspec));

	printf("BSSID: %s\t", wl_ether_etoa(&bi->BSSID));

	printf("Capability: ");
	bi->capability = dtoh16(bi->capability);
	if (bi->capability & DOT11_CAP_ESS) printf("ESS ");
	if (bi->capability & DOT11_CAP_IBSS) printf("IBSS ");
	if (bi->capability & DOT11_CAP_POLLABLE) printf("Pollable ");
	if (bi->capability & DOT11_CAP_POLL_RQ) printf("PollReq ");
	if (bi->capability & DOT11_CAP_PRIVACY) printf("WEP ");
	if (bi->capability & DOT11_CAP_SHORT) printf("ShortPre ");
	if (bi->capability & DOT11_CAP_PBCC) printf("PBCC ");
	if (bi->capability & DOT11_CAP_AGILITY) printf("Agility ");
	if (bi->capability & DOT11_CAP_SHORTSLOT) printf("ShortSlot ");
	if (bi->capability & DOT11_CAP_CCK_OFDM) printf("CCK-OFDM ");
	printf("\n");

	printf("Supported Rates: ");
	dump_rateset(bi->rateset.rates, dtoh32(bi->rateset.count));
	printf("\n");

	if (dtoh32(bi->version) != LEGACY_WL_BSS_INFO_VERSION && bi->n_cap) {
		printf("802.11N Capable:\n");
		bi->chanspec = dtohchanspec(bi->chanspec);
		printf("\tChanspec: %sGHz channel %d %dMHz (0x%x)\n",
			CHSPEC_IS2G(bi->chanspec)?"2.4":"5", CHSPEC_CHANNEL(bi->chanspec),
			CHSPEC_IS40(bi->chanspec) ? 40 : (CHSPEC_IS20(bi->chanspec) ? 20 : 10),
			bi->chanspec);
		if (v.has_ctl_ch) {
			printf("\tControl channel: %d\n", bi->ctl_ch);
		}
		printf("\t802.11N Capabilities: ");
		if (dtoh32(bi->nbss_cap) & HT_CAP_40MHZ)
			printf("40Mhz ");
		if (dtoh32(bi->nbss_cap) & HT_CAP_SHORT_GI_20)
			printf("SGI20 ");
		if (dtoh32(bi->nbss_cap) & HT_CAP_SHORT_GI_40)
			printf("SGI40 ");
		if (dtoh32(bi->nbss_cap) & VHT_BI_SGI_80MHZ)
			printf("SGI80 ");
		printf("\n\tSupported MCS : [ ");
		for (mcs_idx = 0; mcs_idx < (MCSSET_LEN * 8); mcs_idx++)
			if (isset(v.basic_mcs, mcs_idx))
				printf("%d ", mcs_idx);
		printf("]\n");
	}

	printf("\n");
}

void
dump_networks(char *network_buf)
{
	wl_scan_results_t *list = (wl_scan_results_t*)network_buf;
	wl_bss_info_t *bi;
	uint i;

	if (list->count == 0)
		return;
	else if (!ESCAND_BSS_VER_SUPPORTED(list->version)) {
		ESCAND_BSS_VER_UNSUPPORTED(list->version);
		return;
	}

	bi = list->bss_info;
	for (i = 0; i < list->count; i++, bi = (wl_bss_info_t*)((int8*)bi + dtoh32(bi->length))) {
		dump_bss_info(bi);
	}
}

char *
escand_malloc(int bufsize)
{
	char *buf = NULL;

	buf = malloc(bufsize);

	if (!buf) {
		ESCAND_ERROR("failed to allocate %d bytes\n", bufsize);
		perror("escand_malloc failed");
		exit(-1);
	}

	memset(buf, 0, bufsize);
	ESCAND_DEBUG("address: %p, size %d\n", buf, bufsize);
	return buf;
}

char *
escand_realloc(char *buf, int bufsize)
{
	buf = realloc(buf, bufsize);

	if (!buf) {
		ESCAND_ERROR("failed to re-allocate %d bytes\n", bufsize);
		perror("escand_realloc failed");
		exit(-1);
	}

	ESCAND_DEBUG("address:%p, size %d\n", buf, bufsize);
	return buf;
}

int
escand_safe_get_conf(char *outval, int outval_size, char *name)
{
	char *val;

	if (name == NULL || outval == NULL) {
		if (outval)
			memset(outval, 0, outval_size);
		return -1;
	}

	val = nvram_safe_get(name);
	if (!strcmp(val, ""))
		memset(outval, 0, outval_size);
	else
		snprintf(outval, outval_size, "%s", val);
	return 0;
}

/*
 *   Wrapper on snprintf returns exactly used number of bytes excluding trailing null byte.
 *   Note: More importantly, this avoids snprintf return value crossing size limit
 */
int
escand_snprintf(char *str, size_t size, const char *format, ...)
{
	int ret;
	va_list va;

	va_start(va, format);
	ret = vsnprintf(str, size, format, va);
	va_end(va);

	return (ret < size ? ret : (size - 1));
}

int
swrite(int fd, char *buf, unsigned int size)
{
	int ret = 0, len = 0;

	do {
		errno = 0;
		ret = write(fd, &buf[len], size - len);
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			else
				break;
		}
		if (ret > 0)
			len += ret;
	} while (len < size);

	return ((len > 0) ? len:ret);
}

/*
 * Reads size bytes into from a given device.
 * Handles the read failures because of signals.
 */

int
sread(int fd, char *buf, unsigned int size)
{
	int ret = 0, len = 0;

	do {
		errno = 0;
		ret = read(fd, &buf[len], size - len);
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			else
				break;
		}
		if (ret > 0)
			len += ret;
	} while ((len < size) && ret);

	return ((len > 0) ? len:ret);
}

void
sleep_ms(const unsigned int ms)
{
	usleep(1000*ms);
}

bool
escand_random(uint16 *rand_val)
{
	int ret;
	FILE *fp;

	fp = fopen("/dev/urandom", "r");
	if (fp == NULL) {
		printf("%s: Fail to open /dev/urandom\n", __FUNCTION__);
		return FALSE;
	}

	ret = fread(rand_val, sizeof(uint16), 1, fp);
	fclose(fp);

	if (ret != 1) {
		printf("%s: Fail to read /dev/urandom\n", __FUNCTION__);
		return FALSE;
	}

	return TRUE;
}

void
escand_parse_chanspec(chanspec_t chanspec, escand_channel_t* chan_ptr)
{
	bzero(chan_ptr, sizeof(escand_channel_t));
	GET_ALL_EXT(chanspec, (uint8 *) chan_ptr);
}
