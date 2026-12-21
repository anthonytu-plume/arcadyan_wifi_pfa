/*
 * @file
 * @brief
 *
 *  Air-IQ general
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
 * $Id: wlc_airiq.h 880518 2026-10-13 21:14:58Z $
 *
 */

#ifndef _wlc_airiq_h_
#define _wlc_airiq_h_

#include <wlc_cfg.h>
#include <typedefs.h>
#include <wlc_types.h>
#include <bcmdefs.h>
#include <osl.h>
#include <wl_dbg.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <wlc_modesw.h>
#include <wlc.h>
#include <wl_export.h>
#include <wlc_phy_int.h>
#include <wlc_bsscfg.h>
#include <wlc_vasip.h>
#include <wlioctl_airiq.h>
#include <hndm2m.h>
#if defined(DONGLEBUILD)
#include <bcmhme.h>
#endif

#if defined(WL_AIRIQ) && !defined(HNDM2M)
#error "WL_AIRIQ requires HNDM2M"
#endif

#ifdef __AIRIQ_DBG
#define SCAN_DBG(...) WL_PRINT((__VA_ARGS__))
#else
#define SCAN_DBG(...)
#endif

//Uncomment next line to dump FFT latency statistics
//#define FFT_LATENCY_DBG 1

#define AIRIQ_ENTER()    AIRIQ_DBG(("-->%s\n", __FUNCTION__))
#define AIRIQ_EXIT()     AIRIQ_DBG(("<--%s\n", __FUNCTION__))
#define AIRIQ_EXIT_ERR() AIRIQ_DBG(("<--%s ERROR\n", __FUNCTION__))

/* Backplane address */
#define SVMP_BACKPLANE_BASE 0x18400000
/* Offsets in svmp memory */
#define SVMP_FFT_DATA_ADDR_OFFSET 0x20
#define SVMP_STATUS_ADDR_OFFSET   0x18
#define SVMP_SMPL_CTRL_ADDR_OFFSET     (1 + SVMP_STATUS_ADDR_OFFSET)
#define SVMP_SMPL_ENABLE_ADDR_OFFSET   (2 + SVMP_STATUS_ADDR_OFFSET)
#define SVMP_SMPL_INTERVAL_ADDR_OFFSET (3 + SVMP_STATUS_ADDR_OFFSET)

#define SVMP_HEADER_ADDR_OFFSET		0x00
#define SVMP_SMPL_SIZE_ADDR_OFFSET     (SVMP_HEADER_ADDR_OFFSET)
#define SVMP_SMPL_MODE_ADDR_OFFSET     (1 + SVMP_HEADER_ADDR_OFFSET)
#define SVMP_SMPL_CORE_ADDR_OFFSET     (2 + SVMP_HEADER_ADDR_OFFSET)
#define SVMP_SMPL_GAIN_ADDR_OFFSET     (3 + SVMP_HEADER_ADDR_OFFSET)

#define SVMP_HEADER_EXT_ADDR_OFFSET	0x10
#define SVMP_SMPL_TIMESTAMP_ADDR_L_OFFSET     (2 + SVMP_HEADER_EXT_ADDR_OFFSET)
#define SVMP_SMPL_TIMESTAMP_ADDR_H_OFFSET     (3 + SVMP_HEADER_EXT_ADDR_OFFSET)
#define SVMP_SMPL_SEQ_NUM_ADDR_OFFSET         (4 + SVMP_HEADER_EXT_ADDR_OFFSET)
// chanspec of +1 chain, set by driver
#define SVMP_SMPL_CHANSPEC_ADDR_OFFSET        (5 + SVMP_HEADER_EXT_ADDR_OFFSET)
// chanspec of 3x3 chain, set by driver
#define SVMP_SMPL_CHANSPEC_3X3_ADDR_OFFSET    (6 + SVMP_HEADER_EXT_ADDR_OFFSET)
#define SVMP_SMPL_COEX_GPIO_MASK_ADDR_OFFSET  (7 + SVMP_HEADER_EXT_ADDR_OFFSET)

/* End of offsets into SVMP */
#define SVMP_SMPL_ENABLE_OFFLOAD 0
#define SVMP_SMPL_ENABLE_NON_OFFLOAD 1
#define SVMP_SMPL_ENABLE_OFFLOAD_FLAG (1 << SVMP_SMPL_ENABLE_OFFLOAD)
#define SVMP_SMPL_ENABLE_NON_OFFLOAD_FLAG (1 << SVMP_SMPL_ENABLE_NON_OFFLOAD)

#define VASIP_FFT_SIZE PKTBUFSZ
#define VASIP_FFT_HEADER_SIZE 64
#define VASIP_FFT_HEADER_MAGIC_NUMBER_OFFSET 32

/* Need a buffer just big enough to include:
 * - the header read from VASIP,
 * - the header prepended by driver
 * - the fft data itself
 * - make length an even 64-bit multiple, add 2x uint64 (for
 *   trivial reading in multiples of uint64 with no overrun)
 *   i.e. read (bytes>>3)+1
 * - Since we use uint64's to read to/from, but alignment on
 *   64-bit boundary is not guaranteed, we offset into this
 *       to the first 64-bit boundary.
 */

#define VASIP_HW_SUPPORT 1

#define FFT_BUF_SIZE ((VASIP_FFT_SIZE +	\
		       sizeof(airiq_fftdata_header_t) + 2 * sizeof(uint64)) & (~7))
#define VASIP_DMA_BUF_SIZE ((VASIP_FFT_SIZE + 0x3f) & (~0x3f))

/* 512-Byte alignment of the DMA buffer; also the granularity of the per-capture stride */
#define AIRIQ_DMA_BUF_ALIGN_BITS (9)
#define AIRIQ_DMA_BUF_ALIGN (1 << AIRIQ_DMA_BUF_ALIGN_BITS)

#ifdef WLPHYDSP
/* capturing 512 IQ 32 bit data samples blocks , 2 blocks + meta data 4x32 bits */
#define AIRIQ_SAMPLE_COUNT_11BE  512u
#define AIRIQ_BLKSIZE_11BE  2u /* airiq_blkSize in airIqCtrl0 register */
#define AIRIQ_SAMPLESIZE_11BE  4u
#define AIRIQ_NUM_BLOCKS 1u
#define AIRIQ_METADATA_SIZE 16u
#define AIRIQ_SINGLE_CAP_BUF_SIZE \
	((AIRIQ_SAMPLE_COUNT_11BE * AIRIQ_SAMPLESIZE_11BE + \
	  AIRIQ_METADATA_SIZE) * AIRIQ_NUM_BLOCKS)
#define AIRIQ_NUM_DMA_BUFS  350u
/* Adding extra 512 to accomodate 512 bytes alignment */
#define AIRIQ_MULTIPLE_CAP_BUF_SIZE \
	(AIRIQ_SINGLE_CAP_BUF_SIZE * AIRIQ_NUM_DMA_BUFS + \
	 AIRIQ_DMA_BUF_ALIGN)

/* Stride for DMA buffer - increased to support 160 MHz captures
 * 160 MHz: 2048 bytes IQ + 16 bytes metadata = 2064 bytes
 * Use 4096 for alignment and headroom
 */
#define AIRIQ_NEXTDMA_STRIDE  4096u
#define AIRIQ_NEXTDMA_STRIDE32  1024u /* 4096 /4 */

/* Default DMA buffer size depends on build type */
#if defined(DONGLEBUILD)
/* AIRIQ_HME_HDR_SIZE is defined in wlioctl_airiq.h */
#define AIRIQ_DMABUF_DEFAULT_SIZE \
	(AIRIQ_NUM_DMA_BUFS * AIRIQ_NEXTDMA_STRIDE + AIRIQ_HME_HDR_SIZE)
#else
#define AIRIQ_DMABUF_DEFAULT_SIZE AIRIQ_MULTIPLE_CAP_BUF_SIZE
#endif /* DONGLEBUILD */

#endif /* WLPHYDSP */

#define MAX_FFTS_DONGLE_MODE 166
//#define PHYMODE(w) ((WLC_PI(w))->cmni->phymode)

#define IS_6726MC2(devid) (devid == BCM6726_D11BE2G_ID)
#define IS_6726MC5(devid) (devid == BCM6726_D11BE5G_ID)
#define IS_6726MC(devid)  (devid == BCM6726_D11BE_ID)

#define IS_6718MC2(devid) (devid == BCM6718_D11BN2G_ID)
#define IS_6718MC5(devid) (devid == BCM6718_D11BN5G_ID)
#define IS_6718MC(devid)  (devid == BCM6718_D11BN_ID)

#define AIRIQ_11BE(rev)  (D11REV_LE(rev,140))
#define AIRIQ_11BN(rev)  (D11REV_GE(rev,141) && D11REV_LE(rev,159))
/* 6719B0/C0, BCM6712A0 uses compact RF radio */
#define AIRIQ_IS_COMPACT_RF(rev)  (((rev) == 142) || ((rev) == 143) || \
		((rev) == 147) || ((rev) == 148))

#ifdef __AIRIQ_DEBUG /* not normally defined */
#ifdef WL_AIRIQ
#undef WL_AIRIQ
#define WL_AIRIQ WL_PRINT
#endif
#endif /* __AIRIQ_DEBUG */

#define AIRIQ_SCAN_P1C 4

/* defines for IQ PHY capture */
#define AIRIQ_PHYDSP_READ(hw,offset,value) PHYDSP_DTCM_GETVAL16(hw, offset, value)
#define AIRIQ_PHYDSP_READ32(hw,offset,value) PHYDSP_DTCM_GETVAL32(hw, offset, value)
#define AIRIQ_PHYDSP_WRITE(hw,offset,value) \
do { \
      uint16 _value = (value); \
      uint16 _offset =  PHYDSP_SHARED_OFFSET((hw), offset); \
      wlc_phydsp_dtcm_write((hw), _offset, 1, &_value); \
} while (0)

#define AIRIQ_METADATA_TIMESTAMP(iqphy_hdr) (iqphy_hdr->metadata[0])

struct _airiq_scan_config {
	int channel_idx; /* Index into the current scan */
	int channel_cnt; /* Number of channels in the current scan */
	int home_scan;
	bool scan_start;
	bool run_phycal;
	chanspec_t chanspec_list[MAX_SCAN_CHANSPECS]; /* array of chanspec_t's */
	uint16 fft_interval_scan_us;
	uint16 fft_interval_home_us;
	uint32 capture_count_home;
	uint32 capture_count_scan;
	uint16 dwell_interval_ms[MAX_SCAN_CHANSPECS];
	uint16 capture_interval_us[MAX_SCAN_CHANSPECS];
	uint32 capture_count[MAX_SCAN_CHANSPECS];
	uint8 core_config[MAX_SCAN_CHANSPECS]; /* which core to use */
	uint32 timestamp_us; /* timestamp of the scan */
	bool bandlocked_save; /* used for 4x4 mode */
	/* array of chanspec_t's specified by user in IOVAR */
	chanspec_t user_chanspec_list[MAX_SCAN_CHANSPECS];
	/* Number of channels in the current scan specified by user in IOVAR */
	int user_channel_cnt;
#if defined(BCMDBG) || defined(WLTEST)
	uint32 real_fft_count[MAX_SCAN_CHANSPECS];
	uint32 real_capture_time[MAX_SCAN_CHANSPECS];
#endif
};

typedef struct  {
	int channel_cnt;
	chanspec_t chanspec_list[MAX_SCAN_CHANSPECS];
	uint32 capture_count[MAX_SCAN_CHANSPECS];
	uint32 real_fft_count[MAX_SCAN_CHANSPECS];
	uint32 real_capture_time[MAX_SCAN_CHANSPECS];
} airiq_scan_stats;

typedef struct _airiq_scan_config airiq_scan_config_t;

#define AIRIQ_HISTOGRAM_BINCNT 16

typedef struct {
	uint32 bin[AIRIQ_HISTOGRAM_BINCNT];
	uint32 sum;
	uint32 avg;
} airiq_fft_latency_histogram;

#ifdef WL_EAP_FFT_SAMPLE
/* defrag structure  */
#define DEFRAG_MAX_FFT_BYTES (1056+16)
typedef struct {
	uint16 seqno_last;
	uint16 frag_total;
	uint16 frag_recvd;
	uint16 gaincode;
	uint8 fragbuffer[DEFRAG_MAX_FFT_BYTES];
} airiq_fft_defrag_t;
#endif

#ifdef AIRIQ_UNITTEST
#define WL_AIRIQ_MSGTEST WL_PRINT
#else
#define WL_AIRIQ_MSGTEST WL_NONE
#endif /* AIRIQ_UNITTEST */

enum {
	AIRIQ_STATE_PHYDSP_CAPTURE_IN_PROGRESS      = 0x1,
	AIRIQ_STATE_HME_COPY_IN_PROGRESS      = 0x2,
	AIRIQ_STATE_IQDATA_CAPTURE_IDLE = 0x3
};

/* Per-WLAN interface AIRIQ private info structure */
struct airiq_info {

	/* pointer to wlc public info struct */
	bool scan_enable;
	bcm_timer_t *timer;
	wlc_info_t *wlc;
	bool sa_enabled;

	uint32 fft_count;
	uint32 capture_limit;
	int32 sweep_count;

	airiq_scan_config_t scan;

	bool iq_capture_enable;
	uint32 chan_tsf;
	airiq_gain_t gain;
	airiq_gain_table_t gaintbl_24ghz;
	airiq_gain_table_t gaintbl_5ghz;
	airiq_gain_table_t gaintbl_6ghz;

	int scan_cpu;
	uint32 measure_cpu;
	uint32 idle_thr;
	uint32 sirq_thr;
	uint32 ffts_cap_limit;
	uint32 scan_scale;
	uint32 cts2self;
	uint32 scanmute;
	uint32 core;
	uint16 phy_mode;
	chanspec_t scan_chanspec;
#define AIRIQ_DESENS_CNT 16
	uint32 desens_lut_24ghz[AIRIQ_DESENS_CNT]; /* stores gain codes, steps of 2 db */
	int16 gain_lut_24ghz[AIRIQ_DESENS_CNT]; /* stores gain */
	uint32 desens_lut_5ghz[AIRIQ_DESENS_CNT]; /* stores gain codes, steps of 2 db */
	int16 gain_lut_5ghz[AIRIQ_DESENS_CNT]; /* stores gain */
	uint32 desens_lut_6ghz[AIRIQ_DESENS_CNT]; /* stores gain codes, steps of 2 db */
	int16 gain_lut_6ghz[AIRIQ_DESENS_CNT]; /* stores gain */

	bool modesw_cb_regd;
	bool updown_cb_regd;
	bool upgrade_pending;
	uint8 modeswitch_state;

	/* mangain(manual gain) has two modes
	 * 1) bit 31 == 0
	 *    mangain contain the actual gaincode bit map to be use to configure phyregs
	 * 2) bit 31 == 1
	 * - disable AirIQ gain override and lowest 16 bit can be set to any custom value to be
	 *   inserted in FFT header from ucode
	 */
#define MANGAIN_GAIN_OVERRIDE_MODE_MASK 0x80000000
#define MANGAIN_CUSTOM_GAIN_MASK 0xFFFF
#define MANGAIN_GAIN_OVERRIDE_DIS(mangain) ((mangain) & MANGAIN_GAIN_OVERRIDE_MODE_MASK)
#define MANGAIN_GAIN_DB(mangain) ((mangain) & MANGAIN_CUSTOM_GAIN_MASK)
	uint32 mangain;
	rxgain_ovrd_t rxgain_ovrd[PHY_CORE_MAX];
	uint16 femctrl_ovrd;

#ifdef VASIP_HW_SUPPORT
	/* Buffer used for FFT data - not assumed to be aligned */
	uint8 __fft_buffer[FFT_BUF_SIZE];
	/* 64-bit aligned fft buffer pointer */
	uint8 *fft_buffer;
	/* 64-bit aligned m2m buffer pointer */
	uint8 *m2m_buffer;	/* aligned buffer */
	uint8 *m2m_buffer_orig;	/* unaligned buffer */
	uint32 m2m_alloced;	/* allocated buffer size */
	dmaaddr_t pa_orig;	/* physical address of unaligned buffer */
#ifdef DONGLEBUILD
	haddr64_t hme_haddr64;          /* airiq_hme */
	airiq_hme_hdr_t airiq_hme_hdr;
#endif
	uint8 iqdata_capture_state;
	bool m2m_dma_inprogress;
	bool vasip_4x4mode;
	uint32 fft_dma_count;
	uint32 dma_drop_count;
	uint32 dma_start_tsf;
	m2m_dd_key_t m2m_dd_airiq;     /* M2M_DD_AIQ usr registered key */
	bool is_deaf_set;              /* Tracks if we manually set phy_deaf */
#endif /* VASIP_HW_SUPPORT */
	uint32 bundle_size;
	uint32 bundle_capacity;
	uint8 *bundle_write_ptr;
	uint16 bundle_msg_cnt;
	bool hw_obss_mitigation_disabled; /* TRUE if we temporarily disabled HW-OBSS
					    * mitigation registers for an airiq FFT
					    * capture and need to re-enable them once
					    * the capture ends
					    */
#ifdef AIRIQ_UNITTEST
	uint32 ut_seqno;
#endif /* AIRIQ_UNITTEST */

	uint32 fft_log_count[MAX_CHANSPECS];
#if defined(BCMDBG) || defined(WLTEST)
#if defined(FFT_LATENCY_DBG)
	airiq_fft_latency_histogram fft_latency[MAX_CHANSPECS];
#endif /* #if defined(FFT_LATENCY_DBG) */

	airiq_scan_stats  last_scan_stats;
#endif

#ifdef WL_EAP_FFT_SAMPLE
	airiq_fft_defrag_t *defrag;
	uint16 seqno_last;
#endif

	uint32 scan_complete[SCAN_COMPLETE_RADIOS]; /* alternate scan complete indication */

	int16 gaindb;
	int user_channel_mapping[MAX_SCAN_CHANSPECS];
	uint8 *iqbuf;
	uint32 iqbuf_size;
	bool debug_capture;
	uint32 pkt_up_counter;
	/* vasip fft timing */
	int32 start_time_mac;
	int32 vasip_time_correction;
	bool latch_vasip_start_time;
	/* vasip addresses */
	uint32 svmp_fft_data_addr;
	uint32 svmp_status_addr;
	uint32 svmp_smpl_ctrl_addr;
	uint32 svmp_smpl_enable_addr;
	uint32 svmp_smpl_interval_addr;
	uint32 svmp_header_addr;
	uint32 svmp_smpl_size_addr;
	uint32 svmp_smpl_mode_addr;
	uint32 svmp_smpl_core_addr;
	uint32 svmp_smpl_gain_addr;
	uint32 svmp_header_ext_addr;
	uint32 svmp_smpl_timestamp_addr_l;
	uint32 svmp_smpl_timestamp_addr_h;
	uint32 svmp_smpl_seq_num_addr;
	uint32 svmp_smpl_chanspec_addr;
	uint32 svmp_smpl_chanspec_3x3_addr;
	uint32 svmp_smpl_coex_gpio_mask_addr;
	uint16 coex_gpio_mask_2g;
	uint16 coex_gpio_mask_5g;
	uint16 coex_gpio_mask_6g;
	uint16 mhf3;
	uint16 mhf3_h;
	bool phyiq_capture_single;
	uint32 external_blanking_cnt;
	uint32 p1c_blanking_cnt;
	uint32 total_capture_cnt;
	uint8 airiq_sampSize;         /* Sample size: 0=8-bit, 1=10-bit, 2=12-bit, 3=16-bit */
	uint8 airiq_blkSize;          /* Block size: 0=128, 1=256, 2=512, 3=1024 samples */
	uint16 airiq_blkNum;          /* Number of blocks: 1 to 1024 */
	uint32 airiq_capture_stride;  /* Calculated stride for DMA buffer */
	uint32 airiq_dmabuf_size;     /* DMA buffer size from nvram or default */
};

/*
 * Initialize airiq private context.It returns a pointer to the
 * airiq private context if succeeded. Otherwise it returns NULL.
 */
airiq_info_t *wlc_airiq_attach(wlc_info_t * wlc);

/* Cleanup airiq private context */
extern void wlc_airiq_detach(airiq_info_t * airiqh);

/* wlc_airiq_capture(): Capture data for airiq analysis on this channel. */
extern int wlc_airiq_capture(airiq_info_t * airiqh, airiq_scan_config_t * scan);

/*
 * Initialize airiq relevant data at init time.
 */
void wlc_airiq_init(wlc_info_t * wlc);

/*
 * might be useful one day... tbd
 * Process frames in transmit direction
 */
extern int wlc_airiq_send_proc(airiq_info_t * airiqh, void *sdu, void **new);
/*
 * might be useful one day... tbd
 * Process frames in receive direction
 */
extern int wlc_airiq_recv_proc(airiq_info_t * airiqh, void *sdu);

int wlc_airiq_start_scan(airiq_info_t * airiqh, int sweep_cnt, int home);
int wlc_airiq_scan_abort(airiq_info_t * airiqh, bool upgrade);

int wlc_airiq_update(airiq_info_t * airiqh,
	int dwell_time_ms, int scan_mode, int spectrum_analysis);

#ifdef WL_EAP_FFT_SAMPLE
void wlc_airiq_hwfftcapture(airiq_info_t * airiqh, fft_sample_collect_header_t *fftdata, int32 len);
#endif
chanspec_t wlc_airiq_get_current_scan_chanspec(wlc_info_t * wlc);

void wlc_airiq_fftcapture(airiq_info_t * airiqh, uint8 * fftdata, int32 len);
void wlc_airiq_start_fftcapture(airiq_info_t * airiqh);
void wlc_airiq_setup_fftcapture(airiq_info_t * airiqh);
#ifdef VASIP_HW_SUPPORT
#endif /* VASIP_HW_SUPPORT */
bool wlc_airiq_cal_in_progress(wlc_info_t * wlc);
void wlc_airiq_phyiqcapture(airiq_info_t *airiqh);
void wlc_airiq_phyiqcapture_multiple(airiq_info_t *airiqh);

bool wlc_airiq_scan_in_progress(wlc_info_t * wlc);
int wlc_airiq_seconds_since_last_scan(wlc_info_t * wlc);

bool wlc_airiq_phymode_3p1(wlc_info_t * wlc);

/* ----------------------------------------------------------------------- */
/* airiq_phy */
/* ----------------------------------------------------------------------- */
void wlc_airiq_phy_init(airiq_info_t * airiqh);
void wlc_airiq_phy_dump_gain(airiq_info_t * airiqh, struct bcmstrbuf *b);

uint32 wlc_airiq_phy_get_gaincode(uint32 gaincode_lut[],
		int16 gain_lut[],
		uint16 desens, int16 * gain);
int wlc_airiq_phy_get_gain(airiq_info_t * airiqh,
		phy_info_t * pi, airiq_gain_t * g);

int airiq_get_gain(airiq_info_t * airiqh, phy_info_t * pi, airiq_gain_t * g);
int airiq_set_gain(airiq_info_t * airiqh, airiq_gain_t * g);

void wlc_airiq_phy_enable_fft_capture(airiq_info_t * airiqh,
		uint16 fft_interval,
		uint16 desens,
		chanspec_t chanspec, uint16 fft_count);
uint32 wlc_airiq_cap_stride(uint32 samp_size, uint32 blk_size, uint32 blk_num);
uint32 wlc_airiq_cap_buf_avail(airiq_info_t * airiqh);
int wlc_airiq_cap_check(airiq_info_t * airiqh, uint32 samp_size, uint32 blk_size,
		uint32 blk_num);
void wlc_airiq_phy_disable_fft_capture(airiq_info_t * airiqh);
void wlc_airiq_phy_clear_svmp_status(airiq_info_t * airiqh);
#ifdef WLPHYDSP
int wlc_airiq_reset_phy_axi_interface(airiq_info_t * airiqh);
#endif

/* ----------------------------------------------------------------------- */
/* airiq_3p1 */
/* ----------------------------------------------------------------------- */
#ifdef VASIP_HW_SUPPORT
void wlc_airiq_scantimer_phy_mode3p1(void *arg);
void wlc_airiq_3p1_downgrade_phy(airiq_info_t * airiqh,
		chanspec_t scan_chanspec);
void wlc_airiq_3p1_upgrade_phy(airiq_info_t * airiqh);
#ifdef WL_MODESW

#define AIRIQ_MODESW_IDLE                   0 /* mode switch for airiq is idle. */
#define AIRIQ_MODESW_DOWNGRADE_IN_PROGRESS  1 /* waiting for downgrade. */
#define AIRIQ_MODESW_DOWNGRADE_FINISHED     2 /* Downgrade is done. Scan in progress. */
#define AIRIQ_MODESW_UPGRADE_IN_PROGRESS    3 /* Upgrade requested and pending state. */
#define AIRIQ_MODESW_PHY_UPGRADED           4 /* PHY Upgraded and pending final AP upgrade. */
#define AIRIQ_MODESW_STATE_CNT              5

#define SYNC_SC_READY 0         // sample collect HW ready for IQ data capture. Set by ARM/HOST
#define SYNC_SC_DONE 1  // HW sample collect done.  IQ data ready.. Set by PHYDSP
#define SYNC_SC_PROCESSING 2  // HW sample collect in process. Set by PHYDSP
#define SYNC_SC_TIMEOUT 3  // HW sample collect timed out. Set by PHYDSP
#define SYNC_SC_MEMFULL 4  // HW sample collect memory full error. Set by PHYDSP

int wlc_airiq_3p1_upgrade_wlc(wlc_info_t * wlc);
int wlc_airiq_3p1_downgrade_wlc(wlc_info_t * wlc);
void wlc_airiq_modeswitch_state_upd(airiq_info_t * airiqh, uint new_state);
void wlc_airiq_opmode_change_cb(void *ctx,
		wlc_modesw_notif_cb_data_t * notif_data);
bool wlc_airiq_phymode_3p1(wlc_info_t * wlc);
#endif /* WL_MODESW */
#endif /* VASIP_HW_SUPPORT */

/* ----------------------------------------------------------------------- */
/* airiq general */
/* ----------------------------------------------------------------------- */
/* uses only for 4x4 mode */
void wlc_airiq_set_scan_in_progress(airiq_info_t * airiqh, bool in_progress);
void wlc_airiq_log_fft(airiq_info_t * airiqh, chanspec_t chanspec, uint16 latency);
int airiq_doiovar(void *hdl,  uint32 actionid,
		void *p, uint plen, void *arg, uint alen,
		uint vsize, struct wlc_if *wlcif);
int wl_airiq_sendup_data(airiq_info_t * airiqh, uint8 * data,
		unsigned long size, uint8 event_type);
int wlc_airiq_msg_sendup(airiq_info_t *airiqh, int32 length, bool force_sendup);
uint8 *wlc_airiq_msg_get_buffer(airiq_info_t *airiqh, int32 length);
void wlc_airiq_msg_reset(airiq_info_t *airiqh);
void wlc_airiq_set_enable(airiq_info_t *airiqh, bool enable);

/* ----------------------------------------------------------------------- */
/* airiq scan */
/* ----------------------------------------------------------------------- */
void wlc_airiq_scan_set_chanspec_3p1(airiq_info_t * airiqh, phy_info_t * pi,
		chanspec_t home_chanspec,
		chanspec_t scan_chanspec);
int airiq_get_scan_config(airiq_info_t * airiqh, airiq_config_t * sc, int size);
int airiq_update_scan_config(airiq_info_t * airiqh, airiq_config_t * sc);
bool chanspec_list_valid(airiq_info_t * airiqh, airiq_config_t * sc);
int wlc_airiq_3p1_scan_prep(airiq_info_t * airiqh);
int wlc_airiq_start_scan_phase2(airiq_info_t * airiqh);
void wlc_airiq_scantimer(bcm_timer_t *timer);
void wlc_airiq_default_scan_channels(airiq_info_t * airiqh);
void wl_airiq_sendup_scan_complete_alternate(airiq_info_t * airiqh,
		uint16 status);
void wlc_airiq_update_blanking_cnts(airiq_info_t *airiqh);
void wlc_airiq_reset_blanking_cnts(airiq_info_t *airiqh);
void wlc_airiq_read_hme_hdr(airiq_info_t *airiqh);
void wlc_airiq_write_hme_hdr(airiq_info_t *airiqh);
void wlc_airiq_reset_hme_hdr(airiq_info_t *airiqh);
// function callback at the completion of the DD-based M2M xfer
void wlc_airiq_m2m_dd_done_cb(void *usr_cbdata,
    dma64addr_t *xfer_src, dma64addr_t *xfer_dst, int xfer_len, void *xfer_arg);
void wlc_airiq_phy_rfctrl_override_rxgain_acphy(airiq_info_t *airiqh, phy_info_t *pi, uint8 core,
	uint8 restore, rxgain_t rxgain[], uint8 lnarout, uint8 elna);

#if !defined(DONGLEBUILD)

/** Get the SI flag for the M2M system */
uint wlc_airiq_m2m_si_flag(wlc_info_t *wlc);

#endif /* !DONGLEBUILD */

/** Control AirIQ interrupts */
void wlc_airiq_intr_control(wlc_info_t *wlc, bool enable);

#define DMA_TIMEOUT_MS  100

/* Each FFT bin is 4 bytes (2 bytes I, 2 bytes Q) */
#define FFT_BIN_I_SZ 2
#define FFT_BIN_Q_SZ 2

#define FFT_BIN_SZ (FFT_BIN_I_SZ + FFT_BIN_Q_SZ)
/* FFT bin counts per bandwidth:
 * 20 MHz: 64 bins, 40 MHz: 128 bins, 80 MHz: 256 bins, 160 MHz: 512 bins
 */
#define FFT_BINS_CNT(BW) (((BW)/20)*64)
/* FFT data size in bytes per bandwidth:
 * 20 MHz: 256B, 40 MHz: 512B, 80 MHz: 1024B, 160 MHz: 2048B
 */
#define FFT_SZ(BW)  (FFT_BINS_CNT(BW) * FFT_BIN_SZ)

bool wlc_airiq_valid(wlc_info_t *wlc);
#define AIRIQ_VALID(wlc) wlc_airiq_valid(wlc)

void wlc_airiq_sample_cap(airiq_info_t *airiqh, uint32 num_samples);

#endif /* _wlc_airiq_h_ */
