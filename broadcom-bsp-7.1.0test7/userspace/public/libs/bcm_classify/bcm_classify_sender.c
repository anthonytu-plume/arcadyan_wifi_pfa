/***********************************************************************
 *
 * Copyright (c) 2025  Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2025:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <ctype.h>
#include <net/if.h>
#include <netlink/netlink.h>
#include <netlink/socket.h>
#include <netlink/attr.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <bcm_classify_api.h>
#include "bcm_classify_internal.h"

struct bcm_classify_sender_ctx {
    struct nl_sock *sock;
    int family_id;
    int grp_ids[BCM_CLASSIFY_GRP_MAX];
};

/* Lazily resolve ids in case bcm-classify registered after bcm_classify_sender_init() */
static int _bcm_classify_sender_ready(struct bcm_classify_sender_ctx *ctx, enum bcm_classify_grp grp)
{
    if (!ctx || !ctx->sock)
        return -EINVAL;

    if (!bcm_classify_grp_mask(ctx->grp_ids[grp])) {
        bcm_classify_dbg("group '%s' not resolved yet, retrying\n", bcm_classify_grp_name(grp));
        bcm_classify_resolve_ids(&ctx->family_id, ctx->grp_ids);
    }

    if (!bcm_classify_grp_mask(ctx->grp_ids[grp])) {
        bcm_classify_dbg("group '%s' still unresolved, dropping send\n", bcm_classify_grp_name(grp));
        return -ENODEV;
    }

    return 0;
}

/*
 * Publish on the bcm-classify multicast group. The kernel family does not
 * relay messages, so receivers only see what is sent to the
 * group directly. Sending to a genl group requires CAP_NET_ADMIN, which is
 * what lets receivers trust multicast-delivered messages (SWBCACPE-74754).
 */
static int _bcm_classify_sender_send(struct bcm_classify_sender_ctx *ctx, struct nl_msg *nlmsg, enum bcm_classify_grp grp)
{
    struct sockaddr_nl dst = {
        .nl_family = AF_NETLINK,
        .nl_groups = bcm_classify_grp_mask(ctx->grp_ids[grp]),
    };
    int ret;

    nlmsg_set_dst(nlmsg, &dst);
    ret = nl_send_auto(ctx->sock, nlmsg);
    if (ret < 0) {
        bcm_classify_dbg("send to group '%s' (id=%d mask=0x%x) failed: %s%s\n",
                  bcm_classify_grp_name(grp), ctx->grp_ids[grp], dst.nl_groups,
                  nl_geterror(ret),
                  ret == -NLE_OPNOTSUPP || ret == -NLE_PERM ?
                  " (missing CAP_NET_ADMIN?)" : "");
        return ret;
    }
    bcm_classify_dbg("sent %d byte(s) to group '%s' (id=%d mask=0x%x); a positive return only means"
              " the kernel accepted the send, not that any receiver got it\n",
              ret, bcm_classify_grp_name(grp), ctx->grp_ids[grp], dst.nl_groups);
    return 0;
}

static int bcm_classify_addr_size(int family)
{
    if (family == AF_INET)
        return sizeof(struct in_addr);
    else if (family == AF_INET6)
        return sizeof(struct in6_addr);
    else
        return 0;
}

bcm_classify_handle bcm_classify_sender_init(void)
{
    int ret;
    struct bcm_classify_sender_ctx *ctx;

    ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
        return NULL;

    ctx->sock = nl_socket_alloc();
    if (!ctx->sock) {
        free(ctx);
        return NULL;
    }

    nl_socket_disable_seq_check(ctx->sock);
    /* Nothing reads this socket, so don't request ACKs that would pile up in it */
    nl_socket_disable_auto_ack(ctx->sock);

    ret = genl_connect(ctx->sock);
    if (ret < 0) {
        nl_socket_free(ctx->sock);
        free(ctx);
        return NULL;
    }

    ctx->family_id = -1;
    bcm_classify_resolve_ids(&ctx->family_id, ctx->grp_ids);
    bcm_classify_dbg("sender ready, family_id=%d groups=[traffic=%d device=%d db=%d]\n",
              ctx->family_id, ctx->grp_ids[BCM_CLASSIFY_GRP_TRAFFIC],
              ctx->grp_ids[BCM_CLASSIFY_GRP_DEVICE], ctx->grp_ids[BCM_CLASSIFY_GRP_DB]);

    return (bcm_classify_handle)ctx;
}

void bcm_classify_sender_disconnect(bcm_classify_handle handle)
{
    struct bcm_classify_sender_ctx *ctx = (struct bcm_classify_sender_ctx *)handle;
    if (ctx) {
        if (ctx->sock)
            nl_socket_free(ctx->sock);
        free(ctx);
    }
}

static int _put_cdata(struct nl_msg *nlmsg, int attrtype, struct bcm_classify_cdata *cdata)
{
    struct nlattr *nest;

    nest = nla_nest_start(nlmsg, attrtype);
    if (!nest) return -1;

    if (cdata->name)
        NLA_PUT_STRING(nlmsg, CL_CDATA_NAME, cdata->name);
    
    if (cdata->payload && cdata->payload_len > 0)
        NLA_PUT(nlmsg, CL_CDATA_PAYLOAD, cdata->payload_len, cdata->payload);

    nla_nest_end(nlmsg, nest);
    return 0;

nla_put_failure:
    return -1;
}

static int _put_tuple(struct nl_msg *nlmsg, struct bcm_classify_tuple *tuple)
{
    struct nlattr *nest_tuple;
    struct nlattr *nest_ip;
    struct nlattr *nest_proto;

    nest_tuple = nla_nest_start(nlmsg, CL_TRAFFIC_TUPLE);
    if (!nest_tuple) return -1;

    nest_ip = nla_nest_start(nlmsg, CL_TUPLE_IP);
    if (!nest_ip) return -1;

    if (tuple->family == AF_INET) {
        NLA_PUT(nlmsg, CL_TUPLE_IP_V4_SRC, bcm_classify_addr_size(tuple->family), &tuple->src_ip.v4);
        NLA_PUT(nlmsg, CL_TUPLE_IP_V4_DST, bcm_classify_addr_size(tuple->family), &tuple->dst_ip.v4);
    } else {
        NLA_PUT(nlmsg, CL_TUPLE_IP_V6_SRC, bcm_classify_addr_size(tuple->family), &tuple->src_ip.v6);
        NLA_PUT(nlmsg, CL_TUPLE_IP_V6_DST, bcm_classify_addr_size(tuple->family), &tuple->dst_ip.v6);
    }
    nla_nest_end(nlmsg, nest_ip);

    nest_proto = nla_nest_start(nlmsg, CL_TUPLE_PROTO);
    if (!nest_proto) return -1;

    NLA_PUT_U8(nlmsg, CL_TUPLE_PROTO_NUM, tuple->proto);
    NLA_PUT_U16(nlmsg, CL_TUPLE_PROTO_SRC_PORT, htons(tuple->src_port));
    NLA_PUT_U16(nlmsg, CL_TUPLE_PROTO_DST_PORT, htons(tuple->dst_port));
    nla_nest_end(nlmsg, nest_proto);

    nla_nest_end(nlmsg, nest_tuple);
    return 0;

nla_put_failure:
    return -1;
}

int bcm_classify_send_traffic_class(bcm_classify_handle handle, struct bcm_classify_tuple *tuple, struct bcm_classify_cdata *cdata)
{
    struct bcm_classify_sender_ctx *ctx = (struct bcm_classify_sender_ctx *)handle;
    struct nl_msg *nlmsg;
    struct nlattr *nest;
    int ret;

    ret = _bcm_classify_sender_ready(ctx, BCM_CLASSIFY_GRP_TRAFFIC);
    if (ret)
        return ret;

    nlmsg = nlmsg_alloc();
    if (!nlmsg) return -ENOMEM;

    if (!genlmsg_put(nlmsg, NL_AUTO_PORT, NL_AUTO_SEQ, ctx->family_id, 0, 0, CL_CMD_CLASS_NEW, BCM_CLASSIFY_GENL_VERSION))
        goto out_error;

    nest = nla_nest_start(nlmsg, CL_ATTR_TRAFFIC_CLASS);
    if (!nest) goto out_error;

    if (_put_tuple(nlmsg, tuple) < 0) goto out_error;
    if (_put_cdata(nlmsg, CL_TRAFFIC_CLASSIFIER_DATA, cdata) < 0) goto out_error;

    nla_nest_end(nlmsg, nest);

    ret = _bcm_classify_sender_send(ctx, nlmsg, BCM_CLASSIFY_GRP_TRAFFIC);
    nlmsg_free(nlmsg);
    return ret;

out_error:
    nlmsg_free(nlmsg);
    return -1;
}

int bcm_classify_send_dev_class(bcm_classify_handle handle, struct bcm_classify_dev *dev, struct bcm_classify_cdata *cdata)
{
    struct bcm_classify_sender_ctx *ctx = (struct bcm_classify_sender_ctx *)handle;
    struct nl_msg *nlmsg;
    struct nlattr *nest;
    struct nlattr *nest_addrs;
    struct nlattr *nest_addr_elem;
    size_t i;
    int ret;

    ret = _bcm_classify_sender_ready(ctx, BCM_CLASSIFY_GRP_DEVICE);
    if (ret)
        return ret;

    nlmsg = nlmsg_alloc();
    if (!nlmsg) return -ENOMEM;

    if (!genlmsg_put(nlmsg, NL_AUTO_PORT, NL_AUTO_SEQ, ctx->family_id, 0, 0, CL_CMD_CLASS_NEW, BCM_CLASSIFY_GENL_VERSION))
        goto out_error;

    nest = nla_nest_start(nlmsg, CL_ATTR_DEV_CLASS);
    if (!nest) goto out_error;

    if (dev->device_id)
        NLA_PUT_U64(nlmsg, CL_DEV_DEVICE_ID, *dev->device_id);
    if (dev->mac)
        NLA_PUT(nlmsg, CL_DEV_MAC, 6, dev->mac);

    if (dev->addrs && dev->num_addrs > 0) {
        nest_addrs = nla_nest_start(nlmsg, CL_DEV_ADDRS);
        if (!nest_addrs) goto out_error;

        for (i = 0; i < dev->num_addrs; i++) {
            nest_addr_elem = nla_nest_start(nlmsg, i + 1);
            if (!nest_addr_elem) goto out_error;

            NLA_PUT_U8(nlmsg, CL_DEV_ADDR_FAMILY, dev->addrs[i].family);
            if (dev->addrs[i].family == AF_INET) {
                NLA_PUT(nlmsg, CL_DEV_ADDR_V4, 4, &dev->addrs[i].ip.v4);
            } else {
                NLA_PUT(nlmsg, CL_DEV_ADDR_V6, 16, &dev->addrs[i].ip.v6);
            }
            nla_nest_end(nlmsg, nest_addr_elem);
        }
        nla_nest_end(nlmsg, nest_addrs);
    }

    if (_put_cdata(nlmsg, CL_DEV_CLASSIFIER_DATA, cdata) < 0) goto out_error;

    nla_nest_end(nlmsg, nest);

    ret = _bcm_classify_sender_send(ctx, nlmsg, BCM_CLASSIFY_GRP_DEVICE);
    nlmsg_free(nlmsg);
    return ret;

nla_put_failure:
out_error:
    nlmsg_free(nlmsg);
    return -1;
}

int bcm_classify_send_db_entry(bcm_classify_handle handle, struct bcm_db_entry *entry)
{
    struct bcm_classify_sender_ctx *ctx = (struct bcm_classify_sender_ctx *)handle;
    struct nl_msg *nlmsg;
    struct nlattr *nest;
    int ret;

    ret = _bcm_classify_sender_ready(ctx, BCM_CLASSIFY_GRP_DB);
    if (ret)
        return ret;

    nlmsg = nlmsg_alloc();
    if (!nlmsg) return -ENOMEM;

    if (!genlmsg_put(nlmsg, NL_AUTO_PORT, NL_AUTO_SEQ, ctx->family_id, 0, 0, CL_CMD_DB_NEW, BCM_CLASSIFY_GENL_VERSION))
        goto out_error;

    nest = nla_nest_start(nlmsg, CL_ATTR_DB_ENTRY);
    if (!nest) goto out_error;

    if (entry->classifier)
        NLA_PUT_STRING(nlmsg, CL_DB_CLASSIFIER, entry->classifier);
    NLA_PUT_U16(nlmsg, CL_DB_TYPE, entry->type);
    NLA_PUT_U32(nlmsg, CL_DB_ID, entry->id);
    if (entry->name)
        NLA_PUT_STRING(nlmsg, CL_DB_NAME, entry->name);

    nla_nest_end(nlmsg, nest);

    ret = _bcm_classify_sender_send(ctx, nlmsg, BCM_CLASSIFY_GRP_DB);
    nlmsg_free(nlmsg);
    return ret;

nla_put_failure:
out_error:
    nlmsg_free(nlmsg);
    return -1;
}
