/******************************************************************************
 *  Copyright (C) 2020-2023 Broadcom.
 *  The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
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
 *  1. This program, including its structure, sequence and organization,
 *  constitutes the valuable trade secrets of Broadcom, and you shall use all
 *  reasonable efforts to protect the confidentiality thereof, and to use this
 *  information only in connection with your use of Broadcom integrated circuit
 *  products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 *  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS
 *  OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL
 *  IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR
 *  A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET
 *  ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME
 *  THE ENTIRE RISK ARISING OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM
 *  OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY
 *  RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM
 *  HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN
 *  EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1,
 *  WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY
 *  FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 ******************************************************************************/
#ifndef __SHARED_DEBUG_H_
#define __SHARED_DEBUG_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  Bas_DebugUnknown,
  Bas_DebugTraceLevel2,
  Bas_DebugTraceLevel1,
  Bas_DebugMessage,
  Bas_DebugWarning,
  Bas_DebugError,
  Bas_DebugMax
} BasDebugLevel;

typedef enum {
    BAS_Debug_EnvLevel,
    BAS_Debug_EnvDir,
    BAS_Debug_EnvMaxBytes,
    BAS_Debug_EnvMaxFiles,
    BAS_Debug_EnvMax
} BasDebugEnvs;

void Log_PrintMessage(int level, const char* file, unsigned line,  const char* fun, const char* message, ...);
void Log_HexDump(const void* ptr, int len);

// API
void BAS_Log_CheckEnv();
void BAS_Log_SetLevel(int level);
int BAS_Log_GetLevel();
void BAS_Log_SetFileMaxBytes(long int maxBytes);
long int BAS_Log_GetFileMaxBytes();
void BAS_Log_SetFileMaxFiles(int maxCount);
int BAS_Log_GetFileMaxFiles();
int  BAS_Log_SetDirectory(const char * dirname);
const char *BAS_Log_GetDirectory();
void BAS_Log_FileClose(const char * procname);
char* BAS_Log_GetDebugEnvNames(BasDebugEnvs index);

#if defined(__STDC_VERSION__)
# if __STDC_VERSION__ == 199901L || defined BDBG_ANDROID_LOG
#  define BAS_UNWRAP(...) __VA_ARGS__
# endif
#endif
#if !defined(BAS_UNWRAP)
# define BAS_UNWRAP(args...) args
#endif

// Strip the full path in the file name
#define __BAS_FILENAME__ (__builtin_strrchr(__FILE__, '/') ? __builtin_strrchr(__FILE__, '/') + 1 : __FILE__)

#define BAS_LOG_ERROR(fmt) \
    Log_PrintMessage(Bas_DebugError, __BAS_FILENAME__, __LINE__, __FUNCTION__, BAS_UNWRAP fmt)
#define BAS_LOG_TRACE(fmt, ...) \
    Log_PrintMessage(Bas_DebugTraceLevel1, __BAS_FILENAME__, __LINE__, __FUNCTION__, BAS_UNWRAP fmt)
#define BAS_LOG_TRACE2(fmt, ...) \
    Log_PrintMessage(Bas_DebugTraceLevel2, __BAS_FILENAME__, __LINE__, __FUNCTION__, BAS_UNWRAP fmt)
#define BAS_LOG_MSG(fmt, ...) \
    Log_PrintMessage(Bas_DebugMessage, __BAS_FILENAME__, __LINE__, __FUNCTION__, BAS_UNWRAP fmt)
#define BAS_LOG_WARNING(fmt, ...) \
    Log_PrintMessage(Bas_DebugWarning, __BAS_FILENAME__, __LINE__, __FUNCTION__, BAS_UNWRAP fmt)
#define BAS_LOG_HEXDUMP(ptr_len) \
    Log_HexDump(BAS_UNWRAP ptr_len)
#ifdef __cplusplus
}
#endif


#endif  // __SHARED_DEBUG_H_
