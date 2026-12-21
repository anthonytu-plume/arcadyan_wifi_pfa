/*
 * RadioTap utility routines for WL
 * This file housing the functions use by
 * wl driver.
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
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcmwifi_radiotap.c 878960 2026-09-14 18:42:53Z $
 */

#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmwifi_channels.h>
#include <bcmwifi_radiotap.h>
#include <802.11ax.h>

/* Radiotap structure length, required alignment */
const struct rtap_field rtap_parse_info[] = {
	{8, 8}, /* 0:  IEEE80211_RADIOTAP_TSFT */
	{1, 1}, /* 1:  IEEE80211_RADIOTAP_FLAGS */
	{1, 1}, /* 2:  IEEE80211_RADIOTAP_RATE */
	{4, 2}, /* 3:  IEEE80211_RADIOTAP_CHANNEL */
	{2, 2}, /* 4:  IEEE80211_RADIOTAP_FHSS */
	{1, 1}, /* 5:  IEEE80211_RADIOTAP_DBM_ANTSIGNAL */
	{1, 1}, /* 6:  IEEE80211_RADIOTAP_DBM_ANTNOISE */
	{2, 2}, /* 7:  IEEE80211_RADIOTAP_LOCK_QUALITY */
	{2, 2}, /* 8:  IEEE80211_RADIOTAP_TX_ATTENUATION */
	{2, 2}, /* 9:  IEEE80211_RADIOTAP_DB_TX_ATTENUATION */
	{1, 1}, /* 10: IEEE80211_RADIOTAP_DBM_TX_POWER */
	{1, 1}, /* 11: IEEE80211_RADIOTAP_ANTENNA */
	{1, 1}, /* 12: IEEE80211_RADIOTAP_DB_ANTSIGNAL */
	{1, 1}, /* 13: IEEE80211_RADIOTAP_DB_ANTNOISE */
	{0, 0}, /* 14: netbsd */
	{2, 2}, /* 15: IEEE80211_RADIOTAP_TXFLAGS */
	{0, 0}, /* 16: missing */
	{1, 1}, /* 17: IEEE80211_RADIOTAP_RETRIES */
	{8, 4}, /* 18: IEEE80211_RADIOTAP_XCHANNEL */
	{3, 1}, /* 19: IEEE80211_RADIOTAP_MCS */
	{8, 4}, /* 20: IEEE80211_RADIOTAP_AMPDU_STATUS */
	{12, 2}, /* 21: IEEE80211_RADIOTAP_VHT */
	{12, 8}, /* 22: IEEE80211_RADIOTAP_TIMESTAMP */
	{12, 2}, /* 23: IEEE80211_RADIOTAP_HE */
	{0, 0}, /* 24: */
	{0, 0}, /* 25: */
	{0, 0}, /* 26: */
	{0, 0}, /* 27: */
	{10, 4}, /* 28: IEEE80211_RADIOTAP_TLVS */
	{0, 0}, /* 29: IEEE80211_RADIOTAP_RADIOTAP_NAMESPACE */
	{6, 2}, /* 30: IEEE80211_RADIOTAP_VENDOR_NAMESPACE */
	{0, 0}  /* 31: IEEE80211_RADIOTAP_EXT */
};

static const uint8 brcm_oui[] =  {0x00, 0x10, 0x18};

#ifdef WLTXMONITOR
#endif /* WLTXMONITOR */

static int
wl_radiotap_rx_channel_frequency(wl_rxsts_t *rxsts)
{
	switch (CHSPEC_BAND(rxsts->chanspec)) {
	case WL_CHANSPEC_BAND_2G:
		return wf_channel2mhz(wf_chspec_ctlchan(rxsts->chanspec), WF_CHAN_FACTOR_2_4_G);
	case WL_CHANSPEC_BAND_5G:
		return wf_channel2mhz(wf_chspec_ctlchan(rxsts->chanspec), WF_CHAN_FACTOR_5_G);
	case WL_CHANSPEC_BAND_6G:
		return wf_channel2mhz(wf_chspec_ctlchan(rxsts->chanspec), WF_CHAN_FACTOR_6_G);
	default:
		break;
	}
	/* is assert needed? */
	ASSERT(0);
	return 0;
}

static uint16
wl_radiotap_rx_channel_flags(wl_rxsts_t *rxsts)
{
	switch (CHSPEC_BAND(rxsts->chanspec)) {
	case WL_CHANSPEC_BAND_2G:
		return (IEEE80211_CHAN_2GHZ | IEEE80211_CHAN_DYN);
	case WL_CHANSPEC_BAND_5G:
		return (IEEE80211_CHAN_5GHZ | IEEE80211_CHAN_OFDM);
	case WL_CHANSPEC_BAND_6G:
		/* no radiotap flag defined for 6G */
		return IEEE80211_CHAN_OFDM;
	default:
		break;
	}
	/* is assert needed? */
	ASSERT(0);
	return 0;
}

static uint8
wl_radiotap_rx_flags(struct dot11_header *mac_header, wl_rxsts_t *rxsts)
{
	uint8 flags = IEEE80211_RADIOTAP_F_FCS;
	uint16 fc;

	fc = ltoh16(mac_header->fc);

	/* Active code for BCM_PCAP only */
	if (rxsts->no_fcs) {
		flags &= ~IEEE80211_RADIOTAP_F_FCS;
	}

	if (rxsts->preamble == WL_RXS_PREAMBLE_SHORT) {
		flags |= IEEE80211_RADIOTAP_F_SHORTPRE;
	}

	if (fc & FC_WEP) {
		flags |= IEEE80211_RADIOTAP_F_WEP;
	}

	if (fc & FC_MOREFRAG) {
		flags |= IEEE80211_RADIOTAP_F_FRAG;
	}

	return flags;
}

uint
wl_radiotap_rx_legacy(struct dot11_header *mac_header,
	wl_rxsts_t *rxsts, wl_radiotap_legacy_t *rtl)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;
	uint16 rtap_len;
#ifdef WL11AC
	uint16 fc;
#endif /* WL11AC */

	rtap_len = sizeof(wl_radiotap_legacy_t);
	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	rtl->ieee_radiotap.it_version = 0;
	rtl->ieee_radiotap.it_pad = 0;
	rtl->ieee_radiotap.it_len = HTOL16(rtap_len);
	rtl->ieee_radiotap.it_present = HTOL32(WL_RADIOTAP_PRESENT_LEGACY);

	rtl->it_present_ext = HTOL32(WL_RADIOTAP_LEGACY_VHT);
	rtl->tsft_l = htol32(rxsts->mactime);
	rtl->tsft_h = 0;
	rtl->flags = flags;
	rtl->rate = (uint8)rxsts->datarate;
	rtl->channel_freq = HTOL16(channel_frequency);
	rtl->channel_flags = HTOL16(channel_flags);
	rtl->signal = (int8)rxsts->signal;
	rtl->noise = (int8)rxsts->noise;
	rtl->antenna = (int8)rxsts->antenna;

	/* Broadcom specific */
	memcpy(rtl->vend_oui, brcm_oui, sizeof(brcm_oui));
	rtl->vend_skip_len = WL_RADIOTAP_LEGACY_SKIP_LEN;
	rtl->vend_sns = 0;

	/* VHT b/w signalling */
	memset(&rtl->nonht_vht, 0, sizeof(rtl->nonht_vht));
	rtl->nonht_vht.len = WL_RADIOTAP_NONHT_VHT_LEN;
#ifdef WL11AC
	fc = ltoh16(mac_header->fc);
	if (((fc & FC_KIND_MASK) == FC_RTS) ||
		((fc & FC_KIND_MASK) == FC_CTS)) {
		rtl->nonht_vht.flags |= WL_RADIOTAP_F_NONHT_VHT_BW;
		rtl->nonht_vht.bw = (uint8)rxsts->bw_nonht;
		rtl->vend_sns = WL_RADIOTAP_LEGACY_SNS;

	}

	if ((fc & FC_KIND_MASK) == FC_RTS) {
		if (rxsts->vhtflags & WL_RXS_VHTF_DYN_BW_NONHT)
			rtl->nonht_vht.flags
				|= WL_RADIOTAP_F_NONHT_VHT_DYN_BW;
	}
#endif /* WL11AC */

	return 0;
}

uint
wl_radiotap_rx_ht(struct dot11_header *mac_header, wl_rxsts_t *rxsts, wl_radiotap_ht_t *rtht)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;
	uint16 rtap_len;

	rtap_len = sizeof(wl_radiotap_ht_t);
	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	rtht->ieee_radiotap.it_version = 0;
	rtht->ieee_radiotap.it_pad = 0;
	rtht->ieee_radiotap.it_len = HTOL16(rtap_len);
	rtht->ieee_radiotap.it_present = HTOL32(WL_RADIOTAP_PRESENT_HT);

	rtht->rt_common.tsft_l = HTOL32(rxsts->mactime);
	rtht->rt_common.tsft_h = 0;
	rtht->rt_common.flags = flags;
	rtht->rt_common.u.pad1 = 0;
	rtht->rt_common.channel_freq = HTOL16(channel_frequency);
	rtht->rt_common.channel_flags = HTOL16(channel_flags);
	rtht->rt_common.signal = (int8)rxsts->signal;
	rtht->rt_common.noise = (int8)rxsts->noise;
	rtht->rt_common.antenna = (uint8)rxsts->antenna;

	/* add standard MCS */
	rtht->mcs_known = (IEEE80211_RADIOTAP_MCS_HAVE_BW |
		IEEE80211_RADIOTAP_MCS_HAVE_MCS |
		IEEE80211_RADIOTAP_MCS_HAVE_GI |
		IEEE80211_RADIOTAP_MCS_HAVE_FEC |
		IEEE80211_RADIOTAP_MCS_HAVE_FMT);

	rtht->mcs_flags = 0;
	switch (rxsts->htflags & WL_RXS_HTF_BW_MASK) {
		case WL_RXS_HTF_20L:
			rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_BW_20L;
			break;
		case WL_RXS_HTF_20U:
			rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_BW_20U;
			break;
		case WL_RXS_HTF_40:
			rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_BW_40;
			break;
		default:
			rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_BW_20;
	}

	if (rxsts->htflags & WL_RXS_HTF_SGI) {
		rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_SGI;
	}

	if (rxsts->preamble & WL_RXS_PREAMBLE_HT_GF) {
		rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_FMT_GF;
	}

	if (rxsts->htflags & WL_RXS_HTF_LDPC) {
		rtht->mcs_flags |= IEEE80211_RADIOTAP_MCS_FEC_LDPC;
	}
	rtht->mcs_index = rxsts->mcs;

	return 0;
}

uint
wl_radiotap_rx_vht(struct dot11_header *mac_header, wl_rxsts_t *rxsts, wl_radiotap_vht_t *rtvht)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;
	uint16 rtap_len;

	rtap_len = sizeof(wl_radiotap_vht_t);
	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	rtvht->ieee_radiotap.it_version = 0;
	rtvht->ieee_radiotap.it_pad = 0;
	rtvht->ieee_radiotap.it_len = HTOL16(rtap_len);
	rtvht->ieee_radiotap.it_present = HTOL32(WL_RADIOTAP_PRESENT_VHT);

	rtvht->rt_common.tsft_l = HTOL32(rxsts->mactime);
	rtvht->rt_common.tsft_h = 0;
	rtvht->rt_common.flags = flags;
	rtvht->rt_common.u.pad1 = 0;
	rtvht->rt_common.channel_freq = HTOL16(channel_frequency);
	rtvht->rt_common.channel_flags = HTOL16(channel_flags);
	rtvht->rt_common.signal = (int8)rxsts->signal;
	rtvht->rt_common.noise = (int8)rxsts->noise;
	rtvht->rt_common.antenna = (uint8)rxsts->antenna;

	rtvht->vht_known = (IEEE80211_RADIOTAP_VHT_HAVE_STBC |
		IEEE80211_RADIOTAP_VHT_HAVE_TXOP_PS |
		IEEE80211_RADIOTAP_VHT_HAVE_GI |
		IEEE80211_RADIOTAP_VHT_HAVE_SGI_NSYM_DA |
		IEEE80211_RADIOTAP_VHT_HAVE_LDPC_EXTRA |
		IEEE80211_RADIOTAP_VHT_HAVE_BF |
		IEEE80211_RADIOTAP_VHT_HAVE_BW |
		IEEE80211_RADIOTAP_VHT_HAVE_GID |
		IEEE80211_RADIOTAP_VHT_HAVE_PAID);

	STATIC_ASSERT(WL_RXS_VHTF_STBC ==
		IEEE80211_RADIOTAP_VHT_STBC);
	STATIC_ASSERT(WL_RXS_VHTF_TXOP_PS ==
		IEEE80211_RADIOTAP_VHT_TXOP_PS);
	STATIC_ASSERT(WL_RXS_VHTF_SGI ==
		IEEE80211_RADIOTAP_VHT_SGI);
	STATIC_ASSERT(WL_RXS_VHTF_SGI_NSYM_DA ==
		IEEE80211_RADIOTAP_VHT_SGI_NSYM_DA);
	STATIC_ASSERT(WL_RXS_VHTF_LDPC_EXTRA ==
		IEEE80211_RADIOTAP_VHT_LDPC_EXTRA);
	STATIC_ASSERT(WL_RXS_VHTF_BF ==
		IEEE80211_RADIOTAP_VHT_BF);

	rtvht->vht_flags = (uint8)HTOL16(rxsts->vhtflags);

	STATIC_ASSERT(WL_RXS_VHT_BW_20 ==
		IEEE80211_RADIOTAP_VHT_BW_20);
	STATIC_ASSERT(WL_RXS_VHT_BW_40 ==
		IEEE80211_RADIOTAP_VHT_BW_40);
	STATIC_ASSERT(WL_RXS_VHT_BW_20L ==
		IEEE80211_RADIOTAP_VHT_BW_20L);
	STATIC_ASSERT(WL_RXS_VHT_BW_20U ==
		IEEE80211_RADIOTAP_VHT_BW_20U);
	STATIC_ASSERT(WL_RXS_VHT_BW_80 ==
		IEEE80211_RADIOTAP_VHT_BW_80);
	STATIC_ASSERT(WL_RXS_VHT_BW_40L ==
		IEEE80211_RADIOTAP_VHT_BW_40L);
	STATIC_ASSERT(WL_RXS_VHT_BW_40U ==
		IEEE80211_RADIOTAP_VHT_BW_40U);
	STATIC_ASSERT(WL_RXS_VHT_BW_20LL ==
		IEEE80211_RADIOTAP_VHT_BW_20LL);
	STATIC_ASSERT(WL_RXS_VHT_BW_20LU ==
		IEEE80211_RADIOTAP_VHT_BW_20LU);
	STATIC_ASSERT(WL_RXS_VHT_BW_20UL ==
		IEEE80211_RADIOTAP_VHT_BW_20UL);
	STATIC_ASSERT(WL_RXS_VHT_BW_20UU ==
		IEEE80211_RADIOTAP_VHT_BW_20UU);

	rtvht->vht_bw = rxsts->bw;

	rtvht->vht_mcs_nss[0] = (rxsts->mcs << 4) |
		(rxsts->nss & IEEE80211_RADIOTAP_VHT_NSS);
	rtvht->vht_mcs_nss[1] = 0;
	rtvht->vht_mcs_nss[2] = 0;
	rtvht->vht_mcs_nss[3] = 0;

	STATIC_ASSERT(WL_RXS_VHTF_CODING_LDCP ==
		IEEE80211_RADIOTAP_VHT_CODING_LDPC);

	rtvht->vht_coding = rxsts->coding;
	rtvht->vht_group_id = rxsts->gid;
	rtvht->vht_partial_aid = HTOL16(rxsts->aid);

	rtvht->ampdu_flags = IEEE80211_RADIOTAP_AMPDU_LAST_KNOWN;
	rtvht->ampdu_delim_crc = 0;

	rtvht->ampdu_ref_num = rxsts->ampdu_counter;

	if (!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_FIRST) &&
		!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_SUB)) {
		rtvht->ampdu_flags |= IEEE80211_RADIOTAP_AMPDU_IS_LAST;
	}

	return 0;
}

uint
wl_radiotap_rx_he(struct dot11_header *mac_header, wl_rxsts_t *rxsts, wl_radiotap_he_t *rthe)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;
	uint16 rtap_len;
	uint32 ul_dl = 0, beamchange = 0, dcm = 0, gi = 0, ltf = 0;
	uint32 bw = 0, ldpc_extsym = 0, stbc = 0, fec = 0, txbf = 0;
	uint32 spatial_reuse = 0, spatial_reuse2 = 0, spatial_reuse3 = 0, spatial_reuse4 = 0;
	uint32 bss_color = 0, ped = 0, txop = 0, doppler = 0;
	uint32 he_format = 0, midamble = 0, giltf = 0;

	rtap_len = sizeof(wl_radiotap_he_t);
	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	rthe->ieee_radiotap.it_version = 0;
	rthe->ieee_radiotap.it_pad = 0;
	rthe->ieee_radiotap.it_len = HTOL16(rtap_len);
	rthe->ieee_radiotap.it_present =
		HTOL32(WL_RADIOTAP_PRESENT_HE);

	rthe->rt_common.tsft_l = HTOL32(rxsts->mactime);
	rthe->rt_common.tsft_h = 0;
	rthe->rt_common.flags = flags;
	rthe->rt_common.u.pad1 = 0;
	rthe->rt_common.channel_freq = HTOL16(channel_frequency);
	rthe->rt_common.channel_flags = HTOL16(channel_flags);
	rthe->rt_common.signal = (int8)rxsts->signal;
	rthe->rt_common.noise = (int8)rxsts->noise;
	rthe->rt_common.antenna = (uint8)rxsts->antenna;

	he_format = (rxsts->nfrmtype & WL_RXS_NFRM_HE_EXT_MASK) >> WL_RXS_NFRM_HE_EXT_SHIFT;

	/* set Radiotap KNOWN bit */
	switch (he_format) {
		case HE_PPDU_SU:
		case HE_PPDU_ERSU:
			rthe->data1 = (he_format |
				IEEE80211_RADIOTAP_HE_HAVE_BSS_COLOR |
				IEEE80211_RADIOTAP_HE_HAVE_BEAM_CHANGE |
				IEEE80211_RADIOTAP_HE_HAVE_UL_DL |
				IEEE80211_RADIOTAP_HE_HAVE_MCS |
				IEEE80211_RADIOTAP_HE_HAVE_DCM |
				IEEE80211_RADIOTAP_HE_HAVE_BSS_COLOR |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE |
				IEEE80211_RADIOTAP_HE_HAVE_CODING |
				IEEE80211_RADIOTAP_HE_HAVE_LDPC_EXTSYM |
				IEEE80211_RADIOTAP_HE_HAVE_STBC |
				IEEE80211_RADIOTAP_HE_HAVE_BW |
				IEEE80211_RADIOTAP_HE_HAVE_DOPPLER);
			rthe->data2 = (IEEE80211_RADIOTAP_HE_HAVE_PRI_SEC_80M |
				IEEE80211_RADIOTAP_HE_HAVE_GI |
				IEEE80211_RADIOTAP_HE_HAVE_LTF |
				IEEE80211_RADIOTAP_HE_HAVE_FEC |
				IEEE80211_RADIOTAP_HE_HAVE_TXBF |
				IEEE80211_RADIOTAP_HE_HAVE_PED |
				IEEE80211_RADIOTAP_HE_HAVE_TXOP);
			break;
		case HE_PPDU_MU:
			rthe->data1 = (he_format |
				IEEE80211_RADIOTAP_HE_HAVE_UL_DL |
				IEEE80211_RADIOTAP_HE_HAVE_MCS |
				IEEE80211_RADIOTAP_HE_HAVE_DCM |
				IEEE80211_RADIOTAP_HE_HAVE_BSS_COLOR |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE |
				IEEE80211_RADIOTAP_HE_HAVE_LDPC_EXTSYM |
				IEEE80211_RADIOTAP_HE_HAVE_STBC |
				IEEE80211_RADIOTAP_HE_HAVE_BW |
				IEEE80211_RADIOTAP_HE_HAVE_DOPPLER);
			rthe->data2 = (
				IEEE80211_RADIOTAP_HE_HAVE_GI |
				IEEE80211_RADIOTAP_HE_HAVE_LTF |
				IEEE80211_RADIOTAP_HE_HAVE_TXOP |
				IEEE80211_RADIOTAP_HE_HAVE_FEC |
				IEEE80211_RADIOTAP_HE_HAVE_PED |
				IEEE80211_RADIOTAP_HE_HAVE_RU_ALLOC_OFFSET);
			break;
		case HE_PPDU_TB:
			rthe->data1 = (he_format |
				IEEE80211_RADIOTAP_HE_HAVE_BSS_COLOR |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE2 |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE3 |
				IEEE80211_RADIOTAP_HE_HAVE_SPTL_REUSE4 |
				IEEE80211_RADIOTAP_HE_HAVE_BW);
			rthe->data2 = IEEE80211_RADIOTAP_HE_HAVE_TXOP;
			break;
	}

	switch (he_format) {
		case HE_PPDU_SU:
		case HE_PPDU_ERSU:
			beamchange = (rxsts->sig_a1 & HE_SIGA_BEAM_CHANGE_PLCP0) >>
				HESU_SIGA_BEAM_CHANGE_SHIFT;
			ul_dl = HESU_SIGA_UL_DL(rxsts->sig_a1);
			dcm = HESU_SIGA_DCM(rxsts->sig_a1);
			bss_color = HE_SIGA_BSS_COLOR(rxsts->sig_a1, he_format);
			spatial_reuse = HE_SIGA_SPATIAL_REUSE(rxsts->sig_a1, he_format);
			bw = HE_SIGA_BW(rxsts->sig_a1, he_format);
			txop = HE_SIGA2_TXOP(rxsts->sig_a2);
			ldpc_extsym = HESU_SIGA2_LDPC_EXTSYM(rxsts->sig_a2);
			stbc = HESU_SIGA2_STBC(rxsts->sig_a2);
			txbf = (rxsts->sig_a2 >> HESU_SIGA2_TXBF_SHIFT) & 0x1;
			fec = HESU_SIGA2_FEC(rxsts->sig_a2);
			ped = HESU_SIGA2_PED(rxsts->sig_a2);
			doppler = HESU_SIGA2_DOPPLER(rxsts->sig_a2);
			giltf = HESU_SIGA_GILTF(rxsts->sig_a1);
			break;
		case HE_PPDU_MU:
			ul_dl = HEMU_SIGA_UL_DL(rxsts->sig_a1);
			//todo : dcm for SIGB
			bss_color = HE_SIGA_BSS_COLOR(rxsts->sig_a1, he_format);
			spatial_reuse = HE_SIGA_SPATIAL_REUSE(rxsts->sig_a1, he_format);
			bw = HE_SIGA_BW(rxsts->sig_a1, he_format);
			//to do ....
			doppler = HEMU_SIGA2_DOPPLER(rxsts->sig_a2);
			txop = HE_SIGA2_TXOP(rxsts->sig_a2);
			ldpc_extsym = HEMU_SIGA2_LDPC_EXTSYM(rxsts->sig_a2);
			stbc = HEMU_SIGA2_STBC(rxsts->sig_a2);
			fec = HEMU_SIGA2_FEC(rxsts->sig_a2);
			ped = HEMU_SIGA2_PED(rxsts->sig_a2);
			giltf = HEMU_SIGA_GILTF(rxsts->sig_a1);
			break;
		case HE_PPDU_TB:
			bss_color = HE_SIGA_BSS_COLOR(rxsts->sig_a1, he_format);
			spatial_reuse = HE_SIGA_SPATIAL_REUSE(rxsts->sig_a1, he_format);
			spatial_reuse2 = HETB_SIGA_SPATIAL_REUSE2(rxsts->sig_a1);
			spatial_reuse3 = HETB_SIGA_SPATIAL_REUSE3(rxsts->sig_a1);
			spatial_reuse4 = HETB_SIGA_SPATIAL_REUSE4(rxsts->sig_a1);
			bw = HE_SIGA_BW(rxsts->sig_a1, he_format);
			txop = HE_SIGA2_TXOP(rxsts->sig_a2);
			break;
	}

	if ((doppler) && (he_format == HE_PPDU_SU || he_format == HE_PPDU_ERSU)) {
		/* doppler = 1 */
		rthe->data2 = rthe->data2 | IEEE80211_RADIOTAP_HE_HAVE_MIDAMBLE;
		midamble = (((rxsts->sig_a1 & HE_SIGA_NSTS_MASK) >> HE_SIGA_NSTS_SHIFT) & 0x4);
	}

	if (he_format != HE_PPDU_TB) {
		switch (giltf) {
			case HE_LTF_1_GI_1_6us:
				ltf = IEEE80211_RADIOTAP_HE_LTF_SIZE_1x;
				gi = IEEE80211_RADIOTAP_HE_GI_0_8us;
				break;
			case HE_LTF_2_GI_0_8us:
				ltf = IEEE80211_RADIOTAP_HE_LTF_SIZE_2x;
				gi = IEEE80211_RADIOTAP_HE_GI_0_8us;
				break;
			case HE_LTF_2_GI_1_6us:
				ltf = IEEE80211_RADIOTAP_HE_LTF_SIZE_2x;
				gi = IEEE80211_RADIOTAP_HE_GI_1_6us;
				break;
			case HE_LTF_4_GI_3_2us:
				ltf = IEEE80211_RADIOTAP_HE_LTF_SIZE_4x;
				gi = IEEE80211_RADIOTAP_HE_GI_3_2us;
				if (dcm && stbc)
					gi = IEEE80211_RADIOTAP_HE_GI_0_8us;
				break;
		}
	}

	rthe->data3 = (bss_color |
		beamchange << IEEE80211_RADIOTAP_HE_BEAM_CHANGE_SHIFT |
		ul_dl << IEEE80211_RADIOTAP_HE_UL_DL_SHIFT |
		rxsts->mcs << IEEE80211_RADIOTAP_HE_MCS_SHIFT |
		dcm << IEEE80211_RADIOTAP_HE_DCM_SHIFT |
		rxsts->coding << IEEE80211_RADIOTAP_HE_CODING_SHIFT |
		ldpc_extsym << IEEE80211_RADIOTAP_HE_LDPC_EXTSYM_SHIFT |
		stbc << IEEE80211_RADIOTAP_HE_STBC_SHIFT);

	switch (he_format) {
		case HE_PPDU_SU:
		case HE_PPDU_ERSU:
			rthe->data4 = spatial_reuse;
			break;
		case HE_PPDU_MU:
			rthe->data4 = (spatial_reuse |
				((rxsts->aid & IEEE80211_RADIOTAP_HE_STA_ID_MASK) <<
					IEEE80211_RADIOTAP_HE_STA_ID_SHIFT));
			break;
		case HE_PPDU_TB:
			rthe->data4 = (spatial_reuse << IEEE80211_RADIOTAP_HE_SPTL_REUSE_SHIFT |
				spatial_reuse2 << IEEE80211_RADIOTAP_HE_SPTL_REUSE2_SHIFT |
				spatial_reuse3 << IEEE80211_RADIOTAP_HE_SPTL_REUSE3_SHIFT |
				spatial_reuse4 << IEEE80211_RADIOTAP_HE_SPTL_REUSE4_SHIFT);
			break;
	}
	rthe->data5 = (bw |
		gi << IEEE80211_RADIOTAP_HE_GI_SHIFT |
		ltf << IEEE80211_RADIOTAP_HE_LTF_SHIFT |
		fec << IEEE80211_RADIOTAP_HE_FEC_SHIFT |
		txbf << IEEE80211_RADIOTAP_HE_TXBF_SHIFT |
		ped << IEEE80211_RADIOTAP_HE_PED_SHIFT);

	if ((he_format == HE_PPDU_MU) && !HEMU_SIGA_SIGB_COMPRESSION(rxsts->sig_a1)) {
		rthe->data5 |= HEMU_SIGA2_NUM_LTF(rxsts->sig_a2) <<
			IEEE80211_RADIOTAP_HE_NUM_LTF_SHIFT;
	}

	rthe->data6 = ((rxsts->nss & IEEE80211_RADIOTAP_HE_NSTS_MASK) |
		doppler << IEEE80211_RADIOTAP_HE_DOPPLER_SHIFT |
		txop << IEEE80211_RADIOTAP_HE_TXOP_SHIFT |
		midamble << IEEE80211_RADIOTAP_HE_MIDAMBLE_SHIFT);

	rthe->ampdu_flags = (IEEE80211_RADIOTAP_AMPDU_EOF_KNOWN |
		IEEE80211_RADIOTAP_AMPDU_LAST_KNOWN);
	rthe->ampdu_ref_num = rxsts->ampdu_counter;
	if (!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_FIRST) &&
		!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_SUB)) {
		rthe->ampdu_flags |= IEEE80211_RADIOTAP_AMPDU_IS_LAST;
		// rxsts->ampdu_counter++;
	}

	/* S-MPDU */
	if (rxsts->nfrmtype & WL_RXS_NFRM_SMPDU) {
		rthe->ampdu_flags |= IEEE80211_RADIOTAP_AMPDU_EOF;
	}

	return 0;
}

/* Sub-fields of the EHT/UHR-SIG "overflow" word (rxsts->eht_usig_ovfl, see
 * wlc_usig_fill_rtap_fields() in bcmwifi_monitor.c for how it is captured).
 */
struct wlc_eht_usig_ovfl {
	uint8 spatial_reuse;
	uint8 cpltf;		/* combined GI x LTF-size code, EHT_PLCP_USIG_OVFL_CPLTF_* */
	uint8 numltf;
	uint8 ldpc_extra;
	uint8 pre_fec_factor;
	uint8 pe_disambiguity;
};

static void
wlc_eht_usig_ovfl_decode(uint32 ovfl, struct wlc_eht_usig_ovfl *f)
{
	f->spatial_reuse = (ovfl & EHT_PLCP_USIG_OVFL_SPATIALREUSE_MASK) >>
		EHT_PLCP_USIG_OVFL_SPATIALREUSE_SHIFT;
	f->cpltf = (ovfl & EHT_PLCP_USIG_OVFL_CPLTF_MASK) >>
		EHT_PLCP_USIG_OVFL_CPLTF_SHIFT;
	f->numltf = (ovfl & EHT_PLCP_USIG_OVFL_NUMLTF_MASK) >>
		EHT_PLCP_USIG_OVFL_NUMLTF_SHIFT;
	f->ldpc_extra = (ovfl & EHT_PLCP_USIG_OVFL_LDPCEXT_MASK) >>
		EHT_PLCP_USIG_OVFL_LDPCEXT_SHIFT;
	f->pre_fec_factor = (ovfl & EHT_PLCP_USIG_OVFL_AFACTOR_MASK) >>
		EHT_PLCP_USIG_OVFL_AFACTOR_SHIFT;
	f->pe_disambiguity = (ovfl & EHT_PLCP_USIG_OVFL_PEDISMB_MASK) >>
		EHT_PLCP_USIG_OVFL_PEDISMB_SHIFT;
}

/* populate EHT IEEE802.11 Radiotap */
uint
wl_radiotap_rx_eht(struct dot11_header *mac_header, wl_rxsts_t *rxsts, wl_radiotap_eht_t *rteht)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;

	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	memset(rteht, 0, sizeof(wl_radiotap_eht_t));
	/* IEEE80211 Radiotap Header */
	rteht->ieee_radiotap.it_version = 0;
	rteht->ieee_radiotap.it_pad = 0;
	rteht->ieee_radiotap.it_len = HTOL16(sizeof(wl_radiotap_eht_t));

	/* IEEE80211 Radiotap Present flags */
	rteht->ieee_radiotap.it_present = HTOL32(WL_RADIOTAP_PRESENT_EHT);
	rteht->rt_common.tsft_l = HTOL32(rxsts->mactime);
	rteht->rt_common.tsft_h = 0;
	rteht->rt_common.flags = flags;
	rteht->rt_common.u.pad1 = 0;
	rteht->rt_common.channel_freq = HTOL16(channel_frequency);
	rteht->rt_common.channel_flags = HTOL16(channel_flags);
	rteht->rt_common.signal = (int8)rxsts->signal;
	rteht->rt_common.noise = (int8)rxsts->noise;
	rteht->rt_common.antenna = (uint8)rxsts->antenna;

	/* IEEE80211 Radiotap AMPDU Status */
	rteht->ampdu_ref_num = HTOL32(rxsts->ampdu_counter);

	rteht->ampdu_flags = HTOL16(IEEE80211_RADIOTAP_AMPDU_EOF_KNOWN |
		IEEE80211_RADIOTAP_AMPDU_LAST_KNOWN);
	if (!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_FIRST) &&
			!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_SUB)) {
		rteht->ampdu_flags |= HTOL16(IEEE80211_RADIOTAP_AMPDU_IS_LAST);
	}

	/* S-MPDU */
	if (rxsts->nfrmtype & WL_RXS_NFRM_SMPDU) {
		rteht->ampdu_flags |= HTOL16(IEEE80211_RADIOTAP_AMPDU_EOF);
	}

	/* EHT TLV */
	rteht->eht_t = HTOL16(IEEE80211_RADIOTAP_TLV_EHT);
	rteht->eht_l = HTOL16(IEEE80211_RADIOTAP_EHT_TLV_LEN);

	/*
	 * EHT known/data[0]: spatial reuse, GI/LTF size, N_LTF, LDPC extra
	 * symbol, pre-FEC padding factor and PE disambiguity, derived from
	 * the EHT-SIG overflow word (see wlc_eht_usig_ovfl_decode() and the
	 * comment on wlc_usig_fill_rtap_fields() in bcmwifi_monitor.c). This
	 * is confirmed valid for SU/MU PPDU; PPDU sub-type is not classified
	 * on this path, so TB/ELR captures may show incorrect values here.
	 * RU/MRU allocation (data[1]-data[6]) and the sounding/non-OFDMA
	 * user-count fields (data[7], data[8]) have no source in wl_rxsts_t
	 * and are left unknown.
	 */
	{
		struct wlc_eht_usig_ovfl ovfl;
		static const uint8 cpltf_to_gi[] = {
			IEEE80211_RADIOTAP_EHT_GI_0_8, IEEE80211_RADIOTAP_EHT_GI_1_6,
			IEEE80211_RADIOTAP_EHT_GI_0_8, IEEE80211_RADIOTAP_EHT_GI_3_2
		};
		static const uint8 cpltf_to_ltf[] = {
			IEEE80211_RADIOTAP_EHT_LTF_SYM_SZ_2X, IEEE80211_RADIOTAP_EHT_LTF_SYM_SZ_2X,
			IEEE80211_RADIOTAP_EHT_LTF_SYM_SZ_4X, IEEE80211_RADIOTAP_EHT_LTF_SYM_SZ_4X
		};
		uint8 cpltf;

		wlc_eht_usig_ovfl_decode(rxsts->eht_usig_ovfl, &ovfl);
		cpltf = ovfl.cpltf & 0x3;

		rteht->known = HTOL32(IEEE80211_RADIOTAP_EHT_HAVE_SPATIAL_REUSE |
			IEEE80211_RADIOTAP_EHT_HAVE_GI |
			IEEE80211_RADIOTAP_EHT_HAVE_NUMBER_LTF_SYM |
			IEEE80211_RADIOTAP_EHT_HAVE_LDPC_EXTRA_SYM_SEG |
			IEEE80211_RADIOTAP_EHT_HAVE_PRE_FEC_PADDING_FACTOR |
			IEEE80211_RADIOTAP_EHT_HAVE_PE_DISAMBIGUITY);

		rteht->data[0] = HTOL32(
			((uint32)ovfl.spatial_reuse << IEEE80211_RADIOTAP_EHT_SPATIAL_REUSE_SHIFT) |
			((uint32)cpltf_to_gi[cpltf] << IEEE80211_RADIOTAP_EHT_GI_SHIFT) |
			((uint32)cpltf_to_ltf[cpltf] << IEEE80211_RADIOTAP_EHT_LTF_SYM_SZ_SHIFT) |
			((uint32)ovfl.numltf << IEEE80211_RADIOTAP_EHT_NUM_LTF_SYM_SHIFT) |
			((uint32)ovfl.ldpc_extra << IEEE80211_RADIOTAP_EHT_LDPC_EXTRA_SYM_SHIFT) |
			((uint32)ovfl.pre_fec_factor <<
				IEEE80211_RADIOTAP_EHT_PREFEC_PAD_FACTOR_SHIFT) |
			((uint32)ovfl.pe_disambiguity <<
				IEEE80211_RADIOTAP_EHT_PE_DISAMBIQUITY_SHIFT));
	}

	/* WL11BE:MONITOR fill EHT User info field */
	rteht->user_info = HTOL32(IEEE80211_RADIOTAP_EHT_HAVE_MCS |
		IEEE80211_RADIOTAP_EHT_HAVE_NSS |
		IEEE80211_RADIOTAP_EHT_HAVE_CODING);
	/* mcs */
	rteht->user_info |= HTOL32(((rxsts->mcs & (IEEE80211_RADIOTAP_EHT_MCS_USR_INF_MASK >>
		IEEE80211_RADIOTAP_EHT_MCS_USR_INF_SHIFT))
		<< IEEE80211_RADIOTAP_EHT_MCS_USR_INF_SHIFT));
	/* nss */
	rteht->user_info |= HTOL32(((rxsts->nss & (IEEE80211_RADIOTAP_EHT_NSS_USR_INF_MASK >>
		IEEE80211_RADIOTAP_EHT_NSS_USR_INF_SHIFT))
		<< IEEE80211_RADIOTAP_EHT_NSS_USR_INF_SHIFT));
	/* coding */
	rteht->user_info |= HTOL32(((rxsts->coding & (IEEE80211_RADIOTAP_EHT_CODING_MASK >>
		IEEE80211_RADIOTAP_EHT_CODING_SHIFT))
		<< IEEE80211_RADIOTAP_EHT_CODING_SHIFT));

	/* U-SIG TLV */
	rteht->usig_t = HTOL16(IEEE80211_RADIOTAP_TLV_U_SIG);
	rteht->usig_l = HTOL16(IEEE80211_RADIOTAP_USIG_TLV_LEN);

	/* U-SIG common, value/mask fields */
	rteht->common = HTOL32(rxsts->eht_usig_cmn);
	rteht->value = HTOL32(rxsts->eht_usig_val);
	rteht->mask = HTOL32(0xFFFFFFFF);

	return 0;
}

#ifdef BCM_RADIOTAP_WFA_DRAFT
/* populate UHR IEEE802.11 Radiotap */
uint
wl_radiotap_rx_uhr(struct dot11_header *mac_header, wl_rxsts_t *rxsts, wl_radiotap_uhr_t *rtuhr)
{
	uint16 channel_frequency;
	uint16 channel_flags;
	uint8 flags;
	struct wlc_eht_usig_ovfl ovfl;

	channel_frequency = (uint16)wl_radiotap_rx_channel_frequency(rxsts);
	channel_flags = wl_radiotap_rx_channel_flags(rxsts);
	flags = wl_radiotap_rx_flags(mac_header, rxsts);

	memset(rtuhr, 0, sizeof(wl_radiotap_uhr_t));
	/* IEEE80211 Radiotap Header */
	rtuhr->ieee_radiotap.it_version = 0;
	rtuhr->ieee_radiotap.it_pad = 0;
	rtuhr->ieee_radiotap.it_len = HTOL16(sizeof(wl_radiotap_uhr_t));

	/* IEEE80211 Radiotap Present flags */
	rtuhr->ieee_radiotap.it_present = HTOL32(WL_RADIOTAP_PRESENT_UHR);
	rtuhr->rt_common.tsft_l = HTOL32(rxsts->mactime);
	rtuhr->rt_common.tsft_h = 0;
	rtuhr->rt_common.flags = flags;
	rtuhr->rt_common.u.pad1 = 0;
	rtuhr->rt_common.channel_freq = HTOL16(channel_frequency);
	rtuhr->rt_common.channel_flags = HTOL16(channel_flags);
	rtuhr->rt_common.signal = (int8)rxsts->signal;
	rtuhr->rt_common.noise = (int8)rxsts->noise;
	rtuhr->rt_common.antenna = (uint8)rxsts->antenna;

	/* IEEE80211 Radiotap AMPDU Status */
	rtuhr->ampdu_ref_num = HTOL32(rxsts->ampdu_counter);

	rtuhr->ampdu_flags = HTOL16(IEEE80211_RADIOTAP_AMPDU_EOF_KNOWN |
		IEEE80211_RADIOTAP_AMPDU_LAST_KNOWN);
	if (!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_FIRST) &&
			!(rxsts->nfrmtype & WL_RXS_NFRM_AMPDU_SUB)) {
		rtuhr->ampdu_flags |= HTOL16(IEEE80211_RADIOTAP_AMPDU_IS_LAST);
	}

	/* S-MPDU */
	if (rxsts->nfrmtype & WL_RXS_NFRM_SMPDU) {
		rtuhr->ampdu_flags |= HTOL16(IEEE80211_RADIOTAP_AMPDU_EOF);
	}

	/* UHR TLV */
	rtuhr->uhr_t = HTOL16(IEEE80211_RADIOTAP_TLV_UHR);
	rtuhr->uhr_l = HTOL16(IEEE80211_RADIOTAP_UHR_TLV_FIXED_LEN +
		IEEE80211_RADIOTAP_UHR_USER_ENTRY_LEN);

	/*
	 * UHR known/data[0]: spatial reuse, N_LTF, LDPC extra symbol, pre-FEC
	 * padding factor and PE disambiguity, derived the same way as EHT's
	 * (see wlc_eht_usig_ovfl_decode()); same SU/MU-only caveat applies.
	 * UHR's gi_ltf_size (data[0] bits 4-5) is a merged 2-bit code with no
	 * confirmed mapping from our GI source (see ieee80211_radiotap.h) --
	 * IEEE80211_RADIOTAP_UHR_HAVE_GI is deliberately left clear rather
	 * than guessing. RU/MRU allocation and sounding/non-OFDMA user-count
	 * fields have no source in wl_rxsts_t and are left unknown.
	 */
	wlc_eht_usig_ovfl_decode(rxsts->eht_usig_ovfl, &ovfl);

	rtuhr->known = HTOL32(IEEE80211_RADIOTAP_UHR_HAVE_SPATIAL_REUSE |
		IEEE80211_RADIOTAP_UHR_HAVE_NUMBER_LTF_SYM |
		IEEE80211_RADIOTAP_UHR_HAVE_LDPC_EXTRA_SYM_SEG |
		IEEE80211_RADIOTAP_UHR_HAVE_PRE_FEC_PADDING_FACTOR |
		IEEE80211_RADIOTAP_UHR_HAVE_PE_DISAMBIGUITY);

	rtuhr->data[0] = HTOL32(
		((uint32)ovfl.spatial_reuse << IEEE80211_RADIOTAP_UHR_SPATIAL_REUSE_SHIFT) |
		((uint32)ovfl.numltf << IEEE80211_RADIOTAP_UHR_NUM_LTF_SYM_SHIFT) |
		((uint32)ovfl.ldpc_extra << IEEE80211_RADIOTAP_UHR_LDPC_EXTRA_SYM_SHIFT) |
		((uint32)ovfl.pre_fec_factor << IEEE80211_RADIOTAP_UHR_PREFEC_PAD_FACTOR_SHIFT) |
		((uint32)ovfl.pe_disambiguity << IEEE80211_RADIOTAP_UHR_PE_DISAMBIGUITY_SHIFT));

	/* UHR user entry: user_known (4B) + user_info (4B), one user */
	rtuhr->user_known = HTOL32(IEEE80211_RADIOTAP_UHR_USER_HAVE_MCS |
		IEEE80211_RADIOTAP_UHR_USER_HAVE_NSS |
		IEEE80211_RADIOTAP_UHR_USER_HAVE_CODING);
	/* mcs */
	rtuhr->user_info = HTOL32(((uint32)rxsts->mcs << IEEE80211_RADIOTAP_UHR_USER_MCS_SHIFT) &
		IEEE80211_RADIOTAP_UHR_USER_MCS_MASK);
	/* nss */
	rtuhr->user_info |= HTOL32(((uint32)rxsts->nss << IEEE80211_RADIOTAP_UHR_USER_NSS_SHIFT) &
		IEEE80211_RADIOTAP_UHR_USER_NSS_MASK);
	/* coding */
	rtuhr->user_info |= HTOL32(((uint32)rxsts->coding <<
		IEEE80211_RADIOTAP_UHR_USER_CODING_SHIFT) &
		IEEE80211_RADIOTAP_UHR_USER_CODING_MASK);

	/* U-SIG TLV */
	rtuhr->usig_t = HTOL16(IEEE80211_RADIOTAP_TLV_U_SIG);
	rtuhr->usig_l = HTOL16(IEEE80211_RADIOTAP_USIG_TLV_LEN);

	/* U-SIG common, value/mask fields */
	rtuhr->common = HTOL32(rxsts->eht_usig_cmn);
	rtuhr->value = HTOL32(rxsts->eht_usig_val);
	rtuhr->mask = HTOL32(0xFFFFFFFF);

	return 0;
}
#endif /* BCM_RADIOTAP_WFA_DRAFT */
