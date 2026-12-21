/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:gpon

   Copyright (c) 2019 Broadcom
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

/* MHD_GPON command handlers. */


/* Include Files. */

#include <errno.h>
#include <string.h>
#include <microhttpd.h>
#include "cgi_omci.h"
#include "mhdgpon.h"
#include "mhdgpon_helper.h"
#include "cms_hexbinary.h"
#include "cms_log.h"
#include "cms_strconv.h"
#include "omciutl_misc.h"
#include "mhdgpon_cmds.h"


/* Private Constants and Types. */

#define OMCI_PAGE_FILE_NAME "/tmp/omci.html"

/*
 * Maximum firmware image size accepted via the /downloadomci endpoint.
 * This guards against heap exhaustion from an attacker-supplied
 * Content-Length header. Increase this constant if future images
 * legitimately exceed this limit.
 */
#define MHD_GPON_MAX_DL_IMAGE_SIZE  (64 * 1024 * 1024)


/* Macro API definitions. */


/* Private Function Prototypes. */

static int mhdGpon_omciRaw(struct MHD_Connection *connection);
static void mhdGpon_omciRawReq(char *buf);
static void mhdGpon_omciRawRsp(struct MHD_Connection *connection);
static int mhdGpon_omciCfg(struct MHD_Connection *connection);
static int mhdGpon_omciCreate(struct MHD_Connection *connection);
static int mhdGpon_omciGetNext(struct MHD_Connection *connection);
static int mhdGpon_omciDownload(struct MHD_Connection *connection,
  void **conCls, MhdPostMode mode);
static int mhdGpon_omciDownloadStart(struct MHD_Connection *connection,
  void **conCls);
static int mhdGpon_omciDownloadIterate(struct MhdGponConnInfo *conInfoP,
  UINT8 *data, size_t size);
static int mhdGpon_omciDownloadEnd(struct MHD_Connection *connection,
  void **conCls);


/* Private Variables. */

static MhdGetCmdInfo mhdGponGetCommands[] =
{
   {
      "omciraw", mhdGpon_omciRaw
   },
   {
      "omcicfg", mhdGpon_omciCfg
   },
   {
      "omcicreate", mhdGpon_omciCreate
   },
   {
      "omcigetnext", mhdGpon_omciGetNext
   }
};

static MhdPostCmdInfo mhdGponPostCommands[] =
{
   {
      "downloadomci", mhdGpon_omciDownload
   }
};


/* Functions. */

void mhdGpon_initCmdHandler(void)
{
    mhdGpon_registerCbFuncs(mhdGpon_getCmdHandler, mhdGpon_postCmdHandler);
}

int mhdGpon_getCmdHandler(struct MHD_Connection *connection,
  const char *url)
{
   int ret = -1;
   UINT32 idx = 0;
   UINT32 cmdNum = sizeof(mhdGponGetCommands)/sizeof(MhdGetCmdInfo);

   for (idx = 0; idx < cmdNum; idx++)
   {
      if (cmsUtl_strncmp(url, mhdGponGetCommands[idx].cmdName,
        strlen(mhdGponGetCommands[idx].cmdName)) == 0)
      {
         ret = (*mhdGponGetCommands[idx].cmdHandler)(connection);
         break;
      }
   }

   /* -1, MHD_NO, or MHD_YES. */
   return ret;
}

int mhdGpon_postCmdHandler(struct MHD_Connection *connection,
  const char *url, void **conCls, MhdPostMode mode)
{
   int ret = -1;
   UINT32 idx = 0;
   UINT32 cmdNum = sizeof(mhdGponPostCommands)/sizeof(MhdPostCmdInfo);

   for (idx = 0; idx < cmdNum; idx++)
   {
      if (cmsUtl_strncmp(url, mhdGponPostCommands[idx].cmdName,
        strlen(mhdGponPostCommands[idx].cmdName)) == 0)
      {
         ret = (*mhdGponPostCommands[idx].cmdHandler)(connection, conCls, mode);
         break;
      }
   }

   /* -1, MHD_NO, or MHD_YES. */
   return ret;
}

static int mhdGpon_omciRaw(struct MHD_Connection *connection)
{
    char *hdr;

    hdr = (char*)MHD_lookup_connection_value(connection,
      MHD_GET_ARGUMENT_KIND, "send");
    if (hdr != NULL)
    {
        bcmuLog_debug("hdr=%s", hdr);
        mhdGpon_omciRawReq(hdr);
    }

    mhdGpon_omciRawRsp(connection);
    return MHD_YES;
}

static void mhdGpon_omciRawReq(char *buf)
{
    UINT8 *msg = NULL;
    UINT32 bsize;

    if (CMSRET_SUCCESS == cmsUtl_hexStringToBinaryBuf(buf, &msg, &bsize))
    {
        if ((bsize >= OMCI_PACKET_A_HDR_SIZE) && (bsize <= sizeof(omciPacket)))
        {
            if (cgiOmci_sendRawToOmcid(msg, bsize) != CMSRET_SUCCESS)
                bcmuLog_error("mhdGpon_omciRawReq: sendRawToOmcid rejected frame");
        }
    }
    CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
}

static void mhdGpon_omciRawRsp(struct MHD_Connection *connection)
{
    char *page = NULL;

    cgiOmci_convertOmciRowsToHexString(&page);
    if (page != NULL)
    {
        bcmuLog_debug("page=%s", page);
        mhdGpon_sendPage(connection, page, MHD_HTTP_OK);
        CMSMEM_FREE_BUF_AND_NULL_PTR(page);
    }
    else
    {
        bcmuLog_debug("page=NULL");
    }
}

static UINT32 getSetParms(struct MHD_Connection *connection,
  omciQueryKeys *queryKeys)
{
    UINT32 idx;
    char param[MHD_BUFLEN_16];
    UINT32 paramNum = 0;
    char *selParam;

    for (idx = 0; idx < 15; idx++)
    {
        snprintf(param, sizeof(param), "param%d", idx + 1);

        selParam = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, param);
        if (selParam != NULL)
        {
            paramNum++;
            bcmuLog_debug("paramNum=%d, selParam=%s", paramNum, selParam);
            if (strlen(selParam) < sizeof(queryKeys->params[idx].data))
            {
                snprintf(queryKeys->params[idx].data,
                  sizeof(queryKeys->params[idx].data),
                  "%s", selParam);
            }
            else
            {
                bcmuLog_error("selParam(%s) len exceeds max %d",
                  selParam, sizeof(queryKeys->params[idx].data));
            }
        }
    }

    return paramNum;
}

static UINT32 getCreateParms(struct MHD_Connection *connection,
  omciQueryKeys *queryKeys)
{
    UINT32 idx;
    char param[MHD_BUFLEN_16];
    UINT32 paramNum = 0;
    char *selParam;

    /* Unlike getSetParms(), getCreateParms() has the configurable meId field. */
    for (idx = 0; idx < 16; idx++)
    {
        snprintf(param, sizeof(param), "param%d", idx);

        selParam = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, param);
        if (selParam != NULL)
        {
            paramNum++;
            bcmuLog_debug("paramNum=%d, selParam=%s", paramNum, selParam);
            if (strlen(selParam) < sizeof(queryKeys->params[idx].data))
            {
                snprintf(queryKeys->params[idx].data,
                  sizeof(queryKeys->params[idx].data),
                  "%s", selParam);
            }
            else
            {
                bcmuLog_error("selParam(%s) len exceeds max %d",
                  selParam, sizeof(queryKeys->params[idx].data));
            }
        }
    }

    return paramNum;
}

static int mhdGpon_omciCfg(struct MHD_Connection *connection)
{
    int ret;
    char *selAction = NULL;
    char *selObject = NULL;
    omciQueryKeys queryKeys;
    FILE *fs = NULL;

    memset(&queryKeys, 0x0, sizeof(queryKeys));

    /* Check number of keys in the header. */
    ret = MHD_get_connection_values(connection,
      MHD_GET_ARGUMENT_KIND, NULL, NULL);
    if (ret != 0)
    {
        selAction = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selAction");
        if (selAction != NULL)
        {
            bcmuLog_debug("selAction=%s", selAction);
            cmsUtl_strncpy(queryKeys.action, selAction,
              sizeof(queryKeys.action));

            if (0 == strncmp(selAction, "meset", 5))
            {
                queryKeys.paramNum = getSetParms(connection, &queryKeys);
            }
        }

        selObject = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selObject");
        if (selObject != NULL)
        {
            bcmuLog_debug("selObject=%s", selObject);
            cmsUtl_strncpy(queryKeys.object, selObject,
              sizeof(queryKeys.object));
        }

        /* Write HTML content to a temporary file. */
        fs = fopen(OMCI_PAGE_FILE_NAME, "wb+");
        if (fs != NULL)
        {
            cgiOmciCfg(&queryKeys, fs);
            fclose(fs);
            ret = mhdGpon_sendPageFromFile(connection, OMCI_PAGE_FILE_NAME);
        }
        else
        {
            bcmuLog_error("fopen(%s) failed", OMCI_PAGE_FILE_NAME);
        }
    }

    return MHD_YES;
}

static int mhdGpon_omciCreate(struct MHD_Connection *connection)
{
    int ret;
    char *selAction = NULL;
    char *selObject = NULL;
    omciQueryKeys queryKeys;
    FILE *fs = NULL;

    memset(&queryKeys, 0x0, sizeof(queryKeys));

    /* Check number of keys in the header. */
    ret = MHD_get_connection_values(connection,
      MHD_GET_ARGUMENT_KIND, NULL, NULL);
    if (ret != 0)
    {
        selAction = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selAction");
        if (selAction != NULL)
        {
            bcmuLog_debug("selAction=%s", selAction);
            cmsUtl_strncpy(queryKeys.action, selAction,
              sizeof(queryKeys.action));
        }

        selObject = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selObject");
        if (selObject != NULL)
        {
            bcmuLog_debug("selObject=%s", selObject);
            cmsUtl_strncpy(queryKeys.object, selObject,
              sizeof(queryKeys.object));
        }

        queryKeys.paramNum = getCreateParms(connection, &queryKeys);

        /* Write HTML content to a temporary file. */
        fs = fopen(OMCI_PAGE_FILE_NAME, "wb+");
        if (fs != NULL)
        {
            cgiOmciCreate(&queryKeys, fs);
            fclose(fs);
            ret = mhdGpon_sendPageFromFile(connection, OMCI_PAGE_FILE_NAME);
        }
        else
        {
            bcmuLog_error("fopen(%s) failed", OMCI_PAGE_FILE_NAME);
        }
    }

    return MHD_YES;
}

static int mhdGpon_omciGetNext(struct MHD_Connection *connection)
{
    int ret;
    char *selAction = NULL;
    char *selObject = NULL;
    omciQueryKeys queryKeys;
    FILE *fs = NULL;

    memset(&queryKeys, 0x0, sizeof(queryKeys));

    /* Check number of keys in the header. */
    ret = MHD_get_connection_values(connection,
      MHD_GET_ARGUMENT_KIND, NULL, NULL);
    if (ret != 0)
    {
        selAction = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selAction");
        if (selAction != NULL)
        {
            bcmuLog_debug("selAction=%s", selAction);
            cmsUtl_strncpy(queryKeys.action, selAction,
              sizeof(queryKeys.action));
        }

        selObject = (char*)MHD_lookup_connection_value(connection,
          MHD_GET_ARGUMENT_KIND, "selObject");
        if (selObject != NULL)
        {
            bcmuLog_debug("selObject=%s", selObject);
            cmsUtl_strncpy(queryKeys.object, selObject,
              sizeof(queryKeys.object));
        }

        /* Write HTML content to a temporary file. */
        fs = fopen(OMCI_PAGE_FILE_NAME, "wb+");
        if (fs != NULL)
        {
            cgiOmciGetNext(&queryKeys, fs);
            fclose(fs);
            ret = mhdGpon_sendPageFromFile(connection, OMCI_PAGE_FILE_NAME);
        }
        else
        {
            bcmuLog_error("fopen(%s) failed", OMCI_PAGE_FILE_NAME);
        }
    }

    return MHD_YES;
}

static int mhdGpon_omciDownload(struct MHD_Connection *connection,
  void **conCls, MhdPostMode mode)
{
    if (mode == MHD_POST_START)
    {
        return mhdGpon_omciDownloadStart(connection, conCls);
    }
    else
    {
        return mhdGpon_omciDownloadEnd(connection, conCls);
    }
}

static int mhdGpon_omciDownloadStart(struct MHD_Connection *connection,
  void **conCls)
{
    char *clen = NULL;
    char *endp = NULL;
    long rs;
    MhdGponConnInfo *conInfoP = *conCls;

    clen = (char*)MHD_lookup_connection_value(connection,
      MHD_HEADER_KIND, MHD_HTTP_HEADER_CONTENT_LENGTH);
    if (clen == NULL)
    {
        bcmuLog_error("Missing Content-Length header");
        conInfoP->answercode   = MHD_HTTP_BAD_REQUEST;
        conInfoP->answerstring = "<html><body>Invalid request.</body></html>";
        return -1;
    }

    errno = 0;
    rs = strtol(clen, &endp, 10);
    if ((endp == clen) || (*endp != '\0') || (errno == ERANGE) ||
      (rs <= 0) || (rs > MHD_GPON_MAX_DL_IMAGE_SIZE))
    {
        bcmuLog_error("Invalid Content-Length '%s'", clen);
        conInfoP->answercode   = MHD_HTTP_BAD_REQUEST;
        conInfoP->answerstring = "<html><body>Invalid request.</body></html>";
        return -1;
    }

    conInfoP->contentLen = (UINT32)rs;
    conInfoP->postCbFunc = mhdGpon_omciDownloadIterate;
    conInfoP->curDataLen = 0;

    /* Allocate the buffer to store the uploaded data. */
    conInfoP->uploadDataP = cmsMem_alloc(conInfoP->contentLen, 0);
    if (conInfoP->uploadDataP == NULL)
    {
        bcmuLog_error("cmsMem_alloc(%u) failed", conInfoP->contentLen);
        conInfoP->postCbFunc   = NULL;
        conInfoP->answercode   = MHD_HTTP_INTERNAL_SERVER_ERROR;
        conInfoP->answerstring = "<html><body>Invalid request.</body></html>";
        return -1;
    }

    bcmuLog_debug("uploadDataP=%p, contentLen=%u",
      conInfoP->uploadDataP, conInfoP->contentLen);

    return MHD_YES;
}

static int mhdGpon_omciDownloadEnd(struct MHD_Connection *connection,
  void **conCls)
{
    (void)connection;           /* Unused. Silent compiler warning. */

    MhdGponConnInfo *conInfoP = *conCls;

    if (conInfoP->uploadDataP == NULL)
    {
        bcmuLog_error("mhdGpon_omciDownloadEnd: no upload buffer, aborting");
        return MHD_YES;
    }

    dlImage = (char*)conInfoP->uploadDataP;

    /* Use curDataLen instead of contentLen for the exact image size. */
    dlImageLen = conInfoP->curDataLen;

    bcmuLog_debug("dlImage=%p, dlImageLen=%u", dlImage, dlImageLen);

    /* Now download the image to OMCI. */
    cgiOmciDownloadPost();

    /*
     * conInfoP->uploadDataP is freed in the cgi_gpon lib, after mhd_gpon
     * receives OMCI_MSG_TYPE_ENDSOFTWAREDOWNLOAD response from OMCID.
     */

    return MHD_YES;
}

static int mhdGpon_omciDownloadIterate(struct MhdGponConnInfo *conInfoP,
  UINT8 *data, size_t size)
{
    UINT32 availLen = (conInfoP->contentLen <= conInfoP->curDataLen) ?
      0 : (conInfoP->contentLen - conInfoP->curDataLen);

    fprintf(stderr, ".");

    bcmuLog_debug("contentLen=%u, curDataLen=%u, availLen=%u, size=%zu",
      conInfoP->contentLen, conInfoP->curDataLen, availLen, size);

    if (size > availLen)
    {
        bcmuLog_error("Buffer overflow, contentLen=%u, "
          "curDataLen=%u, size=%zu",
          conInfoP->contentLen, conInfoP->curDataLen, size);
    }
    else
    {
        /* Copy the data to uploadDataP buffer. */
        (void)memcpy_s((conInfoP->uploadDataP + conInfoP->curDataLen),
          availLen, data, size);
        conInfoP->curDataLen += size;
    }

    return MHD_YES;
}
