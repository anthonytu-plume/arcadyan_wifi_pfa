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
*      OMCID message helper header file.
*
*****************************************************************************/

#ifndef OMCID_MSGHELPER_H
#define OMCID_MSGHELPER_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef struct
{
    UINT16 fragsCount;
    UINT16 fragsRemain;
    UINT16 expectedSeqNum;
    UINT8 *copyP;
    UINT16 copyLen;
} uploadData_t;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

CmsRet msgHelper_copyFromPacket(omciPacket *packetP, UINT16 msgIndex,
  void *omciObjP, UINT16 attrMask, UINT16 optionalMask, UINT16 setTableBufSize);
CmsRet msgHelper_copyToPacket(omciPacket *packetP, UINT16 msgIndex,
  void *omciObjP, UINT16 *pAttrMask, UINT16 meClass, UINT16 *copyLenP);
CmsRet msgHelper_copyAttrToBuf(UINT8 *bufP, UINT16 bufLen, UINT16 meClass,
  void *omciObjP, UINT8 attrNbr, UINT32 *attrSizeP);
void msgHelper_dumpOmciCmdHdr(omciPacket *packetP);
void msgHelper_dumpMeInfoToCmdBuf(UBOOL8 enableDump, char *fmtP, ...);
void msgHelper_dumpOmciCmdFlush(void);
CmsRet msgHelper_buildAttrBinBufFromNameStr(UINT8 msgType,
  UINT16 meClass, UINT32 attrNum, OmciParamInfo_t *attrInfoListP,
  char *attrNameP, char *attrValStrP, UINT8 *pktBufP, UINT16 pktBufLen,
  UINT16 *offsetP, UINT16 *attrMaskP);

/* MIB upload related functions. */
CmsRet msgHelper_createUploadData(UINT8 devId, UBOOL8 backwardMode,
   UINT16 *msgCountP);
void msgHelper_getUploadData(uploadData_t *uploadInfoP);
void msgHelper_getUploadNextData(UINT16 pktSeqNum, uploadData_t *uploadInfoP);
void msgHelper_updateUploadData(void);
void msgHelper_clearUploadData(void);

UBOOL8 msgHelper_isAttributeTable(UINT16 meClass, UINT16 attrMask);

/* Test result related functions. */
CmsRet msgHelper_buildTestResultMsg(omciPacket *packetP, UINT8 devId,
  UINT16 meClass, UINT16 meId, UINT16 tcId, OmciTestResultType type,
  void *testResultP);


#endif /* OMCID_MSGHELPER_H */
