/*
 * PASN authentication specific code- iov support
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
 * $Id: pasn_iov.c 879542 2026-09-24 16:43:11Z $
 */

#include "pasn_auth.h"
#include <pasn_pvt.h>
#include <bcmwifi_channels.h>
#include <bcm_ec.h>
#include <bcmendian.h>

#define DEF_GETHANDLER(_name) static int pasn_iov_get_##_name (\
	const bcm_iov_cmd_digest_t *dig, \
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)

DEF_GETHANDLER(event_mask);
DEF_GETHANDLER(policy);
DEF_GETHANDLER(group);
DEF_GETHANDLER(key_lifetime_min);
DEF_GETHANDLER(flags);
DEF_GETHANDLER(session_peer_addr);
DEF_GETHANDLER(session_local_addr);
DEF_GETHANDLER(session_chanspec);
DEF_GETHANDLER(info);
#ifdef PASN_WFA_CTT
DEF_GETHANDLER(session_key_info);
DEF_GETHANDLER(test);
#endif /* PASN_WFA_CTT */
DEF_GETHANDLER(active_sessions);
DEF_GETHANDLER(global_info);
DEF_GETHANDLER(session_info);
DEF_GETHANDLER(key_idle_time);

#define DEF_SETHANDLER(_name) static int pasn_iov_##_name(\
	const bcm_iov_cmd_digest_t *dig, \
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)

DEF_SETHANDLER(set_event_mask);
DEF_SETHANDLER(enable);
DEF_SETHANDLER(disable);
DEF_SETHANDLER(set_policy);
DEF_SETHANDLER(set_group);
DEF_SETHANDLER(set_key_lifetime_min);
DEF_SETHANDLER(set_flags);
DEF_SETHANDLER(set_session_peer_addr);
DEF_SETHANDLER(set_session_local_addr);
DEF_SETHANDLER(set_session_chanspec);
DEF_SETHANDLER(session_start);
DEF_SETHANDLER(session_stop);
DEF_SETHANDLER(session_delete);
DEF_SETHANDLER(set_key_idle_time);
#ifdef PASN_WFA_CTT
DEF_SETHANDLER(set_test);
#endif /* PASN_WFA_CTT */
DEF_SETHANDLER(set_session_key);

#define DEF_VALIDATEHANDLER(_name) static int pasn_iov_validate_##_name(\
	const bcm_iov_cmd_digest_t *dig, \
	uint32 actionid, const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen);
DEF_VALIDATEHANDLER(cmds);

static void * pasn_get_mem(void *ctx, size_t len_bytes);

#define GET_HANDLER(_name) pasn_iov_get_##_name
#define SET_HANDLER(_name) pasn_iov_##_name
#define VALIDATE_HANDLER(_name) pasn_iov_validate_##_name

#define PASN_SUBCMD_MIN_LEN (OFFSETOF(wl_pasn_iov_t, data) - OFFSETOF(wl_pasn_iov_t, id))

enum {
	PASN_IOV_CMD_FLAG_NONE = 0,
	PASN_IOV_CMD_FLAG_GLOBAL = (1 << 0), /* command applicable to global */
	PASN_IOV_CMD_FLAG_SESSION = (1 << 1),  /* command applicable to session */
	PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION = (1 << 2), /* automatically allocate session */
	PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE = (1 << 3), /* configuration is allowed at IDLE state */
};

//static const bcm_iov_cmd_info_t  BCMRAMDATA(pasn_subcmd_lists[]) =
static const bcm_iov_cmd_info_t  pasn_subcmd_lists[] = {
	{WL_PASN_CMD_ENABLE, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	NULL, SET_HANDLER(enable), 0,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN, 0, 0
	},
	{WL_PASN_CMD_DISABLE, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	NULL, SET_HANDLER(disable), 0,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN, 0, 0
	},
	{WL_PASN_CMD_EVENT_MASK, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(event_mask), SET_HANDLER(set_event_mask), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_KEY_IDLE_TIME, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(key_idle_time), SET_HANDLER(set_key_idle_time), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_GROUP, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL|PASN_IOV_CMD_FLAG_SESSION|
	PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(group), SET_HANDLER(set_group), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_group_id_list_t),
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_group_id_list_t) +
	WL_PASN_MAX_CC_GROUP * sizeof(uint16),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_POLICY, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL|PASN_IOV_CMD_FLAG_SESSION|
	PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(policy), SET_HANDLER(set_policy), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_policy_t),
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_policy_t),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_KEY_LIFETIME_MIN, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL|PASN_IOV_CMD_FLAG_SESSION |
	PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(key_lifetime_min), SET_HANDLER(set_key_lifetime_min), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_PEER_ADDR, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION | PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|
	PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(session_peer_addr),	SET_HANDLER(set_session_peer_addr), 0,
	PASN_SUBCMD_MIN_LEN + ETHER_ADDR_LEN,
	PASN_SUBCMD_MIN_LEN + ETHER_ADDR_LEN,
	PASN_SUBCMD_MIN_LEN,
	PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_LOCAL_ADDR, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION|PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|
	PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(session_local_addr), SET_HANDLER(set_session_local_addr), 0,
	PASN_SUBCMD_MIN_LEN + ETHER_ADDR_LEN,
	PASN_SUBCMD_MIN_LEN + ETHER_ADDR_LEN,
	PASN_SUBCMD_MIN_LEN,
	PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_CHANSPEC, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION|PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION|
	PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(session_chanspec), SET_HANDLER(set_session_chanspec), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(chanspec_t),
	PASN_SUBCMD_MIN_LEN + sizeof(chanspec_t),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_START, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION|PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	NULL, SET_HANDLER(session_start), 0,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN, 0, 0
	},
	{WL_PASN_CMD_STOP, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	NULL, SET_HANDLER(session_stop), 0,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN, 0, 0
	},
	{WL_PASN_CMD_DELETE, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	NULL, SET_HANDLER(session_delete), 0,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN, 0, 0
	},
	{WL_PASN_CMD_GET_INFO, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL|PASN_IOV_CMD_FLAG_SESSION,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(info), NULL, 0,
	PASN_SUBCMD_MIN_LEN + MIN(sizeof(wl_pasn_session_info_t), sizeof(wl_pasn_info_t)),
	PASN_SUBCMD_MIN_LEN + MAX(sizeof(wl_pasn_session_info_t), sizeof(wl_pasn_info_t) +
	WL_PASN_MAX_CC_GROUP * sizeof(uint16)),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_LIST_SESSIONS, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(active_sessions), NULL, 0,
	0, 0, PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_CONFIG_FLAGS, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION | PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(flags), SET_HANDLER(set_flags), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_session_flags_t),
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_session_flags_t),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
#ifdef PASN_WFA_CTT
	{WL_PASN_CMD_GET_KEY_INFO, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION, BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(session_key_info), NULL, 0,
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_key_info_t),
	PASN_SUBCMD_MIN_LEN + sizeof(wl_pasn_key_info_t) +
	PASN_KCK_LEN + PASN_KDK_LEN + EAPOL_WPA_MAX_KEY_SIZE,
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	},
	{WL_PASN_CMD_TEST, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_GLOBAL|PASN_IOV_CMD_FLAG_SESSION |
	PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION,
	BCM_XTLV_OPTION_ALIGN32,
	VALIDATE_HANDLER(cmds),
	GET_HANDLER(test), SET_HANDLER(set_test), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	PASN_SUBCMD_MIN_LEN, PASN_SUBCMD_MIN_LEN
	}
#endif /* PASN_WFA_CTT */
	{WL_PASN_CMD_SET_SESSION_KEY, BCM_IOV_CMD_FLAG_NONE,
	PASN_IOV_CMD_FLAG_SESSION, BCM_XTLV_OPTION_ALIGN32,
	NULL,
	NULL, SET_HANDLER(set_session_key), 0,
	PASN_SUBCMD_MIN_LEN + sizeof(uint32),
	150,
	0, 0
	},
};

static const bcm_iov_cmd_info_t *
BCMATTACHFN(pasn_iov_get_cmds)(void)
{
	return &pasn_subcmd_lists[0];
}

static int
BCMATTACHFN(pasn_iov_get_digest_cb)(void *ctx, bcm_iov_cmd_digest_t **dig)
{
	uint8 *iov_cmd_dig = NULL;
	wlc_info_t *wlc = (wlc_info_t *)ctx;

	ASSERT(wlc != NULL);

	if ((iov_cmd_dig = MALLOCZ(wlc->osh, sizeof(bcm_iov_cmd_digest_t))) == NULL) {
		WL_PASN_ERR(("pasn_iov_get_digest_cb: out of mem, malloced %d bytes\n",
			MALLOCED(wlc->osh)));
		return BCME_NOMEM;
	}
	*dig = (bcm_iov_cmd_digest_t *)iov_cmd_dig;

	return BCME_OK;
}

/* Returns a pointer to the allocated memory.
 * ctx : pointer to wlc
 */
static void *
pasn_get_mem(void *ctx, size_t len_bytes)
{
	void *mem = NULL;
	if (!ctx) {
		return NULL;
	}

	if (!len_bytes) {
		return NULL;
	}
	mem = MALLOCZ(((wlc_info_t *) ctx)->osh, len_bytes);
	return mem;
}

/* Free the specified pointer.
 *
 * ctx : pointer to wlc
 * ptr : pointer to free
 *
 */
void
pasn_free_mem(void *ctx, void *ptr, size_t len_bytes)
{
	if (!ptr) {
		return;
	}
	if (!ctx) {
		return;
	}
	MFREE(((wlc_info_t *)ctx)->osh, ptr, len_bytes);

	return;
}

int
BCMATTACHFN(pasn_iov_attach)(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info)
{
	bcm_iov_parse_config_t iov_parse;
	int err = BCME_OK;

	bzero(&iov_parse, sizeof(iov_parse));

	/* select version command support and no copy options from bcm iov */
	iov_parse.options = BCM_IOV_PARSE_OPT_AUTO_VER |
		BCM_IOV_PARSE_OPT_NBOVLPOK;
	iov_parse.alloc_fn = (bcm_iov_malloc_t)pasn_get_mem;
	iov_parse.free_fn = (bcm_iov_free_t)pasn_free_mem;
	iov_parse.dig_fn = (bcm_iov_get_digest_t)pasn_iov_get_digest_cb;
	iov_parse.max_regs = 1; /* single register commands */
	iov_parse.alloc_ctx = (void *)wlc;
	iov_parse.ver_cmd = WL_PASN_CMD_GET_VERSION;
	iov_parse.api_ver = WL_PASN_VERSION;

	err = bcm_iov_create_parse_context(&iov_parse, &pasn_info->iov_parse_ctx);
	if (err != BCME_OK) {
		goto done;
	}
	err = bcm_iov_register_commands(pasn_info->iov_parse_ctx, pasn_info, pasn_iov_get_cmds(),
		ARRAYSIZE(pasn_subcmd_lists), NULL, 0);
	if (err != BCME_OK) {
		goto done;
	}
done:
	return err;
}

/* Pasn iovar subcommands are non-batched commands and is handled by common bcm iov functions.
 * The input buffer is constructed with wl_pasn_iov_t and parsed with bcm_iov_buf_t.
 * The ibuf is the input buffer which points to data field in bcm_iov_buf_t.
 * So the ibuf points to the id field in wl_pasn_iov_t.
 * The ilen is the length of ibuf, it includes the id field and following data in wl_pasn_iov_t.
 * The obuf is the output buffer which contains the id field and necessary data.
 */

static int
pasn_iov_validate_cmds(const bcm_iov_cmd_digest_t *dig, uint32 actionid,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	pasn_session_info_t *sn = NULL;
	int err = BCME_ERROR;

	ASSERT(pasn_info != NULL);
	ASSERT(pasn_info->iov_digest != NULL);

	bzero(pasn_info->iov_digest, sizeof(*pasn_info->iov_digest));

	/* Commands other than enable/disable/get global info
	 * are not allowed if PASN is disabled.
	 */
	if (!BSSCFG_IS_PASN(dig->bsscfg) &&
		dig->cmd_info->cmd != WL_PASN_CMD_ENABLE &&
		dig->cmd_info->cmd != WL_PASN_CMD_DISABLE &&
		!(dig->cmd_info->cmd == WL_PASN_CMD_CONFIG_FLAGS && sid == 0) &&
		!(dig->cmd_info->cmd == WL_PASN_CMD_GET_INFO && sid == 0)) {
		err = BCME_DISABLED;
		goto done;
	}

	/* Do not enable, if it is already enabled and do not disable if it is already disabled */
	if (((dig->cmd_info->cmd == WL_PASN_CMD_ENABLE) && BSSCFG_IS_PASN(dig->bsscfg)) ||
		((dig->cmd_info->cmd == WL_PASN_CMD_DISABLE) && !BSSCFG_IS_PASN(dig->bsscfg))) {
		WL_PASN_INFO(("%s: cmd %u PASN already %s\n", __FUNCTION__, dig->cmd_info->cmd,
			(BSSCFG_IS_PASN(dig->bsscfg) ? "Enabled" : "Disabled")));
		err = BCME_OK;
		goto done;
	}

	/* enable/disable PASN when AP is down */
	if (BSSCFG_AP(dig->bsscfg) && dig->bsscfg->up &&
		(dig->cmd_info->cmd == WL_PASN_CMD_ENABLE ||
		dig->cmd_info->cmd == WL_PASN_CMD_DISABLE)) {
		err = BCME_NOTDOWN;
		goto done;
	}

	/* Commands applicable to session:
	 * Get commands must have a valid session.
	 * Set commands without a valid session will have a new session allocated.
	 */
	/* AP is not the initiator, configuration is not permitted */
	if (BSSCFG_AP(dig->bsscfg) && sid != 0 &&
		(dig->cmd_info->mflags & PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE)) {
		err = BCME_EPERM;
		goto done;
	}

	if (sid != 0 && (dig->cmd_info->mflags & PASN_IOV_CMD_FLAG_SESSION)) {
		sn = pasn_session_find(pasn_info, sid);
		if (sn == NULL) {
			if (IOV_ISSET(actionid) && (dig->cmd_info->mflags &
				PASN_IOV_CMD_FLAG_SET_AUTO_ALLOC_SESSION)) {
				/* session can be allocated later. */
				err = BCME_OK;
				goto done;
			} else {
				err = BCME_NOTFOUND;
				goto done;
			}
		}
		/* Inteface should be consistent during session configuring.
		 * Session id is sufficient to manange the session after session started.
		 */
		if ((dig->cmd_info->mflags & PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE) &&
			sn->cfg != dig->bsscfg) {
			err =  BCME_BADOPTION;
			goto done;
		}
		if (IOV_ISSET(actionid) &&
			(dig->cmd_info->mflags & PASN_IOV_CMD_FLAG_CONFIG_ON_IDLE) &&
			!IS_SN_CONFIG_ALLOWED(sn)) {
			err = BCME_NOTREADY;
			goto done;
		}
		pasn_info->iov_digest->sn = sn;
		err = BCME_OK;
		goto done;
	}

	/* Commands applicable to global. */
	if (sid == 0 && (dig->cmd_info->mflags & PASN_IOV_CMD_FLAG_GLOBAL)) {
		err = BCME_OK;
		goto done;
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_validate_cmds: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_event_mask(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	uint32 event_mask = pasn_info->event_mask;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	if (*olen < (sizeof(event_mask) + sizeof(sid))) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	htol32_ua_store(event_mask, obuf);
	*olen = sizeof(event_mask) + sizeof(sid);

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_event_mask: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_key_idle_time(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	uint32 key_idle_sec = pasn_info->key_idle_sec;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	if (*olen < (sizeof(key_idle_sec) + sizeof(sid))) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	htol32_ua_store(key_idle_sec, obuf);
	*olen = sizeof(key_idle_sec) + sizeof(sid);

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_key_idle_time: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

/* is policy needed */
static int
pasn_iov_get_policy(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_policy_t policy;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(policy) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	if (sid != 0) {
		/* session context is saved to private digest by validation handler.
		 * validation handler will validate session and make sure it is allocated.
		 */
		sn = pasn_info->iov_digest->sn;
		policy = sn->config->policy;
	} else {
		policy = pasn_info->policy;
	}
	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	*(wl_pasn_policy_t *)obuf = policy;
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_policy: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_group(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_group_id_list_t *group;
	uint16 *group_list;
	int8 num_groups = 0;
	pasn_session_info_t *sn = NULL;
	uint i = 0;
	uint len = 0;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	if (sid != 0) {
		sn = pasn_info->iov_digest->sn;
		group_list = sn->config->cc_group_list;
		num_groups = sn->config->num_groups;
	} else {
		group_list = pasn_info->cc_group_list;
		num_groups = pasn_info->num_groups;
	}
	/* validate output length. */
	len = sizeof(*group) + sizeof(sid) + num_groups * sizeof(uint16);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	group = (wl_pasn_group_id_list_t *)obuf;
	group->num_groups = num_groups;

	/* copy data. */
	for (i = 0; i < WL_PASN_MAX_CC_GROUP; i++) {
		if (group_list[i]) {
			group->cyclic_group_id[i] = group_list[i];
		}
	}
	*olen = len;

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_group: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_flags(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_flags_t flags = 0;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(flags) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	if (sid != 0) {
		sn = pasn_info->iov_digest->sn;
		flags = sn->flags;
	}

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	htol32_ua_store(flags, obuf);
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_flags: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_key_lifetime_min(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	uint32 key_lifetime_min;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(key_lifetime_min) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	if (sid != 0) {
		sn = pasn_info->iov_digest->sn;
		key_lifetime_min = PASN_MS_TO_MIN(sn->config->key_lifetime_ms);
	} else {
		key_lifetime_min = PASN_MS_TO_MIN(pasn_info->key_lifetime_ms);
	}
	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	htol32_ua_store(key_lifetime_min, obuf);
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_key_lifetime_min: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen, bool is_local)
{
	struct ether_addr addr;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(addr) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	sn = pasn_info->iov_digest->sn;
	if (is_local) {
		addr = sn->config->local_addr;
	} else {
		addr = sn->config->peer_addr;
	}
	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	err = memcpy_s(obuf, *olen - sizeof(sid), &addr, sizeof(addr));
	if (err != BCME_OK) {
		goto done;
	}
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_addr: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_session_peer_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	return pasn_iov_get_addr(dig, ibuf, ilen, obuf, olen, FALSE);
}

static int
pasn_iov_get_session_local_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	return pasn_iov_get_addr(dig, ibuf, ilen, obuf, olen, TRUE);
}

static int
pasn_iov_get_session_chanspec(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	chanspec_t chanspec;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(chanspec) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	sn = pasn_info->iov_digest->sn;

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);

	chanspec = sn->config->chanspec;
	htol16_ua_store(chanspec, obuf);
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_session_chanspec: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_session_info(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	wl_pasn_session_info_t *wl_sn_info = NULL;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(*wl_sn_info) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	sn = pasn_info->iov_digest->sn;

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	wl_sn_info = (wl_pasn_session_info_t *)obuf;

	bzero(wl_sn_info, sizeof(*wl_sn_info));
	wl_sn_info->id = sn->sid;
	wl_sn_info->status = sn->status;
	wl_sn_info->flags = sn->flags;
	wl_sn_info->state = sn->state;
	if (sn->auth_state) {
		wl_sn_info->comeback_after_ms = sn->auth_state->comeback_after_ms;
#ifdef PASN_NOT_YET
		wl_sn_info->cyclic_group_id = sn->auth_state->group_id;
#endif /* PASN_NOT_YET */
		wl_sn_info->key_lifetime_ms =
			PASN_SEC_TO_MS(sn->auth_state->key_lifetime_sec);
#ifdef PASN_NOT_YET
		if (sn->auth_state->rsn_info) {
			wl_sn_info->akm = sn->auth_state->rsn_info->sta_akm;
			wl_sn_info->pairwise_cipher = sn->auth_state->rsn_info->sta_cipher;
		}
#endif /* PASN_NOT_YET */
	}
	if (sn->config) {
		wl_sn_info->peer_addr  = sn->config->peer_addr;
		wl_sn_info->local_addr = sn->config->local_addr;
	}
	*olen = len;

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_session_info: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_global_info(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	wl_pasn_info_t *global_info = NULL;
	uint16 *group_list = NULL;
	uint len = 0;
	int i = 0, j = 0;
	int err = BCME_OK;
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	/* Get length. */
	len = pasn_info->num_groups * sizeof(pasn_info->cc_group_list[0]) +
		sizeof(*global_info) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);

	global_info = (wl_pasn_info_t *)obuf;
	global_info->group_offset = sizeof(*global_info);
	global_info->num_groups = pasn_info->num_groups;
	group_list = (uint16 *)(obuf + global_info->group_offset);
	for (i = 0, j = 0; i < WL_PASN_MAX_CC_GROUP; i++) {
		if (pasn_info->cc_group_list[i]) {
			group_list[j++] = pasn_info->cc_group_list[i];
		}
		if (j >= global_info->num_groups) {
			break;
		}
	}
	if (BSSCFG_IS_PASN(dig->bsscfg)) {
		global_info->flags |= WL_PASN_FLAG_BSSCFG_ENABLED;
	} else {
		global_info->flags &= ~WL_PASN_FLAG_BSSCFG_ENABLED;
	}
	global_info->active_auth_session = pasn_info->num_sessions;
	global_info->max_auth_session = pasn_info->max_num_sessions;
	global_info->auth_num_retries = pasn_info->auth_num_retries;
	global_info->auth_timeout_ms = pasn_info->auth_timeout_ms;
	global_info->key_lifetime_min = PASN_MS_TO_MIN(pasn_info->key_lifetime_ms);
	global_info->policy = pasn_info->policy;
	global_info->key_idle_sec = pasn_info->key_idle_sec;

	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_global_info: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_info(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	if (sid != 0) {
		err = pasn_iov_get_session_info(dig, ibuf, ilen, obuf, olen);
	} else {
		err = pasn_iov_get_global_info(dig, ibuf, ilen, obuf, olen);
	}

	return err;
}

#ifdef PASN_WFA_CTT
static int
pasn_iov_get_session_key_info(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	wl_pasn_key_info_t *key_info;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	struct scb *scb;
	uint8 *tk = NULL;
	size_t tk_len = 0;

	len = sizeof(*key_info) + sizeof(sid);
	if (*olen < len) {
		/* Nothing allocated yet and sn is not resolved; return directly so the
		 * cleanup path below can safely assume a valid session pointer.
		 */
		WL_PASN_ERR(("pasn_iov_get_session_key_info: output buffer too short\n"));
		return BCME_BUFTOOSHORT;
	}

	sn = pasn_info->iov_digest->sn;

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	key_info = (wl_pasn_key_info_t *)obuf;

	bzero(key_info, sizeof(*key_info));

	key_info->len = sizeof(key_info);
	key_info->id = sn->sid;
	key_info->local = sn->config->local_addr;
	key_info->peer = sn->config->peer_addr;
	if (sn->auth_state && sn->auth_state->key_info) {
		if (sn->auth_state->key_info->kdk_len) {
			key_info->kdk.len = sn->auth_state->key_info->kdk_len;
			key_info->kdk.off = len;
			len += key_info->kdk.len;
		}
		if (sn->auth_state->key_info->kck_len) {
			key_info->kck.len = sn->auth_state->key_info->kck_len;
			key_info->kck.off = len;
			len += key_info->kck.len;
		}

		if (sn->auth_state->rsn_info->tk_len &&
			(scb = wlc_scbfind(sn->cfg->wlc, sn->cfg, &sn->config->peer_addr)) &&
			SCB_IS_PASN_AUTHENTICATED(scb)) {
			wlc_key_t *scb_key;
			scb_key = wlc_keymgmt_get_scb_key(sn->cfg->wlc->keymgmt, scb,
				WLC_KEY_ID_PAIRWISE, WLC_KEY_FLAG_NONE, NULL);
			ASSERT(scb_key != NULL);
			if ((tk = MALLOCZ(sn->cfg->wlc->osh,
				sn->auth_state->rsn_info->tk_len)) == NULL) {
				err = BCME_NOMEM;
				goto done;
			}
			err = wlc_key_get_data(scb_key,	tk,
				sn->auth_state->rsn_info->tk_len, &tk_len);
			if (err != BCME_OK) {
				goto done;
			}
			key_info->tk.len = tk_len;
			key_info->tk.off = len;
			len += key_info->tk.len;
		}

		if (*olen < len) {
			err = BCME_BUFTOOSHORT;
			goto done;
		}
		/* copy key data. */
		*olen -= (sizeof(*key_info) + sizeof(sid));
		if (key_info->kdk.len) {
			err = memcpy_s(obuf + key_info->kdk.off, *olen,
				sn->auth_state->key_info->kdk, key_info->kdk.len);
			if (err != BCME_OK) {
				goto done;
			}
			*olen -= key_info->kdk.len;
			WL_PASN_INFO(("pasn_iov_get_session_key_info: session(%d)"
				" kdk_len %d.\n", sid, key_info->kdk.len));
		}
		if (key_info->kck.len) {
			err = memcpy_s(obuf + key_info->kck.off, *olen,
				sn->auth_state->key_info->kck, key_info->kck.len);
			if (err != BCME_OK) {
				goto done;
			}
			*olen -= key_info->kck.len;
			WL_PASN_INFO(("pasn_iov_get_session_key_info: session(%d)"
				" kck_len %d.\n", sid, key_info->kck.len));
		}
		if (key_info->tk.len) {
			err = memcpy_s(obuf + key_info->tk.off, *olen,
				tk, tk_len);
			if (err != BCME_OK) {
				goto done;
			}
			*olen -= key_info->tk.len;
			WL_PASN_INFO(("pasn_iov_get_session_key_info: session(%d)"
				" tk_len %d.\n", sid, key_info->tk.len));
		}
		*olen = len;
	}
done:
	if (tk != NULL) {
		MFREE(sn->cfg->wlc->osh, tk, sn->auth_state->rsn_info->tk_len);
	}
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_session_key_info: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_get_test(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	uint32 test_id;
	pasn_session_info_t *sn = NULL;
	uint len = 0;
	int err = BCME_OK;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);

	len = sizeof(test_id) + sizeof(sid);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	if (sid != 0) {
		sn = pasn_info->iov_digest->sn;
		test_id = sn->test_id;
	} else {
		test_id = pasn_info->test_id;
	}
	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);
	htol32_ua_store(test_id, obuf);
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_test: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}
#endif /* PASN_WFA_CTT */

static int
pasn_iov_get_active_sessions(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	wl_pasn_active_session_list_t *sn_list = NULL;
	int i = 0, j = 0;
	uint len = 0;
	int err = BCME_OK;

	/* calculate the resp data length */
	len = sizeof(*sn_list) + sizeof(sid) +
		pasn_info->num_sessions*sizeof(wl_pasn_session_id_t);
	if (*olen < len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	htol16_ua_store(sid, obuf);
	obuf += sizeof(sid);

	sn_list = (wl_pasn_active_session_list_t *)obuf;
	sn_list->num_sids = pasn_info->num_sessions;

	if (sn_list->num_sids) {
		/* copy active sessions id. */
		for (i = 0, j = 0; i < (int)PASN_MAX_SESSIONS; i++) {
			if (pasn_info->session_info[i] && pasn_info->session_info[i]->sid) {
				sn_list->sids[j++] = pasn_info->session_info[i]->sid;
			}
			if (j >= sn_list->num_sids) {
				break;
			}
		}
	}
	*olen = len;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_get_active_sessions: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_event_mask(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	int err = BCME_OK;

	pasn_info->event_mask = ltoh32_ua(data);
	WL_PASN_INFO(("event_mask set to 0x%x\n", pasn_info->event_mask));

	*olen = 0;
	return err;
}

static int
pasn_iov_set_key_idle_time(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	int err = BCME_OK;

	pasn_info->key_idle_sec = ltoh32_ua(data);
	WL_PASN_INFO(("key_idle_sec set to 0x%x\n", pasn_info->key_idle_sec));

	*olen = 0;
	return err;
}

static int
pasn_iov_enable(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int err = BCME_OK;

	if (dig->bsscfg->WPA_auth & WPA3_AUTH_PASN) {
		BSSCFG_SET_PASN(dig->bsscfg);
	}
	WL_PASN_INFO(("Enable PASN on bsscfg %d\n", dig->bsscfg->_idx));

#ifdef PASN_NOT_YET
#ifdef WLRSDB
	if (WLC_RSDB_ENAB(dig->bsscfg->wlc)) {
		wlc_bsscfg_t *other_bsscfg = pasn_find_other_bsscfg(dig->bsscfg);
		if (other_bsscfg) {
			BSSCFG_SET_PASN(other_bsscfg);
			WL_PASN_INFO(("Enable PASN on bsscfg %d\n", other_bsscfg->_idx));
		}
	}
#endif /* WLRSDB */
#endif /* PASN_NOT_YET */

	*olen = 0;
	return err;
}

static int
pasn_iov_disable(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	int err = BCME_OK;

	BSSCFG_CLR_PASN(dig->bsscfg);
	WL_PASN_INFO(("Disable PASN on bsscfg %d\n", dig->bsscfg->_idx));
	/* Delete the sessions associated with given bsscfg */
	pasn_session_delete_all(dig->bsscfg->wlc, pasn_info, dig->bsscfg,
			WL_PASN_E_STOP_ON_REQUEST);

#ifdef PASN_NOT_YET
#ifdef WLRSDB
	if (WLC_RSDB_ENAB(dig->bsscfg->wlc)) {
		wlc_bsscfg_t *other_bsscfg = pasn_find_other_bsscfg(dig->bsscfg);
		if (other_bsscfg) {
			BSSCFG_CLR_PASN(other_bsscfg);
			WL_PASN_INFO(("Disable PASN on bsscfg %d\n", other_bsscfg->_idx));
			/* Delete the sessions associated with given bsscfg */
			pasn_session_delete_all(pasn_info, other_bsscfg, WL_PASN_E_STOP_ON_REQUEST);
		}
	}
#endif /* WLRSDB */
#endif /* PASN_NOT_YET */

	*olen = 0;
	return err;
}

/* Automatically allocate session if session doesn't exist. */
static int pasn_iov_session_alloc(pasn_cmn_info_t *pasn_info, wlc_bsscfg_t *cfg,
	wl_pasn_session_id_t sid, pasn_session_info_t **psn)
{
	int err = BCME_OK;
	/* session context is saved to private digest by validation handler.
	 */
	if (!pasn_info->iov_digest->sn) {
		pasn_role_t role = PASN_ROLE_NONE;
		if (BSSCFG_INFRA_STA(cfg)) {
			role = PASN_ROLE_STA;
		} else {
			err = BCME_UNSUPPORTED;
			goto done;
		}
		err = pasn_session_alloc(pasn_info, cfg, sid, role, psn);
		if (err != BCME_OK) {
			goto done;
		}
	} else {
		*psn = pasn_info->iov_digest->sn;
	}

	ASSERT(*psn != NULL);
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("Failed to alloc session for sid 0x%x err %d\n",
			sid, err));
	}
	return err;
}

#define IS_VALID_POLICY(a) (((a) <= (WL_PASN_POLICY_ALLOW_NO_PMKSA | \
	WL_PASN_POLICY_USE_PMKSA | WL_PASN_POLICY_SETUP_PMKSA)) && ((a) > 0))
static int
pasn_iov_set_policy(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	wl_pasn_policy_t policy;
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	policy = *(const wl_pasn_policy_t *)data;
	if (!IS_VALID_POLICY(policy)) {
		err = BCME_BADARG;
		goto done;
	}

	if (sid == 0) {
		pasn_info->policy = policy;
		WL_PASN_INFO(("Global policy set to 0x%x\n", pasn_info->policy));
	}
	else {
		err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
		if (err != BCME_OK) {
			goto done;
		}
		sn->config->policy = policy;
		WL_PASN_INFO(("Session %d policy set to 0x%x\n", sid, sn->config->policy));
	}
done:
	*olen = 0;
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_policy: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_group(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	const wl_pasn_group_id_list_t *group = NULL;
	uint16 *group_list;
	pasn_session_info_t *sn = NULL;
	uint i = 0;
	uint len = 0;
	int err = BCME_OK;

	ilen -= sizeof(sid);
	group = (const wl_pasn_group_id_list_t *)data;
	len = sizeof(*group) + group->num_groups * sizeof(uint16);

	if (ilen < len) {
		err = BCME_BADARG;
		goto done;
	}

#ifdef PASN_NOT_YET
	/* validate group IANA id. */
	for (i = 0; i < group->num_groups; i++) {
		if (ecg_type_from_iana_id(group->cyclic_group_id[i]) == ECG_NONE) {
			err = BCME_BADARG;
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	if (sid != 0) {
		err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
		if (err != BCME_OK) {
			goto done;
		}
		sn->config->num_groups = group->num_groups;
		group_list = sn->config->cc_group_list;
		bzero(&group_list[0], sizeof(sn->config->cc_group_list));
	} else {
		pasn_info->num_groups = group->num_groups;
		group_list = pasn_info->cc_group_list;
		bzero(&group_list[0], sizeof(pasn_info->cc_group_list));
	}
	/* copy data. */
	for (i = 0; i < group->num_groups; i++) {
		group_list[i] = group->cyclic_group_id[i];
	}

done:
	*olen = 0;
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_group: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_key_lifetime_min(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (sid != 0) {
		err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
		if (err != BCME_OK) {
			goto done;
		}

		sn->config->key_lifetime_ms = PASN_MIN_TO_MS(ltoh32_ua(data));
		WL_PASN_INFO(("Session %d key_lifetime_ms after set: 0x%x\n",
			sid, sn->config->key_lifetime_ms));
	} else {
		pasn_info->key_lifetime_ms = PASN_MIN_TO_MS(ltoh32_ua(data));
		WL_PASN_INFO(("Global key_lifetime_ms set to %d.\n", pasn_info->key_lifetime_ms));
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_key_lifetime_min: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_flags(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (sid != 0) {
		if (!BSSCFG_IS_PASN(dig->bsscfg)) {
			err = BCME_DISABLED;
			goto done;
		}
		err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
		if (err != BCME_OK) {
			goto done;
		}

		sn->flags = ltoh16_ua(data);
		WL_PASN_INFO(("Session %d flags after set: 0x%x\n", sid, sn->flags));
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_flags: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_session_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen, bool is_local)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if (ETHER_ISMULTI(data) ||
		ETHER_ISNULLADDR(data)) {
		err = BCME_BADARG;
		goto done;
	}

	err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
	if (err != BCME_OK) {
		goto done;
	}

	if (is_local) {
		err = memcpy_s(&sn->config->local_addr, sizeof(sn->config->local_addr),
			data, sizeof(struct ether_addr));
		WL_PASN_INFO(("local_addr set to" MACF "\n",
			ETHERP_TO_MACF(&sn->config->local_addr)));
	} else {
		err = memcpy_s(&sn->config->peer_addr, sizeof(sn->config->peer_addr),
			data, sizeof(struct ether_addr));
		WL_PASN_INFO(("peer_addr set to" MACF "\n",
			ETHERP_TO_MACF(&sn->config->peer_addr)));
	}
done:
	*olen = 0;
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_session_peer_addr: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_set_session_peer_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	return pasn_iov_set_session_addr(dig, ibuf, ilen, obuf, olen, FALSE);
}

static int
pasn_iov_set_session_local_addr(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	return pasn_iov_set_session_addr(dig, ibuf, ilen, obuf, olen, TRUE);
}

static int
pasn_iov_set_session_chanspec(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	pasn_session_info_t *sn = NULL;
	int err = BCME_OK;

	if ((chanspec_t)ltoh16_ua(data) == 0 ||
		(chanspec_t)ltoh16_ua(data) == INVCHANSPEC) {
		err = BCME_BADARG;
		goto done;
	}
	err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
	if (err != BCME_OK) {
		goto done;
	}
	sn->config->chanspec = (chanspec_t)ltoh16_ua(data);
	WL_PASN_INFO(("Session %d chanspec set to: 0x%x\n",
		sid, sn->config->chanspec));

done:
	*olen = 0;
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_session_chanspec: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}

static int
pasn_iov_session_start(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	pasn_session_info_t *sn = pasn_info->iov_digest->sn;
	int err = BCME_OK;

	err = pasn_session_start(sn);

	*olen = 0;
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_session_start: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd,
			sn->sid, err));
		pasn_session_stop(sn, err);
	}
	return err;
}

static int
pasn_iov_session_stop(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	pasn_session_info_t *sn = NULL;

	sn = pasn_info->iov_digest->sn;

	pasn_session_stop(sn, WL_PASN_E_STOP_ON_REQUEST);

	*olen = 0;

	return BCME_OK;
}

static int
pasn_iov_session_delete(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	pasn_session_info_t *sn = pasn_session_find(pasn_info, sid);

	*olen = 0;
	pasn_session_delete(sn, WL_PASN_E_STOP_ON_REQUEST);

	return BCME_OK;
}

#ifdef PASN_WFA_CTT
static int
pasn_iov_set_test(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_session_id_t sid = ltoh16_ua(ibuf);
	const uint8 *data = ibuf + sizeof(sid);
	pasn_session_info_t *sn = NULL;
	int test_id = ltoh32_ua(data);
	int err = BCME_OK;

	if (sid != 0) {
		err = pasn_iov_session_alloc(pasn_info, dig->bsscfg, sid, &sn);
		if (err != BCME_OK) {
			goto done;
		}
		sn->test_id = test_id;
		WL_PASN_INFO(("Session %d test_id after set: 0x%x\n", sid, sn->test_id));
		if (test_id == WL_PASN_CMD_TEST_DEAUTH && !PASN_NAN(sn)) {
			struct scb *scb =
				wlc_scbfind(sn->cfg->wlc, sn->cfg, &sn->config->peer_addr);
			bool authed = FALSE;
			/* Test requires to send deauth frame in plain text. */
			if (scb) {
				authed = SCB_IS_PASN_AUTHENTICATED(scb);
				SCB_CLR_PASN_AUTHENTICATED(scb);
			}
			sn->status = WL_PASN_E_DEAUTH_PEER;
			if ((err = pasn_session_send_deauth(sn)) != BCME_OK) {
				WL_PASN_ERR(("pasn_iov_set_test wlc_senddeauth failed\n"));
			}
			sn->status = BCME_OK;
			if (authed) {
				SCB_SET_PASN_AUTHENTICATED(scb);
			}
		}
	} else {
		pasn_info->test_id = test_id;
		WL_PASN_INFO(("Global test_id set to %d.\n", pasn_info->test_id));
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_set_test: cmd %d with session id %d"
			" failed with err %d.\n", dig->cmd_info->cmd, sid, err));
	}
	return err;
}
#endif /* PASN_WFA_CTT */

static int
pasn_iov_set_session_key(const bcm_iov_cmd_digest_t *dig,
	const uint8* ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)dig->cmd_ctx;
	wl_pasn_key_info_t key_info;
	int err = BCME_OK;
	const wl_pasn_key_info_t *ptr;
	pasn_session_info_t *sn = NULL;
	struct scb *scb;

	if (!BSSCFG_IS_PASN(dig->bsscfg)) {
		err = BCME_DISABLED;
		goto done;
	}

	if (ilen < sizeof(wl_pasn_session_id_t) ||
		(ilen - sizeof(wl_pasn_session_id_t)) > sizeof(key_info)) {
		err = BCME_BADARG;
		goto done;
	}

	ptr = (const wl_pasn_key_info_t *)(ibuf + sizeof(wl_pasn_session_id_t));

	bzero(&key_info, sizeof(key_info));
	memcpy(&key_info, ptr, ilen - sizeof(wl_pasn_session_id_t));
	sn = pasn_session_find_by_addr(pasn_info, &key_info.local_addr, &key_info.peer_addr);

	if (sn == NULL) {
		/* no pasn session found, look for associated sta instead */
		if ((scb = wlc_scbfind_dualband(dig->bsscfg->wlc, dig->bsscfg,
			&key_info.peer_addr)) != NULL) {
			WL_PASN_INFO(("%s: found : scb for peer mac "MACF"\n", __FUNCTION__,
				ETHERP_TO_MACF(&key_info.peer_addr)));

			/* install kdk only */
			err = pasn_auth_scb_install_kdk(dig->bsscfg->wlc, scb, &key_info);
		} else {
			WL_PASN_ERR(("pasn_iov_session_key: failed to fetch session for local "
				" "MACF" peer mac "MACF"\n",
				ETHERP_TO_MACF(&key_info.local_addr),
				ETHERP_TO_MACF(&key_info.peer_addr)));
			err = BCME_NOTFOUND;
		}
		goto done;
	}
	key_info.sid = sn->sid;
	if ((err = pasn_auth_state_set_key_info(sn->cfg->wlc, pasn_info, sn->auth_state,
		&key_info)) != BCME_OK) {
		WL_PASN_ERR(("pasn_iov_session_key: failed to set PTK for "MACF" \n",
			ETHERP_TO_MACF(&key_info.peer_addr)));
	}
	*olen = 0;
done:
	return err;
}
