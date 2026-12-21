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
 * Resolver portability shim: glibc vs musl libc
 * ----------------------------------------------
 * glibc exposes a non-portable, reentrant family of resolver routines whose
 * names end with `_n` (res_ninit / res_nclose / res_nquery / ...). They take
 * an explicit `res_state` (caller-owned `struct __res_state *`) so that a
 * single thread can hold several independent resolver contexts.
 *
 * musl libc never implemented the `_n` family. Instead its <resolv.h> only
 * provides the historical BSD/POSIX entry points (res_init, res_query, ...)
 * which operate on a per-thread state stored in TLS via __res_state(). That
 * makes the non-`n` variants implicitly reentrant on musl, but you cannot
 * have more than one resolver context per thread.
 *
 * `_GNU_SOURCE` is required on glibc to make the `_n` prototypes visible in
 * <resolv.h>. On musl it is harmless (musl folds _GNU_SOURCE into a superset
 * of _BSD_SOURCE/_DEFAULT_SOURCE that keeps the legacy resolver API exposed).
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <resolv.h>

/*
 * bcm_res_ninit
 *   glibc : res_ninit(res_state)  - allocates and initialises the caller's
 *           res_state, including the qhook/rhook fields and per-context
 *           name-server list parsed from /etc/resolv.conf.
 *   musl  : no res_ninit(). Fallback to the POSIX res_init(), which (re)reads
 *           /etc/resolv.conf into the thread-local TLS state. The caller's
 *           buffer is left untouched - on musl `arg1` is meaningless.
 */
int bcm_res_ninit(void *arg1)
{
#if !defined(__GLIBC__)
   (void)arg1;
   return res_init();
#else
   return res_ninit((res_state)arg1);
#endif
}

/*
 * bcm_res_nclose
 *   glibc : res_nclose(res_state)  - closes any open resolver sockets and
 *           frees IPv6 / dynamic fields stashed inside the caller's struct.
 *   musl  : no res_nclose(). musl's resolver opens a UDP socket per query
 *           and closes it on return, and the TLS state itself is freed at
 *           thread exit, so an explicit per-context tear-down is not needed.
 *           Implemented as a no-op.
 *
 * Note: the original code wrote `return res_nclose(...)` in a void function.
 * That compiles on glibc (C99 allows `return void_expr;` in a void function)
 * but breaks on musl, where the missing prototype makes the compiler assume
 * `int res_nclose(...)` and -Werror=return-type fires.
 */
void bcm_res_nclose(void *arg1)
{
#if !defined(__GLIBC__)
   (void)arg1;
#else
   res_nclose((res_state)arg1);
#endif
}

/*
 * bcm_res_nquery
 *   glibc : res_nquery(res_state, dname, class, type, answer, anslen) - issues
 *           a DNS query using the caller-supplied resolver context.
 *   musl  : no res_nquery(). Fallback to res_query(), which uses the implicit
 *           thread-local state. The `arg1` (res_state pointer) is dropped: on
 *           musl all queries from a given thread share a single context, so
 *           there is no way to address multiple resolvers in the same thread.
 *           For SIP/Packetcable the loss is academic - the wrapper is only
 *           ever called with one `_res` per thread.
 */
int bcm_res_nquery(void* arg1, const char *arg2, int arg3, int arg4, unsigned char *arg5, int arg6)
{
#if !defined(__GLIBC__)
   (void)arg1;
   return res_query(arg2, arg3, arg4, arg5, arg6);
#else
   return res_nquery((res_state)arg1, arg2, arg3, arg4, arg5, arg6);
#endif
}

/*
 * bcm_res_query
 *   glibc : int res_query(const char *, int, int, unsigned char *, int)
 *   musl  : identical signature and semantics. No portability fix-up needed.
 *           Both libraries source the answer from the (per-thread) `_res`
 *           state populated by res_init().
 */
int bcm_res_query(const char *arg1, int arg2, int arg3, unsigned char *arg4, int arg5)
{
   return res_query(arg1, arg2, arg3, arg4, arg5);
}

/*
 * bcm_dn_comp
 *   glibc : int dn_comp(const char *exp_dn, unsigned char *comp_dn,
 *                       int length, unsigned char **dnptrs,
 *                       unsigned char **lastdnptr)
 *   musl  : identical signature and semantics. The DNS name-compression
 *           helper is part of the historical BIND/POSIX API on both libcs.
 *
 * Note: the original prototype used the BSD typedef `u_char`, which musl
 * only exposes via <sys/types.h> when _GNU_SOURCE/_BSD_SOURCE is defined.
 * Switching to the C-standard `unsigned char` here keeps the ABI identical
 * (u_char *is* unsigned char) and removes the implicit feature-test
 * dependency for callers of bcm_dns_wrap.h.
 */
int bcm_dn_comp(const char *arg1, unsigned char *arg2, int arg3, unsigned char **arg4, unsigned char **arg5)
{
   return dn_comp(arg1, arg2, arg3, arg4, arg5);
}

/*
 * bcm_dn_expand
 *   glibc : int dn_expand(const unsigned char *msg, const unsigned char *eom,
 *                         const unsigned char *src, char *dst, int dstsiz)
 *   musl  : identical signature and semantics. Inverse of dn_comp().
 *           Same `u_char` -> `unsigned char` typing rationale as above.
 */
int bcm_dn_expand(const unsigned char *arg1, const unsigned char *arg2, const unsigned char *arg3, char *arg4, int arg5)
{
   return dn_expand(arg1, arg2, arg3, arg4, arg5);
}
