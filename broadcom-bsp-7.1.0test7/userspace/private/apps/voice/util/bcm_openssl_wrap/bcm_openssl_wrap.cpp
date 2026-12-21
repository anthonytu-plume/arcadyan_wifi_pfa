/*
* <:copyright-BRCM:2023:proprietary:voice
* 
*    Copyright (c) 2023 Broadcom 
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

/*
 *  This wrapper implements an intermediate layer through which OpenSSL functions are called from SIP stack.
 *   This layer is needed to avoid building a SIP stack binary (which is shipped to customer) that is tied to
 *   a particular version of OpenSSL by making direct calls to OpenSSL API of a particular version. In this
 *   case, the SIP stack binary becomes tied to that particular version of OpenSSL, and does not work if
 *   the build uses a different OpenSSL version.
 */
#include "bcm_openssl_wrap.h"
#include "openssl/evp.h"
#include "openssl/rand.h"

#include "openssl/aes.h"
#include "openssl/modes.h" 
#include "openssl/sha.h"
#include "openssl/hmac.h"
#include "openssl/err.h"
#include "openssl/pem.h"
#include "openssl/pkcs12.h"
#include "openssl/asn1.h"

void bcm_CCrypto_OpenSSL_init(unsigned long (*getThreadId)(void), void (*mutexHandler)(int, int, const char *, int))
{
    CRYPTO_set_id_callback(getThreadId);
    CRYPTO_set_locking_callback(mutexHandler);

    // Adds all ciphers and digest to the internal OpenSSL digest table.
    OpenSSL_add_all_algorithms();
}

void bcm_CCrypto_OpenSSL_final(void)
{
    // Removes ciphers and digests from the internal OpenSSL digest
    // table.
    EVP_cleanup();

    CRYPTO_set_id_callback(NULL);
    CRYPTO_set_locking_callback(NULL);
}

