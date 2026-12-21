/***************************************************************************
*
* <:copyright-BRCM:2012:proprietary:voice
* 
*    Copyright (c) 2012 Broadcom 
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
*  The lock in this file prevents different tasks within VOICE to access MDM
*  at the same time. The CMS lock only works at the process level so this
*  intermediate VOICE lock layer needs to be created. When any task under
*  VOICE wants to access MDM, the VOICE lock must be acquired, and released
*  once the MDM access is finished.
****************************************************************************/

#ifndef _VOICE_CMSLOCK_H_
#define _VOICE_CMSLOCK_H_

#include <cms.h>

/*======================================= Public Macros =======================================*/

#define voiceCmsAcquireLock()              voiceCmsAcquireLockTraced(__FUNCTION__)
#define voiceCmsAcquireLockWithTimeout(x)  voiceCmsAcquireLockWithTimeoutTraced(__FUNCTION__, x)
#define voiceCmsReleaseLock()              voiceCmsReleaseLockTraced(__FUNCTION__)



/*================================= Public Function Prototypes ================================*/

/***************************************************************************
** Function Name: voiceCmsAcquireLockTraced
** Description  : This function should not be called directly, use the macro
**                voiceCmsAcquireLock() instead.
**                Acquires the VOICE CMS lock at the task level.
**
** Parameters   : callerFuncName (IN) caller function's name.
** Returns      : CMSRET_SUCCESS when successful.
****************************************************************************/
CmsRet voiceCmsAcquireLockTraced(const char* callerFuncName);

/***************************************************************************
** Function Name: voiceCmsAcquireLockWithTimeoutTraced
** Description  : This function should not be called directly, use the macro
**                voiceCmsAcquireLockWithTimeout(int timeOut) instead.
**                Acquires the VOICE CMS lock at the task level. If another
**                VOICE task or process is holding the CMS lock/mutex, wait
**                specified number of milliseconds for each until timeout.
**                If lock/mutex could not be obtained within the specified
**                time, CMSRET_TIMED_OUT is returned.
**
** Parameters   : callerFuncName (IN) caller function's name.
**                timeOut (IN) timeOut limit.
** Returns      : CMSRET_SUCCESS when successful.
****************************************************************************/
CmsRet voiceCmsAcquireLockWithTimeoutTraced(const char* callerFuncName, int timeOut);

/***************************************************************************
** Function Name: voiceCmsReleaseLockTraced
** Description  : This function should not be called directly, use the macro
**                voiceCmsReleaseLock() instead.
**                Releases the VOICE CMS lock.
**                This function should only be called once for every aqcuired
**                lock.
**
** Parameters   : callerFuncName (IN) caller function's name.
** Returns      : CMSRET_SUCCESS when successful.
****************************************************************************/
CmsRet voiceCmsReleaseLockTraced(const char* callerFuncName);


#endif /* _VOICE_CMSLOCK_H_ */
