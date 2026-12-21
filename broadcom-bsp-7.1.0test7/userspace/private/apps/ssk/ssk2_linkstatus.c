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

#ifdef DMP_DEVICE2_BASELINE_1

#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "qdm_intf.h"
#include "ssk.h"

#include "oal.h"


#ifdef DMP_DEVICE2_BRIDGE_1
static void getVendorIdBridgeIfNameLocked_dev2(const char *vendor_id, char *bridgeIfName);
static void moveIfNameToBridgeLocked_dev2(const char *ifName, const char *srcBridgeIfName, const char *destBridgeIfName);

extern void rutBridge_deleteIntfNameFromBridge_dev2(const char *intfName);
extern CmsRet rutBridge_addIntfNameToBridge_dev2(const char *intfName, const char *brIntfName);

extern CmsRet rutBridge_movePortToBridge_dev2(const char *brPortName,
                                       const char *llayerFullPath,
                                       const char *brIntfName,
                                       UINT32 tpid,
                                       SINT32 vid,
                                       SINT32 defaultUserPriority,
                                       MdmPathDescriptor *brPortPathDesc);
#endif


/*!\file ssk2_linkstatus.c
 *
 * This file attempts to generalize LAN and WAN link status detection
 * functions in TR181.
 */

#ifdef DMP_DEVICE2_ETHERNETINTERFACE_1
void checkEthLinkStatusLocked_dev2(const char *intfName);
#endif

#ifdef DMP_DEVICE2_ETHLAG_1
static void checkEthLagLinkStatusLocked_dev2(const char *intfName);
#endif

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
static void checkEponLinkStatusLocked_dev2(const char *intfName);
#endif

#ifdef DMP_DEVICE2_USBINTERFACE_1
static void checkUsbLinkStatusLocked_dev2(void);
#endif

static void updateBridgeMgmtPortLocked_dev2(void);



void updateLinkStatus_dev2(const char *intfName)
{
   UBOOL8 gotLock=FALSE;
   CmsRet ret;

   cmsLog_debug("Entered: intfName=%s", intfName);

   // just returns if it's wifi interface because wifi link status changed would only be handled by wlssk
   if (intfName && (!strncmp(intfName, WLAN_IFC_STR, strlen(WLAN_IFC_STR))))
   {
      return;
   }

   /*
    * Very bad if we lose a link status change event.  Keep looping until
    * we get the lock.
    */
   while (!gotLock)
   {
      ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get lock, ret=%d, sleep 1 and try again...", ret);
         sleep(1);
      }
      else
      {
         gotLock = TRUE;
      }
   }
   // Link status changes can take longer to process.
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

   if ((intfName == NULL) ||
       (!strncmp(intfName, ETH_IFC_STR, strlen(ETH_IFC_STR))))
   {
#ifdef DMP_DEVICE2_ETHERNETINTERFACE_1
      checkEthLinkStatusLocked_dev2(intfName);
#endif
      /*
       * We were given a specific eth lag intf name, so after checking its link
       * status, we can return.
       */
      if (intfName)
      {
         cmsLck_releaseAllZoneLocks();
         return;
      }
   }

   if ((intfName == NULL) ||
       (!strncmp(intfName, ETHLAG_IFC_STR, strlen(ETHLAG_IFC_STR))))
   {

#ifdef DMP_DEVICE2_ETHLAG_1
       checkEthLagLinkStatusLocked_dev2(intfName);
#endif
      /*
       * We were given a specific eth lag intf name, so after checking its link
       * status, we can return.
       */
      if (intfName)
      {
         cmsLck_releaseAllZoneLocks();
         return;
      }
   }

   if ((intfName == NULL) ||
       (!strncmp(intfName, EPON_IFC_STR, strlen(EPON_IFC_STR))))
   {
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
      checkEponLinkStatusLocked_dev2(intfName);
#endif
      /*
       * We were given a specific epon intf name, so after checking its link
       * status, we can return.
       */
      if (intfName)
      {
         cmsLck_releaseAllZoneLocks();
         return;
      }
   }

   /* GPON reports link status by CMS msg, so don't need to handle here */

   /*
    * We never get specific intfName for DSL and USB, so if we get here,
    * always check.
    */
#ifdef DMP_DEVICE2_USBINTERFACE_1
   checkUsbLinkStatusLocked_dev2();
#endif


#ifdef DMP_DEVICE2_DSL_1
   if (!isRdpaGBEAEsysLockedIn)
   {
      checkDslLinkStatusLocked_dev2(msgHandle);
   }
#endif

   {
      static UBOOL8 firstLinkUpdate=TRUE;
      if (firstLinkUpdate)
      {
         updateBridgeMgmtPortLocked_dev2();
         firstLinkUpdate = FALSE;
      }
   }

   cmsLck_releaseAllZoneLocks();
   return;
}


/** Find all Bridge Management Ports and propagate UP status from them.
 *  This will cause brx interfaces to be UP and have IP addresses, same as TR98.
 */
void updateBridgeMgmtPortLocked_dev2()
{
   Dev2BridgePortObject *brPortObj=NULL;
   InstanceIdStack brPortIidStack=EMPTY_INSTANCE_ID_STACK;


   while (cmsObj_getNext(MDMOID_DEV2_BRIDGE_PORT,
                         &brPortIidStack,
                         (void **) &brPortObj) == CMSRET_SUCCESS)
   {
      if (brPortObj->managementPort)
      {
         cmsLog_debug("propagate UP status on %s",
                      cmsMdm_dumpIidStack(&brPortIidStack));
         intfStack_propagateStatusByIidLocked(msgHandle,
                                              MDMOID_DEV2_BRIDGE_PORT,
                                              &brPortIidStack, MDMVS_UP);
      }

      cmsObj_free((void **) &brPortObj);
   }
}


#ifdef DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1
#include "rut2_ethcablediag.h"
#endif


#ifdef DMP_DEVICE2_ETHERNETINTERFACE_1
void checkEthLinkStatusLocked_dev2(const char *intfName)
{
   UBOOL8 found = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2EthernetInterfaceObject *ethIntfObj=NULL;
   CmsMsgType msgType;
   UBOOL8 isLinkStatusChanged = FALSE;
   UBOOL8 isRemovable = FALSE;
#ifdef DMP_DEVICE2_BRIDGE_1
   SskLinkStatusRecord *linkStatusRec=NULL;
#endif

   cmsLog_debug("Enter: intfName=%s", intfName);


   /*
    * Now that we are using the standard Linux netlink mechanism, this
    * function gets called a lot, and reading the enet switch
    * registers can be expensive.  So use OGF_NO_VALUE_UPDATE first to find
    * the exact right ethObj without calling the STL handler function which
    * reads from the enet switch.
    */
   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_ETHERNET_INTERFACE, &iidStack,
                OGF_NO_VALUE_UPDATE, (void **) &ethIntfObj) == CMSRET_SUCCESS)
   {
      if (intfName)
      {
         if (cmsUtl_strcmp(ethIntfObj->name, intfName))
         {
            /* not the intf that has changed status, go to next */
            cmsObj_free((void **) &ethIntfObj);
            continue;
         }
         else
         {
            found = TRUE;
         }
      }

      /*
       * Now do a real read all the way down to the STL handler function and
       * the enet switch.
       */
      cmsLog_debug("doing actual read of %s (upstream=%d)",
                    ethIntfObj->name, ethIntfObj->upstream);
      isRemovable = ethIntfObj->X_BROADCOM_COM_Removable;
      cmsObj_free((void **) &ethIntfObj);
      if (cmsObj_get(MDMOID_DEV2_ETHERNET_INTERFACE, &iidStack, 0,
                                   (void **) &ethIntfObj) != CMSRET_SUCCESS)
      {
         cmsLog_error("get of ethObj (%s) failed, removable=%d", intfName, isRemovable);
         continue;
      }

      isLinkStatusChanged = comparePreviousLinkStatus(ethIntfObj->name,
                                                      ethIntfObj->upstream,
                                                      ethIntfObj->status);

      if (isLinkStatusChanged)
      {
         cmsLog_debug("link change detected on %s (upstream=%d) status=%s",
                       ethIntfObj->name, ethIntfObj->upstream,
                       ethIntfObj->status);

         if (ethIntfObj->upstream)
         {
            if (!cmsUtl_strcmp(ethIntfObj->status, MDMVS_UP))
            {
               printf("(ssk) EthernetWan %s link up\n", ethIntfObj->name);
               msgType = CMS_MSG_WAN_LINK_UP;
            }
            else
            {
               printf("(ssk) EthernetWan %s link down\n", ethIntfObj->name);
               msgType = CMS_MSG_WAN_LINK_DOWN;
            }
         }
         else
         {
            if (!cmsUtl_strcmp(ethIntfObj->status, MDMVS_UP))
            {
               /* this is a LAN side eth link up msg */
               msgType = CMS_MSG_ETH_LINK_UP;
            }
            else
            {
               msgType = CMS_MSG_ETH_LINK_DOWN;
            }
         }

#ifdef DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1
         if (ethIntfObj->X_BROADCOM_COM_CableDiagnostics_AutoEnabled == 1)
         {
            cmsLog_debug("[%s] link status changed and autorun enabled, query the cable-diag result\n", ethIntfObj->name);
            rutEthCableDiag_Run(ethIntfObj->name, 0 /* query result */);
         }
#endif
         intfStack_propagateStatusByIidLocked(msgHandle,
                                              MDMOID_DEV2_ETHERNET_INTERFACE,
                                              &iidStack, ethIntfObj->status);

         sendStatusMsgToSmd(msgHandle, msgType, ethIntfObj->name);


#ifdef DMP_DEVICE2_BRIDGE_1
         if (msgType == CMS_MSG_ETH_LINK_DOWN)
         {
            linkStatusRec = getLinkStatusRecord(ethIntfObj->name);
            if (linkStatusRec == NULL)
            {
               cmsLog_error("cannot find linkStatusRec for %s", ethIntfObj->name);
            }
            else
            {
               if (linkStatusRec->tmpMoved == tmpMoveDone)
               {
                  /*
                   * If we moved this ethernet port to another bridge because
                   * of DHCP vendor id, then if the link goes down, move the
                   * ethernet port back to its original bridge.  But we can't
                   * do it inside this cmsObj_getNext while loop because moving
                   * the LanEthernetInterface object while we are iterating through
                   * them will confuse the MDM.  So just record that we need to do it.
                   */
                  linkStatusRec->moveBack = TRUE;
               }
            }
         }
         else if (msgType == CMS_MSG_ETH_LINK_UP)
         {
            linkStatusRec = getLinkStatusRecord(ethIntfObj->name);
            if (linkStatusRec == NULL)
            {
               cmsLog_error("cannot find linkStatusRec for %s", ethIntfObj->name);
            }
            else
            {
               if (linkStatusRec->tmpMoved == tmpMoveDoing)
               {
                  linkStatusRec->tmpMoved = tmpMoveDone;
               }
            }
         }
#endif /* DMP_DEVICE2_BRIDGE_1 */


         if (msgType == CMS_MSG_ETH_LINK_UP)
         {
            updateLanHostEntryActiveStatus_dev2(ethIntfObj->name, TRUE);
         }
         else if (msgType == CMS_MSG_ETH_LINK_DOWN)
         {
            updateLanHostEntryActiveStatus_dev2(ethIntfObj->name, FALSE);
         }
      } /* if (isLinkStatusChanged) */

      cmsObj_free((void **) &ethIntfObj);
   } /* while loop over all ethernet interfaces */


#ifdef DMP_DEVICE2_BRIDGE_1
   linkStatusRec = NULL;
   dlist_for_each_entry(linkStatusRec, &sskLinkStatusRecordHead, dlist)
   {
      if (linkStatusRec->moveBack)
      {
         // only interfaces in br0 could be moved to temp bridge. so always move back to br0
         cmsLog_debug("moving %s from %s back to br0", linkStatusRec->ifName, linkStatusRec->tmpBridgeIfName);
         moveIfNameToBridgeLocked_dev2(linkStatusRec->ifName, linkStatusRec->tmpBridgeIfName, "br0");

         /* clear all state, everything is back to normal */
         linkStatusRec->tmpMoved = tmpMoveNo;
         linkStatusRec->moveBack = FALSE;
         memset(linkStatusRec->tmpBridgeIfName, 0, sizeof(linkStatusRec->tmpBridgeIfName));
      }
   }
#endif /* DMP_DEVICE2_BRIDGE_1 */


   return;
}
#endif  /* DMP_DEVICE2_ETHERNETINTERFACE_1 */


#ifdef DMP_DEVICE2_ETHLAG_1
void checkEthLagLinkStatusLocked_dev2(const char *intfName)
{
   UBOOL8 found = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2EthLAGObject *ethLagObj=NULL;
   CmsMsgType msgType;
   UBOOL8 isLinkStatusChanged;
//   LanLinkStatusRecord *linkStatusRec=NULL;
//   char bridgeIfName[CMS_IFNAME_LENGTH]={0};

   cmsLog_debug("Enter: intfName=%s", intfName);

   /*
    * Now that we are using the standard Linux netlink mechanism, this
    * function gets called a lot, and reading the enet switch
    * registers can be expensive.  So use OGF_NO_VALUE_UPDATE first to find
    * the exact right ethLagObj without calling the STL handler function which
    * reads from the enet switch.
    */
   while (!found &&
          cmsObj_getNextFlags(MDMOID_LA_G, &iidStack,
                OGF_NO_VALUE_UPDATE, (void **) &ethLagObj) == CMSRET_SUCCESS)
   {

      UBOOL8 isUpstream = ethLagObj->X_BROADCOM_COM_Upstream;

      if (intfName)
      {
         if (cmsUtl_strcmp(ethLagObj->name, intfName))
         {
            /* not the intf that has changed status, go to next */
            cmsObj_free((void **) &ethLagObj);
            continue;
         }
         else
         {
            found = TRUE;
         }
      }

      /*
       * Now do a real read all the way down to the STL handler function and
       * the enet switch.
       */
      cmsLog_debug("doing actual read of %s (upstream=%d)",
                    ethLagObj->name, isUpstream);
      cmsObj_free((void **) &ethLagObj);
      if (cmsObj_get(MDMOID_LA_G, &iidStack, 0,
                                   (void **) &ethLagObj) != CMSRET_SUCCESS)
      {
         cmsLog_error("actual get of ethObj failed");
         continue;
      }

      isLinkStatusChanged = comparePreviousLinkStatus(ethLagObj->name,
                                                      isUpstream,
                                                      ethLagObj->status);

      if (isLinkStatusChanged)
      {
         cmsLog_debug("link change detected on %s (upstream=%d) status=%s",
                       ethLagObj->name,  isUpstream,
                       ethLagObj->status);

         if ( isUpstream)
         {
            if (!cmsUtl_strcmp(ethLagObj->status, MDMVS_UP))
            {
               printf("(ssk) EthLagWan %s link up\n", ethLagObj->name);
               msgType = CMS_MSG_WAN_LINK_UP;
            }
            else
            {
               printf("(ssk) EthLagWan %s link down\n", ethLagObj->name);
               msgType = CMS_MSG_WAN_LINK_DOWN;
            }
         }
         else
         {
            if (!cmsUtl_strcmp(ethLagObj->status, MDMVS_UP))
            {
               /* this is a LAN side eth link up msg */
               printf("(ssk) EthLagLan %s link UP\n", ethLagObj->name);
               msgType = CMS_MSG_ETHLAG_LINK_UP;
            }
            else
            {
               printf("(ssk) EthLagLan %s link DOWN\n", ethLagObj->name);
               msgType = CMS_MSG_ETHLAG_LINK_DOWN;
            }
         }

         intfStack_propagateStatusByIidLocked(msgHandle,
                                              MDMOID_LA_G,
                                              &iidStack, ethLagObj->status);

         sendStatusMsgToSmd(msgHandle, msgType, ethLagObj->name);

#if 0// todo.. what does mean to bonding ethernet as host TBD.
         if (msgType == CMS_MSG_ETHLAG_LINK_UP)
         {
            updateLanHostEntryActiveStatus_dev2(ethLagObj->name, TRUE);
         }
         else if (msgType == CMS_MSG_ETHLAG_LINK_DOWN)
         {
            updateLanHostEntryActiveStatus_dev2(ethLagObj->name, FALSE);
         }
#endif

      } /* if (isLinkStatusChanged) */

      cmsObj_free((void **) &ethLagObj);
   } /* while loop over all bond  interfaces */

   cmsLog_debug("Exit intfName=%s", intfName);

   return;
}
#endif  /* DMP_DEVICE2_ETHLAG_1 */






#ifdef DMP_DEVICE2_USBINTERFACE_1
void checkUsbLinkStatusLocked_dev2()
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2UsbInterfaceObject *usbIntfObj = NULL;
   CmsMsgType msgType;
   UBOOL8 isLinkStatusChanged;

   cmsLog_debug("Enter:");

   while (cmsObj_getNext(MDMOID_DEV2_USB_INTERFACE, &iidStack, (void **) &usbIntfObj) == CMSRET_SUCCESS)
   {
      cmsLog_debug("IfName=%s status=%s upstream=%d",
                   usbIntfObj->name, usbIntfObj->status, usbIntfObj->upstream);

      isLinkStatusChanged = comparePreviousLinkStatus(usbIntfObj->name,
                                                      usbIntfObj->upstream,
                                                      usbIntfObj->status);

      if (isLinkStatusChanged)
      {
         if (usbIntfObj->upstream)
         {
            if (!cmsUtl_strcmp(usbIntfObj->status, MDMVS_UP))
            {
               printf("(ssk) USB Wan %s link up\n", usbIntfObj->name);
               msgType = CMS_MSG_WAN_LINK_UP;
            }
            else
            {
               printf("(ssk) USB Wan %s link down\n", usbIntfObj->name);
               msgType = CMS_MSG_WAN_LINK_DOWN;
            }
         }
         else
         {
            if (!cmsUtl_strcmp(usbIntfObj->status, MDMVS_UP))
            {
               /* this is a LAN side USB link up msg */
               msgType = CMS_MSG_USB_LINK_UP;
            }
            else
            {
               msgType = CMS_MSG_USB_LINK_DOWN;
            }
         }

         intfStack_propagateStatusByIidLocked(msgHandle,
                                      MDMOID_DEV2_USB_INTERFACE,
                                      &iidStack, usbIntfObj->status);

         sendStatusMsgToSmd(msgHandle, msgType, usbIntfObj->name);

         if (msgType == CMS_MSG_USB_LINK_UP)
         {
            updateLanHostEntryActiveStatus_dev2(usbIntfObj->name, TRUE);
         }
         else if (msgType == CMS_MSG_USB_LINK_DOWN)
         {
            updateLanHostEntryActiveStatus_dev2(usbIntfObj->name, FALSE);
         }
      }  /* if (isLinkStatusChanged) */

      cmsObj_free((void **) &usbIntfObj);
   }

   return;
}
#endif /* DMP_DEVICE2_USBINTERFACE_1*/

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
void checkEponLinkStatusLocked_dev2(const char *intfName)
{
   cmsLog_debug("Enter: intfName=%s", intfName);
}
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */


/** This function is used for both TR181 WAN and LAN side.  Note that for
 *  the TR181 WAN side, the only WAN_LINK_UP and WAN_LINK_DISABLED
 *  are returned (unlike TR98 WAN side, no intermediate values, e.g.
 *  WAN_LINK_NO_SIGNAL, WAN_LINK_INITIALIZING, are returned)
 */
static void processGetWanLanLinkStatus_dev2(CmsMsgHeader *msg, UBOOL8 isWan)
{
   UINT32 status;
   SskLinkStatusRecord *linkStatusRec;
   char intfNameBuf[CMS_IFNAME_LENGTH]={0};
   UBOOL8 isUp=FALSE;
   CmsRet ret;

   cmsLog_debug("Enter");


   /* set initial value of status to disabled (down) */
   status = isWan ? WAN_LINK_DISABLED : LAN_LINK_DISABLED;


   /* see if caller is asking about a specific interface */
   if (msg->dataLength > sizeof(intfNameBuf))
   {
      cmsLog_error("dataLength (ifName) too long %d", msg->dataLength);
      return;
   }

   if (msg->dataLength > 0)
   {
      strncpy(intfNameBuf, (char *) (msg+1), sizeof(intfNameBuf)-1);
      intfNameBuf[sizeof(intfNameBuf)-1] = '\0';
   }


   if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   dlist_for_each_entry(linkStatusRec, &sskLinkStatusRecordHead, dlist)
   {
      if (linkStatusRec->isWan == isWan)
      {
         if (IS_EMPTY_STRING(intfNameBuf) && linkStatusRec->isLinkUp)
         {
            /* caller did not ask for specific intf, so only break if we find
             * a link up.  Otherwise, keep looking.
             */
            status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
            isUp = TRUE;
            break;
         }

         if (!IS_EMPTY_STRING(intfNameBuf) &&
             !cmsUtl_strcmp(intfNameBuf, linkStatusRec->ifName))
         {
            /* caller asked for a specific intf and we found it.  So we
             * should stop looking at this point regardless of the answer.
             */
            if (linkStatusRec->isLinkUp)
            {
               status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
               isUp = TRUE;
            }
            break;
         }
      }
   }

   /*
    * Sometimes, a caller is asking about a specific intfName that is
    * actually a higher level intf name than what is actually tracked by
    * the link status code.  So if we do not have a link up answer at this
    * point, look at some higher level objects.
    */
   if (!isUp && !IS_EMPTY_STRING(intfNameBuf))
   {
#ifdef DMP_DEVICE2_VLANTERMINATION_1
      if (strstr(intfNameBuf, "."))
      {
         /* intf name is something like ptm0.1, check Ethernet.VlanTermination objs */
         Dev2VlanTerminationObject *ethVlanTermObj=NULL;
         InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
         while ((!isUp) &&
                (ret = cmsObj_getNext(MDMOID_DEV2_VLAN_TERMINATION, &iidStack,
                                (void **) &ethVlanTermObj)) == CMSRET_SUCCESS)
         {
            if (!cmsUtl_strcmp(intfNameBuf, ethVlanTermObj->name))
            {
               status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
               isUp = TRUE;
            }
            cmsObj_free((void **)&ethVlanTermObj);
         }
      }
#endif  /* DMP_DEVICE2_VLANTERMINATION_1 */

      if (!strstr(intfNameBuf, "."))
      {
         /* intf name is something like ptm0, check Ethernet.Link objs */
         Dev2EthernetLinkObject *ethLinkObj=NULL;
         InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
         while ((!isUp) &&
                (ret = cmsObj_getNext(MDMOID_DEV2_ETHERNET_LINK, &iidStack,
                                (void **) &ethLinkObj)) == CMSRET_SUCCESS)
         {
            if (!cmsUtl_strcmp(intfNameBuf, ethLinkObj->name))
            {
               status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
               isUp = TRUE;
            }
            cmsObj_free((void **)&ethLinkObj);
         }
      }

#ifdef DMP_DEVICE2_ATMLINK_1
      if (strstr(intfNameBuf, "atm") && !strstr(intfNameBuf, "."))
      {
         /* intf name is something like atm0, check Atm.Link objs */
         Dev2AtmLinkObject *atmLinkObj=NULL;
         InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
         while ((!isUp) &&
                (ret = cmsObj_getNext(MDMOID_DEV2_ATM_LINK, &iidStack,
                                (void **) &atmLinkObj)) == CMSRET_SUCCESS)
         {
            if (!cmsUtl_strcmp(intfNameBuf, atmLinkObj->name))
            {
               status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
               isUp = TRUE;
            }
            cmsObj_free((void **)&atmLinkObj);
         }
      }
#endif /* #ifdef DMP_DEVICE2_ATMLINK_1 */

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1)|| defined(DMP_X_BROADCOM_COM_EPONWAN_1)
      if ((strstr(intfNameBuf, GPON_IFC_STR) && !strstr(intfNameBuf, ".")) ||
          (strstr(intfNameBuf, EPON_IFC_STR) && !strstr(intfNameBuf, ".")))
      {
          InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;
          OpticalInterfaceObject *optIntfObj = NULL;

          /* Find the Optical Interface object for the given interface name */
          if (dalOptical_getIntfByIfName((char *)intfNameBuf, &optIntfIid, &optIntfObj) == FALSE)
          {
              cmsLog_error("Failed to get dalOptical_getIntfByIfName for %s", intfNameBuf);
          }
          else
          {
               status = (isWan) ? WAN_LINK_UP : LAN_LINK_UP;
               isUp = (cmsUtl_strcmp(optIntfObj->status, MDMVS_UP) == 0);
          }
          cmsObj_free((void **)&optIntfObj);
      }
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 || DMP_X_BROADCOM_COM_EPONWAN_1 */
   }

   cmsLck_releaseLock();

   cmsLog_debug("replying to 0x%" PRIx64 " ifName=%s isWan=%d status=%d",
                msg->src, intfNameBuf, isWan, status);

   /* reuse the existing msg, just reverse some of the fields */
   msg->dst = msg->src;
   msg->src = EID_SSK;
   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->wordData = status;

   if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg send failed, ret=%d", ret);
   }

   return;
}

void processGetWanLinkStatus_dev2(CmsMsgHeader *msg)
{
   UBOOL8 isWan=TRUE;
   processGetWanLanLinkStatus_dev2(msg, isWan);
}


void processGetLanLinkStatus_dev2(CmsMsgHeader *msg)
{
   UBOOL8 isWan=FALSE;
   processGetWanLanLinkStatus_dev2(msg, isWan);
}



#if defined(DMP_X_BROADCOM_COM_EPONWAN_1)
static CmsRet updateEponInterfaceCfg(const EponLinkStatusMsgBody *info)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 isChanged = FALSE;
   OpticalInterfaceObject *optIntfObj = NULL;
   InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;

   /* Find the Optical Interface object for the given interface name */
   if (dalOptical_getIntfByIfName((char *)info->l2Ifname, &optIntfIid, &optIntfObj) == FALSE)
   {
       cmsLog_notice("Optical interface %s does not exist, linkStatus %d",
         info->l2Ifname, info->linkStatus);
       return (info->linkStatus == EPON_LINK_STATUS_UP) ? CMSRET_INTERNAL_ERROR : CMSRET_SUCCESS;
   }

   /* epon0 has been created and up in kernel space. MDM_init will add this interface to data model
    * Any link change, eponapp will notify to ssk then update L2 data model then trigger L3 WAN service status change.
    * 1 meaning link UP; 2 meaning link DOWN which will be translated to NoLink in eponapp then send to ssk.
    */
   if (info->linkStatus == 1 &&
       cmsUtl_strcmp(optIntfObj->status, MDMVS_UP))
   {
       CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_UP);
       isChanged = TRUE;
   }
   else if (info->linkStatus == 2 &&
       cmsUtl_strcmp(optIntfObj->status, MDMVS_DOWN))
   {
       CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_DOWN);
       isChanged = TRUE;
   }

   if (isChanged == FALSE)
       goto Exit;

   /* save the epon optical interface */
   if ((ret = cmsObj_set(optIntfObj, &optIntfIid)) != CMSRET_SUCCESS)
   {
       cmsLog_error("Failed to set OpticalInterfaceObject. ret=%d", ret);
       goto Exit;
   }

   cmsLog_debug("updating status to: %s", optIntfObj->status);
   intfStack_propagateStatusByIidLocked(msgHandle, MDMOID_OPTICAL_INTERFACE,
                                        &optIntfIid, optIntfObj->status);
   sendStatusMsgToSmd(msgHandle,
         (info->linkStatus == 1 ? CMS_MSG_WAN_LINK_UP : CMS_MSG_WAN_LINK_DOWN),
         info->l2Ifname);

Exit:
   cmsObj_free((void **)&optIntfObj);

   return ret;
}

void processEponWanLinkChange_dev2(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   EponLinkStatusMsgBody *info = (EponLinkStatusMsgBody *) (msg + 1);
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;

   if (msg->dataLength < sizeof(EponLinkStatusMsgBody) ||
       (info->additionalDataLen > 0 && msg->dataLength < sizeof(EponLinkStatusMsgBody) + info->additionalDataLen))
   {
      cmsLog_error("invalid dataLength %u, epon link change dropped!", msg->dataLength);
      return;
   }

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      goto out;
   }

   if (info->additionalDataLen > 0)
   {
      if ((ret = cmsDal_processEponLinkAddtionalData((char *)(info + 1))) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to add WAN service for %s, ret=%d", (char *)(info + 1), ret);
         cmsLck_releaseLock();
         goto out;
      }
   }

   if ((ret = updateEponInterfaceCfg(info)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to update OpticalInterfaceObject, ret=%d", ret);
   }

   cmsLck_releaseLock();

out:
   /* send response if needed */
   if (msg->flags_request)
   {
      replyMsg.type = msg->type;
      replyMsg.src = EID_SSK;
      replyMsg.dst = msg->src;
      replyMsg.wordData = ret;
      replyMsg.flags_request = 0;
      replyMsg.flags_response = 1;

      if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("msg send failed, ret=%d", ret);
      }
    }
    return;
}
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1)
static CmsRet updateGponInterfaceCfg(const OmciServiceMsgBody *info)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 isChanged = FALSE;
   OpticalInterfaceObject *optIntfObj = NULL;
   InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;

   if (info->serviceParams.pbits != -1 && info->serviceParams.vlanId != -1)
   {
       cmsLog_debug("Skipping OMCI Service pbit=%d vlan=%d",
         info->serviceParams.pbits, info->serviceParams.vlanId);
       goto Exit;
   }

   /*
    * Find the Optical Interface object for the given interface name.
    * In the Dynamic WAN physical interface teardown scenario, the
    * CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE message with serviceStatus FALSE(DOWN)
    * may arrive after CMS_MSG_WAN_PORT_SET_OPSTATE, which has triggered the nullification
    * of the name parameter in the optIntfObj, this is not an error.
    */
   if (dalOptical_getIntfByIfName((char *)info->l2Ifname, &optIntfIid, &optIntfObj) == FALSE)
   {
       cmsLog_notice("Optical interface %s does not exist, serviceStatus %d",
         info->l2Ifname, info->serviceParams.serviceStatus);
       return (info->serviceParams.serviceStatus == TRUE) ? CMSRET_INTERNAL_ERROR : CMSRET_SUCCESS;
   }

   /*
    * Update the status regardless of the Optical.Interface.{i}.Enable parameter value,
    * this is for the scenario when the interface is enabled by applications such as WebUI
    * or tr69 after the interface is already up.
    */
   if (info->serviceParams.serviceStatus == TRUE &&
       cmsUtl_strcmp(optIntfObj->status, MDMVS_UP))
   {
       CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_UP);
       isChanged = TRUE;
   }
   else if (info->serviceParams.serviceStatus == FALSE &&
       !cmsUtl_strcmp(optIntfObj->status, MDMVS_UP))
   {
       /*
        * Update the status to DOWN only if the current status is UP.
        * If the current status is not UP/DOWN (such as DORMANT),
        * it should not be updated to DOWN.
        */
       CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_DOWN);
       isChanged = TRUE;
   }

   if (isChanged == FALSE)
       goto Exit;

   /* Update the Optical Interface object. */
   if ((ret = cmsObj_set(optIntfObj, &optIntfIid)) != CMSRET_SUCCESS)
   {
       cmsLog_error("Failed to set OpticalInterfaceObject. ret=%d", ret);
       goto Exit;
   }

   cmsLog_debug("Updating status to: %s", optIntfObj->status);
   intfStack_propagateStatusByIidLocked(msgHandle, MDMOID_OPTICAL_INTERFACE,
                                        &optIntfIid, optIntfObj->status);
   sendStatusMsgToSmd(msgHandle,
        (info->serviceParams.serviceStatus ? CMS_MSG_WAN_LINK_UP : CMS_MSG_WAN_LINK_DOWN),
        info->l2Ifname);

Exit:
   cmsObj_free((void **)&optIntfObj);

   return ret;
}

void processGponWanServiceStatusChange_dev2(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   OmciServiceMsgBody *info = (OmciServiceMsgBody *) (msg + 1);
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;

   if (msg->dataLength < sizeof(OmciServiceMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), GPON WAN service status change dropped!",
                   msg->dataLength, (unsigned int)sizeof(OmciServiceMsgBody));
      return;
   }

   cmsLog_debug("\nifname=%s gemIndex=%d, gemPortId=%d, pbits=%d, vlanid=%d, serviceType=%d, serviceStatus=%d",
                info->l2Ifname, info->linkParams.gemPortIndex,  info->linkParams.portID, info->serviceParams.pbits,
                info->serviceParams.vlanId, info->linkParams.serviceType, info->serviceParams.serviceStatus);

   /* Function updateGponInterfaceCfg() triggers the retrieval/update on many objects,
    * lock all zones to be safe.
    */
   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      goto out;
   }
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

   if ((ret = updateGponInterfaceCfg(info)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to update OpticalInterfaceObject, ret=%d", ret);
   }

   cmsLck_releaseAllZoneLocks();

out:
   /* need to response the msg to omcid after all is done */
   if (msg->flags_request)
   {
      replyMsg.type = msg->type;
      replyMsg.src = EID_SSK;
      replyMsg.dst = msg->src;
      replyMsg.wordData = ret;
      replyMsg.flags_request = 0;
      replyMsg.flags_response = 1;

      if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("msg send failed, ret=%d",ret);
      }
   }
}
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */



#ifdef DMP_DEVICE2_BRIDGE_1
void processDhcpdDenyVendorId_dev2(CmsMsgHeader *msg)
{
   DHCPDenyVendorID *vid = (DHCPDenyVendorID *) (msg + 1);
   char portName[CMS_IFNAME_LENGTH]={0};

   if (msg->dataLength < sizeof(DHCPDenyVendorID))
   {
      cmsLog_error("invalid dataLength %u (< %u), DHCP deny vendor ID update dropped!",
                   msg->dataLength, (unsigned int)sizeof(DHCPDenyVendorID));
      return;
   }
   char destBridgeIfName[CMS_IFNAME_LENGTH]={0};
   SskLinkStatusRecord *linkStatusRec;
   CmsRet ret;

   cmsLog_debug("dhcpd dataLength=%d vendorID=%s MAC=%02x:%02x:%02x:%02x:%02x:%02x interface=%s\n",
           msg->dataLength, vid->vendor_id,
           vid->chaddr[0], vid->chaddr[1], vid->chaddr[2],
           vid->chaddr[3], vid->chaddr[4], vid->chaddr[5],
           vid->ifName);

   ret = oal_getPortNameFromMacAddr(vid->ifName, vid->chaddr, portName);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("oal_getPortnameFromMacAddr failed, cannot process denyVendorId, ret=%d", ret);
   }
   else
   {
      cmsLog_debug("need to move %s because of vendorId match", portName);

      if( (ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
      {
         cmsLog_error("could not get lock, ret=%d", ret);
      }
      else
      {
         getVendorIdBridgeIfNameLocked_dev2(vid->vendor_id, destBridgeIfName);

         /*
          * Remember that we moved this interface so that we can move it back
          * if the link goes down.
          * when the link is down,if tmpMoved ==tmpMoveDone,means
          * the port had been Tmpmoved, we should move it back
          */
         if ((linkStatusRec = getLinkStatusRecord(portName)) == NULL)
         {
            cmsLog_error("cannot find linkstatusRec for %s", portName);
         }
         else if (strncmp(portName, "eth", 3) == 0)
         {
            linkStatusRec->tmpMoved = tmpMoveDone;
            cmsUtl_strcpy(linkStatusRec->tmpBridgeIfName, destBridgeIfName);
            moveIfNameToBridgeLocked_dev2(portName, vid->ifName, destBridgeIfName);
         }
#ifdef DMP_USBLAN_1
         else if (strncmp(portName, "usb", 3) == 0)
         {
            linkStatusRec->tmpMoved = tmpMoveDone;
            cmsUtl_strcpy(linkStatusRec->tmpBridgeIfName, destBridgeIfName);
            moveIfNameToBridgeLocked_dev2(portName, vid->ifName, destBridgeIfName);
         }
#endif
         cmsLck_releaseLock();
      }
   }

   return;
}

static void getVendorIdBridgeIfNameLocked_dev2(const char *vendor_id, char *bridgeIfName)
{
   UBOOL8 found=FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2BridgeFilterObject *filterObj=NULL;
   char * vendorIdString;


   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE_FILTER, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &filterObj) == CMSRET_SUCCESS)
   {
      if ((vendorIdString = cmsUtl_getDhcpVendorIdsFromAggregateString(filterObj->sourceMACFromVendorClassIDFilter)) != NULL)
      {
         char *vptr;
         UINT32 j;

         for (j=0; j < MAX_PORTMAPPING_DHCP_VENDOR_IDS; j++)
         {
            vptr = &(vendorIdString[j * (DHCP_VENDOR_ID_LEN+1)]);
            if (*vptr != '\0' && (!cmsUtl_strcmp(vptr, vendor_id)))
            {
               qdmIntf_fullPathToIntfnameLocked_dev2(filterObj->interface, bridgeIfName);
               found = TRUE;
            }
         }

         CMSMEM_FREE_BUF_AND_NULL_PTR(vendorIdString);
      }

      cmsObj_free((void **) &filterObj);
   }

   return;
}


static void moveIfNameToBridgeLocked_dev2(const char *ifName, const char *srcBridgeIfName __attribute__((unused)), const char *destBridgeIfName)
{
   CmsRet ret=CMSRET_SUCCESS;
   InstanceIdStack brPortIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2BridgePortObject *brPortObj = NULL;
   UBOOL8 found = FALSE;
   MdmPathDescriptor brPortPathDesc = EMPTY_PATH_DESCRIPTOR;
   MdmPathDescriptor llayerPathDesc = EMPTY_PATH_DESCRIPTOR;

   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE_PORT,
                              &brPortIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&brPortObj) == CMSRET_SUCCESS)
   {
      if (!cmsUtl_strcmp(brPortObj->name, ifName))
      {
         found = TRUE;
         brPortPathDesc.oid = MDMOID_DEV2_BRIDGE_PORT;
         brPortPathDesc.iidStack = brPortIidStack;
         cmsMdm_fullPathToPathDescriptor(brPortObj->lowerLayers, &llayerPathDesc);
      }
      cmsObj_free((void **)&brPortObj);
   }

   if (!found)
       return;

   if (llayerPathDesc.oid == MDMOID_DEV2_VLAN_TERMINATION ||
       !cmsUtl_strncmp(ifName, WLAN_IFC_STR, strlen(WLAN_IFC_STR)))
   {
       /* remove this interface from its current bridge */
       rutBridge_deleteIntfNameFromBridge_dev2(ifName);

       /* Add this interface to its new bridge. */
       ret = rutBridge_addIntfNameToBridge_dev2(ifName, destBridgeIfName);
       if (ret != CMSRET_SUCCESS)
       {
           cmsLog_error("AddIntfNameToBridge failed, ret=%d", ret);
           return;
       }
   }
   else
   {
      char *llayerFullPath = NULL;
      UINT32 vlanTpid = C_TAG_TPID_STANDARD;
      SINT32 vlanId = -1;
      SINT32 vlanPr = -1;

      /* This interface is not terminated by a VLANTermination object.
       * It may be configured with VLAN Bridge objects.
       */
      ret = qdmVlan_getVlanInfoLocked_dev2(&brPortPathDesc,
               &vlanTpid, &vlanId, &vlanPr);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("qdmVlan_getVlanInfoLocked_dev2 failed. ret=%d", ret);
         return;
      }

      if((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&llayerPathDesc, &llayerFullPath)) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_pathDescriptorToFullPathNoEndDot failed. ret=%d", ret);
      }

      ret = rutBridge_movePortToBridge_dev2(ifName,
               llayerFullPath,
               destBridgeIfName,
               vlanTpid,
               vlanId,
               vlanPr,
               &brPortPathDesc);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed adding bridge port object to %s. ret=%d", destBridgeIfName, ret);
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(llayerFullPath);
   }
}

#endif /* DMP_DEVICE2_BRIDGE_1 */

#endif  /* DMP_DEVICE2_BASELINE_1 */
