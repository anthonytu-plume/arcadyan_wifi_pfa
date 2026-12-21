/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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
* :> 
*/

#include "TkMsgProcess.h"
#include "TkOamCommon.h"
#include "TkOsAlCommon.h"
#include "TkPlatform.h"
#include "EponSdkConfig.h"
#include "TkOamMem.h"
#include "OamIeee.h"
#include "OsAstMsgQ.h"
#include "OnuOs.h"
#include "TkDebug.h"
#include "eponctl_api.h"
#include "OamProcessInit.h"
#ifdef CLOCK_TRANSPORT
#include "ClockTransport.h"
#endif
#include "CtcAlarms.h"
#include "CmsWrapper.h"
#include <linux/rtnetlink.h>
#include <linux/if_link.h>
#include <linux/if_bridge.h>
#include <linux/netlink.h>
#include <sys/socket.h>
#include "UniConfigDb.h"
#ifdef DPOE_OAM_BUILD
#include "OamDpoePowerSave.h"
#endif

extern LinkConfig gTagLinkCfg;
extern U8 gTagCount;

/* External function for MPCP message dumping (controlled by eponctl oammsg setdst) */
extern void DumpMpcpMessage(U8 *frame, U16 size, const struct timeval *tv);

extern OamHandlerCB *oamVenderHandlerHead;

const OnuAssertId nlMsgMapToAsserts[NlMsgNums] =
{
    ////////////////////////////////////////////////////////////////////////////
    /// Os Alarm Assert Id
    ////////////////////////////////////////////////////////////////////////////
    // per-ONT alarms
    OsAstAlmOnt1GDnRegistered,
    OsAstAlmOnt1GDnActivity,
    OsAstAlmOnt10GDnRegistered,
    OsAstAlmOnt10GDnActivity,
    OsAstAlmOnt1GUpRegistered,
    OsAstAlmOnt1GUpActivity,
    OsAstAlmOnt10GUpRegistered,
    OsAstAlmOnt10GUpActivity,
    OsAstAlmOntSingleLinkReg,
    OsAstAlmOntMultiLinkReg,

    OsAstAlmOntFecUp,
    OsAstAlmOntFecDn,
    OsAstAlmOntProtSwitch,
    OsAstAlmOntRogueOnu,
    OsAstAlmOntSleepStateUpdate,

    // EPON port alarms
    OsAstAlmEponLos,
    OsAstAlmEponLostSync,
    OsAstAlmEponStatThreshold,
    OsAstAlmEponActLed,
    OsAstAlmEponStandbyLos,
    OsAstAlmEponLaserShutdownTemp,
    OsAstAlmEponLaserShutdownPerm,
    OsAstAlmEponLaserOn,

    // per-LLID alarms
    OsAstAlmLinkNoGates,
    OsAstAlmLinkUnregistered,
    OsAstAlmLinkOamTimeout,
    OsAstAlmLinkOamDiscComplete,
    OsAstAlmLinkStatThreshold,
    OsAstAlmLinkKeyExchange,
    OsAstAlmLinkLoopback,
    OsAstAlmLinkAllDown,
    OsAstAlmLinkDisabled,
    OsAstAlmLinkRegStart,
    OsAstAlmLinkRegSucc,
    OsAstAlmLinkRegFail,
    OsAstAlmLinkRegTimeOut,
};

static BOOL epon_netlink_handle_brcm(NlMsgData *data)
{
    if (data->almid < NlMsgNums)
    {
        if (data->raise)
        {
            OsAstMsgQSet(nlMsgMapToAsserts[data->almid], data->inst, 0);
        }
        else
        {
            OsAstMsgQClr(nlMsgMapToAsserts[data->almid], data->inst, 0);
        }
    }

    switch (data->almid)
    {
        case NlMsgLinkRegSucc:
            EponSdkNotice("link[%d] reg event: %s", data->inst, data->raise ? "raised" : "cleared");
            if (data->raise)
            {
                OamLinkStart(data->inst);
            }
            else
            {
                WanStatePara para;

                OamLinkInit(data->inst);
                para.index = data->inst;
                para.enable = FALSE;

                if (eponStack_CfgL2PonState(EponSetOpe, &para) != 0)
                {
                    EponSdkError("failed to set L2 Pon state in epon stack");
                }
            }
            break;

        case NlMsgLinkFailSafeReset:
            wrapper_reboot(REBOOT_REASON_EPON_HW_ABNORMAL_DETECTED);
            break;

        default:
            EponSdkDebug("unknown almid: 0x%x", data->almid);
            break;
    }

    return TRUE;
}

#ifdef CTC_OAM_BUILD

static BOOL epon_netlink_handle_ctc(NlMsgData *data)
{
    switch (data->almid)
    {
        CtcAlmCont cont;

        case OamCtcSleepStatusUpdate:
            cont.raised = data->raise;
            cont.almId = (OamCtcAlarmId)(data->almid);
            cont.inst = data->inst;
            cont.infoLen = data->infoLen;
            cont.value = data->value;
            CtcAlmMsg(&cont);
            break;
        default:
            EponSdkDebug("unknown almid: 0x%x", data->almid);
            break;
    }

    return TRUE;
}
#endif

static BOOL epon_netlink_handle(NlMsgData *data)
{
    switch (data->type)
    {
        case nl_type_brcm:
            epon_netlink_handle_brcm(data);
            break;
#ifdef CTC_OAM_BUILD
        case nl_type_ctc:
            epon_netlink_handle_ctc(data);
            break;
#endif
#ifdef DPOE_OAM_BUILD
        case nl_type_dpoe:
            OamDpoePowerSaveTransmitEarlyWakeUpONU(0);
            break;
#endif
        default:
            EponSdkError("unknown netlink message: %d", data->type);
            break;
    }
    return TRUE;
}

/**
 * @brief Handle MPCP frame message from Netlink
 * 
 * This function processes MPCP frame messages received from kernel via Netlink
 * and forwards them to the Unix Domain Socket for HAL processing.
 * 
 * @param nlh Netlink message header
 * @return TRUE on success, FALSE on error
 */
static BOOL epon_netlink_handle_mpcp_frame(struct nlmsghdr *nlh)
{
    U8 *mpcp_data;
    U32 mpcp_len;
    U8 *frame;
    U32 frame_len;
    struct timeval tv;
    U32 tv_sec, tv_usec;

    /* Extract MPCP frame data from Netlink message */
    mpcp_data = (U8 *)NLMSG_DATA(nlh);
    mpcp_len = nlh->nlmsg_len - sizeof(struct nlmsghdr);

    /* Validate message length (must have at least timestamp) */
    if (mpcp_len <= 8)
    {
        EponSdkError("Invalid MPCP frame length: %u (expected > 8)", mpcp_len);
        return FALSE;
    }

    /* Parse MPCP message from kernel:
     * Byte 0-3: timestamp seconds (big-endian)
     * Byte 4-7: timestamp microseconds (big-endian)
     * Byte 8+: MPCP frame data (including Ethernet header)
     */

    /* Extract timestamp (big-endian) */
    tv_sec = ((U32)mpcp_data[0] << 24) | 
             ((U32)mpcp_data[1] << 16) | 
             ((U32)mpcp_data[2] << 8) | 
             ((U32)mpcp_data[3]);
    tv_usec = ((U32)mpcp_data[4] << 24) | 
              ((U32)mpcp_data[5] << 16) | 
              ((U32)mpcp_data[6] << 8) | 
              ((U32)mpcp_data[7]);

    tv.tv_sec = (time_t)tv_sec;
    tv.tv_usec = (suseconds_t)tv_usec;

    frame = mpcp_data + 8;
    frame_len = mpcp_len - 8;

    EponSdkDebug("Received MPCP frame: len=%u, timestamp=%u.%06u", frame_len, tv_sec, tv_usec);

    /* Dump MPCP message with timestamp from kernel (controlled by eponctl oammsg setdst) */
    DumpMpcpMessage(frame, frame_len, &tv);

    return TRUE;
}

BOOL TkDataProcessHandle_NetlinkEponMsg(struct msghdr *msg, U16 len)
{
    struct nlmsghdr *nlh = NULL;
    U8 alarm_count;
    NlMsg *ptr = NULL;
    NlMsgData *data = NULL;
    U32 payloadLen;

    if ((msg == NULL) || (msg->msg_iov == NULL) ||
        (msg->msg_iovlen != 1) || (msg->msg_iov->iov_base == NULL) ||
        (len > msg->msg_iov->iov_len) || (len < NLMSG_HDRLEN))
    {
        return FALSE;
    }

    nlh = (struct nlmsghdr *)msg->msg_iov->iov_base;
    if ((nlh->nlmsg_len < NLMSG_HDRLEN) || (nlh->nlmsg_len > len))
    {
        return FALSE;
    }

    /* Check message type: 0=Alarm, 1=MPCP Frame */
    if (nlh->nlmsg_type == 1)
    {
        /* MPCP frame message - forward to Socket */
        return epon_netlink_handle_mpcp_frame(nlh);
    }

    /* Alarm message (type=0) */
    payloadLen = nlh->nlmsg_len - NLMSG_HDRLEN;
    if (payloadLen < sizeof(NlMsgHeader))
    {
        return FALSE;
    }
    ptr = (NlMsg *)NLMSG_DATA(nlh);
    data = (NlMsgData *)&(ptr->data);
    alarm_count = ptr->hd.count;
    if (alarm_count > (payloadLen - sizeof(NlMsgHeader)) / sizeof(NlMsgData))
    {
        return FALSE;
    }

    EponSdkDebug("received nl msg:");
    if (cmsLog_getLevel() == LOG_LEVEL_DEBUG)
    {
        DumpEthFrame((void *)ptr, payloadLen < 64 ? payloadLen : 64);
    }

    while (alarm_count > 0)
    {
        epon_netlink_handle(data);
        data++;
        alarm_count--;
    }
    return TRUE;
}

void parse_rtattr(struct rtattr *tb[], int max, struct rtattr *rta, int len)
{
    unsigned short type;

    memset(tb, 0, sizeof(struct rtattr *) * (max + 1));

    while (RTA_OK(rta, len))
    {
        type = rta->rta_type;

        if (rta->rta_type == (IFLA_PROTINFO | NLA_F_NESTED))
        {
            type = IFLA_PROTINFO;
        }

        if (type <= max)
        {
            tb[type] = rta;
        }

        rta = RTA_NEXT(rta, len);
    }
}

BOOL TkDataProcessHandle_NetlinkRouteMsg(struct msghdr *msg, U16 len)
{
    struct nlmsghdr *nlh = NULL;
    NlMsg *ptr = NULL;
    struct nlmsghdr *nl_msgHdr;
    struct ifinfomsg *ifi;
    struct rtattr *tb[IFLA_MAX + 1];
    struct rtattr *prtb[IFLA_BRPORT_MAX + 1];
    struct rtattr *rta;
    char *name;
    U8 state;
    U8 port = 0;
    int portCount = 0;

    nlh = (struct nlmsghdr *)msg->msg_iov->iov_base;
    ptr = (NlMsg *)NLMSG_DATA(nlh);

    if (cmsLog_getLevel() == LOG_LEVEL_NOTICE)
    {
        DumpEthFrame((void *)ptr, 128);
    }

    for (nl_msgHdr = (struct nlmsghdr *)nlh; NLMSG_OK(nl_msgHdr, (unsigned int)len);
         nl_msgHdr = NLMSG_NEXT(nl_msgHdr, len))
    {
        EponSdkDebug("length:%d,type:%d,flag:%d,seq:%d,pid:%d\n",
            nl_msgHdr->nlmsg_len, nl_msgHdr->nlmsg_type, nl_msgHdr->nlmsg_flags,
            nl_msgHdr->nlmsg_seq, nl_msgHdr->nlmsg_pid);

        DumpEthFrame((void *)nl_msgHdr, 128);
        /* Finish reading */
        if (nl_msgHdr->nlmsg_type == NLMSG_DONE)
            return TRUE;

        /* Message is some kind of error */
        if (nl_msgHdr->nlmsg_type == NLMSG_ERROR)
        {
            continue;
        }

        /* make sure the message is from kernel */
        if (nl_msgHdr->nlmsg_pid != 0)
        {
            return 0;
        }

        portCount = UniCfgDbGetOamManagedPortCount();

        switch (nl_msgHdr->nlmsg_type)
        {
            case RTM_NEWLINK:
                ifi = NLMSG_DATA(nl_msgHdr);

                if (nl_msgHdr->nlmsg_len < NLMSG_LENGTH(sizeof(struct ifinfomsg)))
                    return FALSE;

                len = nl_msgHdr->nlmsg_len - NLMSG_LENGTH(sizeof(struct ifinfomsg));
                rta = IFLA_RTA(ifi);
                parse_rtattr(tb, IFLA_MAX, rta, len);

                if ((tb[IFLA_IFNAME] == NULL))
                    continue;

                name = (char *)RTA_DATA(tb[IFLA_IFNAME]);

                /* check link state */
                for (port = 0; port < portCount; port++)
                {
                    if (!strcmp(EponDevGetIfName(port + 1), name))
                    {
                        if (ifi->ifi_flags & IFF_RUNNING)
                        {
                            CMS_ETH_LINK_ST_HANDLE(OsAstAlmPortLinkUp, port);
                        }
                        else
                        {
                            CMS_ETH_LINK_ST_HANDLE(OsAstAlmPortLinkDown, port);
                        }

                        break;
                    }
                }

                /* check br port state */
                if ((tb[IFLA_PROTINFO]) && (AF_BRIDGE == ifi->ifi_family))
                {
                    if (tb[IFLA_PROTINFO]->rta_type & NLA_F_NESTED)
                    {
                        parse_rtattr(prtb, IFLA_BRPORT_MAX, RTA_DATA(tb[IFLA_PROTINFO]),
                                     RTA_PAYLOAD(tb[IFLA_PROTINFO]));
                        if (prtb[IFLA_BRPORT_STATE])
                        {
                            state = *(U8 *)RTA_DATA(prtb[IFLA_BRPORT_STATE]);
                            for (port = 0; port < portCount; port++)
                            {
                                if (!strncmp(EponDevGetIfName(port + 1), name,
                                             strlen(EponDevGetIfName(port + 1))))
                                {
                                    NL_NEW_LINK_HANDLE(state, port);
                                }
                            }
                        }
                    }
                }

                break;

            default:
                EponSdkDebug("ingore nlmsg 0x%x", nl_msgHdr->nlmsg_type);
                break;
        }
    }

    return TRUE;
}

BOOL TkDataProcessHandle(TkMsgBuff *pSrcMsg, TkMsgBuff *pResMsg, U16 len)
{
    U8 link;

    if ((NULL == pSrcMsg) || (NULL == pResMsg))
    {
        return FALSE;
    }

    OamFrame *pOamFrame = (OamFrame *)pSrcMsg->buff;

    RxFrame = (EthernetFrame *)pSrcMsg->buff;
    TxFrame = (EthernetFrame *)pResMsg->buff;

    if (EthertypeOam == ntohs(pOamFrame->EthHeader.type) &&
        (0x3 == (pOamFrame->Data.OamHead.subtype)))
    {
        link = GetSourceForFlag(ntohs(pOamFrame->Data.OamHead.flags));
        rxFrameLength = len;

        OamProcess(link, (U8 *)(&(pOamFrame->Data.OamHead)));
    }

#ifdef CLOCK_TRANSPORT
    if (EthertypeOam == ntohs(pOamFrame->EthHeader.type) &&
        (Oam8021asProtocolSubtype == (pOamFrame->Data.OamHead.subtype)))
    {
        IeeeOui const Clk8021AsOui = {{0x00, 0x80, 0xC2}};
        IeeeOui *pOui = (IeeeOui *)(&(pOamFrame->Data.OamHead.flags));

        rxFrameLength = len;
        if (memcmp(pOui, &Clk8021AsOui, sizeof(IeeeOui)) == 0)
            Oam8021MsgRcv((U8 *)pSrcMsg->buff);
    }
#endif

    return TRUE;
}

//end of TkMsgProcess.c
