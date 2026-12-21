/*
 * Platform parameters configuration (platcfg) feature implementation.  Main purpose
 * is to handle download and processing of data blob containing platform-specific parameters.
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

#ifndef WL_PLATCFG
#error "WL_PLATCFG must be defined for wlc_platcfg.c"
#endif /* !WL_PLATCFG */

#include <bcmiov.h>
#include <typedefs.h>
#include <wlc.h>
#include <wlc_msfblob.h>
#include <wlc_platcfg.h>
#ifdef WL_PLATCFG_ROUTER
#include <bcmdefs.h>
#include <bcmstdlib_s.h>
#include <bcmendian.h>
#include <bcmtlv.h>
#include <bcmiov.h>
#include <bcmdevs.h>
#endif /* WL_PLATCFG_ROUTER */

/* ===== constant and macro definitions  ====== */
#define PLATCFG_CMD_TBL_SZ(table)	(sizeof(table) / sizeof(*table))
#define PLATCFG_IOV_MAX_REGS		1u
#ifndef WL_PLATCFG_ROUTER
#define PLATCFG_MIN_SEGMENTS		2u
#else
#define	PLATCFG_MIN_SEGMENTS		1u
#endif /* WL_PLATCFG_ROUTER */
#define PLATCFG_MAX_REG			1u
#define PLATCFG_MAX_DLOAD_LEN		1500u

/* Access doesn't have object registry */
#ifndef WL_PLATCFG_ROUTER
/* for Mobility */
#define OBJ_REG_GET(objr, key)		obj_registry_get(objr, key)
#define OBJ_REG_SET(objr, key, pcfi)	obj_registry_set(objr, key, pcfi)
#define OBJ_REG_REF(objr, key)		obj_registry_ref(objr, key)
#define OBJ_REG_UNREF(objr, key)	obj_registry_unref(objr, key)
#else
/* for Access */
#define OBJ_REG_GET(objr, key)		NULL
#define OBJ_REG_SET(objr, key, pcfi)	0
#define OBJ_REG_REF(objr, key)		0
#define OBJ_REG_UNREF(objr, key)	0
#endif /* !WL_PLATCFG_ROUTER */

/* ===== structure definitions ====== */
/* callback pointers and info from registering module  */
typedef struct platcfg_reg_mod {
	void			*ctx;		/* context */
	uint32			seg_type;	/* segment type */
	wlc_platcfg_cb_fns_t	cb_fns;		/* callback functions */
} platcfg_reg_mod_t;

/* info common to all slices */
typedef struct platcfg_info {
	wlc_info_t		*wlc;		/* main wlc ptr */
	bcm_iov_parse_context_t *iov_ctx;	/* iovar parse context */
	wlc_blob_info_t		*wbi;		/* blob info */
	uint32			dl_status;	/* blob download status */
	platcfg_reg_mod_t	*reg_mods;	/* array of registered modules */
} platcfg_info_t;

/* private module info - used by only attach/detach */
struct wlc_platcfg_info {
	wlc_info_t	*wlc;	/* back ptr to wlc */
	platcfg_info_t	*pcfi;	/* common info between slices */
};

/* ===== function declarations ====== */
static platcfg_reg_mod_t* pcf_get_reg_mod_by_type(platcfg_info_t *pcfi, uint32 type);
static int pcf_doiovar(void *ctx, uint32 actionid, void *params, uint plen, void *arg,
	uint alen, uint vsize, struct wlc_if *wlcif);

/* wrappers for iovar subcmd parsing */
static int pcf_iov_cmd_validate(const bcm_iov_cmd_digest_t *dig, uint32 actionid,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int pcf_iov_get_digest_cb(void *ctx, bcm_iov_cmd_digest_t **dig);
static void *pcf_iov_parse_alloc(void *ctx, uint size);
static void pcf_iov_parse_free(void *ctx, void *buf, uint size);

/* iovar handlers */
static int pcf_iov_dump_data(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int pcf_iov_get_blob_ver(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int pcf_iov_get_dload_status(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int pcf_iov_get_ver(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int pcf_iov_download(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);

/* ===== iovar declarations ===== */
enum {
	IOV_PLATCFG	= 0u,
	IOV_LAST
};

static const bcm_iovar_t platcfg_iovars[] = {
	{"platcfg", IOV_PLATCFG, 0, 0, IOVT_BUFFER, 0},
	{NULL, 0, 0, 0, 0, 0 }
};

#ifndef WL_PLATCFG_ROUTER
/* for Mobility */
static const bcm_iov_cmd_info_t BCMRAMDATA(platcfg_subcmds[]) = {
#else
/* for router platform */
static const bcm_iov_cmd_info_t platcfg_subcmds[] = {
#endif /* !WL_PLATCFG_ROUTER */
	{WL_PLATCFG_CMD_BLOB_VER_V2, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, pcf_iov_get_blob_ver, NULL, 0,
	0, 0, 0, 0
	},
	{WL_PLATCFG_CMD_DLOAD, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, NULL, pcf_iov_download, 0,
	sizeof(wl_platcfg_dload_t), PLATCFG_MAX_DLOAD_LEN, 0, 0
	},
	{WL_PLATCFG_CMD_DLOAD_STATUS, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, pcf_iov_get_dload_status, NULL, 0,
	0, 0, 0, 0
	},
#ifndef WL_PLATCFG_4X4
	{WL_PLATCFG_CMD_DUMP_DATA_V2, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, pcf_iov_dump_data, NULL, 0,
	0, 0, 0, 0
	},
#else
	{WL_PLATCFG_CMD_DUMP_DATA_V3, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, pcf_iov_dump_data, NULL, 0,
	0, 0, 0, 0
	},
#endif /* !WL_PLATCFG_4X4 */
	{WL_PLATCFG_CMD_VER, BCM_IOV_CMD_FLAG_NONE, 0, BCM_XTLV_OPTION_ALIGN32,
	pcf_iov_cmd_validate, pcf_iov_get_ver, NULL, 0,
	0, 0, 0, 0
	}
};

/* ===== function definitions  ====== */
/* module attach function */
wlc_platcfg_info_t *
BCMATTACHFN(wlc_platcfg_attach)(wlc_info_t *wlc)
{
	wlc_platcfg_info_t *platcfg;
	platcfg_info_t *pcfi;
	bool init_req = FALSE;
	int err_at;

	/* allocate platcfg module info structure */
	platcfg = MALLOCZ(wlc->osh, sizeof(*platcfg));
	if (platcfg == NULL) {
		err_at = -10;
		goto fail;
	}
	platcfg->wlc = wlc;

	/* allocate platcfg common info structure */
	pcfi = (platcfg_info_t *)OBJ_REG_GET(wlc->objr, OBJR_PLATCFG_INFO);
	if (pcfi == NULL) {
		pcfi = MALLOCZ(wlc->pub->osh, sizeof(*pcfi));
		if (pcfi == NULL) {
			err_at = -20;
			goto fail;
		}
		(void)OBJ_REG_SET(wlc->objr, OBJR_PLATCFG_INFO, pcfi);
		pcfi->wlc = wlc;
		init_req = TRUE;
	}
	/* update registry entry ref count and store pcfi pointer */
	(void)OBJ_REG_REF(wlc->objr, OBJR_PLATCFG_INFO);
	platcfg->pcfi = pcfi;

	/* allocate, initialize platcfg common info structure */
	if (init_req) {
		bcm_iov_parse_config_t parse = {0};
		bcm_iov_parse_context_t *parse_ctx = NULL;
		wlc_blob_info_t *wbi;
		platcfg_reg_mod_t *mod;

		/* create iovar parse context */
		parse.alloc_fn	= (bcm_iov_malloc_t)pcf_iov_parse_alloc;
		parse.free_fn	= (bcm_iov_free_t)pcf_iov_parse_free;
		parse.dig_fn	= (bcm_iov_get_digest_t)pcf_iov_get_digest_cb;
		parse.max_regs	= PLATCFG_IOV_MAX_REGS;
		parse.alloc_ctx = pcfi;
		if (bcm_iov_create_parse_context(&parse, &parse_ctx) != BCME_OK) {
			err_at = -30;
			goto fail;
		}
		pcfi->iov_ctx = parse_ctx;

		/* register sub commands */
		if (bcm_iov_register_commands(pcfi->iov_ctx, pcfi, &platcfg_subcmds[0],
				(size_t)PLATCFG_CMD_TBL_SZ(platcfg_subcmds),
				NULL, 0) != BCME_OK) {
			err_at = -40;
			goto fail;
		}

		/* create blob info structure */
#ifndef WL_PLATCFG_ROUTER
		/* for Mobility */
		wbi = wlc_blob_attach(wlc->osh);
#else
		/* for router platform */
		wbi = wlc_blob_attach(wlc);
#endif /* !WL_PLATCFG_ROUTER */
		if (wbi == NULL) {
			MODULE_DETACH(wbi, wlc_blob_detach);
		}
		pcfi->wbi = wbi;

		/* allocate reg module info array */
		mod = MALLOCZ(pcfi->wlc->osh, sizeof(*mod) * PLATCFG_MAX_REG);
		if (mod == NULL) {
			err_at = -50;
			goto fail;
		}
		pcfi->reg_mods = mod;

		/* initialize other parameters */
		pcfi->dl_status = DLOAD_STATUS_NOT_LOADED;
	}

	/* register module up/down fcns, watchdog, and iovar callbacks */
	if (wlc_module_register(wlc->pub, platcfg_iovars, "platcfg",
			(void*)pcfi, pcf_doiovar, NULL, NULL, NULL)) {
		err_at = -50;
		goto fail;
	}

	/* set feature flag, to be used in PLATCFG_ENAB macro */
	wlc->pub->cmn->_platcfg = TRUE;
	return platcfg;
fail:
	WL_ERROR(("wl%d: wlc_platcfg_attach failed, err at %d\n",
		wlc->pub->unit, err_at));
	MODULE_DETACH(platcfg, wlc_platcfg_detach);
	return NULL;
}

/* platcfg module detach function */
void
BCMATTACHFN(wlc_platcfg_detach)(wlc_platcfg_info_t *platcfg)
{
	platcfg_info_t *pcfi;
	wlc_info_t *wlc;

	if (platcfg == NULL) {
		return;
	}

	pcfi = platcfg->pcfi;
	wlc = platcfg->wlc;

	/* tear down pcfi common info structure */
	if (pcfi) {
		(void)wlc_module_unregister(wlc->pub, "platcfg", pcfi);

		MODULE_DETACH(pcfi->wbi, wlc_blob_detach);

		if (pcfi->reg_mods) {
			MFREE(wlc->osh, pcfi->reg_mods,
				sizeof(*pcfi->reg_mods) * PLATCFG_MAX_REG);
			pcfi->reg_mods = NULL;
		}

		if (pcfi->iov_ctx) {
			bcm_iov_free_parse_context(&pcfi->iov_ctx,
				(bcm_iov_free_t)pcf_iov_parse_free);
			pcfi->iov_ctx = NULL;
		}

		if (OBJ_REG_UNREF(wlc->objr, OBJR_PLATCFG_INFO) == 0) {
			(void)OBJ_REG_SET(wlc->objr, OBJR_PLATCFG_INFO, NULL);
			MFREE(wlc->osh, pcfi, sizeof(*pcfi));
			platcfg->pcfi = NULL;
		}
	}

	MFREE(wlc->osh, platcfg, sizeof(*platcfg));
	return;
}

static int
pcf_doiovar(void *ctx, uint32 actionid, void *params, uint plen,
	void *arg, uint alen, uint vsize, struct wlc_if *wlcif)
{
	platcfg_info_t *pcfi = (platcfg_info_t *)ctx;
	int err = BCME_OK;

	switch (actionid) {
	case IOV_GVAL(IOV_PLATCFG):
	case IOV_SVAL(IOV_PLATCFG):
		err = bcm_iov_doiovar(pcfi->iov_ctx, actionid, params, plen,
			arg, alen, vsize, wlcif);
		break;
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	if (err != BCME_OK) {
		WL_ERROR(("pcf_doiovar: failed, err %d\n", err));
	}
	return err;
}

/* allocate iovar parse context */
static void*
pcf_iov_parse_alloc(void *ctx, uint size)
{
	uint8 *buf;
	platcfg_info_t *pcfi = (platcfg_info_t *)ctx;
	if (!pcfi) {
		ASSERT(0);
		return NULL;
	}

	buf = MALLOCZ(pcfi->wlc->osh, size);
	if (buf == NULL) {
		WL_ERROR(("pcf_iov_parse_alloc: malloc failed\n"));
	}

	return buf;
}

/* destroy iovar parse context */
static void
pcf_iov_parse_free(void *ctx, void *buf, uint size)
{
	platcfg_info_t *pcfi = (platcfg_info_t *)ctx;
	ASSERT(pcfi);

	MFREE(pcfi->wlc->osh, buf, size);
}

/* allocate subcmd iov digest used for processing subcmd xtlvs */
static int
pcf_iov_get_digest_cb(void *ctx, bcm_iov_cmd_digest_t **dig)
{
	platcfg_info_t *pcfi = (platcfg_info_t *)ctx;
	uint8 *buf;

	if (!pcfi) {
		ASSERT(0);
		return BCME_ERROR;
	}

	buf = MALLOCZ(pcfi->wlc->osh, sizeof(**dig));
	if (buf == NULL) {
		WL_ERROR(("pcf_iov_get_digest_cb: malloc failed\n"));
		return BCME_NOMEM;
	}

	*dig = (bcm_iov_cmd_digest_t *)buf;

	return BCME_OK;
}

/* top level subcmd validation function */
static int
pcf_iov_cmd_validate(const bcm_iov_cmd_digest_t *dig, uint32 actionid,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	if (!dig) {
		ASSERT(0);
		return BCME_ERROR;
	}

	platcfg_info_t *pcfi = (platcfg_info_t *)(dig->cmd_ctx);
	if (!pcfi) {
		ASSERT(0);
		return BCME_NOTREADY;
	}

	return BCME_OK;
}

/* validate chip ID segment */
static dload_error_status_t
pcf_validate_blob_chipid(platcfg_info_t *pcfi, wlc_blob_segment_t *chipid_seg)
{
	uint32 chip = load32_ua(chipid_seg->data);
	uint32 chip_hw;

#ifndef WL_PLATCFG_ROUTER
	/* for Mobility */
	if (chip != pcfi->wlc->hw->sih->chip) {
		chip_hw = pcfi->wlc->hw->sih->chip;
#else
	/* for router platform */
	if (chip != CHIPID(pcfi->wlc->pub->sih->chip)) {
		chip_hw = CHIPID(pcfi->wlc->pub->sih->chip);
#endif /* !WL_PLATCFG_ROUTER */
		WL_ERROR(("pcf_sanity_test_chipid: wrong chip ID 0x%04x, "
			"should be 0x%04x\n", chip, chip_hw));
		return DLOAD_STATUS_INVALID_CHIPID;
	}

	return DLOAD_STATUS_DOWNLOAD_SUCCESS;
}

/* get registered module info for a given segment type */
static platcfg_reg_mod_t*
pcf_get_reg_mod_by_type(platcfg_info_t *pcfi, uint32 type)
{
	uint8 i;
	for (i = 0; i < PLATCFG_MAX_REG; i++) {
		if (pcfi->reg_mods[i].seg_type == type) {
			return &pcfi->reg_mods[i];
		}
	}
	return NULL;
}

static int
pcf_iov_dump_data(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	platcfg_info_t *pcfi = (platcfg_info_t *)dig->cmd_ctx;
	platcfg_reg_mod_t* mod;
	wl_platcfg_dump_t *dump = (wl_platcfg_dump_t *)obuf;
	uint8 *buf = dump->seg;
	size_t len, rlen;

	if (*olen < sizeof(*dump)) {
		err = BCME_BADLEN;
		goto done;
	}
	rlen = *olen - sizeof(*dump);

	dump->flags = 0u;
	dump->n_seg = 0u;

	for (uint i = 0; i < PLATCFG_MAX_REG; i++) {
		mod = &pcfi->reg_mods[i];
		len = rlen;

		if (mod->seg_type != WL_PLATCFG_SEGTYPE_NONE) {
			err = mod->cb_fns.dump_data(mod->ctx, mod->seg_type, buf, &len);
			if (err != BCME_OK) {
				*olen = 0;
				goto done;
			}

			/* update buf and len */
			buf += len;
			rlen -= len;
			dump->n_seg++;
		}
	}

	*olen -= rlen;

done:
	return err;
}

/* run some sanity tests on the data blob */
static dload_error_status_t
pcf_sanity_test_blob_dload(platcfg_info_t *pcfi, wlc_blob_segment_t *segments, uint32 segment_count)
{
	dload_error_status_t status = DLOAD_STATUS_DOWNLOAD_SUCCESS;
	uint32 i, j, type;
	uint8 seg_num = 0;
	bool has_chipid = FALSE;

#ifdef WL_PLATCFG_ROUTER
	has_chipid = TRUE;
#endif /* WL_PLATCFG_ROUTER */

	for (i = 0; i < segment_count; i++) {
		type = segments[i].type;

		if (type == WL_PLATCFG_SEGTYPE_CHIPID) {
			has_chipid = TRUE;
		} else {
			/* validate segment type is supported */
			if (pcf_get_reg_mod_by_type(pcfi, type) == NULL) {
				status = DLOAD_STATUS_SEG_TYPE_UNSUPPORTED;
				goto done;
			}
		}

		/* validate only one segment of this type exists in the blob */
		for (j = i + 1; j < segment_count; j++) {
			if (segments[j].type == type) {
				status = DLOAD_STATUS_SEG_TOO_MANY;
				goto done;
			}
		}

		seg_num++;
	}

	/* validate blob contains chipid segment and at least one other segment of valid type */
	if (seg_num < PLATCFG_MIN_SEGMENTS || !has_chipid) {
		status = DLOAD_STATUS_BLOB_FORMAT;
	}

done:
	return status;
}

static dload_error_status_t
pcf_parse_blob_segment(platcfg_info_t *pcfi, wlc_blob_segment_t *segment)
{
	platcfg_reg_mod_t* mod = pcf_get_reg_mod_by_type(pcfi, segment->type);
	if (mod == NULL) {
		ASSERT(0);
		return DLOAD_STATUS_SEG_TYPE_UNSUPPORTED;
	}

	return mod->cb_fns.parse_blob_seg(mod->ctx, segment);
}

#ifndef WL_PLATCFG_ROUTER
/* for Mobility */
static dload_error_status_t
pcf_handle_blob_dload(void *ctx, wlc_blob_segment_t *segments, uint32 segment_count)
#else
/* for router platform */
static dload_error_status_t
pcf_handle_blob_dload(wlc_info_t *wlc, wlc_blob_segment_t *segments, uint32 segment_count)
#endif /* !WL_PLATCFG_ROUTER */
{

#ifndef WL_PLATCFG_ROUTER
	/* for Mobility */
	platcfg_info_t *pcfi = (platcfg_info_t *)ctx;
#else
	/* for router platform */
	platcfg_info_t *pcfi = wlc->platcfg->pcfi;
#endif /* !WL_PLATCFG_ROUTER */
	dload_error_status_t status = DLOAD_STATUS_DOWNLOAD_SUCCESS;
	uint32 i;
	int err_at;

	status = pcf_sanity_test_blob_dload(pcfi, segments, segment_count);
	if (status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
		err_at = -10;
		goto done;
	}

	/* parse blob segments */
	for (i = 0; i < segment_count; i++) {
		uint32 segtype = segments[i].type;

		/* ignore type 0 segment - could be from msf.py string option */
		if (segtype == WL_PLATCFG_SEGTYPE_NONE) {
			continue;
		}

		/* parse chip ID segment */
		if (segtype == WL_PLATCFG_SEGTYPE_CHIPID) {
			status = pcf_validate_blob_chipid(pcfi, &segments[i]);
			if (status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
				err_at = -20;
				goto done;
			}
			continue;
		}

		/* invoke callback for segment type */
		status = pcf_parse_blob_segment(pcfi, &segments[i]);
		if (status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
			err_at = -30;
			goto done;
		}
	}

done:
	if (status != DLOAD_STATUS_DOWNLOAD_SUCCESS) {
		WL_ERROR(("pcf_handle_blob_dload failed at %d, error %d\n", err_at, status));
	}
	return status;
}

static int
pcf_iov_get_blob_ver(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	platcfg_info_t *pcfi = (platcfg_info_t *)dig->cmd_ctx;
	platcfg_reg_mod_t* mod;
	wl_platcfg_blobver_t *blob_ver = (wl_platcfg_blobver_t *)obuf;
	uint8 *buf = blob_ver->metadata;
	size_t len, rlen;

	if (*olen < sizeof(*blob_ver)) {
		err = BCME_BADLEN;
		goto done;
	}
	rlen = *olen - sizeof(*blob_ver);

	blob_ver->flags = 0u;
	blob_ver->n_metadata = 0u;

	for (uint i = 0; i < PLATCFG_MAX_REG; i++) {
		mod = &pcfi->reg_mods[i];
		len = rlen;

		if (mod->seg_type != WL_PLATCFG_SEGTYPE_NONE) {
			err = mod->cb_fns.get_ver(mod->ctx, mod->seg_type, buf, &len);
			if (err != BCME_OK) {
				*olen = 0;
				goto done;
			}

			buf += len;
			rlen -= len;
			blob_ver->n_metadata++;
		}
	}

	*olen -= rlen;
done:
	return err;
}

static int
pcf_iov_get_dload_status(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	platcfg_info_t *pcfi = (platcfg_info_t *)dig->cmd_ctx;
	platcfg_reg_mod_t* mod;
	wl_platcfg_dload_status_t *status = (wl_platcfg_dload_status_t *)obuf;
	uint8 *buf;
	size_t len, rlen;

	if (*olen < sizeof(*status)) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	status->count = 0u;
	status->blob_status = pcfi->dl_status;

	buf = obuf + sizeof(*status);
	rlen = *olen - sizeof(*status);

	for (uint i = 0; i < PLATCFG_MAX_REG; i++) {
		mod = &pcfi->reg_mods[i];
		len = rlen;

		if (mod->seg_type != WL_PLATCFG_SEGTYPE_NONE) {
			err = mod->cb_fns.get_dload_status(mod->ctx, mod->seg_type, buf, &len);
			if (err != BCME_OK) {
				*olen = 0;
				goto done;
			}

			buf += len;
			rlen -= len;
		}
		status->count++;
	}

	*olen -= rlen;

done:
	return err;
}

static int
pcf_iov_get_ver(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	wl_platcfg_ver_t *cmd_ver = (wl_platcfg_ver_t *)obuf;

	if (*olen < sizeof(wl_platcfg_ver_t)) {
		return BCME_BUFTOOSHORT;
	}
#ifndef WL_PLATCFG_4X4
	cmd_ver->ver = WL_PLATCFG_CMD_VER_V2;
#else
	/*
	 * V3 is already used for msf blob security.
	 * So the 4x4 extension uses V4.
	 */
	cmd_ver->ver = WL_PLATCFG_CMD_VER_V4;
#endif /* WL_PLATCFG_4X4 */
	*olen = sizeof(*cmd_ver);

	return BCME_OK;
}

static int
pcf_iov_download(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	platcfg_info_t *pcfi = (platcfg_info_t *)dig->cmd_ctx;
	dload_error_status_t status;
	const wl_platcfg_dload_t *dload = (const wl_platcfg_dload_t *)ibuf;
	uint8 *data;
	uint32 datalen = ilen - sizeof(*dload);

	if (!datalen) {
		return BCME_BADLEN;
	}

	data = MALLOCZ(pcfi->wlc->osh, datalen);
	if (data == NULL) {
		WL_ERROR(("pcf_iov_download: malloc failed\n"));
		return BCME_NOMEM;
	}
	/* copy blob data from iovar buffer */
	(void)memcpy_s(data, datalen, dload->data, datalen);

#ifndef WL_PLATCFG_ROUTER
	/* for Mobility */
	status = wlc_blob_download(pcfi->wbi, dload->flags, data, dload->data_len,
		BCM_FUNC_PTR(pcf_handle_blob_dload), pcfi);
#else
	/* for router platform */
	status = wlc_blob_download(pcfi->wbi, dload->flags, data, dload->data_len,
		pcf_handle_blob_dload);
#endif /* !WL_PLATCFG_ROUTER */

	switch (status) {
		case DLOAD_STATUS_DOWNLOAD_SUCCESS:
		case DLOAD_STATUS_DOWNLOAD_IN_PROGRESS:
			err = BCME_OK;
			break;
		default:
			err = BCME_ERROR;
			break;
	}

	pcfi->dl_status = status;

	MFREE(pcfi->wlc->osh, data, datalen);
	return err;
}

/* register module callbacks */
int
wlc_platcfg_register_mod(wlc_info_t *wlc, void *ctx, uint32 type, wlc_platcfg_cb_fns_t cb_fns)
{
	platcfg_info_t *pcfi = wlc->platcfg->pcfi;
	platcfg_reg_mod_t* free_mod = NULL;
	uint8 i;
	int err_at, err = BCME_OK;

	/* skip if already registered */
	if (pcf_get_reg_mod_by_type(pcfi, type)) {
		err_at = -10;
		err = BCME_REG_FAILED;
		goto done;
	}

	/* check for all required parameters */
	if (!ctx || !cb_fns.dump_data || !cb_fns.get_dload_status ||
			!cb_fns.get_ver || !cb_fns.parse_blob_seg) {
		err_at = -20;
		err = BCME_ERROR;
		goto done;
	}

	/* find free entry */
	for (i = 0; i < PLATCFG_MAX_REG; i++) {
		if (pcfi->reg_mods[i].ctx == NULL) {
			free_mod = &pcfi->reg_mods[i];
			break;
		}
	}

	if (!free_mod) {
		/* all available entries are in use; should not happen */
		ASSERT(0);
		WL_ERROR(("wlc_platcfg_register_mod: no free entries\n"));
		err_at = -30;
		err = BCME_NORESOURCE;
	} else {
		/* fill entry */
		free_mod->seg_type = type;
		free_mod->ctx = ctx;
		free_mod->cb_fns.dump_data = cb_fns.dump_data;
		free_mod->cb_fns.get_dload_status = cb_fns.get_dload_status;
		free_mod->cb_fns.get_ver = cb_fns.get_ver;
		free_mod->cb_fns.parse_blob_seg = cb_fns.parse_blob_seg;
	}

done:
	if (err != BCME_OK) {
		WL_ERROR(("wlc_platcfg_register_mod: failed at %d, err %d\n", err_at, err));
	}
	return err;
}

/* unregister module callbacks */
int
wlc_platcfg_unregister_mod(wlc_info_t *wlc, uint32 type)
{
	platcfg_info_t *pcfi = NULL;
	platcfg_reg_mod_t* mod = NULL;

	/* Not initilzed yet or already detached */
	if (!wlc->platcfg || !wlc->platcfg->pcfi) {
		return BCME_ERROR;
	}

	pcfi = wlc->platcfg->pcfi;
	mod = pcf_get_reg_mod_by_type(pcfi, type);

	if (mod == NULL) {
		return BCME_NOTFOUND;
	}

	/* invalidate entry */
	bzero(mod, sizeof(*mod));
	return BCME_OK;
}
