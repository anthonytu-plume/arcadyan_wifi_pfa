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
*      Layer3 configuration utilities.
*
*****************************************************************************/

#if defined(OMCISAL_IPHOST_1)

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>

#include "owsvc_api.h"
#include "owrut_proc.h"
#include "owrut_l3.h"
#include "owrut_util.h"
#include "sysutil_fs.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "rut_util.h"
#include "rut_iptables.h"   /* Header file for both iptables and nftables. */
#include "rut_wan.h"
#include "rut_lan.h"
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static CmsRet getBCastFromIpSubnetMask(char *inIpStr, char *inSubnetMaskStr,
  char *outBcastStr, UINT32 bcastStrLen);
static CmsRet getBcastStrAndSubnetFromIpAndMask(char *inIpStr,
  char *inMaskStr, char *outBCastStr, UINT32 bcastStrLen,
  char *outSubnetStr, UINT32 subnetStrLen);
#ifdef SUPPORT_NF_TABLES
static void configIpv4HostRulesNft(UINT8 ipOptions, char *ifNameP);
#endif /* SUPPORT_NF_TABLES */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getBCastFromIpSubnetMask
*  PURPOSE:   Get broadcast address in string using IP address and subnet mask.
*  PARAMETERS:
*      inIpStr - IP address in string format.
*      inSubnetMaskStr - subnet mask in string format.
*      outBcastStr - broadcast address in string format.
*      bcastStrLen - broadcast address buffer size.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getBCastFromIpSubnetMask(char *inIpStr, char *inSubnetMaskStr,
  char *outBcastStr, UINT32 bcastStrLen)
{
   struct in_addr ip;
   struct in_addr subnetMask;
   struct in_addr bCast;
   CmsRet ret = CMSRET_SUCCESS;

   if (inIpStr == NULL || inSubnetMaskStr == NULL || outBcastStr == NULL)
   {
      omciLog_error("inIpStr=%p, inSubnetMaskStr=%p, outBcastStr=%p",
        inIpStr, inSubnetMaskStr, outBcastStr);
      return CMSRET_INVALID_ARGUMENTS;
   }

   ip.s_addr = inet_addr(inIpStr);
   subnetMask.s_addr = inet_addr(inSubnetMaskStr);
   bCast.s_addr = ip.s_addr | ~subnetMask.s_addr;
   snprintf(outBcastStr, bcastStrLen, "%s", inet_ntoa(bCast));

   return ret;
}

/*****************************************************************************
*  FUNCTION:  getBcastStrAndSubnetFromIpAndMask
*  PURPOSE:   Get broadcast and network address in string using IP address
*             and subnet mask.
*  PARAMETERS:
*      inIpStr - IP address in string format.
*      inMaskStr - subnet mask in string format.
*      outBcastStr - broadcast address in string format.
*      bcastStrLen - broadcast address buffer size.
*      outSubnetStr - network address in string format.
*      subnetStrLen - network address buffer size.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getBcastStrAndSubnetFromIpAndMask(char *inIpStr,
  char *inMaskStr, char *outBCastStr, UINT32 bcastStrLen,
  char *outSubnetStr, UINT32 subnetStrLen)
{
   struct in_addr ip, mask, subnet;

   if (getBCastFromIpSubnetMask(inIpStr, inMaskStr, outBCastStr, bcastStrLen)
     != CMSRET_SUCCESS)
   {
      omciLog_error("bad address %s/%s", inIpStr, inMaskStr);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (!inet_aton(inIpStr, &ip) || !inet_aton(inMaskStr, &mask)
     || outSubnetStr == NULL)
   {
      omciLog_error("Invalid strings:  ipAddress %s, mask %s or subnet %s",
        inIpStr, inMaskStr, outSubnetStr);
      return CMSRET_INVALID_ARGUMENTS;
   }

   subnet.s_addr = ip.s_addr & mask.s_addr;
   snprintf(outSubnetStr, subnetStrLen, "%s", inet_ntoa(subnet));

   return CMSRET_SUCCESS;
}

#ifdef SUPPORT_NF_TABLES
/*****************************************************************************
*  FUNCTION:  configIpv4HostRulesNft
*  PURPOSE:   Configure nftables rules for IP host ME IP options.
*  PARAMETERS:
*      ipOptions - IP options attribute value of the IP host ME.
*      ifNameP - IP host interface name.
*  RETURNS:
*      None.
*  NOTES:
*      The "IP options" attribute bitmask 0x02 in G.988 Clause 9.4.1 is to
*      enable/disable "Respond to Pings". For security considerations, make
*      the host hide from all ping-type probes.
*****************************************************************************/
static void configIpv4HostRulesNft(UINT8 ipOptions, char *ifNameP)
{
    UINT8 pingTypes[] = {8, 13, 15, 17, 35, 37, 42};
    UINT8 tracertTypes[] = {3, 11};
    UINT8 ruleNum;
    UINT8 idx;
    char comment[BUFLEN_128] = {0};
    char cmd[BUFLEN_1024] = {0};

    /* Rules related to ping, added on the Input hook. */

    ruleNum = sizeof(pingTypes)/sizeof(UINT8);

    for (idx = 0; idx < ruleNum; idx++)
    {
        /* Flush drop rules, then add drop rules if applicable. */

        snprintf(comment, sizeof(comment), "%s_icmpType_%d",
          ifNameP, pingTypes[idx]);

        omciUtl_removeNftRulesByComment("ip ip_filter", "Input", comment);

        if (!(ipOptions & 0x2))
        {
            snprintf(cmd, sizeof(cmd),
              "nft 'add rule ip ip_filter Input iifname %s icmp type %d "
              "counter drop comment %s'",
              ifNameP, pingTypes[idx], comment);

            salSystemAction(cmd);
        }
    }

    /* Rules related to traceroute, added on the Output hook. */

    ruleNum = sizeof(tracertTypes)/sizeof(UINT8);

    for (idx = 0; idx < ruleNum; idx++)
    {
        /* Flush drop rules, then add drop rules if applicable. */

        snprintf(comment, sizeof(comment), "%s_icmpType_%d",
          ifNameP, tracertTypes[idx]);

        omciUtl_removeNftRulesByComment("ip ip_filter", "Output", comment);

        if (!(ipOptions & 0x4))
        {
            if (tracertTypes[idx] == 0x03)
            {
                /*
                 * Special handling as this rule needs both icmp type and code.
                 * icmp type 3 = destination unreachable,
                 * error code 3 = port unreachable.
                 */
                snprintf(cmd, sizeof(cmd),
                  "nft 'add rule ip ip_filter Output oifname %s icmp type %d "
                  "icmp code %d counter drop comment %s'",
                  ifNameP, tracertTypes[idx], 3, comment);
            }
            else
            {
                snprintf(cmd, sizeof(cmd),
                  "nft 'add rule ip ip_filter Output oifname %s icmp type %d "
                  "counter drop comment %s'",
                  ifNameP, tracertTypes[idx], comment);
            }

            salSystemAction(cmd);
        }
    }
}
#endif /* SUPPORT_NF_TABLES */

/*****************************************************************************
*  FUNCTION:  l3_configIpv4Interface
*  PURPOSE:   Configure IPv4 config data.
*  PARAMETERS:
*      ipv4CfgP - pointer to omciIpv4HostCfg.
*  RETURNS:
*      None.
*  NOTES:
*     Setup IpHost interface: such as
*
*     "ifconfig br12.4 10.6.33.165 netmask 255.255.255.192 broadcast 10.6.33.191 up"
*     "route add -net 0.0.0.0 netmask 0.0.0.0 metric 1 gw 10.6.33.191 dev br12.4"
*
*     Use metric value 10 (low) for OMCI provisioned routes, update the metric
*     if needed. It is expected that operators will plan and ensure L3
*     interfaces and routing tables configured by OMCI and TR-69 are not
*     conflicting.
*****************************************************************************/
void l3_configIpv4Interface(omciIpv4HostCfg *ipv4CfgP)
{
    char cmd[BUFLEN_1024] = {0};
    char ipAddr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char mask[SYSUTL_IPV4_ADDR_LEN] = {0};
    char gtwy[SYSUTL_IPV4_ADDR_LEN] = {0};
    char bCast[SYSUTL_IPV4_ADDR_LEN] = {0};
    char subnet[SYSUTL_IPV4_ADDR_LEN] = {0};

    if ((ipv4CfgP == NULL) || (!omciUtl_isValidIfName(ipv4CfgP->ifNameP)))
    {
        omciLog_error("Invalid ipv4CfgP or ifNameP");
        return;
    }

    ipv4NtoA(ipv4CfgP->cfgData.ipAddress, ipAddr, sizeof(ipAddr));
    ipv4NtoA(ipv4CfgP->cfgData.mask, mask, sizeof(mask));
    ipv4NtoA(ipv4CfgP->cfgData.gateway, gtwy, sizeof(gtwy));

    if ((getBcastStrAndSubnetFromIpAndMask(ipAddr, mask, bCast,
      SYSUTL_IPV4_ADDR_LEN, subnet, SYSUTL_IPV4_ADDR_LEN))
      != CMSRET_SUCCESS)
    {
        omciLog_error("getBcastStrAndSubnetFromIpAndMask() failed, "
          "ipAddr=%s, mask=%s, gtwy=%s", ipAddr, mask, gtwy);
        return;
    }

    snprintf(cmd, sizeof(cmd),
      "ifconfig %s %s netmask %s broadcast %s up 2>/dev/null",
      ipv4CfgP->ifNameP, ipAddr, mask, bCast);
    salSystemAction(cmd);

    if (strlen(gtwy) != 0)
    {
        snprintf(cmd, sizeof(cmd),
          "route add -net %s netmask %s metric 10 gw %s 2>/dev/null",
          subnet, mask, gtwy);
        salSystemAction(cmd);

        snprintf(cmd, sizeof(cmd),
          "route add -net 0.0.0.0 netmask 0.0.0.0 metric 10 gw %s 2>/dev/null",
          gtwy);
        salSystemAction(cmd);
    }

    snprintf(cmd, sizeof(cmd), "bcm_sendarp -s %s -d %s", ipv4CfgP->ifNameP,
      ipv4CfgP->ifNameP);
    salSystemAction(cmd);

#ifdef SUPPORT_NF_TABLES
    /* Set up nft rules of ipOptions. */
    configIpv4HostRulesNft(ipv4CfgP->ipOptions, ipv4CfgP->ifNameP);
#else /* SUPPORT_NF_TABLES */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    /* Set up iptables rules of ipOptions. */
    rutIpt_omciIpHostRules(MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA,
      ipv4CfgP->ipOptions, ipv4CfgP->ifNameP);
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
#endif /* SUPPORT_NF_TABLES */
}

/*****************************************************************************
*  FUNCTION:  l3_configIpv6Interface
*  PURPOSE:   Configure IPv6 config data.
*  PARAMETERS:
*      ipv6CfgP - pointer to omciIpv6HostCfg.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void l3_configIpv6Interface(omciIpv6HostCfg *ipv6CfgP)
{
    char cmd[BUFLEN_1024] = {0};
    char ipAddr[SYSUTL_IPV6_ADDR_LEN] = {0};

    if ((ipv6CfgP == NULL) || (!omciUtl_isValidIfName(ipv6CfgP->ifNameP)))
    {
        omciLog_error("Invalid ipv6CfgP or ifNameP");
        return;
    }

    if (ipv6CfgP->delFlag != TRUE)
    {
        if (omciUtl_isBufEmpty((UINT8*)&(ipv6CfgP->cfgData.ipAddr),
          OMCI_IPV6_ADDR_LEN) != TRUE)
        {
            ipv6NtoA(&ipv6CfgP->cfgData.ipAddr, ipAddr, sizeof(ipAddr));
            snprintf(cmd, sizeof(cmd),
              "ip -6 addr add %s/64 dev %s 2>/dev/null",
              ipAddr, ipv6CfgP->ifNameP);
            salSystemAction(cmd);
        }

        if (omciUtl_isBufEmpty((UINT8*)&(ipv6CfgP->cfgData.defaultRouter),
          OMCI_IPV6_ADDR_LEN) != TRUE)
        {
            ipv6NtoA(&ipv6CfgP->cfgData.defaultRouter, ipAddr, sizeof(ipAddr));
            snprintf(cmd, sizeof(cmd),
              "ip -6 ro add default via %s dev %s 2>/dev/null",
              ipAddr, ipv6CfgP->ifNameP);
            salSystemAction(cmd);
        }
    }
    else
    {
        if (omciUtl_isBufEmpty((UINT8*)&(ipv6CfgP->cfgData.ipAddr),
          OMCI_IPV6_ADDR_LEN) != TRUE)
        {
            ipv6NtoA(&ipv6CfgP->cfgData.ipAddr, ipAddr, sizeof(ipAddr));
            snprintf(cmd, sizeof(cmd),
              "ip -6 addr del %s/64 dev %s 2>/dev/null",
              ipAddr, ipv6CfgP->ifNameP);
            salSystemAction(cmd);
        }

        if (omciUtl_isBufEmpty((UINT8*)&(ipv6CfgP->cfgData.defaultRouter),
          OMCI_IPV6_ADDR_LEN) != TRUE)
        {
            ipv6NtoA(&ipv6CfgP->cfgData.defaultRouter, ipAddr, sizeof(ipAddr));
            snprintf(cmd, sizeof(cmd),
              "ip -6 ro del default via %s dev %s 2>/dev/null",
              ipAddr, ipv6CfgP->ifNameP);
            salSystemAction(cmd);
        }
    }
}

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/*****************************************************************************
*  FUNCTION:  l3_refreshDnsServers
*  PURPOSE:   Update the DNS server config file.
*  PARAMETERS:
*      dns1 - DNSv4 server in numbers-and-dots notation.
*      dns2 - DNSv4 server in numbers-and-dots notation.
*      dns6 - DNSv6 server string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void l3_refreshDnsServers(char *dns1, char *dns2, char *dns6)
{
    char cmdStr[BUFLEN_128] = {0};
    char tmp_file[BUFLEN_32] = {0};
    int tmp_fd;
    int rc;
    FILE *tmp_fp = NULL;

    omciLog_debug("entered, dns1=%s, dns2=%s, dns6=%s", dns1, dns2, dns6);

    /*
     * create /var/fyi/sys/gpon_dns for dns proxy
     * /etc/resolv.conf symbolic link to /var/fyi/sys/dns
     * set name server of /etc/resolve as 127.0.0.1
     * then host dns query be redirected to dns proxy
     * Count query errors of dns proxy for ipHost PM
     */
    if (!sysUtil_isFilePresent(REAL_DNS_FYI_FILENAME))
    {
        rc = mkdir("/var/fyi", 0777);
        if ((rc < 0) && (errno != EEXIST))
        {
            omciLog_error("mkdir() failed, %s (%d)", strerror(errno), errno);
            return;
        }

       rc = mkdir("/var/fyi/sys", 0777);
       if ((rc < 0) && (errno != EEXIST))
       {
           omciLog_error("mkdir() failed, %s (%d)", strerror(errno), errno);
           return;
       }
    }
    /*
     * Being ultra paranoid here.  Some system app could be trying to read this
     * file while we are updating it, so the standard practice is to write to
     * a tmp file first, then do a rename.
     */
    snprintf(tmp_file, sizeof(tmp_file), "/var/fyi/sys/dnsXXXXXX");
    tmp_fd = mkstemp(tmp_file);
    if (tmp_fd == -1)
    {
        omciLog_error("could not open tmp file %s", tmp_file);
        return;
    }

    tmp_fp = fdopen(tmp_fd, "w+");
    if (tmp_fp == NULL)
    {
        omciLog_error("could not open file stream for %s", tmp_file);
        close(tmp_fd);
        return;
    }

    if (dns1)
    {
        snprintf(cmdStr, sizeof(cmdStr), "nameserver %s\n", dns1);
        fputs(cmdStr, tmp_fp);
    }
    if (dns2)
    {
        snprintf(cmdStr, sizeof(cmdStr), "nameserver %s\n", dns2);
        fputs(cmdStr, tmp_fp);
    }

    if (dns6)
    {
        snprintf(cmdStr, sizeof(cmdStr), "nameserver %s\n", dns6);
        fputs(cmdStr, tmp_fp);
    }

    fclose(tmp_fp);
    rc = rename(tmp_file, DNS_FYI_FILENAME);
    if (rc < 0)
    {
        omciLog_error("Unable to rename file %s: %s (%d)",
          tmp_file, strerror(errno), errno);
    }
}
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

/*****************************************************************************
*  FUNCTION:  l3_configTcpUdpTosRules
*  PURPOSE:   Apply TCP/UDP TOS rules.
*  PARAMETERS:
*      tcpUdpCfgP - pointer to the tcpUdp config data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void l3_configTcpUdpTosRules(omciTcpUdpCfg *tcpUdpCfgP)
{
    if ((tcpUdpCfgP == NULL) || (!omciUtl_isValidIfName(tcpUdpCfgP->ifNameP)))
    {
        omciLog_error("Invalid tcpUdpCfgP or ifNameP");
        return;
    }

#ifdef SUPPORT_NF_TABLES

    char cmd[BUFLEN_1024] = {0};
    char comment[BUFLEN_128] = {0};
    char *protoNameP = (tcpUdpCfgP->cfgData.protocol == IPPROTO_UDP) ?
      "udp" : "tcp";

    snprintf(comment, sizeof(comment), "omciTcpUdpCfgData%d",
      tcpUdpCfgP->cfgData.meId);

    if (tcpUdpCfgP->addFlag == TRUE)
    {
        snprintf(cmd, sizeof(cmd),
          "nft 'add rule ip ip_mangle Postrouting oifname %s "
          "%s dport %d ip dscp set 0x%02x counter accept comment %s'",
          tcpUdpCfgP->ifNameP, protoNameP, tcpUdpCfgP->cfgData.portId,
          (tcpUdpCfgP->cfgData.tos >> 2), comment);

        salSystemAction(cmd);
    }
    else
    {
        omciUtl_removeNftRulesByComment("ip ip_mangle", "Postrouting", comment);
    }

#else /* SUPPORT_NF_TABLES */

    char cmd[BUFLEN_1024] = {0};

    snprintf(cmd, sizeof(cmd),
      "iptables -w -t mangle -o %s -%c POSTROUTING -p %d --dport %d "
      "-j DSCP --set-dscp 0x%x 2>/dev/null",
      tcpUdpCfgP->ifNameP, tcpUdpCfgP->addFlag ? 'A':'D',
      tcpUdpCfgP->cfgData.protocol, tcpUdpCfgP->cfgData.portId,
      tcpUdpCfgP->cfgData.tos >> 2);

    salSystemAction(cmd);

#endif /* SUPPORT_NF_TABLES */
}

#ifdef SUPPORT_IPV6

/*****************************************************************************
*  FUNCTION:  l3_createDhcp6cConfigFile
*  PURPOSE:   Create the DHCP6c config file for the given IP host interface.
*  PARAMETERS:
*      ifNameP - IP host interface name.
*      dynamicIpEnabled - TRUE: the ONU requests the IP host address via DHCPv6,
*        FALSE: otherwise.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void l3_createDhcp6cConfigFile(char *ifNameP, UBOOL8 dynamicIpEnabled)
{
    char dhcp6cConfFile[BUFLEN_64] = {0};
    FILE *fp = NULL;

    snprintf(dhcp6cConfFile, sizeof(dhcp6cConfFile),
      "/var/dhcp6c_%s.conf", ifNameP);
    if ((fp = fopen(dhcp6cConfFile, "w")) == NULL)
    {
        omciLog_error("Failed to create %s\n", dhcp6cConfFile);
        return;
    }
    else
    {
        fprintf(fp, DHCP6C_CONF_TEMPLATE, ifNameP, "", "", "",
          dynamicIpEnabled ? DHCP6C_IANA : "", "",
          dynamicIpEnabled ? DHCP6C_IANA_ASSOC : "", "");

        fclose(fp);
    }
}

#endif /* SUPPORT_IPV6 */

#endif /* OMCISAL_IPHOST_1 */
