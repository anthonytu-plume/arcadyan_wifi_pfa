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
#include <errno.h>
#include <signal.h>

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
#include "rut_nftables.h"
#include "genutil_validate.h"

#ifdef DMP_DEVICE2_IPSEC_1

enum {
   KEYEXCH_MODE_AUTO = 0,
   KEYEXCH_MODE_V2,
   KEYEXCH_MODE_MANUAL,
};

#define IPSEC_STARTINDEX	1

/* Allow the same overall stop window as strongSwan's starter. */
#define IKE_STOP_TIMEOUT_MS (10 * MSECS_IN_SEC)

static CmsRet ret_ipsecConfig = CMSRET_SUCCESS;

extern int rutIPSec_numTunnelEntries_dev2();
static const char* rutIPsec_getConnName(const char* tunnel_name, char* conn_name, UINT32 nameLen);

static UBOOL8 IsWanIntf(const char* intfName)
{
#ifdef SUPPORT_IPSEC_OVER_LAN
   UBOOL8 wanIntf = FALSE;
   InstanceIdStack iidStack;
   INIT_INSTANCE_ID_STACK(&iidStack);
   Dev2IpInterfaceObject *ipIntf=NULL;

   while (!wanIntf && (cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipIntf) == CMSRET_SUCCESS))
   {
      if (ipIntf->X_BROADCOM_COM_Upstream && (ipIntf->X_BROADCOM_COM_BridgeService==FALSE)) {
         if (cmsUtl_strcmp(ipIntf->name, intfName) == 0) {
            wanIntf = TRUE;
         }
      }
      cmsObj_free((void **)&ipIntf);
   }
   return wanIntf;
#else
   return TRUE;
#endif
}

static CmsRet rutIPSec_getLanIP_dev2(const char* lanIntf, char* lanIP, UINT32 len)
{
   Dev2BridgeObject *brObj=NULL;
   Dev2BridgePortObject *brPortObj=NULL;
   InstanceIdStack brIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack brPortIidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 foundPort = FALSE;
   UBOOL8 foundBridge = FALSE;
   char brName[16] = {};

   if (!lanIntf || !lanIP) {
      return CMSRET_INVALID_ARGUMENTS;
   }
   lanIP[0] = '\0';

   while (!foundBridge &&
                (cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE, &brIidStack,
                                           OGF_NO_VALUE_UPDATE,
                                           (void **) &brObj) == CMSRET_SUCCESS))
   {
      while (!foundPort &&cmsObj_getNextInSubTree(MDMOID_DEV2_BRIDGE_PORT,
                                           &brIidStack, &brPortIidStack,
                                           (void **) &brPortObj) == CMSRET_SUCCESS)
      {
         if (!brPortObj->managementPort) {
            if (!cmsUtl_strcmp(brPortObj->name, lanIntf)) {
               foundPort = TRUE;
            }
            cmsObj_free((void **) &brPortObj);
         }
      }

      if (foundPort) {
         cmsUtl_strncpy(brName, brObj->X_BROADCOM_COM_IfName, sizeof(brName));
         foundBridge = TRUE;
      }
      cmsObj_free((void **) &brObj);
   }

   if (foundBridge)
   {
      Dev2IpInterfaceObject *ipIntfObj = NULL;
      Dev2Ipv4AddressObject *ipv4Addr = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      InstanceIdStack iidStackChild = EMPTY_INSTANCE_ID_STACK;
      UBOOL8 foundIP=FALSE;

      while (!foundIP &&
           cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &iidStack,
                               OGF_NO_VALUE_UPDATE,
                               (void **) &ipIntfObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(ipIntfObj->name, brName) == 0)
         {
            foundIP = TRUE;
            if (cmsObj_getNextInSubTree(MDMOID_DEV2_IPV4_ADDRESS,
                                      &iidStack, &iidStackChild,
                                      (void **) &ipv4Addr) == CMSRET_SUCCESS)
            {
               cmsUtl_strncpy(lanIP, ipv4Addr->IPAddress, len);
               cmsObj_free((void **) &ipv4Addr);
            }
         }
         cmsObj_free((void **) &ipIntfObj);
      }

      if (lanIP[0] != '\0') {
         return CMSRET_SUCCESS;
      } else {
         return CMSRET_INTERNAL_ERROR;
      }
   }
   else
   {
      return CMSRET_OBJECT_NOT_FOUND;
   }
}

static UBOOL8 ikeDaemon_isRunning(UINT32* charon_pid)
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

static CmsRet launch_ikeDaemon(UINT32 num_ipsecTunnels)
{
   UINT32 pid_charon = 0;
   int num_threads;
   FILE *fp_conf = NULL;
   const char* config_file = "/var/ipsec/strongswan.conf";

   /* When num_ipsecTunnels is 1, number of chaon threads is 16, the default value */
   num_threads = num_ipsecTunnels + 15;

   fp_conf = fopen(config_file, "r");
   if (fp_conf) {
      fclose(fp_conf);
   } else {
      fp_conf = fopen(config_file, "w");
      if (fp_conf) {
         fprintf(fp_conf, "charon {\n");
         fprintf(fp_conf, "   threads = %d\n", num_threads);
         fprintf(fp_conf, "   make_before_break = yes\n");
         fprintf(fp_conf, "   filelog {\n");
         fprintf(fp_conf, "      charon {\n");
         fprintf(fp_conf, "         path = /var/ipsec/charon.log\n");
         fprintf(fp_conf, "         ike_name = yes\n");
         fprintf(fp_conf, "         append = no\n");
         fprintf(fp_conf, "         default = 1\n");
         fprintf(fp_conf, "         enc = 0\n");
         fprintf(fp_conf, "         net = 0\n");
         fprintf(fp_conf, "         flush_line = yes\n");
         fprintf(fp_conf, "      }\n");
         fprintf(fp_conf, "   }\n");
   
         fprintf(fp_conf, "   syslog  {\n");
         fprintf(fp_conf, "         default = -1\n");
         fprintf(fp_conf, "   }\n");
         
         fprintf(fp_conf, "}\n");
   
         fclose(fp_conf);
      }
   }

   /* The short-lived shell lets init adopt and reap charon, regardless of
    * which management process later stops it. The helper reaps the shell. */
   if (prctl_runCommandInShellBlocking("/libexec/ipsec/charon > /dev/null 2>&1 &") != 0) {
      cmsLog_error("Failed to launch the IKE daemon shell");
      return CMSRET_INTERNAL_ERROR;
   }
   sleep(1);

   if (!ikeDaemon_isRunning(&pid_charon)) {
      cmsLog_error("Failed to launch the IKE daemon (charon is not running)");
      return CMSRET_INTERNAL_ERROR;
   }

   /* Preserve the scheduling policy previously applied by prctl_launchApp. */
   prctl_runCommandInShellBlocking("rtpolicy auto proc charon >> /var/rtpolicy.log 2>&1");
   cmsLog_debug("The IKE daemon launched: %u", pid_charon);
   return CMSRET_SUCCESS;
}

static CmsRet terminate_IKEDaemon(UBOOL8 daemonRunning, UINT32 pid)
{
   if (daemonRunning) {
      CmsTimestamp startTms, nowTms;

      cmsLog_debug("Terminating IKE daemon (pid=%u)", pid);
      prctl_runCommandInShellWithTimeout((char*)"killall swanctl  2> /dev/null");
      prctl_runCommandInShellWithTimeout((char*)"killall charon  2> /dev/null");

      /* init owns charon, so waitpid here cannot collect it. Wait for init
       * to reap it before flushing XFRM or starting another instance. */
      cmsTms_get(&startTms);
      while (kill((pid_t)pid, 0) == 0 || errno != ESRCH) {
         cmsTms_get(&nowTms);
         if (cmsTms_deltaInMilliSeconds(&nowTms, &startTms) >= IKE_STOP_TIMEOUT_MS) {
            cmsLog_error("Timed out waiting for IKE daemon (pid=%u) to exit", pid);
            return CMSRET_TIMED_OUT;
         }
         usleep(100 * USECS_IN_MSEC);
      }
   }
   return CMSRET_SUCCESS;
}

static CmsRet rutIPSec_initiateChildSAs(UBOOL8 daemonRunning)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   Dev2IpsecFilterObject *filterObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   char conn_name[64];
   char cmd[128];

   if (!daemonRunning) {
      return ret;
   } 

   prctl_runCommandInShellWithTimeout((char*)"swanctl --load-all  > /dev/null 2>&1");

   while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&filterObj) == CMSRET_SUCCESS)
   {
      Dev2IpsecProfileObject *profileObj = NULL;
      MdmPathDescriptor pathDesc;

      if (!filterObj->enable) {
         goto exit_config;
      }

      INIT_PATH_DESCRIPTOR(&pathDesc);
      if (cmsMdm_fullPathToPathDescriptor(filterObj->profile, &pathDesc) != CMSRET_SUCCESS) {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s", filterObj->profile);
         goto exit_config;
      }

      if (pathDesc.oid != MDMOID_DEV2_IPSEC_PROFILE) {
         cmsLog_error("filterObj->profile %s does not reference an IPsec Profile object", filterObj->profile);
         goto exit_config;
      }

      if (cmsObj_get(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&profileObj) != CMSRET_SUCCESS) {
         cmsLog_error("Cannot get associated Profile object");
         goto exit_config;
      }

      if (!cmsUtl_strcmp(profileObj->X_BROADCOM_COM_KeyExchangeMode, "manual")) {
         goto exit_config;
      }

      rutIPsec_getConnName(filterObj->X_BROADCOM_COM_TunnelName, conn_name, sizeof(conn_name));
      snprintf(cmd, sizeof(cmd), "swanctl --initiate --child %s-child > /dev/null 2>&1 &", conn_name);
      prctl_runCommandInShellWithTimeout(cmd);
      cmsLog_debug("Initiate child %s-child", conn_name);

exit_config:
      if (profileObj) {
         cmsObj_free((void **)&profileObj);
      }
      cmsObj_free((void **)&filterObj);
   }

   return CMSRET_SUCCESS;
}

static CmsRet rutIPsec_getLeftIPAddr(Dev2IpsecProfileObject *profile, UBOOL8* firewall,
                                 UBOOL8 isIPv4,
                                 char* leftIPBuf,
                                 UINT32 bufLen)
{
   UBOOL8 is_wanIntf = IsWanIntf(profile->X_BROADCOM_COM_LocalIfName);
   if (is_wanIntf)
   {
      int fw;
      CmsRet ret = rutIPSec_getWanIP(profile->X_BROADCOM_COM_LocalIfName, leftIPBuf, &fw, isIPv4);
      if (ret == CMSRET_SUCCESS) {
         *firewall = fw;
      }

      return ret;
   }
   else
   {
      return rutIPSec_getLanIP_dev2(profile->X_BROADCOM_COM_LocalIfName, leftIPBuf, bufLen);
   }
}

static const char* rutIPsec_getConnName(const char* tunnel_name, char* conn_name, UINT32 nameLen)
{
   UINT32 i; 
   UINT32 len = strlen(tunnel_name);

   snprintf(conn_name, nameLen, "%s", tunnel_name);
   for (i = 0; i < len && conn_name[i] != '\0'; i++) {
      if (!((conn_name[i] >= 'A' && conn_name[i] <= 'Z') ||
            (conn_name[i] >= 'a' && conn_name[i] <= 'z') ||
            (conn_name[i] >= '0' && conn_name[i] <= '9') ||
            conn_name[i] == '_' || conn_name[i] == '-')) {
         conn_name[i] = '-';
      }
   }

   return conn_name;
}

static UBOOL8 rutIPSec_isValidHexKey(const char *key)
{
   const char *p = key;

   if (key == NULL || *key == '\0')
   {
      return FALSE;
   }

   while (*p != '\0')
   {
      if (!isxdigit((unsigned char)*p))
      {
         return FALSE;
      }
      p++;
   }

   return TRUE;
}

/* Please refer to the document https://wiki.strongswan.org/projects/strongswan/wiki/Fromipsecconf */
static CmsRet rutIPSec_config_connection(FILE *fp_config, FILE* fp_setkey, Dev2IpsecFilterObject *filter,
                  Dev2IpsecProfileObject *profile, MdmPathDescriptor* pathDesc)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   char conn_name[128];
   UBOOL8 firewall = 0;
   UBOOL8 isIpV4 = TRUE, lan_ipv4 = TRUE;
   char leftIp[CMS_IPADDR_LENGTH] = {};
   char *ptr;
   int local_prefixlen, remote_prefixlen;
   UBOOL8 mode = KEYEXCH_MODE_V2;
   const char *old_algo_hmac_prefix="hmac";

   /* Possible key exchange mode: "auto", "autov2", "manual". default is "autov2" */
   if(!cmsUtl_strcmp(profile->X_BROADCOM_COM_KeyExchangeMode, "auto")) {
      mode = KEYEXCH_MODE_AUTO;
   } else if (!cmsUtl_strcmp(profile->X_BROADCOM_COM_KeyExchangeMode, "manual")) {
      mode = KEYEXCH_MODE_MANUAL;
   }

   /* Open the connections.<conn> section */
   fprintf(fp_config, "  %s {\n", rutIPsec_getConnName(filter->X_BROADCOM_COM_TunnelName, conn_name, sizeof(conn_name)));

   isIpV4 = (strchr(profile->remoteEndpoints, ':') == NULL);
   if (rutIPsec_getLeftIPAddr(profile, &firewall, isIpV4, leftIp, sizeof(leftIp)) != CMSRET_SUCCESS) {
      goto exit;
   }

   ptr = strchr(filter->sourceMask, '.');
   if (ptr != NULL && isdigit(*(ptr+1)))
   {
      local_prefixlen = rutIPSec_calPrefixLen(filter->sourceMask);
      remote_prefixlen = rutIPSec_calPrefixLen(filter->destMask);
   }
   else
   {
      local_prefixlen = atoi(filter->sourceMask);
      remote_prefixlen = atoi(filter->destMask);
   }

   if((mode == KEYEXCH_MODE_AUTO) || (mode == KEYEXCH_MODE_V2))
   {
      Ikev1CfgObject *ikeObj = NULL;
      Ikev2CfgObject *ike2Obj = NULL;
      char buf[128] = {};
      UINT32 phase1KeyTime = 0;
      UINT32 phase2KeyTime = 0;
      const char* authMethod = NULL;
      /* Actually only authentication mode psk has been verified */
      const char* auth = "psk";
      UINT32 antiReplayWin = 0;
      const char* ikesaEncpAlgo = NULL;
      const char* ikesaPrf = NULL;
      const char* ikesaDhg = NULL;
      const char* ikesaIntgAlgo = NULL;
      UBOOL8 forceEncap = FALSE;
      const char* childsaEncpAlgo = NULL;
      const char *childsaIntgAlgo = NULL;
      const char* childsaDhg = NULL;
      UBOOL8 pfsEnable;
      UBOOL8 esnEnable;
      const char* certificateName = NULL;

      if (mode == KEYEXCH_MODE_AUTO) {
         if (cmsObj_get(MDMOID_IKEV1_CFG, &pathDesc->iidStack, OGF_NO_VALUE_UPDATE, (void *)&ikeObj) == CMSRET_SUCCESS) {
            phase1KeyTime = ikeObj->phase1KeyTime;
            phase2KeyTime = ikeObj->phase2KeyTime;
            authMethod = ikeObj->authenticationMethod;
            antiReplayWin = ikeObj->phase2AntiReplayWindow;
            ikesaEncpAlgo = ikeObj->phase1AllowedEncryptionAlgorithms;
            ikesaPrf = ikeObj->phase1PseudoRandomFunction;
            ikesaDhg = ikeObj->phase1AllowedDiffieHellmanGroupTransforms;
            ikesaIntgAlgo = ikeObj->phase1AllowedIntegrityAlgorithms;
            forceEncap = ikeObj->phase2UDPE;
            childsaEncpAlgo = ikeObj->phase2AllowedEncryptionAlgorithms;
            childsaIntgAlgo = ikeObj->phase2AllowedIntegrityAlgorithms;
            childsaDhg = ikeObj->phase2AllowedDiffieHellmanGroupTransforms;
            pfsEnable = ikeObj->perfectFSEn;
            esnEnable = ikeObj->phase2ESN;
            certificateName = ikeObj->certificateName;
         } else {
            cmsLog_error("Failed to get IKEv1 configure object");
            goto exit;
         }
      }else {
         if (cmsObj_get(MDMOID_IKEV2_CFG, &pathDesc->iidStack, OGF_NO_VALUE_UPDATE, (void *)&ike2Obj) == CMSRET_SUCCESS) {
            phase1KeyTime = ike2Obj->phase1KeyTime;
            phase2KeyTime = ike2Obj->phase2KeyTime;
            authMethod = ike2Obj->authenticationMethod;
            antiReplayWin = ike2Obj->phase2AntiReplayWindow;
            ikesaEncpAlgo = ike2Obj->phase1AllowedEncryptionAlgorithms;
            ikesaPrf = ike2Obj->phase1PseudoRandomFunction;
            ikesaDhg = ike2Obj->phase1AllowedDiffieHellmanGroupTransforms;
            ikesaIntgAlgo = ike2Obj->phase1AllowedIntegrityAlgorithms;
            forceEncap = ike2Obj->phase2UDPE;
            childsaEncpAlgo = ike2Obj->phase2AllowedEncryptionAlgorithms;
            childsaIntgAlgo = ike2Obj->phase2AllowedIntegrityAlgorithms;
            childsaDhg = ike2Obj->phase2AllowedDiffieHellmanGroupTransforms;
            pfsEnable = ike2Obj->perfectFSEn;
            esnEnable = ike2Obj->phase2ESN;
            certificateName = ike2Obj->certificateName;
         } else {
            cmsLog_error("Failed to get IKEv2 configure object");
            goto exit;
         }
      }

      /* connections.<conn> section */
      fprintf(fp_config, "    unique = replace\n\n");
      fprintf(fp_config, "    version = %d\n", (mode == KEYEXCH_MODE_AUTO)? 1 : 2);
      fprintf(fp_config, "    mobike  = no\n");
      fprintf(fp_config, "    reauth_time  = 0\n\n");
      fprintf(fp_config, "    local_addrs  = %s\n", leftIp);
      fprintf(fp_config, "    remote_addrs  = %s\n", profile->remoteEndpoints);

      if ((mode == KEYEXCH_MODE_AUTO) && cmsUtl_strcmp(ikeObj->phase1Mode, "main")) {
         fprintf(fp_config, "    aggressive = yes\n"); //insecure!!. the default value is "no"
      }
      
      if (phase1KeyTime) {
         fprintf(fp_config, "    rekey_time  = %ds\n", phase1KeyTime);
      }

      if ((!cmsUtl_strcmp(ikesaEncpAlgo, "aes128gcm16")) ||(!cmsUtl_strcmp(ikesaEncpAlgo, "aes256gcm16")))
      {
         fprintf(fp_config, "    proposals = %s-%s-%s\n", ikesaEncpAlgo, ikesaPrf, ikesaDhg);
      } else {
         fprintf(fp_config, "    proposals = %s-%s-%s\n", ikesaEncpAlgo, ikesaIntgAlgo, ikesaDhg);
      }

      if (forceEncap) {
         fprintf(fp_config, "    encap = yes\n");
      }      

      if (authMethod && !cmsUtl_strcmp(authMethod, "certificate") ) {
         auth = "pubkey";
      }

      /* "local" section */
      fprintf(fp_config, "    local {\n");
      fprintf(fp_config, "      id = %s\n", leftIp);
      fprintf(fp_config, "      auth = %s\n", auth);
      if (!cmsUtl_strcmp(authMethod, "pubkey")) {
         if (certificateName == NULL || strchr(certificateName, '/') != NULL ||
             strstr(certificateName, "..") != NULL) {
            cmsLog_error("Invalid certificateName");
         } else {
            fprintf(fp_config, "      certs  = /var/cert/%s.priv\n", certificateName);
         }
      }
      fprintf(fp_config, "    }\n");

      /* "remote" section */
      fprintf(fp_config, "    remote {\n");
      fprintf(fp_config, "      id = %s\n", profile->remoteEndpoints);
      if (auth) {
         fprintf(fp_config, "      auth = %s\n", auth);
      }
      fprintf(fp_config, "    }\n");

      /* "children" section */
      fprintf(fp_config, "    children {\n");
      fprintf(fp_config, "      %s-child {\n", conn_name);

      if (filter->X_BROADCOM_COM_L2TP_over_IPSec) {
         fprintf(fp_config, "        mode = transport\n");
         if (filter->X_BROADCOM_COM_LNS_L2TP_PORT) {
            snprintf(buf, sizeof(buf), "%s/32[udp/%d]", leftIp, DEFAULT_L2TP_PORT);
            fprintf(fp_config, "        local_ts = %s\n", buf);
            snprintf(buf, sizeof(buf), "%s/32[udp]", profile->remoteEndpoints);
            fprintf(fp_config, "        remote_ts = %s\n", buf);
         } else {
            snprintf(buf, sizeof(buf), "%s/32[udp]", leftIp);
            fprintf(fp_config, "        local_ts = %s\n", buf);
            snprintf(buf, sizeof(buf), "%s/32[udp/%d]", profile->remoteEndpoints, DEFAULT_L2TP_PORT);
            fprintf(fp_config, "        remote_ts = %s\n", buf);
         }
      } else {
         snprintf(buf, sizeof(buf), "%s/%d", filter->sourceIP, local_prefixlen);
         fprintf(fp_config, "        local_ts = %s\n", buf);
         snprintf(buf, sizeof(buf), "%s/%d", filter->destIP, remote_prefixlen);
         fprintf(fp_config, "        remote_ts = %s\n", buf);
      }

      if (phase2KeyTime) {
         fprintf(fp_config, "        rekey_time = %d\n", phase2KeyTime);
      }
      if (antiReplayWin) {
         fprintf(fp_config, "        replay_window = %d\n", antiReplayWin);
      }
      fprintf(fp_config, "        close_action = restart\n");
      fprintf(fp_config, "        dpd_action = trap\n");
      fprintf(fp_config, "        start_action = trap\n");

      /* Adjust algo name for backward compatibility */
      if (!cmsUtl_strncmp(childsaIntgAlgo, old_algo_hmac_prefix, strlen(old_algo_hmac_prefix))) {
         childsaIntgAlgo += strlen(old_algo_hmac_prefix)+1;
      }
      if (!cmsUtl_strcmp(childsaEncpAlgo, "null_enc")) {
         childsaEncpAlgo = "null";
      }      
      if (!cmsUtl_strcmp(profile->protocol, "ESP")) {
         if ((!cmsUtl_strcmp(childsaEncpAlgo, "aes128gcm16")) ||(!cmsUtl_strcmp(childsaEncpAlgo, "aes256gcm16") )) {
            fprintf(fp_config, "        esp_proposals = %s", childsaEncpAlgo);
         } else {
            fprintf(fp_config, "        esp_proposals = %s-%s", childsaEncpAlgo, childsaIntgAlgo);
         }
      } else {
         fprintf(fp_config, "        ah_proposals = %s", childsaIntgAlgo);
      }
      if (pfsEnable) {
         fprintf(fp_config, "-%s", childsaDhg);
      }
      if (esnEnable) {
         fprintf(fp_config, "-esn");
      }
      /* close esp or ah proposals */
      fprintf(fp_config, "\n");

      if ( isIpV4 &&  firewall) {
         //TODO
         //fprintf(fp_config, "        updown=/usr/local/libexec/ipsec/_updown iptables");
      }

      /* Close the child setion */
      fprintf(fp_config, "      }\n");
      /* Close the  children section */
      fprintf(fp_config, "    }\n");

      if (ikeObj) {
         cmsObj_free((void **)&ikeObj);
      }
      if (ike2Obj) {
      	cmsObj_free((void **)&ike2Obj);
      }

      /* If this is a Host-to-Host tunnel protecting the gateway WAN IPs (/32 or /128),
       * add XFRM allow policies for IKE (UDP 500) and NAT-T/DPD (UDP 4500) with
       * priority 100 to prevent traffic from being trapped or dropped by IPsec policy.
       */
      if (fp_setkey && filter->sourceIP && filter->destIP &&
          leftIp[0] != '\0' && profile->remoteEndpoints)
      {
         UBOOL8 isHostToHost = FALSE;

         if ((isIpV4 && local_prefixlen == 32 && remote_prefixlen == 32) ||
             (!isIpV4 && local_prefixlen == 128 && remote_prefixlen == 128))
         {
            if (!cmsUtl_strcmp(filter->sourceIP, leftIp) &&
                !cmsUtl_strcmp(filter->destIP, profile->remoteEndpoints))
            {
               isHostToHost = TRUE;
            }
         }

         if (isHostToHost)
         {
            int family = isIpV4 ? AF_INET : AF_INET6;
            if (cmsUtl_isValidIpAddress(family, leftIp) &&
                cmsUtl_isValidIpAddress(family, profile->remoteEndpoints))
            {
               cmsLog_notice("Host-to-Host IPsec tunnel (%s <-> %s): adding XFRM allow policies for UDP 500/4500",
                             leftIp, profile->remoteEndpoints);
               fprintf(fp_setkey, "ip xfrm policy add src %s dst %s proto udp dport 4500 dir out priority 100 action allow\n",
                       leftIp, profile->remoteEndpoints);
               fprintf(fp_setkey, "ip xfrm policy add src %s dst %s proto udp dport 500 dir out priority 100 action allow\n",
                       leftIp, profile->remoteEndpoints);
               fprintf(fp_setkey, "ip xfrm policy add src %s dst %s proto udp dport 4500 dir in priority 100 action allow\n",
                       profile->remoteEndpoints, leftIp);
               fprintf(fp_setkey, "ip xfrm policy add src %s dst %s proto udp dport 500 dir in priority 100 action allow\n\n",
                       profile->remoteEndpoints, leftIp);
            }
            else
            {
               cmsLog_error("Invalid IP address for Host-to-Host xfrm policy: leftIp=%s remoteEndpoints=%s",
                            leftIp, profile->remoteEndpoints);
            }
         }
      }
   }
   else if (mode == KEYEXCH_MODE_MANUAL)
   {
      ManualModeCfgObject *manualObj = NULL;
      const char* intg_algo;
      const char* encp_algo;
      const char *proto;

      if (cmsObj_get(MDMOID_MANUAL_MODE_CFG, &pathDesc->iidStack,
                     OGF_NO_VALUE_UPDATE, (void *)&manualObj) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get manual mode configure object");
         goto exit;
      }

      intg_algo = manualObj->allowedIntegrityAlgorithms;
      if (cmsUtl_strncmp(intg_algo, old_algo_hmac_prefix, strlen(old_algo_hmac_prefix)) == 0) {
            intg_algo += strlen(old_algo_hmac_prefix)+1;
      }
      encp_algo = manualObj->allowedEncryptionAlgorithms;
      if (0 == cmsUtl_strcmp(encp_algo, "des-cbc")) {
         encp_algo = "des";
      } else if (0 == cmsUtl_strcmp(encp_algo, "3des-cbc")) {
         encp_algo = "des3_ede";
      } else if (0 == cmsUtl_strcmp(encp_algo, "aes-cbc")) {
            encp_algo = "aes";
      }

      /* Reject shell-unsafe or invalid content before writing to setkey.sh (command-injection guard)
       * In ESP mode, encryptionKey and encp_algo are mandatory.
       * authenticationKey, intg_algo, remoteEndpoints, IP addresses, and leftIp are mandatory in all modes.
       * Keys must be strictly hexadecimal. */
      if ((!cmsUtl_strcmp(profile->protocol, "ESP") &&
           (!rutIPSec_isValidHexKey(manualObj->encryptionKey) || !genutil_validateCmdArg(encp_algo))) ||
          (!IS_EMPTY_STRING(manualObj->encryptionKey) && !rutIPSec_isValidHexKey(manualObj->encryptionKey)) ||
          (!IS_EMPTY_STRING(encp_algo) && !genutil_validateCmdArg(encp_algo)) ||
          !rutIPSec_isValidHexKey(manualObj->authenticationKey) ||
          !genutil_validateServerAddress(profile->remoteEndpoints) ||
          !genutil_validateIpAddress(filter->sourceIP) ||
          !genutil_validateIpAddress(filter->destIP) ||
          !genutil_validateCmdArg(intg_algo) ||
          !genutil_validateIpAddress(leftIp))
      {
         cmsLog_error("Invalid character in IPSec manual-mode parameter, rejecting config");
         cmsObj_free((void **)&manualObj);
         goto exit;
      }

      if (!cmsUtl_strcmp(profile->protocol, "ESP")) {
         proto = "esp";
         fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%x reqid 0x%x mode tunnel enc %s 0x%s auth %s 0x%s\n",
                     leftIp, profile->remoteEndpoints, proto,
                     manualObj->SPI, manualObj->SPI,
                     encp_algo, manualObj->encryptionKey,
                     intg_algo, manualObj->authenticationKey);
         fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%x reqid 0x%x mode tunnel enc %s 0x%s auth %s 0x%s\n",
                    profile->remoteEndpoints, leftIp, proto,
                    manualObj->SPI, manualObj->SPI,
                    encp_algo, manualObj->encryptionKey,
                    intg_algo, manualObj->authenticationKey);
      } else {
         proto = "ah";
         fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%x reqid 0x%x mode tunnel auth %s 0x%s\n",
                    leftIp, profile->remoteEndpoints, proto,
                    manualObj->SPI, manualObj->SPI,
                    intg_algo, manualObj->authenticationKey);
         fprintf(fp_setkey, "ip xfrm state add src %s dst %s proto %s spi 0x%x reqid 0x%x mode tunnel auth %s 0x%s\n",
                    profile->remoteEndpoints, leftIp, proto,
                    manualObj->SPI, manualObj->SPI,
                    intg_algo, manualObj->authenticationKey);
      }

      fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir out tmpl src %s dst %s proto %s reqid 0x%x mode tunnel\n",
                 filter->sourceIP, local_prefixlen,
                 filter->destIP, remote_prefixlen,
                 leftIp, profile->remoteEndpoints,
                 proto, manualObj->SPI);
      fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir in tmpl src %s dst %s proto %s reqid 0x%x mode tunnel\n",
                 filter->destIP, remote_prefixlen,
                 filter->sourceIP, local_prefixlen, 
                 profile->remoteEndpoints, leftIp,
                 proto, manualObj->SPI);
      fprintf(fp_setkey, "ip xfrm policy add src %s/%d dst %s/%d dir fwd tmpl src %s dst %s proto %s reqid 0x%x mode tunnel\n\n",
                 filter->destIP, remote_prefixlen,
                 filter->sourceIP, local_prefixlen, 
                 profile->remoteEndpoints, leftIp,
                 proto, manualObj->SPI);      

      cmsObj_free((void **)&manualObj);
   }

   lan_ipv4 = (strchr(filter->sourceIP, ':') == NULL);
   if ( (isIpV4 == TRUE) && (1 == firewall) && (lan_ipv4 == TRUE)) {
      char cmd[BUFLEN_256];
      if (!cmsUtl_isValidIpAddress(AF_INET, filter->sourceIP) ||
          !cmsUtl_isValidIpAddress(AF_INET, filter->destIP) ||
          !genutil_validateIfname(profile->X_BROADCOM_COM_LocalIfName) ||
          !genutil_validateShellSafeRelaxed(filter->X_BROADCOM_COM_TunnelName))
      {
         cmsLog_error("Invalid character in IPSec filter/profile parameters");
         goto exit;
      }
#ifndef SUPPORT_NF_TABLES    
      snprintf(cmd, sizeof(cmd), "iptables -w -t nat -I POSTROUTING 1 -s %s/%d -o %s -d %s/%d -j ACCEPT",
               filter->sourceIP, local_prefixlen,
               profile->X_BROADCOM_COM_LocalIfName, 
               filter->destIP, remote_prefixlen);          
      rut_doSystemAction("rut", cmd);
#else
      snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_nat Postrouting oifname %s ip saddr %s/%d ip daddr %s/%d counter accept comment \\\"Ipsec_%s_%s\\\"", 
               profile->X_BROADCOM_COM_LocalIfName,
               filter->sourceIP, local_prefixlen,
               filter->destIP, remote_prefixlen,
               profile->X_BROADCOM_COM_LocalIfName,
               filter->X_BROADCOM_COM_TunnelName);
      rut_doSystemAction("insert-IPSEC_POSTROUTING", cmd);
#endif
   }

   ret = CMSRET_SUCCESS;

exit:
   /* Close the connections.<conn> section */
   fprintf(fp_config, "  }\n");
   return ret;
}


/* The caller should make sure the fp_conf != NULL */
static CmsRet rutIPSec_config_connections(FILE *fp_conf, FILE* fp_setkey)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpsecFilterObject *filterObj = NULL;

   fprintf(fp_conf, "connections {\n");

   while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &iidStack, 
                                    OGF_NO_VALUE_UPDATE, (void **)&filterObj) == CMSRET_SUCCESS)
   {
      Dev2IpsecProfileObject *profileObj = NULL;
      MdmPathDescriptor pathDesc;

      if (filterObj->enable != TRUE) {
         cmsObj_free((void **)&filterObj);
         continue;
      }

      INIT_PATH_DESCRIPTOR(&pathDesc);
      if (cmsMdm_fullPathToPathDescriptor(filterObj->profile, &pathDesc) != CMSRET_SUCCESS) {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s", filterObj->profile);
         goto exit_conn_cfg;
      }

      if (pathDesc.oid != MDMOID_DEV2_IPSEC_PROFILE) {
         cmsLog_error("filterObj->profile %s does not reference an IPsec Profile object", filterObj->profile);
         goto exit_conn_cfg;
      }

      if (cmsObj_get(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&profileObj) != CMSRET_SUCCESS) {
         cmsLog_error("Cannot get associated Profile object");
         goto exit_conn_cfg;
      }

      ret = rutIPSec_config_connection(fp_conf, fp_setkey, filterObj, profileObj, &pathDesc);
      if (ret != CMSRET_SUCCESS) {
         cmsLog_notice("Failed to configure IPsec connection %s. ret=%d", filterObj->X_BROADCOM_COM_TunnelName, ret);
      }

exit_conn_cfg:
      cmsObj_free((void **)&filterObj);
      if (profileObj) {
         cmsObj_free((void **)&profileObj);
      }

      if (ret) {
         break;
      }
   }

   fprintf(fp_conf, "}\n\n");
   return ret;
}

static CmsRet rutIPSec_config_secrets(FILE *fp_conf)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   Dev2IpsecFilterObject *filterObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 mode = KEYEXCH_MODE_AUTO;
   UBOOL8 firewall = 0;
   UBOOL8 isIpV4 = TRUE;
   char leftIp[CMS_IPADDR_LENGTH] = {};
   const char* psk = NULL;
   Ikev1CfgObject *ikeObj = NULL;
   Ikev2CfgObject *ike2Obj = NULL;
   UINT32 index = IPSEC_STARTINDEX;

   fprintf(fp_conf, "secrets {\n");

   while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &iidStack, 
                                    OGF_NO_VALUE_UPDATE, (void **)&filterObj) == CMSRET_SUCCESS)
   {
      Dev2IpsecProfileObject *profileObj = NULL;
      MdmPathDescriptor pathDesc;

      mode = KEYEXCH_MODE_AUTO;
      psk = NULL;

      if (!filterObj->enable) {
         goto exit_config;
      }

      INIT_PATH_DESCRIPTOR(&pathDesc);
      if (cmsMdm_fullPathToPathDescriptor(filterObj->profile, &pathDesc) != CMSRET_SUCCESS) {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s", filterObj->profile);
         goto exit_config;
      }

      if (pathDesc.oid != MDMOID_DEV2_IPSEC_PROFILE) {
         cmsLog_error("filterObj->profile %s does not reference an IPsec Profile object", filterObj->profile);
         goto exit_config;
      }

      if (cmsObj_get(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&profileObj) != CMSRET_SUCCESS) {
         cmsLog_error("Cannot get associated Profile object");
         goto exit_config;
      }

      isIpV4 = (strchr(profileObj->remoteEndpoints, ':') == NULL);
      if ((ret = rutIPsec_getLeftIPAddr(profileObj, &firewall, isIpV4, leftIp, sizeof(leftIp))) != CMSRET_SUCCESS) {
         goto exit_config;
      }

      if(!cmsUtl_strcmp(profileObj->X_BROADCOM_COM_KeyExchangeMode, "autov2")) {
         mode = KEYEXCH_MODE_V2;
      } else if (!cmsUtl_strcmp(profileObj->X_BROADCOM_COM_KeyExchangeMode, "manual")) {
         mode = KEYEXCH_MODE_MANUAL;
      }

      if (mode == KEYEXCH_MODE_AUTO) {
         if (cmsObj_get(MDMOID_IKEV1_CFG, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&ikeObj) == CMSRET_SUCCESS) {
            if (!cmsUtl_strcmp(ikeObj->authenticationMethod, "pre_shared_key")) {
               psk = ikeObj->preSharedKey;
            }
         }
      } else if (mode == KEYEXCH_MODE_V2) {
         if (cmsObj_get(MDMOID_IKEV2_CFG, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&ike2Obj) == CMSRET_SUCCESS) {
            if (!cmsUtl_strcmp(ike2Obj->authenticationMethod, "pre_shared_key")) {
               psk = ike2Obj->preSharedKey;
            }
         }
      }

      if (psk) {
         fprintf(fp_conf, "  ike-%d {\n", index);
         fprintf(fp_conf, "    id-%da =  %s\n", index, leftIp);
         fprintf(fp_conf, "    id-%db =  %s\n", index, profileObj->remoteEndpoints);
         fprintf(fp_conf, "    secret =  %s\n", psk);
         fprintf(fp_conf, "  }\n");
         index++;
      }
      /* For RSA authentiction with X.509 certificates, configure this in connections.<conn>.local and remote section */      

exit_config:
      if (ikeObj) {
         cmsObj_free((void **)&ikeObj);
      }
       if (ike2Obj) {
         cmsObj_free((void **)&ike2Obj);
      }      
      if (profileObj) {
         cmsObj_free((void **)&profileObj);
      }
      cmsObj_free((void **)&filterObj);

      if (ret != CMSRET_SUCCESS) {
         break;
      }
   }

   fprintf(fp_conf, "}\n");
   return ret;
}
#endif

CmsRet rutIPSec_config_dev2(void)
{
#ifdef DMP_DEVICE2_IPSEC_1
   CmsRet ret = CMSRET_SUCCESS;
   FILE *fp_conf = NULL, *fp_setkey = NULL;
   struct stat st;
   const char* folder_ipsec = "/var/ipsec";
   const char* config_file = "/var/ipsec/swanctl.conf";
   const char* setkey_file = "/var/ipsec/setkey.sh";
   ret = CMSRET_INTERNAL_ERROR;

   ret_ipsecConfig = CMSRET_INTERNAL_ERROR;

#ifdef SUPPORT_NF_TABLES
   /* Remove all existing IPSec nft rules before regenerating configuration
    * to avoid duplicate rules when called multiple times */
   remove_nft_rules_by_comment("ip ip_nat", "Postrouting", "Ipsec_");
#else
   /* Remove all existing IPSec iptables rules before regenerating configuration
    * to avoid duplicate rules when called multiple times.
    * Loop through all filter objects and delete their corresponding iptables rules */
   {
      InstanceIdStack tmpIidStack = EMPTY_INSTANCE_ID_STACK;
      Dev2IpsecFilterObject *tmpFilterObj = NULL;
      
      while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &tmpIidStack,
                                  OGF_NO_VALUE_UPDATE, (void **)&tmpFilterObj) == CMSRET_SUCCESS)
      {
         if (tmpFilterObj->enable)
         {
            /* Delete the iptables rule for this filter */
            rutIPSec_deleteFilterRules_dev2(tmpFilterObj);
         }
         cmsObj_free((void **)&tmpFilterObj);
      }
   }
#endif

   if (stat(folder_ipsec, &st) == -1) {
      if (mkdir(folder_ipsec, 0700)) {
         cmsLog_error("Unable to create folder %s", folder_ipsec);
         return CMSRET_INTERNAL_ERROR;
      }
   }

   fp_conf = fopen(config_file, "w");
   if (!fp_conf) {
      cmsLog_error("Unable to open file %s", config_file);
      goto exit;
   }
   /* swanctl.conf carries cleartext PSKs: restrict to root immediately */
   if (fchmod(fileno(fp_conf), 0600) != 0) {
      cmsLog_error("fchmod 0600 on swanctl.conf failed");
      goto exit;
   }

   fp_setkey = fopen(setkey_file, "w");
   if (!fp_setkey) {
      cmsLog_error("Unable to open file %s", setkey_file);
      goto exit;
   }
   /* setkey.sh carries sensitive keys and runs as root: restrict to root immediately */
   if (fchmod(fileno(fp_setkey), 0700) != 0) {
      cmsLog_error("fchmod 0700 on setkey.sh failed");
      goto exit;
   }

   fprintf(fp_setkey, "#!/bin/sh\n\n");

   ret = rutIPSec_config_connections(fp_conf, fp_setkey);
   if (ret != CMSRET_SUCCESS) {
      goto exit;
   }

   ret = rutIPSec_config_secrets(fp_conf);
   if (ret != CMSRET_SUCCESS) {
      cmsLog_error("Failed to config IPsec secrets");
      goto exit;
   }

   prctl_runCommandInShellBlocking("chmod 0700 /var/ipsec/setkey.sh");

   ret_ipsecConfig = CMSRET_SUCCESS;

exit:
   if (fp_conf) {
      fclose(fp_conf);
   }
   if (fp_setkey) {
      fclose(fp_setkey);
   }
#endif
   return CMSRET_SUCCESS;
}

CmsRet rutIPSec_activateTunnel_dev2(void)
{
   CmsRet ret = CMSRET_SUCCESS;

#ifdef DMP_DEVICE2_IPSEC_1
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2IpsecFilterObject *filterObj = NULL;

   while (cmsObj_getNextFlags(MDMOID_DEV2_IPSEC_FILTER, &iidStack, 
                 OGF_NO_VALUE_UPDATE, (void **)&filterObj) == CMSRET_SUCCESS)
   {
      if (filterObj->enable)
      {
         /* rcl handler will activate all tunnels. So break after found one */
         if ( (ret = cmsObj_set(filterObj, &iidStack)) != CMSRET_SUCCESS )
         {
            cmsLog_error("Failed to set filterObj");
         }

         cmsObj_free((void **) &filterObj);
         break;
      }

      cmsObj_free((void **)&filterObj);
   }

#endif
   return ret;
}

CmsRet rutIPSec_restart_dev2(void)
{
#ifdef DMP_DEVICE2_IPSEC_1
   CmsRet ret = CMSRET_SUCCESS;
   UINT32 charon_pid = 0;
   int current_ipsecEntries = rutIPSec_numTunnelEntries_dev2();
   UBOOL8 daemonRunning = ikeDaemon_isRunning(&charon_pid);

   cmsLog_debug("current_ipsecEntries: %d. The ike daemon is running: %s", 
               current_ipsecEntries,
               daemonRunning? "yes" : "no");

   ret = terminate_IKEDaemon(daemonRunning, charon_pid);
   if (ret != CMSRET_SUCCESS) {
      return ret;
   }

   /* Flush any existing kernel XFRM states and policies to avoid stale policies */
   prctl_runCommandInShellBlocking("ip xfrm state flush 2>/dev/null");
   prctl_runCommandInShellBlocking("ip xfrm policy flush 2>/dev/null");

   if (current_ipsecEntries == 0) {
      return CMSRET_SUCCESS;
   }

   if (ret_ipsecConfig == CMSRET_SUCCESS) {
      ret = launch_ikeDaemon(current_ipsecEntries);
      if (ret != CMSRET_SUCCESS) {
         return ret;
      }
      cmsLog_debug("The IKE daemon is launched successfully");
      /* Install manual SAs/SPs and Host-to-Host allow policies before initiating IKE */
      prctl_runCommandInShellBlocking("/var/ipsec/setkey.sh");
      rutIPSec_initiateChildSAs(ikeDaemon_isRunning(NULL));
   }

#endif
   return CMSRET_SUCCESS;
}

CmsRet rutIPSec_deleteFilterRules_dev2(const _Dev2IpsecFilterObject *filterObj)
{
#ifdef DMP_DEVICE2_IPSEC_1
   MdmPathDescriptor pathDesc;
   Dev2IpsecProfileObject *profileObj = NULL;

   if (filterObj == NULL || filterObj->X_BROADCOM_COM_TunnelName == NULL)
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   INIT_PATH_DESCRIPTOR(&pathDesc);
   if (cmsMdm_fullPathToPathDescriptor(filterObj->profile, &pathDesc) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s", filterObj->profile);
      return CMSRET_INTERNAL_ERROR;
   }

   if (pathDesc.oid != MDMOID_DEV2_IPSEC_PROFILE)
   {
      cmsLog_error("filterObj->profile %s does not reference an IPsec Profile object", filterObj->profile);
      return CMSRET_INTERNAL_ERROR;
   }

   if (cmsObj_get(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, (void *)&profileObj) != CMSRET_SUCCESS)
   {
      cmsLog_error("Cannot get associated Profile object for %s", filterObj->profile);
      return CMSRET_INTERNAL_ERROR;
   }

   if (!genutil_validateIfname(profileObj->X_BROADCOM_COM_LocalIfName) ||
       !genutil_validateShellSafeRelaxed(filterObj->X_BROADCOM_COM_TunnelName))
   {
      cmsLog_error("Invalid character in IPSec filter/profile parameters");
      cmsObj_free((void **)&profileObj);
      return CMSRET_INVALID_ARGUMENTS;
   }

#ifdef SUPPORT_NF_TABLES
   {
      char comment[BUFLEN_256];
      snprintf(comment, sizeof(comment), "Ipsec_%s_%s",
               profileObj->X_BROADCOM_COM_LocalIfName,
               filterObj->X_BROADCOM_COM_TunnelName);
      remove_nft_rules_by_comment("ip ip_nat", "Postrouting", comment);
   }
#else
   {
      char *ptr;
      int local_prefixlen, remote_prefixlen;
      char cmd[BUFLEN_256];

      if (cmsUtl_isValidIpAddress(AF_INET6, filterObj->sourceIP))
      {
         /* IPv6 filter does not have IPv4 iptables NAT postrouting rules */
         cmsObj_free((void **)&profileObj);
         return CMSRET_SUCCESS;
      }

      if (!cmsUtl_isValidIpAddress(AF_INET, filterObj->sourceIP) ||
          !cmsUtl_isValidIpAddress(AF_INET, filterObj->destIP))
      {
         cmsLog_error("Invalid IP address in IPSec filter parameters");
         cmsObj_free((void **)&profileObj);
         return CMSRET_INVALID_ARGUMENTS;
      }

      ptr = strchr(filterObj->sourceMask, '.');
      if (ptr != NULL && isdigit(*(ptr+1)))
      {
         local_prefixlen = rutIPSec_calPrefixLen(filterObj->sourceMask);
         remote_prefixlen = rutIPSec_calPrefixLen(filterObj->destMask);
      }
      else
      {
         local_prefixlen = atoi(filterObj->sourceMask);
         remote_prefixlen = atoi(filterObj->destMask);
      }

      snprintf(cmd, sizeof(cmd),
               "iptables -w -t nat -D POSTROUTING -s %s/%d -o %s -d %s/%d -j ACCEPT 2>/dev/null",
               filterObj->sourceIP, local_prefixlen,
               profileObj->X_BROADCOM_COM_LocalIfName,
               filterObj->destIP, remote_prefixlen);
      rut_doSystemAction("rutIPSec_deleteFilterRules_dev2", cmd);
   }
#endif

   cmsObj_free((void **)&profileObj);
#endif /* DMP_DEVICE2_IPSEC_1 */

   return CMSRET_SUCCESS;
}


#endif /* SUPPORT_IPSEC */
