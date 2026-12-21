/***************************************************************************
*
*  <:copyright-BRCM:2000:proprietary:voice
*  
*     Copyright (c) 2000 Broadcom 
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
*  :>
****************************************************************************/

#ifndef LHAPI_H
#define LHAPI_H

#ifndef HAPI_TYPES_H
#include <hapi_types.h>
#endif

#include <stddef.h>  /* Needed for size_t */

#include <hapi_dpr.h>
#include <hapi_rm.h>
#include <hapi_iocap.h>

void *lhapiIpcOpenChannel( HAPI_UINT16 vhdType, HAPI_UINT16 dspNum, HAPI_RM_OPEN_VHD_INFO *pVhdInfo );
void  lhapiIpcCloseChannel( void *ipcHandle );

unsigned lhapiIpcReadNoFree( void *ipcHandle, HAPI_UINT16 **ppBuf );
void     lhapiIpcFreeRead( void *ipcHandle );
unsigned lhapiIpcWrite( void *ipcHandle,
                        HAPI_UINT16 *pMsg1, unsigned msgLength1,
                        HAPI_UINT16 *pMsg2, unsigned msgLength2 );


void lhapiDprStatsInit( void );
void lhapiDprStatsGet( STATS_SET *statsp );
void lhapiDprStatsDiff( STATS_SET *seta, STATS_SET *setb );
void lhapiDprStatsPause( void );
void lhapiDprStatsUnpause( void );
void lhapiDprStatsSetPrescaler( HAPI_UINT16 prescale );
int  lhapiDprExclusiveExecStart( void );
void lhapiDprExclusiveExecEnd( int );


HAPI_UINT16 lhapiDcmGetProgramOverlayAddrHigh( void );
HAPI_UINT16 lhapiDcmGetProgramOverlayAddrLow( void );
HAPI_UINT16 lhapiDcmGetInstanceOverlayAddrHigh( void );
HAPI_UINT16 lhapiDcmGetInstanceOverlayAddrLow( void );


/*
**
*/
int lhapiDcmTransferFromInternalData
(
   void *pSrcBuf,
   unsigned destAddrHigh,
   unsigned destAddrLow,
   unsigned numWords
);

int lhapiDcmTransferFromInternalProgram
(
   void *pSrcBuf,
   unsigned destAddrHigh,
   unsigned destAddrLow,
   unsigned numWords
);

int lhapiDcmTransferToInternalData
(
   void *pDestBuf,
   unsigned srcAddrHigh,
   unsigned srcAddrLow,
   unsigned numWords
);

int lhapiDcmTransferToInternalProgram
(
   void *pDestBuf,
   unsigned srcAddrHigh,
   unsigned srcAddrLow,
   unsigned numWords
);


void lhapiProcessEntrySync( void );
void lhapiProcessEntryAsync( void );

/*
** Provide this for backward compatability
*/
#define lhapiProcessEntry()  lhapiProcessEntrySync()


void lhapiProcessIngress( void );
void lhapiProcessEgress( void );
void lhapiReenableInterrupt( void );

int lhapiTraceWrite( unsigned value );

unsigned int lhapiContextGet( void );

typedef void (*LHAPI_OFFLOAD_FUNC_PTR)( void *parm );

typedef struct
{
   LHAPI_OFFLOAD_FUNC_PTR funcPtr;
   void *parm;
 
} LHAPI_ITPC_OFFLOAD_STRUCT;

void lhapiKnlRunOffloadThreads( LHAPI_ITPC_OFFLOAD_STRUCT *offloadList, unsigned offloadCount, volatile int *offloadedActive );
void lhapiKnlOverrunCondition( unsigned int isOverrun );
void lhapiKnlScheduleReadyThreads( void );

int lhapiPveTransferHostToDspData
(
   HAPI_UINT16 dstaddr,
   HAPI_UINT16 srcaddrh,
   HAPI_UINT16 srcaddrl,
   size_t bytelen
);


HAPI_UINT32 lhapiPveGetPayloadBufAddr( HAPI_UINT16 vhdHandle );

void lhapiPveWriteHostPayload( HAPI_UINT16 *payloadp,      /* (i) address of destination payload buffer,
                                                              (o) because we write to the buffer */
                               HAPI_UINT16 *superpacketp,  /* (i) payload header for debug purposes, NULL if
                                                                  debugging is disabled. */
                               HAPI_UINT16 *superpayloadp, /* (i) payload data, not half-word aligned */
                               HAPI_UINT16 payloadSize,    /* (i) size of payload data, in bytes  */
                               HAPI_UINT16 payloadIdx );   /* (i) byte index for writing into payload buffer */

void lhapiIcpCalibrate( void );
void lhapiIcpStartIdle( void );
void lhapiIcpEndIdle( void );


int lhapiOsSemCreate( void **ppSem );
int lhapiOsSemGive( void *pSem );

int lhapiOsSemTake( void *pSem, int timeoutMs );
int lhapiOsSemReset( void *pSem );


HAPI_UINT16 lhapiRtpRand16(void);
int lhapiRtpTimeGet( HAPI_UINT32 *sec, HAPI_UINT32 *uSec );
int lhapiRtpNtpTimeGet( HAPI_UINT32 *sec, HAPI_UINT32 *uSec );
void lhapiRtpTimeSet( HAPI_UINT32 sec, HAPI_UINT32 uSec );

unsigned int lhapiGetCpu( void );
void lhapiPutCpu( void );

/*---------------------------------------------------------------------------
** Nested Support for Interrupt enable and disable
**
** Using the direct function call will produce a smaller code size.
** Calling the Lock and Unlock indirectly through the function pointers
** allows us to jump directly to the os function (e.g., intLock).  A two
** step call to intLock (i.e., lhapiBiosLock->intLock) would likely result
** in an extra cache miss.  Since these functions are called frequently
** we want to avoid cache missed.
*/
typedef  void *HSZBIOSSTATE;

HSZBIOSSTATE lhapiBiosLock( void );
void lhapiBiosUnlock( HSZBIOSSTATE state );

typedef  HSZBIOSSTATE (*LHAPI_FNCP_LOCK )( void );
typedef  void (*LHAPI_FNCP_UNLOCK)( HSZBIOSSTATE  );

extern LHAPI_FNCP_LOCK   LHAPI_gpFncLock;
extern LHAPI_FNCP_UNLOCK LHAPI_gpFncUnlock;

extern LHAPI_FNCP_LOCK   LHAPI_gpFncLockSMP;
extern LHAPI_FNCP_UNLOCK LHAPI_gpFncUnlockSMP;

#include <stdarg.h>

void lhapiErrorPrint(const char *format, ...);
void lhapiAssertHandler( void );

void lhapiSetHptTimerFreq(unsigned int cpuSpeed);

#endif /* LHAPI_H */
