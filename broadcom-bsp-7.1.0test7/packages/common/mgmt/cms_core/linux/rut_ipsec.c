/***********************************************************************
 *
 *  Copyright (c) 2006  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
#ifdef SUPPORT_IPSEC

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <net/route.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#include "cms_core.h"
#include "cms_util.h"
#include "cms_eid.h"
#include "cms_dal.h"
#include "rcl.h"
#include "prctl.h"
#include "rut_util.h"
#include "rut_ipsec.h"
#include "rut_wan.h"
#include "qdm_intf.h"
#include "rut_iptunnel.h"
#include "genutil_validate.h"
#ifdef SUPPORT_NF_TABLES
#include "rut_nftables.h"
#endif

int rutIPSec_numTunnelEntries_igd()
{
   int numTunCfg = 0;
#ifdef DMP_X_BROADCOM_COM_IPSEC_1
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   IPSecCfgObject *ipsecObj = NULL;

   while ( (ret = cmsObj_getNext
         (MDMOID_IP_SEC_CFG, &iidStack, (void **) &ipsecObj)) == CMSRET_SUCCESS)
   {
      numTunCfg++;
      // Free the mem allocated this object by the get API.
      cmsObj_free((void **) &ipsecObj);
   }
#endif
   return numTunCfg;
}

int rutIPSec_numTunnelEntries_dev2()
{
   int numTunCfg = 0;
#ifdef DMP_DEVICE2_IPSEC_1
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpsecFilterObject *filterObj = NULL;

   while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &iidStack, 
                    OGF_NO_VALUE_UPDATE, (void **)&filterObj) == CMSRET_SUCCESS)
   {
      if (filterObj->enable)
      {
         numTunCfg++;
      }
      cmsObj_free((void **)&filterObj);
   }
#endif

   return numTunCfg;
}

CmsRet rutIPSec_activateTunnel_igd(void)
{
   rutIPSec_config();
   rutIPSec_restart();

   return CMSRET_SUCCESS;
}

CmsRet rutIPSec_getWanIP(const char *wanIntf, char *ipaddr, int *firewall, UBOOL8 isIPv4)
{
   char ifNameBuf[CMS_IFNAME_LENGTH]={0};
   const char *searchIfName;
   char *ptr;

   if ( (wanIntf == NULL) || (0 == strlen(wanIntf)))
   {
      if ( FALSE == rutWan_findFirstIpvxRoutedAndConnected(isIPv4 ? CMS_AF_SELECT_IPV4 : CMS_AF_SELECT_IPV6, ifNameBuf) )
      {
         return CMSRET_OBJECT_NOT_FOUND;
      }
      searchIfName = ifNameBuf;
   }
   else
   {
      searchIfName = wanIntf;
      if ( FALSE == qdmIpIntf_isWanInterfaceUpLocked(searchIfName, isIPv4) )
      {
         /* the provided interface is not up */
         return CMSRET_OBJECT_NOT_FOUND;
      }
   
      if ( qdmIpIntf_isWanInterfaceBridgedLocked(searchIfName) )
      {
         /* the provided interface is not routed */
         return CMSRET_INVALID_ARGUMENTS;
      }
   }

   if ( isIPv4 )
   {
      if ( CMSRET_SUCCESS != qdmIpIntf_getIpv4AddressByNameLocked(searchIfName, ipaddr) )
      {
         return CMSRET_OBJECT_NOT_FOUND;
      }
   }
   else
   {
      if ( CMSRET_SUCCESS != qdmIpIntf_getIpv6AddressByNameLocked(searchIfName, ipaddr) )
      {
         /* 
          * If there is no address associated with WAN interface, 
          * use the delegated address from brX 
          */
         cmsLog_debug("no WAN addr, try brX");
#if defined(DMP_X_BROADCOM_COM_IPV6_1)
         rutTunnel_getLanAddrForDsLite(searchIfName, ipaddr);
#elif defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1)
         rutTunnel_getLanAddrForDsLite_dev2(searchIfName, ipaddr);
#else
         return CMSRET_OBJECT_NOT_FOUND;
#endif
      }

      if (!cmsUtl_isValidIpAddress(AF_INET6, ipaddr))
      {
         return CMSRET_OBJECT_NOT_FOUND;
      }
   }

   ptr = cmsUtl_strstr(ipaddr, "/");
   if ( ptr )
   {
      *ptr = '\0';
   }

   *firewall = qdmIpIntf_isFirewallEnabledOnIntfnameLocked(searchIfName) || 
               qdmIpIntf_isNatEnabledOnIntfNameLocked(searchIfName);

   return CMSRET_SUCCESS;

}

int rutIPSec_calPrefixLen(char *ipAddr)
{
   UINT32 addr = ntohl(inet_addr(ipAddr));
   int i;

   if (addr == INADDR_NONE) {
      return 32;
   } else {
      for (i=0; i<32;i++) {
         if ((addr>>i) & 1) {
            break;
         }
     }
     return 32 - i;
   }
}

#ifdef DMP_X_BROADCOM_COM_IPSEC_1
/* Helper function to sanitize connection names (replace spaces with dashes) */
static void rutIPSec_sanitizeConnName(const char *connName, char *outBuf, size_t bufLen)
{
   size_t i, len;
   
   if (!connName || !outBuf || bufLen == 0) {
      return;
   }
   
   len = strlen(connName);
   if (len >= bufLen) {
      len = bufLen - 1;
   }
   
   for (i = 0; i < len; i++) {
      outBuf[i] = (connName[i] == ' ') ? '-' : connName[i];
   }
   outBuf[len] = '\0';
}
#endif

/* Static variable to track config success for restart function */
static CmsRet ret_ipsecConfig_igd = CMSRET_SUCCESS;

CmsRet rutIPSec_config_igd(void)
{
#ifdef DMP_X_BROADCOM_COM_IPSEC_1
   CmsRet ret = CMSRET_SUCCESS;
   FILE *fp_conf, *fp_setkey, *fp_extra;
   int local_prefixlen;
   int remote_prefixlen;
   char wanIP[CMS_IPADDR_LENGTH];
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   IPSecCfgObject *ipsecObj = NULL;
   int firewall;
   int isIpV4;
   const char *old_algo_hmac_prefix="hmac";
   char *adj_int_name;
   char *adj_enc_name;
   struct stat st;
   int secretIndex = 1;
   char sanitizedName[128];
   int numTunnels;

   ret_ipsecConfig_igd = CMSRET_INTERNAL_ERROR;

#ifdef SUPPORT_NF_TABLES
   /* Remove all existing IPSec nft rules before regenerating configuration
    * to avoid duplicate rules when called multiple times */
   remove_nft_rules_by_comment("ip ip_nat", "Postrouting", "Ipsec_");
#endif

   /* create /var/ipsec folder for holding StrongSwan related config files */
   if (stat("/var/ipsec", &st) == -1) {
      if (mkdir("/var/ipsec", 0700)) {
         fprintf(stderr, "/var/ipsec: unable to create folder\n");
         return CMSRET_INTERNAL_ERROR;
      }
   }

   /* Count tunnels to determine thread count */
   numTunnels = rutIPSec_numTunnelEntries_igd();

   /* create strongswan.conf with charon configuration */
   fp_extra = fopen("/var/ipsec/strongswan.conf", "w");
   if (fp_extra != NULL) {
      fprintf(fp_extra, "charon {\n");
      fprintf(fp_extra, "   threads = %d\n", numTunnels + 15);
      fprintf(fp_extra, "   filelog {\n");
      fprintf(fp_extra, "      charon {\n");
      fprintf(fp_extra, "         path = /var/ipsec/charon.log\n");
      fprintf(fp_extra, "         ike_name = yes\n");
      fprintf(fp_extra, "         append = no\n");
      fprintf(fp_extra, "         default = 1\n");
      fprintf(fp_extra, "         enc = 0\n");
      fprintf(fp_extra, "         net = 0\n");
      fprintf(fp_extra, "         flush_line = yes\n");
      fprintf(fp_extra, "      }\n");
      fprintf(fp_extra, "   }\n");
      fprintf(fp_extra, "   syslog {\n");
      fprintf(fp_extra, "      default = -1\n");
      fprintf(fp_extra, "   }\n");
      fprintf(fp_extra, "}\n");
      fclose(fp_extra);
   }

   /* write out setkey file for manual mode */
   fp_setkey = fopen("/var/ipsec/setkey.sh", "w");
   if (fp_setkey == NULL) {
      fprintf(stderr, "/var/ipsec/setkey.sh: unable to open file\n");
      return CMSRET_INTERNAL_ERROR;
   }

   /* write out swanctl.conf file (modern VICI interface) */
   fp_conf = fopen("/var/ipsec/swanctl.conf", "w");
   if (fp_conf == NULL) {
      fprintf(stderr, "/var/ipsec/swanctl.conf: unable to open file\n");
      fclose(fp_setkey);
      return CMSRET_INTERNAL_ERROR;
   }

   /* Start connections section */
   fprintf(fp_conf, "connections {\n");

   INIT_INSTANCE_ID_STACK(&iidStack);
   while (1)
   {
      ret = cmsObj_getNext(MDMOID_IP_SEC_CFG, &iidStack, (void **)&ipsecObj);
      if ( ret != CMSRET_SUCCESS ) {
         break;
      }

      wanIP[0] = '\0';
      if (0 == cmsUtl_strcmp(ipsecObj->ipVer, "6")) {
         isIpV4 = 0;
      } else {
         isIpV4 = 1;
      }
      ret = rutIPSec_getWanIP(ipsecObj->localGwIf, wanIP, &firewall, isIpV4);
      if (ret != CMSRET_SUCCESS) {
         cmsObj_free((void **)&ipsecObj);
         continue;
      }

      if ( 1 == isIpV4 ) {
         if (strcmp(ipsecObj->localIPMode, "subnet") == 0) {
            local_prefixlen = rutIPSec_calPrefixLen(ipsecObj->localMask);
         } else {
            local_prefixlen = 32;
         }
         if (strcmp(ipsecObj->remoteIPMode, "subnet") == 0) {
            remote_prefixlen = rutIPSec_calPrefixLen(ipsecObj->remoteMask);
         } else {
            remote_prefixlen = 32;
         }
      } else {
         if (strcmp(ipsecObj->localIPMode, "subnet") == 0) {
            local_prefixlen = atoi(ipsecObj->localMask);
         } else {
            local_prefixlen = 128;
         }
         if (strcmp(ipsecObj->remoteIPMode, "subnet") == 0) {
            remote_prefixlen = atoi(ipsecObj->remoteMask);
         } else {
            remote_prefixlen = 128;
         }
      }

      /* Sanitize connection name */
      rutIPSec_sanitizeConnName(ipsecObj->connName, sanitizedName, sizeof(sanitizedName));

      /* Reject shell-unsafe characters in connection name to prevent command injection */
      if (!genutil_validateCmdArg(sanitizedName)) {
         fprintf(stderr, "rutIPSec: rejecting entry with unsafe connection name\n");
         cmsObj_free((void **)&ipsecObj);
         continue;
      }

      /* Reject shell-unsafe characters in IP addresses and interface name to prevent command injection */
      if ((ipsecObj->localIPAddress && !genutil_validateIpAddress(ipsecObj->localIPAddress)) ||
          (ipsecObj->remoteIPAddress && !genutil_validateIpAddress(ipsecObj->remoteIPAddress)) ||
          (ipsecObj->localGwIf && !genutil_validateIfname(ipsecObj->localGwIf))) {
         fprintf(stderr, "rutIPSec: rejecting entry with unsafe IP address or interface name\n");
         cmsObj_free((void **)&ipsecObj);
         continue;
      }

      if (strcmp(ipsecObj->keyExM, "manual") == 0) {

         /* Adjust algo name for backward compatibility */
         adj_int_name = ipsecObj->manualAuthAlgo;
         if (strncmp(adj_int_name, old_algo_hmac_prefix, 
                     strlen(old_algo_hmac_prefix)) == 0) {
            adj_int_name += strlen(old_algo_hmac_prefix)+1;
         }
         adj_enc_name = ipsecObj->manualEncryptionAlgo;
         if (0 == strcmp(adj_enc_name, "des-cbc")) {
            adj_enc_name = "des";
         } else if (0 == strcmp(adj_enc_name, "3des-cbc")) {
            adj_enc_name = "des3_ede";
         } else if (0 == strcmp(adj_enc_name, "aes-cbc")) {
            adj_enc_name = "aes";
         }

         /* Reject shell-unsafe characters in fields written to setkey.sh to prevent command injection */
         if ((ipsecObj->SPI && !genutil_validateCmdArg(ipsecObj->SPI)) ||
             (ipsecObj->manualEncryptionKey && !genutil_validateCmdArg(ipsecObj->manualEncryptionKey)) ||
             (ipsecObj->manualAthKey && !genutil_validateCmdArg(ipsecObj->manualAthKey)) ||
             (ipsecObj->remoteGWAddress && !genutil_validateIpAddress(ipsecObj->remoteGWAddress)) ||
             (ipsecObj->localIPAddress && !genutil_validateIpAddress(ipsecObj->localIPAddress)) ||
             (ipsecObj->remoteIPAddress && !genutil_validateIpAddress(ipsecObj->remoteIPAddress)) ||
             (ipsecObj->tunMode && !genutil_validateCmdArg(ipsecObj->tunMode)) ||
             (adj_enc_name && !genutil_validateCmdArg(adj_enc_name)) ||
             (adj_int_name && !genutil_validateCmdArg(adj_int_name))) {
            fprintf(stderr, "rutIPSec: rejecting manual-mode entry with unsafe characters\n");
            cmsObj_free((void **)&ipsecObj);
            continue;
         }

         if(strcmp(ipsecObj->tunMode, "esp") == 0) {
            fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%s reqid 0x%s mode tunnel enc %s 0x%s auth %s 0x%s\n",
                    wanIP, ipsecObj->remoteGWAddress, ipsecObj->tunMode,
                    ipsecObj->SPI, ipsecObj->SPI,
                    adj_enc_name, ipsecObj->manualEncryptionKey,
                    adj_int_name, ipsecObj->manualAthKey);
            fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%s reqid 0x%s mode tunnel enc %s 0x%s auth %s 0x%s\n",
                    ipsecObj->remoteGWAddress, wanIP, ipsecObj->tunMode,
                    ipsecObj->SPI, ipsecObj->SPI,
                    adj_enc_name, ipsecObj->manualEncryptionKey,
                    adj_int_name, ipsecObj->manualAthKey);
         } else {
            fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%s reqid 0x%s mode tunnel auth %s 0x%s\n",
                    wanIP, ipsecObj->remoteGWAddress, ipsecObj->tunMode,
                    ipsecObj->SPI, ipsecObj->SPI,
                    adj_int_name, ipsecObj->manualAthKey);
            fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%s reqid 0x%s mode tunnel auth %s 0x%s\n",
                    ipsecObj->remoteGWAddress, wanIP, ipsecObj->tunMode,
                    ipsecObj->SPI, ipsecObj->SPI,
                    adj_int_name, ipsecObj->manualAthKey);
         }
         fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir out tmpl src %s dst %s proto %s reqid 0x%s mode tunnel\n",
                 ipsecObj->localIPAddress, local_prefixlen,
                 ipsecObj->remoteIPAddress, remote_prefixlen,
                 wanIP, ipsecObj->remoteGWAddress,
                 ipsecObj->tunMode, ipsecObj->SPI);
         fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir in tmpl src %s dst %s proto %s reqid 0x%s mode tunnel\n",
                 ipsecObj->remoteIPAddress, remote_prefixlen,
                 ipsecObj->localIPAddress, local_prefixlen,
                 ipsecObj->remoteGWAddress, wanIP,
                 ipsecObj->tunMode, ipsecObj->SPI);
         fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir fwd tmpl src %s dst %s proto %s reqid 0x%s mode tunnel\n\n",
                 ipsecObj->remoteIPAddress, remote_prefixlen,
                 ipsecObj->localIPAddress, local_prefixlen,
                 ipsecObj->remoteGWAddress, wanIP,
                 ipsecObj->tunMode, ipsecObj->SPI);

      } else {
         /* IKE mode - generate swanctl.conf format */
         
         /* connections.<conn> section */
         fprintf(fp_conf, "  %s {\n", sanitizedName);
         
         /* IKE version: ikev1 or ikev2 */
         if (strcmp(ipsecObj->keyExM, "auto") == 0) {
            fprintf(fp_conf, "    version = 1\n");
         } else {
            fprintf(fp_conf, "    version = 2\n");
         }
         
         fprintf(fp_conf, "    mobike = no\n");
         fprintf(fp_conf, "    local_addrs = %s\n", wanIP);
         fprintf(fp_conf, "    remote_addrs = %s\n", ipsecObj->remoteGWAddress);
         
         /* Phase 1 Settings */
         if (strcmp(ipsecObj->keyExM, "auto") == 0 && 
             strcmp(ipsecObj->ph1Mode, "main") != 0) {
            fprintf(fp_conf, "    aggressive = yes\n");
         }
         
         fprintf(fp_conf, "    rekey_time = %ds\n", ipsecObj->ph1KeyTime);
         fprintf(fp_conf, "    proposals = %s-%s-%s\n", 
                 ipsecObj->ph1EncryptionAlo,
                 ipsecObj->ph1IntegrityAlgo, 
                 ipsecObj->ph1DHGroup);
         
         /* local section */
         fprintf(fp_conf, "    local {\n");
         fprintf(fp_conf, "      id = %s\n", wanIP);
         if (strcmp(ipsecObj->authM, "pre_shared_key") == 0) {
            fprintf(fp_conf, "      auth = psk\n");
         } else if (strcmp(ipsecObj->authM, "certificate") == 0) {
            fprintf(fp_conf, "      auth = pubkey\n");
            fprintf(fp_conf, "      certs = /var/cert/%s.cert\n", ipsecObj->certificateName);
         }
         fprintf(fp_conf, "    }\n");
         
         /* remote section */
         fprintf(fp_conf, "    remote {\n");
         fprintf(fp_conf, "      id = %s\n", ipsecObj->remoteGWAddress);
         if (strcmp(ipsecObj->authM, "pre_shared_key") == 0) {
            fprintf(fp_conf, "      auth = psk\n");
         } else if (strcmp(ipsecObj->authM, "certificate") == 0) {
            fprintf(fp_conf, "      auth = pubkey\n");
         }
         fprintf(fp_conf, "    }\n");
         
         /* children section */
         fprintf(fp_conf, "    children {\n");
         fprintf(fp_conf, "      %s-child {\n", sanitizedName);
         fprintf(fp_conf, "        local_ts = %s/%d\n", 
                 ipsecObj->localIPAddress, local_prefixlen);
         fprintf(fp_conf, "        remote_ts = %s/%d\n", 
                 ipsecObj->remoteIPAddress, remote_prefixlen);
         fprintf(fp_conf, "        rekey_time = %d\n", ipsecObj->ph2KeyTime);
         fprintf(fp_conf, "        close_action = trap\n");
         fprintf(fp_conf, "        dpd_action = trap\n");
         fprintf(fp_conf, "        start_action = start\n");
         
         /* Phase 2 Settings - ESP/AH proposals */
         adj_int_name = ipsecObj->ph2IntegrityAlgo;
         if (strncmp(adj_int_name, old_algo_hmac_prefix, 
                     strlen(old_algo_hmac_prefix)) == 0) {
            adj_int_name += strlen(old_algo_hmac_prefix)+1;
         }
         adj_enc_name = ipsecObj->ph2EncryptionAlo;
         if (0 == strcmp(adj_enc_name, "null_enc")) {
            adj_enc_name = "null";
         }
         
         if(strcmp(ipsecObj->tunMode, "esp") == 0) {
            fprintf(fp_conf, "        esp_proposals = %s-%s", adj_enc_name, adj_int_name);
         } else {
            fprintf(fp_conf, "        ah_proposals = %s", adj_int_name);
         }
         
         if (strcmp(ipsecObj->perfectFSEn, "enable") == 0) {
            fprintf(fp_conf, "-%s", ipsecObj->ph2DHGroup);
         }
         fprintf(fp_conf, "\n");
         
         /* Close children.<child> */
         fprintf(fp_conf, "      }\n");
         /* Close children */
         fprintf(fp_conf, "    }\n");
         /* Close connections.<conn> */
         fprintf(fp_conf, "  }\n");
      }

      if ((1 == isIpV4) && (1 == firewall)) {
         char cmd[BUFLEN_256];
#ifndef SUPPORT_NF_TABLES
         char checkCmd[BUFLEN_256];
         
         /* Check if rule already exists before inserting */
         snprintf(checkCmd, sizeof(checkCmd), 
                  "iptables -w -t nat -C POSTROUTING -s %s/%d -o %s -d %s/%d -j ACCEPT 2>/dev/null",
                  ipsecObj->localIPAddress, local_prefixlen, ipsecObj->localGwIf, 
                  ipsecObj->remoteIPAddress, remote_prefixlen);
         
         /* Only insert if rule doesn't exist (check command returns non-zero) */
         if (prctl_runCommandInShellBlocking(checkCmd) != 0)
         {
            snprintf(cmd, sizeof(cmd), "iptables -w -t nat -I POSTROUTING 1 -s %s/%d -o %s -d %s/%d -j ACCEPT",
                     ipsecObj->localIPAddress, local_prefixlen, ipsecObj->localGwIf, 
                     ipsecObj->remoteIPAddress, remote_prefixlen);
            rut_doSystemAction("rut", cmd);
         }
#else
         /* Sanitize connection name (replace spaces with dashes) to match deletion logic */
         char nftSanitizedName[128];
         size_t nft_i, nft_len = strlen(ipsecObj->connName);
         if (nft_len >= sizeof(nftSanitizedName)) nft_len = sizeof(nftSanitizedName) - 1;
         for (nft_i = 0; nft_i < nft_len; nft_i++) {
            nftSanitizedName[nft_i] = (ipsecObj->connName[nft_i] == ' ') ? '-' : ipsecObj->connName[nft_i];
         }
         nftSanitizedName[nft_len] = '\0';
         
         snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_nat Postrouting oifname %s ip saddr %s/%d ip daddr %s/%d counter accept comment \\\"Ipsec_%s_%s\\\"", 
                  ipsecObj->localGwIf, ipsecObj->localIPAddress, local_prefixlen, ipsecObj->remoteIPAddress, remote_prefixlen, 
                  ipsecObj->localGwIf, nftSanitizedName);
         rut_doSystemAction("insert-IPSEC_POSTROUTING", cmd);           
#endif
      }

      // Free the mem allocated this object by the get API.
      cmsObj_free((void **) &ipsecObj);
   }

   /* Close connections section */
   fprintf(fp_conf, "}\n\n");

   /* Write secrets section */
   fprintf(fp_conf, "secrets {\n");
   
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (cmsObj_getNext(MDMOID_IP_SEC_CFG, &iidStack, (void **)&ipsecObj) == CMSRET_SUCCESS)
   {
      if (strcmp(ipsecObj->keyExM, "manual") != 0) {
         if (strcmp(ipsecObj->authM, "pre_shared_key") == 0) {
            wanIP[0] = '\0';
            isIpV4 = (0 != cmsUtl_strcmp(ipsecObj->ipVer, "6"));
            if (rutIPSec_getWanIP(ipsecObj->localGwIf, wanIP, &firewall, isIpV4) == CMSRET_SUCCESS) {
               fprintf(fp_conf, "  ike-%d {\n", secretIndex);
               fprintf(fp_conf, "    id-%da = %s\n", secretIndex, wanIP);
               fprintf(fp_conf, "    id-%db = %s\n", secretIndex, ipsecObj->remoteGWAddress);
               fprintf(fp_conf, "    secret = %s\n", ipsecObj->PSK);
               fprintf(fp_conf, "  }\n");
               secretIndex++;
            }
         }
         /* For certificate auth, keys are referenced in the connection section */
      }
      cmsObj_free((void **)&ipsecObj);
   }
   
   fprintf(fp_conf, "}\n");

   fclose(fp_conf);
   fclose(fp_setkey);

   prctl_runCommandInShellBlocking("chmod a+x /var/ipsec/setkey.sh");
   
   ret_ipsecConfig_igd = CMSRET_SUCCESS;
#endif

   return CMSRET_SUCCESS;
}

/* Helper function to check if charon daemon is running */
static UBOOL8 rutIPSec_isCharonRunning_igd(UINT32* charon_pid)
{
   char buffer[128];
   FILE *fp = NULL;
   UBOOL8 running = FALSE;

   fp = popen("pidof charon", "r");
   if (!fp) {
      return FALSE;
   }
   
   if (fgets(buffer, sizeof(buffer), fp) != NULL) {
      if (charon_pid) {
         *charon_pid = (UINT32)atoi(buffer);
      }
      running = TRUE;
   }
   pclose(fp);
   return running;
}

/* Helper function to launch charon daemon */
static CmsRet rutIPSec_launchCharon_igd(int numTunnels)
{
   const char *prefix = "/libexec/ipsec";
   char args[128] = {};
   int pid_charon = 0;
   CmsRet ret;

   ret = prctl_launchApp(prefix, "charon", args, &pid_charon);
   if (ret != CMSRET_SUCCESS) {
      cmsLog_error("Failed to launch the IKE daemon: ret=%d", ret);
      return ret;
   }
   cmsLog_debug("The IKE daemon launched: %d", pid_charon);
   sleep(1);
   return CMSRET_SUCCESS;
}

/* Helper function to terminate charon daemon */
static void rutIPSec_terminateCharon_igd(UBOOL8 daemonRunning, UINT32 pid)
{
   if (daemonRunning) {
      SpawnedProcessInfo procInfo;
      CollectProcessInfo collectInfo;
      CmsRet ret;     

      prctl_runCommandInShellWithTimeout((char*)"killall swanctl 2> /dev/null");
      prctl_runCommandInShellWithTimeout((char*)"killall charon 2> /dev/null");

      memset(&procInfo, 0, sizeof(procInfo));  
      collectInfo.collectMode = COLLECT_PID_TIMEOUT;
      collectInfo.pid = pid;
      collectInfo.timeout = 20;
      ret = prctl_collectProcess(&collectInfo, &procInfo);
      if (ret == CMSRET_SUCCESS) {
         cmsLog_debug("The process %d collected with state: %d", pid, procInfo.status);
      }
   }
}

/* Helper function to initiate child SAs using swanctl */
static CmsRet rutIPSec_initiateChildSAs_igd(void)
{
#ifdef DMP_X_BROADCOM_COM_IPSEC_1
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   IPSecCfgObject *ipsecObj = NULL;
   char sanitizedName[128];
   char cmd[256];

   /* Load all connections and secrets */
   prctl_runCommandInShellWithTimeout((char*)"swanctl --load-all > /dev/null 2>&1");

   while (cmsObj_getNext(MDMOID_IP_SEC_CFG, &iidStack, (void **)&ipsecObj) == CMSRET_SUCCESS)
   {
      if (strcmp(ipsecObj->keyExM, "manual") != 0) {
         rutIPSec_sanitizeConnName(ipsecObj->connName, sanitizedName, sizeof(sanitizedName));
         if (genutil_validateCmdArg(sanitizedName)) {
            snprintf(cmd, sizeof(cmd), "swanctl --initiate --child %s-child > /dev/null 2>&1 &", sanitizedName);
            prctl_runCommandInShellWithTimeout(cmd);
            cmsLog_debug("Initiate child %s-child", sanitizedName);
         } else {
            cmsLog_error("Unsafe connection name %s, skipping initiation", sanitizedName);
         }
      }
      cmsObj_free((void **)&ipsecObj);
   }
#endif
   return CMSRET_SUCCESS;
}

CmsRet rutIPSec_restart_igd(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UINT32 charon_pid = 0;
   int numTunnels;
   UBOOL8 daemonRunning;

   daemonRunning = rutIPSec_isCharonRunning_igd(&charon_pid);
   numTunnels = rutIPSec_numTunnelEntries();

   cmsLog_debug("numTunnels: %d, charon running: %s", 
                numTunnels, daemonRunning ? "yes" : "no");

   /* Also stop old ipsec starter if running */
   prctl_runCommandInShellWithTimeout("ipsec stop 2>/dev/null");
   
   /* Terminate existing charon */
   rutIPSec_terminateCharon_igd(daemonRunning, charon_pid);
   sleep(1);

   if (numTunnels == 0) {
      prctl_runCommandInShellBlocking("ip xfrm state flush");
      prctl_runCommandInShellBlocking("ip xfrm policy flush");
      return ret;
   }

   prctl_runCommandInShellBlocking("ip xfrm state flush");
   prctl_runCommandInShellBlocking("ip xfrm policy flush");
   
   /* Run setkey for manual mode tunnels */
   prctl_runCommandInShellBlocking("/var/ipsec/setkey.sh");

   /* Launch charon daemon and initiate IKE tunnels */
   if (ret_ipsecConfig_igd == CMSRET_SUCCESS) {
      ret = rutIPSec_launchCharon_igd(numTunnels);
      if (ret == CMSRET_SUCCESS) {
         cmsLog_debug("The IKE daemon is launched successfully");
         rutIPSec_initiateChildSAs_igd();
      }
   }

   return ret;
}

void rutIPSec_deleteTunnelRules_igd(const IPSecCfgObject *ipsecObj)
{
   char sanitizedName[128];
   size_t i, len;

   if (!ipsecObj || !ipsecObj->enable) return;

   /* Sanitize connection name */
   len = strlen(ipsecObj->connName);
   if (len >= sizeof(sanitizedName)) len = sizeof(sanitizedName) - 1;
   for (i = 0; i < len; i++) {
      sanitizedName[i] = (ipsecObj->connName[i] == ' ') ? '-' : ipsecObj->connName[i];
   }
   sanitizedName[len] = '\0';

   /* Validate fields to prevent command injection */
   if ((ipsecObj->localIPAddress && !genutil_validateIpAddress(ipsecObj->localIPAddress)) ||
       (ipsecObj->remoteIPAddress && !genutil_validateIpAddress(ipsecObj->remoteIPAddress)) ||
       (ipsecObj->localGwIf && !genutil_validateIfname(ipsecObj->localGwIf)) ||
       (!genutil_validateCmdArg(sanitizedName))) {
      cmsLog_error("Unsafe fields detected in delete rule, skipping shell execution");
      return;
   }

#ifndef SUPPORT_NF_TABLES
   char cmd[BUFLEN_512];
   int local_prefixlen, remote_prefixlen;
   int isIpV4;

   /* Check if IPv4 or IPv6 */
   isIpV4 = (strchr(ipsecObj->localIPAddress, ':') == NULL);

   /* Calculate prefix lengths - must match the logic used during insertion */
   if (isIpV4) {
      if (strcmp(ipsecObj->localIPMode, "subnet") == 0) {
         local_prefixlen = rutIPSec_calPrefixLen(ipsecObj->localMask);
      } else {
         local_prefixlen = 32;
      }
      if (strcmp(ipsecObj->remoteIPMode, "subnet") == 0) {
         remote_prefixlen = rutIPSec_calPrefixLen(ipsecObj->remoteMask);
      } else {
         remote_prefixlen = 32;
      }
   } else {
      if (strcmp(ipsecObj->localIPMode, "subnet") == 0) {
         local_prefixlen = atoi(ipsecObj->localMask);
      } else {
         local_prefixlen = 128;
      }
      if (strcmp(ipsecObj->remoteIPMode, "subnet") == 0) {
         remote_prefixlen = atoi(ipsecObj->remoteMask);
      } else {
         remote_prefixlen = 128;
      }
   }

   /* Delete the iptables rule */
   snprintf(cmd, sizeof(cmd),
            "iptables -w -t nat -D POSTROUTING -s %s/%d -o %s -d %s/%d -j ACCEPT 2>/dev/null",
            ipsecObj->localIPAddress, local_prefixlen,
            ipsecObj->localGwIf,
            ipsecObj->remoteIPAddress, remote_prefixlen);
   
   cmsLog_debug("Deleting IPSec iptables rule: %s", cmd);
   prctl_runCommandInShellBlocking(cmd);
#else
   /* Delete nftables rule by comment (comment format: Ipsec_<interface>_<connName>) */
   char comment[256];
   
   /* Build comment string to match insertion format */
   snprintf(comment, sizeof(comment), "Ipsec_%s_%s", ipsecObj->localGwIf, sanitizedName);
   
   /* Use remove_nft_rules_by_comment to delete the specific rule */
   cmsLog_debug("Deleting IPSec nftables rule with comment: %s", comment);
   remove_nft_rules_by_comment("ip ip_nat", "Postrouting", comment);
#endif
}

#endif /* SUPPORT_IPSEC */
