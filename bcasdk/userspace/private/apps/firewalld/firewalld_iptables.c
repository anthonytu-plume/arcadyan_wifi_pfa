/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:standard 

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

#include <stdio.h>
#include <string.h>
#include <getopt.h>

#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "firewalld.h"

static struct option original_opts[] = {
    {.name = "append",        .has_arg = 1, .flag = 0, .val = 'A'},
    {.name = "delete",        .has_arg = 1, .flag = 0, .val = 'D'},
    {.name = "insert",        .has_arg = 1, .flag = 0, .val = 'I'},
    {.name = "flush",         .has_arg = 1, .flag = 0, .val = 'F'},
    {.name = "new-chain",     .has_arg = 1, .flag = 0, .val = 'N'},
    {.name = "delete-chain",  .has_arg = 1, .flag = 0, .val = 'X'},
    {.name = "source",        .has_arg = 1, .flag = 0, .val = 's'},
    {.name = "destination",   .has_arg = 1, .flag = 0, .val = 'd'},
    {.name = "src",           .has_arg = 1, .flag = 0, .val = 's'},
    {.name = "dst",           .has_arg = 1, .flag = 0, .val = 'd'},
    {.name = "protocol",      .has_arg = 1, .flag = 0, .val = 'p'},
    {.name = "in-interface",  .has_arg = 1, .flag = 0, .val = 'i'},
    {.name = "jump",          .has_arg = 1, .flag = 0, .val = 'j'},
    {.name = "table",         .has_arg = 1, .flag = 0, .val = 't'},
    {.name = "match",         .has_arg = 1, .flag = 0, .val = 'm'},
    {.name = "out-interface", .has_arg = 1, .flag = 0, .val = 'o'},
    {.name = "line-numbers",  .has_arg = 0, .flag = 0, .val = '0'},
    {.name = "sport",         .has_arg = 1, .flag = 0, .val = '1'},
    {.name = "source-port",   .has_arg = 1, .flag = 0, .val = '1'},
    {.name = "dport",         .has_arg = 1, .flag = 0, .val = '2'},
    {.name = "destination-port", .has_arg = 1, .flag = 0, .val = '2'},
    {0, 0, 0, 0},
};

typedef enum
{
   FWS_IPTABLES_ADD_CHAIN  = 0,
   FWS_IPTABLES_DEL_CHAIN,
   FWS_IPTABLES_FLUSH_CHAIN,
   FWS_IPTABLES_APPEND_RULE,
   FWS_IPTABLES_INSERT_RULE,
   FWS_IPTABLES_DEL_RULE,
   FWS_IPTABLES_MAX,
} FwsIptablesOps_t;


static void generateFwsChainName(const char *tableName, const char *chainName,
                                 const char *container,char *fwsChain, int len,
                                 int ipver)
{
   if (!fwsChain)
   {
      cmsLog_error("fwsChain null");
      return;
   }

    snprintf(fwsChain, len, "fws.%s.%s.%s.%d", tableName, chainName, container,
             ipver);
    cmsLog_debug("fwsChain<%s>", fwsChain);
}

static UBOOL8 isChainExist(const char *fwsChain, InstanceIdStack *chainIidStack)
{
   UBOOL8 found = FALSE;
   Dev2FirewallChainObject *chainObj = NULL;

   INIT_INSTANCE_ID_STACK(chainIidStack);

   while (!found && cmsObj_getNextFlags(MDMOID_DEV2_FIREWALL_CHAIN,
                                        chainIidStack, OGF_NO_VALUE_UPDATE,
                                        (void **) &chainObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(chainObj->name, fwsChain) == 0)
      {
         found = TRUE;
      }
      cmsObj_free((void **)&chainObj);
   }

   cmsLog_debug("fwsChain<%s> found<%d>", fwsChain, found);
   return found;
}

static UBOOL8 isRuleExist(const InstanceIdStack *chainIidStack,
                          const char *saddr, const char *daddr,
                          SINT32 proto, SINT32 sport, SINT32 dport,
                          const char *inIfname, const char *outIfname,
                          const char *target, int ipver,
                          InstanceIdStack *ruleIidStack)
{
   UBOOL8 found=FALSE;
   Dev2FirewallChainRuleObject *ruleobj = NULL;

   cmsLog_debug("chainIid<%s> saddr/sport/sIf<%s/%d/%s>",
                cmsMdm_dumpIidStack(chainIidStack), saddr, sport, inIfname);
   cmsLog_debug("daddr/dport/dIf/proto/target<%s/%d/%s/%d/%s>",
                daddr, dport, outIfname, proto, target);

   INIT_INSTANCE_ID_STACK(ruleIidStack);
   while (!found &&cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                     chainIidStack, ruleIidStack,
                     OGF_NO_VALUE_UPDATE, (void **)&ruleobj) == CMSRET_SUCCESS)
   {
      if (ruleobj->IPVersion == ipver && ruleobj->protocol == proto &&
          ruleobj->sourcePort == sport && ruleobj->destPort == dport &&
          !strcmp(ruleobj->sourceIP, saddr) &&
          !strcmp(ruleobj->destIP, daddr) && !strcmp(ruleobj->target, target) &&
          !strcmp(ruleobj->sourceInterface, inIfname) &&
          !strcmp(ruleobj->destInterface, outIfname))
      {
         found = TRUE;
      }
      cmsObj_free((void **) &ruleobj);
   }

   cmsLog_debug("found<%d>", found);
   return found;
}

static UBOOL8 isStandardChainName(const char *chain)
{
   UBOOL8 standard = TRUE;

   if (!chain)
   {
      return FALSE;
   }

   if (strcmp(chain, "PREROUTING") && strcmp(chain, "POSTROUTING") &&
       strcmp(chain, "INPUT") && strcmp(chain, "FORWARD") &&
       strcmp(chain, "OUTPUT"))
   {
      standard = FALSE;
   }

   cmsLog_debug("standard<%d>", standard);
   return standard;
}

UBOOL8 isValidTableName(const char *table)
{
   UBOOL8 valid = TRUE;

   if (!table)
   {
      return FALSE;
   }

   if (strcmp(table, "filter") && strcmp(table, "nat") &&
       strcmp(table, "mangle") && strcmp(table, "raw"))
   {
      valid = FALSE;
   }

   return valid;
}

static void updateTarget(const char *table, const char *container,
                         const char *target, int ipversion,
                         char *newTarget, int len)
{
   InstanceIdStack chainIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallChainObject *chainObj = NULL;
   UBOOL8 found = FALSE;

   while (!found && cmsObj_getNextFlags(MDMOID_DEV2_FIREWALL_CHAIN,
                                        &chainIidStack, OGF_NO_VALUE_UPDATE,
                                        (void **) &chainObj) == CMSRET_SUCCESS)
   {
      if (strcmp(chainObj->creator, MDMVS_OTHER) == 0)
      {
         char chainObjName[BUFLEN_128]={0};
         char tableName[BUFLEN_8]={0};
         char containerName[CONT_CONTNAME_LEN_MAX]={0};
         char chainName[BUFLEN_32]={0};
         int ipver = 4;
         char *string = chainObjName;
         char *token;
         int idx = 0;

         strncpy(chainObjName, chainObj->name, sizeof(chainObjName)-1);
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
                     continue;
                  }
                  break;
               case 1:
                  strncpy(tableName, token, sizeof(tableName)-1);
                  tableName[sizeof(tableName)-1] = '\0';
                  break;
               case 2:
                  strncpy(chainName, token, sizeof(chainName)-1);
                  chainName[sizeof(chainName)-1] = '\0';
                  break;
               case 3:
                  strncpy(containerName, token, sizeof(containerName)-1);
                  containerName[sizeof(containerName)-1] = '\0';
                  break;
               case 4:
                  ipver = atoi(token);
                  break;
               default:
                 cmsLog_notice("invalid format for FWS name");
                 continue;
            }

            idx++;
         }

         if (!strcmp(table, tableName) && !strcmp(containerName, container) &&
             !strcmp(target, chainName) && (ipver == ipversion))
         {
            found = TRUE;
            snprintf(newTarget, len, "fws.%s.%s.%u", table, target,
                     PEEK_INSTANCE_ID(&chainIidStack));
         }
      }

      cmsObj_free((void **)&chainObj);
   }

   if (!found)
   {
      strncpy(newTarget, target, len);
   }
}

static CmsRet ifnameToFullpath(char *ifname, int len)
{
   CmsRet ret = CMSRET_SUCCESS;

   if (!IS_EMPTY_STRING(ifname))
   {
      UBOOL8 found = FALSE;
      Dev2IpInterfaceObject *obj = NULL;
      InstanceIdStack tmpIidStack;

      INIT_INSTANCE_ID_STACK(&tmpIidStack);

      while (!found &&
             cmsObj_getNextFlags(MDMOID_DEV2_IP_INTERFACE, &tmpIidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **) &obj) == CMSRET_SUCCESS)
      {
         if (!cmsUtl_strcmp(obj->name, ifname))
         {
            MdmPathDescriptor pathDesc;
            char *fullPathBuf = NULL;

            memset(&pathDesc, 0, sizeof(MdmPathDescriptor));
            pathDesc.oid = MDMOID_DEV2_IP_INTERFACE;
            pathDesc.iidStack = tmpIidStack;

            if ((ret = cmsMdm_pathDescriptorToFullPathNoEndDot(&pathDesc, &fullPathBuf)) == CMSRET_SUCCESS)
            {
               cmsUtl_strncpy(ifname, fullPathBuf, len);
               CMSMEM_FREE_BUF_AND_NULL_PTR(fullPathBuf);
            }
            else
            {
               cmsLog_error("cmsMdm_fullPathToPathDescriptor failed ret<%d>",
                            ret);
            }

            found = TRUE;
         }

         cmsObj_free((void **)&obj);
      }
   }

   return ret;
}

SpdRet fwsIptables_set(const char *rule, const char *container)
{
   int argc = 0;
   char *argv[32];
   char *string, *token;
   char str[BUFLEN_512]={0};
   int c, ipver;
   FwsIptablesOps_t op = FWS_IPTABLES_MAX;
   char chainName[BUFLEN_16]={0};
   char tableName[BUFLEN_8]="filter"; //default table is filter
   char proto[BUFLEN_16]={0};
   char inIfname[CMS_MAX_FULLPATH_LENGTH]={0};
   char outIfname[CMS_MAX_FULLPATH_LENGTH]={0};
   char saddr[CMS_IPADDR_LENGTH+3]={0};
   char daddr[CMS_IPADDR_LENGTH+3]={0};
   char target[BUFLEN_32]={0};
   char newTarget[BUFLEN_32]={0};
   char sport[BUFLEN_8]={0};
   char dport[BUFLEN_8]={0};
   char fwsChain[BUFLEN_128]={0};
   InstanceIdStack chainIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2FirewallChainObject *chainObj = NULL;
   CmsRet cmsRet;
   SpdRet ret = SPDRET_SUCCESS;

   strncpy(str, rule, sizeof(str)-1);
   str[sizeof(str)-1] ='\0';
   string = str;
   optind = 1;
   while (string != NULL)
   {
      token = strsep(&string, " ");
      if (argc >= (int)(sizeof(argv)/sizeof(argv[0])) - 1)
      {
         cmsLog_error("rule<%s> has too many tokens", rule);
         return SPDRET_INVALID_ARGUMENT;
      }
      argv[argc++] = token;
   }
   argv[argc] = 0;
   if (strcmp(argv[0], "iptables") == 0)
   {
      ipver = 4;
   }
   else if (strcmp(argv[0], "ip6tables") == 0)
   {
      ipver = 6;
   }
   else
   {
      cmsLog_error("cmd<%s> not supported", argv[0]);
      return SPDRET_INVALID_ARGUMENT;
   }

   while ((c = getopt_long(argc, argv,
           "-:A:D:I:F:N:X:o:p:s:d:j:i:t:m:", original_opts, NULL)) != -1)
   {
      switch (c)
      {
         case 'N':
            op = FWS_IPTABLES_ADD_CHAIN;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 'X':
            op = FWS_IPTABLES_DEL_CHAIN;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 'F':
            op = FWS_IPTABLES_FLUSH_CHAIN;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 'A':
            op = FWS_IPTABLES_APPEND_RULE;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 'D':
            op = FWS_IPTABLES_DEL_RULE;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 'I':
            op = FWS_IPTABLES_INSERT_RULE;
            strncpy(chainName, optarg, sizeof(chainName)-1);
            chainName[sizeof(chainName)-1] = '\0';
            break;
         case 't':
            strncpy(tableName, optarg, sizeof(tableName)-1);
            tableName[sizeof(tableName)-1] = '\0';
            break;
         case 'p':
            strncpy(proto, optarg, sizeof(proto)-1);
            proto[sizeof(proto)-1] = '\0';
            break;
         case 's':
            strncpy(saddr, optarg, sizeof(saddr)-1);
            saddr[sizeof(saddr)-1] = '\0';
            break;
         case 'd':
            strncpy(daddr, optarg, sizeof(daddr)-1);
            daddr[sizeof(daddr)-1] = '\0';
            break;
         case 'i':
            strncpy(inIfname, optarg, sizeof(inIfname)-1);
            inIfname[sizeof(inIfname)-1] = '\0';
            break;
         case 'o':
            strncpy(outIfname, optarg, sizeof(outIfname)-1);
            outIfname[sizeof(outIfname)-1] = '\0';
            break;
         case 'j':
            strncpy(target, optarg, sizeof(target)-1);
            target[sizeof(target)-1] = '\0';
            break;
         case '1':
            strncpy(sport, optarg, sizeof(sport)-1);
            sport[sizeof(sport)-1] = '\0';
            break;
         case '2':
            strncpy(dport, optarg, sizeof(dport)-1);
            dport[sizeof(dport)-1] = '\0';
            break;
         case ' ':
            break;
         default:
            cmsLog_error("option<%s> not supported", optarg);
            return SPDRET_INVALID_ARGUMENT;
      }
   }

   cmsLog_debug("op<%d> table<%s> chain<%s> jump<%s> proto<%s> in<%s> out<%s>",
                op, tableName, chainName, target, proto, inIfname, outIfname);
   cmsLog_debug("saddr<%s> daddr<%s> sport<%s> dport<%s>",
                saddr, daddr, sport, dport);

   if ((cmsRet = cmsLck_acquireLockWithTimeout(FIREWALLD_LOCK_TIMEOUT)) !=
        CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", cmsRet);
      cmsLck_dumpInfo();
      return SPDRET_INTERNAL_ERROR;
   }

   /* Convert interface name to fullpath to IP.Interface entry */
   if ((cmsRet = ifnameToFullpath(inIfname, sizeof(inIfname))) != CMSRET_SUCCESS)
   {
      cmsLck_releaseLock();
      cmsLog_error("failed to get IP.Interface path for inIfname<%s>", inIfname);
      return SPDRET_INTERNAL_ERROR;
   }

   if ((cmsRet = ifnameToFullpath(outIfname, sizeof(outIfname))) != CMSRET_SUCCESS)
   {
      cmsLck_releaseLock();
      cmsLog_error("failed to get IP.Interface path for outIfname<%s>", outIfname);
      return SPDRET_INTERNAL_ERROR;
   }

   switch (op)
   {
      case FWS_IPTABLES_ADD_CHAIN:
      {
         InstanceIdStack tmpIidStack;

         generateFwsChainName(tableName, chainName, container,
                              fwsChain, sizeof(fwsChain), ipver);

         if (isChainExist(fwsChain, &tmpIidStack))
         {
            cmsLog_debug("ADD_CHAIN: table/chain/container<%s/%s/%s> exists",
                         tableName, chainName, container);
            goto out;
         }

         if ((cmsRet = cmsObj_addInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                       &chainIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("fail adding MDMOID_DEV2_FIREWALL_CHAIN %d", cmsRet);
            ret = SPDRET_INTERNAL_ERROR;
            goto out;
         }

         if((cmsRet=cmsObj_setNonpersistentInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                    &chainIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("set Nonpersistent flag failed, ret %d", cmsRet);
            cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack);
            ret = SPDRET_INTERNAL_ERROR;
            goto out;
         }

         cmsRet = cmsObj_get(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack, 0,
                             (void **) &chainObj);
         if (cmsRet != CMSRET_SUCCESS)
         {
            cmsLog_error("fail getting MDMOID_DEV2_FIREWALL_CHAIN %d", cmsRet);

            cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack);
            ret = SPDRET_INTERNAL_ERROR;
            goto out;
         }

         chainObj->enable = TRUE;
         REPLACE_STRING_IF_NOT_EQUAL(chainObj->creator, MDMVS_OTHER);
         REPLACE_STRING_IF_NOT_EQUAL(chainObj->name, fwsChain);

         if ((cmsRet = cmsObj_set(chainObj, &chainIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("set firewall.chain obj failed, ret=%d", cmsRet);
            cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack);
            ret = SPDRET_INTERNAL_ERROR;
         }

         cmsObj_free((void **) &chainObj);

         break;
      }
      case FWS_IPTABLES_DEL_CHAIN:
      {
         generateFwsChainName(tableName, chainName, container,
                              fwsChain, sizeof(fwsChain), ipver);

         if (!isChainExist(fwsChain, &chainIidStack))
         {
            cmsLog_error("DEL_CHAIN: table/chain/container<%s/%s/%s> not exist",
                         tableName, chainName, container);
            ret = SPDRET_INVALID_ARGUMENT;
            goto out;
         }

         if ((cmsRet = cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                             &chainIidStack)) != CMSRET_SUCCESS)
         {
            cmsLog_error("fail to delete fwsChain");
            ret = SPDRET_INTERNAL_ERROR;
         }
         break;
      }
      case FWS_IPTABLES_FLUSH_CHAIN:
         break;
      case FWS_IPTABLES_APPEND_RULE:
      case FWS_IPTABLES_INSERT_RULE:
      {
         UBOOL8 standard;
         SINT32 srcPort=-1, dstPort=-1, protocol=-1;
         Dev2FirewallChainRuleObject *crule = NULL;
         InstanceIdStack ruleIidStack = EMPTY_INSTANCE_ID_STACK;

         if (!IS_EMPTY_STRING(proto))
         {
            if (!strcmp(proto, "tcp") || !strcmp(proto, "6"))
            {
               protocol = 6;
            }
            else if (!strcmp(proto, "udp") || !strcmp(proto, "17"))
            {
               protocol = 17;
            }
            else if (!strcmp(proto, "icmp") || !strcmp(proto, "1"))
            {
               protocol = 1;
            }
         }

         if (!IS_EMPTY_STRING(sport))
         {
            srcPort = atoi(sport);
         }

         if (!IS_EMPTY_STRING(dport))
         {
            dstPort = atoi(dport);
         }

         /* validate rule */
         if ((!IS_EMPTY_STRING(sport) && srcPort < 1) ||
             (!IS_EMPTY_STRING(dport) && dstPort < 1) ||
             (!IS_EMPTY_STRING(proto) && (protocol < 1)) ||
             IS_EMPTY_STRING(target))
         {
            cmsLog_error("invalid rule<%s>", rule);
            goto out;
         }

         generateFwsChainName(tableName, chainName, container,
                              fwsChain, sizeof(fwsChain), ipver);

         standard = isStandardChainName(chainName);
         if (!isChainExist(fwsChain, &chainIidStack))
         {
            if (!standard)
            {
               cmsLog_error("ADD_RULE: chain<%s/%s/%s> not exist",
                            tableName, chainName, container);
               ret = SPDRET_INVALID_ARGUMENT;
               goto out;
            }
            else
            {
               /* first rule for the standard chain. Create the chain! */
               cmsLog_debug("Adding chain object for standard chain");
               INIT_INSTANCE_ID_STACK(&chainIidStack);
               if ((cmsRet = cmsObj_addInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                       &chainIidStack)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("fail adding MDMOID_DEV2_FIREWALL_CHAIN %d",
                               cmsRet);
                  ret = SPDRET_INTERNAL_ERROR;
                  goto out;
               }

               if((cmsRet=cmsObj_setNonpersistentInstance(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("set Nonpersistent flag failed, ret %d", cmsRet);
                  cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                        &chainIidStack);
                  ret = SPDRET_INTERNAL_ERROR;
                  goto out;
               }

               cmsRet = cmsObj_get(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack,
                                   0, (void **) &chainObj);
               if (cmsRet != CMSRET_SUCCESS)
               {
                  cmsLog_error("fail getting MDMOID_DEV2_FIREWALL_CHAIN %d",
                               cmsRet);

                  cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                        &chainIidStack);
                  ret = SPDRET_INTERNAL_ERROR;
                  goto out;
               }

               chainObj->enable = TRUE;
               REPLACE_STRING_IF_NOT_EQUAL(chainObj->creator, MDMVS_OTHER);
               REPLACE_STRING_IF_NOT_EQUAL(chainObj->name, fwsChain);

               if ((cmsRet = cmsObj_set(chainObj, &chainIidStack)) !=
                    CMSRET_SUCCESS)
               {
                  cmsLog_error("set firewall.chain obj failed, ret=%d", cmsRet);
                  cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN,
                                        &chainIidStack);
                  ret = SPDRET_INTERNAL_ERROR;
               }

               cmsObj_free((void **) &chainObj);
            }
         }

         /*
          * target could be previously created chain. If so, need to update
          * the target to the new chain name
          */
         updateTarget(tableName, container, target,
                      ipver, newTarget, sizeof(newTarget));

         /* add rule object under chain object if not exists*/
         if (!isRuleExist(&chainIidStack, saddr, daddr, protocol, srcPort,
                          dstPort, inIfname, outIfname, newTarget, ipver,
                          &ruleIidStack))
         {
            ruleIidStack = chainIidStack;
            if ((cmsRet = cmsObj_addInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                          &ruleIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("add MDMOID_DEV2_FIREWALL_CHAIN_RULE failed %d",
                            cmsRet);
               ret = SPDRET_INTERNAL_ERROR;
               goto out;
            }

            if ((cmsRet = cmsObj_setNonpersistentInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE, &ruleIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("set Nonpersistent flag failed, ret %d", cmsRet);
               cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                     &ruleIidStack);
               ret = SPDRET_INTERNAL_ERROR;
               goto out;
            }

            cmsRet = cmsObj_get(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                &ruleIidStack, 0, (void **) &crule);
            if (cmsRet != CMSRET_SUCCESS)
            {
               cmsLog_error("get MDMOID_DEV2_FIREWALL_CHAIN_RULE failed %d",
                            cmsRet);

               cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                     &ruleIidStack);
               ret = SPDRET_INTERNAL_ERROR;
               goto out;
            }

            crule->enable = TRUE;
            crule->IPVersion = ipver;
            crule->protocol = protocol;
            crule->sourcePort = srcPort;
            crule->destPort = dstPort;
            REPLACE_STRING_IF_NOT_EQUAL(crule->sourceIP, saddr);
            REPLACE_STRING_IF_NOT_EQUAL(crule->destIP, daddr);
            REPLACE_STRING_IF_NOT_EQUAL(crule->sourceInterface, inIfname);
            REPLACE_STRING_IF_NOT_EQUAL(crule->destInterface, outIfname);
            REPLACE_STRING_IF_NOT_EQUAL(crule->target, newTarget);

            if ((cmsRet = cmsObj_set(crule, &ruleIidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("set MDMOID_DEV2_FIREWALL_CHAIN_RULE failed %d",
                            cmsRet);
               cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                     &ruleIidStack);
               ret = SPDRET_INTERNAL_ERROR;
            }

            cmsObj_free((void **) &crule);
         }
         else
         {
            cmsLog_debug("Rule exists");
         }
         break;
      }
      case FWS_IPTABLES_DEL_RULE:
      {
         generateFwsChainName(tableName, chainName, container,
                              fwsChain, sizeof(fwsChain), ipver);

         if (isChainExist(fwsChain, &chainIidStack))
         {
            InstanceIdStack ruleIidStack = EMPTY_INSTANCE_ID_STACK;
            SINT32 srcPort=-1, dstPort=-1, protocol=-1;

            if (!IS_EMPTY_STRING(proto))
            {
               if (!strcmp(proto, "tcp") || !strcmp(proto, "6"))
               {
                  protocol = 6;
               }
               else if (!strcmp(proto, "udp") || !strcmp(proto, "17"))
               {
                  protocol = 17;
               }
               else if (!strcmp(proto, "icmp") || !strcmp(proto, "1"))
               {
                  protocol = 1;
               }
            }

            if (!IS_EMPTY_STRING(sport))
            {
               srcPort = atoi(sport);
            }

            if (!IS_EMPTY_STRING(dport))
            {
               dstPort = atoi(dport);
            }

            updateTarget(tableName, container, target,
                         ipver, newTarget, sizeof(newTarget));

            if (isRuleExist(&chainIidStack, saddr, daddr, protocol, srcPort,
                             dstPort, inIfname, outIfname, newTarget, ipver,
                             &ruleIidStack))
            {
               cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                                     &ruleIidStack);
            }
            else
            {
               cmsLog_error("rule does not exist. rule<%s>", rule);
               ret = SPDRET_INVALID_ARGUMENT;
            }
         }
         else
         {
            cmsLog_error("chain of the rule does not exist. rule<%s>", rule);
            ret = SPDRET_INVALID_ARGUMENT;
         }
         break;
      }
      default:
         break;
   }

out:
   cmsLck_releaseLock();
   return ret;
}

CmsRet fwsIptables_containerDown(const char *containerName)
{
   CmsRet ret = CMSRET_SUCCESS;
   Dev2FirewallChainObject *chainObj = NULL;
   Dev2FirewallChainRuleObject *ruleobj = NULL;
   InstanceIdStack chainIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack ruleIidStack = EMPTY_INSTANCE_ID_STACK;
   char boundedName[256];

   if (IS_EMPTY_STRING(containerName) ||
       snprintf(boundedName, sizeof(boundedName), ".%s.", containerName) >=
        (int)sizeof(boundedName))
   {
      cmsLog_error("invalid containerName");
      return CMSRET_INVALID_ARGUMENTS;
   }

   if ((ret = cmsLck_acquireLockWithTimeout(FIREWALLD_LOCK_TIMEOUT)) !=
        CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return CMSRET_INTERNAL_ERROR;
   }

   /* Delete all rules with target for this container. Then delete the chain */
   while (cmsObj_getNextFlags(MDMOID_DEV2_FIREWALL_CHAIN_RULE,
                              &ruleIidStack, OGF_NO_VALUE_UPDATE,
                              (void **) &ruleobj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strstr(ruleobj->target, boundedName))
      {
         cmsLog_debug("rule with target<%s>", ruleobj->target);
         cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN_RULE, &ruleIidStack);
      }

      cmsObj_free((void **)&ruleobj);
   }

   while (cmsObj_getNextFlags(MDMOID_DEV2_FIREWALL_CHAIN,
                              &chainIidStack, OGF_NO_VALUE_UPDATE,
                              (void **) &chainObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strstr(chainObj->name, boundedName))
      {
         cmsLog_debug("container<%s> fwsChain<%s>", containerName,
                      chainObj->name);
         cmsObj_deleteInstance(MDMOID_DEV2_FIREWALL_CHAIN, &chainIidStack);
         INIT_INSTANCE_ID_STACK(&chainIidStack);
      }

      cmsObj_free((void **)&chainObj);
   }

   cmsLck_releaseLock();
   return ret;
}
