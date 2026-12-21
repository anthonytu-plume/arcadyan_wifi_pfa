/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCISDK API functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omciutl_cmn.h"
#include "rut_mib_lkup.h"
#include "rut_mib_cfg.h"
#include "omcisdk_api.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    UINT32 total;
    UINT32 idx;
    OmciObjKey *objListP;
} OmciMeListScratchPad_t;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static SINT32 getMeInstNum(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP);
static SINT32 getMeInfo(UINT32 meClass, omciMeInfo_t *meInfoP,
  void *contextP);


/* ---- Private Variables ------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getMeInstNum
*  PURPOSE:   Callback function to get number of ME instances in the ME list.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 getMeInstNum(UINT32 meClass __attribute__((unused)),
  omciMeInfo_t *meInfoP, void *contextP)
{
    UINT32 instCount;
    UINT32 *totalP = (UINT32*)contextP;
    CmsRet ret = CMSRET_SUCCESS;

    ret = mibWrapper_getMeInstNumbyOid(meInfoP->mdmOid, &instCount);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("getMeInstNumbyOid() failed, oid=%u, ret=%d",
          meInfoP->mdmOid, ret);
    }
    else
    {
        *totalP += instCount;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  getMeInfo
*  PURPOSE:   Callback function to get ME oidMeId in the ME list.
*  PARAMETERS:
*      meClass - ME class.
*      meInfoP - pointer to ME info.
*      contextP - pointer to callback context.
*  RETURNS:
*      0 - success, < 0 failure.
*  NOTES:
*      None.
*****************************************************************************/
static SINT32 getMeInfo(UINT32 meClass __attribute__((unused)),
  omciMeInfo_t *meInfoP, void *contextP)
{
    UINT32 meInst = OMCI_MEID_ALL;
    OmciGenObject *objP = NULL;
    OmciMeListScratchPad_t *meListP = (OmciMeListScratchPad_t*)contextP;
    OmciObjKey *entryP = NULL;
    UBOOL8 found = TRUE;

    while (found)
    {
        found = mibWrapper_getNextObjByOidMeId(meInfoP->mdmOid, meInst,
          MIBACCESS_NOCALLBACK, (void**)&objP, NULL);
        if (found != TRUE)
        {
            break;
        }

        if (meListP->idx >= meListP->total)
        {
            omciLog_error("ME count/fill mismatch, oid=%u, total=%u; "
              "aborting getMeList to avoid buffer overrun",
              meInfoP->mdmOid, meListP->total);
            mibWrapper_checkAndFreeObj(objP);
            return -1;
        }

        entryP = &(meListP->objListP[meListP->idx]);
        entryP->oid = meInfoP->mdmOid;
        entryP->meId = MEID(objP);
        meInst = MEID(objP);
        meListP->idx++;

        mibWrapper_checkAndFreeObj(objP);
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  osapi_getMeList
*  PURPOSE:   Get list of all OMCI ME instances.
*  PARAMETERS:
*      meListPP - pointer to the returned ME instance list.
*      entryNumP - pointer to the number of entries in the ME instance list.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller is responsible for freeing meListPP.
*****************************************************************************/
CmsRet osapi_getMeList(OmciObjKey **meListPP, SINT32 *entryNumP)
{
    OmciMeListScratchPad_t meList = {0};
    CmsRet ret = CMSRET_SUCCESS;
    int rc = 0;

    if ((meListPP == NULL) || (entryNumP == NULL))
    {
        omciLog_error("Invalid argument, meListPP=%p, entryNumP=%p",
          meListPP, entryNumP);
        return CMSRET_INVALID_ARGUMENTS;
    }

    omcimib_lock();
    rc = omciUtl_traverseSupportedMeInfo(getMeInstNum, &(meList.total));
    if (rc == 0)
    {
        meList.objListP = omciMem_alloc(meList.total * sizeof(OmciObjKey));
        if (meList.objListP == NULL)
        {
            omciLog_error("omciMem_alloc() failed total=%u", meList.total);
            ret = CMSRET_INTERNAL_ERROR;
        }
        else
        {
            rc = omciUtl_traverseSupportedMeInfo(getMeInfo, &meList);
            if (rc == 0)
            {
                *entryNumP = meList.total;
                *meListPP = meList.objListP;
            }
            else
            {
                omciLog_error("traverseSupportedMeInfo(getMeInfo) failed, "
                  "rc=%d", rc);
                omciMem_free(meList.objListP);
                ret = CMSRET_INTERNAL_ERROR;
            }
        }
    }
    else
    {
        omciLog_error("traverseSupportedMeInfo() failed");
        ret = CMSRET_INTERNAL_ERROR;
    }

    omcimib_unlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_getParamInfo
*  PURPOSE:   Get parameter information (not actual values) of the specified
*             oid.
*  PARAMETERS:
*      oid - object id.
*      paramInfoListPP - pointer to the returned parameter list.
*      entryNumP - pointer to the number of entries in the parameter list.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_getParamInfo(MdmObjectId oid, OmciParamInfo_t
  **paramInfoListPP, SINT32 *entryNumP)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = (CmsRet)omciUtl_getOmciSchemaParamsInfo(oid, paramInfoListPP,
      entryNumP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_getOmciMe
*  PURPOSE:   Get the given OMCI ME instance and related info.
*  PARAMETERS:
*      opCode - GET/GETNEXT.
*      oid - object id.
*      meId - ME id.
*      objDataP - pointer to the OMCI data if found.
*  RETURNS:
*      Found or not.
*  NOTES:
*      Caller should free up the memory allocated for OmciMeObjData.
*****************************************************************************/
UBOOL8 osapi_getOmciMe(OmciObjOpCode opCode, MdmObjectId oid, UINT32 meId,
  OmciMeObjData *objDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    void *extP = NULL;
    OmciParamInfo_t *attrInfoListP = NULL;
    SINT32 attrNum = 0;
    UINT32 extSize;
    int ret = 0;

    memset(objDataP, 0x0, sizeof(OmciMeObjData));

    omcimib_lock();

    found = (opCode == OBJ_OP_GET) ?
      rutMib_getObjByOidMeId(oid, meId, (void**)&objP) :
      rutMib_getNextObjByOidMeId(oid, meId, (void**)&objP);
    if (found != TRUE)
    {
        ret = -1;
        goto out1;
    }

    /* Find number of attributes, oid is excluded. */
    if (omciUtl_getOmciSchemaParamsInfo(oid, &attrInfoListP, &attrNum)
      != BCMRET_SUCCESS)
    {
        ret = -1;
        omciLog_error("mibWrapper_getParamInfo() failed, oid=%u", oid);
        goto out1;
    }

    objDataP->objP = objP;
    objDataP->objSize = omciUtl_getObjSize(oid);
    objDataP->paramNum = (UINT32)attrNum;

    extSize = omciUtl_getObjExtSize((UINT8*)objP, attrInfoListP, attrNum);
    if (extSize != 0)
    {
        extP = omciMem_alloc(extSize);
        if (extP == NULL)
        {
            ret = -1;
            omciLog_error("omciMem_alloc() failed, oid=%u, extSize=%u",
              oid, extSize);
            goto out1;
        }

        omciUtl_updateObjExt(attrInfoListP, &objDataP->paramInfo[0],
          (UINT8*)objP, (UINT8*)extP, attrNum);
        objDataP->extP = extP;
        objDataP->extSize = extSize;
    }

    ret = 0;

    omciLog_debug("paramNum=%u, objSize=%u, extSize=%u, objP=%p, extP=%p\n",
      objDataP->paramNum, objDataP->objSize, objDataP->extSize,
      objDataP->objP, objDataP->extP);

out1:
    omcimib_unlock();

    if (ret != 0)
    {
        mibWrapper_checkAndFreeObj(objP);
        memset(objDataP, 0x0, sizeof(OmciMeObjData));
        found = FALSE;
    }

    return found;
}
