/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:epon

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

/*!\file generic_bcm_epon_hal.c
 * \brief Implementation of the generic EPON HAL.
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
#include "bcm_generic_epon_hal.h"
#include "cms_mdm.h"  // for cmsMdm_registerThreadMsgHandle().

// We expect the EPON HAL to fully initialize in under 10 seconds.
#define EPON_HAL_INIT_TIMEOUT   10


void  *_bcmEponHalMsgHandle=NULL;  // BCM EPON HAL thread's msgHandle, it is the bus manager
SINT32 _bcmEponHalShmId=-1; // UNINITIALIZED_SHM_ID
SINT32 _bcmEponHalInitialized=0;
BcmEponHalConfig _bcmEponHalConfig;  // My copy of HalConfig, don't depend on caller's copy.
SINT32 _bcmEponappBooted=0; //eponapp finished booting

// EPON HAL pthread stuff.
void *bcm_epon_hal_thread_main(void *context);
static pthread_t bcmEponHalThreadId;

int bcm_epon_hal_init(BcmEponHalConfig *config)
{
   BcmRet ret;
   int tries = 0;
   int rc;

   if (_bcmEponHalInitialized)
      return RETURN_OK;

   // Since we are a multi-threaded process, add threadId to the logs.
   bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
   bcmuLog_notice("Entered:");

   // Make my private copy so don't have to depend on caller's copy.
   memcpy(&_bcmEponHalConfig, config, sizeof(BcmEponHalConfig));
   _bcmEponHalConfig.serverMsgHandle = NULL;

   // Create thread to handle async events and callbacks.
   // The HAL thread will also call compMd_initEponSouth.
   rc = pthread_create(&bcmEponHalThreadId, NULL, bcm_epon_hal_thread_main, NULL);
   if (rc != 0)
   {
      bcmuLog_error("pthread_create failed, errno=%d", errno);
      return RETURN_ERR;
   }

   // Create the upper layer (epon_md, json_hal_server_epon) msgHandle
   // and connect to the local component bcm_msgd.
   // Nobody is servicing this msgHandle yet, so any messages sent to it
   // will be just queued up until the main thread starts processing it.
   ret = compMd_connectToMsgBus(_bcmEponHalConfig.serverEid, EPON_MSG_BUS, FALSE,
                                &(_bcmEponHalConfig.serverMsgHandle));
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not init serverMsghandle, ret=%d", ret);
      return BCMRET_INTERNAL_ERROR;
   }

   // Make sure the HAL thread has initialized the MDM before registering
   // my msgHandle.
   while (_bcmEponHalInitialized == 0 && tries < EPON_HAL_INIT_TIMEOUT)
   {
      sleep(1);
      tries++;
   }

   if (_bcmEponHalInitialized == 0)
   {
      bcmuLog_error("Could not initialize HAL!");
      return BCMRET_INTERNAL_ERROR;
   }

   if (_bcmEponHalConfig.startApp != 0)
   {
      ret = compMd_launchEponapp(_bcmEponHalShmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_launchEponapp() failed, ret=%d", ret);
         return RETURN_ERR;
      }

      tries=0;
      while (_bcmEponappBooted == 0 && tries < EPON_HAL_INIT_TIMEOUT)
      {
         sleep(1);
         tries++;
      }

      if (_bcmEponappBooted == 0)
      {
         bcmuLog_error("Could not start eponapp!");
         return BCMRET_INTERNAL_ERROR;
      }
   }

   bcmuLog_notice("binding main thread %d (eid=%d) to msgHandle %p",
                  sysUtl_getThreadId(),
                  _bcmEponHalConfig.serverEid,
                  _bcmEponHalConfig.serverMsgHandle);
   cmsMdm_registerThreadMsgHandle(TRUE, _bcmEponHalConfig.serverMsgHandle);
   // pass serverMsgHandle back to caller so caller can use it.
   config->serverMsgHandle = _bcmEponHalConfig.serverMsgHandle;

   bcmuLog_debug("Exit OK: shmId=%d", _bcmEponHalShmId);

   return RETURN_OK;
}


int bcm_epon_hal_deinit(void)
{
   void *thread_ret = NULL;
   int rc;

   if (!_bcmEponHalInitialized)
   {
      bcmuLog_notice("HAL not initialized, nothing to deinit");
      return RETURN_OK;
   }

   bcmuLog_notice("Deinitializing EPON HAL...");

   /* Send terminate message to HAL thread */
   compMd_sendTerminateMsg(_bcmEponHalConfig.serverMsgHandle,
       EID_EPON_HAL_THREAD, 3000);

   _bcmEponHalInitialized = 0;

   // Wait for the HAL thread to exit
   bcmuLog_debug("Waiting for HAL thread to exit...");
   rc = pthread_join(bcmEponHalThreadId, &thread_ret);
   if (rc != 0)
   {
      bcmuLog_error("pthread_join failed, errno=%d", errno);
      return RETURN_ERR;
   }
   bcmuLog_notice("HAL thread exited successfully");

   // Cleanup the server msgHandle
   if (_bcmEponHalConfig.serverMsgHandle != NULL)
   {
      bcmuLog_debug("Cleaning up server msgHandle");
      cmsMsg_cleanup(&(_bcmEponHalConfig.serverMsgHandle));
      _bcmEponHalConfig.serverMsgHandle = NULL;
   }
   if (_bcmEponHalMsgHandle != NULL)
   {
      bcmuLog_debug("Cleaning up hal msgHandle");
      cmsMsg_cleanup(&_bcmEponHalMsgHandle);
      _bcmEponHalMsgHandle = NULL;
   }

   // Reset global state
   _bcmEponHalShmId = -1;
   _bcmEponappBooted = 0;
   memset(&_bcmEponHalConfig, 0, sizeof(_bcmEponHalConfig));

   bcmuLog_notice("EPON HAL deinitialized successfully");

   return RETURN_OK;
}

