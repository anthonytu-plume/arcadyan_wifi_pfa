/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI header file for GPON OMCI protocol, message types, message
*      format, etc.
*
*****************************************************************************/

#ifndef _OMCIPKT_DEFS_H_
#define _OMCIPKT_DEFS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicust_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

/* OMCI protocol related definitions. */

#define OMCI_PACKET_A_HDR_SIZE          8    /* bytes */
#define OMCI_PACKET_A_MSG_SIZE          32   /* bytes */
#define OMCI_PACKET_A_TRAILER_SIZE      8    /* bytes */
#define OMCI_PACKET_MIC_SIZE            4    /* bytes */
#define OMCI_PACKET_B_HDR_SIZE          10   /* bytes */
#define OMCI_PACKET_B_MSG_SIZE_MAX      1966 /* bytes */

#define OMCI_PACKET_ALARM_BITMAP_SIZE   28   /* bytes */
#define OMCI_PACKET_ALARM_NUM_MAX       223  /* (28 * 8) - 1 */

/* OMCI_PACKET_A_HDR_SIZE + OMCI_PACKET_A_MSG_SIZE */
#define OMCI_PACKET_CPCS_SDU_LEN        0x0028
#define OMCI_PACKET_A_SIZE \
(OMCI_PACKET_A_HDR_SIZE + OMCI_PACKET_A_MSG_SIZE + OMCI_PACKET_A_TRAILER_SIZE)
#define OMCI_PACKET_B_SIZE_MAX \
  (OMCI_PACKET_B_HDR_SIZE + OMCI_PACKET_B_MSG_SIZE_MAX + OMCI_PACKET_MIC_SIZE)

#define OMCI_PACKET_PRIORITY(p)     (UINT8)(((p)->tcId[0] & 0x80) >> 7)
#define OMCI_PACKET_TC_ID(p)        (UINT16)((((p)->tcId[0] & 0x7F) << 8) | ((p)->tcId[1]))
#define OMCI_PACKET_TC_ID_PRIO(p)   (UINT16)(((p)->tcId[0] << 8) | ((p)->tcId[1]))
#define OMCI_PACKET_TC_ID_INIT      0x10000
#define OMCI_PACKET_DB(p)           ((p)->msgType & 0x80)
#define OMCI_PACKET_AR(p)           ((p)->msgType & 0x40)
#define OMCI_PACKET_ACK_REQ(p)      (((p)->msgType & 0x40)>>6)
#define OMCI_PACKET_AK(p)           ((p)->msgType & 0x20)
#define OMCI_PACKET_MT(p)           ((p)->msgType & 0x1F)
#define OMCI_PACKET_MT_MAX          32
#define OMCI_PACKET_DEV_ID_A        0x0A
#define OMCI_PACKET_DEV_ID_B        0x0B

#define OMCI_CHECK_DEV_ID_A(p)      ((p)->devId == OMCI_PACKET_DEV_ID_A)
#define OMCI_CHECK_DEV_ID_B(p)      ((p)->devId == OMCI_PACKET_DEV_ID_B)
#define OMCI_PACKET_ME_CLASS(p)     (UINT16)(((p)->classNo[0] << 8) | ((p)->classNo[1]))
#define OMCI_PACKET_ME_INST(p)      (UINT16)(((p)->instId[0] << 8) | ((p)->instId[1]))
#define OMCI_PACKET_SW_IMG_INST(p)  (OMCI_PACKET_ME_INST(p) & 0xFF)

/* Maximum number of attributes per OMCI ME. */
#define OMCI_ME_ATTR_COUNT_MAX      16

/* MSB is index 0. */
#define OMCI_ATTR_BIT(_idx)         (((_idx) <= 15) ? (0x1 << (15 - (_idx))) : 0)

/* Attribute starting byte (0-based) in OMCI message content. */
#define OMCI_CREATE_OVERHEAD        0  /* Req. */
#define OMCI_SET_OVERHEAD           2  /* Req. */
#define OMCI_GET_OVERHEAD_A         3  /* Rsp. */
#define OMCI_GET_OVERHEAD_B         7  /* Rsp. */
#define OMCI_GETNEXT_OVERHEAD       3  /* Rsp. */
#define OMCI_AVC_OVERHEAD           2
#define OMCI_MIB_UPLOAD_OVERHEAD_A  6  /* Rsp. */
#define OMCI_MIB_UPLOAD_OVERHEAD_B  8  /* Rsp. */

#define OMCI_MSG_TYPE_AR(c)       ((c) | 0x40)
#define OMCI_MSG_TYPE_AK(c)       ((c) | 0x20)

/* OMCI operation related definitions. */

#define IS_ONE_BIT_SET(b) (b && !(b & (b - 1)))

#if __BYTE_ORDER == __BIG_ENDIAN
#define OMCI_NTOHS(addr)       (*(UINT16*)addr)
#define OMCI_HTONS(addr, val)  (*(UINT16*)(addr) = (val))
#define OMCI_NTOHL(addr)       (*(UINT32*)addr)
#define OMCI_HTONL(addr, val)  (*(UINT32*)(addr) = (val))

#elif __BYTE_ORDER == __LITTLE_ENDIAN
#define OMCI_NTOHS(addr)\
  ((((*(UINT8*)(addr)) << 8) & 0xFF00) | (*((UINT8*)(addr) + 1)))
#define OMCI_HTONS(addr, val)\
{\
    *(UINT8*)(addr) = (UINT8)(((val) >> 8) & 0xFF);\
    *((UINT8*)(addr) + 1) = (UINT8)((val) & 0xFF);\
}
#define OMCI_NTOHL(addr)\
  (((((UINT32)*((UINT8*)addr)) << 24) & 0xFF000000)\
  | (((UINT32)*((UINT8*)(addr) + 1) << 16) & 0xFF0000)\
  | (((UINT32)*((UINT8*)(addr) + 2) << 8) & 0xFF00)\
  | ((UINT32)*((UINT8*)(addr) + 3)))
#define OMCI_HTONL(addr, val)\
{\
    *(UINT8*)(addr) = (UINT8)(((val) >> 24) & 0xFF);\
    *((UINT8*)(addr) + 1) = (UINT8)(((val) >> 16) & 0xFF);\
    *((UINT8*)(addr) + 2) = (UINT8)(((val) >> 8) & 0xFF);\
    *((UINT8*)(addr) + 3) = (UINT8)((val) & 0xFF);\
}
#else
#error cannot detect endianess
#endif

/*
 * Safely extracts 16-bit and 32-bit values from unaligned,
 * network byte-order (big-endian) wire buffers into
 * host byte order. Operates uniformly across both
 * Little-Endian and Big-Endian host CPUs.
 */
#define OMCI_NTOHS_UNALIGNED(addr) \
  ((UINT16)((((UINT16)((const UINT8*)(addr))[0]) << 8) | \
            (((UINT16)((const UINT8*)(addr))[1]))))

#define OMCI_NTOHL_UNALIGNED(addr) \
  ((UINT32)((((UINT32)((const UINT8*)(addr))[0]) << 24) | \
            (((UINT32)((const UINT8*)(addr))[1]) << 16) | \
            (((UINT32)((const UINT8*)(addr))[2]) << 8)  | \
            (((UINT32)((const UINT8*)(addr))[3]))))

typedef enum
{
    OMCI_ACCESS_TYPE_BLOCKING,
    OMCI_ACCESS_TYPE_NONBLOCKING,
    OMCI_ACCESS_TYPE_MAX,
} omciAccessType;

typedef enum
{
    OMCI_MSG_TYPE_CREATE = 4,
    OMCI_MSG_TYPE_CREATECOMPLETECONNECTION,
    OMCI_MSG_TYPE_DELETE,
    OMCI_MSG_TYPE_DELETECOMPLETECONNECTION,
    OMCI_MSG_TYPE_SET,
    OMCI_MSG_TYPE_GET,
    OMCI_MSG_TYPE_GETCOMPLETECONNECTION,
    OMCI_MSG_TYPE_GETALLALARMS,
    OMCI_MSG_TYPE_GETALLALARMSNEXT,
    OMCI_MSG_TYPE_MIBUPLOAD,
    OMCI_MSG_TYPE_MIBUPLOADNEXT,
    OMCI_MSG_TYPE_MIBRESET,
    OMCI_MSG_TYPE_ALARM,
    OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE,
    OMCI_MSG_TYPE_TEST,
    OMCI_MSG_TYPE_STARTSOFTWAREDOWNLOAD,
    OMCI_MSG_TYPE_DOWNLOADSECTION,
    OMCI_MSG_TYPE_ENDSOFTWAREDOWNLOAD,
    OMCI_MSG_TYPE_ACTIVATESOFTWARE,
    OMCI_MSG_TYPE_COMMITSOFTWARE,
    OMCI_MSG_TYPE_SYNCHRONIZETIME,
    OMCI_MSG_TYPE_REBOOT,
    OMCI_MSG_TYPE_GETNEXT,
    OMCI_MSG_TYPE_TESTRESULT,
    OMCI_MSG_TYPE_GETCURRENTDATA,
    OMCI_MSG_TYPE_SETTABLE
} omciMsgType;

typedef enum
{
    OMCI_MSG_RESULT_SUCCESS = 0,
    OMCI_MSG_RESULT_PROC_ERROR,
    OMCI_MSG_RESULT_NOT_SUPPORTED,
    OMCI_MSG_RESULT_PARM_ERROR,
    OMCI_MSG_RESULT_UNKNOWN_ME,
    OMCI_MSG_RESULT_UNKNOWN_ME_INST,
    OMCI_MSG_RESULT_DEV_BUSY,
    OMCI_MSG_RESULT_ME_INST_EXISTS,
    OMCI_MSG_RESULT_ATTR_FAILED = 9,
    OMCI_MSG_RESULT_MAX
} omciMsgResult;

typedef enum
{
    OMCI_PACKET_PRIORITY_LOW = 0,
    OMCI_PACKET_PRIORITY_HIGH,
    OMCI_PACKET_PRIORITY_MAX
} omciPacketPriority;

typedef struct _StartSoftwareDownloadMsg
{
    UINT8  WindowSize;
    UINT32 ImageSize;
    UINT8  CircuitPackUpdateCount;
    UINT8  SoftwareImageInstanceMsb;
    UINT8  SoftwareImageInstanceLsb;
    UINT8  Padding[24];
} __attribute__ ((packed)) StartSoftwareDownloadMsg_t;

typedef union
{
    StartSoftwareDownloadMsg_t     StartSoftwareDownload;
} OmciReqMsgBody_t;

struct omciPacket_struct
{
    UINT8 tcId[2];
    UINT8 msgType;
    UINT8 devId;
    UINT8 classNo[2];
    UINT8 instId[2];
    union
    {
        struct
        {
            UINT8 msg[OMCI_PACKET_A_MSG_SIZE];
            union
            {
                UINT8 trailer[OMCI_PACKET_A_TRAILER_SIZE];
                struct
                {
                    UINT8 len[4];
                    UINT8 crc[4];
                } t;
            };
        } A;
        struct
        {
            UINT8 msgLen[2];
            UINT8 msg[OMCI_PACKET_B_MSG_SIZE_MAX + OMCI_PACKET_MIC_SIZE];
        } B;
    };
    /* Not part of OMCI message format, used internally for CMS messages */
    UINT32 src_eid;
} __attribute__ ((packed));

typedef struct omciPacket_struct omciPacket;


/* ---- Macro API definitions --------------------------------------------- */

#define OMCI_REQ_PACKET(p) \
  (!(OMCI_PACKET_AK(p) || (OMCI_MSG_TYPE_ALARM == OMCI_PACKET_MT(p)) || \
  (OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE == OMCI_PACKET_MT(p)) || \
  (OMCI_MSG_TYPE_TESTRESULT == OMCI_PACKET_MT(p))))

#define OMCI_PACKET_SIZE(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? OMCI_PACKET_A_SIZE : \
  (OMCI_PACKET_B_HDR_SIZE + OMCI_NTOHS(&(m)->B.msgLen) + OMCI_PACKET_MIC_SIZE))
#define OMCI_PACKET_MSG(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? \
  (m)->A.msg : (m)->B.msg)
#define OMCI_PACKET_MSG_LEN(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? \
  OMCI_PACKET_A_MSG_SIZE : OMCI_NTOHS(&(m)->B.msgLen))
#define OMCI_PACKET_MSG_LEN_MAX(devId) \
  (devId == OMCI_PACKET_DEV_ID_A ? \
  OMCI_PACKET_A_MSG_SIZE : OMCI_PACKET_B_MSG_SIZE_MAX)
#define OMCI_MAX_RSP_MSG_LEN OMCI_PACKET_MSG_LEN_MAX

#define GETRSP_ATTRMASK_OFFSET(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? 1 : 1)
#define GETRSP_OPTATTRMASK_OFFSET(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? 28 : 3)
#define GETRSP_EXEATTRMASK_OFFSET(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? 30 : 5)

#define MIB_UPLOAD_RSP_CONTENT_LEN(devId) \
  (devId == OMCI_PACKET_DEV_ID_A ? \
  (OMCI_PACKET_A_MSG_SIZE - OMCI_MIB_UPLOAD_OVERHEAD_A) : \
  (OMCI_PACKET_B_MSG_SIZE_MAX - OMCI_MIB_UPLOAD_OVERHEAD_B))

#define MIB_UPLOAD_RSP_OVERHEAD_LEN(devId) \
  (devId == OMCI_PACKET_DEV_ID_A ? \
  (OMCI_MIB_UPLOAD_OVERHEAD_A) : \
  (OMCI_MIB_UPLOAD_OVERHEAD_B))

#define MIB_UPLOAD_RSP_SIZE_FIELD_LEN(devId) \
  (devId == OMCI_PACKET_DEV_ID_A ? 0 : 2)

/* Get attribute value overhead. */
#define GETRSP_ATTRVAL_OVERHEAD(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? \
  OMCI_GET_OVERHEAD_A : OMCI_GET_OVERHEAD_B)

#define GET_ALL_ALARMS_NEXT_RSP_B_CONTENT_OFFSET(i) \
  (i * (OMCI_PACKET_ALARM_BITMAP_SIZE + 4))

/*
 * Return pointer to CRC for type A, or MIC location, right after B.msgLen bytes,
 * should be set last before sending message.
 */
#define OMCI_PACKET_CRC(m) \
  ((m)->devId == OMCI_PACKET_DEV_ID_A ? \
  &((m)->A.trailer[4]) : &((m)->B.msg[OMCI_NTOHS(&(m)->B.msgLen)]))

#define ATTR_BYTE_POS(as, idx) (8 * (as - 1 - idx))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIPKT_DEFS_H_ */
