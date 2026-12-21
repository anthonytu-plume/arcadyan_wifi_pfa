/****************************************************************************
*
* <:copyright-BRCM:2014:DUAL/GPL:voice
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*
****************************************************************************
*    Description:
*
*      Voice Residential Gateway (VRG) Endpoint API definition.
*
****************************************************************************/
#ifndef ENDPOINT_USER_H
#define ENDPOINT_USER_H

/* ---- Include Files ---------------------------------------------------- */
#include <stdio.h>
#include <stdarg.h>

#include <bcm_country.h>

#include "env.h"      // Type defines
#include "voiceCfg.h"

/* ---- Constants and Types ---------------------------------------------- */
#define CLASS_DATE_SIZE         8
#define CLASS_MAX_NUMBER_SIZE   20
#define CLASS_MAX_NAME_SIZE     50

/* Only used by E-Package */
#define MAX_CADENCE_RING      128


/* Voice codec types */
typedef enum
{
   CODEC_NULL           = (0),        /* NULL */
   CODEC_PCMU,   /* G.711 ulaw */
   CODEC_PCMA,   /* G.711 alaw */
   CODEC_G726_16,   /* G.726 - 16 kbps */
   CODEC_G726_24,   /* G.726 - 24 kbps */
   CODEC_G726_32,   /* G.726 - 32 kbps */
   CODEC_G726_40,   /* G.726 - 40 kbps */
   CODEC_G7231_53,   /* G.723.1 - 5.3 kbps */
   CODEC_G7231_63,   /* G.723.1 - 6.3 kbps */
   CODEC_G7231A_53,   /* G.723.1A - 5.3 kbps */
   CODEC_G7231A_63,   /* G.723.1A - 6.3 kbps */
   CODEC_G729A,  /* G.729A */
   CODEC_G729B,  /* G.729B */
   CODEC_G711_LINEAR,  /* Linear media queue data */
   CODEC_G728,  /* G.728 */
   CODEC_G729,  /* G.729 */
   CODEC_G729E,  /* G.729E */
   CODEC_BV32,  /* BRCM Broadvoice - 32 kbps */
   CODEC_NTE,  /* Named telephone events */
   CODEC_ILBC_20,  /* iLBC speech coder - 20 ms frame / 15.2 kbps */
   CODEC_ILBC_30,  /* iLBC speech coder - 30 ms frame / 13.3 kbps */
   CODEC_G7231_53_VAR, /* G723.1 variable rates (preferred=5.3) */
   CODEC_G7231_63_VAR, /* G723.1 variable rates (preferred=6.3) */
   CODEC_G7231_VAR, /* G723.1 variable rates */
   CODEC_T38,  /* T.38 fax relay */
   CODEC_T38_MUTE,  /* Mute before switching to T.38 fax relay */
   CODEC_RED,  /* Redundancy - RFC 2198 */
   CODEC_G722_MODE_1,  /* G.722 Mode 1 64 kbps */
   CODEC_LINPCM64,   /* 8-bit linear PCM @ 64 Kbps */
   CODEC_LINPCM128,  /* Narrowband linear PCM @ 128 Kbps */
   CODEC_LINPCM256,  /* Wideband linear PCM @ 256 Kbps */
   CODEC_CLEARCHANNEL, /* Clear-channel digital @ 64 Kbps */

   CODEC_GSMAMR_12K,  /* GSM AMR codec @ 12.2 kbps */
   CODEC_GSMAMR_10K,  /* GSM AMR codec @ 10.2 kbps */
   CODEC_GSMAMR_795,  /* GSM AMR codec @ 7.95 kbps */
   CODEC_GSMAMR_740,  /* GSM AMR codec @ 7.4 kbps */
   CODEC_GSMAMR_670,  /* GSM AMR codec @ 6.7 kbps */
   CODEC_GSMAMR_590,  /* GSM AMR codec @ 5.9 kbps */
   CODEC_GSMAMR_515,  /* GSM AMR codec @ 5.15 kbps */
   CODEC_GSMAMR_475,  /* GSM AMR codec @ 4.75 kbps */
   CODEC_GSMAMR_OA_12K,  /* GSM AMR OA codec @ 12.2 kbps */
   CODEC_GSMAMR_OA_10K,  /* GSM AMR OA codec @ 10.2 kbps */
   CODEC_GSMAMR_OA_795,  /* GSM AMR OA codec @ 7.95 kbps */
   CODEC_GSMAMR_OA_740,  /* GSM AMR OA codec @ 7.4 kbps */
   CODEC_GSMAMR_OA_670,  /* GSM AMR OA codec @ 6.7 kbps */
   CODEC_GSMAMR_OA_590,  /* GSM AMR OA codec @ 5.9 kbps */
   CODEC_GSMAMR_OA_515,  /* GSM AMR OA codec @ 5.15 kbps */
   CODEC_GSMAMR_OA_475,  /* GSM AMR OA codec @ 4.75 kbps */

   CODEC_GSMEFR, /* GSM EFR codec @ 12.2 kbps */
   CODEC_GSMFR,  /* GSM FR codec @ 13.2 kbps */
   CODEC_GSMHR,  /* GSM HR codec @ 5.6 kbps */

   CODEC_AMRWB_66,    /* AMR WB codec @ 6.6 kbps */
   CODEC_AMRWB_885,   /* AMR WB codec @ 8.85 kbps */
   CODEC_AMRWB_1265,  /* AMR WB codec @ 12.65 kbps */
   CODEC_AMRWB_1425,  /* AMR WB codec @ 14.25 kbps */
   CODEC_AMRWB_1585,  /* AMR WB codec @ 15.85 kbps */
   CODEC_AMRWB_1825,  /* AMR WB codec @ 18.25 kbps */
   CODEC_AMRWB_1985,  /* AMR WB codec @ 19.85 kbps */
   CODEC_AMRWB_2305,  /* AMR WB codec @ 23.05 kbps */
   CODEC_AMRWB_2385,  /* AMR WB codec @ 23.85 kbps */
   CODEC_AMRWB_OA_66,    /* AMR WB octet-aligned codec @ 6.6 kbps */
   CODEC_AMRWB_OA_885,   /* AMR WB octet-aligned codec @ 8.85 kbps */
   CODEC_AMRWB_OA_1265,  /* AMR WB octet-aligned codec @ 12.65 kbps */
   CODEC_AMRWB_OA_1425,  /* AMR WB octet-aligned codec @ 14.25 kbps */
   CODEC_AMRWB_OA_1585,  /* AMR WB octet-aligned codec @ 15.85 kbps */
   CODEC_AMRWB_OA_1825,  /* AMR WB octet-aligned codec @ 18.25 kbps */
   CODEC_AMRWB_OA_1985,  /* AMR WB octet-aligned codec @ 19.85 kbps */
   CODEC_AMRWB_OA_2305,  /* AMR WB octet-aligned codec @ 23.05 kbps */
   CODEC_AMRWB_OA_2385,  /* AMR WB octet-aligned codec @ 23.85 kbps */

   CODEC_OPUS_NB_5,      /* Opus codec, narrowband, 5ms frame */
   CODEC_OPUS_NB_10,     /* Opus codec, narrowband, 10ms frame */
   CODEC_OPUS_NB_20,     /* Opus codec, narrowband, 20ms frame */
   CODEC_OPUS_NB_40,     /* Opus codec, narrowband, 40ms frame */
   CODEC_OPUS_NB_60,     /* Opus codec, narrowband, 60ms frame */
   CODEC_OPUS_WB_5,      /* Opus codec, wideband, 5ms frame */
   CODEC_OPUS_WB_10,     /* Opus codec, wideband, 10ms frame */
   CODEC_OPUS_WB_20,     /* Opus codec, wideband, 20ms frame */
   CODEC_OPUS_WB_40,     /* Opus codec, wideband, 40ms frame */
   CODEC_OPUS_WB_60,     /* Opus codec, wideband, 60ms frame */

   CODEC_ISAC_30,        /* iSAC 30ms frame */
   CODEC_ISAC_60,        /* iSAC 60ms frame */

   CODEC_EVS_2800_NB,    /* EVS codec @ 2.8  kbps in NB mode */
   CODEC_EVS_7200_NB,    /* EVS codec @ 7.2  kbps in NB mode */
   CODEC_EVS_8000_NB,    /* EVS codec @ 8    kbps in NB mode */
   CODEC_EVS_9600_NB,    /* EVS codec @ 9.6  kbps in NB mode */
   CODEC_EVS_13200_NB,   /* EVS codec @ 13.2 kbps in NB mode */
   CODEC_EVS_16400_NB,   /* EVS codec @ 16.4 kbps in NB mode */
   CODEC_EVS_24400_NB,   /* EVS codec @ 24.4 kbps in NB mode */
   CODEC_EVS_2800_WB,    /* EVS codec @ 2.8  kbps in WB mode */
   CODEC_EVS_7200_WB,    /* EVS codec @ 7.2  kbps in WB mode */
   CODEC_EVS_8000_WB,    /* EVS codec @ 8    kbps in WB mode */
   CODEC_EVS_9600_WB,    /* EVS codec @ 9.6  kbps in WB mode */
   CODEC_EVS_13200_WB,   /* EVS codec @ 13.2 kbps in WB mode */
   CODEC_EVS_16400_WB,   /* EVS codec @ 16.4 kbps in WB mode */
   CODEC_EVS_24400_WB,   /* EVS codec @ 24.4 kbps in WB mode */
   CODEC_EVS_32000_WB,   /* EVS codec @ 32   kbps in WB mode */
   CODEC_EVS_48000_WB,   /* EVS codec @ 48   kbps in WB mode */
   CODEC_EVS_64000_WB,   /* EVS codec @ 64   kbps in WB mode */
   CODEC_EVS_96000_WB,   /* EVS codec @ 96   kbps in WB mode */
   CODEC_EVS_128000_WB,  /* EVS codec @ 128  kbps in WB mode */

   /* Maximum number of codec types. */
   CODEC_MAX_TYPES,

   /* Place-holder for dynamic codec types that haven't been mapped yet */
   CODEC_DYNAMIC        = (0xffff),

   /* Place-holder for unknown codec types that should be ignored/removed from list */
   CODEC_UNKNOWN        = (0xfffe)
} CODEC_TYPE;

/* Packetization periods */
typedef enum
{
   CODEC_PTIME_5     = 5,        /* 5 ms  */
   CODEC_PTIME_10    = 10,       /* 10 ms */
   CODEC_PTIME_20    = 20,       /* 20 ms */
   CODEC_PTIME_30    = 30,       /* 30 ms */
   CODEC_PTIME_40    = 40,       /* 40 ms */
   CODEC_PTIME_ANY   = 0xFFFF    /* ptime = '-' */
} CODEC_PKT_PERIOD;

/* Codec options descriptor */
typedef struct CODECOPT
{
   CODEC_TYPE rfc2198Type;  /* If codec type is CODEC_RED, then this is the redundant codec type. */
   UINT8      opt1;         /* Optional data 1 for this codec
                               If codec type is CODEC_RED, this is the redundancy level.
                               If codec type supports VBD (V.152), this is the flag for its support. */
   UINT8      opt2;         /* Optional data 2 for this codec
                               If codec type is CODEC_RED, this is the payload type for the redundant codec. */
} CODECOPT;

/* Codec descriptor */
typedef struct CODECDESC
{
   CODEC_TYPE  type;            /* codec type */
   UINT8       rtpPayloadType;  /* RTP payload type that corresponds to 'type' */
   CODECOPT    options;         /* Supplementary codec options. */
} CODECDESC;

/* Codec list */
typedef struct CODECCNXLIST
{
   CODECDESC         codecs[CODEC_MAX_TYPES];   /* list of codecs */
   int               numCodecs;                 /* number of codecs/packetization period in list */
   CODEC_PKT_PERIOD  period[CODEC_MAX_TYPES];   /* list of packetization period associated with each codec */
   int               numPeriods;                /* # of ptime requested */
} CODECCNXLIST;

/* Codec list for a single connection
 *    - consists of 2 sub-lists:
 *       1. local codec list with locally-assigned RTP payload types
 *       2. remote codec list with remotely-assigned RTP payload types
 */
typedef struct CODECCNXPARMLIST
{
   CODECCNXLIST   send;             /* list of local codecs */
   CODECCNXLIST   recv;             /* list of remote codecs */
} CODECCNXPARMLIST;

/* RTP payload types */
typedef enum
{
   RTP_PAYLOAD_PCMU        = 0,               /* G.711 mu-law 64 kbps   */
   RTP_PAYLOAD_G726_32     = 2,               /* G.726-32               */
   RTP_PAYLOAD_GSM         = 3,               /* GSM Full Rate          */
   RTP_PAYLOAD_G723        = 4,               /* G.723                  */
   RTP_PAYLOAD_PCMA        = 8,               /* G.711 A-law 64 kbps    */
   RTP_PAYLOAD_G722        = 9,               /* G.722                  */
   RTP_PAYLOAD_CNA         = 13,              /* Comfort noise          */
   RTP_PAYLOAD_G728        = 15,              /* G.728                  */
   RTP_PAYLOAD_G729        = 18,              /* G.729                  */
   RTP_PAYLOAD_CN          = 19,              /* Comfort noise          */
   RTP_PAYLOAD_EVS         = 122,             /* EVS                    */
   RTP_PAYLOAD_INVALID     = 0xff
} RTP_PAYLOAD_TYPE;

/* RTP named telephone events, as defined in RFC 2833 */
typedef enum
{
   /* DTMF named events */
   RTP_NTE_DTMF0     = 0,           /* DTMF Tone 0 event */
   RTP_NTE_DTMF1     = 1,           /* DTMF Tone 1 event */
   RTP_NTE_DTMF2     = 2,           /* DTMF Tone 2 event */
   RTP_NTE_DTMF3     = 3,           /* DTMF Tone 3 event */
   RTP_NTE_DTMF4     = 4,           /* DTMF Tone 4 event */
   RTP_NTE_DTMF5     = 5,           /* DTMF Tone 5 event */
   RTP_NTE_DTMF6     = 6,           /* DTMF Tone 6 event */
   RTP_NTE_DTMF7     = 7,           /* DTMF Tone 7 event */
   RTP_NTE_DTMF8     = 8,           /* DTMF Tone 8 event */
   RTP_NTE_DTMF9     = 9,           /* DTMF Tone 9 event */
   RTP_NTE_DTMFS     = 10,          /* DTMF Tone * event */
   RTP_NTE_DTMFH     = 11,          /* DTMF Tone # event */
   RTP_NTE_DTMFA     = 12,          /* DTMF Tone A event */
   RTP_NTE_DTMFB     = 13,          /* DTMF Tone B event */
   RTP_NTE_DTMFC     = 14,          /* DTMF Tone C event */
   RTP_NTE_DTMFD     = 15,          /* DTMF Tone D event */

   /* LCS named events */
   RTP_NTE_RING      = 144,         /* Ringing event */
   RTP_NTE_RLCF      = 148,         /*  Reverse Loop Current Feed(Reverser battery) */
   RTP_NTE_ONHOOK    = 149,         /* Onhook event */
   RTP_NTE_OSI       = 159,         /* Open switch interval event */

   /* GR303 named events */
   RTP_NTE_RINGOFF   = 149,         /* Ringing off event */
   RTP_NTE_OFFHOOK   = 159          /* Offhook event */

} RTP_NTE;

/*
** Returned status
*/
typedef enum
{
   EPSTATUS_SUCCESS = 0,         /* success */
   EPSTATUS_ERROR,               /* generic endpoint driver error */
   EPSTATUS_ENDPT_UNKNOWN,       /* endpoint is unknown */
   EPSTATUS_NOTREADY,            /* endpoint is not ready */
   EPSTATUS_RESOURCES,           /* endpoint has insufficient resources */
   EPSTATUS_SIGNAL_UNKNOWN,      /* endpoint cant generate that signal */
   EPSTATUS_CNX_UNKNOWN,         /* incorrect connection ID */
   EPSTATUS_UNSUPPORTED_MODE,    /* unsupported connection mode */
   EPSTATUS_UNKNOWN_TYPE,        /* unknown endpoint type */
   EPSTATUS_BUSY,                /* endpoint is busy */
   EPSTATUS_ONHOOK,              /* endpoint is onhook, can't perform operation */
   EPSTATUS_BAD_MODE,            /* endpoint is in wrong mode, can't perform operation */
   EPSTATUS_SHUTDOWN_ERR,        /* unable to shutdown the endpoint */
   EPSTATUS_PROV_FAILURE,        /* endpoint provisioning failure */
   EPSTATUS_RESET_PENDING,       /* reset is pending */

} EPSTATUS;

/*
** Endpoint types
*/
typedef enum
{
   EPTYPE_FXS,               /* Foreign Exchange Station, we talk to phone-like devices */
   EPTYPE_PSTN,              /* (FXO) Public switched telephone network, we talk to a phone switch */
   EPTYPE_DECT,              /* It is a DECT endpt which has no signaling on its audio path */
   EPTYPE_NOSIG              /* No signalling, i.e. no CAS, tones, CLID. Used for paging/music-on-hold endpoints */

} EPTYPE;

/*
** Network Timing Reference Synchronization parameters
*/
typedef enum
{
   GET_COUNTS,  /* Get the latest NTR and MIPS register values */
   SET_FEEDBACK,/* Set the PCM feedback register */
   GET_NDIV,    /* Get the latest NDIV_INT and NDIV_FRAC register values */
   PRINT_REGS   /* Debug command that prints out NTR and MIPS register values over a period of time */
} EPNTR_ACT;

#if defined( BRCM_NTR_SUPPORT )
typedef struct
{
   EPNTR_ACT   ntrAction;
   UINT8       isEnbl;
   SINT32      pcmStepsAdjust;
   UINT32      localCount;
   UINT32      ntrCount;
   UINT32      ndivInt;
   UINT32      ndivFrac;
} EPNTR_PARMS;
#endif /* defined( BRCM_NTR_SUPPORT ) */

/*
** CLID type supported by the endpoint.  The CLID type is dependent of the actual
** locale (aka country) settings for the endpoint.
**
** This enum matches the content of the CLASS_SIG_TYPE enum in hdspClass.h for ease
** of usage.
*/
typedef enum
{
   EPCLIDTYPE_FSK = 1,       /* CLID for this endpoint is FSK */
   EPCLIDTYPE_DTMF,          /* CLID for this endpoint is DTMF */

} EPCLIDTYPE;

/*
** Endpoint capabilities
*/
typedef struct EPZCAP   /* Endpoint Capabilities */
{
   UINT16      pCap[2];      /* Packetazation period data (msec). MS-Bit contains "1" if a range is defined */
   UINT8       codecCap[CODEC_MAX_TYPES];   /* Codec caps for the given endpoint */
   UINT32      nteCap;       /* Bit encoded value representing supported named telephone events */
   UINT16      eCap;         /* Echo cancelation (0 if NOT supported) */
   UINT16      sCap;         /* Silence Suppression parameter (0 if NOT supported) */
   int         mCap[16];     /* Connection Modes. Each char codes the connection mode coded as MGECMODE enum type */
   EPTYPE      endptType;    /* Endpoint type */
   EPCLIDTYPE  clidType;     /* CLID type */
   UINT8       clidData[2];  /* Extra data.  Used for EPCLIDTYPE_DTMF to carry head/tail information */
   UINT8       vbdCap;       /* Bit encoded value representing supported voice band data capabilities. */
   UINT8       redLvl;       /* Maximum number of redundancy level(s) supported per RFC 2198. */
} EPZCAP;

/*
** Statistics structure (RTCP-XR VoipMetrics)
*/
typedef struct
{
   UINT32 uSSRCOfSource;            /* SSRC of source */
   UINT8  uLossRate;                /* Network Packet Loss Rate */
   UINT8  uDiscardRate;             /* Jitter Buffer Discard Rate */
   UINT8  uBurstDensity;            /* Burst Loss Density */
   UINT8  uGapDensity;              /* Gap Loss Density */
   UINT16 uBurstDuration;           /* Burst Duration */
   UINT16 uGapDuration;             /* Gap Duration */
   UINT16 uRoundTripDelay;          /* Round Trip Network Delay */
   UINT16 uEndSystemDelay;          /* End System Delay */
   SINT8  sSignalLevel;             /* Signal Level */
   SINT8  sNoiseLevel;              /* Noise Level */
   SINT8  sRERL;                    /* Residual Echo Return Loss */
   UINT8  uGMin;                    /* Minimum Gap Threshold */
   UINT8  uRFactor;                 /* R Factor */
   UINT8  uExtRFactor;              /* External R Factor */
   UINT8  uMOSLQ;                   /* Estimated MOS-LQ */
   UINT8  uMOSCQ;                   /* Estimated MOS-CQ */
   UINT8  uPLC;                     /* Packet Loss Concealment Type */
   UINT8  uJbAdaptive;              /* Jitter Buffer Adaptive */
   UINT8  uJbRate;                  /* Jitter Buffer Rate */
   UINT16 uJbNominal;               /* Nominal Jitter Buffer Delay */
   UINT16 uJbMax;                   /* Maximum Jitter Buffer Delay */
   UINT16 uJbAbsMax;                /* Absolute Jitter Buffer Delay */

} EPVOIPMETRICS;

/*
** Extended Statistics structure
*/
typedef struct
{
   UINT16 egressRtpLossFraction;   /* Fraction of RTP data packets lost since the previous SR/RR. */
   UINT32 meanAbsoluteJitter;      /* Defined in Sect 4.6.2.9.6 of RFC6035, and ITU-T G.1020 */
   UINT32 maxMeanAbsoluteJitter;
   UINT16 ajcRepeatCount;          /* Adaptive Jitter Control: # of packet repeats done to either increase holding time
                                      or due to late frame or lost frames. */
   UINT16 ajcPhaseJitterCount;     /* Number of times ajb inserted a phase discontinuity
                                      (possibly in silence or during CNG or due to a repeat/delete). */
   UINT32 active_period;           /* total active voice duration since last query, in millisecond */
} EPEXTSTATS;

/*
** Connection statistics
*/
typedef struct
{
   BOOL       bFinal;           /* if TRUE, connection statistics are final on call termination */
   CODEC_TYPE codecType;        /* Codec type */
   UINT32     txpkts;           /* packets sent */
   UINT32     txbytes;          /* octets sent */
   UINT32     rxpkts;           /* packets received */
   UINT32     rxbytes;          /* octets received */
   SINT32     lost;             /* packets lost */
   UINT32     discarded;        /* discarded packets */
   UINT32     discarded_frames; /* discarded from jitter buffer */
   UINT32     txRtcpPkts;       /* Number of ingress RTCP packets */
   UINT32     rxRtcpPkts;       /* Number of egress RTCP packets */
   UINT16     txRtcpXrPkts;     /* Number of egress RTCP XR packets */
   UINT16     rxRtcpXrPkts;     /* Number of egress RTCP XR packets */
   UINT16     overRuns;         /* Number of jitter buffer overruns */
   UINT16     underRuns;        /* Number of jitter buffer underruns */

   /*
    * The next parameter is a momentary jitter calculated for every non-tone RTP packet
    *  according to RFC3550, Sect 4.5.1 and alternatively, Appendix.8 of the same RFC
    */
   UINT32     jitter;           /* Interarrival jitter estimate from RTP service (in ms) */

   /*
    * The next three parameters are defined in RFC3611, Sect 4.6. Their calculation is based on
    *  momentary interarrival jitter value above. TR-104v2 defines these parameters to be part of
    *  VoiceService.{i}.CallLog.{i}.Session.{i}.Source.RTP. object
    *
    * These values reflect only the jitter parameters of incoming RTP stream and therefore are
    *  NOT dependent on configuration or operational parameters of the board's jitter buffer
    */
   UINT32     interarrMinJitter;   /* Interarrival minimum jitter estimate from RTP service (in ms) */
   UINT32     interarrMeanJitter;  /* Interarrival mean jitter estimate from RTP service (in ms) */
   UINT32     interarrMaxJitter;   /* Interarrival maximum jitter estimate from RTP service (in ms) */

   UINT16     peakJitter;       /* Peak jitter / holding time from voice PVE service (in ms)*/
   UINT16     jbMin;            /* Jitter buffer nominal delay */
   UINT16     jbAvg;            /* Jitter buffer average delay */
   UINT16     jbMax;            /* Jitter buffer absolute maximum delay */
   UINT32     latency;          /* Avg tx delay (in ms) */
   UINT16     peakLatency;      /* Peak tx delay (in ms) */
   UINT16     MOSLQ;            /* MOS-listening quality (value*10) */
   UINT16     MOSCQ;            /* MOS-conversational quality (value*10) */

   UINT32     localSSRC;        /* local SSRC from RTCP SR/RR */
   UINT32     remoteSSRC;       /* remote SSRC from RTCP SR/RR */

   BOOL       bLocalCollected;   /* Local RTCP XR VoipMetrics collected */
   BOOL       bRemoteCollected;  /* Remote RTCP XR VoipMetrics collected */
   EPVOIPMETRICS localVoipMetrics;  /* Local RTCP XR VoipMetrics */
   EPVOIPMETRICS remoteVoipMetrics; /* Remote RTCP XR VoipMetrics */

   EPEXTSTATS extStats;         /* Extended statistics */
   UINT16     burstCount;       /* burstCount (RFC3611 A.2 c13)*/
   SINT32     maxPacketDelayVariationPositive;
   SINT32     maxPacketDelayVariationNegative;
} EPZCNXSTATS;

/*
** Signals generated
*/
typedef enum
{
   EPSIG_NULL,                    /* internal use: Null signal */
   EPSIG_BUSY,                    /* busy tone */
   EPSIG_CONF,                    /* confirmation tone */
   EPSIG_DIAL,                    /* dial tone */
   EPSIG_MSGW,                    /* message waiting indicator tone */
   EPSIG_OHWARN,                  /* off-hook warning tone */
   EPSIG_RINGING,                 /* enable ringer */
   EPSIG_RING0,                   /* distinctive ringing 0 */
   EPSIG_RING1,                   /* distinctive ringing 1 */
   EPSIG_RING2,                   /* distinctive ringing 2 */
   EPSIG_RING3,                   /* distinctive ringing 3 */
   EPSIG_RING4,                   /* distinctive ringing 4 */
   EPSIG_RING5,                   /* distinctive ringing 5 */
   EPSIG_RING6,                   /* distinctive ringing 6 */
   EPSIG_RING7,                   /* distinctive ringing 7 */
   EPSIG_CALLID_RINGING,          /* enable ringer, pending callid */
   EPSIG_CALLID_RING0,            /* distinctive ringing 0, pending callid */
   EPSIG_CALLID_RING1,            /* distinctive ringing 1, pending callid */
   EPSIG_CALLID_RING2,            /* distinctive ringing 2, pending callid */
   EPSIG_CALLID_RING3,            /* distinctive ringing 3, pending callid */
   EPSIG_CALLID_RING4,            /* distinctive ringing 4, pending callid */
   EPSIG_CALLID_RING5,            /* distinctive ringing 5, pending callid */
   EPSIG_CALLID_RING6,            /* distinctive ringing 6, pending callid */
   EPSIG_CALLID_RING7,            /* distinctive ringing 7, pending callid */
   EPSIG_REORDER,                 /* reorder tone */
   EPSIG_SPLASH,                  /* ring splash tone */
   EPSIG_RINGBACK,                /* ringback tone */
   EPSIG_STUTTER,                 /* stutter dial tone */
   EPSIG_INTRUSION,               /* intrusion tone (Norway) */
   EPSIG_WARNING,                 /* warning tone (Norway) */
   EPSIG_DIAL2,                   /* dial tone 2 (Norway's centrex dial tone) */
   EPSIG_CALLWT,                   /* call waiting tone */
   EPSIG_CALLW1,                  /* call waiting tone 1 */
   EPSIG_CALLW2,                  /* call waiting tone 2 */
   EPSIG_CALLW3,                  /* call waiting tone 3 */
   EPSIG_CALLW4,                  /* call waiting tone 4  */
   EPSIG_SAS_CAS,                 /* combined SAS and CAS tone for CLASS2 */
   EPSIG_SAS_CAS1,                /* combined SAS and CAS tone for CLASS2 */
   EPSIG_SAS_CAS2,                /* combined SAS and CAS tone for CLASS2 */
   EPSIG_SAS_CAS3,                /* combined SAS and CAS tone for CLASS2 */
   EPSIG_SAS_CAS4,                /* combined SAS and CAS tone for CLASS2 */
   EPSIG_VMWI,                    /* visual message waiting indicator */
   EPSIG_REV,                     /* phase reversal */
   EPSIG_DTMF0,                   /* DTMF Tone 0 */
   EPSIG_DTMF1,                   /* DTMF Tone 1 */
   EPSIG_DTMF2,                   /* DTMF Tone 2 */
   EPSIG_DTMF3,                   /* DTMF Tone 3 */
   EPSIG_DTMF4,                   /* DTMF Tone 4 */
   EPSIG_DTMF5,                   /* DTMF Tone 5 */
   EPSIG_DTMF6,                   /* DTMF Tone 6 */
   EPSIG_DTMF7,                   /* DTMF Tone 7 */
   EPSIG_DTMF8,                   /* DTMF Tone 8 */
   EPSIG_DTMF9,                   /* DTMF Tone 9 */
   EPSIG_DTMFS,                   /* DTMF Tone * */
   EPSIG_DTMFH,                   /* DTMF Tone # */
   EPSIG_DTMFA,                   /* DTMF Tone A */
   EPSIG_DTMFB,                   /* DTMF Tone B */
   EPSIG_DTMFC,                   /* DTMF Tone C */
   EPSIG_DTMFD,                   /* DTMF Tone D */
   EPSIG_CALLID,                  /* Caller ID message */
   EPSIG_CALLCARD,                /* Calling Card Service tone */
   EPSIG_NETBUSY,                 /* Network busy tone */
   EPSIG_NETBUSY1,                /* Network busy tone 1 */
   EPSIG_DISCONNECT,              /* Line Disconnect tone */
   EPSIG_PAYPHONE_REC,            /* Special Information tone */
   EPSIG_OSI,                     /* Open switch interval */
   EPSIG_PSTNCALLSETUP,           /* PSTN call setup */
   EPSIG_PSTNCALLSETUP_CONNECTONLY,/* PSTN call setup, where no dialtone detection and dialstring generation happens */
   EPSIG_OFFHOOK,                 /* Offhook - seize */
   EPSIG_ONHOOK,                  /* Onhook - release */
   EPSIG_ANSWER,                  /* Offhook - answer */
   EPSIG_ANALOG_LOOPBACK,         /* Enable analog loopback */
   EPSIG_LINE_RESET,              /* Line reset */
   EPSIG_DIAGTESTS_PROV_START,    /* Start diag tests with provisioning */
   EPSIG_DIAGTESTS_NOPROV_START,  /* Start diag tests without using provisioning */
   EPSIG_DIAGTESTS_PC15_START,    /* Start diag tests with PC15 provisioning */
   EPSIG_DIAGTESTS_CALIBRATE_START, /* Start calibartion process */
   EPSIG_UPDATE_DTMFPLAYOUT,      /* Update DTMF Playout duration */
   EPSIG_TXGAIN,                  /* Change Tx Gain setting */
   EPSIG_RXGAIN,                  /* Change Rx Gain setting */
   EPSIG_RING_WITH_DC_OFFSET,     /* Change Ring with DC Offset setting */
   EPSIG_BOOSTED_LOOP_CURRENT,    /* change Boosted Loop Current setting */
   EPSIG_ADMIN_STATUS,            /* line admin status change (enabled/disabled) */
   EPSIG_RING_WAVEFORM,           /* Change Ring Waveform settings */
   EPSIG_RINGBACK_CUST1,          /* Custom ringback tone 1 */
   EPSIG_SPECIAL_DIAL,            /* Special dial tone */
   EPSIG_SB_DISCONNECT,           /* Disconnect switchboard */
   EPSIG_INGRESS_DTMF,            /* Generate ingress DTMF tone */
   EPSIG_LINE_MODE_CONTROL,       /* Set to 1 so that subsequent mode controls apply to line VHD, 0 otherwise */
   EPSIG_FILL_INFO,               /* Filler Information tone for UAE */
/*
** E-line package-specific defines
*/

   /*
   ** Pulsed Signals encoding request
   */
   EPSIG_INIT_RING,
   EPSIG_LOOP_CLOSE,
   EPSIG_LOOP_OPEN,
   EPSIG_ENABLE_METERING,
   EPSIG_METERING_BURST,
   EPSIG_NO_BATTERY,
   EPSIG_NORMAL_POLARITY,
   EPSIG_REDUCED_BATTERY,
   EPSIG_REVERSE_POLARITY,

   /*
   ** Steady signals
   */
   EPSIG_STEADY_FULL_BATTERY,
   EPSIG_STEADY_LOOP_CLOSE,
   EPSIG_STEADY_LOOP_OPEN,
   EPSIG_STEADY_NO_BATTERY,
   EPSIG_STEADY_NORMAL_POLARITY,
   EPSIG_STEADY_REDUCED_BATTERY,
   EPSIG_STEADY_REVERSED_POLARITY,


   /*
   ** Cadence Ringing base enum (i.e. cr(0))
   */
   EPSIG_CADENCE_RING_BASE,

   /*** DO NOT insert anything here!! ***/

   /* Cadence Ringing max enum (i.e. cr(127)) */
   EPSIG_CADENCE_RING_MAX = ( EPSIG_CADENCE_RING_BASE + MAX_CADENCE_RING - 1),

/*
** end of E-line package-specific defines
*/

   /* DAA related signalling */
   EPSIG_DAA_DISABLE,
   EPSIG_DAA_ENABLE,

   EPSIG_LAST

} EPSIG;

/*
** Events detected
*/
typedef enum
{
   EPEVT_NULL,                    /* internal use: Null event */
   EPEVT_DTMF0,                   /* DTMF Tone 0 */
   EPEVT_DTMF1,                   /* DTMF Tone 1 */
   EPEVT_DTMF2,                   /* DTMF Tone 2 */
   EPEVT_DTMF3,                   /* DTMF Tone 3 */
   EPEVT_DTMF4,                   /* DTMF Tone 4 */
   EPEVT_DTMF5,                   /* DTMF Tone 5 */
   EPEVT_DTMF6,                   /* DTMF Tone 6 */
   EPEVT_DTMF7,                   /* DTMF Tone 7 */
   EPEVT_DTMF8,                   /* DTMF Tone 8 */
   EPEVT_DTMF9,                   /* DTMF Tone 9 */
   EPEVT_DTMFS,                   /* DTMF Tone * */
   EPEVT_DTMFH,                   /* DTMF Tone # */
   EPEVT_DTMFA,                   /* DTMF Tone A */
   EPEVT_DTMFB,                   /* DTMF Tone B */
   EPEVT_DTMFC,                   /* DTMF Tone C */
   EPEVT_DTMFD,                   /* DTMF Tone D */
   EPEVT_OFFHOOK,                 /* Off-hook event */
   EPEVT_ONHOOK,                  /* On-hook event */
   EPEVT_EARLY_OFFHOOK,           /* Early off-hook event */
   EPEVT_EARLY_ONHOOK,            /* Early on-hook event */
   EPEVT_FLASH,                   /* Hook-flash event */
   EPEVT_FAX,                     /* Fax tone detected */
   EPEVT_MODEM,                   /* Modem detect event */
   EPEVT_LOWENERGY,               /* Low energy detect event */
   EPEVT_DTMFL,                   /* DTMF long duration */
   EPEVT_MEDIA,                   /* Media start */
   EPEVT_TDD,                     /* Telecom Devices for the Deaf */
   EPEVT_T38_STOP,                /* T.38 completion */
   EPEVT_T38_FAILURE,             /* T.38 failure */
   EPEVT_RINGING_ON,              /* Phones are currently ringing */
   EPEVT_RINGING_OFF,             /* Phones are currently not ringing  */
   EPEVT_VBD_STOP,                /* VBD stop event */
   EPEVT_VBD_START,               /* VBD start event */
   EPEVT_FSK_CLIDRX,              /* FSK CLIDRX */
   EPEVT_DTMF_CLIDRX,             /* DTMF CLIDRX */
   EPEVT_OPCOMPLETE,              /* Operation complete */
   EPEVT_CPTONETIMEOUT,           /* Call progress tone detect timeout */
   EPEVT_RINGDET,                 /* Ring signal on detected */
   EPEVT_RINGOFF,                 /* Ring signal off detected */
   EPEVT_RINGEND,                 /* Ring signal end detected */
   EPEVT_ENCODER_SWITCH,          /* Encoder switch event */
   EPEVT_DECODER_SWITCH,          /* Decoder switch event */
   EPEVT_DIALTONE,                /* Dial Tone Detection event */
   EPEVT_DIALTONE_END,            /* Dial Tone End event */
   EPEVT_DTMF_LEVEL,              /* Dial Tone Level event */
   EPEVT_INGRESS_DTMF,            /* Ingress DTMF generated */
   EPEVT_CUSTOMTONE,              /* Custom tone detect event */
   EPEVT_CHATTER_LINE_BAD_DIGIT,           /* Chattering line - bad digit event */
   EPEVT_CHATTER_LINE_EXCESSIVE_DIALING,   /* Chattering line - excessive dialing event */
   EPEVT_CHATTER_LINE_PULSE_EVENT,         /* Chattering line - indicates a pulse event is comming */  
   EPEVT_V18,                     /* V18 tone detected */   
   EPEVT_LT_RESULT,               /* Slic/Slac line testing result */
   EPEVT_HEC_GETSTATE,            /* Ecan getstate event */   
   EPEVT_CAR_ABORT_JPN,           /* Special event for Japanese CAR interrupted */
   EPEVT_LAST

} EPEVT;

/*
** Connection modes
*/
typedef enum
{
   EPCNXMODE_SNDO,                /* Send only */
   EPCNXMODE_RCVO,                /* Receive only */
   EPCNXMODE_SNDRX,               /* Send-Receive mode */
   EPCNXMODE_CONF,                /* Send-Receive Conference mode */
   EPCNXMODE_INACT,               /* Inactive */
   EPCNXMODE_LOOP,                /* Network Loopback test */
   EPCNXMODE_TEST,                /* Network Continuity test */
   EPCNXMODE_REPLCATE,            /* Replicate */
   EPCNXMODE_TRANSCODE,           /* Transcoding */
   EPCNXMODE_MAX
} EPCNXMODE;

/* Data Mode Types */
typedef enum
{
   EPDATAMODE_NONE,          /* Disable CDIS */
   EPDATAMODE_VBD,           /* VBD (no FAXR or auto encoder switch) - default mode */
   EPDATAMODE_T38,           /* Use T38 fax relay (no auto encoder switch) */
   EPDATAMODE_T38_MUTE       /* Use T38 fax relay (but mute until instructed to switch to T.38) */
} EPDATAMODE;

/* Auto Encoder switch */
typedef enum
{
   EPAUTOENC_OFF = 0,   /* Auto encoder switch is turned off */
   EPAUTOENC_ON         /* Auto encoder switch is turned on */
} EPAUTOENC;

/* T.38 Error Correction Scheme */
typedef enum
{
   EPT38EC_NONE,             /* No error correction */
   EPT38EC_UDPREDUNDANCY,    /* UDP Redundancy */
   /* EPT38EC_UDPFEC, ******* UDP Forward Error Correction - NOT SUPPORTED *****/

} EPT38ECMODE;

/* T.38 Connection Parameters */
typedef struct
{
   EPT38ECMODE ecMode;              /* Error correction mode associated with the connection */
   UINT32      maxRemDgrm;          /* Maximum datagram size the remote end can handle      */
   UINT32      maxBitRate;          /* Maximum bit rate for the fax call                    */
   UINT32      numFaxPagesTx;       /* Number of transmitted pages for the life of the cnx */
   UINT32      numFaxPagesRx;       /* Number of received pages for the life of the cnx */
   UINT16      keepAliveInterval;   /* Interval at which keepAlive T.30 no signal indicator is sent during T.38 mode*/

} EPZT38PARAM;

/* XR Reporting Mode Types - only for VoIP Metrics*/
typedef enum
{
   EPRTCPXRMODE_UNSET,
   EPRTCPXRMODE_ON,          /* Enable XR Collecting & Reporting */
   EPRTCPXRMODE_OFF,         /* Disable XR Collecting & Reporting */
   EPRTCPXRMODE_NEGOTIATE,   /* Enable XR Collecting & Disable XR Reporting */
} EPRTCPXRMODE;

/* VBD mode */
typedef enum
{
   EPVBDMODE_NONE   = (0),
   EPVBDMODE_LEGACY = (1 << 0),         /* Legacy VBD mode */
   EPVBDMODE_V152   = (1 << 1),         /* V.152 VBD mode */
   EPVBDMODE_MAX    = 2

} EPVBDMODE;

/* VBD (V.152) Redundancy support */
typedef enum
{
   EPVBDRED_OFF,             /* Enable redundancy for VBD */
   EPVBDRED_ON,              /* Disable redundancy for VBD */
} EPVBDREDMODE;

/* VBD parameters */
typedef struct
{
   EPVBDMODE    vbdMode;
   EPVBDREDMODE vbdRedMode;
} EPZVBDPARAM;

/* RFC2833 support is upgraded to RFC4733, hence this varibale is representing RFC4733 now. */
/* DTMF RFC 2833 mode */
typedef enum
{
   EPDTMFRFC2833_ENABLED,
   EPDTMFRFC2833_DISABLED,
   EPDTMFRFC2833_SUBTRACT,
} EPDTMFRFC2833CONFIG;

/* EVS Config */
typedef struct
{
   UINT16      ptime;               /* Packetization time per RTP packet. Must be a multiple of 20, and 20 <= maxptime <= 240 */
   UINT16      mode;                /* EVS Primary or AMR-WB IO mode */
   UINT16      vbr;                 /* Variable bit rate support */
} EPEVSCFG;

/* AMR Config */
typedef struct
{
   UINT16      modeSet;             /* Bitflag of amr modes from 0-7 for AMR-NB, and 0-8 for AMR-WB */
   BOOL        modeChangeNeighbor;  /* TRUE means we should only switch to a neighboring mode on rate change,
                                       FALSE means we can switch to any other rate in the mode-set */
   BOOL        modeChangePeriod;    /* If set to FALSE we can switch on any frame, if TRUE can only switch
                                       on every second frame */
   UINT16      ptime;               /* Packetization time per RTP packet. Must be a multiple of 20, and
                                       20 <= maxptime <= 240 */
   UINT16      red;                 /* Redundancy to include per RTP packet. Must be a multiple of 20
                                       and 0 <= maxred <= 220. Additionally, ptime + red must be <= 240 */
} EPAMRCFG;

/* RTP loopback mode */
typedef enum
{
   eEPTRTPLOOPBACK_MODE_DISABLE,      /* No RTP loopback */
   eEPTRTPLOOPBACK_MODE_DIRECT,       /* Direct RTP loopback mode */
   eEPTRTPLOOPBACK_MODE_ENCAPSULATED, /* Encapsulated RTP loopback mode */
} EPTRTPLOOPBACK_MODE;

/*
** Connection RTP loopback structure 
*/
typedef struct
{
   EPTRTPLOOPBACK_MODE eMode;
   BOOL bMirror;
   BOOL bStart;
   UINT16 uPayloadType;
} EPTRTPLOOPBACKPARM;

/*
** Connection parameters
*/
typedef struct
{
   EPCNXMODE         mode;             /* connection mode */
   CODECCNXPARMLIST  cnxParmList;      /* list (in ordered preference) of negotiated
                                        * codecs/packetization period between the local
                                        * and remote endpoint */
   UINT32            namedPhoneEvts;   /* bit-field of negotiated named telephone events */
   UINT16            echocancel;       /* echo cancellation */
   UINT16            silence;          /* silence suppression */
   UINT16            comfortNoise;     /* comfort noise */
   UINT16            preserveFaxMode;  /* preserve a fax mode (if we are in already) */
   UINT16            secHdrSize;       /* Authentication mode -- security header size */
   EPDATAMODE        dataMode;         /* fax relay, vbd, or none */
   EPAUTOENC         autoEncoder;      /* Auto Encoder Switch */
   EPZT38PARAM       t38param;         /* T.38 fax parameters */

   /* RTCP XR configuration - allows to turn on/off various RTCP-XR blocks defined in RFC3611 Sect 4. 
    *  See hapi_rtp.h for the HAPI_RTP_RTCP_XR_GENERATE_* flags that control
    *  the inclusion/exclusion of these blocks in RTCP-XR packets:
    *   #define HAPI_RTP_RTCP_XR_GENERATE_LOSS_RLE_REPORT
    *   #define HAPI_RTP_RTCP_XR_GENERATE_DUPLICATE_RLE_REPORT
    *   ...etc
    *
    *  The most popular option is:
    *   HAPI_RTP_RTCP_XR_GENERATE_VOIP_REPORT
    */
   UINT16            rtcpXRConfig;
     
   EPZVBDPARAM       vbdparam;         /* VBD parameters */
   EPDTMFRFC2833CONFIG digitRelayType; /* DTMF tone relay type */
   UINT32            localSsrc;        /* Local SSRC for the ingress RTP packets */
   UINT16            rtcpIntMs;        /* RTCP transmission interval in ms */
   BOOL              rtcpRandomInt;    /* RTCP random interval flag [0.5 * rtcpIntMs, 1.5 * rtcpIntMs] */
   EPAMRCFG          amrConfig;        /* AMR and AMR-WB config */
   EPEVSCFG          evsConfig;        /* EVS config */
   SINT16            rxVolume;         /* Current volume setting for this connection */
   SINT16            txVolume;         /* Current volume setting for this connection */
   UINT16            V18Support;       /* To configure V.18 detection */
   EPTRTPLOOPBACKPARM lbParam;         /* Loopback parameters. */
} EPZCNXPARAM;

/* Media Types */
typedef enum
{
   EPMEDIATYPE_INVALID = -1, /* invalid media type */
   EPMEDIATYPE_RTP,          /* rtp packet */
   EPMEDIATYPE_RTCP,         /* rtcp packet */
   EPMEDIATYPE_T38           /* t38 packet */
} EPMEDIATYPE;

/* Endpt Packet Type */
typedef struct
{
   EPMEDIATYPE mediaType;    /* Type of packet (fax/non-fax) */
   void* packetp;            /* Pointer to the packet */
} EPPACKET;

/*
** Endpoint console commands
*/
typedef enum
{
   EPCMD_DSP_MIPS=0xff,          /* Display DSP MIPS usage */
   EPCMD_PRINT_VHDS,             /* Display VHD list. */
   EPCMD_ENDPTVHD_STATS,         /* Display DSP EndptVHD stats */
   EPCMD_PVE_STATE_FROM_CNX,     /* Display DSP VHD PVE state based on cnx ID */
   EPCMD_VHD_STATS,              /* Display DSP VHD stats */
   EPCMD_VHD_STATS_FROM_CNX,     /* Display DSP VHD stats based on cnx ID */
   EPCMD_RTP_STATS,              /* Display DSP RTP stats */
   EPCMD_VHD_JBREGS,             /* Display current jitter buffer registers */
   EPCMD_FAXR_STATS,             /* Display DSP FAXR stats */
   EPCMD_FAXR_STATS_FROM_ENDPT,  /* Display DSP FAXR stats based on endpt number */
   EPCMD_IPC_STATS,              /* Display DSP IPC stats */
   EPCMD_IPC_STATS_FROM_ENDPT,   /* Display DSP IPC stats based on endpt number */
   EPCMD_DSP_BUFFERS,            /* Display DSP buffer pool stats */
   EPCMD_DSP_GETCNT,             /* Display DSP debug counters */
   EPCMD_DSP_FORCEASSERT,        /* Force DSP assert */
   EPCMD_DSP_CHECKASSERT,        /* Check DSP assert stack pointer */
   EPCMD_DSP_GETREGS,            /* Get a snapshot of DSP regs */
   EPCMD_DSP_READDMEM,           /* Read internal DSP data memory */
   EPCMD_PWRMGMT_VPM,            /* Set the VPM power mode */
   EPCMD_PWRMGMT_AFE,            /* Power up/down the Analog Front End */
   EPCMD_TR57_ENABLE,            /* Enable/Disable TR57 test mode */
   EPCMD_VHD_LOOPBACK_ENABLE,    /* Enable VHD loopback */
   EPCMD_READ_HOOK_STATE,        /* Read hook state on the channel */
   EPCMD_SET_SLIC_STATE,         /* Set slic state on the channel */
   EPCMD_MEDIA_Q_START,          /* Start DSP media Q relay */
   EPCMD_MEDIA_Q_DUMP,           /* Display media Q relay results to console */
   EPCMD_MEDIA_Q_SET_SKIP_NUM,   /* Num of buffers to skip before capture starts */
   EPCMD_PRINT_DSP_CAPABILITIES, /* Display DSP capabilities. */
   EPCMD_DSP_STACK_SHOW,         /* Display DSP stack usage statistics. */
   EPCMD_HAPINET_CONFIG_SETREG,  /* Set configuration registers of the NET Service */
   EPCMD_DSP_ICP_CALIBRATE,      /* Calibrate DSP idle profiler. */
   EPCMD_DSP_ICP_START,          /* Start DSP idle profiler. */
   EPCMD_DSP_DPR_START,          /* Start development DSP profiler. */
   EPCMD_DSP_ICP_STOP,           /* Stop DSP idle profiler. */
   EPCMD_CONFIGURE_NETWTEST,     /* Configure switchboard connections for network test. */
   EPCMD_SET_ECAN_STATE,         /* Force ECAN to a certain state (on, off, NLP off) */
   EPCMD_HEC_BURST_ENABLE,
   EPCMD_HEC_NOISE_ENABLE,
   EPCMD_HEC_DEFAULT,
   EPCMD_HEC_GET_STATE,
   EPCMD_HEC_DBG_SET,
   EPCMD_HEC_RESET,
   EPCMD_HEC_RESET_COEF,
   EPCMD_CASEVT_GENERATE,
   EPCMD_TONEEVT_GENERATE,
   EPCMD_INDTMF_GENERATE,
   EPCMD_CONNECTSB,
   EPCMD_INGRESSGAIN_SET,
   EPCMD_EGRESSGAIN_SET,
   EPCMD_CNX_INGRESSGAIN_SET,
   EPCMD_CNX_EGRESSGAIN_SET,
   EPCMD_DECT_START_BUFF_PROC,
   EPCMD_DECT_STOP_BUFF_PROC,
   EPCMD_PBDT_START,
   EPCMD_PBDT_STOP,
   EPCMD_PBDT_POWER,
   EPCMD_LINE_TEST,
   EPCMD_RTCP_NTP_TS_UPDATE,     /* Update RTCP NTP timestamp */
   EPCMD_PROVTABLE_SHOW,         /* Print out dynamic provisioning table */
   EPCMD_RESET_PROVTABLE,        /* Reset the provision table to defaults */
   EPCMD_DECTTEST,
   EPCMD_HOSTASSERT,
   EPCMD_SET_AMR_CONFIG,
   EPCMD_G168_TEST,
   EPCMD_ISTW_STATE,
   EPCMD_PCM4TEST,
   EPCMD_PRINT_CNX_STATS,    /* Print PVE, RTP and other stats at connection teardown */
#ifdef BRCM_VOICE_DPR_ENABLED
   EPCMD_HTSK_PROF,
   EPCMD_SET_DPR_REG,
   EPCMD_GET_DPR_REGS,
   EPCMD_GET_DPR_STATS,
   EPCMD_RESET_DPR_STATS,
#endif
   EPCMD_SET_EVS_CONFIG,
   EPCMD_MAX
} EPCONSOLECMD;

/*
** Cas states
*/
typedef enum
{
   EPCAS_ONHOOK,                  /* on-hook */
   EPCAS_OFFHOOK,                 /* off-hook */
   EPCAS_FLASH,                   /* flash */
   EPCAS_RINGON,                  /* ring on */
   EPCAS_RINGOFF,                 /* ring off */
   EPCAS_RINGEND,                 /* ring end */
   EPCAS_FIRST_RINGOFF,           /* first ring off for on-hook caller id */
   EPCAS_VMWI_OSI_SENT,           /* Vmwi supervisory disconnect complete */
   EPCAS_EARLY_OFFHOOK,           /* Early off hook event */
   EPCAS_EARLY_ONHOOK,            /* Early on hook event */
   EPCAS_DELAY_OFFHOOK,           /* Delayed off hook event */
   EPCAS_DELAY_ONHOOK             /* Delayed on hook event */

} EPCASSTATE;

/*
** Provisioned values
*/
typedef enum
{
   EPPROV_R0Cadence           = 0,        /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R1Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R2Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R3Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R4Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R5Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R6Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_R7Cadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_RGCadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_RSCadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_RTCadence,                      /* Effective on next vrgEndptSignal (ring signal) */
   EPPROV_CallWtgDelay,                   /* Effective on next vrgEndptSignal (SAS_CAS or call waiting signal) */
   EPPROV_CallWtgMaxRep,

   /* Tones - 22 total (6 unused, 15 used, 1 CAS tone) */
   EPPROV_ToneBusy            = 200,      /* EPSIG_BUSY                 Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneConfirmation,               /* EPSIG_CONF                 Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneDial,                       /* EPSIG_DIAL                 Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneMessageWaiting,             /* EPSIG_MSGW                 Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneOffHookWarning,             /* EPSIG_OHWARN               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneRingBack,                   /* EPSIG_RINGBACK             Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneReOrder,                    /* EPSIG_REORDER              Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneStutterdial,                /* EPSIG_STUTTER              Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCallWaiting,                /* EPSIG_CALLWT               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCallWaiting1,               /* EPSIG_CALLW1               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCallWaiting2,               /* EPSIG_CALLW2               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCallWaiting3,               /* EPSIG_CALLW3               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCallWaiting4,               /* EPSIG_CALLW4               Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneAlertingSignal,             /* CAS TONE                   Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneSpecialDial,                /* ???-03                     Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneSpecialInfo,                /* ???-04                     Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneRelease,                    /* ???-05                     Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCongestion,                 /* EPSIG_NETBUSY              Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneCongestion1,                /* EPSIG_NETBUSY1             Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined1,               /* EPSIG_RINGBACK_CUST1       Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined2,               /* Intrusion tone (Norway)    Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined3,               /* Warning tone (Norway)      Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined4,               /* Centrex dial tone (Norway) Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined5,               /* Disconnect tone            Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_ToneUserDefined6,               /* EPSIG_PAYPHONE_REC         Effective on next vrgEndptSignal (tone signal)  */
   EPPROV_CallingCard,                    /* EPSIG_CALLCARD             Effective on next vrgEndptSignal (tone signal)  */


   EPPROV_MinHookFlash        = 400,      /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_MaxHookFlash,                   /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_PlsDlInterdigitTime,            /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_PlsDlMinMakeTime,               /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_PlsDlMaxMakeTime,               /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_PlsDlMinBreakTime,              /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_PlsDlMaxBreakTime,              /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_CIDMode,                        /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDFskAfterRing,                /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDFskAfterDTAS,                /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDFskAfterRPAS,                 /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDRingAfterFSK,                /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDDTASAfterLR,                 /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_CIDSigProtocol,                 /* Effective on next vrgEndptSignal (for ringing with caller id) */
   EPPROV_VMWIMode,                       /* Effective on next vrgEndptSignal (for EPSIG_VMWI) */
   EPPROV_VMWISigProtocol,                /* Currently not sourced from provisioning (only from vrgEndptGlobe static tables) */
   EPPROV_VMWIFskAfterDTAS,               /* Effective on next vrgEndptSignal (for EPSIG_VMWI) */
   EPPROV_VMWIFskAfterRPAS,               /* Effective on next vrgEndptSignal (for EPSIG_VMWI) */
   EPPROV_VMWIDTASAfterLR,                /* Effective on next vrgEndptSignal (for EPSIG_VMWI) */
   EPPROV_PulseSignalEntry,               /* Not used */
   EPPROV_RingCadenceEntry,               /* Not used */
   EPPROV_StandardRingCadence,            /* Not used */
   EPPROV_RingSplashCadence,              /* Not used */
   EPPROV_MinConnect,                     /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_MinDisconnect,                  /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_CIDFskParms,                    /* Fsk CID specific parameters*/
   EPPROV_CIDDtmfParms,                   /* Dtmf CID specific paramters*/
   EPPROV_VMWIMsgFormat,                  /* Visual Message waiting indicator formats TR-NWT-001401 */
   EPPROV_PteDetectAdmin,                 /* Dtmf CID specific paramters*/
   EPPROV_PteMinDetectPower,              /* minimum detection power level */
   EPPROV_PveEgressVolume,                /* Egress Volume */
   EPPROV_CngLevel,                       /* CNG level */

/*
** EMTA management package-specific defines
*/

   EPPROV_AnalogLoopback      = 600,      /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_RingWithDCOffset,               /* Not used */
   EPPROV_BoostedLoopCurrent,             /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_VoiceJitterBuffFixed,           /* Effective on next vrgEndptCreateConnection */
   EPPROV_VoiceJitterBuffMin,             /* Effective on next vrgEndptCreateConnection */
   EPPROV_VoiceJitterBuffMax,             /* Effective on next vrgEndptCreateConnection */
   EPPROV_VoiceJitterBuffTarget,          /* Effective on next vrgEndptCreateConnection */
   EPPROV_DataJitterBuffTarget,           /* Effective on next vrgEndptCreateConnection */
   EPPROV_DataJitterBuffMax,              /* Not used */
   EPPROV_DtmfToneRelay,                  /* Not used */
   EPPROV_DTMFSkew,                       /* Effective on next DTMF Generation request for the specific line*/
   EPPROV_TxGain,                         /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_RxGain,                         /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_VBDTxGain,
   EPPROV_VBDRxGain,
   EPPROV_ToneDetectionCtrlExt,
   EPPROV_GR303Support,                   /* Effective on next vrgEndptCreate for the specific line*/
   EPPROV_ToneRfLoss,            /* RF loss */
   EPPROV_ToneEndptDisabled,     /* Endpt disabled */
   EPPROV_ToneEndptDisconnected, /* Endpt disconnected */
   EPPROV_ToneAcLoss,            /* Loss of AC power */
   EPPROV_ToneLowBattery,        /* Low battery */
   EPPROV_ToneBadBattery,        /* Bad battery */
   EPPROV_ToneOverTempBattery,   /* Battery over temperature */
   EPPROV_PlayZeroDurationPkt,
   EPPROV_FixedDtmfPower,
   EPPROV_CustomCWCIDCfgEnable,  /* Controls whether EPPROV_CASLevelCfg, etc. are used */
   EPPROV_CASLevelCfg,           /* Custom CAS tone level in dBm */
   EPPROV_OffhookFSKLevelCfg,    /* Custom FSK tone level in dBm */
   EPPROV_OnhookFSKLevelCfg,     /* Custom FSK tone level in dBm */
   EPPROV_VMWIOSIDuration,
   EPPROV_AdjustedFSKLevelCfg,
   EPPROV_DlcxOsiDelay,
   EPPROV_ClidDateMissingAction,          /* Not used */

/*
** E-line package-specific defines
*/

   /*
   ** Pulsed signals
   */
   EPPROV_InitRing            = 800,      /* Not used */
   EPPROV_LoopClose,                      /* Not used */
   EPPROV_LoopOpen,                       /* Not used */
   EPPROV_EnableMetering,                 /* Not used */
   EPPROV_MeteringBurst,                  /* Not used */
   EPPROV_MeteringFrequency,              /* Effective on next vrgEndptSignal (EPSIG_METERING_BURST) */
   EPPROV_NoBattery,                      /* Not used */
   EPPROV_NormalPolarity,                 /* Not used */
   EPPROV_ReducedBattery,                 /* Not used */
   EPPROV_ReversePolarity,                /* Not used */


   /* Cadence Ringing base enum (i.e. cr(0)) */
   EPPROV_CadenceRingBase     = 1000,     /* Effective on next vrgEndptSignal (ring signal) */

   /*** DO NOT insert anything here!! ***/

   /* Cadence Ringing max enum (i.e. cr(127)) */
   EPPROV_CadenceRingMax = ( EPPROV_CadenceRingBase + MAX_CADENCE_RING - 1 ),    /* Not used */

/*
** End of E-line package-specific defines
*/

   EPPROV_Pulse2DtmfConvert   = 2000,     /* Effective on next vrgEndptCreate for the specific line*/

/*
** Enhanced NCS signalling specific defines
*/

   EPPROV_FaxDetection        = 2200,     /* Effective on next vrgEndptCreateConnection */
   EPPROV_DTMFPlayout,                    /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal for EPSIG_UPDATE_DTMFPLAYOUT */
   EPPROV_DtmfDbLevel,                    /* Effective on next vrgEndptSignal (ingress DTMF) or pulse to DTMF conversion */
   EPPROV_DtmfPulseTime,                  /* Effective on next vrgEndptSignal (ingress DTMF) or pulse to DTMF conversion */

   EPPROV_Rfc2833ToneLevel,               /* Tone Power Level over-ride */

   EPPROV_PcDiagTestsStart    = 2400,     /* Not used */
   EPPROV_PcDiagTestsClear,               /* Not used */
   EPPROV_PcDiagTestsValid,               /* Not used */
   EPPROV_PcDiagTestsResult,              /* Not used */

   EPPROV_HighVring           = 2600,     /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_PowerRingFrequency,             /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_RingWaveform,                   /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_RingVoltage,                    /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_RingDCOffset,                   /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_RingOffsetCal,                  /* Effective on next vrgEndptCreate for the specific line
                                          ** or on next vrgEndptSignal (EPSIG_RING_WAVEFORM) */
   EPPROV_LoadBalancing,                  /* Not used */

   /*Items for notifying when line tests is in progress or done*/
   EPPROV_LineTestInProgress = 2800,
   EPPROV_LineTestDone,

   EPPROV_Flexicalc,                      /* Effective on next vrgEndptInit */
   EPPROV_PreferredVBDCodec,              /* Effective on next vrgEndptCreateConnection or vrgEndptModifyConnection */

   /*Item to store the locale seen at the last voice start*/
   EPPROV_LastLocale,

   /* egress dtmf detection */
   EPPROV_EgressDtmfDetection,

/*
** SIP specific defines
*/
   EPPROV_HookFlashRelay,
   EPPROV_PreferredPLCAlg,                /* Effective on next vrgEndptCreateConnection or vrgEndptModifyConnection */

   EPPROV_LastItem,                       /* Must be the last item */

} EPPROV;

typedef struct
{
   char  date[CLASS_DATE_SIZE + 1];          /* date string */
   char  number[CLASS_MAX_NUMBER_SIZE + 1];  /* phone number string */
   char  name[CLASS_MAX_NAME_SIZE + 1];      /* name string */
   char  reasonNoNumber;                     /* reason no number (ex. "P") */
   char  reasonNoName;                       /* reason no name (ex. "P") */
} EPCLIDRX_DATA;


/*
** Console command parameters
*/
typedef struct
{
   unsigned int arg[8];
} EPCMD_PARMS;


typedef struct
{
   int       lineId;
   EPTYPE    endptType;
} ENDPT_STATE;


/*
** Endpt initialization structure
*/
typedef struct
{
   /* current country code based on nvol settings */
   VRG_COUNTRY    country;

   /* flag for boosted loop current, per-endpoint */
   UINT32         bBoostedLoopCurrent[ VOICE_MAX_PHYS_ENDPT ];

} ENDPT_INIT_CFG;

typedef enum
{
   VRG_LT_VOLT=0,
   VRG_LT_IMPEDANCE,
   VRG_LT_OFFHOOK,
   VRG_LT_REN,
   VRG_LT_SELF,
} ENDPT_LT_ID;

/* Resistive fault test results (deci-ohms) */
typedef struct
{
   int tg; /* Tip-ground impedance (centiohms) */
   int rg; /* Ring-ground impedance */
   int tr; /* Tip-ring impedance */
} ENDPT_LT_IMP;

/* Foreign EMF test results */
typedef struct
{
   int tac; /* Tip, AC (millivolts) */
   int tdc; /* Tip, DC (mV) */
   int rac; /* Ring, AC (mV) */
   int rdc; /* Ring, DC (mV) */
} ENDPT_LT_VOLT;

/* Self-test results */
typedef struct
{
   int loop;    /* feed-current test result */
   int battery; /* on-hook voltage test result */
   int ring;    /* ring voltage (mV) */
   int cap;     /* capacitance (nF) */
} ENDPT_LT_SELF;

typedef struct
{
   union
   {
      ENDPT_LT_IMP imp;
      ENDPT_LT_VOLT volt;
      ENDPT_LT_SELF self;
      unsigned int      u32;
   } data;
} ENDPT_LT_RESULT;

/* --------------------------------------------------------------------------
** Callback functions that should be registered with the endpoint.
*/
/****************************************************************************
** FUNCTION:   endptEventCallback
**
** PURPOSE:    Endpoint event callback function prototype
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - the connection identifier (-1 if not applicable)
**             event       - the event
**             data        - additional data for the event
**             datap       - pointer to received data
**             length      - length of the received data
**
** RETURNS:    nothing
**
****************************************************************************/
typedef void (*endptEventCallback)( ENDPT_STATE *endptState, int cnxId,
                                    EPEVT event, void *datap, int length, int data );

/****************************************************************************
** FUNCTION:   endptRtpPacketCallback
**
** PURPOSE:    Endpoint connection packet callback
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - the connection id.
**             packet      - the endpt packet
**             length      - the endpt packet length including header
**
** RETURNS:    nothing
**
****************************************************************************/
typedef void (*endptPacketCallback)
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPPACKET      *packet,
   int            length
);

/****************************************************************************
** FUNCTION:   endptGetProvCallback
**
** PURPOSE:    Endpoint provisioned value callback
**
** PARAMETERS: lineId         - endpt indentifier
**             provItemId     - the enumerated id of the provisionable item
**             provItemValue  - pointer to the provisioned data value
**
** RETURNS:    nothing
**
****************************************************************************/
typedef EPSTATUS (*endptGetProvCallback)
(
   int            lineId,
   EPPROV         provItemId,
   void          *provItemValue
);

/****************************************************************************
** FUNCTION:   endptSetProvCallback
**
** PURPOSE:    Endpoint provisioned value callback
**
** PARAMETERS: lineId         - endpt indentifier
**             provItemId     - the enumerated id of the provisionable item
**             provItemValue  - pointer to the provisioned data value
**             length         - pointer to the length to set
**
** RETURNS:    nothing
**
****************************************************************************/
typedef EPSTATUS (*endptSetProvCallback)
(
   int            lineId,
   EPPROV         provItemId,
   void          *provItemValue,
   int            length
);

/****************************************************************************
** FUNCTION:   endptPacketReleaseCallback
**
** PURPOSE:    Callback handler invoked when the packet passed to endptRtpPacket
**             is released by the endpoint back to the caller.
**
** PARAMETERS: endptState  - endpt object.
**             cxid        - connection identifier
**             bufDesc     - buffer descriptor value passed to endptRtpPacket
**
** RETURNS:    nothing
**
****************************************************************************/
typedef void ( *endptPacketReleaseCallback )
(
   ENDPT_STATE   *endpt,
   int            cxid,
   unsigned int   bufDesc
);

/****************************************************************************
** FUNCTION:   endptTaskShutdownCallback
**
** PURPOSE:    Callback handler invoked just prior to the shutdown of
**             endpoint tasks.
**
** PARAMETERS: none
**
** RETURNS:    nothing
**
** NOTE:       This callback will be triggered in response to a call to
**             vrgEndptDeinit. Currently, it MUST be invoked within the
**             context of the task that invokes the endptRtpPacketCallback
**             (i.e. RTP procuder task). It may be invoked within
**             the context of other tasks in the future (depending on system
**             requirements).
**
**             This callback has been provided to support lame OSs (e.g. pSOS)
**             that only allow the creator of some resources (e.g. sockets) to
**             use those resources. If another task (e.g. RTP packet producer)
**             needs to use that resource, it needs to be shared. Subsequently,
**             the shared resource needs to be freed from *within the context
**             of the task that it was shared with*. i.e. shared resources
**             should be freed within the context of this callback.
**
****************************************************************************/
typedef void ( *endptTaskShutdownCallback ) ( void );


/* ---- Function Prototypes ---------------------------------------------- */

/****************************************************************************
** FUNCTION:   vrgEndptInit
**
** PURPOSE:    Module initialization for the VRG endpoint. The endpoint
**             module is responsible for controlling a set of endpoints.
**             Individual endpoints are initialized using the vrgEndptInit() API.
**
** PARAMETERS: endptInitCfg             - pointer to endpt configuration block
**             notifyCallback           - Callback to use for event notification
**             packetCallback           - Callback to use for endpt packets
**             getProvisionCallback     - Callback to get provisioned values.
**                                        May be set to NULL.
**             setProvisionCallback     - Callback to get provisioned values.
**                                        May be set to NULL.
**             packetReleaseCallback    - Callback to release ownership of
**                                        endpt packet back to caller
**             taskShutdownCallback     - Callback invoked to indicate endpt
**                                        task shutdown
**             rtpStatsCallback         - Callback invoked to record rtp stats
**
** RETURNS:    EPSTATUS
**
****************************************************************************/
EPSTATUS vrgEndptInit
(
   ENDPT_INIT_CFG            *endptInitCfg,
   endptEventCallback         notifyCallback,
   endptPacketCallback        packetCallback,
   endptGetProvCallback       getProvisionCallback,
   endptSetProvCallback       setProvisionCallback,
   endptPacketReleaseCallback packetReleaseCallback,
   endptTaskShutdownCallback  taskShutdownCallback
);

/***************************************************************************
** FUNCTION:   vrgEndptDeinit
**
** PURPOSE:    VRG endpoint module shutdown - call once during system shutdown.
**             This will shutdown all endpoints and free all resources used by
**             the VRG endpt manager. (i.e. this function should free all resources
**             allocated in vrgEndptInit() and vrgEndptCreate()).
**
** PARAMETERS: none
**
** RETURNS:    EPSTATUS
**             This function should only return an error under catastrophic
**             circumstances. i.e. Something that cannot be fixed by re-invoking
**             the module initialization function.
**
** NOTE:       It is assumed that this function is only called after all endpoint
**             tasks have been notified of a pending application reset, and each
**             one has acknowledged the notification. This implies that each endpoint
**             task is currently blocked, waiting to be resumed so that they may
**             complete the shutdown procedure.
**
**             It is also assumed that no task is currently blocked on any OS
**             resource that was created in the module initialization functions.
**
****************************************************************************/
EPSTATUS vrgEndptDeinit( void );

/****************************************************************************
** FUNCTION:   vrgEndptCreate
**
** PURPOSE:    This function is used to create a VRG endpoint object.
**
** PARAMETERS: physId      (in)  Physical interface.
**             lineId      (in)  Endpoint line identifier.
**             endptState  (out) Created endpt object.
**
** RETURNS:    EPSTATUS
**
** NOTE:
****************************************************************************/
EPSTATUS vrgEndptCreate( int physId, int lineId, ENDPT_STATE *endptState );

/****************************************************************************
** FUNCTION:   vrgEndptDestroy
**
** PURPOSE:    This function is used to de-allocate a VRG endpoint object.
**
** PARAMETERS: endptState  (mod) Created endpt object.
**
** RETURNS:    EPSTATUS
**
** NOTE:
****************************************************************************/
EPSTATUS vrgEndptDestroy( ENDPT_STATE *endptState );

/****************************************************************************
** FUNCTION:   vrgEndptSignal
**
** PURPOSE:    Generate a signal on the endpoint (or connection)
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - connection identifier (-1 if not applicable)
**             signal      - signal type code (see EPSIG)
**             value       - signal value
**                            BR signal types - 1
**                            OO signal types - 0 == off, 1 == on
**                            TO signal types - 0 = stop/off, 1= start/on
**                            String types - (char *) cast to NULL-term string value
**              duration   - pulse duration (-1 if not used)
**              period     - pulse period (-1 if not used)
**              repetition - depending on the pulsed signal, this parameter
**                           has different meaning:
**                             - 'em': defines the report pulse count (rpc)
**                             - other pulsed signals: defines the repetition (rep)
**                           (-1 if not used)
**
** RETURNS:    EPSTATUS
**
****************************************************************************/
EPSTATUS vrgEndptSignal( ENDPT_STATE *endptState, int cnxId, EPSIG signal, unsigned long value, int duration, int period, int repetition );

/*****************************************************************************
**  FUNCTION:   vrgEndptCreateConnection
**
**  PURPOSE:    Function to create a connection
**
**  PARAMETERS: endptState  - state of the endpt object
**              cnxId       - connection identifier
**              cnxParam    - ptr to connection parameter block
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptCreateConnection( ENDPT_STATE *endptState, int cnxId, EPZCNXPARAM *cnxParam );

/*****************************************************************************
**  FUNCTION:   vrgEndptModifyConnection
**
**  PURPOSE:    Function to modify a connection
**
**  PARAMETERS: endptState  - state of the endpt object
**              cnxId       - connection identifier
**              cnxParam    - ptr to connection parameter block
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptModifyConnection( ENDPT_STATE *endptState, int cnxId, EPZCNXPARAM *cnxParam );

/*****************************************************************************
**  FUNCTION:   vrgEndptDeleteConnection
**
**  PURPOSE:    Function to delete a connection
**
**  PARAMETERS: endptState  - state of the endpt object
**              cnxId       - connection identifier
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptDeleteConnection( ENDPT_STATE *endptState, int cnxId );

/*****************************************************************************
** FUNCTION:   vrgEndptMuteConnection
**
** PURPOSE:    Toggle the mute status of a connection on the endpoint.
**
** PARAMETERS: endptState  - endpt object.
**             cnxId        - connection identifier
**             mute        - mute status for the connection
**
** RETURNS:    EPSTATUS
**
****************************************************************************/
EPSTATUS vrgEndptMuteConnection ( ENDPT_STATE *endptState, int cnxId, BOOL mute);

/*****************************************************************************
**  FUNCTION:   vrgEndptLinkInternal
**
**  PURPOSE:    Function to internally link or unlink two endpoints
**
**  PARAMETERS: endptState       - state of the endpt object
**              otherEndptState  - state of the other endpoint object
**              link             - TRUE to link, FALSE to unlink
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptLinkInternal( ENDPT_STATE *endptState, ENDPT_STATE *otherEndptState, BOOL link );

/****************************************************************************
** FUNCTION:   vrgEndptPacket
**
** PURPOSE:    Transmit a endpt packet to the endpoint. This function is asynchronous,
**             it does not wait for the data to be transmitted  before returning.
**             In addition, the buffer release mechanism is asynchronous.
**             The endpoint owns the packet passed to this function until a callback
**             is invoked releasing the packet back to the caller (endptPacketReleaseCallback).
**             The value of 'bufDesc' will be passed to the callback function so that
**             the caller can identify which packet is being released by the endpoint.
**
** PARAMETERS: endptState - endpt object.
**             epPacket   - pointer to the EPPACKET packet.
**             length     - the length of the endpt packet including header
**             bufDesc     - buffer descriptor value that uniquely identifies
**                          the packet. This value is returned in the
**                           callback invoked once the buffer has been completely
**                           transmitted. This value is only meaningful to the
**                           caller and is opaque to the endpoint.
**
** RETURNS:    EPSTATUS
**
** NOTE:       If this function does not return EPSTATUS_SUCCESS, it is the caller's
**             responsibility to free the RTP packet.
**
****************************************************************************/
EPSTATUS vrgEndptPacket( ENDPT_STATE *endptState, int cnxId, EPPACKET* epPacket, int length, unsigned int bufDesc);

/*****************************************************************************
** FUNCTION:   vrgEndptGetNumEndPoints
**
** PURPOSE:    Retrieve the number of endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of endpoints
**
****************************************************************************/
unsigned int vrgEndptGetNumEndpoints( void );

/*****************************************************************************
** FUNCTION:   vrgEndptGetNumFxsEndpoints
**
** PURPOSE:    Retrieve the number of FXS endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of FXS endpoints
**
****************************************************************************/
unsigned int vrgEndptGetNumFxsEndpoints( void );

/*****************************************************************************
** FUNCTION:   vrgEndptGetNumFxoEndpoints
**
** PURPOSE:    Retrieve the number of FXO endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of FXO endpoints
**
****************************************************************************/
unsigned int vrgEndptGetNumFxoEndpoints( void );

/*****************************************************************************
** FUNCTION:   vrgEndptGetNumDectEndpoints
**
** PURPOSE:    Retrieve the number of DECT endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of DECT endpoints
**
****************************************************************************/
unsigned int vrgEndptGetNumDectEndpoints( void );

/*****************************************************************************
** FUNCTION:   vrgEndptIsPstnLifeLineSupported
**
** PURPOSE:    Determines whether pstn life line is supported
**
** PARAMETERS: None
**
** RETURNS:    true if supported; false otherwise
**
****************************************************************************/
BOOL vrgEndptIsPstnLifeLineSupported( void );

/*****************************************************************************
**  FUNCTION:   vrgEndptCapabilities
**
**  PURPOSE:    Retrieve the capabilities for an endpoint
**
**  PARAMETERS: endptState   - state of the endpt object
**              capabilities - a pointer to the capabilities struct to populate
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptCapabilities( ENDPT_STATE *endptState, EPZCAP* capabilities );

#if defined( BRCM_NTR_SUPPORT )
/*****************************************************************************
**  FUNCTION:   vrgEndptNtrCmd
**
**  PURPOSE:    Function to update PCM feedback divider control registers for NTR
**
**  PARAMETERS: endptState  - state of the endpt object
**              EPNTR_PARMS - ptr to NTR parameter block
**
**  RETURNS:    EPSTATUS
**
**  NOTE:       This function is overloaded to either (i) set the PCM feedback
**              registers or to (ii) get the register values for the MIPS count
**              register as well as the PCM NTR register.  This is decided by
**              the value of 'epNtrParm->ntrAction'.  In both cases,
**              'tNtrParm.pcmStepsAdjust' and 'tNtrParm.bNtrEnbl' are copied to
**              kernel space, and upon return from the ioctl, will then copy
**              the values of 'epNtrParm->mipsCount' and 'epNtrParm->ntrCount'
**              to userspace.  It is up to the calling function / programmer to
**              realize that you cannot perform a get+set in just one call, and
**              thus to use the variables properly ( e.g. do not expect correct
**              values for 'epNtrParm->mipsCount' and 'epNtrParm->ntrCount'
**              when calling this function with 'epNtrParm->ntrAction' set to
**              SET_FEEDBACK )
******************************************************************************/
EPSTATUS vrgEndptNtrCmd( ENDPT_STATE *endptState, EPNTR_PARMS *epNtrParm );
#endif /* defined( BRCM_NTR_SUPPORT ) */

/*****************************************************************************
**  FUNCTION:   vrgEndptGetRtpStats
**
**  PURPOSE:    get RTP statistics
**
**  PARAMETERS: endptState  - endpt object
**              cnxId       - connection identifier
**              epRtpStats  - RTP stats
**              bReset      - Reset RTP stats after querying
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptGetRtpStats( ENDPT_STATE *endptState, int cnxId, EPZCNXSTATS* epRtpStats, BOOL bReset );

/****************************************************************************
** FUNCTION:   vrgEndptConsoleCmd
**
** PURPOSE:    Display endpoint info to console
**
** PARAMETERS: endptState  - state of the endpt object
**             cnxId       - the connection index
**             cmd         - endpoint console command type
**
** RETURNS:    Nothing
**
** NOTE:
****************************************************************************/
EPSTATUS vrgEndptConsoleCmd( ENDPT_STATE *endptState, EPCONSOLECMD cmd, EPCMD_PARMS *consoleCmdParams );

/*****************************************************************************
**  FUNCTION:   vrgEndptSendCasEvt
**
**  PURPOSE:    Send CAS event to a given endpoint
**
**  PARAMETERS: endptState   - state of the endpt object
**              eventType    - CAS event type
**              event        - CAS event to send
**
**  RETURNS:    EPSTATUS
**
**  NOTE:
******************************************************************************/
EPSTATUS vrgEndptSendCasEvt( ENDPT_STATE *endptState, unsigned int casEvtType, unsigned int casCtlEvt );

/****************************************************************************
** FUNCTION:   vrgEndptGetHookStatus
**
** PURPOSE:    Get current Hook status of FXO line
**
** PARAMETERS: endptState  - state of the endpt object
**             cnxId       - the connection index
**             cmd         - endpoint console command type
**
** RETURNS:    Nothing
**
** NOTE:
****************************************************************************/
EPSTATUS vrgEndptGetHookStatus( EPCASSTATE *stat );

/****************************************************************************
** FUNCTION:   vrgEndptProvSet
**
** PURPOSE:    Set a value to the endpoint provisioning database
**             The application would use this API to store a value
**             in the endpoint provisioning database so that the
**             parameter's value is directly available to the endpoint.
**
** PARAMETERS: line        -  [IN]  Line id
**             itemId      -  [IN]  Provisioning item id
**             itemValue   -  [IN]  Pointer to the variable whose value needs to be
**                                  stored in the endpoint provisioning database
**             itemLength  -  [IN]  Length/Size of the variable whose value needs to be
**                                  stored in the endpoint provisioning database.
**
** RETURNS:    EPSTATUS
**
** NOTE:
****************************************************************************/
EPSTATUS vrgEndptProvSet( int line, EPPROV itemId, void* itemValue, int itemLength );

/****************************************************************************
** FUNCTION:   vrgEndptProvGet
**
** PURPOSE:    Get a value from the endpoint provisioning database
**             The application would use this API to get a value
**             that is currently stored in the endpoint provisioning database.
**
** PARAMETERS: line        -  [IN]  Line id
**             itemId      -  [IN]  Provisioning item id
**             itemValue   -  [OUT] Pointer to the variable that will be
**                                  filled with the current value in the
**                                  endpoint provisioning database
**             itemLength  -  [IN]  Length/Size of the variable whose value needs to be
**                                  stored in the endpoint provisioning database.
**
** RETURNS:    EPSTATUS
**
** NOTE: The caller of this function should allocate memory for itemValue
**
****************************************************************************/
EPSTATUS vrgEndptProvGet( int line, EPPROV itemId, void* itemValue, int itemLength );


/*****************************************************************************
** FUNCTION:   isEndptInitialized
**
** PURPOSE:    returns if endpoint has been initialized
**
** PARAMETERS: None
**
** RETURNS:    TRUE if endpoint has been initialized
**             otherwise FALSE
**
*****************************************************************************/
BOOL isEndptInitialized(void);


/* Deprecated */
#define DEPR   __attribute__ ((deprecated))
EPSTATUS vrgEndptDriverOpen(void) DEPR;
EPSTATUS vrgEndptDriverClose(void) DEPR;
EPSTATUS vrgEndptPrintf( char* fmt, va_list vList ) DEPR;
EPSTATUS vrgEndptProbeSet( int deviceId, int line, int reg, int regSize, void* probeValue, int probeValueSize, int indirectValue ) DEPR;
EPSTATUS vrgEndptProbeGet( int deviceId, int line, int reg, int regSize, void* probeValue, int probeValueSize, int indirectValue ) DEPR;
EPSTATUS vrgEndptLogOpen(void) DEPR;
EPSTATUS vrgEndptLogClose(void) DEPR;
void     vrgEndptSetRtpDroppedPacketResetCallback(void* callback) DEPR;

#endif  /* ENDPOINT_USER_H  */
