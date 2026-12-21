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
*      OMCI Wrapper (OW) Inter Process Communication (IPC) definitions and
*        client APIs.
*
*****************************************************************************/

#ifndef _OWIPC_API_H_
#define _OWIPC_API_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcimib_dts.h"
#include "omcicmn_defs.h"
#include "bcm_ipc_api.h"
#include "omci_msg.h"
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_mem.h"
#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#include <stdlib.h>
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Constants and Types ----------------------------------------------- */

/* IPC endpoint and queue definitions. */

/*
 * IPC endpoints use Linux filesystem domain sockets restricted by
 * file permissions. Single-instance application control (e.g. omcicli)
 * is managed via lock file.
 */
#define OMCID_ENDPOINT            "/var/tmp/omcid_ep"
#define MCPD_ENDPOINT             "/var/tmp/mcpd_ep"
#define HTTPD_ENDPOINT            "/var/tmp/httpd_ep"
#define CONSOLED_ENDPOINT         "/var/tmp/consoled_ep"
#define BASGPON_ENDPOINT          "/var/tmp/basgpon_ep"

#define OMCI_RX_Q_NAME            "omcid_rx_q"
#define MCPD_TX_Q_NAME            "mcpd_tx_q"
#define HTTPD_TX_Q_NAME           "httpd_tx_q"
#define CONSOLED_TX_Q_NAME        "consoled_tx_q"
#define BASGPON_TX_Q_NAME         "basgpon_tx_q"

/* IPC message related definitions. */
#define OMCI_IPC_OBJ_BUF_MAXLEN      512
#define OMCI_IPC_OBJ_MAXOIDS         128
#define OMCI_IPC_OBJ_MAXNUM          2000
/* 17 = meId(1) + max number of attrs(16). */
#define OMCI_IPC_OBJ_MAXPARAMS       17
#define OMCI_IPC_FULL_PATH_MAXLEN    256
#define OMCI_IPC_INSIGHT_BUF_MAXLEN  4096

#define OMCI_IPC_ME_DATA \
  UINT32 paramNum; \
  UINT32 objSize; \
  UINT32 extSize; \
  OmciParamExtInfo_t paramInfo[OMCI_IPC_OBJ_MAXPARAMS]; \
  char obj[OMCI_IPC_OBJ_BUF_MAXLEN]; \

typedef enum
{
    MCPD_CLIENT,
    HTTPD_CLIENT,
    CONSOLED_CLIENT,
    BASGPON_CLIENT
} OMCI_IPC_Clients;

typedef enum
{
   OMCI_IPC_RET_SUCCESS = 0,
   OMCI_IPC_RET_ERROR   = -1,
   OMCI_IPC_RET_NOT_FOUND = -2,
   OMCI_IPC_RET_UNSUPPORTED = -3
} OMCI_IPC_RetCode_e;

typedef enum
{
    OMCI_IPC_GPON_LINK_STATUS_CHANGE = 1,
    OMCI_IPC_PM_SYNC_TIME,
    OMCI_IPC_REBOOT_PLOAM,
    OMCI_IPC_EXIT_REQ,
    OMCI_IPC_EXIT_RSP,
    /* ME access. */
    OMCI_IPC_GET_ME_REQ = 11,
    OMCI_IPC_GET_ME_RSP,
    OMCI_IPC_SET_ME_REQ,              /* Obsolete: do not use anymore. */
    OMCI_IPC_SET_ME_RSP,              /* Obsolete: do not use anymore. */
    /* Object access. */
    OMCI_IPC_GET_OBJ_REQ = 21,        /* Obsolete: do not use anymore. */
    OMCI_IPC_GET_OBJ_RSP,             /* Obsolete: do not use anymore. */
    OMCI_IPC_GET_SUPP_OBJ_INFO_REQ,   /* Obsolete: do not use anymore. */
    OMCI_IPC_GET_SUPP_OBJ_INFO_RSP,   /* Obsolete: do not use anymore. */
    OMCI_IPC_GET_ME_LIST_REQ,
    OMCI_IPC_GET_ME_LIST_RSP,
    OMCI_IPC_GET_PARAM_INFO_REQ,
    OMCI_IPC_GET_PARAM_INFO_RSP,
    OMCI_IPC_CVRT_FP_2_PD_REQ,        /* Obsolete: do not use anymore. */
    OMCI_IPC_CVRT_FP_2_PD_RSP,        /* Obsolete: do not use anymore. */
    OMCI_IPC_CVRT_PD_2_FP_REQ,        /* Obsolete: do not use anymore. */
    OMCI_IPC_CVRT_PD_2_FP_RSP,        /* Obsolete: do not use anymore. */
    /* IGMP admission control (IGMP->OMCI). */
    OMCI_IPC_IGMP_ACL_REQ = 41,
    OMCI_IPC_IGMP_ACL_RSP,
    /* MIB reset (OMCI->IGMP). */
    OMCI_IPC_MCPD_MIB_RESET,
    OMCI_IPC_SET_DEBUG_DATA_REQ = 51,
    OMCI_IPC_SET_DEBUG_DATA_RSP,
    OMCI_IPC_GET_DEBUG_FLAGS_REQ,
    OMCI_IPC_GET_DEBUG_FLAGS_RSP,
    OMCI_IPC_SET_DEBUG_FLAGS_REQ,
    OMCI_IPC_SET_DEBUG_FLAGS_RSP,
    /* Reset MOCA statistics (HTTPD->OMCI) */
    OMCI_IPC_STATS_RESET,             /* Obsolete: do not use anymore. */
    /* OMCI Insights. */
    OMCI_IPC_GET_INSIGHTS_REQ = 61,
    OMCI_IPC_GET_INSIGHTS_RSP
} OMCI_IPC_MsgType_e;

typedef struct
{
    UINT32 retCode;
    UINT32 entryNum;
    void   *obj[0];
} omciIpcArrayReplyHdr_t;

typedef struct
{
    MdmObjectId     oid;
    UINT32 meId;
} omciMsgObject_t;

typedef struct
{
    UINT32 retCode;
    char   obj[OMCI_IPC_OBJ_BUF_MAXLEN];
} omciMsgGetObjectReply_t;

typedef struct
{
    MdmObjectId oid;
    UINT32 meId;
    UINT32 opCode;
} omciMsgGetMeObj_t;

typedef struct
{
    UINT32 retCode;
    UINT32 flags;
    OMCI_IPC_ME_DATA
} omciMsgGetMeReply_t;

typedef struct
{
    MdmObjectId oid;
    UINT32 meId;
    OMCI_IPC_ME_DATA
} omciMsgSetMeObj_t;

typedef struct
{
    UINT32 objSize;
    UINT32 extSize;
} omciObjInfo_t;

typedef struct
{
    MdmObjectId oid;
} omciMsgGetParamInfo_t;

typedef struct
{
    char fullPath[OMCI_IPC_FULL_PATH_MAXLEN];
} omciMsgFullPath2PathDesc_t;

typedef struct
{
    UINT32           retCode;
    OmciObjectInfo_t obj;
} omciMsgFullPath2PathDescReply_t;

typedef struct
{
    OmciObjectInfo_t obj;
} omciMsgPathDescr2FullPath_t;

typedef struct
{
    UINT32 retCode;
    char   fullPath[OMCI_IPC_FULL_PATH_MAXLEN];
} omciMsgPathDescr2FullPathReply_t;

typedef struct
{
    UINT32 retCode;
    UINT32 vlan;
} omciMsgMcastAclReply_t;

typedef struct
{
    UINT32 retCode;
    UINT32 debugFlags;
} omciMsgDebugFlagsReply_t;

typedef struct
{
    UINT32 retCode;
    UINT32 len;
    char   buf[0];
} omciMsgInsightsReply_t;

typedef struct
{
    UINT32 retCode;
} omciMsgErrorReply_t;

typedef struct
{
    bcmIpcMsg_t ipcMsg;
    UINT32 retCode;
} omciIpcErrRsp_t;

/*
 * Payload for OMCI_IPC_PM_SYNC_TIME:
 * timePresent == FALSE: full PM reset (legacy behavior).
 * timePresent == TRUE: boundary-only alignment; offsetSeconds is 0-899
 * seconds past the last 15-min boundary; valid when timePresent.
 */
typedef struct
{
    UBOOL8 timePresent;
    UINT16 offsetSeconds;
} OmciPmSyncTimePayload_t;


/* ---- Macro API definitions --------------------------------------------- */

/* Utilize the CMS MEM debugging feature when CMS or BDK is enabled. */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#define omciIpc_alloc(s)  cmsMem_alloc(s, ALLOC_ZEROIZE)
#define omciIpc_free(buf) cmsMem_free(buf)
#else /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#define omciIpc_alloc(s)  malloc(s)
#define omciIpc_free(buf) if (buf != NULL) {free(buf);}
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* Client-side APIs. */
int omciIpc_clientInit(OMCI_IPC_Clients client);
int omciIpc_clientShutdown(void);

int omciIpc_getMeObj(MdmObjectId oid, UINT32 meInst, void **objPP, int *retCodeP,
  omciObjInfo_t *infoP);
int omciIpc_getMeObjNext(MdmObjectId oid, UINT32 meInst, void **nextObjPP,
  int *retCodeP, omciObjInfo_t *infoP);

int omciIpc_getMeList(OmciObjKey **objectInfoListPP, SINT32 *entryNumP);
int omciIpc_getParamInfo(MdmObjectId oid, OmciParamInfo_t **paramInfoListPP,
  SINT32 *entryNumP);
int omciIpc_sendIgmpAdmissionControl(const OmciIgmpMsgBody *igmpReqP,
  int *mcastVlanP,
  int *retCodeP);
int omciIpc_sendDebugData(OmciDebugData *debugDataP,
  int *retCodeP);
int omciIpc_getOmciDebugFlags(UINT32 *debugFlagsP, int *retCodeP);
int omciIpc_setOmciDebugFlags(UINT32 debugFlags, UINT32 *debugFlagsOutP,
  int *retCodeP);

/* OMCI Insight. */
int omciIpc_getOmciInsights(char **bufPP, UINT32 *lenP);

bcmIpcMsgQueue_t *omciIpc_getQ(void);
UINT32 omciIpc_getQueueFd(void);


#endif /* OWIPC_API_H_*/
