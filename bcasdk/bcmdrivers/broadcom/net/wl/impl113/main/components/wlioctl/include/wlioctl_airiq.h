/*
 * @file
 * @brief
 *
 *  Air-IQ userspace interface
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
 * $Id: wlioctl_airiq.h 729858 2017-11-02 19:52:32Z $
 *
 */
#ifndef _wl_airiq_if_h_
#define _wl_airiq_if_h_

#ifndef __KERNEL__
#include <sys/socket.h>
#endif
/* #include <linux/if.h> */

/*
 * Message interface
 */

#define AIRIQ_SCAN_SUCCESS    0
#define AIRIQ_SCAN_ABORTED    1

/*
 * Data queue message types
 *
 */

#define MESSAGE_TYPE_IQDATA 1
#define MESSAGE_TYPE_FFTCPX 2
#define MESSAGE_TYPE_SCAN_COMPLETE 3
#define MESSAGE_TYPE_FFTCPX_VASIP 4
/* Offload message types */
#define MESSAGE_TYPE_OL_DATA 5
#define MESSAGE_TYPE_OL_REBOOT 6
#define MESSAGE_TYPE_IQCPX_PHYDSP 7
/* bundle of multiple messages */
#define MESSAGE_TYPE_BUNDLE 10

typedef struct {
    uint32 message_type;
    uint32 size_bytes;
    uint16 corerev;
    uint16 unit;
} airiq_message_header_t;

/* pad bundle to 16 bytes (64-bit alignment) */
typedef struct {
	uint32 message_type;
	uint32 size_bytes;
	uint16 corerev;
	uint16 unit;
	uint32 __pad;
} airiq_bundle_header_t;

#define MAX_CHANSPECS_2GHZ 14
#define MAX_CHANSPECS_5GHZ_LOWER 117 // chan[32-148] (148-32+1)
#define MAX_CHANSPECS_5GHZ_UPPER 29  // chan[149-177] (177-149+1)
#define MAX_CHANSPECS_5GHZ (MAX_CHANSPECS_5GHZ_LOWER+MAX_CHANSPECS_5GHZ_UPPER) // 146
#ifdef WLFCC7G
#define MAX_CHANSPECS_6GHZ  254 // chan[2]+ch[1-253] (1+253-1+1)
#define MAX_CHANSPECS    455 //(airiq_chan_6g_index_last+1)
#else
#define MAX_CHANSPECS_6GHZ  234 // chan[2]+ch[1-233] (1+233-1+1)
#define MAX_CHANSPECS    435 //(airiq_chan_6g_index_last+1)
#endif /* WLFCC7G */
#define MAX_SCAN_CHANSPECS 64

// 2 Ghz indexed with channel #
#define airiq_chan_2g_index_start 1
#define airiq_chan_2g_index_last (airiq_chan_2g_index_start + MAX_CHANSPECS_2GHZ -1)

// 5 Ghz indexed with channel #
#define airiq_chan_5g_index_start 32
//upper 5g band ch[149-177]
#define airiq_chan_5g_upper_index_start 149
#define airiq_chan_5g_index_last (airiq_chan_5g_index_start + MAX_CHANSPECS_5GHZ - 1) // index[177]

// 6 Ghz indexed with 200(starting index) + channel# (exception ch[2] maps to index[200])
#define airiq_chan_6g_index_start 200 // index[200]
#ifdef WLFCC7G
#define airiq_chan_6g_index_last (airiq_chan_6g_index_start + MAX_CHANSPECS_6GHZ) // index[454]
#else
#define airiq_chan_6g_index_last (airiq_chan_6g_index_start + MAX_CHANSPECS_6GHZ) // index[434]
#endif /* WLFCC7G */
#define MAX_CHANIDX    airiq_chan_6g_index_last

/* ============================================================================= */
/* <FUNC:airiq_chanspec2index> */
/* Helper function to map channel index to chanspec. */
/* </BSPD_FUNC> */
/* ============================================================================= */
static inline uint airiq_chanspec2index(chanspec_t chanspec) {
	uint channel = CHSPEC_CHANNEL(chanspec);
	uint chan_idx = 0;
	if (CHSPEC_IS6G(chanspec)) {
		if ((channel < CH_MIN_6G_CHANNEL) || (channel > CH_MAX_6G_CHANNEL)) {
			// out of bound channel
			channel = CH_MIN_6G_CHANNEL;
		}
		if (channel == 2) {
			// index[airiq_chan_6g_index_start] maps to channel[2]
			chan_idx = airiq_chan_6g_index_start;
		} else {
			// ch[1:233] maps index[181:413]
			// 6Ghz channel index with airiq_chan_6g_index_start + channel#
			chan_idx = airiq_chan_6g_index_start + channel;
		}
	} else {
		if (CHSPEC_IS5G(chanspec)) {
			if ((channel < CH_MIN_5G_CHANNEL) || (channel > CH_MAX_5G_CHANNEL)) {
				// out of bound channel
				channel = CH_MIN_5G_CHANNEL;
			}
		} else if (CHSPEC_IS2G(chanspec)) {
			if ((channel < CH_MIN_2G_CHANNEL) || (channel > CH_MAX_2G_CHANNEL)) {
				// out of bound channel
				channel = CH_MIN_2G_CHANNEL;
			}
		} else {
			// unknown band. set channel to default ch1/2g
			channel = CH_MIN_2G_CHANNEL;
		}

		// for 5Ghz and 2Ghz channels index with channel number
		chan_idx = channel;
	}

	return chan_idx;
}

/* ============================================================================= */
/* <FUNC:airiq_index2chanspec> */
/* Helper function to map channel index to chanspec. */
/* </BSPD_FUNC> */
/* ============================================================================= */
static inline chanspec_t airiq_index2chanspec(uint index) {
	uint channel;
	if (index >= airiq_chan_6g_index_start) {
		if (index == airiq_chan_6g_index_start) {
			// 6g2
			channel = 2;
		} else {
			channel = index - airiq_chan_6g_index_start;
		}
		return CHBW_CHSPEC(WL_CHANSPEC_BW_20, channel, WL_CHANSPEC_BAND_6G);
	}
	// for 5Ghz and 2Ghz channels index with channel#
	channel = index;
	if (index > airiq_chan_2g_index_last) {
		return CHBW_CHSPEC(WL_CHANSPEC_BW_20, channel, WL_CHANSPEC_BAND_5G);
	}
	return CHBW_CHSPEC(WL_CHANSPEC_BW_20, channel, WL_CHANSPEC_BAND_2G);
}

/* ============================================================================= */
/* <FUNC:airiq_chanspec2fc> */
/* Helper function to convert chanspec into center frequency in MHz. */
/* </BSPD_FUNC> */
/* ============================================================================= */
static inline uint airiq_chanspec2fc(chanspec_t chanspec)
{
	uint channel = CHSPEC_CHANNEL(chanspec);

	if (CHSPEC_IS5G(chanspec)) {
		return channel * 5 + 5000;
	} else if (CHSPEC_IS6G(chanspec)) {
		if (channel == 2) {
			return 5935;
		}
		return channel * 5 + 5950;
	} else {
		//default to 2Ghz
		if (channel == 14) {
			return 2484;
		} else if (channel == 15) {
			return 2402;
		}
		return channel * 5 + 2407;
	}
}

#define IQDATA_FORMAT_HT 1
#define IQDATA_FORMAT_N  2
#define IQDATA_FORMAT_N_REV7  3

#define IQDATA_FORMAT_AC  (4 << 8)
#define IQDATA_FORMAT_AC_4 (IQDATA_FORMAT_AC | 4)
#define IQDATA_FORMAT_AC_5 (IQDATA_FORMAT_AC | 5)
#define IQDATA_FORMAT_AC_6 (IQDATA_FORMAT_AC | 6)
#define IQDATA_FORMAT_AC_7 (IQDATA_FORMAT_AC | 7)
#define IQDATA_FORMAT_AC_8 (IQDATA_FORMAT_AC | 8)
#define IQDATA_FORMAT_AC_9 (IQDATA_FORMAT_AC | 9)
#define IQDATA_FORMAT_AC_MODE_MASK 0xff

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;
	uint32 size_bytes;
	uint16 corerev;
	uint16 unit;
	/*  */
	uint8 phy_type;
	uint8 phy_rev;
	uint8 core;
	uint8 ___padding;
	uint16 format;
	int16 channel_idx;
	int16 channel_cnt;
	int16 fc_mhz;
	int16 agc_gain_db;
	uint16 sample_bits;     /* bits per sample */
	uint16 sample_rate_mhz;
	uint32 timestamp_us;
	uint32 sample_count;
	uint32 data_bytes;
	uint32 latency_us;
	chanspec_t other_radio_chanspec;
	chanspec_t chanspec_list[MAX_SCAN_CHANSPECS];
} airiq_iqdata_header_t;

#define AIRIQ_GAINCODE_GAIN(gaincode)   ((gaincode) & 0xff)
#define AIRIQ_GAINCODE_DESENS(gaincode) (0xff & ((gaincode) >> 8))
#define AIRIQ_GAINCODE(gain, desens) (((gain) & 0xff) | ((desens) << 8))

/* FFT Flags */
#define FFT_FLAG_INTERLEAVED      0x1
#define FFT_FLAG_LAST             0x2

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;       /* 0 */
	uint32 size_bytes;         /* 4 */
	uint16 corerev;            /* 8 */
	uint16 unit;               /* a */
	/*  */
	int16       gaincode;      /* c */
	uint16      fc_mhz;        /* e */
	chanspec_t  chanspec;      /* 10 */
	uint16      bins;          /* 12 */
	uint16      seqno;         /* 14 */
	uint16      flags;         /* 16 */
	uint32      timestamp;     /* 18 */
	uint32      data_bytes;    /* 1c */
	uint16      fc_3x3_mhz;    /* 20 */
	uint16      __pad[3];      /* 22 */
	/* 28 */
	/* Please note this structure must be sized to a
	 * multiple of 8 bytes
	 */
} airiq_fftdata_header_t;

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;       /* 0 */
	uint32 size_bytes;         /* 4 */
	uint16 corerev;            /* 8 */
	uint16 unit;               /* a */
	/*  */
	int16       gaincode;      /* c */
	uint16      fc_mhz;        /* e */
	chanspec_t  chanspec;      /* 10 */
	uint16      bins;          /* 12 */
	uint16      seqno;         /* 14 */
	uint16      flags;         /* 16 */
	uint32      timestamp;     /* 18 */
	uint32      data_bytes;    /* 1c */
	uint16      fc_3x3_mhz;    /* 20 */
	uint16      airiq_sampSize; /* 22 */
	uint16      airiq_blkSize; /* 24 */
	uint16      __pad[1];      /* 26 */
	uint32      metadata[4];
	uint8       data[];
	/* Please note this structure must be sized to a
	 * multiple of 8 bytes
	 */
} airiq_iqphydata_header_t;

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;       /* 0 */
	uint32 size_bytes;         /* 4 */
	uint16 corerev;            /* 8 */
	uint16 unit;               /* a */
	/*  */
	int16       gaincode;      /* c */
	uint16      fc_mhz;        /* e */
	chanspec_t  chanspec;      /* 10 */
	uint16      bins;          /* 12 */
	uint16      seqno;         /* 14 */
	uint16      flags;         /* 16 */
	uint32      timestamp;     /* 18 */
	uint32      data_bytes;    /* 1c */
	uint16      fc_3x3_mhz;    /* 20 */
	uint16      fft_count;     /* 22 */
	uint16      stride;        /* 24 */
	uint32      rsvd1;         /* 28 */
	uint32      rsvd2;         /* 2c */
	uint16      __pad[3];      /* 2e */
	uint32      metadata[4];
	uint8       data[];
	/* Please note this structure must be sized to a
	 * multiple of 8 bytes
	 */
} airiq_iqphydata_multiple_header_t;

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;       /* 0 */
	uint32 size_bytes;         /* 4 */
	uint16 corerev;            /* 8 */
	uint16 unit;               /* a */
	/*  */
	int16       gaincode;      /* c */
	uint16      fc_mhz;        /* e */
	chanspec_t  chanspec;      /* 10 */
	uint16      bins;          /* 12 */
	uint16      seqno;         /* 14 */
	uint16      flags;         /* 16 */
	uint32      timestamp;     /* 18 */
	uint32      data_bytes;    /* 1c */
	uint16      fc_3x3_mhz;    /* 20 */
	uint16      count;         /* 22 */
	uint32      stride;        /* 24 - changed to uint32 for larger strides */
	uint32      iq_data_offset; /* 28 - offset in HME/DMA buffer */
	uint32      iq_data_len;   /* 2c - length of IQ data per capture */
	uint16      airiq_sampSize; /* 30 */
	uint16      airiq_blkSize; /* 32 */
	uint32      __pad;         /* 34 */
	/* 38 - total 56 bytes, multiple of 8 bytes */
} airiq_iqphy_header_t;

typedef struct {
	uint32 timestamp;
	uint16 gpio_val;
	uint8  radar_detect_main;
	uint8  radar_detect_p1c;
	uint8  rssi_blanking_p1c;
	uint8  external_blanking;
	uint8  sample_rate;
	uint8  pktproc_status;
	int8   rssi_main;
	int8   rssi_p1c;
	uint16 rxgain0;
	uint16 rxgain1;
	uint16 rxgain2;
	uint16 rxgain3;
} airiq_metadata_t;

/* Functions to parse the elements of the metadata */
static inline airiq_metadata_t airiq_parse_metadata(airiq_iqphydata_header_t *iqhdr) {
	airiq_metadata_t ret_val;
	uint32 metadata0 =  iqhdr->metadata[0];
	uint32 metadata1 =  iqhdr->metadata[1];
	uint32 metadata2 =  iqhdr->metadata[2];
	uint32 metadata3 =  iqhdr->metadata[3];

	ret_val.timestamp = metadata0;
	ret_val.gpio_val = metadata1 & 0xffff;
	ret_val.radar_detect_main = (metadata1 >> 16) & 0x1;
	ret_val.radar_detect_p1c = (metadata1 >> 17) & 0x1;
	ret_val.rssi_blanking_p1c = (metadata1 >> 18) & 0x1;
	ret_val.external_blanking = (metadata1 >> 19) & 0x1;
	ret_val.sample_rate = (metadata1 >> 20) & 0x7;
	ret_val.pktproc_status = (metadata2) & 0xFF;
	ret_val.rssi_main = (metadata2 >> 8) & 0xFF;
	ret_val.rssi_p1c = (metadata2 >> 16) & 0xFF;
	ret_val.rxgain0 = ((metadata2 >> 24) & 0xFF) | ((metadata3 & 0x1) << 8);
	ret_val.rxgain1 = (metadata3 >> 1) & 0x1ff;
	ret_val.rxgain2 = (metadata3 >> 10) & 0x1ff;
	ret_val.rxgain3 = (metadata3 >> 19) & 0x1ff;
	return ret_val;
}

typedef struct {
	/* must be same as airiq_message_header_t */
	uint32 message_type;
	uint32 size_bytes;
	uint16 corerev;
	uint16 unit;
	/*  */
#ifndef DONGLEBUILD
	char   ifname[IFNAMSIZ];
#endif
	uint32 tsf_start;
	uint32 tsf_end;
} airiq_scan_complete_t;

typedef struct {
	uint32 freq_khz;
	uint32 channel_num;
	chanspec_t chanspec;
} airiq_sample_collect_args_t;

typedef struct {
	uint32 id;
	uint32 start_freq_mhz;
	uint32 stop_freq_mhz;
	int32  init_gain_db;
	int32  sweep_count;
} airiq_gain_hint_t;

typedef struct {
	int32 sens24ghz;
	int32 sens5ghz_low;
	int32 sens5ghz_mid;
	int32 sens5ghz_high;
	int32 agc_gain_step;
} airiq_radio_settings_t;

typedef struct {
	int16 start;
	int16 chanspec_cnt;
	int16 sweep_cnt;
	uint16 dwell_interval_ms[MAX_SCAN_CHANSPECS];
	uint16 capture_interval_us[MAX_SCAN_CHANSPECS];
	chanspec_t chanspec_list[MAX_SCAN_CHANSPECS];
	uint32 capture_count[MAX_SCAN_CHANSPECS];
	uint8 core_config[MAX_SCAN_CHANSPECS];
	uint16 phy_mode;
} airiq_config_t;

/* AirIQ sample size enumeration */
enum {
	AIRIQ_SAMPSIZE_8BIT  = 0,  /* 8-bit sample */
	AIRIQ_SAMPSIZE_10BIT = 1,  /* 10-bit sample */
	AIRIQ_SAMPSIZE_12BIT = 2,  /* 12-bit sample */
	AIRIQ_SAMPSIZE_16BIT = 3   /* 16-bit sample */
};

/* AirIQ samples per block enumeration (same as blkSize) */
enum {
	AIRIQ_SAMPS_PER_BLK_128  = 0,  /* 128 samples */
	AIRIQ_SAMPS_PER_BLK_256  = 1,  /* 256 samples */
	AIRIQ_SAMPS_PER_BLK_512  = 2,  /* 512 samples */
	AIRIQ_SAMPS_PER_BLK_1024 = 3   /* 1024 samples */
};

#define AIRIQ_BLKNUM_MIN 1
#define AIRIQ_BLKNUM_MAX 1024

/* Default values for scan parameters */
#define AIRIQ_SAMPSIZE_DEFAULT  AIRIQ_SAMPSIZE_16BIT     /* Default: 16-bit samples */
#define AIRIQ_BLKSIZE_DEFAULT   AIRIQ_SAMPS_PER_BLK_512  /* Default: 512 samples per block */
#define AIRIQ_BLKNUM_DEFAULT    1                        /* Default: 1 block */

/* Validity checking macros for scan parameters */
#define AIRIQ_SAMPSIZE_VALID(x)  ((x) <= AIRIQ_SAMPSIZE_16BIT)
#define AIRIQ_BLKSIZE_VALID(x)   ((x) <= AIRIQ_SAMPS_PER_BLK_1024)
#define AIRIQ_BLKNUM_VALID(x)    (((x) >= AIRIQ_BLKNUM_MIN) && ((x) <= AIRIQ_BLKNUM_MAX))

typedef struct {
	uint8 airiq_sampSize;   /* Sample size: 0=8-bit, 1=10-bit, 2=12-bit, 3=16-bit */
	uint8 airiq_blkSize;    /* Block size: 0=128, 1=256, 2=512, 3=1024 samples */
	uint16 airiq_blkNum;    /* Number of blocks: 1 to 1024 */
	uint8 reserved[4];      /* Reserved for future use */
} airiq_scan_params_t;

#define AIRIQ_ACPHY_LNA_COUNT        8
#define AIRIQ_ACPHY_LNA2_COUNT       8
#define AIRIQ_ACPHY_MIXTIA_COUNT     10
#define AIRIQ_ACPHY_LNA_ROUT_COUNT   16
#define AIRIQ_LNA_ROUT_LUT_CNT       10
typedef struct {
	int16 valid;
	int8 lna1[AIRIQ_ACPHY_LNA_COUNT];
	int8 lna2[AIRIQ_ACPHY_LNA2_COUNT];
	int8 mixtia[AIRIQ_ACPHY_MIXTIA_COUNT];
	int8 lna_rout[AIRIQ_ACPHY_LNA_ROUT_COUNT];
	uint8 lna_rout_lut[AIRIQ_LNA_ROUT_LUT_CNT];
	int8 offset;
	int8 rxloss;
	int8 elna;
} airiq_gain_table_t;

typedef struct {
	uint16 code[MAX_CHANSPECS];
} airiq_gain_t;

typedef struct {
	uint32 command;
	uint32 size;
	uint32 command_status;
	uint32 return_status;
	/* data is appended to the end of this */
} airiq_ol_cmd_t;

enum {
	/* offload IOCTL status */
	AIRIQ_OL_CMD_IDLE        = 0x00,
	AIRIQ_OL_CMD_PENDING     = 0x01,
	AIRIQ_OL_CMD_COMPLETE    = 0x02,
	AIRIQ_OL_CMD_ABORT       = 0x03
};

enum {
	AIRIQ_OL_DRV_CMD_SCAN_COMPLETE = 0x10000,
	AIRIQ_OL_DRV_CMD_ENABLE        = 0x10100,
	AIRIQ_OL_DRV_CMD_DISABLE       = 0x10101
};

typedef struct {
	uint32 DeviceId;
	uint32 EventId;
	uint32 Size;
} airiq_ol_event_t;

#define SCAN_COMPLETE_RADIOS 4

typedef struct {
	uint8  airiq_event_type;
	uint32 scan_complete[SCAN_COMPLETE_RADIOS];
	uint32 scan_status[SCAN_COMPLETE_RADIOS];
	uint32 pkt_counter;
	uint32 data_len;
	uint8  data[];

} airiq_event_t;

enum {
	AIRIQ_EVENT_DATA      = 0x1,
	AIRIQ_EVENT_SCAN_COMPLETE      = 0x2,
	AIRIQ_EVENT_SCAN_COMPLETE_V2      = 0x3,
	AIRIQ_EVENT_DATA_MULTIPLE      = 0x4,
	AIRIQ_EVENT_DATA_HEADER        = 0x5
};

/* Size of metadata at the start of each IQ capture (timestamp + gpio + blanking info) */
#define AIRIQ_METADATA_SIZE 16u

typedef struct {
	uint32 state;
	uint32 copy_cnt;
	uint32 external_blanking_cnt;
	uint32 p1c_blanking_cnt;
	uint32 total_capture_cnt;
} airiq_hme_hdr_t;

#define AIRIQ_PIO_COPY_WORDS   CEIL(sizeof(airiq_hme_hdr_t), sizeof(uint32))

/* align to 512 bytes for DMA start addr requirement  */
#define AIRIQ_HME_HDR_SIZE 512

enum {
	AIRIQ_HME_COPY_TODO      = 0x12345678,
	AIRIQ_HME_COPY_DONE      = 0xAABBCCDD
};

typedef struct {
	/* LTE_U detector parameters */
	uint16 nshift;
	uint16 edlow;
	uint16 edhigh;
	uint16 edshift;
	uint16 dtlow;
	uint16 dthigh;
	uint16 dtabslow;
	uint16 dtabshigh;
} lte_u_detector_config_t;

typedef struct {
	uint8  lte_u_present;
	int16 rssi_smoothed;
	uint32 timestamp;
	uint32 prevTimestamp;
	bool   lte_u_active;
	chanspec_t chanspec;
} lte_u_scan_status_t;

typedef struct {
	uint8  lte_u_event_type;
	uint32 data_len;
	uint8  data[];
} lte_u_event_t;

enum {
	LTE_U_EVENT_SCAN_STATUS      = 0x1,
	LTE_U_EVENT_SCAN_ABORT       = 0x2,
	LTE_U_EVENT_IQ_CAPTURE       = 0x3
};

enum {
	LTE_U_SCAN_ABORT_CMD            = 0x1,
	LTE_U_SCAN_ABORT_WL_DOWN        = 0x2,
	LTE_U_SCAN_ABORT_SCAN_DISABLE   = 0x3,
	LTE_U_SCAN_ABORT_NOT_SUPPORTED  = 0x4,
	LTE_U_SCAN_ABORT_BW_CHANGED     = 0x5,
	LTE_U_SCAN_FINISHED             = 0x6
};

#define LTE_U_ACPHY_LNA_COUNT        8
#define LTE_U_ACPHY_MIXTIA_COUNT     10
#define LTE_U_ACPHY_LNA_ROUT_COUNT   16
#define LTE_U_LNA_ROUT_LUT_CNT       7
typedef struct {
	int16 valid;
	int8 lna1[LTE_U_ACPHY_LNA_COUNT];
	int8 lna2[LTE_U_ACPHY_LNA_COUNT];
	int8 mixtia[LTE_U_ACPHY_MIXTIA_COUNT];
	int8 lna_rout[LTE_U_ACPHY_LNA_ROUT_COUNT];
	uint8 lna_rout_lut[LTE_U_LNA_ROUT_LUT_CNT];
	int8 offset;
	int8 rxloss;
	int8 elna;
} lte_u_gain_table_t;

typedef struct {
	uint16 code[MAX_CHANSPECS];
} lte_u_gain_t;

#define MESSAGE_TYPE_VASIP_IQEVT1 1
#define MESSAGE_TYPE_VASIP_IQEVT2 2
#define LTE_U
typedef struct {
	uint32      message_type;
	uint32      size_bytes;
	uint16      corerev;
	uint16      unit;
	uint32      timestamp;
	uint16      seqno;
	chanspec_t  chanspec;
	uint32      data_bytes;
} lte_u_iqdata_header_t;

#endif /* _wl_airiq_if_h_ */
