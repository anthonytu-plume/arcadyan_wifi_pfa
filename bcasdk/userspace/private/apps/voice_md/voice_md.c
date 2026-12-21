/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "sysutil.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bcm_fsutils.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#include "bcm_voice_sys_hal.h"
#include "bcm_generic_voice_hal.h"
#include "cms_msg_pubsub.h"
#include <sysutil_net.h>
#include "voice_md_util.h"

extern int voice_hal_enable_restart;  // in voice_cb_thread.c


#define MAX_CMS_TIMEOUT_MSEC 1000 /* 1 second */
#define VOICE_BRIDGE_IF_NAME "br0"

#define MAX_VOICE_LINE_STATUS_LEN 32
#define MAX_VOICE_LINE_KEY_LEN 32
#define SIPCERTCONT_PATH      "/var/cert/sipcert.cert"
#define SIPCERTPRIV_PATH      "/var/cert/sipcert.priv"
#define SIPCERTTRUSTEDCA_PATH "/var/cert/sipcert.cacert"

static void *mdMsgHandle=NULL;  // this is the voice_md's msgHandle (not the busMngr)
/* this is the cms handle from HAL thread
 * TODO: Remove CMS message dependency from MD thread implementation
 * so the voice callback message handle will no longer be required.
 */
extern void *voiceCbMsgHandle;  
static CompMdProcessMsgConfig mdMsgConfig;  // passed into ZBus, cannot be on stack.

static const char *myNamespaces[] = {"Device.Services.VoiceService.",
                                     "Device.X_BROADCOM_COM_AppCfg.VoiceMdCfg.",
                                     "Device.X_BROADCOM_COM_AppCfg.VoiceHalThreadCfg.",
#ifdef BRCM_PKTCBL_SUPPORT
                                     "Device.Services.X_BROADCOM_COM_SNMPPKTCBL.",
                                     "Device.X_BROADCOM_COM_AppCfg.SnmpdCfg.",
                                     "Device.X_BROADCOM_COM_SnmpCfg.",
#endif /* BRCM_PKTCBL_SUPPORT */
                                     ""};

/* Cache the interface notify data, and the static DNS values.
 * This is because the static DNS values are not part of the interface
 * notification. Also, the order of the interface notify and the key/value
 * notify cannot be guaranteed.
 */
static BcmVoiceSysInterfaceInfoType sCachedBcmVoiceSys = {0};

/* ---- Private Function Prototypes -------------------------- */

static void parseStaticDnsKeyValue(char *pValue,
                                   char *pIPv4, unsigned int uIPv4Len,
                                   char *pIPv6, unsigned int uIPv6Len);
static BcmRet init_zbus();
static SINT32 voice_md_main();

/* ---- Private Functions ------------------------------------ */

static void usage()
{
   printf("usage: voice_md [-f] [-v num]\n");
   return;
}

/******************************************************************************
* FUNCTION:   isPhyAttached
*
* PURPOSE:    This function will check if the interface is attached to any
*             active, physical interfaces.
*
* PARAMETERS: pIfName      - interface name
*             pChildIfList - list of child interfaces (only useful for br0
*                            interface because it may not be attached)
*
* RETURNS:    TRUE if attached, FALSE otherwise.
*
* NOTE:       The content of pChildIfList may be modified by this function.
*             This is only done for convenience and efficiency.  A string
*             copy can be added in the future if this is not acceptable.
*****************************************************************************/
static UBOOL8 isPhyAttached(const char *pIfName, char *pChildIfList)
{
   if (strcmp(VOICE_BRIDGE_IF_NAME, pIfName))
   {
      /* All non-bridged interfaces should have physical attachments */
      return TRUE;
   }
   else
   {
      char *saveptr = NULL;
      char *token;
      char *str = pChildIfList;

      while (1) /* Forever */
      {
         token = strtok_r(str, ",", &saveptr);
         if (NULL == token)
         {
            break;
         }

         bcmuLog_debug("intf name(%s)", token);

         if (sysUtl_isInterfaceLinkUp(token))
         {
            return TRUE;
         }

         /* Reset string */
         str = NULL;
      }

      return FALSE;
   }
}

/*****************************************************************************
** FUNCTION:   convertPubSubToIfInfo
**
** PURPOSE:    To convert the PubSub type to voice system interface info type.
**
** PARAMETERS: pPubSub      - pointer to PubSub data, otherwise NULL.
**             pszStaticDNS - comma-separated string of static DNS addresses,
**                            otherwise NULL.
**             pIfInfo      - Pointer to interface info to be filled.
**
** RETURNS:    None
**
** NOTES:      None
**
*****************************************************************************/
static void convertPubSubToIfInfo(PubSubInterfaceMsgBody *pPubSub,
                                  char *pszStaticDNS,
                                  BcmVoiceSysInterfaceInfoType *pIfInfo)
{
   static char sCachedStaticDnsIPv4[BCMVOICESYS_IPV4_ADDR_LEN*2+1] = {0};
   static char sCachedStaticDnsIPv6[BCMVOICESYS_IPV6_ADDR_LEN*2+1] = {0};

   if (pszStaticDNS)
   {
      bcmuLog_debug("staticDNS(%s)", pszStaticDNS);

      /* Parse list of dnsServers into IPv4 and IPv6 addresses.
       * dnsServers can contain up to 4 IP addresses, separated by ",".
       * 2 IPv4 addresses, 2 IPv6 addresses.
       */
      parseStaticDnsKeyValue(pszStaticDNS,
                             sCachedStaticDnsIPv4, sizeof(sCachedStaticDnsIPv4),
                             sCachedStaticDnsIPv6, sizeof(sCachedStaticDnsIPv6));

      bcmuLog_debug("sCachedStaticDnsIPv4=[%s], sCachedStaticDnsIPv6=[%s]", sCachedStaticDnsIPv4, sCachedStaticDnsIPv6);

      /* Give preference to DHCP DNS. */
      if (sCachedStaticDnsIPv4[0] != '\0' && pIfInfo->v4DnsServers[0] == '\0')
      {
         snprintf(pIfInfo->v4DnsServers, sizeof(pIfInfo->v4DnsServers), "%s", sCachedStaticDnsIPv4);
      }
      if (sCachedStaticDnsIPv6[0] != '\0' && pIfInfo->v6DnsServers[0] == '\0')
      {
         snprintf(pIfInfo->v6DnsServers, sizeof(pIfInfo->v6DnsServers), "%s", sCachedStaticDnsIPv6);
      }
   }

   if (pPubSub)
   {
      bcmuLog_debug("intfName(%s), childrenIntfNames(%s), "
                    "isIpv4Up(%d), ipv4Addr(%s), dnsServers(%s), "
                    "isIpv6Up(%d), ipv6Addr(%s),"
                    "isLinkUp(%d)", 
                    pPubSub->intfName, pPubSub->childrenIntfNames,
                    pPubSub->isIpv4Up, pPubSub->ipv4Addr, pPubSub->dnsServers,
                    pPubSub->isIpv6Up, pPubSub->ipv6GlobalAddr,
                    pPubSub->isLinkUp);

      /* Copy over contents */
      pIfInfo->isPhyUp = isPhyAttached(pPubSub->intfName, pPubSub->childrenIntfNames);
      snprintf(pIfInfo->intfName, sizeof(pIfInfo->intfName), "%s", pPubSub->intfName);
      pIfInfo->isIpv4Up = pPubSub->isIpv4Up;
      snprintf(pIfInfo->ipv4Addr, sizeof(pIfInfo->ipv4Addr), "%s", pPubSub->ipv4Addr);

      /* Give preference to DHCP DNS server. */
      if (pPubSub->dnsServers[0] != '\0')
      {
         // Can't use snprintf here because src is longer than dest, and snprintf
         // will cause a fatal compiler warning
         memset(pIfInfo->v4DnsServers, 0, sizeof(pIfInfo->v4DnsServers));
         strncpy(pIfInfo->v4DnsServers, pPubSub->dnsServers, sizeof(pIfInfo->v4DnsServers)-1);
      }
      else if (sCachedStaticDnsIPv4[0] != '\0')
      {
         snprintf(pIfInfo->v4DnsServers, sizeof(pIfInfo->v4DnsServers), "%s", sCachedStaticDnsIPv4);
         bcmuLog_debug("Using cached IPv4 static DNS=[%s]\n", sCachedStaticDnsIPv4);
      }

      pIfInfo->isIpv6Up = pPubSub->isIpv6Up;
      snprintf(pIfInfo->ipv6GlobalAddr, sizeof(pIfInfo->ipv6GlobalAddr), "%s", pPubSub->ipv6GlobalAddr);

      /* Give preference to DHCP DNS server. */
      if (pPubSub->dnsServers[0] != '\0')
      {
         snprintf(pIfInfo->v6DnsServers, sizeof(pIfInfo->v6DnsServers), "%s", pPubSub->dnsServers);
      }
      else if (sCachedStaticDnsIPv6[0] != '\0')
      {
         snprintf(pIfInfo->v6DnsServers, sizeof(pIfInfo->v6DnsServers), "%s", sCachedStaticDnsIPv6);
         bcmuLog_debug("Using cached IPv6 static DNS=[%s]\n", sCachedStaticDnsIPv6);
      }

      /* Fill DHCP Options */
      voiceMdUtilFillDhcpOptions(pIfInfo);
   }
}

/*****************************************************************************
** FUNCTION:   copyContentFromFile
**
** PURPOSE:    Copy file contents from a file to a string.  Non-printable
**             characters will be converted to '.'.
**
** PARAMETERS: pPath  - Pointer to file path string
**             pTo    - Pointer to string where the file contents will be copied to
**             maxLen - Max length to be copied
**
** RETURNS:    None
**
** NOTES:      None
**
*****************************************************************************/
static void copyContentFromFile(const char *pPath, char *pTo, int maxLen)
{
   FILE *file = fopen(pPath, "r");

   bcmuLog_debug("pPath=%s, pTo=%p, maxLen=%d, file=%p", pPath, pTo, maxLen, file);

   if (file)
   {
      int c;
      char *pChar = pTo;

      while (pChar < pTo + maxLen - 1) {
         c = fgetc(file);

         if (c == EOF)
         {
            break;
         }

         if (isprint(c) || '\r' == c || '\n' == c)
         {
            *pChar = (char)c;
         }
         else
         {
            *pChar = '.';
         }
         pChar++;
      };
      *pChar = '\0';

      fclose(file);
   }
}

/*****************************************************************************
** FUNCTION:   cbSubsIfInfo
**
** PURPOSE:    Call back to subscribe or unsubscribe events from an interface.
**
** PARAMETERS: pIntfName - Interface name (NULL terminated string)
**             enable    - 1 to subscribe, 0 to unsubscribe
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbSubsIfInfo(char *pIntfName, uint8_t enable)
{
   int rc = 1;

   if (pIntfName == NULL || strlen( pIntfName ) <= 0)
   {
      bcmuLog_error("interface name is NULL!");
      return 0;
   }

   /* Subscribe/unsubscribe to PUBSUB_EVENT_KEY_VALUE. */
   {
      BcmRet ret;
      char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+1]={0};
      CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
      PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);

      // Fill out the parts of the msg structure needed by zbus_out_publishEvent.
      // Kind of silly to fill in a CMS msg, TODO: another version of this func
      // that just takes a sting of key=value.
      msg->src = EID_VOICE_HAL_THREAD;
      msg->dst = EID_VOICE_MD;
      msg->type = (enable ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
      msg->flags_request = (enable ? 1 : 0);  // subscribe is a request/response
      msg->flags_event = (enable ? 0 : 1);  // unsubscribe is an event
      msg->wordData = PUBSUB_EVENT_KEY_VALUE;
      msg->dataLength = sizeof(PubSubKeyValueMsgBody) + 1; // add null term

      snprintf(body->key, sizeof(body->key), "%s", BDK_KEY_DEVICE_DNS_STATIC_SERVERS);
      body->valueLen = 0;

      if (enable)
      {
         CmsMsgHeader *msgResp=NULL;
         UINT32 timeoutMs=5000;

         bcmuLog_debug("Sending req to voice_md and wait for reply (timeout=%d)", timeoutMs);
         ret = cmsMsg_sendAndGetReplyBufWithTimeout(voiceCbMsgHandle, msg,
                                                    &msgResp, timeoutMs);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("sendAndGetReplyBuf PUBSUB_EVENT_KEY_VALUE pIntfName=%s failed, ret=%d", pIntfName, ret);
            rc = 0;
         }
         else
         {
            bcmuLog_notice("got subscribe response: wordData=%d dataLength=%d",
                           msgResp->wordData, msgResp->dataLength);

            CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
         }
      }
      else
      {
          // Unsubscribe: is an event, so just send msg, no response.
          bcmuLog_debug("Sending unsubscribe event to voice_md");

          ret = cmsMsg_send(voiceCbMsgHandle, msg);
          if (ret != BCMRET_SUCCESS)
          {
              bcmuLog_error("send unsubscribe PUBSUB_EVENT_KEY_VALUE failed, ret=%d", ret);
              rc = 0;
          }
      }
   }

   /* Subscribe/unsubscribe to PUBSUB_EVENT_INTERFACE. */
   {
      char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody)]={0};
      CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
      PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *)(msgHdr + 1);
      BcmRet ret;

      bcmuLog_notice("Entered: enable=%d interface=%s", enable, pIntfName);

      if (0 == strcmp("Any_WAN", pIntfName) && enable)
      {
         /* Any_WAN cannot be supported at this time because sysmgmt does not handle it
          * and we are not able to subscribe to all WAN interface events to filter for
          * the PUBSUB_INTF_TAG_DEFAULT_WAN (Default_WAN) tag.
          * We will subscrbe to the Any_WAN interface but sysmgmt will not populate it
          * so we will never get any events for it. */
         bcmuLog_notice("Any_WAN is not supported but will subscribe to it anyways");
      }

      snprintf(msgBody->intfName, sizeof(msgBody->intfName), "%s", pIntfName);

      // fill in header info
      msgHdr->src = EID_VOICE_HAL_THREAD;
      msgHdr->dst = EID_VOICE_MD;
      msgHdr->type = (enable ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
      msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
      msgHdr->flags_request = (enable ? 1 : 0); // subscribe is request
      msgHdr->flags_event = (enable ? 0 : 1);   // unsubscribe is an event
      msgHdr->dataLength = sizeof(PubSubInterfaceMsgBody);

      if (enable)
      {
         CmsMsgHeader *msgResp=NULL;
         UINT32 timeoutMs=5000;

         bcmuLog_debug("Sending req to voice_md (%d) and wait for reply (timeout=%d)", msgHdr->dst, timeoutMs);
         ret = cmsMsg_sendAndGetReplyBufWithTimeout(voiceCbMsgHandle, msgHdr,
                                                    &msgResp, timeoutMs);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("sendAndGetReplyBuf pIntfName=%s failed, ret=%d", pIntfName, ret);
            rc = 0;
         }
         else
         {
            bcmuLog_notice("got subscribe response: wordData=%d dataLength=%d",
                           msgResp->wordData, msgResp->dataLength);

            CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
         }
      }
      else
      {
          // Unsubscribe: is an event, so just send msg, no response.
          bcmuLog_debug("Sending unsubscribe event to voice_md (%d)", msgHdr->dst);

          ret = cmsMsg_send(voiceCbMsgHandle, msgHdr);
          if (ret != BCMRET_SUCCESS)
          {
              bcmuLog_error("send unsubscribe on interface=%s failed, ret=%d", pIntfName, ret);
              rc = 0;
          }
      }
   }
   return rc;
}

/*****************************************************************************
** FUNCTION:   cbSetFirewallRule
**
** PURPOSE:    Call back to set a particular firewall rule.
**
** PARAMETERS: pFirewallRule - Pointer to firewall rule struct.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbSetFirewallRule(BcmVoiceSysFirewallRuleType *pFirewallRule)
{
   CmsRet ret;
   uint8_t res;
   char *buff = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(FirewallCtlMsgBody),
                             ALLOC_ZEROIZE);
   CmsMsgHeader *pMsg = (CmsMsgHeader *)buff;
   FirewallCtlMsgBody *pBody = (FirewallCtlMsgBody *)(pMsg + 1);

   bcmuLog_notice("enable(%d), filterName(%s), protocol(%s)",
                  pFirewallRule->enable, pFirewallRule->filterName, pFirewallRule->protocol);

   pMsg->type = CMS_MSG_FIREWALL_CTL;
   pMsg->dst = EID_VOICE_MD;
   pMsg->src = EID_VOICE_HAL_THREAD;
   pMsg->flags_event = 1;
   pMsg->dataLength = sizeof(FirewallCtlMsgBody);

   /* Copy over parameters */
   pBody->enable = pFirewallRule->enable;
   snprintf(pBody->name, sizeof(pBody->name), "%s", pFirewallRule->filterName);
   snprintf(pBody->intfName, sizeof(pBody->intfName), "%s", pFirewallRule->ifName);
   snprintf(pBody->protocol, sizeof(pBody->protocol), "%s", pFirewallRule->protocol);
   pBody->isIpv6 = strchr(pFirewallRule->sourceIPAddress, ':') ? TRUE : FALSE;
   /* sourcePort leave empty */
   pBody->destinationPort = pFirewallRule->destinationPort;
   snprintf(pBody->sourceIPAddress, sizeof(pBody->sourceIPAddress), "%s", pFirewallRule->sourceIPAddress);
   if (!pBody->isIpv6)  // Netmask is not allowed for IPv6, not sure why
   {
      snprintf(pBody->sourceNetMask, sizeof(pBody->sourceNetMask), "%s", pFirewallRule->sourceNetMask);
   }
   /* destinationIPAddress leave empty */
   /* destinationNetMask leave empty */


   bcmuLog_debug("Sending firewall req to voice_md (%d)", pMsg->dst);

   ret = cmsMsg_send(voiceCbMsgHandle, pMsg);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("failed to set firewall on %s ret=%d", pFirewallRule->filterName, ret);
      res = 0;
   }
   else
   {
      res = 1;
   }

   /* Free buffer */
   cmsMem_free(buff);

   return res;
}

/*****************************************************************************
** FUNCTION:   cbGetCertInfo
**
** PURPOSE:    Call back to retrieve the certificate info for the system.
**
** PARAMETERS: pCertInfo - Pointer to certificate info to be filled.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static uint8_t cbGetCertInfo(BcmVoiceSysCertificateInfoType *pCertInfo)
{
   copyContentFromFile(SIPCERTCONT_PATH, pCertInfo->localSipCertContents,
                       sizeof(pCertInfo->localSipCertContents));
   copyContentFromFile(SIPCERTPRIV_PATH, pCertInfo->localSipCertPrivKey,
                       sizeof(pCertInfo->localSipCertPrivKey));
   copyContentFromFile(SIPCERTTRUSTEDCA_PATH,
                       pCertInfo->trustedCaSipCertContents,
                       sizeof(pCertInfo->trustedCaSipCertContents));

   return 1;
}

/*****************************************************************************
** FUNCTION:   cbPublishKeyValue
**
** PURPOSE:    Call back which allows the Voice stack to publish various
**             key values to the system, currently only needed for TR69
**             active notifications.
**
** PARAMETERS: pub: 0 means unpublish
**             key: pointer to key string.
**             value: pointer to value string.
**
** RETURNS:    1 if successful, 0 otherwise
**
** NOTES:      None
**
*****************************************************************************/
static int cbPublishKeyValue(int pub, const char *key, const char *value)
{
   CmsMsgHeader *msgHdr=NULL;
   PubSubKeyValueMsgBody *msgBody=NULL;
   const char *safeValue=NULL;
   UINT32 len;
   BcmRet ret;

   if (key == NULL || value == NULL)
   {
      bcmuLog_error("key/value is NULL!");
      return 0;
   }

   safeValue = value;

   len = sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+strlen(safeValue)+1;
   msgHdr = (CmsMsgHeader *) cmsMem_alloc(len, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      bcmuLog_error("Alloc of %d bytes failed", len);
      return 0;
   }
   msgBody = (PubSubKeyValueMsgBody *) (msgHdr+1);

   bcmuLog_notice("Entered: pub=%d key=%s value=%s",
                  pub, key, safeValue);
   // Fill in msgBody
   snprintf(msgBody->key, sizeof(msgBody->key), "%s", key);
   msgBody->valueLen = strlen(safeValue)+1;  // length includes null term
   snprintf((char *)(msgBody+1), msgBody->valueLen, "%s", safeValue);

   // fill in header info
   msgHdr->src = EID_VOICE_HAL_THREAD;
   msgHdr->dst = EID_VOICE_MD;
   msgHdr->type = (pub ? CMS_MSG_PUBLISH_EVENT : CMS_MSG_UNPUBLISH_EVENT);
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_event = 1;  // publish and unpublish are both events
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody) + msgBody->valueLen;
   
   // Send to voice_md (which is the user of the HAL) using the voice_cb_thread's
   // msgHandle.
   ret = cmsMsg_send(voiceCbMsgHandle, msgHdr);
   cmsMem_free(msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not send publish kv %s=%s, ret=%d",
                    key, safeValue, ret);
      return 0;
   }

   bcmuLog_debug("pub=%d kv %s=%s sent!", pub, key, safeValue);
   return 1;
}

/*****************************************************************************
* FUNCTION:    parseStaticDnsKeyValue
*
* PURPOSE:     Helper function to take a comma-separated string of IP addresses,
*              and separate the addresses into IPv4 and IPv6 comma-separated
*              strings.
*
* PARAMETERS:  pValue   - [IN] string containing comma-separated list of IP addresses
*              pIPv4    - [IN/OUT] buffer containing the comma-separated list of IPv4 addresses
*              uIPv4Len - [IN] length of pIPv4 buffer including NULL character
*              pIPv6    - [IN/OUT] buffer containing the comma-separated list of IPv4 addresses
*              uIPv6Len - [IN] length of pIPv6 buffer including NULL character
*
* RETURNS:     void
*
* NOTE:        None
*****************************************************************************/
static void parseStaticDnsKeyValue(char *pValue,
                                   char *pIPv4, unsigned int uIPv4Len,
                                   char *pIPv6, unsigned int uIPv6Len)
{
   char szDnsIPv4[BCMVOICESYS_IPV4_ADDR_LEN*2+1] = {0};
   char szDnsIPv6[BCMVOICESYS_IPV6_ADDR_LEN*2+1] = {0};
   int i = 0;
   char *saveptr = pValue;
   char *token;

   /* dnsServers can contain up to 4 IP addresses, separated by ",".
    * 2 IPv4 addresses, 2 IPv6 addresses.
    */
   for (i = 0; i < 4; i++)
   {
      token = strtok_r(saveptr, ",", &saveptr);
      if (NULL == token)
      {
         /* Stop processing */
         break;
      }

      /* If we find a ':' in this token, then it's IPv6 address. */
      if (strchr(token, ':'))
      {
         if (szDnsIPv6[0] == '\0')
         {
            snprintf(szDnsIPv6, sizeof(szDnsIPv6), "%s", token);
         }
         else
         {
            strncat(szDnsIPv6, ",", sizeof(szDnsIPv6)-strnlen(szDnsIPv6, sizeof(szDnsIPv6))-1);
            strncat(szDnsIPv6, token, sizeof(szDnsIPv6)-strnlen(szDnsIPv6, sizeof(szDnsIPv6))-1);
         }
      }
      else if (strchr(token, '.'))
      {
         if (szDnsIPv4[0] == '\0')
         {
            snprintf(szDnsIPv4, sizeof(szDnsIPv4), "%s", token);
         }
         else
         {
            strncat(szDnsIPv4, ",", sizeof(szDnsIPv4)-strnlen(szDnsIPv4, sizeof(szDnsIPv4))-1);
            strncat(szDnsIPv4, token, sizeof(szDnsIPv4)-strnlen(szDnsIPv4, sizeof(szDnsIPv4))-1);
         }
      }
   }

   /* Cache the static DNS IPv4 and IPv6 addresses. */
   if (szDnsIPv4[0] != '\0')
   {
      snprintf(pIPv4, uIPv4Len, "%s", szDnsIPv4);
   }
   if (szDnsIPv6[0] != '\0')
   {
      snprintf(pIPv6, uIPv6Len, "%s", szDnsIPv6);
   }
}

// Used by daemonization code (!foreground)
static SINT32 parent_pid = -1;
static SINT32 parent_got_hup = 0;
static void sighup_catcher(int sig __attribute__((unused)))
{
   parent_got_hup=1;
}

int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   UBOOL8 foreground=FALSE;
   BcmRet ret;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "fv:")) != -1)
   {
      switch(c)
      {
      case 'f':
         foreground = TRUE;
         break;

      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   /*
    * If not running in foreground, create a child that will run as the
    * daemon.  The parent will keep SYSV init from continuing until it gets
    * a signal from the child (SIGHUP) that everything is read.
    */
   if (!foreground)
   {
      SINT32 pid;

      parent_pid = getpid();
      pid = fork();
      if (pid < 0)
      {
         printf("%s: could not fork!  Startup failed.\n", argv[0]);
         exit(-1);
      }

      if (pid  > 0)
      {
         /* this is the parent */
         signal(SIGHUP, sighup_catcher);
         signal(SIGCHLD, sighup_catcher);  // in case child dies
         while (parent_got_hup == 0)
         {
            sleep(30);
         }
         if (!parent_got_hup)
         {
            printf("%s: child daemon process not initialized!\n", argv[0]);
            exit(-1);
         }
         exit(0);
      }

      // Child process calls this to cleanup and setup its environment.
      compMd_initDaemon();
   }

   // First init the HAL (southbound), which will init the voice stack.
   {
      /* Call HAL initialization */
      bcmvoicesys_init();
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevelEx(logLevel, sysUtl_getThreadId(), EID_VOICE_MD);
   }

   // Now init the northbound interface, which includes Zbus and namespace
   {
      ret = compMd_initVoiceNorth(myNamespaces, &mdMsgHandle);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_initVoiceNorth failed ret=%d", ret);
         exit(-1);
      }

      ret = init_zbus();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("init zbus failed ret=%d", ret);
         exit(-1);
      }
      if (parent_pid != -1)
      {
         // Let parent know initialization is done.
         kill(parent_pid, SIGHUP);
      }
   }

   /* Register callback functions */
   bcmvoicesys_hal_register_cb(cbSubsIfInfo, cbSetFirewallRule, cbGetCertInfo);
   generic_hal_register_cb(cbPublishKeyValue);

   r = voice_md_main();
   return r;
}

/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
static int voiceMd_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;
   BcmRet bcmret = BCMRET_INTERNAL_ERROR;

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
      case CMS_MSG_FIREWALL_CTL:

         /* This call must be non-blocking! */
         bcmret = zbus_out_firewallCtl(BDK_COMP_VOICE, msg);
         msgProcessed = 1;

         break;

      case CMS_MSG_UNSUBSCRIBE_EVENT:

         bcmret = zbus_out_subscribeEvent(BDK_COMP_VOICE, msg, NULL);
         if( bcmret != BCMRET_SUCCESS )
         {
             bcmuLog_error("zbus_out_subscribeEvent failed, ret=%d, type(0x%08X)",
                           bcmret, msg->type);
         }
         msgProcessed = 1;
         break;

      case CMS_MSG_SUBSCRIBE_EVENT:
         {
            if (msg->wordData == PUBSUB_EVENT_INTERFACE)
            {
               CmsMsgHeader *pReply = NULL;

               bcmret = zbus_out_subscribeEvent(BDK_COMP_VOICE, msg, &pReply);
               if (BCMRET_SUCCESS == bcmret && pReply != NULL)
               {
                  PubSubInterfaceMsgBody *pBody = (PubSubInterfaceMsgBody *) (pReply+1);

                  /* send reply to HAL thread to confirm the request
                   * successful.
                   */
                  cmsMsg_sendReply(mdMsgHandle, msg, CMSRET_SUCCESS);

                  /* if the response contains current interface status, 
                   * update the MDM sysAccess object
                   */
                  if (pReply->dataLength >= sizeof(PubSubInterfaceMsgBody))
                  {
                     if (pBody)
                     {
                        /* Convert to BcmVoiceSysInterfaceInfoType type */
                        convertPubSubToIfInfo(pBody, NULL, &sCachedBcmVoiceSys);

                        /* Call HAL API */
                        bcmvoicesys_hal_interface_info_notify(&sCachedBcmVoiceSys);
                     }
                     else
                     {
                        bcmuLog_error("PUBSUB_EVENT_INTERFACE - pBody is NULL");
                     }
                  }

                  CMSMEM_FREE_BUF_AND_NULL_PTR(pReply);
               }
               else
               {
                  cmsMsg_sendReply(mdMsgHandle, msg, CMSRET_INTERNAL_ERROR);
                  bcmuLog_error("zbus_out_subscribeEvent failed, ret=%d, type(0x%08X)",
                                bcmret, msg->type);
               }
               msgProcessed = 1;
            }
            else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
            {
               CmsMsgHeader *pReply = NULL;

               bcmret = zbus_out_subscribeEvent(BDK_COMP_VOICE, msg, &pReply);
               if (BCMRET_SUCCESS == bcmret && pReply != NULL)
               {
                  PubSubKeyValueMsgBody *pKeyBody = (PubSubKeyValueMsgBody *) (pReply+1);

                  /* send reply to HAL thread to confirm the request
                   * successful.
                   */
                  cmsMsg_sendReply(mdMsgHandle, msg, CMSRET_SUCCESS);

                  /* if the response contains current interface status, 
                   * update the MDM sysAccess object
                   */
                  if (pReply->dataLength >= sizeof(PubSubKeyValueMsgBody)+1)
                  {
                     if (pKeyBody)
                     {
                        if (!strncmp(pKeyBody->key, BDK_KEY_DEVICE_DNS_STATIC_SERVERS, sizeof(pKeyBody->key)))
                        {
                           char *value = (char *)(pKeyBody+1);
                           if (value)
                           {
                              /* Convert to BcmVoiceSysInterfaceInfoType type */
                              convertPubSubToIfInfo(NULL, value, &sCachedBcmVoiceSys);

                              /* Call HAL API */
                              bcmvoicesys_hal_interface_info_notify(&sCachedBcmVoiceSys);
                           }
                        }
                     }
                     else
                     {
                        bcmuLog_error("PUBSUB_EVENT_KEY_VALUE - pKeyBody is NULL");
                     }
                  }

                  CMSMEM_FREE_BUF_AND_NULL_PTR(pReply);
               }
               else
               {
                  cmsMsg_sendReply(mdMsgHandle, msg, CMSRET_INTERNAL_ERROR);
                  bcmuLog_error("zbus_out_subscribeEvent failed, ret=%d, type(0x%08X)",
                                bcmret, msg->type);
               }
               msgProcessed = 1;
            }
         }
         break;
      case CMS_MSG_CONFIG_WRITTEN:
         bcmuLog_error("voice_md got CONFIG_WRITTEN msg, forward to HAL thread");
         // this message should have gone to the bus manager (voice_hal_thread)
         // in the first place.  Should not have come here.  Forward it.
         msg->dst = EID_VOICE_HAL_THREAD;
         cmsMsg_send(mdMsgHandle, msg);
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE from %lu (0x%lx) shutdownInProgress=%d",
                       msg->src, msg->src, bcmUtl_isShutdownInProgress());
         // tell the voice HAL not to respawn voice app when it exits.
         voice_hal_enable_restart = 0;
         compMd_cleanupVoice(mdMsgHandle);

         // Even though we handled the message here, set msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // Do not free msg here.  It is done by compMd_processMsg.
   return msgProcessed;
}

static void voiceMd_processNotifyEvent(void *arg, CmsMsgHeader *msg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;

   // Sanity check inputs
   if (config == NULL)
   {
      bcmuLog_error("callback context is NULL");
      return;
   }
   if (config->msgHandle == NULL)
   {
      bcmuLog_error("msgHandle is NULL");
      return;
   }
   if (msg == NULL)
   {
      bcmuLog_error("msg is NULL");
      return;
   }

   bcmuLog_notice("Entered: msg type=0x%x wordData=%d len=%d dst=%d",
                   msg->type, msg->wordData, msg->dataLength, msg->dst);

   if (msg->wordData == PUBSUB_EVENT_INTERFACE)
   {
      PubSubInterfaceMsgBody *pBody = (PubSubInterfaceMsgBody *) (msg+1);
      if (pBody)
      {
         if (msg->dataLength >= sizeof(PubSubInterfaceMsgBody))
         {
            /* Convert to BcmVoiceSysInterfaceInfoType type */
            convertPubSubToIfInfo(pBody, NULL, &sCachedBcmVoiceSys);

            /* Call HAL API */
            bcmvoicesys_hal_interface_info_notify(&sCachedBcmVoiceSys);
         }
         else
         {
            bcmuLog_error("Malformed msg PubSubInterfaceMsgBody, length too short %d", msg->dataLength);
         }
      }
      else
      {
         bcmuLog_error("PUBSUB_EVENT_INTERFACE, pBody is NULL");
      }
   }
   else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *pKeyBody = (PubSubKeyValueMsgBody *) (msg+1);
      if (!pKeyBody)
      {
         bcmuLog_error("pKeyBody is NULL");
      }
      else
      {
         char *value = (char *)(pKeyBody+1);
         if (!value)
         {
            bcmuLog_error("value is NULL pKeyBody+1");
         }
         else
         {
            bcmuLog_debug("PUBSUB_EVENT_KEY_VALUE, key=[%s] value=[%s]", pKeyBody->key, value);

            if (msg->dataLength >= sizeof(PubSubKeyValueMsgBody)+1)
            {
               /* Value is guaranteed to be a string, even if it is just a null
                * termination char.
                */
               if (!strncmp(pKeyBody->key, BDK_KEY_DEVICE_DNS_STATIC_SERVERS, sizeof(pKeyBody->key)))
               {
                  /* Convert to BcmVoiceSysInterfaceInfoType type */
                  convertPubSubToIfInfo(NULL, value, &sCachedBcmVoiceSys);

                  /* Call HAL API */
                  bcmvoicesys_hal_interface_info_notify(&sCachedBcmVoiceSys);
               }
            }
            else
            {
               bcmuLog_error("Malformed msg PubSubKeyValueMsgBody, length too short %d", msg->dataLength);
            }
         }
      }
   }
   else
   {
      bcmuLog_error("Unhandled msg type %d", msg->wordData);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;
}

/** Initialize the generic zbus, must do it here instead of compMd_initVoice
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
  */
static BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   bcmuLog_notice("Entered:");

   memset(&mdMsgConfig, 0, sizeof(mdMsgConfig));
   cmsMsg_getEventHandle(mdMsgHandle, &msgFd);
   mdMsgConfig.msgHandle = mdMsgHandle;
   mdMsgConfig.processSpecificCmsMessageFp = voiceMd_processSpecificCmsMessage;
   mdMsgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   mdMsgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   mdMsgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &mdMsgConfig;
   busConfig.processNotifyEventFp = voiceMd_processNotifyEvent; // use custom handler for notify so we can call into HAL
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", VOICE_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", VOICE_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", VOICE_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);
   zbusIntf_addNotifyMethod(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

/** This is the main loop of the Voice management daemon.
 */
static SINT32 voice_md_main()
{
   int rv = 0;

   bcmuLog_notice("==>Entered:");

   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsMsg_cleanup(&mdMsgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
