/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Ltd
 *  All Rights Reserved
 *
<:label-BRCM:2018:DUAL/GPL:standard

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
 *
 ************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "bcm_fsutils.h"
#include "bcm_ulog.h"
#include "sysutil_fs.h"

#include "cms_params.h"  // for SMD_SHUTDOWN_IN_PROGRESS


BcmRet bcmUtl_getBaseDir(char *pathBuf, UINT32 pathBufLen)
{
   UINT32 rc;

   // Normal system build.
   rc = snprintf(pathBuf, pathBufLen, "/");

   if (rc >= pathBufLen)
   {
      bcmuLog_error("pathBufLen %d is too small for buf %s", pathBufLen, pathBuf);
      return BCMRET_RESOURCE_EXCEEDED;
   }

   return BCMRET_SUCCESS;
}

void bcmUtl_declareShutdownInProgress(const char *requestingApp)
{
   bcmUtl_declareShutdownInProgressEx(requestingApp, NULL, BCM_DECLARE_SHUTDOWN_KNOTICE);
}

void bcmUtl_declareShutdownInProgressEx(const char *requestingApp,
                                        const char *reason, UINT32 flags)
{
   const char *unknown="unknown";
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   if (requestingApp != NULL)
   {
      if (flags & BCM_DECLARE_SHUTDOWN_KNOTICE)
      {
         bcmuLog_knotice("%s is about to shutdown system...(reason=%s)", requestingApp, reason);
      }
      ret = sysUtil_writeBufferToFile(SMD_SHUTDOWN_IN_PROGRESS,
                            (UINT8 *) requestingApp, strlen(requestingApp));
   }
   else
   {
      if (flags & BCM_DECLARE_SHUTDOWN_KNOTICE)
      {
         bcmuLog_knotice("unknown app is about to shutdown system...(reason=%s)", reason);
      }
      ret = sysUtil_writeBufferToFile(SMD_SHUTDOWN_IN_PROGRESS,
                            (UINT8 *) unknown, strlen(unknown));
   }

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("write of %s failed, ret=%d",
                    SMD_SHUTDOWN_IN_PROGRESS, ret);
   }

   return;
}


#if defined(RDK_BUILD)
int bcmUtl_isSystemdShutdownInProgress()
{
   char result[32]={0};
   FILE *fp=NULL;
   int ret=0;

   /* Open the command for reading. */
   fp = popen("systemctl is-system-running", "r");
   if (fp == NULL)
   {
      perror("Failed to run systemctl is-system-running command\n" );
      return ret;
   }

   /* Read the output a line at a time - output it. */
   if (fgets(result, sizeof(result), fp) != NULL)
   {
      if(strstr(result, "stopping") != NULL)
         ret = 1;
   }
   pclose(fp);

   return ret;
}
#endif


int bcmUtl_isShutdownInProgress()
{
#if defined(RDK_BUILD)
   // RDK takes use of systemd.
   return (bcmUtl_isSystemdShutdownInProgress() || !sysUtil_isFilePresent("/dev/null"));
#else
   // During system shutdown, if all the file systems are already unmounted, we cannot see the SMD_SHUTDOWN_IN_PROGRESS file anymore.
   // So also look for /dev/null, if that file is not there, that means file systems are unmounted, and we are in shutdown.
   return (sysUtil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS) || !sysUtil_isFilePresent("/dev/null"));
#endif
}


int bcmUtl_isOpenwrtSystem()
{
   if (sysUtil_isFilePresent("/etc/openwrt_version"))
   {
      return 1;
   }
   else
   {
      return 0;
   }
}


