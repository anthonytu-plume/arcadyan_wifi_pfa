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
*
*    Filename: endpt.h
*
****************************************************************************
*    Description:
*
*      Endpoint abstraction layer.
*
****************************************************************************/

#ifndef ENDPT_H
#define ENDPT_H

/* ---- Include Files ---------------------------------------------------- */
#include <env.h>
#include <endpoint_api.h>
#include <codec.h>
#include <bosTypes.h>
#include <bcm_country.h>
#include <casCtl.h>
#include <endian.h>
/* ---- Constants and Types ---------------------------------------------- */

/* MIB value for Tone Detection */
#define MIB_TONE_DET_ALL_ENABLED            1
#define MIB_TONE_DET_ALL_DISABLED           2
#define MIB_TONE_DET_V18ALARMPOS_DISABLED   3
#define MIB_TONE_DET_ALARMPOS_DISABLED      4
#define MIB_TONE_DET_V18_DISABLED           5

/* Tone Detection mode */
#define EPTONEDET_FAX_DISABLED         0x80
#define EPTONEDET_MODEM_DISABLED       0x40
#define EPTONEDET_V18BAUDOT_DISABLED   0x20
#define EPTONEDET_V18PREAMBLE_DISABLED 0x10
#define EPTONEDET_V18ASCII_DISABLED    0x08
#define EPTONEDET_ALL_V18_DISABLED     (EPTONEDET_V18BAUDOT_DISABLED|EPTONEDET_V18PREAMBLE_DISABLED|EPTONEDET_V18ASCII_DISABLED)
#define EPTONEDET_ALL_DISABLED         (EPTONEDET_FAX_DISABLED|EPTONEDET_MODEM_DISABLED|EPTONEDET_ALL_V18_DISABLED)

#define VRG_ENDPT_NO_RING_INTERLEAVE   0xABBA

/*
 * The power (a priori) of a 1mW, 1.5kHz sine wave (assuming zero gain)
 * is represented by (<amplitude>^2)/2 where <amplitude> = 22656 (the digital
 * equivalent of peak amplitude).
 * Use this value in a decibel calculation
 * e.g. <measured dbm> = 10*log10(<measured power>/DIALTONE_ENERGYZERO)
 */
#define DIALTONE_ENERGYZERO 256647168L

/*
** Maximum number of entries in the codec table array.  This
** number should really be tied to the number of supported cnxs. */
#define VRG_CODEC_TABLE_MAX_ROW_ENTRY      4

/* Maximum size of the output buffer for the EPCMD_VHD_STATS_FROM_CNX endpt
 * command. */
#define MAX_EPCMD_VHD_STATS_FROM_CNX_BUFFER_SIZE 750

/* Get/set macros for RTPPACKET structure  - access to (non-bit field) RTPPACKET member
 * variables should be made through these macros. The macros resolve alignment issues
 * that may occur if the endpoint produces or consumes an RTP packet that isn't 32-bit aligned. */
#define RTPPACKET_GET_SEQNUM( rtp ) ( (rtp)->seq[0] << 8 | (rtp)->seq[1] )

#define RTPPACKET_SET_SEQNUM( rtp, val ) ((rtp)->seq[0] = (UINT8)((( val ) & 0xff00 ) >> 8), \
                                          (rtp)->seq[1] = (UINT8)(( val ) & 0x00ff ))

#define RTPPACKET_GET_TIMESTAMP( rtp ) ((rtp)->ts[0] << 24 | (rtp)->ts[1] << 16 | \
                                          (rtp)->ts[2] << 8 | (rtp)->ts[3] )

#define RTPPACKET_SET_TIMESTAMP( rtp, val ) ((rtp)->ts[0] = (UINT8)((( val ) & 0xff000000 ) >> 24),  \
                                            (rtp)->ts[1] = (UINT8)((( val ) & 0x00ff0000 ) >> 16),  \
                                            (rtp)->ts[2] = (UINT8)((( val ) & 0x0000ff00 ) >> 8),   \
                                            (rtp)->ts[3] = (UINT8)(( val ) & 0x000000ff ))

#define RTPPACKET_IS_VALID_VERSION( rtp ) ( (rtp)->version == 0x2 )


#if __BYTE_ORDER == __BIG_ENDIAN

#define RTPPACKET_GET_SSRC( rtp ) ((rtp)->ssrc[0] << 24 | (rtp)->ssrc[1] << 16 | \
                                          (rtp)->ssrc[2] << 8 | (rtp)->ssrc[3] )

#define RTPPACKET_SET_SSRC( rtp, val ) ((rtp)->ssrc[0] = (UINT8)((( val ) & 0xff000000 ) >> 24), \
                                         (rtp)->ssrc[1] = (UINT8)((( val ) & 0x00ff0000 ) >> 16), \
                                         (rtp)->ssrc[2] = (UINT8)((( val ) & 0x0000ff00 ) >> 8),  \
                                         (rtp)->ssrc[3] = (UINT8)(( val ) & 0x000000ff ))
#else
#define RTPPACKET_GET_SSRC( rtp ) ((rtp)->ssrc[3] << 24 | (rtp)->ssrc[2] << 16 | \
                                          (rtp)->ssrc[1] << 8 | (rtp)->ssrc[0] )

#define RTPPACKET_SET_SSRC( rtp, val ) ((rtp)->ssrc[3] = (UINT8)((( val ) & 0xff000000 ) >> 24), \
                                         (rtp)->ssrc[2] = (UINT8)((( val ) & 0x00ff0000 ) >> 16), \
                                         (rtp)->ssrc[1] = (UINT8)((( val ) & 0x0000ff00 ) >> 8),  \
                                         (rtp)->ssrc[0] = (UINT8)(( val ) & 0x000000ff ))
#endif


/* Signal Direction */
typedef enum
{
   EPSIG_DIRECTION_EGRESS_OFF,
   EPSIG_DIRECTION_EGRESS_ON,
   EPSIG_DIRECTION_INGRESS_OFF,
   EPSIG_DIRECTION_INGRESS_ON,
   EPSIG_DIRECTION_BOTH_OFF,
   EPSIG_DIRECTION_BOTH_ON
} EPSIG_DIRECTION;


/** SLIC/SLAC Modes. */
typedef enum
{
   EPSLIC_MODE_LCF,               /**< Loop Current Forward. */
   EPSLIC_MODE_STANDBY,           /**< Stand-by. */
   EPSLIC_MODE_LCFO,               /**< Loop Current Forward Off (Disconnect). */
   EPSLIC_MODE_RING
} EPSLICMODE;

/* DTMF tone on/off */
typedef enum
{
   EPDTMFACT_TONEON = 0,
   EPDTMFACT_TONEOFF,
   EPDTMFACT_EGRESS_TONEON,
   EPDTMFACT_EGRESS_TONEOFF,
} EPDTMFACT;

typedef enum
{
   EPDTMFINJECT_INGOFF = 0,
   EPDTMFINJECT_INGON,        /* Inject DTMF to the ingress direction */
} EPDTMFINJECT;

/* Tone relay parameters */
typedef enum DTMF_RELAY_TYPE
{
   DTMF_RELAY_RFC2833_DISABLED,
   DTMF_RELAY_RFC2833_ENABLED,
   DTMF_RELAY_RFC2833_SUBTRACT
} DTMF_RELAY_TYPE;

/* Preferred VBD codec */
typedef enum
{
   EPVBDCODEC_NONE,
   EPVBDCODEC_PCMU,
   EPVBDCODEC_PCMA

} EPPREFERREDVBDCODEC;

#if 0
/* Tone Detection mode */
typedef enum
{
   EPTONEDET_ALL_ENABLED,
   EPTONEDET_ALL_DISABLED,
   EPTONEDET_V18ALARMPOS_DISABLED,
   EPTONEDET_ALARMPOS_DISABLED

} EPTONEDETMODE;
#endif

/* Metering burst frequency */
typedef enum
{
   PULSE_SIGNAL_FREQ_12KHZ = 12000,
   PULSE_SIGNAL_FREQ_16KHZ = 16000,

} EPPULSESIGFREQUENCY;


/*
** Connection T.38 specific statistics
*/
typedef struct
{
   UINT32     txpg;             /* pages sent */
   UINT32     rxpg;             /* pages received */

} EPZT38CNXSTATS;

/*
** RTP header format
** NOTE: The first six fields are bit-length specific.
**       The RTP payload directly follows the RTP header.
*/
typedef struct {

#if __BYTE_ORDER == __BIG_ENDIAN
    UINT8  version:2;   /* protocol version */
    UINT8  p:1;         /* padding flag */
    UINT8  x:1;         /* header extension flag */
    UINT8  cc:4;        /* CSRC count */
    UINT8  m:1;         /* marker bit */
    UINT8  pt:7;        /* payload type */
#else
    UINT8  cc:4;        /* CSRC count */
    UINT8  x:1;         /* header extension flag */
    UINT8  p:1;         /* padding flag */
    UINT8  version:2;   /* protocol version */
    UINT8  pt:7;        /* payload type */
    UINT8  m:1;         /* marker bit */
#endif
    UINT8  seq[2];      /* 16-bit sequence number */
    UINT8  ts[4];       /* 32-bit timestamp */
    UINT8  ssrc[4];     /* synchronization source */
} RTPPACKET;

/*
** RTCP common header format
*/
typedef struct
{
#if __BYTE_ORDER == __BIG_ENDIAN
   /***************************
    * First octet contains:
    *    UINT8    version  : 2
    *    UINT8    p        : 1
    *    UINT8    rc       : 5
    **************************/
   UINT8    version:2;   /* protocol version */
   UINT8    p:1;         /* padding flag */
   UINT8    rc:5;        /* rc count */
   UINT8    packetType;
   UINT16   length;
#else
   UINT8    rc:5;        /* rc count */
   UINT8    p:1;         /* padding flag */
   UINT8    version:2;   /* protocol version */
   UINT8    packetType;
   UINT16   length;
#endif
} RTCP_COMMON_HEADER;

/*
** Reason code associated with events reported from the endpoint module
** to the upper layer application.  It is up to the application receiving
** the event to use the reason code for event processing.
*/
typedef enum
{
   EPEVTREASON_PTSW,         /* Payload type switch. */
   EPEVTREASON_CNG,          /* CNG signal. */
   EPEVTREASON_EGRESS_CNG,   /* Egress CNG signal. */
   EPEVTREASON_V21flag,      /* V.21 flag. */
   EPEVTREASON_V21tone,      /* V.21 tone. */
   EPEVTREASON_BAUDOT,       /* V.18 Baudot tone and character. */
   EPEVTREASON_BAUDOT_SHORT, /* V.18 Baudot tone and character. Shorter duration (100ms instead of 110ms). */
   EPEVTREASON_EGRESS_BAUDOT_SHORT, /* V.18 Baudot tone and character. Shorter duration (100ms instead of 110ms). */
   EPEVTREASON_BELLTONE,     /* Bell 103 carrier. */
   EPEVTREASON_ANS,          /* V.25 ANS. */
   EPEVTREASON_EGRESS_ANS,   /* Egress V.25 ANS. */
   EPEVTREASON_prANS,        /* V.25 ANS with phase reversal. */
   EPEVTREASON_EGRESS_prANS, /* Egress V.25 ANS with phase reversal. */
   EPEVTREASON_CUSTTONE_INGRESS, /* Ingress custom tone detected */
   EPEVTREASON_CUSTTONE_EGRESS, /* Ingress custom tone detected */
   EPEVTREASON_DCN,          /* DCN signal. */
   EPEVTREASON_HDLC,         /* HDLC signal. */
} EPEVTREASON;

/*
** Reason code associated with a VBD_STOP event. For now, enxtended low
** energy is the only event of interest. More values may be introduced
** in the future.
*/
typedef enum
{
   EVEVTVDBSTOP_EXTLOWENERGY /* Extended low energy */
} EPEVTVBDSTOPREASON;

/*
** Definition of a single codec entry in the codec table array
*/
typedef struct VRG_CODEC_TABLE_ROW_ENTRY
{
   CODEC_TYPE  codec;      /* codec type */
   UINT16      maxCodec;   /* maximum number of simultaneous operation
                           ** of the assiocated codec type */

} VRG_CODEC_TABLE_ROW_ENTRY;


/*
** Definition of a single row of the codec table
**
** Each row is composed of 2 components:
**    1. an array of codec entries
**    2. number of elements in the array that is being used
*/
typedef struct VRG_CODEC_TABLE_ROW
{
   /* Array of codec entries */
   VRG_CODEC_TABLE_ROW_ENTRY  codecTableEntry[VRG_CODEC_TABLE_MAX_ROW_ENTRY];

   /* Number of entries used in the array */
   int                        codecTableNumEntry;


} VRG_CODEC_TABLE_ROW;

/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   endptCapabilities
**
** PURPOSE:    Retrieve the capabilities for an endpoint
**
** PARAMETERS: endptState     - endpt object.
**             capabilities   - a pointer to the capabilities struct to populate
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptCapabilities)
(
   ENDPT_STATE   *endptState,
   EPZCAP        *capabilities
);

/*
*****************************************************************************
** FUNCTION:   endptSignal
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
*****************************************************************************
*/
typedef EPSTATUS (*endptSignal)
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPSIG          signal,
   unsigned int   value,
   int            duration,
   int            period,
   int            repetition
);

/*
*****************************************************************************
** FUNCTION:   endptCreateConnection
**
** PURPOSE:    Function to create a connection
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - connection identifier
**             cnxParam    - ptr to connection parameter block
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptCreateConnection)
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPZCNXPARAM   *cnxParam
);

/*
*****************************************************************************
** FUNCTION:   endptModifyConnection
**
** PURPOSE:    Function to modify a connection
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - connection identifier
**             cnxParam    - ptr to connection parameter block
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptModifyConnection)
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPZCNXPARAM   *cnxParam
);

/*
*****************************************************************************
** FUNCTION:   endptDeleteConnection
**
** PURPOSE:    Function to delete a connection
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - connection identifier
**
** RETURNS:    EPSTATUS - if success, fills in statistics block
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptDeleteConnection)( ENDPT_STATE *endptState, int cnxId );


/*****************************************************************************
** FUNCTION:   endptLinkInternal
**
** PURPOSE:    Function to internally link two endpoints
**
** PARAMETERS:  endptState       - first endpt object.
**              otherEndptState  - second endpt object.
**              link             - whether or not to link or unlink.
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptLinkInternal)
(
   ENDPT_STATE *endptState,
   ENDPT_STATE *otherEndptState,
   BOOL         link
);

/*
*****************************************************************************
** FUNCTION:   endptPacket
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
**             bufDesc    - buffer descriptor value that uniquely identifies
**                          the packet. This value is returned in the
**                          callback invoked once the buffer has been completely
**                          transmitted. This value is only meaningful to the
**                          caller and is opaque to the endpoint.
**
** RETURNS:    EPSTATUS
**
** NOTE:       If this function does not return EPSTATUS_SUCCESS, it is the caller's
**             responsibility to free the RTP packet.
**
*****************************************************************************
*/
typedef EPSTATUS (*endptPacket)
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPPACKET      *epPacket,
   int            length,
   unsigned int   bufDesc
);


/*
*****************************************************************************
** FUNCTION:   endptConsoleCmd
**
** PURPOSE:    Display endpoint info to the console
**
** PARAMETERS: endptState  - endpt object.
**             cnxId       - the connection index
**             cmd         - endpoint console command type
**
** RETURNS:    nothing
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptConsoleCmd)
(
   ENDPT_STATE       *endptState,
   EPCONSOLECMD      cmd,
   EPCMD_PARMS       *pConsoleCmdParams
);


/*
*****************************************************************************
** FUNCTION:   endptPowerSourceChanged
**
** PURPOSE:    Notify endpoint of power source changed
**
** PARAMETERS: newPowerSource - 0: operating on AC
**                              1: operating on battery power
**
** RETURNS:    nothing
**
** NOTE:
*****************************************************************************
*/
typedef void (*endptPowerSourceChanged)
(
   int   newPowerSource
);


/*
*****************************************************************************
** FUNCTION:   endptRtpStatistics
**
** PURPOSE:    get RTP statistics
**
** PARAMETERS: endptState  - endpt object
**             cnxId       - connection identifier
**             epRtpStats  - RTP stats
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
typedef EPSTATUS (*endptRtpStatistics)
(
   ENDPT_STATE    *endptState,
   int            cnxId,
   EPZCNXSTATS    *epRtpStats,
   BOOL           bReset
);


/*
*****************************************************************************
** FUNCTION:   endptIsEnabled
**
** PURPOSE:    Determine if the endpoint is enabled.
**
** PARAMETERS: int lineId;
**
** RETURNS:    nothing
**
*****************************************************************************
*/
typedef void ( *endptIsEnabled )
(
   int               lineId,
   int             *enabled
);


#if defined( BRCM_NTR_SUPPORT )
/*
*****************************************************************************
** FUNCTION:   endptNtrCmd
**
** PURPOSE:    Either update PCM feedback registers in kernel space, or obtain latest counts
**
** PARAMETERS: endptState  - endpt object
**             ntrParms    - ntr parameters to set
**
** RETURNS:    EPSTATUS
**
*****************************************************************************
*/
typedef EPSTATUS ( *endptNtrCmd )
(
   ENDPT_STATE         *endpt,
   EPNTR_PARMS         *ntrParms
);
#endif /* BRCM_NTR_SUPPORT */

/*
*****************************************************************************
** FUNCTION:   endptT38Statistics
**
** PURPOSE:    Get T.38 stats from the endpoint.
**
** PARAMETERS: endptState  - endpt object.
**             cnxId        - connection identifier
**             epT38Stats  - T.38 stats
**
** RETURNS:    nothing
**
*****************************************************************************
*/
typedef void ( *endptT38Statistics )
(
   ENDPT_STATE       *endpt,
   int               cnxId,
   EPZT38CNXSTATS    *epT38Stats
);


/*
*****************************************************************************
** FUNCTION:   endptMuteConnection
**
** PURPOSE:    Toggle the mute status of a connection on the endpoint.
**
** PARAMETERS: endptState  - endpt object.
**             cnxId        - connection identifier
**             mute        - mute status for the connection
**
** RETURNS:    EPSTATUS
**
*****************************************************************************
*/
typedef EPSTATUS ( *endptMuteConnection )
(
   ENDPT_STATE       *endpt,
   int               cnxId,
   BOOL              mute
);

/*
*****************************************************************************
** FUNCTION:   endptSetCasState
**
** PURPOSE:    To set the CAS state of a given endpoint. Used by external CAS.
**
** PARAMETERS: endptState  - endpt object.
**             lineId      - line number
**             casState    - New CAS state to set to the given endpoint
**
** RETURNS:    EPSTATUS
**
*****************************************************************************
*/
typedef EPSTATUS ( *endptSendCasEvt )
(
   int                 lineId,
   CAS_CTL_EVENT_TYPE  casEvtType,
   CAS_CTL_EVENT       casCtlEvt
);

#endif  /* ENDPT_H  */
