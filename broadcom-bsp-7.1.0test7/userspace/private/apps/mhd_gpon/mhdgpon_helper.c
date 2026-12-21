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

/* HTTP daemon related helper functions. */


/* Include Files. */

#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <microhttpd.h>
#include "cgi_omci.h"
#include "cms_log.h"
#include "cms_strconv.h"
#include "mhdgpon.h"
#include "mhdgpon_helper.h"


/* Private Constants and Types. */

/*
 * The code inside POST_DEV_DEBUG writes the uploaded data to a file on
 * the server.
 */
#undef POST_DEV_DEBUG

typedef struct
{
    char *ext;
    char *filetype;
} FileExtensions;


/* Macro API definitions. */


/* Private Function Prototypes. */

static int setupConnInfo(struct MHD_Connection *connection,
  const char *method, void **con_cls);
static int procGetMethod(void *cls, struct MHD_Connection *connection,
  const char *url, void **con_cls);
enum MHD_Result iteratePost(void *coninfo_cls, enum MHD_ValueKind kind,
  const char *key, const char *filename, const char *content_type,
  const char *transfer_encoding, const char *data, uint64_t off,
  size_t size);
static int postProcStart(struct MHD_Connection *connection, char *url,
  void **conCls);
static int postProcEnd(struct MHD_Connection *connection, char *url,
  void **conCls);


/* Private Variables. */

static FileExtensions extensions[] =
{
    {"gif", "image/gif" },
    {"jpg", "image/jpeg"},
    {"jpeg","image/jpeg"},
    {"png", "image/png" },
    {"zip", "image/zip" },
    {"gz",  "image/gz"  },
    {"tar", "image/tar" },
    {"htm", "text/html" },
    {"html","text/html" },
    {"css", "text/css" },
    {"js",  "application/javascript" },
    {0,0}
};

static char webRoot[MHD_BUFLEN_256] = "/webs";
static const char *errorPage =
  "<html><body>Something is wrong.</body></html>";
static const char *serverErrorPage =
  "<html><body>Invalid request.</body></html>";
static const char *completePage =
  "<html><body>The upload has been completed.</body></html>";
static const char* const postProcError =
  "<html><head><title>Error</title></head><body>Error processing POST data</body></html>";

/* Callback functions for GET/POST methods. */
static MhdGetCmdCallback mhdGetCmdCbFunc = NULL;
static MhdPostCmdCallback mhdPostCmdCbFunc = NULL;


/* Functions. */

void mhdGpon_setWebRoot(char *root)
{
    UINT32 srcLen = cmsUtl_strlen(root);

    if ((srcLen < MHD_BUFLEN_256) && (srcLen > 0))
    {
        cmsUtl_strcpy(webRoot, root);
    }
    else
    {
        bcmuLog_error("Invalid root, len=%d, max=%d",
          srcLen, MHD_BUFLEN_256);
    }
}

void mhdGpon_registerCbFuncs(MhdGetCmdCallback getCbFuncP,
  MhdPostCmdCallback postCbFuncP)
{
    mhdGetCmdCbFunc = getCbFuncP;
    mhdPostCmdCbFunc = postCbFuncP;
}

static int setupConnInfo(struct MHD_Connection *connection,
  const char *method, void **con_cls)
{
    MhdGponConnInfo *conInfoP;

    conInfoP = malloc(sizeof(MhdGponConnInfo));

    if (NULL == conInfoP)
    {
        return MHD_NO;
    }

    memset(conInfoP, 0x0, sizeof(MhdGponConnInfo));

    if (0 == strcmp(method, "POST"))
    {
        conInfoP->postprocessor = MHD_create_post_processor(connection,
          POSTBUFFERSIZE, iteratePost, (void*)conInfoP);
        if (NULL == conInfoP->postprocessor)
        {
            free(conInfoP);
            return MHD_NO;
        }

        conInfoP->connectiontype = POST;
    }
    else
    {
        conInfoP->connectiontype = GET;
    }

    *con_cls = (void*)conInfoP;

    return MHD_YES;
}

int mhdGpon_sendPage(struct MHD_Connection *connection, const char *page,
  UINT32 responseCode)
{
    int ret;
    struct MHD_Response *response;

    response = MHD_create_response_from_buffer(strlen(page),
      (void*)page, MHD_RESPMEM_MUST_COPY);

    if (!response)
    {
        return MHD_NO;
    }

    ret = MHD_queue_response(connection, responseCode, response);

    MHD_destroy_response(response);

    return ret;
}

int mhdGpon_sendPageFromFd(struct MHD_Connection *connection,
  const char *type, size_t size, int fd)
{
    int ret;
    struct MHD_Response *response;

    response = MHD_create_response_from_fd_at_offset64(size, fd, 0);

    if (!response)
    {
        return MHD_NO;
    }

    if (MHD_NO == MHD_add_response_header(response, "Content-Type", type))
    {
        MHD_destroy_response(response);
        return MHD_NO;
    }

    ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);

    return ret;
}

int mhdGpon_sendDefaultPage(struct MHD_Connection *connection, char *url)
{
    int i = 0;
    int len = 0;
    int fd = 0;
    char page[MHD_BUFLEN_512] = {0};
    char path[MHD_BUFLEN_256] = {0};
    char *ptr = NULL;
    struct stat sbuf;

    /* Redirect default page to gpon_main.html. */
    if (url[0] == '/' && url[1] == '\0')
    {
        cmsUtl_strcpy(url, "/gpon_main.html");
    }

    if (strstr(url, "..") != NULL)
    {
        bcmuLog_error("rejecting url with traversal sequence: %.256s", url);
        return mhdGpon_sendPage(connection, errorPage, MHD_HTTP_BAD_REQUEST);
    }

    /* Look for extension. */
    ptr = strchr(url, '.');

    if (ptr == NULL)
    {
        return mhdGpon_sendPage(connection, errorPage, MHD_HTTP_NOT_FOUND);
    }

    ptr++;

    for (i = 0; extensions[i].ext != 0; i++)
    {
        len = cmsUtl_strlen(extensions[i].ext);
        if (!cmsUtl_strncmp(ptr, extensions[i].ext, len) && ptr[len] == '\0')
        {
            break;
        }
    }

    if (extensions[i].ext != 0)
    {
        cmsUtl_strcpy(path, webRoot);
        if ((strlen(path) + strlen(url)) < MHD_BUFLEN_256)
        {
            strcat(path, url);
        }
        else
        {
            bcmuLog_error("url %s too long\n", url);
            return mhdGpon_sendPage(connection, errorPage,
              MHD_HTTP_INTERNAL_SERVER_ERROR);
        }

        fd = open(path, O_RDONLY);

        if (fd < 0)
        {
            bcmuLog_error("Cannot open file %s\n", path);
            snprintf(page, sizeof(page),
              "<html><body>Cannot open requested file!</body></html>");
            return mhdGpon_sendPage(connection, page,
              MHD_HTTP_INTERNAL_SERVER_ERROR);
        }

        if (fstat(fd, &sbuf) != 0)
        {
            close(fd);
            bcmuLog_error("Cannot fstat file %s\n", path);
            snprintf(page, sizeof(page),
              "<html><body>Cannot fstat requested file!</body></html>");
            return mhdGpon_sendPage(connection, page,
              MHD_HTTP_INTERNAL_SERVER_ERROR);
        }

        return mhdGpon_sendPageFromFd(connection,
          extensions[i].filetype, sbuf.st_size, fd);
    }

    return mhdGpon_sendPage(connection, errorPage,
      MHD_HTTP_INTERNAL_SERVER_ERROR);
}

int mhdGpon_sendPageFromFile(struct MHD_Connection *connection,
  char *fileName)
{
    int fd;
    int ret;
    ssize_t readBytes;
    struct stat buf;
    struct MHD_Response *response;
    char *pageBuf = NULL;

    fd = open(fileName, O_RDONLY);
    if (fd < 0)
    {
        bcmuLog_error("Failed to open file %s: %s\n",
          fileName, strerror(errno));
        return -1;
    }

    ret = fstat(fd, &buf);
    if (ret != 0)
    {
        bcmuLog_error("fstat() failed: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    pageBuf = cmsMem_alloc(buf.st_size + MHD_BUFLEN_1024, ALLOC_ZEROIZE);
    if (pageBuf == NULL)
    {
        bcmuLog_error("cmsMem_alloc(%d) failed", buf.st_size + MHD_BUFLEN_1024);
        close(fd);
        return -1;
    }

    readBytes = read(fd, pageBuf, buf.st_size);
    if(readBytes > 0)
    {
        pageBuf[readBytes] = '\0';
        bcmuLog_debug("read %ld, fstat %ld", readBytes, buf.st_size);
    }
    else
    {
        bcmuLog_debug("read fail");
        close(fd);
        cmsMem_free(pageBuf);
        return -1;
    }

    response = MHD_create_response_from_buffer(strlen(pageBuf),
      (void*)pageBuf, MHD_RESPMEM_MUST_COPY);

    ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);
    cmsMem_free(pageBuf);

    close(fd);

    return ret;
}

static int procGetMethod(void *cls, struct MHD_Connection *connection,
  const char *url, void **con_cls)
{
    (void)cls;                /* Unused. Silent compiler warning. */
    (void)con_cls;            /* Unused. Silent compiler warning. */
    char urlLocal[MHD_BUFLEN_1024 * 2] = {0};
    int ret = MHD_YES;

    cmsUtl_strncpy(urlLocal, url, sizeof(urlLocal));
    if (mhdGetCmdCbFunc != NULL)
    {
        /* Move one byte to skip '/'. */
        ret = mhdGetCmdCbFunc(connection, &urlLocal[1]);
    }

    /* No specific command handler. */
    if ((mhdGetCmdCbFunc == NULL) || (ret < 0))
    {
        bcmuLog_debug("Empty mhdGetCmdCbFunc=%p or ret=%d",
          mhdGetCmdCbFunc, ret);
        ret = mhdGpon_sendDefaultPage(connection, urlLocal);
    }

    return ret;
}

static int postProcStart(struct MHD_Connection *connection, char *url,
  void **conCls)
{
    int ret = MHD_YES;

    bcmuLog_debug("");

    if (mhdPostCmdCbFunc != NULL)
    {
        /* Move one byte to skip '/'. */
        ret = mhdPostCmdCbFunc(connection, &url[1], conCls, MHD_POST_START);
    }

    /* No specific command handler. */
    if ((mhdPostCmdCbFunc == NULL) || (ret < 0))
    {
        bcmuLog_debug("Empty mhdPostCmdCbFunc=%p or ret=%d",
          mhdPostCmdCbFunc, ret);
        ret = mhdGpon_sendDefaultPage(connection, url);
    }

    return ret;
}

static int postProcEnd(struct MHD_Connection *connection, char *url,
  void **conCls)
{
    int ret = MHD_YES;

    bcmuLog_debug("");

    if (mhdPostCmdCbFunc != NULL)
    {
        /* Move one byte to skip '/'. */
        ret = mhdPostCmdCbFunc(connection, &url[1], conCls, MHD_POST_END);
    }

    return ret;
}

static int procPostMethod(void *cls, struct MHD_Connection *connection,
  const char *url, const char *uploadData, size_t *uploadDataSize,
  void **con_cls)
{
    (void)cls;               /* Unused. Silent compiler warning. */

    int ret = MHD_YES;
    MhdGponConnInfo *conInfoP = *con_cls;
    char urlLocal[MHD_BUFLEN_1024 * 2] = {0};

    bcmuLog_debug("POST: url=%s\n", url);

    cmsUtl_strncpy(urlLocal, url, sizeof(urlLocal));

    /* Check if this is the first procPostMethod() is called. */
    if (conInfoP->postProcStarted != TRUE)
    {
        ret = postProcStart(connection, urlLocal, con_cls);
        if (ret == MHD_YES)
        {
            conInfoP->postProcStarted = TRUE;
        }
    }

    bcmuLog_debug("POST process: uploadDataSize=%u, answercode=%d, "
      "answerstring=%s",
      *uploadDataSize, conInfoP->answercode, conInfoP->answerstring);

    if (*uploadDataSize != 0)
    {
        /* Upload not yet done */
        if (0 != conInfoP->answercode)
        {
            /* we already know the answer, skip rest of upload */
            *uploadDataSize = 0;
            return MHD_YES;
        }

        if (MHD_YES != MHD_post_process(conInfoP->postprocessor, uploadData,
          *uploadDataSize))
        {
            conInfoP->answerstring = postProcError;
            conInfoP->answercode = MHD_HTTP_INTERNAL_SERVER_ERROR;
        }

        *uploadDataSize = 0;
        return MHD_YES;
    }

    /* uploadDataSize = 0. Upload finished */
    if (conInfoP->postProcStarted == TRUE)
    {
        bcmuLog_debug("uploadFinished(total %u)\n",
          conInfoP->curDataLen);

#ifdef POST_DEV_DEBUG
        fclose(conInfoP->fp);
        conInfoP->fp = NULL;
#endif /* POST_DEV_DEBUG */
        postProcEnd(connection, urlLocal, con_cls);
        conInfoP->postProcStarted = FALSE;
    }

    if (0 == conInfoP->answercode)
    {
        /* No errors encountered, declare success */
        conInfoP->answerstring = completePage;
        conInfoP->answercode = MHD_HTTP_OK;
    }

    return mhdGpon_sendPage(connection, conInfoP->answerstring,
      conInfoP->answercode);
}

enum MHD_Result iteratePost(void *coninfo_cls, enum MHD_ValueKind kind,
  const char *key, const char *filename, const char *content_type,
  const char *transfer_encoding, const char *data, uint64_t off,
  size_t size)
{
    (void)kind;               /* Unused. Silent compiler warning. */
    (void)content_type;       /* Unused. Silent compiler warning. */
    (void)transfer_encoding;  /* Unused. Silent compiler warning. */
    //(void)off;                /* Unused. Silent compiler warning. */

    MhdGponConnInfo *conInfoP = coninfo_cls;
#ifdef POST_DEV_DEBUG
    FILE *fp;
#endif /* POST_DEV_DEBUG */

    bcmuLog_debug("iteratePost(size %d, key %s, filname %s, data %p, size %u)",
      size, key, filename, data, size);

    if (0 != cmsUtl_strcmp(key, "filename"))
    {
        conInfoP->answerstring = serverErrorPage;
        conInfoP->answercode = MHD_HTTP_BAD_REQUEST;
        return MHD_YES;
    }

#ifdef POST_DEV_DEBUG
    if (!conInfoP->fp)
    {
        if (0 != conInfoP->answercode) /* something went wrong */
        {
            return MHD_YES;
        }

        if (NULL != (fp = fopen(filename, "rb")))
        {
            fclose(fp);
            conInfoP->answerstring = serverErrorPage;
            conInfoP->answercode = MHD_HTTP_FORBIDDEN;
            return MHD_YES;
        }
        /* NOTE: This is technically a race with the 'fopen()' above,
         but there is no easy fix, short of moving to open(O_EXCL)
         instead of using fopen(). For the example, we do not care. */
        conInfoP->fp = fopen(filename, "ab");
        if (!conInfoP->fp)
        {
            conInfoP->answerstring = serverErrorPage;
            conInfoP->answercode = MHD_HTTP_INTERNAL_SERVER_ERROR;
            return MHD_YES;
        }
    }
#endif /* POST_DEV_DEBUG */

    if (size > 0)
    {
        bcmuLog_debug("iteratePost(off %"PRIu64", size %u, total %u)\n",
          off, size, conInfoP->curDataLen);

        if (conInfoP->postCbFunc == NULL)
        {
            conInfoP->answerstring = "<html><body>Invalid request.</body></html>";
            conInfoP->answercode = MHD_HTTP_INTERNAL_SERVER_ERROR;
            return MHD_YES;
        }

        conInfoP->postCbFunc(conInfoP, (UINT8*)data, size);

#ifdef POST_DEV_DEBUG
        if (! fwrite(data, sizeof(char), size, conInfoP->fp))
        {
            conInfoP->answerstring = serverErrorPage;
            conInfoP->answercode = MHD_HTTP_INTERNAL_SERVER_ERROR;
            return MHD_YES;
        }
#endif /* POST_DEV_DEBUG */
    }

    return MHD_YES;
}

enum MHD_Result mhdGpon_answerToConnection(void *cls, struct MHD_Connection *connection,
  const char *url, const char *method, const char *version,
  const char *upload_data, size_t *upload_data_size, void **con_cls)
{
    (void)version;           /* Unused. Silent compiler warning. */

    enum MHD_Result ret = MHD_YES;

    if (NULL == *con_cls)
    {
        /* First call, setup data structures for connection info. */
        ret = setupConnInfo(connection, method, con_cls);
        return ret;
    }

    bcmuLog_debug("url=%s", url);

    if (0 == strcmp(method, "GET"))
    {
        ret = procGetMethod(cls, connection, url, con_cls);
    }
    else if (0 == strcmp(method, "POST"))
    {
        ret = procPostMethod(cls, connection, url, upload_data,
          upload_data_size, con_cls);
    }

    return ret;
}

void mhdGpon_requestCompleted(void *cls, struct MHD_Connection *connection,
  void **con_cls, enum MHD_RequestTerminationCode toe)
{
    (void)cls;         /* Unused. Silent compiler warning. */
    (void)connection;  /* Unused. Silent compiler warning. */
    (void)toe;         /* Unused. Silent compiler warning. */

    MhdGponConnInfo *conInfoP = *con_cls;

    if (NULL == conInfoP)
    {
        return;
    }

    if (conInfoP->connectiontype == POST)
    {
        if (NULL != conInfoP->postprocessor)
        {
            MHD_destroy_post_processor(conInfoP->postprocessor);
        }
    }

    free(conInfoP);
    *con_cls = NULL;
}
