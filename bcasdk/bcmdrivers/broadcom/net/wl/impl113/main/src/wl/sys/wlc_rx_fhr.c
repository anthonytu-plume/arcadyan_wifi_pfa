/**
 * Common (OS-independent) portion of Broadcom 802.11 Networking Device Driver
 * D11 FHR Filter configuration module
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
 * $Id: wlc_rx_fhr.c 879349 2026-09-21 08:19:32Z $
 */
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>

#include <wlc_types.h>
#include <wlc_cfg.h>
#include <wlc_pub.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_dump.h>
#include <d11_cfg.h>
#include <d11_hc_hin.h>
#include <wlc_pktfetch.h>
#include <wlc_rx_fhr.h>
#include <bcm_pcie_bar.h>
#include <bcmudp.h>
#include <bcmendian.h>
#ifndef DONGLEBUILD
#include <pcicfg.h>
#else
#include <mlc_export.h>
#endif

#define MAC_AXI_FHRTABLE			0x0000d000  // Offset from D11 Slave 0xd000 - 0xefff
#define MAC_AXI_FHRSTATS			0x0000f000  // Offset from D11 Slave 0xf000 - 0xf0ff
#define MAC_AXI_FHRBASE_OFFSET			MAC_AXI_FHRTABLE
#define MAC_AXI_FHRSTATS_OFFSET_FROM_BASE	(MAC_AXI_FHRSTATS - MAC_AXI_FHRBASE_OFFSET)
#define MAC_AXI_MLO_FHRTABLE			0x00118000  // MLO FHR BASE 0x28918000 - 0x28919FFF
#define MAC_AXI_MLO_FHRBASE_OFFSET		MAC_AXI_MLO_FHRTABLE
#define MAC_AXI_MLO_FHRTABLE_OFFSET_FROM_BASE	(MAC_AXI_MLO_FHRTABLE - MAC_AXI_FHRBASE_OFFSET)
#define MAC_AXI_MLO_FHRSTATS			0x0011a000  // MLO FHR STATS 0x2891a000 - 0x2891a0FF
#define MAC_AXI_MLO_FHRSTATS_OFFSET_FROM_BASE	(MAC_AXI_MLO_FHRSTATS - MAC_AXI_MLO_FHRTABLE)

// SW doesnt program more than 16 filters in FHR block .
// To support fifo-3 phyrxtstaus, 16 bits from the filtermap were given away.
#define RX_FHR_FILTERS_SW			16
// 12 Hardwired filters
#define RX_FHR_FILTERS_HW			12
#define RX_FHR_FILTERS_HW_BIT_POSITION		16

// VeriWave specific UDP source/destination port numbers
#define VW_UDP_SRC_PORT				45000
#define VW_UDP_DST_PORT				46000

/* Bits in objaddr */
#define _OBJADDR_INDEX_SHIFT			0
#define _OBJADDR_INDEX_MASK			(0xffff << _OBJADDR_INDEX_SHIFT)
#define _OBJADDR_SELECT_SHIFT			16
#define _OBJADDR_SELECT_MASK			(0xff << _OBJADDR_SELECT_SHIFT)
#define _OBJADDR_WRITEINC_SHIFT			24
#define _OBJADDR_WRITEINC_MASK			(0x1 << _OBJADDR_WRITEINC_SHIFT)
#define _OBJADDR_READINC_SHIFT			25
#define _OBJADDR_READINC_MASK			(0x1 << _OBJADDR_READINC_SHIFT)

/* Bits in objdata */
#define _OBJADDR_DATA_SHIFT			0
#define _OBJADDR_DATA_MASK			(0xffffffff << _OBJADDR_DATA_SHIFT)

#define HTC_HW_PAD				4

// Compute an element address, given a table base and the element's index
#define FHR_TABLE_ADDR(type, base, indx) \
	((base) + ((indx) * sizeof(type)))

#define FHR_WR(ADDR, VAL32) \
({ \
	W_REG(NULL, (volatile uint32 *)((uintptr)(ADDR)), (uint32)(VAL32)); \
})

#ifdef DONGLEBUILD
#define FHR_RD_MEM(STRUCT, FHR_MEM, MEM) \
({ \
	int i; \
	volatile uint32 *src_p = (uint32 *)FHR_MEM; \
	uint32 *dst_p = (uint32 *)(MEM); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access  */ \
	} \
})

#define FHR_WR_MEM(STRUCT, FHR_MEM, MEM) \
({ \
	int i; \
	uint32 *src_p = (uint32 *)(MEM); \
	volatile uint32 *dst_p = (uint32 *)FHR_MEM; \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		*(dst_p + i) = *(src_p + i); /* AXI Access */ \
	} \
})
#else /* !DONGLEBUILD */
#define FHR_RD_MEM(STRUCT, FHR_MEM, BUF) \
({ \
	int i; \
	volatile uint32 *src_p = (uint32 *)FHR_MEM; \
	uint32 *dst_p = (uint32 *)(BUF); \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		dst_p[i] = R_REG(NULL, (src_p + i)); \
	} \
})

#define FHR_WR_MEM(STRUCT, FHR_MEM, BUF) \
({ \
	int i; \
	uint32 *src_p = (uint32 *)(BUF); \
	volatile uint32 *dst_p = (uint32 *)FHR_MEM; \
	for (i = 0; i < sizeof(STRUCT) / NBU32; i++) { \
		W_REG(NULL, (dst_p + i), *(src_p + i)); \
	} \
})
#endif /* !DONGLEBUILD */

#define FHR_RX_FILTERS_MAX		    32          // Max Filters in FHR
#define FHR_RX_FILTER_PARAMS_MAX	    6           // Max Params per FHR Filter

#define MAC_RX_FHR_REGION_SIZE_1MB	    0x00100000	// 1MB region siz
/* HIN MLO APB region in 8K apart from D11 regs */
#define MAC_HC_HIN_OFFSET		    (2 * SI_CORE_SIZE)

// Use HC_HIN_REGS::ObjAddr(0x160) and ObjData(0x164) for indirect access
// Use Indirect Access via ObjAddr/ObjData to write RxData FHR register file
#define MAC_AXI_RXDATA_FHR_SELECT	    0xe		// Indirect Access to FHR
#define MAC_AXI_RXDATA_MLO_FHR_SELECT	    0x17	// Indirect Access to MLO FHR
#define MAC_AXI_RXDATA_FHR_RF(idx)	    ((idx) << 5)// bits 9:5 in ObjAddr

/* Bits in rxfilteren */
#define _RXFILTEREN_PERFILTEREN_SHIFT	    0
#define _RXFILTEREN_PERFILTEREN_MASK \
	(0xffffffff << _RXFILTEREN_PERFILTEREN_SHIFT)

/* Bits in rxhwactrl */
#define _RXHWACTRL_GLOBALFILTEREN_SHIFT	    0
#define _RXHWACTRL_GLOBALFILTEREN_MASK \
	(0x1 << _RXHWACTRL_GLOBALFILTEREN_SHIFT)
#define _RXHWACTRL_PKTCOMPEN_SHIFT	    2
#define _RXHWACTRL_PKTCOMPEN_MASK \
	(0x1 << _RXHWACTRL_PKTCOMPEN_SHIFT)
#define _RXHWACTRL_CLRALLFILTERSTAT_SHIFT   3
#define _RXHWACTRL_CLRALLFILTERSTAT_MASK \
	(0x1 << _RXHWACTRL_CLRALLFILTERSTAT_SHIFT)
#define _RXHWACTRL_CLRAFILTERSTAT_SHIFT	    4
#define _RXHWACTRL_CLRAFILTERSTAT_MASK \
	(0x1 << _RXHWACTRL_CLRAFILTERSTAT_SHIFT)
#define _RXHWACTRL_CLRALLFLOWSTAT_SHIFT	    5
#define _RXHWACTRL_CLRALLFLOWSTAT_MASK \
	(0x1 << _RXHWACTRL_CLRALLFLOWSTAT_SHIFT)
#define _RXHWACTRL_CLRAFLOWSTAT_SHIFT	    6
#define _RXHWACTRL_CLRAFLOWSTAT_MASK \
	(0x1 << _RXHWACTRL_CLRAFLOWSTAT_SHIFT)
#define _RXHWACTRL_ID_SHIFT		    8
#define _RXHWACTRL_ID_MASK \
	(0xff << _RXHWACTRL_ID_SHIFT)

// A filter's parameter has a 32bit configuration, and a bitmask and patter.
#define FHR_RX_FILTERS_PARAM_WORDS	    5
#define FHR_RX_FILTERS_PARAM_BYTES	    (FHR_RX_FILTERS_PARAM_WORDS * NBU32)

// Each filter has a 32bit configuration, and upto 6 parameters.
#define FHR_RX_FILTERS_ENTRY_WORDS \
	(1 + (FHR_RX_FILTERS_PARAM_WORDS * FHR_RX_FILTER_PARAMS_MAX) +1)
#define FHR_RX_FILTERS_ENTRY_BYTES  (FHR_RX_FILTERS_ENTRY_WORDS * NBU32)
#define FHR_RX_FILTERS_ENTRY_PARAMS_WORDS \
	(FHR_RX_FILTERS_PARAM_WORDS * FHR_RX_FILTER_PARAMS_MAX)
#define FHR_RX_FILTRS_ENTRY_PARAMS_BYTES    (FHR_RX_FILTERS_ENTRY_PARAMS_WORDS * NBU32)

#define FHR_RX_FILTERS_WORDS \
	(FHR_RX_FILTERS_ENTRY_WORDS * FHR_RX_FILTERS_MAX)
#define FHR_RX_FILTERS_BYTES		    (FHR_RX_FILTERS_WORDS * NBU32)

// Each filter's bitmask and pattern is 64 bits wide
#define FHR_RX_FILTERS_PATTERN_WORDS	    2     // 64 bits wide
#define FHR_RX_FILTERS_PATTERN_BYTES	    (FHR_RX_FILTERS_PATTERN_WORDS * NBU32)

#define ETHER_TYPE_2_OFFSET		    14	  // DA(6) + SA(6)+ PAD(2)

/*
 * -------------------------------
 * Section: Debug macros
 * -------------------------------
 */
// #define FHR_DBG

#ifdef FHR_DBG
#define FHR_DGB_PRINT(x) \
({ \
	printf("FHR %s() %d: ", __FUNCTION__, __LINE__); \
	printf x; \
})
#else
#define FHR_DGB_PRINT(x)
#endif /* FHR_DBG */

typedef enum wlc_rx_fhr_hw_filter_type
{
	FHR_RX_HW_FILTER_MULTICAST = 16,   // Multicast Frame Filter
	FHR_RX_HW_FILTER_EAPOL = 17,       // EAPOL Frame Filter
	FHR_RX_HW_FILTER_VLAN_EAPOL = 18,  // EAPOL Frame in VLAN TAGGED Filter
	FHR_RX_HW_FILTER_ARP = 19,         // ARP Frame Filter
	FHR_RX_HW_FILTER_IPV4_TCP = 20,    // IPV4 TCP Frame Filter
	FHR_RX_HW_FILTER_IPV4_CAPWAP = 21, // IPV4 CAPWAP Frame Filter
	FHR_RX_HW_FILTER_IPV4_ICMP = 22,   // IPV4 ICMP Frame Filter
	FHR_RX_HW_FILTER_IPV4_DHCP = 23,   // IPV4 DHCP discover/request Frame Filter
	FHR_RX_HW_FILTER_IPV4_UDP_VW = 24, // IPV4 UDP VeriWave Frame Filter
	FHR_RX_HW_FILTER_IPV6_TCP = 25,    // IPV6 TCP Frame Filter
	FHR_RX_HW_FILTER_IPV6_UDP_VW = 26, // IPV6 UDP VeriWave Frame Filter
	FHR_RX_HW_FILTER_NON_IPV4_6 = 27   // Non IPV4 and Non IPV6 Frame Filter
} wlc_rx_fhr_hw_filter_type_t;

typedef enum wlc_rx_fhr_filter_type
{
	FHR_RX_FILTER_FILTER_DISABLED		= 0,
	FHR_RX_FILTER_PKTFETCH			= 1,
	FHR_RX_FILTER_L2FILTER			= 2,
	FHR_RX_FILTER_LLC_SNAP_DA		= 3,
	FHR_RX_FILTER_FILTER_TYPE_MAX		= 4
} wlc_rx_fhr_filter_type_t;

typedef union wlc_rx_fhr_filter_param
{
	uint8   u8[FHR_RX_FILTERS_PARAM_BYTES];   // 20 Bytes
	uint32 u32[FHR_RX_FILTERS_PARAM_WORDS];   // (1 + 2 + 2) = 5 Words

	struct {
		struct {
			uint32 polarity         :  1;     // +----- word#0
			uint32 PAD              :  7;
			uint32 offset           : 11;
			uint32 PAD              : 13;
		} config;

		uint8 bitmask[FHR_RX_FILTERS_PATTERN_BYTES]; // word#1, #2 = 64 bits
		uint8 pattern[FHR_RX_FILTERS_PATTERN_BYTES]; // word#3, #4 = 64 bits
	};

} wlc_rx_fhr_filter_param_t;

// Layout of FHR statistics in MAC memory
typedef uint32 wlc_rx_fhr_data_stats_entry_t;
typedef struct wlc_rx_fhr_data_stats
{
	wlc_rx_fhr_data_stats_entry_t fhr_stats[FHR_RX_FILTERS_MAX];
} wlc_rx_fhr_data_stats_t;

// Layout of a Filter Hardware Resource' Filter in MAC memory
typedef union wlc_rx_fhr_data_entry
{
	uint8   u8[FHR_RX_FILTERS_ENTRY_BYTES];   // 128 Bytes
	uint32 u32[FHR_RX_FILTERS_ENTRY_WORDS];   //  32 Words

	struct {
		struct {
			uint32 id               :  8;	    // +----- word#0
			uint32 polarity         :  1;
			uint32 type             :  3;	    // SW use only, RSVD in HW
			uint32 param_count      :  4;
			uint32 PAD              : 16;
		} config;				    // filter configuration

		wlc_rx_fhr_filter_param_t params[FHR_RX_FILTER_PARAMS_MAX];
		uint32 rsvd;
	};
} wlc_rx_fhr_data_entry_t;

typedef struct wlc_rx_fhr_data_filter
{
	void			    *next;         // single linked list
	wlc_rx_fhr_data_entry_t	    filter;        // FHR filter entry
} wlc_rx_fhr_data_filter_t;

// Layout of a FHR filter in MAC memory
typedef union wlc_rx_fhr_data_fhr
{
	uint8   u8[FHR_RX_FILTERS_BYTES];
	uint32 u32[FHR_RX_FILTERS_WORDS];

	wlc_rx_fhr_data_entry_t fhr[FHR_RX_FILTERS_MAX];
} wlc_rx_fhr_data_fhr_t;

typedef struct wlc_rx_fhr_data
{
	uintptr			    mac_fhr_base;	// AXI access of FHR regfile
	uintptr			    mac_fhr_stats;	// AXI access of FHR stats
#ifdef WL_MLO
	uintptr			    mac_mlo_fhr_base;	// AXI access of MLO FHR regfile
	uintptr			    mac_mlo_fhr_stats;	// AXI access of MLO FHR stats
#endif /* WL_MLO */

	uint32			    fhr_pktfetch_bmp;	// enabled pktfetch filter bitmap
	uint32			    fhr_l2filter_bmp;   // enabled l2filter filter bitmap
	uint32			    llc_snap_da_filter_bmp;  // enabled llc_snap filter bitmap

	uint32			    bcmc_filter;	// l2filter filter bitmap for BCMC
	uint32			    non_ip_filter;	// l2filter filter bitmap for non IP
	uint32			    udpv6_filter;	// l2filter filter bitmap for UDPv6
	uint32			    udpv4_filter;	// l2filter filter bitmap for UDPv4
	uint32			    tcp_filter;		// l2filter filter bitmap for TCP
	uint32			    chainable_filters;  // chainable filter bitmap

	uint32			    dot1x_filter;	// pktfetch filter bitmap for 802.1x
	uint32			    ls_oui_zero;	// llc snap oui all zero AA AA 03 00 00 00
	uint32			    rfc894_r1;		// AA AA 03 00 00 00 !0x80f3
	uint32			    rfc894_r2;		// AA AA 03 00 00 00 !0x8137
	uint32			    rfc894_r3;		// AA AA 03 00 00 F8 0x80f3
	uint32			    rfc894_r4;		// AA AA 03 00 00 F8 0x8137

	uint32			    rxfilteren;		// Enabled filters

	uint32			    param_count;	// index of next build parameter
	wlc_rx_fhr_data_filter_t	    *fhr_build; // current FHR filter being built
	wlc_rx_fhr_data_filter_t	    *fhr_flist; // free list of filters

	wlc_rx_fhr_data_filter_t	    fhr[FHR_RX_FILTERS_MAX];

	uint32			    fhr_ins_cnt;	// number of FHR filter adds
	uint32			    fhr_del_cnt;	// number of FHR filter deletes
	uint32			    fhr_err_cnt;	// number of filter failures

#if defined(ICMP)
	uint32			    ip_filter;		// pktfetch filter bitmap for IP packet
#endif
	uint32			    non_htc_filter_mask; // filters mask for packets without HTC
	uint32			    htc_filter_mask;    // filter mask for packets with HTC
} wlc_rx_fhr_data_t;

typedef struct wlc_rx_fhr_info {
	volatile hc_hin_regs_t		*hin_regs;		// Handcoded mac regs
	volatile hc_mlo_hin_regs_t	*hin_mloregs;		// Handcoded mlo mac regs
#if !defined(DONGLEBUILD)
	pcie_bar_window_saved_t		saved;
#endif /* !DONGLEBUILD */
	wlc_rx_fhr_data_t		fhr_data;
	uint32				d11_fhr_base_pa;	// d11 FHR base PA
	uint32				mlo_d11_fhr_base_pa;	// d11 FHR MLO base PA
	wlc_info_t			*wlc;			// Back pointer to wlc
	bool				initialized;		// Intialized or not
} wlc_rx_fhr_info_t;

static void wlc_rx_fhr_base_config(wlc_info_t *wlc);
#ifdef WL_MLO
#if defined(BCMDBG)
static void wlc_rx_fhr_mlo_base_config(wlc_info_t *wlc);
#endif
static void wlc_rx_fhr_hin_mloregs_config(wlc_info_t *wlc);
#endif /* WL_MLO */
static void wlc_rx_fhr_addr_restore(wlc_info_t *wlc);

/*
 * -------------------------------
 * Section: FHR Block exposed APIs
 * -------------------------------
 */
#ifdef WL_RX_FHR_DATA
// Determine whether any filters hit a pktfetch filter type
uint32
wlc_rx_fhr_is_pktfetch(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->fhr_pktfetch_bmp & fhr_filter_match);
} // wlc_rx_fhr_is_pktfetch

// Determine whether any filters hit a 802.1x type
uint32
wlc_rx_fhr_is_dot1x(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->dot1x_filter & fhr_filter_match);
} // wlc_rx_fhr_is_dot1x

uint32
wlc_rx_fhr_is_ls_oui_zero(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->ls_oui_zero & fhr_filter_match);
} // wlc_rx_fhr_is_ls_oui_zero

// Determine whether any filters hit a BCMC type
uint32
wlc_rx_fhr_is_non_ip(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->non_ip_filter & fhr_filter_match);
} // wlc_rx_fhr_is_non_ip

// Determine whether any filters hit a UDPv6 type
uint32
wlc_rx_fhr_is_udpv6(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->udpv6_filter & fhr_filter_match);
} // wlc_rx_fhr_is_udpv6

// Determine whether any filters hit a UDPv4 type
uint32
wlc_rx_fhr_is_udpv4(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->udpv4_filter & fhr_filter_match);
} // wlc_rx_fhr_is_udpv4

// Determine whether any filters hit a TCP type
uint32
wlc_rx_fhr_is_tcp(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_data->tcp_filter & fhr_filter_match);
} // wlc_rx_fhr_is_tcp

// Clear chainable filter bits
uint32
wlc_rx_fhr_unchainable(wlc_info_t *wlc, uint32 fhr_filter_match)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	return (fhr_filter_match & ~(fhr_data->chainable_filters));
} // wlc_rx_fhr_unchainable

uint32
wlc_rx_fhr_filter_mask(wlc_info_t *wlc, uint32 filtermap, bool htc)
{
	if (D11REV_LT(wlc->pub->corerev, 141)) {
		wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
		wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

		if (htc)
			filtermap &= fhr_data->htc_filter_mask;
		else
			filtermap &= fhr_data->non_htc_filter_mask;
	}

	return filtermap;
} // wlc_rx_fhr_filter_mask
#endif /* WL_RX_FHR_DATA */

/*
 * -----------------------------------------------------------------------------
 * Section: fhr_data block bringup: attach, detach, and init phases
 * -----------------------------------------------------------------------------
 */
#ifdef WL_RX_FHR_IND
// Use Indirect Access to configure FHR register file
// FHR Register file and FHR counter statistics. Then remove this function.
static void
wlc_rx_fhr_indirect_write(wlc_rx_fhr_info_t *fhr_info, wlc_rx_fhr_data_entry_t *filter)
{
	int i, j;
	uint32 v32;
	volatile hc_hin_regs_t *hin_regs;
	wlc_rx_fhr_filter_param_t *param;

	hin_regs = fhr_info->hin_regs;

	ASSERT(hin_regs != (hc_hin_regs_t*)NULL);

	// Select FHR
	v32 = (0U
		| BCM_SBF(MAC_AXI_RXDATA_FHR_RF(filter->config.id), _OBJADDR_INDEX)
		| BCM_SBF(MAC_AXI_RXDATA_FHR_SELECT, _OBJADDR_SELECT)
		| BCM_SBIT(_OBJADDR_WRITEINC)
		| 0U);

	FHR_WR((volatile uint32 *)&hin_regs->objaddr, (uint32)v32);
	v32 = R_REG(NULL, (volatile uint32 *)&hin_regs->objaddr); // ensure WR completes

	// Write-out the entire filter using WR address auto increment and ObjData
	v32 = filter->u32[0]; // wlc_rx_fhr_data_entry_t::config
	FHR_WR((volatile uint32 *)&hin_regs->objdata, (uint32)v32);

	for (i = 0; i < FHR_RX_FILTER_PARAMS_MAX; i++) {
		param = &filter->params[i];
		for (j = 0; j < FHR_RX_FILTERS_PARAM_WORDS; j++) { // 5 Words
			v32 = param->u32[j];
			FHR_WR((volatile uint32 *)&hin_regs->objdata, (uint32)v32);
		} // for params: config, bitmask[0..31, 32..63] pattern[0..31, 32..63]
	} // for param_count

#ifdef WL_MLO
	if (MLO_ENAB(fhr_info->wlc->pub)) {
		// Select MLO FHR
		v32 = (0U
			| BCM_SBF(MAC_AXI_RXDATA_FHR_RF(filter->config.id), _OBJADDR_INDEX)
			| BCM_SBF(MAC_AXI_RXDATA_MLO_FHR_SELECT, _OBJADDR_SELECT)
			| BCM_SBIT(_OBJADDR_WRITEINC)
			| 0U);

		FHR_WR((volatile uint32 *)&hin_regs->objaddr, (uint32)v32);
		v32 = R_REG(NULL, (volatile uint32 *)&hin_regs->objaddr); // ensure WR completes

		// Write-out the entire filter using WR address auto increment and ObjData
		v32 = filter->u32[0]; // wlc_rx_fhr_data_entry_t::config
		FHR_WR((volatile uint32 *)&hin_regs->objdata, (uint32)v32);

		for (i = 0; i < FHR_RX_FILTER_PARAMS_MAX; i++) {
			param = &filter->params[i];
			for (j = 0; j < FHR_RX_FILTERS_PARAM_WORDS; j++) { // 5 Words
				v32 = param->u32[j];
				FHR_WR((volatile uint32 *)&hin_regs->objdata, (uint32)v32);
			} // for params: config, bitmask[0..31, 32..63] pattern[0..31, 32..63]
		} // for param_count
	} // MLO enab
#endif /* WL_MLO */
} // wlc_rx_fhr_indirect_write
#endif /* WL_RX_FHR_IND */

static void
wlc_rx_fhr_filter_mask_add(wlc_rx_fhr_info_t *fhr_info, int32 fid, bool htc)
{
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_info_t *wlc = fhr_info->wlc;

	if (D11REV_LT(wlc->pub->corerev, 141)) {
		if (htc)
			fhr_data->htc_filter_mask |= BCM_BIT(fid);
		else
			fhr_data->non_htc_filter_mask |= BCM_BIT(fid);
	}
} // wlc_rx_fhr_filter_mask_add

// Allocate a new filter
static int
wlc_rx_fhr_filter_new(wlc_rx_fhr_info_t *fhr_info, wlc_rx_fhr_filter_type_t filter_type,
	uint32 filter_polarity, uint32 param_count)
{
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_rx_fhr_data_entry_t *filter;

	ASSERT((param_count > 0) && (param_count < FHR_RX_FILTER_PARAMS_MAX));

	if (fhr_data->fhr_flist == (wlc_rx_fhr_data_filter_t*)NULL) {
		WL_ERROR(("wl%d: %s filter new fail fhr_flist is NULL\n",
			fhr_info->wlc->pub->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (fhr_data->fhr_build != (wlc_rx_fhr_data_filter_t*)NULL) {
		WL_ERROR(("wl%d: %s ovewriting filter<%u>\n",
			fhr_info->wlc->pub->unit, __FUNCTION__,
			fhr_data->fhr_build->filter.config.id));
	} else {
		fhr_data->fhr_build = fhr_data->fhr_flist;
		fhr_data->fhr_flist = fhr_data->fhr_flist->next;
		fhr_data->fhr_build->next = NULL;
	}

	// Prepare the filter context ...
	filter = &fhr_data->fhr_build->filter;

	filter->config.type        = filter_type; // SW only
	filter->config.polarity    = filter_polarity;
	filter->config.param_count = param_count;

	fhr_data->param_count = 0U;

	FHR_DGB_PRINT(("Creating new filter%d\n", filter->config.id));

	return filter->config.id;
} // wlc_rx_fhr_filter_new

// Build a new filter by adding parameters, and finally configure in MAC FHR
static int
wlc_rx_fhr_param_add(wlc_rx_fhr_info_t *fhr_info, uint32 filter_id, uint32 polarity, uint32 offset,
	uint8 *bitmask, uint8 *pattern, uint32 match_sz)
{
	int i, j;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_rx_fhr_filter_param_t *param;
	wlc_rx_fhr_data_entry_t *filter;
	uint32 prefix;

	ASSERT(filter_id < FHR_RX_FILTERS_MAX);
	ASSERT(offset < (1 << 12)); // 11 bit offset in wlc_rx_fhr_data_entry_t
	ASSERT((bitmask != NULL) && (pattern != NULL));
	ASSERT(match_sz <= FHR_RX_FILTERS_PATTERN_BYTES);

	ASSERT(fhr_data->fhr_build != (wlc_rx_fhr_data_filter_t*)NULL);
	ASSERT(fhr_data->param_count <
	           fhr_data->fhr_build->filter.config.param_count);

	// Fetch filter
	filter = &fhr_data->fhr_build->filter;
	ASSERT(filter->config.id == filter_id);

	// Shift the last valid byte to the end so that we can
	// filter small length packet.  i.e. EAPOL-WSC-START
	prefix = FHR_RX_FILTERS_PATTERN_BYTES - match_sz;
	if (offset >= prefix) {
		offset = offset - prefix;
	}
	else {
		prefix = offset;
		offset = 0;
	}

	// Add parameter to the filter
	param = &filter->params[fhr_data->param_count];
	param->config.polarity = polarity;
	param->config.offset   = offset;
	for (i = 0; i < prefix; i++) {
		param->bitmask[i]  = 0x00;
		param->pattern[i]  = 0x00;
	}
	for (j = 0; j < match_sz; i++, j++) {
		param->bitmask[i]  = bitmask[j];
		param->pattern[i]  = pattern[j];
	}
	for (; i < FHR_RX_FILTERS_PATTERN_BYTES; i++) {
		param->bitmask[i]  = 0x00;
		param->pattern[i]  = 0x00;
	}

	fhr_data->param_count++;

	ASSERT(fhr_data->param_count <= filter->config.param_count);

	FHR_DGB_PRINT(("Param added for filter%d\n", filter->config.id));

	return filter_id;
} // wlc_rx_fhr_param_add

// Add the hardwire filter into MAC FHR register file
static int
wlc_rx_fhr_hw_filter_add(wlc_rx_fhr_info_t *fhr_info,
	wlc_rx_fhr_filter_type_t filter_type, uint32 filter_id)
{
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	ASSERT(fhr_info->hin_regs != (hc_hin_regs_t*)NULL);
	ASSERT(filter_id < FHR_RX_FILTERS_MAX);

	switch (filter_type) {
		case FHR_RX_FILTER_PKTFETCH:
			setbit(&fhr_data->fhr_pktfetch_bmp, filter_id); break;
		case FHR_RX_FILTER_L2FILTER:
			setbit(&fhr_data->fhr_l2filter_bmp, filter_id); break;
		default: ASSERT(0); break;
	}

	// Enable the HW filter
	setbit(&fhr_data->rxfilteren, filter_id);

	FHR_WR(&fhr_info->hin_regs->rxfilteren, fhr_data->rxfilteren);
#if defined(WL_MLO)
	if (MLO_ENAB(fhr_info->wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(fhr_info->wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxfilteren, fhr_data->rxfilteren);
		wlc_rx_fhr_addr_restore(fhr_info->wlc);
	}
#endif /* WL_MLO */

	wlc_rx_fhr_filter_mask_add(fhr_info, filter_id, FALSE);

	FHR_DGB_PRINT(("Add and enable  HW filter%d\n", filter_id));

	return filter_id;
} // wlc_rx_fhr_hw_filter_add

// Add the built filter into MAC FHR register file
static int
wlc_rx_fhr_filter_add(wlc_rx_fhr_info_t *fhr_info, uint32 filter_id)
{
	wlc_rx_fhr_data_entry_t *filter;
	wlc_rx_fhr_filter_type_t filter_type;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	ASSERT(filter_id < FHR_RX_FILTERS_MAX);
	ASSERT(fhr_data->fhr_build != (wlc_rx_fhr_data_filter_t*)NULL);

	// Setup locals
	filter = &fhr_data->fhr_build->filter;
	ASSERT(filter->config.id == filter_id);
	ASSERT(filter->config.param_count == fhr_data->param_count);

	filter_type = filter->config.type; // SW only
	switch (filter_type) {
		case FHR_RX_FILTER_PKTFETCH:
			setbit(&fhr_data->fhr_pktfetch_bmp, filter_id); break;
		case FHR_RX_FILTER_L2FILTER:
			setbit(&fhr_data->fhr_l2filter_bmp, filter_id); break;
		case FHR_RX_FILTER_LLC_SNAP_DA:
			setbit(&fhr_data->llc_snap_da_filter_bmp, filter_id); break;
		default: ASSERT(0); break;
	}

	filter->config.type = 0U; // SW use only

	// This count indicates the number of patterns to match.
	// A value of 0 indicates one pattern to match and so on.
	// This Param Count cannot be greater than the value that is supported by a FHR.
	filter->config.param_count -= 1;

#ifdef WL_RX_FHR_IND
	wlc_rx_fhr_indirect_write(fhr_info, filter);
#else  /* ! WL_RX_FHR_IND */
	{
		uintptr fhr_addr;

		wlc_rx_fhr_base_config(fhr_info->wlc);
		// Copy the filter to the FHR Reg File using 32bit AXI access
		fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
			fhr_data->mac_fhr_base, filter_id);
		FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
		wlc_rx_fhr_addr_restore(fhr_info->wlc);

#ifdef WL_MLO
		if (MLO_ENAB(fhr_info->wlc->pub)) {
			wlc_rx_fhr_mlo_base_config(fhr_info->wlc);
			// Copy the filter to the MLO FHR Reg File using 32bit AXI access
			fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
				fhr_data->mac_mlo_fhr_base, filter_id);
			FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
			wlc_rx_fhr_addr_restore(fhr_info->wlc);
		}
#endif /* WL_MLO */
	}
#endif /* ! WL_RX_FHR_IND */

	// Enable the filter
	setbit(&fhr_data->rxfilteren, filter_id);

	FHR_WR(&fhr_info->hin_regs->rxfilteren, fhr_data->rxfilteren);
#if defined(WL_MLO)
	if (MLO_ENAB(fhr_info->wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(fhr_info->wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxfilteren, (uint32)fhr_data->rxfilteren);
		wlc_rx_fhr_addr_restore(fhr_info->wlc);
	}
#endif /* WL_MLO */

	filter->config.type = filter_type; // SW only

	fhr_data->param_count = 0U;
	fhr_data->fhr_build = (wlc_rx_fhr_data_filter_t*)NULL;

	FHR_DGB_PRINT(("Add and enable SW filter%d\n", filter_id));

	return filter_id;
} // wlc_rx_fhr_filter_add

// Delete a previously configured FHR filter
int
wlc_rx_fhr_filter_del(wlc_info_t *wlc, uint32 filter_id)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_rx_fhr_data_filter_t *fhr_filter;
	wlc_rx_fhr_data_entry_t *filter;
	wlc_rx_fhr_filter_type_t filter_type;

	ASSERT(filter_id < FHR_RX_FILTERS_MAX);

	// Setup locals
	fhr_filter = &fhr_data->fhr[filter_id];
	filter = &fhr_filter->filter;
	ASSERT(filter->config.id == filter_id);

	if (filter->config.type == FHR_RX_FILTER_FILTER_DISABLED) {
		WL_ERROR(("wl%d: Filter%d disabled\n", wlc->pub->unit, filter_id));
		return 0;
	}

	ASSERT(isset(&fhr_data->rxfilteren, filter_id));
	ASSERT(fhr_info->hin_regs != (hc_hin_regs_t*)NULL);

	filter_type = filter->config.type; // SW only
	switch (filter_type) {
		case FHR_RX_FILTER_PKTFETCH:
			clrbit(&fhr_data->fhr_pktfetch_bmp, filter_id); break;
		case FHR_RX_FILTER_L2FILTER:
			clrbit(&fhr_data->fhr_l2filter_bmp, filter_id); break;
		case FHR_RX_FILTER_LLC_SNAP_DA:
			clrbit(&fhr_data->llc_snap_da_filter_bmp, filter_id); break;
		default: ASSERT(0); break;
	}

	filter->config.type = 0;
	filter->config.polarity = 0;
	filter->config.param_count = 0;
	bzero(filter->params, FHR_RX_FILTRS_ENTRY_PARAMS_BYTES);

	// Disable the filter
	clrbit(&fhr_data->rxfilteren, filter_id);
	FHR_WR(&fhr_info->hin_regs->rxfilteren, fhr_data->rxfilteren);
#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxfilteren, fhr_data->rxfilteren);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

#ifdef WL_RX_FHR_IND
	wlc_rx_fhr_indirect_write(fhr_info, filter);
#else  /* ! WL_RX_FHR_IND */
	{
		uintptr fhr_addr;

		wlc_rx_fhr_base_config(wlc);
		// Copy the filter to the FHR Reg File using 32bit AXI access
		fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
		                              fhr_data->mac_fhr_base, filter_id);

		FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
		wlc_rx_fhr_addr_restore(wlc);

#ifdef WL_MLO
		if (MLO_ENAB(fhr_info->wlc->pub)) {
			wlc_rx_fhr_mlo_base_config(wlc);
			// Copy the filter to the MLO FHR Reg File using 32bit AXI access
			fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
				fhr_data->mac_mlo_fhr_base, filter_id);
			FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
			wlc_rx_fhr_addr_restore(wlc);
		}
#endif /* WL_MLO */
	}
#endif /* ! WL_RX_FHR_IND */

	filter->config.type = FHR_RX_FILTER_FILTER_DISABLED;

	if (fhr_data->fhr_flist == (wlc_rx_fhr_data_filter_t*)NULL) {
		fhr_data->fhr_flist = fhr_filter;
	} else {
		fhr_filter->next = fhr_data->fhr_flist;
		fhr_data->fhr_flist = fhr_filter;
	}

	return filter_id;

} // wlc_rx_fhr_filter_del

// Delete the hardwire filter into MAC FHR register file
int
wlc_rx_fhr_hw_filter_del(wlc_info_t *wlc, uint32 _filter_type, uint32 filter_id)
{
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_rx_fhr_filter_type_t filter_type =
		(wlc_rx_fhr_filter_type_t)_filter_type;

	ASSERT(filter_id < FHR_RX_FILTERS_MAX);
	ASSERT(isset(&fhr_data->rxfilteren, filter_id));

	switch (filter_type) {
		case FHR_RX_FILTER_PKTFETCH:
			clrbit(&fhr_data->fhr_pktfetch_bmp, filter_id); break;
		case FHR_RX_FILTER_L2FILTER:
			clrbit(&fhr_data->fhr_l2filter_bmp, filter_id); break;
		default: ASSERT(0); break;
	}

	// Disable the filter
	clrbit(&fhr_data->rxfilteren, filter_id);
	FHR_WR(&fhr_info->hin_regs->rxfilteren, fhr_data->rxfilteren);

#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxfilteren, (uint32)fhr_data->rxfilteren);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

	return filter_id;
} // wlc_rx_fhr_hw_filter_del

static void
wlc_rx_fhr_hw_filter_init(wlc_info_t *wlc)
{
	int32 fid;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	/* EAPOL_FETCH */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_PKTFETCH,
		FHR_RX_HW_FILTER_EAPOL);
	fhr_data->dot1x_filter |= BCM_BIT(fid);

#ifdef MULTIAP
	/* EAPOL_FETCH if it is VLAN TAGGED */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_PKTFETCH,
		FHR_RX_HW_FILTER_VLAN_EAPOL);
	fhr_data->dot1x_filter |= BCM_BIT(fid);
#endif /* MULTIAP */

	/* NON IP packet */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_NON_IPV4_6);
	fhr_data->non_ip_filter |= BCM_BIT(fid);

	/* Multicast */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_MULTICAST);
	fhr_data->bcmc_filter |= BCM_BIT(fid);

	/* RevLT 141 Hardwired Dynamic frameburst filters have issue */
	if (D11REV_GE(wlc->pub->corerev, 141)) { // 6718
		/* Dynamic frameburst filters */
		/* UDPv6 Packet */
		fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
			FHR_RX_HW_FILTER_IPV6_UDP_VW);
		fhr_data->udpv6_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		/* UDPv4 Packet */
		fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
			FHR_RX_HW_FILTER_IPV4_UDP_VW);
		fhr_data->udpv4_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);
	}

	/* TCPv6 Packet */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_IPV6_TCP);
	fhr_data->tcp_filter |= BCM_BIT(fid);
	fhr_data->chainable_filters |= BCM_BIT(fid);

	/* TCPv4 Packet */
	fid = wlc_rx_fhr_hw_filter_add(fhr_info, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_IPV4_TCP);
	fhr_data->tcp_filter |= BCM_BIT(fid);
	fhr_data->chainable_filters |= BCM_BIT(fid);
} /* wlc_rx_fhr_hw_filter_init */

static void
wlc_rx_fhr_hw_filter_deinit(wlc_info_t *wlc)
{
	/* EAPOL_FETCH */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_PKTFETCH,
		FHR_RX_HW_FILTER_EAPOL);

#ifdef MULTIAP
	/* EAPOL_FETCH if it is VLAN TAGGED */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_PKTFETCH,
		FHR_RX_HW_FILTER_VLAN_EAPOL);
#endif /* MULTIAP */

	/* NON IP packet */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_NON_IPV4_6);

	/* Multicast */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_MULTICAST);

	/* RevLT 141 Hardwired Dynamic frameburst filters have issue */
	if (D11REV_GE(wlc->pub->corerev, 141)) { // 6718
		/* Dynamic frameburst filters */
		/* UDPv6 Packet */
		wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
			FHR_RX_HW_FILTER_IPV6_UDP_VW);

		/* UDPv4 Packet */
		wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
			FHR_RX_HW_FILTER_IPV4_UDP_VW);
	}

	/* TCPv6 Packet */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_IPV6_TCP);

	/* TCPv4 Packet */
	wlc_rx_fhr_hw_filter_del(wlc, FHR_RX_FILTER_L2FILTER,
		FHR_RX_HW_FILTER_IPV4_TCP);

} /* wlc_rx_fhr_hw_filter_deinit */

static void
wlc_rx_fhr_base_config(wlc_info_t *wlc)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	uint32 d11_slave_pa;
	uintptr fhr_base;

	ASSERT(si_coreid(wlc_hw->sih) == D11_CORE_ID);
	d11_slave_pa = si_addrspace(wlc_hw->sih, CORE_SLAVE_PORT_1, CORE_BASE_ADDR_0);

	/* Move to start of FHR table */
	fhr_info->d11_fhr_base_pa = d11_slave_pa + MAC_AXI_FHRBASE_OFFSET;
	fhr_info->hin_regs = (volatile hc_hin_regs_t *)wlc->regs;

#ifndef DONGLEBUILD
	if (BUSTYPE(wlc_hw->sih->bustype) == PCI_BUS) {
		/* Config to FHR registers */
		fhr_base = (uintptr)pcie_bar_window_switch(wlc->osh, PCIE_BAR(0),
			PCIE_BAR_WINDOW(4), fhr_info->d11_fhr_base_pa,
			PCIE_BAR_ATTR_NONE, &fhr_info->saved);
	} else {
		ASSERT(BUSTYPE(wlc_hw->sih->bustype) == SI_BUS);

		/* Only SoC chips */
		if (fhr_info->fhr_data.mac_fhr_base == 0) {
			/* Map 2MB for FHR access */
			fhr_base = (uintptr)REG_MAP(fhr_info->d11_fhr_base_pa,
				MAC_RX_FHR_REGION_SIZE_1MB);
		} else {
			fhr_base = fhr_info->fhr_data.mac_fhr_base;
		}
	}
#else /* DONGLEBUILD */
	fhr_base = (uintptr)fhr_info->d11_fhr_base_pa;
#endif /* DONGLEBUILD */
	ASSERT(fhr_base != (uintptr)NULL);

	fhr_info->fhr_data.mac_fhr_base = fhr_base;
	fhr_info->fhr_data.mac_fhr_stats = fhr_base + MAC_AXI_FHRSTATS_OFFSET_FROM_BASE;

	FHR_DGB_PRINT(("wl%d hin_regs %p\n", wlc->pub->unit, fhr_info->hin_regs));
	FHR_DGB_PRINT(("wl%d fhr_base %p fhr_stats %p\n", wlc->pub->unit,
		(void *)fhr_info->fhr_data.mac_fhr_base,
		(void *)fhr_info->fhr_data.mac_fhr_stats));
} // wlc_rx_fhr_base_config

#ifdef WL_MLO
#if defined(BCMDBG)
static void
wlc_rx_fhr_mlo_base_config(wlc_info_t *wlc)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	uint32 d11_slave_pa;
	uintptr fhr_mlo_base = 0;

	ASSERT(si_coreid(wlc_hw->sih) == D11_CORE_ID);
	d11_slave_pa = si_addrspace(wlc_hw->sih, CORE_SLAVE_PORT_1, CORE_BASE_ADDR_0);
	fhr_info->mlo_d11_fhr_base_pa = d11_slave_pa + MAC_AXI_MLO_FHRBASE_OFFSET;

	/* Additional MAC register location for MLO */
#ifndef DONGLEBUILD
	if (BUSTYPE(wlc_hw->sih->bustype) == PCI_BUS) {
		fhr_mlo_base = (uintptr)pcie_bar_window_switch(wlc->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW(4), fhr_info->mlo_d11_fhr_base_pa,
			PCIE_BAR_ATTR_NONE, &fhr_info->saved);
	} else {
		ASSERT(BUSTYPE(wlc_hw->sih->bustype) == SI_BUS);

		/* Only SoC chips */
		if (fhr_info->fhr_data.mac_mlo_fhr_base == 0) {
			fhr_mlo_base = (uintptr)REG_MAP(fhr_info->mlo_d11_fhr_base_pa,
				MAC_RX_FHR_REGION_SIZE_1MB);
		} else {
			fhr_mlo_base = fhr_info->fhr_data.mac_mlo_fhr_base;
		}
	}
#else /* DONGLEBUILD */
	fhr_mlo_base = (uintptr)fhr_info->d11_fhr_base_pa;
#endif /* DONGLEBUILD */
	ASSERT(fhr_mlo_base != (uintptr)NULL);

	fhr_info->fhr_data.mac_mlo_fhr_base = fhr_mlo_base;
	fhr_info->fhr_data.mac_mlo_fhr_stats = fhr_mlo_base +
		MAC_AXI_MLO_FHRSTATS_OFFSET_FROM_BASE;

	FHR_DGB_PRINT(("wl%d mlo_fhr_base %p mlo_fhr_stats %p\n", wlc->pub->unit,
		(void *)fhr_info->fhr_data.mac_mlo_fhr_base,
		(void *)fhr_info->fhr_data.mac_mlo_fhr_stats));
} // wlc_rx_fhr_mlo_base_config
#endif

static void
wlc_rx_fhr_hin_mloregs_config(wlc_info_t *wlc)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;

	/* Additional MAC register location for MLO */
#ifndef DONGLEBUILD
	if (BUSTYPE(wlc_hw->sih->bustype) == PCI_BUS) {
		fhr_info->hin_mloregs = pcie_bar_window_switch(wlc->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW(4),
			pcie_bar_get_core_pa(wlc_hw->sih,
				D11_CORE_ID, 0, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_1, 0),
			PCIE_BAR_ATTR_NONE, &fhr_info->saved);
	} else {
		ASSERT(BUSTYPE(wlc_hw->sih->bustype) == SI_BUS);

		/* Only SoC chips */
		fhr_info->hin_mloregs =
			(volatile hc_mlo_hin_regs_t *)((uintptr)wlc_hw->regs +
			MAC_HC_HIN_OFFSET);
	}
#else /* DONGLEBUILD */
	fhr_info->hin_mloregs = (volatile hc_mlo_hin_regs_t *)((uintptr)
		si_addrspace(wlc_hw->sih, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_1));
#endif /* DONGLEBUILD */

	FHR_DGB_PRINT(("wl%d mlo_hin_regs %p\n", wlc->pub->unit, fhr_info->hin_mloregs));
} // wlc_rx_fhr_hin_mloregs_config
#endif /* WL_MLO */

static void
wlc_rx_fhr_addr_restore(wlc_info_t *wlc)
{
#if !defined(DONGLEBUILD)
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;

	if (BUSTYPE(wlc->hw->sih->bustype) == PCI_BUS) {
		pcie_bar_window_restore(wlc->osh, &fhr_info->saved);
	}
#endif /* !DONGLEBUILD */
} // wlc_rx_fhr_addr_restore

static void
wlc_rx_fhr_reinit(wlc_rx_fhr_info_t *fhr_info)
{
	wlc_rx_fhr_data_entry_t *filter;
	wlc_rx_fhr_hw_filter_type_t filter_type;
	wlc_info_t *wlc = fhr_info->wlc;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	uint32 v32, core_idx;
	int id;

	core_idx = si_coreidx(wlc->hw->sih);
	si_setcore(wlc->hw->sih, D11_CORE_ID, 0);

	wlc_rx_fhr_base_config(wlc);

	v32 = BCM_SBIT(_RXHWACTRL_GLOBALFILTEREN) |
		BCM_SBIT(_RXHWACTRL_CLRALLFILTERSTAT);
	v32 |= BCM_SBIT(_RXHWACTRL_PKTCOMPEN);

	FHR_WR(&fhr_info->hin_regs->rxhwactrl, v32);
	wlc_rx_fhr_addr_restore(wlc);
#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxhwactrl, v32);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

	for (id = 0; id < RX_FHR_FILTERS_SW; id++) {
		filter = &fhr_data->fhr[id].filter;
		if (filter->config.type != FHR_RX_FILTER_FILTER_DISABLED) {
			filter_type = filter->config.type; // SW only
			filter->config.type = 0U; // SW use only

#ifdef WL_RX_FHR_IND
			wlc_rx_fhr_indirect_write(fhr_info, filter);
#else  /* ! WL_RX_FHR_IND */
			{
				uintptr fhr_addr;

				wlc_rx_fhr_base_config(wlc);
				// Copy the filter to the FHR Reg File using 32bit AXI access
				fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
					fhr_data->mac_fhr_base, filter->config.id);

				FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
				wlc_rx_fhr_addr_restore(wlc);

#ifdef WL_MLO
				if (MLO_ENAB(fhr_info->wlc->pub)) {
					wlc_rx_fhr_mlo_base_config(wlc);
					// Copy the filter to the MLO FHR using 32bit AXI access
					fhr_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_entry_t,
						fhr_data->mac_mlo_fhr_base, filter->config.id);
					FHR_WR_MEM(wlc_rx_fhr_data_entry_t, fhr_addr, filter);
					wlc_rx_fhr_addr_restore(wlc);
				}
#endif /* WL_MLO */
			}
#endif /* ! WL_RX_FHR_IND */

			filter->config.type = filter_type; // SW only
		}
	}

	FHR_WR(&fhr_info->hin_regs->rxfilteren, fhr_data->rxfilteren);
#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxfilteren, fhr_data->rxfilteren);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

	si_setcoreidx(wlc->hw->sih, core_idx);
} // wlc_rx_fhr_reinit

// Init exist known filter
static void
wlc_rx_fhr_filter_init(wlc_info_t *wlc)
{
	int32 fid;
	uint32 offset, htc_offset = 0;
	uint64 bitmask, pattern;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;

	/* HW will take care ETHER_TYPE_1_OFFSET by itself. */
	/* Add Hardwired Filters */
	wlc_rx_fhr_hw_filter_init(wlc);

	/* Packet filter to catch invalid AMSDU transmission from 4360 sta side
	 * HW filter doesn't have this one so use SW
	 */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_LLC_SNAP_DA, 0, 1);
	if (fid >= 0) {
		offset = HW_HDR_CONV_PAD;
		bitmask = 0x0000ffffffffffff;
		pattern = HTON64(0xAAAA030000000000);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 6);
		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->ls_oui_zero |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, FALSE);
	}

	// Done, it is enough after rev141 6718
	if (D11REV_GE(wlc->hw->corerev, 141)) {
		return;
	}

	/* RevLT 141 Hardwired Dynamic frameburst filters have issue, use SW */
	/* UDPv6 Packet non-htc */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 4);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IPV6);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV6_NEXT_HDR_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_UDP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 1);

		/* source port */
		offset += (IPV6_SRC_IP_OFFSET - IPV6_NEXT_HDR_OFFSET +
			IPV6_ADDR_LEN * 2);
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_SRC_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		/* destination port */
		offset += UDP_DEST_PORT_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_DST_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->udpv6_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, FALSE);
	}

	/* UDPv4 Packet non-htc */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 4);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IP);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV4_PROT_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_UDP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 1);

		/* source port */
		offset += (IPV4_MIN_HEADER_LEN - IPV4_PROT_OFFSET);
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_SRC_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		/* destination port */
		offset += UDP_DEST_PORT_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_DST_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
			(uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->udpv4_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, FALSE);
	}

	// Fall through to add htc sw war for rev135
	htc_offset = HTC_HW_PAD;

	/* EAPOL_FETCH */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_PKTFETCH, 0, 1);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_802_1X);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);
		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->dot1x_filter |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

#ifdef MULTIAP
	/* EAPOL_FETCH if it is VLAN TAGGED */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_PKTFETCH, 0, 2);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_8021Q);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset += VLAN_TAG_LEN;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_802_1X);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->dot1x_filter |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}
#endif /* MULTIAP */

	/* Set a filter for NON IP packet
	 *
	 * HW should set match the filter if incoming packet is not IPV4 and not IPV6
	 * Set the polarity fields of the params
	 */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 2);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IP);
		wlc_rx_fhr_param_add(fhr_info, fid, 1, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IPV6);
		wlc_rx_fhr_param_add(fhr_info, fid, 1, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->non_ip_filter |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

	/*
	 * For revLT 141, it use HW BCMC filter for non-htc case and SW BCMC filter for htc case.
	 * After rev 141, BCMC filter is using HW filter.
	 */
	if (D11REV_LT(wlc->pub->corerev, 141)) {
		/* Multicast Filter : addr[0] & 1 == 1 */
		fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 1);
		if (fid >= 0) {
			offset = HW_HDR_CONV_PAD + htc_offset;	/* 1st byte in DA */
			bitmask = 0x1;
			pattern = 0x1;	/* Check for 0x1 */
			wlc_rx_fhr_param_add(fhr_info, fid, 0, offset, (uint8 *)&bitmask,
				(uint8 *)&pattern, 1);
			wlc_rx_fhr_filter_add(fhr_info, fid);
			fhr_data->bcmc_filter |= BCM_BIT(fid);

			wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
		}
	}

	/* Packet filter to catch invalid AMSDU transmission from 4360 sta side */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_LLC_SNAP_DA, 0, 1);
	if (fid >= 0) {
		offset = HW_HDR_CONV_PAD + htc_offset;
		bitmask = 0x0000ffffffffffff;
		pattern = HTON64(0xAAAA030000000000);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 6);
		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->ls_oui_zero |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

	/* Dynamic frameburst filters */
	/* UDPv6 Packet */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 4);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IPV6);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV6_NEXT_HDR_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_UDP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 1);

		/* source port */
		offset += (IPV6_SRC_IP_OFFSET - IPV6_NEXT_HDR_OFFSET + IPV6_ADDR_LEN * 2);
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_SRC_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		/* destination port */
		offset += UDP_DEST_PORT_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_DST_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->udpv6_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

	/* UDPv4 Packet */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 4);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IP);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV4_PROT_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_UDP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 1);

		/* source port */
		offset += (IPV4_MIN_HEADER_LEN - IPV4_PROT_OFFSET);
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_SRC_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		/* destination port */
		offset += UDP_DEST_PORT_OFFSET;
		bitmask = 0xffff;
		pattern = HTON16(VW_UDP_DST_PORT);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->udpv4_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

	/* TCPv6 Packet */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 2);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IPV6);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV6_NEXT_HDR_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_TCP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 1);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->tcp_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}

	/* TCPv4 Packet */
	fid = wlc_rx_fhr_filter_new(fhr_info, FHR_RX_FILTER_L2FILTER, 0, 2);
	if (fid >= 0) {
		offset = ETHER_TYPE_2_OFFSET + htc_offset;
		bitmask = 0xffff;
		pattern = HTON16(ETHER_TYPE_IP);
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 2);

		offset += (ETHER_TYPE_LEN + IPV4_PROT_OFFSET);
		bitmask = 0xff;
		pattern = IP_PROT_TCP;
		wlc_rx_fhr_param_add(fhr_info, fid, 0, offset,
			(uint8 *)&bitmask, (uint8 *)&pattern, 1);

		wlc_rx_fhr_filter_add(fhr_info, fid);
		fhr_data->tcp_filter |= BCM_BIT(fid);
		fhr_data->chainable_filters |= BCM_BIT(fid);

		wlc_rx_fhr_filter_mask_add(fhr_info, fid, TRUE);
	}
} // wlc_rx_fhr_filter_init

#if defined(BCMDBG)
/*
 * ---------------------------------
 * Section: FHR Block dump functions
 * ---------------------------------
 */
static const char * _wlc_fhr_hw_filter_name[RX_FHR_FILTERS_HW] = {
	"MULTICAST", "EAPOL", "VLAN_EAPOL", "ARP",
	"IPV4_TCP", "IPV4_CAPWAP", "IPV4_ICMP", "IPV4_DHCP",
	"IPV4_UDP_VW", "IPV6_TCP", "IPV6_UDP_VW", "NON_IPV4_6"
};

// FHR match statistics management

// Get the hit statistics for a filter
static uint32
wlc_rx_fhr_hits_get(wlc_rx_fhr_info_t *fhr_info, uint32 filter_id, bool is_mlo)
{
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	wlc_info_t *wlc = fhr_info->wlc;
	uint32 filter_hits;
	uintptr fhr_stats_addr;
	uintptr mac_fhr_stats;
	pcie_bar_window_saved_t saved UNUSED_VAR = { 0 };

	BCM_REFERENCE(wlc);
	ASSERT(filter_id < FHR_RX_FILTERS_MAX);

#ifndef DONGLEBUILD
	if (BUSTYPE(wlc->hw->sih->bustype) == PCI_BUS) {
		/* Config to FHR stats region */
#ifdef WL_MLO
		if (is_mlo) {
			mac_fhr_stats = (uintptr)pcie_bar_window_switch(wlc->osh,
				PCIE_BAR(0), PCIE_BAR_WINDOW(4),
				fhr_info->mlo_d11_fhr_base_pa +
				MAC_AXI_MLO_FHRSTATS_OFFSET_FROM_BASE, PCIE_BAR_ATTR_NONE, &saved);
		} else
#endif /* WL_MLO */
		{
			mac_fhr_stats = (uintptr)pcie_bar_window_switch(wlc->osh,
				PCIE_BAR(0), PCIE_BAR_WINDOW(4),
				fhr_info->d11_fhr_base_pa + MAC_AXI_FHRSTATS_OFFSET_FROM_BASE,
				PCIE_BAR_ATTR_NONE, &saved);
		}
	} else {
		ASSERT(BUSTYPE(wlc->hw->sih->bustype) == SI_BUS);
		ASSERT(fhr_data->mac_fhr_stats != 0U);
#ifdef WL_MLO
		if (is_mlo) {
			ASSERT(MLO_ENAB(wlc->pub));
			mac_fhr_stats = fhr_data->mac_mlo_fhr_stats;
		} else
#endif /* WL_MLO */
		{
			mac_fhr_stats = fhr_data->mac_fhr_stats;
		}
	}
#else /* DONGLEBUILD */
	ASSERT(fhr_data->mac_fhr_stats != 0U);
#ifdef WL_MLO
	if (is_mlo) {
		ASSERT(MLO_ENAB(wlc->pub));
		mac_fhr_stats = fhr_data->mac_mlo_fhr_stats;
	} else
#endif /* WL_MLO */
	{
		mac_fhr_stats = fhr_data->mac_fhr_stats;
	}
#endif /* DONGLEBUILD */

	fhr_stats_addr = FHR_TABLE_ADDR(wlc_rx_fhr_data_stats_entry_t, mac_fhr_stats, filter_id);

	FHR_RD_MEM(wlc_rx_fhr_data_stats_entry_t, fhr_stats_addr, &filter_hits);

#ifndef DONGLEBUILD
	if (BUSTYPE(wlc->hw->sih->bustype) == PCI_BUS) {
		pcie_bar_window_restore(wlc->osh, &saved);
	}
#endif /* !DONGLEBUILD */

	return filter_hits;
} // wlc_rx_fhr_hits_get

// fhr_data dump hard-wire filter
static void
wlc_rx_fhr_hw_filter_dump(wlc_rx_fhr_info_t *fhr_info, uint32 filter_id, struct bcmstrbuf *b)
{
	int filter_name_idx;

	ASSERT(filter_id >= RX_FHR_FILTERS_HW_BIT_POSITION);

	filter_name_idx = filter_id - RX_FHR_FILTERS_HW_BIT_POSITION;
	ASSERT(filter_name_idx < RX_FHR_FILTERS_HW);

	// Hardwired filter info
	bcm_bprintf(b, "+ Filter<%u> Hardwired %s\n", filter_id,
		_wlc_fhr_hw_filter_name[filter_name_idx]);

} // wlc_rx_fhr_hw_filter_dump

// Dump a FHR filter
static void
wlc_rx_fhr_filter_dump(wlc_rx_fhr_info_t *fhr_info, wlc_rx_fhr_data_entry_t *filter,
	struct bcmstrbuf *b)
{
	int id, byte;
	wlc_rx_fhr_filter_param_t *param;

	// Filter config
	bcm_bprintf(b, "+ Filter<%u> polarity<%u> params<%u>\n",
		filter->config.id, filter->config.polarity, filter->config.param_count+1);

	for (id = 0; id <= filter->config.param_count; id++) {
		param = &filter->params[id];
		// Param config
		bcm_bprintf(b, "+    Param<%u> polarity<%u> offset<%u>: bitmask[",
			id, param->config.polarity, param->config.offset);
		for (byte = 0; byte < FHR_RX_FILTERS_PATTERN_BYTES; byte++)
			bcm_bprintf(b, "%02X", param->bitmask[byte]); // param bitmask bytes
		bcm_bprintf(b, "] pattern[");
		for (byte = 0; byte < FHR_RX_FILTERS_PATTERN_BYTES; byte++)
			bcm_bprintf(b, "%02X", param->pattern[byte]); // param pattern bytes
		bcm_bprintf(b, "]\n");
	}

	bcm_bprintf(b, "+    Filter_hits<%u>\n",
		wlc_rx_fhr_hits_get(fhr_info, filter->config.id, FALSE));
#ifdef WL_MLO
	if (MLO_ENAB(fhr_info->wlc->pub)) {
		bcm_bprintf(b, "+    Filter_hits<%u> (MLO)\n",
			wlc_rx_fhr_hits_get(fhr_info, filter->config.id, TRUE));
	}
#endif /* WL_MLO */

} // wlc_rx_fhr_filter_dump

int
wlc_rx_fhr_dump(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = (wlc_info_t *)ctx;
	wlc_rx_fhr_info_t *fhr_info = wlc->fhr;
	wlc_rx_fhr_data_t *fhr_data = &fhr_info->fhr_data;
	uint orig_core_idx, saved_intr_val;
	wlc_rx_fhr_data_entry_t *filter;
	uint filter_id;
	int id;

	/* Switch to d11 and save the coreidx */
	si_switch_core(wlc->hw->sih, D11_CORE_ID, &orig_core_idx, &saved_intr_val);

	if (!fhr_data->rxfilteren) {
		bcm_bprintf(b, "FHR filters not configured for wl%d\n", wlc->pub->unit);
		goto done;
	}

	wlc_rx_fhr_base_config(wlc);
	bcm_bprintf(b, "FHR mac_fhr_base<0x%08x> mac_fhr_stats<0x%08x>\n",
		fhr_data->mac_fhr_base, fhr_data->mac_fhr_stats);
	wlc_rx_fhr_addr_restore(wlc);

#ifdef WL_MLO
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_mlo_base_config(wlc);
		bcm_bprintf(b, "FHR mac_mlo_fhr_base<0x%08x> mac_mlo_fhr_stats<0x%08x>\n",
			fhr_data->mac_mlo_fhr_base, fhr_data->mac_mlo_fhr_stats);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

	bcm_bprintf(b, "FHR rxfilteren<0x%08x> pktfetch_bmp<0x%08x> l2filter_bmp<0x%08x> "
		"llc_snap_da_filter_bmp<0x%08x>\n", fhr_data->rxfilteren,
		fhr_data->fhr_pktfetch_bmp, fhr_data->fhr_l2filter_bmp,
		fhr_data->llc_snap_da_filter_bmp);
	bcm_bprintf(b, "FHR non_htc_filter_mask<0x%08x> htc_filter_mask<0x%08x>\n",
		fhr_data->non_htc_filter_mask, fhr_data->htc_filter_mask);

	if (fhr_data->fhr_build != (wlc_rx_fhr_data_filter_t*)NULL) {
		bcm_bprintf(b, "+ fhr_build id<%u> param_count<%u>\n",
			fhr_data->fhr_build->filter.config.id, fhr_data->param_count);
		wlc_rx_fhr_filter_dump(fhr_info, &fhr_data->fhr_build->filter, b);
	}

	for (id = 0; id < RX_FHR_FILTERS_SW; id++) {
		filter = &fhr_data->fhr[id].filter;
		if (filter->config.type != FHR_RX_FILTER_FILTER_DISABLED)
			wlc_rx_fhr_filter_dump(fhr_info, filter, b);
	}

	/* Hardwired Filters */
	for (id = 0; id < RX_FHR_FILTERS_HW; id++) {
		filter_id = id + RX_FHR_FILTERS_HW_BIT_POSITION;
		if (isset(&fhr_data->rxfilteren, filter_id))
			wlc_rx_fhr_hw_filter_dump(fhr_info, filter_id, b);
	}

	bcm_bprintf(b, "+ FHR stats ins<%u> del<%u> err<%u>\n",
		fhr_data->fhr_ins_cnt, fhr_data->fhr_del_cnt, fhr_data->fhr_err_cnt);

done:
	/* Restore original core */
	si_restore_core(wlc->hw->sih, orig_core_idx, saved_intr_val);

	return BCME_OK;
} // wlc_rx_fhr_dump
#endif

// Initialize FHR
static void
wlc_rx_fhr_init(wlc_rx_fhr_info_t *fhr_info)
{
	wlc_info_t *wlc = fhr_info->wlc;
	uint32 core_idx;
	uint32 v32;

	core_idx = si_coreidx(wlc->hw->sih);
	si_setcore(wlc->hw->sih, D11_CORE_ID, 0);

	wlc_rx_fhr_base_config(wlc);

	v32 = BCM_SBIT(_RXHWACTRL_GLOBALFILTEREN) |
		BCM_SBIT(_RXHWACTRL_CLRALLFILTERSTAT);
	v32 |= BCM_SBIT(_RXHWACTRL_PKTCOMPEN);

	FHR_WR(&fhr_info->hin_regs->rxhwactrl, v32);
	wlc_rx_fhr_addr_restore(wlc);
#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxhwactrl, v32);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */

	wlc_rx_fhr_filter_init(wlc);
	fhr_info->initialized = TRUE;

	si_setcoreidx(wlc->hw->sih, core_idx);

} // wlc_rx_fhr_init

// Deinitialize FHR
static void // Deinit FHR
wlc_rx_fhr_deinit(wlc_rx_fhr_info_t *fhr_info)
{
	wlc_rx_fhr_data_t *fhr_data;
	wlc_info_t *wlc = fhr_info->wlc;
	uint32 core_idx;
	int id;

	ASSERT(fhr_info);
	ASSERT(fhr_info->hin_regs != (hc_hin_regs_t*)NULL);

	fhr_data = &fhr_info->fhr_data;

	core_idx = si_coreidx(wlc->hw->sih);
	si_setcore(wlc->hw->sih, D11_CORE_ID, 0);

	wlc_rx_fhr_hw_filter_deinit(wlc);

	for (id = 0; id < RX_FHR_FILTERS_SW; id++) {
		wlc_rx_fhr_filter_del(wlc, id);
	}

	// Place all FHR filters into the free list
	for (id = 0; id < RX_FHR_FILTERS_SW; id++) {
		fhr_data->fhr[id].next = &fhr_data->fhr[id + 1];
		fhr_data->fhr[id].filter.config.id = id;
		fhr_data->fhr[id].filter.config.type = FHR_RX_FILTER_FILTER_DISABLED;
	}
	fhr_data->fhr[id - 1].next = (wlc_rx_fhr_data_filter_t*)NULL;
	fhr_data->fhr_flist = &fhr_data->fhr[0];

	FHR_WR(&fhr_info->hin_regs->rxhwactrl, 0);
#ifdef WL_MLO
	if (MLO_ENAB(wlc->pub)) {
		wlc_rx_fhr_hin_mloregs_config(wlc);
		FHR_WR(&fhr_info->hin_mloregs->rxhwactrl, 0);
		wlc_rx_fhr_addr_restore(wlc);
	}
#endif /* WL_MLO */
	fhr_info->initialized = FALSE;

	si_setcoreidx(wlc->hw->sih, core_idx);
} // wlc_rx_fhr_deinit

static const bcm_iovar_t fhr_iovars[] = {
	{NULL, 0, 0, 0, 0, 0}
};

static int
wlc_fhr_doiovar(void *ctx, uint32 actionid,
	void *params, uint plen, void *arg, uint alen, uint vsize, struct wlc_if *wlcif)
{
	return BCME_OK;
} // wlc_fhr_doiovar

static bool
wlc_fhr_is_enabled(wlc_info_t * wlc)
{

#ifdef BCMSPLITRX
	if (BCMSPLITRX_ENAB(wlc)) {
	       return TRUE;
	}
#endif /* BCMSPLITRX */

#ifdef WL_MLO
	if (MLO_ENAB(wlc->pub) && mlo_is_map_splitfifo(wlc->mlc_dev)) {
		return TRUE;
	}
#endif /* WL_MLO */

	return FALSE;
} // wlc_fhr_is_enabled

static int
wlc_fhr_wlc_up(void *ctx)
{
	wlc_rx_fhr_info_t *fhr_info = ctx;

	if (!wlc_fhr_is_enabled(fhr_info->wlc)) {
		WL_ERROR(("wl%d: %s: Skip FHR UP as SplitRx is not enabled locally or in MAP\n",
			fhr_info->wlc->pub->unit, __FUNCTION__));
		return BCME_OK;
	}

	/* Init/Reinit FHR filter */
	if (fhr_info->initialized == TRUE) {
		/* After MAC reset, rx filter configuration
		 * will be reset, so we need to reinit FHR filter
		 */
		wlc_rx_fhr_reinit(fhr_info);
	} else {
		wlc_rx_fhr_init(fhr_info);
	}

	return BCME_OK;
} // wlc_fhr_wlc_up

static void
wlc_fhr_wlc_down(void *ctx)
{
	wlc_rx_fhr_info_t *fhr_info = ctx;

	if (!wlc_fhr_is_enabled(fhr_info->wlc)) {
		WL_ERROR(("wl%d: %s: Skip FHR DOWN as SplitRx is not enabled locally or in MAP\n",
			fhr_info->wlc->pub->unit, __FUNCTION__));
		return;
	}

	/* Deinit FHR filter */
	wlc_rx_fhr_deinit(fhr_info);
} // wlc_fhr_wlc_down

void *
BCMATTACHFN(wlc_rx_fhr_attach)(wlc_info_t *wlc)
{
	wlc_rx_fhr_info_t *fhr_info;
	uint32 i;
	wlc_rx_fhr_data_t *fhr_data;

	fhr_info = MALLOCZ(wlc->osh, sizeof(wlc_rx_fhr_info_t));
	if (fhr_info == NULL) {
		WL_ERROR(("wl%d: FHR info allocation failed\n", wlc->pub->unit));
		return NULL;
	}

	fhr_data = &fhr_info->fhr_data;
	fhr_info->wlc = wlc;
	fhr_info->initialized = FALSE;

	// Place all FHR filters into the free list
	for (i = 0; i < RX_FHR_FILTERS_SW; i++) {
		fhr_data->fhr[i].next = &fhr_data->fhr[i + 1];
		fhr_data->fhr[i].filter.config.id = i;
		fhr_data->fhr[i].filter.config.type = FHR_RX_FILTER_FILTER_DISABLED;
	}
	fhr_data->fhr[i - 1].next = (wlc_rx_fhr_data_filter_t*)NULL;
	fhr_data->fhr_flist = &fhr_data->fhr[0];

	/* register module up/down, watchdog, and iovar callbacks */
	if (wlc_module_register(wlc->pub, fhr_iovars, "fhr", fhr_info, wlc_fhr_doiovar,
			NULL, wlc_fhr_wlc_up, wlc_fhr_wlc_down)) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
			wlc->pub->unit, __FUNCTION__));
		return NULL;
	}

#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "fhr", wlc_rx_fhr_dump, NULL, wlc);
#endif

	return (void *)fhr_info;
} /* wlc_rx_fhr_attach */

void
wlc_rx_fhr_detach(void *_fhr_info)
{
	wlc_rx_fhr_info_t *fhr_info = (wlc_rx_fhr_info_t *)_fhr_info;

	if (fhr_info != NULL) {
		wlc_info_t *wlc = fhr_info->wlc;
#ifndef DONGLEBUILD
		if (BUSTYPE(wlc->hw->sih->bustype) == SI_BUS) {
			if (fhr_info->fhr_data.mac_fhr_base != 0) {
				REG_UNMAP((volatile void*) fhr_info->fhr_data.mac_fhr_base);
			}
#ifdef WL_MLO
			if (fhr_info->fhr_data.mac_mlo_fhr_base != 0) {
				REG_UNMAP((volatile void*) fhr_info->fhr_data.mac_mlo_fhr_base);
			}
#endif /* WL_MLO */
		}
#endif /* DONGLEBUILD */

		/* Unregister the module */
		wlc_module_unregister(wlc->pub, "fhr", fhr_info);

		MFREE(wlc->osh, wlc->fhr, sizeof(wlc_rx_fhr_info_t));
	}

	return;
} /* wlc_rx_fhr_detach */
