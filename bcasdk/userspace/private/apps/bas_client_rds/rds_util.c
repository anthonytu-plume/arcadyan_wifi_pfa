/*****************************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
 ****************************************************************************/

#define _GNU_SOURCE

#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>

#include "number_defs.h"
#include "bas_debug_log.h"
#include "bas_client_rds.h"


typedef struct
{
    unsigned int rspLen;
    char rsp[RDS_RSP_LEN_MAX + 1];
} RemoteDebugCtl;

#define setFdNonBlockingMode(_fd) \
{ \
    int flags = 0; \
    flags = fcntl((_fd), F_GETFL); \
    if (flags < 0) \
    { \
        BAS_LOG_ERROR(("fcntl F_GETFL failed, flags=%d", flags)); \
    } \
    else \
    { \
        flags = fcntl((_fd), F_SETFL, flags | O_NONBLOCK); \
        if (flags < 0) \
        { \
            BAS_LOG_ERROR(("fcntl F_SETFL failed, flags=%d", flags)); \
        } \
    } \
}

#define setPipeSize(_fd, _sz) \
{ \
    long pipeSize; \
    int ret;  \
 \
    pipeSize = (long)fcntl((_fd), F_GETPIPE_SZ); \
    if (pipeSize == -1) \
    { \
        BAS_LOG_ERROR(("get pipe size failed.")); \
    } \
 \
    BAS_LOG_MSG(("default pipe size: %ld\n", pipeSize)); \
 \
    ret = fcntl((_fd), F_SETPIPE_SZ, (_sz)); \
    if (ret < 0)  \
    { \
        BAS_LOG_ERROR(("set pipe size failed.")); \
    } \
 \
    pipeSize = (long)fcntl((_fd), F_GETPIPE_SZ); \
    if (pipeSize == -1)  \
    { \
        BAS_LOG_ERROR(("get pipe size failed.")); \
    } \
    BAS_LOG_MSG(("new pipe size: %ld\n", pipeSize)); \
}


static int createPipe(void);
static void flushPipe(void);
static int readResult(void);


/* fd0 is for reading, fd1 is for writing. */
static int rdsPipeFds[2];
static int rdsOldStdout = 0;
static RemoteDebugCtl rdsCtrlBlock;


// Create pipe, use the pipe for command output
static int createPipe(void)
{
    int fd;

    if (pipe(rdsPipeFds) == -1)
    {
        BAS_LOG_ERROR(("pipe() failed\n"));
        return -1;
    }

    // Set to non-blocking mode.
    setFdNonBlockingMode(rdsPipeFds[0]);
    setFdNonBlockingMode(rdsPipeFds[1]);

    // Set pipe size.
    setPipeSize(rdsPipeFds[0], RDS_PIPE_SZ_MAX);
    setPipeSize(rdsPipeFds[1], RDS_PIPE_SZ_MAX);

    fd = dup2(STDOUT_FILENO, rdsOldStdout);
    fd = (fd == -1) ? fd : dup2(rdsPipeFds[1], STDOUT_FILENO);
    if (fd == -1)
    {
        BAS_LOG_ERROR(("dup2() failed\n"));
        close(rdsPipeFds[0]);
        close(rdsPipeFds[1]);
        return -1;
    }

    return 0;
}

// Flush the pipe
static void flushPipe(void)
{
    int r = 0;
    while (1)
    {
        r = read(rdsPipeFds[0], &rdsCtrlBlock.rsp, RDS_RSP_LEN_MAX);
        if (r <= 0)
        {
            break;
        }
    }
}

// Copy the response to rdsCtrlBlock
static int readResult(void)
{
    int r = 0;
    int total = 0;

    while (1)
    {
        r = read(rdsPipeFds[0], &rdsCtrlBlock.rsp[total],
          (RDS_RSP_LEN_MAX - total));
        if (r > 0)
        {
            total += r;
            if (total > RDS_RSP_LEN_MAX)
            {
                total = RDS_RSP_LEN_MAX;
                break;
            }
        }
        else
        {
            break;
        }
    }

    if ((total == 0) || (r < 0))
    {
        BAS_LOG_ERROR(("read() failed"));
        total = 0;
    }

    rdsCtrlBlock.rsp[total] = '\0';
    rdsCtrlBlock.rspLen = total;
    BAS_LOG_MSG(("\n%s\n", rdsCtrlBlock.rsp));

    return total;
}

// Execute the command
rdsRetCode rdsUtil_procCmd(char *cmd, char **rsp)
{
    rdsRetCode ret = RDSRET_UNKNOWN_ERR;
    char *handler = rdsUtil_lookupCmd(cmd);
    int rc;

    *rsp = NULL;

    if (handler == NULL)
    {
        BAS_LOG_ERROR(("Command not found"));
        ret = RDSRET_CMD_NOT_FOUND;
        goto out1;
    }

    if (createPipe() < 0)
    {
        BAS_LOG_ERROR(("createPipe() failed"));
        ret = RDSRET_CMD_EXEC_FAIL;
        goto out1;
    }

    flushPipe();

    if (system(handler) == -1)
    {
        BAS_LOG_ERROR(("system(%s) failed", handler));
    }

    dup2(rdsOldStdout, STDOUT_FILENO);
    rdsOldStdout = 0;
    close(rdsPipeFds[1]);

    rc = readResult();
    if (rc < 0)
    {
        BAS_LOG_ERROR(("readResult() failed"));
        ret = RDSRET_CMD_EXEC_FAIL;
    }
    else if (rc == 0)
    {
        ret = RDSRET_RSP_EMPTY;
    }
    else
    {
        *rsp = rdsCtrlBlock.rsp;
        ret = RDSRET_SUCCESS;
    }

    close(rdsPipeFds[0]);

out1:
    return ret;
}

char *rdsUtil_getErrString(rdsRetCode rdsRet)
{
    if (rdsRet == RDSRET_RSP_EMPTY)
    {
        return RDS_RSP_EMPTY;
    }
    else if (rdsRet == RDSRET_CMD_NOT_FOUND)
    {
        return RDS_RSP_CMD_NOT_FOUND;
    }
    else if (rdsRet == RDSRET_CMD_EXEC_FAIL)
    {
        return RDS_RSP_CMD_EXEC_FAIL;
    }
    else
    {
        return RDS_RSP_UNKNOWN_ERR;
    }
}
