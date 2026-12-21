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
*  The lock in this file prevents different tasks within VOICE to access MDM
*  at the same time. The CMS lock only works at the process level so this
*  intermediate VOICE lock layer needs to be created. When any task under
*  VOICE wants to access MDM, the VOICE lock must be acquired, and released
*  once the MDM access is finished.
*
****************************************************************************/

#include <pthread.h>
#include <cms.h>
#include <cms_core.h>
#include <voiceLog.h>

#include <cmslock.h>

static pthread_mutex_t cmsLock = PTHREAD_MUTEX_INITIALIZER;


/***************************************************************************
** Function Name: voiceCmsAcquireLockTraced
** Description  : This function should not be called directly, use the macro
**                voiceCmsAcquireLock() instead.
**                Acquires the VOICE CMS lock at the task level.
**
** Parameters   : callerFuncName (IN) caller function's name.
** Returns      : CMSRET_SUCCESS when successful.
****************************************************************************/
CmsRet voiceCmsAcquireLockTraced(const char* callerFuncName)
{
   CmsRet ret = CMSRET_SUCCESS;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   pthread_mutex_lock(&cmsLock);

   /* Not supposed to call this function, but the lock information should
    * correspond to the original function name and not this intermediate
    * function */
   if((ret = cmsLck_acquireLockTraced(callerFuncName)) != CMSRET_SUCCESS)
   {
      cmsLck_dumpInfo();
      voiceLogErr("%s: ret = %d Problem obtaining lock.", __FUNCTION__, ret);
   }
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

   return ret;
}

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
CmsRet voiceCmsAcquireLockWithTimeoutTraced(const char* callerFuncName, int timeOut)
{
   CmsRet ret = CMSRET_SUCCESS;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   pthread_mutex_lock(&cmsLock);

   /* Not supposed to call this function, but the lock information should
    * correspond to the original function name and not this intermediate
    * function */
   if((ret = cmsLck_acquireLockWithTimeoutTraced(callerFuncName,timeOut)) != CMSRET_SUCCESS)
   {
      cmsLck_dumpInfo();
      voiceLogErr("%s: ret = %d Problem obtaining lock.", __FUNCTION__, ret);
   }
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

   return ret;
}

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
CmsRet voiceCmsReleaseLockTraced(const char* callerFuncName)
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   /* Not supposed to call this function, but the lock information should
    * correspond to the original function name and not this intermediate
    * function */
   cmsLck_releaseLockTraced(callerFuncName);

   pthread_mutex_unlock(&cmsLock);
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

   return CMSRET_SUCCESS;
}
