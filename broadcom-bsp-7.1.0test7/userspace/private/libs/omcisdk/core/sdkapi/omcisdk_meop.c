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
*      OMCISDK API functions for ME Create, Delete, Set and Get operations.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciutl_cmn.h"
#include "omcisdk_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  osapi_getMeTableAttrWholeLocked
*  PURPOSE:   Get whole table of a table attribute.
*  PARAMETERS:
*      oidMeIdP - parent ME oid and ME id.
*      oidTa - object id for the table attribute.
*      tableInfoP - pointer to the table info.
*      tablePP - pointer to the obtained whole table in binary buffer format,
*                the buffer size is defined in tableSizeP. This is not an
*                object structure that includes oid; caller is responsible
*                for freeing the buffer.
*      tableSizeP - returned table size in bytes.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_getMeTableAttrWholeLocked(OmciOidMeId *oidMeIdP, UINT16 oidTa,
  OmciTableAttrInfo_t *tableInfoP, void **tablePP, UINT32 *tableSizeP)
{
    OMCI_CUSTOM_FNC_GET custFunc = NULL;
    UBOOL8 found = FALSE;
    void *tableP = NULL;
    UINT32 tableSize = 0;
    void *objP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    custFunc = rutMib_getMeCustomFunc(oidTa, 1);
    if (custFunc == NULL)
    {
        omciLog_error("rutMib_getMeCustomFunc() failed, "
          "oidMeId(%u,%u), oidTa=%d",
          oidMeIdP->_oid, oidMeIdP->managedEntityId, oidTa);
        goto out1;
    }

    found = mibWrapper_getObjByOidMeId(oidMeIdP->_oid,
      oidMeIdP->managedEntityId, &objP, NULL);
    if (found == FALSE)
    {
        omciLog_error("mibWrapper_getObjByOidMeId() failed, oidMeId(%u,%u)",
          oidMeIdP->_oid, oidMeIdP->managedEntityId);
        goto out1;
    }

    rutMib_getMeTblPreProcFunc(oidMeIdP->_oid, oidMeIdP->managedEntityId,
      oidTa, objP);

    ret = custFunc(OID(oidMeIdP), MEID(oidMeIdP), oidTa, tableInfoP->attrSize,
      &tableP, &tableSize);
    if (ret == CMSRET_SUCCESS)
    {
        *tablePP = tableP;
        *tableSizeP = tableSize;
    }
    else
    {
        omciLog_error("custFunc() failed, oidMeId(%u,%u), oidTa=%d",
          oidMeIdP->_oid, oidMeIdP->managedEntityId, oidTa);
    }

out1:
    mibWrapper_checkAndFreeObj(objP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_setMeTableAttrLocked
*  PURPOSE:   Set one or more table entries.
*  PARAMETERS:
*      oidMeIdP - parent ME oid and ME id.
*      oidTa - object id for the table attribute.
*      meObjP - pointer to the ME object (not the table attribute object)
*               that includes table attribute entries as its parameter.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_setMeTableAttrLocked(OmciOidMeId *oidMeIdP, UINT16 oidTa,
  void *meObjP)
{
    OMCI_CUSTOM_FNC_SET custFunc = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    custFunc = rutMib_getMeCustomFunc(oidTa, 0);
    if (custFunc == NULL)
    {
        omciLog_error("rutMib_getMeCustomFunc() failed, "
          "oidMeId(%u,%u), oidTa=%d",
          OID(oidMeIdP), MEID(oidMeIdP), oidTa);
        goto out1;
    }

    ret = custFunc(OID(oidMeIdP), MEID(oidMeIdP), meObjP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("custFunc() failed, oidMeId(%u,%u), oidTa=%d",
          OID(oidMeIdP), MEID(oidMeIdP), oidTa);
    }

out1:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_updateMeTableAttrLocked
*  PURPOSE:   Update (add/set/remove) one table entry. This API can be used
*             for the update of read-only table attributes based on the
*             external events (DHCP, etc.).
*  PARAMETERS:
*      oidMe - object id for the ME (parent).
*      meId - OMCI ME id.
*      oidTa - table attribute oid.
*      action - add/remove entry.
*      entrP - pointer to the input hex buffer.
*      entryLen - hex buffer length.
*      keyOffset - key starting offset in the entry.
*      keyLen - key length.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_updateMeTableAttrLocked(UINT16 oidMe, UINT32 meId,
  UINT16 oidTa, OmciEntryAction action, UINT8 *entryP, UINT32 entryLen,
  UINT32 keyOffset, UINT16 keyLen)
{
    char *hexStr = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    ret = omciUtl_binaryBufToHexString((UINT8*)entryP, entryLen, &hexStr);
    if ((ret == CMSRET_SUCCESS) && (hexStr != NULL) && (strlen(hexStr) != 0))
    {
        if (strlen(hexStr) != (entryLen << 1))
        {
            ret = CMSRET_INVALID_PARAM_VALUE;
            omciLog_error("strlen(%s), len=%d",  hexStr, entryLen);
        }
        else
        {
            mibWrapper_setSingleTableEntryByOidMeId(oidMe, meId, oidTa,
              action, hexStr, entryLen << 1, keyOffset << 1, keyLen << 1);
        }
    }
    else
    {
        ret = CMSRET_INVALID_PARAM_VALUE;
        omciLog_error("Invalid table attr content, oidMeId(%u,%u), oidTa=%d",
          oidMe, meId, oidTa);
        omciUtl_dumpMem(entryP, entryLen);
    }

    omciMem_freeAndNullPtr(hexStr);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_setPmMode
*  PURPOSE:   Set the OMCI PM GET flag.
*  PARAMETERS:
*      pmMode - OMCI_PM_GET_15_MINUTES or OMCI_PM_GET_CURRENT.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_setPmModeLocked(OmciPmGetType pmMode)
{
    omciCfg_setPmMode(pmMode);
}
