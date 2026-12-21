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
*    Filename: lhapiSupport.c
*
****************************************************************************
*    Description:
*
*     Implements the "Low-level HAPI" API that is required to provide
*     common application supports (such as semas, error logging) to LDX
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <stdio.h>
#include <pthread.h>

#include <str.h>
#include <env.h>
#include <vrgLog.h>

#include <lhapi.h>
#include <lhapiExtension.h>
#include "lhapiPrivate.h"

/* ---- Public Variables ------------------------------------------------- */
pthread_mutex_t      lhapi_lock;
/* Hausware locking function pointers */
LHAPI_FNCP_LOCK      LHAPI_gpFncLock;
LHAPI_FNCP_UNLOCK    LHAPI_gpFncUnlock;
LHAPI_FNCP_LOCK      LHAPI_gpFncLockSMP;
LHAPI_FNCP_UNLOCK    LHAPI_gpFncUnlockSMP;

/* ---- Private Function Prototypes -------------------------------------- */
static HSZBIOSSTATE CritSectEnter( void );
static void         CritSectLeave( HSZBIOSSTATE state );

/* ---- Functions -------------------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   lhapiCritSecInit
**
** PURPOSE:    Init lhapi critical section primitive.
**
** PARAMETERS: None.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void lhapiCritSecInit( void )
{
   pthread_mutexattr_t attrib;

   /* Create the BOS critical section primitive. */
   pthread_mutexattr_init(&attrib);
   pthread_mutexattr_settype(&attrib, PTHREAD_MUTEX_RECURSIVE);
   pthread_mutex_init(&lhapi_lock, &attrib);

   /* Map the lhapi lock functions. */
   LHAPI_gpFncLock      = (LHAPI_FNCP_LOCK)   CritSectEnter;
   LHAPI_gpFncUnlock    = (LHAPI_FNCP_UNLOCK) CritSectLeave;
   LHAPI_gpFncLockSMP   = (LHAPI_FNCP_LOCK)   CritSectEnter;
   LHAPI_gpFncUnlockSMP = (LHAPI_FNCP_UNLOCK) CritSectLeave;
}


/*
*****************************************************************************
** FUNCTION:   lhapiCritSecDeinit
**
** PURPOSE:    De-initialize lhapi critical section primitive.
**
** PARAMETERS: None.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void lhapiCritSecDeinit( void )
{
   pthread_mutex_destroy(&lhapi_lock);
}


/*
*****************************************************************************
** FUNCTION:   CritSectEnter
**
** PURPOSE:    Enter critical section
**
** PARAMETERS: none
**
** RETURNS:    HSZBIOSTATE (not used - returned for consistency)
**
*****************************************************************************
*/
static HSZBIOSSTATE CritSectEnter( void )
{
   pthread_mutex_lock(&lhapi_lock);
   return 0;
}


/*
*****************************************************************************
** FUNCTION:   CritSectLeave
**
** PURPOSE:    Enter critical section
**
** PARAMETERS: state - BIOS state
**
** RETURNS:    none
**
*****************************************************************************
*/
static void CritSectLeave( HSZBIOSSTATE state )
{
   (void)state;
   pthread_mutex_unlock(&lhapi_lock);
}

/*
*****************************************************************************
** FUNCTION:   lhapiErrorPrint
**
** PURPOSE:    Print error
**
** PARAMETERS: string to print
**
** RETURNS:    0 on success
**
*****************************************************************************
*/
void lhapiErrorPrint(const char *format, ...)
{
   va_list argList;
   va_start( argList, format );
   voiceVLog(VOICE_MODULE_LHAPI, VOICE_LOGLEVEL_CRIT, NULL, format, argList);
   va_end( argList );
}

/*
*****************************************************************************
** FUNCTION:   lhapiKnlOverrunCondition
**
** PURPOSE:    Determines if thread-processor load balancing is required, and
**             if so notifies the primary thread processor.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
*****************************************************************************
*/
void lhapiKnlOverrunCondition( unsigned int isOverrun )
{
   /* Nothing to do on the host processor */
}


void lhapiIcpCalibrate(void)
{
   /* not supported */
}
