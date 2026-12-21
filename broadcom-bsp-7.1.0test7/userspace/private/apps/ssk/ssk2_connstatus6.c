/* 
* <:copyright-BRCM:2013:proprietary:standard
* 
*    Copyright (c) 2013 Broadcom 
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
*/

#ifdef DMP_DEVICE2_BASELINE_1

#ifdef DMP_X_BROADCOM_COM_DEV2_IPV6_1 /* aka SUPPORT_IPV6 */

#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "prctl.h"
#include "ssk.h"
#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
#include "ssk_time.h"
#endif
#include "cms_qdm.h"
#include "rut2_dns.h"
#include "rut2_ipv6.h"
#include "rut2_ra.h"
#include "rut_lan.h"
#include "rut_dhcp6.h"
#include "rut_util.h"
#include "genutil_validate.h"
#ifdef SUPPORT_MAP
#include "rut2_map.h"
#endif

/*!\file ssk2_connstatus.c
 *
 * This file deals with status of ppp client, dhcp client, service state
 * machines for IPv6.  This is the TR181 equivalent to connstatus.c
 */

static UBOOL8 getDhcpv6ClientObjByPid(UINT32 pid,
                                 InstanceIdStack *dhcpClientIidStack,
                                 Dev2Dhcpv6ClientObject **dhcpClientObj);

static void fillInPppIpv6cpObject(const InstanceIdStack *pppIntfIidStack,
                      const char *localIntfId,
                      const char *remoteIntfId);

static void blankOutPppIpv6cpObject(const InstanceIdStack *pppIntfIidStack);


static void processRouteInfoIntfSetting(RAStatus6MsgBody *raInfo,
                      const char *intfFullPath);

#define IFADDRCONF_ADD     0
#define IFADDRCONF_REMOVE  1
#define NeighTable "/tmp/NeighTable"

void processDhcp6cStateChanged_dev2(const CmsMsgHeader *msg)
{
   Dhcp6cStateChangedMsgBody *dhcp6cInfo = (Dhcp6cStateChangedMsgBody *) (msg + 1);
   Dev2Dhcpv6ClientObject *dhcpClientObj=NULL;

   if (msg->dataLength < sizeof(Dhcp6cStateChangedMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), dhcp6 client status update dropped!",
                   msg->dataLength, (unsigned int)sizeof(Dhcp6cStateChangedMsgBody));
      return;
   }
   InstanceIdStack dhcpClientIidStack=EMPTY_INSTANCE_ID_STACK;
   Dev2Dhcp6cRcvOptionObject *dhcp6cRcvObj=NULL;
   InstanceIdStack dhcp6cRcvIidStack;
   Dev2IpInterfaceObject *ipIntfObj=NULL;
   InstanceIdStack ipIntfIidStack=EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found, pdChanged, dnsChanged;
   UINT32 pid;
   CmsRet ret;
   UBOOL8 connected=FALSE;

   pid = PID_IN_EID(msg->src);

   cmsLog_notice("Entered: dhcpc pid=%d dataLength=%d", pid, msg->dataLength);
   cmsLog_notice("prefixAssigned=%d prefixCmd=%d sitePrefix=%s pdIfAddress=%s prefixPltime=%d prefixVltime=%d\n"
                "addrAssigned=%d addrCmd=%d address=%s ifname=%s\n"
                "dnsAssigned=%d nameserver=%s aftrAssigned=%d aftr=%s",
                dhcp6cInfo->prefixAssigned, dhcp6cInfo->prefixCmd, dhcp6cInfo->sitePrefix,
                dhcp6cInfo->pdIfAddress, dhcp6cInfo->prefixPltime, dhcp6cInfo->prefixVltime,
                dhcp6cInfo->addrAssigned, dhcp6cInfo->addrCmd, dhcp6cInfo->address, dhcp6cInfo->ifname, 
                dhcp6cInfo->dnsAssigned, dhcp6cInfo->nameserver, dhcp6cInfo->aftrAssigned, dhcp6cInfo->aftr);
   cmsLog_notice("maptAssigned=%d mapeAssigned=%d eaLen=%d v4prefix=%s v6prefix=%s psid=%x BR=%s",
                dhcp6cInfo->maptAssigned, dhcp6cInfo->mapeAssigned, dhcp6cInfo->eaLen, dhcp6cInfo->ruleIPv4Prefix,
                dhcp6cInfo->ruleIPv6Prefix, dhcp6cInfo->psid, dhcp6cInfo->brIPv6Prefix);

   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      /* hmm, this is bad, I can't update the MDM with new dhcp6c info */
      return;
   }

   found = FALSE;

   /* find the right dhcpv6 client object */
   found = getDhcpv6ClientObjByPid(pid, &dhcpClientIidStack, &dhcpClientObj);
   if (!found)
   {
      cmsLog_notice("Could not find dhcpv6 client object with pid=%d", pid);
      cmsLck_releaseAllZoneLocks();
      return;
   }

   /* Get the IP.Interface object which this dhcp client runs on */
   if ((ret = getIpIntfByFullPath(dhcpClientObj->interface,
                           &ipIntfIidStack, &ipIntfObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get IP.Interface from dhcp client object!");
      cmsObj_free((void **) &dhcpClientObj);
      cmsLck_releaseAllZoneLocks();
      return;
   }

   dhcp6cRcvIidStack = dhcpClientIidStack;
   if ((ret = cmsObj_get(MDMOID_DEV2_DHCP6C_RCV_OPTION, &dhcp6cRcvIidStack,
                         OGF_NO_VALUE_UPDATE,
                         (void **)&dhcp6cRcvObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get DHCPv6.Client.{i}.X_BROADCOM_COM_RcvOption");
      cmsObj_free((void **) &dhcpClientObj);
      cmsObj_free((void **) &ipIntfObj);
      cmsLck_releaseAllZoneLocks();
      return;
   }

   /* 
    * Verify the difference between current dhcp6cRcvObj and new info
    * to decide teardown or not
    */
   pdChanged = cmsUtl_strcmp(dhcp6cRcvObj->prefix, dhcp6cInfo->sitePrefix);

   dnsChanged = cmsUtl_strcmp(dhcp6cRcvObj->DNSServers, dhcp6cInfo->nameserver);

   if ((dhcp6cInfo->prefixAssigned && (!(dhcp6cInfo->prefixCmd)?pdChanged:TRUE)) ||
        (dhcp6cInfo->dnsAssigned && dnsChanged))
   {
      cmsLog_debug("dhcp6c gets different PD or DNSServer");
   
      setIpv6ServiceStatusByFullPathLocked(dhcpClientObj->interface, MDMVS_SERVICESTARTING);
   }

   cmsLog_debug("found the IpIntfObj");

#ifdef SUPPORT_TR69C

#if defined(BRCM_PKTCBL_SUPPORT)
      rutDhcp6_getAcsUrlFromOption17(ipIntfObj->name, dhcp6cInfo->acsURL, CMS_MAX_ACS_URL_LENGTH);
#endif // defined(BRCM_PKTCBL_SUPPORT)

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      if (cmsUtl_strcmp(ipIntfObj->name, TR69C_1_ASSOCIATED_WAN_IF_NAME) == 0)
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   {
      if (strlen(dhcp6cInfo->acsURL) > 0 ||
          strlen(dhcp6cInfo->acsProvisioningCode) > 0 ||
          dhcp6cInfo->cwmpRetryMinimumWaitInterval != 0 ||
          dhcp6cInfo->cwmpRetryIntervalMultiplier != 0)
      {
         cmsLog_debug("got acsURL=%s provisioningCode=%s MinWaitInterval=%d intMult=%d",
                      dhcp6cInfo->acsURL,
                      dhcp6cInfo->acsProvisioningCode,
                      dhcp6cInfo->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfo->cwmpRetryIntervalMultiplier);
         setAcsParams(dhcp6cInfo->acsURL, dhcp6cInfo->acsProvisioningCode,
                      dhcp6cInfo->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfo->cwmpRetryIntervalMultiplier);
      }
   }

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (cmsUtl_strcmp(ipIntfObj->name, TR69C_2_ASSOCIATED_WAN_IF_NAME) == 0)
   {
      if (strlen(dhcp6cInfo->acsURL) > 0 ||
          strlen(dhcp6cInfo->acsProvisioningCode) > 0 ||
          dhcp6cInfo->cwmpRetryMinimumWaitInterval != 0 ||
          dhcp6cInfo->cwmpRetryIntervalMultiplier != 0)
      {
         cmsLog_debug("got acsURL=%s provisioningCode=%s MinWaitInterval=%d intMult=%d",
                      dhcp6cInfo->acsURL,
                      dhcp6cInfo->acsProvisioningCode,
                      dhcp6cInfo->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfo->cwmpRetryIntervalMultiplier);
         setAcs2Params(dhcp6cInfo->acsURL, dhcp6cInfo->acsProvisioningCode,
                      dhcp6cInfo->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfo->cwmpRetryIntervalMultiplier);
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

#endif /* SUPPORT_TR69 */

#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
#if defined(BRCM_PKTCBL_SUPPORT)
         rutDhcp6_getNtpserversFromOption56(ipIntfObj->name, dhcp6cInfo->ntpserver, 
                                            sizeof(dhcp6cInfo->ntpserver));
#endif // defined(BRCM_PKTCBL_SUPPORT)

   if (strlen(dhcp6cInfo->ntpserver) > 0)
   {
      cmsLog_debug("got ntpserver(s)=%s", dhcp6cInfo->ntpserver);
      setNtpServers(dhcp6cInfo->ntpserver);
   }
#endif /* DMP_TIME_1 or DMP_DEVICE2_TIME_1 */

   /*
    * set the standard DHCP client stuff.
    * The RCL handler function for the Dev2Dhcp6cRcvOptionObject will create the
    * corresponding objects like IPv6Address.
    */

   /* dhcp6c receives an IPv6 address for WAN interface */
   if (dhcp6cInfo->addrAssigned)
   {
      if (dhcp6cInfo->addrCmd == IFADDRCONF_ADD)
      {
         if (cmsUtl_strcmp(ipIntfObj->name, dhcp6cInfo->ifname) != 0)
         {
             cmsLog_notice("Ignore address update from %s to %s", dhcp6cInfo->ifname,
                                                                  ipIntfObj->name);
         }
         else
         {
             cmsLog_debug("assigned IPv6 address");
             connected = TRUE;

             CMSMEM_REPLACE_STRING(dhcp6cRcvObj->address, dhcp6cInfo->address);
             dhcp6cRcvObj->addressPlt = dhcp6cInfo->addressPltime;
             dhcp6cRcvObj->addressVlt = dhcp6cInfo->addressVltime;
         }
      }
      else  /* IFADDRCONF_REMOVE */
      {
         if (cmsUtl_strcmp(ipIntfObj->name, dhcp6cInfo->ifname) != 0)
         {
             cmsLog_notice("Ignore address update from %s to %s", dhcp6cInfo->ifname,
                                                                  ipIntfObj->name);
         }
         else
         {
             /* Keep IPv6ServiceStatus: PD or SLAAC may still be in use */
             cmsLog_debug("remove IPv6 address");

             CMSMEM_FREE_BUF_AND_NULL_PTR(dhcp6cRcvObj->address);
         }
      }
   }

   /* dhcp6c receives prefix delegation for LAN */
   if (dhcp6cInfo->prefixAssigned)
   {
      if (dhcp6cInfo->prefixCmd == IFADDRCONF_ADD &&
          dhcp6cInfo->prefixPltime != 0 && dhcp6cInfo->prefixVltime != 0)
      {
         cmsLog_debug("assigned prefix");

         connected = TRUE;

         if (dhcp6cInfo->prefixVltimeOld != 0)
         {
            CMSMEM_REPLACE_STRING(dhcp6cRcvObj->prefixOld, dhcp6cInfo->sitePrefixOld);
            dhcp6cRcvObj->prefixVltOld = dhcp6cInfo->prefixVltimeOld;

            /* Test CERouter.2.7.5 
               Part A: Lifetimes set to zero 
               The Router Advertisement must not contain the prefix from IA_PD from Step 1 
               or the preferred lifetime of the prefix from the IA_PD must be zero. 
               The valid lifetime in the PIO must not be greater then the valid lifetime in the IA_PD. 
            */
            if (!cmsUtl_strcmp(dhcp6cRcvObj->prefix, dhcp6cInfo->sitePrefixOld) &&
                cmsUtl_strcmp(dhcp6cInfo->sitePrefix, dhcp6cInfo->sitePrefixOld) &&
                !IS_EMPTY_STRING(dhcp6cInfo->sitePrefix))
            {
                dhcp6cRcvObj->prefixVltOld = 0;
            }
         }

         CMSMEM_REPLACE_STRING(dhcp6cRcvObj->prefix, dhcp6cInfo->sitePrefix);
         dhcp6cRcvObj->prefixPlt = dhcp6cInfo->prefixPltime;
         dhcp6cRcvObj->prefixVlt = dhcp6cInfo->prefixVltime;
         dhcp6cRcvObj->prefixExclAddr = dhcp6cInfo->prefixExclAddr;
         dhcp6cRcvObj->prefixExclLen = dhcp6cInfo->prefixExclLen;
      }
      else  /* IFADDRCONF_REMOVE: prefix remove */
      {
         cmsLog_debug("remove prefix");

         /*Test CERouter.2.7.5
          Part B: Prefix Timeout
          In this case, prefix and life time was changed.
          The timeout message may be for the first invalid prefix, not for current valid prefix.
         */
         if (cmsUtl_strcmp(dhcp6cRcvObj->prefix, dhcp6cInfo->sitePrefix) == 0)
         {    
            /* Remove current Prefix */
            CMSMEM_FREE_BUF_AND_NULL_PTR(dhcp6cRcvObj->prefix);
            CMSMEM_FREE_BUF_AND_NULL_PTR(dhcp6cRcvObj->prefixOld);
            dhcp6cRcvObj->prefixPlt = 0;
            dhcp6cRcvObj->prefixVlt = 0;
            dhcp6cRcvObj->prefixExclAddr = 0;
            dhcp6cRcvObj->prefixExclLen = 0;
         }
         else if (cmsUtl_strcmp(dhcp6cRcvObj->prefixOld, dhcp6cInfo->sitePrefix) == 0)
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(dhcp6cRcvObj->prefixOld);
            dhcp6cRcvObj->prefixVltOld = 0;
         }
 
         if (!IS_EMPTY_STRING(dhcp6cRcvObj->prefix))
         {
             connected = TRUE;
         }
      }
   }

   /* dhcp6c receives dns information */
   if (dhcp6cInfo->dnsAssigned)
   {
      cmsLog_debug("assigned nameserver=%s", dhcp6cInfo->nameserver);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->DNSServers, dhcp6cInfo->nameserver);
   }

   /* dhcp6c receives domain name information */
   if ( dhcp6cInfo->domainNameAssigned && !IS_EMPTY_STRING(dhcp6cInfo->domainName) )
   {
      cmsLog_debug("assigned domain name=%s", dhcp6cInfo->domainName);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->domainName, dhcp6cInfo->domainName);
   }

   /* 
    * dhcp6c receives AFTR information
    * Only when connected: the DS-Lite tunnel needs IPv6 ServiceUp anyway
    */
   if ( connected && dhcp6cInfo->aftrAssigned && !IS_EMPTY_STRING(dhcp6cInfo->aftr) )
   {
      cmsLog_debug("assigned aftr=%s", dhcp6cInfo->aftr);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->aftr, dhcp6cInfo->aftr);
   }

   /* 
    * dhcp6c receives MAPT or MAPE information
    * Only when connected: the MAP tunnel needs IPv6 ServiceUp anyway
    */
   if ( connected && (dhcp6cInfo->maptAssigned || dhcp6cInfo->mapeAssigned) && 
        !IS_EMPTY_STRING(dhcp6cInfo->ruleIPv4Prefix) && !IS_EMPTY_STRING(dhcp6cInfo->brIPv6Prefix))
   {
      /* maptAssigned and mapeAssigned can be (0,0) or (1,0) or (0,1) */
      if (dhcp6cInfo->maptAssigned)
      {
         CMSMEM_REPLACE_STRING(dhcp6cRcvObj->mapTransportMode, MDMVS_TRANSLATION);
      }
      if (dhcp6cInfo->mapeAssigned)
      {
         CMSMEM_REPLACE_STRING(dhcp6cRcvObj->mapTransportMode, MDMVS_ENCAPSULATION);
      }
#ifdef SUPPORT_MAP
      if (dhcp6cInfo->prefixAssigned)
      {
         if ((ret = rutMap_parseDhcp6cInfo(dhcp6cInfo->sitePrefix, dhcp6cInfo->ruleIPv6Prefix,
                                           dhcp6cInfo->ruleIPv4Prefix,
                                           dhcp6cInfo->eaLen,
                                           dhcp6cInfo->psidLen)) != CMSRET_SUCCESS)
         {
            cmsLog_error("rutMap_parseDhcp6cInfo returns error. ret=%d", ret);
         }
      }
#endif

      cmsLog_debug("assigned MAP%c", *dhcp6cRcvObj->mapTransportMode);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->mapBRPrefix, dhcp6cInfo->brIPv6Prefix);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->mapRuleIPv4Prefix, dhcp6cInfo->ruleIPv4Prefix);
      CMSMEM_REPLACE_STRING(dhcp6cRcvObj->mapRuleIPv6Prefix, dhcp6cInfo->ruleIPv6Prefix);
      dhcp6cRcvObj->mapEALen = dhcp6cInfo->eaLen;
      dhcp6cRcvObj->mapPSIDOffset = dhcp6cInfo->psidOffset;
      dhcp6cRcvObj->mapPSIDLen = dhcp6cInfo->psidLen;
      dhcp6cRcvObj->mapPSID = dhcp6cInfo->psid;
      dhcp6cRcvObj->mapIsFMR = dhcp6cInfo->isFMR;
   }

   if ((ret = cmsObj_set(dhcp6cRcvObj, &dhcp6cRcvIidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("set of dhcp6cRcvObj failed, ret=%d", ret);
   }

   cmsObj_free((void **)&dhcp6cRcvObj);

   if (connected)
   {
      char *prefixFullPath=NULL;
      InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
      Dev2Ipv6PrefixObject *prefixObj=NULL;

      cmsLog_notice("sending WAN_CONNECTION_UP msg for IPv6 connection (ifName=%s IP fullpath=%s)",
                    ipIntfObj->name, dhcpClientObj->interface);

      setIpv6ServiceStatusByFullPathLocked(dhcpClientObj->interface, MDMVS_SERVICEUP);

      // IPv6 is SERVICEUP, tell sys_directory
      sendIpInterfaceEventMsg(msgHandle, dhcpClientObj->interface);

      cmsLog_debug("Search prefix delegation!");

      found = FALSE;
      while (!found && (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_IPV6_PREFIX,
                                       &ipIntfIidStack,
                                       &iidStack,
                                       OGF_NO_VALUE_UPDATE,
                                       (void **)&prefixObj) == CMSRET_SUCCESS))
      {
         if (prefixObj->enable && !cmsUtl_strcmp(prefixObj->origin, MDMVS_STATIC) &&
              !cmsUtl_strcmp(prefixObj->staticType, MDMVS_PREFIXDELEGATION) &&
              !cmsUtl_strcmp(prefixObj->prefix, dhcp6cInfo->sitePrefix))
         {
            MdmPathDescriptor prefixPathDesc;

            INIT_PATH_DESCRIPTOR(&prefixPathDesc);
            prefixPathDesc.oid = MDMOID_DEV2_IPV6_PREFIX;
            prefixPathDesc.iidStack = iidStack;

            if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&prefixPathDesc, &prefixFullPath)) != CMSRET_SUCCESS)
            {
               cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
            }
            else
            {
               found = TRUE;
            }
         }

         cmsObj_free((void **) &prefixObj);
      }

      if (found)
      {
         InstanceIdStack iidStackChild = EMPTY_INSTANCE_ID_STACK;
         Dev2Ipv6PrefixObject *prefixObjChild=NULL;

         while (cmsObj_getNextFlags(MDMOID_DEV2_IPV6_PREFIX, &iidStackChild,
                    OGF_NO_VALUE_UPDATE, (void **)&prefixObjChild) == CMSRET_SUCCESS)
         {
            if (!cmsUtl_strcmp(prefixObjChild->parentPrefix, prefixFullPath))
            {
                Dev2IpInterfaceObject *ipIntfObjTmp=NULL;
                MdmPathDescriptor pathDescTmp;
                InstanceIdStack ipIntfIidStack = iidStackChild;
                char *childIntfFullPath=NULL;

                if ((ret = cmsObj_getAncestor(MDMOID_DEV2_IP_INTERFACE,
                                              MDMOID_DEV2_IPV6_PREFIX,
                                              &ipIntfIidStack,
                                              (void **) &ipIntfObjTmp)) != CMSRET_SUCCESS)
                {
                   cmsLog_error("could not get parent IP.Interface, ret=%d", ret);
                }
                else
                {
                   char ipv6ServiceStatusBuf[BUFLEN_64]={0};

                   getIpv6ServiceStatusByIidLocked(&ipIntfIidStack,
                                                   ipv6ServiceStatusBuf,
                                                   sizeof(ipv6ServiceStatusBuf));
                   cmsObj_free((void **)&ipIntfObjTmp);

                   if (cmsUtl_strcmp(ipv6ServiceStatusBuf, MDMVS_SERVICEUP))
                   {
                      /* get fullpath of child intf obj for LAN */
                      INIT_PATH_DESCRIPTOR(&pathDescTmp);
                      pathDescTmp.oid = MDMOID_DEV2_IP_INTERFACE;
                      pathDescTmp.iidStack = ipIntfIidStack;

                      ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDescTmp, &childIntfFullPath);
                      if (ret != CMSRET_SUCCESS)
                      {
                         cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
                      }
                      else
                      {
                         // update MDMVS_SERVICEUP to IPv6ServiceStatus
                         setIpv6ServiceStatusByFullPathLocked(childIntfFullPath, MDMVS_SERVICEUP);

                         // IPv6 is SERVICEUP, tell sys_directory
                         sendIpInterfaceEventMsg(msgHandle, childIntfFullPath);
                         // This is for the LAN side interface, so no
                         // need to send PPPXTM LOCK msg here.
                         cmsLog_debug("LAN side IP intf=%s", childIntfFullPath);
                      }
                   }
                   CMSMEM_FREE_BUF_AND_NULL_PTR(childIntfFullPath);
               }
            }
            cmsObj_free((void **)&prefixObjChild);
         }
      }
      else
      {
         cmsLog_debug("cannot find pre-configure IPv6Prefix object for PD, maybe no PD available?");
      }

#if defined(BRCM_VOICE_SUPPORT)
      initVoiceOnIntfUpLocked_dev2(CMS_AF_SELECT_IPV6, ipIntfObj->name, 1);
#endif

      CMSMEM_FREE_BUF_AND_NULL_PTR(prefixFullPath);
   }

   cmsObj_free((void **) &ipIntfObj);
   cmsObj_free((void **) &dhcpClientObj);

   cmsLck_releaseAllZoneLocks();

   return;
}


UBOOL8 getDhcpv6ClientObjByPid(UINT32 pid,
                          InstanceIdStack *dhcpClientIidStack,
                          Dev2Dhcpv6ClientObject **dhcpClientObj)
{
   UBOOL8 found = FALSE;
   CmsRet ret;

   while (!found &&
          ((ret = cmsObj_getNext(MDMOID_DEV2_DHCPV6_CLIENT,
                                 dhcpClientIidStack,
                                 (void **) dhcpClientObj)) == CMSRET_SUCCESS))
   {
      if ((*dhcpClientObj)->X_BROADCOM_COM_Pid == pid)
      {
         /* found it, do not free it */
         found = TRUE;
      }
      else
      {
         cmsObj_free((void **) dhcpClientObj);
      }
   }

   return found;
}


void fillInPppIpv6cpObject(const InstanceIdStack *pppIntfIidStack,
                         const char *localIntfId,
                         const char *remoteIntfId)
{
   InstanceIdStack iidStack = *pppIntfIidStack;
   Dev2PppInterfaceIpv6cpObject *ipv6cpObj=NULL;
   CmsRet ret;

   /* Since there is exactly 1 IPCP object associated with this PPP
    * interface object, and we have the iidStack already, we can get
    * the object directly.
    */
   ret = cmsObj_get(MDMOID_DEV2_PPP_INTERFACE_IPV6CP, &iidStack,
                    OGF_NO_VALUE_UPDATE, (void **) &ipv6cpObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get IPv6CP object at iidStack %s, ret=%d",
                    cmsMdm_dumpIidStack(pppIntfIidStack), ret);
      return;
   }

   CMSMEM_REPLACE_STRING(ipv6cpObj->localInterfaceIdentifier, localIntfId);
   CMSMEM_REPLACE_STRING(ipv6cpObj->remoteInterfaceIdentifier, remoteIntfId);

   if ((ret = cmsObj_set(ipv6cpObj, &iidStack)) != CMSRET_SUCCESS)
   {
       cmsLog_error("Set of IPV6CP object failed, ret=%d", ret);
   }

   cmsObj_free((void **) &ipv6cpObj);

   return;

}

void blankOutPppIpv6cpObject(const InstanceIdStack *pppIntfIidStack)
{
   InstanceIdStack iidStack = *pppIntfIidStack;
   Dev2PppInterfaceIpv6cpObject *ipv6cpObj=NULL;
   CmsRet ret;

   /* Since there is exactly 1 IPCP object associated with this PPP
    * interface object, and we have the iidStack already, we can get
    * the object directly.
    */
   ret = cmsObj_get(MDMOID_DEV2_PPP_INTERFACE_IPV6CP, &iidStack,
                    OGF_NO_VALUE_UPDATE, (void **) &ipv6cpObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get IPv6CP object at iidStack %s, ret=%d",
                    cmsMdm_dumpIidStack(pppIntfIidStack), ret);
      return;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(ipv6cpObj->localInterfaceIdentifier);
   CMSMEM_FREE_BUF_AND_NULL_PTR(ipv6cpObj->remoteInterfaceIdentifier);

   if ((ret = cmsObj_set(ipv6cpObj, &iidStack)) != CMSRET_SUCCESS)
    {
       cmsLog_error("Set of IPV6CP object failed, ret=%d", ret);
    }

   cmsObj_free((void **) &ipv6cpObj);

   return;
}


static void processRouteInfoIntfSetting(RAStatus6MsgBody *raInfo,
                      const char *intfFullPath)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   Dev2RouteInfoIntfSettingObject *intfSettingObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   char strTemp[BUFLEN_64]={0};

   while (!found &&
              (cmsObj_getNextFlags(MDMOID_DEV2_ROUTE_INFO_INTF_SETTING, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&intfSettingObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(intfFullPath, intfSettingObj->interface))
      {
         found = TRUE;
         break;
      }
      cmsObj_free((void **) &intfSettingObj);
   }

   /* Not found! add instance for route information interface setting */
   if (!found)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      if ((ret = cmsObj_addInstance(MDMOID_DEV2_ROUTE_INFO_INTF_SETTING, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Create Dev2RouteInfoIntfSettingObject failed!, ret=%d", ret);
         return;
      }
      if ((ret=cmsObj_get(MDMOID_DEV2_ROUTE_INFO_INTF_SETTING, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&intfSettingObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not find newly created instance!, ret=%d", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_ROUTE_INFO_INTF_SETTING, &iidStack);
         return;
      }
      CMSMEM_REPLACE_STRING(intfSettingObj->interface, intfFullPath);
      cmsLog_debug("create RouteInfoIntfSetting Object for %s", intfFullPath);
   }

   CMSMEM_REPLACE_STRING(intfSettingObj->status, MDMVS_FORWARDINGENTRYCREATED); 
   if (raInfo->router_lifetime != 0)
   {
      cmsTms_getXSIDateTime(raInfo->router_lifetime, strTemp, BUFLEN_64);
   }
   CMSMEM_REPLACE_STRING(intfSettingObj->routeLifetime, *strTemp ? strTemp : UNKNOWN_DATETIME_STRING); 
   snprintf(strTemp, sizeof(strTemp), "%s/%u", raInfo->pio_prefix, raInfo->pio_prefixLen);
   CMSMEM_REPLACE_STRING(intfSettingObj->prefix, strTemp);
   CMSMEM_REPLACE_STRING(intfSettingObj->sourceRouter, raInfo->router);
   switch(raInfo->router_P_flags)
   {
   case 0:
      CMSMEM_REPLACE_STRING(intfSettingObj->preferredRouteFlag, MDMVS_MEDIUM);
      break;
   case 1:
      CMSMEM_REPLACE_STRING(intfSettingObj->preferredRouteFlag, MDMVS_HIGH);
      break;
   case 2:
      CMSMEM_REPLACE_STRING(intfSettingObj->preferredRouteFlag, MDMVS_LOW);
      break;
   default:
      CMSMEM_REPLACE_STRING(intfSettingObj->preferredRouteFlag, MDMVS_MEDIUM);
      break;
   }

   cmsLog_debug("routeLifeTime:%s", intfSettingObj->routeLifetime);
   cmsLog_debug("prefix:%s", intfSettingObj->prefix);
   cmsLog_debug("sourceRouter:%s", intfSettingObj->sourceRouter);
   cmsLog_debug("preferredRouteFlag:%s", intfSettingObj->preferredRouteFlag);

   if ((ret = cmsObj_set(intfSettingObj, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Set of RouteInfoIntfSetting object failed, ret=%d", ret);
   }

   cmsObj_free((void **) &intfSettingObj);

}

UBOOL8 rutRt_findIpv6ForwardingObject_dev2(const char *ipIntfPathRef, const char *prefix, const char *nexthop, const char *origin, InstanceIdStack *iidStackIpv6Forward)
{
   Dev2Ipv6ForwardingObject *ForwardingObj=NULL;
   UBOOL8 found = FALSE;

   INIT_INSTANCE_ID_STACK(iidStackIpv6Forward);
   while (!found &&
              (cmsObj_getNextFlags(MDMOID_DEV2_IPV6_FORWARDING, iidStackIpv6Forward, OGF_NO_VALUE_UPDATE, (void **)&ForwardingObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(ForwardingObj->interface, ipIntfPathRef) && 
          !cmsUtl_strcmp(ForwardingObj->destIPPrefix, prefix) &&
          !cmsUtl_strcmp(ForwardingObj->nextHop, nexthop) &&
          !cmsUtl_strcmp(ForwardingObj->origin, origin))
      {
         found = TRUE;
      }

      cmsObj_free((void *) &ForwardingObj);
   }

   cmsLog_debug("found=%d", found);
   return found;
}

CmsRet rutRt_addIpv6ForwardingObject_dev2(const char *ipIntfPathRef, const char *prefix, const char *nexthop, const char *origin)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2RouterObject *routerObj=NULL;
   Dev2Ipv6ForwardingObject *ForwardingObj=NULL;
   CmsRet ret;

   cmsLog_debug("Enter: ipIntfPathRef=%s gatewayIPAddr=%s origin=%s",
                ipIntfPathRef, nexthop, origin);

   /*
    * Router object is created in mdm2_init.c
    */
   if ((ret = cmsObj_getNext(MDMOID_DEV2_ROUTER, &iidStack, (void **)&routerObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get MDMOID_DEV2_ROUTER Instance, ret = %d", ret);
      return ret;
   }
   /* we only want the iidStack, not the object */
   cmsObj_free((void *) &routerObj);

   if ((ret = cmsObj_addInstance(MDMOID_DEV2_IPV6_FORWARDING, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to add MDMOID_DEV2_IPV6_FORWARDING Instance, ret = %d", ret);
      return ret;
   } 

   if ((ret = cmsObj_get(MDMOID_DEV2_IPV6_FORWARDING, &iidStack, 0, (void **) &ForwardingObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get ipv6Forwarding, ret = %d", ret);
      cmsObj_deleteInstance(MDMOID_DEV2_IPV6_FORWARDING, &iidStack);
      return ret;
   }

   ForwardingObj->enable = TRUE;
   CMSMEM_REPLACE_STRING_FLAGS(ForwardingObj->interface, ipIntfPathRef, ALLOC_ZEROIZE);
   CMSMEM_REPLACE_STRING_FLAGS(ForwardingObj->destIPPrefix, prefix, ALLOC_ZEROIZE);
   CMSMEM_REPLACE_STRING_FLAGS(ForwardingObj->nextHop, nexthop, ALLOC_ZEROIZE);
   CMSMEM_REPLACE_STRING_FLAGS(ForwardingObj->origin, origin, ALLOC_ZEROIZE);
   CMSMEM_REPLACE_STRING_FLAGS(ForwardingObj->status, MDMVS_ENABLED, ALLOC_ZEROIZE);

   if((ret = cmsObj_set (ForwardingObj, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Set of ForwardingObj object failed, ret=%d", ret);
   }
   else
   {
      /*
       * If origin is not Static, this object instance should not be written
       * to config file.  So mark it as non-persistent.
       */
      if (cmsUtl_strcmp(origin, MDMVS_STATIC))
      {
         if ((ret = cmsObj_setNonpersistentInstance(MDMOID_DEV2_IPV6_FORWARDING, &iidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set non-persistent ForwardingObj. ret=%d", ret);
         }
      }
   }

   cmsObj_free((void **)&ForwardingObj);

   cmsLog_debug("Exit, ret=%d", ret);
   
   return ret;
}

static void rutRt_flushHwByGtwy6(const char *gateway, const char *ifName)
{  
   FILE *fs;
   char buf[BUFLEN_128] = {0};
   UBOOL8 found = FALSE;
   char *chPtr = NULL;
   char macStr[BUFLEN_18] = {0};
   char cmdLine[BUFLEN_128] = {0};

   if ((ifName) && (gateway))
   {
      if (!genutil_validateIfname(ifName) || !genutil_validateIpAddress(gateway))
      {
         cmsLog_error("rutRt_flushHwByGtwy6: unsafe char in ifName/gateway, dropping");
         return;
      }

      snprintf(cmdLine, sizeof(cmdLine), "ip -6 neigh show dev %s | grep %s >%s", ifName, gateway, NeighTable);
      rut_doSystemAction("rut", cmdLine);

      if ((fs = fopen(NeighTable, "r")) != NULL)
      {
         while(fgets(buf, sizeof(buf), fs) != NULL)
         {
            if ((chPtr = cmsUtl_strstr(buf, "lladdr")) != NULL)
            {
                chPtr = chPtr + strlen("lladdr ");
                cmsUtl_strncpy(macStr, chPtr, sizeof(macStr));
                found = TRUE;
                break;
            }
         }
  
         fclose(fs);
      }
 
      if (found && !IS_EMPTY_STRING(macStr))
      {
          snprintf(cmdLine, sizeof(cmdLine), "fc flush --if %s --dstmac %s >/dev/null", ifName, macStr);
          rut_doSystemAction("rut", cmdLine);
      }
   }
}

void processRAStatus6Info_dev2(const CmsMsgHeader *msg)
{
   CmsRet ret;
   RAStatus6MsgBody *raInfo = (RAStatus6MsgBody *) (msg + 1);
   Dev2IpInterfaceObject *ipIntfObj = NULL;

   if (msg->dataLength < sizeof(RAStatus6MsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), RA status update dropped!",
                   msg->dataLength, (unsigned int)sizeof(RAStatus6MsgBody));
      return;
   }
   InstanceIdStack iidStackIpIntf;
   UBOOL8 found = FALSE;

   cmsLog_notice("PIO with L<%d> A<%d> plt<%u> vlt<%u> prefix<%s/%u>", 
                raInfo->pio_L_flag, raInfo->pio_A_flag, raInfo->pio_plt, 
                raInfo->pio_vlt, raInfo->pio_prefix, raInfo->pio_prefixLen);

   cmsLog_notice("dns with servers<%s>, lifetime<%d>", 
                raInfo->dns_servers, raInfo->dns_lifetime);

   cmsLog_notice("domain with domain<%s>, lifetime<%d>", 
                raInfo->domainName, raInfo->domainName_lifetime);

   cmsLog_notice("gwAddr<%s> rtrLife<%d> M<%d> O<%d> ifName<%s>", 
                raInfo->router, raInfo->router_lifetime, raInfo->router_M_flags, 
                raInfo->router_O_flags, raInfo->ifName);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, ramonitor update dropped!", ret);
      return;
   }

   INIT_INSTANCE_ID_STACK(&iidStackIpIntf);

   /* Search the WAN IP.Interface object */
   while ((!found) &&
              (cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &iidStackIpIntf,
                 OGF_NO_VALUE_UPDATE, (void **)&ipIntfObj) == CMSRET_SUCCESS))
   {
      if (!cmsUtl_strcmp(ipIntfObj->name, raInfo->ifName))
      {
         found = TRUE;
         if (!cmsUtl_strncmp(raInfo->ifName, "br", 2) &&
             (ipIntfObj->X_BROADCOM_COM_ProxyBridge == FALSE))
         {
             /* Ignore RA received on LAN bridges.*/
             found = FALSE;
             cmsObj_free((void **) &ipIntfObj);
         }
      }
      else
      {
         cmsObj_free((void **) &ipIntfObj);
      }
   }

   if (found)
   {
      MdmPathDescriptor pathDesc;
      char *fullPathStringPtr=NULL;
      UBOOL8 routerExist = FALSE;
      InstanceIdStack fwdIidStack;
      UBOOL8 mflag = (raInfo->router_M_flags?1:0);
#ifndef BRCM_PKTCBL_SUPPORT
      UBOOL8 oflag = (raInfo->router_O_flags?1:0);
      UBOOL8 connected = FALSE;
#endif

      INIT_PATH_DESCRIPTOR(&pathDesc);

      pathDesc.oid = MDMOID_DEV2_IP_INTERFACE;
      pathDesc.iidStack = iidStackIpIntf;

      if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPathStringPtr)) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor returns error. ret=%d", ret);
         cmsObj_free((void **) &ipIntfObj);
         return;
      }

      /* update Mflag if necessary */
      if (ipIntfObj->X_BROADCOM_COM_Mflag_Upstream != mflag)
      {
         cmsLog_notice("updating Mflag from %d to %d", ipIntfObj->X_BROADCOM_COM_Mflag_Upstream, mflag); 
         ipIntfObj->X_BROADCOM_COM_Mflag_Upstream = mflag;

         if ((ret = cmsObj_set(ipIntfObj, &iidStackIpIntf)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Set of IP.Interface object failed, ret=%d", ret);
         }
      }
      cmsObj_free((void **) &ipIntfObj);

      /* update prefix to IPv6Prefix and address to IPv6Address */
      if (raInfo->pio_prefixLen != 0)
      {
         char prefixPathRef[MDM_SINGLE_FULLPATH_BUFLEN]={0};
         char prefix[CMS_IPADDR_LENGTH + BUFLEN_16]={0};
         InstanceIdStack iidStackIpv6Prefix;

         snprintf(prefix, sizeof(prefix), "%s/%d", raInfo->pio_prefix, raInfo->pio_prefixLen);

         /* PreferredLifetime/ValidLifetime get the lifetime length, not a real datetime;
          * CMS only reads lifetimes from X_BROADCOM_COM_Plt/Vlt (seconds) */

         cmsLog_notice("RA prefix: %s", prefix);

         if (!rutIp_findIpv6Prefix(&iidStackIpIntf, prefix, MDMVS_ROUTERADVERTISEMENT,
                              MDMVS_INAPPLICABLE, &iidStackIpv6Prefix))
         {
            cmsLog_notice("cannot find ipv6prefix obj from RA");
            rutIp_addIpv6Prefix(&iidStackIpIntf, prefix, MDMVS_ROUTERADVERTISEMENT,
                 MDMVS_INAPPLICABLE, NULL, NULL, (raInfo->pio_L_flag?1:0), (raInfo->pio_A_flag?1:0),
                 raInfo->pio_plt, raInfo->pio_vlt, prefixPathRef, sizeof(prefixPathRef));

            if (raInfo->pio_A_flag)
            {
               char guAddr[CMS_IPADDR_LENGTH]={0};
               UINT32 prefixLen=0;
               CmsRet r2;
      
               r2 = cmsNet_getGloballyUniqueIfAddr6(raInfo->ifName, guAddr, &prefixLen);
               if (CMSRET_SUCCESS == r2)
               {
                  /* Address should be configured by kernel already. Fetch the address and set to data model */
                  rutIp_addIpv6Addr(&iidStackIpIntf, guAddr, MDMVS_AUTOCONFIGURED, prefixPathRef, raInfo->pio_plt, raInfo->pio_vlt);
#ifndef BRCM_PKTCBL_SUPPORT
                  connected = TRUE;
#endif
               }
               else
               {
                  cmsLog_notice("A flag is 1 but no address from kernel?");
               }
            }
         }
         else
         {
            cmsLog_debug("ipv6prefix obj from RA exists!");
         }
      }

      /* update RouteInfo.InterfaceSetting object */
      processRouteInfoIntfSetting(raInfo, fullPathStringPtr);

      /* update router object */
      routerExist = rutRt_findIpv6ForwardingObject_dev2(fullPathStringPtr, "", raInfo->router, MDMVS_RA, &fwdIidStack);

      if (raInfo->router_lifetime)
      {
         if (!routerExist)
         { 
            cmsLog_notice("adding IPv6 forwarding object for %s", fullPathStringPtr);
            rutRt_addIpv6ForwardingObject_dev2(fullPathStringPtr, "", raInfo->router, MDMVS_RA);
            rutRa_updateAllRouterAdvObj();
         }
      }
      else
      {
         if (routerExist)
         {
            cmsLog_notice("router lifetime is 0: delete obj");
            if ((ret = cmsObj_deleteInstance(MDMOID_DEV2_IPV6_FORWARDING, &fwdIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("cmsObj_deleteInstance<MDMOID_DEV2_IPV6_FORWARDING> returns error. ret=%d", ret);
            }

            rutRa_updateAllRouterAdvObj();
      
            /*CERouter 3.2.2b:
            loses default route,CE-Router must not forward the Echo Request from TN2 to TN3
            */
            rutRt_flushHwByGtwy6(raInfo->router, raInfo->ifName);
         }
      }

      /* update DNS object */
      if (raInfo->dns_lifetime)
      {
//         REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6DNSServers, raInfo->dns_servers);
      }

#ifndef BRCM_PKTCBL_SUPPORT
      /* If no DHCP demand, we should check if we get ipv6 address and update the status accordingly. */
      if (!mflag && !oflag && connected)
      {
         char ipv6ServiceStatusBuf[BUFLEN_64]={0};

         getIpv6ServiceStatusByIidLocked(&pathDesc.iidStack,
                                         ipv6ServiceStatusBuf,
                                         sizeof(ipv6ServiceStatusBuf));
         if (!cmsUtl_strcmp(ipv6ServiceStatusBuf, MDMVS_SERVICESTARTING))
         {
            cmsLog_debug("sending WAN_CONNECTION_UP msg for IPv6 connection %s", raInfo->ifName);
            setIpv6ServiceStatusByIidLocked(&pathDesc.iidStack,
                                            MDMVS_SERVICEUP);
         }
      }
#else
      cmsLog_debug("sending WAN_CONNECTION_UP msg for IPv6 connection %s", raInfo->ifName);
      setIpv6ServiceStatusByFullPathLocked(fullPathStringPtr, MDMVS_SERVICEUP);
#endif

      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPathStringPtr);
   }

   /* RAs on OMCI (ITU) IP host interfaces match no IP.Interface and are not passed to omcid */

   cmsLck_releaseLock();
}


void processPppv6StateUp_dev2(const InstanceIdStack *pppIntfIidStack, const char *localIntfId, const char *remoteIntfId)
{
   MdmPathDescriptor pathDesc=EMPTY_PATH_DESCRIPTOR;

   cmsLog_debug("Entered: set DEV2_PPP instance %s UP and propagate",
                 cmsMdm_dumpIidStack(pppIntfIidStack));

   /* Record the info from ppp server in PPP.Interface.{i}.IPv6CP obj */
   fillInPppIpv6cpObject(pppIntfIidStack, localIntfId, remoteIntfId);

   /* set PPP connStatus to CONNECTED */
   sskConn_setPppConnStatusByIidLocked(pppIntfIidStack, MDMVS_CONNECTED);


   /* set PPP interface status to UP and propagate */
   pathDesc.oid = MDMOID_DEV2_PPP_INTERFACE;
   pathDesc.iidStack = *pppIntfIidStack;

   intfStack_setStatusByPathDescLocked(&pathDesc, MDMVS_UP);
   intfStack_propagateStatusByIidLocked(msgHandle,
                                        MDMOID_DEV2_PPP_INTERFACE,
                                        pppIntfIidStack,
                                        MDMVS_UP);
}


void processPppv6StateDown_dev2(const InstanceIdStack *pppIntfIidStack)
{
   MdmPathDescriptor pathDesc=EMPTY_PATH_DESCRIPTOR;

   cmsLog_debug("Entered: set DEV2_PPP instance %s DOWN and propagate",
                 cmsMdm_dumpIidStack(pppIntfIidStack));

   blankOutPppIpv6cpObject(pppIntfIidStack);

   /* set PPP connStatus to CONNECTED */
   sskConn_setPppConnStatusByIidLocked(pppIntfIidStack, MDMVS_DISCONNECTED);

   /* set PPP interface status to LOWERLAYERDOWN and propagate */
   pathDesc.oid = MDMOID_DEV2_PPP_INTERFACE;
   pathDesc.iidStack = *pppIntfIidStack;

   intfStack_setStatusByPathDescLocked(&pathDesc, MDMVS_LOWERLAYERDOWN);
   intfStack_propagateStatusByIidLocked(msgHandle,
                                        MDMOID_DEV2_PPP_INTERFACE,
                                        pppIntfIidStack,
                                        MDMVS_LOWERLAYERDOWN);
}

#endif  /* DMP_X_BROADCOM_COM_DEV2_IPV6_1 */

#endif  /* DMP_DEVICE2_BASELINE_1 */
