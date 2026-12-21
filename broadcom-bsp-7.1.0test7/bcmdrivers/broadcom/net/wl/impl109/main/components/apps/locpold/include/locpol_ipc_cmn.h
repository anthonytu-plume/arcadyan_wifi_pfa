/*
 * LOCPOL common IPC structures definition.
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
 * $Id$
 */

#ifndef __LOCPOL_IPC_CMN_H__
#define __LOCPOL_IPC_CMN_H__

/**
 * @file
 * @brief Common IPC structure definitions.
 *
 * This module defines the shared structures between locpold,
 * mobile application daemon and afc client daemon.
 */

#include <typedefs.h>
#include <locpol_types.h>

#define LOCPOL_IPC_OS_VER 64u
#define LOCPOL_IPC_PHONE_MODEL 64u

/**
 * @brief IPC message types.
 *
 * msg_type is a 16 bit field with upper nibble classifying the direction and type of
 * MSG as shown in the enumeration below.
 */
typedef enum locpold_msg_type {
	MSG_TYPE_REQ_AD_LD = 0x0000u,	/**< Command from afc client daemon to locpold. */
	MSG_TYPE_REQ_LD_MD = 0x1000u,	/**< Command from locpold to mobile app daemon  */

	MSG_TYPE_RESP_MD_LD = 0x2000u,	/**< Response from mobile app daemon to locpold */
	MSG_TYPE_RESP_LD_AD = 0x4000u,	/**< Response from locpold to afc client daemon  */

	MSG_TYPE_NOTIFY_LD = 0x8000u,
	MSG_TYPE_NOTIFY_MD = 0xA000u
} locpold_msg_type_t;

/**
 * @brief List of commands.
 *
 * msg_type is a 16 bit field with upper nibble classifying the direction and type of
 * MSG, remaining nibbles identify the actual commands as shown in below enumeration.
 */
typedef enum locpold_msg_req {
	CMD_LOC_REQ = 0x0000u	/**< Start location measurement */
} locpold_msg_req_t;

/**
 * @brief List of responses.
 *
 * msg_type is a 16 bit field with upper nibble classifying the direction and type of
 * MSG, remaining nibbles identify the actual responses as shown in below enumeration.
 *
 * In most cases the response number is same as the command number.
 */
typedef enum {
	RESP_LOC_REQ = CMD_LOC_REQ	/**< Location measurement response */
} msg_type_resp_t;

/**
 * @brief List of notifications.
 *
 * msg_type is a 16 bit field with upper nibble classifying the direction and type of
 * MSG, remaining nibbles identify the actual responses as shown in below enumeration.
 */
typedef enum locpold_msg_notif {
	NOTIF_LOC = CMD_LOC_REQ   /**< Location measurement */
} locpold_msg_notif_t;

/**
 * @brief Structure used by mobile clients to describe associated AP.
 */
typedef struct ap_info {
	uint8 valid;	/**< FALSE - Invalid / Unused entry */
			/**< TRUE - Content of this structure is used */

	uint8 bssid[6];	/**< BSSID of the associated AP */

	int16 rssi;	/**< AP's rssis as observed by mobile client */
} ap_info_t;

/**
 * @brief Structure describing the mobile client.
 */
typedef struct mobile_client {
	uint8 valid;	/**< FALSE - Invalid / Unused entry */
			/**< TRUE - Content of this structure is used */
	uint8 band;	/**< Clients operating band. Unused in loc request */

	int16 rssi;	/**< Client's rssi as observed by AP. Unused in loc request  */
	uint32 ip_addr;	/**< Client's IP address */

	char os_ver[LOCPOL_IPC_OS_VER];     /**< Client's operating system */
	char model[LOCPOL_IPC_PHONE_MODEL]; /**< Client's phone model */
} mobile_client_t;

/**
 * @brief Location measurement request structure.
 */
typedef struct location_req {
	uint16 timeout;		/**< Timeout is seconds. */
	uint16 use_cached;	/**< FALSE - Start a new measurement */
				/**< TRUE - Return cached location information */

	struct mobile_client client;	/**< Client to be used for measurement */
} location_req_t;

/**
 * @brief Message header used in request and response.
 */
typedef struct msg_hdr {
	uint16 msg_type;	/**< Message types */
				/**< @ref locpold_msg_type_t */
				/**< @ref locpold_msg_req_ad_ld_t */
				/**< @ref locpold_msg_req_ld_md_t */

	uint16 len;		/**< Length of the payload, excluding this header.  */
	uint32 seq_no;		/**< Incremented for each new @ref locpold_msg_type. */
	time_t timestamp;	/**< Time of message origin. */
	uint32 status;		/**< unused in commands, or request specific meaning. */
				/**< Response will have codes @ref err_codes_t. */
} msg_hdr_t;

/**
 * @brief Structure used to send commands between daemons.
 */
typedef struct ipc_req {
	msg_hdr_t hdr;	/**< Msg header @ref msh_hdr_t */

	/** Union of all request's payloads */
	union {
		location_req_t location_req;	/**< Location policy request payload */
	} req;
} ipc_req_t;

/**
 * @brief Enumeration for location types.
 */
typedef enum location_type {
	LOC_TYPE_ELLIPSE = 0u,	/**< Location as an elliptical uncertainty */
	LOC_TYPE_LIN_POL = 1u,	/**< Unused */
	LOC_TYPE_RAD_POL = 2u	/**< Unused */
} location_type_t;

/**
 * @brief Enumeration for altitude types.
 */
typedef enum altitude_type {
	ALTITUDE_TYPE_AGL   = 0u,
	ALTITUDE_TYPE_AMSL  = 1u,
	ALTITUDE_TYPE_WGS84 = 2u
} altitude_type_t;

/**
 * @brief Structure defining the location coordinate.
 */
typedef struct ellipse {
	double latitude;
	double longitude;

	double major_axis;		/**< Meters < 0 implies invalid lat/long */
	double minor_axis;		/**< Meters < 0 implies invalid lat/long */
	double orientation;		/**< Degrees */
	double altitude;		/**< Meters */
	uint32 altitude_type;
	double altitude_uncertainty;	/**< Meters < 0 implies invalid altitude */
} ellipse_t;

/**
 * @brief Structure defining source of location.
 */
typedef enum location_source {
	LOCATION_SRC_MOBILE = 0u, /**< Mobile device location */
	LOCATION_SRC_GNSS   = 1u, /**< GNSS location */
	LOCATION_SRC_MESH   = 2u  /**< Another device in mesh location */
} location_source_t;

/**
 * @brief Structure defining the location.
 */
typedef struct location {
	uint32 location_type;	/**< Location type @ref location_type_t */
	uint32 location_src;	/**< Where location came from @ref location_source_t */

	union {
		struct ellipse ellipse;	/**< Location as an elliptical uncertainty */
		// struct lin_pol lpol;	/**< Unused */
		// struct rad_pol rpol;	/**< Unused */
	} loc;
} location_t;

/**
 * @brief Location measurement response structure.
 */
typedef struct location_info {
	mobile_client_t mc_info; /**< Measuring client info. */
	time_t timestamp;	 /**< Measurement timestamp. */
	struct ap_info ap;	 /**< AP information to which the client is connected to */
	struct location loc;	 /**< Geo location information. */
} location_info_t;

/**
 * @brief Structure used to send responses between daemons.
 */
typedef struct ipc_resp {
	msg_hdr_t hdr;	/**< Msg header @ref msh_hdr_t */

	/** Union of all request's payloads */
	union {
		struct location_info location;
	} resp;
} ipc_resp_t;

#endif /* __LOCPOL_IPC_CMN_H__ */
