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
*      Implementation of data-model neutral utility functions accessing
*      the GPON data model objects (MDM-based) local to the GPON component.
*      The GPON data model may include the following
*      - RDK GPON data model.
*      - BBF TR-181 XPON data model.
*      - Other BCM specific GPON/OMCI status and statistics exposed
*        to other software components.
*
*      In general, the Local GPON DB does not include OMCI ME instances
*      defined in G.988.

*      Functions in this file are expected to be data-centric. Do not
*      include the code related to ioctl, messaging, and RUT handlers, etc.
*
*****************************************************************************/

#if defined(OMCISAL_GPONDM_1)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>

#include "omcicfg_defs.h"
#include "owsvc_api.h"
#include "owrut_proc.h"
#include "owrut_cmsdefs.h"
#include "owrut_ldb.h"

/* CMS/BDK-specific header files. */
#include "cms_core.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  ldb_isCommonGponObjectCreated
*  PURPOSE:   Check whether a GPON DB object has been created.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      iidStackP - pointer to the iidStack if the object exists (out).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 ldb_isCommonGponObjectCreated(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, InstanceIdStack *iidStackP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    while ((!found) && (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;
        cmsObj_free((void**)&objP);
        if ((found == TRUE) && (iidStackP != NULL))
        {
            memcpy(iidStackP, &iidStack, sizeof(InstanceIdStack));
        }

        break;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  ldb_addCommonGponObjectEx
*  PURPOSE:   Add an object instance to the GPON DB, with iidStackP as input.
*  PARAMETERS:
*      oid - GPON DB object id.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*      iidStackP - pointer to the iidStack (in/out).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_addCommonGponObjectEx(UINT32 oid, UpdateGponObjFunc updateObjFunc,
  void *updateDataP, InstanceIdStack *iidStackP)
{
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /* Add new instance. */
    if ((ret = cmsObj_addInstance(oid, iidStackP)) != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_addInstance() failed, oid=%u, ret=%d",
          oid, ret);
        return ret;
    }

    if (updateObjFunc != NULL)
    {
        if ((ret = cmsObj_get(oid, iidStackP, OGF_NO_VALUE_UPDATE,
          (void**)&objP)) != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_get() failed, oid=%u, ret=%d",
              oid, ret);
            cmsObj_deleteInstance(oid, iidStackP);
            return ret;
        }

        updateObjFunc(objP, updateDataP);

        /*
         * Set new instance. omcid instantiates the GPON DB objects, however
         * it never needs to invoke callback functions.
         */
        if ((ret = cmsObj_setFlags(objP, iidStackP, OSF_NO_RCL_CALLBACK))
          != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_setFlags() failed, oid=%u, ret=%d",
              oid, ret);
            cmsObj_deleteInstance(oid, iidStackP);
        }

        cmsObj_free((void**)&objP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_addCmpCommonGponObjectEx
*  PURPOSE:   First check whether an object exists, if not, add the object
*             instance to the GPON DB, with iidStackP as input.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*      iidStackP - pointer to the iidStack (in/out).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_addCmpCommonGponObjectEx(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, UpdateGponObjFunc updateObjFunc, void *updateDataP,
  InstanceIdStack *iidStackP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack localIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Do nothing if instance is already created. */
    while ((!found) && (cmsObj_getNextFlags(oid, &localIidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;
        cmsObj_free((void**)&objP);

        if (found == TRUE)
        {
            omciLog_debug("Object already exists, oid=%u", oid);
            return CMSRET_OBJECT_ALREADY_EXISTS;
        }
    }

    /* Add new instance. */
    if ((ret = cmsObj_addInstance(oid, iidStackP)) != CMSRET_SUCCESS)
    {
        omciLog_error("cmsObj_addInstance() failed, oid=%u, ret=%d",
          oid, ret);
        return ret;
    }

    if (updateObjFunc != NULL)
    {
        if ((ret = cmsObj_get(oid, iidStackP, OGF_NO_VALUE_UPDATE,
          (void**)&objP)) != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_get() failed, oid=%u, ret=%d",
              oid, ret);
            cmsObj_deleteInstance(oid, iidStackP);
            return ret;
        }

        updateObjFunc(objP, updateDataP);

        /*
         * Set new instance. omcid instantiates the GPON DB objects, however
         * it never needs to invoke callback functions.
         */
        if ((ret = cmsObj_setFlags(objP, iidStackP, OSF_NO_RCL_CALLBACK))
          != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_setFlags() failed, oid=%u, ret=%d",
              oid, ret);
            cmsObj_deleteInstance(oid, iidStackP);
        }

        cmsObj_free((void**)&objP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_addCommonGponObject
*  PURPOSE:   First check whether an object exists, if not, add the object
*             instance to the GPON DB.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_addCommonGponObject(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, UpdateGponObjFunc updateObjFunc, void *updateDataP)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    return ldb_addCmpCommonGponObjectEx(oid, cmpObjFunc, cmpDataP,
      updateObjFunc, updateDataP, &iidStack);
}

/*****************************************************************************
*  FUNCTION:  ldb_delCommonGponObject
*  PURPOSE:   Delete an object instance from the GPON DB.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_delCommonGponObject(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    /* Search instance that has matched key. */
    while ((!found) && (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;
        if (found == TRUE)
        {
            ret = cmsObj_deleteInstance(oid, &iidStack);
        }

        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }
    }

    if (found != TRUE)
    {
        omciLog_error("Could not find matching instance for oid=%u", oid);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_delAllCommonGponObjects
*  PURPOSE:   Delete all instances of a GPON DB object with the given OID.
*  PARAMETERS:
*      oid - GPON DB object id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The traversal is restarted after each deletion because the instance
*      tree is modified in place, making continued iteration unsafe. Each
*      restart lands on the first remaining instance, so the overall cost
*      is O(N) rather than the O(N^2) incurred by calling
*      ldb_delCommonGponObject() in a loop.
*****************************************************************************/
CmsRet ldb_delAllCommonGponObjects(UINT32 oid)
{
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS)
    {
        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }

        ret = cmsObj_deleteInstance(oid, &iidStack);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_deleteInstance() failed, oid=%u, ret=%d",
              oid, ret);
            break;
        }

        INIT_INSTANCE_ID_STACK(&iidStack);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateCommonGponObject
*  PURPOSE:   Update an object instance in the GPON DB.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateCommonGponObject(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, UpdateGponObjFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while ((!found) && (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;

        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updateObjFunc(objP, updateDataP);

            /*
             * omcid instantiates the GPON DB objects, however it never
             * needs to invoke callback functions.
             */
            if ((ret = cmsObj_setFlags(objP, &iidStack, OSF_NO_RCL_CALLBACK))
              != CMSRET_SUCCESS)
            {
                omciLog_error("cmsObj_setFlags() failed, ret=%d", ret);
            }
        }

        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_delCommonGponObjectEx
*  PURPOSE:   Delete an object instance from the GPON DB, with iidStackP as
*             input.
*  PARAMETERS:
*      oid - GPON DB object id.
*      iidStackP - pointer to the iidStack (in/out).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_delCommonGponObjectEx(UINT32 oid, InstanceIdStack *iidStackP)
{
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = cmsObj_get(oid, iidStackP, OGF_NO_VALUE_UPDATE, (void**)&objP))
      == CMSRET_SUCCESS)
    {
        ret = cmsObj_deleteInstance(oid, iidStackP);

        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateCommonGponObjectEx
*  PURPOSE:   Update an object instance to the GPON DB, with iidStackP as
*             input.
*  PARAMETERS:
*      oid - GPON DB object id.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*      iidStackP - pointer to the iidStack (in/out).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateCommonGponObjectEx(UINT32 oid, UpdateGponObjFunc updateObjFunc,
  void *updateDataP, InstanceIdStack *iidStackP)
{
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if (((ret = cmsObj_get(oid, iidStackP, OGF_NO_VALUE_UPDATE, (void**)&objP))
      == CMSRET_SUCCESS) && (updateObjFunc != NULL))
    {
        updateObjFunc(objP, updateDataP);

        /*
         * omcid instantiates the GPON DB objects, however it never
         * needs to invoke callback functions.
         */
        if ((ret = cmsObj_setFlags(objP, iidStackP, OSF_NO_RCL_CALLBACK))
          != CMSRET_SUCCESS)
        {
            omciLog_error("cmsObj_setFlags() failed, ret=%d", ret);
        }

        cmsObj_free((void**)&objP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateGponObjectByInstanceId
*  PURPOSE:   Update an object in the GPON DB by using the iidStack as key,
*             cmsObj_set() is called by the user-supplied updateObjFunc().
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateGponObjectByInstanceId(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, UpdateGponObjByIidFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while ((!found) && (cmsObj_getNextFlags(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;

        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updateObjFunc(objP, &iidStack, updateDataP);
        }

        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateSingleGponObject
*  PURPOSE:   Update a single instance object instance in the GPON DB.
*  PARAMETERS:
*      oid - GPON DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateSingleGponObject(UINT32 oid, CmpGponObjFunc cmpObjFunc,
  void *cmpDataP, UpdateGponObjFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while ((!found) && (cmsObj_get(oid, &iidStack,
      OGF_NO_VALUE_UPDATE, (void**)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;

        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updateObjFunc(objP, updateDataP);

            /*
             * omcid instantiates the GPON DB objects, however it never
             * needs to invoke callback functions.
             */
            if ((ret = cmsObj_setFlags(objP, &iidStack, OSF_NO_RCL_CALLBACK))
              != CMSRET_SUCCESS)
            {
                omciLog_error("cmsObj_setFlags() failed, ret=%d", ret);
            }
        }

        if (objP != NULL)
        {
            cmsObj_free((void**)&objP);
        }
    }

    return ret;
}

#endif /* OMCISAL_GPONDM_1 */
