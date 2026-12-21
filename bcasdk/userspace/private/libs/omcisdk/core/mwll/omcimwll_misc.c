/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet mwllSetBcastKey(BroadcastKeyTableObject *bcastKeyP);
static BcmRet mwllDelBcastKey(void);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwllSetBcastKey
*  PURPOSE:   Set the broadcast key to the underlying platform.
*  PARAMETERS:
*      bcastKeyP - pointer to the broadcast key.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet mwllSetBcastKey(BroadcastKeyTableObject *bcastKeyP)
{
    OwPalUpdateGponParams pugParams = {0};
    UINT8 *addr = NULL, key_frg, key_frg_len, key_idx;
    UINT32 addrSize = 0;
    BcmRet ret = BCMRET_SUCCESS;

    ret = (BcmRet)omciUtl_hexStringToBinaryBuf(bcastKeyP->broadcastKey,
      &addr, &addrSize);
    if (addrSize != (OMCI_ENTRY_SIZE_36/2))
    {
        ret = BCMRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid addrSize=%u, expecting %u",
          addrSize, (OMCI_ENTRY_SIZE_36/2));
        goto out1;
    }

    key_idx = addr[1] >> 6;
    key_frg = addr[1] & 0xf;
    key_frg_len = addr[0] >> 4;

    /* Support only key length of 128 bits, which is len == 0 */
    if (key_frg_len != 0 || key_frg != 0)
    {
        ret = BCMRET_INVALID_ARGUMENTS;
        omciLog_error("Support only XGPON MCAST encryption key with single"
          "fragment 128 bits long (key len %d, frag id: %d)",
          key_frg_len, key_frg);
        goto out1;
    }

    /* The key is encrypted with KEK if ONU-OLT key exchange completed. */
    pugParams.mcastKey.isEncrypted = TRUE;
    pugParams.mcastKey.keyIdx = key_idx;
    (void)memcpy_s(pugParams.mcastKey.key, sizeof(pugParams.mcastKey.key),
      &addr[2], sizeof(pugParams.mcastKey.key));
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_MCASTENCRYPTKEY,
      NULL, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to set XGPON MCAST encryption keys "
          "(keyidx %d) Error: %d", key_idx, ret);
    }

out1:
    omciMem_checkAndFree(addr);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwllDelBcastKey
*  PURPOSE:   Delete the broadcast key from underlying platform.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet mwllDelBcastKey(void)
{
    OwPalUpdateGponParams pugParams = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BcmRet finalRet = BCMRET_SUCCESS;

    /*
     *  Unlike master session key case where OMCI-controlled
     *  key invalidation cause GPON driver to generate and use
     *  its own MSK, broadcast keys are fully controlled by OMCI
     *  stack and once they are invalidated in OMCI the OLT
     *  is supposed to send broadcast/multicast traffic
     *  with key_ind=0 (unencrypted)
     *
     *  to be on the safe side invalid keys are set to GPON stack
     */
    pugParams.mcastKey.isEncrypted = TRUE;
    pugParams.mcastKey.keyIdx = 1;
    memset(pugParams.mcastKey.key, 0, sizeof(pugParams.mcastKey.key));
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_MCASTENCRYPTKEY,
      NULL, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to set XGPON MCAST encryption keys "
          "(keyidx %d), ret=%d", pugParams.mcastKey.keyIdx, ret);
        finalRet = ret;
    }

    pugParams.mcastKey.isEncrypted = TRUE;
    pugParams.mcastKey.keyIdx = 2;
    memset(pugParams.mcastKey.key, 0, sizeof(pugParams.mcastKey.key));
    ret = _owpal_updateGpon(OWPAL_UPDTGPON_MCASTENCRYPTKEY,
      NULL, &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to set XGPON MCAST encryption keys "
          "(keyidx %d), ret=%d", pugParams.mcastKey.keyIdx, ret);
        finalRet = ret;
    }

    return finalRet;
}

/*****************************************************************************
*  FUNCTION:  mwLL_escObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_escObj_set(OmciMwObjInfo *iObjInfoP,
  OmciEscUpdateContext *ctxP)
{
    ESCObject *objP =
      (ESCObject*)iObjInfoP->objP;
    ESCObjectAttr *execFlagsP =
      (ESCObjectAttr*)(iObjInfoP->attrExecFlagsP);
    ESCObjectAttr *failFlagsP =
      (ESCObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    if (execFlagsP->OLTResultStatus != 0)
    {
        OwPalUpdateGponParams pugParams = {0};

        if (objP->OLTResultStatus == TRUE)
        {
            omciMwRetOnInvalidArg(ctxP);
            omciMwRetOnInvalidArg(ctxP->mskP);

            /* Set computed Master Session Key to the GPON driver. */
            pugParams.msk.isValid = TRUE;
            (void)memcpy_s(pugParams.msk.msk, sizeof(pugParams.msk.msk),
              ctxP->mskP, sizeof(pugParams.msk.msk));
        }
        else
        {
            pugParams.msk.isValid = FALSE;
            memset(pugParams.msk.msk, 0, sizeof(pugParams.msk.msk));
        }

        ret = _owpal_updateGpon(OWPAL_UPDTGPON_MSK, NULL, &pugParams);
        if (ret != BCMRET_SUCCESS)
        {
            setAttrFailFlagOnErrMsg(failFlagsP, OLTResultStatus, ret,
              MEID(objP), "_owpal_updateGpon(MSK) failed");
        }
    }

    if (execFlagsP->broadcastKeyTable != 0)
    {
        omciMwRetOnInvalidArg(ctxP);

        if (ctxP->bcastKeyAction == OMCI_ACTION_EDIT)
        {
            omciMwRetOnInvalidArg(ctxP->bcastKeyObjP);
            ret = mwllSetBcastKey((BroadcastKeyTableObject*)
              ctxP->bcastKeyObjP);
        }
        else if (ctxP->bcastKeyAction == OMCI_ACTION_DELETE)
        {
            ret = mwllDelBcastKey();
        }
        else
        {
            ret = BCMRET_INVALID_ARGUMENTS;
            omciLog_error("Invalid action=%d", ctxP->bcastKeyAction);
        }

        if (ret != BCMRET_SUCCESS)
        {
            setAttrFailFlagOnErrMsg(failFlagsP, broadcastKeyTable, ret,
              MEID(objP), "_owpal_updateGpon(MCASTENCRYPTKEY) failed");
        }
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}
