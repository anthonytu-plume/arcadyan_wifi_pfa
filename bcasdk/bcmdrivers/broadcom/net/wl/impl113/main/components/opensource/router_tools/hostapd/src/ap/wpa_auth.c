/*
 * IEEE 802.11 RSN / WPA Authenticator
 * Copyright (c) 2004-2022, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#include "utils/includes.h"

#include "utils/common.h"
#include "utils/eloop.h"
#include "utils/state_machine.h"
#include "utils/bitfield.h"
#include "common/ieee802_11_defs.h"
#include "common/ieee802_11_common.h"
#include "common/ocv.h"
#include "common/dpp.h"
#include "common/wpa_ctrl.h"
#include "crypto/aes.h"
#include "crypto/aes_wrap.h"
#include "crypto/aes_siv.h"
#include "crypto/crypto.h"
#include "crypto/sha1.h"
#include "crypto/sha256.h"
#include "crypto/sha384.h"
#include "crypto/sha512.h"
#include "crypto/random.h"
#include "eapol_auth/eapol_auth_sm.h"
#include "drivers/driver.h"
#include "ap_config.h"
#include "ieee802_11.h"
#include "sta_info.h"
#include "wpa_auth.h"
#include "pmksa_cache_auth.h"
#include "wpa_auth_i.h"
#include "wpa_auth_ie.h"
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
#include "ce_shared.h"
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
#ifdef CONFIG_DRIVER_BRCM
#include "wpa_auth_brcm.h"
#endif /* CONFIG_DRIVER_BRCM */

#define STATE_MACHINE_DATA struct wpa_state_machine
#define STATE_MACHINE_DEBUG_PREFIX "WPA"
#define STATE_MACHINE_ADDR wpa_auth_get_spa(sm)
#define KDE_ALL_LINKS 0xffff

static void wpa_send_eapol_timeout(void *eloop_ctx, void *timeout_ctx);
static int wpa_sm_step(struct wpa_state_machine *sm);
static int wpa_verify_key_mic(int akmp, size_t pmk_len, struct wpa_ptk *PTK,
			      u8 *data, size_t data_len);
#ifdef CONFIG_FILS
static int wpa_aead_decrypt(struct wpa_state_machine *sm, struct wpa_ptk *ptk,
			    u8 *buf, size_t buf_len, u16 *_key_data_len);
static struct wpabuf * fils_prepare_plainbuf(struct wpa_state_machine *sm,
					     const struct wpabuf *hlp);
#endif /* CONFIG_FILS */
static void wpa_sm_call_step(void *eloop_ctx, void *timeout_ctx);
static void wpa_group_sm_step(struct wpa_authenticator *wpa_auth,
			      struct wpa_group *group);
static void wpa_request_new_ptk(struct wpa_state_machine *sm);
static int wpa_gtk_update(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group);
static int wpa_group_config_group_keys(struct wpa_authenticator *wpa_auth,
				       struct wpa_group *group);
static int wpa_derive_ptk(struct wpa_state_machine *sm, const u8 *snonce,
			  const u8 *pmk, unsigned int pmk_len,
			  struct wpa_ptk *ptk, int force_sha256,
			  u8 *pmk_r0, u8 *pmk_r1, u8 *pmk_r0_name,
			  size_t *key_len, bool no_kdk);
static void wpa_group_free(struct wpa_authenticator *wpa_auth,
			   struct wpa_group *group);
static void wpa_group_get(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group);
static void wpa_group_put(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group);
static int ieee80211w_kde_len(struct wpa_state_machine *sm);
static u8 * ieee80211w_kde_add(struct wpa_state_machine *sm, u8 *pos);
static void wpa_group_update_gtk(struct wpa_authenticator *wpa_auth,
				 struct wpa_group *group);

static const u32 eapol_key_timeout_first = 100; /* ms */
static const u32 eapol_key_timeout_subseq = 1000; /* ms */
static const u32 eapol_key_timeout_first_group = 500; /* ms */
static const u32 eapol_key_timeout_no_retrans = 4000; /* ms */

/* TODO: make these configurable */
static const int dot11RSNAConfigPMKLifetime = 43200;
static const int dot11RSNAConfigPMKReauthThreshold = 70;
static const int dot11RSNAConfigSATimeout = 60;

#ifdef CONFIG_DRIVER_BRCM
/**
 * wpa_auth_cb_valid - Validate wpa_auth and callbacks before use
 * @wpa_auth: Pointer to WPA authenticator data
 * @func: Function name (from __func__)
 * @line: Line number (from __LINE__)
 *
 * This function checks if wpa_auth and wpa_auth->cb are valid before
 * accessing callbacks. If NULL, it logs an error with function name
 * and line number to help debug use-after-free or race conditions.
 *
 * Returns: true if valid, false if NULL
 */
bool wpa_auth_cb_valid(struct wpa_authenticator *wpa_auth,
		       const char *func, int line)
{
	if (!wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: %s:%d - wpa_auth is NULL - programming error",
			   func, line);
		return false;
	}
	if (!wpa_auth->cb) {
		wpa_printf(MSG_ERROR,
			   "WPA: %s:%d - wpa_auth->cb is NULL (wpa_auth=%p) - "
			   "possible use-after-free or race condition with wpa_deinit()",
			   func, line, wpa_auth);
		return false;
	}
	return true;
}

#define WPA_AUTH_CB_CHECK(wpa_auth) \
	wpa_auth_cb_valid(wpa_auth, __func__, __LINE__)
#endif /* CONFIG_DRIVER_BRCM */

#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
static inline char* wpa_auth_get_ifname(struct wpa_authenticator *wpa_auth)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->get_ifname)
		return wpa_auth->cb->get_ifname(wpa_auth->cb_ctx);
	return 0;
}
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */

static const u8 * wpa_auth_get_aa(const struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	if (sm->mld_assoc_link_id >= 0)
		return sm->wpa_auth->mld_addr;
#endif /* CONFIG_IEEE80211BE */
	return sm->wpa_auth->addr;
}

static const u8 * wpa_auth_get_spa(const struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	if (sm->mld_assoc_link_id >= 0)
		return sm->peer_mld_addr;
#endif /* CONFIG_IEEE80211BE */
	return sm->addr;
}

static void wpa_gkeydone_sta(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	int link_id;
	struct wpa_authenticator *wpa_auth;
#endif /* CONFIG_IEEE80211BE */

	sm->group->GKeyDoneStations--;
	sm->GUpdateStationKeys = false;

#ifdef CONFIG_IEEE80211BE
	for_each_sm_auth(sm, link_id) {
		wpa_auth = sm->mld_links[link_id].wpa_auth;
		/* Check if wpa_auth is valid before accessing it */
		if (wpa_auth && WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->group)
			wpa_auth->group->GKeyDoneStations--;
	}
#endif /* CONFIG_IEEE80211BE */
}

#ifdef CONFIG_IEEE80211BE

#ifdef CONFIG_DRIVER_BRCM
/* Callback to clear wpa_auth references from a station's MLD links */
static int wpa_clear_link_auth_ref_cb(struct wpa_state_machine *sm, void *ctx)
{
	struct wpa_authenticator *wpa_auth = ctx;
	int link_id;

	if (!sm)
		return 0;

	/* Clear sm->wpa_auth if it matches */
	if (sm->wpa_auth == wpa_auth) {
		wpa_printf(MSG_INFO,
			   "WPA: Clearing sm->wpa_auth=%p for sm=%p (addr=" MACSTR ")",
			   wpa_auth, sm, MAC2STR(wpa_auth_get_spa(sm)));
		sm->wpa_auth = NULL;
	}

	/* Clear sm->mld_links[].wpa_auth if it matches */
	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		if (sm->mld_links[link_id].valid &&
		    sm->mld_links[link_id].wpa_auth == wpa_auth) {
			wpa_printf(MSG_INFO,
				   "WPA: Clearing sm->mld_links[%d].wpa_auth=%p for sm=%p (addr=" MACSTR ")",
				   link_id, wpa_auth, sm, MAC2STR(wpa_auth_get_spa(sm)));
			sm->mld_links[link_id].wpa_auth = NULL;
			sm->mld_links[link_id].valid = false;
		}
	}

	return 0;
}
#endif /* CONFIG_DRIVER_BRCM */

void wpa_release_link_auth_ref(struct wpa_state_machine *sm, u8 link_id,
			       bool rejected)
{
	struct wpa_authenticator *wpa_auth;
	struct mld_link *link;

	if (!sm || link_id >= MAX_NUM_MLD_LINKS)
		return;

	/* Check if sm has been freed (addr will be all zeros after bin_clear_free) */
	if (is_zero_ether_addr(sm->addr)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_release_link_auth_ref: sm=%p has been freed "
			   "(addr is all zeros) - cannot release link auth ref",
			   sm);
		return;
	}

	/* If sm->wpa_auth is NULL, the main authenticator was freed,
	 * so all link authenticators are likely freed too. */
	if (!sm->wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_release_link_auth_ref: sm->wpa_auth is NULL - "
			   "authenticator was already freed, cannot release link auth ref");
		return;
	}

	link = &sm->mld_links[link_id];
	if (link->valid) {
		link->valid = false;
		link->rejected = rejected;
		wpa_auth = link->wpa_auth;
		if (wpa_auth) {
			link->wpa_auth = NULL;
			/* Check if wpa_auth is still valid before accessing it.
			 * We must use WPA_AUTH_CB_CHECK to verify wpa_auth is not a dangling pointer
			 * before accessing wpa_auth->group. */
			if (!WPA_AUTH_CB_CHECK(wpa_auth)) {
				wpa_printf(MSG_ERROR,
					   "WPA: wpa_release_link_auth_ref: "
					   "wpa_auth=%p is invalid (freed or dangling pointer) - "
					   "cannot release group reference",
					   wpa_auth);
				return;
			}

			if (wpa_auth->group) {
				wpa_group_put(wpa_auth, wpa_auth->group);
			} else {
				wpa_printf(MSG_ERROR,
					   "WPA: wpa_release_link_auth_ref: "
					   "wpa_auth->group is NULL (wpa_auth=%p) - "
					   "wpa_auth was already freed",
					   wpa_auth);
			}
		}
	}
}

struct wpa_get_link_auth_ctx {
	const u8 *addr;
	const u8 *mld_addr;
	int link_id;
	struct wpa_authenticator *wpa_auth;
};

static int wpa_get_link_sta_auth(struct wpa_authenticator *wpa_auth, void *data)
{
	struct wpa_get_link_auth_ctx *ctx = data;

	if (!wpa_auth->is_ml)
		return 0;

	if (ctx->mld_addr &&
	    !ether_addr_equal(wpa_auth->mld_addr, ctx->mld_addr))
		return 0;

	if ((ctx->addr && ether_addr_equal(wpa_auth->addr, ctx->addr)) ||
	    (ctx->link_id > -1 && wpa_auth->is_ml &&
	     wpa_auth->link_id == ctx->link_id)) {
		ctx->wpa_auth = wpa_auth;
		return 1;

	}
	return 0;
}

static struct wpa_authenticator *
wpa_get_link_auth(struct wpa_authenticator *wpa_auth, int link_id)
{
	struct wpa_get_link_auth_ctx ctx;

	ctx.addr = NULL;
	ctx.mld_addr = wpa_auth->mld_addr;
	ctx.link_id = link_id;
	ctx.wpa_auth = NULL;
	wpa_auth_for_each_auth(wpa_auth, wpa_get_link_sta_auth, &ctx);
	return ctx.wpa_auth;
}

static int wpa_get_primary_auth_cb(struct wpa_authenticator *wpa_auth,
				   void *data)
{
	struct wpa_get_link_auth_ctx *ctx = data;

	if (!wpa_auth->is_ml ||
	    !ether_addr_equal(wpa_auth->mld_addr, ctx->addr) ||
	    !wpa_auth->primary_auth)
		return 0;

	ctx->wpa_auth = wpa_auth;
	return 1;
}

#if defined(CONFIG_IEEE80211BE) && defined(CONFIG_DRIVER_BRCM_MLO_FBT)
/*
 * Helper callback to find any sibling MLD auth that already has a live ft_pmk_cache.
 * Used by MAIN link init to check if it should adopt an existing cache.
 */
static int wpa_find_sibling_cache_cb(struct wpa_authenticator *auth, void *data)
{
	struct wpa_get_link_auth_ctx *ctx = data;

	/* Skip non-MLD, different MLD, or auths without existing cache */
	if (!ctx->addr || !auth->is_ml ||
	    !ether_addr_equal(auth->mld_addr, ctx->addr) ||
	    !auth->ft_pmk_cache)
		return 0;

	/* Found a sibling with existing cache */
	ctx->wpa_auth = auth;
	return 1; /* Stop iteration */
}
#endif /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO_FBT */

#if defined(CONFIG_IEEE80211BE) && defined(CONFIG_DRIVER_BRCM_MLO)
/*
 * Helper callback to find any sibling MLD auth that already has a live ml_pmksa cache.
 * Used by any link init to check if it should adopt an existing shared ML PMKSA cache.
 */
static int wpa_find_sibling_ml_pmksa_cb(struct wpa_authenticator *auth, void *data)
{
	struct wpa_get_link_auth_ctx *ctx = data;

	/* Skip non-MLD, different MLD, or auths without existing ML PMKSA cache */
	if (!ctx->addr || !auth->is_ml ||
	    !ether_addr_equal(auth->mld_addr, ctx->addr) ||
	    !auth->ml_pmksa)
		return 0;

	/* Found a sibling with existing ML PMKSA cache */
	ctx->wpa_auth = auth;
	return 1; /* Stop iteration */
}
#endif /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO */
#endif /* CONFIG_IEEE80211BE */

static struct wpa_authenticator *
wpa_get_primary_auth(struct wpa_authenticator *wpa_auth)
{
#ifdef CONFIG_IEEE80211BE
	struct wpa_get_link_auth_ctx ctx;

	if (!wpa_auth || !wpa_auth->is_ml || wpa_auth->primary_auth)
		return wpa_auth;

	ctx.addr = wpa_auth->mld_addr;
	ctx.wpa_auth = NULL;
	wpa_auth_for_each_auth(wpa_auth, wpa_get_primary_auth_cb, &ctx);

	return ctx.wpa_auth;
#else /* CONFIG_IEEE80211BE */
	return wpa_auth;
#endif /* CONFIG_IEEE80211BE */
}

static inline int wpa_auth_mic_failure_report(
	struct wpa_authenticator *wpa_auth, const u8 *addr)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->mic_failure_report)
		return wpa_auth->cb->mic_failure_report(wpa_auth->cb_ctx, addr);
	return 0;
}

static inline void wpa_auth_psk_failure_report(
	struct wpa_authenticator *wpa_auth, const u8 *addr)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->psk_failure_report)
		wpa_auth->cb->psk_failure_report(wpa_auth->cb_ctx, addr);
}

#ifdef CONFIG_DRIVER_BRCM_MAP
static inline void wpa_auth_connection_failure_report(
	struct wpa_authenticator *wpa_auth, u8 *addr, u8 *frame, size_t frame_len,
	wpa_failed_connection_type failure_type)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->connection_failure_report)
		wpa_auth->cb->connection_failure_report(wpa_auth->cb_ctx, addr,
			frame, frame_len, failure_type);
}
#endif /* CONFIG_DRIVER_BRCM_MAP */

static inline void wpa_auth_set_eapol(struct wpa_authenticator *wpa_auth,
				      const u8 *addr, wpa_eapol_variable var,
				      int value)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->set_eapol)
		wpa_auth->cb->set_eapol(wpa_auth->cb_ctx, addr, var, value);
}

static inline int wpa_auth_get_eapol(struct wpa_authenticator *wpa_auth,
				     const u8 *addr, wpa_eapol_variable var)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_eapol)
		return -1;
	return wpa_auth->cb->get_eapol(wpa_auth->cb_ctx, addr, var);
}

static inline const u8 * wpa_auth_get_psk(struct wpa_authenticator *wpa_auth,
					  const u8 *addr,
					  const u8 *p2p_dev_addr,
					  const u8 *prev_psk, size_t *psk_len,
					  int *vlan_id)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return NULL;
	if (!wpa_auth->cb->get_psk)
		return NULL;
	return wpa_auth->cb->get_psk(wpa_auth->cb_ctx, addr, p2p_dev_addr,
				     prev_psk, psk_len, vlan_id);
}

static inline int wpa_auth_get_msk(struct wpa_authenticator *wpa_auth,
				   const u8 *addr, u8 *msk, size_t *len)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_msk)
		return -1;
	return wpa_auth->cb->get_msk(wpa_auth->cb_ctx, addr, msk, len);
}

static inline int wpa_auth_set_key(struct wpa_authenticator *wpa_auth,
				   int vlan_id,
				   enum wpa_alg alg, const u8 *addr, int idx,
				   u8 *key, size_t key_len,
				   enum key_flag key_flag)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->set_key)
		return -1;
	return wpa_auth->cb->set_key(wpa_auth->cb_ctx, vlan_id, alg, addr, idx,
				     key, key_len, key_flag);
}

#ifdef CONFIG_PASN
static inline int wpa_auth_set_ltf_keyseed(struct wpa_authenticator *wpa_auth,
					   const u8 *peer_addr,
					   const u8 *ltf_keyseed,
					   size_t ltf_keyseed_len)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->set_ltf_keyseed)
		return -1;
	return wpa_auth->cb->set_ltf_keyseed(wpa_auth->cb_ctx, peer_addr,
					     ltf_keyseed, ltf_keyseed_len);
}
#ifdef CONFIG_DRIVER_BRCM
static inline int wpa_auth_set_kdk(struct wpa_authenticator *wpa_auth,
				   const u8 *peer_addr, u32 cipher,
				   const u8 *kdk,
				   size_t kdk_len)
{
	if (!wpa_auth->cb->set_kdk)
		return -1;
	return wpa_auth->cb->set_kdk(wpa_auth->cb_ctx, peer_addr,
				     cipher, kdk, kdk_len);
}
#endif /* CONFIG_DRIVER_BRCM */
#endif /* CONFIG_PASN */

static inline int wpa_auth_get_seqnum(struct wpa_authenticator *wpa_auth,
				      const u8 *addr, int idx, u8 *seq)
{
	int res;

	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_seqnum)
		return -1;
#ifdef CONFIG_TESTING_OPTIONS
	os_memset(seq, 0, WPA_KEY_RSC_LEN);
#endif /* CONFIG_TESTING_OPTIONS */
	res = wpa_auth->cb->get_seqnum(wpa_auth->cb_ctx, addr, idx, seq);
#ifdef CONFIG_TESTING_OPTIONS
	if (!addr && idx < 4 && wpa_auth->conf.gtk_rsc_override_set) {
		wpa_printf(MSG_DEBUG,
			   "TESTING: Override GTK RSC %016llx --> %016llx",
			   (long long unsigned) WPA_GET_LE64(seq),
			   (long long unsigned)
			   WPA_GET_LE64(wpa_auth->conf.gtk_rsc_override));
		os_memcpy(seq, wpa_auth->conf.gtk_rsc_override,
			  WPA_KEY_RSC_LEN);
	}
	if (!addr && idx >= 4 && idx <= 5 &&
	    wpa_auth->conf.igtk_rsc_override_set) {
		wpa_printf(MSG_DEBUG,
			   "TESTING: Override IGTK RSC %016llx --> %016llx",
			   (long long unsigned) WPA_GET_LE64(seq),
			   (long long unsigned)
			   WPA_GET_LE64(wpa_auth->conf.igtk_rsc_override));
		os_memcpy(seq, wpa_auth->conf.igtk_rsc_override,
			  WPA_KEY_RSC_LEN);
	}
#endif /* CONFIG_TESTING_OPTIONS */
	return res;
}

static inline int
wpa_auth_send_eapol(struct wpa_authenticator *wpa_auth, const u8 *addr,
		    const u8 *data, size_t data_len, int encrypt)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->send_eapol)
		return -1;
	return wpa_auth->cb->send_eapol(wpa_auth->cb_ctx, addr, data, data_len,
					encrypt);
}

#ifdef CONFIG_MESH
static inline int wpa_auth_start_ampe(struct wpa_authenticator *wpa_auth,
				      const u8 *addr)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->start_ampe)
		return -1;
	return wpa_auth->cb->start_ampe(wpa_auth->cb_ctx, addr);
}
#endif /* CONFIG_MESH */

static inline int wpa_auth_get_drv_flags(struct wpa_authenticator *wpa_auth,
					 u64 *drv_flags, u64 *drv_flags2)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_drv_flags)
		return -1;
	return wpa_auth->cb->get_drv_flags(wpa_auth->cb_ctx, drv_flags,
					   drv_flags2);
}

static bool wpa_auth_4way_handshake_offload(struct wpa_authenticator *wpa_auth)
{
	u64 drv_flags = 0, drv_flags2 = 0;

	return wpa_auth_get_drv_flags(wpa_auth, &drv_flags, &drv_flags2) == 0 &&
		(drv_flags2 &  WPA_DRIVER_FLAGS2_4WAY_HANDSHAKE_AP_PSK);
}

int wpa_auth_for_each_sta(struct wpa_authenticator *wpa_auth,
			  int (*cb)(struct wpa_state_machine *sm, void *ctx),
			  void *cb_ctx)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return 0;
	if (!wpa_auth->cb->for_each_sta)
		return 0;
	return wpa_auth->cb->for_each_sta(wpa_auth->cb_ctx, cb, cb_ctx);
}

int wpa_auth_for_each_auth(struct wpa_authenticator *wpa_auth,
			   int (*cb)(struct wpa_authenticator *a, void *ctx),
			   void *cb_ctx)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return 0;
	if (!wpa_auth->cb->for_each_auth)
		return 0;
	return wpa_auth->cb->for_each_auth(wpa_auth->cb_ctx, cb, cb_ctx);
}

void wpa_auth_store_ptksa(struct wpa_authenticator *wpa_auth,
			  const u8 *addr, int cipher,
			  u32 life_time, const struct wpa_ptk *ptk)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->store_ptksa)
		wpa_auth->cb->store_ptksa(wpa_auth->cb_ctx, addr, cipher,
					  life_time, ptk);
}

static void wpa_auth_remove_ptksa(struct wpa_authenticator *wpa_auth,
				  const u8 *addr, int cipher)
{
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->clear_ptksa)
		wpa_auth->cb->clear_ptksa(wpa_auth->cb_ctx, addr, cipher);
}

void wpa_auth_logger(struct wpa_authenticator *wpa_auth, const u8 *addr,
		     logger_level level, const char *txt)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return;
	if (!wpa_auth->cb->logger)
		return;
	wpa_auth->cb->logger(wpa_auth->cb_ctx, addr, level, txt);
}

void wpa_auth_vlogger(struct wpa_authenticator *wpa_auth, const u8 *addr,
		      logger_level level, const char *fmt, ...)
{
	char *format;
	int maxlen;
	va_list ap;

	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return;
	if (!wpa_auth->cb->logger)
		return;

	maxlen = os_strlen(fmt) + 100;
	format = os_malloc(maxlen);
	if (!format)
		return;

	va_start(ap, fmt);
	vsnprintf(format, maxlen, fmt, ap);
	va_end(ap);

	wpa_auth_logger(wpa_auth, addr, level, format);

	os_free(format);
}

static void wpa_sta_disconnect(struct wpa_authenticator *wpa_auth,
			       const u8 *addr, u16 reason)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return;
	if (!wpa_auth->cb->disconnect)
		return;
	wpa_printf(MSG_DEBUG, "wpa_sta_disconnect STA " MACSTR " (reason %u)",
		   MAC2STR(addr), reason);
	wpa_auth->cb->disconnect(wpa_auth->cb_ctx, addr, reason);
}

#ifdef CONFIG_OCV
static int wpa_channel_info(struct wpa_authenticator *wpa_auth,
			    struct wpa_channel_info *ci)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->channel_info)
		return -1;
	return wpa_auth->cb->channel_info(wpa_auth->cb_ctx, ci);
}
#endif /* CONFIG_OCV */

static int wpa_auth_update_vlan(struct wpa_authenticator *wpa_auth,
				const u8 *addr, int vlan_id)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->update_vlan)
		return -1;
	return wpa_auth->cb->update_vlan(wpa_auth->cb_ctx, addr, vlan_id);
}

static void wpa_rekey_gmk(void *eloop_ctx, void *timeout_ctx)
{
	struct wpa_authenticator *wpa_auth = eloop_ctx;

	if (random_get_bytes(wpa_auth->group->GMK, WPA_GMK_LEN)) {
		wpa_printf(MSG_ERROR,
			   "Failed to get random data for WPA initialization.");
	} else {
		wpa_auth_logger(wpa_auth, NULL, LOGGER_DEBUG, "GMK rekeyd");
		wpa_hexdump_key(MSG_DEBUG, "GMK",
				wpa_auth->group->GMK, WPA_GMK_LEN);
	}

	if (wpa_auth->conf.wpa_gmk_rekey) {
		eloop_register_timeout(wpa_auth->conf.wpa_gmk_rekey, 0,
				       wpa_rekey_gmk, wpa_auth, NULL);
	}
}

static void wpa_rekey_all_groups(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group, *next;

	wpa_auth_logger(wpa_auth, NULL, LOGGER_DEBUG, "rekeying GTK");
	group = wpa_auth->group;
	while (group) {
		wpa_printf(MSG_DEBUG, "GTK rekey start for authenticator ("
			   MACSTR "), group vlan %d",
			   MAC2STR(wpa_auth->addr), group->vlan_id);
		wpa_group_get(wpa_auth, group);

		group->GTKReKey = true;
		do {
			group->changed = false;
			wpa_group_sm_step(wpa_auth, group);
		} while (group->changed);

		next = group->next;
		wpa_group_put(wpa_auth, group);
		group = next;
	}
}

#ifdef CONFIG_IEEE80211BE

static void wpa_update_all_gtks(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group, *next;

	group = wpa_auth->group;
	while (group) {
		wpa_group_get(wpa_auth, group);

		wpa_group_update_gtk(wpa_auth, group);
		next = group->next;
		wpa_group_put(wpa_auth, group);
		group = next;
	}
}

static int wpa_update_all_gtks_cb(struct wpa_authenticator *wpa_auth, void *ctx)
{
	const u8 *mld_addr = ctx;

	if (!ether_addr_equal(wpa_auth->mld_addr, mld_addr))
		return 0;

	wpa_update_all_gtks(wpa_auth);
	return 0;
}

static int wpa_rekey_all_groups_cb(struct wpa_authenticator *wpa_auth,
				   void *ctx)
{
	const u8 *mld_addr = ctx;

	if (!ether_addr_equal(wpa_auth->mld_addr, mld_addr))
		return 0;

	wpa_rekey_all_groups(wpa_auth);
	return 0;
}

#endif /* CONFIG_IEEE80211BE */

static void wpa_rekey_gtk(void *eloop_ctx, void *timeout_ctx)
{
	struct wpa_authenticator *wpa_auth = eloop_ctx;

#ifdef CONFIG_IEEE80211BE
	if (wpa_auth->is_ml) {
		/* Non-primary ML authenticator eloop timer for group rekey is
		 * never started and shouldn't fire. Check and warn just in
		 * case. */
		if (!wpa_auth->primary_auth) {
			wpa_printf(MSG_DEBUG,
				   "RSN: Cannot start GTK rekey on non-primary ML authenticator");
			return;
		}

		/* Generate all the new group keys */
		wpa_auth_for_each_auth(wpa_auth, wpa_update_all_gtks_cb,
				       wpa_auth->mld_addr);

		/* Send all the generated group keys to the respective stations
		 * with group key handshake. */
		wpa_auth_for_each_auth(wpa_auth, wpa_rekey_all_groups_cb,
				       wpa_auth->mld_addr);
	} else {
		wpa_rekey_all_groups(wpa_auth);
	}
#else /* CONFIG_IEEE80211BE */
	wpa_rekey_all_groups(wpa_auth);
#endif /* CONFIG_IEEE80211BE */

	if (wpa_auth->conf.wpa_group_rekey) {
		eloop_register_timeout(wpa_auth->conf.wpa_group_rekey,
				       0, wpa_rekey_gtk, wpa_auth, NULL);
	}
}

static void wpa_rekey_ptk(void *eloop_ctx, void *timeout_ctx)
{
	struct wpa_authenticator *wpa_auth = eloop_ctx;
	struct wpa_state_machine *sm = timeout_ctx;

	/* Check if wpa_auth is still valid (not freed) */
	if (!WPA_AUTH_CB_CHECK(wpa_auth)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_rekey_ptk called with freed wpa_auth=%p",
			   wpa_auth);
		return;
	}

	/* Check if sm is still valid */
	if (!sm) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_rekey_ptk called with NULL sm");
		return;
	}

	/* Check if sm has been freed (addr will be all zeros after bin_clear_free) */
	if (is_zero_ether_addr(sm->addr)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_rekey_ptk called with freed sm=%p "
			   "(addr is all zeros) - timer fired after sm was freed",
			   sm);
		return;
	}

	/* Validate sm->wpa_auth matches the timer's wpa_auth.
	 * If sm was freed and reallocated for a different station, this will catch it. */
	if (sm->wpa_auth != wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_rekey_ptk: sm->wpa_auth (%p) != timer wpa_auth (%p) - "
			   "sm was freed and reallocated for different station/interface! "
			   "Ignoring stale timer (sm=%p, sm->addr=" MACSTR ")",
			   sm->wpa_auth, wpa_auth, sm, MAC2STR(sm->addr));
		return;
	}

	wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"rekeying PTK");
	wpa_request_new_ptk(sm);
	wpa_sm_step(sm);
}

void wpa_auth_set_ptk_rekey_timer(struct wpa_state_machine *sm)
{
	if (sm && sm->wpa_auth->conf.wpa_ptk_rekey) {
		wpa_printf(MSG_DEBUG, "WPA: Start PTK rekeying timer for "
			   MACSTR " (%d seconds)",
			   MAC2STR(wpa_auth_get_spa(sm)),
			   sm->wpa_auth->conf.wpa_ptk_rekey);
		eloop_cancel_timeout(wpa_rekey_ptk, ELOOP_ALL_CTX, sm);
		eloop_register_timeout(sm->wpa_auth->conf.wpa_ptk_rekey, 0,
				       wpa_rekey_ptk, sm->wpa_auth, sm);
	}
}

static int wpa_auth_pmksa_clear_cb(struct wpa_state_machine *sm, void *ctx)
{
	if (sm->pmksa == ctx)
		sm->pmksa = NULL;
	return 0;
}

static void wpa_auth_pmksa_free_cb(struct rsn_pmksa_cache_entry *entry,
				   void *ctx)
{
	struct wpa_authenticator *wpa_auth = ctx;

#ifdef CONFIG_DRIVER_BRCM_MLO
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return;
#endif /* CONFIG_DRIVER_BRCM_MLO */

	wpa_auth_for_each_sta(wpa_auth, wpa_auth_pmksa_clear_cb, entry);

	/* Remove matching PMKID from the driver, if it had been added, e.g.,
	 * by external SAE authentication */
	if (WPA_AUTH_CB_CHECK(wpa_auth) && wpa_auth->cb->remove_pmkid)
		wpa_auth->cb->remove_pmkid(wpa_auth->cb_ctx, entry->spa,
					   entry->pmkid);
}

static int wpa_group_init_gmk_and_counter(struct wpa_authenticator *wpa_auth,
					  struct wpa_group *group)
{
	u8 buf[ETH_ALEN + 8 + sizeof(unsigned long)];
	u8 rkey[32];
	unsigned long ptr;

	if (random_get_bytes(group->GMK, WPA_GMK_LEN) < 0)
		return -1;
	wpa_hexdump_key(MSG_DEBUG, "GMK", group->GMK, WPA_GMK_LEN);

	/*
	 * Counter = PRF-256(Random number, "Init Counter",
	 *                   Local MAC Address || Time)
	 */
	os_memcpy(buf, wpa_auth->addr, ETH_ALEN);
	wpa_get_ntp_timestamp(buf + ETH_ALEN);
	ptr = (unsigned long) group;
	os_memcpy(buf + ETH_ALEN + 8, &ptr, sizeof(ptr));
#ifdef TEST_FUZZ
	os_memset(buf + ETH_ALEN, 0xab, 8);
	os_memset(buf + ETH_ALEN + 8, 0xcd, sizeof(ptr));
#endif /* TEST_FUZZ */
	if (random_get_bytes(rkey, sizeof(rkey)) < 0)
		return -1;

	if (sha1_prf(rkey, sizeof(rkey), "Init Counter", buf, sizeof(buf),
		     group->Counter, WPA_NONCE_LEN) < 0)
		return -1;
	wpa_hexdump_key(MSG_DEBUG, "Key Counter",
			group->Counter, WPA_NONCE_LEN);

	return 0;
}

#ifdef CONFIG_DRIVER_BRCM_CLASSID
static struct wpa_group * wpa_group_init_classid(struct wpa_authenticator *wpa_auth,
					 int class_id, int delay_init)
{
	struct wpa_group *group;

	group = os_zalloc(sizeof(struct wpa_group));
	if (!group)
		return NULL;

	group->GTKAuthenticator = true;
	group->class_id = class_id;
	group->GTK_len = wpa_cipher_key_len(wpa_auth->conf.wpa_group);

	if (random_pool_ready() != 1) {
		wpa_printf(MSG_INFO,
			   "WPA: Not enough entropy in random pool for secure operations - update keys later when the first station connects");
	}

	/*
	 * Set initial GMK/Counter value here. The actual values that will be
	 * used in negotiations will be set once the first station tries to
	 * connect. This allows more time for collecting additional randomness
	 * on embedded devices.
	 */
	if (wpa_group_init_gmk_and_counter(wpa_auth, group) < 0) {
		wpa_printf(MSG_ERROR,
			   "Failed to get random data for WPA initialization.");
		os_free(group);
		return NULL;
	}

	group->GInit = true;
	if (delay_init) {
		wpa_printf(MSG_DEBUG,
			   "WPA: Delay group state machine start until Beacon frames have been configured");
		/* Initialization is completed in wpa_init_keys(). */
	} else {
		wpa_group_sm_step(wpa_auth, group);
		group->GInit = false;
		wpa_group_sm_step(wpa_auth, group);
	}

	return group;
}
#endif /* CONFIG_DRIVER_BRCM_CLASSID */

static struct wpa_group * wpa_group_init(struct wpa_authenticator *wpa_auth,
					 int vlan_id, int delay_init)
{
	struct wpa_group *group;

	group = os_zalloc(sizeof(struct wpa_group));
	if (!group)
		return NULL;

	group->GTKAuthenticator = true;
	group->vlan_id = vlan_id;
	group->GTK_len = wpa_cipher_key_len(wpa_auth->conf.wpa_group);

	if (random_pool_ready() != 1) {
		wpa_printf(MSG_INFO,
			   "WPA: Not enough entropy in random pool for secure operations - update keys later when the first station connects");
	}

	/*
	 * Set initial GMK/Counter value here. The actual values that will be
	 * used in negotiations will be set once the first station tries to
	 * connect. This allows more time for collecting additional randomness
	 * on embedded devices.
	 */
	if (wpa_group_init_gmk_and_counter(wpa_auth, group) < 0) {
		wpa_printf(MSG_ERROR,
			   "Failed to get random data for WPA initialization.");
		os_free(group);
		return NULL;
	}

	group->GInit = true;
	if (delay_init) {
		wpa_printf(MSG_DEBUG,
			   "WPA: Delay group state machine start until Beacon frames have been configured");
		/* Initialization is completed in wpa_init_keys(). */
	} else {
		wpa_group_sm_step(wpa_auth, group);
		group->GInit = false;
		wpa_group_sm_step(wpa_auth, group);
	}

	return group;
}

static void wpa_deinit_groups(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group, *prev;

	group = wpa_auth->group;
	while (group) {
		prev = group;
		group = group->next;
		bin_clear_free(prev, sizeof(*prev));
	}
}

/**
 * wpa_init - Initialize WPA authenticator
 * @addr: Authenticator address
 * @conf: Configuration for WPA authenticator
 * @cb: Callback functions for WPA authenticator
 * Returns: Pointer to WPA authenticator data or %NULL on failure
 */
struct wpa_authenticator * wpa_init(const u8 *addr,
				    struct wpa_auth_config *conf,
				    const struct wpa_auth_callbacks *cb,
				    void *cb_ctx)
{
	struct wpa_authenticator *wpa_auth;

	wpa_auth = os_zalloc(sizeof(struct wpa_authenticator));
	if (!wpa_auth)
		return NULL;

	os_memcpy(wpa_auth->addr, addr, ETH_ALEN);
	os_memcpy(&wpa_auth->conf, conf, sizeof(*conf));

#ifdef CONFIG_IEEE80211BE
	if (conf->mld_addr) {
		wpa_auth->is_ml = true;
		wpa_auth->link_id = conf->link_id;
		wpa_auth->primary_auth = !conf->first_link_auth;
		os_memcpy(wpa_auth->mld_addr, conf->mld_addr, ETH_ALEN);
	}
#endif /* CONFIG_IEEE80211BE */

	wpa_auth->cb = cb;
	wpa_auth->cb_ctx = cb_ctx;

	if (wpa_auth_gen_wpa_ie(wpa_auth)) {
		wpa_printf(MSG_ERROR, "Could not generate WPA IE.");
		goto fail;
	}

	wpa_auth->group = wpa_group_init(wpa_auth, 0, 1);
	if (!wpa_auth->group)
		goto fail;

	/* Per-link PMKSA cache */
	wpa_auth->pmksa = pmksa_cache_auth_init(wpa_auth_pmksa_free_cb,
						wpa_auth);
	if (!wpa_auth->pmksa) {
		wpa_printf(MSG_ERROR, "PMKSA cache initialization failed.");
		goto fail;
	}

#ifdef CONFIG_IEEE80211BE
	/* MLD-level PMKSA cache */
	if (wpa_auth->is_ml && wpa_auth->primary_auth) {
#ifdef CONFIG_DRIVER_BRCM_MLO
		/* Sibling sharing: Check if existing sibling cache first, then create if needed */
		struct wpa_get_link_auth_ctx ctx;
		struct wpa_authenticator *pa;

		ctx.addr = wpa_auth->mld_addr;
		ctx.wpa_auth = NULL;

		wpa_auth_for_each_auth(wpa_auth, wpa_find_sibling_ml_pmksa_cb, &ctx);
		pa = ctx.wpa_auth;

		if (pa && pa->ml_pmksa) {
			/* Adopt existing sibling ML PMKSA cache */
			wpa_auth->ml_pmksa = pa->ml_pmksa;

			/* Get old context owner before changing it */
			struct wpa_authenticator *old_ctx = pmksa_cache_auth_get_ctx(wpa_auth->ml_pmksa);

			/* As new primary, take over context ownership */
			pmksa_cache_auth_set_ctx(wpa_auth->ml_pmksa, wpa_auth);

			/* Demote old primary to secondary */
			if (old_ctx && old_ctx != wpa_auth && old_ctx->primary_auth) {
				old_ctx->primary_auth = false;
			}
		} else {
			/* No existing cache found, create new one */
			wpa_auth->ml_pmksa = pmksa_cache_auth_init(
				wpa_auth_pmksa_free_cb, wpa_auth);
			if (!wpa_auth->ml_pmksa) {
				wpa_printf(MSG_ERROR,
					   "MLD-level PMKSA cache initialization failed.");
				goto fail;
			}
		}
#else
		wpa_auth->ml_pmksa = pmksa_cache_auth_init(
			wpa_auth_pmksa_free_cb, wpa_auth);
		if (!wpa_auth->ml_pmksa) {
			wpa_printf(MSG_ERROR,
				   "MLD-level PMKSA cache initialization failed.");
			goto fail;
		}
#endif /* CONFIG_DRIVER_BRCM_MLO */
	} else if (wpa_auth->is_ml) {
		/* Secondary authenticator - get ML PMKSA from primary or sibling */
#ifdef CONFIG_DRIVER_BRCM_MLO
		/* Sibling sharing: Look for ANY sibling with existing cache */
		struct wpa_get_link_auth_ctx ctx;
		struct wpa_authenticator *pa;

		ctx.addr = wpa_auth->mld_addr;
		ctx.wpa_auth = NULL;

		wpa_auth_for_each_auth(wpa_auth, wpa_find_sibling_ml_pmksa_cb, &ctx);
		pa = ctx.wpa_auth;

		if (!pa) {
			wpa_printf(MSG_ERROR,
				   "Could not find sibling with ML PMKSA cache.");
			goto fail;
		}
		wpa_auth->ml_pmksa = pa->ml_pmksa;

		/* Secondary adopts cache as-is, doesn't change context ownership */
#else
		struct wpa_authenticator *pa = wpa_get_primary_auth(wpa_auth);

		if (!pa) {
			wpa_printf(MSG_ERROR,
				   "Could not find primary authenticator.");
			goto fail;
		}
		wpa_auth->ml_pmksa = pa->ml_pmksa;
#endif /* CONFIG_DRIVER_BRCM_MLO */
	}
#endif /* CONFIG_IEEE80211BE */

#ifdef CONFIG_DRIVER_BRCM_UHR
	/* SMD-level PMKSA cache initialization */
	if (!is_zero_ether_addr(conf->uhr_sbt_smd_id)) {
		os_memcpy(wpa_auth->smd_id, conf->uhr_sbt_smd_id, ETH_ALEN);
		wpa_auth->smd_enabled = true;

		/* Only the primary authenticator creates the cache;
		 * other links in the same MLD share via pointer.
		 */
		if (!wpa_auth->is_ml || wpa_auth->primary_auth) {
			wpa_auth->smd_pmksa = pmksa_cache_auth_init(
				wpa_auth_pmksa_free_cb, wpa_auth);
			if (!wpa_auth->smd_pmksa) {
				wpa_printf(MSG_ERROR,
					   "SMD-level PMKSA cache initialization failed");
				goto fail;
			}
			wpa_printf(MSG_DEBUG,
				   "SMD: Initialized SMD PMKSA cache for "
				   "SMD_ID=" MACSTR,
				   MAC2STR(wpa_auth->smd_id));
		} else if (wpa_auth->is_ml) {
			struct wpa_authenticator *pa =
				wpa_get_primary_auth(wpa_auth);
			if (pa && pa->smd_pmksa)
				wpa_auth->smd_pmksa = pa->smd_pmksa;
		}
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */

#ifdef CONFIG_IEEE80211R_AP
#if defined(CONFIG_IEEE80211BE) && defined(CONFIG_DRIVER_BRCM_MLO_FBT)
	/*
	 * For MLD links, share ft_pmk_cache across all links so PMK-R0 stored
	 * on any link is visible from all links. This is required when an FT
	 * Auth arrives on a different link than the one that handled the initial
	 * SAE association (e.g., APUT->AP1->APUT re-roam).
	 */
	if (wpa_auth->is_ml) {
		/* Look for ANY sibling MLD auth that already has a live cache */
		struct wpa_get_link_auth_ctx ctx;
		struct wpa_authenticator *pa;

		ctx.addr = wpa_auth->mld_addr;
		ctx.wpa_auth = NULL;

		wpa_auth_for_each_auth(wpa_auth, wpa_find_sibling_cache_cb, &ctx);
		pa = ctx.wpa_auth;

		if (pa && pa->ft_pmk_cache) {
			/* Adopt existing sibling cache */
			wpa_auth->ft_pmk_cache = pa->ft_pmk_cache;
			wpa_printf(MSG_DEBUG,
				   "FT: MLD link %u adopting ft_pmk_cache from link %u",
				   wpa_auth->link_id, pa->link_id);
		} else {
			/* No existing cache found, create new one */
			wpa_auth->ft_pmk_cache = wpa_ft_pmk_cache_init();
			wpa_printf(MSG_DEBUG,
				   "FT: MLD link %u creating new ft_pmk_cache",
				   wpa_auth->link_id);
		}
	} else {
		/* Non-MLD: always create own private cache */
		wpa_auth->ft_pmk_cache = wpa_ft_pmk_cache_init();
	}
#else /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO_FBT */
	wpa_auth->ft_pmk_cache = wpa_ft_pmk_cache_init();
#endif /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO_FBT */
	if (!wpa_auth->ft_pmk_cache) {
		wpa_printf(MSG_ERROR, "FT PMK cache initialization failed.");
		goto fail;
	}
#endif /* CONFIG_IEEE80211R_AP */

	if (wpa_auth->conf.wpa_gmk_rekey) {
		eloop_register_timeout(wpa_auth->conf.wpa_gmk_rekey, 0,
				       wpa_rekey_gmk, wpa_auth, NULL);
	}

#ifdef CONFIG_IEEE80211BE
	/* For AP MLD, run group rekey timer only on one link (first) and
	 * whenever it fires do rekey on all associated ML links in one shot.
	 */
	if ((!wpa_auth->is_ml || !conf->first_link_auth) &&
	    wpa_auth->conf.wpa_group_rekey) {
#else /* CONFIG_IEEE80211BE */
	if (wpa_auth->conf.wpa_group_rekey) {
#endif /* CONFIG_IEEE80211BE */
		eloop_register_timeout(wpa_auth->conf.wpa_group_rekey, 0,
				       wpa_rekey_gtk, wpa_auth, NULL);
	}

#ifdef CONFIG_P2P
	if (WPA_GET_BE32(conf->ip_addr_start)) {
		int count = WPA_GET_BE32(conf->ip_addr_end) -
			WPA_GET_BE32(conf->ip_addr_start) + 1;
		if (count > 1000)
			count = 1000;
		if (count > 0)
			wpa_auth->ip_pool = bitfield_alloc(count);
	}
#endif /* CONFIG_P2P */

	if (conf->tx_bss_auth && conf->beacon_prot) {
		conf->tx_bss_auth->non_tx_beacon_prot = true;
		if (!conf->tx_bss_auth->conf.beacon_prot)
			conf->tx_bss_auth->conf.beacon_prot = true;
		if (!conf->tx_bss_auth->conf.group_mgmt_cipher)
			conf->tx_bss_auth->conf.group_mgmt_cipher =
				conf->group_mgmt_cipher;
	}

	return wpa_auth;

fail:
	wpa_deinit_groups(wpa_auth);
	os_free(wpa_auth->wpa_ie);
	pmksa_cache_auth_deinit(wpa_auth->pmksa);
#ifdef CONFIG_IEEE80211BE
	if (wpa_auth->primary_auth)
		pmksa_cache_auth_deinit(wpa_auth->ml_pmksa);
#endif /* CONFIG_IEEE80211BE */
	os_free(wpa_auth);
	return NULL;
}

int wpa_init_keys(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group = wpa_auth->group;

	wpa_printf(MSG_DEBUG,
		   "WPA: Start group state machine to set initial keys");
	wpa_group_sm_step(wpa_auth, group);
	group->GInit = false;
	wpa_group_sm_step(wpa_auth, group);
	if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		return -1;
	return 0;
}

static void wpa_auth_free_conf(struct wpa_auth_config *conf)
{
#ifdef CONFIG_TESTING_OPTIONS
	wpabuf_free(conf->eapol_m1_elements);
	conf->eapol_m1_elements = NULL;
	wpabuf_free(conf->eapol_m3_elements);
	conf->eapol_m3_elements = NULL;
#endif /* CONFIG_TESTING_OPTIONS */
}

/**
 * wpa_deinit - Deinitialize WPA authenticator
 * @wpa_auth: Pointer to WPA authenticator data from wpa_init()
 */
void wpa_deinit(struct wpa_authenticator *wpa_auth)
{
#ifdef CONFIG_IEEE80211BE
	struct wpa_authenticator *next_pa;
#endif /* CONFIG_IEEE80211BE */

	wpa_printf(MSG_INFO,
		   "WPA: wpa_deinit called for wpa_auth=%p (cb=%p, cb_ctx=%p)",
		   wpa_auth, wpa_auth ? wpa_auth->cb : NULL,
		   wpa_auth ? wpa_auth->cb_ctx : NULL);

	eloop_cancel_timeout(wpa_rekey_gmk, wpa_auth, NULL);
	eloop_cancel_timeout(wpa_rekey_gtk, wpa_auth, NULL);
	eloop_cancel_timeout(wpa_send_eapol_timeout, wpa_auth, ELOOP_ALL_CTX);
	eloop_cancel_timeout(wpa_rekey_ptk, wpa_auth, ELOOP_ALL_CTX);

#ifdef CONFIG_IEEE80211BE
	/* Clear all references to this wpa_auth from all stations' MLD links
	 * before freeing it. This prevents dangling pointers. */
	if (wpa_auth->cb && wpa_auth->cb->for_each_sta) {
		wpa_auth->cb->for_each_sta(wpa_auth->cb_ctx,
					   wpa_clear_link_auth_ref_cb,
					   wpa_auth);
	}
#endif /* CONFIG_IEEE80211BE */

	pmksa_cache_auth_deinit(wpa_auth->pmksa);

#ifdef CONFIG_IEEE80211BE
#ifdef CONFIG_DRIVER_BRCM_MLO
	if (wpa_auth->is_ml) {
		/* Enhanced ML PMKSA handling: check if this wpa_auth owns the ml_pmksa context */
		if (wpa_auth->ml_pmksa && pmksa_cache_auth_get_ctx(wpa_auth->ml_pmksa) == wpa_auth) {
			next_pa = wpa_get_primary_auth(wpa_auth);

			if (!next_pa || next_pa == wpa_auth) {
				/* Deinit PMKSA entry list if last context owner */
				pmksa_cache_auth_deinit(wpa_auth->ml_pmksa);
			} else {
				/* Transfer context to next primary authenticator */
				pmksa_cache_auth_set_ctx(next_pa->ml_pmksa, next_pa);
				if (next_pa->conf.wpa_group_rekey)
					eloop_register_timeout(
						next_pa->conf.wpa_group_rekey,
						0, wpa_rekey_gtk, next_pa, NULL);
			}
		}
	}
#else
	if (wpa_auth->is_ml && wpa_auth->primary_auth) {
		next_pa = WPA_AUTH_CB_CHECK(wpa_auth) ? wpa_auth->cb->next_primary_auth(wpa_auth->cb_ctx) : NULL;

		if (!next_pa) {
			/* Deinit PMKSA entry list if last link */
			pmksa_cache_auth_deinit(wpa_auth->ml_pmksa);
		} else {
			/* Assign ML primary authenticator to the next link
			 * authenticator and start rekey timer.
			 */
			next_pa->primary_auth = true;
			pmksa_cache_auth_set_ctx(next_pa->ml_pmksa, next_pa);
			if (next_pa->conf.wpa_group_rekey)
				eloop_register_timeout(
					next_pa->conf.wpa_group_rekey,
					0, wpa_rekey_gtk, next_pa, NULL);
		}
	}
#endif /* CONFIG_DRIVER_BRCM_MLO */
#endif /* CONFIG_IEEE80211BE */

#ifdef CONFIG_DRIVER_BRCM_UHR
	if (wpa_auth->smd_enabled &&
	    (!wpa_auth->is_ml || wpa_auth->primary_auth))
		pmksa_cache_auth_deinit(wpa_auth->smd_pmksa);
#endif /* CONFIG_DRIVER_BRCM_UHR */

#ifdef CONFIG_IEEE80211R_AP
#if defined(CONFIG_IEEE80211BE) && defined(CONFIG_DRIVER_BRCM_MLO_FBT)
	/*
	 * For MLD, ft_pmk_cache ownership: only primary authenticator with no successor frees.
	 * Non-primary links never free the shared cache.
	 */
	if (!wpa_auth->is_ml) {
		/* Non-MLD: always free. */
		wpa_ft_pmk_cache_deinit(wpa_auth->ft_pmk_cache);
	} else if (wpa_auth->primary_auth && !next_pa) {
		/* MLD primary with no successor: free the shared cache. */
		wpa_ft_pmk_cache_deinit(wpa_auth->ft_pmk_cache);
	}
	/* MLD non-primary or primary with successor: borrowed pointer, do not free. */
#else /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO_FBT */
	wpa_ft_pmk_cache_deinit(wpa_auth->ft_pmk_cache);
#endif /* CONFIG_IEEE80211BE && CONFIG_DRIVER_BRCM_MLO_FBT */
	wpa_auth->ft_pmk_cache = NULL;
	wpa_ft_deinit(wpa_auth);
#endif /* CONFIG_IEEE80211R_AP */

#ifdef CONFIG_P2P
	bitfield_free(wpa_auth->ip_pool);
#endif /* CONFIG_P2P */

	os_free(wpa_auth->wpa_ie);
#ifdef CONFIG_DRIVER_BRCM
	os_free(wpa_auth->security_profile_ie);
	wpa_auth->security_profile_ie = NULL;
	wpa_auth->security_profile_ie_len = 0;
#endif /* CONFIG_DRIVER_BRCM */
	wpa_deinit_groups(wpa_auth);
	wpa_auth_free_conf(&wpa_auth->conf);

	/* Explicitly NULL out callbacks before freeing to help detect use-after-free */
	wpa_auth->cb = NULL;
	wpa_auth->cb_ctx = NULL;
	wpa_printf(MSG_INFO,
		   "WPA: wpa_auth=%p callbacks cleared, freeing structure",
		   wpa_auth);

	/* Zero out the entire structure before freeing to help detect use-after-free.
	 * This ensures any dangling pointers will reliably see NULL values. */
	os_memset(wpa_auth, 0, sizeof(*wpa_auth));
	os_free(wpa_auth);
}

/**
 * wpa_reconfig - Update WPA authenticator configuration
 * @wpa_auth: Pointer to WPA authenticator data from wpa_init()
 * @conf: Configuration for WPA authenticator
 */
int wpa_reconfig(struct wpa_authenticator *wpa_auth,
		 struct wpa_auth_config *conf)
{
	struct wpa_group *group;

	if (!wpa_auth)
		return 0;

	wpa_auth_free_conf(&wpa_auth->conf);
	os_memcpy(&wpa_auth->conf, conf, sizeof(*conf));
#ifdef CONFIG_DRIVER_BRCM_MLO
	/* mld addr can change if mld_unit is reconfigured */
	if (conf->mld_addr) {
		os_memcpy(wpa_auth->mld_addr, conf->mld_addr, ETH_ALEN);
	}
	/* link ID is 0 for pseudo MLO. So, if an AUX is converted to pseudo or
	 * vice versa, the link ID should be updated accordingly
	 */
	wpa_auth->link_id = conf->link_id;
#endif /* CONFIG_DRIVER_BRCM_MLO */
	if (wpa_auth_gen_wpa_ie(wpa_auth)) {
		wpa_printf(MSG_ERROR, "Could not generate WPA IE.");
		return -1;
	}

	/*
	 * Reinitialize GTK to make sure it is suitable for the new
	 * configuration.
	 */
	group = wpa_auth->group;
	group->GTK_len = wpa_cipher_key_len(wpa_auth->conf.wpa_group);
	group->GInit = true;
	wpa_group_sm_step(wpa_auth, group);
	group->GInit = false;
	wpa_group_sm_step(wpa_auth, group);

	return 0;
}

struct wpa_state_machine *
wpa_auth_sta_init(struct wpa_authenticator *wpa_auth, const u8 *addr,
		  const u8 *p2p_dev_addr)
{
	struct wpa_state_machine *sm;

	if (wpa_auth == NULL) {
		wpa_printf(MSG_INFO, "wpa_auth_sta_init: wpa_auth is NULL");
		return NULL;
	}

	if (wpa_auth->group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		return NULL;

	sm = os_zalloc(sizeof(struct wpa_state_machine));
	if (!sm)
		return NULL;
	os_memcpy(sm->addr, addr, ETH_ALEN);
	if (p2p_dev_addr)
		os_memcpy(sm->p2p_dev_addr, p2p_dev_addr, ETH_ALEN);

	sm->wpa_auth = wpa_auth;
	sm->group = wpa_auth->group;
	wpa_group_get(sm->wpa_auth, sm->group);
#ifdef CONFIG_IEEE80211BE
	sm->mld_assoc_link_id = -1;
#endif /* CONFIG_IEEE80211BE */

	return sm;
}

#ifdef CONFIG_ENC_ASSOC
void wpa_store_eppke_pmk_ptk_sm(struct wpa_state_machine *sm,
				const struct wpa_ptk *ptk, const u8 *pmk,
				size_t pmk_len)
{
	os_memcpy(&sm->PTK, ptk, sizeof(struct wpa_ptk));
	os_memcpy(sm->PMK, pmk, pmk_len);
	sm->pmk_len = pmk_len;
	sm->PTK_valid = true;
	sm->pairwise_set = true;
	sm->hash_alg = ptk->hash_alg;
#ifdef CONFIG_DRIVER_BRCM_UHR
	if (ptk->smd_kdk_len > 0) {
		os_memcpy(sm->smd_kdk, ptk->smd_kdk, ptk->smd_kdk_len);
		sm->smd_kdk_len = ptk->smd_kdk_len;
		sm->PTK.ptk_len -= sm->PTK.smd_kdk_len;
		forced_memzero(sm->PTK.smd_kdk, sm->PTK.smd_kdk_len);
		sm->PTK.smd_kdk_len = 0;
		wpa_printf(MSG_DEBUG,
			   "WPA: EPPKE Per-AP MLD PTK: SMD_KDK (%zu bytes) "
			   "stored on SM for STA " MACSTR,
			   sm->smd_kdk_len, MAC2STR(sm->addr));
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
}
#endif /* CONFIG_ENC_ASSOC */

int wpa_auth_sta_associated(struct wpa_authenticator *wpa_auth,
			    struct wpa_state_machine *sm)
{
	if (!wpa_auth || !wpa_auth->conf.wpa || !sm)
		return -1;

#ifdef CONFIG_ENC_ASSOC
	if (sm->auth_alg == WLAN_AUTH_EPPKE) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"EPPKE authentication already completed - do not start 4-way handshake");
		/* Go to PTKINITDONE state to allow GTK rekeying */
		sm->wpa_ptk_state = WPA_PTK_PTKINITDONE;
		sm->Pair = true;
		return 0;
	}
#endif /* CONFIG_ENC_ASSOC */
#ifdef CONFIG_IEEE8021X_AUTH
	if (wpa_auth->conf.assoc_frame_encryption &&
	    sm->auth_alg == WLAN_AUTH_802_1X &&
	    ieee802_11_rsnx_capab(sm->rsnxe,
				  WLAN_RSNX_CAPAB_ASSOC_FRAME_ENCRYPTION)) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"IEEE 802.1X (EAP) over Authentication frames already completed - do not start 4-way handshake");
		sm->wpa_ptk_state = WPA_PTK_PTKINITDONE;
		sm->Pair = true;
		return 0;
	}
#endif /* CONFIG_IEEE8021X_AUTH */

#ifdef CONFIG_IEEE80211R_AP
	if (sm->ft_completed) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"FT authentication already completed - do not start 4-way handshake");
		/* Go to PTKINITDONE state to allow GTK rekeying */
		sm->wpa_ptk_state = WPA_PTK_PTKINITDONE;
		sm->Pair = true;
		return 0;
	}
#endif /* CONFIG_IEEE80211R_AP */

#ifdef CONFIG_FILS
	if (sm->fils_completed) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"FILS authentication already completed - do not start 4-way handshake");
		/* Go to PTKINITDONE state to allow GTK rekeying */
		sm->wpa_ptk_state = WPA_PTK_PTKINITDONE;
		sm->Pair = true;
		return 0;
	}
#endif /* CONFIG_FILS */

	if (sm->started) {
		os_memset(&sm->key_replay, 0, sizeof(sm->key_replay));
		sm->ReAuthenticationRequest = true;
		return wpa_sm_step(sm);
	}

	wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"start authentication");
	sm->started = 1;

	sm->Init = true;
	if (wpa_sm_step(sm) == 1)
		return 1; /* should not really happen */
	sm->Init = false;

	if (wpa_auth_4way_handshake_offload(sm->wpa_auth))
		wpa_auth_logger(wpa_auth, sm->addr, LOGGER_DEBUG,
				"Skip EAPOL for 4-way handshake offload case");
	else
		sm->AuthenticationRequest = true;

	return wpa_sm_step(sm);
}

void wpa_auth_sta_no_wpa(struct wpa_state_machine *sm)
{
	/* WPA/RSN was not used - clear WPA state. This is needed if the STA
	 * reassociates back to the same AP while the previous entry for the
	 * STA has not yet been removed. */
	if (!sm)
		return;

	sm->wpa_key_mgmt = 0;
}

static void wpa_free_sta_sm(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	int link_id;
#endif /* CONFIG_IEEE80211BE */
	bool wpa_auth_valid;

	wpa_printf(MSG_INFO,
		   "WPA: wpa_free_sta_sm: FREEING sm=%p, sm->addr=" MACSTR ", sm->wpa_auth=%p",
		   sm, MAC2STR(wpa_auth_get_spa(sm)), sm->wpa_auth);

	/* Check if sm->wpa_auth is valid before accessing it.
	 * If wpa_auth was freed, we must not access wpa_auth->ip_pool or wpa_auth->group. */
	wpa_auth_valid = sm->wpa_auth && WPA_AUTH_CB_CHECK(sm->wpa_auth);
	if (!wpa_auth_valid) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_free_sta_sm: sm->wpa_auth=%p is invalid/freed - "
			   "skipping wpa_auth-dependent cleanup to prevent crash",
			   sm->wpa_auth);
	}

#ifdef CONFIG_P2P
	if (wpa_auth_valid && WPA_GET_BE32(sm->ip_addr)) {
		wpa_printf(MSG_DEBUG,
			   "P2P: Free assigned IP address %u.%u.%u.%u from "
			   MACSTR " (bit %u)",
			   sm->ip_addr[0], sm->ip_addr[1],
			   sm->ip_addr[2], sm->ip_addr[3],
			   MAC2STR(wpa_auth_get_spa(sm)),
			   sm->ip_addr_bit);
		bitfield_clear(sm->wpa_auth->ip_pool, sm->ip_addr_bit);
	}
#endif /* CONFIG_P2P */
	if (wpa_auth_valid && sm->GUpdateStationKeys)
		wpa_gkeydone_sta(sm);
#ifdef CONFIG_IEEE80211R_AP
	os_free(sm->assoc_resp_ftie);
	wpabuf_free(sm->ft_pending_req_ies);
#endif /* CONFIG_IEEE80211R_AP */
	os_free(sm->last_rx_eapol_key);
	os_free(sm->wpa_ie);
	os_free(sm->rsnxe);
	os_free(sm->rsn_selection);
#ifdef CONFIG_IEEE80211BE
	if (wpa_auth_valid) {
		for_each_sm_auth(sm, link_id) {
			struct wpa_authenticator *wpa_auth;

			wpa_auth = sm->mld_links[link_id].wpa_auth;
			sm->mld_links[link_id].wpa_auth = NULL;
			sm->mld_links[link_id].valid = false;
			if (wpa_auth && WPA_AUTH_CB_CHECK(wpa_auth))
				wpa_group_put(wpa_auth, wpa_auth->group);
		}
	}
#endif /* CONFIG_IEEE80211BE */
	if (wpa_auth_valid)
		wpa_group_put(sm->wpa_auth, sm->group);
#ifdef CONFIG_DPP2
	wpabuf_clear_free(sm->dpp_z);
#endif /* CONFIG_DPP2 */
	wpabuf_free(sm->sae_pw_id);
#ifdef CONFIG_DRIVER_BRCM_MLO_FBT
	os_free(sm->ft_ds_cached_req_body);
	sm->ft_ds_cached_req_body = NULL;
	sm->ft_ds_cached_req_body_len = 0;
	os_free(sm->ft_ds_cached_resp_ies);
	sm->ft_ds_cached_resp_ies = NULL;
	sm->ft_ds_cached_resp_ies_len = 0;
#endif /* CONFIG_DRIVER_BRCM_MLO_FBT */
	bin_clear_free(sm, sizeof(*sm));
}

#ifdef CONFIG_DRIVER_BRCM
/**
 * is_sta_wpa_sm_valid - Check if sta->wpa_sm is valid and belongs to this sta
 * @sta: Station info
 * Returns: true if wpa_sm is valid and belongs to this sta, false otherwise
 *
 * This function validates sta->wpa_sm by checking if the MAC address stored
 * in wpa_sm matches the MAC address in sta. If they don't match, it means
 * wpa_sm was freed and reallocated for a different station.
 */
bool is_sta_wpa_sm_valid(const struct sta_info *sta)
{
	const u8 *wpa_sm_addr;
	if (!sta || !sta->wpa_sm)
		return false;
	wpa_sm_addr = wpa_auth_get_spa(sta->wpa_sm);
	/* Check if wpa_sm->addr matches sta->addr.
	 * If they don't match, wpa_sm was freed and reallocated for a different station. */
	if (!ether_addr_equal(wpa_sm_addr, sta->addr)) {
		wpa_printf(MSG_ERROR,
			   "is_sta_wpa_sm_valid: sta->wpa_sm->addr (" MACSTR ") != sta->addr (" MACSTR ") - "
			   "wpa_sm was freed and reallocated for different station!",
			   MAC2STR(wpa_sm_addr), MAC2STR(sta->addr));
		return false;
	}
	return true;
}

int wpa_auth_get_mld_assoc_link_id(struct wpa_state_machine *sm)
{
	if (!sm)
		return -1;
#ifdef CONFIG_IEEE80211BE
	return sm->mld_assoc_link_id;
#else
	return -1;
#endif /* CONFIG_IEEE80211BE */
}
#endif /* CONFIG_DRIVER_BRCM */
#ifdef CONFIG_DRIVER_BRCM_UHR /* Per-SMD PTK support */
void wpa_auth_set_smd_id(struct wpa_state_machine *sm, const u8 *smd_id,
			 u8 smd_cap)
{
	if (!sm || !smd_id)
		return;

	os_memcpy(sm->smd_id, smd_id, 6);
	sm->smd_capabilities = smd_cap;
	sm->smd_id_set = true;

	wpa_printf(MSG_DEBUG, "WPA: Set SMD_ID=" MACSTR " capabilities=0x%x for STA " MACSTR,
		   MAC2STR(smd_id), smd_cap, MAC2STR(sm->addr));
}
#endif /* CONFIG_DRIVER_BRCM_UHR */

#ifdef CONFIG_DRIVER_BRCM
void wpa_set_sta_sec_prof_cap(struct wpa_state_machine *sm)
{
	if (!sm)
		return;
	sm->sta_sec_prof_cap = true;
	wpa_printf(MSG_DEBUG,
		   "WPA: STA " MACSTR " sent Security Profile in (Re)Assoc Req",
		   MAC2STR(sm->addr));
}

void wpa_clear_sta_sec_prof_cap(struct wpa_state_machine *sm)
{
	if (!sm)
		return;
	sm->sta_sec_prof_cap = false;
	wpa_printf(MSG_DEBUG,
		   "WPA: STA " MACSTR " cleared Security Profile setting",
		   MAC2STR(sm->addr));
}

bool wpa_has_sta_sec_prof_cap(struct wpa_state_machine *sm)
{
	return sm ? sm->sta_sec_prof_cap : false;
}

void wpa_set_sta_assoc_req_encrypted(struct wpa_state_machine *sm, bool encrypted)
{
	if (!sm)
		return;
	sm->assoc_req_encrypted = encrypted;
}

bool wpa_has_sta_assoc_req_encrypted(struct wpa_state_machine *sm)
{
	return sm ? sm->assoc_req_encrypted : false;
}

int wpa_auth_set_security_profile_ie(struct wpa_authenticator *wpa_auth,
				     const u8 *ie, size_t ie_len)
{
	u8 *buf;

	if (!wpa_auth)
		return -1;

	os_free(wpa_auth->security_profile_ie);
	wpa_auth->security_profile_ie = NULL;
	wpa_auth->security_profile_ie_len = 0;

	if (!ie || !ie_len)
		return 0;

	buf = os_memdup(ie, ie_len);
	if (!buf)
		return -1;

	wpa_auth->security_profile_ie = buf;
	wpa_auth->security_profile_ie_len = ie_len;
	wpa_printf(MSG_DEBUG,
		   "WPA: Cached Security Profile element (%zu bytes) for M3",
		   ie_len);
	return 0;
}
#endif /* CONFIG_DRIVER_BRCM */

void wpa_auth_sta_deinit(struct wpa_state_machine *sm)
{
	struct wpa_authenticator *wpa_auth;

	if (!sm)
		return;

	/* Sanity check: detect if sm was already freed (memory corruption/use-after-free).
	 * If sm->addr is all zeros, the memory was freed and zeroed by bin_clear_free().
	 * This is a critical error - sm should not be passed to this function if already freed. */
	if (is_zero_ether_addr(sm->addr)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_auth_sta_deinit: sm=%p has zero addr - "
			   "sm was already freed! This is a programming error - "
			   "caller should not call wpa_auth_sta_deinit with freed sm. "
			   "Skipping to prevent crash.",
			   sm);
		return;
	}

	wpa_auth = sm->wpa_auth;
	if (!wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_auth_sta_deinit: sm->wpa_auth is NULL - "
			   "wpa_auth was already freed");
		/* Still need to free the state machine */
		wpa_free_sta_sm(sm);
		return;
	}

	/* Validate wpa_auth is not a dangling/garbage pointer.
	 * Use WPA_AUTH_CB_CHECK to verify wpa_auth and wpa_auth->cb are valid. */
	if (!WPA_AUTH_CB_CHECK(wpa_auth)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_auth_sta_deinit: sm->wpa_auth=%p is invalid/freed - "
			   "this is a use-after-free! Freeing sm anyway to prevent leak.",
			   wpa_auth);
		/* wpa_auth is invalid, but we still need to free sm */
		wpa_free_sta_sm(sm);
		return;
	}

	if (wpa_auth->conf.wpa_strict_rekey && sm->has_GTK) {
		struct wpa_authenticator *primary_auth = wpa_auth;

		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"strict rekeying - force GTK rekey since STA is leaving");

#ifdef CONFIG_IEEE80211BE
		if (wpa_auth->is_ml && !wpa_auth->primary_auth)
			primary_auth = wpa_get_primary_auth(wpa_auth);
#endif /* CONFIG_IEEE80211BE */

		if (eloop_deplete_timeout(0, 500000, wpa_rekey_gtk,
					  primary_auth, NULL) == -1)
			eloop_register_timeout(0, 500000, wpa_rekey_gtk,
					       primary_auth, NULL);
	}

	eloop_cancel_timeout(wpa_send_eapol_timeout, ELOOP_ALL_CTX, sm);
	sm->pending_1_of_4_timeout = 0;
	eloop_cancel_timeout(wpa_sm_call_step, sm, NULL);
	eloop_cancel_timeout(wpa_rekey_ptk, ELOOP_ALL_CTX, sm);
#ifdef CONFIG_IEEE80211R_AP
	wpa_ft_sta_deinit(sm);
#endif /* CONFIG_IEEE80211R_AP */
#ifdef CONFIG_DRIVER_BRCM_UHR
	/* SBT PTK race (Per-AP MLD and Per-SMD PTK modes): driver may send
	 * NL80211_CMD_DEL_STATION before the LINK_RECFG_RSP vendor event,
	 * freeing the SBT prep STA while the pending-PTK guard flag is still
	 * set (brcm_hndl_link_reconfig_resp has not yet run).  Both flags
	 * cause wpa_remove_ptk() to skip cleanup; clear them now so
	 * wpa_remove_ptk() fully cleans up sm->PTK  -  skipping it leaves
	 * PTK_valid=true and pairwise cipher/key data in the SM through
	 * wpa_free_sta_sm(), which triggers the observed crash. */
	if (sm->per_ap_mld_ptk_valid || sm->per_smd_ptk_pending) {
		wpa_printf(MSG_DEBUG,
			   "WPA: wpa_auth_sta_deinit: pending SBT PTK at "
			   "deinit for " MACSTR " (sm=%p, per_ap_mld=%d "
			   "per_smd=%d) - SBT prep STA freed before "
			   "brcm_hndl_link_reconfig_resp; clearing PTK",
			   MAC2STR(wpa_auth_get_spa(sm)), sm,
			   sm->per_ap_mld_ptk_valid, sm->per_smd_ptk_pending);
		sm->per_ap_mld_ptk_valid = false;
		sm->per_smd_ptk_pending = false;
		wpa_remove_ptk(sm);
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	if (sm->in_step_loop) {
		/* Must not free state machine while wpa_sm_step() is running.
		 * Freeing will be completed in the end of wpa_sm_step(). */
		wpa_printf(MSG_DEBUG,
			   "WPA: Registering pending STA state machine deinit for "
			   MACSTR, MAC2STR(wpa_auth_get_spa(sm)));
		sm->pending_deinit = 1;
	} else {
		wpa_free_sta_sm(sm);
	}
}

static void wpa_request_new_ptk(struct wpa_state_machine *sm)
{
	if (!sm)
		return;

	if (!sm->use_ext_key_id && sm->wpa_auth->conf.wpa_deny_ptk0_rekey) {
		wpa_printf(MSG_INFO,
			   "WPA: PTK0 rekey not allowed, disconnect " MACSTR,
			   MAC2STR(wpa_auth_get_spa(sm)));
		sm->Disconnect = true;
		/* Try to encourage the STA to reconnect */
		sm->disconnect_reason =
			WLAN_REASON_CLASS3_FRAME_FROM_NONASSOC_STA;
	} else {
		if (sm->use_ext_key_id)
			sm->keyidx_active ^= 1; /* flip Key ID */
		sm->PTKRequest = true;
		sm->PTK_valid = 0;
	}
}

static int wpa_replay_counter_valid(struct wpa_key_replay_counter *ctr,
				    const u8 *replay_counter)
{
	int i;
	for (i = 0; i < RSNA_MAX_EAPOL_RETRIES; i++) {
		if (!ctr[i].valid)
			break;
		if (os_memcmp(replay_counter, ctr[i].counter,
			      WPA_REPLAY_COUNTER_LEN) == 0)
			return 1;
	}
	return 0;
}

static void wpa_replay_counter_mark_invalid(struct wpa_key_replay_counter *ctr,
					    const u8 *replay_counter)
{
	int i;
	for (i = 0; i < RSNA_MAX_EAPOL_RETRIES; i++) {
		if (ctr[i].valid &&
		    (!replay_counter ||
		     os_memcmp(replay_counter, ctr[i].counter,
			       WPA_REPLAY_COUNTER_LEN) == 0))
			ctr[i].valid = false;
	}
}

#ifdef CONFIG_IEEE80211R_AP
static int ft_check_msg_2_of_4(struct wpa_authenticator *wpa_auth,
			       struct wpa_state_machine *sm,
			       struct wpa_eapol_ie_parse *kde)
{
	struct wpa_ie_data ie, assoc_ie;
	struct rsn_mdie *mdie;
	unsigned int i, j;
	bool found = false;

	/* Verify that PMKR1Name from EAPOL-Key message 2/4 matches the value
	 * we derived. */

	if (wpa_parse_wpa_ie_rsn(kde->rsn_ie, kde->rsn_ie_len, &ie) < 0 ||
	    ie.num_pmkid < 1 || !ie.pmkid) {
		wpa_printf(MSG_DEBUG,
			   "FT: No PMKR1Name in FT 4-way handshake message 2/4");
		return -1;
	}

	if (wpa_parse_wpa_ie_rsn(sm->wpa_ie, sm->wpa_ie_len, &assoc_ie) < 0) {
		wpa_printf(MSG_DEBUG,
			   "FT: Could not parse (Re)Association Request frame RSNE");
		os_memset(&assoc_ie, 0, sizeof(assoc_ie));
		/* Continue to allow PMKR1Name matching to be done to cover the
		 * case where it is the only listed PMKID. */
	}

	for (i = 0; i < ie.num_pmkid; i++) {
		const u8 *pmkid = ie.pmkid + i * PMKID_LEN;

		if (os_memcmp_const(pmkid, sm->pmk_r1_name,
				    WPA_PMK_NAME_LEN) == 0) {
			wpa_printf(MSG_DEBUG,
				   "FT: RSNE[PMKID[%u]] from supplicant matches PMKR1Name",
				   i);
			found = true;
		} else {
			for (j = 0; j < assoc_ie.num_pmkid; j++) {
				if (os_memcmp(pmkid,
					      assoc_ie.pmkid + j * PMKID_LEN,
					      PMKID_LEN) == 0)
					break;
			}

			if (j == assoc_ie.num_pmkid) {
				wpa_printf(MSG_DEBUG,
					   "FT: RSNE[PMKID[%u]] from supplicant is neither PMKR1Name nor included in AssocReq",
					   i);
				found = false;
				break;
			}
			wpa_printf(MSG_DEBUG,
				   "FT: RSNE[PMKID[%u]] from supplicant is not PMKR1Name, but matches a PMKID in AssocReq",
				   i);
		}
	}

	if (!found) {
		wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_DEBUG,
				"PMKR1Name mismatch in FT 4-way handshake");
		wpa_hexdump(MSG_DEBUG,
			    "FT: PMKIDs/PMKR1Name from Supplicant",
			    ie.pmkid, ie.num_pmkid * PMKID_LEN);
		wpa_hexdump(MSG_DEBUG, "FT: Derived PMKR1Name",
			    sm->pmk_r1_name, WPA_PMK_NAME_LEN);
		return -1;
	}

	if (!kde->mdie || !kde->ftie) {
		wpa_printf(MSG_DEBUG,
			   "FT: No %s in FT 4-way handshake message 2/4",
			   kde->mdie ? "FTIE" : "MDIE");
		return -1;
	}

	mdie = (struct rsn_mdie *) (kde->mdie + 2);
	if (kde->mdie[1] < sizeof(struct rsn_mdie) ||
	    os_memcmp(wpa_auth->conf.mobility_domain, mdie->mobility_domain,
		      MOBILITY_DOMAIN_ID_LEN) != 0) {
		wpa_printf(MSG_DEBUG, "FT: MDIE mismatch");
		return -1;
	}

	if (sm->assoc_resp_ftie &&
	    (kde->ftie[1] != sm->assoc_resp_ftie[1] ||
	     os_memcmp(kde->ftie, sm->assoc_resp_ftie,
		       2 + sm->assoc_resp_ftie[1]) != 0)) {
		wpa_printf(MSG_DEBUG, "FT: FTIE mismatch");
		wpa_hexdump(MSG_DEBUG, "FT: FTIE in EAPOL-Key msg 2/4",
			    kde->ftie, kde->ftie_len);
		wpa_hexdump(MSG_DEBUG, "FT: FTIE in (Re)AssocResp",
			    sm->assoc_resp_ftie, 2 + sm->assoc_resp_ftie[1]);
		return -1;
	}

	return 0;
}
#endif /* CONFIG_IEEE80211R_AP */

static int wpa_receive_error_report(struct wpa_authenticator *wpa_auth,
				    struct wpa_state_machine *sm, int group)
{
	/* Supplicant reported a Michael MIC error */
	wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			 "received EAPOL-Key Error Request (STA detected Michael MIC failure (group=%d))",
			 group);

	if (group && wpa_auth->conf.wpa_group != WPA_CIPHER_TKIP) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"ignore Michael MIC failure report since group cipher is not TKIP");
	} else if (!group && sm->pairwise != WPA_CIPHER_TKIP) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"ignore Michael MIC failure report since pairwise cipher is not TKIP");
	} else {
		if (wpa_auth_mic_failure_report(wpa_auth,
						wpa_auth_get_spa(sm)) > 0)
			return 1; /* STA entry was removed */
		sm->dot11RSNAStatsTKIPRemoteMICFailures++;
		wpa_auth->dot11RSNAStatsTKIPRemoteMICFailures++;
	}

	/*
	 * Error report is not a request for a new key handshake, but since
	 * Authenticator may do it, let's change the keys now anyway.
	 */
	wpa_request_new_ptk(sm);
	return 0;
}

static int wpa_try_alt_snonce(struct wpa_state_machine *sm, u8 *data,
			      size_t data_len)
{
	struct wpa_ptk PTK;
	int ok = 0;
	const u8 *pmk = NULL;
	size_t pmk_len;
	int vlan_id = 0;
	u8 pmk_r0[PMK_LEN_MAX], pmk_r0_name[WPA_PMK_NAME_LEN];
	u8 pmk_r1[PMK_LEN_MAX];
	size_t key_len;
	int ret = -1;

	os_memset(&PTK, 0, sizeof(PTK));
	for (;;) {
		if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) &&
		    !wpa_key_mgmt_sae(sm->wpa_key_mgmt)) {
			pmk = wpa_auth_get_psk(sm->wpa_auth, sm->addr,
					       sm->p2p_dev_addr, pmk, &pmk_len,
					       &vlan_id);
			if (!pmk)
				break;
#ifdef CONFIG_IEEE80211R_AP
			if (wpa_key_mgmt_ft_psk(sm->wpa_key_mgmt)) {
				os_memcpy(sm->xxkey, pmk, pmk_len);
				sm->xxkey_len = pmk_len;
			}
#endif /* CONFIG_IEEE80211R_AP */
		} else {
			pmk = sm->PMK;
			pmk_len = sm->pmk_len;
		}

		if (wpa_derive_ptk(sm, sm->alt_SNonce, pmk, pmk_len, &PTK, 0,
				   pmk_r0, pmk_r1, pmk_r0_name, &key_len,
				   false) < 0)
			break;

		if (wpa_verify_key_mic(sm->wpa_key_mgmt, pmk_len, &PTK,
				       data, data_len) == 0) {
			if (sm->PMK != pmk) {
				os_memcpy(sm->PMK, pmk, pmk_len);
				sm->pmk_len = pmk_len;
			}
			ok = 1;
			break;
		}

		if (!wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) ||
		    wpa_key_mgmt_sae(sm->wpa_key_mgmt))
			break;
	}

	if (!ok) {
		wpa_printf(MSG_DEBUG,
			   "WPA: Earlier SNonce did not result in matching MIC");
		goto fail;
	}

	wpa_printf(MSG_DEBUG,
		   "WPA: Earlier SNonce resulted in matching MIC");
	sm->alt_snonce_valid = 0;

	if (vlan_id && wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) &&
	    wpa_auth_update_vlan(sm->wpa_auth, sm->addr, vlan_id) < 0)
		goto fail;

#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt) && !sm->ft_completed) {
		wpa_printf(MSG_DEBUG, "FT: Store PMK-R0/PMK-R1");
		wpa_auth_ft_store_keys(sm, pmk_r0, pmk_r1, pmk_r0_name,
				       key_len);
	}
#endif /* CONFIG_IEEE80211R_AP */

	os_memcpy(sm->SNonce, sm->alt_SNonce, WPA_NONCE_LEN);
	os_memcpy(&sm->PTK, &PTK, sizeof(PTK));
	forced_memzero(&PTK, sizeof(PTK));
	sm->PTK_valid = true;
	sm->hash_alg = sm->PTK.hash_alg;

	ret = 0;
fail:
	forced_memzero(pmk_r0, sizeof(pmk_r0));
	forced_memzero(pmk_r1, sizeof(pmk_r1));
	return ret;
}

static bool wpa_auth_gtk_rekey_in_process(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group;

	for (group = wpa_auth->group; group; group = group->next) {
		if (group->GKeyDoneStations)
			return true;
	}
	return false;
}

enum eapol_key_msg { PAIRWISE_2, PAIRWISE_4, GROUP_2, REQUEST };

static bool wpa_auth_valid_key_desc_ver(struct wpa_authenticator *wpa_auth,
					struct wpa_state_machine *sm, u16 ver)
{
	if (ver > WPA_KEY_INFO_TYPE_AES_128_CMAC) {
		wpa_printf(MSG_INFO, "RSN: " MACSTR
			   " used undefined Key Descriptor Version %d",
			   MAC2STR(wpa_auth_get_spa(sm)), ver);
		return false;
	}

	if (!wpa_use_akm_defined(sm->wpa_key_mgmt) &&
	    wpa_use_cmac(sm->wpa_key_mgmt) &&
	    ver != WPA_KEY_INFO_TYPE_AES_128_CMAC) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_WARNING,
				"advertised support for AES-128-CMAC, but did not use it");
		return false;
	}

	if (sm->pairwise != WPA_CIPHER_TKIP &&
	    !wpa_use_akm_defined(sm->wpa_key_mgmt) &&
	    !wpa_use_cmac(sm->wpa_key_mgmt) &&
	    ver != WPA_KEY_INFO_TYPE_HMAC_SHA1_AES) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_WARNING,
				"did not use HMAC-SHA1-AES with CCMP/GCMP");
		return false;
	}

	if (wpa_use_akm_defined(sm->wpa_key_mgmt) &&
	    ver != WPA_KEY_INFO_TYPE_AKM_DEFINED) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_WARNING,
				"did not use EAPOL-Key descriptor version 0 as required for AKM-defined cases");
		return false;
	}

	return true;
}

static bool wpa_auth_valid_request_counter(struct wpa_authenticator *wpa_auth,
					   struct wpa_state_machine *sm,
					   const u8 *replay_counter)
{

	if (sm->req_replay_counter_used &&
	    os_memcmp(replay_counter, sm->req_replay_counter,
		      WPA_REPLAY_COUNTER_LEN) <= 0) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_WARNING,
				"received EAPOL-Key request with replayed counter");
		return false;
	}

	return true;
}

static bool wpa_auth_valid_counter(struct wpa_authenticator *wpa_auth,
				   struct wpa_state_machine *sm,
				   const struct wpa_eapol_key *key,
				   enum eapol_key_msg msg,
				   const char *msgtxt)
{
	int i;

	if (msg == REQUEST)
		return wpa_auth_valid_request_counter(wpa_auth, sm,
						      key->replay_counter);

	if (wpa_replay_counter_valid(sm->key_replay, key->replay_counter))
		return true;

	if (msg == PAIRWISE_2 &&
	    wpa_replay_counter_valid(sm->prev_key_replay,
				     key->replay_counter) &&
	    sm->wpa_ptk_state == WPA_PTK_PTKINITNEGOTIATING &&
	    os_memcmp(sm->SNonce, key->key_nonce, WPA_NONCE_LEN) != 0) {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_DEBUG,
				 "Process SNonce update from STA based on retransmitted EAPOL-Key 1/4");
		sm->update_snonce = 1;
		os_memcpy(sm->alt_SNonce, sm->SNonce, WPA_NONCE_LEN);
		sm->alt_snonce_valid = true;
		os_memcpy(sm->alt_replay_counter,
			  sm->key_replay[0].counter,
			  WPA_REPLAY_COUNTER_LEN);
		return true;
	}

	if (msg == PAIRWISE_4 && sm->alt_snonce_valid &&
	    sm->wpa_ptk_state == WPA_PTK_PTKINITNEGOTIATING &&
	    os_memcmp(key->replay_counter, sm->alt_replay_counter,
		      WPA_REPLAY_COUNTER_LEN) == 0) {
		/*
		 * Supplicant may still be using the old SNonce since
		 * there was two EAPOL-Key 2/4 messages and they had
		 * different SNonce values.
		 */
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_DEBUG,
				 "Try to process received EAPOL-Key 4/4 based on old Replay Counter and SNonce from an earlier EAPOL-Key 1/4");
		return true;
	}

	if (msg == PAIRWISE_2 &&
	    wpa_replay_counter_valid(sm->prev_key_replay,
				     key->replay_counter) &&
	    sm->wpa_ptk_state == WPA_PTK_PTKINITNEGOTIATING) {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_DEBUG,
				 "ignore retransmitted EAPOL-Key %s - SNonce did not change",
				 msgtxt);
	} else {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_DEBUG,
				 "received EAPOL-Key %s with unexpected replay counter",
				 msgtxt);
	}
	for (i = 0; i < RSNA_MAX_EAPOL_RETRIES; i++) {
		if (!sm->key_replay[i].valid)
			break;
		wpa_hexdump(MSG_DEBUG, "pending replay counter",
			    sm->key_replay[i].counter,
			    WPA_REPLAY_COUNTER_LEN);
	}
	wpa_hexdump(MSG_DEBUG, "received replay counter",
		    key->replay_counter, WPA_REPLAY_COUNTER_LEN);
	return false;
}

void wpa_receive(struct wpa_authenticator *wpa_auth,
		 struct wpa_state_machine *sm,
		 u8 *data, size_t data_len)
{
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	u16 key_info, ver, key_data_length;
	enum eapol_key_msg msg;
	const char *msgtxt;
	const u8 *key_data;
	size_t keyhdrlen, mic_len;
	u8 *mic;
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	char *ifname = NULL;
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	u8 *key_data_buf = NULL;
	size_t key_data_buf_len = 0;

	if (!wpa_auth || !wpa_auth->conf.wpa || !sm)
		return;

	wpa_hexdump(MSG_MSGDUMP, "WPA: RX EAPOL data", data, data_len);

	mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);
	keyhdrlen = sizeof(*key) + mic_len + 2;

	if (data_len < sizeof(*hdr) + keyhdrlen) {
		wpa_printf(MSG_DEBUG, "WPA: Ignore too short EAPOL-Key frame");
		return;
	}

	hdr = (struct ieee802_1x_hdr *) data;
	key = (struct wpa_eapol_key *) (hdr + 1);
	mic = (u8 *) (key + 1);
	key_info = WPA_GET_BE16(key->key_info);
	key_data = mic + mic_len + 2;
	key_data_length = WPA_GET_BE16(mic + mic_len);
	wpa_printf(MSG_DEBUG, "WPA: Received EAPOL-Key from " MACSTR
		   " key_info=0x%x type=%u mic_len=%zu key_data_length=%u",
		   MAC2STR(wpa_auth_get_spa(sm)), key_info, key->type,
		   mic_len, key_data_length);
	wpa_hexdump(MSG_MSGDUMP,
		    "WPA: EAPOL-Key header (ending before Key MIC)",
		    key, sizeof(*key));
	wpa_hexdump(MSG_MSGDUMP, "WPA: EAPOL-Key Key MIC",
		    mic, mic_len);
	if (key_data_length > data_len - sizeof(*hdr) - keyhdrlen) {
		wpa_printf(MSG_INFO,
			   "WPA: Invalid EAPOL-Key frame - key_data overflow (%d > %zu)",
			   key_data_length,
			   data_len - sizeof(*hdr) - keyhdrlen);
		return;
	}

	if (sm->wpa == WPA_VERSION_WPA2) {
		if (key->type == EAPOL_KEY_TYPE_WPA) {
			/*
			 * Some deployed station implementations seem to send
			 * msg 4/4 with incorrect type value in WPA2 mode.
			 */
			wpa_printf(MSG_DEBUG,
				   "Workaround: Allow EAPOL-Key with unexpected WPA type in RSN mode");
		} else if (key->type != EAPOL_KEY_TYPE_RSN) {
			wpa_printf(MSG_DEBUG,
				   "Ignore EAPOL-Key with unexpected type %d in RSN mode",
				   key->type);
			return;
		}
	} else {
		if (key->type != EAPOL_KEY_TYPE_WPA) {
			wpa_printf(MSG_DEBUG,
				   "Ignore EAPOL-Key with unexpected type %d in WPA mode",
				   key->type);
			return;
		}
	}

	wpa_hexdump(MSG_DEBUG, "WPA: Received Key Nonce", key->key_nonce,
		    WPA_NONCE_LEN);
	wpa_hexdump(MSG_DEBUG, "WPA: Received Replay Counter",
		    key->replay_counter, WPA_REPLAY_COUNTER_LEN);

	/* FIX: verify that the EAPOL-Key frame was encrypted if pairwise keys
	 * are set */

	if (key_info & WPA_KEY_INFO_SMK_MESSAGE) {
		wpa_printf(MSG_DEBUG, "WPA: Ignore SMK message");
		return;
	}
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	ifname = wpa_auth_get_ifname(wpa_auth);
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	ver = key_info & WPA_KEY_INFO_TYPE_MASK;
	if (!wpa_auth_valid_key_desc_ver(wpa_auth, sm, ver))
		goto out;
	if (mic_len > 0 && (key_info & WPA_KEY_INFO_ENCR_KEY_DATA) &&
	    sm->PTK_valid &&
	    (ver == WPA_KEY_INFO_TYPE_HMAC_SHA1_AES ||
	     ver == WPA_KEY_INFO_TYPE_AES_128_CMAC ||
	     wpa_use_aes_key_wrap(sm->wpa_key_mgmt)) &&
	    key_data_length >= 8 && key_data_length % 8 == 0) {
		key_data_length -= 8; /* AES-WRAP adds 8 bytes */
		key_data_buf = os_malloc(key_data_length);
		if (!key_data_buf)
			goto out;
		key_data_buf_len = key_data_length;
		if (aes_unwrap(sm->PTK.kek, sm->PTK.kek_len,
			       key_data_length / 8, key_data, key_data_buf)) {
			wpa_printf(MSG_INFO,
				   "RSN: AES unwrap failed - could not decrypt EAPOL-Key key data");
			goto out;
		}
		key_data = key_data_buf;
		wpa_hexdump_key(MSG_DEBUG, "RSN: Decrypted EAPOL-Key Key Data",
				key_data, key_data_length);
	}

	if (key_info & WPA_KEY_INFO_REQUEST) {
		msg = REQUEST;
		msgtxt = "Request";
	} else if (!(key_info & WPA_KEY_INFO_KEY_TYPE)) {
		msg = GROUP_2;
		msgtxt = "2/2 Group";
	} else if (key_data_length == 0 ||
		   (sm->wpa == WPA_VERSION_WPA2 &&
		    (!(key_info & WPA_KEY_INFO_ENCR_KEY_DATA) ||
		     key_data_buf) &&
		    (key_info & WPA_KEY_INFO_SECURE) &&
		    !get_ie(key_data, key_data_length, WLAN_EID_RSN)) ||
		   (mic_len == 0 && (key_info & WPA_KEY_INFO_ENCR_KEY_DATA) &&
		    key_data_length == AES_BLOCK_SIZE)) {
		msg = PAIRWISE_4;
		msgtxt = "4/4 Pairwise";
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
		CE_SEND_CEVENT_A2C_EXT(ifname, (struct ether_addr *)sm->addr, 0, 0, CEVENT_ST_HOSTAPD,
			CEVENT_A2C_MT_M4_RX, CEVENT_FRAME_DIR_RX, NULL, 0);
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	} else {
		msg = PAIRWISE_2;
		msgtxt = "2/4 Pairwise";
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
		CE_SEND_CEVENT_A2C_EXT(ifname, (struct ether_addr *)sm->addr, 0, 0, CEVENT_ST_HOSTAPD,
			CEVENT_A2C_MT_M2_RX, CEVENT_FRAME_DIR_RX, NULL, 0);
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	}

	if (!wpa_auth_valid_counter(wpa_auth, sm, key, msg, msgtxt))
		goto out;

#ifdef CONFIG_FILS
	if (sm->wpa == WPA_VERSION_WPA2 && mic_len == 0 &&
	    !(key_info & WPA_KEY_INFO_ENCR_KEY_DATA)) {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				 "WPA: Encr Key Data bit not set even though AEAD cipher is supposed to be used - drop frame");
		goto out;
	}
#endif /* CONFIG_FILS */

	switch (msg) {
	case PAIRWISE_2:
		if (sm->wpa_ptk_state != WPA_PTK_PTKSTART &&
		    sm->wpa_ptk_state != WPA_PTK_PTKCALCNEGOTIATING &&
		    (!sm->update_snonce ||
		     sm->wpa_ptk_state != WPA_PTK_PTKINITNEGOTIATING)) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "received EAPOL-Key msg 2/4 in invalid state (%d) - dropped",
					 sm->wpa_ptk_state);
			goto out;
		}
		random_add_randomness(key->key_nonce, WPA_NONCE_LEN);
		if (sm->group->reject_4way_hs_for_entropy) {
			/*
			 * The system did not have enough entropy to generate
			 * strong random numbers. Reject the first 4-way
			 * handshake(s) and collect some entropy based on the
			 * information from it. Once enough entropy is
			 * available, the next atempt will trigger GMK/Key
			 * Counter update and the station will be allowed to
			 * continue.
			 */
			wpa_printf(MSG_DEBUG,
				   "WPA: Reject 4-way handshake to collect more entropy for random number generation");
			random_mark_pool_ready();
			wpa_sta_disconnect(wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			goto out;
		}
		break;
	case PAIRWISE_4:
		if (sm->wpa_ptk_state != WPA_PTK_PTKINITNEGOTIATING ||
		    !sm->PTK_valid) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "received EAPOL-Key msg 4/4 in invalid state (%d) - dropped",
					 sm->wpa_ptk_state);
			goto out;
		}
		break;
	case GROUP_2:
		if (sm->wpa_ptk_group_state != WPA_PTK_GROUP_REKEYNEGOTIATING
		    || !sm->PTK_valid) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "received EAPOL-Key msg 2/2 in invalid state (%d) - dropped",
					 sm->wpa_ptk_group_state);
			goto out;
		}
		break;
	case REQUEST:
		if (sm->wpa_ptk_state == WPA_PTK_PTKSTART ||
		    sm->wpa_ptk_state == WPA_PTK_PTKCALCNEGOTIATING ||
		    sm->wpa_ptk_state == WPA_PTK_PTKCALCNEGOTIATING2 ||
		    sm->wpa_ptk_state == WPA_PTK_PTKINITNEGOTIATING) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "received EAPOL-Key Request in invalid state (%d) - dropped",
					 sm->wpa_ptk_state);
			goto out;
		}
		break;
	}

	wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			 "received EAPOL-Key frame (%s)", msgtxt);

	if (key_info & WPA_KEY_INFO_ACK) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"received invalid EAPOL-Key: Key Ack set");
		goto out;
	}

	if (!wpa_key_mgmt_fils(sm->wpa_key_mgmt) &&
	    !(key_info & WPA_KEY_INFO_MIC)) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"received invalid EAPOL-Key: Key MIC not set");
		goto out;
	}

#ifdef CONFIG_FILS
	if (wpa_key_mgmt_fils(sm->wpa_key_mgmt) &&
	    (key_info & WPA_KEY_INFO_MIC)) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"received invalid EAPOL-Key: Key MIC set");
		goto out;
	}
#endif /* CONFIG_FILS */

	sm->MICVerified = false;
	if (sm->PTK_valid && !sm->update_snonce) {
		if (mic_len &&
		    wpa_verify_key_mic(sm->wpa_key_mgmt, sm->pmk_len, &sm->PTK,
				       data, data_len) &&
		    (msg != PAIRWISE_4 || !sm->alt_snonce_valid ||
		     wpa_try_alt_snonce(sm, data, data_len))) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key with invalid MIC");
#ifdef TEST_FUZZ
			wpa_printf(MSG_INFO,
				   "TEST: Ignore Key MIC failure for fuzz testing");
			goto continue_fuzz;
#endif /* TEST_FUZZ */
			goto out;
		}
#ifdef CONFIG_FILS
		if (!mic_len &&
		    wpa_aead_decrypt(sm, &sm->PTK, data, data_len,
				     &key_data_length) < 0) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key with invalid MIC");
#ifdef TEST_FUZZ
			wpa_printf(MSG_INFO,
				   "TEST: Ignore Key MIC failure for fuzz testing");
			goto continue_fuzz;
#endif /* TEST_FUZZ */
			goto out;
		}
#endif /* CONFIG_FILS */
#ifdef TEST_FUZZ
	continue_fuzz:
#endif /* TEST_FUZZ */
		sm->MICVerified = true;
		eloop_cancel_timeout(wpa_send_eapol_timeout, ELOOP_ALL_CTX, sm);
		sm->pending_1_of_4_timeout = 0;
	}

	if (key_info & WPA_KEY_INFO_REQUEST) {
		if (!(key_info & WPA_KEY_INFO_SECURE)) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key request without Secure=1");
			goto out;
		}
		if (sm->MICVerified) {
			sm->req_replay_counter_used = 1;
			os_memcpy(sm->req_replay_counter, key->replay_counter,
				  WPA_REPLAY_COUNTER_LEN);
		} else {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key request with invalid MIC");
			goto out;
		}

		if (key_info & WPA_KEY_INFO_ERROR) {
			if (wpa_receive_error_report(
				    wpa_auth, sm,
				    !(key_info & WPA_KEY_INFO_KEY_TYPE)) > 0)
				goto out; /* STA entry was removed */
		} else if (key_info & WPA_KEY_INFO_KEY_TYPE) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key Request for new 4-Way Handshake");
			wpa_request_new_ptk(sm);
		} else {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"received EAPOL-Key Request for GTK rekeying");

			eloop_cancel_timeout(wpa_rekey_gtk,
					     wpa_get_primary_auth(wpa_auth),
					     NULL);
			if (wpa_auth_gtk_rekey_in_process(wpa_auth))
				wpa_auth_logger(wpa_auth, NULL, LOGGER_DEBUG,
						"skip new GTK rekey - already in process");
			else
				wpa_rekey_gtk(wpa_get_primary_auth(wpa_auth),
					      NULL);
		}
	} else {
		/* Do not allow the same key replay counter to be reused. */
		wpa_replay_counter_mark_invalid(sm->key_replay,
						key->replay_counter);

		if (msg == PAIRWISE_2) {
			os_memcpy(sm->prev_key_replay, sm->key_replay,
				  sizeof(sm->key_replay));
		} else {
			os_memset(sm->prev_key_replay, 0,
				  sizeof(sm->prev_key_replay));
		}

		/*
		 * Make sure old valid counters are not accepted anymore and
		 * do not get copied again.
		 */
		wpa_replay_counter_mark_invalid(sm->key_replay, NULL);
	}

	os_free(sm->last_rx_eapol_key);
	sm->last_rx_eapol_key = os_memdup(data, data_len);
	if (!sm->last_rx_eapol_key)
		goto out;
	sm->last_rx_eapol_key_len = data_len;

	sm->rx_eapol_key_secure = !!(key_info & WPA_KEY_INFO_SECURE);
	sm->EAPOLKeyReceived = true;
	sm->EAPOLKeyPairwise = !!(key_info & WPA_KEY_INFO_KEY_TYPE);
	sm->EAPOLKeyRequest = !!(key_info & WPA_KEY_INFO_REQUEST);
	if (msg == PAIRWISE_2)
		os_memcpy(sm->SNonce, key->key_nonce, WPA_NONCE_LEN);
	wpa_sm_step(sm);

out:
	bin_clear_free(key_data_buf, key_data_buf_len);
}

static int wpa_gmk_to_gtk(const u8 *gmk, const char *label, const u8 *addr,
			  const u8 *gnonce, u8 *gtk, size_t gtk_len)
{
	u8 data[ETH_ALEN + WPA_NONCE_LEN + 8 + WPA_GTK_MAX_LEN];
	u8 *pos;
	int ret = 0;

	/* GTK = PRF-X(GMK, "Group key expansion",
	 *	AA || GNonce || Time || random data)
	 * The example described in the IEEE 802.11 standard uses only AA and
	 * GNonce as inputs here. Add some more entropy since this derivation
	 * is done only at the Authenticator and as such, does not need to be
	 * exactly same.
	 */
	os_memset(data, 0, sizeof(data));
	os_memcpy(data, addr, ETH_ALEN);
	os_memcpy(data + ETH_ALEN, gnonce, WPA_NONCE_LEN);
	pos = data + ETH_ALEN + WPA_NONCE_LEN;
	wpa_get_ntp_timestamp(pos);
#ifdef TEST_FUZZ
	os_memset(pos, 0xef, 8);
#endif /* TEST_FUZZ */
	pos += 8;
	if (random_get_bytes(pos, gtk_len) < 0)
		ret = -1;

#ifdef CONFIG_SHA384
	if (sha384_prf(gmk, WPA_GMK_LEN, label, data, sizeof(data),
		       gtk, gtk_len) < 0)
		ret = -1;
#else /* CONFIG_SHA384 */
#ifdef CONFIG_SHA256
	if (sha256_prf(gmk, WPA_GMK_LEN, label, data, sizeof(data),
		       gtk, gtk_len) < 0)
		ret = -1;
#else /* CONFIG_SHA256 */
	if (sha1_prf(gmk, WPA_GMK_LEN, label, data, sizeof(data),
		     gtk, gtk_len) < 0)
		ret = -1;
#endif /* CONFIG_SHA256 */
#endif /* CONFIG_SHA384 */

	forced_memzero(data, sizeof(data));

	return ret;
}

static void wpa_send_eapol_timeout(void *eloop_ctx, void *timeout_ctx)
{
	struct wpa_authenticator *wpa_auth = eloop_ctx;
	struct wpa_state_machine *sm = timeout_ctx;

	/* Check if wpa_auth is still valid (not freed) */
	if (!WPA_AUTH_CB_CHECK(wpa_auth)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout called with freed wpa_auth=%p",
			   wpa_auth);
		return;
	}

	/* Check if sm is still valid */
	if (!sm) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout called with NULL sm");
		return;
	}

	/* Check if sm has been freed (addr will be all zeros after bin_clear_free).
	 * NOTE: This check can fail if the memory was reallocated for a different station!
	 * In that case, sm->addr will be non-zero but belong to a different station.
	 * We rely on sm->wpa_auth validation below to catch this case. */
	if (is_zero_ether_addr(sm->addr)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout called with freed sm=%p "
			   "(addr is all zeros) - timer fired after sm was freed",
			   sm);
		return;
	}

	/* Validate sm->wpa_auth matches the timer's wpa_auth.
	 * If sm was freed and reallocated for a different station (possibly on a different
	 * interface/link), sm->wpa_auth will point to a different authenticator. */
	if (sm->wpa_auth != wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout: sm->wpa_auth (%p) != timer wpa_auth (%p) - "
			   "sm was freed and reallocated for different station/interface! "
			   "Ignoring stale timer (sm=%p, sm->addr=" MACSTR ")",
			   sm->wpa_auth, wpa_auth, sm, MAC2STR(sm->addr));
		return;
	}

	if (sm->waiting_radius_psk) {
		wpa_auth_logger(wpa_auth, sm->addr, LOGGER_DEBUG,
				"Ignore EAPOL-Key timeout while waiting for RADIUS PSK");
		return;
	}

	sm->pending_1_of_4_timeout = 0;
	wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"EAPOL-Key timeout");
	sm->TimeoutEvt = true;

	/* wpa_sm_step() can free sm if pending_deinit is set.
	 * Check the return value - if it returns 1, sm was freed. */
	if (wpa_sm_step(sm) == 1) {
		wpa_printf(MSG_INFO,
			   "WPA: wpa_send_eapol_timeout: sm was freed during wpa_sm_step - "
			   "cannot access sm anymore");
		return;
	}

#ifdef CONFIG_DRIVER_BRCM_MAP
	/* If PTK is valid then it means EAPOL M2 was processed successfully
	 * and this error is triggered because EAPOL M4 is not received.
	 */
	/* Verify sm->wpa_auth is still valid before using it */
	if (!sm->wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout: sm->wpa_auth is NULL - "
			   "wpa_auth was already freed");
		return;
	}

	/* Additional check: verify sm->wpa_auth is not a dangling pointer */
	if (!WPA_AUTH_CB_CHECK(sm->wpa_auth)) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_send_eapol_timeout: sm->wpa_auth=%p is invalid - "
			   "possible use-after-free",
			   sm->wpa_auth);
		return;
	}

	if (sm->PTK_valid) {
		wpa_auth_connection_failure_report(sm->wpa_auth, sm->addr,
			sm->last_rx_eapol_key, sm->last_rx_eapol_key_len,
			CONNECTION_ERROR_M4);
	} else {
		wpa_auth_connection_failure_report(sm->wpa_auth, sm->addr,
			sm->last_rx_eapol_key, sm->last_rx_eapol_key_len,
			CONNECTION_ERROR_M2);
	}
#endif /* CONFIG_DRIVER_BRCM_MAP */
}

void __wpa_send_eapol(struct wpa_authenticator *wpa_auth,
		      struct wpa_state_machine *sm, int key_info,
		      const u8 *key_rsc, const u8 *nonce,
		      const u8 *kde, size_t kde_len,
		      int keyidx, int encr, int force_version)
{
	struct wpa_auth_config *conf = &wpa_auth->conf;
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	size_t len, mic_len, keyhdrlen;
	int alg;
	int key_data_len, pad_len = 0;
	u8 *buf, *pos;
	int version, pairwise;
	int i;
	u8 *key_mic, *key_data;

	mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);
	keyhdrlen = sizeof(*key) + mic_len + 2;

	len = sizeof(struct ieee802_1x_hdr) + keyhdrlen;

	if (force_version)
		version = force_version;
	else if (wpa_use_akm_defined(sm->wpa_key_mgmt))
		version = WPA_KEY_INFO_TYPE_AKM_DEFINED;
	else if (wpa_use_cmac(sm->wpa_key_mgmt))
		version = WPA_KEY_INFO_TYPE_AES_128_CMAC;
	else if (sm->pairwise != WPA_CIPHER_TKIP)
		version = WPA_KEY_INFO_TYPE_HMAC_SHA1_AES;
	else
		version = WPA_KEY_INFO_TYPE_HMAC_MD5_RC4;

	pairwise = !!(key_info & WPA_KEY_INFO_KEY_TYPE);

	wpa_printf(MSG_DEBUG,
		   "WPA: Send EAPOL(version=%d secure=%d mic=%d ack=%d install=%d pairwise=%d kde_len=%zu keyidx=%d encr=%d)",
		   version,
		   (key_info & WPA_KEY_INFO_SECURE) ? 1 : 0,
		   (key_info & WPA_KEY_INFO_MIC) ? 1 : 0,
		   (key_info & WPA_KEY_INFO_ACK) ? 1 : 0,
		   (key_info & WPA_KEY_INFO_INSTALL) ? 1 : 0,
		   pairwise, kde_len, keyidx, encr);

	key_data_len = kde_len;

	if ((version == WPA_KEY_INFO_TYPE_HMAC_SHA1_AES ||
	     wpa_use_aes_key_wrap(sm->wpa_key_mgmt) ||
	     version == WPA_KEY_INFO_TYPE_AES_128_CMAC) && encr) {
		pad_len = key_data_len % 8;
		if (pad_len)
			pad_len = 8 - pad_len;
		key_data_len += pad_len + 8;
	}

	len += key_data_len;
	if (!mic_len && encr)
		len += AES_BLOCK_SIZE;

	hdr = os_zalloc(len);
	if (!hdr)
		return;
	hdr->version = conf->eapol_version;
	hdr->type = IEEE802_1X_TYPE_EAPOL_KEY;
	hdr->length = host_to_be16(len  - sizeof(*hdr));
	key = (struct wpa_eapol_key *) (hdr + 1);
	key_mic = (u8 *) (key + 1);
	key_data = ((u8 *) (hdr + 1)) + keyhdrlen;

	key->type = sm->wpa == WPA_VERSION_WPA2 ?
		EAPOL_KEY_TYPE_RSN : EAPOL_KEY_TYPE_WPA;
	key_info |= version;
	if (encr && sm->wpa == WPA_VERSION_WPA2)
		key_info |= WPA_KEY_INFO_ENCR_KEY_DATA;
	if (sm->wpa != WPA_VERSION_WPA2)
		key_info |= keyidx << WPA_KEY_INFO_KEY_INDEX_SHIFT;
	WPA_PUT_BE16(key->key_info, key_info);

	alg = pairwise ? sm->pairwise : conf->wpa_group;
	if (sm->wpa == WPA_VERSION_WPA2 && !pairwise)
		WPA_PUT_BE16(key->key_length, 0);
	else
		WPA_PUT_BE16(key->key_length, wpa_cipher_key_len(alg));

	for (i = RSNA_MAX_EAPOL_RETRIES - 1; i > 0; i--) {
		sm->key_replay[i].valid = sm->key_replay[i - 1].valid;
		os_memcpy(sm->key_replay[i].counter,
			  sm->key_replay[i - 1].counter,
			  WPA_REPLAY_COUNTER_LEN);
	}
	inc_byte_array(sm->key_replay[0].counter, WPA_REPLAY_COUNTER_LEN);
	os_memcpy(key->replay_counter, sm->key_replay[0].counter,
		  WPA_REPLAY_COUNTER_LEN);
	wpa_hexdump(MSG_DEBUG, "WPA: Replay Counter",
		    key->replay_counter, WPA_REPLAY_COUNTER_LEN);
	sm->key_replay[0].valid = true;

	if (nonce)
		os_memcpy(key->key_nonce, nonce, WPA_NONCE_LEN);

	if (key_rsc)
		os_memcpy(key->key_rsc, key_rsc, WPA_KEY_RSC_LEN);

#ifdef CONFIG_TESTING_OPTIONS
	if (conf->eapol_key_reserved_random &&
	    random_get_bytes(key->key_id, sizeof(key->key_id)) < 0)
		os_memset(key->key_id, 0x11, sizeof(key->key_id));
#endif /* CONFIG_TESTING_OPTIONS */

	if (kde && !encr) {
		os_memcpy(key_data, kde, kde_len);
		WPA_PUT_BE16(key_mic + mic_len, kde_len);
#ifdef CONFIG_FILS
	} else if (!mic_len && kde) {
		const u8 *aad[1];
		size_t aad_len[1];

		WPA_PUT_BE16(key_mic, AES_BLOCK_SIZE + kde_len);
		wpa_hexdump_key(MSG_DEBUG, "Plaintext EAPOL-Key Key Data",
				kde, kde_len);

		wpa_hexdump_key(MSG_DEBUG, "WPA: KEK",
				sm->PTK.kek, sm->PTK.kek_len);
		/* AES-SIV AAD from EAPOL protocol version field (inclusive) to
		 * to Key Data (exclusive). */
		aad[0] = (u8 *) hdr;
		aad_len[0] = key_mic + 2 - (u8 *) hdr;
		if (aes_siv_encrypt(sm->PTK.kek, sm->PTK.kek_len, kde, kde_len,
				    1, aad, aad_len, key_mic + 2) < 0) {
			wpa_printf(MSG_DEBUG, "WPA: AES-SIV encryption failed");
			return;
		}

		wpa_hexdump(MSG_DEBUG, "WPA: Encrypted Key Data from SIV",
			    key_mic + 2, AES_BLOCK_SIZE + kde_len);
#endif /* CONFIG_FILS */
	} else if (encr && kde) {
		buf = os_zalloc(key_data_len);
		if (!buf) {
			os_free(hdr);
			return;
		}
		pos = buf;
		os_memcpy(pos, kde, kde_len);
		pos += kde_len;

		if (pad_len)
			*pos++ = 0xdd;

		wpa_hexdump_key(MSG_DEBUG,
				"Plaintext EAPOL-Key Key Data (+ padding)",
				buf, key_data_len);
		if (version == WPA_KEY_INFO_TYPE_HMAC_SHA1_AES ||
		    wpa_use_aes_key_wrap(sm->wpa_key_mgmt) ||
		    version == WPA_KEY_INFO_TYPE_AES_128_CMAC) {
			wpa_hexdump_key(MSG_DEBUG, "RSN: AES-WRAP using KEK",
					sm->PTK.kek, sm->PTK.kek_len);
			if (aes_wrap(sm->PTK.kek, sm->PTK.kek_len,
				     (key_data_len - 8) / 8, buf, key_data)) {
				os_free(hdr);
				bin_clear_free(buf, key_data_len);
				return;
			}
			wpa_hexdump(MSG_DEBUG,
				    "RSN: Encrypted Key Data from AES-WRAP",
				    key_data, key_data_len);
			WPA_PUT_BE16(key_mic + mic_len, key_data_len);
#if !defined(CONFIG_NO_RC4) && !defined(CONFIG_FIPS)
		} else if (sm->PTK.kek_len == 16) {
			u8 ek[32];

			wpa_printf(MSG_DEBUG,
				   "WPA: Encrypt Key Data using RC4");
			os_memcpy(key->key_iv,
				  sm->group->Counter + WPA_NONCE_LEN - 16, 16);
			inc_byte_array(sm->group->Counter, WPA_NONCE_LEN);
			os_memcpy(ek, key->key_iv, 16);
			os_memcpy(ek + 16, sm->PTK.kek, sm->PTK.kek_len);
			os_memcpy(key_data, buf, key_data_len);
			rc4_skip(ek, 32, 256, key_data, key_data_len);
			WPA_PUT_BE16(key_mic + mic_len, key_data_len);
#endif /* !(CONFIG_NO_RC4 || CONFIG_FIPS) */
		} else {
			os_free(hdr);
			bin_clear_free(buf, key_data_len);
			return;
		}
		bin_clear_free(buf, key_data_len);
	}

	if (key_info & WPA_KEY_INFO_MIC) {
		if (!sm->PTK_valid || !mic_len) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_DEBUG,
					"PTK not valid when sending EAPOL-Key frame");
			os_free(hdr);
			return;
		}

		if (wpa_eapol_key_mic(sm->PTK.kck, sm->PTK.kck_len,
				      sm->wpa_key_mgmt, version,
				      (u8 *) hdr, len, key_mic) < 0) {
			os_free(hdr);
			return;
		}
#ifdef CONFIG_TESTING_OPTIONS
		if (!pairwise &&
		    conf->corrupt_gtk_rekey_mic_probability > 0.0 &&
		    drand48() < conf->corrupt_gtk_rekey_mic_probability) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"Corrupting group EAPOL-Key Key MIC");
			key_mic[0]++;
		}
#endif /* CONFIG_TESTING_OPTIONS */
	}

	wpa_auth_set_eapol(wpa_auth, sm->addr, WPA_EAPOL_inc_EapolFramesTx, 1);
	wpa_hexdump(MSG_DEBUG, "Send EAPOL-Key msg", hdr, len);
	wpa_auth_send_eapol(wpa_auth, sm->addr, (u8 *) hdr, len,
			    sm->pairwise_set);
	os_free(hdr);
}

static int wpa_auth_get_sta_count(struct wpa_authenticator *wpa_auth)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_sta_count)
		return -1;

	return wpa_auth->cb->get_sta_count(wpa_auth->cb_ctx);
}

static void wpa_send_eapol(struct wpa_authenticator *wpa_auth,
			   struct wpa_state_machine *sm, int key_info,
			   const u8 *key_rsc, const u8 *nonce,
			   const u8 *kde, size_t kde_len,
			   int keyidx, int encr)
{
	int timeout_ms;
	int pairwise = key_info & WPA_KEY_INFO_KEY_TYPE;
	u32 ctr;

	if (!sm)
		return;

	ctr = pairwise ? sm->TimeoutCtr : sm->GTimeoutCtr;

#ifdef CONFIG_TESTING_OPTIONS
	/* When delay_eapol_tx is true, delay the EAPOL-Key transmission by
	 * sending it only on the last attempt after all timeouts for the prior
	 * skipped attemps. */
	if (wpa_auth->conf.delay_eapol_tx &&
	    ctr != wpa_auth->conf.wpa_pairwise_update_count) {
		wpa_msg(sm->wpa_auth->conf.msg_ctx, MSG_INFO,
			"DELAY-EAPOL-TX-%d", ctr);
		goto skip_tx;
	}
#endif /* CONFIG_TESTING_OPTIONS */
	__wpa_send_eapol(wpa_auth, sm, key_info, key_rsc, nonce, kde, kde_len,
			 keyidx, encr, 0);
#ifdef CONFIG_TESTING_OPTIONS
skip_tx:
#endif /* CONFIG_TESTING_OPTIONS */

	if (ctr == 1 && wpa_auth->conf.tx_status) {
		if (pairwise)
			timeout_ms = eapol_key_timeout_first;
		else if (wpa_auth_get_sta_count(wpa_auth) > 100)
			timeout_ms = eapol_key_timeout_first_group * 2;
		else
			timeout_ms = eapol_key_timeout_first_group;
	} else {
		timeout_ms = eapol_key_timeout_subseq;
	}
	if (wpa_auth->conf.wpa_disable_eapol_key_retries &&
	    (!pairwise || (key_info & WPA_KEY_INFO_MIC)))
		timeout_ms = eapol_key_timeout_no_retrans;
	if (pairwise && ctr == 1 && !(key_info & WPA_KEY_INFO_MIC))
		sm->pending_1_of_4_timeout = 1;
#ifdef CONFIG_DRIVER_BRCM_MAP
	if (wpa_auth->conf.map_4_way_handshake && wpa_auth->conf.map_eapol_key_timeout)
		timeout_ms = wpa_auth->conf.map_eapol_key_timeout;
#endif	/* CONFIG_DRIVER_BRCM_MAP */
#ifdef TEST_FUZZ
	timeout_ms = 1;
#endif /* TEST_FUZZ */
	wpa_printf(MSG_DEBUG,
		   "WPA: Use EAPOL-Key timeout of %u ms (retry counter %u)",
		   timeout_ms, ctr);
	eloop_register_timeout(timeout_ms / 1000, (timeout_ms % 1000) * 1000,
			       wpa_send_eapol_timeout, wpa_auth, sm);
}

static int wpa_verify_key_mic(int akmp, size_t pmk_len, struct wpa_ptk *PTK,
			      u8 *data, size_t data_len)
{
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	u16 key_info;
	int ret = 0;
	u8 mic[WPA_EAPOL_KEY_MIC_MAX_LEN], *mic_pos;
	size_t mic_len = wpa_mic_len(akmp, pmk_len, PTK->hash_alg);

	if (data_len < sizeof(*hdr) + sizeof(*key))
		return -1;

	hdr = (struct ieee802_1x_hdr *) data;
	key = (struct wpa_eapol_key *) (hdr + 1);
	mic_pos = (u8 *) (key + 1);
	key_info = WPA_GET_BE16(key->key_info);
	os_memcpy(mic, mic_pos, mic_len);
	os_memset(mic_pos, 0, mic_len);
	if (wpa_eapol_key_mic(PTK->kck, PTK->kck_len, akmp,
			      key_info & WPA_KEY_INFO_TYPE_MASK,
			      data, data_len, mic_pos) ||
	    os_memcmp_const(mic, mic_pos, mic_len) != 0)
		ret = -1;
	os_memcpy(mic_pos, mic, mic_len);
	return ret;
}

#ifdef CONFIG_DRIVER_BRCM_UHR
bool wpa_auth_sbt_ptk_pending(struct wpa_state_machine *sm)
{
	/* True while an SBT target PTK is stashed in sm->PTK awaiting install
	 * by brcm_hndl_link_reconfig_resp() - covers both Per-AP MLD PTK mode
	 * (per_ap_mld_ptk_valid) and Per-SMD PTK mode (per_smd_ptk_pending).
	 * Callers use this to avoid running the 4-way-HS/INITIALIZE path that
	 * would zero the pending PTK. */
	return sm && (sm->per_ap_mld_ptk_valid || sm->per_smd_ptk_pending);
}
#endif /* CONFIG_DRIVER_BRCM_UHR */

void wpa_remove_ptk(struct wpa_state_machine *sm)
{
#ifdef CONFIG_DRIVER_BRCM_UHR
	/* SBT PTK (IEEE 802.11bn Section 37.15): the target PTK is stored in
	 * sm->PTK between the prep-request handler and the prep-response
	 * handler (brcm_hndl_link_reconfig_resp()) - via
	 * uhr_per_ap_mld_ptk_process() for Per-AP MLD PTK mode, or the RRB
	 * extension strip in uhr_rrb_recv() for Per-SMD PTK mode.  A driver
	 * association event can trigger wpa_remove_ptk() inside that window
	 * and zero the pending TK, causing key_len=0 when the TK is finally
	 * installed.  Guard against this by skipping the PTK removal while
	 * either SBT PTK-pending flag is set. */
	if (sm->per_ap_mld_ptk_valid || sm->per_smd_ptk_pending) {
		wpa_printf(MSG_DEBUG,
			   "WPA: SBT PTK pending (per_ap_mld=%d per_smd=%d) - "
			   "skipping PTK removal to preserve pending target TK "
			   "(sm=%p)", sm->per_ap_mld_ptk_valid,
			   sm->per_smd_ptk_pending, sm);
		return;
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	sm->PTK_valid = false;
	os_memset(&sm->PTK, 0, sizeof(sm->PTK));

	if (!sm->wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_remove_ptk: sm->wpa_auth is NULL - "
			   "wpa_auth was already freed");
		/* Still cancel the timer and clear state */
		sm->pairwise_set = false;
		eloop_cancel_timeout(wpa_rekey_ptk, ELOOP_ALL_CTX, sm);
		return;
	}

	wpa_auth_remove_ptksa(sm->wpa_auth, sm->addr, sm->pairwise);

	if (wpa_auth_set_key(sm->wpa_auth, 0, WPA_ALG_NONE, sm->addr, 0, NULL,
			     0, KEY_FLAG_PAIRWISE))
		wpa_printf(MSG_DEBUG,
			   "RSN: PTK removal from the driver failed");

	if (sm->use_ext_key_id &&
	    wpa_auth_set_key(sm->wpa_auth, 0, WPA_ALG_NONE, sm->addr, 1, NULL,
			     0, KEY_FLAG_PAIRWISE))
		wpa_printf(MSG_DEBUG,
			   "RSN: PTK Key ID 1 removal from the driver failed");

	sm->pairwise_set = false;
	eloop_cancel_timeout(wpa_rekey_ptk, ELOOP_ALL_CTX, sm);
}

int wpa_auth_sm_event(struct wpa_state_machine *sm, enum wpa_event event)
{
	int remove_ptk = 1;

	if (!sm)
		return -1;

	if (!sm->wpa_auth) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_auth_sm_event: sm->wpa_auth is NULL - "
			   "wpa_auth was already freed");
		return -1;
	}

	wpa_auth_vlogger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			 "event %d notification", event);

	switch (event) {
	case WPA_AUTH:
#ifdef CONFIG_MESH
		/* PTKs are derived through AMPE */
		if (wpa_auth_start_ampe(sm->wpa_auth, sm->addr)) {
			/* not mesh */
			break;
		}
		return 0;
#endif /* CONFIG_MESH */
	case WPA_ASSOC:
		break;
	case WPA_DEAUTH:
	case WPA_DISASSOC:
		sm->DeauthenticationRequest = true;
		os_memset(sm->PMK, 0, sizeof(sm->PMK));
		sm->pmk_len = 0;
#ifdef CONFIG_IEEE80211R_AP
		os_memset(sm->xxkey, 0, sizeof(sm->xxkey));
		sm->xxkey_len = 0;
		os_memset(sm->pmk_r1, 0, sizeof(sm->pmk_r1));
		sm->pmk_r1_len = 0;
#endif /* CONFIG_IEEE80211R_AP */
		break;
	case WPA_REAUTH:
	case WPA_REAUTH_EAPOL:
		if (!sm->started) {
			/*
			 * When using WPS, we may end up here if the STA
			 * manages to re-associate without the previous STA
			 * entry getting removed. Consequently, we need to make
			 * sure that the WPA state machines gets initialized
			 * properly at this point.
			 */
			wpa_printf(MSG_DEBUG,
				   "WPA state machine had not been started - initialize now");
			sm->started = 1;
			sm->Init = true;
			if (wpa_sm_step(sm) == 1)
				return 1; /* should not really happen */
			sm->Init = false;

			if (wpa_auth_4way_handshake_offload(sm->wpa_auth))
				wpa_printf(MSG_DEBUG,
					   "Skip EAPOL for 4-way handshake offload case");
			else
				sm->AuthenticationRequest = true;
			break;
		}

		if (sm->ptkstart_without_success > 3) {
			wpa_printf(MSG_INFO,
				   "WPA: Multiple EAP reauth attempts without 4-way handshake completion, disconnect "
				   MACSTR, MAC2STR(sm->addr));
			sm->Disconnect = true;
			break;
		}

		if (!sm->use_ext_key_id &&
		    sm->wpa_auth->conf.wpa_deny_ptk0_rekey) {
			wpa_printf(MSG_INFO,
				   "WPA: PTK0 rekey not allowed, disconnect "
				   MACSTR, MAC2STR(wpa_auth_get_spa(sm)));
			sm->Disconnect = true;
			/* Try to encourage the STA to reconnect */
			sm->disconnect_reason =
				WLAN_REASON_CLASS3_FRAME_FROM_NONASSOC_STA;
			break;
		}

		if (sm->use_ext_key_id)
			sm->keyidx_active ^= 1; /* flip Key ID */

		if (sm->GUpdateStationKeys) {
			/*
			 * Reauthentication cancels the pending group key
			 * update for this STA.
			 */
			wpa_gkeydone_sta(sm);
			sm->PtkGroupInit = true;
		}
		sm->ReAuthenticationRequest = true;
		break;
	case WPA_ASSOC_FT:
#ifdef CONFIG_IEEE80211R_AP
#ifdef CONFIG_DRIVER_BRCM
		/* For FBT, it is trying to install PTK during FT auth
		 *  And the Brcm driver is not setting before ASSOC.
		 *  So need to reinstall on the ASSOC time
		 */
		if (sm->tk_already_set) {
			sm->tk_already_set = false;
		}
#endif /* CONFIG_DRIVER_BRCM */
		wpa_printf(MSG_DEBUG,
			   "FT: Retry PTK configuration after association");
		wpa_ft_install_ptk(sm, 1);

		/* Using FT protocol, not WPA auth state machine */
		sm->ft_completed = 1;
		wpa_auth_set_ptk_rekey_timer(sm);
		return 0;
#else /* CONFIG_IEEE80211R_AP */
		break;
#endif /* CONFIG_IEEE80211R_AP */
	case WPA_ASSOC_FILS:
#ifdef CONFIG_FILS
		wpa_printf(MSG_DEBUG,
			   "FILS: TK configuration after association");
		fils_set_tk(sm);
		sm->fils_completed = 1;
		return 0;
#else /* CONFIG_FILS */
		break;
#endif /* CONFIG_FILS */
	case WPA_DRV_STA_REMOVED:
		sm->tk_already_set = false;
		return 0;
	}

#ifdef CONFIG_IEEE80211R_AP
	sm->ft_completed = 0;
#endif /* CONFIG_IEEE80211R_AP */

	if (sm->mgmt_frame_prot && event == WPA_AUTH)
		remove_ptk = 0;
#ifdef CONFIG_FILS
	if (wpa_key_mgmt_fils(sm->wpa_key_mgmt) &&
	    (event == WPA_AUTH || event == WPA_ASSOC))
		remove_ptk = 0;
#endif /* CONFIG_FILS */
#ifdef CONFIG_ENC_ASSOC
	if (sm->auth_alg == WLAN_AUTH_EPPKE &&
	    (event == WPA_AUTH || event == WPA_ASSOC || event == WPA_REAUTH))
		remove_ptk = 0;
#endif /* CONFIG_ENC_ASSOC */
#ifdef CONFIG_IEEE8021X_AUTH
	if (sm->auth_alg == WLAN_AUTH_802_1X &&
	    (event == WPA_AUTH || event == WPA_ASSOC))
		remove_ptk = 0;
#endif /* CONFIG_IEEE8021X_AUTH */

	if (remove_ptk) {
		wpa_printf(MSG_INFO,
			   "WPA: wpa_auth_sm_event: removing PTK for sm=%p, event=%d",
			   sm, event);
#ifdef CONFIG_DRIVER_BRCM_UHR
		if (sm->per_ap_mld_ptk_valid || sm->per_smd_ptk_pending) {
			/* Protect the pending SBT target TK (Per-AP MLD or
			 * Per-SMD PTK mode) from being zeroed by the driver
			 * association/re-association event that arrives during
			 * ST preparation.  The TK will be installed  -  and the
			 * pending flag cleared  -  by
			 * brcm_hndl_link_reconfig_resp() shortly after. */
			wpa_printf(MSG_DEBUG,
				   "WPA: SBT PTK pending (per_ap_mld=%d "
				   "per_smd=%d) - skipping PTK removal in "
				   "sm_event (sm=%p)", sm->per_ap_mld_ptk_valid,
				   sm->per_smd_ptk_pending, sm);
		} else {
#endif /* CONFIG_DRIVER_BRCM_UHR */
		sm->PTK_valid = false;
		os_memset(&sm->PTK, 0, sizeof(sm->PTK));

		if (event != WPA_REAUTH_EAPOL) {
			wpa_printf(MSG_INFO,
				   "WPA: wpa_auth_sm_event: calling wpa_remove_ptk for sm=%p",
				   sm);
			wpa_remove_ptk(sm);
			wpa_printf(MSG_INFO,
				   "WPA: wpa_auth_sm_event: returned from wpa_remove_ptk for sm=%p",
				   sm);
		}
#ifdef CONFIG_DRIVER_BRCM_UHR
		}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	}

	if (sm->in_step_loop) {
		/*
		 * wpa_sm_step() is already running - avoid recursive call to
		 * it by making the existing loop process the new update.
		 */
		sm->changed = true;
		return 0;
	}
	return wpa_sm_step(sm);
}

SM_STATE(WPA_PTK, INITIALIZE)
{
	SM_ENTRY_MA(WPA_PTK, INITIALIZE, wpa_ptk);
	if (sm->Init) {
		/* Init flag is not cleared here, so avoid busy
		 * loop by claiming nothing changed. */
		sm->changed = false;
	}

	sm->keycount = 0;
	if (sm->GUpdateStationKeys)
		wpa_gkeydone_sta(sm);
	if (sm->wpa == WPA_VERSION_WPA)
		sm->PInitAKeys = false;
	if (1 /* Unicast cipher supported AND (ESS OR ((IBSS or WDS) and
	       * Local AA > Remote AA)) */) {
		sm->Pair = true;
	}
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_portEnabled, 0);
	wpa_remove_ptk(sm);
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_portValid, 0);
	sm->TimeoutCtr = 0;
#ifdef CONFIG_DRIVER_BRCM
	sm->sw_tk_installed = false;
#endif /* CONFIG_DRIVER_BRCM */
	if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) ||
	    sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP ||
	    sm->wpa_key_mgmt == WPA_KEY_MGMT_OWE) {
		wpa_auth_set_eapol(sm->wpa_auth, sm->addr,
				   WPA_EAPOL_authorized, 0);
	}
}

SM_STATE(WPA_PTK, DISCONNECT)
{
	u16 reason = sm->disconnect_reason;

	SM_ENTRY_MA(WPA_PTK, DISCONNECT, wpa_ptk);
	sm->Disconnect = false;
	sm->disconnect_reason = 0;
	if (!reason)
		reason = WLAN_REASON_PREV_AUTH_NOT_VALID;
	wpa_sta_disconnect(sm->wpa_auth, sm->addr, reason);
}

SM_STATE(WPA_PTK, DISCONNECTED)
{
	SM_ENTRY_MA(WPA_PTK, DISCONNECTED, wpa_ptk);
	sm->DeauthenticationRequest = false;
}

SM_STATE(WPA_PTK, AUTHENTICATION)
{
	SM_ENTRY_MA(WPA_PTK, AUTHENTICATION, wpa_ptk);
#ifdef CONFIG_DRIVER_BRCM_UHR
	/* Preserve a pending SBT target PTK (Per-AP MLD or Per-SMD PTK mode)
	 * stashed in sm->PTK; zeroing it here would leave key_len=0 at
	 * install time in brcm_hndl_link_reconfig_resp(). */
	if (!sm->per_ap_mld_ptk_valid && !sm->per_smd_ptk_pending) {
#endif /* CONFIG_DRIVER_BRCM_UHR */
	os_memset(&sm->PTK, 0, sizeof(sm->PTK));
	sm->PTK_valid = false;
#ifdef CONFIG_DRIVER_BRCM_UHR
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_portControl_Auto,
			   1);
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_portEnabled, 1);
	sm->AuthenticationRequest = false;
}

static void wpa_group_ensure_init(struct wpa_authenticator *wpa_auth,
				  struct wpa_group *group)
{
	if (group->first_sta_seen)
		return;
	/*
	 * System has run bit further than at the time hostapd was started
	 * potentially very early during boot up. This provides better chances
	 * of collecting more randomness on embedded systems. Re-initialize the
	 * GMK and Counter here to improve their strength if there was not
	 * enough entropy available immediately after system startup.
	 */
	wpa_printf(MSG_DEBUG,
		   "WPA: Re-initialize GMK/Counter on first station");
	if (random_pool_ready() != 1) {
		wpa_printf(MSG_INFO,
			   "WPA: Not enough entropy in random pool to proceed - reject first 4-way handshake");
		group->reject_4way_hs_for_entropy = true;
	} else {
		group->first_sta_seen = true;
		group->reject_4way_hs_for_entropy = false;
	}

	if (wpa_group_init_gmk_and_counter(wpa_auth, group) < 0 ||
	    wpa_gtk_update(wpa_auth, group) < 0 ||
	    wpa_group_config_group_keys(wpa_auth, group) < 0) {
		wpa_printf(MSG_INFO, "WPA: GMK/GTK setup failed");
		group->first_sta_seen = false;
		group->reject_4way_hs_for_entropy = true;
	}
}

SM_STATE(WPA_PTK, AUTHENTICATION2)
{
	SM_ENTRY_MA(WPA_PTK, AUTHENTICATION2, wpa_ptk);

	wpa_group_ensure_init(sm->wpa_auth, sm->group);
	sm->ReAuthenticationRequest = false;

	/*
	 * Definition of ANonce selection in IEEE Std 802.11i-2004 is somewhat
	 * ambiguous. The Authenticator state machine uses a counter that is
	 * incremented by one for each 4-way handshake. However, the security
	 * analysis of 4-way handshake points out that unpredictable nonces
	 * help in preventing precomputation attacks. Instead of the state
	 * machine definition, use an unpredictable nonce value here to provide
	 * stronger protection against potential precomputation attacks.
	 */
	if (random_get_bytes(sm->ANonce, WPA_NONCE_LEN)) {
		wpa_printf(MSG_ERROR,
			   "WPA: Failed to get random data for ANonce.");
		sm->Disconnect = true;
		return;
	}
	wpa_hexdump(MSG_DEBUG, "WPA: Assign ANonce", sm->ANonce,
		    WPA_NONCE_LEN);
	/* IEEE 802.11i does not clear TimeoutCtr here, but this is more
	 * logical place than INITIALIZE since AUTHENTICATION2 can be
	 * re-entered on ReAuthenticationRequest without going through
	 * INITIALIZE. */
	sm->TimeoutCtr = 0;
}

static int wpa_auth_sm_ptk_update(struct wpa_state_machine *sm)
{
	if (random_get_bytes(sm->ANonce, WPA_NONCE_LEN)) {
		wpa_printf(MSG_ERROR,
			   "WPA: Failed to get random data for ANonce");
		sm->Disconnect = true;
		return -1;
	}
	wpa_hexdump(MSG_DEBUG, "WPA: Assign new ANonce", sm->ANonce,
		    WPA_NONCE_LEN);
	sm->TimeoutCtr = 0;
	return 0;
}

SM_STATE(WPA_PTK, INITPMK)
{
	u8 msk[2 * PMK_LEN];
	size_t len = 2 * PMK_LEN;

	SM_ENTRY_MA(WPA_PTK, INITPMK, wpa_ptk);
#ifdef CONFIG_IEEE80211R_AP
	sm->xxkey_len = 0;
#endif /* CONFIG_IEEE80211R_AP */
	if (sm->pmksa) {
		wpa_printf(MSG_DEBUG, "WPA: PMK from PMKSA cache");
		os_memcpy(sm->PMK, sm->pmksa->pmk, sm->pmksa->pmk_len);
		sm->pmk_len = sm->pmksa->pmk_len;
#ifdef CONFIG_DPP
	} else if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP) {
		wpa_printf(MSG_DEBUG,
			   "DPP: No PMKSA cache entry for STA - reject connection");
		sm->Disconnect = true;
		sm->disconnect_reason = WLAN_REASON_INVALID_PMKID;
		return;
#endif /* CONFIG_DPP */
	} else if (wpa_auth_get_msk(sm->wpa_auth, wpa_auth_get_spa(sm),
				    msk, &len) == 0) {
		unsigned int pmk_len;

		if (wpa_key_mgmt_sha384(sm->wpa_key_mgmt))
			pmk_len = PMK_LEN_SUITE_B_192;
		else
			pmk_len = PMK_LEN;
		wpa_printf(MSG_DEBUG,
			   "WPA: PMK from EAPOL state machine (MSK len=%zu PMK len=%u)",
			   len, pmk_len);
		if (len < pmk_len) {
			wpa_printf(MSG_DEBUG,
				   "WPA: MSK not long enough (%zu) to create PMK (%u)",
				   len, pmk_len);
			sm->Disconnect = true;
			return;
		}
		os_memcpy(sm->PMK, msk, pmk_len);
		sm->pmk_len = pmk_len;
#ifdef CONFIG_IEEE80211R_AP
		if (len >= 2 * PMK_LEN) {
			if (wpa_key_mgmt_sha384(sm->wpa_key_mgmt)) {
				os_memcpy(sm->xxkey, msk, SHA384_MAC_LEN);
				sm->xxkey_len = SHA384_MAC_LEN;
			} else {
				os_memcpy(sm->xxkey, msk + PMK_LEN, PMK_LEN);
				sm->xxkey_len = PMK_LEN;
			}
		}
#endif /* CONFIG_IEEE80211R_AP */
	} else {
		wpa_printf(MSG_DEBUG, "WPA: Could not get PMK, get_msk: %p",
			   sm->wpa_auth->cb->get_msk);
		sm->Disconnect = true;
		return;
	}
	forced_memzero(msk, sizeof(msk));

	sm->req_replay_counter_used = 0;
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_keyRun, false);
}

SM_STATE(WPA_PTK, INITPSK)
{
	const u8 *psk;
	size_t psk_len;

	SM_ENTRY_MA(WPA_PTK, INITPSK, wpa_ptk);
	psk = wpa_auth_get_psk(sm->wpa_auth, sm->addr, sm->p2p_dev_addr, NULL,
			       &psk_len, NULL);
	if (psk) {
		os_memcpy(sm->PMK, psk, psk_len);
		sm->pmk_len = psk_len;
#ifdef CONFIG_IEEE80211R_AP
		sm->xxkey_len = PMK_LEN;
#ifdef CONFIG_SAE
		if (sm->wpa_key_mgmt == WPA_KEY_MGMT_FT_SAE_EXT_KEY &&
		    (psk_len == SHA512_MAC_LEN || psk_len == SHA384_MAC_LEN ||
		     psk_len == SHA256_MAC_LEN))
			sm->xxkey_len = psk_len;
#endif /* CONFIG_SAE */
		os_memcpy(sm->xxkey, psk, sm->xxkey_len);
#endif /* CONFIG_IEEE80211R_AP */
	}
#ifdef CONFIG_SAE
	if (wpa_auth_uses_sae(sm) && sm->pmksa) {
		wpa_printf(MSG_DEBUG, "SAE: PMK from PMKSA cache (len=%zu)",
			   sm->pmksa->pmk_len);
		os_memcpy(sm->PMK, sm->pmksa->pmk, sm->pmksa->pmk_len);
		sm->pmk_len = sm->pmksa->pmk_len;
#ifdef CONFIG_IEEE80211R_AP
		os_memcpy(sm->xxkey, sm->pmksa->pmk, sm->pmksa->pmk_len);
		sm->xxkey_len = sm->pmksa->pmk_len;
#endif /* CONFIG_IEEE80211R_AP */
	}
#endif /* CONFIG_SAE */
	sm->req_replay_counter_used = 0;
}

SM_STATE(WPA_PTK, PTKSTART)
{
	u8 *buf;
	size_t buf_len = 2 + RSN_SELECTOR_LEN + PMKID_LEN;
	u8 *pmkid = NULL;
	size_t kde_len = 0;
	u16 key_info;
#ifdef CONFIG_TESTING_OPTIONS
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
#endif /* CONFIG_TESTING_OPTIONS */
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	char *ifname = NULL;
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	SM_ENTRY_MA(WPA_PTK, PTKSTART, wpa_ptk);
	sm->PTKRequest = false;
	sm->TimeoutEvt = false;
	sm->alt_snonce_valid = false;
	sm->ptkstart_without_success++;

	sm->TimeoutCtr++;
	if (sm->TimeoutCtr > sm->wpa_auth->conf.wpa_pairwise_update_count) {
		/* No point in sending the EAPOL-Key - we will disconnect
		 * immediately following this. */
		return;
	}
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	ifname = wpa_auth_get_ifname(sm->wpa_auth);
	CE_SEND_CEVENT_A2C_EXT(ifname, (struct ether_addr *)sm->addr, 0, 0, CEVENT_ST_HOSTAPD,
		CEVENT_A2C_MT_M1_TX, CEVENT_FRAME_DIR_TX, NULL, 0);
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
#ifdef CONFIG_IEEE80211BE
	if (sm->mld_assoc_link_id >= 0)
		buf_len += 2 + RSN_SELECTOR_LEN + ETH_ALEN;
#endif /* CONFIG_IEEE80211BE */
#ifdef CONFIG_TESTING_OPTIONS
	if (conf->eapol_m1_elements)
		buf_len += wpabuf_len(conf->eapol_m1_elements);
#endif /* CONFIG_TESTING_OPTIONS */

	buf = os_zalloc(buf_len);
	if (!buf)
		return;

	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 1/4 msg of 4-Way Handshake");
	/*
	 * For infrastructure BSS cases, it is better for the AP not to include
	 * the PMKID KDE in EAPOL-Key msg 1/4 since it could be used to initiate
	 * offline search for the passphrase/PSK without having to be able to
	 * capture a 4-way handshake from a STA that has access to the network.
	 *
	 * For IBSS cases, addition of PMKID KDE could be considered even with
	 * WPA2-PSK cases that use multiple PSKs, but only if there is a single
	 * possible PSK for this STA. However, this should not be done unless
	 * there is support for using that information on the supplicant side.
	 * The concern about exposing PMKID unnecessarily in infrastructure BSS
	 * cases would also apply here, but at least in the IBSS case, this
	 * would cover a potential real use case.
	 */
	if (sm->wpa == WPA_VERSION_WPA2 &&
	    (wpa_key_mgmt_wpa_ieee8021x(sm->wpa_key_mgmt) ||
	     (sm->wpa_key_mgmt == WPA_KEY_MGMT_OWE && sm->pmksa) ||
	     wpa_key_mgmt_sae(sm->wpa_key_mgmt))) {
		pmkid = buf;
		kde_len = 2 + RSN_SELECTOR_LEN + PMKID_LEN;
		pmkid[0] = WLAN_EID_VENDOR_SPECIFIC;
		pmkid[1] = RSN_SELECTOR_LEN + PMKID_LEN;
		RSN_SELECTOR_PUT(&pmkid[2], RSN_KEY_DATA_PMKID);
		if (sm->pmksa) {
			wpa_hexdump(MSG_DEBUG,
				    "RSN: Message 1/4 PMKID from PMKSA entry",
				    sm->pmksa->pmkid, PMKID_LEN);
			os_memcpy(&pmkid[2 + RSN_SELECTOR_LEN],
				  sm->pmksa->pmkid, PMKID_LEN);
		} else if (wpa_key_mgmt_suite_b(sm->wpa_key_mgmt)) {
			/* No KCK available to derive PMKID */
			wpa_printf(MSG_DEBUG,
				   "RSN: No KCK available to derive PMKID for message 1/4");
			pmkid = NULL;
#ifdef CONFIG_FILS
		} else if (wpa_key_mgmt_fils(sm->wpa_key_mgmt)) {
			if (sm->pmkid_set) {
				wpa_hexdump(MSG_DEBUG,
					    "RSN: Message 1/4 PMKID from FILS/ERP",
					    sm->pmkid, PMKID_LEN);
				os_memcpy(&pmkid[2 + RSN_SELECTOR_LEN],
					  sm->pmkid, PMKID_LEN);
			} else {
				/* No PMKID available */
				wpa_printf(MSG_DEBUG,
					   "RSN: No FILS/ERP PMKID available for message 1/4");
				pmkid = NULL;
			}
#endif /* CONFIG_FILS */
#ifdef CONFIG_IEEE80211R_AP
		} else if (wpa_key_mgmt_ft(sm->wpa_key_mgmt) &&
			   sm->ft_completed) {
			wpa_printf(MSG_DEBUG,
				   "FT: No PMKID in message 1/4 when using FT protocol");
			pmkid = NULL;
#endif /* CONFIG_IEEE80211R_AP */
#ifdef CONFIG_SAE
		} else if (wpa_key_mgmt_sae(sm->wpa_key_mgmt)) {
			if (sm->pmkid_set) {
				wpa_hexdump(MSG_DEBUG,
					    "RSN: Message 1/4 PMKID from SAE",
					    sm->pmkid, PMKID_LEN);
				os_memcpy(&pmkid[2 + RSN_SELECTOR_LEN],
					  sm->pmkid, PMKID_LEN);
			} else {
				/* No PMKID available */
				wpa_printf(MSG_DEBUG,
					   "RSN: No SAE PMKID available for message 1/4");
				pmkid = NULL;
			}
#endif /* CONFIG_SAE */
		} else {
			/*
			 * Calculate PMKID since no PMKSA cache entry was
			 * available with pre-calculated PMKID.
			 */
			rsn_pmkid(sm->PMK, sm->pmk_len,
				  wpa_auth_get_aa(sm),
				  wpa_auth_get_spa(sm),
				  &pmkid[2 + RSN_SELECTOR_LEN],
				  sm->wpa_key_mgmt);
			wpa_hexdump(MSG_DEBUG,
				    "RSN: Message 1/4 PMKID derived from PMK",
				    &pmkid[2 + RSN_SELECTOR_LEN], PMKID_LEN);
		}
	}
	if (!pmkid)
		kde_len = 0;

#ifdef CONFIG_IEEE80211BE
	if (sm->mld_assoc_link_id >= 0) {
		wpa_printf(MSG_DEBUG,
			   "RSN: MLD: Add MAC Address KDE: kde_len=%zu",
			   kde_len);
		wpa_add_kde(buf + kde_len, RSN_KEY_DATA_MAC_ADDR,
			    sm->wpa_auth->mld_addr, ETH_ALEN, NULL, 0);
		kde_len += 2 + RSN_SELECTOR_LEN + ETH_ALEN;
	}
#endif /* CONFIG_IEEE80211BE */

#ifdef CONFIG_TESTING_OPTIONS
	if (conf->eapol_m1_elements) {
		os_memcpy(buf + kde_len, wpabuf_head(conf->eapol_m1_elements),
			  wpabuf_len(conf->eapol_m1_elements));
		kde_len += wpabuf_len(conf->eapol_m1_elements);
	}
#endif /* CONFIG_TESTING_OPTIONS */

	key_info = WPA_KEY_INFO_ACK | WPA_KEY_INFO_KEY_TYPE;
	if (sm->pairwise_set && sm->wpa != WPA_VERSION_WPA)
		key_info |= WPA_KEY_INFO_SECURE;
	wpa_send_eapol(sm->wpa_auth, sm, key_info, NULL,
		       sm->ANonce, kde_len ? buf : NULL, kde_len, 0, 0);
	os_free(buf);
}

static int wpa_derive_ptk(struct wpa_state_machine *sm, const u8 *snonce,
			  const u8 *pmk, unsigned int pmk_len,
			  struct wpa_ptk *ptk, int force_sha256,
			  u8 *pmk_r0, u8 *pmk_r1, u8 *pmk_r0_name,
			  size_t *key_len, bool no_kdk)
{
	const u8 *z = NULL;
	size_t z_len = 0, kdk_len;
	int akmp;
	int ret;

	if (sm->wpa_auth->conf.force_kdk_derivation ||
	    (!no_kdk && sm->wpa_auth->conf.secure_ltf &&
	     ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF)))
		kdk_len = WPA_KDK_MAX_LEN;
	else
		kdk_len = 0;

#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		if (sm->ft_completed) {
			u8 ptk_name[WPA_PMK_NAME_LEN];

			ret = wpa_pmk_r1_to_ptk(sm->pmk_r1, sm->pmk_r1_len,
						sm->SNonce, sm->ANonce,
						wpa_auth_get_spa(sm),
						wpa_auth_get_aa(sm),
						sm->pmk_r1_name, ptk,
						ptk_name, sm->wpa_key_mgmt,
						sm->pairwise, kdk_len);
		} else {
			ret = wpa_auth_derive_ptk_ft(sm, ptk, pmk_r0, pmk_r1,
						     pmk_r0_name, key_len,
						     kdk_len);
		}
		if (ret) {
			wpa_printf(MSG_ERROR, "FT: PTK derivation failed");
			return ret;
		}

#ifdef CONFIG_PASN
		if (!no_kdk && sm->wpa_auth->conf.secure_ltf &&
		    ieee802_11_rsnx_capab(sm->rsnxe,
					  WLAN_RSNX_CAPAB_SECURE_LTF)) {
			ret = wpa_ltf_keyseed(ptk, sm->wpa_key_mgmt,
					      sm->pairwise);
			if (ret) {
				wpa_printf(MSG_ERROR,
					   "FT: LTF keyseed derivation failed");
			}
		}
#endif /* CONFIG_PASN */
		return ret;
	}
#endif /* CONFIG_IEEE80211R_AP */

#ifdef CONFIG_DPP2
	if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP && sm->dpp_z) {
		z = wpabuf_head(sm->dpp_z);
		z_len = wpabuf_len(sm->dpp_z);
	}
#endif /* CONFIG_DPP2 */

#ifdef CONFIG_DRIVER_BRCM_UHR /* IEEE 802.11bn Per-SMD/Per-AP MLD PTK support */
	/* Both Per-SMD and Per-AP MLD PTK modes append SMD_ID to the KDF
	 * context to bind the resulting key material to the SMD.
	 * Per-AP MLD PTK additionally extends the PRF output by pmk_len bytes
	 * to produce SMD_KDK alongside the normal PTK fields. */
	const u8 *smd_id = NULL;
	size_t smd_kdk_len = 0;
	if (sm->smd_id_set) {
		smd_id = sm->smd_id;
		if (SMD_CAP_GET_PTK_MODE(sm->smd_capabilities) ==
		    SMD_PTK_MODE_PER_SMD) {
			wpa_printf(MSG_DEBUG,
				   "WPA: Per-SMD PTK: appending SMD_ID " MACSTR
				   " to KDF context", MAC2STR(smd_id));
		} else {
			smd_kdk_len = pmk_len;
			wpa_printf(MSG_DEBUG,
				   "WPA: Per-AP MLD PTK: appending SMD_ID " MACSTR
				   " to KDF context and extending PRF by %zu "
				   "bytes for SMD_KDK",
				   MAC2STR(smd_id), smd_kdk_len);
		}
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	akmp = sm->wpa_key_mgmt;
	if (force_sha256)
		akmp |= WPA_KEY_MGMT_PSK_SHA256;
	ret = wpa_pmk_to_ptk(pmk, pmk_len, "Pairwise key expansion",
			     wpa_auth_get_aa(sm), wpa_auth_get_spa(sm),
			     sm->ANonce, snonce, ptk, akmp,
#ifndef CONFIG_DRIVER_BRCM_UHR
			     sm->pairwise, z, z_len, kdk_len);
#else
			     sm->pairwise, z, z_len, smd_id, kdk_len,
			     smd_kdk_len);
#endif /* CONFIG_DRIVER_BRCM_UHR */
	if (ret) {
		wpa_printf(MSG_DEBUG,
			   "WPA: PTK derivation failed");
		return ret;
	}

#ifdef CONFIG_PASN
	if (!no_kdk && sm->wpa_auth->conf.secure_ltf &&
	    ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF)) {
		ret = wpa_ltf_keyseed(ptk, sm->wpa_key_mgmt, sm->pairwise);
		if (ret) {
			wpa_printf(MSG_DEBUG,
				   "WPA: LTF keyseed derivation failed");
		}
	}
#endif /* CONFIG_PASN */
	return ret;
}

#ifdef CONFIG_FILS

int fils_auth_pmk_to_ptk(struct wpa_state_machine *sm, const u8 *pmk,
			 size_t pmk_len, const u8 *snonce, const u8 *anonce,
			 const u8 *dhss, size_t dhss_len,
			 struct wpabuf *g_sta, struct wpabuf *g_ap)
{
	u8 ick[FILS_ICK_MAX_LEN];
	size_t ick_len;
	int res;
	u8 fils_ft[FILS_FT_MAX_LEN];
	size_t fils_ft_len = 0, kdk_len;

	if (sm->wpa_auth->conf.force_kdk_derivation ||
	    (sm->wpa_auth->conf.secure_ltf &&
	     ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF)))
		kdk_len = WPA_KDK_MAX_LEN;
	else
		kdk_len = 0;

	res = fils_pmk_to_ptk(pmk, pmk_len, wpa_auth_get_spa(sm),
			      wpa_auth_get_aa(sm),
			      snonce, anonce, dhss, dhss_len,
			      &sm->PTK, ick, &ick_len,
			      sm->wpa_key_mgmt, sm->pairwise,
			      fils_ft, &fils_ft_len, kdk_len);
	if (res < 0)
		return res;

#ifdef CONFIG_PASN
	if (sm->wpa_auth->conf.secure_ltf &&
	    ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF)) {
		res = wpa_ltf_keyseed(&sm->PTK, sm->wpa_key_mgmt, sm->pairwise);
		if (res) {
			wpa_printf(MSG_ERROR,
				   "FILS: LTF keyseed derivation failed");
			return res;
		}
	}
#endif /* CONFIG_PASN */

	sm->PTK_valid = true;
	sm->tk_already_set = false;

#ifdef CONFIG_IEEE80211R_AP
	if (fils_ft_len) {
		struct wpa_authenticator *wpa_auth = sm->wpa_auth;
		struct wpa_auth_config *conf = &wpa_auth->conf;
		u8 pmk_r0[PMK_LEN_MAX], pmk_r0_name[WPA_PMK_NAME_LEN];

		if (wpa_derive_pmk_r0(fils_ft, fils_ft_len,
				      conf->ssid, conf->ssid_len,
				      conf->mobility_domain,
				      conf->r0_key_holder,
				      conf->r0_key_holder_len,
				      wpa_auth_get_spa(sm), pmk_r0, pmk_r0_name,
				      sm->wpa_key_mgmt) < 0)
			return -1;

		wpa_ft_store_pmk_fils(sm, pmk_r0, pmk_r0_name);
		forced_memzero(fils_ft, sizeof(fils_ft));

		res = wpa_derive_pmk_r1_name(pmk_r0_name, conf->r1_key_holder,
					     wpa_auth_get_spa(sm),
					     sm->pmk_r1_name,
					     fils_ft_len);
		forced_memzero(pmk_r0, PMK_LEN_MAX);
		if (res < 0)
			return -1;
		wpa_hexdump(MSG_DEBUG, "FILS+FT: PMKR1Name", sm->pmk_r1_name,
			    WPA_PMK_NAME_LEN);
		sm->pmk_r1_name_valid = 1;
	}
#endif /* CONFIG_IEEE80211R_AP */

	res = fils_key_auth_sk(ick, ick_len, snonce, anonce,
			       wpa_auth_get_spa(sm),
			       wpa_auth_get_aa(sm),
			       g_sta ? wpabuf_head(g_sta) : NULL,
			       g_sta ? wpabuf_len(g_sta) : 0,
			       g_ap ? wpabuf_head(g_ap) : NULL,
			       g_ap ? wpabuf_len(g_ap) : 0,
			       sm->wpa_key_mgmt, sm->fils_key_auth_sta,
			       sm->fils_key_auth_ap,
			       &sm->fils_key_auth_len);
	forced_memzero(ick, sizeof(ick));

	/* Store nonces for (Re)Association Request/Response frame processing */
	os_memcpy(sm->SNonce, snonce, FILS_NONCE_LEN);
	os_memcpy(sm->ANonce, anonce, FILS_NONCE_LEN);

	return res;
}

static int wpa_aead_decrypt(struct wpa_state_machine *sm, struct wpa_ptk *ptk,
			    u8 *buf, size_t buf_len, u16 *_key_data_len)
{
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	u8 *pos;
	u16 key_data_len;
	u8 *tmp;
	const u8 *aad[1];
	size_t aad_len[1];

	hdr = (struct ieee802_1x_hdr *) buf;
	key = (struct wpa_eapol_key *) (hdr + 1);
	pos = (u8 *) (key + 1);
	key_data_len = WPA_GET_BE16(pos);
	if (key_data_len < AES_BLOCK_SIZE ||
	    key_data_len > buf_len - sizeof(*hdr) - sizeof(*key) - 2) {
		wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"No room for AES-SIV data in the frame");
		return -1;
	}
	pos += 2; /* Pointing at the Encrypted Key Data field */

	tmp = os_malloc(key_data_len);
	if (!tmp)
		return -1;

	/* AES-SIV AAD from EAPOL protocol version field (inclusive) to
	 * to Key Data (exclusive). */
	aad[0] = buf;
	aad_len[0] = pos - buf;
	if (aes_siv_decrypt(ptk->kek, ptk->kek_len, pos, key_data_len,
			    1, aad, aad_len, tmp) < 0) {
		wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"Invalid AES-SIV data in the frame");
		bin_clear_free(tmp, key_data_len);
		return -1;
	}

	/* AEAD decryption and validation completed successfully */
	key_data_len -= AES_BLOCK_SIZE;
	wpa_hexdump_key(MSG_DEBUG, "WPA: Decrypted Key Data",
			tmp, key_data_len);

	/* Replace Key Data field with the decrypted version */
	os_memcpy(pos, tmp, key_data_len);
	pos -= 2; /* Key Data Length field */
	WPA_PUT_BE16(pos, key_data_len);
	bin_clear_free(tmp, key_data_len);
	if (_key_data_len)
		*_key_data_len = key_data_len;
	return 0;
}

const u8 * wpa_fils_validate_fils_session(struct wpa_state_machine *sm,
					  const u8 *ies, size_t ies_len,
					  const u8 *fils_session)
{
	const u8 *ie, *end;
	const u8 *session = NULL;

	if (!wpa_key_mgmt_fils(sm->wpa_key_mgmt)) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Not a FILS AKM - reject association");
		return NULL;
	}

	/* Verify Session element */
	ie = ies;
	end = ((const u8 *) ie) + ies_len;
	while (ie + 1 < end) {
		if (ie + 2 + ie[1] > end)
			break;
		if (ie[0] == WLAN_EID_EXTENSION &&
		    ie[1] >= 1 + FILS_SESSION_LEN &&
		    ie[2] == WLAN_EID_EXT_FILS_SESSION) {
			session = ie;
			break;
		}
		ie += 2 + ie[1];
	}

	if (!session) {
		wpa_printf(MSG_DEBUG,
			   "FILS: %s: Could not find FILS Session element in Assoc Req - reject",
			   __func__);
		return NULL;
	}

	if (!fils_session) {
		wpa_printf(MSG_DEBUG,
			   "FILS: %s: Could not find FILS Session element in STA entry - reject",
			   __func__);
		return NULL;
	}

	if (os_memcmp(fils_session, session + 3, FILS_SESSION_LEN) != 0) {
		wpa_printf(MSG_DEBUG, "FILS: Session mismatch");
		wpa_hexdump(MSG_DEBUG, "FILS: Expected FILS Session",
			    fils_session, FILS_SESSION_LEN);
		wpa_hexdump(MSG_DEBUG, "FILS: Received FILS Session",
			    session + 3, FILS_SESSION_LEN);
		return NULL;
	}
	return session;
}

int wpa_fils_validate_key_confirm(struct wpa_state_machine *sm, const u8 *ies,
				  size_t ies_len)
{
	struct ieee802_11_elems elems;

	if (ieee802_11_parse_elems(ies, ies_len, &elems, 1) == ParseFailed) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Failed to parse decrypted elements");
		return -1;
	}

	if (!elems.fils_session) {
		wpa_printf(MSG_DEBUG, "FILS: No FILS Session element");
		return -1;
	}

	if (!elems.fils_key_confirm) {
		wpa_printf(MSG_DEBUG, "FILS: No FILS Key Confirm element");
		return -1;
	}

	if (elems.fils_key_confirm_len != sm->fils_key_auth_len) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Unexpected Key-Auth length %d (expected %zu)",
			   elems.fils_key_confirm_len,
			   sm->fils_key_auth_len);
		return -1;
	}

	if (os_memcmp(elems.fils_key_confirm, sm->fils_key_auth_sta,
		      sm->fils_key_auth_len) != 0) {
		wpa_printf(MSG_DEBUG, "FILS: Key-Auth mismatch");
		wpa_hexdump(MSG_DEBUG, "FILS: Received Key-Auth",
			    elems.fils_key_confirm, elems.fils_key_confirm_len);
		wpa_hexdump(MSG_DEBUG, "FILS: Expected Key-Auth",
			    sm->fils_key_auth_sta, sm->fils_key_auth_len);
		return -1;
	}

	return 0;
}

int fils_decrypt_assoc(struct wpa_state_machine *sm, const u8 *fils_session,
		       const struct ieee80211_mgmt *mgmt, size_t frame_len,
		       u8 *pos, size_t left)
{
	u16 fc, stype;
	const u8 *end, *ie_start, *ie, *session, *crypt;
	const u8 *aad[5];
	size_t aad_len[5];

	if (!sm || !sm->PTK_valid) {
		wpa_printf(MSG_DEBUG,
			   "FILS: No KEK to decrypt Assocication Request frame");
		return -1;
	}

	if (!wpa_key_mgmt_fils(sm->wpa_key_mgmt)) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Not a FILS AKM - reject association");
		return -1;
	}

	end = ((const u8 *) mgmt) + frame_len;
	fc = le_to_host16(mgmt->frame_control);
	stype = WLAN_FC_GET_STYPE(fc);
	if (stype == WLAN_FC_STYPE_REASSOC_REQ)
		ie_start = mgmt->u.reassoc_req.variable;
	else
		ie_start = mgmt->u.assoc_req.variable;
	ie = ie_start;

	/*
	 * Find FILS Session element which is the last unencrypted element in
	 * the frame.
	 */
	session = wpa_fils_validate_fils_session(sm, ie, end - ie,
						 fils_session);
	if (!session) {
		wpa_printf(MSG_DEBUG, "FILS: Session validation failed");
		return -1;
	}

	crypt = session + 2 + session[1];

	if (end - crypt < AES_BLOCK_SIZE) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Too short frame to include AES-SIV data");
		return -1;
	}

	/* AES-SIV AAD vectors */

	/* The STA's MAC address */
	aad[0] = mgmt->sa;
	aad_len[0] = ETH_ALEN;
	/* The AP's BSSID */
	aad[1] = mgmt->da;
	aad_len[1] = ETH_ALEN;
	/* The STA's nonce */
	aad[2] = sm->SNonce;
	aad_len[2] = FILS_NONCE_LEN;
	/* The AP's nonce */
	aad[3] = sm->ANonce;
	aad_len[3] = FILS_NONCE_LEN;
	/*
	 * The (Re)Association Request frame from the Capability Information
	 * field to the FILS Session element (both inclusive).
	 */
	aad[4] = (const u8 *) &mgmt->u.assoc_req.capab_info;
	aad_len[4] = crypt - aad[4];

	if (aes_siv_decrypt(sm->PTK.kek, sm->PTK.kek_len, crypt, end - crypt,
			    5, aad, aad_len, pos + (crypt - ie_start)) < 0) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Invalid AES-SIV data in the frame");
		return -1;
	}
	wpa_hexdump(MSG_DEBUG, "FILS: Decrypted Association Request elements",
		    pos, left - AES_BLOCK_SIZE);

	if (wpa_fils_validate_key_confirm(sm, pos, left - AES_BLOCK_SIZE) < 0) {
		wpa_printf(MSG_DEBUG, "FILS: Key Confirm validation failed");
		return -1;
	}

	return left - AES_BLOCK_SIZE;
}

int fils_encrypt_assoc(struct wpa_state_machine *sm, u8 *buf,
		       size_t current_len, size_t max_len,
		       const struct wpabuf *hlp)
{
	u8 *end = buf + max_len;
	u8 *pos = buf + current_len;
	struct ieee80211_mgmt *mgmt;
	struct wpabuf *plain;
	const u8 *aad[5];
	size_t aad_len[5];

	if (!sm || !sm->PTK_valid)
		return -1;

	wpa_hexdump(MSG_DEBUG,
		    "FILS: Association Response frame before FILS processing",
		    buf, current_len);

	mgmt = (struct ieee80211_mgmt *) buf;

	/* AES-SIV AAD vectors */

	/* The AP's BSSID */
	aad[0] = mgmt->sa;
	aad_len[0] = ETH_ALEN;
	/* The STA's MAC address */
	aad[1] = mgmt->da;
	aad_len[1] = ETH_ALEN;
	/* The AP's nonce */
	aad[2] = sm->ANonce;
	aad_len[2] = FILS_NONCE_LEN;
	/* The STA's nonce */
	aad[3] = sm->SNonce;
	aad_len[3] = FILS_NONCE_LEN;
	/*
	 * The (Re)Association Response frame from the Capability Information
	 * field (the same offset in both Association and Reassociation
	 * Response frames) to the FILS Session element (both inclusive).
	 */
	aad[4] = (const u8 *) &mgmt->u.assoc_resp.capab_info;
	aad_len[4] = pos - aad[4];

	/* The following elements will be encrypted with AES-SIV */
	plain = fils_prepare_plainbuf(sm, hlp);
	if (!plain) {
		wpa_printf(MSG_DEBUG, "FILS: Plain buffer prep failed");
		return -1;
	}

	if (pos + wpabuf_len(plain) + AES_BLOCK_SIZE > end) {
		wpa_printf(MSG_DEBUG,
			   "FILS: Not enough room for FILS elements");
		wpabuf_clear_free(plain);
		return -1;
	}

	wpa_hexdump_buf_key(MSG_DEBUG, "FILS: Association Response plaintext",
			    plain);

	if (aes_siv_encrypt(sm->PTK.kek, sm->PTK.kek_len,
			    wpabuf_head(plain), wpabuf_len(plain),
			    5, aad, aad_len, pos) < 0) {
		wpabuf_clear_free(plain);
		return -1;
	}

	wpa_hexdump(MSG_DEBUG,
		    "FILS: Encrypted Association Response elements",
		    pos, AES_BLOCK_SIZE + wpabuf_len(plain));
	current_len += wpabuf_len(plain) + AES_BLOCK_SIZE;
	wpabuf_clear_free(plain);

	sm->fils_completed = 1;

	return current_len;
}

static struct wpabuf * fils_prepare_plainbuf(struct wpa_state_machine *sm,
					     const struct wpabuf *hlp)
{
	struct wpabuf *plain;
	u8 *len, *tmp, *tmp2;
	u8 hdr[2];
	u8 *gtk, stub_gtk[32];
	size_t gtk_len;
	struct wpa_group *gsm;
	size_t plain_len;
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;

	plain_len = 1000 + ieee80211w_kde_len(sm);
	if (conf->transition_disable)
		plain_len += 2 + RSN_SELECTOR_LEN + 1;
	plain = wpabuf_alloc(plain_len);
	if (!plain)
		return NULL;

	/* TODO: FILS Public Key */

	/* FILS Key Confirmation */
	wpabuf_put_u8(plain, WLAN_EID_EXTENSION); /* Element ID */
	wpabuf_put_u8(plain, 1 + sm->fils_key_auth_len); /* Length */
	/* Element ID Extension */
	wpabuf_put_u8(plain, WLAN_EID_EXT_FILS_KEY_CONFIRM);
	wpabuf_put_data(plain, sm->fils_key_auth_ap, sm->fils_key_auth_len);

	/* FILS HLP Container */
	if (hlp)
		wpabuf_put_buf(plain, hlp);

	/* TODO: FILS IP Address Assignment */

	/* Key Delivery */
	gsm = sm->group;
	wpabuf_put_u8(plain, WLAN_EID_EXTENSION); /* Element ID */
	len = wpabuf_put(plain, 1);
	wpabuf_put_u8(plain, WLAN_EID_EXT_KEY_DELIVERY);
	wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN,
			    wpabuf_put(plain, WPA_KEY_RSC_LEN));
	/* GTK KDE */
	gtk = gsm->GTK[gsm->GN - 1];
	gtk_len = gsm->GTK_len;
	if (conf->disable_gtk) {
		/*
		 * Provide unique random GTK to each STA to prevent use
		 * of GTK in the BSS.
		 */
		if (random_get_bytes(stub_gtk, gtk_len) < 0) {
			wpabuf_clear_free(plain);
			return NULL;
		}
		gtk = stub_gtk;
	}
	hdr[0] = gsm->GN & 0x03;
	hdr[1] = 0;
	tmp = wpabuf_put(plain, 0);
	tmp2 = wpa_add_kde(tmp, RSN_KEY_DATA_GROUPKEY, hdr, 2,
			   gtk, gtk_len);
	wpabuf_put(plain, tmp2 - tmp);

	/* IGTK KDE and BIGTK KDE */
	tmp = wpabuf_put(plain, 0);
	tmp2 = ieee80211w_kde_add(sm, tmp);
	wpabuf_put(plain, tmp2 - tmp);

	if (conf->transition_disable) {
		tmp = wpabuf_put(plain, 0);
		tmp2 = wpa_add_kde(tmp, WFA_KEY_DATA_TRANSITION_DISABLE,
				   &conf->transition_disable, 1, NULL, 0);
		wpabuf_put(plain, tmp2 - tmp);
	}

	*len = (u8 *) wpabuf_put(plain, 0) - len - 1;

#ifdef CONFIG_OCV
	if (wpa_auth_uses_ocv(sm)) {
		struct wpa_channel_info ci;
		u8 *pos;

		if (wpa_channel_info(sm->wpa_auth, &ci) != 0) {
			wpa_printf(MSG_WARNING,
				   "FILS: Failed to get channel info for OCI element");
			wpabuf_clear_free(plain);
			return NULL;
		}
#ifdef CONFIG_TESTING_OPTIONS
		if (conf->oci_freq_override_fils_assoc) {
			wpa_printf(MSG_INFO,
				   "TEST: Override OCI frequency %d -> %u MHz",
				   ci.frequency,
				   conf->oci_freq_override_fils_assoc);
			ci.frequency = conf->oci_freq_override_fils_assoc;
		}
#endif /* CONFIG_TESTING_OPTIONS */

		pos = wpabuf_put(plain, OCV_OCI_EXTENDED_LEN);
		if (ocv_insert_extended_oci(&ci, pos) < 0) {
			wpabuf_clear_free(plain);
			return NULL;
		}
	}
#endif /* CONFIG_OCV */

	return plain;
}

int fils_set_tk(struct wpa_state_machine *sm)
{
	enum wpa_alg alg;
	int klen;

	if (!sm || !sm->PTK_valid) {
		wpa_printf(MSG_DEBUG, "FILS: No valid PTK available to set TK");
		return -1;
	}
	if (sm->tk_already_set) {
		wpa_printf(MSG_DEBUG, "FILS: TK already set to the driver");
		return -1;
	}

	alg = wpa_cipher_to_alg(sm->pairwise);
	klen = wpa_cipher_key_len(sm->pairwise);

	wpa_printf(MSG_DEBUG, "FILS: Configure TK to the driver");
	if (wpa_auth_set_key(sm->wpa_auth, 0, alg, sm->addr, 0,
			     sm->PTK.tk, klen, KEY_FLAG_PAIRWISE_RX_TX)) {
		wpa_printf(MSG_DEBUG, "FILS: Failed to set TK to the driver");
		return -1;
	}

#ifdef CONFIG_PASN
	if (sm->wpa_auth->conf.secure_ltf &&
	    ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF) &&
	    wpa_auth_set_ltf_keyseed(sm->wpa_auth, sm->addr,
				     sm->PTK.ltf_keyseed,
				     sm->PTK.ltf_keyseed_len)) {
		wpa_printf(MSG_ERROR,
			   "FILS: Failed to set LTF keyseed to driver");
		return -1;
	}
#ifdef CONFIG_DRIVER_BRCM
	if (sm->wpa_auth->conf.secure_ltf &&
	    ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF) &&
	    wpa_auth_set_kdk(sm->wpa_auth, sm->addr, sm->pairwise,
			     sm->PTK.kdk,
			     sm->PTK.kdk_len)) {
		wpa_printf(MSG_ERROR,
			   "FILS: Failed to set KDK to driver");
		return -1;
	}
#endif /* CONFIG_DRIVER_BRCM */
#endif /* CONFIG_PASN */

	sm->pairwise_set = true;
	sm->tk_already_set = true;

	wpa_auth_store_ptksa(sm->wpa_auth, sm->addr, sm->pairwise,
			     dot11RSNAConfigPMKLifetime, &sm->PTK);

	return 0;
}

u8 * hostapd_eid_assoc_fils_session(struct wpa_state_machine *sm, u8 *buf,
				    const u8 *fils_session, struct wpabuf *hlp)
{
	struct wpabuf *plain;
	u8 *pos = buf;

	/* FILS Session */
	*pos++ = WLAN_EID_EXTENSION; /* Element ID */
	*pos++ = 1 + FILS_SESSION_LEN; /* Length */
	*pos++ = WLAN_EID_EXT_FILS_SESSION; /* Element ID Extension */
	os_memcpy(pos, fils_session, FILS_SESSION_LEN);
	pos += FILS_SESSION_LEN;

	plain = fils_prepare_plainbuf(sm, hlp);
	if (!plain) {
		wpa_printf(MSG_DEBUG, "FILS: Plain buffer prep failed");
		return NULL;
	}

	os_memcpy(pos, wpabuf_head(plain), wpabuf_len(plain));
	pos += wpabuf_len(plain);

	wpa_printf(MSG_DEBUG, "%s: plain buf_len: %zu", __func__,
		   wpabuf_len(plain));
	wpabuf_clear_free(plain);
	sm->fils_completed = 1;
	return pos;
}

#endif /* CONFIG_FILS */

#ifdef CONFIG_OCV
int get_sta_tx_parameters(struct wpa_state_machine *sm, int ap_max_chanwidth,
			  int ap_seg1_idx, int *bandwidth, int *seg1_idx)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;

	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return -1;
	if (!wpa_auth->cb->get_sta_tx_params)
		return -1;
	return wpa_auth->cb->get_sta_tx_params(wpa_auth->cb_ctx, sm->addr,
					       ap_max_chanwidth, ap_seg1_idx,
					       bandwidth, seg1_idx);
}
#endif /* CONFIG_OCV */

static int wpa_auth_validate_ml_kdes_m2(struct wpa_state_machine *sm,
					struct wpa_eapol_ie_parse *kde)
{
#ifdef CONFIG_IEEE80211BE
	int i;
	unsigned int n_links = 0;

	if (sm->mld_assoc_link_id < 0)
		return 0;

	/* MLD MAC address must be the same */
	if (!kde->mac_addr ||
	    !ether_addr_equal(kde->mac_addr, sm->peer_mld_addr)) {
		wpa_printf(MSG_DEBUG, "RSN: MLD: Invalid MLD address");
		return -1;
	}

	/* Find matching link ID and the MAC address for each link */
	for_each_link(kde->valid_mlo_links, i) {
		/*
		 * Each entry should contain the link information and the MAC
		 * address.
		 */
		if (kde->mlo_link_len[i] != 1 + ETH_ALEN) {
			wpa_printf(MSG_DEBUG,
				   "RSN: MLD: Invalid MLO Link (ID %u) KDE len=%zu",
				   i, kde->mlo_link_len[i]);
			return -1;
		}

		/* Skip rejected links although the non-AP MLD will send them in
		 * M2 of the initial 4-way handshake. */
		if (sm->mld_links[i].rejected) {
			n_links++;
			continue;
		}
#ifdef CONFIG_DRIVER_BRCM_MLO
		/* In BRCM mlo implementaion,always mld_assoc_link_id will be main's linkid,
		 * even if the active linkid is aux.
		 */
		if (!sm->mld_links[i].valid) {
			wpa_printf(MSG_DEBUG,
				   "RSN: MLD: Invalid link ID=%u", i);
			return -1;
		}
#else
		if (!sm->mld_links[i].valid || i == sm->mld_assoc_link_id) {
			wpa_printf(MSG_DEBUG,
				   "RSN: MLD: Invalid link ID=%u", i);
			return -1;
		}
#endif /* CONFIG_DRIVER_BRCM_MLO */
		if (!ether_addr_equal(sm->mld_links[i].peer_addr,
				      kde->mlo_link[i] + 1)) {
			wpa_printf(MSG_DEBUG,
				   "RSN: MLD: invalid MAC address=" MACSTR
				   " expected " MACSTR " (link ID %u)",
				   MAC2STR(kde->mlo_link[i] + 1),
				   MAC2STR(sm->mld_links[i].peer_addr), i);
			return -1;
		}

		n_links++;
	}

	/* Must have the same number of MLO links (excluding the local one) */
	if (n_links != sm->n_mld_affiliated_links) {
		wpa_printf(MSG_DEBUG,
			   "RSN: MLD: Expecting %u MLD links in msg 2, but got %u",
			   sm->n_mld_affiliated_links, n_links);
		return -1;
	}
#endif /* CONFIG_IEEE80211BE */

	return 0;
}

SM_STATE(WPA_PTK, PTKCALCNEGOTIATING)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
	struct wpa_ptk PTK;
	int ok = 0, psk_found = 0;
	const u8 *pmk = NULL;
	size_t pmk_len;
	int ft;
	const u8 *eapol_key_ie, *key_data, *mic;
	u16 key_info, ver, key_data_length;
	size_t mic_len, eapol_key_ie_len;
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	struct wpa_eapol_ie_parse kde;
	int vlan_id = 0;
	int owe_ptk_workaround = !!wpa_auth->conf.owe_ptk_workaround;
	u8 pmk_r0[PMK_LEN_MAX], pmk_r0_name[WPA_PMK_NAME_LEN];
	u8 pmk_r1[PMK_LEN_MAX];
	size_t key_len;
	u8 *key_data_buf = NULL;
	size_t key_data_buf_len = 0;
	bool derive_kdk, no_kdk = false;

	SM_ENTRY_MA(WPA_PTK, PTKCALCNEGOTIATING, wpa_ptk);
	sm->EAPOLKeyReceived = false;
	sm->update_snonce = false;
	os_memset(&PTK, 0, sizeof(PTK));

	mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);

	derive_kdk = sm->wpa_auth->conf.secure_ltf &&
		ieee802_11_rsnx_capab(sm->rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF);

	/* WPA with IEEE 802.1X: use the derived PMK from EAP
	 * WPA-PSK: iterate through possible PSKs and select the one matching
	 * the packet */
	for (;;) {
		if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) &&
		    !wpa_key_mgmt_sae(sm->wpa_key_mgmt)) {
			pmk = wpa_auth_get_psk(sm->wpa_auth, sm->addr,
					       sm->p2p_dev_addr, pmk, &pmk_len,
					       &vlan_id);
			if (!pmk)
				break;
			psk_found = 1;
#ifdef CONFIG_IEEE80211R_AP
			if (wpa_key_mgmt_ft_psk(sm->wpa_key_mgmt)) {
				os_memcpy(sm->xxkey, pmk, pmk_len);
				sm->xxkey_len = pmk_len;
			}
#endif /* CONFIG_IEEE80211R_AP */
		} else {
			pmk = sm->PMK;
			pmk_len = sm->pmk_len;
		}

		if ((!pmk || !pmk_len) && sm->pmksa) {
			wpa_printf(MSG_DEBUG, "WPA: Use PMK from PMKSA cache");
			pmk = sm->pmksa->pmk;
			pmk_len = sm->pmksa->pmk_len;
		}

		no_kdk = false;
	try_without_kdk:
		if (wpa_derive_ptk(sm, sm->SNonce, pmk, pmk_len, &PTK,
				   owe_ptk_workaround == 2, pmk_r0, pmk_r1,
				   pmk_r0_name, &key_len, no_kdk) < 0)
			break;

		if (mic_len &&
		    wpa_verify_key_mic(sm->wpa_key_mgmt, pmk_len, &PTK,
				       sm->last_rx_eapol_key,
				       sm->last_rx_eapol_key_len) == 0) {
			if (sm->PMK != pmk) {
				os_memcpy(sm->PMK, pmk, pmk_len);
				sm->pmk_len = pmk_len;
			}
			ok = 1;
			break;
		}

#ifdef CONFIG_FILS
		if (!mic_len &&
		    wpa_aead_decrypt(sm, &PTK, sm->last_rx_eapol_key,
				     sm->last_rx_eapol_key_len, NULL) == 0) {
			ok = 1;
			break;
		}
#endif /* CONFIG_FILS */

#ifdef CONFIG_OWE
		if (sm->wpa_key_mgmt == WPA_KEY_MGMT_OWE && pmk_len > 32 &&
		    owe_ptk_workaround == 1) {
			wpa_printf(MSG_DEBUG,
				   "OWE: Try PTK derivation workaround with SHA256");
			owe_ptk_workaround = 2;
			continue;
		}
#endif /* CONFIG_OWE */

		if (!sm->wpa_auth->conf.force_kdk_derivation &&
		    derive_kdk && !no_kdk) {
			wpa_printf(MSG_DEBUG,
				   "Try new PTK derivation without KDK as a workaround");
			no_kdk = true;
			goto try_without_kdk;
		}

		if (!wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) ||
		    wpa_key_mgmt_sae(sm->wpa_key_mgmt))
			break;
	}

	if (no_kdk && ok) {
		wpa_printf(MSG_DEBUG,
			   "PTK without KDK worked - misbehaving STA "
			   MACSTR, MAC2STR(sm->addr));
	}

	if (!ok && wpa_key_mgmt_wpa_psk_no_sae(sm->wpa_key_mgmt) &&
	    wpa_auth->conf.radius_psk && WPA_AUTH_CB_CHECK(wpa_auth) &&
	    wpa_auth->cb->request_radius_psk && !sm->waiting_radius_psk) {
		wpa_printf(MSG_DEBUG, "No PSK available - ask RADIUS server");
		wpa_auth->cb->request_radius_psk(wpa_auth->cb_ctx, sm->addr,
						 sm->wpa_key_mgmt,
						 sm->ANonce,
						 sm->last_rx_eapol_key,
						 sm->last_rx_eapol_key_len);
		sm->waiting_radius_psk = 1;
		goto out;
	}

	if (!ok) {
		wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_DEBUG,
				"invalid MIC in msg 2/4 of 4-Way Handshake");
		if (psk_found)
			wpa_auth_psk_failure_report(sm->wpa_auth, sm->addr);
		goto out;
	}

	/*
	 * Note: last_rx_eapol_key length fields have already been validated in
	 * wpa_receive().
	 */
	hdr = (struct ieee802_1x_hdr *) sm->last_rx_eapol_key;
	key = (struct wpa_eapol_key *) (hdr + 1);
	mic = (u8 *) (key + 1);
	key_info = WPA_GET_BE16(key->key_info);
	key_data = mic + mic_len + 2;
	key_data_length = WPA_GET_BE16(mic + mic_len);
	if (key_data_length > sm->last_rx_eapol_key_len - sizeof(*hdr) -
	    sizeof(*key) - mic_len - 2)
		goto out;

	ver = key_info & WPA_KEY_INFO_TYPE_MASK;
	if (mic_len && (key_info & WPA_KEY_INFO_ENCR_KEY_DATA)) {
		if (ver != WPA_KEY_INFO_TYPE_HMAC_SHA1_AES &&
		    ver != WPA_KEY_INFO_TYPE_AES_128_CMAC &&
		    !wpa_use_aes_key_wrap(sm->wpa_key_mgmt)) {
			wpa_printf(MSG_INFO,
				   "Unsupported EAPOL-Key Key Data field encryption");
			goto out;
		}

		if (key_data_length < 8 || key_data_length % 8) {
			wpa_printf(MSG_INFO,
				   "RSN: Unsupported AES-WRAP len %u",
				   key_data_length);
			goto out;
		}
		key_data_length -= 8; /* AES-WRAP adds 8 bytes */
		key_data_buf = os_malloc(key_data_length);
		if (!key_data_buf)
			goto out;
		key_data_buf_len = key_data_length;
		if (aes_unwrap(PTK.kek, PTK.kek_len, key_data_length / 8,
			       key_data, key_data_buf)) {
			wpa_printf(MSG_INFO,
				   "RSN: AES unwrap failed - could not decrypt EAPOL-Key key data");
			goto out;
		}
		key_data = key_data_buf;
		wpa_hexdump_key(MSG_DEBUG, "RSN: Decrypted EAPOL-Key Key Data",
				key_data, key_data_length);
	}

	if (wpa_parse_kde_ies(key_data, key_data_length, &kde) < 0) {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				 "received EAPOL-Key msg 2/4 with invalid Key Data contents");
		goto out;
	}
	if (kde.rsn_ie) {
		eapol_key_ie = kde.rsn_ie;
		eapol_key_ie_len = kde.rsn_ie_len;
	} else {
		eapol_key_ie = kde.wpa_ie;
		eapol_key_ie_len = kde.wpa_ie_len;
	}
	ft = sm->wpa == WPA_VERSION_WPA2 && wpa_key_mgmt_ft(sm->wpa_key_mgmt);

#ifdef CONFIG_DRIVER_BRCM_MAP
	/* Do not compare RSNIE while doing 4-way handshake for MAP security */
	if (!wpa_auth->conf.map_4_way_handshake)
#endif	/* CONFIG_DRIVER_BRCM_MAP */
	if (!sm->wpa_ie ||
	    wpa_compare_rsn_ie(ft, sm->wpa_ie, sm->wpa_ie_len,
			       eapol_key_ie, eapol_key_ie_len)) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"WPA IE from (Re)AssocReq did not match with msg 2/4");
		if (sm->wpa_ie) {
			wpa_hexdump(MSG_DEBUG, "WPA IE in AssocReq",
				    sm->wpa_ie, sm->wpa_ie_len);
		}
		wpa_hexdump(MSG_DEBUG, "WPA IE in msg 2/4",
			    eapol_key_ie, eapol_key_ie_len);
		/* MLME-DEAUTHENTICATE.request */
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;
	}

#ifdef CONFIG_DRIVER_BRCM_MAP
	/* Do not check for RSNE while doing 4-way handshake for MAP security */
	if (!wpa_auth->conf.map_4_way_handshake)
#endif	/* CONFIG_DRIVER_BRCM_MAP */
	if ((!sm->rsnxe && kde.rsnxe) ||
	    (sm->rsnxe && !kde.rsnxe) ||
	    (sm->rsnxe && kde.rsnxe &&
	     (sm->rsnxe_len != kde.rsnxe_len ||
	      os_memcmp(sm->rsnxe, kde.rsnxe, sm->rsnxe_len) != 0))) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			"RSNXE from (Re)AssocReq did not match the one in EAPOL-Key msg 2/4");
		wpa_hexdump(MSG_DEBUG, "RSNXE in AssocReq",
			    sm->rsnxe, sm->rsnxe_len);
		wpa_hexdump(MSG_DEBUG, "RSNXE in EAPOL-Key msg 2/4",
			    kde.rsnxe, kde.rsnxe_len);
		/* MLME-DEAUTHENTICATE.request */
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;
	}
#ifdef CONFIG_DRIVER_BRCM_UHR
	/* Per IEEE 802.11bn D2.0 12.7.6.1/12.7.6.4, EAPOL-Key msg 2/4 never
	 * carries the SMD Information element - it is sent by the Authenticator
	 * only, in msg 3/4. Non-AP MLD STAs advertise SMD capabilities using
	 * the SMD bit in the Extended RSN Capabilities element (RSNXE).
	 * Verify that RSNXE in M2 confirms SMD capability if SMD was negotiated. */
	if (sm->smd_id_set &&
	    !ieee802_11_rsnx_capab(kde.rsnxe, WLAN_RSNX_CAPAB_SMD)) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			"SMD: STA negotiated SMD in (Re)AssocReq but missing SMD bit in M2 RSNXE");
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
#ifdef CONFIG_OCV
	if (wpa_auth_uses_ocv(sm)) {
		struct wpa_channel_info ci;
		int tx_chanwidth;
		int tx_seg1_idx;
		enum oci_verify_result res;

		if (wpa_channel_info(wpa_auth, &ci) != 0) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"Failed to get channel info to validate received OCI in EAPOL-Key 2/4");
			goto out;
		}

		if (get_sta_tx_parameters(sm,
					  channel_width_to_int(ci.chanwidth),
					  ci.seg1_idx, &tx_chanwidth,
					  &tx_seg1_idx) < 0)
			goto out;

		res = ocv_verify_tx_params(kde.oci, kde.oci_len, &ci,
					   tx_chanwidth, tx_seg1_idx);
		if (wpa_auth_uses_ocv(sm) == 2 && res == OCI_NOT_FOUND) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "Disable OCV with a STA that does not send OCI");
			wpa_auth_set_ocv(sm, 0);
		} else if (res != OCI_SUCCESS) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "OCV failed: %s", ocv_errorstr);
			if (wpa_auth->conf.msg_ctx)
				wpa_msg(wpa_auth->conf.msg_ctx, MSG_INFO,
					OCV_FAILURE "addr=" MACSTR
					" frame=eapol-key-m2 error=%s",
					MAC2STR(wpa_auth_get_spa(sm)),
					ocv_errorstr);
			goto out;
		}
	}
#endif /* CONFIG_OCV */
#ifdef CONFIG_IEEE80211R_AP
	if (ft && ft_check_msg_2_of_4(wpa_auth, sm, &kde) < 0) {
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;
	}
#endif /* CONFIG_IEEE80211R_AP */

	/* Verify RSN Selection element for RSN overriding */
	if ((wpa_auth->conf.rsn_override_key_mgmt ||
	     wpa_auth->conf.rsn_override_key_mgmt_2) &&
	    ((rsn_is_snonce_cookie(sm->SNonce) && !kde.rsn_selection) ||
	     (!rsn_is_snonce_cookie(sm->SNonce) && kde.rsn_selection) ||
	     (sm->rsn_selection && !kde.rsn_selection) ||
	     (!sm->rsn_selection && kde.rsn_selection) ||
	     (sm->rsn_selection && kde.rsn_selection &&
	      (sm->rsn_selection_len != kde.rsn_selection_len ||
	       os_memcmp(sm->rsn_selection, kde.rsn_selection,
			 sm->rsn_selection_len) != 0)))) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				"RSN Selection element from (Re)AssocReq did not match the one in EAPOL-Key msg 2/4");
		wpa_printf(MSG_DEBUG,
			   "SNonce cookie for RSN overriding %sused",
			   rsn_is_snonce_cookie(sm->SNonce) ? "" : "not ");
		wpa_hexdump(MSG_DEBUG, "RSN Selection in AssocReq",
			    sm->rsn_selection, sm->rsn_selection_len);
		wpa_hexdump(MSG_DEBUG, "RSN Selection in EAPOL-Key msg 2/4",
			    kde.rsn_selection, kde.rsn_selection_len);
		/* MLME-DEAUTHENTICATE.request */
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;

	}

#ifdef CONFIG_P2P
	if (kde.ip_addr_req && kde.ip_addr_req[0] &&
	    wpa_auth->ip_pool && WPA_GET_BE32(sm->ip_addr) == 0) {
		int idx;
		wpa_printf(MSG_DEBUG,
			   "P2P: IP address requested in EAPOL-Key exchange");
		idx = bitfield_get_first_zero(wpa_auth->ip_pool);
		if (idx >= 0) {
			u32 start = WPA_GET_BE32(wpa_auth->conf.ip_addr_start);
			bitfield_set(wpa_auth->ip_pool, idx);
			sm->ip_addr_bit = idx;
			WPA_PUT_BE32(sm->ip_addr, start + idx);
			wpa_printf(MSG_DEBUG,
				   "P2P: Assigned IP address %u.%u.%u.%u to "
				   MACSTR " (bit %u)",
				   sm->ip_addr[0], sm->ip_addr[1],
				   sm->ip_addr[2], sm->ip_addr[3],
				   MAC2STR(wpa_auth_get_spa(sm)),
				   sm->ip_addr_bit);
		}
	}
#endif /* CONFIG_P2P */

#ifdef CONFIG_DPP2
	if (DPP_VERSION > 1 && kde.dpp_kde) {
		wpa_printf(MSG_DEBUG,
			   "DPP: peer Protocol Version %u Flags 0x%x",
			   kde.dpp_kde[0], kde.dpp_kde[1]);
		if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP &&
		    wpa_auth->conf.dpp_pfs != 2 &&
		    (kde.dpp_kde[1] & DPP_KDE_PFS_ALLOWED) &&
		    !sm->dpp_z) {
			wpa_printf(MSG_INFO,
				   "DPP: Peer indicated it supports PFS and local configuration allows this, but PFS was not negotiated for the association");
			wpa_sta_disconnect(wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			goto out;
		}
	}
#endif /* CONFIG_DPP2 */

	if (wpa_auth_validate_ml_kdes_m2(sm, &kde) < 0) {
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		return;
	}

	if (vlan_id && wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) &&
	    wpa_auth_update_vlan(wpa_auth, sm->addr, vlan_id) < 0) {
		wpa_sta_disconnect(wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		goto out;
	}

	sm->pending_1_of_4_timeout = 0;
	eloop_cancel_timeout(wpa_send_eapol_timeout, ELOOP_ALL_CTX, sm);

	if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) && sm->PMK != pmk) {
		/* PSK may have changed from the previous choice, so update
		 * state machine data based on whatever PSK was selected here.
		 */
		os_memcpy(sm->PMK, pmk, PMK_LEN);
		sm->pmk_len = PMK_LEN;
	}

	sm->MICVerified = true;

#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt) && !sm->ft_completed) {
		wpa_printf(MSG_DEBUG, "FT: Store PMK-R0/PMK-R1");
		wpa_auth_ft_store_keys(sm, pmk_r0, pmk_r1, pmk_r0_name,
				       key_len);
	}
#endif /* CONFIG_IEEE80211R_AP */

	os_memcpy(&sm->PTK, &PTK, sizeof(PTK));
	forced_memzero(&PTK, sizeof(PTK));
	sm->PTK_valid = true;

#ifdef CONFIG_DRIVER_BRCM_UHR
	/* Per-AP MLD PTK mode: extract SMD_KDK from the PTK derivation output
	 * and store it in the state machine. The SMD_KDK will be appended to
	 * the RRB prep request sent to the target AP so that the target AP
	 * can use it as XXKey for its own per-AP MLD PTK derivation. */
	if (sm->PTK.smd_kdk_len > 0) {
		os_memcpy(sm->smd_kdk, sm->PTK.smd_kdk, sm->PTK.smd_kdk_len);
		sm->smd_kdk_len = sm->PTK.smd_kdk_len;
		sm->PTK.ptk_len -= sm->PTK.smd_kdk_len;
		forced_memzero(sm->PTK.smd_kdk, sm->PTK.smd_kdk_len);
		sm->PTK.smd_kdk_len = 0;
		wpa_printf(MSG_DEBUG,
			   "WPA: Per-AP MLD PTK: SMD_KDK (%zu bytes) derived "
			   "and stored for STA " MACSTR
			   " - will be forwarded in ST prep request to target AP",
			   sm->smd_kdk_len, MAC2STR(sm->addr));
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
	sm->hash_alg = sm->PTK.hash_alg;
out:
	forced_memzero(pmk_r0, sizeof(pmk_r0));
	forced_memzero(pmk_r1, sizeof(pmk_r1));
	bin_clear_free(key_data_buf, key_data_buf_len);
}

SM_STATE(WPA_PTK, PTKCALCNEGOTIATING2)
{
	SM_ENTRY_MA(WPA_PTK, PTKCALCNEGOTIATING2, wpa_ptk);
	sm->TimeoutCtr = 0;
}

static int ieee80211w_kde_len(struct wpa_state_machine *sm)
{
	size_t len = 0;
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;

	if (sm->mgmt_frame_prot) {
		len += 2 + RSN_SELECTOR_LEN + WPA_IGTK_KDE_PREFIX_LEN;
		len += wpa_cipher_key_len(wpa_auth->conf.group_mgmt_cipher);
	}

	if (wpa_auth->conf.tx_bss_auth)
		wpa_auth = wpa_auth->conf.tx_bss_auth;
	if (sm->mgmt_frame_prot && sm->wpa_auth->conf.beacon_prot) {
		len += 2 + RSN_SELECTOR_LEN + WPA_BIGTK_KDE_PREFIX_LEN;
		len += wpa_cipher_key_len(wpa_auth->conf.group_mgmt_cipher);
	}

#ifdef CONFIG_DRIVER_BRCM
	/* CIGTK KDE (selector 24): Element header (2) + RSN OUI/type (4) +
	 * Key Info (1) + CIPN (6) + CIGTK (32). The CIGTK cipher is fixed to
	 * GMAC-256 by the spec, so the contribution is constant.
	 */
	if (sm->wpa_auth->conf.scf && sm->sta_cip_capable) {
		len += 2 + RSN_SELECTOR_LEN + WPA_CIGTK_KDE_PREFIX_LEN;
		len += WPA_CIGTK_LEN;
	}
#endif /* CONFIG_DRIVER_BRCM */

	return len;
}

static u8 * ieee80211w_kde_add(struct wpa_state_machine *sm, u8 *pos)
{
	struct wpa_igtk_kde igtk;
	struct wpa_bigtk_kde bigtk;
#ifdef CONFIG_DRIVER_BRCM
	struct wpa_cigtk_kde cigtk;
#endif /* CONFIG_DRIVER_BRCM */
	struct wpa_group *gsm = sm->group;
	u8 rsc[WPA_KEY_RSC_LEN];
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
	struct wpa_auth_config *conf = &wpa_auth->conf;
	size_t len = wpa_cipher_key_len(conf->group_mgmt_cipher);

	if (!sm->mgmt_frame_prot)
		return pos;

#ifdef CONFIG_IEEE80211BE
	if (sm->mld_assoc_link_id >= 0)
		return pos; /* Use per-link MLO KDEs instead */
#endif /* CONFIG_IEEE80211BE */

	igtk.keyid[0] = gsm->GN_igtk;
	igtk.keyid[1] = 0;
	if (gsm->wpa_group_state != WPA_GROUP_SETKEYSDONE ||
	    wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN_igtk, rsc) < 0)
		os_memset(igtk.pn, 0, sizeof(igtk.pn));
	else
		os_memcpy(igtk.pn, rsc, sizeof(igtk.pn));
	os_memcpy(igtk.igtk, gsm->IGTK[gsm->GN_igtk - 4], len);
	if (conf->disable_gtk) {
		/*
		 * Provide unique random IGTK to each STA to prevent use of
		 * IGTK in the BSS.
		 */
		if (random_get_bytes(igtk.igtk, len) < 0)
			return pos;
	}
	pos = wpa_add_kde(pos, RSN_KEY_DATA_IGTK,
			  (const u8 *) &igtk, WPA_IGTK_KDE_PREFIX_LEN + len,
			  NULL, 0);
	forced_memzero(&igtk, sizeof(igtk));

	if (wpa_auth->conf.tx_bss_auth) {
		wpa_auth = wpa_auth->conf.tx_bss_auth;
		conf = &wpa_auth->conf;
		len = wpa_cipher_key_len(conf->group_mgmt_cipher);
		gsm = wpa_auth->group;
	}

	if (!sm->wpa_auth->conf.beacon_prot)
#ifdef CONFIG_DRIVER_BRCM
		goto cigtk;
#else
		return pos;
#endif /* CONFIG_DRIVER_BRCM */

	bigtk.keyid[0] = gsm->GN_bigtk;
	bigtk.keyid[1] = 0;
	if (gsm->wpa_group_state != WPA_GROUP_SETKEYSDONE ||
	    wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN_bigtk, rsc) < 0)
		os_memset(bigtk.pn, 0, sizeof(bigtk.pn));
	else
		os_memcpy(bigtk.pn, rsc, sizeof(bigtk.pn));
	os_memcpy(bigtk.bigtk, gsm->BIGTK[gsm->GN_bigtk - 6], len);
	pos = wpa_add_kde(pos, RSN_KEY_DATA_BIGTK,
			  (const u8 *) &bigtk, WPA_BIGTK_KDE_PREFIX_LEN + len,
			  NULL, 0);
	forced_memzero(&bigtk, sizeof(bigtk));

#ifdef CONFIG_DRIVER_BRCM
cigtk:
	/* Add the CIGTK KDE (selector 24) when control frame protection is
	 * negotiated. The KDE format (Figure 12-55) is:
	 *   Key Info (1 octet) | CIPN (6 octets) | CIGTK (32 octets)
	 * The Key Info field is a single octet whose B0 carries the 1-bit
	 * Key ID; over-the-air the value is GN_cigtk - 8 (0 or 1).
	 */
	if (!sm->wpa_auth->conf.scf || !sm->sta_cip_capable)
		return pos;

	/* Convert internal CIGTK slot index (8/9) to over-the-air Key ID (0/1).
	 * The spec requires Key ID to be 0 or 1 (1-bit field in Figure 12-56),
	 * but hostapd uses internal slots 8/9 to follow the IGTK(4/5)/BIGTK(6/7)
	 * pattern. This matches the MLO CIGTK KDE conversion below.
	 */
	cigtk.keyid = gsm->GN_cigtk - 8;
	if (gsm->wpa_group_state != WPA_GROUP_SETKEYSDONE ||
	    wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN_cigtk, rsc) < 0)
		os_memset(cigtk.pn, 0, sizeof(cigtk.pn));
	else
		os_memcpy(cigtk.pn, rsc, sizeof(cigtk.pn));
	os_memcpy(cigtk.cigtk, gsm->CIGTK[gsm->GN_cigtk - 8], WPA_CIGTK_LEN);
	pos = wpa_add_kde(pos, RSN_KEY_DATA_CIGTK,
			  (const u8 *) &cigtk,
			  WPA_CIGTK_KDE_PREFIX_LEN + WPA_CIGTK_LEN,
			  NULL, 0);
	forced_memzero(&cigtk, sizeof(cigtk));
#endif /* CONFIG_DRIVER_BRCM */

	return pos;
}

static int ocv_oci_len(struct wpa_state_machine *sm)
{
#ifdef CONFIG_OCV
	if (wpa_auth_uses_ocv(sm))
		return OCV_OCI_KDE_LEN;
#endif /* CONFIG_OCV */
	return 0;
}

static int ocv_oci_add(struct wpa_state_machine *sm, u8 **argpos,
		       unsigned int freq)
{
#ifdef CONFIG_OCV
	struct wpa_channel_info ci;

	if (!wpa_auth_uses_ocv(sm))
		return 0;

	if (wpa_channel_info(sm->wpa_auth, &ci) != 0) {
		wpa_printf(MSG_WARNING,
			   "Failed to get channel info for OCI element");
		return -1;
	}
#ifdef CONFIG_TESTING_OPTIONS
	if (freq) {
		wpa_printf(MSG_INFO,
			   "TEST: Override OCI KDE frequency %d -> %u MHz",
			   ci.frequency, freq);
		ci.frequency = freq;
	}
#endif /* CONFIG_TESTING_OPTIONS */

	return ocv_insert_oci_kde(&ci, argpos);
#else /* CONFIG_OCV */
	return 0;
#endif /* CONFIG_OCV */
}

#ifdef CONFIG_TESTING_OPTIONS
static u8 * replace_ie(const char *name, const u8 *old_buf, size_t *len, u8 eid,
		       const u8 *ie, size_t ie_len)
{
	const u8 *elem;
	u8 *buf;

	wpa_printf(MSG_DEBUG, "TESTING: %s EAPOL override", name);
	wpa_hexdump(MSG_DEBUG, "TESTING: wpa_ie before override",
		    old_buf, *len);
	buf = os_malloc(*len + ie_len);
	if (!buf)
		return NULL;
	os_memcpy(buf, old_buf, *len);
	elem = get_ie(buf, *len, eid);
	if (elem) {
		u8 elem_len = 2 + elem[1];

		os_memmove((void *) elem, elem + elem_len,
			   *len - (elem - buf) - elem_len);
		*len -= elem_len;
	}
	os_memcpy(buf + *len, ie, ie_len);
	*len += ie_len;
	wpa_hexdump(MSG_DEBUG, "TESTING: wpa_ie after EAPOL override",
		    buf, *len);

	return buf;
}
#endif /* CONFIG_TESTING_OPTIONS */

#ifdef CONFIG_IEEE80211BE

void wpa_auth_ml_get_key_info(struct wpa_authenticator *a,
			      struct wpa_auth_ml_link_key_info *info,
			      bool mgmt_frame_prot, bool beacon_prot,
			      bool rekey, int vlan_id)
{
	struct wpa_group *gsm = a->group;
#ifdef CONFIG_DRIVER_BRCM
	/* Keep the original link auth/group around so the CIGTK block below
	 * can source per-link CIP state even when the BIGTK block above swaps
	 * `a`/`gsm` over to `tx_bss_auth` (BIGTK can be shared across BSSes,
	 * but CIGTK is strictly per-link in MLO per Draft P802.11REVmf D1.2
	 * clause 12.5.5).
	 */
	struct wpa_authenticator *link_a = a;
	struct wpa_group *link_gsm = a->group;
#endif /* CONFIG_DRIVER_BRCM */
	u8 rsc[WPA_KEY_RSC_LEN];

	wpa_printf(MSG_DEBUG,
		   "MLD: Get group key info: link_id=%u, IGTK=%u, BIGTK=%u",
		   info->link_id, mgmt_frame_prot, beacon_prot);

	if (vlan_id)
		gsm = wpa_select_vlan_wpa_group(gsm, vlan_id);

	info->gtkidx = gsm->GN & 0x03;
	info->gtk = gsm->GTK[gsm->GN - 1];
	info->gtk_len = gsm->GTK_len;

	if (rekey || wpa_auth_get_seqnum(a, NULL, gsm->GN, rsc) < 0)
		os_memset(info->pn, 0, sizeof(info->pn));
	else
		os_memcpy(info->pn, rsc, sizeof(info->pn));

	if (!mgmt_frame_prot)
		return;

	info->igtkidx = gsm->GN_igtk;
	info->igtk = gsm->IGTK[gsm->GN_igtk - 4];
	info->igtk_len = wpa_cipher_key_len(a->conf.group_mgmt_cipher);

	if (rekey || wpa_auth_get_seqnum(a, NULL, gsm->GN_igtk, rsc) < 0)
		os_memset(info->ipn, 0, sizeof(info->ipn));
	else
		os_memcpy(info->ipn, rsc, sizeof(info->ipn));

	if (!beacon_prot)
#ifdef CONFIG_DRIVER_BRCM
		goto cigtk;
#else
		return;
#endif /* CONFIG_DRIVER_BRCM */

	if (a->conf.tx_bss_auth) {
		a = a->conf.tx_bss_auth;
		gsm = a->group;
	}

	info->bigtkidx = gsm->GN_bigtk;
	info->bigtk = gsm->BIGTK[gsm->GN_bigtk - 6];

	if (rekey || wpa_auth_get_seqnum(a, NULL, gsm->GN_bigtk, rsc) < 0)
		os_memset(info->bipn, 0, sizeof(info->bipn));
	else
		os_memcpy(info->bipn, rsc, sizeof(info->bipn));

#ifdef CONFIG_DRIVER_BRCM
cigtk:
	/* Populate per-link CIGTK info for the MLO CIGTK KDE. CIP state is
	 * per-link in MLO (see Draft P802.11REVmf D1.2 clause 12.5.5 and the
	 * "per-link" guidance in IEEE_802.11_Secure_Control_Frames_CIP_Analysis
	 * section 5). The cipher is fixed to GMAC-256 so we don't carry a
	 * length field; the consumer uses WPA_CIGTK_LEN. Use the original
	 * link-scoped auth/group (link_a / link_gsm), not the post-swap
	 * tx_bss_auth ones used for BIGTK above.
	 */
	if (!link_a->conf.scf || !link_gsm->cigtk_set)
		return;

	info->cigtkidx = link_gsm->GN_cigtk;
	info->cigtk = link_gsm->CIGTK[link_gsm->GN_cigtk - 8];

	if (rekey ||
	    wpa_auth_get_seqnum(link_a, NULL, link_gsm->GN_cigtk, rsc) < 0)
		os_memset(info->cipn, 0, sizeof(info->cipn));
	else
		os_memcpy(info->cipn, rsc, sizeof(info->cipn));
#endif /* CONFIG_DRIVER_BRCM */
}

static void wpa_auth_get_ml_key_info(struct wpa_authenticator *wpa_auth,
				     struct wpa_auth_ml_key_info *info,
				     bool rekey, int vlan_id)
{
	if (!WPA_AUTH_CB_CHECK(wpa_auth))
		return;
	if (!wpa_auth->cb->get_ml_key_info)
		return;

	wpa_auth->cb->get_ml_key_info(wpa_auth->cb_ctx, info, rekey, vlan_id);
}

size_t wpa_auth_ml_group_kdes_len(struct wpa_state_machine *sm, u16 req_links)
{
	struct wpa_authenticator *wpa_auth;
	size_t kde_len = 0;
	int link_id;

	if (sm->mld_assoc_link_id < 0)
		return 0;

	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		if (!sm->mld_links[link_id].valid)
			continue;

		/* Keep in sync with the identical check in
		 * wpa_auth_ml_group_kdes() -- see the comment there. */
		if (sm->mld_links[link_id].rejected)
			continue;

		if (!(req_links & BIT(link_id)))
			continue;

		wpa_auth = sm->mld_links[link_id].wpa_auth;
		if (!wpa_auth || !wpa_auth->group)
			continue;

		/* MLO GTK KDE
		 * Header + Key ID + Tx + LinkID + PN + GTK */
		kde_len += KDE_HDR_LEN + 1 + RSN_PN_LEN;
		kde_len += wpa_auth->group->GTK_len;

		if (!sm->mgmt_frame_prot)
			continue;

		if (wpa_auth->conf.tx_bss_auth)
			wpa_auth = wpa_auth->conf.tx_bss_auth;

		/* MLO IGTK KDE
		 * Header + Key ID + IPN + LinkID + IGTK */
		kde_len += KDE_HDR_LEN + WPA_IGTK_KDE_PREFIX_LEN + 1;
		kde_len += wpa_cipher_key_len(wpa_auth->conf.group_mgmt_cipher);

		if (!wpa_auth->conf.beacon_prot)
#ifdef CONFIG_DRIVER_BRCM
			goto cigtk_len;
#else
			continue;
#endif /* CONFIG_DRIVER_BRCM */

		/* MLO BIGTK KDE
		 * Header + Key ID + BIPN + LinkID + BIGTK */
		kde_len += KDE_HDR_LEN + WPA_BIGTK_KDE_PREFIX_LEN + 1;
		kde_len += wpa_cipher_key_len(wpa_auth->conf.group_mgmt_cipher);

#ifdef CONFIG_DRIVER_BRCM
cigtk_len:
		/* MLO CIGTK KDE per Figure 12-60 of Draft P802.11REVmf D1.2:
		 * KDE header (4) + Key Info (1) + CIPN (6) + LinkID (1) +
		 * CIGTK (32). The cipher is fixed to GMAC-256 by the spec, so
		 * we use the constant WPA_CIGTK_LEN here. Use the link's own
		 * auth (sm->mld_links[link_id].wpa_auth, which is what was
		 * fetched at the top of the loop and may have been swapped to
		 * tx_bss_auth above) - CIGTK is strictly per-link in MLO.
		 */
		if (!sm->mld_links[link_id].wpa_auth ||
		    !sm->mld_links[link_id].wpa_auth->conf.scf ||
		    !sm->sta_cip_capable)
			continue;

		kde_len += KDE_HDR_LEN + WPA_CIGTK_KDE_PREFIX_LEN + 1;
		kde_len += WPA_CIGTK_LEN;
	}
#endif /* CONFIG_DRIVER_BRCM */

	wpa_printf(MSG_DEBUG, "MLO Group KDEs len = %zu", kde_len);

	return kde_len;
}

u8 * wpa_auth_ml_group_kdes(struct wpa_state_machine *sm, u8 *pos,
			    u16 req_links)
{
	struct wpa_auth_ml_key_info ml_key_info;
	unsigned int i, link_id;
	u8 *start = pos;
	bool rekey = sm->wpa_ptk_group_state == WPA_PTK_GROUP_REKEYNEGOTIATING;

	/* First fetch the key information from all the authenticators */
	os_memset(&ml_key_info, 0, sizeof(ml_key_info));

	/*
	 * Assume that management frame protection, beacon protection and
	 * control frame protection are the same on all links (per
	 * Draft P802.11REVmf D1.2 clause 12.5.5: CIP is negotiated on ALL
	 * setup links or NONE).
	 */
	ml_key_info.mgmt_frame_prot = sm->mgmt_frame_prot;
	ml_key_info.beacon_prot = sm->wpa_auth->conf.beacon_prot;
#ifdef CONFIG_DRIVER_BRCM
	ml_key_info.scf = sm->wpa_auth->conf.scf;
#endif /* CONFIG_DRIVER_BRCM */

	for (i = 0, link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		if (!sm->mld_links[link_id].valid)
			continue;

		/*
		 * Excludes the BRCM AP-relay sentinel assoc link (marked
		 * valid=true/rejected=true by wpa_auth_set_ml_info() so other
		 * bookkeeping keeps working) from GTK/IGTK/BIGTK generation --
		 * it's not one of the STA's genuinely negotiated links. This
		 * is a no-op for every other link/AKM, since rejected is only
		 * ever true here in that one sentinel case (every other path
		 * that sets rejected=true also sets valid=false, which the
		 * check above already excludes).
		 */
		if (sm->mld_links[link_id].rejected)
			continue;

		if (!(req_links & BIT(link_id)))
			continue;

		ml_key_info.links[i++].link_id = link_id;
	}
	ml_key_info.n_mld_links = i;

	wpa_auth_get_ml_key_info(sm->wpa_auth, &ml_key_info, rekey,
				 sm->group->vlan_id);

	/* Add MLO GTK KDEs */
	for (i = 0; i < ml_key_info.n_mld_links; i++) {
		link_id = ml_key_info.links[i].link_id;

		if (!sm->mld_links[link_id].valid ||
		    !ml_key_info.links[i].gtk_len)
			continue;

		wpa_printf(MSG_DEBUG, "RSN: MLO GTK: link=%u", link_id);
		wpa_hexdump_key(MSG_DEBUG, "RSN: MLO GTK",
				ml_key_info.links[i].gtk,
				ml_key_info.links[i].gtk_len);

		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		*pos++ = RSN_SELECTOR_LEN + 1 + 6 +
			ml_key_info.links[i].gtk_len;

		RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_MLO_GTK);
		pos += RSN_SELECTOR_LEN;

		*pos++ = (ml_key_info.links[i].gtkidx & 0x3) | (link_id << 4);

		os_memcpy(pos, ml_key_info.links[i].pn, 6);
		pos += 6;

		os_memcpy(pos, ml_key_info.links[i].gtk,
			  ml_key_info.links[i].gtk_len);
		pos += ml_key_info.links[i].gtk_len;
	}

	if (!sm->mgmt_frame_prot) {
		wpa_printf(MSG_DEBUG, "RSN: MLO Group KDE len = %ld",
			   pos - start);
		return pos;
	}

	/* Add MLO IGTK KDEs */
	for (i = 0; i < ml_key_info.n_mld_links; i++) {
		link_id = ml_key_info.links[i].link_id;

		if (!sm->mld_links[link_id].valid ||
		    !ml_key_info.links[i].igtk_len)
			continue;

		wpa_printf(MSG_DEBUG, "RSN: MLO IGTK: link=%u", link_id);
		wpa_hexdump_key(MSG_DEBUG, "RSN: MLO IGTK",
				ml_key_info.links[i].igtk,
				ml_key_info.links[i].igtk_len);

		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		*pos++ = RSN_SELECTOR_LEN + 2 + 1 +
			sizeof(ml_key_info.links[i].ipn) +
			ml_key_info.links[i].igtk_len;

		RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_MLO_IGTK);
		pos += RSN_SELECTOR_LEN;

		/* Add the Key ID */
		*pos++ = ml_key_info.links[i].igtkidx;
		*pos++ = 0;

		/* Add the IPN */
		os_memcpy(pos, ml_key_info.links[i].ipn,
			  sizeof(ml_key_info.links[i].ipn));
		pos += sizeof(ml_key_info.links[i].ipn);

		*pos++ = ml_key_info.links[i].link_id << 4;

		os_memcpy(pos, ml_key_info.links[i].igtk,
			  ml_key_info.links[i].igtk_len);
		pos += ml_key_info.links[i].igtk_len;
	}

	if (!sm->wpa_auth->conf.beacon_prot) {
		wpa_printf(MSG_DEBUG, "RSN: MLO Group KDE len = %ld",
			   pos - start);
#ifdef CONFIG_DRIVER_BRCM
		goto cigtk;
#else
		return pos;
#endif /* CONFIG_DRIVER_BRCM */
	}

	/* Add MLO BIGTK KDEs */
	for (i = 0; i < ml_key_info.n_mld_links; i++) {
		link_id = ml_key_info.links[i].link_id;

		if (!sm->mld_links[link_id].valid ||
		    !ml_key_info.links[i].bigtk ||
		    !ml_key_info.links[i].igtk_len)
			continue;

		wpa_printf(MSG_DEBUG, "RSN: MLO BIGTK: link=%u", link_id);
		wpa_hexdump_key(MSG_DEBUG, "RSN: MLO BIGTK",
				ml_key_info.links[i].bigtk,
				ml_key_info.links[i].igtk_len);

		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		*pos++ = RSN_SELECTOR_LEN + 2 + 1 +
			sizeof(ml_key_info.links[i].bipn) +
			ml_key_info.links[i].igtk_len;

		RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_MLO_BIGTK);
		pos += RSN_SELECTOR_LEN;

		/* Add the Key ID */
		*pos++ = ml_key_info.links[i].bigtkidx;
		*pos++ = 0;

		/* Add the BIPN */
		os_memcpy(pos, ml_key_info.links[i].bipn,
			  sizeof(ml_key_info.links[i].bipn));
		pos += sizeof(ml_key_info.links[i].bipn);

		*pos++ = ml_key_info.links[i].link_id << 4;

		os_memcpy(pos, ml_key_info.links[i].bigtk,
			  ml_key_info.links[i].igtk_len);
		pos += ml_key_info.links[i].igtk_len;
	}

#ifdef CONFIG_DRIVER_BRCM
cigtk:
	/* Add MLO CIGTK KDEs (selector 26). Format from Figure 12-60 in
	 * Draft P802.11REVmf D1.2:
	 *   Element header (2) + RSN OUI/type (4) +
	 *   Key Info (1) | CIPN (6) | Reserved+LinkID (1) | CIGTK (32)
	 */
	if (!sm->wpa_auth->conf.scf || !sm->sta_cip_capable) {
		wpa_printf(MSG_DEBUG, "RSN: MLO Group KDE len = %ld",
			   pos - start);
		return pos;
	}

	for (i = 0; i < ml_key_info.n_mld_links; i++) {
		link_id = ml_key_info.links[i].link_id;

		if (!sm->mld_links[link_id].valid ||
		    !ml_key_info.links[i].cigtk)
			continue;

		wpa_printf(MSG_DEBUG, "RSN: MLO CIGTK: link=%u", link_id);
		wpa_hexdump_key(MSG_DEBUG, "RSN: MLO CIGTK",
				ml_key_info.links[i].cigtk, WPA_CIGTK_LEN);

		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		*pos++ = RSN_SELECTOR_LEN + 1 + 1 +
			sizeof(ml_key_info.links[i].cipn) + WPA_CIGTK_LEN;

		RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_MLO_CIGTK);
		pos += RSN_SELECTOR_LEN;

		/* Key Info: B0 = Key ID (0/1), B1..B7 reserved. The KDE
		 * carries the 1-bit Key ID; we emit GN_cigtk - 8 to match
		 * the over-the-air encoding.
		 */
		*pos++ = (ml_key_info.links[i].cigtkidx - 8) & 0x01;

		/* CIPN (initial replay counter) */
		os_memcpy(pos, ml_key_info.links[i].cipn,
			  sizeof(ml_key_info.links[i].cipn));
		pos += sizeof(ml_key_info.links[i].cipn);

		/* Reserved (B0..B3) | LinkID (B4..B7) */
		*pos++ = (ml_key_info.links[i].link_id <<
			  RSN_MLO_CIGTK_KDE_PREFIX7_LINK_ID_SHIFT) &
			 RSN_MLO_CIGTK_KDE_PREFIX7_LINK_ID_MASK;

		os_memcpy(pos, ml_key_info.links[i].cigtk, WPA_CIGTK_LEN);
		pos += WPA_CIGTK_LEN;
	}
#endif /* CONFIG_DRIVER_BRCM */

	wpa_printf(MSG_DEBUG, "RSN: MLO Group KDE len = %ld", pos - start);
	return pos;
}

#ifdef CONFIG_DRIVER_BRCM_MLO_FBT
/* Get all the group keys of each associated links */
void wpa_mlo_ft_group_key_info(struct wpa_state_machine *sm,
				struct wpa_auth_ml_key_info *info)
{
	unsigned int i, link_id;

	if (sm->mld_assoc_link_id < 0)
		return;

	os_memset(info, 0, sizeof(*info));
	info->mgmt_frame_prot = sm->mgmt_frame_prot;
	info->beacon_prot = sm->wpa_auth->conf.beacon_prot;

	for (i = 0, link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		if (!sm->mld_links[link_id].valid)
			continue;
		info->links[i++].link_id = link_id;
	}
	info->n_mld_links = i;

	wpa_auth_get_ml_key_info(sm->wpa_auth, info, 0,
				 sm->group->vlan_id);
}
#endif /* CONFIG_DRIVER_BRCM_MLO_FBT */

#endif /* CONFIG_IEEE80211BE */

static size_t wpa_auth_ml_kdes_len(struct wpa_state_machine *sm)
{
	size_t kde_len = 0;

#ifdef CONFIG_IEEE80211BE
	unsigned int link_id;

	if (sm->mld_assoc_link_id < 0)
		return 0;

	/* For the MAC Address KDE */
	kde_len = 2 + RSN_SELECTOR_LEN + ETH_ALEN;

	/* MLO Link KDE and RSN Override Link KDE for each link */
	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		struct wpa_authenticator *wpa_auth;
		const u8 *ie;

		wpa_auth = wpa_get_link_auth(sm->wpa_auth, link_id);
		if (!wpa_auth)
			continue;

		/* MLO Link KDE */
		kde_len += 2 + RSN_SELECTOR_LEN + 1 + ETH_ALEN;

		ie = get_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
			    WLAN_EID_RSN);
		if (ie)
			kde_len += 2 + ie[1];

		ie = get_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
			    WLAN_EID_RSNX);
		if (ie)
			kde_len += 2 + ie[1];

		if (!rsn_is_snonce_cookie(sm->SNonce))
			continue;

		/* RSN Override Link KDE */
		kde_len += 2 + RSN_SELECTOR_LEN + 1;

		ie = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				   RSNE_OVERRIDE_IE_VENDOR_TYPE);
		if (ie)
			kde_len += 2 + ie[1];

		ie = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				   RSNE_OVERRIDE_2_IE_VENDOR_TYPE);
		if (ie)
			kde_len += 2 + ie[1];

		ie = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				   RSNXE_OVERRIDE_IE_VENDOR_TYPE);
		if (ie)
			kde_len += 2 + ie[1];
	}

	kde_len += wpa_auth_ml_group_kdes_len(sm, KDE_ALL_LINKS);
#endif /* CONFIG_IEEE80211BE */

	return kde_len;
}

static u8 * wpa_auth_ml_kdes(struct wpa_state_machine *sm, u8 *pos)
{
#ifdef CONFIG_IEEE80211BE
	u8 link_id;
	u8 *start = pos;

	if (sm->mld_assoc_link_id < 0)
		return pos;

	wpa_printf(MSG_DEBUG, "RSN: MLD: Adding MAC Address KDE");
	pos = wpa_add_kde(pos, RSN_KEY_DATA_MAC_ADDR,
			  sm->wpa_auth->mld_addr, ETH_ALEN, NULL, 0);

	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		struct wpa_authenticator *wpa_auth;
		const u8 *rsne, *rsnxe, *rsnoe, *rsno2e, *rsnxoe;
		size_t rsne_len, rsnxe_len, rsnoe_len, rsno2e_len, rsnxoe_len;
		size_t kde_len;

		wpa_auth = wpa_get_link_auth(sm->wpa_auth, link_id);
		if (!wpa_auth)
			continue;

		rsne = get_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
			     WLAN_EID_RSN);
		rsne_len = rsne ? 2 + rsne[1] : 0;

		rsnxe = get_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
			       WLAN_EID_RSNX);
		rsnxe_len = rsnxe ? 2 + rsnxe[1] : 0;

		wpa_printf(MSG_DEBUG,
			   "RSN: MLO Link: link=%u, len=%zu", link_id,
			   RSN_SELECTOR_LEN + 1 + ETH_ALEN +
			   rsne_len + rsnxe_len);

		/* MLO Link KDE */
		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		*pos++ = RSN_SELECTOR_LEN + 1 + ETH_ALEN +
			rsne_len + rsnxe_len;

		RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_MLO_LINK);
		pos += RSN_SELECTOR_LEN;

		/* Add the Link Information */
		*pos = link_id;
		if (rsne_len)
			*pos |= RSN_MLO_LINK_KDE_LI_RSNE_INFO;
		if (rsnxe_len)
			*pos |= RSN_MLO_LINK_KDE_LI_RSNXE_INFO;

		pos++;
		os_memcpy(pos, wpa_auth->addr, ETH_ALEN);
		pos += ETH_ALEN;

		if (rsne_len) {
			os_memcpy(pos, rsne, rsne_len);
			pos += rsne_len;
		}

		if (rsnxe_len) {
			os_memcpy(pos, rsnxe, rsnxe_len);
			pos += rsnxe_len;
		}

		if (!rsn_is_snonce_cookie(sm->SNonce))
			continue;

		rsnoe = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				      RSNE_OVERRIDE_IE_VENDOR_TYPE);
		rsnoe_len = rsnoe ? 2 + rsnoe[1] : 0;

		rsno2e = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				       RSNE_OVERRIDE_2_IE_VENDOR_TYPE);
		rsno2e_len = rsno2e ? 2 + rsno2e[1] : 0;

		rsnxoe = get_vendor_ie(wpa_auth->wpa_ie, wpa_auth->wpa_ie_len,
				       RSNXE_OVERRIDE_IE_VENDOR_TYPE);
		rsnxoe_len = rsnxoe ? 2 + rsnxoe[1] : 0;

		wpa_printf(MSG_DEBUG,
			   "RSN: RSN Override Link KDE: link=%u, len=%zu",
			   link_id, RSN_SELECTOR_LEN + rsnoe_len + rsno2e_len +
			   rsnxoe_len);

		/* RSN Override Link KDE */
		*pos++ = WLAN_EID_VENDOR_SPECIFIC;
		kde_len = RSN_SELECTOR_LEN + 1 + rsnoe_len + rsno2e_len +
			rsnxoe_len;
		if (kde_len > 255) {
			wpa_printf(MSG_ERROR,
				   "RSN: RSNOE/RSNO2E/RSNXOE too long (KDE length %zu) to fit in RSN Override Link KDE for link %u",
				   kde_len, link_id);
			return NULL;
		}
		*pos++ = kde_len;

		RSN_SELECTOR_PUT(pos, WFA_KEY_DATA_RSN_OVERRIDE_LINK);
		pos += RSN_SELECTOR_LEN;

		*pos++ = link_id;

		if (rsnoe_len) {
			os_memcpy(pos, rsnoe, rsnoe_len);
			pos += rsnoe_len;
		}

		if (rsno2e_len) {
			os_memcpy(pos, rsno2e, rsno2e_len);
			pos += rsno2e_len;
		}

		if (rsnxoe_len) {
			os_memcpy(pos, rsnxoe, rsnxoe_len);
			pos += rsnxoe_len;
		}
	}

	wpa_printf(MSG_DEBUG,
		   "RSN: MLO Link KDEs and RSN Override Link KDEs len = %ld",
		   pos - start);
	pos = wpa_auth_ml_group_kdes(sm, pos, KDE_ALL_LINKS);
#endif /* CONFIG_IEEE80211BE */

	return pos;
}

#ifdef CONFIG_SAE
static u8 * add_sae_pw_ids(struct wpa_state_machine *sm, u8 *pos, u8 *end)
{
	static const size_t max_padding = 8;
	u8 *start = pos, *len;
	unsigned int i;
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	u8 *data, *dpos;
	unsigned int counter;
	size_t pw_id_len = wpabuf_len(sm->sae_pw_id);
	struct os_time t;
	size_t kde_len;

	wpa_printf(MSG_DEBUG, "RSN: Add SAE Password Identifiers KDE (num=%u)",
		   conf->sae_pw_id_num);
	wpa_hexdump_buf(MSG_DEBUG, "RSN: Real SAE Password Identifier",
			sm->sae_pw_id);
	data = os_malloc(pw_id_len + max_padding + 4 + 4);
	if (!data)
		return NULL;

	if (end - pos < 2 + RSN_SELECTOR_LEN + 1) {
		pos = NULL;
		goto fail;
	}
	*pos++ = WLAN_EID_VENDOR_SPECIFIC;
	len = pos++; /* Length to be filled */
	RSN_SELECTOR_PUT(pos, RSN_KEY_DATA_SAE_PW_IDS);
	pos += RSN_SELECTOR_LEN;

	*pos++ = 0; /* Flags */

	counter = sm->sae_pw_id_counter + conf->sae_pw_id_num;

	os_get_time(&t);

	WPA_PUT_BE32(data, t.sec);
	os_memcpy(data + 4, wpabuf_head(sm->sae_pw_id), pw_id_len);

	for (i = 0; i < conf->sae_pw_id_num; i++) {
		size_t pad_len, dlen, elen;

		pad_len = 1 + os_random() % max_padding;
		dpos = data + 4 + pw_id_len;
		os_memset(dpos, 0, pad_len);
		dpos += pad_len;
		WPA_PUT_BE32(dpos, counter);
		dpos += 4;
		dlen = dpos - data;
		elen = dlen + AES_BLOCK_SIZE;
		counter++;

		kde_len = (pos - len - 1) + (1 + elen);
		if ((size_t) (end - pos) < 1 + elen || kde_len > 255) {
			wpa_printf(MSG_INFO,
				   "RSN: Not enough room in the buffer for a new SAE Password Identifier - send only %u",
				   i);
			break;
		}

		*pos++ = elen;
		if (aes_siv_encrypt(conf->sae_pw_id_key,
				    sizeof(conf->sae_pw_id_key),
				    data, dlen, 0, NULL, NULL, pos) < 0) {
			wpa_printf(MSG_INFO,
				   "RSN: Failed to encrypt SAE Password Identifier");
			pos = NULL;
			goto fail;
		}
		pos += elen;
	}

	kde_len = pos - len - 1;
	if (kde_len > 255) {
		wpa_printf(MSG_INFO,
			   "RSN: SAE Password Identifiers do not fit in a KDE");
		wpa_hexdump_key(MSG_DEBUG, "RSN: KDE", start, pos - start);
		pos = NULL;
		goto fail;
	}

	*len = kde_len;

	wpa_hexdump_key(MSG_DEBUG, "RSN: SAE Password Identifiers KDE",
			start, pos - start);

fail:
	os_free(data);
	return pos;
}
#endif /* CONFIG_SAE */

SM_STATE(WPA_PTK, PTKINITNEGOTIATING)
{
	u8 rsc[WPA_KEY_RSC_LEN], *_rsc, *gtk, *kde = NULL, *pos, stub_gtk[32];
	size_t gtk_len, kde_len = 0, wpa_ie_len;
	struct wpa_group *gsm = sm->group;
	u8 *wpa_ie;
	int secure, gtkidx, encr = 0;
	u8 *wpa_ie_buf = NULL, *wpa_ie_buf2 = NULL, *wpa_ie_buf3 = NULL;
	u8 hdr[2];
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
#ifdef CONFIG_IEEE80211BE
	bool is_mld = sm->mld_assoc_link_id >= 0;
#else /* CONFIG_IEEE80211BE */
	bool is_mld = false;
#endif /* CONFIG_IEEE80211BE */
#ifdef CONFIG_SAE
	bool sae_pw_ids = false;
#endif /* CONFIG_SAE */
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	char *ifname = NULL;
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */

	SM_ENTRY_MA(WPA_PTK, PTKINITNEGOTIATING, wpa_ptk);
	sm->TimeoutEvt = false;

	sm->TimeoutCtr++;
	if (conf->wpa_disable_eapol_key_retries && sm->TimeoutCtr > 1) {
		/* Do not allow retransmission of EAPOL-Key msg 3/4 */
		return;
	}
	if (sm->TimeoutCtr > conf->wpa_pairwise_update_count) {
		/* No point in sending the EAPOL-Key - we will disconnect
		 * immediately following this. */
		return;
	}

	/* Send EAPOL(1, 1, 1, Pair, P, RSC, ANonce, MIC(PTK), RSNIE, [MDIE],
	   GTK[GN], IGTK, [BIGTK], [FTIE], [TIE * 2])
	 */
	os_memset(rsc, 0, WPA_KEY_RSC_LEN);
	wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN, rsc);
	/* If FT is used, wpa_auth->wpa_ie includes both RSNIE and MDIE */
	wpa_ie = sm->wpa_auth->wpa_ie;
	wpa_ie_len = sm->wpa_auth->wpa_ie_len;
	if (sm->wpa == WPA_VERSION_WPA && (conf->wpa & WPA_PROTO_RSN) &&
	    wpa_ie_len > wpa_ie[1] + 2U && wpa_ie[0] == WLAN_EID_RSN) {
		/* WPA-only STA, remove RSN IE and possible MDIE */
		wpa_ie = wpa_ie + wpa_ie[1] + 2;
		if (wpa_ie[0] == WLAN_EID_RSNX)
			wpa_ie = wpa_ie + wpa_ie[1] + 2;
		if (wpa_ie[0] == WLAN_EID_MOBILITY_DOMAIN)
			wpa_ie = wpa_ie + wpa_ie[1] + 2;
		wpa_ie_len = wpa_ie[1] + 2;
	}
	if ((conf->rsn_override_key_mgmt || conf->rsn_override_key_mgmt_2) &&
	    !rsn_is_snonce_cookie(sm->SNonce)) {
		u8 *ie;
		size_t ie_len;
		u32 ids[] = {
			RSNE_OVERRIDE_IE_VENDOR_TYPE,
			RSNE_OVERRIDE_2_IE_VENDOR_TYPE,
			RSNXE_OVERRIDE_IE_VENDOR_TYPE,
			0
		};
		int i;

		wpa_printf(MSG_DEBUG,
			   "RSN: Remove RSNE/RSNXE override elements");
		wpa_hexdump(MSG_DEBUG, "EAPOL-Key msg 3/4 IEs before edits",
			    wpa_ie, wpa_ie_len);
		wpa_ie_buf3 = os_memdup(wpa_ie, wpa_ie_len);
		if (!wpa_ie_buf3)
			goto done;
		wpa_ie = wpa_ie_buf3;

		for (i = 0; ids[i]; i++) {
			ie = (u8 *) get_vendor_ie(wpa_ie, wpa_ie_len, ids[i]);
			if (ie) {
				ie_len = 2 + ie[1];
				os_memmove(ie, ie + ie_len,
					   wpa_ie_len - (ie + ie_len - wpa_ie));
				wpa_ie_len -= ie_len;
			}
		}
		wpa_hexdump(MSG_DEBUG, "EAPOL-Key msg 3/4 IEs after edits",
			    wpa_ie, wpa_ie_len);
	}
#ifdef CONFIG_TESTING_OPTIONS
	if (conf->rsne_override_eapol_set) {
		wpa_ie_buf2 = replace_ie(
			"RSNE", wpa_ie, &wpa_ie_len, WLAN_EID_RSN,
			conf->rsne_override_eapol,
			conf->rsne_override_eapol_len);
		if (!wpa_ie_buf2)
			goto done;
		wpa_ie = wpa_ie_buf2;
	}
	if (conf->rsnxe_override_eapol_set) {
		wpa_ie_buf = replace_ie(
			"RSNXE", wpa_ie, &wpa_ie_len, WLAN_EID_RSNX,
			conf->rsnxe_override_eapol,
			conf->rsnxe_override_eapol_len);
		if (!wpa_ie_buf)
			goto done;
		wpa_ie = wpa_ie_buf;
	}
#endif /* CONFIG_TESTING_OPTIONS */
#if defined(CONFIG_DRIVER_BRCM) && defined(CONFIG_DRIVER_BRCM_CEVENT)
	ifname = wpa_auth_get_ifname(sm->wpa_auth);
	CE_SEND_CEVENT_A2C_EXT(ifname, (struct ether_addr *)sm->addr, 0, 0, CEVENT_ST_HOSTAPD,
			CEVENT_A2C_MT_M3_TX, CEVENT_FRAME_DIR_TX, NULL, 0);
#endif /* CONFIG_DRIVER_BRCM && CONFIG_DRIVER_BRCM_CEVENT */
	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 3/4 msg of 4-Way Handshake");
	if (sm->wpa == WPA_VERSION_WPA2) {
		if (sm->use_ext_key_id && sm->TimeoutCtr == 1 &&
		    wpa_auth_set_key(sm->wpa_auth, 0,
				     wpa_cipher_to_alg(sm->pairwise),
				     sm->addr,
				     sm->keyidx_active, sm->PTK.tk,
				     wpa_cipher_key_len(sm->pairwise),
				     KEY_FLAG_PAIRWISE_RX)) {
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}

		if (!sm->use_ext_key_id && sm->TimeoutCtr == 1) {
#ifdef CONFIG_DRIVER_BRCM
			/* Install TK as SW-only key via IOVAR; the driver suppresses
			 * hardware programming until the key is reinstalled without
			 * WL_SOFT_KEY after M4 Rx, eliminating the race window.
			 *
			 * Restrict this to the INITIAL 4-way handshake
			 * (!sm->pairwise_set). On a PTK rekey the previous TK is
			 * still programmed in hardware and the peer keeps using it
			 * until it transmits M4; installing the new TK as a SW-only
			 * key here overwrites the old key and reroutes RX to SW
			 * decryption with the new TK, so every old-TK uplink frame in
			 * the M3->M4 window fails to decrypt and is silently dropped.
			 * For rekeys, leave the old HW key live and let the normal
			 * RX_TX install at M4 (PTKINITDONE) perform the switch.
			 */
			if (!sm->pairwise_set &&
			    brcm_set_pairwise_tk_sw(sm, true) == 0)
				sm->sw_tk_installed = true;
#else
			if (wpa_auth_set_key(sm->wpa_auth, 0,
					     wpa_cipher_to_alg(sm->pairwise),
					     sm->addr, 0, sm->PTK.tk,
					     wpa_cipher_key_len(sm->pairwise),
					     KEY_FLAG_PAIRWISE_NEXT)) {
				/* Continue anyway since many drivers do not support
				 * configuration of the TK for RX-only purposes for
				 * cases where multiple keys might be in use in
				 * parallel and this being an optional optimization
				 * to avoid race condition during TK changes that
				 * could result in some protected frames getting
				 * discarded. */
			}
#endif /* CONFIG_DRIVER_BRCM */
		}

#ifdef CONFIG_PASN
		if (sm->wpa_auth->conf.secure_ltf &&
		    ieee802_11_rsnx_capab(sm->rsnxe,
					  WLAN_RSNX_CAPAB_SECURE_LTF) &&
		    wpa_auth_set_ltf_keyseed(sm->wpa_auth, sm->addr,
					     sm->PTK.ltf_keyseed,
					     sm->PTK.ltf_keyseed_len)) {
			wpa_printf(MSG_ERROR,
				   "WPA: Failed to set LTF keyseed to driver");
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}
#ifdef CONFIG_DRIVER_BRCM
		if (sm->wpa_auth->conf.secure_ltf &&
		    ieee802_11_rsnx_capab(sm->rsnxe,
					  WLAN_RSNX_CAPAB_SECURE_LTF) &&
		    wpa_auth_set_kdk(sm->wpa_auth, sm->addr, sm->pairwise,
				     sm->PTK.kdk,
				     sm->PTK.kdk_len)) {
			wpa_printf(MSG_ERROR,
				   "WPA: Failed to set KDK to driver");
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}
#endif /* CONFIG_DRIVER_BRCM */
#endif /* CONFIG_PASN */

		/* WPA2 send GTK in the 4-way handshake */
		secure = 1;
		gtk = gsm->GTK[gsm->GN - 1];
		gtk_len = gsm->GTK_len;
		if (conf->disable_gtk) {
			/*
			 * Provide unique random GTK to each STA to prevent use
			 * of GTK in the BSS.
			 */
			if (random_get_bytes(stub_gtk, gtk_len) < 0)
				goto done;
			gtk = stub_gtk;
		}
		gtkidx = gsm->GN;
		_rsc = rsc;
		encr = 1;
	} else {
		/* WPA does not include GTK in msg 3/4 */
		secure = 0;
		gtk = NULL;
		gtk_len = 0;
		gtkidx = 0;
		_rsc = NULL;
		if (sm->rx_eapol_key_secure) {
			wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_DEBUG,
					"STA used Secure bit in WPA msg 2/4 - set Secure for 3/4 as workaround");
			secure = 1;
		}
	}

#ifdef CONFIG_DRIVER_BRCM_MAP
	/* Do not include GTK in 3/4 Message if sending it from Agent */
	if (conf->map_4_way_handshake == MAP_4_WAY_HANDSHAKE_AGT) {
		gtk = NULL;
		gtk_len = 0;
		_rsc = NULL;
		secure = 1;
		wpa_printf(MSG_INFO, "Not adding MAP GTK in 3/4 Message when sending "
			"it from Agent");
	}
#endif	/* CONFIG_DRIVER_BRCM_MAP */
	kde_len = wpa_ie_len + ieee80211w_kde_len(sm) + ocv_oci_len(sm);

	if (sm->use_ext_key_id)
		kde_len += 2 + RSN_SELECTOR_LEN + 2;

	if (gtk)
		kde_len += 2 + RSN_SELECTOR_LEN + 2 + gtk_len;
#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		kde_len += 2 + PMKID_LEN; /* PMKR1Name into RSN IE */
		kde_len += 300; /* FTIE + 2 * TIE */
	}
#endif /* CONFIG_IEEE80211R_AP */
#ifdef CONFIG_P2P
	if (WPA_GET_BE32(sm->ip_addr) > 0)
		kde_len += 2 + RSN_SELECTOR_LEN + 3 * 4;
#endif /* CONFIG_P2P */

	if (conf->transition_disable)
		kde_len += 2 + RSN_SELECTOR_LEN + 1;

#ifdef CONFIG_DPP2
	if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP)
		kde_len += 2 + RSN_SELECTOR_LEN + 2;
#endif /* CONFIG_DPP2 */

	kde_len += wpa_auth_ml_kdes_len(sm);

	if (sm->ssid_protection)
		kde_len += 2 + conf->ssid_len;

#ifdef CONFIG_DRIVER_BRCM_UHR
	/* Per IEEE 802.11bn D2.0 12.7.6.4, the SMD Information element is
	 * included in M3 only if the non-AP MLD had the SMD bit set in the
	 * RSNXE of M2 (mirrored into sm->smd_id_set by the (Re)Assoc Request
	 * handler in ieee802_11.c, which also requires the AP's own SMD bit -
	 * i.e. uhr_sbt_smd_id being configured - to be set). */
	if (sm->smd_id_set)
		kde_len += SMD_INFO_IE_LEN;
#endif /* CONFIG_DRIVER_BRCM_UHR */
#ifdef CONFIG_DRIVER_BRCM
	/* Include Security Profile element in M3 if activated, sent by STA, and assoc was NOT encrypted */
	if (sm->wpa_auth->conf.sec_prof_enab && sm->sta_sec_prof_cap &&
	    !sm->assoc_req_encrypted &&
	    sm->wpa_auth->security_profile_ie_len)
		kde_len += sm->wpa_auth->security_profile_ie_len;
#endif /* CONFIG_DRIVER_BRCM */

#ifdef CONFIG_SAE
	if (wpa_key_mgmt_sae(sm->wpa_key_mgmt) &&
	    conf->sae_pw_id_num &&
	    sm->sae_pw_id &&
	    ieee802_11_rsnx_capab(sm->rsnxe,
				  WLAN_RSNX_CAPAB_SAE_PW_ID_CHANGE)) {
		kde_len += 2 + 255;
		sae_pw_ids = true;
	}
#endif /* CONFIG_SAE */

#ifdef CONFIG_TESTING_OPTIONS
	if (conf->eapol_m3_elements)
		kde_len += wpabuf_len(conf->eapol_m3_elements);
#endif /* CONFIG_TESTING_OPTIONS */

	kde = os_malloc(kde_len);
	if (!kde)
		goto done;

	pos = kde;
/* In this hostapd opensource version, MLO FBT is not supported.
 * To enable support, removing the is_mld check.
 * With is_mld_check RSNIE and pmkr1 will be missing in the reassoc response
 * */
#ifndef CONFIG_DRIVER_BRCM_MLO_FBT
	if (!is_mld)
#else
	if ((!is_mld) || wpa_key_mgmt_ft(sm->wpa_key_mgmt))
#endif /* CONFIG_DRIVER_BRCM_MLO_FBT */
	{
		os_memcpy(pos, wpa_ie, wpa_ie_len);
		pos += wpa_ie_len;
	}
#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		int res;
		size_t elen;

		elen = pos - kde;
		res = wpa_insert_pmkid(kde, &elen, sm->pmk_r1_name, true);
		if (res < 0) {
			wpa_printf(MSG_ERROR,
				   "FT: Failed to insert PMKR1Name into RSN IE in EAPOL-Key data");
			goto done;
		}
		pos -= wpa_ie_len;
		pos += elen;
	}
#endif /* CONFIG_IEEE80211R_AP */
	hdr[1] = 0;

	if (sm->use_ext_key_id) {
		hdr[0] = sm->keyidx_active & 0x01;
		pos = wpa_add_kde(pos, RSN_KEY_DATA_KEYID, hdr, 2, NULL, 0);
	}

	if (gtk && !is_mld) {
		hdr[0] = gtkidx & 0x03;
#ifdef CONFIG_DRIVER_BRCM_MAP
		if (conf->map_4_way_handshake) {
			pos = wpa_add_kde(pos, RSN_KEY_DATA_MAP_GROUPKEY, hdr, 1,
				  gtk, gtk_len);
		} else
#endif	/* CONFIG_DRIVER_BRCM_MAP */
		pos = wpa_add_kde(pos, RSN_KEY_DATA_GROUPKEY, hdr, 2,
				  gtk, gtk_len);
	}
	pos = ieee80211w_kde_add(sm, pos);
	if (ocv_oci_add(sm, &pos, conf->oci_freq_override_eapol_m3) < 0)
		goto done;

#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		int res;

		if (sm->assoc_resp_ftie &&
		    kde + kde_len - pos >= 2 + sm->assoc_resp_ftie[1]) {
			os_memcpy(pos, sm->assoc_resp_ftie,
				  2 + sm->assoc_resp_ftie[1]);
			res = 2 + sm->assoc_resp_ftie[1];
		} else {
			res = wpa_write_ftie(conf, sm->wpa_key_mgmt,
					     sm->xxkey_len,
					     conf->r0_key_holder,
					     conf->r0_key_holder_len,
					     NULL, NULL, pos,
					     kde + kde_len - pos,
					     NULL, 0, 0);
		}
		if (res < 0) {
			wpa_printf(MSG_ERROR,
				   "FT: Failed to insert FTIE into EAPOL-Key Key Data");
			goto done;
		}
		pos += res;

		/* TIE[ReassociationDeadline] (TU) */
		*pos++ = WLAN_EID_TIMEOUT_INTERVAL;
		*pos++ = 5;
		*pos++ = WLAN_TIMEOUT_REASSOC_DEADLINE;
		WPA_PUT_LE32(pos, conf->reassociation_deadline);
		pos += 4;

		/* TIE[KeyLifetime] (seconds) */
		*pos++ = WLAN_EID_TIMEOUT_INTERVAL;
		*pos++ = 5;
		*pos++ = WLAN_TIMEOUT_KEY_LIFETIME;
		WPA_PUT_LE32(pos, conf->r0_key_lifetime);
		pos += 4;
	}
#endif /* CONFIG_IEEE80211R_AP */
#ifdef CONFIG_P2P
	if (WPA_GET_BE32(sm->ip_addr) > 0) {
		u8 addr[3 * 4];
		os_memcpy(addr, sm->ip_addr, 4);
		os_memcpy(addr + 4, conf->ip_addr_mask, 4);
		os_memcpy(addr + 8, conf->ip_addr_go, 4);
		pos = wpa_add_kde(pos, WFA_KEY_DATA_IP_ADDR_ALLOC,
				  addr, sizeof(addr), NULL, 0);
	}
#endif /* CONFIG_P2P */

	if (conf->transition_disable)
		pos = wpa_add_kde(pos, WFA_KEY_DATA_TRANSITION_DISABLE,
				  &conf->transition_disable, 1, NULL, 0);

#ifdef CONFIG_DPP2
	if (DPP_VERSION > 1 && sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP) {
		u8 payload[2];

		payload[0] = DPP_VERSION; /* Protocol Version */
		payload[1] = 0; /* Flags */
		if (conf->dpp_pfs == 0)
			payload[1] |= DPP_KDE_PFS_ALLOWED;
		else if (conf->dpp_pfs == 1)
			payload[1] |= DPP_KDE_PFS_ALLOWED |
				DPP_KDE_PFS_REQUIRED;
		pos = wpa_add_kde(pos, WFA_KEY_DATA_DPP,
				  payload, sizeof(payload), NULL, 0);
	}
#endif /* CONFIG_DPP2 */

	pos = wpa_auth_ml_kdes(sm, pos);
	if (!pos) {
		wpa_printf(MSG_ERROR, "RSN: Failed to add MLO KDEs");
		goto done;
	}

	if (sm->ssid_protection) {
		*pos++ = WLAN_EID_SSID;
		*pos++ = conf->ssid_len;
		os_memcpy(pos, conf->ssid, conf->ssid_len);
		pos += conf->ssid_len;
	}

#ifdef CONFIG_DRIVER_BRCM
	/* P802.11bn/D1.5 Section 12.7.6.4: append Security Profile element to M3 Key Data (for unencrypted assoc) */
	if (sm->wpa_auth->conf.sec_prof_enab && sm->sta_sec_prof_cap &&
	    !sm->assoc_req_encrypted &&
	    sm->wpa_auth->security_profile_ie && sm->wpa_auth->security_profile_ie_len) {
		os_memcpy(pos, sm->wpa_auth->security_profile_ie,
			  sm->wpa_auth->security_profile_ie_len);
		pos += sm->wpa_auth->security_profile_ie_len;
		wpa_printf(MSG_DEBUG,
			   "WPA: Added Security Profile IE (%zu bytes) to M3 for STA " MACSTR,
			   sm->wpa_auth->security_profile_ie_len, MAC2STR(sm->addr));
	} else if (sm->wpa_auth->conf.sec_prof_enab) {
		wpa_printf(MSG_ERROR,
			   "WPA: sec_prof_enab active but NOT adding SecProfIE to M3: sta_cap=%d enc_assoc=%d ie_len=%zu",
			   sm->sta_sec_prof_cap, sm->assoc_req_encrypted,
			   sm->wpa_auth->security_profile_ie ? sm->wpa_auth->security_profile_ie_len : 0);
	}
#endif /* CONFIG_DRIVER_BRCM */
#ifdef CONFIG_DRIVER_BRCM_UHR
	/* Per IEEE 802.11bn D2.0 12.7.6.4: include the SMD Information element
	 * in M3 only if the STA's SMD bit was set in the RSNXE of M2 AND the
	 * AP's own SMD bit is set (sm->smd_id_set captures both, see above). */
	if (sm->smd_id_set && sm->wpa_auth->cb->get_smd_info_ie) {
		u8 *npos = sm->wpa_auth->cb->get_smd_info_ie(sm->wpa_auth->cb_ctx,
							      pos,
							      (size_t) (kde + kde_len - pos));
		if (npos != pos) {
			wpa_printf(MSG_DEBUG,
				   "WPA: Added SMD Information IE (%zu bytes) to M3 for STA " MACSTR,
				   (size_t) (npos - pos), MAC2STR(sm->addr));
		}
		pos = npos;
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */

#ifdef CONFIG_SAE
	if (sae_pw_ids) {
		u8 *npos;

		npos = add_sae_pw_ids(sm, pos, kde + kde_len);
		if (!npos) {
			wpa_printf(MSG_DEBUG,
				   "RSN: Failed to add SAE Password Identifiers KDE");
			/* Ignore this since it is not a fatal error for the
			 * Authenticator and the STA can decide whether to
			 * proceed without getting new identifiers. */
		} else {
			pos = npos;
		}
	}
#endif /* CONFIG_SAE */

#ifdef CONFIG_TESTING_OPTIONS
	if (conf->eapol_m3_elements) {
		os_memcpy(pos, wpabuf_head(conf->eapol_m3_elements),
			  wpabuf_len(conf->eapol_m3_elements));
		pos += wpabuf_len(conf->eapol_m3_elements);
	}

	if (conf->eapol_m3_no_encrypt)
		encr = 0;
#endif /* CONFIG_TESTING_OPTIONS */

	wpa_send_eapol(sm->wpa_auth, sm,
		       (secure ? WPA_KEY_INFO_SECURE : 0) |
		       (wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg) ?
			WPA_KEY_INFO_MIC : 0) |
		       WPA_KEY_INFO_ACK | WPA_KEY_INFO_INSTALL |
		       WPA_KEY_INFO_KEY_TYPE,
		       _rsc, sm->ANonce, kde, pos - kde, 0, encr);
done:
	bin_clear_free(kde, kde_len);
	os_free(wpa_ie_buf);
	os_free(wpa_ie_buf2);
	os_free(wpa_ie_buf3);
}

static int wpa_auth_validate_ml_kdes_m4(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	const struct ieee802_1x_hdr *hdr;
	const struct wpa_eapol_key *key;
	struct wpa_eapol_ie_parse kde;
	const u8 *key_data, *mic;
	u16 key_data_length;
	size_t mic_len;

	if (sm->mld_assoc_link_id < 0)
		return 0;

	/*
	 * Note: last_rx_eapol_key length fields have already been validated in
	 * wpa_receive().
	 */
	mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);

	hdr = (const struct ieee802_1x_hdr *) sm->last_rx_eapol_key;
	key = (const struct wpa_eapol_key *) (hdr + 1);
	mic = (const u8 *) (key + 1);
	key_data = mic + mic_len + 2;
	key_data_length = WPA_GET_BE16(mic + mic_len);
	if (key_data_length > sm->last_rx_eapol_key_len - sizeof(*hdr) -
	    sizeof(*key) - mic_len - 2)
		return -1;

	if (wpa_parse_kde_ies(key_data, key_data_length, &kde) < 0) {
		wpa_auth_vlogger(sm->wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_INFO,
				 "received EAPOL-Key msg 4/4 with invalid Key Data contents");
		return -1;
	}

	/* MLD MAC address must be the same */
	if (!kde.mac_addr ||
	    !ether_addr_equal(kde.mac_addr, sm->peer_mld_addr)) {
		wpa_printf(MSG_DEBUG,
			   "MLD: Mismatching or missing MLD address in EAPOL-Key msg 4/4");
		return -1;
	}

	wpa_printf(MSG_DEBUG, "MLD: MLD address in EAPOL-Key msg 4/4: " MACSTR,
		   MAC2STR(kde.mac_addr));
#endif /* CONFIG_IEEE80211BE */

	return 0;
}

SM_STATE(WPA_PTK, PTKINITDONE)
{
	SM_ENTRY_MA(WPA_PTK, PTKINITDONE, wpa_ptk);
	sm->EAPOLKeyReceived = false;

	if (wpa_auth_validate_ml_kdes_m4(sm) < 0) {
		wpa_sta_disconnect(sm->wpa_auth, sm->addr,
				   WLAN_REASON_PREV_AUTH_NOT_VALID);
		return;
	}

	if (sm->Pair) {
		enum wpa_alg alg = wpa_cipher_to_alg(sm->pairwise);
		int klen = wpa_cipher_key_len(sm->pairwise);
		int res;

		if (sm->use_ext_key_id)
			res = wpa_auth_set_key(sm->wpa_auth, 0, 0, sm->addr,
					       sm->keyidx_active, NULL, 0,
					       KEY_FLAG_PAIRWISE_RX_TX_MODIFY);
#ifdef CONFIG_DRIVER_BRCM
		else if (sm->sw_tk_installed) {
			/* Upgrade the SW-only TK installed at M3 Tx to a full HW key */
			res = brcm_set_pairwise_tk_sw(sm, false);
			sm->sw_tk_installed = false;
		}
#endif /* CONFIG_DRIVER_BRCM */
		else
			res = wpa_auth_set_key(sm->wpa_auth, 0, alg, sm->addr,
					       0, sm->PTK.tk, klen,
					       KEY_FLAG_PAIRWISE_RX_TX);
		if (res) {
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}

#ifdef CONFIG_PASN
		if (sm->wpa_auth->conf.secure_ltf &&
		    ieee802_11_rsnx_capab(sm->rsnxe,
					  WLAN_RSNX_CAPAB_SECURE_LTF) &&
		    wpa_auth_set_ltf_keyseed(sm->wpa_auth, sm->addr,
					     sm->PTK.ltf_keyseed,
					     sm->PTK.ltf_keyseed_len)) {
			wpa_printf(MSG_ERROR,
				   "WPA: Failed to set LTF keyseed to driver");
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}
#ifdef CONFIG_DRIVER_BRCM
		if (sm->wpa_auth->conf.secure_ltf &&
		    ieee802_11_rsnx_capab(sm->rsnxe,
					  WLAN_RSNX_CAPAB_SECURE_LTF) &&
		    wpa_auth_set_kdk(sm->wpa_auth, sm->addr, sm->pairwise,
				     sm->PTK.kdk,
				     sm->PTK.kdk_len)) {
			wpa_printf(MSG_ERROR,
				   "WPA: Failed to set KDK to driver");
			wpa_sta_disconnect(sm->wpa_auth, sm->addr,
					   WLAN_REASON_PREV_AUTH_NOT_VALID);
			return;
		}
#endif /* CONFIG_DRIVER_BRCM */
#endif /* CONFIG_PASN */

		/* FIX: MLME-SetProtection.Request(TA, Tx_Rx) */
		sm->pairwise_set = true;

		wpa_auth_set_ptk_rekey_timer(sm);
		wpa_auth_store_ptksa(sm->wpa_auth, sm->addr, sm->pairwise,
				     dot11RSNAConfigPMKLifetime, &sm->PTK);

		if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) ||
		    sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP ||
		    sm->wpa_key_mgmt == WPA_KEY_MGMT_OWE) {
			wpa_auth_set_eapol(sm->wpa_auth, sm->addr,
					   WPA_EAPOL_authorized, 1);
		}
	}

	if (0 /* IBSS == TRUE */) {
		sm->keycount++;
		if (sm->keycount == 2) {
			wpa_auth_set_eapol(sm->wpa_auth, sm->addr,
					   WPA_EAPOL_portValid, 1);
		}
	} else {
		wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_portValid,
				   1);
	}
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_keyAvailable,
			   false);
	wpa_auth_set_eapol(sm->wpa_auth, sm->addr, WPA_EAPOL_keyDone, true);
	if (sm->wpa == WPA_VERSION_WPA)
		sm->PInitAKeys = true;
	else
		sm->has_GTK = true;
	wpa_auth_vlogger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			 "pairwise key handshake completed (%s)",
			 sm->wpa == WPA_VERSION_WPA ? "WPA" : "RSN");
	wpa_msg(sm->wpa_auth->conf.msg_ctx, MSG_INFO, "EAPOL-4WAY-HS-COMPLETED "
		MACSTR, MAC2STR(sm->addr));

#ifdef CONFIG_IEEE80211R_AP
	wpa_ft_push_pmk_r1(sm->wpa_auth, wpa_auth_get_spa(sm));
#endif /* CONFIG_IEEE80211R_AP */

#ifdef CONFIG_DRIVER_BRCM /* UHR SMD PTK broadcast */
	/* Notify callback about PTK handshake completion for SMD PTK broadcast */
	if (sm->wpa_auth->cb->ptk_handshake_complete) {
		sm->wpa_auth->cb->ptk_handshake_complete(sm->wpa_auth->cb_ctx, sm->addr);
	}
#endif /* CONFIG_DRIVER_BRCM */

	sm->ptkstart_without_success = 0;
}

SM_STEP(WPA_PTK)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
	struct wpa_auth_config *conf = &wpa_auth->conf;

	if (sm->Init)
		SM_ENTER(WPA_PTK, INITIALIZE);
	else if (sm->Disconnect
		 /* || FIX: dot11RSNAConfigSALifetime timeout */) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
				"WPA_PTK: sm->Disconnect");
		SM_ENTER(WPA_PTK, DISCONNECT);
	}
	else if (sm->DeauthenticationRequest)
		SM_ENTER(WPA_PTK, DISCONNECTED);
	else if (sm->AuthenticationRequest)
		SM_ENTER(WPA_PTK, AUTHENTICATION);
	else if (sm->ReAuthenticationRequest)
		SM_ENTER(WPA_PTK, AUTHENTICATION2);
	else if (sm->PTKRequest) {
		if (wpa_auth_sm_ptk_update(sm) < 0)
			SM_ENTER(WPA_PTK, DISCONNECTED);
		else
			SM_ENTER(WPA_PTK, PTKSTART);
	} else switch (sm->wpa_ptk_state) {
	case WPA_PTK_INITIALIZE:
		break;
	case WPA_PTK_DISCONNECT:
		SM_ENTER(WPA_PTK, DISCONNECTED);
		break;
	case WPA_PTK_DISCONNECTED:
		SM_ENTER(WPA_PTK, INITIALIZE);
		break;
	case WPA_PTK_AUTHENTICATION:
		SM_ENTER(WPA_PTK, AUTHENTICATION2);
		break;
	case WPA_PTK_AUTHENTICATION2:
		if (wpa_key_mgmt_wpa_ieee8021x(sm->wpa_key_mgmt) &&
		    wpa_auth_get_eapol(wpa_auth, sm->addr,
				       WPA_EAPOL_keyRun))
			SM_ENTER(WPA_PTK, INITPMK);
		else if (wpa_key_mgmt_wpa_psk(sm->wpa_key_mgmt) ||
			 sm->wpa_key_mgmt == WPA_KEY_MGMT_OWE
			 /* FIX: && 802.1X::keyRun */)
			SM_ENTER(WPA_PTK, INITPSK);
		else if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP)
			SM_ENTER(WPA_PTK, INITPMK);
		break;
	case WPA_PTK_INITPMK:
		if (wpa_auth_get_eapol(wpa_auth, sm->addr,
				       WPA_EAPOL_keyAvailable)) {
			SM_ENTER(WPA_PTK, PTKSTART);
#ifdef CONFIG_DPP
		} else if (sm->wpa_key_mgmt == WPA_KEY_MGMT_DPP && sm->pmksa) {
			SM_ENTER(WPA_PTK, PTKSTART);
#endif /* CONFIG_DPP */
		} else {
			wpa_auth->dot11RSNA4WayHandshakeFailures++;
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"INITPMK - keyAvailable = false");
			SM_ENTER(WPA_PTK, DISCONNECT);
		}
		break;
	case WPA_PTK_INITPSK:
		if (wpa_auth_get_psk(wpa_auth, sm->addr, sm->p2p_dev_addr,
				     NULL, NULL, NULL)) {
			SM_ENTER(WPA_PTK, PTKSTART);
#ifdef CONFIG_SAE
		} else if (wpa_auth_uses_sae(sm) && sm->pmksa) {
			SM_ENTER(WPA_PTK, PTKSTART);
#endif /* CONFIG_SAE */
		} else if (wpa_key_mgmt_wpa_psk_no_sae(sm->wpa_key_mgmt) &&
			   wpa_auth->conf.radius_psk) {
			wpa_printf(MSG_DEBUG,
				   "INITPSK: No PSK yet available for STA - use RADIUS later");
			SM_ENTER(WPA_PTK, PTKSTART);
		} else {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"no PSK configured for the STA");
			wpa_auth->dot11RSNA4WayHandshakeFailures++;
			SM_ENTER(WPA_PTK, DISCONNECT);
		}
		break;
	case WPA_PTK_PTKSTART:
		if (sm->EAPOLKeyReceived && !sm->EAPOLKeyRequest &&
		    sm->EAPOLKeyPairwise)
			SM_ENTER(WPA_PTK, PTKCALCNEGOTIATING);
		else if (sm->TimeoutCtr > conf->wpa_pairwise_update_count) {
			wpa_auth->dot11RSNA4WayHandshakeFailures++;
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_DEBUG,
					 "PTKSTART: Retry limit %u reached",
					 conf->wpa_pairwise_update_count);
			sm->disconnect_reason =
				WLAN_REASON_4WAY_HANDSHAKE_TIMEOUT;
			SM_ENTER(WPA_PTK, DISCONNECT);
		} else if (sm->TimeoutEvt)
			SM_ENTER(WPA_PTK, PTKSTART);
		break;
	case WPA_PTK_PTKCALCNEGOTIATING:
		if (sm->MICVerified)
			SM_ENTER(WPA_PTK, PTKCALCNEGOTIATING2);
		else if (sm->EAPOLKeyReceived && !sm->EAPOLKeyRequest &&
			 sm->EAPOLKeyPairwise)
			SM_ENTER(WPA_PTK, PTKCALCNEGOTIATING);
		else if (sm->TimeoutEvt)
			SM_ENTER(WPA_PTK, PTKSTART);
		break;
	case WPA_PTK_PTKCALCNEGOTIATING2:
		SM_ENTER(WPA_PTK, PTKINITNEGOTIATING);
		break;
	case WPA_PTK_PTKINITNEGOTIATING:
		if (sm->update_snonce)
			SM_ENTER(WPA_PTK, PTKCALCNEGOTIATING);
		else if (sm->EAPOLKeyReceived && !sm->EAPOLKeyRequest &&
			 sm->EAPOLKeyPairwise && sm->MICVerified)
			SM_ENTER(WPA_PTK, PTKINITDONE);
		else if (sm->TimeoutCtr >
			 conf->wpa_pairwise_update_count ||
			 (conf->wpa_disable_eapol_key_retries &&
			  sm->TimeoutCtr > 1)) {
			wpa_auth->dot11RSNA4WayHandshakeFailures++;
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_DEBUG,
					 "PTKINITNEGOTIATING: Retry limit %u reached",
					 conf->wpa_pairwise_update_count);
			sm->disconnect_reason =
				WLAN_REASON_4WAY_HANDSHAKE_TIMEOUT;
			SM_ENTER(WPA_PTK, DISCONNECT);
		} else if (sm->TimeoutEvt)
			SM_ENTER(WPA_PTK, PTKINITNEGOTIATING);
		break;
	case WPA_PTK_PTKINITDONE:
		break;
	}
}

SM_STATE(WPA_PTK_GROUP, IDLE)
{
	SM_ENTRY_MA(WPA_PTK_GROUP, IDLE, wpa_ptk_group);
	if (sm->Init) {
		/* Init flag is not cleared here, so avoid busy
		 * loop by claiming nothing changed. */
		sm->changed = false;
	}
	sm->GTimeoutCtr = 0;
}

SM_STATE(WPA_PTK_GROUP, REKEYNEGOTIATING)
{
	u8 rsc[WPA_KEY_RSC_LEN];
	struct wpa_group *gsm = sm->group;
	const u8 *kde = NULL;
	u8 *kde_buf = NULL, *pos, hdr[2];
	size_t kde_len = 0;
	u8 *gtk, stub_gtk[32];
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	bool is_mld = false;

#ifdef CONFIG_IEEE80211BE
	is_mld = sm->mld_assoc_link_id >= 0;
#endif /* CONFIG_IEEE80211BE */

	SM_ENTRY_MA(WPA_PTK_GROUP, REKEYNEGOTIATING, wpa_ptk_group);

	sm->GTimeoutCtr++;
	if (conf->wpa_disable_eapol_key_retries && sm->GTimeoutCtr > 1) {
		/* Do not allow retransmission of EAPOL-Key group msg 1/2 */
		return;
	}
	if (sm->GTimeoutCtr > conf->wpa_group_update_count) {
		/* No point in sending the EAPOL-Key - we will disconnect
		 * immediately following this. */
		return;
	}

	if (sm->wpa == WPA_VERSION_WPA)
		sm->PInitAKeys = false;
	sm->TimeoutEvt = false;
	/* Send EAPOL(1, 1, 1, !Pair, G, RSC, GNonce, MIC(PTK), GTK[GN]) */
	os_memset(rsc, 0, WPA_KEY_RSC_LEN);
	if (gsm->wpa_group_state == WPA_GROUP_SETKEYSDONE && !is_mld)
		wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN, rsc);

	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 1/2 msg of Group Key Handshake");

	gtk = gsm->GTK[gsm->GN - 1];
	if (conf->disable_gtk) {
		/*
		 * Provide unique random GTK to each STA to prevent use
		 * of GTK in the BSS.
		 */
		if (random_get_bytes(stub_gtk, gsm->GTK_len) < 0)
			return;
		gtk = stub_gtk;
	}

	if (sm->wpa == WPA_VERSION_WPA2 && !is_mld) {
		kde_len = 2 + RSN_SELECTOR_LEN + 2 + gsm->GTK_len +
			ieee80211w_kde_len(sm) + ocv_oci_len(sm);
		kde_buf = os_malloc(kde_len);
		if (!kde_buf)
			return;

		kde = pos = kde_buf;
		hdr[0] = gsm->GN & 0x03;
		hdr[1] = 0;
		pos = wpa_add_kde(pos, RSN_KEY_DATA_GROUPKEY, hdr, 2,
				  gtk, gsm->GTK_len);
		pos = ieee80211w_kde_add(sm, pos);
		if (ocv_oci_add(sm, &pos,
				conf->oci_freq_override_eapol_g1) < 0) {
			os_free(kde_buf);
			return;
		}
		kde_len = pos - kde;
#ifdef CONFIG_IEEE80211BE
	} else if (sm->wpa == WPA_VERSION_WPA2 && is_mld) {
		kde_len = wpa_auth_ml_group_kdes_len(sm, KDE_ALL_LINKS);
		if (kde_len) {
			kde_buf = os_malloc(kde_len);
			if (!kde_buf)
				return;

			kde = pos = kde_buf;
			pos = wpa_auth_ml_group_kdes(sm, pos, KDE_ALL_LINKS);
			kde_len = pos - kde_buf;
		}
#endif /* CONFIG_IEEE80211BE */
	} else {
		kde = gtk;
		kde_len = gsm->GTK_len;
	}

	wpa_send_eapol(sm->wpa_auth, sm,
		       WPA_KEY_INFO_SECURE |
		       (wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg) ?
			WPA_KEY_INFO_MIC : 0) |
		       WPA_KEY_INFO_ACK |
		       (!sm->Pair ? WPA_KEY_INFO_INSTALL : 0),
		       rsc, NULL, kde, kde_len, gsm->GN, 1);

	bin_clear_free(kde_buf, kde_len);
}

SM_STATE(WPA_PTK_GROUP, REKEYESTABLISHED)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
#ifdef CONFIG_OCV
	const u8 *key_data, *mic;
	struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	struct wpa_eapol_ie_parse kde;
	size_t mic_len;
	u16 key_data_length;
#endif /* CONFIG_OCV */

	SM_ENTRY_MA(WPA_PTK_GROUP, REKEYESTABLISHED, wpa_ptk_group);
	sm->EAPOLKeyReceived = false;

#ifdef CONFIG_OCV
	mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);

	/*
	 * Note: last_rx_eapol_key length fields have already been validated in
	 * wpa_receive().
	 */
	hdr = (struct ieee802_1x_hdr *) sm->last_rx_eapol_key;
	key = (struct wpa_eapol_key *) (hdr + 1);
	mic = (u8 *) (key + 1);
	key_data = mic + mic_len + 2;
	key_data_length = WPA_GET_BE16(mic + mic_len);
	if (key_data_length > sm->last_rx_eapol_key_len - sizeof(*hdr) -
	    sizeof(*key) - mic_len - 2)
		return;

	if (wpa_parse_kde_ies(key_data, key_data_length, &kde) < 0) {
		wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
				 "received EAPOL-Key group msg 2/2 with invalid Key Data contents");
		return;
	}

	if (wpa_auth_uses_ocv(sm)) {
		struct wpa_channel_info ci;
		int tx_chanwidth;
		int tx_seg1_idx;

		if (wpa_channel_info(wpa_auth, &ci) != 0) {
			wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_INFO,
					"Failed to get channel info to validate received OCI in EAPOL-Key group 2/2");
			return;
		}

		if (get_sta_tx_parameters(sm,
					  channel_width_to_int(ci.chanwidth),
					  ci.seg1_idx, &tx_chanwidth,
					  &tx_seg1_idx) < 0)
			return;

		if (ocv_verify_tx_params(kde.oci, kde.oci_len, &ci,
					 tx_chanwidth, tx_seg1_idx) !=
		    OCI_SUCCESS) {
			wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm),
					 LOGGER_INFO,
					 "OCV failed: %s", ocv_errorstr);
			if (wpa_auth->conf.msg_ctx)
				wpa_msg(wpa_auth->conf.msg_ctx, MSG_INFO,
					OCV_FAILURE "addr=" MACSTR
					" frame=eapol-key-g2 error=%s",
					MAC2STR(wpa_auth_get_spa(sm)),
					ocv_errorstr);
			return;
		}
	}
#endif /* CONFIG_OCV */

	if (sm->GUpdateStationKeys)
		wpa_gkeydone_sta(sm);
	sm->GTimeoutCtr = 0;
	/* FIX: MLME.SetProtection.Request(TA, Tx_Rx) */
	wpa_auth_vlogger(wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			 "group key handshake completed (%s)",
			 sm->wpa == WPA_VERSION_WPA ? "WPA" : "RSN");
	sm->has_GTK = true;
}

SM_STATE(WPA_PTK_GROUP, KEYERROR)
{
	SM_ENTRY_MA(WPA_PTK_GROUP, KEYERROR, wpa_ptk_group);
	if (sm->GUpdateStationKeys)
		wpa_gkeydone_sta(sm);
	if (sm->wpa_auth->conf.no_disconnect_on_group_keyerror &&
	    sm->wpa == WPA_VERSION_WPA2) {
		wpa_auth_vlogger(sm->wpa_auth, wpa_auth_get_spa(sm),
				 LOGGER_DEBUG,
				 "group key handshake failed after %u tries - allow STA to remain connected",
				 sm->wpa_auth->conf.wpa_group_update_count);
		return;
	}
	sm->Disconnect = true;
	sm->disconnect_reason = WLAN_REASON_GROUP_KEY_UPDATE_TIMEOUT;
	wpa_auth_vlogger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_INFO,
			 "group key handshake failed (%s) after %u tries",
			 sm->wpa == WPA_VERSION_WPA ? "WPA" : "RSN",
			 sm->wpa_auth->conf.wpa_group_update_count);
}

SM_STEP(WPA_PTK_GROUP)
{
	if (sm->Init || sm->PtkGroupInit) {
		SM_ENTER(WPA_PTK_GROUP, IDLE);
		sm->PtkGroupInit = false;
	} else switch (sm->wpa_ptk_group_state) {
	case WPA_PTK_GROUP_IDLE:
		if (sm->GUpdateStationKeys ||
		    (sm->wpa == WPA_VERSION_WPA && sm->PInitAKeys))
			SM_ENTER(WPA_PTK_GROUP, REKEYNEGOTIATING);
		break;
	case WPA_PTK_GROUP_REKEYNEGOTIATING:
		if (sm->EAPOLKeyReceived && !sm->EAPOLKeyRequest &&
		    !sm->EAPOLKeyPairwise && sm->MICVerified)
			SM_ENTER(WPA_PTK_GROUP, REKEYESTABLISHED);
		else if (sm->GTimeoutCtr >
			 sm->wpa_auth->conf.wpa_group_update_count ||
			 (sm->wpa_auth->conf.wpa_disable_eapol_key_retries &&
			  sm->GTimeoutCtr > 1))
			SM_ENTER(WPA_PTK_GROUP, KEYERROR);
		else if (sm->TimeoutEvt)
			SM_ENTER(WPA_PTK_GROUP, REKEYNEGOTIATING);
		break;
	case WPA_PTK_GROUP_KEYERROR:
		SM_ENTER(WPA_PTK_GROUP, IDLE);
		break;
	case WPA_PTK_GROUP_REKEYESTABLISHED:
		SM_ENTER(WPA_PTK_GROUP, IDLE);
		break;
	}
}

static int wpa_gtk_update(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group)
{
	struct wpa_auth_config *conf;
	int ret = 0;
	size_t len;
#ifdef CONFIG_DRIVER_BRCM
	struct hostapd_data *hapd;
	bool mfp_check = false;
	/* Save originating-link group before any tx_bss_auth redirect below.
	 * CIGTK is strictly per-link so must always be generated for this
	 * group, not the tx_bss group.
	 */
	struct wpa_group *link_group = group;
#endif /* CONFIG_DRIVER_BRCM */

#ifdef CONFIG_DRIVER_BRCM
	if (!wpa_auth || !group) {
		wpa_printf(MSG_ERROR, "wpa_gtk_update: NULL pointer (wpa_auth=%p, group=%p)",
			   wpa_auth, group);
		return -1;
	}

	if (group->GN < 1 || group->GN > 2 ||
	    group->GN_igtk < 4 || group->GN_igtk > 5 ||
	    group->GN_bigtk < 6 || group->GN_bigtk > 7 ||
	    group->GN_cigtk < 8 || group->GN_cigtk > 9) {
		wpa_printf(MSG_ERROR, "wpa_gtk_update: Invalid indices (GN=%d, GN_igtk=%d, GN_bigtk=%d, GN_cigtk=%d)",
			   group->GN, group->GN_igtk, group->GN_bigtk,
			   group->GN_cigtk);
		return -1;
	}

	if (group->GTK_len == 0 || group->GTK_len > WPA_GTK_MAX_LEN) {
		wpa_printf(MSG_ERROR, "wpa_gtk_update: Invalid GTK_len %u (possible memory corruption or UAF)",
			   (unsigned int)group->GTK_len);
		return -1;
	}

	hapd = wpa_auth->cb_ctx;
	if (!hapd) {
		wpa_printf(MSG_ERROR, "wpa_gtk_update: hapd (cb_ctx) is NULL");
		return -1;
	}
#endif
	conf = &wpa_auth->conf;
	os_memcpy(group->GNonce, group->Counter, WPA_NONCE_LEN);
	inc_byte_array(group->Counter, WPA_NONCE_LEN);
	if (wpa_gmk_to_gtk(group->GMK, "Group key expansion",
			   wpa_auth->addr, group->GNonce,
			   group->GTK[group->GN - 1], group->GTK_len) < 0)
		ret = -1;
	wpa_hexdump_key(MSG_DEBUG, "GTK",
			group->GTK[group->GN - 1], group->GTK_len);

	if (wpa_auth_pmf_enabled(conf)) {
		len = wpa_cipher_key_len(conf->group_mgmt_cipher);
		os_memcpy(group->GNonce, group->Counter, WPA_NONCE_LEN);
		inc_byte_array(group->Counter, WPA_NONCE_LEN);
		if (wpa_gmk_to_gtk(group->GMK, "IGTK key expansion",
				   wpa_auth->addr, group->GNonce,
				   group->IGTK[group->GN_igtk - 4], len) < 0)
			ret = -1;
		wpa_hexdump_key(MSG_DEBUG, "IGTK",
				group->IGTK[group->GN_igtk - 4], len);
	}

	if (!wpa_auth->non_tx_beacon_prot &&
	     !wpa_auth_pmf_enabled(conf))
		return ret;
	if (!conf->beacon_prot)
#ifdef CONFIG_DRIVER_BRCM
		goto cigtk_gen;
#else
		return ret;
#endif /* CONFIG_DRIVER_BRCM */

	if (wpa_auth->conf.tx_bss_auth) {
		group = wpa_auth->conf.tx_bss_auth->group;
		if (group->bigtk_set)
#ifdef CONFIG_DRIVER_BRCM
			goto cigtk_gen;
#else
			return ret;
#endif /* CONFIG_DRIVER_BRCM */
		wpa_printf(MSG_DEBUG, "Set up BIGTK for TX BSS");
	}

	len = wpa_cipher_key_len(conf->group_mgmt_cipher);
	os_memcpy(group->GNonce, group->Counter, WPA_NONCE_LEN);
	inc_byte_array(group->Counter, WPA_NONCE_LEN);
#ifdef CONFIG_DRIVER_BRCM
		if (!is_6ghz_freq(hapd->iface->freq) || (hostapd_mac_comp(hapd->own_addr,
			hapd->iface->bss[0]->own_addr) == 0)) {
#endif /* CONFIG_DRIVER_BRCM */
	if (wpa_gmk_to_gtk(group->GMK, "BIGTK key expansion",
			   wpa_auth->addr, group->GNonce,
			   group->BIGTK[group->GN_bigtk - 6], len) < 0)
		return -1;
#ifdef CONFIG_DRIVER_BRCM
		} else {
			/* For 6G virtual interface, BIGTK is same as that of primary */
			struct hostapd_data *primary_hapd = hapd->iface->bss[0];
			if (!primary_hapd || !primary_hapd->wpa_auth ||
			    !primary_hapd->wpa_auth->group) {
				wpa_printf(MSG_ERROR, "wpa_gtk_update: Invalid primary_hapd structure");
				ret = -1;
			} else {
				os_memcpy(group->BIGTK[group->GN_bigtk - 6],
					primary_hapd->wpa_auth->group->BIGTK[group->GN_bigtk - 6], len);
			}
		}
#endif /* CONFIG_DRIVER_BRCM */
	group->bigtk_set = true;
	wpa_hexdump_key(MSG_DEBUG, "BIGTK",
			group->BIGTK[group->GN_bigtk - 6], len);

#ifdef CONFIG_DRIVER_BRCM
cigtk_gen:
	/* CIGTK generation (CIP, Draft P802.11REVmf D1.2 clause 12.5.5).
	 * Reached directly via goto when beacon_prot is off or BIGTK is
	 * already installed, so CIGTK generation is independent of BIGTK.
	 * Uses link_group (saved before any tx_bss_auth redirect) because
	 * CIGTK is strictly per-link in MLO.
	 */
	if (!conf->scf)
		return ret;

	os_memcpy(link_group->GNonce, link_group->Counter, WPA_NONCE_LEN);
	inc_byte_array(link_group->Counter, WPA_NONCE_LEN);
	if (wpa_gmk_to_gtk(link_group->GMK, "CIGTK key expansion",
			   wpa_auth->addr, link_group->GNonce,
			   link_group->CIGTK[link_group->GN_cigtk - 8],
			   WPA_CIGTK_LEN) < 0) {
		wpa_printf(MSG_ERROR, "CIP: wpa_gtk_update: Failed to generate CIGTK");
		return -1;
	}
	link_group->cigtk_set = true;
	/* New CIGTK not yet pushed to driver; force re-install. */
	link_group->cigtk_configured = false;
	wpa_hexdump_key(MSG_DEBUG, "CIP: CIGTK",
			link_group->CIGTK[link_group->GN_cigtk - 8], WPA_CIGTK_LEN);
#endif /* CONFIG_DRIVER_BRCM */

	return ret;
}

static void wpa_group_gtk_init(struct wpa_authenticator *wpa_auth,
			       struct wpa_group *group)
{
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state GTK_INIT (VLAN-ID %d)",
		   group->vlan_id);
#ifdef  CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state GTK_INIT (CLASS-ID %d)",
		   group->class_id);
#endif /* CONFIG_DRIVER_BRCM_CLASSID */
	group->changed = false; /* GInit is not cleared here; avoid loop */
	group->wpa_group_state = WPA_GROUP_GTK_INIT;

	/* GTK[0..N] = 0 */
	os_memset(group->GTK, 0, sizeof(group->GTK));
	group->GN = 1;
	group->GM = 2;
	group->GN_igtk = 4;
	group->GM_igtk = 5;
	group->GN_bigtk = 6;
	group->GM_bigtk = 7;
#ifdef CONFIG_DRIVER_BRCM
	/* CIGTK uses the next free pair of internal key index slots, mirroring
	 * the IGTK (4/5) and BIGTK (6/7) layout. The over-the-air CIGTK Key ID
	 * is 1 bit (Key ID = GN_cigtk - 8 -> 0 or 1); see Figure 12-56 in
	 * Draft P802.11REVmf D1.2.
	 */
	group->GN_cigtk = 8;
	group->GM_cigtk = 9;
#endif /* CONFIG_DRIVER_BRCM */
	/* GTK[GN] = CalcGTK() */
	wpa_gtk_update(wpa_auth, group);
}

static int wpa_group_update_sta(struct wpa_state_machine *sm, void *ctx)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
	struct wpa_group *group = sm->group;
#ifdef CONFIG_IEEE80211BE
	int link_id;

	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		if (!sm->mld_links[link_id].valid)
			continue;
		if (sm->mld_links[link_id].wpa_auth &&
		    sm->mld_links[link_id].wpa_auth->group == ctx) {
			group = sm->mld_links[link_id].wpa_auth->group;
			wpa_auth = sm->mld_links[link_id].wpa_auth;
			break;
		}
	}
#endif /* CONFIG_IEEE80211BE */

	if (ctx && ctx != group)
		return 0;

#ifdef CONFIG_IEEE80211BE
	/* For ML STA, run rekey on the association link and send G1 with keys
	 * for all links. This is based on assumption that MLD level
	 * Authenticator updates group keys on all affiliated links in one shot
	 * and not independently or concurrently for separate links. */
	if (sm->mld_assoc_link_id >= 0 &&
	    sm->mld_assoc_link_id != wpa_auth->link_id)
		return 0;
#endif /* CONFIG_IEEE80211BE */

	if (sm->wpa_ptk_state != WPA_PTK_PTKINITDONE) {
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_DEBUG,
				"Not in PTKINITDONE; skip Group Key update");
		sm->GUpdateStationKeys = false;
		return 0;
	}
	if (sm->GUpdateStationKeys) {
		/*
		 * This should not really happen, so add a debug log entry.
		 * Since we clear the GKeyDoneStations before the loop, the
		 * station needs to be counted here anyway.
		 */
		wpa_auth_logger(wpa_auth, wpa_auth_get_spa(sm),
				LOGGER_DEBUG,
				"GUpdateStationKeys was already set when marking station for GTK rekeying");
	}

	/* Do not rekey GTK/IGTK when STA is in WNM-Sleep Mode */
	if (sm->is_wnmsleep)
		return 0;

	sm->group->GKeyDoneStations++;
#ifdef CONFIG_IEEE80211BE
	for_each_sm_auth(sm, link_id)
		sm->mld_links[link_id].wpa_auth->group->GKeyDoneStations++;
#endif /* CONFIG_IEEE80211BE */

	sm->GUpdateStationKeys = true;

	wpa_sm_step(sm);
	return 0;
}

#ifdef CONFIG_WNM_AP
/* update GTK when exiting WNM-Sleep Mode */
void wpa_wnmsleep_rekey_gtk(struct wpa_state_machine *sm)
{
	if (!sm || sm->is_wnmsleep)
		return;

	wpa_group_update_sta(sm, NULL);
}

void wpa_set_wnmsleep(struct wpa_state_machine *sm, int flag)
{
	if (sm)
		sm->is_wnmsleep = !!flag;
}

int wpa_wnmsleep_gtk_subelem(struct wpa_state_machine *sm, u8 *pos)
{
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	struct wpa_group *gsm = sm->group;
	u8 *start = pos;

	/*
	 * GTK subelement:
	 * Sub-elem ID[1] | Length[1] | Key Info[2] | Key Length[1] | RSC[8] |
	 * Key[5..32]
	 */
	*pos++ = WNM_SLEEP_SUBELEM_GTK;
	*pos++ = 11 + gsm->GTK_len;
	/* Key ID in B0-B1 of Key Info */
	WPA_PUT_LE16(pos, gsm->GN & 0x03);
	pos += 2;
	*pos++ = gsm->GTK_len;
	if (wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN, pos) != 0)
		return 0;
	pos += 8;
	os_memcpy(pos, gsm->GTK[gsm->GN - 1], gsm->GTK_len);
	if (conf->disable_gtk) {
		/*
		 * Provide unique random GTK to each STA to prevent use
		 * of GTK in the BSS.
		 */
		if (random_get_bytes(pos, gsm->GTK_len) < 0)
			return 0;
	}
	pos += gsm->GTK_len;

	wpa_printf(MSG_DEBUG, "WNM: GTK Key ID %u in WNM-Sleep Mode exit",
		   gsm->GN);
	wpa_hexdump_key(MSG_DEBUG, "WNM: GTK in WNM-Sleep Mode exit",
			gsm->GTK[gsm->GN - 1], gsm->GTK_len);

	return pos - start;
}

int wpa_wnmsleep_igtk_subelem(struct wpa_state_machine *sm, u8 *pos)
{
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	struct wpa_group *gsm = sm->group;
	u8 *start = pos;
	size_t len = wpa_cipher_key_len(sm->wpa_auth->conf.group_mgmt_cipher);

	/*
	 * IGTK subelement:
	 * Sub-elem ID[1] | Length[1] | KeyID[2] | PN[6] | Key[16]
	 */
	*pos++ = WNM_SLEEP_SUBELEM_IGTK;
	*pos++ = 2 + 6 + len;
	WPA_PUT_LE16(pos, gsm->GN_igtk);
	pos += 2;
	if (wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN_igtk, pos) != 0)
		return 0;
	pos += 6;

	os_memcpy(pos, gsm->IGTK[gsm->GN_igtk - 4], len);
	if (conf->disable_gtk) {
		/*
		 * Provide unique random IGTK to each STA to prevent use
		 * of IGTK in the BSS.
		 */
		if (random_get_bytes(pos, len) < 0)
			return 0;
	}
	pos += len;

	wpa_printf(MSG_DEBUG, "WNM: IGTK Key ID %u in WNM-Sleep Mode exit",
		   gsm->GN_igtk);
	wpa_hexdump_key(MSG_DEBUG, "WNM: IGTK in WNM-Sleep Mode exit",
			gsm->IGTK[gsm->GN_igtk - 4], len);

	return pos - start;
}

int wpa_wnmsleep_bigtk_subelem(struct wpa_state_machine *sm, u8 *pos)
{
	struct wpa_authenticator *wpa_auth = sm->wpa_auth;
	struct wpa_group *gsm = wpa_auth->group;
	u8 *start = pos;
	size_t len = wpa_cipher_key_len(wpa_auth->conf.group_mgmt_cipher);

	/*
	 * BIGTK subelement:
	 * Sub-elem ID[1] | Length[1] | KeyID[2] | PN[6] | Key[16]
	 */
	*pos++ = WNM_SLEEP_SUBELEM_BIGTK;
	*pos++ = 2 + 6 + len;
	WPA_PUT_LE16(pos, gsm->GN_bigtk);
	pos += 2;
	if (wpa_auth_get_seqnum(wpa_auth, NULL, gsm->GN_bigtk, pos) != 0)
		return 0;
	pos += 6;

	os_memcpy(pos, gsm->BIGTK[gsm->GN_bigtk - 6], len);
	pos += len;

	wpa_printf(MSG_DEBUG, "WNM: BIGTK Key ID %u in WNM-Sleep Mode exit",
		   gsm->GN_bigtk);
	wpa_hexdump_key(MSG_DEBUG, "WNM: BIGTK in WNM-Sleep Mode exit",
			gsm->BIGTK[gsm->GN_bigtk - 6], len);

	return pos - start;
}

#endif /* CONFIG_WNM_AP */

static void wpa_group_update_gtk(struct wpa_authenticator *wpa_auth,
				 struct wpa_group *group)
{
	int tmp;

	tmp = group->GM;
	group->GM = group->GN;
	group->GN = tmp;
	tmp = group->GM_igtk;
	group->GM_igtk = group->GN_igtk;
	group->GN_igtk = tmp;
	tmp = group->GM_bigtk;
	group->GM_bigtk = group->GN_bigtk;
	group->GN_bigtk = tmp;
#ifdef CONFIG_DRIVER_BRCM
	/* Swap CIGTK key index slots on rekey so that the next wpa_gtk_update()
	 * writes the new CIGTK into what is currently the "M" slot, with the old
	 * key staying live in the "N" slot until the supplicants have been re-keyed.
	 */
	tmp = group->GM_cigtk;
	group->GM_cigtk = group->GN_cigtk;
	group->GN_cigtk = tmp;
#endif /* CONFIG_DRIVER_BRCM */
	/* "GKeyDoneStations = GNoStations" is done in more robust way by
	 * counting the STAs that are marked with GUpdateStationKeys instead of
	 * including all STAs that could be in not-yet-completed state. */
	wpa_gtk_update(wpa_auth, group);
}

static void wpa_group_setkeys(struct wpa_authenticator *wpa_auth,
			      struct wpa_group *group)
{
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state SETKEYS (VLAN-ID %d)",
		   group->vlan_id);
#ifdef  CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state SETKEYS (CLASS-ID %d)",
		   group->class_id);
#endif /* CONFIG_DRIVER_BRCM_CLASSID */
	group->changed = true;
	group->wpa_group_state = WPA_GROUP_SETKEYS;
	group->GTKReKey = false;

#ifdef CONFIG_IEEE80211BE
	if (wpa_auth->is_ml)
		goto skip_update;
#endif /* CONFIG_IEEE80211BE */

	wpa_group_update_gtk(wpa_auth, group);

	if (group->GKeyDoneStations) {
		wpa_printf(MSG_DEBUG,
			   "wpa_group_setkeys: Unexpected GKeyDoneStations=%d when starting new GTK rekey",
			   group->GKeyDoneStations);
		group->GKeyDoneStations = 0;
	}

#ifdef CONFIG_IEEE80211BE
skip_update:
#endif /* CONFIG_IEEE80211BE */
	wpa_auth_for_each_sta(wpa_auth, wpa_group_update_sta, group);
	wpa_printf(MSG_DEBUG, "wpa_group_setkeys: GKeyDoneStations=%d",
		   group->GKeyDoneStations);
}

static int wpa_group_config_group_keys(struct wpa_authenticator *wpa_auth,
				       struct wpa_group *group)
{
	struct wpa_auth_config *conf = &wpa_auth->conf;
	int ret = 0;
#ifdef CONFIG_DRIVER_BRCM
	/* CIGTK is per-link, unlike BIGTK; save before any tx_bss_auth redirect. */
	struct wpa_authenticator *link_wpa_auth = wpa_auth;
	struct wpa_group *link_group = group;
#endif /* CONFIG_DRIVER_BRCM */
#ifdef  CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG, "wpa_group_config_group_keys: vlan_id=%d class_id=%d",
		   group->vlan_id,group->class_id);

	if (group->class_id != 0) {

	    if (wpa_auth_set_key(wpa_auth, group->class_id,
			     wpa_cipher_to_alg(conf->wpa_group),
			     broadcast_ether_addr, group->GN,
			     group->GTK[group->GN - 1], group->GTK_len,
			     KEY_FLAG_GROUP_TX_DEFAULT) < 0)
			ret = -1;

	} else
#endif  /* CONFIG_DRIVER_BRCM_CLASSID */
	if (wpa_auth_set_key(wpa_auth, group->vlan_id,
			     wpa_cipher_to_alg(conf->wpa_group),
			     broadcast_ether_addr, group->GN,
			     group->GTK[group->GN - 1], group->GTK_len,
			     KEY_FLAG_GROUP_TX_DEFAULT) < 0)
		ret = -1;

	if (wpa_auth_pmf_enabled(conf)) {
		enum wpa_alg alg;
		size_t len;

		alg = wpa_cipher_to_alg(conf->group_mgmt_cipher);
		len = wpa_cipher_key_len(conf->group_mgmt_cipher);

		if (ret == 0 &&
		    wpa_auth_set_key(wpa_auth, group->vlan_id, alg,
				     broadcast_ether_addr, group->GN_igtk,
				     group->IGTK[group->GN_igtk - 4], len,
				     KEY_FLAG_GROUP_TX_DEFAULT) < 0)
			ret = -1;

		if (ret || !conf->beacon_prot)
#ifdef CONFIG_DRIVER_BRCM
			goto cigtk_install;
#else
			return ret;
#endif /* CONFIG_DRIVER_BRCM */
		if (wpa_auth->conf.tx_bss_auth) {
			wpa_auth = wpa_auth->conf.tx_bss_auth;
			group = wpa_auth->group;
			if (!group->bigtk_set || group->bigtk_configured)
#ifdef CONFIG_DRIVER_BRCM
				goto cigtk_install;
#else
				return ret;
#endif /* CONFIG_DRIVER_BRCM */
		}
		if (wpa_auth_set_key(wpa_auth, group->vlan_id, alg,
				     broadcast_ether_addr, group->GN_bigtk,
				     group->BIGTK[group->GN_bigtk - 6], len,
				     KEY_FLAG_GROUP_TX_DEFAULT) < 0)
			ret = -1;
		else
			group->bigtk_configured = true;
	}

#ifdef CONFIG_DRIVER_BRCM
cigtk_install:
	/* CIGTK install (CIP, Draft P802.11REVmf D1.2 12.5.5). Always uses
	 * link_wpa_auth/link_group, not any tx_bss_auth redirect above.
	 * Cipher/length are fixed by spec (GMAC-256), not conf->group_mgmt_cipher.
	 */
	if (ret || !wpa_auth_pmf_enabled(conf) || !conf->scf ||
	    !link_group->cigtk_set || link_group->cigtk_configured)
		return ret;

	if (wpa_auth_set_key(link_wpa_auth, link_group->vlan_id,
			     WPA_ALG_BIP_GMAC_256, broadcast_ether_addr,
			     link_group->GN_cigtk,
			     link_group->CIGTK[link_group->GN_cigtk - 8],
			     WPA_CIGTK_LEN, KEY_FLAG_GROUP_TX_DEFAULT) < 0) {
		wpa_printf(MSG_ERROR, "CIP: Failed to install CIGTK to driver");
		ret = -1;
	} else {
		link_group->cigtk_configured = true;
	}
#endif /* CONFIG_DRIVER_BRCM */

	return ret;
}

static int wpa_group_disconnect_cb(struct wpa_state_machine *sm, void *ctx)
{
	if (sm->group == ctx) {
		wpa_printf(MSG_DEBUG, "WPA: Mark STA " MACSTR
			   " for disconnection due to fatal failure",
			   MAC2STR(wpa_auth_get_spa(sm)));
		sm->Disconnect = true;
	}

	return 0;
}

static void wpa_group_fatal_failure(struct wpa_authenticator *wpa_auth,
				    struct wpa_group *group)
{
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state FATAL_FAILURE");
	group->changed = true;
	group->wpa_group_state = WPA_GROUP_FATAL_FAILURE;
	wpa_auth_for_each_sta(wpa_auth, wpa_group_disconnect_cb, group);
}

static int wpa_group_setkeysdone(struct wpa_authenticator *wpa_auth,
				 struct wpa_group *group)
{
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state SETKEYSDONE (VLAN-ID %d)",
		   group->vlan_id);
#ifdef CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine entering state SETKEYSDONE (CALSS-ID %d)",
		   group->class_id);
#endif /* CONFIG_DRIVER_BRCM_CLASSID */

	group->changed = true;
	group->wpa_group_state = WPA_GROUP_SETKEYSDONE;

#ifdef CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG,
		   "WPA: group state machine set GTK (CLASS-ID %d)",
		   group->class_id);
	wpa_hexdump_key(MSG_DEBUG, "GTK",
			group->GTK[group->GN - 1], group->GTK_len);
#endif /* CONFIG_DRIVER_BRCM_CLASSID */
	if (wpa_group_config_group_keys(wpa_auth, group) < 0) {
		wpa_group_fatal_failure(wpa_auth, group);
		return -1;
	}

	return 0;
}

static void wpa_group_sm_step(struct wpa_authenticator *wpa_auth,
			      struct wpa_group *group)
{
	if (group->GInit) {
		wpa_group_gtk_init(wpa_auth, group);
	} else if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE) {
		/* Do not allow group operations */
	} else if (group->wpa_group_state == WPA_GROUP_GTK_INIT &&
		   group->GTKAuthenticator) {
		wpa_group_setkeysdone(wpa_auth, group);
	} else if (group->wpa_group_state == WPA_GROUP_SETKEYSDONE &&
		   group->GTKReKey) {
		wpa_group_setkeys(wpa_auth, group);
	} else if (group->wpa_group_state == WPA_GROUP_SETKEYS) {
		if (group->GKeyDoneStations == 0)
			wpa_group_setkeysdone(wpa_auth, group);
		else if (group->GTKReKey)
			wpa_group_setkeys(wpa_auth, group);
	}
}

static void wpa_clear_changed(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	int link_id;
#endif /* CONFIG_IEEE80211BE */

	sm->changed = false;
	sm->wpa_auth->group->changed = false;

#ifdef CONFIG_IEEE80211BE
	for_each_sm_auth(sm, link_id)
		sm->mld_links[link_id].wpa_auth->group->changed = false;
#endif /* CONFIG_IEEE80211BE */
}

static void wpa_group_sm_step_links(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	int link_id;
#endif /* CONFIG_IEEE80211BE */

	if (!sm || !sm->wpa_auth)
		return;
	wpa_group_sm_step(sm->wpa_auth, sm->wpa_auth->group);

#ifdef CONFIG_IEEE80211BE
	for_each_sm_auth(sm, link_id) {
		wpa_group_sm_step(sm->mld_links[link_id].wpa_auth,
				  sm->mld_links[link_id].wpa_auth->group);
	}
#endif /* CONFIG_IEEE80211BE */
}

static bool wpa_group_sm_changed(struct wpa_state_machine *sm)
{
#ifdef CONFIG_IEEE80211BE
	int link_id;
#endif /* CONFIG_IEEE80211BE */
	bool changed;

	if (!sm || !sm->wpa_auth)
		return false;
	changed = sm->wpa_auth->group->changed;

#ifdef CONFIG_IEEE80211BE
	for_each_sm_auth(sm, link_id)
		changed |= sm->mld_links[link_id].wpa_auth->group->changed;
#endif /* CONFIG_IEEE80211BE */

	return changed;
}

static int wpa_sm_step(struct wpa_state_machine *sm)
{
	if (!sm)
		return 0;

	if (sm->in_step_loop) {
		/* This should not happen, but if it does, make sure we do not
		 * end up freeing the state machine too early by exiting the
		 * recursive call. */
		wpa_printf(MSG_ERROR, "WPA: wpa_sm_step() called recursively");
		return 0;
	}

	sm->in_step_loop = 1;
	do {
		if (sm->pending_deinit)
			break;

		wpa_clear_changed(sm);

		SM_STEP_RUN(WPA_PTK);
		if (sm->pending_deinit)
			break;
		SM_STEP_RUN(WPA_PTK_GROUP);
		if (sm->pending_deinit)
			break;
		wpa_group_sm_step_links(sm);
	} while (sm->changed || wpa_group_sm_changed(sm));
	sm->in_step_loop = 0;

	if (sm->pending_deinit) {
		wpa_printf(MSG_DEBUG,
			   "WPA: Completing pending STA state machine deinit for "
			   MACSTR, MAC2STR(wpa_auth_get_spa(sm)));
		wpa_free_sta_sm(sm);
		return 1;
	}
	return 0;
}

static void wpa_sm_call_step(void *eloop_ctx, void *timeout_ctx)
{
	struct wpa_state_machine *sm = eloop_ctx;
	wpa_sm_step(sm);
}

void wpa_auth_sm_notify(struct wpa_state_machine *sm)
{
	if (!sm)
		return;
	eloop_register_timeout(0, 0, wpa_sm_call_step, sm, NULL);
}

void wpa_gtk_rekey(struct wpa_authenticator *wpa_auth)
{
	int tmp, i;
	struct wpa_group *group;

	if (!wpa_auth)
		return;

	group = wpa_auth->group;

	for (i = 0; i < 2; i++) {
		tmp = group->GM;
		group->GM = group->GN;
		group->GN = tmp;
		tmp = group->GM_igtk;
		group->GM_igtk = group->GN_igtk;
		group->GN_igtk = tmp;
		if (!wpa_auth->conf.tx_bss_auth) {
			tmp = group->GM_bigtk;
			group->GM_bigtk = group->GN_bigtk;
			group->GN_bigtk = tmp;
		}
#ifdef CONFIG_DRIVER_BRCM
		/* CIGTK is per-link, so always swap (unlike BIGTK above). */
		tmp = group->GM_cigtk;
		group->GM_cigtk = group->GN_cigtk;
		group->GN_cigtk = tmp;
#endif /* CONFIG_DRIVER_BRCM */
		wpa_gtk_update(wpa_auth, group);
		wpa_group_config_group_keys(wpa_auth, group);
	}
}

static const char * wpa_bool_txt(int val)
{
	return val ? "TRUE" : "FALSE";
}

#define RSN_SUITE "%02x-%02x-%02x-%d"
#define RSN_SUITE_ARG(s) \
((s) >> 24) & 0xff, ((s) >> 16) & 0xff, ((s) >> 8) & 0xff, (s) & 0xff

int wpa_get_mib(struct wpa_authenticator *wpa_auth, char *buf, size_t buflen)
{
	struct wpa_auth_config *conf;
	int len = 0, ret;
	char pmkid_txt[PMKID_LEN * 2 + 1];
#ifdef CONFIG_RSN_PREAUTH
	const int preauth = 1;
#else /* CONFIG_RSN_PREAUTH */
	const int preauth = 0;
#endif /* CONFIG_RSN_PREAUTH */

	if (!wpa_auth)
		return len;
	conf = &wpa_auth->conf;

	ret = os_snprintf(buf + len, buflen - len,
			  "dot11RSNAOptionImplemented=TRUE\n"
			  "dot11RSNAPreauthenticationImplemented=%s\n"
			  "dot11RSNAEnabled=%s\n"
			  "dot11RSNAPreauthenticationEnabled=%s\n",
			  wpa_bool_txt(preauth),
			  wpa_bool_txt(conf->wpa & WPA_PROTO_RSN),
			  wpa_bool_txt(conf->rsn_preauth));
	if (os_snprintf_error(buflen - len, ret))
		return len;
	len += ret;

	wpa_snprintf_hex(pmkid_txt, sizeof(pmkid_txt),
			 wpa_auth->dot11RSNAPMKIDUsed, PMKID_LEN);

	ret = os_snprintf(
		buf + len, buflen - len,
		"dot11RSNAConfigVersion=%u\n"
		"dot11RSNAConfigPairwiseKeysSupported=9999\n"
		/* FIX: dot11RSNAConfigGroupCipher */
		/* FIX: dot11RSNAConfigGroupRekeyMethod */
		/* FIX: dot11RSNAConfigGroupRekeyTime */
		/* FIX: dot11RSNAConfigGroupRekeyPackets */
		"dot11RSNAConfigGroupRekeyStrict=%u\n"
		"dot11RSNAConfigGroupUpdateCount=%u\n"
		"dot11RSNAConfigPairwiseUpdateCount=%u\n"
		"dot11RSNAConfigGroupCipherSize=%u\n"
		"dot11RSNAConfigPMKLifetime=%u\n"
		"dot11RSNAConfigPMKReauthThreshold=%u\n"
		"dot11RSNAConfigNumberOfPTKSAReplayCounters=0\n"
		"dot11RSNAConfigSATimeout=%u\n"
		"dot11RSNAAuthenticationSuiteSelected=" RSN_SUITE "\n"
		"dot11RSNAPairwiseCipherSelected=" RSN_SUITE "\n"
		"dot11RSNAGroupCipherSelected=" RSN_SUITE "\n"
		"dot11RSNAPMKIDUsed=%s\n"
		"dot11RSNAAuthenticationSuiteRequested=" RSN_SUITE "\n"
		"dot11RSNAPairwiseCipherRequested=" RSN_SUITE "\n"
		"dot11RSNAGroupCipherRequested=" RSN_SUITE "\n"
		"dot11RSNATKIPCounterMeasuresInvoked=%u\n"
		"dot11RSNA4WayHandshakeFailures=%u\n"
		"dot11RSNAConfigNumberOfGTKSAReplayCounters=0\n",
		RSN_VERSION,
		!!conf->wpa_strict_rekey,
		conf->wpa_group_update_count,
		conf->wpa_pairwise_update_count,
		wpa_cipher_key_len(conf->wpa_group) * 8,
#ifdef CONFIG_DRIVER_BRCM_RDKB_PMK_LIFETIME
		conf->dot11RSNAConfigPMKLifetime,
#else /* CONFIG_DRIVER_BRCM_RDKB_PMK_LIFETIME */
		dot11RSNAConfigPMKLifetime,
#endif /* CONFIG_DRIVER_BRCM_RDKB_PMK_LIFETIME */
		dot11RSNAConfigPMKReauthThreshold,
		dot11RSNAConfigSATimeout,
		RSN_SUITE_ARG(wpa_auth->dot11RSNAAuthenticationSuiteSelected),
		RSN_SUITE_ARG(wpa_auth->dot11RSNAPairwiseCipherSelected),
		RSN_SUITE_ARG(wpa_auth->dot11RSNAGroupCipherSelected),
		pmkid_txt,
		RSN_SUITE_ARG(wpa_auth->dot11RSNAAuthenticationSuiteRequested),
		RSN_SUITE_ARG(wpa_auth->dot11RSNAPairwiseCipherRequested),
		RSN_SUITE_ARG(wpa_auth->dot11RSNAGroupCipherRequested),
		wpa_auth->dot11RSNATKIPCounterMeasuresInvoked,
		wpa_auth->dot11RSNA4WayHandshakeFailures);
	if (os_snprintf_error(buflen - len, ret))
		return len;
	len += ret;

	/* TODO: dot11RSNAConfigPairwiseCiphersTable */
	/* TODO: dot11RSNAConfigAuthenticationSuitesTable */

	/* Private MIB */
	ret = os_snprintf(buf + len, buflen - len, "hostapdWPAGroupState=%d\n",
			  wpa_auth->group->wpa_group_state);
	if (os_snprintf_error(buflen - len, ret))
		return len;
	len += ret;

	return len;
}

int wpa_get_mib_sta(struct wpa_state_machine *sm, char *buf, size_t buflen)
{
	int len = 0, ret;
	u32 pairwise = 0;

	if (!sm)
		return 0;

	/* TODO: FF-FF-FF-FF-FF-FF entry for broadcast/multicast stats */

	/* dot11RSNAStatsEntry */

	pairwise = wpa_cipher_to_suite(sm->wpa == WPA_VERSION_WPA2 ?
				       WPA_PROTO_RSN : WPA_PROTO_WPA,
				       sm->pairwise);
	if (pairwise == 0)
		return 0;

	ret = os_snprintf(
		buf + len, buflen - len,
		/* TODO: dot11RSNAStatsIndex */
		"dot11RSNAStatsSTAAddress=" MACSTR "\n"
		"dot11RSNAStatsVersion=1\n"
		"dot11RSNAStatsSelectedPairwiseCipher=" RSN_SUITE "\n"
		/* TODO: dot11RSNAStatsTKIPICVErrors */
		"dot11RSNAStatsTKIPLocalMICFailures=%u\n"
		"dot11RSNAStatsTKIPRemoteMICFailures=%u\n"
		/* TODO: dot11RSNAStatsCCMPReplays */
		/* TODO: dot11RSNAStatsCCMPDecryptErrors */
		/* TODO: dot11RSNAStatsTKIPReplays */,
		MAC2STR(sm->addr),
		RSN_SUITE_ARG(pairwise),
		sm->dot11RSNAStatsTKIPLocalMICFailures,
		sm->dot11RSNAStatsTKIPRemoteMICFailures);
	if (os_snprintf_error(buflen - len, ret))
		return len;
	len += ret;

	/* Private MIB */
	ret = os_snprintf(buf + len, buflen - len,
			  "wpa=%d\n"
			  "AKMSuiteSelector=" RSN_SUITE "\n"
			  "hostapdWPAPTKState=%d\n"
			  "hostapdWPAPTKGroupState=%d\n"
			  "hostapdMFPR=%d\n",
			  sm->wpa,
			  RSN_SUITE_ARG(wpa_akm_to_suite(sm->wpa_key_mgmt)),
			  sm->wpa_ptk_state,
			  sm->wpa_ptk_group_state,
			  sm->mfpr);
	if (os_snprintf_error(buflen - len, ret))
		return len;
	len += ret;

	return len;
}

void wpa_auth_countermeasures_start(struct wpa_authenticator *wpa_auth)
{
	if (wpa_auth)
		wpa_auth->dot11RSNATKIPCounterMeasuresInvoked++;
}

int wpa_auth_pairwise_set(struct wpa_state_machine *sm)
{
	return sm && sm->pairwise_set;
}

int wpa_auth_get_pairwise(struct wpa_state_machine *sm)
{
	return sm->pairwise;
}

const u8 * wpa_auth_get_pmk(struct wpa_state_machine *sm, int *len)
{
	if (!sm)
		return NULL;
	*len = sm->pmk_len;
	return sm->PMK;
}

const u8 * wpa_auth_get_dpp_pkhash(struct wpa_state_machine *sm)
{
	if (!sm || !sm->pmksa)
		return NULL;
	return sm->pmksa->dpp_pkhash;
}

int wpa_auth_sta_key_mgmt(struct wpa_state_machine *sm)
{
	if (!sm)
		return -1;
	return sm->wpa_key_mgmt;
}

int wpa_auth_sta_wpa_version(struct wpa_state_machine *sm)
{
	if (!sm)
		return 0;
	return sm->wpa;
}

int wpa_auth_sta_ft_tk_already_set(struct wpa_state_machine *sm)
{
	if (!sm || !wpa_key_mgmt_ft(sm->wpa_key_mgmt))
		return 0;
	return sm->tk_already_set;
}

int wpa_auth_sta_fils_tk_already_set(struct wpa_state_machine *sm)
{
	if (!sm || !wpa_key_mgmt_fils(sm->wpa_key_mgmt))
		return 0;
	return sm->tk_already_set;
}

int wpa_auth_sta_clear_pmksa(struct wpa_state_machine *sm,
			     struct rsn_pmksa_cache_entry *entry)
{
	if (!sm || sm->pmksa != entry)
		return -1;
	sm->pmksa = NULL;
	return 0;
}

struct rsn_pmksa_cache_entry *
wpa_auth_sta_get_pmksa(struct wpa_state_machine *sm)
{
	return sm ? sm->pmksa : NULL;
}

void wpa_auth_sta_local_mic_failure_report(struct wpa_state_machine *sm)
{
	if (sm)
		sm->dot11RSNAStatsTKIPLocalMICFailures++;
}

const u8 * wpa_auth_get_wpa_ie(struct wpa_authenticator *wpa_auth, size_t *len)
{
	if (!wpa_auth)
		return NULL;
	*len = wpa_auth->wpa_ie_len;
	return wpa_auth->wpa_ie;
}

int wpa_auth_pmksa_add(struct wpa_state_machine *sm, const u8 *pmk,
		       unsigned int pmk_len,
		       int session_timeout, struct eapol_state_machine *eapol)
{
	if (!sm || sm->wpa != WPA_VERSION_WPA2 ||
	    sm->wpa_auth->conf.disable_pmksa_caching)
		return -1;

#ifdef CONFIG_IEEE80211R_AP
	if (pmk_len >= 2 * PMK_LEN && wpa_key_mgmt_ft(sm->wpa_key_mgmt) &&
	    wpa_key_mgmt_wpa_ieee8021x(sm->wpa_key_mgmt) &&
	    !wpa_key_mgmt_sha384(sm->wpa_key_mgmt)) {
		/* Cache MPMK/XXKey instead of initial part from MSK */
		pmk = pmk + PMK_LEN;
		pmk_len = PMK_LEN;
	} else
#endif /* CONFIG_IEEE80211R_AP */
	if (wpa_key_mgmt_sha384(sm->wpa_key_mgmt)) {
		if (pmk_len > PMK_LEN_SUITE_B_192)
			pmk_len = PMK_LEN_SUITE_B_192;
	} else if (pmk_len > PMK_LEN) {
		pmk_len = PMK_LEN;
	}

	wpa_hexdump_key(MSG_DEBUG, "RSN: Cache PMK", pmk, pmk_len);
	if (pmksa_cache_auth_add(sm->wpa_auth->pmksa, pmk, pmk_len, NULL,
				 sm->PTK.kck, sm->PTK.kck_len,
				 wpa_auth_get_aa(sm),
				 wpa_auth_get_spa(sm), session_timeout,
				 eapol, sm->wpa_key_mgmt))
		return 0;

	return -1;
}

int wpa_auth_pmksa_add_preauth(struct wpa_authenticator *wpa_auth,
			       const u8 *pmk, size_t len, const u8 *sta_addr,
			       int session_timeout,
			       struct eapol_state_machine *eapol)
{
	if (!wpa_auth)
		return -1;

	wpa_hexdump_key(MSG_DEBUG, "RSN: Cache PMK from preauth", pmk, len);
	if (pmksa_cache_auth_add(wpa_auth->pmksa, pmk, len, NULL,
				 NULL, 0,
				 wpa_auth->addr,
				 sta_addr, session_timeout, eapol,
				 WPA_KEY_MGMT_IEEE8021X))
		return 0;

	return -1;
}

int wpa_auth_pmksa_add_sae(struct wpa_authenticator *wpa_auth, const u8 *addr,
			   const u8 *pmk, size_t pmk_len, const u8 *pmkid,
			   int akmp, bool is_ml, int vlan_id)
{
	struct rsn_pmksa_cache *pmksa = wpa_auth->pmksa;
	struct rsn_pmksa_cache_entry *entry;
	const u8 *aa = wpa_auth->addr;

	if (wpa_auth->conf.disable_pmksa_caching)
		return -1;

	wpa_hexdump_key(MSG_DEBUG, "RSN: Cache PMK from SAE", pmk, pmk_len);
	if (!akmp)
		akmp = WPA_KEY_MGMT_SAE;

#ifdef CONFIG_IEEE80211BE
	if (is_ml) {
		pmksa = wpa_auth->ml_pmksa;
		aa = wpa_auth->mld_addr;
	}
#endif /* CONFIG_IEEE80211BE */

	entry = pmksa_cache_auth_add(pmksa, pmk, pmk_len, pmkid, NULL, 0,
				     aa, addr, 0, NULL, akmp);
	if (!entry)
		return -1;

	entry->sae_vlan_id = vlan_id;

	return 0;
}

void wpa_auth_add_sae_pmkid(struct wpa_state_machine *sm, const u8 *pmkid)
{
	os_memcpy(sm->pmkid, pmkid, PMKID_LEN);
	sm->pmkid_set = 1;
}

int wpa_auth_pmksa_add2(struct wpa_authenticator *wpa_auth, const u8 *addr,
			const u8 *pmk, size_t pmk_len, const u8 *pmkid,
			int session_timeout, int akmp, const u8 *dpp_pkhash,
			bool is_ml)
{
	struct rsn_pmksa_cache *pmksa;
	const u8 *aa;
	struct rsn_pmksa_cache_entry *entry;

	if (!wpa_auth || wpa_auth->conf.disable_pmksa_caching)
		return -1;

	wpa_hexdump_key(MSG_DEBUG, "RSN: Cache PMK (3)", pmk, PMK_LEN);
	pmksa = wpa_auth->pmksa;
	aa = wpa_auth->addr;
#ifdef CONFIG_IEEE80211BE
	if (is_ml) {
		pmksa = wpa_auth->ml_pmksa;
		aa = wpa_auth->mld_addr;
	}
#endif /* CONFIG_IEEE80211BE */
	entry = pmksa_cache_auth_add(pmksa, pmk, pmk_len, pmkid, NULL, 0, aa,
				     addr, session_timeout, NULL, akmp);
	if (!entry)
		return -1;

	if (dpp_pkhash)
		entry->dpp_pkhash = os_memdup(dpp_pkhash, SHA256_MAC_LEN);

	return 0;
}

#ifdef CONFIG_DRIVER_BRCM_UHR
/**
 * wpa_auth_smd_pmksa_add - Add a PMKSA entry to the SMD-level cache
 * @wpa_auth: Authenticator context
 * @addr: STA address (MLD address for MLO STAs)
 * @pmk: Pairwise Master Key
 * @pmk_len: Length of PMK
 * @pmkid: Pre-calculated PMKID (or NULL to compute)
 * @akmp: AKM protocol
 *
 * For Per-SMD PTK mode, the PMKSA is stored with AA=SMD_ID so that
 * any AP MLD within the SMD can look it up for fast transition.
 *
 * IEEE 802.11bn D1.3:
 *   PMKID = Truncate-128(HMAC-SHA-256(PMK, "PMK Name" || SMD_ID || SPA))
 */
int wpa_auth_smd_pmksa_add(struct wpa_authenticator *wpa_auth,
			    const u8 *addr, const u8 *pmk, size_t pmk_len,
			    const u8 *pmkid, int akmp)
{
	struct rsn_pmksa_cache_entry *entry;

	if (!wpa_auth || !wpa_auth->smd_enabled || !wpa_auth->smd_pmksa)
		return -1;

	if (wpa_auth->conf.disable_pmksa_caching)
		return -1;

	wpa_printf(MSG_DEBUG,
		   "SMD: Adding PMKSA cache entry for STA " MACSTR
		   " SMD_ID=" MACSTR " (akmp=0x%x)",
		   MAC2STR(addr), MAC2STR(wpa_auth->smd_id), akmp);
	wpa_hexdump_key(MSG_DEBUG, "SMD: PMK", pmk, pmk_len);

	/*
	 * Use SMD_ID as the Authenticator Address (AA) for PMKID calculation.
	 * This ensures the PMKSA is valid across all AP MLDs in the SMD.
	 */
	entry = pmksa_cache_auth_add(wpa_auth->smd_pmksa,
				     pmk, pmk_len, pmkid,
				     NULL, 0,
				     wpa_auth->smd_id, /* AA = SMD_ID */
				     addr,             /* SPA = STA MLD addr */
				     0, NULL, akmp);
	if (!entry)
		return -1;

	entry->is_smd_entry = true;
	os_memcpy(entry->smd_id, wpa_auth->smd_id, ETH_ALEN);

	wpa_hexdump(MSG_DEBUG, "SMD: PMKID", entry->pmkid, PMKID_LEN);
	return 0;
}
#endif /* CONFIG_DRIVER_BRCM_UHR */

void wpa_auth_pmksa_remove(struct wpa_authenticator *wpa_auth,
			   const u8 *sta_addr)
{
	struct rsn_pmksa_cache_entry *pmksa;

	if (!wpa_auth || !wpa_auth->pmksa)
		return;

	pmksa = pmksa_cache_auth_get(wpa_auth->pmksa, sta_addr, NULL);
	if (pmksa) {
		wpa_printf(MSG_DEBUG, "WPA: Remove PMKSA cache entry for "
			   MACSTR " based on request", MAC2STR(sta_addr));
		pmksa_cache_free_entry(wpa_auth->pmksa, pmksa);
	}

#ifdef CONFIG_IEEE80211BE
	if (wpa_auth->ml_pmksa) {
		pmksa = pmksa_cache_auth_get(wpa_auth->ml_pmksa,
					     sta_addr, NULL);
		if (pmksa) {
			wpa_printf(MSG_DEBUG,
				   "WPA: Remove PMKSA cache entry for " MACSTR
				   " based on request (MLD)",
				   MAC2STR(sta_addr));
			pmksa_cache_free_entry(wpa_auth->ml_pmksa, pmksa);
		}
	}
#endif /* CONFIG_IEEE80211BE */

#ifdef CONFIG_DRIVER_BRCM_UHR
	if (wpa_auth->smd_pmksa) {
		pmksa = pmksa_cache_auth_get(wpa_auth->smd_pmksa,
					     sta_addr, NULL);
		if (pmksa) {
			wpa_printf(MSG_DEBUG,
				   "SMD: Remove PMKSA entry for " MACSTR,
				   MAC2STR(sta_addr));
			pmksa_cache_free_entry(wpa_auth->smd_pmksa, pmksa);
		}
	}
#endif /* CONFIG_DRIVER_BRCM_UHR */
}

int wpa_auth_pmksa_list(struct wpa_authenticator *wpa_auth, char *buf,
			size_t len)
{
	int ret, index;
	char *pos = buf, *end = buf + len;

	if (!wpa_auth || !wpa_auth->pmksa)
		return 0;

	ret = os_snprintf(pos, len,
			  "Index / SPA / PMKID / expiration (in seconds) / opportunistic\n");
	if (os_snprintf_error(end - pos, ret))
		return pos - buf;
	pos += ret;

	index = 0;
	pos += pmksa_cache_auth_list(wpa_auth->pmksa, pos, end - pos, &index);
#ifdef CONFIG_IEEE80211BE
	if (wpa_auth->ml_pmksa)
		pos += pmksa_cache_auth_list(wpa_auth->ml_pmksa,
					     pos, end - pos, &index);
#endif /* CONFIG_IEEE80211BE */
#ifdef CONFIG_DRIVER_BRCM_UHR
	if (wpa_auth->smd_pmksa)
		pos += pmksa_cache_auth_list(wpa_auth->smd_pmksa,
					     pos, end - pos, &index);
#endif /* CONFIG_DRIVER_BRCM_UHR */

	return pos - buf;
}

void wpa_auth_pmksa_flush(struct wpa_authenticator *wpa_auth)
{
	if (wpa_auth && wpa_auth->pmksa) {
		pmksa_cache_auth_flush(wpa_auth->pmksa);
#ifdef CONFIG_IEEE80211BE
		if (wpa_auth->ml_pmksa && wpa_auth->primary_auth)
			pmksa_cache_auth_flush(wpa_auth->ml_pmksa);
#endif /* CONFIG_IEEE80211BE */
#ifdef CONFIG_DRIVER_BRCM_UHR
		if (wpa_auth->smd_pmksa && wpa_auth->smd_enabled &&
		    (!wpa_auth->is_ml || wpa_auth->primary_auth))
			pmksa_cache_auth_flush(wpa_auth->smd_pmksa);
#endif /* CONFIG_DRIVER_BRCM_UHR */
	}
}

#ifdef CONFIG_PMKSA_CACHE_EXTERNAL
#ifdef CONFIG_MESH

int wpa_auth_pmksa_list_mesh(struct wpa_authenticator *wpa_auth, const u8 *addr,
			     char *buf, size_t len)
{
	if (!wpa_auth || !wpa_auth->pmksa)
		return 0;

	return pmksa_cache_auth_list_mesh(wpa_auth->pmksa, addr, buf, len);
}

struct rsn_pmksa_cache_entry *
wpa_auth_pmksa_create_entry(const u8 *aa, const u8 *spa, const u8 *pmk,
			    size_t pmk_len, int akmp,
			    const u8 *pmkid, int expiration)
{
	struct rsn_pmksa_cache_entry *entry;
	struct os_reltime now;

	entry = pmksa_cache_auth_create_entry(pmk, pmk_len, pmkid, NULL, 0, aa,
					      spa, 0, NULL, akmp);
	if (!entry)
		return NULL;

	os_get_reltime(&now);
	entry->expiration = now.sec + expiration;
	return entry;
}

int wpa_auth_pmksa_add_entry(struct wpa_authenticator *wpa_auth,
			     struct rsn_pmksa_cache_entry *entry)
{
	int ret;

	if (!wpa_auth || !wpa_auth->pmksa)
		return -1;

	ret = pmksa_cache_auth_add_entry(wpa_auth->pmksa, entry);
	if (ret < 0)
		wpa_printf(MSG_DEBUG,
			   "RSN: Failed to store external PMKSA cache for "
			   MACSTR, MAC2STR(entry->spa));

	return ret;
}

#endif /* CONFIG_MESH */
#endif /* CONFIG_PMKSA_CACHE_EXTERNAL */

struct rsn_pmksa_cache *
wpa_auth_get_pmksa_cache(struct wpa_authenticator *wpa_auth, bool is_ml)
{
	if (!wpa_auth || !wpa_auth->pmksa)
		return NULL;
#ifdef CONFIG_IEEE80211BE
	return is_ml ? wpa_auth->ml_pmksa : wpa_auth->pmksa;
#else /* CONFIG_IEEE80211BE */
	return wpa_auth->pmksa;
#endif /* CONFIG_IEEE80211BE */
}

struct rsn_pmksa_cache_entry *
wpa_auth_pmksa_get(struct wpa_authenticator *wpa_auth, const u8 *sta_addr,
		   const u8 *pmkid)
{
	if (!wpa_auth || !wpa_auth->pmksa)
		return NULL;
	return pmksa_cache_auth_get(wpa_auth->pmksa, sta_addr, pmkid);
}

int wpa_auth_pmksa_get_pmk(struct wpa_authenticator *wpa_auth,
			   const u8 *sta_addr, const u8 **pmk, size_t *pmk_len,
			   const u8 **pmkid)
{
	struct rsn_pmksa_cache_entry *pmksa;

	pmksa = wpa_auth_pmksa_get(wpa_auth, sta_addr, NULL);
	if (!pmksa) {
		wpa_printf(MSG_DEBUG, "RSN: Failed to get PMKSA for " MACSTR,
			   MAC2STR(sta_addr));
		return -1;
	}

	*pmk = pmksa->pmk;
	*pmk_len = pmksa->pmk_len;
	*pmkid = pmksa->pmkid;
	return 0;
}

void wpa_auth_pmksa_set_to_sm(struct rsn_pmksa_cache_entry *pmksa,
			      struct wpa_state_machine *sm,
			      struct wpa_authenticator *wpa_auth,
			      u8 *pmkid, u8 *pmk, size_t *pmk_len)
{
	if (!sm)
		return;

	sm->pmksa = pmksa;
	os_memcpy(pmk, pmksa->pmk, pmksa->pmk_len);
	*pmk_len = pmksa->pmk_len;
	os_memcpy(pmkid, pmksa->pmkid, PMKID_LEN);
	os_memcpy(wpa_auth->dot11RSNAPMKIDUsed, pmksa->pmkid, PMKID_LEN);
}

/*
 * Remove and free the group from wpa_authenticator. This is triggered by a
 * callback to make sure nobody is currently iterating the group list while it
 * gets modified.
 */
static void wpa_group_free(struct wpa_authenticator *wpa_auth,
			   struct wpa_group *group)
{
	struct wpa_group *prev = wpa_auth->group;

	wpa_printf(MSG_DEBUG, "WPA: Remove group state machine for VLAN-ID %d",
		   group->vlan_id);
#ifdef  CONFIG_DRIVER_BRCM_CLASSID
	wpa_printf(MSG_DEBUG, "WPA: Remove group state machine for CLASS-ID %d",
		   group->class_id);
#endif /* CONFIG_DRIVER_BRCM_CLASSID */

	while (prev) {
		if (prev->next == group) {
			/* This never frees the special first group as needed */
			prev->next = group->next;
			os_free(group);
			break;
		}
		prev = prev->next;
	}

}

/* Increase the reference counter for group */
static void wpa_group_get(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group)
{
	/* Skip the special first group */
	if (wpa_auth->group == group)
		return;

	group->references++;
}

/* Decrease the reference counter and maybe free the group */
static void wpa_group_put(struct wpa_authenticator *wpa_auth,
			  struct wpa_group *group)
{
	/* Skip the special first group */
	if (wpa_auth->group == group)
		return;

	group->references--;
	if (group->references)
		return;
	wpa_group_free(wpa_auth, group);
}

/*
 * Add a group that has its references counter set to zero. Caller needs to
 * call wpa_group_get() on the return value to mark the entry in use.
 */
static struct wpa_group *
wpa_auth_add_group(struct wpa_authenticator *wpa_auth, int vlan_id)
{
	struct wpa_group *group;

	if (!wpa_auth || !wpa_auth->group)
		return NULL;

	wpa_printf(MSG_DEBUG, "WPA: Add group state machine for VLAN-ID %d",
		   vlan_id);
	group = wpa_group_init(wpa_auth, vlan_id, 0);
	if (!group)
		return NULL;

	group->next = wpa_auth->group->next;
	wpa_auth->group->next = group;

	return group;
}

#ifdef  CONFIG_DRIVER_BRCM_CLASSID
/*
 * Replica of wpa_auth_add_group to be used for class-ID update.
 * Add a group that has its references counter set to zero. Caller needs to
 * call wpa_group_get() on the return value to mark the entry in use.
 */
static struct wpa_group *
wpa_auth_add_group_classid(struct wpa_authenticator *wpa_auth, int class_id)
{
	struct wpa_group *group;

	if (!wpa_auth || !wpa_auth->group)
		return NULL;

	wpa_printf(MSG_DEBUG, "WPA: Add group state machine for CLASS-ID %d",
		   class_id);
	group = wpa_group_init_classid(wpa_auth, class_id, 0);
	if (!group)
		return NULL;

	group->next = wpa_auth->group->next;
	wpa_auth->group->next = group;

	return group;
}
#endif /* CONFIG_DRIVER_BRCM_CLASSID */

/*
 * Enforce that the group state machine for the VLAN is running, increase
 * reference counter as interface is up. References might have been increased
 * even if a negative value is returned.
 * Returns: -1 on error (group missing, group already failed); otherwise, 0
 */
int wpa_auth_ensure_group(struct wpa_authenticator *wpa_auth, int vlan_id)
{
	struct wpa_group *group;

	if (!wpa_auth)
		return 0;

	group = wpa_auth->group;
	while (group) {
		if (group->vlan_id == vlan_id)
			break;
		group = group->next;
	}

	if (!group) {
		group = wpa_auth_add_group(wpa_auth, vlan_id);
		if (!group)
			return -1;
	}

	wpa_printf(MSG_DEBUG,
		   "WPA: Ensure group state machine running for VLAN ID %d",
		   vlan_id);

	wpa_group_get(wpa_auth, group);
	group->num_setup_iface++;

	if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		return -1;

	return 0;
}

/*
 * Decrease reference counter, expected to be zero afterwards.
 * returns: -1 on error (group not found, group in fail state)
 *          -2 if wpa_group is still referenced
 *           0 else
 */
int wpa_auth_release_group(struct wpa_authenticator *wpa_auth, int vlan_id)
{
	struct wpa_group *group;
	int ret = 0;

	if (!wpa_auth)
		return 0;

	group = wpa_auth->group;
	while (group) {
		if (group->vlan_id == vlan_id)
			break;
		group = group->next;
	}

	if (!group)
		return -1;

	wpa_printf(MSG_DEBUG,
		   "WPA: Try stopping group state machine for VLAN ID %d",
		   vlan_id);

	if (group->num_setup_iface <= 0) {
		wpa_printf(MSG_ERROR,
			   "WPA: wpa_auth_release_group called more often than wpa_auth_ensure_group for VLAN ID %d, skipping.",
			   vlan_id);
		return -1;
	}
	group->num_setup_iface--;

	if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		ret = -1;

	if (group->references > 1) {
		wpa_printf(MSG_DEBUG,
			   "WPA: Cannot stop group state machine for VLAN ID %d as references are still hold",
			   vlan_id);
		ret = -2;
	}

	wpa_group_put(wpa_auth, group);

	return ret;
}

#ifdef CONFIG_DRIVER_BRCM_CLASSID
int wpa_auth_sta_set_classid(struct wpa_state_machine *sm, int class_id)
{
	struct wpa_group *group;

	if (!sm || !sm->wpa_auth)
	    return 0;

	group = sm->wpa_auth->group;

	while (group) {
		if (group->class_id == class_id)
			break;
		group = group->next;
	}

	if (!group) {
		group = wpa_auth_add_group_classid(sm->wpa_auth, class_id);
		if (!group)
			return -1;
	}

	if (sm->group == group)
		return 0;

	if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		return -1;

	wpa_printf(MSG_DEBUG, "WPA: Moving STA " MACSTR
		   " to use group state machine for class ID %d",
		   MAC2STR(sm->addr), class_id);

	wpa_group_get(sm->wpa_auth, group);
	wpa_group_put(sm->wpa_auth, sm->group);
	sm->group = group;

	return 0;
}
#endif /* CONFIG_DRIVER_BRCM_CLASSID */

int wpa_auth_sta_set_vlan(struct wpa_state_machine *sm, int vlan_id)
{
	struct wpa_group *group;

	if (!sm || !sm->wpa_auth)
		return 0;

	group = sm->wpa_auth->group;
	while (group) {
		if (group->vlan_id == vlan_id)
			break;
		group = group->next;
	}

	if (!group) {
		group = wpa_auth_add_group(sm->wpa_auth, vlan_id);
		if (!group)
			return -1;
	}

	if (sm->group == group)
		return 0;

	if (group->wpa_group_state == WPA_GROUP_FATAL_FAILURE)
		return -1;

	wpa_printf(MSG_DEBUG, "WPA: Moving STA " MACSTR
		   " to use group state machine for VLAN ID %d",
		   MAC2STR(wpa_auth_get_spa(sm)), vlan_id);

	wpa_group_get(sm->wpa_auth, group);
	wpa_group_put(sm->wpa_auth, sm->group);
	sm->group = group;

	return 0;
}

void wpa_auth_eapol_key_tx_status(struct wpa_authenticator *wpa_auth,
				  struct wpa_state_machine *sm, int ack)
{
	if (!wpa_auth || !sm)
		return;
	wpa_printf(MSG_DEBUG, "WPA: EAPOL-Key TX status for STA " MACSTR
		   " ack=%d", MAC2STR(wpa_auth_get_spa(sm)), ack);
	if (sm->pending_1_of_4_timeout && ack) {
		/*
		 * Some deployed supplicant implementations update their SNonce
		 * for each EAPOL-Key 2/4 message even within the same 4-way
		 * handshake and then fail to use the first SNonce when
		 * deriving the PTK. This results in unsuccessful 4-way
		 * handshake whenever the relatively short initial timeout is
		 * reached and EAPOL-Key 1/4 is retransmitted. Try to work
		 * around this by increasing the timeout now that we know that
		 * the station has received the frame.
		 */
		int timeout_ms = eapol_key_timeout_subseq;
		wpa_printf(MSG_DEBUG,
			   "WPA: Increase initial EAPOL-Key 1/4 timeout by %u ms because of acknowledged frame",
			   timeout_ms);
		eloop_cancel_timeout(wpa_send_eapol_timeout, ELOOP_ALL_CTX, sm);
		eloop_register_timeout(timeout_ms / 1000,
				       (timeout_ms % 1000) * 1000,
				       wpa_send_eapol_timeout, wpa_auth, sm);
	}

#ifdef CONFIG_TESTING_OPTIONS
	if (sm->eapol_status_cb) {
		sm->eapol_status_cb(sm->eapol_status_cb_ctx1,
				    sm->eapol_status_cb_ctx2);
		sm->eapol_status_cb = NULL;
	}
#endif /* CONFIG_TESTING_OPTIONS */
}

int wpa_auth_uses_sae(struct wpa_state_machine *sm)
{
	if (!sm)
		return 0;
	return wpa_key_mgmt_sae(sm->wpa_key_mgmt);
}

int wpa_auth_uses_ft_sae(struct wpa_state_machine *sm)
{
	if (!sm)
		return 0;
	return sm->wpa_key_mgmt == WPA_KEY_MGMT_FT_SAE ||
		sm->wpa_key_mgmt == WPA_KEY_MGMT_FT_SAE_EXT_KEY;
}

#ifdef CONFIG_P2P
int wpa_auth_get_ip_addr(struct wpa_state_machine *sm, u8 *addr)
{
	if (!sm || WPA_GET_BE32(sm->ip_addr) == 0)
		return -1;
	os_memcpy(addr, sm->ip_addr, 4);
	return 0;
}
#endif /* CONFIG_P2P */

int wpa_auth_radius_das_disconnect_pmksa(struct wpa_authenticator *wpa_auth,
					 struct radius_das_attrs *attr)
{
	return pmksa_cache_auth_radius_das_disconnect(wpa_auth->pmksa, attr);
}

void wpa_auth_reconfig_group_keys(struct wpa_authenticator *wpa_auth)
{
	struct wpa_group *group;

	if (!wpa_auth)
		return;
	for (group = wpa_auth->group; group; group = group->next)
		wpa_group_config_group_keys(wpa_auth, group);
}

#ifdef CONFIG_FILS

struct wpa_auth_fils_iter_data {
	struct wpa_authenticator *auth;
	const u8 *cache_id;
	struct rsn_pmksa_cache_entry *pmksa;
	const u8 *spa;
	const u8 *pmkid;
};

static int wpa_auth_fils_iter(struct wpa_authenticator *a, void *ctx)
{
	struct wpa_auth_fils_iter_data *data = ctx;

	if (a == data->auth || !a->conf.fils_cache_id_set ||
	    os_memcmp(a->conf.fils_cache_id, data->cache_id,
		      FILS_CACHE_ID_LEN) != 0)
		return 0;
	data->pmksa = pmksa_cache_auth_get(a->pmksa, data->spa, data->pmkid);
	return data->pmksa != NULL;
}

struct rsn_pmksa_cache_entry *
wpa_auth_pmksa_get_fils_cache_id(struct wpa_authenticator *wpa_auth,
				 const u8 *sta_addr, const u8 *pmkid)
{
	struct wpa_auth_fils_iter_data idata;

	if (!wpa_auth->conf.fils_cache_id_set)
		return NULL;
	idata.auth = wpa_auth;
	idata.cache_id = wpa_auth->conf.fils_cache_id;
	idata.pmksa = NULL;
	idata.spa = sta_addr;
	idata.pmkid = pmkid;
	wpa_auth_for_each_auth(wpa_auth, wpa_auth_fils_iter, &idata);
	return idata.pmksa;
}

#ifdef CONFIG_IEEE80211R_AP
int wpa_auth_write_fte(struct wpa_authenticator *wpa_auth,
		       struct wpa_state_machine *sm,
		       u8 *buf, size_t len)
{
	struct wpa_auth_config *conf = &wpa_auth->conf;

	return wpa_write_ftie(conf, sm->wpa_key_mgmt, sm->xxkey_len,
			      conf->r0_key_holder, conf->r0_key_holder_len,
			      NULL, NULL, buf, len, NULL, 0, 0);
}
#endif /* CONFIG_IEEE80211R_AP */

void wpa_auth_get_fils_aead_params(struct wpa_state_machine *sm,
				   u8 *fils_anonce, u8 *fils_snonce,
				   u8 *fils_kek, size_t *fils_kek_len)
{
	os_memcpy(fils_anonce, sm->ANonce, WPA_NONCE_LEN);
	os_memcpy(fils_snonce, sm->SNonce, WPA_NONCE_LEN);
	os_memcpy(fils_kek, sm->PTK.kek, WPA_KEK_MAX_LEN);
	*fils_kek_len = sm->PTK.kek_len;
}

void wpa_auth_add_fils_pmk_pmkid(struct wpa_state_machine *sm, const u8 *pmk,
				 size_t pmk_len, const u8 *pmkid)
{
	os_memcpy(sm->PMK, pmk, pmk_len);
	sm->pmk_len = pmk_len;
	os_memcpy(sm->pmkid, pmkid, PMKID_LEN);
	sm->pmkid_set = 1;
}

#endif /* CONFIG_FILS */

void wpa_auth_set_auth_alg(struct wpa_state_machine *sm, u16 auth_alg)
{
	if (sm)
		sm->auth_alg = auth_alg;
}

void wpa_auth_set_hash_alg_sae_ext_key(struct wpa_state_machine *sm,
				       size_t pmk_len)
{
	if (!sm)
		return;

	if (pmk_len == 32)
		sm->hash_alg = RSN_HASH_SHA256;
	else if (pmk_len == 48)
		sm->hash_alg = RSN_HASH_SHA384;
	else if (pmk_len == 64)
		sm->hash_alg = RSN_HASH_SHA512;
}

void wpa_auth_set_rsn_selection(struct wpa_state_machine *sm, const u8 *ie,
				size_t len)
{
	if (!sm)
		return;
	os_free(sm->rsn_selection);
	sm->rsn_selection = NULL;
	sm->rsn_selection_len = 0;
	sm->rsn_override = false;
	sm->rsn_override_2 = false;
	if (ie) {
		if (len >=  1) {
			if (ie[0] == RSN_SELECTION_RSNE_OVERRIDE)
				sm->rsn_override = true;
			else if (ie[0] == RSN_SELECTION_RSNE_OVERRIDE_2)
				sm->rsn_override_2 = true;
		}
		sm->rsn_selection = os_memdup(ie, len);
		if (sm->rsn_selection)
			sm->rsn_selection_len = len;
	}
}

#ifdef CONFIG_DPP2
void wpa_auth_set_dpp_z(struct wpa_state_machine *sm, const struct wpabuf *z)
{
	if (sm) {
		wpabuf_clear_free(sm->dpp_z);
		sm->dpp_z = z ? wpabuf_dup(z) : NULL;
	}
}
#endif /* CONFIG_DPP2 */

void wpa_auth_set_ssid_protection(struct wpa_state_machine *sm, bool val)
{
	if (sm)
		sm->ssid_protection = val;
}

void wpa_auth_set_transition_disable(struct wpa_authenticator *wpa_auth,
				     u8 val)
{
	if (wpa_auth)
		wpa_auth->conf.transition_disable = val;
}

#ifdef CONFIG_DRIVER_BRCM_MAP
void wpa_auth_set_map_params(struct wpa_state_machine *sm, enum map_wpa_sm_conf_params param,
	unsigned int value)
{
	if (sm == NULL)
		return;

	switch (param) {
	case WPA_PARAM_PROTO:
		sm->wpa = value;
		break;
	case WPA_PARAM_PAIRWISE:
		sm->pairwise = value;
		break;
	case WPA_PARAM_KEY_MGMT:
		sm->wpa_key_mgmt = value;
		break;
	default:
		break;
	}

	return;
}

void wpa_auth_set_map_addr(struct wpa_authenticator *wpa_auth, u8 *addr)
{
	os_memcpy(wpa_auth->addr, addr, ETH_ALEN);
}

void wpa_auth_set_map_pksa_to_sm(struct wpa_state_machine *sm, u8 *sta_addr,
	struct wpa_authenticator *wpa_auth)
{
	sm->pmksa = pmksa_cache_auth_get(wpa_auth->pmksa, sta_addr, NULL);
	if (!sm->pmksa) {
		wpa_printf(MSG_ERROR, "WPA: PMKSA cache entry for MAP Device "
			   MACSTR " Not found", MAC2STR(sta_addr));
	}
}
#endif	/* CONFIG_DRIVER_BRCM_MAP */

#ifdef CONFIG_TESTING_OPTIONS

int wpa_auth_resend_m1(struct wpa_state_machine *sm, int change_anonce,
		       void (*cb)(void *ctx1, void *ctx2),
		       void *ctx1, void *ctx2)
{
	const u8 *anonce = sm->ANonce;
	u8 anonce_buf[WPA_NONCE_LEN];

	if (change_anonce) {
		if (random_get_bytes(anonce_buf, WPA_NONCE_LEN))
			return -1;
		anonce = anonce_buf;
	}

	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 1/4 msg of 4-Way Handshake (TESTING)");
	wpa_send_eapol(sm->wpa_auth, sm,
		       WPA_KEY_INFO_ACK | WPA_KEY_INFO_KEY_TYPE, NULL,
		       anonce, NULL, 0, 0, 0);
	return 0;
}

int wpa_auth_resend_m3(struct wpa_state_machine *sm,
		       void (*cb)(void *ctx1, void *ctx2),
		       void *ctx1, void *ctx2)
{
	u8 rsc[WPA_KEY_RSC_LEN], *_rsc, *gtk, *kde, *pos;
	u8 *opos;
	size_t gtk_len, kde_len;
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	struct wpa_group *gsm = sm->group;
	u8 *wpa_ie;
	int wpa_ie_len, secure, gtkidx, encr = 0;
	u8 hdr[2];

	/* Send EAPOL(1, 1, 1, Pair, P, RSC, ANonce, MIC(PTK), RSNIE, [MDIE],
	   GTK[GN], IGTK, [BIGTK], [FTIE], [TIE * 2])
	 */

	/* Use 0 RSC */
	os_memset(rsc, 0, WPA_KEY_RSC_LEN);
	/* If FT is used, wpa_auth->wpa_ie includes both RSNIE and MDIE */
	wpa_ie = sm->wpa_auth->wpa_ie;
	wpa_ie_len = sm->wpa_auth->wpa_ie_len;
	if (sm->wpa == WPA_VERSION_WPA &&
	    (sm->wpa_auth->conf.wpa & WPA_PROTO_RSN) &&
	    wpa_ie_len > wpa_ie[1] + 2 && wpa_ie[0] == WLAN_EID_RSN) {
		/* WPA-only STA, remove RSN IE and possible MDIE */
		wpa_ie = wpa_ie + wpa_ie[1] + 2;
		if (wpa_ie[0] == WLAN_EID_RSNX)
			wpa_ie = wpa_ie + wpa_ie[1] + 2;
		if (wpa_ie[0] == WLAN_EID_MOBILITY_DOMAIN)
			wpa_ie = wpa_ie + wpa_ie[1] + 2;
		wpa_ie_len = wpa_ie[1] + 2;
	}
	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 3/4 msg of 4-Way Handshake (TESTING)");
	if (sm->wpa == WPA_VERSION_WPA2) {
		/* WPA2 send GTK in the 4-way handshake */
		secure = 1;
		gtk = gsm->GTK[gsm->GN - 1];
		gtk_len = gsm->GTK_len;
		gtkidx = gsm->GN;
		_rsc = rsc;
		encr = 1;
	} else {
		/* WPA does not include GTK in msg 3/4 */
		secure = 0;
		gtk = NULL;
		gtk_len = 0;
		_rsc = NULL;
		if (sm->rx_eapol_key_secure) {
			wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm),
					LOGGER_DEBUG,
					"STA used Secure bit in WPA msg 2/4 - set Secure for 3/4 as workaround");
			secure = 1;
		}
	}

	kde_len = wpa_ie_len + ieee80211w_kde_len(sm) + ocv_oci_len(sm);

	if (sm->use_ext_key_id)
		kde_len += 2 + RSN_SELECTOR_LEN + 2;

	if (gtk)
		kde_len += 2 + RSN_SELECTOR_LEN + 2 + gtk_len;
#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		kde_len += 2 + PMKID_LEN; /* PMKR1Name into RSN IE */
		kde_len += 300; /* FTIE + 2 * TIE */
	}
#endif /* CONFIG_IEEE80211R_AP */
	kde = os_malloc(kde_len);
	if (!kde)
		return -1;

	pos = kde;
	os_memcpy(pos, wpa_ie, wpa_ie_len);
	pos += wpa_ie_len;
#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		int res;
		size_t elen;

		elen = pos - kde;
		res = wpa_insert_pmkid(kde, &elen, sm->pmk_r1_name, true);
		if (res < 0) {
			wpa_printf(MSG_ERROR,
				   "FT: Failed to insert PMKR1Name into RSN IE in EAPOL-Key data");
			os_free(kde);
			return -1;
		}
		pos -= wpa_ie_len;
		pos += elen;
	}
#endif /* CONFIG_IEEE80211R_AP */
	hdr[1] = 0;

	if (sm->use_ext_key_id) {
		hdr[0] = sm->keyidx_active & 0x01;
		pos = wpa_add_kde(pos, RSN_KEY_DATA_KEYID, hdr, 2, NULL, 0);
	}

	if (gtk) {
		hdr[0] = gtkidx & 0x03;
		pos = wpa_add_kde(pos, RSN_KEY_DATA_GROUPKEY, hdr, 2,
				  gtk, gtk_len);
	}
	opos = pos;
	pos = ieee80211w_kde_add(sm, pos);
	if (pos - opos >= 2 + RSN_SELECTOR_LEN + WPA_IGTK_KDE_PREFIX_LEN) {
		/* skip KDE header and keyid */
		opos += 2 + RSN_SELECTOR_LEN + 2;
		os_memset(opos, 0, 6); /* clear PN */
	}
	if (ocv_oci_add(sm, &pos, conf->oci_freq_override_eapol_m3) < 0) {
		os_free(kde);
		return -1;
	}

#ifdef CONFIG_IEEE80211R_AP
	if (wpa_key_mgmt_ft(sm->wpa_key_mgmt)) {
		int res;

		if (sm->assoc_resp_ftie &&
		    kde + kde_len - pos >= 2 + sm->assoc_resp_ftie[1]) {
			os_memcpy(pos, sm->assoc_resp_ftie,
				  2 + sm->assoc_resp_ftie[1]);
			res = 2 + sm->assoc_resp_ftie[1];
		} else {
			res = wpa_write_ftie(conf, sm->wpa_key_mgmt,
					     sm->xxkey_len,
					     conf->r0_key_holder,
					     conf->r0_key_holder_len,
					     NULL, NULL, pos,
					     kde + kde_len - pos,
					     NULL, 0, 0);
		}
		if (res < 0) {
			wpa_printf(MSG_ERROR,
				   "FT: Failed to insert FTIE into EAPOL-Key Key Data");
			os_free(kde);
			return -1;
		}
		pos += res;

		/* TIE[ReassociationDeadline] (TU) */
		*pos++ = WLAN_EID_TIMEOUT_INTERVAL;
		*pos++ = 5;
		*pos++ = WLAN_TIMEOUT_REASSOC_DEADLINE;
		WPA_PUT_LE32(pos, conf->reassociation_deadline);
		pos += 4;

		/* TIE[KeyLifetime] (seconds) */
		*pos++ = WLAN_EID_TIMEOUT_INTERVAL;
		*pos++ = 5;
		*pos++ = WLAN_TIMEOUT_KEY_LIFETIME;
		WPA_PUT_LE32(pos, conf->r0_key_lifetime);
		pos += 4;
	}
#endif /* CONFIG_IEEE80211R_AP */

	wpa_send_eapol(sm->wpa_auth, sm,
		       (secure ? WPA_KEY_INFO_SECURE : 0) |
		       (wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg) ?
			WPA_KEY_INFO_MIC : 0) |
		       WPA_KEY_INFO_ACK | WPA_KEY_INFO_INSTALL |
		       WPA_KEY_INFO_KEY_TYPE,
		       _rsc, sm->ANonce, kde, pos - kde, 0, encr);
	bin_clear_free(kde, kde_len);
	return 0;
}

int wpa_auth_resend_group_m1(struct wpa_state_machine *sm,
			     void (*cb)(void *ctx1, void *ctx2),
			     void *ctx1, void *ctx2)
{
	u8 rsc[WPA_KEY_RSC_LEN];
	struct wpa_auth_config *conf = &sm->wpa_auth->conf;
	struct wpa_group *gsm = sm->group;
	const u8 *kde;
	u8 *kde_buf = NULL, *pos, hdr[2];
	u8 *opos;
	size_t kde_len;
	u8 *gtk;

	/* Send EAPOL(1, 1, 1, !Pair, G, RSC, GNonce, MIC(PTK), GTK[GN]) */
	os_memset(rsc, 0, WPA_KEY_RSC_LEN);
	/* Use 0 RSC */
	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"sending 1/2 msg of Group Key Handshake (TESTING)");

	gtk = gsm->GTK[gsm->GN - 1];
	if (sm->wpa == WPA_VERSION_WPA2) {
		kde_len = 2 + RSN_SELECTOR_LEN + 2 + gsm->GTK_len +
			ieee80211w_kde_len(sm) + ocv_oci_len(sm);
		kde_buf = os_malloc(kde_len);
		if (!kde_buf)
			return -1;

		kde = pos = kde_buf;
		hdr[0] = gsm->GN & 0x03;
		hdr[1] = 0;
		pos = wpa_add_kde(pos, RSN_KEY_DATA_GROUPKEY, hdr, 2,
				  gtk, gsm->GTK_len);
		opos = pos;
		pos = ieee80211w_kde_add(sm, pos);
		if (pos - opos >=
		    2 + RSN_SELECTOR_LEN + WPA_IGTK_KDE_PREFIX_LEN) {
			/* skip KDE header and keyid */
			opos += 2 + RSN_SELECTOR_LEN + 2;
			os_memset(opos, 0, 6); /* clear PN */
		}
		if (ocv_oci_add(sm, &pos,
				conf->oci_freq_override_eapol_g1) < 0) {
			os_free(kde_buf);
			return -1;
		}
		kde_len = pos - kde;
	} else {
		kde = gtk;
		kde_len = gsm->GTK_len;
	}

	sm->eapol_status_cb = cb;
	sm->eapol_status_cb_ctx1 = ctx1;
	sm->eapol_status_cb_ctx2 = ctx2;

	wpa_send_eapol(sm->wpa_auth, sm,
		       WPA_KEY_INFO_SECURE |
		       (wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg) ?
			WPA_KEY_INFO_MIC : 0) |
		       WPA_KEY_INFO_ACK |
		       (!sm->Pair ? WPA_KEY_INFO_INSTALL : 0),
		       rsc, NULL, kde, kde_len, gsm->GN, 1);

	bin_clear_free(kde_buf, kde_len);
	return 0;
}

int wpa_auth_rekey_gtk(struct wpa_authenticator *wpa_auth)
{
	if (!wpa_auth)
		return -1;
	eloop_cancel_timeout(wpa_rekey_gtk,
			     wpa_get_primary_auth(wpa_auth), NULL);
	return eloop_register_timeout(0, 0, wpa_rekey_gtk,
				      wpa_get_primary_auth(wpa_auth), NULL);
}

int wpa_auth_rekey_ptk(struct wpa_authenticator *wpa_auth,
		       struct wpa_state_machine *sm)
{
	if (!wpa_auth || !sm)
		return -1;
	wpa_auth_logger(wpa_auth, sm->addr, LOGGER_DEBUG, "rekeying PTK");
	wpa_request_new_ptk(sm);
	wpa_sm_step(sm);
	return 0;
}

void wpa_auth_set_ft_rsnxe_used(struct wpa_authenticator *wpa_auth, int val)
{
	if (wpa_auth)
		wpa_auth->conf.ft_rsnxe_used = val;
}

void wpa_auth_set_ocv_override_freq(struct wpa_authenticator *wpa_auth,
				    enum wpa_auth_ocv_override_frame frame,
				    unsigned int freq)
{
	if (!wpa_auth)
		return;
	switch (frame) {
	case WPA_AUTH_OCV_OVERRIDE_EAPOL_M3:
		wpa_auth->conf.oci_freq_override_eapol_m3 = freq;
		break;
	case WPA_AUTH_OCV_OVERRIDE_EAPOL_G1:
		wpa_auth->conf.oci_freq_override_eapol_g1 = freq;
		break;
	case WPA_AUTH_OCV_OVERRIDE_FT_ASSOC:
		wpa_auth->conf.oci_freq_override_ft_assoc = freq;
		break;
	case WPA_AUTH_OCV_OVERRIDE_FILS_ASSOC:
		wpa_auth->conf.oci_freq_override_fils_assoc = freq;
		break;
	}
}

#endif /* CONFIG_TESTING_OPTIONS */

void wpa_auth_sta_radius_psk_resp(struct wpa_state_machine *sm, bool success)
{
	if (!sm->waiting_radius_psk) {
		wpa_printf(MSG_DEBUG,
			   "Ignore RADIUS PSK response for " MACSTR
			   " that did not wait one",
			   MAC2STR(sm->addr));
		return;
	}

	wpa_printf(MSG_DEBUG, "RADIUS PSK response for " MACSTR " (%s)",
		   MAC2STR(sm->addr), success ? "success" : "fail");
	sm->waiting_radius_psk = 0;

	if (success) {
		/* Try to process the EAPOL-Key msg 2/4 again */
		sm->EAPOLKeyReceived = true;
	} else {
		sm->Disconnect = true;
	}

	eloop_register_timeout(0, 0, wpa_sm_call_step, sm, NULL);
}

void wpa_auth_set_ml_info(struct wpa_state_machine *sm,
			  u8 mld_assoc_link_id, struct mld_info *info,
			  bool assoc_link_is_sentinel)
{
#ifdef CONFIG_IEEE80211BE
	unsigned int link_id;

	if (!info)
		return;

	/* Layer 3 Fix: Validate sm and wpa_auth before using them
	 *
	 * This function is called during ASSOC processing to set MLO info.
	 * If the assoc link's sta_info was freed but partner link's sta_info
	 * still has sta->wpa_sm, we might be called with:
	 * 1. NULL sm (programming error)
	 * 2. sm whose wpa_auth was freed
	 * 3. sm that was reallocated for a different station
	 *
	 * Detect these cases and fail gracefully.
	 */
	if (!sm) {
		return;
	}

	if (!sm->wpa_auth) {
		return;
	}

	if (!WPA_AUTH_CB_CHECK(sm->wpa_auth)) {
		wpa_printf(MSG_ERROR,
			   "wpa_auth_set_ml_info: sm=%p has invalid/freed wpa_auth=%p "
			   "(cb=%p) - skipping ML info setup. This likely means the "
			   "assoc link's sta_info was freed but partner link's sta_info "
			   "still references the wpa_sm.",
			   sm, sm->wpa_auth, sm->wpa_auth->cb);
		return;
	}

	/* Validate sm belongs to correct station (detects reallocation) */
	{
		const u8 *sm_addr = wpa_auth_get_spa(sm);
		if (!ether_addr_equal(sm_addr, info->common_info.mld_addr)) {
			wpa_printf(MSG_ERROR,
				   "wpa_auth_set_ml_info: sm=%p has MAC " MACSTR
				   " but info has MLD MAC " MACSTR " - sm was reallocated! "
				   "Skipping ML info setup.",
				   sm, MAC2STR(sm_addr), MAC2STR(info->common_info.mld_addr));
			return;
		}
	}

#ifdef CONFIG_DRIVER_BRCM_MLO
	/*
	 * BRCM MLO: Validate that assoc link is present in mld_info, unless
	 * the caller has explicitly told us (assoc_link_is_sentinel) that
	 * mld_assoc_link_id is a fixed AP-relay sentinel (MAP's link ID) used
	 * for an EPPKE/802.1X-in-auth join, not one of the STA's genuinely
	 * negotiated links. That sentinel is needed so
	 * ieee802_1x_ml_set_sta_authorized()'s per-link authorize-dedup gate
	 * works consistently across every per-link sta_info copy of the
	 * association -- see its own comment for the full rationale. It is
	 * not inferred here from mld_info state (e.g. an all-zero peer_addr):
	 * that field also feeds add_associated_sta()'s driver SET_STATION
	 * call and must not be touched for that reason, so the caller (which
	 * has sta->auth_alg and sta->brcm_ota_link_id available) computes
	 * this explicitly instead.
	 *
	 * If the assoc link is invalid and the caller did *not* flag it as
	 * an expected sentinel, the mld_info is genuinely corrupted (e.g.
	 * due to routing to the wrong hapd context) -- refuse to initialize,
	 * as before.
	 */
	if (!assoc_link_is_sentinel && !info->links[mld_assoc_link_id].valid) {
		wpa_printf(MSG_ERROR,
			   "WPA_AUTH: MLD: Assoc link_id=%u is not valid in mld_info - "
			   "refusing to initialize (corrupted data)",
			   mld_assoc_link_id);

		/* If already initialized with valid data, preserve it */
		if (sm->mld_assoc_link_id >= 0 &&
		    sm->mld_links[sm->mld_assoc_link_id].valid) {
			wpa_printf(MSG_ERROR,
				   "WPA_AUTH: MLD: Preserving existing valid state (assoc_link_id=%d)",
				   sm->mld_assoc_link_id);
		}
		return;
	}

	if (assoc_link_is_sentinel)
		wpa_printf(MSG_DEBUG,
			   "WPA_AUTH: MLD: Assoc link_id=%u flagged by caller as an "
			   "AP-relay sentinel link (not negotiated by the STA) -- "
			   "excluding it from the affiliated-link/GTK set",
			   mld_assoc_link_id);
#endif /* CONFIG_DRIVER_BRCM_MLO */
	os_memset(sm->mld_links, 0, sizeof(sm->mld_links));
	sm->n_mld_affiliated_links = 0;

	wpa_auth_logger(sm->wpa_auth, wpa_auth_get_spa(sm), LOGGER_DEBUG,
			"MLD: Initialization");

	os_memcpy(sm->peer_mld_addr, info->common_info.mld_addr, ETH_ALEN);

	sm->mld_assoc_link_id = mld_assoc_link_id;

	for (link_id = 0; link_id < MAX_NUM_MLD_LINKS; link_id++) {
		struct mld_link_info *link = &info->links[link_id];
		struct mld_link *sm_link = &sm->mld_links[link_id];
		struct wpa_get_link_auth_ctx ctx;

#ifdef CONFIG_DRIVER_BRCM_MLO
		if (link_id == mld_assoc_link_id && assoc_link_is_sentinel) {
			/*
			 * Populate bookkeeping (wpa_auth pointer, valid=true)
			 * as if this were a real link -- other code (e.g. the
			 * driver's own per-link STA setup) still expects the
			 * assoc link to look valid -- but mark it rejected so
			 * wpa_auth_ml_group_kdes() excludes it from GTK/IGTK/
			 * BIGTK generation: it's a fixed sentinel, not one of
			 * the STA's genuinely negotiated links.
			 */
			sm_link->valid = true;
			sm_link->rejected = true;
			sm_link->wpa_auth = sm->wpa_auth;
			continue;
		}
#endif /* CONFIG_DRIVER_BRCM_MLO */

		sm_link->valid = link->valid;
		sm_link->rejected = false;
		if (!link->valid)
			continue;

		os_memcpy(sm_link->peer_addr, link->peer_addr, ETH_ALEN);

		wpa_printf(MSG_DEBUG,
			   "WPA_AUTH: MLD: id=%u, peer=" MACSTR,
			   link_id,
			   MAC2STR(sm_link->peer_addr));

		if (link_id != mld_assoc_link_id) {
			sm->n_mld_affiliated_links++;
			ctx.addr = link->local_addr;
			ctx.mld_addr = NULL;
			ctx.link_id = -1;
			ctx.wpa_auth = NULL;
			wpa_auth_for_each_auth(sm->wpa_auth,
					       wpa_get_link_sta_auth, &ctx);
			if (ctx.wpa_auth)
				sm_link->wpa_auth = ctx.wpa_auth;
		} else {
			sm_link->wpa_auth = sm->wpa_auth;
		}

		if (!sm_link->wpa_auth)
			wpa_printf(MSG_ERROR,
				   "Unable to find authenticator object for ML STA "
				   MACSTR " on link id %d",
				   MAC2STR(sm->wpa_auth->mld_addr),
				   link_id);
	}
#endif /* CONFIG_IEEE80211BE */
}

bool wpa_auth_sm_known_sta_identification(struct wpa_state_machine *sm,
					  const u8 *timestamp,
					  const u8 *mic, size_t mic_len)
{
	size_t exp_mic_len;
	u8 exp_mic[WPA_EAPOL_KEY_MIC_MAX_LEN];
	int ver;

	if (!sm)
		return false;

	if (!sm->PTK_valid || !mic_len || sm->PTK.kck_len == 0) {
		wpa_printf(MSG_DEBUG,
			   "RSN: No KCK to verify Known STA Identification");
		return false;
	}

	exp_mic_len = wpa_mic_len(sm->wpa_key_mgmt, sm->pmk_len, sm->hash_alg);
	if (mic_len != exp_mic_len) {
		wpa_printf(MSG_DEBUG,
			   "RSN: MIC length mismatch in Known STA Identification (received %zu, expected %zu)",
			   mic_len, exp_mic_len);
		return false;
	}

	if (wpa_use_akm_defined(sm->wpa_key_mgmt))
		ver = WPA_KEY_INFO_TYPE_AKM_DEFINED;
	else if (wpa_use_cmac(sm->wpa_key_mgmt))
		ver = WPA_KEY_INFO_TYPE_AES_128_CMAC;
	else if (sm->pairwise != WPA_CIPHER_TKIP)
		ver = WPA_KEY_INFO_TYPE_HMAC_SHA1_AES;
	else
		ver = WPA_KEY_INFO_TYPE_HMAC_MD5_RC4;

	if (wpa_eapol_key_mic(sm->PTK.kck, sm->PTK.kck_len, sm->wpa_key_mgmt,
			      ver, timestamp, 8, exp_mic) ||
	    os_memcmp_const(mic, exp_mic, exp_mic_len) != 0) {
		wpa_printf(MSG_DEBUG,
			   "RSN: Invalid MIC in Known STA Identification");
		return false;
	}

	return true;
}

#ifdef CONFIG_ENC_ASSOC
u8 * wpa_auth_eid_key_delivery(u8 *eid, size_t max_len,
			       struct wpa_state_machine *sm, bool is_ml)
{
	size_t gtk_len, kde_len = 0;
	u8 rsc[WPA_KEY_RSC_LEN] = {0}, *gtk;
	struct wpa_group *gsm = sm->group;
	u8 hdr[2];
	u8 *kde, *buf;
	const u8 *ptr;
	size_t slice_len;
	size_t buflen = 1024;

	buflen += 2 + 255; /* extra room for SAE PW IDs KDE */

	/* TODO: Make sure there is sufficient length for the element */
	buf = os_malloc(buflen);
	if (!buf)
		return eid;

	ptr = buf;
	kde = buf;
	if (is_ml) {
#ifdef CONFIG_IEEE80211BE
		kde = wpa_auth_ml_group_kdes(sm, kde, KDE_ALL_LINKS);
		kde_len = wpa_auth_ml_group_kdes_len(sm, KDE_ALL_LINKS);
#endif /* CONFIG_IEEE80211BE */
	} else {
		gtk = gsm->GTK[gsm->GN - 1];
		gtk_len = gsm->GTK_len;
		hdr[0] = gsm->GN & 0x03; /* KeyID bits */
		kde = wpa_add_kde(kde, RSN_KEY_DATA_GROUPKEY, hdr, sizeof(hdr),
				  gtk, gtk_len);
		kde = ieee80211w_kde_add(sm, kde);
		/* GTK KDE: 0xdd|len(1B)|RSN Selector(4B)|KeyID(2B)|GTK| */
		kde_len = 2 + RSN_SELECTOR_LEN + 2 + gsm->GTK_len +
			ieee80211w_kde_len(sm);
	}

#ifdef CONFIG_SAE
	/* For EPPKE, the 4-way handshake is skipped, so deliver the SAE
	 * Password Identifiers KDE here in the encrypted (Re)Association
	 * Response frame. */
	if (sm->auth_alg == WLAN_AUTH_EPPKE &&
	    wpa_key_mgmt_sae(sm->wpa_key_mgmt) &&
	    sm->wpa_auth->conf.sae_pw_id_num &&
	    sm->sae_pw_id &&
	    ieee802_11_rsnx_capab(sm->rsnxe,
				  WLAN_RSNX_CAPAB_SAE_PW_ID_CHANGE)) {
		u8 *new_kde = add_sae_pw_ids(sm, kde, buf + buflen);

		if (new_kde) {
			kde_len += new_kde - kde;
			kde = new_kde;
		}
	}
#endif /* CONFIG_SAE */

	if (!is_ml && sm->group->wpa_group_state == WPA_GROUP_SETKEYSDONE)
		wpa_auth_get_seqnum(sm->wpa_auth, NULL, gsm->GN, rsc);

	/*
	 * As the Key Delivery element can exceed the size of 255 bytes need to
	 * handle fragmentation.
	 */
	slice_len = kde_len <= 246 ? kde_len : 246;
	/* ElementID(0xff)|Length(1B)|ElementID Extn(1B)|RSC(8B)|KDE list */
	*eid++ = WLAN_EID_EXTENSION;
	*eid++ = slice_len + 1 + WPA_KEY_RSC_LEN;
	*eid++ = WLAN_EID_EXT_KEY_DELIVERY;
	os_memcpy(eid, rsc, WPA_KEY_RSC_LEN);
	eid += WPA_KEY_RSC_LEN;

	os_memcpy(eid, ptr, slice_len);

	ptr += slice_len;
	eid += slice_len;
	kde_len -= slice_len;

	while (kde_len) {
		slice_len = kde_len <= 255 ? kde_len : 255;
		*eid++ = WLAN_EID_FRAGMENT;
		*eid++ = slice_len;
		os_memcpy(eid, ptr, slice_len);

		ptr += slice_len;
		eid += slice_len;
		kde_len -= slice_len;
	}

	bin_clear_free(buf, buflen);
	return eid;
}

bool wpa_auth_ap_sta_support_assoc_enc(struct wpa_state_machine *sm)
{
	if (!sm)
		return false;

	return sm->wpa_auth->conf.assoc_frame_encryption &&
		ieee802_11_rsnx_capab(sm->rsnxe,
				      WLAN_RSNX_CAPAB_ASSOC_FRAME_ENCRYPTION);
}

u8 * wpa_auth_write_assoc_resp_eppke(struct wpa_state_machine *sm,
				     u8 *pos, size_t max_len, bool is_ml,
				     const struct wpa_auth_config *rsn_conf_override)
{
	int res;
	u8 *end = pos + max_len;
	const struct wpa_auth_config *conf;

	if (!sm)
		return pos;

	/*
	 * In an AAP-initiated MLO join (e.g. STA associates on 5 GHz AAP
	 * while the MAP is 6 GHz) the WPA state machine belongs to the MAP
	 * link.  The MAP's hostapd is 6 GHz-only, so its wpa_key_mgmt omits
	 * WPA2-PSK.  The STA on the 5 GHz OTA link expects the 5 GHz BSS's
	 * AKM suite list (which includes WPA2-PSK) in the RSN IE.
	 * The caller may pass the OTA link's wpa_auth_config as an override so
	 * that the RSN IE carries the correct AKMs for the associating band.
	 */
	conf = rsn_conf_override ? rsn_conf_override : &sm->wpa_auth->conf;

	res = wpa_write_rsn_ie(conf, pos, max_len, NULL);
	if (res < 0)
		return pos;
	pos += res;
	pos = wpa_auth_eid_key_delivery(pos, end - pos, sm, is_ml);

	return pos;
}
#endif /* CONFIG_ENC_ASSOC */

#ifdef CONFIG_PMKSA_PRIVACY

int wpa_auth_epp_derive_new_pmkid(const u8 *anonce, const u8 *snonce,
				  int akmp, size_t pmk_len, u8 *pmkid)
{
	return rsn_pmkid_privacy(anonce, snonce, akmp, pmk_len, pmkid);
}

bool wpa_auth_ap_sta_support_pmkid_privacy(struct wpa_state_machine *sm)
{
	struct wpa_auth_config *conf;
	bool result;

	if (!sm)
		return false;

	conf = &sm->wpa_auth->conf;

	result = conf->pmksa_caching_privacy &&
		ieee802_11_rsnx_capab(sm->rsnxe,
				      WLAN_RSNX_CAPAB_PMKSA_CACHING_PRIVACY);
	wpa_printf(MSG_INFO,
		   "EPP: pmkid_privacy_support: pmksa_caching_privacy=%d rsnxe=%p"
		   " rsnxe_len=%zu rsnxe_bit29=%d result=%d",
		   conf->pmksa_caching_privacy,
		   sm->rsnxe, sm->rsnxe_len,
		   sm->rsnxe ?
		       ieee802_11_rsnx_capab(sm->rsnxe,
					     WLAN_RSNX_CAPAB_PMKSA_CACHING_PRIVACY) : -1,
		   result);
	return result;
}

#endif /* CONFIG_PMKSA_PRIVACY */

void wpa_reset_assoc_sm_info(struct wpa_state_machine *assoc_sm,
			     struct wpa_authenticator *wpa_auth,
			     u8 mld_assoc_link_id)
{
#ifdef CONFIG_IEEE80211BE
	assoc_sm->wpa_auth = wpa_auth;
	assoc_sm->mld_assoc_link_id = mld_assoc_link_id;
#endif /* CONFIG_IEEE80211BE */
}

#ifdef CONFIG_IEEE80211BE
/* wpa_select_vlan_wpa_group - Traverse through the wpa_group list and select
 * the one that matches the vlan_id.
 *
 * @gsm: Head of wpa_group list
 * @vlan_id: vlan_id used to search the group key state machine data that
 *	     corresponds to the specified VLAN group
 * Returns: Pointer to wpa_group that corresponds to the VLAN group on success,
 *	    or pointer to the head of wpa_group list that was passed in.
 */
struct wpa_group * wpa_select_vlan_wpa_group(struct wpa_group *gsm, int vlan_id)
{
	struct wpa_group *vlan_gsm = gsm;

	while (vlan_gsm) {
		if (vlan_gsm->vlan_id == vlan_id)
			break;

		vlan_gsm = vlan_gsm->next;
	}

	if (!vlan_gsm) {
		wpa_printf(MSG_DEBUG, "%s: VLAN group not found", __func__);
		vlan_gsm = gsm;
	}

	return vlan_gsm;
}

#ifdef CONFIG_DRIVER_BRCM_MLO
void wpa_auth_update_ml_info(struct wpa_authenticator *wpa_auth,
			     int link_id, const u8 *mld_addr)
{
	if (!wpa_auth || !mld_addr)
		return;

	wpa_auth->is_ml = true;
	wpa_auth->link_id = link_id;
	wpa_auth->primary_auth = (link_id == MAIN_LINK_ID);
	os_memcpy(wpa_auth->mld_addr, mld_addr, ETH_ALEN);
}

void wpa_auth_set_primary(struct wpa_authenticator *wpa_auth, bool primary)
{
	if (wpa_auth)
		wpa_auth->primary_auth = primary;
}
#endif /* CONFIG_DRIVER_BRCM_MLO */

#if defined(CONFIG_DRIVER_BRCM_MLO_FBT) && defined(CONFIG_IEEE80211R_AP) && \
	defined(CONFIG_DRIVER_BRCM)

/*
 * Rebind an existing WPA state machine to another BSS authenticator without
 * clearing PTK / FT context. Used when moving a single sta_info from the
 * RRB/FT-over-DS anchor link to the link that receives (Re)Association.
 */
void wpa_auth_mlo_ft_ds_rebind_sm(struct wpa_authenticator *new_wpa_auth,
				  struct wpa_state_machine *sm)
{
	if (!sm || !new_wpa_auth)
		return;

	if (sm->wpa_auth == new_wpa_auth)
		return;

	if (!WPA_AUTH_CB_CHECK(new_wpa_auth))
		return;

	eloop_cancel_timeout(wpa_send_eapol_timeout, ELOOP_ALL_CTX, sm);
	sm->pending_1_of_4_timeout = 0;
	eloop_cancel_timeout(wpa_sm_call_step, sm, NULL);
	eloop_cancel_timeout(wpa_rekey_ptk, ELOOP_ALL_CTX, sm);

	if (sm->wpa_auth && WPA_AUTH_CB_CHECK(sm->wpa_auth) && sm->group)
		wpa_group_put(sm->wpa_auth, sm->group);

	sm->wpa_auth = new_wpa_auth;
	sm->group = new_wpa_auth->group;
	wpa_group_get(sm->wpa_auth, sm->group);
}
#endif /* CONFIG_DRIVER_BRCM_MLO_FBT && R && BRCM */

#endif /* CONFIG_IEEE80211BE */

void wpa_auth_set_sae_pw_id(struct wpa_state_machine *sm,
			    const struct wpabuf *pw_id,
			    unsigned int counter)
{
	if (sm) {
		wpabuf_free(sm->sae_pw_id);
		sm->sae_pw_id = wpabuf_dup(pw_id);
		sm->sae_pw_id_counter = counter;
	}
}

#ifdef CONFIG_IEEE8021X_AUTH
int wpa_auth_802_1x_get_msk(struct wpa_authenticator *wpa_auth,
			     const u8 *addr, u8 *msk, size_t *len)
{
	return wpa_auth_get_msk(wpa_auth, addr, msk, len);
}

int wpa_auth_802_1x_set_key(struct wpa_authenticator *wpa_auth,
			    enum wpa_alg alg, const u8 *addr,
			    u8 *key, size_t key_len)
{
	return wpa_auth_set_key(wpa_auth, 0, alg, addr, 0, key,
				key_len, KEY_FLAG_PAIRWISE_RX_TX);
}

bool wpa_auth_ap_support_secure_ltf(struct wpa_authenticator *wpa_auth)
{
	return wpa_auth->conf.secure_ltf;
}
#endif /* CONFIG_IEEE8021X_AUTH */
