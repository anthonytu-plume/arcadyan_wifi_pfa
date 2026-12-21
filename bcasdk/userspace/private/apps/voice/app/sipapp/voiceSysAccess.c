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
*    Filename: voiceSysAccess.c
*
****************************************************************************
*    Description:
*
*     This file contains functions that provide system access.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include "voiceSysAccess.h"
#include "cms.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "cms_mdm.h"
#include "cms_log.h"
#include "cms_strconv.h"   // For cmsUtl_parseDNS()
#include "mdm_objectid.h"
#include "cms_core.h"
#include "voiceCmInterface.h" // For MAX_STR
#include "voice.h" // for msgHandle
#include "voiceLog.h"
#ifdef BRCM_BDK_BUILD
#include "bcm_voice_sys_hal.h"
#endif /* BRCM_BDK_BUILD */
#ifdef BRCM_CMS_BUILD
#include "cms_qdm.h"
#include "sysutil_net.h" // For sysUtl_isInterfaceLinkUp()
#endif /* BRCM_CMS_BUILD */

/* ---- Private Constants -------------------------- */

/* ---- Private Types -------------------------- */

/* ---- Private Function Prototypes -------------------------- */

/* ---- Private Variables ------------------------------------ */

/* ---- Private Functions ------------------------------------ */

/* ---- External Functions ------------------------------------ */

void
voiceSysAccessGetDhcpParamsV4(const char *pIfName,
                              char *tftpServer, int tftpServerLen,
                              char *tftpFile, int tftpFileLen,
                              char *provServer, int provServerLen,
                              char *domain, int domainLen,
                              char *dnsServer1, int dnsServer1Len,
                              char *dnsServer2, int dnsServer2Len,
                              char *syslogServer, int syslogServerLen,
                              char *fqdn, int fqdnLen)
{
   voiceLogDebug("Entry");

#ifdef BRCM_BDK_BUILD
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_UNKNOWN_ERROR;

   /* get the first object */
   cmsLck_acquireLock();
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   cmsLck_releaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return;
   }

   /* This function assumes the X_BROADCOM_COM_SysAccess object will contain
    * the latest options from the system. */
   if (!strcmp(pIfName, pObj->X_BROADCOM_COM_IfName))
   {
      // tftpServer
      if (tftpServer && tftpServerLen)
      {
         snprintf(tftpServer, tftpServerLen, "%s", pObj->X_BROADCOM_COM_Ipv4NextServerIp);
      }
      // tftpFile
      if (tftpFile && tftpFileLen)
      {
         snprintf(tftpFile, tftpFileLen, "%s", pObj->X_BROADCOM_COM_Ipv4BootFileName);
      }
      // provServer
      if (provServer && provServerLen)
      {
         if (strlen(pObj->X_BROADCOM_COM_Ipv4ProvServer))
         {
            snprintf(provServer, provServerLen, "%s", pObj->X_BROADCOM_COM_Ipv4ProvServer);
         }
         else
         {
            snprintf(provServer, provServerLen, "%s", pObj->X_BROADCOM_COM_Ipv4ServerHostName);
         }
      }
      // domain
      if (domain && domainLen)
      {
         snprintf(domain, domainLen, "%s", pObj->X_BROADCOM_COM_Ipv4DomainName);
      }
      // dnsServer
      {
         char *saveptrValue = NULL;
         char *pDns1 = strtok_r(pObj->X_BROADCOM_COM_Ipv4DnsServers, ",", &saveptrValue);
         char *pDns2 = strtok_r(NULL, ",", &saveptrValue);
         if (dnsServer1 && dnsServer1Len && pDns1)
         {
            snprintf(dnsServer1, dnsServer1Len, "%s", pDns1);
         }
         if (dnsServer2 && dnsServer2Len && pDns2)
         {
            snprintf(dnsServer2, dnsServer2Len, "%s", pDns2);
         }
      }
      // syslog server
      if (syslogServer && syslogServerLen)
      {
         snprintf(syslogServer, syslogServerLen, "%s", pObj->X_BROADCOM_COM_Ipv4LogServerIp);
      }
      // fqdn
      if (fqdn && fqdnLen && '\0' != pObj->X_BROADCOM_COM_Ipv4HostName[0]
                                                                       && domain && '\0' != domain[0])
      {
         /* FQDN is created by combining hostname with domain */
         snprintf(fqdn, fqdnLen, "%s.%s", pObj->X_BROADCOM_COM_Ipv4HostName, domain);
      }
   }

   /* Free object */
   cmsObj_free((void **) &pObj);
#endif /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
   voiceLogErr("This function is not supported in CMS mode!");
#endif  /* BRCM_CMS_BUILD */
}

void
voiceSysAccessGetDhcpParamsV6(const char *pIfName,
                              char *tftpServer, int tftpServerLen,
                              char *tftpFile, int tftpFileLen,
                              char *provServer, int provServerLen,
                              char *domain, int domainLen,
                              char *dnsServer1, int dnsServer1Len,
                              char *dnsServer2, int dnsServer2Len,
                              char *syslogServer, int syslogServerLen,
                              char *fqdn, int fqdnLen)
{
   voiceLogDebug("Entry");

#ifdef BRCM_BDK_BUILD
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_UNKNOWN_ERROR;

   /* get the first object */
   cmsLck_acquireLock();
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   cmsLck_releaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr("could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return;
   }

   /* This function assumes the X_BROADCOM_COM_SysAccess object will contain
    * the latest options from the system. */
   if (!strcmp(pIfName, pObj->X_BROADCOM_COM_IfName))
   {
      // tftpServer
      if (tftpServer && tftpServerLen)
      {
         snprintf(tftpServer, tftpServerLen, "%s", pObj->X_BROADCOM_COM_Ipv6TftpServerIp);
      }
      // tftpFile
      if (tftpFile && tftpFileLen)
      {
         snprintf(tftpFile, tftpFileLen, "%s", pObj->X_BROADCOM_COM_Ipv6TftpFileName);
      }
      // provServer
      if (provServer && provServerLen)
      {
         snprintf(provServer, provServerLen, "%s", pObj->X_BROADCOM_COM_Ipv6ProvServerIp);
      }
      // domain
      if (domain && domainLen)
      {
         snprintf(domain, domainLen, "%s", pObj->X_BROADCOM_COM_Ipv6DomainName);
      }
      // dnsServer
      {
         char *saveptrValue = NULL;
         char *pDns1 = strtok_r(pObj->X_BROADCOM_COM_Ipv6DnsServers, ",", &saveptrValue);
         char *pDns2 = strtok_r(NULL, ",", &saveptrValue);
         if (dnsServer1 && dnsServer1Len && pDns1)
         {
            snprintf(dnsServer1, dnsServer1Len, "%s", pDns1);
         }
         if (dnsServer2 && dnsServer2Len && pDns2)
         {
            snprintf(dnsServer2, dnsServer2Len, "%s", pDns2);
         }
      }
      // syslog server
      if (syslogServer && syslogServerLen)
      {
         snprintf(syslogServer, syslogServerLen, "%s", pObj->X_BROADCOM_COM_Ipv6SyslogServerIp);
      }
      // fqdn
      if (fqdn && fqdnLen)
      {
         snprintf(fqdn, fqdnLen, "%s", pObj->X_BROADCOM_COM_Ipv6ClientFqdn);
      }
   }

   /* Free object */
   cmsObj_free((void **) &pObj);
#endif /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
   voiceLogErr("This function is not supported in CMS mode!");
#endif  /* BRCM_CMS_BUILD */
}

void voiceSysAccessGetIpAddrForIface(const char *pIfName,
                                     BOS_BOOL bIpv6,
                                     char *pIpAddr,
                                     int ipAddrSz)
{
#ifdef BRCM_BDK_BUILD
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   voiceCmsAcquireLock();

   /* get the first object */
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      voiceCmsReleaseLock();
      return;
   }

   /* Check if the interface name matches */
   if (!pObj->X_BROADCOM_COM_IfName || strcmp(pObj->X_BROADCOM_COM_IfName, pIfName))
   {
      /* Wrong interface name - this sometimes happen if the boundIfName has
       *                        just changed. */
      voiceLogInfo( "IF names do not match, X_BROADCOM_COM_IfName(%s), pIfName(%s)",
         pObj->X_BROADCOM_COM_IfName, pIfName);
   }
   else if (pObj->X_BROADCOM_COM_IsPhyUp)
   {
      if (bIpv6)
      {
         if (pObj->X_BROADCOM_COM_IsIpv6Up)
         {
            snprintf(pIpAddr, ipAddrSz, "%s", pObj->X_BROADCOM_COM_Ipv6Addr);
         }
      }
      else
      {
         if (pObj->X_BROADCOM_COM_IsIpv4Up)
         {
            snprintf(pIpAddr, ipAddrSz, "%s", pObj->X_BROADCOM_COM_Ipv4Addr);
         }
      }
   }

   voiceCmsReleaseLock();

   cmsObj_free((void **) &pObj);
#endif  /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
   /* This is the original CMS way (direct call into DAL).  The ifdef is not
    * necessary, but emphasizes difference from the BDK way above.
    */
   if ( !strcmp(pIfName, BRIDGEIFNAME) || sysUtl_isInterfaceLinkUp(pIfName) )
   {
      voiceCmsAcquireLock();
      if (bIpv6)
      {
         qdmIpIntf_getIpv6AddressByNameLocked(pIfName, pIpAddr);
      }
      else
      {
         qdmIpIntf_getIpv4AddressByNameLocked(pIfName, pIpAddr);
      }
      voiceCmsReleaseLock();
   }
#endif /* BRCM_CMS_BUILD */

   voiceLogDebug("pIfName(%s), bIpv6(%d), pIpAddr(%s)", pIfName, bIpv6, pIpAddr);
}

void voiceSysAccessSetFirewallRule(UINT32 id,
                                   UINT32 enable,
                                   char* ipAddr,
                                   UINT32 port,
                                   char* mask,
                                   UINT32 protocol)
{
   DAL_VOICE_PARMS parms1;
   const char* transportStrings[] = { "UDP", "TCP", "TCP or UDP" };
   char fid[48]={0};
   char ifName[CMS_IFNAME_LENGTH]={0};
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(DAL_VOICE_FIREWALL_CTL_BLK)]={0};
   DAL_VOICE_FIREWALL_CTL_BLK *fwCtlBlk = (DAL_VOICE_FIREWALL_CTL_BLK *) &(msgBuf[sizeof(CmsMsgHeader)]);
   CmsRet ret;

   if (protocol > 2)
   {
      voiceLogErr("Invalid protocol %d (must be 0-2)", protocol);
      return;
   }

   /* Get voice interface name */
   parms1.op[0 ]= parms1.op[1] = 1;
   if ( (ret = dalVoice_GetBoundIfName( &parms1, ifName, sizeof(ifName) )) != CMSRET_SUCCESS )
   {
      voiceLogErr("Failed to get bound interface name");
      return;
   }

   voiceLogDebug("ifName(%s), id(0x%08X), enable(%u), ipAddr(%s), port(%u)"
                 ", mask(%s), protocol(%u)",
                 ifName, id, enable, ipAddr, port, mask, protocol);

   /* Check to see if we are in LAN, if so, no need to proceed */
   if( !(strcmp( ifName, MDMVS_LAN )) )
   {
      voiceLogDebug( "Interface is LAN. No need for filter operations\n" );
      return;
   }

   /* Populate firewall control block */
   fwCtlBlk->enable = enable;

   if(port)
   {
      snprintf(fid, sizeof(fid), "-%x-%d", id, port);
   }
   else
   {
      snprintf(fid, sizeof(fid), "-%x", id);
   }

   snprintf(fwCtlBlk->name, sizeof(fwCtlBlk->name),
            "VoiceFilter%s", (id == DELETE_ALL) ? "" : fid);
   snprintf(fwCtlBlk->intfName, sizeof(fwCtlBlk->intfName), "%s", ifName);
   snprintf(fwCtlBlk->protocol, sizeof(fwCtlBlk->protocol), "%s", transportStrings[protocol]);
   fwCtlBlk->sourcePort = 0;
   fwCtlBlk->destinationPort = port;
   fwCtlBlk->isIpv6 = strchr(ipAddr, ':') ? TRUE : FALSE;
   snprintf(fwCtlBlk->sourceIPAddress, sizeof(fwCtlBlk->sourceIPAddress), "%s", ipAddr);
   snprintf(fwCtlBlk->sourceNetMask, sizeof(fwCtlBlk->sourceNetMask), "%s", mask);
   fwCtlBlk->destinationIPAddress[0] = '\0';
   fwCtlBlk->destinationNetMask[0] = '\0';

#ifdef BRCM_BDK_BUILD
   {
      char *buff = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(BcmVoiceSysFirewallRuleType),
                                ALLOC_ZEROIZE);
      CmsMsgHeader *msg = (CmsMsgHeader *) buff;
      BcmVoiceSysFirewallRuleType *pBody = (BcmVoiceSysFirewallRuleType *)(msg + 1);
      int nOutput = 0;

      msg->src = EID_VOICE;
      msg->dst = EID_VOICE_HAL_THREAD;
      msg->type = CMS_MSG_VOICE_BDK_SET_FIREWALL;
      msg->flags_request = 1;
      msg->dataLength = sizeof(BcmVoiceSysFirewallRuleType);

      /* Fill body */
      pBody->enable = fwCtlBlk->enable;
      nOutput = snprintf(pBody->filterName, sizeof(pBody->filterName), "%s", fwCtlBlk->name);
      if (nOutput >= sizeof(pBody->filterName))
      {
          // Truncation occurred
          voiceLogErr("truncation occurred: filterName: tried to copy %d bytes into dst buffer of size %u",
                      nOutput, sizeof(pBody->filterName));
      }
      snprintf(pBody->ifName, sizeof(pBody->ifName), "%s", fwCtlBlk->intfName);
      nOutput = snprintf(pBody->protocol, sizeof(pBody->protocol), "%s", fwCtlBlk->protocol);
      if (nOutput >= sizeof(pBody->protocol))
      {
          // Truncation occurred
          voiceLogErr("truncation occurred: protocol: tried to copy %d bytes into dst buffer of size %u",
                      nOutput, sizeof(pBody->filterName));
      }
      pBody->destinationPort = fwCtlBlk->destinationPort;
      snprintf(pBody->sourceIPAddress, sizeof(pBody->sourceIPAddress), "%s", fwCtlBlk->sourceIPAddress);
      snprintf(pBody->sourceNetMask, sizeof(pBody->sourceNetMask), "%s", fwCtlBlk->sourceNetMask);

      /* Send to call back thread, which will make the ZBus call to firewalld */
      ret = cmsMsg_send(msgHandle, msg);
      if (ret != CMSRET_SUCCESS)
      {
         voiceLogErr("firewall control request failed, ret=%d", ret);
      }

      /* Free buffer */
      cmsMem_free(buff);
   }
#endif  /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
   /* This is the original CMS way (direct call into DAL).  The ifdef is not
    * necessary, but emphasizes difference from the BDK way above.
    */
   /* Aquire Lock */
   voiceCmsAcquireLock();

   /*
   ** Invoke CMS DAL function to set/reset firewall filter. The value of
   ** the enable field set in the control block above decides whether the
   ** the filter is added or deleted.
   */
   if ( dalVoice_performFilterOperation(NULL, fwCtlBlk) != CMSRET_SUCCESS )
   {
      voiceLogErr("Failed to perform firewall filter operation!!");
   }

   /* Release Lock */
   voiceCmsReleaseLock();
#endif  /* BRCM_CMS_BUILD */

}

void voiceSysAccessGetCertInfo(char *pLocalSipCertPrivKey,
                               char *pLocalSipCertContents,
                               char *pTrustedCaSipCertContents,
                               int maxLen)
{
   voiceLogDebug("pLocalSipCertPrivKey(%p), pLocalSipCertContents(%p), "
                 "pTrustedCaSipCertContents(%p), maxLen(%d)",
                 pLocalSipCertPrivKey, pLocalSipCertContents,
                 pTrustedCaSipCertContents, maxLen);

#if BRCM_BDK_BUILD
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   /* get the first object */
   voiceCmsAcquireLock();
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   voiceCmsReleaseLock();

   if (ret != CMSRET_SUCCESS || NULL == pObj)
   {
      voiceLogErr( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return;
   }

   voiceLogDebug("X_BROADCOM_COM_LocalSipCertPrivKey(%p), X_BROADCOM_COM_LocalSipCertContents(%p), "
                 "X_BROADCOM_COM_TrustedCaSipCertContents(%p)", pObj->X_BROADCOM_COM_LocalSipCertPrivKey, 
                 pObj->X_BROADCOM_COM_LocalSipCertContents, pObj->X_BROADCOM_COM_TrustedCaSipCertContents);

   /* pLocalSipCertPrivKey */
   if (pObj->X_BROADCOM_COM_LocalSipCertPrivKey)
   {
      snprintf(pLocalSipCertPrivKey, maxLen, "%s", pObj->X_BROADCOM_COM_LocalSipCertPrivKey);
   }
  
   /* pLocalSipCertContents */
   if (pObj->X_BROADCOM_COM_LocalSipCertContents)
   {
      snprintf(pLocalSipCertContents, maxLen, "%s", pObj->X_BROADCOM_COM_LocalSipCertContents);
   }

   /* pTrustedCaSipCertContents */
   if (pObj->X_BROADCOM_COM_TrustedCaSipCertContents)
   {
      snprintf(pTrustedCaSipCertContents, maxLen, "%s", pObj->X_BROADCOM_COM_TrustedCaSipCertContents);
   }

   /* Free object */
   cmsObj_free((void **) &pObj);
#endif  /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
   /* This is the original CMS way (direct call into DAL).  The ifdef is not
    * necessary, but emphasizes difference from the BDK way above.
    */
   dalVoice_GetLocalSipCertPrivKey(NULL, pLocalSipCertPrivKey, maxLen);
   dalVoice_GetLocalSipCertContents(NULL, pLocalSipCertContents, maxLen);
   dalVoice_GetTrustedCaSipCertContents(NULL, pTrustedCaSipCertContents, maxLen);
#endif  /* BRCM_CMS_BUILD */
}

void voiceSysAccessGetDnsInfo(char *pPriDnsAddr,
                              char *pSecDnsAddr,
                              int maxLen)
{
   DAL_VOICE_PARMS parms = { 0 };
   char tempStr[MAX_STR] = { 0 };
   BOS_BOOL bVoiceDnsEnable = BOS_FALSE;
   BOS_BOOL bIpv6 = BOS_FALSE;

   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst(0, &parms.op[0]);

   /* Get voice DNS flag */
   dalVoice_GetVoiceDnsEnable(&parms, tempStr, sizeof(tempStr));
   bVoiceDnsEnable = ( atoi( tempStr ) ) ? BOS_TRUE : BOS_FALSE;

   /* Get IP family */
   memset(tempStr, 0, sizeof(tempStr));
   dalVoice_GetIpFamily(&parms, tempStr, sizeof(tempStr));
   if (strcmp(tempStr, MDMVS_IPV4))
   {
      bIpv6 = BOS_TRUE;
   }

   if (bVoiceDnsEnable)
   {
      /* Just read from the voice config */
      dalVoice_GetDnsServerAddrPri( &parms, pPriDnsAddr, maxLen );
      dalVoice_GetDnsServerAddrSec( &parms, pSecDnsAddr, maxLen );
   }
   else
   {
#if BRCM_BDK_BUILD
      VoiceSysAccessObject *pObj = NULL;
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      CmsRet ret;

      /* get the first object */
      ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
      if (ret != CMSRET_SUCCESS)
      {
         voiceLogErr( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      }
      else
      {
         /* Convert comma separated tokens to parameters */
         char *str;

         if (bIpv6)
         {
            str = pObj->X_BROADCOM_COM_Ipv6DnsServers;
         }
         else
         {
            str = pObj->X_BROADCOM_COM_Ipv4DnsServers;
         }

         cmsUtl_parseDNS((const char *)str, pPriDnsAddr, pSecDnsAddr, (!bIpv6));

         /* Free object */
         cmsObj_free((void **) &pObj);
      }
#endif  /* BRCM_BDK_BUILD */

#ifdef BRCM_CMS_BUILD
      /* Try interface specific query first */
      memset(tempStr, 0, sizeof(tempStr));
      dalVoice_GetBoundIfName(&parms, tempStr, sizeof(tempStr));
      dalVoice_getIpvxDnsServersFromIfName(bIpv6 ? CMS_AF_SELECT_IPV6 : CMS_AF_SELECT_IPV4,
                                           tempStr, pPriDnsAddr);

      if ('\0' == pPriDnsAddr[0])
      {
         /* Get Active DNS configuration */
         qdmDns_getActiveIpvxDnsIpLocked(bIpv6 ? CMS_AF_SELECT_IPV6 : CMS_AF_SELECT_IPV4,
                                         pPriDnsAddr, pSecDnsAddr);
      }
#endif  /* BRCM_CMS_BUILD */
   }

   voiceCmsReleaseLock();

   voiceLogDebug("bIpv6(%d), pPriDnsAddr(%s), pSecDnsAddr(%s)",
                       bIpv6, pPriDnsAddr, pSecDnsAddr);
}

BOS_BOOL voiceSysAccessGetMacAddrForIface(char *pIfName,
                                          char *pMacAddr,
                                          int macAddrSz)
{
   if ( !pMacAddr )
   {
      voiceLogErr( "pMacAddr is NULL" );
      return BOS_FALSE;
   }

   if ( !pIfName || pIfName[0] == '\0' )
   {
      voiceLogErr( "intfName is empty! Cannot get MAC address" );
      return BOS_FALSE;
   }

   /* Check for special "LAN" case. */
   if ( !strcasecmp( pIfName, MDMVS_LAN ) )
   {
       pIfName = BRIDGEIFNAME;
   }

#ifdef BRCM_BDK_BUILD
   VoiceSysAccessObject *pObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_UNKNOWN_ERROR;

   voiceCmsAcquireLock();
   /* get the first object */
   ret = cmsObj_getNext(MDMOID_VOICE_SYS_ACCESS, &iidStack, (void **) &pObj);
   voiceCmsReleaseLock();
   if (ret != CMSRET_SUCCESS)
   {
      voiceLogErr( "could not get MDMOID_VOICE_SYS_ACCESS object, ret=%d", ret);
      return BOS_FALSE;
   }

   /* Reset return value */
   ret = CMSRET_UNKNOWN_ERROR;

   /* Check if the interface name matches */
   if (!pObj->X_BROADCOM_COM_IfName || strcmp(pObj->X_BROADCOM_COM_IfName, pIfName))
   {
      /* Wrong interface name - this sometimes happen if the boundIfName has
       *                        just changed. */
      voiceLogInfo( "IF names do not match, X_BROADCOM_COM_IfName(%s), pIfName(%s)",
                    pObj->X_BROADCOM_COM_IfName, pIfName);
   }
   else if (pObj->X_BROADCOM_COM_MacAddress)
   {
      snprintf(pMacAddr, macAddrSz, "%s", pObj->X_BROADCOM_COM_MacAddress);
      ret = CMSRET_SUCCESS;
   }

   cmsObj_free((void **) &pObj);

   if (ret != CMSRET_SUCCESS)
   {
      return BOS_FALSE;
   }
   else
   {
      return BOS_TRUE;
   }

#else  /* BRCM_BDK_BUILD - Need to use #else here because this function has a return value. */
   /* BRCM_CMS_BUILD */
   voiceLogErr("This function is not supported in CMS mode!");
   return BOS_FALSE;
#endif /* BRCM_BDK_BUILD */
}
