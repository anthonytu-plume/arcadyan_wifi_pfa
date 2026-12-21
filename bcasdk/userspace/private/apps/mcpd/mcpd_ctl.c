/***********************************************************************
 *
 *  Copyright (c) 2006  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2016:proprietary:standard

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
#include <stdlib.h>
#include <unistd.h>
#include <asm/types.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/ethernet.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/netlink.h>
#include "mcpd.h"
#include "common.h"
#include "mcpd_nl.h"
#include "igmp.h"
#include "mld.h"
#include "igmp_main.h"
#include "mld_main.h"
#include "obj_hndlr.h"
#include "mcpd_config.h"
#include "mcpd_main.h"
#include "mcpd_timer.h"
#include "mcpctl.h"

extern t_MCPD_ROUTER mcpd_router;

int mcpd_control_socket_init(void)
{
    struct sockaddr_un sa;
    int                sd;

    // Clean up any previous server sockets
    unlink(MCPD_CONTROL_SOCK_ADDR);

    if ((sd = socket(AF_LOCAL, SOCK_STREAM, 0)) < 0)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "socket() error, %s", strerror(errno));
        return -1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_LOCAL;
    strlcpy(sa.sun_path, MCPD_CONTROL_SOCK_ADDR, sizeof(sa.sun_path));

    if((bind(sd, (struct sockaddr *)&sa, sizeof(sa))) == -1)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "bind() to %s errno %d (%s)",
                   MCPD_CONTROL_SOCK_ADDR, errno, strerror(errno));
        close(sd);
        return -1;
    }

    // set backlog to 5 in case there are multiple instances of mcpctl trying
    // to connect to mcpd.
    if ((listen(sd, 5)) == -1)
    {
        MCPD_TRACE(MCPD_TRC_ERR, "listen() to %s errno %d (%s)",
                   MCPD_CONTROL_SOCK_ADDR, errno, strerror(errno));
        close(sd);
        return -1;
    }

    mcpd_router.sock_ctl = sd;
    mcpd_router.sock_ctl_con = -1;

    MCPD_TRACE(MCPD_TRC_LOG, "mcpctl server socket (%s) opened at %d",
                              MCPD_CONTROL_SOCK_ADDR, mcpd_router.sock_ctl);
    return(0);
}

void mcpd_control_socket_cleanup(void)
{
    if (mcpd_router.sock_ctl != -1)
    {
        close(mcpd_router.sock_ctl);
        mcpd_router.sock_ctl = -1;
        unlink(MCPD_CONTROL_SOCK_ADDR);
    }
    return;
}

int mcpd_control_socket_accept(void)
{
    struct sockaddr_un clientAddr;
    unsigned int sockAddrSize;
    int sd;

    if ( mcpd_router.sock_ctl_con != -1 )
    {
        MCPD_TRACE(MCPD_TRC_ERR, "Cannot accept new conn, curr conn fd %d",
                                 mcpd_router.sock_ctl_con);
        return -1;
    }

    sockAddrSize = sizeof(clientAddr);
    if ((sd = accept(mcpd_router.sock_ctl, (struct sockaddr *)&clientAddr, &sockAddrSize)) < 0) {
        MCPD_TRACE(MCPD_TRC_ERR, "accept connection failed. errno=%d", errno);
        return -1;
    }

    MCPD_TRACE(MCPD_TRC_LOG, "accepted new UNIX conn on fd=%d", sd);
    mcpd_router.sock_ctl_con = sd;
    return 0;
}

#if 0
void mcpd_handle_ctl_msg(void *msg)
{
    t_MCPD_CTL_MSG *mcpd_ctl_msg = (t_MCPD_CTL_MSG *)msg;
    switch (mcpd_ctl_msg->cmd)
    {
        case MCPD_CTL_CMD_OBJINFO:
            mcpd_dump_obj_tree();
            break;

        case MCPD_CTL_CMD_MEMINFO:
            mcpd_display_mem_usage();
            break;

        case MCPD_CTL_CMD_ALLINFO:
            mcpd_display_mem_usage();
#ifdef SUPPORT_MLD
            mcpd_config_display(&mcpd_router.igmp_config, &mcpd_router.mld_config);
#else
            mcpd_config_display(&mcpd_router.igmp_config, NULL);
#endif
            //mcpd_display_group_mode();
            mcpd_dump_obj_tree();
            break;
#if 0
        case MCPD_CTL_CMD_MCGRPMODE:
            mcpd_setMcastGroupMode ( (mcpd_ctl_msg->data[0] == MCPD_CTL_CMD_MCGRPMODE_IANA) ?
                                     MULTICAST_MODE_IANA : MULTICAST_MODE_FIRST_IN);
            break;

        case MCPD_CTL_CMD_ADMISSION:

            mcpd_router.igmp_config.admission_required = mcpd_ctl_msg->data[0];
            mcpd_router.igmp_config.admission_bridging_filter= mcpd_ctl_msg->data[0];
#ifdef SUPPORT_MLD
            mcpd_router.mld_config.admission_required = mcpd_ctl_msg->data[0];
            mcpd_router.mld_config.admission_bridging_filter= mcpd_ctl_msg->data[0];
#endif
            mcpd_update_multicast_info();
            break;

        case MCPD_CTL_CMD_CONFIGINFO:
#ifdef SUPPORT_MLD
            mcpd_config_display(&mcpd_router.igmp_config, &mcpd_router.mld_config);
#else
            mcpd_config_display(&mcpd_router.igmp_config, NULL);
#endif
            break;

#endif

        case MCPD_CTL_CMD_RELOAD:
#ifdef SUPPORT_MLD
            mcpd_config_read(&mcpd_router.igmp_config,
                             &mcpd_router.mld_config);
#else
            mcpd_config_read(&mcpd_router.igmp_config, NULL);
#endif
            mcpd_update_interface_info();
            mcpd_process_query_timer(NULL); /* start general query timer */
            mcpd_update_multicast_info();
            break;

        default:
            MCPD_TRACE(MCPD_TRC_ERR, "unrecognized control command 0x%x", mcpd_ctl_msg->cmd);
            break;
    }
}
#endif

void mcpd_control_socket_receive(void)
{
    int length;
    int pre_igmp_flood;
    FILE *stream = NULL;
    size_t buff_size;
    char *buff_ptr = NULL;

#ifdef SUPPORT_MLD
    int pre_mld_flood;
#endif

    length = recv(mcpd_router.sock_ctl_con, &mcpd_router.sock_buff[0],
                  BCM_MCAST_NL_RX_BUF_SIZE-1, 0);

    if (length > 0) {
        t_MCPD_CTL_MSG *pMsg;
        t_MCPD_CTL_INTERFACE_RESET *pIfInfo;
        char ifName[MCPD_CTL_IFNAME_SIZE];
        union {
            t_MCPD_CTL_GRP_MODE *pGrpMsg;
            t_MCPD_CTL_ADMISSION *pAdmis;
            t_MCPD_CTL_EN_RTPSEQ_TEST *pRtpSeqTest;
            t_MCPD_CTL_QUERY_MODE *pQueryMsg;
        }u;
        mcpd_router.sock_buff[length] = '\0';
        
        while (length)
        {
            int msg_len = sizeof(t_MCPD_CTL_MSG);
            if ( length < msg_len )
            {
                /* truncated message - ignore */
                MCPD_TRACE(MCPD_TRC_ERR, "ignore truncated msg len %d (min %d)",
                                         length, msg_len);
                break;
            }

            pMsg = (t_MCPD_CTL_MSG *)&mcpd_router.sock_buff[0];
            switch (pMsg->cmd)
            {
                case MCPD_CTL_CMD_MCGRPMODE:
                    msg_len += sizeof(t_MCPD_CTL_GRP_MODE);
                    break;

                case MCPD_CTL_CMD_ADMISSION:
                    msg_len += sizeof(t_MCPD_CTL_ADMISSION);
                    break;

                case MCPD_CTL_CMD_ENABLE_RTPSEQ_TEST:
                    msg_len += sizeof(t_MCPD_CTL_EN_RTPSEQ_TEST);
                    break;

                case MCPD_CTL_CMD_SET_LOGLEVEL:
                    msg_len += sizeof(t_MCPD_CTL_SET_LOGLEVEL);
                    break;

                case MCPD_CTL_CMD_QUERY_MODE:
                    msg_len += sizeof(t_MCPD_CTL_QUERY_MODE);
                    break;

                case MCPD_CTL_CMD_INTERFACE_RESET:
                    msg_len += sizeof(t_MCPD_CTL_INTERFACE_RESET);
                    break; 

                default:
                    break;
            }

            if ( length < msg_len )
            {
                /* truncated message - ignore */
                MCPD_TRACE(MCPD_TRC_ERR, "ignore truncated msg len %d (min %d)",
                                         length, msg_len);
                break;
            }
            length -= msg_len;

            MCPD_TRACE(MCPD_TRC_LOG, "got cmd=%d length=%d msg_len=%d",
                       pMsg->cmd, length, msg_len);

            //Open memstream to buffer reply message
            stream = open_memstream(&buff_ptr, &buff_size);
            if (stream == NULL)
            {
                MCPD_TRACE(MCPD_TRC_ERR, "open_memstream() error!!");
                break;
            }

            switch (pMsg->cmd)
            {
                case MCPD_CTL_CMD_RELOAD:
                case MCPD_CTL_CMD_RELOAD_IPV4:
                case MCPD_CTL_CMD_RELOAD_IPV6:
                {
                    // Also done by CMS_MSG_MCPD_RELOAD.
                    // Set protoType based on the cmd.
                    int protoType = BCM_MCAST_PROTO_ALL;
                    if (pMsg->cmd != MCPD_CTL_CMD_RELOAD)
                    {
                        protoType = (pMsg->cmd == MCPD_CTL_CMD_RELOAD_IPV4) ?
                                    BCM_MCAST_PROTO_IPV4 : BCM_MCAST_PROTO_IPV6;
                    }
                    pre_igmp_flood = mcpd_router.igmp_config.flood_enable;
#ifdef SUPPORT_MLD
                    pre_mld_flood  = mcpd_router.mld_config.flood_enable;
                    mcpd_config_read(mcpd_router.config_file,
                                     &mcpd_router.igmp_config,
                                     &mcpd_router.mld_config);
#else
                    mcpd_config_read(mcpd_router.config_file,
                                     &mcpd_router.igmp_config,
                                     NULL);
#endif
                    mcpd_update_interface_info(protoType);
                    mcpd_process_query_timer(NULL); /* start general query timer */
                    mcpd_update_multicast_info();

#ifdef SUPPORT_MLD
                    mcpd_update_flooding_status(&pre_igmp_flood, &pre_mld_flood);
#else
                    mcpd_update_flooding_status(&pre_igmp_flood, NULL);
#endif

                    break;
                }

                case MCPD_CTL_CMD_OBJINFO:
                    mcpd_dump_obj_tree(stream);
                    break;

                case MCPD_CTL_CMD_MEMINFO:
                    mcpd_display_mem_usage(stream);
                    break;

                case MCPD_CTL_CMD_CONFIGINFO:
#ifdef SUPPORT_MLD
                    mcpd_config_display(&mcpd_router.igmp_config, &mcpd_router.mld_config, stream);
#else
                    mcpd_config_display(&mcpd_router.igmp_config, NULL, stream);
#endif
                    break;

                case MCPD_CTL_CMD_ENABLE_RTPSEQ_TEST:
                    u.pRtpSeqTest = (t_MCPD_CTL_EN_RTPSEQ_TEST *)(pMsg + 1);
                    mcpd_enable_rtpseq_test_flag(u.pRtpSeqTest->enable);
                    break;

                case MCPD_CTL_CMD_ALLINFO:
                    mcpd_display_mem_usage(stream);
#ifdef SUPPORT_MLD
                    mcpd_config_display(&mcpd_router.igmp_config, &mcpd_router.mld_config, stream);
#else
                    mcpd_config_display(&mcpd_router.igmp_config, NULL, stream);
#endif
                    mcpd_display_group_mode(stream);
                    mcpd_display_interface_list(stream);
                    mcpd_dump_obj_tree(stream);
                    mcpd_timer_dumpEvents(stream);
#if defined(CONFIG_BCM_OVS_MCAST)
                    mcpd_ovs_dump_stats(stream);
#endif
                    break;

                case MCPD_CTL_CMD_MCGRPMODE:
                    u.pGrpMsg = (t_MCPD_CTL_GRP_MODE *)(pMsg + 1);
                    mcpd_setMcastGroupMode( (u.pGrpMsg->mode == MCPD_CTL_CMD_MCGRPMODE_IANA) ?
                                             MULTICAST_MODE_IANA : MULTICAST_MODE_FIRST_IN);
                    mcpd_display_group_mode(stream);
                    break;

                case MCPD_CTL_CMD_ADMISSION:
                    u.pAdmis = (t_MCPD_CTL_ADMISSION*)(pMsg + 1);
                    mcpd_router.igmp_config.admission_required = u.pAdmis->enable;
                    mcpd_router.igmp_config.admission_bridging_filter = u.pAdmis->enable;
#ifdef SUPPORT_MLD
                    mcpd_router.mld_config.admission_required = u.pAdmis->enable;
                    mcpd_router.mld_config.admission_bridging_filter = u.pAdmis->enable;
#endif
                    mcpd_update_multicast_info();
                    break;

                case MCPD_CTL_CMD_SET_LOGLEVEL:
                {
                    t_MCPD_CTL_SET_LOGLEVEL *body = (t_MCPD_CTL_SET_LOGLEVEL *)(pMsg + 1);
                    if ( body->logLevel != 0xFF )
                    {
                        ulogLevel = body->logLevel;
                    }
                    fprintf(stream, "Current logLevel: %d\n", ulogLevel);
                    break;
                }

                case MCPD_CTL_CMD_RESET:
                    // was CMS_MSG_MCPD_RESET:
                    mcpd_reset_handler();
                    break;

                case MCPD_CTL_CMD_OMCI_MIB_RESET:
                    // was CMS_MSG_OMCI_MCPD_MIB_RESET:
                    // Same as MCPD_CTL_RESET, except requires a reply.  But the mcpctl comm channel
                    // does not have a concept of reply.
                    mcpd_mib_reset_handler();
                    break;

                // case MCPD_CTL_CMD_TERMINATE:
                   // was CMS_MSG_TERMINATE.  Not needed.  Just allows CMS to terminate gracefully.
                   // Sigterm does the same thing. See also mcpd_shutdown().
                   // mcpd_main_quit = 1;
                   // break;

                case MCPD_CTL_CMD_QUERY_MODE:
                    u.pQueryMsg = (t_MCPD_CTL_QUERY_MODE *)(pMsg + 1);
                    mcpd_setMcastQueryMode( u.pQueryMsg->mode);
                    mcpd_display_query_mode(stream);
                    break;

                case MCPD_CTL_CMD_INTERFACE_RESET:
                    pIfInfo = (t_MCPD_CTL_INTERFACE_RESET *)(pMsg + 1);
                    strlcpy(ifName, pIfInfo->ifName, sizeof(ifName));                   
                    mcpd_interface_reset_handler(ifName, pIfInfo->protoType);
                    break;

                default:
                    MCPD_TRACE(MCPD_TRC_INFO, "unknown message (%d)", pMsg->cmd);
                    break;
            }

            fflush(stream);
            fclose(stream);
            if (buff_ptr != NULL )
            {
                if (buff_size > 0)
                {
                    mcpd_api_send_message(mcpd_router.sock_ctl_con, pMsg->cmd, buff_ptr, buff_size);
                }
                MCPD_TRACE(MCPD_TRC_INFO, "buff_ptr=%s", buff_ptr);
                free(buff_ptr);
            }
        } /* while (length) */
    }
    else {
        MCPD_TRACE(MCPD_TRC_LOG, "close fd=%d", mcpd_router.sock_ctl_con);
        close(mcpd_router.sock_ctl_con);
        mcpd_router.sock_ctl_con = -1;
    }

    MCPD_TRACE(MCPD_TRC_INFO, "done");
}

