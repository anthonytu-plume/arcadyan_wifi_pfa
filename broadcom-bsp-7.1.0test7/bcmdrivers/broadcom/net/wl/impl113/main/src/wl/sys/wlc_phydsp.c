/*
 * SMC related declarations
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
 * $Id: wlc_phydsp.c 879434 2026-09-23 01:42:26Z $
 */

#include <wlc_cfg.h>

#ifdef WLPHYDSP
#include <typedefs.h>
#include <wlc.h>
#include <wlc_hw_priv.h>
#include <d11phydsp_code.h>
#include <wlc_phydsp.h>
#include <wlc_bmac.h>
#include <wlc_scb_ratesel.h>
#include <wlc_scb.h>
#include <wlc_dump.h>
#include <wlc_stf.h>
#include <wlc_vht.h>
#include <wlc_he.h>
#include <wlc_mutx.h>
#include <wlc_txcfg.h>

// ITCM: 64KB
#define PHYDSP_ITCM_OFFSET_MAX  0x8000

// DTCM: 16KB
#define PHYDSP_DTCM_OFFSET_MAX_16KB     0x2000

// SHMEM: 128 KB, 0~0x8000 for CM7, 0x8000~0x10000 for CM4, others SRAM1
#define PHYDSP_SHMEM_OFFSET_MAX 0x8000

// IPC_REGS: ctrl + 64 chans
#define PHYDSP_IPCREG_OFFSET_MAX 0x818

// #define PHYDSP_DTCM_DUMP_LEN_MAX 4096

#define CM_SHMEM_BYTEOFFSET_M2V                 0x7000
#define CM_SHMEM_BYTEOFFSET_V2M                 0x7400
#define CM_SHMEM_BYTEOFFSET_MMU_PPDU_INFO       0xA500

#if defined(BCMDBG)
/* dump phydsp counters from PHYDSP DTCM program memory */
static int wlc_dump_phydsp_counters(void *ctx, struct bcmstrbuf *b);
static int wlc_dump_phydsp_msgs(void *ctx, struct bcmstrbuf *b);
static int wlc_dump_mmu_ppdu_info(void *ctx, struct bcmstrbuf *b);
static int wlc_dump_mu_group(void *ctx, struct bcmstrbuf *b);
static int wlc_dump_mu_grp_clr(void *ctx);
static int wlc_dump_txbf_ppr_tbl(void *ctx, struct bcmstrbuf *b);
#endif

// #ifdef DONGLEBUILD
// static bool g_phydsp_fw_loaded = FALSE;
// #endif /*  DONGLEBUILD */

/* iovar table */
enum {
	IOV_PHYDSP_ITCM,
	IOV_PHYDSP_DTCM,
	IOV_CM_SHMEM,
	IOV_MU_GROUP,
	IOV_MMU_PPDU_INFO_EN,
	IOV_PHYDSP_LAST
};

static bcm_iovar_t phydsp_iovars[] = {
#if defined(BCMDBG)
	{"phydsp_itcm", IOV_PHYDSP_ITCM,
	(0), 0, IOVT_BUFFER, sizeof(svmp_mem_t),
	},
	{"phydsp_dtcm", IOV_PHYDSP_DTCM,
	(0), 0, IOVT_BUFFER, sizeof(svmp_mem_t),
	},
	{"cm_shmem", IOV_CM_SHMEM,
	(0), 0, IOVT_BUFFER, sizeof(svmp_mem_t),
	},
	{"mu_group", IOV_MU_GROUP,
	(0), 0, IOVT_BUFFER, 0,
	},
	{"mmu_ppdu_info_en", IOV_MMU_PPDU_INFO_EN,
	(0), 0, IOVT_UINT16, 0
	},
#endif
	{NULL, 0, 0, 0, 0, 0}
};

#if defined(BCMDBG)
#ifdef MU_FGRPIDX_FROM_LINKIDX
static uint16
wlc_linkmemidx_to_mucidx(uint16 idx, uint16 Nmuc, uint16* linkmemIdx)
{
	uint16 m, mucidx = MU_FGRPIDX_INVALID;

	if (idx == MU_LINKIDX_INVALID) {
		return MU_FGRPIDX_INVALID;
	}

	for (m = 0; m < Nmuc; m++) {
		if (linkmemIdx[m] == idx) {
			mucidx = m;
			break;
		}
	}

	return mucidx;
}
#endif /* MU_FGRPIDX_FROM_LINKIDX */

static void
wlc_phydsp_v2m_grp_method_name(mu_group_t *mugrp)
{
	/* method name */
	if (mugrp->forced > 0) {
		snprintf((char *)mugrp->group_method_name,
			sizeof(mugrp->group_method_name),
			"forced grouping");
	} else if (mugrp->group_method == 9) {
		snprintf((char *)mugrp->group_method_name,
			sizeof(mugrp->group_method_name),
			"on-the-fly grouping via PHYDSP with HMP");
	} else {
		snprintf((char *)mugrp->group_method_name,
			sizeof(mugrp->group_method_name),
			"not support yet");
	}
}

static int
wlc_phydsp_v2m_grp_aux_info_header(mu_group_t *mugrp)
{
	int pos, mode_auxinfo = 0;
	/* group_option can store up to 15 groups info
	 * overload unused group_option to store AGF/SNR
	 *   groups:  group_option[0:(grp_num-1)][:]
	 *   check:   group_option[grp_num][:]
	 *   auxinfo: group_option[(grp_num+1):NGROUP_MAX][:]
	 * mode_auxinfo: bit0 for SNR, bit1 for AGF
	 */
	pos = mugrp->auto_group_num;
	if (pos <= (WL_MU_GROUP_NGROUP_MAX-2)) {
		mode_auxinfo = 1;
		mugrp->group_option[pos][0] = WL_MU_GROUP_PARAMS_VERSION;
		mugrp->group_option[pos][1] = mugrp->group_method;
		mugrp->group_option[pos][2] = mugrp->auto_group_num;
		mugrp->group_option[pos][3] = mode_auxinfo;
	}

	return mode_auxinfo;
}

static void
wlc_phydsp_v2m_grp_read_otf(mu_group_t *mugrp, uint16* v2m_grp,
#ifdef MU_FGRPIDX_FROM_LINKIDX
		uint16 Nmuc, uint16* mucidx2link,
#endif
		int grp_idx, int info_idx, uint16 mode_auxinfo) {
	int n;
	v2m_msg_grp_v5_t *v2m_msg = (v2m_msg_grp_v5_t*)v2m_grp;

	for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
		mugrp->group_option[grp_idx][n] = 0xffff;
		if (info_idx < WL_MU_GROUP_NGROUP_MAX) {
			mugrp->group_option[info_idx][n] = 0;
		}
	}

	mugrp->group_GID[grp_idx] = GID_FROM_GRPINFO(v2m_msg->hdr.group_info);

	if (v2m_msg->hdr.msgID == V2M_V5_MSGID_GRP_HE) {
		mugrp->group_GID[grp_idx] |= (MU_GROUP_FMT_HE << 8);
	} else if (v2m_msg->hdr.msgID == V2M_V5_MSGID_GRP_EHT) {
		mugrp->group_GID[grp_idx] |= (MU_GROUP_FMT_EHT << 8);
#ifdef MU_FGRPIDX_FROM_LINKIDX
		if (Nmuc > 0) {
			for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
				v2m_msg->usr[n].fgrpIdx = wlc_linkmemidx_to_mucidx(
								v2m_msg->usr[n].linkIdx,
								Nmuc, mucidx2link);
			}
		}
#endif /* MU_FGRPIDX_FROM_LINKIDX */
	}

	for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
		// main info for user and rate
		if (v2m_msg->usr[n].txvIdx != MU_TXVIDX_INVALID) {
			mugrp->group_option[grp_idx][n] = // [Uid/Rate]
				((v2m_msg->usr[n].fgrpIdx << 8) +
				v2m_msg->usr[n].rate);
			// additional aux info for SNR/AGF
			if (info_idx < WL_MU_GROUP_NGROUP_MAX) {
				if (mode_auxinfo & 0x1) { // SNR
					mugrp->group_option[info_idx][n] |=
						v2m_msg->usr[n].snr;
				}
			}
		}
	}
	printf("\n");
}
#endif

static int
wlc_phydsp_doiovar(void *context, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint vsize, struct wlc_if *wlcif)
{
	wlc_phydsp_info_t *phydsp = (wlc_phydsp_info_t*)context;
	wlc_info_t *wlc = phydsp->wlc;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	int err = BCME_OK;
#if defined(BCMDBG)
	int i;
#endif

	BCM_REFERENCE(wlc);

	if (!wlc_hw->phydsp_loaded) {
		WL_ERROR(("wl%d: %s: PHYDSP FW is not loaded!\n",
			wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
	if (!wlc_hw->clk) {
		WL_ERROR(("wl%d: %s: no clock!\n",
			wlc_hw->unit, __FUNCTION__));
		return BCME_NOCLK;
	}

	switch (actionid) {
#if defined(BCMDBG)
	case IOV_GVAL(IOV_PHYDSP_DTCM): {
		svmp_mem_t *mem = (svmp_mem_t *)params;
		uint32 mem_addr;
		uint16 mem_len;

		mem_addr = mem->addr;
		mem_len = mem->len;

		if (len < mem_len) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		// allow to access odd int16 addr
		// if (mem_addr & 1) {
		//	err = BCME_BADADDR;
		//	break;
		// }

		err = wlc_phydsp_dtcm_read(wlc_hw, mem_addr, mem_len, (uint16 *)arg);
		break;
	}

	case IOV_SVAL(IOV_PHYDSP_DTCM): {
		svmp_mem_t *mem = (svmp_mem_t *)params;
		uint32 mem_addr;
		uint16 mem_len;

		mem_addr = mem->addr;
		mem_len = mem->len;

		// allow to access odd int16 addr
		// if (mem_addr & 1) {
		//	err = BCME_BADADDR;
		//	break;
		// }

		for (i = 0; i < mem_len; i++) {
			err = wlc_phydsp_dtcm_write(wlc_hw, mem_addr + i, 1, &(mem->val));
		}
		break;
	}

	case IOV_GVAL(IOV_PHYDSP_ITCM): {
		svmp_mem_t *mem = (svmp_mem_t *)params;
		uint32 mem_addr;
		uint16 mem_len;

		mem_addr = mem->addr;
		mem_len = mem->len;

		// if (len < mem_len) {
		//	err = BCME_BUFTOOSHORT;
		//	break;
		// }

		// allow to access odd int16 addr
		// if (mem_addr & 1) {
		//	err = BCME_BADADDR;
		//	break;
		// }

		err = wlc_phydsp_itcm_read(wlc->hw, mem_addr, mem_len, (uint16 *)arg);
		break;
	}

	case IOV_SVAL(IOV_PHYDSP_ITCM): {
		err = BCME_UNSUPPORTED;
		break;
	}

	case IOV_GVAL(IOV_CM_SHMEM): {
		svmp_mem_t *mem = (svmp_mem_t *)params;
		uint32 mem_addr;
		uint16 mem_len;

		mem_addr = mem->addr;
		mem_len = mem->len;

		if (len < mem_len) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		// allow to access odd int16 addr
		err = wlc_cm_shmem_read(wlc_hw, mem_addr, mem_len, (uint16 *)arg);
		break;
	}

	case IOV_SVAL(IOV_CM_SHMEM): {
		svmp_mem_t *mem = (svmp_mem_t *)params;
		uint32 mem_addr;
		uint16 mem_len;

		mem_addr = mem->addr;
		mem_len = mem->len;

		// allow to access odd int16 addr
		for (i = 0; i < mem_len; i++) {
			err = wlc_cm_shmem_write(wlc_hw, mem_addr + i, 1, &(mem->val));
		}
		break;
	}

	case IOV_GVAL(IOV_MU_GROUP): {
		mu_group_t *mugrp = (mu_group_t *)arg;
		uint16 m, k;
		uint16 forced_group = 0, mode_auxinfo = 0;
		uint16 grp_num = 0, v2m_grp_hist[PHYDSP_GRP_HIST_BUFSIZE] = {0};
		uint16 msg_len = 0;
		uint32 dtcm_addr;
		uint16 dtcm_len;

#ifdef MU_FGRPIDX_FROM_LINKIDX
		// mucidx_to_linkmemidx and number of MU clients
		uint16 mucidx2link[MUCLIENT_NUM], Nmuc;
		// get MU STAs' linkmemIdx
		Nmuc = wlc_mutx_mu_clients_get_linkidxlist(wlc->mutx, mucidx2link);
#endif /* MU_FGRPIDX_FROM_LINKIDX */

		mugrp->version = WL_MU_GROUP_PARAMS_VERSION;
		PHYDSP_DTCM_GETVAL16(wlc_hw, grouping_forced, &forced_group);

		if (forced_group > 0) {
			mugrp->forced = 1;
			mugrp->forced_group_num = PHYDSP_GRP_FORCED_NUM(forced_group);
			PHYDSP_DTCM_GETVAL16(wlc_hw, grouping_forced_mcs,
				(uint16*)&(mugrp->forced_group_mcs));
#if (WL_MU_GROUP_PARAMS_VERSION >= 4)
			dtcm_addr = PHYDSP_SHARED_OFFSET(wlc->hw, grouping_forced_buf);
			dtcm_len  = mugrp->forced_group_num*WL_MU_GROUP_NUSER_MAX;
			wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, dtcm_len,
			    (uint16*)(&(mugrp->forced_group_option[0][0])));
#endif /* WL_MU_GROUP_PARAMS_VERSION >= 4 */
		} else {
			mugrp->forced = 0;
			mugrp->forced_group_num = 0;
			mugrp->group_method = 9;
		}
		wlc_phydsp_v2m_grp_method_name(mugrp);
#if (WL_MU_GROUP_PARAMS_VERSION >= 4)
		dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_history_buf);
		wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, PHYDSP_GRP_HIST_BUFSIZE, v2m_grp_hist);
		grp_num = 0;
		msg_len = (4 + 3*PHYDSP_GRP_USERS_MAX) * 2; // v2m v5.0
		for (m = 0; m < PHYDSP_GRP_HIST_NUM; m++) {
			if ((v2m_grp_hist[PHYDSP_GRP_HIST_SIZE*m] & 0x00ff) == msg_len) {
				grp_num += 1;
			} else {
				break;
			}
		}
		mugrp->auto_group_num = grp_num;
		if (grp_num > 0) {
			mode_auxinfo = wlc_phydsp_v2m_grp_aux_info_header(mugrp);
			k = grp_num + 1;
			for (m = 0; m < grp_num; m++) {
				wlc_phydsp_v2m_grp_read_otf(mugrp,
				    &v2m_grp_hist[PHYDSP_GRP_HIST_SIZE*m],
#ifdef MU_FGRPIDX_FROM_LINKIDX
				    Nmuc, mucidx2link,
#endif
				    m, k, mode_auxinfo);
				k++;
			}
		}
#endif /* WL_MU_GROUP_PARAMS_VERSION >= 4 */
		break;
	}

	case IOV_SVAL(IOV_MU_GROUP): {
		mu_group_t *mugrp = (mu_group_t *)arg;
		// uint16 forced_group = 0;
		uint32 dtcm_addr;
		uint16 dtcm_len;

		/* check WL_MU_GROUP_PARAMS_VERSION */
		if ((mugrp->version != WL_MU_GROUP_PARAMS_VERSION) ||
				(WL_MU_GROUP_PARAMS_VERSION < 4)) {
			err = BCME_BADARG;
			break;
		}

		/* forced grouping */
		dtcm_addr = PHYDSP_SHARED_OFFSET(wlc->hw, grouping_forced_buf);
		dtcm_len  = mugrp->forced_group_num*PHYDSP_GRP_FORCED_SIZE;
		if (mugrp->forced > WL_MU_GROUP_MODE_AUTO) {
			/* store forced grouping options into PHYDSP DTCM */
			wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, dtcm_len,
			    (uint16*)(&(mugrp->group_option[0][0])));
			/* set grouping_forced_mcs */
			PHYDSP_DTCM_SETVAL16(wlc_hw, grouping_forced_mcs, mugrp->forced_group_mcs);
			/* set grouping_forced with forced_group_num */
#if (PHYDSP_FW_REV >= PHYDSP_FW_REV_NUM(2, 26))
			if (mugrp->forced == WL_MU_GROUP_MODE_FORCED_NEW) {
				mugrp->forced_group_num += (WL_MU_GROUP_FORCED_NEW_COMMAND << 8);
			}
#endif /* ver >= v2.26 */
			PHYDSP_DTCM_SETVAL16(wlc_hw, grouping_forced, mugrp->forced_group_num);
		} else if (mugrp->forced == WL_MU_GROUP_MODE_AUTO) {
			/* get previous grouping_forced */
			// PHYDSP_DTCM_GETVAL16(wlc_hw, grouping_forced, &forced_group);
			/* set forced_group = 0 */
			PHYDSP_DTCM_SETVAL16(wlc_hw, grouping_forced, 0);
			PHYDSP_DTCM_SETVAL16(wlc_hw, grouping_forced_mcs, 0);
			/* clear forced grouping options into PHYDSP DTCM */
			wlc_phydsp_dtcm_setval16(wlc_hw, dtcm_addr, dtcm_len, 0xffff);
			/* clear previous forced grouping history */
			// PHYDSP_DTCM_SETVAL16(wlc_hw, grouping_history_buf, 0xffff);
		}
		break;
	}

	case IOV_GVAL(IOV_MMU_PPDU_INFO_EN): {
		uint16 data16, value;
		uint32 tmp_val;

		if (len < 1) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		// wl pmac shmx -r 0xd or wl shmemx 0x1a
		err = wlc_cm_shmem_read(wlc_hw, 0xd, 1, &data16);
		value = (data16 & 0x0010) >> 4;
		tmp_val = (uint32)value;
		memcpy(arg, &tmp_val, sizeof(uint32));
		break;
	}

	case IOV_SVAL(IOV_MMU_PPDU_INFO_EN): {
		uint16 data16, value;

		if (len < 1) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		memcpy(&value, params, sizeof(uint16));

		// wl pmac shmx -r 0xd or wl shmemx 0x1a
		err = wlc_cm_shmem_read(wlc_hw, 0xd, 1, &data16);

		if (value == 0) {
			data16 &= 0xffef; // unset bit 4
		} else if (value == 1) {
			data16 |= 0x0010; // set bit 4
		} else {
			return BCME_USAGE_ERROR;
		}

		// wl pmac shmx -r 0xd -w val or wl shmemx 0x1a val
		wlc_cm_shmem_write(wlc_hw, 0xd, 1, &data16);
		break;
	}
#endif
	default :
		err = BCME_ERROR;
		break;
	}
	return err;
}

static uint
BCMINITFN(wlc_phydsp_get_hw_txchains)(wlc_info_t *wlc)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	uint txchains = 0, txchains_nvram = 0, hw_txchains_nvram = 0;

	txchains = wlc->phydsp->srom_Ntx;

	// get hw_txchain and txchain in NVRAM
	// but getvar/getintvar with "wl%d_txchain" don't work
	if (wlc->stf != NULL) {
		hw_txchains_nvram = WLC_BITSCNT(wlc->stf->hw_txchain_bmp);
		txchains_nvram = WLC_BITSCNT(wlc->stf->txchain_bmp);
		WL_INFORM(("wl%d: %s: stf hw_txchain 0x%x (%d), txchains 0x%x (%d)\n",
			wlc_hw->unit, __FUNCTION__,
			wlc->stf->hw_txchain_bmp, hw_txchains_nvram,
			wlc->stf->txchain_bmp, txchains_nvram));
	}

	// error protection
	if ((txchains_nvram > hw_txchains_nvram) && (hw_txchains_nvram > 0)) {
		txchains_nvram = 0;
	}

	// No-SROM platform or 6711 use txchain in NVRAM
	// others adopt txchain in SROM to keep exising behavior
	if ((txchains == 0) || ((D11REV_IS(wlc_hw->corerev, 138) ||
	                         PHYDSP_IS_11BN(wlc_hw->corerev)) && (txchains_nvram != 0))) {
		txchains = txchains_nvram;
		WL_PRINT(("wl%d: %s for corerev=%d: Ntx_hw=%d, Ntx=%d\n",
				wlc_hw->unit, __FUNCTION__, wlc_hw->corerev,
				hw_txchains_nvram, txchains_nvram));
	}

	ASSERT(txchains > 0);

	return txchains;
}

static void
BCMINITFN(wlc_phydsp_get_fw)(wlc_hw_info_t *wlc_hw, const phydsp_fw_t **fw, int txchains)
{
	const phydsp_fw_t *phydsp_fw = NULL;

	if (txchains == -1) {
		txchains = wlc_phydsp_get_hw_txchains(wlc_hw->wlc);
	}

	WL_PRINT(("wl%d: %s for corerev=%d & Ntx=%d: ", wlc_hw->unit, __FUNCTION__,
	          wlc_hw->corerev, txchains));

	if ((D11REV_IS(wlc_hw->corerev, 134) && (txchains == 2)) ||
	     D11REV_IS(wlc_hw->corerev, 135) || D11REV_IS(wlc_hw->corerev, 137) ||
	    (D11REV_IS(wlc_hw->corerev, 138) && (txchains == 2)) ||
	     D11REV_IS(wlc_hw->corerev, 139) || D11REV_IS(wlc_hw->corerev, 140)) {
		/* 6716 2x2 mode (43720), 6765, 6766 2x2 slice, 6711 2x2/2+1 modes, 6764 */
		phydsp_fw = &phydsp_11be_2x2_fw;
		WL_PRINT(("2x2 11be"));
	} else if (D11REV_IS(wlc_hw->corerev, 138)) {
		/* 6711 */
		phydsp_fw = &phydsp_11be_3x3_fw;
		WL_PRINT(("3x3 11be"));
	} else if (D11REV_IS(wlc_hw->corerev, 134) || D11REV_IS(wlc_hw->corerev, 136)) {
		/* 6716, 6766 4x4 slice */
		phydsp_fw = &phydsp_11be_4x4_wav2_fw;
		WL_PRINT(("4x4 11be wav2"));
	} else if (PHYDSP_IS_11BN(wlc_hw->corerev)) {
		/* the unified FW for 11BN chips */
		phydsp_fw = &phydsp_11bn_4x4_fw;
		WL_PRINT(("4x4 11bn"));
	} else {
		WL_PRINT(("NOT FOUND !!!\n"));
		ASSERT(0);
	}
	WL_PRINT((" ver %d.%d\n", d11phydspcode_major, d11phydspcode_minor));

	*fw = phydsp_fw;
}

wlc_phydsp_info_t *
BCMATTACHFN(wlc_phydsp_attach)(wlc_info_t *wlc)
{
	wlc_pub_t *pub = wlc->pub;
	wlc_phydsp_info_t *phydsp;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	const phydsp_fw_t *phydsp_fw = NULL;
	wlc_stf_srom_params_t stf_params;
	int t;

	// bool fw_loaded = FALSE;
	wlc_hw->phydsp_loaded = FALSE;

	// get txchain in SROM
	t = 0;
	if (wlc_stf_srom_params(wlc_hw, wlc->pub->vars, &stf_params) == BCME_OK) {
		t = WLC_BITSCNT(stf_params.hw_txchain_cap_bmp);
		WL_PRINT(("PHYDSP: STF SROM Params: hw cap 0x%x/0x%x "
			"sw 0x%x/0x%x swmask 0x%x c3p1c 0x%x\n",
			stf_params.hw_txchain_cap_bmp, stf_params.hw_rxchain_cap_bmp,
			stf_params.sw_txchain_bmp, stf_params.sw_rxchain_bmp,
			stf_params.sr13_en_sw_txrxchain_mask, stf_params.core3_p1c));
	}

	if ((phydsp = MALLOCZ(wlc->osh, sizeof(wlc_phydsp_info_t))) == NULL) {
		WL_ERROR(("wl%d: %s: phydsp memory alloc. failed\n",
			pub->unit, __FUNCTION__));
		return NULL;
	}
	phydsp->srom_Ntx = t;

// #ifdef DONGLEBUILD
//	fw_loaded = g_phydsp_fw_loaded;
// #endif /*  DONGLEBUILD */

	if (PHYDSP_PRESENT(wlc_hw)) {
		wlc_phydsp_get_fw(wlc_hw, &phydsp_fw, phydsp->srom_Ntx);
		if (phydsp_fw != NULL) {
			// wlc_hw->phydsp_loaded = fw_loaded;
			phydsp->sym_map = phydsp_fw->map;
			phydsp->sym_map_size = phydsp_fw->size;
			phydsp->mu_supported_Ntx = phydsp_fw->ntx;
		} else {
			ASSERT(0);
		}
	}
	phydsp->wlc = wlc;

#if defined(BCMDBG)
	// remove some IOVARs that will be re-defined somewhere else when PHYDSP is absent
	if (!PHYDSP_PRESENT(wlc_hw)) {
		for (t = 0; t < IOV_PHYDSP_LAST; t++) {
			if (phydsp_iovars[t].varid == IOV_MU_GROUP) {
				phydsp_iovars[t] = phydsp_iovars[IOV_PHYDSP_LAST];
				break;
			}
		}
	}
#endif

	if ((wlc_module_register(pub, phydsp_iovars, "phydsp",
		phydsp, wlc_phydsp_doiovar, NULL, NULL, NULL)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
			pub->unit, __FUNCTION__));
		MFREE(wlc->osh, phydsp, sizeof(*phydsp));
		return NULL;
	}
	pub->_phydsp = (phydsp_fw != NULL); // set PHYDSP_ENAB()

#if defined(BCMDBG)
	if (PHYDSP_ENAB(pub)) {
		wlc_dump_add_fns(wlc, "phydsp_counters", wlc_dump_phydsp_counters, NULL, wlc);
		wlc_dump_add_fns(wlc, "phydsp_msgs", wlc_dump_phydsp_msgs, NULL, wlc);
		wlc_dump_add_fns(wlc, "mmu_ppdu_info", wlc_dump_mmu_ppdu_info, NULL, wlc);
		wlc_dump_add_fns(wlc, "mu_group", wlc_dump_mu_group, wlc_dump_mu_grp_clr, wlc);
		wlc_dump_add_fns(wlc, "txbf_ppr_tbl", wlc_dump_txbf_ppr_tbl, NULL, wlc);
	}
#endif

	return phydsp;
}

void
BCMATTACHFN(wlc_phydsp_detach)(wlc_phydsp_info_t *phydsp)
{
	wlc_info_t *wlc;

	if (!phydsp)
		return;

	wlc = phydsp->wlc;
	wlc_module_unregister(wlc->pub, "phydsp", phydsp);
	MFREE(wlc->osh, phydsp, sizeof(*phydsp));
}

void
BCMINITFN(wlc_phydspfw_download)(wlc_hw_info_t *wlc_hw)
{
	wlc_phydsp_info_t *phydsp = wlc_hw->wlc->phydsp;
	const phydsp_fw_t *phydsp_fw = NULL;
#ifdef PHYDSP_11BN_4X4_ENAB
	uint16 chk;
	int txchains;
#endif

	WL_PRINT(("wl%d: %s, corerev=%d, phyrev=%d.%d, srom_Ntx=%d\n",
		wlc_hw->unit, __FUNCTION__, wlc_hw->corerev,
		wlc_hw->band->phyrev, wlc_hw->band->phy_minor_rev, phydsp->srom_Ntx));

	if (wlc_hw->phydsp_loaded) {
		WL_INFORM(("wl%d: PHYDSP FW already loaded\n", wlc_hw->unit));
		/* always downlaod the firmware and enable the phyCm7 again; */
	}

	// re-check PHYDSP FW info in case stf->txchain is changed
	wlc_phydsp_get_fw(wlc_hw, &phydsp_fw, -1);
	ASSERT(phydsp_fw != NULL);

	/* Always reset the CM7. Start by disabling core, and enabling clocks, then put it in
	 * reset. Wait a little bit, then remove the reset. Keep clocks enabled for all
	 * sitautions. Note: while CM7 is in reset the ITCM and DTCM are inaccessible. write
	 * will not go through (no error though), and read will return 0.
	 */
	{
		uma_pa_t phydsp_ctrl_pa = wlc_hw->cm_base_pa + CM_CLUSTER_REGS_OFFST +
			CM7_CONTROL(wlc_hw->osh);
		/* Only enable clocks, remove anything else */
		uma_write32_pa(wlc_hw->cm_window, phydsp_ctrl_pa, CM_CONTROL_CORE_CLK_EN);
		OSL_DELAY(10);
		/* Set the reset */
		uma_write32_pa(wlc_hw->cm_window, phydsp_ctrl_pa,
			CM_CONTROL_CORE_CLK_EN | CM_CONTROL_CORE_RST);
		OSL_DELAY(10);
		/* Remove reset, and ready to upload FW */
		uma_write32_pa(wlc_hw->cm_window, phydsp_ctrl_pa, CM_CONTROL_CORE_CLK_EN);
		OSL_DELAY(5);

		/* FW to PHYDSP ITCM */
		uma_write_pa(wlc_hw->cm_window,
			wlc_hw->cm_base_pa + PHYDSP_INSTR_SEL(wlc_hw->osh),
			DISCARD_QUAL(phydsp_fw->code, void), phydsp_fw->code_size * sizeof(uint32));

#ifdef PHYDSP_11BN_4X4_ENAB
		/* set phyrev in DTCM to 0xfefe */
		if (PHYDSP_IS_11BN(wlc_hw->corerev)) { // for 11BN chips
			PHYDSP_DTCM_SETVAL16(wlc_hw, phyrev, 0xfefe);
		}
#endif
		OSL_DELAY(5);

		/* CM7: Enable clock and core */
		uma_write32_pa(wlc_hw->cm_window, phydsp_ctrl_pa,
			CM_CONTROL_CORE_CLK_EN | CM_CONTROL_CORE_EN);
		OSL_DELAY(5);
	}
#ifdef PHYDSP_11BN_4X4_ENAB
	/* check if phyrev in DTCM has been reset to 0: PHYCM7 is ready */
	if (PHYDSP_IS_11BN(wlc_hw->corerev)) { // for 11BN chips
		do {
			PHYDSP_DTCM_GETVAL16(wlc_hw, phyrev, &chk);
		} while (chk != 0);
	}
#endif

	phydsp->sym_map = phydsp_fw->map;
	phydsp->sym_map_size = phydsp_fw->size;
	phydsp->mu_supported_Ntx = phydsp_fw->ntx;
	phydsp->fw_rev = PHYDSP_FW_REV;

#ifdef PHYDSP_11BN_4X4_ENAB
	/* write phyrev to DTCM and then FW can config memory mapping accordingly */
	if (PHYDSP_IS_11BN(wlc_hw->corerev)) { // for 11BN chips
		// set MU_NTX
		txchains = wlc_phydsp_get_hw_txchains(wlc_hw->wlc);
		if ((txchains > 0) && (txchains <= phydsp_fw->ntx)) { // sanity check
			phydsp->mu_supported_Ntx = txchains;
		}
		PHYDSP_DTCM_SETVAL16(wlc_hw, MU_NTX, phydsp->mu_supported_Ntx);
		// set corerev
		PHYDSP_DTCM_SETVAL16(wlc_hw, corerev, wlc_hw->corerev);
		// set phyrev
		PHYDSP_DTCM_SETVAL16(wlc_hw, phyrev, wlc_hw->band->phyrev);
		PHYDSP_DTCM_SETVAL16_OFFSET(wlc_hw, phyrev, 1, wlc_hw->band->phy_minor_rev);
		WL_INFORM(("wl%d: set corerev=%d & phyrev=%d.%d & MU_NTX=%d to PHYCM7 DTCM\n",
			wlc_hw->unit, wlc_hw->corerev,
			wlc_hw->band->phyrev, wlc_hw->band->phy_minor_rev,
			phydsp->mu_supported_Ntx));
	}
#endif /* PHYDSP_11BN_4X4_ENAB */

	wlc_hw->phydsp_loaded = TRUE;

	WL_PRINT(("wl%d: %s done! FW_Ntx=%d\n",
		wlc_hw->unit, __FUNCTION__, phydsp->mu_supported_Ntx));
}

int
wlc_phydsp_mu_txchains(wlc_info_t *wlc)
{
	if (wlc->phydsp) {
		return wlc->phydsp->mu_supported_Ntx;
	}
	return 0;
}

#if defined(BCMDBG)
/* dump phydsp code info */
void
BCMPAGEABLEFN(wlc_phydsp_code_info)(wlc_info_t *wlc, struct bcmstrbuf *b)
{
	bcm_bprintf(b, "phydsp code ver %d.%d\n", d11phydspcode_major, d11phydspcode_minor);
}

static int
BCMPAGEABLEFN(wlc_dump_phydsp_counters)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	uint32 data32[8] = {0};
	uint16 data16[8] = {0};
	uint32 dtcm_addr;
#if (PHYDSP_FW_REV >= PHYDSP_FW_REV_NUM(2, 28))
	uint16 valarray[4] = {0};
#endif

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		bcm_bprintf(b, "PHYDSP FW is not loaded!\n");
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	// display FW version first
	wlc_phydsp_code_info(wlc, b);

	wlc_cm_shmem_read32(wlc_hw, CM_SHMEM_BYTEOFFSET_M2V>>2, 4, &data32[0]);
	wlc_cm_shmem_read32(wlc_hw, CM_SHMEM_BYTEOFFSET_V2M>>2, 4, &data32[4]);
	bcm_bprintf(b,
		"MAC-PHY IPC info in CM-SHMEM:\n"
		"    M2V_cnt sent/rcv 0x%x / 0x%x, wp/rp 0x%04x / 0x%04x\n"
		"    V2M_cnt sent/rcv 0x%x / 0x%x, wp/rp 0x%04x / 0x%04x\n",
		data32[0], data32[2],
		(CM_SHMEM_BYTEOFFSET_M2V+16+data32[1])>>1,
		(CM_SHMEM_BYTEOFFSET_M2V+16+data32[3])>>1,
		data32[4], data32[6],
		(CM_SHMEM_BYTEOFFSET_V2M+16+data32[5])>>1,
		(CM_SHMEM_BYTEOFFSET_V2M+16+data32[7])>>1);

	bcm_bprintf(b, "CM IPC REGS:\n");
	wlc_cm_ipcregs_status_read(wlc_hw, data32);
	bcm_bprintf(b,
		"    status: 0x%08x 0x%08x 0x%08x 0x%08x\n",
		data32[0], data32[1], data32[2], data32[3]);
	wlc_cm_ipcregs_chan_read(wlc_hw, 24, data32);
	bcm_bprintf(b,
		"    IPC phy2mac(24) / mac2phy(48): 0x%08x %d %d %d",
		data32[0], data32[1], data32[2], data32[3]);
	wlc_cm_ipcregs_chan_read(wlc_hw, 48, data32);
	bcm_bprintf(b, " / 0x%08x %d %d %d\n",
		data32[0], data32[1], data32[2], data32[3]);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, irqcnt);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr+255, 1, &data16[0]); // total
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr+56,  1, &data16[1]); // mac2phy
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr+100, 1, &data16[2]); // HMP
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr+112, 1, &data16[3]); // V2M SHMDMA
	PHYDSP_DTCM_GETVAL32(wlc_hw, hmp_v2m_cnt, &data32[0]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, v2m_shmdma_rualloc_cnt, &data16[4]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, v2m_shmdma_others_cnt, &data16[5]);
	bcm_bprintf(b,
		"Interrupt counters: 0x%04x\n"
		"    MAC2PHY:        0x%04x\n"
		"    HMP done:       0x%04x\n"
		"    V2M SHM-DMA:    0x%04x (HMP 0x%x, others 0x%x/0x%x)\n",
		data16[0], data16[1], data16[2], data16[3],
		data32[0], data16[4], data16[5]);

#if (PHYDSP_FW_REV >= PHYDSP_FW_REV_NUM(2, 28))

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_m2v_nuser_cnt_vht);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[0]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_v2m_nuser_cnt_vht);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[4]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);

	bcm_bprintf(b, "Grouping cnts: Nuser= 1      2      3      4      5  (user reset)\n");
	bcm_bprintf(b, "    VHT request:   ---- %6d %6d %6d %6d\n", data16[0],
			data16[1], data16[2], data16[3]);
	bcm_bprintf(b, "    VHT response: %5d %6d %6d %6d\n", data16[4],
			data16[5], data16[6], data16[7]);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_m2v_nuser_cnt_he);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[0]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_v2m_nuser_cnt_he);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[4]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);
	bcm_bprintf(b, "     HE request:   ---- %6d %6d %6d %6d\n", data16[0],
			data16[1], data16[2], data16[3]);
	bcm_bprintf(b, "     HE response: %5d %6d %6d %6d\n", data16[4],
			data16[5], data16[6], data16[7]);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_m2v_nuser_cnt_eht);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[0]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_v2m_nuser_cnt_eht);
	wlc_phydsp_dtcm_read(wlc_hw, dtcm_addr, 4, &data16[4]);
	wlc_phydsp_dtcm_write(wlc_hw, dtcm_addr, 4, valarray);
	bcm_bprintf(b, "    EHT request:   ---- %6d %6d %6d %6d\n", data16[0],
			data16[1], data16[2], data16[3]);
	bcm_bprintf(b, "    EHT response: %5d %6d %6d %6d\n", data16[4],
			data16[5], data16[6], data16[7]);

	bcm_bprintf(b, "HMP counters:\n");
	PHYDSP_DTCM_GETVAL16(wlc_hw, hmp_cmd_cnt, &data16[0]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, hmp_v2m_cnt, &data16[1]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, hmp_wait_cnt, &data16[2]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, hmp_seqnum, &data16[4]);
	PHYDSP_DTCM_GETVAL32(wlc_hw, hmp_err_txvhdr, &data32[0]);
	PHYDSP_DTCM_GETVAL32(wlc_hw, hmp_err_decimvp, &data32[1]);
	PHYDSP_DTCM_GETVAL32(wlc_hw, hmp_err_fullmvp, &data32[2]);
	bcm_bprintf(b, "    cmd/v2m/wait: %d %d %d\n",
			data16[0], data16[1], data16[2]);
	bcm_bprintf(b, "    hmp_seqnum:   0x%04x (addr 0x%04x)\n",
			data16[4], PHYDSP_SHARED_OFFSET(wlc_hw, hmp_seqnum));
	bcm_bprintf(b, "    errflag hdr/deci/full: 0x%04x_0x%04x 0x%04x_0x%04x 0x%04x_0x%04x\n",
			(data32[0] & 0xffff), ((data32[0] >> 16) & 0xffff),
			(data32[1] & 0xffff), ((data32[1] >> 16) & 0xffff),
			(data32[2] & 0xffff), ((data32[2] >> 16) & 0xffff));

	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_en,        &data16[4]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_active,    &data16[5]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_mode,      &data16[6]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_cnt,       &data16[0]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_err,       &data16[1]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_dis_cnt,   &data16[2]);
	PHYDSP_DTCM_GETVAL16(wlc_hw, snr_calib_reset_cnt, &data16[3]);
	bcm_bprintf(b, "SNR calibration: ena=%d/%d (mode 0x%04x)\n",
			data16[4], data16[5], data16[6]);
	bcm_bprintf(b, "    cnt/err/dis/reset: %d %d %d %d\n",
			data16[0], data16[1], data16[2], data16[3]);
#endif /* >= v2.28 */

	bcm_bprintf(b,
		"Important PHYDSP DTCM address:\n"
		"    M2V buf0/1:            0x%04x / 0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf0),
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf1),
		PHYDSP_SHARED_SIZE(wlc_hw, mac2phy_buf1));
#if (PHYDSP_FW_REV <= PHYDSP_FW_REV_NUM(2, 17))
	bcm_bprintf(b,
		"    sounding M2V buf:      0x%04x / 0x%04x / 0x%04x (size=%d)\n"
		"             V2M buf:      0x%04x / 0x%04x / 0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_eht),
		PHYDSP_SHARED_SIZE(wlc_hw, mac2phy_buf_sounding_eht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_eht),
		PHYDSP_SHARED_SIZE(wlc_hw, phy2mac_buf_sounding_eht));
#endif /* <= v2.17 */
	bcm_bprintf(b,
		"    grouping M2V buf:      0x%04x / 0x%04x / 0x%04x (size=%d)\n"
		"             V2M buf:      0x%04x / 0x%04x / 0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_eht),
		PHYDSP_SHARED_SIZE(wlc_hw, mac2phy_buf_grouping_eht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_eht),
		PHYDSP_SHARED_SIZE(wlc_hw, phy2mac_buf_grouping_eht));
	bcm_bprintf(b,
		"    grouping history buf:  0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, grouping_history_buf),
		PHYDSP_SHARED_SIZE(wlc_hw, grouping_history_buf));
	bcm_bprintf(b,
		"    IRQ cnt (interrupt):   0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, irqcnt),
		PHYDSP_SHARED_SIZE(wlc_hw, irqcnt));
	bcm_bprintf(b,
		"    PPR table:             0x%04x (size=%d)\n"
		"    STA rate_cap:          0x%04x (size=%d)\n"
		"    SNR calib value:       0x%04x (size=%d)\n",
		PHYDSP_SHARED_OFFSET(wlc_hw, txbf_ppr_tbl),
		PHYDSP_SHARED_SIZE(wlc_hw, txbf_ppr_tbl),
		PHYDSP_SHARED_OFFSET(wlc_hw, mcs_map),
		PHYDSP_SHARED_SIZE(wlc_hw, mcs_map),
		PHYDSP_SHARED_OFFSET(wlc_hw, snr_calib_value),
		PHYDSP_SHARED_SIZE(wlc_hw, snr_calib_value));

	return BCME_OK;
}

static void
wlc_print_msg(struct bcmstrbuf *b, wlc_hw_info_t *wlc_hw, char* tag,
		uint32 m2v_addr, uint32 v2m_addr)
{
	uint16 i, len;
	uint16 msg_m2v[64] = {0};
	uint16 msg_v2m[16] = {0};

	bcm_bprintf(b, "  %s:", tag);
	wlc_phydsp_dtcm_read(wlc_hw, m2v_addr, 64, msg_m2v);
	if (msg_m2v[0] == 0) {
		bcm_bprintf(b, " ----\n");
	} else {
		bcm_bprintf(b, "\n");
		len = (msg_m2v[0] & 0xff) >> 1;
		bcm_bprintf(b, "    m2v:");
		for (i = 0; i < len; i++) {
			bcm_bprintf(b, " 0x%04x", msg_m2v[i]);
			if ((i == (len - 1)) || ((i & 0xf) == 0xf)) {
				bcm_bprintf(b, "\n");
			}
		}
		wlc_phydsp_dtcm_read(wlc_hw, v2m_addr, 16, msg_v2m);
		len = (msg_v2m[0] & 0xff) >> 1;
		bcm_bprintf(b, "    v2m:");
		for (i = 0; i < len; i++) {
			bcm_bprintf(b, " 0x%04x", msg_v2m[i]);
			if ((i == (len - 1)) || ((i & 0xf) == 0xf)) {
				bcm_bprintf(b, "\n");
			}
		}
	}
}

static int
BCMPAGEABLEFN(wlc_dump_phydsp_msgs)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	// uint16 i, len;
	// uint16 msg_m2v[64] = {0};
	// uint16 msg_v2m[16] = {0};
	// uint32 dtcm_addr;

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		bcm_bprintf(b, "PHYDSP FW is not loaded!\n");
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

#if (PHYDSP_FW_REV <= PHYDSP_FW_REV_NUM(2, 17))
	bcm_bprintf(b, "Latest sounding update messages:\n");
	wlc_print_msg(b, wlc_hw, "VHT",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_vht));
	wlc_print_msg(b, wlc_hw, " HE",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_he));
	wlc_print_msg(b, wlc_hw, "EHT",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_sounding_eht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_sounding_eht));
#endif
	bcm_bprintf(b, "Latest grouping request messages:\n");
	wlc_print_msg(b, wlc_hw, "VHT",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_vht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_vht));
	wlc_print_msg(b, wlc_hw, " HE",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_he),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_he));
	wlc_print_msg(b, wlc_hw, "EHT",
		PHYDSP_SHARED_OFFSET(wlc_hw, mac2phy_buf_grouping_eht),
		PHYDSP_SHARED_OFFSET(wlc_hw, phy2mac_buf_grouping_eht));

	return BCME_OK;
}

static int
BCMPAGEABLEFN(wlc_dump_mmu_ppdu_info)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	uint16 n, m, len, nusr, val, ipc_cnt, *info;
	mmuppdu_info_t mmuppdu_info_buf[16];

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		bcm_bprintf(b, "PHYDSP FW is not loaded!\n");
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	len = 16 * sizeof(mmuppdu_info_t) / 2; // byte to int16 size
	info = (uint16*)(&mmuppdu_info_buf[0]);

	PHYDSP_DTCM_GETVAL16(wlc_hw, mmuppduinfo_ipc_cnt, &ipc_cnt);
	if (ipc_cnt == 0) {
		bcm_bprintf(b, "No MMU PPDU info from MAC...\n");
		bcm_bprintf(b, "Check if test build is supported ");
		bcm_bprintf(b, "or enable it by corresponding hostflag bit4\n");
		bcm_bprintf(b, "  wl pmac shmx -r 0xd -w <val> or wl shmemx 0x1a <val>\n");
		return BCME_OK;
	}

	PHYDSP_DTCM_GETBUF16(wlc_hw, mmuppdu_info, info, len);
	bcm_bprintf(b, "Latest 16 MMU-precoder history:\n");
	bcm_bprintf(b, "seqNum vIdx N  ");
	bcm_bprintf(b, "txvIdx       ");         /* %2d:    (2+1)*4+1=13 */
	bcm_bprintf(b, "txMCS                "); /* %2ds%d: (4+1)*4+1=21 */
	bcm_bprintf(b, "txCnt                "); /* %4d:    (4+1)*4+1=21 */
	bcm_bprintf(b, "txPER\n");               /* %2d%%                */
	for (n = 0; n < 16; n++) {
		nusr = mmuppdu_info_buf[n].nusr;
		if ((nusr == 0) || (nusr > PHYDSP_GRP_USERS_MAX)) {
			continue;
		}
		bcm_bprintf(b, "0x%04x  %d  %d  ", mmuppdu_info_buf[n].seqnum,
		                                   mmuppdu_info_buf[n].vidx, nusr);
		for (m = 0; m < nusr; m++) {
			bcm_bprintf(b, "%2d ", mmuppdu_info_buf[n].usr[m].txvidx);
		}
		for (m = nusr; m < PHYDSP_GRP_USERS_MAX; m++) {
			bcm_bprintf(b, "   "); // 2+1
		}
		bcm_bprintf(b, " ");
		for (m = 0; m < nusr; m++) {
			val = mmuppdu_info_buf[n].usr[m].nssmcs;
			bcm_bprintf(b, "%2dx%d ", (val & 0xf), ((val >> 4) & 0xf)+1);
		}
		for (m = nusr; m < PHYDSP_GRP_USERS_MAX; m++) {
			bcm_bprintf(b, "     "); // 4+1
		}
		bcm_bprintf(b, " ");
		for (m = 0; m < nusr; m++) {
			bcm_bprintf(b, "%4d ", mmuppdu_info_buf[n].usr[m].txcnt);
		}
		for (m = nusr; m < PHYDSP_GRP_USERS_MAX; m++) {
			bcm_bprintf(b, "     "); // 4+1
		}
		bcm_bprintf(b, " ");
		for (m = 0; m < nusr; m++) {
			bcm_bprintf(b, "%2d%% ", mmuppdu_info_buf[n].per[m]);
		}
		for (m = nusr; m < PHYDSP_GRP_USERS_MAX; m++) {
			bcm_bprintf(b, "    "); // 3+1
		}
		bcm_bprintf(b, "\n");
	}

	bcm_bprintf(b, "\nCommands to show raw data in SHMEM:\n");
	bcm_bprintf(b, "  wl cm_shmem 0x%x 8 -b 32 -c 4; wl cm_shmem 0x%x 320 -b 16 -c 10\n",
	               (CM_SHMEM_BYTEOFFSET_MMU_PPDU_INFO >> 1),
	               (CM_SHMEM_BYTEOFFSET_MMU_PPDU_INFO >> 1) + 8);

	return BCME_OK;
}

static int
BCMPAGEABLEFN(wlc_dump_mu_group)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	uint16 m, n;
	uint16 mu_grp_hist[PHYDSP_GRP_HIST_BUFSIZE] = {0};
	uint16 forced_group = 0, forced_group_num = 0, forced_group_mcs = 0, msg_len = 0;
	v2m_msg_grp_v5_t* grp;
	forced_grp_t* fgrp;

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		bcm_bprintf(b, "PHYDSP FW is not loaded!\n");
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	bcm_bprintf(b, "wlc_dump_mu_group\n");
#ifdef MU_FGRPIDX_FROM_LINKIDX
	// mucidx_to_linkmemidx and number of MU clients
	uint16 mucidx2link[MUCLIENT_NUM], Nmuc = 0;
	// get MU STAs' linkmemIdx
	Nmuc = wlc_mutx_mu_clients_get_linkidxlist(wlc->mutx, mucidx2link);
	bcm_bprintf(b, "wlc_mutx_mu_clients_get_linkidxlist: Nmuc=%d\n", Nmuc);
	if (Nmuc > 0) {
		bcm_bprintf(b, "MU clients: linkmemIdx\n");
		for (m = 0; m < Nmuc; m++) {
			bcm_bprintf(b, "       [%d]  %2d\n", m, mucidx2link[m]);
		}
	}
#else
	Nmuc = 0; // no index conversion
#endif /* MU_FGRPIDX_FROM_LINKIDX */

	PHYDSP_DTCM_GETVAL16(wlc_hw, grouping_forced, &forced_group);
	forced_group_num = PHYDSP_GRP_FORCED_NUM(forced_group);
	bcm_bprintf(b, "Grouping Mode: ");
	if (forced_group > 0) {
		PHYDSP_DTCM_GETVAL16(wlc_hw, grouping_forced_mcs, &forced_group_mcs);
		bcm_bprintf(b, "forced %d groups, fixed_rate=%d\n",
		            forced_group_num, forced_group_mcs);
	} else {
		bcm_bprintf(b, "auto\n");
	}

	// forced grouping options
	if (forced_group > 0) {
		PHYDSP_DTCM_GETBUF16(wlc_hw, grouping_forced_buf, mu_grp_hist,
		                     forced_group_num*PHYDSP_GRP_FORCED_SIZE);
		for (m = 0; m < forced_group_num; m++) {
			fgrp = (forced_grp_t*)(&mu_grp_hist[PHYDSP_GRP_FORCED_SIZE*m]);
			bcm_bprintf(b, "  Forced option %d :", m);
			for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
				if (fgrp->usr[n].rate != 0xff) {
					bcm_bprintf(b, " 0x%02x%02x", fgrp->usr[n].uIdx,
					                              fgrp->usr[n].rate);
				}
			}
			bcm_bprintf(b, "\n");
		}
	}

	// grouping history: up to 7 groups
	PHYDSP_DTCM_GETBUF16(wlc_hw, grouping_history_buf, mu_grp_hist, PHYDSP_GRP_HIST_BUFSIZE);
	bcm_bprintf(b, "Latest recommended groups:\n");
	msg_len = (4 + 3*PHYDSP_GRP_USERS_MAX) * 2; // v2m v5.0
	for (m = 0; m < PHYDSP_GRP_HIST_NUM; m++) {
		grp = (v2m_msg_grp_v5_t*)(&mu_grp_hist[PHYDSP_GRP_HIST_SIZE*m]);
		if (grp->hdr.bytelen == msg_len) {
#ifdef MU_FGRPIDX_FROM_LINKIDX
			if ((grp->hdr.msgID == V2M_V5_MSGID_GRP_EHT) && (Nmuc > 0)) {
				for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
					grp->usr[n].fgrpIdx = wlc_linkmemidx_to_mucidx(
					                        grp->usr[n].linkIdx,
					                        Nmuc, mucidx2link);
				}
			}
#endif /* MU_FGRPIDX_FROM_LINKIDX */
			bcm_bprintf(b, "  Group %d (0x%04x): ", m, grp->hdr.seqnum);
			for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
				if (grp->usr[n].txvIdx != MU_TXVIDX_INVALID) {
					bcm_bprintf(b, "0x%02x%02x ",
					                grp->usr[n].fgrpIdx, grp->usr[n].rate);
				} else {
					bcm_bprintf(b, " ----  ");
				}
			}
			if (grp->hdr.msgID == V2M_V5_MSGID_GRP_HE) {
				bcm_bprintf(b, "(HE)   ");
			} else if (grp->hdr.msgID == V2M_V5_MSGID_GRP_EHT) {
				bcm_bprintf(b, "(EHT)  ");
			} else {
				bcm_bprintf(b, "(GID=%d)", GID_FROM_GRPINFO(grp->hdr.group_info));
			}
			bcm_bprintf(b, "  [SINR:");
			for (n = 0; n < PHYDSP_GRP_USERS_MAX; n++) {
				if (grp->usr[n].txvIdx != MU_TXVIDX_INVALID) {
					bcm_bprintf(b, " %2d", grp->usr[n].snr);
				} else {
					bcm_bprintf(b, " --");
				}
			}
			bcm_bprintf(b, "]\n");
		} else {
			break;
		}
	}

	return BCME_OK;
}

static int
BCMPAGEABLEFN(wlc_dump_mu_grp_clr)(void *ctx)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	uint16 m;
	uint32 dtcm_addr;

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	dtcm_addr = PHYDSP_SHARED_OFFSET(wlc_hw, grouping_history_buf) +
	                                         PHYDSP_GRP_HIST_SIZE*(PHYDSP_GRP_HIST_NUM-1);

	// clear group history bytelen from the oldest group, 7 group historys
	for (m = 0; m < PHYDSP_GRP_HIST_NUM; m++) {
		wlc_phydsp_dtcm_setval16(wlc_hw, dtcm_addr, 1, 0);
		dtcm_addr -= PHYDSP_GRP_HIST_SIZE;
	}

	return BCME_OK;
}

static void
BCMPAGEABLEFN(wlc_print_qdb)(struct bcmstrbuf *b, uint16 val_qdb, char* prefix, char* postfix)
{
	uint8 frac[4] = {0, 25, 50, 75};
	bcm_bprintf(b, "%s%2d.%02d%s", prefix, (val_qdb >> 2), frac[val_qdb & 0x0003], postfix);
}

static void
BCMPAGEABLEFN(wlc_dump_ppr_tbl)(void *ctx, struct bcmstrbuf *b, bool ffmt)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	uint16 k, n, m;
	uint16 bw, ntx;
	uint16 offset, ppr[WL_RATESET_SZ_EHT_MCS];

	bw = WLC_BITSCNT(wlc->band->bw_cap);
	ntx = wlc->phydsp->mu_supported_Ntx;

	offset = 0;
	for (k = 0; k < bw; k++) {
		bcm_bprintf(b, "BW%d\n", (20*(1<<k)));
		for (n = 0; n < 5; n++) {
			PHYDSP_DTCM_GETBUF16_OFFSET(wlc_hw, txbf_ppr_tbl, offset, ppr,
				WL_RATESET_SZ_EHT_MCS);
			/* fixed amount of 16-MCS * 16bit ppr entries per Nss is reserved */
			offset += (WL_RATESET_SZ_EHT_MCS + 2);
			if (n > ntx) { break; }
			if (n < 4) {
				bcm_bprintf(b, "TXBF Nss%d: ", n+1);
			} else {
				bcm_bprintf(b, "     Nss4: ");
			}
			for (m = 0; m < WL_RATESET_SZ_EHT_MCS; m++) {
				wlc_print_qdb(b, MUPPR(ppr, m, ffmt), "", " ");
			}
			bcm_bprintf(b, "\n");
		}
	}
}

static int
BCMPAGEABLEFN(wlc_dump_txbf_ppr_tbl)(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	/* IOVAR works only if PHYDSP FW is loaded */
	if (!wlc_hw->phydsp_loaded) {
		bcm_bprintf(b, "PHYDSP FW is not loaded!\n");
		return BCME_UNSUPPORTED;
	}

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	bcm_bprintf(b, "TXBF PPR table (backoff in dB)\n");

	bcm_bprintf(b, "\nVHT:        ");
	bcm_bprintf(b, "MCS0        MCS2        MCS4              MCS7        ");
	bcm_bprintf(b, "MCS9       MCS11       MCS13\n");
	wlc_dump_ppr_tbl(ctx, b, 0);

	bcm_bprintf(b, "\nHE/EHT/UHR: ");
	bcm_bprintf(b, "MCS0        MCS2        MCS4              MCS7        ");
	bcm_bprintf(b, "MCS9       MCS11       MCS13\n");
	wlc_dump_ppr_tbl(ctx, b, 1);

	return BCME_OK;
}
#endif

static int
wlc_cm_mem_selection(wlc_hw_info_t *wlc_hw, uint16 sel, uma_pa_t *base_pa, uint32 *mem_max)
{
	uint32 offset;

	if (sel == PHYDSP_ACCESS_ITCM) {
		offset = PHYDSP_INSTR_SEL(wlc_hw->osh);
		*mem_max = PHYDSP_ITCM_OFFSET_MAX;
	} else if (sel == PHYDSP_ACCESS_DTCM) {
		offset = PHYDSP_DATA_SEL(wlc_hw->osh);
		*mem_max = PHYDSP_DTCM_OFFSET_MAX_16KB;
	} else if (sel == PHYDSP_ACCESS_SHMEM) {
		offset = CM_SHMEM_REGS_OFFST(wlc_hw->osh);
		*mem_max = PHYDSP_SHMEM_OFFSET_MAX;
	} else if (sel == PHYDSP_ACCESS_IPCREGS) {
		offset = CM_IPC_REGS_OFFST(wlc_hw->osh);
		*mem_max = PHYDSP_IPCREG_OFFSET_MAX;
	} else {
		return BCME_ERROR;
	}

	*base_pa = wlc_hw->cm_base_pa + offset;
	return BCME_OK;
}

/* read phydsp memory to a buffer starting from 'offset' of length 'len',
 * both 'offset' and 'len' are count of uint16's
 * data is corrupted if writing 2 bytes using partial byte strobe.
 * NIC400 IP doesn't support it
 */
int
wlc_phydsp_read(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 *val, uint16 sel)
{
	uint16 i, len_32, offset_is_odd;
	uma_pa_t base_pa;
	uint32 mem_max, data, offset_32;

	if (!wlc_hw->clk) {
		return BCME_NOCLK;
	}

	if ((sel == PHYDSP_ACCESS_DTCM) && (offset == PHYDSP_ADDR_INVALID)) {
		return BCME_ERROR;
	}

	if (wlc_cm_mem_selection(wlc_hw, sel, &base_pa, &mem_max) == BCME_ERROR) {
		return BCME_ERROR;
	}

	if ((offset + len) > mem_max) {
		return BCME_RANGE;
	}

	offset_is_odd = offset % 2;
	offset_32 = offset >> 1;
	if (offset_is_odd) {
		data = uma_read32_pa(wlc_hw->cm_window, base_pa + offset_32 * sizeof(uint32));
		val[0] = (data >> 16) & 0xffff;
		offset_32++;
		len--;
	}

	len_32 = len >> 1;
	for (i = 0; i < len_32; i++) {
		data = uma_read32_pa(wlc_hw->cm_window,
			base_pa + (offset_32 + i) * sizeof(uint32));
		val[2*i + offset_is_odd] = data & 0xffff;
		val[2*i + 1 + offset_is_odd] = (data >> 16) & 0xffff;
	}

	if (len % 2 == 1) {
		data = uma_read32_pa(wlc_hw->cm_window,
			base_pa + (offset_32 + len_32) * sizeof(uint32));
		val[len + offset_is_odd - 1] = data & 0xffff;
	}

	return BCME_OK;
}

/* write phydsp memory with a value from 'offset' of length 'len',
 * both 'offset' and 'len' are count of uint16's
 * data is corrupted if writing 2 bytes using partial byte strobe.
 * NIC400 IP doesn't support it
 */
int
wlc_phydsp_write(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 *val, uint16 sel)
{
	uint16 i, len_32, offset_is_odd;
	uma_pa_t base_pa;
	uint32 mem_max, data, offset_32;

	if (!wlc_hw->clk) {
		return BCME_NOCLK;
	}

	if ((sel == PHYDSP_ACCESS_DTCM) && (offset == PHYDSP_ADDR_INVALID)) {
		return BCME_ERROR;
	}

	if (wlc_cm_mem_selection(wlc_hw, sel, &base_pa, &mem_max) == BCME_ERROR) {
		return BCME_ERROR;
	}

	if ((offset + len) > mem_max) {
		return BCME_RANGE;
	}

	offset_is_odd = offset % 2;
	offset_32 = offset >> 1;

	if (offset_is_odd) {
		uma_mask32_pa(wlc_hw->cm_window, base_pa + offset_32 * sizeof(uint32),
			0x0000ffff, ((uint32)val[0] << 16));
		offset_32++;
		len--;
	}

	len_32 = len >> 1;

	for (i = 0; i < len_32; i++) {
		data = val[2*i + offset_is_odd] + ((uint32)val[2*i + 1 + offset_is_odd] << 16);
		uma_write32_pa(wlc_hw->cm_window, base_pa + (offset_32 + i) * sizeof(uint32), data);
	}

	if (len % 2 == 1) {
		uma_mask32_pa(wlc_hw->cm_window, base_pa + (offset_32 + len_32) * sizeof(uint32),
			0xffff0000, val[len + offset_is_odd - 1]);
	}

	return BCME_OK;
}

/* read phydsp memory with a value from 'offset' of length 'len',
 * both 'offset' and 'len' are count of uint32's
 */
int
wlc_phydsp_read32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 *val, uint16 sel)
{
	uma_pa_t base_pa;
	uint32 mem_max;

	if (!wlc_hw->clk) {
		return BCME_NOCLK;
	}

	if ((sel == PHYDSP_ACCESS_DTCM) && (offset == PHYDSP_ADDR_INVALID)) {
		return BCME_ERROR;
	}

	if (wlc_cm_mem_selection(wlc_hw, sel, &base_pa, &mem_max) == BCME_ERROR) {
		return BCME_ERROR;
	}

	// OFFSET_MAX is 16-bits unit
	if (((offset + len) * 2) > mem_max) {
		return BCME_RANGE;
	}

	uma_read_pa(wlc_hw->cm_window, base_pa + offset * sizeof(uint32), val,
		len * sizeof(uint32));

	return BCME_OK;
}

/* write phydsp memory with a value from 'offset' of length 'len',
 * both 'offset' and 'len' are count of uint32's
 */
int
wlc_phydsp_write32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 *val, uint16 sel)
{
	uma_pa_t base_pa;
	uint32 mem_max;

	if (!wlc_hw->clk) {
		return BCME_NOCLK;
	}

	if ((sel == PHYDSP_ACCESS_DTCM) && (offset == PHYDSP_ADDR_INVALID)) {
		return BCME_ERROR;
	}

	if (wlc_cm_mem_selection(wlc_hw, sel, &base_pa, &mem_max) == BCME_ERROR) {
		return BCME_ERROR;
	}

	// OFFSET_MAX is 16-bits unit
	if (((offset + len) * 2) > mem_max) {
		return BCME_RANGE;
	}

	uma_write_pa(wlc_hw->cm_window, base_pa + offset * sizeof(uint32), val,
		len * sizeof(uint32));

	return BCME_OK;
}

void wlc_phydsp_dtcm_setval16(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint16 val)
{
	uint16 i, m, n, k;
	uint16 valarray[16];

	m = (len & 0x7ff0) >> 4;
	n = (len & 0x000f);
	k = (m > 0) ? 16 : n;

	for (i = 0; i < k; i++) {
		valarray[i] = val;
	}
	if (m > 0) {
		for (i = 0; i < m; i++) {
			wlc_phydsp_dtcm_write(wlc_hw, offset, 16, valarray);
			offset += 16;
		}
	}
	if (n > 0) {
		wlc_phydsp_dtcm_write(wlc_hw, offset, n, valarray);
	}
}

void wlc_phydsp_dtcm_setval32(wlc_hw_info_t *wlc_hw, uint32 offset, uint16 len, uint32 val)
{
	uint16 i, m, n, k;
	uint32 valarray[16];

	m = (len & 0x7ff0) >> 4;
	n = (len & 0x000f);
	k = (m > 0) ? 16 : n;

	for (i = 0; i < k; i++) {
		valarray[i] = val;
	}
	if (m > 0) {
		for (i = 0; i < m; i++) {
			wlc_phydsp_dtcm_write32(wlc_hw, offset, 16, valarray);
			offset += 16;
		}
	}
	if (n > 0) {
		wlc_phydsp_dtcm_write32(wlc_hw, offset, n, valarray);
	}
}

/* **DO NOT CALL DIRECTLY. USE PHYDSP_SHARED_OFFSET() macro
 * This function is intended to be accessed by PHYDSP_SHARED_OFFSET()
 * 'sym' input is the enumerated symbol defined in d11phydsp_code.h
 * This indexes the sym_map table to retrieve the offset for the
 * particular chip.
 */
uint32
phydsp_shared_offset(wlc_hw_info_t *wlc_hw, unsigned int sym)
{
	wlc_phydsp_info_t *phydsp = wlc_hw->wlc->phydsp;

	ASSERT(sym < phydspfw_symbol_count);

	if (phydsp == NULL)
		return PHYDSP_ADDR_INVALID;

	ASSERT(phydsp->sym_map);
	if ((phydsp->sym_map == NULL) || (phydsp->sym_map_size == NULL))
		return PHYDSP_ADDR_INVALID;

	/* check if DTCM symbol exists */
	if ((phydsp->sym_map[sym] == PHYDSP_SYM_ADDR_INVALID) ||
	    (phydsp->sym_map_size[sym] == PHYDSP_SYM_SIZE_INVALID)) {
		return PHYDSP_ADDR_INVALID;
	}

	ASSERT(phydsp->sym_map[sym] < PHYDSP_DTCM_OFFSET_MAX_16KB);

	return phydsp->sym_map[sym];
}

/* **DO NOT CALL DIRECTLY. USE PHYDSP_SHARED_SIZE() macro
 * The phydsp_shared_offset input is the enumerated input from
 * 'sym' input is the enumerated symbol defined in d11phydsp_code.h
 * This indexes the sym_map table to retrieve the offset for the
 * particular chip.
 */
uint16
phydsp_shared_size(wlc_hw_info_t *wlc_hw, unsigned int sym)
{
	wlc_phydsp_info_t *phydsp = wlc_hw->wlc->phydsp;

	ASSERT(sym < phydspfw_symbol_count);

	if (phydsp == NULL)
		return 0;

	ASSERT(phydsp->sym_map_size);
	if (phydsp->sym_map_size == NULL)
		return 0;

	ASSERT(phydsp->sym_map_size[sym] > 0);

	return phydsp->sym_map_size[sym];
}

/* Update rate capabilites in DTCM for MU user indexed by bfm index */
void
wlc_phydsp_update_ratecap(wlc_info_t *wlc, scb_t *scb, uint16 bfm_index, uint8 bfe_nr)
{
	uint16 mcs_bitmap[MCSSET_LEN];
	uint16 rate_cap = 0, mcscap_sz, mcscap_offset;
	uint8 sgi;
	uint32 offset;

	wlc_scb_ratesel_get_ratecap(wlc->wrsi, scb, &sgi, mcs_bitmap);

	/* unused(8) | nrx(2) | brcmSTA(1) | ldpc(1) | sgi(2) | bw(2) |
	 * mcs_nss0(16) | mcs_nss1(16) | mcs_nss2(16) | mcs_nss3(16)
	 */
	rate_cap = (wlc_scb_ratesel_get_link_bw(wlc, scb) - 1);
	rate_cap |= sgi << PHYDSP_RTCAP_SGI_NBIT;
	if (SCB_HT_LDPC_CAP(scb) || SCB_VHT_LDPC_CAP(wlc->vhti, scb) ||
		SCB_HE_LDPC_CAP(wlc->hei, scb)) {
		rate_cap |= 1 << PHYDSP_RTCAP_LDPC_NBIT;
	}
	if (scb->flags & SCB_BRCM) {
		rate_cap |= 1 << PHYDSP_RTCAP_BCMSTA_NBIT;
	}
	rate_cap |= bfe_nr << PHYDSP_RTCAP_NRX_NBIT;

	offset = PHYDSP_SHARED_OFFSET(wlc->hw, mcs_map);
	mcscap_offset = 3;
	mcscap_sz = 2;

	wlc_phydsp_dtcm_write(wlc->hw, offset + (bfm_index * mcscap_offset), 1, &rate_cap);
	wlc_phydsp_dtcm_write(wlc->hw, offset + 1 + (bfm_index * mcscap_offset),
		mcscap_sz, mcs_bitmap);

	WL_MUTX(("%s %s Update rate_cap:%04x bfmidx %d\n",
		SCB_PFX(scb), __FUNCTION__, rate_cap, bfm_index));
}

#endif /* WLPHYDSP */
