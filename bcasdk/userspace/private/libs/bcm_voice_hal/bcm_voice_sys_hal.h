/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom 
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

#ifndef __BCM_VOICE_SYS_HAL_H__
#define __BCM_VOICE_SYS_HAL_H__

#include <stdint.h>

/*!\file bcm_voice_sys_hal.h
 * \brief Header file for libbcm_voice_hal.so.  All BCM/CMS code should
 *        use this header file.
 *
 *        The API in this file defines the Broadcom specific interface
 *        that the Broadcom voice component needs to interact with the
 *        rest of the system.  This API must be supported by the system
 *        for the voice component to function properly.
 *
 *        Other APIs:
 *        - bcm_generic_voice_hal.h: Other Broadcom specific voice APIs.
 *
 *        Typical flow:
 *        - bcmvoicesys_init() called to initialize the HAL
 *        - bcmvoicesys_hal_register_cb() called to register for events
 *          or requests coming from the voice component
 *        - cbSubIfInfo() called by the voice component to subscribe to
 *          events for an interface from the system
 *        - bcmvoicesys_hal_get_pktcbl_capabilities() called to get the
 *          PacketCable capabilities to be used in the DHCP Discover or
 *          Solicit messages
 *        - bcmvoicesys_hal_interface_info_notify() called to inform
 *          the voice component of changes to the subscribed interface
 *          eg. IP address has been assigned to the interface
 *
 *        Note:
 *        - The voice component uses the following configuration to define
 *          the interface that events are subscribed on:
 *          - Device.Services.VoiceService.{i}.X_BROADCOM_COM_BoundIfName
 */

#define BCMVOICESYS_IFNAME_LEN      32            /* Matches SYSUTL_IFNAME_LEN in sysutil_net.h */
#define BCMVOICESYS_IPV4_ADDR_LEN   16            /* String format */
#define BCMVOICESYS_IPV6_ADDR_LEN   128           /* String format */
#define BCMVOICESYS_IPVX_ADDR_LEN   BCMVOICESYS_IPV6_ADDR_LEN
#define BCMVOICESYS_STRMAXSIZE_32   33            /* Includes NULL terminator */
#define BCMVOICESYS_STRMAXSIZE_128  129           /* Includes NULL terminator */
#define BCMVOICESYS_CERT_LEN        4096
#define BCMVOICESYS_MAX_SUPPORTED_CODECS   16   
#define BCMVOICESYS_MAX_MIB_BYTES          128  

typedef struct
{
   uint8_t  enable;                                      /* Enable filter (1 for enable, 0 for disable) */
   char     filterName[BCMVOICESYS_STRMAXSIZE_32];       /* Filter Name */
   char     ifName[BCMVOICESYS_IFNAME_LEN];              /* Interface Name */
   char     protocol[BCMVOICESYS_STRMAXSIZE_32];         /* Transport Protocol ("UDP", "TCP", or "TCP or UDP") */
   /* Destination IP address and subnet is the local interface for incoming packets */
   uint32_t destinationPort;                             /* Destination Port */
   char     sourceIPAddress[BCMVOICESYS_IPVX_ADDR_LEN];  /* Source IP Address */
   char     sourceNetMask[BCMVOICESYS_IPVX_ADDR_LEN];    /* Source Subnet Mask */
   /* Source port can be anything */
} BcmVoiceSysFirewallRuleType;

typedef struct
{
   char intfName[BCMVOICESYS_IFNAME_LEN];             /* interface name */
   uint8_t isPhyUp;                                   /* is physical interface up? => 1 for yes, 0 for no */

   /* DHCPv4 parameters */
   uint8_t isIpv4Up;                                  /* is IPv4 up? => 1 for yes, 0 for no */
   char ipv4Addr[BCMVOICESYS_IPV4_ADDR_LEN];          /* Interface IP address.  CIDR notation, e.g. 192.168.100.201 */
   char v4NextServerIp[BCMVOICESYS_IPV4_ADDR_LEN];    /* Next server IP address.  CIDR notation, e.g. 192.168.100.201 */
   char v4ServerHostName[BCMVOICESYS_STRMAXSIZE_128]; /* Server host name */
   char v4BootFileName[BCMVOICESYS_STRMAXSIZE_128];   /* Boot file name */
   char v4DnsServers[BCMVOICESYS_IPV4_ADDR_LEN*4];    /* Option   6: DNS servers for IPv4 received on this connection
                                                       * separated by commas.  Should include statically configured
                                                       * servers as well. */
   char v4LogServerIp[BCMVOICESYS_IPV4_ADDR_LEN];     /* Option   7: Log server IP address */
   char v4HostName[BCMVOICESYS_STRMAXSIZE_128];       /* Option  12: Host name */
   char v4DomainName[BCMVOICESYS_STRMAXSIZE_128];     /* Option  15: Domain name */
   char v4ProvServer[BCMVOICESYS_STRMAXSIZE_128];     /* Option 122: Suboption 3: Provisioning server */

   /* DHCPv6 parameters */
   uint8_t isIpv6Up;                                  /* is IPv6 up? => 1 for yes, 0 for no */
   char ipv6GlobalAddr[BCMVOICESYS_IPV6_ADDR_LEN];    /* IPv6 global address */
   char v6TftpServerIp[BCMVOICESYS_IPV6_ADDR_LEN];    /* Option 17: Suboption 32: TFTP Server Address */
   char v6TftpFileName[BCMVOICESYS_STRMAXSIZE_128];   /* Option 17: Suboption 33: Configuration File Name */
   char v6SyslogServerIp[BCMVOICESYS_IPV6_ADDR_LEN];  /* Option 17: Suboption 34: Syslog Server Address */
   char v6ProvServerIp[BCMVOICESYS_STRMAXSIZE_128];   /* Option 17: Suboption 2171: Subelement 3: Provisioning Server Address */
   char v6DnsServers[BCMVOICESYS_IPV6_ADDR_LEN*4];    /* Option 23: DNS servers for IPv6 received on this connection separated by
                                                       * commas.  Should include statically configured servers as well. */
   char v6DomainName[BCMVOICESYS_STRMAXSIZE_128];     /* Option 24: Domain Name */
   char v6ClientFqdn[BCMVOICESYS_STRMAXSIZE_128];     /* Option 39: Client Fully Qualified Domain Name */
} BcmVoiceSysInterfaceInfoType;

typedef struct
{
   char localSipCertPrivKey[BCMVOICESYS_CERT_LEN];
   char localSipCertContents[BCMVOICESYS_CERT_LEN];
   char trustedCaSipCertContents[BCMVOICESYS_CERT_LEN];
} BcmVoiceSysCertificateInfoType;

typedef struct
{
   uint8_t  pktcblVersion;       /* Suboption  1: PacketCable Version                                  */
   uint8_t  numEndpoints;        /* Suboption  2: Number Of Telephony Endpoints                        */
   uint8_t  tgtSupport;          /* Suboption  3: TGT Support                                          */
   uint8_t  httpDownload;        /* Suboption  4: HTTP Download File Access Method Support             */
   uint8_t  nvramInfoStorage;    /* Suboption  9: NVRAM Ticket/Ticket Information Storage Support      */
   uint8_t  supportedCodecsLen;  /* Suboption 11: Supported CODEC(s) */
   uint8_t  supportedCodecs[BCMVOICESYS_MAX_SUPPORTED_CODECS];  
   uint8_t  silenceSuppression;  /* Suboption 12: Silence Suppression Support                          */
   uint8_t  echoCancellation;    /* Suboption 13: Echo Cancellation Support                            */
   uint8_t  ugsAd;               /* Suboption 15: UGS-AD Support                                       */
   uint8_t  ifIndexStart;        /* Suboption 16: MTA's "ifIndex" starting number in "ifTable"         */
   uint16_t supportedProvFlow;   /* Suboption 18: Supported Provisioning Flows                         */
   uint8_t  t38Version;          /* Suboption 19: T38 Version Support                                  */
   uint8_t  t38ErrorCorrection;  /* Suboption 20: T38 Error Correction Support                         */
   uint8_t  rfc2833;             /* Suboption 21: RFC2833 DTMF Support                                 */
   uint8_t  voiceMetrics;        /* Suboption 22: Voice Metrics Support                                */
   uint8_t  supportedMibsLen;    /* Suboption 23: Device MIB Support */
   uint8_t  supportedMibs[BCMVOICESYS_MAX_MIB_BYTES];   
   uint8_t  multiGrants;         /* Suboption 24: Multiple Grants Per Interval Support                 */
   uint8_t  v_152;               /* Suboption 25: V.152 Support                                        */
   uint8_t  certBootstrapping;   /* Suboption 26: Certificate Bootstrapping Support                    */
   uint8_t  ipAddrProvCap;       /* Suboption 38: IP Address Provisioning Capability  - Only for IPv6  */
} BcmVoiceSysPktcblCapType;

/*******************************
 *
 * Call back functions defined
 *
 ******************************/

/*****************************************************************************
** FUNCTION:   BCMVOICESYS_CB_SUBS_IF_INFO
**
** PURPOSE:    Call back to subscribe or unsubscribe events from an interface.
**
** PARAMETERS: pIntfName - Interface name (NULL terminated string)
**             enable    - 1 to subscribe, 0 to unsubscribe
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
typedef uint8_t (*BCMVOICESYS_CB_SUBS_IF_INFO) (char *pIntfName, uint8_t enable);

/*****************************************************************************
** FUNCTION:   BCMVOICESYS_CB_SET_FIREWALL_RULE
**
** PURPOSE:    Call back to set a particular firewall rule.
**
** PARAMETERS: pFirewallRule - Pointer to firewall rule struct.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
typedef uint8_t (*BCMVOICESYS_CB_SET_FIREWALL_RULE) (BcmVoiceSysFirewallRuleType *pFirewallRule);

/*****************************************************************************
** FUNCTION:   BCMVOICESYS_CB_GET_CERT_INFO
**
** PURPOSE:    Call back to retrieve the certificate info for the system.
**
** PARAMETERS: pCertInfo - Pointer to certificate info to be filled.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
typedef uint8_t (*BCMVOICESYS_CB_GET_CERT_INFO) (BcmVoiceSysCertificateInfoType *pCertInfo);

/*******************************
 *
 * API functions defined
 *
 ******************************/

/*****************************************************************************
** FUNCTION:   bcmvoicesys_init
**
** PURPOSE:    Called to initialize voice HAL.  This call is MANDATORY at
**             startup.
**
** PARAMETERS: None
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:
**
*****************************************************************************/
uint8_t bcmvoicesys_init(void);

/*****************************************************************************
** FUNCTION:   bcmvoicesys_hal_register_cb
**
** PURPOSE:    Register mandatory callbacks for the system.  The voice HAL
**             will block until these callbacks are set.
**
** PARAMETERS: cbSubIfInfo   - Callback to (un)subscribe to the interface info.
**             cbSetFwRule   - Callback to set a firewall rule.
**             cbGetCertInfo - Callback to get the certificate info.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      Note that all call backs are synchronous and will block until
**             the function returns along with the data.
**
*****************************************************************************/
uint8_t bcmvoicesys_hal_register_cb(BCMVOICESYS_CB_SUBS_IF_INFO cbSubIfInfo,
                                    BCMVOICESYS_CB_SET_FIREWALL_RULE cbSetFwRule,
                                    BCMVOICESYS_CB_GET_CERT_INFO cbGetCertInfo);

/*****************************************************************************
** FUNCTION:   bcmvoicesys_hal_interface_info_notify
**
** PURPOSE:    Notify when subscribed interface info has changed.
**
** PARAMETERS: pInfo - Pointer to interface info.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:
**
*****************************************************************************/
uint8_t bcmvoicesys_hal_interface_info_notify(BcmVoiceSysInterfaceInfoType *pInfo);

/*****************************************************************************
** FUNCTION:   bcmvoicesys_hal_get_pktcbl_capabilities
**
** PURPOSE:    Get PacketCable capability for DHCP options.
**             - DHCPv4 Option 60
**             - DHCPv6 Option 17 Suboption 35
**
** PARAMETERS: pCap - Pointer to PacketCable capability structure
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      For SubOption descriptions, Refer to "PacketCable 1.5 Specification":
**             "PKT-SP-PROV1.5-I04-090624.doc", section "MTA DEVICE CAPABILITIES"
**
**
*****************************************************************************/
uint8_t bcmvoicesys_hal_get_pktcbl_capabilities(BcmVoiceSysPktcblCapType *pCap);

#endif /* __BCM_VOICE_SYS_HAL_H__ */
