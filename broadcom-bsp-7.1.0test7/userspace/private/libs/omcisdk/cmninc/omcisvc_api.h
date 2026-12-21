/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:omcid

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
*      OMCI header file for platform-specific glue APIs and definitions, such
*      as memory, timer, messaging, process start/stop, logging, etc.
*
*****************************************************************************/

#ifndef _OMCISVC_API_H_
#define _OMCISVC_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <net/if.h>
#include <signal.h>
#include <string.h>
#include <pthread.h>

#include "omcisdk_dts.h"
#include "cms_utilc.h"
#include "cms_math.h"
#include "tmctl_defs.h"
#include "bcm_ulog.h"
#include "genutil_hexbinary.h"
#include "genutil_bcmstdlib_s.h"
#include "omcicmn_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_INVALID_PID        CMS_INVALID_PID


/* ---- Macro API definitions --------------------------------------------- */

/* OMCISDK uses the following utility APIs provided by other libraries. */

#define omciMem_alloc(s)            cmsMem_alloc(s, ALLOC_ZEROIZE)
#define omciMem_free                cmsMem_free
#define omciMem_checkAndFree(p)     if (p) cmsMem_free(p)
#define omciMem_strdup(s)           cmsMem_strdupFlags(s, ALLOC_ZEROIZE)
#define omciMem_strrep(p,s)         CMSMEM_REPLACE_STRING_FLAGS(p, s, 0)
#define omciMem_freeAndNullPtr(p)   CMSMEM_FREE_BUF_AND_NULL_PTR(p)

/*
 * Replace the string pointer "p" with a bounded copy of a raw binary
 * buffer "buf" of "sz" bytes that has no guaranteed NUL terminator (e.g.
 * as returned by omciUtl_hexStringToBinaryBuf()). Frees the previous
 * value of "p" and, mirroring CMSMEM_REPLACE_STRING()'s behavior on a
 * NULL source, sets "p" to NULL if "buf" is NULL. "buf" itself is left
 * untouched - the caller still owns and must free it separately.
 */
#define omciMem_strrepFromBinBuf(p, buf, sz) \
   do { \
      if ((p) != NULL) { cmsMem_free((p)); } \
      (p) = ((buf) != NULL) ? cmsMem_strndup((char*)(buf), (sz)) : NULL; \
   } while (0)

/*
 * Terminate a raw binary buffer "p" of exactly "sz" bytes (e.g. as
 * returned by omciUtl_hexStringToBinaryBuf(), which allocates no room
 * for a NUL terminator) in place, turning it into a bounded C string.
 * On allocation failure, or if "sz"+1 would overflow, frees "p" and
 * sets it to NULL rather than leaving it unterminated. No-op if "p" is
 * already NULL.
 */
#define omciMem_binBufTerminate(p, sz) \
   do { \
      if ((p) != NULL) { \
         UINT8 *_binBufTmpP = ((sz) < 0xFFFFFFFFU) ? \
           (UINT8*)cmsMem_realloc((p), (sz) + 1) : NULL; \
         if (_binBufTmpP != NULL) { \
            (p) = _binBufTmpP; \
            (p)[(sz)] = '\0'; \
         } else { \
            cmsMem_free((p)); \
            (p) = NULL; \
         } \
      } \
   } while (0)

#define omciUtl_strcmp              cmsUtl_strcmp
#define omciUtl_strncmp             cmsUtl_strncmp
#define omciUtl_strncpy             cmsUtl_strncpy
#define omciUtl_strcat              cmsUtl_strcat
#define omciUtl_strncat             cmsUtl_strncat
#define omciUtl_strstr              cmsUtl_strstr

#define omciUtl_strtol              cmsUtl_strtol
#define omciUtl_strtoul             cmsUtl_strtoul
#define omciUtl_strtol64            cmsUtl_strtol64
#define omciUtl_strtoul64           cmsUtl_strtoul64
#define omciUtl_strcasecmp          cmsUtl_strcasecmp

#define omciUtl_hexStringToBinaryBuf    cmsUtl_hexStringToBinaryBuf
#define omciUtl_binaryBufToHexString    cmsUtl_binaryBufToHexString

#define omciUtl_convertPointOneMicroWattsToOmcidB \
  convertPointOneMicroWattsToOmcidB
#define omciUtl_pointOneMicroWattsTodB  pointOneMicroWattsTodB
					
#define omciTms_get                     cmsTms_get
#define omcitms_deltaInMilliSeconds     cmsTms_deltaInMilliSeconds


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCISVC_API_H_ */
