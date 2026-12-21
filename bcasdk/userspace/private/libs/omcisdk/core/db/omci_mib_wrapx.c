/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      OMCI MIB wrapper utility functions (based on other wrapper APIs).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimib_wrap.h"
#include "omciutl_cmn.h"
#include "omciobj_ops.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getTableEntryNumFunc
*  PURPOSE:   Count the table entries.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getTableEntryNumFunc(void *objP __attribute__((unused)),
  void *ctxP)
{
    UINT16 *countP = (UINT16*)ctxP;
    (*countP)++;
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  getMeInstNumNumFunc
*  PURPOSE:   Count object instances.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getMeInstNumFunc(void *meObjP __attribute__((unused)),
  void *ctxP)
{
    UINT32 *countP = (UINT32*)ctxP;
    (*countP)++;

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getMeInstNumbyOid
*  PURPOSE:   Get the number of instances for the specified oid.
*  PARAMETERS:
*      oid - object id.
*      instNumP - pointer to the number of instances.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_getMeInstNumbyOid(MdmObjectId oid, UINT32 *instNumP)
{
    UINT32 count = 0;

    if (instNumP == NULL)
    {
        omciLog_error("instNumP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    mibWrapper_traverseObj(oid, NULL, getMeInstNumFunc, &count);

    *instNumP = count;

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getTableEntryNumByOidMeId
*  PURPOSE:   Get the number of instances for the given table attribute.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      taOid - object id for the table attribute.
*  RETURNS:
*      Number of table entries.
*  NOTES:
*      None.
*****************************************************************************/
UINT16 mibWrapper_getTableEntryNumByOidMeId(UINT16 oidMe, UINT32 meInst,
  UINT16 taOid)
{
    UINT16 num = 0;

    mibWrapper_traverseTableAttrEntryByOidMeId(oidMe, meInst, taOid,
      NULL, getTableEntryNumFunc, &num);

    return num;
}

/*****************************************************************************
*  FUNCTION:  setAttrValue
*  PURPOSE:   Set value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      valP - pointer to the value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet setAttrValue(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, void *valP)
{
    void *objP = NULL;
    InstanceInfo iiMe;
    CmsRet ret = CMSRET_SUCCESS;

    /* Get current object copy from the OMCI MIB. */
    if (mibWrapper_getObjByOidMeId(oidMe, meInst, (void**)&objP, &iiMe)
      != TRUE)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
        goto out1;
    }

    if ((ret = (CmsRet)omciObj_setParamValByName(objP, attrNameP,
      (void*)valP)) == CMSRET_SUCCESS)
    {
        mibWrapper_setObjNoRclCb(&iiMe, objP);
    }
    else
    {
        omciLog_error("Invalid operation, oidMeId(%u,%u), attrName=%s",
          oidMe, meInst, attrNameP);
    }

out1:
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setAttrValueBool
*  PURPOSE:   Set value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      value - value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_setAttrValueBool(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, UBOOL8 value)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (attrNameP == NULL)
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("attrNameP is NULL");
        return ret;
    }

    ret = setAttrValue(oidMe, meInst, attrNameP, (void*)&value);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setAttrValueInt
*  PURPOSE:   Set value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      value - value to be set.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_setAttrValueInt(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, UINT32 value)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (attrNameP == NULL)
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("attrNameP is NULL");
        return ret;
    }

    ret = setAttrValue(oidMe, meInst, attrNameP, (void*)&value);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_setAttrValueOctetStr
*  PURPOSE:   Set value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      valueP - value to be set.
*      len - attribute len.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_setAttrValueOctetStr(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, char *valueP, UINT32 len)
{
    CmsRet ret = CMSRET_SUCCESS;

    if ((attrNameP == NULL) || (valueP == NULL))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("attrNameP or valueP is NULL");
        return ret;
    }

    if (strlen(valueP) != len)
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("strlen(valueP=%s) not equal to %u", valueP, len);
        return ret;
    }

    ret = setAttrValue(oidMe, meInst, attrNameP, (void*)valueP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getAttrValueBool
*  PURPOSE:   Get value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      valueP - returned value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_getAttrValueBool(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, UBOOL8 *valueP)
{
    void *objP = NULL;
    InstanceInfo iiMe;
    OmciParamInfo_t paramInfo = {0};
    char *valP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if ((attrNameP == NULL) || (valueP == NULL))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid argument, attrNameP=%p, valueP=%p",
          attrNameP, valueP);
        return ret;
    }

    /* Get current object copy from the OMCI MIB. */
    if (mibWrapper_getObjByOidMeId(oidMe, meInst, (void**)&objP, &iiMe)
      != TRUE)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
        goto out1;
    }

    if (((ret = (CmsRet)omciObj_getParamValByName(objP, attrNameP,
      &paramInfo, (void**)&valP)) == CMSRET_SUCCESS) &&
      (isOmciParamTypeBool(paramInfo.type) == TRUE))
    {
        *valueP = *(UBOOL8*)valP;
    }
    else
    {
        omciLog_error("Invalid operation, oidMeId(%u,%u), attrName=%s",
          oidMe, meInst, attrNameP);
    }

out1:
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getAttrValueInt
*  PURPOSE:   Get value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      valueP - returned value.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_getAttrValueInt(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, UINT32 *valueP)
{
    void *objP = NULL;
    InstanceInfo iiMe;
    OmciParamInfo_t paramInfo = {0};
    char *valP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if ((attrNameP == NULL) || (valueP == NULL))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid argument, attrNameP=%p, valueP=%p",
          attrNameP, valueP);
        return ret;
    }

    /* Get current object copy from the OMCI MIB. */
    if (mibWrapper_getObjByOidMeId(oidMe, meInst, (void**)&objP, &iiMe)
      != TRUE)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
        goto out1;
    }

    if (((ret = (CmsRet)omciObj_getParamValByName(objP, attrNameP,
      &paramInfo, (void**)&valP)) == CMSRET_SUCCESS) &&
      (isOmciParamTypeInt(paramInfo.type) == TRUE))
    {
        *valueP = *(UINT32*)valP;
    }
    else
    {
        omciLog_error("Invalid operation, oidMeId(%u,%u), attrName=%s",
          oidMe, meInst, attrNameP);
    }

out1:
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getAttrValueOctetStr
*  PURPOSE:   Get value of the given attribute, identified by oidMe, meInst,
*             and attrNameP.
*  PARAMETERS:
*      oidMe - object id for the ME.
*      meInst - OMCI ME id.
*      attrNameP - attribute name.
*      valuePP - returned buffer.
*      lenP - returned attribute len.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller must free the returned valuePP buffer.
*****************************************************************************/
CmsRet mibWrapper_getAttrValueOctetStr(MdmObjectId oidMe, UINT32 meInst,
  char *attrNameP, char **valuePP, UINT32 *lenP)
{
    void *objP = NULL;
    InstanceInfo iiMe;
    OmciParamInfo_t paramInfo = {0};
    char *valP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    if ((attrNameP == NULL) || (valuePP == NULL) || (lenP == NULL))
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid argument, attrNameP=%p, valuePP=%p, lenP=%p",
          attrNameP, valuePP, lenP);
        return ret;
    }

    /* Get current object copy from the OMCI MIB. */
    if (mibWrapper_getObjByOidMeId(oidMe, meInst, (void**)&objP, &iiMe)
      != TRUE)
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
        omciLog_error("oidMeId(%u,%u) not found", oidMe, meInst);
        goto out1;
    }

    if (((ret = (CmsRet)omciObj_getParamValByName(objP, attrNameP,
      &paramInfo, (void**)&valP)) == CMSRET_SUCCESS) &&
      (isOmciParamTypeOctetStr(paramInfo.type) == TRUE))
    {
        char *objValP = (char*)valP;
        UINT32 paramLen = strlen(objValP);
        char *dupValP = NULL;

        if ((paramLen != 0) &&
          ((dupValP = omciMem_alloc(paramLen + 1)) != NULL))
        {
            snprintf((char*)dupValP, paramLen + 1, "%s", objValP);
            dupValP[paramLen] = 0;
            *valuePP = dupValP;
            *lenP = paramLen;
        }
        else
        {
            *valuePP = NULL;
            *lenP = 0;
        }
    }
    else
    {
        omciLog_error("Invalid operation, oidMeId(%u,%u), attrName=%s",
          oidMe, meInst, attrNameP);
    }

out1:
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_getTaEntryWriteSeq
*  PURPOSE:   Return the write-sequence number for the TA entry currently
*             being visited inside a TravActFunc callback.
*  PARAMETERS:
*      objP - opaque object pointer received by the TravActFunc callback.
*      fallbackIdx - caller's loop index; used when the backend does not
*        carry an explicit entryId (MDM-lite traversal is already in
*        write order, so the loop index is a valid proxy).
*  RETURNS:
*      Insertion-order sequence number for the entry.
*  NOTES:
*      On the DT backend, rbtree traversal yields key-sorted order; entryId
*      in CommonTableObject (populated by mibLL_traverseTaEntries) carries
*      the true insertion counter.
*      On MDM-lite, linked-list traversal already gives write order;
*      fallbackIdx (the caller's ruleNum / loop counter) is returned as-is.
*****************************************************************************/
UINT32 mibWrapper_getTaEntryWriteSeq(const void *objP, UINT32 fallbackIdx)
{
#ifdef CONFIG_OMCI_MIB_DT
    (void)fallbackIdx;
    return ((const CommonTableObject *)objP)->entryId;
#else
    (void)objP;
    return fallbackIdx;
#endif /* CONFIG_OMCI_MIB_DT */
}
