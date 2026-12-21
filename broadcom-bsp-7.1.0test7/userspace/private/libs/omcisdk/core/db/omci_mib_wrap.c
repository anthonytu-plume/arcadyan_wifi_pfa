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
*      OMCI MIB wrapper defines OMCI-oriented MIB operation APIs. It provides
*      an abstraction of the ME and table attribute operations from the MIB
*      implementation specifics.
*      In case two wrapper APIs are provided for a similar function, one uses
*      {oid, meInst} as input, the other uses InstanceInfo as input, choose
*      the API using {oid, meInst}.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "mdmlite_api.h"
#include "omcimib_wrap.h"
#include "omciutl_cmn.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Private instance info for wrapper implementation. */
typedef union
{
    InstanceIdStack iidStack;
    struct
    {
        UINT32 meId;
        UINT32 entryId;
    } omci;
    InstanceInfo opaqueData;
} InstanceInfoPriv;

/* The context definition for traversing oids. */
typedef struct
{
    void *funcP;
    void *ctxP;
} TravOidsCtx;


/* ---- Macro API definitions --------------------------------------------- */

#define isParamTypeBool(_t) ((_t) == _MPT_BOOLEAN)
#define isParamTypeInt(_t) (((_t) == _MPT_INTEGER) || ((_t) == _MPT_UNSIGNED_INTEGER))
#define isParamTypeOctetStr(_t) (((_t) == _MPT_STRING) || ((_t) == _MPT_HEX_BINARY))

#define copyInstanceInfoStack(_iiP, _iidStackP) \
  memcpy(&(_iiP)->iidStack, (_iidStackP), sizeof(InstanceIdStack))

#define convertFlag(_f) ((_f))


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 getObjByOidMeId(MdmObjectId oid, UINT32 meInst, UINT32 cmsFlags,
  void **objPP, InstanceIdStack *iidStackP);
static CmsRet addObj(MdmObjectId oid, UINT32 cmsFlags, InstanceInfo *iiMeP,
  void **objPP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getObjByOidMeId
*  PURPOSE:   Get an OMCI object based on the specified ME instance.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      cmsFlags - get flags.
*      objPP - pointer to the obtained object.
*      iidStackP - pointer to instance stack.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
static UBOOL8 getObjByOidMeId(MdmObjectId oid, UINT32 meInst, UINT32 cmsFlags,
  void **objPP, InstanceIdStack *iidStackP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    OmciGenObject *objP = NULL;

    while ((!found) && _cmsObj_getNextFlags(oid, &iidStack,
      cmsFlags, (void**)&objP) == CMSRET_SUCCESS)
    {
        if (meInst == objP->managedEntityId)
        {
            found = TRUE;
            if (iidStackP != NULL)
            {
                memcpy(iidStackP, &iidStack, sizeof(InstanceIdStack));
            }
            if (objPP != NULL)
            {
                *objPP = objP;
                break;
            }
        }
        _cmsObj_free((void**)&objP);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  addObj
*  PURPOSE:   Add an object. Caller should use mibWrapper_setObj() to set
*             the object into the MIB.
*  PARAMETERS:
*      oid - object id.
*      cmsFlags - set flags.
*      iiMeP - pointer to the ME instance info.
*      objPP - pointer to the obtained object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
static CmsRet addObj(MdmObjectId oid, UINT32 cmsFlags, InstanceInfo *iiMeP,
  void **objPP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = _cmsObj_addInstance(oid, &(iiPrivP->iidStack), cmsFlags);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("_cmsObj_addInstance() failed, ret=%d", ret);
        return ret;
    }

    /* No need to invoke STL handler when creating an object. */
    ret = _cmsObj_get(oid, &(iiPrivP->iidStack), OGF_NO_VALUE_UPDATE,
      (void**)objPP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("_cmsObj_get() failed, ret=%d", ret);
        return ret;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObj
*  PURPOSE:   Add an object. Caller should use mibWrapper_setObj() to set
*             the object into the MIB.
*  PARAMETERS:
*      oid - object id.
*      iiMeP - pointer to the ME instance info.
*      objPP - pointer to the obtained object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned object in objPP.
*      Do not use this API in the new code.
*****************************************************************************/
CmsRet mibWrapper_addObj(MdmObjectId oid, InstanceInfo *iiMeP, void **objPP)
{
    if ((iiMeP == NULL) || (objPP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objPP=%p", iiMeP, objPP);
        return CMSRET_INVALID_ARGUMENTS;
    }

    return addObj(oid, 0, iiMeP, objPP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_checkAndFreeObj
*  PURPOSE:   Free an object.
*  PARAMETERS:
*      objP - pointer to the object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_checkAndFreeObj(void *objP)
{
    if (objP != NULL)
    {
        _cmsObj_free((void**)&objP);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjByOidMeId
*  PURPOSE:   Add an object based on the specified ME instance. Caller should
*             use mibWrapper_setObj() to set the object into the MIB.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      setFlags - set flags.
*      iiMeP - pointer to the returned ME instance info.
*      objPP - pointer to the returned obtained object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
CmsRet mibWrapper_addObjByOidMeId(MdmObjectId oid, UINT32 meInst,
  UINT32 setFlags, InstanceInfo *iiMeP, void **objPP)
{
    void *objP = NULL;
    InstanceInfoPriv ii;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (objPP == NULL)
    {
        omciLog_error("objPP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    INIT_INSTANCE_ID_STACK(&ii.iidStack);

    ret = addObj(oid, convertFlag(setFlags), (InstanceInfoP)&ii, &objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("addObj() failed, oidMeId(%u,%u), ret=%d",
          oid, meInst, ret);
        return ret;
    }

    /* Set the ME ID. */
    ret = _cmsObj_setNthParam(objP, 0, &meInst);
    if (ret != CMSRET_SUCCESS)
    {
        /* Remove instance, no need to invoke the CRUD callback function. */
        ret = mibWrapper_deleteObjNoRclCb(oid, (InstanceInfo*)&ii);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("deleteObj() failed, oidMeId(%u,%u), ret=%d",
              oid, meInst, ret);
        }

        mibWrapper_checkAndFreeObj(objP);
        omciLog_error("setNthParam() failed, oidMeId(%u,%u), ret=%d",
          oid, meInst, ret);
        return ret;
    }

    if (ret == CMSRET_SUCCESS)
    {
        *objPP = objP;

        if (iiMeP != NULL)
        {
            memcpy(iiMeP, &ii, sizeof(InstanceInfo));
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjDataByOidMeId
*  PURPOSE:   Add an object instance to the OMCI MIB.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_addObjDataByOidMeId(MdmObjectId oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP)
{
    void *objP = NULL;
    InstanceInfo ii;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (mibWrapper_getObjByOidMeId(oid, meInst, (void**)&objP, &ii) == TRUE)
    {
        omciLog_debug("oidMeId(%u,%u) is already existed", oid, meInst);
        mibWrapper_checkAndFreeObj(objP);
        return CMSRET_OBJECT_ALREADY_EXISTS;
    }

    ret = mibWrapper_addObjByOidMeId(oid, meInst, setFlags, &ii, &objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibWrapper_addObj() failed, oidMeId(%u,%u), ret=%d",
          oid, meInst, ret);
    }
    else
    {
        if (updateObjFunc != NULL)
        {
            (void)updateObjFunc(objP, updateDataP);
        }
        if ((setFlags & MIBACCESS_NOCALLBACK) == 0)
        {
            ret = mibWrapper_setObj(&ii, objP);
            /* Remove instance if failed. */
            ret = (ret == CMSRET_SUCCESS) ? ret :
              mibWrapper_deleteObjNoRclCb(oid, &ii);
            if (ret != CMSRET_SUCCESS)
            {
                omciLog_error("setObj()/deleteObj() failed, "
                  "oidMeId(%u,%u), ret=%d",
                  oid, meInst, ret);
            }
        }
        else
        {
            mibWrapper_setObjNoRclCb(&ii, objP);
        }
        mibWrapper_checkAndFreeObj(objP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_addObjEx
*  PURPOSE:   Insert an instantiated object (ME or Table attribute).
*  PARAMETERS:
*      oid - object id.
*      objP - pointer to the object to be inserted.
*      setFlags - set flags.
*      iiMeP - pointer to the resulting ME instance info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_addObjEx(MdmObjectId oid, void *objP, UINT32 setFlags,
  InstanceInfo *iiMeP)
{
    InstanceInfoPriv ii;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    INIT_INSTANCE_ID_STACK(&ii.iidStack);

    ret = _cmsObj_addInstanceEx(oid, objP, setFlags, &(ii.iidStack));
    if (ret == CMSRET_SUCCESS)
    {
        if (iiMeP != NULL)
        {
            memcpy(iiMeP, &ii, sizeof(InstanceInfo));
        }
    }
    else
    {
        omciLog_error("_cmsObj_insertInstance() failed, ret=%d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjDataByOidMeId
*  PURPOSE:   Set values of an object instance in the OMCI MIB.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id. When it is OMCI_MEID_ALL, update all object
*        instances with the same oid.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_setObjDataByOidMeId(MdmObjectId oid, UINT32 meInst,
  UINT32 setFlags, UpdateOmciObjFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    OmciGenObject *objP = NULL;
    UBOOL8 continueB = TRUE;
    UBOOL8 updatedB = FALSE;

    while ((continueB) && _cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS)
    {
        found = (meInst == OMCI_MEID_ALL) ? TRUE :
          (meInst == objP->managedEntityId);
        continueB = (meInst == OMCI_MEID_ALL) ||
          (meInst != objP->managedEntityId);
        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updatedB = updateObjFunc(objP, updateDataP);
            if (updatedB == TRUE)
            {
                if ((setFlags & MIBACCESS_NOCALLBACK) == 0)
                {
                    (void)_cmsObj_set(objP, &iidStack);
                }
                else
                {
                    (void)_cmsObj_setNoRclCallback(objP, &iidStack);
                }
            }
        }
        _cmsObj_free((void**)&objP);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByOidMeId
*  PURPOSE:   Get an OMCI object based on the specified ME instance.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      objPP - pointer to the obtained object.
*      iiP - pointer to the obtained object instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
UBOOL8 mibWrapper_getObjByOidMeId(MdmObjectId oid, UINT32 meInst,
  void **objPP, InstanceInfo *iiP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiP;

    /*
     * OMCI_MEID_ALL (0x10000) is an iteration-only sentinel and must
     * never be used as a real ME instance ID in a single-instance lookup.
     */
    if (meInst == OMCI_MEID_ALL)
    {
        return FALSE;
    }
#ifndef OMCIWA_ALLOW_MEID_FFFF
    if (meInst != INVALID_MEID)
#endif /* OMCIWA_ALLOW_MEID_FFFF */
    {
        found = getObjByOidMeId(oid, meInst, OGF_NO_VALUE_UPDATE,
          objPP, &iidStack);
        if ((found == TRUE) && (iiPrivP != NULL))
        {
            copyInstanceInfoStack(iiPrivP, &iidStack);
        }
    }
#ifndef OMCIWA_ALLOW_MEID_FFFF
    else
    {
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        omciLog_notice("Invalid oidMeId(%u,%u)", oid, meInst);
    }
#endif /* OMCIWA_ALLOW_MEID_FFFF */

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByOidMeIdFlags
*  PURPOSE:   Get an OMCI object based on the specified ME instance.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      getFlags - get flags.
*      objPP - pointer to the obtained object.
*      iiP - pointer to the obtained object instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
UBOOL8 mibWrapper_getObjByOidMeIdFlags(MdmObjectId oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP)
{
    UBOOL8 found = FALSE;
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiP;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    /*
     * OMCI_MEID_ALL (0x10000) is an iteration-only sentinel and must
     * never be used as a real ME instance ID in a single-instance lookup.
     */
    if (meInst == OMCI_MEID_ALL)
    {
        return FALSE;
    }
#ifndef OMCIWA_ALLOW_MEID_FFFF
    if (meInst != INVALID_MEID)
#endif /* OMCIWA_ALLOW_MEID_FFFF */
    {
        found = getObjByOidMeId(oid, meInst, convertFlag(getFlags),
          objPP, &iidStack);
        if ((found == TRUE) && (iiPrivP != NULL))
        {
            copyInstanceInfoStack(iiPrivP, &iidStack);
        }
    }
#ifndef OMCIWA_ALLOW_MEID_FFFF
    else
    {
        if (objPP != NULL)
        {
            *objPP = NULL;
        }
        omciLog_notice("Invalid oidMeId(%u,%u)", oid, meInst);
    }
#endif /* OMCIWA_ALLOW_MEID_FFFF */

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getNextObjByOidMeId
*  PURPOSE:   Get next OMCI object based on the specified ME instance.
*  PARAMETERS:
*      oid - object id.
*      meInst - a valid OMCI ME id, or OMCI_MEID_ALL to get the first
*               instance (start of iteration).
*      objPP - pointer to the obtained object.
*      iiP - pointer to the obtained object instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
UBOOL8 mibWrapper_getNextObjByOidMeId(MdmObjectId oid, UINT32 meInst,
  UINT32 getFlags, void **objPP, InstanceInfo *iiP)
{
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiP;
    OmciGenObject *objP = NULL;
    UINT32 prevMeId = OMCI_MEID_ALL;

    while ((found != TRUE) && (ret = _cmsObj_getNextFlags(oid, &iidStack,
      convertFlag(getFlags), (void**)&objP)) == CMSRET_SUCCESS)
    {
        if (meInst == OMCI_MEID_ALL)
        {
            found = TRUE;
        }
        else
        {
            if (prevMeId == meInst)
            {
                found = TRUE;
            }
            prevMeId = objP->managedEntityId;
        }

        if ((found == TRUE) && (iiPrivP != NULL))
        {
            copyInstanceInfoStack(iiPrivP, &iidStack);
        }

        if (found != TRUE)
        {
            _cmsObj_free((void**)&objP);
        }
    }

    if (objPP != NULL)
    {
        *objPP = (found == TRUE) ? objP : NULL;
    }
    else
    {
        if (objP != NULL)
        {
            _cmsObj_free((void**)&objP);
        }
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_copyInstanceInfoStack
*  PURPOSE:   Copy the instance info.
*  PARAMETERS:
*      iiP - pointer to the ME instance info.
*      iidStackP - pointer to returned instance stack.
*  RETURNS:
*      None.
*  NOTES:
*      Do not use this API in the new code.
*****************************************************************************/
void mibWrapper_copyInstanceInfoStack(InstanceInfo *iiP,
  const InstanceIdStack *iidStackP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiP;

    if ((iiP == NULL) || (iidStackP == NULL))
    {
        omciLog_error("Invalid argument, iiP=%p, iidStackP=%p", iiP, iidStackP);
        return;
    }

    memcpy(&iiPrivP->iidStack, iidStackP, sizeof(InstanceIdStack));
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getMeIdByTableAttr
*  PURPOSE:   Get the parent ME id from the table attribute info.
*  PARAMETERS:
*      oidTa - object id of the table attribute.
*      iidTaP - instance stack of the table attribute.
*      oidMe - object id for the ME (parent).
*      meInstP - pointer to the returned parent ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Do not use this API in the new code.
*****************************************************************************/
CmsRet mibWrapper_getMeIdByTableAttr(MdmObjectId oidTa __attribute__((unused)),
  InstanceIdStack *iidTaP, MdmObjectId oidMe, UINT32 *meInstP)
{
    InstanceIdStack iidStackMe;
    OmciGenObject *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    memcpy(&iidStackMe, iidTaP, sizeof(InstanceIdStack));
    iidStackMe.instance[iidStackMe.currentDepth] = 0;
    iidStackMe.currentDepth--;

    if ((ret = _cmsObj_get(oidMe, (const InstanceIdStack*)&iidStackMe,
      OGF_NO_VALUE_UPDATE, (void**)&objP)) != CMSRET_SUCCESS)
    {
        omciLog_error("Could not find the parent obj");
        return ret;
    }

    *meInstP = objP->managedEntityId;
    mibWrapper_checkAndFreeObj(objP);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObj
*  PURPOSE:   Set an object.
*  PARAMETERS:
*      iiMeP - pointer to the ME instance info.
*      objP - pointer to the object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_setObj(InstanceInfo *iiMeP, void *objP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;
    CmsRet ret = CMSRET_SUCCESS;

    if ((iiMeP == NULL) || (objP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objP=%p", iiMeP, objP);
        return CMSRET_INVALID_ARGUMENTS;
    }

    ret = _cmsObj_set(objP, &(iiPrivP->iidStack));

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjNoRclCb
*  PURPOSE:   Set an object, do not invoke the RCL handler.
*  PARAMETERS:
*      iiMeP - pointer to the ME instance info.
*      objP - pointer to the object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_setObjNoRclCb(InstanceInfo *iiMeP, void *objP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;
    CmsRet ret = CMSRET_SUCCESS;

    if ((iiMeP == NULL) || (objP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objP=%p", iiMeP, objP);
        return;
    }

    ret = _cmsObj_setNoRclCallback(objP, &(iiPrivP->iidStack));
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("setNoRclCallback() failed, ret=%d", ret);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setObjNoRclCbByOidMeId
*  PURPOSE:   Write a caller-owned object back to the MIB by (oid, meInst)
*             without firing any CRUD callback.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*      objP - pointer to the caller-owned object to store.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_setObjNoRclCbByOidMeId(UINT16 oid, UINT32 meInst, void *objP)
{
    InstanceInfo ii;

    if (objP == NULL)
    {
        omciLog_error("objP is NULL, oidMeId(%u,%u)", oid, meInst);
        return;
    }

    if (mibWrapper_getObjByOidMeId(oid, meInst, NULL, &ii) == FALSE)
    {
        omciLog_error("oidMeId(%u,%u) not found", oid, meInst);
        return;
    }

    mibWrapper_setObjNoRclCb(&ii, objP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteObj
*  PURPOSE:   Delete an object by the given oid and instance info.
*  PARAMETERS:
*      oid - object id.
*      iiMeP - pointer to the ME instance info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_deleteObj(MdmObjectId oid, InstanceInfo *iiMeP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    ret = _cmsObj_deleteInstance(oid, &(iiPrivP->iidStack), 0);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteObjNoRclCb
*  PURPOSE:   Delete an object by the given oid and instance info.
*  PARAMETERS:
*      oid - object id.
*      iiMeP - pointer to the ME instance info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_deleteObjNoRclCb(MdmObjectId oid, InstanceInfo *iiMeP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    ret = _cmsObj_deleteInstance(oid, &(iiPrivP->iidStack), OGF_NO_VALUE_UPDATE);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteObjByOidMeId
*  PURPOSE:   Delete object that has ME id matched with the given ME id.
*  PARAMETERS:
*      oid - object id.
*      meInst - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_deleteObjByOidMeId(UINT16 oid, UINT32 meInst)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

#ifndef OMCIWA_ALLOW_MEID_FFFF
    if ((meInst != INVALID_MEID) && (getObjByOidMeId(oid, meInst,
#else
    if ((getObjByOidMeId(oid, meInst,
#endif /* OMCIWA_ALLOW_MEID_FFFF */
      OGF_NO_VALUE_UPDATE, NULL, &iidStack) == TRUE))
    {
        /* Delete instance if found. */
        omciLog_debug("Deleting oidMeId(%u,%u)", oid, meInst);
        ret = _cmsObj_deleteInstance(oid, &iidStack, 0);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", oid, meInst);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObj
*  PURPOSE:   Get an object.
*  PARAMETERS:
*      oid - object id.
*      iiMeP - pointer to the ME instance info.
*      objPP - pointer to the obtained object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Do not use this API in the new code.
*****************************************************************************/
CmsRet mibWrapper_getObj(MdmObjectId oid, InstanceInfo *iiMeP, void **objPP)
{
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiMeP;

    if ((iiMeP == NULL) || (objPP == NULL))
    {
        omciLog_error("Invalid argument, iiMeP=%p, objPP=%p", iiMeP, objPP);
        return CMSRET_INVALID_ARGUMENTS;
    }

    return _cmsObj_get(oid, &(iiPrivP->iidStack), 0, objPP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_deleteInstancesByOid
*  PURPOSE:   Delete all instances of the given oid.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      None.
*  NOTES:
*      The object is going to be deleted anyway, use OGF_NO_VALUE_UPDATE
*      for better performance (some STL handlers may communicate with
*      external components).
*****************************************************************************/
void mibWrapper_deleteInstancesByOid(MdmObjectId oid)
{
    InstanceIdStack iid = EMPTY_INSTANCE_ID_STACK;
    OmciGenObject *objP = NULL;

    while (_cmsObj_getNextFlags(oid, &iid, OGF_NO_VALUE_UPDATE,
      (void**)&objP) == CMSRET_SUCCESS)
    {
        _cmsObj_deleteInstance(oid, &iid, 0);
        _cmsObj_free((void**)&objP);
        INIT_INSTANCE_ID_STACK(&iid);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getObjByTravComp
*  PURPOSE:   Get an OMCI object by traverse and compare.
*  PARAMETERS:
*      oid - object id.
*      cmpFunc - user supplied compare function.
*      ctxP - user supplied data.
*      objPP - pointer to the obtained object.
*      iiP - pointer to the obtained object instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objPP.
*****************************************************************************/
UBOOL8 mibWrapper_getObjByTravComp(MdmObjectId oid, TravCmpFunc cmpFunc,
  void *ctxP, void **objPP, InstanceInfo *iiP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiPrivP = (InstanceInfoPriv*)iiP;
    OmciGenObject *objP = NULL;

    while ((!found) && _cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS)
    {
        found = cmpFunc(objP, ctxP);
        if (found == TRUE)
        {
            if (iiPrivP != NULL)
            {
                memcpy(&(iiPrivP->iidStack), &iidStack,
                  sizeof(InstanceIdStack));
            }

            if (objPP != NULL)
            {
                *objPP = objP;
                break;
            }
        }
        _cmsObj_free((void**)&objP);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseObjEx
*  PURPOSE:   Traverse a regular object and invoke callback function.
*  PARAMETERS:
*      oid - object id.
*      getFlags - get flags.
*      cmpFunc - user supplied compare function.
*      actFunc - user supplied action function.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_traverseObjEx(MdmObjectId oid, UINT32 getFlags,
  TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    OmciGenObject *objP = NULL;
    UBOOL8 continueB = TRUE;

    while ((continueB) && _cmsObj_getNextFlags(oid, &iidStack,
      convertFlag(getFlags), (void**)&objP) == CMSRET_SUCCESS)
    {
        found = (cmpFunc != NULL) ? cmpFunc(objP, ctxP) : TRUE;
        if ((found == TRUE) && (actFunc != NULL))
        {
            continueB = actFunc(objP, ctxP);
        }
        _cmsObj_free((void**)&objP);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getTableAttrEntryByTravComp
*  PURPOSE:   Get an OMCI table object by traverse and compare.
*  PARAMETERS:
*      oidTa - object id for the table attribute.
*      iiMeP - pointer to the ME (parent) instance info.
*      cmpFunc - user supplied compare function.
*      ctxP - pointer to the user supplied data.
*      objTaPP - pointer to the obtained object.
*      iiTaP - pointer to the obtained table attribute instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objTaPP.
*****************************************************************************/
UBOOL8 mibWrapper_getTableAttrEntryByTravComp(MdmObjectId oidTa,
  InstanceInfo *iiMeP, TravCmpFunc cmpFunc, void *ctxP, void **objTaPP,
  InstanceInfo *iiTaP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidChild = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiMePrivP = (InstanceInfoPriv*)iiMeP;
    InstanceInfoPriv *iiTaPrivP = (InstanceInfoPriv*)iiTaP;
    OmciGenObject *objP = NULL;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return FALSE;
    }

    while ((!found) && _cmsObj_getNextInSubTreeFlags(oidTa,
      &(iiMePrivP->iidStack), &iidChild, OGF_NO_VALUE_UPDATE,
      (void**)&objP) == CMSRET_SUCCESS)
    {
        found = cmpFunc(objP, ctxP);
        if (found == TRUE)
        {
            if (iiTaPrivP != NULL)
            {
                memcpy(&(iiTaPrivP->iidStack), &iidChild,
                  sizeof(InstanceIdStack));
            }

            if (objTaPP != NULL)
            {
                *objTaPP = objP;
                break;
            }
        }
        _cmsObj_free((void**)&objP);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getTableAttrEntryByOidMeIdTravComp
*  PURPOSE:   Get an OMCI table object by traverse and compare.
*  PARAMETERS:
*      oidMe - object id for the ME (parent).
*      meInst - OMCI ME id.
*      oidTa - object id for the table attribute.
*      cmpFunc - user supplied compare function.
*      ctxP - pointer to the user supplied data.
*      objTaPP - pointer to the obtained table entry.
*      iiTaP - pointer to the obtained table entry instance info.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      Caller should free returned object in objTaPP.
*****************************************************************************/
UBOOL8 mibWrapper_getTableAttrEntryByOidMeIdTravComp(UINT16 oidMe,
  UINT32 meInst, UINT16 oidTa, TravCmpFunc cmpFunc, void *ctxP,
  void **objTaPP, InstanceInfo *iiTaP)
{
    InstanceInfo iiMe;
    UBOOL8 found = FALSE;

    if (mibWrapper_getObjByOidMeId(oidMe, meInst, NULL, &iiMe) == FALSE)
    {
        omciLog_error("mibWrapper_getObjByOidMeId() failed, oidMeId(%u,%u)",
          oidMe, meInst);
    }
    else
    {
        found = mibWrapper_getTableAttrEntryByTravComp(oidTa, &iiMe,
          cmpFunc, ctxP, objTaPP, iiTaP);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseTableAttrEntry
*  PURPOSE:   Traverse a table attribute object.
*  PARAMETERS:
*      oidTa - object id for the table attribute.
*      iiMeP - pointer to the ME (parent) instance info.
*      cmpFunc - user supplied compare function.
*      actFunc - user supplied action function.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_traverseTableAttrEntry(MdmObjectId oidTa, InstanceInfo *iiMeP,
  TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP)
{
    UBOOL8 found = FALSE;
    InstanceIdStack iidChild = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiMePrivP = (InstanceInfoPriv*)iiMeP;
    OmciGenObject *objP = NULL;
    UBOOL8 continueB = TRUE;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return;
    }

    while ((continueB) && _cmsObj_getNextInSubTreeFlags(oidTa,
      &(iiMePrivP->iidStack), &iidChild, OGF_NO_VALUE_UPDATE,
      (void**)&objP) == CMSRET_SUCCESS)
    {
        found = (cmpFunc != NULL) ? cmpFunc(objP, ctxP) : TRUE;
        if (found == TRUE)
        {
            continueB = actFunc(objP, ctxP);
        }
        _cmsObj_free((void**)&objP);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseTableAttrEntryByOidMeId
*  PURPOSE:   Traverse a table attribute object.
*  PARAMETERS:
*      oidMe - object id for the ME (parent).
*      meInst - OMCI ME id.
*      oidTa - object id for the table attribute.
*      cmpFunc - user supplied compare function.
*      actFunc - user supplied action function.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_traverseTableAttrEntryByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, TravCmpFunc cmpFunc, TravActFunc actFunc, void *ctxP)
{
    InstanceInfo iiMe;

    if (mibWrapper_getObjByOidMeId(oidMe, meInst, NULL, &iiMe) == FALSE)
    {
        omciLog_error("mibWrapper_getObjByOidMeId() failed, oidMeId(%u,%u)",
          oidMe, meInst);
        return;
    }

    mibWrapper_traverseTableAttrEntry(oidTa, &iiMe, cmpFunc, actFunc, ctxP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_clearAllTableAttrEntries
*  PURPOSE:   Clear all entries from a table attribute.
*  PARAMETERS:
*      oidTa - object id for the table attribute.
*      iiMeP - pointer to the ME (parent) instance info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_clearAllTableAttrEntries(MdmObjectId oidTa, InstanceInfo *iiMeP)
{
    InstanceIdStack iid = EMPTY_INSTANCE_ID_STACK;
    InstanceInfoPriv *iiMePrivP = (InstanceInfoPriv*)iiMeP;
    OmciGenObject *objP = NULL;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return;
    }

    while (_cmsObj_getNextInSubTreeFlags(oidTa, &(iiMePrivP->iidStack), &iid,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS)
    {
        _cmsObj_deleteInstance(oidTa, &iid, 0);
        _cmsObj_free((void**)&objP);
        INIT_INSTANCE_ID_STACK(&iid);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_clearAllTableAttrEntriesByOidMeId
*  PURPOSE:   Clear all entries from a table attribute.
*  PARAMETERS:
*      oidMe - object id for the ME (parent).
*      meInst - OMCI ME id.
*      oidTa - object id for the table attribute.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_clearAllTableAttrEntriesByOidMeId(MdmObjectId oidMe,
  UINT32 meInst, MdmObjectId oidTa)
{
    UBOOL8 found = FALSE;
    InstanceInfo iiMe;

    found = mibWrapper_getObjByOidMeId(oidMe, meInst, NULL, &iiMe);
    if (found == TRUE)
    {
        mibWrapper_clearAllTableAttrEntries(oidTa, &iiMe);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
    }
}

/*****************************************************************************
*  FUNCTION:  rowKeyCmpFunc
*  PURPOSE:   Check whether the table entry row key matches with the input
*             data.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 rowKeyCmpFunc(void *objP, void *ctxP)
{
    CommonTableObject *ctEntryP = (CommonTableObject*)objP;
    OmciTableRowkeyInfo *keyInfoP = (OmciTableRowkeyInfo*)ctxP;
    char *hexStrP = (char*)keyInfoP->hexStrKeyP;
    UBOOL8 found = FALSE;

    if ((hexStrP != NULL) && (strlen(hexStrP) != 0) &&
      (ctEntryP->entry != NULL) && (strlen(ctEntryP->entry) != 0) &&
      (keyInfoP->hexStrkeyLen != 0) &&
      (strncmp(hexStrP, &ctEntryP->entry[keyInfoP->offset],
      keyInfoP->hexStrkeyLen) == 0))
    {
        found = TRUE;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setSingleTableEntry
*  PURPOSE:   Set table attribute command handler. An entry can be identified
*             either by the "row key", or by the entry content itself.
*  PARAMETERS:
*      oidTa - table attribute oid.
*      meInst - OMCI ME id.
*      iiMeP - pointer to InstanceInfo.
*      action - add/remove entry.
*      singleHexStrP - pointer to the input hex string.
*      hexStrLen - hex string length.
*      keyOffset - key starting offset in the table entry hex string.
*      keyLen - key length in hex string format.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_setSingleTableEntry(UINT16 oidTa, UINT16 meInst,
  InstanceInfo *iiMeP, OmciEntryAction action, char *singleHexStrP,
  UINT32 hexStrLen, UINT32 keyOffset, UINT16 keyLen)
{
    UBOOL8 found = FALSE;
    OmciTableRowkeyInfo rowKeyInfo = {0};
    CommonTableObject *objTaP = NULL;
    InstanceInfo iiTa;
    CmsRet ret = CMSRET_SUCCESS;

    if (iiMeP == NULL)
    {
        omciLog_error("iiMeP is NULL");
        return;
    }

    if ((singleHexStrP == NULL) || strlen(singleHexStrP) == 0)
    {
        omciLog_notice("Empty hexstr, oidTa=%d, action=%d", oidTa, action);
        return;
    }

    rowKeyInfo.offset = keyOffset;
    rowKeyInfo.hexStrkeyLen = keyLen;
    rowKeyInfo.hexStrKeyP = (UINT8*)singleHexStrP + keyOffset;

    found = mibWrapper_getTableAttrEntryByTravComp(oidTa, iiMeP,
      rowKeyCmpFunc, &rowKeyInfo, (void**)&objTaP, &iiTa);

    omciLog_debug("oid=%d, action=%d, hexStrP=%s, hexStrLen=%u, "
      "keyOffset=%u, keyLen=%u",
      oidTa, action, singleHexStrP, hexStrLen, keyOffset, keyLen);

    if ((found == TRUE) && (action == OMCI_ENTRY_ACTION_ADD))
    {
        /* Modify. */
        omciMem_strrep(objTaP->entry, singleHexStrP);
        (void)mibWrapper_setObj(&iiTa, objTaP);
    }
    else if ((found == TRUE) && (action == OMCI_ENTRY_ACTION_REMOVE))
    {
        /* Delete. */
        ret = mibWrapper_deleteObj(oidTa, &iiTa);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("mibWrapper_deleteObj() failed, ret=%d", ret);
        }
    }
    else if ((found == FALSE) && (action == OMCI_ENTRY_ACTION_ADD))
    {
        /* Add. */
        mibWrapper_copyInstanceInfo(&iiTa, iiMeP);
        ret = addObj(oidTa, 0, &iiTa, (void**)&objTaP);
        if (ret == CMSRET_SUCCESS)
        {
            /* Include the parent meId. */
            objTaP->managedEntityId = meInst;
            omciMem_strrep(objTaP->entry, singleHexStrP);
            (void)mibWrapper_setObj(&iiTa, objTaP);
        }
    }
    else
    {
        omciLog_notice("Object not found, oid=%d, action=%d",
          oidTa, action);
    }

    mibWrapper_checkAndFreeObj(objTaP);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setSingleTableEntryByOidMeId
*  PURPOSE:   Set table attribute command handler. An entry can be identified
*             either by the "row key", or by the entry content itself.
*  PARAMETERS:
*      oidMe - object id for the ME (parent).
*      meInst - OMCI ME id.
*      oidTa - table attribute oid.
*      action - add/remove entry.
*      hexStrP - pointer to the input hex string.
*      hexStrLen - hex string length.
*      keyOffset - key starting offset in the table entry hex string.
*      keyLen - key length in hex string format.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_setSingleTableEntryByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 oidTa, OmciEntryAction action, char *hexStrP, UINT32 hexStrLen,
  UINT32 keyStrOffset, UINT16 keyStrLen)
{
    UBOOL8 found = FALSE;
    InstanceInfo iiMe;

    found = mibWrapper_getObjByOidMeId(oidMe, meInst, NULL, &iiMe);
    if (found == TRUE)
    {
        mibWrapper_setSingleTableEntry(oidTa, meInst, &iiMe, action, hexStrP,
          hexStrLen, keyStrOffset, keyStrLen);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
    }
}

/*****************************************************************************
*  FUNCTION:  singleOidNodeFunc
*  PURPOSE:   Callback function on a single oid node.
*  PARAMETERS:
*      objNodeP - object node.
*      iidStackP - instance stack.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void singleOidNodeFunc(_MdmObjectNode *objNodeP,
  InstanceIdStack *iidStackP __attribute__((unused)), void *ctxP)
{
    TravOidsCtx *x = (TravOidsCtx*)ctxP;
    TravOidActFunc funcP = (TravOidActFunc)(x->funcP);

    if (funcP != NULL)
    {
        (funcP)(objNodeP->oid, x->ctxP);
    }
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_traverseOids
*  PURPOSE:   Traverse all oids and invoke callback function.
*  PARAMETERS:
*      actFunc - user supplied action function.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_traverseOids(TravOidActFunc actFunc, void *ctxP)
{
    TravOidsCtx x = {0};

    x.funcP = actFunc;
    x.ctxP = ctxP;

    mdmlite_traverseOidNodes(singleOidNodeFunc, &x);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_debugGetReadAccessCounter
*  PURPOSE:   Debug function to get MIB read access counter. This can be used
*             to check whether the user application invokes MIB wrapper get
*             APIs unnecessarily, which may have performance impacts.
*  PARAMETERS:
*      None.
*  RETURNS:
*      MIB read access counter.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 mibWrapper_debugGetReadAccessCounter(void)
{
    return _cmsObj_getReadAccessCounter();
}

