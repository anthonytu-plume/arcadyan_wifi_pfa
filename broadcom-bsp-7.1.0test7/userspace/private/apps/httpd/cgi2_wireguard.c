/*
* <:copyright-BRCM:2024:proprietary:standard
*
*    Copyright (c) 2024 Broadcom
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

#ifdef SUPPORT_WIREGUARD

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>

#include "cms.h"
#include "httpd.h"
#include "cgi_cmd.h"
#include "cgi_main.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "cgi2_wireguard.h"
#include "cms_core/rut2_wireguard.h"

/*
 * Staged fs.build/private/include/cms_dal.h may lag the tree; keep linkage
 * in sync with cms_dal.so for WireGuard-only ejGetOther helpers.
 */
extern UINT32 dalWireGuard_suggestListenPort_dev2(void);
extern void dalWireGuard_formatExistingPeerEndpointsJsLiteral_dev2(char *buf,
                                                                   UINT32 bufLen);

extern WEB_NTWK_VAR glbWebVar;
extern UBOOL8       glbSaveConfigNeeded;
extern SINT32       glbCurrSessionKey;


/* -----------------------------------------------------------------------
 * writeWgHeader / writeWgBody
 * ----------------------------------------------------------------------- */
static void writeWgHeader(FILE *fs)
{
   fprintf(fs, "<html><head>\n");
   fprintf(fs, "<link rel=stylesheet href='stylemain.css' type='text/css'>\n");
   fprintf(fs, "<link rel=stylesheet href='colors.css' type='text/css'>\n");
   fprintf(fs, "<meta HTTP-EQUIV='Pragma' CONTENT='no-cache'>\n");
}

static void writeWgBody(FILE *fs)
{
   fprintf(fs, "</head>\n<body>\n<blockquote>\n<form>\n");
}


/* -----------------------------------------------------------------------
 * writeWgScript
 *
 * Generates the JavaScript block for the list page.
 * Follows the exact same pattern as writeGreScript() / cgiIPSecView().
 * ----------------------------------------------------------------------- */
static void writeWgScript(FILE *fs)
{
   fprintf(fs, "<script language='javascript'>\n");
   fprintf(fs, "<!-- hide\n\n");

   /* Refresh session key (same as GRE/IPSec pattern) */
   cgiGetCurrSessionKey(0, NULL, NULL);

   /* Auto-refresh every 15s: re-runs CGI which merges `wg show all dump` for
    * listen port, peer endpoint, rx/tx, and last handshake. */
   fprintf(fs, "setTimeout(function() {\n");
   fprintf(fs, "   location = 'wireguardcfg.cmd?action=view&sessionKey=%d';\n",
           glbCurrSessionKey);
   fprintf(fs, "}, 15000);\n\n");

   /* Navigate to the add form */
   fprintf(fs, "function addClick() {\n");
   fprintf(fs, "   var loc = 'wireguardcfg.cmd?action=viewcfg';\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n", glbCurrSessionKey);
   fprintf(fs, "   location = loc;\n");
   fprintf(fs, "}\n\n");

   /* Remove selected entries (comma-separated alias list) */
   fprintf(fs, "function removeClick(rml) {\n");
   fprintf(fs, "   var lst = '';\n");
   fprintf(fs, "   if (rml.length > 0)\n");
   fprintf(fs, "      for (var i = 0; i < rml.length; i++) {\n");
   fprintf(fs, "         if (rml[i].checked == true)\n");
   fprintf(fs, "            lst += rml[i].value + ',';\n");
   fprintf(fs, "      }\n");
   fprintf(fs, "   else if (rml.checked == true)\n");
   fprintf(fs, "      lst = rml.value;\n");
   fprintf(fs, "   var loc = 'wireguardcfg.cmd?action=remove&rmLst=' + lst;\n");
   fprintf(fs, "   loc += '&sessionKey=%d';\n", glbCurrSessionKey);
   fprintf(fs, "   location = loc;\n");
   fprintf(fs, "}\n\n");

   fprintf(fs, "// done hiding -->\n");
   fprintf(fs, "</script>\n");
}


/* Human-readable age from wg last-handshake epoch seconds */
static void wgFormatHandshake(UINT64 hsSec, char *buf, size_t buflen)
{
   time_t               now;
   unsigned long long   age;

   if (buflen == 0)
      return;
   if (hsSec == 0)
   {
      snprintf(buf, buflen, "never");
      return;
   }
   now = time(NULL);
   if ((time_t)hsSec > now)
   {
      snprintf(buf, buflen, "recent");
      return;
   }
   age = (unsigned long long)(now - (time_t)hsSec);
   if (age < 60)
      snprintf(buf, buflen, "%llu s ago", age);
   else if (age < 3600)
      snprintf(buf, buflen, "%llu min ago", age / 60);
   else if (age < 86400ULL)
      snprintf(buf, buflen, "%llu h ago", age / 3600ULL);
   else
      snprintf(buf, buflen, "%llu d ago", age / 86400ULL);
}


/* -----------------------------------------------------------------------
 * fillWgInfo
 *
 * Iterates all Interface.{i}. instances and writes one table row each.
 * For each interface, also look at its first Peer sub-instance for endpoint
 * and allowed-IPs display.  Merges `wg show all dump` for runtime listen port,
 * peer endpoint, rx/tx, and last handshake (see rutWireGuard_collectRuntimeStats).
 * ----------------------------------------------------------------------- */
static void fillWgInfo(FILE *fs)
{
   InstanceIdStack intfIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack peerIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2WireGuardInterfaceObject     *intfObj = NULL;
   Dev2WireGuardInterfacePeerObject *peerObj = NULL;
   RutWgRuntimeTable                 rt;

   rutWireGuard_collectRuntimeStats(&rt);

   while (cmsObj_getNext(MDMOID_DEV2_WIRE_GUARD_INTERFACE, &intfIidStack,
                         (void **)&intfObj) == CMSRET_SUCCESS)
   {
      const char *allowedIPs = "&mdash;";
      const RutWgRuntimeIfRec *rtIf = NULL;
      const RutWgRuntimePeerRec *rtp = NULL;
      char epBuf[160];
      char listenPortStr[24] = {0};
      char rxBuf[32];
      char txBuf[32];
      char hsBuf[64];

      /* Try to get first peer */
      INIT_INSTANCE_ID_STACK(&peerIidStack);
      peerObj = NULL;
      if (cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_WIRE_GUARD_INTERFACE_PEER,
                                       &intfIidStack, &peerIidStack,
                                       OGF_NO_VALUE_UPDATE,
                                       (void **)&peerObj) == CMSRET_SUCCESS)
      {
         if (peerObj->allowedIPs && peerObj->allowedIPs[0])
            allowedIPs = peerObj->allowedIPs;
      }

      if (intfObj->name != NULL && intfObj->name[0] != '\0')
         rtIf = rutWireGuard_runtimeFindIf(&rt, intfObj->name);
      if (rtIf != NULL && peerObj != NULL && peerObj->publicKey != NULL)
         rtp = rutWireGuard_runtimeFindPeer(rtIf, peerObj->publicKey);

      /* Listen port: MDM value, else kernel-assigned from dump when MDM was 0 */
      if (intfObj->listenPort != 0)
         snprintf(listenPortStr, sizeof(listenPortStr), "%u", intfObj->listenPort);
      else if (rtIf != NULL && rtIf->listenPort != 0)
         snprintf(listenPortStr, sizeof(listenPortStr), "%u", rtIf->listenPort);
      else
         cmsUtl_strcpy(listenPortStr, "(random)");

      /* Peer endpoint: prefer runtime (server / NAT), else MDM config */
      epBuf[0] = '\0';
      if (rtp != NULL && rtp->endpoint[0] != '\0')
         snprintf(epBuf, sizeof(epBuf), "%s", rtp->endpoint);
      else if (peerObj != NULL && peerObj->endpointAddress != NULL &&
               peerObj->endpointAddress[0] != '\0')
         snprintf(epBuf, sizeof(epBuf), "%s:%u",
                  peerObj->endpointAddress, peerObj->endpointPort);

      if (rtp != NULL)
      {
         snprintf(rxBuf, sizeof(rxBuf), "%llu",
                  (unsigned long long)rtp->rxBytes);
         snprintf(txBuf, sizeof(txBuf), "%llu",
                  (unsigned long long)rtp->txBytes);
         wgFormatHandshake(rtp->lastHandshakeSec, hsBuf, sizeof(hsBuf));
      }
      else
      {
         cmsUtl_strcpy(rxBuf, "&mdash;");
         cmsUtl_strcpy(txBuf, "&mdash;");
         cmsUtl_strcpy(hsBuf, "&mdash;");
      }

      fprintf(fs, "   <tr>\n");
      fprintf(fs, "      <td>%s</td>\n",
              intfObj->name    ? intfObj->name    : "");
      fprintf(fs, "      <td>%s</td>\n",
              intfObj->addresses ? intfObj->addresses : "&mdash;");
      fprintf(fs, "      <td>%s</td>\n", listenPortStr);
      fprintf(fs, "      <td>%s</td>\n",
              epBuf[0] != '\0' ? epBuf : "&mdash;");
      fprintf(fs, "      <td>%s</td>\n", allowedIPs);
      fprintf(fs, "      <td>%s</td>\n",
              intfObj->status ? intfObj->status : "Down");
      fprintf(fs, "      <td>%s</td>\n", rxBuf);
      fprintf(fs, "      <td>%s</td>\n", txBuf);
      fprintf(fs, "      <td>%s</td>\n", hsBuf);
      fprintf(fs, "      <td align='center'>"
                  "<input type='checkbox' name='rml' value='%s'>"
                  "</td>\n",
              intfObj->alias ? intfObj->alias : "");
      fprintf(fs, "   </tr>\n");

      if (peerObj)
         cmsObj_free((void **)&peerObj);
      cmsObj_free((void **)&intfObj);
   }
}


/* -----------------------------------------------------------------------
 * cgiWireGuardView  (list page — same as cgiGreView pattern)
 * ----------------------------------------------------------------------- */
static void cgiWireGuardView(FILE *fs)
{
   writeWgHeader(fs);
   writeWgScript(fs);
   writeWgBody(fs);

   fprintf(fs, "<b>WireGuard Tunnel Connections</b><br><br>\n");
   fprintf(fs, "Add or remove WireGuard VPN tunnel connections "
               "from this page.<br><br>\n");

   fprintf(fs, "<center>\n");
   fprintf(fs, "<table border='1' cellpadding='4' cellspacing='0'>\n");
   fprintf(fs, "   <tr>\n");
   fprintf(fs, "      <td class='hd'>Interface</td>\n");
   fprintf(fs, "      <td class='hd'>Tunnel Address</td>\n");
   fprintf(fs, "      <td class='hd'>Listen Port</td>\n");
   fprintf(fs, "      <td class='hd'>Peer Endpoint</td>\n");
   fprintf(fs, "      <td class='hd'>Allowed IPs</td>\n");
   fprintf(fs, "      <td class='hd'>Status</td>\n");
   fprintf(fs, "      <td class='hd'>Received (B)</td>\n");
   fprintf(fs, "      <td class='hd'>Sent (B)</td>\n");
   fprintf(fs, "      <td class='hd'>Last handshake</td>\n");
   fprintf(fs, "      <td class='hd'>Remove</td>\n");
   fprintf(fs, "   </tr>\n");

   fillWgInfo(fs);

   fprintf(fs, "</table><br>\n");
   fprintf(fs, "<input type='button' onClick='addClick()' "
               "value='Add New Tunnel'>\n");
   fprintf(fs, "<input type='button' onClick='removeClick(this.form.rml)' "
               "value='Remove'><br><br>\n");
   fprintf(fs, "</center>\n");

   fprintf(fs, "</form>\n");
   fprintf(fs, "</blockquote>\n");
   fprintf(fs, "</body>\n");
   fprintf(fs, "</html>\n");
   fflush(fs);
}


/* -----------------------------------------------------------------------
 * cgiWireGuardCfgView  — renders wireguardcfg.html (the add form)
 * ----------------------------------------------------------------------- */
static void cgiWireGuardCfgView(FILE *fs)
{
   char path[WEB_BUF_SIZE_MAX];
   makePathToWebPage(path, sizeof(path), "wireguardcfg.html");
   do_ej(path, fs);
   fflush(fs);
}


/* -----------------------------------------------------------------------
 * cgiWireGuardRemove
 *
 * Removes all WireGuard Interface instances listed in the "rmLst"
 * query parameter (comma-separated Alias values).
 * ----------------------------------------------------------------------- */
static void cgiWireGuardRemove(char *query, FILE *fs)
{
   char lst[BUFLEN_1024];
   char cmd[BUFLEN_264];
   char *pToken = NULL, *pLast = NULL;
   CmsRet ret = CMSRET_SUCCESS;

   cgiGetValueByName(query, "rmLst", lst);
   pToken = strtok_r(lst, ",", &pLast);
   while (pToken != NULL)
   {
      if (pToken[0] != '\0')
      {
         ret = dalWireGuard_deleteEntry_dev2(pToken);
         if (ret != CMSRET_SUCCESS)
            break;
      }
      pToken = strtok_r(NULL, ",", &pLast);
   }

   if (ret == CMSRET_SUCCESS)
   {
      glbSaveConfigNeeded = TRUE;
      cgiWireGuardView(fs);
   }
   else
   {
      snprintf(cmd, sizeof(cmd),
               "Cannot remove WireGuard tunnel entry.<br>Status: %d.", ret);
      cgiWriteMessagePage(fs, "WireGuard Remove Error",
                          cmd, "wireguardcfg.cmd?action=view");
   }
}


/* -----------------------------------------------------------------------
 * cgiWireGuardApply
 *
 * Parses the query string from wireguardcfg.cmd?action=apply
 * and calls dalWireGuard_addEntry_dev2.
 *
 * Query parameters (all from wireguardcfg.html form):
 *   wgName           - Linux interface name (may be empty → auto)
 *   wgPrivKey        - base64 private key
 *   wgListenPort     - UDP listen port (0 = random)
 *   wgMTU            - MTU
 *   wgAddresses      - tunnel CIDR address(es)
 *   wgPeerPubKey     - peer public key
 *   wgPeerAllowedIPs - IPs routed to this peer (Allowed IPs)
 *   wgPeerEPAddr     - peer endpoint address
 *   wgPeerEPPort     - peer endpoint port
 *   wgPeerKeepalive  - persistent keepalive (seconds)
 * ----------------------------------------------------------------------- */
/* Shared query parse + dalWireGuard_addEntry_dev2 for apply / apply_xhr */
static CmsRet cgiWireGuardApplyParseAndSave(char *query,
                                            char *errField, UINT32 errFieldLen,
                                            char *errMsg, UINT32 errMsgLen)
{
   char name[CMS_IFNAME_LENGTH]   = {0};
   char privKey[BUFLEN_64]        = {0};
   char listenPortStr[BUFLEN_8]   = {0};
   char mtuStr[BUFLEN_8]          = {0};
   char addresses[BUFLEN_256]     = {0};
   char peerPubKey[BUFLEN_64]     = {0};
   char peerAllowedIPs[BUFLEN_512]= {0};
   char peerEPAddr[BUFLEN_256]    = {0};
   char peerEPPortStr[BUFLEN_8]   = {0};
   char peerKAStr[BUFLEN_8]       = {0};
   UINT32 listenPort, mtu, peerEPPort, peerKA;

   cgiGetValueByName(query, "wgName",          name);
   cgiGetValueByName(query, "wgPrivKey",        privKey);
   cgiGetValueByName(query, "wgListenPort",     listenPortStr);
   cgiGetValueByName(query, "wgMTU",            mtuStr);
   cgiGetValueByName(query, "wgAddresses",      addresses);
   cgiGetValueByName(query, "wgPeerPubKey",     peerPubKey);
   cgiGetValueByName(query, "wgPeerAllowedIPs", peerAllowedIPs);
   cgiGetValueByName(query, "wgPeerEPAddr",     peerEPAddr);
   cgiGetValueByName(query, "wgPeerEPPort",     peerEPPortStr);
   cgiGetValueByName(query, "wgPeerKeepalive",  peerKAStr);

   listenPort = (listenPortStr[0] != '\0') ? (UINT32)atoi(listenPortStr) : 0;
   mtu        = (mtuStr[0]       != '\0') ? (UINT32)atoi(mtuStr)        : 1420;
   peerEPPort = (peerEPPortStr[0]!= '\0') ? (UINT32)atoi(peerEPPortStr) : 51820;
   peerKA     = (peerKAStr[0]    != '\0') ? (UINT32)atoi(peerKAStr)     : 0;

   return dalWireGuard_addEntry_dev2(
               name[0]          ? name          : NULL,
               privKey[0]       ? privKey       : NULL,
               listenPort,
               mtu,
               addresses[0]     ? addresses     : NULL,
               NULL,
               peerPubKey[0]    ? peerPubKey    : NULL,
               peerAllowedIPs[0]? peerAllowedIPs: NULL,
               peerEPAddr[0]    ? peerEPAddr    : NULL,
               peerEPPort,
               peerKA,
               errField, errFieldLen,
               errMsg, errMsgLen);
}


static void cgiWireGuardApply(char *query, FILE *fs)
{
   char errField[48]  = {0};
   char errMsg[512]   = {0};
   char cmdPR[BUFLEN_512] = {0};
   CmsRet ret;

   ret = cgiWireGuardApplyParseAndSave(query,
                                       errField, sizeof(errField),
                                       errMsg, sizeof(errMsg));

   if (ret != CMSRET_SUCCESS)
   {
      if (errMsg[0] != '\0')
         snprintf(cmdPR, sizeof(cmdPR), "%s", errMsg);
      else
         snprintf(cmdPR, sizeof(cmdPR),
                  "WireGuard configuration save failed (status %d).", ret);
      cgiWriteMessagePage(fs, "WireGuard Apply Error", cmdPR,
                          "wireguardcfg.cmd?action=viewcfg");
      return;
   }

   glbSaveConfigNeeded = TRUE;
   cgiWireGuardView(fs);
}


/* Plain-text body for XHR: OK\\n<sessionKey>\\n  or  ERR|<field>|<msg>\\n<sessionKey>\\n */
static void cgiWireGuardApplyXhr(char *query, FILE *fs)
{
   char errField[48] = {0};
   char errMsg[512]  = {0};
   CmsRet ret;

   ret = cgiWireGuardApplyParseAndSave(query,
                                       errField, sizeof(errField),
                                       errMsg, sizeof(errMsg));

   cgiGetCurrSessionKey(0, NULL, NULL);

   if (ret == CMSRET_SUCCESS)
   {
      glbSaveConfigNeeded = TRUE;
      fprintf(fs, "OK\n%d\n", glbCurrSessionKey);
   }
   else
   {
      if (errField[0] == '\0')
         cmsUtl_strcpy(errField, "wgName");
      if (errMsg[0] == '\0')
         snprintf(errMsg, sizeof(errMsg),
                  "WireGuard configuration save failed (status %d).", ret);
      fprintf(fs, "ERR|%s|%s\n%d\n", errField, errMsg, glbCurrSessionKey);
   }
   fflush(fs);
}


/* -----------------------------------------------------------------------
 * cgiWireGuardGenKeyPlain  — AJAX: return "privKey|pubKey" plain text
 * ----------------------------------------------------------------------- */
static void cgiWireGuardGenKeyPlain(char *query, FILE *fs)
{
   char privKey[64] = {0};
   char pubKey[64]  = {0};
   CmsRet ret;

   ret = dalWireGuard_genKeypairOnly(privKey, pubKey, sizeof(privKey));
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("dalWireGuard_genKeypairOnly failed, ret=%d", ret);
      fprintf(fs, "ERROR");
      return;
   }

   fprintf(fs, "%s|%s", privKey, pubKey);
   fflush(fs);
}


/* -----------------------------------------------------------------------
 * cgiWireGuardPubKeyPlain  — AJAX: derive pubKey from given privKey
 * ----------------------------------------------------------------------- */
static void cgiWireGuardPubKeyPlain(char *query, FILE *fs)
{
   char privKey[64] = {0};
   char pubKey[64]  = {0};
   CmsRet ret;

   cgiGetValueByName(query, "wgPrivKey", privKey);
   if (privKey[0] == '\0')
   {
      fprintf(fs, "ERROR");
      return;
   }

   ret = dalWireGuard_pubkeyFromPrivkey(privKey, pubKey, sizeof(pubKey));
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("dalWireGuard_pubkeyFromPrivkey failed, ret=%d", ret);
      fprintf(fs, "ERROR");
      return;
   }

   fprintf(fs, "%s", pubKey);
   fflush(fs);
}


/* -----------------------------------------------------------------------
 * cgiWireGuard  — main dispatcher
 *
 * action=view        list page (no session key required)
 * action=viewcfg     add-form page (session key required)
 * action=apply       save new entry, back to list (session key required)
 * action=apply_xhr   same as apply, plain-text for XHR (session key required)
 * action=remove      delete entries, back to list (session key required)
 * action=genkey_plain AJAX: "privKey|pubKey"  (session key required)
 * action=pubkey_plain AJAX: derived pubKey    (session key required)
 * (default / empty)  same as action=view
 * ----------------------------------------------------------------------- */
void cgiWireGuard(char *query, FILE *fs)
{
   char action[BUFLEN_64] = {0};

   cgiGetValueByName(query, "action", action);

   if (cmsUtl_strcmp(action, "apply_xhr") == 0)
   {
      cgiWireGuardApplyXhr(query, fs);
   }
   else if (cmsUtl_strcmp(action, "apply") == 0)
   {
      cgiWireGuardApply(query, fs);
   }
   else if (cmsUtl_strcmp(action, "remove") == 0)
   {
      cgiWireGuardRemove(query, fs);
   }
   else if (cmsUtl_strcmp(action, "genkey_plain") == 0)
   {
      cgiWireGuardGenKeyPlain(query, fs);
   }
   else if (cmsUtl_strcmp(action, "pubkey_plain") == 0)
   {
      cgiWireGuardPubKeyPlain(query, fs);
   }
   else if (cmsUtl_strcmp(action, "viewcfg") == 0)
   {
      cgiWireGuardCfgView(fs);
   }
   else
   {
      /* action=view or empty: list page — no session key needed */
      cgiWireGuardView(fs);
   }
}


void cgiGetWgSuggestListenPort(int argc __attribute__((unused)),
                               char **argv __attribute__((unused)),
                               char *varValue)
{
   UINT32 p;

   if (varValue == NULL)
      return;

   p = dalWireGuard_suggestListenPort_dev2();
   snprintf(varValue, WEB_BIG_BUF_SIZE_MAX, "%u", (unsigned int)p);
}


void cgiGetWgExistingPeerEndpoints(int argc __attribute__((unused)),
                                   char **argv __attribute__((unused)),
                                   char *varValue)
{
   if (varValue == NULL)
      return;

   dalWireGuard_formatExistingPeerEndpointsJsLiteral_dev2(varValue,
                                                          WEB_BIG_BUF_SIZE_MAX);
}

#endif /* SUPPORT_WIREGUARD */
