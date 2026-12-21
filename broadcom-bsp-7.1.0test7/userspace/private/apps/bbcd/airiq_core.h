/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifndef __HEADER_AIRIQ_CORE__
#define __HEADER_AIRIQ_CORE__

#include <gio/gio.h>
#include "config.h"
#ifndef RUN_SIMULATION
#include "cms.h"
#endif

typedef enum
{
   SCAN_MODE_ONESHOT = 0,
   SCAN_MODE_CONTINUOUS,
   SCAN_MODE_MAX
}ScanMode;

typedef enum
{
   SCAN_TYPE_INVALID = 0,
   SCAN_TYPE_CHQ,
   SCAN_TYPE_SPEC,
   SCAN_TYPE_PER,
   SCAN_TYPE_EQU,
   SCAN_TYPE_MAX,
}ScanType;

typedef enum
{
   SCAN_BAND_ALL = 0,
   SCAN_BAND_2P4G,
   SCAN_BAND_5GL,
   SCAN_BAND_5GM,
   SCAN_BAND_5GU,
   SCAN_BAND_MAX,
}ScanBand;

#define INT_PER_CHANNEL      (4)
#define MAX_CHANNELS          (38)

typedef struct {
   guint32          Timestamp;
   guint32          InterfererType;
   guint32          InterfererId;
   guint32          ChanUtil;
   gint32            RssiDbm;
   guint32          FreqKhz;
   guint32          ImpactedChannelCount;
   gchar            ImpactedChannels[BUFLEN_256];
} IntEvent;

typedef struct _ChannelInt
{
   guint32 int_type;
   guint32 channel_util;
}ChannelInt;

typedef struct _ChannelUtil
{
   guint32 channel_num;
   guint32 non_wlan_util;
   guint32 total_util;
   ChannelInt channel_int[INT_PER_CHANNEL];
}ChannelUtil;

typedef struct _ChUtilWIntData
{
   guint32 time_stamp;
   guint32 seq_number;
   guint32 ch_entries;
   ChannelUtil cu_array[MAX_CHANNELS];
}ChUtilWIntData;

typedef struct
{
   ChUtilWIntData *channel_util;
   GPtrArray *int_event;
}ScanResultChUtil;

typedef struct{
   gchar peakDb;
   gchar magDb;
}AirIQFFTBin;

typedef struct __attribute__((__packed__)) _AirIQFFTData{
   guchar endian;   /*0: big; 1:little*/
   guchar offset;     /*offset of fft data in the buffer*/
   gshort  totalLen; /*total len of buffer: including header length plus fft data*/
   guint32 timeStamp;
   guint32 binCount;
   guint32 startFreqKhz;
   guint32 stopFreqKhz;
   guint32 band;
   guint32 fftResHz;
}AirIQFFTData;


typedef enum
{
   AIRIQ_EVENT_ONLINE_CHANGE = 0,
   AIRIQ_EVENT_SCAN_COMPLETE,
   AIRIQ_EVENT_DATA_RECEIVED,
   AIRIQ_EVENT_MAX   
}AirIQEvent;

/*BBC Air-IQ module registers airiq_handler, for example, scan result handler.*/
typedef gboolean (*airiq_handler)(guint32 type, guint32 subtype, void *data);

typedef enum
{
   AIRIQ_OK = 0,
   AIRIQ_ERROR,
   AIRIQ_EPARAM,
   AIRIQ_EOFFLINE,
   AIRIQ_EDBUS,
   AIRIQ_EMSTART,
   AIRIQ_EUP,
   AIRIQ_MAX,
}AirIQResult;

GPtrArray *airiq_core_wliface_get(void);
guint32 airiq_core_start_scan(const char *iface, 
         ScanMode mode, 
         ScanType type,
         airiq_handler scan_handler);

guint32 airiq_core_stop_scan(void);

guint32 airiq_core_init(airiq_handler state_handler);
guint32 airiq_core_uninit(void);

#endif
