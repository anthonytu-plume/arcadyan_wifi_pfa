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
*      OMCID MIB helper functions. A function in this file may use MIB
*      lock/unlock and MIB related operations, it does not handle OMCI
*      protocol or message format details.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omciutl_cmn.h"
#include "omcimib_wrap.h"
#include "omcid_priv.h"
#include "omcisdk_api.h"
#include "omcid_persist.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static omciMsgResult createMeLocked(UINT16 meClass, UINT32 meInst,
  omciPacket *packetP);
static omciMsgResult deleteMeLocked(UINT16 meClass, UINT32 meInst);
static CmsRet setTableAttrLocked(UINT16 meOid, UINT16 meInst, UINT16 attrBit,
  void *meObjP);
static omciMsgResult setMeLocked(UINT16 meClass, UINT32 meInst, UINT16 attrMask,
  omciPacket *packetP, UINT16 setTableBufSize);
static void mibUploadPreProcLocked(void);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  createMeLocked
*  PURPOSE:   Create a ME instance from the OMCI create message.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      packetP - pointer to OMCI message.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is created.
*  NOTES:
*      None.
*****************************************************************************/
static omciMsgResult createMeLocked(UINT16 meClass, UINT32 meInst,
  omciPacket *packetP)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found = FALSE;
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    /* Can not create ONU-created ME instance. */
    if (meInfoP->flags & OMCI_ME_FLAG_ONU)
    {
        omciLog_error("Can not create an ONU created ME, meClass=%d",
          meClass);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    /* Check whether the ME instance exists. */
    found = mibWrapper_getObjByOidMeId(meInfoP->mdmOid, meInst, NULL, NULL);
    if (found == TRUE)
    {
        /* Instance already exists. */
        omciLog_notice("Creating existing ME '%s', meInst=%d",
          meInfoP->name, meInst);
        return OMCI_MSG_RESULT_ME_INST_EXISTS;
    }

    ret = (CmsRet)omciObj_initObj(meInfoP->mdmOid, (void**)&objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciObj_initObj() failed, oidMeId(%u,%u), ret=%d",
          meInfoP->mdmOid, meInst, ret);
        return OMCI_MSG_RESULT_PROC_ERROR;
    }

    /* Set MEID and attribute values. */
    setObjMeId(objP, meInst);
    ret = msgHelper_copyFromPacket(packetP, OMCI_CREATE_OVERHEAD, objP,
      meInfoP->setByCreateMask, meInfoP->optionalMask, 0);

    /* Add object to the OMCI MIB. */
    ret = (ret != CMSRET_SUCCESS) ? ret :
      mibWrapper_addObjCb(meInfoP->mdmOid, objP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibWrapper_addObjCb() failed, oidMeId(%u,%u), ret=%d",
          meInfoP->mdmOid, meInst, ret);
        omciRc = OMCI_MSG_RESULT_PROC_ERROR;
    }
#if defined (ENABLE_OMCI_MIB_PERSIST)
    else
    {
        /* Track ME creation for persistence. */
        (void)mibPersist_trackMeCreated(meInfoP->mdmOid, meInst,
          meInfoP->setByCreateMask);
    }
#endif /* ENABLE_OMCI_MIB_PERSIST */

    mibWrapper_checkAndFreeObj(objP);

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  deleteMeLocked
*  PURPOSE:   Delete a specified ME instance.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is deleted.
*  NOTES:
*      None.
*****************************************************************************/
static omciMsgResult deleteMeLocked(UINT16 meClass, UINT32 meInst)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found = FALSE;
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;
    CmsRet ret = CMSRET_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("getOmciMeInfo() failed, meClass=%d", meClass);
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    /* Can not delete ONU-created ME instance. */
    if (meInfoP->flags & OMCI_ME_FLAG_ONU)
    {
        omciLog_error("Can not delete an ONU created ME, meClass=%d",
          meClass);
        return OMCI_MSG_RESULT_PARM_ERROR;
    }

    /* Check whether the ME instance exists. */
    if ((found = mibWrapper_getObjByOidMeId(meInfoP->mdmOid, meInst,
      NULL, NULL)) != TRUE)
    {
        omciLog_error("getObjByOidMeId() failed, meClass=%d, meInst=%d",
          meClass, meInst);
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    ret = mibWrapper_deleteObjByOidMeId(meInfoP->mdmOid, meInst);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("deleteObj() failed, meClass=%d, meInst=%d",
          meClass, meInst);
        omciRc = OMCI_MSG_RESULT_PARM_ERROR;
    }
#if defined (ENABLE_OMCI_MIB_PERSIST)
    else
    {
        /* Untrack ME from persistence. */
        (void)mibPersist_untrackMe(meInfoP->mdmOid, meInst);
    }
#endif /* ENABLE_OMCI_MIB_PERSIST */

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  setTableAttrLocked
*  PURPOSE:   Set a table attribute.
*  PARAMETERS:
*      meOid - ME oid.
*      meInst - ME instance.
*      attrBit - table attribute bitmask.
*      meObjP - pointer to the ME object that includes the table attribute.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet setTableAttrLocked(UINT16 meOid, UINT16 meInst, UINT16 attrBit,
  void *meObjP)
{
    OmciTableAttrInfo_t tableAttrInfo = {0};
    OmciGenObject oidMeId = {0};

    if (IS_ONE_BIT_SET(attrBit) != TRUE)
    {
        omciLog_error("Only one attribute bit is allowed, "
          "meOid=%d, meInst=%d, attrBit=0x%04x",
          meOid, meInst, attrBit);
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (omciUtl_getTableAttrInfo(meOid, attrBit, &tableAttrInfo) !=
      BCMRET_SUCCESS)
    {
        omciLog_notice("omciUtl_getTableAttrInfo() failed, "
          "oidMeId=(%d:%d), attrBit=0x%04x",
          meOid, meInst, attrBit);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    setOidMeId(oidMeId, meOid, meInst);
    if (osapi_setMeTableAttrLocked(&oidMeId, tableAttrInfo.attrOid, meObjP)
      != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_setMeTableAttr() failed, "
          "oidMeId=(%d:%d), attrBit=0x%04x, taOid=%d",
          meOid, meInst, attrBit, tableAttrInfo.attrOid);
        return CMSRET_OBJECT_NOT_FOUND;
    }

#if defined (ENABLE_OMCI_MIB_PERSIST)
    /* Track table attribute modification for persistence. */
    (void)mibPersist_trackTableAttrModified(meOid, meInst, attrBit);
#endif /* ENABLE_OMCI_MIB_PERSIST */

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  setMeLocked
*  PURPOSE:   Set a ME instance from the OMCI set message.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      packetP - pointer to OMCI message.
*      setTableBufSize - size of the table rows to set.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is set successfully.
*  NOTES:
*      None.
*****************************************************************************/
static omciMsgResult setMeLocked(UINT16 meClass, UINT32 meInst, UINT16 attrMask,
  omciPacket *packetP, UINT16 setTableBufSize)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found;
    OnuDataObject *objP = NULL;
    InstanceInfo ii;
    CmsRet ret = CMSRET_SUCCESS;
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        omciLog_error("getOmciMeInfo() failed, meClass=%d", meClass);
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    /* Check whether the ME instance exists. */
    if ((found = mibWrapper_getObjByOidMeId(meInfoP->mdmOid, meInst,
      (void**)&objP, &ii)) != TRUE)
    {
        omciLog_error("getObjByOidMeId() failed, meClass=%d, meInst=%d",
          meClass, meInst);
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    ret = msgHelper_copyFromPacket(packetP, OMCI_SET_OVERHEAD,
      objP, attrMask, 0, setTableBufSize);
    if (ret == CMSRET_SUCCESS)
    {
        /* Regular set command. */
        if (setTableBufSize == 0)
        {
            /* Write object back to the OMCI MIB. */
            CmsRet setRet = mibWrapper_setObj(&ii, objP);
            if (setRet != CMSRET_SUCCESS)
            {
                omciLog_error("mibWrapper_setObj() failed, "
                  "meClass=%d, meInst=%d, attrMask=0x%04x, ret=%d",
                  meClass, meInst, attrMask, setRet);
                omciRc = OMCI_MSG_RESULT_PROC_ERROR;
            }
        }

        if (msgHelper_isAttributeTable(meClass, attrMask) == TRUE)
        {
            CmsRet tableRet = setTableAttrLocked(meInfoP->mdmOid, meInst,
              attrMask, objP);
            if (tableRet != CMSRET_SUCCESS)
            {
                omciLog_error("setTableAttrLocked() failed, "
                  "meClass=%d, meInst=%d, attrMask=0x%04x, ret=%d",
                  meClass, meInst, attrMask, tableRet);
                omciRc = OMCI_MSG_RESULT_PROC_ERROR;
            }
        }

        /* Debugging only. */
        OMCID_DUMP_OBJECT(objP);

#if defined (ENABLE_OMCI_MIB_PERSIST)
        /* Track ME modification for persistence. */
        (void)mibPersist_trackMeSet(meInfoP->mdmOid, meInst, attrMask);
#endif /* ENABLE_OMCI_MIB_PERSIST */
    }
    else
    {
        omciRc = OMCI_MSG_RESULT_PROC_ERROR;
        omciLog_error("msgHelper_copyFromPacket() failed, "
          "ME class %d, inst %d\n", meClass, meInst);
    }

    mibWrapper_checkAndFreeObj(objP);

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibUploadPreProcLocked
*  PURPOSE:   Preprocessing for MIB Upload.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Refresh dynamic ME attributes before encoding the MIB upload response.
*      Uses mibWrapper_getObjByOidMeIdFlags / mibWrapper_getNextObjByOidMeId
*      with getFlags=0 so the registered CRUD GET handler is invoked for each
*      instance.
*      When the handler returns CMSRET_SUCCESS the refreshed value is
*      written back to the MIB; When it returns CMSRET_SUCCESS_OBJECT_UNCHANGED
*      no writeback occurs.
*****************************************************************************/
static void mibUploadPreProcLocked(void)
{
    void *objP = NULL;
    UINT32 meInst = OMCI_MEID_ALL;
    UINT32 iterGuard = 0;

    /* Refresh Onu2G::sysUpTime. */
    (void)mibWrapper_getObjByOidMeIdFlags(MDMOID_ONU2_G, 0, 0, &objP, NULL);
    mibWrapper_checkAndFreeObj(objP);

    /* Refresh MulticastSubscriberMonitor::currentMulticastBw. */
    objP = NULL;

    while (mibWrapper_getNextObjByOidMeId(MDMOID_MULTICAST_SUBSCRIBER_MONITOR,
      meInst, 0, &objP, NULL) == TRUE)
    {
        if (++iterGuard > OMCI_MIB_UPLOAD_INST_MAX)
        {
            omciLog_error("MulticastSubscriberMonitor iteration limit "
              "%u exceeded", OMCI_MIB_UPLOAD_INST_MAX);
            mibWrapper_checkAndFreeObj(objP);
            break;
        }
        meInst = MEID((OmciGenObject*)objP);
        mibWrapper_checkAndFreeObj(objP);
        objP = NULL;
    }
}

/*****************************************************************************
*  FUNCTION:  mibHelper_createOmciObj
*  PURPOSE:   Create a ME instance from the OMCI create message.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      packetP - pointer to OMCI message.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is created.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_createOmciObj(UINT16 meClass, UINT32 meInst,
  omciPacket *packetP)
{
    omciMsgResult omciRc;

    OMCIMIB_LOCK();
    omciRc = createMeLocked(meClass, meInst, packetP);
    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_deleteOmciObj
*  PURPOSE:   Delete a specified ME instance.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is deleted.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_deleteOmciObj(UINT16 meClass, UINT32 meInst)
{
    omciMsgResult omciRc;

    OMCIMIB_LOCK();
    omciRc = deleteMeLocked(meClass, meInst);
    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_setOmciObj
*  PURPOSE:   Set a ME instance from the OMCI set message.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      packetP - pointer to OMCI message.
*      setTableBufSize - size of the table rows to set.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is set successfully.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_setOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 setTableBufSize)
{
    omciMsgResult omciRc;

    OMCIMIB_LOCK();
    omciRc = setMeLocked(meClass, meInst, attrMask, packetP, setTableBufSize);
    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getOmciObjLocked
*  PURPOSE:   Get an OMCI object based on the specified me class and instance,
*             and copy the content to the OMCI get response packet.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      packetP - pointer to OMCI message.
*      rspOffset - message content starting point in the OMCI packet.
*      copyLenP - pointer to number of bytes copied to the OMCI packet.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_getOmciObjLocked(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found = FALSE;
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    if ((found = mibWrapper_getObjByOidMeIdFlags(meInfoP->mdmOid, meInst,
      0, (void**)&objP, NULL)) != TRUE)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    ret = msgHelper_copyToPacket(packetP, rspOffset, objP, &attrMask,
      meClass, copyLenP);
    if (ret != CMSRET_SUCCESS)
    {
        omciRc = OMCI_MSG_RESULT_PROC_ERROR;
    }

    mibWrapper_checkAndFreeObj(objP);

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getNextOmciObjLocked
*  PURPOSE:   Get next OMCI object based on the specified me class and instance.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance; pass OMCI_MEID_ALL to get the first instance
*        (start of iteration).
*      getFlags - get flags.
*      meInfoP - returned ME schema information.
*      omciObjPP - pointer to a valid object if return code is SUCCESS.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      Caller is responsible for freeing the returned omciObj.
*****************************************************************************/
omciMsgResult mibHelper_getNextOmciObjLocked(UINT16 meClass, UINT32 meInst,
  UINT32 getFlags, omciMeInfo_t *meInfoP, void **omciObjPP)
{
    omciMeInfo_t *omciMeInfoP = NULL;
    UBOOL8 found = FALSE;
    void *objP = NULL;

    omciMeInfoP = omciUtl_getOmciMeInfo(meClass);
    if (omciMeInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    memcpy(meInfoP, omciMeInfoP, sizeof(omciMeInfo_t));

    found = mibWrapper_getNextObjByOidMeId(meInfoP->mdmOid, meInst,
      getFlags, (void**)&objP, NULL);
    if (found == FALSE)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }

    *omciObjPP = objP;

    return OMCI_MSG_RESULT_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getWholeTableLocked
*  PURPOSE:   Get a whole table buffer.
*  PARAMETERS:
*      meOid - ME oid.
*      meInst - ME instance.
*      attrBit - table attribute bitmask.
*      tablePP - pointer to the obtained table buffer. When tablePP is set
*                to NULL, only the total table size is returned.
*      tableSizeP - pointer to the total table size.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller is responsible for freeing the returned tableP.
*****************************************************************************/
CmsRet mibHelper_getWholeTableLocked(UINT16 meOid, UINT16 meInst, UINT16 attrBit,
  void **tablePP, UINT32 *tableSizeP)
{
    OmciTableAttrInfo_t tableAttrInfo = {0};
    OmciGenObject oidMeId = {0};
    void *tableP = NULL;
    UINT32 tblSize = 0;

    *tableSizeP = 0;
    if (IS_ONE_BIT_SET(attrBit) != TRUE)
    {
        omciLog_error("Only one attribute bit is allowed, "
          "meOid=%d, meInst=%d, attrBit=0x%04x",
          meOid, meInst, attrBit);
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (omciUtl_getTableAttrInfo(meOid, attrBit, &tableAttrInfo) !=
      BCMRET_SUCCESS)
    {
        omciLog_notice("omciUtl_getTableAttrInfo() failed, "
          "meOid=%d, meInst=%d, attrBit=0x%04x",
          meOid, meInst, attrBit);
        if (tablePP != NULL)
        {
            *tablePP = NULL;
        }
        return CMSRET_OBJECT_NOT_FOUND;
    }

    setOidMeId(oidMeId, meOid, meInst);
    if (osapi_getMeTableAttrWholeLocked(&oidMeId, tableAttrInfo.attrOid,
      &tableAttrInfo, &tableP, &tblSize) != CMSRET_SUCCESS)
    {
        omciLog_error("osapi_getMeTableAttrWhole() failed, "
          "meOid=%d, meInst=%d, attrBit=0x%04x, taOid=%d",
          meOid, meInst, attrBit, tableAttrInfo.attrOid);
        return CMSRET_OBJECT_NOT_FOUND;
    }

    if (tablePP != NULL)
    {
        *tablePP = tableP;
    }
    else
    {
        cmsMem_free(tableP);
    }

    *tableSizeP = tblSize;

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getOmciObj
*  PURPOSE:   Get an OMCI object based on the specified me class and instance,
*             and copy the content to the OMCI get response packet.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      packetP - pointer to OMCI message.
*      rspOffset - message content starting point in the OMCI packet.
*      copyLenP - pointer to number of bytes copied to the OMCI packet.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_getOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP)
{
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    OMCIMIB_LOCK();

    omciRc = mibHelper_getOmciObjLocked(meClass, meInst, attrMask,
      packetP, rspOffset, copyLenP);

    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getCurrentOmciObj
*  PURPOSE:   Get an OMCI object based on the specified me class and instance,
*             and copy the content to the OMCI get-current response packet.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      packetP - pointer to OMCI message.
*      rspOffset - message content starting point in the OMCI packet.
*      copyLenP - pointer to number of bytes copied to the OMCI packet.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_getCurrentOmciObj(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, omciPacket *packetP, UINT16 rspOffset, UINT16 *copyLenP)
{
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    OMCIMIB_LOCK();

    osapi_setPmModeLocked(OMCI_PM_GET_CURRENT);

    omciRc = mibHelper_getOmciObjLocked(meClass, meInst, attrMask, packetP,
      rspOffset, copyLenP);

    osapi_setPmModeLocked(OMCI_PM_GET_15_MINUTES);

    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_getOmciObjTable
*  PURPOSE:   Get an OMCI table attribute based on the specified me class
*             and instance.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*      attrMask - attribute mask.
*      tablePP - pointer to returned table.
*      tableSizeP - pointer to returned table size.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      Caller is responsible for freeing the returned tableP.
*****************************************************************************/
omciMsgResult mibHelper_getOmciObjTable(UINT16 meClass, UINT32 meInst,
  UINT16 attrMask, void **tablePP, UINT32 *tableSizeP)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found = FALSE;
    CmsRet result = CMSRET_SUCCESS;
    omciMsgResult omciRc = OMCI_MSG_RESULT_SUCCESS;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    OMCIMIB_LOCK();
    found = mibWrapper_getObjByOidMeId(meInfoP->mdmOid, meInst, NULL, NULL);
    if (found == FALSE)
    {
        omciRc = OMCI_MSG_RESULT_UNKNOWN_ME_INST;
    }
    else
    {
        result = mibHelper_getWholeTableLocked(meInfoP->mdmOid, meInst,
          attrMask, tablePP, tableSizeP);
        omciRc = (result == CMSRET_SUCCESS) ?
          OMCI_MSG_RESULT_SUCCESS : OMCI_MSG_RESULT_PARM_ERROR;
    }

    OMCIMIB_UNLOCK();

    return omciRc;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_checkMeInstExist
*  PURPOSE:   Check whether the given ME instance exists.
*  PARAMETERS:
*      meClass - ME class.
*      meInst - ME instance.
*  RETURNS:
*      OMCI_MSG_RESULT_SUCCESS if a valid object is available.
*  NOTES:
*      None.
*****************************************************************************/
omciMsgResult mibHelper_checkMeInstExist(UINT16 meClass, UINT32 meInst)
{
    omciMeInfo_t *meInfoP = NULL;
    UBOOL8 found = FALSE;
    omciMsgResult omciRet;

    meInfoP = omciUtl_getOmciMeInfo(meClass);
    if (meInfoP == NULL)
    {
        return OMCI_MSG_RESULT_UNKNOWN_ME;
    }

    OMCIMIB_LOCK();
    found = mibWrapper_getObjByOidMeId(meInfoP->mdmOid, meInst, NULL, NULL);
    OMCIMIB_UNLOCK();

    omciRet = (found == TRUE)?
      OMCI_MSG_RESULT_SUCCESS : OMCI_MSG_RESULT_UNKNOWN_ME_INST;

    return omciRet;
}

/*****************************************************************************
*  FUNCTION:  mibHelper_createUploadData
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
CmsRet mibHelper_createUploadData(UINT8 devId, UBOOL8 backwardMode,
  UINT16 *msgCountP)
{
    CmsRet ret = CMSRET_SUCCESS;

    OMCIMIB_LOCK();
    mibUploadPreProcLocked();
    ret = msgHelper_createUploadData(devId, backwardMode, msgCountP);
    OMCIMIB_UNLOCK();

    return ret;
}
