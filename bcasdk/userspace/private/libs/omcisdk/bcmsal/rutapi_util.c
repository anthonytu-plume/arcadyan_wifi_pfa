/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI common utility APIs.
*      APIs in this file may be used by an external process.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "owsvc_api.h"
#include "prctl.h"
#include "bcm_fsutils.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owrut_launchApp
*  PURPOSE:   Spawn a process.
*  PARAMETERS:
*      prefix - full path to the executable.
*      exe - name of the executable.
*      args - args to pass to the executable.
*      pid - pid of the spawned process if success, CMS_INVALID_PID if failed.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owrut_launchApp(const char *prefix, const char *exe, const char *args,
  SINT32 *pid)
{
    SpawnProcessInfo spawnInfo = {0};
    SpawnedProcessInfo procInfo = {0};
    char exeBuf[BUFLEN_1024] = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_debug("prefix=%s exe=%s args=%s", prefix, exe, args);

    snprintf(exeBuf, sizeof(exeBuf), "%s/%s", prefix, exe);

    omciLog_debug("final exeBuf=%s args=%s", exeBuf, args);

    spawnInfo.exe = exeBuf;
    spawnInfo.args = args;
    spawnInfo.spawnMode = SPAWN_AND_RETURN;
    spawnInfo.stdinFd = 0;
    spawnInfo.stdoutFd = 1;
    spawnInfo.stderrFd = 2;
    spawnInfo.maxFd = 50;
    spawnInfo.inheritSigint = FALSE;

    ret = prctl_spawnProcess(&spawnInfo, &procInfo);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("could not spawn process %s args %s", exeBuf, args);
    }
    else
    {
       if (pid != NULL)
       {
           *pid = procInfo.pid;
       }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owrut_terminateApp
*  PURPOSE:   Terminate a process.
*  PARAMETERS:
*      pid - PID of the process to be terminated.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owrut_terminateApp(SINT32 pid)
{
    CollectProcessInfo collectInfo = {0};
    SpawnedProcessInfo procInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    collectInfo.collectMode = COLLECT_PID_TIMEOUT;
    collectInfo.pid = pid;
    collectInfo.timeout = 2 * 1000; /* Unit is in ms. */

    if ((ret = prctl_terminateProcessForcefully(pid)) != CMSRET_SUCCESS)
    {
        omciLog_error("Terminate process failed, pid=%d", pid);
    }

    if ((ret = prctl_collectProcess(&collectInfo, &procInfo)) == CMSRET_SUCCESS)
    {
        omciLog_debug("collected child pid=%d after signal", pid);
    }
    else
    {
        omciLog_error("could not collect child pid=%d", pid);
    }

    return ret;
}
