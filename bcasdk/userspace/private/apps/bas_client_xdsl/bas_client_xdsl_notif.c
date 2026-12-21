/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

// adsl driver header should be at the top
// so can undef 'bool' afterwards
// there is a conflic of 'bool' definition in std libraries used by bas and adsl libraries
#include "AdslMibDef.h"
#include "devctl_adsl.h"
#include "DiagDef.h"

#ifdef bool // defined in <stdbool.h>
#undef bool
#endif

#include "bas_client_xdsl_notif.h"
#include "bas_client.h"
#include "bas_debug_log.h" // needed for BAS_LOG_MSG
#include "bas_defines.h"

#include <fcntl.h>
#include <errno.h>
#include <time.h>

#ifdef SUPPORT_DSL_BONDING
#define MAX_DSL_LINE    2
#else
#define MAX_DSL_LINE    1
#endif

extern bool gXdslClientConnected;
#define XDSL_STATUS_CHANGE  "xdslStatusChange"
#define XDSL_LOG            "xdslLog"

#define XDSL_MISC_EVENT     "xdslMiscEvent"
# define XDSL_MISC_EVENT_ID_ML_TRIGGER 0


#define  PRINT_STR_SIZE_128      128
#define  PRINT_STR_SIZE_256      256

//#define EVENT_INFO_PRINT

#define STRINGIZE_MACRONAME(x)  #x

typedef struct {
    unsigned int pNum;
    const char**p;
} paramName_t;
const char *phy_reset_param[] = { STRINGIZE_MACRONAME(DSL_PHY_RESET), STRINGIZE_MACRONAME(DSL_PHY_DOWNLOAD) };
paramName_t phy_reset_param_name = {sizeof(phy_reset_param)/sizeof(char *), &phy_reset_param[0]};

const char *state_change_param[] = { STRINGIZE_MACRONAME(BCM_ADSL_LINK_UP), STRINGIZE_MACRONAME(BCM_ADSL_LINK_DOWN),
                                     STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G992_EXCHANGE), STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G992_CHANNEL_ANALYSIS),
                                     STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G992_STARTED), STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G993_EXCHANGE),
                                     STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G993_CHANNEL_ANALYSIS), STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_GFAST_STARTED),
                                     STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G993_STARTED), STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G994),
                                     STRINGIZE_MACRONAME(BCM_ADSL_G994_NONSTDINFO_RECEIVED), STRINGIZE_MACRONAME(BCM_ADSL_EVENT),
                                     STRINGIZE_MACRONAME(BCM_ADSL_ATM_IDLE), STRINGIZE_MACRONAME(BCM_ADSL_G997_FRAME_SENT),
                                     STRINGIZE_MACRONAME(BCM_ADSL_G997_NSF_FRAME_RECEIVED), STRINGIZE_MACRONAME(BCM_ADSL_G997_NSF_FRAME_SENT),
                                     STRINGIZE_MACRONAME(BCM_ADSL_G997_DATAGRAM_FRAME_RECEIVED), STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G992_CHANNEL_ANALYSIS),
                                     STRINGIZE_MACRONAME(BCM_ADSL_TRAINING_G992_EXCHANGE), STRINGIZE_MACRONAME(BCM_ADSL_G997_DATAGRAM_FRAME_SENT)
                                     };
paramName_t state_change_param_name = {sizeof(state_change_param)/sizeof(char *), &state_change_param[0]};

const char *olr_param[] = { STRINGIZE_MACRONAME(OLR_TYPE_BSW), STRINGIZE_MACRONAME(OLR_TYPE_SRA),
                            STRINGIZE_MACRONAME(OLR_TYPE_TIGA), STRINGIZE_MACRONAME(OLR_TYPE_RPA),
                            STRINGIZE_MACRONAME(OLR_TYPE_FRA), STRINGIZE_MACRONAME(OLR_TYPE_RPA)
                            };
paramName_t olr_param_name = {sizeof(olr_param)/sizeof(char *), &olr_param[0]};

const char *link_defect_param[] = { STRINGIZE_MACRONAME(LINK_DEFECT_LOS), STRINGIZE_MACRONAME(LINK_DEFECT_LOF),
                            STRINGIZE_MACRONAME(LINK_DEFECT_LOM), STRINGIZE_MACRONAME(LINK_DEFECT_SES),
                            STRINGIZE_MACRONAME(LINK_DEFECT_LCD), STRINGIZE_MACRONAME(LINK_DEFECT_LOR)
                            };
paramName_t link_defect_param_name = {sizeof(link_defect_param)/sizeof(char *), &link_defect_param[0]};

const char *defect_defect_param1[] = { "OFF", "ON" };
paramName_t defect_defect_param1_name = {sizeof(defect_defect_param1)/sizeof(char *), &defect_defect_param1[0]};

const char *rfi_param[] = { STRINGIZE_MACRONAME(RFI_CHANGE), STRINGIZE_MACRONAME(RFI_WITH_LINK_DEFECT) };
paramName_t rfi_param_name = {sizeof(rfi_param)/sizeof(char*), &rfi_param[0]};

typedef struct {
    const char  *eventName;
    paramName_t *p0;
    paramName_t *p1;
} eventName_t;

eventName_t eventName[] = {
    {STRINGIZE_MACRONAME(EVENT_DSL_PHY_RESET), &phy_reset_param_name, NULL},
    {STRINGIZE_MACRONAME(EVENT_STATE_CHANGE), &state_change_param_name, NULL},
    {STRINGIZE_MACRONAME(EVENT_LPSELT_DONE), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_NE_15MIN_THRESHOLD), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_FE_15MIN_THRESHOLD), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_OLR_RX), &olr_param_name, NULL},
    {STRINGIZE_MACRONAME(EVENT_OLR_TX), &olr_param_name, NULL},
    {STRINGIZE_MACRONAME(EVENT_DTA), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_RATE_CHANGE_RX), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_RATE_CHANGE_TX), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_LINK_DEFECT_NE), &link_defect_param_name, &defect_defect_param1_name},
    {STRINGIZE_MACRONAME(EVENT_LINK_DEFECT_FE), &link_defect_param_name, &defect_defect_param1_name},
    {STRINGIZE_MACRONAME(EVENT_CO_L3_TRIGGER), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_CPE_L3_TRIGGER), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_ADMIN_STOP), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_ADMIN_START), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_MONITORED_MARGIN_TRIGGER), NULL, NULL},
    {STRINGIZE_MACRONAME(EVENT_PHY_DROP_REASON), (paramName_t *)-1, NULL},
    {STRINGIZE_MACRONAME(EVENT_RFI), &rfi_param_name, NULL}
};

typedef enum {
  SDR_NONE=0,               /* 0: no drop */
  SDR_CO_L3_TRIGGER,        /* 1: CO initiated L3 Power saving */
  SDR_CPE_L3_TRIGGER,       /* 2: CPE initiated L3 Power saving */
  SDR_ADMIN_STOP,           /* 3: Line stop by user */
  SDR_ADMIN_START,          /* 4: Line start by user */
  SDR_MONITOR_MARGIN_TRIGGER,   /* 5: CPE host retrain due to monitored margin trigger */
  SDR_NE_DEFECT,            /* Actual reason TBD */
  SDR_FE_DEFECT,            /* Actual reason TBD */
  SDR_FROM_PHY,             /* 6: Showtime drop reason reported from PHY*/
  SDR_NUMBER_OF_REASONS     /* */
} ShowtimeDropReason;

static const char *showtimeDropReasonNames[] =
{
  "NONE",
  "CO_L3_TRIGGER",
  "CPE_L3_TRIGGER",
  "ADMIN_STOP",
  "ADMIN_START",
  "CPE Host retrain due to monitored margin trigger",
  "NeDefect",
  "FeDefect",
  "Reason from PHY",
  "UNKNOWN"
};

typedef struct {
    unsigned int shDropReasonFromPHY;
    unsigned int shEvtTimestamp[SDR_NUMBER_OF_REASONS];
    unsigned int firstNeDefect;
    unsigned int firstFeDefect;
} ShowtimeReasonInfo;

ShowtimeReasonInfo showtimeReasonInfo[MAX_DSL_LINE];

static void clearShowtimeReasonInfo(unsigned lineId)
{
    ShowtimeReasonInfo *pShowtimeInfo = &showtimeReasonInfo[lineId];
    pShowtimeInfo->shDropReasonFromPHY = 0;
    pShowtimeInfo->firstNeDefect = 0;
    pShowtimeInfo->firstFeDefect = 0;
    memset((void *)pShowtimeInfo->shEvtTimestamp, 0, sizeof(pShowtimeInfo->shEvtTimestamp));
}

static void collectShowtimeReasonInfo(unsigned lineId, DrvEventEntry *pDrvEventEntry)
{
    ShowtimeReasonInfo *pShowtimeInfo = &showtimeReasonInfo[lineId];
    switch(pDrvEventEntry->event.code) {
        case EVENT_CO_L3_TRIGGER:
            pShowtimeInfo->shEvtTimestamp[SDR_CO_L3_TRIGGER] = pDrvEventEntry->event.timestamp;
            break;
        case EVENT_CPE_L3_TRIGGER:
            pShowtimeInfo->shEvtTimestamp[SDR_CPE_L3_TRIGGER] = pDrvEventEntry->event.timestamp;
            break;
        case EVENT_ADMIN_STOP:
            pShowtimeInfo->shEvtTimestamp[SDR_ADMIN_STOP] = pDrvEventEntry->event.timestamp;
            break;
        case EVENT_ADMIN_START:
            pShowtimeInfo->shEvtTimestamp[SDR_ADMIN_START] = pDrvEventEntry->event.timestamp;
            break;
        case EVENT_MONITORED_MARGIN_TRIGGER:
            pShowtimeInfo->shEvtTimestamp[SDR_MONITOR_MARGIN_TRIGGER] = pDrvEventEntry->event.timestamp;
            break;
        case EVENT_PHY_DROP_REASON:
            /* For G.fast, ignore the second event as it was the result of the fast-retrain(not the original reason) */
            if(0 == pShowtimeInfo->shDropReasonFromPHY) {
                pShowtimeInfo->shDropReasonFromPHY = pDrvEventEntry->event.param0;
                pShowtimeInfo->shEvtTimestamp[SDR_FROM_PHY] = pDrvEventEntry->event.timestamp;
            }
            break;
        case EVENT_LINK_DEFECT_NE:
            if(0==pShowtimeInfo->shEvtTimestamp[SDR_NE_DEFECT])
                pShowtimeInfo->shEvtTimestamp[SDR_NE_DEFECT] = pDrvEventEntry->event.timestamp;
            if(LINK_DEFECT_ON == pDrvEventEntry->event.param1)
                pShowtimeInfo->firstNeDefect |= (1 << pDrvEventEntry->event.param0);
            else {
                pShowtimeInfo->firstNeDefect &= ~(1 << pDrvEventEntry->event.param0);
                if(0 == pShowtimeInfo->firstNeDefect)
                    pShowtimeInfo->shEvtTimestamp[SDR_NE_DEFECT] = 0;
            }
            break;
        case EVENT_LINK_DEFECT_FE:
            if(0==pShowtimeInfo->shEvtTimestamp[SDR_FE_DEFECT])
                pShowtimeInfo->shEvtTimestamp[SDR_FE_DEFECT] = pDrvEventEntry->event.timestamp;
            if(LINK_DEFECT_ON == pDrvEventEntry->event.param1)
                pShowtimeInfo->firstFeDefect |= (1 << pDrvEventEntry->event.param0);
            else {
                pShowtimeInfo->firstFeDefect &= ~(1 << pDrvEventEntry->event.param0);
                if(0 == pShowtimeInfo->firstFeDefect)
                    pShowtimeInfo->shEvtTimestamp[SDR_FE_DEFECT] = 0;
            }
            break;
        default:
            break;
    }
}

# define BCMIN(a,b) ((a)<(b)? (a):(b))
# define BCMAX(a,b) ((a)>(b)? (a):(b))

static char *getShowtimeReasonInfo(unsigned lineId)
{
    static char showtimeReasonStr[PRINT_STR_SIZE_256];
    ShowtimeReasonInfo *pShowtimeInfo = &showtimeReasonInfo[lineId];
    char *pStr = showtimeReasonStr;
    
    if(pShowtimeInfo->shEvtTimestamp[SDR_CO_L3_TRIGGER])
        snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_CO_L3_TRIGGER]);
    else if(pShowtimeInfo->shEvtTimestamp[SDR_CPE_L3_TRIGGER])
        snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_CPE_L3_TRIGGER]);
    else if(pShowtimeInfo->shEvtTimestamp[SDR_ADMIN_STOP])
        snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_ADMIN_STOP]);
    else if(pShowtimeInfo->shEvtTimestamp[SDR_ADMIN_START])
        snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_ADMIN_START]);
    else if(pShowtimeInfo->shEvtTimestamp[SDR_MONITOR_MARGIN_TRIGGER])
        snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_MONITOR_MARGIN_TRIGGER]);
    else if(pShowtimeInfo->shEvtTimestamp[SDR_FROM_PHY]) {
        unsigned int value = pShowtimeInfo->shDropReasonFromPHY;
        if(0 == value)
            snprintf(pStr, PRINT_STR_SIZE_256, "%s\n", showtimeDropReasonNames[SDR_NONE]);
        else {
            int len = 0;
            if ((value>>kRetrainReasonNegativeMargin          )&0x1) {len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "DS Negative Margin for too long");}
            else
            if ((value>>kRetrainReasonCoMinMargin             )&0x1) {len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "DS Margin under CO configured minimum margin");}
            else {
                unsigned int firstDefect, firstNeDefect, firstFeDefect;
                firstNeDefect = pShowtimeInfo->shEvtTimestamp[SDR_NE_DEFECT];
                firstFeDefect = pShowtimeInfo->shEvtTimestamp[SDR_FE_DEFECT];
                firstDefect = firstNeDefect != 0 && firstFeDefect != 0 ?
                    BCMIN(firstNeDefect, firstFeDefect) : BCMAX(firstNeDefect, firstFeDefect);
                if(firstDefect) {
                    unsigned int defectBitmap;
                    if(firstDefect == firstFeDefect) {
                        defectBitmap = pShowtimeInfo->firstFeDefect;
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "FE DEFECT:");
                    }
                    else {
                        defectBitmap = pShowtimeInfo->firstNeDefect;
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "NE DEFECT:");
                    }
                    if(defectBitmap & DEFECT_LOS)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " LOS");
                    if(defectBitmap & DEFECT_LOF)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " LOF");
                    if(defectBitmap & DEFECT_LOM)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " LOM");
                    if(defectBitmap & DEFECT_SES)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " SES");
                    if(defectBitmap & DEFECT_LCD)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " LCD");
                    if(defectBitmap & DEFECT_LOR)
                        len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, " LOR");
                    len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "\n");
                }
#if 0
                if ((value>>kRetrainReasonLosDetector             )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "LOS Detector High");
                if ((value>>kRetrainReasonRdiDetector             )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "RDI Detector High");
                if ((value>>kRetrainReasonTooManyUsFEC            )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Too Many US FEC");
                if ((value>>kRetrainReasonCReverb1Misdetection    )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "C-Reverb1 misdetection");
                if ((value>>kRetrainReasonTeqDsp                  )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "TEQ DSP exception");
                if ((value>>kRetrainReasonAnsiTonePowerChange     )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "ANSI Tone power change needed");
                if ((value>>kRetrainReasonIfftSizeChange          )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "IFFT size change needed");
                if ((value>>kRetrainReasonRackChange              )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "R-ACK type change needed");
                if ((value>>kRetrainReasonVendorIdSync            )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Vendor Id sync needed");
                if ((value>>kRetrainReasonTargetMarginSync        )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Target Margin Sync needed");
                if ((value>>kRetrainReasonToneOrderingException   )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Tone ordering exception");
                if ((value>>kRetrainReasonCommandHandler          )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Command Handler Request");
                if ((value>>kRetrainReasonDslStartPhysicalLayerCmd)&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Start/Reset PHY Command received");
                if ((value>>kRetrainReasonUnknown                 )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Reason unknown");
                if ((value>>kRetrainReasonTrainingFailure         )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Training Failure");
                if ((value>>kRetrainReasonSes                     )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Too many SES");
                if ((value>>kRetrainReasonLorDetector             )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "LOR Detector High");
                
                if ((value>>kRetrainReasonConfigError               )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Configuration Error");
                if ((value>>kRetrainReasonTimeout                   )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Timeout Error");
                if ((value>>kRetrainReasonNoATUC                    )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "No ATUC found");
                if ((value>>kRetrainReasonNoCommonOPMode            )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "No Common Mode");
                if ((value>>kRetrainReasonNoCommonTPSTC             )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "NO Common TPSTC Found");
                if ((value>>kRetrainReasonShowtimeFailure           )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "Showtime Failure");
                if ((value>>kRetrainReasonG994NAKrcvd               )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "G994 received NAK from DSLAM");
                if ((value>>kRetrainReasonG994WrongMsgFormat        )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "G994 received message that does not meet standard compliance");
                if ((value>>kRetrainReasonG994cDTANoCommonMode      )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "G994 Forced cDTA: no common mode found");
                if ((value>>kRetrainReasonG994iDTANoCommonMode      )&0x1) len += snprintf(pStr+len, PRINT_STR_SIZE_256-len, "%s\n", "G994 Forced iDTA: no common mode found");
#endif
            }
        }
    }
    
    return showtimeReasonStr;
}

#define     TIMER_FREQUENCY     XDSL_NOTIF_TIMER_MS
#define     DELAY_10SECS        (TIMER_FREQUENCY * 10)

#define     STAT_BUF_SIZE       0x200000
#define     XDSL_DIAG_LOG_PROC_FILE_NAME    "/proc/xdsldiaglogs"
#ifdef SUPPORT_DSL_BONDING
const char  *trainingLogName[MAX_DSL_LINE][2]   = { {"/tmp/line0traininglog0", "/tmp/line0traininglog1"},
                                                    {"/tmp/line1traininglog0", "/tmp/line1traininglog1"} };
const char  *lineDropLogName[MAX_DSL_LINE]      = { "/tmp/line0droplog", "/tmp/line1droplog" };
#else
const char  *trainingLogName[MAX_DSL_LINE][2]   = { {"/tmp/line0traininglog0", "/tmp/line0traininglog1"} };
const char  *lineDropLogName[MAX_DSL_LINE]      = {"/tmp/line0droplog"};
#endif


static int  trainingLogId[MAX_DSL_LINE];
static int  delayReadingTL[MAX_DSL_LINE];

typedef struct _XdslLogInfo {
    int32_t reTrainOnStart;     /* 1 - enable, 0 - disable */
    int32_t numTrainingLogs;
    int32_t numLineDropLogs;
} XdslLogInfo;

typedef struct _XdslStatusChangeInfo {
    const char *uriOnLinkState;
    const char *uriOnReset;
} XdslStatusChangeInfo;

XdslLogInfo             *pXdslLogInfo = NULL, xdslLogInfo;
XdslStatusChangeInfo    *pXdslStatusChangeInfo = NULL, xdslStatusChangeInfo;

volatile double gLpSeltTimestamp[MAX_DSL_LINE] = {0};

static
void xdsl_set_lpselt_event_ts(int lineId)
{
    if ((0<=lineId) && (lineId<MAX_DSL_LINE))
    {
        struct timespec ts;
        timespec_get(&ts, TIME_UTC);
        gLpSeltTimestamp[lineId] = (double)(ts.tv_sec) + ts.tv_nsec*1e-9;
    }
}

double xdsl_get_lpselt_event_ts(int lineId)
{
    if ((0<=lineId) && (lineId<MAX_DSL_LINE))
        return gLpSeltTimestamp[lineId];
    return 0;
}

char gUrlMLService[1024];
char gUrlRestMLService[1024];
volatile int gDbQueueSizeMLService = 10;
#define DELAYED_EVENT_FOR_ML_MS 60000 // 1 min
volatile int gMLEventDelay = DELAYED_EVENT_FOR_ML_MS;

static
void xdsl_read_config_urlmlservice(BAS_ClientHandle client)
{
    /* adapted the implementation from BAS_Events_GetParamString (bas_client.c) */
    BAS_ObjectHandle object = BAS_Client_GetConfiguration(client, "services");

    gUrlMLService[0] = 0;
    
    if (object) {
        const char* string;
        if(NULL==(string = BAS_Object_GetString(object, "xdslMlService:url")))
            return;
        if (strlen(string) >= (size_t)sizeof(gUrlMLService))
            return;
        strlcpy(gUrlMLService, string, (int)sizeof(gUrlMLService));
    }
}

char* xdsl_get_config_urlmlservice()
{
    return gUrlMLService;
}

static
void xdsl_read_config_urlrestmlservice(BAS_ClientHandle client)
{
    /* adapted the implementation from BAS_Events_GetParamString (bas_client.c) */
    BAS_ObjectHandle object = BAS_Client_GetConfiguration(client, "services");

    gUrlRestMLService[0] = 0;
    
    if (object) {
        const char* string;
        if(NULL==(string = BAS_Object_GetString(object, "xdslMlService:urlRest")))
            return;
        if (strlen(string) >= (size_t)sizeof(gUrlRestMLService))
            return;
        strlcpy(gUrlRestMLService, string, (int)sizeof(gUrlRestMLService));
    }
}

char* xdsl_get_config_urlrestmlservice()
{
    return gUrlRestMLService;
}

static
void xdsl_read_config_dbqueuesize(BAS_ClientHandle client)
{
    /* adapted the implementation from BAS_Events_GetParamString (bas_client.c) */
    BAS_ObjectHandle object = BAS_Client_GetConfiguration(client, "services");

    int val;
    
    if (object) {
        if(true != BAS_Object_GetInt32(object, "xdslMlService:dbQueueSize",&val))
            return;
        if (val<0) val = -1;
        if (val>32767) val = 32767;
        gDbQueueSizeMLService = val;
    }
}

int xdsl_get_config_dbqueuesize()
{
    return gDbQueueSizeMLService;
}

static
void xdsl_read_config_mleventdelay(BAS_ClientHandle client)
{
    /* adapted the implementation from BAS_Events_GetParamString (bas_client.c) */
    BAS_ObjectHandle object = BAS_Client_GetConfiguration(client, "services");

    bool err = false;
    int val = DELAYED_EVENT_FOR_ML_MS;

    if (object) {
        if(true == BAS_Object_GetInt32(object, "xdslMlService:mlEventDelaySec",&val)) {
            if (val>0)
                val *= 1000;
            if (val<0)
                val = 0; // negative value (user input or overflow)  will be treated as "no trigger"
        }
        else
            err = true;
    }
    else
        err = true;

    gMLEventDelay = err?DELAYED_EVENT_FOR_ML_MS:val;
}

int xdsl_get_config_mleventdelay()
{
    return gMLEventDelay;
}

volatile bool gMlTriggerRequested = false;
void xdsl_set_event_ml_trigger(bool f)
{
    gMlTriggerRequested = f;
}

bool xdsl_get_event_ml_trigger()
{
    return gMlTriggerRequested;
}

#define XDSL_LOG_ENABLE             (NULL != pXdslLogInfo)
#define XDSL_STATUS_CHANGE_ENABLE   (NULL != pXdslStatusChangeInfo)

static BcmRet startDslDiagsLogging(void)
{
    return xdslCtl_DiagProcessDbgCommand(
        0,
        DIAG_DEBUG_CMD_STAT_SAVE_LOCAL,
        0,
        STAT_SAVE_LOCAL_STARTCONTINOUS,
        STAT_BUF_SIZE  /* #bytes to log */
        );
}

static BcmRet stopDslDiagsLogging(void)
{
    return xdslCtl_DiagProcessDbgCommand(
        0,
        DIAG_DEBUG_CMD_STAT_SAVE_LOCAL,
        0,
        STAT_SAVE_LOCAL_STOPLOGGING,
        0);
}

#define STAT_READ_BUF_SIZE  STAT_BUF_SIZE
static void getDslDiagsTrainingLog(int lineId)
{
    int diagLogFd, wrFd, nByteRd, nByteWr=0, nByteRdAccum=0;
    unsigned char *pBuf;
    
    if(NULL == (pBuf = malloc(STAT_READ_BUF_SIZE))) {
        BAS_LOG_ERROR(("Failed malloc(%d)\n", STAT_READ_BUF_SIZE));
        return;
    }
    diagLogFd = open(XDSL_DIAG_LOG_PROC_FILE_NAME, O_RDONLY);
    
    if(-1 != diagLogFd) {
        if(-1 != (wrFd = open(trainingLogName[lineId][trainingLogId[lineId]], O_WRONLY|O_CREAT|O_TRUNC))) {
            while(0 != (nByteRd = read(diagLogFd, (void *)pBuf, STAT_READ_BUF_SIZE))) {
                nByteWr = write(wrFd, (void *)pBuf, nByteRd);
                if(nByteWr != nByteRd) {
                    BAS_LOG_ERROR(("Failed(%d) writing to %s file!\n", errno, trainingLogName[lineId][trainingLogId[lineId]]));
                    break;
                }
                nByteRdAccum += nByteRd;
                if (nByteRdAccum >= STAT_BUF_SIZE) {
                    // reminder: STAT_BUF_SIZE and STAT_READ_BUF_SIZE serve different purposes
                    //           STAT_BUF_SIZE is passed to the driver
                    //           STAT_READ_BUF_SIZE is used for local read buffer
                    BAS_LOG_MSG(("Stopped reading training log at len %d\n", nByteRdAccum));
                    break;
                }
            }
            trainingLogId[lineId]++;
            trainingLogId[lineId] = trainingLogId[lineId]%2;
            close(wrFd);
#if 0
            if(nByteWr >= 6)
                printf("TL: nByteRd=%d, %02x %02x %02x %02x %02x %02x\n", nByteRd,
                    pBuf[nByteWr-6], pBuf[nByteWr-5], pBuf[nByteWr-4],
                    pBuf[nByteWr-3], pBuf[nByteWr-2], pBuf[nByteWr-1]);
#endif
        }
        else
            BAS_LOG_ERROR(("Failed(%d) to open/creat %s file!\n", errno, trainingLogName[lineId][trainingLogId[lineId]]));
        close(diagLogFd);
    }
    else
        BAS_LOG_ERROR(("Failed(%d) opening %s file!\n", errno, XDSL_DIAG_LOG_PROC_FILE_NAME));
    
    delayReadingTL[lineId] = -1;
    free(pBuf);
}

static void getDslDiagsLineDropLog(int lineId)
{
    int diagLogFd, wrFd, nByteRd, nByteWr=0, nByteRdAccum=0;
    unsigned char *pBuf;
    
    if(NULL == (pBuf = malloc(STAT_READ_BUF_SIZE))) {
        BAS_LOG_ERROR(("Failed malloc(%d)\n", STAT_READ_BUF_SIZE));
        return;
    }
    diagLogFd = open(XDSL_DIAG_LOG_PROC_FILE_NAME, O_RDONLY);
    
    if(-1 != diagLogFd) {
        if(-1 != (wrFd = open(lineDropLogName[lineId], O_WRONLY|O_CREAT|O_TRUNC))) {
            while(0 != (nByteRd = read(diagLogFd, (void *)pBuf, STAT_READ_BUF_SIZE))) {
                nByteWr = write(wrFd, (void *)pBuf, nByteRd);
                if(nByteWr != nByteRd) {
                    BAS_LOG_ERROR(("Failed(%d) writing to %s file!\n", errno, lineDropLogName[lineId]));
                    break;
                }
                nByteRdAccum += nByteRd;
                if (nByteRdAccum >= STAT_BUF_SIZE) {
                    // reminder: STAT_BUF_SIZE and STAT_READ_BUF_SIZE serve different purposes
                    //           STAT_BUF_SIZE is passed to the driver
                    //           STAT_READ_BUF_SIZE is used for local read buffer
                    BAS_LOG_MSG(("Stopped reading drop log at len %d\n", nByteRdAccum));
                    break;
                }
            }
            close(wrFd);
#if 0
            if(nByteWr >= 6)
                printf("*** DL: nByteRd=%d, %02x %02x %02x %02x %02x %02x\n", nByteRd,
                    pBuf[nByteWr-6], pBuf[nByteWr-5], pBuf[nByteWr-4],
                    pBuf[nByteWr-3], pBuf[nByteWr-2], pBuf[nByteWr-1]);
#endif
        }
        else
            BAS_LOG_ERROR(("Failed(%d) to open/creat %s file!\n", errno, lineDropLogName[lineId]));
        close(diagLogFd);
    }
    else
        BAS_LOG_ERROR(("Failed(%d) opening %s file!\n", errno, XDSL_DIAG_LOG_PROC_FILE_NAME));
    
    delayReadingTL[lineId] = -1;
    free(pBuf);
}

static BcmRet startDslEventLog(unsigned char lineId)
{
    BcmRet  bcmRet;
    char    oidStr[] = { kOidAdslPrivateEvtLogCtl, kOidAdslPrivateEvtLogStart};
    char    buf[1];
    long    bufLen=1;

    bcmRet = xdslCtl_SetObjectValue(lineId, oidStr, sizeof(oidStr), buf, &bufLen);
    return bcmRet;
}

static BcmRet stopDslEventLog(unsigned char lineId)
{
    BcmRet  bcmRet;
    char    oidStr[] = { kOidAdslPrivateEvtLogCtl, kOidAdslPrivateEvtLogStop};
    char    buf[1];
    long    bufLen=1;

    bcmRet = xdslCtl_SetObjectValue(lineId, oidStr, sizeof(oidStr), buf, &bufLen);
    return bcmRet;
}

static BcmRet getDslEvent(unsigned lineId, DrvEventEntry *pDrvEventEntry)
{
    BcmRet bcmRet;
    long          eventLen = sizeof(DrvEventEntry);
    char          oidStr[] = { kOidAdslPrivate, kOidAdslPrivateGetEvtLog};

    bcmRet = xdslCtl_GetObjectValue(lineId, oidStr, sizeof(oidStr), (char *)pDrvEventEntry, &eventLen);
    return bcmRet;
}

enum {
    MMIDX_SNR_MIN = 0
    ,MMIDX_SNR_MAX
    ,MMIDX_SNRM_MIN
    ,MMIDX_SNRM_MAX
    ,MMIDX_MAX
};

#define TONEDATA_BYTESIZE_MAX (1<<14) // 16k
static short toneDataSnr[TONEDATA_BYTESIZE_MAX>>1];
static short toneDataSnrm[TONEDATA_BYTESIZE_MAX>>1];
static struct {
    int dataExtObjIds[MMIDX_MAX];
    bool valid[MAX_DSL_LINE][MMIDX_MAX]; // set it to false when the corresponding dataObj has no valid data
    extObjInfo dataExtObjs[MAX_DSL_LINE][MMIDX_MAX];
} minMax = {
    {kExtObjSnrMin, kExtObjSnrMax, kExtObjSnrmMin, kExtObjSnrmMax}
};

static BCC_RESULT allocMinMaxObject(int lineId, int extObjId, extObjInfo* pExtObj) {
    if ((lineId<0)||(lineId>=MAX_DSL_LINE)
        ||(extObjId<0)||(extObjId>=kExtObjNum)
        || (pExtObj==NULL)
        || (pExtObj->size<=0))
        return Bcc_InvalidParam;
    if( BCMRET_SUCCESS != xdslCtl_ExtObjAlloc(lineId, extObjId, pExtObj) ) {
            BAS_LOG_ERROR(("Failed to allocate memory for ext obj id %d lineId=%d\n", extObjId, lineId));
            return Bcc_No_Data;
    }
    return Bcc_Success;
}

static BCC_RESULT allocMinMaxObjects() {
    int i, lineId;
    BCC_RESULT ret = Bcc_Success;
    for (lineId=0;lineId<MAX_DSL_LINE;lineId++)
    for (i=0;i<MMIDX_MAX;i++) {
        minMax.dataExtObjs[lineId][i].size = sizeof(short) * 8 * 1024; // 16k
        minMax.valid[lineId][i] = false;
        if ( Bcc_Success != allocMinMaxObject(lineId, minMax.dataExtObjIds[i], &minMax.dataExtObjs[lineId][i]) ) {
            ret = Bcc_No_Data;
            continue; // continue to try alloc for other objects anyway
        }
    }
    return ret;
};

static void freeMinMaxObjects() {
    int i, lineId;
    for (lineId=0;lineId<MAX_DSL_LINE;lineId++)
        for (i=0;i<MMIDX_MAX;i++) {
            xdslCtl_ExtObjFree(lineId, minMax.dataExtObjIds[i]);
        }
}

static bool calcMinMaxTrigger = false; // quickhack: this is to trigger calMinMax every other notification call
static void calcMinMax(int lineId) {
    // get the state line and if in Showtime, run min-max calc
    adslMibInfo adslMib;
    long adslMibSize = sizeof(adslMib);
    BcmRet ret;
    int i;

    if (lineId>=MAX_DSL_LINE) {
        BAS_LOG_ERROR(("Invalid lineId = %d\n", lineId));
        return;
    }

    ret = xdslCtl_GetObjectValue(lineId, NULL, 0, (char *)&adslMib, &adslMibSize);
    if (ret) {
        BAS_LOG_ERROR(("Failed to get mib for lineId = %d\n", lineId));
        return;
    }
    
    if ( adslMib.adslTrainingState != kAdslTrainingConnected ) {
        for (i=0;i<MMIDX_MAX;i++) {
            minMax.valid[lineId][i] = false;
        }
    }
    else {
        struct {
            char oidStr[2];
            short* data;
            long dataByteSize;            
        } toneDataReq[MMIDX_MAX] = {
            {{kOidAdslPrivate, kOidAdslPrivSNR}, &toneDataSnr[0], sizeof(toneDataSnr)}
            ,{{kOidAdslPrivate, kOidAdslPrivSNR}, &toneDataSnr[0], sizeof(toneDataSnr)}
            ,{{kOidAdslPrivate, kOidAdslPrivShowtimeMargin}, &toneDataSnrm[0], sizeof(toneDataSnrm)}
            ,{{kOidAdslPrivate, kOidAdslPrivShowtimeMargin}, &toneDataSnrm[0], sizeof(toneDataSnrm)}
        };
        
        // handling min and max in a single iteration
        for (i=0;i<MMIDX_MAX;i+=2) {
            short* toneData = NULL;
            int toneDataLen = 0;

            if (BCMRET_SUCCESS!=xdslCtl_GetObjectValue(lineId, toneDataReq[i].oidStr, sizeof(toneDataReq[i].oidStr), (char*)toneDataReq[i].data, &toneDataReq[i].dataByteSize)) {
                minMax.valid[lineId][i]
                    =minMax.valid[lineId][i+1]
                    =false;
                continue;
            }

            toneData = toneDataReq[i].data;
            toneDataLen = toneDataReq[i].dataByteSize >> 1;

            if ( (minMax.dataExtObjs[lineId][i].data == NULL) || ( (toneDataLen<<1) != minMax.dataExtObjs[lineId][i].size)) {
                xdslCtl_ExtObjFree(lineId, minMax.dataExtObjIds[i]);
                minMax.dataExtObjs[lineId][i].size = toneDataLen<<1;
                if( Bcc_Success != allocMinMaxObject(lineId, minMax.dataExtObjIds[i], &minMax.dataExtObjs[lineId][i]) ) {
                    minMax.valid[lineId][i]
                        =minMax.valid[lineId][i+1]
                        =false;
                    continue;
                }
            }
            if ( (minMax.dataExtObjs[lineId][i+1].data == NULL) || ( (toneDataLen<<1) != minMax.dataExtObjs[lineId][i+1].size)) {
                xdslCtl_ExtObjFree(lineId, minMax.dataExtObjIds[i+1]);
                minMax.dataExtObjs[lineId][i+1].size = toneDataLen<<1;
                if( Bcc_Success != allocMinMaxObject(lineId, minMax.dataExtObjIds[i+1], &minMax.dataExtObjs[lineId][i+1]) ) {
                    minMax.valid[lineId][i]
                        =minMax.valid[lineId][i+1]
                        =false;
                    continue;
                }
            }

            bool minUpd = true, maxUpd = true;
            if (minMax.valid[lineId][i]==false) {
                memcpy(minMax.dataExtObjs[lineId][i].data, toneData, (toneDataLen<<1));
                minUpd = false;
            }
            if (minMax.valid[lineId][i+1]==false) {
                memcpy(minMax.dataExtObjs[lineId][i+1].data, toneData, (toneDataLen<<1));
                maxUpd = false;
            }
            if ( minUpd || maxUpd ) {
                short *dstMin = (short*)minMax.dataExtObjs[lineId][i].data;
                short *dstMax = (short*)minMax.dataExtObjs[lineId][i+1].data;
                short *last = toneData+toneDataLen;
                for (; toneData < last; toneData++) {
                    short srcVal = *toneData;
                    if (minUpd) {
                        if (srcVal < *dstMin)
                            *dstMin = srcVal;
                        dstMin++;
                    }
                    if (maxUpd) {
                        if (srcVal > *dstMax)
                            *dstMax = srcVal;
                        dstMax++;
                    }
                }
            }
            minMax.valid[lineId][i]
                = minMax.valid[lineId][i+1]
                = true;
        }
    }
}

void xdsl_notification_init()
{
    allocMinMaxObjects(); // <-- want to alloc some memory for all lines right away
}

void xdsl_notification_cleanup()
{
    int i;
    
    freeMinMaxObjects(); // <-- free'ing memory alloced for snr(m) min-max data

    if((NULL != pXdslStatusChangeInfo) || (NULL != pXdslLogInfo)) {
        for(i=0; i<MAX_DSL_LINE; i++)
            if(BCMRET_SUCCESS != stopDslEventLog(i))
                BAS_LOG_ERROR(("stopDslEventLog(line%d) failed!\n", i));
        if(NULL != pXdslLogInfo) {
            if(BCMRET_SUCCESS != stopDslDiagsLogging())
                BAS_LOG_ERROR(("stopDslDiagsLogging() failed!\n"));
        }
        pXdslStatusChangeInfo   = NULL;
        pXdslLogInfo            = NULL;
    }
}

static volatile struct xdsl_notification_state_t {
    bool client_connected;
    bool config_changed;
} NOTIF_STATE = {0};

void xdsl_notification_change_connection(bool is_connected)
{
    NOTIF_STATE.client_connected = is_connected;
    if (is_connected)
        NOTIF_STATE.config_changed = true;
}

void xdsl_notification_change_config()
{
    NOTIF_STATE.config_changed = true;
}

int refreshNotifConfig(BAS_ClientHandle client)
{
    int i;

    // Special case:
    // when logs are enabled in the settings
    // this code triggeres retraining (if the corresponding option set)
    // , but also it will be triggered whenever there is a disconnect from BASP
    // so the quick fix is to use doRetrainOnLog which would indicate
    // whether 'logging' was already activated previously.
    bool doRetrainOnLog = false;

    //BAS_ObjectHandle gBASServerConfig = BAS_Client_GetConfiguration(client, "events"); <-- left this for reference

    xdsl_read_config_urlmlservice(client);
    xdsl_read_config_urlrestmlservice(client);
    xdsl_read_config_dbqueuesize(client);
    xdsl_read_config_mleventdelay(client);
    
    if (BAS_Events_GetEnabled(client, XDSL_STATUS_CHANGE))
        pXdslStatusChangeInfo = &xdslStatusChangeInfo;
    else
        pXdslStatusChangeInfo = NULL;
#if 0
    printf("%s:%d: %p\n", __FUNCTION__, __LINE__, pXdslStatusChangeInfo);
#endif
    if (BAS_Events_GetEnabled(client, XDSL_LOG)) {
        doRetrainOnLog = (NULL==pXdslLogInfo);
        pXdslLogInfo = &xdslLogInfo;
    }
    else {
        pXdslLogInfo = NULL;
    }
#if 0
    printf("%s:%d: %p\n", __FUNCTION__, __LINE__, pXdslLogInfo);
#endif
    if (XDSL_STATUS_CHANGE_ENABLE || XDSL_LOG_ENABLE)
    {
        if(XDSL_STATUS_CHANGE_ENABLE) {
            memset((void*)pXdslStatusChangeInfo, 0, sizeof(XdslStatusChangeInfo));
            // TODO
        }

        if(XDSL_LOG_ENABLE) {
            for(i=0; i<MAX_DSL_LINE; i++) {
                trainingLogId[i]    = 0;
                delayReadingTL[i]   = -1;
            }
            memset((void*)pXdslLogInfo, 0, sizeof(XdslLogInfo));
            BAS_Events_GetParamNumber(client, XDSL_LOG, "reTrainOnStart", &pXdslLogInfo->reTrainOnStart);
            BAS_Events_GetParamNumber(client, XDSL_LOG, "numTrainingLogs", &pXdslLogInfo->numTrainingLogs);
            BAS_Events_GetParamNumber(client, XDSL_LOG, "numLineDropLogs", &pXdslLogInfo->numLineDropLogs);
#if 0
            BAS_LOG_MSG(("reTrainOnStart=%d numTrainingLogs=%d numLineDropLogs=%d\n", pXdslLogInfo->reTrainOnStart, pXdslLogInfo->numTrainingLogs, pXdslLogInfo->numLineDropLogs));
#endif
            if(BCMRET_SUCCESS == startDslDiagsLogging()) {
                if(doRetrainOnLog && pXdslLogInfo->reTrainOnStart) {
                    for(i=0; i<MAX_DSL_LINE; i++)
                        if(BCMRET_SUCCESS != xdslCtl_ConnectionStart(i))
                            BAS_LOG_ERROR(("xdslCtl_ConnectionStart failed!\n"));
                }
            }
            else
                BAS_LOG_ERROR(("startDslDiagsLogging() failed!\n"));
        }

        for(i=0; i<MAX_DSL_LINE; i++) {
            if(BCMRET_SUCCESS != startDslEventLog(i))
                BAS_LOG_ERROR(("startDslEventLog(line%d) failed!\n", i));
        }

    } // end of if (XDSL_STATUS_CHANGE_ENABLE || XDSL_LOG_ENABLE)

    NOTIF_STATE.config_changed = false;
    
    return 0;
}

static bool is_active_ml_timer = false;
static int event_for_ml_timer[MAX_DSL_LINE] = {0};

void xdsl_notification_handler(BAS_Timer timer)
{
    UNUSED(timer);
    char status[32] = {0};
    DrvEventEntry drvEventEntry;
    int lineId;
    BcmRet bcmRet;
    BAS_MessageHandle message = NULL;
    BAS_ObjectHandle messageContent = NULL;
    
    BAS_ClientHandle client = BAS_EventLoop_GetTimerContext(timer);

    if (NULL==client) {
        PRINT_BAS_ERROR("Failed to get client handle", -1);
        return;
    }

    if (NOTIF_STATE.config_changed) {
        refreshNotifConfig(client);
    }

    if((calcMinMaxTrigger = !calcMinMaxTrigger))
        for(lineId=0;lineId<MAX_DSL_LINE;lineId++)
            calcMinMax(lineId);

    if(XDSL_LOG_ENABLE) {
        for(lineId=0; lineId<MAX_DSL_LINE; lineId++) {
            if(-1 != delayReadingTL[lineId]) {
                delayReadingTL[lineId] -= TIMER_FREQUENCY;
                if(delayReadingTL[lineId] <= 0)
                    getDslDiagsTrainingLog(lineId);
            }
        }
    }
    
    for(lineId=0; lineId<MAX_DSL_LINE; lineId++) {
        while(BCMRET_SUCCESS == (bcmRet=getDslEvent(lineId, &drvEventEntry))) {
            unsigned int eventCode = drvEventEntry.event.code;
#ifdef EVENT_INFO_PRINT
            char printStr[PRINT_STR_SIZE_128];
            int len;
            if(eventCode < EVENT_NUM_MAX) {
                paramName_t *pParam = eventName[eventCode].p0;
                if(NULL != pParam) {
                    len = snprintf(printStr, PRINT_STR_SIZE_128, "Line%d %s", lineId, eventName[eventCode].eventName);
                    if(pParam != (paramName_t *)-1) {
                        unsigned int p0 = drvEventEntry.event.param0;
                        paramName_t *pParam1 = eventName[eventCode].p1;
                        if(NULL != pParam1) {
                            unsigned int p1 = drvEventEntry.event.param1;
                            if((p0 < pParam->pNum) && (p1 < pParam1->pNum))
                                snprintf(printStr+len, PRINT_STR_SIZE_128-len, " -> %s -> %s\n", pParam->p[p0], pParam1->p[p1]);
                        }
                        else if(p0 < pParam->pNum)
                            snprintf(printStr+len, PRINT_STR_SIZE_128-len, " -> %s\n", pParam->p[p0]);
                    }
                    else if(EVENT_DTA == eventCode)
                        snprintf(printStr+len, PRINT_STR_SIZE_128-len," -> Mds = %u\n", drvEventEntry.event.param0);
                    else if((EVENT_RATE_CHANGE_RX == eventCode) || (EVENT_RATE_CHANGE_TX == eventCode))
                        snprintf(printStr+len, PRINT_STR_SIZE_128-len," -> %u Kbps\n", drvEventEntry.event.param0);
                    else
                        snprintf(printStr+len, PRINT_STR_SIZE_128-len," -> p0 = 0x%08X\n", drvEventEntry.event.param0);
                }
                else
                    len = snprintf(printStr, PRINT_STR_SIZE_128, "Line%d %s\n", lineId, eventName[eventCode].eventName);
                puts(printStr);
            }
#endif
            if(XDSL_LOG_ENABLE || XDSL_STATUS_CHANGE_ENABLE) {
                if((drvEventEntry.event.code == EVENT_STATE_CHANGE) &&
                    ((drvEventEntry.event.param0 == BCM_ADSL_LINK_UP) || (drvEventEntry.event.param0 == BCM_ADSL_LINK_DOWN))) {
                    if(XDSL_LOG_ENABLE) {
                        if(drvEventEntry.event.param0 == BCM_ADSL_LINK_UP)
                            delayReadingTL[lineId] = DELAY_10SECS;
                        else
                            getDslDiagsLineDropLog(lineId);
                    }
                    if(XDSL_STATUS_CHANGE_ENABLE) {
                        char *pShowtimeReasonStr = NULL;
                        if(drvEventEntry.event.param0 == BCM_ADSL_LINK_UP) {
                            strncpy(status, "Up", sizeof(status)-1);
                            clearShowtimeReasonInfo(lineId);
                            
                            event_for_ml_timer[lineId] = xdsl_get_config_mleventdelay();
                            is_active_ml_timer = true;
                        }
                        else {
                            strncpy(status, "Down", sizeof(status)-1);
                            pShowtimeReasonStr = getShowtimeReasonInfo(lineId);

                            event_for_ml_timer[lineId] = 0; // is_active_ml_timer is not cleared on purpose, so the other line has its timer still going
                        }

                        messageContent = BAS_Object_Create();
                        BAS_Object_AddInt32(messageContent, "eventCode", (int)drvEventEntry.event.code);
                        BAS_Object_AddString(messageContent, "status", status);
                        BAS_Object_AddInt32(messageContent, "lineId", lineId);
                        if(NULL != pShowtimeReasonStr) {
                            BAS_Object_AddString(messageContent, "showtimeDropReason", pShowtimeReasonStr);
#if 0
                            printf("Showtime Drop Reason: %s\n", pShowtimeReasonStr);
#endif
                        }
                        message = BAS_Message_Create();
                        BAS_Message_SetVersion(message, 1);
                        BAS_Message_SetName(message, XDSL_STATUS_CHANGE);
                        BAS_Message_SetData(message, messageContent);
                        BAS_Client_SendEvent(client, message);
                    }
                }
                else if (XDSL_STATUS_CHANGE_ENABLE && (drvEventEntry.event.code == EVENT_LPSELT_DONE)) {
                    xdsl_set_lpselt_event_ts(lineId);
                    messageContent = BAS_Object_Create();
                    BAS_Object_AddInt32(messageContent, "eventCode", (int)drvEventEntry.event.code);
                    BAS_Object_AddString(messageContent, "status", "LPSELT DONE");
                    BAS_Object_AddInt32(messageContent, "lineId", lineId);
                    message = BAS_Message_Create();
                    BAS_Message_SetVersion(message, 1);
                    BAS_Message_SetName(message, XDSL_STATUS_CHANGE);
                    BAS_Message_SetData(message, messageContent);
                    BAS_Client_SendEvent(client, message);
                }
                else if (XDSL_STATUS_CHANGE_ENABLE && (lineId == 0) && (drvEventEntry.event.code == EVENT_DSL_PHY_RESET)) {
                    if(drvEventEntry.event.param0 == DSL_PHY_RESET)
                        strncpy(status, "PHY reset", sizeof(status)-1);
                    else
                        strncpy(status, "PHY update/download", sizeof(status)-1);

                    messageContent = BAS_Object_Create();
                    BAS_Object_AddInt32(messageContent, "eventCode", (int)drvEventEntry.event.code);
                    BAS_Object_AddString(messageContent, "status", status);
                    BAS_Object_AddInt32(messageContent, "lineId", lineId);
                    message = BAS_Message_Create();
                    BAS_Message_SetVersion(message, 1);
                    BAS_Message_SetName(message, XDSL_STATUS_CHANGE);
                    BAS_Message_SetData(message, messageContent);
                    BAS_Client_SendEvent(client, message);
                }
                else if ((drvEventEntry.event.code >= EVENT_LINK_DEFECT_NE) && (drvEventEntry.event.code <= EVENT_PHY_DROP_REASON)) {
                    collectShowtimeReasonInfo(lineId, &drvEventEntry);
                }
                else if (XDSL_STATUS_CHANGE_ENABLE && (eventCode == EVENT_RFI)) {
                    unsigned int p0 = drvEventEntry.event.param0;
                    unsigned int p1 = drvEventEntry.event.param1;
                    paramName_t *pParam0 = eventName[eventCode].p0;
                    //paramName_t *pParam1 = eventName[eventCode].p1;

                    messageContent = BAS_Object_Create();
                    BAS_Object_AddInt32(messageContent, "eventCode", (int)eventCode);
                    BAS_Object_AddInt32(messageContent, "lineId", lineId);

                    // not checking pParam0 since it is expected to be non-zero and not equal (-1)
                    // but have to check p0 because it's coming from "outside"
                    if ((p0<pParam0->pNum)) {
                        BAS_Object_AddString(messageContent, "param0", pParam0->p[p0]);
                    }

                    if(p0==RFI_WITH_LINK_DEFECT)
                        BAS_Object_AddInt32(messageContent, "param1", (int)p1);
                    else
                        BAS_Object_AddInt32(messageContent, "param1", 0);

                    message = BAS_Message_Create();
                    BAS_Message_SetVersion(message, 1);
                    BAS_Message_SetName(message, XDSL_STATUS_CHANGE);
                    BAS_Message_SetData(message, messageContent);
                    BAS_Client_SendEvent(client, message);
                }
            }
        }
    } // end of for(lineId=0; lineId<MAX_DSL_LINE; lineId++) {

    /**
       NOTE: this delayed event depends on line up/down events
             as such it is expected that the XDSL_STATUS_CHANGE notification 
             should be enabled for this to work
     */
    if (is_active_ml_timer) {
        bool has_active_timer = false;
        for(lineId=0; lineId<MAX_DSL_LINE; lineId++) {
            if (event_for_ml_timer[lineId]<=0)
                continue;
            event_for_ml_timer[lineId] -= XDSL_NOTIF_TIMER_MS;
            if (event_for_ml_timer[lineId]>0) {
                has_active_timer = true;
                continue;
            }

            messageContent = BAS_Object_Create();
            BAS_Object_AddInt32(messageContent, "eventCode", XDSL_MISC_EVENT_ID_ML_TRIGGER);
            BAS_Object_AddString(messageContent, "reason", "byShowtimeTimer");
            BAS_Object_AddInt32(messageContent, "lineId", lineId);
            message = BAS_Message_Create();
            BAS_Message_SetVersion(message, 1);
            BAS_Message_SetName(message, XDSL_MISC_EVENT);
            BAS_Message_SetData(message, messageContent);
            BAS_Client_SendEvent(client, message);
        }
        
        is_active_ml_timer = has_active_timer;
    } // end of if (is_active_ml_timer) {
    
    if (xdsl_get_event_ml_trigger())
    {
        xdsl_set_event_ml_trigger(false);
        messageContent = BAS_Object_Create();
        BAS_Object_AddInt32(messageContent, "eventCode", XDSL_MISC_EVENT_ID_ML_TRIGGER);
        BAS_Object_AddString(messageContent, "reason", "byService");
        message = BAS_Message_Create();
        BAS_Message_SetVersion(message, 1);
        BAS_Message_SetName(message, XDSL_MISC_EVENT);
        BAS_Message_SetData(message, messageContent);
        BAS_Client_SendEvent(client, message);
    }
    
} // end of void xdsl_notification_handler(BAS_Timer timer)
