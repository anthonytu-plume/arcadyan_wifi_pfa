/*
 * Broadcom 802.11 Networking Device Driver
 *
 * Functionality relating to calculating the airtime
 * of frames, frame components, and frame exchanges.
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
 * $Id: wlc_txtime.c 879349 2026-09-21 08:19:32Z $
 */
/**
 * @file
 * @brief TX airtime calculation
 * Functionality relating to calculating the airtime
 * of frames, frame components, and frame exchanges.
 */

#include <wlc_cfg.h>
#include "typedefs.h"
#include "osl.h"
#include "wlc_txtime.h"
#include "wlc_rate.h"
#include "802.11.h"
#include "802.11ax.h"
#include <bcmwifi_rates.h>
#include <wl_dbg.h>

static uint wlc_txtime_vht_Nes(uint mcs, uint nss, enum wl_rspec_bw_e bw);
static uint wlc_txtime_ht_Nes(uint mcs, enum wl_rspec_bw_e bw);
static uint wlc_vht_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, int sgi, int stbc, int ldpc,
	int sig_ext, uint phy_len);
static uint wlc_ht_txtime(uint mcs, enum wl_rspec_bw_e bw, int sgi, int stbc, int ldpc,
	int mixed_mode, int sig_ext, uint phy_len);
static uint wlc_txtime_legacy(uint mac_rate, int short_preamble, int sig_ext, uint psdu_len);
static uint wlc_txtime_ht_vht_mcs_Ndbps(uint mcs, uint nss, enum wl_rspec_bw_e bw);
static uint wlc_he_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, enum wl_rspec_he_gi_e gi,
	int stbc, int ldpc, uint phy_len, bool dcm);
static uint wlc_eht_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, uint gi, int ldpc,
	uint phy_len);

/**
 * @return    txtime in [us] units.
 *
 *
 */
uint
wlc_txtime(ratespec_t rspec, bool band2g, int short_preamble, uint psdu_len)
{
	/* TODO:WL11BN Called by wlc_test.c only */
	uint txtime_us = 0;

	if (RSPEC_GE_VHT(rspec)) {
		uint mcs, nss;
		int stbc, ldpc;
		enum wl_rspec_bw_e bw;

		mcs = (uint8)RSPEC_GE_VHT_MCS(rspec);
		nss = RSPEC_GE_VHT_NSS(rspec);
		bw = RSPEC_BW(rspec);
		stbc = RSPEC_ISSTBC(rspec);
		ldpc = RSPEC_ISLDPC(rspec);

		if (RSPEC_ISEHT(rspec)) {
			enum wl_rspec_eht_gi_e gi;

			gi = RSPEC_EHT_LTF_GI(rspec);

			if ((mcs <= WLC_MAX_EHT_MCS) &&
			    (nss >= WLC_MIN_NSS && nss <= WLC_MAX_EHT_NSS) &&
				(bw == WL_RSPEC_BW_20MHZ ||
				bw == WL_RSPEC_BW_40MHZ ||
				bw == WL_RSPEC_BW_80MHZ ||
				bw == WL_RSPEC_BW_160MHZ ||
				bw == WL_RSPEC_BW_320MHZ)) {
				txtime_us = wlc_eht_txtime(mcs, nss, bw, gi, ldpc, psdu_len);
			} else {
				WL_ERROR(("Unsupported EHT mcs %d or nss %d or bw %d; can't calc "
					"txtime\n", mcs, nss, bw));
			}
		} else if (RSPEC_ISHE(rspec)) {
			enum wl_rspec_he_gi_e gi;
			bool dcm;

			gi = RSPEC_HE_LTF_GI(rspec);
			dcm = (rspec & WL_RSPEC_HE_DCM) != 0;

			if ((mcs <= WLC_MAX_HE_MCS) &&
				(nss >= WLC_MIN_NSS && nss <= WLC_MAX_HE_NSS) &&
				(bw == WL_RSPEC_BW_20MHZ ||
				bw == WL_RSPEC_BW_40MHZ ||
				bw == WL_RSPEC_BW_80MHZ ||
				bw == WL_RSPEC_BW_160MHZ)) {
				txtime_us = wlc_he_txtime(mcs, nss, bw, gi, stbc, ldpc, psdu_len,
				                          dcm);
			} else {
				WL_ERROR(("Unsupported HE mcs %d or nss %d or bw %d; can't calc "
				          "txtime\n", mcs, nss, bw));
			}
		} else if (RSPEC_ISVHT(rspec)) {
			int sgi;

			sgi = RSPEC_ISSGI(rspec);

			if ((mcs <= WLC_MAX_VHT_MCS) &&
			    (nss > WLC_MIN_NSS && nss <= WLC_MAX_VHT_NSS) &&
			    (bw == WL_RSPEC_BW_20MHZ ||
			     bw == WL_RSPEC_BW_40MHZ ||
			     bw == WL_RSPEC_BW_80MHZ ||
			     bw == WL_RSPEC_BW_160MHZ)) {
				txtime_us = wlc_vht_txtime(mcs, nss, bw, sgi, stbc, ldpc, band2g,
				                           psdu_len);
			} else {
				WL_ERROR(("Unsupported vht mcs %d or nss %d or bw %d; can't calc "
				          "txtime\n", mcs, nss, bw));
			}
		}
	} else if (RSPEC_ISHT(rspec)) {
		uint mcs;
		enum wl_rspec_bw_e bw;
		int sgi, stbc, ldpc, mm;

		mcs = RSPEC_HT_MCS(rspec);
		bw = RSPEC_BW(rspec);
		sgi = RSPEC_ISSGI(rspec);
		stbc = RSPEC_ISSTBC(rspec);
		ldpc = RSPEC_ISLDPC(rspec);
		mm = !short_preamble;

		if (((mcs <= 32)) &&
		    (bw == WL_RSPEC_BW_20MHZ || bw == WL_RSPEC_BW_40MHZ)) {
			txtime_us = wlc_ht_txtime(mcs, bw, sgi, stbc, ldpc, mm, band2g, psdu_len);
		} else {
			WL_ERROR(("Unsupported ht mcs %d or bw %d; cannot calculate tx time\n",
				mcs, bw));
		}

	} else if (RSPEC_ISLEGACY(rspec)) {
		uint mac_rate = RSPEC_IS_LEGACY2RATE(rspec); /* 500Kbps units, mac_rate= Mbps * 2 */

		txtime_us = wlc_txtime_legacy(mac_rate, short_preamble, band2g, psdu_len);

	} else {
		WL_ERROR(("Unsupported rate/mcs; cannot calculate tx time\n"));
	}

	return txtime_us;
}

/* Nes - Number of BCC Encoding streams
 * VHT MCS parameters,
 * MCS 0-9 sec 21.5 (802.11-2016) Parameters for VHT-MCS
 * MCS 10-11 BRCM proprietary rates
 *
 * VHT
 * 20MHz
 *   MCS: 0  1  2  3  4  5  6  7  8  9 10 11
 * ------------------------------------------
 * Nss=1: 1  1  1  1  1  1  1  1  1  X  1  1
 * Nss=2: 1  1  1  1  1  1  1  1  1  X  1  1
 * Nss=3: 1  1  1  1  1  1  1  1  1  1  1  1
 * Nss=4: 1  1  1  1  1  1  1  1  1  X  1  1
 *
 * 40MHz
 *   MCS: 0  1  2  3  4  5  6  7  8  9  10 11
 * ------------------------------------------
 * Nss=1: 1  1  1  1  1  1  1  1  1  1  1  1
 * Nss=2: 1  1  1  1  1  1  1  1  1  1  1  1
 * Nss=3: 1  1  1  1  1  1  1  1  1  1  2  2
 * Nss=4: 1  1  1  1  1  1  1  1  2  2  2  2
 *
 * 80MHz
 *   MCS: 0  1  2  3  4  5  6  7  8  9  10 11
 * ------------------------------------------
 * Nss=1: 1  1  1  1  1  1  1  1  1  1  1  1
 * Nss=2: 1  1  1  1  1  1  1  2  2  2  2  2
 * Nss=3: 1  1  1  1  1  2  X  2  2  3  3  3
 * Nss=4: 1  1  1  1  2  2  2  3  3  3  4  4
 *
 * 160MHz and 80+80MHz
 *   MCS: 0  1  2  3  4  5  6  7  8  9  10 11
 * ------------------------------------------
 * Nss=1: 1  1  1  1  1  1  1  2  2  2  2  2
 * Nss=2: 1  1  1  1  2  2  2  3  3  3  4  4
 * Nss=3: 1  1  1  2  2  3  3  4  4  X  5  6
 * Nss=4: 1  1  2  2  3  4  4  6  6  6  8  8
 */

/* Nes table indexed Nss
 * Each word is 3 bits per MCS, Low bits for Low MCS
 * Literals are in octal
 */

static const uint32 Nes_table_40MHz[] = {
	                         /* 40MHz */
	                         /*   MCS: 0  1  2  3  4  5  6  7  8  9 */
	                         /* ----------------------------------- */
	/* OCTAL */ 01111111111, /* Nss=1: 1  1  1  1  1  1  1  1  1  1 */
	/* OCTAL */ 01111111111, /* Nss=2: 1  1  1  1  1  1  1  1  1  1 */
	/* OCTAL */ 01111111111, /* Nss=3: 1  1  1  1  1  1  1  1  1  1 */
	/* OCTAL */ 02211111111  /* Nss=4: 1  1  1  1  1  1  1  1  2  2 */
};

static const uint32 Nes_table_80MHz[] = {
	                         /* 80MHz */
	                         /*   MCS: 0  1  2  3  4  5  6  7  8  9 */
	                         /* ----------------------------------- */
	/* OCTAL */ 01111111111, /* Nss=1: 1  1  1  1  1  1  1  1  1  1 */
	/* OCTAL */ 02221111111, /* Nss=2: 1  1  1  1  1  1  1  2  2  2 */
	/* OCTAL */ 03222211111, /* Nss=3: 1  1  1  1  1  2  2  2  2  3 */
	/* OCTAL */ 03332221111  /* Nss=4: 1  1  1  1  2  2  2  3  3  3 */
};

static const uint32 Nes_table_160MHz[] = {
	                         /* 160MHz and 80+80MHz */
	                         /*   MCS: 0  1  2  3  4  5  6  7  8  9 */
	                         /* ----------------------------------- */
	/* OCTAL */ 02221111111, /* Nss=1: 1  1  1  1  1  1  1  2  2  2 */
	/* OCTAL */ 03332221111, /* Nss=2: 1  1  1  1  2  2  2  3  3  3 */
	/* OCTAL */ 04443322111, /* Nss=3: 1  1  1  2  2  3  3  4  4  X */
	/* OCTAL */ 06664432211  /* Nss=4: 1  1  2  2  3  4  4  6  6  6 */
};

#define N_ES_EXTRACT(val, mcs) (((val) >> (3*(mcs))) & 0x7)

/* Additional table for proprietary VHT MCS10 and VHT MCS11 */
/* Lower index is MCS 10 */
static const uint8 Nes_table_vhtPropRates[4][4][2] = {
	/* 20MHz */
	{
		/* 1SS */ { 1, 1 },
		/* 2SS */ { 1, 1 },
		/* 3SS */ { 1, 1 },
		/* 4SS */ { 1, 1 }
	},
	/* 40MHz */
	{
		/* 1SS */ { 1, 1 },
		/* 2SS */ { 1, 1 },
		/* 3SS */ { 2, 2 },
		/* 4SS */ { 2, 2 }
	},
	/* 80MHz */
	{
		/* 1SS */ { 1, 1 },
		/* 2SS */ { 2, 2 },
		/* 3SS */ { 3, 3 },
		/* 4SS */ { 4, 4 }
	},
	/* 160MHz or 80MHz+80MHz */
	{
		/* 1SS */ { 2, 2 },
		/* 2SS */ { 4, 4 },
		/* 3SS */ { 5, 6 },
		/* 4SS */ { 8, 8 }
	}
};

/* This function returns the number of encoded streams for VHT MCS 10 and MCS 11 */
static uint wlc_txtime_vht_Nes_prop(uint mcs, uint nss, enum wl_rspec_bw_e bw)
{
	int bwidx = ((bw >> WL_RSPEC_BW_SHIFT) - 1);

	ASSERT((mcs == 10) || (mcs == 11));
	ASSERT((bwidx >= 0) && (bwidx <= 3));
	ASSERT((nss >= 1) && (nss <= 4));

	return (uint)Nes_table_vhtPropRates[bwidx][nss - 1][mcs - 10];
}

static uint
wlc_txtime_vht_Nes(uint mcs, uint nss, enum wl_rspec_bw_e bw)
{
	uint Nes;

	if (mcs > 9) {
		return wlc_txtime_vht_Nes_prop(mcs, nss, bw);
	}

	if (bw == WL_RSPEC_BW_80MHZ) {
		uint32 val;
		val = Nes_table_80MHz[nss - 1];
		Nes = N_ES_EXTRACT(val, mcs);
	} else if (bw == WL_RSPEC_BW_40MHZ) {
		uint32 val;
		val = Nes_table_40MHz[nss - 1];
		Nes = N_ES_EXTRACT(val, mcs);
	} else if (bw == WL_RSPEC_BW_160MHZ) {
		uint32 val;
		val = Nes_table_160MHz[nss - 1];
		Nes = N_ES_EXTRACT(val, mcs);
	} else {
		ASSERT(bw == WL_RSPEC_BW_20MHZ);
		Nes = 1;
	}

	return Nes;
}

/* Nes - Number of BCC Encoding streams
 * HT MCS parameters, HT sec 20.6
 *
 * HT
 * 20MHz
 * MCS 0 - 23 are all Nes = 1
 *
 * 40MHz
 *   MCS: 0  1  2  3  4  5  6  7
 * -----------------------------
 * Nss=1: 1  1  1  1  1  1  1  1
 *
 *   MCS: 8  9 10 11 12 13 14 15
 * -----------------------------
 * Nss=2: 1  1  1  1  1  1  1  1
 *
 *   MCS:16 17 18 19 20 21 22 23
 * -----------------------------
 * Nss=3: 1  1  1  1  1  2  2  2
 *
 *   MCS:24 25 26 27 28 29 30 31
 * -----------------------------
 * Nss=4: 1  1  1  1  2  2  2  2
 */
static uint
wlc_txtime_ht_Nes(uint mcs, enum wl_rspec_bw_e bw)
{
	uint Nes;

	if (bw == WL_RSPEC_BW_40MHZ) {
		if ((mcs >= 21 && mcs < 24) ||
		    (mcs >= 28 && mcs < 32)) {
			Nes = 2;
		} else {
			Nes = 1;
		}
	} else {
		ASSERT(bw == WL_RSPEC_BW_20MHZ);
		Nes = 1;
	}

	return Nes;
}

/** @return     txtime in [us] */
static uint
wlc_eht_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, uint gi, int ldpc, uint phy_len)
{
	uint txtime;
	uint Nsym;
	uint Nes;	/* (Nes) number of encoding schemes */
	uint Ndbps;
	uint Nehtltf;
	const uint fixed_time = EHT_T_LEG_PREAMBLE + EHT_T_RL_SIG + EHT_T_USIG + EHT_T_STF;
	uint t_ehtltf, Tsym;
	uint eht_sig_time;
	/* TODO:WL11BN */

	/* Assume eht_sig_time value as per mcs 0 */
	eht_sig_time = EHT_T_EHT_SIG * 2u;

	if (ldpc) {
		Nes = 0u;
	} else {
		/* BCC */
		Nes = 1u;
	}
	Ndbps = wf_eht_mcs_to_Ndbps(mcs, nss, bw);

	Nsym = CEIL(((8u * phy_len) + EHT_N_SERVICE + (EHT_N_TAIL * Nes)), Ndbps);
	/* calculate N_EHTLTF from Nsts and Nsts = Nss because STBC is not used in EHT */
	if (nss < 3u) {
		Nehtltf = nss; /* N_EHTLTF = Nsts = Nss, when Nss = 1,2 */
	} else {
		/* For Nsts >= 3, the LTF count matches a
		 * shifted mask operation. N_EHTLTF = (Nsts + 1) & ~1;
		 *
		 * Nss is always <= 16 by the spec so it will alway fit in a byte. Using the mask
		 * 0xFE instead of 0xFFFFFFFE or ~1 so that the object code can load a smaller
		 * literal. Could also consider a shift right and left for the same effect:
		 * x = (x >> 1)
		 * x = (x << 1)
		 * in case a process can do that faster than load a literal and mask.
		 */
		Nehtltf = (nss + 1u) & 0xFE;
	}

	/* Get EHT-LTF time (in multiples of 10 usec) */
	if (EHT_IS_2X_LTF(gi)) {
		t_ehtltf = EHT_T_LTF_2X;
	} else {
		/* EHT_IS_4X_LTF(gi) */
		t_ehtltf = EHT_T_LTF_4X;
	}

	/**
	 * Tsym1 (OFDM symbol duration with base GI) = symbol time 13.6 usec
	 * Tsym2 (OFDM symbol duration with double GI) = symbol time 14.4 usec
	 * Tsym4 (OFDM symbol duration with quad GI) = symbol time 16 usec
	 */
	if (EHT_IS_GI_0_8us(gi)) {
		Tsym = EHT_T_SYM1;
	} else if (EHT_IS_GI_1_6us(gi)) {
		Tsym = EHT_T_SYM2;
	} else {
		Tsym = EHT_T_SYM4;
	}

	/* Calculating total EHT LTF time (in multiples of 10 usec) */
	txtime = Nehtltf * t_ehtltf;

	/* Compute total Symbol time (also in multiples of 10 usec) :
	 * tot_time = Number of symbols * Individual OFDM Symbol time
	 */
	txtime += (Tsym * Nsym);

	/* Add fixed portion (fixed time and sig time) computed above to total
	 * Symbol time.
	 * Note: txtime is a multiple of 10 usec, convert fixed portion also a
	 * multiple of 10 usec before adding
	 */
	txtime += ((fixed_time + eht_sig_time) * 10u);

	/* Divide txtime (in multiples of 10 usec) by 10 */
	txtime = CEIL(txtime, 10u);

	/* Add worst case Packet Extension of 20 usec */
	txtime += 20u;

	return txtime;
}

/** @return     txtime in [us] */
static uint
wlc_he_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, enum wl_rspec_he_gi_e gi, int stbc,
		int ldpc, uint phy_len, bool dcm)
{
	uint txtime;
	uint Nsym;
	uint Nes;
	uint Ndbps;
	uint Nheltf;
	const uint fixed_time = HE_T_LEG_PREAMBLE +
		HE_T_RL_SIG + HE_T_SIGA + HE_T_STF;
	uint t_heltf, Tsym;

	/* (Nes) number of BCC encoding schemes
	 *
	 * Note: for HE it's always 1 (802.11ax sec 28.3.11.5.4)
	 */
	Nes = 1;

	Ndbps = wf_he_mcs_to_Ndbps(mcs, nss, bw, dcm);

	Nsym = ((8 * phy_len) + HE_N_SERVICE + (HE_N_TAIL * Nes) + Ndbps - 1) / Ndbps;

	/* calculate N_HELTF from Nsts and perform the STBC rounding of Nsym
	 * Calculation is done under the STBC check so that STBC is checked only once
	 * and N_HELTF can be streamlined.
	 */

	if (stbc) {
		/* 802.11ax (28.3.11.10) STBC is allowed only with Nss == 1 and Nsts = Nss*2
		 * Since Nsts is even, the N_HELTF mapping is just one-to-one
		 */

		Nheltf = 2; /* N_HELTF = Nsts = 2*Nss */

		/* Round up to an even number of symbos if STBC
		 * This takes the place of the part of the TXTIME calculation using Mstbc
		 * to provide the rounding.
		 */
		Nsym = (Nsym + 1) & ~1;
	} else {
		/* Nsts = Nss when STBC is not used */
		if (nss < 3) {
			Nheltf = nss; /* N_HELTF = Nsts = Nss, when Nss = 1,2 */
		} else {
			/* For Nsts >= 3, the LTF count matches a
			 * shifted mask operation. N_HELTF = (Nsts + 1) & ~1;
			 *
			 * Nss is always <= 8 by the spec, and currently <=4 for our hardware,
			 * so it will alway fit in a byte. Using the mask 0xFE instead of
			 * 0xFFFFFFFE or ~1 so that the object code can load a smaller literal.
			 * Could also consider a shift right and left for the same effect:
			 * x = (x >> 1)
			 * x = (x << 1)
			 * in case a process can do that faster than load a literal and mask.
			 */
			Nheltf = (nss + 1) & 0xFE;
		}
	}

	/* Get HE-LTF time (in multiples of 10) */
	if (HE_IS_1X_LTF(gi)) {
		t_heltf = HE_T_LTF_1X;
	} else if (HE_IS_2X_LTF(gi)) {
		t_heltf = HE_T_LTF_2X;
	} else {
		/* HE_IS_4X_LTF(gi) */
		t_heltf = HE_T_LTF_4X;
	}

	/**
	 * Tsym1 (OFDM symbol duration with base GI) = symbol time 13.6 usec
	 * Tsym2 (OFDM symbol duration with double GI) = symbol time 14.4 usec
	 * Tsym4 (OFDM symbol duration with quad GI) = symbol time 16 usec
	 */
	if (HE_IS_GI_0_8us (gi)) {
		Tsym = HE_T_SYM1;
	} else if (HE_IS_GI_1_6us (gi)) {
		Tsym = HE_T_SYM2;
	} else {
		Tsym = HE_T_SYM4;
	}

	/* Calculating total HE LTF time (in multiples of 10) */
	txtime = Nheltf * t_heltf;

	/* Compute total Symbol time (also in multiples of 10) :
	 * tot_time = Number of symbols * Individual OFDM Symbol time
	 */
	txtime += (Tsym * Nsym);

	/* Add fixed portion (fixed time) computed above to total Symbol time.
	 *
	 * Note: txtime is a multiple of 100, convert fixed portion also a
	 * multiple of 100 before adding
	 */
	txtime += (fixed_time * 100);

	/* Divide txtime (in multiples of 100) by 100 */
	txtime = CEIL(txtime, 100);

	return txtime;
}

/** @return     txtime in [us] */
static uint
wlc_vht_txtime(uint mcs, uint nss, enum wl_rspec_bw_e bw, int sgi, int stbc, int ldpc, int sig_ext,
		uint phy_len)
{
	uint txtime;
	uint Nsym;
	uint Nes;
	uint Ndbps;
	uint Nvhtltf;
	const uint fixed_time =
	        VHT_T_LEG_PREAMBLE + VHT_T_L_SIG +
	        VHT_T_SIG_A + VHT_T_STF + VHT_T_SIG_B;

	if (!ldpc) {
		Nes = wlc_txtime_vht_Nes(mcs, nss, bw);
	} else {
		Nes = 0;
	}

	Ndbps = wlc_txtime_ht_vht_mcs_Ndbps(mcs, nss, bw);

	Nsym = ((8 * phy_len) + VHT_N_SERVICE + (VHT_N_TAIL * Nes) + Ndbps - 1) / Ndbps;

	/* Table for Nvhtltf from Nsts.
	 * Draft 802.11ac D4.0, table 22-13.
	 *
	 * Nsts | N_VHTLTF
	 *    1 |  1
	 *    2 |  2
	 *    3 |  4
	 *    4 |  4
	 *    5 |  6
	 *    6 |  6
	 *    7 |  8
	 *    8 |  8
	 */

	/* calculate N_VHTLTF from Nsts and perform the STBC rounding of Nsym
	 * Calculation is done under the STBC check so that STBC is checked only once
	 * and N_VHTLTF can be streamlined.
	 */

	if (stbc) {
		/* VHT STBC expansion always is Nsts = Nss*2
		 * Since Nsts is even, the N_VHTLTF mapping is just one-to-one
		 */

		Nvhtltf = 2*nss; /* N_VHTLTF = Nsts = 2*Nss */

		/* Round up to an even number of symbos if STBC
		 * This takes the place of the part of the TXTIME calculation using Mstbc
		 * to provide the rounding.
		 */
		Nsym = (Nsym + 1) & ~1;
	} else {
		/* Nsts = Nss when STBC is not used */
		if (nss < 3) {
			Nvhtltf = nss; /* N_VHTLTF = Nsts = Nss, when Nss = 1,2 */
		} else {
			/* For Nsts >= 3, the LTF count from the table above matches a
			 * shifted mask operation. N_VHTLTF = (Nsts + 1) & ~1;
			 *
			 * Nss is always <= 8 by the spec, and currently <=4 for our hardware,
			 * so it will alway fit in a byte. Using the mask 0xFE instead of
			 * 0xFFFFFFFE or ~1 so that the object code can load a smaller literal.
			 * Could also consider a shift right and left for the same effect:
			 * x = (x >> 1)
			 * x = (x << 1)
			 * in case a process can do that faster than load a literal and mask.
			 */
			Nvhtltf = (nss + 1) & 0xFE;
		}
	}

	/* Add up the fixed portion and the VHT Preamble */
	txtime = fixed_time + Nvhtltf * VHT_T_LTF;

	/* Calculate the Nsym contribution based on SGI or Reg GI
	 *
	 * Tsym = symbol time 4 us, or 3.6 us for SGI
	 * Tsyml = 4   (sym long GI)
	 * Tsyms = 36/10 (sym short GI)
	 *
	 * Short GI round time to 4us symbol time
	 * T = Tsyml * CEILING( Tsyms * Nsym / Tsyml )
	 * T = 4 * CEILING( (36/10) * Nsym / 4 )
	 * T = 4 * CEILING( 36 * Nsym / 10 * 4 )
	 * T = 4 * FLOOR( ((36 * Nsym) + 39) / 40 )
	 *
	 * Long GI:
	 * T = Tsyml * Nsym
	 * T = 4 * Nsym
	 */

	if (sgi) {
		txtime += VHT_T_SYML * ((36 * Nsym + 39) / 40);
	} else {
		txtime += VHT_T_SYML * Nsym;
	}

	if (sig_ext)
		txtime += DOT11_OFDM_SIGNAL_EXTENSION;

	return txtime;
}

/** @return     txtime in [us] */
static uint
wlc_ht_txtime(uint mcs, enum wl_rspec_bw_e bw, int sgi, int stbc, int ldpc, int mixed_mode,
		int sig_ext, uint phy_len)
{
	uint txtime;
	uint Nss;
	uint Nsym;
	uint Nes;
	uint Ndbps;
	uint Nltf;

	if (!ldpc) {
		Nes = wlc_txtime_ht_Nes(mcs, bw);
	} else {
		Nes = 0;
	}

	if (mcs == 32) {
		Nss = 1;
		Ndbps = 24;
	}
	else {
		int v_mcs = mcs & 7;
		Nss = 1 + (mcs / 8);

		Ndbps = wlc_txtime_ht_vht_mcs_Ndbps(v_mcs, Nss, bw);
	}

	Nsym = ((8 * phy_len) + HT_N_SERVICE + (HT_N_TAIL * Nes) + Ndbps - 1) / Ndbps;

	/* Table for Nltf from Nsts.
	 * 802.11-2012 sec 20.3.9.4.6, table 20-13
	 *
	 * Nsts | N_HTDLTF
	 *    1 |  1
	 *    2 |  2
	 *    3 |  4
	 *    4 |  4
	 */

	/* calculate N_LTF from Nsts and perform the STBC rounding of Nsym
	 * Calculation is done under the STBC check so that STBC is checked only once
	 * and N_LTF can be streamlined.
	 */

	if (stbc) {
		/* BRCM HT STBC expansion only supported for Nss = 1 to Nsts = 2
		 * Since Nsts is even, the N_LTF mapping is just one-to-one
		 */
		ASSERT(Nss == 1);

		Nltf = 2; /* N_LTF = Nsts = 2 */

		/* Round up to an even number of symbos if STBC
		 * This takes the place of the part of the TXTIME calculation using Mstbc
		 * to provide the rounding.
		 */
		Nsym = (Nsym + 1) & ~1;
	} else {
		/* Nsts = Nss when STBC is not used */
		if (Nss < 3) {
			Nltf = Nss; /* N_LTF = Nsts = Nss, when Nss = 1,2 */
		} else {
			/* For Nsts = 3, 4, the LTF count from the table above is 4 */
			Nltf = 4;
		}
	}

	if (mixed_mode) {

		/* Add up the fixed portion and the HT preamble */

		txtime = HT_T_LEG_PREAMBLE + HT_T_L_SIG + HT_T_SIG +
		        HT_T_STF + (HT_T_LTF1 - HT_T_LTFs) + Nltf * HT_T_LTFs;

		/* Calculate the Nsym contribution based on SGI or Reg GI
		 *
		 * Tsym = symbol time 4 us, or 3.6 us for SGI
		 * Tsyml = 4   (sym long GI)
		 * Tsyms = 36/10 (sym short GI)
		 *
		 * Short GI round time to 4us symbol time for Mixed Mode
		 * T = Tsyml * CEILING( Tsyms * Nsym / Tsyml )
		 * T = 4 * CEILING( (36/10) * Nsym / 4 )
		 * T = 4 * CEILING( 36 * Nsym / 10 * 4 )
		 * T = 4 * FLOOR( ((36 * Nsym) + 39) / 40 )
		 *
		 * Long GI:
		 * T = Tsyml * Nsym
		 * T = 4 * Nsym
		 */

		if (sgi) {
			txtime += HT_T_SYML * ((36 * Nsym + 39) / 40);
		} else {
			txtime += HT_T_SYML * Nsym;
		}
	} else {

		/* Add up the fixed portion and the HT GF preamble */

		txtime = HT_T_SIG +
		        HT_T_GF_STF + (HT_T_GF_LTF1 - HT_T_LTFs) + Nltf * HT_T_LTFs;

		/* Calculate the Nsym contribution based on SGI or Reg GI
		 *
		 * Tsym = symbol time 4 us, or 3.6 us for SGI
		 * Tsyml = 4   (sym long GI)
		 * Tsyms = 36/10 (sym short GI)
		 *
		 * Short GI round time to 1us for Green Field
		 * T = CEILING( Tsyms * Nsym )
		 * T = CEILING( (36/10) * Nsym )
		 * T = CEILING( 36 * Nsym / 10 )
		 * T = FLOOR( ((36 * Nsym) + 9) / 10 )
		 *
		 * Long GI:
		 * T = Tsyml * Nsym
		 * T = 4 * Nsym
		 */

		if (sgi) {
			txtime += HT_T_SYML * ((36 * Nsym + 39) / 40);
			/* txtime += ((36 * Nsym + 9) / 10); */
		} else {
			txtime += HT_T_SYML * Nsym;
		}
	}

	if (sig_ext)
		txtime += DOT11_OFDM_SIGNAL_EXTENSION;

	return txtime;
}

/**
 * Calculate TXTIME for OFDM and DSSS
 *
 * @return   txtime in [us] units
 */
static uint
wlc_txtime_legacy(uint mac_rate, int short_preamble, int sig_ext, uint psdu_len)
{
	uint txtime_us;

	if (mac_rate > DOT11_RATE_5M5 && mac_rate != DOT11_RATE_11M) {

		/* OFDM rate
		 * 4us symbol time
		 *
		 * Ndbps = Mbps * 4 = mac_rate * 2
		 *
		 * Nsym = CEILING( (SERVICE + len * 8 + TAIL) / Ndbps)
		 * Nsym = FLOOR( ((SERVICE + len * 8 + TAIL) + (Ndbps - 1) / Ndbps )
		 * Nsym = FLOOR( ((SERVICE + len * 8 + TAIL) + (mac_rate*2 - 1) / mac_rate*2 )
		 * Nsym = FLOOR( (len * 4 + (SERVICE + TAIL) / 2 + (mac_rate - 1) / mac_rate )
		 * Nsym = FLOOR( (len * 4 + 22 / 2 + (mac_rate - 1) / mac_rate )
		 *
		 * T = 4us * Nsym
		 * T = 4us * FLOOR( (len * 4 + 11 + (mac_rate - 1) / mac_rate )
		 */

		txtime_us = ((psdu_len * 4) +
		          (APHY_SERVICE_NBITS + APHY_TAIL_NBITS)/2 + mac_rate - 1) /
		        mac_rate;
		txtime_us = 4 * txtime_us;

		txtime_us += APHY_PREAMBLE_TIME + APHY_SIGNAL_TIME;

		if (sig_ext)
			txtime_us += DOT11_OFDM_SIGNAL_EXTENSION;

	} else if ((mac_rate == DOT11_RATE_11M) ||
	           (mac_rate == DOT11_RATE_5M5)) {

		/* DSSS rate (11Mbps or 5.5 Mbps
		 * 1us symbols
		 * T = CEILING( len * 8 / Mbps )
		 * T = FLOOR( (len * 8 + (Mbps - 1)) / Mbps )
		 * T = FLOOR( (len * 8 + (mac_rate/2 - 1)) / mac_rate/2 )
		 * T = FLOOR( (len * 8 * 2 + (mac_rate - 1)) / mac_rate )
		 */

		txtime_us = (psdu_len * 8 * 2 + (mac_rate - 1)) / mac_rate;

		if (short_preamble)
			txtime_us += BPHY_PLCP_SHORT_TIME;
		else
			txtime_us += BPHY_PLCP_TIME;

	} else if (mac_rate == DOT11_RATE_2M) {

		/* DSSS rate 2Mbps
		 * T = CEILING( len * 8 / Mbps )
		 * T = CEILING( len * 8 / 2 )
		 * T = ( len * 4 )
		 */

		txtime_us = (psdu_len * 4);

		if (short_preamble)
			txtime_us += BPHY_PLCP_SHORT_TIME;
		else
			txtime_us += BPHY_PLCP_TIME;

	} else if (mac_rate == DOT11_RATE_1M) {

		/* DSSS rate 1Mbps
		 * T = CEILING( len * 8 / Mbps )
		 * T = CEILING( len * 8 / 1 )
		 * T = ( len * 8 )
		 */

		txtime_us = (psdu_len * 8) + BPHY_PLCP_TIME;

	} else {
		/* invalid rspec, give a good assert line */
		ASSERT(mac_rate == DOT11_RATE_1M ||
		       mac_rate == DOT11_RATE_2M ||
		       mac_rate == DOT11_RATE_5M5 ||
		       mac_rate == DOT11_RATE_11M ||
		       mac_rate == DOT11_RATE_6M ||
		       mac_rate == DOT11_RATE_9M ||
		       mac_rate == DOT11_RATE_12M ||
		       mac_rate == DOT11_RATE_18M ||
		       mac_rate == DOT11_RATE_24M ||
		       mac_rate == DOT11_RATE_36M ||
		       mac_rate == DOT11_RATE_48M ||
		       mac_rate == DOT11_RATE_54M);
		txtime_us = 0;
	}

	return txtime_us;
}

/** @return the number of data bits per symbol */
uint
wlc_txtime_Ndbps(ratespec_t rspec)
{
	uint Ndbps = 0;
#ifdef WL11BN
	enum ueqm_pattern_e ueqm_pat;
#endif

	if (RSPEC_ISLEGACY(rspec)) {
		uint mac_rate = RSPEC_IS_LEGACY2RATE(rspec); /* 500Kbps units, mac_rate= Mbps * 2 */

		/* calculate Ndbps for DSSS and OFDM */

		if (mac_rate <= DOT11_RATE_11M && mac_rate != DOT11_RATE_6M) {
			/* DSSS sym time is 1us, so Ndbps is just the Mbps value.
			 * Rate 5.5 Mbps will round to 5 bits/sym.
			 */
			Ndbps = mac_rate / 2;
		} else {
			/* OFDM symbol time is 4us, so Ndbps is the Mbps value
			 * times 4us.
			 * Ndbps = Mbps * 4 = rate(500Kbps) * 2
			 */
			Ndbps = mac_rate * 2;
		}
	} else if (RSPEC_ISHT(rspec)) {
		uint mcs = RSPEC_HT_MCS(rspec);

		ASSERT(mcs <= 32);

		if (mcs == 32) {
			Ndbps = 24;
		} else {
			uint nss;

			nss = 1 + (mcs / 8);
			mcs = mcs % 8;

			Ndbps = wlc_txtime_ht_vht_mcs_Ndbps(mcs, nss, RSPEC_BW(rspec));
		}
	} else if (RSPEC_GE_VHT(rspec)) {
		uint mcs = RSPEC_GE_VHT_MCS(rspec);
		uint nss = RSPEC_GE_VHT_NSS(rspec);

		if (RSPEC_ISVHT(rspec)) {
			ASSERT(mcs <= WLC_MAX_VHT_MCS);
			ASSERT(nss <= 8);

			Ndbps = wlc_txtime_ht_vht_mcs_Ndbps(mcs, nss, RSPEC_BW(rspec));
		} else if (RSPEC_ISHE(rspec)) {
			bool dcm = (rspec & WL_RSPEC_HE_DCM) != 0;

			ASSERT(mcs <= WLC_MAX_HE_MCS);
			ASSERT(nss <= 8);

			Ndbps = wf_he_mcs_to_Ndbps(mcs, nss,
				RSPEC_BW(rspec), dcm);
		} else if (RSPEC_ISEHT(rspec)) {
#ifdef WL11BE
			ASSERT(mcs <= WLC_MAX_EHT_MCS);
			ASSERT(nss <= 8);
			Ndbps = wf_eht_mcs_to_Ndbps(mcs, nss, RSPEC_BW(rspec));
#else
			ASSERT(0);
#endif /* WL11BE */
		} else if (RSPEC_ISUHR(rspec)) {
#ifdef WL11BN
			ASSERT(mcs <= WLC_MAX_UHR_MCS);
			ASSERT(nss <= 8);
			ueqm_pat = (RSPEC_ISUEQM(rspec)) ? (RSPEC_UEQM_PAT(rspec)) : EQM;
			Ndbps = wf_uhr_mcs_to_Ndbps(mcs, nss, RSPEC_BW(rspec), ueqm_pat,
				RSPEC_ISELR(rspec));
#else
			ASSERT(0);
#endif /* WL11BN */
		}
	} else {
		ASSERT(0);
	}

	return (Ndbps == 0) ? (uint)-1 : Ndbps;
}

/** To be called for HT and VHT only */
static uint
wlc_txtime_ht_vht_mcs_Ndbps(uint mcs, uint nss, enum wl_rspec_bw_e bw)
{
	uint Ndbps;

	if (mcs == 32) {
		/* just return fixed values for mcs32 instead of trying to parametrize */
		Ndbps = 24;
	} else if (mcs <= WLC_MAX_VHT_MCS) {
		Ndbps = wf_ht_vht_mcs_to_Ndbps(mcs, nss, bw);
	} else {
		Ndbps = 0;
	}

	return Ndbps;
}
