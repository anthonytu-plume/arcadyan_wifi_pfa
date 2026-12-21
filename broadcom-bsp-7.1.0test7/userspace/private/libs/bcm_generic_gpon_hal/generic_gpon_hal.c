/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:gpon

   Copyright (c) 2020 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

/*!\file generic_bcm_gpon_hal.c
 * \brief Implementation of the generic GPON HAL.
 */

#include <stddef.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>

#include "sysutil.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_mem.h"
#include "bcm_comp_md.h"
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_gpon_hal.h"
#include "cms_mdm.h"  // for cmsMdm_registerThreadMsgHandle().

// We expect the GPON HAL to fully initialize in under 10 seconds.
#define GPON_HAL_INIT_TIMEOUT   10


void  *_bcmGponHalMsgHandle=NULL;  // BCM GPON HAL thread's msgHandle, it is the bus manager
SINT32 _bcmGponHalShmId=-1; // UNINITIALIZED_SHM_ID
SINT32 _bcmGponHalInitialized=0;
BcmGponHalConfig _bcmGponHalConfig;  // My copy of HalConfig, don't depend on caller's copy.


// GPON HAL pthread stuff.
void *bcm_gpon_hal_thread_main(void *context);
static pthread_t bcmGponHalThreadId;



int bcm_gpon_hal_init(BcmGponHalConfig *config)
{
   BcmRet ret;
   int tries = 0;
   int rc;

   if (_bcmGponHalInitialized)
      return RETURN_OK;

   // Since we are a multi-threaded process, add threadId to the logs.
   bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
   bcmuLog_notice("Entered:");

   // Make my private copy so don't have to depend on caller's copy.
   memcpy(&_bcmGponHalConfig, config, sizeof(BcmGponHalConfig));
   _bcmGponHalConfig.serverMsgHandle = NULL;

   // Create thread to handle async events and callbacks.
   // The HAL thread will also call compMd_initGponSouth.
   rc = pthread_create(&bcmGponHalThreadId, NULL, bcm_gpon_hal_thread_main, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      return RETURN_ERR;
   }

   // Create the upper layer (gpon_md, json_hal_server_gpon) msgHandle
   // and connect to the local component bcm_msgd.
   // Nobody is servicing this msgHandle yet, so any messages sent to it
   // will be just queued up until the main thread starts processing it.
   ret = compMd_connectToMsgBus(_bcmGponHalConfig.serverEid, GPON_MSG_BUS, FALSE,
                                &(_bcmGponHalConfig.serverMsgHandle));
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not init serverMsghandle, ret=%d", ret);
      return BCMRET_INTERNAL_ERROR;
   }

   // Make sure the HAL thread has initialized the MDM before registering
   // my msgHandle.
   while (_bcmGponHalInitialized == 0 && tries < GPON_HAL_INIT_TIMEOUT)
   {
      sleep(1);
      tries++;
   }

   if (_bcmGponHalInitialized == 0)
   {
      bcmuLog_error("Could not initialize HAL!");
      return BCMRET_INTERNAL_ERROR;
   }

   if (_bcmGponHalConfig.startApp != 0)
   {
      ret = compMd_launchOmcid(_bcmGponHalShmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_launchOmcid() failed, ret=%d", ret);
         return RETURN_ERR;
      }
   }

   bcmuLog_notice("binding main thread %d (eid=%d) to msgHandle %p",
                  sysUtl_getThreadId(),
                  _bcmGponHalConfig.serverEid,
                  _bcmGponHalConfig.serverMsgHandle);
   cmsMdm_registerThreadMsgHandle(TRUE, _bcmGponHalConfig.serverMsgHandle);
   // pass serverMsgHandle back to caller so caller can use it.
   config->serverMsgHandle = _bcmGponHalConfig.serverMsgHandle;

   bcmuLog_debug("Exit OK: shmId=%d", _bcmGponHalShmId);

   return RETURN_OK;
}

