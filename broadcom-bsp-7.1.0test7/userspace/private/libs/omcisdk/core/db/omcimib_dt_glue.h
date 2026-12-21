/***********************************************************************
 *
 *  Copyright (c) 2026 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:omcid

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
*      The Data-Tree (DT) backend lower layer implementation has dependency
*      to the following functions.
*      - cmsMem_alloc, cmsMem_free, cmsMem_strdupFlags, etc.
*      - bcm_common_llist.h.
*      - genutil_rbtree.h/genutil_rbtree.c, the rbtree implementation used
*        internally by the mibLL layer.
*
*****************************************************************************/

#ifndef _OMCIMIB_DT_GLUE_H_
#define _OMCIMIB_DT_GLUE_H_

/* ---- Include Files ----------------------------------------------------- */

#include <stdarg.h>
#include <stddef.h>
#include "os_defs.h"
#include "cms_mem.h"
#include "genutil_rbtree.h"
#include "bcm_common_llist.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define omciMem_alloc(s)          cmsMem_alloc((s), ALLOC_ZEROIZE)
#define omciMem_free(p)           cmsMem_free(p)
#define omciMem_strdup(s)         cmsMem_strdupFlags((s), ALLOC_ZEROIZE)
#define omciMem_freeAndNullPtr(p) do { cmsMem_free(p); (p) = NULL; } while (0)

/*
 * Printf-based logging for the binary-only mibLL layer. Deliberately avoids
 * any dependency on bcmuLog / cmsLog initialization order. The compiled-in
 * vprintf calls cannot be redirected without recompiling mdmlite_core.c, so
 * this is intentional: the mibLL error paths guard against internal
 * programming errors that should never fire in a stable production build.
 * Enable debug messages by defining CC_OMCIDT_DEBUG at compile time.
 */
static inline void omciDtLog_impl(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

#define omciLog_error(fmt, arg...) \
  omciDtLog_impl("OMCIDT ERR[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

#define omciLog_notice(fmt, arg...) \
  omciDtLog_impl("OMCIDT NTC[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

#if defined(CC_OMCIDT_DEBUG)
#define omciLog_debug(fmt, arg...) \
  omciDtLog_impl("OMCIDT DBG[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define omciLog_debug(fmt, arg...)
#endif

/* Parameter validation: log and return _retval if _expr is false. */
#define validateParams(_expr, _retval) \
  do { \
      if (!(_expr)) { \
          omciLog_error("Invalid parameter: " #_expr); \
          return (_retval); \
      } \
  } while (0)


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIMIB_DT_GLUE_H_ */
