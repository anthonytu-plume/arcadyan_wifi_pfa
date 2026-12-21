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
 *
 *  Essentially, the wrapper calls OpenSSL API functions from the corresponding wrapper functions, that 
 *   have the same names as OpenSSL API but with the bcm_ prefix. Where required, the build checks 
 *   openSSL version and calls appropriate function from either OpenSSL v1 or OpenSSL v3 API
 *
 *  Note that the wrapper only wraps the function calls, and uses the OpenSSLv3 data types which are essentially
 *   the same as v1. If the data types diverge between OpenSSL versions, the wrapper will need to account for that.
 *   At the moment, since data types are essentially the same, a decision was made to only wrap the functions (not 
 *   data types) in the interest of reducing the required effort
 */

#ifndef _BCM_OPENSSL_WRAP_H
#define _BCM_OPENSSL_WRAP_H

#include "openssl/x509v3.h"
#include "openssl/ssl.h"

/* Crypto initialization wrapper */
void bcm_CCrypto_OpenSSL_init(unsigned long (*getThreadId)(void), void (*mutexHandler)(int, int, const char *, int));
void bcm_CCrypto_OpenSSL_final(void);

#endif /* _BCM_OPENSSL_WRAP_H */

