/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:sip 
* 
*    Copyright (c) 2013 Broadcom 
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
*    Filename: voiceDispatch.h
*
****************************************************************************
*    Description:
*
*      This file contains the API for the voice dispatch Interface.
*
****************************************************************************/
 
#ifndef _VOICE_DISPATCH_H_
#define _VOICE_DISPATCH_H_

/* ---- Includes  -------------------------------------------- */
#include <bosMutex.h>
#include <dal_voice.h>
#include <cms_msg.h>

/* ---- Public Constants ------------------------------------- */
#define DISPATCH_MAX_TERMINALS            vrgEndptGetNumEndpoints()

#define DISPATCH_INVALID                  0xDEADBEEF
#define DISPATCH_NUM_CALLS_PER_TERM       3 /* Number of calls per terminal */
#define DISPATCH_MAX_LINES                20 /* Maximum number of lines (accounts) dispatch can handle */
#define DISPATCH_LINE_STATUS_SIZE         40 /* String size for line status */

#define dispLogErr(fmt,...)               voiceLog(VOICE_MODULE_DISP, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define dispLogInfo(fmt,...)              voiceLog(VOICE_MODULE_DISP, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define dispLogDebug(fmt,...)             voiceLog(VOICE_MODULE_DISP, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)

#define DISP_LOGERROR(fmt)                dispLogErr fmt
#define DISP_LOGINFO(fmt)                 dispLogInfo fmt
#define DISP_LOGDEBUG(fmt)                dispLogDebug fmt

/* ---- Public Types ----------------------------------------- */
typedef enum
{
   CALL_ACTIVE,
   CALL_MUTE,
   CALL_INACTIVE
} DISPATCH_CALL_STATE;

typedef struct
{
   BOS_UINT32    uTermNo;                                  /* System wide terminal number */
   BOS_UINT32    uTermId;                                  /* terminal id ( terminal type specific, primarily used for signalling )*/
   TERMTYPE      type;                                     /* Terminal type (FXS, FXO, etc.) */
   BOS_UINT32    uEpIdx;                                   /* Media interface Index ( endpoint id ) */
   BOS_UINT32    uEpRes;                                   /* Reserved media inteface index - used for DECT */
   BOS_UINT32    uCid[DISPATCH_NUM_CALLS_PER_TERM];        /* Call Id */
   BOS_UINT32    uLine[DISPATCH_NUM_CALLS_PER_TERM];       /* Line Id for each call */
   DISPATCH_CALL_STATE state[DISPATCH_NUM_CALLS_PER_TERM]; /* Call State */
} DISPATCH_TERMINAL_MAP;

/* We are using the cms msg defined structure because this structure is shared
 * by both  STL and voiceDispatch */
#define VOICE_CALL_STATS_BLK CmsMsgVoiceStatisticsResponse

extern BOS_MUTEX              dispMutex;

/* ---- Public Functions ------------------------------------ */
/***********************************************************************************
** FUNCTION:   dispInit
**
** PURPOSE:    Initializes the Dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE: Must be called before endpoint creation and callmanager initialization
***********************************************************************************/
BOS_STATUS dispInit( void );

/***********************************************************************************
** FUNCTION:   dispPhyCreate( void )
**
** PURPOSE:    Creates the physical endpoints listed in the dispatch layer
**
** PARAMETERS: None.
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE:       Must be called after dispatch initialization.
***********************************************************************************/
BOS_STATUS dispPhyCreate( void );

/***********************************************************************************
** FUNCTION:   dispConfigure( void )
**
** PURPOSE:    Sets the initial configuration of the dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE: Must be called after all endpoints have been created
***********************************************************************************/
BOS_STATUS dispConfigure( void );

/***********************************************************************************
** FUNCTION:   dispDeInit
**
** PURPOSE:    Deinitializes the dispatch layer
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE:
***********************************************************************************/
BOS_STATUS dispDeInit( void );

/***********************************************************************************
** FUNCTION:  dispMapTermIdToTermNum 
**
** PURPOSE:    Maps a terminal id and terminal type to a system wide terminal number
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    terminal number.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermIdToTermNum ( BOS_UINT32 termId, TERMTYPE terminalType );

/***********************************************************************************
** FUNCTION:   dispMapTermIdToEndptId
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal id and type
**
** PARAMETERS: termId - terminal id, terminalType - terminalType
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermIdToEndptId ( BOS_UINT32 termId, TERMTYPE terminalType  );

/***********************************************************************************
** FUNCTION:   dispMapTermNumToEndptId
**
** PURPOSE:    Returns the id of the endpoint assigned to a specific terminal number
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    Assigned endpoint id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermNumToEndptId( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   dispMapTermNumToTermId
**
** PURPOSE:    Maps the a system wide terminal number to a specific terminal id
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    interface specific terminal id.
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapTermNumToTermId ( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   mapTermTypeToEptType
**
** PURPOSE:    Maps terminal types to endpoint types
**
** PARAMETERS: termType - terminal type
**
** RETURNS:    mapped endpoint type.
**
** NOTE:
***********************************************************************************/
EPTYPE mapTermTypeToEptType( TERMTYPE termType );

/***********************************************************************************
** FUNCTION:   mapEptTypeToTermType
**
** PURPOSE:    maps endpoint types to terminal types
**
** PARAMETERS: epType - endpoint type
**
** RETURNS:    mapped terminal type
**
** NOTE:
***********************************************************************************/
TERMTYPE mapEptTypeToTermType( EPTYPE epType );

/***********************************************************************************
** FUNCTION:   dispUpdateTermMap
**
** PURPOSE:    Api function which updates the terminal map by retrieving latest terminal lists from MDM
**
** PARAMETERS: termType - Set to TERMTYPE_UNKNOWN if all terminals need update else set to specific type
**
** RETURNS:    BOS_STATUS_ERR if failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured
***********************************************************************************/
BOS_STATUS dispUpdateTermMap( TERMTYPE termType );

/***********************************************************************************
** FUNCTION:   dispDumpTermMap
**
** PURPOSE:    dumps the terminal mapping table
**
** PARAMETERS: None
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTE: Note this must be called after dispatch layer has been initialized and configured
***********************************************************************************/
BOS_STATUS dispDumpTermMap ( void );

/***********************************************************************************
** FUNCTION:  dispMapEndptIdToTermNum 
**
** PURPOSE:    Finds the assigned terminal for a specific endpoint id
**
** PARAMETERS: endptId - endpoint id
**
** RETURNS:    returns system wide terminal number for the specific assigned terminal
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispMapEndptIdToTermNum( BOS_UINT32 endptId );

/***********************************************************************************
** FUNCTION:   mapTermNumToTermType
**
** PURPOSE:    Maps a terminal number to a terminal type
**
** PARAMETERS: termNo - System wide terminal number
**
** RETURNS:    mapped terminal type
**
** NOTE:
***********************************************************************************/
TERMTYPE mapTermNumToTermType( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   dispProcessCallNew
**
** PURPOSE:    Assign a call-id to a terminal
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**             uLine  - Line id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessCallNew( BOS_UINT32 termNo, BOS_UINT32 uCid, BOS_UINT32 uLine );

/***********************************************************************************
** FUNCTION:   dispProcessCallEnd
**
** PURPOSE:    Remove a call id from an endpoint. This function differs from
**             dispProcessSesDelete in that it does not unassign an endpoint.
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessCallEnd( BOS_UINT32 termNo, BOS_UINT32 uCid );

/***********************************************************************************
** FUNCTION:   dispProcessIncoming
**
** PURPOSE:    Reserve an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessIncoming( BOS_UINT32 termNo, BOS_UINT32 uCid );

/***********************************************************************************
** FUNCTION:   dispProcessIncomingEnd
**
** PURPOSE:    Unreserve an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessIncomingEnd( BOS_UINT32 termNo, BOS_UINT32 uCid );

/***********************************************************************************
** FUNCTION:   dispProcessOnhook
**
** PURPOSE:    Unassign an endpoint if there is no call id for this terminal. If a
**             call id exists, we rely on session deletion to unassign the endpt.
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessOnhook( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   dispProcessOffhook
**
** PURPOSE:    Reserve and/or assign an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessOffhook( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   dispProcessOffhook
**
** PURPOSE:    Unassign an endpoint if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
***********************************************************************************/
BOS_STATUS dispProcessSesDelete( BOS_UINT32 termNo, BOS_UINT32 uCid );

/***********************************************************************************
** FUNCTION:   dispProcessSesCreate
**
** PURPOSE:    Assign a call-id to a terminal if necessary for this call
**
** PARAMETERS: termNo - terminal number
**             uCid   - Call id of this call
**             uLine  - Line id of this call
**
** RETURNS:    BOS_STATUS_ERR on failure.
**
** NOTES:      Session creation assumes that an endpoint is assigned.
***********************************************************************************/
BOS_STATUS dispProcessSesCreate( BOS_UINT32 termNo, BOS_UINT32 uCid, BOS_UINT32 uLine );

/***********************************************************************************
** FUNCTION:   dispGetReservedEndpt
**
** PURPOSE:    Find the reserved endpoint for this terminal
**
** PARAMETERS: termNo - terminal number
**
** RETURNS:    DISPATCH_INVALID.
***********************************************************************************/
BOS_UINT32 dispGetReservedEndpt( BOS_UINT32 termNo );

/***********************************************************************************
** FUNCTION:   dispSetCallState
**
** PURPOSE:    Set the call state of a particular call
**
** PARAMETERS: uTerminal  - terminal id
**             uCid       - call id
**             state      - new call state
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
***********************************************************************************/
BOS_STATUS dispSetCallState( BOS_UINT32 uTerminal, BOS_UINT32 uCid, DISPATCH_CALL_STATE state );

/***********************************************************************************
** FUNCTION:   dispGetActiveLine
**
** PURPOSE:    Gets the line for the active call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Line ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetActiveLine( BOS_UINT32 uTerminal );

/***********************************************************************************
** FUNCTION:   dispGetActiveCall
**
** PURPOSE:    Gets the first active call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Call ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetActiveCall( BOS_UINT32 uTerminal );

/***********************************************************************************
** FUNCTION:   dispGetInactiveCall
**
** PURPOSE:    Gets the first inactive call on a particular terminal.
**
** PARAMETERS: uTerminal  - terminal id
**
** RETURNS:    Call ID on success, DISPATCH_INVALID otherwise.
***********************************************************************************/
BOS_UINT32 dispGetInactiveCall( BOS_UINT32 uTerminal );

/***********************************************************************************
** FUNCTION:   dispGetFxoTerm
**
** PURPOSE:    Gets the FXO terminal number, if it exists
**
** PARAMETERS: Nothing.
**
** RETURNS:    DISPATCH_INVALID on failure, terminal number on success
**
** NOTE:
***********************************************************************************/
BOS_UINT32 dispGetFxoTerm();

/***********************************************************************************
** FUNCTION:  dispSetLineStatus
**
** PURPOSE:    Sets the line state
**
** PARAMETERS: lineNo, line State
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispSetLineStatus ( BOS_UINT32 lineNo, char * state );

/***********************************************************************************
** FUNCTION:  dispGetLineStatus
**
** PURPOSE:    Gets the line state
**
** PARAMETERS: lineNo, <out> State, <in> maxLen (size of state buffer)
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispGetLineStatus ( BOS_UINT32 lineNo, char * state, BOS_UINT32 maxLen );

/***********************************************************************************
** FUNCTION:  dispSetLineStatus
**
** PURPOSE:    Sets the call state on a given line
**
** PARAMETERS: lineNo, line State
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispSetCallStatus ( BOS_UINT32 lineNo, char * state );

/***********************************************************************************
** FUNCTION:  dispGetCallStatus
**
** PURPOSE:    Gets the call state on a given line
**
** PARAMETERS: lineNo, <out> State, <in> maxLen (size of state buffer)
**
** RETURNS:    BOS_STATUS_ERR on failure
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_STATUS dispGetCallStatus ( BOS_UINT32 lineNo, char * state, BOS_UINT32 maxLen );

/***********************************************************************************
** FUNCTION:  dispAllLinesIdle
**
** PURPOSE:    Checks if all lines are idle (i.e. no active calls)
**
** PARAMETERS: none
**
** RETURNS:    BOS_TRUE if all lines are idle, BOS_FALSE otherwise
**
** NOTE: This function must be called after dispatch layer initialization
***********************************************************************************/
BOS_BOOL dispAllLinesIdle( void );

/***********************************************************************************
** FUNCTION:   dispUpdateRtpStats
**
** PURPOSE:    Updates the RTP statistics for a given session.
**
** PARAMETERS: uLine       - The line for which to save the stats
**             epRtpStats* - RTP statistics queried from the endpoint
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispUpdateRtpStats( BOS_UINT32 uLine, EPZCNXSTATS* epRtpStats );

/***********************************************************************************
** FUNCTION:   dispClearRtpStats
**
** PURPOSE:    Clear RTP and call statistics for a given line.
**
** PARAMETERS: uLine     - (in)  The line on which to clear the stats (0-based)
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearRtpStats( BOS_UINT32 uLine );

/***********************************************************************************
** FUNCTION:   dispClearRtpStatsLineInst
**
** PURPOSE:    Clear RTP and call statistics for a given line instance.
**
** PARAMETERS: uLineInst  - (in)  The line on which to clear the stats (lineInst)
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearRtpStatsLineInst( BOS_UINT32 uLineInst );

/***********************************************************************************
** FUNCTION:   dispClearAllRtpStats
**
** PURPOSE:    Clear RTP and call statistics for all lines.
**
** PARAMETERS: None.
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispClearAllRtpStats( void );

/***********************************************************************************
** FUNCTION:   dispGetRtpStats
**
** PURPOSE:    Get the RTP statistics for a given line.
**
** PARAMETERS: uLine     - (in)  The line on which to retreive the stats
**             pRtpStats - (out) Pointer to an empty RTP stats output struct
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispGetRtpStats( BOS_UINT32 uLine, VOICE_CALL_STATS_BLK* pRtpStats );

/**********************************************************************************
** FUNCTION:   dispUpdateCdrStats
**
** PURPOSE:    Updates the CDR statistics for a given session.
**
** PARAMETERS: uLine       - The line for which to save the stats
**             cdrStats  - CDR statistics queried from the endpoint
**
** RETURNS:    BOS_STATUS_ERR on failure.
** NOTE:
***********************************************************************************/
BOS_STATUS dispUpdateCdrStats( BOS_UINT32 uLine, VOICE_CALL_STATS_BLK cdrStats );

#endif /* _VOICE_DISPATCH_H_ */
