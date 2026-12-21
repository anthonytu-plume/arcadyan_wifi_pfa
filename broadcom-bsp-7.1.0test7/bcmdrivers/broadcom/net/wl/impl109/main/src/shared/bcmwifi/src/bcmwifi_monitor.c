/*
 * Monitor Mode routines.
 * This header file housing the Monitor Mode routines implementation.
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
 * $Id: bcmwifi_monitor.c 865159 2025-12-09 00:21:39Z $
 */

#ifndef WL11N
#define WL11N
#endif
#ifndef WL11AC
#define WL11AC
#endif
#ifndef WL11AX
#define WL11AX
#endif
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmwifi_channels.h>
#include <monitor.h>
#include <bcmwifi_radiotap.h>
#include <bcmwifi_monitor.h>
#include <bcmwifi_rates.h>
#include <d11.h>
#include <hndd11.h>
#include <802.11ax.h>

/* channel bandwidth */
#define WLC_10_MHZ	10	/**< 10Mhz channel bandwidth */
#define WLC_20_MHZ	20	/**< 20Mhz channel bandwidth */
#define WLC_40_MHZ	40	/**< 40Mhz channel bandwidth */
#define WLC_80_MHZ	80	/**< 80Mhz channel bandwidth */
#define WLC_160_MHZ	160	/**< 160Mhz channel bandwidth */
#define WLC_320_MHZ	320	/**< 320Mhz channel bandwidth */

#define D11REV_GE(var, val)     ((var) >= (val))
#define D11REV_IS(var, val)     ((var) == (val))

#define D11MINORREV_IS(var, val)        \
	                                 ((var) == (val))
uint32
wlc_he_sig_a1_from_plcp(uint8 *plcp)
{
	/* plcp offset handle: plcp += D11_PHY_RXPLCP_OFF */
	uint32 plcp0 = 0;
	ASSERT(plcp);
	plcp0 = ((plcp[3] << 24) | (plcp[2] << 16) | (plcp[1] << 8) | plcp[0]);
	return (plcp0 & HE_SIGA_MASK);
}

uint32
wlc_he_sig_a2_from_plcp(uint8 *plcp)
{
	uint32 plcp1 = 0;
	ASSERT(plcp);
	plcp1 = ((plcp[6] << 24) | (plcp[5] << 16) | (plcp[4] << 8) | plcp[3]) >> 2;
	return (plcp1 & HE_SIGA2_MASK);
}

static uint8
wlc_vht_get_gid(uint8 *plcp)
{
	uint32 plcp0 = plcp[0] | (plcp[1] << 8);
	return (plcp0 & VHT_SIGA1_GID_MASK) >> VHT_SIGA1_GID_SHIFT;
}

static uint16
wlc_vht_get_aid(uint8 *plcp)
{
	uint32 plcp0 = plcp[0] | (plcp[1] << 8) | (plcp[2] << 16);
	return (plcp0 & VHT_SIGA1_PARTIAL_AID_MASK) >> VHT_SIGA1_PARTIAL_AID_SHIFT;
}

static bool
wlc_vht_get_txop_ps_not_allowed(uint8 *plcp)
{
	return !!(plcp[2] & (VHT_SIGA1_TXOP_PS_NOT_ALLOWED >> 16));
}

static bool
wlc_vht_get_sgi_nsym_da(uint8 *plcp)
{
	return !!(plcp[3] & VHT_SIGA2_GI_W_MOD10);
}

static bool
wlc_vht_get_ldpc_extra_symbol(uint8 *plcp)
{
	return !!(plcp[3] & VHT_SIGA2_LDPC_EXTRA_OFDM_SYM);
}

static bool
wlc_vht_get_beamformed(uint8 *plcp)
{
	return !!(plcp[4] & (VHT_SIGA2_BEAMFORM_ENABLE >> 8));
}

/* Convert htflags and mcs values to
* rate in units of 500kbps
*/
static uint16
wlc_ht_phy_get_rate(uint8 htflags, uint8 mcs)
{

	ratespec_t rspec = HT_RSPEC(mcs);

	if (htflags & WL_RXS_HTF_40)
		rspec |= WL_RSPEC_BW_40MHZ;

	if (htflags & WL_RXS_HTF_SGI)
		rspec |= WL_RSPEC_SGI;

	return RSPEC2KBPS(rspec)/500;
}

uint16
wl_rxsts_to_rtap(struct wl_rxsts* rxsts, void *payload, uint16 len, void *pout, int16 *offset)
{
	uint16 rtap_len = 0;
	struct dot11_header* mac_header;
	uint8* p = payload;
	void *radio_tap;
	ASSERT(p && rxsts);

	switch (rxsts->encoding) {
		case WL_RXS_ENCODING_EHT:
			rtap_len = sizeof(wl_radiotap_eht_t);
			break;
		case WL_RXS_ENCODING_HE:
			rtap_len = sizeof(wl_radiotap_he_t);
			break;
		case WL_RXS_ENCODING_VHT:
			rtap_len = sizeof(wl_radiotap_vht_t);
			break;
		case WL_RXS_ENCODING_HT:
			rtap_len = sizeof(wl_radiotap_ht_t);
			break;
		default:
			rtap_len = sizeof(wl_radiotap_legacy_t);
	}
#if defined(BCMDONGLEHOST)
	radio_tap = (void *)((uint8 *)pout - rtap_len);
#else
	radio_tap = pout;
	if (!(rxsts->nfrmtype & WL_RXS_NFRM_AMSDU_FIRST) &&
			!(rxsts->nfrmtype & WL_RXS_NFRM_AMSDU_SUB)) {
		memcpy((uint8*)pout + rtap_len, (uint8*)p, len);
	}
#endif /* BCMDONGLEHOST */
	mac_header = (struct dot11_header *)(p);
	len += rtap_len;

	switch (rxsts->encoding) {
		case WL_RXS_ENCODING_EHT:
			wl_radiotap_rx_eht(mac_header, rxsts, (wl_radiotap_eht_t *)radio_tap);
			break;
		case WL_RXS_ENCODING_HE:
			wl_radiotap_rx_he(mac_header, rxsts,
				(wl_radiotap_he_t *)radio_tap);
			break;
		case WL_RXS_ENCODING_VHT:
			wl_radiotap_rx_vht(mac_header, rxsts,
				(wl_radiotap_vht_t *)radio_tap);
			break;
		case WL_RXS_ENCODING_HT:
			wl_radiotap_rx_ht(mac_header, rxsts,
				(wl_radiotap_ht_t *)radio_tap);
			break;
		default:
			wl_radiotap_rx_legacy(mac_header, rxsts,
				(wl_radiotap_legacy_t *)radio_tap);
	}

	*offset = rtap_len;
	return len;
}

static void
wlc_usig_fill_rtap_fields(struct wl_rxsts *sts, uint8 *plcp)
{
	ASSERT(plcp);
	/* Version */
	sts->eht_usig_cmn |= WL_RXS_EHT_USIG_PHY_VER_KNOWN;
	sts->eht_usig_cmn |= EHT_PACK_RTAP_FROM_PLCP(plcp, SU, VER);
	/* BW */
	sts->eht_usig_cmn |= WL_RXS_EHT_USIG_BW_KNOWN;
	sts->eht_usig_cmn |= EHT_PACK_RTAP_FROM_PLCP(plcp, SU, BW);
	/* UL/DL */
	sts->eht_usig_cmn |= WL_RXS_EHT_USIG_UL_DL_KNOWN;
	sts->eht_usig_cmn |= EHT_PACK_RTAP_FROM_PLCP(plcp, SU, UL_DL);
	/* Bss color */
	sts->eht_usig_cmn |= WL_RXS_EHT_USIG_BSS_COLOR_KNOWN;
	sts->eht_usig_cmn |= EHT_PACK_RTAP_FROM_PLCP(plcp, SU, BSS_COLOR);
	/* TXOP */
	sts->eht_usig_cmn |= WL_RXS_EHT_USIG_TXOP_KNOWN;
	sts->eht_usig_cmn |= EHT_PACK_RTAP_FROM_PLCP(plcp, SU, TXOP);
	/* USIG Bit26:Bit45 */
	sts->eht_usig_val = EHT_EXTRACT_FROM_PLCP(plcp, SU, B26B45);
}

/* Convert RX hardware status to standard format and send to wl_monitor
 * assume p points to plcp header
 */
static uint16
wl_d11rx_to_rxsts(monitor_info_t* info, monitor_pkt_info_t* pkt_info,
	d11rxhdr_t  *rxhdr, void *pkt, uint16 len, void *pout, int16 *offset,
	wl_phyextract_t  *phy_extract)
{
	struct wl_rxsts sts;
	uint32 rx_tsf_l;
	ratespec_t rspec;
	uint16 chan_num;
	uint8 *plcp;
	uint8 *p = (uint8*)pkt;
	uint8 hwrxoff = 0;
	uint32 corerev = 0;
	int8 rssi = 0, noise = 0;
	struct dot11_header *h;
	uint16 subtype;
	uint16 type;

	ASSERT(p);
	ASSERT(info);
	BCM_REFERENCE(chan_num);

	corerev = info->corerev;

	hwrxoff = phy_extract->hwrxoff;
	rssi = phy_extract->rssi;
	noise = phy_extract->snr;

	plcp = (uint8*)p + hwrxoff;

	plcp += RXHDR_GET_PAD_LEN(rxhdr);

	rx_tsf_l = ((uint32)D11RXHDR_ACCESS_VAL(rxhdr, RxTsfTimeH) << 16u) |
		D11RXHDR_ACCESS_VAL(rxhdr, RxTSFTime);

	bzero((void *)&sts, sizeof(wl_rxsts_t));

	sts.mactime = rx_tsf_l;
	sts.signal = rssi;
	sts.noise = noise;
	sts.chanspec = D11RXHDR_ACCESS_VAL(rxhdr, RxChan);

	if (wf_chspec_malformed(sts.chanspec)) {
		return 0;
	}

	chan_num = CHSPEC_CHANNEL(sts.chanspec);
	rspec = phy_extract->rspec;

	h = (struct dot11_header *)(plcp + D11_PHY_RXPLCP_LEN(info->corerev));
	subtype = FC_SUBTYPE(ltoh16(h->fc));
	type = FC_TYPE(ltoh16(h->fc));

#ifdef BCM_PCAP
	if (((type == FC_TYPE_DATA) && (!RXHDR_GE129_PROMISC(rxhdr, info->corerev))) ||
		(pkt_info->flags & PCAP_PKTFLAG_TRUNC)) {
		sts.no_fcs = TRUE;
	}
#endif /* BCM_PCAP */

	if ((FC_KIND(type, subtype) == FC_QOS_DATA) || (FC_KIND(type, subtype) == FC_QOS_NULL)) {
		/* A-MPDU parsing */
#ifdef BCM_PCAP
		if (pkt_info->flags & PCAP_PKTFLAG_FMPDU_IN_AMPDU) {
			sts.nfrmtype |= WL_RXS_NFRM_AMPDU_FIRST;
			/* Save the rspec for later */
			info->ampdu_rspec = rspec;
			info->ampdu_counter++;
		} else if ((pkt_info->flags & PCAP_PKTFLAG_PROMISC) ||
			(pkt_info->flags & PCAP_PKTFLAG_RXCOPY)) {
			/* first ampdu is not distinguished */
			sts.nfrmtype |= WL_RXS_NFRM_SMPDU;
		} else {
			sts.nfrmtype |= WL_RXS_NFRM_AMPDU_SUB;
			/* Use the saved rspec */
			rspec = info->ampdu_rspec;
		}
		/* Store rspec and rssi of data frames */
		if (pkt_info->flags & PCAP_PKTFLAG_RXCOPY) {
			info->rssi_rxcopy = rssi;
			info->rspec_rxcopy = rspec;
		} else {
			info->rssi_promsc = rssi;
			info->rspec_promsc = rspec;
		}
#else
		if (RSPEC_ISHT(rspec)) {
			if (WLC_IS_MIMO_PLCP_AMPDU(plcp)) {
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_FIRST;
				/* Save the rspec for later */
				info->ampdu_rspec = rspec;
			} else if (!(plcp[0] | plcp[1] | plcp[2])) {
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_SUB;
				/* Use the saved rspec */
				rspec = info->ampdu_rspec;
			}
		}
		else if (RSPEC_ISVHT(rspec)) {
			if ((plcp[0] | plcp[1] | plcp[2]) &&
				!(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* First MPDU:
				 * PLCP header is valid, Phy RxStatus is not valid
				 */
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_FIRST;
				/* Save the rspec for later */
				info->ampdu_rspec = rspec;
				info->ampdu_counter++;
			} else if (!(plcp[0] | plcp[1] | plcp[2]) &&
				!(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* Sub MPDU:
				 * PLCP header is not valid, Phy RxStatus is not valid
				 */
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_SUB;
				/* Use the saved rspec */
				rspec = info->ampdu_rspec;
			} else if ((plcp[0] | plcp[1] | plcp[2]) &&
				(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* MPDU is not a part of A-MPDU:
				 * PLCP header is valid and Phy RxStatus is valid
				 */
				info->ampdu_counter++;
			} else {
				/* Last MPDU */
				rspec = info->ampdu_rspec;
			}
		} else if (RSPEC_ISEHT(rspec)) {
			if ((plcp[0] | plcp[1] | plcp[2]) &&
				!(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* First MPDU:
				 * PLCP header is valid, Phy RxStatus is not valid
				 */
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_FIRST;
				/* Save the rspec for later */
				info->ampdu_rspec = rspec;
				info->ampdu_counter++;
			} else if (!(plcp[0] | plcp[1] | plcp[2]) &&
				!(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* Sub MPDU:
				 * PLCP header is not valid, Phy RxStatus is not valid
				 */
				sts.nfrmtype |= WL_RXS_NFRM_AMPDU_SUB;
				/* Use the saved rspec */
				rspec = info->ampdu_rspec;
			} else if ((plcp[0] | plcp[1] | plcp[2]) &&
				(D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2) & RXS_PHYRXST_VALID)) {
				/* MPDU is not a part of A-MPDU:
				 * PLCP header is valid and Phy RxStatus is valid
				 */
				info->ampdu_rspec = rspec;
			} else {
				/* Last MPDU */
				rspec = info->ampdu_rspec;
			}
		}
#endif /* BCM_PCAP */
		sts.ampdu_counter = info->ampdu_counter;
	}
	/* A-MSDU parsing */
	if (D11RXHDR_ACCESS_VAL(rxhdr, RxStatus2)  & RXS_AMSDU_MASK) {
		/* it's chained buffer, break it if necessary */
		sts.nfrmtype |= WL_RXS_NFRM_AMSDU_FIRST | WL_RXS_NFRM_AMSDU_SUB;
	}

#ifndef BCMDONGLEHOST
	if (PRXS_PHY_DYNBWINNONHT(corerev, rxhdr))
		sts.vhtflags |= WL_RXS_VHTF_DYN_BW_NONHT;
	else
		sts.vhtflags &= ~WL_RXS_VHTF_DYN_BW_NONHT;
#endif /* !BCMDONGLEHOST */

	switch (RSPEC_BW(rspec)) {
	default: /* fallthrough */
	case WL_RSPEC_BW_20MHZ:
		sts.bw_nonht = WLC_20_MHZ;
		break;
	case WL_RSPEC_BW_40MHZ:
		sts.bw_nonht = WLC_40_MHZ;
		break;
	case WL_RSPEC_BW_80MHZ:
		sts.bw_nonht = WLC_80_MHZ;
		break;
	case WL_RSPEC_BW_160MHZ:
		sts.bw_nonht = WLC_160_MHZ;
		break;
	case WL_RSPEC_BW_320MHZ:
		sts.bw_nonht = WLC_320_MHZ;
		break;
	}

	/* prepare rate/modulation info */
	if (RSPEC_GE_VHT(rspec)) {
		sts.nss = RSPEC_GE_VHT_NSS(rspec);
		sts.mcs = RSPEC_GE_VHT_MCS(rspec);
	}

	if (RSPEC_ISVHT(rspec)) {
		uint32 bw = RSPEC_BW(rspec);

		if (CHSPEC_IS80(sts.chanspec)) {
			if (bw == WL_RSPEC_BW_20MHZ) {
				switch (CHSPEC_CTL_SB(sts.chanspec)) {
					default:
					case WL_CHANSPEC_CTL_SB_LL:
						sts.bw = WL_RXS_VHT_BW_20LL;
						break;
					case WL_CHANSPEC_CTL_SB_LU:
						sts.bw = WL_RXS_VHT_BW_20LU;
						break;
					case WL_CHANSPEC_CTL_SB_UL:
						sts.bw = WL_RXS_VHT_BW_20UL;
						break;
					case WL_CHANSPEC_CTL_SB_UU:
						sts.bw = WL_RXS_VHT_BW_20UU;
						break;
				}
			} else if (bw == WL_RSPEC_BW_40MHZ) {
				switch (CHSPEC_CTL_SB(sts.chanspec)) {
					default:
					case WL_CHANSPEC_CTL_SB_L:
						sts.bw = WL_RXS_VHT_BW_40L;
						break;
					case WL_CHANSPEC_CTL_SB_U:
						sts.bw = WL_RXS_VHT_BW_40U;
						break;
				}
			} else {
				sts.bw = WL_RXS_VHT_BW_80;
			}
		} else if (CHSPEC_IS40(sts.chanspec)) {
			if (bw == WL_RSPEC_BW_20MHZ) {
				switch (CHSPEC_CTL_SB(sts.chanspec)) {
					default:
					case WL_CHANSPEC_CTL_SB_L:
						sts.bw = WL_RXS_VHT_BW_20L;
						break;
					case WL_CHANSPEC_CTL_SB_U:
						sts.bw = WL_RXS_VHT_BW_20U;
						break;
				}
			} else if (bw == WL_RSPEC_BW_40MHZ) {
				sts.bw = WL_RXS_VHT_BW_40;
			}
		} else {
			sts.bw = WL_RXS_VHT_BW_20;
		}

		if (RSPEC_ISSTBC(rspec))
			sts.vhtflags |= WL_RXS_VHTF_STBC;
		if (wlc_vht_get_txop_ps_not_allowed(plcp))
			sts.vhtflags |= WL_RXS_VHTF_TXOP_PS;
		if (RSPEC_ISSGI(rspec)) {
			sts.vhtflags |= WL_RXS_VHTF_SGI;
			if (wlc_vht_get_sgi_nsym_da(plcp))
				sts.vhtflags |= WL_RXS_VHTF_SGI_NSYM_DA;
		}
		if (RSPEC_ISLDPC(rspec)) {
			sts.coding = WL_RXS_VHTF_CODING_LDCP;
			if (wlc_vht_get_ldpc_extra_symbol(plcp))
				sts.vhtflags |= WL_RXS_VHTF_LDPC_EXTRA;
		}
		if (wlc_vht_get_beamformed(plcp))
			sts.vhtflags |= WL_RXS_VHTF_BF;

		sts.gid = wlc_vht_get_gid(plcp);
		sts.aid = wlc_vht_get_aid(plcp);
		sts.datarate = RSPEC2KBPS(rspec)/500;
	} else if (RSPEC_ISHT(rspec)) {
		/* prepare HT rate/modulation info */
		sts.mcs = RSPEC_HT_MCS(rspec);

		if (CHSPEC_IS40(sts.chanspec) || CHSPEC_IS80(sts.chanspec)) {
			uint32 bw = RSPEC_BW(rspec);

			if (bw == WL_RSPEC_BW_20MHZ) {
				if (CHSPEC_CTL_SB(sts.chanspec) == WL_CHANSPEC_CTL_SB_L) {
					sts.htflags = WL_RXS_HTF_20L;
				} else {
					sts.htflags = WL_RXS_HTF_20U;
				}
			} else if (bw == WL_RSPEC_BW_40MHZ) {
				sts.htflags = WL_RXS_HTF_40;
			}
		}

		if (RSPEC_ISSGI(rspec))
			sts.htflags |= WL_RXS_HTF_SGI;
		if (RSPEC_ISLDPC(rspec))
			sts.htflags |= WL_RXS_HTF_LDPC;
		if (RSPEC_ISSTBC(rspec))
			sts.htflags |= (1 << WL_RXS_HTF_STBC_SHIFT);

		sts.datarate = wlc_ht_phy_get_rate(sts.htflags, sts.mcs);
	} else if (RSPEC_ISHE(rspec)) {
		sts.sig_a1 = wlc_he_sig_a1_from_plcp(plcp + D11_PHY_RXPLCP_OFF);
		sts.sig_a2 = wlc_he_sig_a2_from_plcp(plcp + D11_PHY_RXPLCP_OFF);
	} else if (RSPEC_ISEHT(rspec)) {
		sts.coding = (rspec & WL_RSPEC_LDPC);
		/* TODO: sts.txbf, sts.ff_type are not available */
		wlc_usig_fill_rtap_fields(&sts, plcp);
	} else {
		/* round non-HT data rate to nearest 500bkps unit */
		sts.datarate = RSPEC2KBPS(rspec)/500;
	}

	sts.pktlength = D11RXHDR_ACCESS_VAL(rxhdr, RxFrameSize)
		- D11_PHY_RXPLCP_LEN(info->corerev);

	if (RSPEC_ISCCK(rspec)) {
		sts.encoding = WL_RXS_ENCODING_DSSS_CCK;
		sts.preamble = phy_extract->preamble;
	} else if (RSPEC_ISOFDM(rspec)) {
		sts.encoding = WL_RXS_ENCODING_OFDM;
		sts.preamble = WL_RXS_PREAMBLE_SHORT;
	} else if (RSPEC_ISEHT(rspec)) {
		sts.encoding = WL_RXS_ENCODING_EHT;
	} else if (RSPEC_ISHE(rspec)) {
		sts.encoding = WL_RXS_ENCODING_HE;
	} else {	/* MCS rate */
		sts.encoding = WL_RXS_ENCODING_HT;
		if (RSPEC_ISVHT(rspec)) {
			sts.encoding = WL_RXS_ENCODING_VHT;
		}
		sts.preamble = phy_extract->preamble ?
			WL_RXS_PREAMBLE_HT_GF : WL_RXS_PREAMBLE_HT_MM;
	}

	/* translate error code */
	if (D11RXHDR_ACCESS_VAL(rxhdr, RxStatus1) & RXS_DECERR)
		sts.pkterror |= WL_RXS_DECRYPT_ERR;
	if (D11RXHDR_ACCESS_VAL(rxhdr, RxStatus1) & RXS_FCSERR)
		sts.pkterror |= WL_RXS_CRC_ERROR;

	p += RXHDR_GET_PAD_LEN(rxhdr);
	len -= RXHDR_GET_PAD_LEN(rxhdr);

	p += (hwrxoff + D11_PHY_RXPLCP_LEN(info->corerev));
	len -= (hwrxoff + D11_PHY_RXPLCP_LEN(info->corerev));

	wl_rxsts_to_rtap(&sts, p, len, pout, offset);
	*offset -= info->headroom;

	return len;
}

static uint16
wl_monitor_amsdu(monitor_info_t* info, monitor_pkt_info_t* pkt_info, d11rxhdr_t *rxhdr,
		void *pkt, uint16 len, void *pout, int16* offset, uint16 *pkt_type, uint8 dma_flags,
		wl_phyextract_t  *phy_extract)
{
	uint8 *p = pkt;
	uint8 hwrxoff;
	uint16  aggtype = 0;

	hwrxoff = phy_extract->hwrxoff;

	aggtype = RXHDR_GET_AGG_TYPE(rxhdr);

	switch (aggtype) {
	case RXS_AMSDU_FIRST:
	case RXS_AMSDU_N_ONE:
		/* Flush any previously collected */
		if (info->amsdu_len) {
			info->amsdu_len = 0;
			info->amsdu_pkt = NULL;
			*pkt_type = MON_PKT_AMSDU_ERROR;
			return 0;
		}

		/* Save the new starting AMSDU subframe */
		info->amsdu_len = len;
		info->amsdu_pkt = pkt;
		info->headroom =  D11_PHY_RXPLCP_LEN(info->corerev) + hwrxoff;
		info->headroom  += RXHDR_GET_PAD_LEN(rxhdr);
		*pkt_type = MON_PKT_AMSDU_FIRST;
		if (aggtype == RXS_AMSDU_N_ONE) {
			/* all-in-one AMSDU subframe */
			wl_d11rx_to_rxsts(info, pkt_info, rxhdr, p,
					len, (void *)((uint8 *)pout + info->headroom), offset,
					phy_extract);

			*pkt_type = MON_PKT_AMSDU_N_ONE;
			info->amsdu_len = 0;
			info->amsdu_pkt = NULL;
		}
		break;

	case RXS_AMSDU_INTERMEDIATE:
	case RXS_AMSDU_LAST:
	default:
		/* Check for previously collected */
		if (info->amsdu_len) {
			/* Append next AMSDU subframe */
			p += hwrxoff;
			len -= hwrxoff;
			p += RXHDR_GET_PAD_LEN(rxhdr);
			len -= RXHDR_GET_PAD_LEN(rxhdr);
			memcpy(info->amsdu_pkt + info->amsdu_len, p, len);
			info->amsdu_len += len;

			*pkt_type = MON_PKT_AMSDU_INTERMEDIATE;
#ifndef BCM_PCAP /* PCAP can handle more AMSDUs */
			/* current code can handle 2 only msdu's per amsdu
			 *  one we want to support multiple msdu's
			 *  we need to remove next line and allocate bigger buffers
			 */
			aggtype = RXS_AMSDU_LAST;
#else
			if (!info->pcap) {
				aggtype = RXS_AMSDU_LAST;
			}
#endif
			/* complete AMSDU frame */
			if (aggtype == RXS_AMSDU_LAST) {
				*pkt_type = MON_PKT_AMSDU_LAST;
				wl_d11rx_to_rxsts(info, pkt_info, rxhdr, info->amsdu_pkt,
					info->amsdu_len, info->amsdu_pkt + info->headroom, offset,
					phy_extract);
				info->amsdu_len = 0;
				info->amsdu_pkt = NULL;
				info->headroom = 0;
			}
		} else {
			info->amsdu_len = 0;
			info->amsdu_pkt = NULL;
			info->headroom = 0;
			*pkt_type = MON_PKT_AMSDU_ERROR;
			return 0;
		}
		break;
	}

	return len;
}

uint16 bcmwifi_monitor_create(monitor_info_t** info)
{
	*info = MALLOC(NULL, sizeof(struct monitor_info));

	if (!(*info))
		return FALSE;

	(*info)->amsdu_len = 0;

	return TRUE;
}

void
bcmwifi_monitor_delete(monitor_info_t* info)
{
	if (info)
		MFREE(NULL, info, sizeof(struct monitor_info));
}

uint16
bcmwifi_monitor(monitor_info_t* info, monitor_pkt_info_t* pkt_info,
	void *pkt, uint16 len, void *pout, int16* offset,
	uint16 *pkt_type, uint8 dma_flags, void  *phyextract, d11rxhdr_t *rxhdr)
{
	uint16 hwrxoff;
	wl_phyextract_t *phy_extract = (wl_phyextract_t *)phyextract;

	if (dma_flags != 0)
		dma_flags = D11RXHDR_ACCESS_VAL(rxhdr, dma_flags);

	if (RXHDR_GET_AMSDU(rxhdr)) {
		return wl_monitor_amsdu(info, pkt_info, rxhdr, pkt,
				len, pout, offset, pkt_type, dma_flags, phyextract);
	} else {
		if (info->amsdu_len) {
			info->amsdu_len = 0;
			info->amsdu_pkt = NULL;
			*pkt_type = MON_PKT_AMSDU_ERROR;
			return 0;
		}
		hwrxoff = phy_extract->hwrxoff;
		*pkt_type = MON_PKT_NON_AMSDU;
		pout = (uint8 *)pout + hwrxoff + D11_PHY_RXPLCP_LEN(info->corerev);
		info->headroom = D11_PHY_RXPLCP_LEN(info->corerev) + hwrxoff;
		pout = (uint8 *)pout + RXHDR_GET_PAD_LEN(rxhdr);
		info->headroom += RXHDR_GET_PAD_LEN(rxhdr);
		wl_d11rx_to_rxsts(info, pkt_info, rxhdr, pkt, len, pout, offset, phyextract);
		info->headroom = 0;
		return len;
	}
}

/*
 * This function handles the aggregation of multi-buffer PCAP pactets (e.g., rx promisc encrypted
 * AMSDUs can be very large and span multiple rx buffers
 *
 * For simplicity, the RXS_AMSDU_xxxx state flags are overloaded for this process.
 */
int
pcap_handle_multi_rx_promisc(monitor_info_t *info, uint8 type, void *pcap_pkt,
		wl_phyextract_t *phy_extract, d11rxhdr_t *rxhdr, int16 *offset, uint16 len)
{
	uint8 *p = pcap_pkt;
	monitor_pkt_info_t pkt_info;

	bzero(&pkt_info, sizeof(pkt_info));

	switch (type) {
	/* First of multi-buffer reaggregation */
	case RXS_AMSDU_FIRST:
		info->amsdu_len = len;
		info->amsdu_pkt = p;
		info->headroom  = D11_PHY_RXPLCP_LEN(info->corerev) + phy_extract->hwrxoff;
		info->headroom  += RXHDR_GET_PAD_LEN(rxhdr);
		info->phyextract = *phy_extract; /* valid for first buffer only */
		break;

	/* Middle of multi-buffer reaggregation */
	case RXS_AMSDU_INTERMEDIATE:
	/* Last of multi-buffer reaggregation */
	case RXS_AMSDU_LAST: /* intentional fall-through */
		/* Check for previously collected buffers */
		if (info->amsdu_len) {
			/* Append next buffer in the multi-buffer frame */
			memcpy(info->amsdu_pkt + info->amsdu_len, p, len);
			info->amsdu_len += len;

			/* If this is the last buffer in the multi-buffer aggregation, complete the
			 * aggregation and prepend a radiotap header
			 */
			if (type == RXS_AMSDU_LAST) {
#ifdef BCM_PCAP
				/* Set pkt flag to promisc rx */
				pkt_info.flags = PCAP_PKTFLAG_PROMISC;
#endif /* BCM_PCAP */
				wl_d11rx_to_rxsts(info, &pkt_info, rxhdr,
						info->amsdu_pkt, info->amsdu_len,
						info->amsdu_pkt + info->headroom, offset,
						&info->phyextract);
				info->amsdu_len = 0;
				info->amsdu_pkt = NULL;
				info->headroom = 0;
			}
		} else {
			/* At this point info->amsdu_len should not be 0! */
			info->amsdu_len = 0;
			info->amsdu_pkt = NULL;
			info->headroom = 0;
			return 0;
		}
		break;
	default:
		/* Don't expect this to ever happen */
		return 0;
		break;
	}

	return len;
}
