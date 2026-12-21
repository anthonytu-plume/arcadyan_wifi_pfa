/*
* <:copyright-BRCM:2026:proprietary:standard
*
*    Copyright (c) 2026 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/

#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "cms.h"
#include "httpd.h"
#include "cgi_main.h"
#include "cgi_eyescope.h"
#include "eyescope.h"

/* Bound cached output independently of the hardware scan dimensions. */
#define EYESCOPE_MAX_AXIS_POINTS 256
#define EYESCOPE_DEFAULT_DEPTH 1000000

typedef enum {
   EYE_IDLE,
   EYE_RUNNING,
   EYE_READY,
   EYE_ERROR
} EyeState;

static pthread_mutex_t eyeMutex = PTHREAD_MUTEX_INITIALIZER;
static EyeState eyeState = EYE_IDLE;
/* Only the worker writes while RUNNING. Publish under eyeMutex when complete. */
static char eyeResult[HTTPD_BUFLEN_250K];
static size_t eyeResultLen;

static int eyeAppend(size_t *used, const char *format, ...)
   __attribute__((format(printf, 2, 3)));

static int eyeAppend(size_t *used, const char *format, ...)
{
   int n;
   size_t remaining;
   va_list ap;

   if (*used >= sizeof(eyeResult))
      return -1;
   remaining = sizeof(eyeResult) - *used;
   va_start(ap, format);
   n = vsnprintf(eyeResult + *used, remaining, format, ap);
   va_end(ap);
   if (n < 0 || (size_t)n >= remaining)
      return -1;
   *used += (size_t)n; /* n < remaining, so the sum stays below capacity. */
   return 0;
}

static int eyeSerialize(const eyescope_params_t *params, size_t *used)
{
   int x, y;
   double value;

   if (!params->eye || params->x_size < 2 || params->y_size < 2 ||
       params->x_size > EYESCOPE_MAX_AXIS_POINTS ||
       params->y_size > EYESCOPE_MAX_AXIS_POINTS ||
       !isfinite(params->phase_start) || !isfinite(params->phase_step) ||
       !isfinite(params->voffset_start) || !isfinite(params->voffset_step) ||
       params->phase_step <= 0 || params->voffset_step <= 0)
      return -1;

   if (eyeAppend(used, "{\"result\":\"ok\",\"eye\":{\"phase\":["))
      return -1;
   for (x = 0; x < params->x_size; x++)
   {
      value = (double)params->phase_start + x * (double)params->phase_step;
      if (!isfinite(value) || eyeAppend(used, "%s%.9g", x ? "," : "", value))
         return -1;
   }
   if (eyeAppend(used, "],\"voffset\":["))
      return -1;
   for (y = 0; y < params->y_size; y++)
   {
      value = (double)params->voffset_start + y * (double)params->voffset_step;
      if (!isfinite(value) || eyeAppend(used, "%s%.9g", y ? "," : "", value))
         return -1;
   }
   if (eyeAppend(used, "],\"ber\":["))
      return -1;
   /* The library stores eye[x][y]; the dashboard consumes ber[y][x]. */
   for (y = 0; y < params->y_size; y++)
   {
      if (eyeAppend(used, "%s[", y ? "," : ""))
         return -1;
      for (x = 0; x < params->x_size; x++)
      {
         if (!params->eye[x])
            return -1;
         value = params->eye[x][y];
         if (!isfinite(value) || value < 0 || value > 1 ||
             eyeAppend(used, "%s%.9g", x ? "," : "", value))
            return -1;
      }
      if (eyeAppend(used, "]"))
         return -1;
   }
   return eyeAppend(used, "]}}");
}

static void *eyeScan(void *unused __attribute__((unused)))
{
   eyescope_params_t params = {
      .scan_type = EYESCOPE_SCAN_FULL,
      .depth = EYESCOPE_DEFAULT_DEPTH
   };
   size_t used = 0;
   int ret = eyescope_scan(&params);

   if (!ret)
      ret = eyeSerialize(&params, &used);
   eyescope_free(&params);

   pthread_mutex_lock(&eyeMutex);
   eyeResultLen = ret ? 0 : used;
   eyeState = ret ? EYE_ERROR : EYE_READY;
   pthread_mutex_unlock(&eyeMutex);
   return NULL;
}

/* Accept only a single action and the framework-validated signed session key.
 * Reject duplicate/unknown parameters instead of interpreting them differently
 * from the dispatcher. No externally supplied scan parameters or file paths.
 */
static int eyeIsStart(const char *query)
{
   const char prefix[] = "action=start&sessionKey=";
   const char *p;
   size_t digits = 0;

   if (strncmp(query, prefix, sizeof(prefix) - 1))
      return 0;
   p = query + sizeof(prefix) - 1;
   if (*p == '-')
      p++;
   while (*p >= '0' && *p <= '9' && digits < 10)
   {
      p++;
      digits++;
   }
   return digits > 0 && *p == '\0';
}

void cgiEyescope(char *query, FILE *fs)
{
   pthread_attr_t attr;
   pthread_t thread;
   int ret;

   if (authLevel != LOGIN_ADMIN || !query)
   {
      fputs("{\"result\":\"error\",\"message\":\"Access denied\"}", fs);
      return;
   }

   if (eyeIsStart(query))
   {
      /* do_cmd_cgi validated and consumed the key before entering here. */
      cgiGetCurrSessionKey(0, NULL, NULL);
      pthread_mutex_lock(&eyeMutex);
      if (eyeState != EYE_RUNNING)
      {
         ret = pthread_attr_init(&attr);
         if (!ret)
         {
            ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
            if (!ret)
            {
               eyeState = EYE_RUNNING;
               ret = pthread_create(&thread, &attr, eyeScan, NULL);
            }
            pthread_attr_destroy(&attr);
         }
         if (ret)
            eyeState = EYE_ERROR;
      }
      fprintf(fs, "{\"result\":\"%s\",\"sessionKey\":%d}",
              eyeState == EYE_RUNNING ? "running" : "error", glbCurrSessionKey);
      pthread_mutex_unlock(&eyeMutex);
      return;
   }

   if (strcmp(query, "action=view"))
   {
      fputs("{\"result\":\"error\",\"message\":\"Invalid request\"}", fs);
      return;
   }
   pthread_mutex_lock(&eyeMutex);
   if (eyeState == EYE_READY)
      fwrite(eyeResult, 1, eyeResultLen, fs);
   else
      fprintf(fs, "{\"result\":\"%s\"}", eyeState == EYE_RUNNING ? "running" :
              eyeState == EYE_IDLE ? "idle" : "error");
   pthread_mutex_unlock(&eyeMutex);
}
