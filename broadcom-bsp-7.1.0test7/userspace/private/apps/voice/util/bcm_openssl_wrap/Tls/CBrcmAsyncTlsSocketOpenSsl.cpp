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
#include "CBrcmAsyncTlsSocketOpenSsl.h"

#include "Tls/MxTraceTls.h"
#include "Tls/CTlsContext.h"
#include "Tls/EComCLSID.h"

MX_NAMESPACE_START(MXD_GNS)

//==============================================================================
//====  STATIC MEMBERS INITIALIZATION  =========================================
//==============================================================================

//==============================================================================
//====  CONSTANTS + DEFINES  ===================================================
//==============================================================================

//==============================================================================
//====  GLOBAL FUNCTIONS  ======================================================
//==============================================================================

mxt_result InitializeCBrcmAsyncTlsSocket()
{
    return RegisterECom(CLSID_CAsyncTlsSocket,
                        CBrcmAsyncTlsSocket::CreateInstance);
}

void FinalizeCBrcmAsyncTlsSocket()
{
    UnregisterECom(CLSID_CAsyncTlsSocket);
}

//==============================================================================
//====  STATIC METHODS  ========================================================
//==============================================================================

mxt_result CBrcmAsyncTlsSocket::CreateInstance(IN IEComUnknown* pOuterIEComUnknown,
                                           OUT CEComUnknown** ppCEComUnknown)
{
    mxt_result res = resS_OK;

    *ppCEComUnknown = MX_NEW(CBrcmAsyncTlsSocket)(pOuterIEComUnknown);

    if (*ppCEComUnknown == NULL)
    {
        res = resFE_OUT_OF_MEMORY;
        MX_TRACE2(0,
                  &g_stFrameworkTlsCAsyncTlsSocket,
                  "CBrcmAsyncTlsSocket(static)::CreateInstance-ERROR: (%x) \"%s\"",
                  res,
                  MX_RGET_MSG_STR(res));
    }

    return res;
}

//==============================================================================
//====  CONSTRUCTORS/DESTRUCTORS/OPERATORS  ====================================
//==============================================================================
CBrcmAsyncTlsSocket::CBrcmAsyncTlsSocket(IN IEComUnknown* pOuterIEComUnknown)
:   CAsyncTlsSocket(pOuterIEComUnknown)
{
}

CCertificateChain* GO CBrcmAsyncTlsSocket::GetPeerCertificateChain()
{
    mxt_result res = resS_OK;
    CCertificateChain* pPeerCertificateChain = NULL;

    // Must NOT free the X509 stack. The function does not
    // increase the object reference internally.
    STACK_OF(X509)* pStackOfX509 = SSL_get_peer_cert_chain(m_pSsl);

    if (m_eTlsIdentity == eTLS_IDENTITY_CLIENT)
    {
        pPeerCertificateChain = MX_NEW(CCertificateChain);
        res = pPeerCertificateChain->Set((const void *)pStackOfX509);
    }
    else if (m_eTlsIdentity == eTLS_IDENTITY_SERVER)
    {
        // Must free the X509 object. The function increase the
        // object reference internally.

#if OPENSSL_VERSION_NUMBER > 0x30000000L
        X509* pX509 = SSL_get1_peer_certificate(m_pSsl);
#else
        X509* pX509 = SSL_get_peer_certificate(m_pSsl);
#endif

        pPeerCertificateChain = MX_NEW(CCertificateChain);

        res = pPeerCertificateChain->Set((const void *)pStackOfX509, (void *)pX509);

        X509_free(pX509);
        pX509 = NULL;
    }

    if (MX_RIS_F(res))
    {
        // Return a NULL pointer if certificate chain is invalid.
        MX_DELETE(pPeerCertificateChain);
        pPeerCertificateChain = NULL;

        MX_TRACE2(0,
                  &g_stFrameworkTlsCAsyncTlsSocket,
                  "CBrcmAsyncTlsSocket(%p)::GetPeerCertificateChain-ERROR: invalid certificate chain.",
                  this);
    }

    return pPeerCertificateChain;
}
MX_NAMESPACE_END(MXD_GNS)
