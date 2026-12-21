/***************************************************************************
*
* <:copyright-BRCM:2014:proprietary:voice
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*
****************************************************************************
*    Description:
*
*      This file contains the public interfaces for hardware abstraction.
*
****************************************************************************/
#ifndef _BOARDHAL_H
#define _BOARDHAL_H

/* ---- Include Files ---------------------------------------------------- */
#include <sys/epoll.h>

#include <bcm_country.h>
#include <bcm_dsphal.h>
#include <bcm_slicslac.h>
#include <codec.h>
#include <env.h>


/* ---- Constants and Types ---------------------------------------------- */
#define bhLog(fmt, ...)        voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_ALWAYS,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogEmerg(fmt, ...)   voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_EMERG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogCrit(fmt, ...)    voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_CRIT,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogAlert(fmt, ...)   voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_ALERT,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogErr(fmt, ...)     voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogWarning(fmt, ...) voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_WARNING, __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogNotice(fmt, ...)  voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_NOTICE,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogInfo(fmt, ...)    voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define bhLogDebug(fmt, ...)   voiceLog(VOICE_MODULE_EPT, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)


/* DSP configuration info */
typedef struct
{
   /* Bit-field of codec values (VRG_CODEC_xxx) that define the capabilities of
    * the DSP image. */
   UINT8   codecCapabilities[CODEC_MAX_TYPES];

   /* Bit-field of VBD values (EPVBDMODE_xxx) that define the VBD capabilities
    * of the DSP image. */
   UINT8   vbdCapability;

   /* Boolean indicating whether wideband (16kHz) is used ( 0 means narrowbannd
    * - 8kHz) */
   BOOL    isWidebandEnabled;

   /* DSP frame sync rate (number of 8kHz samples that are processed each time
    * the hausware runs) */
   UINT16  frameSyncSamples;

   /* Maximum number of endpoints and connections available */
   UINT16  maxEndPts;
   UINT16  maxFullCnxs;
   UINT16  maxLiteCnxs;

   /* Maximum number of redundancy level(s) for RFC 2198 that can be supported.
    * This information is needed to be able to properly calculate bandwidth
    * requirements. */
   UINT8   maxRfc2198Level;

   UINT16  gplcSupport;
   UINT16  bvcSupport;
   UINT16  g711Apx1Support;

   /* Is software equalizer enabled */
   BOOL    isEquEnabled;

} BOARD_HAL_DSP_CFG;

enum BOARD_HAL_LT_ID
{
   BH_LT_VOLTAGE,
   BH_LT_IMPEDANCE,
   BH_LT_OFFHOOK,
   BH_LT_REN,
   BH_LT_SELF,
};

/* Resistive fault test results (deci-ohms) */
struct BOARD_HAL_LT_IMP
{
   int tg; /* Tip-ground impedance (centiohms) */
   int rg; /* Ring-ground impedance */
   int tr; /* Tip-ring impedance */
};

/* Foreign EMF test results */
struct BOARD_HAL_LT_VOLT
{
   int tac; /* Tip, AC (millivolts) */
   int tdc; /* Tip, DC (mV) */
   int rac; /* Ring, AC (mV) */
   int rdc; /* Ring, DC (mV) */
};

/* Self-test results */
struct BOARD_HAL_LT_SELF
{
   int loop;    /* feed-current test result */
   int battery; /* on-hook voltage test result */
   int ring;    /* ring voltage (mV) */
   int cap;     /* capacitance (nF) */
};

struct BOARD_HAL_LT_EVENT
{
   unsigned int ept_id;
   unsigned int test_id;
   int          ret;
   union
   {
      struct BOARD_HAL_LT_IMP  imp;
      struct BOARD_HAL_LT_VOLT volt;
      struct BOARD_HAL_LT_SELF self;
      unsigned int      u32;
   } data;
};

/* ---- Function Prototypes ---------------------------------------------- */

/****************************************************************************
** FUNCTION:   boardHalInit
**
** PURPOSE:    Initialize the HAL.
**
** PARAMETERS: country - country profile to initialize
**
** RETURNS:    0 on success, otherwise error code.
**
****************************************************************************/
int boardHalInit(VRG_COUNTRY country);

/****************************************************************************
** FUNCTION:   boardHalDeinit
**
** PURPOSE:    Uninitialize the HAL. Reset any local storage and
**             free all resources.
**
** PARAMETERS: none
**
** RETURNS:    0 on success, otherwise error code.
**             This function should only return an error under catastrophic
**             circumstances. i.e. Something that cannot be fixed by
**             re-invoking the module initialization function.
**
****************************************************************************/
int boardHalDeinit(void);

/****************************************************************************
** FUNCTION:   boardHalIsrEnable
**
** PURPOSE:    Turn on the DSP ISR
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
void boardHalIsrEnable(void);

/****************************************************************************
** FUNCTION:   boardHalIsrDisable
**
** PURPOSE:    Turn off the DSP ISR
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
void boardHalIsrDisable(void);

/****************************************************************************
** FUNCTION:   boardHalIntCountGet
**
** PURPOSE:    Retrieves the ISR counter
**
** PARAMETERS: none
**
** RETURNS:    none
**
****************************************************************************/
int boardHalIntCountGet(void);

/****************************************************************************
** FUNCTION:      boardHalDspInit
**
** PURPOSE:       Initialization of the DSP timer processing task.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, -1 on failure.
**
** NOTE:
****************************************************************************/
int boardHalDspInit(void);

/****************************************************************************
** FUNCTION:   boardHalDspDeinit
**
** PURPOSE:    DSP task deinit - call once during system shutdown.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:       It is assumed that this function is only called after the
**             task has been notified of a pending application reset, and it
**             has acknowledged the notification. This implies that the
**             task is currently blocked, waiting to be resumed so that they may
**             complete the shutdown procedure.
**
**             It is also assumed that no task is currently blocked on any OS
**             resource that was created in the module initialization functions.
**
****************************************************************************/
void boardHalDspDeinit(void);

/****************************************************************************
** FUNCTION:   boardHalDspTaskHalt
**
** PURPOSE:    Halt the DSP task
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
****************************************************************************/
void boardHalDspTaskHalt(void);

/****************************************************************************
** FUNCTION:   boardHalDspTaskResume
**
** PURPOSE:    Resume the DSP task
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
****************************************************************************/
void boardHalDspTaskResume(void);

/****************************************************************************
** FUNCTION:   boardHalDspRegisterCallback
**
** PURPOSE:    Registers callback of DSP task to invoke when triggered by the
**             tick from the DSPHAL driver.
**
** PARAMETERS: func - dsp callback function
**
** RETURNS:    void
**
** NOTE:
****************************************************************************/
void boardHalDspRegisterCallback( void (*func)(void) );

/****************************************************************************
** FUNCTION:   boardHalDspDisplayCfg
**
** PURPOSE:    Displays DSP configuration and capabilities.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
**
****************************************************************************/
void boardHalDspDisplayCfg(void);

/****************************************************************************
** FUNCTION:   boardHalDspPrintCfg
**
** PURPOSE:    Retrieves DSP configuration and capabilities.
**
** PARAMETERS: dspCfg   (out) DSP config info.
**
** RETURNS:    none.
**
** NOTE:
**
****************************************************************************/
void boardHalDspGetCfg(BOARD_HAL_DSP_CFG *dspCfg);

/****************************************************************************
** FUNCTION:      boardHalDspHalInit
**
** PURPOSE:       Initialization of the DSP HAL driver.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, -1 on failure.
**
****************************************************************************/
int boardHalDspHalInit(void);

/****************************************************************************
** FUNCTION:      boardHalDspHalDeinit
**
** PURPOSE:       Deinitialize the DSP HAL driver.
**
** PARAMETERS:    None.
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalDspHalDeinit(void);

/****************************************************************************
** FUNCTION:      boardHalDspHalWaitTick
**
** PURPOSE:       Wait for the DSPHAL driver to signal a 'tick' to trigger the
**                DSP.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, non-zero otherwise
**
****************************************************************************/
int boardHalDspHalWaitTick(void);

/****************************************************************************
** FUNCTION:   boardHalGetNumEndpoints
**
** PURPOSE:    Get the number of total endpoints in the system
**             (this includes FXS, FXO, DECT endpoints)
**
** PARAMETERS:
**
** RETURNS:    Total number of endpoints in the system
**
****************************************************************************/
int boardHalGetNumEndpoints(void);

/****************************************************************************
** FUNCTION:      boardHalGetNumTypeEndpoints
**
** PURPOSE:       Retrieve the number of a specific kind of endpoint
**
** PARAMETERS:    type - type of channel
**
** RETURNS:       Number of endpoints
**
****************************************************************************/
int boardHalGetNumTypeEndpoints(enum dh_type type);

#define boardHalGetNumFxoEndpoints()    boardHalGetNumTypeEndpoints(DSPHAL_TYPE_FXO)
#define boardHalGetNumFxsEndpoints()    boardHalGetNumTypeEndpoints(DSPHAL_TYPE_FXS)
#define boardHalGetNumDectEndpoints()   boardHalGetNumTypeEndpoints(DSPHAL_TYPE_DECT)

/****************************************************************************
** FUNCTION:   boardHalIsType
**
** PUPOSE:     Indicate if the channel is a specific type
**
** PARAMETERS: ept  - endpoint id
**             type - type of channel
**
** RETURNS:    1 if given type, 0 if not
**
****************************************************************************/
int boardHalIsType(int ept, enum dh_type type);

#define boardHalIsSlic(ept)            boardHalIsType(ept, DSPHAL_TYPE_FXS)
#define boardHalIsDaa(ept)             boardHalIsType(ept, DSPHAL_TYPE_FXO)
#define boardHalIsDect(ept)            boardHalIsType(ept, DSPHAL_TYPE_DECT)

/****************************************************************************
** FUNCTION:      boardHalSetClearChannel
**
** PURPOSE:       Sets the clear-channel mode for the given endpoint
**
** PARAMETERS:    ept     - endpoint id
**                enabled - 1 to enable, 0 to disable
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalSetClearChannel(int ept, int enabled);

/****************************************************************************
** FUNCTION:      boardHalChannelSetEnable
**
** PURPOSE:       Enable audio processing on the given channel
**
** PARAMETERS:    ept     - endpoint id
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalChannelSetEnable(int ept, int enable);

#define boardHalChannelEnable(ept)      boardHalChannelSetEnable(ept, 1)
#define boardHalChannelDisable(ept)     boardHalChannelSetEnable(ept, 0)

/****************************************************************************
** FUNCTION:      boardHalDsphalSetLogLevel
**
** PURPOSE:       Set the logging level for the DSPHAL module
**
** PARAMETERS:    level - log level (from 0 to 7)
**
** RETURNS:       Nothing.
**
****************************************************************************/
void boardHalDsphalSetLogLevel(int level);

/****************************************************************************
** FUNCTION:   boardHalSsInit
**
** PURPOSE:    Initialize the SLIC/SLAC driver
**
** PARAMETERS: country - configured country profile
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSsInit(VRG_COUNTRY country);

/****************************************************************************
** FUNCTION:   boardHalSsDeinit
**
** PURPOSE:    Shutdown the SLIC/SLAC driver
**
** PARAMETERS: none
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSsDeinit(void);

/****************************************************************************
** FUNCTION:   boardHalSsSetLogLevel
**
** PURPOSE:    Set the log level for the SLICSLAC driver
**
** PARAMETERS: level - new log level (0-7)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSsSetLogLevel(int level);

/****************************************************************************
** FUNCTION:   boardHalSlicEnable
**
** PURPOSE:    Enable/disable the SLIC interface on the line
**
** PARAMETERS: ept    - endpoint id of physical interface to control
**             enable - 0 to disable, 1 to enable
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSlicEnable(int ept, BOOL enable);

/****************************************************************************
** FUNCTION:   boardHalGetDlp
**
** PURPOSE:    Get the Decode Level Point for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    DLP value
**
****************************************************************************/
int boardHalGetDlp(int ept);

/****************************************************************************
** FUNCTION:   boardHalGetElp
**
** PURPOSE:    Get the Encode Level Point for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    ELP value
**
****************************************************************************/
int boardHalGetElp(int ept);

/****************************************************************************
** FUNCTION:   boardHalSetRingParms
**
** PURPOSE:    Set the ring parameters for the given endpoint
**
** PARAMETERS: ept        - endpoint id of SLIC channel
**             freq       - ringing frequency
**             wave       - ringing waveshape
**             vol        - ringing voltage
**             offset     - ringing DC offset
**             offsetCal  - ringing DC offset calibration
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetRingParms(int ept, int freq, int wave, int vol, int offset, int offsetCal);

/****************************************************************************
** FUNCTION:   boardHalIsOffhook
**
** PURPOSE:    Get the offhook status for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    Offhook status
**
****************************************************************************/
int boardHalIsOffhook(int ept);

/****************************************************************************
** FUNCTION:   boardHalSetSlicMode
**
** PURPOSE:    Set the SLIC/DAA mode for the given endpoint
**
** PARAMETERS: ept  - endpoint id of SLIC/DAA channel
**             mode - mode
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicMode(int ept, enum ss_slic_mode mode);

/****************************************************************************
** FUNCTION:   boardHalSetSlicPhaseRev
**
** PURPOSE:    Set the SLIC phase reversal for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC/DAA channel
**             phrev - phase reversal (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicPhaseRev(int ept, int phrev);

/****************************************************************************
** FUNCTION:   boardHalGetLoopCurrent
**
** PURPOSE:    Get the loop current mode for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    ss_daa_loop
**
****************************************************************************/
enum ss_daa_loop boardHalGetLoopCurrent(int ept);

/****************************************************************************
** FUNCTION:   boardHalIsRingActive
**
** PURPOSE:    Get the ringing status for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    Ringing status
**
****************************************************************************/
int boardHalIsRingActive(int ept);

/****************************************************************************
** FUNCTION:   boardHalGetSlicParms
**
** PURPOSE:    Get the SLIC parameters for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             phrev - phase reversal status
**             lc    - loop current status
**             ps    - slic power source
**             mode  - mode of slic
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalGetSlicParms(int ept, int *phrev, int *lc, int *ps, int *mode);

/****************************************************************************
** FUNCTION:   boardHalProcessSlicEvents
**
** PURPOSE:    Process the SLIC events for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalProcessSlicEvents(int ept);

/****************************************************************************
** FUNCTION:   boardHalSendPulseSignal
**
** PURPOSE:    Generate Pulse Metering Signal
**
** PARAMETERS: ept  - endpoint to control
**             dur  - duration of signal
**             per  - period of signal
**             rep  - number of repetitions of signal
**             amp  - amplitude of signal
**             freq - frequency of signal
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSendPulseSignal(int ept, int dur, int per, int rep, int amp, int freq);

/****************************************************************************
** FUNCTION:   boardHalSetSlicBoostedLoopCurrent
**
** PURPOSE:    Enable/disable boosted loop current for the given SLIC
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicBoostedLoopCurrent(int ept, int value);

/****************************************************************************
** FUNCTION:   boardHalSetSlicPowerSource
**
** PURPOSE:    Set the power source for the SLIC
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicPowerSource(int ept, int value);

/****************************************************************************
** FUNCTION:   boardHalSetFastSlicMode
**
** PURPOSE:    Enable/disable fast slic mode
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
int boardHalSetFastSlicMode(int ept, int value);

/****************************************************************************
** FUNCTION:   boardHalLedControl
**
** PURPOSE:    Enable/disable LED for channel
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
int boardHalLedControl(int ept, int value);

/****************************************************************************
** FUNCTION:   boardHalSetAnalogLoopback
**
** PURPOSE:    Enable/disable analog loopback.
**
** PARAMETERS: ept   - endpoint id to enable/disable analog loopback
**             value - 0 to disable, 1 to enable
**
** RETURNS:    none
**
****************************************************************************/
void boardHalSetAnalogLoopback(int ept, int value);

/****************************************************************************
** FUNCTION:   boardHalSlicHistoryRate
**
** PURPOSE:    Return the SLIC history rate (in msec)
**
** PARAMETERS: ept - endpoint id
**
** RETURNS:    rate value if enabled, 0 if disabled, error code otherwise
**
****************************************************************************/
int boardHalSlicHistoryRate(int ept);

/****************************************************************************
** FUNCTION:   boardHalSlicHistorySize
**
** PURPOSE:    Return the number of available hook samples waiting for
**             processing. If history is disabled, this will always return 1
**
** PARAMETERS: ept - endpoint id
**
** RETURNS:    history size on success, error code otherwise
**
****************************************************************************/
int boardHalSlicHistorySize(int ept);

/****************************************************************************
** FUNCTION:   boardHalSlicLineTest
**
** PURPOSE:    Start a line diagnostic test for a given slic channel
**
** PARAMETERS: ept      - endpoint id
**             test_id  - line test id (enum ss_line_test_id)
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSlicLineTest(int ept, unsigned int test_id);

/****************************************************************************
** FUNCTION:   boardHalCapInit
**
** PURPOSE:    Initializes the HAL capture module
**
** PARAMETERS: None
**
** RETURNS:    0 on success, -1 otherwise
**
****************************************************************************/
int boardHalCapInit(void);

/****************************************************************************
** FUNCTION:   boardHalCapDeinit
**
** PURPOSE:    Deinitializes the HAL capture module
**
** PARAMETERS: None
**
** RETURNS:    Nothing
**
****************************************************************************/
void boardHalCapDeinit(void);

/****************************************************************************
** FUNCTION:   halcap_log
**
** PURPOSE:    Save a log as part of a HAL capture
**
** PARAMETERS: module - log module id
**             level  - log level
**             tm     - pointer to time when the log occurred
**             fmt    - message format
**             vargs  - extra message arguments
**
** RETURNS:    Nothing
**
****************************************************************************/
void halcap_log(int module, int level, struct timeval *tm, const char *fmt,
                va_list vargs);

/****************************************************************************
** FUNCTION:   boardHalSetVoiceIdle
**
** PURPOSE:    Tells the drivers whether voice is idle or not
**
** PARAMETERS: idle - 1 if idle, 0 if active
**
** RETURNS:    Nothing
**
****************************************************************************/
void boardHalSetVoiceIdle(int idle);

/****************************************************************************
** FUNCTION:   boardHalChannelGetRate
**
** PURPOSE:    Returns the sample rate, in KHz, of the specified channel
**
** PARAMETERS: ept  - endpoint id
**
** RETURNS:    rate, in KHz.
**
****************************************************************************/
int boardHalGetChannelRate(int ept);

/****************************************************************************
** FUNCTION:      boardHalEventInit
**
** PURPOSE:       Initialization of the Event processing task.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, err on failure.
****************************************************************************/
int boardHalEventInit( void );

/****************************************************************************
** FUNCTION:   boardHalEventDeinit
**
** PURPOSE:    Event task deinit - call once during system shutdown.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
****************************************************************************/
void boardHalEventDeinit( void );

/****************************************************************************
** FUNCTION:   bhEventPoll
**
** PURPOSE:    Register a new event handler for a given file descriptor. The
**             event task will poll for events on the given FD, invoking the
**             passed handler function for each event.
**
** PARAMETERS: fd      - file descriptor on which to poll
**             flags   - epoll event flags to listen for
**             handler - function pointer to call for each event
**
** RETURNS:    Nothing.
****************************************************************************/
void bhEventPoll(int fd, int flags, void (*handler)(struct epoll_event *evt));

/****************************************************************************
** FUNCTION:   bhEventPollUnReg
**
** PURPOSE:    Un-register a new event handler for a given file descriptor.
**
** PARAMETERS: fd      - file descriptor on which to poll
**
** RETURNS:    Nothing.
****************************************************************************/
void bhEventPollUnReg(int fd);

#ifdef BRCM_VOICE_DPR_ENABLED
/****************************************************************************
** FUNCTION:   boardhalProfilerStart
**
** PURPOSE:    start dsp profiler, the profiler will run period of time
**
** PARAMETERS: line    - endpoint line number
**             period  - profiling time period
**             vhd     - vhd number that profiler will run ( currently not used
**
** RETURNS:    Nothing.
****************************************************************************/
void boardhalProfilerStart( UINT16 line, UINT16 period, UINT16 vhd);

/****************************************************************************
** FUNCTION:   boardhalProfilerEnter
**
** PURPOSE:    read profiler cycle counter number into start timer
**
** PARAMETERS: index   - stats structure array index
**
** RETURNS:    Nothing.
****************************************************************************/
void boardhalProfilerEnter(int index);

/****************************************************************************
** FUNCTION:   boardhalProfilerExit
**
** PURPOSE:    read profiler cycle counter number into end timer
**
** PARAMETERS: index   - stats structure array index
**
** RETURNS:    Nothing.
****************************************************************************/
void boardhalProfilerExit(int index);
#endif /* BRCM_VOICE_DPR_ENABLED */
#endif /* _BOARDHAL_H */
