/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      OMCID MIB helper header file.
*
*****************************************************************************/

#ifndef OMCID_MIBHELPER_H
#define OMCID_MIBHELPER_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicust_defs.h"
#include "omcimib_wrap.h"
#include "owrut_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    OMCI_SOFTWARE_IMAGE_ID = 1,
    OMCI_SOFTWARE_IMAGE_VERSION,
    OMCI_SOFTWARE_IMAGE_COMMIT,
    OMCI_SOFTWARE_IMAGE_ACTIVE,
    OMCI_SOFTWARE_IMAGE_VALID
} OmciSwImgField_e;


/* ---- Macro API definitions --------------------------------------------- */

/* Invalidate attribute values of the given software image instance. */
#define mibHelper_invalidateSwImageAttrs(_inst) \
{ \
    UBOOL8 newState = FALSE; \
\
    mibHelper_modifySoftwareImageObject(((_inst)), \
      OMCI_SOFTWARE_IMAGE_VALID, (char*)&newState); \
    mibHelper_modifySoftwareImageObject((_inst), \
      OMCI_SOFTWARE_IMAGE_ACTIVE, (char*)&newState); \
    mibHelper_modifySoftwareImageObject((_inst), \
      OMCI_SOFTWARE_IMAGE_COMMIT, (char*)&newState); \
    mibHelper_modifySoftwareImageObject((_inst), \
      OMCI_SOFTWARE_IMAGE_VERSION, \
      OMCI_SW_IMAGE_VERDFLT_HEX); \
}


/* ---- Private Types ----------------------------------------------------- */

/*
 * ME 9.1.17 (ONU Time Configuration, class 457) TimeQualificationBlock
 * bit positions - 0-based shifts matching G.988 clause 9.1.17 (1-based
 * notation shown in comments):
 *   bit 16 (1-based) = bit 15 (0-based): time qualification, 1 = UTC
 *   bit 15 (1-based) = bit 14 (0-based): RFC 3339 offset present
 *   bit 14 (1-based): reserved
 *   bit 13 (1-based) = bit 12 (0-based): offset sign, 1 = negative
 *   bits 12-2 (1-based) = bits 11-1 (0-based): 11-bit minutes offset
 *   bit 1 (1-based): reserved
 */
#define TQBLOCK_UTC_BIT      15u
#define TQBLOCK_TZVALID_BIT  14u
#define TQBLOCK_TZNEG_BIT    12u
#define TQBLOCK_TZMIN_SHIFT   1u
#define TQBLOCK_TZMIN_MASK  0x7FFu

typedef struct
{
    UBOOL8 isUtc;
    UBOOL8 tzOffsetValid;
    UBOOL8 tzOffsetNeg;
    UINT16 tzOffsetMin;
} OmciTimeQualBlock_t;


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

UBOOL8 mibHelper_getSoftwareImageAttribute(UINT16 meId,
  OmciSwImgField_e field);
CmsRet mibHelper_modifySoftwareImageObject(UINT16 meId,
  OmciSwImgField_e field, char *pNewState);
UBOOL8 mibHelper_getCurrentIpAddress(UINT16 meOid, UINT16 meId, char *ipStr,
  int maxLen);
CmsRet mibHelper_setOmciMeObject(char *meTypesHexStrP, char *msgTypesHexStrP);
CmsRet mibHelper_updateDataSync(mibDataSyncOp_enum op);
CmsRet mibHelper_setIpHostDhcpInfo(omciIpv4DhcpInfo *dhcpInfoP);
CmsRet mibHelper_setIpHostDhcp6RAInfo(omciIpv6DhcpRAInfo *dhcpRAInfoP);

omciMsgResult mibHelper_checkMeInstExist(UINT16 meClass, UINT32 meInst);
omciMsgResult mibHelper_createOmciObj(UINT16 meClass, UINT32 meInst,
  omciPacket *packetP);
omciMsgResult mibHelper_deleteOmciObj(UINT16 meClass, UINT32 meInst);
omciMsgResult mibHelper_setOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 setTableBufSize);
omciMsgResult mibHelper_getOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP);
omciMsgResult mibHelper_getCurrentOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP);
omciMsgResult mibHelper_getOmciObjTable(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, void **tablePP, UINT32 *tableSizeP);

omciMsgResult mibHelper_getOmciObjLocked(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP);
omciMsgResult mibHelper_getNextOmciObjLocked(UINT16 meClass, UINT32 meInst,
  UINT32 getFlags, omciMeInfo_t *meInfoP, void **omciObjPP);

CmsRet mibHelper_getWholeTableLocked(UINT16 meOid, UINT16 meInst,
  UINT16 attrBit, void **tablePP, UINT32 *tableSizeP);
CmsRet mibHelper_createUploadData(UINT8 devId, UBOOL8 backwardMode,
   UINT16 *msgCountP);

/* ME 9.1.17 (ONU Time Configuration, class 457) helpers. */
void mibHelper_readSyncTimeQualBlock(OmciTimeQualBlock_t *qualP);
UINT8 mibHelper_syncTimeSetClock(UINT16 year, UINT8 month, UINT8 day,
  UINT8 hour, UINT8 minute, UINT8 second,
  const OmciTimeQualBlock_t *qualP);


#endif /* OMCID_MIBHELPER_H */
