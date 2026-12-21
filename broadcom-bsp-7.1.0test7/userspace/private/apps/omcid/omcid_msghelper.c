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
*      OMCID OMCI message handling helper functions. A function in this file
*      does not use MIB lock/unlock or MIB related operations.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <errno.h>
#include "owsvc_api.h"
#include "omciutl_cmn.h"
#include "omcimib_wrap.h"
#include "omcid_priv.h"
#include "omcipkt_defs.h"
#include "omcisdk_api.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Control data for MIB upload. The MIB copy is built when the MIB upload
 * command (not upload next) is received.
 */
typedef struct
{
    UINT16 meClass;
    UINT16 meInst;
    UINT16 attrMask;
    UINT32 copiedAttrsLen;
} uploadMeHdr_t;

typedef struct
{
    UINT16 seqNum;              /* 0-based. */
    uploadMeHdr_t firstHdr;     /* First ME hdr in the fragment. */
    uploadMeHdr_t lastHdr;      /* Last ME hdr in the fragment. */
    UINT32 offset;              /* last valid byte in the fragment. */
    UBOOL8 newB;
    UINT8 *bufP;
} uploadFrag_t;

typedef struct
{
    UINT8 devId;                /* A or B. */
    UBOOL8 backwardMode;
    UINT16 fragLen;             /* Length of each fragment. */

    UINT16 fragsCount;          /* Total # of fragments to upload. */
    UINT32 totalInstNum;        /* Total # of ME instances to upload. */

    /* Data used during the upload process. */
    UINT16 fragsRemain;         /* Total # of fragments to upload. */
    UINT16 expectedSeqNum;      /* Expected seqNum (0-based). */
				
    /* Scratchpad used during the copying process. */
    UINT16 meClass;
    UINT16 meInst;
    UINT16 attrMask;
    UINT32 copiedAttrsLen;

    UINT16 curSeqNum;           /* Current seqNum (0-based). */
    UINT16 remains;             /* Remaining bytes in the current mibCopy. */
    UINT16 startOffset;
    UINT16 offset;              /* Current buffer pointer to be copied to. */

    uploadFrag_t mibCopy[OMCI_MIB_UPLOAD_INST_MAX];
} mibUploadCtrl_t;

/* Structure to hold MIB upload attribute copy context. */
typedef struct
{
    /* Pointers to upload rsp content in a mibCopy with specific seqNum. */
    UINT8 *copyP;               /* Current buffer pointer. */
    UINT8 *cmnHdrP;             /* Pointer to ME header (startP + sfLen). */
    UINT8 *startP;

    UINT16 hdrLen;              /* ME Header len in upload rsp content. */
    UINT16 sfLen;               /* Size field length, fixed value. */
} UploadCopyContext_t;

/*
 * OMCI command log (text format) buffer. BUFLEN_1024 is sufficient as
 * the content of Download Section and MIB upload next response are not logged.
 */
typedef struct
{
    UINT32 offset;
    UINT32 max;
    char buf[BUFLEN_1024];
} omciCmdLogBuf_t;


/* ---- Macro API definitions --------------------------------------------- */

#define allocMemBreakOnFail(p, len) \
{ \
    p = cmsMem_alloc(len, ALLOC_ZEROIZE); \
    if (p == NULL) \
    { \
        omciLog_error("Failed to allocate memory, size %d", len); \
        ret = CMSRET_INTERNAL_ERROR; \
        break; \
    } \
}

/* One baseline OMCI upload next response message can only include at most
 * one ME instance, even if there is still room for another ME instance.
 */
#define moveOnBaseline(d, lastMeClass, lastMeInst, curMeClass, curMeInst) \
 ((d == OMCI_PACKET_DEV_ID_A) && ((lastMeClass != 0) && \
   ((lastMeClass != curMeClass) || (lastMeInst != curMeInst))))

#define msgHelperTrace(fmt, arg...) \
{ \
    if (msgHelperTraceEnable) \
    { \
        omciPrintf(fmt, ##arg); \
    } \
}

#define addHdrTrace(ucP, sP, chP, mcP) \
{ \
  msgHelperTrace("\nAdding upload ME hdr at offset=%u " \
    "(start%p, cmnHdr%p, fragHdr%p)\n" \
    "(meClass=%u, meInst=%u, attrMask=0x%04x, devId=0x%x, len=%u)\n", \
    ucP->startOffset, sP, chP, mcP->bufP, \
    ucP->meClass, ucP->meInst, ucP->attrMask, \
    ucP->devId, ucP->copiedAttrsLen); \
  msgHelperTrace( \
    "\n----------------------------------------------------------------\n"); \
}

#define DUMPMEMWIDTH(a, b, c) \
{ \
    if (msgHelperTraceEnable) \
    { \
        omciUtl_dumpMemWidth(a, b, c); \
    } \
}

#define DUMPUPLOADCTRL() \
{ \
    if (msgHelperTraceEnable) \
    { \
        dumpUploadCtrl(); \
    } \
}

#define omcidDumpAttr(allowDump, args...) \
    if (allowDump) \
    { \
        OMCID_DUMP_OMCI(args); \
    }

#define omcidDumpPrintDivider() \
  OMCID_DUMP_OMCI("-----------------------------------------" \
    "-------------------------------\n");


/* ---- Private Function Prototypes --------------------------------------- */

/* Attribute related functions. */
static CmsRet copyAttrToPktBuf(UINT8 *outBufP, UINT16 bufLen, void *attrValP,
  OmciParamInfo_t *paramInfoP, UBOOL8 allowDump);
static CmsRet copyPktBufToAttr(UINT8 *inBufP, OmciParamInfo_t *paramInfoP,
  UINT16 attrSize, UINT8 **outBufPP);
static CmsRet copyTableSizeToPktBuf(UINT8 *bufP, UINT16 bufLen,
  UINT16 meOid, UINT16 meInst, UINT8 attrNbr, UINT32 *attrSizeP,
  UBOOL8 allowDump);
static CmsRet copyOmciObjAttrToPktBuf(UINT8 *bufP, UINT16 bufLen,
  UINT16 meClass, void *omciObjP, UINT8 attrNbr, UINT32 *attrSizeP,
  UBOOL8 allowDump);
static UINT16 getNextAttrPos(UINT16 attrList, UINT16 *curBitPosP);

/* MIB upload related functions. */
static CmsRet addNewFragment(mibUploadCtrl_t *uploadCtlP);
static UINT16 prepAttrList(omciMeInfo_t *meInfoP,
  mibUploadCtrl_t *uploadCtlP);
static UBOOL8 needNewFragment(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t *mibCopyP, UINT32 attrSize, UINT16 hdrLen, UINT16 sfLen);
static void updateFragmentHeader(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP);
static void initAttrCopyContext(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t **mibCopyP, UploadCopyContext_t *ctxP, UINT32 attrSize);
static UBOOL8 handleFragmentTransition(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP);
static UBOOL8 updateUploadState(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t **mibCopyP, UploadCopyContext_t *ctxP, UINT32 attrSize,
  UINT32 paramNbr);
static void finalizeCopy(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP);
static UBOOL8 copyUploadAttrs(omciMeInfo_t *meInfoP, void *omciObjP,
  mibUploadCtrl_t *uploadCtlP);
static SINT32 getUploadMeInfo(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP __attribute__((unused)));
static void dumpUploadCtrl(void);


/* ---- Private Variables ------------------------------------------------- */

#if defined(CC_MSGHELPER_TRACE_DEFAULT_ON)
static UBOOL8 msgHelperTraceEnable = TRUE;
#else
static UBOOL8 msgHelperTraceEnable = FALSE;
#endif

/*
 * OMCI messages are handled by a single thread, therefore no need to
 * consider the concurrent access case for the data defined below.
 */

/* MIB upload control data. */
static mibUploadCtrl_t uploadCtl;

/* OMCI command buffer for logging purpose. */
static omciCmdLogBuf_t omciCmdLogBuf = {.max = BUFLEN_1024, .offset = 0};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  copyAttrToPktBuf
*  PURPOSE:   Copy an OMCI attribute from the object to the packet buffer,
*             byte-order conversion is performed.
*  PARAMETERS:
*      outBufP - pointer to buffer to be copied to.
*      bufLen - available size in outBufP.
*      attrValP - pointer to the attribute value (source).
*      paramInfoP - pointer to the info related to the copied attribute.
*      allowDump - enable/disable attribute dump.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      [NOTE-MIB-INT-STORAGE]
*      In the OMCI MIB object structures (see omci_object.h), integer
*      attributes are stored as fixed-width types: SINT32/UINT32 for any
*      integer attribute (even if attrSize is 1 or 2 bytes), and UINT64
*      for 64-bit attributes. The variables in the MIB are NOT sized based
*      on the wire attribute size. Therefore, attrValP always points to
*      an SINT32, UINT32, or UINT64, making direct dereferencing safe.
*      The bit-shift loop extracts the least significant attrSize bytes
*      in network byte order.
*****************************************************************************/
static CmsRet copyAttrToPktBuf(UINT8 *outBufP, UINT16 bufLen, void *attrValP,
  OmciParamInfo_t *paramInfoP, UBOOL8 allowDump)
{
    UINT32 i;
    UINT32 attrSize = paramInfoP->attrSize;
    CmsRet ret = CMSRET_SUCCESS;

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_DATE_TIME:
        case OMCI_ATTR_TYPE_BASE64:
            if (memcpy_s(outBufP, bufLen, (UINT8*)attrValP, attrSize) != 0)
            {
                /* Should never happen. Log an error and continue. */
                omciLog_error("memcpy_s() failed, bufLen=%u, attrSize=%u",
                  bufLen, attrSize);
            }

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, "%s,\"%s\"",
              (char*)paramInfoP->paramName, (char*)attrValP);
            omcidDumpAttr(allowDump, "  %-32.32s : \"%s\"\n",
              paramInfoP->paramName, (char*)attrValP);

            break;

        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            UINT8 *binP = NULL;
            UINT32 binSize = 0;

            ret = cmsUtl_hexStringToBinaryBuf((char*)attrValP,
              &binP, &binSize);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("cmsUtl_hexStringToBinaryBuf() failed, ret=%d",
                  ret);
            }
            else
            {
                memset(outBufP, 0x0, attrSize);
                if (memcpy_s(outBufP, bufLen, binP, binSize) != 0)
                {
                    /* Should never happen. Log an error and continue. */
                    omciLog_error("memcpy_s() failed, "
                      "bufLen=%u, binSize=%u",
                      bufLen, binSize);
                }
                SHORT_NOTICE("           value: '%s'", (const char *)attrValP);
            }
            cmsMem_free(binP);

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, ",%s,\"%s\"",
              paramInfoP->paramName, (char*)attrValP);
            omcidDumpAttr(allowDump, "  %-32.32s : \"%s\"\n",
              paramInfoP->paramName, (char*)attrValP);

            break;
        }

        case OMCI_ATTR_TYPE_SINT:
        {
            /* See [NOTE-MIB-INT-STORAGE] in header for safe dereference. */
            SINT32 value = *(SINT32*)(attrValP);

            for (i = 0; i < attrSize; i++)
            {
                outBufP[i] = (UINT8)((value >> (8 * (attrSize - 1 - i))) & 0xFF);
            }

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, ",%s,%d",
              paramInfoP->paramName, value);
            omcidDumpAttr(allowDump, "  %-32.32s : %d (0x%X)\n",
              paramInfoP->paramName, value, (UINT32)value);

            break;
        }

        case OMCI_ATTR_TYPE_UINT:
        {
            /* See [NOTE-MIB-INT-STORAGE] in header for safe dereference. */
            UINT32 value = *(UINT32*)(attrValP);

            for (i = 0; i < attrSize; i++)
            {
                outBufP[i] = (UINT8)((value >> (8 * (attrSize - 1 - i))) & 0xFF);
            }

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, ",%s,%u",
              paramInfoP->paramName, value);
            omcidDumpAttr(allowDump, "  %-32.32s : %u (0x%X)\n",
              paramInfoP->paramName, value, value);

            break;
        }

        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            UINT8 value = *(UINT8*)(attrValP);
            outBufP[0] = value;

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, ",%s,%u",
              paramInfoP->paramName, value);
            omcidDumpAttr(allowDump, "  %-32.32s : %u\n",
              paramInfoP->paramName, value);

            break;
        }

        case OMCI_ATTR_TYPE_LONG64:
        case OMCI_ATTR_TYPE_UINT64:
        {
            /* See [NOTE-MIB-INT-STORAGE] in header for safe dereference. */
            UINT64 value = *((UINT64*)attrValP);

            for (i = 0; i < attrSize; i++)
            {
                outBufP[i] = (UINT8)((value >> (8 * (attrSize - 1 - i))) & 0xFF);
            }

            OMCID_DUMP_OMCICMD_MEINFO(allowDump, ",%s,%"PRIu64"",
              paramInfoP->paramName, value);
            omcidDumpAttr(allowDump, "  %-32.32s : %20" PRIu64 "\n",
              paramInfoP->paramName, value);

            break;
        }

        default:
        {
            omciLog_error("Invalid parameter type, %s %d",
              paramInfoP->paramName, paramInfoP->type);
            ret = CMSRET_INTERNAL_ERROR;
            break;
        }
    } /* end of switch on paramInfoP->type */

    return ret;
}

/*****************************************************************************
*  FUNCTION:  copyPktBufToAttr
*  PURPOSE:   Copy an OMCI attribute from the packet buffer to the object,
*             byte-order conversion is performed.
*  PARAMETERS:
*      inBufP - pointer to the input buffer.
*      paramInfoP - pointer to the info related to the copied attribute.
*      attrSize - attribute size.
*      outBufPP - pointer to the output buffer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet copyPktBufToAttr(UINT8 *inBufP, OmciParamInfo_t *paramInfoP,
  UINT16 attrSize, UINT8 **outBufPP)
{
    void *valP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_DATE_TIME:
        case OMCI_ATTR_TYPE_BASE64:
        {
            /* Allocate memory for the new value, add 1 to the size
             * to account for the NULL character at the end of the
             * string.
             */
            allocMemBreakOnFail(valP, attrSize + 1);

            (void)memcpy_s(valP, attrSize, inBufP, attrSize);
            OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,\"%s\"",
              paramInfoP->paramName, (char*)valP);
            omcidDumpAttr(TRUE, "  %-32.32s : \"%s\"\n",
              paramInfoP->paramName, (char*)valP);
            break;
        }

        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            char *hexStr = NULL;

            ret = cmsUtl_binaryBufToHexString(inBufP, attrSize,
              &hexStr);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("cmsUtl_binaryBufToHexString() "
                  "returns error %d", ret);
                cmsMem_free(hexStr);
                break;
            }
            valP = (void*)hexStr;

            OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,\"%s\"",
              paramInfoP->paramName, (char*)valP);
            omcidDumpAttr(TRUE, "  %-32.32s : \"%s\"\n",
              paramInfoP->paramName, (char*)valP);
            break;
        }

        case OMCI_ATTR_TYPE_SINT:
        case OMCI_ATTR_TYPE_UINT:
        {
            UINT32 i;
            UINT32 val32;

            val32 = 0;
            for (i = 0; i < attrSize; i++)
            {
                val32 |= (*(inBufP + i)) << (8 * (attrSize - 1 - i));
            }

            OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,%u",
              paramInfoP->paramName, val32);
            omcidDumpAttr(TRUE, "  %-32.32s : %u (0x%X)\n",
              paramInfoP->paramName, val32, val32);

            allocMemBreakOnFail(valP, sizeof(UINT32));
            *(UINT32*)valP = val32;
            break;
        }

        case OMCI_ATTR_TYPE_LONG64:
        case OMCI_ATTR_TYPE_UINT64:
        {
            UINT32 i;
            UINT64 val64;
            UINT64 byteVal;

            val64 = 0;
            for (i = 0; i < attrSize; i++)
            {
                byteVal = inBufP[i];
                val64 |= byteVal << (8u * (attrSize - 1u - i));
            }

            OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,%"PRIu64"",
              paramInfoP->paramName, val64);
            omcidDumpAttr(TRUE, "  %-32.32s : %20" PRIu64 "\n",
              paramInfoP->paramName, val64);

            allocMemBreakOnFail(valP, sizeof(UINT64));
            *(UINT64*)valP = val64;
            break;
        }

        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            allocMemBreakOnFail(valP, sizeof(UINT8));
            *(UINT8*)valP = *(UINT8*)inBufP;

            OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,%u",
              paramInfoP->paramName, *(UINT8*)valP);
            omcidDumpAttr(TRUE, "  %-32.32s : %u\n",
              paramInfoP->paramName, *(UINT8*)valP);
            break;
        }

        default:
        {
            omciLog_error("invalid parameter type, %s %d",
              paramInfoP->paramName, paramInfoP->type);
            ret = CMSRET_INTERNAL_ERROR;
            break;
        }
    } /* end of switch on paramInfoP->type */

    if (ret == CMSRET_SUCCESS)
    {
        *outBufPP = valP;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  copyTableSizeToPktBuf
*  PURPOSE:   Copy the size (in bytes) of an OMCI table attribute to a buffer.
*  PARAMETERS:
*      bufP - pointer to buffer to be copied to.
*      bufLen - buffer size.
*      meOid - meOid - ME oid.
*      meInst - ME instance.
*      attrNbr - 1-based attribute number starting from MSB.
*      attrSizeP - returned attribute size, fixed to be 4. G.988/A.1.2:
*        4 bytes in OMCI Get Response for the table size.
*      allowDump - enable/disable attribute dump.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet copyTableSizeToPktBuf(UINT8 *bufP, UINT16 bufLen,
  UINT16 meOid, UINT16 meInst, UINT8 attrNbr, UINT32 *attrSizeP,
  UBOOL8 allowDump)
{
    UINT16 attrSize = 4;
    UINT16 attrMask;
    UINT32 tableSize = 0;
    OmciParamInfo_t paramInfo = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (bufP == NULL)
    {
        omciLog_error("Invalid param, bufP is NULL");
        return CMSRET_INTERNAL_ERROR;
    }

    if (attrNbr < 1)
    {
        omciLog_error("Invalid param, attrNbr is %u", attrNbr);
        return CMSRET_INTERNAL_ERROR;
    }

    if ((ret = (CmsRet)omciUtl_getOmciSchemaAttrInfo(meOid, attrNbr,
      &paramInfo)) != CMSRET_SUCCESS)
    {
        omciLog_error("getOmciSchemaAttrInfo() failed, ret=%d",  ret);
        return ret;
    }

    /* Validate attribute size. */
    if (attrSize > bufLen)
    {
        omciLog_error("oid %u attr %s: attrSize %u exceeds bufLen %u",
          meOid, paramInfo.paramName, attrSize, bufLen);
        return CMSRET_RESOURCE_EXCEEDED;
    }

    attrMask = ((UINT16)0x8000 >> (attrNbr - 1));
    (void)mibHelper_getWholeTableLocked(meOid, meInst, attrMask,
      NULL, &tableSize);

    OMCI_HTONL(bufP, tableSize);
    *attrSizeP = attrSize;

    if (allowDump == TRUE)
    {
        OMCID_DUMP_OMCICMD_MEINFO(TRUE, ",%s,%u",
          paramInfo.paramName, tableSize);
        omcidDumpAttr(TRUE, "  %-32.32s : %u (table size) / %u (attr size)\n",
          paramInfo.paramName, tableSize, paramInfo.attrSize);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  copyOmciObjAttrToPktBuf
*  PURPOSE:   Copy an OMCI attribute in an OMCI object to a buffer.
*  PARAMETERS:
*      bufP - pointer to buffer to be copied to.
*      bufLen - buffer size.
*      meClass - ME class.
*      omciObjP - OMCI object.
*      attrNbr - 1-based attribute number starting from MSB.
*      attrSizeP - returned attribute size.
*      allowDump - enable/disable attribute dump.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet copyOmciObjAttrToPktBuf(UINT8 *bufP, UINT16 bufLen,
  UINT16 meClass, void *omciObjP, UINT8 attrNbr, UINT32 *attrSizeP,
  UBOOL8 allowDump)
{
    OmciParamInfo_t paramInfo = {0};
    void *paramValP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (bufP == NULL)
    {
        omciLog_error("Invalid param, bufP is NULL");
        return CMSRET_INTERNAL_ERROR;
    }

    if ((ret = (CmsRet)omciObj_getNthParam(omciObjP, attrNbr, &paramInfo,
      &paramValP)) != CMSRET_SUCCESS)
    {
        omciLog_error("Get parameter %d from meClass %d failed, "
          "ret=%d", attrNbr, meClass, ret);
        return ret;
    }

    /* Validate attribute size. */
    if (paramInfo.attrSize > bufLen)
    {
        omciLog_error("meClass %u attr %s: attrSize %u exceeds bufLen %u",
          meClass, paramInfo.paramName, paramInfo.attrSize, bufLen);
        return CMSRET_RESOURCE_EXCEEDED;
    }
    else if (paramInfo.attrSize == 0)
    {
        omciLog_error("Invalid attr size %d, meClass %d, attr %s",
          paramInfo.attrSize, meClass, paramInfo.paramName);
        return CMSRET_INTERNAL_ERROR;
    }

    SHORT_NOTICE("attrNbr %d: name %s, attrSize %d",
      attrNbr, paramInfo.paramName, paramInfo.attrSize);

    ret = copyAttrToPktBuf(bufP, bufLen, paramValP, &paramInfo, allowDump);

    *attrSizeP = paramInfo.attrSize;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_isAttributeTable
*  PURPOSE:   Check whether the specified ME attribute mask includes a table
*             attribute.
*  PARAMETERS:
*      meClass - ME class.
*      attrMask - attribute mask.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 msgHelper_isAttributeTable(UINT16 meClass, UINT16 attrMask)
{
    UBOOL8 result = FALSE;
    omciMeInfo_t *meInfoP = NULL;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_notice("ME Class %d is not supported", meClass);
    }
    else
    {
        if ((attrMask != 0) && ((attrMask & meInfoP->tableAttrMask) == attrMask))
        {
            return TRUE;
        }
    }

    return result;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_copyToPacket
*  PURPOSE:   Copy an OMCI object to OMCI message.
*  PARAMETERS:
*      packetP - pointer to OMCI message.
*      msgIndex - offset in the OMCI message to start the copy.
*      omciObjP - OMCI object.
*      pAttrMask - pointer to the attribute mask.
*      meClass - ME class.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet msgHelper_copyToPacket(omciPacket *packetP, UINT16 msgIndex,
  void *omciObjP, UINT16 *pAttrMask, UINT16 meClass, UINT16 *copyLenP)
{
    UINT32 attrNbr;
    UINT32 attrSize = 0;
    UINT16 attrMaskSel = 0x8000;
    UINT16 attrMask = *pAttrMask;
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 copyLen = 0;

    omcidDumpPrintDivider();

    SHORT_NOTICE("attrMask = 0x%04X", attrMask);

    /*
     * The Managed Entity identifier, which is an attribute of each managed
     * entity, has no corresponding bit in the attribute mask. Thus, the
     * attributes are counted starting from the first attribute after the
     * Managed Entity identifier. (G.988)
     */
    attrNbr = 1;

    /* Copy requested attributes. */
    while (attrMask && (ret == CMSRET_SUCCESS))
    {
        /* Process if current attribute is selected. */
        if (attrMask & attrMaskSel)
        {
            if (msgIndex >= OMCI_MAX_RSP_MSG_LEN(packetP->devId))
            {
                omciLog_error("Response packet full: msgIndex=%u, max=%u",
                  msgIndex, OMCI_MAX_RSP_MSG_LEN(packetP->devId));
                ret = CMSRET_RESOURCE_EXCEEDED;
                break;
            }

            /* Special handling for table attributes for Get. */
            if (msgHelper_isAttributeTable(meClass,
              (attrMask & attrMaskSel)) == TRUE)
            {
                if (OMCI_MSG_TYPE_GET == OMCI_PACKET_MT(packetP))
                {
                    ret = copyTableSizeToPktBuf(
                      &OMCI_PACKET_MSG(packetP)[msgIndex],
                      (OMCI_MAX_RSP_MSG_LEN(packetP->devId) - msgIndex),
                      OMCI_GET_OBJ_OID(omciObjP),
                      OMCI_PACKET_ME_INST(packetP),
                      attrNbr, &attrSize, TRUE);
                    if (ret != CMSRET_SUCCESS)
                    {
                        omciLog_error("Get attrNbr %u from omciOid %u failed, "
                          "ret=%d", attrNbr, OMCI_GET_OBJ_OID(omciObjP), ret);
                        break;
                    }
                    msgIndex += attrSize;
                    copyLen += attrSize;
                }
                else
                {
                    /* Only GET is expected for table attr in this function. */
                    omciLog_error("Unexpected OMCI msgType %d",
                      OMCI_PACKET_MT(packetP));
                }
            }
            else
            {
                /* Not a table attribute. */
                ret = copyOmciObjAttrToPktBuf(
                  &OMCI_PACKET_MSG(packetP)[msgIndex],
                  (OMCI_MAX_RSP_MSG_LEN(packetP->devId) - msgIndex),
                  meClass, omciObjP, attrNbr,
                  &attrSize, TRUE);
                if (ret != CMSRET_SUCCESS)
                {
                     omciLog_error("Get attrNbr %u from omciOid %u failed, "
                       "ret=%d", attrNbr, OMCI_GET_OBJ_OID(omciObjP), ret);
                     break;
                }

                msgIndex += attrSize;
                copyLen += attrSize;
            }
        }

        attrNbr++;

        /* Clear attrib mask bit for uploaded param. */
        attrMask &= ~attrMaskSel;
        attrMaskSel >>= 1;

    };

    /* Return attribute mask, so the ME can continue on the next
     * packet if possible.
     */
    *pAttrMask = attrMask;
    *copyLenP = copyLen;

    omcidDumpPrintDivider();
    OMCID_DUMP_OMCI("\n");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_copyFromPacket
*  PURPOSE:   Copy OMCI message to an OMCI object.
*  PARAMETERS:
*      packetP - pointer to OMCI message.
*      msgIndex - offset in the OMCI message to start the copy.
*      omciObjP - OMCI object.
*      attrMask - attribute mask.
*      optionalMask - optional attribute mask.
*      setTableBufSize - content length for the set table command.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet msgHelper_copyFromPacket(omciPacket *packetP, UINT16 msgIndex,
  void *omciObjP, UINT16 attrMask, UINT16 optionalMask, UINT16 setTableBufSize)
{
    OmciParamInfo_t paramInfo = {0};
    UINT16 attrMaskBackup = attrMask;
    UINT32 attrNbr;
    UINT32 attrSize;
    UINT8 *outBufP = NULL;
    void *paramValP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omcidDumpPrintDivider();

    /*
     * The Managed Entity identifier, which is an attribute of each managed
     * entity, has no corresponding bit in the attribute mask. Thus, the
     * attributes are counted starting from the first attribute after the
     * Managed Entity identifier. (G.988)
     */
    attrNbr = 1;

    /* Copy requested attributes. */
    while (attrMask && (ret == CMSRET_SUCCESS))
    {
        if (attrMask & 0x8000)
        {
            if ((ret = (CmsRet)omciObj_getNthParam(omciObjP, attrNbr,
              &paramInfo, &paramValP)) != CMSRET_SUCCESS)
            {
                omciLog_error("Get parameter %d from omciOid %d failed, "
                  "ret=%d", attrNbr, OID(((OmciGenObject*)omciObjP)), ret);
                break;
            }

            /* Get attribute size. */
            attrSize = paramInfo.attrSize;

            if ((msgIndex + attrSize) > OMCI_PACKET_MSG_LEN(packetP))
            {
                /*
                 * The following is for the case an OLT implementation is
                 * still based on an older version G.988 specification that
                 * did not include the optional set-by-create attributes
                 * that are available in a later specification.
                 */
                if ((OMCI_MSG_TYPE_CREATE == OMCI_PACKET_MT(packetP)) &&
                  (optionalMask & 0x8000))
                {
                    omciLog_notice("OMCI Create message shorter than expected "
                      "attrMask 0x%x, attr (nbr %d, size %d)\n",
                      attrMaskBackup, attrNbr, attrSize);
                    break;
                }
                else
                {
                    omciLog_error("attribute mask is invalid, "
                      "omciOid %d, mask 0x%x, attr size %d",
                      OID(((OmciGenObject*)omciObjP)),
                      attrMaskBackup, attrSize);
                    ret = CMSRET_RESOURCE_EXCEEDED;
                }
                break;
            }

            if (setTableBufSize != 0)
            {
                attrSize = setTableBufSize;
                if ((msgIndex + attrSize) > OMCI_PACKET_MSG_LEN(packetP))
                {
                    omciLog_error("setTableBufSize is invalid, "
                      "omciOid %d, mask 0x%x, setTableBufSize %d",
                      OID(((OmciGenObject*)omciObjP)),
                      attrMaskBackup, setTableBufSize);
                    ret = CMSRET_RESOURCE_EXCEEDED;
                    break;
                }
            }

            ret = copyPktBufToAttr(&OMCI_PACKET_MSG(packetP)[msgIndex],
              &paramInfo, attrSize, &outBufP);
            if (ret == CMSRET_SUCCESS)
            {
                if ((ret = (CmsRet)omciObj_setNthParamVal(omciObjP, attrNbr,
                  outBufP)) != CMSRET_SUCCESS)
                {
                    omciLog_error("Internal error, ret=%d", ret);
                    omciMem_checkAndFree(outBufP);
                    break;
                }
                else
                {
                    omciMem_checkAndFree(outBufP);
                }
            }

            msgIndex += attrSize;
        }

        attrNbr++;
        attrMask <<= 1;
        optionalMask <<= 1;
    }

    omcidDumpPrintDivider();
    OMCID_DUMP_OMCI("\n");

    return ret;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_dumpMeInfoToCmdBuf
*  PURPOSE:   Dump OMCI information into the command log buffer.
*  PARAMETERS:
*      enableDump - enable/disable dump.
*      fmtP - print format string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_dumpMeInfoToCmdBuf(UBOOL8 enableDump, char *fmtP, ...)
{
    va_list ap;
    UINT32 off = 0;
    UINT32 available = 0;
    int written = 0;

    if (enableDump == TRUE)
    {
        off = omciCmdLogBuf.offset;
        if (off < omciCmdLogBuf.max)
        {
            available = omciCmdLogBuf.max - off;

            va_start(ap, fmtP);
            written = vsnprintf(omciCmdLogBuf.buf + off, available,
              fmtP, ap);
            va_end(ap);

            if (written > 0)
            {
                omciCmdLogBuf.offset = off + (((UINT32)written < available) ?
                  (UINT32)written : (available - 1));
            }
        }
        else
        {
            omciLog_error("Buffer overflow, offset=%u", omciCmdLogBuf.offset);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  msgHelper_dumpOmciCmdHdr
*  PURPOSE:   Dump the OMCI message header in text format to the command log
*             buffer.
*  PARAMETERS:
*      packetP - pointer to OMCI message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_dumpOmciCmdHdr(omciPacket *packetP)
{
    char *msgTypeP = NULL;
    const char *msgNameP = omciUtl_getOmciMsgName(OMCI_PACKET_MT(packetP));
    omciMeInfo_t *meInfoP = NULL;

    meInfoP = omciUtl_getOmciMeInfo(OMCI_PACKET_ME_CLASS(packetP));

    if ((OMCI_MSG_TYPE_ALARM == OMCI_PACKET_MT(packetP)) ||
      (OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE == OMCI_PACKET_MT(packetP)) ||
      (OMCI_MSG_TYPE_TESTRESULT == OMCI_PACKET_MT(packetP)))
    {
        msgTypeP = "omciEvent";
    }
    else if (!(OMCI_PACKET_AK(packetP)))
    {
        msgTypeP = "omciReq";
    }

    msgHelper_dumpMeInfoToCmdBuf(TRUE, "\n%s(%X,%s,%s,%u", msgTypeP,
      packetP->devId, msgNameP, (meInfoP != NULL) ? meInfoP->name : "None",
      OMCI_PACKET_ME_INST(packetP));
}

/*****************************************************************************
*  FUNCTION:  msgHelper_dumpOmciCmdFlush
*  PURPOSE:   Flush the OMCI command log buffer (to console or file).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_dumpOmciCmdFlush(void)
{
    OMCID_DUMP_OMCI("%s);\n\n", omciCmdLogBuf.buf);
    omciCmdLogBuf.offset = 0;
}


/*****************************************************************************
*  FUNCTION:  getNextAttrPos
*  PURPOSE:   Use the attribute mask and current bit position to determine
*             the position of the next attribute in the mask.
*  PARAMETERS:
*      attrList - attribute mask.
*      curBitPosP - (input) current bit position; (output) next bit position.
*  RETURNS:
*      The position (1-16) of the current attribute in the mask, or 0 if none.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getNextAttrPos(UINT16 attrList, UINT16 *curBitPosP)
{
    UINT16 position = omciUtl_bitPosToAttrPos(*curBitPosP);

    if (position > 0)
    {
        /*
         * Scan for next valid bit in attribute list, starting from
         * current position.
         */
        for (; *curBitPosP && position <= (sizeof(UINT16) * 8);
          position++, *curBitPosP >>= 1)
        {
            if (*curBitPosP & attrList)
            {
                /* Found attribute, advance bit position for next call. */
                *curBitPosP >>= 1;
                return position;
            }
        }
    }

    /* No more attributes found. */
     if (position > (sizeof(UINT16) * 8))
     {
         *curBitPosP = 0;
     }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  dumpUploadCtrl
*  PURPOSE:   Debug command.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void dumpUploadCtrl(void)
{
    UINT32 i;
    uploadFrag_t *mibCopyP = NULL;

    omciPrintf(
     "MIB upload data: devId=%u, backwardMode=%d, fragLen=%u\n"
     "fragsCount=%u, totalInstNum=%u, curSeqNum=%u, remains=%u, offset=%u\n"
     "meClass=%u, meInst=%u, attrMask=0x%04x, copiedAttrsLen=%u\n",
     uploadCtl.devId, uploadCtl.backwardMode, uploadCtl.fragLen,
     uploadCtl.fragsCount, uploadCtl.totalInstNum, uploadCtl.curSeqNum,
     uploadCtl.remains, uploadCtl.offset, uploadCtl.meClass,
     uploadCtl.meInst, uploadCtl.attrMask, uploadCtl.copiedAttrsLen);

    for (i = 0; i < OMCI_MIB_UPLOAD_INST_MAX; i++)
    {
        mibCopyP = &uploadCtl.mibCopy[i];
        if (mibCopyP->bufP != NULL)
        {
            omciPrintf("{frag %u: seqNum=%u, bufP=%p, offset=%u, \n"
              "first(meClass=%u, meInst=%u, attrMask=0x%04x, copiedAttrsLen=%u)\n"
              "last (meClass=%u, meInst=%u, attrMask=0x%04x, copiedAttrsLen=%u)}\n",
              i,
              mibCopyP->seqNum, mibCopyP->bufP, mibCopyP->offset,
              mibCopyP->firstHdr.meClass, mibCopyP->firstHdr.meInst,
              mibCopyP->firstHdr.attrMask, mibCopyP->firstHdr.copiedAttrsLen,
              mibCopyP->lastHdr.meClass, mibCopyP->lastHdr.meInst,
              mibCopyP->lastHdr.attrMask, mibCopyP->lastHdr.copiedAttrsLen);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  addNewFragment
*  PURPOSE:   Allocate a new fragment buffer to store the MIB upload content,
*             also update the upload control data.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addNewFragment(mibUploadCtrl_t *uploadCtlP)
{
    UINT8 *bufP = NULL;

    if ((uploadCtlP->curSeqNum + 1) >= OMCI_MIB_UPLOAD_INST_MAX)
    {
        omciLog_error("MIB upload fragment limit reached, curSeqNum=%u",
          uploadCtlP->curSeqNum);
        return CMSRET_RESOURCE_EXCEEDED;
    }

    bufP = cmsMem_alloc(uploadCtlP->fragLen, ALLOC_ZEROIZE);
    if (bufP == NULL)
    {
        omciLog_error("cmsMem_alloc() failed, size %u", uploadCtlP->fragLen);
        return CMSRET_RESOURCE_EXCEEDED;
    }

    uploadCtlP->fragsCount++;

    /* Move the working pointer to the newly created fragment. */
    uploadCtlP->curSeqNum++;

    uploadCtlP->mibCopy[uploadCtlP->curSeqNum].seqNum = uploadCtlP->curSeqNum;
    uploadCtlP->mibCopy[uploadCtlP->curSeqNum].bufP = bufP;
    uploadCtlP->mibCopy[uploadCtlP->curSeqNum].newB = TRUE;

    /* Reset the attrmask and copiedAttrsLen. */
    uploadCtlP->attrMask = 0;
    uploadCtlP->copiedAttrsLen = 0;
    uploadCtlP->remains = uploadCtlP->fragLen;
    uploadCtlP->startOffset = uploadCtlP->offset = 0;

    msgHelperTrace("Adding new fragment, fragsCount=%u, curSeqNum=%u\n",
      uploadCtlP->fragsCount, uploadCtlP->curSeqNum);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  prepAttrList
*  PURPOSE:   Prepare attribute list based on backward compatibility mode.
*  PARAMETERS:
*      meInfoP - pointer to ME info.
*      uploadCtlP - pointer to upload control.
*  RETURNS:
*      Prepared attribute list in bitmask.
*****************************************************************************/
static UINT16 prepAttrList(omciMeInfo_t *meInfoP, mibUploadCtrl_t *uploadCtlP)
{
    UINT16 attrList = meInfoP->mibUploadAttributeList;

    if (uploadCtlP->backwardMode == TRUE)
    {
        /*
         * For backward compatibility, use attributes defined in
         * older OMCI specification.
         */
        attrList &= meInfoP->mibUploadBcAttriList;
    }

    return attrList;
}

/*****************************************************************************
*  FUNCTION:  needNewFragment
*  PURPOSE:   Check if a new fragment is needed for the current attribute.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      mibCopyP - pointer to current fragment.
*      attrSize - size of current attribute.
*      hdrLen - header length.
*      sfLen - size field length.
*  RETURNS:
*      TRUE if new fragment is needed, FALSE otherwise.
*****************************************************************************/
static UBOOL8 needNewFragment(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t *mibCopyP, UINT32 attrSize, UINT16 hdrLen, UINT16 sfLen)
{
    /* Extended message: - check if there is space for one attr, or
     * (overhead + attr).
     * Baseline message - maximum one ME instance in a fragment.
     */
    return moveOnBaseline(uploadCtlP->devId, mibCopyP->lastHdr.meClass,
      mibCopyP->lastHdr.meInst, uploadCtlP->meClass, uploadCtlP->meInst) ||
      (((uploadCtlP->attrMask != 0) && (uploadCtlP->remains < attrSize)) ||
      ((uploadCtlP->attrMask == 0) &&
      (uploadCtlP->remains < (attrSize + hdrLen + sfLen))));
}

/*****************************************************************************
*  FUNCTION:  updateFragmentHeader
*  PURPOSE:   Update the fragment header with current ME information.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      ctxP - pointer to attribute copy context.
*      mibCopyP - pointer to current fragment.
*  RETURNS:
*      None.
*****************************************************************************/
static void updateFragmentHeader(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP)
{
    if ((ctxP->cmnHdrP != NULL) && (ctxP->startP != NULL))
    {
        OMCI_HTONS(&ctxP->cmnHdrP[0], uploadCtlP->meClass);
        OMCI_HTONS(&ctxP->cmnHdrP[2], uploadCtlP->meInst);
        OMCI_HTONS(&ctxP->cmnHdrP[4], uploadCtlP->attrMask);
        if (uploadCtlP->devId == OMCI_PACKET_DEV_ID_B)
        {
            OMCI_HTONS(&ctxP->startP[0], uploadCtlP->copiedAttrsLen);
        }

        addHdrTrace(uploadCtlP, ctxP->startP, ctxP->cmnHdrP, mibCopyP);
    }
    else
    {
        omciLog_error("Invalid cmnHdrP=%p or startP=%p",
          ctxP->cmnHdrP, ctxP->startP);
    }
}

/*****************************************************************************
*  FUNCTION:  initAttrCopyContext
*  PURPOSE:   Initialize context pointers for attribute copying.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      mibCopyP - pointer to pointer to current fragment.
*      ctxP - pointer to attribute copy context.
*      attrSize - size of current attribute.
*  RETURNS:
*      None.
*****************************************************************************/
static void initAttrCopyContext(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t **mibCopyP, UploadCopyContext_t *ctxP, UINT32 attrSize)
{
    /*
     * For baseline message, the remains is 32 bytes. For extended message,
     * need to check whether the remains can accommodate the overhead
     * (8 bytes) + one attribute.
     */
    if ((uploadCtlP->attrMask == 0) &&
      (uploadCtlP->remains >= (attrSize + ctxP->hdrLen + ctxP->sfLen)))
    {
        *mibCopyP = &uploadCtlP->mibCopy[uploadCtlP->curSeqNum];
        ctxP->copyP = ctxP->startP = &(*mibCopyP)->bufP[uploadCtlP->offset];
        uploadCtlP->startOffset = uploadCtlP->offset;
        ctxP->copyP += ctxP->hdrLen;
        ctxP->cmnHdrP = ctxP->startP + ctxP->sfLen;
        uploadCtlP->remains -= ctxP->hdrLen;
        uploadCtlP->offset += ctxP->hdrLen;
    }
}

/*****************************************************************************
*  FUNCTION:  handleFragmentTransition
*  PURPOSE:   Handle the transition to a new fragment when current one is
*             full (baseline and extended), or moving on to another ME
*             intance (baseline).
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      ctxP - pointer to attribute copy context.
*      mibCopyP - pointer to current fragment.
*  RETURNS:
*      TRUE on success, FALSE on error.
*****************************************************************************/
static UBOOL8 handleFragmentTransition(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP)
{
    if ((uploadCtlP->attrMask != 0) && (uploadCtlP->copiedAttrsLen != 0))
    {
        /* Update the header/overhead in the current fragment. */
        updateFragmentHeader(uploadCtlP, ctxP, mibCopyP);
    }
    else
    {
        /* Debug print. No enough room for a single attribute. */
        msgHelperTrace("No room in fragement for an attribute, "
          "attrMask=0x%04x, copiedAttrsLen=%u\n",
          uploadCtlP->attrMask, uploadCtlP->copiedAttrsLen);
        DUMPUPLOADCTRL();
    }

    /* Add a new fragment. */
    if (addNewFragment(uploadCtlP) != CMSRET_SUCCESS)
    {
        omciLog_error("addNewFragment() failed");
        return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  updateUploadState
*  PURPOSE:   Update upload control state after copying an attribute.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      mibCopyP - pointer to pointer to current fragment.
*      ctxP - pointer to attribute copy context.
*      attrSize - size of copied attribute.
*      paramNbr - parameter number.
*  RETURNS:
*      TRUE on success, FALSE on error.
*****************************************************************************/
static UBOOL8 updateUploadState(mibUploadCtrl_t *uploadCtlP,
  uploadFrag_t **mibCopyP, UploadCopyContext_t *ctxP, UINT32 attrSize,
  UINT32 paramNbr)
{
    uploadCtlP->attrMask |= (0x1 << (16 - paramNbr));
    uploadCtlP->copiedAttrsLen += attrSize;

    if (uploadCtlP->remains < attrSize)
    {
        omciLog_error("Upload buffer overflow remains=%u, attrSize=%u",
          uploadCtlP->remains, attrSize);
        return FALSE;
    }

    uploadCtlP->remains -= attrSize;
    uploadCtlP->offset += attrSize;

    ctxP->copyP = &(*mibCopyP)->bufP[uploadCtlP->offset];

    *mibCopyP = &uploadCtlP->mibCopy[uploadCtlP->curSeqNum];
    (*mibCopyP)->lastHdr.meClass = uploadCtlP->meClass;
    (*mibCopyP)->lastHdr.meInst = uploadCtlP->meInst;
    (*mibCopyP)->lastHdr.attrMask = uploadCtlP->attrMask;
    (*mibCopyP)->lastHdr.copiedAttrsLen = uploadCtlP->copiedAttrsLen;
    (*mibCopyP)->offset = uploadCtlP->offset;

    /* Debug print. */
    DUMPUPLOADCTRL();

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  finalizeCopy
*  PURPOSE:   Finalize the copy process by updating final headers.
*  PARAMETERS:
*      uploadCtlP - pointer to upload control.
*      ctxP - pointer to attribute copy context.
*      mibCopyP - pointer to current fragment.
*  RETURNS:
*      None.
*****************************************************************************/
static void finalizeCopy(mibUploadCtrl_t *uploadCtlP,
  UploadCopyContext_t *ctxP, uploadFrag_t *mibCopyP)
{
    msgHelperTrace("\nstartP=%p, copiedAttrsLen=%d\n", ctxP->startP,
      uploadCtlP->copiedAttrsLen);

    DUMPMEMWIDTH(ctxP->startP, uploadCtlP->copiedAttrsLen, 16);

    /* Update the header/overhead in the current fragment. */
    if ((uploadCtlP->attrMask != 0) && (uploadCtlP->copiedAttrsLen != 0))
    {
        updateFragmentHeader(uploadCtlP, ctxP, mibCopyP);

        mibCopyP = &uploadCtlP->mibCopy[uploadCtlP->curSeqNum];
        if (mibCopyP->newB == TRUE)
        {
            mibCopyP->newB = FALSE;
            mibCopyP->firstHdr.meClass = uploadCtlP->meClass;
            mibCopyP->firstHdr.meInst = uploadCtlP->meInst;
            mibCopyP->firstHdr.attrMask = uploadCtlP->attrMask;
            mibCopyP->firstHdr.copiedAttrsLen = uploadCtlP->copiedAttrsLen;
        }

        uploadCtlP->startOffset = uploadCtlP->offset;
        uploadCtlP->totalInstNum++;
    }
    else
    {
        /* No attribute copied for the given ME. Not an error. */
        omciLog_notice("No attribute copied (meClass=%u/meId=%u) "
          "attrMask=0x%04x, copiedAttrsLen=%u",
          uploadCtlP->meClass, uploadCtlP->meInst,
          uploadCtlP->attrMask, uploadCtlP->copiedAttrsLen);

        /* Debug print. */
        DUMPUPLOADCTRL();
    }
}

/*****************************************************************************
*  FUNCTION:  copyUploadAttrs
*  PURPOSE:   Copy attributes from a ME instance to the specified buffer.
*  PARAMETERS:
*      meInfoP - pointer to ME info.
*      omciObjP - pointer to ME object.
*      uploadCtlP - pointer to upload control.
*  RETURNS:
*      TRUE - continue, FALSE - abort on error.
*  NOTES:
*      This function is invoked once for each ME instance.
*
*      MIB upload next response content in extended message set:
*      Content of ME instance 1:
*      11-12 Size of ME instance 1 attribute values included
*            (excluding bytes 11-18)
*      13-14 Entity class of ME instance 1
*      15-16 Entity instance
*      17-18 Attribute mask
*      19-n  Value of first attribute
*            ...
*            Value of last attribute
*
*      Content of ME instance 2:
*      Same as above.
*      ...
*
*      MIB upload next response content in baseline message set:
*       9-10 Entity class of object
*      11-12 Entity instance of object
*      13-14 Attribute mask
*      15-n  Value of of the first attribute
*            ...
*            Value of last attribute
*****************************************************************************/
static UBOOL8 copyUploadAttrs(omciMeInfo_t *meInfoP, void *omciObjP,
  mibUploadCtrl_t *uploadCtlP)
{
    OmciParamInfo_t paramInfo = {0};
    UINT16 attrList = 0;
    void *paramValP = NULL;
    uploadFrag_t *mibCopyP = NULL;
    UINT32 paramNbr = 0;
    UINT32 attrSize;
    UINT16 bitPosition = 0x8000; /* bit position starts on attribute 1. */
    UploadCopyContext_t ctx = {0};
    UBOOL8 continueB = TRUE;
    CmsRet ret = CMSRET_SUCCESS;

    /* Initialize copy context. */
    ctx.hdrLen = MIB_UPLOAD_RSP_OVERHEAD_LEN(uploadCtlP->devId);
    ctx.sfLen = MIB_UPLOAD_RSP_SIZE_FIELD_LEN(uploadCtlP->devId);

    /* Get initial attribute (meId) info of the ME instance. */
    if ((ret = (CmsRet)omciObj_getNthParam(omciObjP, paramNbr, &paramInfo,
      &paramValP)) != CMSRET_SUCCESS)
    {
        omciLog_error("Get parameter %d from OID %d failed, ret=%d",
          paramNbr, OMCI_GET_OBJ_OID(omciObjP), ret);
        return continueB;
    }

    /* Prepare attribute list. */
    attrList = prepAttrList(meInfoP, uploadCtlP);

    /* Initialize upload control. */
    mibCopyP = &uploadCtlP->mibCopy[uploadCtlP->curSeqNum];
    uploadCtlP->attrMask = 0;
    uploadCtlP->copiedAttrsLen = 0;

    /*
     * Walk through each attribute of the ME instance, meId is not
     * counted as an attribute in the upload content.
     */
    while (1)
    {
        /* Get starting attribute position. */
        paramNbr = getNextAttrPos(attrList, &bitPosition);
        if ((paramNbr == 0) || (paramNbr >= paramInfo.totalParams))
        {
            /* No attribute to upload. */
            break;
        }

        /* Get attribute info. */
        if ((ret = (CmsRet)omciObj_getNthParam(omciObjP, paramNbr,
          &paramInfo, &paramValP)) != CMSRET_SUCCESS)
        {
            omciLog_error("get parameter %d from object id %d failed, ret=%d",
              paramNbr, OMCI_GET_OBJ_OID(omciObjP), ret);
            break;
        }

        attrSize = paramInfo.attrSize;

        /* Check if we need a new fragment. */
        if (needNewFragment(uploadCtlP, mibCopyP, attrSize, ctx.hdrLen,
          ctx.sfLen) == TRUE)
        {
            if (!handleFragmentTransition(uploadCtlP, &ctx, mibCopyP))
            {
                continueB = FALSE;
                break;
            }
        }

        /* Initialize context for attribute copying. */
        initAttrCopyContext(uploadCtlP, &mibCopyP, &ctx, attrSize);

        /* Copy the attribute. */
        ret = copyOmciObjAttrToPktBuf(ctx.copyP, uploadCtlP->remains,
          uploadCtlP->meClass, omciObjP, paramNbr, &attrSize, FALSE);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("copyOmciObjAttrToPktBuf failed, ret=%d", ret);
            continueB = FALSE;
            break;
        }

        /* Debug print. */
        DUMPMEMWIDTH(ctx.copyP, attrSize, 16);

        msgHelperTrace("\nattr: name=%s, size=%u, mask=0x%04x, "
          "copyP=%p, offset=%d\n",
          paramInfo.paramName, attrSize, uploadCtlP->attrMask,
          ctx.copyP, uploadCtlP->offset);

        /* Update upload control state. */
        if (!updateUploadState(uploadCtlP, &mibCopyP, &ctx,
          attrSize, paramNbr))
        {
            continueB = FALSE;
            break;
        }
    }

    /* Finalize the copy. */
    finalizeCopy(uploadCtlP, &ctx, mibCopyP);

    return continueB;
}

/*****************************************************************************
*  FUNCTION:  getUploadMeInfo
*  PURPOSE:   Callback function to get MIB upload ME info.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      This function is invoked once for each ME class.
*****************************************************************************/
static SINT32 getUploadMeInfo(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP __attribute__((unused)))
{
    UINT32 meInst;
    UINT32 instCount = 0;
    omciMeInfo_t uploadMeInfo = {0};
    void *omciObjP = NULL;
    omciMsgResult mibRet;
    CmsRet ret = CMSRET_SUCCESS;
    UBOOL8 continueB;

    if (meInfoP->includedInMibUpload == FALSE)
    {
        return 0;
    }

    /* Get all instances for this ME class. */
    ret = mibWrapper_getMeInstNumbyOid(meInfoP->mdmOid, &instCount);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getMeInstNumbyOid() failed, oid=%u, ret=%d",
          meInfoP->mdmOid, ret);
        goto err_out;
    }

    if ((uploadCtl.totalInstNum + instCount) >= OMCI_MIB_UPLOAD_INST_MAX)
    {
        omciLog_error("# of upload ME instances (%u + %u) exceeds limit %u",
          uploadCtl.totalInstNum, instCount, OMCI_MIB_UPLOAD_INST_MAX);
        goto err_out;
    }

    meInst = OMCI_MEID_ALL;
    continueB = TRUE;

    /*
     * Walk through each instance in this ME class. Use MIBACCESS_NOCALLBACK
     * here to just latch a snapshot of the current MIB, without invoking
     * the ME Get callback handlers. The assumption here is that the
     * read-only attributes values in the OMCI MIB are up-to-date. This is
     * achieved by the following approaches:
     *
     * a) omcipmd periodically polls the state data from the lower layer,
     *    and updates the OMCI MIB accordingly. This approach can be
     *    used for attributes that are handled by omcipmd (associated with
     *    AVCs/alarms).
     * b) As part of the MIB Upload processing, before latching the MIB,
     *    invoking Get callback handlers if needed. This approach can be
     *    used for counter-like attributes in non-PM MEs (those attribute
     *    values do not have to be up-to-date until accessed by OMCI Get
     *    or MIB Upload). Note the difference between counter-like attributes
     *    in a non-PM ME and actual counter attributes in a PM ME - while
     *    PM MEs are included in the MIB Upload result, counter attributes
     *    are not. Therefore, during the MIB Upload processing, no need to
     *    invoke Get callback handlers for PM MEs.
     */
    while (instCount && continueB)
    {
        mibRet = mibHelper_getNextOmciObjLocked(meClass, meInst,
          MIBACCESS_NOCALLBACK, &uploadMeInfo, &omciObjP);
        if (mibRet != OMCI_MSG_RESULT_SUCCESS)
        {
            omciLog_error("getNextOmciObjLocked() failed, "
              "meClass=%u, meInst=%u, mibRet=%d", meClass, meInst, mibRet);
            goto err_out;
        }

        uploadCtl.meClass = meClass;
        uploadCtl.meInst = ((OmciGenObject*)omciObjP)->managedEntityId;

        /* Save the ME id in the returned object for traversing. */
        meInst = uploadCtl.meInst;

        msgHelperTrace("Copying (me=%s/meClass=%u/meId=%u/instCount=%u) to "
          "curSeqNum=%u, offset=%u,\n"
          "Current (totalInstNum=%u, fragsCount=%u)\n",
          uploadMeInfo.name, uploadCtl.meClass, uploadCtl.meInst,
          instCount, uploadCtl.curSeqNum, uploadCtl.offset,
          uploadCtl.totalInstNum, uploadCtl.fragsCount);

        continueB = copyUploadAttrs(&uploadMeInfo, omciObjP, &uploadCtl);
        mibWrapper_checkAndFreeObj(omciObjP);

        instCount--;
    }

    if (!continueB || (instCount != 0))
    {
        omciLog_error("%s: copy failed or incomplete, remaining instCount=%u",
          meInfoP->name, instCount);
        goto err_out;
    }

    return 0;

err_out:
    omciLog_error("%s: includedInMibUpload=%d, totalInstNum=%d, instCount=%d",
      meInfoP->name, meInfoP->includedInMibUpload, uploadCtl.totalInstNum,
      instCount);
    return -1;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_createUploadData
*  PURPOSE:   Copy uploadable MEs/attributes OMCI MIB to a list of fragments.
*  PARAMETERS:
*      devId - OMCI message device id.
*      backwardMode - attribute to look up.
*      msgCountP - returned number of MIB upload next commands required.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet msgHelper_createUploadData(UINT8 devId, UBOOL8 backwardMode,
  UINT16 *msgCountP)
{
    UINT32 fragLen;
    UINT8 *bufP = NULL;
    int rc;
    CmsRet ret = CMSRET_SUCCESS;

    /* Allocate the buffer for the first fragment. */
    fragLen = OMCI_MAX_RSP_MSG_LEN(devId);
    bufP = cmsMem_alloc(fragLen, ALLOC_ZEROIZE);
    if (bufP == NULL)
    {
        omciLog_error("failed to allocate memory, size %d", fragLen);
        return CMSRET_INTERNAL_ERROR;
    }

    /* Initialize upload control data. */
    msgHelper_clearUploadData();
    uploadCtl.devId = devId;
    uploadCtl.backwardMode = backwardMode;
    uploadCtl.fragLen = fragLen;
    uploadCtl.fragsCount = 1;

    uploadCtl.remains = fragLen;
    uploadCtl.mibCopy[0].seqNum = 0;
    uploadCtl.mibCopy[0].bufP = bufP;
    uploadCtl.mibCopy[0].newB = TRUE;

    rc = omciUtl_traverseSupportedMeInfo(getUploadMeInfo, NULL);
    if (rc == 0)
    {
        *msgCountP = uploadCtl.fragsCount;
        uploadCtl.fragsRemain = uploadCtl.fragsCount;
        ret = CMSRET_SUCCESS;
    }
    else
    {
        omciLog_error("traverseSupportedMeInfo() failed");
        msgHelper_clearUploadData();
        ret = CMSRET_INTERNAL_ERROR;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_clearUploadData
*  PURPOSE:   Clean up MIB upload control data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_clearUploadData(void)
{
    int i;

    /* Free all pending fragments. */
    for (i = 0; i < OMCI_MIB_UPLOAD_INST_MAX; ++i)
    {
        if (uploadCtl.mibCopy[i].bufP)
        {
            cmsMem_free(uploadCtl.mibCopy[i].bufP);
            uploadCtl.mibCopy[i].bufP = NULL;
        }
    }

    /* Initialize MIB upload variables. */
    memset(&uploadCtl, 0x0, sizeof(uploadCtl));
}

/*****************************************************************************
*  FUNCTION:  msgHelper_getUploadData
*  PURPOSE:   GET upload MIB data.
*  PARAMETERS:
*      pktSeqNum - 0-based command sequence number.
*      uploadDataP - MIB upload data summary.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_getUploadData(uploadData_t *uploadDataP)
{
    uploadDataP->copyP = NULL;
    uploadDataP->copyLen = 0;
    uploadDataP->fragsCount = uploadCtl.fragsCount;
    uploadDataP->expectedSeqNum = uploadCtl.expectedSeqNum;
    uploadDataP->fragsRemain = uploadCtl.fragsRemain;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_getUploadNextData
*  PURPOSE:   GET upload MIB data for the given command sequence number.
*  PARAMETERS:
*      pktSeqNum - 0-based command sequence number.
*      uploadDataP - MIB upload data summary.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_getUploadNextData(UINT16 pktSeqNum, uploadData_t *uploadDataP)
{
    if (pktSeqNum != uploadCtl.expectedSeqNum)
    {
        uploadDataP->copyP = NULL;
        uploadDataP->copyLen = 0;
        omciLog_error("Unexpected seq#=%d, expected=%d",
          pktSeqNum, uploadCtl.expectedSeqNum);
    }
    else if ((pktSeqNum < uploadCtl.fragsCount) &&
      (pktSeqNum < OMCI_MIB_UPLOAD_INST_MAX))
    {
        uploadDataP->copyP = uploadCtl.mibCopy[pktSeqNum].bufP;
        uploadDataP->copyLen = uploadCtl.mibCopy[pktSeqNum].offset;
    }
    else
    {
        uploadDataP->copyP = NULL;
        uploadDataP->copyLen = 0;
        omciLog_error("Invalid seq#=%d, fragsCount=%u",
          pktSeqNum, uploadCtl.fragsCount);
    }

    uploadDataP->fragsCount = uploadCtl.fragsCount;
    uploadDataP->expectedSeqNum = uploadCtl.expectedSeqNum;
    uploadDataP->fragsRemain = uploadCtl.fragsRemain;

    if (uploadDataP->fragsCount == 0)
    {
        omciLog_error("MIB Upload is not in progress");
    }

    if (uploadDataP->copyLen == 0)
    {
        omciLog_error("Invalid copyLen=0");
    }
}

/*****************************************************************************
*  FUNCTION:  msgHelper_updateUploadData
*  PURPOSE:   Update the MIB upload control data, this function is called
*             after the successful processing of a MIB upload next command.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void msgHelper_updateUploadData(void)
{
    uploadCtl.fragsRemain--;
    uploadCtl.expectedSeqNum++;

    if (!uploadCtl.fragsRemain)
    {
        omciLog_notice("End of MIB upload");
        msgHelper_clearUploadData();
    }
}

/*****************************************************************************
*  FUNCTION:  convertAttrStrtoBinBuf
*  PURPOSE:   Convert the attribute value to binary buffer, and copy the buffer
*             OMCI message content.
*  PARAMETERS:
*      paramInfoP - pointer to OMCI parameter info.
*      attrValStrP - attribute value as text string.
*      pktBufP - OMCI packet message content to be updated.
*      pktBufLen - OMCI packet message content size.
*      offsetP - the starting point in pktBufP where the attribute is copied to.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet convertAttrStrtoBinBuf(OmciParamInfo_t *paramInfoP,
  char *attrValStrP, UINT8 *pktBufP, UINT16 pktBufLen, UINT16 *offsetP)
{
    void *valP = NULL;
    UBOOL8 val8;
    UINT32 val32;
    UINT64 val64;
    char *token = NULL;
    char seps[] = "\"";
    char *saveP = NULL;

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_DATE_TIME:
        case OMCI_ATTR_TYPE_BASE64:
        {
            token = strtok_r(attrValStrP, seps, &saveP);
            if (token == NULL)
            {
                omciLog_error("Invalid string attr value \"%s\"", attrValStrP);
                break;
            }
            valP = (void*)token;
            break;
        }

        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            token = strtok_r(attrValStrP, seps, &saveP);
            if (token == NULL)
            {
                omciLog_error("Invalid hexbinary attr value \"%s\"", attrValStrP);
                break;
            }
            valP = (void*)token;
            break;
        }

        case OMCI_ATTR_TYPE_SINT:
        case OMCI_ATTR_TYPE_UINT:
        {
            char *endP = NULL;
            unsigned long longVal;

            errno = 0;
            longVal = strtoul(attrValStrP, &endP, 0);
            if (errno != 0 || endP == attrValStrP || *endP != '\0' ||
              (UINT32)longVal != longVal)
            {
                omciLog_error("Invalid integer attr value \"%s\"", attrValStrP);
                break;
            }
            val32 = (UINT32)longVal;
            valP = (void*)&val32;
            break;
        }

        case OMCI_ATTR_TYPE_LONG64:
        {
            if (cmsUtl_strtol64(attrValStrP, NULL, 0, (SINT64*)&val64) != CMSRET_SUCCESS)
            {
                omciLog_error("Invalid integer attr value \"%s\"", attrValStrP);
                break;
            }
            valP = (void*)&val64;
            break;
        }

        case OMCI_ATTR_TYPE_UINT64:
        {
            if (cmsUtl_strtoul64(attrValStrP, NULL, 0, (UINT64*)&val64) != CMSRET_SUCCESS)
            {
                omciLog_error("Invalid integer attr value \"%s\"", attrValStrP);
                break;
            }
            valP = (void*)&val64;
            break;
        }

        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            if (strcasecmp(attrValStrP, "TRUE") == 0 || strcmp(attrValStrP, "1") == 0)
            {
                val8 = TRUE;
            }
            else if (strcasecmp(attrValStrP, "FALSE") == 0 || strcmp(attrValStrP, "0") == 0)
            {
                val8 = FALSE;
            }
            else
            {
                omciLog_error("Invalid boolean attr value \"%s\"", attrValStrP);
                break;
            }
            valP = (void*)&val8;
            break;
        }

        default:
        {
            omciLog_error("invalid parameter type, %s %d",
              paramInfoP->paramName, paramInfoP->type);
            break;
        }
    }

    if (valP == NULL)
    {
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (pktBufLen < ((*offsetP) + paramInfoP->attrSize))
    {
        omciLog_error("Insufficient buffer size, "
          "offset=%u, pktBufLen=%u, attrSize=%u",
          *offsetP, pktBufLen, paramInfoP->attrSize);
        return CMSRET_INTERNAL_ERROR;
    }

    copyAttrToPktBuf(pktBufP + (*offsetP), pktBufLen - (*offsetP),
      valP, paramInfoP, FALSE);
    (*offsetP) += paramInfoP->attrSize;
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_buildAttrBinBufFromNameStr
*  PURPOSE:   For a given attribute (name and value, both in text), convert
*             the attribute value to binary buffer, and copy the buffer to
*             the given offset in the OMCI message.
*  PARAMETERS:
*      msgType - OMCI message type.
*      meClass - ME class.
*      attrNum - total number of attributes.
*      attrInfoListP - pointer to the attribute info list.
*      attrNameP - attribute name.
*      attrValStrP - attribute value as text string.
*      pktBufP - OMCI packet message content to be updated.
*      pktBufLen - OMCI packet message content size.
*      offsetP - OMCI packet message content offset.
*      attrMaskP - resulting attribute mask.
*  RETURNS:
*      CMSRET_SUCCESS - attribute found and value (if applicable) converted.
*      CMSRET_INVALID_ARGUMENTS - invalid attrNum, unknown msgType, attribute
*        not found, or attribute value conversion failed.
*      CMSRET_INTERNAL_ERROR - buffer too small to hold converted value.
*  NOTES:
*      The attribute mask bit is set only when the attribute is successfully
*      processed; on error it is left unchanged so the caller can detect
*      partial builds.
*****************************************************************************/
CmsRet msgHelper_buildAttrBinBufFromNameStr(UINT8 msgType, UINT16 meClass,
  UINT32 attrNum, OmciParamInfo_t *attrInfoListP,
  char *attrNameP, char *attrValStrP, UINT8 *pktBufP, UINT16 pktBufLen,
  UINT16 *offsetP, UINT16 *attrMaskP)
{
    OmciParamInfo_t *attrInfoP = attrInfoListP + 1; /* Skip ME ID. */
    UINT16 bitMask = 0;
    UINT32 idx;
    CmsRet ret = CMSRET_SUCCESS;

    if (attrNum <= 1)
    {
        omciLog_error("Invalid attrNum %u", attrNum);
        return CMSRET_INVALID_ARGUMENTS;
    }

    for (idx = 0; idx < (attrNum - 1); idx++, attrInfoP++)
    {
        if (strcasecmp(attrInfoP->paramName, attrNameP) == 0)
        {
            bitMask = (UINT16)(0x8000 >> idx) & 0xFFFF;

            if ((msgType == OMCI_MSG_TYPE_CREATE) ||
              (msgType == OMCI_MSG_TYPE_SET) ||
              (msgType == OMCI_MSG_TYPE_SETTABLE))
            {
                ret = convertAttrStrtoBinBuf(attrInfoP, attrValStrP,
                  pktBufP, pktBufLen, offsetP);
                if (ret != CMSRET_SUCCESS)
                {
                    omciLog_error("convertAttrStrtoBinBuf() failed");
                    return ret;
                }
            }
            else if (msgType == OMCI_MSG_TYPE_ATTRIBUTEVALUECHANGE)
            {
                /*
                 * Clause A.2.20/A.3.20: The AVC message for a table
                 * attribute does not contain an attribute value,
                 * only a mask.
                 */
                if (msgHelper_isAttributeTable(meClass, bitMask) != TRUE)
                {
                    ret = convertAttrStrtoBinBuf(attrInfoP, attrValStrP,
                      pktBufP, pktBufLen, offsetP);
                    if (ret != CMSRET_SUCCESS)
                    {
                        omciLog_error("convertAttrStrtoBinBuf() failed");
                        return ret;
                    }
                }
            }
            else if ((msgType == OMCI_MSG_TYPE_GET) ||
              (msgType == OMCI_MSG_TYPE_GETNEXT) ||
              (msgType == OMCI_MSG_TYPE_GETCURRENTDATA))
            {
                /* Get messages just need attrMask; no conversion needed. */
            }
            else
            {
                omciLog_error("msgType %d is not applicable", msgType);
                return CMSRET_INVALID_ARGUMENTS;
            }

            /* Set mask bit only after successful processing. */
            *attrMaskP |= bitMask;
            return CMSRET_SUCCESS;
        }
    }

    omciLog_error("Attribute %s not found", attrNameP);

    return CMSRET_INVALID_ARGUMENTS;
}

/*****************************************************************************
*  FUNCTION:  buildOpticalTestResult
*  PURPOSE:   Build OMCI test result content.
*  PARAMETERS:
*      bufP - pointer to the test result content in an OMCI packet.
*      bufLen - available size in bufP.
*      OmciTestResultTypeValueList - list of test results reported by OMCI PM.
*  RETURNS:
*      Number of bytes written.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 buildOpticalTestResult(UINT8 *bufP, UINT16 bufLen,
  OmciTestResultTypeValueList *resultP)
{
    UINT8 i = 0;
    UINT16 offset = 0;
    UINT16 totalCount = (resultP->count * 3);

    if (bufLen < totalCount)
    {
        omciLog_error("bufLen %u is less than totalCount %u",
          bufLen, totalCount);
        return 0;
    }

    for (i = 0; i < resultP->count; i++)
    {
        bufP[offset++] = resultP->entry[i].type;
        bufP[offset++] = (UINT8)((resultP->entry[i].value >> 8) & 0xff);
        bufP[offset++] = (UINT8)((resultP->entry[i].value) & 0xff);
    }

    return offset;
}

/*****************************************************************************
*  FUNCTION:  buildIcmpTestResult
*  PURPOSE:   Build OMCI test result content.
*  PARAMETERS:
*      bufP - pointer to the test result content in an OMCI packet.
*      bufLen - available size in bufP.
*      OmciIcmpTestResult - list of internal test results.
*  RETURNS:
*      Number of bytes written.
*  NOTES:
*       The content uses the baseline OMCI message format.
*****************************************************************************/
static UINT16 buildIcmpTestResult(UINT8 *bufP, UINT16 bufLen,
  OmciIcmpTestResult *resultP)
{
    UINT8 i;
    UINT16 offset = 0, totalCount = 0;
    UINT8 addrLen;

    switch (resultP->resultType)
    {
    case OMCI_ICMP_TEST_RESULT_TYPE_TIME_OUT:
    case OMCI_ICMP_TEST_RESULT_TYPE_NOT_RESOLVED:
        totalCount = 2;
        if (bufLen >= totalCount)
        {
            bufP[offset++] = resultP->resultType;
            /* # of meaningful bytes = 0. */
            bufP[offset++] = 0;
        }
        else
        {
            omciLog_error("Insufficient buffer size, "
              "bufLen=%u, totalCount=%u", bufLen, totalCount);
        }
        break;
    case OMCI_ICMP_TEST_RESULT_TYPE_ICMP_ECHO_RSP:
        totalCount = 2 + (resultP->icmpEchoRsp.count * 2);
        if (bufLen >= totalCount)
        {
            bufP[offset++] = resultP->resultType;
            /* # of meaningful bytes = # of ping * 2 (# of bytes for response delay). */
            bufP[offset++] = resultP->icmpEchoRsp.count * 2;
            for (i = 0; i < resultP->icmpEchoRsp.count; i++)
            {
                bufP[offset++] = (resultP->icmpEchoRsp.rspDelay[i] >> 8) & 0xff;
                bufP[offset++] = resultP->icmpEchoRsp.rspDelay[i] & 0xff;
            }
        }
        else
        {
            omciLog_error("Insufficient buffer size, "
              "bufLen=%u, totalCount=%u", bufLen, totalCount);
        }
        break;
    case OMCI_ICMP_TEST_RESULT_TYPE_ICMP_TIME_EXCEED:
        addrLen = (resultP->icmpTimeExceedRsp.af == AF_INET6) ?
          OMCI_IPV6_ADDR_LEN : OMCI_IPV4_ADDR_LEN;
        totalCount = 2 + (resultP->icmpTimeExceedRsp.count * addrLen);
        if (bufLen >= totalCount)
        {
            bufP[offset++] = resultP->resultType;
            /* # of meaningful bytes = # of nexthop * (IPvx address size). */
            bufP[offset++] = resultP->icmpTimeExceedRsp.count * addrLen;
            for (i = 0; i < resultP->icmpTimeExceedRsp.count; i++)
            {
                if (addrLen == OMCI_IPV4_ADDR_LEN)
                {
                    struct sockaddr_in *psin = (struct sockaddr_in*)
                      &(resultP->icmpTimeExceedRsp.neighborIpAddr[i]);
                    /* neighborIpAddr is network order already. */
                    *(UINT32*)&bufP[offset] = psin->sin_addr.s_addr;
                    offset += addrLen;
                }
                /* Add support for IPv6 here. */
            }
        }
        else
        {
            omciLog_error("Insufficient buffer size, "
              "bufLen=%u, totalCount=%u", bufLen, totalCount);
        }
        break;
    case OMCI_ICMP_TEST_RESULT_TYPE_UNEXPECTED_ICMP:
        totalCount = 2 + resultP->unexpectedIcmpRsp.dataLen;
        if (bufLen >= totalCount)
        {
            bufP[offset++] = resultP->resultType;
            /* # of meaningful bytes = ICMP message content. */
            bufP[offset++] = resultP->unexpectedIcmpRsp.dataLen;
            (void)memcpy_s(&bufP[offset], bufLen - offset,
              resultP->unexpectedIcmpRsp.icmpMsg,
              resultP->unexpectedIcmpRsp.dataLen);
            offset += resultP->unexpectedIcmpRsp.dataLen;
        }
        else
        {
            omciLog_error("Insufficient buffer size, "
              "bufLen=%u, totalCount=%u", bufLen, totalCount);
        }
        break;
    default:
        break;
    }

    return offset;
}

/*****************************************************************************
*  FUNCTION:  msgHelper_buildTestResultMsg
*  PURPOSE:   Convert internal test result into binary buffer in an OMCI
*             message.
*  PARAMETERS:
*      omciPktP - pointer to OMCI message.
*      devId - OMCI message device id.
*      meClass - ME class.
*      meId - ME instance.
*      tcId - OMCI transaction Id that identifies a test operation.
*      type - OMCI test result type.
*      testResultP - pointer to the internal OMCI test result.
*  RETURNS:
*      CmsRet.
*  NOTES:
       If needed, add support to use the extended message set.
*****************************************************************************/
CmsRet msgHelper_buildTestResultMsg(omciPacket *omciPktP, UINT8 devId,
  UINT16 meClass, UINT16 meId, UINT16 tcId, OmciTestResultType type,
  void *testResultP)
{
    UINT8 *bufP = NULL;
    UINT16 bufLen = 0, offset = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if (devId != OMCI_PACKET_DEV_ID_A)
    {
        omciLog_error("devId %u not supported", devId);
        return CMSRET_METHOD_NOT_SUPPORTED;
    }

    /* Fill the OMCI packet header. */
    memset(omciPktP, 0, sizeof(omciPacket));
    OMCI_HTONS(&omciPktP->tcId, tcId);
    omciPktP->msgType = OMCI_MSG_TYPE_TESTRESULT;
    omciPktP->devId = devId;
    OMCI_HTONS(&omciPktP->classNo, meClass);
    OMCI_HTONS(&omciPktP->instId, meId);

    /* Fill the OMCI packet content. */
    bufP = OMCI_PACKET_MSG(omciPktP);
    bufLen = OMCI_PACKET_MSG_LEN_MAX(devId);
    if (type == OMCI_TEST_RESULT_TYPE_OPTICAL)
    {
        offset = buildOpticalTestResult(bufP, bufLen,
          (OmciTestResultTypeValueList*)testResultP);
    }
    else if (type == OMCI_TEST_RESULT_TYPE_ICMP)
    {
        offset = buildIcmpTestResult(bufP, bufLen,
          (OmciIcmpTestResult*)testResultP);
    }
    else
    {
        omciLog_error("Unexpected test type %u", type);
        ret = CMSRET_METHOD_NOT_SUPPORTED;
    }

    omci_msg_padding(omciPktP, offset);

    return ret;
}

