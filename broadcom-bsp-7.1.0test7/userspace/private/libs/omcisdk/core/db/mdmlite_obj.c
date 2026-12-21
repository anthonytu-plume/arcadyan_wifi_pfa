/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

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
*      "MDM-lite" database object functions.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include "mdmlite_api.h"
#include "mdmlite_glue.h"
#include "mdmlite_local.h"
#include "omci_cbk_util.h"
#include "omciutl_cmn.h"


/* ---- Private Constants and Types --------------------------------------- */


/*
 * To handle the case when the Update handler function for this object
 * calls an rut function, and then the rut function calls cmsObj_get on
 * the same object again, it needs to see the new object with the new values
 * to be set instead of the curr object inside the DB. OMCI needs at most
 * two pending entries - ME, and table entry in the ME.
 */

#define SET_PENDING_MAX 2

typedef struct
{
    UBOOL8 pending;
    MdmObjectId oid;
    InstanceIdStack iidStack;
    void *newMdmObj;
} ObjSetPending;

static ObjSetPending SetPendingData[SET_PENDING_MAX] =
{
    {FALSE, 0, {0, {0, 0, 0, 0, 0, 0}}, NULL},
    {FALSE, 0, {0, {0, 0, 0, 0, 0, 0}}, NULL}
};

static UINT32 ObjReadAccessCounter = 0;


/* ---- Macro API definitions --------------------------------------------- */

#define setPending(o, i, n) \
{ \
    int idx; \
    UBOOL8 setB = FALSE; \
  \
    for (idx= 0; idx < SET_PENDING_MAX; idx++) \
    { \
        if (SetPendingData[idx].pending == FALSE) \
        { \
            SetPendingData[idx].pending = TRUE; \
            SetPendingData[idx].oid = o; \
            SetPendingData[idx].iidStack = *i; \
            SetPendingData[idx].newMdmObj = n; \
            setB = TRUE; \
            break; \
        } \
    } \
    if (setB == FALSE) \
    { \
        mdmlite_error("No free slot (%d, %s)", \
          oid, mdmlite_dumpIidStack(i)); \
    } \
}

#define clrPending(o, i, n) \
{ \
    int idx; \
    UBOOL8 clearB = FALSE; \
  \
    for (idx= 0; idx < SET_PENDING_MAX; idx++) \
    { \
        if ((SetPendingData[idx].pending == TRUE) && \
          !mdmlite_compareIidStacks(&SetPendingData[idx].iidStack, i) && \
          (SetPendingData[idx].oid == o)) \
        { \
            SetPendingData[idx].pending = FALSE; \
            SetPendingData[idx].oid = o; \
            SetPendingData[idx].iidStack = *i; \
            SetPendingData[idx].newMdmObj = NULL; \
            clearB = TRUE; \
            break; \
        } \
    } \
    if (clearB == FALSE) \
    { \
        mdmlite_error("Pending slot not found (%d, %s)", \
          oid, mdmlite_dumpIidStack(i)); \
    } \
}

#define checkPending(o, i) \
{ \
    int idx; \
  \
    for (idx= 0; idx < SET_PENDING_MAX; idx++) \
    { \
        if ((SetPendingData[idx].oid == o) && \
          !mdmlite_compareIidStacks(&SetPendingData[idx].iidStack, i) && \
          (SetPendingData[idx].pending == TRUE)) \
        { \
            mdmlite_error("Get while Setting on the same object (%d, %s)", \
              oid, mdmlite_dumpIidStack(i)); \
        } \
    } \
}


/* ---- Private Function Prototypes --------------------------------------- */

/* CMS object operation. */
CmsRet mdmlite_addObjectCallBack(_MdmObjectNode *objNode, InstanceIdStack
  *iidStack, void *mdmObj, void *context);
CmsRet mdmlite_addObjectNoCallBack(_MdmObjectNode *objNode,
  InstanceIdStack *iidStack, void *mdmObj, void *context);
CmsRet mdmlite_delObjectCallBack(_MdmObjectNode *objNode, InstanceIdStack
  *iidStack, void *mdmObj, void *context);
CmsRet mdmlite_setObjectInternal(const void *newMdmObj, const void *currMdmObj,
  const InstanceIdStack *iidStack, UBOOL8 updateCB);
CmsRet _cmsObj_setNthParam(void *mdmObj, const UINT32 paramNbr,
  const void *paramVal);
CmsRet mdmlite_procNewObject(const void *newMdmObj, const InstanceIdStack
  *iidStack, UINT32 actionBits);
UBOOL8 findInSetPending(MdmObjectId oid, const InstanceIdStack *iidStack,
  void **mdmObj);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mdmlite_getNextObject
*  PURPOSE:   Get next MdmObject.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mdmlite_getNextObject(MdmObjectId oid, InstanceIdStack *iidStack,
  void **mdmObj)
{
    InstanceIdStack parentIidStack = EMPTY_INSTANCE_ID_STACK;

    return (_mdm_getNextObjectInSubTree(oid, &parentIidStack, iidStack, mdmObj));
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_free
*  PURPOSE:   Free a MdmObject returned by cmsObj_get and cmsObj_getnext.
*  PARAMETERS:
*      mdmObj - mdm object pointer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void _cmsObj_free(void **mdmObj)
{
    mdmlite_freeObject(mdmObj);
}

/*****************************************************************************
*  FUNCTION:  findInSetPending()
*  PURPOSE:   Get the new object with new values in SET pending.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 findInSetPending(MdmObjectId oid, const InstanceIdStack *iidStack,
  void **mdmObj)
{
    UBOOL8 found = FALSE;
    int idx;

    for (idx = 0; idx < SET_PENDING_MAX; idx++)
    {
        if ((SetPendingData[idx].oid == oid) &&
          (SetPendingData[idx].pending == TRUE) &&
          (!mdmlite_compareIidStacks(&(SetPendingData[idx].iidStack), iidStack)))
        {
            *mdmObj = mdmlite_dupObject(SetPendingData[idx].newMdmObj);
            found = TRUE;
            break;
        }
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_get()
*  PURPOSE:   Get a MdmObject.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      getFlags - Additional flags for the get.
*      mdmObj - mdm object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The caller must free this object by calling cmsObj_free().
*****************************************************************************/
CmsRet _cmsObj_get(MdmObjectId oid, const InstanceIdStack *iidStack,
  UINT32 getFlags __attribute__((unused)), void **mdmObj)
{
    CmsRet ret;
    void *internalMdmObj = NULL;

    omcimib_lckcheck(__FUNCTION__);

    ObjReadAccessCounter++;

    if (findInSetPending(oid, iidStack, mdmObj))
    {
        if ((*mdmObj) != NULL)
        {
            mdmlite_debug("returning oid %d (%p) %s from pending",
              oid, *mdmObj, mdmlite_dumpIidStack(iidStack));
            return CMSRET_SUCCESS;
        }
    }

    if (oid > OMCI_MAX_OID)
    {
       mdmlite_error("Invalid oid %d (max: %d)", oid, OMCI_MAX_OID);
       ret = CMSRET_INTERNAL_ERROR;
    }
    else
    {
        ret = mdmlite_getObject(oid, iidStack, &internalMdmObj);
        checkPending(oid, iidStack);
    }

    if ((ret == CMSRET_SUCCESS) && ((getFlags & OGF_NO_VALUE_UPDATE) == 0))
    {
        OmciCrudReadFunc crudHandler =
          (OmciCrudReadFunc)omciUtl_getCrudHandler(oid, OMCI_ACTION_GET);

        if (crudHandler != NULL)
        {
            /* Use object-specific CRUD handler. */
            mdmlite_debug("Using CRUD READ handler for oid %d (%s)",
              oid, omciUtl_getObjName(oid));
            ret = crudHandler(internalMdmObj);
        }
        else
        {
            /* No specific CRUD handler, use default. */
            mdmlite_debug("Using default handler for oid %d (%s)",
              oid, omciUtl_getObjName(oid));
            ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;
        }

        if (ret == CMSRET_SUCCESS_OBJECT_UNCHANGED)
        {
           /*
            * Get handler function did not change the data, so we don't
            * need to push the mdmObj back into the MDM.  Just return our
            * current copy of mdmObj and change the return value to a
            * regular CMSRET_SUCCESS so the caller will not get confused.
            */
            ret = CMSRET_SUCCESS;
        }
        else if (ret == CMSRET_SUCCESS)
        {
            /*
             * Get handler function has changed the data.  Push the updated
             * mdmObj into the MDM.
             */
            ret = mdmlite_setObject(&internalMdmObj, iidStack, TRUE);
            if (ret != CMSRET_SUCCESS)
            {
                mdmlite_freeObject(&internalMdmObj);
            }
            else
            {
                /* mdm_setObject stole our mdmObj from us, need to get it again. */
                ret = mdmlite_getObject(oid, iidStack, &internalMdmObj);
                checkPending(oid, iidStack);
            }
        }
        else
        {
            /* error in the Get handler function. */
            mdmlite_freeObject(&internalMdmObj);
        }
    }

    if ((CMSRET_SUCCESS == ret) && (internalMdmObj != NULL))
    {
        /* return the internal object directly to the internal caller */
        *mdmObj = internalMdmObj;
    }
    else
    {
        *mdmObj = NULL;
        mdmlite_error("Could not find OID %d", oid);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_getNext
*  PURPOSE:   Get next instance of the MdmObject.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_getNext(MdmObjectId oid, InstanceIdStack *iidStack,
  void **mdmObj)
{
   InstanceIdStack parentIidStack = EMPTY_INSTANCE_ID_STACK;
   return (_cmsObj_getNextInSubTreeFlags(oid, &parentIidStack, iidStack, 0,
     mdmObj));
}

/** Same as cmsObj_getNext() but this one accepts a flags argument. */
CmsRet _cmsObj_getNextFlags(MdmObjectId oid, InstanceIdStack *iidStack,
  UINT32 getFlags, void **mdmObj)
{
   InstanceIdStack parentIidStack = EMPTY_INSTANCE_ID_STACK;

   return (_cmsObj_getNextInSubTreeFlags(oid, &parentIidStack, iidStack,
     getFlags, mdmObj));
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_getNextInSubTree
*  PURPOSE:   Get next instance of the MdmObject under the specified parent
*             instance.
*  PARAMETERS:
*      oid - object id.
*      parentIidStack - parent instance stack (instance information).
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The obtained instance is duped inside mdm_getNextObjectInSubTree().
*****************************************************************************/
CmsRet _cmsObj_getNextInSubTree(MdmObjectId oid, const InstanceIdStack
  *parentIidStack, InstanceIdStack *iidStack, void **mdmObj)
{
    return (_cmsObj_getNextInSubTreeFlags(oid, parentIidStack, iidStack, 0,
      mdmObj));
}

/* Same as cmsObj_getNextInSubTree() but this one accepts a flags argument. */
CmsRet _cmsObj_getNextInSubTreeFlags(MdmObjectId oid, const InstanceIdStack
  *parentIidStack, InstanceIdStack *iidStack, UINT32 getFlags
  __attribute__((unused)), void **mdmObj)
{
   UBOOL8 keepLooking = TRUE;
   CmsRet ret = CMSRET_SUCCESS;
   void *internalMdmObj = NULL;
   void *pendingObj = NULL;

   if (oid > OMCI_MAX_OID)
   {
       mdmlite_error("Invalid oid %d (max: %d)", oid, OMCI_MAX_OID);
       *mdmObj = NULL;
       return CMSRET_INTERNAL_ERROR;
   }

   omcimib_lckcheck(__FUNCTION__);

   ObjReadAccessCounter++;

   while (keepLooking)
   {
      ret = _mdm_getNextObjectInSubTree(oid, parentIidStack, iidStack, &internalMdmObj);
      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
      else
      {
         keepLooking = FALSE;
      }
   }

   if (findInSetPending(oid, iidStack, &pendingObj))
   {
      if (pendingObj != NULL)
      {
         mdmlite_freeObject(&internalMdmObj);
         *mdmObj = pendingObj;
         mdmlite_debug("returning oid %d (%p) %s from pending",
           oid, *mdmObj, mdmlite_dumpIidStack(iidStack));
         return CMSRET_SUCCESS;
      }
   }

   if ((getFlags & OGF_NO_VALUE_UPDATE) == 0)
   {
       OmciCrudReadFunc crudHandler =
         (OmciCrudReadFunc)omciUtl_getCrudHandler(oid, OMCI_ACTION_GET);

       if (crudHandler != NULL)
       {
           /* Use object-specific CRUD handler. */
           mdmlite_debug("Using CRUD READ handler for oid %d (%s)",
             oid, omciUtl_getObjName(oid));
           ret = crudHandler(internalMdmObj);
       }
       else
       {
           /* No specific CRUD handler, use default. */
           mdmlite_debug("Using default handler for oid %d (%s)",
             oid, omciUtl_getObjName(oid));
           ret = CMSRET_SUCCESS_OBJECT_UNCHANGED;
       }
   }

   if (ret == CMSRET_SUCCESS_OBJECT_UNCHANGED)
   {
       ret = CMSRET_SUCCESS;
   }
   else if (ret == CMSRET_SUCCESS)
   {
       ret = mdmlite_setObject(&internalMdmObj, iidStack, TRUE);
       if (ret != CMSRET_SUCCESS)
       {
           mdmlite_freeObject(&internalMdmObj);
       }
       else
       {
           ret = mdmlite_getObject(oid, iidStack, &internalMdmObj);
           checkPending(oid, iidStack);
       }
   }
   else
   {
       mdmlite_freeObject(&internalMdmObj);
   }

   if (CMSRET_SUCCESS == ret)
   {
       /* return the internal object directly to the internal caller */
       *mdmObj = internalMdmObj;
   }
   else if (ret == CMSRET_NO_MORE_INSTANCES)
   {
       *mdmObj = NULL;
   }
   else
   {
       *mdmObj = NULL;
       mdmlite_error("Could not find OID %d, ret=%d", oid, ret);
   }

   return ret;
}

/*****************************************************************************
*  FUNCTION:  _callSetHandlerFunc
*  PURPOSE:   Invoke the Update handler.
*  PARAMETERS:
*      objNode - object node pointer.
*      iidStack - instance stack (instance information).
*      newMdmObj - updated object.
*      currMdmObj - current object.
*      errorParam - error parameter.
*      errorCode - error code.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _callSetHandlerFunc(_MdmObjectNode *objNode, const InstanceIdStack
  *iidStack __attribute__((unused)), void *newMdmObj, const void *currMdmObj)
{
    MdmObjectId oid = objNode->oid;
    UBOOL8 isCreateOperation = (currMdmObj == NULL) ? TRUE : FALSE;
    OmciObjectAction operation = isCreateOperation ?
        OMCI_ACTION_CREATE : OMCI_ACTION_EDIT;
    void *crudHandler = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (oid > OMCI_MAX_OID)
    {
        mdmlite_error("Invalid oid %d (max: %d)", oid, OMCI_MAX_OID);
        return CMSRET_INTERNAL_ERROR;
    }

    crudHandler = omciUtl_getCrudHandler(oid, operation);
    if (crudHandler != NULL)
    {
        /* Use object-specific CRUD handler. */
        mdmlite_debug("Using CRUD %s handler for oid %d (%s)",
          isCreateOperation ? "CREATE" : "UPDATE",
          oid, omciUtl_getObjName(oid));

        if (isCreateOperation)
        {
            OmciCrudCreateFunc createFunc = (OmciCrudCreateFunc)crudHandler;
            ret = createFunc(newMdmObj);
        }
        else
        {
            OmciCrudUpdateFunc updateFunc = (OmciCrudUpdateFunc)crudHandler;
            ret = updateFunc(newMdmObj, (void*)currMdmObj);
        }
    }
    else
    {
        /* No specific CRUD handler, use default. */
        mdmlite_debug("No CRUD handler for oid %d (%s), use default",
          oid, omciUtl_getObjName(oid));
        ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_setNoRclCallback
*  PURPOSE:   Set an object without Update callback.
*  PARAMETERS:
*      mdmObj - mdm object pointer.
*      iidStack - instance stack (instance information).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_setNoRclCallback(const void *mdmObj, const InstanceIdStack *iidStack)
{
    MdmObjectId oid;
    CmsRet ret = CMSRET_SUCCESS;
    void *currMdmObj = NULL;

    if ((mdmObj == NULL) || (iidStack == NULL))
    {
       return CMSRET_INVALID_ARGUMENTS;
    }

    oid = *((MdmObjectId*)mdmObj);

    ret = mdmlite_getObject(oid, iidStack, &currMdmObj);
    if (ret == CMSRET_SUCCESS)
    {
        ret = mdmlite_setObjectInternal(mdmObj, currMdmObj, iidStack, FALSE);
        mdmlite_freeObject((void**)&currMdmObj);
    }
    else
    {
       mdmlite_error("Could not find OID %d", oid);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_set
*  PURPOSE:   Set the object.
*  PARAMETERS:
*      mdmObj - mdm object pointer.
*      iidStack - instance stack (instance information).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_set(const void *mdmObj, const InstanceIdStack *iidStack)
{
    MdmObjectId oid;
    CmsRet ret = CMSRET_SUCCESS;
    void *currMdmObj = NULL;

    if ((mdmObj == NULL) || (iidStack == NULL))
    {
       return CMSRET_INVALID_ARGUMENTS;
    }

    omcimib_lckcheck(__FUNCTION__);

    oid = *((MdmObjectId*)mdmObj);

    ret = mdmlite_getObject(oid, iidStack, &currMdmObj);
    if (ret == CMSRET_SUCCESS)
    {
        ret = mdmlite_setObjectInternal(mdmObj, currMdmObj, iidStack, TRUE);
        mdmlite_freeObject((void**)&currMdmObj);
    }
    else
    {
       mdmlite_error("Could not find OID %d. ret=%d", oid, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_addInstance
*  PURPOSE:   Create an instance of an object.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      setFlags - set flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_addInstance(MdmObjectId oid, InstanceIdStack *iidStack,
  UINT32 setFlags)
{
    _MdmPathDescriptor pathDesc;
    _MdmObjectNode *objNode;
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet ret2 = CMSRET_SUCCESS;
    UINT32 objectsAdded = 0;

    omcimib_lckcheck(__FUNCTION__);

    _INIT_PATH_DESCRIPTOR(&pathDesc);
    pathDesc.oid = oid;
    pathDesc.iidStack = *iidStack;

    if ((objNode = mdmlite_getObjectNode(oid)) == NULL)
    {
        mdmlite_error("Invalid oid=%d", oid);
        return CMSRET_INVALID_PARAM_NAME;
    }

    if ((setFlags & OGF_NO_VALUE_UPDATE) == 0)
    {
        ret = mdmlite_addObjectInstance(NULL, &pathDesc, mdmlite_addObjectCallBack,
          &objectsAdded);
    }
    else
    {
        ret = mdmlite_addObjectInstance(NULL, &pathDesc, mdmlite_addObjectNoCallBack,
          &objectsAdded);
    }
    if (ret != CMSRET_SUCCESS)
    {
       if (objectsAdded > 0)
       {
           mdmlite_error("%d objects already added when addObject failed, undo", objectsAdded);
           ret2 = mdmlite_deleteObjectInstance(&pathDesc, mdmlite_delObjectCallBack, NULL);
           if (ret2 != CMSRET_SUCCESS)
           {
              mdmlite_error("undo failed, reboot required.");
              ret = CMSRET_FAIL_REBOOT_REQUIRED;
           }
        }
    }

    if (IS_CMSRET_A_SUCCESS_VARIANT(ret))
    {
       *iidStack = pathDesc.iidStack;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_addInstanceEx
*  PURPOSE:   Create an instance of an object.
*  PARAMETERS:
*      oid - object id.
*      mdmObj - pointer to the object to be inserted.
*      setFlags - set flags.
*      iidStack - resulting instance stack (instance information).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_addInstanceEx(MdmObjectId oid, void *mdmObj, UINT32 setFlags,
  InstanceIdStack *iidStack)
{
    _MdmPathDescriptor pathDesc;
    _MdmObjectNode *objNode;
    void *dupedObj;
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet ret2 = CMSRET_SUCCESS;
    UINT32 objectsAdded = 0;

    omcimib_lckcheck(__FUNCTION__);

    _INIT_PATH_DESCRIPTOR(&pathDesc);
    pathDesc.oid = oid;
    pathDesc.iidStack = *iidStack;

    if ((objNode = mdmlite_getObjectNode(oid)) == NULL)
    {
        mdmlite_error("Invalid oid=%d", oid);
        return CMSRET_INVALID_PARAM_NAME;
    }

    if ((dupedObj = mdmlite_dupObject(mdmObj)) == NULL)
    {
        mdmlite_error("mdmlite_dupObject() failed, oid=%d", oid);
        return CMSRET_RESOURCE_EXCEEDED;
    }

    if ((setFlags & OGF_NO_VALUE_UPDATE) == 0)
    {
        ret = mdmlite_addObjectInstance(dupedObj, &pathDesc,
          mdmlite_addObjectCallBack, &objectsAdded);
    }
    else
    {
        ret = mdmlite_addObjectInstance(dupedObj, &pathDesc,
          mdmlite_addObjectNoCallBack, &objectsAdded);
    }

    if (ret != CMSRET_SUCCESS)
    {
        if (objectsAdded > 0)
        {
            mdmlite_error("%d objects already added when addObject failed, undo",
              objectsAdded);
            ret2 = mdmlite_deleteObjectInstance(&pathDesc,
              mdmlite_delObjectCallBack, NULL);
            if (ret2 != CMSRET_SUCCESS)
            {
                mdmlite_error("undo failed, reboot required.");
                ret = CMSRET_FAIL_REBOOT_REQUIRED;
            }
        }
    }

    if (IS_CMSRET_A_SUCCESS_VARIANT(ret))
    {
        *iidStack = pathDesc.iidStack;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_setNthParam
*  PURPOSE:   Set attribute based on offset.
*  PARAMETERS:
*      mdmObj - mdm object pointer.
*      paramNbr - attribute offset.
*      paramVal - parameter value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_setNthParam(void *mdmObj, const UINT32 paramNbr, const void
  *paramVal)
{
    MdmObjectId oid;
    _MdmObjectNode *objNode;
    _MdmParamNode *paramNode;
    CmsRet ret = CMSRET_SUCCESS;

    if ((mdmObj == NULL) || (paramVal == NULL))
    {
        return CMSRET_INVALID_ARGUMENTS;
    }

    omcimib_lckcheck(__FUNCTION__);

    oid = *((MdmObjectId*)mdmObj);
    objNode = mdmlite_getObjectNode(oid);
    if (objNode == NULL)
    {
        mdmlite_error("Invalid oid=%d", oid);
        ret = CMSRET_INVALID_ARGUMENTS;
    }
    else if (paramNbr >= objNode->numParamNodes)
    {
        mdmlite_error("Invalid parameter number (%d >= %d)",
          paramNbr, objNode->numParamNodes);
        ret = CMSRET_INVALID_ARGUMENTS;
    }

    if (ret != CMSRET_SUCCESS)
    {
        mdmlite_error("Invalid parameter, oid=%d", oid);
        return ret;
    }

    paramNode = &(objNode->params[paramNbr]);

    return mdmlite_setParamNode(mdmObj, paramNode, paramVal);
}

/*****************************************************************************
*  FUNCTION:  _cmsObj_deleteInstance
*  PURPOSE:   Delete an instance of an object.
*  PARAMETERS:
*      oid - object id.
*      iidStack - instance stack (instance information).
*      flags - delete flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet _cmsObj_deleteInstance(MdmObjectId oid, const InstanceIdStack *iidStack,
  UINT32 flags)
{
   _MdmPathDescriptor pathDesc;
   CmsRet ret = CMSRET_SUCCESS;
   UINT32 deleteError = 0;

   omcimib_lckcheck(__FUNCTION__);

   _INIT_PATH_DESCRIPTOR(&pathDesc);
   pathDesc.oid = oid;
   pathDesc.iidStack = *iidStack;

   if ((flags & OGF_NO_VALUE_UPDATE) == 0)
   {
       ret = mdmlite_deleteObjectInstance(&pathDesc, mdmlite_delObjectCallBack,
         &deleteError);
   }
   else
   {
       ret = mdmlite_deleteObjectInstance(&pathDesc, NULL, &deleteError);
   }

   if ((ret != CMSRET_SUCCESS) && (ret != CMSRET_SUCCESS_REBOOT_REQUIRED))
   {
      if (deleteError > 0)
      {
          mdmlite_error("%d delete handler error detected, reboot required", deleteError);
          ret = CMSRET_SUCCESS_REBOOT_REQUIRED;
      }
   }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_addObjectCallBack
*  PURPOSE:   Callback function when adding an object.
*  PARAMETERS:
*      objNode - object node.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*      context - context of the callback.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mdmlite_addObjectCallBack(_MdmObjectNode *objNode __attribute__((unused)),
  InstanceIdStack *iidStack, void *mdmObj, void *context)
{
   UINT32 *objectsAdded = (UINT32 *) context;
   CmsRet ret;

   mdmlite_debug("got callback on %s", mdmlite_oidToGenericPath(objNode->oid));

   ret = mdmlite_setObjectInternal(mdmObj, NULL, iidStack, TRUE);
   if (objectsAdded != NULL) (*objectsAdded)++;

   return ret;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_addObjectNoCallBack
*  PURPOSE:   Callback function when adding an object.
*  PARAMETERS:
*      objNode - object node.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*      context - context of the callback.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mdmlite_addObjectNoCallBack(_MdmObjectNode *objNode __attribute__((unused)),
  InstanceIdStack *iidStack, void *mdmObj, void *context)
{
   UINT32 *objectsAdded = (UINT32 *) context;
   CmsRet ret;

   mdmlite_debug("got callback on %s", mdmlite_oidToGenericPath(objNode->oid));

   ret = mdmlite_setObjectInternal(mdmObj, NULL, iidStack, FALSE);
   if (objectsAdded != NULL) (*objectsAdded)++;

   return ret;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_delObjectCallBack
*  PURPOSE:   Callback function when deleting an object.
*  PARAMETERS:
*      objNode - object node.
*      iidStack - instance stack (instance information).
*      mdmObj - mdm object pointer.
*      context - context of the callback.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mdmlite_delObjectCallBack(_MdmObjectNode *objNode, InstanceIdStack
  *iidStack __attribute__((unused)), void *mdmObj, void *context)
{
    MdmObjectId oid = objNode->oid;
    OmciCrudDeleteFunc crudHandler;
    UINT32 *deleteError = (UINT32 *) context;
    CmsRet ret = CMSRET_SUCCESS;

    if (oid > OMCI_MAX_OID)
    {
        mdmlite_error("Invalid oid %d (max: %d)", oid, OMCI_MAX_OID);
        return CMSRET_INTERNAL_ERROR;
    }

    crudHandler = (OmciCrudDeleteFunc)omciUtl_getCrudHandler(
      oid, OMCI_ACTION_DELETE);
    if (crudHandler != NULL)
    {
        /* Use object-specific CRUD handler. */
        mdmlite_debug("Using CRUD DELETE handler for oid %d (%s)",
          oid, omciUtl_getObjName(oid));
        ret = crudHandler(mdmObj);
    }
    else
    {
        /* No specific CRUD handler, use default. */
        mdmlite_debug("Using default handler for oid %d (%s), use default",
          oid, omciUtl_getObjName(oid));
        ret = CMSRET_SUCCESS;
    }

    if (!IS_CMSRET_A_SUCCESS_VARIANT(ret))
    {
       if (deleteError != NULL) (*deleteError)++;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_setObjectInternal
*  PURPOSE:   Internal operations when setting an object.
*  PARAMETERS:
*      newMdmObj - updated object.
*      currMdmObj - current object.
*      iidStack - instance stack (instance information).
*      updateCB - whether the Update callback should be invoked.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mdmlite_setObjectInternal(const void *newMdmObj, const void *currMdmObj,
  const InstanceIdStack *iidStack, UBOOL8 updateCB)
{
   MdmObjectId oid;
   _MdmObjectNode *objNode;
   void *dupedNewMdmObj;
   CmsRet ret = CMSRET_SUCCESS;

   if ((newMdmObj == NULL) || (iidStack == NULL))
   {
       mdmlite_error("bad input args");
       return CMSRET_INVALID_ARGUMENTS;
   }

   oid = *((MdmObjectId*)newMdmObj);
   if ((objNode = mdmlite_getObjectNode(oid)) == NULL)
   {
       mdmlite_error("Invalid oid=%d", oid);
       return CMSRET_INVALID_ARGUMENTS;
   }

   if ((ret = mdmlite_procNewObject(newMdmObj, iidStack, ACTION_VALIDATE))
     != CMSRET_SUCCESS)
   {
       mdmlite_error("mdmlite_procNewObject() failed, oid=%d", oid);
       return ret;
   }

   mdmlite_debug("starting new internal set of %s iidStack=%s",
     objNode->name, mdmlite_dumpIidStack(iidStack));

   if ((dupedNewMdmObj = mdmlite_dupObject(newMdmObj)) == NULL)
   {
       mdmlite_error("mdmlite_dupObject() failed, oid=%d", oid);
       return CMSRET_RESOURCE_EXCEEDED;
   }

   if (updateCB == TRUE)
   {
       setPending(oid, iidStack, dupedNewMdmObj);
       ret = _callSetHandlerFunc(objNode, iidStack, dupedNewMdmObj, currMdmObj);
       clrPending(oid, iidStack, dupedNewMdmObj);
   }

   if (IS_CMSRET_A_SUCCESS_VARIANT(ret))
   {
       CmsRet r2;
       r2 = mdmlite_setObject(&dupedNewMdmObj, iidStack, TRUE);
       if (r2 != CMSRET_SUCCESS)
       {
           ret = r2;
           mdmlite_freeObject(&dupedNewMdmObj);
       }
   }
   else
   {
       mdmlite_freeObject(&dupedNewMdmObj);
   }

   mdmlite_debug("finished internal set of %s iidStack=%s, ret=%d",
     objNode->name, mdmlite_dumpIidStack(iidStack), ret);

   return ret;
}

UINT32 _cmsObj_getReadAccessCounter(void)
{
    return ObjReadAccessCounter;
}
