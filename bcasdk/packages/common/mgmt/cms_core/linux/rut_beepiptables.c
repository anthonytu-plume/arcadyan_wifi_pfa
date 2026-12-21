/***********************************************************************
<:copyright-BRCM:2016:proprietary:standard 

   Copyright (c) 2016 Broadcom 
   All Rights Reserved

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




#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cms_util.h"
#include "rut_util.h"
#include "rut_iptables.h"
#include "rut_nftables.h"
#include "beep_networking.h"


#if defined(SUPPORT_OPENPLAT)
void rutIpt_beepNetworkingSecurity(const char *ifname, int mode)
{
#ifdef SUPPORT_NF_TABLES
   char cmd[BUFLEN_256];
   char comment[BUFLEN_64]={0};

   if (mode == INTFGRP_BR_BEEP_SECONDARY_MODE)
   {
      snprintf(comment, sizeof(comment), "BeepSecMode_%s", ifname);
      remove_nft_rules_by_comment("ip ip_filter", "Forward", comment);
      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s oifname br0 ct state new  counter drop comment %s' 2>/dev/null", ifname, comment);
      rut_doSystemAction("BeepSecurity", cmd);
   }
   else if (mode == INTFGRP_BR_BEEP_WANONLY_MODE)
   {
      snprintf(comment, sizeof(comment), "BeepWanMode_%s", ifname);
      remove_nft_rules_by_comment("ip ip_filter", "Forward", comment);
      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip daddr 192.168.0.0/16 counter drop comment %s' 2>/dev/null", ifname, comment);
      rut_doSystemAction("BeepSecurity", cmd);
   }
#else  //#ifdef SUPPORT_NF_TABLES
   char cmd[BUFLEN_256];

   rutIpt_BeepSecurityModule();

   if (mode == INTFGRP_BR_BEEP_SECONDARY_MODE)
   {
      snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -o br0 -m state --state NEW -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
      snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD -i %s -o br0 -m state --state NEW -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
   }
   else if (mode == INTFGRP_BR_BEEP_WANONLY_MODE)
   {
#if 0
      char localSubnet[CMS_IPADDR_LENGTH];
      char localSubnetmask[CMS_IPADDR_LENGTH];

      if (!rut_getIfSubnet(ifname, localSubnet) ||
          !rut_getIfMask(ifname, localSubnetmask))
      {
         cmsLog_debug("No bridgeIfName<%s> for WANONLY case\n", ifname);
         return;
      }
#endif

      snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -d 192.168.0.0/16 -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
      snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD -i %s -d 192.168.0.0/16 -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
   }
   else if (mode == INTFGRP_BR_BEEP_LANONLY_MODE)
   {
      snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -m mac --mac-source %s ! -o br0 -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
      snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD -m mac --mac-source %s ! -o br0 -j DROP 2>/dev/null", ifname);
      rut_doSystemAction("BeepSecurity", cmd);
   }
#endif
}

void rutIpt_beepNetworkingMasqueurade(const char *bridgeIfName, const char *wanIfName)
{
   char localSubnet[CMS_IPADDR_LENGTH];
   char localSubnetmask[CMS_IPADDR_LENGTH];

   if (!rut_getIfSubnet(bridgeIfName, localSubnet) ||
       !rut_getIfMask(bridgeIfName, localSubnetmask))
   {
      cmsLog_debug("%s: No bridgeIfName<%s> info ?\n", __FUNCTION__, bridgeIfName);
      return;
   }
   rutIpt_insertNatMasquerade(wanIfName, localSubnet, localSubnetmask);
}

void rutIpt_beepNetworkingPortMapping(const char *ip, const char *ports, int isAdd)
{
   char cmd[BUFLEN_512];
   char *token;
   char portstring[128];
   char brAddr[CMS_IPADDR_LENGTH]={0};
   char ipaddr[CMS_IPADDR_LENGTH]={0};
   char *rest = portstring;
   char *p = NULL;
#ifdef SUPPORT_NF_TABLES
   char comment[BUFLEN_128]={0};
#endif

   cmsLog_debug("%s ip<%s>, ports<%s>\n", isAdd?"Add":"DEL", ip, ports);

   /* ip could be a list of ip addresses separated by comma.
    * we want to take the first ip address.
    */
   cmsUtl_strlcpy(ipaddr, ip, sizeof(ipaddr));
   if ((p = strchr(ipaddr, ',')))
      *p = '\0';

   rutIpt_BeepPortMappingModule();
   cmsUtl_strlcpy(portstring, ports, sizeof(portstring));
   if(rut_getIfAddr("br0", brAddr) == FALSE)
      cmsLog_error("Failed to get bridge br0 addr.");   

   /* ports format is port/proto, e.g. 8000/tcp,8000/udp */
   while ((token = strtok_r(rest, ",", &rest)))
   {
      char proto[8];
      char port[8];
      char *ptr;

      if ((ptr=strchr(token, '/'))!=NULL)
      {
         *ptr = '\0';
         cmsUtl_strlcpy(port, token, sizeof(port));
         cmsUtl_strlcpy(proto, ptr+1, sizeof(proto));
      }
      else
      {
         cmsUtl_strlcpy(port, token, sizeof(port));
         cmsUtl_strlcpy(proto, "tcp", sizeof(proto));
      }

#ifdef SUPPORT_NF_TABLES
      snprintf(comment, sizeof(comment), "BeepPMPre_%s_%s_%s",
               proto, port, ipaddr);
      remove_nft_rules_by_comment("ip ip_nat", "Prerouting", comment);

      snprintf(comment, sizeof(comment), "BeepPMPost_%s_%s_%s",
               proto, port, ipaddr);
      remove_nft_rules_by_comment("ip ip_nat", "Postrouting", comment);

      snprintf(comment, sizeof(comment), "BeepPMFwd_%s_%s_%s",
               proto, port, ipaddr);
      remove_nft_rules_by_comment("ip ip_filter", "Forward", comment);

      if (isAdd)
      {
//         snprintf(cmd, sizeof(cmd)-1, "nft 'insert rule ip ip_nat Prerouting %s dport %s fib daddr type local counter dnat to %s comment %s' 2>/dev/null", proto, port, ipaddr, comment);
         snprintf(cmd, sizeof(cmd)-1, "nft 'insert rule ip ip_nat Prerouting %s dport %s counter dnat to %s comment %s' 2>/dev/null", proto, port, ipaddr, comment);
         rut_doSystemAction("BeepPortMap", cmd);
         snprintf(cmd, sizeof(cmd)-1, "nft 'insert rule ip ip_nat Postrouting oifname br0 ip saddr %s %s sport %s counter snat to %s comment %s' 2>/dev/null", ipaddr, proto, port, brAddr, comment);
         rut_doSystemAction("BeepPortMap", cmd);
         /* Allow FORWARD chain in case of firewall is on */
         snprintf(cmd, sizeof(cmd)-1, "nft 'insert rule ip ip_filter Forward ip daddr %s %s dport %s counter accept comment %s' 2>/dev/null", ipaddr, proto, port, comment);
         rut_doSystemAction("BeepPortMap", cmd);
      }
#else  //#ifdef SUPPORT_NF_TABLES
      snprintf(cmd, sizeof(cmd)-1, "iptables -w -t nat -D PREROUTING -p %s --dport %s -m addrtype --dst-type LOCAL -j DNAT --to %s 2>/dev/null", proto, port, ipaddr);
      rut_doSystemAction("BeepPortMap", cmd);
      snprintf(cmd, sizeof(cmd)-1, "iptables -w -t nat -D POSTROUTING -s %s -p %s --sport %s -o br0 -j SNAT --to %s 2>/dev/null", ipaddr, proto, port, brAddr);
      rut_doSystemAction("BeepPortMap", cmd);
      snprintf(cmd, sizeof(cmd)-1, "iptables -w -D FORWARD -p %s -d %s --dport %s -j ACCEPT 2>/dev/null", proto, ipaddr, port);
      rut_doSystemAction("BeepPortMap", cmd);

      if (isAdd)
      {
         snprintf(cmd, sizeof(cmd)-1, "iptables -w -t nat -I PREROUTING -p %s --dport %s -m addrtype --dst-type LOCAL -j DNAT --to %s 2>/dev/null", proto, port, ipaddr);
         rut_doSystemAction("BeepPortMap", cmd);
         snprintf(cmd, sizeof(cmd)-1, "iptables -w -t nat -I POSTROUTING -s %s -p %s --sport %s -o br0 -j SNAT --to %s 2>/dev/null", ipaddr, proto, port, brAddr);
         rut_doSystemAction("BeepPortMap", cmd);
         /* Allow FORWARD chain in case of firewall is on */
         snprintf(cmd, sizeof(cmd)-1, "iptables -w -I FORWARD -p %s -d %s --dport %s -j ACCEPT 2>/dev/null", proto, ipaddr, port);
         rut_doSystemAction("BeepPortMap", cmd);
      }
#endif
   }

   return;
}

#else

void rutIpt_beepNetworkingSecurity(const char *ifname __attribute((unused)),
                                   int mode __attribute((unused)))
{ return; }

void rutIpt_beepNetworkingMasqueurade(const char *bridgeIfName __attribute((unused)),
                                      const char *wanIfName __attribute((unused)))
{ return; }

void rutIpt_beepNetworkingPortMapping(const char *ipaddr __attribute((unused)),
                                      const char *ports __attribute((unused)),
                                      int isAdd __attribute((unused)))
{ return; }

#endif  /* SUPPORT_OPENPLAT */

