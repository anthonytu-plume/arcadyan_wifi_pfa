/*
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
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
 */
#ifndef _UAPI_LINUX_BCM_CLASSIFY_H
#define _UAPI_LINUX_BCM_CLASSIFY_H

enum cl_cmd {
	CL_CMD_UNSPEC,
	CL_CMD_CLASS_NEW,
	CL_CMD_CLASS_GET,
	CL_CMD_DB_NEW,
	CL_CMD_DB_GET,
};

enum cl_attr {
	CL_ATTR_UNSPEC,
	CL_ATTR_TRAFFIC_CLASS,
	CL_ATTR_DEV_CLASS,
	CL_ATTR_DB_ENTRY,
	__CL_ATTR_MAX
};
#define CL_ATTR_MAX (__CL_ATTR_MAX - 1)

enum cl_traffic_attr {
	CL_TRAFFIC_UNSPEC,
	CL_TRAFFIC_TUPLE,
	CL_TRAFFIC_CLASSIFIER_DATA,
	__CL_TRAFFIC_MAX
};
#define CL_TRAFFIC_MAX (__CL_TRAFFIC_MAX - 1)

enum cl_tuple_attr {
	CL_TUPLE_UNSPEC,
	CL_TUPLE_IP,
	CL_TUPLE_PROTO,
	__CL_TUPLE_MAX
};
#define CL_TUPLE_MAX (__CL_TUPLE_MAX - 1)

enum cl_tuple_ip_attr {
	CL_TUPLE_IP_UNSPEC,
	CL_TUPLE_IP_V4_SRC,
	CL_TUPLE_IP_V4_DST,
	CL_TUPLE_IP_V6_SRC,
	CL_TUPLE_IP_V6_DST,
	__CL_TUPLE_IP_MAX
};
#define CL_TUPLE_IP_MAX (__CL_TUPLE_IP_MAX - 1)

enum cl_tuple_proto_attr {
	CL_TUPLE_PROTO_UNSPEC,
	CL_TUPLE_PROTO_NUM,
	CL_TUPLE_PROTO_SRC_PORT,
	CL_TUPLE_PROTO_DST_PORT,
	__CL_TUPLE_PROTO_MAX
};
#define CL_TUPLE_PROTO_MAX (__CL_TUPLE_PROTO_MAX - 1)

enum cl_dev_attr {
	CL_DEV_UNSPEC,
	CL_DEV_DEVICE_ID,
	CL_DEV_MAC,
	CL_DEV_ADDRS,
	CL_DEV_CLASSIFIER_DATA,
	__CL_DEV_MAX
};
#define CL_DEV_MAX (__CL_DEV_MAX - 1)

enum cl_dev_addr_attr {
	CL_DEV_ADDR_UNSPEC,
	CL_DEV_ADDR_FAMILY,
	CL_DEV_ADDR_V4,
	CL_DEV_ADDR_V6,
	__CL_DEV_ADDR_MAX
};
#define CL_DEV_ADDR_MAX (__CL_DEV_ADDR_MAX - 1)

enum cl_cdata_attr {
	CL_CDATA_UNSPEC,
	CL_CDATA_NAME,
	CL_CDATA_PAYLOAD,
	__CL_CDATA_MAX
};
#define CL_CDATA_MAX (__CL_CDATA_MAX - 1)

enum cl_db_attr {
	CL_DB_UNSPEC,
	CL_DB_CLASSIFIER,
	CL_DB_TYPE,
	CL_DB_ID,
	CL_DB_NAME,
	__CL_DB_MAX
};
#define CL_DB_MAX (__CL_DB_MAX - 1)

#endif /* _UAPI_LINUX_BCM_CLASSIFY_H */
