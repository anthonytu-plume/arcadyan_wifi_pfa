/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2013:proprietary:standard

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

#ifdef DMP_DEVICE2_BASELINE_1
#ifdef DMP_DEVICE2_ADVANCEDFIREWALL_1

#include "rcl.h"
#include "cms_util.h"
#include "cms_qdm.h"
#include "rut_util.h"
#include "rut2_util.h"
#include "rut_iptables.h"
#ifdef SUPPORT_NF_TABLES
#include "rut_nftables.h"
#endif
#include "beep_common.h"
#include "genutil_validate.h"
#include <sys/wait.h>


static void updateLastChange(void)
{
   CmsRet ret;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallObject *firewallobj = NULL;

   if ((ret = cmsObj_get(MDMOID_DEV2_FIREWALL, &iidStack, 0,
                         (void **)&firewallobj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get firewall object. ret=%d", ret);
   }
   else
   {
      char dateTimeBuf[BUFLEN_64]={0};

      cmsTms_getXSIDateTime(0, dateTimeBuf, sizeof(dateTimeBuf));
      CMSMEM_REPLACE_STRING_FLAGS(firewallobj->lastChange, dateTimeBuf, mdmLibCtx.allocFlags);

      if ((ret = cmsObj_set(firewallobj, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to set firewall object. ret=%d", ret);
      }
      cmsObj_free((void **) &firewallobj);
   }
}

static void modifyNumFirewallLevelEntry(const InstanceIdStack *iidStack,
                                        SINT32 delta)
{
   rutUtil_modifyNumGeneric_dev2(MDMOID_DEV2_FIREWALL,
                                 MDMOID_DEV2_FIREWALL_LEVEL, iidStack, delta);
}

static void modifyNumFirewallChainEntry(const InstanceIdStack *iidStack,
                                        SINT32 delta)
{
   rutUtil_modifyNumGeneric_dev2(MDMOID_DEV2_FIREWALL,
                                 MDMOID_DEV2_FIREWALL_CHAIN, iidStack, delta);
}

static void modifyNumFirewallRuleEntry(const InstanceIdStack *iidStack,
                                       SINT32 delta)
{
   rutUtil_modifyNumGeneric_dev2(MDMOID_DEV2_FIREWALL_CHAIN,
                                 MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                 iidStack, delta);
}

static int isChainForFirewallService(const Dev2FirewallChainObject *chainObj, 
                                     char *containerName, int nameLen, 
                                     int *ipver, char *table, int tableLen, 
                                     char *chain, int chainLen)
{
   int isFWS = TRUE;
   char chainObjName[BUFLEN_128]={0};
   char *string = chainObjName;
   char *token;
   int idx = 0;

   cmsLog_debug("name<%s>", chainObj->name);

   /* Chain for firewall service must have name */
   if (IS_EMPTY_STRING(chainObj->name))
   {
      return FALSE;
   }

   cmsUtl_strncpy(chainObjName, chainObj->name, sizeof(chainObjName));
   chainObjName[sizeof(chainObjName)-1] = '\0';   

   while ((string != NULL) && (idx < 5))
   {
      token = strsep(&string, ".");

      switch (idx)
      {
         case 0:
            if (strcmp(token, "fws"))
            {
               cmsLog_debug("not for fws");
               return FALSE;
            }
            break;
         case 1:
            cmsUtl_strncpy(table, token, tableLen);
            break;
         case 2:
#ifndef SUPPORT_NF_TABLES
            cmsUtl_strncpy(chain, token, chainLen);
#else
            /* convert chain from iptables to nftables if needed */
            if (!cmsUtl_strcmp(token, "INPUT"))
            {
               cmsUtl_strncpy(chain, "Input", chainLen);
            }
            else if (!cmsUtl_strcmp(token, "FORWARD"))
            {
               cmsUtl_strncpy(chain, "Forward", chainLen);
            }
            else if (!cmsUtl_strcmp(token, "OUTPUT"))
            {
               cmsUtl_strncpy(chain, "Output", chainLen);
            }
            else if (!cmsUtl_strcmp(token, "PREROUTING"))
            {
               cmsUtl_strncpy(chain, "Prerouting", chainLen);
            }
            else if (!cmsUtl_strcmp(token, "POSTROUTING"))
            {
               cmsUtl_strncpy(chain, "Postrouting", chainLen);
            }
            else
            {
               cmsUtl_strncpy(chain, token, chainLen);
            }
#endif
            break;
         case 3:
            cmsUtl_strncpy(containerName, token, nameLen);
            break;
         case 4:
            *ipver = atoi(token);
            break;
         default:
           cmsLog_notice("invalid format for FWS name");
           return FALSE;
      }

      idx++;
   }

   if (idx < 5)
   {
      cmsLog_notice("invalid format for FWS name");
      isFWS = FALSE;
   }

   cmsLog_debug("isFWS<%d> container<%s> table<%s> chain<%s> ipver<%d>", 
                isFWS, containerName, table, chain, *ipver);

   return isFWS;
}

static int isRuleForFirewallService(const InstanceIdStack *iidStack,
                                    char *table, int tableLen,
                                    char *chain, int chainLen)
{
   InstanceIdStack chainIidStack = *iidStack;
   Dev2FirewallChainObject *chainObj = NULL;
   int forFWS;
   char containerName[CONT_CONTNAME_LEN_MAX]={0};
   char tableName[BUFLEN_8]={0};
   char chainName[BUFLEN_32]={0};
   int ipver = -1;

   if (cmsObj_getAncestor(MDMOID_DEV2_FIREWALL_CHAIN,
                          MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                          &chainIidStack,
                          (void **) &chainObj) != CMSRET_SUCCESS)
   {
      cmsLog_error("cannot get chain obj");
      return FALSE;
   }


   forFWS = isChainForFirewallService(chainObj, containerName,
                                      CONT_CONTNAME_LEN_MAX, &ipver,
                                      tableName, BUFLEN_8, chainName,BUFLEN_32);

   if (forFWS)
   {
      /* 
       * Because max len of iptables target is 28, cannot use container
       * name in the chain name. To ensure uniqueness, iptables chain
       * name replace container name with chain object's instance ID
       */
      snprintf(chain, chainLen, "fws.%s.%s.%u", tableName, chainName,
               PEEK_INSTANCE_ID(&chainIidStack));
      cmsUtl_strncpy(table, tableName, tableLen);
   }

   cmsObj_free((void **) &chainObj);
   cmsLog_debug("forFWS<%d> table<%s> chain<%s>", forFWS, table, chain);
   return forFWS;
}

static CmsRet runCmd(const char *cmd)
{
   FILE *fp;
   int rc;
   CmsRet ret = CMSRET_SUCCESS;

   if (!cmd)
   {
      ret = CMSRET_INVALID_ARGUMENTS;
      goto out;
   }

   fp = popen(cmd, "r");

   if (fp == NULL)
   {
      ret = CMSRET_INTERNAL_ERROR;
      goto out;
   }

   rc = pclose(fp);

   if (WEXITSTATUS(rc) != 0)
   {
      cmsLog_error("fail run cmd<%s> rc<%d>", cmd, rc);
      ret = CMSRET_INTERNAL_ERROR;
      goto out;
   }

   updateLastChange();

out:
   return ret;
   
}

CmsRet rutIpt_doFirewallChainRule_dev2(const Dev2FirewallChainRuleObject *obj,
                                       const InstanceIdStack *iidStack,
                                       UBOOL8 isEnable)
{
   char cmd[BUFLEN_1024]={0};
   char srcIP[CMS_IPADDR_LENGTH+12]={0};
   char srcPort[BUFLEN_32]={0};
   char srcIf[CMS_IFNAME_LENGTH+BUFLEN_8]={0};
   char dstIP[CMS_IPADDR_LENGTH+12]={0};
   char dstPort[BUFLEN_32]={0};
   char dstIf[CMS_IFNAME_LENGTH+BUFLEN_8]={0};
   char proto[BUFLEN_32]={0};
   char target[BUFLEN_64]={0};
   char chain[BUFLEN_128]={0};
   char table[BUFLEN_8]={0};
   int ipver = 4;
   int isFWS = 0;
#ifdef SUPPORT_NF_TABLES
   char family_table[BUFLEN_32]={0};
   char comment[BUFLEN_256]={0};
#endif
   Dev2IpInterfaceObject *intfobj = NULL;
   MdmPathDescriptor intfPathDesc = EMPTY_PATH_DESCRIPTOR;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("enter");

   if (obj->IPVersion !=4 && obj->IPVersion !=6)
   {
      cmsLog_notice("IPVersion is neither 4 nor 6, use 4 by default");
   }
   else
   {
      ipver = obj->IPVersion;
   }

   if (!IS_EMPTY_STRING(obj->sourceIP) &&
       !genutil_validateIpAddress(obj->sourceIP))
   {
      cmsLog_error("invalid sourceIP");
      return CMSRET_INVALID_ARGUMENTS;
   }
   if (!IS_EMPTY_STRING(obj->destIP) &&
       !genutil_validateIpAddress(obj->destIP))
   {
      cmsLog_error("invalid destIP");
      return CMSRET_INVALID_ARGUMENTS;
   }

   isFWS = isRuleForFirewallService(iidStack, table, sizeof(table),
                                    chain, sizeof(chain));
   if (!IS_EMPTY_STRING(obj->target) && !genutil_validateCmdArg(obj->target))
   {
      cmsLog_error("invalid characters in target");
      return CMSRET_INVALID_ARGUMENTS;
   }
#ifndef SUPPORT_NF_TABLES
   /* for now, only allow all targets for FWS */
   if (!isFWS)
   {
      if (!cmsUtl_strcmp(obj->target, MDMVS_DROP))
      {
         cmsUtl_strncpy(target, "DROP", sizeof(target));
      }
      else if (!cmsUtl_strcmp(obj->target, MDMVS_ACCEPT))
      {
         cmsUtl_strncpy(target, "ACCEPT", sizeof(target));
      }
      else
      {
         cmsLog_error("target is neither DROP nor ACCEPT");
         return CMSRET_INVALID_ARGUMENTS;
      }
   }
   else
   {
      cmsUtl_strncpy(target, obj->target, sizeof(target));
   }

   if (!IS_EMPTY_STRING(obj->sourceIP))
   {
      snprintf(srcIP, sizeof(srcIP), "-s %s", obj->sourceIP);
   }

   if (!IS_EMPTY_STRING(obj->destIP))
   {
      snprintf(dstIP, sizeof(dstIP), "-d %s", obj->destIP);
   }

   if (!IS_EMPTY_STRING(obj->sourceInterface))
   {
      INIT_PATH_DESCRIPTOR(&intfPathDesc);
      if (cmsMdm_fullPathToPathDescriptor(obj->sourceInterface, &intfPathDesc) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", obj->sourceInterface);
      }
      else if (intfPathDesc.oid != MDMOID_DEV2_IP_INTERFACE)
      {
         cmsLog_error("sourceInterface %s is not an IP.Interface (oid=%d)", obj->sourceInterface, intfPathDesc.oid);
      }
      else
      {
         intfobj = NULL;
         if (cmsObj_get(intfPathDesc.oid, &intfPathDesc.iidStack, 0, (void **)&intfobj) != CMSRET_SUCCESS)
         {
            cmsLog_error("cannot get intfobj");
         }
         else
         {
            if (!IS_EMPTY_STRING(intfobj->name))
            {
               snprintf(srcIf, sizeof(srcIf), "-i %s", intfobj->name);
            }

            cmsObj_free((void **)&intfobj);
         }
      }
   }

   if (!IS_EMPTY_STRING(obj->destInterface))
   {
      INIT_PATH_DESCRIPTOR(&intfPathDesc);
      if (cmsMdm_fullPathToPathDescriptor(obj->destInterface, &intfPathDesc) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", obj->destInterface);
      }
      else if (intfPathDesc.oid != MDMOID_DEV2_IP_INTERFACE)
      {
         cmsLog_error("destInterface %s is not an IP.Interface (oid=%d)", obj->destInterface, intfPathDesc.oid);
      }
      else
      {
         intfobj = NULL;
         if (cmsObj_get(intfPathDesc.oid, &intfPathDesc.iidStack, 0, (void **)&intfobj) != CMSRET_SUCCESS)
         {
            cmsLog_error("cannot get intfobj");
         }
         else
         {
            if (!IS_EMPTY_STRING(intfobj->name))
            {
               snprintf(srcIf, sizeof(srcIf), "-o %s", intfobj->name);
            }

            cmsObj_free((void **)&intfobj);
         }
      }
   }

   if (obj->sourcePort > 0)
   {
      snprintf(srcPort, sizeof(srcPort), "--sport %d", obj->sourcePort);
   }

   if (obj->destPort > 0)
   {
      snprintf(dstPort, sizeof(dstPort), "--dport %d", obj->destPort);
   }

   if (obj->protocol > 0)
   {
      snprintf(proto, sizeof(proto), "-p %d", obj->protocol);
   }

   if (isFWS)
   {
      snprintf(cmd, sizeof(cmd), "%s -w -t %s -%c %s %s %s %s %s %s %s %s -j %s",
              (ipver==4)?"iptables":"ip6tables", table, isEnable?'I':'D', chain,
              proto, srcIP, srcPort, dstIP, dstPort, srcIf, dstIf, target);
      ret = runCmd(cmd);
      return ret;
   }
   else
   {
      if (isEnable)
      {
         /* iptables does not check for duplicated rule. To avoid duplication,
          * the same rule is deleted before adding. It is ok if the rule does
          * not exist.
          */
         snprintf(cmd, sizeof(cmd), "%s -w -D FORWARD %s %s %s %s %s %s %s -j %s 2>/dev/null",
                 (ipver==4)?"iptables":"ip6tables",
                 proto, srcIP, srcPort, dstIP, dstPort, srcIf, dstIf, target);
         cmsLog_debug("cmd=%s", cmd);
         rut_doSystemAction("doFirewallChainRule", cmd);
      }
      snprintf(cmd, sizeof(cmd), "%s -w -%c FORWARD %s %s %s %s %s %s %s -j %s",
              (ipver==4)?"iptables":"ip6tables", isEnable?'I':'D',
              proto, srcIP, srcPort, dstIP, dstPort, srcIf, dstIf, target);
   }
   rut_doSystemAction("doFirewallChainRule", cmd);
#else
   /* for now, only allow all targets for FWS */
   if (!isFWS)
   {
      if (!cmsUtl_strcmp(obj->target, MDMVS_DROP))
      {
         cmsUtl_strncpy(target, "drop", sizeof(target));
      }
      else if (!cmsUtl_strcmp(obj->target, MDMVS_ACCEPT))
      {
         cmsUtl_strncpy(target, "accept", sizeof(target));
      }
      else
      {
         cmsLog_error("target is neither DROP nor ACCEPT");
         return CMSRET_INVALID_ARGUMENTS;
      }
   }
   else
   {
      /* if FWS is configured by iptables, ACCEPT/DROP/RETURN target is used
       * if FWS is configued by nft, the target is specified directly
       */
      if (!cmsUtl_strcmp(obj->target, "DROP"))
      {
         cmsUtl_strncpy(target, "counter drop", sizeof(target));
      }
      else if (!cmsUtl_strcmp(obj->target, "ACCEPT"))
      {
         cmsUtl_strncpy(target, "counter accept", sizeof(target));
      }
      else if (!cmsUtl_strcmp(obj->target, "RETURN"))
      {
         cmsUtl_strncpy(target, "counter return", sizeof(target));
      }
      else if (!cmsUtl_strcmp(obj->target, "QUEUE"))
      {
         cmsUtl_strncpy(target, "counter queue", sizeof(target));
      }
      else if (strstr(obj->target, "fws.")) //target is another chain
      {
         snprintf(target, sizeof(target), "jump %s", obj->target);
      }
      else //configured by nft with standard targets
      {
         cmsUtl_strncpy(target, obj->target, sizeof(target));
      }
   }

   if (isFWS)
   {
      /* if FWS is configured by iptables, filter/nat/mangle table is used
       * if FWS is configued by nft, the table name is specified directly
       */
      if (cmsUtl_strcmp(table, "filter") == 0)
      {
         snprintf(family_table, sizeof(family_table), "%s",
                  (ipver==4)?"ip ip_filter" : "ip6 ip6_filter");
      }
      else if (cmsUtl_strcmp(table, "nat") == 0)
      {
         snprintf(family_table, sizeof(family_table), "%s",
                  (ipver==4)?"ip ip_nat" : "ip6 ip6_nat");
      }
      else if (cmsUtl_strcmp(table, "mangle") == 0)
      {
         snprintf(family_table, sizeof(family_table), "%s",
                  (ipver==4)?"ip ip_mangle" : "ip6 ip6_mangle");
      }
      else //configured by nft
      {
         snprintf(family_table, sizeof(family_table), "%s %s",
                  (ipver==4)?"ip":"ip6", table);
      }
   }
   else
   {
      snprintf(family_table, sizeof(family_table), "%s",
               (ipver==4)?"ip ip_filter" : "ip6 ip6_filter");
   }

   snprintf(comment, sizeof(comment), "%s_rule_%u",
            (*chain=='\0')?"normal":chain, PEEK_INSTANCE_ID(iidStack));

   if (!IS_EMPTY_STRING(obj->sourceIP))
   {
      if (ipver == 4)
      {
         snprintf(srcIP, sizeof(srcIP), "ip saddr %s", obj->sourceIP);
      }
      else
      {
         snprintf(srcIP, sizeof(srcIP), "ip6 saddr %s", obj->sourceIP);
      }
   }

   if (!IS_EMPTY_STRING(obj->destIP))
   {
      if (ipver == 4)
      {
         snprintf(dstIP, sizeof(dstIP), "ip daddr %s", obj->destIP);
      }
      else
      {
         snprintf(dstIP, sizeof(dstIP), "ip6 daddr %s", obj->destIP);
      }
   }

   if (!IS_EMPTY_STRING(obj->sourceInterface))
   {
      INIT_PATH_DESCRIPTOR(&intfPathDesc);
      if (cmsMdm_fullPathToPathDescriptor(obj->sourceInterface, &intfPathDesc) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", obj->sourceInterface);
      }
      else if (intfPathDesc.oid != MDMOID_DEV2_IP_INTERFACE)
      {
         cmsLog_error("sourceInterface %s is not an IP.Interface (oid=%d)", obj->sourceInterface, intfPathDesc.oid);
      }
      else
      {
         intfobj = NULL;
         if (cmsObj_get(intfPathDesc.oid, &intfPathDesc.iidStack, 0, (void **)&intfobj) != CMSRET_SUCCESS)
         {
            cmsLog_error("cannot get intfobj");
         }
         else
         {
            if (!IS_EMPTY_STRING(intfobj->name))
            {
               snprintf(srcIf, sizeof(srcIf), "iifname %s", intfobj->name);
            }

            cmsObj_free((void **)&intfobj);
         }
      }
   }

   if (!IS_EMPTY_STRING(obj->destInterface))
   {
      INIT_PATH_DESCRIPTOR(&intfPathDesc);
      if (cmsMdm_fullPathToPathDescriptor(obj->destInterface, &intfPathDesc) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", obj->destInterface);
      }
      else if (intfPathDesc.oid != MDMOID_DEV2_IP_INTERFACE)
      {
         cmsLog_error("destInterface %s is not an IP.Interface (oid=%d)", obj->destInterface, intfPathDesc.oid);
      }
      else
      {
         intfobj = NULL;
         if (cmsObj_get(intfPathDesc.oid, &intfPathDesc.iidStack, 0, (void **)&intfobj) != CMSRET_SUCCESS)
         {
            cmsLog_error("cannot get intfobj");
         }
         else
         {
            if (!IS_EMPTY_STRING(intfobj->name))
            {
               snprintf(srcIf, sizeof(srcIf), "oifname %s", intfobj->name);
            }

            cmsObj_free((void **)&intfobj);
         }
      }
   }

   if (obj->sourcePort > 0)
   {
      /* note: th means Transport Header which includes tcp or udp */
      snprintf(srcPort, sizeof(srcPort), "th sport %d", obj->sourcePort);
   }

   if (obj->destPort > 0)
   {
      snprintf(dstPort, sizeof(dstPort), "th dport %d", obj->destPort);
   }

   if (obj->protocol > 0)
   {
      snprintf(proto, sizeof(proto), "%s %d", (ipver==4)?"ip protocol":"ip6 nexthdr", obj->protocol);
   }

   if (isFWS)
   {
      remove_nft_rules_by_comment(family_table, chain, comment);
      if (isEnable)
      {
         snprintf(cmd, sizeof(cmd), "nft 'insert rule %s %s %s %s %s %s %s %s %s %s comment \"%s\"' 2>/dev/null",
                family_table, chain, srcIf, dstIf, srcIP, dstIP, proto, srcPort,
                dstPort, target, comment);
         ret = runCmd(cmd);
         return ret;
      }
   }
   else
   {
      remove_nft_rules_by_comment(family_table, "Forward", comment);

      if (isEnable)
      {
         snprintf(cmd, sizeof(cmd), "nft 'insert rule %s Forward %s %s %s %s %s %s %s %s comment \"%s\"' 2>/dev/null",
                  family_table, srcIf, dstIf, srcIP, dstIP, proto, srcPort,
                  dstPort, target, comment);
         ret = runCmd(cmd);
      }
   }
#endif

   cmsLog_debug("exit: %s", cmd);
   updateLastChange();

   return ret;
}

int rutfirewall_enableChain_dev2(const InstanceIdStack *chainIidStack,
                                 UBOOL8 isEnable)
{
   /* walk through all rule objs and do configuration */
   Dev2FirewallChainRuleObject *ruleobj = NULL;
   InstanceIdStack ruleIidStack = EMPTY_INSTANCE_ID_STACK;

   cmsLog_debug("enter");
   while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_FIREWALL_CHAIN_RULE, 
                     chainIidStack, &ruleIidStack, 
                     OGF_NO_VALUE_UPDATE, (void **)&ruleobj) == CMSRET_SUCCESS)
   {
      if (ruleobj->enable)
      {
         rutIpt_doFirewallChainRule_dev2(ruleobj, &ruleIidStack, isEnable);
      }
      cmsObj_free((void **) &ruleobj);
   }

   return 0;
}

int rutfirewall_setDefaultPolicy_dev2(const char *policy, UBOOL8 isEnable)
{
   char cmd[BUFLEN_128];

   cmsLog_debug("enter: policy<%s>", policy);
#ifndef SUPPORT_NF_TABLES
   if (!cmsUtl_strcmp(policy, MDMVS_DROP))
   {
      snprintf(cmd, sizeof(cmd), "iptables -w -%c FORWARD -j %s", isEnable?'A':'D', "DROP");
   }
   else if (!cmsUtl_strcmp(policy, MDMVS_ACCEPT))
   {
      snprintf(cmd, sizeof(cmd), "iptables -w -%c FORWARD -j %s", isEnable?'A':'D', "ACCEPT");
   }
   else
   {
      cmsLog_error("no support policy<%s>", policy);
      return 1;
   }
#else
   if (isEnable)
   {
      if (!cmsUtl_strcmp(policy, MDMVS_DROP))
      {
         snprintf(cmd, sizeof(cmd),
                  "nft chain ip ip_filter Forward '{policy %s;}'", "drop");
      }
      else if (!cmsUtl_strcmp(policy, MDMVS_ACCEPT))
      {
         snprintf(cmd, sizeof(cmd),
                  "nft chain ip ip_filter Forward '{policy %s;}'", "accept");
      }
      else
      {
         cmsLog_error("no support policy<%s>", policy);
         return 1;
      }
   }
   else
   {
      /* default is always accept */
      snprintf(cmd, sizeof(cmd),
               "nft chain ip ip_filter Forward '{policy %s;}'", "accept");
   }
#endif
   
   cmsLog_debug("cmd=%s", cmd);
   rut_doSystemAction("setDefaultPolicy", cmd);
   updateLastChange();

   return 0;
}

int rutfirewall_enableFirewall_dev2(const char *level, UBOOL8 isEnable)
{
   /*
    * 1. configure defaultpolicy
    * 2. call rutfirewall_enableChain_dev2 to configure all rules
    */
   Dev2FirewallLevelObject *levelobj = NULL;
   Dev2FirewallChainObject *chainobj = NULL;
   MdmPathDescriptor levelPathDesc;
   MdmPathDescriptor chainPathDesc;

   cmsLog_debug("level<%s> isEnable<%d>", level, isEnable);

   INIT_PATH_DESCRIPTOR(&levelPathDesc);
   if (cmsMdm_fullPathToPathDescriptor(level, &levelPathDesc) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", level);
      return 1;
   }
   else if (levelPathDesc.oid != MDMOID_DEV2_FIREWALL_LEVEL)
   {
      cmsLog_error("level %s is not a Firewall.Level (oid=%d)", level, levelPathDesc.oid);
      return 1;
   }

   if (cmsObj_get(levelPathDesc.oid, &levelPathDesc.iidStack, 0, (void **)&levelobj) != CMSRET_SUCCESS)
   {
      cmsLog_error("cannot get levelobj");
      return 1;
   }

   rutfirewall_setDefaultPolicy_dev2(levelobj->defaultPolicy, isEnable);

   INIT_PATH_DESCRIPTOR(&chainPathDesc);
   if (cmsMdm_fullPathToPathDescriptor(levelobj->chain, &chainPathDesc) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s", levelobj->chain);
      cmsObj_free((void **) &levelobj);
      return 1;
   }
   else if (chainPathDesc.oid != MDMOID_DEV2_FIREWALL_CHAIN)
   {
      cmsLog_error("levelobj->chain %s is not a Firewall.Chain (oid=%d)", levelobj->chain, chainPathDesc.oid);
      cmsObj_free((void **) &levelobj);
      return 1;
   }

   if (cmsObj_get(chainPathDesc.oid, &chainPathDesc.iidStack, 0, (void **)&chainobj) != CMSRET_SUCCESS)
   {
      cmsLog_error("cannot get chainobj");
      cmsObj_free((void **) &levelobj);
      return 1;
   }

   if (chainobj->enable)
   {
      rutfirewall_enableChain_dev2(&chainPathDesc.iidStack, isEnable);
   }

   cmsObj_free((void **) &levelobj);
   cmsObj_free((void **) &chainobj);

   return 0;
}

CmsRet rutfirewall_setupFwsChain(const char *chainName, 
                                 const char *table, const char *chain,
                                 UBOOL8 enable, int ipver)
{
   UBOOL8 isStandardChain = TRUE;
   char cmd[BUFLEN_256]={0};
   CmsRet ret = CMSRET_SUCCESS;

#ifndef SUPPORT_NF_TABLES
   /*
    * netfilter only support 4 tables:
    * filter/nat/mangle/raw
    */
   if (strcmp(table, "filter") && strcmp(table, "nat") &&
       strcmp(table, "mangle") && strcmp(table, "raw"))
   {
      cmsLog_error("invalid table<%s>", table);
      return CMSRET_INVALID_ARGUMENTS;
   }

   /*
    * netfilter has the following standard chain names:
    * PREROUTING/INPUT/FORWARD/OUTPUT/POSTROUTING
    */
   if (strcmp(chain, "PREROUTING") && strcmp(chain, "INPUT") &&
       strcmp(chain, "FORWARD") && strcmp(chain, "OUTPUT") && 
       strcmp(chain, "POSTROUTING"))
   {
      isStandardChain = FALSE;
   }

   /*
    * For a standard chain, create a dedicated chain for the container and
    * jump to it from the standard chain. This keeps the application vendor
    * specific rules grouped together, so the standard chain stays clean and
    * the rule priority is easier to adjust.
    *
    * IPv4 and IPv6 are both handled: ipver selects iptables or ip6tables.
    */
   if (enable)
   {
      snprintf(cmd, sizeof(cmd), "%s -w -t %s -N %s", (ipver==4)?"iptables":"ip6tables",
              table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
      if (ret != CMSRET_SUCCESS)
      {
         goto out;
      }

      if (isStandardChain)
      {
         /* FIXME: order */
         snprintf(cmd, sizeof(cmd), "%s -w -t %s -I %s -j %s",
                 (ipver==4)?"iptables":"ip6tables", table, chain, chainName);
         cmsLog_debug("cmd<%s>", cmd);
         ret = runCmd(cmd);
         if (ret != CMSRET_SUCCESS)
         {
            goto out;
         }
      }
   }
   else
   {
      if (isStandardChain)
      {
         snprintf(cmd, sizeof(cmd), "%s -w -t %s -D %s -j %s",
                 (ipver==4)?"iptables":"ip6tables", table, chain, chainName);
         cmsLog_debug("cmd<%s>", cmd);
         ret = runCmd(cmd);
         if (ret != CMSRET_SUCCESS)
         {
            goto out;
         }
      }
      else
      {
         /* FIXME: go through all iptables rules to delete any rule 
          * using this chain as a target.
          */
         cmsLog_notice("disable non-standard firewall chain which may be a target in other rules");
      }

      snprintf(cmd, sizeof(cmd), "%s -w -t %s -F %s", (ipver==4)?"iptables":"ip6tables",
              table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
      snprintf(cmd, sizeof(cmd), "%s -w -t %s -X %s", (ipver==4)?"iptables":"ip6tables",
              table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
   }
#else
   char family_table[BUFLEN_32]={0};
   char comment[BUFLEN_128]={0};

   /*
    * old iptables only support 4 tables:
    * filter/nat/mangle/raw
    */
   if (strcmp(table, "filter") && strcmp(table, "nat") &&
       strcmp(table, "mangle") && strcmp(table, "raw"))
   {
      cmsLog_error("invalid table<%s>", table);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (!genutil_validateCmdArg(chainName))
   {
      cmsLog_error("invalid chainName<%s>", chainName);
      return CMSRET_INVALID_ARGUMENTS;
   }

   /*
    * old iptables has the following standard chain names:
    * PREROUTING/INPUT/FORWARD/OUTPUT/POSTROUTING
    * bca nftables has the following standard chain names:
    * PREROUTING/INPUT/FORWARD/OUTPUT/POSTROUTING
    */
   if (strcmp(chain, "PREROUTING") && strcmp(chain, "INPUT") &&
       strcmp(chain, "FORWARD") && strcmp(chain, "OUTPUT") && 
       strcmp(chain, "POSTROUTING") &&
       strcmp(chain, "Forward") && strcmp(chain, "Input") &&
       strcmp(chain, "Output") && strcmp(chain, "Prerouting") &&
       strcmp(chain, "Postrouting"))
   {
      isStandardChain = FALSE;
   }

   /* if FWS is configured by iptables, filter/nat/mangle table is used
    * if FWS is configued by nft, the table name is specified directly
    */
   if (cmsUtl_strcmp(table, "filter") == 0)
   {
      snprintf(family_table, sizeof(family_table), "%s",
               (ipver==4)?"ip ip_filter" : "ip6 ip6_filter");
   }
   else if (cmsUtl_strcmp(table, "nat") == 0)
   {
      snprintf(family_table, sizeof(family_table), "%s",
               (ipver==4)?"ip ip_nat" : "ip6 ip6_nat");
   }
   else if (cmsUtl_strcmp(table, "mangle") == 0)
   {
      snprintf(family_table, sizeof(family_table), "%s",
               (ipver==4)?"ip ip_mangle" : "ip6 ip6_mangle");
   }
   else //configured by nft
   {
      snprintf(family_table, sizeof(family_table), "%s %s",
               (ipver==4)?"ip":"ip6", table);
   }

   snprintf(comment, sizeof(comment), "add %s to %s", chainName, chain);

   /*
    * For a standard chain, put the container rules in their own chain and
    * jump to it from the standard chain. That keeps the standard chain clean
    * and makes the rule priority easy to adjust.
    *
    * IPv6 needs nothing extra here: family_table above already holds the
    * right nft family ("ip" or "ip6") for ipver.
    */
   if (enable)
   {
      snprintf(cmd, sizeof(cmd), "nft add chain %s %s 2>/dev/null",
               family_table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
      if (ret != CMSRET_SUCCESS)
      {
         goto out;
      }

      if (isStandardChain)
      {
         snprintf(cmd, sizeof(cmd),
                  "nft 'insert rule %s %s jump %s comment \"%s\"' 2>/dev/null",
                  family_table, chain, chainName, comment);

         cmsLog_debug("cmd<%s>", cmd);
         ret = runCmd(cmd);
         if (ret != CMSRET_SUCCESS)
         {
            goto out;
         }
      }
   }
   else
   {
      if (isStandardChain)
      {
         remove_nft_rules_by_comment(family_table, chain, comment);
      }
      else
      {
         /* FIXME: go through all iptables rules to delete any rule 
          * using this chain as a target.
          */
         cmsLog_notice("disable non-standard firewall chain which may be a target in other rules");
      }

      snprintf(cmd, sizeof(cmd), "nft flush chain %s %s",
               family_table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
      snprintf(cmd, sizeof(cmd), "nft delete chain %s %s",
               family_table, chainName);
      cmsLog_debug("cmd<%s>", cmd);
      ret = runCmd(cmd);
   }
#endif

out:
   return ret;
}

/*
 * To determine if this level object is active:
 * 1. firewall.enable == TRUE
 * 2. firewall.config == advanced
 * 3. firewall.advancedLevel matches this level path
 */
static UBOOL8 isLevelObjActive(const InstanceIdStack *leveliidStack)
{
   InstanceIdStack iidStackFirewall = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallObject *firewallobj = NULL;
   UBOOL8 isActive = FALSE;

   if (cmsObj_get(MDMOID_DEV2_FIREWALL, &iidStackFirewall, 0, (void **)&firewallobj) != CMSRET_SUCCESS)
   {
      cmsLog_error("fail to get firewall object");
      return FALSE;
   }

   if (firewallobj->enable)
   {
      if (!cmsUtl_strcmp(firewallobj->config, MDMVS_ADVANCED))
      {
         char *levelFullPath = NULL;
         MdmPathDescriptor levelPathDesc;

         memset(&levelPathDesc, 0, sizeof(MdmPathDescriptor));
         levelPathDesc.oid = MDMOID_DEV2_FIREWALL_LEVEL;
         levelPathDesc.iidStack = *leveliidStack;

         if (cmsMdm_pathDescriptorToFullPathNoEndDot(&levelPathDesc, &levelFullPath) != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsMdm_pathDescriptorToFullPathNoEndDot error");
            goto out;
         }

         if (!cmsUtl_strcmp(levelFullPath, firewallobj->advancedLevel))
         {
            isActive = TRUE;
         }

         CMSMEM_FREE_BUF_AND_NULL_PTR(levelFullPath);
      }
   }

out:
   cmsObj_free((void **) &firewallobj);

   return isActive;
}

/* FIXME: targetchain is not supported!! */
/*
 * To determine if this chain object is active:
 * 1. firewall.enable == TRUE
 * 2. firewall.config == advanced
 * 3. firewall.advancedLevel.chain matches this chain path
 * 4. the object is active if it belongs to firewall service
 */
static UBOOL8 isChainObjActive(const InstanceIdStack *chainiidStack)
{
   InstanceIdStack iidStackFirewall = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallObject *firewallobj = NULL;
   UBOOL8 isActive = FALSE;

   cmsLog_debug("iidStack: %s", cmsMdm_dumpIidStack(chainiidStack));

   if (cmsObj_get(MDMOID_DEV2_FIREWALL, &iidStackFirewall, 0,
                  (void **)&firewallobj) != CMSRET_SUCCESS)
   {
      cmsLog_error("fail to get firewall object");
      return FALSE;
   }

   if (firewallobj->enable)
   {
      MdmPathDescriptor chainPathDesc;
      Dev2FirewallChainObject *chainObj = NULL;
      int forFWS;
      char containerName[CONT_CONTNAME_LEN_MAX]={0};
      char table[BUFLEN_8]={0};
      char chain[BUFLEN_16]={0};
      int ipver = -1;

      memset(&chainPathDesc, 0, sizeof(MdmPathDescriptor));
      chainPathDesc.oid = MDMOID_DEV2_FIREWALL_CHAIN;
      chainPathDesc.iidStack = *chainiidStack;

      if (cmsObj_get(chainPathDesc.oid, &chainPathDesc.iidStack, 0,
                     (void **)&chainObj) != CMSRET_SUCCESS)
      {
         cmsLog_notice("cannot get chainobj");
         goto out;
      }

      forFWS = isChainForFirewallService(chainObj, containerName,
                                         CONT_CONTNAME_LEN_MAX, &ipver,
                                         table, BUFLEN_8, chain, BUFLEN_16);
      cmsObj_free((void **) &chainObj);

      if (forFWS)
      {
         isActive = TRUE;
         goto out;
      }

      if (!cmsUtl_strcmp(firewallobj->config, MDMVS_ADVANCED))
      {
         Dev2FirewallLevelObject *levelobj = NULL;
         char *chainFullPath = NULL;
         MdmPathDescriptor levelPathDesc;

         if (cmsMdm_pathDescriptorToFullPathNoEndDot(&chainPathDesc,
                                             &chainFullPath) != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsMdm_pathDescriptorToFullPathNoEndDot error");
            goto out;
         }

         INIT_PATH_DESCRIPTOR(&levelPathDesc);
         if (cmsMdm_fullPathToPathDescriptor(firewallobj->advancedLevel,
                                            &levelPathDesc) != CMSRET_SUCCESS)
         {
            cmsLog_error("cmsMdm_fullPathToPathDescriptor fails for %s",
                         firewallobj->advancedLevel);
            CMSMEM_FREE_BUF_AND_NULL_PTR(chainFullPath);
            goto out;
         }
         else if (levelPathDesc.oid != MDMOID_DEV2_FIREWALL_LEVEL)
         {
            cmsLog_error("advancedLevel %s is not a Firewall.Level (oid=%d)",
                         firewallobj->advancedLevel, levelPathDesc.oid);
            CMSMEM_FREE_BUF_AND_NULL_PTR(chainFullPath);
            goto out;
         }

         if (cmsObj_get(levelPathDesc.oid, &levelPathDesc.iidStack, 0,
                        (void **)&levelobj) != CMSRET_SUCCESS)
         {
            cmsLog_notice("cannot get levelobj");
            CMSMEM_FREE_BUF_AND_NULL_PTR(chainFullPath);
            goto out;
         }

         if (!cmsUtl_strcmp(chainFullPath, levelobj->chain))
         {
            isActive = TRUE;
         }

         CMSMEM_FREE_BUF_AND_NULL_PTR(chainFullPath);
         cmsObj_free((void **)&levelobj);
      }
   }

out:
   cmsObj_free((void **) &firewallobj);

   return isActive;
}

/* FIXME: targetchain is not supported!! */
static UBOOL8 isRuleObjActive(const InstanceIdStack *ruleiidStack)
{
   UBOOL8 isActive = FALSE;
   InstanceIdStack chainIidStack = *ruleiidStack;
   Dev2FirewallChainObject *chainobj = NULL;

   cmsLog_debug("ruleiidStack: %s", cmsMdm_dumpIidStack(ruleiidStack));
   if (cmsObj_getAncestor(MDMOID_DEV2_FIREWALL_CHAIN,
                          MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                          &chainIidStack,
                          (void **) &chainobj) != CMSRET_SUCCESS)
   {
      cmsLog_error("cannot get chain obj");
      return FALSE;
   }

   cmsLog_debug("chainIidStack: %s", cmsMdm_dumpIidStack(&chainIidStack));
   if (chainobj->enable)
   {
      isActive = isChainObjActive(&chainIidStack);
   }

   cmsObj_free((void **) &chainobj);

   return isActive;
}

static CmsRet getChainPath(char *chainpath, UINT32 pathLen)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallChainObject *chainobj = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_debug("enter");

   if ((ret = cmsObj_addInstance(MDMOID_DEV2_FIREWALL_CHAIN, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to add Chain Instance, ret = %d", ret);
      return ret;
   }

   if ((ret = cmsObj_get(MDMOID_DEV2_FIREWALL_CHAIN, &iidStack, 0, (void **) &chainobj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get chainobj, ret = %d", ret);
      cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &iidStack);
      return ret;
   }

   ret = cmsObj_set(chainobj, &iidStack);
   cmsObj_free((void **) &chainobj);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to set chainobj. ret=%d", ret);
      cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &iidStack);
      return ret;
   }

   {
      char *fullPath=NULL;
      MdmPathDescriptor chainPathDesc;

      memset(&chainPathDesc, 0, sizeof(MdmPathDescriptor));
      chainPathDesc.oid = MDMOID_DEV2_FIREWALL_CHAIN;
      chainPathDesc.iidStack = iidStack;
      if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&chainPathDesc, &fullPath)) != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_pathDescriptorToFullPathNoEndDot returns error. ret=%d", ret);
         cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &iidStack);
         return ret;
      }

      cmsUtl_strncpy(chainpath, fullPath, pathLen);

      CMSMEM_FREE_BUF_AND_NULL_PTR(fullPath);
   }

   cmsLog_debug("chainpath<%s>", chainpath);
   return ret;
}

CmsRet rcl_dev2FirewallObject( _Dev2FirewallObject *newObj,
                const _Dev2FirewallObject *currObj,
                const InstanceIdStack *iidStack __attribute__((unused)),
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (newObj)
   {
      int len;

      len = cmsUtl_strlen(newObj->advancedLevel);
      if ((len > 0) && (newObj->advancedLevel[len-1] == '.'))
      {
         /* remove the end-dot before saving to mdm. */
         newObj->advancedLevel[len-1] = '\0';
      }
   }

   if (newObj && IS_EMPTY_STRING(newObj->lastChange))
   {
      char dateTimeBuf[BUFLEN_64]={0};

      /* set lastChange to start-up time */
      cmsTms_getXSIDateTime(0, dateTimeBuf, sizeof(dateTimeBuf));
      CMSMEM_REPLACE_STRING_FLAGS(newObj->lastChange, dateTimeBuf, mdmLibCtx.allocFlags);
   }

   if (newObj && newObj->enable)
   {
      if (currObj)
      {
         if (currObj->enable == FALSE)
         {
            cmsLog_debug("turn on firewall");
            /* Firewall is turned on */
            rutIpt_insertIpModules();
#ifdef SUPPORT_IPV6            
            rutIpt_insertIpModules6();
#endif            
            if (cmsUtl_strcmp(newObj->config, MDMVS_ADVANCED))
            {
               cmsLog_notice("Only advanced firewall is supported now");
               return ret;
            }

            rutfirewall_enableFirewall_dev2(newObj->advancedLevel, TRUE);
         }
         else if (cmsUtl_strcmp(newObj->config, currObj->config))
         {
            cmsLog_notice("runtime change config is not supported");
         }
         else if (cmsUtl_strcmp(newObj->advancedLevel, currObj->advancedLevel))
         {
            cmsLog_notice("runtime change advancedLevel is not supported");
         }
      }
      else
      {
         cmsLog_debug("bootup with firewall on");
         rutIpt_insertIpModules();
#ifdef SUPPORT_IPV6            
         rutIpt_insertIpModules6();
#endif     
         if (cmsUtl_strcmp(newObj->config, MDMVS_ADVANCED))
         {
            cmsLog_notice("Only advanced firewall is supported now");
            return ret;
         }
      }
   }
   else
   {
      if (newObj && currObj && (currObj->enable == TRUE))
      {
         /* Firewall is turned off */
         rutfirewall_enableFirewall_dev2(newObj->advancedLevel, FALSE);
      }
   }

   return ret;
}  /* rcl_dev2FirewallObject */

CmsRet rcl_dev2FirewallLevelObject( _Dev2FirewallLevelObject *newObj,
                const _Dev2FirewallLevelObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (ADD_NEW(newObj, currObj))
   {
      modifyNumFirewallLevelEntry(iidStack, 1);

      if (IS_EMPTY_STRING(newObj->chain))
      {
         /* 
          * When level object is created, an associated chain object needs to be
          * automatically created. 
          */
         char chainPath[MDM_SINGLE_FULLPATH_BUFLEN];

         if ((ret = getChainPath(chainPath, sizeof(chainPath))) == CMSRET_SUCCESS)
         {
            CMSMEM_REPLACE_STRING_FLAGS(newObj->chain, chainPath, mdmLibCtx.allocFlags);
         }
      }
   }
   else if(DELETE_EXISTING(newObj, currObj))
   {
      modifyNumFirewallLevelEntry(iidStack, -1);
   }

   /* level object can take action of default policy only if it is active */
   if (isLevelObjActive(iidStack))
   {
      cmsLog_debug("level obj active");
      if (newObj)
      {
         if (currObj)
         {
            rutfirewall_setDefaultPolicy_dev2(currObj->defaultPolicy, FALSE);
         }

         rutfirewall_setDefaultPolicy_dev2(newObj->defaultPolicy, TRUE);
      }
      else
      {
         rutfirewall_setDefaultPolicy_dev2(currObj->defaultPolicy, FALSE);
      }
   }

   return ret;
}  /* rcl_dev2FirewallLevelObject */

CmsRet rcl_dev2FirewallChainObject( _Dev2FirewallChainObject *newObj,
                const _Dev2FirewallChainObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   /* 
    * Chain object can take action based on its child rule objects 
    * only if this chain object is active 
    */
   if (ADD_NEW(newObj, currObj))
   {
      modifyNumFirewallChainEntry(iidStack, 1);
      return ret;
   }
   else if(DELETE_EXISTING(newObj, currObj))
   {
      modifyNumFirewallChainEntry(iidStack, -1);
   }

   if (isChainObjActive(iidStack))
   {
      int forFWS;
      char containerName[CONT_CONTNAME_LEN_MAX]={0};
      char table[BUFLEN_8]={0};
      char chain[BUFLEN_32]={0};
      int ipver = -1;

      cmsLog_debug("chain active");

      if (ENABLE_NEW_OR_ENABLE_EXISTING(newObj, currObj))
      {
         forFWS = isChainForFirewallService(newObj, containerName,
                                            CONT_CONTNAME_LEN_MAX, &ipver,
                                            table, BUFLEN_8, chain, BUFLEN_32);
         if (forFWS)
         {
            char chainName[BUFLEN_128]={0};

            /* 
             * Because max len of iptables target is 28, cannot use container
             * name in the chain name. To ensure uniqueness, iptables chain
             * name replace container name with chain object's instance ID
             */
            snprintf(chainName, sizeof(chainName), "fws.%s.%s.%u", table, chain,
                    PEEK_INSTANCE_ID(iidStack));
            ret = rutfirewall_setupFwsChain(chainName, table, chain, TRUE,
                                            ipver);
         }
         else
         {
            rutfirewall_enableChain_dev2(iidStack, TRUE);
         }
      }
      else if (DELETE_OR_DISABLE_EXISTING(newObj, currObj))
      {
         forFWS = isChainForFirewallService(currObj, containerName,
                                            CONT_CONTNAME_LEN_MAX, &ipver,
                                            table, BUFLEN_8, chain, BUFLEN_32);
         if (forFWS)
         {
            char chainName[BUFLEN_64]={0};

            /* 
             * Because max len of iptables target is 28, cannot use container
             * name in the chain name. To ensure uniqueness, iptables chain
             * name replace container name with chain object's instance ID
             */
            snprintf(chainName, sizeof(chainName), "fws.%s.%s.%u", table, chain,
                    PEEK_INSTANCE_ID(iidStack));
            ret = rutfirewall_setupFwsChain(chainName, table, chain, FALSE,
                                            ipver);
         }
         else
         {
            rutfirewall_enableChain_dev2(iidStack, FALSE);
         }
      }
   }

   return ret;
}  /* rcl_dev2FirewallChainObject */

CmsRet rcl_dev2FirewallChainRuleObject( _Dev2FirewallChainRuleObject *newObj,
                const _Dev2FirewallChainRuleObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam __attribute__((unused)),
                CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (ADD_NEW(newObj, currObj))
   {
      modifyNumFirewallRuleEntry(iidStack, 1);
      return ret;
   }
   else if(DELETE_EXISTING(newObj, currObj))
   {
      modifyNumFirewallRuleEntry(iidStack, -1);
   }

   /* Rule object can take action only if parent Chain object is active */
   if (isRuleObjActive(iidStack))
   {
      if (ENABLE_NEW_OR_ENABLE_EXISTING(newObj, currObj))
      {
         ret = rutIpt_doFirewallChainRule_dev2(newObj, iidStack, TRUE);
         CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_ENABLED,
                                     mdmLibCtx.allocFlags);
      }
      else if (POTENTIAL_CHANGE_OF_EXISTING(newObj, currObj))
      {
         ret = rutIpt_doFirewallChainRule_dev2(currObj, iidStack, FALSE);
         ret = rutIpt_doFirewallChainRule_dev2(newObj, iidStack, TRUE);
      }
      else if (DELETE_OR_DISABLE_EXISTING(newObj, currObj))
      {
         if (currObj->enable)
         {
            ret = rutIpt_doFirewallChainRule_dev2(currObj, iidStack, FALSE);
         }

         if (newObj != NULL)
         {
            CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_DISABLED,
                                        mdmLibCtx.allocFlags);
         }
      }
   }
   else
   {
      if (newObj != NULL)
      {
         CMSMEM_REPLACE_STRING_FLAGS(newObj->status, MDMVS_DISABLED,
                                     mdmLibCtx.allocFlags);
      }
   }

   return ret;
}  /* rcl_dev2FirewallChainRuleObject */




CmsRet rcl_dev2FirewallExceptionObject(_Dev2FirewallExceptionObject *newObj,
				const _Dev2FirewallExceptionObject *currObj,
				const InstanceIdStack *iidStack __attribute__((unused)),
				char **errorParam __attribute__((unused)),
				CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;

   if (CMSRET_SUCCESS != (ret = rut_validateObjects(newObj, currObj))) {
	  return ret;
   }

   return ret;
} /* rcl_dev2FirewallExceptionObject */


CmsRet rcl_dev2FirewallExceptionRuleObject(_Dev2FirewallExceptionRuleObject *newObj,
				const _Dev2FirewallExceptionRuleObject *currObj,
				const InstanceIdStack *iidStack,
				char **errorParam __attribute__((unused)),
				CmsRet *errorCode __attribute__((unused)))
{
   CmsRet ret = CMSRET_SUCCESS;
   InstanceIdStack parentIidStack = *iidStack;
   _Dev2FirewallExceptionObject *exceptionObj = NULL;
   char ifName[CMS_IFNAME_LENGTH]={0};
   char ipvxServiceStatus[BUFLEN_32]={0};
   UINT32 ipvx=0;
   UBOOL8 prevHideObjectsPendingDelete;

   cmsLog_debug("Entered: newObj=%p currObj=%p iidStack=%s",
                newObj, currObj, cmsMdm_dumpIidStack(iidStack));


   /* We need the ifName and possibly the ipvxServiceStatus for both runtime
    * changes (currObj != NULL) and boot restoration (currObj == NULL).
    * Get those first so the rest of the logic is easier to follow.
    */
   if (newObj != NULL || currObj != NULL)
   {
      /* in case this is a delete, we still want to see our ancestor obj */
      prevHideObjectsPendingDelete = mdmLibCtx.hideObjectsPendingDelete;
      mdmLibCtx.hideObjectsPendingDelete = FALSE;

      // the interface name for this rule is in the ancestor obj
      if ((ret = cmsObj_getAncestor(MDMOID_DEV2_FIREWALL_EXCEPTION,
                                    MDMOID_DEV2_FIREWALL_EXCEPTION_RULE,
                                    &parentIidStack,
                                (void **) &exceptionObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get Dev2FirewallExceptionObject. ret=%d", ret);
      }
      else
      {
         if (IS_EMPTY_STRING(exceptionObj->IPInterface) && newObj == NULL)
         {
            /* delete case without proper interface name setup:
             * simply delete this rule object without firewall rule setup
             */
            cmsLog_debug("delete rule obj without ifName setup");
         }
         else
         {
            /* convert IP interface fullpath to ifName */
            ret = qdmIntf_fullPathToIntfnameLocked_dev2(exceptionObj->IPInterface,
                                                        ifName);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to get ifName on %s. ret=%d",
                            exceptionObj->IPInterface  ,ret);
            }
            else
            {
               /* got ifName, now if this could be an activate, get ipvxServiceStatus */
               if (newObj && newObj->enable)
               {
                  ipvx = (*(newObj->IPVersion) == '4') ? CMS_AF_SELECT_IPV4 :
                                                         CMS_AF_SELECT_IPV6;

                  qdmIpIntf_getIpvxServiceStatusFromFullPathLocked_dev2(
                                                     exceptionObj->IPInterface,
                                                     ipvx,
                                                     ipvxServiceStatus,
                                                     sizeof(ipvxServiceStatus));
               }
            }
         }
         /* we are done with this object. free it now before we forget. */
         cmsObj_free((void **) &exceptionObj);
      }

      mdmLibCtx.hideObjectsPendingDelete = prevHideObjectsPendingDelete;

      if (ret != CMSRET_SUCCESS)
      {
         return ret;
      }
   }


   /*
    * Apply the firewall rule in these cases:
    * 1. Runtime add/edit: newObj != NULL && currObj != NULL && newObj->enable
    * 2. Boot restoration: newObj != NULL && currObj == NULL && newObj->enable
    */
   if (newObj != NULL && newObj->enable)
   {
      cmsLog_debug("Enable IP filter In on %s, ipvx=0x%x ServiceStatus=%s, currObj=%p",
                   ifName, ipvx, ipvxServiceStatus, currObj);

      /* XXX this RCL does not handle edits of existing firewall exceptions.
       * It would have to delete the existing one, and then add the new one
       * But how to add it at the exact same place as before?  iptables can
       * only insert at head or at end.  Maybe for firewall exceptions it
       * does not matter?  (always insert at head)
       */

      /* only need to check validity and duplicates if object changed,
       * usually from initially created obj to filled in obj by WebUI.
       */
      if (currObj != NULL && !rutIpt_isFirewallExceptionSame_dev2(newObj, currObj, ifName))
      {
         if (!rutIpt_isFirewallExceptionValid_dev2(newObj))
         {
            return CMSRET_INVALID_ARGUMENTS;
         }

         if (rutIpt_isDuplicateFirewallException_dev2(newObj, iidStack, ifName))
         {
            return CMSRET_INVALID_ARGUMENTS;
         }
      }

      /*
       * Add the FirewallException rule if:
       * - Boot restoration (currObj == NULL), OR
       * - IP interface state is SERVICESTARTING or SERVICEUP
       */
       if(currObj == NULL ||
          !cmsUtl_strcmp(ipvxServiceStatus, MDMVS_SERVICESTARTING) ||
          !cmsUtl_strcmp(ipvxServiceStatus, MDMVS_SERVICEUP))
       {
          cmsLog_debug("Adding firewall exception on %s (boot=%d)", ifName, (currObj == NULL));
          rutIpt_doFirewallExceptionRule_dev2(newObj,ifName,TRUE);
       }
   }
   else if (DELETE_OR_DISABLE_EXISTING(newObj, currObj))
   {
      if(currObj)
      {
         cmsLog_debug("Delete/Disable IP filter In on %s, filterName=%s",
                   ifName, currObj->filterName);

         /*
          * The set on the object from dalSec_addIpFilter could have failed.
          * In that case, filterName would be NULL, so don't take
          * any action since it was not put there in the first place.
          */
         if(currObj->filterName != NULL && !IS_EMPTY_STRING(ifName) )
         {
            cmsLog_debug("Deleting firewall exception on %s", ifName);
            rutIpt_doFirewallExceptionRule_dev2(currObj,ifName,FALSE);
         }
      }
   }

   return ret;

} /* rcl_dev2FirewallExceptionRuleObject */

#endif /* DMP_DEVICE2_SIMPLEFIREWALL_1 */
#endif /* DMP_DEVICE2_BASELINE_1 */

