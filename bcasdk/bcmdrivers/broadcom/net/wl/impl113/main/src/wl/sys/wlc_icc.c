#define DBG_MLO_PCIE_ACC_EN

/*
 * WAR-engine related declarations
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
 * $Id: wlc_icc.c 879651 2026-09-27 10:20:39Z $
 */

#include <wlc_cfg.h>

#if defined(WL_SMAC) && defined(BCMMLC)

#if !defined(WL11BE)
#error "MLO needs WL11BE to be defined."
#endif

#include <typedefs.h>
#include <wlc.h>
#include <wlc_hw_priv.h>
#include <d11lmac_code.h>
#include <wlc_icc.h>
#include <wlc_mlo.h>
#include <wlc_bmac.h>
#include <wl_export.h>
#if !defined(DONGLEBUILD)
#include <mlo_ipc.h>
#endif /* ! DONGLEBUILD */
#include <mlc_lib.h>
#include <d11_cfg.h>
#include <bcmdevs.h>
#include <hndbme.h>
#include <siutils.h>

#define ICC_PRINT                   printf
#define ICC_BPRINT(b, fmt, ...) ((b) ? \
	bcm_bprintf(b, fmt, ##__VA_ARGS__) : \
	ICC_PRINT(fmt, ##__VA_ARGS__))

#define MLO_LINKID_SHIFT(pcie_host_id) ((pcie_host_id) * 4)
#define MLO_LINKID_MASK(pcie_host_id)  (0xFU << MLO_LINKID_SHIFT(pcie_host_id))

/* temporary macro to catch a PCIe fastpath bcast related issue that occurred in the past */
#define WL_ASSERT_FASTPATH_BCAST(wlc_hw) \
	do { \
		WL_ASSERT(!(wlc_bmac_read_shmx32( \
			wlc_hw, MLO_DB_HOST_FLAGS) & MLOHF_BCAST_EN_FP) || \
			wlc_bmac_read_shmx(wlc_hw, MLO_DB_LINKID_BITMAP) != (uint16)MLC_UNIT_INV, \
			wlc_hw->osh); \
	} while (0)

/* Check if hardware supports ICC */
bool
BCMATTACHFN(wlc_icc_hw_supported)(uint corerev)
{
	return TRUE;
} /* wlc_icc_hw_supported */

/**
 * Allocate, zero and return the wlc_icc_info. Do *not* read/write SHMx in this function, since the
 * d11 core clock might not yet be enabled.
 */
wlc_icc_info_t*
BCMATTACHFN(wlc_icc_attach)(wlc_hw_info_t *wlc_hw)
{
	osl_t *osh = wlc_hw->osh;
	wlc_icc_info_t *icc_info;

	/* alloc parent icc_info structure */
	icc_info = (wlc_icc_info_t*)MALLOCZ(osh, sizeof(wlc_icc_info_t));
	if (icc_info == NULL) {
		WL_ERROR(("%s: allocated ICC info memory KO, malloced %d bytes\n", __FUNCTION__,
			MALLOCED(osh)));
		return NULL;
	}

	icc_info->internal.mylinkid = MLC_UNIT_INV;
	icc_info->internal.dualcore_mode = DUALCORE_NON;
	/* "hwmutex_dis" is default an undefined nvram variable */
	icc_info->internal.hwmutex_dis = getintvar(NULL, "hwmutex_dis");
	icc_info->internal.hwmutex_id = (uint16)HWMUTEX_ID_INVALID;
	icc_info->internal.pciehostid_2_mlolinkid = (uint16)HWMUTEX_ID_INVALID;
	icc_info->internal.ap_unit_map = (uint8)AP_UNIT_INV;
	icc_info->loaded = FALSE;
	icc_info->owner = FALSE;
	icc_info->reset = FALSE;

	if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) &&	(OSL_SLICE(wlc_hw->osh) == 0)) {
		WL_TRACE(("ICC: %s: Slice0 clear MS_MLO_OWNER\n", __FUNCTION__));
		MS_MLO_OWNER_CLEAR(wlc_hw->wlc->mlc_dev);
		WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
			MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));
	}

	WL_TRACE(("ICC: %s: allocated ICC info memory OK\n", __FUNCTION__));

	return icc_info;
} /* wlc_icc_attach */

void
BCMATTACHFN(wlc_icc_detach)(wlc_hw_info_t *wlc_hw)
{
	/* De-alloc icc_info structure */
	if (wlc_hw->icc_info) {
		MFREE(wlc_hw->osh, wlc_hw->icc_info, sizeof(wlc_icc_info_t));
		wlc_hw->icc_info = NULL;
	}
} /* wlc_icc_detach */

/**
 * Called on e.g. attach, wl up, wl down, wl mlo_down
 *
 * Precondition: psmx ucode is not yet started.
 */
void
wlc_icc_reset(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;
	wlc_icc_internal_t *internal;

	WL_ASSERT(!(R_REG(wlc_hw->osh, D11_MACCONTROL(wlc_hw)) & MCTL_PSM_RUN), wlc_hw->osh);
	WL_ASSERT(ICC_ENAB(wlc_hw->wlc->pub), wlc_hw->osh);

	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));
	WL_TRACE(("ICC: %s: CM4 reset:\n", __FUNCTION__));
	wlc_mctrlcm4_reset(wlc_hw);	/* cm4 stays in reset after returning from this call */

	if (!icc_info) {
		return;
	}

	internal = &icc_info->internal;
	internal->mlo_active = ICC_ST_RESET;
	internal->map_status = ICC_ST_RESET;
	internal->link_status = ICC_ST_RESET;
	internal->psmr_status = ICC_ST_RESET;

	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_MYLINKID, (uint32)MLC_UNIT_INV);
	wlc_bmac_write_shmx(wlc_hw, MLO_DB_MYHWMUTEXID, (uint16)MLC_UNIT_INV);
	wlc_bmac_write_shmx(wlc_hw, MLO_DB_LINKID_BITMAP, (uint16)MLC_UNIT_INV);

	/* avoid reset mylinkid, active_links */
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_SYNC_ENABLE, 0);
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_ACTIVE, ICC_MLO_ACTIVE_OFF);
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_MAP_STATUS, ICC_ST_RESET);
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_LINK_STATUS, ICC_ST_RESET);
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_PSMR_STATUS, ICC_ST_RESET);
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_ERR_REASON, ICC_ST_RESET);

	/* disable HW mutex mode so it can be dynamically enabled later on */
	internal->mlo_host_flags[0] &= ~MLOHF_BCAST_EN_FP;
	internal->mlo_host_flags[0] |= MLOHF_BCAST_EN_ICC;
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
		*(uint32*)icc_info->internal.mlo_host_flags);
	WL_ASSERT_FASTPATH_BCAST(wlc_hw);

	/* MULTISLICE_WLAN_CHIP single MLO CM4 checks dualcore_mode setting
	 * from gla_mlo_db and glb_mlo_db in DUALCORE_AB mode.
	 * Reset it here will cause assertion in CM4.  We only need to reset once.
	 */
	if (!MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) || !icc_info->reset) {
		wlc_bmac_write_shmx32(wlc_hw, MLO_DB_DUALCORE_MODE, DUALCORE_NON);
		wlc_bmac_write_shmx32(wlc_hw, MLO_DB_O_DUALCORE_BMP, DUALCORE_NON);
		icc_info->reset = TRUE;
	}

	if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) && icc_info->owner) {
		// Reset MAC2
		wlc_icc_reset_mac2(wlc_hw);

		if (icc_info->internal.dualcore_mode == DUALCORE_AB) {
			uint32 mlo_owner;

			si_pcie_hw_spin_lock(wlc_hw->sih);

			mlo_owner = MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev);
			WL_TRACE(("ICC: %s: read MS_MLO_OWNER %d\n", __FUNCTION__, mlo_owner));
			if (!mlo_owner) {
				WL_ERROR(("%s: ERROR !mlo_owner\n", __FUNCTION__));
				ASSERT(0);
			}

			MS_MLO_OWNER_RELEASE(wlc_hw->wlc->mlc_dev);
			WL_TRACE(("ICC: %s: release MS_MLO_OWNER\n", __FUNCTION__));

			WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
				MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

			si_pcie_hw_spin_unlock(wlc_hw->sih);
			WL_TRACE(("wl%d ICC: %s: ICC CM4 FW release MS_MLO_OWNER\n",
				wlc_hw->unit, __FUNCTION__));
		}
	}

	icc_info->owner = FALSE;
} /* wlc_icc_reset */

static void
wlc_icc_init(wlc_hw_info_t *wlc_hw, int16 mylinkid)
{
	uint32 i;
	uma_pa_t icc_base;
	uint32 addr_lo[MLC_UNIT_MAX] = {0};
	uint32 addr_hi[MLC_UNIT_MAX] = {0};
	struct mlc_dev *mlc_dev = wlc_hw->wlc->mlc_dev;

	uint32 icc_axi_mem_base =
		(D11REV_GE(wlc_hw->corerev, 135) && EMBEDDED_WLAN_CORE(wlc_hw->sih->chip)) ?
		ICC_AXI_MEM_BASE_REV135 : ICC_AXI_MEM_BASE(wlc_hw->osh);

	BCM_REFERENCE(i);

	// Config ICC registers
	icc_base = wlc_hw->cm_base_pa + CM_ICC_OUT_REGS_OFFSET;
	if (WLC_IS_MLC_MAIN(wlc_hw->wlc)) {
		// MAP: ICC_OVER_PCIE_DMLO
		// slave_is_map, master_is_map
		// Self
		addr_lo[0] = icc_axi_mem_base;

		// Peer
		if (MLO_UNIT_IS_ACTIVE(mlc_dev, 1) && mlc_dev->mlo_ipc_ap_peer[1] &&
			mlc_sbtopcie_translate(mlc_dev, 1,
			mlc_dev->mlo_ipc_ap_peer[1]->icc_axi_base,
			&addr_hi[1], &addr_lo[1], ICC_AXI_MEM_AAP_OFFSET) == BCME_ERROR) {
			MLC_ASSERT(0);
		}
		if (MLO_UNIT_IS_ACTIVE(mlc_dev, 2) && mlc_dev->mlo_ipc_ap_peer[2] &&
			mlc_sbtopcie_translate(mlc_dev, 2,
			mlc_dev->mlo_ipc_ap_peer[2]->icc_axi_base,
			&addr_hi[2], &addr_lo[2], ICC_AXI_MEM_AAP_OFFSET) == BCME_ERROR) {
			MLC_ASSERT(0);
		}
	} else {
		// AAP: ICC_OVER_PCIE_DMLO
		// slave_is_aap, master_is_aap
		ASSERT(mylinkid >= 1);
		for (i = 0; i < MLC_UNIT_MAX; i++) {
			int mlo_unit;
			uint32 offset = (ICC_AXI_MEM_AAP_OFFSET * mylinkid);

			mlo_unit = i;
			if (mlo_unit >= MLC_AP_AXIS_MAX_REV1)
				continue;
			// Self
			if (mlo_unit == mylinkid) {
				addr_lo[i] = icc_axi_mem_base + offset;
				continue;
			}

			// Peer
			if (MLO_UNIT_IS_ACTIVE(mlc_dev, mlo_unit) &&
				mlc_dev->mlo_ipc_ap_peer[mlo_unit] &&
				mlc_sbtopcie_translate(mlc_dev, mlo_unit,
				mlc_dev->mlo_ipc_ap_peer[mlo_unit]->icc_axi_base + offset,
				&addr_hi[i], &addr_lo[i], ICC_AXI_MEM_AAP_OFFSET) == BCME_ERROR) {
				MLC_ASSERT(0);
			}
		}
	}

	// Configure ICC_GLOBAL_CTL register
	// JC: mylinkid in ICC_GLOBAL_CTL is useless after rev134
	uma_write32_pa(wlc_hw->cm_window, icc_base + ICC_GLOBAL_CTL, (uint32)mylinkid);

	// Configure ICC axi chop control to 2 (512 bytes) for all rev
	uma_write32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_CHOP_CTL, 2);

	// Configure ICC_AXI_M_L0 ~ ICC_AXI_M_L2 registers (S1 variant for rev 143/152/156)
	uint32 addrs[6] = {
		addr_lo[0], addr_hi[0], addr_lo[1], addr_hi[1], addr_lo[2], addr_hi[2]
	};
	uint32 l0addrl = (D11REV_IS(wlc_hw->corerev, 143) || D11REV_IS(wlc_hw->corerev, 152) ||
		D11REV_IS(wlc_hw->corerev, 156)) ? ICC_AXI_M_S1_L0ADDRL : ICC_AXI_M_L0ADDRL;
	uma_write_pa(wlc_hw->cm_window, icc_base + l0addrl, addrs, sizeof(addrs));

	if (D11REV_IS(wlc_hw->corerev, 135)) {
		/* Configure ICC_AXI_S_STCTL0, WAR for ICC messages with same radio */
		uma_mask32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_STCTL0,
			~ICC_AXI_M_STCTL0_CACHE_MASK,
			(3 << ICC_AXI_M_STCTL0_CACHE_SHIFT));
	}

	if (EMBEDDED_WLAN_CORE(wlc_hw->sih->chip)) {
		/* these cores have a different ICC slave address map */
		/* Reconfigure ICC_AXI_S_ADDRMASK from 0xffff to drop the most significant bits */
		uma_write32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_S_ADDRMASK, 0x3fff);
	}

	// After rev141, the uCode will config the amgr_sigcfg
	if (D11REV_LT(wlc_hw->corerev, 141)) {
		// Configure MLO_AMGR
		// See mlo_sigcfg_t in uCode mlo_regs.h
		// Remove eib0_linkidb, eib1_linkid and eib2_linkid after revid_134
		ASSERT(mylinkid != MLC_UNIT_INV);
		uma_write32_pa(wlc_hw->cm_window,
			wlc_hw->cm_base_pa + CM_MLO_AMGR_REGS_OFFSET +
			MLO_AMGR_SIGCFG(wlc_hw->corerev),
			(uint32)mylinkid);
	}
} /* wlc_icc_init */

/**
 * Configures uCode gl_mlo_db_t. Called during wlc_up(). MLC should be bound.
 *
 * Preconditions:
 * - ucode has not been resumed since starting it and thus is in suspended state
 * - mlc is, at a minimum, in 'bind' state
 *
 */
void
wlc_icc_config_db(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;
	wlc_info_t *wlc = wlc_hw->wlc;

	ASSERT(ICC_ENAB(wlc_hw->wlc->pub));
	WL_ASSERT(wlc_hw->macx_suspend_depth > 0, wlc_hw->osh); /* macx should be suspended */
#if defined(BCMDBG)
	{
		uint32 st = wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS);
		if (st > ICC_ST_PRE_READY) {
			PRINT_LOC("about to assert, psmx link_state=%d", st);
		}
	}
#endif /* BCMDBG */
	WL_ASSERT(wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS) <= ICC_ST_PRE_READY,
	          wlc_hw->osh);

	if (icc_info) {
		wlc_icc_internal_t *internal = &icc_info->internal;
		int16 hwmutex_id = HWMUTEX_ID_INVALID;
		uint8 ap_unit_map = AP_UNIT_INV;

		if (MLC_ENAB(wlc->pub)) {
			ap_unit_map = MLO_IPC_AP_UNIT_MAP(wlc->mlc_dev);
		}

		if ((internal->mylinkid != WLC_LINKID(wlc)) ||
			(internal->active_links != mlo_active_bm(wlc->mlc_dev)) ||
			(internal->ap_unit_map != ap_unit_map)) {
			uint32 addr32;
			uint16 curr_mylinkid;

			/* Store the MAP AP unit */
			internal->ap_unit_map = ap_unit_map;
			/* Assert that ap_unit_map is valid */
			WL_ASSERT(internal->ap_unit_map < PCIE_IPC_AP_UNIT_MAX, wlc_hw->osh);

			internal->mylinkid = (uint16)WLC_LINKID(wlc);
			// Can be MLC_UNIT_INV if mlo image running in non-mlo wl_mlo_config.
			curr_mylinkid = wlc_bmac_read_shmx32(wlc_hw, MLO_DB_MYLINKID);
			if (internal->mylinkid != curr_mylinkid) {
				WL_PRINT(("wl%d: ICC: %s: mylinkid changed %d --> %d\n",
					wlc_hw->unit, __FUNCTION__, curr_mylinkid,
					internal->mylinkid));
				wlc_bmac_write_shmx32(wlc_hw, MLO_DB_MYLINKID,
					(uint32)internal->mylinkid);
			}

			/* UHR chips need to provide the base address of BME */
			if (D11REV_GE(wlc_hw->corerev, 141)) {
				addr32 = bme_get_lmac_bme_baddr(wlc_hw->sih, wlc_hw->osh);
				wlc_bmac_write_shmx32(wlc_hw, MLO_DB_BME_BASEADDR, addr32);
			}

			internal->active_links = mlo_active_bm(wlc->mlc_dev);
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_ACTIVE_LINKS,
				internal->active_links);
			if (internal->active_links == 0x7) {
				uint32 wmask = 0xf, msglevel = 0xf;
				msglevel = ~(BCM_SBF(msglevel, CPU_DBG_MSGLEVEL)) &
					CPU_DBG_MSGLEVEL_MASK;
				/* clear the bits in wmask */
				wmask = BCM_CBF(wmask, CPU_DBG_MSGLEVEL);
				wlc_bmac_write_cpudbg(wlc_hw, CPU1_DBG_WMASK, wmask | msglevel);
			}
			// DDR mutex shared memory
			internal->ddr_shared = mlo_shm(wlc->mlc_dev, MLC_SHM_ZONE_LMAC);

			// Can be 0 if mlo image running in non-mlo wl_mlo_config.
			// ASSERT(internal->ddr_shared != 0);
#if !defined(DONGLEBUILD) && defined(CMWIFI_33940)
			/* mlo_shm is allocated through a non pcie dev,
			 * for CMWIFI SoCs pcie dma addr != cpu phys addr
			 * convert ddr phys addr to pcie dev dma address
			 * add asserts to protect against any change in mlo shm implementation.
			 */
			internal->ddr_shared = osl_phys_to_dma(wlc->osh, internal->ddr_shared);
			ASSERT((uint32)(internal->ddr_shared >> 32));
#endif /* !DONGLEBUILD && CMWIFI_33940 */
			if (internal->hwmutex_dis == 0) {
				/* in absense of an nvram variable, hwmutex will be enabled */
				hwmutex_id = mlo_pcie_host_id_peek(wlc_hw->unit);
			}

#ifndef DBG_MLO_PCIE_ACC_EN
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_MYHWMUTEXID,
			                      (uint32)hwmutex_id);
#else /* DBG_MLO_PCIE_ACC_EN */
			if (hwmutex_id >= 0) {
				uint wl_instance; /* wl0, wl1, .. */
				/**
				 * pciehostid_2_mlolinkid: least significant nibble  gives linkid of
				 * mutex(=pciehostid) 0
				 */
				uint16 pciehostid_2_mlolinkid = (uint16)-1;
				uint8 mlo_unit;
				int8 pcie_host_id;

				FOREACH_MLO_AP(wlc->mlc_dev, mlo_unit) {
					wl_instance = mlo_unit_2_ap_unit(wlc->mlc_dev, mlo_unit);
					WL_ASSERT(wl_instance != (uint)AP_UNIT_INV, wlc_hw->osh);

					pcie_host_id = mlo_pcie_host_id_peek(wl_instance);
					WL_ASSERT(pcie_host_id >= 0 && pcie_host_id <= 3,
					          wlc_hw->osh);

					pciehostid_2_mlolinkid &= ~MLO_LINKID_MASK(pcie_host_id);
					pciehostid_2_mlolinkid |=
						(mlo_unit << MLO_LINKID_SHIFT(pcie_host_id));
				}
				internal->hwmutex_id = (uint16)hwmutex_id;
				internal->pciehostid_2_mlolinkid = pciehostid_2_mlolinkid;
			} else {
				internal->hwmutex_id = (uint16)HWMUTEX_ID_INVALID;
				internal->pciehostid_2_mlolinkid = (uint16)HWMUTEX_ID_INVALID;
				ASSERT(!(internal->mlo_host_flags[0] & MLOHF_BCAST_EN_FP));
				ASSERT(internal->mlo_host_flags[0] & MLOHF_BCAST_EN_ICC);
			}
#endif /* DBG_MLO_PCIE_ACC_EN */

			WL_ASSERT_FASTPATH_BCAST(wlc_hw);
			addr32 = (uint32)internal->ddr_shared;
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_DDR_ADDRL, addr32);
			addr32 = (uint32)(internal->ddr_shared >> 32);
#if !defined(DONGLEBUILD)
			if (BUSTYPE(wlc_hw->sih->bustype) == SI_BUS) {
				/* do not translate */
			} else
#endif /* !defined(DONGLEBUILD) */
			{
				addr32 = ICC_HOSTADDR64_HI32(addr32);
			}
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_DDR_ADDRH, addr32);

			// Disable tsf_sync functionality
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_SYNC_ENABLE, 0);
		}
#if defined(DBG_MLO_PCIE_ACC_EN)
		if (internal->hwmutex_id != (uint16)HWMUTEX_ID_INVALID) {
			WL_ERROR(("wl%d: %s: hwmutex_id %d pciehostid_2_mlolinkid 0x%x\n",
				wlc->pub->unit, __FUNCTION__,
				internal->hwmutex_id,
				internal->pciehostid_2_mlolinkid));
			wlc_bmac_write_shmx(wlc_hw, MLO_DB_MYHWMUTEXID,
				internal->hwmutex_id);
			wlc_bmac_write_shmx(wlc_hw, MLO_DB_LINKID_BITMAP,
				internal->pciehostid_2_mlolinkid);
			// for HW mutex mode: we need to disable the use of icc messaging
			internal->mlo_host_flags[0] &= ~MLOHF_BCAST_EN_ICC;
			// Enable broadcast fastpath messaging
			internal->mlo_host_flags[0] |= MLOHF_BCAST_EN_FP;
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
				*(uint32*)internal->mlo_host_flags);
		}
#endif /* DBG_MLO_PCIE_ACC_EN */
	}
} /* wlc_icc_config_db */

/** Called in the context of wlc_init(), after wlc_icc_config_db() has completed. */
void
wlc_icc_enable(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;
	wlc_info_t *wlc = wlc_hw->wlc;
#if defined(BCMDBG) || defined(WLTEST)
	uint32 mlo_msglevel_save;
#endif
	bool need_ready_check = FALSE;

	BCM_REFERENCE(wlc);
	ASSERT(ICC_ENAB(wlc->pub));

	WL_TRACE(("ICC: %s: icc_info %p\n", __FUNCTION__, icc_info));
	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

	if (icc_info) {
		// wlc_icc_dump(wlc_hw, NULL);

		/* Do ICC and MLO_AMGR registers setting */
		wlc_icc_init(wlc_hw, icc_info->internal.mylinkid);

#if defined(BCMDBG) || defined(WLTEST)
		/* Enable MLO CPU all msglevel during bootup, for debug */
		mlo_msglevel_save = wlc_bmac_read_cpudbg(wlc_hw, CPU2_DBG_WMASK);
		wlc_bmac_write_cpudbg(wlc_hw, CPU2_DBG_WMASK, 0xffe);
#endif

		WL_TRACE(("ICC: %s: Spinwait for Link Ready indication from CM4\n", __FUNCTION__));
		wlc_bmac_mctrlcm4(wlc_hw, MCTL_EN_MAC, MCTL_EN_MAC);

		if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) &&
			(icc_info->internal.dualcore_mode == DUALCORE_AB)) {
#ifdef BCMQT
			SPINWAIT(wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS) !=
				ICC_ST_PRE_READY, 10000);
#else
			SPINWAIT(wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS) !=
				ICC_ST_PRE_READY, 1000);
#endif
			icc_info->internal.link_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_LINK_STATUS);
			icc_info->internal.map_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_MAP_STATUS);
			icc_info->internal.psmr_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_PSMR_STATUS);
			/* In DUALCORE_AB mode, the link_status could be in RESET,
			 * PRE_READT or READY state.  Don't check it.
			 */
		} else {
			// Poll SRAM for link ready
#ifdef BCMQT
			SPINWAIT(wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS) !=
				ICC_ST_READY, 10000);
#else
			SPINWAIT(wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS) !=
				ICC_ST_READY, 1000);
#endif
			icc_info->internal.link_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_LINK_STATUS);
			icc_info->internal.map_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_MAP_STATUS);
			icc_info->internal.psmr_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_PSMR_STATUS);
			need_ready_check = TRUE;
		}

		if (need_ready_check) {
			ASSERT(icc_info->internal.link_status == ICC_ST_READY);
		}

		WL_TRACE(("ICC: %s: Link Ready status: %d\n", __FUNCTION__,
			icc_info->internal.link_status));

#if defined(WL_MLO)
		/* ICC link is ready, so send MLC_SYNC event */
		if (MLO_ENAB(wlc->pub) &&
			(mlc_state(wlc->mlc_dev) == mlc_state_sync_e) &&
			(!need_ready_check || icc_info->internal.link_status)) {

			wlc_mlo_ipc_state_complete(wlc, mlc_state_sync_e);
		}
#endif /* WL_MLO */

#if defined(BCMQT) // Keep MLO CPU all msglevel setting in QT
		BCM_REFERENCE(mlo_msglevel_save);
#else
#if defined(BCMDBG) || defined(WLTEST)
		wlc_bmac_write_cpudbg(wlc_hw, CPU2_DBG_WMASK, mlo_msglevel_save);
#endif
#endif /* BCMQT */
		icc_info->enabled = TRUE;
	}

	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

} /* wlc_icc_enable */

#if defined(WL_MLO)
bool
wlc_icc_is_enab(void *ctx)
{
	wlc_info_t *wlc = (wlc_info_t *)ctx;

	BCM_REFERENCE(wlc);
	return ICC_ENAB(wlc->pub);
}

bool
wlc_icc_is_link_ready(void *ctx)
{
	wlc_info_t *wlc;
	wlc_icc_info_t *icc_info;

	// Setup local
	wlc = (wlc_info_t *)ctx;
	icc_info = wlc->hw->icc_info;

	ASSERT(ICC_ENAB(wlc->pub));

	if (WLC_IS_MLC_MAIN(wlc)) {
		return FALSE;
	} else {
		if ((wlc->hw->clk) && MULTISLICE_WLAN_CHIP(wlc->hw->sih->chip) &&
			(icc_info->internal.dualcore_mode == DUALCORE_AB)) {
			icc_info->internal.link_status = wlc_bmac_read_shmx32(
				wlc->hw, MLO_DB_LINK_STATUS);
			icc_info->internal.map_status = wlc_bmac_read_shmx32(
				wlc->hw, MLO_DB_MAP_STATUS);
		}
		return (icc_info->internal.link_status == ICC_ST_READY);
	}
}

void
wlc_icc_ready_all(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info;

	// Setup local
	icc_info = wlc_hw->icc_info;

	ASSERT(ICC_ENAB(wlc_hw->wlc->pub));

	WL_TRACE(("ICC: %s: icc_info %p\n", __FUNCTION__, icc_info));
	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

	if (icc_info && (icc_info->internal.mlo_active == ICC_ST_RESET)) {
		if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) &&
			(icc_info->internal.dualcore_mode == DUALCORE_AB)) {
			// Sync CoreA status in DualCore mode.
			icc_info->internal.link_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_LINK_STATUS);
			icc_info->internal.map_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_MAP_STATUS);
			icc_info->internal.psmr_status = wlc_bmac_read_shmx32(wlc_hw,
				MLO_DB_PSMR_STATUS);
			/* In DUALCORE_AB mode, the link_status could be in RESET,
			 * PRE_READT or READY state.  Don't check it.
			 */
		}

		icc_info->internal.mlo_active = 1; // all icc links are up
		wlc_bmac_write_mlo_dma_cds(wlc_hw);
		wlc_bmac_write_shmx32(wlc_hw, MLO_DB_ACTIVE, ICC_MLO_ACTIVE_ON);
		WL_PRINT(("wl%d: ICC: %s: All ICC links are up, sync to CM4 sram\n",
			wlc_hw->unit, __FUNCTION__));
		// wlc_icc_dump(wlc_hw, NULL);
	}
} /* wlc_icc_ready_all */

#endif /* WL_MLO */

/* Peer slice's MLO_DB_LINK_STATUS (gla vs glb SHM window). */
static uint32
wlc_icc_peer_slice_link_status(wlc_hw_info_t *wlc_hw)
{
	uint32 cm_base;

	if (!MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip)) {
		return ICC_ST_RESET;
	}

	if (OSL_SLICE(wlc_hw->osh) == 0) {
		cm_base = _CM_SHMEM_REGS_OFFST_1B;
	} else {
		cm_base = _CM_SHMEM_REGS_OFFST;
	}

	return wlc_bmac_read_shmx32_for_base(wlc_hw, cm_base, MLO_DB_LINK_STATUS);
}

/* Download MLO ICC code and bring it up to run */
void
BCMINITFN(wlc_icc_mlofw_download)(wlc_hw_info_t *wlc_hw)
{
	const uint32 *mlofw_array, *mlodata_array;
	uint32 mlofw_size, mlodata_size;
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;
	wlc_icc_internal_t *internal;
	bool hw_spin_lock = FALSE;
	uint32 dualcore_mode, dualcore_mode_new, dualcore_mode_shm;
	uint32 other_dualcore_bmp, other_dualcore_bmp_new;

	if (!ICC_ENAB(wlc_hw->wlc->pub) || !wlc_hw->wlc->pub->_mlo_enab || !icc_info) {
		WL_INFORM(("wl%d: %s MLO feature not enabled\n", wlc_hw->unit, __FUNCTION__));
		return;
	}

	internal = &icc_info->internal;
	if (MLC_ENAB(wlc_hw->wlc->pub)) {
		dualcore_mode = internal->dualcore_mode;
		dualcore_mode_shm = wlc_bmac_read_shmx32(wlc_hw, MLO_DB_DUALCORE_MODE);
		dualcore_mode_new = mlc_dualcore_mode(wlc_hw->wlc->mlc_dev);
		other_dualcore_bmp = internal->other_dualcore_bmp;
		other_dualcore_bmp_new = mlc_other_dualcore_mask(wlc_hw->wlc->mlc_dev);

		WL_ERROR(("ICC: %s: dualcore_mode 0x%x 0x%x 0x%x\n",
			__FUNCTION__, dualcore_mode, dualcore_mode_new,
			dualcore_mode_shm));
		WL_ERROR(("ICC: %s: other_dualcore_bmp 0x%x 0x%x\n",
			__FUNCTION__, other_dualcore_bmp, other_dualcore_bmp_new));

		if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) &&
			((dualcore_mode_new != dualcore_mode) ||
			(other_dualcore_bmp_new != other_dualcore_bmp))) {
			if ((dualcore_mode == DUALCORE_AB) &&
				(dualcore_mode_new != DUALCORE_NON)) {
				/* Wait for the owner to be released by the other core */
				SPINWAIT((MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev) != 0),
					ICC_MULTISLICE_OWNER_SPINWAIT_CNT);
				if (MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev) != 0) {
					WL_ERROR(("ICC: %s: owner release timeout\n",
						__FUNCTION__));
					ASSERT(0);
				}
			} else if ((dualcore_mode == DUALCORE_NON) &&
				(dualcore_mode_new == DUALCORE_AB) &&
				(dualcore_mode_shm != DUALCORE_AB) &&
				(dualcore_mode_shm != DUALCORE_NON)) {
				/* Wait for other slice to grab MS_MLO_OWNER */
				SPINWAIT((MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev) == 0),
					ICC_MULTISLICE_OWNER_SPINWAIT_CNT);
				if (MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev) == 0) {
					WL_ERROR(("ICC: %s: owner grab timeout\n",
						__FUNCTION__));
					ASSERT(0);
				}
			}
		}
		/* Update dualcore_mode and other_dualcore_bmp always */
		wlc_icc_dualcore_info_upd(wlc_hw, dualcore_mode_new, other_dualcore_bmp_new,
			MLO_DOWN(wlc_hw->wlc->pub) ? FALSE : TRUE);
	}

	if (MLO_DOWN(wlc_hw->wlc->pub)) {
		return;
	}

	/* When MLO is active, validate that dualcore_mode reflects a legal core
	 * assignment for this slice.  A DUALCORE_NON result here indicates that MLC
	 * state had not yet reached SYNC before wlc_up() was triggered
	 *   Slice 0: must be DUALCORE_A or DUALCORE_AB
	 *   Slice 1: must be DUALCORE_B or DUALCORE_AB
	 */
	if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip)) {
		if (OSL_SLICE(wlc_hw->osh) == 0) {
			if ((internal->dualcore_mode != DUALCORE_A) &&
				(internal->dualcore_mode != DUALCORE_AB)) {
				WL_ERROR(("wl%d: %s: slice 0: bad dualcore_mode 0x%x,"
					" expected DUALCORE_A or DUALCORE_AB\n",
					wlc_hw->unit, __FUNCTION__, internal->dualcore_mode));
				ASSERT(0);
			}
		} else {
			if ((internal->dualcore_mode != DUALCORE_B) &&
				(internal->dualcore_mode != DUALCORE_AB)) {
				WL_ERROR(("wl%d: %s: slice 1: bad dualcore_mode 0x%x,"
					" expected DUALCORE_B or DUALCORE_AB\n",
					wlc_hw->unit, __FUNCTION__, internal->dualcore_mode));
				ASSERT(0);
			}
		}
	}

	/* 1. Take lock
	 * 2. Read MS_MLO_OWNER
	 * 3. If no owner, set MS_MLO_OWNER and start download
	 * 4. Download complete, set drvier icc_info->owner
	 */
	if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) &&
		(internal->dualcore_mode == DUALCORE_AB)) {
		uint32 mlo_owner;
		uint32 peer_st;

		si_pcie_hw_spin_lock(wlc_hw->sih);
		hw_spin_lock = TRUE;

		mlo_owner = MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev);
		WL_TRACE(("ICC: %s: read MS_MLO_OWNER %d\n", __FUNCTION__, mlo_owner));

		if (mlo_owner) { // bypass because it has owner
			icc_info->loaded = TRUE;
			icc_info->owner = FALSE;
			WL_TRACE(("wl%d ICC: %s: ICC CM4 FW downloaded bypass\n",
				wlc_hw->unit, __FUNCTION__));
			goto exit;
		}

		/* Other slice must show ICC link in RESET or PRE_READY before CM4 download */
		SPINWAIT(wlc_icc_peer_slice_link_status(wlc_hw) > ICC_ST_PRE_READY,
			ICC_MULTISLICE_OWNER_SPINWAIT_CNT);
		peer_st = wlc_icc_peer_slice_link_status(wlc_hw);
		if (peer_st > ICC_ST_PRE_READY) {
			WL_ERROR(("wl%d: ICC: %s: peer slice %d is not in RESET or PRE_READY\n",
				wlc_hw->unit, __FUNCTION__, peer_st));
			ASSERT(0);
		}

		MS_MLO_OWNER_TAKE(wlc_hw->wlc->mlc_dev);
		WL_TRACE(("ICC: %s: take MS_MLO_OWNER\n", __FUNCTION__));
		WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
			MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));
	}

	if (D11REV_IS(wlc_hw->corerev, 158)) {
		mlofw_array = d11mlo_instr_mu158;
		mlofw_size = d11mlo_instr_mu158sz;
		mlodata_array = d11mlo_data_mu158;
		mlodata_size = d11mlo_data_mu158sz;
	} else if (D11REV_IS(wlc_hw->corerev, 157)) {
		mlofw_array = d11mlo_instr_mu157;
		mlofw_size = d11mlo_instr_mu157sz;
		mlodata_array = d11mlo_data_mu157;
		mlodata_size = d11mlo_data_mu157sz;
	} else if (D11REV_IS(wlc_hw->corerev, 156)) {
		mlofw_array = d11mlo_instr_mu156;
		mlofw_size = d11mlo_instr_mu156sz;
		mlodata_array = d11mlo_data_mu156;
		mlodata_size = d11mlo_data_mu156sz;
	} else if (D11REV_IS(wlc_hw->corerev, 155)) {
		mlofw_array = d11mlo_instr_mu155;
		mlofw_size = d11mlo_instr_mu155sz;
		mlodata_array = d11mlo_data_mu155;
		mlodata_size = d11mlo_data_mu155sz;
	} else if (D11REV_IS(wlc_hw->corerev, 154)) {
		mlofw_array = d11mlo_instr_mu154;
		mlofw_size = d11mlo_instr_mu154sz;
		mlodata_array = d11mlo_data_mu154;
		mlodata_size = d11mlo_data_mu154sz;
	} else if (D11REV_IS(wlc_hw->corerev, 153)) {
		mlofw_array = d11mlo_instr_mu153;
		mlofw_size = d11mlo_instr_mu153sz;
		mlodata_array = d11mlo_data_mu153;
		mlodata_size = d11mlo_data_mu153sz;
	} else if (D11REV_IS(wlc_hw->corerev, 151) || D11REV_IS(wlc_hw->corerev, 152)) {
		mlofw_array = d11mlo_instr_mu151;
		mlofw_size = d11mlo_instr_mu151sz;
		mlodata_array = d11mlo_data_mu151;
		mlodata_size = d11mlo_data_mu151sz;
	} else if (D11REV_IS(wlc_hw->corerev, 150)) {
		mlofw_array = d11mlo_instr_mu150;
		mlofw_size = d11mlo_instr_mu150sz;
		mlodata_array = d11mlo_data_mu150;
		mlodata_size = d11mlo_data_mu150sz;
	} else if (D11REV_IS(wlc_hw->corerev, 148)) {
		mlofw_array = d11mlo_instr_mu148;
		mlofw_size = d11mlo_instr_mu148sz;
		mlodata_array = d11mlo_data_mu148;
		mlodata_size = d11mlo_data_mu148sz;
	} else if (D11REV_IS(wlc_hw->corerev, 147)) {
		mlofw_array = d11mlo_instr_mu147;
		mlofw_size = d11mlo_instr_mu147sz;
		mlodata_array = d11mlo_data_mu147;
		mlodata_size = d11mlo_data_mu147sz;
	} else if (D11REV_IS(wlc_hw->corerev, 146)) {
		mlofw_array = d11mlo_instr_mu146;
		mlofw_size = d11mlo_instr_mu146sz;
		mlodata_array = d11mlo_data_mu146;
		mlodata_size = d11mlo_data_mu146sz;
	} else if (D11REV_IS(wlc_hw->corerev, 145)) {
		mlofw_array = d11mlo_instr_mu145;
		mlofw_size = d11mlo_instr_mu145sz;
		mlodata_array = d11mlo_data_mu145;
		mlodata_size = d11mlo_data_mu145sz;
	} else if (D11REV_IS(wlc_hw->corerev, 143) || D11REV_IS(wlc_hw->corerev, 142)) {
		mlofw_array = d11mlo_instr_mu142;
		mlofw_size = d11mlo_instr_mu142sz;
		mlodata_array = d11mlo_data_mu142;
		mlodata_size = d11mlo_data_mu142sz;
	} else if (D11REV_IS(wlc_hw->corerev, 141)) {
		mlofw_array = d11mlo_instr_mu141;
		mlofw_size = d11mlo_instr_mu141sz;
		mlodata_array = d11mlo_data_mu141;
		mlodata_size = d11mlo_data_mu141sz;
	} else if (D11REV_IS(wlc_hw->corerev, 140)) {
		mlofw_array = d11mlo_instr_mu140;
		mlofw_size = d11mlo_instr_mu140sz;
		mlodata_array = d11mlo_data_mu140;
		mlodata_size = d11mlo_data_mu140sz;
	} else if (D11REV_IS(wlc_hw->corerev, 139)) {
		mlofw_array = d11mlo_instr_mu139;
		mlofw_size = d11mlo_instr_mu139sz;
		mlodata_array = d11mlo_data_mu139;
		mlodata_size = d11mlo_data_mu139sz;
	} else if (D11REV_IS(wlc_hw->corerev, 138)) {
		mlofw_array = d11mlo_instr_mu138;
		mlofw_size = d11mlo_instr_mu138sz;
		mlodata_array = d11mlo_data_mu138;
		mlodata_size = d11mlo_data_mu138sz;
	} else if (D11REV_IS(wlc_hw->corerev, 137)) {
		mlofw_array = d11mlo_instr_mu137;
		mlofw_size = d11mlo_instr_mu137sz;
		mlodata_array = d11mlo_data_mu137;
		mlodata_size = d11mlo_data_mu137sz;
	} else if (D11REV_IS(wlc_hw->corerev, 136)) {
		mlofw_array = d11mlo_instr_mu136;
		mlofw_size = d11mlo_instr_mu136sz;
		mlodata_array = d11mlo_data_mu136;
		mlodata_size = d11mlo_data_mu136sz;
	} else if (D11REV_IS(wlc_hw->corerev, 135)) {
		mlofw_array = d11mlo_instr_mu135;
		mlofw_size = d11mlo_instr_mu135sz;
		mlodata_array = d11mlo_data_mu135;
		mlodata_size = d11mlo_data_mu135sz;
	} else if (D11REV_IS(wlc_hw->corerev, 134)) {
		if (BCM6726_HW_CFG0(wlc_hw->sih->otpflag)) {
			mlofw_array = d11mlo_instr_mu134_1;
			mlofw_size = d11mlo_instr_mu134_1sz;
			mlodata_array = d11mlo_data_mu134_1;
			mlodata_size = d11mlo_data_mu134_1sz;
		} else {
			mlofw_array = d11mlo_instr_mu134;
			mlofw_size = d11mlo_instr_mu134sz;
			mlodata_array = d11mlo_data_mu134;
			mlodata_size = d11mlo_data_mu134sz;
		}
	} else {
		ASSERT(0);
		goto exit;
	}

	/* The CM4 has a reset bit in the control register, but it is not connected, so we cannot
	 * reset the CPU. So simply enable the clocks, disable CPU.
	 */
	uma_write32_pa(wlc_hw->cm_window,
		wlc_hw->cm_base_pa + CM_CLUSTER_REGS_OFFST + MLO_CONTROL_0,
		CM_CONTROL_CORE_CLK_EN);
	OSL_DELAY(5);

	ASSERT(ISALIGNED(mlofw_size, sizeof(uint32)));
	uma_write_pa(wlc_hw->cm_window,
		wlc_hw->cm_base_pa + MLO_INSTR_SEL,
		DISCARD_QUAL(mlofw_array, void), mlofw_size);

	ASSERT(ISALIGNED(mlodata_size, sizeof(uint32)));
	uma_write_pa(wlc_hw->cm_window,
		wlc_hw->cm_base_pa + MLO_DATA_SEL,
		DISCARD_QUAL(mlodata_array, void), mlodata_size);

	/* ICC MC4 FW loaded */
	icc_info->loaded = TRUE;
	icc_info->owner = TRUE;

	WL_PRINT(("wl%d: ICC: %s: ICC CM4 FW download\n", wlc_hw->unit, __FUNCTION__));

	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

exit:

	if (hw_spin_lock) {
		si_pcie_hw_spin_unlock(wlc_hw->sih);
	}
} /* wlc_icc_mlofw_download */

/* Take mlo CPU out of reset to start its fw */
void
BCMINITFN(wlc_icc_mlofw_start)(wlc_hw_info_t *wlc_hw)
{
	uma_pa_t ctrl_pa;

	if (!ICC_ENAB(wlc_hw->wlc->pub) || !MLO_ENAB(wlc_hw->wlc->pub)) {
		WL_INFORM(("wl%d: %s MLO feature not enabled\n", wlc_hw->unit, __FUNCTION__));
		return;
	}

	WL_TRACE(("ICC: %s(%d): read MS_MLO_OWNER %d\n", __FUNCTION__, __LINE__,
		MS_MLO_OWNER_READ(wlc_hw->wlc->mlc_dev)));

	/* Don't start it if you are not the owner */
	if (!wlc_hw->icc_info->owner) {
		WL_PRINT(("wl%d: ICC: %s: ICC CM4 is not mine, bypass\n", wlc_hw->unit,
			__FUNCTION__));
		return;
	}

	/* enable clock and core, take CPU out of reset */
	ctrl_pa = wlc_hw->cm_base_pa + CM_CLUSTER_REGS_OFFST + MLO_CONTROL_0;
	uma_write32_pa(wlc_hw->cm_window, ctrl_pa,
		CM_CONTROL_CORE_EN | CM_CONTROL_CORE_CLK_EN);
	/* read back */
	(void)uma_read32_pa(wlc_hw->cm_window, ctrl_pa);

	wlc_hw->icc_info->state &= ~ICC_STATE_SUSP;

	WL_PRINT(("wl%d: ICC: %s: ICC CM4 FW start\n", wlc_hw->unit, __FUNCTION__));
}

/* Suspend mlo CPU */
void
BCMINITFN(wlc_icc_mlofw_stop)(wlc_hw_info_t *wlc_hw)
{
	if (wlc_hw->wlc && ICC_ENAB(wlc_hw->wlc->pub)) {
		/* Don't stop it if you are not the owner */
		if (!wlc_hw->icc_info->owner) {
			WL_PRINT(("wl%d: ICC: %s: ICC CM4 is not mine, bypass\n", wlc_hw->unit,
				__FUNCTION__));
			return;
		}

		if (wlc_hw->icc_info->state & ICC_STATE_SUSP) {
			WL_PRINT(("wl%d: ICC: %s: ICC CM4 has suspended, bypass\n",
				wlc_hw->unit, __FUNCTION__));
			return;
		}

		if (si_iscoreup(wlc_hw->sih)) {
			WL_PRINT(("wl%d: ICC: %s: ICC CM4 FW stop\n", wlc_hw->unit,
				__FUNCTION__));
			W_REG(wlc_hw->osh, D11_MACCOMMAND_cm4(wlc_hw), MCMD_SUSP);
			SPINWAIT((R_REG(wlc_hw->osh, D11_MACCOMMAND_cm4(wlc_hw)) & MCMD_SUSP),
				WLC_MAX_MAC_ENABLE); // wait for mlo to clear it.
			if (R_REG(wlc_hw->osh, D11_MACCOMMAND_cm4(wlc_hw)) & MCMD_SUSP) {
				WL_ERROR(("wl%d: %s ICC CM4 FW did not stop\n",
					wlc_hw->unit, __FUNCTION__));
			}

			wlc_hw->icc_info->state |= ICC_STATE_SUSP;
		}
	}
}

/* Halt mlo CPU */
void
BCMINITFN(wlc_icc_mlofw_halt)(wlc_hw_info_t *wlc_hw)
{
	if (wlc_hw->wlc && ICC_ENAB(wlc_hw->wlc->pub) && si_iscoreup(wlc_hw->sih)) {
		/* Don't issue halt command if CM4 has been halted */
		if (wlc_bmac_read_shmx32(wlc_hw, MLO_DB_ERR_REASON) == ERR_NONE) {
			W_REG(wlc_hw->osh, D11_MACCOMMAND_cm4(wlc_hw), MCMD_HALT);
			// wait for mlo to handle the halt.
			SPINWAIT((wlc_bmac_read_shmx32(wlc_hw, MLO_DB_ERR_REASON)
				== ERR_NONE), WLC_MAX_MAC_ENABLE);
			if (wlc_bmac_read_shmx32(wlc_hw, MLO_DB_ERR_REASON) == ERR_NONE) {
				WL_ERROR(("wl%d: %s ICC CM4 FW did not halt\n",
					wlc_hw->unit, __FUNCTION__));
			}
		}
	}
}

/* Reset some HW blocks in MAC2 manually */
void
BCMINITFN(wlc_icc_reset_mac2)(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info;

	if (!wlc_hw->wlc || !ICC_ENAB(wlc_hw->wlc->pub)) {
		return;
	}

	icc_info = wlc_hw->icc_info;

	if (MULTISLICE_WLAN_CHIP(wlc_hw->sih->chip) && icc_info->owner &&
		si_iscoreup(wlc_hw->sih)) {
		uint32 v32, txs_commit0;
		uint32 dbg_ucc, dbg_pcc, if_id;
		uma_pa_t mac2_base, icc_out_base, txs_base;
		bool UNUSED_VAR ready;

		// 1. Halt the ICC slave
		mac2_base = wlc_hw->cm_base_pa + CM_MAC2_REGS_MEM_OFFSET;
		uma_write32_pa(wlc_hw->cm_window, mac2_base + ICC_HALT_CTL, 1);
		ready = uma_spinwait32_ne_pa(wlc_hw->cm_window, mac2_base + ICC_HALT_STS,
			0xFFFFFFFF, 0, ICC_RESET_MAC2_SPINWAIT_CNT, NULL);
		WL_ASSERT(ready, wlc_hw->osh);

		// 2. Reset MLO amgr
		uma_write32_pa(wlc_hw->cm_window, mac2_base + MAC2_RST_CTL, 8);
		OSL_DELAY(ICC_RESET_MAC2_DELAY);
		uma_write32_pa(wlc_hw->cm_window, mac2_base + MAC2_RST_CTL, 0);

		// 3. Reset ICC imsg, iba and istate, these will self-clear.
		icc_out_base = wlc_hw->cm_base_pa + CM_ICC_OUT_REGS_OFFSET;
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IMSG_0_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IMSG_1_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IMSG_2_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IMSG_3_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IBA_0_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IBA_1_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IBA_2_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_IBA_3_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_ISTATE_0_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_ISTATE_1_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_ISTATE_2_CTL, 1);
		uma_set32_pa(wlc_hw->cm_window, icc_out_base + ICC_ISTATE_3_CTL, 1);

		/* 4. MLO Ncon TXS
		 * Wait for TXSDMA buffer empty
		 *   Poll for TXSDMA_DESC0_STS[30] buffer empty = 1
		 *
		 * Check deferred commit for Slice0
		 *   Poll for TXSDMA_M2M_CTL_STS_DBG3[23:16] ucode commit count = 0 OR
		 *      (DMA_DBG0[2]==1 and M2M_DBG0[2:0]==0)
		 *   Write TXS_COMMIT0[7:0] with 2's complement of ucc value to clear it
		 *   Commit TXSDMA_M2M_CTL_STS_DBG5[7:0] pending to commit count
		 *
		 * Check deferred commit for Slice1
		 *   Poll for TXSDMA_M2M_CTL_STS_DBG6[23:16] ucode commit count = 0 OR
		 *     (DMA_DBG0[2]==1 and M2M_DBG0[2:0]==0)
		 *   Write TXS_COMMIT0[7:0] with 2's complement of ucc value to clear it
		 *   Commit TXSDMA_M2M_CTL_STS_DBG8[7:0] pending to commit count
		 *
		 * Note: In CM4 the txs_commit0_if_id = C_SLICE1 only when
		 *   DualCore mode is DUALCORE_AB and CORE_B is MAP
		 *   DualCore mode is CORE_B mode only
		 *   Driver doesn't need to do wlc_icc_reset_mac2 in DUALCORE_AB mode
		 */
		txs_base = wlc_hw->cm_base_pa + CM_MAC2TXS_REGS_MEM_OFFSET;

		// Prepare the registers to check for different slice
		if (icc_info->internal.dualcore_mode == DUALCORE_B) {
			if_id = 1; // slice 1
			dbg_ucc = TXSDMA_M2M_CTL_STS_DBG6;
			dbg_pcc = TXSDMA_M2M_CTL_STS_DBG8;
		} else {
			if_id = 0; // slice 0
			dbg_ucc = TXSDMA_M2M_CTL_STS_DBG3;
			dbg_pcc = TXSDMA_M2M_CTL_STS_DBG5;
		}

		if (D11REV_GE(wlc_hw->corerev, 151)) {
			// Reset TXSDMA descriptor index
			uma_set32_pa(wlc_hw->cm_window, txs_base + TXSDMA_DESC0_CTL2,
				BCM_SBIT(TXSDMA_DESC0_CTL2_RESET));
			ready = uma_spinwait32_field_zero_pa(wlc_hw->cm_window,
				txs_base + TXSDMA_DESC0_CTL2,
				TXSDMA_DESC0_CTL2_RESET, ICC_RESET_MAC2_SPINWAIT_CNT, NULL);
			WL_ASSERT(ready, wlc_hw->osh);

			// Reset commit counter with correct interface ID
			uma_mask32_pa(wlc_hw->cm_window, txs_base + TXS_COMMIT0,
				~TXS_COMMIT0_IF_ID_MASK,
				BCM_SBF(if_id, TXS_COMMIT0_IF_ID) | BCM_SBIT(TXS_COMMIT0_RESET));
			ready = uma_spinwait32_field_zero_pa(wlc_hw->cm_window,
				txs_base + TXS_COMMIT0,
				TXS_COMMIT0_RESET, ICC_RESET_MAC2_SPINWAIT_CNT, NULL);
			WL_ASSERT(ready, wlc_hw->osh);
		} else {
			uint32 ucc, pcc;

			// Poll for buffer empty = 1
			ready = uma_spinwait32_field_any_pa(wlc_hw->cm_window,
				txs_base + TXSDMA_DESC0_STS,
				TXSDMA_DESC0_STS_BE, ICC_RESET_MAC2_SPINWAIT_CNT, NULL);
			WL_ASSERT(ready, wlc_hw->osh);

			// Poll for ucode commit count = 0
			uma_spinwait32_field_zero_pa(wlc_hw->cm_window,
				txs_base + dbg_ucc,
				TXSDMA_M2M_CTL_STS_DBG_UCC,
				ICC_RESET_MAC2_SPINWAIT_CNT, &v32);
			ucc = BCM_GBF(v32, TXSDMA_M2M_CTL_STS_DBG_UCC);

			// The ucode commit count is still not zero
			// Do extra polling for dma_buf_empty and m2m_idle
			if (ucc) {
				uint32 dma_buf_empty, m2m_idle;
				uint32 txsdma_idle_delay = 0;

				// Do extra polling for dma_buf_empty and m2m_idle
				do {
					// TXSDMA interface buffer empty, DMA_DBG0[2] == 1
					v32 = uma_read32_pa(wlc_hw->cm_window,
						txs_base + TXSDMA_DMA_CTL_STS_DBG0);
					dma_buf_empty = (v32 & 0x4);
					// And M2M interface idle, M2M_DBG0[2:0] == 0
					v32 = uma_read32_pa(wlc_hw->cm_window,
						txs_base + TXSDMA_M2M_CTL_STS_DBG0);
					m2m_idle = (v32 & 0x7);
					if ((dma_buf_empty != 0) && (m2m_idle == 0))
						break;

					OSL_DELAY(100);
					txsdma_idle_delay ++;
				} while (txsdma_idle_delay < TXSDMA_IDLE_DELAY_MAX);
				WL_ASSERT(txsdma_idle_delay < TXSDMA_IDLE_DELAY_MAX, wlc_hw->osh);

				// Write TXS_COMMIT0[7:0] with 2's complement to clear ucc
				uma_mask32_pa(wlc_hw->cm_window, txs_base + TXS_COMMIT0,
					~(TXS_COMMIT0_IF_ID_MASK | TXS_COMMIT0_CNT_MASK),
					BCM_SBF(if_id, TXS_COMMIT0_IF_ID) | BCM_SBF((~ucc)+1,
					TXS_COMMIT0_CNT));
				txs_commit0 = uma_read32_pa(wlc_hw->cm_window,
					txs_base + TXS_COMMIT0);
				WL_ERROR(("wl%d: %s() write 0x%x to clear UCC\n",
					wlc_hw->unit, __FUNCTION__, txs_commit0));
			}

			// Commit pending to commit count
			v32 = uma_read32_pa(wlc_hw->cm_window, txs_base + dbg_pcc);
			pcc = BCM_GBF(v32, TXSDMA_M2M_CTL_STS_DBG_PCC);
			if (pcc) {
				uma_mask32_pa(wlc_hw->cm_window, txs_base + TXS_COMMIT0,
					~(TXS_COMMIT0_IF_ID_MASK | TXS_COMMIT0_CNT_MASK),
					BCM_SBF(if_id, TXS_COMMIT0_IF_ID) | BCM_SBF(pcc,
					TXS_COMMIT0_CNT));
				txs_commit0 = uma_read32_pa(wlc_hw->cm_window,
					txs_base + TXS_COMMIT0);
				WL_ERROR(("wl%d: %s() write 0x%x to commit PCC\n",
					wlc_hw->unit, __FUNCTION__, txs_commit0));
				uma_spinwait32_field_zero_pa(wlc_hw->cm_window,
					txs_base + dbg_pcc,
					TXSDMA_M2M_CTL_STS_DBG_PCC,
					ICC_RESET_MAC2_SPINWAIT_CNT, &v32);
				pcc = BCM_GBF(v32, TXSDMA_M2M_CTL_STS_DBG_PCC);
				WL_ERROR(("wl%d: %s() PCC 0x%x\n", wlc_hw->unit,
					__FUNCTION__, pcc));
			}
			// pending to commit count must be 0
			WL_ASSERT(pcc == 0, wlc_hw->osh);
		}

		// 5. Release ICC halt
		mac2_base = wlc_hw->cm_base_pa + CM_MAC2_REGS_MEM_OFFSET;
		uma_write32_pa(wlc_hw->cm_window, mac2_base + ICC_HALT_CTL, 2);
		OSL_DELAY(ICC_RESET_MAC2_DELAY);
		WL_ASSERT(uma_read32_pa(wlc_hw->cm_window, mac2_base + ICC_HALT_STS) == 0,
			wlc_hw->osh);
	}

}

/* Dump MLO ICC code info */
int
BCMPAGEABLEFN(wlc_icc_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_hw_info_t *wlc_hw = ctx;
	wlc_icc_info_t *icc_info;
	uma_pa_t icc_base;

	if (!ICC_ENAB(wlc_hw->wlc->pub)) {
		return BCME_UNSUPPORTED;
	}

	ICC_BPRINT(b, "ICC---\n");

	icc_info = wlc_hw->icc_info;
	if (icc_info) {
		ICC_BPRINT(b, "   SW\n");
		ICC_BPRINT(b, "\tmap_status %u link_status %u psmr_status %u"
			" mlo_active %u\n", icc_info->internal.map_status,
			icc_info->internal.link_status, icc_info->internal.psmr_status,
			icc_info->internal.mlo_active);
		ICC_BPRINT(b, "\tmlo_host_flags 0x%x, mylinkid %d active_links 0x%x"
			" loaded %d owner %d\n", icc_info->internal.mlo_host_flags[0],
			icc_info->internal.mylinkid, icc_info->internal.active_links,
			icc_info->loaded, icc_info->owner);
		ICC_BPRINT(b, "\tdualcore_mode 0x%x other_dualcore_bmp 0x%x\n",
			icc_info->internal.dualcore_mode,
			icc_info->internal.other_dualcore_bmp);
		ICC_BPRINT(b, "\tddr_shared 0x%08x_%08x\n",
			(uint32)(icc_info->internal.ddr_shared >> 32),
			(uint32)(icc_info->internal.ddr_shared));
	}

	if (!wlc_hw->clk) {
		return BCME_OK;
	}

	// ICC SHM
	ICC_BPRINT(b, "  SHM\n");
	ICC_BPRINT(b, "\tmap_status %u link_status %u psmr_status %u mlo_active %u\n",
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_MAP_STATUS),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_LINK_STATUS),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_PSMR_STATUS),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_ACTIVE));
	ICC_BPRINT(b, "\tmlo_host_flags 0x%x, mylinkid %d myhwmutexid 0x%x active_links 0x%x\n",
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_HOST_FLAGS),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_MYLINKID),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_MYHWMUTEXID),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_ACTIVE_LINKS));
	ICC_BPRINT(b, "\tdualcore_mode 0x%x other_dualcore_bmp 0x%x\n",
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_DUALCORE_MODE),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_O_DUALCORE_BMP));
	ICC_BPRINT(b, "\tddr_shared 0x%08x_%08x\n",
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_DDR_ADDRH),
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_DDR_ADDRL));

	// ICC REG
	ICC_BPRINT(b, "  REG\n");
	ICC_BPRINT(b, "    ICC:\n");
	icc_base = wlc_hw->cm_base_pa + CM_ICC_OUT_REGS_OFFSET;
	ICC_BPRINT(b, "\tglobal_ctl 0x%08x axi_chop_ctl 0x%08x\n",
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_GLOBAL_CTL),
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_CHOP_CTL));

	if (D11REV_IS(wlc_hw->corerev, 143) || D11REV_IS(wlc_hw->corerev, 152) ||
		D11REV_IS(wlc_hw->corerev, 156)) {
		ICC_BPRINT(b, "\taxi_m_s1_l0addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L0ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L0ADDRL));
		ICC_BPRINT(b, "\taxi_m_s1_l1addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L1ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L1ADDRL));
		ICC_BPRINT(b, "\taxi_m_s1_l2addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L2ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_S1_L2ADDRL));
	} else {
		ICC_BPRINT(b, "\taxi_m_l0addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L0ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L0ADDRL));
		ICC_BPRINT(b, "\taxi_m_l1addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L1ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L1ADDRL));
		ICC_BPRINT(b, "\taxi_m_l2addr 0x%08x_%08x\n",
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L2ADDRH),
			uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_L2ADDRL));
	}
	ICC_BPRINT(b, "\tcpu_w0addr 0x%08x_%08x\n",
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_CPU_W0ADDRH),
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_CPU_W0ADDRL));
	ICC_BPRINT(b, "\ts_addrmask 0x%08x\n",
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_S_ADDRMASK));
	ICC_BPRINT(b, "\ts_axi_m_stctl0 0x%08x\n",
		uma_read32_pa(wlc_hw->cm_window, icc_base + ICC_AXI_M_STCTL0));
	// MLO_AMGR REG
	ICC_BPRINT(b, "    AMGR:\n");
	ICC_BPRINT(b, "\tamgr_sigcfg 0x%08x\n",
		uma_read32_pa(wlc_hw->cm_window,
			wlc_hw->cm_base_pa + CM_MLO_AMGR_REGS_OFFSET +
			MLO_AMGR_SIGCFG(wlc_hw->corerev)));

	return BCME_OK;
} /* wlc_icc_dump */

/* Dump MLO ICC code info */
void
wlc_icc_update_linkid_shmx(wlc_hw_info_t *wlc_hw, uint16 mylinkid)
{
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_MYLINKID, (uint32)mylinkid);

	/* just for verification, read back and confirm */
	WL_TRACE(("ICC: assigned mlo link id[%d] in SHMx\n",
		wlc_bmac_read_shmx32(wlc_hw, MLO_DB_MYLINKID)));
}

void
BCMATTACHFN(wlc_icc_init_params)(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	icc_info->internal.mlo_host_flags[0] = MLOHF0_DEFAULT;

	if (D11REV_GE(wlc_hw->corerev, 141)) {
		/*
		 * Option 1 - Keep the txs in LMAC shm.
		 * Option 2 - HWA holds off the write idx update.
		 * Set MLOHF_NCONS_HWA_DEFER to use Option2.
		 */
		icc_info->internal.mlo_host_flags[0] |= MLOHF_NCONS_HWA_DEFER;
	} else {
#if defined(WL_MLO_TXS_MN_CMT)
		icc_info->internal.mlo_host_flags[0] |= MLOHF_GLOBAL_TXS;
#endif
	}

	icc_info->internal.mlo_host_flags[1] = ICC_ST_RESET;
}

/* Enable PUQ with MLO (cm4) */
void
wlc_icc_enable_puq(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	icc_info->internal.mlo_host_flags[0] |= MLOHF_PUQ;
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
		*(uint32*)icc_info->internal.mlo_host_flags);
	WL_ASSERT_FASTPATH_BCAST(wlc_hw);
}

void
wlc_icc_enable_ld_war(wlc_hw_info_t *wlc_hw)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	icc_info->internal.mlo_host_flags[0] |= MLOHF_LD_WAR_EN;
	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
		*(uint32*)icc_info->internal.mlo_host_flags);
	WL_ASSERT_FASTPATH_BCAST(wlc_hw);
}

/* Enable ULMU virtual handling */
void
wlc_icc_ulmu_cfg_upd(wlc_hw_info_t *wlc_hw, bool enable)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	if (enable) {
		icc_info->internal.mlo_host_flags[0] |= (MLOHF_VIRTUAL_Q);
	} else {
		icc_info->internal.mlo_host_flags[0] &= ~(MLOHF_VIRTUAL_Q);
	}

	wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
		*(uint32*)icc_info->internal.mlo_host_flags);
	WL_ASSERT_FASTPATH_BCAST(wlc_hw);
}

/* Disable ICC WAR for UBUS to AXI bridge issue */
void
wlc_icc_u2a_war(wlc_hw_info_t *wlc_hw, bool enable)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	if (icc_info != NULL) {
		if (enable) {
			icc_info->internal.mlo_host_flags[0] &= ~MLOHF_ICC_WAR_DIS;
		} else {
			icc_info->internal.mlo_host_flags[0] |= MLOHF_ICC_WAR_DIS;
		}

		/* The wlc_icc_reset will update to shm if the clk is not on now */
		if (wlc_hw->clk) {
			wlc_bmac_write_shmx32(wlc_hw, MLO_DB_HOST_FLAGS,
				*(uint32*)icc_info->internal.mlo_host_flags);
			WL_ASSERT_FASTPATH_BCAST(wlc_hw);
		}
	}
}

void
wlc_icc_dualcore_info_upd(wlc_hw_info_t *wlc_hw, uint32 dualcore_mode,
	uint32 other_dualcore_bmp, bool update_shm)
{
	wlc_icc_info_t *icc_info = wlc_hw->icc_info;

	if (icc_info == NULL) {
		return;
	}

	icc_info->internal.dualcore_mode = dualcore_mode;
	icc_info->internal.other_dualcore_bmp = other_dualcore_bmp;

	if (update_shm && wlc_hw->clk) {
		wlc_bmac_write_shmx32(wlc_hw, MLO_DB_DUALCORE_MODE,
			icc_info->internal.dualcore_mode);
		wlc_bmac_write_shmx32(wlc_hw, MLO_DB_O_DUALCORE_BMP,
			icc_info->internal.other_dualcore_bmp);
		WL_PRINT(("ICC: %s: dualcore_mode 0x%x other_dualcore_bmp 0x%x\n",
			__FUNCTION__, wlc_bmac_read_shmx32(wlc_hw, MLO_DB_DUALCORE_MODE),
			wlc_bmac_read_shmx32(wlc_hw, MLO_DB_O_DUALCORE_BMP)));
	}
}

uint32
wlc_icc_dualcore_mode(wlc_hw_info_t *wlc_hw)
{
	if (wlc_hw->icc_info) {
		return wlc_hw->icc_info->internal.dualcore_mode;
	} else {
		return DUALCORE_NON;
	}
}
#endif /* WL_SMAC && BCMMLC */
