/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE
    OF ANY LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifdef SUPPORT_WIREGUARD

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "cms.h"
#include "cms_util.h"
#include "cms_obj.h"
#include "cms_dal.h"
#include "mdm_objectid.h"


/* HTML form control names (wireguardcfg.html) for focus on validation error */
#define WG_UI_NAME       "wgName"
#define WG_UI_LISTENPORT "wgListenPort"
#define WG_UI_PRIVKEY    "wgPrivKey"
#define WG_UI_PEERPUB    "wgPeerPubKey"
#define WG_UI_PEEREPADDR "wgPeerEPAddr"
#define WG_UI_PEEREPPORT "wgPeerEPPort"

#define WG_SUGGEST_LISTEN_PORT_MIN 51820U
#define WG_SUGGEST_LISTEN_PORT_MAX 65535U


/* Replace '|' and newlines so apply_xhr one-line protocol is not broken */
static void dalWireGuard_sanitizeUiMsg(char *msg, UINT32 len __attribute__((unused)))
{
   char *p;

   if (msg == NULL)
      return;
   for (p = msg; *p != '\0'; p++)
   {
      if (*p == '|' || *p == '\r' || *p == '\n')
         *p = ' ';
   }
}


static void dalWireGuard_setUiErr(char *errField, UINT32 errFieldLen,
                                  char *errMsg, UINT32 errMsgLen,
                                  const char *field,
                                  const char *fmt, ...)
{
   va_list ap;

   if (errField != NULL && errFieldLen > 0 && field != NULL)
      cmsUtl_strncpy(errField, field, errFieldLen);

   if (errMsg != NULL && errMsgLen > 0 && fmt != NULL)
   {
      va_start(ap, fmt);
      (void)vsnprintf(errMsg, errMsgLen, fmt, ap);
      va_end(ap);
      dalWireGuard_sanitizeUiMsg(errMsg, errMsgLen);
   }
}


/* -----------------------------------------------------------------------
 * dalWireGuard_checkPeerPubKeyDuplicateOnInterface_dev2
 *
 * True if Interface.{i}. already has a Peer.{j}. with the same PublicKey.
 * Optional excludePeerInstance: if non-zero, skip that peer instance index
 * (for modify flows).  Same pattern as dalGre duplicate checks under a
 * parent object.
 * ----------------------------------------------------------------------- */
static UBOOL8 dalWireGuard_peerPubKeyDuplicateOnInterface_dev2(
                const InstanceIdStack *intfIidStack,
                const char *peerPubKey,
                UINT32 excludePeerInstance)
{
   InstanceIdStack peerIidStack;
   Dev2WireGuardInterfacePeerObject *peerObj = NULL;

   if (IS_EMPTY_STRING(peerPubKey))
      return FALSE;

   INIT_INSTANCE_ID_STACK(&peerIidStack);
   while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                                       intfIidStack, &peerIidStack,
                                       OGF_NO_VALUE_UPDATE,
                                       (void **)&peerObj) == CMSRET_SUCCESS)
   {
      if (excludePeerInstance != 0 &&
          peerIidStack.instance[peerIidStack.currentDepth - 1] == excludePeerInstance)
      {
         cmsObj_free((void **)&peerObj);
         continue;
      }
      if (!IS_EMPTY_STRING(peerObj->publicKey) &&
          !cmsUtl_strcmp(peerPubKey, peerObj->publicKey))
      {
         cmsObj_free((void **)&peerObj);
         return TRUE;
      }
      cmsObj_free((void **)&peerObj);
   }
   return FALSE;
}


/* -----------------------------------------------------------------------
 * dalWireGuard_checkDuplicates_dev2  (internal helper)
 *
 * Before saving a new WireGuard tunnel (dalWireGuard_addEntry_dev2), reject
 * illegal duplicates (aligned with dal2_gre “entry already exists” style):
 *
 *   1. Interface Name (Device.Routing.WireGuard.Interface.{i}.Name) –
 *      globally unique; skipped when name is NULL/empty (auto-generate).
 *   2. ListenPort – unique across all WG interfaces when non-zero; 0 skips.
 *   3. PrivateKey – globally unique across interfaces (log uses %s = existing
 *      interface Name, never the key material).
 *   4. Peer PublicKey – unique only under the same Interface.{i}. (checked
 *      in addEntry before adding the peer; first peer on a new interface
 *      normally never conflicts).
 *
 * Returns CMSRET_SUCCESS if no conflict is found, CMSRET_INVALID_ARGUMENTS
 * if a duplicate is detected.
 * ----------------------------------------------------------------------- */
static CmsRet dalWireGuard_checkDuplicates_dev2(const char *name,
                                                 const char *privateKey,
                                                 UINT32      listenPort,
                                                 char *errField, UINT32 errFieldLen,
                                                 char *errMsg, UINT32 errMsgLen)
{
   InstanceIdStack intfIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject *intfObj = NULL;

   while (cmsObj_getNextFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&intfObj) == CMSRET_SUCCESS)
   {
      /* --- 1. Interface Name --- */
      if (!IS_EMPTY_STRING(name) && !cmsUtl_strcmp(name, intfObj->name))
      {
         cmsLog_error("Interface %s is already in use.", name);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_NAME, "Interface %s is already in use.", name);
         cmsObj_free((void **)&intfObj);
         return CMSRET_INVALID_ARGUMENTS;
      }

      /* --- 2. Listen Port (skip when 0 = random) --- */
      if (listenPort != 0 && intfObj->listenPort == listenPort)
      {
         cmsLog_error("UDP Port %d is already in use by another interface.",
                      (int)listenPort);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_LISTENPORT,
                               "UDP Port %d is already in use by another interface.",
                               (int)listenPort);
         cmsObj_free((void **)&intfObj);
         return CMSRET_INVALID_ARGUMENTS;
      }

      /* --- 3. Private Key (log interface name as %s, not the key) --- */
      if (!IS_EMPTY_STRING(privateKey) &&
          !IS_EMPTY_STRING(intfObj->privateKey) &&
          !cmsUtl_strcmp(privateKey, intfObj->privateKey))
      {
         /* Spec template uses %s for operator context; log interface name, not key. */
         cmsLog_error("Private Key is already in use by another interface (duplicate of %s).",
                      intfObj->name ? intfObj->name : "(unnamed)");
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PRIVKEY,
                               "Private Key is already in use by another interface (duplicate of %s).",
                               intfObj->name ? intfObj->name : "(unnamed)");
         cmsObj_free((void **)&intfObj);
         return CMSRET_INVALID_ARGUMENTS;
      }

      cmsObj_free((void **)&intfObj);
   }

   return CMSRET_SUCCESS;
}


/* -----------------------------------------------------------------------
 * dalWireGuard_trimAddr — leading/trailing ASCII whitespace only
 * ----------------------------------------------------------------------- */
static void dalWireGuard_trimAddr(const char *src, char *dst, UINT32 dstLen)
{
   const char *end;
   UINT32       n;

   if (dst == NULL || dstLen == 0)
      return;
   dst[0] = '\0';
   if (IS_EMPTY_STRING(src))
      return;

   while (*src == ' ' || *src == '\t')
      src++;
   if (*src == '\0')
      return;

   end = src + strlen(src);
   while (end > src && (end[-1] == ' ' || end[-1] == '\t'))
      end--;

   n = (UINT32)(end - src);
   if (n >= dstLen)
      n = dstLen - 1;
   memcpy(dst, src, n);
   dst[n] = '\0';
}


/* -----------------------------------------------------------------------
 * dalWireGuard_checkPeerEndpointDuplicate_dev2
 *
 * Client-style tunnels (listenPort == 0) with a peer endpoint: reject if
 * another Peer.{j}. already uses the same endpointAddress + effective UDP
 * port (0 in MDM treated as 51820 when address is set).
 * ----------------------------------------------------------------------- */
static CmsRet dalWireGuard_checkPeerEndpointDuplicate_dev2(
                const char *endpointAddr,
                UINT32      endpointPort,
                char       *errField, UINT32 errFieldLen,
                char       *errMsg, UINT32 errMsgLen)
{
   InstanceIdStack                   intfIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack                   peerIidStack;
   Dev2WireGuardInterfaceObject     *intfObj = NULL;
   Dev2WireGuardInterfacePeerObject   *peerObj = NULL;
   char                              wantAddr[256];
   char                              haveAddr[256];
   UINT32                            wantPort;
   UINT32                            havePort;

   dalWireGuard_trimAddr(endpointAddr, wantAddr, sizeof(wantAddr));
   if (wantAddr[0] == '\0')
      return CMSRET_SUCCESS;

   wantPort = endpointPort ? endpointPort : 51820U;

   while (cmsObj_getNextFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&intfObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&peerIidStack);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                                          &intfIidStack, &peerIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&peerObj) == CMSRET_SUCCESS)
      {
         dalWireGuard_trimAddr(peerObj->endpointAddress, haveAddr, sizeof(haveAddr));
         if (haveAddr[0] == '\0')
         {
            cmsObj_free((void **)&peerObj);
            continue;
         }

         havePort = peerObj->endpointPort ? peerObj->endpointPort : 51820U;

         if (!cmsUtl_strcmp(wantAddr, haveAddr) && wantPort == havePort)
         {
            cmsLog_error("Duplicate peer endpoint %s:%u (existing tunnel).",
                         wantAddr, wantPort);
            dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                                  WG_UI_PEEREPADDR,
                                  "Another tunnel already uses peer %s UDP port %u.",
                                  wantAddr, wantPort);
            cmsObj_free((void **)&peerObj);
            cmsObj_free((void **)&intfObj);
            return CMSRET_INVALID_ARGUMENTS;
         }
         cmsObj_free((void **)&peerObj);
      }
      cmsObj_free((void **)&intfObj);
   }

   return CMSRET_SUCCESS;
}


UINT32 dalWireGuard_suggestListenPort_dev2(void)
{
   UINT32                        p;
   InstanceIdStack               intfIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject *intfObj = NULL;
   UBOOL8                        taken;

   for (p = WG_SUGGEST_LISTEN_PORT_MIN; p <= WG_SUGGEST_LISTEN_PORT_MAX; p++)
   {
      taken = FALSE;
      INIT_INSTANCE_ID_STACK(&intfIidStack);
      while (cmsObj_getNextFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&intfObj) == CMSRET_SUCCESS)
      {
         if (intfObj->listenPort != 0 && intfObj->listenPort == p)
         {
            taken = TRUE;
            cmsObj_free((void **)&intfObj);
            break;
         }
         cmsObj_free((void **)&intfObj);
      }
      if (!taken)
         return p;
   }

   return WG_SUGGEST_LISTEN_PORT_MIN;
}


static UINT32 dalWireGuard_appendEscapedJsStr(char *buf, UINT32 bufLen, UINT32 pos,
                                              const char *s)
{
   const unsigned char *p = (const unsigned char *)s;

   while (*p != '\0' && pos + 1 < bufLen)
   {
      if (*p == '"' || *p == '\\')
      {
         if (pos + 2 >= bufLen)
            break;
         buf[pos++] = '\\';
         buf[pos++] = (char)*p++;
      }
      else if (*p < 0x20u)
      {
         if (pos + 1 >= bufLen)
            break;
         buf[pos++] = ' ';
         p++;
      }
      else
      {
         buf[pos++] = (char)*p++;
      }
   }

   buf[pos] = '\0';
   return pos;
}


void dalWireGuard_formatExistingPeerEndpointsJsLiteral_dev2(char *buf, UINT32 bufLen)
{
   InstanceIdStack                   intfIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack                   peerIidStack;
   Dev2WireGuardInterfaceObject     *intfObj = NULL;
   Dev2WireGuardInterfacePeerObject *peerObj = NULL;
   char                              haveAddr[256];
   UINT32                            havePort;
   UINT32                            pos = 0;
   UINT32                            need;
   UBOOL8                            first = TRUE;
   char                              portStr[16];
   int                               n;
   UINT32                            plen;

   if (buf == NULL || bufLen < 3)
      return;

   buf[0] = '[';
   buf[1] = '\0';
   pos = 1;

   while (cmsObj_getNextFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&intfObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&peerIidStack);

      while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                                          &intfIidStack, &peerIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&peerObj) == CMSRET_SUCCESS)
      {
         dalWireGuard_trimAddr(peerObj->endpointAddress, haveAddr, sizeof(haveAddr));
         if (haveAddr[0] == '\0')
         {
            cmsObj_free((void **)&peerObj);
            continue;
         }

         havePort = peerObj->endpointPort ? peerObj->endpointPort : 51820U;

         n = snprintf(portStr, sizeof(portStr), "%u", (unsigned int)havePort);
         if (n <= 0 || (UINT32)n >= sizeof(portStr))
         {
            (void)snprintf(portStr, sizeof(portStr), "51820");
            n = (int)strlen(portStr);
         }
         plen = (UINT32)n;

         /* Worst case: every addr byte becomes \x (2 chars) — keep one reserve check */
         need = (first ? 0u : 1u) + 2u + 2u * (UINT32)strlen(haveAddr) + 1u + plen + 2u;
         if (pos + need >= bufLen)
         {
            cmsObj_free((void **)&peerObj);
            cmsObj_free((void **)&intfObj);
            buf[0] = '[';
            buf[1] = ']';
            buf[2] = '\0';
            return;
         }

         if (!first)
            buf[pos++] = ',';
         first = FALSE;

         buf[pos++] = '[';
         buf[pos++] = '"';
         buf[pos] = '\0';

         pos = dalWireGuard_appendEscapedJsStr(buf, bufLen, pos, haveAddr);
         buf[pos++] = '"';
         buf[pos++] = ',';
         memcpy(buf + pos, portStr, (size_t)plen);
         pos += plen;
         buf[pos++] = ']';
         buf[pos] = '\0';

         cmsObj_free((void **)&peerObj);
      }

      cmsObj_free((void **)&intfObj);
   }

   if (pos + 1 >= bufLen)
   {
      buf[0] = '[';
      buf[1] = ']';
      buf[2] = '\0';
      return;
   }
   buf[pos++] = ']';
   buf[pos] = '\0';
}


/* -----------------------------------------------------------------------
 * dalWireGuard_addEntry_dev2
 *
 * Create one Device.Routing.WireGuard.Interface.{i}. instance and, if
 * peerPubKey is non-empty, one Device.Routing.WireGuard.Interface.{i}.Peer.{i}.
 * sub-instance underneath it.
 *
 * name             - Linux interface name, e.g. "wg0" (auto-generated if NULL)
 * privateKey       - base64 private key (44 chars)  [required]
 * listenPort       - UDP listen port; 0 = kernel-assigned random
 * mtu              - MTU in bytes; 0 = use default 1420
 * addresses        - comma-separated CIDR addresses, e.g. "10.0.0.2/24"
 * dns              - comma-separated DNS addresses (may be NULL)
 * peerPubKey       - peer's base64 public key  [required for peer sub-entry]
 * peerAllowedIPs   - comma-separated CIDRs for peer
 * peerEndpointAddr - peer endpoint hostname/IP (may be NULL)
 * peerEndpointPort - peer endpoint UDP port (0 = not used)
 * peerKeepalive    - persistent keepalive seconds; 0 = disabled
 * errField/errMsg  - optional UI hint (see cms_dal.h)
 * ----------------------------------------------------------------------- */
CmsRet dalWireGuard_addEntry_dev2(const char *name,
                                  const char *privateKey,
                                  UINT32      listenPort,
                                  UINT32      mtu,
                                  const char *addresses,
                                  const char *dns,
                                  const char *peerPubKey,
                                  const char *peerAllowedIPs,
                                  const char *peerEndpointAddr,
                                  UINT32      peerEndpointPort,
                                  UINT32      peerKeepalive,
                                  char       *errField,
                                  UINT32      errFieldLen,
                                  char       *errMsg,
                                  UINT32      errMsgLen)
{
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack intfIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack peerIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject     *intfObj = NULL;
   Dev2WireGuardInterfacePeerObject *peerObj = NULL;
   char autoName[CMS_IFNAME_LENGTH] = {0};
   char pubKey[64] = {0};
   UINT32 i = 0;
   UBOOL8 found;

   /* Validate required fields */
   if (IS_EMPTY_STRING(privateKey))
   {
      cmsLog_error("privateKey is required");
      dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                            WG_UI_PRIVKEY, "Private Key is required.");
      return CMSRET_INVALID_ARGUMENTS;
   }

   /* Derive public key from private key – needed early so we have pubKey
    * available for any callers that need it; not used in duplicate checks. */
   {
      extern CmsRet rutWireGuard_pubkeyFromPrivkey(const char *, char *, int);
      ret = rutWireGuard_pubkeyFromPrivkey(privateKey, pubKey, sizeof(pubKey));
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("rutWireGuard_pubkeyFromPrivkey failed, ret=%d", ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PRIVKEY,
                               "Private Key is invalid or could not be processed.");
         return ret;
      }
   }

   /* ------------------------------------------------------------------
    * Duplicate checks (all 4 dimensions) before touching the MDM tree.
    * Pass the caller-supplied name (may be NULL → auto-generate, name
    * check is skipped inside the helper when empty/NULL).
    * ------------------------------------------------------------------ */
   ret = dalWireGuard_checkDuplicates_dev2(name, privateKey, listenPort,
                                           errField, errFieldLen, errMsg, errMsgLen);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   /* Client (listenPort 0): same remote address + UDP port cannot repeat across tunnels */
   if (listenPort == 0 && !IS_EMPTY_STRING(peerEndpointAddr))
   {
      UINT32 effEpPort = peerEndpointPort ? peerEndpointPort : 51820U;

      ret = dalWireGuard_checkPeerEndpointDuplicate_dev2(peerEndpointAddr, effEpPort,
                                                       errField, errFieldLen,
                                                       errMsg, errMsgLen);
      if (ret != CMSRET_SUCCESS)
         return ret;
   }

   /* Auto-generate interface name if not provided */
   if (IS_EMPTY_STRING(name))
   {
      Dev2WireGuardInterfaceObject *chkObj = NULL;
      do
      {
         InstanceIdStack scanStack = EMPTY_INSTANCE_ID_STACK;
         snprintf(autoName, sizeof(autoName), "wg%u", i++);
         found = FALSE;
         while (cmsObj_getNext(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &scanStack,
                               (void **)&chkObj) == CMSRET_SUCCESS)
         {
            if (!cmsUtl_strcmp(autoName, chkObj->name))
            {
               found = TRUE;
               cmsObj_free((void **)&chkObj);
               break;
            }
            cmsObj_free((void **)&chkObj);
         }
      } while (found);
      name = autoName;
   }

   /* Add Interface instance */
   INIT_INSTANCE_ID_STACK(&intfIidStack);
   ret = cmsObj_addInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not create MDMOID_DEV2_WIRE_GUARD_INTERFACE, ret=%d", ret);
      dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                            WG_UI_NAME,
                            "Could not create WireGuard interface (error %d).", ret);
      return ret;
   }

   ret = cmsObj_get(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack, 0,
                    (void **)&intfObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get Dev2WireGuardInterfaceObject, ret=%d", ret);
      dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                            WG_UI_NAME,
                            "Could not read WireGuard interface (error %d).", ret);
      cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
      return ret;
   }

   /* Peer lives under Interface.{i}.Peer.{i}.  Each cmsObj_set runs RCL; if we
    * set enable=TRUE before the peer row exists, RUT bring-up runs without
    * [Peer] in the conf.  When a peer is saved in this same addEntry, commit
    * Interface once with enable=FALSE, add Peer, then set enable=TRUE so RCL/RUT
    * runs bring-up exactly once with a full tree. */
   intfObj->enable     = IS_EMPTY_STRING(peerPubKey) ? TRUE : FALSE;
   intfObj->listenPort = listenPort;
   intfObj->MTU        = (mtu > 0) ? mtu : 1420;

   CMSMEM_REPLACE_STRING(intfObj->name,      name);
   CMSMEM_REPLACE_STRING(intfObj->privateKey, privateKey);
   CMSMEM_REPLACE_STRING(intfObj->publicKey,  pubKey);
   CMSMEM_REPLACE_STRING(intfObj->addresses,  addresses);
   CMSMEM_REPLACE_STRING(intfObj->DNS,        dns);

   ret = cmsObj_set(intfObj, &intfIidStack);
   cmsObj_free((void **)&intfObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set Dev2WireGuardInterfaceObject, ret=%d", ret);
      dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                            WG_UI_NAME,
                            "Could not save WireGuard interface (error %d).", ret);
      cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
      return ret;
   }

   /* Add Peer sub-instance if peer public key is given */
   if (!IS_EMPTY_STRING(peerPubKey))
   {
      memcpy(&peerIidStack, &intfIidStack, sizeof(InstanceIdStack));

      /* 4. Same Interface.{i}: no two Peers may share the same PublicKey */
      if (dalWireGuard_peerPubKeyDuplicateOnInterface_dev2(&intfIidStack,
                                                           peerPubKey, 0))
      {
         cmsLog_error("Peer PublicKey %s is already in use by another interface.",
                      peerPubKey);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PEERPUB,
                               "Peer PublicKey is already in use under this interface.");
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return CMSRET_INVALID_ARGUMENTS;
      }

      ret = cmsObj_addInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                               &peerIidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not create MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER, ret=%d",
                      ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PEERPUB,
                               "Could not create peer entry (error %d).", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return ret;
      }

      ret = cmsObj_get(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER, &peerIidStack, 0,
                       (void **)&peerObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2WireGuardInterfacePeerObject, ret=%d", ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PEERPUB,
                               "Could not read peer entry (error %d).", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return ret;
      }

      peerObj->endpointPort        = (peerEndpointPort > 0) ? peerEndpointPort : 51820;
      peerObj->persistentKeepalive = peerKeepalive;

      CMSMEM_REPLACE_STRING(peerObj->publicKey,       peerPubKey);
      CMSMEM_REPLACE_STRING(peerObj->allowedIPs,      peerAllowedIPs);
      CMSMEM_REPLACE_STRING(peerObj->endpointAddress, peerEndpointAddr);

      ret = cmsObj_set(peerObj, &peerIidStack);
      cmsObj_free((void **)&peerObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set Dev2WireGuardInterfacePeerObject, ret=%d", ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_PEERPUB,
                               "Could not save peer entry (error %d).", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return ret;
      }

      /* Second Interface commit: enable tunnel after Peer.{i}. is in MDM. */
      ret = cmsObj_get(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack, 0,
                       (void **)&intfObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to re-get Dev2WireGuardInterfaceObject, ret=%d", ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_NAME,
                               "Could not read WireGuard interface (error %d).", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return ret;
      }
      intfObj->enable = TRUE;
      ret = cmsObj_set(intfObj, &intfIidStack);
      cmsObj_free((void **)&intfObj);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to enable Dev2WireGuardInterfaceObject, ret=%d", ret);
         dalWireGuard_setUiErr(errField, errFieldLen, errMsg, errMsgLen,
                               WG_UI_NAME,
                               "Could not enable WireGuard interface (error %d).", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack);
         return ret;
      }
   }

   return CMSRET_SUCCESS;
}


/* -----------------------------------------------------------------------
 * dalWireGuard_deleteEntry_dev2
 *
 * Delete the Interface.{i}. instance identified by its Alias.
 * The MDM cascade-deletes all Peer.{i}. sub-instances automatically.
 * ----------------------------------------------------------------------- */
CmsRet dalWireGuard_deleteEntry_dev2(const char *alias)
{
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject *intfObj = NULL;

   cmsLog_debug("Deleting WireGuard Interface with alias: %s", alias);

   while (cmsObj_getNextFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&intfObj) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(alias, intfObj->alias))
      {
         cmsObj_free((void **)&intfObj);
         ret = cmsObj_deleteInstance(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &iidStack);
         if (ret != CMSRET_SUCCESS)
            cmsLog_error("Failed to delete Interface alias=%s, ret=%d", alias, ret);
         return ret;
      }
      cmsObj_free((void **)&intfObj);
   }

   cmsLog_error("WireGuard Interface alias=%s not found", alias);
   return CMSRET_INVALID_ARGUMENTS;
}


/* -----------------------------------------------------------------------
 * dalWireGuard_genKeypairOnly
 *
 * Generate a new WireGuard keypair without persisting to MDM.
 * privKeyBuf and pubKeyBuf must each be at least 45 bytes.
 * ----------------------------------------------------------------------- */
CmsRet dalWireGuard_genKeypairOnly(char *privKeyBuf, char *pubKeyBuf, int bufLen)
{
   extern CmsRet rutWireGuard_genKeypair(char *, char *, int);
   return rutWireGuard_genKeypair(privKeyBuf, pubKeyBuf, bufLen);
}


/* -----------------------------------------------------------------------
 * dalWireGuard_pubkeyFromPrivkey
 *
 * Derive the WireGuard public key for the supplied base64 private key.
 * Does not touch the MDM object.
 * ----------------------------------------------------------------------- */
CmsRet dalWireGuard_pubkeyFromPrivkey(const char *privKey,
                                      char *pubKeyBuf, int bufLen)
{
   extern CmsRet rutWireGuard_pubkeyFromPrivkey(const char *, char *, int);
   return rutWireGuard_pubkeyFromPrivkey(privKey, pubKeyBuf, bufLen);
}

#endif /* SUPPORT_WIREGUARD */
