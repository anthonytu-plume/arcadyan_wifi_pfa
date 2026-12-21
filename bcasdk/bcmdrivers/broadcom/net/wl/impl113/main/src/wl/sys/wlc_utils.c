/*
 * driver utility functions
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_utils.c 878110 2026-08-27 09:58:06Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <bcmendian.h>
#include <802.11.h>
#include <ethernet.h>
#include <bcmip.h>
#include <wlioctl_defs.h>
#include <wlc_utils.h>
#include <wlioctl_utils.h>
#include <wlc.h>
#if defined(DONGLEBUILD) && !defined(ATE_BUILD)
#include <hndd11.h>
#include <d11_cfg.h>
#include <sha2.h>
#endif /* DONGLEBUILD && !ATE_BUILD */

const uint8 wlc_802_1x_hdr[] = {0xAA, 0xAA, 0x03, 0x00, 0x00, 0x00, 0x88, 0x8e};

#if defined(DONGLEBUILD) && !defined(ATE_BUILD)
/*
 * HMAC-SHA256 DRBG (SP 800-90A style) standing in for random_hash() on dongle
 * firmware, backing wlc_getrand() in wlc.c. random_hash() is a bijective
 * pairing function (no diffusion), and on dongle builds OSL_RAND() is a
 * plain LCG seeded from uptime -- unlike the Linux NIC build where
 * OSL_RAND() is already get_random_bytes(). Output of this generator feeds
 * the FT SNonce, IGTK initial PN, TLS explicit IV, and SipHash key (see
 * wlc_getrand() callers in wlc.c), so predictability here is a
 * key/nonce-recovery risk on dongle targets.
 *
 * This does not manufacture entropy -- no HW TRNG exists on these SoCs. It
 * cryptographically mixes the same weak inputs (uptime, OSL_RAND(), the
 * D11_TSF_RANDOM register) so they're no longer trivially invertible, folds
 * in the device MAC to decorrelate identically-timed boots of the same
 * image, and reseeds often so any single weak seed has bounded lifetime.
 *
 * Requires components/bcmcrypto/src/sha2.c to be linked in (pulled in by
 * WL_OKC, WLFBT, BCMSUP_PSK/BCMAUTH_PSK, or MFP -- see wl.mk). ATE builds
 * enable none of those, so this whole DRBG is compiled only when
 * !ATE_BUILD; wlc_getrand() in wlc.c falls back to the original
 * pre-DRBG implementation for that target instead.
 */
#define WLC_RAND_DRBG_RESEED_IVAL	64u	/* generate() calls between reseeds */

static struct {
	uint8	key[SHA2_SHA256_DIGEST_LEN];
	uint8	val[SHA2_SHA256_DIGEST_LEN];
	uint32	gen_count;
	bool	inited;
} wlc_rand_drbg;

/* one HMAC-DRBG update step: K = HMAC(K, V || tag [|| seed]), V = HMAC(K, V) */
static void
wlc_rand_drbg_step(uint8 tag, const uint8 *seed, int seed_len)
{
	hmac_sha2_ctx_t ctx;

	hmac_sha2_init(&ctx, HASH_SHA256, wlc_rand_drbg.key, SHA2_SHA256_DIGEST_LEN);
	hmac_sha2_update(&ctx, wlc_rand_drbg.val, SHA2_SHA256_DIGEST_LEN);
	hmac_sha2_update(&ctx, &tag, 1);
	if (seed != NULL && seed_len > 0) {
		hmac_sha2_update(&ctx, seed, seed_len);
	}
	hmac_sha2_final(&ctx, wlc_rand_drbg.key, SHA2_SHA256_DIGEST_LEN);

	hmac_sha2_init(&ctx, HASH_SHA256, wlc_rand_drbg.key, SHA2_SHA256_DIGEST_LEN);
	hmac_sha2_update(&ctx, wlc_rand_drbg.val, SHA2_SHA256_DIGEST_LEN);
	hmac_sha2_final(&ctx, wlc_rand_drbg.val, SHA2_SHA256_DIGEST_LEN);
}

static void
wlc_rand_drbg_reseed(struct wlc_info *wlc)
{
	uint8 seed[22];
	uint64 now = OSL_SYSUPTIME_US();
	uint32 now_lo = (uint32)now;
	uint32 now_hi = (uint32)(now >> 32);
	uint32 sw = OSL_RAND();
	uint32 hw = 0;

	/* D11 core clock (and D11_TSF_RANDOM) is only readable once wlc->clk is up */
	if (wlc->clk) {
		uint16 t0 = R_REG(wlc->osh, D11_TSF_RANDOM(wlc));
		uint16 t1 = R_REG(wlc->osh, D11_TSF_RANDOM(wlc));
		hw = ((uint32)t0 << 16) | t1;
	}

	(void)memcpy_s(seed, sizeof(seed), &now_lo, 4);
	(void)memcpy_s(seed + 4, sizeof(seed) - 4, &now_hi, 4);
	(void)memcpy_s(seed + 8, sizeof(seed) - 8, &sw, 4);
	(void)memcpy_s(seed + 12, sizeof(seed) - 12, &hw, 4);
	(void)memcpy_s(seed + 16, sizeof(seed) - 16, &wlc->pub->cur_etheraddr, ETHER_ADDR_LEN);

	wlc_rand_drbg_step(0x00, seed, sizeof(seed));
	wlc_rand_drbg_step(0x01, seed, sizeof(seed));
	wlc_rand_drbg.gen_count = 0;
	wlc_rand_drbg.inited = TRUE;
}

void
wlc_rand_drbg_generate(struct wlc_info *wlc, uint8 *buf, int buflen)
{
	if (!wlc_rand_drbg.inited) {
		wlc_rand_drbg_reseed(wlc);
	}

	while (buflen > 0) {
		int n;

		if (wlc_rand_drbg.gen_count >= WLC_RAND_DRBG_RESEED_IVAL) {
			wlc_rand_drbg_reseed(wlc);
		}

		wlc_rand_drbg_step(0xFF, NULL, 0);
		wlc_rand_drbg.gen_count++;

		n = (buflen < SHA2_SHA256_DIGEST_LEN) ? buflen : SHA2_SHA256_DIGEST_LEN;
		(void)memcpy_s(buf, buflen, wlc_rand_drbg.val, n);
		buf += n;
		buflen -= n;
	}
}
#endif /* DONGLEBUILD && !ATE_BUILD */

void
wlc_uint64_add(uint32* high, uint32* low, uint32 inc_high, uint32 inc_low)
{
	uint32 old_l;
	uint32 new_l;

	old_l = *low;
	new_l = old_l + inc_low;
	*low = new_l;
	if (new_l < old_l) {
		/* carry */
		inc_high += 1;
	}
	*high += inc_high;
}

void
wlc_uint64_sub(uint32* a_high, uint32* a_low, uint32 b_high, uint32 b_low)
{
	if (b_low > *a_low) {
		/* low half needs a carry */
		b_high += 1;
	}
	*a_low -= b_low;
	*a_high -= b_high;
}

bool
wlc_uint64_lt(uint32 a_high, uint32 a_low, uint32 b_high, uint32 b_low)
{
	return (a_high < b_high ||
		(a_high == b_high && a_low < b_low));
}

uint32
wlc_uint64_div(uint64 a, uint64 b)
{
	while ((a > UINT32_MAX) || (b > UINT32_MAX)) {
		a >>= 1;
		b >>= 1;
	}
	if (b > 0) {
		return ((uint32)a) / ((uint32)b);
	}
	else {
		return 0;
	}
}

/* Given the beacon interval in kus, and a 64 bit TSF in us,
 * return the offset (in us) of the TSF from the last TBTT
 */
uint32
wlc_calc_tbtt_offset(uint32 bp, uint32 tsf_h, uint32 tsf_l)
{
	uint32 k, btklo, btkhi, offset;

	/* TBTT is always an even multiple of the beacon_interval,
	 * so the TBTT less than or equal to the beacon timestamp is
	 * the beacon timestamp minus the beacon timestamp modulo
	 * the beacon interval.
	 *
	 * TBTT = BT - (BT % BIu)
	 *      = (BTk - (BTk % BP)) * 2^10
	 *
	 * BT = beacon timestamp (usec, 64bits)
	 * BTk = beacon timestamp (Kusec, 54bits)
	 * BP = beacon interval (Kusec, 16bits)
	 * BIu = BP * 2^10 = beacon interval (usec, 26bits)
	 *
	 * To keep the calculations in uint32s, the modulo operation
	 * on the high part of BT needs to be done in parts using the
	 * relations:
	 * X*Y mod Z = ((X mod Z) * (Y mod Z)) mod Z
	 * and
	 * (X + Y) mod Z = ((X mod Z) + (Y mod Z)) mod Z
	 *
	 * So, if BTk[n] = uint16 n [0,3] of BTk.
	 * BTk % BP = SUM((BTk[n] * 2^16n) % BP , 0<=n<4) % BP
	 * and the SUM term can be broken down:
	 * (BTk[n] *     2^16n)    % BP
	 * (BTk[n] * (2^16n % BP)) % BP
	 *
	 * Create a set of power of 2 mod BP constants:
	 * K[n] = 2^(16n) % BP
	 *      = (K[n-1] * 2^16) % BP
	 * K[2] = 2^32 % BP = ((2^16 % BP) * 2^16) % BP
	 *
	 * BTk % BP = BTk[0-1] % BP +
	 *            (BTk[2] * K[2]) % BP +
	 *            (BTk[3] * K[3]) % BP
	 *
	 * Since K[n] < 2^16 and BTk[n] is < 2^16, then BTk[n] * K[n] < 2^32
	 */

	/* BTk = BT >> 10, btklo = BTk[0-3], bkthi = BTk[4-6] */
	btklo = (tsf_h << 22) | (tsf_l >> 10);
	btkhi = tsf_h >> 10;

	/* offset = BTk % BP */
	offset = btklo % bp;

	/* K[2] = ((2^16 % BP) * 2^16) % BP */
	k = (uint32)(1<<16) % bp;
	k = (uint32)(k * 1<<16) % (uint32)bp;

	/* offset += (BTk[2] * K[2]) % BP */
	offset += ((btkhi & 0xffff) * k) % bp;

	/* BTk[3] */
	btkhi = btkhi >> 16;

	/* k[3] = (K[2] * 2^16) % BP */
	k = (k << 16) % bp;

	/* offset += (BTk[3] * K[3]) % BP */
	offset += ((btkhi & 0xffff) * k) % bp;

	offset = offset % bp;

	/* convert offset from kus to us by shifting up 10 bits and
	 * add in the low 10 bits of tsf that we ignored
	 */
	offset = (offset << 10) + (tsf_l & 0x3FF);

#ifdef DEBUG_TBTT
	{
	uint32 offset2 = tsf_l % ((uint32)bp << 10);
	/* if the tsf is still in 32 bits, we can check the calculation directly */
	if (offset2 != offset && tsf_h == 0) {
		WL_ERROR(("tbtt offset calc error, offset2 %d offset %d\n",
		          offset2, offset));
	}
	}
#endif /* DEBUG_TBTT */

	return offset;
}

/* Calculate time to dtim from "next" tbtt in us
 * bcn_int is in 1024TU
 */
uint32
wlc_calc_tbtt_to_dtim(uint32 bcn_int, uint32 dtim_count, uint32 dtim_period)
{
	uint32 tbtt_to_dtim;

	if (dtim_count) {
		tbtt_to_dtim = (dtim_count - 1u) * bcn_int;
	} else {
		tbtt_to_dtim = (dtim_period - 1u) * bcn_int;
	}

	tbtt_to_dtim <<= 10u;
	return tbtt_to_dtim;
}

/* use the 64 bit tsf_timer{low,high} to extrapolahe 64 bit tbtt
 * to avoid any inconsistency between the 32 bit tsf_cfpstart and
 * the 32 bit tsf_timerhigh.
 * 'bcn_int' is in 1024TU.
 */
void
wlc_tsf64_to_next_tbtt64(uint32 bcn_int, uint32 *tsf_h, uint32 *tsf_l)
{
	uint32 bcn_offset;

	/* offset to last tbtt */
	bcn_offset = wlc_calc_tbtt_offset(bcn_int, *tsf_h, *tsf_l);
	/* last tbtt */
	wlc_uint64_sub(tsf_h, tsf_l, 0, bcn_offset);
	/* next tbtt */
	wlc_uint64_add(tsf_h, tsf_l, 0, bcn_int << 10);
}

#ifndef LINUX_POSTMOGRIFY_REMOVAL
/* rsn parms lookup */
bool
wlc_rsn_akm_lookup(struct rsn_parms *rsn, uint8 akm)
{
	uint count;

	for (count = 0; count < rsn->acount; count++) {
		if (rsn->auth[count] == akm)
			return TRUE;
	}
	return FALSE;
}

bool
wlc_rsn_ucast_lookup(struct rsn_parms *rsn, uint8 auth)
{
	uint i;

	for (i = 0; i < rsn->ucount; i++) {
		if (rsn->unicast[i] == auth)
			return TRUE;
	}

	return FALSE;
}
#endif /* LINUX_POSTMOGRIFY_REMOVAL */

/* map Frame Type FC_XXXX to VNDR_IE_XXXX_FLAG */
static const uint32 fst2vieflag[] = {
	/* FC_SUBTYPE_ASSOC_REQ	0 */ VNDR_IE_ASSOCREQ_FLAG,
	/* FC_SUBTYPE_ASSOC_RESP 1 */ VNDR_IE_ASSOCRSP_FLAG,
	/* FC_SUBTYPE_REASSOC_REQ 2 */ VNDR_IE_ASSOCREQ_FLAG,
	/* FC_SUBTYPE_REASSOC_RESP 3 */ VNDR_IE_ASSOCRSP_FLAG,
	/* FC_SUBTYPE_PROBE_REQ 4 */ VNDR_IE_PRBREQ_FLAG,
	/* FC_SUBTYPE_PROBE_RESP 5 */ VNDR_IE_PRBRSP_FLAG,
	0,
	0,
	/* FC_SUBTYPE_BEACON 8 */ VNDR_IE_BEACON_FLAG,
	0,
	/* FC_SUBTYPE_DISASSOC 10 */ VNDR_IE_DISASSOC_FLAG,
	/* FC_SUBTYPE_AUTH 11 */ 0,
	/* FC_SUBTYPE_DEAUTH 12 */ 0
};

uint32
wlc_ft2vieflag(uint16 ft)
{
	uint16 fst = FT2FST(ft);

	ASSERT(fst < ARRAYSIZE(fst2vieflag));

	return fst < ARRAYSIZE(fst2vieflag) ? fst2vieflag[fst] : 0;
}

/* map Sequence Number in FC_ATUH to VNDR_IE_XXXX_FLAG */
static const uint32 auth2vieflag[] = {
	/* seq 1 */ VNDR_IE_AUTHREQ_FLAG,
	/* seq 2 */ VNDR_IE_AUTHRSP_FLAG,
	/* seq 3 */ 0,
	/* seq 4 */ 0
};

uint32
wlc_auth2vieflag(int seq)
{
	ASSERT(seq >= 1 && (uint)seq <= ARRAYSIZE(auth2vieflag));

	return --seq >= 0 && (uint)seq < ARRAYSIZE(auth2vieflag) ? auth2vieflag[seq] : 0;
}

/*
 * Description: This function is called to do the reverse translation
 *
 * Input    eh - pointer to the ethernet header
 */
int32
wlc_mcast_reverse_translation(struct ether_header *eh)
{
	uint8 *iph;
	uint32 dest_ip;

	iph = (uint8 *)eh + ETHER_HDR_LEN;
	dest_ip = ntoh32(*((uint32 *)(iph + IPV4_DEST_IP_OFFSET)));

	/* Only IP packets are handled */
	if (eh->ether_type != hton16(ETHER_TYPE_IP))
		return BCME_ERROR;

	/* Non-IPv4 multicast packets are not handled */
	if (IP_VER(iph) != IP_VER_4)
		return BCME_ERROR;

	/*
	 * The packet has a multicast IP and unicast MAC. That means
	 * we have to do the reverse translation
	 */
	if (IPV4_ISMULTI(dest_ip) && !ETHER_ISMULTI(&eh->ether_dhost)) {
		ETHER_FILL_MCAST_ADDR_FROM_IP(eh->ether_dhost, dest_ip);
		return BCME_OK;
	}

	return BCME_ERROR;
}

bool
is_igmp(struct ether_header *eh)
{
	uint8 *iph = (uint8 *)eh + ETHER_HDR_LEN;

	if ((eh->ether_type == HTON16(ETHER_TYPE_IP)) &&
	    (IP_VER(iph) == IP_VER_4) &&
	    (IPV4_PROT(iph) == IP_PROT_IGMP))
		return TRUE;
	else
		return FALSE;
}

/* map between DOT11_BSSTYPE_ value space and WL_BSSTYPE_ value space */
/* TODO: wl2dot11/wlc_bsstype_wl2dot11() and dot112wl/wlc_bsstype_dot112wl
 * are for wl utils compatibility. Remove them once we no longer need them.
 */

static const uint8 wl2dot11[] = {
	DOT11_BSSTYPE_INDEPENDENT,
	DOT11_BSSTYPE_INFRASTRUCTURE,
	DOT11_BSSTYPE_ANY
};

uint
wlc_bsstype_wl2dot11(uint wl)
{
	if (wl < ARRAYSIZE(wl2dot11)) {
		return wl2dot11[wl];
	}
	ASSERT(wl >= ARRAYSIZE(wl2dot11));
	return DOT11_BSSTYPE_INFRASTRUCTURE;
}

static const uint8 dot112wl[] = {
	WL_BSSTYPE_INFRA,
	WL_BSSTYPE_INDEP,
	WL_BSSTYPE_ANY
};

uint
wlc_bsstype_dot112wl(uint dot11)
{
	if (dot11 < ARRAYSIZE(dot112wl)) {
		return dot112wl[dot11];
	}
	ASSERT(dot11 >= ARRAYSIZE(dot112wl));
	return WL_BSSTYPE_INFRA;
}

/* For debugging - return the string name of a dot11_bsstype_ value */

static const char *dot11bsstypename[] = {
	"Infra",
	"IBSS",
	"Any"
};

const char *
wlc_bsstype_dot11name(uint dot11)
{
	if (dot11 < ARRAYSIZE(dot11bsstypename))
		return dot11bsstypename[dot11];
	return "Unknown";
}

#define REINIT_CODE(_rsn) \
	[CONCAT(WL_REINIT_RC_, _rsn)] = #_rsn

static const char *wl_reinit_names[WL_REINIT_RC_LAST] = {
	REINIT_CODE(NONE),
	REINIT_CODE(PSM_WD),
	REINIT_CODE(MAC_WAKE),
	REINIT_CODE(MAC_SPIN_WAIT),
	REINIT_CODE(AXI_BUS_ERROR),
	REINIT_CODE(DEVICE_REMOVED),
	REINIT_CODE(INV_TX_STATUS),
	REINIT_CODE(MQ_ERROR),
	REINIT_CODE(USER_FORCED),
	REINIT_CODE(AP_BEACON),
	REINIT_CODE(PHY_CRASH),
	REINIT_CODE(TX_STALL),
	REINIT_CODE(RX_DMA_STALL),
	REINIT_CODE(MAC_ENABLE),
	REINIT_CODE(SCAN_STALLED),
	REINIT_CODE(RX_DMA_BUF_EMPTY),
	REINIT_CODE(MLO_TIMEOUT),
	REINIT_CODE(MLC_TIMEOUT),
	REINIT_CODE(TXDMA_PROT_ERR),
	REINIT_CODE(FIFO_DESYNC),
	REINIT_CODE(HWA_FATAL),
};

const char *
wl_get_reinit_rc_name(int rc)
{
	if (rc >= WL_REINIT_RC_LAST || wl_reinit_names[rc] == NULL) {
		return "UNKNOWN";
	}

	return wl_reinit_names[rc];
}

struct wlc_bsscfg *
bcm_iov_bsscfg_find_from_wlcif(struct wlc_info *wlc, struct wlc_if *wl_if)
{
		return wlc_bsscfg_find_by_wlcif((wlc) ? wlc : NULL, wl_if);
}

bool
wlc_ssid_cmp(uint8 *ssid1, uint8 *ssid2, uint16 len1, uint16 len2)
{
	if (len1 == len2) {
		return (memcmp(ssid1, ssid2, len1) == 0);
	}
	return FALSE;
}

uint8
wlc_chspec_bw2bwcap_bit(uint16 bw)
{
	switch (bw) {
	case WL_CHANSPEC_BW_20:
		return WLC_BW_20MHZ_BIT;
	case WL_CHANSPEC_BW_40:
		return WLC_BW_40MHZ_BIT;
	case WL_CHANSPEC_BW_80:
		return WLC_BW_80MHZ_BIT;
	case WL_CHANSPEC_BW_160:
		return WLC_BW_160MHZ_BIT;
	case WL_CHANSPEC_BW_320:
		return WLC_BW_320MHZ_BIT;
	default:
		ASSERT(0);
	}

	return 0;
}

/* Returns TRUE if all bytes in ssid are zero (hidden SSID via zero-fill,
 * used by some older NAS-based APs instead of an empty SSID IE).
 */
bool
wlc_ssid_is_zeros(const uint8 *ssid, uint16 len)
{
	uint16 i;
	if (ssid == NULL || len == 0 || len > DOT11_MAX_SSID_LEN)
		return FALSE;
	for (i = 0; i < len; i++) {
		if (ssid[i] != 0)
			return FALSE;
	}
	return TRUE;
}

#pragma GCC diagnostic push  // requires GCC 4.6
#pragma GCC diagnostic ignored "-Wcast-qual"
uint32
wlc_calc_short_ssid(const uint8* const_ssid, const int ssid_len)
{
	uint8 *ssid = (uint8*) const_ssid;

	return ~hndcrc32(ssid, ssid_len, CRC32_INIT_VALUE);
}

#pragma GCC diagnostic pop
