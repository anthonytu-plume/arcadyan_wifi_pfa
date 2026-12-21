/**************************************************************************
 *  Copyright (C) 2023 Broadcom.
 *  The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
 *
 *  IMPORTANT:  This program is part of BROADCOM ANALYTICS SYSTEM (BAS)
 *  and may only be used in accordance with the written BAS license
 *  agreement executed between you and Broadcom (an "Authorized License").
 *  This program should not be modified or used for any purpose other
 *  than for integrating the complete BAS-D and passing the BAS-ATP.
 *  API/FUNCTIONS IN THIS PROGRAM are PRIVATE and not supported for public
 *  usage OR ANY PURPOSE OTHER THAN FOR BAS.  These functions are subject
 *  to change and removal in future releases and are not supported as part
 *  of the Nexus APIs.
 *
 *  This program is the proprietary software of Broadcom and/or its licensors,
 *  and may only be used, duplicated, modified or distributed pursuant to
 *  the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied),
 *  right to use, or waiver of any kind with respect to the Software, and
 *  Broadcom expressly reserves all rights in and to the Software and all
 *  intellectual property rights therein. IF YOU HAVE NO AUTHORIZED LICENSE,
 *  THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD
 *  IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1.     This program, including its structure, sequence and organization,
 *  constitutes the valuable trade secrets of Broadcom, and you shall use all
 *  reasonable efforts to protect the confidentiality thereof, and to use this
 *  information only in connection with your use of Broadcom integrated circuit
 *  products.
 *
 *  2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 *  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS
 *  OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL
 *  IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR
 *  A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET
 *  ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME
 *  THE ENTIRE RISK ARISING OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM
 *  OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY
 *  RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM
 *  HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN
 *  EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1,
 *  WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY
 *  FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 **************************************************************************/
#ifndef __BAS_DEFINES_H__
#define __BAS_DEFINES_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "bas.h"
#include "bas_debug_log.h"

#define BAS_MIN(x, y)            (((x) > (y)) ? (y) : (x))
#define BAS_MAX(x, y)            (((x) < (y)) ? (y) : (x))
#undef ABS
#define ABS(x)               (((x) < 0) ? -(x) : (x))
#undef ROUND
#define ROUND(x)             (((x) < 0) ? ((int)((x) - 0.5)) : ((int)((x) + 0.5)))
#undef SECS_TO_MSECS
#define SECS_TO_MSECS(x)     ((int)((x) * 1000.0))

/* avoid -Werror=unused-variable */
#undef UNUSED
#define UNUSED(x)            ((void)x)
/* avoid -Werror=unused-result */
#undef  NO_RET_INT
#define NO_RET_INT(x)        { ssize_t n = (x); ((void)n); }
#undef  NO_RET_PTR
#define NO_RET_PTR(x)        { void * p = (void *)(x); ((void)p); }

#define __FILENAME__  (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#define NULL_EMPTY(str)      ((NULL != str) && (0 < strlen(str))) ? false : true
#define NOT_NULL_EMPTY(str)  ((NULL != str) && (0 < strlen(str))) ? true : false
#define NULL_STRING(str)     ((NULL != str) && (0 < strlen(str))) ? str : "null"

/* TO_STRING() is used to convert the given #define to a string literal */
#define STRINGIFY(x)         #x
#define TO_STRING(x)         STRINGIFY(x)
#define VAR_NAME_VALUE(var)  #var "="  TO_STRING(var)
/* example usage: #pragma message(VAR_NAME_VALUE(VARIABLE_TO_PRINT)) */

#define PLUGIN_SAVE_OUTPUT_PARAMS(params, name, desc, vers, avail)                                                                           \
    do {                                                                                                                                     \
        if (NULL != (name)) { STRLCPY(params->strName, sizeof(params->strName), (name), sizeof(name)); }                                     \
        if (NULL != (desc)) { STRLCPY(params->strDescription, sizeof(params->strDescription), (desc), sizeof(desc)); }                       \
        params->version = (int)(vers);                                                                                                       \
        params->bAvailable = (avail);                                                                                                        \
    } while (0)

#define TRIM_TRAILING_NEWLINE(line)  \
    do {                             \
        unsigned int len = 0;        \
        if (line && strlen(line))    \
        {                            \
            len = strlen(line);      \
            if (line[len-1] == '\n') \
            {                        \
                line[len-1] = 0;     \
            }                        \
        }                            \
    } while (0)

#define TRIM_TRAILING_NEWLINE(line)  \
    do {                             \
        unsigned int len = 0;        \
        if (line && strlen(line))    \
        {                            \
            len = strlen(line);      \
            if (line[len-1] == '\n') \
            {                        \
                line[len-1] = 0;     \
            }                        \
        }                            \
    } while (0)

#define TRIM_LEADING_CHARS(line, num)                                  \
    do {                                                               \
        unsigned int index = 0;                                        \
        while (('\0' != line[index]) && ('\0' != line[index + (num)])) \
        {                                                              \
            line[index] = line[index + (num)];                         \
            index++;                                                   \
        }                                                              \
        line[index] = '\0';                                            \
    } while (0)

#define TRIM_LEADING_SLASH(line)         \
    do {                                 \
        if ('/' == line[0])              \
        {                                \
            TRIM_LEADING_CHARS(line, 1); \
        }                                \
    } while (0)

/* print a BAS error string/code */
#define PRINT_BAS_ERROR(err_str, err_code)                                                                 \
    do {                                                                                                   \
        fprintf(stderr, "BAS ERROR: %s - code:%d at %s: %d\n", (err_str), (err_code), __FILE__, __LINE__); \
    } while (0)

/* print a Nexus error string/code */
#define PRINT_NEXUS_ERROR(err_str, nerr_code)                                                                 \
    do {                                                                                                      \
        fprintf(stderr, "NEXUS ERROR: %s - code:%d at %s: %d\n", (err_str), (nerr_code), __FILE__, __LINE__); \
    } while (0)

/* print a B_Error string/code */
#define PRINT_BOS_ERROR(err_str, berr_code)                                                                      \
    do {                                                                                                         \
        fprintf(stderr, "B_OS_LIB ERROR: %s - code:%d at %s: %d\n", (err_str), (berr_code), __FILE__, __LINE__); \
    } while (0)

/* if err_code != 0, print err_str */
#define CHECK_ERROR(err_str, err_code)          \
    do {                                        \
        if (0 > (err_code)) {                   \
            PRINT_BAS_ERROR(err_str, err_code); \
        }                                       \
    } while (0)

/* if err_code != 0, print err_str and goto given label */
#define CHECK_ERROR_GOTO(err_str, err_code, label) \
    do {                                           \
        if (0 > (err_code)) {                      \
            PRINT_BAS_ERROR(err_str, err_code);    \
            goto label;                            \
        }                                          \
    } while (0)

/* if err_code != 0, continue */
#define CHECK_ERROR_CONTINUE(err_str, err_code) \
        if (0 > (err_code)) {                   \
            PRINT_BAS_ERROR(err_str, err_code); \
            continue;                           \
        }

/* if ptr equals NULL, print error, set given err_code to err_var and goto given label */
#define CHECK_PTR_ERROR_GOTO(err_str, ptr, err_var, err_code, label) \
    do {                                                             \
        if (0 == (ptr)) {                                            \
            PRINT_BAS_ERROR(err_str, err_code);                      \
            (err_var) = (err_code);                                  \
            goto label;                                              \
        }                                                            \
    } while (0)

/* if ptr equals NULL, goto given label */
#define CHECK_PTR_GOTO(ptr, label) \
    do {                           \
        if (NULL == (ptr)) {       \
            goto label;            \
        }                          \
    } while (0)

/* if ptr equals NULL, print error, and continue */
#define CHECK_PTR_ERROR_CONTINUE(err_str, ptr) \
        if (NULL == (ptr)) {                   \
            PRINT_BAS_ERROR(err_str, -1);      \
            continue;                          \
        }

#define NERROR_TO_ERROR(nerr_code, err_code)                  \
    do                                                        \
    {                                                         \
        if ((nerr_code) == 0) { (err_code) = 0; }             \
        else                                                  \
        { (err_code) = -1; }                                  \
    } while (0);

/* if nexus error, print error, set given err_var with atlas error code, and goto given label */
#define CHECK_NEXUS_ERROR_GOTO(err_str, err_var, nerr_code, label) \
    do {                                                           \
        if (0 != (nerr_code)) {                                    \
            PRINT_NEXUS_ERROR(err_str, nerr_code);                 \
            NERROR_TO_ERROR((nerr_code), (err_var));               \
            goto label;                                            \
        }                                                          \
        else {                                                     \
            (err_var) = 0;                                         \
        }                                                          \
    } while (0)

/* if nexus error, print error, set given err_var with atlas error code, and continue */
#define CHECK_NEXUS_ERROR_CONTINUE(err_str, err_var, nerr_code) \
        if (0 != (nerr_code)) {                                 \
            PRINT_NEXUS_ERROR(err_str, nerr_code);              \
            NERROR_TO_ERROR((nerr_code), (err_var));            \
            continue;                                           \
        }                                                       \
        else {                                                  \
            (err_var) = 0;                                      \
        }

/* if nexus error, print error, set given err_var with atlas error code, and goto given label */
#define CHECK_NEXUS_ERROR(err_str, err_var, nerr_code) \
    do {                                               \
        if (0 != (nerr_code)) {                        \
            PRINT_NEXUS_ERROR(err_str, nerr_code);     \
            NERROR_TO_ERROR((nerr_code), (err_var));   \
        }                                              \
        else {                                         \
            (err_var) = 0;                             \
        }                                              \
    } while (0)

#define BERROR_TO_ERROR(berr_code, err_code)                          \
    do                                                                \
    {                                                                 \
        if ((berr_code) == 0 /*B_ERROR_SUCCESS*/) { (err_code) = 0; } \
        else                                                          \
        { (err_code) = -1; }                                          \
    } while (0);

/* if b_os error, print error, set given err_var with atlas error code, and goto given label */
#define CHECK_BOS_ERROR_GOTO(err_str, err_var, berr_code, label) \
    do {                                                         \
        if (B_ERROR_SUCCESS != (berr_code)) {                    \
            PRINT_BOS_ERROR(err_str, berr_code);                 \
            BERROR_TO_ERROR((berr_code), (err_var));             \
            goto label;                                          \
        }                                                        \
        else {                                                   \
            (err_var) = 0;                                       \
        }                                                        \
    } while (0)

/* if err_code != 0, print err_str and goto given label */
#define CHECK_PTHREAD_ERROR_GOTO(err_str, err_code, label) \
    do {                                                   \
        if (0 != (err_code)) {                             \
            PRINT_BAS_ERROR(err_str, err_code);            \
            err_code = -1;                                 \
            goto label;                                    \
        }                                                  \
    } while (0)

/* if err_code != 0, print err_str */
#define CHECK_PTHREAD_ERROR(err_str, err_code)  \
    do {                                        \
        if (0 != (err_code)) {                  \
            PRINT_BAS_ERROR(err_str, err_code); \
            err_code = -1;                      \
        }                                       \
    } while (0)


/*#define TIME_ENABLE*/ /* uncomment to enable timing */
#ifdef TIME_ENABLE
/* timing macros create their own scope so they must both reside in the same parent scope */
#define TIME_START  { struct timeval tvStart = { 0, 0 }; struct timeval tvEnd = { 0, 0 }; gettimeofday(&tvStart, NULL);
#define TIME_END(label)  gettimeofday(&tvEnd, NULL); fprintf(stderr, "BAS SPEED [%s] time:%lu usecs\n", (label), (unsigned long)((uint64_t)1000000 * (uint64_t)(tvEnd.tv_sec - tvStart.tv_sec) + (uint64_t)(tvEnd.tv_usec - tvStart.tv_usec))); }
#else
#define TIME_START
#define TIME_END(label)
#endif /* ifdef TIME_ENABLE */

/*#define BMON_TRACE_ENABLE*/
#ifdef BMON_TRACE_ENABLE
#define BMON_TRACE(str)  fprintf(stderr, "TRACE [%s] %s():%d: %s\n", __FILENAME__, __FUNCTION__, __LINE__, str);
#else
#define BMON_TRACE(str)
#endif

#define MAX_OBJECTS 36

#define NOPRINTF(...)
#define NOFPRINTF(...)

#define FRE(var)             \
    do {                     \
        if (NULL != (var)) { \
            free(var);       \
            (var) = NULL;    \
        }                    \
    } while (0)

#define BFRE(var)            \
    do {                     \
        if (NULL != (var)) { \
            free(var);  \
            (var) = NULL;    \
        }                    \
    } while (0)

#define CLOS(var)         \
    do {                  \
        if (0 <= (var)) { \
            close(var);   \
            (var) = 0;    \
        }                 \
    } while (0)

#define FCLOS(var)        \
    do {                  \
        if (0 != (var)) { \
            fclose(var);  \
            (var) = 0;    \
        }                 \
    } while (0)

#define STRLCPY_PRINTABLE(dest, destsize, src, srcsize)  \
    do {                                                 \
        int iSrc  = 0;                                   \
        int iDest = 0;                                   \
        memset(dest, 0, destsize);                       \
        while ((iSrc < srcsize) && (iDest < destsize)) { \
            if (0 == src[iSrc]) {                        \
                break;                                   \
            }                                            \
            if (0 != isprint(src[iSrc])) {               \
                dest[iDest] = src[iSrc];                 \
                iDest++;                                 \
            }                                            \
            iSrc++;                                      \
        }                                                \
    } while (0)

/* if err_code != 0, print err_str and goto given label */
#define BAS_CHECK_PTHREAD_ERROR_GOTO(err_str, err_code, label) \
    do {                                                       \
        if (0 != (err_code)) {                                 \
            BAS_LOG_ERROR(("pthread error:%d\n", err_code));   \
            err_code = -1;                                     \
            goto label;                                        \
        }                                                      \
    } while (0)

/* if err_code != 0, print err_str */
#define BAS_CHECK_PTHREAD_ERROR(err_str, err_code)           \
    do {                                                     \
        if (0 != (err_code)) {                               \
            BAS_LOG_ERROR(("pthread error:%d\n", err_code)); \
            err_code = -1;                                   \
        }                                                    \
    } while (0)

/* if err_code is negative
 *      print err_str
 */
#define BAS_CHECK_ERROR(err_str, err_code)      \
    do {                                        \
        if (0 > (err_code)) {                   \
            BAS_LOG_ERROR(("%s\n", (err_str))); \
        }                                       \
    }                                           \
    while (0)

/* if err_code is negative
 *      print err_str
 *      jump to label
 */
#define BAS_CHECK_ERROR_GOTO(err_str, err_code, label) \
    do {                                               \
        if (0 > (err_code)) {                          \
            BAS_LOG_ERROR(("%s\n", (err_str)));        \
            goto label;                                \
        }                                              \
    }                                                  \
    while (0)

/* if err_code is negative
 *      copy err_str into err_str_var
 *      print err_str
 *      jump to label
 */
#define BAS_CHECK_ERROR_VAR_GOTO(err_str_var, err_str_var_size, err_str, err_code, label)  \
    do {                                                                                   \
        if (0 > (err_code)) {                                                              \
            STRLCPY((err_str_var), (err_str_var_size), (err_str), sizeof(err_str));        \
            BAS_LOG_ERROR(("%s\n", (err_str)));                                            \
            goto label;                                                                    \
        }                                                                                  \
    }                                                                                      \
    while (0)

/* if ptr equals NULL, goto given label */
#define BAS_CHECK_PTR_GOTO(ptr, label) \
    do {                               \
        if (NULL == (ptr)) {           \
            goto label;                \
        }                              \
    } while (0)

/* if ptr is NULL,
 *      print err_str
 *      copy err_code to err_code_var
 *      jump to label
 */
#define BAS_CHECK_PTR_ERROR_GOTO(err_str, ptr, err_code_var, err_code, label) \
    do {                                                                      \
        if (NULL == (ptr)) {                                                  \
            err_code_var = err_code;                                          \
            BAS_LOG_ERROR(("%s\n", (err_str)));                               \
            goto label;                                                       \
        }                                                                     \
    }                                                                         \
    while (0)

/* if ptr is NULL
 *      copy err_str into err_str_var
 *      print err_str
 *      copy err_code to err_code_var
 *      jump to label
 */
#define BAS_CHECK_PTR_ERROR_VAR_GOTO(err_str_var, err_str_var_size, err_str, ptr, err_code_var, err_code, label) \
    do {                                                                                                         \
        if (NULL == (ptr)) {                                                                                     \
            STRLCPY((err_str_var), (err_str_var_size), (err_str), sizeof(err_str));                              \
            err_code_var = err_code;                                                                             \
            BAS_LOG_ERROR(("%s\n", (err_str)));                                                                  \
            goto label;                                                                                          \
        }                                                                                                        \
    }                                                                                                            \
    while (0)

/* force error processing:
 *      print err_str
 *      copy err_code to err_code_var
 *      jump to label
 */
#define BAS_TRIGGER_ERROR_GOTO(err_str, err_code_var, err_code, label) \
    do {                                                               \
        err_code_var = err_code;                                       \
        BAS_LOG_ERROR(("%s\n", (err_str)));                            \
        goto label;                                                    \
    }                                                                  \
    while (0)

/* force error processing:
 *      copy err_str into err_str_var
 *      print err_str
 *      copy err_code to err_code_var
 *      jump to label
 */
#define BAS_TRIGGER_ERROR_VAR_GOTO(err_str_var, err_str_var_size, err_str, err_code_var, err_code, label) \
    do {                                                                                                  \
        STRLCPY((err_str_var), (err_str_var_size), (err_str), sizeof(err_str));                           \
        err_code_var = err_code;                                                                          \
        BAS_LOG_ERROR(("%s\n", (err_str)));                                                               \
        goto label;                                                                                       \
    }                                                                                                     \
    while (0)

#define NERROR_TO_ERROR(nerr_code, err_code)      \
    do                                            \
    {                                             \
        if ((nerr_code) == 0) { (err_code) = 0; } \
        else                                      \
        { (err_code) = -1; }                      \
    } while (0);

/* if nerr_code does not equal 0
 *      print err_str
 */
#define BAS_CHECK_NEXUS_ERROR(err_str, nerr_code) \
    do {                                          \
        if (0 != (nerr_code)) {                   \
            BAS_LOG_ERROR(("%s\n", (err_str)));   \
        }                                         \
    }                                             \
    while (0)

/* if nerr_code does not equal 0
 *      print err_str
 *      jump to label
 */
#define BAS_CHECK_NEXUS_ERROR_GOTO(err_str, err_var, nerr_code, label) \
    do {                                                               \
        if (0 != (nerr_code)) {                                        \
            BAS_LOG_ERROR(("%s\n", (err_str)));                        \
            NERROR_TO_ERROR((nerr_code), (err_var));                   \
            goto label;                                                \
        } else {                                                       \
            (err_var) = 0;                                             \
        }                                                              \
    }                                                                  \
    while (0)

/* if nerr_code does not equal 0
 *      copy err_str into err_str_var
 *      print err_str
 *      jump to label
 */
#define BAS_CHECK_NEXUS_ERROR_VAR_GOTO(err_str_var, err_str_var_size, err_str, err_var, nerr_code, label) \
    do {                                                                                                  \
        if (0 != (nerr_code)) {                                                                           \
            STRLCPY((err_str_var), (err_str_var_size), (err_str), sizeof(err_str));                       \
            BAS_LOG_ERROR(("%s\n", (err_str)));                                                           \
            NERROR_TO_ERROR((nerr_code), (err_var));                                                      \
            goto label;                                                                                   \
        } else {                                                                                          \
            (err_var) = 0;                                                                                \
        }                                                                                                 \
    }                                                                                                     \
    while (0)

#define BAS_CHECK_BCC_ERROR           BAS_CHECK_NEXUS_ERROR
#define BAS_CHECK_BCC_ERROR_GOTO      BAS_CHECK_NEXUS_ERROR_GOTO
#define BAS_CHECK_BCC_ERROR_VAR_GOTO  BAS_CHECK_NEXUS_ERROR_VAR GOTO

#define BAS_EVENTLOOP_STOPTIMER(loop, timer)          \
    do {                                              \
        if (NULL != (timer)) {                        \
            BAS_EventLoop_StopTimer((loop), (timer)); \
            (timer) = NULL;                           \
        }                                             \
    } while (0);

#define BAS_EVENTLOOP_STARTTIMER(timer, loop, func, timeout, repeat, context)               \
    do {                                                                                    \
        if (NULL != (timer)) {                                                              \
            BAS_EventLoop_StopTimer((loop), (timer));                                       \
            (timer) = NULL;                                                                 \
        }                                                                                   \
        (timer) = BAS_EventLoop_StartTimer((loop), (func), (timeout), (repeat), (context)); \
    } while (0);

#define BAS_Array_AddStringOrNull(obj, name, str)       \
    do {                                                \
        const char * str2 = (str);                      \
        if ((NULL != (str2)) && (0 < strlen(str2))) {   \
            BAS_Array_AddString((obj), (name), (str2)); \
        } else {                                        \
            BAS_Array_AddNull((obj), (name));           \
        }                                               \
    }                                                   \
    while (0)

#define BAS_Object_AddStringOrNull(obj, name, str)       \
    do {                                                 \
        const char * str2 = (str);                       \
        if ((NULL != (str2)) && (0 < strlen(str2))) {    \
            BAS_Object_AddString((obj), (name), (str2)); \
        } else {                                         \
            BAS_Object_AddNull((obj), (name));           \
        }                                                \
    }                                                    \
    while (0)

#define BAS_Object_AddCountingNumberOrNull(obj, name, num) \
    do {                                                   \
        if (0 < num) {                                     \
            BAS_Object_AddUint32((obj), (name), (num));    \
        } else {                                           \
            BAS_Object_AddNull((obj), (name));             \
        }                                                  \
    }                                                      \
    while (0)

#ifndef _WIN32
#define __FUNCTION__  __extension__ __FUNCTION__
#define DLL_EXPORT
#else
#define DLL_EXPORT    __declspec(dllexport)
#endif

/* mini porting layer */
#undef STRNCPY
#undef STRLCPY
#undef STRNCAT
#undef STRLCAT
#undef STRTOK_R
#undef GMTIME_R
#undef SSCANF
#undef SLEEP
#undef MSLEEP
#undef BMON_LIBRARY_HANDLE
#undef BMON_LIBRARY_OPEN
#undef BMON_LIBRARY_FIND_FUNC
#undef BMON_LIBRARY_CLOSE

#ifdef _WIN32
/* windows */
#define STRNCPY(dest, destsize, src, srcsize)  strncpy_s((dest), ((size_t)(destsize)), (src), ((size_t)(srcsize)))
#define STRNCAT(dest, destsize, src, srcsize)  strncat_s((dest), ((size_t)(destsize)), (src), ((size_t)(srcsize)))
#define STRLCAT(dest, destsize, src, srcsize)  strncat_s((dest), ((size_t)(destsize)), (src), ((size_t)(srcsize)))
#define STRTOK_R(str, tokens, context)         strtok_s((str), (tokens), (context))
#define GMTIME_R(time, tm)                     ((0 == gmtime_s((tm), (time))) ? (tm) : NULL)
#define SSCANF               sscanf_s
#define SLEEP(secs)                            Sleep((secs) * 1000)
#define MSLEEP(msecs)                          Sleep((msecs))
#define BMON_LIBRARY_HANDLE  HINSTANCE
#define BMON_LIBRARY_OPEN(name)                LoadLibraryA((name))
#define BMON_LIBRARY_FIND_FUNC(lib, name)      GetProcAddress((lib), (name))
#define BMON_LIBRARY_CLOSE(lib)                FreeLibrary((lib))
#elif defined (ANDROID)
/* android */
#pragma GCC diagnostic ignored "-Wvariadic-macros"
#define STRNCPY(dest, destsize, src, srcsize)  strncpy((dest), (src), ((size_t)(destsize)))
#define STRLCPY(dest, destsize, src, srcsize)  strlcpy((dest), (src), ((size_t)(destsize)))
#define STRNCAT(dest, destsize, src, srcsize)  strncat((dest), (src), ((size_t)(destsize)))
#define STRLCAT(dest, destsize, src, srcsize)  strlcat((dest), (src), ((size_t)(destsize)))
#define STRTOK_R(str, tokens, context)         strtok_r((str), (tokens), (context))
#define GMTIME_R(time, tm)                     gmtime_r((time), (tm))
#define SSCANF               sscanf
#define SLEEP(secs)                            sleep((secs))
#define MSLEEP(msecs)                          usleep((msecs) * 1000)
#define BMON_LIBRARY_HANDLE  void *
#define BMON_LIBRARY_OPEN(name)                dlopen((name), RTLD_LAZY)
#define BMON_LIBRARY_FIND_FUNC(lib, name)      dlsym((lib), (name))
#define BMON_LIBRARY_CLOSE(lib)                dlclose((lib))
#else /* ifdef _WIN32 */
/* linux */
#include <netdb.h>
#if !defined (__ECOS)
#pragma GCC diagnostic ignored "-Wvariadic-macros"
#endif
#define STRNCPY(dest, destsize, src, srcsize)  strncpy((dest), (src), ((size_t)(destsize)))
#define STRLCPY(dest, destsize, src, srcsize)  strlcpy((dest), (src), ((size_t)(destsize)))
#define STRNCAT(dest, destsize, src, srcsize)  strncat((dest), (src), ((size_t)(destsize)))
#define STRLCAT(dest, destsize, src, srcsize)  strlcat((dest), (src), ((size_t)(destsize)))
#define STRTOK_R(str, tokens, context)         strtok_r((str), (tokens), (context))
#define GMTIME_R(time, tm)                     gmtime_r((time), (tm))
#define SSCANF  sscanf
#define SLEEP(secs)                            sleep((secs))
#define MSLEEP(msecs)                          usleep((msecs) * 1000)
#if defined (__ECOS)
#undef MSLEEP
#define MSLEEP(msecs)                                                   \
    { struct timespec ts;                                               \
      ts.tv_sec = msecs / 1000; ts.tv_nsec = (msecs % 1000) * 10000000; \
      nanosleep(&ts, NULL); }
#endif /* if defined (__ECOS) */
#define BMON_LIBRARY_HANDLE  void *
#define BMON_LIBRARY_OPEN(name)            dlopen((name), RTLD_LAZY)
#define BMON_LIBRARY_FIND_FUNC(lib, name)  dlsym((lib), (name))
#define BMON_LIBRARY_CLOSE(lib)            dlclose((lib))
#endif /* else linux */

#ifdef _WIN32
#define _WINSOCK_API_
#include <Windows.h>
#include <stdint.h> /* portable: uint64_t   MSVC: __int64 */

{ static int gettimeofday(
          struct timeval *  tp,
          struct timezone * tzp
          )
  {
      /*
       * Note: some broken versions only have 8 trailing zero's, the correct epoch has 9 trailing zero's
       * This magic number is the number of 100 nanosecond intervals since January 1, 1601 (UTC)
       * until 00:00:00 January 1, 1970
       */
      static const uint64_t EPOCH = ((uint64_t)116444736000000000ULL);

      SYSTEMTIME system_time;
      FILETIME   file_time;
      uint64_t   time;

      GetSystemTime(&system_time);
      SystemTimeToFileTime(&system_time, &file_time);
      time  = ((uint64_t)file_time.dwLowDateTime);
      time += ((uint64_t)file_time.dwHighDateTime) << 32;

      tp->tv_sec  = (long)((time - EPOCH) / 10000000L);
      tp->tv_usec = (long)(system_time.wMilliseconds * 1000);
      return(0);
  } /* gettimeofday */
}
#endif /* ifdef _WIN32 */

#endif /* __BAS_DEFINES_H__ */
