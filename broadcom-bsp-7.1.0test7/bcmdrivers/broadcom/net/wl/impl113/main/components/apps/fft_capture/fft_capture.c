/*
 * Broadcom - FFT Capture App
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 * $Id: $
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define TYPEDEF_FLOAT_T
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <linux/ethtool.h>
#include <linux/sockios.h>
#include <linux/if.h>
#include <wlutils.h>
#include <wlioctl.h>
#include <bcmutils.h>
#include <wlioctl_airiq.h>
#include <security_ipc.h>
#include "bcmevent.h"
#include <netinet/in.h>
#include <linux/if_packet.h>
#include <miniopt.h>
#include <errno.h>
#include <bcmendian.h>
#include <bcmnvram.h>
#include "kiss_fft.h"
#include "fft_ml.h"

#define PORT 16745
/* Must cover the largest FFT any supported bandwidth/binres combination can
 * produce - 160 MHz at binres 2 (78.125 kHz) needs 2048 bins - so this has
 * to stay in sync with MAX_FFT_BINS below. Otherwise send_FFT_data() silently
 * truncates the upper part of the spectrum before it ever reaches the wire.
 */
#define MAX_FFT_ARRAY_SIZE 2048  // Maximum possible size for fft_array
#define INF_ARRAY_SIZE 7

// Packet types
#define PACKET_TYPE_FFT_ARRAY 1
#define PACKET_TYPE_INF_ARRAY 2

// Packet header structure
typedef struct {
    int packet_type;     // 1 for fft_array, 2 for inf_array
    int fft_array_size;     // Number of elements in fft_array (0 for inf_array packets)
    int data_size;       // Size of the data in bytes
} PacketHeader;

// fft_array packet structure (variable size)
typedef struct {
    PacketHeader header;
    float start_freq;        // Frequency offset parameter
    float data[MAX_FFT_ARRAY_SIZE];           //array of FFT data to send
} fft_arrayPacket;

// inf_array packet structure (fixed size)
typedef struct {
    PacketHeader header;
    float data[INF_ARRAY_SIZE];
} inf_arrayPacket;

int fft_display_init();
int fft_display_socket;
int send_FFT_data(int socket, float *ChanPwr, uint32 nfft, float start_freq);
int send_inference_data(int socket, float *Inference);

#define PRINTF_EVENT(...) \
	do { \
		if (cfg_print_events) { \
			printf(__VA_ARGS__); \
		} \
	} while (0)

#define PRINTF_VERBOSE(...) \
	do { \
		if (cfg_verbose) { \
			printf(__VA_ARGS__); \
		} \
	} while (0)

/* Size of the mask for WL radio */
#define AIRIQ_WL_EVENTING_MASK_ON_WL_LEN \
	MAX(WL_EVENTING_MASK_LEN, (ROUNDUP(WLC_E_LAST, NBBY)/NBBY))

/* Size of the mask for AUX radio */
#define WLC_E_AIRIQ_EVENT_ON_AUX	214
#define WLC_E_LAST_ON_AUX		215

#define AIRIQ_WL_EVENTING_MASK_ON_AUX_LEN \
	MAX(WL_EVENTING_MASK_LEN, (ROUNDUP(WLC_E_LAST_ON_AUX, NBBY)/NBBY))

/* Determine a common size based on the max, as API can provide a longer-than-needed mask */
#define AIRIQ_WL_EVENTING_MASK_LEN \
	MAX(AIRIQ_WL_EVENTING_MASK_ON_WL_LEN, AIRIQ_WL_EVENTING_MASK_ON_AUX_LEN)

/* definitions used by kissfft
 * FFT sizes for different bandwidths at 312.5 kHz resolution:
 *   20 MHz: 64 bins, 40 MHz: 128 bins, 80 MHz: 256 bins, 160 MHz: 512 bins
 * For higher resolutions (156.25 kHz, 78.125 kHz), we zero-pad and compute
 * 2x or 4x larger FFTs respectively.
 */
enum {
	FFT_64 = 0,    /* 20 MHz @ 312.5 kHz */
	FFT_128,       /* 40 MHz @ 312.5 kHz, or 20 MHz @ 156.25 kHz */
	FFT_256,       /* 80 MHz @ 312.5 kHz, or 40 MHz @ 156.25 kHz, or 20 MHz @ 78.125 kHz */
	FFT_512,       /* 160 MHz @ 312.5 kHz, or 80 MHz @ 156.25 kHz, or 40 MHz @ 78.125 kHz */
	FFT_1024,      /* 160 MHz @ 156.25 kHz, or 80 MHz @ 78.125 kHz */
	FFT_2048,      /* 160 MHz @ 78.125 kHz */
	NUM_FFT,
};
uint16 nfft_sizes[NUM_FFT] = { 64, 128, 256, 512, 1024, 2048 };

#define MAX_FFT_BINS 2048

/* The FFT input is down-scaled by 2^shift_in to fit the fixed-point FFT. Rather
 * than restoring that scale on the (int16) FFT output - which would clip strong
 * signals - the shift_in exponent is carried from CreateFFTMsgFromIQPHYData() to
 * ProcessFFT() in the spare header field and applied there as a dB offset. These
 * accessors keep that storage detail out of the FFT/power code. (kiss_fft's own
 * 1/nfft output scaling is intentionally left in place - see
 * CreateFFTMsgFromIQPHYData().)
 */
#define AIRIQ_FFT_SET_SHIFT(hdr, shift)  ((hdr)->__pad[0] = (uint16)(shift))
#define AIRIQ_FFT_GET_SHIFT(hdr)         ((hdr)->__pad[0])
/* Power-domain (dB) equivalent of the carried shift: 10*log10((2^shift)^2). */
#define AIRIQ_FFT_SHIFT_DB(hdr)          (20.0 * (double)AIRIQ_FFT_GET_SHIFT(hdr) * log10(2.0))

static kiss_fft_cfg    kfc[NUM_FFT];
static kiss_fft_cpx    kfft_x[MAX_FFT_BINS]; /* Time-domain waveform buffer */
static kiss_fft_cpx    kfft_X[MAX_FFT_BINS]; /* Frequency-domain FFT output buffer */
static int8_t    output_buf[16384]; /* output fft buffer - increased for larger FFTs */

/* FFT bin resolution enum (application-level, not sent to driver) */
enum {
	AIRIQ_BINRES_312KHZ  = 0,  /* 312.5 kHz per bin (default) */
	AIRIQ_BINRES_156KHZ  = 1,  /* 156.25 kHz per bin */
	AIRIQ_BINRES_78KHZ   = 2   /* 78.125 kHz per bin */
};
#define AIRIQ_BINRES_MAX  AIRIQ_BINRES_78KHZ
/* Number of samples (relative to the base sample count of the bandwidth) needed for a bin
 * resolution: 1x for 312.5 kHz, 2x for 156.25 kHz, 4x for 78.125 kHz.
 */
#define AIRIQ_BINRES_MULT(binres) \
	(((binres) == AIRIQ_BINRES_156KHZ) ? 2 : ((binres) == AIRIQ_BINRES_78KHZ) ? 4 : 1)

/* Current bin resolution setting (0=312.5kHz, 1=156.25kHz, 2=78.125kHz) */
static int cfg_binres_mode = AIRIQ_BINRES_312KHZ;

/* HannWindow is used for windowing FFT data.
 * The array contains 128 elements representing the first half of the Hann window.
 * The second half is applied by mirroring these values in the loop.
 * Values are scaled Hann window: w[n] = 128 * (1 - cos(2*pi*n/255))
 */
static int16 HannWindow[128] = {
	/* 0-63 */
	0,   0,   0,    0,    1,    1,    1,    2,    2,    3,    4,    5,    6,
	7,   8,   9,   10,
	11,  12,  14,   15,   17,   18,   20,   22,   24,   25,   27,   29,
	31,  33,  36,   38,   40,   42,   45,   47,   50,   52,   55,   57,
	60,  63,  65,   68,   71,   74,   77,   80,   82,   85,   88,   91,
	94,  98,  101,  104,  107,  110,  113,  116,  119,  122,
	/* 64-127 */
	126, 129, 132,  135,  138,  141,  145,  148,  151,  154,
	157, 160, 163,  166,  169,  172,  175,  178,  181,  184,
	186, 189, 192,  195,  197,  200,  203,  205,  208,  210,
	212, 215, 217,  219,  222,  224,  226,  228,  230,  232,
	233, 235, 237,  238,  240,  242,  243,  244,  246,  247,
	248, 249, 250,  251,  252,  253,  253,  254,  254,  255,
	255, 256, 256,  256,  256
};
uint32 gFFTCpxCount  = 0;
uint32 gFFTCpxBytes  = 0;
atomic_uint gTerminate = 0;  /* Thread-safe termination flag */
FILE   *gFFTCpxFile   = NULL;
int     gMainFlags = 0x0;

#define PHYMODE_3x3_1x1            31

#define MAX_IF                     3
char cfg_ifname[MAX_IF][IFNAMSIZ];
int  cfg_ifcount      = 0;
int  cfg_2gidx        = 0;
int  cfg_5gidx        = 0;
int  cfg_6gidx        = 0;
bool cfg_verbose      = 0;
int  cfg_print_events = 0;
int  cfg_fft_display = 0;
int  cfg_fft_display_interval_ms = 1;  /* Min timestamp gap between displayed FFTs */
double cfg_bin_res_mhz = 0.3125;  /* Default FFT bin resolution: 312.5 kHz */
atomic_bool checkchan = FALSE;  /* Thread-safe channel change flag */

/* Helper function to get bin resolution in MHz based on enum value */
static inline double get_bin_res_mhz(int binRes)
{
	switch (binRes) {
	case AIRIQ_BINRES_156KHZ:
		return 0.15625;  /* 156.25 kHz */
	case AIRIQ_BINRES_78KHZ:
		return 0.078125; /* 78.125 kHz */
	case AIRIQ_BINRES_312KHZ:
	default:
		return 0.3125;   /* 312.5 kHz (default) */
	}
}

/*socket for receiving FFT data */
int            airiqfd;
/* airiqfd is a PF_PACKET/SOCK_RAW socket, so an oversized frame is silently
 * truncated by recv() rather than split across calls. Must be large enough
 * for the worst case: 160 MHz at binres 2 (78.125 kHz) is 2048 bins, i.e.
 * 2048 * sizeof(fft_cpx) = 8192 bytes of FFT data alone, plus the
 * bcm_event_t/airiq_event_t/airiq_fftdata_header_t overhead in front of it.
 */
#define WL_EVENTS_BUFFER_SIZE 16384
uint8      wlifMsgdata[WL_EVENTS_BUFFER_SIZE];

uint8 event_msgs_ext_buf[WLC_IOCTL_MAXLEN];

#ifdef FFT_ML_BUILD

typedef struct fft_ml_info {
	void		*ml;
	ml_tensor_t	in;
	ml_tensor_t	out;
	uint32		fft_idx;
	uint8		bin_count;
	chanspec_t      chanspec;
	float		fft[64][MAX_FFT_BINS];

#ifdef FFT_ML_TEST
	float ml_test_input[64][64];
#endif /* FFT_ML_TEST */
} fft_ml_info_t;

fft_ml_info_t g_ml;
#endif /* FFT_ML_BUILD */

/*  */
/* Type definitions */
/*  */

#define CNAME(X) .code = X, .codeName = # X

typedef struct {
	uint16 longdwell;
	uint16 longfftcnt;
	uint16 shortdwell;
	uint16 shortfftcnt;
	int        band;
	int        aband;
	int        bband;
	int        band6;
	int        scan_chanspec;
	int        core;
	int        phy_mode;
	int        bw;
	uint16 capture_interval;
	int        scan80only;
	chanspec_t chanspec3x3;
	wlc_rev_info_t revinfo;
} airiq_scan_specs_t;

typedef struct {
	char           ifname[32];
	struct ifreq   if_req;
	wlc_rev_info_t revinfo;
	int            dwell_time;
	int            wlband;
	int            aband;
	int            bband;
	int            band6;
	int            capture_time;
	int            scan_chanspec;
	int            homescan;
	int            core;
	int            phy_mode;
	int            capture_interval;
	int            airiq_sampSize;  /* Sample size: -1=not set, 0=8-bit, 1=10-bit,
	                                 * 2=12-bit, 3=16-bit */
	int            airiq_blkSize;   /* Block size: -1=not set, 0=128, 1=256, 2=512, 3=1024 samples */
	int            airiq_blkNum;    /* Number of blocks: -1=not set, 1-1024 */
	int            airiq_binRes;    /* FFT bin resolution: -1=not set, 0=312.5kHz,
	                                 * 1=156.25kHz, 2=78.125kHz */
} airiq_scan_req_t;

/*  */
/* Global variables */
/*  */

#define MAX_SCAN_CHAN_COUNT 14
typedef struct {
	int count;
	int chan3x3;
	chanspec_t channels[MAX_SCAN_CHAN_COUNT];
} scan_chan_t;

#define CHANNELS_24GHZ_40MHZ_COUNT     4

// 2Ghz only macro
#define BW20(channel)  CHBW_CHSPEC(WL_CHANSPEC_BW_20, (channel), WL_CHANSPEC_BAND_2G)
#define BW40(channel)  CHBW_CHSPEC(WL_CHANSPEC_BW_40, (channel), WL_CHANSPEC_BAND_2G)
#define BW80(channel)  CHBW_CHSPEC(WL_CHANSPEC_BW_80, (channel), WL_CHANSPEC_BAND_2G)

scan_chan_t chan_lut_24GHz_40MHz_rev65[] = {
	{
		/* 3/40 = 1L/5U */
		.count = 3,
		.chan3x3 = 3,
		.channels = {BW40(3), BW40(9), BW40(14)}
	},
	{
		/* 4/40 = 2L/6U */
		.count = 4,
		.chan3x3 = 4,
		.channels = {BW40(15), BW40(4), BW40(11), BW40(14)}
	},
	{
		/* 5/40 = 3L/7U */
		.count = 4,
		.chan3x3 = 5,
		.channels = {BW40(15), BW40(5), BW40(11), BW40(14)}
	},
	{
		/* 6/40 = 4L/8U */
		.count = 4,
		.chan3x3 = 6,
		.channels = {BW40(1), BW40(6), BW40(11), BW40(14)}
	},
	{
		/* 7/40 = 5L/9U */
		.count = 4,
		.chan3x3 = 7,
		.channels = {BW40(2), BW40(7), BW40(12), BW40(14)}
	},
	{
		/* 8/40 = 6L/10U */
		.count = 3,
		.chan3x3 = 8,
		.channels = {BW40(3), BW40(8), BW40(14)}
	},
	{
		/* 9/40 = 7L/11U */
		.count = 3,
		.chan3x3 = 9,
		.channels = {BW40(3), BW40(9), BW40(14)}
	},
	{
		/* 10/40 = 8L/12U */
		.count = 3,
		.chan3x3 = 10,
		.channels = {BW40(3), BW40(10), BW40(14)}
	},
	{
		/* 11/40 = 9L/13U */
		.count = 3,
		.chan3x3 = 11,
		.channels = {BW40(3), BW40(6), BW40(11)}
	},
	{
		/* NULL termination */
		.count = 0,
		.chan3x3 = 0,
		.channels = {0}
	}
};

/* 43684 supports different bw on +1 chain and 3x3 chain */
/* To prevent jamming the 3x3 fc should not be inside bandwidth of +1 */
scan_chan_t chan_lut_24GHz_40MHz_rev128[] = {
	{
		/* 3/40 = 1L/5U */
		.count = 2,
		.chan3x3 = 3,
		.channels = {BW80(3), BW80(14)}
	},
	{
		/* 4/40 = 2L/6U */
		.count = 2,
		.chan3x3 = 4,
		.channels = {BW80(4), BW80(14)}
	},
	{
		/* 5/40 = 3L/7U */
		.count = 2,
		.chan3x3 = 5,
		.channels = {BW80(5), BW80(14)}
	},
	{
		/* 6/40 = 4L/8U */
		.count = 2,
		.chan3x3 = 6,
		.channels = {BW80(6), BW80(14)}
	},
	{
		/* 7/40 = 5L/9U */
		.count = 2,
		.chan3x3 = 7,
		.channels = {BW80(7), BW20(14)}
	},
	{
		/* 8/40 = 6L/10U */
		.count = 2,
		.chan3x3 = 8,
		.channels = {BW20(1), BW80(8)}
	},
	{
		/* 9/40 = 7L/11U */
		.count = 2,
		.chan3x3 = 9,
		.channels = {BW20(1), BW80(9)}
	},
	{
		/* 10/40 = 8L/12U */
		.count = 2,
		.chan3x3 = 10,
		.channels = {BW40(1), BW80(10)}
	},
	{
		/* 11/40 = 9L/13U */
		.count = 2,
		.chan3x3 = 11,
		.channels = {BW20(1), BW80(11)}
	},
	{
		/* NULL termination */
		.count = 0,
		.chan3x3 = 0,
		.channels = {0}
	}
};

scan_chan_t chan_lut_24GHz_20MHz_rev65[] = {
	{
		/* 1/20  */
		.count = 12,
		.chan3x3 = 1,
		.channels = {BW20(1), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 2/20  */
		.count = 12,
		.chan3x3 = 2,
		.channels = {BW20(15), BW20(2), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 3/20  */
		.count = 11,
		.chan3x3 = 3,
		.channels = {BW20(15), BW20(3), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 4/20  */
		.count = 10,
		.chan3x3 = 4,
		.channels = {BW20(1), BW20(4), BW20(7), BW20(8), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 5/20  */
		.count = 10,
		.chan3x3 = 5,
		.channels = {BW20(1), BW20(2), BW20(5), BW20(8), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 6/20  */
		.count = 10,
		.chan3x3 = 6,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(6), BW20(9), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 7/20  */
		.count = 10,
		.chan3x3 = 7,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(7), BW20(10),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 8/20  */
		.count = 10,
		.chan3x3 = 8,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(8),
				BW20(11), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 9/20  */
		.count = 10,
		.chan3x3 = 9,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(9), BW20(12), BW20(13), BW20(14) }
	},
	{
		/* 10/20  */
		.count = 10,
		.chan3x3 = 10,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(10), BW20(13), BW20(14) }
	},
	{
		/* 11/20  */
		.count = 10,
		.chan3x3 = 11,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(11), BW20(14) }
	},
	{
		/* 12/20  */
		.count = 10,
		.chan3x3 = 12,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(12) }
	},
	{
		/* 13/20  */
		.count = 11,
		.chan3x3 = 13,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(10), BW20(13) }
	},
	{
		/* 14/20  */
		.count = 12,
		.chan3x3 = 14,
		.channels = {BW20(1), BW20(2), BW20(3), BW20(4), BW20(5), BW20(6),
				BW20(7), BW20(8), BW20(9), BW20(10), BW20(11), BW20(14) }
	},

	{
		/* NULL termination */
		.count = 0,
		.chan3x3 = 0,
		.channels = {0}
	}
};

/* 43684 supports different bw on +1 chain and 3x3 chain */
/* To prevent jamming the 3x3 fc should not be inside bandwidth of +1 */
scan_chan_t chan_lut_24GHz_20MHz_rev128[] = {
	{
		/* 1/20  */
		.count = 2,
		.chan3x3 = 1,
		.channels = {BW20(1), BW80(11)}
	},
	{
		/* 2/20  */
		.count = 2,
		.chan3x3 = 2,
		.channels = {BW40(2), BW80(13)}
	},
	{
		/* 3/20  */
		.count = 2,
		.chan3x3 = 3,
		.channels = {BW80(3), BW80(14)}
	},
	{
		/* 4/20  */
		.count = 2,
		.chan3x3 = 4,
		.channels = {BW80(4), BW80(14)}
	},
	{
		/* 5/20  */
		.count = 2,
		.chan3x3 = 5,
		.channels = {BW80(5), BW80(14)}
	},
	{
		/* 6/20  */
		.count = 2,
		.chan3x3 = 6,
		.channels = {BW80(6), BW80(14)}
	},
	{
		/* 7/20  */
		.count = 2,
		.chan3x3 = 7,
		.channels = {BW80(7), BW20(14)}
	},
	{
		/* 8/20  */
		.count = 3,
		.chan3x3 = 8,
		.channels = {BW20(1), BW80(8), BW20(14)}
	},
	{
		/* 9/20  */
		.count = 2,
		.chan3x3 = 9,
		.channels = {BW20(1), BW80(9)}
	},
	{
		/* 10/20  */
		.count = 2,
		.chan3x3 = 10,
		.channels = {BW20(1), BW80(10)}
	},
	{
		/* 11/20  */
		.count = 2,
		.chan3x3 = 11,
		.channels = {BW20(1), BW80(11)}
	},
	{
		/* 12/20  */
		.count = 2,
		.chan3x3 = 12,
		.channels = {BW40(1), BW80(12)}
	},
	{
		/* 13/20  */
		.count = 2,
		.chan3x3 = 13,
		.channels = {BW40(1), BW80(13)}
	},
	{
		/* 14/20  */
		.count = 2,
		.chan3x3 = 14,
		.channels = {BW80(3), BW80(14)}
	},
	{
		/* NULL termination */
		.count = 0,
		.chan3x3 = 0,
		.channels = {0}
	}
};

const scan_chan_t *lookup_24GHz_scan(int chan, int corerev, int bw)
{
	int i = 0;
	scan_chan_t  (*chan_lut_24GHz_ptr)[];

	if ((corerev < 128) && (bw == WL_CHANSPEC_BW_20))
		chan_lut_24GHz_ptr = &chan_lut_24GHz_20MHz_rev65;
	else if ((corerev < 128) && (bw == WL_CHANSPEC_BW_40))
		chan_lut_24GHz_ptr = &chan_lut_24GHz_40MHz_rev65;
	else if ((corerev >= 128) && (bw == WL_CHANSPEC_BW_20))
		chan_lut_24GHz_ptr = &chan_lut_24GHz_20MHz_rev128;
	else if ((corerev >= 128) && (bw == WL_CHANSPEC_BW_40))
		chan_lut_24GHz_ptr = &chan_lut_24GHz_40MHz_rev128;
	else // Default
		chan_lut_24GHz_ptr = &chan_lut_24GHz_20MHz_rev128;

	/* 0 terminated list */
	while ((*chan_lut_24GHz_ptr)[i].count) {
		if ((*chan_lut_24GHz_ptr)[i].chan3x3 == chan) {
			return &((*chan_lut_24GHz_ptr)[i]);
		}
		i++;
	}
	return NULL;
}

/* Scanning conditions */
enum {
	SCAN_STATUS_IDLE = 0,
	SCAN_STATUS_COMPLETE = 1,
	SCAN_STATUS_FAIL = 2
};

int gScanStatus = SCAN_STATUS_IDLE;

pthread_cond_t  gScanCond;
pthread_mutex_t gScanMutex;

/*  */
/* Function Prototypes */
/*  */
void StartFFTMainThread(void);
void* WaitFFTEventThread(void *main_flags);

void Usage(void)
{
	printf("\n");
	printf("Usage:\n\n");
	printf("   fft_capture [-i [INTERFACE_NAME]] [-p [IPADDR]] [-h] [-help]\n\n");
	printf("if there are no extra arguments after -i  [INTERFACE_NAME]] and\n");
	printf("For single radio interface \n");
	printf("-v                  Enable verbose output\n");
	printf("-print_events       Enable printing of event data\n");
	printf("-i [INTERFACE_NAME] Specify interface name. The default\n");
	printf("                    interface used is the first 11AC interface \n");
	printf("-d [DWELL TIME]     Set the dwell time to be used for user-controlled scanning\n");
	printf("                    Units: Milliseconds. Default value: 1000 ms.\n");
	printf("                    Acceptable values: 400 - 1000 ms\n");
	printf("-c [CAPTURE_TIME]   Set the capture time t for user-controlled scanning\n");
	printf("                    Units: Milliseconds. Default value: 0 ms.\n");
	printf("                    Acceptable values: 0 - 50 ms\n");
	printf("-int [CAPTURE_INTERVAL]  FFT capture interval  for user-controlled scanning\n");
	printf("                    Units: Microseconds. Default value: 100 us.\n");
	printf("                    Acceptable values: 50 - 500 us\n");
	printf("-b                  force the radio interface to 2.4GHz scanning only. \n");
	printf("-a                  force the radio interface to 5GHz scanning only. \n");
	printf("-6                  force the radio interface to 6GHz scanning only. \n");
	printf("-ch                 specify a single scan channel in the 5GHz band\n");
	printf("-home               specify a single scan channel on the home channel. \n");
	printf("-core               specify the core to use for the scan\n");
	printf("-phy_mode           specify the PHY mode to use for the scan main or plus1\n");
	printf("-binres [VALUE]     FFT bin resolution. 0=312.5kHz (default), 1=156.25kHz, 2=78.125kHz\n");
	printf("                    Higher resolution automatically sets blkSize/blkNum for more samples.\n");
	printf("-sampsize [VALUE]   Sample size: 0=8-bit, 1=10-bit, 2=12-bit, 3=16-bit (default)\n");
	printf("-blksize [VALUE]    Samples per block: 0=128, 1=256, 2=512, 3=1024 (default)\n");
	printf("-blknum [VALUE]     Number of blocks: 1-1024 (default 1)\n");
	printf("-h or -help         Display the command line help text.\n");
	printf("-log <filename>     Log raw FFT data to a file. filename without extension.\n");
	printf("-fft_display [INTERVAL_MS]  Enable sending FFTs to the display viewer, at most\n");
	printf("                    one every INTERVAL_MS milliseconds. Default: 1 ms.\n");

	printf("\n");
	printf("Examples:\n");
	printf("1. Scan both 2.4GHz and 5GHz band on single radio\n");
	printf("dwell time: default; capture time: default; capture interval: default\n");
	printf("    <fft_capture -i eth2>\n\n");
	printf("2. Scan only 2.4GHz band on single radio\n");
	printf("dwell time: 1000ms; capture time: 10ms; capture interval: 200us\n");
	printf("    <fft_capture -i eth2 -b -d 1000 -c 10 -int 200>\n\n");
	printf("3. Scan only 5GHz band on single radio\n");
	printf("dwell time: 1000ms; capture time: 10ms; capture interval: default\n");
	printf("    <fft_capture -i eth2 -a -d 1000 -c 10>\n\n");
	printf("4. Scan only 5GHz home channel on single radio\n");
	printf("dwell time: 1000ms; capture time: 10ms; capture interval: default\n");
	printf("    <fft_capture -i eth2 -d 1000 -c 10  -home>\n\n");
	printf("5. Scan 5GHz channel 36 on single radio\n");
	printf("dwell time: 1000ms; capture time: 10ms; capture interval: default\n");
	printf("    <fft_capture -i eth2 -d 1000 -c 10 -a -ch 36>\n\n");
	printf("6. Scan 6GHz band on single radio\n");
	printf("    <fft_capture -i wl1 -v -print_events -phy_mode 4x4 -6>\n\n");
	printf("7. Scan 6GHz band home channel on single radio\n");
	printf("    <fft_capture -i wl1 -v -print_events -phy_mode 4x4 -home>\n\n");

	printf("\n\nFor multiple radio interfaces \n");
	printf("-i [2.4GHZ_RADIO] -i [5GHZ_RADIO]               "
			"Specify interface name. The first radio\n");
	printf("                                                "
			"specified is the 2.4GHz radio and the second is 5GHz radio \n");
	printf("-d [2.4GHZ_DWELL_TIME] -d [5GHZ_DWELL_TIME]     "
			"Set the dwell time to be used for each radio I/F\n");
	printf("                                                "
			"Units: Milliseconds. Default value: 1000 ms.\n");
	printf("-c [2.4GHZ_CAPTURE_TIME] -c [5GHZ_CAPTURE_TIME] "
			"Set the capture time to be used for each radio I/F\n");
	printf("                                                "
			"Units: Milliseconds. Default value: 0 ms.\n");
	printf("-int [2.4GHZ_CAPTURE_INTERVAL] -int [5GHZ_CAPTURE_INTERVAL] "
			"Set the capture time to be used for each radio I/F\n");
	printf("                                                "
			"Units: Microseconds. Default value: 100 us.\n");
	printf("-ch                                             "
			"Used to specify a single scan channel in the 5GHz band\n");
	printf("-home                                           "
			"Used to scan ONLY the home channel. \n");
	printf("-p [IPADDR]                                     "
			"Set the IP address of airiq_service server. The default\n");
	printf("                                                "
			"to 127.0.0.1 for local connection\n");
	printf("-h or -help                                     "
			"Display the command line help text.\n");
	printf("\n");
	printf("Examples:\n");
	printf("1. Scan 2.4GHz on first radio and 5GHz on second radio\n");
	printf("dwell time: default; capture time: default; capture interval: default\n");
	printf("    <fft_capture -i eth2 -i eth3>\n\n");
	printf("2. Scan 2.4GHz on first radio and 5GHz on second radio\n");
	printf("dwell time: 1000ms (eth2) 5000ms (eth3); "
			"capture time: 10ms; capture interval 200us\n");
	printf("    <fft_capture -i eth2 -d 1000 -c 10 -int 200 -i eth3 "
			"-d 5000 -c 10 -int 200>\n\n");
	printf("3. Scan 2.4GHz on first radio and 5GHz home channel on second radio\n");
	printf("dwell time: 1000ms (eth2) 1000ms (eth3); capture time: 10ms;"
			" capture interval: default\n");
	printf("    <fft_capture -i eth2 -d 1000 -c 10 -i eth3 -d 1000 -c 10 -home>\n\n");
	printf("4. Scan 2.4GHs on first radio and 5GHz channel 36 on second radio\n");
	printf("dwell time: 1000ms (eth2) 2000ms (eth3); capture time: 10ms;"
			" capture interval: default\n");
	printf("    <fft_capture -i eth2 -d 1000 -c 10 -i eth3 -d 2000"
			" -c 10 -ch 36>\n\n");
}

void catch_signal(int sig_num)
{
	unsigned int current = atomic_load(&gTerminate);
	if (current != 0) {
		return;
	}

	switch (sig_num) {
	case SIGINT:
		atomic_fetch_add(&gTerminate, 1);
		break;
	case SIGTERM:
		atomic_fetch_add(&gTerminate, 1);
		break;
	default:
		break;
	}

	current = atomic_load(&gTerminate);
	if (current != 0) {
		if (gFFTCpxFile) {
			fclose(gFFTCpxFile);
			gFFTCpxFile = NULL;
		}
	}
}

const unsigned char bcm_ctype[256];
/* #define bcm_ismask_local(x)   ((0xff & x)) */
#define _BCM_S       0x20    /* white space (space/lf/tab) */
/* #define bcm_isspace_local(c)  (bcm_ismask_local(c) == _BCM_S) */
#define DEV_TYPE_LEN 3

int FindDefaultInterface()
{
	char         proc_net_dev[] = "/proc/net/dev";
	FILE        *fp;
	char         buf[1000], *c, *name;
	char         dev_type[DEV_TYPE_LEN];
	int          status;
	struct ifreq ifr;
	char        *ifname = cfg_ifname[0];

	ifname[0] = '\0';

	if (!(fp = fopen(proc_net_dev, "r"))) {
		return BCME_ERROR;
	}

	/* eat first two lines */
	if (!fgets(buf, sizeof(buf), fp) ||
	    !fgets(buf, sizeof(buf), fp)) {
		fclose(fp);
		return BCME_ERROR;
	}

	while (fgets(buf, sizeof(buf), fp)) {
		c = buf;
		while (bcm_isspace(*c)) {
			c++;
		}
		if (!(name = strsep(&c, ":"))) {
			continue;
		}

		strlcpy(ifname, name, IFNAMSIZ-1);
		ifname[IFNAMSIZ-1] = '\0'; // null terminate
		strlcpy(ifr.ifr_name, name, IFNAMSIZ-1);
		ifr.ifr_name[IFNAMSIZ-1] = '\0'; // null terminate

		if (wl_get_dev_type(name, dev_type, DEV_TYPE_LEN) >= 0 &&
		    !strncmp(dev_type, "wl", 2)) {

			if (wl_probe(name) == 0) {
				break;
			}
		}
		ifname[0] = '\0';
	}
	if (ifname[0] == '\0') {
		status = BCME_ERROR;
	} else {
		status = BCME_OK;
	}
	fclose(fp);
	return status;
}

void OpenDumpFiles(char *filename, FILE **FFTCpxFile)
{
	char *fname;
	int   len;

	len   = strnlen(filename, 255) + 8;
	if (len == 8)
		return;

	fname = (char*)malloc(len);

	if (!fname) {
		fprintf(stderr, "Out of memory.\n");
		exit(-1);
	}

	snprintf(fname, len, "%s.fft", filename);

	/* FFT File */
	*FFTCpxFile = fopen(fname, "w");

	if (!*FFTCpxFile) {
		fprintf(stderr, "error opening %s for writing: %s\n", fname, strerror(errno));
		exit(-1);
	}
	printf("Opened %s for writing.\n", fname);
	free(fname);
}

void CloseDumpFiles(FILE *FFTFile)
{
	fclose(FFTFile);
}

int GetInterfaceBand(char *ifname)
{
	int band;
	int err;

	err = wl_ioctl(ifname, WLC_GET_BAND, &band, sizeof(band));

	if (err) {
		printf("%s: Could not get band for interface %s. err=%d\n",
		       __FUNCTION__, ifname, err);
		return -1;
	}

	return band;
}

int chan_overlap(int chan, int chan2, int bw)
{
	int upper, lower;
	/* If scan_chanspec center frequency overlaps with main chanspec,
	 * return true.
	 */
	switch (bw) {
		case WL_CHANSPEC_BW_20:
			bw = 2;
			break;
		case WL_CHANSPEC_BW_40:
			bw = 4;
			break;
		case WL_CHANSPEC_BW_80:
			bw = 8;
			break;
		default:
			fprintf(stderr, "%s: Invalid channel %d bw: 0x%x\n",
				__FUNCTION__, chan, bw);
			exit(-1);
	}

	upper = chan + bw;
	lower = chan - bw;

	if (chan2 >= lower && chan2 <= upper && chan != chan2) {
		return 1;
	}

	return 0;
}

void ConfigureSWSAScanParam3p1(airiq_config_t *pParam, airiq_scan_specs_t *scanspec)
{
	uint32 cnt = 0;
	uint32 i;
/*  */
	uint32 longdwell        = scanspec->longdwell;
	uint16 longfftcnt       = scanspec->longfftcnt;
	uint16 shortdwell       = scanspec->shortdwell;
	uint16 shortfftcnt      = scanspec->shortfftcnt;
	int        aband            = scanspec->aband;
	int        bband            = scanspec->bband;
	int        scan_chanspec    = scanspec->scan_chanspec;
	int        core             = scanspec->core;
	int        phy_mode         = scanspec->phy_mode;
	int        bw               = scanspec->bw;
	uint16 capture_interval = scanspec->capture_interval;
	int        scan80only       = scanspec->scan80only;
	chanspec_t chanspec3x3      = scanspec->chanspec3x3;
	int        chan3x3;
/*  */

	pParam->sweep_cnt = 1;
	pParam->start     = 1;

	chan3x3 = CHSPEC_CHANNEL(chanspec3x3);

	if (aband) {
		if (scan_chanspec) {
			pParam->chanspec_list[cnt]       = scan_chanspec;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else {
			if ((bw == WL_CHANSPEC_BW_80) || (scanspec->revinfo.corerev >= 128)) {
				/*43684 supports different bw on +1 chain and 3x3 chain. */
				/* So we do 80 Mhz scans on all 5G channels irrespective */
				/* of 3x3 bandwidth */

				pParam->chanspec_list[cnt]       = 42
					| WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 58
					  | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 106
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 122
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 138
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 155
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = longdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = longfftcnt;
				pParam->core_config[cnt]         = core;
				cnt++;

				if (phy_mode == PHYMODE_3x3_1x1) {
					pParam->chanspec_list[cnt] = 168
						 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				} else if (scan80only) {
					pParam->chanspec_list[cnt] = 165
						 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
				} else {
					pParam->chanspec_list[cnt] = 165
						 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
				}
				pParam->dwell_interval_ms[cnt]   = longdwell / 2;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = longfftcnt / 2;
				pParam->core_config[cnt]         = core;
				cnt++;
			} else if (bw == WL_CHANSPEC_BW_20) {
				/* 5GHz low 36,40,44,48,52,56,60,64 (8 channels)  --> 80ms */
				for (i = 36; i <= 64; i = i + 4) {
					pParam->chanspec_list[cnt]       = i
						   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
				/* 5GHz mid 100,104,108,112,116,120,124,128,132,136,140 */
				/* (11 channels) --> 110ms */
				for (i = 100; i <= 140; i = i + 4) {
					pParam->chanspec_list[cnt]       = i
					   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt;
					pParam->core_config[cnt]         = core;
					cnt++;
				}

				/* 5GHz high 148, 149, 152, 153, 156, 157, 160, 161, 164, */
				/* 165, 168, 170 (12 channels) --> 120ms */
				for (i = 149; i <= 165; i = i + 4) {
					uint tmp_i = i - 1;
					pParam->chanspec_list[cnt]       = tmp_i
					   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt * 2;
					pParam->core_config[cnt]         = core;
					cnt++;
					pParam->chanspec_list[cnt]       = i
					   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt * 2;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
				pParam->chanspec_list[cnt]       = 168
					   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt * 2;
				pParam->core_config[cnt]         = core;
				cnt++;

				pParam->chanspec_list[cnt]       = 170
					   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt * 2;
				pParam->core_config[cnt]         = core;
				cnt++;
			} else if (bw == WL_CHANSPEC_BW_40) {
				/* 5GHz low 38,46,54,62 (4 channels) --> 40ms */
				for (i = 38; i <= 62; i = i + 8) {
					pParam->chanspec_list[cnt]       = i
					   | WL_CHANSPEC_BW_40 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
				/* 5GHz mid 102,110,118,126,134,142 (6 channels) --> 60ms */
				for (i = 102; i <= 142; i = i + 8) {
					pParam->chanspec_list[cnt]       = i
					   | WL_CHANSPEC_BW_40 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
				/* 5GHz high 149,153,157,161,165 (5 channels) --> 50ms * 2 */
				for (i = 149; i <= 165; i = i + 4) {
					pParam->chanspec_list[cnt]       = i
					   | WL_CHANSPEC_BW_40 | WL_CHANSPEC_BAND_5G;
					pParam->dwell_interval_ms[cnt]   = shortdwell * 2;
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->capture_count[cnt]       = shortfftcnt * 4;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
			} else {
				printf("%s: Unknown bandwidth bw = 0x%x\n", __FUNCTION__, bw);
			}
		}
	}

	if (bband) {
		if (scan_chanspec) {
			pParam->chanspec_list[cnt]       = scan_chanspec;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else if ((chan3x3 > 14) && (scanspec->revinfo.corerev >= 128) &&
				(phy_mode == PHYMODE_3x3_1x1)) {
			/* if scanning 2G band on the 5G radio we dont need to care about */
			/* interference from 3x3 channel */
			pParam->chanspec_list[cnt]       = 7
				   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
			pParam->chanspec_list[cnt] = 14
			   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

		} else  if (bw == WL_CHANSPEC_BW_20) {
			if (phy_mode == PHYMODE_3x3_1x1) {
				/* setup scan channels so that the 3x3 is not */
				/* getting jammed from +1 chain */
				const scan_chan_t *s = lookup_24GHz_scan(chan3x3,
					scanspec->revinfo.corerev, bw);

				if (! s) {
					fprintf(stderr, "Can't determine scan for channel"
							" %d/40\n", chan3x3);
					exit(-1);
				}
				for (i = 0; i < s->count; i++) {
					pParam->chanspec_list[cnt]       = s->channels[i];
					if (CHSPEC_BW(s->channels[i])  ==  WL_CHANSPEC_BW_80) {
						pParam->dwell_interval_ms[cnt]   = longdwell*2;
						pParam->capture_count[cnt]       = longfftcnt;
					} else {
						pParam->dwell_interval_ms[cnt]   = shortdwell;
						pParam->capture_count[cnt]       = shortfftcnt * 2;
					}
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
			} else {
				/* wrong phy mode for this function */
				fprintf(stderr, "ConfigureSWSAScanParam3p1 called with "
					"phymode = %d/40\n", phy_mode);
				exit(-1);
			}
		} else if (bw == WL_CHANSPEC_BW_40) {
			if (phy_mode == PHYMODE_3x3_1x1) {
				/* setup scan channels so that the 3x3 is not getting */
				/*  jammed from +1 chain */
				const scan_chan_t *s = lookup_24GHz_scan(chan3x3,
					scanspec->revinfo.corerev, bw);

				if (! s) {
					fprintf(stderr, "Can't determine scan for "
						"channel %d/40\n", chan3x3);
					exit(-1);
				}
				for (i = 0; i < s->count; i++) {
					pParam->chanspec_list[cnt]       = s->channels[i];
					if (CHSPEC_BW(s->channels[i])  == WL_CHANSPEC_BW_80) {
						pParam->dwell_interval_ms[cnt]   = longdwell*2;
						pParam->capture_count[cnt]       = longfftcnt;
					} else {
						pParam->dwell_interval_ms[cnt]   = shortdwell;
						pParam->capture_count[cnt]       = shortfftcnt * 2;
					}
					pParam->capture_interval_us[cnt] = capture_interval;
					pParam->core_config[cnt]         = core;
					cnt++;
				}
			} else {
				/* wrong phy mode for this function */
				fprintf(stderr, "ConfigureSWSAScanParam3p1 called "
						"with phymode = %d/40\n", phy_mode);
				exit(-1);
			}
		} else if (bw == WL_CHANSPEC_BW_80) {
			pParam->chanspec_list[cnt]       = 7
				   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
			if ((phy_mode == PHYMODE_3x3_1x1) || scan80only) {
				pParam->chanspec_list[cnt] = 14
				   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			} else {
				pParam->chanspec_list[cnt] = 14
				   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_2G;
			}
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else {
			printf("%s: Unknown bandwidth bw = 0x%x\n", __FUNCTION__, bw);
		}
	}

	pParam->chanspec_cnt = cnt;
	pParam->phy_mode     = phy_mode;

	if (cfg_verbose) {
		char buf[CHANSPEC_STR_LEN];

		/* Dump */
		printf("%s: %3d chanspecs phy_mode = %d\n",
		       __FUNCTION__, pParam->chanspec_cnt, pParam->phy_mode);
		for (i = 0; i < pParam->chanspec_cnt; i++) {
			wf_chspec_ntoa(pParam->chanspec_list[i], buf);
			printf("%s[%4x] core %d dwell=%4d ms fft intvl=%4d usec capcnt=%4d\n",
			       buf, pParam->chanspec_list[i], pParam->core_config[i],
				pParam->dwell_interval_ms[i],
			       pParam->capture_interval_us[i], pParam->capture_count[i]);
		}
	}
}

void ConfigureSWSAScanParam(airiq_config_t *pParam, airiq_scan_specs_t *scanspec)
{
	uint32 cnt = 0;
	uint32 i;
/*  */
	int channels_24GHz_40MHz[CHANNELS_24GHZ_40MHZ_COUNT] = {3, 6, 9, 11};
	uint16 longdwell        = scanspec->longdwell;
	uint16 longfftcnt       = scanspec->longfftcnt;
	uint16 shortdwell       = scanspec->shortdwell;
	uint16 shortfftcnt      = scanspec->shortfftcnt;
	int        aband            = scanspec->aband;
	int        bband            = scanspec->bband;
	int        band6            = scanspec->band6;
	int        scan_chanspec    = scanspec->scan_chanspec;
	int        core             = scanspec->core;
	int        phy_mode         = scanspec->phy_mode;
	int        bw               = scanspec->bw;
	uint16 capture_interval = scanspec->capture_interval;
	int        scan80only       = scanspec->scan80only;
/*  */

	pParam->sweep_cnt = 1;
	pParam->start     = 1;

	if (aband) {
		if (scan_chanspec) {
			pParam->chanspec_list[cnt]       = scan_chanspec;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else {
			// force a band scan to 80Mhz only for 5G channels
			pParam->chanspec_list[cnt]       = 42
				  | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 58
				  | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 106
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 122
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 138
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 155
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt] = 165
				 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_5G;
			pParam->dwell_interval_ms[cnt]   = longdwell / 2;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt / 2;
			pParam->core_config[cnt]         = core;
			cnt++;

		}
	}

	if (bband) {
		if (scan_chanspec) {
			pParam->chanspec_list[cnt]       = scan_chanspec;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else  if (bw == WL_CHANSPEC_BW_20) {
			for (i = 1; i < 15; i++) {
				pParam->chanspec_list[cnt]       = i
				   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_2G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt * 2;
				pParam->core_config[cnt]         = core;
				cnt++;
			}
		} else if (bw == WL_CHANSPEC_BW_40) {
			// 4 channels {3,6,9,14};
			for (i = 0; i < CHANNELS_24GHZ_40MHZ_COUNT; i++) {
				pParam->chanspec_list[cnt] = channels_24GHz_40MHz[i]
					  | WL_CHANSPEC_BW_40 | WL_CHANSPEC_BAND_2G;
				pParam->dwell_interval_ms[cnt]   = shortdwell;
				pParam->capture_interval_us[cnt] = capture_interval;
				pParam->capture_count[cnt]       = shortfftcnt * 2;
				pParam->core_config[cnt]         = core;
				cnt++;
			}
		} else if (bw == WL_CHANSPEC_BW_80) {
			pParam->chanspec_list[cnt]       = 7
				   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			pParam->dwell_interval_ms[cnt]   = longdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = longfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			if (scan80only) {
				pParam->chanspec_list[cnt] = 14
				   | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_2G;
			} else {
				pParam->chanspec_list[cnt] = 14
				   | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_2G;
			}
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else {
			printf("%s: Unknown bandwidth bw = 0x%x\n", __FUNCTION__, bw);
		}
	}

	if (band6) {
		if (scan_chanspec) {
			pParam->chanspec_list[cnt]       = scan_chanspec;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		} else {
			// force a band scan to 80Mhz only for 6G channels
			pParam->chanspec_list[cnt]       = 2
				 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			// force a band scan to 80Mhz only for 6G channels
			pParam->chanspec_list[cnt]       = 7
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 23
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 39
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 55
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 71
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 87
					 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 103
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 119
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 135
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 151
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 167
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 183
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 199
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 215
				 | WL_CHANSPEC_BW_80 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 225
				 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 229
				 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;

			pParam->chanspec_list[cnt]       = 233
				 | WL_CHANSPEC_BW_20 | WL_CHANSPEC_BAND_6G;
			pParam->dwell_interval_ms[cnt]   = shortdwell;
			pParam->capture_interval_us[cnt] = capture_interval;
			pParam->capture_count[cnt]       = shortfftcnt;
			pParam->core_config[cnt]         = core;
			cnt++;
		}
	}

	pParam->chanspec_cnt = cnt;
	pParam->phy_mode     = phy_mode;

	if (cfg_verbose) {
		char buf[CHANSPEC_STR_LEN];
		/* Dump */
		printf("%s: %3d chanspecs phy_mode = %d\n",
		       __FUNCTION__, pParam->chanspec_cnt, pParam->phy_mode);
		for (i = 0; i < pParam->chanspec_cnt; i++) {
			wf_chspec_ntoa(pParam->chanspec_list[i], buf);
			printf("%s[%4x] core %d dwell=%4dms fft intvl=%4dusec capcnt=%4d\n",
			       buf, pParam->chanspec_list[i],
				pParam->core_config[i], pParam->dwell_interval_ms[i],
			       pParam->capture_interval_us[i], pParam->capture_count[i]);
		}
	}
}

/*  */
/* SetAiriqScanParams() sets the airiq_scan_params iovar */
/* with sample size, block size, and block number parameters */
/*  */
int SetAiriqScanParams(struct ifreq *if_req, int sampSize, int blkSize, int blkNum)
{
	int ret;
	airiq_scan_params_t params;
	char setBuf[256];

	/* Only set if all parameter is specified */
	if (sampSize < 0 || blkSize < 0 || blkNum < 0) {
		return 0;  /* Nothing to set */
	}

	bzero(&params, sizeof(params));

	/* Use provided values if set, otherwise leave as 0 (will use defaults in driver) */
	if (sampSize >= 0 && sampSize <= AIRIQ_SAMPSIZE_16BIT) {
		params.airiq_sampSize = (uint8)sampSize;
	}
	if (blkSize >= 0 && blkSize <= AIRIQ_SAMPS_PER_BLK_1024) {
		params.airiq_blkSize = (uint8)blkSize;
	}
	if (blkNum >= AIRIQ_BLKNUM_MIN && blkNum <= AIRIQ_BLKNUM_MAX) {
		params.airiq_blkNum = (uint16)blkNum;
	}

	ret = wl_iovar_setbuf(if_req->ifr_name, "airiq_scan_params", &params,
		sizeof(airiq_scan_params_t), &setBuf, sizeof(setBuf));
	if (ret) {
		fprintf(stderr, "%s: set airiq_scan_params failure: %d\n",
			__FUNCTION__, ret);
	} else {
		PRINTF_VERBOSE("%s: Set scan params: sampSize=%d blkSize=%d blkNum=%d\n",
			__FUNCTION__, params.airiq_sampSize, params.airiq_blkSize,
			params.airiq_blkNum);
	}

	return ret;
}

/*  */
/* AbortSwsaScan() demonstrates how to abort an ongoing */
/* airiq_scan. */
/*  */
int AbortSwsaScan(struct ifreq *if_req)
{
	int ret;

	ret = wl_iovar_setint(if_req->ifr_name, "airiq_scan_abort", 1);
	if (ret) {
		fprintf(stderr, "%s: set_buf airiq_scan abort failure.%d\n",
		        __FUNCTION__, ret);
	}

	return ret;
}

int DoSwsaScan(airiq_config_t *airiqScanConfig, struct ifreq *if_req,
		int homescan, wlc_rev_info_t revinfo, int sampSize, int blkSize, int blkNum,
		int binRes)
{
	/* binRes is handled locally for FFT calculation, not sent to driver */
	int             ret;
	struct timeval  tv0;
	struct timezone tz;
	struct timespec req;
	char            setBuf[2500];
	int             scancompleted;
	int             up;
	int             bcmerr;
	uint8 event_inds_mask[AIRIQ_WL_EVENTING_MASK_LEN];
	eventmsgs_ext_t *eventmask;
	uint8 buf_param[AIRIQ_WL_EVENTING_MASK_LEN+EVENTMSGS_EXT_STRUCT_SIZE];

	up            = 0;
	scancompleted = 0;
	gettimeofday(&tv0, &tz);

	/* Set scan params if specified */
	ret = SetAiriqScanParams(if_req, sampSize, blkSize, blkNum);
	if (ret) {
		fprintf(stderr, "%s: Failed to set scan params: %d - capture buffer too small "
			"or invalid params for the requested bandwidth/binres\n",
			__FUNCTION__, ret);
		exit(-1);
	}

	/* Set local bin resolution for FFT calculation (not sent to driver) */
	if (binRes >= 0 && binRes <= AIRIQ_BINRES_MAX) {
		cfg_bin_res_mhz = get_bin_res_mhz(binRes);
		cfg_binres_mode = binRes;
	}

	/* Event-driven approach: Wait for the scan-complete event */
	ret = pthread_mutex_lock(&gScanMutex);
	if (ret) {
		fprintf(stderr, "%s: mutex lock failed err=%d\n",
		        __FUNCTION__, ret);
		exit(-1);
	}

	/* Test if radio is up */
	ret = wl_ioctl(if_req->ifr_name, WLC_GET_UP, &up, sizeof(int));
	if (ret) {
		fprintf(stderr, "%s: iovar failed getting 'up' status %d. up=%d\n",
		        __FUNCTION__, ret, up);
		exit(-1);
	}

	/* get current bitvec mask value */
	memset(buf_param, 0, sizeof(buf_param));
	eventmask = (eventmsgs_ext_t*)buf_param;
	eventmask->ver = EVENTMSGS_VER;
	eventmask->command = EVENTMSGS_SET_MASK;
	eventmask->len = AIRIQ_WL_EVENTING_MASK_LEN;
	if (wl_iovar_getbuf(if_req->ifr_name, "event_msgs_ext",
		(void *)buf_param, EVENTMSGS_EXT_STRUCT_SIZE,
		(void *)event_msgs_ext_buf, sizeof(event_msgs_ext_buf))) {
		printf("%s: Error setting event_msgs mask\n", __FUNCTION__);
		exit(-1);
	}
	memset(event_inds_mask, '\0', AIRIQ_WL_EVENTING_MASK_LEN);
	eventmask = (eventmsgs_ext_t *)event_msgs_ext_buf;
	memcpy(event_inds_mask, eventmask->mask, eventmask->len);
	if (eventmask->maxgetsize == WL_EVENTING_MASK_EXT_LEN) {
		/* Querying WL radio */
		setbit(event_inds_mask, WLC_E_AIRIQ_EVENT);
	} else {
		/* Querying AUX radio */
		setbit(event_inds_mask, WLC_E_AIRIQ_EVENT_ON_AUX);
	}

	/* set Airiq mask value */
	memset(buf_param, 0, sizeof(buf_param));
	eventmask = (eventmsgs_ext_t*)buf_param;
	eventmask->ver = EVENTMSGS_VER;
	eventmask->command = EVENTMSGS_SET_MASK;
	eventmask->len = AIRIQ_WL_EVENTING_MASK_LEN;
	memcpy(eventmask->mask, event_inds_mask, eventmask->len);

	if (wl_iovar_setbuf(if_req->ifr_name, "event_msgs_ext",
		(void *)buf_param, sizeof(event_inds_mask) + EVENTMSGS_EXT_STRUCT_SIZE,
		(void *)event_msgs_ext_buf, sizeof(event_msgs_ext_buf))) {
		printf("%s: Error setting event_msgs mask\n", __FUNCTION__);
		exit(-1);
	}

	gScanStatus = SCAN_STATUS_IDLE;

	if (up) {
		if (homescan) {
			int chanspec;
			/* Check chanspec and reconfigure airiqScanConfig */
			ret = wl_iovar_getint(if_req->ifr_name, "chanspec", &chanspec);
			if (ret) {
				fprintf(stderr, "%s %s: iovar failed getting 'chanspec' status"
					" %d. chanspec=%x\n",
					if_req->ifr_name, __FUNCTION__, ret, chanspec);
				exit(-1);
			}
			airiqScanConfig->chanspec_list[0] = chanspec;
			airiqScanConfig->chanspec_cnt = 1;
		}
		do {
			ret = wl_iovar_setbuf(if_req->ifr_name, "airiq_scan", airiqScanConfig,
				sizeof(airiq_config_t), &setBuf, sizeof(setBuf));
			if (ret) {
				ret = wl_iovar_getint(if_req->ifr_name, "bcmerror", &bcmerr);
				if (!ret) {
					if (bcmerr == BCME_UNSUPPORTED) {
						PRINTF_VERBOSE("ERROR: %s %s: Invalid scan params"
								" (BCME_UNSUPPORTED %d).\n",
								if_req->ifr_name, __FUNCTION__,
								bcmerr);
						exit(-1);
					} else if (bcmerr == BCME_BUSY) {
						PRINTF_VERBOSE("WARNING: %s %s: scan in progress"
							" (BCME_BUSY %d).\n",
							if_req->ifr_name, __FUNCTION__, bcmerr);
					} else if (bcmerr == BCME_BADCHAN) {
						PRINTF_VERBOSE("%s: Channel change detected.\n",
							if_req->ifr_name);
						atomic_store(&checkchan, TRUE);
					} else {
						PRINTF_VERBOSE("ERROR:%s  %s: Unknown failure"
							" (%d).\n",
							if_req->ifr_name, __FUNCTION__, bcmerr);
						exit(-1);
					}
				}
				PRINTF_VERBOSE("%s %s: airiq_scan failure: %d. Sleep 1 sec and"
						" retry...\n",
						if_req->ifr_name, __FUNCTION__, bcmerr);

				/* release lock before sleeping */
				pthread_mutex_unlock(&gScanMutex);
				req.tv_sec  = 1;
				req.tv_nsec = 0;
				nanosleep(&req, &req);
				/* require lock again after waking up */
				pthread_mutex_lock(&gScanMutex);
			}
		} while (ret);

		/* set scan timeout to to 2 sec */
		req.tv_sec  = tv0.tv_sec + 2;
		req.tv_nsec = tv0.tv_usec * 1000;

		/* Check condition in loop to handle spurious wakeups and ensure
		 * we don't wait if condition is already satisfied */
		while (gScanStatus == SCAN_STATUS_IDLE && atomic_load(&gTerminate) == 0) {
			ret = pthread_cond_timedwait(&gScanCond, &gScanMutex, &req);
			/* Break if condition changed (scan completed or failed) or terminate requested */
			if (gScanStatus != SCAN_STATUS_IDLE || atomic_load(&gTerminate) != 0) {
				break;
			}
			/* Handle timeout or error */
			if (ret == ETIMEDOUT) {
				PRINTF_VERBOSE("warning: wait time out without scan "
						"completion signal.\n");
				break;
			} else if (ret && ret != EINTR) {
				PRINTF_VERBOSE("%s: pthread_cond_timedwait failed err=%d\n",
				        __FUNCTION__, ret);
				exit(-1);
			}
			/* If ret == 0 or EINTR, continue loop to re-check condition */
		}

		gScanStatus = SCAN_STATUS_IDLE;

		if (ret == ETIMEDOUT) {
			/* Timeout occurred, scan may not have completed */
			scancompleted = 0;
		} else if (ret) {
			PRINTF_VERBOSE("%s: pthread_cond_timedwait failed err=%d\n",
			        __FUNCTION__, ret);
			exit(-1);
		} else {
			scancompleted = 1;
		}
	} else { /* not up */
		scancompleted = -1;
	}

	ret = pthread_mutex_unlock(&gScanMutex);
	if (ret) {
		PRINTF_VERBOSE("%s: mutex unlock failed err=%d\n",
		        __FUNCTION__, ret);
		exit(-1);
	}

	return scancompleted;
}

void ComputeScanSpecs(airiq_scan_req_t *scanreq, airiq_scan_specs_t *scanspecs)
{
	int ret;

	if (scanreq->capture_time == 0) {
		if (scanreq->dwell_time < 400) {
			fprintf(stderr, "%s: Illegal dwell time: %d. Too small.\n",
			        __FUNCTION__, scanreq->dwell_time);
			exit(-1);
		} else if (scanreq->dwell_time < 450) {
			scanspecs->longdwell   = 20;
			scanspecs->longfftcnt  = 150;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else if (scanreq->dwell_time < 550) {
			scanspecs->longdwell   = 20;
			scanspecs->longfftcnt  = 200;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else if (scanreq->dwell_time < 650) {
			scanspecs->longdwell   = 30;
			scanspecs->longfftcnt  = 250;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else if (scanreq->dwell_time < 750) {
			scanspecs->longdwell   = 30;
			scanspecs->longfftcnt  = 300;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else if (scanreq->dwell_time < 850) {
			scanspecs->longdwell   = 40;
			scanspecs->longfftcnt  = 350;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else if (scanreq->dwell_time < 950) {
			scanspecs->longdwell   = 40;
			scanspecs->longfftcnt  = 400;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		} else {
			scanspecs->longdwell   = 50;
			scanspecs->longfftcnt  = 450;
			scanspecs->shortdwell  = 10;
			scanspecs->shortfftcnt = 20;
		}
	} else {
		scanspecs->longdwell   = scanreq->capture_time;
		scanspecs->longfftcnt  = scanreq->capture_time * 10;
		scanspecs->shortdwell  = scanreq->capture_time;
		scanspecs->shortfftcnt = scanreq->capture_time * 10;
	}
	scanspecs->band             = scanreq->wlband;
	scanspecs->aband            = scanreq->aband;
	scanspecs->bband            = scanreq->bband;
	scanspecs->band6            = scanreq->band6;
	scanspecs->scan_chanspec    = scanreq->scan_chanspec;
	scanspecs->core             = scanreq->core;
	scanspecs->phy_mode         = scanreq->phy_mode;
	scanspecs->capture_interval = scanreq->capture_interval;
	scanspecs->revinfo          = scanreq->revinfo;

	// adjust longfftcnt to base on capture interval to make
	// sure the overall duration does not exceed longdwell time
	scanspecs->longfftcnt = MIN(scanspecs->longfftcnt,
		(scanspecs->longdwell*1000)/scanspecs->capture_interval);

	if (scanreq->revinfo.corerev == 56) {
		scanspecs->scan80only = 1;
	} else if (scanreq->revinfo.corerev >= 64 && scanreq->phy_mode == 0) {
		// TODO: need to add 80Mhz scan support for 2.4Ghz
		scanspecs->scan80only = 0;
	} else {
		scanspecs->scan80only = 0;
	}
	if (scanreq->homescan) {
		int chanspec_int = 0;
		/* Get bandwidth from wl driver */
		ret = wl_iovar_getint(scanreq->if_req.ifr_name, "chanspec", &chanspec_int);
		if (ret) {
			fprintf(stderr, "%s %s: iovar failed getting 'chanspec' status"
					" %d. chanspec=%x\n",
					scanreq->if_req.ifr_name, __FUNCTION__, ret, chanspec_int);
			exit(-1);
		}

		scanspecs->bw = CHSPEC_BW((chanspec_t)chanspec_int);
		scanspecs->scan_chanspec = (chanspec_t)chanspec_int;
		if (CHSPEC_IS5G(chanspec_int)) {
			scanspecs->aband = 1;
			scanspecs->bband = 0;
			scanspecs->band6 = 0;
		} else  if (CHSPEC_IS2G(chanspec_int)) {
			scanspecs->bband = 1;
			scanspecs->aband = 0;
			scanspecs->band6 = 0;
		} else {
			scanspecs->bband = 0;
			scanspecs->aband = 0;
			scanspecs->band6 = 1;
		}
	}
	if (scanreq->phy_mode == PHYMODE_3x3_1x1 && scanreq->core == 3 &&
	    scanreq->revinfo.corerev >= 65) {
		int chanspec_int = 0;
		/* Get bandwidth from wl driver */
		ret = wl_iovar_getint(scanreq->if_req.ifr_name, "chanspec", &chanspec_int);
		if (ret) {
			fprintf(stderr, "%s %s: iovar failed getting 'chanspec' status"
					" %d. chanspec=%x\n",
					scanreq->if_req.ifr_name, __FUNCTION__, ret, chanspec_int);
			exit(-1);
		}

		scanspecs->bw = CHSPEC_BW((chanspec_t)chanspec_int);
		scanspecs->chanspec3x3 = (chanspec_t)chanspec_int;
	} else if (scanreq->phy_mode == 0) {
		if (scanspecs->scan_chanspec) {
			scanspecs->bw = CHSPEC_BW(scanspecs->scan_chanspec);
		} else if (scanspecs->bband) {
			switch (scanreq->revinfo.corerev) {
				case (128):
				case (129):
				case (131):
				case (134):
				case (135):
				case (136):
				case (137):
				case (138):
				case (139):
				case (140):
					// TODO: need to add support for 80 Mhz  for 4x4 mode
					scanspecs->bw = WL_CHANSPEC_BW_40;
					break;
				case (130):
					// TODO: need to add support for 40/80 Mhz  for 4x4 mode
					scanspecs->bw = WL_CHANSPEC_BW_20;
					break;
				default:
					scanspecs->bw = WL_CHANSPEC_BW_20;
					fprintf(stderr, "%s: Unknown core:%d chip rev %d."
						" Default 2.4 scan bw to 20 mhz\n",
						__FUNCTION__, scanreq->core,
						scanreq->revinfo.corerev);

			}
		} else {
			scanspecs->bw = WL_CHANSPEC_BW_80;
		}
	} else {
		PRINTF_VERBOSE("%s %s: Invalid phy mode/core request: %d core:%d chip rev %d\n",
		        scanreq->if_req.ifr_name, __FUNCTION__, scanreq->phy_mode,
			scanreq->core, scanreq->revinfo.corerev);
		exit(-1);
	}
}

void DumpScanReq(airiq_scan_req_t *scanreq)
{
	printf("*******************************\n");
	printf("Scan request for [%s]\n", scanreq->ifname);
	printf("Core rev:        %d\n", scanreq->revinfo.corerev);
	printf("dwell_time:      %d\n", scanreq->dwell_time);
	printf("wlband:          %d\n", scanreq->wlband);
	printf("aband:           %d\n", scanreq->aband);
	printf("bband:           %d\n", scanreq->bband);
	printf("band6:           %d\n", scanreq->band6);
	printf("capture_time:    %d\n", scanreq->capture_time);
	printf("scan_chanspec    0x%x\n", scanreq->scan_chanspec);
	printf("homescan:        %d\n", scanreq->homescan);
	printf("core:            %d\n", scanreq->core);
	printf("phy_mode:        %d\n", scanreq->phy_mode);
	printf("capture_interval:%d\n", scanreq->capture_interval);
	printf("*******************************\n");
}

bool ChannelListValid(airiq_config_t *pParam)
{
	for (uint k = 0; k < pParam->chanspec_cnt; k++) {
		/* 160 MHz is now supported; only 320 MHz remains unsupported */
		if (CHSPEC_IS320(pParam->chanspec_list[k])) {
			fprintf(stderr, "%s: ERROR unsupported scan bandwidth(0x%x)\n",
				__FUNCTION__, CHSPEC_BW(pParam->chanspec_list[k]));
			return FALSE;
		}
	}
	return TRUE;
}

void StartUserControlledAirIQScanning(int ifcnt, airiq_scan_req_t *scanreqs)
{
	airiq_config_t  airiqScanConfig[2];
	struct ifreq    if_req, if_req2;
	struct timeval  tv1, tv0;
	struct timezone tz;
	int             dt;
	struct timespec req;
	int             timeToScan[2];
	int             idx;
	int             scancompleted;
	int             newbw;
	int             ret;
	int             i;

	/*  */
	airiq_scan_specs_t scanspec[2];

	bzero(scanspec, sizeof(scanspec));
	/*  */

	bzero(&tz, sizeof(tz));
	bzero(&tv0, sizeof(tv0));
	bzero(&airiqScanConfig, sizeof(airiqScanConfig));

	gettimeofday(&tv0, &tz);

	if (cfg_verbose) {
		printf("%s: Configured with %d interfaces\n", __FUNCTION__, cfg_ifcount);
		for (i = 0; i < ifcnt; i++) {
			printf("%s: if: %s\n", __FUNCTION__, scanreqs[i].ifname);
			DumpScanReq(&scanreqs[i]);
		}
	}

	bzero(&if_req, sizeof(struct ifreq));
	bzero(&if_req2, sizeof(struct ifreq));
	strlcpy(if_req.ifr_name, scanreqs[0].ifname, IFNAMSIZ-1);
	if_req.ifr_name[IFNAMSIZ - 1] = '\0'; // null terminate

	if (cfg_ifcount > 1) {
		strlcpy(if_req2.ifr_name, scanreqs[1].ifname, IFNAMSIZ-1);
		if_req2.ifr_name[IFNAMSIZ - 1] = '\0'; // null terminate
		timeToScan[0] = scanreqs[0].dwell_time;
		timeToScan[1] = scanreqs[1].dwell_time;
	} else {
		timeToScan[0] = 0;
		timeToScan[1] = 0;
	}

	/*  */
	/* Configure the scan parameters. */
	/*  */
	for (i = 0; i < cfg_ifcount; i++) {
		ComputeScanSpecs(&scanreqs[i], &scanspec[i]);

		if (scanreqs[i].phy_mode == PHYMODE_3x3_1x1 && scanreqs[i].core == 3) {
			ConfigureSWSAScanParam3p1(&airiqScanConfig[i], &scanspec[i]);
		} else {
			ConfigureSWSAScanParam(&airiqScanConfig[i], &scanspec[i]);
		}

		if (!ChannelListValid(&airiqScanConfig[i])) {
			fprintf(stderr, "%s: %s: ERROR channel list validation"
				" failed. Exiting...\n",
				scanreqs[i].ifname, __FUNCTION__);
			exit (-1);
		}

		if (scanreqs[i].bband) {
			printf("2GHz: %s corerev=%d phymode=%d core=%d "
				"scan80only=%d bw=0x%4x\n",
				scanreqs[i].ifname, scanreqs[i].revinfo.corerev,
				scanreqs[i].phy_mode,
				scanreqs[i].core, scanspec[i].scan80only, scanspec[i].bw);
		}
		if (scanreqs[i].aband) {
			printf("5GHz: %s corerev=%d phymode=%d core=%d "
				"scan80only=%d bw=0x%4x\n",
				scanreqs[i].ifname, scanreqs[i].revinfo.corerev,
				scanreqs[i].phy_mode,
				scanreqs[i].core, scanspec[i].scan80only, scanspec[i].bw);
		}
		if (scanreqs[i].band6) {
			printf("6GHz: %s corerev=%d phymode=%d core=%d "
				"scan80only=%d bw=0x%4x\n",
				scanreqs[i].ifname, scanreqs[i].revinfo.corerev,
				scanreqs[i].phy_mode,
				scanreqs[i].core, scanspec[i].scan80only, scanspec[i].bw);
		}
	}

	while (atomic_load(&gTerminate) == 0) {
		if (atomic_load(&checkchan)) {
			for (i = 0; i < cfg_ifcount; i++) {
				if (scanreqs[i].phy_mode == PHYMODE_3x3_1x1 &&
					scanreqs[i].core == 3 &&
					scanreqs[i].revinfo.corerev < 130) {
					int chanspec;
					/* Check bandwidth and reconfigure airiqScanConfig */
					ret = wl_iovar_getint(scanreqs[i].if_req.ifr_name,
						 "chanspec", &chanspec);
					if (ret) {
						fprintf(stderr, "%s %s: iovar failed getting"
							" 'chanspec' status"
							" %d. chanspec=%x\n",
							scanreqs[i].ifname, __FUNCTION__,
							ret, chanspec);
						exit(-1);
					}

					newbw = CHSPEC_BW((chanspec_t)chanspec);
					if (chanspec != scanspec[i].chanspec3x3) {
						PRINTF_VERBOSE("%s %s: Chanspec 0x%x -> 0x%x"
							" New Bandwidth = 0x%x"
							" Old Bandwidth = 0x%x\n",
							scanreqs[i].ifname, __FUNCTION__,
							scanspec[i].chanspec3x3,
							chanspec, newbw, scanspec[i].bw);
						scanspec[i].bw = newbw;
						scanspec[i].chanspec3x3 = chanspec;
						ConfigureSWSAScanParam3p1(&airiqScanConfig[i],
						&scanspec[i]);
					}
				}
			}
			atomic_store(&checkchan, FALSE);
		}

		if (cfg_ifcount == 1) {
			PRINTF_VERBOSE("I/F 0(%s): Sleeping %d ms.\n",
				scanreqs[0].ifname, scanreqs[0].dwell_time);
			req.tv_sec  = scanreqs[0].dwell_time / 1000;
			req.tv_nsec = MIN(999999999, (scanreqs[0].dwell_time - req.tv_sec
					 * 1000) * 1000000);
			nanosleep(&req, &req);

			gettimeofday(&tv0, &tz);
			scancompleted = DoSwsaScan(&airiqScanConfig[0], &scanreqs[0].if_req,
					scanreqs[0].homescan, scanreqs[0].revinfo,
					scanreqs[0].airiq_sampSize, scanreqs[0].airiq_blkSize,
					scanreqs[0].airiq_blkNum, scanreqs[0].airiq_binRes);

			if (scancompleted < 0) {
				/* The radio is not up */
				PRINTF_VERBOSE("I/F 0(%s): Radio is down. Sleeping 10 sec.\n",
						scanreqs[0].ifname);
				req.tv_sec  = 10;
				req.tv_nsec = 0;
				nanosleep(&req, &req);
			} else {
				gettimeofday(&tv1, &tz);
				dt = (tv1.tv_sec - tv0.tv_sec) * 1000 + (tv1.tv_usec - tv0.tv_usec)
						 / 1000;
				PRINTF_VERBOSE("I/F 0(%s): SWSA time: %d ms\n",
					scanreqs[0].ifname, dt);
			}
			/*  Vendor specific scanning code. */
			/* i.e. perform rogue detection and mitigation scan, */
			/*  you would do it here. */
		} else {
			/* If there are two interfaces in use */
			if (scanreqs[0].dwell_time != scanreqs[1].dwell_time) {
				/* Two interfaces have different dwell times */
				/* Figure out which interface is to be scanned next and */
				/* update timeToScan for each interface accordingly. */
				if (timeToScan[0] < timeToScan[1]) {
					idx = 0;
				} else {
					idx = 1;
				}
				PRINTF_VERBOSE("%s: Sleeping %d ms.\n", scanreqs[idx].ifname,
						timeToScan[idx]);
				req.tv_sec  = timeToScan[idx] / 1000;
				req.tv_nsec = MIN(999999999, (timeToScan[idx] - req.tv_sec * 1000)
						 * 1000000);
				nanosleep(&req, &req);

				gettimeofday(&tv0, &tz);
				scancompleted = DoSwsaScan(&airiqScanConfig[idx],
						&scanreqs[idx].if_req,
						scanreqs[idx].homescan,
						scanreqs[idx].revinfo,
						scanreqs[idx].airiq_sampSize, scanreqs[idx].airiq_blkSize,
						scanreqs[idx].airiq_blkNum, scanreqs[idx].airiq_binRes);
				gettimeofday(&tv1, &tz);
				dt = (tv1.tv_sec - tv0.tv_sec) * 1000 + (tv1.tv_usec - tv0.tv_usec)
					 / 1000;
				PRINTF_VERBOSE("I/F %d(%s): SWSA time: %d ms\n", idx,
					scanreqs[idx].ifname, dt);

				if (scancompleted < 0) {
					/* The radio is not up */
					PRINTF_VERBOSE("I/F %d(%s): Radio is down. "
					"Retry in 10 sec\n",
					idx, scanreqs[idx].ifname);
					timeToScan[idx] = 10 * 1000;
				} else {
					if (idx == 0) {
						timeToScan[1] = MAX(timeToScan[1] - timeToScan[0]
							 - dt, 10);
						timeToScan[0] = scanreqs[0].dwell_time;
					} else {
						timeToScan[0] = MAX(timeToScan[0] - timeToScan[1]
							 - dt, 10);
						timeToScan[1] = scanreqs[1].dwell_time;
					}
				}
			} else {
				/* Two interfaces have same dwell times */
				PRINTF_VERBOSE("%s:Sleeping %d ms.\n",
				scanreqs[0].ifname, scanreqs[0].dwell_time);
				req.tv_sec  = scanreqs[0].dwell_time / 1000;
				req.tv_nsec = MIN(999999999, (scanreqs[0].dwell_time -
				                              req.tv_sec * 1000) * 1000000);
				nanosleep(&req, &req);

				/* Interface 0 */
				gettimeofday(&tv0, &tz);
				scancompleted = DoSwsaScan(&airiqScanConfig[0],
						&scanreqs[0].if_req,
						scanreqs[0].homescan, scanreqs[0].revinfo,
						scanreqs[0].airiq_sampSize, scanreqs[0].airiq_blkSize,
						scanreqs[0].airiq_blkNum, scanreqs[0].airiq_binRes);
				if (scancompleted < 0) {
					/* The radio is not up */
					PRINTF_VERBOSE("I/F 0(%s): Radio is down.\n",
					scanreqs[0].ifname);
				}
				gettimeofday(&tv1, &tz);
				dt = (tv1.tv_sec - tv0.tv_sec) * 1000 + (tv1.tv_usec - tv0.tv_usec)
					 / 1000;
				PRINTF_VERBOSE("I/F 0(%s): SWSA time: %d ms\n",
						scanreqs[0].ifname, dt);

				/* Interface 1 */
				gettimeofday(&tv0, &tz);
				scancompleted = DoSwsaScan(&airiqScanConfig[1],
						&scanreqs[1].if_req,
						scanreqs[1].homescan,
						scanreqs[1].revinfo,
						scanreqs[1].airiq_sampSize, scanreqs[1].airiq_blkSize,
						scanreqs[1].airiq_blkNum, scanreqs[1].airiq_binRes);
				if (scancompleted < 0) {
					/* The radio is not up */
					PRINTF_VERBOSE("I/F 1(%s): Radio is down.\n",
							scanreqs[1].ifname);
				}
				gettimeofday(&tv1, &tz);
				dt = (tv1.tv_sec - tv0.tv_sec) * 1000 + (tv1.tv_usec - tv0.tv_usec)
					 / 1000;
				PRINTF_VERBOSE("I/F 1(%s): SWSA time (%s): %d ms\n",
					scanreqs[1].ifname, scanreqs[1].ifname, dt);
			}
			/*  Vendor specific scanning code. */
			/*  i.e. perform rogue detection and mitigation scan, */
			/*  you would do it here. */
		}
	}

	for (i = 0; i < cfg_ifcount; i++) {
		AbortSwsaScan(&(scanreqs[i].if_req));
	}

}

void WlSocketInit()
{
	size_t rcv_buf_size = 512*1024;
	socklen_t buf_size = sizeof(rcv_buf_size);
	int i;

	airiqfd = socket(PF_PACKET, SOCK_RAW, htons(ETHER_TYPE_BRCM_AIRIQ));
	if (airiqfd < 0) {
		printf("Error creating raw socket.\n");
		goto cleanup;
	}

	if ((setsockopt(airiqfd, SOL_SOCKET, SO_RCVBUF, &rcv_buf_size, buf_size)) < 0) {
		printf("%s: Error setting SO_RCVBUF\n", __FUNCTION__);
	}
	/* Read back and log the values for reference */
	rcv_buf_size = 0;
	if ((getsockopt(airiqfd, SOL_SOCKET, SO_RCVBUF, &rcv_buf_size, &buf_size)) < 0) {
		printf("%s: Error getting SO_RCVBUF \n", __FUNCTION__);
	}
	return;

cleanup:
	printf("%s: Could not open socket for FFT data\n", __FUNCTION__);
	exit(-1);
}

int CreateFFTMsgFromIQPHYData(uint8 *wlMsg,
                                  airiq_message_header_t   **Out)
{
	int16        *fftptr;
	uint8            *data_ptr;
	uint16       *iqdata;
	kiss_fft_cfg     kf_cfg;
	int              ii, nfft = 0, nsamples = 0, nsamples_avail = 0, fft_idx;
	airiq_iqphydata_header_t *iqphydata;
	airiq_fftdata_header_t *fft_hdr;
	int base_samples;  /* Base samples for this bandwidth (64/128/256/512) */

	iqphydata = (airiq_iqphydata_header_t *)wlMsg;

	/* Determine base sample count from bandwidth */
	if (CHSPEC_IS160(iqphydata->chanspec)) {
		base_samples = 512;
	} else if (CHSPEC_IS80(iqphydata->chanspec)) {
		base_samples = 256;
	} else if (CHSPEC_IS40(iqphydata->chanspec)) {
		base_samples = 128;
	} else if (CHSPEC_IS20(iqphydata->chanspec)) {
		base_samples = 64;
	} else {
		PRINTF_VERBOSE("%s: unsupported chanspec:0x%x\n",
			__FUNCTION__, iqphydata->chanspec);
		return -1;
	}

	/* Calculate actual samples available from data_bytes.
	 * Each sample is 4 bytes (2 bytes I + 2 bytes Q).
	 * The driver may send more samples if blkSize*blkNum > 1.
	 */
	nsamples_avail = iqphydata->data_bytes / 4;

	/* nfft is the FFT size the requested binres needs for this bandwidth -
	 * base_samples (binres0), 2x (binres1), or 4x (binres2) - and is always
	 * a power of 2 since base_samples already is. It does NOT depend on how
	 * many real samples happen to be available: cfg_bin_res_mhz is a single,
	 * fixed-per-run value (set from the -binres CLI option), and freq span =
	 * nfft * cfg_bin_res_mhz must equal the channel bandwidth for all three
	 * binres settings alike. Letting nfft float with nsamples_avail (as
	 * binres0 used to) breaks that for any capture that happens to deliver
	 * more than base_samples - e.g. a blkSize/blkNum combination sized for a
	 * different, wider bandwidth - and mislabels the frequency axis.
	 */
	switch (cfg_binres_mode) {
	case AIRIQ_BINRES_156KHZ:
		nfft = base_samples * 2;
		break;
	case AIRIQ_BINRES_78KHZ:
		nfft = base_samples * 4;
		break;
	case AIRIQ_BINRES_312KHZ:
	default:
		nfft = base_samples;
		break;
	}
	if (nfft > MAX_FFT_BINS) {
		nfft = MAX_FFT_BINS;
	}

	/* Use up to nfft real samples - never more, even if extra ones are
	 * available (see above), and never more than were actually delivered.
	 * Any shortfall (nsamples < nfft) is zero-padded below.
	 */
	nsamples = (nsamples_avail < nfft) ? nsamples_avail : nfft;

	/* Report whether this capture had enough real samples to fill nfft
	 * without zero-padding. zero_pad_samples > 0 means the input to
	 * kiss_fft() is partly zeros, which changes the resulting bin power -
	 * useful for telling that apart from the kiss_fft FIXED_POINT 1/nfft
	 * scaling that also changes bin power (and does so even with zero
	 * zero-padding, whenever nfft itself differs between binres settings).
	 */
	PRINTF_VERBOSE("%s: binres=%d base_samples=%d nsamples_avail=%d nsamples=%d nfft=%d"
		" zero_pad_samples=%d\n", __FUNCTION__, cfg_binres_mode, base_samples,
		nsamples_avail, nsamples, nfft, MAX(0, nfft - nsamples));

	/* Find the appropriate FFT configuration */
	for (fft_idx = 0; fft_idx < NUM_FFT; fft_idx++) {
		if (nfft_sizes[fft_idx] == nfft) {
			kf_cfg = kfc[fft_idx];
			break;
		}
	}
	if (fft_idx >= NUM_FFT) {
		PRINTF_VERBOSE("%s: No FFT config for size %d\n", __FUNCTION__, nfft);
		return -1;
	}

	/* Read IQ data from packet */
	data_ptr = iqphydata->data;
	iqdata = (uint16 *)data_ptr;
	int16_t *iqdata_s16 = (int16_t *)data_ptr;

	int32 max_val = 0;
	for (ii = 0; ii < nsamples; ii++) {
		int32 i_val = iqdata_s16[2*ii + 1];
		int32 q_val = iqdata_s16[2*ii];
		if (i_val < 0) i_val = -i_val;
		if (q_val < 0) q_val = -q_val;
		if (i_val > max_val) max_val = i_val;
		if (q_val > max_val) max_val = q_val;
	}
	int32 max_product = max_val * 256;
	int shift_in = 0;
	while ((max_product >> shift_in) > 32767) {
		shift_in++;
	}

	/* Zero-pad the FFT input buffer */
	bzero(kfft_x, sizeof(*kfft_x) * nfft);

	/* Apply Hann window to the input samples.
	 * For zero-padding case (nsamples < nfft), samples are placed at start.
	 */
	for (ii = 0; ii < nsamples / 2; ii++) {
		/* Dynamically map the loop index to the first half of the HannWindow array (0-127) */
		int win_idx = (ii * 256) / nsamples;
		if (win_idx >= 128) win_idx = 127;  /* Clamp to half-window size */

		int32 i_val_1 = iqdata_s16[2*ii + 1];
		int32 q_val_1 = iqdata_s16[2*ii];
		kfft_x[ii].r = (i_val_1 * HannWindow[win_idx]) >> shift_in;
		kfft_x[ii].i = (q_val_1 * HannWindow[win_idx]) >> shift_in;

		int idx2 = nsamples - ii - 1;
		int32 i_val_2 = iqdata_s16[2*idx2 + 1];
		int32 q_val_2 = iqdata_s16[2*idx2];
		kfft_x[idx2].r = (i_val_2 * HannWindow[win_idx]) >> shift_in;
		kfft_x[idx2].i = (q_val_2 * HannWindow[win_idx]) >> shift_in;
	}

	/* Calculate FFT */
	kiss_fft(kf_cfg, (kiss_fft_cpx*)&kfft_x, (kiss_fft_cpx*)&kfft_X);

	/* Copy the output FFT to the buffer for further processing */
	/* Copy and update the fftdata header */
	data_ptr = (void *) output_buf;
	memcpy(data_ptr, (void *)wlMsg, sizeof(airiq_fftdata_header_t));
	fft_hdr = (airiq_fftdata_header_t *)output_buf;
	/* Update header to reflect actual FFT size */
	fft_hdr->bins = nfft;
	fft_hdr->data_bytes = nfft * 4;  /* 2 bytes I + 2 bytes Q per bin */

	/* kiss_fft (FIXED_POINT=16) divides its output by nfft internally (C_FIXDIV in
	 * kf_bfly2/3/4/5). This 1/nfft scaling is deliberately NOT compensated: it makes
	 * the result behave like a spectrum analyzer's RBW-integrated power - a coherent
	 * tone's peak level is independent of nfft (binres), while a noise floor falls
	 * 3 dB each time the bin width halves (power in the bin is proportional to the
	 * bin width). Restoring the scale would raise a tone 6 dB, and noise 3 dB,
	 * per binres step.
	 *
	 * Carry only the input down-scaling exponent to ProcessFFT(), which applies it
	 * as a dB offset during power conversion. This avoids restoring the linear scale
	 * here (see the output loop below). Consumed by ProcessFFT() for the
	 * MESSAGE_TYPE_IQCPX_PHYDSP path.
	 */
	AIRIQ_FFT_SET_SHIFT(fft_hdr, shift_in);

	/* Copy the computed FFT */
	data_ptr = (void *) output_buf + sizeof(airiq_fftdata_header_t);
	fftptr = (int16 *)data_ptr;

	/* Store the raw fixed-point FFT output directly. kiss_fft (FIXED_POINT=16)
	 * produces int16-ranged output, so it always fits without clipping.
	 *
	 * We deliberately do NOT undo the input `shift_in` down-scaling here. Doing
	 * (value << shift_in) and storing back into int16 overflows for any strong
	 * signal and clips the dominant bins to 32767, decapitating real peaks into a
	 * flat top. Instead `shift_in` is carried in the header (above) and applied as
	 * a +20*shift_in*log10(2) dB offset in ProcessFFT(). Zero bins are handled by
	 * the magnitude floor in ProcessFFT().
	 */
	for (ii = 0; ii < nfft; ii++) {
		fftptr[ii*2] = kfft_X[ii].i;
		fftptr[ii*2+1] = kfft_X[ii].r;
	}
	*Out = (airiq_message_header_t*)output_buf;
	return 0;
}

typedef struct {
	uint32 TimestampUs;
	uint16 Chanspec;
	uint16 SequenceNum;
	int16  AgcGainDb;
	int16  BinCnt;
	uint16 Desens;
	uint16 CaptureType;
	uint16 CoreRev;
	uint16 Unit;
	uint32 Reserved;
	int32  DataBytes;
} airiq_FFTCPX, *Pairiq_FFTCPX;

typedef struct {
	uint32 SecondsHi;
	uint32 SecondsLo;
	int32  TimeZone;
	uint32 FFTCount;
	uint32 Length;
	uint32 Reserved1;
	uint32 Reserved2;
} airiq_FFTCPX_DATA_MSG, *Pairiq_FFTCPX_DATA_MSG;

#define MAG(I, Q) ((double)((int64_t)(I)*(int64_t)(I) + (int64_t)(Q)*(int64_t)(Q)))
typedef struct {
	int16_t r;
	int16_t i;
} fft_cpx;

#ifdef FFT_ML_BUILD

#define CLAMP_STD(x) ((x) < 1.0f ? 1.0f : (x))

// Compare function for qsort (ascending)
int compare_floats(const void* a, const void* b)
{
	float fa = *(const float*)a;
	float fb = *(const float*)b;
	return (fa > fb) - (fa < fb);
}

// Compute median of an array of floats of length len
float median(float* row, int len)
{
	float temp[MAX_FFT_BINS];
	if (len > MAX_FFT_BINS)
		len = MAX_FFT_BINS;

	for (int i = 0; i < len; ++i) {
		temp[i] = row[i];
	}
	qsort(temp, len, sizeof(float), compare_floats);
	if (len % 2 == 0) {
		return (temp[len/2 - 1] + temp[len/2]) / 2.0f;
	} else {
		return temp[len/2];
	}
}

// Compute standard deviation of a array of floats of length len
float stddev(float* row, int len, float mean)
{
	float sum = 0.0f;
	for (int i = 0; i < len; ++i) {
		float diff = row[i] - mean;
		sum += diff * diff;
	}
	return sqrtf(sum / len);
}

//Modify the fftdata array  to cancel DCO at center of the channel
//nfft is the number of elements in the fftdata array
void fft_cancel_dco(float fftdata[], int nfft)
{
	float med = median(fftdata, nfft);
	float sd = stddev(fftdata, nfft, med);
	sd = CLAMP_STD(sd);

	for (int j = (nfft/2 - 2); j <= (nfft/2 + 2); ++j) {
		int rand_offset = (rand() % (int)(2 * sd + 1)) - (int)sd;
		fftdata[j] = med + rand_offset;
	}
}

void MLConsumeFFT(airiq_fftdata_header_t *fftdata_hdr, float *fftdata_db,
	uint32 nfft, chanspec_t chanspec)
{
	float *ml_out;
	float *fft_tensor_in;
	uint16 ii, jj, count, offset;
	struct timespec t0, t1;
	float dt;
	float *fft_src;

	if (! g_ml.ml) {
		return;
	}

	/* Each tensor is sized for 64-bins (20MHz). To handle 40, 80, 160MHz FFT's
	 * (128, 256, 512 bins), the full-band is buffered and an input tensor generated
	 * for each 20MHz subband.
	 */
	if (g_ml.in.dimensions.dimensions[1] == 0) {
		printf("error: input dimension 1 is 0\n");
		return;
	}

#if !defined(FFT_ML_TEST)
	if (g_ml.fft_idx < g_ml.in.dimensions.dimensions[1]) {
		// offset into the 2D array for full-band fft buffer
		for (ii = 0; ii < nfft; ii++) {
			g_ml.fft[g_ml.fft_idx][ii] = (fftdata_db[ii]);
		}
		//Cancel DC offset at the center of channel
		fft_cancel_dco(g_ml.fft[g_ml.fft_idx], nfft);
		g_ml.fft_idx++;
	}
#endif
	if (g_ml.fft_idx >= g_ml.in.dimensions.dimensions[1]) {
		count = nfft / g_ml.in.dimensions.dimensions[1]; /* number of subbands */

		for (jj = 0; jj < count; jj++) {
			offset = jj * g_ml.in.dimensions.dimensions[1]; // 0, 64*1, 64*2, ...
			fft_src = g_ml.fft[0] + offset;
			fft_tensor_in = (float *)g_ml.in.data;
			for (ii = 0; ii < g_ml.in.dimensions.dimensions[0]; ii++) {
				/* copy row by row idx=0,1,2... */
				memcpy(fft_tensor_in, fft_src,
					sizeof(float) * g_ml.in.dimensions.dimensions[1]);
				fft_tensor_in += g_ml.in.dimensions.dimensions[1];
				fft_src += MAX_FFT_BINS;
			}

			/* Measure inference timing */
			timespec_get(&t0, TIME_UTC);

			/* run inference */
			ml_infer(g_ml.ml, &g_ml.in, &g_ml.out);

			timespec_get(&t1, TIME_UTC);
			dt = (float)((t1.tv_sec - t0.tv_sec) * 1e9 +
					(t1.tv_nsec - t0.tv_nsec)) / 1.0e3;
			if (count > 1) {
				printf("ML Results subband %d: elapsed = %6.1f usec"
					" [ ", jj + 1, dt);
			} else {
				printf("ML Results: elapsed = %6.1f usec [ ", dt);
			}
			ml_out = (float *)g_ml.out.data;
			for (ii = 0; ii < g_ml.out.dimensions.dimensions[0]; ii++) {
				printf("%f, ", ml_out[ii]);
			}
			printf("]\n");
			//display inference
			if (cfg_fft_display) {
				send_inference_data(fft_display_socket, ml_out);
			}
		}

		g_ml.fft_idx = 0;
	}
}
#endif /* FFT_ML_BUILD */

void ProcessFFT(airiq_fftdata_header_t *fftdata_hdr, uint8 *fftdata)
{
	uint16      fc_mhz;
	chanspec_t  chanspec;
	uint32      data_bytes;
	uint16      seqno;
	uint32      timestamp;
	uint32      nfft;
	int         ii, kk;
	uint32      AgcGainDb;
	float       ChanPwr[MAX_FFT_BINS];
	float       ChanPwrCal[MAX_FFT_BINS]; /* ChanPwr with AgcGainDb backed out */
	fft_cpx     *fft;
	double      freq;
	double      shift_db = 0.0;
	char        buf[CHANSPEC_STR_LEN];

	airiq_FFTCPX         fftcpx;
	airiq_FFTCPX_DATA_MSG  fftcpx_data_msg;
	int64_t Now;

	fftcpx_data_msg.FFTCount = 1;
	fftcpx_data_msg.Length = fftdata_hdr->data_bytes + sizeof(airiq_FFTCPX);
	fftcpx_data_msg.Reserved1 = 1;
	fftcpx_data_msg.Reserved2 =  0;

	Now             = (int64_t)time(NULL);
	fftcpx_data_msg.SecondsHi = 0;
	fftcpx_data_msg.SecondsLo = (uint32)(uint64)Now;
	fftcpx_data_msg.TimeZone = 0;

	fftcpx.TimestampUs = (fftdata_hdr->timestamp);
	fftcpx.Chanspec    = (fftdata_hdr->chanspec);
	fftcpx.SequenceNum = (fftdata_hdr->seqno);
	fftcpx.AgcGainDb   = AIRIQ_GAINCODE_GAIN((fftdata_hdr->gaincode));
	fftcpx.Desens      = AIRIQ_GAINCODE_DESENS((fftdata_hdr->gaincode));
	fftcpx.CaptureType = (fftdata_hdr->message_type);
	fftcpx.CoreRev     = (fftdata_hdr->corerev);
	fftcpx.Unit        = (fftdata_hdr->unit);
	fftcpx.Reserved    = (fftdata_hdr->fc_3x3_mhz);
	fftcpx.BinCnt      = (fftdata_hdr->bins);
	fftcpx.DataBytes   = (fftdata_hdr->data_bytes);

	chanspec = fftdata_hdr->chanspec;
	fc_mhz = fftdata_hdr->fc_mhz;
	data_bytes = fftdata_hdr->data_bytes;
	if (data_bytes > (uint32)(MAX_FFT_BINS * sizeof(fft_cpx))) {
		fprintf(stderr, "Error: Invalid FFT size, data_bytes=%u > than  max (%u).\n",
			data_bytes, (uint32)(MAX_FFT_BINS * sizeof(fft_cpx)));
		fprintf(stderr, "Exiting since we see corruption in FFT data header.\n");
		exit(-1);
	}
	/*skip saving *FFTData the last 4 bytes of fftcpx_data_msg  */
	if (gFFTCpxFile != NULL)
		fwrite(&fftcpx_data_msg, 1, sizeof(fftcpx_data_msg), gFFTCpxFile);
	if (gFFTCpxFile != NULL)
		fwrite(&fftcpx, 1, sizeof(fftcpx), gFFTCpxFile);

	seqno = fftdata_hdr->seqno;
	timestamp = fftdata_hdr->timestamp;
	gFFTCpxCount  ++;
	gFFTCpxBytes  += data_bytes;

	wf_chspec_ntoa(chanspec, buf);
	PRINTF_EVENT("FFT RX: seq#%d  size:%d bytes chanspec:%s(0x%x) timestamp=%d fc_mhz=%d\n",
		seqno, data_bytes, buf, chanspec, timestamp, fc_mhz);
	if (gFFTCpxFile != NULL)
		fwrite(fftdata, 1, data_bytes, gFFTCpxFile);
	nfft = fftdata_hdr->bins;
	if (nfft > MAX_FFT_BINS) {
		printf("error: truncating nfft=%d to max fft bins (%d).\n", nfft, MAX_FFT_BINS);
		nfft = MAX_FFT_BINS;
	}

#ifdef FFT_ML_BUILD
	if (g_ml.chanspec != chanspec) {
		/* reset to begin next channel acquisition, possibly abandoning some accumulated
		 * ffts.
		 */
		g_ml.chanspec = chanspec;
		g_ml.fft_idx = 0;
	}
#endif /* FFT_ML_BUILD */

	fft = (fft_cpx*)fftdata;
	AgcGainDb = AIRIQ_GAINCODE_GAIN((fftdata_hdr->gaincode));

	/* For the PHYDSP path the FFT input was down-scaled by 2^shift_in to fit the
	 * fixed-point FFT, and the output was stored without restoring that scale (see
	 * CreateFFTMsgFromIQPHYData()). MAG() is magnitude-squared, so the scale is
	 * restored here as a +20*shift_in*log10(2) dB offset. kiss_fft's internal 1/nfft
	 * output scaling is intentionally not restored, so levels track a spectrum analyzer
	 * across binres settings.
	 */
	if (fftdata_hdr->message_type == MESSAGE_TYPE_IQCPX_PHYDSP) {
		shift_db = AIRIQ_FFT_SHIFT_DB(fftdata_hdr);
	}

	kk = (nfft / 2);
	for (ii = 0; ii < nfft / 2; ii++) {
		double mag_ii = MAG(fft[ii].r, fft[ii].i);
		double mag_kk = MAG(fft[kk].r, fft[kk].i);

		/* Avoid log10(0) by providing a minimum magnitude corresponding to quantization noise */
		if (mag_ii < 1.0) mag_ii = 1.0;
		if (mag_kk < 1.0) mag_kk = 1.0;

		ChanPwr[kk] = MAX(-128.0, 10*(log10(mag_ii)) + shift_db);
		ChanPwr[ii] = MAX(-128.0, 10*(log10(mag_kk)) + shift_db);
		kk++;
	}

	/* Calibrated power, with the AGC gain backed out; used both for the verbose
	 * "dbm" debug print below and for the FFT display path further down.
	 */
	for (ii = 0; ii < nfft; ii++) {
		ChanPwrCal[ii] = ChanPwr[ii] - AgcGainDb;
	}

	if (cfg_verbose) {
		printf("fftpkt--gain=%d binres=%.4f MHz\n", AgcGainDb, cfg_bin_res_mhz);
		/*print the power distribution per fft bin */
		freq = fc_mhz - (((double)nfft / 2.0) * cfg_bin_res_mhz);
		printf("fftpower--freq = %lf -- %lf Mhz\n", freq, freq + (nfft * cfg_bin_res_mhz));
		for (ii = 0; ii < nfft; ii++) {
			printf(">>%d>freq = %lf Mhz: %lf dbm <<<\n", ii, freq, ChanPwrCal[ii]);
			freq = freq + cfg_bin_res_mhz;
		}
		printf("\n\n");
	}

#ifdef FFT_ML_BUILD
	MLConsumeFFT(fftdata_hdr, ChanPwr, nfft, chanspec);
#endif /* FFT_ML_BUILD */

	//display FFT
	if (cfg_fft_display) {
		static uint32 last_display_timestamp;
		static bool have_last_display_timestamp = FALSE;
		/* fftdata_hdr->timestamp is in microseconds; unsigned subtraction handles
		 * the timestamp's 32-bit wraparound correctly as long as the actual gap
		 * between displayed FFTs stays well under ~35 minutes.
		 */
		bool send_this_fft = !have_last_display_timestamp ||
			((uint32)(timestamp - last_display_timestamp) >=
			 (uint32)cfg_fft_display_interval_ms * 1000);

		if (send_this_fft) {
			freq = fc_mhz - (((double)nfft / 2.0) * cfg_bin_res_mhz);
			send_FFT_data(fft_display_socket, ChanPwrCal, nfft, freq);

			last_display_timestamp = timestamp;
			have_last_display_timestamp = TRUE;
		}
	}
}

void ProcessWlMsg(uint8 *wlMsg, uint32 msgSize)
{
	airiq_message_header_t *hdr;
	uint32            bytecnt, k;
	airiq_fftdata_header_t *fftdata_hdr;
	uint8       *fftdata;
	int status;

	hdr = (airiq_message_header_t*)wlMsg;
	switch (hdr->message_type) {
	case MESSAGE_TYPE_BUNDLE:
		if (hdr->size_bytes > msgSize ||
			hdr->size_bytes < sizeof(airiq_bundle_header_t)) {
			printf("BUNDLE: BAD hdr size: %d (msgSize=%d)\n", hdr->size_bytes, msgSize);
			break;
		}
		bytecnt = hdr->size_bytes - sizeof(airiq_bundle_header_t);
		wlMsg += sizeof(airiq_bundle_header_t);
		hdr = (airiq_message_header_t*)wlMsg; /* index to first message */

		k = 0;

		do {
			if (hdr->size_bytes > bytecnt ||
				hdr->size_bytes < sizeof(airiq_message_header_t)) {
				printf("submessage %d: BAD hdr size: %d\n", k, hdr->size_bytes);
				break;
			}
			bytecnt -= hdr->size_bytes;
			/* process this message (recursive call) */
			ProcessWlMsg(wlMsg,  hdr->size_bytes);

			wlMsg += hdr->size_bytes;
			k++;
			hdr = (airiq_message_header_t *)wlMsg;
		} while (bytecnt > 0);

		break;
	case MESSAGE_TYPE_IQCPX_PHYDSP:
		status = CreateFFTMsgFromIQPHYData(wlMsg, &hdr);
		if (status != 0) {
			printf("%s: CreateFFTMsgFromIQPHYData failed."
				" status = %d\n", __FUNCTION__, status);
			return;
		}
		/* intentional fall through to process the FFTs */
	case MESSAGE_TYPE_FFTCPX_VASIP:
		fftdata_hdr = (airiq_fftdata_header_t*)hdr;
		fftdata = (uint8*)(fftdata_hdr + 1);
		ProcessFFT(fftdata_hdr, fftdata);

		break;
	default:
		printf("%s: Unknown message type 0x%x\n",
		            __FUNCTION__, hdr->message_type);
		break;
	}
}

void* WaitFFTEventThread(void *main_flags)
{
	fd_set         readset;
	int            result;
	int            octets;
	uint           event_type;
	airiq_event_t *airiq_event;
	bcm_event_t   *event;
	uint32         status;
	struct timespec timeout;

	/* Use pselect() with timeout to allow periodic termination check */
	timeout.tv_sec = 1;   /* 1 second timeout */
	timeout.tv_nsec = 0;

	/* Call pselect() to wait for airiq event with timeout */
	do {
		FD_ZERO(&readset);
		FD_SET(airiqfd, &readset);

		/* Use pselect() with timeout to allow checking gTerminate periodically */
		result = pselect(airiqfd + 1, &readset, NULL, NULL, &timeout, NULL);

		if (result < 0) {
			/* Error occurred */
			if (errno == EINTR) {
				/* Interrupted by signal - check termination and continue */
				if (atomic_load(&gTerminate) != 0) {
					break;
				}
				continue;
			} else {
				/* Other error - log and break */
				fprintf(stderr, "%s: pselect() failed: %s\n",
					__FUNCTION__, strerror(errno));
				break;
			}
		} else if (result == 0) {
			/* Timeout - check termination flag */
			if (atomic_load(&gTerminate) != 0) {
				break;
			}
			/* Continue waiting if not terminated */
			continue;
		}

		/* result > 0: Data available on socket */
		if (FD_ISSET(airiqfd, &readset)) {
			octets = recv(airiqfd, wlifMsgdata, WL_EVENTS_BUFFER_SIZE, 0);

			if (octets < 0) {
				/* Error receiving data */
				if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
					/* Interrupted or would block - continue */
					continue;
				} else {
					/* Other error - log and break */
					fprintf(stderr, "%s: recv() failed: %s\n",
						__FUNCTION__, strerror(errno));
					break;
				}
			} else if (octets == 0) {
				/* Socket closed */
				fprintf(stderr, "%s: socket closed\n", __FUNCTION__);
				break;
			}

			event      = (bcm_event_t*)(wlifMsgdata);
			event_type = ntoh32(event->event.event_type);

			switch (event_type) {
			case WLC_E_AIRIQ_EVENT:
			case WLC_E_AIRIQ_EVENT_ON_AUX:
				status = ntoh32(event->event.status);
				if (status == WLC_E_STATUS_SUCCESS) {
					if ((size_t)octets < sizeof(bcm_event_t) +
							sizeof(airiq_event_t)) {
						fprintf(stderr, "%s: short AIRIQ event"
							" (%d octets)\n",
							__FUNCTION__, octets);
						break;
					}
					airiq_event = (airiq_event_t*)&wlifMsgdata[
							 sizeof(bcm_event_t) ];
					switch (airiq_event->airiq_event_type) {
					case AIRIQ_EVENT_DATA:
						if ((size_t)airiq_event->data_len >
							(size_t)octets - sizeof(bcm_event_t) -
							sizeof(airiq_event_t)) {
							fprintf(stderr, "%s: bad AIRIQ"
								" data_len (octets=%d)\n",
								__FUNCTION__, octets);
							break;
						}
						ProcessWlMsg(airiq_event->data,
							airiq_event->data_len);
						break;
					case AIRIQ_EVENT_SCAN_COMPLETE:
					case AIRIQ_EVENT_SCAN_COMPLETE_V2:
						PRINTF_EVENT("Received   SCAN_COMPLETE Event !\n");
						pthread_mutex_lock(&gScanMutex);

						gScanStatus = SCAN_STATUS_COMPLETE;

						pthread_cond_signal(&gScanCond);
						pthread_mutex_unlock(&gScanMutex);
						break;
					default:
						PRINTF_EVENT("%s:  Received   AIRIQ Event of"
								" type %d!\n",
								__FUNCTION__,
								airiq_event->airiq_event_type);
						break;
					}
				} else {
					printf("WLC_E_AIRIQ_EVENT rx not success: status =%d\n",
						status);
				}
				break;
			default:
				printf("%s: Not a AIRIQ Event 0x%x!!!!", __FUNCTION__, event_type);
				break;
			}
		}
	} while (atomic_load(&gTerminate) == 0);
	return NULL;
}

#ifdef FFT_ML_BUILD
void fft_ml_init(char *filename, bool ml_accelerate)
{
	ml_model_spec_t mlspec;

	// ml init
	strlcpy(mlspec.filename, filename, sizeof(mlspec.filename));

	mlspec.accelerate = ml_accelerate;
	mlspec.input_dimensions.quant = QUANT_FLOAT32;
	mlspec.input_dimensions.rank = 2;
	mlspec.input_dimensions.dimensions[0] = 64;
	mlspec.input_dimensions.dimensions[1] = 64;
	mlspec.input_dimensions.byte_count = sizeof(float) * mlspec.input_dimensions.dimensions[0] *
		mlspec.input_dimensions.dimensions[1];
	mlspec.output_dimensions.quant = QUANT_FLOAT32;
	mlspec.output_dimensions.rank = 1;
	mlspec.output_dimensions.dimensions[0] = 7;
	mlspec.output_dimensions.byte_count =
		sizeof(float) * mlspec.output_dimensions.dimensions[0];

	g_ml.in.dimensions = mlspec.input_dimensions;
	g_ml.in.data = malloc(mlspec.input_dimensions.byte_count);
	g_ml.out.dimensions = mlspec.output_dimensions;
	g_ml.out.data = malloc(mlspec.output_dimensions.byte_count);

	g_ml.fft_idx = 0;

#ifdef FFT_ML_TEST
	/* sanity check with test buffer loaded from /tmp/test_float32.bin */
	{
		FILE *file = fopen("/tmp/test_float32.bin", "rb");
		float *ml_out;
		int ii;
		size_t read_count, expected_count = 64*64;
		if (!file) {
			perror("Failed to open file");
			return 1;
		}

		read_count = fread(ml_test_input, sizeof(float), expected_count, file);
		fclose(file);

		if (read_count != expected_count) {
			fprintf(stderr, "Read %zu floats, expected %zu\n",
			read_count, expected_count);
			return 1;
		}

		printf("Successfully loaded binary float data into ml_test_input[64][64]\n");

		// Optional: Print first  block
		printf("Sample:\n%f %f\n%f %f\n",
				ml_test_input[0][0], ml_test_input[0][1],
				ml_test_input[1][0], ml_test_input[1][1]);
		memcpy(g_ml_in.data, ml_test_input, g_ml_in.dimensions.byte_count);
	}
#endif /* #ifdef FFT_ML_TEST */
	g_ml.ml = ml_init(&mlspec);
	// Seed random number generator once
	srand((unsigned int)time(NULL));
}

#endif /* FFT_ML_BUILD */

#define MAX_CHANSPEC_STR_LEN 128
#define MAX_ARGS 25
#define MAX_ARG_LEN 32
int main(int argc, char*argv[])
{
	char                   host[32] = "127.0.0.1";
	int                    i;
	int                    ifidx    = 0;
	int                    ret;
	int                    bcmerr;
	struct timespec        req;
	char                   LogFilename[256];
#ifdef FFT_ML_BUILD
	char                   ml_tflite_filename[256];
	bool                   use_ml = FALSE;
	bool                   ml_accelerate = FALSE;
#endif /* FFT_ML_BUILD */
	int                    CuRssiThrDbm = 80;
	int                    CuWifiDetSnr = 100;
	bool                   trsw_enable = FALSE;
	bool                   core_override = FALSE;
	char                   temp[512];
	char                   *NvramVal = NULL;
	int                    k;
	char                   *tok;
	char                   *myargv[MAX_ARGS];

	airiq_scan_req_t       scanreqs[MAX_IF];

	bzero(scanreqs, sizeof(scanreqs));
	bzero(LogFilename, sizeof(LogFilename));

	/*  */
	for (i = 0; i < MAX_IF; i++) {
		scanreqs[i].dwell_time       = 1000;
		scanreqs[i].capture_time     = 0;
		scanreqs[i].capture_interval = 150;
		scanreqs[i].core             = 3;
		scanreqs[i].phy_mode         = PHYMODE_3x3_1x1;
		scanreqs[i].airiq_sampSize   = -1;  /* Not set by default */
		scanreqs[i].airiq_blkSize    = -1;  /* Not set by default */
		scanreqs[i].airiq_blkNum     = -1;  /* Not set by default */
		scanreqs[i].airiq_binRes     = -1;  /* Not set by default (uses 312.5 kHz) */
	}

	/* Get the command line options */

	for (i = 0; (i < argc) && (i < MAX_ARGS); i++) {
		myargv[i] = argv[i];
	}

	for (i = 1; i < argc; i++) {
		/* Check for log output option */

		if (strncmp(myargv[i], "-i", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					strlcpy(scanreqs[cfg_ifcount].ifname, myargv[i],
						IFNAMSIZ-1);
					scanreqs[cfg_ifcount].ifname[IFNAMSIZ - 1] = '\0';
					strlcpy(cfg_ifname[cfg_ifcount],
					 scanreqs[cfg_ifcount].ifname,
					 IFNAMSIZ-1);
				}
			} else {
				fprintf(stderr, "No interface specified\n");
				exit(-1);
			}
			/* build ifreq */
			bzero(&scanreqs[cfg_ifcount].if_req, sizeof(struct ifreq));
			strlcpy(scanreqs[cfg_ifcount].if_req.ifr_name,
				scanreqs[cfg_ifcount].ifname, IFNAMSIZ-1);
			scanreqs[cfg_ifcount].if_req.ifr_name[IFNAMSIZ-1] = '\0';

			/* Query revinfo */
			ret = wl_ioctl(scanreqs[cfg_ifcount].if_req.ifr_name, WLC_GET_REVINFO,
			               &scanreqs[cfg_ifcount].revinfo, sizeof(wlc_rev_info_t));
			if (ret) {
				fprintf(stderr, "%s: iovar failed getting 'revinfo'"
					" for %s status %d. \n",
					__FUNCTION__, scanreqs[cfg_ifcount].ifname, ret);
				exit(-1);
			}
			if (scanreqs[cfg_ifcount].revinfo.deviceid == 0x6711) {
				scanreqs[cfg_ifcount].revinfo.corerev = 138;
			}

			ifidx = cfg_ifcount; /* one less than the number of interfaces */
			cfg_ifcount++;
			fprintf(stderr, "Executing : ");
			for (k = 0; k < argc; k++)
			{
				fprintf(stderr, "%s ", argv[k]);
			}
			fprintf(stderr, "\n");
			continue;
		}
		if (strncmp(myargv[i], "-d", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].dwell_time = atoi(myargv[i]);
					if (scanreqs[ifidx].dwell_time <= 0) {
						fprintf(stderr, "illegal dwell time specified:"
							" %s. must be greater than 99 ms.\n",
							myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-c", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].capture_time = atoi(myargv[i]);
					if (scanreqs[ifidx].capture_time <= 0) {
						fprintf(stderr, "Illegal capture time specified:"
						" %s. Must be greater than 99 ms.\n", myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-ch", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					int chanspec;
					char argstr[MAX_CHANSPEC_STR_LEN];

					strlcpy(argstr, myargv[i + 1], MAX_CHANSPEC_STR_LEN-1);
					argstr[MAX_CHANSPEC_STR_LEN-1] = '\0'; // null terminate

					i++;

					chanspec = wf_chspec_aton(argstr);
					if (chanspec == 0 && !strncmp(myargv[i], "7/80", 4)) {
						chanspec = 7 + WL_CHANSPEC_BW_80 |
						 WL_CHANSPEC_BAND_2G;
					} else if (chanspec != 0 && chanspec == INVCHANSPEC) {
						fprintf(stderr, "Illegal channel: %s. (0x%x)\n",
						 myargv[i], chanspec);
						exit(-1);
					} else if (chanspec == 0) {
						/* wf_chspec_aton() returns 0 (not INVCHANSPEC) for a
						 * string it couldn't parse at all - e.g. a 2.4GHz 40MHz
						 * channel given without a valid u/l sideband, or a
						 * sideband that isn't physically realizable for that
						 * primary channel (e.g. "1u": channel 1 has no lower
						 * neighbor to bond into for an upper-sideband primary).
						 * If left unnoticed, scan_chanspec stays 0 and
						 * ConfigureSWSAScanParam() silently falls back to
						 * scanning every channel in the band instead of the one
						 * requested.
						 */
						fprintf(stderr, "Unable to parse channel: %s\n", myargv[i]);
						exit(-1);
					} else {
						char chanspec_buf[CHANSPEC_STR_LEN];
						wf_chspec_ntoa(chanspec, chanspec_buf);
						printf("-ch %s resolved to chanspec %s (0x%x)\n",
							myargv[i], chanspec_buf, chanspec);
					}
					scanreqs[ifidx].scan_chanspec = chanspec;
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-b", MAX_ARG_LEN) == 0) {
			scanreqs[ifidx].bband = 1;
			continue;
		}
		if (strncmp(myargv[i], "-a", MAX_ARG_LEN) == 0) {
			scanreqs[ifidx].aband = 1;
			continue;
		}
		if (strncmp(myargv[i], "-6", MAX_ARG_LEN) == 0) {
			scanreqs[ifidx].band6 = 1;
			continue;
		}

		if (strncmp(myargv[i], "-home", MAX_ARG_LEN) == 0) {
			scanreqs[ifidx].homescan = 1;
			continue;
		}
		if (strncmp(myargv[i], "-core", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].core = atoi(myargv[i]);
					if (scanreqs[ifidx].core < 0) {
						fprintf(stderr, "Illegal core number specified: %s."
						 "Must be greater than 0.\n", myargv[i]);
						exit(-1);
					}
					core_override = TRUE;
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-phy_mode", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					PRINTF_VERBOSE("CLI: myargv[%d] = %s val=%s\n",
						i, myargv[i], myargv[i + 1]);
					i++;
					if ((strcmp(myargv[i], "4x4") == 0) ||
						(strcmp(myargv[i], "main") == 0)) {
						scanreqs[ifidx].phy_mode = 0;
						// default core to 0 for 4x4 HW FFT
						if (core_override)
							fprintf(stderr,
							"Phymode 4x4: RX core is forced to 0\n");
						scanreqs[ifidx].core = 0;
					} else if ((strcmp(myargv[i], "3+1") == 0) ||
						(strcmp(myargv[i], "plus1") == 0)) {
						if (scanreqs[ifidx].revinfo.deviceid == 0x6711) {
							scanreqs[ifidx].revinfo.corerev = 138;
							scanreqs[ifidx].bband = 1;
							scanreqs[ifidx].aband = 1;
							scanreqs[ifidx].phy_mode = 0;
						} else {
							scanreqs[ifidx].phy_mode = PHYMODE_3x3_1x1;
						}
					} else  {
						fprintf(stderr, "Illegal phy mode  specified: %s."
							" Must be  main or plus1.\n", myargv[i]);
						exit(-1);
					}
					if ((strcmp(myargv[i], "4x4") == 0) ||
						(strcmp(myargv[i], "3+1") == 0)) {
						fprintf(stderr, "WARNING  phy mode 4X4 and"
						" 3+1 deprecated."
						" Use -phy_mode main or -phy_mode plus1\n");
					}

				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-int", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].capture_interval = atoi(myargv[i]);
					if (scanreqs[ifidx].capture_interval <= 0) {
						fprintf(stderr, "Illegal capture interval"
							" specified:"
							" %s. Must be greater than 50usec.\n",
							myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-sampsize", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].airiq_sampSize = atoi(myargv[i]);
					if (scanreqs[ifidx].airiq_sampSize < 0 ||
					    scanreqs[ifidx].airiq_sampSize > AIRIQ_SAMPSIZE_16BIT) {
						fprintf(stderr, "Illegal sample size specified: %s."
							" Must be 0 (8-bit), 1 (10-bit), 2 (12-bit), or 3 (16-bit).\n",
							myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-blksize", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].airiq_blkSize = atoi(myargv[i]);
					if (scanreqs[ifidx].airiq_blkSize < 0 ||
					    scanreqs[ifidx].airiq_blkSize > AIRIQ_SAMPS_PER_BLK_1024) {
						fprintf(stderr, "Illegal block size specified: %s."
							" Must be 0 (128), 1 (256), 2 (512), or 3 (1024 samples).\n",
							myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-blknum", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].airiq_blkNum = atoi(myargv[i]);
					if (scanreqs[ifidx].airiq_blkNum < AIRIQ_BLKNUM_MIN ||
					    scanreqs[ifidx].airiq_blkNum > AIRIQ_BLKNUM_MAX) {
						fprintf(stderr, "Illegal block number specified: %s."
							" Must be between %d and %d.\n",
							myargv[i], AIRIQ_BLKNUM_MIN, AIRIQ_BLKNUM_MAX);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-binres", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					scanreqs[ifidx].airiq_binRes = atoi(myargv[i]);
					if (scanreqs[ifidx].airiq_binRes < 0 ||
					    scanreqs[ifidx].airiq_binRes > AIRIQ_BINRES_MAX) {
						fprintf(stderr, "Illegal bin resolution specified: %s."
							" Must be 0 (312.5kHz), 1 (156.25kHz), or 2 (78.125kHz).\n",
							myargv[i]);
						exit(-1);
					}
					/* Update global bin resolution for FFT display */
					cfg_bin_res_mhz = get_bin_res_mhz(scanreqs[ifidx].airiq_binRes);
					cfg_binres_mode = scanreqs[ifidx].airiq_binRes;
				}
			}
			continue;
		}

		if (strncmp(myargv[i], "-v", MAX_ARG_LEN) == 0) {
			cfg_verbose = 1;
			continue;
		}
		if (strncmp(myargv[i], "-print_events", MAX_ARG_LEN) == 0) {
			cfg_print_events = 1;
			continue;
		}
		if (strncmp(myargv[i], "-fft_display", MAX_ARG_LEN) == 0) {
			cfg_fft_display = 1;
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					cfg_fft_display_interval_ms = atoi(myargv[i]);
					if (cfg_fft_display_interval_ms < 0) {
						fprintf(stderr, "illegal fft_display interval specified:"
							" %s. must be >= 0 ms.\n", myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-p", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					strlcpy(host, myargv[i], sizeof(host));
					host[sizeof(host) - 1] = '\0';
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-log", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					strlcpy(LogFilename, myargv[i], sizeof(LogFilename)-1);
					LogFilename[sizeof(LogFilename) - 1] = '\0';
				} else {
					fprintf(stderr, "Specify filename to -log: %s\n",
						myargv[i + 1]);
					exit(-1);
				}
			} else {
				fprintf(stderr, "Specify filename to -log: %s\n", myargv[i + 1]);
				exit(-1);
			}
			continue;
		}
		if (strncmp(myargv[i], "-curssithr", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					CuRssiThrDbm = atoi(myargv[i]);
					if (CuRssiThrDbm <= 0) {
						fprintf(stderr, "Illegal curssithr specified: %s."
							" Must be greater than 0.\n", myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-cuwifidetsnr", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					CuWifiDetSnr = atoi(myargv[i]);
					if (CuWifiDetSnr <= 0) {
						fprintf(stderr, "Illegal cuwifidetsnr : %s."
							" Must be greater than 0.\n", myargv[i]);
						exit(-1);
					}
				}
			}
			continue;
		}
		if (strncmp(myargv[i], "-trsw", MAX_ARG_LEN) == 0) {
			trsw_enable = TRUE;
			continue;
		}
#ifdef FFT_ML_BUILD
		if (strncmp(myargv[i], "-ml", MAX_ARG_LEN) == 0) {
			if ((i + 1) < argc) {
				if (myargv[i + 1][0] != '-') {
					i++;
					strlcpy(ml_tflite_filename, myargv[i],
						sizeof(ml_tflite_filename) - 1);
					ml_tflite_filename[sizeof(ml_tflite_filename) - 1] = '\0';
					use_ml = TRUE;
				} else {
					fprintf(stderr, "Specify tflite file for -ml: %s\n",
						myargv[i + 1]);
					exit(-1);
				}
			} else {
				fprintf(stderr, "Specify tflite file for -ml\n");
				exit(-1);
			}
			continue;
		}
		if (strncmp(myargv[i], "-bne", MAX_ARG_LEN) == 0) {
			ml_accelerate = TRUE;
			continue;
		}
#endif /* FFT_ML_BUILD */
		/* Check for help options */
		if ((strncmp(myargv[i], "-h", MAX_ARG_LEN) == 0) ||
			(strncmp(myargv[i], "-help", MAX_ARG_LEN) == 0)) {
			Usage();
			exit(0);
		}
	}

#ifdef FFT_ML_BUILD
	if (use_ml) {
		fft_ml_init(ml_tflite_filename, ml_accelerate);

		if (g_ml.ml == NULL) {
			printf("error: ML init failed\n");
			exit(-1);
		}
	}
#endif /* FFT_ML_BUILD */

	if (NvramVal != NULL)
		free(NvramVal);

	for (ifidx = 0; ifidx < cfg_ifcount; ifidx++) {
		if (scanreqs[ifidx].airiq_binRes < 0) {
			continue;
		}
		/* Automatically configure sampSize/blkSize/blkNum for the
		 * requested binres. Only set fields not already explicitly
		 * specified by the user.
		 *
		 * blkSize defaults to AIRIQ_SAMPS_PER_BLK_256 (never larger) unless -blksize is given:
		 * 512-sample blocks were observed to not reliably finish
		 * capturing within the scan's dwell time, leaving the tail
		 * of the block as unwritten/zeroed data instead of real
		 * samples - see the -binres 1 noise-floor investigation.
		 * 256-sample blocks complete reliably.
		 *
		 * blkNum is picked to reach base_samples * res_mult real
		 * samples for whatever bandwidth -ch specified (base_samples
		 * is 64/128/256/512 for 20/40/80/160 MHz, res_mult is 1/2/4
		 * for binres 0/1/2). The driver checks the resulting capture
		 * against the size of its capture (HME) buffer at runtime and
		 * rejects the airiq_scan_params iovar if it doesn't fit. -binres therefore
		 * requires -ch, or -home to use the radio's current channel.
		 *
		 * This runs after all arguments are parsed so -binres and -ch
		 * may be given in either order.
		 */
		{
			int res_mult = AIRIQ_BINRES_MULT(scanreqs[ifidx].airiq_binRes);
			int target_samples;
			int samps_per_blk;

			/* SetAiriqScanParams() only sends airiq_scan_params to the
			 * driver if sampSize/blkSize/blkNum are ALL set, so resolve
			 * sampSize first (defaulting if unset).
			 */
			if (scanreqs[ifidx].airiq_sampSize < 0) {
				scanreqs[ifidx].airiq_sampSize = AIRIQ_SAMPSIZE_DEFAULT;
			}

			if (scanreqs[ifidx].airiq_blkSize < 0) {
				scanreqs[ifidx].airiq_blkSize = AIRIQ_SAMPS_PER_BLK_256;
			}

			if (scanreqs[ifidx].airiq_blkNum < 0) {
				int base_samples;

				int binres_chanspec = scanreqs[ifidx].scan_chanspec;

				/* blkNum is sized for one bandwidth, taken from -ch or, for -home,
				 * from the radio's current chanspec. A band sweep has no single
				 * bandwidth to size against.
				 */
				if (binres_chanspec == 0 && scanreqs[ifidx].homescan) {
					ret = wl_iovar_getint(scanreqs[ifidx].if_req.ifr_name, "chanspec",
						&binres_chanspec);
					if (ret) {
						fprintf(stderr, "%s: iovar failed getting 'chanspec' status"
							" %d\n", __FUNCTION__, ret);
						exit(-1);
					}
				}
				if (binres_chanspec == 0) {
					fprintf(stderr, "-binres requires a channel to be specified with"
						" -ch or -home\n");
					exit(-1);
				}
				if (CHSPEC_IS160(binres_chanspec)) {
					base_samples = 512;
				} else if (CHSPEC_IS80(binres_chanspec)) {
					base_samples = 256;
				} else if (CHSPEC_IS40(binres_chanspec)) {
					base_samples = 128;
				} else if (CHSPEC_IS20(binres_chanspec)) {
					base_samples = 64;
				} else {
					fprintf(stderr, "Unsupported bandwidth for chanspec 0x%x\n",
						binres_chanspec);
					exit(-1);
				}
				target_samples = base_samples * res_mult;

				/* Divide by the block size actually in use - it may have been
				 * set explicitly with -blksize rather than defaulted to 256.
				 */
				switch (scanreqs[ifidx].airiq_blkSize) {
				case AIRIQ_SAMPS_PER_BLK_128:
					samps_per_blk = 128;
					break;
				case AIRIQ_SAMPS_PER_BLK_256:
					samps_per_blk = 256;
					break;
				case AIRIQ_SAMPS_PER_BLK_1024:
					samps_per_blk = 1024;
					break;
				case AIRIQ_SAMPS_PER_BLK_512:
					samps_per_blk = 512;
					break;
				default:
					fprintf(stderr, "Invalid blkSize %d\n",
						scanreqs[ifidx].airiq_blkSize);
					exit(-1);
				}

				scanreqs[ifidx].airiq_blkNum =
					(target_samples + samps_per_blk - 1) / samps_per_blk;
				if (scanreqs[ifidx].airiq_blkNum > AIRIQ_BLKNUM_MAX) {
					scanreqs[ifidx].airiq_blkNum = AIRIQ_BLKNUM_MAX;
				}
				if (scanreqs[ifidx].airiq_blkNum < 1) {
					scanreqs[ifidx].airiq_blkNum = 1;
				}
			}

			printf("Note: binres=%d. Auto-setting sampSize=%d blkSize=%d"
				" blkNum=%d\n",
				scanreqs[ifidx].airiq_binRes,
				scanreqs[ifidx].airiq_sampSize,
				scanreqs[ifidx].airiq_blkSize,
				scanreqs[ifidx].airiq_blkNum);
		}
	}

	/* Explicitly resolve sampSize/blkSize/blkNum to concrete values for every
	 * run, regardless of -binres. The driver only ever sets these fields at
	 * module attach (nominal defaults) or via the airiq_scan_params iovar
	 * (SetAiriqScanParams(), called below) - they are never reset on scan
	 * start/stop. If any of the three is left at -1 here, SetAiriqScanParams()'s
	 * all-or-nothing guard skips sending the iovar entirely, and this run
	 * silently inherits whatever blkSize/blkNum/sampSize a *previous*
	 * fft_capture invocation (e.g. an earlier -binres 1/2 run) left configured
	 * on the driver - which for -binres 0 means nsamples_avail (and hence nfft
	 * and start_freq) can vary capture to capture instead of staying pinned to
	 * the nominal single-block default.
	 */
	for (ifidx = 0; ifidx < cfg_ifcount; ifidx++) {
		if (scanreqs[ifidx].airiq_sampSize < 0) {
			scanreqs[ifidx].airiq_sampSize = AIRIQ_SAMPSIZE_DEFAULT;
		}
		/* AIRIQ_SAMPS_PER_BLK_256, not AIRIQ_BLKSIZE_DEFAULT (512 samples) -
		 * see the -binres auto-sizing above for why 256 is used everywhere.
		 * This only applies if -binres was never given at all, since that's
		 * the only case where the block above (which also sets this) never ran.
		 */
		if (scanreqs[ifidx].airiq_blkSize < 0) {
			scanreqs[ifidx].airiq_blkSize = AIRIQ_SAMPS_PER_BLK_256;
		}
		if (scanreqs[ifidx].airiq_blkNum < 0) {
			scanreqs[ifidx].airiq_blkNum = AIRIQ_BLKNUM_DEFAULT;
		}
	}

	cfg_2gidx = 0;
	cfg_5gidx = 0;
	if (cfg_fft_display) {
		fft_display_init();
	}

	/* call to start user-controlled SWSA scanning */
	if (cfg_ifcount <= 0) {
		fprintf(stderr, "Please specify WLAN interface to use with " "-i <ifname>" "\n");
		/* This code is currently non-functional. */
		/* FindDefaultInterface(); */
		exit(-1);
	} else if (cfg_ifcount == 1) {
		/* the default is dual-band scan, if no args */
		if (scanreqs[0].scan_chanspec + scanreqs[0].aband +
			scanreqs[0].bband + scanreqs[0].band6 == 0) {
			scanreqs[0].aband = scanreqs[0].bband = 1;
		}

		if (scanreqs[0].homescan == 1) {
			ret = wl_iovar_getint(scanreqs->if_req.ifr_name,
				 "chanspec", &scanreqs[0].scan_chanspec);
			if (ret) {
				fprintf(stderr, "%s: iovar failed getting 'chanspec' status"
					" %d. chanspec=%x\n",
					__FUNCTION__, ret, scanreqs[0].scan_chanspec);
				exit(-1);
			}
		}

		if (scanreqs[0].scan_chanspec) {
			if (CHSPEC_IS5G(scanreqs[0].scan_chanspec)) {
				scanreqs[0].aband = 1;
				scanreqs[0].bband = 0;
				scanreqs[0].band6 = 0;
			} else  if (CHSPEC_IS2G(scanreqs[0].scan_chanspec)) {
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
			} else {
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 0;
				scanreqs[0].band6 = 1;
			}
		}
		printf("One radio interface: %s bband:%d aband:%d band6:%d scan_chanspec:0x%x\n",
		       scanreqs[0].ifname,
		       scanreqs[0].bband, scanreqs[0].aband, scanreqs[0].band6,
				scanreqs[0].scan_chanspec);
	} else if (cfg_ifcount == 2) {
		scanreqs[0].wlband = GetInterfaceBand(scanreqs[0].ifname);
		scanreqs[1].wlband = GetInterfaceBand(scanreqs[1].ifname);

		if (scanreqs[0].wlband < 0 || scanreqs[1].wlband < 0) {
			fprintf(stderr, "Invalid bands: 0x%x 0x%x\n",
			        scanreqs[0].wlband, scanreqs[1].wlband);
			exit(-1);
		}

		if (scanreqs[0].wlband == scanreqs[1].wlband &&
				scanreqs[0].wlband != WLC_BAND_AUTO) {
			fprintf(stderr, "Error: %s and %s set to same band."
				" Only one 2.4 and 5 GHz radio allowed.\n",
				scanreqs[0].ifname, scanreqs[1].ifname);
			exit(-1);
		}
		/* handle 'auto' bands and settle on a 2g or 5g */
		if (scanreqs[0].wlband == WLC_BAND_AUTO) {
			/* Check the other interface */
			switch (scanreqs[1].wlband) {
			case WLC_BAND_2G:
				/* 0:5G,1:2G */
				scanreqs[0].aband = 1;
				scanreqs[0].bband = 0;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 0;
				scanreqs[1].bband = 1;
				scanreqs[1].band6 = 0;
				break;
			case WLC_BAND_5G:
				/* 0:2G,1:5G */
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 1;
				scanreqs[1].bband = 0;
				scanreqs[1].band6 = 0;
				break;
			case WLC_BAND_6G:
				/* 0:2G,1:5G */
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 0;
				scanreqs[1].bband = 0;
				scanreqs[1].band6 = 1;
				break;
			case WLC_BAND_AUTO:
				/* 0:2G,1:5G */
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 1;
				scanreqs[1].bband = 0;
				scanreqs[1].band6 = 0;
				break;
			default:
				printf("Error: Unknown band %s : 0x%x.\n",
				       scanreqs[1].ifname, scanreqs[1].wlband);
				exit(-1);
			}
		} else if (scanreqs[1].wlband == WLC_BAND_AUTO) {
			/* Check the other interface */
			switch (scanreqs[0].wlband) {
			case WLC_BAND_2G:
				/* 0:2G,1:5G */
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 1;
				scanreqs[1].bband = 0;
				scanreqs[1].band6 = 0;
				break;
			case WLC_BAND_5G:
				/* 0:5G,1:2G */
				scanreqs[0].aband = 1;
				scanreqs[0].bband = 0;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 0;
				scanreqs[1].bband = 1;
				scanreqs[1].band6 = 0;
				break;
			case WLC_BAND_6G:
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 0;
				scanreqs[0].band6 = 1;
				scanreqs[1].aband = 0;
				scanreqs[1].bband = 1;
				scanreqs[1].band6 = 0;
				break;
			case WLC_BAND_AUTO:
				/* 0:2G,1:5G */
				scanreqs[0].aband = 0;
				scanreqs[0].bband = 1;
				scanreqs[0].band6 = 0;
				scanreqs[1].aband = 1;
				scanreqs[1].bband = 0;
				scanreqs[1].band6 = 0;
				break;
			default:
				printf("Error: Unknown band %s : 0x%x.\n",
				       scanreqs[0].ifname, scanreqs[0].wlband);
				exit(-1);
			}
		} else {
			scanreqs[0].aband = (scanreqs[0].wlband == WLC_BAND_5G) ? 1 : 0;
			scanreqs[0].bband = (scanreqs[0].wlband == WLC_BAND_2G) ? 1 : 0;
			scanreqs[0].band6 = (scanreqs[0].wlband == WLC_BAND_6G) ? 1 : 0;
			scanreqs[1].aband = (scanreqs[1].wlband == WLC_BAND_5G) ? 1 : 0;
			scanreqs[1].bband = (scanreqs[1].wlband == WLC_BAND_2G) ? 1 : 0;
			scanreqs[1].band6 = (scanreqs[1].wlband == WLC_BAND_6G) ? 1 : 0;
		}
		if (scanreqs[0].aband) {
			cfg_2gidx = 1;
			cfg_5gidx = 0;
		} else {
			cfg_2gidx = 0;
			cfg_5gidx = 1;
		}

		printf("Two radio interfaces: 2.4GHz: %s 5GHz: %s\n",
		       scanreqs[cfg_2gidx].ifname,
		       scanreqs[cfg_5gidx].ifname);
	}

	for (i = 0; i < NUM_FFT; i++) {
		kfc[i] = kiss_fft_alloc(nfft_sizes[i], 0, NULL, NULL);
	}

	WlSocketInit();
	OpenDumpFiles(LogFilename, &gFFTCpxFile);

	/* wait for user to signal quit */
	signal(SIGINT, catch_signal);
	signal(SIGTERM, catch_signal);

	/* Initialize scan mutex/condition var */
	if (pthread_mutex_init(&gScanMutex, NULL)) {
		fprintf(stderr, "pthread_mutex_init failed.\n");
		exit(-1);
	}

	if (pthread_cond_init(&gScanCond, NULL)) {
		fprintf(stderr, "pthread_cond_init failed.\n");
		exit(-1);
	}

	/* This thread will wait for wl FFT events */
	StartFFTMainThread();
	sleep(2);

	StartUserControlledAirIQScanning(cfg_ifcount, scanreqs);

	/* Initialize scan mutex/condition var */
	if (pthread_mutex_destroy(&gScanMutex)) {
		fprintf(stderr, "pthread_mutex_destroy failed.\n");
		exit(-1);
	}

	if (pthread_cond_destroy(&gScanCond)) {
		fprintf(stderr, "pthread_cond_destroy failed.\n");
		exit(-1);
	}

	return 0;
}

void StartFFTMainThread(void)
{
	pthread_t      t;

	int            rc;
	pthread_attr_t attr, *attrp;
	size_t         tempSize;

	attrp = &attr;

	rc    = pthread_attr_init(attrp);
	if (rc != 0) {
		printf("%s: pthread_attr_init failed! rc=%d\n",
		       __FUNCTION__, rc);
		exit(-1);
	}
#define STACK_SIZE 0x40000
	/* Set the stack size */
	rc = pthread_attr_setstacksize(attrp, STACK_SIZE); /* 256K */
	if (rc != 0) {
		printf("%s: pthread_attr_setstacksize failed! rc=%d\n",
		       __FUNCTION__, rc);
		pthread_attr_destroy(attrp);
		exit(-1);
	}
	/* Set stack size to at least 128KB */
	rc = pthread_attr_getstacksize(attrp, &tempSize);
	if (rc != 0) {
		printf("%s: pthread_attr_getstacksize failed! rc=%d\n",
		       __FUNCTION__, rc);
		pthread_attr_destroy(attrp);
		exit(-1);
	}

	if (tempSize < STACK_SIZE) {
		printf("%s: stack size %d < %d!\n",
		       __FUNCTION__, (uint32)tempSize, STACK_SIZE);

		rc = pthread_attr_setstacksize(attrp, STACK_SIZE);
		if (rc != 0) {
			printf("%s: pthread_attr_setstacksize failed! rc=%d\n",
			       __FUNCTION__, rc);
			pthread_attr_destroy(attrp);
			exit(-1);
		}
	}

	rc = pthread_attr_setdetachstate(attrp, PTHREAD_CREATE_DETACHED);
	if (rc != 0) {
		printf("%s: pthread_attr_setdetachstate failed! rc=%d\n",
		       __FUNCTION__, rc);
		pthread_attr_destroy(attrp);
		exit(-1);
	}

	rc = pthread_create(&t,
	                    attrp,
	                    WaitFFTEventThread,
	                    &gMainFlags);

	if (rc != 0) {
		printf("%s: pthread_attr_setdetachstate failed! rc=%d\n",
		       __FUNCTION__, rc);
		pthread_attr_destroy(attrp);
		exit(-1);
	}

	pthread_attr_destroy(attrp);

}

/* Function to send fft_array packet for display */
int send_FFT_data(int socket, float *ChanPwr, uint32 nfft, float start_freq)
{
	fft_arrayPacket packet;

	if (nfft > MAX_FFT_ARRAY_SIZE) {
		printf("%s: nfft %u exceeds max fft_array size %d, truncating.\n",
			__FUNCTION__, nfft, MAX_FFT_ARRAY_SIZE);
		nfft = MAX_FFT_ARRAY_SIZE;
	}

	packet.header.packet_type = PACKET_TYPE_FFT_ARRAY;
	packet.header.data_size = sizeof(float) + nfft * sizeof(float);
	packet.header.fft_array_size = nfft;
	packet.start_freq = start_freq;

	for (int i = 0; i < nfft; i++) {
		packet.data[i] = ChanPwr[i] + 255;
	}

	ssize_t total_sent = 0;
	ssize_t packet_size;
	char *buffer = (char *)&packet;

	packet_size = sizeof(PacketHeader) + sizeof(float) + nfft * sizeof(float);
	// Ensure all data is sent
	while (total_sent < packet_size) {
		ssize_t bytes_sent = send(socket, buffer +
			total_sent, packet_size - total_sent, MSG_NOSIGNAL);
		if (bytes_sent < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				usleep(1000); // Wait 1ms and retry
				continue;
			}
			perror("send fft_array failed");
			return -1;
		}
		total_sent += bytes_sent;
	}

	return 0;
}

// Function to send inf_array packet
int send_inference_data(int socket, float *Inference)
{
	inf_arrayPacket packet;

	packet.header.packet_type = PACKET_TYPE_INF_ARRAY;
	packet.header.data_size = INF_ARRAY_SIZE * sizeof(float);
	packet.header.fft_array_size = 0; // Not applicable for inf_array

	for (int i = 0; i < INF_ARRAY_SIZE; i++) {
		packet.data[i] = Inference[i] * 100;
	}

	ssize_t total_sent = 0;
	ssize_t packet_size = sizeof(inf_arrayPacket);
	char *buffer = (char *)&packet;

	// Ensure all data is sent
	while (total_sent < packet_size) {
		ssize_t bytes_sent = send(socket, buffer +
				total_sent, packet_size - total_sent, MSG_NOSIGNAL);
		if (bytes_sent < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
			usleep(1000); // Wait 1ms and retry
			continue;
		}
		perror("send inf_array failed");
		return -1;
	}
	total_sent += bytes_sent;
	}
	// Force flush the data
	//fsync(fft_display_socket);
	return 0;
}

/* Initial socket interface for FFT display */
int fft_display_init()
{
	int server_fd, client_socket;
	struct sockaddr_in address;
	int opt = 1;
	int addrlen = sizeof(address);
	int iteration = 0;

	srand(time(NULL));

	// Create socket file descriptor
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0) {
		perror("socket failed");
		exit(EXIT_FAILURE);
	}

	// Set socket options
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT,
		&opt, sizeof(opt))) {
		perror("setsockopt");
		exit(EXIT_FAILURE);
	}

	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);

	// Bind the socket
	if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		perror("bind failed");
		exit(EXIT_FAILURE);
	}

	// Listen for connections
	if (listen(server_fd, 3) < 0) {
		perror("listen");
		exit(EXIT_FAILURE);
	}

	printf("Server listening on port %d\n", PORT);
	printf("Waiting for client to connect...\n");

	// Accept connection
	if ((fft_display_socket = accept(server_fd, (struct sockaddr *)&address,
		(socklen_t*)&addrlen)) < 0) {
		perror("accept");
		exit(EXIT_FAILURE);
	}

	printf("FFT display Client connected. Sending data...\n");

	// Set send buffer size
	int send_buffer = 65536;
	if (setsockopt(fft_display_socket, SOL_SOCKET, SO_SNDBUF,
			&send_buffer, sizeof(send_buffer)) < 0) {
		perror("setsockopt SO_SNDBUF failed");
	}

	return 0;
}
