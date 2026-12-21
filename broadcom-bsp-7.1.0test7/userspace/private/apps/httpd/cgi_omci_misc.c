/***********************************************************************
 *
 *  Copyright (c) 2008-2010  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#ifdef DMP_X_ITU_ORG_GPON_1 /* aka SUPPORT_OMCI */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/stat.h>

#include "cms.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "cms_phl.h"
#include "httpd.h"
#include "cgi_main.h"
#include "cgi_omci.h"


extern CmsRet upLoadImage(FILE *stream, UINT32 content_len, int upload_type,
  char **imageBufPtrPtr, UINT32 *imageLen, UBOOL8 flashB);


/* Functions. */

static UINT32 fillSetParms(char *query, omciQueryKeys *queryKeys)
{
    UINT32 idx;
    char param[BUFLEN_16] = {0};
    UINT32 paramNum = 0;
    CGI_STATUS ret;

    for (idx = 0; idx < NUM_ATTRS_MAX; idx++)
    {
        snprintf(param, sizeof(param), "param%d", idx + 1);
        ret = cgiGetValueByName(query, param, queryKeys->params[idx].data);
        if (ret == CGI_STS_OK)
        {
            paramNum++;
        }
    }

    return paramNum;
}

static UINT32 fillCreateParms(char *query, omciQueryKeys *queryKeys)
{
    UINT32 idx;
    char param[BUFLEN_16] = {0};
    UINT32 paramNum = 0;
    CGI_STATUS ret;

    /* Unlike fillSetParms(), fillCreateParms() has the configurable meId field. */
    for (idx = 0; idx <= NUM_ATTRS_MAX; idx++)
    {
        snprintf(param, sizeof(param), "param%d", idx);
        ret = cgiGetValueByName(query, param, queryKeys->params[idx].data);
        if (ret == CGI_STS_OK)
        {
            paramNum++;
        }
    }

    return paramNum;
}

UBOOL8 getOmciRawMode(void)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *omciSys = NULL;
    UBOOL8 omciRawEnable = FALSE;

    if (cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&omciSys) != CMSRET_SUCCESS)
    {
        cmsLog_error("get of OMCI system object failed");
    }
    else
    {
        omciRawEnable = omciSys->omciRawEnable;
        cmsObj_free((void**)&omciSys);
    }

    return omciRawEnable;
}

UBOOL8 cgiOmci_isExtMsgSetOn(void)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    BcmOmciConfigSystemObject *omciSys = NULL;
    UBOOL8 extMsgOn = FALSE;

    if (cmsObj_get(MDMOID_BCM_OMCI_CONFIG_SYSTEM, &iidStack, 0,
      (void*)&omciSys) == CMSRET_SUCCESS)
    {
        if (omciSys->extMsgSetEnable == TRUE)
        {
            extMsgOn = TRUE;
        }
        cmsObj_free((void**)&omciSys);
    }
    else
    {
        cmsLog_error("get of OMCI system object failed");
    }

    return extMsgOn;
}

// Main entry for OMCI create web page
void cgiOmciCreateWrap(char *query, FILE *fs)
{
   omciQueryKeys queryKeys;

   memset(&queryKeys, 0x0, sizeof(queryKeys));
   cgiGetValueByName(query, "selAction", queryKeys.action);
   cgiGetValueByName(query, "selObject", queryKeys.object);
   queryKeys.paramNum = fillCreateParms(query, &queryKeys);

   cgiOmciCreate(&queryKeys, fs);
}

// Main entry for OMCI config web page
void cgiOmciCfgWrap(char *query, FILE *fs)
{
   omciQueryKeys queryKeys;

   memset(&queryKeys, 0x0, sizeof(queryKeys));
   cgiGetValueByName(query, "selAction", queryKeys.action);
   cgiGetValueByName(query, "selObject", queryKeys.object);
   if (cmsUtl_strcmp(queryKeys.action, "meset") == 0)
   {
      queryKeys.paramNum = fillSetParms(query, &queryKeys);
   }

   cgiOmciCfg(&queryKeys, fs);
}

int cgiOmciDownloadPre(FILE *stream, int downloadLen)
{
   char pathBuf[BUFLEN_1024] = {0};

   if (downloadLen <= 0)
   {
      cmsLog_error("Invalid downloadLen=%d", downloadLen);
      return -1;
   }

   CmsRet status = upLoadImage(stream, downloadLen, WEB_UPLOAD_IMAGE,
     &dlImage, &dlImageLen, 0);

   if (status != CMSRET_SUCCESS)
   {
      cmsLog_debug("freeing image buffer %p", dlImage);
      CMSMEM_FREE_BUF_AND_NULL_PTR(dlImage);
   }

   /*
    * this web page will tell the user whether we successfully uploaded
    * the image file.  The user will still have to wait a few minutes for
    * the writing of the flash and reboot.
    */
   cmsLog_debug("sending back upload status");
   makePathToWebPage(pathBuf, sizeof(pathBuf), "uploadinfo.html");
   do_ej(pathBuf, stream);

   if (status == CMSRET_SUCCESS)
   {
      glbStsFlag = WEB_STS_OMCI_DOWNLOAD;
      return WEB_STS_OK;
   }
   else
   {
      return WEB_STS_ERROR;
   }
}

void cgiOmciRawWrap(char *query, FILE * fs)
{
    if (getOmciRawMode() == FALSE)
    {
        cmsLog_notice("Cannot accept OMCI raw messages since this feature is not enabled");
        return;
    }

    cgiOmciRaw(query, fs);
}

// Main entry for OMCI get next web page
void cgiOmciGetNextWrap(char *query, FILE *fs)
{
   omciQueryKeys queryKeys;

   memset(&queryKeys, 0x0, sizeof(queryKeys));
   cgiGetValueByName(query, "selAction", queryKeys.action);
   cgiGetValueByName(query, "selObject", queryKeys.object);

   cgiOmciGetNext(&queryKeys, fs);
}

#endif   //DMP_X_ITU_ORG_GPON_1
