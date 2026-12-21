/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard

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

#include <stdio.h>
#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "epon_md_private.h"
#include "bcm_generic_epon_hal.h"


/*!\file epon_zbus.c
 * \brief epon specific Z-Bus methods.
 *
 */

#define APP_START "START"
#define APP_STOP  "STOP"

extern BcmEponHalConfig halConfig;

static BcmRet terminateEponApp(void)
{
    BcmRet ret = BCMRET_SUCCESS;
    CmsMsgHeader msg = EMPTY_MSG_HEADER;

    msg.src = EID_EPON_MD;
    msg.dst = EID_EPON_APP;
    msg.flags_request = 1;
    msg.type = CMS_MSG_TERMINATE;

    cmsMsg_sendAndGetReply(halConfig.serverMsgHandle, &msg);

    return ret;
}

//
// arg:
// "START" -- start EPON application
// "STOP"  --     terminate EPON application
//
#define OP_STATE_FORMAT "%15s %15s %15s"
BcmRet zbus_in_wanConf(const char *cmd, const char *arg)
{
   BcmRet ret = BCMRET_SUCCESS;
   char state[16];
   char wanType[16];
   char wanRate[16];    


   if (cmd == NULL || arg == NULL)
   {
      bcmuLog_error("NULL cmd or arg");
      return BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Entered: cmd=%s arg=%s", cmd, arg);

   sscanf(arg, OP_STATE_FORMAT, state, wanType, wanRate);

   bcmuLog_notice("Received (%s) WAN state %s WAN type %s WAN rate %s", 
      arg, state, wanType, wanRate);

   if (!strncmp(state, APP_START, sizeof(APP_START)))
   {
      ret = compMd_launchEponapp(shmId);
   }
   else if (!strncmp(arg, APP_STOP, sizeof(APP_STOP)))
   {
      ret = terminateEponApp();
   }      

   return ret;
}



