/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - functions related to multicast.
*
*****************************************************************************/

#if defined(OMCISAL_MCAST_1) || defined(OMCISAL_MCAST_2)

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include "owsvc_api.h"
#include "owrut_proc.h"
#include "owrut_cmsdefs.h"
#include "owrut_bcmapi.h"
#include "owrut_util.h"
#include "bcm_fsutils.h"
#include "sysutil_fs.h"

#if defined(OMCISAL_MCAST_1)
/* CMS/BDK-specific header files. */
#include "cms_msg.h"
#include "cms_core.h"
#endif /* OMCISAL_MCAST_1 */


/* ---- Private Constants and Types --------------------------------------- */

#define BUFLEN_128          128

#define MCPD_CONF_FILE                      "/var/mcpd.conf"

#define MCPD_TOKEN_IGMP_ADMISSION           "igmp-admission-required"
#define MCPD_TOKEN_IGMP_BRIDGING_FILTER     "igmp-admission-bridging-filter"
#define MCPD_TOKEN_IGMP_MCAST_INTFS         "igmp-mcast-interfaces"
#define MCPD_TOKEN_IGMP_SNOOP_INTFS         "igmp-snooping-interfaces"
#define MCPD_TOKEN_MLD_ADMISSION            "mld-admission-required"
#define MCPD_TOKEN_MLD_BRIDGING_FILTER      "mld-admission-bridging-filter"
#define MCPD_TOKEN_MLD_MCAST_INTFS          "mld-mcast-interfaces"
#define MCPD_TOKEN_MLD_SNOOP_INTFS          "mld-snooping-interfaces"


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 strAppend(char *s1, char *s2, char *s3, UINT32 len3);
static UBOOL8 strRemove(char *s1, char *s2, char *s3, UINT32 len3);
static void getOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo);
static void setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo);
static UBOOL8 updateMcastCtrlIfNames(char *mcastIfName);
static UBOOL8 updateIgmpMldSnoopingIntfList(char *mcastBrgIfName,
  UBOOL8 isAdd);
#if defined(OMCISAL_MCAST_1)
static CmsRet dm_setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo);
static CmsRet dm_updateMcastCtrlIfNames(char *mcastIfNames);
static CmsRet dm_updateIgmpMldSnoopingIntfList(char *mcastBrgIfNames,
  UINT32 bufLen);
static CmsRet cms_reloadMcastCtrl(void);
#elif defined(OMCISAL_MCAST_2)
static void addIfNameInMcpdConf(char *tokenP, char *ifNameP, char *confNameP);
static void removeIfNameInMcpdConf(char *tokenP, char *ifNameP, char *confNameP);
static void replaceLineInMcpdConf(char *tokenP, char *newLineP, char *confNameP);
static CmsRet updateMcastCtrlIfNamesInMcpdConf(char *curMcastIfNames,
  char *mcastIfName);
static void base_updateMcpdConfig(omciMcastCfgInfo *mcastCfgInfoP);
static CmsRet base_reloadMcastCtrl(void);
#endif /* OMCISAL_MCAST_1 */

/* Added here to avoid compiler warning. */
extern char *strcasestr(const char *haystack, const char *needle);


/* ---- Private Variables ------------------------------------------------- */

/* Locally maintained OMCI multicast configuration info. */
static omciMcastCfgInfo salMcastCfgInfo =
{
  .igmpAdmission = FALSE,
  .joinForceForward = FALSE,
  .immediateLeave = FALSE,
  .usIgmpRate = 0,
  .igmpVersion = 3,
  .igmpFunction = 0
};
static char *salMcastBridgeIfNames = NULL;
static char *salIgmpMcastIfNames = NULL;
#if defined(OMCISAL_MCAST_2)
static char salMcastScratchBuf[BUFLEN_1024];
#endif /* OMCISAL_MCAST_2 */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  strAppend
*  PURPOSE:   Append s2 to s1, and copy the result to s3.
*  PARAMETERS:
*      s1 - source string to be checked.
*      s2 - sub-string.
*      s3 - resulting string.
*      len3 - s3 buffer max length.
*  RETURNS:
*      Updated or not.
*  NOTES:
*      If s1 is empty, s3 = s2;
*      If s2 occurs nowhere in s1, s3 = s1 + s2;
*      If s2 is not new, s3 = s1.
*****************************************************************************/
static UBOOL8 strAppend(char *s1, char *s2, char *s3, UINT32 len3)
{
    char s2Buf[BUFLEN_128] = {0};
    UBOOL8 updated = FALSE;

    if ((s2 == NULL) || (s3 == NULL) || (len3 == 0))
    {
        omciLog_error("Invalid input, s2=%p, s3=%p, len3=%u",
          s2, s3, len3);
        return updated;
    }

    /*
     * Use s2Buf with extra space for string operations, this is to avoid
     * the ambiguity for example between "bronu1" and "bronu11".
     */
    snprintf(s2Buf, sizeof(s2Buf), "%s ", s2);

    if ((s1 != NULL) && (s1[0] != '\0'))
    {
        if (strstr(s1, s2Buf) == NULL)
        {
            /* s2 is new. s3 is ended with extra space from s2Buf. */
            snprintf(s3, len3, "%s%s", s1, s2Buf);
            updated = TRUE;
        }
        else
        {
            /* s2 is not new. */
            omciLog_notice("s2 exists in s, s1=%s, s2=%s", s1, s2Buf);
        }
    }
    else
    {
        /* s1 is empty. s3 is ended with extra space from s2Buf. */
        snprintf(s3, len3, "%s", s2Buf);
        updated = TRUE;
    }

    return updated;
}

/*****************************************************************************
*  FUNCTION:  strRemove
*  PURPOSE:   Remove s2 from s1, and copy the result to s3.
*  PARAMETERS:
*      s1 - source string to be checked.
*      s2 - sub-string.
*      s3 - resulting string.
*      len3 - s3 buffer max length.
*  RETURNS:
*      Updated or not.
*  NOTES:
*      if s2 occurs nowhere in s1, s3 = s1;
*      Otherwise, s3 = s1 with s2 removed.
*****************************************************************************/
static UBOOL8 strRemove(char *s1, char *s2, char *s3, UINT32 len3)
{
    char *ptr1 = NULL;
    char s2Buf[BUFLEN_128] = {0};
    UINT32 s2Len;
    UINT32 offset = 0;
    SINT32 copyLen;
    UBOOL8 updated = FALSE;

    if ((s1 == NULL) || (s2 == NULL) || (s3 == NULL) || (len3 == 0))
    {
        omciLog_error("Invalid input, s1=%p, s2=%p, s3=%p, len3=%u",
          s1, s2, s3, len3);
        return updated;
    }

    s2Len = strlen(s2);
    if (s2Len >= BUFLEN_128)
    {
        omciLog_error("s2 too long, max %d, s2=%s", BUFLEN_128, s2);
        return updated;
    }

    /*
     * Use s2Buf with extra space for string operations, this is to avoid
     * the ambiguity for example between "bronu1" and "bronu11".
     */
    snprintf(s2Buf, sizeof(s2Buf), "%s ", s2);

    ptr1 = strstr(s1, s2Buf);

    if (ptr1 != NULL)
    {
        /* s2 exists in s1. */
        updated = TRUE;

        /* Copy the sub-string before s2 to s3. */
        copyLen = ptr1 - s1;
        if (copyLen > 0)
        {
            (void)memcpy_s(&s3[offset], len3 - offset, s1, copyLen);
            offset += copyLen;
        }

        /* Copy the sub-string after s2 to s3. */
        ptr1 += strlen(s2Buf);
        copyLen = s1 + strlen(s1) - ptr1;
        if (copyLen > 0)
        {
            (void)memcpy_s(&s3[offset], len3 - offset, ptr1, copyLen);
            offset += copyLen;
        }

        /* Add the terminating null byte. */
        if (offset < len3)
        {
            s3[offset] = '\0';
        }
        else
        {
            s3[len3 - 1] = '\0';
        }
    }
    else
    {
        snprintf(s3, len3, "%s", s1);
        updated = TRUE;
    }

    return updated;
}

/*****************************************************************************
*  FUNCTION:  getOmciMcastCfgInfo
*  PURPOSE:   Get multicast configuration info (locally maintained).
*  PARAMETERS:
*      mcastCfgInfo - pointer to omciMcastCfgInfo.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void getOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo)
{
    mcastCfgInfo->igmpAdmission = salMcastCfgInfo.igmpAdmission;
    mcastCfgInfo->joinForceForward = salMcastCfgInfo.joinForceForward;
    mcastCfgInfo->usIgmpRate = salMcastCfgInfo.usIgmpRate;
}

/*****************************************************************************
*  FUNCTION:  setOmciMcastCfgInfo
*  PURPOSE:   Set multicast configuration info (locally maintained).
*  PARAMETERS:
*      mcastCfgInfo - pointer to omciMcastCfgInfo.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo)
{
    salMcastCfgInfo.igmpAdmission = mcastCfgInfo->igmpAdmission;
    salMcastCfgInfo.joinForceForward = mcastCfgInfo->joinForceForward;
    salMcastCfgInfo.usIgmpRate = mcastCfgInfo->usIgmpRate;
}

/*****************************************************************************
*  FUNCTION:  updateMcastCtrlIfNames
*  PURPOSE:   Update the list of multicast interfaces (locally maintained).
*  PARAMETERS:
*      mcastIfName - pointer to the multicast interface name. An empty string
*        may be used to clean up the multicast interfaces.
*  RETURNS:
*      Whether salIgmpMcastIfNames is updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateMcastCtrlIfNames(char *mcastIfName)
{
    char sBuf[BUFLEN_128] = {0};
    UBOOL8 updated = TRUE;

    /*
     * Use sBuf with extra space for string operations, this is to avoid
     * the ambiguity for example between "bronu1" and "bronu11".
     */
    snprintf(sBuf, sizeof(sBuf), "%s ", mcastIfName);

    omciLog_debug("salIgmpMcastIfNames=%s, mcastIfName=%s",
      salIgmpMcastIfNames, mcastIfName);

    if ((salIgmpMcastIfNames != NULL) && (mcastIfName[0] != '\0') &&
      (strstr(salIgmpMcastIfNames, sBuf) == NULL))
    {
        /* igmpMcastIfNames is not empty, and mcastIfName is a new interface. */
        char catBuf[BUFLEN_256] = {0};

        snprintf(catBuf, sizeof(catBuf), "%s%s", salIgmpMcastIfNames, sBuf);

        if (strlen(catBuf) > BUFLEN_128)
        {
            updated = FALSE;
            omciLog_error("Multicast interfaces are too long, len=%u, max=%u",
              strlen(catBuf), BUFLEN_128);
            goto out1;
        }
        else
        {
            CMSMEM_REPLACE_STRING_FLAGS(salIgmpMcastIfNames,
              catBuf, 0);
        }
    }
    else if (salIgmpMcastIfNames == NULL && mcastIfName[0] != '\0')
    {
        /* igmpMcastIfNames is empty, and mcastIfName is an interface. */
        CMSMEM_REPLACE_STRING_FLAGS(salIgmpMcastIfNames, sBuf, 0);
    }
    else if (salIgmpMcastIfNames != NULL && mcastIfName[0] == '\0')
    {
        /* igmpMcastIfNames is not empty, and mcastIfName is empty. */
        CMSMEM_FREE_BUF_AND_NULL_PTR(salIgmpMcastIfNames);
    }
    else
    {
        updated = FALSE;
    }

out1:
    return updated;
}

/*****************************************************************************
*  FUNCTION:  updateIgmpMldSnoopingIntfList
*  PURPOSE:   Update the list of interfaces for IGMP/MLD snooping (locally
*             maintained).
*  PARAMETERS:
*      mcastBrgIfName - pointer to the bridge interface name.
*      isAdd - TRUE if to add mcastBrgIfName, FALSE otherwise.
*  RETURNS:
*      Whether salMcastBridgeIfNames is updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateIgmpMldSnoopingIntfList(char *mcastBrgIfName,
  UBOOL8 isAdd)
{
    UBOOL8 updated = FALSE;
    char catBuf[BUFLEN_256] = {0};
    UINT32 bufLen;

    if (cmsUtl_strlen(salMcastBridgeIfNames) > BUFLEN_128)
    {
        omciLog_error("salMcastBridgeIfNames %s is too long, max=%u",
          salMcastBridgeIfNames, BUFLEN_128);
        return FALSE;
    }

    updated = (isAdd == TRUE) ?
      strAppend(salMcastBridgeIfNames, mcastBrgIfName,
        catBuf, BUFLEN_256) :
      strRemove(salMcastBridgeIfNames, mcastBrgIfName, catBuf, sizeof(catBuf));

    if (updated == TRUE)
    {
        bufLen = strlen(catBuf);
        if (bufLen <= BUFLEN_128)
        {
            if (bufLen > 0)
            {
                CMSMEM_REPLACE_STRING_FLAGS(salMcastBridgeIfNames,
                  catBuf, 0);
            }
            else
            {
                CMSMEM_FREE_BUF_AND_NULL_PTR(salMcastBridgeIfNames);
            }
        }
        else
        {
            omciLog_error("Multicast interfaces are too long, "
              "bufLen=%u, max=%u, %s",
              bufLen, BUFLEN_128, catBuf);
        }
    }

    return updated;
}

#if defined(OMCISAL_MCAST_2)

/*****************************************************************************
*  FUNCTION:  addIfNameInMcpdConf
*  PURPOSE:   Locate the line in confNameP file with the matching token,
*             add interface name if it does not exist, also remove extra
*             spaces.
*  PARAMETERS:
*      tokenP - pointer to the token (parameter name).
*      ifNameP - pointer to the interface name.
*      confNameP - pointer to the mcpd.conf path.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void addIfNameInMcpdConf(char *tokenP, char *ifNameP, char *confNameP)
{
    omciLog_debug("Adding ifNameP=%s", ifNameP ? ifNameP : "NULL");

    if (!omciUtl_isValidIfName(ifNameP))
    {
        omciLog_error("Invalid/unsafe interface name: %s",
          ifNameP ? ifNameP : "NULL");
        return;
    }

    if (!sysUtil_isFilePresent(confNameP))
    {
        omciLog_error("File not present: %s", confNameP);
        return;
    }

    snprintf(salMcastScratchBuf, sizeof(salMcastScratchBuf),
      "sed -i -e '/%s/!b' -e '/ %s /b' -e 's/$/ %s /' -e 's/ \\{2,\\}/ /g' %s"
      " 2>/dev/null",
      tokenP, ifNameP, ifNameP, confNameP);

    salSystemAction(salMcastScratchBuf);
}

/*****************************************************************************
*  FUNCTION:  removeIfNameInMcpdConf
*  PURPOSE:   Locate the line in confNameP file with the matching token,
*             remove interface name if it exists.
*  PARAMETERS:
*      tokenP - pointer to the token (parameter name).
*      ifNameP - pointer to the interface name.
*      confNameP - pointer to the mcpd.conf path.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void removeIfNameInMcpdConf(char *tokenP, char *ifNameP, char *confNameP)
{
    omciLog_debug("Removing ifNameP=%s", ifNameP ? ifNameP : "NULL");

    if (!omciUtl_isValidIfName(ifNameP))
    {
        omciLog_error("Invalid/unsafe interface name: %s",
          ifNameP ? ifNameP : "NULL");
        return;
    }

    if (!sysUtil_isFilePresent(confNameP))
    {
        omciLog_error("File not present: %s", confNameP);
        return;
    }

    snprintf(salMcastScratchBuf, sizeof(salMcastScratchBuf),
      "sed -i -e '/%s/!b' -e 's/ %s / /g' %s"
      " 2>/dev/null",
      tokenP, ifNameP, confNameP);

    salSystemAction(salMcastScratchBuf);
}

/*****************************************************************************
*  FUNCTION:  replaceLineInMcpdConf
*  PURPOSE:   Locate the line in confNameP file with the matching token,
*             replace the line with new content.
*  PARAMETERS:
*      tokenP - pointer to the token (parameter name).
*      newLineP - pointer to the new content.
*      confNameP - pointer to the mcpd.conf path.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void replaceLineInMcpdConf(char *tokenP, char *newLineP, char *confNameP)
{
    omciLog_debug("Replacing newLineP=%s", newLineP ? newLineP : "NULL");

    if ((newLineP == NULL) || (strpbrk(newLineP, ";'&|`$()/\n\t") != NULL))
    {
        omciLog_error("Invalid/unsafe newLineP: %s",
          newLineP ? newLineP : "NULL");
        return;
    }

    if (!sysUtil_isFilePresent(confNameP))
    {
        omciLog_error("File not present: %s", confNameP);
        return;
    }

    snprintf(salMcastScratchBuf, sizeof(salMcastScratchBuf),
      "sed -i -e '/%s/!b' -e 's/%s.*/%s /' %s"
      " 2>/dev/null",
      tokenP, tokenP, newLineP, confNameP);

    salSystemAction(salMcastScratchBuf);
}

/*****************************************************************************
*  FUNCTION:  updateMcastCtrlIfNamesInMcpdConf
*  PURPOSE:   Compare curMcastIfNames and mcastIfName, and update mcpd.conf.
*  PARAMETERS:
*      curMcastIfNames - current multicast interface names maintained by OMCI.
*      mcastIfName - pointer to the multicast interface name. An empty string
*        may be used to clean up the multicast interfaces.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet updateMcastCtrlIfNamesInMcpdConf(char *curMcastIfNames,
  char *mcastIfName)
{
    char sBuf[BUFLEN_128] = {0};

    /*
     * Use sBuf with extra space for string operations, this is to avoid
     * the ambiguity for example between "bronu1" and "bronu11".
     */
    snprintf(sBuf, sizeof(sBuf), "%s ", mcastIfName);

    if ((curMcastIfNames != NULL) && (mcastIfName[0] != '\0') &&
      (strstr(curMcastIfNames, sBuf) == NULL))
    {
        /*
         * curMcastIfNames is not empty, and mcastIfName has
         * new interfaces.
         */
        addIfNameInMcpdConf(MCPD_TOKEN_IGMP_MCAST_INTFS, mcastIfName,
          MCPD_CONF_FILE);
#ifdef SUPPORT_MLD
        addIfNameInMcpdConf(MCPD_TOKEN_MLD_MCAST_INTFS, mcastIfName,
          MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
    }
    else if (curMcastIfNames == NULL && mcastIfName[0] != '\0')
    {
        /*
         * curMcastIfNames is empty, and mcastIfName has
         * new interfaces.
         */
        addIfNameInMcpdConf(MCPD_TOKEN_IGMP_MCAST_INTFS, mcastIfName,
          MCPD_CONF_FILE);
#ifdef SUPPORT_MLD
        addIfNameInMcpdConf(MCPD_TOKEN_MLD_MCAST_INTFS, mcastIfName,
          MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
    }
    else if (curMcastIfNames != NULL && mcastIfName[0] == '\0')
    {
        /*
         * curMcastIfNames is not empty, and mcastIfName is empty.
         * Remove all interfaces in curMcastIfNames.
         */

        char *ptr;
        char *savePtr = NULL;

        ptr = strtok_r(curMcastIfNames, " ", &savePtr);
        while (ptr != NULL)
        {
            removeIfNameInMcpdConf(MCPD_TOKEN_IGMP_MCAST_INTFS, ptr,
              MCPD_CONF_FILE);
#ifdef SUPPORT_MLD
            removeIfNameInMcpdConf(MCPD_TOKEN_MLD_MCAST_INTFS, ptr,
              MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
            ptr = strtok_r(NULL, " ", &savePtr);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  base_updateMcpdConfig
*  PURPOSE:   Update the MCPD config file based on the OMCI configuration.
*  PARAMETERS:
*      mcastCfgInfoP - pointer to omciMcastCfgInfo.
*  RETURNS:
*      None.
*  NOTES:
*      OMCI does not have all the information to re-create the mcpd.conf file.
*      The assumption here is a baseline mcpd.conf already exists in the file
*      system. This function updates relevant mcpd.conf lines based on the
*      OMCI configuration.
*****************************************************************************/
static void base_updateMcpdConfig(omciMcastCfgInfo *mcastCfgInfoP)
{
    char lineBuf[BUFLEN_128] = {0};

    snprintf(lineBuf, sizeof(lineBuf), "%s %d",
      MCPD_TOKEN_IGMP_ADMISSION,
      mcastCfgInfoP->igmpAdmission);
    replaceLineInMcpdConf(MCPD_TOKEN_IGMP_ADMISSION,
      lineBuf, MCPD_CONF_FILE);

    /*
     * joinForceForward = 1 -> igmp-admission-bridging-filter = 0,
     * joinForceForward = 0 -> igmp-admission-bridging-filter = 1.
     */
    snprintf(lineBuf, sizeof(lineBuf), "%s %d",
      MCPD_TOKEN_IGMP_BRIDGING_FILTER,
      (mcastCfgInfoP->joinForceForward ? 0 : 1));
    replaceLineInMcpdConf(MCPD_TOKEN_IGMP_BRIDGING_FILTER,
      lineBuf, MCPD_CONF_FILE);

#ifdef SUPPORT_MLD
    snprintf(lineBuf, sizeof(lineBuf), "%s %d",
      MCPD_TOKEN_MLD_ADMISSION,
      mcastCfgInfoP->igmpAdmission);
    replaceLineInMcpdConf(MCPD_TOKEN_MLD_ADMISSION,
      lineBuf, MCPD_CONF_FILE);

    /*
     * joinForceForward = 1 -> mld-admission-bridging-filter = 0,
     * joinForceForward = 0 -> mld-admission-bridging-filter = 1.
     */
    snprintf(lineBuf, sizeof(lineBuf), "%s %d",
      MCPD_TOKEN_MLD_BRIDGING_FILTER,
      (mcastCfgInfoP->joinForceForward ? 0 : 1));
    replaceLineInMcpdConf(MCPD_TOKEN_MLD_BRIDGING_FILTER,
      lineBuf, MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
}

/*****************************************************************************
*  FUNCTION:  base_reloadMcastCtrl
*  PURPOSE:   Get OMCI-managed multicast configuration info, and update
*             the MCPD configuration file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet base_reloadMcastCtrl(void)
{
    omciMcastCfgInfo mcastCfgInfo = {0};

    getOmciMcastCfgInfo(&mcastCfgInfo);
    base_updateMcpdConfig(&mcastCfgInfo);
    salSystemAction("mcpctl reload");

    return CMSRET_SUCCESS;
}

#elif defined(OMCISAL_MCAST_1)

/*****************************************************************************
*  FUNCTION:  dm_setOmciMcastCfgInfo
*  PURPOSE:   Set multicast configuration info in the DM.
*  PARAMETERS:
*      mcastCfgInfo - pointer to omciMcastCfgInfo.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dm_setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciRtdMcastObject *obj = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    ret = cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST, &iidStack, 0, (void*)&obj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
          ret);
    }
    else
    {
        obj->igmpAdmission = mcastCfgInfo->igmpAdmission;
        obj->joinForceForward = mcastCfgInfo->joinForceForward;
        obj->upstreamIgmpRate = mcastCfgInfo->usIgmpRate;
        ret = cmsObj_set(obj, &iidStack);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_set(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
              ret);
        }
        cmsObj_free((void**)&obj);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dm_updateMcastCtrlIfNames
*  PURPOSE:   Update the list of multicast interfaces in the DM.
*  PARAMETERS:
*      mcastIfNames - pointer to the multicast interface names. An empty string
*        may be used to clean up the multicast interfaces.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dm_updateMcastCtrlIfNames(char *mcastIfNames)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciRtdMcastObject *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (mcastIfNames == NULL)
    {
        omciLog_error("mcastIfNames=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    omciCmsAcquireLockRetOnErr();

    ret = cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST, &iidStack, 0, (void*)&objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciCmsReleaseLock();
        omciLog_error("cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
          ret);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    if (mcastIfNames[0] != '\0')
    {
        CMSMEM_REPLACE_STRING_FLAGS(objP->igmpMcastIfNames, mcastIfNames, 0);
    }
    else
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(objP->igmpMcastIfNames);
    }

    ret = cmsObj_set(objP, &iidStack);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_set(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
          ret);
    }

    cmsObj_free((void**)&objP);
    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dm_updateIgmpMldSnoopingIntfList
*  PURPOSE:   Update the list of interfaces for IGMP/MLD snooping.
*  PARAMETERS:
*      mcastBrgIfNames - pointer to the bridge interface name list. An empty
*        string may be used to clean up the interface list.
*      bufLen - length of mcastBrgIfNames string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dm_updateIgmpMldSnoopingIntfList(char *mcastBrgIfNames,
  UINT32 bufLen)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciRtdMcastObject *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (mcastBrgIfNames == NULL)
    {
        omciLog_error("mcastBrgIfNames=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (bufLen > BUFLEN_128)
    {
        omciLog_error("Multicast interfaces are too long, bufLen=%u, max=%u",
          bufLen, BUFLEN_128);
        return CMSRET_INVALID_ARGUMENTS;
    }

    omciCmsAcquireLockRetOnErr();

    ret = cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST, &iidStack, 0, (void*)&objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_get(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
          ret);
        ret = CMSRET_OBJECT_NOT_FOUND;
        goto out1;
    }

    if (bufLen > 0)
    {
        CMSMEM_REPLACE_STRING_FLAGS(objP->mcastBridgeIfNames,
          mcastBrgIfNames, 0);
    }
    else
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(objP->mcastBridgeIfNames);
    }

    ret = cmsObj_set(objP, &iidStack);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_set(MDMOID_BCM_OMCI_RTD_MCAST) failed, ret=%d",
          ret);
    }

    cmsObj_free((void**)&objP);

out1:
    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  reloadMcastCtrl
*  PURPOSE:   Reload an external IGMP/MLD snooping process.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet cms_reloadMcastCtrl(void)
{
    CmsMsgHeader msgHdr = EMPTY_MSG_HEADER;
    CmsRet ret = CMSRET_SUCCESS;

    msgHdr.type = CMS_MSG_MCPD_RELOAD;
    msgHdr.src = getCmsEid();
#ifdef BRCM_CMS_BUILD
    msgHdr.dst = EID_SSK;
#else
    msgHdr.dst = EID_GPON_MD;
#endif /* BRCM_CMS_BUILD */
    msgHdr.flags_event = 1;

    ret = cmsMsg_send(getCmsMsgHandle(), &msgHdr);
    if (ret != CMSRET_SUCCESS)
    {
        if (bcmUtl_isShutdownInProgress())
        {
            /* The system is shutting down, quietly exit. */
            omciLog_notice("shutdown_in_progress, exit");
            ret = CMSRET_SUCCESS;
        }
        else
        {
            omciLog_error("could not send MCPD_RELOAD msg, ret=%d", ret);
            ret = CMSRET_INTERNAL_ERROR;
        }
    }

    return ret;
}
#endif /* OMCISAL_MCAST_1 */

/*****************************************************************************
*  FUNCTION:  owapi_rut_getOmciMcastCfgInfo
*  PURPOSE:   Get multicast configuration info. It is owned/configured by OMCI,
*             shared with external modules.
*  PARAMETERS:
*      mcastCfgInfo - pointer to omciMcastCfgInfo.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_getOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo)
{
    if (mcastCfgInfo == NULL)
    {
        omciLog_error("mcastCfgInfo=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    getOmciMcastCfgInfo(mcastCfgInfo);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_setOmciMcastCfgInfo
*  PURPOSE:   Set multicast configuration info. It is owned/configured by OMCI,
*             shared with external modules.
*  PARAMETERS:
*      mcastCfgInfo - pointer to omciMcastCfgInfo.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (mcastCfgInfo == NULL)
    {
        omciLog_error("mcastCfgInfo=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    setOmciMcastCfgInfo(mcastCfgInfo);

#if defined(OMCISAL_MCAST_1)
    ret = dm_setOmciMcastCfgInfo(mcastCfgInfo);
#elif defined(OMCISAL_MCAST_2)
    /* The update is done in base_updateMcpdConfig() before reload. */
#endif /* OMCISAL_MCAST_1 */

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateMcastCtrlIfNames
*  PURPOSE:   Update the list of multicast interfaces that an external
*             multicast process may use.
*  PARAMETERS:
*      mcastIfName - pointer to the multicast interface name. An empty string
*        may be used to clean up the multicast interfaces.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      In a MCPD-based solution, this is related to "igmp-mcast-interfaces"
*      & "mld-mcast-interfaces" in mcpd.conf.
*****************************************************************************/
CmsRet owapi_rut_updateMcastCtrlIfNames(char *mcastIfName)
{
    char *curIfNames = NULL;
    UBOOL8 updated = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    if (mcastIfName == NULL)
    {
        omciLog_error("mcastIfName=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (strlen(mcastIfName) > BUFLEN_128)
    {
        omciLog_error("mcastIfName %s is too long, max=%u",
          mcastIfName, BUFLEN_128);
        return CMSRET_INVALID_ARGUMENTS;
    }

    /* Save the current salIgmpMcastIfNames. */
    if (salIgmpMcastIfNames != NULL)
    {
        curIfNames = cmsMem_strdup(salIgmpMcastIfNames);
    }

    if ((updated = updateMcastCtrlIfNames(mcastIfName)) == TRUE)
    {
#if defined(OMCISAL_MCAST_1)
        ret = dm_updateMcastCtrlIfNames((salIgmpMcastIfNames == NULL) ?
          "" : salIgmpMcastIfNames);
#elif defined(OMCISAL_MCAST_2)
        ret = updateMcastCtrlIfNamesInMcpdConf(curIfNames, mcastIfName);
#endif /* OMCISAL_MCAST_1 */
    }

    cmsMem_free(curIfNames);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateIgmpMldSnoopingIntfList
*  PURPOSE:   Update the list of interfaces for IGMP/MLD snooping.
*  PARAMETERS:
*      mcastBrgIfName - pointer to the bridge interface name.
*      isAdd - TRUE if to add mcastBrgIfName, FALSE otherwise.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      In a MCPD-based solution, this is related to "igmp-snooping-interfaces"
*      & "mld-snooping-interfaces" in mcpd.conf.
*****************************************************************************/
CmsRet owapi_rut_updateIgmpMldSnoopingIntfList(char *mcastBrgIfName,
  UBOOL8 isAdd)
{
    UBOOL8 updated = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    if (mcastBrgIfName == NULL)
    {
        omciLog_error("mcastBrgIfName=NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (strlen(mcastBrgIfName) > BUFLEN_128)
    {
        omciLog_error("mcastBrgIfName %s is too long, max=%u",
          mcastBrgIfName, BUFLEN_128);
        return CMSRET_INVALID_ARGUMENTS;
    }

    if ((updated = updateIgmpMldSnoopingIntfList(mcastBrgIfName, isAdd))
      == TRUE)
    {
#if defined(OMCISAL_MCAST_1)
        if (salMcastBridgeIfNames != NULL)
        {
            ret = dm_updateIgmpMldSnoopingIntfList(salMcastBridgeIfNames,
              strlen(salMcastBridgeIfNames));
        }
        else
        {
            ret = dm_updateIgmpMldSnoopingIntfList("", 0);
        }
#elif defined(OMCISAL_MCAST_2)
        if (isAdd == TRUE)
        {
            addIfNameInMcpdConf(MCPD_TOKEN_IGMP_SNOOP_INTFS,
              mcastBrgIfName, MCPD_CONF_FILE);
#ifdef SUPPORT_MLD
            addIfNameInMcpdConf(MCPD_TOKEN_MLD_SNOOP_INTFS,
              mcastBrgIfName, MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
        }
        else
        {
            removeIfNameInMcpdConf(MCPD_TOKEN_IGMP_SNOOP_INTFS,
              mcastBrgIfName, MCPD_CONF_FILE);
#ifdef SUPPORT_MLD
            removeIfNameInMcpdConf(MCPD_TOKEN_MLD_SNOOP_INTFS,
              mcastBrgIfName, MCPD_CONF_FILE);
#endif /* SUPPORT_MLD */
        }
#endif /* OMCISAL_MCAST_1 */
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_reloadMcastCtrl
*  PURPOSE:   Reload an external IGMP/MLD snooping process.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function implements two approaches of updating the MCPD
*      configuration and reloading MCPD.
*      - Send the update/reload request to sysmgmt.
*      - Update/upload directly.
*****************************************************************************/
CmsRet owapi_rut_reloadMcastCtrl(void)
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(OMCISAL_MCAST_1)
    ret = cms_reloadMcastCtrl();
#elif defined(OMCISAL_MCAST_2)
    ret = base_reloadMcastCtrl();
#endif /* OMCISAL_MCAST_1 */

    return ret;
}

#endif /* OMCISAL_MCAST_1 || OMCISAL_MCAST_2 */
