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

#include <stdio.h>
#include <stdlib.h>

#include "cms_core.h"   /* mdmLibCtx, MDMVS_* via mdm_validstrings.h */
#include "cms_util.h"   /* IS_EMPTY_STRING, CMSMEM_REPLACE_STRING_FLAGS, cmsUtl_strcmp */
#include "stl.h"


/* Linux IFF_UP (linux/if.h); keep local to avoid include ordering issues */
#ifndef WG_IFF_UP
#define WG_IFF_UP  0x1
#endif


/*
 * Read operational state from /sys/class/net/<ifname>/flags (hex, e.g. "0x1003\n").
 *
 * - fopen fails (no file)     -> Down (interface not present)
 * - !(flags & IFF_UP)         -> Down (present but not admin-up)
 * - (flags & IFF_UP)          -> Up
 */
static const char *wgGetIfStatusFromSysfs(const char *ifname)
{
   char path[96];
   char buf[32];
   FILE *fp;
   unsigned long flags;

   if (IS_EMPTY_STRING(ifname))
      return MDMVS_DOWN;

   (void)snprintf(path, sizeof(path), "/sys/class/net/%s/flags", ifname);
   fp = fopen(path, "r");
   if (fp == NULL)
      return MDMVS_DOWN;

   if (fgets(buf, (int)sizeof(buf), fp) == NULL)
   {
      (void)fclose(fp);
      return MDMVS_DOWN;
   }
   (void)fclose(fp);

   flags = strtoul(buf, NULL, 16);
   if ((flags & WG_IFF_UP) != 0)
      return MDMVS_UP;

   return MDMVS_DOWN;
}


/*
 * stl_dev2WireGuardObject
 *
 * Root singleton; InterfaceNumberOfEntries is maintained by RCL.
 */
CmsRet stl_dev2WireGuardObject(_Dev2WireGuardObject *obj __attribute__((unused)),
                                const InstanceIdStack *iidStack __attribute__((unused)))
{
   cmsLog_debug("Enter");
   return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}


/*
 * stl_dev2WireGuardInterfaceObject
 *
 * Refresh Status from sysfs on each MDM read (e.g. CGI list page fillWgInfo).
 */
CmsRet stl_dev2WireGuardInterfaceObject(_Dev2WireGuardInterfaceObject *obj,
                const InstanceIdStack *iidStack __attribute__((unused)))
{
   const char *liveStatus;

   if (obj == NULL)
      return CMSRET_SUCCESS_OBJECT_UNCHANGED;

   liveStatus = wgGetIfStatusFromSysfs(obj->name);
   if (cmsUtl_strcmp(obj->status, liveStatus) != 0)
   {
      CMSMEM_REPLACE_STRING_FLAGS(obj->status, liveStatus, mdmLibCtx.allocFlags);
      return CMSRET_SUCCESS;
   }

   return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}


/*
 * stl_dev2WireGuardInterfacePeerObject
 */
CmsRet stl_dev2WireGuardInterfacePeerObject(
                _Dev2WireGuardInterfacePeerObject *obj __attribute__((unused)),
                const InstanceIdStack *iidStack __attribute__((unused)))
{
   cmsLog_debug("Enter");
   return CMSRET_SUCCESS_OBJECT_UNCHANGED;
}

#endif /* SUPPORT_WIREGUARD */
