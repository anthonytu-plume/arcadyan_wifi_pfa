/*
#
#  Copyright 2011, Broadcom Corporation
#
# <:label-BRCM:2011:proprietary:standard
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
#ifdef SUPPORT_NF_TABLES
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>
#include <net/route.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/utsname.h>

#include "cms_core.h"
#include "cms_util.h"
#include "cms_qdm.h"
#include "rcl.h"
#include "rut_util.h"
#include "rut_iptables.h"
#include "device2/rut2_bridging.h"
#include "rut_lan.h"
#include "rut_upnp.h"
#include "rut_network.h"
#include "rut_virtualserver.h"
#include "rut_pmap.h"
#include "rut_wan.h"
#include "rut_ipsec.h"
#include "prctl.h"
#include "genutil_crc.h"
#include "genutil_validate.h"
#include "genutil_bcmstdlib_s.h"
#include <linux/bcm_skb_defines.h>
#include "rut_nftables.h"
#include "rut_qos_batch.h"

#define MAX_NAME_LEN 32
#define MAX_DEP_NUM  8
#define MAX_DIR_LEN  32

#define NFT_CHAIN_CACHE_MAX_ENTRIES    32
#define NFT_CHAIN_CACHE_MAX_DUMP_SIZE  (256 * 1024) /* 256 KB safety limit per chain dump */

typedef struct
{
   char family_table[BUFLEN_64];
   char chain[BUFLEN_64];
   char *dump;
   UINT32 dumpLen;
   UBOOL8 valid;
} NftChainCacheEntry;

static __thread NftChainCacheEntry s_chainCache[NFT_CHAIN_CACHE_MAX_ENTRIES];
static __thread UINT32 s_chainCacheCount = 0;

extern UBOOL8 isModuleInserted(char *moduleName);
extern void rutNft_insertModules();

// cmd : ex, "nft -a list chain bridge filter MacFilter"
static int get_nft_rule_handle_by_chain_name(const char * cmd, const char * chain_name)
{
   FILE * fp;
   int handle = -1;
  
   fp = popen(cmd, "r");
   if (fp)
   {
        char line_buff[BUFLEN_512] = { 0 };
        char *ch_ptr;
        
        while( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            if (cmsUtl_strstr(line_buff, chain_name))
            {
               ch_ptr = cmsUtl_strstr(line_buff, "#");
               sscanf(ch_ptr, "# handle %d", &handle);
               break;
            }
        }
        pclose(fp);        
    }
    return handle;
}


static void _delete_chain(const char *tableName, const char *chainName)
{
   char cmd[BUFLEN_256];

   if((tableName != NULL) && (chainName != NULL))
   {
      // flush usrChain
      snprintf(cmd, sizeof(cmd), "nft 'flush chain %s %s' 2>/dev/null", tableName, chainName);
      rut_doSystemAction("_delete_chain", cmd);

      // delete userChain
      snprintf(cmd, sizeof(cmd), "nft 'delete chain %s %s' 2>/dev/null", tableName, chainName);
      rut_doSystemAction("_delete_chain", cmd);         
   }
   return;
}

static void _delete_attached_chain(const char * tableName, const char * rootChain)
{
   FILE * fp;
   char cmd[BUFLEN_256];

   if((tableName != NULL) && (rootChain != NULL))
   {      
      snprintf(cmd, sizeof(cmd), "nft -a list chain %s %s 2>/dev/null", tableName, rootChain);

      fp = popen(cmd, "r");
      if (fp)
      {
        char line_buff[BUFLEN_512] = {0};
        char leafChain[BUFLEN_64] = {0};
        char *ch_ptr;
        int handle;
        
        while( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            // ex, jump t1 # handle 70
            if ((ch_ptr = cmsUtl_strstr(line_buff, "jump")))
            {
               sscanf(ch_ptr, "jump %s # handle %d", leafChain, &handle);

               //  nft delete rule by handle
               snprintf(cmd, sizeof(cmd), "nft 'delete rule %s %s handle %d' 2>/dev/null", tableName, rootChain, handle);
               rut_doSystemAction("_delete_attached_chain", cmd);

               _delete_chain(tableName, leafChain);
            }
        }
        pclose(fp);        
      }
   }
   return;
}

void remove_nft_user_chain(const char *baseChain, const char *userChain)
{
   char cmd[BUFLEN_256] = {0};
   char family_tableName[BUFLEN_64] = {0};
   int handle;
   char *ch_ptr;
   
   if((baseChain == NULL) || (userChain == NULL))
   {
         cmsLog_error("remove_nft_user_chain : error baseChain = %s, userChain = %s", baseChain, userChain);
         return;
   }

   snprintf(cmd, sizeof(cmd), "nft -a list chain %s  2>/dev/null", baseChain);
   if ((handle = get_nft_rule_handle_by_chain_name(cmd, userChain)) >= 0 )
   {
      //  nft delete rule by handle
      snprintf(cmd, sizeof(cmd), "nft 'delete rule %s handle %d' 2>/dev/null", baseChain, handle);
      rut_doSystemAction(userChain, cmd);

      // baseChain is now family + table (Ex, "inet filter Input", now "inet filter")
      cmsUtl_strlcpy(family_tableName, baseChain, sizeof(family_tableName));
      ch_ptr = strrchr(family_tableName, ' ');
      *ch_ptr = '\0';

      // delete chain attached to userChain
      _delete_attached_chain(family_tableName, userChain);

      // delete userChain
      _delete_chain(family_tableName, userChain);
   }
   return;
}

void rutNft_flushChainCache(void)
{
   UINT32 i;

   for (i = 0; i < s_chainCacheCount; i++)
   {
      if (s_chainCache[i].dump != NULL)
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(s_chainCache[i].dump);
      }
   }
   memset(s_chainCache, 0, sizeof(s_chainCache));
   s_chainCacheCount = 0;
}

static NftChainCacheEntry *rutNft_getChainCache(const char *family_tableName, const char *chainName)
{
   NftChainCacheEntry *entry = NULL;
   FILE *fp = NULL;
   char *buf = NULL;
   char cmd[BUFLEN_512];
   char line_buff[BUFLEN_512];
   UINT32 cap = 4096;
   UINT32 len = 0;
   UINT32 i;
   UBOOL8 truncated = FALSE;

   if (!rutQos_inBatchMode())
   {
      return NULL;
   }

   /* Search existing cache */
   for (i = 0; i < s_chainCacheCount; i++)
   {
      if (s_chainCache[i].valid &&
          cmsUtl_strcmp(s_chainCache[i].family_table, family_tableName) == 0 &&
          cmsUtl_strcmp(s_chainCache[i].chain, chainName) == 0)
      {
         return &s_chainCache[i];
      }
   }

   /* Not in cache - if table full, cannot cache */
   if (s_chainCacheCount >= NFT_CHAIN_CACHE_MAX_ENTRIES)
   {
      cmsLog_error("Chain cache full (%u entries), bypassing cache for %s %s",
                   s_chainCacheCount, family_tableName, chainName);
      return NULL;
   }

   /* Execute single popen to dump the chain */
   snprintf(cmd, sizeof(cmd), " nft -a list chain %s %s 2>/dev/null", family_tableName, chainName);
   fp = popen(cmd, "r");
   if (fp == NULL)
   {
      cmsLog_error("popen failed for %s", cmd);
      return NULL;
   }

   buf = cmsMem_alloc(cap, ALLOC_ZEROIZE);
   if (buf == NULL)
   {
      cmsLog_error("Failed to allocate chain cache buffer for %s %s", family_tableName, chainName);
      pclose(fp);
      return NULL;
   }

   while (fgets(line_buff, sizeof(line_buff), fp) != NULL)
   {
      UINT32 lineLen = (UINT32)strlen(line_buff);

      if (len + lineLen + 1 >= cap)
      {
         UINT32 newCap = cap * 2;
         char *newBuf = NULL;

         if (newCap > NFT_CHAIN_CACHE_MAX_DUMP_SIZE)
         {
            cmsLog_error("Chain dump exceeded max size (%u bytes) for %s %s",
                         NFT_CHAIN_CACHE_MAX_DUMP_SIZE, family_tableName, chainName);
            truncated = TRUE;
            break;
         }

         newBuf = cmsMem_realloc(buf, newCap);
         if (newBuf == NULL)
         {
            cmsLog_error("Failed to realloc chain cache buffer");
            truncated = TRUE;
            break;
         }
         buf = newBuf;
         cap = newCap;
      }

      memcpy(buf + len, line_buff, lineLen);
      len += lineLen;
      buf[len] = '\0';
   }
   pclose(fp);

   if (truncated)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
      return NULL;
   }

   /* Successfully read dump: commit new cache entry */
   entry = &s_chainCache[s_chainCacheCount++];
   cmsUtl_strlcpy(entry->family_table, family_tableName, sizeof(entry->family_table));
   cmsUtl_strlcpy(entry->chain, chainName, sizeof(entry->chain));
   entry->valid = TRUE;

   if (len > 0)
   {
      entry->dump = buf;
      entry->dumpLen = len;
   }
   else
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
      entry->dump = NULL;
      entry->dumpLen = 0;
   }

   return entry;
}

static int rutNft_removeRulesFromCachedDump(const char *caller,
                                            const char *family_tableName,
                                            const char *chainName,
                                            NftChainCacheEntry *entry,
                                            const char *searchPattern)
{
   char *p = entry->dump;
   char cmd[BUFLEN_512];
   int cnt = 0;

   if (p == NULL)
   {
      return 0;
   }

   while (p != NULL && *p != '\0')
   {
      char *lineEnd = strchr(p, '\n');
      char *match = NULL;

      if (lineEnd != NULL)
      {
         *lineEnd = '\0';
      }

      match = cmsUtl_strstr(p, searchPattern);
      if (match != NULL)
      {
         char *ch_ptr = cmsUtl_strstr(p, "# handle ");
         int handle = -1;

         if (ch_ptr == NULL)
         {
            ch_ptr = cmsUtl_strstr(p, "#");
         }

         if (ch_ptr != NULL && sscanf(ch_ptr, "# handle %d", &handle) == 1)
         {
            snprintf(cmd, sizeof(cmd), "nft delete rule %s %s handle %d 2>/dev/null",
                     family_tableName, chainName, handle);
            rutQos_doCommand(caller, cmd);
            cnt++;

            /* Invalidate comment in cached dump so this rule cannot match again */
            match[0] = 'd';
            match[1] = 'e';
            match[2] = 'l';
         }
      }

      if (lineEnd != NULL)
      {
         *lineEnd = '\n';
         p = lineEnd + 1;
      }
      else
      {
         break;
      }
   }

   return cnt;
}

static int rutNft_removeRulesByCommentInternal(const char *caller,
                                               const char *family_tableName,
                                               const char *chainName,
                                               const char *searchPattern)
{
   if (family_tableName == NULL || IS_EMPTY_STRING(family_tableName) ||
       chainName == NULL || IS_EMPTY_STRING(chainName))
   {
      return 0;
   }

   if (rutQos_inBatchMode())
   {
      NftChainCacheEntry *entry = rutNft_getChainCache(family_tableName, chainName);
      if (entry != NULL)
      {
         return rutNft_removeRulesFromCachedDump(caller, family_tableName, chainName, entry, searchPattern);
      }
   }

   /* Non-cached fallback path */
   FILE *fp;
   char cmd[BUFLEN_512];
   int cnt = 0;

   snprintf(cmd, sizeof(cmd), " nft -a list chain %s %s 2>/dev/null", family_tableName, chainName);
   fp = popen(cmd, "r");
   if (fp)
   {
      char line_buff[BUFLEN_512] = {0};
      char *ch_ptr;
      int handle;

      while (fgets(line_buff, sizeof(line_buff), fp) != NULL)
      {
         if (cmsUtl_strstr(line_buff, searchPattern))
         {
            ch_ptr = cmsUtl_strstr(line_buff, "# handle ");
            if (ch_ptr == NULL)
            {
               ch_ptr = cmsUtl_strstr(line_buff, "#");
            }
            if (ch_ptr != NULL && sscanf(ch_ptr, "# handle %d", &handle) == 1)
            {
               snprintf(cmd, sizeof(cmd), "nft delete rule %s %s handle %d 2>/dev/null",
                        family_tableName, chainName, handle);
               rutQos_doCommand(caller, cmd);
               cnt++;
            }
         }
      }
      pclose(fp);
   }
   return cnt;
}

/*
  Add / delete rule by comment (prefix/substring match)
  Ex,
  "nft 'insert rule ip ip_filter Forward iifname ppp0.1 ip daddr 192.168.1.2 counter accept comment dmz_accept'
  remove_nft_rules_by_comment("ip ip_filter", "Forward", "dmz");
  
  This function uses prefix matching: "dmz" matches "dmz_accept", "dmz_dnat", etc.
  For exact matching, use remove_nft_rules_by_comment_exact().
*/
int remove_nft_rules_by_comment(const char *family_tableName, const char *chainName, const char *comment)
{
   char searchPattern[BUFLEN_256];

   if ((comment == NULL) || (IS_EMPTY_STRING(comment)))
   {
      return 0;
   }

   // Prefix match: search for comment "xxx (without closing quote)
   // This matches "dmz" to "dmz_accept", "dmz_dnat", etc.
   snprintf(searchPattern, sizeof(searchPattern), "comment \"%s", comment);

   return rutNft_removeRulesByCommentInternal("remove_nft_rules_by_comment", family_tableName, chainName, searchPattern);
}

/*
  Add / delete rule by comment (exact match)
  Ex,
  "nft 'insert rule bridge br_filter Postrouting ... comment QosBrEgressMark1'
  remove_nft_rules_by_comment_exact("bridge br_filter", "Postrouting", "QosBrEgressMark1");
  
  This function uses exact matching: "QosBrEgressMark1" does NOT match "QosBrEgressMark17".
  For prefix/substring matching, use remove_nft_rules_by_comment().
*/
int remove_nft_rules_by_comment_exact(const char *family_tableName, const char *chainName, const char *comment)
{
   char searchPattern[BUFLEN_256];

   if ((comment == NULL) || (IS_EMPTY_STRING(comment)))
   {
      return 0;
   }

   // Exact match: search for comment "xxx" (with closing quote)
   // This ensures "QosBrEgressMark1" does NOT match "QosBrEgressMark17"
   snprintf(searchPattern, sizeof(searchPattern), "comment \"%s\"", comment);

   return rutNft_removeRulesByCommentInternal("remove_nft_rules_by_comment_exact", family_tableName, chainName, searchPattern);
}

#if 0
int isChainExist(char * tableName, char * chainName)
{
   FILE * fp;
   char cmd[BUFLEN_256];

   if((tableName == NULL) || (chainName == NULL))
   {  
      printf("isChainExist : error tableName = %s, chainName = %s\n", tableName, chainName);
      return -1;
   }
   
   snprintf(cmd, sizeof(cmd), "nft list table %s", tableName);
   printf("---isChainExist : cmd = %s, chainName = %s\n", cmd, chainName);
   
   fp = popen(cmd, "r");
   if (fp)
   {
        char line_buff[BUFLEN_512] = { 0 };
        
        while( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            //printf("--- line = %s", line_buff);
            if (cmsUtl_strstr(line_buff, chainName))
            {
               return 1;
            }
        }
        pclose(fp);        
    }
    return 0;
}
#endif

void rutIpt_deleteNatMasquerade(const char *ifName, const char *localSubnet, const char *localSubnetMask)
{
   char comment[BUFLEN_64];
   
   cmsLog_debug("ifname=%s localSubnet=%s localSubnetMask=%s", ifName, localSubnet, localSubnetMask);

   /* Delete current private subnet rule */
   snprintf(comment, sizeof(comment), "NatMasq_%s_%s_%s", ifName, localSubnet, localSubnetMask);
   remove_nft_rules_by_comment("ip ip_nat", "Postrouting", comment);

   return;
}

void rutIpt_insertNatMasquerade(const char *ifName, const char *localSubnet, const char *localSubnetMask)
{
   char cmd[CMS_IPADDR_LENGTH*2+CMS_IFNAME_LENGTH+BUFLEN_128];
   int zerobits = 0;
   struct sockaddr_in mask;
   uint32_t netmask;
   char comment[BUFLEN_64];
      
   cmsLog_debug("ifName=%s localSubnet=%s localSubnetMask=%s", ifName, localSubnet, localSubnetMask);

   // calculate 0 in localSubnetMask
   if (!inet_aton(localSubnetMask, &(mask.sin_addr)))
   {
      cmsLog_error("inet_aton conversion failed on %s", localSubnetMask);
      return;
   }
   netmask = htonl(mask.sin_addr.s_addr);
   while ((netmask & 0x1) == 0 && zerobits < 32) {
      netmask = netmask >> 1;
      zerobits++;
   }

   /* enable nat for the local private subnet only. */
   snprintf(comment, sizeof(comment), "NatMasq_%s_%s_%s", ifName, localSubnet, localSubnetMask);
   snprintf(cmd, sizeof(cmd),  "nft 'add rule ip ip_nat Postrouting oifname %s ip saddr %s/%d counter masquerade comment %s'", ifName, localSubnet, (32-zerobits), comment);
   rut_doSystemAction("insertNatMasq", cmd);        

   return;
}

void rutIpt_initIpSecPolicy(const char *ifName)
{
   char cmd[BUFLEN_256];

   // add user chain
   snprintf(cmd, sizeof(cmd), "nft 'add chain ip ip_filter IpsecPolicyInput_%s' 2>/dev/null", ifName);
   rut_doSystemAction("ipsecPolicy", cmd); 

   snprintf(cmd, sizeof(cmd), "nft 'add chain ip ip_filter IpsecPolicyFwd_%s' 2>/dev/null", ifName);
   rut_doSystemAction("ipsecPolicy", cmd); 

   snprintf(cmd, sizeof(cmd), "nft 'add chain ip ip_filter IpsecPolicyMangle_%s' 2>/dev/null", ifName);
   rut_doSystemAction("ipsecPolicy", cmd); 

   // add rule - jump to user chain
   snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_filter Input jump IpsecPolicyInput_%s ", ifName);
   rut_doSystemAction("ipsecPolicy", cmd);

   snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_filter Forward jump IpsecPolicyFwd_%s ", ifName);
   rut_doSystemAction("ipsecPolicy", cmd);

   snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_filter Prerouting jump IpsecPolicyMangle_%s ", ifName);
   rut_doSystemAction("ipsecPolicy", cmd);

   // allow isakmp
   snprintf(cmd, sizeof(cmd), "nft add rule ip ip_filter IpsecPolicyInput_%s iifname %s ip protocol 17 udp dport 500 counter accept", ifName, ifName);
   rut_doSystemAction("ipsecPolicy", cmd);

   // allow ah, esp
   // add rule ip filter INPUT iifname "eth4.1" ip protocol 50 counter accept
   snprintf(cmd, sizeof(cmd), "nft add rule ip ip_filter IpsecPolicyInput_%s iifname %s ip protocol {ah, esp} counter accept", ifName, ifName);
   rut_doSystemAction("ipsecPolicy", cmd);

   return;
}

void rutIpt_removeIpSecPolicy(const char *ifName)
{
   char baseChainName[BUFLEN_64], usrChainName[BUFLEN_64];
   char comment[BUFLEN_64];

   snprintf(usrChainName, sizeof(usrChainName), "IpsecPolicyInput_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "ip ip_filter Input");
   remove_nft_user_chain(baseChainName, usrChainName);

   snprintf(usrChainName, sizeof(usrChainName), "IpsecPolicyFwd_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "ip ip_filter Forward");
   remove_nft_user_chain(baseChainName, usrChainName);

   snprintf(usrChainName, sizeof(usrChainName), "IpsecPolicyMangle_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "ip ip_filter Prerouting");
   remove_nft_user_chain(baseChainName, usrChainName);

   /* Delete IPSec rules for this specific interface. IPSec rules are tagged
    * as "Ipsec_<ifName>_<connName>". Use trailing underscore to bound the
    * interface name and avoid prefix-matching sibling interfaces (e.g. ppp0.1). */
   snprintf(comment, sizeof(comment), "Ipsec_%s_", ifName);
   remove_nft_rules_by_comment("ip ip_nat", "Postrouting", comment);

   return;
}

void rutIpt_initFw(const char *ifName, UBOOL8 isWan, SINT32 domain)
{
   char cmd[BUFLEN_1024] = {0};
   char family_tableName[BUFLEN_32] = {0};
   
   snprintf(family_tableName, sizeof(family_tableName), "%s", (domain == PF_INET)? "ip ip_filter" : "ip6 ip6_filter");

#ifdef SUPPORT_NF_NAT
   // add user chain 
   snprintf(cmd, sizeof(cmd), "nft 'add chain %s FwInput_%s' 2>/dev/null", family_tableName, ifName);
   rut_doSystemAction("Fw", cmd); 
   
   // add rule to user chain
   snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s iifname %s ct state related,established counter accept", family_tableName, ifName, ifName);
   rut_doSystemAction("Fw", cmd);

   // add rule - jump to user chain
   snprintf(cmd, sizeof(cmd), "nft add rule %s Input jump FwInput_%s ", family_tableName, ifName);
   rut_doSystemAction("Fw", cmd);

   if (isWan)
   {
      // add user chain 
      snprintf(cmd, sizeof(cmd), "nft 'add chain %s FwFwd_%s' 2>/dev/null", family_tableName, ifName);
      rut_doSystemAction("Fw", cmd); 

      // add rule to user chain
      snprintf(cmd, sizeof(cmd), "nft add rule %s FwFwd_%s iifname %s ct state related,established counter accept", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);

      // add rule - jump to user chain
      snprintf(cmd, sizeof(cmd), "nft add rule %s Forward jump FwFwd_%s ", family_tableName, ifName);
      rut_doSystemAction("Fw", cmd);
   }
#endif

#ifdef SUPPORT_TR69C
   /*
    * This rule should be added to the FirewallExceptions object under 
    * a specific WANIPConnection or WANPPPConnection.  But for now, just add it
    * to all WAN interfaces.
    */
   snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s iifname %s tcp dport %d counter accept", family_tableName, ifName, ifName, TR69C_CONN_REQ_PORT);
   rut_doSystemAction("Fw", cmd);

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   /* for tr69c_2 */
   snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s iifname %s tcp dport %d counter accept", family_tableName, ifName, ifName, TR69C_2_CONN_REQ_PORT);
   rut_doSystemAction("Fw", cmd);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
#endif // SUPPORT_TR69C


#if defined(DMP_UDPECHO_1) || defined(DMP_DEVICE2_UDPECHO_1)
   {
      UBOOL8 enable = FALSE;
      char fullPathBuf[MDM_SINGLE_FULLPATH_BUFLEN]={0};
      UINT32 port=0;
      char intfName[CMS_IFNAME_LENGTH]={0};
      UINT32 l;
      
      qdmDiag_getUdpEchoCfg(&enable,fullPathBuf,&port);

      
      if (enable)
      {
         if (fullPathBuf[0])
         {
            /* ensure fullpath ends with . before conversion (not necessary?) */
            l = strlen(fullPathBuf);
            if ((fullPathBuf[l-1]) != '.' && l < sizeof(fullPathBuf) -1)
            {
               fullPathBuf[l] = '.';
               fullPathBuf[l + 1] = '\0';
            }
            
            if (qdmIntf_fullPathToIntfnameLocked(fullPathBuf, intfName) == CMSRET_SUCCESS)
            {
               snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s iifname %s udp dport %d counter accept", family_tableName, ifName, intfName, port);
            }
            else
            {
               cmsLog_error("Could not convert %s to intfName", fullPathBuf);
            }
         }
         else
         {
            snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s udp dport %d counter accept", family_tableName, ifName, port);

         }

         rut_doSystemAction("initFirewall", cmd);   
      }
   }
#endif /* (DMP_UDPECHO_1) || define(DMP_DEVICE2_UDPECHO_1) */


   /* Log malicious packets right before dropping them
    * setup intrusion detection, logging 6 packets per hour to avoid sync log flooding
    */
 
   snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwInput_%s iifname %s tcp flags & (fin|syn|rst|ack) == syn limit rate 6/hour burst 5 packets counter log prefix \"Intrusion -> \" level alert'", family_tableName, ifName, ifName);

   rut_doSystemAction("Fw", cmd);

   if (domain == PF_INET6)
   {
      snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwInput_%s iifname %s tcp flags & (fin|syn|rst|ack) == syn limit rate 6/hour burst 5 packets counter reject with icmpv6 type admin-prohibited'", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);

      /* logging 6 packets per hour to avoid init log flooding */
      snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwInput_%s iifname %s sctp chunk data missing sctp chunk init exists sctp chunk init-ack missing sctp chunk sack missing sctp chunk heartbeat missing sctp chunk heartbeat-ack missing sctp chunk abort missing sctp chunk shutdown missing sctp chunk shutdown-ack missing sctp chunk error missing sctp chunk cookie-echo missing sctp chunk cookie-ack missing sctp chunk ecne missing sctp chunk cwr missing sctp chunk shutdown-complete missing sctp chunk asconf-ack missing sctp chunk forward-tsn missing sctp chunk asconf missing limit rate 6/hour burst 5 packets counter log prefix \"Intrusion -> \" level alert'", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);
      snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwInput_%s iifname %s sctp chunk data missing sctp chunk init exists sctp chunk init-ack missing sctp chunk sack missing sctp chunk heartbeat missing sctp chunk heartbeat-ack missing sctp chunk abort missing sctp chunk shutdown missing sctp chunk shutdown-ack missing sctp chunk error missing sctp chunk cookie-echo missing sctp chunk cookie-ack missing sctp chunk ecne missing sctp chunk cwr missing sctp chunk shutdown-complete missing sctp chunk asconf-ack missing sctp chunk forward-tsn missing sctp chunk asconf missing limit rate 6/hour burst 5 packets counter reject with icmpv6 type admin-prohibited'", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);
   }
   
   /* diable everything else */
   snprintf(cmd, sizeof(cmd), "nft add rule %s FwInput_%s iifname %s counter drop", family_tableName, ifName, ifName);
   rut_doSystemAction("Fw", cmd);

   if (isWan)
   {
      snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwFwd_%s iifname %s tcp flags & (fin|syn|rst|ack) == syn limit rate 6/hour burst 5 packets counter log prefix \"Intrusion -> \" level alert'", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);

      if (domain == PF_INET6)
      {
         snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwFwd_%s iifname %s tcp flags & (fin|syn|rst|ack) == syn limit rate 6/hour burst 5 packets counter reject with icmpv6 type admin-prohibited'", family_tableName, ifName, ifName);
         rut_doSystemAction("Fw", cmd);

         /* logging 6 packets per hour to avoid init log flooding */
         snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwFwd_%s iifname %s sctp chunk data missing sctp chunk init exists sctp chunk init-ack missing sctp chunk sack missing sctp chunk heartbeat missing sctp chunk heartbeat-ack missing sctp chunk abort missing sctp chunk shutdown missing sctp chunk shutdown-ack missing sctp chunk error missing sctp chunk cookie-echo missing sctp chunk cookie-ack missing sctp chunk ecne missing sctp chunk cwr missing sctp chunk shutdown-complete missing sctp chunk asconf-ack missing sctp chunk forward-tsn missing sctp chunk asconf missing limit rate 6/hour burst 5 packets counter log prefix \"Intrusion -> \" level alert'", family_tableName, ifName, ifName);
         rut_doSystemAction("Fw", cmd);
         snprintf(cmd, sizeof(cmd), "nft 'add rule %s FwFwd_%s iifname %s sctp chunk data missing sctp chunk init exists sctp chunk init-ack missing sctp chunk sack missing sctp chunk heartbeat missing sctp chunk heartbeat-ack missing sctp chunk abort missing sctp chunk shutdown missing sctp chunk shutdown-ack missing sctp chunk error missing sctp chunk cookie-echo missing sctp chunk cookie-ack missing sctp chunk ecne missing sctp chunk cwr missing sctp chunk shutdown-complete missing sctp chunk asconf-ack missing sctp chunk forward-tsn missing sctp chunk asconf missing limit rate 6/hour burst 5 packets counter reject with icmpv6 type admin-prohibited'", family_tableName, ifName, ifName);
         rut_doSystemAction("Fw", cmd);
      }
   
      /* diable everything else */
      snprintf(cmd, sizeof(cmd), "nft add rule %s FwFwd_%s iifname %s counter drop", family_tableName, ifName, ifName);
      rut_doSystemAction("Fw", cmd);
   }

   return;
}

void rutIpt_removeFw(const char *ifName, UBOOL8 isIPv4)
{
   char baseChainName[BUFLEN_64] = {0}, usrChainName[BUFLEN_64] = {0};
   char family_tableName[BUFLEN_32] = {0};
   
   snprintf(family_tableName, sizeof(family_tableName), "%s", isIPv4 ? "ip ip_filter" : "ip6 ip6_filter");
   
   snprintf(usrChainName, sizeof(usrChainName), "FwInput_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "%s Input", family_tableName);
   remove_nft_user_chain(baseChainName, usrChainName);

   snprintf(usrChainName, sizeof(usrChainName), "FwFwd_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "%s Forward", family_tableName);
   remove_nft_user_chain(baseChainName, usrChainName);

   return;
}

#ifdef SUPPORT_UPNP
void rutIpt_upnpConfigStopMulticast(char *wanIfcName, UBOOL8 addRules)
{
   char cmd[BUFLEN_256];
   char baseChainName[BUFLEN_64], usrChainName[BUFLEN_64];
  
   if (!addRules)
   {
      snprintf(usrChainName, sizeof(usrChainName), "UpnpStopMc_%s", wanIfcName);
      snprintf(baseChainName, sizeof(baseChainName), "ip ip_filter Output");
      remove_nft_user_chain(baseChainName, usrChainName);
   }
   else
   {
      snprintf(cmd, sizeof(cmd), "nft 'add chain ip ip_filter UpnpStopMc_%s' 2>/dev/null", wanIfcName);
      rut_doSystemAction("UpnpStopMc", cmd); 

      snprintf(cmd, sizeof(cmd), "nft 'add rule ip ip_filter UpnpStopMc_%s oifname %s ip daddr %s counter drop' 2>/dev/null", wanIfcName, wanIfcName, UPNP_IP_ADDRESS);
      rut_doSystemAction("UpnpStopMc", cmd);

      // add rule - jump to user chain
      snprintf(cmd, sizeof(cmd), "nft insert rule ip ip_filter Output jump UpnpStopMc_%s ", wanIfcName);
      rut_doSystemAction("Fw", cmd);      
   }   
}
#endif

void rutIpt_deleteTCPMSSRules(SINT32 domain, const char *ifName)
{
   char ip_ver[BUFLEN_32];
   char comment[BUFLEN_64];

   snprintf(ip_ver, sizeof(ip_ver), "%s", (domain == PF_INET)? "ip ip_filter" : "ip6 ip6_filter");

   /* remove TCP MSS option manipulation */

   snprintf(comment, sizeof(comment), "TcpMss_%s", ifName);
   remove_nft_rules_by_comment_exact(ip_ver, "Forward", comment);
}

void rutIpt_insertTCPMSSRules(SINT32 domain, const char *ifName)
{
   char ip_ver[BUFLEN_32];
   char cmd[BUFLEN_256];

   snprintf(ip_ver, sizeof(ip_ver), "%s", (domain == PF_INET)? "ip ip_filter Forward" : "ip6 ip6_filter Forward");

   /* setup TCP MSS option manipulation */

   rutIpt_deleteTCPMSSRules(domain,ifName);

   snprintf(cmd, sizeof(cmd), "nft 'insert rule %s iifname %s tcp flags & (syn|rst) == syn counter tcp option maxseg size set rt mtu comment TcpMss_%s' 2>/dev/null", ip_ver, ifName, ifName);
   rut_doSystemAction("TCPMSSRules", cmd);
   snprintf(cmd, sizeof(cmd), "nft 'insert rule %s oifname %s tcp flags & (syn|rst) == syn counter tcp option maxseg size set rt mtu comment TcpMss_%s' 2>/dev/null", ip_ver, ifName, ifName);
   rut_doSystemAction("TCPMSSRules", cmd);
}

void rutIpt_deleteL2GreTCPMSSRules(const char *ifName)
{
   char comment[BUFLEN_64];

   snprintf(comment, sizeof(comment), "L2GreMss_%s", ifName);
   remove_nft_rules_by_comment_exact("bridge br_filter", "Forward", comment);
}

void rutIpt_insertL2GreTCPMSSRules(const char *ifName)
{
   char cmd[BUFLEN_256];
   char comment[BUFLEN_64];

   /* L2 GRE MSS = 1422 = 1500 (WAN MTU) - 38 (GRE overhead) - 40 (IP+TCP headers) */
   const UINT32 L2_GRE_MSS = 1422;

   snprintf(comment, sizeof(comment), "L2GreMss_%s", ifName);

   /* Remove existing rules first */
   rutIpt_deleteL2GreTCPMSSRules(ifName);

   /* Add MSS clamping rules for L2 GRE using bridge netfilter.
    * L2 GRE traffic goes through bridge, so we use bridge family.
    * Must use fixed MSS value since rt mtu doesn't work correctly for L2 bridge.
    */
   snprintf(cmd, sizeof(cmd),
            "nft 'add rule bridge br_filter Forward oifname \"%s\" meta l4proto tcp tcp flags & (syn|rst) == syn counter tcp option maxseg size set %u comment \"%s\"' 2>/dev/null",
            ifName, L2_GRE_MSS, comment);
   rut_doSystemAction("L2GreMSSRules", cmd);

   snprintf(cmd, sizeof(cmd),
            "nft 'add rule bridge br_filter Forward iifname \"%s\" meta l4proto tcp tcp flags & (syn|rst) == syn counter tcp option maxseg size set %u comment \"%s\"' 2>/dev/null",
            ifName, L2_GRE_MSS, comment);
   rut_doSystemAction("L2GreMSSRules", cmd);

   cmsLog_notice("Added L2 GRE MSS clamping rules for %s with MSS=%u", ifName, L2_GRE_MSS);
}

// GUI - Security - IpFilter
void rutIpt_doFirewallExceptionRule_dev2(const _Dev2FirewallExceptionRuleObject *InObj, const char *ifName, UBOOL8 add)
{
   char ip_ver[BUFLEN_32];
   char src[BUFLEN_64], dst[BUFLEN_64];
   char sport[BUFLEN_40], dport[BUFLEN_40], protocol[BUFLEN_32],target[BUFLEN_32];
   char cmd[BUFLEN_512];
   char chainName[BUFLEN_64];
   char fltName[BUFLEN_64];
   char tcpOrUdp = 0; // 0: none, 1: tcp, 2:udp, 3:tcp or udp

   src[0] = dst[0] = sport[0] = dport[0] = protocol[0] = target[0] = '\0';

   /* Reject filterName containing shell metacharacters (command-injection guard) */
   if (InObj == NULL || !genutil_validateCmdArg(InObj->filterName))
   {
      cmsLog_error("Invalid or null InObj/filterName: %s",
                   (InObj && InObj->filterName) ? InObj->filterName : "NULL");
      return;
   }

   snprintf(ip_ver, sizeof(ip_ver), "%s", (atoi(InObj->IPVersion) == 4)? "ip ip_filter" : "ip6 ip6_filter");

   // In case the filtername isn't accepted by NFT.
   snprintf(fltName, sizeof(fltName), "IpFilter_%s_%s", InObj->filterName, ifName);

   /*
    * Chain selection for rule deletion and insertion:
    *   LAN bridges (e.g. br0): use the shared "Forward" chain — LAN bridge traffic
    *     only needs FORWARD chain filtering.
    *   WAN interfaces (e.g. eth0, ppp0) and WiFi WAN proxy bridges (detected by
    *     rutBridge_isProxyBridge_dev2(), may have any br* name): use per-interface
    *     chains FwInput_<ifname> and FwFwd_<ifname> so that firewall exception rules
    *     are scoped to the specific WAN interface.
    */
   if (cmsUtl_strstr(ifName, "br") != NULL && !rutBridge_isProxyBridge_dev2(ifName))
   {
      remove_nft_rules_by_comment_exact(ip_ver, "Forward", fltName);
   }
   else
   {
      snprintf(chainName, sizeof(chainName), "FwFwd_%s", ifName);
      remove_nft_rules_by_comment_exact(ip_ver, chainName, fltName);
      snprintf(chainName, sizeof(chainName), "FwInput_%s", ifName);
      remove_nft_rules_by_comment_exact(ip_ver, chainName, fltName);
   }

   if (!add)
      return; 

   /* protocol */
   if ( cmsUtl_strcmp(InObj->protocol, MDMVS_TCP) == 0 ) 
   {
      snprintf(protocol, sizeof(protocol), "meta l4proto tcp");
      tcpOrUdp = 1;
   }
   else if ( cmsUtl_strcmp(InObj->protocol, MDMVS_UDP) == 0 ) 
   {
      tcpOrUdp = 2;
      snprintf(protocol, sizeof(protocol), "meta l4proto udp");
   }
   else if ( cmsUtl_strcmp(InObj->protocol, MDMVS_TCP_OR_UDP) == 0 ) 
   {
      snprintf(protocol, sizeof(protocol), "meta l4proto {tcp, udp}");
      tcpOrUdp = 3;
   }
   else if ( cmsUtl_strcmp(InObj->protocol, MDMVS_ICMP) == 0 ) 
   {
      snprintf(protocol, sizeof(protocol), "meta l4proto icmp");
   }
   else if ( cmsUtl_strcmp(InObj->protocol, MDMVS_ICMPV6) == 0 ) 
   {
      snprintf(protocol, sizeof(protocol), "meta l4porto icmpv6");
   }
   else
   {
      // None
      protocol[0] = '\0';
   }

   /* source address/mask */
   if ( cmsUtl_strcmp(InObj->sourceIPAddress, "\0") != 0 ) 
   {
      if (strchr(InObj->sourceIPAddress, ':') == NULL)
      {
         /* IPv4 address */
         if ( cmsUtl_strcmp(InObj->sourceNetMask, "\0") != 0 )
            snprintf(src, sizeof(src), "ip saddr %s/%d", InObj->sourceIPAddress, cmsNet_getLeftMostOneBitsInMask(InObj->sourceNetMask));
         else
            snprintf(src, sizeof(src), "ip saddr %s", InObj->sourceIPAddress);
      }
      else
      {
         /* IPv6 address */
         snprintf(src, sizeof(src), "ip6 saddr %s", InObj->sourceIPAddress);
      }
   }

   /* destination address/mask */
   if ( cmsUtl_strcmp(InObj->destinationIPAddress, "\0") != 0 ) 
   {
      if (strchr(InObj->destinationIPAddress, ':') == NULL)
      {
         /* IPv4 address */
      if ( cmsUtl_strcmp(InObj->destinationNetMask, "\0") != 0 )
         snprintf(dst, sizeof(dst), "ip daddr %s/%d", InObj->destinationIPAddress, cmsNet_getLeftMostOneBitsInMask(InObj->destinationNetMask));
      else
         snprintf(dst, sizeof(dst), "ip daddr %s", InObj->destinationIPAddress);
   }
      else
      {
         /* IPv6 address */
         snprintf(dst, sizeof(dst), "ip6 daddr %s", InObj->destinationIPAddress);
      }
   }

   /* source port */
   if ( InObj->sourcePortStart != 0)
   {
      if (tcpOrUdp == 1) {// tcp
         if ( InObj->sourcePortEnd != 0) {
            snprintf(sport, sizeof(sport), "tcp sport {%d-%d}", InObj->sourcePortStart, InObj->sourcePortEnd);
         }
         else {
            snprintf(sport, sizeof(sport), "tcp sport %d", InObj->sourcePortStart);
         }
      }
      else if(tcpOrUdp == 2) {// udp
         if ( InObj->sourcePortEnd != 0) {
            snprintf(sport, sizeof(sport), "udp sport {%d-%d}", InObj->sourcePortStart, InObj->sourcePortEnd);
         }
         else {
            snprintf(sport, sizeof(sport), "udp sport %d", InObj->sourcePortStart);
         }
      }
      else if(tcpOrUdp == 3) {// tcp or udp
         if ( InObj->sourcePortEnd != 0) {
            snprintf(sport, sizeof(sport), "th sport {%d-%d}", InObj->sourcePortStart, InObj->sourcePortEnd);
         }
         else {
            snprintf(sport, sizeof(sport), "th sport %d", InObj->sourcePortStart);
         }
      }
   }

   /* destination port */
   if ( InObj->destinationPortStart != 0)
   {
      if (tcpOrUdp == 1) {// tcp
         if ( InObj->destinationPortEnd != 0) {
            snprintf(dport, sizeof(dport), "tcp dport {%d-%d}", InObj->destinationPortStart, InObj->destinationPortEnd);
         }
         else
         {
            snprintf(dport, sizeof(dport), "tcp dport %d", InObj->destinationPortStart);
         }
      }
      else if (tcpOrUdp == 2) {// udp
         if ( InObj->destinationPortEnd != 0) {
            snprintf(dport, sizeof(dport), "udp dport {%d-%d}", InObj->destinationPortStart, InObj->destinationPortEnd);
         }
         else
         {
            snprintf(dport, sizeof(dport), "udp dport %d", InObj->destinationPortStart);
         }
      }
      else if (tcpOrUdp == 3) {// tcp or udp
         if ( InObj->destinationPortEnd != 0) {
            snprintf(dport, sizeof(dport), "th dport {%d-%d}", InObj->destinationPortStart, InObj->destinationPortEnd);
         }
         else
         {
            snprintf(dport, sizeof(dport), "th dport %d", InObj->destinationPortStart);
         }
      }
   }

   /* Target */
   if ( cmsUtl_strcmp(InObj->target, MDMVS_ACCEPT) == 0 ) 
   {
      snprintf(target, sizeof(target), "counter accept");
   }
   else
   {
      snprintf(target, sizeof(target), "counter drop");
   }

   // add rule in Fwd
   if (cmsUtl_strstr(ifName, "br") != NULL && !rutBridge_isProxyBridge_dev2(ifName))
   {
      cmsUtl_strlcpy(chainName, "Forward", sizeof(chainName));
   }
   else
   {
      snprintf(chainName, sizeof(chainName), "FwFwd_%s", ifName);
   }

   snprintf(cmd, sizeof(cmd), "nft insert rule %s %s iifname %s %s %s %s %s %s %s comment %s 2>/dev/null", 
                               ip_ver, chainName, ifName, protocol, src, dst, sport, dport, target, fltName);
   rut_doSystemAction("rutIpt_doFirewallExceptionRule_dev2", cmd);
   
   /*
    * FwInput chain rule logic (mirrors iptables INPUT chain logic):
    *   ACCEPT rules: always add a jump to FwInput_<ifname> — traffic destined for the
    *     CPE itself must be checked.
    *   DROP rules on LAN bridges (e.g. br0): skip FwInput — a "block outgoing to WAN"
    *     rule on a LAN bridge must not block CPE-local access (e.g. the web UI).
    *   DROP rules on non-bridge WAN interfaces (e.g. eth0) or WiFi WAN proxy bridges
    *     (detected by rutBridge_isProxyBridge_dev2(), may have any br* name): add jump
    *     to FwInput_<ifname> so inbound WAN traffic is filtered.
    */
   if (
        (cmsUtl_strcmp(target, "counter accept") == 0)
        || ((cmsUtl_strcmp(target, "counter accept") != 0) && (cmsUtl_strstr(ifName, "br") == NULL || rutBridge_isProxyBridge_dev2(ifName)))
   )
   {
      // add rule in Input - jump to user chain
      snprintf(cmd, sizeof(cmd), "nft insert rule %s FwInput_%s iifname %s %s %s %s %s %s %s comment %s 2>/dev/null", 
                               ip_ver, ifName, ifName, protocol, src, dst, sport, dport, target, fltName);
      rut_doSystemAction("rutIpt_doFirewallExceptionRule_dev2", cmd);
   } 
   return;
}

// GUI - Security - MacFilter rule
void rutEbt_changeMacFilterPolicy(const char *ifName, UBOOL8 isForward)
{
   char cmd[BUFLEN_256];
   char baseChainName[BUFLEN_64], usrChainName[BUFLEN_64];

   if (!isModuleInserted("nf_tables")) {
      rutNft_insertModules();
   }

   // remove DefaultMacFilter
   snprintf(usrChainName, sizeof(usrChainName), "DefaultMacFilter_%s", ifName);
   snprintf(baseChainName, sizeof(baseChainName), "bridge br_filter Forward");
   remove_nft_user_chain(baseChainName, usrChainName);


   /* If the policy is BLOCKED, we need to block all traffic of the interface */
   if (!isForward)
   {
      // add user chain
      snprintf(cmd, sizeof(cmd), "nft 'add chain bridge br_filter %s' 2>/dev/null", usrChainName);
      rut_doSystemAction("MacFilter", cmd);

      // attach user chain to base chain
      snprintf(cmd, sizeof(cmd), "nft add rule %s jump %s ", baseChainName, usrChainName);
      rut_doSystemAction("MacFilterRaw", cmd);

      // add rule
      snprintf(cmd, sizeof(cmd), "nft 'add rule bridge br_filter %s iifname %s counter drop' 2>/dev/null", usrChainName, ifName);
      rut_doSystemAction("MacFilter", cmd);

      snprintf(cmd, sizeof(cmd), "nft 'add rule bridge br_filter %s oifname %s counter drop' 2>/dev/null", usrChainName, ifName);
      rut_doSystemAction("MacFilter", cmd);
   }
}

void rutEbt_executeMacFilterRule(char *cmd, size_t cmdsz,
                                 char *cmd2, size_t cmd2sz, const char *policy)
{
   char policyStr[BUFLEN_264];

   if ( cmsUtl_strcmp(policy, MDMVS_FORWARD) == 0 )
      cmsUtl_strlcpy(policyStr, " counter drop", sizeof(policyStr));
   else
      cmsUtl_strlcpy(policyStr, " counter accept", sizeof(policyStr));

   (void)strlcat(cmd, policyStr, cmdsz);
   rut_doSystemAction("rutEbt_executeMacFilterRule", cmd);

   if (cmd2[0] != '\0') 
   {
      (void)strlcat(cmd2, policyStr, cmd2sz);  
      rut_doSystemAction("rutEbt_executeMacFilterRule", cmd2);
   }
}

void rutEbt_addMacFilter_raw(char* protocol,char* direction ,char* sourceMAC
                   ,char* destinationMAC,const char *ifName, const char *policy, UBOOL8 add) 
{
   char cmd[BUFLEN_512], cmd2[BUFLEN_512], cmdStr[BUFLEN_512];
   char directionStr[BUFLEN_128];
   char chainName[BUFLEN_128], srcStr[BUFLEN_128], dstStr[BUFLEN_128];
   char buf[BUFLEN_1024];
   UINT32 crc;
   char baseChainName[BUFLEN_64], usrChainName[BUFLEN_64];

   cmd[0] = cmd2[0] = directionStr[0] = cmdStr[0] = chainName[0] = srcStr[0] = dstStr[0] = buf[0] = '\0';   

   snprintf(chainName, sizeof(chainName), "%s_%s_%s_%s", protocol, direction, sourceMAC, destinationMAC); 
   crc = genUtl_getCrc32((UINT8 *) chainName, strlen(chainName), CRC_INITIAL_VALUE);

   // remove user chain
   snprintf(usrChainName, sizeof(usrChainName), "MacFilter_%u", crc);
   snprintf(baseChainName, sizeof(baseChainName), "bridge br_filter Forward");
   remove_nft_user_chain(baseChainName, usrChainName);

   if ( add ) 
   {
      // add user chain
      snprintf(cmd, sizeof(cmd), "nft add chain bridge br_filter %s", usrChainName);
      rut_doSystemAction("MacFilterRaw", cmd);

      // attach user chain to base chain
      snprintf(cmd, sizeof(cmd), "nft insert rule %s jump %s ", baseChainName, usrChainName);
      rut_doSystemAction("MacFilterRaw", cmd);
   }
   else
   {
      return;
   }

   // src / dst MAC
   if (cmsUtl_strcmp(sourceMAC, "\0")) 
   {
      snprintf(srcStr, sizeof(srcStr), "ether saddr %s", sourceMAC);
   }

   if (cmsUtl_strcmp(destinationMAC, "\0")) 
   {
      snprintf(dstStr, sizeof(dstStr), "ether daddr %s", destinationMAC);
   }

   // protocol
   if (!cmsUtl_strcmp(protocol, MDMVS_NONE))
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_PPPOE))
   {
      // PPP_DISC        8863                    # PPPoE discovery messages
      // PPP_SES         8864                    # PPPoE session messages
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol 0x8863 %s %s", usrChainName, srcStr, dstStr);
      snprintf(cmd2, sizeof(cmd2), "nft add rule bridge br_filter %s meta protocol 0x8864 %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_IPV4))
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol arp %s %s", usrChainName, srcStr, dstStr);
      snprintf(cmd2, sizeof(cmd2), "nft add rule bridge br_filter %s meta protocol ip %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_IPV6))
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol ip6 %s %s", usrChainName, srcStr, dstStr);

      /* ICMPv6 neighbour-solicitation message used */
      if (!cmsUtl_strcmp(policy, MDMVS_BLOCKED))
         snprintf(cmd2, sizeof(cmd2), "nft add rule bridge br_filter %s icmpv6 type nd-neighbor-solicit %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_APPLETALK))
   {
      // ATALK           809B                    # Appletalk
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol 0x809b %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_IPX))
   {
      // IPX             8137                    # Novell IPX
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol 0x8137 %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_NETBEUI))
   {
      // NetBEUI         8191                    # NetBEUI
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s meta protocol 0x8191 %s %s", usrChainName, srcStr, dstStr);
   }
   else if (!cmsUtl_strcmp(protocol, MDMVS_IGMP))
   {
      snprintf(cmd, sizeof(cmd), "nft add rule bridge br_filter %s ip protocol 2 %s %s", usrChainName, srcStr, dstStr);
   }

   if (!cmsUtl_strcmp(direction, MDMVS_LAN_TO_WAN))
   {
      cmsUtl_strlcpy(directionStr, " oifname ", sizeof(directionStr));
   }
   else if (!cmsUtl_strcmp(direction, MDMVS_WAN_TO_LAN))
   {
      cmsUtl_strlcpy(directionStr, " iifname ", sizeof(directionStr));
   }
   else if (!cmsUtl_strcmp(direction, MDMVS_BOTH))
   {
      char cmdSave[BUFLEN_512], cmd2Save[BUFLEN_512];
      cmsUtl_strlcpy(cmdSave, cmd, sizeof(cmdSave));
      cmsUtl_strlcpy(cmd2Save, cmd2, sizeof(cmd2Save));
      (void)strlcat(cmd, "oifname ", sizeof(cmd));
      (void)strlcat(cmd, ifName, sizeof(cmd));
      if (cmd2[0] != '\0') 
      {
         (void)strlcat(cmd2, " oifname ", sizeof(cmd2));
         (void)strlcat(cmd2, ifName, sizeof(cmd2));
      }
      rutEbt_executeMacFilterRule(cmd, sizeof(cmd), cmd2, sizeof(cmd2), policy);
      (void)strlcat(cmdSave, " iifname ", sizeof(cmdSave));
      (void)strlcat(cmdSave, ifName, sizeof(cmdSave));
      if (cmd2Save[0] != '\0') 
      {
         (void)strlcat(cmd2Save, " iifname ", sizeof(cmd2Save));
         (void)strlcat(cmd2Save, ifName, sizeof(cmd2Save));
      }
      rutEbt_executeMacFilterRule(cmdSave, sizeof(cmdSave), cmd2Save, sizeof(cmd2Save), policy);
      return;
   }

   (void)strlcat(cmd, directionStr, sizeof(cmd));
   if (cmd2[0] != '\0')
      (void)strlcat(cmd2, directionStr, sizeof(cmd2));

   (void)strlcat(cmd, ifName, sizeof(cmd));
   if (cmd2[0] != '\0')
      (void)strlcat(cmd2, ifName, sizeof(cmd2));
   rutEbt_executeMacFilterRule(cmd, sizeof(cmd), cmd2, sizeof(cmd2), policy);
}

// move from rutIpt_vrtsrvRunIptables()
CmsRet rutIpt_vrtsrvRunNftables(char action, char *device,  char *protocol,
                              char *inPort, char *srvAddress, char *srvPort, char *remoteHost, char *svrName)
{
   char cmd[BUFLEN_256];
   char comment[BUFLEN_128];
   CmsRet ret = CMSRET_SUCCESS;
   char *pch;

   if ((pch = strchr(inPort, ':'))) *pch = '-';

   snprintf(comment, sizeof(comment), "%s_%s_%s", svrName, protocol, inPort);
   remove_nft_rules_by_comment_exact("ip ip_nat", "Prerouting", comment);
   remove_nft_rules_by_comment_exact("ip ip_filter", "Forward", comment);
      
   if ( srvPort[0] == '\0' )
   {
      if ( action == 'A' )
      {
         snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_nat Prerouting iifname %s %s %s %s dport %s counter dnat to %s comment \"%s\"' 2>/dev/null",
                       device, (remoteHost[0] != '\0'? " ip saddr " :""), (remoteHost[0] != '\0'? remoteHost :""), protocol, inPort, srvAddress, comment);
         rut_doSystemAction("rutIpt_vrtsrvRunNftables", cmd);

         snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip daddr %s %s dport %s counter accept comment \"%s\"' 2>/dev/null",
                       device, srvAddress, protocol, inPort, comment);
         rut_doSystemAction("rutIpt_vrtsrvRunNftables", cmd);
      }
   }
   else
   {
      if ( action == 'A' )
      {
         snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_nat Prerouting iifname %s %s %s %s dport %s counter dnat to %s:%s comment \"%s\"' 2>/dev/null",
                       device, (remoteHost[0] != '\0'? " ip saddr " :""), (remoteHost[0] != '\0'? remoteHost :""), protocol, inPort, srvAddress, srvPort, comment);
         rut_doSystemAction("rutIpt_vrtsrvRunNftables", cmd);

         snprintf(cmd, sizeof(cmd), "nft 'insert rule ip ip_filter Forward iifname %s ip daddr %s %s dport %s counter accept comment \"%s\"' 2>/dev/null",
                       device, srvAddress, protocol, srvPort, comment);
         rut_doSystemAction("rutIpt_vrtsrvRunNftables", cmd);
      }
   }
   
   return ret;
}

static int portTrigger_ctHelper_useCount(int protocol, int l4_port, char *ctHelperName)
{
      FILE * fp;
      char cmd[BUFLEN_512];
      int count = 0;

      snprintf(cmd, sizeof(cmd), "echo c %d %d > /proc/net/nf_nat_pt; dmesg | tail -n 1 > /tmp/nat_pt_counter_result", protocol, l4_port);      
      rut_doSystemAction("PortTriggering", cmd);

      snprintf(cmd, sizeof(cmd), "cat /tmp/nat_pt_counter_result");      
      fp = popen(cmd, "r");
      if (fp)
      {
        char line_buff[BUFLEN_512] = { 0 };
        char *ch_ptr;
        
        if( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            if (cmsUtl_strstr(line_buff, ctHelperName))
            {
               ch_ptr = cmsUtl_strstr(line_buff, "count"); 
               sscanf(ch_ptr, "count=%d", &count);
            }
        }
        pclose(fp);        
      }
      return count;
}

void ctHelper_op(int op, int protocol, int port)
{
      char helperName[BUFLEN_16], comment[BUFLEN_32];
      char cmd[BUFLEN_512];

      // ct helper name is "protocol-triggerPortStart", configure in nf_nat_pt.ko         
      snprintf(helperName, sizeof(helperName), "%s-%d", (protocol == 1) ? "tcp" : "udp", port);
      if(portTrigger_ctHelper_useCount(protocol, port, helperName) == 1) {
          if(op == ADD_CTHLPER) { // define and assign
              addCtHelperByName(helperName, (protocol == 1) ? TRUE : FALSE, port, "inet filter", "assign_ct_helper");
          }
          else if(op == DEL_CTHLPER) {
              snprintf(comment, sizeof(comment), "%s-%s-helper", helperName,
                       (protocol == 1)? "tcp":"udp");

              remove_nft_rules_by_comment("inet filter", "assign_ct_helper", comment);
              snprintf(cmd, sizeof(cmd),  "nft 'delete ct helper inet filter %s-%s-helper'", helperName, 
                       (protocol == 1)? "tcp":"udp");
              rut_doSystemAction("ctHelper_op", cmd);
          }
      }
}

void addCtHelperByName(char *helperName, UBOOL8 isTCP, int port, char *family_tableName, char *chainName)
{
      char cmd[BUFLEN_512];
      
      snprintf(cmd, sizeof(cmd),  "nft 'add ct helper %s %s-%s-helper { type \"%s\" protocol %s; l3proto inet; }'",
          family_tableName, helperName, isTCP ? "tcp" : "udp", helperName, isTCP ? "tcp" : "udp");
      rut_doSystemAction("addCtHelperByName", cmd);
      snprintf(cmd, sizeof(cmd),  "nft 'add rule %s %s %s dport %d ct helper set \"%s-%s-helper\" counter comment %s-%s-helper'", 
                  family_tableName, chainName, isTCP ? "tcp" : "udp", port, helperName,isTCP ? "tcp" : "udp",helperName, isTCP ? "tcp" : "udp");
      rut_doSystemAction("addCtHelperByName", cmd);
}
#endif

