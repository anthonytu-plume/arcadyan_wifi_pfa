/*
 * Phy Refresh (srom/nvram board calibration parameters) module
 * implementation - iovar handlers & registration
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
 * $Id: phy_refresh_iov.c $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <phy_api.h>
#include <phy_refresh.h>
#include <phy_refresh_iov.h>
#include <phy_misc_iov.h>
#include <wlc_iocv_types.h>
#include <wlc_iocv_reg.h>
#include <phy_mem.h>
#include <bcmstdlib_s.h>
#ifdef BCM_HMO_PHY_REFRESH /* Dongle with HME */
/* HME buffer support */
#include <bcmhme.h>
#include <bcmpcie.h>
#include <sbtopcie.h>
#endif /* BCM_HMO_PHY_REFRESH */

#ifdef WL_PHY_REFRESH

/* local prototypes */
static int phy_refresh_by_buf(phy_info_t *pi, char *name, uint len);
#ifndef DONGLEBUILD
/* No file i/o in Dongle OS */
static int phy_refresh_by_file(phy_info_t *pi, char *name, uint len);
#endif /* !DONGLEBUILD */

/* iovar ids */
enum {
    IOV_PHY_REFRESH = 1,
    IOV_PHY_REFRESH_FILE = 2
};

static const bcm_iovar_t phy_refresh_iovars[] = {
	{"phy_refresh", IOV_PHY_REFRESH,
	(IOVF_SET_DOWN), 0, IOVT_BUFFER, 0},
#ifndef DONGLEBUILD
	{"phy_refresh_file", IOV_PHY_REFRESH_FILE,
	(IOVF_SET_DOWN), 0, IOVT_BUFFER, 0},
#endif /* !DONGLEBUILD */
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

static int
phy_refresh_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int err = BCME_OK;
	int8 *setValues = p;

	switch (aid) {
		case IOV_SVAL(IOV_PHY_REFRESH):
			err = phy_refresh_by_buf(pi, (char *)setValues, plen);
			break;
#ifndef DONGLEBUILD
		case IOV_SVAL(IOV_PHY_REFRESH_FILE):
			err = phy_refresh_by_file(pi, (char *)setValues, plen);
			break;
#endif /* !DONGLEBUILD */
		default:
			err = BCME_UNSUPPORTED;
			UNUSED_PARAMETER(a);
			UNUSED_PARAMETER(alen);
			UNUSED_PARAMETER(wlcif);
			UNUSED_PARAMETER(vsize);
			break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_refresh_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_refresh_iovars,
	                   NULL, NULL,
	                   phy_refresh_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}

#ifdef BCM_HMO_PHY_REFRESH
/* phy_refresh_get_sysmem_buf
 *
 * Accessing HME for nvram data is very slow (seconds)..  To expedite the process,
 * this subroutine mallocs a temporary local SYSMEM buffer -- if there's room.
 * The free is expected of the caller.
 * !NOTE: Malloc 'len' size only, as it's used by caller for the free!
*/
static void*
phy_refresh_get_sysmem_buf(phy_info_t *pi, uint len)
{
	void *p = NULL;
	if ((p = phy_malloc(pi, len)) == NULL) {
		PHY_NONE(("wl%d:%s: phy_malloc sysmem buf len %d failed\n",
			pi->sh->unit, __FUNCTION__, len));
	} else {
		PHY_TRACE(("wl%d:%s: phy_malloc sysmem buf len %d success\n",
			pi->sh->unit, __FUNCTION__, len));
	}
	/* If !null, user to assign the SYSMEM buffer as the ioctl buffer */
	return p;
}

/* phy_refresh_free_sysmem_buf
 *
 * Frees SYSMEM used by Refresh IOVAR, if used.
*/
static void
phy_refresh_free_sysmem_buf(phy_info_t *pi, void *psysmem, int len)
{
	if (psysmem) {
		PHY_TRACE(("wl%d %s: free sysmem buf  %p, len %d\n",
			pi->sh->unit, __FUNCTION__, psysmem, len));
		phy_mfree(pi, psysmem, len);
	}
}

/* phy_refresh_get_hmo_buf
 *
 * The IOCTL buffers used by DHD, in the PCIE FD system, can be too small to accomodate
 * a large phy refresh buffer. Consequently, lacking file i/o, the PCIE FD IOVAR buffer is
 * carved from Host Memory Offload (HMO) DDR, via the HME (Host Memory Extension) feature.
 * This subroutine
 * 1. Acquires Phy Refresh HME (RFRESH) buffer address
 * 2. Removes any existing IOVAR header
 * 3. Replaces the HME buffer address with the IOVAR's buffer address
*/
static int
phy_refresh_get_hmo_buf(phy_info_t *pi, char **ppvars, uint len, bool *s2p_switched)
{
	int rc = BCME_OK;
	static haddr64_t my_haddr64;
	uint64 my_u64;
	static uint8 *my_base = NULL;
	char * pvars = *ppvars;
	const char * iov_name = "phy_refresh";
	int iov_name_len =  strlen(iov_name);
	uint32 sbtopcie_usr;

	/* Get HME buffer populated with the ioctl data */
	my_haddr64 = hme_get(HME_USER_RFRESH, PHYREFRESH_HME_BYTES);
	if (HADDR64_IS_ZERO(my_haddr64)) {
		PHY_ERROR(("wl%d: %s: ERROR:: unable to allocate HME_USER_RFRESH\n",
				pi->sh->unit, __FUNCTION__));
		rc = BCME_NOMEM;
	} else {
		HADDR64_TO_U64(my_haddr64, my_u64);

		sbtopcie_usr = hme_sbtopcie_usr(HME_USER_RFRESH);

		if (sbtopcie_usr == SBTOPCIE_USR_RFRESH) {
			/* Switch to my Host DDR map */
			sbtopcie_switch(SBTOPCIE_USR_RFRESH);
			/* Set flag to restore SYS window */
			if (s2p_switched != NULL) {
				*s2p_switched = TRUE;
			}
		}

		/* Get my realtive address to Host DDR */
		my_base = (uint8 *)sbtopcie_translate(sbtopcie_usr, my_u64,
			PHYREFRESH_HME_BYTES);

		PHY_TRACE(("%s: sbtopcie_translate base %p\n", __FUNCTION__, my_base));
		if ((uintptr)my_base == SBTOPCIE_ADDR_INV) {
			PHY_ERROR(("wl%d %s: SBTOPCIE translation failure\n",
				pi->sh->unit, __FUNCTION__));
			return  BCME_NOMEM;
		} else {
			PHY_TRACE(("wl%d %s: SBTOPCIE address %p, len %d\n",
				pi->sh->unit, __FUNCTION__, my_base, len));
			/* Cleanup IOVAR header */
			pvars = (char *)my_base;
			if (!strncmp(pvars, iov_name, iov_name_len)) {
				/* Skip IOVAR name and terminator, length remains same */
				pvars += iov_name_len;
				pvars++;
				PHY_TRACE(("wl%d %s: push %d chars, erasing iovar name '%s'\n",
					pi->sh->unit, __FUNCTION__, len - iov_name_len - 1,
					iov_name));
			}
		}
	}

	/* assign the HMO buffer as the ioctl buffer */
	*ppvars = pvars;
	return rc;
}

/* phy_refresh_restore_hmo_buf
 *
 * Cleans up the HMO windowing set in phy_refresh_get_hmo_buf().
 * This should be called only after the phy-driver is done with the buffer,
 * i.e., at the phy_refresh ioctl's exit.
*/
static void
phy_refresh_restore_hmo_buf(phy_info_t *pi, bool s2p_switched)
{
	if (s2p_switched) {
		sbtopcie_restore(SBTOPCIE_USR_RFRESH);
	 }
}
#endif /* BCM_HMO_PHY_REFRESH */

/* phy_refresh_by_buf
 *   Refreshes phy coefficients with nvram-style text data passed in the ioctl buffer
*/
static int
phy_refresh_by_buf(phy_info_t *pi, char *pvars, uint len)
{
	int rc = BCME_OK;
#ifdef BCM_HMO_PHY_REFRESH
	/* The IOCTL buffers used by DHD, in the WDO system, can be too small to accomodate
	  * a large phy refresh buffer. Consequently, the IOVAR buffer for 'phy_refresh' is
	  * carved from Host DDR, via HME (Host Memory Extension) feature.
	  *
	  * Get the address of the phy-refresh IOVAR from HME
	  */
	char **ppvars = &pvars;
	bool s2p_switched = FALSE;
	void *psysmem = NULL;
	rc = phy_refresh_get_hmo_buf(pi, ppvars, len, &s2p_switched);
	if (rc == BCME_OK) {
		/* To speed it up, use sysmem if there's room */
		 psysmem = phy_refresh_get_sysmem_buf(pi, len);
		if (psysmem != NULL) {
			PHY_TRACE(("wl%d %s: use sysmem buf!\n", pi->sh->unit, __FUNCTION__));
			/* Copy HME data -> SYSMEM */
			memcpy(psysmem, *ppvars, len);
			/* Reassign iovar buffer ptr from HME to SYSMEM */
			pvars = (char *)psysmem;
		}
	}
#else
	UNUSED_PARAMETER(len);
#endif /* BCM_HMO_PHY_REFRESH */

	/* Pass new nvram coefficients to the refresh module */
	if (rc == BCME_OK) {
		PHY_TRACE(("wl%d %s: call phy_refresh()..\n", pi->sh->unit, __FUNCTION__));
		rc = phy_refresh(pi, pvars);
		PHY_TRACE(("wl%d %s: phy_refresh() return %d\n", pi->sh->unit, __FUNCTION__, rc));
	}

#ifdef BCM_HMO_PHY_REFRESH
	/* Restore SB2PCIE Window if we switched it */
	phy_refresh_restore_hmo_buf(pi, s2p_switched);
	/* Free sysmem if we used it */
	phy_refresh_free_sysmem_buf(pi, psysmem, len);
#endif /* BCM_HMO_PHY_REFRESH */
	return rc;
}

#ifndef DONGLEBUILD
/* No file i/o in Dongle OS */
/* phy_refresh_by_file
 *   Refreshes phy coefficients with nvram text data passed by file name in the ioctl
*/
static int
phy_refresh_by_file(phy_info_t *pi, char *filename, uint len)
{
	int rc = BCME_NORESOURCE;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 0, 0)) /* using modern kernel file ops */
	struct file *fp = NULL;
	char *pBuf;
	uint32 alloc_size = WLC_IOCTL_MAXLEN;
	uint filename_maxlen = WLC_IOCTL_SMLEN;
	char name[WLC_IOCTL_SMLEN];

	// pull filename from iovar buff & format it as C string
	if (filename == NULL || len == 0) {
		return BCME_BADARG;
	}
	if (len >= filename_maxlen) {
		return BCME_BUFTOOSHORT;
	}
	(void)memcpy_s(name, sizeof(name), filename, len);
	name[len] = '\0';
	PHY_TRACE(("%s: name '%s'\n", __FUNCTION__, name));

	// make room for the file's data
	if ((pBuf = (char*) phy_malloc(pi, alloc_size)) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		return BCME_NOMEM;
	}
	bzero(pBuf, alloc_size);

	// open file for reading
	// yes, reading userspace files from the kernel is a bad idea, but a full
	// nvram file, for a 2-port AP, can be greater than WLC_IOCTL_MAXLEN
	fp = filp_open(name, O_RDONLY, 0600);
	if (!IS_ERR(fp)) {
		loff_t pos = 0;
		int count;
		size_t readsz = (size_t)alloc_size;
		rc = BCME_OK;
		// Read file into the buffer. Use int for 32-/64-bit platforms
		count = (int)kernel_read(fp, pBuf, readsz, &pos);
		if (count  < 0) {
			PHY_ERROR(("%s: read file error, count = %d\n", __FUNCTION__, count));
			rc = BCME_RANGE;
		} else  {
			PHY_TRACE(("%s: read file '%s' %d b\n", __FUNCTION__, name, count));
			// pass the buffer to refresh module
			rc = phy_refresh(pi, pBuf);
		}
		filp_close(fp, NULL);
	} else {
		// file open failed, assume bad file name
		rc = BCME_BADARG;
	}

	// done with the buffer
	if (pBuf != NULL) {
		phy_mfree(pi, pBuf, alloc_size);
	}
#else
	rc = BCME_UNSUPPORTED;
#endif /* (LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0)) */
	return rc;
}
#endif /* !DONGLEBUILD */

#endif /* WL_PHY_REFRESH */
