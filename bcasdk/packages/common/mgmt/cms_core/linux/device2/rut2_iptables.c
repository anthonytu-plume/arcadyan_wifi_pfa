/*
#
#  Copyright 2013, Broadcom Corporation
#
# <:label-BRCM:2013:proprietary:standard
# 
#  This program is the proprietary software of Broadcom and/or its
#  licensors, and may only be used, duplicated, modified or distributed pursuant
#  to the terms and conditions of a separate, written license agreement executed
#  between you and Broadcom (an "Authorized License").  Except as set forth in
#  an Authorized License, Broadcom grants no license (express or implied), right
#  to use, or waiver of any kind with respect to the Software, and Broadcom
#  expressly reserves all rights in and to the Software and all intellectual
#  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
#  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
#  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
# 
#  Except as expressly set forth in the Authorized License,
# 
#  1. This program, including its structure, sequence and organization,
#     constitutes the valuable trade secrets of Broadcom, and you shall use
#     all reasonable efforts to protect the confidentiality thereof, and to
#     use this information only in connection with your use of Broadcom
#     integrated circuit products.
# 
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#     PERFORMANCE OF THE SOFTWARE.
# 
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#     LIMITED REMEDY.
# :>
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>
#include <net/route.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/utsname.h>

#include "cms_core.h"
#include "cms_util.h"
#include "cms_qdm.h"
#include "rcl.h"
#include "genutil_validate.h"
#include "rut_util.h"
#include "rut_iptables.h"
#include "rut2_bridging.h"
#include "rut_nftables.h"
#include "rut_lan.h"
#include "rut_upnp.h"
#include "rut_network.h"
#include "rut_virtualserver.h"
#include "rut_pmap.h"
#include "rut_wan.h"
#include "rut_ipsec.h"

#ifdef DMP_DEVICE2_BASELINE_1

#ifdef DMP_DEVICE2_NAT_1

extern UBOOL8 isModuleInserted(char *moduleName);

typedef struct
{
    const char*         name;
	const unsigned int  protocol;
	const unsigned int  localPort;
	const unsigned int  redirectPort;
}RedirectVirtualServerEntry;

#define REDIRECT_TCP 1
#define REDIRECT_UDP 2

const RedirectVirtualServerEntry localPortChecklist[] =
{
 	{"Web"   ,REDIRECT_TCP ,WEB_SERVER_PORT_80    ,WEB_SERVER_PORT_8080    },
#ifdef SUPPORT_FTPD
 	{"FTP"   ,REDIRECT_TCP ,FTP_SERVER_PORT_21    ,FTP_SERVER_PORT_2121    },
#endif 	
#ifdef SUPPORT_SNMP
 	{"SNMP" ,REDIRECT_UDP ,SNMP_AGENT_PORT_161   ,SNMP_AGENT_PORT_16116   },
#endif 	
#ifdef SUPPORT_SSHD
 	{"SSH"   ,REDIRECT_TCP ,SSH_SERVER_PORT_22    ,SSH_SERVER_PORT_2222    },
#endif 	
#ifdef SUPPORT_TELNETD 	 	
 	{"TELNET",REDIRECT_TCP ,TELNET_SERVER_PORT_23 ,TELNET_SERVER_PORT_2323 },
#endif
#ifdef SUPPORT_TFTPD
 	{"TFTP"  ,REDIRECT_UDP ,TFTP_SERVER_PORT_69   ,TFTP_SERVER_PORT_6969   },
#endif 	
	{NULL    ,0      ,0                     ,0                  	 },     //Keep on last one 
};

void rutIpt_insertPortTriggeringModules_dev2(void)
{
   struct utsname kernel;
   char cmd[128];

   if (!isModuleInserted("nf_nat_pt")) {
      insertModuleByName("nf_nat");

      if(uname(&kernel) < 0) {
         cmsLog_error("Fail to insert nf_nat_pt.ko - uname() error\n");
         return;
      }
      snprintf(cmd, sizeof(cmd), "insmod /lib/modules/%s/bcmkernel/net/netfilter/nf_nat_pt.ko ", kernel.release);
      rut_doSystemAction("rut", cmd);
   }
}

#endif /* DMP_DEVICE2_NAT_1 */

#ifndef SUPPORT_NF_TABLES
static void parseFirewallExceptionObject_dev2(const void *voidObj, char *src, char *dst, char *sport, char *dport, char *protocol, UBOOL8 *tcpOrUdp,char *target)
{
   const _Dev2FirewallExceptionRuleObject *obj = (_Dev2FirewallExceptionRuleObject *) voidObj;

   /* source address/mask */
   if ( cmsUtl_strcmp(obj->sourceIPAddress, "\0") != 0 ) 
   {
      if (strchr(obj->sourceIPAddress, ':') == NULL)
      {
         /* IPv4 address */
         if ( cmsUtl_strcmp(obj->sourceNetMask, "\0") != 0 )
            snprintf(src, BUFLEN_64, "-s %s/%d", obj->sourceIPAddress, cmsNet_getLeftMostOneBitsInMask(obj->sourceNetMask));
         else
            snprintf(src, BUFLEN_64, "-s %s", obj->sourceIPAddress);
      }
      else
      {
         /* IPv6 address */
         snprintf(src, BUFLEN_64, "-s %s", obj->sourceIPAddress);
      }
   }
   
   /* source port */
   if ( obj->sourcePortStart != 0)
   {
      if ( obj->sourcePortEnd != 0)
      {
         snprintf(sport, BUFLEN_40, "--sport %d:%d", obj->sourcePortStart, obj->sourcePortEnd);
      }
      else
      {
         snprintf(sport, BUFLEN_40, "--sport %d", obj->sourcePortStart);
      }
   }
   
   /* destination address/mask */
   if ( cmsUtl_strcmp(obj->destinationIPAddress, "\0") != 0 ) 
   {
      if (strchr(obj->destinationIPAddress, ':') == NULL)
      {
         /* IPv4 address */
         if ( cmsUtl_strcmp(obj->destinationNetMask, "\0") != 0 )
            snprintf(dst, BUFLEN_64, "-d %s/%d", obj->destinationIPAddress, cmsNet_getLeftMostOneBitsInMask(obj->destinationNetMask));
         else
            snprintf(dst, BUFLEN_64, "-d %s", obj->destinationIPAddress);
      }
      else
      {
         /* IPv6 address */
         snprintf(dst, BUFLEN_64, "-d %s", obj->destinationIPAddress);
      }
   }
   
   /* destination port */
   if ( obj->destinationPortStart != 0)
   {
      if ( obj->destinationPortEnd != 0)
      {
         snprintf(dport, BUFLEN_40, "--dport %d:%d", obj->destinationPortStart, obj->destinationPortEnd);
      }
      else
      {
         snprintf(dport, BUFLEN_40, "--dport %d", obj->destinationPortStart);
      }
   }
   
   /* protocol */
   if ( cmsUtl_strcmp(obj->protocol, MDMVS_TCP) == 0 ) 
   {
      snprintf(protocol, BUFLEN_32, "-p tcp");
   }
   else if ( cmsUtl_strcmp(obj->protocol, MDMVS_UDP) == 0 ) 
   {
      snprintf(protocol, BUFLEN_32, "-p udp");
   }
   else if ( cmsUtl_strcmp(obj->protocol, MDMVS_TCP_OR_UDP) == 0 ) 
   {
      *tcpOrUdp = TRUE;
   }
   else if ( cmsUtl_strcmp(obj->protocol, MDMVS_ICMP) == 0 ) 
   {
      snprintf(protocol, BUFLEN_32, "-p icmp");
   }
   else if ( cmsUtl_strcmp(obj->protocol, MDMVS_ICMPV6) == 0 ) 
   {
      snprintf(protocol, BUFLEN_32, "-p icmpv6");
   }
   else
   {
      // None
      protocol[0] = '\0';
   }

   /* Target */
   if ( cmsUtl_strcmp(obj->target, MDMVS_ACCEPT) == 0 ) 
   {
      snprintf(target, BUFLEN_32, "-j ACCEPT");
   }
   else
   {
	   snprintf(target, BUFLEN_32, "-j DROP");
   }

   return;
}


CmsRet rutIpt_ipFilterInRunIptables_dev2(char *ipver, char action, const char *ifName, char *protocol, char *src, char *sport, char *dst, char *dport,char *target);

extern void insertModuleByName(char *moduleName);

void rutIpt_doFirewallExceptionRule_dev2(const _Dev2FirewallExceptionRuleObject *InObj, const char *ifName, UBOOL8 add)
{
   char src[BUFLEN_64], dst[BUFLEN_64];
   char sport[BUFLEN_40], dport[BUFLEN_40], protocol[BUFLEN_32],target[BUFLEN_32];
   char action;
   char *ipver;
   UBOOL8 tcpOrUdp = FALSE;

   if (IS_EMPTY_STRING(ifName))
   {
       return;
   }
   src[0] = dst[0] = sport[0] = dport[0] = protocol[0] = target[0] = '\0';
   
   insertModuleByName("iptable_filter");
#ifdef DMP_X_BROADCOM_COM_IPV6_1 /* aka SUPPORT_IPV6 */
   insertModuleByName("ip6table_filter");
#endif

   ipver = (InObj)->IPVersion;

   /* action */
   if (!add) 
   {
	   action = 'D';      
   }else
   {
	   action = (cmsUtl_strcmp(InObj->target, MDMVS_ACCEPT) == 0 ) ? 'I' : 'A';
   }

   parseFirewallExceptionObject_dev2(InObj, src, dst, sport, dport, protocol, &tcpOrUdp, target);
   
   /* Delete rule first for avoid duplicate rule add */

   if (tcpOrUdp)
   {
      rutIpt_ipFilterInRunIptables_dev2(ipver, 'D', ifName, "-p tcp", src, sport, dst, dport,target);
	  if(action != 'D')
         rutIpt_ipFilterInRunIptables_dev2(ipver, action, ifName, "-p tcp", src, sport, dst, dport,target);
	  
      rutIpt_ipFilterInRunIptables_dev2(ipver, 'D', ifName, "-p udp", src, sport, dst, dport,target);	  
	  if(action != 'D')
         rutIpt_ipFilterInRunIptables_dev2(ipver, action, ifName, "-p udp", src, sport, dst, dport,target);
   }
   else
   {
      rutIpt_ipFilterInRunIptables_dev2(ipver, 'D', ifName, protocol, src, sport, dst, dport,target);
	  if(action != 'D')
         rutIpt_ipFilterInRunIptables_dev2(ipver, action, ifName, protocol, src, sport, dst, dport,target);
   }
}


CmsRet rutIpt_ipFilterInRunIptables_dev2(char *ipver, char action, const char *ifName, char *protocol, char *src, char *sport, char *dst, char *dport,char *target)
{
   char cmd[BUFLEN_256];
   char ipt[BUFLEN_16];

   /*
    * Use genutil_validateShellSafeRelaxed for all fields (including ifName)
    * because interface names can contain wildcards (e.g., 'ppp+') or other
    * special characters that would fail stricter validation.
    */
   if (!genutil_validateShellSafeRelaxed(src) || !genutil_validateShellSafeRelaxed(dst) ||
       !genutil_validateShellSafeRelaxed(sport) || !genutil_validateShellSafeRelaxed(dport) ||
       !genutil_validateShellSafeRelaxed(protocol) || !genutil_validateShellSafeRelaxed(ifName))
   {
      cmsLog_error("rutIpt_ipFilterInRunIptables_dev2: unsafe characters in firewall rule fields, rejecting");
      return CMSRET_INTERNAL_ERROR;
   }

   snprintf(ipt, sizeof(ipt), "%s -w", (atoi(ipver) == 4)? "iptables" : "ip6tables");

   /* Add rule to FORWARD chain for routing and NAT traffic */	 
   snprintf(cmd, sizeof(cmd), "%s -w -%c FORWARD -i %s %s %s %s %s %s %s", ipt, action, ifName, protocol, src, sport, dst, dport,target);

   /* For deletion, the rule might not be there, add redirect to null to
   * avoid console "Bad rule..." display
   */
   if (action == 'D')
   {
      cmsUtl_strncat(cmd, BUFLEN_256, " 2>/dev/null");
   }
   rut_doSystemAction("rutIpt_ipFilterInRunIptables_dev2", cmd);

   /*
    * INPUT chain rule logic:
    *   ACCEPT rules: always add to INPUT — traffic destined for the CPE itself must be allowed.
    *   DROP rules on LAN bridges (e.g. br0): add to FORWARD only, NOT INPUT.
    *     Reason: a "block outgoing to WAN" rule on a LAN bridge should not prevent
    *     the user from reaching CPE-local services (e.g. the web UI) on the same bridge.
    *   DROP rules on non-bridge WAN interfaces (e.g. eth0, ppp0) or WiFi WAN proxy bridges
    *     (detected by rutBridge_isProxyBridge_dev2(), may have any br* name): add to BOTH
    *     FORWARD and INPUT.
    */

   if (
           (cmsUtl_strcmp(target, "-j ACCEPT") == 0)
        || ((cmsUtl_strcmp(target, "-j ACCEPT") != 0) && (cmsUtl_strstr(ifName, "br") == NULL || rutBridge_isProxyBridge_dev2(ifName)))
      )
   {
      snprintf(cmd, sizeof(cmd), "%s -w -%c INPUT -i %s %s %s %s %s %s %s", ipt, action, ifName, protocol, src, sport, dst, dport,target);
      if (action == 'D')
      {
         cmsUtl_strncat(cmd, BUFLEN_256, " 2>/dev/null");
      }      
      rut_doSystemAction("rutIpt_ipFilterInRunIptables_dev2", cmd);
   }

   return CMSRET_SUCCESS;
}
#endif // SUPPORT_NF_TABLES

CmsRet rutIpt_GetfwExceptionbyFullPath_dev2(char *ipIntfFullPath,Dev2FirewallExceptionObject **fwExObj,InstanceIdStack *iidStack)
{
      int found = FALSE;
      CmsRet ret = CMSRET_INTERNAL_ERROR;

      cmsLog_debug("entered, ipIntfFullPath=%s", ipIntfFullPath);
      INIT_INSTANCE_ID_STACK(iidStack);
      while (!found && cmsObj_getNext(MDMOID_DEV2_FIREWALL_EXCEPTION, iidStack, (void **) fwExObj) == CMSRET_SUCCESS)
      {
            if (cmsUtl_strcmp((*fwExObj)->IPInterface, ipIntfFullPath) == 0 )
            {
                  found=TRUE;
                  ret = CMSRET_SUCCESS;
                  break;
            }
            cmsObj_free((void **)fwExObj);
      }
 
      return ret;
 }


CmsRet rutIpt_AddfwExceptionforIPDevice_dev2(char *ipIntfFullPath)
{
   Dev2FirewallExceptionObject *fwExObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   int found = FALSE;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("entered, ipIntfFullPath=%s", ipIntfFullPath);

   if(rutIpt_GetfwExceptionbyFullPath_dev2(ipIntfFullPath, &fwExObj, &iidStack) == CMSRET_SUCCESS)
   {
      found = TRUE;		
      cmsObj_free((void **)&fwExObj);
   }

   if(!found)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      ret = cmsObj_addInstance(MDMOID_DEV2_FIREWALL_EXCEPTION,&iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Could not add MDMOID_DEV2_FIREWALL_EXCEPTION instance, ret=%d", ret);
         return ret;
      }  
      
      if ((ret = cmsObj_get(MDMOID_DEV2_FIREWALL_EXCEPTION, &iidStack, 0, (void **) &fwExObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to add Dev2FirewallExceptionObject on %s, ret = %d", ipIntfFullPath,ret);
         cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_EXCEPTION, &iidStack);
         return ret;
      }

      CMSMEM_REPLACE_STRING_FLAGS(fwExObj->IPInterface, ipIntfFullPath, mdmLibCtx.allocFlags);

      ret = cmsObj_set((void *)fwExObj,&iidStack);
      cmsObj_free((void **)&fwExObj);
   }
   else
   {
      cmsLog_notice("Duplicate to add Dev2FirewallExceptionObject on %s, ret = %d", ipIntfFullPath,ret);
   }

   cmsLog_debug("Exit. ret %d", ret);
   
   return ret;
}

CmsRet rutIpt_RemovefwExceptionforIPDevice_dev2(char *ipIntfFullPath)
{
   _Dev2FirewallExceptionObject *fwExObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   int found = FALSE;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("entered, ipIntfFullPath=%s", ipIntfFullPath);
   
   /* This firewall rule is only for device 2 data model */
   if (!cmsMdm_isDataModelDevice2())
   {
      cmsLog_notice("Not for hybrid data model");
      return ret;
   }

   if(rutIpt_GetfwExceptionbyFullPath_dev2(ipIntfFullPath, &fwExObj, &iidStack) == CMSRET_SUCCESS)
   {
   	  found = TRUE;		
   	  cmsObj_free((void **)&fwExObj);        
   }

   if(found)
   {
      if((ret = cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_EXCEPTION,&iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to del Dev2FirewallExceptionObject, ret = %d", ret);
         return ret;
      }
   }

   return ret;
}

CmsRet rutIpt_RemovefwExceptionRule_dev2(char *ipIntfFullPath,char *target)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack parentIid = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallExceptionObject *fwExObj=NULL;	
   Dev2FirewallExceptionRuleObject *obj=NULL;
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found=FALSE;

   /* This firewall rule is only for device 2 data model */
   if (!cmsMdm_isDataModelDevice2())
   {
      cmsLog_notice("Not for hybrid data model");
      return ret;
   }
   
   cmsLog_debug("entered, ipIntfFullPath=%s", ipIntfFullPath);
		 
   INIT_INSTANCE_ID_STACK(&parentIid);
   while (!found && cmsObj_getNext(MDMOID_DEV2_FIREWALL_EXCEPTION, &parentIid, (void **) &fwExObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(fwExObj->IPInterface, ipIntfFullPath) == 0 )
      {
         found=TRUE;
         ret = CMSRET_SUCCESS;		   
         break;
      }
      cmsObj_free((void **)&fwExObj);
   }

   if(found)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      while  ((ret = cmsObj_getNextInSubTree
      (MDMOID_DEV2_FIREWALL_EXCEPTION_RULE, &parentIid ,&iidStack, (void **)&obj)) == CMSRET_SUCCESS)
      {
         /* Target */
         if ( cmsUtl_strcmp(obj->target, target) == 0 ) 
         {
				
            if((ret = cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_EXCEPTION_RULE,&iidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to del Dev2FirewallExceptionObject, ret = %d", ret);
            }else{
               INIT_INSTANCE_ID_STACK(&iidStack);
            }
         }
         cmsObj_free((void **)&obj);			
      }

      ret = CMSRET_SUCCESS;	   
      cmsObj_free((void **)&fwExObj);
    }
	
    return ret;   
}


void rutIpt_initFirewallExceptions_dev2(const char *ifName) 
{
   char *ipIntfFullPath=NULL;
   Dev2FirewallExceptionObject *fwExObj=NULL;
   Dev2FirewallExceptionRuleObject *fwExRuleObj=NULL;   	
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStack1 = EMPTY_INSTANCE_ID_STACK;   
   int found = FALSE;
   CmsRet ret;

   cmsLog_debug("entered, ifName=%s", ifName);

   if (IS_EMPTY_STRING(ifName))
   {
       return;
   }
   ret = qdmIntf_intfnameToFullPathLocked_dev2(ifName,FALSE,&ipIntfFullPath);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not convert %s to fullpath, ret=%d", ifName, ret);
   }
   else
   {
      while (!found &&
             cmsObj_getNext(MDMOID_DEV2_FIREWALL_EXCEPTION, &iidStack,
                            (void **) &fwExObj) == CMSRET_SUCCESS)
      {
          if (cmsUtl_strcmp(fwExObj->IPInterface, ipIntfFullPath) == 0 )
          {
             found = TRUE;
             while (cmsObj_getNextInSubTree(MDMOID_DEV2_FIREWALL_EXCEPTION_RULE,
                                    &iidStack, &iidStack1,
                                    (void **) &fwExRuleObj) == CMSRET_SUCCESS)
             {
                /* the a set without changing the obj.  Let RCL do the work */
               ret = cmsObj_set((void *)fwExRuleObj, &iidStack1);
               if (ret != CMSRET_SUCCESS)
               {
                  cmsLog_error("Failed to set Dev2FirewallExceptionRuleObject, ret=%d", ret);
               }    
               
               cmsObj_free((void **) &fwExRuleObj);
             }
          }
          cmsObj_free((void **)&fwExObj);
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(ipIntfFullPath);
   }

   cmsLog_debug("done");
}  /* End of rutIpt_initFirewallExceptions_dev2() */    


UBOOL8 rutIpt_isFirewallExceptionValid_dev2(const Dev2FirewallExceptionRuleObject *commonExceptionObj)
{
   if (commonExceptionObj == NULL || !genutil_validateCmdArg(commonExceptionObj->filterName))
   {
      cmsLog_error("Invalid filter name: %s",
                   (commonExceptionObj && commonExceptionObj->filterName) ? commonExceptionObj->filterName : "NULL");
      return FALSE;
   }

   if (cmsUtl_strcmp(commonExceptionObj->sourceIPAddress, "\0") != 0)
   {
      if (atoi(commonExceptionObj->IPVersion) == 4)
      {
         if (cmsUtl_isValidIpAddress(AF_INET, commonExceptionObj->sourceIPAddress) == FALSE)
         {
            cmsLog_error("Invalid IPv4 source address");
            return FALSE;
         }
      }
      else
      {
         if (cmsUtl_isValidIpAddress(AF_INET6, commonExceptionObj->sourceIPAddress) == FALSE)
         {
            cmsLog_error("Invalid IPv6 source address");
            return FALSE;
         }
      }
   }

   if (cmsUtl_strcmp(commonExceptionObj->destinationIPAddress, "\0") != 0)
   {
      if (atoi(commonExceptionObj->IPVersion) == 4)
      {
         if (cmsUtl_isValidIpAddress(AF_INET, commonExceptionObj->destinationIPAddress) == FALSE)
         {
            cmsLog_error("Invalid IPv4 destination address");
            return FALSE;
         }
      }
      else
      {
         if (cmsUtl_isValidIpAddress(AF_INET6, commonExceptionObj->destinationIPAddress) == FALSE)
         {
            cmsLog_error("Invalid IPv6 destination address");
            return FALSE;
         }
      }
   }

   /*
    * Simple port number range checking can be done in the MDM.
    * The relationship between portStart and portEnd must be done here.
    */
   if ((commonExceptionObj->sourcePortEnd != 0 && commonExceptionObj->sourcePortEnd < commonExceptionObj->sourcePortStart) ||
       (commonExceptionObj->destinationPortEnd != 0 && commonExceptionObj->destinationPortEnd < commonExceptionObj->destinationPortStart))
   {
      cmsLog_error("Invalid port number or start/end relationship");
      return FALSE;
   }

   return TRUE;
}

static UBOOL8 isFirewallEnabledIntf(char *ifname)
{
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   Dev2IpInterfaceObject *ipIntf=NULL;

   INIT_INSTANCE_ID_STACK(&iidStack);
   while (cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &iidStack, OGF_NO_VALUE_UPDATE, (void **) &ipIntf) == CMSRET_SUCCESS)
   {
      if(qdmIpIntf_isFirewallEnabledOnIntfnameLocked(ipIntf->name))
      {
         if (cmsUtl_strncmp(ipIntf->name, ifname, strlen(ipIntf->name)) == 0)
         {
            cmsObj_free((void **)&ipIntf);
            return TRUE;
         }
      }   
      cmsObj_free((void **)&ipIntf);
   }
   return FALSE;
}

UBOOL8 rutIpt_isFirewallExceptionSame_dev2(const Dev2FirewallExceptionRuleObject *obj1,
                                      const Dev2FirewallExceptionRuleObject *obj2, char *ifName)
{
   if ( cmsUtl_strcmp(obj1->filterName, obj2->filterName) == 0 )
   {
      // Allow the same filter name for multiple wan (ex, eth0.1, eth0.2)
      if(isFirewallEnabledIntf(ifName))
         return FALSE;
      else  {
         /* filter names must be unique */
         return TRUE;
      }
   }
   else if (cmsUtl_strcmp(obj1->sourceIPAddress, obj2->sourceIPAddress) == 0 &&
            cmsUtl_strcmp(obj1->sourceNetMask, obj2->sourceNetMask) == 0 &&
            cmsUtl_strcmp(obj1->destinationIPAddress, obj2->destinationIPAddress) == 0 &&
            cmsUtl_strcmp(obj1->destinationNetMask, obj2->destinationNetMask) == 0 &&
            cmsUtl_strcmp(obj1->protocol, obj2->protocol) == 0 &&
            cmsUtl_strcmp(obj1->IPVersion, obj2->IPVersion) == 0 &&
            cmsUtl_strcmp(obj1->target, obj2->target) == 0 &&
            obj1->sourcePortStart == obj2->sourcePortStart &&
            obj1->sourcePortEnd == obj2->sourcePortEnd &&
            obj1->destinationPortStart == obj2->destinationPortStart &&
            obj1->destinationPortEnd == obj2->destinationPortEnd
            )
   {
      /* two filters with different names cannot have same rule */
      return TRUE;
   }

   return FALSE;
}


UBOOL8 rutIpt_isDuplicateFirewallException_dev2(const Dev2FirewallExceptionRuleObject *obj,
                                       const InstanceIdStack *iidStack, char *ifName)
{
   UBOOL8 duplicate=FALSE;
   InstanceIdStack iidStack1 = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallExceptionRuleObject *firewallobj = NULL;

   while (!duplicate &&
          (cmsObj_getNext(MDMOID_DEV2_FIREWALL_EXCEPTION_RULE, &iidStack1,
                                 (void **)&firewallobj)  == CMSRET_SUCCESS))
   {
      if(cmsMdm_compareIidStacks(&iidStack1, iidStack))
      {
         /* this is a different object instance than me, does it have same values as me? */
         if (rutIpt_isFirewallExceptionSame_dev2(obj, firewallobj, ifName))
         {
            cmsLog_error("Rejecting duplicate firewall exception %s", obj->filterName);
            duplicate = TRUE;
         }
      }

      cmsObj_free((void **) &firewallobj);
   }

   return duplicate;
}


#ifdef DMP_DEVICE2_NAT_1

CmsRet rutIpt_vrtsrvRunIptables(char action, char *device,  char *protocol, char *inPort, char *srvAddress, char *srvPort, char *remoteHost);

static CmsRet getPcpModeFromIpInterface(const char* ipIntfFullPath, UINT32 *pcpMode)
{
   Dev2IpInterfaceObject *ipIntfObj = NULL;
   MdmPathDescriptor pathDesc;
   CmsRet ret;

   INIT_PATH_DESCRIPTOR(&pathDesc);
   if ((ret = cmsMdm_fullPathToPathDescriptor(ipIntfFullPath, &pathDesc)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s", ipIntfFullPath);
      return ret;
   }

   if (pathDesc.oid != MDMOID_DEV2_IP_INTERFACE)
   {
      cmsLog_error("fullPath (%s) must point to IP.Interface", ipIntfFullPath);
      return ret;
   }

   if ((ret = cmsObj_get(MDMOID_DEV2_IP_INTERFACE, &pathDesc.iidStack, 0, (void **) &ipIntfObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsObj_get fails");
      return ret;
   }

   *pcpMode = ipIntfObj->X_BROADCOM_COM_PCPMode;

   cmsObj_free((void **) &ipIntfObj);

   return ret;
}

/* Same address check as rcl_dev2NatPortMappingObject(): IPv4, not 0.0.0.0 */
static UBOOL8 isValidPortMappingAddr(const char *addr)
{
   return (cmsUtl_isValidIpAddress(AF_INET, addr) &&
           cmsUtl_strcmp(addr, "0.0.0.0") != 0);
}

/* What rcl_dev2NatPortMappingObject() accepts on enable; remoteHost is optional */
static UBOOL8 isValidPortMappingHosts(const char *internalClient, const char *remoteHost)
{
   return (isValidPortMappingAddr(internalClient) &&
           (IS_EMPTY_STRING(remoteHost) || isValidPortMappingAddr(remoteHost)));
}
      
CmsRet rutIpt_vrtsrvCfg_dev2(const _Dev2NatPortMappingObject *portmapObj, UBOOL8 add , const char *portmap_ifName __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;
   char interface[CMS_IFNAME_LENGTH];
   char action = 'A';
   char cmd[BUFLEN_256]={0};
   char extPort[BUFLEN_16]={0};
   char intPort[BUFLEN_16]={0};
   char dmzHost[BUFLEN_16]={0};
   UINT32 externalPort=0;
   UINT32 X_BROADCOM_COM_ExternalPortEnd=0;
   UINT32 internalPort=0;
   UINT32 X_BROADCOM_COM_InternalPortEnd=0;
   UINT32 portMappingProtocolnum=0;
   char portMappingProtocol[BUFLEN_4]={0};
   char internalClient[CMS_IPADDR_LENGTH]={0};
   char remoteHost[CMS_IPADDR_LENGTH]={0};
   char portMappingDescription[BUFLEN_256]={0};
   InstanceIdStack nat_iidStack=EMPTY_INSTANCE_ID_STACK;
   const RedirectVirtualServerEntry *entry_ptr=NULL;
   UBOOL8 allInterfaces=FALSE;
   UINT32 pcpMode;

   if(portmapObj != NULL)
   {
      if(portmapObj->allInterfaces == FALSE)
      {
         if ((ret = getPcpModeFromIpInterface(portmapObj->interface, &pcpMode)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to get PCP Mode, ret = %d", ret);
            return ret;
         }

         /*
          * Skipping PCP DS-Lite + "upnp" AppName here is intentional: no NAT
          * or firewall rule is programmed for such a mapping. Under DS-Lite
          * the CPE owns no public IPv4 address and does no NAT44 (the AFTR
          * does), so a local rule would have no effect -- the mapping is
          * created and removed remotely by the PCP-UPnP interworking
          * function instead, via a PCP MAP request to the PCP server. See
          * dispatch() in upnp/protocol/soap.c and
          * draft-ietf-pcp-upnp-igd-interworking-06; same skip as the TR-098
          * path in rcl_virtualserver.c.
          */
         if ((pcpMode != PCP_MODE_DSLITE) ||
             !cmsUtl_strstr(portmapObj->X_BROADCOM_COM_AppName, "upnp"))
         {
            ret = qdmIntf_fullPathToIntfnameLocked(portmapObj->interface, interface);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to convert interface to ifName, ret = %d",ret);
               return ret;
            }
         }
         else
         {
            cmsLog_debug("Do nothing for %s, pcpMode=%d, appName = %s",
               portmapObj->interface, pcpMode, portmapObj->X_BROADCOM_COM_AppName);
            return ret;
         }
      }

      allInterfaces = portmapObj->allInterfaces;
      externalPort = portmapObj->externalPort;
      X_BROADCOM_COM_ExternalPortEnd = portmapObj->externalPortEndRange;
      internalPort = portmapObj->internalPort;
      X_BROADCOM_COM_InternalPortEnd = portmapObj->X_BROADCOM_COM_InternalPortEndRange;
      if (cmsUtl_strcmp(portmapObj->protocol, "TCP") == 0)
      {
         cmsUtl_strlcpy(portMappingProtocol, "1", sizeof(portMappingProtocol));
      }
      else if (cmsUtl_strcmp(portmapObj->protocol, "UDP") == 0)
      {
         cmsUtl_strlcpy(portMappingProtocol, "2", sizeof(portMappingProtocol));
      }
      else
      {
         cmsUtl_strlcpy(portMappingProtocol, "0", sizeof(portMappingProtocol));
      }

      cmsUtl_strncpy(internalClient, portmapObj->internalClient, sizeof(internalClient));

      if(portmapObj->remoteHost!= NULL)
      {
         cmsUtl_strncpy(remoteHost, portmapObj->remoteHost, sizeof(remoteHost));
      }
      else
      {
         remoteHost[0] = '\0';
      }

      /*
       * The addresses go into shell commands.  Only add rules for an entry the
       * RCL handler would accept: it checks only on enable, and an entry it
       * rejects stays in the MDM (mdm_activateObjects() only logs the error).
       * Check the MDM strings, not the copies: a copy cut to CMS_IPADDR_LENGTH
       * can look valid.
       */
      if (add && !isValidPortMappingHosts(portmapObj->internalClient, portmapObj->remoteHost))
      {
         cmsLog_error("Invalid port mapping address: internalClient=%s remoteHost=%s",
                      NULL_TO_EMPTY_STRING(portmapObj->internalClient),
                      NULL_TO_EMPTY_STRING(portmapObj->remoteHost));
         return CMSRET_INVALID_ARGUMENTS;
      }
#ifndef SUPPORT_NF_TABLES
      /*
       * iptables -D commands carry the addresses (nft deletes by comment).
       * No rule is added with an invalid one, so skip the delete rather than
       * change the value: e.g. an empty remoteHost would match another entry's
       * wildcard rule.  RCL deletes must not fail.  DMZ rules have no remoteHost.
       */
      if (!add &&
          (!isValidPortMappingAddr(portmapObj->internalClient) ||
           ((externalPort != 0 || internalPort != 0) &&
            !IS_EMPTY_STRING(portmapObj->remoteHost) &&
            !isValidPortMappingAddr(portmapObj->remoteHost))))
      {
         cmsLog_error("Invalid port mapping address: internalClient=%s remoteHost=%s, delete skipped",
                      NULL_TO_EMPTY_STRING(portmapObj->internalClient),
                      NULL_TO_EMPTY_STRING(portmapObj->remoteHost));
         return CMSRET_SUCCESS;
      }
#endif

      cmsUtl_strncpy(portMappingDescription, portmapObj->description, sizeof(portMappingDescription));
      {
         /* Sanitize UPnP/TR-069 supplied description for use as nft comment: allow [A-Za-z0-9._-] only */
         char *p;
         for (p = portMappingDescription; *p != '\0'; p++)
         {
            if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
                  (*p >= '0' && *p <= '9') || *p == '.' || *p == '_' || *p == '-'))
            {
               *p = '_';
            }
         }
      }

   }
   else
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   do{

         if(allInterfaces)
         {
            Dev2NatIntfSettingObject *natIntf=NULL;
            UBOOL8 found = FALSE;
            while(cmsObj_getNextFlags(MDMOID_DEV2_NAT_INTF_SETTING,
                                       &nat_iidStack, OGF_NO_VALUE_UPDATE,
                                       (void **) &natIntf) == CMSRET_SUCCESS)
            {
               if (natIntf->enable)
               {
                  if ((ret = getPcpModeFromIpInterface(natIntf->interface, &pcpMode)) != CMSRET_SUCCESS)
                  {
                     cmsLog_error("Failed to get PCP Mode, ret = %d", ret);
                     return ret;
                  }

                  /*
                   * Same skip as the single-interface branch above: under
                   * DS-Lite the CPE does no NAT44, so a UPnP mapping is made
                   * remotely by the PCP-UPnP interworking function, not by a
                   * local rule here. Skipping only leaves this interface out;
                   * the loop tries the next NAT interface.
                   */
                  if ((pcpMode != PCP_MODE_DSLITE) ||
                      !cmsUtl_strstr(portmapObj->X_BROADCOM_COM_AppName, "upnp"))
                  {
                     qdmIntf_fullPathToIntfnameLocked(natIntf->interface, interface);
                     found = TRUE;
                  }
                  else
                  {
                     cmsLog_debug("Do nothing for %s, pcpMode=%d, appName = %s",
                        natIntf->interface, pcpMode, portmapObj->X_BROADCOM_COM_AppName);
                  }
               }

               // Free the mem allocated this object by the get API.
               cmsObj_free((void **)&natIntf);

               if(found)
                  break;
            }

            if(found == FALSE)
            { // No more avaliable NAT interface, break out 
              break;
            }
         }


         if(add)
         {
            action = 'A';
         }
         else
         {
            action = 'D';
         }

         if (externalPort == X_BROADCOM_COM_ExternalPortEnd)
         {
            snprintf(extPort, sizeof(extPort), "%u", externalPort); 
         }
         else
         {
            snprintf(extPort, sizeof(extPort), "%u:%u", externalPort, X_BROADCOM_COM_ExternalPortEnd);
         }

         /* if internal ports are same as enternal, leave intPort to "" */
         if (internalPort == externalPort && X_BROADCOM_COM_InternalPortEnd == X_BROADCOM_COM_ExternalPortEnd)
         {
            intPort[0] = '\0';
         }
         else 
         {
            if (internalPort == X_BROADCOM_COM_InternalPortEnd)
            {
               snprintf(intPort, sizeof(intPort), "%u", internalPort); 
            }
            else
            {
               snprintf(intPort, sizeof(intPort), "%u:%u", internalPort, X_BROADCOM_COM_InternalPortEnd);
            }
         }

         // handle DMZ host : external and internal port are 0 ,this one is a DMZ port mapping !!
         if( externalPort==0 && internalPort==0)
         {
             // This is a DMZ object, DMZ must be last rule of all DNAT rule and bind on all nat interface
 
             if(cmsUtl_strlen(interface) != 0)
             {
#ifndef SUPPORT_NF_TABLES
                 snprintf(cmd, sizeof(cmd), "iptables -w -t nat -D PREROUTING -i %s -j DNAT --to-destination %s 2>/dev/null", interface, internalClient);
                 rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                 snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -d %s -j ACCEPT  2>/dev/null", interface, internalClient);
                 rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);   
                 
                 snprintf(cmd, sizeof(cmd), "iptables -w -t nat -D PREROUTING -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                 rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                 snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                 rut_doSystemAction("rutIpt_vrtsrvCfg", cmd); 
                  
                 if( action == 'A')   
                 {
                    snprintf(cmd, sizeof(cmd), "iptables -w -t nat -A PREROUTING -i %s -j DNAT --to-destination %s 2>/dev/null",interface, internalClient);
                    rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                    
                    /* Don't preroute DHCP Offer to LAN Host */
                    snprintf(cmd, sizeof(cmd), "iptables -w -t nat -I PREROUTING 1 -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                    rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);

                    snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -d %s -j ACCEPT 2>/dev/null", interface, internalClient);
                    rut_doSystemAction("rutIpt_vrtsrvCfg", cmd); 
                    
                    /* Don't forward DHCP Offer to LAN Host */
                    snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                    rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);    
                 }
#else
                 remove_nft_rules_by_comment("ip ip_nat", "Prerouting", "dmz");
                 remove_nft_rules_by_comment("ip ip_filter", "Forward", "dmz");
                 
                 if( action == 'A')   
                 {
                      snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_nat Prerouting iifname %s counter dnat to %s comment dmz_dnat' 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
      
                      /* Don't preroute DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_nat Prerouting iifname %s udp dport {67-68} counter return comment dmz_dhcp' 2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
      
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip daddr %s counter accept comment dmz_accept' 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);

                      /* Don't forward DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s udp dport {67-68} counter return comment dmz_dhcp'  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                 }
#endif /* SUPPORT_NF_TABLES */                 
             }

         }else
         {
            // This is a PortMapping object.

            portMappingProtocolnum=atoi(portMappingProtocol);

            switch ( portMappingProtocolnum ) 
            {
#ifndef SUPPORT_NF_TABLES
               case 1: // TCP
               {
                  ret = rutIpt_vrtsrvRunIptables(action, interface, "tcp", extPort, internalClient, intPort, remoteHost);
               }
               break;
               case 2: // UDP
               {
                  ret = rutIpt_vrtsrvRunIptables(action, interface, "udp", extPort, internalClient, intPort, remoteHost);
               }
               break; 
               default:
               {
                  ret = rutIpt_vrtsrvRunIptables(action, interface, "tcp", extPort, internalClient, intPort, remoteHost);
                  ret = rutIpt_vrtsrvRunIptables(action, interface, "udp", extPort, internalClient, intPort, remoteHost);
               }
#else
               case 1: // TCP
               {
                  ret = rutIpt_vrtsrvRunNftables(action, interface, "tcp", extPort, internalClient, intPort, remoteHost, portMappingDescription);
               }
               break;
               case 2: // UDP
               {
                  ret = rutIpt_vrtsrvRunNftables(action, interface, "udp", extPort, internalClient, intPort, remoteHost, portMappingDescription);
               }
               break; 
               default:
               {
                  ret = rutIpt_vrtsrvRunNftables(action, interface, "tcp", extPort, internalClient, intPort, remoteHost, portMappingDescription);
                  ret = rutIpt_vrtsrvRunNftables(action, interface, "udp", extPort, internalClient, intPort, remoteHost, portMappingDescription);
               }
#endif /* SUPPORT_NF_TABLES */ 
               break; 
            }

            //TODO: Tunneling
#if LATER
#ifndef SUPPORT_NF_TABLES
            if ( cmsUtl_strcmp(portMappingDescription, "IPSEC") == 0 ) 
            {
               snprintf(cmd, sizeof(cmd), "iptables -w -t nat -%c PREROUTING -i %s -p 50 -j DNAT --to %s",
                       action, interface, internalClient);
               rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               if ( action == 'A' )
               {
                  snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -p 50 -d %s -j ACCEPT",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               } 
               else 
               {
                  snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -p 50 -d %s -j ACCEPT",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               }
            }
            else if ( cmsUtl_strcmp(portMappingDescription, "PPTP") == 0 ) 
            {
               snprintf(cmd, sizeof(cmd), "iptables -w -t nat -%c PREROUTING -i %s -p 47 -j DNAT --to %s",
                       action, interface, internalClient);
               rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               if ( action == 'A' )
               {
                  snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -p 47 -d %s -j ACCEPT",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               }
               else 
               {
                  snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -p 47 -d %s -j ACCEPT",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               }
            }
#else
            if ( cmsUtl_strcmp(portMappingDescription, "IPSEC") == 0 ) 
            {
               if ( action == 'A' )
               {
                  snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_nat Prerouting iifname %s ip protocol 50 counter dnat to %s comment ipsec_dnat'",
                       action, interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               
                  snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip protocol 50 ip daddr %s accept comment ipsec_accept'",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               } 
               else 
               {
                  remove_nft_rules_by_comment("ip ip_nat", "Prerouting", "ipsec_dnat");
                  remove_nft_rules_by_comment("ip ip_filter", "Forward", "ipsec_accept");
               }
            }
            else if ( cmsUtl_strcmp(portMappingDescription, "PPTP") == 0 ) 
            {
               if ( action == 'A' )
               {
                  snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_nat Prerouting iifname %s ip protocol 47 counter dnat to %s comment pptp_dnat'",
                       action, interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               
                  snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip protocol 47 ip daddr %s accept comment pptp_accept'",
                          interface, internalClient);
                  rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
               } 
               else 
               {
                  remove_nft_rules_by_comment("ip ip_nat", "Prerouting", "pptp_dnat");
                  remove_nft_rules_by_comment("ip ip_filter", "Forward", "pptp_accept");
               }
            }
#endif /* SUPPORT_NF_TABLES */     
#endif

            /*
              ** if virtual server is configured and wan access is enabled for this service then
              ** add the prerouting rule to redirect port so that system can support this service by itself
             */

            entry_ptr=localPortChecklist;

            while( entry_ptr->name != NULL )
            {
                if( ((portMappingProtocolnum == 0) || (portMappingProtocolnum == entry_ptr->protocol))&& 
                        (
                            (externalPort == entry_ptr->localPort) ||
                            ((externalPort < entry_ptr->localPort) && (X_BROADCOM_COM_ExternalPortEnd >= entry_ptr->localPort)) 
                        )
                  )
                {
#ifndef SUPPORT_NF_TABLES
                    snprintf(cmd, sizeof(cmd), "iptables -w -t nat -%c PREROUTING -i %s -p %s --dport %d -j REDIRECT --to-ports %d 2>/dev/null"
                            ,action
                            ,interface
                            ,(entry_ptr->protocol == REDIRECT_TCP) ? "tcp" : "udp"
                            ,entry_ptr->redirectPort
                            ,entry_ptr->localPort);
                    rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
#else
                    if ( action == 'A' )
                    {
                       snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_nat Prerouting iifname %s %s dport %d counter dnat to :%d comment %s' 2>/dev/null"
                            ,interface
                            ,(entry_ptr->protocol == REDIRECT_TCP) ? "tcp" : "udp"
                            ,entry_ptr->redirectPort
                            ,entry_ptr->localPort
                            ,entry_ptr->name);
                       rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                    }
                    else
                    {
                            remove_nft_rules_by_comment("ip ip_nat", "Prerouting", entry_ptr->name);
                    }      

#endif /* SUPPORT_NF_TABLES */
                }
                entry_ptr++;
            }

         }
      }while(allInterfaces);

      if (!add && externalPort == 0 && internalPort == 0)
      {
#ifdef SUPPORT_CONNTRACK_TOOLS
         if (cmsUtl_isValidIpAddress(AF_INET, internalClient))
         {
            /* Delete DNAT incoming connections where reply-src is the DMZ host */
            snprintf(cmd, sizeof(cmd), "conntrack -D -r %s >/dev/null 2>&1", internalClient);
            rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
            /* Delete outgoing connections where orig-src is the DMZ host */
            snprintf(cmd, sizeof(cmd), "conntrack -D -s %s >/dev/null 2>&1", internalClient);
            rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
            snprintf(cmd, sizeof(cmd), "conntrack -D -q %s >/dev/null 2>&1", internalClient);
            rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
            snprintf(cmd, sizeof(cmd), "conntrack -D -d %s >/dev/null 2>&1", internalClient);
            rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
         }
#endif
         rut_doSystemAction("rutIpt_vrtsrvCfg", "fc flush --silent");
      }

      // Handle DMZ rule, DMZ must be last rule of all DNAT rule.
      if(add)
      {
         _Dev2NatPortMappingObject *DMZ_portmapObj=NULL;
         InstanceIdStack iidStack_2 = EMPTY_INSTANCE_ID_STACK;
         CmsRet ret_2 = CMSRET_INTERNAL_ERROR;
         INIT_INSTANCE_ID_STACK(&nat_iidStack);

         while ( (ret_2 = cmsObj_getNext
               (MDMOID_DEV2_NAT_PORT_MAPPING, &iidStack_2, (void **) &DMZ_portmapObj)) == CMSRET_SUCCESS)
         {
            //if (!cmsUtl_strncmp((DMZ_portmapObj)->X_BROADCOM_COM_AppName,"DMZ",3)) 
            /* re-applies every DMZ entry, not only portmapObj: same check as an add */
            if(DMZ_portmapObj->internalPort==0 &&  DMZ_portmapObj->externalPort==0 &&
               isValidPortMappingHosts(DMZ_portmapObj->internalClient, DMZ_portmapObj->remoteHost))
            {
                cmsUtl_strlcpy(dmzHost, DMZ_portmapObj->internalClient, sizeof(dmzHost));
                Dev2NatIntfSettingObject *natIntf=NULL;
                while(cmsObj_getNextFlags(MDMOID_DEV2_NAT_INTF_SETTING,
                                           &nat_iidStack, OGF_NO_VALUE_UPDATE,
                                           (void **) &natIntf) == CMSRET_SUCCESS)
                {
                   if (natIntf->enable)
                   {
                      qdmIntf_fullPathToIntfnameLocked(natIntf->interface, interface);
#ifndef SUPPORT_NF_TABLES
                      snprintf(cmd, sizeof(cmd), "iptables -w -t nat -D PREROUTING -i %s -j DNAT --to-destination %s", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -d %s -j ACCEPT", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      
                      snprintf(cmd, sizeof(cmd), "iptables -w -t nat -D PREROUTING -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      snprintf(cmd, sizeof(cmd), "iptables -w -D FORWARD -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);    

                      snprintf(cmd, sizeof(cmd), "iptables -w -t nat -A PREROUTING -i %s -j DNAT --to-destination %s 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      
                      /* Don't preroute DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "iptables -w -t nat -I PREROUTING 1 -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      
                      snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -d %s -j ACCEPT 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
                      
                      /* Don't forward DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "iptables -w -I FORWARD 1 -i %s -p udp --dport 67:68 -j RETURN  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);  
#else
                      remove_nft_rules_by_comment("ip ip_nat", "Prerouting", "dmz");
                      remove_nft_rules_by_comment("ip ip_filter", "Forward", "dmz");
                      
                      snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_nat Prerouting iifname %s counter dnat to %s comment dmz_dnat' 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
      
                      /* Don't preroute DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_nat Prerouting iifname %s udp dport {67-68} counter return comment dmz_dhcp' 2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
      
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip daddr %s counter accept comment dmz_accept' 2>/dev/null", interface, dmzHost);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);

                      /* Don't forward DHCP Offer to LAN Host */
                      snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s udp dport {67-68} counter return comment dmz_dhcp'  2>/dev/null", interface);
                      rut_doSystemAction("rutIpt_vrtsrvCfg", cmd);
#endif /* SUPPORT_NF_TABLES */
                   }
                   // Free the mem allocated this object by the get API.
                   cmsObj_free((void **)&natIntf);
                }
            }
            // Free the mem allocated this object by the get API.
            cmsObj_free((void **) &DMZ_portmapObj);
         }
      }


   return ret;
}

void rutIpt_activatePortMappingEntries_dev2(const char *ifName)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2NatPortMappingObject *portmappingObj=NULL;
   char portmap_ifName[CMS_IFNAME_LENGTH]={0};
   CmsRet ret=CMSRET_SUCCESS;

   if (IS_EMPTY_STRING(ifName))
   {
       return;
   }

   //check ifName 
   while ((ret = cmsObj_getNext(MDMOID_DEV2_NAT_PORT_MAPPING, &iidStack, (void **) &portmappingObj)) == CMSRET_SUCCESS)
   {
      if(portmappingObj->allInterfaces || qdmIntf_getIntfnameFromFullPathLocked_dev2(portmappingObj->interface,portmap_ifName,CMS_IFNAME_LENGTH) == CMSRET_SUCCESS)
      {
         if(portmappingObj->allInterfaces || !cmsUtl_strcmp(ifName,portmap_ifName))
         {
            /*
             * Skip an entry the add would reject.  No rule is ever added with
             * its addresses, so its delete could only remove rules it shares
             * with valid entries (e.g. FORWARD, DHCP RETURN, REDIRECT, nft
             * "dmz"), and its add would not put them back.
             */
            if (!isValidPortMappingHosts(portmappingObj->internalClient, portmappingObj->remoteHost))
            {
               cmsLog_error("Invalid port mapping address, not applied: iidStack=%s",
                            cmsMdm_dumpIidStack(&iidStack));
            }
            else
            {
               rutIpt_vrtsrvCfg_dev2(portmappingObj, FALSE, ifName);
               rutIpt_vrtsrvCfg_dev2(portmappingObj, TRUE, ifName);
            }
         }
      }
      cmsObj_free((void **) &portmappingObj);	   
   }

   return;
}


#ifdef DMP_DEVICE2_BRIDGE_1 /* aka SUPPORT_PMAP */
void rutIpt_configNatForIntfGroup_dev2(UBOOL8 isAdd, const char *ifName, const char *bridgeIfName)
{
   char localSubnet[BUFLEN_64];
   char localSubnetmask[BUFLEN_64];
   // char ipAddress[BUFLEN_64];
   // char ifcIpAddress[BUFLEN_64];
   // char cmd[BUFLEN_256];

   if ((IS_EMPTY_STRING(ifName)) || (IS_EMPTY_STRING(bridgeIfName)))
   {
       return;
   }
   
   cmsLog_debug("wan isAdd=%d, ifName=%s bridgeIfName=%s", 
                isAdd, ifName, bridgeIfName);
   
   if (rut_getIfSubnet(bridgeIfName, localSubnet) && rut_getIfMask(bridgeIfName, localSubnetmask))
   {
      /* NatMasq: config nat for the local private subnet only. */   
      if(isAdd)
         rutIpt_insertNatMasquerade(ifName,localSubnet,localSubnetmask);
      else
         rutIpt_deleteNatMasquerade(ifName,localSubnet,localSubnetmask);

      /* DnsForward: */
      /* Sarah: dont see why need to do dns forward here, leave it for now */
#if 0	  
      if (rut_getIfAddr(bridgeIfName, ipAddress) && rut_getIfAddr(bridgeIfName, ifcIpAddress))
      {
         snprintf(cmd, sizeof(cmd), "iptables -w -t nat -%c PREROUTING -i %s -d %s -p udp --dport 53 -j DNAT --to %s", 
                 cmdType, bridgeIfName, ifcIpAddress, ipAddress);
         rut_doSystemAction("configNatForIntfGroup -- DnsForward", cmd);
      }
#endif

      /* Remove  the binding to br0 here (was done int rutIpt_initNat)
       * for the problem maybe caused by MASQUERADE.
       */
      if(isAdd && cmsUtl_strcmp("br0", bridgeIfName))
      {
         if (rut_getIfSubnet("br0", localSubnet) && rut_getIfMask("br0", localSubnetmask)) 
         {
            rutIpt_deleteNatMasquerade(ifName, localSubnet, localSubnetmask);      
         }
      }

   }
}
#endif /* DMP_DEVICE2_BRIDGE_1 */

#endif /* DMP_DEVICE2_NAT_1 */

#endif /*DMP_DEVICE2_BASELINE_1 */

