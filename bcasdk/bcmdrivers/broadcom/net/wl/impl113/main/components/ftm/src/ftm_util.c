/*
 * Proxd FTM method implementation - utils. See twiki FineTimingMeasurement.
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
 * $Id: ftm_util.c 871395 2026-04-23 03:58:04Z $
 */

#include "ftm.h"
#include "ftm_pvt.h"
#include <phy_utils_reg.h>
#include <wlc_phyreg_ac.h>
#include <wlc_hw_priv.h>
#ifdef WLOLPC
#include <wlc_olpc_engine.h>
#endif
#ifdef WL_AIR_IQ
#include <wlc_airiq.h>
#endif

/* external interface */
uint64
ftm_intvl2usec(const wl_ftm_intvl_t *intvl)
{
	uint64 ret;
	ret = intvl->intvl;
	switch (intvl->tmu) {
	case WL_FTM_TMU_TU:			ret = FTM_TU2MICRO(ret); break;
	case WL_FTM_TMU_SEC:			ret *= 1000000; break;
	case WL_FTM_TMU_NANO_SEC:		ret = intvl->intvl / 1000; break;
	case WL_FTM_TMU_PICO_SEC:		ret = intvl->intvl / 1000000; break;
	case WL_FTM_TMU_MILLI_SEC:	ret *= 1000; break;
	case WL_FTM_TMU_MICRO_SEC:	/* fall through */
	default:						break;
	}
	return ret;
}

uint64
ftm_intvl2nsec(const wl_ftm_intvl_t *intvl)
{
	uint64 ret;
	ret = intvl->intvl;
	switch (intvl->tmu) {
	case WL_FTM_TMU_TU:			ret = FTM_TU2MICRO(ret) * 1000; break;
	case WL_FTM_TMU_SEC:			ret *= 1000000000; break;
	case WL_FTM_TMU_MILLI_SEC:	ret *= 1000000; break;
	case WL_FTM_TMU_MICRO_SEC:	ret *= 1000; break;
	case WL_FTM_TMU_PICO_SEC:		ret = intvl->intvl / 1000; break;
	case WL_FTM_TMU_NANO_SEC:		/* fall through */
	default:						break;
	}
	return ret;
}

uint64
ftm_intvl2psec(const wl_ftm_intvl_t *intvl)
{
	uint64 ret;
	ret = intvl->intvl;
	switch (intvl->tmu) {
	case WL_FTM_TMU_TU:			ret = FTM_TU2MICRO(ret) * 1000000; break;
	case WL_FTM_TMU_SEC:			ret *= 1000000000000ULL; break;
	case WL_FTM_TMU_MILLI_SEC:	ret *= 1000000000; break;
	case WL_FTM_TMU_MICRO_SEC:	ret *= 1000000; break;
	case WL_FTM_TMU_NANO_SEC:		ret *= 1000; break;
	case WL_FTM_TMU_PICO_SEC:		/* fall through */;
	default:						break;
	}
	return ret;
}

/* 64 bit division w/ 16 bits divisor */
uint64
ftm_div64(uint64 val, uint16 div)
{
	uint32 hi, lo, rem;
	uint64 ret;

	hi = (uint32)(val >> 32);
	lo = (uint32)val;

	ret = (uint64)(hi / div) << 32;
	rem = hi % div;

	hi = (rem << 16) | (lo >> 16);
	ret += (uint64)(hi / div) << 16;
	rem = hi % div;

	lo = (rem << 16) | (lo & 0xffff);
	ret += (uint64)(lo / div);
	return ret;
}

/* utilities to handle get/set of fields in a buffer.
 * handle sizes up to 64bits.
 * Should be in bcmutils.c ?
 */

uint64
ftm_get_param64(const uint8 *buf, const wl_buf_field_info_t buf_field_info)
{
	uint64 mask = buf_field_info.mask;
	uint64 val64 = 0;
	uint8 shift = 0;
	const uint8 *ptr;

	if (mask == 0) {
		return 0;
	}
	ptr = buf + buf_field_info.off;

	/* do not access beyond mask. given buf can be smaller then uint64 */
	while (mask) {
		val64 |= (uint64)*ptr << shift;
		ptr++;
		mask >>= 8u;
		shift += 8u;
	}

	val64 &= buf_field_info.mask;
	val64 >>= buf_field_info.shift;

	return val64;
}

uint8
ftm_get_param(const uint8 *buf, const wl_buf_field_info_t buf_field_info)
{
	return (uint8)ftm_get_param64(buf, buf_field_info);
}

/* set variable length param up to 64 bits */
void
ftm_set_param(uint8 *buf, const wl_buf_field_info_t buf_field_info, uint64 val)
{
	uint64 mask = buf_field_info.mask;
	uint8 off = buf_field_info.off;
	uint8 *buf_p = buf + off;
	uint8 tmp_val;

	if (mask == 0) {
		return;
	}
	val = (val << buf_field_info.shift);
	/* clear bits in mask */
	tmp_val = *buf_p & ~mask;
	/* set new bits */
	*buf_p = tmp_val | (val & mask);

	/* shift next octets */
	mask >>= 8;
	while (mask) {
		val >>= 8;
		tmp_val = *(++buf_p) & ~mask;
		*buf_p = tmp_val | (val & mask);
		mask >>= 8;
	}
}

bcm_tlv_t*
ftm_tlvdup(wlc_ftm_info_t *ftm, const bcm_tlv_t *tlv)
{
	uint tlv_size;
	bcm_tlv_t *out_tlv = NULL;

	if (!tlv)
		goto done;

	tlv_size = BCM_TLV_SIZE(tlv);
	out_tlv = MALLOCZ(FTM_OSH(ftm), tlv_size);
	if (out_tlv)
		memcpy(out_tlv, tlv, tlv_size);

done:
	return out_tlv;
}

/* parse tlvs for dot11 element and return ptr/len of subelemts after offset
 * +--------+---------+--------------------+----------------------------+
 * | id(1B) | len(1B) | fixed body(offset) | sub-elements(subelmts_len) |
 * +--------+---------+--------------------+----------------------------+
 */
bcm_tlv_t*
ftm_parse_tlvs_dot11_subelmt(const void *buf, uint buflen, uint key, bool id_ext,
	uint8 offset, const uint8 **subelmts, uint8 *subelmts_len)
{
	bcm_tlv_t *tlv;

	tlv = bcm_parse_tlvs_dot11(buf, buflen, key, id_ext);
	if (tlv) {
		bcm_tlv_sub_buffer((const bcm_tlv_t *)tlv, offset, subelmts, subelmts_len);
	} else {
		*subelmts = NULL;
		*subelmts_len = 0u;
	}
	return tlv;
}

/* Obtain an SCB deemed pertinent to an
 * ftm session given its bsscfg and peer mac.
 */
scb_t *
ftm_get_bss_scb(wlc_bsscfg_t *bsscfg, const struct ether_addr *peer)
{
	ASSERT(bsscfg);
	return wlc_scbfind_dualband(bsscfg->wlc, bsscfg, peer);
}

/* get current time of local device (Not MAC TSF)
 * use this time value to calculate relative time on local time domain.
 * also applicable to derive MSCH schedule request.
 */
ftm_time_t
ftm_get_cur_time_us(wlc_ftm_info_t *ftm)
{
	/* msch_current_time() is based on OSL_SYSUPTIME_US. (Not OSL_TIME_US w/PGT) */
	return (ftm_time_t)msch_current_time(ftm->wlc->msch_info);
}

/* get 64-bit TSF timer value from MAC */
uint64
ftm_get_mac_tsf(wlc_ftm_info_t *ftm)
{
	if (ftm->wlc->clk) {
		uint32 tsf_l, tsf_h;
		wlc_bmac_read_tsf(ftm->wlc->hw, &tsf_l, &tsf_h);
		return (uint64)(((uint64)tsf_h << 32u) | tsf_l);
	}
	return 0u;
}

/* convert 32-bit local TSF reading to 64-bit local time reference
 * since this function recovers 64-bit time reference in uSec unit from 32-bit TSF,
 * given rx_ltsf_l value must be read within 4294 sec
 */
ftm_time_t
ftm_get_local_time_from_rx_tsf(wlc_ftm_info_t *ftm, uint32 rx_ltsf_l)
{
	ftm_time_t now, rx_time, cur_ltsf;
	uint32 cur_ltsf_l;

	now = ftm_get_cur_time_us(ftm);		/* cur local time */
	cur_ltsf = ftm_get_mac_tsf(ftm);	/* cur local TSF reading */

	/* calculate rx local time based on elapsed local TSF */
	cur_ltsf_l = cur_ltsf & FTM_TSF_LSB32_MASK;
	if (cur_ltsf_l < rx_ltsf_l) {
		/* local TSF wraparounded in 32-bit LSB */
		rx_time = now - ((FTM_TSF_LSB32_CARRY + cur_ltsf_l) - rx_ltsf_l);
	} else {
		rx_time = now - (cur_ltsf_l - rx_ltsf_l);
	}

	/* local time when frame received */
	return rx_time;
}

/**
 * @brief convert ftm_ranging_bw_t to rspec bw
 *
 * convert FTM internal ranging BW enumeration to WL_RSPEC_BW_*
 *
 * @param[in] ranging_bw FTM ranging BW(ftm_ranging_bw_t type)
 * @return               wl ratespec bw or WL_RSPEC_BW_UNSPECIFIED(0) for invalid input.
 */
ratespec_t
ftm_ranging_bw_to_rspec_bw(ftm_ranging_bw_t ranging_bw)
{
	static const ratespec_t ftm2rspec_bw[] = {
		WL_RSPEC_BW_20MHZ,	/* 0: FTM_BW_20 */
		WL_RSPEC_BW_40MHZ,	/* 1: FTM_BW_40 */
		WL_RSPEC_BW_80MHZ,	/* 2: FTM_BW_80 */
		WL_RSPEC_BW_160MHZ	/* 3: FTM_BW_160 */
	};
	ratespec_t rspec_bw;

	if (ranging_bw > FTM_BW_160) {
		rspec_bw = WL_RSPEC_BW_UNSPECIFIED;
		ASSERT(0);
	} else {
		rspec_bw = ftm2rspec_bw[ranging_bw];
	}
	return rspec_bw;
}

uint32
wlc_ftm_sqrt(uint32 x)
{
	int i;
	uint32 answer = 0, old = 1;
	i = 0;
	while (i < 100) {
		answer = (old + (x / old)) >> 1;
		if (answer == old-1 || answer == old) {
			break;
		}
		old = answer;
		i++;
	}
	return answer;
}

/**
 * @brief Get 48-bit(6 bytes) value from buffer in little endian
 *
 * get little endian octets to uint64 value
 *
 * @param[in] *buf buffer pointer for 48-bit data
 * @return         48-bit value in uint64
 */
uint64
ftm_ltoh48_ua(const uint8 *buf)
{
	uint64 value = (uint64)buf[0];
	value |= (uint64)buf[1] << 8u;
	value |= (uint64)buf[2] << 16u;
	value |= (uint64)buf[3] << 24u;
	value |= (uint64)buf[4] << 32u;
	value |= (uint64)buf[5] << 40u;

	return value;
}

/**
 * @brief Store 48-bit(6 bytes) value to buffer in little endian
 *
 * store 48-bit(6 bytes) value to buffer in little endian
 *
 * @param[in] value 48-bit data
 * @param[out] *buf buffer pointer for 48-bit data
 *
 * @return          None
 */
void
ftm_htol48_ua_store(uint64 value, uint8 *buf)
{
	buf[0] = (uint8)(value);
	buf[1] = (uint8)(value >> 8u);
	buf[2] = (uint8)(value >> 16u);
	buf[3] = (uint8)(value >> 24u);
	buf[4] = (uint8)(value >> 32u);
	buf[5] = (uint8)(value >> 40u);
}

/**
 * @brief Swap 48-bit(6 bytes) value and save to buffer
 *
 * swap 48-bit(6 bytes) value and store it to buffer
 *
 * @param[in] value 48-bit data
 * @param[out] *buf buffer pointer for swapped data
 *
 * @return          None
 */
void
ftm_swap48_ua_store(uint64 value, uint8 *buf)
{
	buf[5] = (uint8)value;
	buf[4] = (uint8)(value >> 8u);
	buf[3] = (uint8)(value >> 16u);
	buf[2] = (uint8)(value >> 24u);
	buf[1] = (uint8)(value >> 32u);
	buf[0] = (uint8)(value >> 40u);
}

#define ROUND_RES 100
int32
wlc_ftm_average(int32 *arr, int n)
{
	int total;
	int i;
	int32 ret;

	if (n > 1) {
		i = 1;
		total = 0;
		while (i < n) {
			total += (arr[i++] - arr[0]);
		}
		total = (total * ROUND_RES)/n;
		ret = (total / ROUND_RES) + arr[0];
		if ((total % ROUND_RES) >= (ROUND_RES>>1)) {
			ret++;
		}
	} else if (n == 1) {
		ret = arr[0];
	} else {
		ret = 0;
	}

	return ret;
}

uint32
wlc_ftm_deviation(int32 *arr, int32 mean, int n, uint8 decimaldigits)
{
	uint32 sum = 0;
	int i, diff;

	if (n == 0) {
		return 0;
	}
	if (decimaldigits > 3u) {
		decimaldigits = 3u;
	}
	for (i = 0; i < n; i++) {
		diff = arr[i] - mean;
		sum += diff * diff;
	}
	for (i = 0; i < decimaldigits; i++) {
		sum *= 100u;
	}

	return wlc_ftm_sqrt(sum/n);
}

#ifdef WL_PROXD_OUTLIER_FILTERING
void
wlc_ftm_sortasc(int32 *arr, uint16 arr_size)
{
	uint16 i, j;
	int32 temp;

	/* Sort the data in ascending order */
	for (i = 0u; i < arr_size; i++) {
		for (j = 0u; j < arr_size - 1u; j++) {
			if (arr[j + 1u] < arr[j]) {
				temp = arr[j];
				arr[j] = arr[j + 1u];
				arr[j + 1u] = temp;
			}
		}
	}
}

int32
wlc_ftm_median(int32 *arr, uint16 arr_size)
{
	int32 median;

	/* median = (arr_size + 1)/2 th sample in the sorted set */
	if (arr_size % 2u == 0) {
		median = (arr[(arr_size / 2u) - 1u] + arr[arr_size / 2u]) / 2u;
	} else {
		median = arr[(arr_size + 1u)/2u - 1u];
	}

	return median;
}
#endif /* WL_PROXD_OUTLIER_FILTERING */

bool
ftm_prohibited(wlc_info_t *wlc, ftm_session_t *sn, const char *fn)
{
	bool ret = FALSE;

	if (SCAN_INPROG_PHY(WLC_PI(wlc)) || SCAN_IN_PROGRESS(wlc->scan) ||
#ifdef WL_AIR_IQ
		wlc_airiq_scan_in_progress(wlc) ||
#endif /* WL_AIR_IQ */
		(wlc_excursion_active(wlc) && !sn->excursion) ||
		(PHY_MUTED(WLC_PI(wlc)) && !sn->excursion) ||
		(wlc->hw->mute_ap_bmp && !sn->excursion) ||
		WLC_IS_CSA_IN_PROGRESS(wlc) ||
		CAL_INPROG_PHY(WLC_PI(wlc)) || TEMP_INPROG_PHY(WLC_PI(wlc)) ||
		wlc_olpc_eng_has_active_cal(wlc->olpc_info)) {

		FTM_ERR(("wl%d: %s: snidx %d, sid %d type %d"
			" TOF/SCAN/PHYMUTE/APMUTE/CAL/TEMP/AIQ/OLPC/EXC/CSA"
			" %d/%d/%d/%d/%d/%d/%d/%d/%d/%d INPROGRESS\n",
			FTM_UNIT(sn->ftm), fn, sn->idx, sn->sid, sn->ftm_type,
			TOF_INPROG_PHY(WLC_PI(wlc)),
			SCAN_IN_PROGRESS(wlc->scan),
			PHY_MUTED(WLC_PI(wlc)), wlc->hw->mute_ap_bmp,
			CAL_INPROG_PHY(WLC_PI(wlc)),
			TEMP_INPROG_PHY(WLC_PI(wlc)),
#ifdef WL_AIR_IQ
			wlc_airiq_scan_in_progress(wlc),
#else
			0,
#endif /* WL_AIR_IQ */
			wlc_olpc_eng_has_active_cal(wlc->olpc_info),
			wlc_excursion_active(wlc),
			WLC_IS_CSA_IN_PROGRESS(wlc)));

		ret = TRUE;
	}

	return ret;
}

void
ftm_dbg_print(wlc_info_t *wlc, ftm_session_t *sn, const char *fn)
{
	phy_info_t *pi = WLC_PI(wlc);
	uint16 classifier_ctrl = 0;

	BCM_REFERENCE(classifier_ctrl);
	classifier_ctrl = phy_utils_read_phyreg(pi,
		ACPHY_ClassifierCtrl(pi));
	FTM_ERR(("wl%d: %s: ClassCtrl: 0x%x,"
			" TOF/SCAN/PHYMUTE/APMUTE/CAL/TEMP/AIQ/OLPC/EXC/CSA "
			" %d/%d/%d/%d/%d/%d/%d/%d/%d/%d INPROGRESS \n",
			FTM_UNIT(sn->ftm), fn, classifier_ctrl, TOF_INPROG_PHY(pi),
			SCAN_IN_PROGRESS(wlc->scan),
			PHY_MUTED(pi), wlc->hw->mute_ap_bmp,
			CAL_INPROG_PHY(pi),
			TEMP_INPROG_PHY(pi),
#ifdef WL_AIR_IQ
			wlc_airiq_scan_in_progress(wlc),
#else
			0,
#endif /* WL_AIR_IQ */
			wlc_olpc_eng_has_active_cal(wlc->olpc_info),
			wlc_excursion_active(wlc),
			WLC_IS_CSA_IN_PROGRESS(wlc)));
}

void
ftm_deaf_check(wlc_ftm_info_t *ftm)
{
	uint32 rxstrt;
	ftm_info_cmn_t *cmn = ftm->ftm_cmn;
	uint16 classifier_ctrl = 0;

	phy_info_t *pi = WLC_PI(ftm->wlc);

	rxstrt = wlc_read_shm(ftm->wlc, M_RXSTRT_CNT(ftm->wlc));
	if (rxstrt == cmn->prev_rxstrt) {
		FTM_INFO(("wl%d %s: phy might be deaf \n ",
			FTM_UNIT(ftm), __FUNCTION__));
		classifier_ctrl = phy_utils_read_phyreg(pi,
			ACPHY_ClassifierCtrl(pi));
		if ((classifier_ctrl & 0x3) == 0) {
			FTM_ERR(("wl%d %s: phy is deaf; undeaf now \n ",
				FTM_UNIT(ftm), __FUNCTION__));
			phy_tof_cmd(pi, FALSE, 0);
			FTM_CNT_NOSN(ftm, wd_undeaf);
		}
	}
	cmn->prev_rxstrt = rxstrt;
}
