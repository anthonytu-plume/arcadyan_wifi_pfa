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

#ifndef _RUT_MIB_MISC_H_
#define _RUT_MIB_MISC_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omcicust_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define ESC_PSK_ENTRY_SIZE ONU_PSK_LEN
#define ESC_OLT_RANDOM_CHALLENGE_ENTRY_SIZE 17
#define ESC_ONU_RANDOM_CHALLENGE_ENTRY_SIZE 16


/* ---- Macro API definitions --------------------------------------------- */

/* 0: Indeterminate. */
#define rutMib_invalidateESCMeOnuAuthStatus() \
  (void)mibWrapper_setAttrValueInt(MDMOID_ESC, 0, "ONUAuthStatus", 0)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void rutMib_initEscObj(void);
void rutMib_registerOmciCryptoHashAlgoCbFunc(OMCI_CRYPTO_HASH_CALLBACK cbFuncP);
void rutMib_registerSendAvcCb(OMCI_SEND_AVC_CALLBACK cbFuncP);
void rutMib_sendAvc(UINT16 oid, UINT16 meId, UINT8 attrNum, ...);
void rutMib_getMasterSessionKeyName(UINT8 **bufPP);
void rutMib_regenerateOnuChallengeTable(void);
void rutMib_computeOnuAuthenticationResult(void);
UBOOL8 rutMib_verifyOltAuthenticationResult(void);
void rutMib_computeMasterSessionKey(void);
void rutMib_computeMasterSessionKeyName(void);
void rutMib_printMasterSessionKey(void);
void rutMib_clearMasterSessionKey(void);
void rutMib_getMasterSessionKey(UINT8 **bufPP);


#endif /* _RUT_MIB_MISC_H_ */
