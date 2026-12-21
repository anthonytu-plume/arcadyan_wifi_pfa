/*
 *  wlnl_api: Broadcom Wifi test app program for NL80211
 *
 *  Copyright 2026 Broadcom
 *
 *  This program is the proprietary software of Broadcom and/or
 *  its licensors, and may only be used, duplicated, modified or distributed
 *  pursuant to the terms and conditions of a separate, written license
 *  agreement executed between you and Broadcom (an "Authorized License").
 *  Except as set forth in an Authorized License, Broadcom grants no license
 *  (express or implied), right to use, or waiver of any kind with respect to
 *  the Software, and Broadcom expressly reserves all rights in and to the
 *  Software and all intellectual property rights therein.  IF YOU HAVE NO
 *  AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 *  WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 *  THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *  constitutes the valuable trade secrets of Broadcom, and you shall use
 *  all reasonable efforts to protect the confidentiality thereof, and to
 *  use this information only in connection with your use of Broadcom
 *  integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 *  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 *  REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 *  OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 *  DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 *  NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 *  ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 *  CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 *  OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 *  BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 *  SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 *  IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 *  ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 *  OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 *  NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *  <<Broadcom-WL-IPTag/Proprietary:>>
 *
 *  $Id $
 */
#define _GNU_SOURCE	/* for strcasestr, etc. */

#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>

#include <linux/nl80211.h>
#include <net/if.h>
#include <ethernet.h>

/* libnl header files */
#include <netlink/netlink.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/family.h>
#include <netlink/genl/ctrl.h>

/* Leverage sys/src/dhd/exe/dhdu_nl80211.h */
#include "brcm_nl80211.h"
#include "dhdioctl.h"
#include "wlutils.h"
#include "dhdu_nl80211.h"

/* RDK Netlink HAL */
#include "rdk_nl80211_hal.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)		(sizeof(x) / sizeof((x)[0]))
#endif /* ARRAY_SIZE */

#define MAX_BUF_SIZE		(2048)

#ifdef DHDU_NL80211_H_
#define wl_netlink_info		dhd_netlink_info
#endif /* DHDU_NL80211_H_ */

typedef struct wl_netlink_info	nl80211_info_t;
static nl80211_info_t nli = { };

struct nl_msg *
nl80211_msg_alloc(int nl_id, int ifidx, int flags, uint8_t cmd)
{
	struct nl_msg *msg = nlmsg_alloc();

	if (msg == NULL)
		return NULL;

	if (genlmsg_put(msg, 0, 0, nl_id, 0, flags, cmd, 0) == NULL) {
		nlmsg_free(msg);
		return NULL;
	}

	nla_put_u32(msg, NL80211_ATTR_IFINDEX, ifidx);
	return msg;
}

struct nl_msg *
nl80211_vendor_cmd_msg_get(int nl_id, int ifidx, int flags,
    uint32_t oui, uint32_t subcmd)
{
	struct nl_msg *msg = nl80211_msg_alloc(nl_id, ifidx, flags, NL80211_CMD_VENDOR);

	if (msg == NULL) {
		printf("%s@%d: create vendor command msg failed.\n", __FUNCTION__, __LINE__);
		return NULL;
	}

	NLA_PUT_U32(msg, NL80211_ATTR_VENDOR_ID, oui);
	NLA_PUT_U32(msg, NL80211_ATTR_VENDOR_SUBCMD, subcmd);

	return msg;

nla_put_failure:
	nlmsg_free(msg);
	return NULL;
}

static int
wlnl_error_handler(struct sockaddr_nl * nla, struct nlmsgerr *err, void *arg)
{
	struct nl_prv_data *prv = arg;
	UNUSED_PARAMETER(nla);

	fprintf(stderr, "%s: prv(%p): err=%d data=%p\n", __FUNCTION__, prv, err->error, prv->data);
	if (err->error) {
		prv->err = err->error;
		return NL_STOP;
	}
	return NL_SKIP;
}

static int
wlnl_finish_handler(struct nl_msg *msg, void *arg)
{
#ifdef BCMDBG
	struct nl_prv_data *prv = arg;

	fprintf(stderr, "%s: prv(%p): err=%d data=%p, msg=%p\n",
		__FUNCTION__, prv, prv->err, prv->data, msg);
#else
	UNUSED_PARAMETER(msg);
	UNUSED_PARAMETER(arg);
#endif /* BCMDBG */
	return NL_SKIP;
}

static int
wlnl_ack_handler(struct nl_msg *msg, void *arg)
{
	struct nl_prv_data *prv = arg;

#ifdef BCMDBG
	fprintf(stderr, "%s: prv(%p) err=%d prv->data=%p, msg=%p\n",
		__FUNCTION__, prv, prv->err, prv->data, msg);
#else
	UNUSED_PARAMETER(msg);
#endif /* BCMDBG */
	prv->err = 0;
	return NL_STOP;
}

static int
wlnl_valid_handler(struct nl_msg *msg, void *arg)
{
#ifdef BCMDBG
	struct genlmsghdr *gnlh = nlmsg_data(nlmsg_hdr(msg));
	struct nl_prv_data *prv = arg;

	fprintf(stderr, "%s: called prv=%p prv->data=%p msg=%p\n",
		__FUNCTION__, prv, prv->data, msg);
#else
	UNUSED_PARAMETER(msg);
	UNUSED_PARAMETER(arg);
#endif /* BCMDBG */
	return NL_SKIP;
}

int
wlnl_send_and_recv(struct wl_netlink_info *wl_nli, struct nl_msg *msg)
{
	struct nl_prv_data prv_dat;
	int err = nl_send_auto(wl_nli->nl, msg);

	if (err < 0) {
		prv_dat.err = -EFAULT;
		goto out;
	}

	prv_dat.err = 1;
	prv_dat.nlioc = NULL;
	prv_dat.data = msg;
	prv_dat.len = nlmsg_datalen(nlmsg_hdr(msg));
	nl_cb_err(wl_nli->cb, NL_CB_CUSTOM, wlnl_error_handler, &prv_dat);
	nl_cb_set(wl_nli->cb, NL_CB_ACK, NL_CB_CUSTOM, wlnl_ack_handler, &prv_dat);
	nl_cb_set(wl_nli->cb, NL_CB_FINISH, NL_CB_CUSTOM, wlnl_finish_handler, &prv_dat);
	nl_cb_set(wl_nli->cb, NL_CB_VALID, NL_CB_CUSTOM, wlnl_valid_handler, &prv_dat);
	while (prv_dat.err > 0)
		nl_recvmsgs(wl_nli->nl, wl_nli->cb);
out:
	nlmsg_free(msg);
	return prv_dat.err;
}

int
wlnl_sock_connect(struct wl_netlink_info *wl_nli)
{
	wl_nli->nl = nl_socket_alloc();
	if (wl_nli->nl == NULL)
		return -1;

	if (genl_connect(wl_nli->nl) < 0) {
		fprintf(stderr, "netlink connection failed\n");
		goto err;
	}

	wl_nli->nl_id = genl_ctrl_resolve(wl_nli->nl, "nl80211");
	if (wl_nli->nl_id < 0) {
		fprintf(stderr, "'nl80211' netlink not found\n");
		goto err;
	}

	wl_nli->cb = nl_cb_alloc(NL_CB_DEFAULT);
	if (wl_nli->cb == NULL)
		goto err;

	nl_socket_set_cb(wl_nli->nl, wl_nli->cb);
	return 0;

err:
	nl_cb_put(wl_nli->cb);
	nl_socket_free(wl_nli->nl);
	fprintf(stderr, "nl80211 connection failed\n");
	return -1;
}

void
wlnl_sock_disconnect(struct wl_netlink_info *wl_nli)
{
	nl_cb_put(wl_nli->cb);
	nl_socket_free(wl_nli->nl);
}

/*
 *  RDK_VENDOR_NL80211_SUBCMD_SET_MLD
 */
static struct nl_msg *
comcast_mld_msg(int nl_id, int ifindex, int enable, int mld_unit, int link_id, char *mld_addr,
	int apply)
{
	struct nl_msg *msg;
	struct nlattr *params;
	int ret, attrtype = NL80211_ATTR_VENDOR_DATA;
	uint8_t mld_val = 0;

	if (link_id >= RDK_VENDOR_MAX_NUM_MLD_LINKS) {
		fprintf(stderr, "%s@%d: Invalid mld_link_id: %d\n",
			__FUNCTION__, __LINE__, link_id);
		return NULL;
	}

	if (mld_unit >= RDK_VENDOR_MAX_NUM_MLD_UNIT) {
		fprintf(stderr, "%s@%d: Invalid mld_unit: %u\n", __FUNCTION__, __LINE__, mld_unit);
		return NULL;
	}

	msg = nl80211_vendor_cmd_msg_get(nl_id, ifindex, 0,
		OUI_COMCAST, RDK_VENDOR_NL80211_SUBCMD_SET_MLD);
	if (msg == NULL) {
		fprintf(stderr, "%s@%d: failed to create NL message\n", __FUNCTION__, __LINE__);
		return NULL;
	}

#ifndef nla_nest_start
	attrtype |= NLA_F_NESTED;
#endif /* nla_nest_start */
	if ((params = nla_nest_start(msg, attrtype)) == NULL) {
		fprintf(stderr, "%s@%d: failed to put NL80211_ATTR_VENDOR_DATA\n",
			__FUNCTION__, __LINE__);
		nlmsg_free(msg);
		return NULL;
	}
	if (nla_put_u8(msg, RDK_VENDOR_ATTR_MLD_ENABLE, enable)) {
		fprintf(stderr, "%s@%d: failed to put RDK_VENDOR_ATTR_MLD_ENABLE\n",
			__FUNCTION__, __LINE__);
		nlmsg_free(msg);
		return NULL;
	}
	if (enable) {
		if (nla_put_u8(msg, RDK_VENDOR_ATTR_MLD_UNIT, mld_unit)) {
			fprintf(stderr, "%s@%d: failed to put RDK_VENDOR_ATTR_MLD_UNIT\n",
				__FUNCTION__, __LINE__);
			nlmsg_free(msg);
			return NULL;
		}
		if (nla_put_u8(msg, RDK_VENDOR_ATTR_MLD_LINK_ID, link_id)) {
			fprintf(stderr, "%s@%d: failed to put RDK_VENDOR_ATTR_MLD_LINK_ID\n",
				__FUNCTION__, __LINE__);
			nlmsg_free(msg);
			return NULL;
		}

		if (mld_addr && nla_put(msg, RDK_VENDOR_ATTR_MLD_MAC, ETHER_ADDR_LEN, mld_addr)) {
			/* Allow NULL addr to reset previously configured mld_mac in rdk_nlhal */
			fprintf(stderr, "%s@%d: failed to put RDK_VENDOR_ATTR_MLD_MAC\n",
				__FUNCTION__, __LINE__);
			nlmsg_free(msg);
			return NULL;
		}
	}
	if (nla_put_u8(msg, RDK_VENDOR_ATTR_MLD_CONFIG_APPLY, apply)) {
		fprintf(stderr, "%s@%d: failed to put RDK_VENDOR_ATTR_MLD_CONFIG_APPLY\n",
			__FUNCTION__, __LINE__);
		nlmsg_free(msg);
		return NULL;
	}
	nla_nest_end(msg, params);

	return msg;
}

static int
do_comcast_set_mld(int argc, char **argv)
{
	struct nl_msg *msg;
	int err = 0;
	int mld_enable = 0, mld_unit = -1, apply = 0, set_mac = 0;
	char mld_mac[ETHER_ADDR_LEN] = { };

	if (argc < 0) {
		/* Print the help info of this command */
		printf("<mld_enable {0|1}> <mld_unit {0~7}> [mld_mac] [apply {0|1}]\n");
		printf("\t[mld_mac] and [apply] are optional\n");
		printf("\tE.g. SET_MLD 1 2 00:11:22:33:44:55\n\n");
		return 0;
	}
	if (argc < 2 || argv == NULL) {
		printf("Missing arguments...\n");
		return -1;
	}

	err = (sscanf(argv[0], "%d", &mld_enable) != 1 ||
		sscanf(argv[1], "%d", &mld_unit) != 1);
	if (!err)
		err = (mld_unit < -1 || mld_unit > 7);
	if (!err && (argc > 2) && argv[2]) {
		set_mac = (sscanf(argv[2], "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
			&mld_mac[0], &mld_mac[1], &mld_mac[2],
			&mld_mac[3], &mld_mac[4], &mld_mac[5]) == 6);
		if (set_mac == 0) {
			/* arg[2] is not mld_mac, try parse it as apply */
			err = (sscanf(argv[2], "%d", &apply) != 1);
		}
	}
	if (!err && (argc > 3) && argv[3]) {
		err = (sscanf(argv[3], "%d", &apply) != 1);
	}
	if (err)
		return -2;

	msg = comcast_mld_msg(nli.nl_id, nli.ifidx, (mld_enable ? 1 : 0), mld_unit, -1,
		(set_mac ? mld_mac : NULL), (apply ? 1 : 0));
	if (msg == NULL)
		return -3;

	err = wlnl_send_and_recv(&nli, msg);
	return err;
}

/* NL80211_CMD_VENDOR support */
typedef struct vndr_cmd_s {
	int	oui;
	char	*name;
	int	cmd;
	int	(*do_cmd)(int argc, char **argv);
}	vndr_cmd_t;

/* Add Vendor OUI and subcmd here with the corresponding do_cmd function */
#define VNDR_CMD(O, C, D) { .oui = (O), .name = (#C), .cmd = (C), .do_cmd = (D), }
static vndr_cmd_t _vndr_cmd[] = {
	VNDR_CMD(OUI_COMCAST, RDK_VENDOR_NL80211_SUBCMD_SET_MLD, do_comcast_set_mld),
};

static int
do_vendor(int argc, char **argv)
{
	int i, oui, err = 0;
	char OUI[3], *format, *match;

	if (argc <= 0) {
		/* If argc < 0, dump the help of this command */
		for (i = 0; i < ARRAY_SIZE(_vndr_cmd); i++) {
			OUI[0] = (_vndr_cmd[i].oui >> 16) & 0xff;
			OUI[1] = (_vndr_cmd[i].oui >> 8) & 0xff;
			OUI[2] = _vndr_cmd[i].oui & 0xff;
			printf("<oui> <subcmd> ...\n");
			printf("\tE.g. %02X%02X%02X %s ", OUI[0], OUI[1], OUI[2],
				_vndr_cmd[i].name);
			err = _vndr_cmd[i].do_cmd(-1, NULL);
		}
		return 0;
	}

	/* Four OUI formats supported: 00:10:18, 00-10-18, 0x001018, 001018 */
	if (strchr(argv[0], ':')) {
		format = "%02hhx:%02hhx:%02hhx";
	} else if (strchr(argv[0], '-')) {
		format = "%02hhx-%02hhx-%02hhx";
	} else if (strncmp(argv[0], "0x", 2) == 0) {
		format = "0x%02hhx%02hhx%02hhx";
	} else {
		format = "%02hhx%02hhx%02hhx";
	}
	if (sscanf(argv[0], format, &OUI[0], &OUI[1], &OUI[2]) != 3) {
		fprintf(stderr, "Incorect OUI %s format %s!\n", argv[0], format);
		return -1;
	}

	oui = (OUI[0] << 16) | (OUI[1] << 8) | OUI[2];
	for (i = 0; i < ARRAY_SIZE(_vndr_cmd); i++) {
		if (_vndr_cmd[i].oui != oui)
			continue;

		/* Ignore the prefix like RDK_VENDOR_NL80211_SUBCMD_ for loosely match */
		match = strcasestr(_vndr_cmd[i].name, argv[1]);
		if (match == NULL)
			continue;
		if (strcasecmp(match, argv[1]) == 0)
			break;

	}
	if (i >= ARRAY_SIZE(_vndr_cmd)) {
		fprintf(stderr, "Vendor oui %s or command %s not found!\n", argv[0], argv[1]);
		return -1;
	}

	if (_vndr_cmd[i].do_cmd)
		err = _vndr_cmd[i].do_cmd(argc - 2, argv + 2);
	else
		fprintf(stderr, "Do nothing for %s!\n", _vndr_cmd[i].name);

	return err;
}

/*
 *  NL80211_CMD support
 */
typedef struct nl_cmd_s {
	char	*name;		/* The "NL80211_CMD_ABC" string */
	int	cmd;		/* The actual NL80211_CMD_ABC enum in netlink.h */
	int	(*do_cmd)(int argc, char **argv);	/* Parse & execute function */
}	nl_cmd_t;

/* Add NL80211_CMD_ here with the corresponding do_cmd function */
#define NL_CMD(C, D)	{ .name = #C, .cmd = (C), .do_cmd = (D), }
static nl_cmd_t _nl_cmd[] = {
	NL_CMD(NL80211_CMD_VENDOR, do_vendor),
};

void
usage(int argc, char **argv)
{
	printf("Broadcom Wifi NL80211 test program.\n");
	printf("%s <dev> <cmd> [attr_val1] [attr_val2]...\n", argv[0]);
	printf("%s --dump\n", argv[0]);
}

int main(int argc, char **argv)
{
	int i, ret;
	char *match;

	if (argc < 2 || argv[1] == NULL || strcmp(argv[1], "-h") == 0) {
		usage(argc, argv);
		exit(0);
	}

	if (strcmp(argv[1], "--dump") == 0 || argv[2] == NULL) {
		for (i = 0; i < ARRAY_SIZE(_nl_cmd); i++) {
			printf("%s ", _nl_cmd[i].name);
			ret = _nl_cmd[i].do_cmd(-1, NULL);
		}
		exit(0);
	}

	for (i = 0; i < ARRAY_SIZE(_nl_cmd); i++) {
		/* Ignore the prefix like NL80211_CMD_ for loosely match */
		match = strcasestr(_nl_cmd[i].name, argv[2]);
		if (match == NULL)
			continue;
		if (strcasecmp(match, argv[2]) == 0)
			break;
	}
	if (i >= ARRAY_SIZE(_nl_cmd)) {
		fprintf(stderr, "Command %s not found!\n", argv[2]);
		exit(0);
	}

	nli.ifidx = if_nametoindex(argv[1]);
	if (nli.ifidx == 0) {
		fprintf(stderr, "dev %s not found\n", argv[1]);
		return -1;
	}

	if (wlnl_sock_connect(&nli) < 0) {
		fprintf(stderr, "wlnl_sock_connect() failed\n");
		return -1;
	}

	if (_nl_cmd[i].do_cmd)
		ret = _nl_cmd[i].do_cmd(argc - 3, argv + 3);
	else
		fprintf(stderr, "Do nothing for %s!\n", _nl_cmd[i].name);

	wlnl_sock_disconnect(&nli);

	if (ret)
		fprintf(stderr, "%s: ret %d\n", argv[0], ret);
	return ret;
}
