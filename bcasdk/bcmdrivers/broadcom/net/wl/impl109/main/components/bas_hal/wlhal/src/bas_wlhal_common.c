/*
 * bas_wlhal_common module for common APIs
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

#include <linux/if_packet.h>
#include <linux/libfdt_env.h>
#include <linux/libfdt.h>
#include <typedefs.h>
#include <bcmendian.h>
#include <wps.h>
#include <bcmwifi_rspec.h>
#include <802.11.h>
#include <802.11ax.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <bas_wlhal_common.h>
#include <bas_wlhal_dbg.h>

char*
bas_wlhal_ether_etoa(const struct ether_addr *n)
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
bas_wlhal_get_mlo_tid_map_dir(void *hal_response, int offset_response, uint8 tid_map_dir_bmp,  uint8 *tid_map)
{
	if (tid_map_dir_bmp & tid_map[0]) {
		fdt_setprop_u32(hal_response, offset_response, "mlo_tid_uplink", tid_map[0]);
	}
	if (tid_map_dir_bmp & tid_map[1]) {
		fdt_setprop_u32(hal_response, offset_response, "mlo_tid_downlink", tid_map[1]);
	}
	return;
}

void
bas_wlhal_get_mcsset(void *hal_response, int offset_response, uint16 *mcsset, enum wl_tech_e tech)
{
	int i, j, nss_max, mcs_max;
	static const char zero_he[sizeof(uint16) * WL_HE_CAP_MCS_MAP_NSS_MAX] = { 0 };
	static const char zero_eht[sizeof(uint16) * EHT_MCS_MAP_NSS_MAX] = { 0 };
	char *str_set;
	char line[512];
	char *p = line;
	int used_bytes = 0;

	if (mcsset == NULL) {
		return;
	}

	bzero(line, sizeof(line));
	switch (tech) {
	case HT:
		return bas_wlhal_get_htmcsset(hal_response, offset_response, (char *)mcsset);
	case VHT:
		return bas_wlhal_get_vhtmcsset(hal_response, offset_response, mcsset);
	case HE:
		if (!memcmp(mcsset, zero_he, sizeof(zero_he))) {
			return;
		}

		nss_max = WL_HE_CAP_MCS_MAP_NSS_MAX;
		mcs_max = 11; /* HE MCS 0..11 */
		str_set = "he_mcs_rate_set";
		break;
	case EHT:
		if (!memcmp(mcsset, zero_eht, sizeof(zero_eht))) {
			return;
		}

		nss_max = EHT_MCS_MAP_NSS_MAX;
		mcs_max = 15; /* EHT MCS 0..15 */
		str_set = "eht_mcs_rate_set";
		break;
	default:
		return;
	}

	for (i = 0; i < nss_max; i++) {
		if (mcsset[i]) {
			for (j = 0; j <= mcs_max; j++) {
				if (isbitset(mcsset[i], j)) {
					used_bytes += snprintf(line, sizeof(line) - used_bytes, "%dx%d ", j, i + 1);
					p += used_bytes;
				}
			}

			used_bytes += snprintf(line, sizeof(line) - used_bytes, "\n");
			p += used_bytes;
		} else {
			break;
		}
	}

	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, str_set, line);
}

void
bas_wlhal_get_htmcsset(void *hal_response, int offset_response, char *mcsset)
{
	int i;
	char line[512];
	char *p = line;
	int used_bytes = 0;
	bzero(line, sizeof(line));
	for (i = 0; i < (MCSSET_LEN * 8) && used_bytes < sizeof(line); i++) {
		if (isset(mcsset, i)) {
			p = line;
			p += used_bytes;
			used_bytes += snprintf(p, sizeof(line) - used_bytes, "%d ", i);
		}
	}
	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, "ht_mcs_rate_set", line);
	return;
}

void
bas_wlhal_get_vhtmcsset(void *hal_response, int offset_response, uint16 *mcsset)
{
	int i, j;
	char line[512];
	char line1[16];
	char *p;
	int vht_offset;
	bzero(line, sizeof(line));
	bzero(line1, sizeof(line1));
	vht_offset = fdt_add_subnode(hal_response, offset_response, "vht_mcs_rate_set");
	for (i = 0; i < VHT_CAP_MCS_MAP_NSS_MAX; i++) {
		if (mcsset[i]) {
			p = line;
			snprintf(line1, sizeof(line1), "nss%d", i);
			for (j = 0; j <= 11; j++) {
				if (isbitset(mcsset[i], j)) {
					p += snprintf(p, sizeof(line), "%dx%d ", j, i + 1);
				}
			}
			fdt_setprop_string(hal_response, vht_offset, line1, line);
		} else {
			break;
		}
	}
	return;
}

void
bas_wlhal_get_hemcsnss(void *hal_response, int offset_response, uint16 *mcsset)
{
	int bw_idx, nss;
	static const char zero[sizeof(uint16) * WL_HE_CAP_MCS_MAP_NSS_MAX] = { 0 };
	uint rx_mcs, tx_mcs;
	char *rx_mcs_str, *tx_mcs_str, *bw_str;
	uint16 he_txmcsmap, he_rxmcsmap;
	char line[512];
	int he_offset = 0, bw_offset, nss_offset;

	if (mcsset == NULL || !memcmp(mcsset, zero, sizeof(uint16) * WL_HE_CAP_MCS_MAP_NSS_MAX)) {
		return;
	}

	he_offset = fdt_add_subnode(hal_response, offset_response, "he_mcs_rate_set");
	bzero(line, sizeof(line));
	for (bw_idx = 0; bw_idx < 3; bw_idx++) {
		if (bw_idx == 0) {
			bw_str = "20/40/80 MHz";
		} else if (bw_idx == 1) {
			bw_str = "160 MHz";
		} else {
			bw_str = "80+80 MHz";
		}
		/* get he bw80, bw160, bw80p80 tx mcs from mcsset[0], mcsset[2], and mcsset[4] */
		he_txmcsmap = ltoh16(mcsset[bw_idx * 2]);
		/* get he bw80, bw160, bw80p80 rx mcs from mcsset[1], mcsset[3], and mcsset[5] */
		he_rxmcsmap = ltoh16(mcsset[(bw_idx * 2) + 1]);

		for (nss = 1; nss <= HE_CAP_MCS_MAP_NSS_MAX; nss++) {

			tx_mcs = HE_MCS_MAP_GET_MCS(nss, he_txmcsmap);
			rx_mcs = HE_MCS_MAP_GET_MCS(nss, he_rxmcsmap);
			tx_mcs_str =
			    (tx_mcs == HE_CAP_MAX_MCS_0_11 ? "0-11" :
							     (tx_mcs == HE_CAP_MAX_MCS_0_9 ? "0-9" :
											     (tx_mcs == HE_CAP_MAX_MCS_0_7 ? "0-7" :
															     "")));
			rx_mcs_str =
			    (rx_mcs == HE_CAP_MAX_MCS_0_11 ? "0-11" :
							     (rx_mcs == HE_CAP_MAX_MCS_0_9 ? "0-9" :
											     (rx_mcs == HE_CAP_MAX_MCS_0_7 ? "0-7" :
															     "")));
			if ((tx_mcs != HE_CAP_MAX_MCS_NONE) ||
			    (rx_mcs != HE_CAP_MAX_MCS_NONE))  {
				snprintf(line, sizeof(line), "bw%d", bw_idx);
				bw_offset = fdt_add_subnode(hal_response, he_offset, line);
				fdt_setprop_string(hal_response, bw_offset, "bw", bw_str);
				snprintf(line, sizeof(line), "nss%d", nss);
				nss_offset = fdt_add_subnode(hal_response, bw_offset, line);
				fdt_setprop_string(hal_response, nss_offset, "tx_mcs", tx_mcs_str);
				fdt_setprop_string(hal_response, nss_offset, "rx_mcs", rx_mcs_str);
			}

		}
	}
	return;
}

void
bas_wlhal_get_nrate(void *hal_response, int nrate_response, uint32 rspec, int ioctl_version)
{
	const char *rspec_auto = "auto";
	uint rate, txexp = 0, bw_val;
	uint32 stbc = 0;
	uint32 ldpc = 0;
	uint32 txbf = 0;
	uint32 bw = 0;
	int stf;
	char line[512];

	if (rspec == 0) {
		fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
	} else if (ioctl_version == 1) {
		stf = (int)((rspec & OLD_NRATE_STF_MASK) >> OLD_NRATE_STF_SHIFT);
		rate = (rspec & OLD_NRATE_RATE_MASK);

		if (rspec & OLD_NRATE_OVERRIDE) {
			if (rspec & OLD_NRATE_OVERRIDE_MCS_ONLY)
				rspec_auto = "fixed mcs only";
			else
				rspec_auto = "fixed";
		}

		if (rspec & OLD_NRATE_MCS_INUSE) {
			fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
			fdt_setprop_u32(hal_response, nrate_response, "ht_mcs", rate);
			fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
		} else {
			bzero(line, sizeof(line));
			snprintf(line, sizeof(line), "%d%s",  rate / 2, (rate % 2) ? ".5" : "");
			fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
			fdt_setprop_string(hal_response, nrate_response, "legacy_rate", line);
			fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
		}
	} else {
		int siso;
		rate = (rspec & WL_RSPEC_RATE_MASK);
		txexp = RSPEC_TXEXP(rspec);
		stbc  = RSPEC_ISSTBC(rspec) ? 1 : 0;
		txbf  = RSPEC_ISTXBF(rspec) ? 1 : 0;
		ldpc  = RSPEC_ISLDPC(rspec) ? 1 : 0;
		bw_val = (rspec & WL_RSPEC_BW_MASK);

		if (bw_val == WL_RSPEC_BW_20MHZ) {
			bw = 20;
		} else if (bw_val == WL_RSPEC_BW_40MHZ) {
			bw = 40;
		} else if (bw_val == WL_RSPEC_BW_80MHZ) {
			bw = 80;
		} else if (bw_val == WL_RSPEC_BW_160MHZ) {
			bw = 160;
		} else if (bw_val == WL_RSPEC_BW_320MHZ) {
			bw = 320;
		}

		stf = -1;

		siso = RSPEC_ISLEGACY(rspec) ||
		    (RSPEC_ISHT(rspec) && rate < WL_NUM_RATES_MCS_1STREAM);

		if (txexp == 0) {
			if (RSPEC_ISSTBC(rspec) && siso) {
				stf = OLD_NRATE_STF_STBC;
			} else {
				stf = (siso) ? OLD_NRATE_STF_SISO : OLD_NRATE_STF_SDM;
			}
		} else if (txexp == 1 && siso) {
			stf = OLD_NRATE_STF_CDD;
		}

		if (rspec & WL_RSPEC_OVERRIDE_RATE) {
			rspec_auto = "fixed";
		}

		if (RSPEC_ISLEGACY(rspec)) {
			bzero(line, sizeof(line));
			snprintf(line, sizeof(line), "%d%s",  rate / 2, (rate % 2) ? ".5" : "");
			fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
			fdt_setprop_string(hal_response, nrate_response, "legacy_rate", line);
			fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
		} else if (RSPEC_ISHT(rspec)) {
			fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
			fdt_setprop_u32(hal_response, nrate_response, "ht_mcs", rate);
			fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
		} else if (RSPEC_GE_VHT(rspec)) {
			uint mcs = RSPEC_GE_VHT_MCS(rspec);
			uint Nss = RSPEC_GE_VHT_NSS(rspec);

			if (RSPEC_ISVHT(rspec)) {
				uint32 sgi = 0;

				sgi = RSPEC_ISSGI(rspec) ? 1 : 0;

				fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
				fdt_setprop_u32(hal_response, nrate_response, "vht_mcs", mcs);
				fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
				fdt_setprop_u32(hal_response, nrate_response, "tx_chain_expansion", txexp);
				fdt_setprop_u32(hal_response, nrate_response, "nss", Nss);
				fdt_setprop_u32(hal_response, nrate_response, "bw_mhz", bw);
				fdt_setprop_u32(hal_response, nrate_response, "stbc", stbc);
				fdt_setprop_u32(hal_response, nrate_response, "ldpc", ldpc);
				fdt_setprop_u32(hal_response, nrate_response, "sgi", sgi);
			} else if (RSPEC_ISHE(rspec)) {
				const char *gi_ltf[] = { "1xLTF GI 0.8us ", "2xLTF GI 0.8us ",
					"2xLTF GI 1.6us ", "4xLTF GI 3.2us " };
				uint8 gi_int = RSPEC_HE_LTF_GI(rspec);

				fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
				fdt_setprop_u32(hal_response, nrate_response, "he_mcs", mcs);
				fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
				fdt_setprop_u32(hal_response, nrate_response, "tx_chain_expansion", txexp);
				fdt_setprop_u32(hal_response, nrate_response, "nss", Nss);
				fdt_setprop_u32(hal_response, nrate_response, "bw_mhz", bw);
				fdt_setprop_u32(hal_response, nrate_response, "stbc", stbc);
				fdt_setprop_u32(hal_response, nrate_response, "ldpc", ldpc);
				fdt_setprop_string(hal_response, nrate_response, "gi_ltf", gi_ltf[gi_int]);
			} else if (RSPEC_ISEHT(rspec)) {
				const char *gi_ltf[] = { "2xLTF GI 0.8us ", "2xLTF GI 1.6us ",
					"4xLTF GI 0.8us ", "4xLTF GI 3.2us " };
				uint8 gi_int = RSPEC_EHT_LTF_GI(rspec);
				fdt_setprop_string(hal_response, nrate_response, "rspec_auto", rspec_auto);
				fdt_setprop_u32(hal_response, nrate_response, "eht_mcs", mcs);
				fdt_setprop_u32(hal_response, nrate_response, "stf", stf);
				fdt_setprop_u32(hal_response, nrate_response, "tx_chain_expansion", txexp);
				fdt_setprop_u32(hal_response, nrate_response, "nss", Nss);
				fdt_setprop_u32(hal_response, nrate_response, "bw_mhz", bw);
				fdt_setprop_u32(hal_response, nrate_response, "stbc", stbc);
				fdt_setprop_u32(hal_response, nrate_response, "ldpc", ldpc);
				fdt_setprop_string(hal_response, nrate_response, "gi_ltf", gi_ltf[gi_int]);
			}
		}
	}
}

void
bas_wlhal_get_rateset(void *hal_response, int offset_response, uint8 *rates, uint count)
{
	uint i;
	uint r;
	bool b;
	bool sel = FALSE;
	char line[512];
	int used_bytes = 0;
	char *p = line;

	bzero(line, sizeof(line));
	for (i = 0; i < count && used_bytes < sizeof(line); i++) {
		r = rates[i] & 0x7f;
		b = rates[i] & 0x80;
		if (r > WLC_MAXRATE) {
			sel = TRUE;
			continue;
		}
		if (r == 0)
			break;
		used_bytes += snprintf(p, sizeof(line) - used_bytes, "%d%s%s ", (r / 2), (r % 2) ? ".5" : "", b ? "(b)" : "");
		p += used_bytes;
	}
	line[sizeof(line) - 1] =  '\0';
	//fdt_setprop_string(hal_response, offset_response, "rateset", line);
	BAS_WLHAL_ERROR(("\n %s rateset:%s %s",__FUNCTION__, line, __FUNCTION__));
	used_bytes = 0;
	bzero(line, sizeof(line));
	p = line;
	if (sel) {
		for (i = 0; i < count && rates[i] != 0 && used_bytes < sizeof(line); i++) {
			if ((rates[i] & 0x7f) <= WLC_MAXRATE) {
				continue;
			}
			used_bytes += snprintf(p, sizeof(line) - used_bytes, "%02X(r) ", rates[i]);
			p += used_bytes;
		}
	}
	line[sizeof(line) - 1] =  '\0';
	//fdt_setprop_string(hal_response, offset_response, "sel_rateset", line);
	BAS_WLHAL_ERROR(("\n %s sel_rateset:%s %s",__FUNCTION__, line, __FUNCTION__));
	return;
}

void
bas_wlhal_eht_cap_mcs_map_to_str(uint16 mcs_bitmap, char *bufl, uint sizeof_buf)
{
	switch (mcs_bitmap & WL_EHT_CAP_MCS_0_13_MAP) {
	case WL_EHT_CAP_MCS_0_13_MAP:
		strlcpy(bufl, "0-13", sizeof_buf);
		break;
	case WL_EHT_CAP_MCS_0_11_MAP:
		strlcpy(bufl, "0-11", sizeof_buf);
		break;
	case WL_EHT_CAP_MCS_0_9_MAP:
		strlcpy(bufl, "0-9", sizeof_buf);
		break;
	case WL_EHT_CAP_MCS_0_7_MAP:
		strlcpy(bufl, "0-7", sizeof_buf);
		break;
	case 0:
		strlcpy(bufl, "---", sizeof_buf);
		break;
	default:
		strlcpy(bufl, "???", sizeof_buf);
		break;
	}

	if (mcs_bitmap & BCM_BIT(14)) { /* DCM + DUP */
		strlcat_s(bufl, ",14", sizeof_buf);
	}

	if (mcs_bitmap & BCM_BIT(15)) { /* DCM */
		strlcat_s(bufl, ",15", sizeof_buf);
	}
}

void
bas_wlhal_get_eht_rateset(void *hal_response, int offset_response, uint16(*rs)[WL_RXTX_SZ][WL_EHT_BW_SZ][EHT_MCS_MAP_NSS_MAX])
{
	uint nss;
	enum wl_eht_bw_e bw_idx;
	uint16 tx_mcsbitmap, rx_mcsbitmap;
	static const uint16 zero[WL_RXTX_SZ][WL_EHT_BW_SZ][EHT_MCS_MAP_NSS_MAX];
	char rx_mcs_str[16], tx_mcs_str[16];
	char *bw_str_array[WL_EHT_BW_SZ] = { "20/40/80 MHz", "160 MHz", "320 MHz" };
	char line[512];
	char *p = line;
	int used_bytes = 0;

	if (*rs == NULL || !memcmp(*rs, &zero, sizeof(zero))) {
		return;
	}
	bzero(line, sizeof(line));
	for (bw_idx = WL_EHT_BW204080; bw_idx <= WL_EHT_BW320; bw_idx++) {
		bool bw_printed = FALSE;
		for (nss = 1; nss <= 8; nss++) {
			tx_mcsbitmap = ltoh16((*rs)[WL_TX][bw_idx][nss - 1]);
			rx_mcsbitmap = ltoh16((*rs)[WL_RX][bw_idx][nss - 1]);
			if ((rx_mcsbitmap & WL_EHT_CAP_MCS_0_13_MAP) ||
			    (tx_mcsbitmap & WL_EHT_CAP_MCS_0_13_MAP)) {
				bas_wlhal_eht_cap_mcs_map_to_str(tx_mcsbitmap,
				    tx_mcs_str, sizeof(tx_mcs_str));
				bas_wlhal_eht_cap_mcs_map_to_str(rx_mcsbitmap,
				    rx_mcs_str, sizeof(rx_mcs_str));
				if (!bw_printed) {
					used_bytes += snprintf(p, sizeof(line) - used_bytes, "\t    %s:\n", bw_str_array[bw_idx]);
					p += used_bytes;
					bw_printed = TRUE;
				}
				used_bytes += snprintf(p, sizeof(line) - used_bytes, "\t\tNSS%d Tx: %-10s  Rx: %-10s\n",
				    nss, tx_mcs_str, rx_mcs_str);
				p += used_bytes;
			}
		}
	}
	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, "eht_mcs_rate_set", line);
	return;
}

/* RM Enable Capabilities */
const bas_wlhal_dbg_msg_t bas_wlhal_rrm_msgs[] = {
	{ DOT11_RRM_CAP_LINK,	"Link_Measurement" },                /* bit0 */
	{ DOT11_RRM_CAP_NEIGHBOR_REPORT,	"Neighbor_Report" },         /* bit1 */
	{ DOT11_RRM_CAP_PARALLEL,	"Parallel_Measurement" },        /* bit2 */
	{ DOT11_RRM_CAP_REPEATED,	"Repeated_Measurement" },        /* bit3 */
	{ DOT11_RRM_CAP_BCN_PASSIVE,	"Beacon_Passive" },          /* bit4 */
	{ DOT11_RRM_CAP_BCN_ACTIVE,	"Beacon_Active" },           /* bit5 */
	{ DOT11_RRM_CAP_BCN_TABLE,	"Beacon_Table" },            /* bit6 */
	{ DOT11_RRM_CAP_BCN_REP_COND,	"Beacon_measurement_Reporting_Condition" }, /* bit7 */
	{ DOT11_RRM_CAP_FM,	"Frame_Measurement" },               /* bit8 */
	{ DOT11_RRM_CAP_CLM,	"Channel_load_Measurement" },            /* bit9 */
	{ DOT11_RRM_CAP_NHM,	"Noise_Histogram_measurement" },         /* bit10 */
	{ DOT11_RRM_CAP_SM,	"Statistics_Measurement" },          /* bit11 */
	{ DOT11_RRM_CAP_LCIM,	"LCI_Measurement" },             /* bit12 */
	{ DOT11_RRM_CAP_LCIA,	"LCI_Azimuth" },                 /* bit13 */
	{ DOT11_RRM_CAP_TSCM,	"Tx_Stream_Category_Measurement" },      /* bit14 */
	{ DOT11_RRM_CAP_TTSCM,	"Triggered_Tx_stream_Category_Measurement" },    /* bit15 */
	{ DOT11_RRM_CAP_AP_CHANREP,	"AP_Channel_Report" },           /* bit16 */
	{ DOT11_RRM_CAP_RMMIB,	"RM_MIB" },                  /* bit17 */
	/* bit 18-23, unused */
	{ DOT11_RRM_CAP_MPC0,	"Measurement_Pilot_Capability_Bit0" },       /* bit24 */
	{ DOT11_RRM_CAP_MPC1,	"Measurement_Pilot_Capability_Bit1" },       /* bit25 */
	{ DOT11_RRM_CAP_MPC2,	"Measurement_Pilot_Capability_Bit2" },       /* bit26 */
	{ DOT11_RRM_CAP_MPTI,	"Measurement_Pilot_Transmission_Information" },  /* bit27 */
	{ DOT11_RRM_CAP_NBRTSFO,	"Neighbor_Report_TSF_Offset" },          /* bit28 */
	{ DOT11_RRM_CAP_RCPI,	"RCPI_Measurement" },                /* bit29 */
	{ DOT11_RRM_CAP_RSNI,	"RSNI_Measurement" },                /* bit30 */
	{ DOT11_RRM_CAP_BSSAAD,	"BSS_Average_Access_Delay" },            /* bit31 */
	{ DOT11_RRM_CAP_BSSAAC,	"BSS_Available_Admission_Capacity" },        /* bit32 */
	{ DOT11_RRM_CAP_AI,	"Antenna_Information" },             /* bit33 */
	{ DOT11_RRM_CAP_FTM_RANGE,	"FTM_Range_Reporting" },         /* bit34 */
	{ DOT11_RRM_CAP_CIVIC_LOC,	"Civic_Location_Measurement" },      /* bit35 */
	{ DOT11_RRM_CAP_IDENT_LOC,	"Identifier_Location_Measurement" }, /* bit36 */
	{ 0,		NULL }
};

void
bas_wlhal_get_rrm(void *hal_response, int offset_response, uint8 *rrm_cap)
{
	int i;
	uint high = 0, low = 0, bit = 0, hbit = 0;
	const bas_wlhal_dbg_msg_t *dbg_msg = bas_wlhal_rrm_msgs;
	char line[512];
	int used_bytes = 0;

	high = rrm_cap[4];
	low = rrm_cap[0] | (rrm_cap[1] << 8) | (rrm_cap[2] << 16) | (rrm_cap[3] << 24);

	for (i = 0; ((bit = dbg_msg[i].value) <= DOT11_RRM_CAP_BSSAAD) && used_bytes < sizeof(line); i++) {
		if (low & (1 << bit)) {
			used_bytes += snprintf(&line[used_bytes], sizeof(line) - used_bytes, "%s ", dbg_msg[i].string);
		}
	}

	for (; (hbit = dbg_msg[i].value) && used_bytes < sizeof(line); i++) {
		if (high & (1 << (hbit - DOT11_RRM_CAP_BSSAAC))) {
			used_bytes += snprintf(&line[used_bytes], sizeof(line) - used_bytes, "%s ", dbg_msg[i].string);
		}
	}

	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, "rrm_cap_decoded", line);
	fdt_setprop_u64(hal_response, offset_response, "rrm_cap", (uint64_t)(high) << 32 | low);

	return;
}

uint32
bas_wlhal_sta_info_get_median_rate(uint32 *rate_arr, int arrsz)
{
	uint32 refrate;
	int i, j, lcnt;
	uint32 sorted[WL_MAX_RATE_LOG];

	memset(sorted, 0, sizeof(sorted));

	for (i = 0; i < arrsz; i++) {
		refrate = rate_arr[i];
		if (refrate == 0)
			break;
		lcnt = 0;
		for (j = 0; j < arrsz; j++) {
			if (rate_arr[j] < refrate)
				lcnt++;
		}

		for (; lcnt < arrsz; lcnt++) {
			if (!sorted[lcnt]) {
				sorted[lcnt] = rate_arr[i];
				break;
			}
		}
	}

	return sorted[i / 2];
}

void
bas_wlhal_get_bands(void *hal_response, int offset_response, uint8 *bands)
{
	uint8 i;
	char line[16];
	int used_bytes = 0;

	if (bands[0] > 3) {
		bands[0] = 3;
	}

	for (i = 1; i <= bands[0] && used_bytes < sizeof(line); i++) {
		if (bands[i] == WLC_BAND_6G) {
			used_bytes += snprintf(&line[used_bytes], sizeof(used_bytes) - used_bytes, "%s", "6G ");
		} else if (bands[i] == WLC_BAND_5G) {
			used_bytes += snprintf(&line[used_bytes], sizeof(used_bytes) - used_bytes, "%s", "5G ");
		} else if (bands[i] == WLC_BAND_2G) {
			used_bytes += snprintf(&line[used_bytes], sizeof(used_bytes) - used_bytes, "%s", "2.4G ");
		}
	}
	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, "supported_bands", line);
	return;
}

const bas_wlhal_dbg_msg_t bas_wlhal_wnm_msgs[] = {
	{ WL_WNM_BSSTRANS,		"BSS-Transition" },
	{ WL_WNM_PROXYARP,		"Proxy-ARP" },
	{ WL_WNM_MAXIDLE,		"BSS-Max-Idle-Period" },
	{ WL_WNM_MAXIDLE_STAPREF,	"STA-Preferred-BSS-Max-Idle-Period" },
	{ WL_WNM_TFS,			"Traffic-Filtering" },
	{ WL_WNM_SLEEP,			"WNM-Sleep-Mode" },
	{ WL_WNM_DMS,			"Directed-Multicast" },
	{ WL_WNM_FMS,			"Flexible-Multicast" },
	{ WL_WNM_NOTIF,			"Notification" },
	{ 0, "" }
};

void
bas_wlhal_get_wnm(void *hal_response, int offset_response, uint32 wnmmask)
{
	int i;
	int used_bytes;
	char line[512];
	char *p = line;

	fdt_setprop_u32(hal_response, offset_response, "wnmmask", wnmmask);
	for (i = 0; bas_wlhal_wnm_msgs[i].value; i++) {
		if (wnmmask & bas_wlhal_wnm_msgs[i].value) {
			used_bytes += snprintf(p, sizeof(line) - used_bytes, "%s ", bas_wlhal_wnm_msgs[i].string);
			p += used_bytes;
		}
	}
	line[sizeof(line) - 1] = '\0';
	fdt_setprop_string(hal_response, offset_response, "wnm_decoded", line);
	return;

}
