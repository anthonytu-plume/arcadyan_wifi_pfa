/*
 * WBD HLD library file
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
 * $Id: wbd_hld_control.h 821275 2023-02-07 05:38:38Z $
 */

/* The HLD could be sent by the controller or by the agent running on the device. Select who should
 * send the HLD. For repeaters, since no controller is running, the sender must be WBD_HLD_AGENT.
 * For root AP, it could be either of the two
 */
typedef enum wbd_hld_sender {
	WBD_HLD_CONTROLLER = 1,
	WBD_HLD_AGENT
} wbd_hld_sender_t;

/* The HLD could be Received by the controller or by the agent running on the device. Select who should
 * Receive the HLD. For repeaters, since no controller is running, the receiver must be WBD_HLD_RCV_AGENT.
 * For root AP, it could be either of the two
 */
typedef enum wbd_hld_receiver {
	WBD_HLD_RCV_CONTROLLER = 1,
	WBD_HLD_RCV_AGENT
} wbd_hld_receiver_t;

#define HLD_INVALID_SOCKET	-1
/* WARNING: These could need to be changed on other platforms */
typedef unsigned char uint8;		// Provides an 8-bits unsigned integer
typedef unsigned short uint16;		// Provides a 16-bits unsigned integer
typedef unsigned int uint32;		// Provides a 32-bits unsigned integer

/* IEEE1905 header length : Ethernet frame Header (14 octets) + 1905.1 CMDU header (8 octets) */
#define IEEE1905_HEADER_LEN	22u

/*
 * Initialize the server socket with wbd application for receiving HLD and create
 * socket file descriptor (sockfd)
 *
 * @param port - socket port no of HLE to receive the HLD
 * @param return - socketfd on success, -1 on failure
 */
int hld_recv_server_init(uint16 port);

/*
 * Receive HLD from WBD on the port. This function checks the port for HLD to be read and returns
 * the HLD and ieee1905 header. If there is no HLD to be read, function returns immediately.
 * Application planning to receive HLD from wbd should keep calling this funtion to get the HLD.
 * It is the responsibility of the caller to free the HLD payload buffer after use.
 *
 * @param sockfd - File descriptor for server socket to receive the HLD. This is the sockfd which
 *	is returned from hld_recv_server_init().
 * @param out_payload - HLD payload received from other MAP entity. Memory for the payload is
 *	allocated by the library itself. Caller has to free the payload after use.
 * @param out_payload_len - Length of the received HLD payload.
 * @param out_src_al_mac_str - ALMAC address of the MAP entity who sent the HLD.
 * @param out_protocol - Higher Layer Protocol field of the received HLD.
 * @param out_ieee1905_header - Complete Ethernet frame header (14 octets) + 1905.1 CMDU header
 *	(8 octets). This memory should be allocated by the caller before calling this function,
 *	and MUST be at least IEEE1905_HEADER_LEN bytes; the library rejects any received header
 *	longer than that instead of writing past the caller's buffer.
 * @param out_ieee1905_header_len - IEEE1905 header length. Typically 14 + 8 = 22
 * @param return -  0 on success, -1 on failure.
 */
int hle_recv_hld(int sockfd, unsigned char **out_payload, unsigned int *out_payload_len,
	unsigned char *out_src_al_mac_str, unsigned char *out_protocol,
	unsigned char *out_ieee1905_header, unsigned int *out_ieee1905_header_len);

/*
 * Send HLD to a another MAP entity in the network
 * @param sender - Who should send the HLD. The HLD could be sent by the controller or the agent
 *	running on the device. Select who should send the HLD. For repeaters, since no controller
 *	is running, the sender must be WBD_HLD_AGENT. For root AP, it could be WBD_HLD_CONTROLLER
 *	or WBD_HLD_AGENT. type : wbd_hld_sender_t
 * @param in_dst_al_mac_str - ALMAC address of the destination MAP entity. This could be the ALMAC
 *	of the controller or another agent. ALMAC should be in string format.
 *	Ex : "00:10:20:33:44:55"
 * @param in_protocol - Higher Layer Protocol of HLD
 * @param in_payload - HLD payload to be sent
 * @param in_payload_length - Length of HLD payload
 * @param return - 0 on success, -1 on failure
 */
int hle_send_hld(wbd_hld_sender_t sender, char *in_dst_al_mac_str, unsigned char in_protocol,
	unsigned char *in_payload, unsigned int in_payload_length);

/* Registered the received port and protocol for HLE
 * @param Receiver - Who should receive the HLD. The HLD could be receive by the controller or the agent
 *	running on the device. Select who should receive the HLD. For repeaters, since no controller
 *	is running, the receiver must be WBD_HLD_RCV_AGENT. For root AP, it could be WBD_HLD_RCV_CONTROLLER
 *	or WBD_HLD_RCV_AGENT. type : wbd_hld_receiver_t
 * @param port - Registered the recieved por fro HLE
 * @param protocol - Registered the received protocol for HLE
 * @param master - Who should receive the HLD . The HLD could be receive by the controller or agent.
 * @param retrun - 0 on success, -1 on failure.
 */
int hle_register_protocol_recv(wbd_hld_receiver_t receiver, uint16 port, uint8 protocol);
