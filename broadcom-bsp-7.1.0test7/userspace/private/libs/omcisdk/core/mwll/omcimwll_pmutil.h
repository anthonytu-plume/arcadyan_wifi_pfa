/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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

#ifndef __OMCIMWLL_PMUTIL_H__
#define __OMCIMWLL_PMUTIL_H__

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omciobj_defs.h"
#include "omcicmn_defs.h"
#include "omci_pm_defs.h"
#include "omci_pm_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define getPmObject(oid, objP, dataPP, dataLenP) \
do { \
    if (omciCfg_getPmMode() == OMCI_PM_GET_15_MINUTES) \
    { \
        pmapi_pm_getObject(oid, MEID(objP), \
          (void**)dataPP, dataLenP); \
    } \
    else \
    { \
        pmapi_pm_getCurrentObject(oid, MEID(objP), \
          (void**)dataPP, dataLenP); \
    } \
} while (0)

/* Generic PM Get handler based on the PM schema.
 *   type - PM counter type.
 *   oid - PM object id.
 *   c2oFunc - PM counter to PM object conversion function.
 *   objP - pointer to PM object.
 *   retP - pointer to return code.
 */
#define genericPmStlHandler(type, oid, c2oFunc, objP, retP) \
do { \
    UINT16 dataLen = 0; \
    type *pData = NULL; \
 \
    getPmObject(oid, objP, &pData, &dataLen); \
    if ((dataLen != 0) && (pData != NULL)) \
    { \
        objP->intervalEndTime = pmapi_pm_getIntervalCounter(); \
        c2oFunc(objP, pData); \
        *retP = BCMRET_SUCCESS; \
    } \
    if (pData != NULL) \
    { \
        pmapi_freePmData(pData); \
    } \
} while (0)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

CmsRet rutPm_configPmArc(UINT16 oid, UINT16 meId, UBOOL8 newArc,
  UINT8 newArcInterval, UBOOL8 arcIntervalUpdated);


#endif /* __OMCIMWLL_PMUTIL_H__ */
