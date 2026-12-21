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

#ifndef __RUT2_WIREGUARD_H__
#define __RUT2_WIREGUARD_H__

#ifdef SUPPORT_WIREGUARD

#include "cms.h"

/* Runtime configs for wg(8) setconf — same layout family as wg-quick(8), but
 * only keys understood by `wg setconf` appear uncommented (see rut2_wireguard.c). */
#define RUT_WG_CONF_DIR  "/var/wireguard"

/* WireGuard base64 key length (Curve25519, 32 bytes → 44 base64 chars) */
#define WG_KEY_B64_LEN  44

/** Generate a WireGuard keypair.
 *  privKeyBuf and pubKeyBuf must each be at least WG_KEY_B64_LEN+1 bytes.
 */
CmsRet rutWireGuard_genKeypair(char *privKeyBuf, char *pubKeyBuf, int bufLen);

/** Derive the public key from a given private key via "wg pubkey". */
CmsRet rutWireGuard_pubkeyFromPrivkey(const char *privKey,
                                      char *pubKeyBuf, int bufLen);

/** Bring up a WireGuard interface.
 *  Called from rcl_dev2WireGuardInterfaceObject when enable=true.
 */
CmsRet rutWireGuard_startInterface(const _Dev2WireGuardInterfaceObject *intfObj);

/** Tear down a WireGuard interface by name. */
CmsRet rutWireGuard_stopInterface(const char *ifname);

/** True if Linux netdev <ifname> exists under /sys/class/net (safe name only). */
UBOOL8 rutWireGuard_ifacePresent(const char *ifname);

/** Write /var/wireguard/<ifname>.conf from MDM (iidStack = Interface.{i}. only). */
CmsRet rutWireGuard_writeConfFile(const InstanceIdStack *intfIidStack);

/** Remove /var/wireguard/<ifname>.conf (best-effort). */
void rutWireGuard_removeConfFile(const char *ifname);

/** Re-apply wg setconf for enabled tunnels after WAN IPv4 reaches ServiceUp (e.g. cable re-plug). */
void rutWireGuard_onWanIPv4ServiceUp(const char *wanIfname);

#define RUT_WG_RUNTIME_MAX_IF    8
#define RUT_WG_RUNTIME_MAX_PEER  8

/** One peer row from `wg show all dump` (kernel runtime). */
typedef struct rutWgRuntimePeerRec
{
   char     publicKey[WG_KEY_B64_LEN + 2];
   char     endpoint[128];
   UINT64   rxBytes;
   UINT64   txBytes;
   UINT64   lastHandshakeSec;
} RutWgRuntimePeerRec;

/** One interface block from `wg show all dump`. */
typedef struct rutWgRuntimeIfRec
{
   char     ifname[CMS_IFNAME_LENGTH];
   UINT32   listenPort;
   UINT32   numPeers;
   RutWgRuntimePeerRec peers[RUT_WG_RUNTIME_MAX_PEER];
} RutWgRuntimeIfRec;

/** Parsed runtime snapshot (call before reading fields). */
typedef struct rutWgRuntimeTable
{
   UINT32            numIf;
   RutWgRuntimeIfRec ifs[RUT_WG_RUNTIME_MAX_IF];
} RutWgRuntimeTable;

/** Fill @a tab from `wg show all dump` (no MDM access). */
void rutWireGuard_collectRuntimeStats(RutWgRuntimeTable *tab);

const RutWgRuntimeIfRec *rutWireGuard_runtimeFindIf(const RutWgRuntimeTable *tab,
                                                    const char *ifname);

const RutWgRuntimePeerRec *rutWireGuard_runtimeFindPeer(const RutWgRuntimeIfRec *rif,
                                                        const char *peerPubKey);

#endif /* SUPPORT_WIREGUARD */

#endif /* __RUT2_WIREGUARD_H__ */
