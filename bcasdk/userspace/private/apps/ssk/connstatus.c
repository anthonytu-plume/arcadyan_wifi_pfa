/* 
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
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


#include "cms.h"
#include "cms_util.h"
#include "prctl.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "cms_msg.h"
#include "ssk.h"
#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
#include "ssk_time.h"
#endif
#if defined(OMCI_TR69_DUAL_STACK)
#include "rut_util.h"
#endif
#ifdef BRCM_VOICE_SUPPORT
#include "dal_voice.h"
#endif

#ifdef DMP_X_BROADCOM_COM_L2TPAC_1
#include "rut_l2tpac.h"
#endif


/*!\file connstatus.c
 * \brief This file receives updates from ppp and dhcpd about WAN
 *        (layer 3) connection status and updates the MDM with that status.
 *
 */


#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT 
static CmsRet voice_GetIpFamily(int *isIpv6)
{
   char ipAddrFamily[BUFLEN_16]={0};
   CmsRet ret;

   ret = dalVoice_GetIpFamily( NULL, ipAddrFamily, sizeof(ipAddrFamily) );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get the IP address family for voice, ret=%d", ret);
      return ret;
   }

   *isIpv6 = !(cmsUtl_strcmp( ipAddrFamily, MDMVS_IPV6 ));
   return CMSRET_SUCCESS;
}
#endif // defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT


void processGetWanConnStatus_igd(CmsMsgHeader *msg)
{
   char *queryIfName = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   WanIpConnObject *ipConnObj=NULL;
   WanPppConnObject *pppConnObj=NULL;
   UBOOL8 found=FALSE;
   UBOOL8 status=FALSE;
   CmsRet ret;
#if defined(OMCI_TR69_DUAL_STACK)
   char *ipAddress = NULL;
#endif

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d, respond with status down", ret);
      return;
   }

   if (msg->dataLength > 0)
   {
      /*
       * Sender is asking about a specific WAN interface.
       * Otherwise, queryIfName is NULL, which means is any WAN interface up.
       */
      queryIfName = (char *) (msg + 1);
      cmsLog_debug("queryIfName=%s", queryIfName);
   }
   else
   {
      cmsLog_debug("no ifName specified by caller");
   }

#if defined(OMCI_TR69_DUAL_STACK)
   /*
    * OMCI TR069, check ipHost, does not support any_wan
    */   
   if (queryIfName)
   {
       if (rut_isGponIpHostInterface(queryIfName, NULL) == CMSRET_SUCCESS)
       {
           UBOOL8 isIPv4 = FALSE;

           found = TRUE;
           if (rutOmci_getIpHostAddress(queryIfName, &ipAddress, &isIPv4) == CMSRET_SUCCESS)
           {
               status = TRUE;
               CMSMEM_FREE_BUF_AND_NULL_PTR(ipAddress);
           }
       }
   }
#endif

   /*
    * Go through all the WANIPConnection and WANPPPConnection objects
    * until I get my answer.  Can't simply look at my ConfiguredWanConnection
    * structures because they don't contain the ifName.
    */
   while (!found &&
          (ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void **) &ipConnObj)) == CMSRET_SUCCESS)
   {
      if ((queryIfName != NULL) &&
          (cmsUtl_strcmp(ipConnObj->X_BROADCOM_COM_IfName, queryIfName) == 0))
      {
         /* sender is asking about a specific WAN connection */
         found = TRUE;
         if (cmsUtl_strcmp(ipConnObj->connectionStatus, MDMVS_CONNECTED) == 0)
         {
            status = TRUE;
         }
#ifdef DMP_X_BROADCOM_COM_IPV6_1
         if (cmsUtl_strcmp(ipConnObj->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) == 0)
         {
            status = TRUE;
         }
#endif
      }
      else if (queryIfName == NULL)
      {
         /* sender is asking for any WAN connection up, and we found one */
         if (cmsUtl_strcmp(ipConnObj->connectionStatus, MDMVS_CONNECTED) == 0)
         {
            found = TRUE;
            status = TRUE;
         }
#ifdef DMP_X_BROADCOM_COM_IPV6_1
         if (cmsUtl_strcmp(ipConnObj->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) == 0)
         {
            found = TRUE;
            status = TRUE;
         }
#endif
      }

      cmsObj_free((void **) &ipConnObj);
   }


   INIT_INSTANCE_ID_STACK(&iidStack);
   while (!found &&
          (ret = cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void **) &pppConnObj)) == CMSRET_SUCCESS)
   {
      if ((queryIfName != NULL) &&
          (cmsUtl_strcmp(pppConnObj->X_BROADCOM_COM_IfName, queryIfName) == 0))
      {
         /* sender is asking about a specific WAN connection */
         found = TRUE;
         if (cmsUtl_strcmp(pppConnObj->connectionStatus, MDMVS_CONNECTED) == 0)
         {
            status = TRUE;
         }
#ifdef DMP_X_BROADCOM_COM_IPV6_1
         if (cmsUtl_strcmp(pppConnObj->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) == 0)
         {
            status = TRUE;
         }
#endif
      }
      else if (queryIfName == NULL)
      {
         if (cmsUtl_strcmp(pppConnObj->connectionStatus, MDMVS_CONNECTED) == 0)
         {
            /* sender is asking for any WAN connection up, and we found one */
            found = TRUE;
            status = TRUE;
         }
#ifdef DMP_X_BROADCOM_COM_IPV6_1
         if (cmsUtl_strcmp(pppConnObj->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) == 0)
         {
            found = TRUE;
            status = TRUE;
         }
#endif
      }

      cmsObj_free((void **) &pppConnObj);
   }

   cmsLck_releaseLock();

   /* reuse the msg to send the reply */
   msg->dst = msg->src;
   msg->src = EID_SSK;
   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->wordData = status;

   cmsLog_debug("wan conn ifName=%s, dstEid=0x%" PRIx64 ", status=%d",
                 queryIfName, msg->dst, status);

   if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg send failed, ret=%d",ret);
   }

   return;
}


void processDhcpcStateChanged_igd(CmsMsgHeader *msg)
{
   DhcpcStateChangedMsgBody *dhcpcInfo = (DhcpcStateChangedMsgBody *) (msg + 1);
   WanIpConnObject *ipConn=NULL;

   if (msg->dataLength < sizeof(DhcpcStateChangedMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), dhcp client status update dropped!",
                   msg->dataLength, (unsigned int)sizeof(DhcpcStateChangedMsgBody));
      return;
   }
   LanIpIntfObject *lanIpIntfObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found=FALSE;
   UINT32 pid;
   CmsRet ret;
#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT
   int isIpv6 = 0;
#endif

   /* Processing below may trigger the retrieval/update on many objects,
    * lock all zones to be safe.
    */
   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, dhcp client status update dropped!", ret);
      /* hmm, this is bad, I can't update the MDM with new dhcpc info */
      return;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);


#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT 
#if defined(BRCM_PKTCBL_SUPPORT)
   ret = dalVoice_SetIpFamily( NULL, MDMVS_IPV4 );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not set the IP address family(IPV4) for voice, ret=%d", ret);
   }
#endif

   ret = voice_GetIpFamily(&isIpv6);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLck_releaseAllZoneLocks();
      return;
   }
#endif
  
   pid = PID_IN_EID(msg->src);

   cmsLog_debug("dhcpc pid=%d dataLength=%d addressAssigned=%d expired=%d", pid, msg->dataLength, dhcpcInfo->addressAssigned, dhcpcInfo->isExpired);

   if (dhcpcInfo->addressAssigned)
   {
      cmsLog_debug("assigned ip=%s netmask=%s gateway=%s nameserver=%s",
                   dhcpcInfo->ip,
                   dhcpcInfo->mask,
                   dhcpcInfo->gateway,
                   dhcpcInfo->nameserver);

      if (strlen(dhcpcInfo->acsURL) > 0 ||
          strlen(dhcpcInfo->acsProvisioningCode) > 0 ||
          dhcpcInfo->cwmpRetryMinimumWaitInterval != 0 ||
          dhcpcInfo->cwmpRetryIntervalMultiplier != 0)
      {
         /*
          * Don't know whether to do this first or set connection up first.
          * Should be OK either way.  If I do this first, tr69c will wake up
          * but find that wan connection is not up yet, so it won't try to
          * connect to the ACS.
          */
         cmsLog_debug("got acsURL=%s provisioningCode=%s MinWaitInterval=%d intMult=%d",
                      dhcpcInfo->acsURL,
                      dhcpcInfo->acsProvisioningCode,
                      dhcpcInfo->cwmpRetryMinimumWaitInterval,
                      dhcpcInfo->cwmpRetryIntervalMultiplier);
#ifdef SUPPORT_TR69C
         setAcsParams(dhcpcInfo->acsURL, dhcpcInfo->acsProvisioningCode,
                      dhcpcInfo->cwmpRetryMinimumWaitInterval,
                      dhcpcInfo->cwmpRetryIntervalMultiplier);
#endif
      }

      while ((!found) && 
             ((ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void **) &ipConn)) == CMSRET_SUCCESS))
      {
         cmsLog_debug("addressing type=%s", ipConn->addressingType);
         if (!(cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED)) &&
             !(cmsUtl_strcmp(ipConn->addressingType, MDMVS_DHCP)) &&
             (ipConn->X_BROADCOM_COM_DhcpcPid == pid))
         {
            /*
             * We know this is the correct IPConn object because we have
             * matched up the dhcpc pid.
             */
            found = TRUE;

            CMSMEM_REPLACE_STRING(ipConn->externalIPAddress, dhcpcInfo->ip);
            CMSMEM_REPLACE_STRING(ipConn->subnetMask, dhcpcInfo->mask);
            CMSMEM_REPLACE_STRING(ipConn->defaultGateway, dhcpcInfo->gateway);
            CMSMEM_REPLACE_STRING(ipConn->DNSServers, dhcpcInfo->nameserver);

            if (ipConn->externalIPAddress == NULL ||
                ipConn->subnetMask == NULL ||
                ipConn->defaultGateway == NULL ||
                ipConn->DNSServers == NULL)
                {
                   cmsLog_error("one or more allocations in ipConn failed");
                   cmsObj_free((void **) &ipConn);
                }
         }
         else
         {
            /*
             * This instance of the ipConn object is not the one we want.
             * free it and go back up to the while loop to get the next instance.
             */
            cmsObj_free((void **) &ipConn);
         }
      }

      if (!found)
      {
         /* maybe this dhcpc was running on LAN side? */
         INIT_INSTANCE_ID_STACK(&iidStack);
         while ((!found) &&
                ((ret = cmsObj_getNext(MDMOID_LAN_IP_INTF, &iidStack, (void **) &lanIpIntfObj)) == CMSRET_SUCCESS))
         {
            if (!cmsUtl_strcmp(lanIpIntfObj->IPInterfaceAddressingType, MDMVS_DHCP) &&
                lanIpIntfObj->X_BROADCOM_COM_DhcpcPid == pid)
            {
               found = TRUE;

               printf("DHCP acquired LAN side IP address %s (dns=%s gateway=%s)\n",
                       dhcpcInfo->ip, dhcpcInfo->nameserver, dhcpcInfo->gateway);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DhcpConnectionStatus, MDMVS_CONNECTED);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->IPInterfaceIPAddress, dhcpcInfo->ip);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->IPInterfaceSubnetMask, dhcpcInfo->mask);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DhcpDefaultGateway, dhcpcInfo->gateway);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DNSServers, dhcpcInfo->nameserver);

            }
            else
            {
               cmsObj_free((void **) &lanIpIntfObj);
            }
         }
      }

      if (!found)
      {
         cmsLog_error("No Dynamic IPoE connection found!");
      }
      else
      {
         if (ipConn != NULL)
         {
#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
            /* If dhcp server provided ntp servers, set that first */
            if (strlen(dhcpcInfo->ntpserver) > 0)
            {
               cmsLog_debug("Got ntpserver(s)=%s", dhcpcInfo->ntpserver);
               setNtpServers(dhcpcInfo->ntpserver);
            }
#endif /* DMP_TIME_1 or DMP_DEVICE2_TIME_1 */
            /* update the 6rd tunnel configuration if there is any */
            dalTunnel_update6rdObject( dhcpcInfo->prefix, dhcpcInfo->brAddr, ipConn->X_BROADCOM_COM_IfName,
                                       (SINT32)dhcpcInfo->ipv4MaskLen, (SINT32)dhcpcInfo->ipv6PrefixLen );

            CMSMEM_REPLACE_STRING(ipConn->connectionStatus, MDMVS_CONNECTED);

#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
            if (isAutoDetectionEnabled)
            {
               ipConn->X_BROADCOM_COM_LastConnected = TRUE;
            }
            else
            {
               ipConn->X_BROADCOM_COM_LastConnected = FALSE;
            }
#endif 
            if ((ret = cmsObj_set(ipConn, &iidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("set of ipConn failed, ret=%d", ret);
            }

            /* Send Wan Connection Up event msg */
            sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_UP,
                               ipConn->X_BROADCOM_COM_IfName);

#if defined(BRCM_VOICE_SUPPORT)
#if VOICE_IPV6_SUPPORT
            if ( !isIpv6 )
#endif
            {
               if ( isVoiceOnAnyWan || voiceWanIfName )
               {
                  initVoiceOnWanIntfLocked(ipConn->X_BROADCOM_COM_IfName, ipConn->externalIPAddress);
               }
            }
#endif
            cmsObj_free((void **) &ipConn);
         }
         else if (lanIpIntfObj != NULL)
         {
            cmsLog_debug("setting new state to %s", lanIpIntfObj->X_BROADCOM_COM_DhcpConnectionStatus);
            if (CMSRET_SUCCESS != (ret = cmsObj_set(lanIpIntfObj, &iidStack)))
            {
               cmsLog_error("set of lanIpIntfObj failed, ret=%d", ret);
            }

            /* XXX Temp: for now, pretend this is a WAN connection.
             * Generate the event msg in case tr69c is waiting for it.
             */
            sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_UP,
                               lanIpIntfObj->X_BROADCOM_COM_IfName);

            cmsObj_free((void **) &lanIpIntfObj);
         }
      }
   }
   else
   {
      /* When WAN connection lease expires and dhcpc fail to renew the lease, 
       * dhcpc will notify ssk with the following info:
       * 1) addressAssigned == FALSE 
       * 2) isExpired == TRUE
       * Ssk needs to set this WAN connection status to "Connecting" to tear down the layer  3 related ip services
       * but leave the dhcpc running since layer 2 WAN link is still up.
       */
     if(dhcpcInfo->isExpired)
     {
         while ((!found) && 
                ((ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void **) &ipConn)) == CMSRET_SUCCESS))
         {
            cmsLog_debug("addressing type=%s", ipConn->addressingType);
            if (!(cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED)) &&
                !(cmsUtl_strcmp(ipConn->addressingType, MDMVS_DHCP)) &&

                (ipConn->X_BROADCOM_COM_DhcpcPid == pid))
            {
               /*
                * We know this is the correct IPConn object because we have
                * matched up the dhcpc pid.
                */
               found = TRUE;
               sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_DOWN,
                                  ipConn->X_BROADCOM_COM_IfName);

               /* clean up this WAN ip connection */
               CMSMEM_REPLACE_STRING(ipConn->connectionStatus, MDMVS_CONNECTING);
               CMSMEM_REPLACE_STRING(ipConn->externalIPAddress, "0.0.0.0");
               CMSMEM_REPLACE_STRING(ipConn->subnetMask, "0.0.0.0");
               CMSMEM_REPLACE_STRING(ipConn->defaultGateway, "0.0.0.0");
               CMSMEM_REPLACE_STRING(ipConn->DNSServers, "0.0.0.0");

               if ((ret = cmsObj_set(ipConn, &iidStack)) != CMSRET_SUCCESS)
               {
                   cmsLog_error("set of ipConn failed, ret=%d", ret);
               }
            }
            cmsObj_free((void **) &ipConn);
         }

         /* maybe this dhcpc was running on LAN side? */
         INIT_INSTANCE_ID_STACK(&iidStack);
         while ((!found) &&
                ((ret = cmsObj_getNext(MDMOID_LAN_IP_INTF, &iidStack, (void **) &lanIpIntfObj)) == CMSRET_SUCCESS))
         {
            if (!cmsUtl_strcmp(lanIpIntfObj->IPInterfaceAddressingType, MDMVS_DHCP) &&
                lanIpIntfObj->X_BROADCOM_COM_DhcpcPid == pid)
            {
               found = TRUE;

               // XXX Temp: for consistency with the address acquired case,
               // if we lose the address, generate WAN_CONNECTION_DOWN event.
               sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_DOWN,
                                  lanIpIntfObj->X_BROADCOM_COM_IfName);

               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DhcpConnectionStatus, MDMVS_CONNECTING);
               CMSMEM_REPLACE_STRING(lanIpIntfObj->IPInterfaceIPAddress, "0.0.0.0");
               CMSMEM_REPLACE_STRING(lanIpIntfObj->IPInterfaceSubnetMask, "0.0.0.0");
               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DhcpDefaultGateway, "0.0.0.0");
               CMSMEM_REPLACE_STRING(lanIpIntfObj->X_BROADCOM_COM_DNSServers, "0.0.0.0");

               if ((ret = cmsObj_set(lanIpIntfObj, &iidStack)) != CMSRET_SUCCESS)
               {
                   cmsLog_error("set of lanIpIntfObj failed, ret=%d", ret);
               }
            }
            cmsObj_free((void **) &lanIpIntfObj);
         }
      }
   }

   cmsLck_releaseAllZoneLocks();

   /*
    * Now that ssk has updated the data model (and the RCL handler functions
    * had a chance to run), send this event to smd for general distribution.
    * Most apps will not need to subscribe to the DHCPC state changed event.
    * It makes more sense for them to subscribe to the WAN_CONNECTION_UP event.
    */
   msg->dst = EID_SMD;
   if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to forward dhcp state changed message, ret=%d", ret);
   }

   return;
}


#ifdef DMP_X_BROADCOM_COM_IPV6_1 /* aka SUPPORT_IPV6 */

#define IFADDRCONF_ADD     0
#define IFADDRCONF_REMOVE  1

void processDhcp6cStateChanged_igd(const CmsMsgHeader *msg)
{
   Dhcp6cStateChangedMsgBody *dhcp6cInfo = (Dhcp6cStateChangedMsgBody *) (msg + 1);
   WanIpConnObject  *ipConn  = NULL;

   if (msg->dataLength < sizeof(Dhcp6cStateChangedMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), dhcp6 client status update dropped!",
                   msg->dataLength, (unsigned int)sizeof(Dhcp6cStateChangedMsgBody));
      return;
   }
   WanPppConnObject *pppConn = NULL;
   char ifName[CMS_IFNAME_LENGTH]={0};
   UBOOL8 isNPTv6 = FALSE;
   InstanceIdStack iidStack;
   UBOOL8 found;
   UINT32 pid;
   CmsRet ret;
#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT 
   int isIpv6 = 0;
#endif

   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      /* hmm, this is bad, I can't update the MDM with new dhcp6c info */
      return;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);


#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT
#if defined(BRCM_PKTCBL_SUPPORT)
   ret = dalVoice_SetIpFamily( NULL, MDMVS_IPV6 );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not set the IP address family(IPV6) for voice, ret=%d", ret);
   }
#endif

   ret = voice_GetIpFamily(&isIpv6);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLck_releaseAllZoneLocks();
      return;
   }
#endif
   
   pid = PID_IN_EID(msg->src);

   cmsLog_debug("pid=%d dataLength=%d", pid, msg->dataLength);
   cmsLog_debug("prefixAssigned=%d prefixCmd=%d sitePrefix=%s pdIfAddress=%s prefixPltime=%d prefixVltime=%d\n"
                "addrAssigned=%d addrCmd=%d address=%s ifname=%s\n"
                "dnsAssigned=%d nameserver=%s aftrAssigned=%d aftr=%s",
                dhcp6cInfo->prefixAssigned, dhcp6cInfo->prefixCmd, dhcp6cInfo->sitePrefix,
                dhcp6cInfo->pdIfAddress, dhcp6cInfo->prefixPltime, dhcp6cInfo->prefixVltime,
                dhcp6cInfo->addrAssigned, dhcp6cInfo->addrCmd, dhcp6cInfo->address, dhcp6cInfo->ifname, 
                dhcp6cInfo->dnsAssigned, dhcp6cInfo->nameserver, dhcp6cInfo->aftrAssigned, dhcp6cInfo->aftr);



   INIT_INSTANCE_ID_STACK(&iidStack);
   found = FALSE;

   /* Search the WAN connection object */
   while ((!found) && 
          ((ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void **)&ipConn)) == CMSRET_SUCCESS))
   {
      if ((cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED) == 0) &&
          (ipConn->X_BROADCOM_COM_Dhcp6cPid == pid))
      {
         found = TRUE;
         cmsUtl_strncpy(ifName, ipConn->X_BROADCOM_COM_IfName, sizeof(ifName));
         isNPTv6 = ipConn->X_BROADCOM_COM_Dhcp6cForNPTv6Prefix;
      }
      else
      {
         cmsObj_free((void **) &ipConn);
      }            
   }

   if (!found)
   {
      ipConn = NULL;
      INIT_INSTANCE_ID_STACK(&iidStack);

      while ((!found) && 
             ((ret = cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void **)&pppConn)) == CMSRET_SUCCESS))
      {
         if (pppConn->X_BROADCOM_COM_Dhcp6cPid == pid)
         {
            found = TRUE;
            cmsUtl_strncpy(ifName, pppConn->X_BROADCOM_COM_IfName, sizeof(ifName));
            isNPTv6 = pppConn->X_BROADCOM_COM_Dhcp6cForNPTv6Prefix;
         }
         else
         {
            cmsObj_free((void **) &pppConn);
         }            
      }

      if (!found)
      {
         //cmsLog_error("No WAN connection found!");
         pppConn = NULL;
      }
   }

   if (found)
   {
      UBOOL8 connected=FALSE;
      UBOOL8 pdChange = 0;

      cmsLog_debug("found a correct wanObj");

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
#ifdef SUPPORT_TR69C
         setAcsParams(dhcp6cInfo->acsURL, dhcp6cInfo->acsProvisioningCode,
                      dhcp6cInfo->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfo->cwmpRetryIntervalMultiplier);
#endif
      }

#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
      if (strlen(dhcp6cInfo->ntpserver) > 0)
      {
         cmsLog_debug("got ntpserver(s)=%s", dhcp6cInfo->ntpserver);
         setNtpServers(dhcp6cInfo->ntpserver);
      }
#endif /* DMP_TIME_1 or DMP_DEVICE2_TIME_1 */

      /* dhcp6c receives an IPv6 address for WAN interface */
      if (dhcp6cInfo->addrAssigned)
      {
         if (dhcp6cInfo->addrCmd == IFADDRCONF_ADD)
         {
            cmsLog_debug("assigned IPv6 address");
            connected = TRUE;

            if (ipConn)
            {
               if (!cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IfName, dhcp6cInfo->ifname))
               {
                  REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_ExternalIPv6Address, dhcp6cInfo->address);
                  REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
               }
            }
            else
            {
               if (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, dhcp6cInfo->ifname))
               {
                  REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_ExternalIPv6Address, dhcp6cInfo->address);
                  REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
               }
            }
         }
         else  /* IFADDRCONF_REMOVE */
         {
            cmsLog_debug("remove IPv6 address");

            if (ipConn)
            {
               if (!cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IfName, dhcp6cInfo->ifname))
               {
                  CMSMEM_FREE_BUF_AND_NULL_PTR(ipConn->X_BROADCOM_COM_ExternalIPv6Address);
               }
            }
            else
            {
               if (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, dhcp6cInfo->ifname))
               {
                  CMSMEM_FREE_BUF_AND_NULL_PTR(pppConn->X_BROADCOM_COM_ExternalIPv6Address);
               }
            }

            cmsLog_debug("FIXME: update connection status for address removal!!");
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
            if (ipConn)
            {
               if ( cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix) != 0 )
               {
                  CMSMEM_REPLACE_STRING(ipConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix);
                  pdChange = 1;
               }

               if (dhcp6cInfo->prefixVltimeOld != 0)
               {
                  CMSMEM_REPLACE_STRING(ipConn->X_BROADCOM_COM_IPv6SitePrefixOld, dhcp6cInfo->sitePrefixOld);
                  ipConn->X_BROADCOM_COM_IPv6SitePrefixVltimeOld = dhcp6cInfo->prefixVltimeOld;
               }

               REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
               ipConn->X_BROADCOM_COM_IPv6SitePrefixPltime = dhcp6cInfo->prefixPltime;
               ipConn->X_BROADCOM_COM_IPv6SitePrefixVltime = dhcp6cInfo->prefixVltime;
               ipConn->X_BROADCOM_COM_IPv6SitePrefixExclAddr = dhcp6cInfo->prefixExclAddr;
               ipConn->X_BROADCOM_COM_IPv6SitePrefixExclLen = dhcp6cInfo->prefixExclLen;
               ipConn->X_BROADCOM_COM_IPv6PrefixDelegationEnabled = TRUE;
            }
            else
            {
               if ( cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix) != 0 )
               {
                  CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix);
                  pdChange = 1;
               }

               if (dhcp6cInfo->prefixVltimeOld != 0)
               {
                  CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_IPv6SitePrefixOld, dhcp6cInfo->sitePrefixOld);
                  pppConn->X_BROADCOM_COM_IPv6SitePrefixVltimeOld = dhcp6cInfo->prefixVltimeOld;
               }

               REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
               pppConn->X_BROADCOM_COM_IPv6SitePrefixPltime = dhcp6cInfo->prefixPltime;
               pppConn->X_BROADCOM_COM_IPv6SitePrefixVltime = dhcp6cInfo->prefixVltime;
               pppConn->X_BROADCOM_COM_IPv6SitePrefixExclAddr = dhcp6cInfo->prefixExclAddr;
               pppConn->X_BROADCOM_COM_IPv6SitePrefixExclLen = dhcp6cInfo->prefixExclLen;
               pppConn->X_BROADCOM_COM_IPv6PrefixDelegationEnabled = TRUE;
            }
         }
         else  /* IFADDRCONF_REMOVE: prefix remove */
         {
            cmsLog_debug("remove prefix");

            if (ipConn)
            {
                if (cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix) == 0)
                {
                   /* Remove current Prefix */
                   cmsLog_debug("Remove current Prefix");
                  
                   CMSMEM_FREE_BUF_AND_NULL_PTR(ipConn->X_BROADCOM_COM_IPv6SitePrefix);
                   CMSMEM_FREE_BUF_AND_NULL_PTR(ipConn->X_BROADCOM_COM_IPv6SitePrefixOld);
                   ipConn->X_BROADCOM_COM_IPv6PrefixDelegationEnabled = FALSE;
                }
                else if (cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IPv6SitePrefixOld, dhcp6cInfo->sitePrefix) == 0)
                {
                    CMSMEM_FREE_BUF_AND_NULL_PTR(ipConn->X_BROADCOM_COM_IPv6SitePrefixOld);
                    ipConn->X_BROADCOM_COM_IPv6SitePrefixVltimeOld = 0;
                }
            }
            else
            {
                if (cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6SitePrefix, dhcp6cInfo->sitePrefix) == 0)
                {
                   /* Remove current Prefix */
                   cmsLog_debug("Remove current Prefix");
                   CMSMEM_FREE_BUF_AND_NULL_PTR(pppConn->X_BROADCOM_COM_IPv6SitePrefix);
                   CMSMEM_FREE_BUF_AND_NULL_PTR(pppConn->X_BROADCOM_COM_IPv6SitePrefixOld);
                   pppConn->X_BROADCOM_COM_IPv6PrefixDelegationEnabled = FALSE;
                }
                else if (cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6SitePrefixOld, dhcp6cInfo->sitePrefix) == 0)
                {
                   CMSMEM_FREE_BUF_AND_NULL_PTR(pppConn->X_BROADCOM_COM_IPv6SitePrefixOld);
                   pppConn->X_BROADCOM_COM_IPv6SitePrefixVltimeOld = 0;
                }
             }
         }
      }

      /* dhcp6c receives dns information */
      if (dhcp6cInfo->dnsAssigned)
      {
         cmsLog_debug("assigned nameserver=%s", dhcp6cInfo->nameserver);
         if (ipConn)
         {
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6DNSServers, dhcp6cInfo->nameserver);
         }
         else if (pppConn)
         {
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6DNSServers, dhcp6cInfo->nameserver);
         }
      }

      /* dhcp6c receives domain name information */
      if ( dhcp6cInfo->domainNameAssigned && !IS_EMPTY_STRING(dhcp6cInfo->domainName) )
      {
         cmsLog_debug("assigned domain name=%s", dhcp6cInfo->domainName);
         if (ipConn)
         {
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6DomainName, dhcp6cInfo->domainName);
         }
         else if (pppConn)
         {
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6DomainName, dhcp6cInfo->domainName);
         }
      }

      /*
       * Even when dhcp6c is not used to get the WAN interface IP address,
       * use this message as a trigger to check the WAN interface IP.
       * Maybe we've been assigned an address by SLAAC.
       * (a)IA+PD mode:dhcp6c send dhcp6cInfo->addrAssigned with 0 to update PD
       * (b)PD mode:dhcp6c send dhcp6cInfo->addrAssigned with 1 and dhcp6cInfo->ifname with 'br' to update PD
       */
      if (((!dhcp6cInfo->addrAssigned) || !cmsUtl_strncmp(dhcp6cInfo->ifname, "br", 2)) && 
          ((ipConn && !cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED)) ||
           (pppConn && !cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED)))
         )
      {
         char guAddr[CMS_IPADDR_LENGTH]={0};
         char guAddrPrefix[CMS_IPADDR_LENGTH]={0};
         UINT32 prefixLen=0;
         CmsRet r2;

         r2 = cmsNet_getGloballyUniqueIfAddr6(ifName, guAddr, &prefixLen);
         if (CMSRET_SUCCESS == r2)
         {
            if (0 > snprintf(guAddrPrefix, CMS_IPADDR_LENGTH, "%s/%d", guAddr, prefixLen))
            {
               cmsLog_error("snprintf failed to write '%s/%d' into guAddrPrefix", guAddr, prefixLen);
               guAddrPrefix[0] = 0;
            }
            cmsLog_debug("Detected GloballyUnique Addr6 %s, mark connection up!", guAddrPrefix);
            connected = TRUE;

            if (ipConn)
            {
               REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_ExternalIPv6Address, guAddrPrefix);
            }
            else
            {
               REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_ExternalIPv6Address, guAddrPrefix);
            }
         }
      }

      /* 
       * dhcp6c receives AFTR information
       * TODO: should we update aftr even WAN is not connected?
       */
      if ( connected && dhcp6cInfo->aftrAssigned && !IS_EMPTY_STRING(dhcp6cInfo->aftr) )
      {
         cmsLog_debug("assigned aftr=%s", dhcp6cInfo->aftr);

         /* update the DS-Lite tunnel configuration if there is any */
         if (ipConn)
         {
            dalTunnel_updateDSLiteObject( dhcp6cInfo->aftr, ipConn->X_BROADCOM_COM_IfName );
         }
         else if (pppConn)
         {
            dalTunnel_updateDSLiteObject( dhcp6cInfo->aftr, pppConn->X_BROADCOM_COM_IfName );
         }
      }

      if (ipConn)
      {
         ret = cmsObj_set(ipConn, &iidStack);
      }
      else
      {
         ret = cmsObj_set(pppConn, &iidStack);
      }
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsObj_set returns error. ret=%d", ret);
      }

      if (connected)
      {
         cmsLog_debug("sending WAN_CONNECTION_UP msg for IPv6 connection %s", ifName);

         /* Address assign to PD interface: br0, the only prefix-interface in DHCP6C_IAPD_ASSOC */
         if (!isNPTv6 && pdChange && !IS_EMPTY_STRING(dhcp6cInfo->pdIfAddress) )
         {
            cmsLog_debug("delegate LAN IPv6 address: %s", dhcp6cInfo->pdIfAddress);

            if ( (ret = dalWan_addDelegatedAddrEntry(ifName, dhcp6cInfo->pdIfAddress, "br0", MDMVS_WANDELEGATED)) != CMSRET_SUCCESS )
            {
               cmsLog_error("prefix assignment fails at address assignment on PD interface!!");
            }
         }
         else
         {
            if ( pdChange == 0 )
            {
               cmsLog_debug("prefix assignment remains the same");
            }
            else if ( isNPTv6 )
            {
               cmsLog_debug("it is NPTv6 prefix");
            }
            else
            {
               cmsLog_error("prefix assignment changes for PD interface without providing pdIfAddr");
            }
         }

         sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_UP, ifName);
         
#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT
         if ( isIpv6 && (isVoiceOnAnyWan || voiceWanIfName) )
         {
            if (ipConn)
            {
               initVoiceOnWanIntfLocked(ipConn->X_BROADCOM_COM_IfName, ipConn->X_BROADCOM_COM_ExternalIPv6Address);
            }
            else
            {
               initVoiceOnWanIntfLocked(pppConn->X_BROADCOM_COM_IfName, pppConn->X_BROADCOM_COM_ExternalIPv6Address);
            }
         }
#endif		 
      }
   }

   cmsObj_free((void **) &ipConn);
   cmsObj_free((void **) &pppConn);

   cmsLck_releaseAllZoneLocks();
   return;

}  /* End of processDhcp6cStateChanged() */

void processRAStatus6Info_igd(const CmsMsgHeader *msg)
{
   CmsRet ret;
   RAStatus6MsgBody *raInfo = (RAStatus6MsgBody *) (msg + 1);
   WanIpConnObject  *ipConn  = NULL;

   if (msg->dataLength < sizeof(RAStatus6MsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), RA status update dropped!",
                   msg->dataLength, (unsigned int)sizeof(RAStatus6MsgBody));
      return;
   }
   WanPppConnObject *pppConn = NULL;
   char ifName[CMS_IFNAME_LENGTH]={0};
   char  raPrefix[BUFLEN_48 + BUFLEN_8];
   InstanceIdStack iidStack;
   UBOOL8 found;

   cmsLog_debug("PIO with L<%d> A<%d> plt<%u> vlt<%u> prefix<%s/%u>", 
                raInfo->pio_L_flag, raInfo->pio_A_flag, raInfo->pio_plt, 
                raInfo->pio_vlt, raInfo->pio_prefix, raInfo->pio_prefixLen);

   cmsLog_debug("dns with servers<%s>, lifetime<%d>", 
                raInfo->dns_servers, raInfo->dns_lifetime);

   cmsLog_debug("domain with domain<%s>, lifetime<%d>", 
                raInfo->domainName, raInfo->domainName_lifetime);

   cmsLog_debug("gwAddr<%s> rtrLife<%d> M<%d> O<%d> ifName<%s>", 
                raInfo->router, raInfo->router_lifetime, raInfo->router_M_flags, 
                raInfo->router_O_flags, raInfo->ifName);

   /* No need to monitor RA at LAN network */
   if (cmsUtl_strcmp(raInfo->ifName, "br0") == 0)
   {
      return;
   }

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, ramonitor update dropped!", ret);
      return;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);
   found = FALSE;

   /* Search the WAN connection object */
   while ((!found) && 
          ((ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void **)&ipConn)) == CMSRET_SUCCESS))
   {
      if ((!cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED)) &&
          (!cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IfName, raInfo->ifName)))
      {
         found = TRUE;
         cmsUtl_strncpy(ifName, ipConn->X_BROADCOM_COM_IfName, sizeof(ifName));
      }
      else
      {
         cmsObj_free((void **) &ipConn);
      }            
   }

   if (!found)
   {
      ipConn = NULL;
      INIT_INSTANCE_ID_STACK(&iidStack);

      while ((!found) && 
             ((ret = cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void **)&pppConn)) == CMSRET_SUCCESS))
      {
         if (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, raInfo->ifName))
         {
            found = TRUE;
            cmsUtl_strncpy(ifName, pppConn->X_BROADCOM_COM_IfName, sizeof(ifName));
         }
         else
         {
            cmsObj_free((void **) &pppConn);
         }            
      }

      if (!found)
      {
         pppConn = NULL;
      }
   }

   if (found)
   {
      char guAddr[CMS_IPADDR_LENGTH]={0};
      char guAddrPrefix[CMS_IPADDR_LENGTH]={0};
      UBOOL8 connected=FALSE;
      UINT32 prefixLen=0;
      CmsRet r2;

      if (!raInfo->router_M_flags && !raInfo->router_O_flags)
      {
         r2 = cmsNet_getGloballyUniqueIfAddr6(ifName, guAddr, &prefixLen);
         if (CMSRET_SUCCESS == r2)
         {
            if (0 > snprintf(guAddrPrefix, CMS_IPADDR_LENGTH, "%s/%d", guAddr, prefixLen))
            {
               cmsLog_error("snprintf failed to write '%s/%d' into guAddrPrefix", guAddr, prefixLen);
               guAddrPrefix[0] = 0;
            }
            cmsLog_debug("Detected GloballyUnique Addr6 %s, mark connection up!", guAddrPrefix);
            connected = TRUE;
         }
      }

      if (ipConn)
      {
         ipConn->X_BROADCOM_COM_MFlag = (raInfo->router_M_flags?1:0);
         ipConn->X_BROADCOM_COM_OFlag = (raInfo->router_O_flags?1:0);
         ipConn->X_BROADCOM_COM_AFlag = (raInfo->pio_A_flag?1:0);
         ipConn->X_BROADCOM_COM_LFlag = (raInfo->pio_L_flag?1:0);
		 
         if (!IS_EMPTY_STRING(raInfo->pio_prefix))
         {
             *raPrefix = '\0'; 
             snprintf(raPrefix, sizeof(raPrefix), "%s/%u", raInfo->pio_prefix, raInfo->pio_prefixLen);
             REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6RaPrefix, raPrefix);
         }
   
         if (!raInfo->router_M_flags && !raInfo->router_O_flags && connected)
         {/* If no DHCP demand, we should check if we get ipv6 address, and update the status and ip address. */
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_ExternalIPv6Address, guAddrPrefix);
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
         }

         if (raInfo->router_lifetime)
         {
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_DefaultIPv6Gateway, raInfo->router);
         }
         else
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(ipConn->X_BROADCOM_COM_DefaultIPv6Gateway);
         }

         if (raInfo->dns_lifetime)
         {
            REPLACE_STRING_IF_NOT_EQUAL(ipConn->X_BROADCOM_COM_IPv6DNSServers, raInfo->dns_servers);
         }

         ret = cmsObj_set(ipConn, &iidStack);
      }
      else
      {
         pppConn->X_BROADCOM_COM_MFlag = (raInfo->router_M_flags?1:0);
         pppConn->X_BROADCOM_COM_OFlag = (raInfo->router_O_flags?1:0);
         pppConn->X_BROADCOM_COM_AFlag = (raInfo->pio_A_flag?1:0);
         pppConn->X_BROADCOM_COM_LFlag = (raInfo->pio_L_flag?1:0);

         if (!IS_EMPTY_STRING(raInfo->pio_prefix))
         {
             *raPrefix = '\0'; 
             snprintf(raPrefix, sizeof(raPrefix), "%s/%u", raInfo->pio_prefix, raInfo->pio_prefixLen);
             REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6RaPrefix, raPrefix);
         }

         if (!raInfo->router_M_flags && !raInfo->router_O_flags && connected)
         {/* If no DHCP demand, we should check if we get ipv6 address, and update the status and ip address. */
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_ExternalIPv6Address, guAddrPrefix);
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);
         }

         if (raInfo->router_lifetime)
         {
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_DefaultIPv6Gateway, raInfo->router);
         }
         else
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(pppConn->X_BROADCOM_COM_DefaultIPv6Gateway);
         }

         if (raInfo->dns_lifetime)
         {
            REPLACE_STRING_IF_NOT_EQUAL(pppConn->X_BROADCOM_COM_IPv6DNSServers, raInfo->dns_servers);
         }

         ret = cmsObj_set(pppConn, &iidStack);
      }
   }

   cmsObj_free((void **) &ipConn);
   cmsObj_free((void **) &pppConn);

   cmsLck_releaseLock();
}
#endif  /* DMP_X_BROADCOM_COM_IPV6_1 */



#if defined(DMP_DEVICE2_BASELINE_1) && defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1)

static UBOOL8 getDev2PppFromIgdPpp(const InstanceIdStack *igdPppIidStack,
                                   InstanceIdStack *dev2PppIidStack)
{
   MdmPathDescriptor pathDesc=EMPTY_PATH_DESCRIPTOR;
   char *igdPppFullPath=NULL;
   UBOOL8 found;
   CmsRet ret;

   /* convert the TR98/IGD PPP object to fullpath */
   pathDesc.oid = MDMOID_WAN_PPP_CONN;
   pathDesc.iidStack = *igdPppIidStack;
   if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &igdPppFullPath)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_pathDescriptorToFullPath returns error. ret=%d", ret);
      return FALSE;
   }


   /* Use the interface stack to find the DEV2 PPP object above the
    * TR98/IGD PPP object.
    */
   INIT_PATH_DESCRIPTOR(&pathDesc);
   found = getUpperLayerPathDescFromLowerLayerLocked(igdPppFullPath,
                                                     MDMOID_DEV2_PPP_INTERFACE,
                                                     &pathDesc);
   if (!found)
   {
      cmsLog_error("Could not find DEV2_PPP object above %s", igdPppFullPath);
   }
   else
   {
      *dev2PppIidStack = pathDesc.iidStack;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(igdPppFullPath);

   return found;
}
#endif  /* DMP_DEVICE2_BASELINE_1 && DMP_X_BROADCOM_COM_DEV2_IPV6_1 */


void processPppStateChanged_igd(CmsMsgHeader *msg)
{
   PppoeStateChangeMsgBody *pppInfo = (PppoeStateChangeMsgBody *) (msg + 1);
   WanPppConnObject *pppConn=NULL;

   if (msg->dataLength < sizeof(PppoeStateChangeMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), PPP state change dropped!",
                   msg->dataLength, (unsigned int)sizeof(PppoeStateChangeMsgBody));
      return;
   }
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found=FALSE;
   UINT32 pid;
   CmsRet ret;
#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT 
   int isIpv6 = 0;
#endif

   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, ppp connection state update dropped!", ret);
      /* hmm, this is bad, I can't update the MDM with new pppd info */
      return;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);


#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT
   ret = voice_GetIpFamily(&isIpv6);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLck_releaseAllZoneLocks();
      return;
   }
#endif

   pid = PID_IN_EID(msg->src);

   cmsLog_debug("ppp pid=%d dataLength=%d state=%d, lastConnectionError=%s", 
      pid, msg->dataLength, pppInfo->pppState, pppInfo->ppplastconnecterror);


   while ((!found) && 
          ((ret = cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void **) &pppConn)) == CMSRET_SUCCESS))
   {
#ifdef DMP_X_BROADCOM_COM_L2TPAC_1  
      if(!cmsUtl_strncmp(pppConn->name, "L2tp", 4) && pid > 0)
      {
	      if(!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, pppInfo->ifname))
	      {
			  pppConn->X_BROADCOM_COM_PppdPid = pid;
		  }
      }	
#endif      	  
      if ((!cmsUtl_strcmp(pppConn->connectionType, MDMVS_IP_ROUTED)) &&
          (pppConn->X_BROADCOM_COM_PppdPid == pid))
      {
         /*
          * We know this this the correct PPPConn object because we've
          * matched up the pid.
          */
         found = TRUE;
      }
      else
      {
         /*
          * This instance of the pppConn object is not the one we want.
          * free it and go back up to the while loop to get the next instance.
          */
         cmsObj_free((void **) &pppConn);
      }            
   }

   if (!found)
   {
      cmsLog_debug("No pppoe connection found!");
      cmsLck_releaseAllZoneLocks();
      return;
   }

   /* lastConnectionError is alway set even there is no error */
   CMSMEM_REPLACE_STRING(pppConn->lastConnectionError, pppInfo->ppplastconnecterror);    

   switch(pppInfo->pppState) 
   {

   case BCM_PPPOE_CLIENT_STATE_PADO:
   case BCM_PPPOE_CLIENT_STATE_PADS:
   case BCM_PPPOE_CLIENT_STATE_CONFIRMED:
   case BCM_PPPOE_SERVICE_AVAILABLE:
      cmsLog_debug("waiting for ppp to come up; current state=%d", pppInfo->pppState);
      break;

   case BCM_PPPOE_CLIENT_STATE_DOWN:
      CMSMEM_REPLACE_STRING(pppConn->connectionStatus, MDMVS_DISCONNECTED);
      if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not set pppConn to DISCONNECTED state, ret=%d", ret);
      }
      break;

   case BCM_PPPOE_CLIENT_STATE_UP:
      {
         /* record the Connection Establish time */
         pppConn->X_BROADCOM_COM_ConnectionEstablishedTime = cmsTms_getSeconds();

         CMSMEM_REPLACE_STRING(pppConn->externalIPAddress, pppInfo->ip);
         CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_DefaultGateway, pppInfo->gateway);
         CMSMEM_REPLACE_STRING(pppConn->remoteIPAddress, pppInfo->gateway);
         CMSMEM_REPLACE_STRING(pppConn->DNSServers, pppInfo->nameserver);

         if (pppConn->externalIPAddress == NULL ||
            pppConn->X_BROADCOM_COM_DefaultGateway == NULL ||
            pppConn->DNSServers == NULL ||
            pppConn->lastConnectionError == NULL)

         {
            cmsLog_error("one or more allocations in pppConn failed");
            cmsObj_free((void **) &pppConn);
            cmsLck_releaseAllZoneLocks();
            return;
         }

         cmsLog_debug("assigned ip=%s gateway=%s nameserver=%s lastConnectionError=%s servicename=%s",
                     pppConn->externalIPAddress,
                     pppConn->X_BROADCOM_COM_DefaultGateway,
                     pppConn->DNSServers,
                     pppConn->lastConnectionError,
                     pppInfo->servicename);

         /* set the ppp object to CONNECTED status */
         CMSMEM_REPLACE_STRING(pppConn->connectionStatus, MDMVS_CONNECTED);


#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
            if (isAutoDetectionEnabled)
            {
               pppConn->X_BROADCOM_COM_LastConnected = TRUE;
            }
            else
            {
               pppConn->X_BROADCOM_COM_LastConnected = FALSE;
            }
#endif

         if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("set of pppConn failed, ret=%d", ret);
         }

         /* Send Wan Connection Up event msg */
         sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_CONNECTION_UP,
                            pppConn->X_BROADCOM_COM_IfName);

#ifdef BRCM_VOICE_SUPPORT
#if VOICE_IPV6_SUPPORT
         if ( !isIpv6 )
#endif
         {
            if ( isVoiceOnAnyWan || voiceWanIfName )
            {
               initVoiceOnWanIntfLocked(pppConn->X_BROADCOM_COM_IfName, pppConn->externalIPAddress);
            }
         }
#endif
      }
          
      break;

#ifdef SUPPORT_IPV6
   case BCM_PPPOE_CLIENT_IPV6_STATE_UP:
      {
         /* TODO: record the Connection Establish time only for IPv4 */
         cmsLog_debug("IPv6CP is up: local<%s> remote<%s>", pppInfo->localIntfId, pppInfo->remoteIntfId);
#ifdef DMP_X_BROADCOM_COM_IPV6_1
         /*
          * For static connections, connection status is directly set to "Connected" state.
         */
         if (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6AddressingType, MDMVS_STATIC))
         {
            cmsLog_debug("PPP in static mode");

            CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED);

#if defined(BRCM_VOICE_SUPPORT) && VOICE_IPV6_SUPPORT
            if ( isIpv6 && (isVoiceOnAnyWan || voiceWanIfName) )
            {
               initVoiceOnWanIntfLocked(pppConn->X_BROADCOM_COM_IfName, pppConn->X_BROADCOM_COM_ExternalIPv6Address);
            }
#endif
         }
         else
         {
            /*
             * Connection status might be modified by processRAStatus6Info already, don't overwrite it.
            */
            if (cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED))
               CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTING);
            else
               cmsLog_debug("pppConn state is set already!");
         }
         /* set the ppp X_BROADCOM_COM_IPv6PppUp to true */
         pppConn->X_BROADCOM_COM_IPv6PppUp = TRUE;

         if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("set of pppConn failed, ret=%d", ret);
         }

         /* WAN IPv6 Connection is updated by the set above: rcl_wanPppConnObject() handles the IPv6 part */
#endif //DMP_X_BROADCOM_COM_IPV6_1

#if defined(DMP_DEVICE2_BASELINE_1) && defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1)
         {
            InstanceIdStack dev2PppIidStack = EMPTY_INSTANCE_ID_STACK;
            UBOOL8 found;

            found = getDev2PppFromIgdPpp(&iidStack, &dev2PppIidStack);
            if (!found)
            {
               cmsLog_error("Could not find DEV2_PPP object above WANPPPConn");
            }
            else
            {
               /* do the actual work in a common function */
               processPppv6StateUp_dev2(&dev2PppIidStack, pppInfo->localIntfId, pppInfo->remoteIntfId);
            }
         }
#endif  /* DMP_DEVICE2_BASELINE_1 && DMP_X_BROADCOM_COM_DEV2_IPV6_1 */

      }
      break;


   case BCM_PPPOE_CLIENT_IPV6_STATE_DOWN:
      cmsLog_debug("IPv6CP is down!");

#ifdef DMP_X_BROADCOM_COM_IPV6_1
      CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_DISCONNECTED);
      pppConn->X_BROADCOM_COM_IPv6PppUp = FALSE;

      if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not set pppConn to DISCONNECTED state, ret=%d", ret);
      }
#endif

#if defined(DMP_DEVICE2_BASELINE_1) && defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1)
      {
         InstanceIdStack dev2PppIidStack = EMPTY_INSTANCE_ID_STACK;
         UBOOL8 found;

         found = getDev2PppFromIgdPpp(&iidStack, &dev2PppIidStack);
         if (!found)
         {
            cmsLog_error("Could not find DEV2_PPP object above WANPPPConn");
         }
         else
         {
            /* do the actual work in a common function */
            processPppv6StateDown_dev2(&dev2PppIidStack);


            /*
             * No need to stop pppd here, even for IPv6 only: pppd is driven by pppConn->connectionStatus
             * and rcl_wanPppConnObject stops it when the layer 2 link goes down.
             */
#if 0
            if (!rutWan_isTransientLayer2LinkUp(pppConn->X_BROADCOM_COM_TransientLayer2LinkStatus) || STOP_PPPD(pppConn))
            {
               if ((ret = rutCfg_stopWanPppConnection(iidStack, pppConn, TRUE)) == CMSRET_SUCCESS)
               {
                  cmsLog_debug("rutCfg_stopWanPppConnection ok.");
               }
               else
               {
                  cmsLog_error("rutCfg_stopWanPppConnection failed, error %d", ret);
               }

#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1          
               /* reset it to FALSE */
               pppConn->X_BROADCOM_COM_StopPppD = FALSE;
#endif /* DMP_X_BROADCOM_COM_AUTODETECTION_1 */   
            }
#endif  /* 0 */
         }
      }
#endif /* DMP_DEVICE2_BASELINE_1 && DMP_X_BROADCOM_COM_DEV2_IPV6_1 */

      break;

#endif  //SUPPORT_IPV6


   case BCM_PPPOE_AUTH_FAILED:
   
     /* For authentification failed, connectionStatus is DISCONNECED and lastConnectionError is already
      * set by pppd to MDMVS_ERROR_AUTHENTICATION_FAILURE
      */
      CMSMEM_REPLACE_STRING(pppConn->connectionStatus, MDMVS_DISCONNECTED);
      
      if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not set pppConn to MDMVS_DISCONNECTED state, ret=%d", ret);
      }
      break;

   /*
   * Just update the lastConnectionError field - used by tr69 and ppp on demand.
   */
   case BCM_PPPOE_REPORT_LASTCONNECTERROR:
   
      CMSMEM_REPLACE_STRING(pppConn->lastConnectionError, pppInfo->ppplastconnecterror);
      if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not set pppConn lastConnectionError, ret=%d", ret);
      }
      break;
      
   default:
      cmsLog_error("Unsupported state=%d", pppInfo->pppState);
      break;
   }

   cmsLog_debug("Current state: %s", pppConn->connectionStatus);

   cmsObj_free((void **) &pppConn);
 
   cmsLck_releaseAllZoneLocks();

   /*
    * Now that ssk has updated the data model (and the RCL handler functions
    * had a chance to run), send this event to smd for general distribution.
    * Most apps will not need to subscribe to the PPP state changed event.
    * It makes more sense for them to subscribe to the WAN_CONNECTION_UP event.
    */
   msg->dst = EID_SMD;
   if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to forward ppp state changed message, ret=%d", ret);
   }
   
   return;
}


void processRequestPppChange_igd(const CmsMsgHeader *msg)
{
   char *pppIfName = (char *) (msg + 1);
   WanPppConnObject *pppConn=NULL;

   if (msg->dataLength == 0 || pppIfName[msg->dataLength - 1] != '\0')
   {
      cmsLog_error("invalid dataLength %u or missing null-terminator, PPP change request dropped!", msg->dataLength);
      return;
   }
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found=FALSE;
   UBOOL8 change = FALSE;
   CmsRet ret;


   cmsLog_debug("ppp request state =%d dataLength=%d intfName =%s", 
      msg->wordData, msg->dataLength, pppIfName);
      
   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

   while (!found && 
      cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void **)&pppConn) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, pppIfName))
   	{
   	   found = TRUE;
   	   break;
      }
      cmsObj_free((void **)&pppConn);
   }

   if (!found)
   {
      cmsLog_error("No ppp connection object found!");
      cmsLck_releaseAllZoneLocks();
      return;
   }

   /* for user request pppd down if in  the "Connected" connectionStatus */
   if (msg->wordData == USER_REQUEST_CONNECTION_DOWN && 
      !cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_CONNECTED))
   {
   
      CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_UserRequest, MDMVS_DOWN);
      change = TRUE;
   }
   else if (msg->wordData == USER_REQUEST_CONNECTION_UP && 
      !cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_DISCONNECTED))
   {
      /* for user request pppd up if  in the "Disconnected" connectionStatus */
      CMSMEM_REPLACE_STRING(pppConn->X_BROADCOM_COM_UserRequest, MDMVS_UP);
      change = TRUE;
   }
   
   if (change)
   {
      if ((ret = cmsObj_set(pppConn, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not set pppConn for user request. ret=%d", ret);
      }
   }
   else
   {
      cmsLog_debug("No need to change. user request=%d, connectStatus=%s", 
         msg->wordData, pppConn->X_BROADCOM_COM_UserRequest);
   }      

   cmsObj_free((void **)&pppConn);
   
   cmsLck_releaseAllZoneLocks();

   return;
   
}


CmsRet processWatchWanConnectionMsg(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   WatchedWanConnection *info = (WatchedWanConnection *) (msg + 1);
   void *wanConnObj=NULL;
   UBOOL8 wanLinkUp;
   
   if (msg->dataLength != sizeof(WatchedWanConnection))
   {
      cmsLog_error("Wrong msg! dataLength=%d expected=%zu", msg->dataLength, sizeof(WatchedWanConnection));
      return CMSRET_INTERNAL_ERROR;
   }

   cmsLog_debug("dataLen=%d, oid=%d, info->iidStack=%s, isAdd=%d, isStatic=%d, isDeleted=%d",
      msg->dataLength, info->oid, cmsMdm_dumpIidStack(&(info->iidStack)), info->isAdd, info->isStatic, info->isDeleted);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT*2)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, unable to watch wan connection!", ret);
      return ret;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

   if (info->isAdd == TRUE && (info->oid == MDMOID_WAN_IP_CONN || info->oid == MDMOID_WAN_PPP_CONN))
   {
      wanLinkUp = dalWan_isWanLayer2LinkUp(info->oid, &(info->iidStack));

      /*
       * if WAN link is already up, move the state machine along for this
       * WANIP or WANPPP connection object.  If wan link is not up yet, no
       * action is needed now.  All existing WANIP/PPP connection objects will be updated
       * when the wan link comes up.
       */
      if (wanLinkUp == TRUE)
      {
         cmsLog_debug("Layer 2 link already up");

         ret = cmsObj_get(info->oid, &(info->iidStack), OGF_NO_VALUE_UPDATE, &wanConnObj);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("could not get wanConn object to do update on, ret=%d", ret);
         }
         else
         {
#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
            if (isAutoDetectionEnabled)
            {
               addNewWanConnObj(&(info->iidStack), wanConnObj);
            }
            else
            {
               updateSingleWanConnStatusLocked(msgHandle, &(info->iidStack),
                                               wanConnObj, wanLinkUp);
               cmsObj_free(&wanConnObj);
            }                     
#else
            {
               updateSingleWanConnStatusLocked(msgHandle, &(info->iidStack),
                                               wanConnObj, wanLinkUp);
               cmsObj_free(&wanConnObj);
            }               
#endif
         }
      }
   }

#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
    if (!info->isAdd && (info->oid == MDMOID_WAN_IP_CONN || info->oid == MDMOID_WAN_PPP_CONN))
   {
      /* Remove case */
      if (isAutoDetectionEnabled)
      {
         cmsLog_debug("Do updateAutoDetectWanConnListForDeletion on: info->oid=%d, iidstack=%s",
            info->oid, cmsMdm_dumpIidStack(&(info->iidStack)));
         updateAutoDetectWanConnListForDeletion(&(info->iidStack), info->oid);
      }
      else
      {  
         cmsLog_debug("Ignore msg in auto detect profile without auto detect enabled");
      }
   } 
   else  if (info->isAutoDetectChange && info->oid != MDMOID_WAN_IP_CONN && info->oid != MDMOID_WAN_PPP_CONN)
   {
      
      wanLinkUp = dalWan_isWanLayer2LinkUp(info->oid, &(info->iidStack));
      cmsLog_debug("OLD auto detect flag=%d: info->oid=%d, iidstack=%s, wanLinkUp=%d", 
         isAutoDetectionEnabled, info->oid, cmsMdm_dumpIidStack(&(info->iidStack)), wanLinkUp);
      
      if (wanLinkUp)
      {
         /* Need to stop all connected WAN connection first
         */
         stopAllWanConn(msgHandle, &(info->iidStack), isAutoDetectionEnabled);
         
         /* get the new auto detection flag */
         isAutoDetectionEnabled = dalAutoDetect_isAutoDetectEnabled();
         cmsLog_debug("New auto detect flag=%d",  isAutoDetectionEnabled);
         
         if (isAutoDetectionEnabled)
         {
            UBOOL8 startNewConnection = FALSE;
            /* will start the auto detection wan connection process in processAutoDetectTask */
            cmsLog_debug("Auto detect: Disable -> Enable..");
            updateWanConnStatusInSubtreeLocked_n(msgHandle, &(info->iidStack),
                                                 wanLinkUp, startNewConnection);
         }
         else
         {
            cmsLog_debug("Auto detect: Enable -> Disable. Update with regular linkup process.");
            updateWanConnStatusInSubtreeLocked(msgHandle, &(info->iidStack),
                                               wanLinkUp);
         }
      } 
      else
      {
         cmsLog_error("Should not come to here.  The message should be sent only when the link is up.");
      }
      
   }
#endif /* DMP_X_BROADCOM_COM_AUTODETECTION_1 */

   cmsLck_releaseLock();   

   return ret;
}


void processDhcpcReqOptionReport_igd(CmsMsgHeader *msg)
{
   UBOOL8 found = FALSE;
   UINT32 pid = 0;
   DhcpcReqOptionReportMsgBody *reqOptionBody = (DhcpcReqOptionReportMsgBody *) (msg + 1);
   WanIpConnObject *ipConn = NULL;

   if (msg->dataLength < sizeof(DhcpcReqOptionReportMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), DHCP option report dropped!",
                   msg->dataLength, (unsigned int)sizeof(DhcpcReqOptionReportMsgBody));
      return;
   }
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret = CMSRET_SUCCESS;
  
   pid = PID_IN_EID(msg->src);

   cmsLog_debug("dhcpc pid=%d, leasedTime=%d, clientAddr=%s, serverAddr=%s",
      pid, reqOptionBody->leasedTime, reqOptionBody->clientAddress, reqOptionBody->serverAddress);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d, dhcp client report request option dropped!", ret);
      return;
   }

   while (found == FALSE && 
          cmsObj_getNextFlags(MDMOID_WAN_IP_CONN,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &ipConn) == CMSRET_SUCCESS)
   {
      cmsLog_debug("addressing type=%s", ipConn->addressingType);

      if (!(cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED)) &&
          !(cmsUtl_strcmp(ipConn->addressingType, MDMVS_DHCP)) &&
          (ipConn->X_BROADCOM_COM_DhcpcPid == pid))
      {
         found = TRUE;

         CMSMEM_REPLACE_STRING(ipConn->X_BROADCOM_COM_Op50IpAddress, reqOptionBody->clientAddress);
         CMSMEM_REPLACE_STRING(ipConn->X_BROADCOM_COM_Op54ServerIpAddress, reqOptionBody->serverAddress);
         ipConn->X_BROADCOM_COM_Op51LeasedTime = reqOptionBody->leasedTime;

         if ((ret = cmsObj_set(ipConn, &iidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to set WanIpConnObject, ret=%d", ret);
         }
      }

      cmsObj_free((void **) &ipConn);
   }

   cmsLck_releaseLock();
}


#ifdef SUPPORT_TR69C
void setAcsParams_igd(const char *acsURL, const char *provisioningCode,
                  UINT32 minWaitInterval, UINT32 intervalMultiplier)
{
   ManagementServerObject *mgmtObj=NULL;
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   UBOOL8 doSet=FALSE;
   CmsRet ret;

   if (CMSRET_SUCCESS != (ret = cmsObj_get(MDMOID_MANAGEMENT_SERVER, &iidStack,
                                           0, (void **) &mgmtObj)))
   {
      cmsLog_error("Could not get obj, ret=%d", ret);
      return;
   }

   if (cmsUtl_strlen(acsURL) > 0 && cmsUtl_strcmp(mgmtObj->URL, acsURL))
   {
      CMSMEM_REPLACE_STRING(mgmtObj->URL, acsURL);
      doSet = TRUE;
   }

   if (minWaitInterval != 0)
   {
      mgmtObj->CWMPRetryMinimumWaitInterval = minWaitInterval;
      doSet = TRUE;
   }

   if (intervalMultiplier != 0)
   {
      mgmtObj->CWMPRetryIntervalMultiplier = intervalMultiplier;
      doSet = TRUE;
   }

   if (doSet)
   {
      cmsLog_debug("Setting new value(s) in ManagementServer Object");
      if (CMSRET_SUCCESS != (ret = cmsObj_set(mgmtObj, &iidStack)))
      {
         cmsLog_error("Could not set mgmtObj, ret=%d", ret);
      }
   }
   else
   {
      cmsLog_debug("no change in ManagementServerObject, do not set");
   }

   cmsObj_free((void **) &mgmtObj);

   /* now do the same for DeviceInfo.ProvisioningCode */
   if (cmsUtl_strlen(provisioningCode) > 0)
   {
      IGDDeviceInfoObject *deviceInfoObj=NULL;

      // Technically do not need to init iidStack since both the
      // previous object (MDMOID_MANAGEMENT_SERVER) and this object
      // (MDMOID_IGD_DEVICE_INFO) are Type 0 objects, so iidStack is always
      // empty.  But do it anyways just to show good form.
      INIT_INSTANCE_ID_STACK(&iidStack);
      if (CMSRET_SUCCESS != (ret = cmsObj_get(MDMOID_IGD_DEVICE_INFO,
                                   &iidStack, 0, (void **) &deviceInfoObj)))
      {
         cmsLog_error("Could not get obj, ret=%d", ret);
         return;
      }

      CMSMEM_REPLACE_STRING(deviceInfoObj->provisioningCode, provisioningCode);

      cmsLog_debug("Setting provisioning code in deviceInfo Object");
      if (CMSRET_SUCCESS != (ret = cmsObj_set(deviceInfoObj, &iidStack)))
      {
         cmsLog_error("Could not set deviceInfoObj, ret=%d", ret);
      }

      cmsObj_free((void **) &deviceInfoObj);
   }

   return;
}
#endif /* SUPPORT_TR69C */
