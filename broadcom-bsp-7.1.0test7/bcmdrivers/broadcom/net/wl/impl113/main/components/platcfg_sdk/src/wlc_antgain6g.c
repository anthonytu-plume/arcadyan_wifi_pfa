/*
 * Basic module to handle 6GHz antenna gain.  MSF binary processing for antenna
 * gain data of 6GHz frequency subbands.  Stores the information and provides
 * query APIs to access the data.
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
 */

#ifndef WL_ANTGAIN6G
#error "WL_ANTGAIN6G must be defined for wlc_antgain6g.c"
#endif /* !WL_ANTGAIN6G */

#ifndef WL_PLATCFG
#error "WL_PLATCFG must be defined for WLC_ANTGAIN6G"
#endif /* !WL_PLATCFG */

#ifndef WL_ANTGAIN6G_ROUTER
#ifndef WL_SP6G
#error "WL_SP6G must be defined for WLC_ANTGAIN6G"
#endif /* !WL_SP6G */
#endif /* !WL_ANTGAIN6G_ROUTER */

#include <typedefs.h>
#include <wlc.h>
#include <wlc_antgain6g.h>
#include <wlc_platcfg.h>
#ifdef WL_ANTGAIN6G_ROUTER
#include <bcmstdlib_s.h>
#include <bcmendian.h>
#include <bcmtlv.h>
#endif /* WL_ANTGAIN6G_ROUTER */

/* ===== constant and macro definitions  ====== */
#define ANTG_HDR_MAG		"ATGN"
#define ANTG_HDR_MAG_LEN	4u
#define ANTG_HDR_STR_LEN	64u
#ifdef WL_ANTGAIN6G_SUBBANDS_3
#define ANTG_NUM_SUBBANDS	3u
#else
#define ANTG_NUM_SUBBANDS	6u
#endif /* WL_ANTGAIN6G_SUBBANDS_3 */
#define ANTG_NUM_TLVS_VER	2u
#define ANTG_QDB_CONV_FACTOR	25
#define ANTG_MAX		127
#define ANTG_MIN		-128
#define ANTG_BIN_V2		2u
#define ANTG_BIN_V3		3u

/* Access doesn't have object registry */
#ifndef WL_ANTGAIN6G_ROUTER
/* for Mobility */
#define OBJ_REG_GET(objr, key)          obj_registry_get(objr, key)
#define OBJ_REG_SET(objr, key, pcfi)    obj_registry_set(objr, key, pcfi)
#define OBJ_REG_REF(objr, key)          obj_registry_ref(objr, key)
#define OBJ_REG_UNREF(objr, key)        obj_registry_unref(objr, key)
#else
/* for Access */
#define OBJ_REG_GET(objr, key)          NULL
#define OBJ_REG_SET(objr, key, pcfi)    0
#define OBJ_REG_REF(objr, key)          0
#define OBJ_REG_UNREF(objr, key)        0
#endif /* !WL_ANTGAIN6G_ROUTER */

#ifdef WL_ANTGAIN6G_4X4
/* Currently v2 is for Mobility and v3 is for Access. */
#define WL_ANTG_MAX_ANTS                WL_ANTG_MAX_ANTS_V3
#define ANTG_BIN_VERSION		ANTG_BIN_V3
#else
#define WL_ANTG_MAX_ANTS                WL_ANTG_MAX_ANTS_V2
#define ANTG_BIN_VERSION		ANTG_BIN_V2
#endif /* WL_ANTGAIN6G_4X4 */

/* ===== structure definitions ====== */
enum {
	ANTGAIN_TLV_6G_VALUES	= 0u,
	ANTGAIN_TLV_EOF		= 1u,
	ANTGAIN_TLV_LAST
};

#ifndef WL_ANTGAIN6G_4X4
/* info common to all slices */
typedef struct antgain6g_file_hdr {
	char    mag[ANTG_HDR_MAG_LEN];          /* "ATGN" */
	uint16  version;                        /* antgain binary version */
	uint16  flags;                          /* flags */
	char    title[ANTG_HDR_STR_LEN];        /* source file title */
	char    creation[ANTG_HDR_STR_LEN];     /* binary creation date/time */
} antgain6g_file_hdr_t;

/* version 2 is for Mobility */
typedef struct antgain6g_dataset_v2 {
	uint16	start_freq;			/* in MHz */
	uint16	end_freq;			/* in MHz */
	int16	corr_gain;			/* directional gain of correlated signals (dBi),
						 * calculated from antenna gain, and scaled to
						 * 100x to avoid float
						 */
	int16	uncorr_gain;			/* same as above, for uncorrelated signals */
	int16	ag_val[WL_ANTG_MAX_ANTS];	/* individual antenna gain, scaled to 100x */
	int8	corr_qdb;			/* corr_gain rounded down to nearest qdBi */
	int8	uncorr_qdb;			/* same as above, for uncorrelated signals */
	int8	ag_qdb[WL_ANTG_MAX_ANTS];	/* same as above, for individual antenna gain */
} antgain6g_dataset_t;
#else
/* same as the header of Mobility but num_ants is added */
typedef struct antgain6g_file_hdr {
	char    mag[ANTG_HDR_MAG_LEN];          /* "ATGN" */
	uint16  version;                        /* antgain binary version */
	uint16  flags;                          /* flags */
	char    title[ANTG_HDR_STR_LEN];        /* source file title */
	char    creation[ANTG_HDR_STR_LEN];     /* binary creation date/time */
	uint16  num_ants;			/* the number of antennas */
} antgain6g_file_hdr_t;

/* version 3 is for Access */
typedef struct antgain6g_dataset_v3 {
	uint16  start_freq;
	uint16  end_freq;
	int16   corr_gain[WL_ANTG_MAX_ANTS - 1];
	int16   uncorr_gain[WL_ANTG_MAX_ANTS - 1];
	int16   ag_val[WL_ANTG_MAX_ANTS];
	int8    corr_qdb[WL_ANTG_MAX_ANTS - 1];
	int8    uncorr_qdb[WL_ANTG_MAX_ANTS - 1];
	int8    ag_qdb[WL_ANTG_MAX_ANTS];
	int16	num_ants;
} antgain6g_dataset_t;
#endif /* !WL_ANTGAIN6G_4X4 */

typedef struct antgain6g_info {
	wlc_info_t		*wlc;		/* main wlc ptr */
	uint32			dl_status;	/* segment download status */
	antgain6g_file_hdr_t	*file_hdr;	/* file header */
	antgain6g_dataset_t	*antgain;	/* list of antgain sets */
} antgain6g_info_t;

/* private module info - used by only attach/detach */
struct wlc_antgain6g_info {
	wlc_info_t		*wlc;	/* back ptr to wlc */
	antgain6g_info_t	*ag6i;	/* common info between slices */
};

/* ===== function declarations ====== */
static int antgain6g_dump_data(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen);
static int antgain6g_get_dload_status(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen);
static int antgain6g_get_ver(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen);
static uint32 antgain6g_parse_blob(void *ctx, wlc_blob_segment_t *segment);

/* ===== function definitions  ====== */
/* module attach function */
wlc_antgain6g_info_t *
BCMATTACHFN(wlc_antgain6g_attach)(wlc_info_t *wlc)
{
	wlc_antgain6g_info_t *antgain6g;
	antgain6g_info_t *ag6i;
	bool init_req = FALSE;
	int err_at;

	/* allocate antgain6g module info structure */
	antgain6g = MALLOCZ(wlc->osh, sizeof(*antgain6g));
	if (antgain6g == NULL) {
		err_at = -10;
		goto fail;
	}
	antgain6g->wlc = wlc;

	/* allocate antgain6g common info structure */
	ag6i = (antgain6g_info_t *)OBJ_REG_GET(wlc->objr,
		OBJR_ANTGAIN6G_INFO);
	if (ag6i == NULL) {
		ag6i = MALLOCZ(wlc->pub->osh, sizeof(*ag6i));
		if (ag6i == NULL) {
			err_at = -20;
			goto fail;
		}
		(void)OBJ_REG_SET(wlc->objr, OBJR_ANTGAIN6G_INFO, ag6i);
		ag6i->wlc = wlc;
		init_req = TRUE;
	}

	/* update registry entry ref count and store ag6i pointer */
	(void)OBJ_REG_REF(wlc->objr, OBJR_ANTGAIN6G_INFO);
	antgain6g->ag6i = ag6i;

	/* allocate, initialize antgain6g common info structure */
	if (init_req) {
		wlc_platcfg_cb_fns_t cb_fns = {0};
		ag6i->dl_status = DLOAD_STATUS_NOT_LOADED;
		antgain6g_file_hdr_t *hdr;
		antgain6g_dataset_t *ag_list;

		/* alloc file header */
		hdr = MALLOCZ(wlc->osh, sizeof(*hdr));
		if (hdr == NULL) {
			err_at = -30;
			goto fail;
		}
		ag6i->file_hdr = hdr;

		/* alloc antgain list */
		ag_list = MALLOCZ(wlc->osh, sizeof(*ag_list) * ANTG_NUM_SUBBANDS);
		if (ag_list == NULL) {
			err_at = -40;
			goto fail;
		}
		ag6i->antgain = ag_list;

		/* assign cb fns and register with platcfg module */
		cb_fns.dump_data = antgain6g_dump_data;
		cb_fns.get_dload_status = antgain6g_get_dload_status;
		cb_fns.get_ver = antgain6g_get_ver;
		cb_fns.parse_blob_seg = antgain6g_parse_blob;

		if (wlc_platcfg_register_mod(wlc, (void *)ag6i,
				WL_PLATCFG_SEGTYPE_ANTGAIN, cb_fns) != BCME_OK) {
			err_at = -50;
			goto fail;
		}
	}

	/* set feature flag, to be used in enab macro */
	wlc->pub->cmn->_antgain6g = TRUE;

	return antgain6g;

fail:
	WL_ERROR(("wl%d: wlc_antgain6g_attach failed, err at %d\n",
		wlc->pub->unit, err_at));
	MODULE_DETACH(antgain6g, wlc_antgain6g_detach);
	return NULL;
}

/* antgain6g module detach function */
void
BCMATTACHFN(wlc_antgain6g_detach)(wlc_antgain6g_info_t *antgain6g)
{
	antgain6g_info_t *ag6i;
	wlc_info_t *wlc;

	if (antgain6g == NULL) {
		return;
	}

	ag6i = antgain6g->ag6i;
	wlc = antgain6g->wlc;

	/* tear down ag6i common info structure */
	if (ag6i) {
		(void)wlc_platcfg_unregister_mod(wlc, WL_PLATCFG_SEGTYPE_ANTGAIN);

		if (ag6i->antgain) {
			MFREE(wlc->osh, ag6i->antgain, sizeof(*ag6i->antgain) *
				ANTG_NUM_SUBBANDS);
			ag6i->antgain = NULL;
		}

		if (ag6i->file_hdr) {
			MFREE(wlc->osh, ag6i->file_hdr, sizeof(*ag6i->file_hdr));
			ag6i->file_hdr = NULL;
		}

		if (OBJ_REG_UNREF(wlc->objr, OBJR_ANTGAIN6G_INFO) == 0) {
			(void)OBJ_REG_SET(wlc->objr, OBJR_ANTGAIN6G_INFO, NULL);
			MFREE(wlc->osh, ag6i, sizeof(*ag6i));
			antgain6g->ag6i = NULL;
		}
	}

	MFREE(wlc->osh, antgain6g, sizeof(*antgain6g));
	return;
}

static int
antgain6g_dump_data(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen)
{
	antgain6g_info_t *ag6i = (antgain6g_info_t *)ctx;
	antgain6g_dataset_t *dataset = ag6i->antgain;
	wl_antgain6g_datalist_t *list = NULL;
	wl_antgain6g_data_t *antgain;
	uint16 list_len = ANTG_NUM_SUBBANDS * sizeof(*antgain) + sizeof(*list);
	uint16 tot_len = bcm_xtlv_size_for_data(list_len, BCM_XTLV_OPTION_ALIGN32);
	int err = BCME_OK;

	if (ag6i->dl_status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
		err = BCME_NOTFOUND;
		goto done;
	}

	if (*olen < tot_len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	list = MALLOCZ(ag6i->wlc->osh, list_len);
	if (list == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	antgain = (wl_antgain6g_data_t*)list->antg;

	for (uint i = 0; i < ANTG_NUM_SUBBANDS; i++) {
		antgain->start_freq = dataset->start_freq;
		antgain->end_freq = dataset->end_freq;

#ifndef WL_ANTGAIN6G_4X4
		antgain->corr_gain = dataset->corr_gain;
		antgain->uncorr_gain = dataset->uncorr_gain;

		for (uint j = 0; j < WL_ANTG_MAX_ANTS; j++) {
			antgain->ag_val[j] = dataset->ag_val[j];
		}
#else
		antgain->num_ants = dataset->num_ants;

		for (uint a = 0; a < antgain->num_ants - 1; a++) {
			antgain->corr_gain[a] = dataset->corr_gain[a];
			antgain->uncorr_gain[a] = dataset->uncorr_gain[a];
		}

		for (uint j = 0; j < antgain->num_ants; j++) {
			antgain->ag_val[j] = dataset->ag_val[j];
		}
#endif /* !WL_ANTGAIN6G_4X4 */
		list->n_antg++;
		dataset++;
		antgain++;
	}

	bcm_xtlv_pack_xtlv((bcm_xtlv_t *)obuf, WL_PLATCFG_XTLV_DUMP_ANTGAIN,
		list_len, (const uint8 *)list,
		BCM_XTLV_OPTION_ALIGN32);

	*olen = tot_len;
done:
	if (err != BCME_OK) {
		*olen = 0;
	}
	if (list) {
		MFREE(ag6i->wlc->osh, list, list_len);
	}
	return err;
}

static int
antgain6g_get_dload_status(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen)
{
	antgain6g_info_t *ag6i = (antgain6g_info_t *)ctx;
	wl_platcfg_seg_status_t *seg_status = (wl_platcfg_seg_status_t*)obuf;

	if (*olen < sizeof(*seg_status)) {
		*olen = 0;
		return BCME_BUFTOOSHORT;
	}
	seg_status->type = WL_PLATCFG_SEGTYPE_ANTGAIN;
	seg_status->status = ag6i->dl_status;
	*olen = sizeof(*seg_status);
	return BCME_OK;
}

static int
antgain6g_get_ver(void *ctx, uint32 seg_type, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	antgain6g_info_t *ag6i = (antgain6g_info_t *)ctx;
	wl_platcfg_seg_metadata_t *mdata = NULL;
	uint8 *ptlv;
	uint16 tlv_len = bcm_xtlv_size_for_data(ANTG_HDR_STR_LEN,
		BCM_XTLV_OPTION_ALIGN32);
	uint16 mdata_len = sizeof(*mdata) + (tlv_len * ANTG_NUM_TLVS_VER);
	uint16 tot_len = bcm_xtlv_size_for_data(mdata_len, BCM_XTLV_OPTION_ALIGN32);

	if (ag6i->dl_status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
		err = BCME_NOTFOUND;
		goto done;
	}

	if (*olen < tot_len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	mdata = MALLOCZ(ag6i->wlc->osh, mdata_len);
	if (mdata == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	mdata->type = WL_PLATCFG_SEGTYPE_ANTGAIN;
	mdata->n_tlv = ANTG_NUM_TLVS_VER;
	mdata->format = ag6i->file_hdr->version;

	ptlv = mdata->tlv;
	bcm_xtlv_pack_xtlv((bcm_xtlv_t *)ptlv, WL_PLATCFG_XTLV_SEG_TITLE,
		ANTG_HDR_STR_LEN, (const uint8 *)&ag6i->file_hdr->title,
		BCM_XTLV_OPTION_ALIGN32);
	ptlv += tlv_len;

	bcm_xtlv_pack_xtlv((bcm_xtlv_t *)ptlv, WL_PLATCFG_XTLV_SEG_CREATION,
		ANTG_HDR_STR_LEN, (const uint8 *)&ag6i->file_hdr->creation,
		BCM_XTLV_OPTION_ALIGN32);

	bcm_xtlv_pack_xtlv((bcm_xtlv_t *)obuf, WL_PLATCFG_XTLV_SEG_METADATA,
		mdata_len, (const uint8 *)mdata,
		BCM_XTLV_OPTION_ALIGN32);

	*olen = tot_len;
done:
	if (err != BCME_OK) {
		*olen = 0;
	}
	if (mdata) {
		MFREE(ag6i->wlc->osh, mdata, mdata_len);
	}
	return BCME_OK;
}

static int
antgain6g_validate_blob_hdr(antgain6g_info_t *ag6i, const wlc_blob_segment_t *segment)
{
	antgain6g_file_hdr_t *hdr = (antgain6g_file_hdr_t *)segment->data;
	int err = BCME_OK;

	if (segment->type != WL_PLATCFG_SEGTYPE_ANTGAIN) {
		ASSERT(0);
		err = BCME_UNSUPPORTED;
	} else if (segment->length < sizeof(*hdr)) {
		err = BCME_BUFTOOSHORT;
	} else if (memcmp(hdr->mag, ANTG_HDR_MAG, ANTG_HDR_MAG_LEN) != 0) {
		err = BCME_ERROR;
	} else if (hdr->version != ANTG_BIN_VERSION) {
		err = BCME_VERSION;
	}
#ifdef WL_ANTGAIN6G_4X4
	else if (hdr->num_ants > WL_ANTG_MAX_ANTS ||
			hdr->num_ants < 2) {
		err = BCME_BADOPTION;
	}
#endif /* WL_ANTGAIN6G_4X4 */

	if (err) {
		WL_ERROR(("antgain6g_validate_blob: malformed blob, err %d\n", err));
	}
	return err;
}

/* convert gain value to qdb for use in accessor functions;
 * input is in dB scaled to 100x to avoid float type
 */
static int
antgain6g_calc_qdb(int16 scaled_db, int8 *qdb)
{
	/* if remainder, then round up to the next highest qdB */
	int16 val = (scaled_db / ANTG_QDB_CONV_FACTOR) + (scaled_db > 0 &&
		scaled_db % ANTG_QDB_CONV_FACTOR ? 1 : 0);

	/* verify gain value is within range of int8 */
	if (val > ANTG_MAX || val < ANTG_MIN) {
		return BCME_ERROR;
	} else {
		*qdb = (int8)val;
		return BCME_OK;
	}
}

static uint32
antgain6g_parse_blob(void *ctx, wlc_blob_segment_t *segment)
{
	antgain6g_info_t *ag6i = (antgain6g_info_t *)ctx;
	antgain6g_dataset_t *dataset = ag6i->antgain;
	antgain6g_file_hdr_t *hdr = (antgain6g_file_hdr_t *)segment->data;
	bcm_xtlv_t *tlv;
	int buf_len;
	uint32 dl_status = DLOAD_STATUS_DOWNLOAD_SUCCESS;
	uint8 sets = 0;
	uint num_ants = WL_ANTG_MAX_ANTS;

	if (antgain6g_validate_blob_hdr(ag6i, segment) != BCME_OK) {
		dl_status = DLOAD_STATUS_SEG_MALFORMED_HDR;
		goto done;
	}

	/* invalidate current header and antenna gain data */
	bzero(ag6i->file_hdr, sizeof(*ag6i->file_hdr));
	bzero(ag6i->antgain, sizeof(*ag6i->antgain) * ANTG_NUM_SUBBANDS);

	/* store new info */
	(void)memcpy_s(ag6i->file_hdr, sizeof(*ag6i->file_hdr), hdr, sizeof(*hdr));

	tlv = (bcm_xtlv_t *)((uint8 *)segment->data + sizeof(*hdr));
	buf_len = segment->length - sizeof(*hdr);

	for (; tlv && dl_status == DLOAD_STATUS_DOWNLOAD_SUCCESS;
			tlv = (bcm_next_xtlv(tlv, &buf_len, BCM_XTLV_OPTION_ALIGN32))) {
		if (tlv->len > buf_len) {
			dl_status = DLOAD_STATUS_SEG_BADLEN;
			break;
		}

		switch (BCM_XTLV_ID(tlv)) {
		case ANTGAIN_TLV_6G_VALUES:
			if (sets >= ANTG_NUM_SUBBANDS) {
				dl_status = DLOAD_STATUS_ANTG_SET_NUM;
				break;
			}
			(void)memcpy_s(dataset, OFFSETOF(antgain6g_dataset_t, corr_qdb),
				tlv->data, tlv->len);
#ifdef WL_ANTGAIN6G_4X4
			num_ants = dataset->num_ants = hdr->num_ants;

			for (uint c = 0; c < num_ants - 1; c++) {
				if (antgain6g_calc_qdb(dataset->corr_gain[c],
					&dataset->corr_qdb[c]) != BCME_OK) {
					dl_status = DLOAD_STATUS_ANTG_OUT_OF_RANGE;
					break;
				}

				if (antgain6g_calc_qdb(dataset->uncorr_gain[c],
					&dataset->uncorr_qdb[c]) != BCME_OK) {
					dl_status = DLOAD_STATUS_ANTG_OUT_OF_RANGE;
					break;
				}
			}
#else
			if (antgain6g_calc_qdb(dataset->corr_gain,
					&dataset->corr_qdb) != BCME_OK) {
				dl_status = DLOAD_STATUS_ANTG_OUT_OF_RANGE;
				break;
			}
			if (antgain6g_calc_qdb(dataset->uncorr_gain,
				&dataset->uncorr_qdb) != BCME_OK) {
				dl_status = DLOAD_STATUS_ANTG_OUT_OF_RANGE;
				break;
			}
#endif /* WL_ANTGAIN6G_4X4 */

			for (uint i = 0; i < num_ants; i++) {
				if (antgain6g_calc_qdb(dataset->ag_val[i],
						&dataset->ag_qdb[i]) != BCME_OK) {
					dl_status = DLOAD_STATUS_ANTG_OUT_OF_RANGE;
					break;
				}
			}
			dataset++;
			sets++;
			break;
		case ANTGAIN_TLV_EOF:
			/* verify this is the last TLV */
			if (buf_len != BCM_XTLV_HDR_SIZE) {
				dl_status = DLOAD_STATUS_BLOB_FORMAT;
			}
			break;
		default:
			dl_status = DLOAD_STATUS_SEG_MALFORMED_DATA;
			break;
		}
	}

	if (dl_status == DLOAD_STATUS_DOWNLOAD_SUCCESS &&
			sets != ANTG_NUM_SUBBANDS) {
		dl_status = DLOAD_STATUS_ANTG_SET_NUM;
	}

done:
	ag6i->dl_status = dl_status;
	return dl_status;
}

static int8
antgain6g_get_1chain_dir_gain(antgain6g_info_t *ag6i, antgain6g_dataset_t *dataset)
{
	int8 dg = dataset->ag_qdb[0];
	int16 max_ants;

#ifndef WL_ANTGAIN6G_4X4
	max_ants = WL_ANTG_MAX_ANTS;
#else
	max_ants = dataset->num_ants;
#endif /* !WL_ANTGAIN6G_4X4 */

	for (uint i = 1; i < max_ants; i++) {
		if (dg < dataset->ag_qdb[i]) {
			dg = dataset->ag_qdb[i];
		}
	}
	return dg;
}

/* provide directional gain values (in qdb) for the given chanspec
 *   - 1-chain directional gain
 *   - 2/3/4-chain directional gain
 *	 - if WL_ANTGAIN6G_4X4 is defined, 3/4-chain dir gain can be available
 *       - correlated tx signal: CDD or TXBF rates
 *       - uncorrelated tx signal: all other rates
 * directional gain, calculated from antenna gain, is applied to AP TPE values to
 * get the total transmit power limit
 */
int
wlc_antgain6g_get_dir_gain_qdb(wlc_info_t *wlc, chanspec_t chanspec,
	wlc_antgain6g_dir_gain_t *dg_qdb)
{
	int freq;
	antgain6g_info_t *ag6i = wlc->antgain6g->ag6i;
	antgain6g_dataset_t *dataset;

	if (!CHSPEC_IS6G(wlc->chanspec) ||
		ag6i->dl_status != DLOAD_STATUS_DOWNLOAD_SUCCESS ||
		dg_qdb == NULL) {
		return BCME_BADARG;
	}

	freq = wf_channel2mhz(CHSPEC_CHANNEL(chanspec), WF_CHAN_FACTOR_6_G);

	for (uint i = 0; i < ANTG_NUM_SUBBANDS; i++) {
		dataset = &ag6i->antgain[i];
		if (freq >= dataset->start_freq &&
			(freq < dataset->end_freq)) {
			dg_qdb->dg1chain = antgain6g_get_1chain_dir_gain(ag6i, dataset);
#ifndef WL_ANTGAIN6G_4X4
			dg_qdb->dg2chain_corr = dataset->corr_qdb;
			dg_qdb->dg2chain_uncorr = dataset->uncorr_qdb;
#else
			dg_qdb->num_ants = dataset->num_ants;
			for (uint a = 0; a < dataset->num_ants - 1; a++) {
				dg_qdb->dgchains_corr[a] = dataset->corr_qdb[a];
				dg_qdb->dgchains_uncorr[a] = dataset->uncorr_qdb[a];
			}
#endif /* !WL_ANTGAIN6G_4X4 */
			return BCME_OK;
		}
	}

#ifdef WL_ANTGAIN6G_ROUTER
	WL_ERROR(("%s: wl%d: dir gain for freq %d not in dataset\n", __FUNCTION__,
		wlc->pub->unit, freq));
#else
	ASSERT(0);
#endif /* WL_ANTGAIN6G_ROUTER */

	return BCME_ERROR;
}

/* return TRUE if antenna gain data is downloaded, else FALSE */
bool
wlc_antgain6g_data_loaded(wlc_info_t *wlc)
{
	return (wlc->antgain6g->ag6i->dl_status == DLOAD_STATUS_DOWNLOAD_SUCCESS);
}

#ifdef WL_ANTGAIN6G_ROUTER
int
wlc_antgain6g_get_dir_gain_qdb_for_txchain(wlc_info_t *wlc, chanspec_t chanspec,
	bool correlated, uint8 txchains)
{
	int8 dir_gain = 0;
	wlc_antgain6g_dir_gain_t dg = {0, };

	if (wlc_antgain6g_get_dir_gain_qdb(wlc, chanspec, &dg) == BCME_OK) {
		switch (txchains) {
		case WL_TX_CHAINS_1:
			dir_gain = dg.dg1chain;
			break;
		case WL_TX_CHAINS_2:
			dir_gain = correlated ? dg.dgchains_corr[0] : dg.dgchains_uncorr[0];
			break;
		case WL_TX_CHAINS_3:
			dir_gain = correlated ? dg.dgchains_corr[1] : dg.dgchains_uncorr[1];
			break;
		case WL_TX_CHAINS_4:
			dir_gain = correlated ? dg.dgchains_corr[2] : dg.dgchains_uncorr[2];
			break;
		default:
			WL_ERROR(("%s: error unsupported tx chain %d\n", __FUNCTION__, txchains));
			ASSERT(0);
		        break;
		}
	}
	return dir_gain;
}
#endif /* WL_ANTGAIN6G_ROUTER */
