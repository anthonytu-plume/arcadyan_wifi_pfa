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

#include "cms_util.h"
#include "cms_core.h"
#include "ssk.h"
#include "rut_wan.h"
#include "rut_voice.h"
#include "dal_voice.h"
#include "cms_qdm.h"

#ifdef BRCM_VOICE_SUPPORT


   /*
    * The voice start algorithm will depend on
    * a configuration variable, which can be in one of 3 states:
    * 1. start voice on any WAN conn up, this is the 3.x behavior.
    * 2. start voice on specific WAN conn up, this will probably be used
    *    if the modem is configured with multiple PVC's.
    * 3. start voice on br0 up, this is used for debug on LAN side.
    */

extern UBOOL8 isVoiceOnLanSide;
extern UBOOL8 isVoiceOnAnyWan;
extern char * voiceWanIfName;

/* This variable controls whether Voice is ready for start  *
 * after a proper bound Ip address set  . For OMCI and      *
 * OAM cases this variable is set to false, since we have   *
 * to wait for the provisioning cycles to complete before   *
 * starting Voice. Thus for OMCI and OAM, Voice starts when *
 * the upload complete message is received. For TR69 based  *
 * provisioning, this parameter is true since there is no   *
 * such restriction on voice start                          */
static UBOOL8 isVoiceReadyForAutoStart=TRUE;

#if DMP_X_BROADCOM_COM_EPON_1
/* Initially we dont want to start voice is EPON has not finished booting */
static UBOOL8 isEponMacInitialized=FALSE;
static char pendingBoundIpAddr[CMS_IPADDR_LENGTH] = {'\0'};
#endif /* DMP_X_BROADCOM_COM_EPON_1 */

#ifdef DMP_BASELINE_1
static UBOOL8 isEthObjectOnBr0(const InstanceIdStack *iidStack, char *br0ipAddr);
#if DMP_EPON_VOICE_OAM
UBOOL8 isEponObjectOnBr0(const InstanceIdStack *iidStack, char *br0ipAddr);
#endif /* DMP_EPON_VOICE_OAM */
#endif /* DMP_BASELINE_1 */


static void initVoiceOnWanIntfWrapper(const char *ifName, const char *ipAddr);

#if ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM || DMP_X_BROADCOM_COM_EPON_1 )
static UBOOL8 isOpticalWanTypeGPON(void);
static UBOOL8 isOpticalWanTypeEPON(void);
#endif /* ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM ) */

/** initializeVoice()
 * This functions does the following:
 * -Figure out which interface voice is bound to
 * -Set the isVoiceOnLanSide isVoiceOnAnyWan flags
 * -Call init function if voice is on LAN
 *
 * TODO: This function may not be needed in the future.  Voice only needs
 *       generic WAN/LAN up/down events.
 */
void initializeVoice(void)
{
   VoiceObject *voiceObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   cmsLog_debug("voice being initialized");

   /* Initialize callback pointers used by interface stack */
   memset(&sskVoiceCallbacks, 0, sizeof(sskVoiceCallbacks));
   sskVoiceCallbacks.initVoiceOnWanIntf = initVoiceOnWanIntfWrapper;
#ifdef DMP_DEVICE2_BASELINE_1
   sskVoiceCallbacks.initVoiceOnIntfUp = initVoiceOnIntfUpLocked_dev2;
#endif

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      return;
   }

   if ((ret = cmsObj_getNext(MDMOID_VOICE, &iidStack, (void **) &voiceObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get voice object, ret=%d", ret);
      cmsLck_releaseLock();
      return;
   }

   if (cmsUtl_strcmp(voiceObj->X_BROADCOM_COM_BoundIfName, MDMVS_LAN) == 0)
   {
      /*
       * this function may be called at runtime when the BoundIfName param
       * changes, so reset all my internal variables.
       */
      isVoiceOnLanSide = TRUE;
      isVoiceOnAnyWan = FALSE;
      CMSMEM_FREE_BUF_AND_NULL_PTR(voiceWanIfName);

      /*
       * LAN side may already have link up, so ssk will not get a link status change event.
       * So check if LAN side link is already up and start voice.
       */
      initVoiceBoundIpIfLanSideUpLocked();
   }
   else if (cmsUtl_strcmp(voiceObj->X_BROADCOM_COM_BoundIfName, MDMVS_ANY_WAN) == 0)
   {
      /*
       * this function may be called at runtime when the BoundIfName param
       * changes, so reset all my internal variables.
       */
      isVoiceOnLanSide = FALSE;
      isVoiceOnAnyWan = TRUE;
      CMSMEM_FREE_BUF_AND_NULL_PTR(voiceWanIfName);

      /*
       * Initialize voice with the bound IP address of the correct WAN connection
       */
      initVoiceBoundIpIfWanSideUpLocked(voiceObj->X_BROADCOM_COM_BoundIfName);
   }
   else
   {
      /*
       * this function may be called at runtime when the BoundIfName param
       * changes, so reset all my internal variables.
       */
      isVoiceOnLanSide = FALSE;
      isVoiceOnAnyWan = FALSE;
      REPLACE_STRING_IF_NOT_EQUAL(voiceWanIfName, voiceObj->X_BROADCOM_COM_BoundIfName);

      /*
       * Initialize voice with the bound IP address of the correct WAN connection
       */
      initVoiceBoundIpIfWanSideUpLocked(voiceObj->X_BROADCOM_COM_BoundIfName);
   }

   /* Determine whether to auto start voice or not */
#if ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM || DMP_X_BROADCOM_COM_EPON_1)
   if(   (( isOpticalWanTypeGPON() ) 
            && (cmsUtl_strcmp(voiceObj->X_BROADCOM_COM_ManagementProtocol, MDMVS_OMCI) == 0))
      || (( isOpticalWanTypeEPON() ) 
            && (cmsUtl_strcmp(voiceObj->X_BROADCOM_COM_ManagementProtocol, MDMVS_OAM)  == 0)) )
   {
      /*
       * Do not autostart voice when being managed by OMCI or OAM
       * Instead wait for provisioning cycle to be complete i.e 
       * wait for upload complete message to trigger voice start   
       */
      isVoiceReadyForAutoStart = FALSE;    
   }
   else
#endif /* ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM ) */
   {
      if(cmsUtl_strcmp(voiceObj->X_BROADCOM_COM_ManagementProtocol, MDMVS_TR69)  == 0)
      {
         /* Voice managed by TR69, autostart voice */
         isVoiceReadyForAutoStart = TRUE;       
      }
      else
      {
         cmsLog_error("Invalid management protocol %s for current WAN type", voiceObj->X_BROADCOM_COM_ManagementProtocol );   
      }
   }
   
   cmsObj_free((void **) &voiceObj);

   cmsLck_releaseLock();

   cmsLog_debug("isVoiceOnLanSide=%d isVoiceOnAnyWan=%d voiceWanIfName=%s",
                isVoiceOnLanSide, isVoiceOnAnyWan, voiceWanIfName);
               
   return;
}

#if DMP_X_BROADCOM_COM_EPON_1
void processEponMacBootInd()
{  
   cmsLog_notice("EPON MAC has Initialized");         
       
   /* If we have received the EPON_MAC_BOOT_COMPLETE message, this means the EPON MAC has finished booting */
   isEponMacInitialized = TRUE;
   
   /* Check if we already have a pending bound ipaddress */
   if( strlen(pendingBoundIpAddr) )
   {
      if (cmsLck_acquireLock() == CMSRET_SUCCESS)
      {
         setVoiceBoundIp( pendingBoundIpAddr );
         
         /* Clear the pending address */
         pendingBoundIpAddr[0] = '\0';
      }         
      // Release Lock
      cmsLck_releaseLock();
   }
   else
   {
      cmsLog_notice("No pending boundIpAddr");         
   }
}
#endif /* DMP_X_BROADCOM_COM_EPON_1    */




#ifdef DMP_BASELINE_1

/** initVoiceOnLanSideLocked()
 * This function is called when isVoiceOnLanSide is TRUE 
 * and when LAN link goes UP. it does the following:
 * -Check if lan object is on br0
 * -Get ip address of LAN and store as boundIP for Voice
 */
void initVoiceOnLanSideLocked(const char *ifName)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   LanEthIntfObject *ethObj=NULL;
#if DMP_EPON_VOICE_OAM  
   LanEponIntfObject *eponObj=NULL;
#endif /* DMP_EPON_VOICE_OAM */   
   char br0ipAddr[CMS_IPADDR_LENGTH] = {0};

   UBOOL8 found = FALSE;
   CmsRet ret;

   cmsLog_debug("entered, ifName=%s", ifName);

   while (!found &&
         (ret = cmsObj_getNext(MDMOID_LAN_ETH_INTF, &iidStack,
                               (void **) &ethObj)) == CMSRET_SUCCESS)
   {
      found = (cmsUtl_strcmp(ethObj->X_BROADCOM_COM_IfName, ifName) == 0);
      cmsObj_free((void **) &ethObj);
   }

   if (!found)
   {
      cmsLog_error("invalid ifName %s", ifName);
      return;
   }

   if (isEthObjectOnBr0(&iidStack, br0ipAddr))
   {
      setVoiceBoundIp(br0ipAddr);
      return;
   }
   
#if DMP_EPON_VOICE_OAM 
   INIT_INSTANCE_ID_STACK(&iidStack); 
   found = FALSE;
   
   while (!found &&
         (ret = cmsObj_getNext(MDMOID_LAN_EPON_INTF, &iidStack,
                               (void **) &eponObj)) == CMSRET_SUCCESS)
   {
      found = (cmsUtl_strcmp(eponObj->ifName, ifName) == 0);
      cmsObj_free((void **) &eponObj);
   }

   if (!found)
   {
      cmsLog_error("invalid ifName %s", ifName);
      return;
   }

   if (isEponObjectOnBr0(&iidStack, br0ipAddr))
   {
      setVoiceBoundIp(br0ipAddr);
   }
#endif /* DMP_EPON_VOICE_OAM */ 

   return;
}

/** initVoiceBoundIpIfLanSideUpLocked()
 * This function is called when isVoiceOnLanSide is TRUE and it does the following:
 * -Figure out whether link is up
 * -Check if linkup lan object is on br0
 * -Get ip address of LAN and store as boundIP for Voice
 */
void initVoiceBoundIpIfLanSideUpLocked_igd(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   LanEthIntfObject *ethObj=NULL;
#if DMP_EPON_VOICE_OAM  
   LanEponIntfObject *eponObj=NULL;
#endif /* DMP_EPON_VOICE_OAM */   
   UBOOL8 found = FALSE;
   char br0ipAddr[CMS_IPADDR_LENGTH] = {0};
   CmsRet ret;

   cmsLog_debug("initVoiceBoundIpIfLanSideUpLocked_igd");
   
   /* iterate through all eth objects */
   while ( !found &&
           ( ret = cmsObj_getNext(MDMOID_LAN_ETH_INTF, &iidStack, (void **) &ethObj) == CMSRET_SUCCESS ) )
   {
      if (cmsUtl_strcmp(ethObj->status, MDMVS_UP) == 0)  /* link is up */
      {
         if (isEthObjectOnBr0(&iidStack, br0ipAddr))  /* eth is on br0 */
         {
            if ( setVoiceBoundIp(br0ipAddr) == CMSRET_SUCCESS )
            {
               cmsLog_debug("LAN found %s (ip=%s) is up, start voice", ethObj->X_BROADCOM_COM_IfName, br0ipAddr);
               found = TRUE;
            }
            else
            {
               cmsLog_error("Error during setVoiceBoundIp");
            }
         }
      }

      cmsObj_free((void **) &ethObj);
   }

#if DMP_EPON_VOICE_OAM 
   if ( found == TRUE )
   {
      return;
   }

   INIT_INSTANCE_ID_STACK(&iidStack); 

   /* iterate through all epon objects */
   while ( !found &&
           ( ret = cmsObj_getNext(MDMOID_LAN_EPON_INTF, &iidStack, (void **) &eponObj) == CMSRET_SUCCESS ) )
   {
      if (cmsUtl_strcmp(eponObj->status, MDMVS_UP) == 0)  /* link is up */
      {
         if (isEponObjectOnBr0(&iidStack, br0ipAddr))  /* epon is on br0 */
         {
            if ( setVoiceBoundIp(br0ipAddr) == CMSRET_SUCCESS )
            {
               cmsLog_debug("EPON found %s (ip=%s) is up, start voice", eponObj->ifName, br0ipAddr);
               found = TRUE;
            }
            else
            {
               cmsLog_error("Error during setVoiceBoundIp");
            }
         }
      }

      cmsObj_free((void **) &eponObj);
   }
#endif /* DMP_EPON_VOICE_OAM */
   return;
}

/** initVoiceBoundIpIfWanSideUpLocked()
 * This function is called when isVoiceOnWanSide is TRUE and it does the following:
 * -Figure out whether link is up
 * -Get ip address of WAN and store as boundIP for Voice
 */
void initVoiceBoundIpIfWanSideUpLocked_igd(const char *ifName)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   WanIpConnObject  *ipConn = NULL;
   WanPppConnObject *pppConn = NULL;
   UBOOL8 found = FALSE;
   char ipAddr[CMS_IPADDR_LENGTH] = {0};
   CmsRet ret;
#if defined(SUPPORT_IPV6) && VOICE_IPV6_SUPPORT
   int isIpv6 = 0;
#endif   

   cmsLog_debug("initVoiceBoundIpIfWanSideUpLocked");

#if defined(SUPPORT_IPV6) && VOICE_IPV6_SUPPORT
   char ipAddrFamily[BUFLEN_16];
   unsigned int length = 16;

   ret = dalVoice_GetIpFamily( NULL, ipAddrFamily, length );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get the IP address family for voice, ret=%d", ret);
      return;
   }
   
   isIpv6 = !(cmsUtl_strcmp( ipAddrFamily, MDMVS_IPV6 ));
#endif 

   /* Iterate through all IP connection objects */


#if defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1) && VOICE_IPV6_SUPPORT
   /* If dev2 ipv6 defined, it's in the hybrid IPV6 mode 
   * and need to use qdm functions to get WAN IP interface if it is up.
   * NOTE: This covers both IPoE and PPPoE.
   */
   /* XXX TODO: ifName could also be MDMVS_ANY_WAN, need to deal with that */
   if (isIpv6 && qdmIpIntf_isWanInterfaceUpLocked_dev2(ifName, FALSE))
   {
      ret = qdmIpIntf_getIpv6AddressByNameLocked_dev2(ifName, ipAddr);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("could not find ipv6 address");
         return;
      }
      else
      {
         cmsLog_debug("Found IPv6 object, IP address %s\n", ipAddr);
         found = TRUE;
      }
   }

#endif /* defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1) && VOICE_IPV6_SUPPORT */

   /* broadcom old ipv6 implementation */   
   while ( (ret = cmsObj_getNext(MDMOID_WAN_IP_CONN, &iidStack, (void**)&ipConn )) == CMSRET_SUCCESS )
   {
      if(ipConn->X_BROADCOM_COM_IfName != NULL && !(cmsUtl_strcmp(ipConn->connectionType, MDMVS_IP_ROUTED)) &&
         (!cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IfName, ifName) || !cmsUtl_strcmp(ifName, MDMVS_ANY_WAN)))
      {
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
         if ( isIpv6 )
         {
            if ( !cmsUtl_strcmp(ipConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) )
            {
               if ( ipConn->X_BROADCOM_COM_ExternalIPv6Address )
               {
                  strncpy(ipAddr, ipConn->X_BROADCOM_COM_ExternalIPv6Address, CMS_IPADDR_LENGTH);
                  cmsObj_free((void**)&ipConn);
                  found = TRUE;
                  break;
               }
            }         
         }
         else
#endif
         {
            if ( !cmsUtl_strcmp(ipConn->connectionStatus, MDMVS_CONNECTED) )
            {
               strncpy(ipAddr, ipConn->externalIPAddress, CMS_IPADDR_LENGTH);
               cmsObj_free((void**)&ipConn);
               found = TRUE;
               break; 
            } 
         } 
      } 

      cmsObj_free((void**)&ipConn);
   }

   if ( found == FALSE )
   {
      /* Iterate through all PPP connection objects */
      INIT_INSTANCE_ID_STACK(&iidStack); 
      while ( (ret = cmsObj_getNext(MDMOID_WAN_PPP_CONN, &iidStack, (void**)&pppConn )) == CMSRET_SUCCESS )
      {
         if(pppConn->X_BROADCOM_COM_IfName != NULL && !(cmsUtl_strcmp(pppConn->connectionType, MDMVS_IP_ROUTED)) &&
            (!cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IfName, ifName) || !cmsUtl_strcmp(ifName, MDMVS_ANY_WAN)))
         {  
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
            if ( isIpv6 )
            {
               if ( !cmsUtl_strcmp(pppConn->X_BROADCOM_COM_IPv6ConnStatus, MDMVS_CONNECTED) )
               {  
                  if ( pppConn->X_BROADCOM_COM_ExternalIPv6Address )
                  {
                     strncpy(ipAddr, pppConn->X_BROADCOM_COM_ExternalIPv6Address, CMS_IPADDR_LENGTH);
                     cmsObj_free((void**)&ipConn);
                     found = TRUE;
                     break;
                  }
               }         
            }
            else
#endif
            {
               if ( !cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_CONNECTED) )
               {
                  strncpy(ipAddr, pppConn->externalIPAddress, CMS_IPADDR_LENGTH);
                  cmsObj_free((void**)&pppConn);
                  found = TRUE;
                  break;
               }
            } 
         }

         cmsObj_free((void**)&pppConn);
      }
   }

#ifdef DMP_X_ITU_ORG_GPON_1
   /* 
    * MDMOID_BC_IP_HOST_CONFIG_DATA and MDMOID_IP_HOST_CONFIG_DATA
    * can be modified by OMCI (static IP)
    * and SSK (DHCP) in processDhcpcStateChanged_igd() 
    * OMCI does not really care about the current IP address, DNS, etc.
      Also, the similar logic for IPv6 seems missing.
    */
   if ( found == FALSE )
   {
      UBOOL8 foundBcmIpHost = FALSE;
      BcmOmciRtdIpHostConfigDataExtObject *bcmIpHost = NULL;
      BcmOmciRtdIpHostConfigDataObject *ipHost = NULL;
      InstanceIdStack iidBcmIpHost = EMPTY_INSTANCE_ID_STACK;
      struct in_addr inAddr;

      /* Iterate through all BCM Ip Host objects */
      while ( foundBcmIpHost == FALSE &&
              (ret = cmsObj_getNext(MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA_EXT, &iidBcmIpHost, (void**)&bcmIpHost )) == CMSRET_SUCCESS )
      {
         if (bcmIpHost->interfaceName != NULL &&
             cmsUtl_strcmp(bcmIpHost->interfaceName, ifName) == 0)
         {  
            /* Iterate through all Ip Host objects */
            INIT_INSTANCE_ID_STACK(&iidStack); 
            while ( found == FALSE &&
                    (ret = cmsObj_getNext(MDMOID_BCM_OMCI_RTD_IP_HOST_CONFIG_DATA, &iidStack, (void**)&ipHost )) == CMSRET_SUCCESS )
            {  
               if ( ipHost->managedEntityId == bcmIpHost->managedEntityId &&
                   ipHost->currentAddress != 0 )
               {  
                  inAddr.s_addr = htonl(ipHost->currentAddress);
                  cmsUtl_strcpy(ipAddr, inet_ntoa(inAddr));
                  found = TRUE;
               }
               cmsObj_free((void**)&ipHost);
            }
            foundBcmIpHost = TRUE;
         }
         cmsObj_free((void**)&bcmIpHost);
      }
   }
#endif    // DMP_X_ITU_ORG_GPON_1

   if( found == TRUE )
   {
      /* Set IP address for VOICE */
      setVoiceBoundIp(ipAddr);
      return;    
   }
   else
   {
      cmsLog_error("Failed to get WAN Connection object");
      return;
   }
}


UBOOL8 isEthObjectOnBr0(const InstanceIdStack *iidStack, char *br0ipAddr)
{
   InstanceIdStack ancestorIidStack = *iidStack;
   InstanceIdStack brIidStack = EMPTY_INSTANCE_ID_STACK;
   LanHostCfgObject *lanHostCfgObj=NULL;
   LanIpIntfObject *lanIpIntfObj=NULL;
   UBOOL8 isOnBr0=FALSE;
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
   IPv6LanIntfAddrObject *ulaAddrObj = NULL;
   InstanceIdStack iidStack2 = EMPTY_INSTANCE_ID_STACK;
#endif

   CmsRet ret;
  
#if defined(SUPPORT_IPV6) && VOICE_IPV6_SUPPORT
   unsigned int length = 16;
   char ipAddrFamily[BUFLEN_16];
  
   /* No need to acquire lock here because we are in the voice init function 
    * and the lock is already acquired */
   ret = dalVoice_GetIpFamily( NULL, ipAddrFamily, length );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get the IP address family for voice, ret=%d", ret);
      return FALSE;
   }
#endif 

   /*
    * Now get the ancestor LanHostConfigManagement object, and then
    * get the first child IPInterface object to get the IP address of the
    * lan subnet.
    */
   ret = cmsObj_getAncestor(MDMOID_LAN_HOST_CFG, MDMOID_LAN_ETH_INTF, &ancestorIidStack, (void **) &lanHostCfgObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not find ancestor lanHostCfg object, ret=%d", ret);
      return FALSE;
   }

   cmsObj_free((void **) &lanHostCfgObj);

   ret = cmsObj_getNextInSubTree(MDMOID_LAN_IP_INTF, &ancestorIidStack, &brIidStack, (void **) &lanIpIntfObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not find ip interface");
      return FALSE;
   }

   /* voice will only work on LAN side br0 */
   if (cmsUtl_strcmp(lanIpIntfObj->X_BROADCOM_COM_IfName, "br0") == 0)
   {
      isOnBr0 = TRUE;
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
      if (cmsUtl_strcmp(ipAddrFamily, MDMVS_IPV6) == 0)
      {
         ret = cmsObj_getNext(MDMOID_I_PV6_LAN_INTF_ADDR, &iidStack2, (void **)&ulaAddrObj);
         if ((ret != CMSRET_SUCCESS)
          || (ulaAddrObj->uniqueLocalAddress == NULL) 
          || (cmsUtl_strcmp(ulaAddrObj->uniqueLocalAddress, "") == 0) ) 
         {
            cmsLog_error("could not find ipv6 address object");
            cmsObj_free((void **) &lanIpIntfObj);
            return FALSE;
         }
         else
         {
            cmsLog_debug("Found IPv6 object, IP address %s\n", ulaAddrObj->uniqueLocalAddress);
         }
         sprintf(br0ipAddr, "%s", ulaAddrObj->uniqueLocalAddress);
         cmsObj_free((void **) &ulaAddrObj);
      }
      else
#elif defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1) && VOICE_IPV6_SUPPORT
      /* If dev2 ipv6 defined, it's in the hybrid IPV6 mode 
      * and need to use qdm functions to get LAN IP interface
      */
      if (cmsUtl_strcmp(ipAddrFamily, MDMVS_IPV6) == 0)
      {
         ret = qdmIpIntf_getIpv6AddressByNameLocked_dev2(lanIpIntfObj->X_BROADCOM_COM_IfName, br0ipAddr);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("could not find ipv6 address object");
            cmsObj_free((void **) &lanIpIntfObj);
            return FALSE;
         }
         else
         {
            cmsLog_debug("Found IPv6 object, IP address %s\n", br0ipAddr);
         }
      }
      else
#endif /* VOICE_IPV6_SUPPORT */
      {
         /* default to IPv4 */
         sprintf(br0ipAddr, "%s", lanIpIntfObj->IPInterfaceIPAddress);
      }
   }

   cmsObj_free((void **) &lanIpIntfObj);

   return isOnBr0;
}

#if DMP_EPON_VOICE_OAM 
UBOOL8 isEponObjectOnBr0(const InstanceIdStack *iidStack, char *br0ipAddr)
{
   InstanceIdStack ancestorIidStack = *iidStack;
   InstanceIdStack brIidStack = EMPTY_INSTANCE_ID_STACK;
   LanHostCfgObject *lanHostCfgObj=NULL;
   LanIpIntfObject *lanIpIntfObj=NULL;
   UBOOL8 isOnBr0=FALSE;
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
   IPv6LanIntfAddrObject *ulaAddrObj = NULL;
   InstanceIdStack iidStack2 = EMPTY_INSTANCE_ID_STACK;
   char ipAddrFamily[BUFLEN_16];
   unsigned int length = 16;
#endif
   CmsRet ret;

#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
   /* No need to acquire lock here because we are in the voice init function 
    * and the lock is already acquired */
   ret = dalVoice_GetIpFamily( NULL, ipAddrFamily, length );
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get the IP address family for voice, ret=%d", ret);
      return FALSE;
   }
#endif 

   /*
    * Now get the ancestor LanHostConfigManagement object, and then
    * get the first child IPInterface object to get the IP address of the
    * lan subnet.
    */
   ret = cmsObj_getAncestor(MDMOID_LAN_HOST_CFG, MDMOID_LAN_EPON_INTF, &ancestorIidStack, (void **) &lanHostCfgObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not find ancestor lanHostCfg object, ret=%d", ret);
      return FALSE;
   }

   cmsObj_free((void **) &lanHostCfgObj);

   ret = cmsObj_getNextInSubTree(MDMOID_LAN_IP_INTF, &ancestorIidStack, &brIidStack, (void **) &lanIpIntfObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not find ip interface");
      return FALSE;
   }

   /* voice will only work on LAN side br0 */
   if (cmsUtl_strcmp(lanIpIntfObj->X_BROADCOM_COM_IfName, "br0") == 0)
   {
      isOnBr0 = TRUE;
#if defined(DMP_X_BROADCOM_COM_IPV6_1) && VOICE_IPV6_SUPPORT
      if (cmsUtl_strcmp(ipAddrFamily, MDMVS_IPV6) == 0)
      {
         ret = cmsObj_getNext(MDMOID_I_PV6_LAN_INTF_ADDR, &iidStack2, (void **)&ulaAddrObj);
         if ((ret != CMSRET_SUCCESS)
          || (ulaAddrObj->uniqueLocalAddress == NULL) 
          || (cmsUtl_strcmp(ulaAddrObj->uniqueLocalAddress, "") == 0) ) 
         {
            cmsLog_error("could not find ipv6 address object");
            cmsObj_free((void **) &lanIpIntfObj);
            return FALSE;
         }
         else
         {
            cmsLog_debug("Found IPv6 object, IP address %s\n", ulaAddrObj->uniqueLocalAddress);
         }
         sprintf(br0ipAddr, "%s", ulaAddrObj->uniqueLocalAddress);
         cmsObj_free((void **) &ulaAddrObj);
      }
      else
#elif defined(DMP_X_BROADCOM_COM_DEV2_IPV6_1) && VOICE_IPV6_SUPPORT
   /* If dev2 ipv6 defined, it's in the hybrid IPV6 mode 
   * and need to use qdm functions to get LAN IP interface
   */
      if (cmsUtl_strcmp(ipAddrFamily, MDMVS_IPV6) == 0)
      {
         ret = qdmIpIntf_getIpv6AddressByNameLocked_dev2(lanIpIntfObj->X_BROADCOM_COM_IfName, br0ipAddr);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("could not find ipv6 address object");
            cmsObj_free((void **) &lanIpIntfObj);
            return FALSE;
         }
         else
         {
            cmsLog_debug("Found IPv6 object, IP address %s\n", br0ipAddr);
         }
      }
      else
#endif /* VOICE_IPV6_SUPPORT */
      {
         /* default to IPv4 */
         sprintf(br0ipAddr, "%s", lanIpIntfObj->IPInterfaceIPAddress);
      }
   }

   cmsObj_free((void **) &lanIpIntfObj);

   return isOnBr0;
}
#endif /* DMP_EPON_VOICE_OAM */

#endif  /* DMP_BASELINE_1 */


/* A little wrapper to make the function callback pointers and the data model
 * ifdefs work properly.
 */
void initVoiceOnWanIntfWrapper(const char *ifName, const char *ipAddr)
{
   initVoiceOnWanIntfLocked(ifName, ipAddr);
}

/** initVoiceOnWanIntfLocked()
 * This function is called when isVoiceOnLanSide is FALSE 
 * and a WAN link goes up/state changes. It does the following:
 * -Set ip address of WAN as boundIP for Voice
 */
void initVoiceOnWanIntfLocked(const char *ifName, const char *ipAddr)
{
   if (ipAddr == NULL || !cmsUtl_strcmp(ipAddr, "0.0.0.0"))
   {
      /*
       * This function might get called for a bridge PVC coming up.
       * Can't start voice on a bridge PVC.
       */
      cmsLog_debug("ignore WAN conn up for bridge PVC");
      return;
   }

   if (isVoiceOnAnyWan)
   {
      cmsLog_debug("start voice on wan intf %s due to any WAN up", ifName);
      setVoiceBoundIp(ipAddr);
   }
   else if (cmsUtl_strcmp(voiceWanIfName, ifName) == 0)
   {
      cmsLog_debug("start voice on wan intf %s due to exact match on BoundIfName", ifName);
      setVoiceBoundIp(ipAddr);
   }
   else
   {
      cmsLog_debug("Do not start voice due to mismatch wan ifname %s, BoundIfName=%s", ifName, voiceWanIfName);
   }

   return;
}

CmsRet setVoiceBoundIp( const char * ipAddr )
{
   CmsRet ret = CMSRET_SUCCESS;

   /* BDK has its own way of supporting LAN events */
#ifndef BRCM_BDK_BUILD
   CmsMsgHeader msg = EMPTY_MSG_HEADER;

   cmsLog_debug("Entered: ipAddr=%s", ipAddr);

   /* TODO: Assume this is for LAN only for now.  This is only a hack and should be removed when
    * the events are properly supported. */
   if (!strncmp(ipAddr, "0.0.0.0", 32))
   {
      msg.type = CMS_MSG_LAN_CONNECTION_DOWN;
   }
   else
   {
      msg.type = CMS_MSG_LAN_CONNECTION_UP;
   }

   msg.src = EID_SSK;
   msg.dst = EID_VOICE;
   msg.flags_event = 1;

   if ((ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
       cmsLog_error("could not send STOP msg to voice, ret=%d", ret);
   }
#endif /* BRCM_BDK_BUILD */

   return ret;   
}

#if ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM || DMP_X_BROADCOM_COM_EPON_1 )
static UBOOL8 isOpticalWanTypeGPON(void)
{
   char opticalWanType[CMS_IFNAME_LENGTH];
   if( rutWan_getOpticalWanType( &opticalWanType[0] ) == CMSRET_SUCCESS )
   {
      if( cmsUtl_strcmp(opticalWanType, MDMVS_GPON) == 0 )
      {
         return TRUE;
      }
   }
   return FALSE;
}


static UBOOL8 isOpticalWanTypeEPON(void)
{
   char opticalWanType[CMS_IFNAME_LENGTH];
   if( rutWan_getOpticalWanType( &opticalWanType[0] ) == CMSRET_SUCCESS )
   {
      if( cmsUtl_strcmp(opticalWanType, MDMVS_EPON) == 0 )
      {
         return TRUE;
      }
   }
   return FALSE;
}
#endif /* ( DMP_X_ITU_ORG_GPON_1 || DMP_EPON_VOICE_OAM ) */


#endif /* BRCM_VOICE_SUPPORT */
