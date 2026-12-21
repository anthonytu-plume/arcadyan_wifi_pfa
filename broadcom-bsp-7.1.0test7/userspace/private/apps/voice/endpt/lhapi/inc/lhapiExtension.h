/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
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
*    Filename: lhapiExtension.h
*
****************************************************************************
*    Description:
*
*     This provides an "extension" of the "low-level" HAPI interface,
*     provided by lhapi.h.
*
****************************************************************************/

#ifndef LHAPI_EXTENSION_H
#define LHAPI_EXTENSION_H

/* ---- Include Files ---------------------------------------------------- */

#include <lhapi.h>
#include <env.h> 


/* ---- Constants and Types ---------------------------------------------- */
/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   lhapiInit
**
** PURPOSE:    Initialize the low-level HAPI module.
**
** PARAMETERS: isHauswareDistributed (in) Boolean indicating whether hausware
**                                        runs a distributed configuration
**                                        across host and DSP. Or whether it
**                                        only runs on the host processor.
**
** RETURNS:    Nothing.
**
** NOTE:
*****************************************************************************
*/
void lhapiInit( BOOL isHauswareDistributed );


/*
*****************************************************************************
** FUNCTION:   lhapiDeinit
**
** PURPOSE:    De-init the low-level module.
**
** PARAMETERS: None.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void lhapiDeinit( void );

/*
*****************************************************************************
** FUNCTION:   lhapiKNL_RunReadyThreads.
**
** PURPOSE:    Dispatches hausware threads by calling KNL_RunReadyThreads().
**             Note that we must save and restore the state of some 
**             important registers prior to and after calling KNL_RunReadyThreads(),
**             respectively.
**
** PARAMETERS: None
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void lhapiKNL_RunReadyThreads( void );

/*
*****************************************************************************
** FUNCTION:   lhapi_ProcessEntrySync
**
** PURPOSE:    A wrapper for void lhapProcessEntrySync(void)
**
** PARAMETERS: arg is ignored.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void lhapi_ProcessEntrySync(unsigned long arg);

#endif  /* LHAPI_EXTENSION_H  */
