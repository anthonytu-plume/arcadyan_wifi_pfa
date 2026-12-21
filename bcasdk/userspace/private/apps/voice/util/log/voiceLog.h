/***************************************************************************
*
* <:copyright-BRCM:2006:proprietary:voice
* 
*    Copyright (c) 2006 Broadcom 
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
*
*    Filename: voiceLog.h
*    Creation Date: 19 July 2006 (v0.00)
*    VSS Info:
*        $Revision: 23 $
*        $Date: 7/19/06 4:54p $
*
****************************************************************************
*    Description:
*
*     This header file contains the needed macros and function prototypes
*     for logging on the terminal. It is intented for the generic use for
*     tasks in the user space or in the VOICE process.
*     For module specific logging, refer to the module specific header file
*     and implementation if there is one.
*
****************************************************************************/

#ifndef VOICE_LOG_H
#define VOICE_LOG_H

#include <stdarg.h>

#ifndef LOG
#define LOG(fmt)              voiceLogStr fmt
#endif
#ifndef LOGDEBUG
#define LOGDEBUG(fmt)         voiceLogDebug fmt
#endif
#ifndef LOGINFO
#define LOGINFO(fmt)          voiceLogInfo fmt
#endif
#ifndef LOGERROR
#define LOGERROR(fmt)         voiceLogErr fmt
#endif

#define VOICE_LOG(fmt)        voiceLogStr fmt
#define VOICE_LOGEMERG(fmt)   voiceLogEmerg fmt
#define VOICE_LOGCRIT(fmt)    voiceLogCrit fmt
#define VOICE_LOGERROR(fmt)   voiceLogErr fmt
#define VOICE_LOGWARN(fmt)    voiceLogWarning fmt
#define VOICE_LOGNOTICE(fmt)  voiceLogNotice fmt
#define VOICE_LOGINFO(fmt)    voiceLogInfo fmt
#define VOICE_LOGDEBUG(fmt)   voiceLogDebug fmt

/* The log levels are inline with linux kernel system log levels. We will
 * use less log level in user space logging. Each module can decide how to
 * map its log levels to this one so that it can differenciate with other
 * modules. When a desired log level is configured, a logging with higher
 * priorities (smaller number) will be displayed, except for
 * "Always" level which is always displayed. */
typedef enum
{
   VOICE_LOGLEVEL_EMERG   =  0,
   VOICE_LOGLEVEL_ALERT   =  1,
   VOICE_LOGLEVEL_CRIT    =  2,
   VOICE_LOGLEVEL_ERROR   =  3,
   VOICE_LOGLEVEL_WARNING =  4,
   VOICE_LOGLEVEL_NOTICE  =  5,
   VOICE_LOGLEVEL_INFO    =  6,
   VOICE_LOGLEVEL_DEBUG   =  7,
   VOICE_LOGLEVEL_ALWAYS  =  8
} VOICE_LOGLEVEL;

/* Expand this module list for any module that needs
 * individual log implementation
 */
typedef enum
{
   /* All modules will always check against the general logging level. This
    * allows specific modules to be turned off/on later, but by default the
    * general logging level controls all module logging */
   VOICE_MODULE_GENERAL,
   VOICE_MODULE_DSPHAL,
   VOICE_MODULE_SLICSLAC,
   VOICE_MODULE_CMGR,
   VOICE_MODULE_DISP,
   VOICE_MODULE_SIPCCTK,
   VOICE_MODULE_CMINTF,
   VOICE_MODULE_BOS,
   VOICE_MODULE_EPT,
   VOICE_MODULE_CMS,
   VOICE_MODULE_PROV,
   VOICE_MODULE_LHAPI,
   VOICE_MODULE_ISTW,
   VOICE_MODULE_RTP,
   VOICE_MODULE_SRTP,  
   /* Add new modules before this line. VOICE_MODULE_MAX which will be used for
    * defining module array size.  */
   VOICE_MODULE_MAX
} VOICE_MODULE;

/***********************************
** Error logging                   *
***********************************/
#define voiceLogEmerg(fmt, ...)   voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_EMERG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogCrit(fmt, ...)    voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_CRIT,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogAlert(fmt, ...)   voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_ALERT,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogErr(fmt, ...)     voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogWarning(fmt, ...) voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_WARNING, __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogNotice(fmt, ...)  voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_NOTICE,  __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogInfo(fmt, ...)    voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogDebug(fmt, ...)   voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define voiceLogStr(fmt, ...)     voiceLog(VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_ALWAYS,  __FUNCTION__, fmt, ##__VA_ARGS__)

VOICE_LOGLEVEL voiceGetLogLevel( VOICE_MODULE module );
void voiceSetLogLevel( VOICE_MODULE module, VOICE_LOGLEVEL level );

void voiceVLog( VOICE_MODULE module, VOICE_LOGLEVEL level, const char* func, const char* format, va_list varArgList );
void voiceLog( VOICE_MODULE module, VOICE_LOGLEVEL level, const char* func, const char* format, ... );

void updateVoiceLogLevel( void );

#endif /* VOICE_LOG_H */

