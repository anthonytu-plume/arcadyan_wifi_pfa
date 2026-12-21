/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      RUT handlers for Miscellaneous OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <sys/random.h>
#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciutl_cmn.h"


/* ---- Private Constants and Types --------------------------------------- */

/*
 * OMCI_ESC_DBG_FIXED_ONU_CHALLENGE - when defined (e.g. via -D on the
 * compiler command line, or by uncommenting the line below), the ONU random
 * challenge table is NOT regenerated from /dev/urandom. The table stays
 * zero-initialised from its static declaration, making the ESC handshake
 * fully reproducible for lab debugging.
 *
 * WARNING: DO NOT enable it in production/release builds.
 */
/* #define OMCI_ESC_DBG_FIXED_ONU_CHALLENGE */

/*
 * Scratch pad structure specifically for traversing ESC OLT table
 * attributes (which contain 1-based row indices). Differs from the
 * generic OmciTravBuf by tracking row masks, capacity, and parse
 * errors for out-of-order reassembly and gap validation.
 */
typedef struct
{
    UINT32 len;
    UINT8 *bufP;
    UINT32 bufCapacity;
    UINT32 rowsSeenMask;
    UINT32 maxRowSeen;
    UBOOL8 hasError;
} OmciEscTravBuf;

/*
 * The assertion guarantees at compile time that the tabular row structure
 * in the MIB exactly accommodates the cryptographic digest length mandated
 * by G.988 Clause 9.13.11.
 */
_Static_assert(
  ESC_ONU_RESULT_TABLE_SIZE * (ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE - 1) ==
  ONU_PSK_LEN, "ESC result table size mismatch with ONU_PSK_LEN");


/* ---- Private Function Prototypes --------------------------------------- */

static void initESCObjParams(void);
static void initESCObjTables(void);
static CmsRet updateOnuAuthenticationResult(UINT8 *resultP, UINT32 len);
static CmsRet getOltOnuChallenge(UINT8 *oltChallengeP, UINT32 *oltChallengeLenP,
  UINT8 *onuChallengeP, UINT32 *onuChallengeLenP);
static UBOOL8 getEscOltTableRow(void *meObjP, OmciEscTravBuf *padP,
  UINT32 maxRowNum, const char *tableDesc);
static UBOOL8 isEscOltTableComplete(const OmciEscTravBuf *padP,
  const char *tableDesc, UINT32 *totalLenP);
static UBOOL8 getOltChallenge(void *meObjP, void *ctxP);
static UBOOL8 getOltAuthResult(void *meObjP, void *ctxP);
static CmsRet getLocalSerialNum(UINT8 *snBufP);
#ifndef OMCI_ESC_DBG_FIXED_ONU_CHALLENGE
static CmsRet fillOnuChallengeTableRandom(void);
#endif /* OMCI_ESC_DBG_FIXED_ONU_CHALLENGE */


/* ---- Private Variables ------------------------------------------------- */

/* Refer G.988, 9.13.11 Enhanced security control. */
static UINT8 MasterSessionKey[ESC_PSK_ENTRY_SIZE];
static UINT8 MasterSessionKeyNameId[ESC_PSK_ENTRY_SIZE] =
  {0x31, 0x41, 0x59, 0x26, 0x53, 0x58, 0x97, 0x93,
   0x31, 0x41, 0x59, 0x26, 0x53, 0x58, 0x97, 0x93};
static UINT8 MasterSessionKeyName[OMCI_ENTRY_SIZE_16];

static UINT32 cryptoAlgo = OMCI_CRYPTO_AES_CMAC_128;
static OMCI_CRYPTO_HASH_CALLBACK omciCryptoHashCbFunc = NULL;
static OMCI_SEND_AVC_CALLBACK omciSendAvcCbFunc = NULL;

/* ONU serial number cache: read once from ONU-G ME (never changes). */
static UINT8 cachedSerialNum[OMCI_SERIAL_NUM_LEN];
static UBOOL8 serialNumCached = FALSE;

/*
 * When OMCI_ESC_DBG_FIXED_ONU_CHALLENGE is defined these constants are used
 * as-is (fillOnuChallengeTableRandom() is compiled out). In production
 * builds fillOnuChallengeTableRandom() overwrites the table at runtime, so
 * the compile-time initializer is irrelevant for production.
 *
 * G.988 9.13.11: ONU_random_challenge MUST be a fresh nonce per ESC session.
 * Do NOT ship compile-time constants here (predictable-nonce).
 */
static UINT8 OnuChallengeTable[ESC_ONU_CHALLENGE_TABLE_SIZE][OMCI_ENTRY_SIZE_32 + 1] =
{
    "123456789012345678901234567890AB",
    "123456789012345678901234567890CD",
    "123456789012345678901234567890EF"
};

static UINT8 OnuResultTable[ESC_ONU_RESULT_TABLE_SIZE][OMCI_ENTRY_SIZE_32 + 1] =
{
    "00000000000000000000000000000000",
};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  rutMib_initEscObj
*  PURPOSE:   Initialize the ESC ME instance.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_initEscObj(void)
{
    initESCObjParams();
    initESCObjTables();
}

/*****************************************************************************
*  FUNCTION:  rutMib_registerOmciCryptoHashAlgoCbFunc
*  PURPOSE:   Register the crypto hashing function.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_registerOmciCryptoHashAlgoCbFunc(OMCI_CRYPTO_HASH_CALLBACK cbFuncP)
{
    omciCryptoHashCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_registerSendAvcCb
*  PURPOSE:   Register the AVC callback function.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_registerSendAvcCb(OMCI_SEND_AVC_CALLBACK cbFuncP)
{
    omciSendAvcCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_sendAvc
*  PURPOSE:   Send an OMCI AVC.
*  PARAMETERS:
*      meOid - ME oid.
*      meId - ME instance.
*      attrNum - number of attributes. A name/val pair is counted as one
*        attribute.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_sendAvc(UINT16 oid, UINT16 meId, UINT8 attrNum, ...)
{
    va_list args;

    if (omciSendAvcCbFunc != NULL)
    {
        va_start(args, attrNum);
        omciSendAvcCbFunc(oid, meId, attrNum, args);
        va_end(args);
    }
}

/*****************************************************************************
*  FUNCTION:  updateOnuAuthenticationResult
*  PURPOSE:   Update the ONU_result in ESC ME.
*  PARAMETERS:
*      resultP - ONU_result in octets.
*      len - ONU_result length.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet updateOnuAuthenticationResult(UINT8 *resultP, UINT32 len)
{
    char *onuAuthResultHexStr = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    /* Convert to Hex string. */
    if (omciUtl_binaryBufToHexString(resultP, len, &onuAuthResultHexStr)
      != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString() failed");
        ret = CMSRET_INTERNAL_ERROR;
    }
    else
    {
        /* Always replace the existing result, first remove then add. */
        mibWrapper_clearAllTableAttrEntriesByOidMeId(MDMOID_ESC, 0,
          MDMOID_ONU_AUTH_RESULT_TABLE);

        mibWrapper_setSingleTableEntryByOidMeId(MDMOID_ESC, 0,
          MDMOID_ONU_AUTH_RESULT_TABLE, OMCI_ENTRY_ACTION_ADD,
          onuAuthResultHexStr, OMCI_ENTRY_SIZE_32, 0, 0);
    }

    if (onuAuthResultHexStr != NULL)
    {
        omciMem_free(onuAuthResultHexStr);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_computeOnuAuthenticationResult
*  PURPOSE:   Compute ONU_result and update the ME.
*      ONU_result = SelectedHashFunction (PSK, (ONU_selected_crypto
*      capabilities | OLT_challenge | ONU_challenge | 0x0000 0000 0000
*      0000)), where "|" denotes concatenation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_computeOnuAuthenticationResult(void)
{
    UINT8 psk[ONU_PSK_LEN] = {0};
    UINT8 onuCap = 0;
    UINT8 oltChallenge[ESC_OLT_CHALLENGE_TABLE_SIZE_MAX *
      ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT8 onuChallenge[ESC_ONU_CHALLENGE_TABLE_SIZE *
      ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT32 oltChallengeLen = 0;
    UINT32 onuChallengeLen = 0;
    UINT8 *inputMsgP = NULL;
    UINT32 inputMsgLen;
    UINT8 result[ONU_PSK_LEN] = {0};
    UINT32 bufOffset = 0;

    if (omciCfg_getPsk(&psk[0]) != CMSRET_SUCCESS)
    {
        omciLog_error("omciCfg_getPsk() failed");
        goto out1;
    }

    onuCap = rutMib_getAttrValueInt(MDMOID_ESC, 0,
      "ONUSelectedCryptoCapabilities");

    /* Get OLT and ONU challenges. */
    if (getOltOnuChallenge(oltChallenge, &oltChallengeLen,
      onuChallenge, &onuChallengeLen) != CMSRET_SUCCESS)
    {
        omciLog_error("getOltOnuChallenge() failed");
        goto out1;
    }

    /* Calculate the total input message length. */
    inputMsgLen = 1 + oltChallengeLen + onuChallengeLen + 8;
    inputMsgP = omciMem_alloc(inputMsgLen);
    if (inputMsgP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, size=%d", inputMsgLen);
        goto out1;
    }

    /* Construct the input message, start with ONU capabilities. */
    bufOffset = 0;
    inputMsgP[bufOffset] = onuCap;
    bufOffset++;

    /* OLT_challenge. */
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      oltChallenge, oltChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, oltChallengeLen=%u",
          (inputMsgLen - bufOffset), oltChallengeLen);
    }
    bufOffset += oltChallengeLen;

    /* ONU_challenge. */
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      onuChallenge, onuChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, onuChallengeLen=%u",
          (inputMsgLen - bufOffset), onuChallengeLen);
    }
    bufOffset += onuChallengeLen;

    /* Compute ONU_result. */
    if (omciCryptoHashCbFunc == NULL)
    {
        omciLog_error("crypto hash callback not registered; "
          "aborting ONU auth result computation");
        goto out1;
    }

    omciCryptoHashCbFunc(cryptoAlgo, &psk[0], inputMsgP,
      inputMsgLen, &result[0], sizeof(result));

    omciUtl_printHash("ESC ONU_result: ", result, ONU_PSK_LEN);

    /* Update ESC ME with ONU_result. */
    updateOnuAuthenticationResult(result, ONU_PSK_LEN);

out1:
    if (inputMsgP != NULL)
    {
        omciMem_free(inputMsgP);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_computeMasterSessionKey
*  PURPOSE:   Compute master session key (MSK).
*      MSK = SelectedHashFunction (PSK, (OLT_challenge | ONU_challenge)),
*      where "|" denotes concatenation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_computeMasterSessionKey(void)
{
    UINT8 psk[ONU_PSK_LEN] = {0};
    UINT8 oltChallenge[ESC_OLT_CHALLENGE_TABLE_SIZE_MAX *
      ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT8 onuChallenge[ESC_ONU_CHALLENGE_TABLE_SIZE *
      ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT32 oltChallengeLen = 0;
    UINT32 onuChallengeLen = 0;
    UINT8 *inputMsgP = NULL;
    UINT32 inputMsgLen;
    UINT8 result[ONU_PSK_LEN] = {0};
    UINT32 bufOffset = 0;

    if (omciCfg_getPsk(&psk[0]) != CMSRET_SUCCESS)
    {
        omciLog_error("omciCfg_getPsk() failed");
        goto out1;
    }

    /* Get OLT and ONU challenges. */
    if (getOltOnuChallenge(oltChallenge, &oltChallengeLen,
      onuChallenge, &onuChallengeLen) != CMSRET_SUCCESS)
    {
        omciLog_error("getOltOnuChallenge() failed");
        goto out1;
    }

    /* Calculate the total input message length. */
    inputMsgLen = oltChallengeLen + onuChallengeLen;
    inputMsgP = omciMem_alloc(inputMsgLen);
    if (inputMsgP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, size=%d", inputMsgLen);
        goto out1;
    }

    /* Construct the input message, start with OLT_challenge. */
    bufOffset = 0;
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      oltChallenge, oltChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, oltChallengeLen=%u",
          (inputMsgLen - bufOffset), oltChallengeLen);
    }

    bufOffset += oltChallengeLen;

    /* ONU_challenge. */
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      onuChallenge, onuChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, onuChallengeLen=%u",
          (inputMsgLen - bufOffset), onuChallengeLen);
    }

    /* Compute MSK. */
    if (omciCryptoHashCbFunc == NULL)
    {
        omciLog_error("crypto hash callback not registered; "
          "aborting MSK computation");
        goto out1;
    }
    omciCryptoHashCbFunc(cryptoAlgo, &psk[0], inputMsgP,
      inputMsgLen, &result[0], sizeof(result));

#ifdef OMCI_SECDATA_DEBUG
    omciUtl_printHash("ESC MSK:        ", result, ONU_PSK_LEN);
#endif /* OMCI_SECDATA_DEBUG */

    /* Update MSK. */
    if (memcpy_s(MasterSessionKey, sizeof(MasterSessionKey),
      result, sizeof(result)) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%zu, count=%zu",
          sizeof(MasterSessionKey), sizeof(result));
    }

out1:
    if (inputMsgP != NULL)
    {
        omciMem_free(inputMsgP);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_computeMasterSessionKeyName
*  PURPOSE:   Compute master session key (MSK) name and update the ME.
*      MSKname = SelectedHashFunction (PSK, (ONU_challenge |
*        OLT_challenge | 0x 3141 5926 5358 9793 3141 5926 5358 9793)),
*      where "|" denotes concatenation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_computeMasterSessionKeyName(void)
{
    UINT8 psk[ONU_PSK_LEN] = {0};
    UINT8 oltChallenge[ESC_OLT_CHALLENGE_TABLE_SIZE_MAX *
      ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT8 onuChallenge[ESC_ONU_CHALLENGE_TABLE_SIZE *
      ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT32 oltChallengeLen = 0;
    UINT32 onuChallengeLen = 0;
    UINT8 *inputMsgP = NULL;
    UINT32 inputMsgLen;
    UINT8 result[ONU_PSK_LEN] = {0};
    UINT32 bufOffset = 0;

    if (omciCfg_getPsk(&psk[0]) != CMSRET_SUCCESS)
    {
        omciLog_error("omciCfg_getPsk() failed");
        goto out1;
    }

    /* Get OLT and ONU challenges. */
    if (getOltOnuChallenge(oltChallenge, &oltChallengeLen,
      onuChallenge, &onuChallengeLen) != CMSRET_SUCCESS)
    {
        omciLog_error("getOltOnuChallenge() failed");
        goto out1;
    }

    /* Calculate the total input message length. */
    inputMsgLen = oltChallengeLen + onuChallengeLen +
      sizeof(MasterSessionKeyNameId);
    inputMsgP = omciMem_alloc(inputMsgLen);
    if (inputMsgP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, size=%d", inputMsgLen);
        goto out1;
    }

    /* Construct the input message, start with ONU_challenge. */
    bufOffset = 0;
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      onuChallenge, onuChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, onuChallengeLen=%u",
          (inputMsgLen - bufOffset), onuChallengeLen);
    }
    bufOffset += onuChallengeLen;

    /* OLT_challenge. */
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      oltChallenge, oltChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, oltChallengeLen=%u",
          (inputMsgLen - bufOffset), oltChallengeLen);
    }
    bufOffset += oltChallengeLen;

    /* MSK name id. */
    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      MasterSessionKeyNameId, sizeof(MasterSessionKeyNameId)) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, count=%zu",
          (inputMsgLen - bufOffset), sizeof(MasterSessionKeyNameId));
    }

    /* Compute MSKname. */
    if (omciCryptoHashCbFunc == NULL)
    {
        omciLog_error("crypto hash callback not registered; "
          "aborting MSKname computation");
        goto out1;
    }

    omciCryptoHashCbFunc(cryptoAlgo, &psk[0], inputMsgP,
      inputMsgLen, &result[0], sizeof(result));

    /* Truncate to the leftmost 128 bits. */
    omciUtl_printHash("ESC MSKname:    ", result, OMCI_ENTRY_SIZE_16);

    /*
     * Update MSKname. Do not update the ESC ME as this function is called
     * in the CRUD handler context.
     */
    if (memcpy_s(MasterSessionKeyName, sizeof(MasterSessionKeyName),
      result, sizeof(result)) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%zu, count=%zu",
          sizeof(MasterSessionKeyName), sizeof(result));
    }

out1:
    if (inputMsgP != NULL)
    {
        omciMem_free(inputMsgP);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_printMasterSessionKey
*  PURPOSE:   Print master session key (MSK).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      This function is for lab debugging only.
*****************************************************************************/
void rutMib_printMasterSessionKey(void)
{
#ifdef OMCI_SECDATA_DEBUG
    omciUtl_printHash("ESC MSK:        ", MasterSessionKey, ESC_PSK_ENTRY_SIZE);
#else
    omciPrintf("ESC MSK: <redacted>\n");
#endif /* OMCI_SECDATA_DEBUG */
}

/*****************************************************************************
*  FUNCTION:  rutMib_clearMasterSessionKey
*  PURPOSE:   Clear master session key (MSK).
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_clearMasterSessionKey(void)
{
    char *mskNameHexStr = NULL;

    /* Clear MSK. */
    memset(MasterSessionKey, 0x0, sizeof(MasterSessionKey));

    /* Clear MSKname. */
    memset(MasterSessionKeyName, 0x0, sizeof(MasterSessionKeyName));

    /* Convert to Hex string. */
    if (omciUtl_binaryBufToHexString(MasterSessionKeyName, OMCI_ENTRY_SIZE_16,
      &mskNameHexStr) != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString() failed");
    }
    else
    {
        (void)mibWrapper_setAttrValueOctetStr(MDMOID_ESC, 0,
          "masterSessionKeyName", mskNameHexStr, strlen(mskNameHexStr));
    }

    if (mskNameHexStr != NULL)
    {
        omciMem_free(mskNameHexStr);
    }
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMasterSessionKeyName
*  PURPOSE:   Get master session key (MSK) name.
*  PARAMETERS:
*      bufP - pointer to the buffer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_getMasterSessionKeyName(UINT8 **bufPP)
{
    *bufPP = MasterSessionKeyName;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMasterSessionKey
*  PURPOSE:   Get master session key (MSK).
*  PARAMETERS:
*      bufP - pointer to the buffer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_getMasterSessionKey(UINT8 **bufPP)
{
    *bufPP = MasterSessionKey;
}

/*****************************************************************************
*  FUNCTION:  fillOnuChallengeTableRandom
*  PURPOSE:   Fill OnuChallengeTable with cryptographically random bytes from
*             getrandom() and encode each row as a hex string.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CMSRET_SUCCESS on success, CMSRET_INTERNAL_ERROR on failure.
*  NOTES:
*      Compiled out when OMCI_ESC_DBG_FIXED_ONU_CHALLENGE is defined.
*****************************************************************************/
#ifndef OMCI_ESC_DBG_FIXED_ONU_CHALLENGE
static CmsRet fillOnuChallengeTableRandom(void)
{
    UINT8 rawBytes[ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    char *hexStr = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 i;

    for (i = 0; i < ESC_ONU_CHALLENGE_TABLE_SIZE; i++)
    {
        memset(rawBytes, 0, sizeof(rawBytes));
        if (getrandom(rawBytes, sizeof(rawBytes), 0) !=
          (ssize_t)sizeof(rawBytes))
        {
            omciLog_error("getrandom() failed at entry %u", i);
            ret = CMSRET_INTERNAL_ERROR;
            break;
        }

        if (omciUtl_binaryBufToHexString(rawBytes, sizeof(rawBytes),
          &hexStr) != CMSRET_SUCCESS)
        {
            omciLog_error("omciUtl_binaryBufToHexString() failed "
              "at entry %u", i);
            ret = CMSRET_INTERNAL_ERROR;
            break;
        }

        omciUtl_strncpy((char *)OnuChallengeTable[i], hexStr,
          sizeof(OnuChallengeTable[i]));
        omciMem_free(hexStr);
        hexStr = NULL;

#ifdef OMCI_SECDATA_DEBUG
        {
            char note[32] = {0};
            snprintf(note, sizeof(note), "ESC ONU_challenge[%u]: ", i);
            omciUtl_printHash(note, rawBytes, sizeof(rawBytes));
        }
#endif /* OMCI_SECDATA_DEBUG */
    }

    if (hexStr != NULL)
    {
        omciMem_free(hexStr);
    }

    return ret;
}
#endif /* !OMCI_ESC_DBG_FIXED_ONU_CHALLENGE */

/*****************************************************************************
*  FUNCTION:  rutMib_regenerateOnuChallengeTable
*  PURPOSE:   Generate a fresh ONU random challenge (per G.988 9.13.11) and
*             update the ONU_random_challenge_table attribute in the ESC ME.
*             Called at MIB init and each time OLTChallengeStatus transitions
*             from FALSE to TRUE so that every ESC session uses a unique
*             nonce.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      If the random fill fails the in-memory table is zeroed, the MIB table
*      is cleared, and the function returns without publishing. This safely
*      aborts the ESC session: getOltOnuChallenge() will subsequently detect
*      the empty or incomplete ONU challenge and refuse to compute ONU_result.
*      When OMCI_ESC_DBG_FIXED_ONU_CHALLENGE is defined the random fill is
*      skipped; the table retains its previous content (zero at first call).
*****************************************************************************/
void rutMib_regenerateOnuChallengeTable(void)
{
    char singleHexString[OMCI_ENTRY_SIZE_32 + 1] = {0};
    UINT32 i;

#ifndef OMCI_ESC_DBG_FIXED_ONU_CHALLENGE
    if (fillOnuChallengeTableRandom() != CMSRET_SUCCESS)
    {
        omciLog_error("fillOnuChallengeTableRandom() failed; "
          "zeroing ONU challenge table");
        memset(OnuChallengeTable, 0, sizeof(OnuChallengeTable));
        mibWrapper_clearAllTableAttrEntriesByOidMeId(MDMOID_ESC, 0,
          MDMOID_ONU_RANDOM_CHALLENGE_TABLE);
        return;
    }
#endif /* OMCI_ESC_DBG_FIXED_ONU_CHALLENGE */

    mibWrapper_clearAllTableAttrEntriesByOidMeId(MDMOID_ESC, 0,
      MDMOID_ONU_RANDOM_CHALLENGE_TABLE);

    for (i = 0; i < ESC_ONU_CHALLENGE_TABLE_SIZE; i++)
    {
        memset(&singleHexString, 0x0, sizeof(singleHexString));
        omciUtl_strncpy(singleHexString, (char *)OnuChallengeTable[i],
          OMCI_ENTRY_SIZE_32 + 1);
        mibWrapper_setSingleTableEntryByOidMeId(MDMOID_ESC, 0,
          MDMOID_ONU_RANDOM_CHALLENGE_TABLE, OMCI_ENTRY_ACTION_ADD,
          singleHexString, OMCI_ENTRY_SIZE_32, 0, 0);
    }
}

/*****************************************************************************
*  FUNCTION:  initESCObjTables
*  PURPOSE:   Initialize the ESC ME instance.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static void initESCObjTables(void)
{
    char singleHexString[OMCI_ENTRY_SIZE_32 + 1] = {0};
    UINT32 entryNum = 0;
    UINT32 i = 0;

    /* Clean up table entries. */
    mibWrapper_clearAllTableAttrEntriesByOidMeId(MDMOID_ESC, 0,
      MDMOID_ONU_AUTH_RESULT_TABLE);

    mibWrapper_clearAllTableAttrEntriesByOidMeId(MDMOID_ESC, 0,
      MDMOID_OLT_RANDOM_CHALLENGE_TABLE);

    /* Initialize ONU authentication result table. */
    entryNum = ESC_ONU_RESULT_TABLE_SIZE;
    for (i = 0; i < entryNum; i++)
    {
        memset(&singleHexString, 0x0, sizeof(singleHexString));
        omciUtl_strncpy(singleHexString, (char*)OnuResultTable[i],
          OMCI_ENTRY_SIZE_32 + 1);

        /* Always add entry to the existing result. */
        mibWrapper_setSingleTableEntryByOidMeId(MDMOID_ESC, 0,
          MDMOID_ONU_AUTH_RESULT_TABLE, OMCI_ENTRY_ACTION_ADD,
          singleHexString, OMCI_ENTRY_SIZE_32, 0, 0);
    }

    /* Generate fresh ONU random challenge and populate the MIB table. */
    rutMib_regenerateOnuChallengeTable();
}

/*****************************************************************************
*  FUNCTION:  initESCObjParams
*  PURPOSE:   Initialize the ESC ME instance in the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initESCObjParams(void)
{
    InstanceInfo ii;
    ESCObject *escObjP = NULL;

    if (mibWrapper_getObjByOidMeId(MDMOID_ESC, 0, (void**)&escObjP, &ii)
      != TRUE)
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ESC, 0);
        return;
    }

    /*
     * Set the default values of the parameters. Table attributes are set
     * in initESCObjTables().
     */
    omciMem_freeAndNullPtr(escObjP->OLTCryptoCapabilities);
    omciMem_strrep(escObjP->OLTCryptoCapabilities,
      "00000000000000000000000000000000");

    omciMem_freeAndNullPtr(escObjP->masterSessionKeyName);
    omciMem_strrep(escObjP->masterSessionKeyName,
      "00000000000000000000000000000000");

    escObjP->OLTChallengeStatus = FALSE;
    escObjP->ONUSelectedCryptoCapabilities = 0x1; /* AES-CMAC-128 */
    escObjP->OLTResultStatus = FALSE;
    escObjP->ONUAuthStatus = 0;
    escObjP->effectiveKeyLength = ONU_PSK_LEN * 8;

    mibWrapper_setObjNoRclCb(&ii, escObjP);

    mibWrapper_checkAndFreeObj(escObjP);
}

/*****************************************************************************
*  FUNCTION:  getEscOltTableRow
*  PURPOSE:   Convert an ESC OLT table entry into binary buffer and place it
*             at the appropriate row offset.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      padP - pointer to the scratchpad context.
*      maxRowNum - maximum valid 1-based row number.
*      tableDesc - table description string for logging.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      Entry format: 1-byte row number followed by 16-byte data.
*****************************************************************************/
static UBOOL8 getEscOltTableRow(void *meObjP, OmciEscTravBuf *padP,
  UINT32 maxRowNum, const char *tableDesc)
{
    UINT8 *entryP = NULL;
    UINT32 entryLen = 0;
    char *hexStrP = (meObjP != NULL) ?
      ((CommonTableObject*)meObjP)->entry : NULL;
    const char *desc = (tableDesc != NULL) ? tableDesc : "ESC table";
    UINT32 rowNum = 0;
    UINT32 rowDataLen = 0;
    UINT32 rowOffset = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((padP == NULL) || (maxRowNum == 0) || (maxRowNum > 32))
    {
        omciLog_error("Invalid arguments for %s: padP=%p, maxRowNum=%u",
          desc, padP, maxRowNum);
        if (padP != NULL)
        {
            padP->hasError = TRUE;
        }
        return FALSE;
    }

    if (hexStrP == NULL)
    {
        omciLog_error("NULL entry in %s table", desc);
        padP->hasError = TRUE;
        return FALSE;
    }

    ret = omciUtl_hexStringToBinaryBuf(hexStrP, &entryP, &entryLen);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_hexStringToBinaryBuf() failed for %s",
          desc);
        padP->hasError = TRUE;
        return FALSE;
    }

    if ((entryLen != ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE) ||
      (entryP == NULL) || (entryP[0] < 1) || (entryP[0] > maxRowNum))
    {
        omciLog_error("Invalid %s entry size (expected=%d, actual=%d) "
          "or row num %d (valid 1..%u)",
          desc, ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE, entryLen,
          (entryP != NULL) ? entryP[0] : 0, maxRowNum);
        goto error;
    }

    rowNum = (UINT32)entryP[0];
    rowDataLen = entryLen - 1;
    rowOffset = (rowNum - 1) * rowDataLen;

    if ((rowOffset + rowDataLen) > padP->bufCapacity)
    {
        omciLog_error("%s row %u exceeds buffer capacity %u",
          desc, rowNum, padP->bufCapacity);
        goto error;
    }

    if (padP->bufP == NULL)
    {
        omciLog_error("NULL bufP for %s", desc);
        goto error;
    }

    /*
     * First byte is 1-based row number -- place by row,
     * don't assume MIB-traversal order matches the OLT's Set-table order.
     */
    if (memcpy_s(&(padP->bufP[rowOffset]), padP->bufCapacity - rowOffset,
      &entryP[1], rowDataLen) != 0)
    {
        omciLog_error("memcpy_s() failed for %s row %u", desc, rowNum);
        goto error;
    }

    padP->rowsSeenMask |= (1u << (rowNum - 1));
    if (rowNum > padP->maxRowSeen)
    {
        padP->maxRowSeen = rowNum;
    }

    omciMem_freeAndNullPtr(entryP);
    return TRUE;

error:
    omciMem_freeAndNullPtr(entryP);
    padP->hasError = TRUE;
    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  isEscOltTableComplete
*  PURPOSE:   Validate that an ESC OLT table has no errors, has at least one
*             row, and contains a contiguous 1..N row sequence.
*  PARAMETERS:
*      padP - pointer to the scratchpad context.
*      tableDesc - table description string for logging.
*      totalLenP - output pointer to receive total reassembled data length.
*  RETURNS:
*      TRUE if complete and valid, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isEscOltTableComplete(const OmciEscTravBuf *padP,
  const char *tableDesc, UINT32 *totalLenP)
{
    UINT32 expectedMask;
    const char *desc = (tableDesc != NULL) ? tableDesc : "ESC table";

    if ((padP == NULL) || (padP->hasError == TRUE) || (padP->maxRowSeen == 0))
    {
        omciLog_error("%s missing or invalid: hasError=%d, maxRowSeen=%u",
          desc, (padP != NULL) ? padP->hasError : -1,
          (padP != NULL) ? padP->maxRowSeen : 0);
        return FALSE;
    }

    expectedMask = (padP->maxRowSeen >= 32) ? 0xFFFFFFFFu :
      ((1u << padP->maxRowSeen) - 1u);
    if (padP->rowsSeenMask != expectedMask)
    {
        omciLog_error("Incomplete %s table: maxRow=%u, seenMask=0x%x, "
          "expectedMask=0x%x", desc, padP->maxRowSeen,
          padP->rowsSeenMask, expectedMask);
        return FALSE;
    }

    if (totalLenP != NULL)
    {
        *totalLenP = padP->maxRowSeen *
          (ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE - 1);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  getOltChallenge
*  PURPOSE:   Convert an OLT challenge table entry into binary buffer.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getOltChallenge(void *meObjP, void *ctxP)
{
    return getEscOltTableRow(meObjP, (OmciEscTravBuf*)ctxP,
      ESC_OLT_CHALLENGE_TABLE_SIZE_MAX, "OLT challenge");
}

/*****************************************************************************
*  FUNCTION:  getOnuChallenge
*  PURPOSE:   Convert a table entry into binary buffer.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getOnuChallenge(void *meObjP, void *ctxP)
{
    UINT8 *entryP = NULL;
    UINT32 entryLen = 0;
    char *hexStrP = (meObjP != NULL) ?
      ((CommonTableObject*)meObjP)->entry : NULL;
    OmciTravBuf *padP = (OmciTravBuf*)ctxP;
    CmsRet ret = CMSRET_SUCCESS;

    if (padP == NULL)
    {
        omciLog_error("NULL padP in ONU challenge");
        return FALSE;
    }

    if (hexStrP != NULL)
    {
        ret = omciUtl_hexStringToBinaryBuf(hexStrP, &entryP, &entryLen);
        if (ret == CMSRET_SUCCESS)
        {
            if (entryLen == ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE)
            {
                if ((padP->len + entryLen) <=
                  ((UINT32)ESC_ONU_CHALLENGE_TABLE_SIZE *
                  ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE))
                {
                    (void)memcpy_s(&(padP->bufP[padP->len]), entryLen,
                      entryP, entryLen);
                    padP->len += entryLen;
                }
                else
                {
                    omciLog_error("ONU challenge table exceeds maximum size");
                    ret = CMSRET_INTERNAL_ERROR;
                }
            }
            else
            {
                omciLog_error("Invalid challenge entry size, "
                  "expected=%d, actual=%d",
                  ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE, entryLen);
                ret = CMSRET_INTERNAL_ERROR;
            }
        }
        else
        {
            ret = CMSRET_INTERNAL_ERROR;
            omciLog_error("omciUtl_hexStringToBinaryBuf() failed");
        }
        omciMem_freeAndNullPtr(entryP);
    }
    else
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("NULL entry in ONU random challenge table");
    }

    return (ret == CMSRET_SUCCESS) ? TRUE : FALSE;
}

/*****************************************************************************
*  FUNCTION:  getOltOnuChallenge
*  PURPOSE:   Get the OLT_challenge and ONU_challenge in octets.
*  PARAMETERS:
*      oltChallengeP - OLT_challenge in octets.
*      oltChallengeLenP - OLT_challenge length.
*      onuChallenge - ONU_challenge in octets.
*      onuChallengeLen - ONU_challenge length.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getOltOnuChallenge(UINT8 *oltChallengeP, UINT32 *oltChallengeLenP,
  UINT8 *onuChallengeP, UINT32 *onuChallengeLenP)
{
    OmciEscTravBuf padOlt = {0};
    OmciTravBuf padOnu = {0};

    padOlt.bufP = oltChallengeP;
    padOlt.bufCapacity = (UINT32)ESC_OLT_CHALLENGE_TABLE_SIZE_MAX *
      (ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE - 1);
    mibWrapper_traverseTableAttrEntryByOidMeId(MDMOID_ESC, 0,
      MDMOID_OLT_RANDOM_CHALLENGE_TABLE,
      NULL, getOltChallenge, &padOlt);

    if (isEscOltTableComplete(&padOlt, "OLT challenge", oltChallengeLenP)
      != TRUE)
    {
        return CMSRET_INTERNAL_ERROR;
    }

    padOnu.len = 0;
    padOnu.bufP = onuChallengeP;
    mibWrapper_traverseTableAttrEntryByOidMeId(MDMOID_ESC, 0,
      MDMOID_ONU_RANDOM_CHALLENGE_TABLE,
      NULL, getOnuChallenge, &padOnu);
    *onuChallengeLenP = padOnu.len;

    if (*onuChallengeLenP != ((UINT32)ESC_ONU_CHALLENGE_TABLE_SIZE *
      ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE))
    {
        omciLog_error("Invalid or incomplete ONU challenge table: "
          "onuLen=%u (expected %u)", *onuChallengeLenP,
          (UINT32)ESC_ONU_CHALLENGE_TABLE_SIZE *
          ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE);
        return CMSRET_INTERNAL_ERROR;
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  getOltAuthResult
*  PURPOSE:   Convert an OLT auth result table entry into binary buffer.
*  PARAMETERS:
*      meObjP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      Entry format: 1-byte row number followed by 16-byte result data.
*****************************************************************************/
static UBOOL8 getOltAuthResult(void *meObjP, void *ctxP)
{
    return getEscOltTableRow(meObjP, (OmciEscTravBuf*)ctxP,
      ESC_ONU_RESULT_TABLE_SIZE, "OLT auth result");
}

/*****************************************************************************
*  FUNCTION:  getLocalSerialNum
*  PURPOSE:   Return the ONU serial number from the ONU-G MIB ME. The result
*             is cached after the first successful read because the serial
*             number is provisioned once during MIB initialisation and never
*             changes.
*  PARAMETERS:
*      snBufP - OMCI_SERIAL_NUM_LEN-byte buffer to receive the binary serial
*        number.
*  RETURNS:
*      CMSRET_SUCCESS, or CMSRET_INTERNAL_ERROR on MIB lookup/decode failure.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getLocalSerialNum(UINT8 *snBufP)
{
    if (serialNumCached == FALSE)
    {
        char *hexStrP = NULL;
        UINT32 hexStrLen = 0;
        UINT8 *binBufP = NULL;
        UINT32 binBufLen = 0;
        CmsRet ret;

        ret = mibWrapper_getAttrValueOctetStr(MDMOID_ONU_G, 0,
          "serialNumber", &hexStrP, &hexStrLen);
        if (ret != CMSRET_SUCCESS || hexStrP == NULL)
        {
            omciLog_error("mibWrapper_getAttrValueOctetStr(serialNumber) failed");
            return CMSRET_INTERNAL_ERROR;
        }

        ret = omciUtl_hexStringToBinaryBuf(hexStrP, &binBufP, &binBufLen);
        omciMem_freeAndNullPtr(hexStrP);
        if (ret != CMSRET_SUCCESS || binBufP == NULL)
        {
            omciLog_error("omciUtl_hexStringToBinaryBuf() failed");
            return CMSRET_INTERNAL_ERROR;
        }

        if (binBufLen != OMCI_SERIAL_NUM_LEN)
        {
            omciLog_error("ONU-G serialNum wrong length "
              "(%u, expected %u)", binBufLen, OMCI_SERIAL_NUM_LEN);
            omciMem_freeAndNullPtr(binBufP);
            return CMSRET_INTERNAL_ERROR;
        }

        if (memcpy_s(cachedSerialNum, sizeof(cachedSerialNum),
          binBufP, OMCI_SERIAL_NUM_LEN) != 0)
        {
            omciLog_error("memcpy_s() failed for cachedSerialNum");
            omciMem_freeAndNullPtr(binBufP);
            return CMSRET_INTERNAL_ERROR;
        }

        omciMem_freeAndNullPtr(binBufP);
        serialNumCached = TRUE;

        {
            char snStr[13] = {0}; /* 4 chars + 8 hex digits + NUL. */

            /*
             * Format: 4 ASCII vendor-ID chars followed by 8 lowercase
             * hex digits, e.g. "BRCM01234567".
             */
            snprintf(snStr, sizeof(snStr), "%c%c%c%c%02x%02x%02x%02x",
              (UINT8)cachedSerialNum[0], (UINT8)cachedSerialNum[1],
              (UINT8)cachedSerialNum[2], (UINT8)cachedSerialNum[3],
              (UINT8)cachedSerialNum[4], (UINT8)cachedSerialNum[5],
              (UINT8)cachedSerialNum[6], (UINT8)cachedSerialNum[7]);
            omciLog_error("ONU-G serialNum: %s", snStr);
        }
    }

    if (memcpy_s(snBufP, OMCI_SERIAL_NUM_LEN,
      cachedSerialNum, OMCI_SERIAL_NUM_LEN) != 0)
    {
        omciLog_error("memcpy_s() failed for snBufP");
        return CMSRET_INTERNAL_ERROR;
    }
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  rutMib_verifyOltAuthenticationResult
*  PURPOSE:   Verify the OLT_result received from the OLT against the locally
*             computed expected value (G.988 9.13.11).
*             OLT_result = SelectedHashFunction (PSK,
*             (ONU_selected_crypto_capabilities | ONU_challenge |
*             OLT_challenge | ONU_serial_number)), where "|" denotes
*             concatenation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE if OLT result matches the expected value, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutMib_verifyOltAuthenticationResult(void)
{
    UINT8 psk[ONU_PSK_LEN] = {0};
    UINT8 onuSelectedCap = 0;
    UINT8 oltChallenge[ESC_OLT_CHALLENGE_TABLE_SIZE_MAX *
      ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT8 onuChallenge[ESC_ONU_CHALLENGE_TABLE_SIZE *
      ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE] = {0};
    UINT32 oltChallengeLen = 0;
    UINT32 onuChallengeLen = 0;
    UINT8 *inputMsgP = NULL;
    UINT32 inputMsgLen;
    UINT8 computed[ONU_PSK_LEN] = {0};
    UINT8 received[ONU_PSK_LEN] = {0};
    UINT32 bufOffset = 0;
    UINT8 serialNum[OMCI_SERIAL_NUM_LEN] = {0};
    OmciEscTravBuf pad = {0};
    UBOOL8 result = FALSE;

    if (omciCfg_getPsk(&psk[0]) != CMSRET_SUCCESS)
    {
        omciLog_error("omciCfg_getPsk() failed");
        goto out1;
    }

    onuSelectedCap = (UINT8)rutMib_getAttrValueInt(MDMOID_ESC, 0,
      "ONUSelectedCryptoCapabilities");

    if (getOltOnuChallenge(oltChallenge, &oltChallengeLen,
      onuChallenge, &onuChallengeLen) != CMSRET_SUCCESS)
    {
        omciLog_error("getOltOnuChallenge() failed");
        goto out1;
    }

    if (getLocalSerialNum(serialNum) != CMSRET_SUCCESS)
    {
        omciLog_error("getLocalSerialNum() failed");
        goto out1;
    }

    /* ONU_selected_caps(1) || ONU_challenge || OLT_challenge || ONU_serial(8). */
    inputMsgLen = 1 + onuChallengeLen + oltChallengeLen + OMCI_SERIAL_NUM_LEN;
    inputMsgP = omciMem_alloc(inputMsgLen);
    if (inputMsgP == NULL)
    {
        omciLog_error("omciMem_alloc() failed, size=%d", inputMsgLen);
        goto out1;
    }

    bufOffset = 0;
    inputMsgP[bufOffset] = onuSelectedCap;
    bufOffset++;

    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      onuChallenge, onuChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, onuChallengeLen=%u",
          (inputMsgLen - bufOffset), onuChallengeLen);
        goto out2;
    }
    bufOffset += onuChallengeLen;

    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      oltChallenge, oltChallengeLen) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, oltChallengeLen=%u",
          (inputMsgLen - bufOffset), oltChallengeLen);
        goto out2;
    }
    bufOffset += oltChallengeLen;

    if (memcpy_s(&inputMsgP[bufOffset], (inputMsgLen - bufOffset),
      serialNum, OMCI_SERIAL_NUM_LEN) != 0)
    {
        omciLog_error("memcpy_s() failed, dsz=%u, serialNumLen=%u",
          (inputMsgLen - bufOffset), OMCI_SERIAL_NUM_LEN);
        goto out2;
    }

    if (omciCryptoHashCbFunc == NULL)
    {
        omciLog_error("crypto hash callback not registered; "
          "OLT auth result verification cannot proceed");
        goto out2;
    }

    omciCryptoHashCbFunc(cryptoAlgo, &psk[0], inputMsgP,
      inputMsgLen, &computed[0], sizeof(computed));

    omciUtl_printHash("ESC OLT_result (computed): ", computed, ONU_PSK_LEN);

    /* Read the received OLT result. */
    pad.bufP = received;
    pad.bufCapacity = sizeof(received);
    mibWrapper_traverseTableAttrEntryByOidMeId(MDMOID_ESC, 0,
      MDMOID_OLT_AUTH_RESULT_TABLE, NULL, getOltAuthResult, &pad);

    if (isEscOltTableComplete(&pad, "OLT auth result", &pad.len) != TRUE)
    {
        goto out2;
    }

    if (pad.len != ONU_PSK_LEN)
    {
        omciLog_error("OLT auth result wrong length (%u, expected %u)",
          pad.len, (UINT32)ONU_PSK_LEN);
        goto out2;
    }

    result = (memcmp(computed, received, ONU_PSK_LEN) == 0) ? TRUE : FALSE;
    if (result == FALSE)
    {
        omciLog_error("OLT authentication result mismatch");
    }

out2:
    omciMem_free(inputMsgP);
out1:
    return result;
}
