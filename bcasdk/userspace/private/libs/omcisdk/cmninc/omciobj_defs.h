/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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

#ifndef _OMCIOBJ_DEF_H_
#define _OMCIOBJ_DEF_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_object.h"
#include "omci_objectid.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    MdmObjectId _oid;
    UINT32 managedEntityId;
} OmciGenObject;

typedef OmciGenObject OmciOidMeId;

typedef enum
{
    OBJ_OP_GET,
    OBJ_OP_GETNEXT
} OmciObjOpCode;

/* Unified definition for table object. */
typedef struct
{
    UINT16 _oid;
    UINT32 managedEntityId;
    HEXBINARY entry;
    UINT32 entryId;
} CommonTableObject;

typedef struct
{
    MdmObjectId _oid;
    UINT32 managedEntityId;
    UINT32 intervalEndTime;
    UINT32 thrDataId;
} PmHdObjCmnHdr_t;

/* Common header for both 32bit and 64bit threshold. */
typedef struct
{
    MdmObjectId _oid;
    UINT32 managedEntityId;
} ThrDataCmnHdr_t;

/* Common header for both 32bit and 64bit EXT PM. */
typedef struct
{
    MdmObjectId _oid;
    UINT32 managedEntityId;
    UINT32 intervalEndTime;
    HEXBINARY controlBlock;
} EthFrameExtPmCmnHdr_t;


/* ---- Macro API definitions --------------------------------------------- */

#define setOidMeId(oidMeId, oid, meId) \
{ \
    (oidMeId)._oid = (oid); \
    (oidMeId).managedEntityId = (meId); \
}

#define OID(objP) (((OmciGenObject*)(objP))->_oid)
#define MEID(objP) (((OmciGenObject*)(objP))->managedEntityId)

#define setObjOid(objP, oid) \
  (((OmciGenObject*)(objP))->_oid = (oid))
#define setObjMeId(objP, meId) \
  (((OmciGenObject*)(objP))->managedEntityId = (meId))

#define OMCI_GET_OBJ_OID(_omciObj) ((unsigned int)(*((MdmObjectId*)_omciObj)))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIOBJ_DEF_H_ */
