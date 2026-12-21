/*
 * MLO ICC CM4 related declarations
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
 * $Id: wlc_icc.h 879651 2026-09-27 10:20:39Z $
 */

#ifndef _WLC_ICC_H_
#define _WLC_ICC_H_

#include "wlc_cfg.h"

// ICC access to host memory through the module BP
#define ICC_HOSTADDR64_HI32(addr)   ((addr) | SI_PCIE_DMA_H32) // address[63 ]

#define GL_MLO_DB_OFFSET	0x08800
#define MLO_DB_ACTIVE		(GL_MLO_DB_OFFSET + 0x00)
#define MLO_DB_MAP_STATUS	(GL_MLO_DB_OFFSET + 0x04)
#define MLO_DB_LINK_STATUS	(GL_MLO_DB_OFFSET + 0x08)
#define MLO_DB_PSMR_STATUS	(GL_MLO_DB_OFFSET + 0x0c)
#define MLO_DB_MYLINKID		(GL_MLO_DB_OFFSET + 0x10)
#define MLO_DB_ACTIVE_LINKS	(GL_MLO_DB_OFFSET + 0x14)
#define MLO_DB_DDR_ADDRL	(GL_MLO_DB_OFFSET + 0x18)
#define MLO_DB_DDR_ADDRH	(GL_MLO_DB_OFFSET + 0x1c)
#define MLO_DB_SYNC_ENABLE	(GL_MLO_DB_OFFSET + 0x20)
#define MLO_DB_HOST_FLAGS	(GL_MLO_DB_OFFSET + 0x24)
#define MLO_DB_ERR_REASON	(GL_MLO_DB_OFFSET + 0x28)
#define MLO_DB_PUQ_RING_MASK	(GL_MLO_DB_OFFSET + 0x2C)
#define MLO_DB_DUALCORE_MODE	(GL_MLO_DB_OFFSET + 0x30)
#define MLO_DB_O_DUALCORE_BMP	(GL_MLO_DB_OFFSET + 0x34)
#define MLO_DB_MLO_BSSIDX	(GL_MLO_DB_OFFSET + 0x38)
#define MLO_DB_MYHWMUTEXID	(GL_MLO_DB_OFFSET + 0x68) /* 16 bits */
#define MLO_DB_LINKID_BITMAP	(GL_MLO_DB_OFFSET + 0x6A) /* 16 bits */
#define MLO_DB_FIFO_BA64	(GL_MLO_DB_OFFSET + 0x6c)
#define MLO_DB_FIFO_BA256	(GL_MLO_DB_OFFSET + 0x70)
#define MLO_DB_FIFO_BA512	(GL_MLO_DB_OFFSET + 0x74)
#define MLO_DB_FIFO_BA1024	(GL_MLO_DB_OFFSET + 0x78)
#define MLO_DB_BME_BASEADDR	(GL_MLO_DB_OFFSET + 0x7c) /* base address of BME engine register */
#define MLO_DB_PUQCD_INIT	(GL_MLO_DB_OFFSET + 0x80) /* 128 PUQs init CD 16b each */
/* following section is reset by CM4 at init time */
#define MLO_DB_TSFSYNC_DIFF	(GL_MLO_DB_OFFSET + 0x180) /* 32L timing diff from MAP (usec) */
#define MLO_DB_TSFSYNC_DIFF_L	MLO_DB_TSFSYNC_DIFF
#define MLO_DB_TSFSYNC_DIFF_H	(GL_MLO_DB_OFFSET + 0x184) /* 32H timing diff from MAP (usec) */
#define MLO_DB_TSFSYNC_CNT	(GL_MLO_DB_OFFSET + 0x188) /* tsf_sync update count */

typedef enum {
	ICC_ST_RESET		= 0x0,
	ICC_ST_SOFT_RESET	= 0x1,
	ICC_ST_PRE_READY	= 0x2,
	ICC_ST_ENABLE		= 0x10,
	ICC_ST_READY		= 0x20,
	ICC_ST_IN_SYNC		= 0x30
} icc_status_ind_t;

enum mlo_err_reason_e {
	ERR_NONE                = 0,
	ERR_DRIVER_HALT         = 1,
	ERR_MLO_ASSERT          = 2,
	ERR_SMAC_ASSERT         = 3,
	ERR_PSMR_ASSERT         = 4,
	ERR_OTHER_RSVD          = 16,
	ERR_OTHER_DRIVER_HALT   = 17,
	ERR_OTHER_LINK_ASSERT   = 18
};

enum dualcore_mode_e {
	DUALCORE_NON		= 0,	/* default will be COREA active */
	DUALCORE_A		= 1,	/* CoreA only active */
	DUALCORE_B		= 2,	/* CoreB only active */
	DUALCORE_AB		= 3,	/* Both cores are active */
};

#define ICC_MLO_ACTIVE_OFF	0
#define ICC_MLO_ACTIVE_ON	1

/* Flags for MLO_HOST_FLAGS */
#define MLOHF_BCAST_EN_ICC	0x00000001	/* enable bcast support using icc */
#define MLOHF_BCAST_EN_FP	0x00000002	/* enable bcast fp support */
#define MLOHF_BCAST_REL_LOCK	0x00000004	/* enable bcast msging releaseing lock too */
#define MLOHF_VIRTUAL_Q		0x00000010	/* enable ULMU virtual Q */
#define MLOHF_PUQ		0x00000020	/* enable PUQ */
#define MLOHF_GLOBAL_TXS	0x00000040	/* enable global txs mode */
/* only used for UHR, 0: hold the last ncons txs in LMAC; 1: hold the txs in HWA */
#define MLOHF_NCONS_HWA_DEFER	0x00000040
#define MLOHF_HOFTXCNT_CONS	0x00000080	/* enable hof txcn consume mode */
#define MLOHF_ICC_WAR_DIS	0x00000100	/* disable icc WAR to use m2mdma */
#define MLOHF_LD_WAR_EN		0x00000200	/* enable MLO LD WAR for 6721B0 */
#define MLOHF0_DEFAULT		(MLOHF_BCAST_EN_ICC | MLOHF_HOFTXCNT_CONS | MLOHF_BCAST_REL_LOCK)

#define MLOHFMAX	1   /* Number of valid CM4 hostflag half-word (uint16) */

/* RUCFG address on sram */
#define RUCFG_HE_OFFSET         0x9400
#define RUCFG_HE_SIZE           1536
#define RUCFG_HE_BW20		(RUCFG_HE_OFFSET + 0)
#define RUCFG_HE_BW40		(RUCFG_HE_OFFSET + 384)
#define RUCFG_HE_BW80		(RUCFG_HE_OFFSET + 768)
#define RUCFG_HE_BW160		(RUCFG_HE_OFFSET + 1152)

#define RUCFG_EHT_OFFSET        (RUCFG_HE_OFFSET + RUCFG_HE_SIZE)       // 0x9a00
#define RUCFG_EHT_SIZE          2304
#define RUCFG_EHT_BW20		(RUCFG_EHT_OFFSET + 0)
#define RUCFG_EHT_BW40		(RUCFG_EHT_OFFSET + 384)
#define RUCFG_EHT_BW80		(RUCFG_EHT_OFFSET + 768)
#define RUCFG_EHT_BW160		(RUCFG_EHT_OFFSET + 1152)
#define RUCFG_EHT_BW320		(RUCFG_EHT_OFFSET + 1536)

/* NPCA RUCFG address on sram */
#define RUCFG_NPCA_OFFSET	0xb200
#define RUCFG_NPCA_SIZE		1536
#define RUCFG_NPCA_BW80		(RUCFG_NPCA_OFFSET + 0)
#define RUCFG_NPCA_BW160	(RUCFG_NPCA_OFFSET + 384)
#define RUCFG_NPCA_BW320	(RUCFG_NPCA_OFFSET + 768)

/* Flags in MLO_DB_HOST_FLAGS */
#define MLO_MHF_BCAST_EN	0x0001	/* enable mlo fast path broadcast */

#define NUM_LINKS_BSSIDX	2
#define NUM_BSS_BSSIDX		16

/* SW mantained icc state */
#define ICC_STATE_SUSP		0x1

/* HW MAC2 REG offset */
#define MAC2_RST_CTL		0x4
#define MAC2_ICCRST_STS		0x8
#define ICC_HALT_CTL		0x20
#define ICC_HALT_STS		0x24

/* HW MAC2 TxS reg offset */
#define TXSDMA_DESC0_CTL2	0x008
#define TXSDMA_DESC0_STS	0x00C
#define TXS_COMMIT0		0x180
#define TXSDMA_DMA_CTL_STS_DBG0	0x188
#define TXSDMA_M2M_CTL_STS_DBG0	0x18c
#define TXSDMA_M2M_CTL_STS_DBG3 0x198
#define TXSDMA_M2M_CTL_STS_DBG5 0x1A0
#define TXSDMA_M2M_CTL_STS_DBG6 0x1A4
#define TXSDMA_M2M_CTL_STS_DBG8	0x1AC

#define TXSDMA_DESC0_CTL2_RESET_SHIFT		31
#define TXSDMA_DESC0_CTL2_RESET_MASK \
	(0x1 << TXSDMA_DESC0_CTL2_RESET_SHIFT)
#define TXSDMA_DESC0_STS_BE_SHIFT		30	/**< buffer empty */
#define TXSDMA_DESC0_STS_BE_MASK \
	(0x1 << TXSDMA_DESC0_STS_BE_SHIFT)
#define TXS_COMMIT0_CNT_SHIFT	0
#define TXS_COMMIT0_CNT_MASK \
	(0xff << TXS_COMMIT0_CNT_SHIFT)
#define TXS_COMMIT0_IF_ID_SHIFT	12
#define TXS_COMMIT0_IF_ID_MASK \
	(0x1 << TXS_COMMIT0_IF_ID_SHIFT)
#define TXS_COMMIT0_RESET_SHIFT	31
#define TXS_COMMIT0_RESET_MASK \
	(0x1 << TXS_COMMIT0_RESET_SHIFT)
#define TXSDMA_M2M_CTL_STS_DBG_PCC_SHIFT	0	/**< [7:0] pending to commit count */
#define TXSDMA_M2M_CTL_STS_DBG_PCC_MASK \
	(0xff << TXSDMA_M2M_CTL_STS_DBG_PCC_SHIFT)
#define TXSDMA_M2M_CTL_STS_DBG_UCC_SHIFT	16	/**< [23:16] ucode commit count  */
#define TXSDMA_M2M_CTL_STS_DBG_UCC_MASK \
	(0xff << TXSDMA_M2M_CTL_STS_DBG_UCC_SHIFT)

#define TXSDMA_IDLE_DELAY_MAX	100

/* HW ICC reg offset */
#define ICC_GLOBAL_CTL		0x00010004
#define ICC_AXI_CHOP_CTL	0x00010010
#define ICC_AXI_M_STCTL0	0x00010018
#define ICC_AXI_M_STCTL0_CACHE_MASK	0x00001E00 /* bits 9-12 */
#define ICC_AXI_M_STCTL0_CACHE_SHIFT	9
#define ICC_AXI_M_L0ADDRL	0x00010020
#define ICC_AXI_M_L0ADDRH	0x00010024
#define ICC_AXI_M_L1ADDRL	0x00010028
#define ICC_AXI_M_L1ADDRH	0x0001002C
#define ICC_AXI_M_L2ADDRL	0x00010030
#define ICC_AXI_M_L2ADDRH	0x00010034
#define ICC_AXI_M_L3ADDRL	0x00010038
#define ICC_AXI_M_L3ADDRH	0x0001003C
#define ICC_IMSG_0_CTL		0x00010058
#define ICC_IBA_0_CTL		0x00010064
#define ICC_IMSG_1_CTL		0x00010070
#define ICC_IMSG_2_CTL		0x00010078
#define ICC_IBA_1_CTL		0x0001007C
#define ICC_IBA_2_CTL		0x00010094
#define ICC_IMSG_3_CTL		0x000100A0
#define ICC_IBA_3_CTL		0x000100AC
#define ICC_CPU_W0ADDRL		0x000100B8
#define ICC_CPU_W0ADDRH		0x000100BC
#define ICC_AXI_S_ADDRMASK	0x00010150
#define ICC_ISTATE_0_CTL	0x00010160
#define ICC_ISTATE_1_CTL	0x00010170
#define ICC_ISTATE_2_CTL	0x00010180
#define ICC_ISTATE_3_CTL	0x00010190
#define ICC_AXI_M_S1_L0ADDRL	0x000102A0
#define ICC_AXI_M_S1_L0ADDRH	0x000102A4
#define ICC_AXI_M_S1_L1ADDRL	0x000102A8
#define ICC_AXI_M_S1_L1ADDRH	0x000102AC
#define ICC_AXI_M_S1_L2ADDRL	0x000102B0
#define ICC_AXI_M_S1_L2ADDRH	0x000102B4
#define ICC_AXI_M_S1_L3ADDRL	0x000102B8
#define ICC_AXI_M_S1_L3ADDRH	0x000102BC

#define ICC_RESET_MAC2_SPINWAIT_CNT	5000	/* uS: 5mS */
#define ICC_RESET_MAC2_DELAY	5

#define ICC_MULTISLICE_OWNER_SPINWAIT_CNT	500000u /* uS: 500mS */

/* MLO processor states, must be the same offset of gl_mlo_db_t in uCode */
typedef struct wlc_icc_internal {
	uint32	mlo_active;	/* host- reset 0 -> 1- all links are up
				  * (enable icc transactions)
				  */
	uint32	map_status;	/* host- reset 0 -> enable -> ready -> in_sync
				  * host reset and read cm4 to update
				  */
	uint32	link_status;	/* host- reset 0 -> link->reset 1  ->  enable -> ready -> in_sync
				  * (local link) host reset cm4 to update, psmr to use
				  */
	uint32	psmr_status;	/* host- reset 0 -> psmr ready 1
				  * (local link) host reset, psmr to update, cm4 use
				  */
	int32	mylinkid;	/* [0,1,2] 0=MAP, -1=Invalid (== M_MLO_LINK_ID for psmr) */
	uint32	active_links;	/* links bitmap 0x7 for link0,1,2 active */
	uint64	ddr_shared;	/* backplane setting for ddr access (ddr_mutex) */
	uint32	sync_enable;	/* enable tsf_sync functionality */
	uint16	mlo_host_flags[2];
	uint32	mlo_err_reason;	/* error reason indicated by lmac */
	uint32	cd_bit_mask;	/* depth of AQM descriptor ring mask */
	/* dualcore info must be configured for both cores (even if not active) */
	uint32	dualcore_mode;	/* setting dual core operation (dualcore_mode_e) */
	uint32	other_dualcore_bmp;	/* non 0 value- the bmp of dual core chip in the system */
	uint8	mlo_bssidx[NUM_LINKS_BSSIDX][NUM_BSS_BSSIDX];
	uint	hwmutex_dis;	/* read from nvram */
	uint16  hwmutex_id;	/* hardware mutex ID */
	uint16  pciehostid_2_mlolinkid;	/* PCIe host ID to MLO link ID mapping */
	uint8   ap_unit_map;	/* current MAP AP unit */
} wlc_icc_internal_t;

/* Module states */
typedef struct wlc_icc_info {
	wlc_icc_internal_t      internal;
	bool                    loaded; /* TRUE after ICC code downloaded */
	bool                    enabled;
	bool                    owner;
	bool                    reset;
	uint32                  state;
} wlc_icc_info_t;

#if defined(WL_SMAC) && defined(BCMMLC)
bool wlc_icc_hw_supported(uint corerev);
wlc_icc_info_t* BCMATTACHFN(wlc_icc_attach)(wlc_hw_info_t *wlc_hw);
void BCMATTACHFN(wlc_icc_detach)(wlc_hw_info_t *wlc_hw);
void BCMATTACHFN(wlc_icc_init_params)(wlc_hw_info_t *wlc_hw);
void wlc_icc_reset(wlc_hw_info_t *wlc_hw);
void wlc_icc_config_db(wlc_hw_info_t *wlc_hw);
void wlc_icc_enable(wlc_hw_info_t *wlc_hw);
void wlc_icc_update_linkid_shmx(wlc_hw_info_t *wlc_hw, uint16 mylinkid);
void BCMINITFN(wlc_icc_mlofw_download)(wlc_hw_info_t *wlc_hw);
void BCMINITFN(wlc_icc_mlofw_start)(wlc_hw_info_t *wlc_hw);
void BCMINITFN(wlc_icc_mlofw_stop)(wlc_hw_info_t *wlc_hw);
void BCMINITFN(wlc_icc_mlofw_halt)(wlc_hw_info_t *wlc_hw);
void BCMINITFN(wlc_icc_reset_mac2)(wlc_hw_info_t *wlc_hw);
void wlc_icc_ready_all(wlc_hw_info_t *wlc_hw);
int wlc_icc_dump(void *ctx, struct bcmstrbuf *b);
void wlc_icc_enable_puq(wlc_hw_info_t *wlc_hw);
void wlc_icc_enable_ld_war(wlc_hw_info_t *wlc_hw);
extern void wlc_icc_ulmu_cfg_upd(wlc_hw_info_t *wlc_hw, bool enable);
void wlc_icc_u2a_war(wlc_hw_info_t *wlc_hw, bool enable);
void wlc_icc_dualcore_info_upd(wlc_hw_info_t *wlc_hw, uint32 dualcore_mode,
	uint32 other_dualcore_bmp, bool update_shm);
uint32 wlc_icc_dualcore_mode(wlc_hw_info_t *wlc_hw);
#else
#define wlc_icc_mlofw_download(a) do {} while (0)
#define wlc_icc_mlofw_start(a) do {} while (0)
#define wlc_icc_mlofw_stop(a) do {} while (0)
#define wlc_icc_mlofw_halt(a) do {} while (0)
#define wlc_icc_reset_mac2(a) do {} while (0)
#define wlc_icc_config_db(a) do {} while (0)
#define wlc_icc_ulmu_cfg_upd(a, b) do {} while (0)
#define wlc_icc_u2a_war(a, b) do {} while (0)
#define wlc_icc_dualcore_info_upd(a, b, c) do {} while (0)
#define wlc_icc_dualcore_mode(a) DUALCORE_NON
#endif /* WL_SMAC && BCMMLC */

#endif /* _WLC_ICC_H_ */
