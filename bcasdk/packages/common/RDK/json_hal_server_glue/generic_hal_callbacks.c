/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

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

/*!\file generic_hal_callbacks.c
 * \brief Callback functions called by the BCM Generic HAL thread.
 *        These functions are executed in the context of the BCM Generic HAL
 *        thread (dsl, voice, gpon).  The input is some async event from
 *        the lower level stack, and it will call back up through the json hal
 *        hal.  Currently, the only use for this callback is the
 *        parameter change notifications.
 *        These calls can be labeled as "northbound" or "outbound" calls.
 */
 
#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "json_hal_server.h"  // for json_hal_server_publish_event

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_msg_pubsub.h"
#include "cms_mem.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_hal_defs.h"


static void clearNotificationOnFullpath(char *fullpath)
{
   BcmGenericParamAttr paramAttr;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   bcmuLog_notice("clearing notif on %s", fullpath);

   memset(&paramAttr, 0, sizeof(paramAttr));
   paramAttr.fullpath = fullpath;
   paramAttr.setNotif = 1;
   paramAttr.notif = GENATTR_CLEAR_NOTIFICATION;
   ret = bcm_generic_setParameterAttributes(&paramAttr, 1, 0);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not clear notification on %s, ret=%d",
                   fullpath, ret);
   }

   return;
}

// This function is called from the BCM Generic HAL thread's message processing
// function, e.g. dsl_hal_processSpecificMsg.
int json_hal_server_glue_publishKeyValueCb(int pub,
                                           const char *key, const char *value)
{
   UINT32 keyLen = 0;
   UINT32 totalLen = 0;
   UINT32 i = 0;
   char *changedParams = NULL;
   char *begin, *end;
   BcmRet ret;
   int rc = RETURN_ERR;

   if (key == NULL)
   {
      bcmuLog_error("key is NULL!");
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: key=%s value=%s pub=%d", key, value, pub);

   if (pub == 0)
   {
      // ignore all unpublish events
      return RETURN_OK;
   }

   // The only key we care about is the TR69 active notification key
   keyLen = strlen(PUBSUB_KEY_MDM_NOTIFICATION_PREFIX);
   if (strncmp(key, PUBSUB_KEY_MDM_NOTIFICATION_PREFIX, keyLen))
   {
      // JSON HAL client does not care about any other key.
      bcmuLog_notice("Ignoring published key/value %s=%s", key, value);
      return RETURN_OK;
   }

   // A workaround that allows any changes that happen close together to be
   // collected by the first call BCM_DATABASEOP_GET_CHANGED_PARAMS_LOCAL.
   usleep(100 * 1000);

   // we are notified that some parameter changed.  Get list of changed params
   // from MDM.
   ret = bcm_generic_databaseOp(BCM_DATABASEOP_GET_CHANGED_PARAMS_LOCAL, NULL,
                                &changedParams);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("BCM_DATABASEOP_GET_CHANGED_PARAMS_LOCAL failed, ret=%d", ret);
      return RETURN_ERR;
   }

   if (changedParams == NULL)
   {
      bcmuLog_notice("Got nothing changed, no additional processing required");
      return RETURN_OK;
   }

   bcmuLog_notice("got changedParams=%s", changedParams);
   totalLen = (UINT32) strlen(changedParams);

   if (strncmp(changedParams, BCM_DATABASEOP_DELIM_BEGIN, BCM_DATABASEOP_DELIM_BEGIN_LEN))
   {
      bcmuLog_error("Bad format for changedParams ==>%s<==", changedParams);
      totalLen = 0;  // set to 0 so we skip the rest of the func.
   }

   begin = strstr(changedParams, BCM_DATABASEOP_DELIM_BEGIN);
   end = strstr(changedParams, BCM_DATABASEOP_DELIM_END);

   // Format of changedParams is:
   // <_DELIM_>fullpath,type,value</_DELIM_><_DELIM_>fullpath,type,value</_DELIM_>
   // Parse string and call json_hal_server_publish_event() for each
   // fullpath,type,value tuple
   while ((totalLen != 0) && (begin != NULL) && (end != NULL))
   {
      char *tuple = NULL;
      char *fullpath = NULL;
      char *value = NULL;

      // advance begin ptr past the begining <_DELIM_> marker
      begin += BCM_DATABASEOP_DELIM_BEGIN_LEN;

      // Tuple will point to the entire string.  fullpath is at the beginning.
      tuple = begin;
      fullpath = begin;

      // find and null out the first comma
      i = 0;
      while (tuple[i] != ',' && tuple[i] != '\0')
         i++;

      if (tuple[i] == '\0')
      {
         bcmuLog_error("bad string format1 at %d: %s", i, tuple);
         goto pubout;
      }
      tuple[i] = '\0';
      i++;

      // skip past the second comma (second field is type, which we ignore)
      while (tuple[i] != ',' && tuple[i] != '\0')
         i++;

      if (tuple[i] == '\0')
      {
         bcmuLog_error("bad string format2 at %d: %s", i, tuple);
         goto pubout;
      }
      i++;

      // Third and final field is value.
      value = &(tuple[i]);
      // Null terminate at the end marker, this allows value to contain comma
      *end = '\0';

      bcmuLog_notice("Clearing (acknowledging) notification on %s", fullpath);
      clearNotificationOnFullpath(fullpath);

      bcmuLog_notice("Publishing event to JSON HAL (%s=%s)", fullpath, value);
      rc = json_hal_server_publish_event(fullpath, value);
      if (rc != RETURN_OK)
      {
         bcmuLog_error("json_hal_server_publish_event of %s=%s failed, rc=%d",
                       "string", "value", rc);
      }

      // advance to the next tuple
      begin = end+BCM_DATABASEOP_DELIM_END_LEN;
      end = strstr(begin, BCM_DATABASEOP_DELIM_END);
   }

pubout:
   CMSMEM_FREE_BUF_AND_NULL_PTR(changedParams);
   return rc;
}


