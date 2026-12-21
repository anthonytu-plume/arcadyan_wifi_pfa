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
:>
*/


#include "cms.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "prctl.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "cms_msg.h"
#include "cms_qos.h"
#if defined(BCM_PON)
#include "ethswctl_api.h"
#endif
#include "ssk.h"
#include "ssk_util.h"
#include "board.h"

/*!\file linkstatus_wan.c
 * \brief This file detects changes in the WAN (layer 2) link status.
 *
 */


/**wanLinkInfoHead is the head of a linked list of WanLinkInfo structs.
 * This is used by TR98 WAN side code only.
 */
DLIST_HEAD(wanLinkInfoHead);


#ifdef DMP_ETHERNETWAN_1
static UBOOL8 checkWanEthLinkStatusLocked_igd(const char *intfName);
#endif

#ifdef DMP_DEVICE2_OPTICAL_1
int mdm_isOpticalInterfaceObjectExists(void);
CmsRet mdm_addOpticalInterfaceObject(const char *ifName);
static CmsRet updateOpticalInterfaceStatus(WanConfPhyType phyType, UBOOL8 opState,
  char *wanType, char *wanRate, char *ifName);
#else
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
static CmsRet updateGponLinkOpState(UBOOL8 opState);
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
static CmsRet updateEponLinkOpState(UBOOL8 opState);
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */
#endif

extern void *msgHandle;



void processGetWanLinkStatus_igd(CmsMsgHeader *msg)
{
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;
   UINT32 status = WAN_LINK_DISABLED;
   WanLinkInfo *wanLinkInfo __attribute__ ((unused));
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      return;
   }

   if (msg->dataLength == 0)
   {
      /*
       * If the message does not contain an interface name, then return WAN_LINK_UP
       * if any WAN link is up.
       */
      cmsLog_debug("no ifName specified by caller");
      dlist_for_each_entry(wanLinkInfo, &wanLinkInfoHead, dlist)
      {
         if (wanLinkInfo->isUp)
         {
            status = WAN_LINK_UP;
            break;
         }
      }
   }
   else
   {
      /*
       * Caller has asked about a specific layer 2 WAN link. This is the more common case.
       */
      char *queryIfName __attribute__ ((unused)) = NULL;
      UBOOL8 found=FALSE;


      queryIfName = (char *) (msg + 1);
      cmsLog_debug("queryIfName=%s", queryIfName);

      dlist_for_each_entry(wanLinkInfo, &wanLinkInfoHead, dlist)
      {
#ifdef DMP_X_BROADCOM_COM_ATMWAN_1
         if (wanLinkInfo->isATM)
         {
            WanDslLinkCfgObject *dslLinkCfg=NULL;
            InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
            UINT32 flags=OGF_NO_VALUE_UPDATE;

            /*
             * for atm WAN device, look for the ifName in the WANDSLLinkCfg object.
             * I use the OGF_NO_VALUE_UPDATE flag here because I don't want to force
             * MDM to update the status.  I just want to know the current status.
             * Any changes to the status should be detected via the checkAllWanLinkStatusLocked()
             * function.
             */
            while (!found &&
                   ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_WAN_DSL_LINK_CFG, &(wanLinkInfo->iidStack), &iidStack, flags, (void **) &dslLinkCfg)) == CMSRET_SUCCESS))
            {
               char VpiVciStr[BUFLEN_32];
               SINT32 vpi;
               SINT32 vci;
               UINT32 ifNameLen;

               /* VpiVCiStr is for PPPoA queryIFname, looks like "0.0.36" */
               if ((ret = cmsUtl_atmVpiVciStrToNum(dslLinkCfg->destinationAddress, &vpi, &vci)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("could not convert destinationAddress %s", dslLinkCfg->destinationAddress);
               }
               snprintf(VpiVciStr, sizeof(VpiVciStr), "%u.%d.%d", dslLinkCfg->X_BROADCOM_COM_ATMInterfaceId, vpi, vci);

               /* Only compare the base layer 2 interface names like atm0 with cmsUtl_strncmp
               * since for VlanMux and MSC, the queryIfName will look like atm0.100 or atm0_1
               */
               ifNameLen = cmsUtl_strlen(dslLinkCfg->X_BROADCOM_COM_IfName);
               if ((ifNameLen > strlen(ATM_IFC_STR) && !cmsUtl_strncmp(dslLinkCfg->X_BROADCOM_COM_IfName, queryIfName, ifNameLen)) ||
                   !cmsUtl_strcmp(VpiVciStr, queryIfName))
               {
                  found = TRUE;
                  if (!cmsUtl_strcmp(dslLinkCfg->linkStatus, MDMVS_UP))
                  {
                     status = WAN_LINK_UP;
                  }
               }
               cmsObj_free((void **) &dslLinkCfg);
            }
         }
#endif /* DMP_X_BROADCOM_COM_ATMWAN_1 */


#ifdef DMP_PTMWAN_1
         if (wanLinkInfo->isPTM)
         {
            WanPtmLinkCfgObject *ptmLinkCfg=NULL;
            InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
            UINT32 flags=OGF_NO_VALUE_UPDATE;
            UINT32 ifNameLen;

            /*
             * for ptm WAN device, look for the ifName in the WANPTMLinkCfg object.
             * I use the OGF_NO_VALUE_UPDATE flag here because I don't want to force
             * MDM to update the status.  I just want to know the current status.
             * Any changes to the status should be detected via the checkAllWanLinkStatusLocked()
             * function.
             */
            while (!found &&
                   ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_WAN_PTM_LINK_CFG, &(wanLinkInfo->iidStack), &iidStack, flags, (void **) &ptmLinkCfg)) == CMSRET_SUCCESS))
            {

              /* Only compare the base layer 2 interface names like ptm0 with cmsUtl_strncmp
               * since for VlanMux and MSC, the queryIfName will look like ptm0.100 or ptm0_1
               */
               ifNameLen = cmsUtl_strlen(ptmLinkCfg->X_BROADCOM_COM_IfName);
               if (ifNameLen > strlen(PTM_IFC_STR) && !cmsUtl_strncmp(ptmLinkCfg->X_BROADCOM_COM_IfName, queryIfName, ifNameLen))
               {
                  found = TRUE;
                  if (!cmsUtl_strcmp(ptmLinkCfg->linkStatus, MDMVS_UP))
                  {
                     status = WAN_LINK_UP;
                  }
               }
               cmsObj_free((void **) &ptmLinkCfg);
            }
         }
#endif /* DMP_PTMWAN_1 */


#ifdef DMP_ETHERNETWAN_1
         if (wanLinkInfo->isEth)
         {
            WanEthIntfObject *wanEth=NULL;
            UINT32 flags=OGF_NO_VALUE_UPDATE;
            UINT32 ifNameLen;

            /*
             * for Ethernet WAN device, look for the ifName in the WANEthIntf object.
             * I use the OGF_NO_VALUE_UPDATE flag here because I don't want to force
             * MDM to update the status.  I just want to know the current status.
             * Any changes to the status should be detected via the checkAllWanLinkStatusLocked()
             * function.
             */
            if ((ret = cmsObj_get(MDMOID_WAN_ETH_INTF, &(wanLinkInfo->iidStack), flags, (void **) &wanEth)) == CMSRET_SUCCESS)
            {

               /* Only compare the base layer 2 interface names like eth3 with cmsUtl_strncmp
               * since for VlanMux and MSC, the queryIfName will look like eth3.100 or eth3_1
               */
               ifNameLen = cmsUtl_strlen(wanEth->X_BROADCOM_COM_IfName);
               if (ifNameLen > strlen(ETH_IFC_STR) && !cmsUtl_strncmp(wanEth->X_BROADCOM_COM_IfName, queryIfName, ifNameLen))
               {
                  found = TRUE;
                  if (!cmsUtl_strcmp(wanEth->status, MDMVS_UP))
                  {
                     status = WAN_LINK_UP;
                  }
               }
               cmsObj_free((void **) &wanEth);
            }
         }
#endif /* DMP_ETHERNET_1 */

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
         if (wanLinkInfo->isGpon)
         {
            WanGponLinkCfgObject *gponLinkCfg=NULL;
            InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
            UINT32 flags=OGF_NO_VALUE_UPDATE;
            UINT32 ifNameLen;

            /*
             * for Gpon WAN device, look for the ifName in the WANGponLinkCfg object.
             * I use the OGF_NO_VALUE_UPDATE flag here because I don't want to force
             * MDM to update the status.  I just want to know the current status.
             * Any changes to the status should be detected via the checkAllWanLinkStatusLocked()
             * function.
             */
            while (!found &&
                   ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_WAN_GPON_LINK_CFG, &(wanLinkInfo->iidStack), &iidStack, flags, (void **) &gponLinkCfg)) == CMSRET_SUCCESS))
            {
              /* Only compare the base layer 2 interface names like gpon with cmsUtl_strncmp
               * since for VlanMux and MSC, the queryIfName will look like gpon0.100 or gpon1.200
               */
               ifNameLen = cmsUtl_strlen(gponLinkCfg->ifName);

               cmsLog_debug("gponLinkCfg->ifName=%s, queryIfName=%s, ifNameLen=%d",  gponLinkCfg->ifName, queryIfName, ifNameLen);

               if (ifNameLen > strlen(GPON_IFC_STR) && !cmsUtl_strncmp(gponLinkCfg->ifName, queryIfName, ifNameLen)
                                                    && gponLinkCfg->enable)
               {
                  found = TRUE;
                  if (!cmsUtl_strcmp(gponLinkCfg->linkStatus, MDMVS_UP))
                  {
                     status = WAN_LINK_UP;
                  }
               }
               cmsObj_free((void **) &gponLinkCfg);
            }
         }
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
         if (wanLinkInfo->isEpon)
         {
            WanEponLinkCfgObject *eponLinkCfg=NULL;
            InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
            UINT32 flags=OGF_NO_VALUE_UPDATE;
            UINT32 ifNameLen;

            /*
             * for Epon HGU WAN device, look for the ifName in the WANEponLinkCfg object.
             * I use the OGF_NO_VALUE_UPDATE flag here because I don't want to force
             * MDM to update the status.  I just want to know the current status.
             * Any changes to the status should be detected via the checkAllWanLinkStatusLocked()
             * function.
             */
            while (!found &&
                   ((ret = cmsObj_getNextInSubTreeFlags(MDMOID_WAN_EPON_LINK_CFG, &(wanLinkInfo->iidStack), &iidStack, flags, (void **) &eponLinkCfg)) == CMSRET_SUCCESS))
            {
              /* Only compare the base layer 2 interface names like epon with cmsUtl_strncmp
               * since for VlanMux and MSC, the queryIfName will look like gpon0.100 or gpon1.200
               */
               ifNameLen = cmsUtl_strlen(eponLinkCfg->ifName);

               cmsLog_debug("eponLinkCfg->ifName=%s, queryIfName=%s, ifNameLen=%d",  eponLinkCfg->ifName, queryIfName, ifNameLen);

               if (ifNameLen > strlen(EPON_IFC_STR) && !cmsUtl_strncmp(eponLinkCfg->ifName, queryIfName, ifNameLen)
                                                    && eponLinkCfg->enable)
               {
                  found = TRUE;
                  if (!cmsUtl_strcmp(eponLinkCfg->linkStatus, MDMVS_UP))
                  {
                     status = WAN_LINK_UP;
                  }
               }
               cmsObj_free((void **) &eponLinkCfg);
            }
         }
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

      } /* dlist_for_each_entry over all WanLinkInfo entries */

      if (!found)
      {
         cmsLog_error("queried ifName %s not found (srcEid=0x%" PRIx64 ")", queryIfName, msg->src);
      }
   }

   cmsLck_releaseLock();


   cmsLog_debug("WAN Link status=%d", status);

   replyMsg.type = msg->type;
   replyMsg.src = EID_SSK;
   replyMsg.dst = msg->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;
   replyMsg.wordData = status;

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg send failed, ret=%d",ret);
   }

   return;
}



#ifdef DMP_BASELINE_1

UBOOL8 checkWanLinkStatusLocked_igd(const char *intfName)
{
   WanLinkInfo *wanLinkInfo;
   static UBOOL8 wanLinkInfoInitialized=FALSE;

   cmsLog_debug("Enter: intfName=%s", intfName);

   if (!wanLinkInfoInitialized)
   {
      initWanLinkInfo_igd();
      wanLinkInfoInitialized = TRUE;
   }


   if ((intfName == NULL) ||
       (!strncmp(intfName, ETH_IFC_STR, strlen(ETH_IFC_STR))))
   {
      UBOOL8 found=FALSE;

#ifdef DMP_ETHERNETWAN_1
      found = checkWanEthLinkStatusLocked_igd(intfName);
#endif
      /*
       * We were given a specific eth intf name, so after checking its link
       * status, we can return.
       */
      if (intfName)
      {
         return found;
      }
   }


   if ((intfName == NULL) ||
       (!strncmp(intfName, WLAN_IFC_STR, strlen(WLAN_IFC_STR))))
   {
      UBOOL8 found=FALSE;

      /*
       * We were given a specific wl intf name, so after checking its link
       * status, we can return.
       */
      if (intfName)
      {
         return found;
      }
   }


   /* XXX TODO: testing shows epon will generate generic netlink msg, so
    * we should definitely check for it here.
    */


   if (intfName)
   {
      cmsLog_debug("CMS: add specific WAN link status support for %s", intfName);
   }


   /*
    * If we get there, there was no intfName given or an intfName was given
    * but we don't know how to handle it.  So search through all interfaces
    * and return found=FALSE to maintain old behavior of searching through
    * all WAN side and LAN side interfaces.
    */
   dlist_for_each_entry(wanLinkInfo, &wanLinkInfoHead, dlist)
   {
      cmsLog_debug("iidStack=%s (isATM=%d isPTM=%d isEth=%d isGpon=%d, isEpon=%d  isWifi=%d)",
         cmsMdm_dumpIidStack(&(wanLinkInfo->iidStack)),
         wanLinkInfo->isATM, wanLinkInfo->isPTM, wanLinkInfo->isEth, wanLinkInfo->isGpon, wanLinkInfo->isEpon, wanLinkInfo->isWifi);

      if (!isRdpaGBEAEsysLockedIn)
      {
          /* in ssk_util/ssk_xdsl.c */
          checkDslLinkStatusLocked_igd(msgHandle, wanLinkInfo);
      }

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
      /* Since gpon interface link is virtual (via cms message instead of physical (from drivers), the layer 3
      * actions are done in the processGponWanServiceStatusChange function
      */
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */


#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
      if (wanLinkInfo->isEpon)
      {
         InstanceIdStack eponLinkIid = EMPTY_INSTANCE_ID_STACK;
         WanEponLinkCfgObject *eponLinkCfg = NULL;
         UBOOL8 changed=FALSE;
         CmsRet ret;

         while ((ret = cmsObj_getNextInSubTreeFlags
            (MDMOID_WAN_EPON_LINK_CFG, &(wanLinkInfo->iidStack), &eponLinkIid, OGF_NO_VALUE_UPDATE, (void **)&eponLinkCfg)) == CMSRET_SUCCESS)
         {
            if (!wanLinkInfo->isUp && !cmsUtl_strcmp(eponLinkCfg->linkStatus, MDMVS_UP))
            {
               /* Eth wan link went from down to up */

               wanLinkInfo->isUp = TRUE;
               changed = TRUE;
               printf("(ssk) EponWan %s link up\n", eponLinkCfg->ifName);
            }
            else if (wanLinkInfo->isUp && cmsUtl_strcmp(eponLinkCfg->linkStatus, MDMVS_UP))
            {
               /* Epon wan link went from up to down */

               wanLinkInfo->isUp = FALSE;
               changed = TRUE;

               printf("(ssk) EponWan %s link down\n", eponLinkCfg->ifName);
            }
            else
            {
               cmsLog_debug("no change in Epon WAN link status, %s", eponLinkCfg->linkStatus);
            }

            if (changed)
            {
               cmsLog_debug("send link up message");
               sendStatusMsgToSmd(msgHandle,
                     (wanLinkInfo->isUp ? CMS_MSG_WAN_LINK_UP : CMS_MSG_WAN_LINK_DOWN),
                     eponLinkCfg->ifName);
               updateWanConnStatusInSubtreeLocked(msgHandle,
                                                  &(wanLinkInfo->iidStack),
                                                  wanLinkInfo->isUp);
            }

            cmsObj_free((void **)&eponLinkCfg);
         }
      }

#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

   }  /* end of iteration through all the wanLinkInfo's */

   return FALSE;
}
#endif  /* DMP_BASELINE_1 */


#ifdef DMP_ETHERNETWAN_1
UBOOL8 checkWanEthLinkStatusLocked_igd(const char *intfName)
{
   WanLinkInfo *wanLinkInfo;
   UBOOL8 found=FALSE;

   cmsLog_debug("Entered: intfName=%s", intfName);

   dlist_for_each_entry(wanLinkInfo, &wanLinkInfoHead, dlist)
   {
      WanEthIntfObject *wanEthIntf=NULL;
      UBOOL8 changed=FALSE;
      CmsRet ret;

      if (wanLinkInfo->isEth)
      {
         ret = cmsObj_get(MDMOID_WAN_ETH_INTF, &(wanLinkInfo->iidStack), 0, (void **)&wanEthIntf);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsObj_get MDMOID_WAN_ETH_INTF returns error %d", ret);
            return found;
         }

         cmsLog_debug("wanEthIntf name=%s status=%s (prev isUp=%d)",
                       wanEthIntf->X_BROADCOM_COM_IfName, wanEthIntf->status,
                       wanLinkInfo->isUp);

         if (intfName &&
             !cmsUtl_strcmp(wanEthIntf->X_BROADCOM_COM_IfName, intfName))
         {
            found = TRUE;
         }

         if (!wanLinkInfo->isUp && !cmsUtl_strcmp(wanEthIntf->status, MDMVS_UP))
         {
            /* Eth wan link went from down to up */
            wanLinkInfo->isUp = TRUE;
            changed = TRUE;

            printf("(ssk) EthernetWan %s link up\n", wanEthIntf->X_BROADCOM_COM_IfName);
            matchRdpaWanType("GBE");
         }
         else if (wanLinkInfo->isUp && cmsUtl_strcmp(wanEthIntf->status, MDMVS_UP))
         {
            /* Eth wan link went from up to down */
            wanLinkInfo->isUp = FALSE;
            changed = TRUE;

            printf("(ssk) EthernetWan %s link down\n", wanEthIntf->X_BROADCOM_COM_IfName);
         }
         else
         {
            cmsLog_debug("no change in eth link status, %s", wanEthIntf->status);
         }

         if (changed)
         {
            cmsLog_debug("send link up message");
            sendStatusMsgToSmd(msgHandle,
                   (wanLinkInfo->isUp ? CMS_MSG_WAN_LINK_UP : CMS_MSG_WAN_LINK_DOWN),
                   wanEthIntf->X_BROADCOM_COM_IfName);
            updateWanConnStatusInSubtreeLocked(msgHandle,
                                               &(wanLinkInfo->iidStack),
                                               wanLinkInfo->isUp);
         }

         cmsObj_free((void **)&wanEthIntf);
      }
   }

   return found;
}
#endif /* DMP_ETHERNETWAN_1 */

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)
#define PON_STATUS_CHANGED(u, s) \
        ((u && cmsUtl_strcmp(s, MDMVS_UP)) || \
        ((!u) && (!cmsUtl_strcmp(s, MDMVS_UP))));

static CmsRet updatePonInterfaceConfig(InstanceIdStack *wanDevIidStack, UBOOL8 isUp)
{
    WanPonIntfObject *wanPonIntfCfg = NULL;
    InstanceIdStack wanPonIntfIidStack = EMPTY_INSTANCE_ID_STACK;
    UBOOL8 isPonIntfChanged;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_PON_INTF,
         wanDevIidStack, &wanPonIntfIidStack, OGF_NO_VALUE_UPDATE, (void **) &wanPonIntfCfg) == CMSRET_SUCCESS)
    {
        isPonIntfChanged = PON_STATUS_CHANGED(isUp, wanPonIntfCfg->status);
        if (isPonIntfChanged)
        {
            CMSMEM_REPLACE_STRING(wanPonIntfCfg->status, isUp?MDMVS_UP:MDMVS_DISABLED);
            if ((ret = cmsObj_set(wanPonIntfCfg, &wanPonIntfIidStack)) != CMSRET_SUCCESS)
            {
                cmsLog_error("Failed to updatePonIntfConifg. ret = %d", ret);
                cmsObj_free((void **) &wanPonIntfCfg);
                return ret;
            }
        }
        cmsObj_free((void **) &wanPonIntfCfg);
    }
    return ret;
}

static inline UBOOL8 isWanConnectionFound(SINT32 wanVlanId, SINT32 wanPbit, SINT32 vlanId, SINT32 pbit)
{
    /* take care of don't care filter */
    if (((wanVlanId == -1) && (wanPbit == -1)) ||
          ((vlanId == -1) && (pbit == -1)))
        return TRUE;

    if ((wanVlanId == -1) || (vlanId == -1))
        return (wanPbit == pbit);

    if ((wanPbit == -1) || (pbit == -1))
        return (wanVlanId == vlanId);

    return ((wanVlanId == vlanId) && (wanPbit == pbit));
}

/*
* Update the status of all WANIPConnection/WANPPPConnection under same parentIid(IGD.WANDevice.{i}.WANConnectionDevice.{i}.)
*/
static CmsRet updatePonWanServiceStatus(InstanceIdStack *parentIidStack, SINT32 vlanId, SINT32 pbit, UBOOL8 isUp)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    WanIpConnObject *ipConn = NULL;
    WanPppConnObject *pppConn = NULL;
    UBOOL8 found = FALSE;

    cmsLog_debug("Enter::isUp=%s, vlanId=%d, pbits=%d", isUp?"TRUE":"FALSE", vlanId, pbit);
    cmsLog_debug("Enter::WanConnectionDevice iid=%s", cmsMdm_dumpIidStack(parentIidStack));

    while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_IP_CONN,
        parentIidStack, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipConn) == CMSRET_SUCCESS)
    {
        found = isWanConnectionFound(ipConn->X_BROADCOM_COM_VlanMuxID, ipConn->X_BROADCOM_COM_VlanMux8021p,
                                     vlanId, pbit);

        cmsLog_debug("WanIpConnObject, ifName=%s, status=%s, found=%s",
            ipConn->X_BROADCOM_COM_IfName, ipConn->connectionStatus, found?"TRUE":"FALSE");

        if (found)
        {
            if (isUp)
            {
                if (!cmsUtl_strcmp(ipConn->connectionStatus, MDMVS_UNCONFIGURED) ||
                    !cmsUtl_strcmp(ipConn->connectionStatus, MDMVS_DISCONNECTED))
                {
                    cmsLog_debug("Activate pon interface %s and send link up message", ipConn->X_BROADCOM_COM_IfName);
                    sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_LINK_UP, ipConn->X_BROADCOM_COM_IfName);
                    updateSingleWanConnStatusLocked(msgHandle, &iidStack, (void *)ipConn, TRUE);
                }
            }
            else
            {
                if (!cmsUtl_strcmp(ipConn->connectionStatus, MDMVS_CONNECTING) ||
                    !cmsUtl_strcmp(ipConn->connectionStatus, MDMVS_CONNECTED))
                {
                    cmsLog_debug("Deactivate pon interface %s and send link down message", ipConn->X_BROADCOM_COM_IfName);
                    sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_LINK_DOWN, ipConn->X_BROADCOM_COM_IfName);
                    updateSingleWanConnStatusLocked(msgHandle, &iidStack, (void *)ipConn, FALSE);
                }
            }
        }
        cmsObj_free((void **) &ipConn);
    }

    INIT_INSTANCE_ID_STACK(&iidStack);
    while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_PPP_CONN,
        parentIidStack, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &pppConn) == CMSRET_SUCCESS)
    {
        found = isWanConnectionFound(pppConn->X_BROADCOM_COM_VlanMuxID, pppConn->X_BROADCOM_COM_VlanMux8021p,
                                     vlanId, pbit);

        cmsLog_debug("WanPppConnObject, ifName=%s, status=%s, found=%s",
           pppConn->X_BROADCOM_COM_IfName, pppConn->connectionStatus, found?"TRUE":"FALSE");

        if (found)
        {
            if (isUp)
            {
                if (!cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_UNCONFIGURED) ||
                    !cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_DISCONNECTED))
                {
                    cmsLog_debug("Activate pon interface %s and send link up message", pppConn->X_BROADCOM_COM_IfName);
                    sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_LINK_UP, pppConn->X_BROADCOM_COM_IfName);
                    updateSingleWanConnStatusLocked(msgHandle, &iidStack, (void *)pppConn, TRUE);
                }
            }
            else
            {
                if (!cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_CONNECTING) ||
                    !cmsUtl_strcmp(pppConn->connectionStatus, MDMVS_CONNECTED)  ||
                    /* In case WAN has been MDMVS_DISCONNECTED but here
                       X_BROADCOM_COM_TransientLayer2LinkStatus still need to be updated */
                    !cmsUtl_strcmp(pppConn->X_BROADCOM_COM_TransientLayer2LinkStatus, MDMVS_UP))
                {
                    cmsLog_debug("Deactivate pon interface %s and send link down message", pppConn->X_BROADCOM_COM_IfName);
                    sendStatusMsgToSmd(msgHandle, CMS_MSG_WAN_LINK_DOWN, pppConn->X_BROADCOM_COM_IfName);
                    updateSingleWanConnStatusLocked(msgHandle, &iidStack, (void *)pppConn, FALSE);
                }
            }
        }
        cmsObj_free((void **) &pppConn);
    }

    return CMSRET_SUCCESS;
}
#endif

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1)
static CmsRet updateGponLinkConfig(InstanceIdStack *iid, WanGponLinkCfgObject *gponLinkCfg, UBOOL8 isUp)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (isUp)
        CMSMEM_REPLACE_STRING(gponLinkCfg->linkStatus, MDMVS_UP);
    else
        CMSMEM_REPLACE_STRING(gponLinkCfg->linkStatus, MDMVS_DOWN);

    if ((ret = cmsObj_set(gponLinkCfg, iid)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to set WanGponLinkCfgObject. ret = %d", ret);
    }

    return ret;
}

static CmsRet updateGponServiceStatus(const OmciServiceMsgBody *info)
{
    WanConnDeviceObject *wanConnDevObj = NULL;
    WanGponLinkCfgObject *wanGponLinkCfgObj = NULL;
    InstanceIdStack wanDevIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack wanConnDevIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack wanGponLinkIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    SINT32 vlanId;
    SINT32 pbits;
    UBOOL8 isUp;
    UBOOL8 isGponLinkChanged;
    UINT16 connectionNum;
    extern UINT16 rutWan_getNumberOfActiveConnections(const InstanceIdStack *parentIidStack);

    if ((ret = dalGpon_getGponWanIidStatck(&wanDevIidStack)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to getGponWanIidStatck. ret = %d", ret);
        return ret;
    }

    vlanId = info->serviceParams.vlanId;
    pbits = info->serviceParams.pbits;
    isUp = (info->serviceParams.serviceStatus == TRUE);

    if (isUp)
    {
        if ((ret = updatePonInterfaceConfig(&wanDevIidStack, isUp)) != CMSRET_SUCCESS)
        {
            cmsLog_error("Failed to updatePonInterfaceConfig. ret = %d", ret);
            return ret;
        }
    }

    while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_CONN_DEVICE,
        &wanDevIidStack, &wanConnDevIidStack, OGF_NO_VALUE_UPDATE, (void **) &wanConnDevObj) == CMSRET_SUCCESS)
    {
        while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_GPON_LINK_CFG,
            &wanConnDevIidStack, &wanGponLinkIidStack, OGF_NO_VALUE_UPDATE, (void **) &wanGponLinkCfgObj) == CMSRET_SUCCESS)
        {
            if (!cmsUtl_strcmp(wanGponLinkCfgObj->ifName, info->l2Ifname))
            {
                /* Update status of current GPON link Config */
                isGponLinkChanged = PON_STATUS_CHANGED(isUp, wanGponLinkCfgObj->linkStatus);
                cmsLog_debug("isGponLinkChanged %d, isUp %d", isGponLinkChanged, isUp);
                if(isGponLinkChanged)
                {
                    if (isUp)
                    {
                        ret = updateGponLinkConfig(&wanGponLinkIidStack, wanGponLinkCfgObj, isUp);
                    }
                    else
                    {
                        connectionNum = rutWan_getNumberOfActiveConnections(&wanGponLinkIidStack);
                        if (connectionNum == 0)
                            ret = updateGponLinkConfig(&wanGponLinkIidStack, wanGponLinkCfgObj, isUp);
                    }
                }
                /* Update WAN IP/PPP connection status under current GPON link Config */
                ret = updatePonWanServiceStatus(&wanConnDevIidStack, vlanId, pbits, isUp);
            }
            cmsObj_free((void **) &wanGponLinkCfgObj);
        }
        cmsObj_free((void **) &wanConnDevObj);
    }

    if (!isUp)
    {
        connectionNum = rutWan_getNumberOfActiveConnections(&wanDevIidStack);
        if (connectionNum == 0)
        {
            ret = updatePonInterfaceConfig(&wanDevIidStack, isUp);
        }
    }
    return ret;
}

void processGponWanServiceStatusChange_igd(CmsMsgHeader *msg)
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

    cmsLog_debug("gemIndex=%d, gemPortId=%d, pbits=%d, vlanid=%d, serviceType=%d, serviceStatus=%d",
                 info->linkParams.gemPortIndex,  info->linkParams.portID, info->serviceParams.pbits,
                 info->serviceParams.vlanId, info->linkParams.serviceType, info->serviceParams.serviceStatus);

    if (info->linkParams.serviceType == OMCI_SERVICE_MULTICAST)
    {
        /* do nothing since multicast is taken care by hardware multicast accelerator */
        goto out;
    }

    /* Function updateGponServiceStatus() triggers the retrieval/update on many objects
     * lock all zones to be safe.
     */
    if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not get lock, ret=%d", ret);
        cmsLck_dumpInfo();
        goto out;
    }
    cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

    ret = updateGponServiceStatus(info);

    cmsLck_releaseAllZoneLocks();

out:
    /* need to response the msg to omcid after all is done */
    if (msg->flags_request)
    {
        replyMsg.type = msg->type;
        replyMsg.src = EID_SSK;
        replyMsg.dst = msg->src;
        replyMsg.flags_request = 0;
        replyMsg.flags_response = 1;
        replyMsg.wordData = ret;

        if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
        {
           cmsLog_error("msg send failed, ret=%d", ret);
        }
    }
}

#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */

#if defined(DMP_X_BROADCOM_COM_EPONWAN_1)
static CmsRet updateEponLinkConfig(InstanceIdStack *iid, WanEponLinkCfgObject *eponLinkCfg, UBOOL8 isUp)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (isUp)
        CMSMEM_REPLACE_STRING(eponLinkCfg->linkStatus, MDMVS_UP);
    else
        CMSMEM_REPLACE_STRING(eponLinkCfg->linkStatus, MDMVS_DOWN);

    if ((ret = cmsObj_set(eponLinkCfg, iid)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to set WanEponLinkCfgObject. ret = %d", ret);
    }

    return ret;
}

static CmsRet updateEponServiceStatus(const EponLinkStatusMsgBody *info)
{
    WanConnDeviceObject *wanConnDevObj = NULL;
    WanEponLinkCfgObject *wanEponLinkCfgObj = NULL;
    InstanceIdStack wanDevIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack wanConnDevIidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack wanEponLinkIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    SINT32 vlanId;
    SINT32 pbits;
    UBOOL8 isUp;
    UBOOL8 isEponLinkChanged;

    if ((ret = dalEpon_getEponWanIidStatck(&wanDevIidStack)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to getEponWanIidStatck. ret = %d", ret);
        return ret;
    }

    vlanId = info->vlanId;
    pbits= info->pbits;
    isUp = (info->linkStatus == EPON_LINK_STATUS_UP);

	if (info->additionalDataLen > 0)
	{
		if ((ret = cmsDal_processEponLinkAddtionalData((char *)(info + 1))) != CMSRET_SUCCESS)
		{
		   cmsLog_error("Failed to add WAN service for %s, ret=%d", (char *)(info + 1), ret);
		}
	}

    if ((ret = updatePonInterfaceConfig(&wanDevIidStack, isUp)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to updatePonInterfaceConfig. ret = %d", ret);
        return ret;
    }

    while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_CONN_DEVICE,
        &wanDevIidStack, &wanConnDevIidStack, OGF_NO_VALUE_UPDATE, (void **) &wanConnDevObj) == CMSRET_SUCCESS)
    {
        while (cmsObj_getNextInSubTreeFlags(MDMOID_WAN_EPON_LINK_CFG,
            &wanConnDevIidStack, &wanEponLinkIidStack, OGF_NO_VALUE_UPDATE, (void **) &wanEponLinkCfgObj) == CMSRET_SUCCESS)
        {
            if (!cmsUtl_strcmp(wanEponLinkCfgObj->ifName, info->l2Ifname))
            {
                isEponLinkChanged = PON_STATUS_CHANGED(isUp, wanEponLinkCfgObj->linkStatus);
                if(isEponLinkChanged)
                {
                    if ((ret = updateEponLinkConfig(&wanEponLinkIidStack, wanEponLinkCfgObj, isUp)) == CMSRET_SUCCESS)
                    {
                        ret = updatePonWanServiceStatus(&wanConnDevIidStack, vlanId, pbits, isUp);
                    }
                }
            }
            cmsObj_free((void **) &wanEponLinkCfgObj);
        }
        cmsObj_free((void **) &wanConnDevObj);
    }

    return ret;
}

void processEponWanLinkChange_igd(CmsMsgHeader *msg)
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

    cmsLog_debug("l2IfName=%s, linkStatus=%d", info->l2Ifname, info->linkStatus);

    if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not get lock, ret=%d", ret);
        cmsLck_dumpInfo();
        goto out;
    }

    if ((ret = updateEponServiceStatus(info)) != CMSRET_SUCCESS)
    {
        cmsLog_error("updateEponServiceStatus failed, ret=%d", ret);
    }

    cmsLck_releaseLock();

out:
    /* Give eponapp a response after all is done */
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
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

#if defined(DMP_X_BROADCOM_COM_EPONWAN_1) || defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_DEVICE2_OPTICAL_1)
// This is for processing CMS_MSG_WAN_PORT_SET_OPSTATE from wanConf
void processWanPortSetOpstate(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   WanConfPhyOpStateMsgBody *info = (WanConfPhyOpStateMsgBody*)(msg + 1);

   if (msg->dataLength < sizeof(WanConfPhyOpStateMsgBody))
   {
      cmsLog_error("invalid dataLength %u (< %u), WAN port opstate change dropped!",
                   msg->dataLength, (unsigned int)sizeof(WanConfPhyOpStateMsgBody));
      return;
   }

   cmsLog_notice("Entered: opState=%d wanType=%s wanRate=%s ifName=%s",
                 info->opState, info->wanType, info->wanRate, info->ifName);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

#ifdef DMP_DEVICE2_OPTICAL_1
   updateOpticalInterfaceStatus(info->phyType, info->opState,
     info->wanType, info->wanRate, info->ifName);
#else
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
   if (info->phyType == WANCONF_PHY_TYPE_GPON)
   {
       updateGponLinkOpState(info->opState);
   }
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
   if (info->phyType == WANCONF_PHY_TYPE_EPON)
   {
       updateEponLinkOpState(info->opState);
   }
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */
#endif
   cmsLck_releaseLock();
}

#ifdef DMP_DEVICE2_OPTICAL_1
#define matchValue(_buf, _value) \
  !cmsUtl_strncasecmp((const char*)_buf, _value, strlen(_value))

static void convertWanType(char *mdmWanType, char *wanType)
{
   if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_XGPON1))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_XGPON);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_NGPON2))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_NGPON2);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_XGS))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_XGS_PON);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_HSP))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_HSP);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_25GS))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_25GS);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_GPON))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_GPON);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_EPON))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_EPON);
   }
   else if (matchValue(wanType, RDPA_WAN_TYPE_VALUE_GBE))
   {
      cmsUtl_strcpy(mdmWanType, MDMVS_AE);
   }
   else
   {
      cmsLog_error("Unexpected wanType %s, use NONE", wanType);
      cmsUtl_strcpy(mdmWanType, MDMVS_PONTYPE_NONE);
   }
}

static void convertWanRate(char *mdmWanRate, char *wanRate)
{
   if (matchValue(wanRate, RDPA_WAN_RATE_50G RDPA_WAN_RATE_50G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_5050);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_50G RDPA_WAN_RATE_25G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_5025);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_25G RDPA_WAN_RATE_25G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_2525);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_10G RDPA_WAN_RATE_10G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_1010);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_10G RDPA_WAN_RATE_2G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_1025);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_10G RDPA_WAN_RATE_1G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_1001);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_2G RDPA_WAN_RATE_2G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_0202);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_2G RDPA_WAN_RATE_1G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_0201);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_1G RDPA_WAN_RATE_1G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_0101);
   }
   else if (matchValue(wanRate, RDPA_WAN_RATE_2G RDPA_WAN_RATE_1G))
   {
      cmsUtl_strcpy(mdmWanRate, MDMVS_2501);
   }
   else
   {
      cmsLog_error("Unexpected wanRate %s, use Unknown", wanRate);
      cmsUtl_strcpy(mdmWanRate, MDMVS_UNKNOWN);
   }
}

/*
 * Return fixed optical interface name in EPON/GPON case;
 * Return provided ifName in AE case.
 */
static char *getOpticalInterfaceName(WanConfPhyType phyType, char *ifName)
{
   if (phyType == WANCONF_PHY_TYPE_GPON)
   {
      return GPON_WAN_IF_NAME;
   }
   else if (phyType == WANCONF_PHY_TYPE_EPON)
   {
      return EPON_WAN_IF_NAME;
   }
   else if (phyType == WANCONF_PHY_TYPE_AE)
   {
      return ifName ? ifName : "";
   }
   else
   {
      cmsLog_error("Unexpected phyType %d", phyType);
      return NULL_TO_EMPTY_STRING(NULL);
   }
}

/*
 * Update the optical interface status based on physical layer state changes -
 * a physical interface has been newly detected and ready to be provisioned, or
 * a physical interface has been removed.
 *
 * Parameters:
 *   phyType  - Physical layer type (AE, GPON, EPON).
 *   opState  - TRUE if interface is detected, FALSE if removed.
 *   wanType  - WAN type string (only used when opState is TRUE).
 *   wanRate  - WAN rate string (only used when opState is TRUE).
 *   ifName   - Interface name (only used for AE type).
 */
static CmsRet updateOpticalInterfaceStatus(WanConfPhyType phyType, UBOOL8 opState,
  char *wanType, char *wanRate, char *ifName)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;
   OpticalInterfaceObject *optIntfObj = NULL;
   char tmp[BUFLEN_64] = {0};
   char *optIntfName = EPON_WAN_IF_NAME;

   cmsLog_notice("Entered: phyType=%d, opState=%d wanType=%s wanRate=%s ifName=%s",
                phyType, opState, wanType, wanRate, ifName);

   /*
    * Only add Optical Interface object when opState is TRUE. When opState is FALSE,
    * wanType/wanRate may be empty and should not be used to determine optIntfName.
    */
   optIntfName = getOpticalInterfaceName(phyType, ifName);

   if ((opState == TRUE) && !mdm_isOpticalInterfaceObjectExists())
   {
      if (!IS_EMPTY_STRING(optIntfName))
      {
         cmsLog_debug("add opticalinterface name=%s", optIntfName);
         if ((ret = mdm_addOpticalInterfaceObject(optIntfName)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to add EPON/GPON/AE optical interface %s, ret=%d",
                        optIntfName, ret);
            return ret;
         }
      }
   }

   /*
    * Even though Device.Optical.Interface is multi-instance in the TR181
    * data-model, by our design, there is at most one instance.
    */
   ret = cmsObj_getNext(MDMOID_OPTICAL_INTERFACE,
                        &optIntfIid, (void**)&optIntfObj);
   if (ret == CMSRET_SUCCESS)
   {
      cmsLog_debug("Found existing: name=%s wanType=%s",
                   optIntfObj->name,
                   optIntfObj->X_BROADCOM_COM_PonType);

      if (opState == TRUE)
      {
         /* An optical interface has been newly detected and ready to be provisioned. */

         if (!IS_EMPTY_STRING(optIntfName))
         {
            CMSMEM_REPLACE_STRING(optIntfObj->name, optIntfName);
         }

         if (!IS_EMPTY_STRING(wanType))
         {
            convertWanType(tmp, wanType);
            /* Note: X_BROADCOM_COM_PonType is reused to keep AE wanType. */
            CMSMEM_REPLACE_STRING(optIntfObj->X_BROADCOM_COM_PonType, tmp);
         }

         if (!IS_EMPTY_STRING(wanRate))
         {
            convertWanRate(tmp, wanRate);
            /* Note: X_BROADCOM_COM_PonRate is reused to keep AE wanRate. */
            CMSMEM_REPLACE_STRING(optIntfObj->X_BROADCOM_COM_PonRate, tmp);
         }

         /*
          * MDMVS_DORMANT indicates that interface is waiting for
          * OAM or OMCI provisioning before it can transmit and
          * receive network traffic.
          */
         if (cmsUtl_strcmp(optIntfObj->status, MDMVS_DORMANT))
         {
            CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_DORMANT);
         }
      }
      else
      {
         /* An optical interface has been removed. */

         CMSMEM_FREE_BUF_AND_NULL_PTR(optIntfObj->name);
         CMSMEM_REPLACE_STRING(optIntfObj->X_BROADCOM_COM_PonType, MDMVS_PONTYPE_NONE);
         CMSMEM_REPLACE_STRING(optIntfObj->X_BROADCOM_COM_PonRate, MDMVS_UNKNOWN);
         if (cmsUtl_strcmp(optIntfObj->status, MDMVS_NOTPRESENT))
         {
            CMSMEM_REPLACE_STRING(optIntfObj->status, MDMVS_NOTPRESENT);
         }
      }

      bcmuLog_knotice("Update Optical/XPON/AE Interface: %s status=%s pontype=%s",
                    optIntfObj->name,
                    optIntfObj->status,
                    optIntfObj->X_BROADCOM_COM_PonType);
      ret = cmsObj_set(optIntfObj, &optIntfIid);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set OpticalInterfaceObject. ret=%d", ret);
      }

      cmsObj_free((void **)&optIntfObj);
   }

   return ret;
}
#else /* DMP_DEVICE2_OPTICAL_1 */
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
static CmsRet updateGponLinkOpState(UBOOL8 opState)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   InstanceIdStack gponWanIid = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack gponLinkIid = EMPTY_INSTANCE_ID_STACK;
   WanGponLinkCfgObject *gponLinkCfg = NULL;
   UBOOL8 found = FALSE;

   if (dalGpon_getGponWanIidStatck(&gponWanIid) != CMSRET_SUCCESS)
   {
      cmsLog_error("dalGpon_getGponWanIidStatck() failed.");
      return ret;
   }

   while (found == FALSE &&
     cmsObj_getNextInSubTree(MDMOID_WAN_GPON_LINK_CFG, &gponWanIid,
     &gponLinkIid, (void**)&gponLinkCfg) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strstr(gponLinkCfg->ifName, GPON_IFC_STR) != NULL)
      {
         found = TRUE;
         gponLinkCfg->phyDetected = opState;
         ret = cmsObj_set(gponLinkCfg, &gponLinkIid);
         if (ret != CMSRET_SUCCESS)
             cmsLog_error("Failed to set GponLinkCfgObject. ret=%d", ret);

         cmsObj_free((void **)&gponLinkCfg);
         break;
      }
      cmsObj_free((void **)&gponLinkCfg);
   }

   return ret;
}
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
static CmsRet updateEponLinkOpState(UBOOL8 opState)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   InstanceIdStack eponWanIid = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack eponLinkIid = EMPTY_INSTANCE_ID_STACK;
   WanEponLinkCfgObject *eponLinkCfg = NULL;
   UBOOL8 found = FALSE;

   if (dalEpon_getEponWanIidStatck(&eponWanIid) != CMSRET_SUCCESS)
   {
      cmsLog_error("dalEpon_getEponWanIidStatck() failed.");
      return ret;
   }

   while (found == FALSE &&
     cmsObj_getNextInSubTree(MDMOID_WAN_EPON_LINK_CFG, &eponWanIid,
     &eponLinkIid, (void**)&eponLinkCfg) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strstr(eponLinkCfg->ifName, EPON_IFC_STR) != NULL)
      {
         found = TRUE;
         eponLinkCfg->phyDetected = opState;
         ret = cmsObj_set(eponLinkCfg, &eponLinkIid);
         if (ret != CMSRET_SUCCESS)
             cmsLog_error("Failed to set EponLinkCfgObject. ret=%d", ret);

         cmsObj_free((void **)&eponLinkCfg);
         break;
      }
      cmsObj_free((void **)&eponLinkCfg);
   }

   return ret;
}
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */
#endif /* DMP_DEVICE2_OPTICAL_1 */

#endif /* defined(DMP_X_BROADCOM_COM_EPONWAN_1) || defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_DEVICE2_OPTICAL_1) */
