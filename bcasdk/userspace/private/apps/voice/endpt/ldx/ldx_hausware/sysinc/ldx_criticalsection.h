/****************************************************************************
*
*     <:copyright-BRCM:2001:proprietary:voice
*     
*        Copyright (c) 2001 Broadcom 
*        All Rights Reserved
*     
*      This program is the proprietary software of Broadcom and/or its
*      licensors, and may only be used, duplicated, modified or distributed pursuant
*      to the terms and conditions of a separate, written license agreement executed
*      between you and Broadcom (an "Authorized License").  Except as set forth in
*      an Authorized License, Broadcom grants no license (express or implied), right
*      to use, or waiver of any kind with respect to the Software, and Broadcom
*      expressly reserves all rights in and to the Software and all intellectual
*      property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*      NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*      BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*     
*      Except as expressly set forth in the Authorized License,
*     
*      1. This program, including its structure, sequence and organization,
*         constitutes the valuable trade secrets of Broadcom, and you shall use
*         all reasonable efforts to protect the confidentiality thereof, and to
*         use this information only in connection with your use of Broadcom
*         integrated circuit products.
*     
*      2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*         AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*         WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*         RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*         ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*         FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*         COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*         TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*         PERFORMANCE OF THE SOFTWARE.
*     
*      3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*         ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*         INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*         WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*         IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*         OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*         SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*         SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*         LIMITED REMEDY.
*     :>
****************************************************************************/
#ifndef LDX_CRITICALSECTION_H
#define LDX_CRITICALSECTION_H


#include <xcfg_criticalsection.h>
#include <lhapi.h>

/*
** Using the direct function call will produce a smaller code size.
** Calling the Lock and Unlock indirectly through the function pointers
** allows us to jump directly to the os function (e.g., intLock).  A two
** step call to intLock (i.e., lhapiBiosLock->intLock) would likely result
** in an extra cache miss.  Since these functions are called frequently
** we want to avoid cache missed.
*/
#if XCFG_CRITICALSECTION_USE_DIRECT_FUNCTION

/* Protect the globals in the Kernel layer
 */
#define ldxProtectKnlStart(context)      ((context)=lhapiBiosLock())
#define ldxProtectKnlEnd(context)        lhapiBiosUnlock((context))

/* Protect the globals in the Kernel layer. These are only used for non-distributed 
 * LDX configurations running on SMP systems. Defines are empty stubs since we never
 * use direct function calls in non-dist/SMP configurations.
 */
#define ldxProtectKnlStartSMP(context)   (void)(context)
#define ldxProtectKnlEndSMP(context)

/* Protect the globals in the HalShim layer
 */
#define ldxProtectHalShimStart(context)  ((context)=lhapiBiosLock())
#define ldxProtectHalShimEnd(context)    lhapiBiosUnlock((context))

/* Protect everything else.  Ideally, we should be able to classify every
 * protection, but until then we will use this macro.
 */
#define ldxProtectGenericStart(context)   ((context)=lhapiBiosLock())
#define ldxProtectGenericEnd(context)     lhapiBiosUnlock((context))

#else  /* XCFG_CRITICALSECTION_USE_DIRECT_FUNCTION */

#define ldxProtectKnlStart(context)      ((context)=LHAPI_gpFncLock())
#define ldxProtectKnlEnd(context)        LHAPI_gpFncUnlock((context))

/* Protect the globals in the Kernel layer. These are only used for non-distributed 
 * LDX configurations running on SMP systems.
 */ 
#define ldxProtectKnlStartSMP(context)     ((context)=LHAPI_gpFncLockSMP())
#define ldxProtectKnlEndSMP(context)       LHAPI_gpFncUnlockSMP((context))


#define ldxProtectHalShimStart(context)  ((context)=LHAPI_gpFncLock())
#define ldxProtectHalShimEnd(context)    LHAPI_gpFncUnlock((context))

#define ldxProtectGenericStart(context)          ((context)=LHAPI_gpFncLock())
#define ldxProtectGenericEnd(context)          LHAPI_gpFncUnlock((context))

#endif /* XCFG_CRITICALSECTION_USE_DIRECT_FUNCTION */

#endif /* LDX_CRITICALSECTION_H */

