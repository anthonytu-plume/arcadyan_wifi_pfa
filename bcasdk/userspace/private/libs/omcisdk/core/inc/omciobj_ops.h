/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      OMCI header file for OMCI Object operation API.
*
*****************************************************************************/

#ifndef _OMCIOBJ_OPS_H_
#define _OMCIOBJ_OPS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "omcimib_dts.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/*
 * Object creation and memory lifecycle management.
 * Caller assumes ownership of objects allocated by omciObj_initObj() or
 * omciObj_dupObj() and is responsible for releasing them via
 * omciObj_freeObj().
 */
BcmRet omciObj_initObj(UINT16 oidMe, void **omciObjPP);
void omciObj_freeObj(void **omciObjPP);
void *omciObj_dupObj(void *omciObjP);

BcmRet omciObj_getParamVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  void **valPP);
BcmRet omciObj_setParamVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  void *inValP);
BcmRet omciObj_getParamValByName(void *omciObjP, char *paramNameP,
  OmciParamInfo_t *paramInfoP, void **valPP);
BcmRet omciObj_setParamValByName(void *omciObjP, char *paramNameP,
  void *inValP);
BcmRet omciObj_getNthParam(void *omciObjP, UINT32 paramIdx,
  OmciParamInfo_t *paramInfoP, void **valPP);
BcmRet omciObj_setNthParamVal(void *omciObjP, UINT32 paramIdx,
  void *inValP);

void omciObj_dumpObj(void *omciObjP);
void omciObj_dumpTaBuf(UINT16 taOid, void *bufP, UINT32 bufSize,
  UINT16 count, UINT16 hexStrLen);


#endif /* _OMCIOBJ_OPS_H_ */
