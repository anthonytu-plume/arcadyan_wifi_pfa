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
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

#include "cms.h"
#include "cms_util.h"
#include "cms_obj.h"
#include "mdm_objectid.h"
#include "prctl.h"
#include "rut_util.h"
#ifdef SUPPORT_NF_TABLES
#include "rut_nftables.h"
#endif
#include "rut2_wireguard.h"

/* When MDM MTU is 0, use a typical WG-over-UDP tunnel MTU. */
#define RUT_WG_DEFAULT_MTU  1420U


/*
 * Linux ifname safety: no slash, no "..", length within CMS_IFNAME_LENGTH.
 */
static UBOOL8 rutWireGuard_ifnameSafe(const char *name)
{
   size_t len;

   if (IS_EMPTY_STRING(name))
      return FALSE;
   if (strchr(name, '/') != NULL || strstr(name, "..") != NULL)
      return FALSE;
   len = strlen(name);
   if (len == 0 || len >= CMS_IFNAME_LENGTH)
      return FALSE;
   return TRUE;
}


/* Reject shell metacharacters in an address token passed to ip(8). */
static UBOOL8 rutWireGuard_addressTokenSafe(const char *tok)
{
   for (; *tok != '\0'; tok++)
   {
      switch (*tok)
      {
      case ';':
      case '&':
      case '|':
      case '$':
      case '`':
      case '>':
      case '<':
      case '\n':
      case '\r':
      case '(':
      case ')':
         return FALSE;
      default:
         break;
      }
   }
   return TRUE;
}


/* Trim leading/trailing whitespace in place; s must be writable. */
static void rutWireGuard_trimInPlace(char *s)
{
   char *p = s;
   char *end;

   while (*p == ' ' || *p == '\t')
      p++;
   if (p != s)
      memmove(s, p, strlen(p) + 1);
   end = s + strlen(s);
   while (end > s && (end[-1] == ' ' || end[-1] == '\t'))
      end--;
   *end = '\0';
}


static CmsRet rutWireGuard_addAddresses(const char *ifname, const char *addresses)
{
   char  buf[BUFLEN_1024];
   char *saveptr = NULL;
   char *tok;
   char  cmd[BUFLEN_512];
   size_t alen;

   if (IS_EMPTY_STRING(addresses))
      return CMSRET_SUCCESS;

   alen = strlen(addresses);
   if (alen >= sizeof(buf))
   {
      cmsLog_error("addresses string too long (%zu)", alen);
      return CMSRET_RESOURCE_EXCEEDED;
   }
   memcpy(buf, addresses, alen + 1);

   for (tok = strtok_r(buf, ",", &saveptr); tok != NULL;
        tok = strtok_r(NULL, ",", &saveptr))
   {
      rutWireGuard_trimInPlace(tok);
      if (*tok == '\0')
         continue;
      if (!rutWireGuard_addressTokenSafe(tok))
      {
         cmsLog_error("unsafe address token in WireGuard addresses");
         return CMSRET_INVALID_ARGUMENTS;
      }
      snprintf(cmd, sizeof(cmd), "ip address add dev %s %s", ifname, tok);
      if (prctl_runCommandInShellBlocking(cmd) != 0)
      {
         cmsLog_error("failed: %s", cmd);
         return CMSRET_INTERNAL_ERROR;
      }
   }
   return CMSRET_SUCCESS;
}


CmsRet rutWireGuard_genKeypair(char *privKeyBuf, char *pubKeyBuf, int bufLen)
{
   FILE *fp;
   char *nl;

   cmsLog_debug("enter");

   if (!privKeyBuf || !pubKeyBuf || bufLen < WG_KEY_B64_LEN + 1)
      return CMSRET_INVALID_PARAM_TYPE;

   memset(privKeyBuf, 0, bufLen);
   memset(pubKeyBuf,  0, bufLen);

   fp = popen("wg genkey", "r");
   if (!fp)
   {
      cmsLog_error("popen(wg genkey) failed");
      return CMSRET_INTERNAL_ERROR;
   }
   if (!fgets(privKeyBuf, bufLen, fp))
   {
      pclose(fp);
      cmsLog_error("fgets for private key failed");
      return CMSRET_INTERNAL_ERROR;
   }
   pclose(fp);

   nl = strchr(privKeyBuf, '\n');
   if (nl) *nl = '\0';

   if (strlen(privKeyBuf) != WG_KEY_B64_LEN)
   {
      cmsLog_error("unexpected private key length %zu", strlen(privKeyBuf));
      return CMSRET_INTERNAL_ERROR;
   }

   return rutWireGuard_pubkeyFromPrivkey(privKeyBuf, pubKeyBuf, bufLen);
}


CmsRet rutWireGuard_pubkeyFromPrivkey(const char *privKey,
                                      char *pubKeyBuf, int bufLen)
{
   FILE *fp;
   char cmd[256];
   char *nl;
   int  i;
   const char *p;

   cmsLog_debug("enter");

   if (!privKey || !pubKeyBuf || bufLen < WG_KEY_B64_LEN + 1)
      return CMSRET_INVALID_PARAM_TYPE;

   if (strlen(privKey) != WG_KEY_B64_LEN)
   {
      cmsLog_error("invalid private key length %zu", strlen(privKey));
      return CMSRET_INVALID_PARAM_TYPE;
   }

   /* Validate base64 chars before building shell command */
   for (p = privKey, i = 0; *p; p++, i++)
   {
      if (!((*p >= 'A' && *p <= 'Z') ||
            (*p >= 'a' && *p <= 'z') ||
            (*p >= '0' && *p <= '9') ||
            *p == '+' || *p == '/' || *p == '='))
      {
         cmsLog_error("private key has invalid char at pos %d", i);
         return CMSRET_INVALID_PARAM_VALUE;
      }
   }

   memset(pubKeyBuf, 0, bufLen);
   snprintf(cmd, sizeof(cmd), "echo '%s' | wg pubkey", privKey);

   fp = popen(cmd, "r");
   if (!fp)
   {
      cmsLog_error("popen(wg pubkey) failed");
      return CMSRET_INTERNAL_ERROR;
   }
   if (!fgets(pubKeyBuf, bufLen, fp))
   {
      pclose(fp);
      cmsLog_error("fgets for public key failed");
      return CMSRET_INTERNAL_ERROR;
   }
   pclose(fp);

   nl = strchr(pubKeyBuf, '\n');
   if (nl) *nl = '\0';

   if (strlen(pubKeyBuf) != WG_KEY_B64_LEN)
   {
      cmsLog_error("unexpected public key length %zu", strlen(pubKeyBuf));
      return CMSRET_INTERNAL_ERROR;
   }

   cmsLog_debug("derived pubkey OK");
   return CMSRET_SUCCESS;
}


/*
 * rutWireGuard_writeConfFile
 *
 * Emit /var/wireguard/<ifname>.conf for `wg setconf <ifname> <path>`.
 * wg(8) setconf only accepts [Interface] keys: PrivateKey, ListenPort, FwMark.
 * wg-quick extras (Address, MTU, DNS) are written as # comments for operators;
 * assign tunnel IPs separately (e.g. ip addr) when not using wg-quick.
 */
CmsRet rutWireGuard_writeConfFile(const InstanceIdStack *intfIidStack)
{
   struct stat st;
   InstanceIdStack                   is = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack                   peerIidStack;
   Dev2WireGuardInterfaceObject     *intfObj = NULL;
   Dev2WireGuardInterfacePeerObject   *peerObj = NULL;
   FILE *fp = NULL;
   char  path[BUFLEN_256];
   CmsRet ret;
   UBOOL8 firstPeer = TRUE;

   if (intfIidStack == NULL)
      return CMSRET_INVALID_ARGUMENTS;

   memcpy(&is, intfIidStack, sizeof(InstanceIdStack));

   ret = cmsObj_get(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &is, 0,
                    (void **)&intfObj);
   if (ret != CMSRET_SUCCESS || intfObj == NULL)
   {
      cmsLog_error("rutWireGuard_writeConfFile: get interface failed ret=%d", ret);
      return ret;
   }

   if (!rutWireGuard_ifnameSafe(intfObj->name) ||
       IS_EMPTY_STRING(intfObj->privateKey))
   {
      cmsLog_error("rutWireGuard_writeConfFile: bad ifname or empty privateKey");
      cmsObj_free((void **)&intfObj);
      return CMSRET_INVALID_ARGUMENTS;
   }

   if (stat(RUT_WG_CONF_DIR, &st) == -1)
   {
      if (mkdir(RUT_WG_CONF_DIR, 0700) != 0)
      {
         cmsLog_error("Unable to create folder %s", RUT_WG_CONF_DIR);
         cmsObj_free((void **)&intfObj);
         return CMSRET_INTERNAL_ERROR;
      }
   }

   snprintf(path, sizeof(path), "%s/%s.conf", RUT_WG_CONF_DIR, intfObj->name);
   fp = fopen(path, "w");
   if (fp == NULL)
   {
      cmsLog_error("Unable to open %s for write", path);
      cmsObj_free((void **)&intfObj);
      return CMSRET_INTERNAL_ERROR;
   }

   fprintf(fp, "[Interface]\n");
   if (!IS_EMPTY_STRING(intfObj->addresses))
      fprintf(fp, "# Address = %s\n", intfObj->addresses);
   if (intfObj->MTU > 0U)
      fprintf(fp, "# MTU = %u\n", intfObj->MTU);
   if (!IS_EMPTY_STRING(intfObj->DNS))
      fprintf(fp, "# DNS = %s\n", intfObj->DNS);

   fprintf(fp, "PrivateKey = %s\n", intfObj->privateKey);
   if (intfObj->listenPort > 0U)
      fprintf(fp, "ListenPort = %u\n", intfObj->listenPort);

   INIT_INSTANCE_ID_STACK(&peerIidStack);
   while (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                                       &is, &peerIidStack,
                                       OGF_NO_VALUE_UPDATE,
                                       (void **)&peerObj) == CMSRET_SUCCESS)
   {
      if (IS_EMPTY_STRING(peerObj->publicKey))
      {
         cmsObj_free((void **)&peerObj);
         continue;
      }

      /* No blank line before first [Peer]; wg setconf rejects empty section. */
      fprintf(fp, firstPeer ? "[Peer]\n" : "\n[Peer]\n");
      firstPeer = FALSE;
      fprintf(fp, "PublicKey = %s\n", peerObj->publicKey);

      if (!IS_EMPTY_STRING(peerObj->presharedKey))
         fprintf(fp, "PresharedKey = %s\n", peerObj->presharedKey);

      if (!IS_EMPTY_STRING(peerObj->endpointAddress))
      {
         UINT32 ep = peerObj->endpointPort;
         if (ep == 0U)
            ep = 51820U;
         fprintf(fp, "Endpoint = %s:%u\n", peerObj->endpointAddress, ep);
      }

      if (!IS_EMPTY_STRING(peerObj->allowedIPs))
         fprintf(fp, "AllowedIPs = %s\n", peerObj->allowedIPs);

      if (peerObj->persistentKeepalive > 0U)
         fprintf(fp, "PersistentKeepalive = %u\n",
                 peerObj->persistentKeepalive);

      cmsObj_free((void **)&peerObj);
   }

   (void)fclose(fp);
   (void)chmod(path, S_IRUSR | S_IWUSR);

   cmsObj_free((void **)&intfObj);
   cmsLog_debug("Wrote %s", path);
   return CMSRET_SUCCESS;
}


void rutWireGuard_removeConfFile(const char *ifname)
{
   char path[BUFLEN_256];

   if (!rutWireGuard_ifnameSafe(ifname))
      return;
   snprintf(path, sizeof(path), "%s/%s.conf", RUT_WG_CONF_DIR, ifname);
   if (unlink(path) != 0 && errno != ENOENT)
      cmsLog_error("unlink %s failed: %s", path, strerror(errno));
}


UBOOL8 rutWireGuard_ifacePresent(const char *ifname)
{
   char         path[BUFLEN_256];
   struct stat  st;

   if (!rutWireGuard_ifnameSafe(ifname))
      return FALSE;
   snprintf(path, sizeof(path), "/sys/class/net/%s", ifname);
   return (stat(path, &st) == 0);
}


static void rutWireGuard_stripTrailingCrlf(char *s)
{
   size_t n;

   if (s == NULL)
      return;
   n = strlen(s);
   while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
      s[--n] = '\0';
}


/* True if line is "Key" followed by optional space and '=' (wg setconf ini style). */
static UBOOL8 rutWireGuard_lineStartsWithKey(const char *line, const char *key)
{
   size_t klen = strlen(key);

   if (strncmp(line, key, klen) != 0)
      return FALSE;
   line += klen;
   while (*line == ' ' || *line == '\t')
      line++;
   return (*line == '=');
}


static UBOOL8 rutWireGuard_iniKeyHasValue(const char *line, const char *key)
{
   const char *eq;

   if (!rutWireGuard_lineStartsWithKey(line, key))
      return FALSE;
   eq = strchr(line, '=');
   if (eq == NULL)
      return FALSE;
   eq++;
   while (*eq == ' ' || *eq == '\t')
      eq++;
   return (*eq != '\0');
}


/*
 * Require [Interface] with PrivateKey= and at least one [Peer] with PublicKey=
 * before wg setconf (caller must also ensure netdev exists).
 */
static UBOOL8 rutWireGuard_confHasIfaceAndPeer(const char *path)
{
   FILE   *fp;
   char    line[BUFLEN_512];
   int     section = 0; /* 0=none, 1=[Interface], 2=[Peer] */
   UBOOL8  hasIfaceHdr = FALSE;
   UBOOL8  hasPeerHdr = FALSE;
   UBOOL8  hasPrivKey = FALSE;
   UBOOL8  hasPeerPub = FALSE;

   fp = fopen(path, "r");
   if (fp == NULL)
      return FALSE;

   while (fgets(line, sizeof(line), fp) != NULL)
   {
      char *p = line;

      while (*p == ' ' || *p == '\t')
         p++;
      if (*p == '#' || *p == '\0')
         continue;

      rutWireGuard_stripTrailingCrlf(p);

      if (strcmp(p, "[Interface]") == 0)
      {
         hasIfaceHdr = TRUE;
         section = 1;
         continue;
      }
      if (strcmp(p, "[Peer]") == 0)
      {
         hasPeerHdr = TRUE;
         section = 2;
         continue;
      }
      if (*p == '[')
      {
         section = 0;
         continue;
      }

      if (section == 1 && rutWireGuard_iniKeyHasValue(p, "PrivateKey"))
         hasPrivKey = TRUE;
      if (section == 2 && rutWireGuard_iniKeyHasValue(p, "PublicKey"))
         hasPeerPub = TRUE;
   }

   (void)fclose(fp);
   return hasIfaceHdr && hasPeerHdr && hasPrivKey && hasPeerPub;
}


static CmsRet rutWireGuard_applySetconf(const char *ifname)
{
   char cmd[BUFLEN_512];
   char path[BUFLEN_256];

   if (!rutWireGuard_ifnameSafe(ifname))
      return CMSRET_INVALID_ARGUMENTS;

   snprintf(path, sizeof(path), "%s/%s.conf", RUT_WG_CONF_DIR, ifname);
   if (access(path, R_OK) != 0)
      return CMSRET_OBJECT_NOT_FOUND;

   if (!rutWireGuard_ifacePresent(ifname))
   {
      cmsLog_error("wg setconf: netdev %s does not exist (create link first)", ifname);
      return CMSRET_OBJECT_NOT_FOUND;
   }

   if (!rutWireGuard_confHasIfaceAndPeer(path))
   {
      cmsLog_error("wg setconf: %s must contain [Interface] with PrivateKey and [Peer] with PublicKey",
                   path);
      return CMSRET_INVALID_ARGUMENTS;
   }

   snprintf(cmd, sizeof(cmd), "wg setconf %s %s", ifname, path);
   if (prctl_runCommandInShellBlocking(cmd) != 0)
      return CMSRET_INTERNAL_ERROR;

   return CMSRET_SUCCESS;
}


#ifdef SUPPORT_NF_TABLES
static void rutWireGuard_deleteTunnelMasquerade(const char *ifname)
{
   char comment[BUFLEN_64];

   if (IS_EMPTY_STRING(ifname))
      return;

   snprintf(comment, sizeof(comment), "WgMasq_%s", ifname);
   (void)remove_nft_rules_by_comment_exact("ip ip_nat", "Postrouting", comment);
}


static void rutWireGuard_insertTunnelMasquerade(const char *ifname)
{
   char cmd[BUFLEN_256];
   char comment[BUFLEN_64];

   if (IS_EMPTY_STRING(ifname))
      return;

   snprintf(comment, sizeof(comment), "WgMasq_%s", ifname);
   remove_nft_rules_by_comment_exact("ip ip_nat", "Postrouting", comment);
   snprintf(cmd, sizeof(cmd),
            "nft 'add rule ip ip_nat Postrouting oifname %s counter masquerade comment %s'",
            ifname, comment);
   rut_doSystemAction("rutWireGuard_masq", cmd);
}
#else
static void rutWireGuard_deleteTunnelMasquerade(const char *ifname)
{
   char cmd[BUFLEN_256];
   char comment[BUFLEN_64];

   if (IS_EMPTY_STRING(ifname))
      return;

   snprintf(comment, sizeof(comment), "WgMasq_%s", ifname);
   snprintf(cmd, sizeof(cmd),
            "iptables -w -t nat -D POSTROUTING -o %s -m comment --comment %s -j MASQUERADE 2>/dev/null",
            ifname, comment);
   rut_doSystemAction("rutWireGuard_masq_del", cmd);
}


static void rutWireGuard_insertTunnelMasquerade(const char *ifname)
{
   char cmd[BUFLEN_256];
   char comment[BUFLEN_64];

   if (IS_EMPTY_STRING(ifname))
      return;

   rutWireGuard_deleteTunnelMasquerade(ifname);

   snprintf(comment, sizeof(comment), "WgMasq_%s", ifname);
   snprintf(cmd, sizeof(cmd),
            "iptables -w -t nat -A POSTROUTING -o %s -m comment --comment %s -j MASQUERADE",
            ifname, comment);
   rut_doSystemAction("rutWireGuard_masq_add", cmd);
}
#endif


CmsRet rutWireGuard_startInterface(const _Dev2WireGuardInterfaceObject *intfObj)
{
   char     cmd[BUFLEN_512];
   const char *name;
   UINT32   mtu;
   UBOOL8   linkCreated = FALSE;
   CmsRet   ret;

   if (intfObj == NULL || IS_EMPTY_STRING(intfObj->name))
      return CMSRET_INVALID_ARGUMENTS;

   name = intfObj->name;
   if (!rutWireGuard_ifnameSafe(name))
      return CMSRET_INVALID_ARGUMENTS;

   mtu = (intfObj->MTU > 0U) ? intfObj->MTU : RUT_WG_DEFAULT_MTU;

   /* Idempotent bring-up: remove stale netdev, then create fresh. */
   if (rutWireGuard_ifacePresent(name))
   {
      snprintf(cmd, sizeof(cmd), "ip link delete dev %s 2>/dev/null", name);
      (void)prctl_runCommandInShellBlocking(cmd);
   }

   snprintf(cmd, sizeof(cmd), "ip link add dev %s type wireguard", name);
   if (prctl_runCommandInShellBlocking(cmd) != 0)
   {
      cmsLog_error("ip link add wireguard %s failed", name);
      return CMSRET_INTERNAL_ERROR;
   }
   linkCreated = TRUE;

   ret = rutWireGuard_applySetconf(name);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("wg setconf %s failed", name);
      goto fail;
   }

   if (!IS_EMPTY_STRING(intfObj->addresses))
   {
      ret = rutWireGuard_addAddresses(name, intfObj->addresses);
      if (ret != CMSRET_SUCCESS)
         goto fail;
   }

   snprintf(cmd, sizeof(cmd), "ip link set dev %s mtu %u up", name, mtu);
   if (prctl_runCommandInShellBlocking(cmd) != 0)
   {
      cmsLog_error("ip link set mtu/up %s failed", name);
      goto fail;
   }

   cmsLog_debug("WireGuard %s up mtu=%u", name, mtu);

   rutWireGuard_insertTunnelMasquerade(name);

   return CMSRET_SUCCESS;

fail:
   if (linkCreated)
   {
      rutWireGuard_deleteTunnelMasquerade(name);
      if (rutWireGuard_ifacePresent(name))
      {
         snprintf(cmd, sizeof(cmd), "ip link delete dev %s 2>/dev/null", name);
         (void)prctl_runCommandInShellBlocking(cmd);
      }
   }
   return CMSRET_INTERNAL_ERROR;
}


CmsRet rutWireGuard_stopInterface(const char *ifname)
{
   char cmd[BUFLEN_256];

   if (IS_EMPTY_STRING(ifname) || !rutWireGuard_ifnameSafe(ifname))
      return CMSRET_INVALID_ARGUMENTS;

   rutWireGuard_deleteTunnelMasquerade(ifname);

   if (rutWireGuard_ifacePresent(ifname))
   {
      snprintf(cmd, sizeof(cmd), "ip link delete dev %s 2>/dev/null", ifname);
      (void)prctl_runCommandInShellBlocking(cmd);
   }
   return CMSRET_SUCCESS;
}


static int rutWg_splitDumpLine(char *line, char **cols, int maxcols)
{
   int n = 0;

   if (line == NULL || maxcols < 1)
      return 0;

   cols[n++] = line;
   for (char *p = line; *p != '\0' && n < maxcols; p++)
   {
      if (*p == '\n' || *p == '\r')
      {
         *p = '\0';
         break;
      }
      if (*p == '\t')
      {
         *p = '\0';
         cols[n++] = p + 1;
      }
   }
   return n;
}


void rutWireGuard_collectRuntimeStats(RutWgRuntimeTable *tab)
{
   FILE *fp;
   char  line[BUFLEN_1024];
   int   curIf = -1;

   if (tab == NULL)
      return;

   memset(tab, 0, sizeof(*tab));

   fp = popen("wg show all dump 2>/dev/null", "r");
   if (fp == NULL)
      return;

   while (fgets(line, (int)sizeof(line), fp) != NULL)
   {
      char  buf[BUFLEN_1024];
      char *cols[12];
      int   nf;

      cmsUtl_strcpy(buf, line);
      nf = rutWg_splitDumpLine(buf, cols, 12);

      /* Device line: ifname, private, public, listen_port, fwmark */
      if (nf == 5)
      {
         RutWgRuntimeIfRec *rif;

         if (tab->numIf >= RUT_WG_RUNTIME_MAX_IF)
         {
            curIf = -1;
            continue;
         }

         curIf = (int)tab->numIf;
         rif = &tab->ifs[tab->numIf];
         memset(rif, 0, sizeof(*rif));
         snprintf(rif->ifname, sizeof(rif->ifname), "%s", cols[0]);
         rif->listenPort = (UINT32)strtoul(cols[3], NULL, 10);
         tab->numIf++;
      }
      /* Peer line: ifname, pubkey, psk, endpoint, allowed, hs, rx, tx, keepalive */
      else if (nf == 9 && curIf >= 0 && (UINT32)curIf < tab->numIf)
      {
         RutWgRuntimeIfRec     *rif = &tab->ifs[curIf];
         RutWgRuntimePeerRec   *p;

         if (rif->numPeers >= RUT_WG_RUNTIME_MAX_PEER)
            continue;

         p = &rif->peers[rif->numPeers];
         memset(p, 0, sizeof(*p));
         snprintf(p->publicKey, sizeof(p->publicKey), "%s", cols[1]);
         if (cols[3] != NULL && cmsUtl_strcmp(cols[3], "(none)") != 0)
            snprintf(p->endpoint, sizeof(p->endpoint), "%s", cols[3]);
         p->lastHandshakeSec = (UINT64)strtoull(cols[5], NULL, 10);
         p->rxBytes = (UINT64)strtoull(cols[6], NULL, 10);
         p->txBytes = (UINT64)strtoull(cols[7], NULL, 10);
         rif->numPeers++;
      }
   }

   (void)pclose(fp);
}


const RutWgRuntimeIfRec *rutWireGuard_runtimeFindIf(const RutWgRuntimeTable *tab,
                                                    const char *ifname)
{
   UINT32 i;

   if (tab == NULL || ifname == NULL || ifname[0] == '\0')
      return NULL;

   for (i = 0; i < tab->numIf; i++)
   {
      if (cmsUtl_strcmp(tab->ifs[i].ifname, ifname) == 0)
         return &tab->ifs[i];
   }
   return NULL;
}


const RutWgRuntimePeerRec *rutWireGuard_runtimeFindPeer(const RutWgRuntimeIfRec *rif,
                                                        const char *peerPubKey)
{
   UINT32 i;

   if (rif == NULL || peerPubKey == NULL || peerPubKey[0] == '\0')
      return NULL;

   for (i = 0; i < rif->numPeers; i++)
   {
      if (cmsUtl_strcmp(rif->peers[i].publicKey, peerPubKey) == 0)
         return &rif->peers[i];
   }
   return NULL;
}


void rutWireGuard_onWanIPv4ServiceUp(const char *wanIfname)
{
   InstanceIdStack                 iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject *obj = NULL;

   (void)wanIfname;

   while (cmsObj_getNext(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &iidStack,
                         (void **)&obj) == CMSRET_SUCCESS)
   {
      if (!obj->enable || IS_EMPTY_STRING(obj->name))
      {
         cmsObj_free((void **)&obj);
         continue;
      }
      if (!rutWireGuard_ifacePresent(obj->name))
      {
         cmsObj_free((void **)&obj);
         continue;
      }

      if (rutWireGuard_applySetconf(obj->name) != CMSRET_SUCCESS)
         cmsLog_notice("WireGuard WAN-up refresh: wg setconf %s failed", obj->name);
      else
         cmsLog_debug("WireGuard WAN-up refresh: reapplied %s", obj->name);

      cmsObj_free((void **)&obj);
   }
}

#endif /* SUPPORT_WIREGUARD */
