/*
 * MAPC security negotiation - PASN glue for the AP (requesting/responding)
 * Copyright (c) 2026, Broadcom
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 *
 * Implements the hostapd side of MAPC security negotiation, IEEE
 * P802.11bn/D2.0 37.15.1.3 (MAPC security negotiation).
 *
 * Two APs establish a PTKSA by running a standard authentication algorithm
 * whose Authentication frame body is tunnelled inside MAPC Negotiation frames
 * with MAPC Negotiation Type 0 (Authentication).  Per 37.15.1.3.1 the MAPC
 * requesting AP "follows the requirements and procedures specified for a
 * non-AP STA (originator)", i.e. it drives the PASN *initiator* role, while
 * the responding AP follows those specified for an AP (responder).
 *
 * Two authentication algorithms are selectable (see hostapd_mapc_pasn_start()):
 * SAE-EXT-KEY as the base AKM, which is what 37.15.1.3.2 specifies and which
 * yields an RSN with mutual authentication per 4.5.4.2; and PASN with no base
 * AKM, which needs no credential or MAPCID value but is explicitly not
 * mutually authenticated (4.5.4.2) and is intended for bring-up only.
 *
 * Per 37.15.1.3.2, when SAE is used as the base AKM:
 *   - the AKM suite selector is 00-0F-AC:24 (SAE-EXT-KEY)
 *   - the SSID used as the seed in the hash-to-element method is the MAPCID
 *   - the MIC computation uses the requesting AP address as the SPA, the
 *     responding AP address as the AA, and the responding AP's RSNE/RSNXE
 *     from the MAPC Discovery frames as the Beacon RSNE/RSNXE
 *   - the PTK derivation uses the requesting AP address as the SPA and the
 *     responding AP address as the BSSID or AA
 *
 * The frames themselves are built and parsed by the driver, so this module
 * exchanges only the Authentication frame body with it over the UHR inter-AP
 * message channel (UHR_MSG_TYPE_MAPC).
 */

#include "utils/includes.h"

#include "utils/common.h"
#include "utils/eloop.h"
#include "utils/list.h"
#include "common/ieee802_11_defs.h"
#include "common/wpa_common.h"
#include "common/sae.h"
#include "crypto/crypto.h"
#include "pasn/pasn_common.h"
#include "hostapd.h"
#include "sta_info.h"
#include "ap_drv_ops.h"
#include "mapc_pasn.h"
#include "be_uhr_brcm.h"

#ifdef CONFIG_DRIVER_BRCM_UHR

/* Relay hook implemented in be_uhr_brcm.c: hand an Authentication frame body
 * to the local driver so it can be placed in the Authentication Frame Body
 * field of a MAPC Negotiation frame addressed to peer_addr.
 */
int brcm_uhr_mapc_send_auth_body(struct hostapd_data *hapd, const u8 *peer_addr,
				 const u8 *body, size_t body_len);

/* Relay hook implemented in be_uhr_brcm.c: hand an established MAPC PTKSA to
 * the local driver for installation as a pairwise key.
 */
int brcm_uhr_mapc_install_ptk(struct hostapd_data *hapd, const u8 *spa,
			      const u8 *aa, u16 cipher,
			      const u8 *tk, size_t tk_len);

/* Relay hook implemented in be_uhr_brcm.c: hand the local MAPC RSNE/RSNXE to
 * the driver so it can include them in the MAPC Discovery frames it builds
 * (37.15.1.2).
 */
int brcm_uhr_mapc_set_local_rsne(struct hostapd_data *hapd,
				 const u8 *rsne, size_t rsne_len,
				 const u8 *rsnxe, size_t rsnxe_len);

/* SAE groups offered for the MAPC base AKM. 19 (P-256) first; the Broadcom
 * PASN code derives the PMK length from the negotiated group, so P-384/P-521
 * work too (see pasn_sae_pmk_len_from_group() in pasn_initiator.c).
 */
static const int mapc_sae_groups[] = { 19, 20, 21, 0 };

#define MAPC_PASN_DEFAULT_GROUP		19
#define MAPC_PASN_CIPHER		WPA_CIPHER_GCMP_256

/* wpas_pasn_start() takes the Beacon RSNE/RSNXE lengths as u8, so anything
 * wider silently wraps. A peer can legitimately put a 257-octet element on the
 * air (1-octet Length field plus the 2-octet header), and the driver forwards
 * that verbatim in uhr_mapc_start_req_t as a uint16 - so the wrap is reachable
 * from over the air, and because these bytes are the authentication MIC input
 * (37.15.1.3.2) it would surface only as an unexplained MIC failure. Reject
 * instead.
 */
#define MAPC_PASN_MAX_RSN_ELEM_LEN 255

/* How long an in-progress exchange is considered live, in seconds. Mirrors
 * MAPC_SEC_INFLIGHT_TIMEOUT in the driver's wlc_uhr_mapc_sec.c: the driver
 * gates first, so its window must not be shorter than this one.
 */
#define MAPC_PASN_INFLIGHT_TIMEOUT 5

struct mapc_pasn_peer {
	struct dl_list list;
	struct hostapd_data *hapd;
	u8 peer_addr[ETH_ALEN];
	bool is_requester;		/* we drive the initiator role */
	bool ptksa_established;
	struct os_reltime start_time;	/* when this attempt began; ages out a
					 * stalled exchange so it can be retried
					 */
	int akmp;			/* WPA_KEY_MGMT_SAE_EXT_KEY or _PASN */
	struct pasn_data *pasn;
	struct sae_pt *pt;
	/* Our MAPC RSNE and RSNXE. pasn_set_rsne() takes its own copy, so this is kept
	 * only so the same bytes can be re-read locally; it does not need to
	 * outlive the pasn_data.
	 */
	struct wpabuf *rsne;
	struct wpabuf *rsnxe;
};

static struct dl_list mapc_pasn_peers =
	{ &mapc_pasn_peers, &mapc_pasn_peers };

static struct mapc_pasn_peer *
mapc_pasn_peer_find(struct hostapd_data *hapd, const u8 *peer_addr)
{
	struct mapc_pasn_peer *p;

	dl_list_for_each(p, &mapc_pasn_peers, struct mapc_pasn_peer, list) {
		if (p->hapd == hapd && ether_addr_equal(p->peer_addr, peer_addr))
			return p;
	}

	return NULL;
}

static void mapc_pasn_peer_free(struct mapc_pasn_peer *p)
{
	dl_list_del(&p->list);
	if (p->pasn) {
		wpa_pasn_reset(p->pasn);
		pasn_data_deinit(p->pasn);
	}
	if (p->pt)
		sae_deinit_pt(p->pt);
	wpabuf_free(p->rsne);
	wpabuf_free(p->rsnxe);
	os_free(p);
}

/*
 * PASN hands us a complete Authentication frame (802.11 header + fixed auth
 * fields + elements). A MAPC Negotiation frame carries only the Authentication
 * frame body as defined in 9.3.3.11, so strip the 24-octet MAC header before
 * relaying: what remains starts at the Authentication Algorithm Number field.
 */
static int mapc_pasn_send_mlme(void *ctx, const u8 *data, size_t data_len,
			       int noack, unsigned int freq, unsigned int wait)
{
	struct mapc_pasn_peer *p = ctx;

	if (data_len <= IEEE80211_HDRLEN) {
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: TX frame too short (%zu)", data_len);
		return -1;
	}

	wpa_printf(MSG_DEBUG,
		   "MAPC PASN: relay Authentication frame body (%zu octets) to "
		   MACSTR, data_len - IEEE80211_HDRLEN, MAC2STR(p->peer_addr));

	return brcm_uhr_mapc_send_auth_body(p->hapd, p->peer_addr,
					   data + IEEE80211_HDRLEN,
					   data_len - IEEE80211_HDRLEN);
}

/*
 * Called by the PASN code once the PTKSA exists. Per 37.15.1.3.2 the SPA is
 * the requesting AP and the AA is the responding AP; pass both so the driver
 * installs the pairwise key with the correct addresses. There is no group key
 * for MAPC - the RSNE carries no Group Data Cipher (37.15.1.3.1).
 */
static int mapc_pasn_set_key(void *ctx, enum wpa_alg alg, const u8 *addr,
			     int vlan_id, const u8 *key, size_t key_len)
{
	struct mapc_pasn_peer *p = ctx;
	const u8 *spa, *aa;
	u16 suite_type;
	int ret;

	if (p->is_requester) {
		spa = p->hapd->own_addr;
		aa = p->peer_addr;
	} else {
		spa = p->peer_addr;
		aa = p->hapd->own_addr;
	}

	/*
	 * uhr_mapc_ptk_t.cipher carries the IEEE cipher suite *type* (the last
	 * octet of the RSN cipher suite selector, e.g. 9 for GCMP-256), which
	 * is what the driver's WPA_CIPHER_* constants in proto/wpa.h use.
	 * hostapd's own WPA_CIPHER_* values are unrelated bit flags
	 * (WPA_CIPHER_GCMP_256 is BIT(8) = 0x100), so they must be converted
	 * rather than passed through.
	 */
	suite_type = (u16)(wpa_cipher_to_suite(WPA_PROTO_RSN, MAPC_PASN_CIPHER) &
			   0xff);

	wpa_printf(MSG_DEBUG,
		   "MAPC PASN: install PTK spa=" MACSTR " aa=" MACSTR
		   " cipher_suite_type=%u tk_len=%zu",
		   MAC2STR(spa), MAC2STR(aa), suite_type, key_len);

	ret = brcm_uhr_mapc_install_ptk(p->hapd, spa, aa, suite_type,
					key, key_len);
	if (ret < 0) {
		/* Claiming the PTKSA before the install succeeded left the
		 * session permanently "established" with no key in the driver:
		 * the RX teardown is skipped because ret stays 0, and
		 * hostapd_mapc_pasn_start() then reports it as established
		 * forever while agreement negotiation believes it is protected.
		 */
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: driver rejected the PTK for " MACSTR
			   " (%d) - not marking the PTKSA established",
			   MAC2STR(p->peer_addr), ret);
		return ret;
	}

	p->ptksa_established = true;

	return 0;
}

/* Derive the SAE password element using the MAPCID as the hash-to-element
 * SSID seed, as required by 37.15.1.3.2.
 */
static struct sae_pt * mapc_pasn_derive_pt(struct hostapd_data *hapd,
					   const u8 *mapcid, size_t mapcid_len)
{
	const char *password = hapd->conf->ssid.wpa_passphrase;

	/* TODO: a dedicated mapc_sae_password configuration option would be
	 * preferable to reusing the BSS passphrase; the draft does not specify
	 * how the two APs are provisioned with the shared credential.
	 */
	if (!password) {
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: no SAE password configured for MAPC "
			   "security negotiation");
		return NULL;
	}

	return sae_derive_pt(mapc_sae_groups, mapcid, mapcid_len,
			     (const u8 *) password, os_strlen(password),
			     NULL, 0);
}

/*
 * Build the RSNE that identifies this AP's MAPC security configuration.
 *
 * This is deliberately the same wpa_pasn_add_rsne() call that the PASN code
 * itself uses, so the bytes placed in the MAPC Discovery frames, the bytes
 * handed to pasn_set_rsne(), and the RSNE that PASN puts into the
 * Authentication frames all agree. 37.15.1.3.2 makes the Discovery-frame
 * RSNE/RSNXE the "Beacon RSNE/RSNXE" input to the authentication MIC, so any
 * divergence between those copies shows up only as an unexplained MIC
 * failure.
 *
 * No PMKID is included: MAPC Discovery happens before any PMKSA exists, so a
 * Discovery-frame RSNE cannot carry one. Per 37.15.1.3.1 the Group Data Cipher
 * is set to RSN_CIPHER_SUITE_NO_GROUP_ADDRESSED. Neither PMKID nor GMCS
 * is included.
 *
 * Returns a caller-freed wpabuf, or NULL on failure.
 */
static struct wpabuf * mapc_pasn_build_rsne(int akmp)
{
	struct wpabuf *buf;

	buf = wpabuf_alloc(128);
	if (!buf)
		return NULL;

	if (wpa_mapc_add_rsne(buf, akmp, MAPC_PASN_CIPHER) < 0) {
		wpa_printf(MSG_ERROR, "MAPC PASN: failed building MAPC RSNE");
		wpabuf_free(buf);
		return NULL;
	}

	return buf;
}

/*
 * Build the RSNXE that identifies this AP's MAPC security configuration.
 *
 * Per IEEE P802.11bn/D2.0 9.6.7.65 and 37.15.1.3.2, MAPC supports
 * SAE Hash-to-element (H2E) and KEK In PASN in RSNXE.
 *
 * Returns a caller-freed wpabuf, or NULL on failure.
 */
static struct wpabuf * mapc_pasn_build_rsnxe(int akmp)
{
	u32 capab = 0;
	size_t flen = 0;
	struct wpabuf *buf;

	if (wpa_key_mgmt_sae(akmp) || wpa_key_mgmt_sae_ext_key(akmp) ||
	    akmp == WPA_KEY_MGMT_PASN) {
		capab |= BIT(WLAN_RSNX_CAPAB_SAE_H2E);
	}
	capab |= BIT(WLAN_RSNX_CAPAB_KEK_IN_PASN);

	while (capab >> (flen * 8))
		flen++;

	buf = wpabuf_alloc(2 + flen);
	if (!buf)
		return NULL;

	capab |= (flen - 1); /* bits 0-3 = Field length (n - 1) */

	wpabuf_put_u8(buf, WLAN_EID_RSNX);
	wpabuf_put_u8(buf, (u8)flen);
	while (flen--) {
		wpabuf_put_u8(buf, (capab & 0xff));
		capab >>= 8;
	}

	return buf;
}

int hostapd_mapc_pasn_push_local_rsne(struct hostapd_data *hapd, int akmp)
{
	struct wpabuf *rsne;
	struct wpabuf *rsnxe;
	int ret;

	if (!hapd)
		return -1;

	rsne = mapc_pasn_build_rsne(akmp);
	if (!rsne)
		return -1;

	rsnxe = mapc_pasn_build_rsnxe(akmp);
	if (!rsnxe) {
		wpabuf_free(rsne);
		return -1;
	}

	wpa_hexdump(MSG_DEBUG, "MAPC PASN: local MAPC RSNE",
		    wpabuf_head(rsne), wpabuf_len(rsne));
	wpa_hexdump(MSG_DEBUG, "MAPC PASN: local MAPC RSNXE",
		    wpabuf_head(rsnxe), wpabuf_len(rsnxe));

	/*
	 * P802.11bn/D2.0 37.15.1.2: an AP advertising MAPC Security Supported
	 * sets the capability bit to 1 and includes an RSNE and RSNXE in its
	 * Discovery Request / Response frames.
	 */
	ret = brcm_uhr_mapc_set_local_rsne(hapd, wpabuf_head(rsne),
					   wpabuf_len(rsne),
					   wpabuf_head(rsnxe),
					   wpabuf_len(rsnxe));
	wpabuf_free(rsne);
	wpabuf_free(rsnxe);

	return ret;
}

static struct mapc_pasn_peer *
mapc_pasn_peer_init(struct hostapd_data *hapd, const u8 *peer_addr, int akmp,
		    const u8 *mapcid, size_t mapcid_len, bool is_requester)
{
	struct mapc_pasn_peer *p;

	p = os_zalloc(sizeof(*p));
	if (!p)
		return NULL;

	/*
	 * Self-link the list node up front. os_zalloc() leaves it NULL, and
	 * mapc_pasn_peer_free() begins with an unguarded dl_list_del() - which
	 * the error paths below reach before dl_list_add() has run. Once
	 * initialised, dl_list_del() on an unlinked node is a no-op.
	 */
	dl_list_init(&p->list);

	os_get_reltime(&p->start_time);

	p->hapd = hapd;
	p->is_requester = is_requester;
	p->akmp = akmp;
	os_memcpy(p->peer_addr, peer_addr, ETH_ALEN);

	p->pasn = pasn_data_init();
	if (!p->pasn) {
		os_free(p);
		return NULL;
	}

	pasn_register_callbacks(p->pasn, p, mapc_pasn_send_mlme, NULL,
				mapc_pasn_set_key, NULL);

	pasn_set_akmp(p->pasn, akmp);
	pasn_set_cipher(p->pasn, MAPC_PASN_CIPHER);
	pasn_set_wpa_key_mgmt(p->pasn, akmp);
	pasn_set_rsn_pairwise(p->pasn, MAPC_PASN_CIPHER);
	pasn_set_mapc(p->pasn, true);

	/* A STA with dot11SecurityProfileActivated true shall set
	 * dot11RSNAProtectedManagementFramesActivated to true (37.33), and
	 * Table 9-bb18 requires MFPR/MFPC for every security profile.
	 */
	pasn_set_mfp(p->pasn, MGMT_FRAME_PROTECTION_REQUIRED);

	/*
	 * With no base AKM the PASN responder rejects the exchange
	 * ("Refuse PASN-UNAUTH") unless unauthenticated PASN is explicitly
	 * permitted, so opt in on both sides for that mode only.
	 */
	pasn_set_noauth(p->pasn, akmp == WPA_KEY_MGMT_PASN);

	/*
	 * 37.15.1.3.2 makes the RSNE/RSNXE transmitted in the MAPC Discovery
	 * frames the "Beacon RSNE/RSNXE" input to the authentication MIC. Set
	 * the same bytes the driver puts in those Discovery frames (both come
	 * from mapc_pasn_build_rsne()) so the responder's MIC input matches
	 * what the initiator passes as beacon_rsne to wpas_pasn_start().
	 *
	 * Without this the PASN code falls back to the RSNE carried inside the
	 * Authentication frame - which happens to agree between two APs both
	 * running this code, but is not what the clause specifies and diverges
	 * as soon as a PMKID is present (e.g. with SAE as the base AKM).
	 */
	p->rsne = mapc_pasn_build_rsne(akmp);
	if (!p->rsne) {
		mapc_pasn_peer_free(p);
		return NULL;
	}
	/* pasn_set_rsne() os_memdup()s the element and sets rsn_ie_len itself,
	 * leaving rsn_ie NULL / rsn_ie_len 0 if the copy fails. Do not write
	 * rsn_ie_len here - that restored a non-zero length over a NULL
	 * pointer on the failure path.
	 */
	pasn_set_rsne(p->pasn, wpabuf_head(p->rsne));

	p->rsnxe = mapc_pasn_build_rsnxe(akmp);
	if (p->rsnxe) {
		pasn_set_rsnxe_ie(p->pasn, wpabuf_head(p->rsnxe));
		pasn_set_rsnxe_caps(p->pasn, (u16)BIT(WLAN_RSNX_CAPAB_SAE_H2E));
	}

	/*
	 * Only the SAE base AKM needs a password element. With no base AKM
	 * (WPA_KEY_MGMT_PASN) the PMK is the fixed default value defined by
	 * 12.13, wpas_pasn_get_wrapped_data_format() returns
	 * WPA_PASN_WRAPPED_DATA_NO, and no SAE exchange takes place - so
	 * neither an SAE password nor a MAPCID-seeded PT is required.
	 */
	if (akmp == WPA_KEY_MGMT_SAE_EXT_KEY) {
		p->pt = mapc_pasn_derive_pt(hapd, mapcid, mapcid_len);
		if (!p->pt) {
			mapc_pasn_peer_free(p);
			return NULL;
		}
		if (pasn_set_pt(p->pasn, p->pt) < 0) {
			wpa_printf(MSG_ERROR, "MAPC PASN: failed to set SAE PT");
			mapc_pasn_peer_free(p);
			return NULL;
		}
		/* ownership of the PT moved to pasn_data */
		p->pt = NULL;
	}

	/* 37.15.1.3.2: SPA is the requesting AP, AA/BSSID the responding AP. */
	if (is_requester) {
		pasn_set_own_addr(p->pasn, hapd->own_addr);
		pasn_set_peer_addr(p->pasn, peer_addr);
		pasn_set_bssid(p->pasn, peer_addr);
	} else {
		pasn_set_own_addr(p->pasn, hapd->own_addr);
		pasn_set_peer_addr(p->pasn, peer_addr);
		pasn_set_bssid(p->pasn, hapd->own_addr);
	}

	dl_list_add(&mapc_pasn_peers, &p->list);

	return p;
}

int hostapd_mapc_pasn_start(struct hostapd_data *hapd, const u8 *peer_addr,
			    int akmp,
			    const u8 *mapcid, size_t mapcid_len,
			    const u8 *beacon_rsne, size_t beacon_rsne_len,
			    const u8 *beacon_rsnxe, size_t beacon_rsnxe_len)
{
	struct mapc_pasn_peer *p;
	struct os_reltime now;
	int ret;

	if (!hapd || !peer_addr)
		return -1;

	os_get_reltime(&now);

	switch (akmp) {
	case WPA_KEY_MGMT_SAE_EXT_KEY:
		/*
		 * 37.15.1.3.2 requires the hash-to-element SSID seed to be the
		 * MAPCID, so a usable MAPCID value is mandatory here. A
		 * wildcard (zero-length) MAPCID would leave the seed empty,
		 * which the draft does not define, so reject it rather than
		 * guess.
		 */
		if (!mapcid || !mapcid_len) {
			wpa_printf(MSG_ERROR,
				   "MAPC PASN: SAE-EXT-KEY requires a non-wildcard "
				   "MAPCID as the hash-to-element seed");
			return -1;
		}
		break;
	case WPA_KEY_MGMT_PASN:
		/*
		 * PASN with no base AKM. The PMK is the fixed default value and
		 * no SAE exchange occurs, so neither an SAE password nor a
		 * MAPCID-derived seed is needed; a wildcard MAPCID is fine.
		 *
		 * Note 4.5.4.2: MAPC authentication is an RSN only "when it is
		 * based on a PMKSA established by another RSN authentication
		 * protocol. Otherwise, it does not guarantee mutual
		 * authentication, and can be used as a non-RSN protocol". This
		 * mode is therefore intended for bring-up, not deployment.
		 */
		wpa_printf(MSG_WARNING,
			   "MAPC PASN: using PASN with no base AKM - the "
			   "resulting PTKSA is not mutually authenticated "
			   "(4.5.4.2)");
		break;
	default:
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: unsupported AKM 0x%x for MAPC security "
			   "negotiation", akmp);
		return -1;
	}

	if (beacon_rsne_len > MAPC_PASN_MAX_RSN_ELEM_LEN ||
	    beacon_rsnxe_len > MAPC_PASN_MAX_RSN_ELEM_LEN) {
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: peer " MACSTR " RSNE/RSNXE too long for "
			   "the PASN API (rsne=%zu rsnxe=%zu, max %d) - "
			   "refusing rather than truncating the MIC input",
			   MAC2STR(peer_addr), beacon_rsne_len, beacon_rsnxe_len,
			   MAPC_PASN_MAX_RSN_ELEM_LEN);
		return -1;
	}

	p = mapc_pasn_peer_find(hapd, peer_addr);
	if (p) {
		if (p->ptksa_established) {
			wpa_printf(MSG_DEBUG,
				   "MAPC PASN: PTKSA already established with "
				   MACSTR, MAC2STR(peer_addr));
			return 0;
		}

		/*
		 * A session already exists and is still in flight. This is a
		 * duplicate request to start the *same* local exchange, so it
		 * must be ignored: tearing the session down and re-running
		 * wpas_pasn_start() would generate a fresh ECDH keypair and a
		 * second Auth-1, and the peer's reply to the first Auth-1 would
		 * then fail to verify against the new session.
		 *
		 * The 37.15.1.3.1 highest-MAC tiebreak deliberately does not
		 * apply here. That rule arbitrates between two *concurrent
		 * exchanges*, i.e. a local exchange versus one the peer
		 * initiated; it is enforced in the driver, where peer-initiated
		 * frames arrive (wlc_uhr_mapc_sec_recv_negotiation_auth()),
		 * before they are ever relayed up to this code.
		 * Applying it to a duplicate local start request inverted the
		 * outcome: the requesting AP is by construction the one with
		 * the higher MAC address (the driver only emits
		 * UHR_MAPC_START_REQ when the local address wins), so the
		 * memcmp() never took the early return and every duplicate
		 * restarted the exchange instead of being dropped.
		 */
		if (!os_reltime_expired(&now, &p->start_time,
					MAPC_PASN_INFLIGHT_TIMEOUT)) {
			wpa_printf(MSG_DEBUG,
				   "MAPC PASN: security negotiation with " MACSTR
				   " already in progress - ignoring duplicate "
				   "start request", MAC2STR(peer_addr));
			return 0;
		}

		/*
		 * Past the in-flight window the exchange has stalled - a lost
		 * frame leaves no error to react to - or failed outright.
		 * Nothing else ever clears the session, so without this a
		 * single lost frame would block MAPC security negotiation with
		 * this peer permanently. Drop it and fall through to a fresh
		 * attempt; the peer's reply to the old Auth-1 is no longer
		 * expected, so there is no keypair to preserve.
		 */
		wpa_printf(MSG_DEBUG,
			   "MAPC PASN: discarding stale session with " MACSTR
			   " (no PTKSA after %d s) and restarting",
			   MAC2STR(peer_addr), MAPC_PASN_INFLIGHT_TIMEOUT);
		mapc_pasn_peer_free(p);
	}

	p = mapc_pasn_peer_init(hapd, peer_addr, akmp, mapcid, mapcid_len, true);
	if (!p)
		return -1;

	wpa_printf(MSG_DEBUG,
		   "MAPC PASN: starting security negotiation with " MACSTR
		   " (akmp=0x%x, MAPCID seed %zu octets)",
		   MAC2STR(peer_addr), akmp, mapcid_len);

	/*
	 * beacon_rsne/beacon_rsnxe are the responding AP's elements from the
	 * MAPC Discovery frames; 37.15.1.3.2 requires exactly these to be used
	 * as the Beacon RSNE/RSNXE inputs to the MIC computation.
	 */
	ret = wpas_pasn_start(p->pasn, hapd->own_addr, peer_addr, peer_addr,
			      akmp, MAPC_PASN_CIPHER,
			      MAPC_PASN_DEFAULT_GROUP,
			      hapd->iface ? hapd->iface->freq : 0,
			      /* bounded by MAPC_PASN_MAX_RSN_ELEM_LEN above, so
			       * these narrowing casts cannot lose anything
			       */
			      beacon_rsne ? beacon_rsne :
				(p->rsne ? wpabuf_head(p->rsne) : NULL),
			      beacon_rsne ? (u8) beacon_rsne_len :
				(p->rsne ? (u8) wpabuf_len(p->rsne) : 0),
			      beacon_rsnxe ? beacon_rsnxe :
				(p->rsnxe ? wpabuf_head(p->rsnxe) : NULL),
			      beacon_rsnxe ? (u8) beacon_rsnxe_len :
				(p->rsnxe ? (u8) wpabuf_len(p->rsnxe) : 0),
			      NULL);
	if (ret) {
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: wpas_pasn_start() failed: %d", ret);
		mapc_pasn_peer_free(p);
		return -1;
	}

	return 0;
}

int hostapd_mapc_pasn_rx_auth_body(struct hostapd_data *hapd,
				   const u8 *peer_addr,
				   const u8 *body, size_t body_len)
{
	struct mapc_pasn_peer *p;
	struct wpabuf *frame;
	struct ieee80211_mgmt *mgmt;
	int ret;

	if (!hapd || !peer_addr || !body ||
	    body_len < offsetof(struct ieee80211_mgmt, u.auth.variable) -
		       IEEE80211_HDRLEN)
		return -1;

	p = mapc_pasn_peer_find(hapd, peer_addr);
	if (!p) {
		u16 trans;

		/*
		 * No session yet: this is the responding AP receiving the first
		 * MAPC authentication frame. The body starts at the
		 * Authentication Algorithm Number, so the Authentication
		 * Transaction Sequence Number sits at offset 2.
		 */
		trans = WPA_GET_LE16(body + 2);
		if (trans != 1) {
			wpa_printf(MSG_DEBUG,
				   "MAPC PASN: no session for " MACSTR
				   " and transaction %u is not 1 - ignoring",
				   MAC2STR(peer_addr), trans);
			return -1;
		}

		/*
		 * Create the responder session with no base AKM. The responder
		 * overwrites pasn->akmp from the RSNE in the received frame
		 * (pasn_responder.c: pasn->akmp = rsn_data.key_mgmt), so this
		 * is only the initial value - but it does determine whether an
		 * SAE password element was set up at init.
		 *
		 * LIMITATION: a peer that initiates with SAE-EXT-KEY will be
		 * accepted as far as RSNE parsing and then fail in SAE
		 * processing, because deriving the password element needs both
		 * the MAPCID (the hash-to-element seed, 37.15.1.3.2) and an SAE
		 * credential, neither of which is plumbed to this side yet.
		 * Responding to an SAE-initiated exchange therefore requires
		 * the MAPCID element and a mapc_sae_password option; until then
		 * only the no-base-AKM mode interoperates in this direction.
		 */
		p = mapc_pasn_peer_init(hapd, peer_addr, WPA_KEY_MGMT_PASN,
					NULL, 0, false);
		if (!p) {
			wpa_printf(MSG_DEBUG,
				   "MAPC PASN: failed creating responder session "
				   "for " MACSTR, MAC2STR(peer_addr));
			return -1;
		}

		wpa_printf(MSG_DEBUG,
			   "MAPC PASN: created responder session for " MACSTR,
			   MAC2STR(peer_addr));
	}

	/*
	 * wpa_pasn_auth_rx() expects a complete Authentication frame and
	 * validates the addresses in the MAC header against the session
	 * (see is_pasn_auth_frame()). Rebuild the 24-octet header that the
	 * MAPC Negotiation frame did not carry.
	 */
	frame = wpabuf_alloc(IEEE80211_HDRLEN + body_len);
	if (!frame) {
		wpa_printf(MSG_ERROR,
			   "MAPC PASN: failed to allocate auth frame buffer for "
			   MACSTR, MAC2STR(peer_addr));
		ret = -1;
		goto fail;
	}

	mgmt = wpabuf_put(frame, IEEE80211_HDRLEN);
	os_memset(mgmt, 0, IEEE80211_HDRLEN);
	mgmt->frame_control = host_to_le16((WLAN_FC_TYPE_MGMT << 2) |
					   (WLAN_FC_STYPE_AUTH << 4));
	os_memcpy(mgmt->da, hapd->own_addr, ETH_ALEN);
	os_memcpy(mgmt->sa, peer_addr, ETH_ALEN);
	os_memcpy(mgmt->bssid, p->is_requester ? peer_addr : hapd->own_addr,
		  ETH_ALEN);
	wpabuf_put_data(frame, body, body_len);

	if (p->is_requester) {
		/*
		 * pasn_params is a caller-supplied *output* buffer, not an
		 * optional input: wpa_pasn_auth_rx() parses the PASN Parameters
		 * element of the received frame into it and rejects the frame
		 * outright when it is NULL. Mirror wpas_pasn_auth_rx().
		 */
		struct wpa_pasn_params_data pasn_data;

		os_memset(&pasn_data, 0, sizeof(pasn_data));
		ret = wpa_pasn_auth_rx(p->pasn, wpabuf_head(frame),
				       wpabuf_len(frame), &pasn_data);

		/*
		 * Unlike the responder (pasn_responder.c), the PASN initiator
		 * never invokes the eppke_set_key callback - wpa_supplicant
		 * installs the key itself after wpa_pasn_auth_rx() succeeds
		 * (see wpas_pasn_auth_rx(), which feeds pasn_get_ptk() into
		 * ptksa_cache_add()). Do the equivalent here, or the requesting
		 * AP would complete the exchange without ever installing the
		 * PTKSA.
		 */
		if (ret == 0 && !p->ptksa_established) {
			struct wpa_ptk *ptk = pasn_get_ptk(p->pasn);

			if (ptk && ptk->tk_len) {
				ret = mapc_pasn_set_key(p,
					wpa_cipher_to_alg(MAPC_PASN_CIPHER),
					p->peer_addr, 0, ptk->tk, ptk->tk_len);
			} else {
				wpa_printf(MSG_ERROR,
					   "MAPC PASN: no TK after successful "
					   "authentication with " MACSTR,
					   MAC2STR(p->peer_addr));
				ret = -1;
			}
			if (ptk)
				forced_memzero(ptk, sizeof(*ptk));
		}
	} else {
		/*
		 * Responding AP: the already-linked PASN responder handles the
		 * incoming frames. handle_auth_pasn_1()/_3() are selected by
		 * the Authentication Transaction Sequence Number in the body.
		 */
		const struct ieee80211_mgmt *m =
			(const struct ieee80211_mgmt *) wpabuf_head(frame);
		u16 trans = le_to_host16(m->u.auth.auth_transaction);

		if (trans == 1 && p->ptksa_established) {
			/*
			 * handle_auth_pasn_1() re-inits ECDH and re-derives the
			 * PTK with no transaction-sequence guard of its own,
			 * while the install below is gated on
			 * !ptksa_established. Accepting this would answer with
			 * a frame 2 the peer uses to install a new TK while we
			 * keep the old one, and nothing recovers because
			 * hostapd_mapc_pasn_start() also returns early once
			 * ptksa_established is set. Rekeying must go through a
			 * fresh session.
			 */
			wpa_printf(MSG_INFO,
				   "MAPC PASN: ignoring Auth-1 from " MACSTR
				   " - PTKSA already established",
				   MAC2STR(peer_addr));
			ret = 0;
		} else if (trans == 1) {
			ret = handle_auth_pasn_1(p->pasn, hapd->own_addr,
						 peer_addr, m,
						 wpabuf_len(frame), false);
		}
		else if (trans == 3) {
			ret = handle_auth_pasn_3(p->pasn, hapd->own_addr,
						 peer_addr, m,
						 wpabuf_len(frame));

			/*
			 * handle_auth_pasn_3() only verifies the frame-3 MIC.
			 * Despite its "Store PTK" log message it installs
			 * nothing, and it is the last thing that runs on the
			 * responding AP - so without the install below the
			 * exchange completes with no PTKSA on this side.
			 *
			 * The responder's own install lives in
			 * pasn_derive_keys()'s caller, handle_auth_pasn_1(),
			 * behind
			 *
			 *   #ifdef CONFIG_ENC_ASSOC
			 *   if (pasn->auth_alg == WLAN_AUTH_EPPKE && ...
			 *       pasn->eppke_set_key)
			 *
			 * which cannot fire for a MAPC session: the auth_alg is
			 * PASN rather than EPPKE, and mapc_pasn_peer_init()
			 * registers no eppke_set_key callback.
			 *
			 * Installing here rather than at frame 1 is also the
			 * correct ordering - the peer is only authenticated
			 * once its frame-3 MIC verifies.
			 */
			if (ret == 0 && !p->ptksa_established) {
				struct wpa_ptk *ptk = pasn_get_ptk(p->pasn);

				if (ptk && ptk->tk_len) {
					ret = mapc_pasn_set_key(p,
						wpa_cipher_to_alg(MAPC_PASN_CIPHER),
						p->peer_addr, 0,
						ptk->tk, ptk->tk_len);
				} else {
					wpa_printf(MSG_ERROR,
						   "MAPC PASN: no TK after "
						   "frame 3 from " MACSTR,
						   MAC2STR(p->peer_addr));
					ret = -1;
				}
				if (ptk)
					forced_memzero(ptk, sizeof(*ptk));
			}
		} else {
			wpa_printf(MSG_DEBUG,
				   "MAPC PASN: unexpected transaction %u at "
				   "responding AP", trans);
			ret = -1;
		}
	}

	wpabuf_free(frame);

fail:
	if (ret < 0) {
		wpa_printf(MSG_DEBUG,
			   "MAPC PASN: RX processing failed for " MACSTR
			   ": %d - discarding session", MAC2STR(peer_addr), ret);
		/*
		 * The exchange is dead: PASN has no retransmission or recovery
		 * semantics here, so a rejected frame cannot be resumed. Free
		 * the session rather than leaving it to age out, so the next
		 * discovery event can start a fresh attempt immediately. A
		 * still-good PTKSA is never discarded here - once
		 * ptksa_established is set, the paths above return ret == 0.
		 */
		if (!p->ptksa_established)
			mapc_pasn_peer_free(p);
	}

	return ret;
}

void hostapd_mapc_pasn_deinit(struct hostapd_data *hapd, const u8 *peer_addr)
{
	struct mapc_pasn_peer *p, *tmp;

	dl_list_for_each_safe(p, tmp, &mapc_pasn_peers, struct mapc_pasn_peer,
			      list) {
		if (p->hapd != hapd)
			continue;
		if (peer_addr && !ether_addr_equal(p->peer_addr, peer_addr))
			continue;
		mapc_pasn_peer_free(p);
	}
}

bool hostapd_mapc_pasn_ptksa_established(struct hostapd_data *hapd,
					 const u8 *peer_addr)
{
	struct mapc_pasn_peer *p = mapc_pasn_peer_find(hapd, peer_addr);

	return p ? p->ptksa_established : false;
}

#endif /* CONFIG_DRIVER_BRCM_UHR */
