/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:voice
* 
*    Copyright (c) 2000 Broadcom 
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
*    Filename: signalHandler.h
*
****************************************************************************
*    Description:
*
*     Public APIs for setting up the signal exception handler
*     and obtaining signal info once the signal is catched.
*
****************************************************************************/

#ifndef SIGNAL_HANDLER_H
#define SIGNAL_HANDLER_H

/* ---- Include Files ---------------------------------------------------- */

#include <signal.h>
#include <stdlib.h>
#include <stdio.h>

/* ---- Constants and Types ---------------------------------------------- */

typedef void (*SIGNAL_HANDLER)( int sig, siginfo_t* siginfo, void* notused );

/* ---- Function Prototypes ---------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   signalRegisterHandler
**
** PURPOSE:    Registers signal handler for the application 
**
** PARAMETERS: handler     (in)  Signal handler passed by the application.
**
** RETURNS:
**
** NOTE:
** 
** *****************************************************************************
*/
void signalRegisterHandler( SIGNAL_HANDLER handler );

/*
*****************************************************************************
** FUNCTION:   signalPrintInfo
**
** PURPOSE:    Get info about the signal that occurred.
**
** PARAMETERS: sig         (in)  Signal number
**             siginfo     (in)  Siginfo structure that was passed to the handler
**
** RETURNS:
**
** NOTE:       This function should only be called from the signal handler.
** 
** *****************************************************************************
*/
void signalPrintInfo( int sig, siginfo_t* siginfo );

#endif /* SIGNAL_HANDLER_H */

