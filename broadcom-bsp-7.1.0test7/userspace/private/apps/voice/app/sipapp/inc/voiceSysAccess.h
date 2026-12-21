/****************************************************************************
*
* <:copyright-BRCM:2020:proprietary:sip
* 
*    Copyright (c) 2020 Broadcom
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
*
****************************************************************************
*    Filename: voiceSysAccess.h
*
****************************************************************************
*    Description:
*
*      This file contains functions that provide system access.
*
****************************************************************************/

#ifndef _VOICE_SYSACCESS_H_
#define _VOICE_SYSACCESS_H_

/* ---- Includes  -------------------------------------------- */
#include <env.h>
#include "bosTypes.h"

#define DELETE_ALL 0x80000000
#define BRIDGEIFNAME "br0"


/* ---- Functions  -------------------------------------------- */

/****************************************************************************
 ** FUNCTION:    voiceSysAccessGetDhcpParamsV4
 **
 ** PURPOSE:     Retrieve parameters from DHCPv4 options.
 **
 ** PARAMETERS:  pIfName          (in)    Pointer to interface name
 **              tftpServer       (out)   pointer to tftpServer buffer
 **              tftpServerLen    (in)    tftpServer buffer len
 **              tftpFile         (out)   pointer to tftpFile buffer
 **              tftpFileLen      (in)    tftpFile buffer len
 **              provServer       (out)   pointer to provServer buffer
 **              provServerLen    (in)    provServer buffer len
 **              domain           (out)   pointer to domain buffer
 **              domainLen        (in)    domain buffer len
 **              dnsServer1       (out)   pointer to dnsServer1 buffer
 **              dnsServer1Len    (in)    dnsServer1 buffer len
 **              dnsServer2       (out)   pointer to dnsServer2 buffer
 **              dnsServer2Len    (in)    dnsServer2 buffer len
 **              syslogServer     (out)   pointer to syslogServer buffer
 **              syslogServerLen  (in)    syslogServer buffer len
 **              fqdn             (out)   pointer to fqdn buffer
 **              fqdnLen          (in)    fqdn buffer len
 **
 ** RETURNS:     None
 **
 ****************************************************************************/
void
voiceSysAccessGetDhcpParamsV4(const char *pIfName,
                              char *tftpServer, int tftpServerLen,
                              char *tftpFile, int tftpFileLen,
                              char *provServer, int provServerLen,
                              char *domain, int domainLen,
                              char *dnsServer1, int dnsServer1Len,
                              char *dnsServer2, int dnsServer2Len,
                              char *syslogServer, int syslogServerLen,
                              char *fqdn, int fqdnLen);

/****************************************************************************
 ** FUNCTION:    voiceSysAccessGetDhcpParamsV6
 **
 ** PURPOSE:     Retrieve parameters from DHCPv6 options.
 **
 ** PARAMETERS:  pIfName          (in)    Pointer to interface name
 **              tftpServer       (out)   pointer to tftpServer buffer
 **              tftpServerLen    (in)    tftpServer buffer len
 **              tftpFile         (out)   pointer to tftpFile buffer
 **              tftpFileLen      (in)    tftpFile buffer len
 **              provServer       (out)   pointer to provServer buffer
 **              provServerLen    (in)    provServer buffer len
 **              domain           (out)   pointer to domain buffer
 **              domainLen        (in)    domain buffer len
 **              dnsServer1       (out)   pointer to dnsServer1 buffer
 **              dnsServer1Len    (in)    dnsServer1 buffer len
 **              dnsServer2       (out)   pointer to dnsServer2 buffer
 **              dnsServer2Len    (in)    dnsServer2 buffer len
 **              syslogServer     (out)   pointer to syslogServer buffer
 **              syslogServerLen  (in)    syslogServer buffer len
 **              fqdn             (out)   pointer to fqdn buffer
 **              fqdnLen          (in)    fqdn buffer len
 **
 ** RETURNS:     None
 **
 ****************************************************************************/
void
voiceSysAccessGetDhcpParamsV6(const char *pIfName,
                              char *tftpServer, int tftpServerLen,
                              char *tftpFile, int tftpFileLen,
                              char *provServer, int provServerLen,
                              char *domain, int domainLen,
                              char *dnsServer1, int dnsServer1Len,
                              char *dnsServer2, int dnsServer2Len,
                              char *syslogServer, int syslogServerLen,
                              char *fqdn, int fqdnLen);

/******************************************************************************
* FUNCTION:   voiceSysAccessGetIpAddrForIface
*
* PURPOSE:    Get IP address for the specified interface.  If no IP address can
*             be found, the buffer is not modified.
*
* PARAMETERS: pIfName    - Pointer to interface name
*             bIpv6      - BOS_TRUE if for IPv6, BOS_FALSE otherwise
*             pIpAddr    - Buffer for IP address string
*             ipAddrSz   - Buffer size
*
* RETURNS:    None
*
* NOTE:       This function will also fill the DNS addresses if they are not
*             manually configured.  This may be split out into a separate
*             function if it needs to be more explicit.
*****************************************************************************/
void voiceSysAccessGetIpAddrForIface(const char *pIfName,
                                     BOS_BOOL bIpv6,
                                     char *pIpAddr,
                                     int ipAddrSz);

/****************************************************************************
* FUNCTION:   voiceSysAccessSetFirewallRule
*
* PURPOSE:    API function used by the SIP call manager to enable or
*             disable a firewall filter. This API function is used to block/
*             unblock SIP and RTP ports.
*
* PARAMETERS: id       - Unique ID for the filter
*             enable   - Flag to enable/disable filter
*             ipaddr   - Source IP address for incoming packets
*             port     - Destination port for incoming packets
*             mask     - Subnet mask
*             protocol - Transport protocol (TCP/UDP/TCP or UDP)
*
* RETURNS:    Nothing
****************************************************************************/
void voiceSysAccessSetFirewallRule(UINT32 id,
                                   UINT32 enable,
                                   char* ipAddr,
                                   UINT32 port,
                                   char* mask,
                                   UINT32 protocol);

/****************************************************************************
* FUNCTION:   voiceSysAccessGetCertInfo
*
* PURPOSE:    API function used by the SIP call manager to retrieve the TLS
*             credentials from the system.
*
* PARAMETERS: pLocalSipCertPrivKey      - Pointer to local private key buffer
*             pLocalSipCertContents     - Pointer to local certificate buffer
*             pTrustedCaSipCertContents - Pointer to trusted certificate buffer
*             maxLen                    - Maximum length of each of the
*                                         certificate buffers
*
* RETURNS:    Nothing
****************************************************************************/
void voiceSysAccessGetCertInfo(char *pLocalSipCertPrivKey,
                               char *pLocalSipCertContents,
                               char *pTrustedCaSipCertContents,
                               int maxLen);

/****************************************************************************
* FUNCTION:   voiceSysAccessGetDnsInfo
*
* PURPOSE:    API function used by the SIP call manager to retrieve the DNS
*             configuration from the system.  This may have come from DHCP
*             provisioning, statically configured from the system config,
*             or specifically configured for voice.
*
* PARAMETERS: pPriDnsAddr - Pointer to the Primary DNS address buffer
*             pSecDnsAddr - Pointer to the Secondary DNS address buffer
*             maxLen      - Maximum length of each of the address buffers
*
* RETURNS:    Nothing
****************************************************************************/
void voiceSysAccessGetDnsInfo(char *pPriDnsAddr,
                              char *pSecDnsAddr,
                              int maxLen);

/******************************************************************************
* FUNCTION:   voiceSysAccessGetMacAddrForIface
*
* PURPOSE:    Get MAC address ASCII string for the specified interface.
*             If no MAC address can be found, the buffer is not modified.
*
* PARAMETERS: pIfName     - Pointer to interface name
*             pMacAddr    - Buffer for MAC address string
*             macAddrSz   - Buffer size
*
* RETURNS:    BOS_TRUE if MAC address retrieved successfully
*             BOS_FALSE otherwise.
*
* NOTE:       The MAC address will be of form:
*             AABBCCDDEEFF
*             Example: 12:34:56:ab:cd:ef would be "123456ABCDEF"
*
*             macAddrSz should be at least 13 bytes (12 chars + 1 NULL)
*****************************************************************************/
BOS_BOOL voiceSysAccessGetMacAddrForIface(char *pIfName,
                                          char *pMacAddr,
                                          int macAddrSz);

#endif /* _VOICE_SYSACCESS_H_ */
