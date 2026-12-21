/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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
*      Header file for L3 configuration utility functions.
*
*****************************************************************************/

#ifndef _OWRUT_L3_H_
#define _OWRUT_L3_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "owrut_defs.h"
#include "sysutil_net.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define ipv4NtoA(ip, ipBuf, len) \
{ \
    struct in_addr inAddr;  \
 \
    memset(ipBuf, 0x0, len); \
    inAddr.s_addr = htonl(ip); \
    cmsUtl_strncpy(ipBuf, inet_ntoa(inAddr), len); \
}

#define ipv6NtoA(ip, ipBuf, len) \
{ \
    memset(ipBuf, 0, len); \
    inet_ntop(AF_INET6, ip, ipBuf, len); \
}

#define generateDhcp6cCommand(cmd, ifName)  \
{ \
    snprintf(cmd, sizeof(cmd), "-c %s", dhcp6cConfFile); \
    snprintf(&cmd[strlen(cmd)], sizeof(cmd), " %s", ifName); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

void l3_configIpv4Interface(omciIpv4HostCfg *ipv4CfgP);
void l3_refreshDnsServers(char *dns1, char *dns2, char *dns6);
void l3_configTcpUdpTosRules(omciTcpUdpCfg *tcpUdpCfgP);
void l3_createDhcp6cConfigFile(char *ifNameP, UBOOL8 dynamicIpEnabled);
void l3_configIpv6Interface(omciIpv6HostCfg *ipv6CfgP);


#endif /* _OWRUT_L3_H_ */
