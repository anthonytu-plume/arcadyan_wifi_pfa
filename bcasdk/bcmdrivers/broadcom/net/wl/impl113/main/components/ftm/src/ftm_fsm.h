/*
 * FTM fsm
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
 * $Id: ftm_fsm.h 866784 2026-01-23 18:36:24Z $
 */

/** @file
 * @brief API to FTM fsm
 */

#ifndef _FTM_FSM_H_
#define _FTM_FSM_H_

#include "ftm.h"

/* state machine events */
enum {
	FTM_FSM_SESSION_EVENT_NONE		= 0,	/**< not an event */
	FTM_FSM_SESSION_EVENT_CREATE		= 1,	/**< create a session */
	FTM_FSM_SESSION_EVENT_CONFIG		= 2,	/**< configure session */
	FTM_FSM_SESSION_EVENT_START		= 3,	/**< start session */
	FTM_FSM_SESSION_EVENT_READY		= 4,	/**< session is ready */
	FTM_FSM_SESSION_EVENT_BURST_START	= 5,	/**< start a burst */
	FTM_FSM_SESSION_EVENT_BURST_RESCHED	= 6,	/**< reschedule burst */
	FTM_FSM_SESSION_EVENT_BURST_DONE	= 7,	/**< current burst is done */
	FTM_FSM_SESSION_EVENT_STOP_DONE		= 8,	/**< session has ended */
	FTM_FSM_SESSION_EVENT_STOP		= 9,	/**< stop the session */
	FTM_FSM_SESSION_EVENT_RX_FTMR		= 10,	/**<rx ftm req */
	FTM_FSM_SESSION_EVENT_RX_FTM		= 11,	/**< rx ftm */
	FTM_FSM_SESSION_EVENT_RX_LMR		= 12,	/**< rx lmr */
	FTM_FSM_SESSION_EVENT_OFF_CHAN		= 13,	/**< off channel */
	FTM_FSM_SESSION_EVENT_NEXT_BURST	= 14,	/**< next burst */
	FTM_FSM_SESSION_EVENT_LAST_BURST	= 15,	/**< last burst of session */
	FTM_FSM_SESSION_EVENT_USER_WAIT		= 16,	/**< wait for user action */
	FTM_FSM_SESSION_EVENT_DELETE		= 17,	/**< delete the session */
	FTM_FSM_SESSION_EVENT_AUTO_START	= 18,	/**< Auto start session from ENDED state */

	/* add other events above this line */

	/* internal use */
	FTM_FSM_SESSION_EVENT_RESET		= 0xfffd, /**< reset the session */
	FTM_FSM_SESSION_EVENT_DESTROY		= 0xfffe, /**< destroy the session */
	FTM_FSM_SESSION_EVENT_INVALID		= 0xffff /**< invalid */
};

/** format of data for session events is as follows.
 *
 *    default	- data = NULL, data_len = 0
 *
 *    CONFIG	- fsm_fsm_config_info_t*, sizeof(fsm_fsm_config_info_t)
 *
 *    RX_FTMR	- ftm_proto_ftmr_ai_t*, sizeof(ftm_proto_ftmr_ai_t)
 *
 *    RX_FTM	- ftm_proto_ftm_ai_t*, sizeof(ftm_proto_ftm_ai_t)
 *
 *    RX_LMR	- ftm_proto_lmr_ai_t*, sizeof(ftm_proto_lmr_ai_t)
 */

/** @brief enum of configuration information type used by fsm.
 *
 * A session can be configured (or reconfigured) by diffrent means.'
 * By iovar from uer, by ista FTMR on the rsta, or
 * by the rsta FTM on ista after negotiation
 */

enum {
	FTM_FSM_SESSION_CONFIG_IOV	= 1, /**< config from iovar */
	FTM_FSM_SESSION_CONFIG_FTMR	= 2, /**< config rsta from ista FTMR */
	FTM_FSM_SESSION_CONFIG_FTM	= 3  /**< config ista from rsta FTM */
};

typedef uint8 ftm_fsm_session_config_type_t;

/** @brief Struture holding configuration information
 *
 *
 *
 */
struct ftm_fsm_session_config_info {
	ftm_fsm_session_config_type_t	type; /**< Type of config info (iovar, FTM, FTMR) */
	uint8				pad[3];
	union {
		struct {
			const wl_ftm_tlv_t	*tlvs;	  /**< iovar tlvs */
			uint16			tlvs_len; /**< tlvs length */
			uint8			pad2[2];
		} iov;
		struct {
			ftm_proto_ftmr_ai_t *ai; /**< ftmr frame */
		} ftmr;
		struct {
			ftm_proto_ftm_ai_t  *ai; /**< ftm frame */
		} ftm;
	} u;
};
typedef struct ftm_fsm_session_config_info ftm_fsm_session_config_info_t;

/* prototypes of external interface to fsm */

/* create ftm fsm */
int ftm_fsm_session_create_fsm(ftm_session_t *sn);

/* event posting support for sub-components of ftm */
int ftm_fsm_session_post_event(ftm_session_t *sn, bcm_fsm_event_t event,
	bcm_fsm_options_t options, uint8 *data, uint16 data_len);

/* post event start a session */
int ftm_fsm_session_start(ftm_session_t *sn);

/* post event stop */
int ftm_fsm_session_stop(ftm_session_t *sn, int status);
int ftm_fsm_session_stop_async(ftm_session_t *sn, int status, uint delay_us);

/* post event start a burst */
int ftm_fsm_session_burst_start(ftm_session_t *sn);

/* post event stop done */
int ftm_fsm_session_stop_done(ftm_session_t *sn);

/* post event burst may be ready */
int ftm_fsm_session_ready(ftm_session_t *sn);

/* post event current burst is done */
int ftm_fsm_session_burst_done(ftm_session_t *sn, int status);

/* post event that session is not ready or in burst anymore */
int ftm_fsm_session_burst_resched(ftm_session_t *sn);

/* post event ssession got off channel */
int ftm_fsm_session_off_chan(ftm_session_t *sn);

/* tell fsm to delete the session */
int ftm_fsm_session_delete(ftm_session_t *sn);

/* @brief helper to get state
 * @param session
 */
bcm_fsm_state_t ftm_fsm_session_get_state(ftm_session_t *sn);

/* @brief dump fsm state
 * @param sn session
 */
void ftm_fsm_session_dump(ftm_session_t *sn, struct bcmstrbuf *b);

#endif /* _FTM_FSM_H_ */
