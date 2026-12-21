/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:omcid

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
*      OMCI CRUD (Create, Read, Update, Delete) handlers registry API.
*      Provides object-specific CRUD handlers that override default behavior.
*
*****************************************************************************/

#ifndef _OMCI_CBK_UTIL_H_
#define _OMCI_CBK_UTIL_H_

/* ---- Include Files ----------------------------------------------------- */

#include "os_defs.h"
#include "cms_retcodes.h"   /* for CmsRet. */
#include "omci_objectid.h"
#include "omcicmn_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

/* CRUD function signatures. */
typedef CmsRet (*OmciCrudCreateFunc)(void *objP);
typedef CmsRet (*OmciCrudReadFunc)(void *objP);
typedef CmsRet (*OmciCrudUpdateFunc)(void *newObjP, void *currObjP);
typedef CmsRet (*OmciCrudDeleteFunc)(void *objP);

/* CRUD handler entry structure. */
typedef struct OmciCrudHandlerEntry_t
{
    UINT16 oid;                     /* Object identifier (MDMOID_*). */
    OmciCrudCreateFunc createFunc;  /* Create handler (NULL = default). */
    OmciCrudReadFunc readFunc;      /* Read handler (NULL = default). */
    OmciCrudUpdateFunc updateFunc;  /* Update handler (NULL = default). */
    OmciCrudDeleteFunc deleteFunc;  /* Delete handler (NULL = default). */
} OmciCrudHandlerEntry_t;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void *omciUtl_getCrudHandler(UINT16 oid, OmciObjectAction operation);
UBOOL8 omciUtl_isCrudHandlerExisted(UINT16 oid);


#endif /* _OMCI_CBK_UTIL_H_ */
