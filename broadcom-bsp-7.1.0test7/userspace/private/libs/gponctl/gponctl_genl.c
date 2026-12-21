/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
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
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

/*
 * gponctl_genl.c
 * Description:
 *      This file contains GPON Generic Netlink interface implementations
 *
 *  Created on: Feb, 2024
 *      Author: Fuguo Xu
 */


#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include <netlink/netlink.h>
#include <netlink/msg.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/genl.h>

#include "gponctl_api.h"
#include "gponctl_genl.h"


#define INVALID_FAMILY_ID  (-1)

static int g_family_id = INVALID_FAMILY_ID;


typedef struct
{
    gponctl_io_msg_t *iomsg;
    gponctl_dump_ops_t *dump_ops;
}
nl_recv_ctx_valid_t;

/*
 * Generic macros/functions for dealing with netlink sockets, which are 
 * missing in libnl. Might be duplicated elsewhere.
 */

/*
 * genlmsg_msg_size - length of genetlink message not including padding
 * @payload: length of message payload
 */
static int genlmsg_msg_size(int payload)
{
    return GENL_HDRLEN + payload;
}

/*
 * genlmsg_total_size - length of genetlink message including padding
 * @payload: length of message payload
 */
static int genlmsg_total_size(int payload)
{
    return NLMSG_ALIGN(genlmsg_msg_size(payload));
}


/* Custom NL_CB_VALID message handler, to pick up valid answers from kernel */
static int nl_recv_cb_valid(struct nl_msg *msg, void *arg)
{
    struct nlattr *tb[GPON_GENL_NLA_MAX];
    struct nlmsghdr *nlh = nlmsg_hdr(msg);
    struct genlmsghdr *gnlh;
    struct nlattr *nla;
    nl_recv_ctx_valid_t *ctx = (nl_recv_ctx_valid_t *)arg;
    gponctl_io_msg_t *iomsg = ctx->iomsg;
    gponctl_dump_ops_t *dump_ops = ctx->dump_ops;
    uint16_t cmd = 0;
    int ret;

    gnlh = genlmsg_hdr(nlh);
    ret = nla_parse(tb, GPON_GENL_NLA_MAX - 1, (struct nlattr *) genlmsg_data(gnlh), genlmsg_len(gnlh), NULL);
    if (ret < 0)
    {
        GPONCTL_LOG_ERROR("nla_parse failed! ret=%d", ret);
        return NL_SKIP;
    }

    nla = tb[GPON_GENL_NLA_GPONCTL_CMD];
    if (!nla)
    {
        GPONCTL_LOG_ERROR("Invalid message received! Missing nlattr: cmd");
        return NL_SKIP;
    }

    cmd = nla_get_u16(nla);
    if (iomsg->cmd != cmd)
    {
        GPONCTL_LOG_ERROR("Unsolicited message received! cmd: expected(%d) != received(%d)", iomsg->cmd, cmd);
        return NL_SKIP;
    }

    nla = tb[GPON_GENL_NLA_GPONCTL_PARAMS];
    if (!nla)
    {
        GPONCTL_LOG_ERROR("Invalid message received! Missing nlattr: params");
        return NL_SKIP;
    }

    if (iomsg->isDump && dump_ops && dump_ops->fun)
    {
        /* for asymmetric request/response (i.e. dump).
        ** call custom dump fun() to handle each data item carried in multiple genl response messages.
        */
        char *data, *end;

        if ((nla_len(nla) % dump_ops->itemsize) != 0)
        {
            GPONCTL_LOG_ERROR("Invalid dump message received! cmd=%d", cmd);
            return NL_SKIP;
        }

        data = nla_data(nla);
        end = nla_data(nla) + nla_len(nla);
        while (data < end)
        {
            ret = dump_ops->fun(data, dump_ops->arg);
            if (ret)
            {
                GPONCTL_LOG_ERROR("Invoke dump_ops failed! cmd=%d, ret=%d", cmd, ret);
                return NL_SKIP;
            }
            data += dump_ops->itemsize;
        }
        return NL_OK;
    }
    else
    {
        /* for symmetric request/response.
        ** for now, only support a single genl response message.
        */
        if (iomsg->size != nla_len(nla))
        {
            GPONCTL_LOG_ERROR("Invalid message received! params size mis-match! cmd=%d", cmd);
            return NL_STOP;
        }
        memcpy(iomsg->params, nla_data(nla), nla_len(nla));
        return NL_STOP;
    }
}

/* Custom NLMSG_ERROR message handler, to pick up error code from kernel */
static int nl_recv_cb_err(struct sockaddr_nl *nla, struct nlmsgerr *nlerr, void *arg)
{
    /* just return nlerr->error, this will trigger nl_recvmsgs() to return this error code */
    return nlerr->error;
}

static struct nl_sock *gponCtl_genl_open(void)
{
    int ret = -1;
    struct nl_sock *sk = NULL;
    struct timeval rcv_timeo = {.tv_sec = 0, .tv_usec = 100000L};

    sk = nl_socket_alloc();
    if (!sk)
    {
        GPONCTL_LOG_ERROR("Allocate nl socket failed!");
        goto error;
    }

    ret = nl_connect_trx_tmo(sk, NETLINK_GENERIC, NULL, &rcv_timeo);
    if (ret < 0)
    {
        GPONCTL_LOG_ERROR("Connect to netlink failed! ret=%d", ret);
        goto error;
    }

    if (g_family_id == INVALID_FAMILY_ID)
    {
        ret = genl_ctrl_resolve(sk, GPON_GENL_FAMILY_NAME);
        if (ret < 0)
        {
            GPONCTL_LOG_ERROR("Resolve family name failed! ret=%d", ret);
            goto error;
        }
        g_family_id = ret;
    }

    return sk;

error:
    if (sk)
    {
        nl_socket_free(sk);
    }

    return NULL;
}

static int gponCtl_genl_close(struct nl_sock *sk)
{
    nl_socket_free(sk);
    return 0;
}

static int gponCtl_genl_send(struct nl_sock *sk, gponctl_io_msg_t *iomsg)
{
    int ret = -1;
    struct nl_msg *msg = NULL;
    size_t nla_size;
    void *user_hdr;
    int flags = NLM_F_REQUEST;

    /* nlattr total size: cmd + params */
    nla_size = nla_total_size(nla_attr_size(sizeof(uint16_t)) +
                      nla_attr_size(iomsg->size));

    msg = nlmsg_alloc_size(nlmsg_total_size(genlmsg_total_size(nla_size)));
    if (!msg)
    {
        GPONCTL_LOG_ERROR("Allocate netlink message failed!");
        goto exit;
    }

    if (iomsg->isDump)
    {
        flags |= NLM_F_DUMP;
    }

    /* here use NL_AUTO_SEQ and just let nl_recvmsgs() to perform a very simple SEQ check */
    user_hdr = genlmsg_put(msg, NL_AUTO_PORT, NL_AUTO_SEQ, g_family_id, 0,
                        flags, GPON_GENL_OPS_GPONCTL, GPON_GENL_VERSION);
    if (!user_hdr)
    {
        GPONCTL_LOG_ERROR("Put netlink header failed!");
        goto exit;
    }

    nla_put_u16(msg, GPON_GENL_NLA_GPONCTL_CMD, iomsg->cmd);
    nla_put(msg, GPON_GENL_NLA_GPONCTL_PARAMS, iomsg->size, iomsg->params);

    ret = nl_send_auto(sk, msg);
    if (ret < 0)
    {
        GPONCTL_LOG_ERROR("Send netlink message failed! ret=%d", ret);
        goto exit;
    }
    ret = 0;

exit:
    if (msg)
    {
        nlmsg_free(msg);
    }

    return ret;
}

static int gponCtl_genl_recv(struct nl_sock *sk, gponctl_io_msg_t *iomsg, gponctl_dump_ops_t *dump_ops)
{
    int ret = -1;
    struct nl_cb *cb;
    nl_recv_ctx_valid_t ctx = {0};

    cb = nl_socket_get_cb(sk);
    ctx.iomsg = iomsg;
    ctx.dump_ops = dump_ops;
    ret = nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, nl_recv_cb_valid, (void *)&ctx);
    if (ret)
    {
        GPONCTL_LOG_ERROR("nl_cb_set valid cb failed! ret=%d", ret);
        return ret;
    }

    ret = nl_cb_err(cb, NL_CB_CUSTOM, nl_recv_cb_err, NULL);
    if (ret)
    {
        GPONCTL_LOG_ERROR("nl_cb_err failed! ret=%d", ret);
        return ret;
    }

    /* receive a set of response messages from kernel, and pick up error code on failure */
    ret = nl_recvmsgs(sk, cb);
    if (ret)
    {
        if (ret != -EINVAL_PLOAM_RESOURCE_UNAVAIL)
        {
            GPONCTL_LOG_ERROR("nl_recvmsgs failed! ret=%d", ret);
        }
        return ret;
    }

    return 0;
}

int gponCtl_genl_talk(gponctl_io_msg_t *iomsg, gponctl_dump_ops_t *dump_ops)
{
    int ret = -1;
    struct nl_sock *sk = NULL;

    sk = gponCtl_genl_open();
    if (!sk)
    {
        GPONCTL_LOG_ERROR("Genl open failed! ret=%d", ret);
        return ret;
    }

    ret = gponCtl_genl_send(sk, iomsg);
    if (ret)
    {
        GPONCTL_LOG_ERROR("Genl send failed! ret=%d", ret);
        goto exit;
    }

    ret = gponCtl_genl_recv(sk, iomsg, dump_ops);
    if (ret)
    {
        if (ret != -EINVAL_PLOAM_RESOURCE_UNAVAIL)
        {
            GPONCTL_LOG_ERROR("Genl recv failed! ret=%d", ret);
        }
        goto exit;
    }

exit:
    gponCtl_genl_close(sk);

    /* return a positive error code to align with gponCtl_getMsgError() */
    return ((ret > 0) ? ret : (-ret));
}
