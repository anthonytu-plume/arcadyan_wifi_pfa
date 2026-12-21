/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCID CMS-specific functions.
*
*****************************************************************************/

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcisdk_api.h"
#include "owrut_api.h"
#include "omciutl_cmn.h"
#include "omcicust_defs.h"
#include "omci_pm_api.h"
#include "omcid_priv.h"

#include "bcm_fsutils.h"
#include "cms_lck.h"
#include "cms_mdm.h"
#include "cms_boardcmds.h"


/* ---- Private Constants and Types --------------------------------------- */

#define IFADDRCONF_ADD     0
#define IFADDRCONF_REMOVE  1


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static CmsRet omci_stats_msg_send(CmsMsgHeader *reqMsg);
#if defined(OMCI_RAW_MSG_SUPPORT)
static CmsRet omci_request_handler(const CmsMsgHeader *msgReq);
#endif /* OMCI_RAW_MSG_SUPPORT */
static void mapDhcpStateChangeData(DhcpcStateChangedMsgBody *dhcpInfoP,
  omciIpv4DhcpInfo *omciDataP);
#ifdef SUPPORT_IPV6
static void mapDhcp6StateChangeData(Dhcp6cStateChangedMsgBody *dhcpInfoP,
  omciIpv6DhcpRAInfo *omciDataP);
static void mapRa6StateChangeData(RAStatus6MsgBody *raInfoP,
  omciIpv6DhcpRAInfo *omciDataP);
#endif


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omcid_initCmsBdk
*  PURPOSE:   Initialize CMS/BDK related context.
*  PARAMETERS:
*      entityId - OMCI entity id.
*      cmsShmId - OMCI share memory id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omcid_initCmsBdk(OmciCmsBdKContext *cxtP)
{
    SINT32 sessionPid = 0;
    const char *busName = GPON_MSG_BUS;
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *buf = NULL;
    omciRutCxt rutCxt = {0};

    /*
    * Detach myself from the terminal so I don't get any control-c/sigint.
    * On the desktop, it is smd's job to catch control-c and exit.
    * When omcid detects that smd has exited, omcid will also exit.
    */
    if ((sessionPid = setsid()) == -1)
    {
        omciLog_error("Could not detach from terminal");
    }
    else
    {
        omciLog_debug("Detached from terminal");
    }

    if (cxtP->isDistributedMdm)
    {
        ret = cmsMsg_initOnBus(cxtP->entityId, 0, busName, &msgHandle);
    }
    else
    {
        ret = cmsMsg_init(cxtP->entityId, &msgHandle);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("msg initialization failed, ret=%d", ret);
        return ret;
    }

    ret = cmsMsg_receiveWithTimeout(msgHandle, &buf, 100);
    if (ret == CMSRET_SUCCESS)
    {
        cmsMem_free(buf);
    }
    else if (ret != CMSRET_TIMED_OUT)
    {
        omciLog_error("cmsMsg_receiveWithTimeout() returned unexpected error "
          "ret=%d at init drain; continuing", ret);
    }

    ret = CMSRET_SUCCESS;

    rutCxt.cms.msgHandle = msgHandle;
    rutCxt.cms.eid = cxtP->entityId;
    rutCxt.cms.shmId = cxtP->shmId;
    rutCxt.cms.isDistributedMdm = cxtP->isDistributedMdm;
    rutCxt.useConfiguredLogLevel = cxtP->useConfiguredLogLevel;
    ret = _owsal_init(&rutCxt);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("_owsal_init() failed, ret=%d", ret);
        cmsMsg_cleanup(&msgHandle);
        return ret;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omcid_cleanupCmsBdk
*  PURPOSE:   Clean up CMS/BDK related context.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void omcid_cleanupCmsBdk(void)
{
    cmsMdm_cleanup();
    if (msgHandle != NULL)
    {
        cmsMsg_cleanup(&msgHandle);
    }
}

/*****************************************************************************
*  FUNCTION:  omci_stats_msg_send
*  PURPOSE:   Request OMCI statistics.
*  PARAMETERS:
*      reqMsg - pointer to the CMS message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omci_stats_msg_send(CmsMsgHeader *reqMsg)
{
    CmsRet ret = CMSRET_SUCCESS;
    void *msgBuf = NULL;
    CmsMsgHeader *msg = NULL;
    OmciPacketStats *msgStats = NULL;

    msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) +
      sizeof(OmciPacketStats), ALLOC_ZEROIZE);
    if (msgBuf == NULL)
    {
        omciLog_error("Memory allocation failed");

        return CMSRET_INTERNAL_ERROR;
    }

    msg = (CmsMsgHeader*)msgBuf;

    /* initialize some common fields */
    msg->type = CMS_MSG_GET_GPON_OMCI_STATS;
    msg->src = EID_OMCID;
    msg->dst = reqMsg->src;
    msg->flags_response = 1;
    msg->sequenceNumber = reqMsg->sequenceNumber;
    msg->dataLength = sizeof(OmciPacketStats);

    msgStats = (OmciPacketStats*)(msg + 1);

    memcpy(msgStats, getOmcidStats(), sizeof(OmciPacketStats));

    ret = cmsMsg_send(msgHandle, msg);

    CMSMEM_FREE_BUF_AND_NULL_PTR(msg);

    return ret;
}

#if defined(OMCI_RAW_MSG_SUPPORT)
/*****************************************************************************
*  FUNCTION:  omci_request_handler
*  PURPOSE:   Handle received CMS message - OMCI command request.
*  PARAMETERS:
*      msgReq - pointer to the CMS message.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omci_request_handler(const CmsMsgHeader *msgReq)
{
    CmsRet ret = CMSRET_SUCCESS;
    omciPacket *packetReq = (omciPacket*)(msgReq + 1);
    UINT32 crc32;
    char buf[sizeof(CmsMsgHeader) + sizeof(omciPacket)] = {0};
    CmsMsgHeader *msgRsp = (CmsMsgHeader*)buf;
    omciPacket *packetRsp = (omciPacket*)(msgRsp + 1);
    UINT8 msgType;
    UINT8 request;

    if (msgReq->dataLength < sizeof(omciPacket))
    {
        omciLog_error("CMS_MSG_OMCI_COMMAND_REQUEST dataLength %u < %u",
          msgReq->dataLength, (UINT32)sizeof(omciPacket));
        return CMSRET_INVALID_ARGUMENTS;
    }

    if ((msgReq->src != EID_HTTPD) &&
      (msgReq->src != EID_CONSOLED) &&
      (msgReq->src != EID_MHD_GPON) &&
      (msgReq->src != EID_OMCID))
    {
        omciLog_error("CMS_MSG_OMCI_COMMAND_REQUEST denied src eid=%d",
          (int)msgReq->src);
        return CMSRET_REQUEST_DENIED;
    }

    /*
     * msgLen comes straight from the wire/peer; never trust it
     * beyond the buffer we actually allocated for this message.
     */
    if (OMCI_PACKET_SIZE(packetReq) > sizeof(omciPacket))
    {
        omciLog_error("CMS_MSG_OMCI_COMMAND_REQUEST oversized packet size %u",
          (UINT32)OMCI_PACKET_SIZE(packetReq));
        return CMSRET_INVALID_ARGUMENTS;
    }

    msgType = OMCI_PACKET_MT(packetReq);
    request = OMCI_PACKET_AR(packetReq);

    if (msgType != OMCI_MSG_TYPE_DOWNLOADSECTION)
    {
        omciLog_notice(" Request Message:\n");
    }

    (void)omci_msg_handler(packetReq, OMCI_PACKET_SIZE(packetReq));

    if (request == 0)
    {
        return ret;
    }

    /* Skip the response if OMCID send debug OMCI messages to itself. */
    if (msgReq->src == EID_OMCID)
    {
        return ret;
    }

    msgRsp->type = CMS_MSG_OMCI_COMMAND_RESPONSE;
    msgRsp->src = EID_OMCID;
    msgRsp->dst = msgReq->src;
    msgRsp->flags_event = 0;
    msgRsp->dataLength = sizeof(omciPacket);
    msgRsp->flags_response = 1;
    msgRsp->flags_request = 0;
    msgRsp->sequenceNumber = msgReq->sequenceNumber;

    memcpy(packetRsp, packetReq, sizeof(omciPacket));
    packetRsp->msgType = OMCI_MSG_TYPE_AK(OMCI_PACKET_MT(packetReq));

    if (OMCI_CHECK_DEV_ID_A(packetRsp))
    {
        packetRsp->A.trailer[3] = OMCI_PACKET_CPCS_SDU_LEN;
    }

    crc32 = omciUtl_getCrc32(-1, (char *) packetRsp,
      OMCI_PACKET_SIZE(packetRsp) - OMCI_PACKET_MIC_SIZE);
    OMCI_HTONL(OMCI_PACKET_CRC(packetRsp), crc32);
    packetRsp->src_eid = EID_OMCID;

    if ((ret = cmsMsg_send(msgHandle, msgRsp)) != CMSRET_SUCCESS)
    {
        omciLog_error("could not send out CMS_MSG_OMCI_COMMAND_RESPONSE, "
          "ret=%d", ret);
    }
    else
    {
        if (msgType != OMCI_MSG_TYPE_DOWNLOADSECTION)
        {
            omciLog_notice("sent out CMS_MSG_OMCI_COMMAND_RESPONSE "
              "with message type = %d",
              OMCI_PACKET_MT(packetRsp));
        }
    }

    return ret;
}
#endif /* OMCI_RAW_MSG_SUPPORT */

/*****************************************************************************
*  FUNCTION:  mapDhcpStateChangeData
*  PURPOSE:   Map DHCP state change data to OMCI IPv4 host info.
*  PARAMETERS:
*      DhcpcStateChangedMsgBody - pointer to DHCP state change msg.
*      omciDataP - pointer to OMCI IPv4 host info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapDhcpStateChangeData(DhcpcStateChangedMsgBody *dhcpInfoP,
  omciIpv4DhcpInfo *omciDataP)
{
    struct in_addr inAddr;
    char nsBuf[sizeof(dhcpInfoP->nameserver)] = {0};
    char *comma = NULL;

    memset(omciDataP, 0x0, sizeof(omciIpv4DhcpInfo));

    if (inet_aton(dhcpInfoP->ip, &inAddr) != 0)
    {
        omciDataP->dhcpData.currentAddress = OMCI_NTOHL(&inAddr.s_addr);
    }

    if (inet_aton(dhcpInfoP->mask, &inAddr) != 0)
    {
        omciDataP->dhcpData.currentMask = OMCI_NTOHL(&inAddr.s_addr);
    }

    if (inet_aton(dhcpInfoP->gateway, &inAddr) != 0)
    {
        omciDataP->dhcpData.currentGateway = OMCI_NTOHL(&inAddr.s_addr);
    }

    snprintf(nsBuf, sizeof(nsBuf), "%s", dhcpInfoP->nameserver);
    if ((comma = strstr(nsBuf, ",")))
    {
        *comma = '\0';
        if (inet_aton(nsBuf, &inAddr) != 0)
        {
            omciDataP->dhcpData.currentPrimaryDns = OMCI_NTOHL(&inAddr.s_addr);
            if (inet_aton(comma + 1, &inAddr) != 0)
            {
                omciDataP->dhcpData.currentSecondaryDns =
                  OMCI_NTOHL(&inAddr.s_addr);
            }
        }
    }
    else if (inet_aton(nsBuf, &inAddr) != 0)
    {
        omciDataP->dhcpData.currentPrimaryDns = OMCI_NTOHL(&inAddr.s_addr);
    }

    cmsUtl_strncpy((char*)omciDataP->dhcpData.domainName, dhcpInfoP->domain,
      OMCI_IPHOST_DOMAINNAME_LEN);
    cmsUtl_strncpy((char*)omciDataP->dhcpData.hostName, dhcpInfoP->hostName,
      OMCI_IPHOST_HOSTNAME_LEN);
}

#ifdef SUPPORT_IPV6

/*****************************************************************************
*  FUNCTION:  mapDhcp6StateChangeData
*  PURPOSE:   Map DHCPv6 state change data to OMCI IPv6 host info.
*  PARAMETERS:
*      dhcp6cInfoP - pointer to DHCPv6 state change msg.
*      omciDataP - pointer to OMCI IPv6 host info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapDhcp6StateChangeData(Dhcp6cStateChangedMsgBody *dhcp6cInfoP,
  omciIpv6DhcpRAInfo *omciDataP)
{
    int rc;

    memset(omciDataP, 0x0, sizeof(omciIpv6DhcpRAInfo));

    /* IP address. */
    if (dhcp6cInfoP->addrAssigned)
    {
        struct in6_addr in6 = {0};
        char addrBuf[sizeof(dhcp6cInfoP->address)] = {0};
        char *separator = NULL;

        omciDataP->ipAddrAction = (dhcp6cInfoP->addrCmd == IFADDRCONF_ADD) ?
          OMCI_ENTRY_ACTION_ADD: OMCI_ENTRY_ACTION_REMOVE;

        snprintf(addrBuf, sizeof(addrBuf), "%s", dhcp6cInfoP->address);
        separator = strstr(addrBuf, "/");
        if (separator)
        {
            *separator = '\0';
        }

        if ((rc = inet_pton(AF_INET6, addrBuf, &in6)) == 1)
        {
            memcpy(&(omciDataP->dhcpRAData.curAddr.ipAddr),
              (void*)&in6, OMCI_IPV6_ADDR_LEN);
        }
        /* Does DHCP6c provide preferred lifetime and valid lifetime? */
        omciDataP->dhcpRAData.curAddr.addrPltime = 0xFFFFFFFF;
        omciDataP->dhcpRAData.curAddr.addrVltime = 0xFFFFFFFF;
    }

    /* DNS addresses. */
    if (dhcp6cInfoP->dnsAssigned)
    {
        char dnsPri[OMCI_IPADDR_STR_LEN] = {0};
        char dnsSec[OMCI_IPADDR_STR_LEN] = {0};

        omciLog_debug("assigned nameserver=%s", dhcp6cInfoP->nameserver);

        if (cmsUtl_parseDNS(dhcp6cInfoP->nameserver, dnsPri, dnsSec, FALSE)
          == CMSRET_SUCCESS)
        {
            struct in6_addr in6 = {0};

            cmsLog_debug("dns servers, dns1=%s, dns2=%s", dnsPri, dnsSec);
            omciDataP->dnsAction = OMCI_ENTRY_ACTION_ADD;

            if (dnsPri[0] != '\0')
            {
                memset(&in6, 0x0, sizeof(in6));
                if ((rc = inet_pton(AF_INET6, dnsPri, &in6)) == 1)
                {
                    memcpy(&(omciDataP->dhcpRAData.curPrimaryDns),
                      (void*)&in6, OMCI_IPV6_ADDR_LEN);
                }
            }

            if (dnsSec[0] != '\0')
            {
                memset(&in6, 0x0, sizeof(in6));
                if ((rc = inet_pton(AF_INET6, dnsSec, &in6)) == 1)
                {
                    memcpy(&(omciDataP->dhcpRAData.curSecondaryDns),
                      (void*)&in6, OMCI_IPV6_ADDR_LEN);
                }
            }
        }
        else
        {
            omciLog_error("Failed to convert nameserver %s",
              dhcp6cInfoP->nameserver);
        }
    }

#if 0
    /*
     * The following code is for the case that TR69c runs on the IP host
     * interface, and uses DHCPC to get the ACS URL. Revisit when there
     * is such need. Reference: OMCI_TR69_DUAL_STACK.
     */
      if (strlen(dhcp6cInfoP->acsURL) > 0 ||
          strlen(dhcp6cInfoP->acsProvisioningCode) > 0 ||
          dhcp6cInfoP->cwmpRetryMinimumWaitInterval != 0 ||
          dhcp6cInfoP->cwmpRetryIntervalMultiplier != 0)
      {
         setAcsParams(dhcp6cInfoP->acsURL, dhcp6cInfoP->acsProvisioningCode,
                      dhcp6cInfoP->cwmpRetryMinimumWaitInterval,
                      dhcp6cInfoP->cwmpRetryIntervalMultiplier);
      }

      /*
       * The following code is to let the DHCPC running on the IP host
       * interface to config the NTP server. Revisit when there is such need.
       */
#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
      if (strlen(dhcp6cInfoP->ntpserver) > 0)
      {
         setNtpServers(dhcp6cInfoP->ntpserver);
      }
#endif /* DMP_TIME_1 or DMP_DEVICE2_TIME_1 */

#endif
}

/*****************************************************************************
*  FUNCTION:  mapRa6StateChangeData
*  PURPOSE:   Map RA state change data to OMCI IPv6 host info.
*  PARAMETERS:
*      raInfoP - pointer to RA state change msg.
*      omciDataP - pointer to OMCI IPv6 host info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mapRa6StateChangeData(RAStatus6MsgBody *raInfoP,
  omciIpv6DhcpRAInfo *omciDataP)
{
    struct in6_addr in6 = {0};
    int rc;

    memset(omciDataP, 0x0, sizeof(omciIpv6DhcpRAInfo));

    omciDataP->MFlag = raInfoP->router_M_flags;
    omciDataP->OFlag = raInfoP->router_O_flags;

    if (strlen(raInfoP->router) != 0)
    {
        omciDataP->defaultRouterAction = OMCI_ENTRY_ACTION_ADD;

        memset(&in6, 0x0, sizeof(in6));
        if ((rc = inet_pton(AF_INET6, raInfoP->router, &in6)) == 1)
        {
            memcpy(&(omciDataP->dhcpRAData.curDefaultRouter),
              (void*)&in6, OMCI_IPV6_ADDR_LEN);
        }
    }

    if (raInfoP->pio_plt != 0)
    {
        omciDataP->prefixAction = OMCI_ENTRY_ACTION_ADD;

        memset(&in6, 0x0, sizeof(in6));
        if ((rc = inet_pton(AF_INET6, raInfoP->pio_prefix, &in6)) == 1)
        {
            memcpy(&(omciDataP->dhcpRAData.curPrefix.prefix),
              (void*)&in6, OMCI_IPV6_ADDR_LEN);
        }
        omciDataP->dhcpRAData.curPrefix.prefixLen = raInfoP->pio_prefixLen;
        omciDataP->dhcpRAData.curPrefix.prefixFlag = raInfoP->pio_A_flag;
        omciDataP->dhcpRAData.curPrefix.prefixPltime = 0xFFFFFFFF;
        omciDataP->dhcpRAData.curPrefix.prefixVltime = 0xFFFFFFFF;
    }

    if (raInfoP->pio_A_flag != 0)
    {
        UINT8 macAddr[OMCI_MACADDR_LEN] = {0};
        char addr[OMCI_IPADDR_STR_LEN] = {0};

        if ((devCtl_getBaseMacAddress(macAddr) == CMSRET_SUCCESS) &&
          (cmsUtl_prefixMacToAddress(raInfoP->pio_prefix, macAddr, addr)
          == CMSRET_SUCCESS))
        {
            omciDataP->ipAddrAction = OMCI_ENTRY_ACTION_ADD;

            memset(&in6, 0x0, sizeof(in6));
            if ((rc = inet_pton(AF_INET6, addr, &in6)) == 1)
            {
                memcpy(&(omciDataP->dhcpRAData.curAddr.ipAddr),
                  (void*)&in6, OMCI_IPV6_ADDR_LEN);
            }
            omciDataP->dhcpRAData.curAddr.addrPltime = 0xFFFFFFFF;
            omciDataP->dhcpRAData.curAddr.addrVltime = 0xFFFFFFFF;
        }
    }
}
#endif /* SUPPORT_IPV6 */

/*****************************************************************************
*  FUNCTION:  omcid_cmsmsgHandler
*  PURPOSE:   Receive and process CMS messages.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 - successful operation.
*      -1 - failed to receive or process the CMS message, non-fatal.
*      -3 - Fatal error or omcid exit.
*  NOTES:
*      None.
*****************************************************************************/
int omcid_cmsmsgHandler(void)
{
    int rv = 0;
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *msg = NULL;

    if ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, 500))
      != CMSRET_SUCCESS)
    {
        if (ret == CMSRET_DISCONNECTED)
        {
            if ((bcmUtl_isShutdownInProgress() == 0) &&
              (omcid_isExitInProgress() == FALSE))
            {
                /* Unexpected disconnection. */
                omciLog_error("Failed to receive message (ret=%d)", ret);
            }
            rv = -3;
        }
        else
        {
            rv = -1;
            /* Try to keep running after a pause. */
            omciLog_error("Failed to receive message (ret=%d)", ret);
            usleep(100);
        }

        return rv;
    }

    /* Every message is expected to be a request. */
    if (msg->flags_response)
    {
        omciLog_error("Response for msg type 0x%x not expected", msg->type);
        CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
        return 0;
    }

    switch (msg->type)
    {
        case CMS_MSG_GET_GPON_OMCI_STATS:
        {
            if ((ret = omci_stats_msg_send(msg)) != CMSRET_SUCCESS)
            {
                omciLog_error("Failed to transmit message (ret=%d)", ret);
                rv = -1;
            }
            else
            {
                rv = 0;
            }
            break;
        }
#if defined(OMCI_RAW_MSG_SUPPORT)
        case CMS_MSG_OMCI_COMMAND_REQUEST:
        {
            if ((ret = omci_request_handler(msg)) != CMSRET_SUCCESS)
            {
                omciLog_error("Failed to transmit message (ret=%d)", ret);
                rv = -1;
            }
            else
            {
                rv = 0;
            }
            break;
        }
#endif /* OMCI_RAW_MSG_SUPPORT */
        case CMS_MSG_SET_LOG_LEVEL:
        {
            omciLog_debug("got set log level to %d", msg->wordData);
            omciLog_setLevel(msg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
              != CMSRET_SUCCESS)
            {
                omciLog_error("send response for msg 0x%x failed, ret=%d",
                  msg->type, ret);
            }
            rv = 0;
            break;
        }
        case CMS_MSG_SET_LOG_DESTINATION:
        {
            omciLog_debug("got set log destination to %d", msg->wordData);
            omciLog_setDest(msg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
              != CMSRET_SUCCESS)
            {
                omciLog_error("send response for msg 0x%x failed, ret=%d",
                  msg->type, ret);
            }
            rv = 0;
            break;
        }
        case CMS_MSG_TERMINATE:
        {
            omciPrintf("Got CMS_MSG_TERMINATE from 0x%" PRIx64 "\n", msg->src);
            omcidHelper_preExit();
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS))
              != CMSRET_SUCCESS)
            {
                omciLog_error("send response for msg 0x%x failed, ret=%d",
                  msg->type, ret);
            }
            rv = -3;
            break;
        }
        case CMS_MSG_DHCPC_STATE_CHANGED:
        {
            DhcpcStateChangedMsgBody *dhcpInfoP = NULL;
            omciIpv4DhcpInfo omciData = {0};
            UBOOL8 toUpdate;

            dhcpInfoP = (DhcpcStateChangedMsgBody*)(msg + 1);
            if (msg->dataLength < sizeof(DhcpcStateChangedMsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }

            /* Make sure input strings are null terminated. */
            dhcpInfoP->ip[sizeof(dhcpInfoP->ip) - 1] = '\0';
            dhcpInfoP->mask[sizeof(dhcpInfoP->mask) - 1] = '\0';
            dhcpInfoP->gateway[sizeof(dhcpInfoP->gateway) - 1] = '\0';
            dhcpInfoP->nameserver[sizeof(dhcpInfoP->nameserver) - 1] = '\0';
            dhcpInfoP->domain[sizeof(dhcpInfoP->domain) - 1] = '\0';
            dhcpInfoP->hostName[sizeof(dhcpInfoP->hostName) - 1] = '\0';

            toUpdate = (dhcpInfoP->addressAssigned == TRUE) ||
              ((dhcpInfoP->addressAssigned == FALSE) &&
              (dhcpInfoP->isExpired == TRUE));

            omciLog_debug("CMS_MSG_DHCPC_STATE_CHANGED, PID %lu, "
              "addressAssigned=%d",
              PID_IN_EID(msg->src), dhcpInfoP->addressAssigned);

            if (toUpdate == TRUE)
            {
                mapDhcpStateChangeData(dhcpInfoP, &omciData);
                omciData.assigned = dhcpInfoP->addressAssigned;
                omciData.dhcpcPid = PID_IN_EID(msg->src);
                (void)mibHelper_setIpHostDhcpInfo(&omciData);
            }
            break;
        }
    #ifdef SUPPORT_IPV6
        case CMS_MSG_DHCP6C_STATE_CHANGED:
        {
            Dhcp6cStateChangedMsgBody *dhcp6cInfoP = NULL;
            omciIpv6DhcpRAInfo omciData = {0};
            UBOOL8 toUpdate;

            dhcp6cInfoP = (Dhcp6cStateChangedMsgBody*)(msg + 1);
            if (msg->dataLength < sizeof(Dhcp6cStateChangedMsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }

            /* Make sure input strings are null terminated. */
            dhcp6cInfoP->address[sizeof(dhcp6cInfoP->address) - 1] = '\0';
            dhcp6cInfoP->nameserver[sizeof(dhcp6cInfoP->nameserver) - 1] = '\0';
            dhcp6cInfoP->domainName[sizeof(dhcp6cInfoP->domainName) - 1] = '\0';
            dhcp6cInfoP->ntpserver[sizeof(dhcp6cInfoP->ntpserver) - 1] = '\0';
            dhcp6cInfoP->acsURL[sizeof(dhcp6cInfoP->acsURL) - 1] = '\0';
            dhcp6cInfoP->acsProvisioningCode[sizeof(dhcp6cInfoP->acsProvisioningCode) - 1] = '\0';

            /* If address or dns is updated. */
            toUpdate = ((dhcp6cInfoP->addrAssigned == TRUE) ||
              (dhcp6cInfoP->dnsAssigned == TRUE));

            omciLog_debug("CMS_MSG_DHCP6C_STATE_CHANGED:, PID %lu, "
              "addrAssigned=%d, dnsAssigned=%d",
              PID_IN_EID(msg->src), dhcp6cInfoP->addrAssigned,
              dhcp6cInfoP->dnsAssigned);

            if (toUpdate == TRUE)
            {
                mapDhcp6StateChangeData(dhcp6cInfoP, &omciData);
                omciData.dhcpcPid = PID_IN_EID(msg->src);
                omciData.isSrcRA = FALSE;
                (void)mibHelper_setIpHostDhcp6RAInfo(&omciData);
            }
            break;
        }
        case CMS_MSG_RASTATUS6_INFO:
        {
            RAStatus6MsgBody *raInfoP = NULL;
            omciIpv6DhcpRAInfo omciData = {0};
            UBOOL8 toUpdate;

            raInfoP = (RAStatus6MsgBody*)(msg + 1);
            if (msg->dataLength < sizeof(RAStatus6MsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }

            /* Make sure input strings are null terminated. */
            raInfoP->dns_servers[sizeof(raInfoP->dns_servers) - 1] = '\0';
            raInfoP->router[sizeof(raInfoP->router) - 1] = '\0';
            raInfoP->domainName[sizeof(raInfoP->domainName) - 1] = '\0';
            raInfoP->ifName[sizeof(raInfoP->ifName) - 1] = '\0';
            raInfoP->pio_prefix[sizeof(raInfoP->pio_prefix) - 1] = '\0';

            omciLog_debug("PIO with L<%d> A<%d> plt<%u> vlt<%u> prefix<%s/%u>",
              raInfoP->pio_L_flag, raInfoP->pio_A_flag, raInfoP->pio_plt,
              raInfoP->pio_vlt, raInfoP->pio_prefix, raInfoP->pio_prefixLen);

            omciLog_debug("dns with servers<%s>, lifetime<%d>",
              raInfoP->dns_servers, raInfoP->dns_lifetime);

            omciLog_debug("domain with domain<%s>, lifetime<%d>",
              raInfoP->domainName, raInfoP->domainName_lifetime);

            omciLog_debug("gwAddr<%s> rtrLife<%d> M<%d> O<%d> ifName<%s>",
              raInfoP->router, raInfoP->router_lifetime, raInfoP->router_M_flags,
              raInfoP->router_O_flags, raInfoP->ifName);

            toUpdate = (strlen(raInfoP->router) != 0) ||
              (raInfoP->pio_plt != 0) ||
              (raInfoP->pio_A_flag != 0);

            if (toUpdate == TRUE)
            {
                mapRa6StateChangeData(raInfoP, &omciData);
                omciData.isSrcRA = TRUE;
                (void)mibHelper_setIpHostDhcp6RAInfo(&omciData);
            }
            break;
        }
    #endif /* SUPPORT_IPV6 */
        /* Test for ping result. */
        case CMS_MSG_PING_STATE_CHANGED:
        {
            if (msg->dataLength < sizeof(OmciPingDataMsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }
            pmapi_test_iphost_ping_result((OmciPingDataMsgBody*)(msg + 1));
            break;
        }
        /* Test for traceroute result. */
        case CMS_MSG_TRACERT_STATE_CHANGED:
        {
            if (msg->dataLength < sizeof(OmciTracertDataMsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }
            pmapi_test_iphost_trace_route_result((OmciTracertDataMsgBody*)(msg + 1));
            break;
        }
    #ifdef SUPPORT_DEBUG_TOOLS
        case CMS_MSG_MEM_DUMP_STATS:
        {
            if ((ret = cmsLck_acquireLockWithTimeout(6*MSECS_IN_SEC))
              == CMSRET_SUCCESS)
            {
                cmsMem_dumpMemStats();
                cmsLck_releaseLock();
            }
            rv = 0;
            break;
        }
    #endif

    #ifdef CMS_MEM_LEAK_TRACING
        case CMS_MSG_MEM_DUMP_TRACEALL:
        {
            cmsMem_dumpTraceAll();
            rv = 0;
            break;
        }
        case CMS_MSG_MEM_DUMP_TRACE50:
        {
            cmsMem_dumpTrace50();
            rv = 0;
            break;
        }
        case CMS_MSG_MEM_DUMP_TRACECLONES:
        {
            cmsMem_dumpTraceClones();
            rv = 0;
            break;
        }
    #endif
    #ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        case CMS_MSG_OMCI_RG_WAN_SERVICE_STAUTS_CHANGE:
        {
            OmciServiceMsgBody *pService = (OmciServiceMsgBody*)(msg + 1);
            if (msg->dataLength < sizeof(OmciServiceMsgBody))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }
            osapi_handleWanServiceStatusUpdate(pService);
            rv = 0;
            break;
        }
    #endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
        case CMS_MSG_GPON_DMOBJ_CHANGED:
        {
    #ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
            OmciEthFlows *ethFlowsP = (OmciEthFlows*)(msg + 1);
            OwSalUpdateParams salParams = {0};

            if (msg->dataLength < sizeof(OmciEthFlows))
            {
                omciLog_error("Invalid dataLength %u for msg 0x%x",
                  msg->dataLength, msg->type);
                rv = -1;
                break;
            }

            /* Since there is only one VEIP, let OMCID set the uniPort values. */
            ethFlowsP->uniPort.oid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
            ethFlowsP->uniPort.meId = rutGpon_getVeipId();
            if (osapi_getOmciL2EthFlows(ethFlowsP) > 0)
            {
                /* Update the GPON DB if there are matched flows. */
                memcpy(&(salParams.ethFlows), ethFlowsP, sizeof(OmciEthFlows));
                (void)_owsal_updateGen(OWSAL_UPDT_ETHFLOWS, NULL, &salParams);
            }
    #endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */
            break;
        }
        default:
        {
            omciLog_notice("Invalid message type (%x)",
              (unsigned int)msg->type);

            /* Make sure we don't bomb out for this reason. */
            rv = 0;
            break;
        }
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(msg);

    return rv;
}
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */
