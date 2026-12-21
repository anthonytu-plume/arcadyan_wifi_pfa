/***********************************************************************
 *
 *  Copyright (c) 2016 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2016:proprietary:omcid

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
*      OMCI MiddleWare implementation (ONU Remote Debug ME).
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <sched.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "omcicust_defs.h"
#include "omcimwll_util.h"
#include "rut_mib_tbl.h"

/*
 * execve(..., environ): POSIX environment pointer; often omitted from
 * unistd.h unless certain feature-test macros are set.
 */
extern char **environ;


/* ---- Private Constants and Types --------------------------------------- */

#define CMD_LEN_MAX OMCI_ENTRY_SIZE_25
#define RSP_LEN_MAX OMCI_RMTDBG_RSP_LEN_MAX

/*
 * Whitelist file: one fgets() buffer for a physical line. Must be large
 * enough for long "# ..." comment lines; command text after trim is
 * still capped at CMD_LEN_MAX. Lines longer than this buffer are drained
 * and skipped.
 */
#define RMTDBG_WHITELIST_LINEBUF_MAX   256

/* Largest sMax passed to rmtDbgTrimInPlace (whitelist line buffer). */
#define RMTDBG_TRIM_TMP_MAX 256

typedef struct
{
    pthread_mutex_t cmdReqRspMutex;
    pthread_cond_t cmdReqCond;
    pthread_t threadId;
    UBOOL8 initDoneB;
    UINT32 cmdLen;
    UINT32 rspLen;
    char cmd[CMD_LEN_MAX + 1];
    char rsp[RSP_LEN_MAX + 1];
} debugCB_t;


/* ---- Macro API definitions --------------------------------------------- */

/*
 * fcntl errors are logged only; non-blocking mode is best-effort for the pipe.
 */
#define setFdNonBlockingMode(_fd) \
{ \
    int _flags = fcntl((_fd), F_GETFL); \
    if (_flags < 0) \
    { \
        omciLog_error("fcntl F_GETFL failed, errno=%d", errno); \
    } \
    else \
    { \
        int _rc = fcntl((_fd), F_SETFL, _flags | O_NONBLOCK); \
        if (_rc < 0) \
        { \
            omciLog_error("fcntl F_SETFL O_NONBLOCK failed, errno=%d", errno); \
        } \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

static int debugCmdExec(char *cmdP);
static void rmtDbgTrimInPlace(char *s, size_t sMax);
static void rmtDbgSeedWhitelistFromDefault(void);
static void rmtDbgWhitelistDrainLineRemainder(FILE *fp);
static UBOOL8 rmtDbgCmdIsWhitelisted(const char *cmdP);
static int createPipe(void);
static void flushPipe(void);
static void readResult(void);
static int debugCmdReqWait(char *cmdP, int maxLen);
static UINT32 debugRspGet(UINT16 meInst __attribute__((unused)), UINT8 *bufP);
static void debugCmdReqNotify(char *cmdP);
static void remotedebugThread(void *data);
static int rmtDbgRunShellCommand(const char *cmdP);


/* ---- Private Variables ------------------------------------------------- */

static debugCB_t debugCB;

/* pipeFds[0] read end, pipeFds[1] write end. */
static int pipeFds[2];

/*
 * Factory default whitelist (embedded). Written once when
 * OMCI_RMTDBG_WHITELIST_FILE_NAME is absent. Vendor may add lines here or
 * ship a customized /data file via other means.
 * - ONU Remote Debug ME (G.988 class 158): allowed command strings
 *   for the shell.
 * - One command per line; exact match after trim (max 25 bytes per OMCI
 *    Command attribute).
 * - Empty lines and lines starting with '#' are ignored.
 *
 * Example commands:
 *   help
 *   ps
 *   uptime
 *   free
 *   ifconfig
 *   uname -a
 *   bs /b/e gem
 *   bs /b/e system
 *   bs /b/e tcont
 */
static const char rmtDbgWhitelistEmbeddedDefault[] =
    "# ONU remote debug (ME 158): one exact command per line after trim.\n"
    "# Empty lines and lines starting with # are ignored.\n"
    "help\n";


/* ---- Functions --------------------------------------------------------- */


/*****************************************************************************
*  FUNCTION:  mwLL_initRemoteDebugCb
*  PURPOSE:   Initialize Remote Debug control block and create the thread.
*  PARAMETERS:
*      None.
*  RETURNS:
*      int.
*  NOTES:
*      Return codes from pthread_mutex_init, pthread_cond_init, pthread_attr_*
*      and pthread_create are checked; on failure, resources created so far
*      are destroyed before returning -1.
*****************************************************************************/
int mwLL_initRemoteDebugCb(void)
{
    struct sched_param debugThreadSched = { 0 };
    pthread_attr_t debugThreadAttr = {0};
    int pr;

    memset(&debugCB, 0x0, sizeof(debugCB));

    rmtDbgSeedWhitelistFromDefault();

    if (pthread_mutex_init(&debugCB.cmdReqRspMutex, NULL) != 0)
    {
        omciLog_error("pthread_mutex_init failed for remote debug");
        return -1;
    }

    if (pthread_cond_init(&debugCB.cmdReqCond, NULL) != 0)
    {
        omciLog_error("pthread_cond_init failed for remote debug");
        (void)pthread_mutex_destroy(&debugCB.cmdReqRspMutex);
        return -1;
    }

    pr = pthread_attr_init(&debugThreadAttr);
    if (pr != 0)
    {
        omciLog_error("pthread_attr_init failed, rc=%d", pr);
        (void)pthread_cond_destroy(&debugCB.cmdReqCond);
        (void)pthread_mutex_destroy(&debugCB.cmdReqRspMutex);
        return -1;
    }

    /*
     * sched_priority must remain 0 for default SCHED_OTHER; non-zero is EINVAL.
     */
    pr = pthread_attr_setschedparam(&debugThreadAttr, &debugThreadSched);
    if (pr != 0)
    {
        omciLog_error("pthread_attr_setschedparam failed, rc=%d", pr);
        (void)pthread_attr_destroy(&debugThreadAttr);
        (void)pthread_cond_destroy(&debugCB.cmdReqCond);
        (void)pthread_mutex_destroy(&debugCB.cmdReqRspMutex);
        return -1;
    }

    pr = pthread_attr_setdetachstate(&debugThreadAttr, PTHREAD_CREATE_DETACHED);
    if (pr != 0)
    {
        omciLog_error("pthread_attr_setdetachstate failed, rc=%d", pr);
        (void)pthread_attr_destroy(&debugThreadAttr);
        (void)pthread_cond_destroy(&debugCB.cmdReqCond);
        (void)pthread_mutex_destroy(&debugCB.cmdReqRspMutex);
        return -1;
    }

    if (pthread_create(&debugCB.threadId, &debugThreadAttr,
      (void *)remotedebugThread, NULL) != 0)
    {
        omciLog_error("Failed to create remote debug thread");
        (void)pthread_attr_destroy(&debugThreadAttr);
        (void)pthread_cond_destroy(&debugCB.cmdReqCond);
        (void)pthread_mutex_destroy(&debugCB.cmdReqRspMutex);
        return -1;
    }

    (void)pthread_attr_destroy(&debugThreadAttr);

    rutMib_registerExtGetTblCbFunc(MDMOID_REPLY_TABLE,
      (EXT_GETTBL_CBFUNC)debugRspGet);

    debugCB.initDoneB = TRUE;
    return 0;
}

/*****************************************************************************
*  FUNCTION:  debugCmdReqNotify
*  PURPOSE:   Notify the Remote Debug thread a new command is available.
*  PARAMETERS:
*      cmdP - pointer to the command.
*  RETURNS:
*      None.
*  NOTES:
*      Uses snprintf return value for debugCB.cmdLen so length matches the
*      stored string; rejects n >= sizeof(debugCB.cmd) (no silent truncation).
*****************************************************************************/
static void debugCmdReqNotify(char *cmdP)
{
    int n;

    if (debugCB.initDoneB != TRUE)
    {
        omciLog_error("Invalid debugCB state");
        return;
    }

    if (cmdP == NULL || cmdP[0] == '\0')
    {
        omciLog_error("Invalid command");
        return;
    }

    pthread_mutex_lock(&debugCB.cmdReqRspMutex);
    n = snprintf(debugCB.cmd, sizeof(debugCB.cmd), "%s", cmdP);
    if (n < 0)
    {
        omciLog_error("snprintf failed for remote debug command");
        pthread_mutex_unlock(&debugCB.cmdReqRspMutex);
        return;
    }
    if (n >= (int)sizeof(debugCB.cmd))
    {
        omciLog_error("Remote debug command too long (max %u bytes)",
          CMD_LEN_MAX);
        pthread_mutex_unlock(&debugCB.cmdReqRspMutex);
        return;
    }

    debugCB.rspLen = 0;
    debugCB.cmdLen = (UINT32)n;
    pthread_cond_signal(&debugCB.cmdReqCond);
    pthread_mutex_unlock(&debugCB.cmdReqRspMutex);

    omciLog_notice("cmdP=\"%s\"", cmdP);
}

/*****************************************************************************
*  FUNCTION:  debugRspGet
*  PURPOSE:   Get response from the debug control block.
*  PARAMETERS:
*      meInst - ME instance ID (unused for remote debug).
*      bufP - pointer to the response buffer (provided by user) with size
*        OMCI_RMTDBG_RSP_LEN_MAX/RSP_LEN_MAX.
*  RETURNS:
*      Response buffer size with valid information.
*  NOTES:
*      memcpy_s dest size is RSP_LEN_MAX (caller buffer is
*      OMCI_RMTDBG_RSP_LEN_MAX).
*****************************************************************************/
static UINT32 debugRspGet(UINT16 meInst __attribute__((unused)), UINT8 *bufP)
{
    UINT32 copyLen = 0;

    if (bufP != NULL)
    {
        pthread_mutex_lock(&debugCB.cmdReqRspMutex);
        if (debugCB.rspLen != 0)
        {
            /* debugCB.rspLen never exceeds RSP_LEN_MAX. */
            copyLen = debugCB.rspLen;
            (void)memcpy_s(bufP, (size_t)RSP_LEN_MAX, debugCB.rsp, copyLen);
            omciLog_notice("copyLen=%u, bufP=\n\"%s\"\n", copyLen, debugCB.rsp);
        }
        pthread_mutex_unlock(&debugCB.cmdReqRspMutex);
    }

    return copyLen;
}

/*****************************************************************************
*  FUNCTION:  createPipe
*  PURPOSE:   Create pipe, use the pipe for command output.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 - success, < 0 otherwise.
*  NOTES:
*      Parent process stdout is not modified; only the forked child dup2's
*      stdout to the pipe write end (see rmtDbgRunShellCommand).
*****************************************************************************/
static int createPipe(void)
{
    if (pipe(pipeFds) == -1)
    {
        omciLog_error("pipe() failed\n");
        return -1;
    }

    /* Set to non-blocking mode. */
    setFdNonBlockingMode(pipeFds[0]);
    setFdNonBlockingMode(pipeFds[1]);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  rmtDbgTrimInPlace
*  PURPOSE:   Trim leading and trailing ASCII whitespace in place.
*  PARAMETERS:
*      s - pointer to the null-terminated string to trim.
*      sMax - size of s buffer in bytes (incl. space for NUL).
*  RETURNS:
*      None.
*  NOTES:
*      Leading whitespace removal shifts content with a stack temp buffer
*      and memcpy_s (overlap-safe vs raw memcpy). sMax must match caller
*      allocation.
*****************************************************************************/
static void rmtDbgTrimInPlace(char *s, size_t sMax)
{
    char *p = s;
    char *end = NULL;
    size_t rem;
    size_t plen;
    size_t n;

    if (s == NULL || sMax == 0)
    {
        return;
    }

    while (p < s + sMax && *p != '\0' && isspace((unsigned char)*p))
    {
        p++;
    }

    if (p != s)
    {
        char tmp[RMTDBG_TRIM_TMP_MAX] = {0};

        rem = sMax - (size_t)(p - s);
        plen = strnlen(p, rem);
        if (plen >= rem)
        {
            omciLog_error("rmtDbgTrimInPlace: unterminated or overflow");
            s[0] = '\0';
            return;
        }
        n = plen + 1;
        if (sMax > sizeof(tmp) || n > sizeof(tmp))
        {
            omciLog_error("rmtDbgTrimInPlace: shift length error");
            s[0] = '\0';
            return;
        }
        if (memcpy_s(tmp, sizeof(tmp), p, n) != 0)
        {
            omciLog_error("memcpy_s to tmp failed in rmtDbgTrimInPlace");
            s[0] = '\0';
            return;
        }
        if (memcpy_s(s, sMax, tmp, n) != 0)
        {
            omciLog_error("memcpy_s from tmp failed in rmtDbgTrimInPlace");
            s[0] = '\0';
            return;
        }
    }

    n = strnlen(s, sMax);
    if (n >= sMax)
    {
        s[sMax - 1] = '\0';
        n = sMax - 1;
    }
    end = s + n;
    while (end > s && isspace((unsigned char)end[-1]))
    {
        end--;
    }
    *end = '\0';
}

/*****************************************************************************
*  FUNCTION:  rmtDbgSeedWhitelistFromDefault
*  PURPOSE:   If /data/omci/rmtdbg_whitelist.txt does not exist, create
*             OMCI_DATA_DIR and write the embedded factory default so remote
*             debug works on first boot without files under /etc. Creation
*             uses O_CREAT|O_EXCL so existence is decided atomically
*             (no access+fopen race).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      On write failure, leaves no file or removes partial file; runtime
*      then matches missing-file behavior (help-only fallback in
*      rmtDbgCmdIsWhitelisted).
*****************************************************************************/
static void rmtDbgSeedWhitelistFromDefault(void)
{
    FILE *fpOut = NULL;
    int fd = -1;
    size_t len;
    UBOOL8 writeOk = TRUE;

    if (mkdir("/data", 0755) != 0 && errno != EEXIST)
    {
        omciLog_error("mkdir /data failed: %s", strerror(errno));
        return;
    }

    if (mkdir(OMCI_DATA_DIR, 0755) != 0 && errno != EEXIST)
    {
        omciLog_error("mkdir %s failed: %s", OMCI_DATA_DIR,
          strerror(errno));
        return;
    }

    len = sizeof(rmtDbgWhitelistEmbeddedDefault) - 1U;

    fd = open(OMCI_RMTDBG_WHITELIST_FILE_NAME,
      O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0)
    {
        if (errno == EEXIST)
        {
            return;
        }

        omciLog_error("Create file %s failed: %s",
          OMCI_RMTDBG_WHITELIST_FILE_NAME, strerror(errno));
        return;
    }

    fpOut = fdopen(fd, "w");
    if (fpOut == NULL)
    {
        omciLog_error("fdopen %s failed: %s",
          OMCI_RMTDBG_WHITELIST_FILE_NAME, strerror(errno));
        (void)close(fd);
        (void)unlink(OMCI_RMTDBG_WHITELIST_FILE_NAME);
        return;
    }

    if (fwrite(rmtDbgWhitelistEmbeddedDefault, 1, len, fpOut) != len)
    {
        omciLog_error("write %s failed: %s",
          OMCI_RMTDBG_WHITELIST_FILE_NAME, strerror(errno));
        writeOk = FALSE;
    }

    if (fclose(fpOut) != 0)
    {
        omciLog_error("fclose %s failed", OMCI_RMTDBG_WHITELIST_FILE_NAME);
        writeOk = FALSE;
    }

    if (!writeOk)
    {
        (void)unlink(OMCI_RMTDBG_WHITELIST_FILE_NAME);
        return;
    }

    omciLog_notice("Installed embedded factory default at %s",
      OMCI_RMTDBG_WHITELIST_FILE_NAME);
}

/*****************************************************************************
*  FUNCTION:  rmtDbgWhitelistDrainLineRemainder
*  PURPOSE:   Skip bytes until end of line after fgets filled lineBuf without \n.
*  PARAMETERS:
*      fp - whitelist FILE*.
*  RETURNS:
*      None.
*  NOTES:
*      Used when a logical line exceeds RMTDBG_WHITELIST_LINEBUF_MAX - 1 chars
*      before newline; keeps FILE position aligned for the next fgets.
*****************************************************************************/
static void rmtDbgWhitelistDrainLineRemainder(FILE *fp)
{
    int c;

    while ((c = fgetc(fp)) != EOF && c != '\n')
    {
        /* Discard. */
    }
}

/*****************************************************************************
*  FUNCTION:  rmtDbgCmdIsWhitelisted
*  PURPOSE:   Check whether the command is allowed per the whitelist file.
*  PARAMETERS:
*      cmdP - pointer to the trimmed command string.
*  RETURNS:
*      TRUE if the command is allowed, FALSE otherwise.
*  NOTES:
*      If OMCI_RMTDBG_WHITELIST_FILE_NAME is still missing or unreadable after
*      optional embedded seed, only "help" is accepted. Line and command
*      compares use strncmp / length check. Comment lines may be long; non-
*      comment lines over CMD_LEN_MAX are skipped. Lines longer than
*      RMTDBG_WHITELIST_LINEBUF_MAX are drained and skipped.
*****************************************************************************/
static UBOOL8 rmtDbgCmdIsWhitelisted(const char *cmdP)
{
    FILE *fp = NULL;
    char lineBuf[RMTDBG_WHITELIST_LINEBUF_MAX] = {0};
    UINT32 lineNum = 0;
    UBOOL8 matched = FALSE;

    fp = fopen(OMCI_RMTDBG_WHITELIST_FILE_NAME, "r");
    if (fp == NULL)
    {
        if (strncmp(cmdP, "help", sizeof("help")) == 0)
        {
            omciLog_notice("Remote debug whitelist file missing; allowing "
              "help only (%s)", strerror(errno));
            return TRUE;
        }
        omciLog_error("Remote debug cmd rejected: whitelist file %s not "
          "available (%s)", OMCI_RMTDBG_WHITELIST_FILE_NAME, strerror(errno));
        return FALSE;
    }

    while (fgets(lineBuf, (int)sizeof(lineBuf), fp) != NULL &&
      lineNum < OMCI_RMTDBG_WHITELIST_MAX_LINES)
    {
        char *p = NULL;

        lineNum++;
        /*
         * If fgets did not see '\n' before filling the buffer and EOF is not
         * set, the logical line is longer than lineBuf — skip and drain.
         * If EOF is set with no '\n', it is a valid last line without newline.
         */
        if (strchr(lineBuf, '\n') == NULL && !feof(fp))
        {
            omciLog_error("Remote debug whitelist line %u exceeds max line "
              "length, skipped",
              lineNum);
            rmtDbgWhitelistDrainLineRemainder(fp);
            continue;
        }
        /* Drop trailing newline. */
        p = lineBuf + strcspn(lineBuf, "\r\n");
        *p = '\0';

        rmtDbgTrimInPlace(lineBuf, sizeof(lineBuf));
        if (lineBuf[0] == '\0')
        {
            continue;
        }
        if (lineBuf[0] == '#')
        {
            continue;
        }
        if (strlen(lineBuf) > CMD_LEN_MAX)
        {
            omciLog_error("Remote debug whitelist line %u too long, skipped",
              lineNum);
            continue;
        }
        {
            size_t ll = strlen(lineBuf);
            size_t cl = strlen(cmdP);

            if (ll == cl && strncmp(cmdP, lineBuf, ll) == 0)
            {
                matched = TRUE;
                break;
            }
        }
    }

    (void)fclose(fp);

    if (!matched)
    {
        omciLog_error("Remote debug cmd not on whitelist: \"%s\"", cmdP);
    }

    return matched;
}

/*****************************************************************************
*  FUNCTION:  rmtDbgRunShellCommand
*  PURPOSE:   Run whitelisted command with shell semantics via fork/execve
*             (same practical behavior as system(3), without the libc helper).
*  PARAMETERS:
*      cmdP - null-terminated command string for sh -c.
*  RETURNS:
*      0 on successful fork/wait; -1 on fork/waitpid/exec failure in parent.
*  NOTES:
*      Only call after rmtDbgCmdIsWhitelisted. Same shell semantics as
*      system(3) (sh -c). waitpid loops on EINTR. Child only runs execve or
*      _exit(127). Child dup2's stdout to the pipe only in the child so other
*      omcid threads keep the real stdout fd.
*****************************************************************************/
static int rmtDbgRunShellCommand(const char *cmdP)
{
    pid_t pid;
    char *argv[] = { (char *)"/bin/sh", (char *)"-c", (char *)cmdP, NULL };

    pid = fork();
    if (pid < 0)
    {
        omciLog_error("fork failed for remote debug, errno=%d", errno);
        return -1;
    }
    if (pid == 0)
    {
        /*
         * Redirect stdout to the pipe in the child only — parent and other
         * threads never dup2(STDOUT); avoids stealing process-wide stdout.
         */
        if (dup2(pipeFds[1], STDOUT_FILENO) == -1)
        {
            _exit(126);
        }
        (void)close(pipeFds[0]);
        if (pipeFds[1] != STDOUT_FILENO)
        {
            (void)close(pipeFds[1]);
        }
        /*
         * Successful execve does not return — the child becomes /bin/sh.
         * If execve fails (missing binary, permissions, etc.), we must
         * terminate the child here: it must not fall through to the
         * parent's logic below. _exit(127) avoids stdio flush and atexit
         * handlers (async-signal-safe after fork); 127 is the conventional
         * status when the shell cannot be executed.
         */
        (void)execve("/bin/sh", argv, environ);
        _exit(127);
    }
    {
        pid_t w;
        int wst = 0;

        do
        {
            w = waitpid(pid, &wst, 0);
        } while (w < 0 && errno == EINTR);

        if (w < 0)
        {
            omciLog_error("waitpid failed for remote debug, errno=%d", errno);
            return -1;
        }
        (void)wst;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  debugCmdExec
*  PURPOSE:   Execute the command.
*  PARAMETERS:
*      cmdP - pointer to the command.
*  RETURNS:
*      0 - success, < 0 otherwise.
*  NOTES:
*      pipeReady ensures pipe fds are only closed after successful createPipe().
*      Child redirects its own stdout to the pipe; parent stdout unchanged.
*      Closes pipe write end then reads capture into debugCB.rsp.
*****************************************************************************/
static int debugCmdExec(char *cmdP)
{
    int rc = -1;
    int pipeReady = 0;

    if (cmdP == NULL)
    {
        omciLog_error("Invalid command");
        return -1;
    }

    rmtDbgTrimInPlace(cmdP, CMD_LEN_MAX + 1);
    if (cmdP[0] == '\0')
    {
        omciLog_error("Remote debug cmd empty after trim");
        return -1;
    }

    if (rmtDbgCmdIsWhitelisted(cmdP) != TRUE)
    {
        return -1;
    }

    if (createPipe() == 0)
    {
        pipeReady = 1;
        rc = 0;
        flushPipe();
        if (rmtDbgRunShellCommand(cmdP) != 0)
        {
            omciLog_error("remote debug fork/exec failed: %s", cmdP);
            rc = -1;
        }
    }
    else
    {
        rc = -1;
    }

    if (pipeReady)
    {
        (void)close(pipeFds[1]);
        readResult();
        (void)close(pipeFds[0]);
    }

    return rc;
}

/*****************************************************************************
*  FUNCTION:  flushPipe
*  PURPOSE:   Flush the pipe.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Uses a local discard buffer to drain unread pipe data without touching
*      the global debugCB.rsp buffer, avoiding data races with concurrent
*      debugRspGet() calls and eliminating unnecessary mutex contention.
*****************************************************************************/
static void flushPipe(void)
{
    char discard[128] = {0};
    int r = 0;

    while (1)
    {
        r = read(pipeFds[0], discard, sizeof(discard));
        if (r <= 0)
        {
            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  readResult
*  PURPOSE:   Copy the response to debugCB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Pipe read end may be non-blocking (flushPipe). r==0 with no data is
*      normal for commands with no stdout; only r < 0 is logged (debug).
*****************************************************************************/
static void readResult(void)
{
    int r = 0;
    int total = 0;

    pthread_mutex_lock(&debugCB.cmdReqRspMutex);
    while (1)
    {
        r = read(pipeFds[0], &debugCB.rsp[total], (RSP_LEN_MAX - total));
        if (r > 0)
        {
            total += r;
            if (total > RSP_LEN_MAX)
            {
                total = RSP_LEN_MAX;
                break;
            }
        }
        else
        {
            break;
        }
    }

    if (r < 0)
    {
        omciLog_debug("readResult: read() failed, errno=%d", errno);
        total = 0;
    }

    debugCB.rsp[total] = '\0';
    debugCB.rspLen = total;
    pthread_mutex_unlock(&debugCB.cmdReqRspMutex);
    omciLog_debug("===================\n");
    omciLog_debug("\n%s\n", debugCB.rsp);
    omciLog_debug("===================\n");
}

/*****************************************************************************
*  FUNCTION:  debugCmdReqWait
*  PURPOSE:   Wait for command request. Invoked in the context
*             of the remote debug thread.
*  PARAMETERS:
*      cmdP - pointer to the command buffer.
*      maxLen - maximum command buffer length including terminating null byte.
*  RETURNS:
*      Length of received command request.
*  NOTES:
*      None.
*****************************************************************************/
static int debugCmdReqWait(char *cmdP, int maxLen)
{
    int len;

    pthread_mutex_lock(&debugCB.cmdReqRspMutex);
    while (debugCB.cmdLen == 0)
    {
        pthread_cond_wait(&debugCB.cmdReqCond, &debugCB.cmdReqRspMutex);
    }

    omciUtl_strncpy(cmdP, debugCB.cmd, maxLen);
    len = debugCB.cmdLen;
    debugCB.cmdLen = 0;
    pthread_mutex_unlock(&debugCB.cmdReqRspMutex);
    return len;
}

/*****************************************************************************
*  FUNCTION:  remotedebugThread
*  PURPOSE:   The thread that executes remote debug commands.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void remotedebugThread(void *data __attribute__((unused)))
{
    char cmd[CMD_LEN_MAX + 1] = {0};
    char *cmdP = &cmd[0];
    int len;

    while (1)
    {
        len = debugCmdReqWait(cmdP, CMD_LEN_MAX + 1);
        if (len != 0)
        {
            debugCmdExec(cmdP);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  mwLL_onuRemoteDebugObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_onuRemoteDebugObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    OnuRemoteDebugObject *objP =
       (OnuRemoteDebugObject*)iObjInfoP->objP;
    OnuRemoteDebugObjectAttr *execFlagsP =
      (OnuRemoteDebugObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OnuRemoteDebugObjectAttr *failFlagsP =
      (OnuRemoteDebugObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Actions. */
    if (execFlagsP->command != 0)
    {
        UINT8 *buf = NULL;
        UINT32 bufSize = 0;
        char cmd[OMCI_ENTRY_SIZE_25 + 1] = {0};

        ret = (BcmRet)omciUtl_hexStringToBinaryBuf((char*)objP->command,
          &buf, &bufSize);
        if ((ret == BCMRET_SUCCESS) && (bufSize <= OMCI_ENTRY_SIZE_25))
        {
            (void)memcpy_s(cmd, sizeof(cmd), buf, bufSize);

            cmd[OMCI_ENTRY_SIZE_25] = '\0';
            debugCmdReqNotify((char*)cmd);
        }
        else
        {
            /* Very unlikely. */
            omciLog_error("bufSize=%u, ret=%d", bufSize, ret);
            setAttrFailFlagOnErrMsg(failFlagsP, command, ret,
              MEID(objP), "nd");
        }

        omciMem_freeAndNullPtr(buf);
    }

    omciLogMeIdMsgOnErr("mwHL failed", MEID(objP), ret);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}
