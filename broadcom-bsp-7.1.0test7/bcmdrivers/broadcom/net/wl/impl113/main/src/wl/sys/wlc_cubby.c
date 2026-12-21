/*
 * Common cubby manipulation library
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
 * $Id: wlc_cubby.c 853519 2025-03-17 09:31:18Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <wlioctl_defs.h>	// for WL_ERROR_VAL, etc
#include <wl_dbg.h>			// for WL_ERROR, etc.

#include <wlc_cubby.h>

/* cubby callback functions */
typedef struct cubby_fn {
	cubby_init_fn_t	fn_init;	/**< fn called during object alloc */
	cubby_deinit_fn_t fn_deinit;	/**< fn called during object free */
} cubby_fn_t;

#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
struct cubby_dbg {
	cubby_dump_fn_t	fn_dump;	/**< fn called during object dump */
	const char	*name;		/**< name to tell where the cubby is registered */
	uint16		pri_size;	/**< primary cubby size */
	uint16		sec_size;	/**< secondary cubby size */
};
#endif

typedef struct cubby_dbg cubby_dbg_t;

/** cubby info allocated as a handle */
struct wlc_cubby_info {
	/* info about other parts of the system */
	osl_t		*osh;
	uint		unit;		/**< device instance number */
	bool		in_init;	/* keep track of/avoid reentrance */
	bool		in_deinit;	/* keep track of/avoid reentrance */
	/* client info registry */
	uint16		ncubby;		/**< index of first available cubby */
	uint16		ncubbies;	/**< total # of cubbies allocated */
	cubby_fn_t	*cubby_fn;	/**< cubby client callback funcs */
	void		**cubby_ctx;	/**< cubby client callback context */
	cubby_dbg_t	*cubby_dbg;
	uint16		pri_totsize;
	uint16		sec_totsize;
};

/** cubby info allocation size (cubby info + client contexts) */
#define CUBBY_INFO_ALLOC_SZ(info, cubbies) \
	(uint)(sizeof(*(info)) + \
	       sizeof(*((info)->cubby_ctx)) * (cubbies))

#define MALLOC_ERR          "wl%d: %s: MALLOC(%d) failed, malloced %d bytes\n"

/**
 * Cubby module 'attach' function.
 * @param osh		OS abstraction layer handle
 * @param unit		Device instance number, used in logging messages
 * @param num		Number of cubbies
 */
wlc_cubby_info_t *
BCMATTACHFN(wlc_cubby_attach)(osl_t *osh, uint unit, uint num)
{
	wlc_cubby_info_t *cubby_info;

	/* cubby info object */
	if ((cubby_info =
	     MALLOCZ(osh, CUBBY_INFO_ALLOC_SZ(cubby_info, num))) == NULL) {
		WL_ERROR((MALLOC_ERR, unit, __FUNCTION__,
		          CUBBY_INFO_ALLOC_SZ(cubby_info, num), MALLOCED(osh)));
		goto fail;
	}
	cubby_info->osh = osh;
	cubby_info->unit = unit;

	/* cubby_ctx was allocated along with cubby_info */
	cubby_info->cubby_ctx = (void **)&cubby_info[1];

	if ((cubby_info->cubby_fn = MALLOCZ(osh, sizeof(*cubby_info->cubby_fn) * num)) == NULL) {
		WL_ERROR((MALLOC_ERR, unit, __FUNCTION__,
			(int)(sizeof(*cubby_info->cubby_fn) * num), MALLOCED(osh)));
		goto fail;
	}

#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
	if ((cubby_info->cubby_dbg = MALLOCZ(osh, sizeof(*cubby_info->cubby_dbg) * num)) == NULL) {
		WL_ERROR((MALLOC_ERR, unit, __FUNCTION__,
			(int)(sizeof(*cubby_info->cubby_dbg) * num), MALLOCED(osh)));
		goto fail;
	}
#endif

	cubby_info->ncubbies = (uint16)num;

	return cubby_info;

fail:
	MODULE_DETACH(cubby_info, wlc_cubby_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_cubby_detach)(wlc_cubby_info_t *cubby_info)
{
	if (cubby_info == NULL) {
		return;
	}

	if (cubby_info->cubby_fn != NULL) {
		MFREE(cubby_info->osh, cubby_info->cubby_fn,
			sizeof(*cubby_info->cubby_fn) * cubby_info->ncubbies);
	}

#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
	if (cubby_info->cubby_dbg != NULL) {
		MFREE(cubby_info->osh, cubby_info->cubby_dbg,
			sizeof(*cubby_info->cubby_dbg) * cubby_info->ncubbies);
	}
#endif

	MFREE(cubby_info->osh, cubby_info,
	      CUBBY_INFO_ALLOC_SZ(cubby_info, cubby_info->ncubbies));
}

/**
 * A 'client' of a container reserves a cubby in that container by calling this function.
 * @param cubby_info	Cubby module handle
 * @param pri_size	Size in [bytes] of the primary cubby to reserve, can be 0.
 * @param sec_size	Size in [bytes] of the secondary cubby to reserve, can be 0.
 * @param pri_handle	return offset of primary cubby inside the to be allocated cubby
 * @param sec_handle	return offset of secondary cubby inside the to be allocated cubby
 * @param fn		A set (init, deinit, dump) of callback functions
 * @param context		Client specific context that this module will provide in callbacks
 *
 * @return Returns an integer; negative values are error codes, 0 (BCME_OK) is success.
 */
int
BCMATTACHFN(wlc_cubby_reserve)(wlc_cubby_info_t *cubby_info, uint16 pri_size, uint16 sec_size,
	uint16 *pri_handle, uint16 *sec_handle,
	cubby_init_fn_t fn_init, cubby_deinit_fn_t fn_deinit,
	cubby_dump_fn_t fn_dump, void *context,
	const char *func)
{
#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
	cubby_dbg_t *cubby_dbg;
#endif
	cubby_fn_t *cubby_fn;

	if (cubby_info->ncubby >= cubby_info->ncubbies) {
		WL_ERROR(("wl%d: %s: max %d cubbies exceeded\n",
		          cubby_info->unit, __FUNCTION__, cubby_info->ncubbies));
		return BCME_NORESOURCE;
	}

	/* callbacks */
#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
	cubby_dbg = &cubby_info->cubby_dbg[cubby_info->ncubby];
	cubby_dbg->fn_dump = fn_dump;
	cubby_dbg->name = func;
	cubby_dbg->pri_size = pri_size;
	cubby_dbg->sec_size = sec_size;
#endif
	cubby_fn = &cubby_info->cubby_fn[cubby_info->ncubby];
	cubby_fn->fn_init = fn_init;
	cubby_fn->fn_deinit = fn_deinit;

	/* ctx */
	cubby_info->cubby_ctx[cubby_info->ncubby] = context;

	cubby_info->ncubby++;

	/* actual cubby data is stored at past end of each object */
	if (pri_size) {
		ASSERT(pri_handle);
		*pri_handle = cubby_info->pri_totsize;
		/* roundup to pointer boundary */
		cubby_info->pri_totsize =
			ROUNDUP(cubby_info->pri_totsize + pri_size, PTRSZ);
	}

	if (sec_size) {
		ASSERT(sec_handle);
		*sec_handle = cubby_info->sec_totsize;
		/* roundup to pointer boundary */
		cubby_info->sec_totsize =
			ROUNDUP(cubby_info->sec_totsize + sec_size, PTRSZ);
	}

	WL_CUBBY(("%s: info %p cubby %d total (%u/%u) offset (%u/'%u) size (%u/%u) (pri/sec)\n",
		__FUNCTION__, OSL_OBFUSCATE_BUF(cubby_info), cubby_info->ncubby,
		cubby_info->pri_totsize, cubby_info->sec_totsize, pri_size ? *pri_handle : 0,
		sec_size ? *sec_handle : 0, pri_size, sec_size));

	return BCME_OK;
} /* wlc_cubby_reserve */

/**
 * Initializes all cubbies within one container. Is called during or after attach time, when a
 * container (eg, a 'struct scb' or 'struct wlc_bsscfg') is created.
 *
 * @param cubby_info  Contains properties of all cubbies within one container.
 * @param obj         Opaque pointer to container, which is e.g. a 'struct scb' or 'struct bsscfg'.
 * @param sec_fn      Optional callback fnct ptr to save the base address of the secondary container
 *
 * Note: since scb's are dynamically allocated and removed, even internal scb's, the cubby storage
 *       uses 'non-persistent' allocation.
 */
int
wlc_cubby_init(wlc_cubby_info_t *cubby_info, void *obj, cubby_sec_set_fn_t sec_fn,
	uint8 *prealloc_cubby, size_t prealloc_sz)
{
	osl_t *osh = cubby_info->osh;
	cubby_fn_t *cubby_fn;
	void *cubby_ctx;
	uint i;
	int err;
	uint8 *secbase = NULL;
	bool sec_malloc;

	if (cubby_info->in_init != FALSE) {
		WL_ERROR(("wl%d: %s: re-entering\n", cubby_info->unit, __FUNCTION__));
		ASSERT(0);
		return BCME_ERROR;
	}
	if (cubby_info->in_deinit != FALSE) {
		WL_ERROR(("wl%d: %s: init during deinit\n", cubby_info->unit, __FUNCTION__));
		ASSERT(0);
		return BCME_ERROR;
	}
	cubby_info->in_init = TRUE;
	MALLOC_SET_NOPERSIST(osh); /* Ensure subsequent allocations are non-persist */
	if (cubby_info->sec_totsize) {
		ASSERT(sec_fn != NULL);
		sec_malloc = FALSE;
#ifdef BCM_HMOSCB
		if (prealloc_cubby && (cubby_info->sec_totsize <= prealloc_sz)) {
			secbase = prealloc_cubby;
			WL_NONE(("wl%d: HMOSCB secbase=0x%p secsz=%d prealloc_sz=%lu\n",
				cubby_info->unit, secbase, cubby_info->sec_totsize,
				prealloc_sz));
		} else

#endif /* BCM_HMOSCB */
		{
#ifdef BCM_HMOSCB
			WL_ERROR(("%s: Failed prealloc. secbase=0x%p secsz=%d prealloc_sz=%lu\n",
				__FUNCTION__, secbase, cubby_info->sec_totsize, prealloc_sz));
#endif /* BCM_HMOSCB */
			/* allocates secondary container for all secondary cubbies */
			sec_malloc = TRUE;
			secbase = MALLOCZ(osh, cubby_info->sec_totsize);
			if (secbase == NULL) {
				WL_ERROR(("wl%d: %s: malloc failed\n",
					cubby_info->unit, __FUNCTION__));
				err = BCME_NOMEM;
				sec_malloc = FALSE;
				goto fail;
			}
		}
		/* calls e.g. wlc_scb_sec_set: */
		sec_fn(obj, secbase, sec_malloc);

		WL_CUBBY(("wl%d: %s: obj %p addr %p secsz %u\n",
		          cubby_info->unit, __FUNCTION__, OSL_OBFUSCATE_BUF(obj),
		          OSL_OBFUSCATE_BUF(secbase), cubby_info->sec_totsize));
	}
	/* Invoke each cubby's init func. */
	for (i = 0; i < cubby_info->ncubby; i++) {
		cubby_fn = &cubby_info->cubby_fn[i];
		cubby_ctx = cubby_info->cubby_ctx[i];
		if (cubby_fn->fn_init != NULL) {
#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
			cubby_dbg_t *cubby_dbg = &cubby_info->cubby_dbg[i];
			BCM_REFERENCE(cubby_dbg);
			WL_NONE(("%s: %s scb=%p at 0x%p\n", __FUNCTION__,
				cubby_dbg->name, obj, secbase));
#endif
			err = cubby_fn->fn_init(cubby_ctx, obj);
			if (err) {
				WL_ERROR(("wl%d: %s: Cubby init failed\n",
					cubby_info->unit, __FUNCTION__));
				goto fail;
			}
		}
	}

	err = BCME_OK;
fail:
	MALLOC_CLEAR_NOPERSIST(osh);
	cubby_info->in_init = FALSE;
	return err;
} /* wlc_cubby_init */

/**
 * De-initializes all cubbies within one container. Called at time of deletion of the container
 * (such as 'struct scb' or 'struct bsscfg').
 */
void
wlc_cubby_deinit(wlc_cubby_info_t *cubby_info, void *obj, cubby_sec_get_fn_t get_fn)
{
	osl_t *osh = cubby_info->osh;
	cubby_fn_t *cubby_fn;
	void *cubby_ctx;
	uint i;
	uint8 *secbase = NULL;
	bool sec_malloc = FALSE;

	BCM_REFERENCE(osh);
	if (cubby_info->in_deinit != FALSE) {
		WL_ERROR(("wl%d: %s: re-entering\n", cubby_info->unit, __FUNCTION__));
		WL_ASSERT(0, osh);
		return;
	}
	if (cubby_info->in_init != FALSE) {
		WL_ERROR(("wl%d: %s: deinit during init\n", cubby_info->unit, __FUNCTION__));
		WL_ASSERT(0, osh);
		return;
	}
	cubby_info->in_deinit = TRUE;

	if (get_fn != NULL) {
		get_fn(obj, &secbase, &sec_malloc);
	}

	/* Invoke each cubby's deinit func */
	for (i = 0; i < cubby_info->ncubby; i++) {
		uint j = cubby_info->ncubby - 1 - i;
		cubby_fn = &cubby_info->cubby_fn[j];
		cubby_ctx = cubby_info->cubby_ctx[j];
		if (cubby_fn->fn_deinit != NULL) {
			cubby_fn->fn_deinit(cubby_ctx, obj);
		}
	}

	if (secbase && sec_malloc) {
		MFREE(osh, secbase, cubby_info->sec_totsize);
	}

	cubby_info->in_deinit = FALSE;
} /* wlc_cubby_deinit */

/* debug/dump interface */
#if defined(BCMDBG) || defined(WL_EAP_TPDUMP)
void
wlc_cubby_dump(wlc_cubby_info_t *cubby_info, void *obj, struct bcmstrbuf *b, bool verbose)
{
	void *cubby_ctx;
	cubby_dbg_t *cubby_dbg;
	uint i;

	bcm_bprintf(b, "# of cubbies: %u, tot pri size: %u tot sec size: %u\n",
	            cubby_info->ncubby, cubby_info->pri_totsize, cubby_info->sec_totsize);

	for (i = 0; i < cubby_info->ncubby; i++) {
		cubby_ctx = cubby_info->cubby_ctx[i];
		cubby_dbg = &cubby_info->cubby_dbg[i];
		bcm_bprintf(b, "  cubby %2d:%28s\t%4u\t%4u",
		            i, cubby_dbg->name, cubby_dbg->pri_size, cubby_dbg->sec_size);
		bcm_bprintf(b, "\n");
		if (verbose && (cubby_dbg->pri_size || cubby_dbg->sec_size) &&
			cubby_dbg->fn_dump != NULL) {
			cubby_dbg->fn_dump(cubby_ctx, obj, b);
		}
	}
}
#endif

/**
 * Returns total size of all primary cubbies in the given container.
 */
uint
wlc_cubby_pri_totsize(wlc_cubby_info_t *cubby_info)
{
	return cubby_info->pri_totsize;
}

/**
 * Returns total size of all secondary cubbies in the given container.
 */
uint
wlc_cubby_sec_totsize(wlc_cubby_info_t *cubby_info)
{
	return cubby_info->sec_totsize;
}
