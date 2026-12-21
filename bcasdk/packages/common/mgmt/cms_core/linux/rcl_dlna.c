/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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

#ifdef DMP_X_BROADCOM_COM_DLNA_1

#include "cms_util.h"
#include "rcl.h"
#include "rut_util.h"

#define DMS_CONFIG_FILENAME  "/var/minidlna.conf"


CmsRet rcl_dlnaObject( _DlnaObject *newObj __attribute__((unused)),
                const _DlnaObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   return CMSRET_SUCCESS;
}

CmsRet rcl_dmsCfgObject( _DmsCfgObject *newObj,
                const _DmsCfgObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   DmsCfgObject *dmsObj = NULL;
   CmsRet ret;

   if ((ret = rut_validateObjects(newObj, currObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("rut_validateObjects returns error. ret=%d", ret);
      return ret;
   }

   if (newObj != NULL && currObj == NULL)
   {
      /* for single instance object, this is the startup condition */
      if (!newObj->enable)
      {
         /* digital media server is not enabled. do nothing. */
         return CMSRET_SUCCESS;
      }

      dmsObj = newObj;
   }
   else if (newObj != NULL && currObj != NULL)
   {
      /* edit curr instance */
      if (newObj->enable == currObj->enable &&
          (cmsUtl_strcmp(newObj->mediaPath, currObj->mediaPath) == 0) && (newObj->brKey == currObj->brKey))
      {
         cmsLog_debug("no changes in parameters");
         return CMSRET_SUCCESS;
      }

      if (!newObj->enable && currObj->enable)
      {
         /* digital media server is disabled. stop dms. */
         {
            StopAppMsgBody stopAppMsg;
            memset(&stopAppMsg, 0, sizeof(stopAppMsg));
            stopAppMsg.eid = EID_DMSD;
            rut_sendMsgToSmd(CMS_MSG_STOP_APP, 0, &stopAppMsg, sizeof(stopAppMsg));
         }
         return CMSRET_SUCCESS;
      }

      dmsObj = newObj;
   }
   else
   {
      /* unknown case */
      return CMSRET_SUCCESS;
   }

   if (dmsObj->enable && !IS_EMPTY_STRING(dmsObj->mediaPath))
   {
      UINT32 pid;
      FILE* fs;
      char cmdStr[BUFLEN_256];
      if ((fs = fopen(DMS_CONFIG_FILENAME, "w")) == NULL)
      {  
          cmsLog_error("Failed to open %s", DMS_CONFIG_FILENAME);
      }
      else
      {
/* minidlna.conf
* network_interface is the interface which MiniDLNA binds to
* media_dir is the content directory for media files
*/
          snprintf(cmdStr, sizeof(cmdStr), "port=%d\n", dmsObj->servicePort ? dmsObj->servicePort : 8200);
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "network_interface=br%d\n", dmsObj->brKey);
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "media_dir=%s\n", dmsObj->mediaPath);
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "friendly_name=Broadcom Digital Media Server\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "db_dir=/var/cache/minidlna\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "log_dir=/var/log\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "inotify=yes\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "enable_tivo=no\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "strict_dlna=no\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "notify_interval=1800\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "serial=12345678\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "model_number=1\n");
          fputs(cmdStr, fs);
          snprintf(cmdStr, sizeof(cmdStr), "album_art_names=Cover.jpg/cover.jpg/AlbumArtSmall.jpg/albumartsmall.jpg/AlbumArt.jpg/albumart.jpg/Album.jpg/album.jpg/Folder.jpg/folder.jpg/Thumb.jpg/thumb.jpg\n");
          fputs(cmdStr, fs);
          fclose(fs);
      }

      RestartAppMsgBody restartAppMsg;
      memset(&restartAppMsg, 0, sizeof(restartAppMsg));
      restartAppMsg.eid = EID_DMSD;
      snprintf(restartAppMsg.cmdline, sizeof(restartAppMsg.cmdline), "-f %s", DMS_CONFIG_FILENAME);
      pid = rut_sendMsgToSmd(CMS_MSG_RESTART_APP, 0, &restartAppMsg, sizeof(restartAppMsg));
      if (pid == CMS_INVALID_PID)
      {
         cmsLog_error("failed to start or restart dms");
         return CMSRET_INTERNAL_ERROR;
      }
      else
      {
         cmsLog_debug("restarting dms, pid=%d", pid);
      }
   }

   return CMSRET_SUCCESS;

}  /* End of rcl_dmsCfgObject() */

#endif  /* DMP_X_BROADCOM_COM_DLNA_1 */
