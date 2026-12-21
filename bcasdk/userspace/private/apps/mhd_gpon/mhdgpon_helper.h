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

/* Header file for MHD integration related definitions. */

#ifndef __MHDGPON_HELPER_H__
#define __MHDGPON_HELPER_H__


/* Include Files. */

#include "mhdgpon.h"

#define POSTBUFFERSIZE      MHD_BUFLEN_512
#define MAXNAMESIZE         20
#define MAXANSWERSIZE       MHD_BUFLEN_512

#define MHD_BUFLEN_4        4
#define MHD_BUFLEN_16       16
#define MHD_BUFLEN_32       32
#define MHD_BUFLEN_64       64
#define MHD_BUFLEN_128      128
#define MHD_BUFLEN_256      256
#define MHD_BUFLEN_512      512
#define MHD_BUFLEN_1024     1024

#define MHD_CMD_NAME_LEN    64

enum ConnectionType
{
    GET = 0,
    POST = 1
};

typedef enum
{
    MHD_POST_START = 0,
    MHD_POST_END = 1
} MhdPostMode;

/* Command handler related definitions. */

typedef int (*MhdGetCmdHandler)(struct MHD_Connection *connection);
typedef int (*MhdPostCmdHandler)(struct MHD_Connection *connection,
  void **conCls, MhdPostMode mode);

typedef int (*MhdGetCmdCallback)(struct MHD_Connection *connection,
  const char *url);
typedef int (*MhdPostCmdCallback)(struct MHD_Connection *connection,
  const char *url, void **conCls, MhdPostMode mode);

typedef struct
{
   char cmdName[MHD_CMD_NAME_LEN];
   MhdGetCmdHandler cmdHandler;
} MhdGetCmdInfo;

typedef struct
{
   char cmdName[MHD_CMD_NAME_LEN];
   MhdPostCmdHandler cmdHandler;
} MhdPostCmdInfo;

/* POST method callback handler related definitions. */

struct MhdGponConnInfo;

typedef int (*IteratePostCallback)(struct MhdGponConnInfo *conInfoP,
  UINT8 *data, size_t size);

/* Information per connection. */
typedef struct MhdGponConnInfo
{
    enum ConnectionType connectiontype;

    /* Handle to the POST processing state. */
    struct MHD_PostProcessor *postprocessor;

    UBOOL8 postProcStarted;

    /* content length. */
    UINT32 contentLen;

    /* File handle where we write uploaded data. */
    FILE *fp;

    /* Pointer to the buffer that stores currently uploaded data. */
    UINT8 *uploadDataP;

    /* Currently accumulated uploaded data size. */
    UINT32 curDataLen;

    /* HTTP response body we will return, NULL if not yet known. */
    const char *answerstring;

    /* HTTP status code we will return, 0 for undecided. */
    unsigned int answercode;

    /* iterate post calback function. */
    IteratePostCallback postCbFunc;
} MhdGponConnInfo;


/* Function Prototypes. */

void mhdGpon_setWebRoot(char *root);
void mhdGpon_registerCbFuncs(MhdGetCmdCallback getCbFuncP,
  MhdPostCmdCallback postCbFuncP);

enum MHD_Result mhdGpon_answerToConnection(void *cls, struct MHD_Connection *connection,
  const char *url, const char *method, const char *version,
  const char *uploadData, size_t *uploadDataSize, void **conCls);
void mhdGpon_requestCompleted(void *cls, struct MHD_Connection *connection,
  void **conCls, enum MHD_RequestTerminationCode toe);

int mhdGpon_sendPage(struct MHD_Connection *connection, const char *page,
  UINT32 responseCode);
int mhdGpon_sendPageFromFd(struct MHD_Connection *connection,
  const char *type, size_t size, int fd);
int mhdGpon_sendPageFromFile(struct MHD_Connection *connection,
  char *fileName);
int mhdGpon_sendDefaultPage(struct MHD_Connection *connection, char *url);


#endif /* __MHDGPON_HELPER_H__ */
