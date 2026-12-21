/*
 * wlhal unit test
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */

#include "bas_wlhalexe_common.h"

const char bas_wlhal_tag_request[] = "hal_request";
const char bas_wlhal_tag_response[] = "hal_response";
const char bas_wlhal_tag_return[] = "return_code";
const char bas_wlhal_tag_function[] = "function";
const char bas_wlhal_tag_group_id[] = "group_id";
const char bas_wlhal_tag_process_id[] = "process_id";
const char bas_wlhal_tag_request_id[] = "request_id";
const char bas_wlhal_tag_wlan_hwidx[] = "wlan_hwidx";
const char bas_wlhal_tag_wlan_iface[] = "wlan_iface";

static void
print_usage(void)
{
	printf(
	    "Usage: wlhalexe \n"
	    "  --help or -h for help\n"
	    "  -cmd  # hal command like register, bss_info, chanim_stats, escan, escan_results, sta_info\n"
	    );
}

int
main(int argc, char **argv)
{
	struct sockaddr_nl src_addr, dest_addr;
	struct nlmsghdr *nlh_rx = NULL, *nlh_tx = NULL;
	struct iovec iov_tx, iov_rx;
	int sock_fd = -1;
	struct msghdr msg_rx, msg_tx;
	void *hal_request = NULL;
	void *hal_response = NULL;
	int group = BAS_WLHAL_NETLINK_GROUP;
	int rc =  0;
	int node_offset = 0;
	int request_id = 1;
	int curarg = 1;
	int radio_unit = -1;
	char *hal_cmd = NULL;
	char *intf = NULL;
	char driver_name[IFNAMSIZ];
	unsigned nl_socket_id = 0;

	/*
	 *  read command line parameters
	 */
	while (curarg < argc) {
		if (!strcmp(argv[curarg], "-h") || !strcmp(argv[curarg], "--help")) {
			print_usage();
			return 0;
		} else if (!strcmp(argv[curarg], "-cmd") && argc > curarg + 1) {
			hal_cmd = argv[++curarg];
		} else if (!strcmp(argv[curarg], "-i") && argc > curarg + 1) {
			intf = argv[++curarg];
		} else {
			print_usage();
			return 1;
		}
		curarg++;
	}
	if (hal_cmd == NULL || intf == NULL) {
		print_usage();
		return 1;
	}
	rc = bas_wlhalexe_get_driver_name(intf, driver_name);
	if (rc < 0) {
		fprintf(stderr, "driver name not found for %s", intf);
		return -1;
	} else {
		fprintf(stderr, "driver name %s for %s", driver_name, intf);
	}

	radio_unit = bas_wlhalexe_radio_index(intf);
	if (radio_unit < 0) {
		printf("\n invalid radio unit %d:%s", radio_unit, intf);
		return -1;
	}

	if (!strcmp(driver_name, "wl")) {
		nl_socket_id = BAS_WLHAL_DHD_NETLINK;
	} else {
		nl_socket_id = BAS_WLHAL_NIC_NETLINK;
	}

	sock_fd = socket(AF_NETLINK, SOCK_RAW, nl_socket_id);
	if (sock_fd < 0)
		return -1;
	bzero(&src_addr, sizeof(src_addr));
	src_addr.nl_family = AF_NETLINK;
	src_addr.nl_pid = getpid();
	src_addr.nl_groups = 0;

	if (setsockopt(sock_fd, SOL_NETLINK, NETLINK_ADD_MEMBERSHIP, &group, sizeof(group)) < 0) {
		printf("setsockopt < 0\n");
		return -1;
	}

	rc = bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr));
	if (rc < 0) {
		printf("bind failed %d \n", rc);
		close(sock_fd);
		return -1;
	}

	nlh_tx = (struct nlmsghdr *)calloc(1, NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD));
	assert(nlh_tx);
	bzero(nlh_tx, NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD));
	hal_request = NLMSG_DATA(nlh_tx);

	nlh_rx = (struct nlmsghdr *)calloc(1, NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD));
	assert(nlh_rx);
	bzero(nlh_rx, NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD));

	rc = fdt_create_empty_tree(hal_request,
		NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD) - NLMSG_HDRLEN);
	assert(rc >= 0);
	node_offset = fdt_add_subnode(hal_request, 0, bas_wlhal_tag_request);
	rc = fdt_setprop_u32(hal_request, node_offset, bas_wlhal_tag_process_id, getpid());
	assert(rc >= 0);
	rc = fdt_setprop_u32(hal_request, node_offset, bas_wlhal_tag_group_id, BAS_WLHAL_NETLINK_GROUP);
	assert(rc >= 0);
	rc = fdt_setprop_u32(hal_request, node_offset, bas_wlhal_tag_request_id, request_id);
	assert(rc >= 0);
	rc = fdt_setprop_u32(hal_request, node_offset, bas_wlhal_tag_wlan_hwidx, radio_unit);
	assert(rc >= 0);
	rc = fdt_setprop_string(hal_request, node_offset, bas_wlhal_tag_wlan_iface, intf);
	assert(rc >= 0);
	rc = fdt_setprop_string(hal_request, node_offset, bas_wlhal_tag_function, hal_cmd);
	assert(rc >= 0);
	rc = fdt_pack(hal_request);
	assert(rc >= 0);

	nlh_tx->nlmsg_len = fdt_totalsize(hal_request) + NLMSG_HDRLEN;
	nlh_tx->nlmsg_pid = getpid();
	nlh_tx->nlmsg_flags = NLM_F_REQUEST;

	/* wlhal_common_socket_dump(hal_request,  nlh->nlmsg_len); */
	/* usleep(1000000); */
	bas_wlhalexe_common_dtb_dump(hal_request);

	bzero(&dest_addr, sizeof(dest_addr));
	dest_addr.nl_family = AF_NETLINK;
	dest_addr.nl_pid = 0;
	dest_addr.nl_groups = 0;

	bzero(&msg_tx, sizeof(msg_tx));
	iov_tx.iov_base = (void *)nlh_tx;
	iov_tx.iov_len = nlh_tx->nlmsg_len;
	msg_tx.msg_name = (void *)&dest_addr;
	msg_tx.msg_namelen = sizeof(dest_addr);
	msg_tx.msg_iov = &iov_tx;
	msg_tx.msg_iovlen = 1;

	rc = sendmsg(sock_fd, &msg_tx, 0);
	if (rc < 0) {
		printf("sendmsg  failed %d \n", rc);
	}

	bzero(&msg_rx, sizeof(msg_rx));
	iov_rx.iov_base = (void *)nlh_rx;
	iov_rx.iov_len = NLMSG_SPACE(BAS_WLHAL_MAX_NLMSG_PAYLOAD);
	msg_rx.msg_iov = &iov_rx;
	msg_rx.msg_iovlen = 1;

	rc = recvmsg(sock_fd, &msg_rx, 0);
	if (rc < 0) {
		printf("recvmsg  failed %d \n", rc);
	}

	hal_response = NLMSG_DATA(nlh_rx);
	bas_wlhalexe_common_dtb_dump(hal_response);

	close(sock_fd);
	free(nlh_rx);
	free(nlh_tx);
	return 0;
}
