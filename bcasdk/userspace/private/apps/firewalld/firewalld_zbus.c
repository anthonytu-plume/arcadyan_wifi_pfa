/***********************************************************************
 *
 *  Copyright (c) 2022  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard 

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


#include "cms_core.h"
#include "cms_util.h"
#include "firewalld.h"
#include "bcm_zbus_intf.h"
#include "bcm_comp_md.h"
#include "firewalld_zbus.h"


static BcmRet init_zbus(int msgFd, void *user_data)
{
   ZbusMethodContext *methodCtx=NULL;
   ZbusConfig busConfig;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = user_data;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s",
            FIREWALLD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s",
            FIREWALLD_FIREWALL_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s",
            FIREWALLD_FIREWALL_INTERFACE);
   
   // firewalld does not use the standard set of inbound methods.
   // add custom inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);

   bus_addCustomMethod(methodCtx);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

int firewalld_mainLoop(int msgFd, void *user_data)
{
   BcmRet ret = BCMRET_SUCCESS;
   int rv = 0;

   ret = init_zbus(msgFd, user_data);

   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("init_zbus failed");
      return BCMRET_INTERNAL_ERROR;
   }

   bus_addCustomHandler();

   rv = zbusIntf_mainLoop();

   bus_cleanupCustomHandler();

   return rv;
}
