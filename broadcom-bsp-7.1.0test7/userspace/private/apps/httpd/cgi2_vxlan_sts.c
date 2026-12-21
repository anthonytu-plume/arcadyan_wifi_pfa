/***********************************************************************
 *
 *  Copyright (c) 2021  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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
#ifdef SUPPORT_VXLAN_TUNNEL_TR181

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

#include "cms_dal.h"
#include "cms_util.h"


/*  for VxLan statistics */
void cgiGetStsVxLan(int argc __attribute__((unused)), char **argv __attribute__((unused)), char *varValue)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackChild = EMPTY_INSTANCE_ID_STACK;
   Dev2VxlanTunnelStatsObject *tunnelStatsObj=NULL;
   Dev2VxlanTunnelObject *tunnelObj = NULL;
   Dev2VxlanTunnelInterfaceStatsObject *tunnelIfStatsObj=NULL;
   Dev2VxlanTunnelInterfaceObject *tunnelIfObj = NULL;
   char *p = varValue;
   UBOOL8 found = FALSE;

   while (cmsObj_getNext(MDMOID_DEV2_VXLAN_TUNNEL, &iidStack, (void **) &tunnelObj) == CMSRET_SUCCESS)
   {
      if (cmsObj_get(MDMOID_DEV2_VXLAN_TUNNEL_STATS, &iidStack, 0, (void **) &tunnelStatsObj) == CMSRET_SUCCESS)
      {
         p += sprintf(p, "  <tr>\n");
         p += sprintf(p, "     <td class='hd'>%s</td>\n", tunnelObj->alias);
         p += sprintf(p, "     <td>%llu</td>\n", (long long unsigned int) tunnelStatsObj->bytesReceived);
         p += sprintf(p, "     <td>%llu</td>\n", (long long unsigned int) tunnelStatsObj->packetsReceived);
         p += sprintf(p, "     <td>%u</td>\n", tunnelStatsObj->errorsReceived);
         p += sprintf(p, "     <td>%llu</td>\n", (long long unsigned int) tunnelStatsObj->bytesSent);
         p += sprintf(p, "     <td>%llu</td>\n", (long long unsigned int) tunnelStatsObj->packetsSent);
         p += sprintf(p, "     <td>%u</td>\n", tunnelStatsObj->errorsSent);
         p += sprintf(p, "     <td>%u</td>\n", tunnelStatsObj->keepAliveSent);
         p += sprintf(p, "     <td>%u</td>\n", tunnelStatsObj->keepAliveReceived);

         cmsObj_free((void **) &tunnelStatsObj);
      }

      found = FALSE;
      while (cmsObj_getNextInSubTree(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE, &iidStack, &iidStackChild,
                 (void **)&tunnelIfObj) == CMSRET_SUCCESS)
      {
         if (cmsObj_get(MDMOID_DEV2_VXLAN_TUNNEL_INTERFACE_STATS, &iidStackChild, 0, (void **) &tunnelIfStatsObj) == CMSRET_SUCCESS)
         {
            if (found)
            {
               p += sprintf(p, "  <tr>\n");
               p += sprintf(p, "     <td class='hd' colspan='9'/td>\n");
            }
            p += sprintf(p, "    <td class='hd'>%s</td>\n", tunnelIfObj->name);
            p += sprintf(p, "    <td>%llu</td>\n", (long long unsigned int) tunnelIfStatsObj->bytesReceived);
            p += sprintf(p, "    <td>%llu</td>\n", (long long unsigned int) tunnelIfStatsObj->packetsReceived);
            p += sprintf(p, "    <td>%u</td>\n", tunnelIfStatsObj->errorsReceived);
            p += sprintf(p, "    <td>%llu</td>\n", (long long unsigned int) tunnelIfStatsObj->bytesSent);
            p += sprintf(p, "    <td>%llu</td>\n", (long long unsigned int) tunnelIfStatsObj->packetsSent);
            p += sprintf(p, "    <td>%u</td>\n", tunnelIfStatsObj->errorsSent);
            p += sprintf(p, "  </tr>\n");
            cmsObj_free((void **) &tunnelIfStatsObj);
            found = TRUE;
         }
         cmsObj_free((void **) &tunnelIfObj);

         if (!found)
         {
            p += sprintf(p, "    <td class='hd' colspan='7'/td>\n");
            p += sprintf(p, "  </tr>\n");
         }
      }
      cmsObj_free((void **) &tunnelObj);
   }

   *p = 0;

   return;
}

#endif /* SUPPORT_VXLAN_TUNNEL_TR181 */

