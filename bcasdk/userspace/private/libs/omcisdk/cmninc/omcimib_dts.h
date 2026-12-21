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

/*****************************************************************************
*    Description:
*
*      Common OMCI MIB data types.
*      Definitions in this file may be used by an external process.
*
*****************************************************************************/

#ifndef _OMCIMIB_DTS_H_
#define _OMCIMIB_DTS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */

#define MAX_OMCI_PARAM_NAME_LENGTH 55

typedef enum
{
   OMCI_ATTR_TYPE_STRING = 0,
   OMCI_ATTR_TYPE_SINT = 1,             /* UINT8, UINT16, UINT32. */
   OMCI_ATTR_TYPE_UINT = 2,             /* SINT8, SINT16, SINT32. */
   OMCI_ATTR_TYPE_BOOLEAN = 3,
   OMCI_ATTR_TYPE_DATE_TIME = 4,        /* Placeholder, not used. */
   OMCI_ATTR_TYPE_BASE64 = 5,           /* Placeholder, not used. */
   OMCI_ATTR_TYPE_HEXBINARY = 6,
   OMCI_ATTR_TYPE_LONG64 = 7,           /* Placeholder, not used. */
   OMCI_ATTR_TYPE_UINT64 = 8
} OmciAttrType;

typedef struct
{
   MdmObjectId       oid;
   UINT32            totalParams;
   UINT32            objSize;
   char              objectName[MAX_OMCI_PARAM_NAME_LENGTH + 1];
   /* Number of table object children (0 for non-parent MEs). */
   UINT16            numChildObjNodes;
} OmciObjectInfo_t;

typedef struct
{
   UINT32         totalParams;
   char           paramName[MAX_OMCI_PARAM_NAME_LENGTH + 1];
   OmciAttrType   type;
   UINT16         attrSize;       /* Attribute size in the ME definition. */
   UINT32         minVal;
   UINT32         maxVal;
   UINT16         offsetInObject; /* Byte offset in the object. */
   UINT16         offsetInMe;     /* Byte offset in the ME definition. */
   char           *defaultValue;
   UBOOL8         writable;
   /*
    * When is TRUE, always set the corresponding attribute value in the
    * OMCI MIB just with "defaultValue" in the OMCI schema, do not initialize
    * the attribute value (for example vendorId or software version) with the
    * information collected from the device.
    */
   UBOOL8         bypassDevInfo;
   /*
    * When is TRUE, attribute contains credential or sensitive data
    * and must be redacted as <redacted> in MIB dumps.
    */
   UBOOL8         isSensitive;
} OmciParamInfo_t;

/* Table object information - maps table object OID to parent ME OID. */
typedef struct
{
   MdmObjectId       tableOid;
   MdmObjectId       parentOid;
    /* Table attribute name in parent. */
   char              tableAttrName[MAX_OMCI_PARAM_NAME_LENGTH + 1];
} OmciTableObjectInfo_t;

/* Definition for the object extended with the content of pointer parameters. */
typedef struct
{
   UINT8  paramType;
   UINT8  extExist;
   UINT16 offsetInObject;
   UINT16 actualSize;
   UINT16 offsetInExt;
} OmciParamExtInfo_t;


/* ---- Macro API definitions --------------------------------------------- */

#define isParamPtrType(t) \
  (((OmciAttrType)(t) == OMCI_ATTR_TYPE_STRING) || \
   ((OmciAttrType)(t) == OMCI_ATTR_TYPE_HEXBINARY) || \
   ((OmciAttrType)(t) == OMCI_ATTR_TYPE_BASE64) || \
   ((OmciAttrType)(t) == OMCI_ATTR_TYPE_DATE_TIME))
#define isParamSize32bit(t) \
  (((OmciAttrType)(t) == OMCI_ATTR_TYPE_SINT) || \
  ((OmciAttrType)(t) == OMCI_ATTR_TYPE_UINT))
#define isOmciParamTypeBool(t) ((t) == OMCI_ATTR_TYPE_BOOLEAN)
#define isOmciParamTypeInt(t) \
  (((t) == OMCI_ATTR_TYPE_SINT) || ((t) == OMCI_ATTR_TYPE_UINT))
#define isOmciParamTypeOctetStr(t) \
  (((t) == OMCI_ATTR_TYPE_STRING) || ((t) == OMCI_ATTR_TYPE_HEXBINARY))
#define isParamSensitive(p) ((p)->isSensitive)

#define OMCI_ATTR_TYPE_STR                                                \
  { "STR", "SINT", "UINT", "BOOL", "DATETIME", "BASE64", "OCTSTR",        \
    "LONG64", "UINT64" };


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIMIB_DTS_H_ */
