/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation - BDK-specific functions.
*
*****************************************************************************/

#if defined(BRCM_BDK_BUILD)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>

#include "owsvc_api.h"
#include "owrut_cmsdefs.h"
#include "owrut_bdkapi.h"
#include "owrut_l3.h"
#include "bcm_fsutils.h"

/* CMS/BDK-specific header files. */
#include "cms_msg.h"
#include "cms_msg_pubsub.h"


/* ---- Private Constants and Types --------------------------------------- */

#define EVENT_KEYVALUE_RETRY_MAX 2

/*
 * According to the BBF TR-142 specification, for an integrated PON CPE
 * device, each VEIP instance in the OMCI domain is cross-referenced to
 * a virtual WAN interface in the CWMP data model. The following
 * definition is the full path for the virtual WAN interface.
 * For historical reasons, the "Device.Optical.Interface" was used.
 * However, the virtual WAN interface is irrelevant to the backhaul
 * interface type, and should be treated just as an Ethernet interface.
 */
#define VEIP_VIRTUALWAN_FULLPATH "Device.Optical.Interface.1"


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getQueueSchemeOnce
*  PURPOSE:   Try to get the QoS scheme.
*  PARAMETERS:
*      msgHdrP - pointer to messsage header.
*      owner - pointer to queue owner.
*      scheme - pointer to queue mapping scheme.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getQueueSchemeOnce(CmsMsgHeader *msgHdrP, UINT32 *owner,
  UINT32 *scheme)
{
    CmsMsgHeader *rspBufP = NULL;
    PubSubKeyValueMsgBody *msgBodyP = NULL;
    char *values = NULL;
    int paramNum = 0;
    UINT32 param1 = 0;
    UINT32 param2 = 0;
    CmsRet rc = CMSRET_SUCCESS;
    CmsRet ret = CMSRET_SUCCESS;

    rspBufP = NULL;
    rc = cmsMsg_sendAndGetReplyBufWithTimeout(getCmsMsgHandle(), msgHdrP,
      (CmsMsgHeader**)&rspBufP, 5 * MSECS_IN_SEC);
    if ((rc == CMSRET_SUCCESS) && (rspBufP != NULL))
    {
        msgBodyP = (PubSubKeyValueMsgBody *)(rspBufP + 1);
        omciLog_debug("dataLength=%d, msgBody(key=%s, valueLen=%d)",
          rspBufP->dataLength, msgBodyP->key, msgBodyP->valueLen);
        if (rspBufP->dataLength == 0)
        {
            omciLog_error("dataLength=0, wordData=%u", rspBufP->wordData);
            ret = (rspBufP->wordData == BCMRET_METHOD_NOT_SUPPORTED) ?
              CMSRET_METHOD_NOT_SUPPORTED : CMSRET_INTERNAL_ERROR;
        }
        else if ((rspBufP->dataLength > 0) && (msgBodyP->valueLen > 0))
        {
            values = (char*)(msgBodyP + 1);
            paramNum = sscanf(values, "%u,%u", &param1, &param2);
            omciLog_debug("values=%s, paramNum=%u, param1=%u, param2=%u",
              values, paramNum, param1, param2);
            if (paramNum == 2)
            {
                ret = CMSRET_SUCCESS;
                *owner = param1;
                *scheme = param2;
            }
            else
            {
                ret = CMSRET_INTERNAL_ERROR;
                omciLog_notice("Unexpected content, value=%s",
                  (char*)(msgBodyP + 1));
            }
        }

        cmsMem_free(rspBufP);
    }
    else
    {
        ret = CMSRET_INTERNAL_ERROR;
        omciLog_error("Reply failed, ret=%d, rspBufP=%p", ret, rspBufP);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  bdk_getQueueScheme
*  PURPOSE:   Get both TM queue owner and mapping scheme.
*  PARAMETERS:
*      owner - pointer to queue owner.
*      scheme - pointer to queue mapping scheme.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet bdk_getQueueScheme(UINT32 *owner, UINT32 *scheme)
{
    UINT8 reqBuf[sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody)] = {0};
    CmsMsgHeader *msgHdrP = (CmsMsgHeader*)reqBuf;
    PubSubKeyValueMsgBody *msgBodyP = (PubSubKeyValueMsgBody*) (msgHdrP + 1);
    UINT32 retryCount = 0;
    CmsRet rc = CMSRET_SUCCESS;
    CmsRet ret = CMSRET_SUCCESS;

    msgHdrP->type = CMS_MSG_SUBSCRIBE_EVENT;
    msgHdrP->src = getCmsEid();
    msgHdrP->dst = EID_GPON_MD;
    msgHdrP->flags_request = 1;
    msgHdrP->wordData = PUBSUB_EVENT_KEY_VALUE;
    msgHdrP->dataLength = sizeof(PubSubKeyValueMsgBody);

    snprintf(msgBodyP->key, sizeof(msgBodyP->key), "%s", "X_BROADCOM_COM_TM");

    while (retryCount < EVENT_KEYVALUE_RETRY_MAX)
    {
        ret = getQueueSchemeOnce(msgHdrP, owner, scheme);
        if ((ret == CMSRET_SUCCESS) || (ret == CMSRET_METHOD_NOT_SUPPORTED))
        {
            break;
        }

        /* Sleep and retry. */
        sleep(5);
        retryCount++;
        if (retryCount >= EVENT_KEYVALUE_RETRY_MAX)
        {
            omciLog_error("Failed after %u retry, ret=%d", retryCount, ret);
        }
    }

    /*
     * The omcid process requests and handles the "X_BROADCOM_COM_TM" key
     * value only during the initialization phase, afterwards, the key value
     * is not useful, and omcid does not monitor or handle this key value
     * event. Sending events to the message queue associated with getCmsEid()
     * may impact the normal request/response message handling on the same
     * queue. For this reason, un-subscribe the event at the end.
     *
     * Note: "Unsubscribe" is an event.
     */
    msgHdrP->type = CMS_MSG_UNSUBSCRIBE_EVENT;
    msgHdrP->flags_request = 0;
    msgHdrP->flags_event = 1;
    rc = cmsMsg_send(getCmsMsgHandle(), msgHdrP);
    if (rc != CMSRET_SUCCESS)
    {
        omciLog_error("send unsubscribe on key=%s failed, rc=%d",
          msgBodyP->key, rc);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  bdk_sendOmciServiceInfoMsg
*  PURPOSE:   Notify external Gateway module about the GPON WAN service update.
*  PARAMETERS:
*      svcP - pointer to OmciServiceMsgBody.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void bdk_sendOmciServiceInfoMsg(OmciServiceMsgBody *svcP)
{
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubInterfaceMsgBody)] = {0};
    CmsMsgHeader *msgHdrP = (CmsMsgHeader*)msgBuf;
    PubSubInterfaceMsgBody *msgBodyP =
      (PubSubInterfaceMsgBody*)&(msgBuf[sizeof(CmsMsgHeader)]);
    CmsRet ret = CMSRET_SUCCESS;

    /* Fill in common parts of the message. */
    msgHdrP->type = CMS_MSG_PUBLISH_EVENT;
    msgHdrP->src = getCmsEid();
    msgHdrP->dst = EID_GPON_HAL_THREAD;
    msgHdrP->flags_request = 0;
    msgHdrP->flags_response = 0;
    msgHdrP->flags_event = 1;
    msgHdrP->wordData = PUBSUB_EVENT_INTERFACE;
    msgHdrP->dataLength = sizeof(PubSubInterfaceMsgBody);

    msgBodyP->isLayer2 = TRUE;
    msgBodyP->isUpstream = TRUE;
    msgBodyP->isLinkUp = svcP->serviceParams.serviceStatus;
    snprintf(msgBodyP->intfName, sizeof(msgBodyP->intfName), "%s",
      svcP->l2Ifname);
    snprintf(msgBodyP->pubCompName, sizeof(msgBodyP->pubCompName),
      "%s", BDK_COMP_GPON);
    snprintf(msgBodyP->fullpath, sizeof(msgBodyP->fullpath), "%s",
      VEIP_VIRTUALWAN_FULLPATH);

    omciLog_debug("===> CMS_MSG_PUBLISH_EVENT, intfName=%s, isLinkUp=%d\n",
      msgBodyP->intfName, msgBodyP->isLinkUp);

    if ((ret = cmsMsg_send(getCmsMsgHandle(), msgHdrP)) != CMSRET_SUCCESS)
    {
        if (bcmUtl_isShutdownInProgress())
        {
            /* The system is shutting down, quietly exit. */
            omciLog_notice("shutdown_in_progress, exit");
        }
        else
        {
            omciLog_error("Failed to send L2 interface event msg, ret=%d", ret);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  bdk_notifyL3InterfaceStatus
*  PURPOSE:   Send a notification message about an OMCI-managed interface
*             (such as IP host).
*  PARAMETERS:
*      ifNameP - interface associated with the message.
*      isLinkUp - interface up/down status.
*      isIpv4 - TRUE: ipv4, FALSE: ipv6.
*      cfgP - pointer to additional configuration data.
*  RETURNS:
*      None.
*  NOTES:
*      The OMCI IPv4 and IPv6 MEs are implemented as separate interfaces,
*      i.e., an interface is either IPv4 or IPv6, not both.
*****************************************************************************/
void bdk_notifyL3InterfaceStatus(char *ifNameP, UBOOL8 isLinkUp, UBOOL8 isIpv4,
  void *cfgP)
{
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubInterfaceMsgBody)] = {0};
    CmsMsgHeader *msgHdrP = (CmsMsgHeader*)msgBuf;
    PubSubInterfaceMsgBody *msgBodyP =
      (PubSubInterfaceMsgBody*)&(msgBuf[sizeof(CmsMsgHeader)]);
    CmsRet ret = CMSRET_SUCCESS;

    /* Fill in common parts of the message. */
    msgHdrP->type = CMS_MSG_PUBLISH_EVENT;
    msgHdrP->src = getCmsEid();
    msgHdrP->dst = EID_GPON_HAL_THREAD;
    msgHdrP->flags_request = 0;
    msgHdrP->flags_response = 0;
    msgHdrP->flags_event = 1;
    msgHdrP->wordData = PUBSUB_EVENT_INTERFACE;
    msgHdrP->dataLength = sizeof(PubSubInterfaceMsgBody);

    msgBodyP->isUpstream = TRUE;
    msgBodyP->isLayer3 = TRUE;

    if (isIpv4 == TRUE)
    {
        omciIpv4HostCfg *ipv4CfgP = (omciIpv4HostCfg*)cfgP;
        char dns[SYSUTL_IPV4_ADDR_LEN] = {0};

        msgBodyP->isIpv4Up = isLinkUp;
        ipv4NtoA(ipv4CfgP->cfgData.ipAddress, msgBodyP->ipv4Addr,
          sizeof(msgBodyP->ipv4Addr));
        ipv4NtoA(ipv4CfgP->cfgData.mask, msgBodyP->ipv4Netmask,
          sizeof(msgBodyP->ipv4Netmask));
        ipv4NtoA(ipv4CfgP->cfgData.gateway, msgBodyP->ipv4Gateway,
          sizeof(msgBodyP->ipv4Gateway));

        if (ipv4CfgP->cfgData.primaryDns != 0)
        {
            ipv4NtoA(ipv4CfgP->cfgData.primaryDns, dns, sizeof(dns));
            snprintf(msgBodyP->dnsServers, sizeof(msgBodyP->dnsServers),
              "%s", dns);
        }

        if (ipv4CfgP->cfgData.secondaryDns != 0)
        {
            size_t len = strlen(msgBodyP->dnsServers);

            ipv4NtoA(ipv4CfgP->cfgData.secondaryDns, dns, sizeof(dns));
            snprintf(msgBodyP->dnsServers + len,
              sizeof(msgBodyP->dnsServers) - len,
              "%s%s", (len > 0) ? "," : "", dns);
        }

        omciLog_debug("CMS_MSG_PUBLISH_EVENT, intfName=%s, isIpv4Up=%d\n"
          "ipv4Addr=%s, ipv4Netmask=%s, ipv4Gateway=%s, dnsServers=%s",
          msgBodyP->intfName, msgBodyP->isIpv4Up,
          msgBodyP->ipv4Addr, msgBodyP->ipv4Netmask,
          msgBodyP->ipv4Gateway, msgBodyP->dnsServers);
    }
    else
    {
        omciIpv6HostCfg *ipv6CfgP = (omciIpv6HostCfg*)cfgP;
        char ipAddr[SYSUTL_IPV6_ADDR_LEN] = {0};

        msgBodyP->isIpv6Up = isLinkUp;
        ipv6NtoA(&ipv6CfgP->cfgData.ipAddr, ipAddr, sizeof(ipAddr));
        snprintf(msgBodyP->ipv6GlobalAddr, sizeof(msgBodyP->ipv6GlobalAddr),
          "%s", ipAddr);

        ipv6NtoA(&ipv6CfgP->cfgData.defaultRouter, ipAddr, sizeof(ipAddr));
        snprintf(msgBodyP->ipv6NextHop, sizeof(msgBodyP->ipv6NextHop),
          "%s", ipAddr);

        omciLog_debug("CMS_MSG_PUBLISH_EVENT, intfName=%s, isIpv6Up=%d\n"
          "ipv6GlobalAddr=%s, ipv6NextHop=%s",
          msgBodyP->intfName, msgBodyP->isIpv6Up,
          msgBodyP->ipv6GlobalAddr, msgBodyP->ipv6NextHop);
    }

    snprintf(msgBodyP->intfName, sizeof(msgBodyP->intfName), "%s", ifNameP);

    snprintf(msgBodyP->pubCompName, sizeof(msgBodyP->pubCompName),
      "%s", BDK_COMP_GPON);

    if ((ret = cmsMsg_send(getCmsMsgHandle(), msgHdrP)) != CMSRET_SUCCESS)
    {
        if (bcmUtl_isShutdownInProgress())
        {
            /* The system is shutting down, quietly exit. */
            omciLog_notice("shutdown_in_progress, exit");
        }
        else
        {
            omciLog_error("Failed to send L2 interface event msg, ret=%d", ret);
        }
    }
}

#endif /* BRCM_BDK_BUILD */
