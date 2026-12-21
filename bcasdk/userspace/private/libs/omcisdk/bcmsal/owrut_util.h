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
*      Header file for local utility functions.
*
*****************************************************************************/

#ifndef _OWRUT_UTIL_H_
#define _OWRUT_UTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define owrut_doSystemAction(task, cmd) \
{ \
    int rc = 0; \
 \
    rutTrace(OMCI_DEBUG_MODULE_EXT, (task), "%s\n", (cmd)); \
    rc = system((cmd)); \
    if (rc == -1) \
    { \
        omciLog_error("system(%s) failed\n", (cmd)); \
    } \
    else \
    { \
        omciLog_notice("cmd=(%s)", (cmd)); \
    } \
}

#define salSystemAction(cmd) owrut_doSystemAction("sal", (cmd))

#define salCtlTrace(fmt, arg...) \
  omciTrace(OMCI_DEBUG_MODULE_EXT, "salctl", __FUNCTION__, fmt, ##arg)

#define salTrace(fmt, arg...) \
  omciTrace(OMCI_DEBUG_MODULE_EXT, "sal", __FUNCTION__, fmt, ##arg)

/* Example: 4252434D01234567. */
#define convertGponSerialNumInHexBinary(_sn, _buf) \
{ \
    snprintf((_buf), sizeof((_buf)), "%02x%02x%02x%02x%02x%02x%02x%02x", \
      (UINT8)(_sn)[0], (UINT8)(_sn)[1], (UINT8)(_sn)[2], (UINT8)(_sn)[3], \
      (UINT8)(_sn)[4], (UINT8)(_sn)[5], (UINT8)(_sn)[6], (UINT8)(_sn)[7]); \
}

/* Example: BRCM01234567. */
#define convertGponSerialNumInString(_sn, _buf) \
{ \
    snprintf((_buf), sizeof((_buf)), "%c%c%c%c%02x%02x%02x%02x", \
      (UINT8)(_sn)[0], (UINT8)(_sn)[1], (UINT8)(_sn)[2], (UINT8)(_sn)[3], \
      (UINT8)(_sn)[4], (UINT8)(_sn)[5], (UINT8)(_sn)[6], (UINT8)(_sn)[7]); \
}

#define terminateApp(appName, pid, ret) \
{ \
    ret = owrut_terminateApp(pid); \
    if (ret != CMSRET_SUCCESS) \
    { \
        omciLog_error("Failed to stop %s pid=%d", appName, pid); \
    } \
    else \
    { \
        omciLog_debug("%s stoppd, pid=%d", appName, pid); \
    } \
}

#define launchApp(appName, ifName, cmd, newpid, ret) \
{ \
    SINT32 pid; \
 \
    ret = owrut_launchApp("/bin", appName, cmd, &pid); \
    if (ret != CMSRET_SUCCESS) \
    { \
        omciLog_error("failed to start %s on %s", appName, ifName); \
        ret = CMSRET_INTERNAL_ERROR; \
    } \
    else \
    { \
        newpid = pid; \
        omciLog_debug("%s started, pid=%d", appName, pid); \
    } \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

CmsRet owrut_launchApp(const char *prefix, const char *exe, const char *args,
  SINT32 *pid);
CmsRet owrut_terminateApp(SINT32 pid);


#endif /* _OWRUT_UTIL_H_ */
