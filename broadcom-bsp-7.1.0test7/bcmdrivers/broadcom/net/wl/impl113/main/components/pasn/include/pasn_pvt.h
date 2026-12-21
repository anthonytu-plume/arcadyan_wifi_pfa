/*
 * PASN authentication specific code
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
 * $Id: pasn_pvt.h 846954 2024-10-25 19:41:27Z $
 */
#ifndef _PASN_PVT_H_
#define _PASN_PVT_H_
/* PASN authentication status codes. */
/* Reserved from -8192 to -9215(1K). */
enum {
	/* Terminate PASN authentication if off channel. */
	WL_PASN_E_OFF_CHANNEL			= -8192,
	/* Terminate PASN authentication if infra attempt to join. */
	WL_PASN_E_JOIN_ATTEMPT			= -8193,
	/* Host requests to stop current session. */
	WL_PASN_E_STOP_ON_REQUEST		= -8194,
	/* Received PASN auth frame carries failure status code. */
	WL_PASN_E_AUTH_FAILURE			= -8195,
	/* Transmitted PASN auth frame is not acknowledged by peer. */
	WL_PASN_E_AUTH_NO_ACK			= -8196,
	/* Timeout waiting for PASN auth frame. */
	WL_PASN_E_AUTH_RX_TIMEOUT		= -8197,
	/* RSN element in PASN auth frame is invalid. */
	WL_PASN_E_AUTH_INVALID_RSNIE		= -8198,
	/* PMKID in PASN auth frame is not found. */
	WL_PASN_E_AUTH_PMKID_NOT_FOUND		= -8199,
	/* Base AKM in PASN parameters element is not supported. */
	WL_PASN_E_AUTH_BASE_AKM_NOT_SUPPORTED	= -8200,
	/* PASN AKM is not supported. */
	WL_PASN_E_AUTH_PASN_AKM_NOT_SUPPORTED	= -8201,
	/* Timeout waiting for wrapped data processing completion. */
	WL_PASN_E_AUTH_WRAPPED_DATA_TIMEOUT	= -8202,
	/* Wrapped data handler returns error. */
	WL_PASN_E_AUTH_WRAPPED_DATA_ERROR	= -8203,
	/* PASN authentication frame is not correctly constructed. */
	WL_PASN_E_AUTH_FRAME_CORRUPTED		= -8204,
	/* Retry time is exhausted. */
	WL_PASN_E_AUTH_RETRY_LIMIT_REACHED	= -8205,
	/* cookie carried by STA is invalid. */
	WL_PASN_E_AUTH_COOKIE_MISMATCH		= -8206,
	/* Invalid PASN state transition. */
	WL_PASN_E_SM_INVALID			= -8207,
	/* PASN state not found */
	WL_PASN_E_SM_NOTFOUND			= -8208,
	/* Finite cyclic group indicated in PASN parameters element is not supported. */
	WL_PASN_E_CRYPTO_UNSUPPORTED_GROUP	= -8209,
	/* Ephemeral public key in PASN parameters element is not valid. */
	WL_PASN_E_CRYPTO_INVALID_PUBLIC_KEY	= -8210,
	/* Generic cryto failure. */
	WL_PASN_E_CRYPTO_FAILURE		= -8211,
	/* PASN failed to generate DHss */
	WL_PASN_E_CRYPTO_DHSS_FAILURE		= -8212,
	/* Fail to get hash type. */
	WL_PASN_E_CRYPTO_HASH_TYPE_FAILURE	= -8213,
	/* PASN state is unexpected */
	WL_PASN_E_INVALID_STATE			= -8214,
	/* Unsolicited authentication frame */
	WL_PASN_E_AUTH_UNSOLICITED		= -8215,
	/* Not a valid scenario for transmission */
	WL_PASN_E_AUTH_TX_INVALID		= -8216,
	/* PASN session not found */
	WL_PASN_E_SESSION_NOTFOUND		= -8217,
	/* PASN session can't allocate SCB to install key */
	WL_PASN_E_NO_SCB			= -8218,
	/* Buffer provided to construct public key is too short */
	WL_PASN_E_AUTH_PK_BUFTOOSHORT		= -8219,
	/* Abandon the PASN session in progress if received non PASN auth frame from peer. */
	WL_PASN_E_AUTH_NON_PASN_RCVD		= -8220,
	/* Unexpected SAE msg from SAE module. */
	WL_PASN_E_SAE_UNEXPECTED_MSG		= -8221,
	/* SAE module rejects tunneled commit msg. */
	WL_PASN_E_SAE_COMMIT_REJECTED		= -8222,
	/* Receive deauthentication frame from peer. */
	WL_PASN_E_RX_DEAUTH			= -8223,
	/* PMKSA is not establisthed. */
	WL_PASN_E_AUTH_NO_PMKSA			= -8224,
	/* Terminate PASN authentication if Non-PASN authentication is successful. */
	WL_PASN_E_NON_PASN_AUTHENTICATED	= -8225,
	/* PTKSA is derived and installed. */
	WL_PASN_E_PTK_EXISTS			= -8226,
	/* The session is in progress */
	WL_PASN_E_SESSION_IN_PROGRESS		= -8227,
	/* cached PMK used in the session is expired */
	WL_PASN_E_AUTH_PMKSA_EXPIRED		= -8228,
	/* PTKSA installed is deleted by keymgmt */
	WL_PASN_E_AUTH_PTKSA_DELETED		= -8229,
	/* SA query timeout notification */
	WL_PASN_E_SA_QUERY_TIMEOUT		= -8230,
	/* PTKSA lifetime expired */
	WL_PASN_E_AUTH_PTKSA_EXPIRED		= -8231,
	/* Local to deauth peer. */
	WL_PASN_E_DEAUTH_PEER			= -8232
};

#define AMT_INDEX_INVALID       D11_RATE_LINK_MEM_IDX_INVALID
#define PASN_INVALID_SESSION_INDEX (-1)
#endif /* _PASN_PVT_H_ */
