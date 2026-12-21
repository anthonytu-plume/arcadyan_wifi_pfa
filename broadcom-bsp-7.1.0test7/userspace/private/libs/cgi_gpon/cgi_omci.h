/***********************************************************************
 *
 *  Copyright (c) 2008-2010  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#ifndef __CGI_OMCI_H__
#define __CGI_OMCI_H__

/* ---- Include Files ----------------------------------------------------- */

#include <stdio.h>
#include <fcntl.h>
#include "cms.h"
#include "cms_msg.h"
#include "omcipkt_defs.h"
#include "omci_ipc.h"
#include "omcisvc_api.h"
#include "cgicmn_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#if defined(__cplusplus)
extern "C" {
#endif

//#define OMCI_CFG_DEBUG

/* Max number of attributes in an ME. */
#define NUM_ATTRS_MAX           16

#define NUM_PACKETS_MAX         NUM_ATTRS_MAX
#define NUM_RETRIES_MAX         5
#define OMCI_RAW_BUFFER_SIZE    256

typedef struct
{
    struct timeval timestamp;
    omciPacket packet;
} omci_raw_buffer_row_t;

/*
 * omciParam is in hexString format, the size needs to be sufficient for
 * max OMCI attribute len (25 byte).
 */
typedef struct
{
    char data[BUFLEN_64];       /* Parsed content. */
} omciParam;

typedef struct
{
    char action[BUFLEN_256];    /* Parsed content. */
    char object[BUFLEN_256];    /* Parsed content. */
    UINT32 paramNum;
    omciParam params[NUM_ATTRS_MAX + 1];    /* attributes + meId field. */
} omciQueryKeys;


/* ---- Macro API definitions --------------------------------------------- */

#define omciReqMsgInit(msg) \
{ \
    msg->type = CMS_MSG_OMCI_COMMAND_REQUEST; \
    msg->src = cgiOmci_getEid(); \
    msg->dst = EID_OMCID; \
    msg->flags_event = 0; \
    msg->dataLength = sizeof(omciPacket); \
    msg->flags_request = 1; \
}

#define omciReqMsgSetDevId(packet, extMsgSet) \
{ \
    packet->devId = (extMsgSet == TRUE) ? \
    OMCI_PACKET_DEV_ID_B : OMCI_PACKET_DEV_ID_A; \
}

#define omciReqMsgSetMsgLen(packet, extMsgSet, extMsgLen) \
{ \
    if (extMsgSet == TRUE) \
    { \
        OMCI_HTONS(&packet->B.msgLen, extMsgLen); \
    } \
}


/* ---- Variable Externs -------------------------------------------------- */

extern UBOOL8 extMsgSet;
extern char connIfName[CMS_IFNAME_LENGTH];
extern UINT8 cgiOmciRawMsgInProgress;
extern omciPacket rawPacket;
extern UBOOL8 getNextInProgress;
extern UINT16 numMsgRx;
extern UINT16 numMsgTx;
extern UINT16 numRetry;
extern UINT16 numSequence;
extern UINT16 tcIdCur;
extern UINT32 dlCurrentImageLen;
extern UINT32 dlImageLen;
extern char *dlImage;
extern UINT8 dlSectionNumber;
extern UINT8 dlWindowSize;


/* ---- Function Prototypes ----------------------------------------------- */

void cgiOmci_setEid(UINT32 eid);
UINT32 cgiOmci_getEid(void);
void cgiOmci_setExtMsgSetMode(UBOOL8 extMsgEnable);
void cgiOmci_convertOmciRowsToHexString(char **bufPP);
CGI_STATUS cgiOmci_getKeyValueByIndex(omciQueryKeys *queryKeys,
  UINT32 index, char *buf, UINT32 bufLen);

CmsRet cgiOmci_handleResponse(const CmsMsgHeader *msgRes);
CmsRet cgiOmci_sendRequest(omciMsgType msgType);
void cgiOmciCfg(omciQueryKeys *queryKeys, FILE *fs);
void cgiOmciRaw(char *query, FILE *fs);
void cgiOmci_queueRawPacket(omciPacket *packet);
CmsRet cgiOmci_sendRawToOmcid(UINT8 *rawmsg, UINT16 rawmsg_len);
void cgiOmciCreate(omciQueryKeys *queryKeys, FILE *fs);
void cgiOmciGetNext(omciQueryKeys *queryKeys, FILE *fs);
int cgiOmciDownloadPre(FILE *fs, int downloadLen);
void cgiOmciDownloadPost(void);
CmsRet cgiOmci_sendDownloadSection(omciPacket *packetRes);
void cgiOmci_getResultMessage(char *msg, UINT16 msgSize);
CmsRet cgiOmci_setParameterValue(omciPacket *packet, SINT32 *msgIndex,
   const UINT16 meOid, const SINT32 paramIndex, const char *paramValue);
void cgiOmci_writeOmciResult(FILE *fs, char *message);
void cgiOmci_writeOmciEnd(FILE *fs);
void cgiOmci_addCrc(omciPacket *packet, CmsEntityId eid);
CmsRet cgiOmci_getParameterValue(const MdmObjectId oid,
  const SINT32 paramIndex, char *paramValue, const UINT16 paramSize);
UBOOL8 cgiOmci_getMeClass(UINT16 oid, UINT16 *meClass);


#if defined(__cplusplus)
}
#endif

#endif  // __CGI_OMCI_H__
