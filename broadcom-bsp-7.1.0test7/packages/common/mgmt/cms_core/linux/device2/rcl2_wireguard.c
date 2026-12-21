/***********************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE
    OF ANY LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifdef SUPPORT_WIREGUARD

#include "cms_util.h"
#include "cms_mdm.h"
#include "rcl.h"
#include "rut2_util.h"
#include "rut2_wireguard.h"
#include "rut_util.h"


/*
 * rcl_dev2WireGuardObject
 *
 * Root singleton object Device.Routing.WireGuard.
 * No active work needed here; InterfaceNumberOfEntries is maintained
 * automatically by rcl_dev2WireGuardInterfaceObject.
 */
CmsRet rcl_dev2WireGuardObject(_Dev2WireGuardObject *newObj __attribute__((unused)),
                const _Dev2WireGuardObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   cmsLog_debug("Enter");
   return CMSRET_SUCCESS;
}


/*
 * rcl_dev2WireGuardInterfaceObject
 *
 * Called when a WireGuard Interface.{i}. instance is created, modified
 * or deleted.  Maintains InterfaceNumberOfEntries in the parent object
 * and calls the RUT layer to bring up/down the Linux WireGuard interface.
 */
CmsRet rcl_dev2WireGuardInterfaceObject(_Dev2WireGuardInterfaceObject *newObj,
                const _Dev2WireGuardInterfaceObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("Enter");

   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumWireGuardIntf_dev2(iidStack, 1);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumWireGuardIntf_dev2(iidStack, -1);
      if (currObj->name)
      {
         rutWireGuard_removeConfFile(currObj->name);
         /*
          * Last-peer delete already ran rutWireGuard_stopInterface() (0-peer
          * enable path). Skip a second teardown when the netdev is gone.
          */
         if (rutWireGuard_ifacePresent(currObj->name))
            rutWireGuard_stopInterface(currObj->name);
      }
      return ret;
   }

   if (newObj != NULL)
   {
      if (newObj->enable)
      {
         if (IS_EMPTY_STRING(newObj->name))
         {
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_ERROR,
                                        mdmLibCtx.allocFlags);
            cmsLog_error("Cannot enable WireGuard interface without name.");
            return CMSRET_INVALID_ARGUMENTS;
         }

         if (IS_EMPTY_STRING(newObj->privateKey))
         {
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_ERROR,
                                        mdmLibCtx.allocFlags);
            cmsLog_error("Cannot enable WireGuard interface without privateKey.");
            return CMSRET_INVALID_ARGUMENTS;
         }
      }

      /* Write conf before startInterface so `wg setconf` works even if bring-up fails */
      if (!IS_EMPTY_STRING(newObj->name) &&
          !IS_EMPTY_STRING(newObj->privateKey))
      {
         (void)rutWireGuard_writeConfFile(iidStack);
      }

      if (newObj->enable)
      {
         /*
          * Deleting the last Peer runs rutUtil_modifyNumWireGuardIntfPeer_dev2(),
          * which cmsObj_set()s this Interface and re-enters this RCL while
          * enable is still TRUE but peerNumberOfEntries is already 0.
          * writeConfFile() then emits no [Peer] section; wg setconf would fail.
          * Tear down the netdev and skip start until a peer exists again.
          */
         if (newObj->peerNumberOfEntries == 0)
         {
            cmsLog_debug("WireGuard %s: enable but no peers; skip start",
                         newObj->name);
            if (!IS_EMPTY_STRING(newObj->name))
               rutWireGuard_stopInterface(newObj->name);
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_DOWN,
                                        mdmLibCtx.allocFlags);
            return CMSRET_SUCCESS;
         }

         ret = rutWireGuard_startInterface(newObj);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("rutWireGuard_startInterface failed, ret=%d", ret);
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_ERROR,
                                        mdmLibCtx.allocFlags);
            return ret;
         }

         CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_UP,
                                     mdmLibCtx.allocFlags);
      }
      else
      {
         /* Avoid redundant stop when already DOWN (e.g. enable=false re-commit). */
         if (!IS_EMPTY_STRING(newObj->name) &&
             (IS_EMPTY_STRING(newObj->status) ||
              cmsUtl_strcmp(newObj->status, MDMVS_DOWN) != 0))
            rutWireGuard_stopInterface(newObj->name);

         CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_DOWN,
                                     mdmLibCtx.allocFlags);
      }
   }

   return ret;
}


/*
 * rcl_dev2WireGuardInterfacePeerObject
 *
 * Called when a Peer.{i}. instance is created, modified or deleted.
 * Maintains PeerNumberOfEntries in the parent Interface object.
 */
CmsRet rcl_dev2WireGuardInterfacePeerObject(
                _Dev2WireGuardInterfacePeerObject *newObj,
                const _Dev2WireGuardInterfacePeerObject *currObj __attribute__((unused)),
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   cmsLog_debug("Enter");

   if (ADD_NEW(newObj, currObj))
   {
      rutUtil_modifyNumWireGuardIntfPeer_dev2(iidStack, 1);
   }
   else if (DELETE_EXISTING(newObj, currObj))
   {
      rutUtil_modifyNumWireGuardIntfPeer_dev2(iidStack, -1);
   }

   /* Regenerate parent interface .conf when any peer row changes */
   {
      InstanceIdStack intfStack = *iidStack;
      if (intfStack.currentDepth >= 2)
      {
         POP_INSTANCE_ID(&intfStack);
         (void)rutWireGuard_writeConfFile(&intfStack);
      }
   }

   return CMSRET_SUCCESS;
}

#endif /* SUPPORT_WIREGUARD */
