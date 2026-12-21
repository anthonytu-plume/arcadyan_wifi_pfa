/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <syslog.h>
#include <unistd.h>

#include "mcpd.h"  // for the log level defs

/*!\file mcpd_ulog.c
 * \brief A simplified version of bcm_ulog.c from libbcm_util.so.
 *        This version is built into the mcpd app itself so mcpd does not
 *        have to link with libbcm_util.so.
 */

// Use the same loglevel as the native mcpd trace mechanism.
// The logdest and hdrmask definitions come from bcm_ulog.h, although not clear
// if syslog destination will work right because the mcpd log level does not
// match syslog's.  (Could do a remap if needed.)

// Info to put in the log headers.
#define BCMULOG_HDRMASK_APPNAME    0x0001
#define BCMULOG_HDRMASK_LEVEL      0x0002
#define BCMULOG_HDRMASK_TIMESTAMP  0x0004
#define BCMULOG_HDRMASK_LOCATION   0x0008
#define BCMULOG_HDRMASK_THREAD_ID  0x0010

// Destinations.  Probably the only one that works is stderr.
#define BCMULOG_DESTMASK_STDERR    0x0001
#define BCMULOG_DESTMASK_SYSLOG    0x0002
#define BCMULOG_DESTMASK_TELNET    0x0004
#define BCMULOG_DESTMASK_FILE      0x0010

/** All the info needed by the log line formatter. */
typedef struct bcm_ulog_format_info
{
   unsigned int logLevel;
   unsigned int logDestMask;
   unsigned int logHeaderMask;
   unsigned int lineNum;
   char funcName[128];
   char appName[32];
} BcmuLogFormatInfo;



t_MCPD_TRACE_LEVEL ulogLevel = MCPD_TRC_ERR;
unsigned int ulogDestMask = (BCMULOG_DESTMASK_STDERR);
unsigned int ulogHdrMask = (BCMULOG_HDRMASK_APPNAME|BCMULOG_HDRMASK_LEVEL|BCMULOG_HDRMASK_TIMESTAMP|BCMULOG_HDRMASK_LOCATION);
char *ulogAppName = "mcpd";


void bcmuLog_formatInfo(FILE *stream, BcmuLogFormatInfo *info)
{
   if (info->logHeaderMask & BCMULOG_HDRMASK_APPNAME)
   {
      if (info->appName[0] != '\0')
      {
         fprintf(stream, "%s", info->appName);
      }
   }
   fprintf(stream, ":");

   if (info->logHeaderMask & BCMULOG_HDRMASK_THREAD_ID)
   {
      int tid = getpid();  //mcpd_ulog does not support multi-thread, so just getpid().
      fprintf(stream, "%d", tid);
   }
   fprintf(stream, ":");

   /*
    * Eventhough syslog will also log the time, this timestamp is more accurate.
    * But caller can always turn it off.
    */
   if (info->logHeaderMask & BCMULOG_HDRMASK_TIMESTAMP)
   {
      struct timespec ts = {0, 0};
      clock_gettime(CLOCK_MONOTONIC, &ts);
      fprintf(stream, "%lld.%03ld", (long long) ts.tv_sec%1000, ts.tv_nsec/1000000);
   }
   fprintf(stream, ":");

   if (info->logHeaderMask & BCMULOG_HDRMASK_LEVEL)
   {
      /*
       * Don't include severity when going to syslog because syslog puts
       * that in for us.
       */
      if (!(info->logDestMask & BCMULOG_DESTMASK_SYSLOG))
      {
         char *logLevelStr;
         switch(info->logLevel)
         {
         case MCPD_TRC_ERR:
            logLevelStr = "err";
            break;
         case MCPD_TRC_LOG:
            logLevelStr = "log";
            break;
         case MCPD_TRC_INFO:
            logLevelStr = "info";
            break;
         default:
            logLevelStr = "invalid-log-level";
            break;
         }
         fprintf(stream, "%s", logLevelStr);
      }
   }
   fprintf(stream, ":");

   if (info->logHeaderMask & BCMULOG_HDRMASK_LOCATION)
   {
      fprintf(stream, "%s:%u", info->funcName, info->lineNum);
   }
   fprintf(stream, ":");
}

void bcmuLog_formatLine(FILE *stream, BcmuLogFormatInfo *info, const char *pFmt, va_list ap)
{
   bcmuLog_formatInfo(stream, info);

   vfprintf(stream, pFmt, ap);
}


static void fillFormatInfo(t_MCPD_TRACE_LEVEL level,
                           const char *funcName,
                           UINT32 lineNum,
                           BcmuLogFormatInfo *info)
{
   memset(info, 0, sizeof(BcmuLogFormatInfo));
   info->logLevel = level;
   info->logDestMask = ulogDestMask;
   info->logHeaderMask = ulogHdrMask;
   info->lineNum = lineNum;
   strlcpy(info->funcName, funcName, sizeof(info->funcName));
   strlcpy(info->appName, ulogAppName, sizeof(info->appName));
}

static void outputLogBuf(int level, const char *buf)
{
   if (ulogDestMask & BCMULOG_DESTMASK_STDERR)
   {
      fprintf(stderr, "%s\n", buf);
      fflush(stderr);
   }

   if (ulogDestMask & BCMULOG_DESTMASK_SYSLOG)
   {
      /* use of openlog is optional, so just call syslog */
      syslog(level, "%s", buf);
   }

   return;
}

void mcpd_ulog(t_MCPD_TRACE_LEVEL level, const char *funcName, unsigned int lineNum, const char *pFmt, ... )
{
   char *logBuf = NULL;
   size_t bufSize;
   BcmuLogFormatInfo info;
   FILE *stream = NULL;
   va_list ap;

   if (level > ulogLevel)
   {
      return;
   }

   stream = open_memstream(&logBuf, &bufSize);
   if (stream == NULL)
   {
       printf("Failed to open memory stream!\n");
       return;
   }

   fillFormatInfo(level, funcName, lineNum, &info);
   va_start(ap, pFmt);
   bcmuLog_formatLine(stream, &info, pFmt, ap);
   va_end(ap);

   fflush(stream);
   fclose(stream);

   outputLogBuf(level, logBuf);
   free(logBuf);
}

