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
*      OMCI schema/ME utility APIs.
*      APIs in this file may be used by an external process.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omci_objectid.h"
#include "omciutl_cmn.h"
#include "omcime_defs.h"
#ifdef DMP_X_VDSP_OMCI_1
#include "omcime_defs_vdsp.h"
#endif /* DMP_X_VDSP_OMCI_1 */
#include "omciutl_local.h"
#include "omcisvc_api.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT32 oid;
    OmciObjectInfo_t *objInfoP;
    OmciParamInfo_t *paramInfoP;
} OmciSchemaObjNode;


/* ---- Macro API definitions --------------------------------------------- */

#define initOmciSchemaPtrTable() \
  memset(&omciSchemaNodePtrTable, 0x0, sizeof(omciSchemaNodePtrTable))

#define resetOmciSchemaPtrTable() \
{ \
    UINT32 idx; \
    for (idx = 0; idx <= (OMCI_MAX_OID - MDMOID_G_988); idx++) \
    { \
        if (omciSchemaNodePtrTable[idx] != NULL) \
        { \
            freeOmciSchemaNode(omciSchemaNodePtrTable[idx]); \
            omciSchemaNodePtrTable[idx] = NULL; \
        } \
    } \
}

#define getOmciSchemaEntry(_oid) \
  (((_oid) >= MDMOID_G_988) && ((_oid) <= OMCI_MAX_OID)) ? \
  omciSchemaNodePtrTable[(_oid) - MDMOID_G_988] : NULL;

#define setOmciSchemaEntry(_sNodeP, _objInfoP, _paramInfoP) \
{ \
    (_sNodeP)->oid = (_objInfoP)->oid; \
    (_sNodeP)->objInfoP = (_objInfoP); \
    (_sNodeP)->paramInfoP = (_paramInfoP); \
 \
    if ((((_objInfoP)->oid) >= MDMOID_G_988) && \
      (((_objInfoP)->oid) <= OMCI_MAX_OID)) \
    { \
        omciSchemaNodePtrTable[((_objInfoP)->oid) - MDMOID_G_988] = (_sNodeP); \
    } \
    else \
    { \
        omciutl_error("Unexpected oid value %u", ((_objInfoP)->oid)); \
        freeOmciSchemaNode((_sNodeP)); \
    } \
}

#define freeOmciSchemaEntry(_oid) \
  if (((_oid) >= MDMOID_G_988) && ((_oid) <= OMCI_MAX_OID)) \
  { \
      freeOmciSchemaNode(omciSchemaNodePtrTable[(_oid) - MDMOID_G_988]); \
      omciSchemaNodePtrTable[(_oid) - MDMOID_G_988] = NULL; \
  }


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Public Variables -------------------------------------------------- */

static const char invalid[] = "---------------";

const char *omciMsgName[OMCI_PACKET_MT_MAX] = {
    [0]  = invalid,
    [1]  = invalid,
    [2]  = invalid,
    [3]  = invalid,
    [4]  = "Create",
    [5]  = invalid,
    [6]  = "Delete",
    [7]  = invalid,
    [8]  = "Set",
    [9]  = "Get",
    [10] = invalid,
    [11] = "GetAllAlarms",
    [12] = "GetAllAlarmsNext",
    [13] = "MIBUpload",
    [14] = "MIBUploadNext",
    [15] = "MIBReset",
    [16] = "Alarm",
    [17] = "AttributeValueChange",
    [18] = "Test",
    [19] = "StartSoftwareDownload",
    [20] = "DownloadSection",
    [21] = "EndSoftwareDownload",
    [22] = "ActivateSoftware",
    [23] = "CommitSoftware",
    [24] = "SynchronizeTime",
    [25] = "Reboot",
    [26] = "GetNext",
    [27] = "TestResult",
    [28] = "GetCurrentData",
    [29] = "SetTable",
    [30] = invalid,
    [31] = invalid
};


/* ---- Private Variables ------------------------------------------------- */

/* All supported OMCI ME information. */
static const omciMeInfo_t omciStdMeInfo[OMCI_ME_STD_CLASS_MAX] =
{
    OMCI_ME_INFO_CORE \
    OMCI_ME_INFO_VOIP \
    OMCI_ME_INFO_SIP  \
    OMCI_ME_INFO_MGCP
};

static const omciMeInfo_t omciVendorMeInfo[OMCI_ME_VEN_CLASS_NUM] =
{
    OMCI_ME_INFO_VENDOR
};

static const OmciTableAttrInfo_t omciTableAttrInfo[] =
{
    OMCI_TABLE_ATTR_INFO_CORE   \
    OMCI_TABLE_ATTR_INFO_VOIP   \
    OMCI_TABLE_ATTR_INFO_SIP    \
    OMCI_TABLE_ATTR_INFO_MGCP   \
    OMCI_TABLE_ATTR_INFO_VENDOR
};

static UINT32 tableAttrInfoArraySize = sizeof(omciTableAttrInfo) /
  sizeof(OmciTableAttrInfo_t);

static char *omciAttrType[] = OMCI_ATTR_TYPE_STR;

static const OmciMeGroupInfo_t omciMeGroup[] =
{
    OMCI_ME_GROUP_CORE   \
    OMCI_ME_GROUP_VOIP   \
    OMCI_ME_GROUP_SIP    \
    OMCI_ME_GROUP_MGCP   \
    OMCI_ME_GROUP_VENDOR
};

static UINT32 omciMeGroupArraySize = sizeof(omciMeGroup) /
  sizeof(OmciMeGroupInfo_t);

/* OMCI MEs that can be created. */
static omciCreateObject_t *omciMeCreateObjArrayP = NULL;
static UINT32 omciMeCreateArraySize;

/* OMCI ME class to internal OID mapping. */
static OmciMdmOidClassId_t *omciMdmOidClassIdArrayP = NULL;
/* Number of entries in omciMdmOidClassIdArrayP. */
static UINT32 omciClassIdNum;
static OmciSchemaObjNode* omciSchemaNodePtrTable[OMCI_MAX_OID - MDMOID_G_988 + 1];


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getSupportedMesCount
*  PURPOSE:   Callback function to get ME count in the ME info list.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 getSupportedMesCount(UINT32 meClass __attribute__((unused)),
  omciMeInfo_t *meInfoP __attribute__((unused)), void *contextP)
{
    UINT32 *meCountP = (UINT32*)contextP;

    (*meCountP)++;
    return 0;
}

/*****************************************************************************
*  FUNCTION:  getCreateMesCount
*  PURPOSE:   Callback function to get Create ME count in the ME info list.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 getCreateMesCount(UINT32 meClass __attribute__((unused)),
  omciMeInfo_t *meInfoP __attribute__((unused)), void *contextP)
{
    UINT32 *meCountP = (UINT32*)contextP;

    if (meInfoP->setByCreateMask != 0)
    {
        (*meCountP)++;
    }
    return 0;
}

/*****************************************************************************
*  FUNCTION:  setCreateMeEntry
*  PURPOSE:   Callback function to set Create ME info.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 setCreateMeEntry(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP)
{
    UINT32 nameLen;
    omciCreateObject_t **createObjPP = (omciCreateObject_t**)contextP;

    if (meInfoP->setByCreateMask != 0)
    {
        nameLen = strlen(meInfoP->name);
        (*createObjPP)->name = omciMem_alloc(nameLen + 2);
        if ((*createObjPP)->name == NULL)
        {
            omciutl_error("malloc() failed, nameLen=%d", nameLen);
            return -1;
        }

        (void)memcpy_s((*createObjPP)->name, nameLen + 2,
          meInfoP->name, nameLen);
        (*createObjPP)->name[nameLen] = '.';
        (*createObjPP)->name[nameLen + 1] = 0;
        (*createObjPP)->oid = meInfoP->mdmOid;
        (*createObjPP)->parentOid = meInfoP->parentMdmOid;
        (*createObjPP)->classId = meClass;
        (*createObjPP)->setByCreateMask = meInfoP->setByCreateMask;
        (*createObjPP)++;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  setOidClassIdEntry
*  PURPOSE:   Callback function to set Oid to Class Id mapping entry.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 setOidClassIdEntry(UINT32 meClass, omciMeInfo_t *meInfoP
  __attribute__((unused)), void *contextP)
{
    OmciMdmOidClassId_t **oidClassEntryPP = (OmciMdmOidClassId_t**)contextP;

    if (meInfoP->mdmOid != 0)
    {
        (*oidClassEntryPP)->mdmOid = meInfoP->mdmOid;
        (*oidClassEntryPP)->classId = meClass;
        (*oidClassEntryPP)++;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  printSingleSupportedMe
*  PURPOSE:   Dump one single supported ME.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 printSingleSupportedMe(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP __attribute__((unused)))
{
    omciutl_print("  meClass: %5u, oid: %5u, name: %-50.50s\n",
      meClass, meInfoP->mdmOid, meInfoP->name);

    return 0;
}

/*****************************************************************************
*  FUNCTION:  freeOmciSchemaNode
*  PURPOSE:   Free an OMCI schema node.
*  PARAMETERS:
*      nodeP - pointer to the OMCI schema node.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void freeOmciSchemaNode(OmciSchemaObjNode *nodeP)
{
    UINT32 paramNum = 0;
    OmciParamInfo_t *paramNextP = NULL;
    UINT32 i;

    if (nodeP->objInfoP != NULL)
    {
        paramNum = nodeP->objInfoP->totalParams;
        omciMem_free(nodeP->objInfoP);
    }

    if (nodeP->paramInfoP != NULL)
    {
        paramNextP = nodeP->paramInfoP;

        /* Free paramInfoP->defaultValue for each parameter. */
        for (i = 0; i < paramNum; i++, paramNextP++)
        {
            if (paramNextP->defaultValue != NULL)
            {
                omciMem_free(paramNextP->defaultValue);
            }
        }

        omciMem_free(nodeP->paramInfoP);
    }

    omciMem_free(nodeP);
}

/*****************************************************************************
*  FUNCTION:  omciUtl_strToBool
*  PURPOSE:   Convert a string to boolean.
*  PARAMETERS:
*      strValP - pointer to the string.
*      valP - pointer to the converted value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_strToBool(char *strValP, UBOOL8 *valP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (!strncasecmp(strValP, "TRUE", 4) || !strncmp(strValP, "1", 1))
    {
        *valP = TRUE;
    }
    else if (!strncasecmp(strValP, "FALSE", 5) || !strncmp(strValP, "0", 1))
    {
        *valP = FALSE;
    }
    else
    {
        ret = BCMRET_INVALID_PARAM_VALUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_traverseSupportedMeInfo
*  PURPOSE:   Traverse the ME info list and invoke the callback function.
*  PARAMETERS:
*      cbFunc - pointer to caller provided callback function.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 traverse aborted.
*  NOTES:
*      None.
*****************************************************************************/
SINT32 omciUtl_traverseSupportedMeInfo(OMCIMEINFO_CB cbFunc, void *contextP)
{
    omciMeInfo_t *meInfoP = NULL;
    UINT32 idx;
    UINT32 startIdx;
    UINT32 endIdx;
    SINT32 rc = 0;

    /* Traverse standard MEs. */
    meInfoP = (omciMeInfo_t*)&omciStdMeInfo;
    startIdx = 0;
    endIdx = OMCI_ME_STD_CLASS_MAX;
    for (idx = startIdx; idx < endIdx; idx++, meInfoP++)
    {
        if ((meInfoP->mdmOid != 0) && (cbFunc != NULL))
        {
            rc = cbFunc(idx, meInfoP, contextP);
            if (rc < 0)
            {
                return rc;
            }
        }
    }

    /* Traverse vendor-specific MEs, note OMCI_ME_VEN_CLASS_END is included. */
    meInfoP = (omciMeInfo_t*)&omciVendorMeInfo;
    startIdx = OMCI_ME_VEN_CLASS_START;
    endIdx = OMCI_ME_VEN_CLASS_END;
    for (idx = startIdx; idx <= endIdx; idx++, meInfoP++)
    {
        if ((meInfoP->mdmOid != 0) && (cbFunc != NULL))
        {
            rc = cbFunc(idx, meInfoP, contextP);
            if (rc < 0)
            {
                return rc;
            }
        }
    }

    return rc;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciMeClassByName
*  PURPOSE:   Find the ME class based on given ME name.
*  PARAMETERS:
*      meNameP - pointer to ME name.
*  RETURNS:
*      ME class, < 0 if not found.
*  NOTES:
*      None.
*****************************************************************************/
SINT32 omciUtl_getOmciMeClassByName(char *meNameP)
{
    omciMeInfo_t *meInfoP = NULL;
    UINT32 idx;
    UINT32 startIdx;
    UINT32 endIdx;

    /* Traverse standard MEs. */
    meInfoP = (omciMeInfo_t*)&omciStdMeInfo;
    startIdx = 0;
    endIdx = OMCI_ME_STD_CLASS_MAX;
    for (idx = startIdx; idx < endIdx; idx++, meInfoP++)
    {
        if ((meInfoP->name != NULL) && (strcasecmp(meInfoP->name, meNameP) == 0))
        {
            return idx;
        }
    }

    /* Traverse vendor-specific MEs, note OMCI_ME_VEN_CLASS_END is included. */
    meInfoP = (omciMeInfo_t*)&omciVendorMeInfo;
    startIdx = OMCI_ME_VEN_CLASS_START;
    endIdx = OMCI_ME_VEN_CLASS_END;
    for (idx = startIdx; idx <= endIdx; idx++, meInfoP++)
    {
        if ((meInfoP->name != NULL) && (strcasecmp(meInfoP->name, meNameP) == 0))
        {
            return idx;
        }
    }

    return -1;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciMeCreateObj
*  PURPOSE:   Get a create ME array entry.
*  PARAMETERS:
*      idx - array index.
*  RETURNS:
*      Pointer to omciCreateObject_t.
*  NOTES:
*      None.
*****************************************************************************/
omciCreateObject_t *omciUtl_getOmciMeCreateObj(UINT32 idx)
{
    return &omciMeCreateObjArrayP[idx];
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciMeCreateObjNum
*  PURPOSE:   Get create ME array size.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciUtl_getOmciMeCreateObjNum(void)
{
    return omciMeCreateArraySize;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_initOidClassIdTable
*  PURPOSE:   Initialize OID to ME class ID mapping table.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_initOidClassIdTable(void)
{
    UINT32 meCount = 0;
    OmciMdmOidClassId_t *entryP = NULL;

    (void)omciUtl_traverseSupportedMeInfo(getSupportedMesCount, (void*)&meCount);
    if (meCount == 0)
    {
        omciutl_error("Invalid ME count 0");
        return;
    }

    omciMdmOidClassIdArrayP = calloc(meCount, sizeof(OmciMdmOidClassId_t));
    if (omciMdmOidClassIdArrayP == NULL)
    {
        omciutl_error("calloc() failed, meCount=%d", meCount);
        return;
    }

    entryP = omciMdmOidClassIdArrayP;
    (void)omciUtl_traverseSupportedMeInfo(setOidClassIdEntry, (void*)&entryP);

    omciClassIdNum = meCount;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_initCreateMeArray
*  PURPOSE:   Initialize create ME array.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_initCreateMeArray(void)
{
    UINT32 createMeCount = 0;
    omciCreateObject_t *entryP = NULL;

    /* Get number of MEs with non-zero setByCreateMask. */
    (void)omciUtl_traverseSupportedMeInfo(getCreateMesCount,
      (void*)&createMeCount);

    omciMeCreateObjArrayP = calloc(createMeCount, sizeof(omciCreateObject_t));
    if (omciMeCreateObjArrayP == NULL)
    {
        omciutl_error("calloc() failed, meCount=%d", createMeCount);
        return;
    }

    entryP = omciMeCreateObjArrayP;
    (void)omciUtl_traverseSupportedMeInfo(setCreateMeEntry, (void*)&entryP);

    omciMeCreateArraySize = createMeCount;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_initMeInfoArrays
*  PURPOSE:   Initialize arrays related to ME info.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_initMeInfoArrays(void)
{
    if (omciMdmOidClassIdArrayP == NULL)
    {
        omciUtl_initOidClassIdTable();
    }

    if (omciMeCreateObjArrayP == NULL)
    {
        omciUtl_initCreateMeArray();
    }

     omciUtl_initOmciSchema();
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpSupportedMes
*  PURPOSE:   Dump supported MEs with the ME class ID and OID mapping.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpSupportedMes(void)
{
    omciutl_print("-----------------------------------------------------\n");
    omciutl_print("Supported MEs:\n\n");

    (void)omciUtl_traverseSupportedMeInfo(printSingleSupportedMe, NULL);
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciMeInfo
*  PURPOSE:   Get ME definition for the given ME class.
*  PARAMETERS:
*      meClass - ME class.
*  RETURNS:
*      Pointer to ME info.
*  NOTES:
*      None.
*****************************************************************************/
omciMeInfo_t *omciUtl_getOmciMeInfo(UINT16 meClass)
{
    omciMeInfo_t *meInfoP = NULL;

    if (meClass >= OMCI_ME_STD_CLASS_MAX)
    {
        if (meClass < OMCI_ME_VEN_CLASS_START)
        {
            omciutl_error("Invalid ME Class: %d", meClass);
            return NULL;
        }
        else
        {
            meInfoP = (omciMeInfo_t*)&omciVendorMeInfo +
              (meClass - OMCI_ME_VEN_CLASS_START);
        }
    }
    else
    {
        meInfoP = (omciMeInfo_t*)&omciStdMeInfo + meClass;
    }

    /* The ME is not supported. */
    if (meInfoP->mdmOid == 0)
    {
        return NULL;
    }

    return meInfoP;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciMsgTypeByName
*  PURPOSE:   Find the OMCI message type based on given message type name.
*  PARAMETERS:
*      msgTypeP - OMCI message type in string.
*  RETURNS:
*      OMCI message type value. -1 if not found.
*  NOTES:
*      None.
*****************************************************************************/
SINT8 omciUtl_getOmciMsgTypeByName(char *msgTypeP)
{
    SINT8 idx;

    if (msgTypeP == NULL)
    {
        omciutl_error("msgTypeP is NULL");
        return -1;
    }

    for (idx = 0; idx < OMCI_PACKET_MT_MAX; idx++)
    {
        if (strcasecmp(omciMsgName[idx], msgTypeP) == 0)
        {
            return idx;
        }
    }

    return -1;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_dumpSupportedMsgTypes
*  PURPOSE:   Dump supported OMCI message types.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_dumpSupportedMsgTypes(void)
{
    SINT8 idx;

    omciutl_print("-----------------------------------------------------\n");
    omciutl_print("Supported OMCI message types:\n\n");

    for (idx = 0; idx < OMCI_PACKET_MT_MAX; idx++)
    {
        if (strcasecmp(omciMsgName[idx], invalid) != 0)
        {
            omciutl_print("  %2d  (%s)\n", idx, omciMsgName[idx]);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_classIdToOid
*  PURPOSE:   Map OMCI class ID to OID.
*  PARAMETERS:
*      infoP - pointer to OmciMdmOidClassId_t.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_classIdToOid(OmciMdmOidClassId_t *infoP)
{
    UINT32 classI = 0;
    OmciMdmOidClassId_t *mapP = omciMdmOidClassIdArrayP;

    for (classI = 0; classI < omciClassIdNum; classI++, mapP++)
    {
        if (mapP->classId == infoP->classId)
            break;
    }

    if (classI < omciClassIdNum)
    {
        infoP->mdmOid = omciMdmOidClassIdArrayP[classI].mdmOid;
    }
    else
    {
        infoP->mdmOid = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_oidToClassId
*  PURPOSE:   Map OID to OMCI class ID.
*  PARAMETERS:
*      infoP - pointer to OmciMdmOidClassId_t.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_oidToClassId(OmciMdmOidClassId_t *infoP)
{
    UINT32 classI = 0;
    OmciMdmOidClassId_t *mapP = omciMdmOidClassIdArrayP;

    for (classI = 0; classI < omciClassIdNum; classI++, mapP++)
    {
        if (mapP->mdmOid == infoP->mdmOid)
          break;
    }

    if (classI < omciClassIdNum)
    {
        infoP->classId = omciMdmOidClassIdArrayP[classI].classId;
    }
    else
    {
        infoP->classId = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getObjSize
*  PURPOSE:   Get the object data size.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      Object size.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciUtl_getObjSize(UINT16 oid)
{
    OmciSchemaObjNode *nodeP = NULL;

    nodeP = getOmciSchemaEntry(oid);
    if (nodeP == NULL)
    {
        omciutl_error("Invalid oid %u (max=%u)", oid, OMCI_MAX_OID);
        return 0;
    }

    return (nodeP->objInfoP->objSize);
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getObjExtSize
*  PURPOSE:   Calculate the object extension data size. The object extension
*             data stores the content of pointer-based parameters of an
*             object, it is appended to the object when passed to another
*             process via IPC.
*  PARAMETERS:
*      objP - pointer to the object.
*      paramInfoListP - pointer to the parameter information.
*      paramNum - number of parameters in the object.
*  RETURNS:
*      Extension data size.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciUtl_getObjExtSize(UINT8 *objP, OmciParamInfo_t *paramInfoListP,
  UINT32 paramNum)
{
    OmciParamInfo_t *infoP = paramInfoListP;
    UINT32 i;
    UINT8 *attrP = NULL;
    UINT8 **pp = NULL;
    UINT32 extSize = 0;
    UINT32 actualSize = 0;

    for (i = 0; i < paramNum; i++, infoP++)
    {
        if (isParamPtrType(infoP->type) == TRUE)
        {
            attrP = objP + infoP->offsetInObject;
            /* If the pointer is not NULL, find the content and its size. */
            if (*(UINT8**)attrP != NULL)
            {
                pp = (UINT8**)attrP;
                actualSize = strlen((char*)*pp);
                /* Check if the data is corrupted. */
                if (actualSize > (infoP->attrSize * 2))
                {
                    extSize = 0;
                    omciutl_print("Invalid param size %u, i=%u",
                      actualSize, i);
                    break;
                }
                extSize += actualSize + 1; /* null-terminated byte. */
            }
        }
    }

    return extSize;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_updateObjExtParam
*  PURPOSE:   Update pointer-based parameters in an OMCI object.
*             This function is used by IPC when passing an object to another
*             process. The object extension data stores the content of
*             pointer-based parameters.
*  PARAMETERS:
*      extInfoListP - pointer to the object extension information.
*      objP - pointer to the object.
*      extP - pointer to the object extension data.
*      paramNum - number of parameters in the object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_updateObjExtParam(OmciParamExtInfo_t *extInfoListP, UINT8 *objP,
  UINT8 *extP, UINT32 paramNum)
{
    UINT32 i;
    OmciParamExtInfo_t *infoP = extInfoListP;
    UINT8 *xp = NULL;

    for (i = 0; i < paramNum; i++, infoP++)
    {
        if (infoP->extExist == TRUE)
        {
            /* Update param pointers in obj to extP. */
            xp = objP + infoP->offsetInObject;
            *(UINT8**)xp = extP + infoP->offsetInExt;
#ifdef IPC_DEBUG
            omciutl_print("%s\n", (char*)extP + infoP->offsetInExt);
#endif /* IPC_DEBUG */
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_updateObjExt
*  PURPOSE:   Update both object extension data and information.
*  PARAMETERS:
*      paramInfoListP - pointer to the parameter information.
*      extInfoP - pointer to the object extension information.
*      objP - pointer to the object.
*      extP - pointer to the object extension data.
*      paramNum - number of parameters in the object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_updateObjExt(OmciParamInfo_t *paramInfoListP,
  OmciParamExtInfo_t *extInfoListP, UINT8 *objP,
  UINT8 *extP, UINT32 paramNum)
{
    OmciParamInfo_t *paramInfoP = paramInfoListP;
    OmciParamExtInfo_t *extInfoP = extInfoListP;
    UINT32 i;
    UINT32 copyLen;
    UINT8 *attrP = NULL;
    UINT8 *xp = NULL;
    UINT8 **pp = NULL;
    UINT32 offsetInExt = 0;

    xp = extP;
    for (i = 0; i < paramNum; i++, paramInfoP++, extInfoP++)
    {
        extInfoP->paramType = paramInfoP->type;
        extInfoP->offsetInObject = paramInfoP->offsetInObject;

        if (isParamPtrType(paramInfoP->type) == TRUE)
        {
            attrP = objP + paramInfoP->offsetInObject;
            /* If the pointer is not NULL, find the content and its size. */
            if (*(UINT8**)attrP != NULL)
            {
                pp = (UINT8**)attrP;
                copyLen = strlen((char*)*pp);
                if (copyLen > (paramInfoP->attrSize * 2))
                {
                    omciutl_print("Invalid param size %u, i=%u",
                      copyLen, i);
                    break;
                }

                extInfoP->extExist = TRUE;
                extInfoP->offsetInExt = offsetInExt;
                extInfoP->actualSize = copyLen;

                /* Copy the content to extension. */
                strncpy((char*)xp, (char*)*pp, copyLen + 1);
                offsetInExt += copyLen + 1;

                xp = extP + offsetInExt;

#ifdef IPC_DEBUG
                omciutl_print("## i%d, offset%u, extp%p, %s\n",
                  i, offsetInExt, xp, (char*)*pp);
#endif /* IPC_DEBUG */
            }
        }
        else
        {
            extInfoP->extExist = FALSE;
            extInfoP->offsetInExt = 0;
            extInfoP->actualSize = 0;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getTableAttrInfo
*  PURPOSE:   Get table attribute info based on the given ME oid and
*             attribute mask.
*  PARAMETERS:
*      meOid - parent ME oid.
*      attrMask - table attribute mask.
*      tableInfoP - pointer to the obtained table info.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_getTableAttrInfo(UINT16 meOid, UINT16 attrMask,
  OmciTableAttrInfo_t *tableInfoP)
{
    BcmRet ret = BCMRET_INVALID_ARGUMENTS;
    UINT32 idx;

    if (tableInfoP == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    for (idx = 0; idx < tableAttrInfoArraySize; idx++)
    {
        if ((omciTableAttrInfo[idx].meOid == meOid) &&
          (omciTableAttrInfo[idx].attrMask == attrMask))
        {
            (void)memcpy_s(tableInfoP, sizeof(OmciTableAttrInfo_t),
              &omciTableAttrInfo[idx], sizeof(OmciTableAttrInfo_t));
            ret = BCMRET_SUCCESS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getTableAttrInfoByOid
*  PURPOSE:   Get table attribute info based on the given ME oid and
*             table attribute oid.
*  PARAMETERS:
*      meOid - parent ME oid.
*      taOid - table attribute oid.
*      tableInfoP - pointer to the obtained table info.
*  RETURNS:
*      BCMRET_SUCCESS on success, BCMRET_OBJECT_NOT_FOUND if not found.
*  NOTES:
*      This is a lookup function that finds the table attribute info by
*      table attribute oid instead of attribute mask.
*****************************************************************************/
BcmRet omciUtl_getTableAttrInfoByOid(UINT16 meOid, UINT16 taOid,
  OmciTableAttrInfo_t *tableInfoP)
{
    BcmRet ret = BCMRET_INVALID_ARGUMENTS;
    UINT32 idx;

    if (tableInfoP == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    for (idx = 0; idx < tableAttrInfoArraySize; idx++)
    {
        if ((omciTableAttrInfo[idx].meOid == meOid) &&
          (omciTableAttrInfo[idx].attrOid == taOid))
        {
            (void)memcpy_s(tableInfoP, sizeof(OmciTableAttrInfo_t),
              &omciTableAttrInfo[idx], sizeof(OmciTableAttrInfo_t));
            return BCMRET_SUCCESS;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getTableAttrInfoByTaOid
*  PURPOSE:   Get table attribute (TA) info by its globally-unique attrOid.
*  PARAMETERS:
*      taOid - table attribute OID (MDMOID of the TA schema object).
*      tableInfoP - pointer to the resulting table info structure.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Each TA's attrOid is a unique MDMOID across all ME classes so a
*      single-field lookup is safe.
*****************************************************************************/
BcmRet omciUtl_getTableAttrInfoByTaOid(UINT16 taOid,
  OmciTableAttrInfo_t *tableInfoP)
{
    UINT32 idx;
    BcmRet ret = BCMRET_INVALID_ARGUMENTS;

    if (tableInfoP == NULL)
    {
        return BCMRET_INVALID_ARGUMENTS;
    }

    for (idx = 0; idx < tableAttrInfoArraySize; idx++)
    {
        if (omciTableAttrInfo[idx].attrOid == taOid)
        {
            (void)memcpy_s(tableInfoP, sizeof(OmciTableAttrInfo_t),
              &omciTableAttrInfo[idx], sizeof(OmciTableAttrInfo_t));
            return BCMRET_SUCCESS;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_bitPosToAttrPos
*  PURPOSE:   Bit position to attribute position conversion. For example,
*             bit 15 -> pos 1, bit 0 -> pos 16, etc.
*  PARAMETERS:
*      bitPos - bit position (single bit set in 16-bit mask).
*  RETURNS:
*      Attribute position (1-based), also the number of leading zero bits.
*      0 if invalid.
*  NOTES:
*      Portions of this code may have been modified by generative ai.
*****************************************************************************/
BcmRet omciUtl_bitPosToAttrPos(UINT16 bitPos)
{
    if (bitPos == 0)
    {
        return 0;
    }

#ifdef __GNUC__
    /* Use GCC built-in for O(1) conversion: bit 15->pos 1, bit 0->pos 16. */
    return __builtin_clz(bitPos) - 15;
#else
    /* Portable implementation using binary search approach. */
    UINT16 pos = 1;

    if (bitPos <= 0x00FF) { pos += 8; bitPos <<= 8; }
    if (bitPos <= 0x0FFF) { pos += 4; bitPos <<= 4; }
    if (bitPos <= 0x3FFF) { pos += 2; bitPos <<= 2; }
    if (bitPos <= 0x7FFF) { pos += 1; }

    return pos;
#endif
}

/*****************************************************************************
*  FUNCTION:  omciUtl_initOmciSchema
*  PURPOSE:   Init OMCI schema.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_initOmciSchema(void)
{
    initOmciSchemaPtrTable();
}

/*****************************************************************************
*  FUNCTION:  omciUtl_exitOmciSchema
*  PURPOSE:   Free up OMCI schema resource.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_exitOmciSchema(void)
{
    resetOmciSchemaPtrTable();
}

/*****************************************************************************
*  FUNCTION:  omciUtl_insertOmciSchema
*  PURPOSE:   Insert an OMCI ME schema element into the OMCI schema treee.
*  PARAMETERS:
*      objInfoP - pointer to the ME object schema.
*      paramInfoP - pointer to the ME attribute schema.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciUtl_insertOmciSchema(OmciObjectInfo_t *objInfoP,
  OmciParamInfo_t *paramInfoP)
{
    OmciSchemaObjNode *nodeP = NULL;

    if ((objInfoP == NULL) || (paramInfoP == NULL))
    {
        omciutl_error("Invalid ptrs, objInfoP=%p, paramInfoP=%p.\n",
          objInfoP, paramInfoP);
        return;
    }

    nodeP = omciMem_alloc(sizeof(OmciSchemaObjNode));
    if (nodeP == NULL)
    {
        omciutl_error("malloc() failed, size=%zu.\n",
          sizeof(OmciSchemaObjNode));
        return;
    }

    setOmciSchemaEntry(nodeP, objInfoP, paramInfoP);
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciSchemaParamsInfo
*  PURPOSE:   Get OMCI parameter schema (not actual values) of the specified
*             oid.
*  PARAMETERS:
*      oid - object id.
*      paramInfoListPP - pointer to the returned parameter list. It is a
*        pointer to the OMCI schema. Caller should not free the memory of
*        paramInfoListPP.
*      entryNumP - pointer to the number of entries in the parameter list.
*  RETURNS:
*      BcmRet.
*  NOTES:
*****************************************************************************/
BcmRet omciUtl_getOmciSchemaParamsInfo(UINT16 oid, OmciParamInfo_t
  **paramInfoListPP, SINT32 *entryNumP)
{
    OmciSchemaObjNode *nodeP = NULL;
    UINT32 oidKey = oid;

    if ((paramInfoListPP == NULL) || (entryNumP == NULL))
    {
        omciutl_error("Invalid argument, paramInfoListPP=%p, entryNumP=%p",
          paramInfoListPP, entryNumP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    nodeP = getOmciSchemaEntry(oid);
    if (nodeP == NULL)
    {
        omciutl_error("Invalid oid %u", oidKey);
        return BCMRET_INTERNAL_ERROR;
    }

    if (nodeP->objInfoP->totalParams == 0)
    {
        *paramInfoListPP = NULL;
        *entryNumP = 0;
    }
    else
    {
        *paramInfoListPP = nodeP->paramInfoP;
        *entryNumP = nodeP->objInfoP->totalParams;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getObjName
*  PURPOSE:   Get object name of the specified oid.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      Object name.
*  NOTES:
*      None.
*****************************************************************************/
char *omciUtl_getObjName(UINT16 oid)
{
    OmciSchemaObjNode *nodeP = getOmciSchemaEntry(oid);

    if ((nodeP == NULL) || (nodeP->objInfoP == NULL))
    {
        omciutl_error("Invalid oid %u (max=%u)", oid, OMCI_MAX_OID);
        return "n/a";
    }

    return (nodeP->objInfoP->objectName);
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciSchemaAttrInfoByName
*  PURPOSE:   Get OMCI ME attribute info based on the attribute name.
*  PARAMETERS:
*      oid - object id.
*      paramNameP - pointer to the parameter name.
*      attrInfoP - pointer to attribute info (output).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_getOmciSchemaAttrInfoByName(UINT16 oid, char *paramNameP,
  OmciParamInfo_t *attrInfoP)
{
    OmciSchemaObjNode *nodeP = NULL;
    OmciParamInfo_t *paramInfoP = NULL;
    UINT32 paramNum = 0;
    UBOOL8 found = FALSE;
    UINT32 i;

    if ((paramNameP == NULL) || (attrInfoP == NULL))
    {
        omciutl_error("Invalid argument, paramNameP=%p, attrInfoP=%p",
          paramNameP, attrInfoP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    nodeP = getOmciSchemaEntry(oid);
    if (nodeP == NULL)
    {
        omciutl_error("Invalid oid %u (max=%u)", oid, OMCI_MAX_OID);
        return BCMRET_INTERNAL_ERROR;
    }

    paramNum = nodeP->objInfoP->totalParams;
    paramInfoP = nodeP->paramInfoP;

    for (i = 0; i < paramNum; i++, paramInfoP++)
    {
        if (omciUtl_strcasecmp(paramNameP, paramInfoP->paramName) == 0)
        {
            /* Found match. */
            found = TRUE;
            (void)memcpy_s(attrInfoP, sizeof(OmciParamInfo_t),
              paramInfoP, sizeof(OmciParamInfo_t));
            break;
        }
    }

    if (found != TRUE)
    {
        omciutl_error("oid=%u schema does not have paramName=%s",
          oid, paramNameP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getOmciSchemaAttrInfo
*  PURPOSE:   Get OMCI ME attribute info based on the attribute index.
*  PARAMETERS:
*      oid - object id.
*      paramIdx - 0-based attribute index.
*      attrInfoP - pointer to attribute info (output).
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_getOmciSchemaAttrInfo(UINT16 oid, UINT32 paramIdx,
  OmciParamInfo_t *attrInfoP)
{
    OmciSchemaObjNode *nodeP = NULL;

    if (attrInfoP == NULL)
    {
        omciutl_error("attrInfoP is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    nodeP = getOmciSchemaEntry(oid);
    if (nodeP == NULL)
    {
        omciutl_error("Invalid oid %u (max=%u)", oid, OMCI_MAX_OID);
        return BCMRET_INTERNAL_ERROR;
    }

    if (paramIdx >= nodeP->objInfoP->totalParams)
    {
        omciutl_error("Invalid paramIdx %u (oid=%u)", paramIdx, oid);
        return BCMRET_INVALID_ARGUMENTS;
    }

    (void)memcpy_s(attrInfoP, sizeof(OmciParamInfo_t),
      &(nodeP->paramInfoP[paramIdx]), sizeof(OmciParamInfo_t));

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_setOmciSchemaParamDefaultValue
*  PURPOSE:   Update default attribute value in the OMCI schema.
*  PARAMETERS:
*      oid - object id.
*      paramNameP - pointer to the parameter name.
*      strValP - pointer to the default value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_setOmciSchemaParamDefaultValue(UINT16 oid, char *paramNameP,
  char *strValP)
{
    OmciSchemaObjNode *nodeP = NULL;
    OmciParamInfo_t *paramInfoP = NULL;
    UINT32 paramNum = 0;
    UBOOL8 found = FALSE;
    UINT32 i;
    BcmRet ret = BCMRET_SUCCESS;

    if ((paramNameP == NULL) || (strValP == NULL))
    {
        omciutl_error("Invalid argument, paramNameP=%p, strValP=%p",
          paramNameP, strValP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    nodeP = getOmciSchemaEntry(oid);
    if ((nodeP == NULL) || (nodeP->objInfoP == NULL))
    {
        omciutl_error("Invalid oid %u", oid);
        return BCMRET_INTERNAL_ERROR;
    }

    if (nodeP->objInfoP->totalParams == 0)
    {
        omciutl_error("oid=%u, totalParams=0", oid);
        return BCMRET_INVALID_ARGUMENTS;
    }

    paramNum = nodeP->objInfoP->totalParams;
    paramInfoP = nodeP->paramInfoP;

    for (i = 0; i < paramNum; i++, paramInfoP++)
    {
        if (omciUtl_strcasecmp(paramNameP, paramInfoP->paramName) == 0)
        {
            /* Found match. */
            found = TRUE;
            if ((ret = omciUtl_validateParamValStr(paramInfoP, strValP))
              == BCMRET_SUCCESS)
            {
                omciMem_strrep(paramInfoP->defaultValue, strValP);
                /*
                 * Overwriting the schema default value also implies
                 * to bypass the device info.
                 */
                paramInfoP->bypassDevInfo = TRUE;
            }
            break;
        }
    }

    if (found != TRUE)
    {
        omciutl_error("oid=%u schema does not have paramName=%s",
          oid, paramNameP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_validateParamVal
*  PURPOSE:   Validate parameter value with schema.
*  PARAMETERS:
*      paramInfoP - pointer to the parameter schema.
*      inValP - pointer to the input parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_validateParamVal(OmciParamInfo_t *paramInfoP, void *inValP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if ((paramInfoP == NULL) || (inValP == NULL))
    {
        omciutl_error("Invalid inputs, ret=%d", BCMRET_INVALID_ARGUMENTS);
        return BCMRET_INVALID_ARGUMENTS;
    }

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            UBOOL8 val = *((UBOOL8*)inValP);

            if ((val != TRUE) && (val != FALSE))
            {
                ret = BCMRET_INVALID_PARAM_VALUE;
            }
            break;
        }
        case OMCI_ATTR_TYPE_SINT:
        {
            SINT32 val = *((SINT32*)inValP);

            if ((paramInfoP->minVal != 0) || (paramInfoP->maxVal != 0))
            {
                if ((val < (SINT32)paramInfoP->minVal) ||
                  (val > (SINT32)paramInfoP->maxVal))
                {
                    ret = BCMRET_INVALID_PARAM_VALUE;
                }
            }
            break;
        }
        case OMCI_ATTR_TYPE_UINT:
        {
            UINT32 val = *((UINT32*)inValP);

            if ((paramInfoP->minVal != 0) || (paramInfoP->maxVal != 0))
            {
                if ((val < (UINT32)paramInfoP->minVal) ||
                  (val > (UINT32)paramInfoP->maxVal))
                {
                    ret = BCMRET_INVALID_PARAM_VALUE;
                }
            }
            break;
        }
        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            UINT32 maxLen = (UINT32)paramInfoP->maxVal;
            UINT32 actualLen = (inValP == NULL) ? 0 : strlen((char*)inValP)/2;

            ret = (actualLen <= maxLen) ? BCMRET_SUCCESS :
              BCMRET_INVALID_PARAM_VALUE;
            break;
        }
        case OMCI_ATTR_TYPE_UINT64:
        case OMCI_ATTR_TYPE_STRING:
        default:
        {
            /* No range checking. */
            break;
        }
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciutl_error("Param validation failed, name=%s, type=%s, ret=%d",
          paramInfoP->paramName, omciAttrType[paramInfoP->type], ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_validateParamValStr
*  PURPOSE:   Validate parameter value (in string format) with schema.
*  PARAMETERS:
*      paramInfoP - pointer to the parameter schema.
*      strValP - pointer to the input parameter value in string format.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciUtl_validateParamValStr(OmciParamInfo_t *paramInfoP, char *strValP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if ((paramInfoP == NULL) || (strValP == NULL))
    {
        omciutl_error("Invalid inputs, ret=%d", BCMRET_INVALID_ARGUMENTS);
        return BCMRET_INVALID_ARGUMENTS;
    }

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            UBOOL8 val;

            ret = omciUtl_strToBool(strValP, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciUtl_validateParamVal(paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_SINT:
        {
            SINT32 val;

            ret = (BcmRet)omciUtl_strtol(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciUtl_validateParamVal(paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_UINT:
        {
            UINT32 val;

            ret = (BcmRet)omciUtl_strtoul(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciUtl_validateParamVal(paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            ret = omciUtl_validateParamVal(paramInfoP, strValP);
            break;
        }
        case OMCI_ATTR_TYPE_UINT64:
        case OMCI_ATTR_TYPE_STRING:
        default:
        {
            /* No range checking. */
            break;
        }
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciutl_error("Param validation failed, name=%s, type=%s, "
          "strValP=%s, ret=%d",
          paramInfoP->paramName, omciAttrType[paramInfoP->type],
          strValP, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getMeGroupName
*  PURPOSE:   Get ME group name based on the given group oid.
*  PARAMETERS:
*      groupOid - parent/group oid.
*  RETURNS:
*      A valid group name, or "NA" if not applicable.
*  NOTES:
*      None.
*****************************************************************************/
char *omciUtl_getMeGroupName(UINT16 groupOid)
{
    UINT32 idx;

    for (idx = 0; idx < omciMeGroupArraySize; idx++)
    {
        if (omciMeGroup[idx].oid == groupOid)
        {
            return omciMeGroup[idx].name;
        }
    }

    /* Return "NA" if not found/applicable. */
    return "NA";
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getMeFullPathByOidMeId
*  PURPOSE:   Convert OMCI oidMeId to a full path string.
*  PARAMETERS:
*      oid - OMCI object id.
*      meId - OMCI ME id.
*      fullpathPP - pointer to the full path string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*    Examples:
*      G_988.EquipmentManagement.SoftwareImage.1
*      G_988.Layer2DataServices.MacBridgeServiceProfile.
*****************************************************************************/
BcmRet omciUtl_getMeFullPathByOidMeId(UINT16 oid, UINT32 meId,
  char **fullpathPP)
{
    OmciMdmOidClassId_t info = {0};
    omciMeInfo_t *meInfoP = NULL;
    char fullPath[BUFLEN_256] = {0};
    UINT16 offset = 0, wrote = 0, max = BUFLEN_256;

    if (fullpathPP == NULL)
    {
        omciutl_error("fullpathPP is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    info.mdmOid = oid;
    omciUtl_oidToClassId(&info);

    meInfoP = omciUtl_getOmciMeInfo(info.classId);
    if (meInfoP == NULL)
    {
        omciutl_error("Invalid meOid=%u", oid);
        return BCMRET_INVALID_ARGUMENTS;
    }

    wrote = snprintf(&fullPath[offset], max - offset, "G_988.%s.%s.",
      omciUtl_getMeGroupName(meInfoP->parentMdmOid), meInfoP->name);
    offset += wrote;

    if (meId != OMCI_MEID_ALL)
    {
        wrote = snprintf(&fullPath[offset], max - offset, "%u.", meId);
    }

    *fullpathPP = omciMem_strdup(fullPath);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciUtl_getMeKeyByFullPath
*  PURPOSE:   Convert OMCI ME full path string to oidMeId.
*  PARAMETERS:
*      fullpathP - pointer to the full path string.
*      oidP - pointer to OMCI object id (output).
*      meIdP - pointer to OMCI ME id (output).
*  RETURNS:
*      BcmRet.
*  NOTES:
*    Examples:
*      G_988.EquipmentManagement.SoftwareImage.1
*      G_988.Layer2DataServices.MacBridgeServiceProfile.
*****************************************************************************/
BcmRet omciUtl_getMeKeyByFullPath(char *fullpathP, UINT16 *oidP, UINT32 *meIdP)
{
    int paramNum = 0;
    char groupName[BUFLEN_64] __attribute__((unused)) = {0};
    char meName[BUFLEN_64] = {0};
    char meIdStr[BUFLEN_64] = {0};
    SINT32 meClass;
    omciMeInfo_t *meInfoP = NULL;

    if ((fullpathP == NULL) || (oidP == NULL) || (meIdP == NULL))
    {
        omciutl_error("Invalid fullpathP=%p, oidP=%p, meIdP=%p",
          fullpathP, oidP, meIdP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    paramNum = sscanf(fullpathP, "G_988.%63[^.].%63[^.].%63s",
      groupName, meName, meIdStr);
    if ((paramNum != 2) && (paramNum != 3))
    {
        omciutl_error("Invalid fullpathP=%s, paramNum=%d", fullpathP, paramNum);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if ((meClass = omciUtl_getOmciMeClassByName(meName)) < 0)
    {
        omciutl_error("Invalid fullpathP=%s, meClass=%d", fullpathP, meClass);
        return BCMRET_INVALID_ARGUMENTS;
    }

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciutl_error("getOmciMeInfo() failed, meClass=%d", meClass);
        return BCMRET_INVALID_ARGUMENTS;
    }

    *oidP = meInfoP->mdmOid;
    *meIdP = (paramNum == 3) ? (UINT32)atoi(meIdStr) : OMCI_MEID_ALL;

    return BCMRET_SUCCESS;
}

