/***************************************************************************
*    <:copyright-BRCM:2008:proprietary:voice
*    
*       Copyright (c) 2008 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Filename: classstm.c
*
****************************************************************************
*    Description:
*
*     This module contains the state machines for class features and the action
*     functions.
*
****************************************************************************/

#include <string.h>
#include <vrgLog.h>
#include <hdspClass.h>
#include <hdspTone.h>
#include "classStm.h"
#include <hapigdef.h>
#include <hapi_pte.h>
#include <casCtl.h>
#include <istw.h>
#include <bosSleep.h>

#define  CLID_DEBUG           0    /* set to 1 to enable state transition logging */

/*
** VMWI Open Switch Interval - 300ms
*/
#define  VMWI_OSI_DURATION_MSEC                    300

/*
** Duration of ring pulse that is used as a alerting signal for onhook caller-id.
** This should be between 200 and 300 ms, as specified in ETSI EN 300 659-1
** v1.3.1, section 6.3.2.
*/
#define  RING_PULSE_DURATION_MSEC                  250

/*
** This is specific to DTMF dialstring playout.
** Represents a window of time after last DTMF digit in the dialstring
** to enable DTMF detection and report TONE_GEN event.
** This define should match the internal DSP define (PTE_GEN_DET_REENABLE)
** in pte.h
**
*/
#define  DTMF_TONE_GEN_EVENT_DELAY_MSEC            30

/*
** Duration of silence period after FSK for VMWI. This should be between 200 and
** 500 ms, as specified in ETSI EN 300 659-1 v1.3.1, section 6.2.
*/
#define  POST_VMWI_FSK_DELAY_MSEC                  250

/*
** Delay between subscriber alerting signal (call waiting)
** and channel alerting signal (DTAS).
** ETSI specs don't specify what this should be, while NA
** specs require it to be 0-50ms.
** We will set it to 10ms (knowing that the processing delay -
** see comment below - will kick it little higher, but
** hopefully not beyond the 50ms mark).
*/
#define CLASS_CLID_SAS_CAS_DELAY         10

/*
** According to NTT spec, Delay between CLID and IIT repeat is 
** >= 0.1s. We use 0.2s.
*/
#define CLASSII_CLID_IIT_DELAY         200

/*
** According to Chinese YDT1277.1-2003 spec, Delay between LR and CLID is 
** 0.2s~1s. We use 0.6s.
*/
#define CLASSI_CN_CLID_DTMF_DELAY         600

/*
** According to Japan NTT spec, Delay between Polarity Reverse and CAS is 
** >0.1s. We use 0.12s.
*/
#define CLASSI_JPN_PR_CAS_DELAY         120

/*
** According to Japan NTT spec, Mute 7s when CAR is interrupted.
*/
#define CLASSI_JPN_CAR_ABORTED_DELAY         7000

/*
** According to Japan NTT spec, The CAR is interrupted, wait hooking delay.
*/
#define CLASSI_JPN_CAR_WAIT_HOOK_DELAY         300

/*
** According to Japan NTT spec, Delay between OFFHOOK and ONHOOK is 
** ~0.75s.
*/
#define CLASSI_JPN_ONHOOK_DELAY         1000

/*
** The caller-id state machines are driven by events that are generated by
** the host and DSP. There is a small processing/propogation delay since events
** need to be sent from the DSP to host, and new commands need to be sent from
** the host to DSP when events are detected. The defines below are based upon
** empirical testing results, and are intended to be subtracted from the
** delay between states specified by the client.
*/
#define  FSK_AFTER_RINGING_PROCESSING_DELAY_MSEC   20
#define  FSK_AFTER_ALERTING_PROCESSING_DELAY_MSEC  30
#define  RING_AFTER_FSK_PROCESSING_DELAY_MSEC      10

#if CLID_DEBUG
static char* getStateString( const SME_STATE *state );
static char* getEventString( int event );
#endif


/* function prototypes */

static int actionClidTxFormatData( void *datap );
static int actionStartRing( void *datap );
static int actionClidTxStart( void *datap );
static int actionClidTxCleanup( void *datap );
static int actionPreventIdle( void *datap );
static int actionAllowIdle( void *datap );
static int actionSendDualToneSignal( void *datap );
static int actionStopRing( void *datap );
static int actionNormalPolarity( void *datap );
static int actionNormalPolarityIdle( void *datap );
static int actionVmwiOnFormatData( void *datap );
static int actionVmwiOffFormatData( void *datap );
static int actionVmwi( CLASSSTM_PARM *parmp, UINT16 type );
static int actionReversePolarityAndCarRing( void *datap );
static int actionReversePolarityAndIrRing( void *datap );
static int actionStartFirstSas( void *datap );
static int actionStartFirstSasWithoutCas( void *datap );
static int actionStartCas( void *datap );
static int actionStartSasWithDelay( void *datap );
static int actionStopSasCas( void *datap );
static int actionOnhookTransmission( void *datap );
static int actionFskAfterDtasDelay( void *datap );
static int actionFskAfterLrDtasDelay( void *datap );
static int actionRingAfterFskDelay( void *datap );
static int actionPolNormalAfterFskDelay( void *datap );
static int actionPolNormal( void *datap );
static int actionSendRingPulseSignal( void *datap );
static int actionFskAfterRpasDelay( void *datap );
static int actionDtasAfterLrDelay( void *datap );
static int actionPostVmwiFskDelay( void *datap );
static int actionVmwiSupervisoryDisconnect( void *datap );
static int actionBlockPulseCasEvents( void *datap );
static int actionUnblockPulseCasEvents( void *datap );
static int actionEnableFastSlicModes( void *datap );
static int actionDisableFastSlicModes( void *datap );
static int actionEnableHookStateAfterLrDelay( void *datap );
static int actionMuteAudio( void *datap );
static int actionUnmuteAudio( void *datap );
static int actionStartIIT( void *datap );
static int actionStartCAT( void *datap );
static int actionStartIITc( void *datap );
static int actionDelay( void *datap );
static int actionPreClidAndDelay( void *datap );

static int actionReportEventJP( void *datap );
static int actionWaitOnHookDelay ( void *datap );
static int actionWaitIrDelay( void *datap );
static int actionReportEventOnHook( void *datap );

static int actionNormalPolarityAndDelay( void *datap );
static int actionReversePolarityAndDelay( void *datap );
static int actionReversePolarityAndDelayJapan( void *datap );

/* define states used in the state machines */
extern const SME_STATE stateClidTxNaIdle[];
extern const SME_STATE stateClidTxNaWaitSilence[];
extern const SME_STATE stateClidTxNaSendFsk[];
extern const SME_STATE stateClidTxNaContFsk[];

extern const SME_STATE stateClidTxDtAsIdle[];
extern const SME_STATE stateClidTxDtAsSendDtAs[];
extern const SME_STATE stateClidTxDtAsPreClidTx[];
extern const SME_STATE stateClidTxDtAsClidTx[];
extern const SME_STATE stateClidTxDtAsPostClidTx[];
extern const SME_STATE stateClidTxDtAsSendRing[];

extern const SME_STATE stateClidTxRpAsIdle[];
extern const SME_STATE stateClidTxRpAsSendRpAs[];
extern const SME_STATE stateClidTxRpAsPreClidTx[];
extern const SME_STATE stateClidTxRpAsClidTx[];
extern const SME_STATE stateClidTxRpAsPostClidTx[];
extern const SME_STATE stateClidTxRpAsSendRing[];

extern const SME_STATE stateClidTxLrAsIdle[];
extern const SME_STATE stateClidTxLrAsPreDtas[];
extern const SME_STATE stateClidTxLrAsSendDtAs[];
extern const SME_STATE stateClidTxLrAsPreClidTx[];
extern const SME_STATE stateClidTxLrAsClidTx[];
extern const SME_STATE stateClidTxLrAsPolNomal[];
extern const SME_STATE stateClidTxLrAsPostClidTx[];
extern const SME_STATE stateClidTxLrAsSendRing[];

extern const SME_STATE stateClass2Idle[];
extern const SME_STATE stateClass2PendingCallid[];
extern const SME_STATE stateClass2PendingSasDone[];
extern const SME_STATE stateClass2PendingAck[];
extern const SME_STATE stateClass2SendFsk[];
extern const SME_STATE stateClass2PendingDelayDone[];

extern const SME_STATE stateClass2IdleJPN[];
extern const SME_STATE stateClass2PendingCallidJPN[];
extern const SME_STATE stateClass2PendingIITDone[];
extern const SME_STATE stateClass2SendCatDone[];
extern const SME_STATE stateClass2SendFskJPN[];
extern const SME_STATE stateClass2IITc2e[];
extern const SME_STATE stateClass2IITc[];

extern const SME_STATE stateClidTxJpIdle[];
extern const SME_STATE stateClidTxJpSendPr[];
extern const SME_STATE stateClidTxJpSendCar[];
extern const SME_STATE stateClidTxJpSendFsk[];
extern const SME_STATE stateClidTxJpSendIr[];
extern const SME_STATE stateClidTxJpWaitOnHook[];
extern const SME_STATE stateClidTxJpWaitSendIr[];
extern const SME_STATE stateVmwiIdle[];
extern const SME_STATE stateVmwiSendOsi[];
extern const SME_STATE stateVmwiSendFsk[];

extern const SME_STATE stateVmwiTxDtAsIdle[];
extern const SME_STATE stateVmwiTxDtAsSendDtAs[];
extern const SME_STATE stateVmwiTxDtAsPreClidTx[];
extern const SME_STATE stateVmwiTxDtAsClidTx[];
extern const SME_STATE stateVmwiTxDtAsPostClidTx[];

extern const SME_STATE stateVmwiTxRpAsIdle[];
extern const SME_STATE stateVmwiTxRpAsSendRpAs[];
extern const SME_STATE stateVmwiTxRpAsPreClidTx[];
extern const SME_STATE stateVmwiTxRpAsClidTx[];
extern const SME_STATE stateVmwiTxRpAsPostClidTx[];

extern const SME_STATE stateVmwiTxLrAsIdle[];
extern const SME_STATE stateVmwiTxLrAsPreDtas[];
extern const SME_STATE stateVmwiTxLrAsSendDtAs[];
extern const SME_STATE stateVmwiTxLrAsPreClidTx[];
extern const SME_STATE stateVmwiTxLrAsClidTx[];
extern const SME_STATE stateVmwiTxLrAsPostClidTx[];

extern const SME_STATE stateClidLRDTMFIdle[];
extern const SME_STATE stateClidTxWaitIdle[];
extern const SME_STATE stateClidTxNoLR2[];
extern const SME_STATE stateClidTxNeedLR2[];
extern const SME_STATE stateClidLR2AfterTx[];
extern const SME_STATE stateClidAfterTx[];
extern const SME_STATE stateClidTxDTMFAsIdle[];
extern const SME_STATE stateClidLR1Pulse[];
extern const SME_STATE stateClidLR2Pulse[];

extern const SME_STATE stateClidTxNoAsIdle[];
extern const SME_STATE stateClidTxNoAsWaitIdle[];

extern void muteConnection(  int endptNum, BOOL mEnable );


/* --------------------------------------------------------------------------
** On-hook caller-id state machines.
*/

/*
** State machine for North America (FSK during ring).
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxNaIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxNaWaitSilence,  {actionClidTxFormatData, actionStartRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxNaIdle,         {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxNaWaitSilence[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxNaSendFsk,      {actionClidTxStart, 0 /*actionClidTimerAbortNa*/, 0}},
{CLASSSTM_RING_OFF,           stateClidTxNaIdle,         {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxNaIdle,         {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxNaSendFsk[] = {
{CLASSSTM_CLID_TX_END,        stateClidTxNaIdle,         {0, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClidTxNaIdle,         {0, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxNaContFsk,      {0, 0, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxNaIdle,         {actionClidTxCleanup, 0, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxNaIdle,         {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxNaContFsk[] = {
{CLASSSTM_CLID_TX_END,        stateClidTxNaIdle,         {actionStopRing, 0, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxNaIdle,         {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_CLID_FIRST_RINGOFF, stateClidTxNaContFsk,      {actionClidTxStart, 0 /*actionClidTimerAbortNa*/, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxNaIdle,         {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** State machine for no alert signal, fsk/dtmf and ring.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxNoAsIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxNoAsWaitIdle,  {actionClidTxFormatData, actionPreClidAndDelay, actionClidTxStart }},
{CLASSSTM_RING_OFF,           stateClidTxNoAsIdle,   {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                      {0, 0, 0}}};

const SME_STATE stateClidTxNoAsWaitIdle[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClidTxNoAsIdle,      {actionStartRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxNoAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxNoAsIdle,      {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

/*
** State machine for line-reversal, dtmf and ring.
**
**    According to Chinese YDT1277.1-2003 Technical specification and testing method of caller identify delivery based on PSTN 
**    part 1: Technical specification. 
**      ________________           __________________            ___________     ______________        _______   
**      |              | 0.2s~~~~~~~~~~~~~~~~~~~~~~~~~~~~1s     |           |  0.2s~~~~~~~~  ~~~~~~1s  |      |
**______| line-reversal|___________| OFFHOOK or none |__________| DTMF CLID |___ |ONHOOK or none|______| RING |__
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidLRDTMFIdle[] = {
{CLASSSTM_CLID_RING,          stateClidLR1Pulse,          {actionClidTxFormatData, actionReversePolarityAndDelay, 0 }},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidLR1Pulse[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxWaitIdle,        {actionNormalPolarityAndDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing,   0}},
{CLASSSTM_OFFHOOK,            stateClidTxNeedLR2,         {actionDelay, actionClidTxStart, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidTxWaitIdle[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxNoLR2,           {actionClidTxStart, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing,   0}},
{CLASSSTM_OFFHOOK,            stateClidTxNeedLR2,         {actionDelay, actionClidTxStart, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidTxNoLR2[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClidAfterTx,           {actionNormalPolarityAndDelay, 0, 0}},
{CLASSSTM_CLID_TX_END,        stateClidAfterTx,           {actionNormalPolarityAndDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidTxNeedLR2[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClidLR2Pulse,          {actionReversePolarityAndDelay, 0, 0}},
{CLASSSTM_CLID_TX_END,        stateClidLR2Pulse,          {actionReversePolarityAndDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidLR2Pulse[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidLR2AfterTx,        {actionNormalPolarityAndDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidLR2AfterTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStartRing, 0}},
{CLASSSTM_ONHOOK,             stateClidTxDTMFAsIdle,      {actionDelay, actionClidTxCleanup, actionStartRing}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidAfterTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStartRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

const SME_STATE stateClidTxDTMFAsIdle[] = {
{CLASSSTM_OFFHOOK,            stateClidTxDTMFAsIdle,      {actionStopRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDTMFAsIdle,      {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/*
** DT-AS (dual tone alert signal), FSK and ringing.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxDtAsIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxDtAsSendDtAs,   {actionOnhookTransmission, actionClidTxFormatData, actionSendDualToneSignal}},
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxDtAsSendDtAs[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClidTxDtAsPreClidTx,  {actionFskAfterDtasDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxDtAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxDtAsClidTx,     {actionClidTxStart, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxDtAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateClidTxDtAsPostClidTx, {actionRingAfterFskDelay, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClidTxDtAsPostClidTx, {actionRingAfterFskDelay, 0, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxDtAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxDtAsSendRing,   {actionStartRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxDtAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxDtAsSendRing[] = {
{CLASSSTM_RING_OFF,           stateClidTxDtAsIdle,       {actionStopRing, 0, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxDtAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** RP-AS (ring pulse alert signal), FSK and ringing.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxRpAsIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxRpAsSendRpAs,   {actionClidTxFormatData, actionSendRingPulseSignal,0}},
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxRpAsSendRpAs[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxRpAsPreClidTx,  {actionFskAfterRpasDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxRpAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxRpAsClidTx,     {actionClidTxStart, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxRpAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateClidTxRpAsPostClidTx, {actionRingAfterFskDelay, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClidTxRpAsPostClidTx, {actionRingAfterFskDelay, 0, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxRpAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxRpAsSendRing,   {actionStartRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxRpAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxRpAsSendRing[] = {
{CLASSSTM_RING_OFF,           stateClidTxRpAsIdle,       {actionStopRing, 0, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxRpAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** LR-AS (Loop reversal, dual tone alert signal), FSK and ringing.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxLrAsIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxLrAsPreDtas,    {actionClidTxFormatData, actionDtasAfterLrDelay}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsPreDtas[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxLrAsSendDtAs,   {actionEnableHookStateAfterLrDelay, actionSendDualToneSignal, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, actionNormalPolarity}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, actionNormalPolarity}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsSendDtAs[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClidTxLrAsPreClidTx,  {actionFskAfterLrDtasDelay, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxLrAsClidTx,     {actionClidTxStart, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateClidTxLrAsPolNomal,   {actionPolNormalAfterFskDelay, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClidTxLrAsPolNomal,   {actionPolNormalAfterFskDelay, 0, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsPolNomal[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxLrAsPostClidTx, {actionPolNormal, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionStopRing, actionNormalPolarity, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionStopRing, actionNormalPolarity, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxLrAsSendRing,   {actionStartRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionClidTxCleanup, actionStopRing, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxLrAsSendRing[] = {
{CLASSSTM_RING_OFF,           stateClidTxLrAsIdle,       {actionStopRing, 0, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxLrAsIdle,       {actionStopRing, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** Japanese state machine.
** According to NTT specification page 44, figure 4.1.6
** ---                                                                                              --------
**    |      >0.1s        |    CAR ~6s   |     ACK 0.1s~3s   |   CLID  |  0.3s   |  IR   |  OFFHOOK | recover
**    |____line-reversal__|______________|___________________|_________|_________|_____  |__________|
**                                                                                                     |
**                              |___User OFFHOOK interrupts CAR  -->7s mute --> Event report| recover
**    
**                                                           |---->NO OFFHOOK , NO CLID
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateClidTxJpIdle[] = {
{CLASSSTM_CLID_RING,          stateClidTxJpSendPr,       {actionClidTxFormatData, actionReversePolarityAndDelayJapan, 0}},
{CLASSSTM_CLID_NODATA_RING,   stateClidTxJpSendIr,       {actionStartRing, 0, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxJpIdle,         {actionStopRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionNormalPolarityIdle, actionClidTxCleanup, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxJpSendPr[] = {
{CLASSSTM_TIMER_EXPIRE,       stateClidTxJpSendCar,      {actionReversePolarityAndCarRing, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionNormalPolarityIdle, actionClidTxCleanup, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxJpIdle,         {actionStopRing,actionNormalPolarity, actionClidTxCleanup}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxJpSendCar[] = {
/* The phone doesn't support CLID. Start IR */
{CLASSSTM_TIMER_EXPIRE,       stateClidTxJpSendIr,       {actionReversePolarityAndIrRing, 0, 0}},
/* Receive OFFHOOK, the phone can support CLID, send CLID and wait ONHOOK */
{CLASSSTM_OFFHOOK,            stateClidTxJpSendFsk,      {actionClidTxStart, actionWaitOnHookDelay , 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionClidTxCleanup, actionStopRing, actionNormalPolarityIdle}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

/*
[Procedure]

Receive the call
Ring CAR
pick up a handset - HGW judge it is the primary response signal by the DC loop by off-hook that continued over 0.3s.
HGW flow the MODEM signal
5-(1) If user does not do hooking during 7 sec, phone is disconnected
5-(2) If user do hooking during 7 sec and if the DC loop disconnection be kept over 0.3s, Send IR, then waiting for 
Hooking cancelation, move to Call status.
5-(2) is the issue that customer pointed.
Now, user needs 1000ms hooking. Specification it 300ms (includes 300ms) hooking is enough.
By the current behavior, even if the user do hooking. 0.3sec, HGW does not detect the signal and pass the waiting 
time 7 sec, then disconnect the call. (1000ms is too long to do hooking)

Note:

If the user do hooking less than 300ms (under 299.999ms), it is not detected as hooking, it means reception completion 
signal is also not detected. If the user operate it, phone cannot move to call status and after 7 sec, disconnect.
When customer check this behavior, they use "waiting call button" because it is severe operation less than 1000ms.

*/

const SME_STATE stateClidTxJpSendFsk[] = {
{CLASSSTM_ONHOOK,             stateClidTxJpSendIr,       {actionReversePolarityAndIrRing, 0 , 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxJpWaitOnHook,   {actionReportEventJP, actionStopRing, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpWaitOnHook,   {actionClidTxCleanup, actionStopRing, actionNormalPolarityIdle}},
{CLASSSTM_EARLY_ONHOOK,       stateClidTxJpWaitSendIr,   {actionWaitIrDelay, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxJpSendIr[] = {
{CLASSSTM_OFFHOOK,            stateClidTxJpIdle,         {actionNormalPolarity, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionStopRing, actionNormalPolarityIdle, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxJpWaitOnHook[] = {
{CLASSSTM_ONHOOK,             stateClidTxJpIdle,         {actionNormalPolarityIdle, actionClidTxCleanup, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxJpIdle,         {actionNormalPolarityIdle, 0, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionClidTxCleanup,actionNormalPolarityIdle, actionStopRing}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateClidTxJpWaitSendIr[] = {
{CLASSSTM_ONHOOK,             stateClidTxJpIdle,         {actionNormalPolarityIdle, actionClidTxCleanup, 0}},
{CLASSSTM_OFFHOOK,            stateClidTxJpIdle,         {actionReportEventJP, actionNormalPolarityIdle, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClidTxJpSendIr,       {actionReportEventOnHook, actionDelay, actionReversePolarityAndIrRing}},
{CLASSSTM_FLASH,              stateClidTxJpIdle,         {actionReportEventJP, actionNormalPolarityIdle, 0}},
{CLASSSTM_RING_OFF,           stateClidTxJpIdle,         {actionClidTxCleanup,actionNormalPolarityIdle, actionStopRing}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

/* --------------------------------------------------------------------------
** Off-hook caller-id state machines.
*/

/*
**    In order to transmit off-hook caller id, the subscriber alerting signal (SAS)
**    is first sent to the handset. The SAS tone usually consists of a call waiting
**    tone. This is followed by the CPE alerting signal (CAS). This indicates
**    to the handset that caller id info is about to be transmitted. In response
**    to the CAS, the handset transmits an ACK signal (DTMF digit). Upon reception
**    of the ACK, the caller id data is transmitted to the handset.
**
**
** EVENT                      NEXT STATE                    ACTION FUNCTIONS
*/

/* Idle state */
const SME_STATE stateClass2Idle[] = {
{CLASSSTM_CLID_SAS_CAS,       stateClass2PendingCallid,   {0, 0, 0}},
{CLASSSTM_CLID_SAS_ONLY,      stateClass2PendingDelayDone,{actionStartFirstSasWithoutCas, 0, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* The SAS & CAS tone profiles should have already been set. Wait for the arrival
** of caller id data before starting SAS tone. */
const SME_STATE stateClass2PendingCallid[] = {
{CLASSSTM_CLID_INFO,          stateClass2PendingSasDone,  {actionClidTxFormatData, actionMuteAudio, actionStartFirstSas}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* Wait for the SAS tone to complete ebfore sending CAS tone profile */
const SME_STATE stateClass2PendingSasDone[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClass2PendingAck,      {actionBlockPulseCasEvents, actionEnableFastSlicModes, actionStartCas}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* Wait for the reception of the ACK (DTMFx tone) from the handset. A timeout
** will skip the sending of FSK and continue on to repeat the SAS tone */
const SME_STATE stateClass2PendingAck[] = {
{CLASSSTM_CLID_ACK_RCVD,      stateClass2SendFsk,         {actionDisableFastSlicModes, actionClidTxStart, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClass2PendingDelayDone,{actionDisableFastSlicModes, actionUnmuteAudio, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionDisableFastSlicModes, actionUnblockPulseCasEvents, actionStopSasCas}},
{CLASSSTM_ONHOOK,             stateClass2Idle,            {actionDisableFastSlicModes, actionUnblockPulseCasEvents, actionStopSasCas}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* Transmitting caller id info. Wait until transmission is done. */
const SME_STATE stateClass2SendFsk[] = {
{CLASSSTM_CLID_TX_END,        stateClass2PendingDelayDone,{actionUnblockPulseCasEvents, actionUnmuteAudio, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateClass2PendingDelayDone,{actionClidTxCleanup, actionUnblockPulseCasEvents, actionUnmuteAudio}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionClidTxCleanup, actionUnblockPulseCasEvents, actionStopSasCas}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* Wait for the end of the last tone profile, then repeat the SAS tone with delay */
const SME_STATE stateClass2PendingDelayDone[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClass2Idle,            {actionStartSasWithDelay, actionUnblockPulseCasEvents, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2Idle,            {actionStopSasCas, actionUnblockPulseCasEvents, 0}},
{SME_EVENT_NULL,              0,                          {0, 0, 0}}};

/* --------------------------------------------------------------------------
** Japanese Off-hook caller-id state machines.
*/

/*
**    According to NTT Specification--analog_gisanshi_.pdf. The Japanese off-hook CLID is below
**      ________________           __________________            ______       ______________           
**      |              |   0.5S    |                |   >=0.3s   |      |    |             |          
**______| IIT/SIIT tone|___________|   CAT tone     |____________| CLID |___ |IIT/SIIT tone|__________
**
**
** EVENT                      NEXT STATE                    ACTION FUNCTIONS
*/

/* Idle state */
const SME_STATE stateClass2IdleJPN[] = {
{CLASSSTM_CLID_SAS_CAS,       stateClass2PendingCallidJPN,     {0, 0, 0}},
{CLASSSTM_CLID_SAS_ONLY,      stateClass2IITc2e,               {actionStartIIT, 0, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* The SAS & CAT tone profiles should have already been set. Wait for the arrival
** of caller id data before starting SAS tone. */
const SME_STATE stateClass2PendingCallidJPN[] = {
{CLASSSTM_CLID_INFO,          stateClass2PendingIITDone,       {actionClidTxFormatData, actionStartFirstSasWithoutCas, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* Wait for the SAS tone to complete ebfore sending CAS tone profile */
const SME_STATE stateClass2PendingIITDone[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClass2SendCatDone,          {actionBlockPulseCasEvents, actionMuteAudio, actionStartCAT}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* Transmitting caller id info. Wait until transmission is done. */
const SME_STATE stateClass2SendCatDone[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClass2SendFskJPN,           {actionClidTxStart, 0, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionClidTxCleanup, actionUnmuteAudio, actionStopSasCas}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* Transmitting caller id info. Wait until transmission is done. */
const SME_STATE stateClass2SendFskJPN[] = {
{CLASSSTM_CLID_TX_END,        stateClass2IITc2e,               {actionUnmuteAudio, actionDelay, actionStartIIT}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionClidTxCleanup, actionUnmuteAudio, actionStopSasCas}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* Wait for the end of the last tone profile, then repeat the SAS tone with delay */
const SME_STATE stateClass2IITc2e[] = {
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateClass2IITc,                 {actionStartIITc, 0, 0}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};

/* Wait for the end of the last tone profile, then repeat the SAS tone with delay */
const SME_STATE stateClass2IITc[] = {
{CLASSSTM_TONE_GEN_EVT,       stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{CLASSSTM_CLID_SAS_CAS_OFF,   stateClass2IdleJPN,              {actionStopSasCas, 0, 0}},
{SME_EVENT_NULL,              0,                               {0, 0, 0}}};


/* --------------------------------------------------------------------------
** Visual Message Waiting Indicator (VMWI) state machines.
*/

/*
** VMWI using OSI (open switch interval) - North America.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateVmwiIdle[] = {
{CLASSSTM_VMWI_ON,            stateVmwiSendOsi,          {actionVmwiOnFormatData, actionVmwiSupervisoryDisconnect, 0}},
{CLASSSTM_VMWI_OFF,           stateVmwiSendOsi,          {actionVmwiOffFormatData, actionVmwiSupervisoryDisconnect, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiSendOsi[] = {
{CLASSSTM_VMWI_OSI_END,       stateVmwiSendFsk,          {actionClidTxStart, actionPreventIdle, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiIdle,             {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiSendFsk[] = {
{CLASSSTM_CLID_TX_END,        stateVmwiIdle,             {actionAllowIdle, 0, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateVmwiIdle,             {actionAllowIdle, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiIdle,             {actionAllowIdle, actionClidTxCleanup, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** DT-AS (dual tone alert signal) VMWI.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateVmwiTxDtAsIdle[] = {
{CLASSSTM_VMWI_ON,            stateVmwiTxDtAsSendDtAs,   {actionOnhookTransmission, actionVmwiOnFormatData, actionSendDualToneSignal}},
{CLASSSTM_VMWI_OFF,           stateVmwiTxDtAsSendDtAs,   {actionOnhookTransmission, actionVmwiOffFormatData, actionSendDualToneSignal}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxDtAsSendDtAs[] = {
{CLASSSTM_TONE_GEN_EVT,       stateVmwiTxDtAsPreClidTx,  {actionFskAfterDtasDelay, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxDtAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxDtAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxDtAsClidTx,     {actionClidTxStart, actionPreventIdle, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxDtAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxDtAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateVmwiTxDtAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateVmwiTxDtAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxDtAsIdle,       {actionAllowIdle, actionClidTxCleanup, actionNormalPolarityIdle}},
{CLASSSTM_OFFHOOK,            stateVmwiTxDtAsIdle,       {actionAllowIdle, actionClidTxCleanup, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxDtAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxDtAsIdle,       {actionNormalPolarityIdle, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxDtAsIdle,       {0, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** RP-AS (ring pulse alert signal) VMWI.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateVmwiTxRpAsIdle[] = {
{CLASSSTM_VMWI_ON,            stateVmwiTxRpAsSendRpAs,   {actionVmwiOnFormatData, actionSendRingPulseSignal,0}},
{CLASSSTM_VMWI_OFF,           stateVmwiTxRpAsSendRpAs,   {actionVmwiOffFormatData, actionSendRingPulseSignal,0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxRpAsSendRpAs[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxRpAsPreClidTx,  {actionFskAfterRpasDelay, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxRpAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxRpAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxRpAsClidTx,     {actionClidTxStart, actionPreventIdle, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxRpAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxRpAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateVmwiTxRpAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateVmwiTxRpAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxRpAsIdle,       {actionAllowIdle, actionClidTxCleanup, actionNormalPolarityIdle}},
{CLASSSTM_OFFHOOK,            stateVmwiTxRpAsIdle,       {actionAllowIdle, actionClidTxCleanup, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxRpAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxRpAsIdle,       {actionNormalPolarityIdle, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxRpAsIdle,       {0, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};



/*
** LR-AS (Loop reversal, dual tone alert signal) VMWI.
**
** EVENT                      NEXT STATE                 ACTION FUNCTIONS
*/
const SME_STATE stateVmwiTxLrAsIdle[] = {
{CLASSSTM_VMWI_ON,            stateVmwiTxLrAsPreDtas,    {actionVmwiOnFormatData, actionDtasAfterLrDelay,0}},
{CLASSSTM_VMWI_OFF,           stateVmwiTxLrAsPreDtas,    {actionVmwiOffFormatData, actionDtasAfterLrDelay,0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxLrAsPreDtas[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxLrAsSendDtAs,   {actionSendDualToneSignal, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxLrAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxLrAsSendDtAs[] = {
{CLASSSTM_TONE_GEN_EVT,       stateVmwiTxLrAsPreClidTx,  {actionFskAfterLrDtasDelay, 0, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxLrAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxLrAsPreClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxLrAsClidTx,     {actionClidTxStart, actionPreventIdle, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxLrAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxLrAsClidTx[] = {
{CLASSSTM_CLID_TX_END,        stateVmwiTxLrAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TONE_GEN_EVT,       stateVmwiTxLrAsPostClidTx, {actionAllowIdle, actionPostVmwiFskDelay, 0}},
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxLrAsIdle,       {actionAllowIdle, actionClidTxCleanup, actionNormalPolarityIdle}},
{CLASSSTM_OFFHOOK,            stateVmwiTxLrAsIdle,       {actionAllowIdle, actionClidTxCleanup, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};

const SME_STATE stateVmwiTxLrAsPostClidTx[] = {
{CLASSSTM_TIMER_EXPIRE,       stateVmwiTxLrAsIdle,       {actionClidTxCleanup, actionNormalPolarityIdle, 0}},
{CLASSSTM_OFFHOOK,            stateVmwiTxLrAsIdle,       {actionClidTxCleanup, 0, 0}},
{SME_EVENT_NULL,              0,                         {0, 0, 0}}};




/* --------------------------------------------------------------------------
** Action functions.
*/

/*-----------------------*/
/* CAS control functions */
/*-----------------------*/


static int actionStartRing( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Ensure CAS processing is enabled */
   casCtlIgnoreHookState( parmp->casCtlHandle, CAS_IGNOREHOOKSTATE_OFF );

   if ( parmp->classType == CLASS_MSG_ONHOOK_CLID )
   {
      /* clidTxDelay defines the timing of the CLID TX data transmission start
      ** (FSK) after the end of the first ring. Because the command to start
      ** the FSK has to go through Host-DSP interface, there is a processing
      ** delay we need to account for in order to meet the exact timing. */
      if (parmp->ringInfo->clidTxDelay > FSK_AFTER_RINGING_PROCESSING_DELAY_MSEC)
      {
         parmp->ringInfo->clidTxDelay -= FSK_AFTER_RINGING_PROCESSING_DELAY_MSEC;
      }
      else
      {
         parmp->ringInfo->clidTxDelay = 0;
      }

      /* Call CAS control function to turn ring profile on */
      casCtlRingProfileOn( parmp->casCtlHandle, parmp->ringInfo, TRUE );
   }

   return( SME_EVENT_NULL );
}



static int actionStopRing( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Ensure CAS processing is enabled */
   casCtlIgnoreHookState( parmp->casCtlHandle, CAS_IGNOREHOOKSTATE_OFF );

   /* call CAS control function to turn ring off and go on hook */
   casCtlRingOff( parmp->casCtlHandle, FALSE );

   return( SME_EVENT_NULL );
}


static int actionReversePolarityAndCarRing( void *datap )
{
   CLASSSTM_PARM       *parmp;
   CLASSSTM_RING_STATE  ringState = {0};

   parmp = (CLASSSTM_PARM *)datap;

   /* block certain CAS events from the host */
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_ALL;

   /* start ring from CAS control module */
#if VRG_COUNTRY_CFG_JAPAN
   ringState.pattern = CAS_CTL_RING_JAPAN_CAR;
#else
   ringState.pattern = 0;
#endif
   ringState.ringType = CAS_CTRL_STATIC_RING;
   casCtlRingProfileOn( parmp->casCtlHandle, &ringState, TRUE );

   return( SME_EVENT_NULL );
}

static int actionReversePolarityAndIrRing( void *datap )
{
   CLASSSTM_PARM       *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Recover CAS events from the host */
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_NONE;

   parmp->ringInfo->clidTxDelay = 0;

   /* Call CAS control function to turn ring profile on */
   casCtlRingProfileOn( parmp->casCtlHandle, parmp->ringInfo, FALSE );

   return( SME_EVENT_NULL );
}

static int actionNormalPolarity( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* call CAS control function to set the polarity */
   casCtlChangePolarity( parmp->casCtlHandle,
                         CAS_CTL_POLARITY_FORWARD,
                         CAS_CTL_EVENT_NONE,
                         0 );

   return( SME_EVENT_NULL );
}


static int actionNormalPolarityIdle( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* send CAS control command to go idle with normal polarity */
   casCtlSetState( parmp->casCtlHandle, CAS_CTL_FXO_IDLE );

   return( SME_EVENT_NULL );
}


static int actionOnhookTransmission( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* send CAS control command to go on-hook data transmission mode. */
   casCtlSetState( parmp->casCtlHandle, CAS_CTL_FXO_ALERTING_OHT );

   return( SME_EVENT_NULL );
}


static int actionSendRingPulseSignal( void *datap )
{
   CLASSSTM_PARM   *parmp;
   UINT32           duration;

   parmp = (CLASSSTM_PARM *)datap;

   duration = RING_PULSE_DURATION_MSEC;
#if VRG_COUNTRY_CFG_INDIA
   if (parmp->country == VRG_COUNTRY_INDIA)
   {
      duration = 400;
   }
#endif

   /* send CAS control command to go on-hook data transmission mode. */
   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_RING,
                           duration );


   return( SME_EVENT_NULL );
}


static int actionFskAfterDtasDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           parmp->fskAfterDtas - FSK_AFTER_ALERTING_PROCESSING_DELAY_MSEC );

   return( SME_EVENT_NULL );
}

static int actionPreClidAndDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           0 );

   return( SME_EVENT_NULL );
}

static int actionFskAfterLrDtasDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Maintain line reversal state and delay the
   ** start of CLID data for the required time,
   ** then generate an TIMER_EXPIRY event to move on */
   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR,
                           parmp->fskAfterDtas - FSK_AFTER_ALERTING_PROCESSING_DELAY_MSEC );

   return( SME_EVENT_NULL );
}

static int actionFskAfterRpasDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           parmp->fskAfterRp - FSK_AFTER_RINGING_PROCESSING_DELAY_MSEC );

   return( SME_EVENT_NULL );
}

static int actionPolNormal( void *datap)
{
   CLASSSTM_PARM   *parmp;
   UINT32          duration;

   parmp = (CLASSSTM_PARM *)datap;

   switch ( parmp->classType )
   {  
      case CLASS_MSG_ONHOOK_CLID:
      {  
         if ( parmp->clidProtocol == CLASS_SIG_TYPE_DTMF_CLID )
         { 
            duration = parmp->ringAfterFsk - parmp->dtmfParmp->pulseTime - DTMF_TONE_GEN_EVENT_DELAY_MSEC;
         }
         else
         {
            duration = parmp->ringAfterFsk;
         }
      }
      break;

      default:
      {
         duration = parmp->ringAfterFsk;
      }
      break;
   }

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT, /*polarity back to normal*/
                           (duration - RING_AFTER_FSK_PROCESSING_DELAY_MSEC)/2 );

   return( SME_EVENT_NULL );

}

static int actionPolNormalAfterFskDelay( void *datap)
{
   CLASSSTM_PARM   *parmp;
   UINT32           duration;

   parmp = (CLASSSTM_PARM *)datap;

   switch ( parmp->classType )
   { 
      case CLASS_MSG_ONHOOK_CLID:
      {  
         if ( parmp->clidProtocol == CLASS_SIG_TYPE_DTMF_CLID )
         {
            duration = parmp->ringAfterFsk - parmp->dtmfParmp->pulseTime - DTMF_TONE_GEN_EVENT_DELAY_MSEC;
         } 
         else
         {
            duration = parmp->ringAfterFsk;
         } 
      }  
      break;

      default:
      { 
         duration = parmp->ringAfterFsk;
      }
      break;
   }

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR, /*maintain line reversal status*/
                           (duration - RING_AFTER_FSK_PROCESSING_DELAY_MSEC)/2 );

   return( SME_EVENT_NULL );

}

static int actionRingAfterFskDelay( void *datap )
{
   CLASSSTM_PARM *parmp;
   UINT32         duration;

   parmp = (CLASSSTM_PARM *)datap;

   switch ( parmp->classType )
   {
      case CLASS_MSG_ONHOOK_CLID:
      {
         if ( parmp->clidProtocol == CLASS_SIG_TYPE_DTMF_CLID )
         {
            duration = parmp->ringAfterFsk - parmp->dtmfParmp->pulseTime - DTMF_TONE_GEN_EVENT_DELAY_MSEC;
         }
         else
         {
            duration = parmp->ringAfterFsk;
         }
      }
      break;

      default:
      {
         duration = parmp->ringAfterFsk;
      }
      break;
   }

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           duration - RING_AFTER_FSK_PROCESSING_DELAY_MSEC );

   return( SME_EVENT_NULL );
}


static int actionEnableHookStateAfterLrDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Enable CAS processing on this endpoint */
   casCtlIgnoreHookState( parmp->casCtlHandle, CAS_IGNOREHOOKSTATE_OFF );

   return( SME_EVENT_NULL );
}


static int actionDtasAfterLrDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Disable CAS processing on this endpoint */
   casCtlIgnoreHookState( parmp->casCtlHandle, CAS_IGNOREHOOKSTATE_ON );

   /* Perform a line reversal and delay for required time
   ** before generating TIMER EXPIRY event */
   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR,
                           parmp->dtasAfterLr - FSK_AFTER_RINGING_PROCESSING_DELAY_MSEC );

   return( SME_EVENT_NULL );
}


static int actionPostVmwiFskDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           POST_VMWI_FSK_DELAY_MSEC );

   return( SME_EVENT_NULL );
}



/*--------------------------*/
/* CLIDTX Service functions */
/*--------------------------*/

static int actionClidTxStart( void *datap )
{
   CLASSSTM_PARM   *parmp;
   parmp = (CLASSSTM_PARM *)datap;

   switch ( parmp->classType )
   {
      case CLASS_MSG_VMWI:
      {
         if ( parmp->vmwiProtocol == CLASS_SIG_TYPE_DTMF_VMWI )
         {
            /* Call HDSP function to start the DTMF transmitter */
            hdspClassDtmfTransmitVmwi( parmp->vhdHdl, parmp->vmwiType, parmp->dtmfParmp );
         }
         else
         {
            /* Call HDSP function to start the CLID transmitter */
            hdspClassTransmit( parmp->vhdHdl );
         }
      }
      break;

      case CLASS_MSG_ONHOOK_CLID:
      {
         if ( parmp->clidProtocol == CLASS_SIG_TYPE_DTMF_CLID )
         {
            /* Call HDSP function to start the DTMF transmitter */
            hdspClassDtmfTransmit( parmp->vhdHdl, parmp->clidInfo, parmp->dtmfParmp, parmp->dBmSkew );
         }
         else
         {
            /* Call HDSP function to start the CLID transmitter */
            hdspClassTransmit( parmp->vhdHdl );
         }
      }
      break;

      default:
      {
         /* Call HDSP function to start the CLID transmitter */
         hdspClassTransmit( parmp->vhdHdl );
      }
      break;
   }

   return( SME_EVENT_NULL );
}


static int actionSendDualToneSignal( void *datap )
{
   CLASSSTM_PARM          *parmp;
   parmp = (CLASSSTM_PARM *)datap;

   /* Static profile will be used for CAS tone, tone pattern bit = NULL */
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum,
                                   CT_DTAS_ONHOOK,
                                   0,
                                   0,
                                   NULL,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionSendDualToneSignal - failed to play DTAS signal " ));
   }

   return( SME_EVENT_NULL );
}


static int actionClidTxCleanup( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* turn off CAS event blocking */
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_NONE;

   /* call HDSP function to stop the CLIDTX transmitter */
   if ( hdspClassStopTransmit( parmp->vhdHdl ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "HDSP: Class Stop Failed in startup on vhdHdl %x", parmp->vhdHdl ));
   }

   /* Ensure CAS processing is enabled */
   casCtlIgnoreHookState( parmp->casCtlHandle, CAS_IGNOREHOOKSTATE_OFF );

   return( SME_EVENT_NULL );
}

static int actionPreventIdle( void *datap )
{
   CLASSSTM_PARM *parmp = (CLASSSTM_PARM *)datap;
   istwEvent(parmp->vhdHdl, ISTW_SIGNALLING, 1);
   return( SME_EVENT_NULL );
}

static int actionAllowIdle( void *datap )
{
   CLASSSTM_PARM *parmp = (CLASSSTM_PARM *)datap;
   istwEvent(parmp->vhdHdl, ISTW_SIGNALLING, 0);
   return( SME_EVENT_NULL );
}

static int actionVmwiOnFormatData( void *datap )
{
   CLASSSTM_PARM *parmp = (CLASSSTM_PARM *)datap;

   if ( parmp->vmwiProtocol == CLASS_SIG_TYPE_DTMF_VMWI )
   {
      /* DTMF VMWI - no class message is necessary */
      return( SME_EVENT_NULL );
   }

   return ( actionVmwi((CLASSSTM_PARM *)datap, CLASS_VMWI_ACTIVATE ));
}


static int actionVmwiOffFormatData( void *datap )
{
   CLASSSTM_PARM *parmp = (CLASSSTM_PARM *)datap;

   if ( parmp->vmwiProtocol == CLASS_SIG_TYPE_DTMF_VMWI )
   {
      /* DTMF VMWI - no class message is necessary */
      return( SME_EVENT_NULL );
   }

   return ( actionVmwi((CLASSSTM_PARM *)datap, CLASS_VMWI_DEACTIVATE ));
}


static int actionVmwi( CLASSSTM_PARM *parmp, UINT16 type )
{
   SINT16 rc;

   /* Stop CLIDTX Srv so that its TX queue is flushed of any previous CLASS packets */
   hdspClassStopTransmit( parmp->vhdHdl );

   /* Assemble VMWI message */
   rc = hdspClassVmwi( parmp->vhdHdl, parmp->endptNum, type, parmp->vmwiMsgFormat, parmp->fskParmp, parmp->country );
   if ( rc != HAPISUCCESS )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "actionVmwi: failed to send data, vhdHdl %d", parmp->vhdHdl ));
      return( SME_EVENT_NULL );
   }

   return( SME_EVENT_NULL );
}


static int actionVmwiSupervisoryDisconnect( void *datap )
{
   CLASSSTM_PARM    *parmp = (CLASSSTM_PARM *)datap;

   casCtlSupervisoryDisconnect( parmp->casCtlHandle, VMWI_OSI_DURATION_MSEC, CAS_OSI_VMWI );

   return( SME_EVENT_NULL );
}


static int actionClidTxFormatData( void *datap )
{
   CLASSSTM_PARM *parmp;
   SINT16         rc;
   UINT16         clidTxDelay = 0;

   parmp = (CLASSSTM_PARM *)datap;

   /*
   ** Stop CLIDTX Srv so that its TX queue is flushed of any previous CLASS packets
   */
   if (hdspClassStopTransmit( parmp->vhdHdl ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "CLASSSTM: hdspClassStopTransmit failed - vhdHdl=0x(%x)!!!", parmp->vhdHdl));
   }

   switch ( parmp->classType )
   {
      case CLASS_MSG_ONHOOK_CLID:
      {
         if ( parmp->clidProtocol == CLASS_SIG_TYPE_DTMF_CLID )
         {
            /* DTMF Caller ID - no class message is necessary */
            return( SME_EVENT_NULL );
         }
         else
         {
            /*
            ** The delay between the end of the alerting signal and start of FSK
            ** is handled by the CAS state machine. Therefore, tell hausware
            ** to generate the FSK immediately.
            */
            clidTxDelay = 0;
        }
      }
      break;

      case CLASS_MSG_OFFHOOK_CLID:
      {
         clidTxDelay = CLASS_CLID_OFFHOOK_DELAY_DEFAULT;
      }
      break;

      default:
      {
      }
      break;
   }

   /*
   ** Packetize the caller ID data
   */
   rc = hdspClassMessage( parmp->clidInfo,
                          parmp->vhdHdl,
                          parmp->endptNum,
                          parmp->country,
                          parmp->classType,
                          parmp->fskParmp,
                          clidTxDelay );

   if ( rc )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "actionClidTxFormatData: failed to send data, vhdHdl %d", parmp->vhdHdl ));
   }

   return( SME_EVENT_NULL );
}


/*--------------------------*/
/* Tone Service functions   */
/*--------------------------*/

static int actionStartFirstSasWithoutCas( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN  toneProfile;
   UINT16                  delay = 0; 

   parmp = (CLASSSTM_PARM *)datap;

   memcpy((void *)&toneProfile, (void *)&parmp->callWtgInfo->sasCustomProfile, sizeof(toneProfile));

   /* first tone pattern */
   toneProfile.tones = 1;
   /* first SAS tone delay */
   if( toneProfile.tone[0].silenceDuration <=0 )
   {
      toneProfile.tone[0].silenceDuration = 0;
      delay = parmp->callWtgInfo->delay;
   }
   else
   {
      delay = toneProfile.tone[0].silenceDuration;
      toneProfile.tone[0].silenceDuration = 0;
   }

   /* no repetitions for tone */
   toneProfile.repetitions = 0;
   toneProfile.tone[0].repetitions = 0;
   /* brief tone for SAS */
   toneProfile.noSteadyTone = 1;

   /* Provisioned tone pattern will be used for SAS tone, tone name will only be used to send an event in hdspToneon*/
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum, 
                                   parmp->callWtgInfo->profile,
                                   delay,
                                   HAPI_PTE_CADBIT_COMPLETE | HAPI_PTE_CADBIT_EVENT, /* Need event to repeat CW tone */
                                   &toneProfile,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStartIIT( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN  toneProfile;

   parmp = (CLASSSTM_PARM *)datap;

   memcpy((void *)&toneProfile, (void *)&parmp->callWtgInfo->sasCustomProfile, sizeof(toneProfile));

   /* The JPN IIT tone is
   ** a: 0.5s ON, 400HzX16Hz
   ** b: 0-4s OFF, we use 0.5s
   ** c: 0.05s ON, 400Hz
   ** d: 0.45s OFF
   ** c: 0.05s ON,
   ** e: (4- 0.05- 0.45 - 0.05)s OFF
    */

   /* Provisioned tone pattern will be used for SAS tone, tone name will only be used to send an event in hdspToneon*/
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum, 
                                   parmp->callWtgInfo->profile,
                                   parmp->callWtgInfo->delay,
                                   HAPI_PTE_CADBIT_COMPLETE | HAPI_PTE_CADBIT_EVENT, /* Need event to repeat CW tone */
                                   &toneProfile,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStartFirstSas( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN  toneProfile;

   parmp = (CLASSSTM_PARM *)datap;

   memcpy((void *)&toneProfile, (void *)&parmp->callWtgInfo->sasCustomProfile, sizeof(toneProfile));

   /* The first SAS tone is special because the way state machine
    * designed. It must be brief tone (not lasting), no delay, no
    * repetition, previous design relies on tone profile configuration
    * to provides these properties, however if configruation of SAS
    * tone with different tone pattern, it will break these implied
    * requirements.
    *
    * So we enforce these attributes without dependence on tone
    * profile configuration
    */

   /* only first tone pattern */
   toneProfile.tones = 1;
   /* no repetitions for tone */
   toneProfile.repetitions = 0;
   toneProfile.tone[0].repetitions = 0;
   /* minimize delay between SAS and CAS tone */
   toneProfile.tone[0].silenceDuration = 0;
   /* brief tone for SAS */
   toneProfile.noSteadyTone = 1;

   /* Provisioned tone pattern will be used for SAS tone, tone name will only be used to send an event in hdspToneon*/
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum, 
                                   parmp->callWtgInfo->profile,
                                   CLASS_CLID_SAS_CAS_DELAY,
                                   HAPI_PTE_CADBIT_COMPLETE | HAPI_PTE_CADBIT_EVENT, /* Need event to repeat CW tone */
                                   &toneProfile,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}


static int actionStartSasWithDelay( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN  toneProfile;

   parmp = (CLASSSTM_PARM *)datap;

   memcpy((void *)&toneProfile, (void *)&parmp->callWtgInfo->sasCustomProfile, sizeof(toneProfile));

   /* multiple tone patterns in tone profile, we ignore the first
    * pattern as it already been played, We should play rest of
    * sequence within profile.
    */
   if( toneProfile.tones > 1 )
   {
      toneProfile.tones--;
      /* move rest of tones forward */
      for( int i = 0; i < toneProfile.tones; i++ )
      {
          memmove( (void *)&(toneProfile.tone[i]), (void *)&(toneProfile.tone[i+1]), sizeof(HDSP_TONE_COMPONENT));
      }
   }

   /* set delay time */
   for( int i = 0; i < toneProfile.tones; i++ )
   {
      if( toneProfile.tone[i].silenceDuration <= 0 )
      {
         /* if silence of tone is 0ms, use CallWtgInfo setting */
         toneProfile.tone[i].silenceDuration = parmp->callWtgInfo->delay;
      }
   }

   /* Provisioned tone pattern will be used for SAS tone, tone name will only be used to send an event in hdspToneon*/
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum,
                                   parmp->callWtgInfo->profile,
                                   0,
                                   0,
                                   &toneProfile,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStartIITc( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN  toneProfile, *pTone;

   parmp = (CLASSSTM_PARM *)datap;

   memset((void *)&toneProfile, 0, sizeof(toneProfile));
   pTone = &parmp->callWtgInfo->sasCustomProfile;

   /* The JPN IIT tone is
   ** a: 0.5s ON, 400HzX16Hz
   ** b: 0-4s OFF, we use 0.5s
   ** c: 0.05s ON, 400Hz
   ** d: 0.45s OFF
   ** c: 0.05s ON,
   ** e: (4- 0.05- 0.45 - 0.05)s OFF
    */
   /* only get cdce tone pattern */
   toneProfile.tones = 2;
   /* repetitions for tone */
   toneProfile.repetitions = 1000;
   /* brief tone for SAS */
   toneProfile.noSteadyTone = 1;
   /* Just copy cdce state */
   for( int i = 0; i < MAX_TONE_COMPONENTS-1; i++ ) 
   {
	   toneProfile.tone[i] = pTone->tone[i+1];
   }

   /* Provisioned tone pattern will be used for SAS tone, tone name will only be used to send an event in hdspToneon*/
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum,
                                   CT_NOTONE,
                                   parmp->callWtgInfo->delay,
                                   0,
                                   &toneProfile,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStartCas( void *datap )
{
   CLASSSTM_PARM          *parmp;
   HDSP_TONE_PROV_PATTERN *pToneProfile;
   UINT16                  delay;    /* delay between CAS and SAS tones */

   parmp = (CLASSSTM_PARM *)datap;

   pToneProfile = &parmp->callWtgInfo->sasCustomProfile;

   /* there are multiple SAS tones in tone profile, and first pattern 
    * silence period is longer than total length of CAS tone-on &
    * tone-off & delay for DTMF ack time, then using this silence
    * period value instead.
    *
    * Otherwise using value from configuration item
    * CallWtgDelay.
    *
    * 100 ms is CAS tone tone-on time
    */
   if( pToneProfile->tones > 1 && pToneProfile->tone[0].silenceDuration > (HDSP_DTMF_ACK_DELAY + 100) )
   {
       delay = pToneProfile->tone[0].silenceDuration - HDSP_DTMF_ACK_DELAY - 100;
   }
   else
   {
       delay = parmp->callWtgInfo->delay;
   }


   /* Static profile will be used for CAS tone, tone pattern bit = NULL */
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum,
                                   CT_DTAS_OFFHOOK,
                                   delay,
                                   0,
                                   NULL,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStartCAT( void *datap )
{
   CLASSSTM_PARM          *parmp;
   UINT16                  delay;    /* delay between CAS and SAS tones */

   parmp = (CLASSSTM_PARM *)datap;

   delay = parmp->callWtgInfo->delay;

   /* Static profile will be used for CAS tone, tone pattern bit = NULL */
   if ( HAPISUCCESS != hdspToneOn( parmp->vhdHdl,
                                   parmp->endptNum,
                                   CT_CAT_OFFHOOK,
                                   delay,
                                   0,
                                   NULL,
                                   EGRESS_TONE,
                                   FALSE,
                                   parmp->country ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStartSasCas - failed to turn on tone" ));
   }

   return ( SME_EVENT_NULL );
}

static int actionStopSasCas( void *datap )
{
   CLASSSTM_PARM *parmp;
   SINT16        rc;

   parmp = (CLASSSTM_PARM *)datap;

   rc = hdspToneOff( parmp->vhdHdl, EGRESS_TONE );
   if ( rc != HAPISUCCESS )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT,  "ERROR: actionStopSasCas - failed to turn off tone" ));
   }

   actionUnmuteAudio(datap);

   return ( SME_EVENT_NULL );
}

static int actionBlockPulseCasEvents( void *datap )
{
   CLASSSTM_PARM          *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Block CAS pulse-dial events from being notified.
   ** This is because some CWCID devices purposfully present an onhook state
   ** on the line to check for presence of extension phones.
   ** This may look like a pulse digit event if we don't block
   ** the CAS events here */
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_PULSE;

   return ( SME_EVENT_NULL );
}

static int actionUnblockPulseCasEvents( void *datap )
{
   CLASSSTM_PARM          *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   /* Unblock CAS events, let them be notified */
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_NONE;

   return ( SME_EVENT_NULL );
}

static int actionEnableFastSlicModes( void *datap )
{
   CLASSSTM_PARM          *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlEnableFastSlicStateMode(parmp->casCtlHandle, TRUE);

   return ( SME_EVENT_NULL );
}

static int actionDisableFastSlicModes( void *datap )
{
   CLASSSTM_PARM          *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlEnableFastSlicStateMode(parmp->casCtlHandle, FALSE);

   return ( SME_EVENT_NULL );
}

static int actionMuteAudio( void *datap )
{
   CLASSSTM_PARM          *parmp;
   parmp = (CLASSSTM_PARM *)datap;
   
   muteConnection( parmp->endptNum, TRUE );
   return ( SME_EVENT_NULL );
}

static int actionUnmuteAudio( void *datap )
{
   CLASSSTM_PARM          *parmp;
   parmp = (CLASSSTM_PARM *)datap;
   
   muteConnection( parmp->endptNum, FALSE );
   return ( SME_EVENT_NULL );
}

static int actionDelay( void *datap )
{
   /* Insert a delay */
   bosSleep(CLASSII_CLID_IIT_DELAY);
   return ( SME_EVENT_NULL );
}

static int actionReversePolarityAndDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

    casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR,
                           10 );

   return( SME_EVENT_NULL );
}

static int actionReversePolarityAndDelayJapan( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

    casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR,
                           CLASSI_JPN_PR_CAS_DELAY );

   return( SME_EVENT_NULL );
}

static int actionReportEventOnHook( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_ALL;
 
   /* call CAS control function to set the polarity AND generate on-hook event */
   casCtlChangePolarity( parmp->casCtlHandle,
                         CAS_CTL_POLARITY_REVERSE,
                         CAS_CTL_EVENT_ONHOOK,
                         0 );

   return( SME_EVENT_NULL );
}

static int actionReportEventJP( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_NONE;

   /* call CAS control function to set the polarity AND generate off-hook event */
   casCtlChangePolarity( parmp->casCtlHandle,
                         CAS_CTL_POLARITY_FORWARD,
                         CAS_CTL_EVENT_MUTE_EXPIRE_JP,
                         0 );

   return( SME_EVENT_NULL );
}

static int actionWaitIrDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;
   *parmp->evBlockp = CLASSSTM_CASEVT_BLOCK_NONE;
   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHTR,
                           CLASSI_JPN_CAR_WAIT_HOOK_DELAY );

   return( SME_EVENT_NULL );
}

static int actionWaitOnHookDelay ( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_JAPAN_ALERTING_CLID_OFFHOOK,
                           CLASSI_JPN_CAR_ABORTED_DELAY );

   return( SME_EVENT_NULL );
}

static int actionNormalPolarityAndDelay( void *datap )
{
   CLASSSTM_PARM   *parmp;

   parmp = (CLASSSTM_PARM *)datap;

   casCtlSetStateGenEvent( parmp->casCtlHandle,
                           CAS_CTL_FXO_ALERTING_OHT,
                           CLASSI_CN_CLID_DTMF_DELAY );

   return( SME_EVENT_NULL );
}
/****************************************************************************
*
*  classStmEventProcess - custom local area signalling service state machine
*
*****************************************************************************
*
*  PURPOSE:
*     This function processes events through the state machine engine.
*
*  PARAMETERS:
*     stmMemp  - pointer to state machine instance memory
*     event    - event to process
*
*  RETURNS:
*     Nothing
*
*  NOTE:
*
****************************************************************************/
void classStmEventProcess( CLASSSTM_MEM *clidState, int event, int endptNum )
{
   int            transitions;
   CLASSSTM_PARM  stmParm;


   /* Don't process event if state-machine hasn't been initialized */
   if ( clidState->currentStatep == NULL )
   {
      return;
   }


   /* fill in the parmeter structure for the state machine */
   stmParm.casCtlHandle    = clidState->casCtlHandle;
   stmParm.vhdHdl          = clidState->vhdHdl;
   stmParm.ringInfo        = &clidState->ringInfo;
   stmParm.evBlockp        = &clidState->evBlock;
   stmParm.clidInfo        = &clidState->clidInfo;
   stmParm.classType       = clidState->classType;
   stmParm.vmwiType        = clidState->vmwiType;
   stmParm.country         = clidState->country;
   stmParm.callWtgInfo     = &clidState->callWtgInfo;
   stmParm.fskAfterRing    = clidState->fskAfterRing;
   stmParm.ringAfterFsk    = clidState->ringAfterFsk;
   stmParm.fskAfterDtas    = clidState->fskAfterDtas;
   stmParm.fskAfterRp      = clidState->fskAfterRp;
   stmParm.dtasAfterLr     = clidState->dtasAfterLr;
   stmParm.clidProtocol    = clidState->clidProtocol;
   stmParm.vmwiProtocol    = clidState->vmwiProtocol;
   stmParm.vmwiMsgFormat   = clidState->vmwiMsgFormat;
   stmParm.fskParmp        = clidState->fskParmp;
   stmParm.dtmfParmp       = clidState->dtmfParmp;
   stmParm.dBmSkew         = clidState->dBmSkew;
   stmParm.endptNum          = endptNum;


#if CLID_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_EPT, "*** Input event '%s' 0x%lx", getEventString(event), event));
   VRG_LOG_DBG((VRG_LOG_MOD_EPT, "*** Line %d: Old state = %s", clidState->casCtlHandle, getStateString(clidState->currentStatep)));
#endif

   if(!stmParm.vhdHdl)
      VRG_LOG_WARN((VRG_LOG_MOD_EPT,  "%s: invalid VHD for line %d", __FUNCTION__, endptNum ));

   /* run the event through the state machine */
   clidState->currentStatep = smeProcess( clidState->currentStatep,
                                          &stmParm,
                                          event,
                                          &transitions );

#if CLID_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_EPT,  "*** Line %d: New state = %s", clidState->casCtlHandle, getStateString(clidState->currentStatep)));
#endif

}


/****************************************************************************
*
*  classStmInit
*
*****************************************************************************
*
*  PURPOSE:
*     Initialize the state machine memory for one channel.
*
*  PARAMETERS:
*     stmMemp  - pointer to state machine instance memory
*     casCtlHandle    - physical endpoint number (0-referenced)
*     vhdhdl   - VHD handle used to transmit caller id
*     country  - country type
*
*  RETURNS:
*     Nothing
*
*  NOTE:
*
****************************************************************************/
SINT16 classStmInit
(
   CLASSSTM_MEM  *stmMemp,
   UINT16         casCtlHandle,
   UINT16         vhdhdl,
   VRG_COUNTRY    country
)
{
   memset( stmMemp, 0, sizeof( CLASSSTM_MEM ));

   stmMemp->casCtlHandle   = casCtlHandle;
   stmMemp->vhdHdl         = vhdhdl;
   stmMemp->country        = country;
   stmMemp->evBlock        = FALSE;
 
   classStmReset( stmMemp, CLASSSTM_TYPE_ONHOOK_RING_CLID );


   if ( hdspClassEnable( vhdhdl ))
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "HDSP: Class enable Failed on vhdHdl %x", vhdhdl ));
      return ( HAPIFAILURE );
   }

   return ( HAPISUCCESS );
}


/****************************************************************************
*
*  classStmDeinit
*
*****************************************************************************
*
*  PURPOSE:
*     De-initialize the state machine memory for one channel.
*
*  PARAMETERS:
*     stmMemp - pointer to state machine instance memory
*
*  RETURNS:
*     Nothing
*
*  NOTE:
*
****************************************************************************/
void classStmDeinit( CLASSSTM_MEM *stmMemp )
{
#if 0
   /* CLID service is disabled with hapiClose */
   hdspClassDisable( stmMemp->vhdHdl );
#endif
   memset( stmMemp, 0, sizeof( CLASSSTM_MEM ));
}



/****************************************************************************
*
*  classStmReset
*
*****************************************************************************
*
*  PURPOSE:
*     Reset state machine data. The state is set based upon the requested
*     CLASS type (e.g. CLASS1, CLASS2, VMWI). Since multiple logical state
*     machines (one per CLASS type) are multiplexed using a single physical
*     state machine, it is important this function be invoked prior to sending
*     events to any of the logical state machines.
*
*  PARAMETERS:
*     stmMemp     - pointer to state machine instance memory
*     classType   - class type (class1, class2, vmwi...)
*
*  RETURNS:
*     Nothing
*
*  NOTE:
*
****************************************************************************/
void classStmReset( CLASSSTM_MEM *clidState, CLASSSTM_TYPE classStmType )
{
   CAS_CTL_HANDLE casCtlHandle   = clidState->casCtlHandle;
   UINT16         vhdHdl         = clidState->vhdHdl;
   VRG_COUNTRY    country        = clidState->country;

   memset( clidState, 0, sizeof( CLASSSTM_MEM ) );

   clidState->vhdHdl       = vhdHdl;
   clidState->casCtlHandle = casCtlHandle;
   clidState->country      = country;

   /*
   ** North American and European state machine.
   */
   if (classStmType == CLASSSTM_TYPE_OFFHOOK_CLID)
   {
      clidState->currentStatep   = stateClass2Idle;
      clidState->classType       = CLASS_MSG_OFFHOOK_CLID;
   }
   else if (classStmType == CLASSSTM_TYPE_ONHOOK_RING_CLID)
   {
      clidState->currentStatep   = stateClidTxNaIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if ( classStmType == CLASSSTM_TYPE_ONHOOK_LRCARIR_CLID )
   {
      clidState->currentStatep   = stateClidTxJpIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if ( classStmType == CLASSSTM_TYPE_OFFHOOK_CLID_JPN )
   {
      clidState->currentStatep   = stateClass2IdleJPN;
      clidState->classType       = CLASS_MSG_OFFHOOK_CLID;
   }
   else if (classStmType == CLASSSTM_TYPE_ONHOOK_DTAS_CLID)
   {
      clidState->currentStatep   = stateClidTxDtAsIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if (classStmType == CLASSSTM_TYPE_ONHOOK_RPAS_CLID)
   {
      clidState->currentStatep   = stateClidTxRpAsIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if (classStmType == CLASSSTM_TYPE_ONHOOK_LRAS_CLID)
   {
      clidState->currentStatep   = stateClidTxLrAsIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if ( classStmType == CLASSSTM_TYPE_OSI_VMWI )
   {
      clidState->currentStatep   = stateVmwiIdle;
      clidState->classType       = CLASS_MSG_VMWI;
   }
   else if ( classStmType == CLASSSTM_TYPE_DTAS_VMWI )
   {
      clidState->currentStatep   = stateVmwiTxDtAsIdle;
      clidState->classType       = CLASS_MSG_VMWI;
   }
   else if ( classStmType == CLASSSTM_TYPE_RPAS_VMWI )
   {
      clidState->currentStatep   = stateVmwiTxRpAsIdle;
      clidState->classType       = CLASS_MSG_VMWI;
   }
   else if ( classStmType == CLASSSTM_TYPE_LRAS_VMWI )
   {
      clidState->currentStatep   = stateVmwiTxLrAsIdle;
      clidState->classType       = CLASS_MSG_VMWI;
   }
   else if ( classStmType == CLASSSTM_TYPE_ONHOOK_NOAS_CLID )
   {
      clidState->currentStatep   = stateClidTxNoAsIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else if ( classStmType == CLASSSTM_TYPE_ONHOOK_LRDTMF_CLID )
   {
      clidState->currentStatep   = stateClidLRDTMFIdle;
      clidState->classType       = CLASS_MSG_ONHOOK_CLID;
   }
   else
   {
      clidState->currentStatep = NULL;
   }

   /* Initialize state variables */
   clidState->idleStatep   = clidState->currentStatep;

   /* Ensure CAS processing is enabled */
   casCtlIgnoreHookState( casCtlHandle, CAS_IGNOREHOOKSTATE_OFF );

#if CLID_DEBUG
   VRG_LOG_DBG((VRG_LOG_MOD_EPT, "*** classStmReset: Line %d; State = %s", clidState->casCtlHandle, getStateString(clidState->currentStatep) ));
#endif
}


/****************************************************************************
*
*  classStmIsIdle - CLASS state machine check for idle state
*
*****************************************************************************
*
*  PURPOSE:
*     Check if the state machine is in the idle state
*
*  PARAMETERS:
*     stmMemp - pointer to state machine instance memory
*
*  RETURNS:
*     TRUE if in idle, otherwise FALSE
*
*  NOTE:
*
****************************************************************************/
BOOL classStmIsIdle( CLASSSTM_MEM *stmMemp )
{
   if ( stmMemp->classType == CLASS_MSG_OFFHOOK_CLID )
   {
      /*
      ** Offhook caller-id state machine. This is a special case because the
      ** offhook caller-id state machine also doubles as the call-waiting tone
      ** generation state machine. We will consider the call-waiting generation
      ** states to be "idle",  i.e. not part of the clid generation protocol.
      */

      if ( ( stmMemp->currentStatep != stateClass2Idle               ) &&
           ( stmMemp->currentStatep != stateClass2PendingDelayDone   )     )
      {
         return ( FALSE );
      }
   }
   else
   {
      /*
      ** Onhook caller-id or VMWI.
      */

      if ( stmMemp->currentStatep != stmMemp->idleStatep )
      {
         return ( FALSE );
      }
   }


   return ( TRUE );
}


/* Debug code */
#if CLID_DEBUG
char* getStateString( const SME_STATE *state )
{
#define SSTR(x) if(state == x) return #x

      SSTR( stateClidTxNaIdle           );
      SSTR( stateClidTxNaWaitSilence    );
      SSTR( stateClidTxNaSendFsk        );
      SSTR( stateClidTxNaContFsk        );

      SSTR( stateClidTxDtAsIdle         );
      SSTR( stateClidTxDtAsSendDtAs     );
      SSTR( stateClidTxDtAsPreClidTx    );
      SSTR( stateClidTxDtAsClidTx       );
      SSTR( stateClidTxDtAsPostClidTx   );
      SSTR( stateClidTxDtAsSendRing     );

      SSTR( stateClidTxRpAsIdle         );
      SSTR( stateClidTxRpAsSendRpAs     );
      SSTR( stateClidTxRpAsPreClidTx    );
      SSTR( stateClidTxRpAsClidTx       );
      SSTR( stateClidTxRpAsPostClidTx   );
      SSTR( stateClidTxRpAsSendRing     );

      SSTR( stateClidTxLrAsIdle         );
      SSTR( stateClidTxLrAsPreDtas      );
      SSTR( stateClidTxLrAsSendDtAs     );
      SSTR( stateClidTxLrAsPreClidTx    );
      SSTR( stateClidTxLrAsClidTx       );
      SSTR( stateClidTxLrAsPolNomal);
      SSTR( stateClidTxLrAsPostClidTx   );
      SSTR( stateClidTxLrAsSendRing     );

      SSTR( stateClass2Idle             );
      SSTR( stateClass2PendingCallid    );
      SSTR( stateClass2PendingSasDone   );
      SSTR( stateClass2PendingAck       );
      SSTR( stateClass2SendFsk          );
      SSTR( stateClass2PendingDelayDone );

      SSTR( stateClidTxJpIdle           );
      SSTR( stateClidTxJpSendPr         );
      SSTR( stateClidTxJpSendCar        );
      SSTR( stateClidTxJpSendFsk        );
      SSTR( stateClidTxJpSendIr         );
      SSTR( stateClidTxJpWaitOnHook     );
      SSTR( stateClidTxJpWaitSendIr     );

      SSTR( stateVmwiIdle               );
      SSTR( stateVmwiSendOsi            );
      SSTR( stateVmwiSendFsk            );

      SSTR( stateVmwiTxDtAsIdle         );
      SSTR( stateVmwiTxDtAsSendDtAs     );
      SSTR( stateVmwiTxDtAsPreClidTx    );
      SSTR( stateVmwiTxDtAsClidTx       );
      SSTR( stateVmwiTxDtAsPostClidTx   );

      SSTR( stateVmwiTxRpAsIdle         );
      SSTR( stateVmwiTxRpAsSendRpAs     );
      SSTR( stateVmwiTxRpAsPreClidTx    );
      SSTR( stateVmwiTxRpAsClidTx       );
      SSTR( stateVmwiTxRpAsPostClidTx   );

      SSTR( stateVmwiTxLrAsIdle         );
      SSTR( stateVmwiTxLrAsPreDtas      );
      SSTR( stateVmwiTxLrAsSendDtAs     );
      SSTR( stateVmwiTxLrAsPreClidTx    );
      SSTR( stateVmwiTxLrAsClidTx       );
      SSTR( stateVmwiTxLrAsPostClidTx   );

      SSTR(stateClass2IdleJPN             );
      SSTR(stateClass2PendingCallidJPN    );
      SSTR(stateClass2PendingIITDone      );
      SSTR(stateClass2SendCatDone         );
      SSTR(stateClass2IITc2e              );
      SSTR(stateClass2IITc                );

      SSTR(stateClidLRDTMFIdle            );
      SSTR(stateClidTxWaitIdle            );
      SSTR(stateClidTxNoLR2               );
      SSTR(stateClidTxNeedLR2             );
      SSTR(stateClidLR2AfterTx            );
      SSTR(stateClidAfterTx               );
      SSTR(stateClidTxDTMFAsIdle          );
      SSTR(stateClidLR1Pulse              );
      SSTR(stateClidLR2Pulse              );

      SSTR(stateClidTxNoAsIdle            );
      SSTR(stateClidTxNoAsWaitIdle        );

#undef SSTR
   return "State unknown!";
}

char* getEventString( int event )
{
#define ESTR(x) case x: return #x
   switch(event)
   {
      ESTR( CLASSSTM_CLID_RING           );
      ESTR( CLASSSTM_CLID_NODATA_RING    );
      ESTR( CLASSSTM_RING_OFF            );
      ESTR( CLASSSTM_CLID_FIRST_RINGOFF  );
      ESTR( CLASSSTM_OFFHOOK             );
      ESTR( CLASSSTM_ONHOOK              );
      ESTR( CLASSSTM_FLASH               );
      ESTR( CLASSSTM_EARLY_ONHOOK        );
      ESTR( CLASSSTM_TIMER_EXPIRE        );
      ESTR( CLASSSTM_CLID_TX_END         );
      ESTR( CLASSSTM_CLID_SAS_CAS        );
      ESTR( CLASSSTM_CLID_SAS_ONLY       );
      ESTR( CLASSSTM_CLID_INFO           );
      ESTR( CLASSSTM_CLID_SAS_CAS_OFF    );
      ESTR( CLASSSTM_TONE_GEN_EVT        );
      ESTR( CLASSSTM_CLID_ACK_RCVD       );
      ESTR( CLASSSTM_VMWI_ON             );
      ESTR( CLASSSTM_VMWI_OFF            );
      ESTR( CLASSSTM_VMWI_OSI_END        );
      default: break;
   }
#undef ESTR
   return "Event unknown!";
}
#endif
