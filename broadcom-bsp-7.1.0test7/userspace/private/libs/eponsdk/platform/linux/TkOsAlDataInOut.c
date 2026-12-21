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
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <sys/stat.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <netinet/in.h>
#include "bcmnetlink.h"
#include "TkPlatform.h"
#include "TkSdkInitApi.h"
#include "TkOamCommon.h"
#include "TkOamMem.h"
#include "TkOs.h"
#include "TkMsgProcess.h"
#include "OsAstMsgQ.h"
#include "OntmTimer.h"
#include "bcm_epon_cfg.h"
#include "EponDevInfo.h"
#include "CmsWrapper.h"
#include "OamCmdsPro.h"
#include "eponctl_api.h"
#include "bcm_mcast_api.h"
#ifdef DPOE_OAM_BUILD
#include "EapTls.h"
#include <sys/time.h>
#endif
#include <sys/un.h>
#include <linux/bcm_skb_defines.h>

static int fd;
static int eponMonitorFd = CMS_INVALID_FD;
static BOOL (*TkRxDataDispatchHandle)(TkMsgBuff *pSrcMsg, TkMsgBuff *pResMsg, U16 len);
static int if_index;
static TkOsThread RxDataThreadId = 0;
extern BOOL stand_alone_mode;
extern EponDevInfo eponDevInfo;

int epon_rx_quit = 0;

int (*eponsdk_igmp_process_input_func)(t_BCM_MCAST_PKT_INFO *pkt_info);
int (*eponsdk_mld_process_input_func)(t_BCM_MCAST_PKT_INFO *pkt_info);

static BOOL TkOsDataRx(U8 *buf, U16 *len);
static void TkDataRxThread(void);

#define EPONSDK_PERIODIC_TASK_INTERVAL 5
#define EPONSDK_NETLINK_RX_BUF_SIZE 4096

static int netlinkRouteFd = CMS_INVALID_FD;
int netlinkSnoopFd = CMS_INVALID_FD;

#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1) || defined(DMP_X_BROADCOM_COM_MLDSNOOP_1)
static char *netlinkSnoopBuff;
#endif

static SINT32 OamCmdsServerFd = CMS_INVALID_FD;
static SINT32 OamCmdsDataFd = CMS_INVALID_FD;

#ifdef DPOE_OAM_BUILD
static int eapolFd = CMS_INVALID_FD;
#define CAP_EAPOL_PKT_TYPE 0x888e
BOOL initEapolFd(void)
{
    struct ifreq req;
    struct sockaddr_ll sll;
    int val = 1;

    if ((eapolFd = socket(AF_PACKET, SOCK_RAW, htons(CAP_EAPOL_PKT_TYPE))) < 0)
    {
        EponSdkError("failed to create raw socket!");
        return FALSE;
    }

    strcpy(req.ifr_name, EPON_OAM_IF_NAME);
    if (ioctl(eapolFd, SIOCGIFFLAGS, &req) < 0)
    {
        EponSdkError("failed to do ioctl!");
        return FALSE;
    }

    req.ifr_flags |= IFF_PROMISC;
    if (ioctl(eapolFd, SIOCSIFFLAGS, &req) < 0)
    {
        EponSdkError("failed to set %s into promisc mode!", EPON_OAM_IF_NAME);
        return FALSE;
    }

    strcpy(req.ifr_name, EPON_OAM_IF_NAME);
    if (ioctl(eapolFd, SIOCGIFINDEX, &req) < 0)
    {
        EponSdkError("failed to get IF index!");
        return FALSE;
    }
    if_index = req.ifr_ifindex;

    bzero(&sll, sizeof(sll));
    sll.sll_family = AF_PACKET;
    sll.sll_ifindex = if_index;
    sll.sll_protocol = htons(CAP_EAPOL_PKT_TYPE);

    if ((bind(eapolFd, (struct sockaddr *)&sll, sizeof(sll))) == -1)
    {
        EponSdkError("Error binding raw socket to interface");
        return FALSE;
    }

#if defined(SKB_BCMMARK_SUPPORT)
    if (setsockopt(eapolFd, SOL_SOCKET, SO_RCVBCMMARK, &val, sizeof(val)) < 0)
    {
        EponSdkError("failed to set SO_RCVBCMMARK");
    }
#else
    if (setsockopt(eapolFd, SOL_SOCKET, SO_RCVMARK, &val, sizeof(val)) < 0)
    {
        EponSdkError("failed to set SO_RCVMARK");
    }
#endif

    return TRUE;
}

BOOL EapolDataTx(U8 *buf, U16 len)
{
    struct sockaddr_ll link;

    link.sll_family = AF_PACKET;
    link.sll_pkttype = PACKET_OUTGOING;
    link.sll_ifindex = if_index;
    link.sll_halen = 6;

    memcpy(link.sll_addr, buf, link.sll_halen);
    if (len < 60)
    { // finish out packet with zeros
        memset(buf + len, 0, 60 - len);
        len = 60;
    }

    if (sendto(eapolFd, buf, len, 0, (struct sockaddr *)&link, sizeof(link)) < 0)
    {
        EponSdkError("failed to send to RAW socket!");

        return FALSE;
    }
    return TRUE;
}

static BOOL EapolDataRx(U8 *buf, U16 *len, LinkIndex *llid)
{
    S32 length = 0;
    struct msghdr msg;
    struct iovec iov;
    struct cmsghdr *cmsg;

    // Allocate space for the 64-bit bcmmark control message with proper alignment
    union {
        char cmsg_buffer[CMSG_SPACE(sizeof(uint64_t))];
        struct cmsghdr align;
    } u;

    memset(&msg, 0, sizeof(msg));
    memset(&u, 0, sizeof(u));

    iov.iov_base = buf;
    iov.iov_len = TK_MAX_RX_TX_DATA_LENGTH;

    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = u.cmsg_buffer;
    msg.msg_controllen = sizeof(u.cmsg_buffer);

    length = recvmsg(eapolFd, &msg, 0);
    if (length < 0)
    {
        EponSdkError("recv data error");
        return FALSE;
    }
    else
    {
        EponSdkNotice("recv data with len %d", length);
        *len = length;

        for (cmsg = CMSG_FIRSTHDR(&msg); cmsg != NULL; cmsg = CMSG_NXTHDR(&msg, cmsg))
        {
            if (cmsg->cmsg_level == SOL_SOCKET)
            {
#if defined(SKB_BCMMARK_SUPPORT)
                // Extract the Broadcom mark from the control messages
                if (cmsg->cmsg_type == SO_BCMMARK)
                {
                    uint64_t bcmmark = *(uint64_t *)CMSG_DATA(cmsg);
                    *llid = (U8)SKBMARK_GET_PORT(bcmmark);
                    EponSdkNotice("Received Broadcom bcmmark: 0x%016llx, link: %d",
                        (unsigned long long)bcmmark, *llid);
                }
#else
                // Extract the mark from the control messages
                if (cmsg->cmsg_type == SO_MARK)
                {
                    uint32_t mark = *(uint32_t *)CMSG_DATA(cmsg);
                    *llid = (U8)SKBMARK_GET_PORT(mark);
                    EponSdkNotice("Received mark: 0x%08x, link: %d", mark, *llid);
                }
#endif
            }
        }

        return TRUE;
    }
}

struct DpoeOamRecvRespMonitor
{
    pthread_mutex_t mutex_recv_resp;
    pthread_cond_t cond_recv;
    pthread_cond_t cond_resp;
    BOOL requesting;
};

static struct DpoeOamRecvRespMonitor oam_mon =
{
    .mutex_recv_resp = PTHREAD_MUTEX_INITIALIZER,
    .cond_recv = PTHREAD_COND_INITIALIZER,
    .cond_resp = PTHREAD_COND_INITIALIZER,
    .requesting = FALSE,
};

void OamRecvNotify(void)
{
    pthread_mutex_lock(&oam_mon.mutex_recv_resp);
    oam_mon.requesting = TRUE;
    pthread_cond_signal(&oam_mon.cond_recv);
    pthread_mutex_unlock(&oam_mon.mutex_recv_resp);
}

void OamRespDoneNotify(void)
{
    pthread_mutex_lock(&oam_mon.mutex_recv_resp);
    oam_mon.requesting = FALSE;
    pthread_cond_signal(&oam_mon.cond_resp);
    pthread_mutex_unlock(&oam_mon.mutex_recv_resp);
}

void WaitOamRecvNotify(void)
{
    pthread_mutex_lock(&oam_mon.mutex_recv_resp);
    while (!oam_mon.requesting)
    {
        pthread_cond_wait(&oam_mon.cond_recv, &oam_mon.mutex_recv_resp);
    }
    pthread_mutex_unlock(&oam_mon.mutex_recv_resp);
}

static void TkOnuBusyAlarmSend(BOOL set)
{
    U8 dpoe_onu_busy_set[] = {
        0x01, 0x80, 0xC2, 0x00, 0x00, 0x02,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x88, 0x09, 0x03, 0x00, 0x50, 0x01,
        0x00, 0x01, 0xFE, 0x0B, 0x00, 0x10,
        0x00, 0x82, 0x01, 0x00, 0x00, 0x00, 0x00};
    U8 dpoe_onu_busy_clr[] = {
        0x01, 0x80, 0xC2, 0x00, 0x00, 0x02,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x88, 0x09, 0x03, 0x00, 0x50, 0x01,
        0x00, 0x01, 0xFE, 0x0B, 0x00, 0x10,
        0x00, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00};

    if (set)
    {
        TkOamEthSend(0, (MacAddr *)&dpoe_onu_busy_set[0], &dpoe_onu_busy_set[0],
                     sizeof(dpoe_onu_busy_set));
    }
    else
    {
        TkOamEthSend(0, (MacAddr *)&dpoe_onu_busy_clr[0], &dpoe_onu_busy_clr[0],
                     sizeof(dpoe_onu_busy_clr));
    }
}

BOOL WaitOamRespDoneNotifyTimeout(void) //1-2s
{
    struct timespec timer;
    int ret;
    BOOL timeout = FALSE;

    timer.tv_sec = time(NULL) + 2;
    timer.tv_nsec = 0;
    pthread_mutex_lock(&oam_mon.mutex_recv_resp);
    /* the OAM response may be done earlier than this, no wait in that case */
    while (oam_mon.requesting)
    {
        ret = pthread_cond_timedwait(&oam_mon.cond_resp, &oam_mon.mutex_recv_resp, &timer);
        if (ret == ETIMEDOUT)
        {
            if (oam_mon.requesting)
            {
                TkOnuBusyAlarmSend(TRUE);
                timeout = TRUE;
            }
            break;
        }
    }
    pthread_mutex_unlock(&oam_mon.mutex_recv_resp);
    return timeout;
}

void WaitOamRespDoneNotify(void)
{
    pthread_mutex_lock(&oam_mon.mutex_recv_resp);
    while (oam_mon.requesting)
    {
        pthread_cond_wait(&oam_mon.cond_resp, &oam_mon.mutex_recv_resp);
    }
    TkOnuBusyAlarmSend(FALSE);
    pthread_mutex_unlock(&oam_mon.mutex_recv_resp);
}

void TkOnuBusyMonitorThread(void)
{
    while (1)
    {
        WaitOamRecvNotify();
        if (WaitOamRespDoneNotifyTimeout())
        {
            WaitOamRespDoneNotify();
        }
    }
}

BOOL TkOsOnuBusyMonitorThreadInit(void)
{
    TkOsThreadCreate(
        110,
        TkOnuBusyMonitorThread,
        0,
        0,
        (U8 *)"TkOnuBusyMonitorThread",
        0,0,0,0,0);
    return TRUE;
}
#endif

static CmsRet initEponStackMonitorFd(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    struct sockaddr_nl addr;

    if ((eponMonitorFd = socket(AF_NETLINK, SOCK_RAW, NETLINK_BRCM_EPON)) < 0)
    {
        EponSdkError("failed to creat netlink socket");
        eponMonitorFd = 0;
        return CMSRET_INTERNAL_ERROR;
    }
    else
    {
        EponSdkDebug("Epon monitor Fd=%d", eponMonitorFd);
    }

    addr.nl_family = AF_NETLINK;
    addr.nl_pid = getpid();
    addr.nl_groups = 0;

    if (bind(eponMonitorFd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        EponSdkError("could not bind netlink socket for EPON monitor");
        close(eponMonitorFd);
        eponMonitorFd = 0;
        return CMSRET_INTERNAL_ERROR;
    }
    eponStack_CtlSetPid(getpid());
    return ret;
}

static CmsRet initNetlinkRouteFd(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    struct sockaddr_nl addr;
    int rcvbuf = 1024 * 512; // increase the receive buffer size to 512k

    if ((netlinkRouteFd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE)) < 0)
    {
        EponSdkError("failed to creat netlink Route socket");
        netlinkRouteFd = 0;
        return CMSRET_INTERNAL_ERROR;
    }
    else
    {
        EponSdkDebug("netlink Route Fd=%d", netlinkRouteFd);
        if (setsockopt(netlinkRouteFd, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf)) < 0)
        {
            EponSdkError("failed to set SO_RCVBUF for netlink Route socket");
        }
    }
    memset(&addr, 0, sizeof(addr));
    addr.nl_family = AF_NETLINK;
    addr.nl_groups = RTMGRP_LINK; //network interface create/delete/up/down events

    if (bind(netlinkRouteFd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        EponSdkError("could not bind netlink socket");
        close(netlinkRouteFd);
        netlinkRouteFd = 0;
        return CMSRET_INTERNAL_ERROR;
    }

    return ret;
}

void snoop_netlink_process_msg(int type, unsigned char *pdata, int data_len)
{
    t_BCM_MCAST_PKT_INFO *pkt_info;

    pkt_info = (t_BCM_MCAST_PKT_INFO *)pdata;
    if ((type == BCM_MCAST_MSG_IGMP_PKT) && (NULL != eponsdk_igmp_process_input_func))
    {
        eponsdk_igmp_process_input_func(pkt_info);
    }
    else if ((type == BCM_MCAST_MSG_MLD_PKT) && (NULL != eponsdk_mld_process_input_func))
    {
        eponsdk_mld_process_input_func(pkt_info);
    }
}

#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1) || defined(DMP_X_BROADCOM_COM_MLDSNOOP_1)
static int snoop_netlink_recv_mesg(void)
{
    if (bcm_mcast_api_nl_recv(netlinkSnoopFd, netlinkSnoopBuff, BCM_MCAST_NL_RX_BUF_SIZE,
                              snoop_netlink_process_msg) < 0)
    {
        EponSdkError("Error receiving message\n");
        return CMSRET_INTERNAL_ERROR;
    }

    return CMSRET_SUCCESS;
}

static CmsRet initnetlinkSnoopFd(void)
{
    netlinkSnoopBuff = (char *)malloc(BCM_MCAST_NL_RX_BUF_SIZE);
    if (NULL == netlinkSnoopBuff)
    {
        return CMSRET_INTERNAL_ERROR;
    }

    /* create socket with portid "EPON" */
    if (bcm_mcast_api_socket_create(&netlinkSnoopFd, 0x45504F4E) < 0)
    {
        free(netlinkSnoopBuff);
        netlinkSnoopFd = CMS_INVALID_FD;
        netlinkSnoopBuff = NULL;
        return CMSRET_INTERNAL_ERROR;
    }

    return CMSRET_SUCCESS;
}
#endif

typedef BOOL (*NetlinkMsgHandler)(struct msghdr *msg, U16 len);
BOOL TkDataProcessHandle_NetlinkMsg(int socketFd,
                                    NetlinkMsgHandler NetlinkMsgProcess)
{
    int recvLen = 0;
    /* Route notifications include statistics and nested link attributes. */
    U8 netlinkBuff[EPONSDK_NETLINK_RX_BUF_SIZE];
    struct iovec iov;
    struct sockaddr_nl nl_dstAddr;
    struct msghdr msg;

    if (NULL == NetlinkMsgProcess)
    {
        EponSdkError("Error Msghandler of : %d", socketFd);
        return FALSE;
    }

    memset((U8 *)&iov, 0x00, sizeof(struct iovec));
    memset((U8 *)&msg, 0x00, sizeof(struct msghdr));
    memset(netlinkBuff, 0x00, sizeof(netlinkBuff));

    iov.iov_base = (void *)netlinkBuff;
    iov.iov_len = sizeof(netlinkBuff);

    msg.msg_name = (void *)&nl_dstAddr;
    msg.msg_namelen = sizeof(nl_dstAddr);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    recvLen = recvmsg(socketFd, &msg, 0);
    if ((recvLen < (int)NLMSG_HDRLEN) ||
        (recvLen > (int)sizeof(netlinkBuff)) ||
        (msg.msg_flags & (MSG_TRUNC | MSG_CTRUNC)))
    {
        EponSdkError("Error recvmsg:socket=%d,len=%d,msg_flags=0x%x",
            socketFd, recvLen, msg.msg_flags);
        return FALSE;
    }
    return NetlinkMsgProcess(&msg, recvLen);
}

static UINT32 OamCmdsHandleConnection(int socketFd)
{
    struct sockaddr_un clientAddr;
    UINT32 sockAddrSize;
    SINT32 fd = CMS_INVALID_FD;

    sockAddrSize = sizeof(clientAddr);
    if ((fd = accept(socketFd, (struct sockaddr *)&clientAddr, &sockAddrSize)) < 0)
        EponSdkError("accept eponctl connection failed. errno=%d", errno);
    else
    {
        struct ucred peer;
        UINT32 peerLen = sizeof(peer);
        if ((getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &peerLen) != 0) ||
            (peer.uid != 0))
        {
            EponSdkError("reject eponctl connection: unauthorized peer uid");
            close(fd);
            fd = CMS_INVALID_FD;
        }
    }

    return fd;
}

static void OamCmdsHandleMsg(int socketFd)
{
    OamCmdsMsg cmdsBuf;
    SINT32 rc = 0;

    rc = read(socketFd, &cmdsBuf, sizeof(OamCmdsMsg));

    /* new 2.6.21 kernel seems to give us this before rc==0 */
    if ((rc == 0) ||
        ((rc == -1) && ((errno == 131) || (errno == ECONNRESET)))) 
    {
        /* broken connection */
        return;
    }
    else if (rc < 0 || rc != sizeof(OamCmdsMsg))
    {
        return;
    }

    if (((unsigned int)cmdsBuf.cmdType < EponCmdTotalCount) &&
        (cmdsBuf.paraLength <= sizeof(cmdsBuf.paraData)))
    {
        OamCmdsProcess(socketFd, &cmdsBuf);
    }
}

static void initOamCmdsServerSocket(void)
{
    struct sockaddr_un serverAddr;
    SINT32 rc = 0;
    SINT32 fd = CMS_INVALID_FD;

    unlink(EPON_USER_MSG_ADDR);

    if ((fd = socket(AF_LOCAL, SOCK_STREAM, 0)) < 0)
    {
        EponSdkError("Could not create socket");
        return;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sun_family = AF_LOCAL;
    strlcpy(serverAddr.sun_path, EPON_USER_MSG_ADDR, sizeof(serverAddr.sun_path));

    rc = bind(fd, (struct sockaddr *)&serverAddr, sizeof(serverAddr));
    if (rc != 0)
    {
        EponSdkError("bind to %s failed, rc=%d errno=%d", EPON_USER_MSG_ADDR, rc, errno);
        close(fd);
        return;
    }

    rc = chmod(EPON_USER_MSG_ADDR, 0600);
    if (rc != 0)
    {
        EponSdkError("chmod %s to 0600 failed, rc=%d errno=%d", EPON_USER_MSG_ADDR, rc, errno);
        close(fd);
        return;
    }

    rc = listen(fd, 3);
    if (rc != 0)
    {
        EponSdkError("listen to %s failed, rc=%d errno=%d", EPON_USER_MSG_ADDR, rc, errno);
        close(fd);
        return;
    }

    OamCmdsServerFd = fd;
    EponSdkDebug("oam cmds server socket opened and ready (fd=%d)", OamCmdsServerFd);
}

static void TkDataRxThread(void)
{
    U16 len = 0;
#ifdef DPOE_OAM_BUILD
    LinkIndex llid = 0;
#endif
    TkMsgBuff *pSrcMsgBuf = (TkMsgBuff *)TkOamMemGet();
    TkMsgBuff *pResMsgBuf = (TkMsgBuff *)TkOamMemGet();
    BOOL rxStatus = FALSE;
    SINT32 rc;
    fd_set readFds;
    SINT32 commFd = 0;
    BOOL MpcpRegisterEn = TRUE;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
    if (!stand_alone_mode)
    {
        msgWrapperGetEventHandle(&commFd);
        /* start port loop detect app */
        if (msgWrapperStartLoopDetect() != 0)
        {
            EponSdkError("failed to start port loop detect app");
        }
    }
#endif

    initEponStackMonitorFd();
    initNetlinkRouteFd();
#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1) || defined(DMP_X_BROADCOM_COM_MLDSNOOP_1)
    initnetlinkSnoopFd();
#endif
    initOamCmdsServerSocket();

    /* start Mpcp Register process after the netlink socket is ready */
    MpcpRegisterEn = TRUE;
    eponStack_CtlMpcpRegister(EponSetOpe, &MpcpRegisterEn);

    while (!epon_rx_quit)
    {
        struct timeval tv;
        int max_fd = 0;

        FD_ZERO(&readFds);

        max_fd = TkOsTimerInitFdSet(&readFds);

        FD_SET(fd, &readFds);
        max_fd = (max_fd > fd) ? max_fd : fd;

        if (commFd > 0)
        {
            FD_SET(commFd, &readFds);
            max_fd = (max_fd > commFd) ? max_fd : commFd;
        }

        if (eponMonitorFd > 0)
        {
            FD_SET(eponMonitorFd, &readFds);
            max_fd = (max_fd > eponMonitorFd) ? max_fd : eponMonitorFd;
        }

        if (netlinkRouteFd > 0)
        {
            FD_SET(netlinkRouteFd, &readFds);
            max_fd = (max_fd > netlinkRouteFd) ? max_fd : netlinkRouteFd;
        }

        if (netlinkSnoopFd > 0)
        {
            FD_SET(netlinkSnoopFd, &readFds);
            max_fd = (max_fd > netlinkSnoopFd) ? max_fd : netlinkSnoopFd;
        }

#ifdef DPOE_OAM_BUILD
        if (eapolFd > 0)
        {
            FD_SET(eapolFd, &readFds);
            max_fd = (max_fd > eapolFd) ? max_fd : eapolFd;
        }
#endif
        if (OamCmdsServerFd > 0)
        {
            FD_SET(OamCmdsServerFd, &readFds);
            max_fd = (max_fd > OamCmdsServerFd) ? max_fd : OamCmdsServerFd;
        }

        if (OamCmdsDataFd > 0)
        {
            FD_SET(OamCmdsDataFd, &readFds);
            max_fd = (max_fd > OamCmdsDataFd) ? max_fd : OamCmdsDataFd;
        }

        tv.tv_sec = EPONSDK_PERIODIC_TASK_INTERVAL;
        tv.tv_usec = 0;

        rc = select(max_fd + 1, &readFds, NULL, NULL, &tv);
        if (rc > 0)
        {
            if ((commFd > 0) && (FD_ISSET(commFd, &readFds)))
            {
                msgWrapperReceiveAndProcessCmsMsgs();
            }

            if (FD_ISSET(fd, &readFds))
            {
                rxStatus = TkOsDataRx(pSrcMsgBuf->buff, &len);
                if (!rxStatus)
                {
                    continue;
                }

                if (NULL != TkRxDataDispatchHandle)
                {
                    TkRxDataDispatchHandle(pSrcMsgBuf, pResMsgBuf, len);
                }
            }

            if (FD_ISSET(eponMonitorFd, &readFds))
            {
                TkDataProcessHandle_NetlinkMsg(eponMonitorFd,
                                               TkDataProcessHandle_NetlinkEponMsg);
            }

            if (FD_ISSET(netlinkRouteFd, &readFds))
            {
                TkDataProcessHandle_NetlinkMsg(netlinkRouteFd,
                                               TkDataProcessHandle_NetlinkRouteMsg);
            }
#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1) || defined(DMP_X_BROADCOM_COM_MLDSNOOP_1)
            if (FD_ISSET(netlinkSnoopFd, &readFds))
            {
                snoop_netlink_recv_mesg();
            }
#endif
#ifdef DPOE_OAM_BUILD
            if (eapolFd > 0 && FD_ISSET(eapolFd, &readFds))
            {
                rxStatus = EapolDataRx(pSrcMsgBuf->buff, &len, &llid);
                if (!rxStatus)
                {
                    continue;
                }
                else
                {
                    EapolHandle(pSrcMsgBuf, pResMsgBuf, len, llid);
                }
            }
#endif
            if (FD_ISSET(OamCmdsServerFd, &readFds))
            {
                OamCmdsDataFd = OamCmdsHandleConnection(OamCmdsServerFd);
            }

            if (OamCmdsDataFd > 0)
            {
                if (FD_ISSET(OamCmdsDataFd, &readFds))
                {
                    OamCmdsHandleMsg(OamCmdsDataFd);
                    close(OamCmdsDataFd);
                    OamCmdsDataFd = CMS_INVALID_FD;
                }
            }

            TkOsTimerCheckExpiry(&readFds);
            OntMgrPollTimer();
            OsAstMsgQPoll();
        }
    }
    TkOamMemPut((void *)pSrcMsgBuf);
    TkOamMemPut((void *)pResMsgBuf);
    TkOsThreadExit(RxDataThreadId);
}

BOOL TkOsDataRxTxInit(void)
{
    struct ifreq req;
    struct sockaddr_ll sll;

    if ((fd = socket(AF_PACKET, SOCK_RAW, htons(TK_CAP_PKT_TYPE))) < 0)
    {
        EponSdkError("failed to create raw socket!");
        return FALSE;
    }

    strcpy(req.ifr_name, EPON_OAM_IF_NAME);

    if (ioctl(fd, SIOCGIFINDEX, &req) < 0)
    {
        EponSdkError("failed to get IF index!");
        return FALSE;
    }

    if_index = req.ifr_ifindex;

    bzero(&sll, sizeof(sll));

    sll.sll_family = AF_PACKET;
    sll.sll_ifindex = req.ifr_ifindex;
    sll.sll_protocol = htons(TK_CAP_PKT_TYPE);

    if ((bind(fd, (struct sockaddr *)&sll, sizeof(sll))) == -1)
    {
        EponSdkError("Error binding raw socket to interface");
        exit(-1);
    }
    return TRUE;
}

BOOL TkOsDataTx(U8 *buf, U16 len)
{
    struct sockaddr_ll link;

    link.sll_family = AF_PACKET;
    link.sll_pkttype = PACKET_OUTGOING;
    link.sll_ifindex = if_index;
    link.sll_halen = 6;

    memcpy(link.sll_addr, buf, link.sll_halen);

    if (sendto(fd, buf, len, 0, (struct sockaddr *)&link, sizeof(link)) < 0)
    {
        EponSdkError("failed to send to RAW socket!");

        return FALSE;
    }
    return TRUE;
}

static BOOL TkOsDataRx(U8 *buf, U16 *len)
{
    S32 length = 0;

    length = recvfrom(fd, buf, TK_MAX_RX_TX_DATA_LENGTH, 0, NULL, NULL);
    if (length < 0)
    {
        EponSdkError("recv data error");
        return FALSE;
    }
    else
    {
        *len = length;
        return TRUE;
    }
}

BOOL TkOsDataRxThreadInit(BOOL (*pFunc)(TkMsgBuff *pSrcMsg, TkMsgBuff *pResMsg, U16 len))
{
    if (NULL != pFunc)
    {
        TkRxDataDispatchHandle = pFunc;
    }

    RxDataThreadId = TkOsThreadCreate( 
                        110, 
                        TkDataRxThread, 
                        0, 
                        0, 
                        (U8 *)"TkDataRxThread",
                        0,0,0,0,0);
    return TRUE;
}

BOOL TkOsDataRxTxRelease(void)
{
    return TRUE;
}

void TkOsGetIfMac(U8 link, U8 *mac)
{
    MacAddr oamMac;
    U16 macLow16;
    U16 macLow16Old;

    memcpy(&oamMac, &eponDevInfo.resbaseEponMac, sizeof(MacAddr));
    macLow16 = OAM_NTOHS(oamMac.word[2]);
    macLow16Old = macLow16;
    macLow16 += link;
    if (macLow16 < macLow16Old)
    {
        oamMac.byte[3]++;
    }
    oamMac.word[2] = OAM_HTONS(macLow16);
    memcpy(mac, &oamMac, sizeof(oamMac));
    return;
}

void TkOsDataRxThreadWaitExit(void)
{
    if (RxDataThreadId)
        TkOsThreadWaitExit(RxDataThreadId);

    return;
}

void TkOsInjectOam(U8 link, U8 *data, U16 len)
{
    U16 flags;
    OamMsg *msg = NULL;
    TkMsgBuff *pSrcMsgBuf = (TkMsgBuff *)TkOamMemGet();
    TkMsgBuff *pResMsgBuf = (TkMsgBuff *)TkOamMemGet();

    if (data)
    {
        memcpy(pSrcMsgBuf->buff, data, len);
    }

    if (link != 0xFF)
    {
        msg = (OamMsg *)((U8 *)pSrcMsgBuf->buff + sizeof(EthernetFrame));

        /* convert linkId to reserved flag bits in OAM frames */
        flags = OAM_NTOHS(msg->flags) & OamFlagMask;
        AttachOamFlag(link, &flags);
        msg->flags = htons(flags);
    }

    if (NULL != TkRxDataDispatchHandle)
    {
        TkRxDataDispatchHandle(pSrcMsgBuf, pResMsgBuf, len);
    }

    TkOamMemPut((void *)pSrcMsgBuf);
    TkOamMemPut((void *)pResMsgBuf);
}
