/*
 * Proxd FTM method implementation - iovar support. See twiki FineTimingMeasurement.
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
 * $Id: ftm_iov.h 846945 2024-10-25 15:13:47Z $
 */

#ifndef _ftm_iov_h
#define _ftm_iov_h

/* packing support  - digest of supported tlvs and pack/unpack state */

/* tlv info for pack/unpack, no unpack callback - its requires more validation, and
 * not necessary to unpack all as a given context may need to look at only few tlvs
 */

typedef void (*ftm_iov_tlv_packer_t)(const ftm_iov_tlv_digest_t *dig,
	uint8 **buf, const uint8 *data, int len);
typedef uint16 (*ftm_iov_tlv_get_len_t)(const ftm_iov_tlv_digest_t *dig,
    const ftm_iov_tlv_dig_info_t *tlv_info);

typedef void (*ftm_iov_tlv_packer_t)(const ftm_iov_tlv_digest_t *dig,
	uint8 **buf, const uint8 *data, int len);
typedef uint16 (*ftm_iov_tlv_get_len_t)(const ftm_iov_tlv_digest_t *dig,
    const ftm_iov_tlv_dig_info_t *tlv_info);

/* tlv info for pack/unpack, no unpack callback - its requires more validation, and
 * not necessary to unpack all as a given context may need to look at only few tlvs
 */
struct ftm_iov_tlv_dig_info {
	uint16			id;		/* tlv id */
	uint16			len;
	int			dig_off;	/* digest offset */
	ftm_iov_tlv_get_len_t	get_len;
	ftm_iov_tlv_packer_t	pack;
};

/* note: because of ROM invalidation and parsing constraints, do not
 * extend the ftm_iov_tlv_config_digest structure. Instead add
 * fields at the end of ftm_iov_tlv_digest with config_ prefix.
 */
struct ftm_iov_tlv_config_digest {
	uint32				*flags; /* global */
	chanspec_t			*chanspec;
	uint32				*tx_power;
	ratespec_t			*ratespec;
	wl_ftm_intvl_t			*burst_duration;
	wl_ftm_intvl_t			*burst_period;
	/* NOTE: the MC parameters ftm_sep and timeout are recycled
	 * as NTB min_delta and max_delta, respectively
	 */
	wl_ftm_intvl_t			*burst_ftm_sep;
	wl_ftm_intvl_t			*burst_timeout;
	uint16				*burst_num_ftm;
	uint16				*num_burst;
	uint16				*ftm_retries;
	wl_ftm_intvl_t			*init_delay;
	wl_proxd_event_mask_t		*event_mask;
	wl_ftm_flags_t			*flags_mask;
	struct ether_addr		*peer_mac;
	uint64				*session_or_type_flags;
	uint64				*session_flags_mask;
	uint32				*debug_mask;
	uint16				*rx_max_burst;	/* limit bursts */
	wl_proxd_avail_t		*avail;		/* local/peer availability */
	wl_proxd_session_id_list_t	*sid_list;
	wl_proxd_ranging_flags_t	*ranging_flags;
	wl_proxd_ranging_flags_t	*ranging_flags_mask;
	uint8				*nan_map_id;
	uint8				*dev_addr;
	uint16				*ftm_req_retries;
	wl_proxd_tpk_t			*tpk_ftm;
	/* session_flags content for output.
	 * input session_flags is a pointer to a consolidation of
	 * common and per-type flags.
	 * In the output case, we need to hold the content of that consolidation
	 * i.e. not its pointer,
	 * within the dig structure itself.
	 */
	uint64                          out_session_or_type_flags;
	uint8				*max_i2r_rep;
	uint8				*max_r2i_rep;
	uint8				*max_i2r_total_ltf;
	uint8				*max_r2i_total_ltf;
	uint8				*max_i2r_sts_leq_80;
	uint8				*max_i2r_sts_gt_80;
	uint8				*max_r2i_sts_leq_80;
	uint8				*max_r2i_sts_gt_80;
	uint8				*format_bw;
	uint8				*ftm_type;
	const uint8			*az_ndp_mcs;
	uint32				out_flags;
};
typedef struct ftm_iov_tlv_config_digest ftm_iov_tlv_config_digest_t;

/* note: because of ROM invalidation and parsing constraints, do not
 * extend the ftm_iov_tlv_out_digest structure. Instead add
 * fields at the end of ftm_iov_tlv_digest with out_ prefix.
 */
struct ftm_iov_tlv_out_digest {
	const ftm_session_t			*info;
	const wl_proxd_ftm_session_info_t	*session_info;
	const wl_proxd_ftm_session_status_t	*session_status;
	const wl_ftm_counters_t			*counters;
	union {
		const wl_proxd_rtt_result_t	*mc;
		const wl_ftm_az_rtt_result_t	*az;
	} rtt_result;
	const uint8				*ftm_req;
	uint16					ftm_req_len;
	uint16					lmr_len;
	const uint8				*lmr;
	const wl_proxd_ranging_info_t		*ranging_info;
	const uint8				*lci_rep;
	uint16					lci_rep_len;
	uint16					civic_rep_len;
	const uint8				*civic_rep;
};

typedef struct ftm_iov_tlv_out_digest ftm_iov_tlv_out_digest_t;
typedef uint16 ftm_tlv_id;

struct ftm_iov_tlv_digest {
	wlc_ftm_info_t			*ftm;
	ftm_session_t			*session;
	uint8				*bss_index;
	struct ether_addr		*bssid;

	/* response context */
	uint16				num_tlvs;
	const uint16			*tlv_ids;	/* in (for is_tlv_supported) and out */
	uint16				next_tlv_idx;
	const ftm_iov_tlv_dig_info_t	*cur_tlv_info;

	/* tlv data - e.g. config, ftm state */
	struct {
		ftm_iov_tlv_config_digest_t	config;	/* in and out */
		ftm_iov_tlv_out_digest_t	out;
	} tlv_data;
	/* tbd lci req, lci, civic loc req, civic loc, avail map */
	/* add additional fields at end */
	uint8				*req_tlvs_end;	/* end of request buffer */
	ftm_tune_params_t		*tune;
	struct ether_addr		*cur_ether_addr; /* source address for Tx */
	wl_ftm_test_mode_t		*test_mode;
	uint8				max_tlv_ids_out_len; /* max length of TLV IDs
							      * in bytes.
							      */
	uint8				tlv_ids_out_len; /* length of the selected IDs
							  * output (in bytes).
							  */
	ftm_tlv_id			*tlv_ids_out;	/* array of selected TLV IDs
							 * for output
							 */
	wl_ftm_type_t			ftm_type;	/* if session is null, used to
							 * to resolve packper/get_len
							 */
	uint8				*config_tf_mac_pad_dur;	/* TF MAC Padding duration */
	wl_ftm_tb_ista_aw_t		*config_tb_ista_aw;	/* TB ISTA AW */
	wl_ftm_az_rtt_sample_t		*az_rtt_sample;		/* az RTT sample */
	union {
		const void		*mc;		/* TBD */
		const wl_ftm_az_counters_t *az;		/* 11az specific session counter */
	} type_cnts;					/* type specific counter */
	const wl_ftm_hal_counters_t	*hal_cnts;	/* HAL counters */
};

/* helper to list tlv ids */
#define ID(A) WL_FTM_TLV_ID_ ## A
#define ID2(A, B) ID(A), ID(B)
#define ID3(A, B, C) ID2(A, B), WL_FTM_TLV_ID_ ## C
#define ID4(A, B, C, D) ID3(A, B, C), WL_FTM_TLV_ID_ ## D

/* packing support */
void ftm_iov_pack_uint8(const ftm_iov_tlv_digest_t *dig, uint8 **buf, const uint8 *data, int len);
void ftm_iov_pack_uint16(const ftm_iov_tlv_digest_t *dig, uint8 **buf, const uint8 *data, int len);
void ftm_iov_pack_uint32(const ftm_iov_tlv_digest_t *dig, uint8 **buf, const uint8 *data, int len);
void ftm_iov_pack_uint64(const ftm_iov_tlv_digest_t *dig, uint8 **buf, const uint8 *data, int len);
void ftm_iov_pack_intvl(const ftm_iov_tlv_digest_t *dig, uint8 **buf, const uint8 *data, int len);
int ftm_iov_pack(wlc_ftm_info_t *ftm, int rsp_max, wl_ftm_tlv_t *rsp_tlvs,
    const uint16 tlv_ids[], int num_tlvs, ftm_iov_tlv_digest_t *dig, int *rsp_len);

int ftm_iov_parse_intvl(const void *arg, wl_ftm_intvl_t *intvl);

/* unpacking support */
int ftm_iov_unpack(wlc_ftm_info_t *ftm, const wl_ftm_tlv_t *tlvs, int tlvs_len,
	ftm_iov_tlv_digest_t *dig, wlc_bsscfg_t **bsscfg);

int
ftm_iov_session_config_from_dig(wlc_ftm_info_t *ftm,
	ftm_session_t *sn, ftm_iov_tlv_digest_t *dig);

#endif /* _ftm_iov_h */
