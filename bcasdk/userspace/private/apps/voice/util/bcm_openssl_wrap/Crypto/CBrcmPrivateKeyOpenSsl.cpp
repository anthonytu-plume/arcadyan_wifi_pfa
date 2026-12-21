/*
 * <:copyright-BRCM:2024:proprietary:voice
 * 
 *    Copyright (c) 2024 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */

//==============================================================================
//====  INCLUDE FILES  =========================================================
//==============================================================================
#include "Cap/CBlob.h"
#include "Crypto/CPrivateKey.h"
//#include "Crypto/IPassPhrase.h"
#include "Crypto/MxTraceCrypto.h"

#include "CBrcmPrivateKeyOpenSsl.h"

extern "C"
{
}

MX_NAMESPACE_START(MXD_GNS)

//==============================================================================
//====  STATIC MEMBERS INITIALIZATION  =========================================
//==============================================================================

//==============================================================================
//====  CONSTRUCTORS/DESTRUCTORS/OPERATORS  ====================================
//==============================================================================
CBrcmPrivateKeyOpenSsl::CBrcmPrivateKeyOpenSsl()
{
}

CBrcmPrivateKeyOpenSsl::CBrcmPrivateKeyOpenSsl(IN const CBrcmPrivateKeyOpenSsl* pKey)
:   CPrivateKeyOpenSsl(pKey)
{
}

CBrcmPrivateKeyOpenSsl::CBrcmPrivateKeyOpenSsl(IN const CBrcmPrivateKeyOpenSsl& rKey)
:   CPrivateKeyOpenSsl(rKey)
{
}

bool CBrcmPrivateKeyOpenSsl::operator==(IN const CBrcmPrivateKeyOpenSsl& rKey) const
{
    MX_TRACE6(0,
              &g_stFrameworkCrypto,
              "CBrcmPrivateKeyOpenSsl(%p)::operator==(%p)",
              this,
              &rKey);

    mxt_result res = resS_OK;
    CBlob blobKey1;
    CBlob blobKey2;

    Enter();
    /**/
    /**/    if (m_pEvpPKey == NULL      ||
    /**/        rKey.m_pEvpPKey == NULL ||
#if OPENSSL_VERSION_NUMBER > 0x30000000L
    /**/    EVP_PKEY_get_id((EVP_PKEY *)m_pEvpPKey) != EVP_PKEY_get_id((EVP_PKEY *)rKey.m_pEvpPKey))
#else
    /**/    EVP_PKEY_id((EVP_PKEY *)m_pEvpPKey) != EVP_PKEY_id((EVP_PKEY *)rKey.m_pEvpPKey))
#endif
    /**/    {
    /**/        MX_TRACE2(0,
    /**/                  &g_stFrameworkCrypto,
    /**/                  "CPrivateKeyOpenSsl(%p)::operator==-Invalid key or key type.",
    /**/                  this);
    /**/
    /**/        res = resFE_FAIL;
    /**/    }
    /**/
    /**/    if (MX_RIS_S(res))
    /**/    {
    /**/        res = rKey.StoreDer(&blobKey1);
    /**/        res = MX_RGET_WORST_OF(res, StoreDer(&blobKey2));
    /**/    }
    /**/
    Exit();

    bool bResult = MX_RIS_S(res) && (blobKey1 == blobKey2);

    return bResult;
}

mxt_result CBrcmPrivateKeyOpenSsl::GetAlgorithm(OUT EAlgorithm* peAlgorithm) const
{
    if (peAlgorithm == NULL)
    {
        MX_TRACE2(0,
                  &g_stFrameworkCrypto,
                  "CBrcmPrivateKeyOpenSsl(%p)::GetAlgorithm-Invalid argument.",
                  this);

        return resFE_INVALID_ARGUMENT;
    }

    mxt_result res = resS_OK;
    int nType = 0;

    Enter();
    /**/
    /**/    if (m_pEvpPKey == NULL)
    /**/    {
    /**/        MX_TRACE2(0,
    /**/                  &g_stFrameworkCrypto,
    /**/                  "CBrcmPrivateKeyOpenSsl(%p)::GetAlgorithm-Invalid state.",
    /**/                  this);
    /**/
    /**/        res = resFE_INVALID_STATE;
    /**/    }
    /**/    else
    /**/    {
#if OPENSSL_VERSION_NUMBER > 0x30000000L
    /**/        nType = EVP_PKEY_type(EVP_PKEY_get_id((EVP_PKEY *)m_pEvpPKey));
#else
    /**/        nType = EVP_PKEY_type(EVP_PKEY_id((EVP_PKEY *)m_pEvpPKey));
#endif
    /**/    }
    /**/
    Exit();

    if (MX_RIS_S(res))
    {
        switch (nType)
        {
            case EVP_PKEY_DSA:
            {
                *peAlgorithm = eALGORITHM_DSA;
                break;
            }
            case EVP_PKEY_RSA:
            {
                *peAlgorithm = eALGORITHM_RSA;
                break;
            }
            default:
            {
                *peAlgorithm = eALGORITHM_UNKNOWN;
                break;
            }
        }
    }

    return res;
}

//==============================================================================
//====  MESSAGING METHODS  =====================================================
//==============================================================================

//==============================================================================
//====  Interfacexxxx METHODS  =================================================
//==============================================================================

//==============================================================================
//====  PROTECTED METHODS  =====================================================
//==============================================================================

//==============================================================================
//====  HELPER AND PRIVATE METHODS  ============================================
//==============================================================================
int CBrcmPrivateKeyOpenSsl::pem_password_cb(char *buf,
                                        int size,
                                        int rwflag,
                                        void *userdata)
{
    return CPrivateKeyOpenSsl::pem_password_cb(buf, size, rwflag, userdata);
}

//==============================================================================
//====  MECHANISM METHODS  =====================================================
//==============================================================================

//==============================================================================
//====  DIAGNOSTIC METHODS  ====================================================
//==============================================================================

MX_NAMESPACE_END(MXD_GNS)
