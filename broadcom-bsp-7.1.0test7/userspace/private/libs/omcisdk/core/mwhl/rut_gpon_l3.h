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

#ifndef _RUT_GPON_L3_H
#define _RUT_GPON_L3_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_dm_res.h"


/* ---- Constants and Types ----------------------------------------------- */

#define RT_TABLE_GPON_IPHOST   10
#define RT_TABLE_GPON_IPV6HOST 11


/* ---- Macro API definitions --------------------------------------------- */

/* IPv4 related definitions. */

#define omciIpv4NtoA(_ip, _ipBuf, _len) \
{ \
    struct in_addr inAddr;  \
 \
    memset((_ipBuf), 0x0, (_len)); \
    inAddr.s_addr = htonl((_ip)); \
    omciUtl_strncpy((_ipBuf), inet_ntoa(inAddr), (_len)); \
}

#define isSwitchedToDhcp(_nOpt, _cOpt) \
  (((_nOpt) & 0x01) && !((_cOpt) & 0x01))

#define isIpHostObjUpdated(_n, _c) \
  (((_n)->ipOptions != (_c)->ipOptions) || \
   ((_n)->ipAddress != (_c)->ipAddress) || \
   ((_n)->mask != (_c)->mask) || \
   ((_n)->gateway != (_c)->gateway) || \
   ((_n)->primaryDns != (_c)->primaryDns) || \
   ((_n)->secondaryDns != (_c)->secondaryDns))

#define updateIpHostObjByIpOptions(_n, _c) \
{ \
    if (isSwitchedToDhcp((_n)->ipOptions, (_c)->ipOptions)) \
    { \
        /* Change to dynamic, clear all current settings. */ \
        (_n)->currentAddress = 0; \
        (_n)->currentGateway = 0; \
        (_n)->currentMask = 0; \
        (_n)->currentPrimaryDns = 0; \
        (_n)->currentSecondaryDns = 0; \
    } \
 \
    if (isStaticIp((_n)->ipOptions)) \
    { \
        (_n)->currentAddress = (_n)->ipAddress; \
        (_n)->currentMask = (_n)->mask; \
        (_n)->currentGateway = (_n)->gateway; \
        (_n)->currentPrimaryDns = (_n)->primaryDns; \
        (_n)->currentSecondaryDns = (_n)->secondaryDns; \
    } \
}

/* IPv6 related definitions. */

#define isStaticIp6(_nOpt)                (((_nOpt) & 0x06) == 0)
#define isSwitchedToDhcp6(_nOpt, _cOpt)   (((_nOpt) & 0x04) && !((_cOpt) & 0x04))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* IPv4. */
CmsRet rutGpon_updateIpHostObjByInterface(UINT32 meId, char *ifNameP);

/* TCP/UDP. */
void rutGpon_configTcpUdpTosRulesByIpHost(UINT32 ipHostMeId, UBOOL8 add);
void rutGpon_configTcpUdpTosRulesByIpHostObj(
  IpHostConfigDataObject *ipHostP, OmciDmIpHostPrivateData *bcmIpHostP,
  UBOOL8 add);
void rutGpon_configTcpUdpTosRules(TcpUdpConfigDataObject *tcpUdpObjP, UBOOL8 add);

/* IPv6. */

UBOOL8 rutGpon_setIpv6HostObjAttrExecFlag(Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP,
  Ipv6HostConfigDataObjectAttr *attrExecFlagsP);
void rutGpon_updateIpv6HostObjByIpOptions(Ipv6HostConfigDataObject *newObjP,
  Ipv6HostConfigDataObject *currObjP);
CmsRet rutGpon_updateIpv6HostObjByInterface(UINT32 meId, char *ifNameP);

#ifdef OMCI_TR69_DUAL_STACK
void rutGpon_checkTr069MgmtServerIpHost(UINT16 ipHostOid, UINT32 ipHostMeId);
void rutGpon_checkTr069MgmtServer(void);
#endif /* OMCI_TR69_DUAL_STACK */


#endif /* _RUT_GPON_L3_H */
