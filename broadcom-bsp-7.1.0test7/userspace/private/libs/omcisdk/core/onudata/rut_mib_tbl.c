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
*      OMCI table attribute related functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciattr_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Table index/row key len: first N bytes ==> first N*2 hexStr. */
#define OMCI_SETCTRL_FIELD_LEN       (2)

/* Max number of external callback functions related to table attribute. */
#define GETTBL_EXTFUNC_MAX      2

/* Scratch pad for traverse and callback functions. */
typedef struct
{
    UINT16 entryIdx;
    UINT8 *bufP;
    UINT32 bufSize;
} OmciTableScratchPad;

typedef struct
{
    UINT16 taOid;
    EXT_GETTBL_CBFUNC cbFunc;
} OmciExtCbFuncEntry;


/* ---- Macro API definitions --------------------------------------------- */

#define isSetCtrlWriteEntry(oper) (oper == OPCODE_SET)
#define isSetCtrlDeleteEntry(oper) (oper == OPCODE_DEL)
#define isSetCtrlClearAll(oper) (oper == OPCODE_CLEARALL)

#define isValidTableAttrEntry(entryP) \
  ((entryP != NULL) && (strcmp(entryP, "00") != 0) && (strcmp(entryP, "") != 0))

#define isOltTblRowZero(entryP) ((entryP[0] == 0x30) && (entryP[1] == 0x30))

#define clearRxFrameVlanTagOperRuleUnusedFields(_ruleP) \
{ \
  (rutMib_isExtVlanParseModeStrict() == TRUE) ? \
    clearRxFrameVlanTagOperRuleUnusedFieldsStrict(_ruleP) : \
    clearRxFrameVlanTagOperRuleUnusedFieldsLoose(_ruleP); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static void setSingleTableCtrlEntry(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  UINT8 opcode, char *singleHexStrP, UINT32 hexStrLen, UINT16 rowKeyOffset,
  UINT16 rowKeyLen);
static void clearRxFrameVlanTagOperRuleUnusedFieldsLoose(char *ruleP);
static void clearRxFrameVlanTagOperRuleUnusedFieldsStrict(char *ruleP);
static CmsRet clearSetCtrlFields(char *hexStrP, UINT32 hexStrLen,
  UINT32 offset, UINT8 bitShift, UINT8 opcodeMask, UINT8 *operP);
static UBOOL8 getTableEntryNumFunc(void *meObjP, void *ctxP);
static UBOOL8 tableAttrToBinaryBufFunc(void *meObjP, void *ctxP);
static CmsRet getTableAttributeCommon(UINT16 meOid, UINT16 meInst,
  UINT16 taOid, UINT16 entrySize, void **tablePP, UINT32 *tableSizeP);
static CmsRet invalidateESCMeStatus(void);
static CmsRet resetEscOltResultStatus(void);
static CmsRet setEscOltRandomChallengeAuthResultTable(UINT16 meOid,
  UINT16 meInst, UINT16 taOid, HEXBINARY escTable, UINT16 entryNum);
static EXT_GETTBL_CBFUNC getExtCbFunc(UINT16 taOid);
static UINT8 getMcastAddrTblOpcode(char *hexStrP, UINT32 offset,
  UINT32 patternLen);

/* Get table attribute command handlers. */
static CmsRet getOnuRemoteDebug(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  UINT16 entrySize, void **tablePP, UINT32 *tableSizeP);
static CmsRet getOmciMe(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  UINT16 entrySize, void **tablePP, UINT32 *tableSizeP);
static CmsRet getBridgeTableData(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  UINT16 entrySize, void **tablePP, UINT32 *tableSizeP);

/* Set table attribute command handlers. */
static CmsRet setDynamicAccessControlList(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setStaticAccessControlList(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setMulticastAddressTable(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setExtVlanRfvtoTable(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setEscBroadcastKeyTableData(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setMacFilterTableData(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setEscOltRandomChallengeTable(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setEscOltAuthenticationResultTable(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setMulticastServicePackageTable(UINT16 meOid, UINT16 meInst,
  void *meObjP);
static CmsRet setDialPlanTable(UINT16 meOid, UINT16 meInst, void *meObjP);


/* ---- Private Variables ------------------------------------------------- */

/* Table to keep external callback functions. */
static OmciExtCbFuncEntry ExtCbFuncTbl[GETTBL_EXTFUNC_MAX] =
  { {0, NULL}, {0, NULL} };


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  setSingleTableCtrlEntry
*  PURPOSE:   Set table attribute command handler for attributes with
*             "Table control" fields.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      taOid - table attribute oid.
*      opcode - setctrl opcode (write, delete or clear all).
*      singleHexStrP - pointer to the hex string.
*      hexStrLen - hex string length.
*      rowKeyOffset - row key starting offset in the table entry hex string.
*      rowKeyLen - row key length in hex string format.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setSingleTableCtrlEntry(UINT16 meOid, UINT16 meInst, UINT16 taOid,
  UINT8 opcode, char *singleHexStrP, UINT32 hexStrLen, UINT16 rowKeyOffset,
  UINT16 rowKeyLen)
{
    OmciEntryAction action;

    if (isSetCtrlWriteEntry(opcode) == TRUE)
    {
        action = OMCI_ENTRY_ACTION_ADD;
    }
    else if (isSetCtrlDeleteEntry(opcode) == TRUE)
    {
        action = OMCI_ENTRY_ACTION_REMOVE;
    }
    else
    {
        omciLog_error("Unexpected opcode=%d", opcode);
        return;
    }

    mibWrapper_setSingleTableEntryByOidMeId(meOid, meInst, taOid, action,
     singleHexStrP, hexStrLen, rowKeyOffset, rowKeyLen);
}

/*****************************************************************************
*  FUNCTION:  clearRxFrameVlanTagOperRuleUnusedFieldsLoose
*  PURPOSE:   Set unused fields in RxFrameVlanTagOperRule to 0 before
*             comparison.
*  PARAMETERS:
*      ruleP - pointer to the EXT VLAN RxFrameVlanTagOperRule.
*  RETURNS:
*      None.
*  NOTES:
*      This loose interpretation clears more fields than the strict one.
*****************************************************************************/
static void clearRxFrameVlanTagOperRuleUnusedFieldsLoose(char *ruleP)
{
    UINT16 i = 0;

    if ((ruleP[0] == 'f' || ruleP[0] == 'F') ||
      (ruleP[0] == 'e' || ruleP[0] == 'E'))
    {
        for (i = 1; i < 8; i++)
        {
            ruleP[i] = '0';
        }
    }
    else
    {
        ruleP[5] = '0';
        ruleP[6] = '0';
        ruleP[7] = '0';
    }

    if ((ruleP[8] == 'f' || ruleP[8] == 'F') ||
      (ruleP[8] == 'e' || ruleP[8] == 'E'))
    {
        for (i = 9; i < 15; i++)
        {
            ruleP[i] = '0';
        }
    }
    else
    {
        ruleP[13] = '0';
        ruleP[14] = '0';
    }
}

/*****************************************************************************
*  FUNCTION:  clearRxFrameVlanTagOperRuleUnusedFieldsStrict
*  PURPOSE:   Set unused fields in RxFrameVlanTagOperRule to 0 before
*             comparison.
*  PARAMETERS:
*      ruleP - pointer to the EXT VLAN RxFrameVlanTagOperRule.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void clearRxFrameVlanTagOperRuleUnusedFieldsStrict(char *ruleP)
{
    /* Clear pad field. */
    ruleP[5] = '0';
    ruleP[6] = '0';
    ruleP[7] = '0';

    ruleP[13] = '0';
    ruleP[14] = '0';
}

/*****************************************************************************
*  FUNCTION:  clearSetCtrlFields
*  PURPOSE:   Get the opcode from the set control fields of an entry in hex
*             string format, and then clear the set control fields from that
*             entry.
*             The set control fields from the OMCI command needs to be
*             cleared before stored in the OMCI database.
*  PARAMETERS:
*      hexStrP - pointer to the entry in hex string format.
*      hexStrLen - hex string len.
*      offset - offset of the set control byte in the converted binary buffer.
*      bitShift - number of bits to right shift the set control byte to
*        get the opcode.
*      opcodeMask - bitmask (before shifting) on the set control byte to get
*        the opcode.
*      operP - opcode derived from the set control fields (result). Only
*        valid when CMSRET_SUCCESS is returned.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet clearSetCtrlFields(char *hexStrP, UINT32 hexStrLen,
  UINT32 offset, UINT8 bitShift, UINT8 opcodeMask, UINT8 *operP)
{
    UINT8 *binBufP = NULL;
    UINT32 binBufLen = hexStrLen >> 1;
    char *newHexStrP = NULL;
    UINT8 oper = 0;
    SINT32 ret;
    CmsRet cmsRet = CMSRET_INTERNAL_ERROR;

    *operP = 0;

    binBufP = omciMem_alloc(binBufLen);
    if (binBufP == NULL)
    {
        omciLog_error("Failed to allocate memory size=%d", binBufLen);
        cmsRet = CMSRET_RESOURCE_EXCEEDED;
        goto out1;
    }

    ret = genUtl_hexStringToBinaryBuf(hexStrP, binBufP);
    if (ret != HEXRET_SUCCESS)
    {
        omciLog_error("genUtl_hexStringToBinaryBuf() failed, ret=%d", ret);
        goto out1;
    }

    oper = binBufP[offset];
    oper = (oper & opcodeMask) >> bitShift;

    binBufP[offset] &= ~opcodeMask;

    omciLog_debug("hexstr=%s, len=%d, \n"
      "offset=%d, oper=%x, shift=%d, new bu=0x%x, mask=0x%x",
      hexStrP, hexStrLen, offset, oper, bitShift, binBufP[offset], opcodeMask);

    newHexStrP = omciMem_alloc(hexStrLen + 1);
    if (newHexStrP == NULL)
    {
        omciLog_error("Failed to allocate memory size=%d", hexStrLen + 1);
        cmsRet = CMSRET_RESOURCE_EXCEEDED;
        goto out1;
    }

    /* Convert binBuf back to hexStr. */
    ret = genUtl_binaryBufToHexString(binBufP, binBufLen, newHexStrP);
    if (ret != HEXRET_SUCCESS)
    {
        omciLog_error("genUtl_binaryBufToHexString() failed, ret=%d", ret);
        goto out1;
    }

    (void)memcpy_s(hexStrP, hexStrLen, newHexStrP, hexStrLen);
    *operP = oper;
    cmsRet = CMSRET_SUCCESS;

out1:
    if (binBufP != NULL)
    {
        omciMem_free(binBufP);
    }
    if (newHexStrP != NULL)
    {
        omciMem_free(newHexStrP);
    }

    return cmsRet;
}

/*****************************************************************************
*  FUNCTION:  getTableEntryNumFunc
*  PURPOSE:   Count the table entries.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getTableEntryNumFunc(void *meObjP __attribute__((unused)),
  void *ctxP)
{
    UINT16 *countP = (UINT16*)ctxP;
    (*countP)++;
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  tableAttrToBinaryBufFunc
*  PURPOSE:   Convert a table entry into binary buffer.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 tableAttrToBinaryBufFunc(void *meObjP, void *ctxP)
{
    UINT8 *entryP = NULL;
    UINT32 j = 0;
    UINT32 entryLen = 0;
    char *hexStrP = ((CommonTableObject*)meObjP)->entry;
    OmciTableScratchPad *padP = (OmciTableScratchPad*)ctxP;
    CmsRet ret = CMSRET_SUCCESS;

    if (hexStrP != NULL)
    {
        ret = omciUtl_hexStringToBinaryBuf(hexStrP, &entryP, &entryLen);
        if (ret == CMSRET_SUCCESS)
        {
            if (((entryLen * padP->entryIdx) + entryLen) > padP->bufSize)
            {
                omciMem_freeAndNullPtr(entryP);
                return FALSE;
            }
            for (j = 0; j < entryLen; j++)
            {
                padP->bufP[(entryLen * padP->entryIdx) + j] = entryP[j];
            }
            padP->entryIdx++;
        }
        omciMem_freeAndNullPtr(entryP);
    }

    return (ret == CMSRET_SUCCESS) ? TRUE : FALSE;
}

/*****************************************************************************
*  FUNCTION:  getTableAttributeCommon
*  PURPOSE:   Get table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      taOid - table attribute oid.
*      entrySize - table attribute size as defined in G.988.
*      tablePP - pointer to the obtained whole table in binary buffer format.
*      tableSizeP - returned table size in bytes.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getTableAttributeCommon(UINT16 meOid, UINT16 meInst,
  UINT16 taOid, UINT16 entrySize, void **tablePP, UINT32 *tableSizeP)
{
    UINT16 i = 0;
    CmsRet ret = CMSRET_SUCCESS;
    UINT8 *bufP = NULL;
    OmciTableScratchPad pad = {0};

    *tableSizeP = 0;

    /* Get the table entry number. */
    mibWrapper_traverseTableAttrEntryByOidMeId(meOid, meInst, taOid, NULL,
      getTableEntryNumFunc, &i);
    if (i == 0)
    {
        /* Table is empty. */
        ret = CMSRET_SUCCESS;
        goto out1;
    }

    /* Total table size. */
    *tableSizeP = (UINT32)entrySize * (UINT32)i;
    bufP = *tablePP = omciMem_alloc(*tableSizeP);
    if (*tablePP == NULL)
    {
        *tableSizeP = 0;
        ret = CMSRET_RESOURCE_EXCEEDED;
        goto out1;
    }

    /* Traverse the table and copy to the binary buffer. */
    pad.entryIdx = 0;
    pad.bufP = bufP;
    pad.bufSize = *tableSizeP;
    mibWrapper_traverseTableAttrEntryByOidMeId(meOid, meInst, taOid, NULL,
      tableAttrToBinaryBufFunc, &pad);

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MIB,
      "===> %s, taOid=%d, num=%d, tableSize=%d, ret=%d\n",
      __FUNCTION__, taOid, i, *tableSizeP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setDynamicAccessControlList
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setDynamicAccessControlList(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_48;
    UINT16 taOid = MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE;
    /* Table index: first 2 bytes. */
    UINT16 rowKeyLen = (OMCI_SETCTRL_FIELD_LEN * 2);
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_48 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((MulticastOperationsProfileObject*)meObjP)->dynamicAccessControlListTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Control field: first 1 byte, 2 MSBs. */
        if (clearSetCtrlFields(singleHexString, hexStrLen, 0, 6, 0xC0,
          &opcode) != CMSRET_SUCCESS)
        {
            omciLog_error("clearSetCtrlFields() failed, skipping entry %u", i);
            continue;
        }
        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  setStaticAccessControlList
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setStaticAccessControlList(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_48;
    UINT16 taOid = MDMOID_STATIC_ACCESS_CONTROL_LIST_TABLE;
    /* Table index: first 2 bytes. */
    UINT16 rowKeyLen = (OMCI_SETCTRL_FIELD_LEN * 2);
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_48 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((MulticastOperationsProfileObject*)meObjP)->staticAccessControlListTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Control field: first 1 byte, 2 MSBs. */
        if (clearSetCtrlFields(singleHexString, hexStrLen, 0, 6, 0xC0,
          &opcode) != CMSRET_SUCCESS)
        {
            omciLog_error("clearSetCtrlFields() failed, skipping entry %u", i);
            continue;
        }
        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getMcastAddrTblOpcode
*  PURPOSE:   Derive the opcode from certain pattern in a entry.
*  PARAMETERS:
*      hexStrP - pointer to the entry in hex string format.
*      offset - offset of the pattern in hexStrP.
*      patternLen - length of pattern in hex string format.
*  RETURNS:
*      opcode.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 getMcastAddrTblOpcode(char *hexStrP, UINT32 offset,
  UINT32 patternLen)
{
    char delPattern[] = "0000000000000000";
    UINT8 opcode;

    opcode = (memcmp(&hexStrP[offset], delPattern, patternLen) == 0) ?
      OPCODE_DEL : OPCODE_SET;

    return opcode;
}

/*****************************************************************************
*  FUNCTION:  setMulticastAddressTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setMulticastAddressTable(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_24;
    UINT16 taOid = MDMOID_GEM_IW_TP_MCAST_ADDR_TABLE;
    /* Table index: first 4 bytes. */
    UINT16 rowKeyLen = 8;
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_24 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((MulticastGemInterworkingTpObject*)meObjP)->multicastAddressTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Check last 8 bytes offset 4. */
        opcode = getMcastAddrTblOpcode(singleHexString, 8, 16);

        setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
          singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getRfvtoTableOpcode
*  PURPOSE:   Derive the opcode from certain pattern in a entry.
*  PARAMETERS:
*      hexStrP - pointer to the entry in hex string format.
*      offset - offset of the pattern in hexStrP.
*      patternLen - length of pattern in hex string format.
*  RETURNS:
*      opcode.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 getRfvtoTableOpcode(char *hexStrP, UINT32 offset,
  UINT32 patternLen)
{
    char delPattern[] = "ffffffffffffffff";
    UINT8 opcode;

    opcode = (strncmp(&hexStrP[offset], delPattern, patternLen) == 0) ?
      OPCODE_DEL : OPCODE_SET;

    return opcode;
}

/*****************************************************************************
*  FUNCTION:  setExtVlanRfvtoTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setExtVlanRfvtoTable(UINT16 meOid, UINT16 meInst, void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_32;
    UINT16 taOid = MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE;
    /* Table index: first 8 bytes. */
    UINT16 rowKeyLen = 16;
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_32 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((ExtendedVlanTaggingOperationConfigurationDataObject*)
      meObjP)->rxFrameVlanTagOperTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    {
        UINT32 maxSize = ((ExtendedVlanTaggingOperationConfigurationDataObject*)
          meObjP)->rxFrameVlanTagOperTableMaxSize;

        if ((maxSize > 0) && (entryNum > maxSize))
        {
            omciLog_error("RxFrameVlanTagOperTable entryNum=%u exceeds "
              "RxFrameVlanTagOperTableMaxSize=%u, truncating",
              entryNum, maxSize);
            entryNum = maxSize;
        }
    }

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Check last 8 bytes offset 8. */
        opcode = getRfvtoTableOpcode(singleHexString, 16, 16);

        clearRxFrameVlanTagOperRuleUnusedFields(singleHexString);

        setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
          singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mapBcastKeyTblOpcode
*  PURPOSE:   map ME-specific opcode to a unified opcode.
*  PARAMETERS:
*      rawcode - ME-specific opcode.
*  RETURNS:
*      Unified opcode.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 mapBcastKeyTblOpcode(UINT8 rawcode)
{
    UINT8 opcode = OPCODE_NONE;

    switch (rawcode)
    {
        case 0:
            /* Set. */
            opcode = OPCODE_SET;
            break;
        case 1:
            /* Clear. */
            opcode = OPCODE_DEL;
            break;
        case 2:
            /* Clear all. */
            opcode = OPCODE_CLEARALL;
            break;
        default:
            omciLog_error("Unknown rawcode 0x%x", rawcode);
            break;
    }

    return opcode;
}

/*****************************************************************************
*  FUNCTION:  setEscBroadcastKeyTableData
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setEscBroadcastKeyTableData(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_36;
    UINT16 taOid = MDMOID_BROADCAST_KEY_TABLE;
    /* Table index: second 1 byte. */
    UINT16 rowKeyLen = 2;
    UINT16 rowKeyOffset = 2;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    UINT8 rawcode;
    char singleHexString[OMCI_ENTRY_SIZE_36 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((ESCObject*)meObjP)->broadcastKeyTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Control field: first 1 byte, 2 LSBs. */
        if (clearSetCtrlFields(singleHexString, hexStrLen, 0, 0, 0x3,
          &rawcode) != CMSRET_SUCCESS)
        {
            omciLog_error("clearSetCtrlFields() failed, skipping entry %u", i);
            continue;
        }
        opcode = mapBcastKeyTblOpcode(rawcode);


        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mapMacFilterOpCode
*  PURPOSE:   map ME-specific opcode to a unified opcode.
*  PARAMETERS:
*      rawcode - ME-specific opcode.
*  RETURNS:
*      Unified opcode.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 mapMacFilterOpCode(UINT8 rawcode)
{
    UINT8 opcode = OPCODE_NONE;

    switch (rawcode)
    {
        case 0:
            /* Remove. */
            opcode = OPCODE_DEL;
            break;
        case 1:
            /* Add. */
            opcode = OPCODE_SET;
            break;
        case 2:
            /* Clear all. */
            opcode = OPCODE_CLEARALL;
            break;
        default:
            omciLog_error("Unknown rawcode 0x%x", rawcode);
            break;
    }

    return opcode;
}

/*****************************************************************************
*  FUNCTION:  setMacFilterTableData
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setMacFilterTableData(UINT16 meOid, UINT16 meInst, void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_16;
    UINT16 taOid = MDMOID_MAC_FILTER_TABLE;
    /* MSB byte #1 is the key. */
    UINT16 rowKeyLen = 2;
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    UINT8 rawcode;
    char singleHexString[OMCI_ENTRY_SIZE_16 + 1] = {0};

    tableP = (meObjP == NULL) ? NULL :
      ((MacBridgePortFilterTableDataObject*)meObjP)->macFilterTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Control field: second 1 byte, 2 MSBs. */
        if (clearSetCtrlFields(singleHexString, hexStrLen, 1, 6, 0xC0,
          &rawcode) != CMSRET_SUCCESS)
        {
            omciLog_error("clearSetCtrlFields() failed, skipping entry %u", i);
            continue;
        }
        opcode = mapMacFilterOpCode(rawcode);
        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getOnuRemoteDebug
*  PURPOSE:   Get/Get-Next command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      taOid - table attribute oid.
*      entrySize - table attribute size as defined in G.988.
*      tablePP - pointer to the obtained whole table in binary buffer format.
*      tableSizeP - returned table size in bytes.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getOnuRemoteDebug(UINT16 meOid __attribute__((unused)),
  UINT16 meInst, UINT16 taOid,
  UINT16 entrySize __attribute__((unused)),
  void **tablePP, UINT32 *tableSizeP)
{
    UINT8 *bufP = NULL;
    EXT_GETTBL_CBFUNC cbFunc = NULL;
    CmsRet ret = CMSRET_INVALID_PARAM_NAME;

    *tableSizeP = 0;
    cbFunc = getExtCbFunc(taOid);
    bufP = *tablePP = omciMem_alloc(OMCI_RMTDBG_RSP_LEN_MAX);
    if ((bufP != NULL) && (cbFunc != NULL))
    {
        *tableSizeP = cbFunc(meInst, bufP);
        ret = CMSRET_SUCCESS;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MIB,
      "===> %s, taOid=%d, tableSize=%d, ret=%d\n",
      __FUNCTION__, taOid, *tableSizeP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getOmciMe
*  PURPOSE:   Get/Get-Next command handler for 9.12.8 OMCI ME.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      taOid - table attribute oid.
*      entrySize - table attribute size as defined in G.988.
*      tablePP - pointer to the obtained whole table in binary buffer format.
*      tableSizeP - returned table size in bytes.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getOmciMe(UINT16 meOid __attribute__((unused)),
  UINT16 meInst __attribute__((unused)) , UINT16 taOid,
  UINT16 entrySize __attribute__((unused)), void **tablePP, UINT32 *tableSizeP)
{
    OmciObject *omciObjP = NULL;
    HEXBINARY tableP = NULL;
    UINT8 *binBufP = NULL;
    UINT32 binBufSize = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    *tableSizeP = 0;

    if (mibWrapper_getObjByOidMeId(MDMOID_OMCI, 0, (void**)&omciObjP,
      NULL) != TRUE)
    {
        omciLog_error("mibWrapper_getObjByOidMeId() not found");
        goto out1;
    }

    if (taOid == MDMOID_ME_TYPE_TABLE)
    {
        tableP = omciObjP->meTypeTable;
    }
    else if (taOid == MDMOID_MESSAGE_TYPE_TABLE)
    {
        tableP = omciObjP->messageTypeTable;
    }

    if (tableP == NULL)
    {
        ret = CMSRET_INVALID_PARAM_NAME;
        omciLog_error("Invalid table attr content");
        goto out1;
    }

    (void)omciUtl_hexStringToBinaryBuf(tableP, &binBufP, &binBufSize);
    *tableSizeP += binBufSize;

    if (*tableSizeP != 0)
    {
        *tablePP = omciMem_alloc(*tableSizeP);
        if (*tablePP != NULL)
        {
            (void)memcpy_s(*tablePP, *tableSizeP, binBufP, binBufSize);
            ret = CMSRET_SUCCESS;
        }
        else
        {
            *tableSizeP = 0;
            ret = CMSRET_RESOURCE_EXCEEDED;
        }
    }

    omciMem_freeAndNullPtr(binBufP);

out1:

    mibWrapper_checkAndFreeObj(omciObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_MIB,
      "===> %s, taOid=%d, tableSize=%d, ret=%d\n",
      __FUNCTION__, taOid, *tableSizeP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getBridgeTableData
*  PURPOSE:   Get/Get-Next command handler for Bridge Table attribute.
*  PARAMETERS:
*      meOid - ME object id (MDMOID_MAC_BRIDGE_PORT_BRIDGE_TABLE_DATA).
*      meInst - ME id (MAC bridge port instance).
*      taOid - table attribute oid (MDMOID_BRIDGE_TABLE).
*      entrySize - table attribute size (8 bytes).
*      tablePP - pointer to the obtained whole table in binary buffer format.
*      tableSizeP - returned table size in bytes.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      This function invokes the registered callback to read bridge FDB.
*****************************************************************************/
static CmsRet getBridgeTableData(UINT16 meOid __attribute__((unused)),
  UINT16 meInst, UINT16 taOid,
  UINT16 entrySize __attribute__((unused)),
  void **tablePP, UINT32 *tableSizeP)
{
    UINT8 *bufP = NULL;
    EXT_GETTBL_CBFUNC cbFunc = NULL;
    CmsRet ret = CMSRET_INVALID_PARAM_NAME;

    *tableSizeP = 0;

    cbFunc = getExtCbFunc(taOid);
    if (cbFunc == NULL)
    {
        omciLog_error("No callback registered for taOid=%d", taOid);
        goto out1;
    }

    /* Allocate maximum possible buffer size. */
    bufP = *tablePP = omciMem_alloc(OMCI_BRIDGE_TABLE_MAX_SIZE);
    if (bufP == NULL)
    {
        omciLog_error("omciMem_alloc failed for bridge table");
        ret = CMSRET_RESOURCE_EXCEEDED;
        goto out1;
    }

    /* Call the registered callback with meInst to identify the port. */
    *tableSizeP = cbFunc(meInst, bufP);

    if (*tableSizeP == 0)
    {
        /* Empty table is valid - no entries for this port. */
        omciMem_freeAndNullPtr(bufP);
        *tablePP = NULL;
        ret = CMSRET_SUCCESS;
    }
    else if (*tableSizeP > 0)
    {
        ret = CMSRET_SUCCESS;
    }
    else
    {
        /* Error occurred. */
        omciMem_freeAndNullPtr(bufP);
        *tablePP = NULL;
        *tableSizeP = 0;
        ret = CMSRET_INTERNAL_ERROR;
    }

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MIB,
      "===> %s, meOid=%d, meInst=%d, taOid=%d, tableSize=%d, ret=%d\n",
      __FUNCTION__, meOid, meInst, taOid, *tableSizeP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setEscOltRandomChallengeAuthResultTable
*  PURPOSE:   Set table attribute command handler. Used by both OLT_result
*             and OLT_challenge as the operations are identical.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      taOid - table attribute oid.
*      escTable - pointer to the corresponding table entry in the ESC object.
*      entryNum - number of entries.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setEscOltRandomChallengeAuthResultTable(UINT16 meOid,
  UINT16 meInst, UINT16 taOid, HEXBINARY escTable, UINT16 entryNum)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_34;
    /* MSB byte #1 (1-based) is the key. */
    UINT16 rowKeyLen = 2;
    UINT16 rowKeyOffset = 0;
    char *tableP = escTable;
    UINT16 i;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_34 + 1] = {0};

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* First 1 byte, 8 bites, write row 0 is clearall. */
        opcode = isOltTblRowZero(singleHexString) ?
          OPCODE_CLEARALL : OPCODE_SET;

        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  invalidateESCMeStatus
*  PURPOSE:   Invalidate authentication status in ESC ME.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet invalidateESCMeStatus(void)
{
    ESCObject *meObjP = NULL;
    InstanceInfo ii = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (mibWrapper_getObjByOidMeId(MDMOID_ESC, 0, (void**)&meObjP, &ii) != TRUE)
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("ESC ME not found");
    }
    else
    {
        meObjP->OLTChallengeStatus = FALSE;
        meObjP->OLTResultStatus = FALSE;
        /* Need to trigger the CRUD callback function. */
        mibWrapper_setAndFreeObj(&ii, meObjP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  resetEscOltResultStatus
*  PURPOSE:   Reset OLTResultStatus to FALSE as a side-effect of the OLT
*             writing the OLT authentication result table.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      G.988 9.13.11 OLT result status: "When the OLT performs the first
*      of possibly several set operations to the OLT authentication result
*      table attribute, a side effect of the set operation is that the ONU
*      sets the OLT result status attribute to false."
*      Only OLTResultStatus is cleared here; OLTChallengeStatus is left
*      untouched because step 2 has already been completed.
*****************************************************************************/
static CmsRet resetEscOltResultStatus(void)
{
    ESCObject *meObjP = NULL;
    InstanceInfo ii = {0};
    CmsRet ret = CMSRET_SUCCESS;

    if (mibWrapper_getObjByOidMeId(MDMOID_ESC, 0, (void**)&meObjP, &ii) != TRUE)
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("ESC ME not found");
    }
    else
    {
        meObjP->OLTResultStatus = FALSE;
        /* Trigger the CRUD callback so the state change is visible. */
        mibWrapper_setAndFreeObj(&ii, meObjP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setEscOltRandomChallengeTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setEscOltRandomChallengeTable(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    ESCObject *pObject = (ESCObject*)meObjP;
    UINT16 entryNum = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((pObject == NULL) || (pObject->OLTRandomChallengeTable == NULL))
    {
        return ret;
    }

    /* Set authentication states to FALSE. */
    ret = invalidateESCMeStatus();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("invalidateESCMeStatus() failed, "
          "ret = %d", ret);
    }

    entryNum = strlen(pObject->OLTRandomChallengeTable) / OMCI_ENTRY_SIZE_34;

    ret = setEscOltRandomChallengeAuthResultTable(meOid, meInst,
      MDMOID_OLT_RANDOM_CHALLENGE_TABLE, pObject->OLTRandomChallengeTable,
      entryNum);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("setEscOltRandomChallengeAuthResultTable() failed, "
          "ret = %d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setEscOltAuthenticationResultTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The ESC ME is updated with the received OLT result.
*      rutMib_verifyOltAuthenticationResult() compares it against the locally
*      computed expected value when OLTResultStatus is set.
*****************************************************************************/
static CmsRet setEscOltAuthenticationResultTable(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    ESCObject *pObject = (ESCObject*)meObjP;
    UINT16 entryNum = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((pObject == NULL) || (pObject->OLTAuthResultTable == NULL))
    {
        return ret;
    }

    /*
     * G.988 9.13.11 OLT result status: "When the OLT performs the first
     * of possibly several set operations to the OLT authentication result
     * table attribute, a side effect of the set operation is that the ONU
     * sets the OLT result status attribute to false."
     */
    ret = resetEscOltResultStatus();
    if (ret != CMSRET_SUCCESS)
    {
        /* Log the error and continue. */
        omciLog_error("resetEscOltResultStatus() failed, ret=%d", ret);
    }

    entryNum = strlen(pObject->OLTAuthResultTable) /
      OMCI_ENTRY_SIZE_34;

    ret = setEscOltRandomChallengeAuthResultTable(meOid, meInst,
      MDMOID_OLT_AUTH_RESULT_TABLE,
      pObject->OLTAuthResultTable, entryNum);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("setEscOltRandomChallengeAuthResultTable() failed, "
          "ret = %d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setMulticastServicePackageTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setMulticastServicePackageTable(UINT16 meOid, UINT16 meInst,
  void *meObjP)
{
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_40;
    UINT16 taOid = MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE;
    /* Table index: first 2 bytes. */
    UINT16 rowKeyLen = (OMCI_SETCTRL_FIELD_LEN * 2);
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_40 + 1] = {0};
    UINT16 firstMop = 0, secondMop = 0;

    tableP = (meObjP == NULL) ? NULL :
      ((MulticastSubscriberConfigInfoObject*)meObjP)->multicastServicePackageTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Control field: first 1 byte, 2 MSBs. */
        if (clearSetCtrlFields(singleHexString, hexStrLen, 0, 6, 0xC0,
          &opcode) != CMSRET_SUCCESS)
        {
            omciLog_error("clearSetCtrlFields() failed, skipping entry %u", i);
            continue;
        }
        if (isSetCtrlClearAll(opcode) == TRUE)
        {
            mibWrapper_clearAllTableAttrEntriesByOidMeId(meOid, meInst, taOid);
        }
        else
        {
            setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
              singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
        }
    }

    /*
     * Multiple MOP MEs per UNI port are supported in admission control,
     * but are currently not fully integrated in the data path (only one MOP
     * is provisioned in the data path, so only the first matched entry
     * will be used). For details, refer to OmciL2DataCfgUni_t,
     * OMCI_MCAST_UNIVID_UNSPEC, and owapi_rut_setOmciMcastCfgInfo().
     * Log an error to alert this limitation, but still proceed with
     * CMSRET_SUCCESS rather than returning an error code.
     */
    if (rutMib_isMsciMultiMop(meInst, &firstMop, &secondMop) == TRUE)
    {
        omciLog_error("MSCI meId=%u MulticastServicePackageTable: multiple "
          "MOP MEs not supported (first mopMeId=%u, second mopMeId=%u)",
          meInst, firstMop, secondMop);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getDialPlanTableOpcode
*  PURPOSE:   Derive the opcode from certain pattern in a entry.
*  PARAMETERS:
*      hexStrP - pointer to the entry in hex string format.
*      offset - offset of the pattern in hexStrP.
*      patternLen - length of pattern in hex string format.
*  RETURNS:
*      opcode.
*  NOTES:
*      None.
*****************************************************************************/
static UINT8 getDialPlanTableOpcode(char *hexStrP, UINT32 offset,
  UINT32 patternLen)
{
    char delPattern[] = "00";
    UINT8 opcode;

    opcode = (strncmp(&hexStrP[offset], delPattern, patternLen) == 0) ?
      OPCODE_DEL : OPCODE_SET;

    return opcode;
}

/*****************************************************************************
*  FUNCTION:  setDialPlanTable
*  PURPOSE:   Set table attribute command handler.
*  PARAMETERS:
*      meOid - ME object id.
*      meInst - ME id.
*      meObjP - pointer to the OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setDialPlanTable(UINT16 meOid, UINT16 meInst, void *meObjP)
{
    InstanceInfo iiMe;
    NetworkDialPlanTableObject *dialPlanObjP =
      (NetworkDialPlanTableObject*)meObjP;
    UINT32 hexStrLen = OMCI_ENTRY_SIZE_60;
    UINT16 taOid = MDMOID_DIAL_PLAN_TABLE;
    /* Table index: first 1 byte. */
    UINT16 rowKeyLen = 2;
    UINT16 rowKeyOffset = 0;
    char *tableP = NULL;
    UINT16 i, entryNum;
    UINT8 opcode;
    char singleHexString[OMCI_ENTRY_SIZE_60 + 1] = {0};

    if (mibWrapper_getObjByOidMeId(meOid, meInst, NULL, &iiMe) == FALSE)
    {
        omciLog_error("mibWrapper_getObjByOidMeId() failed, oidMeId(%u,%u)",
          meOid, meInst);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    tableP = (meObjP == NULL) ? NULL : dialPlanObjP->dialPlanTable;
    if (isValidTableAttrEntry(tableP) != TRUE)
    {
        /* Return silently. */
        omciLog_debug("Empty table attribute");
        return CMSRET_SUCCESS;
    }

    entryNum = strlen(tableP) / hexStrLen;

    for (i = 0; i < entryNum; i++)
    {
        omciUtl_strncpy(singleHexString, &tableP[i * hexStrLen],
          hexStrLen + 1);

        /* Check the second byte offset 1. */
        opcode = getDialPlanTableOpcode(singleHexString, 2, 2);

        setSingleTableCtrlEntry(meOid, meInst, taOid, opcode,
          singleHexString, hexStrLen, rowKeyOffset, rowKeyLen);
    }

    /* Update dialPlanNumber. */
    dialPlanObjP->dialPlanNumber =
      mibWrapper_getTableEntryNumByOidMeId(OID(dialPlanObjP),
        MEID(dialPlanObjP), MDMOID_DIAL_PLAN_TABLE);
    mibWrapper_setObj(&iiMe, meObjP);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMeCustomFunc
*  PURPOSE:   Get the custom Get/Set function for the give table attribute
*             oid. In most Get cases, the common getTableAttributeCommon
*             function is used.
*  PARAMETERS:
*      taOid - table attribute oid.
*      isGet - 1: Get, 0: Set.
*  RETURNS:
*      Custom function.
*  NOTES:
*      There are two cases that require special handling:
*      - The table attribute is stored in a single buffer instead of a list
*        of separated entries. Examples are meTypeTable and messageTypeTable.
*      - The get operation may require additional action, for example the
*        reply table in remote debug ME.
*****************************************************************************/
void* rutMib_getMeCustomFunc(UINT16 taOid, UBOOL8 isGet)
{
    void *funcP = NULL;

    if (isGet == TRUE)
    {
        switch (taOid)
        {
            /* Table attributes requiring special handling. */
            case MDMOID_REPLY_TABLE:
              funcP = (void*)getOnuRemoteDebug;
              break;
            case MDMOID_ME_TYPE_TABLE:
            case MDMOID_MESSAGE_TYPE_TABLE:
              funcP = (void*)getOmciMe;
              break;
            case MDMOID_BRIDGE_TABLE:
              funcP = (void*)getBridgeTableData;
              break;
            default:
              funcP = (void*)getTableAttributeCommon;
              break;
        }
    }
    else
    {
        switch (taOid)
        {
            case MDMOID_MAC_FILTER_TABLE:
              funcP = (void*)setMacFilterTableData;
              break;
            case MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE:
              funcP = (void*)setExtVlanRfvtoTable;
              break;
            /* MulticastGemInterworkingTp. */
            case MDMOID_GEM_IW_TP_MCAST_ADDR_TABLE:
              funcP = (void*)setMulticastAddressTable;
              break;
            /* MulticastOperationsProfile. */
            case MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE:
              funcP = (void*)setDynamicAccessControlList;
              break;
            case MDMOID_STATIC_ACCESS_CONTROL_LIST_TABLE:
              funcP = (void*)setStaticAccessControlList;
              break;
            /* ESC. */
            case MDMOID_OLT_RANDOM_CHALLENGE_TABLE:
              funcP = (void*)setEscOltRandomChallengeTable;
              break;
            case MDMOID_OLT_AUTH_RESULT_TABLE:
              funcP = (void*)setEscOltAuthenticationResultTable;
              break;
            case MDMOID_BROADCAST_KEY_TABLE:
              funcP = (void*)setEscBroadcastKeyTableData;
              break;
            /* MulticastSubscriberConfigInfo. */
            case MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE:
              funcP = (void*)setMulticastServicePackageTable;
              break;
            /* Dial plan. */
            case MDMOID_DIAL_PLAN_TABLE:
              funcP = (void*)setDialPlanTable;
              break;
            default:
              omciLog_error("Invalid taOid=%d", taOid);
              break;
        }
    }

    return funcP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMeTblPreProcFunc
*  PURPOSE:   Pre-processing function for table attribute Get command.
*  PARAMETERS:
*      meOid - OMCI ME object id.
*      meId - OMCI ME id.
*      taOid - table attribute oid.
*      objP - pointer to the OMCI ME object.
*  RETURNS:
*      None.
*  NOTES:
*      Update this function if a table attribute needs special handling.
*****************************************************************************/
void rutMib_getMeTblPreProcFunc(UINT16 meOid __attribute__((unused)),
  UINT32 meId __attribute__((unused)), UINT16 taOid, void *objP)
{
    CmsRet ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;

    if (objP == NULL)
    {
        omciLog_debug("oidMeId(%u,%u) objP is NULL", meOid, meId);
        return;
    }

    if (taOid == MDMOID_ACTIVE_GROUPS_LIST_TABLE)
    {
        MulticastSubscriberMonitorObject *msmObjP =
          (MulticastSubscriberMonitorObject*)objP;
        UINT32 uniOid = 0, uniMeId = 0;

        /* MSM meId = MSCI meId. */
        ret = rutMib_getUniMeIdFromMsciMeId(MEID(msmObjP), msmObjP->meType,
          &uniOid, &uniMeId);
        if ((ret == CMSRET_SUCCESS) && (isMcastSupportedOnUniType(uniOid)))
        {
            /*
             * The active group list has a unique time parameter that needs
             * to be updated when receiving an OMCI Get command.
             */
            rutMib_updateMsmActiveGroupList(MEID(msmObjP), uniOid, uniMeId);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  getExtCbFunc
*  PURPOSE:   Get external callback function by table attribute oid.
*  PARAMETERS:
*      taOid - table attribute oid.
*  RETURNS:
*      Callback function or NULL.
*  NOTES:
*      None.
*****************************************************************************/
static EXT_GETTBL_CBFUNC getExtCbFunc(UINT16 taOid)
{
    UINT32 idx;

    for (idx = 0; idx < GETTBL_EXTFUNC_MAX; idx++)
    {
        if (ExtCbFuncTbl[idx].taOid == taOid)
        {
            return ExtCbFuncTbl[idx].cbFunc;
        }
    }

    return NULL;
}

/*****************************************************************************
*  FUNCTION:  rutMib_registerExtGetTblCbFunc
*  PURPOSE:   Register external callback function for Get table operation.
*  PARAMETERS:
*      taOid - table attribute oid.
*      cbFunc - callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_registerExtGetTblCbFunc(UINT16 taOid,
  EXT_GETTBL_CBFUNC cbFunc)
{
    UINT32 idx;
    UBOOL8 registered = FALSE;

    for (idx = 0; idx < GETTBL_EXTFUNC_MAX; idx++)
    {
        if (ExtCbFuncTbl[idx].cbFunc == NULL)
        {
            ExtCbFuncTbl[idx].taOid = taOid;
            ExtCbFuncTbl[idx].cbFunc = cbFunc;
            registered = TRUE;
            break;
        }
    }

    if (registered != TRUE)
    {
        omciLog_error("cbFunc not registered, taOid=%u, cbFunc=%p",
          taOid, cbFunc);
    }
}

