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
*      OMCI header file for tracing function.
*
*****************************************************************************/

#ifndef _OMCITRACE_API_H
#define _OMCITRACE_API_H

/* ---- Include Files ----------------------------------------------------- */

#if defined (__GLIBC__)
#define HAVE_EXECINFO_H 1
#endif /* (__GLIBC__) */

#ifdef HAVE_EXECINFO_H
#include <execinfo.h>
#endif /* HAVE_EXECINFO_H */

#include "omciutl_misc.h"
#include "omci_cfg_lkup.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#ifdef CMS_LOG3
#define OMCI_DEBUG_SUPPORT
#endif

#ifdef OMCI_DEBUG_SUPPORT

#define omciDebugPrint(module, fmt, arg...)                               \
    do {                                                                  \
        if (omciCfg_getOmciDebugModule(module) == 1)                      \
        {                                                                 \
            FILE *fs = omciUtl_getOmciDebugFile();                        \
            if (fs != NULL &&                                             \
                omciCfg_getOmciDebugModule(OMCI_DEBUG_MODULE_FILE) == 1)  \
            {                                                             \
                fprintf(fs, fmt, ##arg);                                  \
            }                                                             \
            else                                                          \
            {                                                             \
                omciPrintf(fmt, ##arg);                                   \
            }                                                             \
        }                                                                 \
    } while (0)

#define omciMibMeTrace(o, r)                                              \
    do {                                                                  \
        omciTrace(OMCI_DEBUG_MODULE_MIB, "hdlr",                          \
          __FUNCTION__, "meId=%u, ret=%d\n",                              \
          MEID((o)), (r));                                                \
    } while (0)

#define omciMibMeExecTrace(o, e, f, r)                                    \
    do {                                                                  \
        omciTrace(OMCI_DEBUG_MODULE_MIB, "hdlr",                          \
          __FUNCTION__, "meId=%u, ef=0x%08x, ff=0x%08x, ret=%d\n",        \
          MEID((o)), (e), (f), (r));                                      \
    } while (0)

#define omciMibMeIdTrace(_meId, r)                                        \
    do {                                                                  \
        omciTrace(OMCI_DEBUG_MODULE_MIB, "hdlr",                          \
          __FUNCTION__, "meId=%u, ret=%d\n",                              \
          (_meId), (r));                                                  \
    } while (0)

#define omciHandlerTrace(src, fmt, arg...)                                \
    do {                                                                  \
        omciTrace(OMCI_DEBUG_MODULE_HANDLER, (src), __FUNCTION__, (fmt), ##arg); \
    } while (0)

#define rutTrace(module, src, fmt, arg...) \
    do {                                                                  \
        if (omciCfg_getOmciDebugModule(module) == 1)                      \
        {                                                                 \
            FILE *fs = omciUtl_getOmciDebugFile();                        \
            if (fs != NULL &&                                             \
                omciCfg_getOmciDebugModule(OMCI_DEBUG_MODULE_FILE) == 1)  \
            {                                                             \
                fprintf(fs, "===> [%s] " fmt, src, ##arg);                \
            }                                                             \
            else                                                          \
            {                                                             \
                omciPrintf("===> [%s] " fmt, src, ##arg);                 \
            }                                                             \
        }                                                                 \
    } while (0)


#else
#define omciDebugPrint(module, fmt, arg...) do { } while (0)
#define rutTrace(module, src, fmt, arg...) do { } while (0)
#define omciMibMeTrace(o, r) do { } while (0)
#define omciMibMeExecTrace(o, e, f, r) do { } while (0)
#define omciMibMeIdTrace(_meId, r) do { } while (0)
#define omciHandlerTrace(src, fmt, arg...) do { } while (0)
#endif

#define omciPrintf(...) \
do { \
   UINT32 _mask = bcmuLog_getDestMask(); \
   if (_mask & BCMULOG_DESTMASK_STDERR) \
   { \
      fprintf(stderr, __VA_ARGS__); \
   } \
 \
   if (_mask & BCMULOG_DESTMASK_SYSLOG) \
   { \
      syslog(BCMULOG_LEVEL_NOTICE, __VA_ARGS__); \
   } \
} while (0)

#ifdef HAVE_EXECINFO_H

#define OMCI_BACKTRACE_STACK_SIZE       64

#define omciUtl_backtrace(_fd) \
do { \
    void *_bt[OMCI_BACKTRACE_STACK_SIZE] = {0}; \
    size_t _size = backtrace(_bt, OMCI_BACKTRACE_STACK_SIZE); \
 \
    if (((_fd) != -1) && (_size != 0)) \
    { \
        char _info[BUFLEN_128] = {0}; \
        int _len = snprintf(_info, sizeof(_info), \
          "BACKTRACE: %u stack frames:\n", (UINT32)_size); \
        ssize_t _wrote; \
 \
        if (_len > 0) \
        { \
            _wrote = write((_fd), _info, (size_t)_len); \
            if (_wrote != (ssize_t)_len) \
            { \
                omciPrintf("wrote length doesn't match, wrote=%d, len=%d\n", \
                  (int)_wrote, _len); \
            } \
        } \
 \
        backtrace_symbols_fd(_bt, _size, (_fd)); \
    } \
} while (0)

#else /* HAVE_EXECINFO_H */
#define omciUtl_backtrace(_fd) do { } while (0)
#endif /* HAVE_EXECINFO_H */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void omciTrace(OmciDebugModule module, const char *srcP,
  const char *funcNameP, const char *formatP, ...);


#endif /* _OMCITRACE_API_H */
